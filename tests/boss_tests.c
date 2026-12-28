// Eksikler 16: dusmanin saldirilari, evreleri ve boss arenasi. Sablonun move/phases/phase satirlari (kalitim, hatalar),
// saldiri bicimleri ve siralari, hazirlik/vurus/toparlanma, isaretten cikinca yaralanmama, atilma ve duvara carpma, yardimci
// cagirma, evre gecisinde dokunulmazlik ve hizlanma, ON_PHASE, saldirinin klibi, arenanin kapilari ve muzigi, kayit, geri sarma.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError()[0]?MagAnimationError():Error(),MagRoomError());return 1;}}while(0)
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
        if (key == 'e') in.e.pressed = in.e.is_down = i == 0;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static i64 Value(const char* name) {
    return (i64)Get(GAME, MagGameValueId(name));
}
static bool Put(const char* name, int value) {
    return Set(GAME, MagGameValueId(name), (f32)value) && Steps(1, 0);
}
static bool GoRoom(const char* room) {
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(room, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Steps(1, 0)) return false;
    return Steps(2, 0) && !MagRoomError()[0];
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static bool Wave(const wchar_t* path, int frames) { // 44100 Hz, 16 bit, tek kanal
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    u32 bytes = (u32)frames * 2, riff = 36 + bytes, size = 16, rate = 44100, per = 88200;
    unsigned short format = 1, channels = 1, block = 2, bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&size, 4, 1, f);
    fwrite(&format, 2, 1, f), fwrite(&channels, 2, 1, f), fwrite(&rate, 4, 1, f), fwrite(&per, 4, 1, f);
    fwrite(&block, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < frames; ++i) {
        short v = (short)(i % 100 * 80);
        fwrite(&v, 2, 1, f);
    }
    return fclose(f) == 0;
}
static const char* TrackFile(void) {
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    return t ? t->file : "";
}
static const char* const yabanci =
    "MAG_TEMPLATE 1\nkind enemy\nhealth 300\ndamage 10\nspeed 100\nguard 2000\nanimation @anim.dev\nphases 66 33\n"
    "phase 1 speed 100\nphase 2 speed 130 rate 125 time 500 clip gecis event Ikinci\nphase 3 speed 150 damage 200 music @sound.son\n"
    "move yay shape arc phase 1-2 reach 90 angle 120 windup 400 recover 200 damage 12 clip vur hit 3\n"
    "move halka shape circle phase 2-3 radius 80 at player range 0 600 windup 600 cooldown 2000 damage 14 push 60\n"
    "move kosu shape charge phase 3 reach 400 width 50 range 60 600 windup 300 active 400 damage 18 crash 900\n";
