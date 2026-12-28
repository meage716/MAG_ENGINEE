// Hazir paketlerin birlesme dosyasi: proje, ses, kamera, animasyon, duvarlar, UI, kesif, odalar, envanter, mini oyunlar, dovus,
// oynanis, gorunum ve ayarlar burada sirayla eklenir. Paketlerin kare basi/sonu (MagBeginPackages, MagEndPackages, MagDrawPackages) da burada.
#include "packages.h"
#include "../mag_tools.h"
#include "../mag_engine.h"
#include "internal.h"
#include <math.h>
#include "stats.h" // stat, hasar turu, guclenme, yetenek tanimlari (Eksikler 6)
#include "regions.h" // kosullu nesneler, bolgeler (Eksikler 16)
#include "mirror.h" // ayna ve su yansimasi (Eksikler 16)
#include "boss.h" // dusmanin saldirilari ve evreleri, arena (Eksikler 16)
#include "awards.h" // basarimlar (Eksikler 19)
#include "companions.h" // yoldaslar (Eksikler 19)
#include "project.c"
#include "v2_state.c"
#include "narrative_state.h"
#include "tale.h" // oynayis sayaclari, tus istemi, yakindan bakma, defter (Eksikler 7)
#include "talk_flow.h" // konusma gecmisi, kendiliginden ilerleme, sureli secenek, satirin sesi (Eksikler 18)
#include "captions.h" // ses altyazisi (Eksikler 19)
#include "cinema.h" // ara sahne: katmanlar, zaman cizelgesi (Eksikler 8)
#include "obstacles.h"
#include "tilemap.h"
#include "translation.c"
#include "room_text.c" // oda metni: butun okuyucular buradan (Eksikler 16)
#include "audio.c"
static bool MagValidateAudio(const MagAudioState* state, char (*bindings)[256]);

// Paket durumu motorundur; oyun yalniz ayarlari ve davranis taleplerini verir.
typedef struct {
    bool active, grounded, walk, run, jump;
    f32 x, y, vy, width, height, walk_speed, run_speed, jump_height, ground;
    u32 color;
    int palette; // PALETTE (28.4)
    bool unreflected; // REFLECTION 0 (Eksikler 16)
} MagPlayer;
static MagPlayer mag_player;
static bool mag_cutscene; // ara sahne kilidi (Cutscene)
static int mag_world_w, mag_world_h;
static u32 mag_background = 0x00111111, mag_color = 0x00D9E2EF;
static f32 mag_button_w = 230, mag_button_h = 42;
static bool mag_restart;
static bool mag_start_only; // MagSimulate Start'tan sonra doner (save_portable.c: guncellenen oyunda kayit yukleme)
static StoryState mag_story = {0, 1};
static bool mag_platform; // eski platform paketi kaldirildi; kayit duzeni icin her zaman false
static void MagResetCombatRoom(void);
static void MagTickBehavior(f32 dt);
static void MagResetJobs(void);
static void MagRemoveEnemy(int index);
static void MagTickObjects(f32 dt);
static void MagTickCombat(f32 dt);
static bool MagPlayerBlink(void); // combat.c
static bool MagDrawEnemy(int object);
static bool MagCombatCanWalk(void);
static void MagDrawAttack(void);
static bool MagCombatSwinging(void);
static void MagResetLayout(void);
static void MagTickCharacterAnimations(f32 dt, f32 dx, f32 dy);
#include "acoustics.h" // odanin yankisi, duvar arkasindan bogukluk (Eksikler 18)
#include "comfort.h" // oyuncu secenekleri, gosterge, olum ekrani, imlec (Eksikler 9)
#include "camera.c"
#include "combat_feedback.c"
#include "animag.c"
#include "spots.h" // efektler, kare kayitlari (Eksikler 5)
#include "animation.c"
#include "walls.c" // oda duvarlari: stil, doku, 3B hissi (25.4e)
static bool MagUIConsumeClick(f32 x, f32 y, f32 w, f32 h);
static f32 MagUIPressX(void);
static bool MagCombatMouseAvailable(void);
#include "utf8.c"
static u32 mag_ui_accent;
#include "ui_layout.c"
#include "ui.c"
#include "exploration.c"
#include "rooms.c"

