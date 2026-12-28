// Cok satirli yazi alani (Asama 25.6a): senaristin dugum metni, secenekler ve senaryo gorunumu icin.
//
// Odaktayken calisma kopyasi (sha.text) duzenlenir. Enter (tek satir kipinde) ya da odagin baska yere gitmesi yazar
// (SH_AREA_COMMIT); cok satir kipinde Enter yeni satirdir, Ctrl+Enter yazar. Esc vazgecer. Kelime kaydirma; imlec (oklar,
// Ctrl ile kelime, Home/End, Ctrl+Home/End, yukari/asagi); secim (Shift, fareyle surukleme, cift tik kelime, Ctrl+A);
// pano (Ctrl+C/X/V; platform panosu yoksa yerel tampon, testler). Alan bir karede cizilmeden odak gittiyse (secim
// degisti) ShAreaPending yazilacak metni verir: yazilan kaybolmaz.
enum { SH_AREA_NONE, SH_AREA_EDIT, SH_AREA_COMMIT, SH_AREA_CANCEL };
enum { SH_AREA_MULTILINE = 1, SH_AREA_CODE = 2 };
// Kod kipi (25.8): solda satir numarasi olugu; olukta tik -> clicked_line (kesme noktasi); isaretli satirlar (marks)
// kirmizi nokta, error_line kirmizi, hit_line sari zemin; goto_line > 0 imleci o satira goturur (alan odaga alinir);
// caret_line imlecin satiri; Tab dort bosluk. Satirlar 1'den sayilir.
static struct {
    int marks[32], mark_count, error_line, hit_line, goto_line, clicked_line, caret_line;
    f32 caret_x, caret_y, caret_h; // imlecin ekrandaki yeri (tamamlama listesi)
    f32 scroll; // alan odakta degilken de ayni yer gorunur (eskiden baska yere tiklayinca en basa donuyordu)
    int found_a, found_b, reveal; // arama: vurgulanan aralik (bayt); reveal: gorunur kilinacak bayt + 1
} sh_code;
enum { SH_AREA_BYTES = 262144, SH_AREA_LINES = 16384 }; // 25.6b: senaryo gorunumu butun diyalogu tasir; 26 Ekim: buyuk C dosyasi (74 KB oyun kodu yarim aciliyordu)
static struct {
    uint64_t id;
    char text[SH_AREA_BYTES];
    size_t cap;
    int caret, anchor;
    f32 scroll;
    bool selecting, code;
    bool changed; // metin alan disindan degisti (geri al, tamamlama): alan bu karede SH_AREA_EDIT doner
} sha;
// Yazinin kendi geri alma gecmisi (Eksikler 19): alan odaktayken Ctrl+Z / Ctrl+Y yaziyi geri alir, projeyi degil. Bir adim: bir
// sozcuk, silme dizisi, yapistirma ya da satir. Alana donuldugunde metin ayniysa gecmis surer.
typedef struct {
    int at, del, ins, data; // data: silinen, sonra eklenen baytlar
    u32 group;
} ShAreaStep;
enum { SH_AREA_STEPS = 2048, SH_AREA_KEEP = 524288 };
static struct {
    uint64_t id;
    ShAreaStep step[SH_AREA_STEPS];
    int count, done, used, mode, caret;
    u32 group;
    char data[SH_AREA_KEEP];
} shh;
static void ShAreaForget(uint64_t id) {
    shh.id = id;
    shh.count = shh.done = shh.used = shh.mode = 0;
}
static void ShAreaGroup(int mode) { // 0 tek adim, 1 yazma, 2 silme: ayni turde ve ayni yerde surerse ayni adim
    if (!mode || mode != shh.mode || shh.caret != sha.caret || sha.anchor != sha.caret) ++shh.group;
    shh.mode = mode;
}
static void ShAreaNote(int at, int del, const char* ins, int n) { // metin degismeden hemen once
    if (shh.id != sha.id) ShAreaForget(sha.id);
    shh.count = shh.done; // yinelenecekler gider
    shh.used = shh.done ? shh.step[shh.done - 1].data + shh.step[shh.done - 1].del + shh.step[shh.done - 1].ins : 0;
    if (del + n > SH_AREA_KEEP) {
        ShAreaForget(sha.id);
        return;
    }
    ShAreaStep* last = shh.count ? &shh.step[shh.count - 1] : NULL;
    if (last && last->group == shh.group && !del && !last->del && at == last->at + last->ins && shh.used + n <= SH_AREA_KEEP) {
        memcpy(shh.data + shh.used, ins, (size_t)n);
        last->ins += n, shh.used += n;
        return;
    }
    while (shh.count && (shh.count == SH_AREA_STEPS || shh.used + del + n > SH_AREA_KEEP)) { // en eskiler gider
        int drop = shh.count / 4 + 1;
        while (drop < shh.count && shh.step[drop].group == shh.step[drop - 1].group) ++drop;
        const int bytes = drop < shh.count ? shh.step[drop].data : shh.used;
        memmove(shh.data, shh.data + bytes, (size_t)(shh.used - bytes));
        memmove(shh.step, shh.step + drop, (size_t)(shh.count - drop) * sizeof(shh.step[0]));
        shh.count -= drop, shh.used -= bytes;
        for (int i = 0; i < shh.count; ++i) shh.step[i].data -= bytes;
    }
    shh.step[shh.count++] = (ShAreaStep){at, del, n, shh.used, shh.group};
    memcpy(shh.data + shh.used, sha.text + at, (size_t)del);
    memcpy(shh.data + shh.used + del, ins, (size_t)n);
    shh.used += del + n;
    shh.done = shh.count;
}
static bool ShAreaUndo(bool redo) { // odaktaki alanin yazisi; false: geri alinacak yazi yok
    if (!sha.id || shh.id != sha.id || (redo ? shh.done >= shh.count : shh.done <= 0)) return false;
    const u32 group = shh.step[redo ? shh.done : shh.done - 1].group;
    while (redo ? shh.done < shh.count && shh.step[shh.done].group == group : shh.done > 0 && shh.step[shh.done - 1].group == group) {
        const ShAreaStep* s = &shh.step[redo ? shh.done : shh.done - 1];
        const char *gone = shh.data + s->data, *came = gone + s->del;
        const int size = (int)strlen(sha.text), out = redo ? s->del : s->ins, in = redo ? s->ins : s->del;
        if (s->at + out > size || size - out + in >= (int)sizeof(sha.text) || memcmp(sha.text + s->at, redo ? gone : came, (size_t)out)) {
            ShAreaForget(sha.id); // metin baska yoldan degismis
            break;
        }
        memmove(sha.text + s->at + in, sha.text + s->at + out, (size_t)(size - s->at - out + 1));
        memcpy(sha.text + s->at, redo ? came : gone, (size_t)in);
        sha.caret = sha.anchor = s->at + in;
        shh.done += redo ? 1 : -1;
    }
    shh.mode = 0;
    sha.changed = true;
    return true;
}
static bool (*sh_clip_get)(char* out, size_t cap); // platform panosu (win32_shell.c); NULL: yerel tampon
static void (*sh_clip_set)(const char* text);
static char sh_clip_local[SH_AREA_BYTES];

