// Otomatik yedekler (Eksikler 3): projenin dosyalari kullanicinin bilgisayarinda gecmis halleriyle saklanir.
//   %LOCALAPPDATA%\MagEngine\yedek\<proje>-<8 hane>\ YYYYMMDD-HHMMSS.yedek   liste: her satir bir dosya ve icerik ozeti
//                                                    dosyalar\ab\<sha256>     icerik; ayni icerik bir kez saklanir
// Proje acilinca ve calisirken araliklarla arka planda alinir; hicbir sey degismediyse yeni yedek yazilmaz. Eskiler seyrelir:
// son 24 saat hepsi, 30 gun gunde bir, 26 hafta haftada bir, sonrasi ayda bir; elle alinan silinmez. Geri getirme once
// simdiki hali yedekler, yalniz farkli dosyalari yazar ve yedekte olmayan dosyayi silmez. Kok yoluyla calisir: project.mag
// bozuk oldugu icin acilmayan proje de geri getirilebilir. build/, dist/, .git/, .vs/ ve gecici dosyalar alinmaz.
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#define ED_BACKUP_FILES 65536
#define ED_BACKUP_LIST 512
#define ED_BACKUP_FILE_MAX (512ll << 20) // daha buyuk dosya alinmaz (rapor sayar)
#define ED_BACKUP_MINUTES 20
enum { ED_BACKUP_AUTO, ED_BACKUP_MANUAL, ED_BACKUP_BEFORE };
enum { ED_BACKUP_CHANGED, ED_BACKUP_GONE, ED_BACKUP_NEW }; // yedege gore simdiki hal: degismis, silinmis, sonradan eklenmis
typedef struct {
    char hash[65];
    long long size, time;
    char* path; // proje kokune gore, '/' ile, UTF-8
} EdBackupFile;
typedef struct {
    EdBackupFile* files;
    int count, capacity, skipped;
    int reason;
} EdBackupSet;
typedef struct {
    char stamp[16]; // YYYYMMDD-HHMMSS
    int reason;
} EdBackupEntry;
typedef struct {
    int kind;
    char path[300];
} EdBackupDiffRow;
static const char* const ed_backup_reasons[] = {"otomatik", "elle", "once"};

static void EdBackupFree(EdBackupSet* s) {
    for (int i = 0; i < s->count; ++i) free(s->files[i].path);
    free(s->files);
    memset(s, 0, sizeof(*s));
}
static bool EdBackupAdd(EdBackupSet* s, const char* path, const char* hash, long long size, long long time) {
    if (s->count >= ED_BACKUP_FILES) return false;
    if (s->count == s->capacity) {
        int next = s->capacity ? s->capacity * 2 : 256;
        EdBackupFile* grown = realloc(s->files, (size_t)next * sizeof(*grown));
        if (!grown) return false;
        s->files = grown;
        s->capacity = next;
    }
    EdBackupFile* f = &s->files[s->count];
    memset(f, 0, sizeof(*f));
    f->path = _strdup(path);
    if (!f->path) return false;
    strcpy_s(f->hash, sizeof(f->hash), hash);
    f->size = size;
    f->time = time;
    ++s->count;
    return true;
}
static int EdBackupOrder(const void* a, const void* b) {
    return _stricmp(((const EdBackupFile*)a)->path, ((const EdBackupFile*)b)->path);
}
static const EdBackupFile* EdBackupFind(const EdBackupSet* s, const char* path) { // liste siralidir
    EdBackupFile key = {0};
    key.path = (char*)path;
    return s->count ? bsearch(&key, s->files, (size_t)s->count, sizeof(*s->files), EdBackupOrder) : NULL;
}
static bool EdBackupSha(const void* bytes, size_t size, char out[65]) {
    unsigned char hash[32];
    if (size > ULONG_MAX || BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, (PUCHAR)bytes, (ULONG)size, hash, sizeof(hash)) < 0) return false;
    for (int i = 0; i < 32; ++i) sprintf_s(out + i * 2, 3, "%02x", hash[i]);
    return true;
}
static void* EdBackupRead(const wchar_t* path, size_t* size) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER n;
    char* bytes = NULL;
    if (GetFileSizeEx(h, &n) && n.QuadPart <= ED_BACKUP_FILE_MAX && (bytes = malloc((size_t)n.QuadPart + 1)) != NULL) {
        DWORD got = 0;
        if (!ReadFile(h, bytes, (DWORD)n.QuadPart, &got, NULL) || got != (DWORD)n.QuadPart) {
            free(bytes);
            bytes = NULL;
        } else {
            bytes[got] = 0;
            *size = got;
        }
    }
    CloseHandle(h);
    return bytes;
}
static void EdBackupDirs(const wchar_t* path) { // yolun klasorleri (EdMakeDirs proje kokunden baslar; burada kok baskadir)
    wchar_t dir[1400];
    wcscpy_s(dir, 1400, path);
    for (size_t i = 3; dir[i]; ++i)
        if (dir[i] == L'/' || dir[i] == L'\\') {
            wchar_t c = dir[i];
            dir[i] = 0;
            CreateDirectoryW(dir, NULL);
            dir[i] = c;
        }
}
static bool EdBackupWriteFile(const wchar_t* path, const void* bytes, size_t size) {
    wchar_t temp[1200];
    if (swprintf_s(temp, 1200, L"%ls.%lu.tmp", path, GetCurrentThreadId()) < 0) return false;
    HANDLE h = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = (!size || WriteFile(h, bytes, (DWORD)size, &wrote, NULL)) && wrote == (DWORD)size && FlushFileBuffers(h);
    CloseHandle(h);
    if (ok) ok = EdReplaceFile(temp, path);
    if (!ok) DeleteFileW(temp);
    return ok;
}

