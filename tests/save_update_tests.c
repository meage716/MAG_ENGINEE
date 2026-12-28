// Eksikler 2b: oyun guncellenince oyuncunun kaydi acilir. Eski surumle kaydedilen oyun, sirasi degismis, eklenmis ve
// cikarilmis icerikle yuklenir: bayrak, sayac, esya, gorev, kullanilmis secenek, gezilen oda, betik degiskeni, zamanlayici,
// olay baglantisi, oyuncunun yeri, guclenmesi, sesi ve dili adlariyla yerine gelir; yeni surumun yenilikleri korunur.
#include "test_runtime.h"
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n[%s] [%s] [%s] [%s] [%s]\n",__LINE__,#e,MagProjectError(),Error(),MagSaveError(),MagNarrativeError(),MagScriptError()); return 1; } } while(0)
static struct {
    int total, object;
} own; // C oyununun State bellegi
static int starts;
void Start(void) {
    ++starts;
    MagRememberVersion(&own, sizeof(own), 1);
    (void)MagSaveObject(&own.object);
    own.total = 0;
    own.object = -1;
    SaveIdentity("save-update-test");
    if (!Project("guncel.mag") || !Narrative() || !Settings("@settings.game")) return;
    (void)Script("@script.main");
}
void Game(void) { ScriptStep(); }
static u32 pixels[640 * 360];
static GameOffscreenBuffer buffer = {pixels, 640, 360, 2560};
static wchar_t data_root[1024];
static bool Write(const char* relative, const char* text) {
    wchar_t path[1300], name[200];
    MultiByteToWideChar(CP_UTF8, 0, relative, -1, name, 200);
    swprintf_s(path, 1300, L"%ls%ls", data_root, name);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb")) return false;
    bool ok = fputs(text, f) >= 0;
    fclose(f);
    return ok;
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
static int64_t Global(const char* name) {
    for (int i = 0; i < mag_script_program.global_count; ++i)
        if (!strcmp(mag_script_program.globals[i], name)) return mag_script_state.globals[i].n;
    return -999;
}
static const char* GlobalText(const char* name) {
    int64_t n = Global(name);
    return n >= 0 && n < mag_script_program.strings_count ? mag_script_program.strings[n] : "?";
}
static int Job(const char* name) { // kalan adim; yoksa -1
    for (int i = 0; i < ML_JOBS; ++i)
        if (mag_script_state.jobs[i].function >= 0 &&
            !strcmp(mag_script_program.functions[mag_script_state.jobs[i].function].sig.name, name))
            return (int)(mag_script_state.jobs[i].due - (int64_t)mag_game_ticks);
    return -1;
}
static int Owned(const char* id) {
    int i = MagContentOrdinal(id, MAG_CONTENT_ITEM);
    return i < 0 ? -1 : mag_item_amounts[i];
}
static int Named(const char* name) {
    int id = MagGameValueId(name);
    return id < 0 ? -999 : Get(GAME, id) > 0 ? (int)Get(GAME, id) : 0;
}
static int Here2(const char* id) {
    return Here() == MAG_ROOM_BASE - MagContentOrdinal(id, MAG_CONTENT_ROOM);
}
static bool Rooms(void) {
    return Write("guncel/salon.mag", "MAG_LAYOUT 1\nroom 640 360 222B32 60 100\nprop masa 300 200 60 30 AA8866\n") &&
           Write("guncel/kiler.mag", "MAG_LAYOUT 1\nroom 640 360 222B32 60 100\nprop kutu 100 200 40 20 AA8866\n"
                                     "area plaka 280 180 160 120 enter Girdi\n") &&
           Write("guncel/bahce.mag", "MAG_LAYOUT 1\nroom 640 360 222B32 200 100\n") &&
           Write("guncel/bicak.mag", "MAG_ITEM 1\nname BICAK\ngroup key\n") &&
           Write("guncel/anahtar.mag", "MAG_ITEM 1\nname ANAHTAR\ngroup key\n") &&
           Write("guncel/mum.mag", "MAG_ITEM 1\nname MUM\ngroup key\n") &&
           Write("guncel/fener.mag", "MAG_ITEM 1\nname FENER\ngroup key\n") &&
           Write("guncel/kisi.mag", "MAG_CHARACTER 1\nname|Kisi\n") &&
           Write("guncel/yan.mag", "MAG_QUEST 1\nid|7\ntitle|Yan\nsteps|2\n") &&
           Write("guncel/yeni.mag", "MAG_QUEST 1\nid|1\ntitle|Yeni\nsteps|2\n");
}
static bool Old(void) {
    return Rooms() &&
           Write("guncel.mag", "MAG_PROJECT 1\nscript script.main guncel/main.magc\nsettings settings.game guncel/ayar.mag\n"
                               "room room.salon guncel/salon.mag\nroom room.kiler guncel/kiler.mag\nroom room.bahce guncel/bahce.mag\n"
                               "item item.bicak guncel/bicak.mag\nitem item.anahtar guncel/anahtar.mag\nitem item.mum guncel/mum.mag\n"
                               "character character.kisi guncel/kisi.mag\nquest quest.ilk guncel/ilk.mag\n"
                               "quest quest.yan guncel/yan.mag\ndialogue dialogue.kapi guncel/kapi.mag\n"
                               "sound sound.oda audio/room.wav\nsound sound.adim audio/step.wav\n"
                               "flag kapi_acik\nflag gizli\nvalue para\nvalue eski\n") &&
           Write("guncel/ayar.mag", "MAG_SETTINGS 1\nwalk_speed 180\nrun_speed 300\n") &&
           Write("guncel/ilk.mag", "MAG_QUEST 1\nid|0\ntitle|Ilk\nsteps|3\n") &&
           Write("guncel/kapi.mag", "MAG_DIALOGUE 1\nid|0\nspeaker|@character.kisi\nentry|a\nnode|a|end|Ne istersin?\n"
                                    "choice|a|al|Al|end|once|show|all|required\nchoice|a|git|Git|end|once|show|all|required\n") &&
           Write("guncel/main.magc",
                 "struct Yara { int derin; bool sargi; };\n"
                 "int sayi = 3;\nstring ad = \"Adsiz\";\nobject kutu;\nobject hedef;\nnumber oran = 1.5;\nint eski_sey = 5;\n"
                 "int dizi[4];\nYara yara;\nint girdi = 0;\nint nabiz = 0;\nint bitti_is = 0;\nstring tur = \"metin\";\n"
                 "event Nabiz() { nabiz = nabiz + 1; }\nevent Bitti() { }\nevent Sonra() { sayi = 99; }\n"
                 "event Girdi() { girdi = girdi + 1; }\nevent Vuruldu() { }\n"
                 "event Oyna() {\n    sayi = 42; ad = \"Kate\\\"n\"; kutu = Find(\"kutu\"); hedef = ROOM_BAHCE; oran = 2.25; eski_sey = 6;\n"
                 "    dizi[2] = 8; yara.derin = 4; yara.sargi = true; Cancel(bitti_is); After(5000, Sonra);\n"
                 "    On(PLAYER, ON_HURT, Vuruldu); Music(SOUND_ODA); Volume(AUDIO_MUSIC, 20);\n}\n"
                 "void Start() { Every(1000, Nabiz); bitti_is = Every(500, Bitti); AddItem(ITEM_BICAK, 1); Set(PLAYER, MAX_HEALTH, 100); Room(ROOM_SALON); }\n"
                 "void Game() { }\n");
}
// Yeni surum: her tablo yeniden siralandi, eklendi, cikarildi; hiz ve gorev adimi degisti.
static bool New(const char* kiler, const char* room_event) {
    static char script[4096];
    sprintf_s(script, sizeof(script),
              "struct Yara { int derin; bool sargi; int yeni; };\n"
              "int girdi = 0;\nint yeni_sayi = 11;\nint tur = 77;\nYara yara;\nint dizi[6];\nstring ad = \"Adsiz\";\nobject hedef;\n"
              "number oran = 1.5;\nobject kutu;\nint nabiz = 0;\nint sayi = 3;\n"
              "event Vuruldu() { }\nevent YeniIs() { }\nevent Sonra() { sayi = 99; }\nevent Girdi() { girdi = girdi + 1; }\n"
              "event Bitti() { }\nevent Nabiz() { nabiz = nabiz + 1; }\n%s"
              "void Start() { Every(1000, Nabiz); Every(500, Bitti); Every(3000, YeniIs); AddItem(ITEM_FENER, 1); AddItem(ITEM_BICAK, 1);\n"
              "    Set(GAME, YENI_BAYRAK, 1); Set(PLAYER, MAX_HEALTH, 150); Room(ROOM_SALON); }\n"
              "void Game() { }\n",
              room_event);
    return Rooms() && Write("guncel/kiler.mag", kiler) &&
           Write("guncel.mag", "MAG_PROJECT 1\nsettings settings.game guncel/ayar.mag\nscript script.main guncel/main.magc\n"
                               "sound sound.adim audio/step.wav\nsound sound.oda audio/room.wav\n"
                               "flag yeni_bayrak\nflag gizli\nflag kapi_acik\nvalue yeni_sayac\nvalue para\n"
                               "item item.fener guncel/fener.mag\nitem item.mum guncel/mum.mag\nitem item.anahtar guncel/anahtar.mag\n"
                               "item item.bicak guncel/bicak.mag\n"
                               "room room.bahce guncel/bahce.mag\nroom room.salon guncel/salon.mag\nroom room.kiler guncel/kiler.mag\n"
                               "character character.kisi guncel/kisi.mag\nquest quest.yeni guncel/yeni.mag\n"
                               "quest quest.yan guncel/yan.mag\nquest quest.ilk guncel/ilk.mag\ndialogue dialogue.kapi guncel/kapi.mag\n") &&
           Write("guncel/ayar.mag", "MAG_SETTINGS 1\nwalk_speed 200\nrun_speed 340\n") &&
           Write("guncel/ilk.mag", "MAG_QUEST 1\nid|0\ntitle|Ilk\nsteps|2\n") &&
           Write("guncel/kapi.mag", "MAG_DIALOGUE 1\nid|0\nspeaker|@character.kisi\nentry|a\nnode|a|end|Ne istersin simdi?\n"
                                    "choice|a|sor|Sor|end|once|show|all|required\nchoice|a|git|Git|end|once|show|all|required\n"
                                    "choice|a|al|Al|end|once|show|all|required\n") &&
           Write("guncel/main.magc", script);
}
static const char* kiler_ayni = "MAG_LAYOUT 1\nroom 640 360 222B32 60 100\nprop sandik 500 60 40 20 AA8866\nprop kutu 100 200 40 20 AA8866\n"
                                "area plaka 280 180 160 120 enter Girdi\n";
// Eski surumde oyuncunun durdugu yere dolap konmus.
static const char* kiler_dolu = "MAG_LAYOUT 1\nroom 640 360 222B32 60 100\nprop kutu 100 200 40 20 AA8866\nprop dolap 290 200 60 60 AA8866\n";
// Kaydi surum 4'e cevirir (tasinabilir metin yok) ve saglamayi yeniler.
static bool ToVersion4(const char* from, const char* to) {
    wchar_t a[1024], b[1024];
    FILE* f = NULL;
    if (!MagArchivePath(a, from) || !MagArchivePath(b, to) || _wfopen_s(&f, a, L"rb")) return false;
    _fseeki64(f, 0, SEEK_END);
    size_t size = (size_t)_ftelli64(f);
    rewind(f);
    u8* data = malloc(size);
    bool ok = data && fread(data, 1, size, f) == size;
    fclose(f);
    if (!ok) return false;
    MagArchiveHeader* h = (MagArchiveHeader*)data;
    size_t body = size - sizeof(*h) - 8 - (size_t)h->portable_bytes, header = MagArchiveHeaderBytes(4);
    h->version = 4;
    uint64_t hash = UINT64_C(14695981039346656037);
    MagTraceHash(&hash, data, header);
    MagTraceHash(&hash, data + sizeof(*h), body);
    ok = !_wfopen_s(&f, b, L"wb");
    if (ok) {
        ok = fwrite(data, 1, header, f) == header && fwrite(data + sizeof(*h), 1, body, f) == body && fwrite(&hash, 1, 8, f) == 8;
        fclose(f);
    }
    free(data);
    return ok;
}
int main(void) {
    int checks = 0;
    DWORD n = GetModuleFileNameW(NULL, data_root, 1000);
    wchar_t* slash = wcsrchr(data_root, L'\\');
    CHECK(n && slash);
    wcscpy_s(slash + 1, 16, L"data\\");
    wchar_t folder[1300];
    swprintf_s(folder, 1300, L"%lsguncel", data_root);
    CreateDirectoryW(folder, NULL);

    // 1. Eski surumde oyna.
    CHECK(Old() && Engine_Start(640, 360) && !Error()[0] && !MagScriptError()[0]);
    CHECK(Steps(5) && Here2("room.salon") && Owned("item.bicak") == 1);
    CHECK(Set(GAME, MagGameValueId("kapi_acik"), 1) && Set(GAME, MagGameValueId("para"), 35) && Set(GAME, MagGameValueId("eski"), 9));
    CHECK(AddItem(MagContentOrdinal("item.anahtar", MAG_CONTENT_ITEM), 2) && SpendItem(MagContentOrdinal("item.bicak", MAG_CONTENT_ITEM), 1));
    CHECK(StartQuest(0) && AdvanceQuest(0) && AdvanceQuest(0) && mag_narrative.quests[0].step == 2);
    CHECK(StartQuest(7) && AdvanceQuest(7) && AdvanceQuest(7) && Quest(7) == 2);
    CHECK(Talk(0));
    for (int i = 0; i < 20 && !TalkWaiting(); ++i) (void)TalkNext();
    CHECK(Choose("al"));
    for (int i = 0; i < 20 && Talking(); ++i) (void)TalkNext();
    CHECK(Room(MAG_ROOM_BASE - 1) && Steps(60) && Here2("room.kiler"));
    CHECK(MagScriptCall(MlFind(&mag_script_program, "Oyna")) && Set(PLAYER, WALK_SPEED, 260));
    CHECK(Place(PLAYER, 300, 210) && Steps(70) && Global("girdi") == 1 && Get(PLAYER, X) == 300);
    CHECK(mag_health == 100);
    mag_health = 60;
    own.total = 12345;
    own.object = Find("kutu");
    int nabiz = (int)Global("nabiz"), sonra = Job("Sonra"), once = Job("Nabiz");
    uint64_t ticks = mag_game_ticks;
    CHECK(nabiz >= 1 && sonra > 0 && Job("Bitti") == -1 && MagTrack(AUDIO_MUSIC));
    CHECK(SaveGame("ilerleme") && Pump());

    // 2. Ayni surumde yukleme birebir: gecmis de gelir.
    CHECK(Steps(30) && LoadGame("ilerleme") && Pump() && mag_game_ticks == ticks && Get(PLAYER, X) == 300 && ReplayLength() > 100);
    CHECK(!strstr(SaveStatus(), "ANOTHER GAME VERSION") && own.object == Find("kutu"));
    CHECK(ToVersion4("ilerleme", "eskibicim") && LoadGame("eskibicim") && Pump() && mag_game_ticks == ticks);

    // 3. Oyun guncellendi: ilerleme adlariyla gelir.
    CHECK(New(kiler_ayni, "") && Engine_Start(640, 360) && !Error()[0] && !MagScriptError()[0]);
    CHECK(Steps(5) && Here2("room.salon") && Named("para") == 0);
    int before = starts;
    CHECK(LoadGame("ilerleme") && Pump());
    CHECK(strstr(SaveStatus(), "ANOTHER GAME VERSION") && starts == before + 1);
    CHECK(Here2("room.kiler") && Get(PLAYER, X) == 300 && Get(PLAYER, Y) == 210);
    CHECK(Named("kapi_acik") == 1 && Named("gizli") == 0 && Named("para") == 35);
    CHECK(Named("yeni_bayrak") == 1 && Named("yeni_sayac") == 0); // yeni surumun Start degeri kalir
    CHECK(Owned("item.anahtar") == 2 && Owned("item.mum") == 0 && Owned("item.bicak") == 0 && Owned("item.fener") == 1);
    CHECK(Quest(0) == 1 && QuestStep(0) == 1 && Quest(7) == 2 && Quest(1) == 0); // 3 adimli gorev 2 adima indi: son adimda
    CHECK(RoomVisited(MAG_ROOM_BASE - 1) && RoomVisited(MAG_ROOM_BASE - 2) && !RoomVisited(MAG_ROOM_BASE));
    CHECK(Get(PLAYER, WALK_SPEED) == 260 && Get(PLAYER, RUN_SPEED) == 340); // oyunda kazanilan korunur, denge degisikligi gelir
    CHECK(mag_max_health == 150 && mag_health == 60 && mag_audio.target[AUDIO_MUSIC] == 200 && mag_audio.target[AUDIO_EFFECTS] == 1000);
    CHECK(MagTrack(AUDIO_MUSIC) && strstr(MagTrack(AUDIO_MUSIC)->file, "room.wav"));
    CHECK(Global("sayi") == 42 && !strcmp(GlobalText("ad"), "Kate\"n") && Global("oran") == 2250 && Global("dizi[2]") == 8);
    CHECK(Global("yara.derin") == 4 && Global("yara.sargi") == 1 && Global("yara.yeni") == 0 && Global("yeni_sayi") == 11);
    CHECK(Global("tur") == 77); // turu degisen degisken baslangic degerinde
    CHECK(Global("hedef") == MAG_ROOM_BASE && Global("kutu") == Find("kutu") && Find("kutu") >= 0);
    CHECK(Job("Nabiz") == once && Job("Sonra") == sonra && Job("YeniIs") == 180 && Job("Bitti") == -1);
    CHECK(mag_game_ticks == ticks && own.total == 12345 && own.object == -1);
    bool hurt = false;
    for (int i = 0; i < mag_binding_count; ++i)
        hurt = hurt || (mag_bindings[i].active && mag_bindings[i].object == PLAYER && mag_bindings[i].kind == ON_HURT &&
                        mag_bindings[i].script == MlFind(&mag_script_program, "Vuruldu") && mag_bindings[i].last == 60);
    CHECK(hurt);
    // Oynamaya devam: alana yeniden girilmis sayilmaz, zamanlayicilar isler, secenek kullanilmis durur.
    CHECK(Steps(80) && Global("girdi") == 1 && Global("nabiz") == nabiz + 1 && !Error()[0] && !MagScriptError()[0]);
    CHECK(Steps(sonra) && Global("sayi") == 99);
    CHECK(Talk(0));
    for (int i = 0; i < 20 && !TalkWaiting(); ++i) (void)TalkNext();
    CHECK(ChoiceAvailable("sor") && ChoiceAvailable("git") && !ChoiceAvailable("al"));
    for (int i = 0; i < 20 && Talking(); ++i) (void)(TalkWaiting() ? Choose("git") : TalkNext());
    // Gecmis bastan baslar ve calisir; yeni surumde kaydedilen oyun birebir acilir.
    i64 length = ReplayLength();
    CHECK(length > 0 && ReplaySeek(length / 2) && Pump() && ReplaySeek(length) && Pump());
    CHECK(SaveGame("yeni") && Pump() && LoadGame("yeni") && Pump() && !strstr(SaveStatus(), "ANOTHER GAME VERSION"));

    // 4. Kayitli yere esya konmus: en yakin serbest yer.
    CHECK(New(kiler_dolu, "") && Engine_Start(640, 360) && LoadGame("ilerleme") && Pump() && Here2("room.kiler"));
    f32 x = (f32)Get(PLAYER, X), y = (f32)Get(PLAYER, Y);
    CHECK(MagPlayerFree(x, y) && (x != 300 || y != 210) && fabsf(x - 300) <= 80 && fabsf(y - 210) <= 80 && Steps(30));

    // 5. Oda olayi yeni surumde hata veriyorsa yukleme olmaz, suren oyun aynen kalir.
    CHECK(New(kiler_ayni, "room KILER { int s = 0; int k = 5 / s; }\n") && Engine_Start(640, 360) && Steps(40));
    CHECK(Set(GAME, MagGameValueId("para"), 3) && Steps(3));
    ticks = mag_game_ticks;
    CHECK(LoadGame("ilerleme") && !Pump() && strstr(MagSaveError(), "ROOM EVENT FAILS"));
    CHECK(Here2("room.salon") && Named("para") == 3 && mag_game_ticks == ticks && !MagScriptError()[0] && Steps(30));

    // 6. Kaydin odasi yeni surumde yok: oyunun baslangic odasi, ilerleme durur.
    CHECK(New(kiler_ayni, "") &&
          Write("guncel.mag", "MAG_PROJECT 1\nsettings settings.game guncel/ayar.mag\nscript script.main guncel/main.magc\n"
                              "flag yeni_bayrak\nflag kapi_acik\nvalue para\nitem item.fener guncel/fener.mag\n"
                              "item item.bicak guncel/bicak.mag\nroom room.bahce guncel/bahce.mag\nroom room.salon guncel/salon.mag\n"
                              "character character.kisi guncel/kisi.mag\nquest quest.ilk guncel/ilk.mag\n"
                              "dialogue dialogue.kapi guncel/kapi.mag\n"));
    CHECK(Engine_Start(640, 360) && !Error()[0] && LoadGame("ilerleme") && Pump());
    CHECK(Here2("room.salon") && Get(PLAYER, X) == 60 && Named("para") == 35 && Named("kapi_acik") == 1 && Steps(30) && !Error()[0]);

    // 7. Adlari tasimayan eski bicim (surum 4) degisen icerikte acik hatayla reddedilir; oyun surer.
    CHECK(LoadGame("eskibicim") && !Pump() && strstr(MagSaveError(), "DOES NOT MATCH") && Named("para") == 35 && Steps(5));
    // 8. Baska oyunun kaydi acilmaz.
    CHECK(SaveIdentity("baska-oyun") && LoadGame("ilerleme") && !Pump() && strstr(MagSaveError(), "ANOTHER GAME") && Named("para") == 35);
    size_t bytes = 0;
    char* text = MagPortableWrite(&bytes);
    CHECK(text && bytes == strlen(text) && !strncmp(text, "MAGSAVE 1\n", 10));
    free(text);
    printf("PASS save update: %d checks, portable text %u bytes\n", checks, (unsigned)bytes);
    return 0;
}