static void ShClipSet(const char* text, int n) {
    static char copy[SH_AREA_BYTES];
    if (n < 0) n = (int)strlen(text);
    if (n >= (int)sizeof(copy)) n = (int)sizeof(copy) - 1;
    memcpy(copy, text, (size_t)n);
    copy[n] = 0;
    strcpy_s(sh_clip_local, sizeof(sh_clip_local), copy);
    if (sh_clip_set) sh_clip_set(copy);
}
static bool ShClipGet(char* out, size_t cap) {
    if (sh_clip_get && sh_clip_get(out, cap)) return true;
    strncpy_s(out, cap, sh_clip_local, _TRUNCATE);
    return out[0] != 0;
}
static int ShUtf8Next(const char* t, int i) {
    if (!t[i]) return i;
    ++i;
    while (t[i] && ((u8)t[i] & 0xC0) == 0x80) ++i;
    return i;
}
static int ShUtf8Prev(const char* t, int i) {
    if (i <= 0) return 0;
    --i;
    while (i > 0 && ((u8)t[i] & 0xC0) == 0x80) --i;
    return i;
}
// Bir harfin ilerlemesi (oncekiyle aralama dahil): ShTextWidth ile ayni olcu, satir satir biriktirilir.
static f32 ShAdvance(int font, f32 size, u32 prev, u32 c) {
    ShFont* f = &shu.fonts[font];
    if (!f->ok) return 0;
    ShFont* g = ShFontFor(f, c); // simge yedegi (ShTextWidth ile ayni)
    f32 scale = stbtt_ScaleForPixelHeight(&g->info, ShDp(size));
    int advance, lsb;
    stbtt_GetCodepointHMetrics(&g->info, (int)c, &advance, &lsb);
    f32 w = (f32)advance * scale;
    if (prev && g == ShFontFor(f, prev)) w += (f32)stbtt_GetCodepointKernAdvance(&g->info, (int)prev, (int)c) * scale;
    return w;
}
// t[a..b) genisligi (piksel).
static f32 ShSpanWidth(int font, f32 size, const char* t, int a, int b) {
    f32 x = 0;
    u32 prev = 0;
    for (int p = a; p < b;) {
        size_t used;
        u32 c = MagUTF8(t + p, (size_t)(b - p), &used);
        if (!used) used = 1;
        x += ShAdvance(font, size, prev, c);
        prev = c;
        p += (int)used;
    }
    return x;
}

// Kod renkleri (C ve .magc): anahtar sozcuk, tur, akis, islev cagrisi, SABIT, degisken, sayi, yazi, yorum. Satir
// t[s..e); *block satirdan satira tasinir: 1 /* */ yorumu, 2 // yorumu, 3 "yazi", 4 'yazi' (2-4 yalniz kayan satirda;
// yeni satirda sifirlanir). draw false: yalniz durum guncellenir (gorunmeyen satir).
enum { SH_CODE_TEXT = 0xD4D4D4, SH_CODE_KEY = 0x569CD6, SH_CODE_FLOW = 0xC586C0, SH_CODE_TYPE = 0x4EC9B0,
       SH_CODE_CALL = 0xDCDCAA, SH_CODE_CONST = 0x4FC1FF, SH_CODE_NAME = 0x9CDCFE, SH_CODE_NUMBER = 0xB5CEA8,
       SH_CODE_STRING = 0xCE9178, SH_CODE_COMMENT = 0x6A9955 };
