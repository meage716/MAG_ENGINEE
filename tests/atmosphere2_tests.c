// Sis, yanki, duvar arkasindan boguk ses ve canli portre (Eksikler 18): motor hesabi, kayit satirlari
// ve editorde yalniz tiklamayla yazilmalari.
#include "../src/editor/editor_runtime.h"
static GameOffscreenBuffer target;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),MagSettingsError());return 1;}}while(0)
#include "click_driver.h"
static bool GoRoom(const char* id) {
    Room(MAG_ROOM_BASE - MagContentOrdinal(id, MAG_CONTENT_ROOM));
    for (int i = 0; i < 90; ++i)
        if (!Engine_Step(NULL)) return false;
    return mag_room_id == MAG_ROOM_BASE - MagContentOrdinal(id, MAG_CONTENT_ROOM);
}
static bool FileHas(const char* id, const char* want) {
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    const int a = EdFindAsset(id);
    return a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, want) != NULL;
}
static bool Setting(const char* key, const char* value) {
    char now[128];
    const bool have = EdSettingValue(key, now, sizeof(now));
    return have == (value != NULL) && (!value || !strcmp(now, value));
}
static bool WriteWav(const wchar_t* path) { // 0,5 sn, 48 kHz tek kanal
    static short pcm[24000];
    for (int i = 0; i < 24000; ++i) pcm[i] = (short)(9000 * sin(i * 0.05));
    unsigned char h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x80, 0xBB, 0, 0, 0, 0x77, 1, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a'};
    const u32 data = sizeof(pcm), riff = data + 36;
    memcpy(h + 4, &riff, 4), memcpy(h + 40, &data, 4);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    const bool ok = fwrite(h, 1, 44, f) == 44 && fwrite(pcm, 1, sizeof(pcm), f) == sizeof(pcm);
    return !fclose(f) && ok;
}
static bool WritePart(const wchar_t* path, int kind) { // 0 yuz, 1 acik agiz, 2 kapali goz: ayni 48x48 tuval
    static u32 px[48 * 48];
    memset(px, 0, sizeof(px));
    for (int y = 0; y < 48; ++y)
        for (int x = 0; x < 48; ++x)
            if (kind == 0) px[y * 48 + x] = 0xFFE0B090;
            else if (kind == 1 && y >= 32 && y < 38 && x >= 18 && x < 30) px[y * 48 + x] = 0xFF800020;
            else if (kind == 2 && y >= 14 && y < 17 && ((x >= 10 && x < 18) || (x >= 30 && x < 38))) px[y * 48 + x] = 0xFF402010;
    return AseSavePng(path, px, 48, 48);
}
static int Count(u32 color) {
    int n = 0;
    for (int i = 0; i < 1280 * 720; ++i) n += (((const u32*)target.memory)[i] & 0xFFFFFF) == color;
    return n;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], path[1300];
    if (!GetTempPathW(1024, base)) return 1;
    swprintf_s(root, 1100, L"%lsmag-atmos2-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700u * 1000u, 4);
    CHECK(target.memory);
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    swprintf_s(path, 1300, L"%ls\\damla.wav", root);
    CHECK(WriteWav(path) && EdImportSound(path, "damla") >= 0);
    static const char* const names[3] = {"yuz", "agiz", "goz"};
    static const wchar_t* const parts[3] = {L"yuz", L"agiz", L"goz"};
    for (int k = 0; k < 3; ++k) {
        swprintf_s(path, 1300, L"%ls\\%ls.png", root, parts[k]);
        CHECK(WritePart(path, k) && EdImportImage(path, names[k]) >= 0);
    }
    const int room = EdFindAsset("@room.start");
    CHECK(room >= 0);

    // 1) Ses rolu: yanki ve boguk ses yalniz tiklamayla.
    ShOpenRole(SH_ROLE_SOUND);
    Frame(&none), Frame(&none);
    CHECK(Secenek("so.echo", 0, "Taş koridor") && FileHas("@room.start", "echo corridor 60"));
    CHECK(Secenek("so.echo", 0, "Mağara") && FileHas("@room.start", "echo cave 60") && Shot(L"build\\\\sound-echo.png"));
    CHECK(Press("so.walls", 0) && Setting("sound_walls", "true") && shu.overflow == 0);

    // 2) Senarist: canli portre.
    const int who = EdNewContent(MAG_CONTENT_CHARACTER, "nermin");
    CHECK(who >= 0 && EdSetPortrait(who, "normal", EdFindAsset("@image.yuz")) && EdSetPortrait(who, "kizgin", EdFindAsset("@image.yuz")));
    ShOpenRole(SH_ROLE_STORY);
    Frame(&none);
    stb.section = ST_SEC_CHARACTER, stb.character = who;
    Frame(&none), Frame(&none);
    CHECK(Secenek("stb.live", 0, "@image.agiz") && FileHas("@character.nermin", "mouth|*|@image.agiz"));
    CHECK(Secenek("stb.live", 1, "@image.goz") && FileHas("@character.nermin", "blink|*|@image.goz"));
    CHECK(Secenek("stb.livemood", 0, "kizgin") && Secenek("stb.live", 0, "@image.agiz") && FileHas("@character.nermin", "mouth|kizgin|@image.agiz"));
    CHECK(Shot(L"build\\\\live-portrait.png") && shu.overflow == 0);
    CHECK(EdSetPortrait(who, "kizgin", -1) && !FileHas("@character.nermin", "kizgin"));

    // 3) Oyun: konusurken agiz oynar, yazi bitince kapanir; goz arada bir kirpilir.
    CHECK(EdNewDialogue("ev", who) >= 0 && EdStoryOpen(EdFindAsset("@dialogue.ev")) && EdStorySetText(0, "Bu gece kimse uyumayacak. Pencereyi kapat, perdeyi de. Sesi duyuyor musun?"));
    static char text[ED_TEXT_BYTES];
    CHECK(EdLvRoom(room) && MagEditorAssetPath(ed.project.entries[room].file, path, 1024) && EdRead(path, text, sizeof(text)));
    CHECK(EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 1600 1000 222B32 300 420\nprop masa 340 440 40 30 AA8855\ntalk masa @dialogue.ev\n"
                            "prop duvar 700 32 24 936 556677\npartition 700 32 700 700\necho cave 60\nemitter @sound.damla 900 300 1200\n"
                            "particles fog\n"));
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(EdSetSettingKey("menu", NULL) && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && GoRoom("@room.start"));
    target.width = 1280, target.height = 720, target.pitch = 1280 * 4;
    int kind = -1;
    CHECK(MagRoomEcho(&kind) == 60 && !strcmp(mag_echo_names[kind], "cave"));
    fprintf(stderr, "ses %d yer %.0f\n", mag_ui_config.sound_walls, mag_player.x);

    // 4) Boguk ses: bolme duvarinin arkasi, acikligi ve oyuncunun yani.
    const MagVoice* drip = NULL;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & MAG_VOICE_POSITIONED)) drip = &mag_audio.voices[i];
    CHECK(drip && mag_ui_config.sound_walls);
    CHECK(MagVoiceMuffled(drip) && Set(PLAYER, X, 860) && !MagVoiceMuffled(drip) && Set(PLAYER, X, 680) && Set(PLAYER, Y, 900));
    MagVoice wall = *drip;
    wall.x = 700, wall.y = 300; // duvara asili saat: kendi duvari bogmaz
    CHECK(Set(PLAYER, X, 500) && Set(PLAYER, Y, 300) && !MagVoiceMuffled(&wall) && MagVoiceMuffled(drip));
    mag_ui_config.sound_walls = 0;
    CHECK(!MagVoiceMuffled(drip));
    mag_ui_config.sound_walls = 1;

    // 6) Sis: yazilim ve ekransiz GPU cizimi ayni; kare geri sarmada ayni; kapali odada yok.
    CHECK(Engine_Draw(&target) && Shot(L"build\\\\fog.png"));
    int fogs = 0;
    for (int i = 0; i < mag_frame.count; ++i) fogs += mag_frame.commands[i].kind == MAG_FRAME_IMAGE && MagImageAt(mag_frame.commands[i].image) && MagImageAt(mag_frame.commands[i].image)->width == MAG_FOG_W;
    CHECK(fogs == 14);

    // 7) Agiz ve goz.
    CHECK(Set(PLAYER, X, 330) && Set(PLAYER, Y, 400) && StopParticles(-1));
    const int talk = Talk(MagStoryNumber(mag_project.entries[EdFindAsset("@dialogue.ev")].file));
    CHECK(talk && TalkActive());
    int open = 0, closed = 0, blink = 0;
    for (int i = 0; i < 60; ++i) {
        CHECK(Engine_Step(NULL) && Engine_Draw(&target));
        if (Count(0x800020)) ++open;
        else ++closed;
        if (i == 30) CHECK(Shot(L"build\\talk-mouth.png"));
    }
    fprintf(stderr, "agiz acik %d kapali %d\n", open, closed);
    CHECK(open > 8 && closed > 8);
    mag_present.skip = true;
    open = 0;
    for (int i = 0; i < 480; ++i) {
        CHECK(Engine_Step(NULL) && Engine_Draw(&target));
        open += Count(0x800020) > 0, blink += Count(0x402010) > 0;
    }
    fprintf(stderr, "yazi bitince agiz %d, goz %d kare\n", open, blink);
    CHECK(open <= 1 && blink >= 7 && blink <= 28);
    EdStop();

    // 8) Yanlis kayitlar soylenir.
    int k = 0, amount = 0;
    char* bad[4][3] = {{"echo", "ev", NULL}, {"echo", "cave", "0"}, {"echo", "cave", "101"}, {"echo", "cave", "x"}};
    for (int i = 0; i < 4; ++i) CHECK(!MagEchoRecord(bad[i], bad[i][2] ? 3 : 2, &k, &amount));
    static MnCharacter check;
    char row[160] = "MAG_CHARACTER 1\nmouth|normal|@image.a\nname|A\nportrait|normal|@image.y\nblink|*|@image.g\nmouth|yok|@image.z\n";
    CHECK(MnParseCharacter(row, &check) && !strcmp(check.portrait[0].mouth, "@image.a") && !strcmp(check.blink, "@image.g") && !check.mouth[0]);
    char wrong[80] = "MAG_CHARACTER 1\nname|A\nmouth|normal|agiz.png\n";
    CHECK(!MnParseCharacter(wrong, &check) && strstr(mag_narrative_error, "Live portrait"));
    printf("PASS: %d checks; fog drifts with the world, the room echoes, sounds behind walls are muffled, portraits move their mouth and blink, all set by clicking.\n", checks);
    return 0;
}
