// Eksikler 2: oyunun boyu. 400 diyalog (3200 dugum, 4000 secenek), 120 gorev, 40 karakter, 500 bayrak, 500 sayac, 60 esya ve
// 200 odali proje denetimden gecer, yuklenir, oynanir, kaydedilir ve geri yuklenir. Eski sinirlarin (32 diyalog, 256 secenek,
// 32 gorev, 64 bayrak, 31. esya, 64 gezilen oda) otesindeki kayitlar calisir. 'after' etkisi include kullanan betikte de calisir.
#include "test_runtime.h"
#include "../tools/project_validation.c"
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n[%s] [%s] [%s] [%s] [%s]\n",__LINE__,#e,MagProjectError(),Error(),MagSaveError(),MagNarrativeError(),MagScriptError()); return 1; } } while(0)
enum { DIALOGUES = 400, NODES = 8, CHOICES = 10, QUESTS = 120, PEOPLE = 40, NAMES = 500, ITEMS = 60, ROOMS = 200 };
static int anchor;
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    SaveIdentity("story-limits-test");
    if (!Project("buyuk.mag") || !Narrative() || !Script("@script.main")) return;
    Room(MAG_ROOM_BASE);
}
void Game(void) { ScriptStep(); }
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 5120};
static wchar_t data_root[1024];
static FILE* Open(const wchar_t* relative) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls%ls", data_root, relative);
    FILE* f = NULL;
    return !_wfopen_s(&f, path, L"wb") ? f : NULL;
}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(NULL)) return false;
    return true;
}
static bool Pump(void) {
    for (int i = 0; i < 60000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static double Ms(void) { // bu surecin harcadigi islemci zamani: saat, makine baska testlerle doluyken bekleme suresini de sayar
    FILETIME created, ended, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user)) return 0;
    const ULARGE_INTEGER k = {.LowPart = kernel.dwLowDateTime, .HighPart = kernel.dwHighDateTime};
    const ULARGE_INTEGER u = {.LowPart = user.dwLowDateTime, .HighPart = user.dwHighDateTime};
    return (double)(k.QuadPart + u.QuadPart) / 10000.0;
}
static bool WriteAll(void) {
    FILE* f = Open(L"buyuk.mag");
    if (!f) return false;
    fprintf(f, "MAG_PROJECT 1\nscript script.main buyuk/main.magc\n");
    for (int i = 0; i < NAMES; ++i) fprintf(f, "flag f%d\nvalue v%d\n", i, i);
    for (int i = 0; i < ROOMS; ++i) fprintf(f, "room room.r%d buyuk/r%d.mag\n", i, i);
    for (int i = 0; i < ITEMS; ++i) fprintf(f, "item item.e%d buyuk/e%d.mag\n", i, i);
    for (int i = 0; i < PEOPLE; ++i) fprintf(f, "character character.k%d buyuk/k%d.mag\n", i, i);
    for (int i = 0; i < QUESTS; ++i) fprintf(f, "quest quest.q%d buyuk/q%d.mag\n", i, i);
    for (int i = 0; i < DIALOGUES; ++i) fprintf(f, "dialogue dialogue.d%d buyuk/d%d.mag\n", i, i);
    fclose(f);
    if (!(f = Open(L"buyuk\\main.magc"))) return false;
    fprintf(f, "include \"buyuk/ek.magc\";\nvoid Start() { }\nvoid Game() { PlayerControl(); }\n");
    fclose(f);
    if (!(f = Open(L"buyuk\\ek.magc"))) return false;
    fprintf(f, "event Sonra() { Set(GAME, V499, 7); }\n");
    fclose(f);
    wchar_t name[64];
    for (int i = 0; i < ROOMS; ++i) {
        swprintf_s(name, 64, L"buyuk\\r%d.mag", i);
        if (!(f = Open(name))) return false;
        fprintf(f, "MAG_LAYOUT 1\nroom 1280 720 222B32 100 100\n");
        fclose(f);
    }
    for (int i = 0; i < ITEMS; ++i) {
        swprintf_s(name, 64, L"buyuk\\e%d.mag", i);
        if (!(f = Open(name))) return false;
        fprintf(f, "MAG_ITEM 1\nname E%d\ngroup key\n", i);
        fclose(f);
    }
    for (int i = 0; i < PEOPLE; ++i) {
        swprintf_s(name, 64, L"buyuk\\k%d.mag", i);
        if (!(f = Open(name))) return false;
        fprintf(f, "MAG_CHARACTER 1\nname|Kisi %d\n", i);
        fclose(f);
    }
    for (int i = 0; i < QUESTS; ++i) {
        swprintf_s(name, 64, L"buyuk\\q%d.mag", i);
        if (!(f = Open(name))) return false;
        fprintf(f, "MAG_QUEST 1\nid|%d\ntitle|Gorev %d\nsteps|2\n", i, i);
        fclose(f);
    }
    for (int i = 0; i < DIALOGUES; ++i) {
        swprintf_s(name, 64, L"buyuk\\d%d.mag", i);
        if (!(f = Open(name))) return false;
        fprintf(f, "MAG_DIALOGUE 1\nid|%d\nspeaker|@character.k%d\nscript|@script.main\nentry|n0\n", i, i % PEOPLE);
        for (int k = 0; k < NODES; ++k) fprintf(f, "node|n%d|end|Diyalog %d, satir %d.\n", k, i, k);
        for (int k = 0; k < CHOICES; ++k)
            fprintf(f, "choice|n%d|c%d|Secenek %d|%s|%s|show|all|required\n", k % 2 ? k / 2 : 0, k, k, k ? "end" : "n5",
                    k == 1 ? "repeat" : "once");
        fprintf(f, "condition|c0|flag|f%d|eq|1\ncondition|c0|item|@item.e%d|ge|2\n", 450 + i % 50, 40 + i % 20);
        fprintf(f, "effect|c0|add|v%d|5\neffect|c0|start|%d|1\neffect|c0|after|Sonra|100\n", 400 + i % 90, i % QUESTS);
        fclose(f);
    }
    return true;
}
int main(void) {
    int checks = 0;
    DWORD n = GetModuleFileNameW(NULL, data_root, 1000);
    wchar_t* slash = wcsrchr(data_root, L'\\');
    CHECK(n && slash);
    wcscpy_s(slash + 1, 16, L"data\\");
    wchar_t folder[1300];
    swprintf_s(folder, 1300, L"%lsbuyuk", data_root);
    CreateDirectoryW(folder, NULL);
    CHECK(WriteAll());
    double t0 = Ms();
    CHECK(Engine_Start(1280, 720));
    double load = Ms() - t0;
    CHECK(!MagProjectError()[0] && !MagNarrativeError()[0] && !MagScriptError()[0]);
    CHECK(mag_narrative_def.nodes_count == DIALOGUES * NODES && mag_narrative_def.choices_count == DIALOGUES * CHOICES);
    CHECK(mag_narrative_def.characters_count == PEOPLE && MagGameValueId("v499") == MAG_STATE_LIMIT + 499);
    CHECK(MnNodeIndex(&mag_narrative_def, 399, "n7") == DIALOGUES * NODES - 1 && MnNodeIndex(&mag_narrative_def, 398, "n8") < 0);
    // 399. diyalog: bayrak 499, esya 59, sayac 439, gorev 39.
    CHECK(Steps(2) && Talk(399));
    for (int i = 0; i < 40 && !TalkWaiting(); ++i) CHECK(TalkNext());
    CHECK(ChoiceCount() == 6 && !strcmp(ChoiceAt(0), "c0") && !ChoiceAvailable("c0") && ChoiceAvailable("c2"));
    CHECK(Set(GAME, 499, 1) && !ChoiceAvailable("c0") && AddItem(59, 2) && ChoiceAvailable("c0"));
    CHECK(Choose("c0") && Get(GAME, MAG_STATE_LIMIT + 439) == 5);
    CHECK(mag_narrative.quests[39].status == 1 && Talking());
    for (int i = 0; i < 40 && Talking(); ++i) (void)TalkNext();
    CHECK(!Talking() && Get(GAME, MAG_STATE_LIMIT + 499) == 0);
    CHECK(Steps(20) && Get(GAME, MAG_STATE_LIMIT + 499) == 7); // include'daki olay calisti
    // 119. gorev, 199. oda, kayit.
    CHECK(StartQuest(119) && AdvanceQuest(119) && mag_narrative.quests[119].step == 1);
    CHECK(Room(MAG_ROOM_BASE - 199) && Steps(90) && Here() == MAG_ROOM_BASE - 199 && RoomVisited(MAG_ROOM_BASE - 199));
    CHECK(SaveGame("buyuk") && Pump());
    CHECK(Set(GAME, 499, 0) && Set(GAME, MAG_STATE_LIMIT + 439, 1) && AddItem(59, 3));
    CHECK(LoadGame("buyuk") && Pump());
    CHECK(Get(GAME, 499) == 1 && Get(GAME, MAG_STATE_LIMIT + 439) == 5 && ItemCount(59) == 2);
    CHECK(mag_narrative.quests[119].step == 1 && RoomVisited(MAG_ROOM_BASE - 199) && Here() == MAG_ROOM_BASE - 199);
    CHECK(Talk(399));
    for (int i = 0; i < 40 && !TalkWaiting(); ++i) CHECK(TalkNext());
    CHECK(!ChoiceAvailable("c0")); // once secenek kayitla birlikte kullanilmis kaldi
    // Adim suresi: buyuk proje adimi yavaslatmaz.
    for (int i = 0; i < 40 && Talking(); ++i) {
        if (TalkWaiting()) CHECK(Choose("c2"));
        else (void)TalkNext();
    }
    double step = 1e9; // en iyi dilim: makine baska testlerle doluyken olcum yanilmasin
    for (int part = 0; part < 6; ++part) {
        t0 = Ms();
        CHECK(Steps(50));
        const double now = (Ms() - t0) / 50;
        if (now < step) step = now;
    }
    // Denetim araci ayni projeyi hatasiz gecer.
    static MagProjectReport report;
    FILE* out = NULL;
    CHECK(!tmpfile_s(&out) && out);
    t0 = Ms();
    bool ok = MagCheckProject(&report, out);
    double check = Ms() - t0;
    if (!ok) {
        char line[400];
        rewind(out);
        for (int i = 0, shown = 0; shown < 12 && fgets(line, sizeof(line), out); ++i)
            if (!strncmp(line, "ERROR", 5)) fputs(line, stderr), ++shown;
    }
    CHECK(ok && report.errors == 0);
    fclose(out);
    printf("yukleme %.0f ms, adim %.3f ms, denetim %.0f ms\n", load, step, check);
#if defined(__SANITIZE_ADDRESS__)
    const double limit = 60; // bellek denetimi her okumayi sinar: sure olcusu degil
#elif defined(NDEBUG)
    const double limit = 8; // yarim kare (tek basina ~2.7 ms; 14 test yan yanayken 5'i gecebiliyor)
#else
    const double limit = 15; // Debug yavas ve testler kosut: yalniz buyuk bozulmayi yakalar
#endif
    CHECK(load < 8000 && step < limit);
    printf("PASS: %d checks; %d dialogues, %d nodes, %d choices, %d quests, %d flags and values, item 59 and room 200 load, play, "
           "save and load; include script 'after' event; project check clean.\n",
           checks, DIALOGUES, mag_narrative_def.nodes_count, mag_narrative_def.choices_count, QUESTS, NAMES);
    return 0;
}
