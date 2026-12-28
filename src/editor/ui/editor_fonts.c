// Yazi tipleri (Asama 21.1): kullanici istedigi fontu ekler. TTF/OTF ya da resimden font (PNG) data/fonts altina kopyalanir,
// tanim dosyasi (MAG_FONT 1) yazilir ve 'font font.ad fonts/ad.mag' kaydi eklenir. Varsayilan font ayar dosyasinda
// ('font @font.ad'), karakterin konusma fontu karakter dosyasinda ('font|@font.ad'). Kapsam: projedeki diyalog metinlerinde
// fontun (ve yedeklerinin) cizemedigi harfler.
static bool EdEnsureFolder(wchar_t* path) {
    for (wchar_t* p = path; *p; ++p)
        if (*p == L'/') *p = L'\\';
    wchar_t dir[1024];
    wcscpy_s(dir, 1024, path);
    wchar_t* slash = wcsrchr(dir, L'\\');
    if (!slash) return false;
    *slash = 0;
    return CreateDirectoryW(dir, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}
static int EdImportFont(const wchar_t* source, const char* name, int size) {
    if (!EdContentName(name)) {
        EdFail("Font adı: küçük harf, rakam ve _ (en fazla 40), harfle başlar.");
        return -1;
    }
    const wchar_t* ext = source ? wcsrchr(source, L'.') : NULL;
    // .ttc (birden cok yazi tipi; Japonca ve Cince olanlar cogu kez boyledir) .ttf adiyla kopyalanir, ilk yazi tipi kullanilir
    bool png = ext && !_wcsicmp(ext, L".png"), ttf = ext && (!_wcsicmp(ext, L".ttf") || !_wcsicmp(ext, L".ttc")), otf = ext && !_wcsicmp(ext, L".otf");
    if (!png && !ttf && !otf) {
        EdFail("Font dosyası .ttf, .otf, .ttc ya da .png olmalı.");
        return -1;
    }
    if (!png && (size < 4 || size > 200)) {
        EdFail("Font boyutu 4..200 piksel.");
        return -1;
    }
    char id[64], file[96], desc[96], ref[72];
    snprintf(id, sizeof(id), "font.%s", name);
    snprintf(ref, sizeof(ref), "@%s", id);
    snprintf(desc, sizeof(desc), "fonts/%s.mag", name);
    snprintf(file, sizeof(file), "fonts/%s%s", name, png ? ".png" : ttf ? ".ttf" : ".otf");
    if (EdFindAsset(ref) >= 0) {
        EdFail("Bu adla font zaten var.");
        return -1;
    }
    wchar_t path[1024];
    if (!MagEditorAssetPath(file, path, 1024) || !EdEnsureFolder(path) || !EdJournalTouch(path) ||
        !CopyFileW(source, path, FALSE)) {
        EdFail("Font dosyası projeye kopyalanamadı.");
        return -1;
    }
    char body[1024];
    if (png) {
        char image_line[160], image_ref[80];
        snprintf(image_ref, sizeof(image_ref), "@image.%s_font", name);
        snprintf(image_line, sizeof(image_line), "image image.%s_font %s", name, file);
        if (!EdProjectAppend(image_line)) return -1;
        MagImage decoded = {0};
        if (!MagDecodePNG(file, &decoded)) {
            EdFail("PNG okunamadı.");
            return -1;
        }
        int w = decoded.width / 16, h = decoded.height / 6;
        free(decoded.pixels);
        if (w < 2 || h < 2) {
            EdFail("Resimden font: 16 sütun x 6 satır ASCII ızgarası bekleniyor (en az 32x12 piksel).");
            return -1;
        }
        char chars[100];
        int n = 0;
        for (int c = 32; c < 127; ++c) chars[n++] = (char)c;
        chars[n] = 0;
        snprintf(
            body, sizeof(body),
            "MAG_FONT 1\n# Resimden font: 16 sütun x 6 satır, ASCII 32..126 sırasıyla. Farklı ızgara için cell ve chars satırlarını düzenleyin.\nimage %s\ncell %d %d\nchars %s\nfallback pixel\n# license LISANS (or. CC0, OFL-1.1): paketlemede gerekir\n",
            image_ref, w, h, chars);
    } else
        snprintf(body, sizeof(body),
                 "MAG_FONT 1\nfile %s\nsize %d\nfallback pixel\n# license LISANS (or. OFL-1.1): paketlemede gerekir\n", file,
                 size);
    return EdRegisterContent(MAG_CONTENT_FONT, id, desc, body, NULL);
}
static bool EdFontRef(const char* ref) {
    if (!strcmp(ref, "pixel")) return true;
    int a = EdFindAsset(ref);
    return a >= 0 && ed.project.entries[a].type == MAG_CONTENT_FONT;
}
// Karakterin konusma fontu: ref bos ise satir silinir. Diger satirlar aynen kalir.
static bool EdSetCharacterFont(int asset, const char* ref) {
    static MnCharacter check;
    if (!EdCharacterLoad(asset, &check)) return false;
    if (ref[0] && !EdFontRef(ref)) return EdFail("Font projede yok (@font.ad ya da pixel).");
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES];
    wchar_t path[1024];
    size_t at = 0;
    out[0] = 0;
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Karakter dosyası okunamadı.");
    for (char* cursor = text; *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        if (!strncmp(line, "font|", 5)) continue;
        if (!AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Karakter dosyası çok büyük.");
    }
    if (ref[0] && !AseAppend(out, sizeof(out), &at, "font|%s\n", ref)) return EdFail("Karakter dosyası çok büyük.");
    static char verify[ED_TEXT_BYTES];
    strcpy_s(verify, sizeof(verify), out);
    if (!MnParseCharacter(verify, &check)) return EdFail("Font satırı geçersiz.");
    return EdWriteText(path, out);
}
// Oyunun varsayilan fontu: ilk ayar dosyasina 'font ref' (yoksa settings.game olusturulur; editorde Oynat ilk ayari uygular).
// Ayar dosyasina 'anahtar deger' (varsa degistirir; ayar dosyasi yoksa settings.game olusturulur). Asama 21.4: menu, pause.
// ref NULL: anahtar silinir (25.7c).
static bool EdSetSettingKey(const char* key, const char* ref) {
    int s = -1;
    for (int a = 0; a < ed.project.count && s < 0; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_SETTINGS) s = a;
    if (s < 0 && !ref) return true;
    if (s < 0) {
        char body[400], check[400];
        MagSettings first;
        snprintf(body, sizeof(body), "MAG_SETTINGS 1\n# Ortak oyun ayarlari.\n%s %s\n", key, ref);
        strcpy_s(check, sizeof(check), body);
        if (!MagParseSettings(check, "settings/game.mag", &first)) return EdFail(MagSettingsError());
        return EdRegisterContent(MAG_CONTENT_SETTINGS, "settings.game", "settings/game.mag", body, NULL) >= 0;
    }
    static char text[MAG_SETTINGS_BYTES], out[MAG_SETTINGS_BYTES];
    wchar_t path[1024];
    size_t at = 0;
    out[0] = 0;
    if (!MagEditorAssetPath(ed.project.entries[s].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Ayar dosyası okunamadı.");
    for (char* cursor = text; *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        char prefix[96];
        snprintf(prefix, sizeof(prefix), "%s ", key);
        if (!strncmp(line, prefix, strlen(prefix))) continue;
        if (!AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Ayar dosyası çok büyük.");
    }
    if (ref && !AseAppend(out, sizeof(out), &at, "%s %s\n", key, ref)) return EdFail("Ayar dosyası çok büyük.");
    static char verify[MAG_SETTINGS_BYTES];
    MagSettings parsed;
    strcpy_s(verify, sizeof(verify), out);
    if (!MagParseSettings(verify, ed.project.entries[s].file, &parsed)) return EdFail(MagSettingsError());
    return EdWriteText(path, out);
}
// Ilk ayar dosyasindaki 'anahtar deger' satirinin degeri (yoksa bos, false).
static bool EdSettingValue(const char* key, char* out, size_t cap) {
    out[0] = 0;
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_SETTINGS) continue;
        static char text[MAG_SETTINGS_BYTES];
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) return false;
        size_t n = strlen(key);
        for (char* line = text; *line;) {
            char* end = line;
            while (*end && *end != '\n') ++end;
            if (!strncmp(line, key, n) && line[n] == ' ') {
                const char* v = line + n + 1;
                size_t m = 0;
                bool rest = !strncmp(key, "window_", 7) || !strncmp(key, "text ", 5); // 27.5g: pencere ayari, motor yazisi satirin tamami
                while (v[m] && v[m] != '\r' && v[m] != '\n' && v[m] != '#' && (rest || v[m] != ' ') && m + 1 < cap) out[m] = v[m], ++m;
                while (m && out[m - 1] == ' ') --m;
                out[m] = 0;
                return m > 0;
            }
            line = *end ? end + 1 : end;
        }
        return false;
    }
    return false;
}
// Oyunun ic cozunurlugu (ayar resolution GENxYUK; motor Engine_ProjectResolution ile ayni kural). Yoksa false.
// ed_revision ile onbellek: onizleme her karede sorar.
static bool EdGameResolution(int* w, int* h) {
    static unsigned revision = 0xFFFFFFFFu;
    static int count = -1, cw, ch;
    if (revision != ed_revision || count != ed.project.count) {
        char v[32];
        int a = 0, b = 0;
        char tail = 0;
        revision = ed_revision, count = ed.project.count, cw = ch = 0;
        if (EdSettingValue("resolution", v, sizeof(v)) && sscanf_s(v, "%dx%d%c", &a, &b, &tail, 1u) == 2 && a >= 320 && b >= 180)
            cw = a, ch = b;
    }
    if (!cw) return false;
    *w = cw, *h = ch;
    return true;
}
// Hazir yazi tipleri (kullanici istegi): motor deposunun third_party/fonts klasorunde (OFL). Editor klasorunden yukari
// aranir (testler build\jobs\<test>\<yapi> altinda calisir). Secilince projeye kopyalanir; zaten varsa olan kullanilir.
static const struct {
    const char *label, *file, *name;
    int size;
} ed_ready_fonts[] = {
    {"Press Start 2P (piksel, kalın)", "PressStart2P-Regular.ttf", "press_start", 16},
    {"VT323 (eski terminal)", "VT323-Regular.ttf", "vt323", 24},
    {"Silkscreen (küçük piksel)", "Silkscreen-Regular.ttf", "silkscreen", 16},
    {"Pixelify Sans (yumuşak piksel)", "PixelifySans.ttf", "pixelify", 24},
    {"IM Fell English (eski kitap)", "IMFellEnglish-Regular.ttf", "im_fell", 28},
    {"Cinzel (Roma başlık)", "Cinzel.ttf", "cinzel", 26},
};
enum { ED_READY_FONTS = sizeof(ed_ready_fonts) / sizeof(ed_ready_fonts[0]) };
static bool EdReadyFontPath(int i, wchar_t* out, size_t cap) {
    if (i < 0 || i >= ED_READY_FONTS) return false;
    wchar_t dir[1024];
    DWORD n = GetModuleFileNameW(NULL, dir, 1024);
    if (!n || n >= 1024) return false;
    for (int up = 0; up < 8; ++up) {
        wchar_t* slash = wcsrchr(dir, L'\\');
        if (!slash) return false;
        *slash = 0;
        swprintf_s(out, cap, L"%ls\\third_party\\fonts\\%hs", dir, ed_ready_fonts[i].file);
        if (GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES) return true;
    }
    return EdFail("Hazır yazı tipi bulunamadı (third_party\\fonts).");
}
// Projede yoksa ekler; donus: varlik sirasi (-1 hata).
static int EdReadyFontAdd(int i) {
    if (i < 0 || i >= ED_READY_FONTS) return -1;
    char ref[72];
    snprintf(ref, sizeof(ref), "@font.%s", ed_ready_fonts[i].name);
    int have = EdFindAsset(ref);
    if (have >= 0) return have;
    wchar_t path[1024];
    if (!EdReadyFontPath(i, path, 1024)) return -1;
    int a = EdImportFont(path, ed_ready_fonts[i].name, ed_ready_fonts[i].size);
    if (a < 0) return -1;
    // Lisans: tanimda 'license OFL-1.1' (paketleme ister), lisans metni fontun yaninda (OFL bunu ister).
    char desc[96], copy[96];
    snprintf(desc, sizeof(desc), "fonts/%s.mag", ed_ready_fonts[i].name);
    snprintf(copy, sizeof(copy), "fonts/%s.OFL.txt", ed_ready_fonts[i].name);
    wchar_t dpath[1024], lsrc[1024], ldst[1024];
    static char text[4096];
    if (MagEditorAssetPath(desc, dpath, 1024) && EdRead(dpath, text, sizeof(text))) {
        char* line = strstr(text, "# license");
        if (line) {
            char* end = strchr(line, '\n');
            char out[4096];
            snprintf(out, sizeof(out), "%.*slicense OFL-1.1%s", (int)(line - text), text, end ? end : "\n");
            (void)EdWriteText(dpath, out);
        }
    }
    wcscpy_s(lsrc, 1024, path);
    wchar_t* dot = wcsrchr(lsrc, L'.');
    if (dot) *dot = 0, wcscat_s(lsrc, 1024, L".OFL.txt");
    if (MagEditorAssetPath(copy, ldst, 1024) && EdJournalTouch(ldst)) (void)CopyFileW(lsrc, ldst, FALSE);
    return a;
}
// Disaridan font: addan icerik adi (kucuk harf, rakam, _; harfle baslar), varsa _2, _3 ...
static int EdImportFontFile(const wchar_t* path, int size) {
    const wchar_t* base = path;
    for (const wchar_t* c = path; *c; ++c)
        if (*c == L'\\' || *c == L'/') base = c + 1;
    char name[48] = "";
    size_t n = 0;
    for (const wchar_t* c = base; *c && *c != L'.' && n < 30; ++c) {
        wchar_t w = *c;
        if (w >= L'A' && w <= L'Z') w = (wchar_t)(w - L'A' + L'a');
        if ((w >= L'a' && w <= L'z') || (w >= L'0' && w <= L'9')) name[n++] = (char)w;
        else if (n && name[n - 1] != '_') name[n++] = '_';
    }
    while (n && name[n - 1] == '_') --n;
    name[n] = 0;
    if (!n || !(name[0] >= 'a' && name[0] <= 'z')) {
        memmove(name + 5, name, n + 1);
        memcpy(name, "font_", 5);
    }
    char ref[72], try_name[48];
    strcpy_s(try_name, sizeof(try_name), name);
    for (int k = 2; k < 100; ++k) {
        snprintf(ref, sizeof(ref), "@font.%s", try_name);
        if (EdFindAsset(ref) < 0) break;
        snprintf(try_name, sizeof(try_name), "%s_%d", name, k);
    }
    return EdImportFont(path, try_name, size);
}
// Font taniminin yanindaki dosyalar: TTF/OTF ('file') ve lisans metni (<tanim>.OFL.txt, varsa). Paketleme bunlari da alir.
static int EdFontFiles(int asset, char out[2][256]) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_FONT) return 0;
    wchar_t path[1024];
    static char text[16384];
    int n = 0;
    const char* def = ed.project.entries[asset].file;
    if (MagEditorAssetPath(def, path, 1024) && EdRead(path, text, sizeof(text)))
        for (const char* p = text; *p && !n;) {
            const char* end = strchr(p, '\n');
            if (!strncmp(p, "file ", 5)) {
                size_t len = (end ? (size_t)(end - p) : strlen(p)) - 5;
                if (len && p[5 + len - 1] == '\r') --len;
                if (len && len < 256) memcpy(out[n], p + 5, len), out[n++][len] = 0;
            }
            p = end ? end + 1 : p + strlen(p);
        }
    const char* dot = strrchr(def, '.');
    snprintf(out[n], 256, "%.*s.OFL.txt", (int)(dot ? dot - def : (ptrdiff_t)strlen(def)), def);
    if (MagEditorAssetPath(out[n], path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) ++n;
    return n;
}
// Fontun boyu (tanimdaki 'size' satiri; resim fontunda satir yoksa 0).
static int EdFontSize(int asset) {
    wchar_t path[1024];
    static char text[16384];
    int size = 0;
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_FONT ||
        !MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return 0;
    const char* line = strstr(text, "\nsize ");
    if (line) (void)sscanf_s(line + 6, "%d", &size);
    return size;
}
static bool EdSetFontSize(int asset, int size) {
    if (size < 4 || size > 200) return EdFail("Font boyutu 4..200 piksel.");
    if (!EdFontSize(asset)) return EdFail("Bu yazı tipinin boyu resminden gelir.");
    wchar_t path[1024];
    static char text[16384], out[16400];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text))) return EdFail("Yazı tipi dosyası okunamadı.");
    const char* line = strstr(text, "\nsize ");
    const char* end = line + 1 + strcspn(line + 1, "\r\n");
    snprintf(out, sizeof(out), "%.*ssize %d%s", (int)(line + 1 - text), text, size, end);
    const bool ok = EdWriteText(path, out);
    MagFontsReset();
    return ok;
}
// Oyunun butun yazilarinda (konusma, esya, ekran, gorev, sinematik, motor yazilari) fontun kendisinde olmayan harfler; bunlar
// yedek fonttan cizilir. out: "ğ ş €", donus: farkli harf sayisi (en cok 64).
static int EdFontMissing(int font, char* out, size_t cap) {
    u32 seen[64];
    int count = 0;
    size_t at = 0;
    out[0] = 0;
    char* table = EdTextTableAll(NULL);
    for (int part = -1; part < MSG_COUNT && count < 64; ++part) {
        const char* p = part < 0 ? table : MagText((MagMessage)part);
        bool id = part < 0; // tabloda sekmeye kadar kimlik
        for (; p && *p && count < 64;) {
            size_t used = 1;
            const u32 c = MagUTF8(p, strlen(p) < 4 ? strlen(p) : 4, &used);
            const char* here = p;
            p += used ? used : 1;
            if (part < 0 && c == '\n') id = true;
            else if (id) id = c != '\t';
            else if (c > ' ' && !MagFontHas(font, c)) {
                bool dup = false;
                for (int s = 0; s < count; ++s) dup = dup || seen[s] == c;
                if (dup) continue;
                seen[count++] = c;
                if (!AseAppend(out, cap, &at, "%s%.*s", count > 1 ? " " : "", (int)used, here)) break;
            }
        }
    }
    free(table);
    return count;
}
static bool EdSetDefaultFont(const char* ref) {
    if (!EdFontRef(ref)) return EdFail("Font projede yok (@font.ad ya da pixel).");
    return EdSetSettingKey("font", ref);
}
// Projedeki diyalog ve secenek metinlerinde fontun (ve yedeklerinin) cizemedigi farkli harfler; out: "ğ ş €", donus: sayi.
static int EdFontCoverage(int font, char* out, size_t cap) {
    int count = 0;
    size_t at = 0;
    out[0] = 0;
    u32 seen[64];
    static MnLayout layout;
    static char text[ED_TEXT_BYTES];
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_DIALOGUE) continue;
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (char* cursor = text; *cursor;) {
            char* line = cursor;
            while (*cursor && *cursor != '\n') ++cursor;
            if (*cursor) *cursor++ = 0;
            char* c[12];
            int k = EdDlgFields(line, c, 12);
            const char* body = k == 4 && !strcmp(c[0], "node") ? c[3] : k == 9 && !strcmp(c[0], "choice") ? c[3] : NULL;
            if (body) body = MagExpand(body);
            if (!body || !MnLayoutTextPx(body, NULL, 0, 0, 0, &layout)) continue;
            for (int i = 0; i < layout.count && count < 64; ++i) {
                size_t used;
                u32 ch = MagUTF8(body + layout.glyph[i].byte, layout.glyph[i].len, &used);
                if (ch == ' ' || ch == '\n' || MagFontHas(MagFontResolve(font, ch), ch)) continue;
                bool dup = false;
                for (int s = 0; s < count; ++s) dup = dup || seen[s] == ch;
                if (dup) continue;
                seen[count++] = ch;
                char glyph[8] = {0};
                memcpy(glyph, body + layout.glyph[i].byte, layout.glyph[i].len < 7 ? layout.glyph[i].len : 7);
                if (!AseAppend(out, cap, &at, "%s%s", count > 1 ? " " : "", glyph)) return count;
            }
        }
    }
    return count;
}
// Ceviri tablosu (Asama 21.2): lang/<kod>.tsv olusturur ya da eksik kimlikleri ekler. Her eksik kimlik icin kaynak metin
// yorum satirinda ("# kaynak"), ardindan bos ceviri satiri ("kimlik<TAB>"): bos ceviri eksik sayilir ve project_check uyarir.
static int EdNewLanguage(const char* code) {
    if (!MagLanguageCode(code)) {
        EdFail("Dil kodu: 2..8 küçük harf ya da - (en, de, pt-br).");
        return -1;
    }
    char file[64];
    sprintf_s(file, sizeof(file), "lang/%s.tsv", code);
    wchar_t path[1024];
    if (!MagEditorAssetPath(file, path, 1024)) {
        EdFail("Dil dosyasının yolu yok.");
        return -1;
    }
    char* table = EdTextTableAll(NULL);
    const bool exists = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    char* old = exists ? EdReadAll(path) : _strdup("");
    char* parsed = old ? _strdup(old) : NULL;
    const size_t cap = (table ? strlen(table) * 3 : 0) + (old ? strlen(old) : 0) + 4096; // her satir: '# metin', 'kimlik<TAB>'
    char* out = malloc(cap);
    MagTrTable present = {.keep_empty = true};
    char error[200] = "";
    int added = 0;
    size_t at = 0;
    bool ok = table && old && parsed && out;
    if (!ok) EdFail("Çeviri tablosu okunamadı ya da bellek yetmedi.");
    else if (!MagTrParse(parsed, &present, error, sizeof(error))) { // bozuk tabloya ekleme yapma: hatayi soyle
        char message[300];
        snprintf(message, sizeof(message), "%s: %.200s", file, error);
        ok = EdFail(message);
    }
    if (ok) {
        out[0] = 0;
        ok = exists ? AseAppend(out, cap, &at, "%s%s", old, old[0] && old[strlen(old) - 1] != '\n' ? "\n" : "")
                    : AseAppend(out, cap, &at,
                                "# MAG çeviri tablosu: kimlik<TAB>çeviri. Boş çeviri kaynak metne düşer; \\n yeni satır; {mood} gibi "
                                "işaretleri koruyun.\n");
        for (char* cursor = table; *cursor && ok;) {
            char* row = cursor;
            while (*cursor && *cursor != '\n') ++cursor;
            if (*cursor) *cursor++ = 0;
            char* tab = strchr(row, '\t');
            if (!tab) continue;
            *tab = 0;
            if (MagTrFind(&present, row) >= 0) continue;
            ok = AseAppend(out, cap, &at, "# %s\n%s\t\n", tab + 1, row);
            ++added;
        }
        ok = (ok && EdEnsureFolder(path) && EdWriteText(path, out)) || EdFail("Çeviri tablosu yazılamadı.");
    }
    MagTrFree(&present);
    free(table), free(old), free(parsed), free(out);
    return ok ? added : -1;
}
// Etkin projedeki dil kodlari (lang/*.tsv, gecerli kodlar).
static int EdLanguages(char codes[][16], int cap) {
    int n = 0;
    wchar_t pattern[1024];
    if (!MagEditorAssetPath("lang", pattern, 1024) || wcscat_s(pattern, 1024, L"\\*.tsv")) return 0;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        char name[64];
        if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof(name), NULL, NULL)) continue;
        char* dot = strrchr(name, '.');
        if (!dot) continue;
        *dot = 0;
        if (MagLanguageCode(name) && n < cap) strcpy_s(codes[n++], 16, name);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return n;
}
// Bir kimligin ceviri metni (bos ya da yoksa false).
static bool EdTranslation(const char* code, const char* id, char* out, size_t cap) {
    char file[64];
    sprintf_s(file, sizeof(file), "lang/%s.tsv", code);
    char* data = NULL;
    if (!MagTrReadFile(file, &data)) return false;
    MagTrTable words = {0};
    char error[200];
    const int have = MagTrParse(data, &words, error, sizeof(error)) ? MagTrFind(&words, id) : -1;
    const bool found = have >= 0;
    if (found) strncpy_s(out, cap, words.entries[have].text, _TRUNCATE);
    MagTrFree(&words);
    free(data);
    return found;
}
