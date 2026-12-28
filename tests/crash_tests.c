// Eksikler 3: kaza kurtarma. Cokme raporu (erisim hatasi, sifira bolme, yigin tasmasi, gecersiz parametre, abort) alt surecte
// denenir; oyun birden kapaninca ilerleme acilista onerilir ve yuklenir; onizlemede coken oyun kodu editoru kapatmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,sh_pv.status,Error()); return 1; } } while(0)
#pragma warning(disable : 4717 4723) // bilerek sonsuz ozyineleme ve sifira bolme
#pragma optimize("", off) // coken satirlar derleyicice atilmasin
static volatile int zero;
static int Deep(int n) {
    volatile char fill[4096];
    fill[0] = (char)n;
    return Deep(n + 1) + fill[0];
}
static void CrashHere(const char* kind) {
    if (!strcmp(kind, "erisim")) *(volatile int*)(uintptr_t)zero = 1;
    if (!strcmp(kind, "bolme")) zero = 5 / zero;
    if (!strcmp(kind, "yigin")) zero = Deep(0);
    if (!strcmp(kind, "parametre")) {
        char small_text[4];
        strcpy_s(small_text, (size_t)4 + (size_t)zero, "uzun metin");
    }
    if (!strcmp(kind, "abort")) abort();
}
static int crash_step; // onizlemede oyunun kacinci adiminda coksun
static int stepped;
static void GameStart(void) {
    RoomSize(960, 540);
    Player(100, 100);
}
static void GameStep(void) {
    if (++stepped == crash_step) CrashHere("erisim");
}
static void GameDeep(void) {
    if (++stepped == crash_step) CrashHere("yigin");
}
#pragma optimize("", on)
static void Details(FILE* out) {
    fprintf(out, "ozel satir 42\n");
    *(volatile int*)(uintptr_t)zero = 7; // ikinci hata raporu yarim birakmaz
}
static bool ReadAll(const wchar_t* path, char* text, size_t cap) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    size_t n = fread(text, 1, cap - 1, f);
    text[n] = 0;
    fclose(f);
    return n > 0;
}
static bool WriteFileText(const wchar_t* path, const char* text) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    bool ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}
// Klasordeki ilk alt klasor (rapor).
static bool FirstFolder(const wchar_t* dir, wchar_t* out) {
    wchar_t mask[1200];
    swprintf_s(mask, 1200, L"%ls\\2*", dir);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(mask, &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    swprintf_s(out, 1200, L"%ls\\%ls", dir, f.cFileName);
    FindClose(h);
    return true;
}
static void Frames(int n) {
    static u32 px[960 * 540];
    static GameOffscreenBuffer b = {px, 960, 540, 960 * 4};
    for (int i = 0; i < n; ++i) {
        (void)Engine_Step(NULL);
        MagServiceSave(&b);
        Engine_RecoveryFrame();
    }
}
int main(int argc, char** argv) {
    int checks = 0;
    wchar_t base[1024], root[1100];
    if (argc == 4 && !strcmp(argv[1], "--cok")) {
        wchar_t folder[900];
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        MultiByteToWideChar(CP_UTF8, 0, argv[3], -1, folder, 900);
        MagCrashInstall(folder, Details, NULL, NULL);
        CrashHere(argv[2]);
        return 0;
    }
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-crash-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));

#ifdef __SANITIZE_ADDRESS__ // bellek denetimi cokmeyi motordan once yakalar ve sureci bitirir: rapor yazilamaz
    if (argc >= 0) {
        RemoveDirectoryW(root);
        printf("PASS: skipped under AddressSanitizer (it owns the crash).\n");
        return 0;
    }
