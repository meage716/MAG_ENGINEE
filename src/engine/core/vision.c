// Goz rahatligi (Eksikler 19), oyuncunun uc secenegi; kapaliyken hicbiri kareye dokunmaz.
//   OPTION.color    renk korlugu: 1 kirmizi, 2 yesil, 3 mavi zayif. Gorulmeyen fark gorulen renge tasinir (daltonizasyon).
//   OPTION.contrast yuksek karsitlik: karanlik yerler acilir, aciklik farklari buyur.
//   OPTION.marks    isaretler: kullanilabilir seyin cevresinde kose isareti, dusmanin ustunde ayrica ok (renk ayirt etmek gerekmez).
// Renk donusumu karenin en son komutudur (arayuz dahil butun ekran). Yazilim cizici ve D3D11 ayni dogrusal donusumu kullanir:
// yeni = m[0..2] * renk + m[3]. Girdi Machado ve ark. (2009) benzetim matrisleri; kareyi degistirir, oyunun durumunu degil.
static bool MagVisionActive(void) {
    return mag_options[OPTION_COLOR] > 0 || mag_options[OPTION_CONTRAST] > 0;
}
static void MagVisionMatrix(int color, int contrast, f32 out[3][4]) {
    static const f32 seen[3][3][3] = {
        {{0.152286f, 1.052583f, -0.204868f}, {0.114503f, 0.786281f, 0.099216f}, {-0.003882f, -0.048116f, 1.051998f}},
        {{0.367322f, 0.860646f, -0.227968f}, {0.280085f, 0.672501f, 0.047413f}, {-0.011820f, 0.042940f, 0.968881f}},
        {{1.255528f, -0.076749f, -0.178779f}, {-0.078411f, 0.930809f, 0.147602f}, {0.004733f, 0.691367f, 0.303900f}}};
    static const f32 move[2][3][3] = {{{0, 0, 0}, {0.7f, 1, 0}, {0.7f, 0, 1}}, {{1, 0, 0.7f}, {0, 1, 0.7f}, {0, 0, 0}}};
    memset(out, 0, sizeof(f32) * 12);
    for (int i = 0; i < 3; ++i) out[i][i] = 1;
    if (color >= 1 && color <= 3)
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                for (int k = 0; k < 3; ++k) // I + move * (I - seen)
                    out[i][j] += move[color == 3][i][k] * ((k == j ? 1.0f : 0.0f) - seen[color - 1][k][j]);
    if (contrast)
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) out[i][j] *= 1.4f;
            out[i][3] = 8;
        }
}
static u32 mag_vision_from[4096], mag_vision_to[4096]; // bir kare icinde renk onbellegi (durum degil)
static void MagVisionPixels(GameOffscreenBuffer* buffer, int color, int contrast) {
    f32 m[3][4];
    MagVisionMatrix(color, contrast, m);
    memset(mag_vision_from, 0xFF, sizeof(mag_vision_from));
    u32* px = (u32*)buffer->memory;
    const int pitch = buffer->pitch / 4;
    for (int y = 0; y < buffer->height; ++y)
        for (int x = 0; x < buffer->width; ++x) {
            const u32 c = px[y * pitch + x] & 0xFFFFFF, slot = (c * 2654435761u) >> 20;
            if (mag_vision_from[slot] != c) {
                const f32 v[3] = {(f32)(c >> 16), (f32)(c >> 8 & 255), (f32)(c & 255)};
                u32 out = 0;
                for (int k = 0; k < 3; ++k)
                    out |= (u32)(int)(Clamp(m[k][0] * v[0] + m[k][1] * v[1] + m[k][2] * v[2] + m[k][3], 0, 255) + 0.5f)
                           << (16 - 8 * k);
                mag_vision_from[slot] = c, mag_vision_to[slot] = out;
            }
            px[y * pitch + x] = mag_vision_to[slot];
        }
}
static void MagFrameVision(void) { // Engine_Draw'in son komutu
    if (!MagVisionActive()) return;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_VISION);
    if (c) c->sx = mag_options[OPTION_COLOR], c->sy = mag_options[OPTION_CONTRAST];
}
// ---- isaretler ----
// Nesnenin ekrandaki gercek yeri: cizerken eklenen komutlardan (MagMarkBegin/End, exploration.c); saydam kenar sayilmaz.
static bool MagMarkCommand(const MagFrameCommand* c, f32 r[4]) {
    f32 x = c->x, y = c->y, w = c->w, h = c->h;
    if (c->kind == MAG_FRAME_IMAGE || c->kind == MAG_FRAME_IMAGE_X) {
        const MagImage* im = MagImageAt(c->image);
        if (!im || !im->pixels || c->image == MagMakeImage("#mag_shadow", 32, 12, MagFillShadow)) return false; // golge sayilmaz
        int x0 = c->width, y0 = c->height, x1 = -1, y1 = -1;
        for (int v = max(0, -c->sy); v < c->height && c->sy + v < im->height; ++v)
            for (int u = max(0, -c->sx); u < c->width && c->sx + u < im->width; ++u)
                if (im->pixels[(c->sy + v) * im->width + c->sx + u] >> 24 >= 64) {
                    x0 = min(x0, u), x1 = max(x1, u);
                    y0 = min(y0, v), y1 = max(y1, v);
                }
        if (x1 < x0) return false;
        const f32 kx = c->w, ky = c->h;
        if (c->kind == MAG_FRAME_IMAGE_X) {
            const f32 left = c->flip ? c->px - (f32)(x1 + 1) : (f32)x0 - c->px;
            x += left * kx, y += ((f32)y0 - c->py) * ky; // donmus nesnede yaklasik
        } else
            x += (f32)x0 * kx, y += (f32)y0 * ky;
        w = (f32)(x1 - x0 + 1) * kx, h = (f32)(y1 - y0 + 1) * ky;
    } else if (c->kind != MAG_FRAME_RECT)
        return false;
    if (w <= 0 || h <= 0) return false;
    r[0] = fminf(r[0], x), r[1] = fminf(r[1], y);
    r[2] = fmaxf(r[2], x + w), r[3] = fmaxf(r[3], y + h);
    return true;
}
static bool MagCasting(void); // cast_shadows.c: golgeler de ayni araliklardan
static int mag_mark_from[MAG_PROP_MAX], mag_mark_to[MAG_PROP_MAX], mag_mark_open = -1; // durum degil: her karede cizimden
static void MagMarkEnd(void) {
    if (mag_mark_open >= 0) mag_mark_to[mag_mark_open] = mag_frame.count;
    mag_mark_open = -1;
}
static void MagMarkBegin(int prop) {
    mag_mark_from[prop] = mag_mark_to[prop] = 0;
    if (!mag_options[OPTION_MARKS] && !MagCasting()) return;
    mag_mark_open = prop;
    mag_mark_from[prop] = mag_mark_to[prop] = mag_frame.count;
}
static void MagMarkLine(f32 x, f32 y, f32 w, f32 h, u32 color) { // koyu kenarli: acik ve koyu zeminde de secilir
    Rect(x - 1, y - 1, w + 2, h + 2, 0x000000);
    Rect(x, y, w, h, color);
}
static void MagDrawMarks(void) {
    if (!mag_options[OPTION_MARKS] || TalkActive() || MagCinemaCovers()) return;
    static bool use[MAG_PROP_MAX];
    memset(use, 0, sizeof(use[0]) * (size_t)mag_prop_count);
    for (int i = 0; i < MAG_BINDING_LIMIT; ++i) {
        const int at = mag_bindings[i].active && mag_bindings[i].kind == ON_USE ? MagObjectIndex(mag_bindings[i].object) : -1;
        if (at >= 0) use[at] = true;
    }
    const f32 k = fmaxf(1, floorf((f32)mag_view_h / 360 + 0.5f)); // cizgi kalinligi cozunurlukle
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagEnemy* e = &mag_enemies[i];
        const bool foe = e->defined && e->life > 0 && !e->surrendered;
        if (!mag_objects[i].active || mag_objects[i].hidden || !(foe || use[i] || mag_doors[i].active)) continue;
        f32 r[4] = {1e9f, 1e9f, -1e9f, -1e9f};
        for (int c = mag_mark_from[i]; c < mag_mark_to[i] && c < mag_frame.count; ++c)
            (void)MagMarkCommand(&mag_frame.commands[c], r);
        const f32 pad = 3 * k;
        const f32 x0 = floorf(r[0] - pad), y0 = floorf(r[1] - pad), x1 = ceilf(r[2] + pad), y1 = ceilf(r[3] + pad);
        if (r[2] < r[0] || x1 < 0 || y1 < 0 || x0 > (f32)mag_view_w || y0 > (f32)mag_view_h) continue;
        const u32 color = foe ? 0xFF6A50 : 0xFFE14D;
        const f32 arm = Clamp(fminf(x1 - x0, y1 - y0) * 0.28f, 4 * k, 18 * k), t = k + 1;
        for (int corner = 0; corner < 4; ++corner) {
            const bool right = (corner & 1) != 0, low = (corner & 2) != 0;
            MagMarkLine(right ? x1 - arm : x0, low ? y1 - t : y0, arm, t, color);
            MagMarkLine(right ? x1 - t : x0, low ? y1 - arm : y0, t, arm, color);
        }
        for (int row = 0; foe && row < 6; ++row) // dusman: ustunde asagi bakan ok
            Rect(floorf((x0 + x1) * 0.5f) - (f32)(6 - row) * k, y0 - (f32)(10 - row) * k, (f32)(6 - row) * 2 * k, k, color);
    }
}
