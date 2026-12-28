// Yeni editor kabugunun arayuz cekirdegi (Asama 25.1a).
//
// Arayuz motorun kendi cizimiyle cizilir: dikdortgenler motorun Rect'i, yazilar TrueType glifleri (stb_truetype, motorun
// MagFontBlend karistirmasi) ile bir GameOffscreenBuffer'a yazilir. Bu dosya pencere (HWND) bilmez: girdi ShInput ile gelir,
// boylece testler pencere acmadan ayni kareyi cizer ve altin goruntuyle karsilastirir.
//
// Anlik (immediate) arayuz: her kare butun denetimler yeniden cizilir; bir denetim kendi kimligiyle (ShId) uzerine gelme,
// basili tutma ve odak durumunu tasir. Butun olculer "dp" (96 DPI'deki piksel) cinsindendir ve shu.scale ile carpilir.

typedef struct {
    f32 x, y, w, h;
} ShRect;

typedef struct {
    f32 mx, my, wheel;
    bool inside, down, pressed, released, double_click;
    u32 chars[32];
    int char_count;
    bool enter, escape, backspace, up, down_key, tab, ctrl_p;
    bool rdown, rpressed, undo, redo; // sag tus (kaydirma), Ctrl+Z / Ctrl+Y (25.4a)
    bool left, right, home, end, del; // 25.4d: oklar, Home/End, Delete
    bool shift, ctrl, alt; // basili degistiriciler
    bool copy, paste, duplicate; // Ctrl+C / Ctrl+V / Ctrl+D
    bool group; // Ctrl+G (Shift: coz)
    bool cut, select_all, find; // 25.6a: Ctrl+X / Ctrl+A / Ctrl+F
    bool save; // 25.8: Ctrl+S
    bool f2; // 27.5b: yeniden adlandir
    bool play, play_room, help; // F5, Shift+F5, F1
    bool mdown, mpressed; // orta tus (tuvali kaydirma)
    bool complete; // Ctrl+Bosluk: kodda oneri listesi
} ShInput;

typedef struct {
    u32 bg, panel, panel_alt, header, border, text, dim, accent, accent_soft, accent_text, hover, pressed, danger;
} ShTheme;

typedef struct {
    u32 code;
    int px, w, h, xoff, yoff;
    u8* alpha;
} ShGlyph;

enum { SH_GLYPHS = 1536 };

typedef struct {
    bool ok;
    u8* data;
    stbtt_fontinfo info;
    ShGlyph cache[SH_GLYPHS];
    int cached;
} ShFont;

// SYMBOL: yalniz eksik simgeler icin yedek (25.6a). ICON: Windows'un simge yazi tipi (Segoe Fluent Icons; Windows 10'da
// ayni kodlarla Segoe MDL2 Assets). BOLD yari kalin (Segoe UI Semibold): basliklar ve secili ogeler.
enum { SH_FONT_BODY, SH_FONT_BOLD, SH_FONT_SYMBOL, SH_FONT_ICON, SH_FONTS };
enum { SH_BUTTON_NORMAL, SH_BUTTON_PRIMARY, SH_BUTTON_QUIET };
enum { SH_ALIGN_LEFT, SH_ALIGN_CENTER, SH_ALIGN_RIGHT };
// Simge kodlari (Segoe Fluent Icons; scratchpad tablosuyla gozle dogrulandi).
enum {
    SHI_MENU = 0xE700, SHI_ADD = 0xE710, SHI_CLOSE = 0xE711, SHI_MORE = 0xE712, SHI_SETTINGS = 0xE713, SHI_PEOPLE = 0xE716,
    SHI_SEARCH = 0xE721, SHI_CAMERA = 0xE722, SHI_BACK = 0xE72B, SHI_CHECK = 0xE73E, SHI_DELETE = 0xE74D, SHI_SAVE = 0xE74E,
    SHI_PLAY = 0xE768, SHI_PAUSE = 0xE769, SHI_STOP = 0xE71A, SHI_PREVIOUS = 0xE892, SHI_NEXT = 0xE893, SHI_REWIND = 0xEB9E,
    SHI_CHEVRON_LEFT = 0xE76B, SHI_CHEVRON_RIGHT = 0xE76C, SHI_CHEVRON_DOWN = 0xE70D, SHI_CHEVRON_UP = 0xE70E, SHI_UNDO = 0xE7A7,
    SHI_REDO = 0xE7A6, SHI_DOCUMENT = 0xE8A5, SHI_FOLDER = 0xE8B7, SHI_FOLDER_OPEN = 0xE838, SHI_CHAT = 0xE8F2,
    SHI_PERSON = 0xE77B, SHI_HOME = 0xE80F, SHI_LIST = 0xE8FD, SHI_CODE = 0xE943, SHI_MUSIC = 0xE8D6, SHI_VOLUME = 0xE767,
    SHI_GAME = 0xE7FC, SHI_PALETTE = 0xE790, SHI_EDIT = 0xE70F, SHI_BRUSH = 0xE771, SHI_PICTURE = 0xE91B, SHI_LAYERS = 0xE81E,
    SHI_EYE = 0xE890, SHI_EYE_OFF = 0xED1A, SHI_LOCK = 0xE72E, SHI_UNLOCK = 0xE785, SHI_INFO = 0xE946, SHI_ERROR = 0xE783,
    SHI_WARNING = 0xE7BA, SHI_GRID = 0xE80A, SHI_MONITOR = 0xE7F4, SHI_FLAG = 0xE7C1, SHI_CHECKLIST = 0xE9D5, SHI_BOOK = 0xE736,
    SHI_WALK = 0xE805, SHI_TRANSLATE = 0xE8C1, SHI_CUBE = 0xF158, SHI_BOX = 0xE7B8, SHI_ZOOM_IN = 0xE8A3, SHI_ZOOM_OUT = 0xE71F,
    SHI_FONT = 0xE8D2, SHI_SUN = 0xE9A9, SHI_FIRE = 0xECAD, SHI_BUG = 0xEBE8, SHI_BOLT = 0xE945, SHI_RULER = 0xEB3C,
    SHI_VIDEO = 0xE714, SHI_NEW_WINDOW = 0xE8A7, SHI_REFRESH = 0xE72C, SHI_STAR = 0xE734, SHI_KEY = 0xE8D7,
    SHI_FULLSCREEN = 0xE740, SHI_BELL = 0xEA8F, SHI_COPY = 0xE8C8, SHI_TARGET = 0xF272, SHI_MUTE = 0xE74F
};

