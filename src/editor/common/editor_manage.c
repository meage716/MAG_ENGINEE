// Varlik yonetimi (27.5b "insan gibi kullanim"): yeni arayuzun sag tik menusu ve onay penceresinin modeli.
// - Kullanim taramasi: varligin gectigi her satir; oda kayitlari (kapi, konusma, spawn ...), ayar satirlari ve project.mag
//   kayitlari kendiliginden silinebilir; betik, C kodu, diyalog, esya ve odanin nesne satiri engeller (once oradan kaldir).
// - Kullanimlariyla silme, yeniden adlandirma (kimlik + dosya + butun basvurular + betik/C sabiti), cogaltma, yeni icerik.
// - Dunya: iki oda arasindaki kapi ciftini ya da bir odanin butun baglantilarini kaldirma.
// Hepsi tek ileti icinde calisir: ortak Geri al (editor_journal.c) bir adimda geri getirir.

typedef struct {
    int asset; // kullanan icerik; -1 project.mag, -2 src/game C kodu
    int line; // 1'den
    bool removable; // satir kendiliginden silinebilir
    char where[96]; // "rooms/a.mag:12"
    char text[96]; // satirin basi
} EdUse;
enum { ED_USES_MAX = 64 };
static EdUse ed_use_list[ED_USES_MAX];
static int ed_use_count, ed_use_total, ed_use_blocking, ed_use_removable;

