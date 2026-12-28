// Oyuncunun kayit deneyimi (Eksikler 17): surumde (gelistirici tuslari kapali) yukleme oyunu durdurmaz, ekranda gelistirici metni
// yok; kaydedilirken, kaydedilince ve kayit acilamayinca motorun kendi, degistirilebilir bildirimi (window_save) cikar.
#include "test_runtime.h"
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n[%s] [%s] [%s]\n",__LINE__,#e,Error(),MagSaveError(),SaveStatus()); return 1; } } while(0)
void Start(void) {
    SaveIdentity("player-save-test");
    (void)RoomSize(640, 360);
}
void Game(void) { PlayerControl(); }
static u32 pixels[640 * 360];
static GameOffscreenBuffer buffer = {pixels, 640, 360, 2560};
static GameInput input;
static void Frames(int n) {
    for (int i = 0; i < n; ++i) Engine_TimeFrame(&buffer, &input, 1.0f / 60.0f);
}
static int seen[MSG_COUNT];
static bool Said(int msg) { // son karede bu bildirim cizildi mi
    for (int i = 0; i < mag_ui_hit_count; ++i)
        if (mag_ui_hits[i].kind == 4 && mag_ui_hits[i].id == msg && mag_ui_hits[i].asset == MAG_WIN_SAVE) return true;
    return false;
}
static bool Wait(void) {
    memset(seen, 0, sizeof(seen));
    for (int i = 0; i < 4000; ++i) {
        Frames(1);
        for (int m = 0; m < MSG_COUNT; ++m) seen[m] += Said(m);
        if (!SaveBusy() && !mag_v2_request) return Frames(1), true; // bildirim bittikten sonraki karede
        Sleep(1);
    }
    return false;
}
static bool Green(void) { // gelistiricinin yesil/kirmizi satiri (sol, alttan 104 piksel)
    for (int y = 360 - 130; y < 360 - 80; ++y)
        for (int x = 0; x < 300; ++x)
            if ((pixels[y * 640 + x] & 0xFFFFFF) == 0x85E6A0 || (pixels[y * 640 + x] & 0xFFFFFF) == 0xF26B7A) return true;
    return false;
}
int main(void) {
    int checks = 0;
    MagTimeControls(false);
    Frames(20);
    CHECK(mag_game_ticks == 20 && !Said(MSG_SAVED) && !Green());
    CHECK(SaveGame("bir") && Wait() && !MagSaveError()[0] && Said(MSG_SAVED) && !Green());
    Frames(30);
    const long long before = (long long)mag_game_ticks;
    CHECK(LoadGame("bir") && Wait() && !MagSaveError()[0] && !Green());
    const long long loaded = (long long)mag_game_ticks;
    CHECK(loaded < before);
    Frames(30);
    CHECK((long long)mag_game_ticks >= loaded + 29 && !mag_time_paused); // yukleyince oyun surer (F5 beklemez)
    // Olmayan kayit: oyun surer, oyuncu nedenini gorur.
    CHECK(LoadGame("yok") && Wait() && MagSaveError()[0] && Said(MSG_LOAD_FAILED) && !Green());
    const long long failed = (long long)mag_game_ticks;
    Frames(10);
    CHECK((long long)mag_game_ticks == failed + 10);
    // Bildirim ayarla gizlenir ve tasinir.
    CHECK(MagWindowId("save") == MAG_WIN_SAVE && MagWindowParse("hide", &mag_windows[MAG_WIN_SAVE]));
    CHECK(SaveGame("iki") && Wait() && !Said(MSG_SAVED));
    memset(&mag_windows[MAG_WIN_SAVE], 0, sizeof(mag_windows[MAG_WIN_SAVE]));
    Frames(1);
    CHECK(Said(MSG_SAVED));
    // Ayni yazi Say kutusunda duruyorsa iki kez yazilmaz.
    CHECK(Say(MagText(MSG_SAVED)));
    Frames(1);
    CHECK(!Said(MSG_SAVED));
    // Gelistirici kipinde ayrinti satiri durur ve yukleme sonrasi zaman bekler.
    MagTimeControls(true);
    CHECK(LoadGame("bir") && Wait() && !MagSaveError()[0]);
    const long long held = (long long)mag_game_ticks;
    Frames(10);
    CHECK((long long)mag_game_ticks == held && mag_time_paused && Green());
    MagTimeControls(false);
    Frames(10);
    CHECK((long long)mag_game_ticks == held + 10);
    printf("PASS: %d checks - player saves and loads, the game goes on, own notices\n", checks);
    return 0;
}