static struct {
    ShFont fonts[SH_FONTS];
    ShTheme theme;
    f32 scale; // 1.0 = 96 DPI
    ShInput in;
    uint64_t hot, active, focus; // uzerine gelinen, basili tutulan, klavye odagi
    f32 drag_start, drag_value; // ayirici surukleme baslangici
    int overflow; // kutusuna sigmayan metin sayisi (testler 0 bekler)
    char overflow_text[96]; // karede ilk sigmayan metin (test hatasinda hangisi oldugu gorulsun)
    bool no_text; // yazisiz cizim: altin goruntu yazi tipi surumunden bagimsiz kalir (testler)
    GameOffscreenBuffer* target;
} shu;

// Koyu tema (5 Kasim 2026 yeniden tasarim): notr griler, tek vurgu rengi MAG pirinci. Paneller zeminden bir ton acik,
// aralarinda zemin rengi bosluk; secim notr gri + pirinc cizgi (kahverengi dolgu yok). Kontrast: dim / panel 5.6:1.
static void ShThemeDefault(ShTheme* t) {
    t->bg = 0x141414;
    t->panel = 0x1E1E1E;
    t->panel_alt = 0x272727;
    t->header = 0x141414;
    t->border = 0x343434;
    t->text = 0xE3E3E3;
    t->dim = 0x9A9A9A;
    t->accent = 0xC9A25F;
    t->accent_soft = 0x363636;
    t->accent_text = 0x1A1307;
    t->hover = 0x303030;
    t->pressed = 0x3A3A3A;
    t->danger = 0xE5534B;
}
// Iki rengin karisimi (k: 0 a, 1 b).
static u32 ShMix(u32 a, u32 b, f32 k) {
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    u32 out = 0;
    for (int s = 0; s <= 16; s += 8) {
        f32 ca = (f32)((a >> s) & 255), cb = (f32)((b >> s) & 255);
        out |= (u32)(ca + (cb - ca) * k + 0.5f) << s;
    }
    return out;
}

static f32 ShDp(f32 v) {
    return v * shu.scale;
}

static uint64_t ShId(const char* text, int index) {
    uint64_t h = UINT64_C(1469598103934665603);
    for (const char* p = text; *p; ++p) {
        h ^= (u8)*p;
        h *= UINT64_C(1099511628211);
    }
    h ^= (uint64_t)(index + 1) * UINT64_C(0x9E3779B97F4A7C15);
    return h ? h : 1;
}

// --- Yazi tipi ---------------------------------------------------------------------------------------------------------

static bool ShFontLoad(ShFont* f, const wchar_t* name) {
    if (f->ok) return true;
    wchar_t path[MAX_PATH], windows[MAX_PATH];
    if (!GetEnvironmentVariableW(L"WINDIR", windows, MAX_PATH)) return false;
    swprintf_s(path, MAX_PATH, L"%ls\\Fonts\\%ls", windows, name);
    FILE* file = NULL;
    if (_wfopen_s(&file, path, L"rb") || !file) return false;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    if (size <= 0 || size > 32 * 1024 * 1024) {
        fclose(file);
        return false;
    }
    f->data = malloc((size_t)size);
    bool ok = f->data && fread(f->data, 1, (size_t)size, file) == (size_t)size;
    fclose(file);
    int offset = ok ? stbtt_GetFontOffsetForIndex(f->data, 0) : -1;
    if (!ok || offset < 0 || !stbtt_InitFont(&f->info, f->data, offset)) {
        free(f->data);
        f->data = NULL;
        return false;
    }
    f->ok = true;
    return true;
}

static bool ShFontsLoad(void) {
    bool body = ShFontLoad(&shu.fonts[SH_FONT_BODY], L"segoeui.ttf") || ShFontLoad(&shu.fonts[SH_FONT_BODY], L"arial.ttf");
    bool bold = ShFontLoad(&shu.fonts[SH_FONT_BOLD], L"seguisb.ttf") || ShFontLoad(&shu.fonts[SH_FONT_BOLD], L"segoeuib.ttf") ||
                ShFontLoad(&shu.fonts[SH_FONT_BOLD], L"arialbd.ttf");
    if (!bold && body) shu.fonts[SH_FONT_BOLD] = shu.fonts[SH_FONT_BODY];
    ShFontLoad(&shu.fonts[SH_FONT_SYMBOL], L"seguisym.ttf"); // ▾ ▸ ★ ⚠ ⟲ ⟳ ✓ ✕ Segoe UI'da yok
    if (!ShFontLoad(&shu.fonts[SH_FONT_ICON], L"SegoeIcons.ttf")) ShFontLoad(&shu.fonts[SH_FONT_ICON], L"segmdl2.ttf");
    return body;
}
// Harfin cizilecegi yazi tipi: kendisinde yoksa simge yedegi (yoksa kendisi, .notdef kutusu).
static ShFont* ShFontFor(ShFont* f, u32 c) {
    if (c < 0x2000 || stbtt_FindGlyphIndex(&f->info, (int)c)) return f;
    ShFont* symbol = &shu.fonts[SH_FONT_SYMBOL];
    return symbol->ok && stbtt_FindGlyphIndex(&symbol->info, (int)c) ? symbol : f;
}

static const ShGlyph* ShGlyphOf(ShFont* f, u32 code, int px) {
    for (int i = 0; i < f->cached; ++i)
        if (f->cache[i].code == code && f->cache[i].px == px) return &f->cache[i];
    static ShGlyph scratch;
    ShGlyph* g = f->cached < SH_GLYPHS ? &f->cache[f->cached++] : &scratch;
    if (g == &scratch && scratch.alpha) {
        STBTT_free(scratch.alpha, NULL);
        scratch.alpha = NULL;
    }
    g->code = code;
    g->px = px;
    g->alpha = stbtt_GetCodepointBitmap(&f->info, 0, stbtt_ScaleForPixelHeight(&f->info, (float)px), (int)code, &g->w, &g->h,
                                        &g->xoff, &g->yoff);
    return g;
}

// size: dp cinsinden yazi boyu.
static f32 ShTextWidth(int font, const char* text, f32 size) {
    ShFont* f = &shu.fonts[font];
    if (!f->ok || !text) return 0;
    f32 width = 0;
    u32 prev = 0;
    ShFont* prev_font = NULL;
    size_t n = strlen(text);
    for (size_t i = 0; i < n;) {
        size_t used;
        u32 c = MagUTF8(text + i, n - i, &used);
        if (!used) break;
        i += used;
        ShFont* g = ShFontFor(f, c);
        f32 scale = stbtt_ScaleForPixelHeight(&g->info, ShDp(size));
        int advance, lsb;
        stbtt_GetCodepointHMetrics(&g->info, (int)c, &advance, &lsb);
        width += (f32)advance * scale;
        if (prev && g == prev_font) width += (f32)stbtt_GetCodepointKernAdvance(&g->info, (int)prev, (int)c) * scale;
        prev = c;
        prev_font = g;
    }
    return width;
}

static f32 ShLineHeight(f32 size) {
    return ShDp(size) * 1.35f;
}