#include "inventory.c"
#include "item_data.c"
#include "minigames.c"
#include "gameplay_state.h"
#include "combat.c"
#include "gameplay.c"
#include "actions.c"
#include "world_motion.c"
#include "physics.c" // govdeler, itme, alan kuvvetleri (27.7)
#include "obstacles.c" // alcak engel, cukur, kacis yolu, kirilabilir nesne (Eksikler 4)
#include "layout.c"
#include "look.c"
#include "spots.c" // noktada efekt, kare sesi ve efekti, uzayan silah (Eksikler 5)
#include "stats.c" // statlar, hasar, guclenme, sersemletme, yetenekler (Eksikler 6)
#include "regions.c" // kosullu nesneler, bolgeler (Eksikler 16)
#include "boss.c" // saldirilar, evreler, arena (Eksikler 16)
#include "settings.c"
#include "game_state.c"
#include "timing.c"

static bool MagCanLoadProject(void) {
    return !mag_player.active && !mag_room_current && !mag_room_pending && !mag_room_building;
}

void MagResetPackages(int width, int height) {
    mag_world_view = false;
    MagResetActions();
    MagResetAudio();
    MagResetNarrative();
    MagResetGameState();
    MagResetTiming();
    MagResetV2();
    mag_settings_error[0] = 0;
    mag_world_w = mag_view_w = width;
    mag_world_h = mag_view_h = height;
    mag_camera_x = mag_camera_y = 0;
    mag_camera_scale = mag_camera_zoom_now = 1;
    mag_camera_zoom_room = INT_MIN;
    mag_camera_follow = false;
    mag_camera_pan.active = false;
    mag_cutscene = false;
    MagPresentReset();
    mag_font_default[0] = 0;
    mag_language[0] = 0;
    MagScreenClear();
    MagKitClear();
    mag_capacity_error[0] = 0;
    memset(&mag_look, 0, sizeof(mag_look));
    memset(&mag_fx, 0, sizeof(mag_fx));
    memset(&mag_atmos, 0, sizeof(mag_atmos));
    memset(&mag_tension, 0, sizeof(mag_tension));
    memset(&mag_tile_state, 0, sizeof(mag_tile_state));
    mag_look_error[0] = 0;
    mag_view_upscale = 0;
    mag_art_smooth = 0;
    memset(&mag_talk_look, 0, sizeof(mag_talk_look));
    memset(mag_windows, 0, sizeof(mag_windows)); // motor pencereleri (27.5g)
    memset(mag_text_custom, 0, sizeof(mag_text_custom)); // projenin motor yazilari (ayar text)
    mag_combat_hud_off = false;
    mag_hurt_guard = 0.5f;
    mag_hurt_blink = false;
    mag_fall_damage = 10;
    mag_fall_sound[0] = 0;
    memset(mag_kept, 0, sizeof(mag_kept));
    mag_kept_count = 0;
    mag_room_pending = mag_room_current = NULL;
    mag_room_building = false;
    mag_platform = false;
    mag_room_x = mag_room_y = mag_wall = mag_wall_top = mag_wall_bottom = 0;
    mag_fade_seconds = mag_fade_amount = 0;
    mag_fade_phase = 0;
    mag_room_error[0] = 0;
    mag_travel_pending = false;
    MagResetExploration();
    MagResetInventory();
    MagResetUI();
    MagResetMinis();
    MagResetCombat();
    MagResetStats(); // Eksikler 6
    MagRegionsReset(); // Eksikler 16
    MagMoveSetsReset();
    MagResetTale(); // Eksikler 7
    MagResetFlow(); // Eksikler 18
    MagResetCaptions(); // Eksikler 19
    MagResetAwards();
    MagResetParty();
    MagResetCinema(); // Eksikler 8
    MagResetComfort(); // Eksikler 9
    mag_talk_cancel = true;
    MagResetFeedback();
    MagResetAnimation();
    mag_player.active = mag_player.grounded = false;
    mag_player.walk = mag_player.run = mag_player.jump = false;
    mag_player.x = mag_player.y = mag_player.vy = 0;
    mag_player.width = 30;
    mag_player.height = 40;
    mag_player.walk_speed = 240;
    mag_player.run_speed = 420;
    mag_player.jump_height = 90;
    mag_player.ground = height > 80 ? (f32)height - 80 : (f32)height;
    mag_player.color = 0x006AE4DE;
    mag_background = 0x00111111;
    mag_color = 0x00D9E2EF;
    mag_button_w = 230;
    mag_button_h = 42;
    mag_story = (StoryState){0, 1};
}

