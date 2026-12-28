// Isigin yere dusurdugu golgeler (Eksikler 19): nesne, yaratik ve oyuncu, cizilen resminin siluetini isigin tersine yere
// uzatir. Ayar `cast_shadows 10..100` (yuzde): karanlikta her isik; oda kaydi `sun ACI BOY [KOYULUK]`: gunes ya da ay
// (aci: golgenin dustugu yon, 0 sag, 90 asagi; boy: nesne boyunun yuzdesi). Durum degildir: her karede, nesneler cizildikten
// sonra onlarin kare komutlarindan uretilir ve nesnelerin altina yerlestirilir. Iki cizici ayni komutu ayni hesapla isler.
// game_api.c'de vision.c sonrasi (nesne basina komut araligi: MagMarkBegin/End).
enum { MAG_CAST_LIGHTS = 3, MAG_CAST_LIMIT = 768, MAG_CAST_BOXES = 1024 };
static int mag_cast_player[2]; // oyuncunun cizim komutlari [ilk, son)
static bool MagSunRecord(char** w, int n, MagSun* s) { // sun aci boy [koyuluk]
    f32 a, b, c = 35;
    if ((n != 3 && n != 4) || !MagNumber(w[1], &a) || !MagNumber(w[2], &b) || (n == 4 && !MagNumber(w[3], &c)) || a < 0 ||
        a >= 360 || b < 10 || b > 300 || c < 1 || c > 100)
        return false;
    s->angle = (int)(a + 0.5f), s->length = (int)(b + 0.5f), s->strength = (int)(c + 0.5f);
    return true;
}
static void MagSunParseText(const char* text, MagSun* s) { // oda metninden (walls.c onbellegi doldurur)
    memset(s, 0, sizeof(*s));
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        const size_t len = end ? (size_t)(end - p) : strlen(p);
        while (*p == ' ' || *p == '\t') ++p;
        if (len < 120 && !strncmp(p, "sun ", 4)) {
            char row[128], *w[6], *context = NULL;
            const size_t left = end ? (size_t)(end - p) : strlen(p);
            memcpy(row, p, left);
            row[left] = 0;
            int n = 0;
            for (char* word = strtok_s(row, " \t\r", &context); word && n < 6 && word[0] != '#';
                 word = strtok_s(NULL, " \t\r", &context))
                w[n++] = word;
            (void)MagSunRecord(w, n, s);
        }
        if (!end) break;
        p = end + 1;
    }
}
static bool MagCasting(void) {
    if (!mag_frame.recording) return false;
    (void)MagWallLookNow(); // oda onbellegi: gunes kaydi
    return mag_ui_config.cast_shadows || mag_wall_cache.sun.strength;
}
// Karedeki dolu piksellerin kutusu (saydam kenar golgeye girmez); ayni kare bir kez taranir.
typedef struct {
    const u32* pixels;
    int sx, sy, w, h;
    int x0, y0, x1, y1; // x1 <= x0: bos
} MagCastBox;
static const MagCastBox* MagCastOpaque(const MagImage* im, int sx, int sy, int w, int h) {
    static MagCastBox boxes[MAG_CAST_BOXES];
    const u32 at = ((u32)((uintptr_t)im->pixels >> 6) * 31u + (u32)sx * 7919u + (u32)sy * 104729u + (u32)w) % MAG_CAST_BOXES;
    MagCastBox* b = &boxes[at];
    if (b->pixels == im->pixels && b->sx == sx && b->sy == sy && b->w == w && b->h == h) return b;
    *b = (MagCastBox){im->pixels, sx, sy, w, h, w, h, 0, 0};
    for (int v = max(0, -sy); v < h && sy + v < im->height; ++v)
        for (int u = max(0, -sx); u < w && sx + u < im->width; ++u)
            if (im->pixels[(sy + v) * im->width + sx + u] >> 24 >= 96) {
                b->x0 = min(b->x0, u), b->x1 = max(b->x1, u + 1);
                b->y0 = min(b->y0, v), b->y1 = max(b->y1, v + 1);
            }
    return b;
}
typedef struct {
    f32 bx, by, ux, uy, dx, dy, opacity; // taban ve yukari ekseninin yerdeki karsiligi, yon, koyuluk
} MagCastRay;
// Isigin tersi yonde uzayan golge. Taban ekseni isiga dik: onden ve arkadan isikta nesnenin eni, yandan isikta derinligi
// kadar; yon yataydan gecerken iki egim yumusakca yer degistirir (golge bir karede ters donmez).
static int MagCastPush(MagCastRay* out, int n, int cap, f32 dx, f32 dy, f32 length, f32 ratio, f32 opacity) {
    f32 t = Clamp(dy / 0.24f + 0.5f, 0, 1);
    t = t * t * (3 - 2 * t);
    for (int side = 0; side < 2; ++side) {
        const f32 part = opacity * (side ? 1 - t : t);
        if (part < 0.02f || n == cap) continue;
        out[n++] =
            (MagCastRay){fminf(1, fabsf(dy) * 1.4f), side ? dx * ratio : -dx * ratio, dx * length, dy * length, dx, dy, part};
    }
    return n;
}
// Tabanin ortasindaki noktaya vuran isiklar (en guclu uc) ve gunes.
static int MagCastRays(int object, f32 x, f32 y, f32 ratio, MagCastRay* out, int cap) {
    int n = 0, best[MAG_CAST_LIGHTS], count = 0;
    f32 share[MAG_CAST_LIGHTS], total = 0;
    const f32 dark = MagDarkness();
    if (mag_ui_config.cast_shadows && dark > 0) {
        for (int i = 0; i < MAG_LIGHTS; ++i) {
            const MagLight* l = &mag_atmos.lights[i];
            f32 lx, ly;
            if (!l->active || !MagAtmosPosition(l->object, &lx, &ly)) continue;
            const f32 dx = x - lx, dy = y - ly, d = sqrtf(dx * dx + dy * dy);
            if (d >= l->radius) continue;
            const u32 r = l->color >> 16 & 255, g = l->color >> 8 & 255, b = l->color & 255;
            const f32 t = 1 - d / l->radius, f = t * t * (f32)max(r, max(g, b)) / 255.0f * dark;
            if (f < 0.01f || !MagLightReaches(lx, ly, x, y)) continue;
            total += f;
            if ((l->object == PLAYER ? PLAYER : MagObjectIndex(l->object)) == object || d < 2) continue; // kendi isigi
            int at = count < MAG_CAST_LIGHTS ? count++ : MAG_CAST_LIGHTS;
            while (at > 0 && share[at - 1] < f) {
                if (at < MAG_CAST_LIGHTS) share[at] = share[at - 1], best[at] = best[at - 1];
                --at;
            }
            if (at < MAG_CAST_LIGHTS) share[at] = f, best[at] = i;
        }
        for (int k = 0; k < count; ++k) {
            const MagLight* l = &mag_atmos.lights[best[k]];
            f32 lx = 0, ly = 0;
            (void)MagAtmosPosition(l->object, &lx, &ly);
            const f32 dx = x - lx, dy = y - ly, d = sqrtf(dx * dx + dy * dy);
            // Isik basligin ustunden: yakinda kisa, uzakta uzun golge.
            const f32 length = Clamp(d / (l->radius * 0.42f), 0.15f, 1.7f);
            n = MagCastPush(out, n, cap, dx / d, dy / d, length, ratio,
                            (f32)mag_ui_config.cast_shadows / 100.0f * share[k] / fmaxf(0.05f, 1 - dark + total));
        }
    }
    const MagSun* s = &mag_wall_cache.sun;
    if (s->strength) {
        const f32 a = (f32)s->angle * 0.01745329f;
        n = MagCastPush(out, n, cap, cosf(a), sinf(a), (f32)s->length / 100.0f, ratio, (f32)s->strength / 100.0f);
    }
    return n;
}
// Komutun kaynak pikseli (u, v) -> ekran: X = ax * u + bx * v + ox, Y = ay * u + by * v + oy.
static bool MagCastAffine(const MagFrameCommand* c, f32 m[6]) {
    if (c->kind == MAG_FRAME_IMAGE) {
        const f32 k[6] = {c->w, 0, 0, c->h, c->x, c->y};
        memcpy(m, k, sizeof(k));
        return true;
    }
    if (c->kind != MAG_FRAME_IMAGE_X) return false;
    const f32 a = c->deg * 0.0174532925f, cs = cosf(a), sn = sinf(a), side = c->flip ? -1.0f : 1.0f;
    m[0] = side * cs * c->w, m[1] = side * sn * c->h, m[2] = -sn * c->w, m[3] = cs * c->h;
    m[4] = c->x - c->px * m[0] - c->py * m[2], m[5] = c->y - c->px * m[1] - c->py * m[3];
    return true;
}
static int MagCastObject(int object, int from, int to, f32 x, f32 y, f32 w, f32 depth, MagFrameCommand* out, int n) {
    const MagCastBox* box = NULL;
    const MagFrameCommand* body = NULL;
    f32 m[6] = {0}, largest = 0;
    for (int i = from; i < to && i < mag_frame.count; ++i) { // govde: en buyuk resim (vurus efekti ve golge elipsi haric)
        const MagFrameCommand* c = &mag_frame.commands[i];
        f32 k[6];
        if (c->ghost || !MagCastAffine(c, k)) continue;
        const MagImage* im = MagImageAt(c->image);
        if (!im || !im->pixels || c->width <= 0 || c->height <= 0) continue;
        if (c->image == MagMakeImage("#mag_shadow", 32, 12, MagFillShadow)) continue;
        const MagCastBox* b = MagCastOpaque(im, c->sx, c->sy, c->width, c->height);
        const f32 area = (f32)(b->x1 - b->x0) * (f32)(b->y1 - b->y0) * fabsf(k[0] * k[3] - k[1] * k[2]);
        if (b->x1 <= b->x0 || area <= largest) continue;
        largest = area, body = c, box = b;
        memcpy(m, k, sizeof(k));
    }
    if (!body) return n;
    const f32 zoom = MagCameraZoom(), cam_x = MagRenderCameraX(), cam_y = MagRenderCameraY();
    depth = Clamp(depth, 2, w);
    MagCastRay rays[2 * (MAG_CAST_LIGHTS + 1)];
    const int count =
        MagCastRays(object, x, y - depth * 0.5f, Clamp(depth / fmaxf(1, w), 0.18f, 0.6f), rays, (int)_countof(rays));
    const f32 fx = (x - cam_x) * zoom, fy = (y - cam_y) * zoom;
    const f32 bw = (f32)(box->x1 - box->x0), bh = (f32)(box->y1 - box->y0);
    const f32 px = m[0] * (f32)box->x0 + m[2] * (f32)box->y0 + m[4], py = m[1] * (f32)box->x0 + m[3] * (f32)box->y0 + m[5];
    const f32 tall = fmaxf(1, fy - fminf(py, py + m[3] * bh)); // ayaktan tepeye ekran boyu
    for (int i = 0; i < count && n < MAG_CAST_LIMIT; ++i) {
        const MagCastRay* r = &rays[i];
        const f32 rise = fy - py; // sol ust kosenin yerden yuksekligi
        MagFrameCommand c = {0};
        c.kind = MAG_FRAME_SHADOW;
        c.image = body->image;
        c.sx = body->sx + box->x0, c.sy = body->sy + box->y0;
        c.width = box->x1 - box->x0, c.height = box->y1 - box->y0;
        // Golge tabanin isiktan uzak kenarindan baslar.
        c.x = fx + (px - fx) * r->bx + rise * r->ux;
        c.y = fy - depth * 0.5f * zoom + r->dy * depth * 0.5f * zoom + (px - fx) * r->by + rise * r->uy;
        c.px = m[0] * r->bx - m[1] * r->ux, c.py = m[0] * r->by - m[1] * r->uy; // u ekseni
        c.w = m[2] * r->bx - m[3] * r->ux, c.h = m[2] * r->by - m[3] * r->uy; // v ekseni
        const f32 seen = r->opacity * (f32)(255 - body->fade) / 255.0f;
        const f32 top = seen * (1 - 0.6f * Clamp(rise / tall, 0, 1)),
                  low = seen * (1 - 0.6f * Clamp((rise - m[3] * bh) / tall, 0, 1));
        c.color = (u32)(Clamp(top, 0, 1) * 65535.0f) << 16 | (u32)(Clamp(low, 0, 1) * 65535.0f);
        const f32 l = c.x + fminf(0, c.px * bw) + fminf(0, c.w * bh), t = c.y + fminf(0, c.py * bw) + fminf(0, c.h * bh);
        const f32 e = c.x + fmaxf(0, c.px * bw) + fmaxf(0, c.w * bh), d = c.y + fmaxf(0, c.py * bw) + fmaxf(0, c.h * bh);
        if (!c.color || !isfinite(l + t + e + d) || e <= 0 || d <= 0 || l >= (f32)mag_view_w || t >= (f32)mag_view_h) continue;
        out[n++] = c;
    }
    return n;
}
// Nesneler cizildikten sonra: golgeler `at` sirasina (zeminin ustu, nesnelerin alti) girer.
static void MagCastDraw(int at) {
    static MagFrameCommand cast[MAG_CAST_LIMIT];
    if (!MagCasting()) return;
    int n = 0;
    for (int i = 0; i < mag_prop_count && n < MAG_CAST_LIMIT; ++i) {
        const MagProp* p = &mag_props[i];
        if (!mag_objects[i].active || mag_objects[i].hidden || p->layer != 0 || p->d <= 2 || mag_doors[i].active) continue;
        if (mag_enemies[i].defined && mag_enemies[i].life <= 0) continue; // yerde yatan
        if (mag_mark_from[i] < mag_mark_to[i])
            n = MagCastObject(i, mag_mark_from[i], mag_mark_to[i], p->x + p->w * 0.5f, p->y + p->d, p->w, p->d, cast, n);
    }
    if (mag_player.active && mag_cast_player[0] < mag_cast_player[1] && MagFallShrink() >= 1)
        n = MagCastObject(PLAYER, mag_cast_player[0], mag_cast_player[1], mag_player.x + mag_player.width * 0.5f,
                          mag_player.y + mag_player.height, mag_player.width, fminf(mag_player.height, mag_player.width * 0.6f),
                          cast, n);
    if (!n || at < 0 || at > mag_frame.count) return;
    if (mag_frame.count + n > MAG_FRAME_LIMIT) {
        mag_frame.dropped += n;
        return;
    }
    memmove(mag_frame.commands + at + n, mag_frame.commands + at, (size_t)(mag_frame.count - at) * sizeof(MagFrameCommand));
    memcpy(mag_frame.commands + at, cast, (size_t)n * sizeof(MagFrameCommand));
    mag_frame.count += n;
    for (int i = 0; i < mag_prop_count; ++i) mag_mark_from[i] += n, mag_mark_to[i] += n;
}
// Yazilim cizici: piksel merkezinin kaynaktaki yeri (D3D11 dortgeniyle ayni), resmin alfasi kadar karartir.
static void MagShadowPixels(GameOffscreenBuffer* b, const MagFrameCommand* c) {
    const MagImage* im = MagImageAt(c->image);
    const f32 det = c->px * c->h - c->py * c->w, W = (f32)c->width, H = (f32)c->height;
    if (!im || !im->pixels || fabsf(det) < 1e-6f || c->sx < 0 || c->sy < 0 || c->sx + c->width > im->width ||
        c->sy + c->height > im->height)
        return;
    const f32 l = c->x + fminf(0, c->px * W) + fminf(0, c->w * H), t = c->y + fminf(0, c->py * W) + fminf(0, c->h * H);
    const f32 r = c->x + fmaxf(0, c->px * W) + fmaxf(0, c->w * H), d = c->y + fmaxf(0, c->py * W) + fmaxf(0, c->h * H);
    const int x0 = (int)Clamp(floorf(l), 0, (f32)b->width), x1 = (int)Clamp(ceilf(r), 0, (f32)b->width);
    const int y0 = (int)Clamp(floorf(t), 0, (f32)b->height), y1 = (int)Clamp(ceilf(d), 0, (f32)b->height);
    const f32 top = (f32)(c->color >> 16) / 65535.0f, low = (f32)(c->color & 65535) / 65535.0f;
    for (int y = y0; y < y1; ++y) {
        u32* row = (u32*)((u8*)b->memory + y * b->pitch);
        for (int x = x0; x < x1; ++x) {
            const f32 qx = (f32)x + 0.5f - c->x, qy = (f32)y + 0.5f - c->y;
            const f32 u = (qx * c->h - qy * c->w) / det, v = (qy * c->px - qx * c->py) / det;
            if (u < 0 || v < 0 || u >= W || v >= H) continue;
            f32 alpha;
            if (mag_art_smooth) { // boyali: kenar iki dogrusal
                const f32 gu = u - 0.5f, gv = v - 0.5f, fu = gu - floorf(gu), fv = gv - floorf(gv);
                const int iu = (int)floorf(gu), iv = (int)floorf(gv);
                alpha = 0;
                for (int k = 0; k < 4; ++k) {
                    const int su = min(c->width - 1, max(0, iu + (k & 1))), sv = min(c->height - 1, max(0, iv + (k >> 1)));
                    alpha += (f32)(im->pixels[(c->sy + sv) * im->width + c->sx + su] >> 24) * ((k & 1) ? fu : 1 - fu) *
                             ((k >> 1) ? fv : 1 - fv);
                }
            } else
                alpha = (f32)(im->pixels[(c->sy + (int)v) * im->width + c->sx + (int)u] >> 24);
            if (alpha <= 0) continue;
            const f32 keep = 1 - alpha / 255.0f * (top + (low - top) * v / H);
            const u32 p = row[x];
            u32 out = p & 0xFF000000u;
            for (int s = 0; s < 24; s += 8) out |= (u32)((f32)(p >> s & 255) * keep + 0.5f) << s;
            row[x] = out;
        }
    }
}