// x, y: metin kutusunun sol ustu (piksel).
static void ShTextAt(int font, f32 x, f32 y, f32 size, u32 color, const char* text) {
    ShFont* f = &shu.fonts[font];
    if (!f->ok || !text || shu.no_text) return;
    int px = (int)lroundf(ShDp(size));
    if (px < 4) return;
    f32 scale = stbtt_ScaleForPixelHeight(&f->info, (float)px);
    int ascent, descent, gap;
    stbtt_GetFontVMetrics(&f->info, &ascent, &descent, &gap);
    f32 baseline = y + (f32)ascent * scale;
    u32 prev = 0;
    ShFont* prev_font = NULL;
    size_t n = strlen(text);
    for (size_t i = 0; i < n;) {
        size_t used;
        u32 c = MagUTF8(text + i, n - i, &used);
        if (!used) break;
        i += used;
        ShFont* gf = ShFontFor(f, c);
        f32 gs = gf == f ? scale : stbtt_ScaleForPixelHeight(&gf->info, (float)px);
        if (prev && gf == prev_font) x += (f32)stbtt_GetCodepointKernAdvance(&gf->info, (int)prev, (int)c) * gs;
        if (c != ' ') {
            const ShGlyph* g = ShGlyphOf(gf, c, px);
            if (g->alpha)
                MagFontBlend((int)floorf(x) + g->xoff, (int)floorf(baseline) + g->yoff, g->w, g->h, g->alpha, g->w, color);
        }
        int advance, lsb;
        stbtt_GetCodepointHMetrics(&gf->info, (int)c, &advance, &lsb);
        x += (f32)advance * gs;
        prev = c;
        prev_font = gf;
    }
}

// Tek satiri kutuya yerlestirir; sigmazsa "…" ile kisaltir ve sayar.
static void ShTextIn(int font, ShRect r, f32 size, u32 color, const char* text, int align) {
    if (!text) return;
    char line[512];
    strncpy_s(line, sizeof(line), text, _TRUNCATE); // uzun metin cokertmez (25.6a)
    f32 width = ShTextWidth(font, line, size);
    if (width > r.w) {
        if (!shu.overflow++) strncpy_s(shu.overflow_text, sizeof(shu.overflow_text), line, _TRUNCATE);
        size_t n = strlen(line);
        while (n > 0) {
            do {
                --n;
            } while (n > 0 && ((u8)line[n] & 0xC0) == 0x80);
            line[n] = 0;
            char trial[520];
            sprintf_s(trial, sizeof(trial), "%s…", line);
            if (ShTextWidth(font, trial, size) <= r.w) {
                strncpy_s(line, sizeof(line), trial, _TRUNCATE);
                break;
            }
        }
        width = ShTextWidth(font, line, size);
    }
    f32 x = align == SH_ALIGN_CENTER ? r.x + (r.w - width) * 0.5f : align == SH_ALIGN_RIGHT ? r.x + r.w - width : r.x;
    f32 y = r.y + (r.h - ShLineHeight(size)) * 0.5f;
    ShTextAt(font, x, y, size, color, line);
}

// Kimlikten okunur ad: "room.office_key" -> "Office key" (tur onekini ve alt cizgiyi atar).
static void ShFriendlyName(const char* id, char* out, size_t cap) { // esya, karakter, gorev: dosyasinda yazan ad
    const char* shown = EdItemShown(id);
    if (shown != id) {
        MagTextCut(out, cap, shown);
        return;
    }
    const char* dot = strchr(id, '.');
    strcpy_s(out, cap, dot && dot[1] ? dot + 1 : id);
    for (char* p = out; *p; ++p)
        if (*p == '_') *p = ' ';
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 32);
}
// Kullanici icerigi (ad, kimlik): sigmazsa "…" ile kisaltilir ama tasma sayilmaz (sabit arayuz yazilari ShTextIn ile).
static void ShTextFit(int font, ShRect r, f32 size, u32 color, const char* text, int align) {
    int before = shu.overflow;
    ShTextIn(font, r, size, color, text, align);
    shu.overflow = before;
}

// Simge: Windows simge yazi tipinden tek glif, kutunun ortasinda (gorunen piksellere gore). Yazi tipi yoksa cizilmez.
static bool ShIconReady(void) {
    return shu.fonts[SH_FONT_ICON].ok;
}
static void ShIcon(ShRect r, u32 code, f32 size, u32 color) {
    ShFont* f = &shu.fonts[SH_FONT_ICON];
    if (!f->ok || shu.no_text || !code) return;
    int px = (int)lroundf(ShDp(size));
    if (px < 4) return;
    const ShGlyph* g = ShGlyphOf(f, code, px);
    if (!g->alpha) return;
    int x = (int)floorf(r.x + (r.w - (f32)g->w) * 0.5f + 0.5f), y = (int)floorf(r.y + (r.h - (f32)g->h) * 0.5f + 0.5f);
    MagFontBlend(x, y, g->w, g->h, g->alpha, g->w, color);
}

// Buyuk harfli basligi cumle duzenine cevirir ("KARONUN ZEMİNİ" -> "Karonun zemini"; Turkce I/İ kurali). Yalniz tamami
// buyuk kelimeler degisir; " · " sonrasi (kimlik, ad) ve kisaltmalar (UI, YZ ...) korunur; ilk harf buyuk kalir.
static void ShSentence(const char* in, char* out, size_t cap) {
    static const char* keep[] = {"UI", "UX", "UI/UX", "YZ", "HUD", "IK", "NPC", "PNG", "OGG", "WAV", "DLL", "API", "FPS"};
    static const char* english[] = {"TILESET", "TILEMAP", "TILE"}; // Ingilizce I -> i
    size_t o = 0, n = strlen(in);
    bool first = true, frozen = false;
    for (size_t i = 0; i < n && o + 4 < cap;) {
        if (!frozen && i + 4 <= n && !memcmp(in + i, " \xC2\xB7 ", 4)) frozen = true; // " · "
        if (frozen || strchr(" ()/:,", in[i])) {
            out[o++] = in[i++];
            continue;
        }
        size_t end = i;
        while (end < n && !strchr(" ()/:,", in[end])) ++end;
        char word[64];
        size_t len = end - i < sizeof(word) - 1 ? end - i : sizeof(word) - 1;
        memcpy(word, in + i, len);
        word[len] = 0;
        bool upper = false, lower = false, kept = false, eng = false;
        for (size_t k = 0; k < len;) {
            size_t used;
            u32 c = MagUTF8(word + k, len - k, &used);
            if (!used) break;
            k += used;
            if ((c >= 'A' && c <= 'Z') || c == 0xC7 || c == 0xD6 || c == 0xDC || c == 0x11E || c == 0x130 || c == 0x15E) upper = true;
            if ((c >= 'a' && c <= 'z') || c == 0xE7 || c == 0xF6 || c == 0xFC || c == 0x11F || c == 0x131 || c == 0x15F) lower = true;
        }
        for (size_t k = 0; k < sizeof(keep) / sizeof(keep[0]); ++k) kept = kept || !strcmp(word, keep[k]);
        for (size_t k = 0; k < sizeof(english) / sizeof(english[0]); ++k) eng = eng || !strcmp(word, english[k]);
        if (!upper || lower || kept || len < 2) { // olduğu gibi
            for (size_t k = 0; k < len && o + 1 < cap; ++k) out[o++] = word[k];
        } else {
            bool initial = first;
            for (size_t k = 0; k < len && o + 4 < cap;) {
                size_t used;
                u32 c = MagUTF8(word + k, len - k, &used);
                if (!used) break;
                k += used;
                if (!initial) {
                    if (c >= 'A' && c <= 'Z') c = c == 'I' && !eng ? 0x131 : c + 32;
                    else if (c == 0x130) c = 'i';
                    else if (c == 0xC7 || c == 0xD6 || c == 0xDC) c += 32;
                    else if (c == 0x11E || c == 0x15E) c += 1;
                }
                initial = false;
                if (c < 0x80)
                    out[o++] = (char)c;
                else if (c < 0x800) {
                    out[o++] = (char)(0xC0 | (c >> 6));
                    out[o++] = (char)(0x80 | (c & 63));
                } else {
                    out[o++] = (char)(0xE0 | (c >> 12));
                    out[o++] = (char)(0x80 | ((c >> 6) & 63));
                    out[o++] = (char)(0x80 | (c & 63));
                }
            }
        }
        first = false;
        i = end;
    }
    out[o < cap ? o : cap - 1] = 0;
}

