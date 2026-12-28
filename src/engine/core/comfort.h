// Oyuncu rahatligi ve oyunun cercevesi (Eksikler 9): oyuncunun secenekleri (sarsinti, parlama, gosterge, ipucu, tam ekran),
// gostergenin (HUD) kendiliginden solmasi, hasar parlamasi, olum ekrani, imlec gorseli, ekran acan tuslar, arayuz sesleri.
// Uygulama comfort.c (ayarlardan once) ve screens.c (gosterge). Secenekler oyuncu tercihidir: oyuncu dosyasinda
// (user_settings.c) saklanir; kayit yuklerken degismez, geri sarmada o adimdaki gibi olur; mag_hud adimlarla ilerler.
#ifndef MAG_COMFORT_H
#define MAG_COMFORT_H
// Eksikler 18: AUTO yazi kendiliginden ilerler (0 kapali, 1 yavas, 2 orta, 3 hizli), SKIP hizli gecme okunmamis yazida da calisir,
// TIMER sureli secenek (0 normal, 1 iki kat sure, 2 suresiz), VOICE konusma sesi duzeyi, RUN kosu tusu basilinca acilir / kapanir.
enum {
    OPTION_SHAKE,
    OPTION_FLASH,
    OPTION_HUD,
    OPTION_TIPS,
    OPTION_FULLSCREEN,
    OPTION_INTEGER,
    OPTION_AUTO,
    OPTION_SKIP,
    OPTION_TIMER,
    OPTION_VOICE,
    OPTION_RUN,
    OPTION_RUMBLE, // oyun kolunun titresimi, yuzde
    OPTION_CAPTIONS, // ses altyazisi: 0 kapali, 1 acik (Eksikler 19)
    OPTION_COLOR, // renk korlugu: 0 kapali, 1 kirmizi, 2 yesil, 3 mavi zayif (vision.c)
    OPTION_CONTRAST, // yuksek karsitlik
    OPTION_MARKS, // kullanilabilir seylerde ve dusmanda isaret
    MAG_OPTIONS
};
enum { MAG_HUD_ALWAYS, MAG_HUD_FIGHT, MAG_HUD_HIDDEN }; // OPTION.hud ve ayar hud_show
// Oyun kolunun dugmeleri (ayar dosyasindaki adlar) ve oyunda varsayilan isleri. ability1..8: projenin yetenek sirasi.
static const char* const mag_pad_names[MAG_PAD_BUTTONS] = {"a",    "b",     "x",  "y",  "lb", "rb",   "lt",   "rt",
                                                           "back", "start", "ls", "rs", "up", "down", "left", "right"};
static const char* const mag_pad_defaults[MAG_PAD_BUTTONS] = {"use", "dodge",  "attack", "i",    "ability2", "ability1",
                                                              "run", "attack", "m",      "esc",  "run",      "none",
                                                              "up",  "down",   "left",   "right"};
enum { MAG_HUD_GHOSTS = 16, MAG_OPEN_KEYS = 8 };
static const char* const mag_option_names[MAG_OPTIONS] = {"shake",    "flash", "hud",      "tips",  "fullscreen", "integer",
                                                          "auto",     "skip",  "timer",    "voice", "run",        "rumble",
                                                          "captions", "color", "contrast", "marks"};
static const int mag_option_most[MAG_OPTIONS] = {100, 100, 2, 1, 1, 1, 3, 1, 2, 100, 1, 100, 1, 3, 1, 1};
static int mag_options[MAG_OPTIONS] = {100, 100, -1, 1,   -1, -1, 0, 0,
                                       0,   100, 0,  100, 0,  0,  0, 0}; // -1: oyuncu secmedi, projenin ayari gecerli
static int MagOptionByName(const char* name) {
    for (int i = 0; i < MAG_OPTIONS; ++i)
        if (!strcmp(name, mag_option_names[i])) return i;
    return -1;
}
typedef struct {
    f32 calm, shown; // son hareketten beri gecen sure (sn), gostergenin gorunurlugu 0..1
    f32 hurt; // hasar parlamasi 1..0
    f32 dead; // olumden beri gecen sure (sn)
    int health; // bir onceki adimdaki can
    bool dead_open, ready;
    f32 ghost[MAG_HUD_GHOSTS], hold[MAG_HUD_GHOSTS]; // azalan gostergenin izi (oran) ve bekleme suresi
} MagHudState;
static MagHudState mag_hud;
// Ayar dosyasindan gelenler (durum degil; MagInitialize siler).
static struct {
    char sound[4][64]; // ui_sound_move, ui_sound_press, ui_sound_back, ui_sound_award
    char death[64], cursor[64], cursor_ui[64], cursor_alt[64], alt_when[64], profile[49]; // cursor_alt: kosul tutunca
    int death_ms, hud_show, hud_calm, open_count;
    int autosave; // Eksikler 18: 1 oda degisince, 2 gorev ilerleyince, 3 ikisinde (recovery.c)
    char pad[MAG_PAD_BUTTONS][48]; // ayar pad_<dugme> <eylem|yetenek|tus|none>; bos: varsayilan (gamepad.c)
    bool pad_off;
    int sound_walls; // konumlu ses duvarin arkasindan boguk gelir (acoustics.c)
    int light_walls; // isik gecilmez karoda ve bolme duvarinda durur (light_walls.c)
    int cast_shadows; // isik nesne ve karakterin golgesini yere uzatir, yuzde; 0 kapali (cast_shadows.c)
    int see_through; // oyuncuyu orten nesnenin gorunurlugu yuzde; 0 kapali (exploration.c)
    u32 hurt; // hurt_flash RRGGBB + 1 << 24
    struct {
        int key;
        char ref[64];
    } open[MAG_OPEN_KEYS]; // open_<tus> @ui.x
} mag_ui_config;
static void MagResetComfort(void) {
    static const int defaults[MAG_OPTIONS] = {100, 100, -1, 1, -1, -1, 0, 0, 0, 100, 0, 100, 0};
    memcpy(mag_options, defaults, sizeof(mag_options));
    memset(&mag_hud, 0, sizeof(mag_hud));
    mag_hud.shown = 1;
    memset(&mag_ui_config, 0, sizeof(mag_ui_config));
    mag_ui_config.death_ms = 1500;
    mag_ui_config.hud_calm = 4000;
}
static int MagStickPush(int* angle); // kolun cubugu bu adimda: yuzde 1..100 ya da 0, yon derece (gamepad.c)
static f32 MagShakeScale(void) {
    return (f32)mag_options[OPTION_SHAKE] / 100.0f;
}
static f32 MagFlashScale(void) {
    return (f32)mag_options[OPTION_FLASH] / 100.0f;
}
static void MagUserPreferences(const char* profile); // user_settings.c: oyuncunun dosyasi (yalniz oyun penceresinde)
static int MagOptionRead(int id);
static void MagOptionWrite(int id, int value);
static void MagHudTick(f32 dt); // comfort.c: solma, parlama, olum sayaci
static void MagScreenHudTick(f32 dt); // screens.c: azalan gostergenin izi
static bool MagScreenCond(const char* s, bool* value); // screens.c: GAME.x, HEALTH<30 ...
static f32 MagHudOpacity(void);
static u8 mag_frame_fade; // draw_commands.c: sonraki cizimlerin saydamligi
static void MagFrameOpacity(f32 opacity);
static void MagDrawHurtFlash(void);
static void MagDrawCursor(void);
static bool MagHidesCursor(void);
#endif
