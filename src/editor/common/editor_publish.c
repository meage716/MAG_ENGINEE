// Paketleme (23.2): oyunu tek klasore cikarir: <cikti>\<oyun>.exe (hazir oynatici mag_player.exe, derleyici gerekmez) ve
// <cikti>\data\ altinda yalniz oyunun kullandigi dosyalar. Pakete girenler: project.mag, projedeki her icerik dosyasi
// (lore haric: yazar notudur), betiklerin include ettigi dosyalar, odalarin 'tiles' kaydindaki tilemap dosyalari, ceviriler
// (data/lang/*.tsv). data/ altinda kalan her dosya ve .editor/ klasoru disarida kalir. Rapor (<cikti>_rapor.txt) her dosyanin
// neden pakette oldugunu ya da neden disarida kaldigini ve boyunu yazar. Once denetim: kaydedilmemis oda ve Sorunlar
// panelindeki hata paketlemeyi durdurur. Yalniz oyun diliyle (.magc, script.main) yazilan projeler: C girisi build.bat ile.
typedef struct {
    char file[260], reason[96];
    long long bytes;
    bool copied;
} EdPackRow;
static EdPackRow ed_pack_rows[4096];
static int ed_pack_count;
static void EdPackNorm(const char* in, char* out, size_t cap) {
    size_t n = 0;
    for (; in[n] && n + 1 < cap; ++n) out[n] = in[n] == '\\' ? '/' : in[n];
    out[n] = 0;
}
static int EdPackFind(const char* rel) {
    for (int i = 0; i < ed_pack_count; ++i)
        if (!_stricmp(ed_pack_rows[i].file, rel)) return i;
    return -1;
}
static long long EdPackSize(const char* rel) {
    wchar_t path[1024];
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!MagEditorAssetPath(rel, path, 1024) || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) return -1;
    return ((long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
}
static bool EdPackAdd(const char* file, const char* reason, bool copied) {
    char rel[260];
    EdPackNorm(file, rel, sizeof(rel));
    if (!rel[0] || EdPackFind(rel) >= 0) return true;
    if (ed_pack_count == (int)(sizeof(ed_pack_rows) / sizeof(ed_pack_rows[0]))) return EdFail("Paket: en çok 4096 dosya.");
    long long bytes = EdPackSize(rel);
    if (copied && bytes < 0) {
        char msg[320];
        snprintf(msg, sizeof(msg), "Paket: dosya yok: data/%s (%s)", rel, reason);
        return EdFail(msg);
    }
    EdPackRow* r = &ed_pack_rows[ed_pack_count++];
    strcpy_s(r->file, sizeof(r->file), rel);
    strncpy_s(r->reason, sizeof(r->reason), reason, _TRUNCATE);
    r->bytes = bytes < 0 ? 0 : bytes;
    r->copied = copied;
    return true;
}
// Betigin include ettigi dosyalar (ic ice); yol data/ altina gore ya da @script.x.
static bool EdPackIncludes(const char* rel, int depth) {
    if (depth > 8) return true;
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES];
    if (!MagEditorAssetPath(rel, path, 1024) || !EdRead(path, text, sizeof(text))) return true;
    static char names[64][128];
    int n = 0;
    for (const char* p = text; *p && n < 64;) {
        const char* e = strchr(p, '\n');
        const char* s = p;
        while (*s == ' ' || *s == '\t') ++s;
        if (!strncmp(s, "include", 7)) {
            const char* q = strchr(s, '"');
            const char* r = q ? strchr(q + 1, '"') : NULL;
            if (q && r && (!e || r < e) && r - q - 1 < 127) {
                snprintf(names[n], 128, "%.*s", (int)(r - q - 1), q + 1);
                ++n;
            }
        }
        p = e ? e + 1 : p + strlen(p);
    }
    for (int i = 0; i < n; ++i) {
        const char* file = names[i][0] == '@' ? MagContentPath(names[i], MAG_CONTENT_SCRIPT) : names[i];
        if (!file) continue;
        char reason[96];
        snprintf(reason, sizeof(reason), "betik include (%.60s)", rel);
        char norm[260];
        EdPackNorm(file, norm, sizeof(norm));
        bool known = EdPackFind(norm) >= 0;
        if (!EdPackAdd(file, reason, true)) return false;
        if (!known && !EdPackIncludes(norm, depth + 1)) return false;
    }
    return true;
}
// data/ altindaki butun dosyalar (listede olmayanlar disarida kalir).
static bool EdPackScan(const wchar_t* dir, const char* prefix, int depth) {
    if (depth > 8) return true;
    wchar_t search[1100];
    swprintf_s(search, 1100, L"%ls\\*", dir);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(search, &f);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue;
        char name[260], rel[300];
        if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof(name), NULL, NULL)) continue;
        snprintf(rel, sizeof(rel), "%s%s", prefix, name);
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!_stricmp(name, ".editor")) {
                ok = EdPackAdd(rel, "editör verisi (taslak, taban, not): pakete girmez", false);
                continue;
            }
            wchar_t sub[1100];
            char next[300];
            swprintf_s(sub, 1100, L"%ls\\%ls", dir, f.cFileName);
            snprintf(next, sizeof(next), "%s/", rel);
            ok = EdPackScan(sub, next, depth + 1);
        } else if (EdPackFind(rel) < 0)
            ok = EdPackAdd(rel, "projede kullanılmıyor: pakete girmez", false);
    } while (ok && FindNextFileW(h, &f));
    FindClose(h);
    return ok;
}
static bool EdPackDirs(const wchar_t* file) { // dosyanin klasorlerini kurar
    wchar_t dir[1100];
    wcscpy_s(dir, 1100, file);
    for (wchar_t* p = dir + 3; *p; ++p)
        if (*p == L'\\') {
            *p = 0;
            CreateDirectoryW(dir, NULL);
            *p = L'\\';
        }
    return true;
}
static const char* EdPackTypeName(MagContentType t) {
    static const char* names[MAG_CONTENT_TYPES] = {"oda",    "eşya",      "animasyon", "görsel",  "ayar",  "betik", "karakter",
                                                   "görev",  "diyalog",   "senaryo",   "ses",     "eylem", "şablon", "mini oyun",
                                                   "iskelet", "hareket",  "lore",      "yazı tipi", "ekran", "karo seti", "ara sahne"};
    return t >= 0 && t < MAG_CONTENT_TYPES ? names[t] : "içerik";
}
static bool EdPublish(const wchar_t* out_dir, const wchar_t* player_exe, char* report, size_t cap) {
    if (report && cap) report[0] = 0;
    if (ed.playing) return EdFail("Önce oynatmayı durdur.");
    if (EdDirty()) return EdFail("Kaydedilmemiş oda var: önce kaydet.");
    if (EdFindAsset("@script.main") < 0) return EdFail("Paket yalnız oyun diliyle (.magc) yazılan projeler için: script.main yok. C girişi build.bat ile derlenir.");
    if (GetFileAttributesW(player_exe) == INVALID_FILE_ATTRIBUTES) return EdFail("Oynatıcı daha hazır değil: editor.bat onu açılıştan sonra üretir. Yarım dakika sonra yeniden dene ya da tools\\player.bat çalıştır.");
    ed.links_stale = true;
    EdRefreshLinks();
    if (ed_problem_errors) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Projede %d hata var (Sorunlar paneli): paket üretilmedi.", ed_problem_errors);
        return EdFail(msg);
    }
    ed_pack_count = 0;
    if (!EdPackAdd("project.mag", "proje listesi", true)) return false;
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        char reason[96];
        if (e->type == MAG_CONTENT_LORE) {
            snprintf(reason, sizeof(reason), "lore %s: yazar notu, pakete girmez", e->id);
            if (!EdPackAdd(e->file, reason, false)) return false;
            continue;
        }
        snprintf(reason, sizeof(reason), "%s %s", EdPackTypeName(e->type), e->id);
        if (!EdPackAdd(e->file, reason, true)) return false;
    }
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        if (e->type == MAG_CONTENT_SCRIPT && !EdPackIncludes(e->file, 0)) return false;
        if (e->type == MAG_CONTENT_FONT) { // tanimin gosterdigi TTF/OTF ve lisansi: yoksa paketlenen oyun fontunu kaybeder
            char files[2][256], reason[96];
            const int n = EdFontFiles(i, files);
            snprintf(reason, sizeof(reason), "yazı tipi dosyası (%s)", e->id);
            for (int k = 0; k < n; ++k)
                if (!EdPackAdd(files[k], reason, true)) return false;
        }
        if (e->type != MAG_CONTENT_ROOM) continue;
        wchar_t path[1024];
        static char text[ED_MANIFEST_BYTES]; // oda 1 MiB'a kadar
        if (!MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (const char* p = text; *p;) {
            const char* end = strchr(p, '\n');
            char word[16] = "", file[256] = "";
            if (sscanf_s(p, "%15s %255s", word, (unsigned)sizeof(word), file, (unsigned)sizeof(file)) == 2 && !strcmp(word, "tiles")) {
                char reason[96];
                snprintf(reason, sizeof(reason), "tilemap (%s)", e->id);
                const char* ref = file[0] == '@' ? MagContentPath(file, MAG_CONTENT_TILESET) : file;
                if (ref && !EdPackAdd(ref, reason, true)) return false;
            }
            p = end ? end + 1 : p + strlen(p);
        }
    }
    {
        wchar_t lang[1100];
        if (MagEditorAssetPath("lang", lang, 1024)) {
            wchar_t search[1100];
            swprintf_s(search, 1100, L"%ls\\*.tsv", lang);
            WIN32_FIND_DATAW f;
            HANDLE h = FindFirstFileW(search, &f);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    char name[200], rel[260];
                    if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof(name), NULL, NULL)) continue;
                    snprintf(rel, sizeof(rel), "lang/%s", name);
                    if (strrchr(name, '.')) *strrchr(name, '.') = 0;
                    if (!MagLanguageCode(name)) continue; // cevirmen tablosu (tum_metinler.tsv) dil degildir
                    if (!EdPackAdd(rel, "çeviri", true)) {
                        FindClose(h);
                        return false;
                    }
                } while (FindNextFileW(h, &f));
                FindClose(h);
            }
        }
    }
    if (!EdPackScan(mag_editor_root, "", 0)) return false;
    // Kopyala.
    CreateDirectoryW(out_dir, NULL);
    wchar_t project_dir[1024], game_name[260] = L"oyun";
    wcscpy_s(project_dir, 1024, mag_editor_root);
    wchar_t* slash = wcsrchr(project_dir, L'\\');
    if (slash) {
        *slash = 0;
        const wchar_t* base = wcsrchr(project_dir, L'\\');
        wcscpy_s(game_name, 260, base ? base + 1 : project_dir);
    }
    wchar_t exe[1300];
    swprintf_s(exe, 1300, L"%ls\\%ls.exe", out_dir, game_name);
    EdPackDirs(exe); // dist\<oyun> klasorleri
    if (!CopyFileW(player_exe, exe, FALSE)) return EdFail("Oynatıcı kopyalanamadı.");
    long long total = 0;
    int copied = 0, left = 0;
    for (int i = 0; i < ed_pack_count; ++i) {
        const EdPackRow* r = &ed_pack_rows[i];
        if (!r->copied) {
            ++left;
            continue;
        }
        wchar_t from[1024], rel[300], to[1400];
        if (!MagEditorAssetPath(r->file, from, 1024) || !MultiByteToWideChar(CP_UTF8, 0, r->file, -1, rel, 300)) return EdFail("Paket: yol çevrilemedi.");
        for (wchar_t* p = rel; *p; ++p)
            if (*p == L'/') *p = L'\\';
        swprintf_s(to, 1400, L"%ls\\data\\%ls", out_dir, rel);
        EdPackDirs(to);
        if (!CopyFileW(from, to, FALSE)) {
            char msg[320];
            snprintf(msg, sizeof(msg), "Paket: kopyalanamadı: data/%s", r->file);
            return EdFail(msg);
        }
        total += r->bytes;
        ++copied;
    }
    // Paketteki proje listesinden lore satirlari cikar (dosyalari pakette yok; lore sabit uretmez, diger siralar degismez).
    {
        wchar_t packed[1400];
        static char src[256 * 1024], dst[256 * 1024];
        swprintf_s(packed, 1400, L"%ls\\data\\project.mag", out_dir);
        if (EdRead(packed, src, sizeof(src))) {
            size_t w = 0;
            for (const char* p = src; *p;) {
                const char* e = strchr(p, '\n');
                size_t len = e ? (size_t)(e - p) + 1 : strlen(p);
                if (strncmp(p, "lore ", 5) && w + len < sizeof(dst)) memcpy(dst + w, p, len), w += len;
                p += len;
            }
            FILE* pf = NULL;
            if (_wfopen_s(&pf, packed, L"wb") || !pf) return EdFail("Paket: proje listesi yazılamadı.");
            fwrite(dst, 1, w, pf);
            fclose(pf);
        }
    }
    // Rapor.
    static char text[256 * 1024];
    size_t at = 0;
    char name8[260] = "";
    WideCharToMultiByte(CP_UTF8, 0, game_name, -1, name8, sizeof(name8), NULL, NULL);
    at += (size_t)snprintf(text + at, sizeof(text) - at, "PAKET %s: %s.exe + %d dosya, %.1f KB; %d dosya dışarıda\n\n", name8, name8, copied,
                           (double)total / 1024.0, left);
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ed_pack_count && at + 400 < sizeof(text); ++i) {
            const EdPackRow* r = &ed_pack_rows[i];
            if (r->copied != (pass == 0)) continue;
            char size[32] = "";
            if (r->bytes >= 1024) snprintf(size, sizeof(size), "%.1f KB  ", (double)r->bytes / 1024.0);
            else if (r->bytes > 0) snprintf(size, sizeof(size), "%d bayt  ", (int)r->bytes);
            at += (size_t)snprintf(text + at, sizeof(text) - at, "%c data/%s  %s— %s\n", r->copied ? '+' : '-', r->file, size, r->reason);
        }
    wchar_t report_path[1300];
    swprintf_s(report_path, 1300, L"%ls_rapor.txt", out_dir);
    FILE* rf = NULL; // gunluge girmez (geri alinacak bir duzenleme degil)
    if (_wfopen_s(&rf, report_path, L"wb") || !rf) return EdFail("Paket raporu yazılamadı.");
    fwrite(text, 1, at, rf);
    fclose(rf);
    if (report && cap) snprintf(report, cap, "PAKET %s: %d dosya, %.1f KB; %d dosya dışarıda (rapor: %s_rapor.txt)", name8, copied, (double)total / 1024.0,
                                left, name8);
    return true;
}
