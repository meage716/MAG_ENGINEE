// Normal haritali isik (Eksikler 19): project.mag'de `relief @image.cizim @image.kabarti` satiri olan gorsel, karanlikta
// isigi yuzeyinin egimine gore alir (kabarti resmi: kirmizi sag, yesil yukari, mavi one; ayni boyda). Karedeki gorseller
// sirayla bir egim tamponuna islenir (piksel 0: duz), iki cizici de isigi onunla carpar (look.c MagLookPixels, win32_d3d11.c
// `post`): sonuc aynidir. Kabartili gorsel yoksa tampon hic kurulmaz. Durum degildir. game_api.c'de cast_shadows.c sonrasi.
static struct {
    u32* pixels;
    size_t capacity;
} mag_relief;
static u32 MagReliefTurn(u32 p, bool flip, f32 cs, f32 sn) { // aynali ve donmus cizimde egim de doner; cs ve sn siddetle carpili
    f32 x = (f32)(p >> 16 & 255) - 127.5f, y = 127.5f - (f32)(p >> 8 & 255); // ekran: asagi arti
    if (flip) x = -x;
    const f32 rx = x * cs - y * sn, ry = x * sn + y * cs;
    return 0xFF000000u | (u32)Clamp(rx + 128.0f, 0, 255) << 16 | (u32)Clamp(128.0f - ry, 0, 255) << 8 | (p & 255);
}
static void MagReliefImage(const MagFrameCommand* c, int W, const int clip[4]) {
    const MagImage *im = MagImageAt(c->image), *relief = c->relief ? MagImageAt(c->relief - 1) : NULL;
    f32 m[6];
    if (!im || !im->pixels || c->width <= 0 || c->height <= 0 || c->sx < 0 || c->sy < 0 || c->sx + c->width > im->width ||
        c->sy + c->height > im->height || !MagCastAffine(c, m))
        return;
    if (relief && (c->relief_x + c->width > relief->width || c->relief_y + c->height > relief->height)) relief = NULL;
    f32 w = (f32)c->width, h = (f32)c->height, right = w, low = h;
    if (c->kind == MAG_FRAME_IMAGE) { // cizici tam piksele oturtur
        m[4] = floorf(m[4]), m[5] = floorf(m[5]);
        right = (floorf(m[4] + w * m[0]) - m[4]) / m[0], low = (floorf(m[5] + h * m[3]) - m[5]) / m[3];
    }
    const f32 det = m[0] * m[3] - m[1] * m[2];
    if (!isfinite(det) || fabsf(det) < 1e-6f) return;
    const f32 l = m[4] + fminf(0, m[0] * w) + fminf(0, m[2] * h), e = m[4] + fmaxf(0, m[0] * w) + fmaxf(0, m[2] * h);
    const f32 t = m[5] + fminf(0, m[1] * w) + fminf(0, m[3] * h), d = m[5] + fmaxf(0, m[1] * w) + fmaxf(0, m[3] * h);
    const int x0 = max(clip[0], (int)Clamp(floorf(l), -1, 1e6f)), x1 = min(clip[2], (int)Clamp(ceilf(e), -1, 1e6f));
    const int y0 = max(clip[1], (int)Clamp(floorf(t), -1, 1e6f)), y1 = min(clip[3], (int)Clamp(ceilf(d), -1, 1e6f));
    const f32 a = c->kind == MAG_FRAME_IMAGE_X ? c->deg * 0.0174532925f : 0, power = (f32)c->relief_power / 100.0f,
              cs = cosf(a) * power, sn = sinf(a) * power;
    const bool turn = (c->kind == MAG_FRAME_IMAGE_X && (c->flip || c->deg != 0)) || c->relief_power != 100;
    const f32 du = m[3] / det, dv = -m[1] / det;
    for (int y = y0; y < y1; ++y) {
        u32* row = mag_relief.pixels + (size_t)y * (size_t)W;
        const f32 qx = (f32)x0 + 0.5f - m[4], qy = (f32)y + 0.5f - m[5];
        const f32 u0 = (qx * m[3] - qy * m[2]) / det, v0 = (qy * m[0] - qx * m[1]) / det;
        for (int x = x0; x < x1; ++x) {
            const f32 u = u0 + (f32)(x - x0) * du, v = v0 + (f32)(x - x0) * dv;
            if (u < 0 || v < 0 || u >= right || v >= low) continue;
            const int iu = min((int)u, c->width - 1), iv = min((int)v, c->height - 1);
            if (im->pixels[(c->sy + iv) * im->width + c->sx + iu] >> 24 < 128) continue;
            u32 p = 0;
            if (relief) {
                p = relief->pixels[(c->relief_y + iv) * relief->width + c->relief_x + iu];
                p = p >> 24 < 128 ? 0 : turn ? MagReliefTurn(p, c->flip != 0, cs, sn) : p | 0xFF000000u;
            }
            row[x] = p;
        }
    }
}
// [0, end) komutlarinin egim tamponu (W x H); kabartili gorsel yoksa NULL.
static const u32* MagReliefBuild(int end, int W, int H) {
    int first = 0;
    while (first < end && !mag_frame.commands[first].relief) ++first;
    if (first >= end || W < 1 || H < 1) return NULL;
    const size_t need = (size_t)W * (size_t)H;
    if (need > mag_relief.capacity) {
        u32* bigger = realloc(mag_relief.pixels, need * 4);
        if (!bigger) return NULL;
        mag_relief.pixels = bigger, mag_relief.capacity = need;
    }
    memset(mag_relief.pixels, 0, need * 4);
    int clip[4] = {0, 0, W, H};
    for (int i = 0; i < end; ++i) {
        const MagFrameCommand* c = &mag_frame.commands[i];
        if (c->kind == MAG_FRAME_CLIP) {
            const bool on = c->w >= 0;
            clip[0] = on ? (int)Clamp(c->x, 0, (f32)W) : 0, clip[1] = on ? (int)Clamp(c->y, 0, (f32)H) : 0;
            clip[2] = on ? (int)Clamp(c->x + c->w, (f32)clip[0], (f32)W) : W;
            clip[3] = on ? (int)Clamp(c->y + c->h, (f32)clip[1], (f32)H) : H;
        }
        if (i < first || c->fade > 127) continue; // once cizilenler duz: tampon zaten bos
        if (c->kind == MAG_FRAME_IMAGE || c->kind == MAG_FRAME_IMAGE_X)
            MagReliefImage(c, W, clip);
        else if (c->kind == MAG_FRAME_RECT && isfinite(c->x + c->y + c->w + c->h)) {
            const int x0 = max(clip[0], (int)Clamp(c->x, 0, (f32)W)), x1 = min(clip[2], (int)Clamp(c->x + c->w, 0, (f32)W));
            const int y1 = min(clip[3], (int)Clamp(c->y + c->h, 0, (f32)H));
            for (int y = max(clip[1], (int)Clamp(c->y, 0, (f32)H)); y < y1; ++y)
                if (x1 > x0) memset(mag_relief.pixels + (size_t)y * (size_t)W + x0, 0, (size_t)(x1 - x0) * 4);
        } else if (c->kind == MAG_FRAME_TILES) { // on plan karolari kabartinin ustunu duzler
            int cursor = 0;
            MagTileQuad q;
            while (MagTilesNext(c, &cursor, &q)) {
                MagFrameCommand cell = {0};
                cell.kind = MAG_FRAME_IMAGE, cell.image = q.image;
                cell.sx = q.sx, cell.sy = q.sy, cell.width = q.width, cell.height = q.height;
                cell.x = q.x, cell.y = q.y, cell.w = q.kx, cell.h = q.ky;
                MagReliefImage(&cell, W, clip);
            }
        }
    }
    return mag_relief.pixels;
}
