// Eksikler 5: efekt ve kare sesi. Effect bir noktada bir kez oynar ve kalkar, tek yonlu sayfa aciyla doner, yonlu sayfa o
// yonun satirini cizer; EffectOn nesneyle gider, suresi bitince ya da nesne kaybolunca biter. Animasyonun cue kayitlari
// oyuncuda, dusmanda ve anim kayitli nesnede o karede bir kez ses/efekt baslatir; hit kaydi vurus tutunca hedefin ustunde.
// stretch kaydi klip oynarken elden nisan yonunde uzar, Stretch verilen hedefe; ucu hedefe ulasir, geri cekilir. Kirilan nesne
// efekt animasyonu oynatir. Kayit, geri sarma ve oda degisimi dogru; hatali kayitlar reddedilir, denetim eksik adi bulur.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagAnimationError());return 1;}}while(0)
static u32 pixels[1280 * 720], other[1280 * 720];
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
        if (key == 'w') in.w.is_down = true;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool ClickAt(f32 x, f32 y) { // dunya noktasina sol tik
    GameInput in = {0};
    in.mouse_x = in.mouse_press_x = (x - MagCameraX()) * MagCameraZoom();
    in.mouse_y = in.mouse_press_y = (y - MagCameraY()) * MagCameraZoom();
    in.mouse_inside = in.mouse_press_inside = true;
    in.mouse_left.pressed = in.mouse_left.is_down = true;
    return Engine_Step(&in);
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static u32 PixelAt(f32 x, f32 y) { // dunya noktasinin ekrandaki rengi
    int sx = (int)((x - MagRenderCameraX()) * MagCameraZoom()), sy = (int)((y - MagRenderCameraY()) * MagCameraZoom());
    return sx < 0 || sy < 0 || sx >= 1280 || sy >= 720 ? 0 : pixels[sy * 1280 + sx] & 0xFFFFFF;
}
static bool Draw(void) {
    Engine_Draw(&buffer);
    return true;
}
static int Voices(const char* name) { // calan bu ses
    int n = 0, sound = MagContentOrdinal(name, MAG_CONTENT_SOUND);
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && !strcmp(mag_audio.voices[i].file, mag_sound_bindings[sound])) ++n;
    return n;
}
static int Spots(const char* name) {
    int n = 0, anim = MagContentOrdinal(name, MAG_CONTENT_ANIMATION) + 1;
    for (int i = 0; i < mag_spot_count; ++i) n += mag_spots[i].anim == anim;
    return n;
}
static bool SaveWav(const wchar_t* path) { // 1 sn sessize yakin 44100 Hz
    static short pcm[44100];
    for (int i = 0; i < 44100; ++i) pcm[i] = (short)(i % 100 * 20);
    u32 data = sizeof(pcm), head[11] = {0x46464952, 36 + data, 0x45564157, 0x20746D66, 16, 1 | 1 << 16, 44100, 88200, 2 | 16 << 16,
                                        0x61746164, data};
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    bool ok = fwrite(head, sizeof(head), 1, f) == 1 && fwrite(pcm, sizeof(pcm), 1, f) == 1;
    return !fclose(f) && ok;
}
static bool Parses(const char* body) {
    static char text[4096];
    static MagAnimSet set;
    char image[256];
    sprintf_s(text, sizeof(text), "MAG_ANIM 1\nsheet @image.kisi 16 16\nclip idle 0 0 1 4 loop\nclip vur 0 0 4 10 once\n%s", body);
    return MagParseAnim(text, &set, image);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-spots-%lu", base, GetCurrentProcessId());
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
    { // gorseller: kisi 64x64 (4 kare, 4 yon), iz 32x8 (4 kare 8x8: sol yari kirmizi, sag yari yesil), yonlu 8x32 (4 satir), parca, uc
        static u32 px[64 * 64];
        for (int i = 0; i < 64 * 64; ++i) px[i] = 0xFF4060A0u;
        swprintf_s(png, 1200, L"%ls\\r.png", folder);
        CHECK(AseSavePng(png, px, 64, 64) && EdImportImage(png, "kisi") >= 0);
        for (int i = 0; i < 32 * 8; ++i) px[i] = i % 8 < 4 ? 0xFFFF0000u : 0xFF00FF00u;
        CHECK(AseSavePng(png, px, 32, 8) && EdImportImage(png, "iz") >= 0);
        static const u32 rows[4] = {0xFF111100u, 0xFF222200u, 0xFF333300u, 0xFF444400u}; // asagi sol sag yukari
        for (int i = 0; i < 8 * 32; ++i) px[i] = rows[i / 64];
        CHECK(AseSavePng(png, px, 8, 32) && EdImportImage(png, "yonlu") >= 0);
        for (int i = 0; i < 6 * 4; ++i) px[i] = 0xFFFFFF00u;
        CHECK(AseSavePng(png, px, 6, 4) && EdImportImage(png, "parca") >= 0);
        for (int i = 0; i < 6 * 4; ++i) px[i] = 0xFFFF00FFu;
        CHECK(AseSavePng(png, px, 6, 4) && EdImportImage(png, "uc") >= 0);
        wchar_t wav[1200];
        swprintf_s(wav, 1200, L"%ls\\s.wav", folder);
        CHECK(SaveWav(wav) && EdImportSound(wav, "saklama") >= 0 && EdImportSound(wav, "isabet") >= 0 && EdImportSound(wav, "pat") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.iz", "animations/iz.animag",
                            "MAG_ANIM 1\nsheet @image.iz 8 8\ndirections 1\nclip idle 0 0 4 20 once\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.yonlu", "animations/yonlu.animag",
                            "MAG_ANIM 1\nsheet @image.yonlu 8 8\nclip idle 0 0 1 2 once\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kisi", "animations/kisi.animag",
                            "MAG_ANIM 1\nsheet @image.kisi 16 16\nnative\nclip idle 0 0 1 4 loop\nclip vur 0 0 4 10 once\n"
                            "clip bak 0 0 4 10 once\nclip walk 0 0 4 8 loop\nclip run 0 0 4 8 loop\nclip attack 0 0 4 8 once\n"
                            "clip hurt 0 0 1 8 once\nclip death 0 0 1 8 once\nclip dodge 0 0 1 8 once\npoint hand idle down 0 8 8\npoint hand vur right 0 12 8\npoint hand vur down 0 8 8\n"
                            "combo vur angle=90 reach=100 damage=100 hit=2 active=1 window=300\n"
                            "cue vur 1 sound @sound.saklama\ncue vur 2 effect @anim.iz at hand turn\ncue bak 0 effect @anim.yonlu turn\n"
                            "cue bak 3 sound @sound.pat\n"
                            "hit sound @sound.isabet effect @anim.iz turn\n"
                            "stretch vur @image.parca tip @image.uc out 100 back 100\n",
                            NULL) >= 0);
    CHECK(EdSetSettingKey("player_animation", "@anim.kisi") && EdSetSettingKey("combat_hud", "false"));
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kukla", "templates/kukla.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 1000\nspeed 0\ndamage 1\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bos", "rooms/bos.mag", "MAG_LAYOUT 1\nroom 1600 1000 000000 200 420\n", NULL) >= 0);
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    CHECK(WriteFile_(ed.project.entries[room].file,
                     "MAG_LAYOUT 1\nroom 1280 720 000000 200 400\nprop heykel 900 200 30 20 AA8855\nanim heykel @anim.kisi\n"
                     "spawn dusman 280 400 @template.kukla\nprop vazo 600 200 30 20 AA8855\nbreak vazo 5 effect @anim.iz sound @sound.pat\n"));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); Fight(); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && !Error()[0] && mag_player_pose.enabled);
    const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
    CHECK(set->cue_count == 4 && set->hit.turn && set->stretch_count == 1 && set->stretch[0].to == -1 && set->stretch[0].out == 100);

    // 1) Noktada efekt: 4 kare x 50 ms = 12 adim, sonra kalkar. Piksel: 0 derecede sol kirmizi, 180'de sag kirmizi.
    CHECK(Effect("@anim.iz", 500, 300, 0) && mag_spot_count == 1 && Draw());
    CHECK(PixelAt(495, 300) == 0xFF0000 && PixelAt(505, 300) == 0x00FF00 && PixelAt(515, 300) == 0);
    CHECK(Steps(11, 0) && mag_spot_count == 1 && Steps(2, 0) && mag_spot_count == 0 && Draw() && PixelAt(495, 300) == 0);
    CHECK(Effect("@anim.iz", 500, 300, 180) && Draw() && PixelAt(505, 300) == 0xFF0000 && PixelAt(495, 300) == 0x00FF00);
    CHECK(Steps(15, 0) && Effect("@anim.iz", 500, 300, 90) && Draw() && PixelAt(500, 295) == 0xFF0000 && PixelAt(500, 305) == 0x00FF00);
    CHECK(Steps(15, 0) && !mag_spot_count);
    static const struct {
        int angle;
        u32 color;
    } turns[] = {{0, 0x333300}, {90, 0x111100}, {180, 0x222200}, {270, 0x444400}, {-90, 0x444400}, {40, 0x333300}};
    for (int i = 0; i < 6; ++i) // yonlu sayfa: aci satiri secer, donmez
        CHECK(Effect("@anim.yonlu", 500, 300, turns[i].angle) && Draw() && PixelAt(500, 300) == turns[i].color && Steps(32, 0) &&
              !mag_spot_count);
    CHECK(!Effect("@anim.yok", 1, 1, 0) && Steps(1, 0) && Error()[0]);
    ClearError();
    for (int i = 0; i < 60; ++i) CHECK(Effect("@anim.iz", (f32)i, 10, 0)); // dolunca en eskisi gider
    CHECK(mag_spot_count == MAG_SPOT_LIMIT && mag_spots[0].x == 12 && Steps(15, 0) && !mag_spot_count);

    // 2) Nesneyle giden efekt: sureyle doner, yuruyen oyuncuyu izler; nesne gizlenince biter.
    CHECK(EffectOn(PLAYER, "@anim.iz", 1000) && Steps(30, 'd') && mag_spot_count == 1 && Draw());
    f32 cx = mag_player.x + mag_player.width * 0.5f, cy = mag_player.y + mag_player.height * 0.5f;
    CHECK(cx > 260 && PixelAt(cx - 5, cy) == 0xFF0000 && Steps(29, 0) && mag_spot_count == 1 && Steps(3, 0) && !mag_spot_count);
    CHECK(EffectOn(Find("vazo"), "@anim.iz", 1000) && Steps(2, 0) && mag_spot_count == 1 && Set(Find("vazo"), VISIBLE, 0) &&
          Steps(2, 0) && !mag_spot_count && Set(Find("vazo"), VISIBLE, 1));
    CHECK(!EffectOn(Find("vazo"), "@anim.iz", -5) && !EffectOn(-7, "@anim.iz", 0) && Steps(1, 0));
    ClearError();

    // 3) Oyuncunun vurusu: kare sesi 1. karede bir kez, efekt 2. karede elden; vurus tutunca hedefte ses ve iz.
    CHECK(Place(PLAYER, 200, 400) && Steps(20, 0) && !mag_spot_count && !Voices("@sound.saklama"));
    CHECK(ClickAt(300, 435) && mag_melee.step == 1 && !Voices("@sound.saklama") && Steps(7, 0) && Voices("@sound.saklama") == 1);
    // Uzayan silah: 0.1 sn'de tam boy; elden sagdaki hedefe, ucu menzilin sonunda.
    f32 hx = 0, hy = 0;
    CHECK(MagPlayerGrip(&hx, &hy) && Draw());
    f32 angle = atan2f(mag_melee.dir_y, mag_melee.dir_x), reach = 100;
    CHECK(PixelAt(hx + cosf(angle) * reach * 0.5f, hy + sinf(angle) * reach * 0.5f) == 0xFFFF00);
    CHECK(PixelAt(hx + cosf(angle) * (reach - 5), hy + sinf(angle) * (reach - 5)) == 0xFF00FF);
    CHECK(PixelAt(hx + cosf(angle) * (reach + 4), hy + sinf(angle) * (reach + 4)) != 0xFF00FF);
    CHECK(Steps(7, 0) && Spots("@anim.iz") == 2 && Voices("@sound.isabet") == 1); // el izi + vurus izi
    CHECK(mag_spots[0].x != mag_spots[1].x && Steps(40, 0) && !mag_spot_count && mag_melee.step == 0 && Draw());
    CHECK(PixelAt(hx + 50, hy) != 0xFFFF00 && Voices("@sound.saklama") <= 1);

    // 4) anim kayitli nesne: PlayAnimation'in 0. ve 3. kare kayitlari birer kez.
    int heykel = Find("heykel"), pat = Voices("@sound.pat");
    CHECK(PlayAnimation(heykel, "bak") && Steps(1, 0) && Spots("@anim.yonlu") == 1 && Voices("@sound.pat") == pat);
    CHECK(Steps(18, 0) && Voices("@sound.pat") == pat + 1 && Steps(60, 0) && Voices("@sound.pat") <= pat + 1);
    CHECK(PlayAnimation(heykel, "") && Steps(40, 0) && !mag_spot_count);

    // 5) Stretch: betikten verilen hedefe; ortasinda tam boy, sonunda yok; ayni nesneye ikinci cagri yenisini koyar.
    CHECK(Steps(60, 0) && Stretch(PLAYER, 200 + 215, 640, 500) && Stretch(PLAYER, 215, 640, 500) && mag_reach_count == 1 && Steps(15, 0));
    CHECK(MagEnemyLife(Find("dusman")) > 900); // sablonda yalniz 'health 1000': azami can da 1000
    hx = mag_player.x + mag_player.width * 0.5f, hy = mag_player.y + mag_player.height * 0.5f; // yana bakarken el noktasi yok: govde ortasi
    CHECK(Draw() && PixelAt(215, 634) == 0xFF00FF && PixelAt((hx + 215) / 2, (hy + 640) / 2) == 0xFFFF00);
    CHECK(Steps(16, 0) && mag_reach_count == 0 && Draw() && PixelAt(215, 634) == 0);
    CHECK(!Stretch(PLAYER, 1, 1, 0) && !Stretch(Find("vazo"), 1, 1, 100) && Steps(1, 0));
    ClearError();

    // 6) Kirilan nesne: efekt animasyonu ve ses, parcacik yok.
    pat = Voices("@sound.pat");
    CHECK(Damage(Find("vazo"), 9) && Spots("@anim.iz") == 1 && Voices("@sound.pat") == pat + 1 && !mag_fx.emitters[0].active);

    // 7) Kayit ve geri sarma ayni kareyi verir; oda degisince efektler silinir.
    CHECK(Steps(3, 0) && Effect("@anim.iz", 700, 500, 45) && EffectOn(PLAYER, "@anim.iz", 3000) && Stretch(PLAYER, 500, 600, 2000) && Steps(4, 0));
    CHECK(SaveGame("efekt") && Pump() && Draw());
    mag_save_note.until = 0; // "KAYDEDİLDİ" yazisi gercek saatle kaybolur: kareye karismasin
    CHECK(Draw());
    memcpy(other, pixels, sizeof(pixels));
    CHECK(Steps(60, 'd'));
    CHECK(LoadGame("efekt") && Pump() && !mag_save_fallback[0] && strstr(mag_save_status, "SNAPSHOT LOADED")); // ozel klip kaydi bozmaz
    mag_save_note.until = 0;
    CHECK(Draw() && mag_spot_count >= 2 && mag_reach_count == 1);
    for (int i = 0, k = 0; i < 1280 * 720 && k < 8; ++i)
        if (other[i] != pixels[i]) fprintf(stderr, "fark %d,%d %06X %06X\n", i % 1280, i / 1280, other[i], pixels[i]), ++k, i += 640;
    CHECK(!memcmp(other, pixels, sizeof(pixels)));
    {
        uint64_t here = Engine_Tick();
        CHECK(Steps(6, 0) && ReplaySeek(here) && Pump() && Draw() && !memcmp(other, pixels, sizeof(pixels)) && ReplayFork());
    }
    CHECK(Room(MAG_ROOM_BASE - MagContentOrdinal("@room.bos", MAG_CONTENT_ROOM)));
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending || i < 2); ++i) CHECK(Steps(1, 0));
    CHECK(!mag_spot_count && !mag_reach_count && !Error()[0]);

    // 8) Hatali kayitlar.
    CHECK(Parses("cue vur 3 sound @sound.a effect @anim.b at center turn\nhit effect @anim.b\nstretch vur @image.a from 1 to 2 reach 90\n"));
    static const char* const bad[] = {"cue vur 4 sound @sound.a\n", "cue yok 1 sound @sound.a\n", "cue vur 1\n", "cue vur 1 turn\n",
                                      "cue vur 1 sound a\n", "cue vur 1 sound @sound.a at ear\n", "cue vur 1 sound @sound.a sound @sound.b\n",
                                      "hit\n", "hit sound @sound.a at hand\n", "hit sound @sound.a\nhit sound @sound.b\n",
                                      "stretch vur\n", "stretch vur image.a\n", "stretch vur @image.a from 2 to 1\n",
                                      "stretch vur @image.a to 4\n", "stretch vur @image.a tip\n", "stretch vur @image.a speed 3\n",
                                      "stretch vur @image.a\nstretch vur @image.b\n"};
    for (int i = 0; i < (int)(sizeof(bad) / sizeof(*bad)); ++i) {
        ++checks;
        if (Parses(bad[i])) {
            fprintf(stderr, "FAIL kabul edildi: %s\n", bad[i]);
            return 1;
        }
    }
    printf("PASS: %d checks; one-shot effects at a point (angle or direction row, oldest dropped at 48) and on an object, frame cues "
           "for player and room objects, hit mark on the target, stretching weapon from the hand (clip and script), breakable effect "
           "animation, save, rewind and room change, bad records.\n",
           checks);
    return 0;
}
