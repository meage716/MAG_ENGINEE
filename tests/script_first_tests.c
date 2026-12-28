// 27.2: oyun dili birinci dil. Katalogdaki oyun fonksiyonlari betikten cagrilir: 9 argumanli DrawImagePart, Button, Clear,
// Clamp, Overlap, TalkNode (metin donusu), SaveGame/LoadGame (istek kuyruga girer, adimdan sonra uygulanir; betik globalleri
// kayitla doner); betik fonksiyonu 12 parametre alir, 13 derleme hatasidir. Betige acilmayan gelistirme araclari
// (ReplaySeek, StorySeek ...) derleme hatasi verir; gerekceleri api/script_unbound.inc'te, denetimi tools/catalog --check'te.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n%s\n%s\n%s\n",__LINE__,#e,mag_script_error.text,Error(),MagSaveError()); return 1; } } while(0)
static const char* game_script =
    "int hits = 0;\n"
    "number c = 0;\n"
    "bool o1 = false;\n"
    "bool o2 = true;\n"
    "int big = 0;\n"
    "int drawn = 0;\n"
    "string node = \"x\";\n"
    "int Sum12(int a, int b, int c2, int d, int e, int f, int g, int h, int i, int j, int k, int l) {\n"
    "    return a + b + c2 + d + e + f + g + h + i + j + k + l;\n"
    "}\n"
    "void Start() { }\n"
    "void Game() {\n"
    "    Clear(1056816); // 0x102030\n"
    "    if (Button(100, 100, 200, 80, \"TIK\")) { hits += 1; }\n"
    "    DrawImagePart(-1, 0, 0, 8, 8, 10, 10, 16, 16); // gecersiz gorsel: cizmez, hata da vermez\n"
    "    drawn += 1;\n"
    "    c = Clamp(15, 0, 10);\n"
    "    o1 = Overlap(0, 0, 10, 10, 5, 5, 10, 10);\n"
    "    o2 = Overlap(0, 0, 10, 10, 20, 20, 5, 5);\n"
    "    big = Sum12(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);\n"
    "    node = TalkNode();\n"
    "}\n"
    "void Kaydet() { SaveGame(\"betik\"); }\n"
    "void Yukle() { LoadGame(\"betik\"); }\n";
// Yeni baglanan her fonksiyon dogru imzayla derlenir (calistirilmaz).
static const char* all_bound =
    "void Hepsi() {\n"
    "    Settings(\"a\"); UserSettings(\"a\"); SaveGame(\"a\"); LoadGame(\"a\"); SaveIdentity(\"a\");\n"
    "    string s = SaveStatus(); bool b = SaveBusy(); int p = SaveProgress(); Checkpoint(); RestoreCheckpoint(); BugReport(\"a\");\n"
    "    PlayerSprite(\"a\"); FrameSize(16, 16); AnimationSpeed(8); PropSprite(Self(), \"a\");\n"
    "    int t = TileAt(\"zemin\", 1, 2); SetTile(\"zemin\", 1, 2, 3); b = Climbing(); Travel(Self());\n"
    "    ItemData(0, \"a\"); ItemIcon(0, \"a\"); Clear(0); b = Button(0, 0, 1, 1, \"a\"); DrawImagePart(0, 0, 0, 1, 1, 0, 0, 1, 1);\n"
    "    number n = Clamp(1, 0, 2); b = Overlap(0, 0, 1, 1, 0, 0, 1, 1); Narrative(); s = TalkNode(); s = ChoiceAt(0);\n"
    "    s = ChoiceWhy(\"a\"); SoundData(0, \"a\"); Attach(Self(), 0, 0, 0); ActionData(0, \"a\");\n"
    "}\n";
