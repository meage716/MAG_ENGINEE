// Sayisal presetler; rastgelelik yok. Kamera yalniz cizim koordinatini etkiler.
#include <limits.h>
static MagHitFeel mag_hit_feel;
static bool mag_hit_camera = true, mag_combat_view;
static f32 mag_hit_stop, mag_hit_pulse, mag_hit_pulse_length;
static int mag_hit_count;
static GameInput mag_hit_pending;
static void MagClearFeedback(void) {
    mag_hit_stop = mag_hit_pulse = mag_hit_pulse_length = 0;
    mag_camera_impact_x = mag_camera_impact_y = 0;
    mag_hit_pending = (GameInput){0};
}
static void MagResetFeedback(void) {
    MagClearFeedback();
    mag_hit_feel = HIT_NONE;
    mag_hit_camera = true;
    mag_combat_view = false;
    mag_hit_count = 0;
}
bool HitFeel(MagHitFeel preset) {
    if (preset < HIT_NONE || preset > HIT_HEAVY) return false;
    mag_hit_feel = preset;
    if (preset == HIT_NONE) MagClearFeedback();
    return true;
}
void HitCamera(bool enabled) {
    mag_hit_camera = enabled;
    if (!enabled) mag_camera_impact_x = mag_camera_impact_y = 0;
}
void MagCombatView(bool enabled) {
    mag_combat_view = enabled;
}
static f32 MagHitPush(bool boss) {
    static const f32 distance[] = {0, 8, 18, 28};
    return distance[mag_hit_feel] * MagBodyScale() * (boss ? 0.3f : 1);
}
static void MagHitFeedback(void) {
    if (mag_hit_count < INT_MAX) ++mag_hit_count;
    if (mag_hit_feel == HIT_NONE) return;
    static const f32 stop[] = {0, 0.025f, 0.045f, 0.065f};
    mag_hit_stop = fmaxf(mag_hit_stop, stop[mag_hit_feel]);
    mag_hit_pulse = mag_hit_pulse_length = 0.16f;
}
static bool MagTickFeedback(f32 dt) {
    if (!isfinite(dt) || dt <= 0 || Talking() || MiniActive() || MagTransitioning()) return false;
    bool stopped = mag_hit_stop > 0;
    dt = fminf(dt, 0.05f);
    mag_hit_stop = fmaxf(0, mag_hit_stop - dt);
    mag_hit_pulse = fmaxf(0, mag_hit_pulse - dt);
    mag_camera_impact_x = mag_camera_impact_y = 0;
    if (mag_hit_camera && mag_hit_pulse > 0) {
        f32 phase = (mag_hit_pulse_length - mag_hit_pulse) * 90;
        f32 amplitude = (f32)mag_hit_feel * mag_hit_pulse / mag_hit_pulse_length / MagCameraZoom() * MagShakeScale();
        mag_camera_impact_x = sinf(phase) * amplitude;
        mag_camera_impact_y = cosf(phase) * amplitude * 0.4f;
    }
    return stopped;
}
