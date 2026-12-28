// Paralel test calistirici (Asama 22.1). build.bat cagirir: tests\*_tests.c her biri Debug ve Release derlenip calisir.
// - Paralel: farkli testler ayni anda (--jobs N, varsayilan cekirdek/2, en cok 8); bir testin Debug ve Release'i sirayla.
// - Yalitim: her is kendi klasorunde: build\jobs\<test>\<yapi>\ exe, data kopyasi (exe yanindaki data ve saves motorun
//   icerik parmak izi ve kayit yuvalaridir), tmp (TEMP/TMP/LOCALAPPDATA). Klasor eski calismadan kalanla birlikte her kosuda
//   silinip yeniden kurulur; testler veri, kayit yuvasi ve gecici dosyada carpismaz. (snapshot_tests Release, Debug'in
//   kaydini ..\debug\saves'ten okur: ayni testin yapilari kardes klasorde.)
// - Hizli mod (--quick): testin kaynak agaci (#include "..." zinciri), derleme bayraklari ve veri/fikstur ozeti son basarili
//   kosuyla ayniysa test atlanir (build\<yapi>\<test>.key).
// - Olcum: her isin suresi ve toplam duvar suresi build\test_times.txt'e yazilir.
// - --fast (gunluk is): --quick + her test tek yapida (build\test_cost.txt'e gore en ucuzu); uzun isler once baslar.
//   Iki yapi da tam kosuda (build.bat, --quick) ve CI'da kosar.
// - --asan: her test yalniz AddressSanitizer yapisinda (build\jobs\<test>\asan): dizi tasmasi, serbest birakilmis bellek,
//   yigin tasmasi. Yavastir (tam kosu yerine gecmez); ilk hatada durmaz, sonda butun bulgular sayilir. --keep-going otekiler icin.
// Cikis: 0 hepsi gecti, 1 bir test basarisiz (cikti yazilir, yeni is baslatilmaz), 2 kullanim/ortam hatasi.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
enum { MAX_TESTS = 256, MAX_RUNNING = 16 };
typedef struct {
    char name[96];
    char file[160];
    int config;
    int phase;
    bool skip, fast_skip;
    double started, seconds;
    int status;
} Job; // config 0 debug 1 release; phase 0 bekliyor 1 derleniyor 2 calisiyor 3 bitti
static Job jobs[MAX_TESTS * 2];
static int job_count;
static const char* const configs[3] = {"debug", "release", "asan"};
static const char* const flags[3] = {"/Od /Z7", "/O2 /DNDEBUG", "/Od /Oy- /Z7 /fsanitize=address /wd5072"};
// Is maliyetleri (build\test_cost.txt "ad yapi saniye"): her kosuda biten isler guncellenir. --fast her test icin
// bilinen en ucuz yapiyi secer (cogunda Debug: derleme ~5 kat hizli; agir simulasyonlu testlerde Release); uzun isler
// once baslar (duvar suresi en uzun isle sinirli kalmasin).
#define MAX_COSTS 1024
static struct {
    char name[96];
    int config;
    double seconds;
} costs[MAX_COSTS];
static int cost_count;
static void CostSet(const char* name, int config, double seconds);
static void CostsLoad(void) {
    FILE* f = NULL;
    if (fopen_s(&f, "build\\test_cost.txt", "r") || !f) { // ilk kez: son kosunun surelerinden (test_times.txt)
        if (fopen_s(&f, "build\\test_times.txt", "r") || !f) return;
        char row[256], name[96], config[16];
        double seconds;
        while (fgets(row, sizeof(row), f))
            if (sscanf_s(row, "%lf sn %95s / %15s", &seconds, name, (unsigned)sizeof(name), config, (unsigned)sizeof(config)) ==
                3)
                CostSet(name, strcmp(config, "release") ? 0 : 1, seconds);
        fclose(f);
        return;
    }
    char name[96];
    int config;
    double seconds;
    while (cost_count < MAX_COSTS && fscanf_s(f, "%95s %d %lf", name, (unsigned)sizeof(name), &config, &seconds) == 3) {
        strcpy_s(costs[cost_count].name, sizeof(costs[0].name), name);
        costs[cost_count].config = config, costs[cost_count].seconds = seconds;
        ++cost_count;
    }
    fclose(f);
}
static double Cost(const char* name, int config) { // bilinmiyorsa -1
    for (int i = 0; i < cost_count; ++i)
        if (costs[i].config == config && !strcmp(costs[i].name, name)) return costs[i].seconds;
    return -1;
}
static void CostSet(const char* name, int config, double seconds) {
    for (int i = 0; i < cost_count; ++i)
        if (costs[i].config == config && !strcmp(costs[i].name, name)) {
            costs[i].seconds = seconds;
            return;
        }
    if (cost_count < MAX_COSTS) {
        strcpy_s(costs[cost_count].name, sizeof(costs[0].name), name);
        costs[cost_count].config = config, costs[cost_count++].seconds = seconds;
    }
}
static void CostsSave(void) {
    FILE* f = NULL;
    if (fopen_s(&f, "build\\test_cost.txt", "w") || !f) return;
    for (int i = 0; i < cost_count; ++i) fprintf(f, "%s %d %.1f\n", costs[i].name, costs[i].config, costs[i].seconds);
    fclose(f);
}
static double Now(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER t;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)f.QuadPart;
}
static uint64_t Hash(uint64_t h, const void* data, size_t n) {
    const unsigned char* p = data;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}