// Satirin ilk kelimesi (yorumsuz).
// Odalarin karo haritalari ('tiles dosya'): icerik listesinde degil, ama katman kosullari basvuru tasir (Eksikler 16).
static int EdTileFiles(char files[][256], int cap) {
    static char text[ED_TEXT_BYTES];
    int n = 0;
    for (int i = 0; i < ed.project.count && n < cap; ++i) {
        wchar_t path[1024];
        if (ed.project.entries[i].type != MAG_CONTENT_ROOM || !MagEditorAssetPath(ed.project.entries[i].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (const char* p = text; p && n < cap; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
            char word[8] = "", file[256] = "";
            if (sscanf_s(p, "%7s %255s", word, (unsigned)sizeof(word), file, (unsigned)sizeof(file)) != 2 || strcmp(word, "tiles")) continue;
            bool known = false;
            for (int k = 0; k < n; ++k) known |= !strcmp(files[k], file);
            if (!known) strcpy_s(files[n++], 256, file);
        }
    }
    return n;
}
static void EdFirstWord(const char* line, char* out, size_t cap) {
    out[0] = 0;
    sscanf_s(line, "%31s", out, (unsigned)cap);
    char* hash = strchr(out, '#');
    if (hash) *hash = 0;
}
static void EdUseAdd(int asset, const char* label, const char* text, const char* hit, bool removable) {
    int line = 1;
    const char* start = text;
    for (const char* q = text; q < hit; ++q)
        if (*q == '\n') ++line, start = q + 1;
    char where[96];
    sprintf_s(where, sizeof(where), "%.80s:%d", label, line);
    for (int i = 0; i < ed_use_count; ++i)
        if (ed_use_list[i].asset == asset && !strcmp(ed_use_list[i].where, where)) return; // ayni satir (iki belirtec)
    ++ed_use_total;
    if (removable)
        ++ed_use_removable;
    else
        ++ed_use_blocking;
    if (ed_use_count >= ED_USES_MAX) return;
    EdUse* u = &ed_use_list[ed_use_count++];
    u->asset = asset;
    u->line = line;
    u->removable = removable;
    strcpy_s(u->where, sizeof(u->where), where);
    size_t n = 0;
    while (start[n] && start[n] != '\n' && start[n] != '\r' && n + 1 < sizeof(u->text)) ++n;
    memcpy(u->text, start, n);
    u->text[n] = 0;
}
// Bir dosyada belirtecin gectigi satirlar. kind: 0 diger icerik (engeller), 1 oda (kayit satiri silinebilir), 2 ayar /
// project.mag (silinebilir), 3 C kodu (engeller).
static void EdUsesIn(int asset, const char* label, const char* text, const char* token, bool path, int kind, const char* skip_id) {
    for (const char* p = EdFindToken(text, text, token, path); p; p = EdFindToken(text, p + 1, token, path)) {
        const char* start = p;
        while (start > text && start[-1] != '\n') --start;
        char word[32];
        EdFirstWord(start, word, sizeof(word));
        if (skip_id) { // project.mag: varligin kendi satiri sayilmaz
            char w0[32], w1[96] = "";
            if (sscanf_s(start, "%31s %95s", w0, (unsigned)sizeof(w0), w1, (unsigned)sizeof(w1)) == 2 && !strcmp(w1, skip_id))
                continue;
        }
        // Basarim satiri silinmez: resmi silinecekse once basarimin resmi degistirilir.
        bool removable = (kind == 2 && strcmp(word, "award")) || (kind == 1 && word[0] && (MagRoomExtraRecord(word) || !strcmp(word, "without")) && strcmp(word, "on") && strcmp(word, "mirror_of"));
        EdUseAdd(asset, label, text, p, removable);
    }
}
// Varligin butun kullanimlari ed_use_list'a. Donus: toplam.
static int EdScanUses(int asset) {
    ed_use_count = ed_use_total = ed_use_blocking = ed_use_removable = 0;
    if (asset < 0 || asset >= ed.project.count) return 0;
    const MagContent* c = &ed.project.entries[asset];
    char ref[72], constant[72];
    sprintf_s(ref, sizeof(ref), "@%s", c->id);
    MagConstantName(c->id, constant, sizeof(constant));
    bool named = EdHasConstant(c->type);
    char* text = malloc(ED_TEXT_BYTES);
    if (!text) return 0;
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        wchar_t path[1024];
        if (i == asset || !EdTextContent(e->type) || !MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, ED_TEXT_BYTES))
            continue;
        int kind = e->type == MAG_CONTENT_ROOM ? 1 : e->type == MAG_CONTENT_SETTINGS ? 2 : 0;
        EdUsesIn(i, e->file, text, ref, true, kind, NULL);
        EdUsesIn(i, e->file, text, c->file, true, kind, NULL);
        if (named && e->type == MAG_CONTENT_SCRIPT) EdUsesIn(i, e->file, text, constant, false, 0, NULL);
        if (c->type == MAG_CONTENT_ITEM) { // kosullar: ITEM.item.anahtar (ekran, takili parca) ve item|item.anahtar| (konusma)
            char cond[80];
            sprintf_s(cond, sizeof(cond), "ITEM.%s", c->id);
            EdUsesIn(i, e->file, text, cond, true, kind, NULL);
            EdUsesIn(i, e->file, text, c->id, true, kind, NULL);
        }
        if (c->type == MAG_CONTENT_ROOM || c->type == MAG_CONTENT_QUEST) { // ROOM.room.x, VISITED.room.x, QUEST.quest.x (Eksikler 13)
            char cond[80];
            for (int k = 0; k < (c->type == MAG_CONTENT_ROOM ? 2 : 1); ++k) {
                sprintf_s(cond, sizeof(cond), "%s.%s", c->type == MAG_CONTENT_QUEST ? "QUEST" : k ? "VISITED" : "ROOM", c->id);
                EdUsesIn(i, e->file, text, cond, true, kind, NULL);
            }
        }
    }
    static char tiles[MAG_LAYOUT_LIMIT][256];
    for (int i = 0, n = EdTileFiles(tiles, MAG_LAYOUT_LIMIT); i < n; ++i) { // karo katmaninin kosulu
        wchar_t path[1024];
        char cond[80];
        const bool room = c->type == MAG_CONTENT_ROOM;
        if ((c->type != MAG_CONTENT_ITEM && c->type != MAG_CONTENT_QUEST && !room) || !MagEditorAssetPath(tiles[i], path, 1024) || !EdRead(path, text, ED_TEXT_BYTES)) continue;
        for (int k = 0; k < (room ? 2 : 1); ++k) {
            sprintf_s(cond, sizeof(cond), "%s.%s", room ? k ? "VISITED" : "ROOM" : c->type == MAG_CONTENT_QUEST ? "QUEST" : "ITEM", c->id);
            EdUsesIn(-2, tiles[i], text, cond, true, 0, NULL);
        }
    }
    if (c->type == MAG_CONTENT_SOUND) { // baska dildeki seslendirme (Eksikler 18)
        static char codes[32][16];
        for (int i = 0, n = EdLanguages(codes, 32); i < n; ++i) {
            char file[64];
            wchar_t path[1024];
            sprintf_s(file, sizeof(file), "lang/%s.tsv", codes[i]);
            char* rows = MagEditorAssetPath(file, path, 1024) ? EdReadAll(path) : NULL;
            if (rows) EdUsesIn(-2, file, rows, ref, true, 0, NULL);
            free(rows);
        }
    }
    for (int i = 0, extra = EdExtraScripts(); i < extra; ++i) { // include ile gelen betikler
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed_extra_scripts[i], path, 1024) || !EdRead(path, text, ED_TEXT_BYTES)) continue;
        EdUsesIn(-2, ed_extra_scripts[i], text, ref, true, 0, NULL);
        if (named) EdUsesIn(-2, ed_extra_scripts[i], text, constant, false, 0, NULL);
    }
    if (EdRead(ed_manifest_path, text, ED_TEXT_BYTES)) {
        EdUsesIn(-1, "project.mag", text, ref, true, 2, c->id);
        const char* const heads[2] = {c->type == MAG_CONTENT_ROOM ? "ROOM" : c->type == MAG_CONTENT_QUEST ? "QUEST" : c->type == MAG_CONTENT_ITEM ? "ITEM" : NULL,
                                      c->type == MAG_CONTENT_ROOM ? "VISITED" : NULL}; // basarimin kosulu (Eksikler 19)
        for (int k = 0; k < 2 && heads[k]; ++k) {
            char cond[80];
            sprintf_s(cond, sizeof(cond), "%s.%s", heads[k], c->id);
            EdUsesIn(-1, "project.mag", text, cond, true, 0, NULL);
        }
    }
    if (named) {
        wchar_t dir[1100], pattern[1200];
        swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
        swprintf_s(pattern, 1200, L"%ls\\*", dir);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW(pattern, &f);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                const wchar_t* dot = wcsrchr(f.cFileName, L'.');
                if (!dot || (_wcsicmp(dot, L".c") && _wcsicmp(dot, L".h")) || !_wcsicmp(f.cFileName, L"content.h")) continue;
                wchar_t path[1300];
                char label[300];
                swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
                sprintf_s(label, sizeof(label), "src/game/%ls", f.cFileName);
                if (EdRead(path, text, ED_TEXT_BYTES)) EdUsesIn(-2, label, text, constant, false, 3, NULL);
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    free(text);
    return ed_use_total;
}
// Dosyadan verilen satirlari (1'den) siler.
static bool EdDropLines(const wchar_t* path, const int* lines, int n) {
    char* text = malloc(ED_TEXT_BYTES);
    char* out = malloc(ED_TEXT_BYTES);
    bool ok = text && out && EdRead(path, text, ED_TEXT_BYTES);
    if (ok) {
        size_t at = 0;
        int line = 1;
        for (const char* p = text; *p; ++line) {
            const char* end = strchr(p, '\n');
            size_t len = end ? (size_t)(end - p) + 1 : strlen(p);
            bool drop = false;
            for (int k = 0; k < n; ++k) drop |= lines[k] == line;
            if (!drop) {
                memcpy(out + at, p, len);
                at += len;
            }
            p += len;
        }
        out[at] = 0;
        ok = EdWriteText(path, out) || EdFail("Dosya yazılamadı.");
    }
    free(text);
    free(out);
    return ok;
}
// Taranan kullanimlardan silinebilenleri dosya dosya siler (once EdScanUses).
static bool EdDropRemovableUses(void) {
    for (int i = 0; i < ed_use_count; ++i) {
        if (!ed_use_list[i].removable) continue;
        int owner = ed_use_list[i].asset, lines[ED_USES_MAX], n = 0;
        bool first = true;
        for (int j = 0; j < i; ++j) first &= !(ed_use_list[j].removable && ed_use_list[j].asset == owner);
        if (!first) continue;
        for (int j = i; j < ed_use_count; ++j)
            if (ed_use_list[j].removable && ed_use_list[j].asset == owner) lines[n++] = ed_use_list[j].line;
        wchar_t path[1024];
        if (owner == -1)
            wcscpy_s(path, 1024, ed_manifest_path);
        else if (owner < 0 || !MagEditorAssetPath(ed.project.entries[owner].file, path, 1024))
            continue;
        if (!EdDropLines(path, lines, n)) return false;
    }
    return true;
}
// Kullanimlariyla silme: silinebilen satirlar (kapi, konusma, ayar ...) kaldirilir, dosya Geri Donusum Kutusu'na gider.
// Betik/C/diyalog kullanimi varsa reddedilir (ed_use_list listesi neden'i tasir). Acik oda silinecekse once kapanir.
static bool EdDeleteAsset(int asset) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (asset < 0 || asset >= ed.project.count) return EdFail("Bir varlık seç.");
    if (EdDirty() && !EdLvSave()) return false;
    EdScanUses(asset);
    if (ed_use_blocking) {
        for (int i = 0; i < ed_use_count; ++i)
            if (!ed_use_list[i].removable) {
                char text[200];
                sprintf_s(text, sizeof(text), "Kullanılıyor: %.90s (önce oradan kaldır).", ed_use_list[i].where);
                return EdFail(text);
            }
        return EdFail("Kullanılıyor (önce oradan kaldır).");
    }
    if (ed_use_total > ed_use_count) return EdFail("Çok fazla kullanım; önce bir kısmını elle kaldır.");
    char file[256], sheet[80] = "";
    strcpy_s(file, sizeof(file), ed.project.entries[asset].file);
    if (ed.project.entries[asset].type == MAG_CONTENT_ANIMATION) { // kare sayfasi: baska kullanan yoksa onunla silinir
        wchar_t path[1024];
        char* text = malloc(ED_TEXT_BYTES);
        if (text && MagEditorAssetPath(file, path, 1024) && EdRead(path, text, ED_TEXT_BYTES)) {
            const char* s = strstr(text, "\nsheet @");
            if (s) (void)sscanf_s(s + 7, "%79s", sheet, (unsigned)sizeof(sheet));
        }
        free(text);
    }
    if (!EdDropRemovableUses()) return false;
    if (ed.loaded && !strcmp(ed.file, file) && !EdReopenProject(NULL)) return false; // acik oda kapanir
    if (ed.loaded) { // kendi satiri silinen acik oda diskten yeniden okunur
        char keep[256];
        strcpy_s(keep, sizeof(keep), ed.file);
        MagDataSession(false);
        if (!EdReopenProject(keep)) return false;
    }
    int now = EdFindAsset(file);
    if (now < 0 || !EdDeleteContent(now, true, true)) return false;
    int image = sheet[0] ? EdFindAsset(sheet) : -1; // ayni adim: Ctrl+Z ikisini birlikte geri getirir
    if (image >= 0 && ed.project.entries[image].type == MAG_CONTENT_IMAGE && EdScanUses(image) == 0)
        (void)EdDeleteContent(image, true, true);
    return true;
}