void Background(u32 color) {
    mag_background = color;
    Clear(color);
}
void MagColor(u32 color) {
    mag_color = color;
}

bool Player(f32 x, f32 y) {
    if (mag_world_w <= 0 || mag_world_h <= 0 || mag_player.width > mag_world_w || mag_player.height > mag_world_h ||
        !isfinite(x) || !isfinite(y) || fabsf(x) > 1000000 || fabsf(y) > 1000000)
        return false;
    mag_player.active = true;
    mag_player.x = x;
    mag_player.y = y;
    mag_player.vy = 0;
    return true;
}
bool MagPlayerSize(f32 width, f32 height) {
    if (!isfinite(width) || !isfinite(height) || width <= 0 || height <= 0 || width + 2 * mag_wall > mag_world_w ||
        height + mag_wall_top + mag_wall_bottom > mag_world_h || height < 10 || height > 320)
        return false;
    if (mag_player.active) {
        f32 x = mag_player.x + (mag_player.width - width) * 0.5f;
        f32 y = mag_player.y + mag_player.height - height;
        if (x < mag_wall || y < mag_wall_top || x + width > mag_world_w - mag_wall || y + height > mag_world_h - mag_wall_bottom)
            return false;
        for (int i = 0; i < mag_prop_count; ++i)
            if (MagBlocksGroup(i, GROUP_ACTOR) && Overlap(x, y + height * 0.8f, width, height * 0.2f, mag_props[i].x,
                                                          mag_props[i].y, mag_props[i].w, mag_props[i].d))
                return false;
        mag_player.x = x;
        mag_player.y = y;
    }
    mag_player.width = width;
    mag_player.height = height;
    return true;
}
bool MagPlayerScale(f32 scale) {
    if (!isfinite(scale) || scale < 0.25f || scale > 8) return false;
    return MagPlayerSize(30 * scale, 40 * scale);
}
void MagPlayerColor(u32 color) {
    mag_player.color = color;
}
bool MagWalkSpeed(f32 speed) {
    if (!isfinite(speed) || speed < 0 || speed > 10000) return false;
    mag_player.walk_speed = speed;
    return true;
}
bool MagRunSpeed(f32 speed) {
    if (!isfinite(speed) || speed < 0 || speed > 10000) return false;
    mag_player.run_speed = speed;
    return true;
}
void Walk(void) {
    mag_player.walk = true;
}
void Run(void) {
    mag_player.run = true;
}
f32 MagPlayerX(void) {
    return mag_player.active ? mag_player.x : 0;
}
f32 MagPlayerY(void) {
    return mag_player.active ? mag_player.y : 0;
}
bool Hit(f32 x, f32 y, f32 width, f32 height) {
    return mag_player.active && Overlap(mag_player.x, mag_player.y, mag_player.width, mag_player.height, x, y, width, height);
}
void RestartGame(void) {
    mag_restart = true;
}
bool MagTakeRestart(void) {
    bool requested = mag_restart;
    mag_restart = false;
    return requested;
}
u32 MagBackground(void) {
    return mag_background;
}
bool MagStory(u32 initial_stage) {
    return Engine_InitStory(&mag_story, initial_stage);
}
bool MagStoryTimeTo(i64 target_ms) {
    return Engine_AdvanceStoryTo(&mag_story, target_ms);
}
bool MagStoryStageSet(u32 stage_id) {
    return Engine_SetStoryStage(&mag_story, stage_id);
}
i64 MagStoryTime(void) {
    return mag_story.time_ms;
}
u32 MagStoryStage(void) {
    return mag_story.stage_id;
}

void MagBeginPackages(void) {
    mag_attack_request = mag_dodge_request = false;
    mag_inventory_visible = false;
    if (!MiniActive()) MagBeginUI();
    MagBeginExploration();
    mag_player.walk = mag_player.run = mag_player.jump = false;
}

void MagEndPackages(f32 dt) {
    MagEndExploration(Clamp(dt, 0, 0.05f));
}
static void MagDrawPackages(void) {
    MagDrawExploration();
}