static char* ReadAll(const char* path, size_t* size) {
    FILE* f = NULL;
    if (fopen_s(&f, path, "rb") || !f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* data = malloc((size_t)n + 1);
    if (data && fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        data = NULL;
    }
    fclose(f);
    if (data) {
        data[n] = 0;
        if (size) *size = (size_t)n;
    }
    return data;
}
// Kaynak agaci: dosya ve #include "..." ile ulasilan her dosya (goreli yol, ayni dosya bir kez).
static char seen[2048][260];
static int seen_count;
static uint64_t HashSource(uint64_t h, const char* path) {
    char full[260];
    if (!GetFullPathNameA(path, sizeof(full), full, NULL)) return Hash(h, path, strlen(path));
    for (int i = 0; i < seen_count; ++i)
        if (!_stricmp(seen[i], full)) return h;
    if (seen_count < 2048) strcpy_s(seen[seen_count++], 260, full);
    size_t n = 0;
    char* text = ReadAll(full, &n);
    if (!text) return Hash(h, full, strlen(full));
    h = Hash(h, text, n);
    char dir[260];
    strcpy_s(dir, sizeof(dir), full);
    char* slash = strrchr(dir, '\\');
    if (slash) slash[1] = 0;
    for (char* p = text; (p = strstr(p, "#include")) != NULL; p += 8) {
        char* q = p + 8;
        while (*q == ' ' || *q == '\t') ++q;
        if (*q != '"') continue;
        char* end = strchr(q + 1, '"');
        if (!end || end - q > 200) continue;
        char next[520];
        snprintf(next, sizeof(next), "%s%.*s", dir, (int)(end - q - 1), q + 1);
        h = HashSource(h, next);
    }
    free(text);
    return h;
}
// Veri ve fikstur ozeti: ad, boyut, degisim zamani (icerik okumadan).
static uint64_t HashTree(uint64_t h, const char* dir) {
    char pattern[300];
    snprintf(pattern, sizeof(pattern), "%s\\*", dir);
    WIN32_FIND_DATAA f;
    HANDLE find = FindFirstFileA(pattern, &f);
    if (find == INVALID_HANDLE_VALUE) return h;
    do {
        if (!strcmp(f.cFileName, ".") || !strcmp(f.cFileName, "..")) continue;
        char path[300];
        snprintf(path, sizeof(path), "%s\\%s", dir, f.cFileName);
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            h = HashTree(h, path);
        else {
            h = Hash(h, path, strlen(path));
            h = Hash(h, &f.nFileSizeLow, 4);
            h = Hash(h, &f.ftLastWriteTime, sizeof(f.ftLastWriteTime));
        }
    } while (FindNextFileA(find, &f));
    FindClose(find);
    return h;
}
static uint64_t data_hash;
static uint64_t JobKey(const Job* j) {
    seen_count = 0;
    uint64_t h = UINT64_C(14695981039346656037);
    h = Hash(h, flags[j->config], strlen(flags[j->config]));
    h = HashSource(h, j->file);
    return Hash(h, &data_hash, 8);
}
static void JobDir(const Job* j, char* out, size_t cap) {
    snprintf(out, cap, "build\\jobs\\%s\\%s", j->name, configs[j->config]);
}
static void KeyPath(const Job* j, char* out, size_t cap) {
    char d[260];
    JobDir(j, d, sizeof(d));
    snprintf(out, cap, "%s\\key.txt", d);
}
static bool DeleteTree(const char* dir) {
    char pattern[300];
    snprintf(pattern, sizeof(pattern), "%s\\*", dir);
    WIN32_FIND_DATAA f;
    HANDLE find = FindFirstFileA(pattern, &f);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(f.cFileName, ".") || !strcmp(f.cFileName, "..")) continue;
            char path[300];
            snprintf(path, sizeof(path), "%s\\%s", dir, f.cFileName);
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                DeleteTree(path);
            else {
                SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
                DeleteFileA(path);
            }
        } while (FindNextFileA(find, &f));
        FindClose(find);
    }
    return RemoveDirectoryA(dir) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
}
static bool CopyTree(const char* from, const char* to) {
    CreateDirectoryA(to, NULL);
    char pattern[300];
    snprintf(pattern, sizeof(pattern), "%s\\*", from);
    WIN32_FIND_DATAA f;
    HANDLE find = FindFirstFileA(pattern, &f);
    if (find == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (!strcmp(f.cFileName, ".") || !strcmp(f.cFileName, "..")) continue;
        char a[300], b[300];
        snprintf(a, sizeof(a), "%s\\%s", from, f.cFileName);
        snprintf(b, sizeof(b), "%s\\%s", to, f.cFileName);
        ok = ok && ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? CopyTree(a, b) : CopyFileA(a, b, FALSE) != 0);
    } while (FindNextFileA(find, &f));
    FindClose(find);
    return ok;
}
// Ortam: bu sureclinki, TEMP/TMP/LOCALAPPDATA ise kendi klasoru.
static wchar_t* Environment(const char* folder) {
    wchar_t* base = GetEnvironmentStringsW();
    size_t total = 0;
    for (const wchar_t* p = base; *p; p += wcslen(p) + 1) total += wcslen(p) + 1;
    wchar_t* env = malloc((total + 3 * 400 + 8) * sizeof(wchar_t));
    if (!env) {
        FreeEnvironmentStringsW(base);
        return NULL;
    }
    size_t at = 0;
    wchar_t wide[300];
    MultiByteToWideChar(CP_ACP, 0, folder, -1, wide, 300);
    for (const wchar_t* p = base; *p; p += wcslen(p) + 1) {
        if (!_wcsnicmp(p, L"TEMP=", 5) || !_wcsnicmp(p, L"TMP=", 4) || !_wcsnicmp(p, L"LOCALAPPDATA=", 13)) continue;
        size_t n = wcslen(p) + 1;
        memcpy(env + at, p, n * sizeof(wchar_t));
        at += n;
    }
    const wchar_t* keys[3] = {L"TEMP=", L"TMP=", L"LOCALAPPDATA="};
    for (int k = 0; k < 3; ++k) {
        int n = swprintf_s(env + at, 400, L"%ls%ls", keys[k], wide);
        at += (size_t)n + 1;
    }
    env[at] = 0;
    FreeEnvironmentStringsW(base);
    return env;
}
typedef struct {
    HANDLE process;
    int job;
} Running;
static bool Spawn(const char* command, const char* output, const char* folder, HANDLE* process) {
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE out = CreateFileA(output, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (out == INVALID_HANDLE_VALUE) return false;
    STARTUPINFOA si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = out;
    si.hStdError = out;
    PROCESS_INFORMATION pi = {0};
    char line[2048];
    strcpy_s(line, sizeof(line), command);
    wchar_t* env = Environment(folder);
    BOOL ok =
        env && CreateProcessA(NULL, line, NULL, NULL, TRUE, CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW, env, NULL, &si, &pi);
    free(env);
    CloseHandle(out);
    if (!ok) return false;
    CloseHandle(pi.hThread);
    *process = pi.hProcess;
    return true;
}
static bool Start(Job* j, HANDLE* process) {
    char dir[260], folder[300], command[1024], output[300], cwd[260];
    JobDir(j, dir, sizeof(dir));
    GetCurrentDirectoryA(sizeof(cwd), cwd);
    snprintf(folder, sizeof(folder), "%s\\%s\\tmp", cwd, dir);
    if (j->phase == 0) {
        DeleteTree(dir);
        CreateDirectoryA("build\\jobs", NULL);
        char parent[300];
        snprintf(parent, sizeof(parent), "build\\jobs\\%s", j->name);
        CreateDirectoryA(parent, NULL);
        CreateDirectoryA(dir, NULL);
        CreateDirectoryA(folder, NULL);
        char data[300];
        snprintf(data, sizeof(data), "%s\\data", dir);
        if (!CopyTree("data", data)) return false;
        snprintf(
            command, sizeof(command),
            "cl /nologo /std:c17 /utf-8 /W4 /WX %s \"%s\" /Fo:%s\\%s.obj /Fe:%s\\%s.exe /link /incremental:no%s ole32.lib windowscodecs.lib",
            flags[j->config], j->file, dir, j->name, dir, j->name, j->config == 2 ? " /debug /stack:67108864" : "");
        snprintf(output, sizeof(output), "%s\\cl.txt", dir);
        j->phase = 1;
        j->started = Now();
    } else {
        snprintf(command, sizeof(command), "%s\\%s.exe", dir, j->name);
        snprintf(output, sizeof(output), "%s\\out.txt", dir);
        j->phase = 2;
    }
    return Spawn(command, output, folder, process);
}
static void Print(const char* path) {
    char* text = ReadAll(path, NULL);
    if (text) {
        fputs(text, stdout);
        if (text[0] && text[strlen(text) - 1] != '\n') fputc('\n', stdout);
        free(text);
    }
}
static int CompareTime(const void* a, const void* b) {
    double x = jobs[*(const int*)a].seconds, y = jobs[*(const int*)b].seconds;
    return x < y ? 1 : x > y ? -1 : 0;
}
int main(int argc, char** argv) {
    int limit = 0;
    bool quick = false, verbose = false, fast = false, asan = false, keep_going = false;
    const char* only = NULL;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--quick"))
            quick = true;
        else if (!strcmp(argv[i], "--fast")) // tek yapi (en ucuzu) + degismeyeni atla
            fast = quick = true;
        else if (!strcmp(argv[i], "--verbose"))
            verbose = true;
        else if (!strcmp(argv[i], "--asan"))
            asan = keep_going = true;
        else if (!strcmp(argv[i], "--keep-going"))
            keep_going = true;
        else if (!strcmp(argv[i], "--jobs") && i + 1 < argc)
            limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--only") && i + 1 < argc)
            only = argv[++i];
        else {
            fprintf(stderr,
                    "kullanim: test_run [--jobs N] [--quick] [--fast] [--asan] [--keep-going] [--only ad1,ad2] [--verbose]\n");
            return 2;
        }
    }
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    if (limit < 1) limit = (int)info.dwNumberOfProcessors - 2; // derleme tek cekirdekli: iki cekirdek editore/kullaniciya kalir
    if (limit > 12 && !fast) limit = 12;
    if (limit < 1) limit = 1;
    CostsLoad();
    if (limit > MAX_RUNNING) limit = MAX_RUNNING;
    WIN32_FIND_DATAA f;
    HANDLE find = FindFirstFileA("tests\\*_tests.c", &f);
    if (find == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "[HATA] tests\\*_tests.c yok\n");
        return 2;
    }
    int tests = 0;
    do {
        char name[96];
        strcpy_s(name, sizeof(name), f.cFileName);
        char* dot = strrchr(name, '.');
        if (dot) *dot = 0;
        if (only) {
            bool listed = false;
            char copy[1024];
            strcpy_s(copy, sizeof(copy), only);
            char* ctx = NULL;
            for (char* t = strtok_s(copy, ",", &ctx); t; t = strtok_s(NULL, ",", &ctx)) listed = listed || !strcmp(t, name);
            if (!listed) continue;
        }
        for (int c = asan ? 2 : 0; c < (asan ? 3 : 2) && job_count < MAX_TESTS * 2; ++c) {
            Job* j = &jobs[job_count++];
            memset(j, 0, sizeof(*j));
            strcpy_s(j->name, sizeof(j->name), name);
            snprintf(j->file, sizeof(j->file), "tests\\%s", f.cFileName);
            j->config = c;
        }
        ++tests;
    } while (FindNextFileA(find, &f));
    FindClose(find);
    if (!tests) { // yanlis ad "0 test gecti" diye basari sayilmasin
        fprintf(stderr, "[HATA] --only: bu adda test yok: %s (dosya adi, .c'siz; ornek melee_tests)\n", only ? only : "");
        return 2;
    }
    data_hash = HashTree(HashTree(HashTree(HashTree(UINT64_C(1469598103934665603), "data"), "tests\\fixtures"), "tests\\golden"),
                         "examples");
    if (quick) {
        for (int i = 0; i < job_count; ++i) {
            char path[300], exe[300], dir[260];
            KeyPath(&jobs[i], path, sizeof(path));
            JobDir(&jobs[i], dir, sizeof(dir));
            snprintf(exe, sizeof(exe), "%s\\%s.exe", dir, jobs[i].name);
            char* old = ReadAll(path, NULL);
            char key[32];
            snprintf(key, sizeof(key), "%016llX", (unsigned long long)JobKey(&jobs[i]));
            if (old && !strcmp(old, key) && GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES) {
                jobs[i].skip = true;
                jobs[i].phase = 3;
            }
            free(old);
        }
        for (int i = 0; i < job_count; ++i)
            if (jobs[i].config == 1 && jobs[i].skip)
                for (int k = 0; k < job_count; ++k)
                    if (jobs[k].config == 0 && !strcmp(jobs[k].name, jobs[i].name) && !jobs[k].skip) {
                        jobs[i].skip = false;
                        jobs[i].phase = 0;
                    }
    } // debug yeniden kosarsa release da
    if (fast) // her test tek yapida: bilinen en ucuzu (bilinmiyorsa Debug); obur yapi sonraki tam kosuda
        for (int i = 0; i < job_count; ++i) {
            if (jobs[i].skip) continue;
            int other = -1;
            for (int k = 0; k < job_count; ++k)
                if (k != i && !strcmp(jobs[k].name, jobs[i].name)) other = k;
            if (other < 0 || jobs[other].skip) continue;
            double a = Cost(jobs[i].name, jobs[i].config), b = Cost(jobs[other].name, jobs[other].config);
            int keep_config = a >= 0 && b >= 0 ? (a <= b ? jobs[i].config : jobs[other].config) : 0;
            Job* drop = jobs[i].config == keep_config ? &jobs[other] : &jobs[i];
            drop->skip = true, drop->phase = 3, drop->fast_skip = true;
        }
    printf("[TEST] %d test x %s, %d paralel%s\n", tests,
           asan   ? "bellek denetimi (asan)"
           : fast ? "1 yapi (en hizlisi)"
                  : "2 yapi",
           limit, quick ? ", hizli mod (degismeyen atlanir)" : "");
    fflush(stdout);
    double begin = Now();
    Running running[MAX_RUNNING];
    int active = 0, failed = -1, skipped = 0;
    for (int i = 0; i < job_count; ++i) skipped += jobs[i].skip;
    for (;;) {
        // Yeni is: bir onceki yapisi (debug) bitmis release ya da bekleyen debug; ayni test ayni anda tek is.
        while ((failed < 0 || keep_going) && active < limit) {
            int pick = -1;
            double best = -2;
            for (int i = 0; i < job_count; ++i) { // uygun islerin en uzunu (bilinmeyen orta)
                Job* j = &jobs[i];
                if (j->phase != 0) continue;
                bool busy = false;
                for (int k = 0; k < job_count; ++k)
                    if (k != i && !strcmp(jobs[k].name, j->name) &&
                        (jobs[k].phase == 1 || jobs[k].phase == 2 || (jobs[k].config < j->config && jobs[k].phase != 3)))
                        busy = true;
                double c = Cost(j->name, j->config);
                if (c < 0) c = 10;
                if (!busy && c > best) pick = i, best = c;
            }
            if (pick < 0) break;
            HANDLE p;
            if (!Start(&jobs[pick], &p)) {
                fprintf(stderr, "[HATA] %s baslatilamadi\n", jobs[pick].name);
                failed = pick;
                break;
            }
            running[active].process = p;
            running[active].job = pick;
            ++active;
        }
        if (!active) break;
        HANDLE handles[MAX_RUNNING];
        for (int i = 0; i < active; ++i) handles[i] = running[i].process;
        DWORD w = WaitForMultipleObjects((DWORD)active, handles, FALSE, INFINITE);
        int slot = (int)(w - WAIT_OBJECT_0);
        if (slot < 0 || slot >= active) {
            fprintf(stderr, "[HATA] bekleme\n");
            return 2;
        }
        DWORD code = 1;
        GetExitCodeProcess(running[slot].process, &code);
        CloseHandle(running[slot].process);
        Job* j = &jobs[running[slot].job];
        running[slot] = running[--active];
        char out[300], dir[260];
        JobDir(j, dir, sizeof(dir));
        if (j->phase == 1) {
            snprintf(out, sizeof(out), "%s\\cl.txt", dir);
            if (code) {
                j->phase = 3;
                j->status = 1;
                printf("[HATA] %s / %s derlenemedi\n", j->name, configs[j->config]);
                Print(out);
                if (failed < 0) failed = (int)(j - jobs);
                continue;
            }
            HANDLE p;
            if (!Start(j, &p)) {
                j->phase = 3;
                j->status = 1;
                if (failed < 0) failed = (int)(j - jobs);
                continue;
            }
            running[active].process = p;
            running[active].job = (int)(j - jobs);
            ++active;
            continue;
        }
        j->phase = 3;
        j->seconds = Now() - j->started;
        j->status = (int)code;
        snprintf(out, sizeof(out), "%s\\out.txt", dir);
        if (code) {
            printf("[HATA] %s / %s (cikis %lu, %.1f sn)\n", j->name, configs[j->config], code, j->seconds);
            Print(out);
            if (failed < 0) failed = (int)(j - jobs);
        } else {
            printf("[TEST] %s / %s  %.1f sn\n", j->name, configs[j->config], j->seconds);
            if (verbose || j->config == 0) Print(out); // PASS satiri bir kez
            char path[300], key[32];
            KeyPath(j, path, sizeof(path));
            snprintf(key, sizeof(key), "%016llX", (unsigned long long)JobKey(j));
            FILE* kf = NULL;
            if (!fopen_s(&kf, path, "wb") && kf) {
                fputs(key, kf);
                fclose(kf);
            }
        }
        fflush(stdout);
    }
    double wall = Now() - begin, serial = 0;
    int order[MAX_TESTS * 2], n = 0;
    for (int i = 0; i < job_count; ++i)
        if (!jobs[i].skip && jobs[i].phase == 3) {
            serial += jobs[i].seconds;
            order[n++] = i;
            CostSet(jobs[i].name, jobs[i].config, jobs[i].seconds);
        }
    CostsSave();
    qsort(order, (size_t)n, sizeof(order[0]), CompareTime);
    FILE* times = NULL;
    if (!fopen_s(&times, "build\\test_times.txt", "w") && times) {
        fprintf(times, "testler: %d is, %d atlandi, %d paralel; duvar %.1f sn, islerin toplami %.1f sn\n", job_count, skipped,
                limit, wall, serial);
        for (int i = 0; i < n; ++i)
            fprintf(times, "%7.1f sn  %s / %s\n", jobs[order[i]].seconds, jobs[order[i]].name, configs[jobs[order[i]].config]);
        fclose(times);
    }
    if (failed >= 0) {
        if (keep_going)
            for (int i = 0; i < job_count; ++i)
                if (!jobs[i].skip && jobs[i].status) printf("[HATA] %s / %s\n", jobs[i].name, configs[jobs[i].config]);
        printf("[HATA] Test basarisiz: %s / %s. Cikti: build\\jobs\\%s\\%s\\out.txt\n", jobs[failed].name,
               configs[jobs[failed].config], jobs[failed].name, configs[jobs[failed].config]);
        return 1;
    }
    printf(
        "[TEST] %d is gecti (%d atlandi), duvar %.1f sn, islerin toplami %.1f sn, %d paralel. Ayrinti: build\\test_times.txt\n",
        job_count - skipped, skipped, wall, serial, limit);
    return 0;
}