// Kelime kaydirmali metnin kac satir tutacagi (cizmeden).
static int ShWrapLines(int font, f32 width, f32 size, const char* text) {
    if (!text || !text[0]) return 0;
    char line[512] = "";
    int lines = 0;
    const char* p = text;
    while (*p) {
        const char* word_end = p;
        while (*word_end && *word_end != ' ') ++word_end;
        char trial[512];
        size_t used = strlen(line);
        _snprintf_s(trial, sizeof(trial), _TRUNCATE, "%s%s%.*s", line, used ? " " : "", (int)(word_end - p),
                    p); // uzun kelime cokertmez
        if (used && ShTextWidth(font, trial, size) > width) {
            ++lines;
            line[0] = 0;
            continue;
        }
        strcpy_s(line, sizeof(line), trial);
        p = *word_end ? word_end + 1 : word_end;
    }
    return lines + (line[0] ? 1 : 0);
}

// Kutunun yuksekligine sigan satir sayisi (en az 1).
static int ShLinesFor(f32 height, f32 size) {
    int n = (int)(height / ShLineHeight(size));
    return n < 1 ? 1 : n;
}

// Kelime kaydirmali metin; en cok max_lines satir. Sigmayan kalan metin sayilir. Donus: kullanilan yukseklik.
static f32 ShTextWrap(int font, ShRect r, f32 size, u32 color, const char* text, int max_lines) {
    if (!text) return 0;
    char line[512] = "";
    int lines = 0;
    const char* p = text;
    f32 lh = ShLineHeight(size);
    while (*p && lines < max_lines) {
        const char* word_end = p;
        while (*word_end && *word_end != ' ') ++word_end;
        char trial[512];
        size_t used = strlen(line);
        _snprintf_s(trial, sizeof(trial), _TRUNCATE, "%s%s%.*s", line, used ? " " : "", (int)(word_end - p),
                    p); // uzun kelime cokertmez
        if (used && ShTextWidth(font, trial, size) > r.w) {
            ShTextAt(font, r.x, r.y + (f32)lines * lh, size, color, line);
            ++lines;
            line[0] = 0;
            continue;
        }
        strcpy_s(line, sizeof(line), trial);
        p = *word_end ? word_end + 1 : word_end;
    }
    if (line[0] && lines < max_lines) {
        if (ShTextWidth(font, line, size) > r.w && !shu.overflow++) strncpy_s(shu.overflow_text, sizeof(shu.overflow_text), line, _TRUNCATE);
        ShTextAt(font, r.x, r.y + (f32)lines * lh, size, color, line);
        ++lines;
    }
    if (*p && !shu.overflow++) strncpy_s(shu.overflow_text, sizeof(shu.overflow_text), text, _TRUNCATE);
    return (f32)lines * lh;
}

// --- Cizim -------------------------------------------------------------------------------------------------------------

static void ShFill(ShRect r, u32 color) {
    Rect(floorf(r.x), floorf(r.y), ceilf(r.w), ceilf(r.h), color);
}

static void ShFillRound(ShRect r, f32 radius, u32 color) {
    f32 rad = fminf(ShDp(radius), fminf(r.w, r.h) * 0.5f);
    int rows = (int)ceilf(r.h);
    for (int j = 0; j < rows; ++j) {
        f32 cy = (f32)j + 0.5f, inset = 0;
        if (cy < rad)
            inset = rad - sqrtf(fmaxf(0, rad * rad - (rad - cy) * (rad - cy)));
        else if (cy > r.h - rad)
            inset = rad - sqrtf(fmaxf(0, rad * rad - (cy - (r.h - rad)) * (cy - (r.h - rad))));
        Rect(floorf(r.x + inset), floorf(r.y) + (f32)j, ceilf(r.w - 2 * inset), 1, color);
    }
}

static void ShOutline(ShRect r, u32 color) {
    ShFill((ShRect){r.x, r.y, r.w, 1}, color);
    ShFill((ShRect){r.x, r.y + r.h - 1, r.w, 1}, color);
    ShFill((ShRect){r.x, r.y, 1, r.h}, color);
    ShFill((ShRect){r.x + r.w - 1, r.y, 1, r.h}, color);
}

static ShRect ShInset(ShRect r, f32 dp) {
    f32 d = ShDp(dp);
    return (ShRect){r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d};
}

static bool ShHover(ShRect r) {
    return shu.in.inside && shu.in.mx >= r.x && shu.in.my >= r.y && shu.in.mx < r.x + r.w && shu.in.my < r.y + r.h;
}