// Yazilan addan icerik adi: kucuk harf, rakam ve _; Turkce harfler cevrilir, bosluk/tire _ olur ("Ofis Anahtarı" ->
// ofis_anahtari). Donus: gecerli ad cikti.
static bool EdNameFromText(const char* text, char* out, size_t cap) {
    static const struct {
        const char* from;
        char to;
    } tr[] = {{"ç", 'c'}, {"Ç", 'c'}, {"ğ", 'g'}, {"Ğ", 'g'}, {"ı", 'i'}, {"İ", 'i'}, {"ö", 'o'},
              {"Ö", 'o'}, {"ş", 's'}, {"Ş", 's'}, {"ü", 'u'}, {"Ü", 'u'}, {"â", 'a'}, {"î", 'i'}, {"û", 'u'}};
    size_t n = 0;
    for (const char* p = text; *p && n + 1 < cap && n < 40;) {
        char c = 0;
        int len = 1;
        if ((u8)*p >= 0x80) {
            for (size_t k = 0; k < sizeof(tr) / sizeof(tr[0]) && !c; ++k)
                if (!strncmp(p, tr[k].from, strlen(tr[k].from))) c = tr[k].to, len = (int)strlen(tr[k].from);
            if (!c) { // bilinmeyen harf atlanir
                len = 1;
                while (((u8)p[len] & 0xC0) == 0x80) ++len;
            }
        } else if (*p >= 'A' && *p <= 'Z')
            c = (char)(*p + 32);
        else if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_')
            c = *p;
        else if (*p == ' ' || *p == '-' || *p == '.')
            c = '_';
        p += len;
        if (!c || (c == '_' && (n == 0 || out[n - 1] == '_'))) continue;
        if (n == 0 && c >= '0' && c <= '9') continue; // harfle baslar
        out[n++] = c;
    }
    while (n && out[n - 1] == '_') --n;
    out[n] = 0;
    return EdContentName(out);
}
// Kimligin ad kismi (room.mutfak -> mutfak).
static const char* EdAssetName(int asset) {
    const char* dot = strchr(ed.project.entries[asset].id, '.');
    return dot ? dot + 1 : ed.project.entries[asset].id;
}
// Ayni onekle bos ad: base, base_2, base_3 ...
static void EdFreeName(int asset, const char* base, char* out, size_t cap) {
    const char* id = ed.project.entries[asset].id;
    const char* dot = strchr(id, '.');
    int prefix = dot ? (int)(dot - id) : 0;
    for (int k = 1; k < 1000; ++k) {
        char name[48], ref[96];
        if (k == 1)
            sprintf_s(name, sizeof(name), "%.40s", base);
        else
            sprintf_s(name, sizeof(name), "%.36s_%d", base, k);
        sprintf_s(ref, sizeof(ref), "@%.*s.%s", prefix, id, name);
        if (EdFindAsset(ref) < 0) {
            strcpy_s(out, cap, name);
            return;
        }
    }
    strcpy_s(out, cap, base);
}
// Belirteci degistirir (path: . - / @ kelimenin parcasi). Donus: degisen sayisi, tasma -1.
static int EdSwapToken(const char* text, const char* from, const char* to, bool path, char* out, size_t cap) {
    size_t at = 0, n = strlen(from), m = strlen(to);
    int count = 0;
    const char* p = text;
    for (const char* hit = EdFindToken(text, text, from, path); hit; hit = EdFindToken(text, hit + n, from, path)) {
        size_t len = (size_t)(hit - p);
        if (at + len + m + 1 >= cap) return -1;
        memcpy(out + at, p, len);
        at += len;
        memcpy(out + at, to, m);
        at += m;
        p = hit + n;
        ++count;
    }
    size_t rest = strlen(p);
    if (at + rest + 1 >= cap) return -1;
    memcpy(out + at, p, rest + 1);
    return count;
}
// Dosyada sirayla belirtec degisimleri (pairs: from, to, path). Degisen varsa yazar.
static bool EdSwapInFile(const wchar_t* path, const char* const* from, const char* const* to, const bool* as_path, int n) {
    char* a = malloc(ED_TEXT_BYTES);
    char* b = malloc(ED_TEXT_BYTES);
    bool ok = true;
    if (a && b && EdRead(path, a, ED_TEXT_BYTES)) {
        int changed = 0;
        for (int k = 0; k < n && ok; ++k) {
            if (!from[k][0] || !strcmp(from[k], to[k])) continue;
            int c = EdSwapToken(a, from[k], to[k], as_path[k], b, ED_TEXT_BYTES);
            if (c < 0)
                ok = EdFail("Dosya yeniden yazılamayacak kadar büyük.");
            else if (c) {
                changed += c;
                memcpy(a, b, strlen(b) + 1);
            }
        }
        if (ok && changed && !EdWriteText(path, a)) ok = EdFail("Başvuru güncellenemedi.");
    }
    free(a);
    free(b);
    return ok;
}
// Dil dosyalari: satir <icerik>/<anahtar><TAB>metin. Adi degisen icerigin cevirileri ve seslendirmeleri onunla gider.
static bool EdRenameInLanguages(const char* old_id, const char* new_id) {
    static char codes[32][16];
    char ref_old[100], ref_new[100];
    sprintf_s(ref_old, sizeof(ref_old), "@%s", old_id);
    sprintf_s(ref_new, sizeof(ref_new), "@%s", new_id);
    const size_t n = strlen(old_id);
    bool ok = true;
    for (int i = 0, count = EdLanguages(codes, 32); i < count && ok; ++i) {
        char file[64];
        wchar_t path[1024];
        sprintf_s(file, sizeof(file), "lang/%s.tsv", codes[i]);
        char* rows = MagEditorAssetPath(file, path, 1024) ? EdReadAll(path) : NULL;
        if (!rows) continue;
        size_t lines = 1, at = 0;
        for (const char* c = rows; *c; ++c) lines += *c == '\n';
        const size_t cap = strlen(rows) + lines * 100 + 1;
        char* out = malloc(cap);
        int changed = 0;
        for (char* cursor = rows; out && *cursor && ok;) {
            char* line = cursor;
            while (*cursor && *cursor != '\n') ++cursor;
            const size_t len = (size_t)(cursor - line);
            const bool end = *cursor == '\n';
            if (end) ++cursor;
            const char* tab = memchr(line, '\t', len);
            const size_t value = tab ? (size_t)(tab + 1 - line) : len;
            size_t tail = len;
            while (tail > value && (line[tail - 1] == '\r' || line[tail - 1] == ' ')) --tail;
            const bool own = tab && len > n && !strncmp(line, old_id, n) && line[n] == '/';
            const bool voice = tab && tail - value == strlen(ref_old) && !strncmp(line + value, ref_old, tail - value);
            changed += own + voice;
            const char* text = own ? line + n : line;
            ok = AseAppend(out, cap, &at, "%s%.*s%s%.*s%s", own ? new_id : "", (int)(line + value - text), text, voice ? ref_new : "",
                           (int)(voice ? len - tail : len - value), voice ? line + tail : line + value, end ? "\n" : "");
        }
        if (!out || !ok) ok = EdFail("Dil dosyası yeniden yazılamadı.");
        else if (changed) ok = EdWriteText(path, out) || EdFail("Dil dosyası yazılamadı.");
        free(out), free(rows);
    }
    return ok;
}
// Yeniden adlandir: kimlik (room.oda1 -> room.mutfak), dosya adi (adi iceriyorsa) ve butun basvurular: diger iceriklerdeki
// @kimlik ve dosya yolu, project.mag kayitlari, betik ve src/game C kodundaki sabit (ROOM_ODA1 -> ROOM_MUTFAK).
static bool EdRenameAsset(int asset, const char* name) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (asset < 0 || asset >= ed.project.count) return EdFail("Bir varlık seç.");
    if (!EdContentName(name)) return EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
    MagContent c = ed.project.entries[asset];
    const char* dot = strchr(c.id, '.');
    if (!dot) return EdFail("Bu varlığın adı değiştirilemez.");
    const char* old = dot + 1;
    if (!strcmp(old, name)) return true;
    char id[96], ref_old[100], ref_new[100];
    sprintf_s(id, sizeof(id), "%.*s.%s", (int)(dot - c.id), c.id, name);
    sprintf_s(ref_old, sizeof(ref_old), "@%s", c.id);
    sprintf_s(ref_new, sizeof(ref_new), "@%s", id);
    if (EdFindAsset(ref_new) >= 0) return EdFail("Bu ad zaten var.");
    char const_old[72], const_new[72];
    MagConstantName(c.id, const_old, sizeof(const_old));
    MagConstantName(id, const_new, sizeof(const_new));
    bool named = EdHasConstant(c.type);
    if (named)
        for (size_t i = 0; i < sizeof(mag_script_constants) / sizeof(mag_script_constants[0]); ++i)
            if (!strcmp(mag_script_constants[i].name, const_new)) return EdFail("Bu ad motorun bir adıyla çakışıyor; başka ad seç.");
    // Dosya: adinda eski ad geciyorsa ayni yerde yeni adla (story/oda1_talk.mag -> story/mutfak_talk.mag).
    char file[256];
    strcpy_s(file, sizeof(file), c.file);
    {
        const char* slash = strrchr(c.file, '/');
        const char* base = slash ? slash + 1 : c.file;
        const char* hit = strstr(base, old);
        if (hit) {
            sprintf_s(file, sizeof(file), "%.*s%s%s", (int)(hit - c.file), c.file, name, hit + strlen(old));
            wchar_t to[1024];
            bool taken = !MagContentFile(file, c.type) || EdFindAsset(file) >= 0 || !MagEditorAssetPath(file, to, 1024) ||
                         GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES;
            if (taken) strcpy_s(file, sizeof(file), c.file);
        }
    }
    if (EdDirty() && !EdLvSave()) return false;
    char keep[256];
    strcpy_s(keep, sizeof(keep), ed.loaded ? (!strcmp(ed.file, c.file) ? file : ed.file) : "");
    char line[400];
    sprintf_s(line, sizeof(line), "%s %s %s", mag_content_types[c.type], id, file);
    if (!EdManifestLine(c.id, line)) return false;
    if (strcmp(file, c.file)) {
        wchar_t from[1024], to[1024];
        if (!MagEditorAssetPath(c.file, from, 1024) || !MagEditorAssetPath(file, to, 1024)) return EdFail("Geçersiz dosya yolu.");
        EdMakeDirs(to);
        EdJournalTouch(from);
        EdJournalTouch(to);
        if (!MoveFileExW(from, to, MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH)) return EdFail("Dosya taşınamadı.");
    }
    // Esya: kosullarda @ olmadan da gecer (ITEM.item.anahtar, item|item.anahtar|).
    // Oda ve gorev de: ROOM.room.x, VISITED.room.x, QUEST.quest.x (Eksikler 13).
    const bool item = c.type == MAG_CONTENT_ITEM, room = c.type == MAG_CONTENT_ROOM, quest = c.type == MAG_CONTENT_QUEST;
    const char* prefix = room ? "ROOM" : quest ? "QUEST" : "ITEM";
    char cond_old[104], cond_new[104], more_old[104], more_new[104];
    sprintf_s(cond_old, sizeof(cond_old), "%s.%s", prefix, c.id);
    sprintf_s(cond_new, sizeof(cond_new), "%s.%s", prefix, id);
    sprintf_s(more_old, sizeof(more_old), "VISITED.%s", c.id);
    sprintf_s(more_new, sizeof(more_new), "VISITED.%s", id);
    const char* from[5] = {ref_old, c.file, item || room || quest ? cond_old : "", item ? c.id : room ? more_old : "", const_old};
    const char* to[5] = {ref_new, file, cond_new, item ? id : more_new, const_new};
    const bool as_path[5] = {true, true, true, true, false};
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        wchar_t path[1024];
        if (!EdTextContent(e->type) || !MagEditorAssetPath(i == asset ? file : e->file, path, 1024)) continue;
        if (!EdSwapInFile(path, from, to, as_path, e->type == MAG_CONTENT_SCRIPT && named ? 5 : 4)) return false;
    }
    static char tiles[MAG_LAYOUT_LIMIT][256];
    for (int i = 0, n = item || room || quest ? EdTileFiles(tiles, MAG_LAYOUT_LIMIT) : 0; i < n; ++i) { // karo katmaninin kosulu
        wchar_t path[1024];
        if (MagEditorAssetPath(tiles[i], path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES && !EdSwapInFile(path, from, to, as_path, 4)) return false;
    }
    for (int i = 0, extra = EdExtraScripts(); i < extra; ++i) {
        wchar_t path[1024];
        if (MagEditorAssetPath(ed_extra_scripts[i], path, 1024) && !EdSwapInFile(path, from, to, as_path, named ? 5 : 4)) return false;
    }
    const char* row_from[3] = {ref_old, from[2], room ? more_old : ""}; // basarimin kosulu da (Eksikler 19)
    const char* row_to[3] = {ref_new, to[2], more_new};
    if (!EdSwapInFile(ed_manifest_path, row_from, row_to, as_path, 3)) return false;
    if (!EdRenameInLanguages(c.id, id)) return false; // ceviriler ve seslendirmeler (Eksikler 18)
    { // hikaye panosu (28.2): bagli icerik ve sahne baslangicindaki esya/gorev adi
        wchar_t path[1024];
        const char* bare_from[2] = {ref_old, c.id};
        const char* bare_to[2] = {ref_new, id};
        if (MagEditorAssetPath("board.mag", path, 1024) && !EdSwapInFile(path, bare_from, bare_to, as_path, 2)) return false;
        // Test kurallari ve hata kayitlari (Eksikler 13): ROOM.room.x, QUEST.quest.x.done, room.x
        static const wchar_t* const tests[2] = {L"rules.mag", L"issues.mag"};
        for (int i = 0; i < 2; ++i) {
            swprintf_s(path, 1024, L"%ls\\..\\tests\\%ls", mag_editor_root, tests[i]);
            if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES && !EdSwapInFile(path, from, to, as_path, 4)) return false;
            if (i && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES && !EdSwapInFile(path, bare_from + 1, bare_to + 1, as_path, 1)) return false;
        }
    }
    if (named) {
        wchar_t dir[1100], pattern[1200];
        swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
        swprintf_s(pattern, 1200, L"%ls\\*", dir);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW(pattern, &f);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                const wchar_t* ext = wcsrchr(f.cFileName, L'.');
                if (!ext || (_wcsicmp(ext, L".c") && _wcsicmp(ext, L".h")) || !_wcsicmp(f.cFileName, L"content.h")) continue;
                wchar_t path[1300];
                swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
                if (!EdSwapInFile(path, from + 4, to + 4, as_path + 4, 1)) break;
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    MagDataSession(false);
    return EdReopenProject(keep[0] ? keep : NULL);
}

