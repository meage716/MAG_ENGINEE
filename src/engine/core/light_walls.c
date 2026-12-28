// Isik duvardan gecmez (ayar light_walls true; Eksikler 18). Her isiktan MAG_SHADE_RAYS yone isin cikar; gecilmez karoda ve
// bolme duvarinda isigin bittigi uzaklik mag_frame.shade'e yazilir, iki cizici de pikselin uzakligini onunla karsilastirir
// (look.c MagShadeAt). Duvarin kendisi aydinlanir: 3/4 bakista onundeki isik duvarin yuzune vurur, arkasi karanlik kalir.
// Alcak engel ve cukur isigi kesmez. Durum degildir: her karede oda verisinden. game_api.c'de tilemap.c sonrasi.
static f32 MagLightTiles(f32 x, f32 y, f32 dx, f32 dy, f32 r) { // yon birim; donus: isigin bittigi uzaklik
    if (!MagTilesReady()) return r;
    const f32 sw = mag_tiles.set.size_w, sh = mag_tiles.set.size_h, px = x - mag_tiles.x, py = y - mag_tiles.y;
    int c = (int)floorf(px / sw), k = (int)floorf(py / sh);
    const int sc = dx > 0 ? 1 : -1, sk = dy > 0 ? 1 : -1;
    const f32 step_x = fabsf(dx) > 1e-6f ? sw / fabsf(dx) : 1e9f, step_y = fabsf(dy) > 1e-6f ? sh / fabsf(dy) : 1e9f;
    f32 next_x = fabsf(dx) > 1e-6f ? ((f32)(c + (dx > 0)) * sw - px) / dx : 1e9f,
        next_y = fabsf(dy) > 1e-6f ? ((f32)(k + (dy > 0)) * sh - py) / dy : 1e9f;
    bool open = !MagTileBlocks(c, k, MAG_TILE_SOLID); // duvardaki lamba: kendi duvari kesmez
    f32 end = -1; // girilen duvarda isigin en cok varabilecegi yer
    for (f32 at = 0; at < r;) {
        const bool side = next_x < next_y; // hucreye yandan mi giriyor
        if (side)
            at = next_x, next_x += step_x, c += sc;
        else
            at = next_y, next_y += step_y, k += sk;
        const bool wall = MagTileBlocks(c, k, MAG_TILE_SOLID);
        if (!wall && end >= 0) return fminf(at, end);
        if (!wall)
            open = true;
        else if (open && end < 0)
            end = at + (side ? step_x : dy < 0 ? 3 * step_y : step_y); // duvarin bir karosu; yuzu (asagi bakan) uc karo
        if (end >= 0 && at >= end) return end;
    }
    return end >= 0 ? fminf(end, r) : r;
}
static bool MagLightBox(f32 x, f32 y, f32 dx, f32 dy, f32 bx, f32 by, f32 bw, f32 bh, f32* in, f32* out) {
    f32 lo = -1e9f, hi = 1e9f;
    const f32 o[2] = {x, y}, d[2] = {dx, dy}, a[2] = {bx, by}, b[2] = {bx + bw, by + bh};
    for (int i = 0; i < 2; ++i) {
        if (fabsf(d[i]) < 1e-6f) {
            if (o[i] < a[i] || o[i] > b[i]) return false;
            continue;
        }
        const f32 t0 = (a[i] - o[i]) / d[i], t1 = (b[i] - o[i]) / d[i];
        lo = fmaxf(lo, fminf(t0, t1)), hi = fminf(hi, fmaxf(t0, t1));
    }
    *in = lo, *out = hi;
    return hi > lo && hi > 0;
}
static f32 MagLightPartitions(f32 x, f32 y, f32 dx, f32 dy, f32 r) {
    const MagWallLook* l = MagWallLookNow();
    const f32 thick = MagPartitionThick(l, mag_wall > 0), face = MagPartitionHeight(l);
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        if (!MagPartitionStops(&mag_wall_cache.parts[i], MAG_TILE_SOLID)) continue;
        f32 bx, by, bw, bh, in, out;
        MagPartitionBox(&mag_wall_cache.parts[i], thick, &bx, &by, &bw, &bh);
        const bool behind = x > bx && x < bx + bw && y > by - face && y < by; // duvarin hemen arkasinda: yuze vurmaz
        if (dy > 0) by -= face, bh += face; // arkadan gelen isik on yuzu aydinlatmaz
        if (!MagLightBox(x, y, dx, dy, bx, by, bw, bh, &in, &out)) continue;
        if (in <= 0) { // icindeyse kendi duvari
            if (behind && dy > 0) r = 2;
            continue;
        }
        const bool front =
            dy < -1e-6f && y >= by + bh && fabsf((y + dy * in) - (by + bh)) < 0.01f; // on yuzden: yuzun ustune kadar
        r = fminf(r, dy > 0 ? in + 2 : front ? (y - by + face) / -dy : fminf(out, in + thick * 1.5f));
    }
    return r;
}
// Bir isigin butun isinlari (piksel). Donus: kenar yumusakligi (piksel); 0: hicbir yonde duvar yok.
static f32 MagLightShade(f32 x, f32 y, f32 radius, f32 zoom, f32* row) {
    if (!mag_ui_config.light_walls || (!mag_wall_cache.part_count && !MagTilesReady())) return 0;
    bool any = false;
    for (int i = 0; i < MAG_SHADE_RAYS; ++i) {
        const f32 a = (f32)i / (f32)(MAG_SHADE_RAYS / 4); // MagShadeAt'in yonleri
        f32 dx = a < 2 ? 1 - a : a - 3, dy = a < 1 ? a : a < 3 ? 2 - a : a - 4;
        const f32 n = sqrtf(dx * dx + dy * dy);
        dx /= n, dy /= n;
        const f32 end = MagLightPartitions(x, y, dx, dy, MagLightTiles(x, y, dx, dy, radius));
        any = any || end < radius;
        row[i] = end < radius ? end * zoom : 1e6f;
    }
    return any ? 6 * zoom : 0;
}
// Isik noktaya variyor mu (gorme: lambanin arkasindaki duvarda saklanan oyuncu karanliktadir).
static bool MagLightReaches(f32 lx, f32 ly, f32 x, f32 y) {
    return !mag_ui_config.light_walls || (!MagTilesSight(lx, ly, x, y) && !MagPartitionPath(lx, ly, x, y, 0, 0, MAG_TILE_SOLID));
}
