// Dosya: src/engine/mag_engine.h
#ifndef MAG_ENGINE_H
#define MAG_ENGINE_H

#include <stdio.h>
#include "mag_types.h"

// --- Hikaye Zamani (cizim hizindan bagimsiz) ---
typedef struct {
    i64 time_ms;
    u32 stage_id;
} StoryState;

// --- Girdi (Input) Sistemi ---
#define MAG_KEY_SLOTS 64
typedef struct {
    bool is_down;
    bool was_down;
    bool pressed;
    bool released;
} ButtonState;

typedef struct {
    // Tuslar MagKey sirasiyla keys[] dizisindedir; adli alanlar ayni bellege bakar.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4201)
#endif
    union {
        ButtonState keys[MAG_KEY_SLOTS];
        struct {
            ButtonState w, a, s, d, r, p, space, up, down, left, right, escape, shift, e, f;
            ButtonState one, two, three, four, mouse_left, tab, enter;
        };
    };
#ifdef _MSC_VER
#pragma warning(pop)
#endif
    f32 mouse_x, mouse_y;
    f32 mouse_press_x, mouse_press_y;
    bool mouse_inside, mouse_press_inside;
    bool focused;
    ButtonState time_pause, time_back, time_next, time_branch, time_reset;
    uint64_t story_choice;
    u32 story_tagged;
    ButtonState combat_view;
    ButtonState time_swap, time_previous_event, time_next_event;
    u32 move_percent, move_angle; // kolun cubugu: yurume hizi 1..100 ve yonu (derece, 0 sag, 90 asagi); 0: cubuk yok (gamepad.c)
} GameInput;

// Oyun kolu: platform doldurur, motor tuslara cevirir (core/gamepad.c). Cubuklar -1..1 (asagi arti), tetikler 0..1.
enum {
    MAG_PAD_A,
    MAG_PAD_B,
    MAG_PAD_X,
    MAG_PAD_Y,
    MAG_PAD_LB,
    MAG_PAD_RB,
    MAG_PAD_LT,
    MAG_PAD_RT,
    MAG_PAD_BACK,
    MAG_PAD_START,
    MAG_PAD_LS,
    MAG_PAD_RS,
    MAG_PAD_UP,
    MAG_PAD_DOWN,
    MAG_PAD_LEFT,
    MAG_PAD_RIGHT,
    MAG_PAD_BUTTONS
};
typedef struct {
    bool connected;
    unsigned buttons; // 1 << MAG_PAD_*
    f32 lx, ly, rx, ry, lt, rt;
} EnginePad;
void Engine_PadInput(GameInput* input, const EnginePad* pad, f32 dt); // klavye ve fareden sonra, her karede
bool Engine_PadHolds(int key); // tusu su an kol tutuyor (yoklamali platform birakmasin)
f32 Engine_PadRumble(void); // 0..1

// Platform baglantisi: kenarlar bir kare boyunca birikir.
void Engine_BeginInputFrame(GameInput* input);
void Engine_SetButton(ButtonState* button, bool down);
void Engine_ReleaseInput(GameInput* input);
void Engine_MapPointer(GameInput* input, int x, int y, int client_w, int client_h, int game_w, int game_h);
// Pencerede oyun alani: x, y, genislik, yukseklik (oran korunur; ayar "upscale integer" tam sayi kat). Asama 22.4a.
void Engine_ViewRect(int client_w, int client_h, int game_w, int game_h, int rect[4]);
void Engine_SetMouseLeft(GameInput* input, bool down);