// --- Yakinlastirilan tuval (tekerlek + orta tus) -------------------------------------------------------------------------
// Tuvali elle kaydirma: orta tus hemen, sag tus 4 dp'den fazla surukleyince. Sag tus kipirdamadan birakilirsa birakma
// karesinde in->rpressed yeniden verilir: tuvalin sag tik menusu birakinca acilir (surukleme menu acmaz).
typedef struct {
    bool mid, right, moved;
    f32 lx, ly, sx, sy;
} ShPanDrag;
static bool ShDragPan(ShRect area, ShPanDrag* d, f32* dx, f32* dy) {
    ShInput* in = &shu.in;
    *dx = *dy = 0;
    if (!d->mid && !d->right && ShHover(area)) {
        if (in->mpressed) d->mid = true, in->mpressed = false;
        else if (in->rpressed) d->right = true, d->moved = false, d->sx = in->mx, d->sy = in->my, in->rpressed = false;
        if (d->mid || d->right) d->lx = in->mx, d->ly = in->my;
    }
    if (d->right && !d->moved && fabsf(in->mx - d->sx) + fabsf(in->my - d->sy) > ShDp(4)) d->moved = true;
    if (d->mid || (d->right && d->moved)) *dx = in->mx - d->lx, *dy = in->my - d->ly;
    d->lx = in->mx, d->ly = in->my;
    if (d->mid && !in->mdown) d->mid = false;
    if (d->right && !in->rdown) {
        if (!d->moved) in->rpressed = true; // kipirdamadan birakildi: sag tik
        d->right = false;
    }
    return d->mid || (d->right && d->moved);
}
// Icerik (cw x ch) alana sigar; kullanici tekerlekle imlecin altindaki nokta yerinde kalacak bicimde yakinlastirir, orta ya da
// sag tusla surukleyerek kaydirir. zoom 0 ya da 1 = sigdir; x, y sigdirilmis yerden kayma (piksel). Tekerlek tuketilir (alttaki liste
// kaymasin). Cizim alana kirpilmalidir: ShFillClip / ShOutlineClip.
typedef struct {
    f32 zoom, x, y;
    ShPanDrag drag;
} ShZoom;
static ShRect ShZoomRect(const ShZoom* z, ShRect area, f32 cw, f32 ch, f32 margin, f32* scale) {
    f32 m = ShDp(margin), fit = fminf((area.w - 2 * m) / fmaxf(1, cw), (area.h - 2 * m) / fmaxf(1, ch));
    if (fit <= 0) fit = 0.01f;
    f32 k = fit * (z->zoom > 0 ? z->zoom : 1);
    if (scale) *scale = k;
    return (ShRect){area.x + (area.w - cw * k) * 0.5f + z->x, area.y + (area.h - ch * k) * 0.5f + z->y, cw * k, ch * k};
}
static void ShZoomReset(ShZoom* z) { z->zoom = 1, z->x = z->y = 0; }
static ShRect ShZoomView(ShZoom* z, ShRect area, f32 cw, f32 ch, f32 margin, f32* scale) {
    ShInput* in = &shu.in;
    f32 k;
    ShRect r = ShZoomRect(z, area, cw, ch, margin, &k);
    if (ShHover(area) && in->wheel) {
        f32 u = (in->mx - r.x) / k, v = (in->my - r.y) / k, was = z->zoom > 0 ? z->zoom : 1;
        z->zoom = fminf(16, fmaxf(0.25f, was * (in->wheel > 0 ? 1.25f : 0.8f)));
        f32 k2;
        ShZoom fresh = *z;
        fresh.x = fresh.y = 0;
        ShRect c = ShZoomRect(&fresh, area, cw, ch, margin, &k2);
        z->x = in->mx - u * k2 - c.x, z->y = in->my - v * k2 - c.y;
        if (fabsf(z->zoom - 1) < 0.01f) z->zoom = 1;
        in->wheel = 0;
    }
    f32 dx, dy;
    if (ShDragPan(area, &z->drag, &dx, &dy)) z->x += dx, z->y += dy;
    r = ShZoomRect(z, area, cw, ch, margin, &k);
    // Icerigin en az 40 dp'si alanda kalir.
    f32 keep = ShDp(40);
    if (r.x > area.x + area.w - keep) z->x -= r.x - (area.x + area.w - keep);
    if (r.x + r.w < area.x + keep) z->x += area.x + keep - (r.x + r.w);
    if (r.y > area.y + area.h - keep) z->y -= r.y - (area.y + area.h - keep);
    if (r.y + r.h < area.y + keep) z->y += area.y + keep - (r.y + r.h);
    return ShZoomRect(z, area, cw, ch, margin, scale);
}
static bool ShZoomed(const ShZoom* z) { return (z->zoom > 0 && fabsf(z->zoom - 1) > 0.001f) || z->x != 0 || z->y != 0; }
static ShRect ShClipRect(ShRect a, ShRect b) {
    f32 x0 = fmaxf(a.x, b.x), y0 = fmaxf(a.y, b.y), x1 = fminf(a.x + a.w, b.x + b.w), y1 = fminf(a.y + a.h, b.y + b.h);
    return (ShRect){x0, y0, fmaxf(0, x1 - x0), fmaxf(0, y1 - y0)};
}
static void ShFillClip(ShRect r, ShRect clip, u32 color) {
    ShRect c = ShClipRect(r, clip);
    if (c.w > 0 && c.h > 0) ShFill(c, color);
}
static void ShOutlineClip(ShRect r, ShRect clip, u32 color) {
    ShFillClip((ShRect){r.x, r.y, r.w, 1}, clip, color);
    ShFillClip((ShRect){r.x, r.y + r.h - 1, r.w, 1}, clip, color);
    ShFillClip((ShRect){r.x, r.y, 1, r.h}, clip, color);
    ShFillClip((ShRect){r.x + r.w - 1, r.y, 1, r.h}, clip, color);
}
// Tamponu hedef dikdortgene en yakin komsuyla, yalniz kirpma alaninin icini (buyuk yakinlastirmada da hizli).
static void ShBlitClip(const GameOffscreenBuffer* b, ShRect r, ShRect clip) {
    GameOffscreenBuffer* dst = shu.target;
    if (!b->memory || !dst || r.w < 1 || r.h < 1) return;
    ShRect c = ShClipRect(ShClipRect(r, clip), (ShRect){0, 0, (f32)dst->width, (f32)dst->height});
    int x0 = (int)ceilf(c.x), y0 = (int)ceilf(c.y), x1 = (int)(c.x + c.w), y1 = (int)(c.y + c.h);
    f32 sx_k = (f32)b->width / r.w, sy_k = (f32)b->height / r.h;
    static unsigned sum[3][7680];
    if ((sx_k > 1.001f || sy_k > 1.001f) && b->width <= 7680) { // kucultme: kutu ortalamasi (ince yazi kirilmaz)
        for (int ty = y0; ty < y1; ++ty) {
            int sy0 = (int)(((f32)ty - r.y) * sy_k), sy1 = (int)(((f32)ty + 1 - r.y) * sy_k);
            if (sy1 > b->height) sy1 = b->height;
            if (sy1 <= sy0) sy1 = sy0 + 1;
            if (sy0 < 0 || sy0 >= b->height) continue;
            memset(sum, 0, sizeof(sum));
            for (int sy = sy0; sy < sy1; ++sy) { // kaynak satirlari sirayla toplanir
                const u32* line = (const u32*)b->memory + (size_t)sy * (size_t)b->width;
                for (int sx = 0; sx < b->width; ++sx) sum[0][sx] += (line[sx] >> 16) & 255, sum[1][sx] += (line[sx] >> 8) & 255, sum[2][sx] += line[sx] & 255;
            }
            u32* to = (u32*)dst->memory + (size_t)ty * (size_t)(dst->pitch / 4);
            for (int tx = x0; tx < x1; ++tx) {
                int sx0 = (int)(((f32)tx - r.x) * sx_k), sx1 = (int)(((f32)tx + 1 - r.x) * sx_k);
                if (sx1 > b->width) sx1 = b->width;
                if (sx1 <= sx0) sx1 = sx0 + 1;
                if (sx0 < 0 || sx0 >= b->width) continue;
                unsigned red = 0, green = 0, blue = 0, n = (unsigned)((sx1 - sx0) * (sy1 - sy0));
                for (int sx = sx0; sx < sx1; ++sx) red += sum[0][sx], green += sum[1][sx], blue += sum[2][sx];
                to[tx] = (red / n) << 16 | (green / n) << 8 | blue / n;
            }
        }
        return;
    }
    for (int ty = y0; ty < y1; ++ty) {
        int sy = (int)(((f32)ty - r.y) * sy_k);
        if (sy < 0 || sy >= b->height) continue;
        u32* to = (u32*)dst->memory + (size_t)ty * (size_t)(dst->pitch / 4);
        const u32* from = (const u32*)b->memory + (size_t)sy * (size_t)b->width;
        for (int tx = x0; tx < x1; ++tx) {
            int sx = (int)(((f32)tx - r.x) * sx_k);
            if (sx >= 0 && sx < b->width) to[tx] = from[sx];
        }
    }
}

