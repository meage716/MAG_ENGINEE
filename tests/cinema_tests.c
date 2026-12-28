// Eksikler 8: ara sahne oynaticisi. Ayristirici ve hata satirlari, anahtar kareler (her ozellik ayri), paralaks, sahnenin
// herhangi bir ani saf cizim; isaretler, alt yazi, bekleme, secim ve dal; atlanan sahne izlenen sahneyle ayni duruma varir;
// kayit, geri sarma, oda kaydi (once), son oda, olay ve ekran; odanin ustunde oynayan sahnede kamera ve yuruyen oyuncular;
// saydam cizimde yazilim ve GPU ayni kare.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagSaveError(),mag_cinema_error);return 1;}}while(0)
static u32 pixels[960 * 540], other[960 * 540];
static GameOffscreenBuffer buffer = {pixels, 960, 540, 960 * 4};
static wchar_t folder[1100], manifest[1200];
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Steps(int n, char key) { // key ilk adimda basilir; buyuk harf: basili tutulur
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        in.focused = true;
        in.e.is_down = (key == 'e' && !i) || key == 'E', in.e.pressed = in.e.is_down && !i;
        in.space.is_down = in.space.pressed = key == 's' && !i;
        in.down.is_down = in.down.pressed = key == 'v' && !i;
        in.p.is_down = in.p.pressed = key == 'p' && !i;
        in.right.is_down = key == 'R', in.right.pressed = key == 'R' && !i;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool Until(int ms) { // sahne saati ms'e gelene kadar
    for (int i = 0; i < 20000 && CinemaActive() && CinemaTime() < ms; ++i)
        if (!Steps(1, 0)) return false;
    return CinemaActive();
}
static bool Ends(void) {
    for (int i = 0; i < 20000 && CinemaActive(); ++i)
        if (!Steps(1, 0)) return false;
    return !CinemaActive();
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static bool Picture(const wchar_t* path, int w, int h, u32 a, u32 b, u32 hole) { // damali resim; hole: ortadaki daire bu renk (0 saydam)
    u32* px = calloc((size_t)w * h, 4);
    if (!px) return false;
    for (int i = 0; i < w * h; ++i) {
        int x = i % w, y = i / w, dx = x - w / 2, dy = y - h / 2;
        px[i] = (x / 16 + y / 16) & 1 ? a : b;
        if (dx * dx + dy * dy < w * h / 16) px[i] = hole;
    }
    bool ok = AseSavePng(path, px, w, h);
    free(px);
    return ok;
}
static i64 Value_(const char* name) {
    return MagValue(MagGameValueId(name) - MAG_STATE_LIMIT);
}
static int RoomOf(const char* ref) {
    return MAG_ROOM_BASE - MagContentOrdinal(ref, MAG_CONTENT_ROOM);
}
static bool Shot(const wchar_t* file) {
    return Engine_Draw(&buffer) && AseSavePng(file, pixels, 960, 540);
}
typedef struct { // sahneden sonra oyunun hali
    f32 x, y, npc_x, npc_y, camera_x, camera_y, zoom;
    int direction, npc_direction, room, hidden, item;
    i64 score, seen, events;
    bool flag, cutscene, follow;
} Outcome;
static Outcome Look(void) {
    Outcome a = {0};
    int npc = Find("npc"), box = Find("kutu");
    a.x = Get(PLAYER, X), a.y = Get(PLAYER, Y), a.camera_x = mag_camera_x, a.camera_y = mag_camera_y, a.zoom = mag_camera_zoom_now;
    a.direction = mag_direction, a.room = Here(), a.score = Value_("puan"), a.seen = Value_("gorulen"), a.events = Value_("olay");
    a.flag = MagFlag(MagGameValueId("kapi")), a.cutscene = mag_cutscene, a.follow = mag_camera_follow;
    a.item = ItemCount(0);
    if (npc != -1) a.npc_x = Get(npc, X), a.npc_y = Get(npc, Y), a.npc_direction = (int)MagGetFacing(npc);
    if (box != -1) a.hidden = Get(box, VISIBLE) == 0;
    return a;
}
static MagCinemaDef parsed;
static const char* Reject(const char* body) { // hatali dosya: hata yazisi
    static char text[4096];
    snprintf(text, sizeof(text), "MAG_CINEMA 1\n%s", body);
    return MagCinemaParse(text, &parsed) ? "" : parsed.error;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-cinema-%lu", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    // Icerik: iki oda, resim, karakter, konusma, esya, sesler, uc ara sahne.
    swprintf_s(path, 1300, L"%ls\\gok.png", folder);
    CHECK(Picture(path, 480, 270, 0xFF203050u, 0xFF304060u, 0xFFE0D090u) && EdImportImage(path, "gok") >= 0);
    swprintf_s(path, 1300, L"%ls\\bina.png", folder);
    CHECK(Picture(path, 128, 192, 0xFF604030u, 0xFF503020u, 0) && EdImportImage(path, "bina") >= 0);
    CHECK(EdAddGameName("puan", false) && EdAddGameName("gorulen", false) && EdAddGameName("olay", false) && EdAddGameName("kapi", true));
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.kate", "characters/kate.mag", "MAG_CHARACTER 1\nname|Kate\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.anahtar", "items/anahtar.mag", "MAG_ITEM 1\nname Anahtar\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.soz", "story/soz.mag",
                            "MAG_DIALOGUE 1\nid|0\nspeaker|@character.kate\nentry|a\nnode|a|end|Kim o?\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.cati", "rooms/cati.mag",
                            "MAG_LAYOUT 1\nroom 1600 900 202830 200 300\n", NULL) >= 0);
    CHECK(WriteFile_("rooms/start.mag", "MAG_LAYOUT 1\nroom 1800 900 202830 300 400\nprop npc 600 400 40 30 CC8844\n"
                                        "prop kutu 900 500 40 30 888888\narea alan 700 380 200 200\non alan enter Girdi\n"));
    CHECK(WriteFile_("main.magc", "event Start() { Room(ROOM_START); Follow(CAMERA, PLAYER, 0); }\nevent Game() { PlayerControl(); }\n"
                                  "event Girdi() { Add(GAME, GORULEN, 1); }\nevent Kapandi() { Set(GAME, OLAY, Get(GAME, OLAY) * 10 + 1); }\n"
                                  "event Bitti() { Set(GAME, OLAY, Get(GAME, OLAY) * 10 + 2); }\nevent Bekle() { Cinema(\"@cinema.oda\"); wait until !CinemaActive(); "
                                  "Set(GAME, PUAN, 77); }\n"));
    // 1) Ayristirici: hatalar satiriyla.
    CHECK(strstr(Reject("layer a image gok\n"), "line 2") && strstr(Reject("layer a color 000000\nlayer a color 000000\n"), "twice"));
    CHECK(strstr(Reject("key yok 0 x=1\n"), "line 2: key: unknown layer") && strstr(Reject("layer camera color 000000\n"), "line 2"));
    CHECK(strstr(Reject("cue 0 jump yok\n"), "no mark") && strstr(Reject("cue 0 choice s \"Git\" yok\n"), "no mark"));
    CHECK(strstr(Reject("cue 0 say s 100 -\n"), "say ID") && strstr(Reject("cue 0 say s 1 - A\ncue 5 say s 1 - B\n"), "twice"));
    CHECK(strstr(Reject("length 1000\nloop 1000\n"), "loop") && strstr(Reject("cue 5 dans\n"), "cue") && strstr(Reject("renk 5\n"), "unknown record"));
    CHECK(strstr(Reject("layer a color 000000\nkey a 0 alpha=120\n"), "alpha") && strstr(Reject("cue 0 room @room.x 5\n"), "room"));
    CHECK(!MagCinemaParse("title x\n", &parsed) && strstr(parsed.error, "MAG_CINEMA 1"));
    // Anahtarlar karisik sirada: katmana ve zamana gore; ayni an birlesir; ozellikler birbirinden bagimsiz.
    CHECK(!*Reject("layer a color FF0000\nlayer b color 00FF00\nkey b 500 x=10\nkey a 1000 x=200 ease=linear\nkey a 0 x=100\nkey a 0 alpha=50\n"
                   "key a 500 alpha=100 ease=linear\ncue 900 mark son\ncue 100 mark ilk\n"));
    CHECK(parsed.key_count == 4 && parsed.keys[0].layer == 0 && parsed.keys[0].t == 0 && parsed.keys[0].mask == ((1 << MAG_CP_X) | (1 << MAG_CP_ALPHA)));
    CHECK(!strcmp(parsed.cues[0].id, "ilk") && MagCineAt(&parsed, 0, MAG_CP_X, 500, 0) == 150 && MagCineAt(&parsed, 0, MAG_CP_ALPHA, 250, 0) == 75);
    CHECK(MagCineAt(&parsed, 0, MAG_CP_ALPHA, 5000, 0) == 100 && MagCineAt(&parsed, 1, MAG_CP_X, 0, 0) == 10 && MagCineAt(&parsed, 1, MAG_CP_Y, 0, 270) == 270);
    CHECK(MagCineEase(MAG_CE_HOLD, 0.9f) == 0 && MagCineEase(MAG_CE_INOUT, 0.5f) == 0.5f && MagCineEase(MAG_CE_IN, 0.5f) == 0.25f);
    // 2) Orten sahne: paralaks, doseme, yazi, isaretler, secim.
    static const char* giris =
        "MAG_CINEMA 1\ntitle Çatılar\nsize 960 540\nlength 8000\nback 05070A\nbars 36\nskip hold\n"
        "layer gok image @image.gok\noption gok depth=20\nkey gok 0 scale=220\n"
        "layer bina image @image.bina\noption bina depth=100 tile=x\nkey bina 0 y=420\n"
        "layer baslik text LONDRA, 1878\noption baslik size=150 color=F1EFE8\nkey baslik 0 y=120 alpha=0\nkey baslik 1000 alpha=100 ease=linear\n"
        "layer perde color 000000\nkey perde 0 alpha=100\nkey perde 600 alpha=0 ease=linear\n"
        "key camera 0 x=480 zoom=100\nkey camera 4000 x=780 zoom=120 ease=linear\n"
        "cue 500 value puan add 5\ncue 1500 say s1 1500 @character.kate Pencerenin {b}altında{/b} biri var.\ncue 2000 shake 500 8\n"
        "cue 2500 flag kapi 1\ncue 2600 give @item.anahtar 2\ncue 3500 event Kapandi\ncue 3600 say s2 400 - Ne yapacaksın?\n"
        "cue 4000 choice soru \"Dinle\" dinle \"Kaç\" kac\n"
        "cue 4500 mark dinle\ncue 4600 value puan add 100\ncue 5500 jump son\n"
        "cue 5600 mark kac\ncue 5700 value puan add 1000\ncue 7000 mark son\ncue 7100 event Bitti\nend room @room.cati 700 500\n";
    CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.giris", "cinemas/giris.mag", giris, NULL) >= 0);
    // Odanin ustunde: kamera gezer, oyuncu ve npc yurur, kutu gizlenir.
    static const char* oda =
        "MAG_CINEMA 1\nlength 3000\ncover false\nbars 40\nskip tap\nkey camera 0 zoom=100\nkey camera 1500 x=1300 y=500 zoom=150\nkey camera 3000 on=npc zoom=100\n"
        "cue 200 move player 800 480 1200\ncue 300 move npc 500 600 1000 run\ncue 1600 face player up\ncue 1700 hide kutu\ncue 1800 say a 600 @character.kate Oradan.\n"
        "cue 2000 value puan set 9\nend event Bitti\n";
    CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.oda", "cinemas/oda.mag", oda, NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.bekle", "cinemas/bekle.mag",
                            "MAG_CINEMA 1\nlength 1000\ncue 100 wait\ncue 200 say uzun 0 @character.kate Tuşa bas.\ncue 300 talk @dialogue.soz\n"
                            "cue 400 value puan set 3\nend cinema @cinema.dongu\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.dongu", "cinemas/dongu.mag",
                            "MAG_CINEMA 1\nlength 1000\nloop 500\ncue 600 value puan add 1\nskip off\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.geri", "cinemas/geri.mag",
                            "MAG_CINEMA 1\nlength 1000\ncue 100 mark bas\ncue 200 value puan add 1\ncue 300 jump bas\ncue 400 value olay set 4\n", NULL) >= 0);
    static MagProjectReport report;
    bool good = EdOpenProject(manifest);
    CHECK(good);
    int start = EdFindAsset("@room.start");
    CHECK(start >= 0 && EdOpenRoom(start) && EdPlay(960, 540) && Steps(5, 0));
    CHECK(!CinemaActive() && !CinemaSkip() && CinemaTime() == 0 && !Cinema("@cinema.yok") && strstr(mag_cinema_error, "unknown"));
    // 3) Izle: oyuncu kilitli, dunya durur, paralaks (gok az, bina cok kayar), alt yazi, secim.
    CHECK(Cinema("@cinema.giris") && !Cinema("@cinema.oda") && CinemaActive());
    f32 stand = Get(PLAYER, X);
    CHECK(Steps(30, 'R') && Get(PLAYER, X) == stand && Value_("puan") == 0 && Until(600) && Value_("puan") == 5);
    {
        const MagCinemaDef* d = MagCinemaNow();
        MagCineSpot a, b, c, e;
        CHECK(MagCineSpotAt(d, 0, 0, 0, 0, 960, 540, 0, 0, &a) && MagCineSpotAt(d, 0, 4000, 0, 0, 960, 540, 0, 0, &b));
        CHECK(MagCineSpotAt(d, 1, 0, 0, 0, 960, 540, 0, 0, &c) && MagCineSpotAt(d, 1, 4000, 0, 0, 960, 540, 0, 0, &e));
        CHECK(a.x == 480 && b.x < a.x - 55 && b.x > a.x - 70 && fabsf((c.x - e.x) - 360) < 1 && e.scale > 1.19f && b.scale < 2.2f * 1.05f);
        CHECK(MagCineSpotAt(d, 2, 1000, 0, 0, 960, 540, 0, 0, &a) && MagCineSpotAt(d, 2, 4000, 0, 0, 960, 540, 0, 0, &b) && a.x == b.x && b.scale == 1);
    }
    CHECK(Until(2200) && mag_cinema.say == 2 && mag_cinema.shake == 8 && Shot(L"build\\cinema-watch.png"));
    CHECK(Until(3200) && !mag_cinema.say && MagFlag(MagGameValueId("kapi")) && ItemCount(0) == 2 && Value_("olay") == 0);
    for (int i = 0; i < 400 && mag_cinema.wait != MAG_CC_CHOICE; ++i) CHECK(Steps(1, 0));
    CHECK(mag_cinema.wait == MAG_CC_CHOICE && Value_("olay") == 1 && !CinemaSkip());
    int held = CinemaTime();
    CHECK(Steps(60, 0) && CinemaTime() == held && Shot(L"build\\cinema-choice.png"));
    // Kayit secimin ortasinda: yukleyince ayni yerde bekler; iki dal da oynanir.
    CHECK(SaveGame("secim") && Pump());
    CHECK(Steps(1, 'e') && Until(4700) && Value_("puan") == 105 && Until(7050) && Value_("puan") == 105);
    CHECK(Ends());
    CHECK(Here() == RoomOf("@room.cati") && Value_("olay") == 12 && Value_("puan") == 105 && !mag_cutscene);
    Outcome watched = Look();
    CHECK(fabsf(Get(PLAYER, X) + 15 - 700) < 0.6f && fabsf(Get(PLAYER, Y) + 40 - 500) < 0.6f);
    CHECK(LoadGame("secim") && Pump() && CinemaActive() && mag_cinema.wait == MAG_CC_CHOICE && Value_("puan") == 5);
    CHECK(Steps(1, 'v') && mag_cinema.choice == 1 && Steps(1, 's') && Ends() && Value_("puan") == 1005 && Value_("olay") == 12);
    // 4) Atla: basili tut (kisa basis atlamaz); secimde durur; sonuc izlenenle ayni.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(5, 0) && Cinema("@cinema.giris") && Steps(3, 0) && Steps(20, 'E') && Steps(1, 0) && CinemaTime() < 600);
    CHECK(Steps(60, 'E') && mag_cinema.wait == MAG_CC_CHOICE && Value_("puan") == 5 && ItemCount(0) == 2 && Value_("olay") == 1);
    CHECK(mag_cinema.say && Steps(1, 0) && Steps(1, 'e') && Steps(1, 0) && CinemaSkip() && Ends());
    Outcome skipped = Look();
    CHECK(!memcmp(&watched, &skipped, sizeof(Outcome)));
    // 5) Odanin ustunde: yuruyen oyuncular, kamera, tetikler sahne bitince; izle ve atla ayni sonuc.
    Outcome room[2];
    for (int pass = 0; pass < 2; ++pass) {
        EdStop();
        CHECK(EdPlay(960, 540) && Steps(5, 0) && Cinema("@cinema.oda"));
        if (!pass) {
            CHECK(Until(800) && Get(PLAYER, X) > 420 && Get(PLAYER, X) < 760 && mag_direction == 2 && MagCineWalks(PLAYER, NULL));
            CHECK(MagCineWalks(Find("npc"), NULL) && MagGetFacing(Find("npc")) == FACE_DOWN && Value_("gorulen") == 0);
            CHECK(Until(1450) && mag_camera_zoom_now > 1.45f && Shot(L"build\\cinema-room.png"));
            CHECK(fabsf(mag_camera_x + MagViewWorldW() * 0.5f - 1300) < 12);
        } else
            CHECK(Steps(3, 0) && Steps(1, 's'));
        CHECK(Ends() && Steps(3, 0));
        room[pass] = Look();
        CHECK(room[pass].hidden && room[pass].direction == 3 && room[pass].score == 9 && room[pass].events == 2 && room[pass].seen == 1);
        CHECK(fabsf(room[pass].npc_x + 20 - 500) < 0.6f && room[pass].follow && room[pass].zoom == 1 && !room[pass].cutscene);
    }
    CHECK(!memcmp(&room[0], &room[1], sizeof(Outcome)));
    // Betikte bekleme: olay sahneyi baslatir ve biterken surer.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(5, 0));
    MagKitFire("Bekle");
    CHECK(CinemaActive() && Until(1000) && Value_("puan") == 0 && Steps(1, 's') && Steps(3, 0) && !CinemaActive() && Value_("puan") == 77);
    // 6) Tusa bekleme, suresiz alt yazi, konusma; sonraki sahne ve dongu; duraklatma sahneyi durdurur.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(5, 0) && Cinema("@cinema.bekle") && Steps(60, 0) && mag_cinema.wait == MAG_CC_WAIT && CinemaTime() <= 120);
    CHECK(Steps(1, 'e') && Steps(20, 0) && mag_cinema.wait == MAG_CC_SAY && mag_cinema.say && Steps(1, 's') && !mag_cinema.say && Steps(20, 0));
    CHECK(TalkActive() && mag_cinema.wait == MAG_CC_TALK && Steps(30, 0) && CinemaTime() <= 320 && Shot(L"build\\cinema-talk.png"));
    CHECK(Steps(1, 'e') && Steps(1, 0) && Steps(1, 'e') && !TalkActive() && Until(990) && Value_("puan") == 3);
    CHECK(Steps(10, 0) && CinemaActive() && !strcmp(mag_project.entries[mag_cinema.asset - 1].id, "cinema.dongu"));
    CHECK(Steps(60 * 5, 0) && CinemaActive() && Value_("puan") > 6 && Steps(80, 'E') && CinemaActive() && CinemaSkip() && !CinemaActive());
    CHECK(MagSetValue(MagGameValueId("puan") - MAG_STATE_LIMIT, 0) && Cinema("@cinema.geri") && Steps(60, 0) && Value_("puan") > 3 && Value_("puan") < 7 && CinemaSkip() && !CinemaActive() && Value_("olay") == 4);
    // 7) Geri sarma: sahnenin ortasina don; ayni tuslarla ayni sonuc.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(5, 0) && Cinema("@cinema.giris") && Until(1000));
    uint64_t middle = Engine_Tick();
    CHECK(Until(3000) && Value_("puan") == 5 && MagFlag(MagGameValueId("kapi")));
    i64 last = (i64)Engine_Tick();
    MagTrace first = MagCaptureTrace(), again;
    CHECK(ReplaySeek((i64)middle) && Pump());
    CHECK(CinemaActive() && CinemaTime() >= 960 && CinemaTime() <= 1040 && !MagFlag(MagGameValueId("kapi")));
    CHECK(ReplaySeek(last) && Pump());
    again = MagCaptureTrace();
    CHECK(MagTraceDigest(&first) == MagTraceDigest(&again) && CinemaTime() >= 3000);
    // 8) Oda kaydi: girince oynar, once bir kez; kayittan sonra da hatirlanir.
    EdStop();
    CHECK(WriteFile_("rooms/cati.mag", "MAG_LAYOUT 1\nroom 1600 900 202830 200 300\ncinema @cinema.oda once\n"));
    MagDataSession(false);
    CHECK(EdPlay(960, 540) && Steps(5, 0) && Room(RoomOf("@room.cati")) && Steps(3, 0) && CinemaActive() && mag_cinema.seen_count == 1 && CinemaSkip() && Steps(3, 0));
    CHECK(!CinemaActive() && Room(RoomOf("@room.start")) && Steps(3, 0) && Room(RoomOf("@room.cati")) && Steps(3, 0) && !CinemaActive() && !MagRoomError()[0]);
    // 8b) Ortadan baslatma (editorun "Oyunda buradan izle"si): oynayarak varilan anla ayni yer.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(2, 0) && Cinema("@cinema.giris") && Until(700));
    {
        const MagCinemaState seen = mag_cinema;
        const int ms = MagCineMs(), asset = mag_cinema.asset - 1;
        EdStop();
        CHECK(EdPlay(960, 540) && Steps(2, 0) && MagCinemaFrom(asset, ms) && Steps(1, 0));
        CHECK(abs(mag_cinema.tick - seen.tick) <= 2 && mag_cinema.next == seen.next && !mag_cinema.skipping);
        const int began = mag_cinema.tick;
        CHECK(Steps(10, 0) && mag_cinema.tick == began + 10);
    }
    // 9) Saydam cizim: yazilim ve GPU ayni; dikdortgen, iki yazi, gorsel, donen ve kuculen gorsel.
    EdStop();
    CHECK(EdPlay(960, 540) && Steps(2, 0) && MagGpuInit(NULL, 960, 540, true));
    {
        int image = MagLoadImage("@image.bina");
        MagFrameBegin();
        (void)MagFrameClear(0x406080);
        MagFrameOpacity(0.5f);
        Rect(20.4f, 20.6f, 200, 90, 0xFF2010);
        MagDrawImageScaled(image, 0, 0, 128, 192, 260, 20, 1, 1);
        MagDrawImageTransformed(image, 0, 0, 128, 192, 64, 96, 520, 130, 25, 1.2f, 1.2f, false);
        mag_image_area = true;
        MagDrawImageScaled(image, 0, 0, 128, 192, 700, 20, 0.6f, 0.6f);
        mag_image_area = false;
        MagFontText(0, 20, 300, 0xFFFFFF, "SAYDAM YAZI", 2);
        MagFrameOpacity(0.25f);
        Rect(0, 280, 400, 60, 0x00FF00);
        MagFrameOpacity(0);
        Rect(0, 0, 960, 540, 0xFFFFFF); // gorunmez: listeye girmez
        mag_frame.recording = false;
        CHECK(mag_frame.count == 7);
        MagFrameRaster(&buffer);
        CHECK(MagGpuReadback(other));
        int bad = 0, worst = 0;
        for (int i = 0; i < 960 * 540; ++i) {
            int m = 0;
            for (int s = 0; s < 24; s += 8) {
                int d = abs((int)(pixels[i] >> s & 255) - (int)(other[i] >> s & 255));
                if (d > m) m = d;
            }
            bad += m > 8;
            if (m > worst) worst = m;
        }
        u32 p = pixels[60 * 960 + 100];
        fprintf(stderr, "opacity: %d of %d pixels differ, worst %d, half red over blue %06X\n", bad, 960 * 540, worst, p & 0xFFFFFF);
        CHECK(bad < 960 * 540 / 200 && abs((int)(p >> 16 & 255) - 0x9F) < 4 && abs((int)(p & 255) - 0x48) < 4);
        // Butun bir sahne karesi iki cizicide ayni.
        CHECK(Cinema("@cinema.giris") && Until(700) && Engine_Draw(&buffer) && MagGpuReadback(other));
        bad = 0;
        for (int i = 0; i < 960 * 540; ++i)
            for (int s = 0; s < 24; s += 8)
                if (abs((int)(pixels[i] >> s & 255) - (int)(other[i] >> s & 255)) > 8) {
                    ++bad;
                    break;
                }
        fprintf(stderr, "scene frame: %d pixels differ\n", bad);
        for (int i = 0; i < 960 * 540; ++i) {
            int m = 0;
            for (int s = 0; s < 24; s += 8) m |= abs((int)(pixels[i] >> s & 255) - (int)(other[i] >> s & 255)) > 8;
            other[i] = m ? 0xFFFF0000u : (pixels[i] >> 1 & 0x7F7F7F) | 0xFF000000u;
        }
        (void)AseSavePng(L"build\\cinema-diff.png", other, 960, 540);
        CHECK(bad < 960 * 540 / 100);
        MagGpuShutdown();
    }
    EdStop();
    (void)report;
    printf("PASS: %d checks; cutscene player: parser, independent keys, parallax, captions, choice, skip equals watching, room scenes with camera and walking actors, waits, talk, loop, save, rewind, room record, opacity on both renderers.\n", checks);
    return 0;
}