static const MagMoveSet* Set_(const char* text) { // metinden saldirilar; hatada NULL
    static MagTemplate t;
    static char copy[8192];
    strcpy_s(copy, sizeof(copy), text);
    memset(&t, 0, sizeof(t));
    MagMoveSetDefault(&t.moves);
    return MagParseTemplateText("templates/deneme.mag", copy, &t, 0) ? &t.moves : NULL;
}
static bool Bad(const char* row) {
    char text[1024];
    sprintf_s(text, sizeof(text), "MAG_TEMPLATE 1\nkind enemy\n%s\n", row);
    return !Set_(text);
}
static MagEnemy* Of(const char* name) {
    return &mag_enemies[MagObjectSlot(Find(name))];
}
static bool Until(const char* name, int move, int stage, int most) { // o saldirinin o bolumune kadar
    for (int i = 0; i < most; ++i) {
        if (Of(name)->move == move && Of(name)->move_stage == stage) return true;
        if (!Steps(1, 0)) return false;
    }
    return false;
}
static u32 Pixel(f32 wx, f32 wy) {
    const f32 z = MagCameraZoom();
    const int x = (int)((wx - MagRenderCameraX()) * z), y = (int)((wy - MagRenderCameraY()) * z);
    return x >= 0 && y >= 0 && x < 1280 && y < 720 ? pixels[y * 1280 + x] & 0xFFFFFF : 0;
}
static bool AtFoot(f32 x, f32 y) { // oyuncunun ayagini oraya koyar
    return Place(PLAYER, x - mag_player.width * 0.5f, y - mag_player.height);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], file[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-boss-%lu", base, GetCurrentProcessId());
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
    // 1) Sablonun satirlari.
    const MagMoveSet* s = Set_("MAG_TEMPLATE 1\nkind enemy\nphases 66 33\nphase 2 speed 130 rate 120 time 800 clip uyan event Uyandi\n"
                               "move yay shape arc reach 90 angle 120 phase 1-2 track\n"
                               "move halka shape circle radius 80 at player cooldown 2500 color 00FF00\nmove cagir shape none summon @template.x 3\n");
    CHECK(s && s->count == 3 && s->cut_count == 2 && s->cut[0] == 66 && s->cut[1] == 33 && s->phase[1].speed == 130 &&
          s->phase[1].rate == 120 && s->phase[1].time == 0.8f && !strcmp(s->phase[1].clip, "uyan") && s->phase[0].speed == 100);
    CHECK(s->move[0].half_angle == 60 && s->move[0].to == 2 && s->move[0].track && s->move[0].high == 90 && s->move[1].at_player &&
          s->move[1].cooldown == 2.5f && s->move[1].high == 400 && s->move[1].color == 0x00FF00 && s->move[2].summon_count == 3);
    s = Set_("MAG_TEMPLATE 1\nkind enemy\nmove a\nmove b\nmove a shape line\nmove b none\nphases 50\nphases none\n");
    CHECK(s && s->count == 1 && s->move[0].shape == MAG_MOVE_LINE && s->move[0].high == 220 && !s->cut_count);
    CHECK(Bad("phases 33 66") && Bad("phases 100") && Bad("phases 80 60 40 20") && Bad("phase 5 speed 10") && Bad("phase 1 hiz 10"));
    CHECK(Bad("move") && Bad("move a shape kare") && Bad("move a phase 3-1") && Bad("move a range 90 20") && Bad("move a windup") &&
          Bad("move a type buz") && Bad("move a summon @item.x 2") && Bad("move a color kirmizi") && Bad("move a at orta"));
    // 2) Proje: boss odasi, kapilar, arena.
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("evre", false) && EdAddGameName("ikinci", false) && EdAddGameName("bitti", false) && EdAddGameName("patladi", false));
    static const wchar_t* const sounds[3] = {L"sakin", L"dovus", L"son"};
    for (int i = 0; i < 3; ++i) {
        char name[32];
        swprintf_s(file, 1200, L"%ls\\%ls.wav", folder, sounds[i]);
        sprintf_s(name, sizeof(name), "%ls", sounds[i]);
        CHECK(Wave(file, 44100) && EdImportSound(file, name) >= 0);
    }
    {
        static u32 px[96 * 24];
        for (int i = 0; i < 96 * 24; ++i) px[i] = 0xFF000000u | (u32)(0x101010 * (1 + i % 96 / 16));
        swprintf_s(file, 1200, L"%ls\\dev.png", folder);
        CHECK(AseSavePng(file, px, 96, 24) && EdImportImage(file, "dev") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.dev", "sprites/dev.animag",
                            "MAG_ANIM 1\nsheet @image.dev 16 24\ndirections 1\nclip idle 0 0 1 4 loop\nclip walk 0 0 2 4 loop\n"
                            "clip attack 0 0 2 8 once\nclip hurt 0 5 1 4 once\nclip death 0 5 1 4 once\nclip vur 0 0 5 10 once\n"
                            "clip gecis 0 3 3 10 once\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.fare", "templates/fare.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 5\ndamage 1\nguard 1\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.dev", "templates/dev.mag", yabanci, NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.cadi", "templates/cadi.mag",
                            "MAG_TEMPLATE 1\nextends @template.dev\nphases none\nguard 0\nmove yay none\nmove halka none\nmove kosu none\n"
                            "move cagir shape none range 0 900 windup 200 recover 200 cooldown 60000 summon @template.fare 3 event Patla\n"
                            "move isin shape line reach 300 width 40 windup 500 track damage 7 stun 400\n", NULL) >= 0);
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.arena", "rooms/arena.mag",
                            "MAG_LAYOUT 1\nwalls\nroom 1200 720 222B32 150 300\nspawn dev 700 300 @template.dev\nmusic @sound.sakin\n"
                            "area orta 400 60 500 600\ndoor left 300 @room.start\narena dev area orta music @sound.dovus done Bitti\n"
                            "on dev phase Evre\nposition 1300 0\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.cadi", "rooms/cadi.mag",
                            "MAG_LAYOUT 1\nwalls\nroom 1200 720 222B32 150 300\nspawn cadi 700 300 @template.cadi\nposition 0 900\n", NULL) >= 0);
    CHECK(WriteFile_(ed.project.entries[room].file,
                     "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 1200 720 222B32 100 300\ndoor right 300 @room.arena\n"));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "void Start() { Set(PLAYER, MAX_HEALTH, 1000); Set(PLAYER, HEALTH, 1000); }\nvoid Game() { PlayerControl(); }\n"
                     "event Evre() { Set(GAME, EVRE, Get(Self(), PHASE)); }\nevent Ikinci() { Add(GAME, IKINCI, 1); }\n"
                     "event Bitti() { Add(GAME, BITTI, 1); }\nevent Patla() { Add(GAME, PATLADI, 1); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && !Error()[0]);
    // 3) Arena: alana girince kapilar kapanir, muzik degisir; disarida dovus baslamaz.
    CHECK(GoRoom("@room.arena") && Of("dev")->template_id > 0 && Get(Find("dev"), PHASE) == 1 && !mag_boss_arena.engaged);
    int door = -1;
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_doors[i].active) door = i;
    CHECK(door >= 0 && !MagDoorShut(door, false) && strstr(TrackFile(), "sakin"));
    CHECK(AtFoot(480, 340) && Steps(2, 0) && mag_boss_arena.engaged && MagDoorShut(door, false) && strstr(TrackFile(), "dovus"));
    // 4) Yay: isaret gorunur, icinde kalan yaralanir, cikan yaralanmaz; vurus karesi vurusla ayni anda.
    MagEnemy* boss = Of("dev");
    CHECK(Until("dev", 1, 0, 600));
    int life = mag_health;
    f32 bx = Get(Find("dev"), FOOT_X), by = Get(Find("dev"), FOOT_Y), mx = bx + boss->move_dx * 40, my = by + boss->move_dy * 40;
    CHECK(Engine_Draw(&buffer) && Steps(12, 0) && Engine_Draw(&buffer));
    const u32 marked = Pixel(mx, my + 3), clear = Pixel(bx - boss->move_dx * 90, by - boss->move_dy * 90 + 60);
    CHECK((marked >> 16) > (clear >> 16) + 20 && boss->pose.state >= MAG_ANIM_COUNT && boss->pose.frame < 2);
    CHECK(mag_health == life && Until("dev", 1, 1, 60) && boss->pose.frame == 2 && mag_health == life - 12 && boss->hits == 1);
    CHECK(Until("dev", 1, 2, 60) && mag_health == life - 12); // bir saldiri bir kez vurur
    CHECK(Until("dev", 1, 0, 600) && AtFoot(bx + 30, by + 260) && Until("dev", 1, 2, 60) && mag_health == life - 12);
    // 5) Yumruk suren saldiriyi kesmez, sersemletme keser.
    CHECK(AtFoot(bx - 60, by) && Until("dev", 1, 0, 600) && Strike(PLAYER, Find("dev"), 5, 0) == 5 && Steps(3, 0) && boss->move == 1);
    CHECK(Stun(Find("dev"), 300) && Steps(1, 0) && !boss->move);
    // 6) Ikinci evre: olay, gecis klibi, dokunulmaz; hiz artar; iyilesince geri donmez.
    CHECK(Steps(60, 0) && AtFoot(480, 560) && Strike(PLAYER, Find("dev"), 110, 0) > 0 && Steps(2, 0) && Get(Find("dev"), PHASE) == 2);
    CHECK(Value("evre") == 2 && Value("ikinci") == 1 && boss->phase_left > 0 && Strike(PLAYER, Find("dev"), 50, 0) == 0);
    CHECK(boss->pose.state == MagAnimClipId(&mag_anim_sets[boss->pose.set], "gecis") && !boss->move);
    CHECK(Steps(40, 0) && boss->phase_left == 0 && fabsf(MagMovePercent(Find("dev")) - 1.3f) < 0.001f);
    CHECK(Set(Find("dev"), HEALTH, 290) && Steps(3, 0) && Get(Find("dev"), PHASE) == 2 && Value("evre") == 2);
    // 7) Siradaki uygun saldiri: yay ve halka donusumlu; halka oyuncunun oldugu yere, cikinca bosa; icerideyken iter.
    CHECK(AtFoot(Get(Find("dev"), FOOT_X) - 60, Get(Find("dev"), FOOT_Y)) && Until("dev", 2, 0, 900) && boss->last_move == 2);
    life = mag_health;
    CHECK(AtFoot(boss->aim_x > 600 ? boss->aim_x - 200 : boss->aim_x + 200, boss->aim_y) && Until("dev", 2, 2, 90) && mag_health == life);
    CHECK(boss->move_cool[1] > 0.5f && AtFoot(Get(Find("dev"), FOOT_X) - 60, Get(Find("dev"), FOOT_Y)) && Until("dev", 1, 0, 600));
    // 8) Kayit ve geri sarma saldirinin ortasinda.
    CHECK(Steps(5, 0));
    const f32 mid = boss->move_time;
    const i64 step = ReplayStep();
    CHECK(SaveGame("dovus") && Pump() && Steps(50, 0) && boss->move_time != mid && ReplaySeek(step) && Pump());
    CHECK(Of("dev")->move == 1 && Of("dev")->move_time == mid && ReplayFork() && Steps(80, 0) && LoadGame("dovus") && Pump());
    boss = Of("dev");
    CHECK(boss->move == 1 && boss->move_time == mid && mag_boss_arena.engaged && MagDoorShut(MagObjectIndex(mag_objects[door].handle), false));
    // 9) Ucuncu evre: kosu; kenara cekilince duvara carpar ve sersemler; guc iki kat; muzik degisir.
    CHECK(Strike(PLAYER, Find("dev"), 200, 0) > 0 && Steps(2, 0) && Get(Find("dev"), PHASE) == 3 && Value("evre") == 3);
    CHECK(strstr(TrackFile(), "son") && MagAttackPowerOf(Find("dev")) == 20);
    CHECK(Place(Find("dev"), 1000, 340) && AtFoot(1150, 344) && Until("dev", 3, 0, 1200) && AtFoot(1150, 600));
    life = mag_health;
    CHECK(boss->move_dx > 0.9f && Until("dev", 0, 0, 120) && boss->dazed > 0.5f && mag_health == life);
    CHECK(Steps(90, 0) && Place(Find("dev"), 500, 340) && AtFoot(760, 344) && Until("dev", 3, 1, 1200) && Steps(30, 0) && mag_health == life - 36);
    // 10) Olunce kapilar acilir, olay calisir, muzik odaninki olur.
    CHECK(Strike(PLAYER, Find("dev"), 1000, 0) > 0 && Steps(3, 0) && !mag_boss_arena.engaged && mag_boss_arena.over && Value("bitti") == 1);
    CHECK(!MagDoorShut(MagObjectIndex(mag_objects[door].handle), false) && strstr(TrackFile(), "sakin") && Steps(30, 0) && Value("bitti") == 1);
    // 11) Yardimci cagirma ve isin: en cok 3 fare; isin yolundan cikana degmez, izlerken nisan degisir.
    CHECK(Set(PLAYER, HEALTH, 1000) && GoRoom("@room.cadi") && AtFoot(480, 340) && Until("cadi", 1, 1, 600) && Steps(2, 0));
    int mice = 0;
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_enemies[i].defined && mag_enemies[i].life == 5) ++mice;
    CHECK(mice == 3 && Value("patladi") == 1 && Until("cadi", 2, 0, 900));
    boss = Of("cadi");
    const f32 aim = boss->move_dy;
    CHECK(AtFoot(Get(Find("cadi"), FOOT_X) - 150, Get(Find("cadi"), FOOT_Y) + 150) && Steps(2, 0) && fabsf(boss->move_dy - aim) > 0.2f);
    life = mag_health;
    CHECK(Until("cadi", 2, 2, 90) && mag_health == life - 7 && mag_hero.stun > 0);
    // 12) Hatali arena satirlari.
    static const char* const bad[] = {"arena yok\n", "arena kutu\n", "arena\n", "arena dev area yok\n", "arena dev music @sound.yok\n"};
    EdStop();
    for (int i = 0; i < 5; ++i) {
        char text[1024];
        sprintf_s(text, sizeof(text), "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 1200 720 222B32 100 300\nprop kutu 300 300 60 40 AA8855\n"
                                      "spawn dev 700 300 @template.dev\n%s", bad[i]);
        CHECK(WriteFile_(ed.project.entries[room].file, text) && EdOpenProject(manifest));
        (void)EdOpenRoom(room);
        (void)EdPlay(1280, 720);
        CHECK(MagRoomError()[0]);
        EdStop();
    }
    printf("PASS: %d checks; creature moves: template lines, inheritance, arc, circle at player, line, charge and wall crash, order, "
           "cooldown, marks on the floor, clip on the strike, phases, change guard, ON_PHASE, summon, arena doors and music, save and rewind.\n",
           checks);
    return 0;
}
