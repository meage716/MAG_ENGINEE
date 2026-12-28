// Cozumleme gorunumu (Eksikler 10): carpisma kutulari, alanlar ve kapilar, dusmanin gorusu ve menzili, nesne adlari.
// Editorun onizlemesi (Gorunum menusu) ve gelistirme kipindeki oyun (MAG_DEV=1, F4) acar. Yalniz cizimdir: oyunun
// durumuna yazmaz, kayda girmez, geri sarmayi ve iz ozetini degistirmez. Dunyanin ustunde, arayuzun altinda cizilir.
enum { MAG_VIEW_SOLID = 1, MAG_VIEW_ZONES = 2, MAG_VIEW_ENEMY = 4, MAG_VIEW_NAMES = 8, MAG_VIEW_ALL = 15 };
enum {
    MAG_VIEW_RED = 0xE5484D,
    MAG_VIEW_ORANGE = 0xF0A030,
    MAG_VIEW_PURPLE = 0xA060E0,
    MAG_VIEW_GREEN = 0x46C878,
    MAG_VIEW_YELLOW = 0xF2D24B,
    MAG_VIEW_CYAN = 0x35C5D8,
    MAG_VIEW_BLUE = 0x5C8DF6
};
static int mag_debug_view; // MAG_VIEW_*; durum degil
static void MagViewBox(f32 x, f32 y, f32 w, f32 h, u32 color, f32 fill) { // dunya koordinati: soluk ic, belirgin kenar
    const f32 zoom = MagCameraZoom(), sx = (x - MagRenderCameraX()) * zoom, sy = (y - MagRenderCameraY()) * zoom;
    const f32 sw = w * zoom, sh = h * zoom;
    if (sw <= 0 || sh <= 0 || sx > (f32)mag_view_w || sy > (f32)mag_view_h || sx + sw < 0 || sy + sh < 0) return;
    if (fill > 0) {
        MagFrameOpacity(fill);
        Rect(sx, sy, sw, sh, color);
        MagFrameOpacity(1);
    }
    Rect(sx, sy, sw, 1, color);
    Rect(sx, sy + sh - 1, sw, 1, color);
    Rect(sx, sy, 1, sh, color);
    Rect(sx + sw - 1, sy, 1, sh, color);
}
static void MagViewDots(f32 cx, f32 cy, f32 radius, u32 color) { // cember: noktalarla
    const f32 zoom = MagCameraZoom();
    const int n = (int)Clamp(radius * zoom * 0.5f, 24, 96);
    for (int i = 0; i < n; ++i) {
        const f32 a = 6.2831853f * (f32)i / (f32)n;
        Rect((cx + cosf(a) * radius - MagRenderCameraX()) * zoom - 1, (cy + sinf(a) * radius - MagRenderCameraY()) * zoom - 1, 2,
             2, color);
    }
}
static void MagViewLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 color) {
    const f32 zoom = MagCameraZoom(), dx = x1 - x0, dy = y1 - y0;
    const int n = (int)Clamp(sqrtf(dx * dx + dy * dy) * zoom / 6, 1, 200);
    for (int i = 0; i <= n; ++i) {
        const f32 t = (f32)i / (f32)n;
        Rect((x0 + dx * t - MagRenderCameraX()) * zoom - 1, (y0 + dy * t - MagRenderCameraY()) * zoom - 1, 2, 2, color);
    }
}
static void MagViewText(f32 x, f32 y, u32 color, const char* text) {
    const f32 zoom = MagCameraZoom(), sx = (x - MagRenderCameraX()) * zoom, sy = (y - MagRenderCameraY()) * zoom;
    if (sx < -200 || sy < -20 || sx > (f32)mag_view_w || sy > (f32)mag_view_h) return;
    MagFrameOpacity(0.65f);
    Rect(sx - 2, sy - 2, (f32)TextWidth(text) + 4, (f32)MagFontLine(MagFontCurrent()) + 2, 0x101418);
    MagFrameOpacity(1);
    Text(sx, sy, color, text);
}
static const char* MagViewName(int i) {
    for (int k = 0; k < mag_layout_count; ++k)
        if (mag_layout_handles[k] == mag_objects[i].handle) return mag_layout_names[k];
    return "";
}
static void MagViewTiles(void) { // gorunen gecilmez karolar: yan yana olanlar tek kutu
    if (!MagTilesReady() || !mag_tiles.active) return;
    const f32 tw = mag_tiles.set.size_w, th = mag_tiles.set.size_h;
    static const struct {
        int block;
        u32 color;
    } kinds[3] = {{MAG_TILE_SOLID, MAG_VIEW_RED}, {MAG_TILE_LOW, MAG_VIEW_ORANGE}, {MAG_TILE_PIT, MAG_VIEW_PURPLE}};
    const f32 zoom = MagCameraZoom(), left = MagRenderCameraX(), top = MagRenderCameraY();
    const int c0 = (int)Clamp(floorf((left - mag_tiles.x) / tw), 0, (f32)mag_tiles.columns);
    const int r0 = (int)Clamp(floorf((top - mag_tiles.y) / th), 0, (f32)mag_tiles.rows);
    const int c1 = (int)Clamp(ceilf((left + (f32)mag_view_w / zoom - mag_tiles.x) / tw), 0, (f32)mag_tiles.columns);
    const int r1 = (int)Clamp(ceilf((top + (f32)mag_view_h / zoom - mag_tiles.y) / th), 0, (f32)mag_tiles.rows);
    for (int k = 0; k < 3; ++k)
        for (int r = r0; r < r1; ++r)
            for (int c = c0; c < c1; ++c) {
                if (!MagTileBlocks(c, r, kinds[k].block)) continue;
                const int from = c;
                while (c + 1 < c1 && MagTileBlocks(c + 1, r, kinds[k].block)) ++c;
                MagViewBox(mag_tiles.x + (f32)from * tw, mag_tiles.y + (f32)r * th, (f32)(c - from + 1) * tw, th, kinds[k].color,
                           0.22f);
            }
}
static void MagViewSolids(void) {
    const f32 W = (f32)mag_world_w, H = (f32)mag_world_h;
    if (mag_wall > 0) {
        MagViewBox(0, 0, W, mag_wall_top, MAG_VIEW_RED, 0.18f);
        MagViewBox(0, H - mag_wall_bottom, W, mag_wall_bottom, MAG_VIEW_RED, 0.18f);
        MagViewBox(0, mag_wall_top, mag_wall, H - mag_wall_top - mag_wall_bottom, MAG_VIEW_RED, 0.18f);
        MagViewBox(W - mag_wall, mag_wall_top, mag_wall, H - mag_wall_top - mag_wall_bottom, MAG_VIEW_RED, 0.18f);
    } else
        MagViewBox(0, 0, W, H, MAG_VIEW_RED, 0);
    MagViewTiles();
    const f32 t = MagPartitionThick(MagWallLookNow(), mag_wall > 0);
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        f32 x, y, w, h;
        MagPartitionBox(&mag_wall_cache.parts[i], t, &x, &y, &w, &h);
        MagViewBox(x, y, w, h, mag_wall_cache.parts[i].low ? MAG_VIEW_ORANGE : MAG_VIEW_RED, 0.22f);
    }
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagProp* p = &mag_props[i];
        if (!mag_objects[i].active || mag_objects[i].trigger || mag_doors[i].active || !MagBlocksGroup(i, GROUP_ACTOR)) continue;
        MagViewBox(p->x, p->y, p->w, p->d,
                   mag_objects[i].low       ? MAG_VIEW_ORANGE
                   : mag_enemies[i].defined ? MAG_VIEW_YELLOW
                                            : MAG_VIEW_RED,
                   0.22f);
    }
    if (mag_player.active)
        MagViewBox(mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width, mag_player.height * 0.2f,
                   MAG_VIEW_GREEN, 0.4f);
}
static void MagViewZones(void) {
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagProp* p = &mag_props[i];
        if (!mag_objects[i].active || (!mag_objects[i].trigger && !mag_doors[i].active)) continue;
        const bool pit = MagPitIndex(mag_objects[i].handle) >= 0;
        MagViewBox(p->x, p->y, p->w, p->d, mag_doors[i].active ? MAG_VIEW_BLUE : pit ? MAG_VIEW_PURPLE : MAG_VIEW_CYAN, 0.14f);
    }
}
static void MagViewEnemies(void) {
    static const char* const states[] = {"",        "bekliyor", "devriye", "kovalıyor", "dönüyor",
                                         "takipte", "gidiyor",  "sıkıştı", "kaçıyor"};
    const f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height;
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagProp* p = &mag_props[i];
        const MagBehaviorAgent* a = &mag_agents[i];
        if (!mag_objects[i].active || (!mag_enemies[i].defined && !a->mode) ||
            (mag_enemies[i].defined && mag_enemies[i].life <= 0))
            continue;
        const f32 x = p->x + p->w * 0.5f, y = p->y + p->d;
        if (a->radius > 0)
            MagViewDots(x, y, a->radius * MagBodyScale() * MagSightFactor(px, py - mag_player.height * 0.5f), MAG_VIEW_YELLOW);
        if (mag_enemies[i].defined && !mag_enemies[i].surrendered) MagViewDots(x, y, MagEnemyReach(i), MAG_VIEW_RED);
        if (mag_player.active && a->radius > 0 && Sees(mag_objects[i].handle, a->radius)) MagViewLine(x, y, px, py, MAG_VIEW_RED);
        if (a->mode == BEHAVIOR_PATROL)
            MagViewLine(a->home_x + p->w * 0.5f, a->home_y + p->d, a->end_x + p->w * 0.5f, a->end_y + p->d, MAG_VIEW_CYAN);
        if (a->waypoint) MagViewLine(x, y, a->next_x + p->w * 0.5f, a->next_y + p->d, MAG_VIEW_GREEN);
        char t[64];
        const char* state = a->state >= 0 && a->state < (int)(sizeof(states) / sizeof(states[0])) ? states[a->state] : "";
        if (mag_enemies[i].defined)
            sprintf_s(t, sizeof(t), "%d/%d %s", mag_enemies[i].life, mag_enemies[i].maximum, state);
        else
            strcpy_s(t, sizeof(t), state);
        if (t[0]) MagViewText(p->x, y + 3, MAG_VIEW_YELLOW, t);
    }
}
static void MagViewNames(void) {
    for (int i = 0; i < mag_prop_count; ++i) {
        const char* name = mag_objects[i].active ? MagViewName(i) : "";
        if (name[0])
            MagViewText(mag_props[i].x, mag_props[i].y - 10 / MagCameraZoom(), mag_doors[i].active ? MAG_VIEW_BLUE : 0xE6E6E6,
                        name);
    }
}
static void MagDrawDebugView(void) {
    if (!mag_debug_view || MagCinemaCovers()) return;
    if (mag_debug_view & MAG_VIEW_ZONES) MagViewZones();
    if (mag_debug_view & MAG_VIEW_SOLID) MagViewSolids();
    if (mag_debug_view & MAG_VIEW_ENEMY) MagViewEnemies();
    if (mag_debug_view & MAG_VIEW_NAMES) MagViewNames();
}