// --- Denetimler --------------------------------------------------------------------------------------------------------

// Basili tutma ve tiklama: bir denetim basildiginda etkin olur; uzerindeyken birakilirsa tiklanmis sayilir.
static void ShFieldSeen(uint64_t id, ShRect r); // shell_fields.c
// Her tiklanabilir denetimin yeri kaydedilir (27.5): testler ve olcum dugmeyi kimligiyle bulur (ShFieldRect).
static bool ShClick(uint64_t id, ShRect r) {
    ShFieldSeen(id, r);
    bool hover = ShHover(r);
    if (hover) shu.hot = id;
    if (hover && shu.in.pressed) shu.active = id;
    bool clicked = shu.active == id && shu.in.released && hover;
    if (shu.in.released && shu.active == id) shu.active = 0;
    return clicked;
}

// Dugme: NORMAL ince cerceveli, PRIMARY pirinc dolgulu, QUIET yalniz uzerine gelince dolgulu. Kose 4 dp.
static u32 ShButtonFill(uint64_t id, ShRect r, int style) {
    const ShTheme* t = &shu.theme;
    bool hover = ShHover(r), down = shu.active == id;
    if (style == SH_BUTTON_PRIMARY) return down ? ShMix(t->accent, 0x000000, 0.15f) : hover ? ShMix(t->accent, 0xFFFFFF, 0.12f) : t->accent;
    if (down) return t->pressed;
    if (hover) return t->hover;
    return style == SH_BUTTON_QUIET ? 0 : t->panel_alt;
}
static void ShButtonFrame(uint64_t id, ShRect r, int style) {
    const ShTheme* t = &shu.theme;
    u32 fill = ShButtonFill(id, r, style);
    if (style == SH_BUTTON_NORMAL) {
        ShFillRound(r, 4, t->border);
        ShFillRound(ShInset(r, 1), 3, fill);
    } else if (fill)
        ShFillRound(r, 4, fill);
}
static bool ShButton(uint64_t id, ShRect r, const char* label, int style) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShButtonFrame(id, r, style);
    u32 color = style == SH_BUTTON_PRIMARY ? t->accent_text : t->text;
    ShRect inner = {r.x + ShDp(10), r.y, r.w - ShDp(20), r.h};
    ShTextIn(style == SH_BUTTON_PRIMARY ? SH_FONT_BOLD : SH_FONT_BODY, inner, 13, color, label, SH_ALIGN_CENTER);
    return clicked;
}
// Yakinlastirilmis tuvalin sag alt kosesinde "%150 · Sigdir" dugmesi: basinca sigdirilmis gorunume doner. Tuvalin tik
// isleyicisi ShZoomOnBadge ile dugmenin ustundeki tiki yok sayar.
static ShRect ShZoomBadgeRect(const ShZoom* z, ShRect area, char* label, size_t cap) {
    char tmp[40];
    if (!label) label = tmp, cap = sizeof(tmp);
    snprintf(label, cap, "%%%d · Sığdır", (int)((z->zoom > 0 ? z->zoom : 1) * 100 + 0.5f));
    f32 w = ShTextWidth(SH_FONT_BODY, label, 13) + ShDp(28), h = ShDp(26);
    return (ShRect){area.x + area.w - w - ShDp(8), area.y + area.h - h - ShDp(8), w, h};
}
static bool ShZoomOnBadge(const ShZoom* z, ShRect area) { return ShZoomed(z) && ShHover(ShZoomBadgeRect(z, area, NULL, 0)); }
static void ShZoomBadge(ShZoom* z, ShRect area, const char* key) {
    if (!ShZoomed(z)) return;
    char label[40];
    ShRect b = ShZoomBadgeRect(z, area, label, sizeof(label));
    if (ShButton(ShId(key, 0), b, label, SH_BUTTON_NORMAL)) ShZoomReset(z);
}
// Simgeli dugme: simge + yazi (yazi NULL ise yalniz simge, ortada). on: secili durum (pirinc yazi, secim dolgusu).
static f32 ShButtonIconWidth(const char* label) {
    if (!label || !label[0]) return ShDp(30);
    return ShDp(ShIconReady() ? 42.0f : 22.0f) + ShTextWidth(SH_FONT_BODY, label, 13); // 10 + simge 22 + yazi + 10
}
static bool ShButtonIcon(uint64_t id, ShRect r, u32 icon, const char* label, int style, bool on) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    if (on && style != SH_BUTTON_PRIMARY)
        ShFillRound(r, 4, shu.active == id ? t->pressed : t->accent_soft);
    else
        ShButtonFrame(id, r, style);
    u32 color = style == SH_BUTTON_PRIMARY ? t->accent_text : on ? t->accent : t->text;
    bool text = label && label[0];
    f32 is = 15, iw = ShDp(22);
    if (!text) {
        ShIcon(r, icon, is, color);
        return clicked;
    }
    int font = style == SH_BUTTON_PRIMARY ? SH_FONT_BOLD : SH_FONT_BODY;
    f32 tw = ShTextWidth(font, label, 13);
    f32 total = (ShIconReady() ? iw : 0) + tw, x = r.x + fmaxf(ShDp(10), (r.w - total) * 0.5f);
    if (ShIconReady()) {
        ShIcon((ShRect){x, r.y, ShDp(16), r.h}, icon, is, color);
        x += iw;
    }
    ShTextIn(font, (ShRect){x, r.y, r.x + r.w - x, r.h}, 13, color, label, SH_ALIGN_LEFT);
    return clicked;
}