#endif
    // 1. Her cokme turu rapor birakir; surec hata koduyla biter.
    static const struct {
        const char *kind, *text;
    } kinds[] = {{"erisim", "0xC0000005"}, {"bolme", "0xC0000094"}, {"yigin", "0xC00000FD"}, {"parametre", "gecersiz parametre"}, {"abort", "abort"}};
    static char text[65536];
    wchar_t exe[1024];
    GetModuleFileNameW(NULL, exe, 1024);
    PROCESS_INFORMATION running[5];
    wchar_t folders[5][1100];
    for (int i = 0; i < 5; ++i) { // hepsi birlikte
        wchar_t command[2400];
        STARTUPINFOW si = {sizeof(si)};
        swprintf_s(folders[i], 1100, L"%ls\\r%d\\alt", root, i);
        swprintf_s(command, 2400, L"\"%ls\" --cok %hs \"%ls\"", exe, kinds[i].kind, folders[i]);
        CHECK(CreateProcessW(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &running[i]));
    }
    for (int i = 0; i < 5; ++i) {
        DWORD code = 0;
        CHECK(WaitForSingleObject(running[i].hProcess, 60000) == WAIT_OBJECT_0 && GetExitCodeProcess(running[i].hProcess, &code) && code != 0);
        CloseHandle(running[i].hProcess);
        CloseHandle(running[i].hThread);
        wchar_t report[1200], path[1300];
        CHECK(FirstFolder(folders[i], report));
        swprintf_s(path, 1300, L"%ls\\rapor.txt", report);
        CHECK(ReadAll(path, text, sizeof(text)));
        if (!strstr(text, kinds[i].text) || !strstr(text, "ozel satir 42") || !strstr(text, "crash_tests") || !strstr(text, "okunamadi")) {
            fprintf(stderr, "%s raporu:\n%s\n", kinds[i].kind, text);
            CHECK(false);
        }
        CHECK(!strstr(text, "Users")); // kisisel klasor yolu yazilmaz
        wchar_t pdb[1024];
        wcscpy_s(pdb, 1024, exe);
        wcscpy_s(wcsrchr(pdb, L'.'), 8, L".pdb");
        if (GetFileAttributesW(pdb) != INVALID_FILE_ATTRIBUTES) CHECK(strstr(text, i == 2 ? "Deep (crash_tests.c:" : "CrashHere (crash_tests.c:"));
        WIN32_FILE_ATTRIBUTE_DATA info;
        swprintf_s(path, 1300, L"%ls\\cokme.dmp", report);
        CHECK(GetFileAttributesExW(path, GetFileExInfoStandard, &info) && info.nFileSizeLow > 4096);
    }

    // 2. Kaza: oyun birden kapaninca son sakin andaki ilerleme onerilir.
    wchar_t project[1200], manifest[1300], script[1300], crash[900], saved[1000];
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    swprintf_s(script, 1300, L"%ls\\data\\main.magc", project);
    swprintf_s(crash, 900, L"%ls\\crash", root);
    swprintf_s(saved, 1000, L"%ls\\devam.magkayit", crash);
    CreateDirectoryW(crash, NULL);
    CHECK(EdNewProject(project, false) && EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("rooms/start.mag")));
    CHECK(EdPlay(960, 540));
    CHECK(!Engine_RecoveryBegin(crash));
    Frames(60);
    CHECK(mag_recovery.writes == 0 && Place(PLAYER, 300, 250) && Set(GAME, 520, 7));
    Frames(MAG_RECOVERY_SECONDS * 60);
    CHECK(mag_recovery.writes == 1 && GetFileAttributesW(saved) != INVALID_FILE_ATTRIBUTES);
    // Ikinci pencere (ayni klasor) dosyaya dokunmaz: kilit birincide.
    HANDLE lock = mag_recovery.lock;
    CHECK(lock && !Engine_RecoveryBegin(crash) && !mag_recovery.allowed);
    CloseHandle(lock);
    // Yarim olay varken yazmaz: ara sahne.
    const char* when = Engine_RecoveryBegin(crash); // "yeni surec": kilit birakildi, dosya duruyor
    CHECK(when && strlen(when) == 16 && mag_recovery.offered);
    CHECK(EdPlay(960, 540) && Get(GAME, 520) == 0);
    Engine_RecoveryAnswer(true);
    Frames(3);
    CHECK(Get(GAME, 520) == 7 && fabsf((f32)Get(PLAYER, X) - 300) < 2 && !mag_recovery.offered && mag_recovery.writes == 0);
    CHECK(Cutscene(true));
    Frames(MAG_RECOVERY_SECONDS * 60 + 5);
    CHECK(mag_recovery.writes == 0 && Cutscene(false));
    Frames(2);
    CHECK(mag_recovery.writes == 1);
    double begin = MagNowUs();
    for (int i = 0; i < 20; ++i) CHECK(MagRecoveryWrite(mag_recovery.path));
    double cost = (MagNowUs() - begin) / 20.0;
    // Duzgun cikis dosyayi siler; sonraki acilista soru yok. "Hayir" da siler. Bozuk dosya onerilmez.
    Engine_RecoveryEnd();
    CHECK(GetFileAttributesW(saved) == INVALID_FILE_ATTRIBUTES && !Engine_RecoveryBegin(crash));
    CHECK(MagRecoveryWrite(mag_recovery.path));
    CloseHandle(mag_recovery.lock);
    CHECK(Engine_RecoveryBegin(crash));
    Engine_RecoveryAnswer(false);
    CHECK(GetFileAttributesW(saved) == INVALID_FILE_ATTRIBUTES);
    CHECK(WriteFileText(saved, "MAGSAVE 1\nyarim"));
    CloseHandle(mag_recovery.lock);
    CHECK(!Engine_RecoveryBegin(crash) && GetFileAttributesW(saved) == INVALID_FILE_ATTRIBUTES);
    // Rapora yer kaydi: Test ekrani bunu okur (klasor de birakilabilir).
    wchar_t report[1000], file[1100];
    swprintf_s(report, 1000, L"%ls\\20261225-200000", crash);
    CreateDirectoryW(report, NULL);
    Engine_CrashFiles(report);
    swprintf_s(file, 1100, L"%ls\\cokme-20261225-200000.magtest", report);
    CHECK(ReadAll(file, text, sizeof(text)) && strstr(text, "crash room.start 3"));
    EdStop();
    CHECK(EdPlaytestFile(report) && EdPlaytestImport(report) && EdPlaytestLoad(true) == 1 && !EdPlaytestFile(project));
    static EdPlayRoom rooms[8];
    f32 x = 0, y = 0;
    CHECK(EdPlaytestRooms(rooms, 8) == 1 && rooms[0].count[ED_PT_CRASH] == 1 && EdPlaytestHot(rooms[0].asset, &x, &y) && x > 290);
    Engine_RecoveryEnd();

    // 3. Onizlemede oyunun kodu coker: onizleme durur, yeri yazilir, editor ve motor calismaya devam eder.
    wchar_t reports[900];
    swprintf_s(reports, 900, L"%ls\\editor", root);
    MagCrashInstall(reports, NULL, NULL, NULL);
    ed_game_start = GameStart, ed_game_step = GameStep;
    ed.entry = ED_ENTRY_C;
    ed_dll.source = ~0ull; // oyun bu testin icinde: DLL derlenmez
    crash_step = 30;
    CHECK(ShPvStart() && sh_pv.running);
    for (int i = 0; i < 60 && sh_pv.running; ++i) ShPvTick(NULL, 1.0 / 60.0);
    CHECK(!sh_pv.running && sh_pv.failed && ed_guard_count == 1 && strstr(sh_pv.status, "Oyun çöktü") && FirstFolder(reports, report));
    stepped = 0, crash_step = 0;
    CHECK(ShPvStart() && sh_pv.running);
    for (int i = 0; i < 120; ++i) ShPvTick(NULL, 1.0 / 60.0);
    CHECK(sh_pv.running && stepped > 100 && !Error()[0]);
    ed_game_step = GameDeep, stepped = 0, crash_step = 10; // yigin tasmasi da yakalanir, iki kez ust uste
    for (int k = 0; k < 2; ++k) {
        stepped = 0;
        CHECK(ShPvStart());
        for (int i = 0; i < 60 && sh_pv.running; ++i) ShPvTick(NULL, 1.0 / 60.0);
        CHECK(!sh_pv.running && strstr(sh_pv.status, "yigin tasmasi"));
    }
    ed_game_step = NULL, ed_game_start = NULL;
    ed.entry = ED_ENTRY_SCRIPT;
    CHECK(ShPvStart() && sh_pv.running && !Error()[0]); // baska giris: motor saglam
    printf("PASS: %d checks; five crash kinds leave a report with place, stack, dump and details; sudden close offers the last calm progress (%.0f us per write), clean exit and 'no' delete it; crash place opens on the Test screen; crashing game code stops only the preview.\n",
           checks, cost);
    return 0;
}
