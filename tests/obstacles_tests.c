// Eksikler 4: gecis ve engel. Alcak engel (bolme duvari, nesne, karo) yuruyeni durdurur, atilan ustunden gecer; otesine
// sigmayan atilma engelde durur (oyuncu icinde kalmaz). Cukur: dusme, hasar, olay, son guvenli yere donus; atilirken
// dusulmez. Dusman karo ve bolme duvarindan gecemez, duvarin arkasini gormez; JUMP ile alcak engeli ve cukuru atlar. Kacan
// dusman duraklara kosar, son durakta done olayi. Kirilabilir nesne: vurus, HitLine, Damage; olaylar, keep, tasinabilir
// kayit. Geri sarma ve kayit ayni duruma getirir. Hatali kayitlar reddedilir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Steps(int n, char key) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        if (key == 'd') in.d.is_down = true;
        if (key == 'a') in.a.is_down = true;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool Dash(char key, int steps) {
    GameInput in = {0};
    if (key == 'd') in.d.is_down = true;
    if (key == 'a') in.a.is_down = true;
    in.space.pressed = true;
    in.space.is_down = true;
    return Engine_Step(&in) && Steps(steps, 0);
}
static bool Value(const char* name) {
    return Get(GAME, MagGameValueId(name)) != 0;
}
static bool Refresh(void) { // atilma bekleme ve dayaniklilik testte engel olmasin
    Set(PLAYER, STAMINA, 100);
    mag_dodge_cooldown = 0;
    return true;
}
static const MagProp* PropOf(const char* name) {
    return &mag_props[MagObjectIndex(Find(name))];
}
static bool FeetIn(const MagProp* p) {
    f32 h = mag_player.height;
    return Overlap(mag_player.x, mag_player.y + h * 0.8f, mag_player.width, h * 0.2f, p->x, p->y, p->w, p->d);
}
static bool GoRoom(const char* room) { // odaya gec, gecis bitsin
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(room, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Steps(1, 0)) return false;
    return Steps(2, 0) && !MagRoomError()[0];
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-obstacles-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("dustu", true) && EdAddGameName("kirildi", true) && EdAddGameName("vuruldu", true) &&
          EdAddGameName("kacti", true));
    {
        static u32 px[64 * 16];
        for (int i = 0; i < 64 * 16; ++i) px[i] = 0xFF000000u | (u32)(i % 64 / 16 * 0x404040 + 0x202020);
        swprintf_s(png, 1200, L"%ls\\karo.png", folder);
        CHECK(AseSavePng(png, px, 64, 16) && EdImportImage(png, "karo") >= 0 && EdImportImage(png, "kirik") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.engel", "tilesets/engel.mag",
                            "MAG_TILESET 1\nimage @image.karo\ncell 16 16\nsize 40 40\nlow 1\npit 2\nsolid 3\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.hirsiz", "templates/hirsiz.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 500\nspeed 220\njump 160\n", NULL) >= 0);
    // Oda B: boydan boya alcak bolme duvari. Atlayan hirsiz duvarin otesindeki duraga kacar.
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.kacis", "rooms/kacis.mag",
                            "MAG_LAYOUT 1\nwalls\nroom 1200 700 222B32 150 300\npartition 600 0 600 700 low\n"
                            "spawn hirsiz 400 300 @template.hirsiz\n"
                            "flee hirsiz 180 500 200 900 200 1000 550 done Kacti\n",
                            NULL) >= 0);
    // Oda C: karolu oda; 10. sutunda alcak, 16. sutunda cukur, 22. sutunda gecilmez karo.
    {
        static char map[32768];
        int at = sprintf_s(map, sizeof(map), "MAG_TILEMAP 1\ntileset @tileset.engel\ngrid 30 18\nlayer zemin\n");
        for (int r = 0; r < 18; ++r) {
            at += sprintf_s(map + at, sizeof(map) - at, "row %d", r);
            for (int c = 0; c < 30; ++c)
                at += sprintf_s(map + at, sizeof(map) - at, " %s", c == 10 ? "1" : c == 16 ? "2" : c == 22 ? "3" : "0");
            at += sprintf_s(map + at, sizeof(map) - at, "\n");
        }
        CHECK(WriteFile_("tilemaps/karolu.mag", map));
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.karolu", "rooms/karolu.mag",
                            "MAG_LAYOUT 1\nroom 1200 720 222B32 250 300\ntiles tilemaps/karolu.mag\n", NULL) >= 0);
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    const char* start = "MAG_LAYOUT 1\nwalls\nroom 1600 1000 222B32 200 420\n"
                        "partition 400 200 400 560 low\npartition 1300 100 1300 800\n"
                        "prop masa 700 440 60 40 AA8855\nset masa low 1\nprop genis 900 440 300 40 AA8855\nset genis low 1\n"
                        "area cukur 700 640 120 120\npit cukur damage 15 fall Dustu\narea yarik 1000 640 60 120\npit yarik\n"
                        "prop sandik 300 740 50 30 AA8855\non sandik death Kirildi\non sandik hurt Vuruldu\n"
                        "break sandik 60 effect sparks keep\nprop kasa 500 840 50 30 AA8855\nbreak kasa 5\n"
                        "prop vazo 300 900 30 20 AA8855\nbreak vazo 5 broken @image.kirik\n";
    CHECK(WriteFile_(ed.project.entries[room].file, start));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); Fight(); }\n"
                     "event Dustu() { Set(GAME, DUSTU, 1); }\nevent Kirildi() { Set(GAME, KIRILDI, 1); }\n"
                     "event Vuruldu() { Set(GAME, VURULDU, 1); }\nevent Kacti() { Set(GAME, KACTI, 1); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && !Error()[0]);
    CHECK(mag_pit_count == 2 && mag_break_count == 3 && Get(Find("masa"), LOW) == 1 && Get(Find("sandik"), LOW) == 0);
    // 1) Alcak bolme duvari: yuruyen durur, atilan gecer.
    CHECK(Steps(120, 'd'));
    f32 stop = mag_player.x;
    CHECK(stop + mag_player.width <= 400 && stop + mag_player.width > 370 && Steps(20, 'd') && mag_player.x == stop);
    CHECK(Refresh() && Dash('d', 14) && mag_player.x > 400);
    CHECK(!MagLowRect(mag_player.x, mag_player.y + 32, 30, 8) && !mag_ground.air);
    // 2) Alcak nesne: ustunden; genis olaninda durur (icinde kalmaz).
    CHECK(Steps(120, 'd') && mag_player.x == 670);
    CHECK(Refresh() && Dash('d', 14) && mag_player.x >= 760 && !FeetIn(PropOf("masa")));
    CHECK(Steps(120, 'd') && mag_player.x == 870);
    CHECK(Refresh() && Dash('d', 14) && mag_player.x == 870); // 300 piksellik masa atlanamaz: duvar gibi
    // Engelin icinde bitecek atilma uzar: engele 60 piksel kala atil (108 piksel yetmez).
    CHECK(Place(PLAYER, 610, 420) && Steps(1, 0) && Refresh() && Dash('d', 20) && mag_player.x >= 760);
    // Oyuncu alcak engelin ustunden bakar ve vurur; gecilmez duvar keser.
    CHECK(MagCombatClear(650, 460, 800, 460, -1) && MagCombatClear(380, 400, 430, 400, -1));
    CHECK(!MagCombatClear(1280, 400, 1330, 400, -1));
    // 3) Cukur: dusme, olay, hasar, geri donus.
    CHECK(Place(PLAYER, 640, 660) && Steps(5, 0) && Get(PLAYER, HEALTH) == 100);
    bool fell = false;
    f32 shrink = 1;
    for (int i = 0; i < 90; ++i) {
        CHECK(Steps(1, 'd'));
        if (mag_ground.fall > 0) fell = true, shrink = fminf(shrink, MagFallShrink());
        if (fell && mag_ground.fall == 0) break;
    }
    CHECK(fell && shrink < 0.2f && Value("dustu") && Get(PLAYER, HEALTH) == 85);
    CHECK(mag_player.x + mag_player.width <= 700 && !MagPitAt(mag_player.x + 15, mag_player.y + 36) && mag_ground.lock > 0);
    CHECK(Steps(60, 0) && mag_ground.fall == 0 && Get(PLAYER, HEALTH) == 85); // bir kez
    // Dar cukurun ustunden atilinir; varsayilan hasar ayardan.
    CHECK(Place(PLAYER, 965, 660) && Steps(1, 0) && Refresh() && Dash('d', 14) && mag_player.x > 1040 && mag_ground.fall == 0);
    // Dusus suruyorken kaydet, bitir, yukle: ayni yer.
    CHECK(Place(PLAYER, 640, 660) && Steps(20, 0));
    for (int i = 0; i < 60 && mag_ground.fall <= 0; ++i) CHECK(Steps(1, 'd'));
    CHECK(mag_ground.fall > 0 && SaveGame("dusus") && Pump());
    CHECK(Steps(60, 0));
    f32 back_x = mag_player.x, back_h = Get(PLAYER, HEALTH);
    CHECK(LoadGame("dusus") && Pump() && mag_ground.fall > 0 && Steps(60, 0) && mag_player.x == back_x &&
          Get(PLAYER, HEALTH) == back_h);
    // 4) Kirilabilir nesne: silahla (25'er), olaylar, carpisma kalkar, parcacik.
    CHECK(Get(Find("sandik"), HEALTH) == 60 && Get(Find("sandik"), MAX_HEALTH) == 60);
    CHECK(Place(PLAYER, 262, 720) && Steps(2, 'd') && Steps(40, 0));
    for (int i = 0; i < 3; ++i) {
        Refresh();
        GameInput in = {0};
        in.mouse_left.pressed = in.mouse_press_inside = true;
        in.mouse_x = in.mouse_press_x = (330 - MagCameraX()) * MagCameraZoom();
        in.mouse_y = in.mouse_press_y = (750 - MagCameraY()) * MagCameraZoom();
        CHECK(Engine_Step(&in) && Steps(45, 0));
        if (i == 0) CHECK(Get(Find("sandik"), HEALTH) == 35 && Value("vuruldu") && !Value("kirildi"));
    }
    CHECK(Value("kirildi") && mag_objects[MagObjectIndex(Find("sandik"))].hidden && mag_kept_count == 1);
    f32 x = mag_player.x;
    CHECK(Steps(20, 'd') && mag_player.x > x + 20); // icinden gecilir
    CHECK(HitLine(500, 855, 560, 855, 10, 3) == 1 && Get(Find("kasa"), HEALTH) == 2 && Damage(Find("kasa"), 5));
    CHECK(mag_objects[MagObjectIndex(Find("kasa"))].hidden && !Damage(Find("kasa"), 5));
    CHECK(Damage(Find("vazo"), 9) && !mag_objects[MagObjectIndex(Find("vazo"))].hidden && PropOf("vazo")->image >= 0 &&
          PropOf("vazo")->layer == -1 && !MagBlocksGroup(MagObjectIndex(Find("vazo")), GROUP_ACTOR));
    // Tasinabilir kayit kirik nesneyi adiyla tasir.
    {
        size_t bytes = 0;
        char* text = MagPortableWrite(&bytes);
        CHECK(text && strstr(text, "\nkept "));
        free(text);
    }
    // 5) Odadan cikip don: keep kirik kalir (olay yeniden calismaz), digerleri saglam.
    CHECK(Set(GAME, MagGameValueId("kirildi"), 0) && GoRoom("@room.kacis"));
    // 6) Kacan dusman: uzaktayken bekler; yaklasinca duraga; alcak duvari atlar; son durakta done.
    {
        int thief = Find("hirsiz"), i = MagObjectIndex(thief);
        CHECK(i >= 0 && Get(thief, JUMP) == 160 && MagBehaviorState(thief) == BEHAVIOR_IDLE && mag_flees[0].count == 3);
        CHECK(Steps(60, 0) && MagBehaviorState(thief) == BEHAVIOR_IDLE && fabsf(mag_props[i].x - 400) < 40);
        bool jumped = false, inside = false;
        CHECK(Steps(40, 'd'));
        for (int k = 0; k < 1500 && !Value("kacti"); ++k) {
            // Oyuncu durak bekleyen hirsiza yaklasir (duvarin otesinde test onu tasir).
            if (mag_agents[i].mode == BEHAVIOR_FLEE && !mag_agents[i].run && k % 60 == 59)
                Place(PLAYER, Clamp(mag_props[i].x - 120, 50, 1100), Clamp(mag_props[i].y - 30, 60, 600));
            CHECK(Steps(1, 0));
            if (mag_agents[i].air > 0) jumped = true;
            else inside = inside || MagPartitionRect(mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d, MAG_TILE_LOW);
        }
        CHECK(Value("kacti") && jumped && !inside);
        CHECK(fabsf(mag_props[i].x - 1000) < 6 && fabsf(mag_props[i].y - 550) < 6 && mag_agents[i].mode == BEHAVIOR_NONE);
        CHECK(MagBehaviorFights(i)); // koseye sikisinca savunur
    }
    // 7) Atlamayan dusman alcak duvarda kalir, atlayan gecer; ziplama geri sarilinca ayni.
    {
        int enemy = Enemy(800, 300), i = MagObjectIndex(enemy);
        CHECK(enemy >= 0 && Place(PLAYER, 300, 300) && Set(enemy, HEALTH, 60) && Follow(enemy, PLAYER, 60));
        CHECK(Steps(200, 0) && mag_props[i].x > 600);
        i64 before = ReplayStep();
        CHECK(Set(enemy, JUMP, 160));
        CHECK(Steps(240, 0) && mag_props[i].x < 600);
        f32 px0 = mag_props[i].x, py0 = mag_props[i].y;
        i64 here = ReplayStep();
        CHECK(here > before && ReplaySeek(here - 100) && Pump() && ReplaySeek(here) && Pump() && mag_props[i].x == px0 &&
              mag_props[i].y == py0);
        CHECK(!Set(enemy, LOW, 1) && !Set(enemy, JUMP, -1));
    }
    CHECK(GoRoom("@room.start"));
    CHECK(mag_objects[MagObjectIndex(Find("sandik"))].hidden && !Value("kirildi"));
    CHECK(!mag_objects[MagObjectIndex(Find("kasa"))].hidden && Get(Find("kasa"), HEALTH) == 5);
    // 8) Dusman bolme duvarindan gecemez, ardini gormez, dolanir.
    {
        int enemy = Enemy(1380, 300), i = MagObjectIndex(enemy);
        CHECK(enemy >= 0 && Place(PLAYER, 1220, 290) && Steps(1, 0) && !Sees(enemy, 600));
        CHECK(Set(enemy, HEALTH, 60) && Follow(enemy, PLAYER, 60));
        bool through = false;
        for (int k = 0; k < 900; ++k) {
            CHECK(Steps(1, 0));
            through = through || MagPartitionRect(mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d, MAG_TILE_SOLID);
        }
        CHECK(!through && mag_props[i].x < 1300 && Sees(enemy, 600));
        CHECK(Remove(enemy));
    }
    // 9) Karolar: alcak (sutun 10: x 400..440), cukur (640..680), gecilmez (880..920).
    CHECK(GoRoom("@room.karolu"));
    CHECK(Steps(120, 'd') && mag_player.x == 370);
    CHECK(Refresh() && Dash('d', 16) && mag_player.x >= 440);
    CHECK(Steps(1, 0));
    f32 health = Get(PLAYER, HEALTH);
    for (int i = 0; i < 200 && mag_ground.fall <= 0; ++i) CHECK(Steps(1, 'd'));
    CHECK(mag_ground.fall > 0 && Steps(50, 0) && Get(PLAYER, HEALTH) == health - 10 && mag_player.x + 30 <= 640);
    CHECK(Place(PLAYER, 600, mag_player.y) && Steps(60, 0) && Refresh() && Dash('d', 16) && mag_player.x > 660);
    CHECK(Steps(120, 'd') && mag_player.x == 850 && Refresh() && Dash('d', 16) && mag_player.x == 850); // duvar atlanmaz
    CHECK(SetTile("zemin", 900, mag_player.y + 36, 0) && Steps(60, 'd') && mag_player.x > 850); // maske yenilenir
    {
        int enemy = Enemy(1000, 500), i = MagObjectIndex(enemy);
        CHECK(enemy >= 0 && Place(PLAYER, 760, 100) && Follow(enemy, PLAYER, 40));
        bool through = false;
        for (int k = 0; k < 600; ++k) {
            CHECK(Steps(1, 0));
            through = through || MagTilesRect(mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d, MAG_BLOCK_ACTOR);
        }
        CHECK(!through);
        CHECK(!MoveTo(enemy, 640, 300) || Steps(120, 0)); // cukura yurutulemez
        CHECK(!MagTilesRect(mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d, MAG_TILE_PIT));
    }
    // 10) Betik baglari ve hatali kayitlar.
    {
        MlHost host = MagScriptHostInfo();
        static MlProgram program;
        MlError error = {0};
        CHECK(MlCompile(&program,
                        "void T() { Pit(Find(\"a\"), -1); Breakable(Find(\"b\"), 3); Flee(Find(\"c\"), 10, 10, 50);\n"
                        "Set(Find(\"b\"), LOW, 1); Particles(PARTICLES_DEBRIS, 1, 1, 0); bool f = Get(Find(\"c\"), BEHAVIOR) == "
                        "BEHAVIOR_FLEE; }",
                        &host, &error));
    }
    EdStop();
    static const char* bad[][2] = {{"pit masa", "pit"},
                                   {"pit cukur damage -3", "pit"},
                                   {"break masa 0", "break"},
                                   {"break cukur 3", "break"},
                                   {"break masa 3 effect yok", "break"},
                                   {"flee masa 100 300 300", "flee"},
                                   {"set cukur low 1", "set"},
                                   {"partition 100 100 100 300 lowx", "partition"}};
    for (int i = 0; i < (int)(sizeof(bad) / sizeof(bad[0])); ++i) {
        char text[1024];
        sprintf_s(text, sizeof(text),
                  "MAG_LAYOUT 1\nwalls\nroom 1600 1000 222B32 200 420\nprop masa 700 440 60 40 AA8855\narea cukur 700 640 120 120\n%s\n",
                  bad[i][0]);
        CHECK(WriteFile_(ed.project.entries[room].file, text));
        CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720) && Engine_Step(NULL));
        CHECK(strstr(MagRoomError(), bad[i][1]));
        EdStop();
    }
    // 11) Ayarlar: varsayilan dusme hasari ve sesi.
    {
        MagSettings s;
        char text[] = "MAG_SETTINGS 1\nfall_damage 35\nfall_sound @sound.dus\n";
        char wrong[] = "MAG_SETTINGS 1\nfall_sound dus\n";
        CHECK(MagParseSettings(text, "t", &s) && s.values[MAG_SET_FALL_DAMAGE] == 35 && !strcmp(s.fall_sound, "@sound.dus"));
        CHECK(!MagParseSettings(wrong, "t", &s));
    }
    printf("PASS: %d checks; low walls, props and tiles stop walking and are dashed over (never ending inside), pits drop the "
           "player back to the last safe place, enemies respect tiles and partitions, jump low walls and flee along waypoints, "
           "breakables take hits, fire events, stay broken when kept, saves and rewinds agree, bad records rejected.\n",
           checks);
    return 0;
}
