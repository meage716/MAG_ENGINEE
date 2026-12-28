// Sabit sayfa duzeni: satirlar asagi, sol, sag, yukari; sutun 0 bekleme.
#include "../renderer/images.h"
static int mag_actor_image = -1, mag_frame_w = 16, mag_frame_h = 24; // mag_pixel_scale animag.c'de (ondan once)
static int mag_direction, mag_animation_frame;
static f32 mag_animation_fps = 8, mag_animation_clock;
static bool MagSheetFits(int image, int width, int height) {
    const MagImage* p = MagImageAt(image);
    return p && width > 0 && height > 0 && p->width % width == 0 && p->width / width >= 2 && p->height == height * 4;
}
static void MagResetAnimation(void) {
    mag_anim_set_count = 0;
    MAG_CLEAR(mag_player_pose);
    mag_animation_hurt = 0;
    mag_anim_error[0] = mag_anim_warning[0] = 0;
    mag_image_error[0] = 0;
    mag_actor_image = -1;
    mag_frame_w = 16;
    mag_frame_h = 24;
    mag_pixel_scale = 2;
    mag_direction = mag_animation_frame = 0;
    mag_animation_fps = 8;
    mag_animation_clock = 0;
}
bool PlayerSprite(const char* file) {
    int image = MagLoadImage(file);
    if (image < 0) {
        mag_actor_image = -1;
        return false;
    }
    mag_player_pose.enabled = false;
    // Sonradan FrameSize secilebilir; cizici uyumsuz sayfada yer tutucu kullanir.
    mag_actor_image = image;
    mag_animation_clock = 0;
    mag_animation_frame = 0;
    return true;
}
bool FrameSize(int width, int height) {
    if (width < 1 || height < 1 || width > 2048 || height > 512 ||
        (mag_actor_image >= 0 && !MagSheetFits(mag_actor_image, width, height))) {
        strcpy_s(mag_image_error, sizeof(mag_image_error), "INVALID SPRITE FRAME GRID");
        return false;
    }
    mag_frame_w = width;
    mag_frame_h = height;
    mag_animation_clock = 0;
    mag_animation_frame = 0;
    return true;
}
bool AnimationSpeed(f32 fps) {
    if (!isfinite(fps) || fps < 0 || fps > 60) return false;
    mag_animation_fps = fps;
    return true;
}
static void MagAnimate(f32 dx, f32 dy, f32 dt) {
    if (dx || dy) {
        int direction = fabsf(dy) >= fabsf(dx) ? (dy > 0 ? 0 : 3) : (dx > 0 ? 2 : 1);
        if (direction != mag_direction) {
            mag_direction = direction;
            mag_animation_clock = 0;
        }
    }
    if ((!dx && !dy) || !MagSheetFits(mag_actor_image, mag_frame_w, mag_frame_h) || mag_animation_fps == 0) {
        mag_animation_clock = 0;
        mag_animation_frame = 0;
        return;
    }
    const MagImage* image = MagImageAt(mag_actor_image);
    int steps = image->width / mag_frame_w - 1;
    f32 rate = mag_animation_fps;
    if (mag_player.run && MagKeyDown(KEY_SHIFT) && mag_player.walk_speed > 0)
        rate *= Clamp(mag_player.run_speed / mag_player.walk_speed, 0, 8);
    mag_animation_clock = fmodf(mag_animation_clock + dt * rate, (f32)steps);
    mag_animation_frame = 1 + (int)mag_animation_clock;
}
static bool MagDrawActorSprite(void) {
    if (mag_player_pose.enabled)
        return MagDrawPose(&mag_player_pose, mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height,
                           mag_player.width, mag_player.height);
    if (!MagSheetFits(mag_actor_image, mag_frame_w, mag_frame_h)) {
        return false;
    }
    f32 sx = mag_player.width * (32.0f / 30.0f) / mag_frame_w;
    f32 sy = mag_player.height * 1.2f / mag_frame_h;
    sx *= mag_pose_shrink, sy *= mag_pose_shrink;
    f32 zoom = MagCameraZoom();
    f32 x = mag_player.x + mag_player.width * 0.5f - mag_frame_w * sx * 0.5f;
    f32 y = mag_player.y + mag_player.height - mag_frame_h * sy;
    MagDrawImageScaled(mag_actor_image, mag_animation_frame * mag_frame_w, mag_direction * mag_frame_h, mag_frame_w, mag_frame_h,
                       (x - MagRenderCameraX()) * zoom, (y - MagRenderCameraY()) * zoom, sx * zoom, sy * zoom);
    return true;
}