static int EdNewCinema(const char* name, int kind); // cinema/editor_cinema.c
// Yeni icerik (varlik listesinin + menusu): tur basina varsayilan govde. Donus: yeni sira ya da -1.
static bool EdCanCreate(MagContentType type) {
    return type == MAG_CONTENT_ROOM || type == MAG_CONTENT_ITEM || type == MAG_CONTENT_CHARACTER || type == MAG_CONTENT_TEMPLATE ||
           type == MAG_CONTENT_DIALOGUE || type == MAG_CONTENT_QUEST || type == MAG_CONTENT_UI || type == MAG_CONTENT_SCRIPT || type == MAG_CONTENT_CINEMA;
}
static int EdCreateNamed(MagContentType type, const char* name) {
    if (ed.playing) {
        EdFail("Önce önizlemeyi durdur.");
        return -1;
    }
    if (EdDirty() && !EdLvSave()) return -1;
    char upper[64];
    EdUpperName(name, upper, sizeof(upper));
    if (ed_new_title[0]) strcpy_s(upper, sizeof(upper), ed_new_title);
    switch (type) {
    case MAG_CONTENT_ROOM:
    case MAG_CONTENT_ITEM:
    case MAG_CONTENT_CHARACTER: return EdNewContent(type, name);
    case MAG_CONTENT_TEMPLATE:
        return EdAddContent(MAG_CONTENT_TEMPLATE, name, "MAG_TEMPLATE 1\nkind prop\nsize 48 32\ncolor 866C4F\n");
    case MAG_CONTENT_DIALOGUE: {
        int speaker = -1;
        for (int i = 0; i < ed.project.count && speaker < 0; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_CHARACTER) speaker = i;
        if (speaker < 0) {
            EdFail("Önce bir karakter ekle (diyaloğun konuşanı).");
            return -1;
        }
        return EdNewDialogue(name, speaker);
    }
    case MAG_CONTENT_QUEST: return EdNewQuest(name, upper, 3);
    case MAG_CONTENT_UI: return EdNewScreen(name);
    case MAG_CONTENT_CINEMA: return EdNewCinema(name, 0); // bos sahne; sablonlar Sinematik ekraninda
    case MAG_CONTENT_SCRIPT: { // betik parcasi: ana betik include ile alir
        char id[64], file[96], body[256];
        sprintf_s(id, sizeof(id), "script.%s", name);
        sprintf_s(file, sizeof(file), "%s.magc", name);
        sprintf_s(body, sizeof(body), "// %s: ana betikte (main.magc) en uste include \"%s.magc\"; yaz.\n", name, name);
        return EdRegisterContent(MAG_CONTENT_SCRIPT, id, file, body, NULL);
    }
    default: EdFail("Bu tür buradan eklenmez."); return -1;
    }
}