static bool ShCodeWord(const char* w, int n, const char* const* list) {
    for (int i = 0; list[i]; ++i)
        if ((int)strlen(list[i]) == n && !memcmp(list[i], w, (size_t)n)) return true;
    return false;
}
static u32 ShCodeWordColor(const char* t, int a, int b, int e) {
    static const char* const flow[] = {"if", "else", "while", "for", "foreach", "in", "return", "break", "continue", "wait",
                                       "until", "switch", "case", "default", "do", "goto", NULL};
    static const char* const types[] = {"int", "float", "bool", "string", "void", "char", "u8", "u16", "u32", "u64", "i32",
                                        "s32", "f32", "f64", "double", "short", "long", "unsigned", "signed", "size_t", NULL};
    static const char* const keys[] = {"event", "room", "struct", "enum", "union", "typedef", "var", "const", "static",
                                       "extern", "inline", "true", "false", "null", "NULL", "sizeof", "EVENT", "ROOM", NULL};
    const char* w = t + a;
    int n = b - a;
    if (ShCodeWord(w, n, flow)) return SH_CODE_FLOW;
    if (ShCodeWord(w, n, types)) return SH_CODE_TYPE;
    if (ShCodeWord(w, n, keys)) return SH_CODE_KEY;
    int k = b;
    while (k < e && (t[k] == ' ' || t[k] == '\t')) ++k;
    if (k < e && t[k] == '(') return SH_CODE_CALL;
    bool upper = false, lower = false;
    for (int i = a; i < b; ++i) upper |= t[i] >= 'A' && t[i] <= 'Z', lower |= t[i] >= 'a' && t[i] <= 'z';
    if (upper && !lower && n > 1) return SH_CODE_CONST;
    return SH_CODE_NAME;
}
static void ShCodeLine(int font, f32 x, f32 y, f32 size, const char* t, int s, int e, int* block, bool draw) {
    int p = s;
    if (*block >= 2 && s > 0 && t[s - 1] == '\n') *block = 0;
    while (p < e) {
        int q = p;
        u32 color = SH_CODE_TEXT;
        if (*block == 1) { // yorum devam ediyor
            while (q < e && !(t[q] == '*' && q + 1 < e && t[q + 1] == '/')) ++q;
            if (q < e) q += 2, *block = 0;
            color = SH_CODE_COMMENT;
        } else if (*block == 2 || (t[p] == '/' && p + 1 < e && t[p + 1] == '/')) {
            q = e;
            *block = 2;
            color = SH_CODE_COMMENT;
        } else if (*block >= 3) { // kayan satirda yazi devam ediyor
            char quote = *block == 3 ? '"' : '\'';
            for (; q < e && t[q] != quote; ++q)
                if (t[q] == '\\' && q + 1 < e) ++q;
            if (q < e) ++q, *block = 0;
            color = SH_CODE_STRING;
        } else if (t[p] == '/' && p + 1 < e && t[p + 1] == '*') {
            *block = 1;
            q = p + 2;
            while (q < e && !(t[q] == '*' && q + 1 < e && t[q + 1] == '/')) ++q;
            if (q < e) q += 2, *block = 0;
            color = SH_CODE_COMMENT;
        } else if (t[p] == '"' || t[p] == '\'') {
            char quote = t[p];
            for (q = p + 1; q < e && t[q] != quote; ++q)
                if (t[q] == '\\' && q + 1 < e) ++q;
            if (q < e)
                ++q;
            else
                *block = quote == '"' ? 3 : 4;
            color = SH_CODE_STRING;
        } else if (t[p] == '#') { // on islemci satiri
            while (q < e && t[q] != ' ' && t[q] != '<' && t[q] != '"') ++q;
            color = SH_CODE_FLOW;
        } else if (t[p] >= '0' && t[p] <= '9') {
            while (q < e && ((t[q] >= '0' && t[q] <= '9') || (t[q] >= 'a' && t[q] <= 'z') || (t[q] >= 'A' && t[q] <= 'Z') || t[q] == '.')) ++q;
            color = SH_CODE_NUMBER;
        } else if ((t[p] >= 'a' && t[p] <= 'z') || (t[p] >= 'A' && t[p] <= 'Z') || t[p] == '_' || (u8)t[p] >= 0x80) {
            while (q < e && ((t[q] >= 'a' && t[q] <= 'z') || (t[q] >= 'A' && t[q] <= 'Z') || (t[q] >= '0' && t[q] <= '9') || t[q] == '_' || (u8)t[q] >= 0x80)) ++q;
            color = ShCodeWordColor(t, p, q, e);
        } else {
            while (q < e && !((t[q] >= 'a' && t[q] <= 'z') || (t[q] >= 'A' && t[q] <= 'Z') || (t[q] >= '0' && t[q] <= '9') || t[q] == '_' ||
                              (u8)t[q] >= 0x80 || t[q] == '"' || t[q] == '\'' || t[q] == '/' || t[q] == '#'))
                ++q;
            if (q == p) ++q; // tek '/'
        }
        if (draw) {
            char part[1024];
            int len = q - p < (int)sizeof(part) - 1 ? q - p : (int)sizeof(part) - 1;
            memcpy(part, t + p, (size_t)len);
            part[len] = 0;
            ShTextAt(font, x + ShSpanWidth(font, size, t, s, p), y, size, color, part);
        }
        p = q;
    }
}
// Kelime kaydirma: starts[i] satirin ilk bayti, starts[satir] = metnin sonu. Uzun kelime harf sinirinda bolunur; '\n'
// satiri bitirir. Donus: satir sayisi (bos metinde 1).
static int ShAreaWrap(int font, f32 size, f32 width, const char* t, int* starts, int max) {
    int n = (int)strlen(t), lines = 0, p = 0;
    if (width < ShDp(8)) width = ShDp(8);
    while (lines < max) {
        starts[lines++] = p;
        if (p >= n) break;
        int end = p, last_space = -1;
        f32 x = 0;
        u32 prev = 0;
        while (end < n && t[end] != '\n') {
            size_t used;
            u32 c = MagUTF8(t + end, (size_t)(n - end), &used);
            if (!used) used = 1;
            f32 w = ShAdvance(font, size, prev, c);
            if (x + w > width && end > p) {
                if (c == ' ') last_space = end; // sigmayan bosluk: satir orada biter
                break;
            }
            if (c == ' ') last_space = end;
            x += w;
            prev = c;
            end += (int)used;
        }
        if (end < n && t[end] == '\n') { // satir sonu
            p = end + 1;
            if (p >= n) {
                if (lines < max) starts[lines++] = p;
                break;
            }
            continue;
        }
        if (end >= n) {
            p = n;
            break;
        }
        p = last_space >= 0 ? last_space + 1 : end; // bosluktan sonra ya da harf sinirinda
    }
    starts[lines] = n;
    return lines;
}
static int ShAreaLineOf(const int* starts, int lines, int pos) {
    int line = 0;
    while (line + 1 < lines && starts[line + 1] <= pos) ++line;
    return line;
}
// Satir sonu (gorunen son bayt; '\n' haric).
static int ShAreaLineEnd(const char* t, const int* starts, int lines, int line) {
    int end = line + 1 < lines ? starts[line + 1] : (int)strlen(t);
    if (end > starts[line] && t[end - 1] == '\n') --end;
    return end;
}
// Satirdaki x'e en yakin bayt konumu.
static int ShAreaHitLine(int font, f32 size, const char* t, const int* starts, int lines, int line, f32 x) {
    int a = starts[line], b = ShAreaLineEnd(t, starts, lines, line), best = a;
    f32 best_d = fabsf(x), cx = 0;
    u32 prev = 0;
    for (int p = a; p < b;) {
        size_t used;
        u32 c = MagUTF8(t + p, (size_t)(b - p), &used);
        if (!used) used = 1;
        cx += ShAdvance(font, size, prev, c);
        prev = c;
        p += (int)used;
        f32 d = fabsf(x - cx);
        if (d < best_d) best_d = d, best = p;
    }
    // Kaydirilan satirin sonundaki bosluk bir sonraki satirin basidir: imlec bosluktan once kalir.
    if (best == b && line + 1 < lines && b > a && t[b - 1] == ' ' && starts[line + 1] == b) best = ShUtf8Prev(t, b);
    return best;
}
static bool ShWordChar(char c) {
    return (u8)c >= 0x80 || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
static int ShWordLeft(const char* t, int i) {
    while (i > 0 && !ShWordChar(t[ShUtf8Prev(t, i)])) i = ShUtf8Prev(t, i);
    while (i > 0 && ShWordChar(t[ShUtf8Prev(t, i)])) i = ShUtf8Prev(t, i);
    return i;
}
static int ShWordRight(const char* t, int i) {
    while (t[i] && ShWordChar(t[i])) i = ShUtf8Next(t, i);
    while (t[i] && !ShWordChar(t[i])) i = ShUtf8Next(t, i);
    return i;
}
static void ShAreaDelete(int a, int b) {
    if (a > b) {
        int k = a;
        a = b, b = k;
    }
    int n = (int)strlen(sha.text);
    if (a < 0) a = 0;
    if (b > n) b = n;
    if (a >= b) return;
    ShAreaNote(a, b - a, "", 0);
    memmove(sha.text + a, sha.text + b, (size_t)(n - b + 1));
    sha.caret = sha.anchor = a;
}
static void ShAreaInsert(const char* s, bool multiline) {
    ShAreaDelete(sha.anchor, sha.caret);
    static char clean[SH_AREA_BYTES];
    int k = 0;
    for (const char* p = s; *p && k < (int)sizeof(clean) - 1; ++p) {
        char c = *p;
        if (c == '\r') continue;
        if ((c == '\n' && !multiline) || c == '\t') c = ' ';
        clean[k++] = c;
    }
    clean[k] = 0;
    int n = (int)strlen(sha.text), room = (int)sha.cap - 1 - n;
    if (room <= 0) return;
    if (k > room) { // sigan kadar, harf sinirinda
        k = room;
        while (k > 0 && ((u8)clean[k] & 0xC0) == 0x80) --k;
        clean[k] = 0;
    }
    ShAreaNote(sha.caret, 0, clean, k);
    memmove(sha.text + sha.caret + k, sha.text + sha.caret, (size_t)(n - sha.caret + 1));
    memcpy(sha.text + sha.caret, clean, (size_t)k);
    sha.caret += k;
    sha.anchor = sha.caret;
}
// Gerekli yukseklik (min..max satir).
static f32 ShAreaHeight(f32 size, f32 width, const char* text, int min_lines, int max_lines) {
    static int starts[SH_AREA_LINES + 1];
    int lines = ShAreaWrap(SH_FONT_BODY, size, width - ShDp(12), text, starts, SH_AREA_LINES);
    if (lines < min_lines) lines = min_lines;
    if (lines > max_lines) lines = max_lines;
    return (f32)lines * ShLineHeight(size) + ShDp(8);
}
// Alan cizilmeden odak gitti: yazilacak metin (cagiran hedefine yazar). Donus: vardi.
static bool ShAreaPending(uint64_t* id, char* out, size_t cap) {
    if (!sha.id || shu.focus == sha.id) return false;
    *id = sha.id;
    strncpy_s(out, cap, sha.text, _TRUNCATE);
    sha.id = 0;
    return true;
}
// Baska yere tiklandi: odak birakilir, yazi ayni karede kendi hedefine yazilir (secim fare birakilinca degisir).
static void ShAreaLeave(uint64_t id, ShRect r) {
    if (shu.in.pressed && shu.focus == id && !ShHover(r)) shu.focus = 0;
}
// Kod: satirin basi; secili satirlari iceri / disari alir (Tab, Shift+Tab); yeni satirin girintisi.
static int ShAreaLineStart(int at) {
    while (at > 0 && sha.text[at - 1] != '\n') --at;
    return at;
}
static void ShAreaIndent(bool out) {
    int a = sha.anchor < sha.caret ? sha.anchor : sha.caret, b = sha.anchor < sha.caret ? sha.caret : sha.anchor;
    const int first = ShAreaLineStart(a);
    for (int at = ShAreaLineStart(b > a && sha.text[b - 1] == '\n' ? b - 1 : b);; at = ShAreaLineStart(at - 1)) { // sondan basa
        int n = 0;
        while (n < 4 && sha.text[at + n] == ' ') ++n;
        if (out && n) ShAreaDelete(at, at + n), b -= n;
        if (!out && sha.text[at] != '\n' && sha.text[at]) sha.caret = sha.anchor = at, ShAreaInsert("    ", true), b += 4;
        if (at <= first || at == 0) break;
    }
    if (b < first) b = first;
    sha.anchor = first, sha.caret = b;
}
static bool ShAreaClosed(char c) { // imlecin onundeki ')' ya da '"' satirda zaten dengeli: yazinca ustunden gecilir
    if ((c != ')' && c != '"') || sha.anchor != sha.caret || sha.text[sha.caret] != c) return false;
    int open = 0, close = 0;
    for (int i = ShAreaLineStart(sha.caret); sha.text[i] && sha.text[i] != '\n'; ++i) open += sha.text[i] == (c == ')' ? '(' : c), close += sha.text[i] == ')';
    return c == ')' ? open == close : open % 2 == 0;
}
static void ShAreaNewLine(void) { // girinti surer; '{' ile '}' arasinda blok acilir
    ShAreaDelete(sha.anchor, sha.caret);
    const int at = sha.caret, line = ShAreaLineStart(at);
    char text[160] = "\n";
    int n = 0;
    while (line + n < at && sha.text[line + n] == ' ' && n < 120) ++n;
    int k = at;
    while (k > line && sha.text[k - 1] == ' ') --k;
    const bool open = k > line && sha.text[k - 1] == '{';
    memset(text + 1, ' ', (size_t)(n + (open ? 4 : 0)));
    text[1 + n + (open ? 4 : 0)] = 0;
    ShAreaInsert(text, true);
    if (open && sha.text[sha.caret] == '}') {
        const int here = sha.caret;
        text[1 + n] = 0;
        ShAreaInsert(text, true);
        sha.caret = sha.anchor = here;
    }
}
static int ShTextArea(uint64_t id, ShRect r, char* value, size_t cap, f32 size, int flags, const char* placeholder) {
    const ShTheme* t = &shu.theme;
    bool multiline = (flags & SH_AREA_MULTILINE) != 0, hover = ShHover(r);
    int result = SH_AREA_NONE;
    if (hover && shu.in.pressed) shu.focus = id;
    bool focused = shu.focus == id;
    if (sha.id == id && !focused) { // odak gitti: yaz
        strncpy_s(value, cap, sha.text, _TRUNCATE);
        sha.id = 0;
        result = SH_AREA_COMMIT;
    }
    bool started = false;
    if (focused && sha.id != id) {
        if (shh.id != id || strcmp(sha.text, value)) ShAreaForget(id); // metin baska yerde degisti: eski adimlar gecersiz
        sha.id = id, sha.code = (flags & SH_AREA_CODE) != 0, sha.changed = false;
        strncpy_s(sha.text, sizeof(sha.text), value, _TRUNCATE);
        sha.cap = cap < sizeof(sha.text) ? cap : sizeof(sha.text);
        sha.caret = sha.anchor = (int)strlen(sha.text);
        sha.scroll = (flags & SH_AREA_CODE) ? sh_code.scroll : 0;
        if ((flags & SH_AREA_CODE) && sh_code.found_b > sh_code.found_a && sh_code.found_b <= sha.caret) // aramadan donus: bulunan secili
            sha.anchor = sh_code.found_a, sha.caret = sh_code.found_b;
        sh_code.found_a = sh_code.found_b = 0;
        sha.selecting = false;
        started = true;
    }
    f32 pad = ShDp(6), lh = ShLineHeight(size);
    bool code = (flags & SH_AREA_CODE) != 0;
    f32 gutter = code ? ShDp(44) : 0;
    ShRect inner = {r.x + pad + gutter, r.y + ShDp(4), r.w - 2 * pad - gutter, r.h - ShDp(8)};
    static int starts[SH_AREA_LINES + 1];
    if (code && sh_code.goto_line > 0 && sha.id == id) { // satira git (odak alininca)
        int line = 1, at = 0;
        while (sha.text[at] && line < sh_code.goto_line)
            if (sha.text[at++] == '\n') ++line;
        sha.caret = sha.anchor = at;
        sh_code.goto_line = -sh_code.goto_line; // asagida kaydirilir
    } else if (code && sh_code.goto_line > 0)
        shu.focus = id;
    const char* shown = focused ? sha.text : value;
    int lines = ShAreaWrap(SH_FONT_BODY, size, inner.w, shown, starts, SH_AREA_LINES);
    if (focused) {
        ShInput* in = &shu.in;
        bool moved = false, edited = false;
        // Fare: tikla imleci koyar (Shift: secimi uzatir), cift tik kelimeyi secer, surukle secer.
        if (hover && in->pressed) {
            int line = (int)floorf((in->my - inner.y + sha.scroll) / lh);
            line = line < 0 ? 0 : line >= lines ? lines - 1 : line;
            int at = ShAreaHitLine(SH_FONT_BODY, size, sha.text, starts, lines, line, in->mx - inner.x);
            if (in->double_click && !started) {
                sha.anchor = at, sha.caret = at;
                while (sha.anchor > 0 && ShWordChar(sha.text[ShUtf8Prev(sha.text, sha.anchor)]))
                    sha.anchor = ShUtf8Prev(sha.text, sha.anchor);
                while (sha.text[sha.caret] && ShWordChar(sha.text[sha.caret])) sha.caret = ShUtf8Next(sha.text, sha.caret);
            } else {
                sha.caret = at;
                if (!in->shift) sha.anchor = at;
                sha.selecting = true;
            }
        } else if (sha.selecting && in->down) {
            int line = (int)floorf((in->my - inner.y + sha.scroll) / lh);
            line = line < 0 ? 0 : line >= lines ? lines - 1 : line;
            sha.caret = ShAreaHitLine(SH_FONT_BODY, size, sha.text, starts, lines, line, in->mx - inner.x);
            moved = true;
        }
        if (!in->down) sha.selecting = false;
        // Klavye.
        int n = (int)strlen(sha.text), line = ShAreaLineOf(starts, lines, sha.caret);
        if (in->select_all) sha.anchor = 0, sha.caret = n;
        if (in->copy || in->cut) {
            int a = sha.anchor < sha.caret ? sha.anchor : sha.caret, b = sha.anchor < sha.caret ? sha.caret : sha.anchor;
            if (b > a) ShClipSet(sha.text + a, b - a);
            if (in->cut && b > a) ShAreaGroup(0), ShAreaDelete(a, b), edited = true;
        }
        if (in->paste) {
            static char clip[SH_AREA_BYTES];
            if (ShClipGet(clip, sizeof(clip))) ShAreaGroup(0), ShAreaInsert(clip, multiline), ShAreaGroup(0), edited = true;
        }
        for (int i = 0; i < in->char_count; ++i) {
            u32 c = in->chars[i];
            if (c < 32 || c == 127) continue;
            char utf8[5] = {0};
            if (c < 0x80)
                utf8[0] = (char)c;
            else if (c < 0x800)
                utf8[0] = (char)(0xC0 | (c >> 6)), utf8[1] = (char)(0x80 | (c & 63));
            else if (c < 0x10000)
                utf8[0] = (char)(0xE0 | (c >> 12)), utf8[1] = (char)(0x80 | ((c >> 6) & 63)), utf8[2] = (char)(0x80 | (c & 63));
            else
                utf8[0] = (char)(0xF0 | (c >> 18)), utf8[1] = (char)(0x80 | ((c >> 12) & 63)),
                utf8[2] = (char)(0x80 | ((c >> 6) & 63)), utf8[3] = (char)(0x80 | (c & 63));
            ShAreaGroup(1);
            if (code && c == '}' && sha.anchor == sha.caret) { // satirda yalniz girinti varsa blok disina cikar
                const int first = ShAreaLineStart(sha.caret);
                int k = first;
                while (k < sha.caret && sha.text[k] == ' ') ++k;
                if (k == sha.caret && k - first >= 4) ShAreaDelete(sha.caret - 4, sha.caret);
            }
            if (code && c < 0x80 && ShAreaClosed((char)c)) {
                sha.caret = sha.anchor = sha.caret + 1;
                moved = true;
                continue;
            }
            ShAreaInsert(utf8, multiline);
            shh.caret = sha.caret;
            if (c == ' ') shh.mode = 0; // sozcuk sozcuk geri alinir
            edited = true;
        }
        if (in->backspace) {
            ShAreaGroup(in->ctrl ? 0 : 2);
            if (sha.anchor != sha.caret)
                ShAreaDelete(sha.anchor, sha.caret);
            else
                ShAreaDelete(in->ctrl ? ShWordLeft(sha.text, sha.caret) : ShUtf8Prev(sha.text, sha.caret), sha.caret);
            edited = true;
        }
        if (in->del) {
            ShAreaGroup(in->ctrl ? 0 : 2);
            if (sha.anchor != sha.caret)
                ShAreaDelete(sha.anchor, sha.caret);
            else
                ShAreaDelete(sha.caret, in->ctrl ? ShWordRight(sha.text, sha.caret) : ShUtf8Next(sha.text, sha.caret));
            edited = true;
        }
        if (in->left || in->right) {
            int a = sha.anchor < sha.caret ? sha.anchor : sha.caret, b = sha.anchor < sha.caret ? sha.caret : sha.anchor;
            if (!in->shift && a != b)
                sha.caret = in->left ? a : b;
            else if (in->left)
                sha.caret = in->ctrl ? ShWordLeft(sha.text, sha.caret) : ShUtf8Prev(sha.text, sha.caret);
            else
                sha.caret = in->ctrl ? ShWordRight(sha.text, sha.caret) : ShUtf8Next(sha.text, sha.caret);
            if (!in->shift) sha.anchor = sha.caret;
            moved = true;
        }
        if (in->home || in->end) {
            sha.caret = in->ctrl ? (in->home ? 0 : n) : in->home ? starts[line] : ShAreaLineEnd(sha.text, starts, lines, line);
            if (!in->shift) sha.anchor = sha.caret;
            moved = true;
        }
        if ((in->up || in->down_key) && !edited) {
            f32 x = ShSpanWidth(SH_FONT_BODY, size, sha.text, starts[line], sha.caret);
            int to = line + (in->up ? -1 : 1);
            if (to >= 0 && to < lines)
                sha.caret = ShAreaHitLine(SH_FONT_BODY, size, sha.text, starts, lines, to, x);
            else
                sha.caret = to < 0 ? 0 : n;
            if (!in->shift) sha.anchor = sha.caret;
            moved = true;
        }
        if (code && in->tab) {
            const int a = sha.anchor < sha.caret ? sha.anchor : sha.caret, b = sha.anchor < sha.caret ? sha.caret : sha.anchor;
            ShAreaGroup(0);
            if (in->shift || memchr(sha.text + a, '\n', (size_t)(b - a))) ShAreaIndent(in->shift);
            else ShAreaInsert("    ", true);
            edited = true;
            in->tab = false;
        }
        if (in->enter) {
            if (multiline && !in->ctrl) {
                ShAreaGroup(0);
                if (code) ShAreaNewLine();
                else ShAreaInsert("\n", true);
                edited = true;
            } else { // yaz ve birak
                strncpy_s(value, cap, sha.text, _TRUNCATE);
                sha.id = 0;
                shu.focus = 0;
                result = SH_AREA_COMMIT;
            }
        }
        if (in->escape) {
            sha.id = 0;
            shu.focus = 0;
            result = SH_AREA_CANCEL;
        }
        shh.caret = sha.caret;
        if (sha.changed) edited = true, sha.changed = false;
        // Alanin tuslari baska kisayola gitmesin.
        in->char_count = 0;
        in->enter = in->escape = in->backspace = in->del = in->left = in->right = in->home = in->end = false;
        in->up = in->down_key = in->copy = in->paste = in->cut = in->select_all = in->duplicate = false;
        if (sha.id == id) {
            if (edited && result == SH_AREA_NONE) result = SH_AREA_EDIT;
            shown = sha.text;
            lines = ShAreaWrap(SH_FONT_BODY, size, inner.w, shown, starts, SH_AREA_LINES);
            f32 content = (f32)lines * lh, most = fmaxf(0, content - inner.h);
            if (hover && in->wheel && most > 0) {
                sha.scroll -= in->wheel * lh * 3;
                in->wheel = 0;
            }
            if (moved || edited) { // imlec gorunur kalsin
                f32 cy = (f32)ShAreaLineOf(starts, lines, sha.caret) * lh;
                if (cy < sha.scroll) sha.scroll = cy;
                if (cy + lh > sha.scroll + inner.h) sha.scroll = cy + lh - inner.h;
            }
            if (code && sh_code.goto_line < 0) { // gidilen satir ortada
                sha.scroll = (f32)ShAreaLineOf(starts, lines, sha.caret) * lh - inner.h * 0.4f;
                sh_code.goto_line = 0;
            }
            sha.scroll = sha.scroll < 0 ? 0 : sha.scroll > most ? most : sha.scroll;
        } else {
            shown = value;
            lines = ShAreaWrap(SH_FONT_BODY, size, inner.w, shown, starts, SH_AREA_LINES);
        }
    }
    bool editing = sha.id == id && shu.focus == id;
    if (code) { // odakta degilken: teker ve arama
        const f32 most = fmaxf(0, (f32)lines * lh - inner.h);
        if (editing) sh_code.scroll = sha.scroll;
        else if (hover && shu.in.wheel) sh_code.scroll -= shu.in.wheel * lh * 3, shu.in.wheel = 0;
        if (!editing && sh_code.reveal > 0) {
            const f32 y = (f32)ShAreaLineOf(starts, lines, sh_code.reveal - 1) * lh;
            if (y < sh_code.scroll || y + lh > sh_code.scroll + inner.h) sh_code.scroll = y - inner.h * 0.4f;
            sh_code.reveal = 0;
        }
        sh_code.scroll = sh_code.scroll > most ? most : sh_code.scroll;
        if (sh_code.scroll < 0) sh_code.scroll = 0;
    }
    f32 scroll = editing ? sha.scroll : code ? sh_code.scroll : 0;
    ShFillRound(r, 5, editing ? t->accent : hover ? t->hover : t->border);
    ShFillRound(ShInset(r, 1), 4, t->bg);
    if (!shown[0] && !editing && placeholder) ShTextAt(SH_FONT_BODY, inner.x, inner.y, size, t->dim, placeholder);
    int a = editing ? (sha.anchor < sha.caret ? sha.anchor : sha.caret) : 0,
        b = editing ? (sha.anchor < sha.caret ? sha.caret : sha.anchor) : 0;
    if (code && !editing) a = sh_code.found_a, b = sh_code.found_b;
    if (code) sh_code.clicked_line = 0;
    int logical = 1, block = 0; // block: /* yorumu satirdan satira
    for (int i = 0; i < lines; ++i) {
        if (code && i > 0 && shown[starts[i] - 1] == '\n') ++logical;
        f32 y = inner.y + (f32)i * lh - scroll;
        int s = starts[i], e = ShAreaLineEnd(shown, starts, lines, i);
        if (y < inner.y - 0.5f || y + lh > inner.y + inner.h + 0.5f) {
            if (code) ShCodeLine(SH_FONT_BODY, inner.x, y, size, shown, s, e, &block, false);
            continue;
        }
        if (code) { // oluk: numara, isaret, vurgu; olukta tik
            bool first = i == 0 || shown[starts[i] - 1] == '\n';
            ShRect row = {r.x + ShDp(2), y, r.w - ShDp(4), lh};
            if (logical == sh_code.error_line) ShFill(row, 0x4A2328);
            else if (logical == sh_code.hit_line) ShFill(row, 0x4A4220);
            if (first) {
                char number[16];
                snprintf(number, sizeof(number), "%d", logical);
                ShTextAt(SH_FONT_BODY, r.x + gutter - ShDp(4) - ShTextWidth(SH_FONT_BODY, number, size * 0.85f), y + lh * 0.08f, size * 0.85f, t->dim, number);
                for (int k = 0; k < sh_code.mark_count; ++k)
                    if (sh_code.marks[k] == logical) ShFillRound((ShRect){r.x + ShDp(4), y + lh * 0.5f - ShDp(4), ShDp(8), ShDp(8)}, ShDp(4), 0xE06C75);
                ShRect gut = {r.x, y, gutter + pad, lh};
                if (shu.in.pressed && ShHover(gut)) sh_code.clicked_line = logical;
            }
        }
        if (b > a && b > s && a < e + (shown[e] == '\n' ? 1 : 0)) { // secim
            int x0 = a > s ? a : s, x1 = b < e ? b : e;
            f32 left = inner.x + ShSpanWidth(SH_FONT_BODY, size, shown, s, x0),
                right = inner.x + ShSpanWidth(SH_FONT_BODY, size, shown, s, x1);
            if (b > e && shown[e] == '\n') right += ShDp(4);
            ShFill((ShRect){left, y, fmaxf(1, right - left), lh}, t->accent_soft);
        }
        if (code) {
            ShCodeLine(SH_FONT_BODY, inner.x, y, size, shown, s, e, &block, true);
            continue;
        }
        char part[1024];
        int len = e - s < (int)sizeof(part) - 1 ? e - s : (int)sizeof(part) - 1;
        memcpy(part, shown + s, (size_t)len);
        part[len] = 0;
        ShTextAt(SH_FONT_BODY, inner.x, y, size, t->text, part);
    }
    if (code) {
        sh_code.caret_line = 0;
        if (editing) {
            sh_code.caret_line = 1;
            for (int k = 0; k < sha.caret && sha.text[k]; ++k) sh_code.caret_line += sha.text[k] == '\n';
        }
    }
    if (editing) {
        int line = ShAreaLineOf(starts, lines, sha.caret);
        f32 y = inner.y + (f32)line * lh - scroll;
        if (code) sh_code.caret_x = inner.x + ShSpanWidth(SH_FONT_BODY, size, sha.text, starts[line], sha.caret), sh_code.caret_y = y, sh_code.caret_h = lh;
        if (y >= inner.y - 0.5f && y + lh <= inner.y + inner.h + 0.5f)
            ShFill((ShRect){inner.x + ShSpanWidth(SH_FONT_BODY, size, sha.text, starts[line], sha.caret), y + ShDp(2), 1,
                            lh - ShDp(4)},
                   t->accent);
    }
    return result;
}