// Sekme: duz yazi; secili sekmenin altinda pirinc cizgi. ShTabWidth ayni olcuyle olcer (yazi kesilmez).
static f32 ShTabWidth(const char* label) {
    return ShTextWidth(SH_FONT_BOLD, label, 13) + ShDp(22);
}
static bool ShTab(uint64_t id, ShRect r, const char* label, bool on) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    bool hover = ShHover(r);
    if (hover && !on) ShFillRound((ShRect){r.x, r.y + ShDp(2), r.w, r.h - ShDp(5)}, 4, t->hover);
    ShTextIn(on ? SH_FONT_BOLD : SH_FONT_BODY, r, 13, on ? t->text : hover ? t->text : t->dim, label, SH_ALIGN_CENTER);
    if (on) ShFillRound((ShRect){r.x + ShDp(8), r.y + r.h - ShDp(2), r.w - ShDp(16), ShDp(2)}, 1, t->accent);
    return clicked;
}

// Kart cercevesi: ince cizgi, uzerine gelince rengine doner. Tiklaninca true.
static bool ShCardFrame(uint64_t id, ShRect r, u32 color) {
    bool clicked = ShClick(id, r);
    bool hover = ShHover(r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 8, hover ? ShMix(t->border, color, 0.55f) : t->border);
    ShFillRound(ShInset(r, 1), 7, hover ? ShMix(t->panel, 0xFFFFFF, 0.03f) : t->panel);
    return clicked;
}
// Rol karti: renkli simge karosu, baslik, aciklama.
static bool ShRoleCard(uint64_t id, ShRect r, const char* title, const char* text, u32 color, u32 icon) {
    bool clicked = ShCardFrame(id, r, color);
    const ShTheme* t = &shu.theme;
    f32 pad = ShDp(16), tile = ShDp(34);
    ShRect icon_box = {r.x + pad, r.y + pad, tile, tile};
    ShFillRound(icon_box, 8, ShMix(t->panel, color, 0.16f));
    ShIcon(icon_box, icon, 17, color);
    ShRect title_box = {icon_box.x + tile + ShDp(12), icon_box.y, r.x + r.w - pad - icon_box.x - tile - ShDp(12), tile};
    f32 below = 0;
    if (ShTextWidth(SH_FONT_BOLD, title, 15) > title_box.w) { // dar kart: baslik simgenin altinda
        title_box = (ShRect){r.x + pad, icon_box.y + tile + ShDp(8), r.w - 2 * pad, ShLineHeight(15)};
        below = title_box.h + ShDp(8);
    }
    ShTextIn(SH_FONT_BOLD, title_box, 15, t->text, title, SH_ALIGN_LEFT);
    ShRect body = {r.x + pad, icon_box.y + tile + ShDp(10) + below, r.w - 2 * pad, r.h};
    int lines = (int)((r.y + r.h - ShDp(10) - body.y) / ShLineHeight(13));
    if (lines > 0 && ShWrapLines(SH_FONT_BODY, body.w, 13, text) <= lines)
        ShTextWrap(SH_FONT_BODY, body, 13, t->dim, text, lines); // sigmazsa aciklama gosterilmez
    return clicked;
}

// Panel: zeminden bir ton acik, yuvarlak koseli yuzey; baslik (cumle duzeni, yari kalin) varsa ustte. Donus: icerik alani.
enum { SH_PANEL_HEAD = 34 };
static ShRect ShPanel(ShRect r, const char* title) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel);
    if (!title) return ShInset(r, 1);
    ShRect head = {r.x, r.y, r.w, ShDp(SH_PANEL_HEAD)};
    char text[128];
    ShSentence(title, text, sizeof(text));
    ShTextIn(SH_FONT_BOLD, (ShRect){head.x + ShDp(14), head.y, head.w - ShDp(28), head.h}, 13, t->text, text, SH_ALIGN_LEFT);
    return (ShRect){r.x + 1, head.y + head.h, r.w - 2, r.h - head.h - 1};
}
// Panel basligi + sagda kucuk yazi (sayi, durum).
static ShRect ShPanelNote(ShRect r, const char* title, const char* note) {
    ShRect inner = ShPanel(r, title);
    if (note && note[0]) {
        f32 w = fminf(ShTextWidth(SH_FONT_BODY, note, 12) + ShDp(2), r.w * 0.4f);
        ShTextIn(SH_FONT_BODY, (ShRect){r.x + r.w - ShDp(14) - w, r.y, w, ShDp(SH_PANEL_HEAD)}, 12, shu.theme.dim, note,
                 SH_ALIGN_RIGHT);
    }
    return inner;
}

static bool ShListItemIcon(uint64_t id, ShRect r, u32 icon, u32 icon_color, const char* text, const char* detail, bool selected) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShRect row = {r.x + ShDp(4), r.y + ShDp(1), r.w - ShDp(8), r.h - ShDp(2)};
    if (selected)
        ShFillRound(row, 4, t->accent_soft);
    else if (ShHover(r))
        ShFillRound(row, 4, t->hover);
    if (selected) ShFillRound((ShRect){row.x, row.y + ShDp(5), ShDp(3), row.h - ShDp(10)}, 1.5f, t->accent);
    f32 x = row.x + ShDp(12);
    if (icon && ShIconReady()) {
        ShIcon((ShRect){x, row.y, ShDp(16), row.h}, icon, 14, selected ? t->accent : icon_color ? icon_color : t->dim);
        x += ShDp(26);
    }
    f32 detail_w = detail ? fminf(ShTextWidth(SH_FONT_BODY, detail, 12) + ShDp(8), row.w * 0.4f) : 0;
    ShTextFit(selected ? SH_FONT_BOLD : SH_FONT_BODY, (ShRect){x, row.y, row.x + row.w - x - ShDp(8) - detail_w, row.h}, 13,
              t->text, text, SH_ALIGN_LEFT);
    if (detail)
        ShTextIn(SH_FONT_BODY, (ShRect){row.x + row.w - detail_w - ShDp(8), row.y, detail_w, row.h}, 12, t->dim, detail,
                 SH_ALIGN_RIGHT);
    return clicked;
}
static bool ShListItem(uint64_t id, ShRect r, const char* text, const char* detail, bool selected) {
    return ShListItemIcon(id, r, 0, 0, text, detail, selected);
}

