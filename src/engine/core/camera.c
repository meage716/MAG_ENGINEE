// Kamera ve oda cercevesi: gorus alani, kamera konumu/olcegi, CameraPan, oda boyutu ve duvar sinirlari, oda gecisi (RoomFade).
// Buradaki degiskenlerin cogu oyun durumudur (state_regions.inc); packages.c icinden birlesir, rooms.c ve exploration.c kullanir.
static int mag_view_w, mag_view_h;
static f32 mag_camera_x, mag_camera_y;
static f32 mag_camera_impact_x, mag_camera_impact_y;
static f32 MagRenderCameraX(void) {
    return mag_camera_x + mag_camera_impact_x;
}
static f32 MagRenderCameraY(void) {
    return mag_camera_y + mag_camera_impact_y;
}
static bool mag_camera_follow;
// Kamera kaydirma (Asama 20.2): CameraPan baslangictan hedefe oyun tikleriyle dogrusal gider; Get(CAMERA, MOVING) surerken 1.
static struct {
    bool active;
    f32 x0, y0, x1, y1;
    int tick, ticks;
} mag_camera_pan;
static f32 mag_room_x, mag_room_y, mag_wall, mag_wall_top, mag_wall_bottom; // mag_wall yanlar; ust ve alt ayri (25.4e)
static f32 mag_fade_seconds, mag_fade_amount;
static int mag_fade_phase;
static char mag_room_error[256];
static f32 MagBodyScale(void) {
    return mag_player.height / 40.0f;
}
// Kamera olcegi (25.4d): kodla Set(CAMERA, ZOOM) (mag_camera_scale) x odanin/kamera bolgesinin olcegi; gorunen olcek
// (mag_camera_zoom_now) hedefe yumusakca gider (MagCameraZoomTick, tilemap.c). Ikisi de durumdadir.
static f32 mag_camera_scale = 1, mag_camera_zoom_now = 1;
static int mag_camera_zoom_room = INT_MIN; // gorunen olcegin ait oldugu oda (degisince hemen hedefe)
f32 MagCameraZoom(void) {
    return mag_camera_zoom_now / MagBodyScale();
}
bool MagTransitioning(void);
static f32 MagViewWorldW(void) {
    return mag_view_w / MagCameraZoom();
}
static f32 MagViewWorldH(void) {
    return mag_view_h / MagCameraZoom();
}
static void (*mag_room_pending)(void);
static void (*mag_room_current)(void);
static bool mag_room_building;
static void MagUpdateCamera(void) {
    if (mag_camera_follow && mag_player.active) {
        mag_camera_x = mag_player.x + mag_player.width * 0.5f - MagViewWorldW() * 0.5f;
        mag_camera_y = mag_player.y + mag_player.height * 0.5f - MagViewWorldH() * 0.5f;
        MagCameraZoneClamp(&mag_camera_x, &mag_camera_y); // kamera bolgesi (25.4b, tilemap.c)
    }
    mag_camera_x = floorf(Clamp(mag_camera_x, 0, fmaxf(0, mag_world_w - MagViewWorldW())));
    mag_camera_y = floorf(Clamp(mag_camera_y, 0, fmaxf(0, mag_world_h - MagViewWorldH())));
}
void MagCameraFollow(void) {
    mag_camera_follow = true;
    mag_camera_pan.active = false;
    MagUpdateCamera();
}
bool MagCameraAt(f32 x, f32 y) {
    if (!isfinite(x) || !isfinite(y)) return false;
    mag_camera_follow = false;
    mag_camera_x = x;
    mag_camera_y = y;
    MagUpdateCamera();
    return true;
}
f32 MagCameraX(void) {
    return mag_camera_x;
}
f32 MagCameraY(void) {
    return mag_camera_y;
}
bool MagRoomFn(void (*build)(void)) {
    if (!build || mag_room_building || mag_room_pending || mag_fade_phase) return false;
    mag_room_pending = build;
    return true;
}
bool MagInRoomFn(void (*build)(void)) {
    return build && mag_room_current == build;
}
static void MagRoomRect(f32 x, f32 y, f32 w, f32 h, u32 color) {
    f32 zoom = MagCameraZoom();
    Rect((x - MagRenderCameraX()) * zoom, (y - MagRenderCameraY()) * zoom, w * zoom, h * zoom, color);
}

bool MagTransitioning(void) {
    return mag_room_pending != NULL || mag_fade_phase != 0;
}
bool RoomFade(int milliseconds) { // kodda sure milisaniye (23.1); veri dosyalarinda saniye
    if (milliseconds < 0 || milliseconds > 2000 || MagTransitioning()) return false;
    mag_fade_seconds = (f32)milliseconds / 1000.0f;
    return true;
}
bool RoomPosition(f32 x, f32 y) {
    if (!isfinite(x) || !isfinite(y) || fabsf(x) > 1000000 || fabsf(y) > 1000000) return false;
    mag_room_x = x;
    mag_room_y = y;
    return true;
}
const char* MagRoomError(void) {
    return mag_room_error;
}
void RoomWalls(void) {
    if (mag_world_w >= mag_player.width + 64 && mag_world_h >= mag_player.height + 64)
        mag_wall = mag_wall_top = mag_wall_bottom = 32;
    else
        strcpy_s(mag_room_error, sizeof(mag_room_error), "ROOM TOO SMALL FOR WALLS");
}
bool CameraPan(f32 x, f32 y, int milliseconds) {
    if (!isfinite(x) || !isfinite(y) || milliseconds < 0 || milliseconds > 60000) return false;
    int ticks = (milliseconds * 60 + 999) / 1000;
    if (!ticks) {
        mag_camera_pan.active = false;
        return MagCameraAt(x, y);
    }
    mag_camera_follow = false;
    mag_camera_pan.active = true;
    mag_camera_pan.x0 = mag_camera_x;
    mag_camera_pan.y0 = mag_camera_y;
    mag_camera_pan.x1 = x;
    mag_camera_pan.y1 = y;
    mag_camera_pan.tick = 0;
    mag_camera_pan.ticks = ticks;
    return true;
}
static void MagTickCameraPan(void) {
    if (!mag_camera_pan.active) return;
    f32 t = (f32)++mag_camera_pan.tick / (f32)mag_camera_pan.ticks;
    if (t >= 1) {
        t = 1;
        mag_camera_pan.active = false;
    }
    mag_camera_x = mag_camera_pan.x0 + (mag_camera_pan.x1 - mag_camera_pan.x0) * t;
    mag_camera_y = mag_camera_pan.y0 + (mag_camera_pan.y1 - mag_camera_pan.y0) * t;
    MagUpdateCamera();
}
