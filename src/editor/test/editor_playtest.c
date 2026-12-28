// Oyuncu test kayitlari editorde (23.3b): <proje>\playtest\*.magtest (oyun 'playtest true' ile yazar, test edenler gonderir;
// editore birakilan dosya buraya kopyalanir). Kayitlar oda oda sayilir (olum, takilma, birakma, konum ornegi); Test ekrani
// ozeti ve oda listesini, seviye tuvali (Isi acikken) isaretleri gosterir. Klasor saniyede bir taranir (dosya sayisi, boyu,
// zamani degisirse yeniden okunur).
enum { ED_PT_POS, ED_PT_DEATH, ED_PT_STUCK, ED_PT_QUIT, ED_PT_CRASH, ED_PT_KINDS }; // crash: cokme raporundaki .magtest
typedef struct {
    short room; // oda icerigi (sira), -1 bilinmiyor
    char kind;
    int x, y;
    float t;
    short session;
} EdPlayPoint;
static EdPlayPoint* ed_pt;
static int ed_pt_count, ed_pt_cap, ed_pt_sessions;
static uint64_t ed_pt_sig;
static ULONGLONG ed_pt_checked;
static void EdPlaytestDir(wchar_t* out, size_t cap) {
    swprintf_s(out, cap, L"%ls\\..\\playtest", mag_editor_root);
}
static void EdPlaytestAdd(int room, int kind, int x, int y, float t) {
    if (ed_pt_count == ed_pt_cap) {
        int cap = ed_pt_cap ? ed_pt_cap * 2 : 4096;
        if (cap > 1 << 20) return;
        EdPlayPoint* grown = realloc(ed_pt, (size_t)cap * sizeof(EdPlayPoint));
        if (!grown) return;
        ed_pt = grown, ed_pt_cap = cap;
    }
    ed_pt[ed_pt_count++] = (EdPlayPoint){(short)room, (char)kind, x, y, t, (short)ed_pt_sessions};
}
static void EdPlaytestParse(const char* text) {
    if (strncmp(text, "MAG_PLAYTEST 1", 14)) return;
    ++ed_pt_sessions;
    static const char* kinds[ED_PT_KINDS] = {"pos", "death", "stuck", "quit", "crash"};
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        char word[16], room[96];
        int x, y;
        float t;
        if (sscanf_s(p, "%15s %95s %d %d %f", word, (unsigned)sizeof(word), room, (unsigned)sizeof(room), &x, &y, &t) == 5)
            for (int k = 0; k < ED_PT_KINDS; ++k)
                if (!strcmp(word, kinds[k])) {
                    char ref[100];
                    snprintf(ref, sizeof(ref), "@%s", room);
                    EdPlaytestAdd(EdFindAsset(ref), k, x, y, t);
                }
        if (!end) break;
        p = end + 1;
    }
}
// Klasoru okur (degismediyse dokunmaz). force: hemen tara. Donus: oturum sayisi.
static int EdPlaytestLoad(bool force) {
    if (!ed_manifest_path[0]) return 0;
    ULONGLONG now = GetTickCount64();
    if (!force && now - ed_pt_checked < 1000) return ed_pt_sessions;
    ed_pt_checked = now;
    wchar_t dir[1100], pattern[1200];
    EdPlaytestDir(dir, 1100);
    swprintf_s(pattern, 1200, L"%ls\\*.magtest", dir);
    uint64_t sig = 1469598103934665603ull;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            sig = (sig ^ f.nFileSizeLow ^ ((uint64_t)f.ftLastWriteTime.dwLowDateTime << 32)) * 1099511628211ull;
            for (const wchar_t* c = f.cFileName; *c; ++c) sig = (sig ^ *c) * 1099511628211ull;
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    sig ^= (uint64_t)ed.project.count; // proje degisince oda siralari
    if (sig == ed_pt_sig && !force) return ed_pt_sessions;
    ed_pt_sig = sig;
    ed_pt_count = ed_pt_sessions = 0;
    h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE) return 0;
    char* text = malloc(4 << 20);
    do {
        wchar_t path[1300];
        swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
        FILE* file = _wfsopen(path, L"rb", _SH_DENYNO); // oyun hala yaziyor olabilir
        if (!file || !text) {
            if (file) fclose(file);
            continue;
        }
        size_t got = fread(text, 1, (4 << 20) - 1, file);
        fclose(file);
        text[got] = 0;
        EdPlaytestParse(text);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    free(text);
    return ed_pt_sessions;
}
// Kayittaki cokmeler Hata Merkezi'ne girer; yeri yanindaki rapor.txt'in cagri yiginindaki ilk "Fonksiyon (dosya.c:satir)".
static void EdPlaytestIssues(const wchar_t* path) {
    static char text[256 * 1024];
    char where[160] = "";
    wchar_t report[1400];
    wcscpy_s(report, 1400, path);
    wchar_t* slash = wcsrchr(report, L'\\');
    if (slash && (size_t)(slash - report) < 1350) {
        wcscpy_s(slash + 1, 1400 - (size_t)(slash + 1 - report), L"rapor.txt");
        if (EdRead(report, text, sizeof(text))) {
            const char* at = strstr(text, "-- cagri yigini");
            while (at && (at = strchr(at, '\n')) != NULL) {
                ++at;
                const int n = (int)strcspn(at, "\r\n");
                char line[400];
                snprintf(line, sizeof(line), "%.*s", n, at);
                if (!strncmp(line, "--", 2)) break;
                const char* name = strstr(line, ".c:") && !strstr(line, "win32_crash.c") ? strrchr(line, '(') : NULL;
                if (!name) continue;
                while (name > line && strncmp(name - 2, "  ", 2)) --name;
                snprintf(where, sizeof(where), "%s", name);
                break;
            }
        }
    }
    if (!EdRead(path, text, sizeof(text))) return;
    bool any = false;
    for (const char* p = strstr(text, "\ncrash "); p; p = strstr(p + 1, "\ncrash ")) {
        EdBotFinding f = {0};
        if (sscanf_s(p + 1, "crash %63s", f.room, (unsigned)sizeof(f.room)) != 1) continue;
        strcpy_s(f.kind, sizeof(f.kind), "crash");
        snprintf(f.message, sizeof(f.message), "Oyuncunun oyunu çöktü%s%s", where[0] ? ": " : "", where);
        EdIssueFound(&f, "player");
        any = true;
    }
    if (any) (void)EdIssuesSave();
}
// Birakilan .magtest (ya da icinde .magtest olan klasor: playtest, cokme raporu) projenin playtest klasorune kopyalanir.
static bool EdPlaytestImport(const wchar_t* path) {
    DWORD a = GetFileAttributesW(path);
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) {
        wchar_t pattern[1200], file[1400];
        swprintf_s(pattern, 1200, L"%ls\\*.magtest", path);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW(pattern, &f);
        if (h == INVALID_HANDLE_VALUE) return EdFail("Klasörde .magtest dosyası yok.");
        bool ok = true;
        do {
            swprintf_s(file, 1400, L"%ls\\%ls", path, f.cFileName);
            ok = !(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && EdPlaytestImport(file) && ok;
        } while (FindNextFileW(h, &f));
        FindClose(h);
        return ok;
    }
    const wchar_t* name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    wchar_t dir[1100], target[1300];
    EdPlaytestDir(dir, 1100);
    CreateDirectoryW(dir, NULL);
    swprintf_s(target, 1300, L"%ls\\%ls", dir, name);
    const bool fresh = GetFileAttributesW(target) == INVALID_FILE_ATTRIBUTES; // ayni kayit ikinci kez sayilmaz
    if (!CopyFileW(path, target, FALSE)) return EdFail("Kayıt kopyalanamadı.");
    if (fresh) EdPlaytestIssues(path);
    EdPlaytestLoad(true);
    return true;
}
static bool EdAnyFile(const wchar_t* pattern) {
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    FindClose(h);
    return true;
}
static bool EdPlaytestFile(const wchar_t* path) {
    DWORD a = GetFileAttributesW(path);
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) {
        wchar_t pattern[1200];
        if (swprintf_s(pattern, 1200, L"%ls\\*.magtest", path) < 0) return false;
        return EdAnyFile(pattern);
    }
    const wchar_t* ext = wcsrchr(path, L'.');
    return ext && !_wcsicmp(ext, L".magtest");
}
typedef struct {
    int asset, count[ED_PT_KINDS];
} EdPlayRoom;
// Oda basina sayilar; sorun (olum + takilma + birakma) cogu once.
static int EdPlaytestRooms(EdPlayRoom* out, int cap) {
    int n = 0;
    for (int i = 0; i < ed_pt_count; ++i) {
        int room = ed_pt[i].room, k = 0;
        if (room < 0) continue;
        while (k < n && out[k].asset != room) ++k;
        if (k == n) {
            if (n == cap) continue;
            memset(&out[n], 0, sizeof(out[n]));
            out[n++].asset = room;
        }
        ++out[k].count[(int)ed_pt[i].kind];
    }
    for (int a = 0; a < n; ++a)
        for (int b = a + 1; b < n; ++b) {
            int sa = 0, sb = 0;
            for (int k = ED_PT_DEATH; k < ED_PT_KINDS; ++k) // cokme en basta gelir
                sa += out[a].count[k] * (k == ED_PT_CRASH ? 1000 : 1), sb += out[b].count[k] * (k == ED_PT_CRASH ? 1000 : 1);
            if (sb > sa || (sb == sa && out[b].count[0] > out[a].count[0])) {
                EdPlayRoom t = out[a];
                out[a] = out[b];
                out[b] = t;
            }
        }
    return n;
}
// Odanin sorun yeri: once cokme, olum, sonra takilma, birakma; yoksa ilk konum. Donus: bulundu.
static bool EdPlaytestHot(int asset, f32* x, f32* y) {
    static const int order[ED_PT_KINDS] = {ED_PT_CRASH, ED_PT_DEATH, ED_PT_STUCK, ED_PT_QUIT, ED_PT_POS};
    for (int k = 0; k < ED_PT_KINDS; ++k)
        for (int i = 0; i < ed_pt_count; ++i)
            if (ed_pt[i].room == asset && ed_pt[i].kind == order[k]) {
                *x = (f32)ed_pt[i].x, *y = (f32)ed_pt[i].y;
                return true;
            }
    return false;
}
static bool EdPlaytestIn(int asset) {
    for (int i = 0; i < ed_pt_count; ++i)
        if (ed_pt[i].room == asset) return true;
    return false;
}