static int anchor;
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    SaveIdentity("script-first-test");
    Script("script_first.magc");
}
void Game(void) {}
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 5120};
static bool Compile(const char* source) {
    MlHost host = MagScriptHostInfo();
    return MlCompile(&mag_script_program, source, &host, &mag_script_error);
}
static int Slot(const char* name) {
    for (int i = 0; i < mag_script_program.global_count; ++i)
        if (!strcmp(mag_script_program.globals[i], name)) return i;
    return -1;
}
static int64_t Global(const char* name) {
    int i = Slot(name);
    return i < 0 ? INT64_MIN : mag_script_state.globals[i].n;
}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(NULL)) return false;
    return true;
}
static bool Click(f32 x, f32 y) {
    GameInput in = {0};
    in.mouse_x = in.mouse_press_x = x, in.mouse_y = in.mouse_press_y = y;
    in.mouse_inside = in.mouse_press_inside = true;
    in.mouse_left.pressed = in.mouse_left.is_down = true;
    if (!Engine_Step(&in)) return false;
    GameInput up = {0};
    up.mouse_x = x, up.mouse_y = y, up.mouse_inside = true, up.mouse_left.released = true;
    return Engine_Step(&up);
}
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
int main(void) {
    int checks = 0;
    // Betik dosyasi bu isin kendi data klasorune yazilir.
    wchar_t path[1100];
    DWORD n = GetModuleFileNameW(NULL, path, 1024);
    CHECK(n > 0 && n < 1024);
    wchar_t* slash = wcsrchr(path, L'\\');
    CHECK(slash);
    slash[1] = 0;
    wcscat_s(path, 1100, L"data");
    CreateDirectoryW(path, NULL);
    wcscat_s(path, 1100, L"\\script_first.magc");
    FILE* f = NULL;
    CHECK(!_wfopen_s(&f, path, L"wb") && f);
    fputs(game_script, f);
    fclose(f);

    CHECK(Engine_Start(1280, 720));
    CHECK(Steps(2));
    CHECK(!MagScriptError()[0]);
    CHECK(Engine_Draw(&buffer));
    CHECK((pixels[5 * 1280 + 5] & 0xFFFFFF) == 0x102030); // Clear betikten
    CHECK(Global("drawn") >= 2);                          // 9 argumanli cagri adimi durdurmadi
    CHECK(Global("c") == 10000);                          // number binde bir
    CHECK(Global("o1") == 1 && Global("o2") == 0);
    CHECK(Global("big") == 78); // 12 parametreli betik fonksiyonu
    CHECK(Slot("node") >= 0 && !mag_script_program.strings[Global("node")][0]); // konusma yokken bos metin
    CHECK(Global("hits") == 0);
    CHECK(Click(150, 130) && Global("hits") == 1); // Button betikten
    CHECK(Click(900, 600) && Global("hits") == 1);

    // Kayit ve yukleme betikten: istek kuyruga girer, betik globalleri kayitla doner.
    CHECK(ScriptEvent("Kaydet"));
    CHECK(SaveBusy() && Pump() && Steps(1));
    CHECK(Click(150, 130) && Click(150, 130) && Global("hits") == 3);
    CHECK(ScriptEvent("Yukle"));
    CHECK(SaveBusy() && Pump() && Steps(1));
    CHECK(Global("hits") == 1);
    CHECK(Click(150, 130) && Global("hits") == 2); // yuklemeden sonra oyun surer

    // Imzalar: yeni baglananlarin hepsi derlenir; acilmayanlar ve 13 parametre derlenmez.
    CHECK(Compile(all_bound));
    CHECK(!Compile("void T() { ReplaySeek(0); }"));
    MagScriptExplain(&mag_script_error); // betige acilmayan fonksiyonun gerekcesi hatada
    CHECK(strstr(mag_script_error.text, "'ReplaySeek'") && strstr(mag_script_error.text, "betikte kullanilmaz"));
    // Yanlis yazilan ad: en yakin bilinen ad onerilir (motor fonksiyonu, betik fonksiyonu, degisken, sabit).
    CHECK(!Compile("void T() { number n = Clmp(1, 0, 2); }") && strstr(mag_script_error.text, "did you mean 'Clamp'"));
    CHECK(!Compile("int puan = 0; void T() { int x = paun + 1; }") && strstr(mag_script_error.text, "did you mean 'puan'"));
    CHECK(!Compile("void Topla() { } void T() { Tolpa(); }") && strstr(mag_script_error.text, "did you mean 'Topla'"));
    CHECK(!Compile("void T() { if (Pressed(KEY_SPCE)) { } }") && strstr(mag_script_error.text, "did you mean 'KEY_SPACE'"));
    CHECK(!Compile("void T() { Zzzqqq(); }") && !strstr(mag_script_error.text, "did you mean")); // benzeri yoksa oneri de yok
    CHECK(mag_script_error.line == 1 && mag_script_error.column > 0);
    CHECK(!Compile("void T() { StorySeek(0); }"));
    CHECK(!Compile("void T() { Project(\"project.mag\"); }"));
    CHECK(!Compile("int F(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m) { return a; }") &&
          strstr(mag_script_error.text, "At most 12"));
    CHECK(!Compile("void T() { DrawImagePart(0, 0, 0, 1, 1, 0, 0, 1); }")); // eksik arguman
    // include (27.3b): dosya bir kez eklenir, ic ice calisir; hata dogru dosyayi ve satiri gosterir.
    {
        wchar_t dir[1100], file[1200];
        wcscpy_s(dir, 1100, path);
        *wcsrchr(dir, L'\\') = 0;
        wcscat_s(dir, 1100, L"\\inc");
        CreateDirectoryW(dir, NULL);
        const char* names[4] = {"util.magc", "more.magc", "bad.magc", "loop.magc"};
        const char* texts[4] = {
            "// yardimcilar\ninclude \"inc/more.magc\";\nint Iki(int x) { return Kare(x) + x; }\n",
            "int Kare(int x) { return x * x; }\nint Bol(int a, int b) { return a / b; }\n",
            "int Iyi() { return 1; }\n\nint Kotu() { return Yokki(); }\n",
            "include \"inc/loop.magc\";\nint Tek() { return 1; }\n"};
        for (int i = 0; i < 4; ++i) {
            swprintf_s(file, 1200, L"%ls\\%hs", dir, names[i]);
            FILE* inc = NULL;
            CHECK(!_wfopen_s(&inc, file, L"wb") && inc);
            fputs(texts[i], inc);
            fclose(inc);
        }
    }
    CHECK(Compile("include \"inc/util.magc\";\ninclude \"inc/more.magc\"; // ikinci kez: eklenmez\nint sonuc = 0;\n"
                  "void Hesap() { sonuc = Iki(5) + Kare(2); }\nvoid Hata() { sonuc = Bol(1, 0); }\n"));
    CHECK(mag_script_program.files_count == 3 && !strcmp(mag_script_program.files[1], "inc/util.magc") &&
          !strcmp(mag_script_program.files[2], "inc/more.magc"));
    MlReset(&mag_script_program, &mag_script_state);
    CHECK(ScriptEvent("Hesap") && Global("sonuc") == 34);
    CHECK(!ScriptEvent("Hata") && !strcmp(mag_script_error.file, "inc/more.magc") && mag_script_error.line == 2); // calisma ani hatasi
    CHECK(strstr(Error(), "inc/more.magc") && strstr(Error(), "satir 2"));
    CHECK(Compile("int a = 1;\ninclude \"inc/util.magc\"\nint b = Yok;\n") == false && !mag_script_error.file[0] &&
          mag_script_error.line == 3); // include'dan sonra ana dosyanin satiri dogru
    CHECK(!Compile("include \"inc/bad.magc\";\nvoid T() { }\n") && !strcmp(mag_script_error.file, "inc/bad.magc") &&
          mag_script_error.line == 3 && strstr(mag_script_error.text, "Yokki"));
    CHECK(!Compile("int a = 1;\ninclude \"inc/yok.magc\";\n") && strstr(mag_script_error.text, "Cannot read include") &&
          mag_script_error.line == 2);
    CHECK(Compile("include \"inc/loop.magc\";\nint x = 0;\nvoid T() { x = Tek(); }\n")); // kendini include eden dosya: bir kez
    CHECK(Compile("int include_sayisi = 3; // include sozcugu ad icinde\nvoid T() { include_sayisi = 4; }\n"));
    {
        MlHost host = MagScriptHostInfo();
        const char* main_text = "include \"inc/util.magc\";\nvoid T() { }\n";
        uint64_t before = MlFingerprint(main_text, &host);
        CHECK(Compile(main_text) && before && before == mag_script_program.fingerprint);
    }
    // 32 KB'tan buyuk betik (27.3): 400 fonksiyon, ~40 KB.
    {
        static char big[65536];
        int at = 0;
        for (int i = 0; i < 400; ++i)
            at += sprintf_s(big + at, sizeof(big) - (size_t)at, "int Fonksiyon%d(int x) { int gecici = x + %d; return gecici * 2; } // dolgu dolgu dolgu\n", i, i);
        at += sprintf_s(big + at, sizeof(big) - (size_t)at, "int cevap = 0;\nvoid T() { cevap = Fonksiyon399(1); }\n");
        CHECK(at > 32768 && Compile(big) && mag_script_program.functions_count == 401);
        MlReset(&mag_script_program, &mag_script_state);
        CHECK(ScriptEvent("T") && Global("cevap") == 800);
    }
    // VM hizi (bilgi; sinir cok gevsek): bos Game adiminin maliyeti (islem kopyasi dahil) ve dongu hizi.
    CHECK(Compile("int s = 0; void Game() { } void Dongu() { for (int i = 0; i < 1000; i++) { s += i; } }"));
    MlReset(&mag_script_program, &mag_script_state);
    LARGE_INTEGER freq, t0, t1, t2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    for (int i = 0; i < 2000; ++i) CHECK(ScriptStep());
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < 2000; ++i) CHECK(ScriptEvent("Dongu"));
    QueryPerformanceCounter(&t2);
    double step_us = (double)(t1.QuadPart - t0.QuadPart) * 1e6 / (double)freq.QuadPart / 2000.0;
    double loop_us = (double)(t2.QuadPart - t1.QuadPart) * 1e6 / (double)freq.QuadPart / 2000.0;
    printf("VM: bos adim %.1f us, 1000 turluk dongu %.1f us (%.1f milyon tur/sn)\n", step_us, loop_us,
           loop_us > step_us ? 1000.0 / (loop_us - step_us) : 0.0);
    CHECK(step_us < 5000 && loop_us < 20000); // 60 Hz karede 16 ms var
    printf("PASS: %d checks; script-first: newly bound engine functions run from .magc (9-argument draw, Button, Clear, Clamp, "
           "Overlap, text return), 12-parameter script functions, SaveGame/LoadGame from script restore script globals, "
           "unbound tools (with the reason) and wrong arity are compile errors, misspelled names get a suggestion, include (once, nested, errors name the file and line), scripts above 32 KB.\n",
           checks);
    return 0;
}
