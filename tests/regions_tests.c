// Eksikler 16: yasayan dunya. Kosullu nesne, yaratik, alan, kapi ve karo katmani (when); PRESENT ozelligi: cekilen nesne
// cizilmez, carpismaz, olayi calismaz, tutamaci ve ayarlari durur, oyuncunun ustune donmez. Bolge: deger dakikada rate kadar
// degisir (oyuncu baska odadayken de), duzey degisince olay, gorunus, karanlik, parcacik, ortam sesi, muzik ve dusman gucu;
// RegionRate, REGION kosullari, kayit, geri sarma, tasinabilir kayit; hatali satirlar.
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
static bool Here_(const char* name) {
    return Get(Find(name), PRESENT) == 1;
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
static const MagVoice* RegionVoice(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & MAG_VOICE_REGION)) return &mag_audio.voices[i];
    return NULL;
}
static const char* TrackFile(void) {
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    return t ? t->file : "";
}
static bool Refused(const char* row) { // satir reddedilir (dogrusu kabul edilir: cagiran bakar)
    static char text[4096];
    static MagProject p;
    sprintf_s(text, sizeof(text), "MAG_PROJECT 1\nroom room.start rooms/start.mag\nvalue curume\n%s\n", row);
    return !MagParseProject(text, &p);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], file[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-regions-%lu", base, GetCurrentProcessId());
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
    // 1) Satirlar: dogrusu okunur, yanlisi nedeniyle reddedilir.
    CHECK(!Refused("region curume rate 1.5 levels 20 40 60 80 health 50 damage 40 speed 10 event Artti\n"
                   "region_level curume 0 vignette 5\nregion_level curume 2 grain 20 darkness 30 particles rain grade none"));
    CHECK(Refused("region curume rate 1 levels 40 20") && Refused("region curume rate 1 levels 20 140"));
    CHECK(Refused("region yok rate 1 levels 20") && strstr(mag_project_error, "value not found"));
    CHECK(Refused("region curume rate 1\nregion curume rate 2") && Refused("region_level curume 1 grain 5"));
    CHECK(Refused("region curume rate 1 levels 20\nregion_level curume 2 grain 5"));
    CHECK(Refused("region curume rate 1 levels 20\nregion_level curume 1 grain 5\nregion_level curume 1 grain 5"));
    CHECK(Refused("region curume rate 1 levels 20\nregion_level curume 1 music @sound.yok"));
    CHECK(Refused("region curume rate 1 levels 20\nregion_level curume 1 grade @image.yok 50"));
    CHECK(Refused("region curume rate 1 levels 20\nregion_level curume 1 particles kedi") && Refused("region curume hiz 4"));
    // 2) Proje
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("curume", false) && EdAddGameName("artti", false) && EdAddGameName("girdi", false) &&
          EdAddGameName("gece", true) && EdAddGameName("kapi_kapali", true));
    static const wchar_t* const sounds[4] = {L"ugultu", L"islik", L"sakin", L"gerilim"};
    for (int i = 0; i < 4; ++i) {
        char name[32];
        swprintf_s(file, 1200, L"%ls\\%ls.wav", folder, sounds[i]);
        sprintf_s(name, sizeof(name), "%ls", sounds[i]);
        CHECK(Wave(file, 44100) && EdImportSound(file, name) >= 0);
    }
    {
        static u32 px[64 * 16];
        for (int i = 0; i < 64 * 16; ++i) px[i] = 0xFF000000u | (u32)(i % 64 / 16 * 0x404040 + 0x202020);
        swprintf_s(file, 1200, L"%ls\\karo.png", folder);
        CHECK(AseSavePng(file, px, 64, 16) && EdImportImage(file, "karo") >= 0);
    }
    CHECK(EdSetManifestLine("region", "curume", NULL,
                            "region curume rate 600 max 60 levels 20 40 health 100 damage 50 speed 20 event Artti"));
    CHECK(EdSetManifestLine("region_level", "curume", "0", "region_level curume 0 vignette 10 music @sound.sakin"));
    CHECK(EdSetManifestLine("region_level", "curume", "1", "region_level curume 1 grain 40 ambience @sound.ugultu particles dust"));
    CHECK(EdSetManifestLine("region_level", "curume", "2",
                            "region_level curume 2 vignette 50 darkness 60 ambience @sound.islik music @sound.gerilim particles none"));
    CHECK(EdOpenProject(manifest));
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.zemin", "tilesets/zemin.mag",
                            "MAG_TILESET 1\nimage @image.karo\ncell 16 16\nsize 40 40\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 100\nspeed 100\ndamage 20\n", NULL) >= 0);
    {
        static char map[32768];
        int at = sprintf_s(map, sizeof(map), "MAG_TILEMAP 1\ntileset @tileset.zemin\ngrid 30 18\nlayer zemin\n");
        for (int r = 0; r < 18; ++r) {
            at += sprintf_s(map + at, sizeof(map) - at, "row %d", r);
            for (int c = 0; c < 30; ++c) at += sprintf_s(map + at, sizeof(map) - at, " 0");
            at += sprintf_s(map + at, sizeof(map) - at, "\n");
        }
        at += sprintf_s(map + at, sizeof(map) - at, "layer sarmasik solid when REGION.curume>=1\n");
        for (int r = 0; r < 18; ++r) at += sprintf_s(map + at, sizeof(map) - at, "row %d . . . . . . . . . . 1\n", r);
        CHECK(WriteFile_("tilemaps/sokak.mag", map));
    }
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.sokak", "rooms/sokak.mag",
                            "MAG_LAYOUT 1\nwalls\nroom 1200 720 222B32 150 300\nregion curume\ntiles tilemaps/sokak.mag\n"
                            "music @sound.gerilim\nspawn kurt 800 300 @template.kurt\nspawn sonra 900 500 @template.kurt\n"
                            "when sonra REGION.curume>=2 enter\nposition 0 0\n",
                            NULL) >= 0);
    CHECK(WriteFile_(ed.project.entries[room].file,
                     "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 1200 720 222B32 100 300\n"
                     "prop kutu 300 300 60 40 AA8855\nwhen kutu !GAME.gece\nset kutu color 112233\n"
                     "prop sis 600 300 60 40 AA8855\nwhen sis GAME.gece enter\n"
                     "area alan 500 100 100 100 enter Girdi\nwhen alan GAME.gece\n"
                     "door right 300 @room.sokak when !GAME.kapi_kapali\ndoor left 300 @room.sokak\n"));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); }\n"
                     "event Artti() { Add(GAME, ARTTI, 1); }\nevent Girdi() { Add(GAME, GIRDI, 1); }\n"
                     "event Yavaslat() { RegionRate(REGION_CURUME, 50); Set(GAME, ARTTI, RegionLevel(REGION_HERE)); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && !Error()[0]);
    // 3) Kosullu nesne: gunduz kutu var, gece yok; tutamac ve ayar durur; olaylar yokken calismaz.
    CHECK(RegionRate(0, 0) && Put("curume", 0) && RoomRegion() == -1 && RegionLevel(REGION_HERE) == 0);
    const int box = Find("kutu"), slot = MagObjectIndex(box);
    CHECK(box >= 0 && Here_("kutu") && !Here_("alan") && !Here_("sis") && Exists(Find("alan")) && Exists(Find("sis")));
    CHECK(Place(PLAYER, 200, 285) && Steps(60, 'd') && mag_player.x + mag_player.width <= 300); // kutu engel
    CHECK(Put("gece", 1) && !Here_("kutu") && Exists(box) && MagObjectIndex(box) < 0 && Here_("alan") && !Here_("sis"));
    CHECK(Get(box, X) == 300 && Get(box, COLOR) == (f32)0x112233 && Set(box, COLOR, 0x445566) && Get(box, COLOR) == (f32)0x445566);
    CHECK(Steps(20, 'd') && mag_player.x + mag_player.width > 320); // yok: icinden gecilir
    CHECK(Put("gece", 0) && Steps(5, 0) && !Here_("kutu")); // oyuncu ustunde: bekler
    CHECK(Steps(60, 'd') && Here_("kutu") && MagObjectIndex(box) == slot && mag_player.x >= 360 && !Here_("alan"));
    CHECK(Value("artti") == 0); // geri gelmek olay calistirmaz
    CHECK(Place(PLAYER, 520, 120) && Steps(3, 0) && Value("girdi") == 0 && Put("gece", 1) && Steps(2, 0) && Value("girdi") == 1);
    // PRESENT: oyun kendisi ceker ve getirir; kapi cekilmez.
    CHECK(Place(PLAYER, 100, 600) && !Here_("sis") && Set(Find("sis"), PRESENT, 1) && Here_("sis") && Steps(3, 0) && Here_("sis"));
    CHECK(Set(Find("sis"), PRESENT, 0) && !Here_("sis") && Place(Find("sis"), 90, 610) && Get(Find("sis"), X) == 90);
    CHECK(Set(Find("sis"), PRESENT, 1) && !Here_("sis") && Place(PLAYER, 700, 600) && Steps(2, 0) && Here_("sis"));
    CHECK(!Set(Find("sis"), PRESENT, 2) && Remove(Find("sis")) && !Exists(Find("sis")));
    // 4) Kosullu kapi: kapaliyken yazi, acilinca gecis; botlar da kapali bilir.
    int right = -1;
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_doors[i].active && mag_doors[i].side == SIDE_RIGHT) right = i;
    CHECK(right >= 0 && !MagDoorShut(right, false) && Put("kapi_kapali", 1) && MagDoorShut(right, false));
    CHECK(Place(PLAYER, 1165, 280) && Steps(1, 'e') && Steps(10, 0) && !MagTransitioning());
    CHECK(MagDoorOpenNow(2) && !MagDoorOpenNow(1));
    CHECK(Put("kapi_kapali", 0) && !MagDoorShut(right, false) && Put("gece", 0));
    // 5) Bolge: girince duzey 0 gorunusu ve muzigi (odanin kendi muzigi yerine).
    CHECK(GoRoom("@room.sokak") && RoomRegion() == 0 && RegionLevel(REGION_HERE) == 0 && Value("artti") == 0);
    CHECK(strstr(TrackFile(), "sakin") && MagFrameLookValues().vignette == 0.10f && MagDarkness() == 0 && !RegionVoice());
    CHECK(MagEnemyLife(Find("kurt")) == 100 && !Here_("sonra") && MagAttackPowerOf(Find("kurt")) == 20);
    CHECK(!MagTilesRect(410, 300, 20, 20, MAG_BLOCK_WALK) && Place(PLAYER, 405, 300) && Steps(1, 0));
    // Deger akar: 600/dakika = saniyede 10.
    CHECK(RegionRate(REGION_HERE, 100) && Steps(60, 0) && Value("curume") == 10);
    CHECK(RegionRate(0, 200) && Steps(30, 0) && Value("curume") == 20 && RegionLevel(0) == 1 && Value("artti") == 1);
    CHECK(RegionRate(0, 0) && Steps(1, 0) && mag_regions[0].level == 1 && mag_regions[0].before == 0);
    // Karo katmani geldi ama oyuncu ustunde: cekilince gecilmez olur.
    CHECK(!MagTilesRect(410, 300, 20, 20, MAG_BLOCK_WALK) && Place(PLAYER, 600, 300) && Steps(1, 0) &&
          MagTilesRect(410, 300, 20, 20, MAG_BLOCK_WALK));
    // Gecis: grenlik 2 saniyede acilir; ortam sesi ayri katmanda.
    f32 half = MagFrameLookValues().grain;
    CHECK(half > 0 && half < 0.2f && RegionVoice() && strstr(RegionVoice()->file, "ugultu") && MagRegionParticles() == PARTICLES_DUST);
    CHECK(Steps(150, 0) && MagFrameLookValues().grain == 0.40f && RegionVoice()->gain == 1000 && strstr(TrackFile(), "sakin"));
    CHECK(MagFrameLookValues().vignette == 0.10f); // verilmeyen alan onceki duzeyden
    // 6) Ikinci duzey: karanlik, muzik degisir, parcacik kapanir, dusman guclenir.
    CHECK(Put("curume", 50) && Steps(1, 0) && Value("artti") == 2 && strstr(TrackFile(), "gerilim") && MagRegionParticles() < 0);
    CHECK(Steps(150, 0) && fabsf(MagDarkness() - 0.6f) < 0.001f && MagFrameLookValues().vignette == 0.50f);
    CHECK(strstr(RegionVoice()->file, "islik") && MagSightFactor(100, 100) < 0.6f && !Here_("sonra")); // enter: yalniz girerken
    CHECK(MagAttackPowerOf(Find("kurt")) == (int)roundf(20 * (1 + 0.5f * 50 / 60)) && MagEnemyLife(Find("kurt")) == 100);
    CHECK(fabsf(MagMovePercent(Find("kurt")) - (1 + 0.2f * 50 / 60)) < 0.001f && MagMovePercent(PLAYER) == 1);
    // Cizim: yazilim cizicide kare olusur, karanlik gorulur.
    CHECK(Engine_Draw(&buffer) && MagFrameLights((MagFrameLight[MAG_LIGHTS]){0}, (f32)buffer.width, (f32)buffer.height) == 0);
    // 7) Baska odadayken de ilerler; ust sinirda durur; donunce can buyumus, gecikmis yaratik gelmis.
    CHECK(GoRoom("@room.start") && RoomRegion() == -1 && MagDarkness() == 0 && Steps(120, 0) && !RegionVoice());
    CHECK(RegionRate(0, 100) && Steps(600, 0) && Value("curume") == 60 && RegionLevel(0) == 2 && RegionLevel(REGION_HERE) == 0);
    CHECK(GoRoom("@room.sokak") && MagEnemyLife(Find("kurt")) == 200 && Here_("sonra") && MagEnemyLife(Find("sonra")) == 200);
    bool yes = false;
    CHECK(MagScreenCond("REGION.curume>=2&REGION>1&REGION.curume.here", &yes) && yes && MagScreenRead("REGION.curume.percent") == 100);
    CHECK(MagScreenCond("REGION.curume.value<60", &yes) && !yes);
    // 8) Dusuk degere cekilir; olay duzey dusunce de calisir. Betikte sabitler.
    i64 rose = Value("artti");
    CHECK(Put("curume", 25) && Steps(1, 0) && Value("artti") == rose + 1 && mag_regions[0].level == 1 && mag_regions[0].before == 2);
    CHECK(ScriptEvent("Yavaslat") && mag_regions[0].percent == -50 && Value("artti") == 1);
    // 9) Geri sarma ve kayit ayni yere getirir.
    CHECK(Steps(90, 0));
    i64 step = ReplayStep(), value = Value("curume");
    f32 carry = mag_regions[0].carry;
    CHECK(Steps(120, 0) && Value("curume") != value && ReplaySeek(step) && Pump() && Value("curume") == value &&
          mag_regions[0].carry == carry && mag_regions[0].level == 1);
    CHECK(ReplayFork() && Put("gece", 1) && SaveGame("bolge") && Pump());
    CHECK(Steps(200, 0) && Value("curume") > value && Put("gece", 0) && LoadGame("bolge") && Pump() && Value("curume") == value &&
          Value("gece") == 1 && mag_regions[0].percent == -50);
    {
        size_t bytes = 0;
        char* text = MagPortableWrite(&bytes);
        CHECK(text && strstr(text, "\nregion curume 50"));
        free(text);
    }
    // Cekilmis nesneyle kayit ve yukleme (odadayken).
    CHECK(GoRoom("@room.start") && !Here_("kutu") && SaveGame("cekik") && Pump() && Put("gece", 0) && Here_("kutu"));
    CHECK(LoadGame("cekik") && Pump() && !Here_("kutu") && Exists(Find("kutu")) && Steps(2, 0) && !Here_("kutu"));
    // 10) Hatali oda satirlari.
    static const char* const bad[] = {"when yok GAME.gece\n", "when kutu GAME..x>>\n", "region yok\n",
                                      "door top 300 @room.sokak when >3\n", "when kutu GAME.gece hep\n"};
    EdStop();
    for (int i = 0; i < 5; ++i) {
        char text[1024];
        sprintf_s(text, sizeof(text), "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 1200 720 222B32 100 300\nprop kutu 300 300 60 40 AA8855\n%s", bad[i]);
        CHECK(WriteFile_(ed.project.entries[room].file, text) && EdOpenProject(manifest));
        (void)EdOpenRoom(room);
        (void)EdPlay(1280, 720);
        CHECK(MagRoomError()[0]);
        EdStop();
    }
    printf("PASS: %d checks; living world: when for objects, creatures, areas, doors and tile layers, PRESENT, regions with rate, levels, "
           "look, darkness, particles, ambience, music, enemy strength, REGION conditions, RegionRate, rewind, saves, bad lines.\n",
           checks);
    return 0;
}
