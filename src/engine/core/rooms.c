// Oda uygulama: MagApplyRoom bekleyen odayi kurar (duvarlar, kamera, gecis), RoomSize, kararma pikselleri (MagFadePixels).
bool RoomSize(int width, int height) {
    if (width < 1 || height < 1 || width > 100000 || height > 100000 || width < mag_player.width + 2 * mag_wall ||
        height < mag_player.height + mag_wall_top + mag_wall_bottom)
        return false;
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_objects[i].active && (mag_props[i].x + mag_props[i].w > width || mag_props[i].y + mag_props[i].d > height))
            return false;
    if (mag_player.active && (mag_player.x < 0 || mag_player.y < 0 || mag_player.x + mag_player.width > width ||
                              mag_player.y + mag_player.height > height))
        return false;
    mag_world_w = width;
    mag_world_h = height;
    MagUpdateCamera();
    return true;
}
// Gelinen kapinin bu odadaki esi ne kadar uygun: dunyada tam karsisindaysa 0; yoksa karsi duvarda duvardaki yeri en yakin
// olan, sonra oteki duvarlar. -1: gelinen odaya donmeyen kapi. Oda buyuyunce ya da "position" eskiyince kapi bozulmaz.
static f32 MagReturnDoorScore(int i) {
    const MagDoor* door = &mag_doors[i];
    if (!door->active || door->target != mag_travel_from || door->room != mag_travel_from_room) return -1;
    const f32 apart = 1 + fabsf(door->offset - mag_travel_offset);
    if ((int)door->side != ((int)mag_travel_side ^ 1)) return 200000.0f * (f32)(1 + (int)door->side) + apart;
    f32 x = mag_room_x, y = mag_room_y;
    if (door->side == SIDE_LEFT || door->side == SIDE_RIGHT) {
        x += door->side == SIDE_RIGHT ? mag_world_w : 0;
        y += door->offset;
    } else {
        x += door->offset;
        y += door->side == SIDE_BOTTOM ? mag_world_h : 0;
    }
    return fabsf(x - mag_travel_x) <= 0.1f && fabsf(y - mag_travel_y) <= 0.1f ? 0 : apart;
}
static bool MagApplyRoom(f32 dt) {
    dt = Clamp(dt, 0, 0.05f);
    if (mag_fade_phase == 2) {
        mag_fade_amount = fmaxf(0, mag_fade_amount - dt / mag_fade_seconds);
        if (mag_fade_amount == 0) mag_fade_phase = 0;
        return false;
    }
    if (mag_room_pending && mag_room_current && mag_fade_seconds > 0 && !MagCinemaCuts()) {
        mag_fade_phase = 1;
        mag_fade_amount = fminf(1, mag_fade_amount + dt / mag_fade_seconds);
        if (mag_fade_amount < 1) return false;
    }
    if (!mag_room_pending) return false;
    void (*build)(void) = mag_room_pending;
    if (mag_room_current) MagRoomEvents(mag_room_id, ON_EXIT);
    MagPartyLeave(); // yoldaslarin cani ve yeri (Eksikler 19)
    mag_room_pending = NULL;
    mag_room_current = build;
    mag_room_id = 0;
    mag_room_title[0] = 0;
    mag_world_w = mag_view_w;
    mag_world_h = mag_view_h;
    mag_wall = mag_wall_top = mag_wall_bottom = mag_room_x = mag_room_y = 0;
    mag_player.active = false;
    mag_player.vy = 0;
    mag_player.walk = mag_player.run = mag_player.jump = false;
    mag_platform = false;
    MagResetExploration();
    MagResetJobs();
    MagResetBindings(true);
    mag_animation_clock = 0;
    mag_animation_frame = mag_direction = 0;
    mag_camera_x = mag_camera_y = 0;
    mag_look.now = mag_look.base; // gorunum: odanin look kayitlari tabanin ustune (22.4a)
    memset(mag_fx.emitters, 0, sizeof(mag_fx.emitters));
    mag_fx.transition = mag_fx.transition_base; // parcaciklar odayla biter (22.4b)
    {
        f32 run_noise = mag_atmos.run_noise;
        memset(&mag_atmos, 0, sizeof(mag_atmos));
        mag_atmos.run_noise = run_noise;
    } // isik, karanlik, sesler odayla biter (22.5a)
    mag_room_building = true;
    build();
    mag_room_building = false;
    if (mag_travel_pending) {
        bool matched = false;
        for (f32 after = -1; !matched;) { // en yakin kapidan baslayarak: onu kapaliysa siradaki
            f32 best = -1;
            int i = -1;
            for (int k = 0; k < mag_prop_count; ++k) {
                const f32 score = MagReturnDoorScore(k);
                if (score > after && (i < 0 || score < best)) i = k, best = score;
            }
            if (i < 0) break;
            after = best;
            const MagDoor* door = &mag_doors[i];
            f32 gap = mag_player.height * 0.25f;
            f32 px = door->offset - mag_player.width * 0.5f, py = door->offset - mag_player.height;
            if (door->side == SIDE_LEFT) px = mag_wall + gap;
            if (door->side == SIDE_RIGHT) px = mag_world_w - mag_wall - mag_player.width - gap;
            { // kapinin gorseli odaya tasiyorsa oyuncu gorselin onunde dogar (kapi resmi ustune binmez)
                const MagImage* im = MagImageAt(mag_props[i].image);
                if (im && im->width > 0 && im->height > 0 && (door->side == SIDE_LEFT || door->side == SIDE_RIGHT)) {
                    f32 ox, oy, s;
                    MagDoorImageRect(true, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d, im->width, im->height,
                                     &ox, &oy, &s);
                    if (door->side == SIDE_LEFT)
                        px = fmaxf(px, ox + (f32)im->width * s + gap * 0.5f);
                    else
                        px = fminf(px, ox - mag_player.width - gap * 0.5f);
                }
            }
            if (door->side == SIDE_TOP) py = mag_wall_top + gap;
            if (door->side == SIDE_BOTTOM) py = mag_world_h - mag_wall_bottom - mag_player.height - gap;
            bool free = px >= mag_wall && py >= mag_wall_top && px + mag_player.width <= mag_world_w - mag_wall &&
                        py + mag_player.height <= mag_world_h - mag_wall_bottom;
            for (int j = 0; j < mag_prop_count && free; ++j)
                if (MagBlocksGroup(j, GROUP_ACTOR) &&
                    Overlap(px, py + mag_player.height * 0.8f, mag_player.width, mag_player.height * 0.2f, mag_props[j].x,
                            mag_props[j].y, mag_props[j].w, mag_props[j].d))
                    free = false;
            if (free) {
                Player(px, py);
                mag_direction = door->side == SIDE_LEFT ? 2 : (door->side == SIDE_RIGHT ? 1 : (door->side == SIDE_TOP ? 0 : 3));
                matched = true;
            }
        }
        if (!matched && !mag_room_error[0])
            strcpy_s(mag_room_error, sizeof(mag_room_error),
                     "DOOR LINK OR ENTRY INVALID - USING ROOM SPAWN"); // oda verisinin hatasi daha onemli (25.7d)
        mag_travel_pending = false;
    }
    if (mag_fade_phase == 1) {
        mag_fade_phase = 2;
        mag_fade_amount = 1;
    }
    MagCrossingPlaced(); // oteki yuze gecis (Eksikler 16)
    MagCinemaPlaced(); // ara sahnenin verdigi yer, son oda (Eksikler 8)
    MagPartyGather(); // yoldaslar oyuncunun yanina (Eksikler 19)
    MagUpdateCamera();
    return true;
}

// Kararma pikselleri (kare listesindeki FADE komutu; 22.2a).
static void MagFadePixels(GameOffscreenBuffer* buffer, f32 amount) {
    if (amount <= 0) return;
    u32 keep = (u32)((1 - amount) * 255);
    u32* pixels = (u32*)buffer->memory;
    for (int i = 0; i < buffer->width * buffer->height; ++i) {
        u32 c = pixels[i];
        pixels[i] = ((((c >> 16) & 255) * keep / 255) << 16) | ((((c >> 8) & 255) * keep / 255) << 8) | ((c & 255) * keep / 255);
    }
}