// --- Çizim Alanı (Buffer) ---
typedef struct {
    void* memory;
    int width;
    int height;
    int pitch;
} GameOffscreenBuffer;
// Oyun cikis istedi (QuitGame ya da UI 'quit' eylemi): platform dongusu kapanir (Asama 21.4).
bool Engine_QuitRequested(void);
bool Engine_EscapeUsed(void); // Esc oyunun mu (duraklatma ekrani, acik ekran, belge); degilse pencere kapanir
bool Engine_CursorHidden(void); // oyun kendi imlecini ciziyor
int Engine_Fullscreen(void); // oyuncunun secimi: 1 tam ekran, 0 pencere, -1 secmedi
void Engine_SetFullscreen(bool on); // Alt+Enter: secenek pencereyle ayni kalir

// ============================================================================
// MOTOR API (Oyun Geliştiricisine Sunulan Araçlar)
// ============================================================================
void Engine_ClearBackground(GameOffscreenBuffer* buffer, u32 color);
void Engine_DrawRectangle(GameOffscreenBuffer* buffer, f32 min_x, f32 min_y, f32 max_x, f32 max_y, u32 color);

// Sifir asama kimligi gecersizdir. false donen islemler durumu degistirmez.
bool Engine_InitStory(StoryState* story, u32 initial_stage);
bool Engine_AdvanceStoryTo(StoryState* story, i64 target_ms);
bool Engine_SetStoryStage(StoryState* story, u32 stage_id);

// ============================================================================
// OYUN DÖNGÜSÜ İMZASI (main_game.c içinde kodlanacak, Platform tarafından çağrılacak)
// ============================================================================
void GameUpdateAndRender(GameOffscreenBuffer* buffer, GameInput* input, f32 delta_time);
void Engine_TimeFrame(GameOffscreenBuffer* buffer, GameInput* input, f32 delta_time);

// Arac/test arayuzu. Game() 60 Hz'de; Draw oyunu ilerletmez.
#define MAG_FIXED_STEP (1.0f / 60.0f)
bool Engine_Start(int width, int height);
bool Engine_Step(const GameInput* input);
bool Engine_Draw(GameOffscreenBuffer* buffer);
uint64_t Engine_Tick(void);
void Engine_PresentAudio(bool focused);
const char* AudioDeviceError(void);
void Engine_StoreUserSettings(void);
// Oyunun ic cozunurlugu (ayar 'resolution 960x540'), motor baslamadan: data/project.mag'deki ilk ayar dosyasi. Yoksa false.
bool Engine_ProjectResolution(int* w, int* h);
// Oyuncu test kaydi (23.3b): yalniz oyun penceresi cagirir; ayar 'playtest true' ise <exe>\playtest\*.magtest.
void Engine_PlaytestBegin(void);
void Engine_PlaytestFrame(void);
void Engine_PlaytestEnd(void);
// Butun kayitlarda ortak hafiza (tale.c: 'flag x forever', oynayis sayaclari): yalniz oyun penceresi cagirir. Begin oyun
// baslamadan; path NULL: exe'nin yaninda saves\profil.txt.
void Engine_ProfileBegin(const wchar_t* path);
void Engine_ProfileFrame(void);
void Engine_ProfileEnd(void);
// Kaza kurtarma (recovery.c): yalniz oyun penceresi cagirir. Begin gecen oturumdan kalan ilerlemenin zamanini verir (yoksa NULL),
// Answer oyuncunun cevabidir. Crash* cokme raporunu (platform/win32_crash.c) doldurur.
const char* Engine_RecoveryBegin(const wchar_t* folder);
void Engine_RecoveryAnswer(bool resume);
const char* Engine_RealError(void); // Error() gibi, cizilmemis klip uyarisi sayilmaz
void Engine_RecoveryFrame(void);
void Engine_AutosaveFrame(void); // otomatik kayit (ayar autosave); yalniz oyun penceresi
void Engine_RecoveryEnd(void);
bool Engine_RecoveryTurkish(void);
void Engine_CrashDetails(FILE* out);
void Engine_CrashFiles(const wchar_t* report);
// Gelistirme gostergesi: Error() kanalindaki son hatalari ekrana yazar.
void Engine_ErrorOverlay(bool enabled);

#endif // MAG_ENGINE_H