// Surukleyerek boyut degistiren ayirici. value dp cinsindendir; sign: fare saga/asagi gidince degerin yonu.
static bool ShSplitter(uint64_t id, ShRect bar, bool horizontal_drag, f32* value, f32 minimum, f32 maximum, f32 sign) {
    bool hover = ShHover(bar);
    if (hover) shu.hot = id;
    if (hover && shu.in.pressed) {
        shu.active = id;
        shu.drag_start = horizontal_drag ? shu.in.mx : shu.in.my;
        shu.drag_value = *value;
    }
    bool changed = false;
    if (shu.active == id) {
        f32 now = horizontal_drag ? shu.in.mx : shu.in.my;
        f32 next = shu.drag_value + sign * (now - shu.drag_start) / shu.scale;
        next = next < minimum ? minimum : next > maximum ? maximum : next;
        changed = next != *value;
        *value = next;
        if (shu.in.released) shu.active = 0;
    }
    if (hover || shu.active == id) { // ince pirinc cizgi (bosluk kadar kalin degil)
        f32 thick = fmaxf(2, ShDp(2));
        ShRect line = horizontal_drag ? (ShRect){bar.x + (bar.w - thick) * 0.5f, bar.y, thick, bar.h}
                                      : (ShRect){bar.x, bar.y + (bar.h - thick) * 0.5f, bar.w, thick};
        ShFill(line, shu.active == id ? shu.theme.accent : ShMix(shu.theme.accent, shu.theme.bg, 0.35f));
    }
    return changed;
}

// Rol ekranlarinin ic ayiricisi: tuvalin yanindaki panel kenarindan surukleyerek boyutlanir. r: tuval + panel; width:
// ekranin varsayilan panel genisligi (piksel); right: panel sagda (yoksa solda); gap: aradaki bosluk (ayirici orada).
// Kullanicinin olcusu sh_inner[slot] (dp; 0 varsayilan), shell.c ayar dosyasina yazar. Tuval en az 120 dp kalir.
enum { SH_INNER_SLOTS = 16 };
static f32 sh_inner[SH_INNER_SLOTS];
static bool sh_inner_dirty;
// Ekranin kendi canlandirmasi (animator sahnesi, sinematik): 1 saniyede ~30, 2 her adimda tam kare. Kare basinda sifirlanir
// (shell.c), win32_shell.c okur; yoksa hizli onizleme yolu editoru yarim saniyede bir cizer.
static int sh_live;
// Ozellik paneli olan bolmeler (seviye, animator, senarist, UI) daha dar olamaz: sayi kutulari okunur kalsin.
static const f32 sh_inner_least[16] = {240, 0, 0, 240, 240, 0, 0, 0, 0, 240};
static f32 ShInnerSplit(int slot, ShRect r, f32 width, f32 gap, bool right) {
    f32 most = r.w - gap - ShDp(120), least = fminf(ShDp(sh_inner_least[slot & 15] > 0 ? sh_inner_least[slot & 15] : 120), most);
    if (most < least) return width;
    f32 w = sh_inner[slot] > 0 ? ShDp(sh_inner[slot]) : width;
    if (sh_inner[slot] > 0) w = w < least ? least : w > most ? most : w; // varsayilan olcuye dokunulmaz
    f32 value = w / shu.scale;
    ShRect bar = right ? (ShRect){r.x + r.w - w - gap, r.y, gap, r.h} : (ShRect){r.x + w, r.y, gap, r.h};
    uint64_t id = ShId("inner.split", slot);
    bool was = shu.active == id;
    if (ShSplitter(id, bar, true, &value, least / shu.scale, most / shu.scale, right ? -1.0f : 1.0f)) sh_inner[slot] = value;
    if (was && shu.active != id) sh_inner_dirty = true; // birakildi: kaydet
    return ShDp(value);
}

// Tek satir metin kutusu. Odak tiklamayla gelir; harfler ve silme odakliyken islenir. Degisirse true.
static bool ShTextBox(uint64_t id, ShRect r, char* buffer, size_t cap, const char* placeholder) {
    if (ShClick(id, r) || (shu.in.pressed && ShHover(r))) shu.focus = id;
    bool focused = shu.focus == id, changed = false;
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 4, focused ? t->accent : ShHover(r) ? ShMix(t->border, 0xFFFFFF, 0.08f) : t->border);
    ShFillRound(ShInset(r, 1), 3, t->bg);
    if (focused) {
        for (int i = 0; i < shu.in.char_count; ++i) {
            u32 c = shu.in.chars[i];
            if (c < 32) continue;
            char utf8[5] = {0};
            if (c < 0x80)
                utf8[0] = (char)c;
            else if (c < 0x800) {
                utf8[0] = (char)(0xC0 | (c >> 6));
                utf8[1] = (char)(0x80 | (c & 63));
            } else {
                utf8[0] = (char)(0xE0 | (c >> 12));
                utf8[1] = (char)(0x80 | ((c >> 6) & 63));
                utf8[2] = (char)(0x80 | (c & 63));
            }
            if (strlen(buffer) + strlen(utf8) < cap) {
                strcat_s(buffer, cap, utf8);
                changed = true;
            }
        }
        if (shu.in.backspace && buffer[0]) {
            size_t n = strlen(buffer);
            do {
                --n;
            } while (n > 0 && ((u8)buffer[n] & 0xC0) == 0x80);
            buffer[n] = 0;
            changed = true;
        }
    }
    ShRect text = {r.x + ShDp(10), r.y, r.w - ShDp(20), r.h};
    if (buffer[0])
        ShTextIn(SH_FONT_BODY, text, 13, t->text, buffer, SH_ALIGN_LEFT);
    else if (placeholder)
        ShTextIn(SH_FONT_BODY, text, 13, t->dim, placeholder, SH_ALIGN_LEFT);
    if (focused) {
        f32 caret = text.x + (buffer[0] ? fminf(ShTextWidth(SH_FONT_BODY, buffer, 13), text.w) : 0) + ShDp(1);
        ShFill((ShRect){caret, r.y + ShDp(8), ShDp(1.5f) < 1 ? 1 : ShDp(1.5f), r.h - ShDp(16)}, t->accent);
    }
    return changed;
}

// Kare baslangici: hedef tampon, girdi, olcek. Kare sonunda tek seferlik girdiler temizlenir.
static void ShBegin(GameOffscreenBuffer* target, const ShInput* in, f32 scale) {
    shu.target = target;
    shu.in = *in;
    shu.scale = scale < 0.75f ? 0.75f : scale > 3 ? 3 : scale;
    shu.hot = 0;
    shu.overflow = 0;
    if (!shu.theme.bg) ShThemeDefault(&shu.theme);
    mag_buffer = target;
    MagImageTarget(target);
    ShFill((ShRect){0, 0, (f32)target->width, (f32)target->height}, shu.theme.bg);
}

static void ShEnd(void) {
    if (shu.in.released && shu.active) shu.active = 0;
    mag_buffer = NULL;
    MagImageTarget(NULL);
}
