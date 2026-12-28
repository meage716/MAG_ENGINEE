// Parcaciklar ve ekran gecisleri (Asama 22.4b): cizim. Durum (mag_fx) ve API look.c'de. Parcaciklar durum tutmaz: her parcacigin
// konumu yayicinin tohumu, sirasi ve yasindan (adim sayaci) hesaplanir; ayni adim ayni kare, kayit ve geri sarma sapmaz,
// ekransiz kosuda hic hesaplanmaz. Cizim dunya katmaninda (gorunumden once) dikdortgen komutlariyla: iki cizici ayni kareyi uretir.
static f32 MagFxRandom(u32 seed, u32 i, u32 k) {
    return (f32)(MagLookHash(i, k, seed) >> 8) / 16777216.0f;
}
static f32 MagFxWrap(f32 v, f32 m) {
    return v - floorf(v / m) * m;
}
// Sis (Eksikler 18): bir kez uretilen yumusak bulut; birkaci ust uste biner. Kamera kayinca sis de dunyayla kayar.
enum { MAG_FOG_W = 160, MAG_FOG_H = 56 };
static void MagFillFog(u32* px, int w, int h) {
    static const f32 blob[6][4] = {{0.22f, 0.55f, 0.20f, 0.34f}, {0.40f, 0.42f, 0.24f, 0.38f}, {0.58f, 0.60f, 0.25f, 0.34f},
                                   {0.74f, 0.46f, 0.20f, 0.36f}, {0.50f, 0.34f, 0.18f, 0.28f}, {0.33f, 0.68f, 0.17f, 0.26f}};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const f32 u = ((f32)x + 0.5f) / (f32)w, v = ((f32)y + 0.5f) / (f32)h;
            f32 sum = 0;
            for (int i = 0; i < 6; ++i) {
                const f32 dx = (u - blob[i][0]) / blob[i][2], dy = (v - blob[i][1]) / blob[i][3], d = 1 - dx * dx - dy * dy;
                if (d > 0) sum += d * d;
            }
            const f32 edge = fminf(fminf(u, 1 - u) * 8, fminf(v, 1 - v) * 6); // kenarda dikis yok
            px[y * w + x] = (u32)(fminf(sum, 1.4f) * fminf(edge, 1) * 34.0f) << 24 | 0xB9C2CC;
        }
}
static void MagDrawFog(const MagEmitter* em, const MagParticlePreset* p, f32 age, f32 W, f32 H, f32 zoom) {
    const int fog = MagMakeImage("#mag_fog", MAG_FOG_W, MAG_FOG_H, MagFillFog);
    if (fog < 0) return;
    const f32 cam_x = MagRenderCameraX(), cam_y = MagRenderCameraY();
    for (int i = 0; i < p->count; ++i) {
        const f32 r1 = MagFxRandom(em->seed, (u32)i, 1), r2 = MagFxRandom(em->seed, (u32)i, 2),
                  r3 = MagFxRandom(em->seed, (u32)i, 3), k = floorf((3 + 3 * r3) * zoom * 2 + 0.5f) * 0.5f;
        if (k <= 0) continue;
        const f32 pw = MAG_FOG_W * k, ph = MAG_FOG_H * k;
        const f32 x = MagFxWrap(((f32)i + r1) / (f32)p->count * (W + pw) + (age * p->speed * (0.5f + r2) - cam_x) * zoom,
                                W + pw) -
                      pw,
                  y = MagFxWrap(r2 * (H + ph) + (sinf(age * 0.15f + (f32)i) * 8 - cam_y) * zoom, H + ph) - ph;
        MagDrawImageScaled(fog, 0, 0, MAG_FOG_W, MAG_FOG_H, floorf(x), floorf(y), k, k);
    }
}
static void MagDrawParticles(void) {
    f32 W = (f32)mag_view_w, H = (f32)mag_view_h, zoom = MagCameraZoom(), cam_x = MagRenderCameraX(), cam_y = MagRenderCameraY();
    const int region = MagRegionParticles(); // bolgenin duzeyi: durumsuz ortam yayicisi (Eksikler 16)
    const MagEmitter extra = {.active = region >= 0, .preset = (u8)(region < 0 ? 0 : region), .seed = 0x5EED16u};
    for (int e = 0; e <= MAG_EMITTERS; ++e) {
        const MagEmitter* em = e < MAG_EMITTERS ? &mag_fx.emitters[e] : &extra;
        if (!em->active || em->preset >= MAG_PARTICLE_PRESETS) continue;
        const MagParticlePreset* p = &mag_particle_presets[em->preset];
        f32 age = (f32)(mag_sim_tick - em->start) * MAG_FIXED_STEP;
        if (p->kind == MAG_FX_AMBIENT && em->seconds > 0 && age > em->seconds) continue;
        if (em->preset == PARTICLES_FOG) {
            MagDrawFog(em, p, age, W, H, zoom);
            continue;
        }
        for (int i = 0; i < p->count; ++i) {
            f32 r1 = MagFxRandom(em->seed, (u32)i, 1), r2 = MagFxRandom(em->seed, (u32)i, 2),
                r3 = MagFxRandom(em->seed, (u32)i, 3);
            u32 color = r3 < 0.5f ? p->color : p->color2;
            f32 x, y, w = p->size, h = p->size;
            if (p->kind == MAG_FX_AMBIENT) { // ekran alani, kenardan kenara sarar
                if (p->speed > 500) {
                    x = MagFxWrap(r1 * W - age * p->speed * 0.15f, W);
                    y = MagFxWrap(r2 * (H + 40) + age * p->speed * (0.8f + 0.4f * r3), H + 40) - 20;
                    w = 1;
                    h = 12;
                } // yagmur
                else if (p->drift > 0) {
                    x = MagFxWrap(r1 * W + sinf(age * 1.1f + (f32)i * 1.7f) * p->drift, W);
                    y = MagFxWrap(r2 * (H + 10) + age * p->speed * (0.6f + 0.8f * r3), H + 10) - 5;
                } // kar
                else {
                    x = MagFxWrap(r1 * W + age * (r3 - 0.5f) * p->speed + sinf(age * 0.3f + (f32)i) * 20, W);
                    y = MagFxWrap(r2 * H + age * (r1 - 0.5f) * p->speed, H);
                } // toz
                Rect(floorf(x), floorf(y), w, h, color);
                continue;
            }
            // Nokta kaynak: her parcacik omru boyunca ucar; surekli kaynakta dongu basina yeni rastgele yon.
            f32 phase = p->kind == MAG_FX_BURST ? 0 : r1 * p->life, t = age + phase;
            int cycle = (int)floorf(t / p->life);
            f32 local = t - (f32)cycle * p->life, born = age - local;
            if (born < 0 || (p->kind == MAG_FX_BURST && cycle > 0) || (em->seconds > 0 && born > em->seconds)) continue;
            f32 a = MagFxRandom(em->seed, (u32)i, (u32)(10 + cycle)), b = MagFxRandom(em->seed, (u32)i, (u32)(20000 + cycle));
            f32 angle = -1.5707963f + (a - 0.5f) * 2.0f * p->spread, speed = p->speed * (0.5f + 0.5f * b);
            x = em->x + cosf(angle) * speed * local + sinf(local * 3.0f + (f32)i) * p->drift;
            y = em->y + sinf(angle) * speed * local + 0.5f * p->gravity * local * local;
            f32 size = p->size * (p->grow > 0 ? 1.0f + p->grow * local / p->life : 1.0f - 0.6f * local / p->life);
            if (size < 1) size = 1;
            Rect(floorf((x - size * 0.5f - cam_x) * zoom), floorf((y - size * 0.5f - cam_y) * zoom), size * zoom, size * zoom,
                 color);
        }
    }
}
// Ekran gecisi (oda degisimi): amount 0..1 (rooms.c kararma zamanlamasi). Arayuzun de ustunde.
static void MagDrawTransition(f32 amount) {
    if (amount <= 0) return;
    f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    if (mag_fx.transition == MAG_TRANSITION_WIPE) {
        Rect(0, 0, floorf(W * amount), H, 0);
        return;
    }
    if (mag_fx.transition == MAG_TRANSITION_PIXEL) {
        (void)MagFrameFade(amount > 0.5f ? (amount - 0.5f) * 2.0f : 0);
        return;
    } // bloklar LOOK'ta
    if (mag_fx.transition != MAG_TRANSITION_IRIS) {
        (void)MagFrameFade(amount);
        return;
    }
    // Iris: oyuncunun cevresinde daralan daire; satir ciftleri dikdortgenle (tam kararmis satirlar tek dikdortgen).
    f32 zoom = MagCameraZoom(), cx = W * 0.5f, cy = H * 0.5f;
    if (mag_player.active) {
        cx = (mag_player.x + mag_player.width * 0.5f - MagRenderCameraX()) * zoom;
        cy = (mag_player.y + mag_player.height * 0.5f - MagRenderCameraY()) * zoom;
    }
    f32 far_x = fmaxf(cx, W - cx), far_y = fmaxf(cy, H - cy), radius = (1.0f - amount) * sqrtf(far_x * far_x + far_y * far_y);
    if (radius <= 0.5f) {
        Rect(0, 0, W, H, 0);
        return;
    }
    int band = -1;
    for (int y = 0; y < (int)H; y += 2) {
        f32 dy = (f32)y + 1.0f - cy;
        if (fabsf(dy) >= radius) {
            if (band < 0) band = y;
            continue;
        }
        if (band >= 0) {
            Rect(0, (f32)band, W, (f32)(y - band), 0);
            band = -1;
        }
        f32 half = sqrtf(radius * radius - dy * dy), left = floorf(cx - half), right = floorf(cx + half);
        if (left > 0) Rect(0, (f32)y, left, 2, 0);
        if (right < W) Rect(right, (f32)y, W - right, 2, 0);
    }
    if (band >= 0) Rect(0, (f32)band, W, H - (f32)band, 0);
}
static f32 MagLightShade(f32 x, f32 y, f32 radius, f32 zoom, f32* row); // light_walls.c
// Isiklar ekran konumunda (22.5a): kamera ve yakinlastirma; renk 0..1.
static int MagFrameLights(MagFrameLight* out, f32 W, f32 H) { // ekrana hic degmeyen isik listeye girmez
    if (MagDarkness() <= 0) return 0;
    int n = 0;
    f32 zoom = MagCameraZoom(), cam_x = MagRenderCameraX(), cam_y = MagRenderCameraY();
    for (int i = 0; i < MAG_LIGHTS; ++i) {
        const MagLight* l = &mag_atmos.lights[i];
        f32 x, y;
        if (!l->active || !MagAtmosPosition(l->object, &x, &y)) continue;
        MagFrameLight* f = &out[n];
        f->x = (x - cam_x) * zoom;
        f->y = (y - cam_y) * zoom;
        f->r = l->radius * zoom;
        if (f->x + f->r <= 0 || f->y + f->r <= 0 || f->x - f->r >= W || f->y - f->r >= H) continue;
        f->soft = MagLightShade(x, y, l->radius, zoom, mag_frame.shade[n]);
        ++n;
        f->red = (f32)((l->color >> 16) & 255) / 255.0f;
        f->green = (f32)((l->color >> 8) & 255) / 255.0f;
        f->blue = (f32)(l->color & 255) / 255.0f;
    }
    return n;
}
// Gorunum degerleri + piksellesme gecisi.
static MagLookValues MagFrameLookValues(void) {
    MagLookValues v = mag_look.now;
    MagRegionApplyLook(&v); // bolgenin duzeyi (Eksikler 16)
    if (mag_fx.transition == MAG_TRANSITION_PIXEL && mag_fade_amount > 0) {
        int p = 1 + (int)(mag_fade_amount * 15.0f);
        if (p > v.pixel) v.pixel = p;
    }
    if (mag_tale.pale > 0) v.vignette = fminf(1.0f, v.vignette + mag_tale.pale); // konusan ekrani karartir (Eksikler 7)
    return v;
}