// --- Yerler ----------------------------------------------------------------------------------------------------------
// Manifestten proje koku: <kok>\data\project.mag -> <kok>.
static bool EdBackupRoot(const wchar_t* manifest, wchar_t* root, size_t cap) {
    if (!manifest[0] || !GetFullPathNameW(manifest, (DWORD)cap, root, NULL)) return false;
    for (int up = 0; up < 2; ++up) {
        wchar_t* slash = wcsrchr(root, L'\\');
        if (!slash || slash == root) return false;
        *slash = 0;
    }
    return wcslen(root) > 3; // surucu koku yedeklenmez
}
static bool EdBackupFolder(const wchar_t* root, wchar_t* out, size_t cap) {
    wchar_t base[600], lower[1100];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, 600);
    if (!n || n >= 600 || wcslen(root) >= 1000) return false;
    wcscpy_s(lower, 1100, root);
    _wcslwr_s(lower, 1100);
    char hash[65];
    if (!EdBackupSha(lower, wcslen(lower) * sizeof(wchar_t), hash)) return false;
    const wchar_t* name = wcsrchr(root, L'\\');
    name = name ? name + 1 : root;
    return _snwprintf_s(out, cap, _TRUNCATE, L"%ls\\MagEngine\\yedek\\%.60ls-%.8hs", base, name, hash) > 0;
}
static void EdBackupNow(char stamp[16]) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    sprintf_s(stamp, 16, "%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}
// Yerel saat damgasi -> gun numarasi ve saniye (seyreltme icin).
static bool EdBackupWhen(const char* stamp, long long* seconds) {
    SYSTEMTIME t = {0};
    int y, mo, d, h, mi, s;
    if (strlen(stamp) != 15 || sscanf_s(stamp, "%4d%2d%2d-%2d%2d%2d", &y, &mo, &d, &h, &mi, &s) != 6) return false;
    t.wYear = (WORD)y, t.wMonth = (WORD)mo, t.wDay = (WORD)d, t.wHour = (WORD)h, t.wMinute = (WORD)mi, t.wSecond = (WORD)s;
    FILETIME f;
    if (!SystemTimeToFileTime(&t, &f)) return false;
    *seconds = (long long)((((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ull);
    return true;
}
static void EdBackupObject(const wchar_t* folder, const char* hash, wchar_t* out, size_t cap) {
    swprintf_s(out, cap, L"%ls\\dosyalar\\%.2hs\\%hs", folder, hash, hash);
}

// --- Liste dosyasi ----------------------------------------------------------------------------------------------------
static bool EdBackupHash(const char* h) {
    for (int i = 0; i < 64; ++i)
        if (!((h[i] >= '0' && h[i] <= '9') || (h[i] >= 'a' && h[i] <= 'f'))) return false;
    return true;
}
static bool EdBackupPathOk(const char* p) { // yedek dosyasi disaridan gelebilir: proje klasorunun disina yazmaz
    if (!p[0] || p[0] == '/' || strchr(p, '\\') || strchr(p, ':')) return false;
    for (const char* s = p; s; s = strchr(s, '/') ? strchr(s, '/') + 1 : NULL)
        if (!strncmp(s, "..", 2) && (s[2] == '/' || !s[2])) return false;
    return true;
}
static bool EdBackupLoad(const wchar_t* folder, const char* stamp, EdBackupSet* set) {
    wchar_t path[1200];
    memset(set, 0, sizeof(*set));
    swprintf_s(path, 1200, L"%ls\\%hs.yedek", folder, stamp);
    size_t size = 0;
    char* text = EdBackupRead(path, &size);
    if (!text) return false;
    bool ok = !strncmp(text, "MAG_BACKUP 1\n", 13), ended = false;
    for (char* line = text; ok && line && *line;) {
        char* end = strchr(line, '\n');
        if (end) *end = 0;
        if (!strncmp(line, "neden ", 6)) {
            for (int i = 0; i < 3; ++i)
                if (!strcmp(line + 6, ed_backup_reasons[i])) set->reason = i;
        } else if (!strncmp(line, "f ", 2) && strlen(line) > 70) {
            char hash[65];
            memcpy(hash, line + 2, 64);
            hash[64] = 0;
            long long bytes = 0, time = 0;
            int used = 0;
            ok = EdBackupHash(hash) && sscanf_s(line + 66, " %lld %lld %n", &bytes, &time, &used) == 2 && used && EdBackupPathOk(line + 66 + used) &&
                 EdBackupAdd(set, line + 66 + used, hash, bytes, time);
        } else if (!strncmp(line, "end ", 4))
            ended = atoi(line + 4) == set->count;
        line = end ? end + 1 : NULL;
    }
    free(text);
    if (!ok || !ended) EdBackupFree(set); // yarim yazilmis liste yedek sayilmaz
    else qsort(set->files, (size_t)set->count, sizeof(*set->files), EdBackupOrder);
    return ok && ended;
}
static bool EdBackupSave(const wchar_t* folder, const char* stamp, const EdBackupSet* set) {
    size_t cap = 256;
    for (int i = 0; i < set->count; ++i) cap += strlen(set->files[i].path) + 120;
    char* text = malloc(cap);
    if (!text) return false;
    int n = sprintf_s(text, cap, "MAG_BACKUP 1\nneden %s\n", ed_backup_reasons[set->reason]);
    for (int i = 0; i < set->count; ++i)
        n += sprintf_s(text + n, cap - (size_t)n, "f %s %lld %lld %s\n", set->files[i].hash, set->files[i].size, set->files[i].time, set->files[i].path);
    n += sprintf_s(text + n, cap - (size_t)n, "end %d\n", set->count);
    wchar_t path[1200];
    swprintf_s(path, 1200, L"%ls\\%hs.yedek", folder, stamp);
    bool ok = EdBackupWriteFile(path, text, (size_t)n);
    free(text);
    return ok;
}
// Yedekler, en yenisi ilk sirada.
static int EdBackupList(const wchar_t* root, EdBackupEntry* out, int cap) {
    wchar_t folder[900], mask[1000];
    if (!EdBackupFolder(root, folder, 900)) return 0;
    swprintf_s(mask, 1000, L"%ls\\*.yedek", folder);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(mask, &f);
    int n = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        char stamp[32];
        long long when;
        if (wcslen(f.cFileName) != 21) continue;
        sprintf_s(stamp, sizeof(stamp), "%.15ls", f.cFileName);
        if (!EdBackupWhen(stamp, &when)) continue;
        int at = n; // yeniden eskiye sirali ekleme; sinir dolunca en eskisi duser
        while (at > 0 && strcmp(out[at - 1].stamp, stamp) < 0) --at;
        if (at >= cap) continue;
        if (n < cap) ++n;
        memmove(out + at + 1, out + at, (size_t)(n - 1 - at) * sizeof(*out));
        strcpy_s(out[at].stamp, sizeof(out[at].stamp), stamp);
        out[at].reason = ED_BACKUP_AUTO;
        wchar_t path[1200];
        FILE* m = NULL;
        swprintf_s(path, 1200, L"%ls\\%ls", folder, f.cFileName);
        if (!_wfopen_s(&m, path, L"rb") && m) { // neden: ikinci satir
            char line[64];
            if (fgets(line, sizeof(line), m) && fgets(line, sizeof(line), m))
                for (int i = 0; i < 3; ++i)
                    if (!strncmp(line, "neden ", 6) && !strncmp(line + 6, ed_backup_reasons[i], strlen(ed_backup_reasons[i]))) out[at].reason = i;
            fclose(m);
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return n;
}

// --- Tarama -----------------------------------------------------------------------------------------------------------
static bool EdBackupSkipDir(const wchar_t* relative, const wchar_t* name, bool engine) {
    static const wchar_t* const skip[] = {L"build", L"build_output", L"dist", L".git", L".vs", L".claude", L"node_modules", L"__pycache__"};
    for (int i = 0; i < (int)(sizeof(skip) / sizeof(skip[0])); ++i)
        if (!_wcsicmp(name, skip[i])) return true;
    // Motor deposunun kendisi (editor denetimleri): yalniz data ve src\game; depo zaten git'tedir.
    if (engine && !relative[0]) return _wcsicmp(name, L"data") && _wcsicmp(name, L"src");
    if (engine && !_wcsicmp(relative, L"src")) return _wcsicmp(name, L"game") != 0;
    return false;
}
static bool EdBackupSkipFile(const wchar_t* name) {
    size_t n = wcslen(name);
    return name[0] == L'~' || (n > 4 && (!_wcsicmp(name + n - 4, L".tmp") || !_wcsicmp(name + n - 4, L".pdb") || !_wcsicmp(name + n - 4, L".obj") ||
                                         !_wcsicmp(name + n - 4, L".ilk"))) ||
           !_wcsicmp(name, L"Thumbs.db") || !_wcsicmp(name, L"desktop.ini");
}
// Klasoru gezer; eski listede boyu ve zamani ayni olan dosyanin ozeti yeniden hesaplanmaz. store verilirse icerik saklanir.
static bool EdBackupWalk(const wchar_t* root, const wchar_t* relative, const EdBackupSet* old, const wchar_t* store, EdBackupSet* out, bool engine, int depth) {
    wchar_t mask[1200];
    if (depth > 16 || _snwprintf_s(mask, 1200, _TRUNCATE, L"%ls\\%ls%ls*", root, relative, relative[0] ? L"\\" : L"") < 0) return true;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(mask, &f);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        wchar_t next[700], full[1200];
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..") || (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (_snwprintf_s(next, 700, _TRUNCATE, L"%ls%ls%ls", relative, relative[0] ? L"\\" : L"", f.cFileName) < 0) {
            ++out->skipped;
            continue;
        }
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!EdBackupSkipDir(relative, f.cFileName, engine)) ok = EdBackupWalk(root, next, old, store, out, engine, depth + 1);
            continue;
        }
        if (EdBackupSkipFile(f.cFileName) || (engine && !relative[0])) continue;
        long long size = ((long long)f.nFileSizeHigh << 32) | f.nFileSizeLow;
        long long time = (long long)(((ULONGLONG)f.ftLastWriteTime.dwHighDateTime << 32) | f.ftLastWriteTime.dwLowDateTime);
        char path[1400], hash[65] = "";
        if (size > ED_BACKUP_FILE_MAX || !WideCharToMultiByte(CP_UTF8, 0, next, -1, path, sizeof(path), NULL, NULL)) {
            ++out->skipped;
            continue;
        }
        for (char* c = path; *c; ++c)
            if (*c == '\\') *c = '/';
        const EdBackupFile* known = old ? EdBackupFind(old, path) : NULL;
        wchar_t object[1200];
        if (known && known->size == size && known->time == time) {
            strcpy_s(hash, sizeof(hash), known->hash);
            if (store) {
                EdBackupObject(store, hash, object, 1200);
                if (GetFileAttributesW(object) == INVALID_FILE_ATTRIBUTES) hash[0] = 0; // icerik kaybolmus: yeniden sakla
            }
        }
        if (!hash[0]) {
            size_t bytes = 0;
            swprintf_s(full, 1200, L"%ls\\%ls", root, next);
            void* data = EdBackupRead(full, &bytes);
            if (!data) { // baska program tutuyor: eski hali varsa o kalir
                ++out->skipped;
                if (known) ok = EdBackupAdd(out, path, known->hash, known->size, known->time);
                continue;
            }
            ok = EdBackupSha(data, bytes, hash);
            if (ok && store) {
                EdBackupObject(store, hash, object, 1200);
                if (GetFileAttributesW(object) == INVALID_FILE_ATTRIBUTES) {
                    EdBackupDirs(object);
                    ok = EdBackupWriteFile(object, data, bytes);
                }
            }
            size = (long long)bytes;
            free(data);
        }
        ok = ok && EdBackupAdd(out, path, hash, size, time);
    } while (ok && FindNextFileW(h, &f));
    FindClose(h);
    return ok;
}
static bool EdBackupIsEngine(const wchar_t* root) {
    wchar_t probe[1200];
    swprintf_s(probe, 1200, L"%ls\\src\\engine\\mag_engine.h", root);
    return GetFileAttributesW(probe) != INVALID_FILE_ATTRIBUTES;
}

// --- Seyreltme --------------------------------------------------------------------------------------------------------
static bool EdBackupKeep(long long now, long long when, int reason, long long* day, long long* week, long long* month) {
    long long age = now - when;
    if (reason == ED_BACKUP_MANUAL || age < 24 * 3600) return true;
    // Liste yeniden eskiye gezilir: her gunun, haftanin ve ayin en yenisi kalir.
    long long d = when / 86400, w = d / 7, m = d / 30;
    if (age < 30ll * 86400) {
        if (*day == d) return false;
        *day = d;
    } else if (age < 26ll * 7 * 86400) {
        if (*week == w) return false;
        *week = w;
    } else {
        if (*month == m) return false;
        *month = m;
    }
    return true;
}
static int EdBackupHashOrder(const void* a, const void* b) { return memcmp(a, b, 64); }
static int EdBackupPrune(const wchar_t* root) {
    EdBackupEntry list[ED_BACKUP_LIST];
    wchar_t folder[900], path[1200];
    char stamp[16];
    long long now = 0, day = -1, week = -1, month = -1;
    int count = EdBackupList(root, list, ED_BACKUP_LIST), dropped = 0;
    EdBackupNow(stamp);
    if (!EdBackupFolder(root, folder, 900) || !EdBackupWhen(stamp, &now)) return 0;
    for (int i = 1; i < count; ++i) { // en yenisi her zaman kalir
        long long when = 0;
        if (!EdBackupWhen(list[i].stamp, &when) || EdBackupKeep(now, when, list[i].reason, &day, &week, &month)) continue;
        swprintf_s(path, 1200, L"%ls\\%hs.yedek", folder, list[i].stamp);
        if (DeleteFileW(path)) list[i].stamp[0] = 0, ++dropped;
    }
    if (!dropped) return 0;
    // Hicbir listenin gostermedigi icerikler silinir. Bir liste okunamazsa hicbir icerik silinmez.
    char* used = NULL;
    size_t used_count = 0, used_cap = 0;
    bool ok = true;
    for (int i = 0; ok && i < count; ++i) {
        EdBackupSet set;
        if (!list[i].stamp[0]) continue;
        if (!EdBackupLoad(folder, list[i].stamp, &set)) {
            ok = false;
            break;
        }
        if (used_count + (size_t)set.count > used_cap) {
            used_cap = (used_count + (size_t)set.count) * 2;
            char* grown = realloc(used, used_cap * 64);
            if (!grown) ok = false;
            else used = grown;
        }
        for (int k = 0; ok && k < set.count; ++k) memcpy(used + 64 * used_count++, set.files[k].hash, 64);
        EdBackupFree(&set);
    }
    if (ok && used) {
        qsort(used, used_count, 64, EdBackupHashOrder);
        for (int b = 0; b < 256; ++b) {
            WIN32_FIND_DATAW f;
            swprintf_s(path, 1200, L"%ls\\dosyalar\\%02x\\*", folder, b);
            HANDLE h = FindFirstFileW(path, &f);
            if (h == INVALID_HANDLE_VALUE) continue;
            do {
                char name[80];
                if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || wcslen(f.cFileName) != 64) continue;
                sprintf_s(name, sizeof(name), "%ls", f.cFileName);
                if (bsearch(name, used, used_count, 64, EdBackupHashOrder)) continue;
                swprintf_s(path, 1200, L"%ls\\dosyalar\\%02x\\%ls", folder, b, f.cFileName);
                DeleteFileW(path);
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    free(used);
    return dropped;
}

// --- Yedek al ----------------------------------------------------------------------------------------------------------
// Donus: 1 alindi, 0 degisiklik yok, -1 olmadi. stamp: alinan (ya da ayni icerikli son) yedek. Is parcaciginda da calisir:
// editor durumuna dokunmaz.
static int EdBackupTake(const wchar_t* root, int reason, char stamp[16]) {
    wchar_t folder[900], lock_name[128], probe[1200];
    stamp[0] = 0;
    if (!EdBackupFolder(root, folder, 900)) return -1;
    const wchar_t* tail = wcsrchr(folder, L'-');
    swprintf_s(lock_name, 128, L"Local\\MagYedek%ls", tail ? tail : L"");
    HANDLE lock = CreateMutexW(NULL, FALSE, lock_name); // iki editor ayni projede: sirayla
    if (!lock) return -1;
    DWORD got = WaitForSingleObject(lock, 60000);
    if (got != WAIT_OBJECT_0 && got != WAIT_ABANDONED) {
        CloseHandle(lock);
        return -1;
    }
    swprintf_s(probe, 1200, L"%ls\\dosyalar\\x", folder);
    EdBackupDirs(probe);
    EdBackupEntry list[ED_BACKUP_LIST];
    EdBackupSet old = {0}, now = {0};
    int count = EdBackupList(root, list, ED_BACKUP_LIST), result = -1;
    if (count) (void)EdBackupLoad(folder, list[0].stamp, &old);
    now.reason = reason;
    if (EdBackupWalk(root, L"", &old, folder, &now, EdBackupIsEngine(root), 0)) {
        qsort(now.files, (size_t)now.count, sizeof(*now.files), EdBackupOrder);
        bool same = old.count && old.count == now.count;
        for (int i = 0; same && i < now.count; ++i) same = !strcmp(now.files[i].hash, old.files[i].hash) && !_stricmp(now.files[i].path, old.files[i].path);
        if (same && !(reason == ED_BACKUP_MANUAL && old.reason != ED_BACKUP_MANUAL)) {
            strcpy_s(stamp, 16, list[0].stamp);
            result = 0;
        } else if (now.count) {
            EdBackupNow(stamp);
            while (count && strcmp(stamp, list[0].stamp) <= 0) { // ayni saniye: sonraki saniyeyi bekle
                Sleep(100);
                EdBackupNow(stamp);
                if (strncmp(stamp, list[0].stamp, 8) < 0) break; // saat geri alinmis
            }
            result = EdBackupSave(folder, stamp, &now) ? 1 : -1;
            if (result == 1) (void)EdBackupPrune(root);
        }
    }
    EdBackupFree(&old);
    EdBackupFree(&now);
    ReleaseMutex(lock);
    CloseHandle(lock);
    return result;
}

// --- Fark ve geri getirme ----------------------------------------------------------------------------------------------
// Yedekle simdiki dosyalarin farki. Donus: farkli dosya sayisi (rows en cok cap satir), -1 yedek okunamadi.
static int EdBackupDiff(const wchar_t* root, const char* stamp, EdBackupDiffRow* rows, int cap) {
    wchar_t folder[900];
    EdBackupSet then, now = {0};
    if (!EdBackupFolder(root, folder, 900) || !EdBackupLoad(folder, stamp, &then)) return -1;
    int n = -1;
    if (EdBackupWalk(root, L"", &then, NULL, &now, EdBackupIsEngine(root), 0)) {
        qsort(now.files, (size_t)now.count, sizeof(*now.files), EdBackupOrder);
        n = 0;
        for (int pass = 0; pass < 2; ++pass) {
            const EdBackupSet* a = pass ? &now : &then;
            const EdBackupSet* b = pass ? &then : &now;
            for (int i = 0; i < a->count; ++i) {
                const EdBackupFile* other = EdBackupFind(b, a->files[i].path);
                if (other && (pass || !strcmp(other->hash, a->files[i].hash))) continue;
                if (n < cap) {
                    rows[n].kind = pass ? ED_BACKUP_NEW : other ? ED_BACKUP_CHANGED : ED_BACKUP_GONE;
                    strncpy_s(rows[n].path, sizeof(rows[n].path), a->files[i].path, _TRUNCATE);
                }
                ++n;
            }
        }
    }
    EdBackupFree(&then);
    EdBackupFree(&now);
    return n;
}
// Yedekteki dosyalari yazar: only NULL ise farkli olanlarin hepsi, degilse yalniz o yol. Once simdiki hal yedeklenir.
// Acik projedeyse geri al gunlugune girer (Ctrl+Z). Donus: yazilan dosya sayisi, -1 olmadi (ed.error).
static int EdBackupRestore(const wchar_t* root, const char* stamp, const char* only) {
    wchar_t folder[900], path[1400], object[1200];
    char before[16];
    EdBackupSet then, now = {0};
    if (!EdBackupFolder(root, folder, 900) || !EdBackupLoad(folder, stamp, &then)) return EdFail("Yedek okunamadı") ? 0 : -1;
    // Yazmadan once hepsi okunabiliyor ve saglam mi: yarim geri getirme olmasin.
    int wrote = -1;
    bool ok = true;
    for (int i = 0; ok && i < then.count; ++i) {
        if (only && _stricmp(only, then.files[i].path)) continue;
        EdBackupObject(folder, then.files[i].hash, object, 1200);
        ok = GetFileAttributesW(object) != INVALID_FILE_ATTRIBUTES;
    }
    if (!ok) (void)EdFail("Yedeğin dosyaları eksik: geri getirilmedi");
    else if (EdBackupTake(root, ED_BACKUP_BEFORE, before) < 0) (void)EdFail("Şimdiki hâlin yedeği alınamadı: geri getirilmedi");
    else if (EdBackupWalk(root, L"", &then, NULL, &now, EdBackupIsEngine(root), 0)) {
        qsort(now.files, (size_t)now.count, sizeof(*now.files), EdBackupOrder);
        wrote = 0;
        for (int i = 0; ok && i < then.count; ++i) {
            const EdBackupFile* f = &then.files[i];
            const EdBackupFile* current = EdBackupFind(&now, f->path);
            wchar_t relative[700];
            char hash[65];
            size_t size = 0;
            if ((only && _stricmp(only, f->path)) || (current && !strcmp(current->hash, f->hash))) continue;
            if (!MultiByteToWideChar(CP_UTF8, 0, f->path, -1, relative, 700)) continue;
            for (wchar_t* c = relative; *c; ++c)
                if (*c == L'/') *c = L'\\';
            swprintf_s(path, 1400, L"%ls\\%ls", root, relative);
            EdBackupObject(folder, f->hash, object, 1200);
            void* data = EdBackupRead(object, &size);
            ok = data && EdBackupSha(data, size, hash) && !strcmp(hash, f->hash);
            if (ok) {
                (void)EdJournalTouch(path);
                EdBackupDirs(path);
                ok = EdBackupWriteFile(path, data, size);
            }
            free(data);
            if (ok) ++wrote;
            else {
                char why[400];
                snprintf(why, sizeof(why), "%.200s geri getirilemedi (%d dosya yazıldı; öncesi yedekte)", f->path, wrote);
                (void)EdFail(why);
                wrote = -1;
            }
        }
    }
    EdBackupFree(&then);
    EdBackupFree(&now);
    return wrote;
}
// Acik projeyi geri getirir: kaydedilmemis degisiklik varken yapmaz; sonra proje dosyalardan yeniden okunur.
static int EdBackupRestoreOpen(const char* stamp, const char* only) {
    wchar_t root[1100];
    if (ed.playing) return EdFail("Önce Oynat'ı durdur") ? 0 : -1;
    if ((ed.loaded && EdDirty()) || (ex.active && ExDirty())) return EdFail("Kaydedilmemiş değişiklik var: önce kaydet (Ctrl+S), sonra geri getir") ? 0 : -1;
    if (!EdBackupRoot(ed_manifest_path, root, 1100)) return EdFail("Proje açık değil") ? 0 : -1;
    char keep[256], content[256];
    strcpy_s(keep, sizeof(keep), ed.loaded ? ed.file : "");
    strcpy_s(content, sizeof(content), ex.active ? ed.project.entries[ex.asset].file : "");
    EdJournalBreak();
    int n = EdBackupRestore(root, stamp, only);
    EdJournalBreak();
    if (n > 0) {
        ex.active = false; // icerik belgesi dosyadan yeniden okunur
        ++ed_revision;
        if (!EdReopenProject(keep)) return -1;
        int a = content[0] ? EdFindAsset(content) : -1;
        if (a >= 0) ExOpen(a);
    }
    return n;
}

// --- Arka plan ---------------------------------------------------------------------------------------------------------
static struct {
    HANDLE thread;
    wchar_t root[1100];
    int reason, result; // is parcacigi yazar, bitince okunur
    char stamp[16];
    ULONGLONG next; // sonraki otomatik yedek
    wchar_t last_root[1100];
    int taken, finished; // bu oturumda alinan, biten is sayisi
} ed_backup;
static DWORD WINAPI EdBackupThread(void* unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN); // disk ve islemci: editor once
    ed_backup.result = EdBackupTake(ed_backup.root, ed_backup.reason, ed_backup.stamp);
    return 0;
}
static bool EdBackupBusy(void) { return ed_backup.thread != NULL; }
static bool EdBackupStart(int reason) {
    wchar_t root[1100];
    if (ed_backup.thread || !EdBackupRoot(ed_manifest_path, root, 1100)) return false;
    wcscpy_s(ed_backup.root, 1100, root);
    ed_backup.reason = reason;
    ed_backup.result = -1;
    ed_backup.thread = CreateThread(NULL, 0, EdBackupThread, NULL, 0, NULL);
    return ed_backup.thread != NULL;
}
// Zamanlayicidan: proje acilinca birkac saniye sonra, sonra araliklarla. Donus: biten isin sonucu (1/0/-1), yoksa -2.
static int EdBackupTick(void) {
    ULONGLONG now = GetTickCount64();
    if (ed_backup.thread) {
        if (WaitForSingleObject(ed_backup.thread, 0) != WAIT_OBJECT_0) return -2;
        CloseHandle(ed_backup.thread);
        ed_backup.thread = NULL;
        ed_backup.next = now + ED_BACKUP_MINUTES * 60000ull;
        if (ed_backup.result == 1) ++ed_backup.taken;
        ++ed_backup.finished;
        return ed_backup.result;
    }
    if (!ed_manifest_path[0]) return -2;
    if (_wcsicmp(ed_backup.last_root, ed_manifest_path)) { // yeni proje
        wcsncpy_s(ed_backup.last_root, 1100, ed_manifest_path, _TRUNCATE);
        ed_backup.next = now + 4000;
    }
    if (now >= ed_backup.next) {
        ed_backup.next = now + ED_BACKUP_MINUTES * 60000ull;
        (void)EdBackupStart(ED_BACKUP_AUTO);
    }
    return -2;
}