// --- Dunya baglantilari --------------------------------------------------------------------------------------------------
// room odasinda hedefi target (target < 0: hepsi) olan kapi satirlarini siler. Donus: silinen sayisi (-1 hata).
static int EdRoomDropDoors(int room, int target) {
    static char text[ED_TEXT_BYTES], kept[ED_TEXT_BYTES];
    if (!EdRoomRead(room, text, sizeof(text))) return -1;
    int lines[64], n = 0, line = 1;
    for (const char* p = text; *p && n < 64; ++line) {
        const char* end = strchr(p, '\n');
        char row[512];
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len < sizeof(row)) {
            memcpy(row, p, len);
            row[len] = 0;
            char side[16], ref[96];
            int offset;
            if (sscanf_s(row, "door %15s %d %95s", side, (unsigned)sizeof(side), &offset, ref, (unsigned)sizeof(ref)) == 3) {
                int t = EdFindAsset(ref);
                if (t >= 0 && (target < 0 || t == target)) lines[n++] = line;
            }
        }
        p = end ? end + 1 : p + len;
    }
    if (!n) return 0;
    size_t at = 0;
    line = 1;
    for (const char* p = text; *p; ++line) {
        const char* end = strchr(p, '\n');
        const size_t len = end ? (size_t)(end - p) + 1 : strlen(p);
        bool drop = false;
        for (int k = 0; k < n; ++k) drop |= lines[k] == line;
        if (!drop) memcpy(kept + at, p, len), at += len;
        p += len;
    }
    kept[at] = 0;
    return EdRoomStore(room, kept) ? n : -1;
}
// Acik oda diskte degistiyse yeniden okunur (kaydedilmemis degisiklik once kaydedilmistir).
static bool EdReloadOpenRoom(void) {
    if (!ed.loaded) return true;
    int asset = ed.asset;
    MagDataSession(false);
    ed.saved = ed.doc; // EdOpenRoom kirli belgeyi reddeder; diskteki yeni hal okunur
    strcpy_s(ed.saved_extras, sizeof(ed.saved_extras), ed.extras);
    return EdOpenRoom(asset);
}
// Iki oda arasindaki kapi ciftini (iki yondeki kapilar) kaldirir.
static bool EdWorldDisconnect(int a, int b) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (a < 0 || b < 0 || a == b) return EdFail("İki oda seç.");
    if (EdDirty() && !EdLvSave()) return false;
    int x = EdRoomDropDoors(a, b), y = x < 0 ? -1 : EdRoomDropDoors(b, a);
    if (x < 0 || y < 0) return EdFail("Oda dosyası yazılamadı.");
    if (!x && !y) return EdFail("Bu odalar bağlı değil.");
    return EdReloadOpenRoom();
}
// Odanin butun baglantilari: kendi kapilari ve baska odalardan ona acilan kapilar.
static bool EdWorldDisconnectAll(int room) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (room < 0) return EdFail("Bir oda seç.");
    if (EdDirty() && !EdLvSave()) return false;
    int total = EdRoomDropDoors(room, -1);
    for (int i = 0; i < ed.project.count && total >= 0; ++i)
        if (i != room && ed.project.entries[i].type == MAG_CONTENT_ROOM) {
            int n = EdRoomDropDoors(i, room);
            total = n < 0 ? -1 : total + n;
        }
    if (total < 0) return EdFail("Oda dosyası yazılamadı.");
    if (!total) return EdFail("Bu odanın bağlantısı yok.");
    return EdReloadOpenRoom();
}
