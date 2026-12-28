// Oyun kolu (Eksikler 18): kolun dugmeleri klavye ve fare tuslarina cevrilir. Oyunda cubuk yurutur, A kullanir, X saldirir;
// ekranda ve konusmada A secer, B geri doner, basili yon listede ilerler; tus istemleri kolun dugmesini yazar; klavyeye
// donunce geri doner; kol cikinca oyun duraklar; dugmeler ayar dosyasindan ve editorden degisir. Cihaz gerekmez.
#include "../src/editor/editor_runtime.h"
#include "click_driver.h"
#include "../src/platform/win32_pad.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),MagSettingsError());return 1;}}while(0)
static GameInput in;
static EnginePad pad;
static bool Play_(int n) { // n kare: kol, adim, kenarlar silinir
    for (int i = 0; i < n; ++i) {
        in.mouse_x = 640, in.mouse_y = 360, in.mouse_inside = true; // platform farenin gercek yerini her karede verir
        Engine_PadInput(&in, &pad, 1.0f / 60);
        if (!Engine_Step(&in)) return false;
        Engine_BeginInputFrame(&in);
    }
    return true;
}
static bool Pump(void) { // geri sarma isi arka planda
    static u32 pixels[1280 * 720];
    GameOffscreenBuffer to = {pixels, 1280, 720, 1280 * 4};
    for (int i = 0; i < 30000 && SaveBusy(); ++i) MagServiceSave(&to), Sleep(1);
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Tap(int button) {
    pad.buttons |= 1u << button;
    if (!Play_(2)) return false;
    pad.buttons &= ~(1u << button);
    return Play_(2);
}
static bool Says(const char* text, const char* want) {
    return strstr(MagExpandPlain(text), want) != NULL;
}
static bool Setting(const char* key, const char* value) {
    char now[128];
    const bool have = EdSettingValue(key, now, sizeof(now));
    if (have == (value != NULL) && (!value || !strcmp(now, value))) return true;
    fprintf(stderr, "ayar %s = %s\n", key, have ? now : "(yok)");
    return false;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-gamepad-%lu", base, GetCurrentProcessId());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    ed_open_dry = true;
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest) && EdReadyScreens() > 0);
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    {
        const int who = EdNewContent(MAG_CONTENT_CHARACTER, "nermin");
        CHECK(who >= 0 && EdNewDialogue("ev", who) >= 0);
    }
    CHECK(EdSetSettingKey("pause", "@ui.pause") && EdAddGameName("kullandi", true));
    wchar_t path[1300];
    CHECK(MagEditorAssetPath(ed.project.entries[room].file, path, 1300) &&
          EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 1600 1000 222B32 700 420\nprop masa 760 440 40 30 AA8855\non masa use Kullandi\n"
                              "prop nermin 1200 440 40 30 AA5588\ntalk nermin @dialogue.ev\n"));
    CHECK(MagEditorAssetPath(ed.project.entries[script].file, path, 1300) &&
          EdWriteText(path, "void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); Fight(); AimMouse(true); }\n"
                            "event Kullandi() { Set(GAME, KULLANDI, 1); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    CHECK(mag_player.active && mag_screen_pause >= 0);
    pad.connected = true;
    // 1) Kol takili ama dokunulmadi: klavye istemleri. Cubuk: sekiz yon, olu bolge.
    CHECK(Play_(3) && MagScreenModal() && Tap(MAG_PAD_A) && Play_(20) && !MagScreenModal() && mag_player.active); // ana menu: Yeni oyun
    Engine_SetButton(&in.keys[KEY_W], true);
    CHECK(Play_(1));
    Engine_SetButton(&in.keys[KEY_W], false);
    CHECK(Play_(3) && !mag_pad.used && Says("{key use}", "E") && Says("{key move}", "W"));
    f32 x = mag_player.x, y = mag_player.y;
    pad.lx = 0.2f;
    CHECK(Play_(10) && mag_player.x == x && !mag_pad.used);
    pad.lx = -1;
    CHECK(Play_(20) && mag_player.x < x - 10 && mag_player.y == y && mag_pad.used && Engine_PadHolds(KEY_A) && !Engine_PadHolds(KEY_W));
    { // cubuk az itilince yavas, serbest yonde; geri sarinca ayni yer (Eksikler 19)
        const f32 full = (x - mag_player.x) / 20;
        const f32 from = mag_player.x;
        pad.lx = -0.5f;
        CHECK(Play_(20));
        const f32 slow = (from - mag_player.x) / 20;
        CHECK(slow > full * 0.3f && slow < full * 0.75f && mag_player.y == y);
        const f32 ax = mag_player.x, ay = mag_player.y;
        pad.lx = 0.9397f, pad.ly = 0.342f; // 20 derece asagi
        CHECK(Play_(20));
        const f32 dx = mag_player.x - ax, dy = mag_player.y - ay;
        CHECK(dx > 20 && fabsf(dy / dx - tanf(20 * 0.01745329f)) < 0.02f && mag_direction == 2);
        const f32 at_x = mag_player.x, at_y = mag_player.y;
        const i64 now = ReplayStep();
        CHECK(ReplaySeek(now - 15) && Pump() && mag_player.x != at_x && ReplaySeek(now) && Pump() && mag_player.x == at_x && mag_player.y == at_y);
        CHECK(ReplayFork() && Pump());
        pad.lx = -1, pad.ly = 0;
        CHECK(Play_(12));
        pad.lx = pad.ly = 0;
        CHECK(Play_(2));
        y = mag_player.y;
    }
    x = mag_player.x;
    pad.lx = 0.7f, pad.ly = 0.7f;
    CHECK(Play_(20) && mag_player.x > x + 5 && mag_player.y > y + 5);
    pad.lx = pad.ly = 0;
    CHECK(Play_(2) && !Engine_PadHolds(KEY_A) && !in.keys[KEY_D].is_down);
    // 2) Istemler kolun dugmesini yazar; fare imleci gizlenir; klavyeye dokununca geri doner.
    CHECK(Says("{key use}", "A") && Says("{key move}", MagText(MSG_PAD_STICK)) && Says("{key attack}", "X") && Engine_CursorHidden());
    CHECK(!strcmp(MagInputLabel(INPUT_USE), "A"));
    Engine_SetButton(&in.keys[KEY_W], true);
    CHECK(Play_(1) && !mag_pad.used && Says("{key use}", "E") && !Engine_CursorHidden());
    Engine_SetButton(&in.keys[KEY_W], false);
    CHECK(Play_(2));
    // 3) A kullanir.
    CHECK(Set(PLAYER, X, 725) && Set(PLAYER, Y, 400) && Play_(2));
    CHECK(Tap(MAG_PAD_A) && Get(GAME, MagGameValueId("kullandi")) == 1);
    // 4) X saldirir; fareyle nisan alan oyunda nisan sag cubuga, yoksa yurunen yone.
    pad.rx = 1;
    CHECK(Play_(2) && in.mouse_inside && in.mouse_x > (mag_player.x - MagRenderCameraX()) * MagCameraZoom() + 100);
    pad.rx = 0;
    CHECK(mag_attack_cooldown <= 0 && Tap(MAG_PAD_X) && mag_attack_cooldown > 0);
    CHECK(Play_(60));
    // 5) START duraklatir; ekranda A secer, B geri; asagi basili tutunca odak ilerlemeye devam eder; oyuncu yurumez.
    CHECK(Tap(MAG_PAD_START) && MagScreenModal());
    x = mag_player.x;
    const int focus = mag_screen.focus[mag_screen.count - 1];
    pad.ly = 1;
    CHECK(Play_(3) && mag_screen.focus[mag_screen.count - 1] != focus);
    const int second = mag_screen.focus[mag_screen.count - 1];
    CHECK(Play_(20) && mag_screen.focus[mag_screen.count - 1] == second); // tek adim
    CHECK(Play_(14) && mag_screen.focus[mag_screen.count - 1] != second); // basili: ilerler
    pad.ly = 0;
    CHECK(Play_(2) && mag_player.x == x && !in.mouse_inside);
    CHECK(Tap(MAG_PAD_B) && !MagScreenModal() && Play_(5) && !MagScreenModal());
    // Konusma: A konusturur ve ilerletir, Y gecmisi acar, B kapatir; B basili hizli gecme tusudur.
    CHECK(Set(PLAYER, X, 1165) && Set(PLAYER, Y, 400) && Play_(2) && Tap(MAG_PAD_A) && TalkActive() && Says("{key tab}", "Y"));
    pad.buttons = 1u << MAG_PAD_B;
    CHECK(Play_(1) && Engine_PadHolds(KEY_CTRL) && !Engine_PadHolds(KEY_ESCAPE));
    pad.buttons = 0;
    CHECK(Play_(1) && Tap(MAG_PAD_Y) && MagFlowOpen() && Tap(MAG_PAD_B) && !MagFlowOpen() && TalkActive());
    for (int i = 0; i < 20 && TalkActive(); ++i) CHECK(Tap(MAG_PAD_A) && Play_(30));
    CHECK(!TalkActive());
    // 6) Kol cikinca oyun duraklar; geri takilinca tuslar temiz.
    pad.lx = 1;
    CHECK(Play_(3) && Engine_PadHolds(KEY_D));
    pad.connected = false;
    CHECK(Play_(2) && MagScreenModal() && !Engine_PadHolds(KEY_D) && !in.keys[KEY_D].is_down && !in.keys[KEY_ESCAPE].is_down);
    pad.connected = true, pad.lx = 0;
    CHECK(Play_(2) && Tap(MAG_PAD_B) && !MagScreenModal());
    // 7) Titresim: hasarda; secenek kapatir.
    CHECK(Tap(MAG_PAD_LS) && mag_pad.used);
    mag_hud.hurt = 1;
    CHECK(Engine_PadRumble() > 0.8f);
    mag_options[OPTION_RUMBLE] = 0;
    CHECK(Engine_PadRumble() == 0);
    mag_options[OPTION_RUMBLE] = 100;
    mag_hud.hurt = 0;
    // 8) Tus atamasi: oyuncu 'kullan' tusunu degistirse de A kullanir.
    CHECK(Set(GAME, MagGameValueId("kullandi"), 0) && Bind(INPUT_USE, KEY_G) && Set(PLAYER, X, 725) && Set(PLAYER, Y, 400) && Play_(2));
    CHECK(Tap(MAG_PAD_A) && Get(GAME, MagGameValueId("kullandi")) == 1 && Says("{key use}", "A"));
    EdStop();
    // 9) Ayarlar: hatali dugme ve is reddedilir; olmayan yetenek denetimde uyari; kapatma.
    CHECK(!EdSetSettingKey("pad_q", "use") && !EdSetSettingKey("pad_a", "a/b") && !EdSetSettingKey("gamepad", "belki"));
    CHECK(EdSetSettingKey("pad_y", "use") && EdSetSettingKey("pad_a", "none") && EdSetSettingKey("menu", NULL) && EdOpenRoom(room) && EdPlay(1280, 720));
    memset(&in, 0, sizeof(in)), memset(&pad, 0, sizeof(pad));
    pad.connected = true;
    CHECK(Set(PLAYER, X, 725) && Set(PLAYER, Y, 400) && Play_(2) && Tap(MAG_PAD_A) && Get(GAME, MagGameValueId("kullandi")) == 0);
    CHECK(Tap(MAG_PAD_Y) && Get(GAME, MagGameValueId("kullandi")) == 1 && Says("{key use}", "Y"));
    EdStop();
    CHECK(EdSetSettingKey("gamepad", "false") && EdOpenRoom(room) && EdPlay(1280, 720));
    memset(&in, 0, sizeof(in));
    pad.lx = 1;
    CHECK(Play_(5) && !mag_pad.used && !Engine_PadHolds(KEY_D));
    EdStop();
    CHECK(EdSetSettingKey("gamepad", NULL) && EdSetSettingKey("pad_a", NULL) && EdSetSettingKey("pad_y", "isinlan"));
    ed.links_stale = true;
    EdRefreshLinks();
    bool told = false;
    for (int i = 0; i < ed_problem_count; ++i) told = told || strstr(ed_problems[i].say, "isinlan") != NULL;
    CHECK(told);
    CHECK(EdSetSettingKey("pad_y", NULL));
    // 10) Editor: UI rolunde Oyunun ayarlari -> OYUN KOLU: tek secimle dugme degisir, varsayilana donunce satir silinir.
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700u * 1000u, 4);
    CHECK(target.memory);
    ShOpenRole(SH_ROLE_UI);
    Frame(&none), Frame(&none);
    CHECK(Press("ui.game", 0) && uiv.game);
    CHECK(Secenek("ug.padkey", MAG_PAD_X, "Kullan") && Setting("pad_x", "use") && Shot(L"build\\pad-settings.png"));
    CHECK(Secenek("ug.padkey", MAG_PAD_X, "Saldır") && Setting("pad_x", NULL));
    CHECK(Secenek("ug.padkey", MAG_PAD_RS, "Tuş: G") && Setting("pad_rs", "g") && Secenek("ug.padkey", MAG_PAD_RS, "(boş)") && Setting("pad_rs", NULL));
    CHECK(Secenek("ug.pad", 0, "Kapalı") && Setting("gamepad", "false") && Secenek("ug.pad", 0, "Kullanılır") && Setting("gamepad", NULL) && shu.overflow == 0);
    // 11) Bu bilgisayarda kol yoksa okuma bos doner, cokmez.
    const EnginePad real = Win32PadRead();
    Win32PadRumble(0);
    CHECK(real.lx >= -1 && real.lx <= 1);
    printf("PASS: %d checks; the pad drives the game, screens and talks through keys, prompts follow the device, unplugging pauses, buttons are remapped from settings.\n", checks);
    return 0;
}
