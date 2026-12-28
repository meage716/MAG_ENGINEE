#include <shellapi.h>
// Icerik yonetimi: dosya adini degistirme (kimlik sabit kalir), kullanim arama, denetimli silme ve gorseli yeniden
// iceri alma. project.mag satir duzeyinde degisir; yorumlar ve sira korunur.

// project.mag'de kimligin satirini line yapar (NULL: siler). Sonuc once bellekte dogrulanir.
static const char* EdFindToken(const char* text, const char* from, const char* token, bool path);
static bool EdManifestLine(const char* id, const char* line) {
    char* text = malloc(ED_MANIFEST_BYTES);
    char* next = malloc(ED_MANIFEST_BYTES);
    static MagProject check;
    static char copy[ED_MANIFEST_BYTES];
    bool ok = false, found = false;
    if (!text || !next)
        EdFail("Bellek yetmedi.");
    else if (!EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES))
        EdFail("project.mag okunamadı.");
    else {
        size_t at = 0;
        next[0] = 0;
        ok = true;
        char renamed[96] = "";
        if (!line || sscanf_s(line, "%*s %95s", renamed, (unsigned)sizeof(renamed)) != 1) strcpy_s(renamed, sizeof(renamed), id);
        for (const char* p = text; *p && ok;) {
            const char* end = strchr(p, '\n');
            const char* stop = end ? end : p + strlen(p);
            size_t len = (size_t)(stop - p);
            char row[512], words[512];
            if (len >= sizeof(row)) {
                ok = EdFail("project.mag satırı çok uzun.");
                break;
            }
            memcpy(row, p, len);
            row[len] = 0;
            strcpy_s(words, sizeof(words), row);
            char* hash = strchr(words, '#');
            if (hash) *hash = 0;
            char* w[4];
            int n = 0;
            char* context = NULL;
            for (char* t = strtok_s(words, " \t\r", &context); t && n < 4; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
            const char* put = row;
            char replaced[512];
            if (n == 3 && !strcmp(w[1], id) && !found) {
                found = true;
                if (line) {
                    bool cr = len && row[len - 1] == '\r';
                    sprintf_s(replaced, sizeof(replaced), "%s%s", line, cr ? "\r" : "");
                    put = replaced;
                } else
                    put = NULL;
            } else if (strcmp(renamed, id)) { // kimlik degisiyor: palette, alt, footstep ... satirlari da yeni adla
                strcpy_s(replaced, sizeof(replaced), row);
                char old_ref[100], new_ref[100];
                sprintf_s(old_ref, sizeof(old_ref), "@%.90s", id);
                sprintf_s(new_ref, sizeof(new_ref), "@%.90s", renamed);
                size_t n0 = strlen(old_ref), n1 = strlen(new_ref);
                for (char* hit = (char*)EdFindToken(replaced, replaced, old_ref, true); hit && strlen(replaced) + n1 < sizeof(replaced);
                     hit = (char*)EdFindToken(replaced, hit + n1, old_ref, true)) {
                    memmove(hit + n1, hit + n0, strlen(hit + n0) + 1);
                    memcpy(hit, new_ref, n1);
                }
                put = replaced;
            }
            if (put) {
                size_t l = strlen(put);
                if (at + l + 2 >= ED_MANIFEST_BYTES) {
                    ok = EdFail("project.mag çok büyük.");
                    break;
                }
                memcpy(next + at, put, l);
                at += l;
                if (end) next[at++] = '\n';
                next[at] = 0;
            }
            p = end ? end + 1 : stop;
        }
        if (ok && !found) ok = EdFail("Kimlik project.mag'de yok.");
        if (ok) {
            strcpy_s(copy, sizeof(copy), next);
            if (!MagParseProject(copy, &check)) ok = EdFail("project.mag geçersiz olurdu.");
        }
        if (ok && !EdWriteText(ed_manifest_path, next)) ok = EdFail("project.mag yazılamadı.");
    }
    free(text);
    free(next);
    return ok;
}
static bool EdTextContent(MagContentType type) {
    return type != MAG_CONTENT_IMAGE && type != MAG_CONTENT_SOUND;
}
// content.h'de sabiti olan turler (ayar, betik, karakter, gorev, diyalog ve senaryo @ad ile kullanilir).
static bool EdHasConstant(MagContentType type) {
    return type != MAG_CONTENT_SETTINGS && !(type >= MAG_CONTENT_SCRIPT && type <= MAG_CONTENT_SCENARIO);
}
static bool EdTokenChar(char c, bool path) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           (path && (c == '.' || c == '-' || c == '/' || c == '@'));
}
// Metindeki butun kelime eslesmeleri; path: kimlik/yol karakterleri (. - / @) de kelimenin parcasi sayilir.
static const char* EdFindToken(const char* text, const char* from, const char* token, bool path) {
    size_t n = strlen(token);
    for (const char* p = strstr(from, token); p; p = strstr(p + 1, token))
        if ((p == text || !EdTokenChar(p[-1], path)) && !EdTokenChar(p[n], path)) return p;
    return NULL;
}
// Eslesen satirlari "etiket:satir" olarak out'a ekler.
static int EdTokenLines(const char* text, const char* token, bool path, const char* label, char* out, size_t cap, size_t* at) {
    int count = 0, last = -1;
    for (const char* p = EdFindToken(text, text, token, path); p; p = EdFindToken(text, p + 1, token, path)) {
        int line = 1;
        for (const char* q = text; q < p; ++q) line += *q == '\n';
        if (line == last) continue;
        last = line;
        ++count;
        int m = snprintf(out + *at, cap - *at, "%s:%d\n", label, line);
        if (m > 0 && (size_t)m < cap - *at) *at += (size_t)m;
    }
    return count;
}
// Icerigin kullanildigi yerler: diger metin iceriklerinde @kimlik ve dosya yolu; betiklerde ve src/game C kodunda
// sabit adi (ROOM_OFFICE). Sonuc out'a "dosya:satir" satirlari olarak yazilir.
static int EdContentUses(int asset, char* out, size_t cap) {
    out[0] = 0;
    if (asset < 0 || asset >= ed.project.count) return 0;
    const MagContent* c = &ed.project.entries[asset];
    size_t at = 0;
    int count = 0;
    char ref[72], constant[72];
    sprintf_s(ref, sizeof(ref), "@%s", c->id);
    MagConstantName(c->id, constant, sizeof(constant));
    bool named = EdHasConstant(c->type);
    char* text = malloc(262144);
    if (!text) return 0;
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        wchar_t path[1024];
        if (i == asset || !EdTextContent(e->type) || !MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, 262144))
            continue;
        count +=
            EdTokenLines(text, ref, true, e->file, out, cap, &at) + EdTokenLines(text, c->file, true, e->file, out, cap, &at);
        if (named && e->type == MAG_CONTENT_SCRIPT) count += EdTokenLines(text, constant, false, e->file, out, cap, &at);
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
                if (EdRead(path, text, 262144)) count += EdTokenLines(text, constant, false, label, out, cap, &at);
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    free(text);
    return count;
}
// Metinde from yol/kimlik kelimesini to ile degistirir; degisen sayisi (tasma: -1).
static int EdReplaceToken(const char* text, const char* from, const char* to, char* out, size_t cap) {
    size_t at = 0, n = strlen(from), m = strlen(to);
    int count = 0;
    const char* p = text;
    for (const char* hit = EdFindToken(text, text, from, true); hit; hit = EdFindToken(text, hit + n, from, true)) {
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
// Dosya adini/yerini degistir: kimlik ayni kalir, yalniz project.mag'deki yol degisir. Yolla yapilan basvurular
// (ornegin "sprite masa sprites/desk.png") yeni yola tasinir. Hedef klasor yoksa olusturulur.
static bool EdRenameContentFile(int asset, const char* file) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    if (asset < 0 || asset >= ed.project.count) return EdFail("Bir içerik seç.");
    MagContent c = ed.project.entries[asset];
    if (!strcmp(c.file, file)) return true;
    if (!MagContentFile(file, c.type)) return EdFail("Dosya: data/ altında, aynı türde (.mag, .png ...) bir yol.");
    for (int i = 0; i < ed.project.count; ++i)
        if (i != asset && !_stricmp(ed.project.entries[i].file, file)) return EdFail("Bu dosya projede zaten kayıtlı.");
    wchar_t from[1024], to[1024];
    if (!MagEditorAssetPath(c.file, from, 1024) || !MagEditorAssetPath(file, to, 1024)) return EdFail("Geçersiz içerik yolu.");
    if (GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES) return EdFail("Hedef dosya zaten var.");
    EdMakeDirs(to);
    EdJournalTouch(from);
    EdJournalTouch(to);
    if (!MoveFileExW(from, to, MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH)) return EdFail("Dosya taşınamadı.");
    char line[400];
    sprintf_s(line, sizeof(line), "%s %s %s", mag_content_types[c.type], c.id, file);
    if (!EdManifestLine(c.id, line)) {
        MoveFileExW(to, from, MOVEFILE_COPY_ALLOWED);
        return false;
    }
    char* text = malloc(262144);
    char* next = malloc(262144);
    if (text && next)
        for (int i = 0; i < ed.project.count; ++i) {
            const MagContent* e = &ed.project.entries[i];
            wchar_t path[1024];
            if (i == asset || !EdTextContent(e->type) || !MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, 262144))
                continue;
            if (EdReplaceToken(text, c.file, file, next, 262144) > 0 && !EdWriteText(path, next))
                EdFail("Bir dosya yolu güncellenemedi.");
        }
    free(text);
    free(next);
    char keep[256];
    strcpy_s(keep, sizeof(keep), ed.loaded && !strcmp(ed.file, c.file) ? file : ed.loaded ? ed.file : "");
    MagDataSession(false);
    return EdReopenProject(keep[0] ? keep : NULL);
}
// Ayni turde sonraki kayit sayisi: silinince onlarin sabiti (ROOM_*, ITEM_* ...) bir azalir.
static int EdLaterOfType(int asset) {
    int n = 0;
    for (int i = asset + 1; i < ed.project.count; ++i) n += ed.project.entries[i].type == ed.project.entries[asset].type;
    return n;
}
// Denetimli silme: kullaniliyorsa reddedilir. Sonrakilerin sabiti kayacaksa allow_shift olmadan reddedilir (eski
// kayit dosyalari kayan icerigi yanlis okuyabilir). recycle: dosya Geri Donusum Kutusu'na gider (geri alinabilir).
static bool EdDeleteContent(int asset, bool allow_shift, bool recycle) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    if (asset < 0 || asset >= ed.project.count) return EdFail("Bir içerik seç.");
    MagContent c = ed.project.entries[asset];
    if (ed.loaded && !strcmp(ed.file, c.file)) return EdFail("Bu oda açık: silmeden önce başka bir oda aç.");
    char uses[2048];
    int n = EdContentUses(asset, uses, sizeof(uses));
    if (n) {
        char text[200];
        char* nl = strchr(uses, '\n');
        if (nl) *nl = 0;
        sprintf_s(text, sizeof(text), "%d yerde kullanılıyor (örnek: %.120s). Önce oralardan kaldır.", n, uses);
        return EdFail(text);
    }
    if (EdLaterOfType(asset) && !allow_shift) return EdFail("Bu türden sonraki sabitlerin numarası bir kayar; silmek için onayla.");
    wchar_t path[1024];
    if (!MagEditorAssetPath(c.file, path, 1024)) return EdFail("Geçersiz içerik yolu.");
    if (!EdManifestLine(c.id, NULL)) return false;
    bool removed;
    EdJournalTouch(path);
    if (recycle) {
        wchar_t from[1026] = {0};
        wcscpy_s(from, 1024, path);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        removed = !SHFileOperationW(&op) && !op.fAnyOperationsAborted;
    } else
        removed = DeleteFileW(path) != 0;
    MagDataSession(false);
    if (!EdReopenProject(ed.loaded ? ed.file : NULL)) return false;
    return removed || EdFail("project.mag'den çıkarıldı ama dosyası silinemedi.");
}
static bool EdReliefFollow(int asset); // editor_relief.c
// Gorseli yeniden iceri al: ayni dosyanin uzerine yazilir, kimlik ve kullanimlar degismez.
static bool EdReimportImage(int asset, const wchar_t* source) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_IMAGE)
        return EdFail("Bir görsel seç.");
    if (!EdPngFile(source)) return EdFail("Yalnız PNG görseller (en fazla 16 MiB).");
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024)) return EdFail("Geçersiz içerik yolu.");
    EdJournalTouch(path);
    if (!CopyFileW(source, path, FALSE)) return EdFail("Görsel dosyasının üstüne yazılamadı.");
    MagFreeImages();
    MagDataSession(false);
    (void)EdReliefFollow(asset); // uretilmis kabarti yeni cizimden (Eksikler 19)
    return true;
}
