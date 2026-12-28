// Gorunum (Asama 22.4a): son islem. Engine_Draw dunya katmanini (temizleme, Game cizimleri, oda, nesneler, karakterler)
// cizdikten sonra kare listesine tek LOOK komutu koyar; arayuz, ekranlar ve zaman araci etkilenmez. Yazilim cizicisinin
// hesabi burada (MagLookPixels); D3D11 ayni hesabi golgelendiricide yapar (win32_d3d11.c). Sira: piksel, LUT, vinyet, gren.
// - pixel N: dusuk ic cozunurluk; her NxN blok blok merkezindeki pikselin rengini alir (tam sayi katli buyutme).
// - grade: renk LUT'u, S*S x S serit (x = mavi*S + kirmizi, y = yesil), uc dogrusal, amount kadar karisim.
// - vignette: kenar kararmasi, merkezden uzakligin karesiyle (koselerde amount).
// - grain: mantiksal piksel basina tam sayi karmasi; tohum adim sayaci (ayni adim ayni desen).
// Durum mag_look (narrative_state.h; kayit ve geri sarma): base oyun geneli (ayar dosyasi, API), now gecerli. Oda kaydi
// "look" yalniz now'u yazar; odaya girerken now=base (rooms.c), sonra oda kayitlari uygulanir.
static char mag_look_error[128];
const char* MagLookError(void) {
    return mag_look_error;
}
static bool MagLookFail(const char* text) {
    strcpy_s(mag_look_error, sizeof(mag_look_error), text);
    return false;
}
// Kare isigi (22.5a): ekran konumu ve yaricapi, renk 0..1 (iki cizici ayni degerlerle).
typedef struct {
    f32 x, y, r, red, green, blue;
    f32 soft; // isik duvardan gecmez (Eksikler 18): kenarin yumusakligi, piksel; 0 = duvar yok
} MagFrameLight;
enum { MAG_SHADE_RAYS = 256 }; // isik basina isin: her yonde isigin bittigi uzaklik (light_walls.c)
static bool MagLookActive(const MagLookValues* v) {
    return v->pixel > 1 || v->vignette > 0 || v->grain > 0 || (v->grade > 0 && v->amount > 0);
}
static bool MagLookAmount(f32 amount) {
    return isfinite(amount) && amount >= 0 && amount <= 1;
}
// LUT gorseli: proje gorseli (IMAGE_X sirasi), S*S x S. Basarida gorsel tutamaci.
static int MagLookGradeImage(int ordinal) {
    const char* file = MagContentFileAt(MAG_CONTENT_IMAGE, ordinal);
    if (!file) {
        MagLookFail("LOOK GRADE IMAGE IS NOT A PROJECT IMAGE");
        return -1;
    }
    int image = MagLoadImage(file);
    const MagImage* im = MagImageAt(image);
    if (!im) {
        MagLookFail("LOOK GRADE IMAGE CANNOT BE LOADED");
        return -1;
    }
    if (im->height < 2 || im->height > 64 || im->width != im->height * im->height) {
        MagLookFail("LOOK GRADE IMAGE MUST BE S*S x S (S 2..64)");
        return -1;
    }
    return image;
}
bool PixelSize(int size) {
    if (size < 1 || size > 8) return MagLookFail("PIXEL SIZE 1..8");
    mag_look.base.pixel = mag_look.now.pixel = size;
    return true;
}
// API oranlari yuzde (23.1): durumda 0..1 tutulur.
bool Vignette(int percent) {
    if (percent < 0 || percent > 100) return MagLookFail("VIGNETTE 0..100");
    mag_look.base.vignette = mag_look.now.vignette = (f32)percent / 100.0f;
    return true;
}
bool Grain(int percent) {
    if (percent < 0 || percent > 100) return MagLookFail("GRAIN 0..100");
    mag_look.base.grain = mag_look.now.grain = (f32)percent / 100.0f;
    return true;
}
bool ColorGrade(int image, int percent) {
    if (percent < 0 || percent > 100) return MagLookFail("COLOR GRADE 0..100");
    f32 amount = (f32)percent / 100.0f;
    int handle = image < 0 ? -1 : MagLookGradeImage(image);
    if (image >= 0 && handle < 0) return false;
    mag_look.base.grade = mag_look.now.grade = handle + 1;
    mag_look.base.amount = mag_look.now.amount = handle < 0 ? 0 : amount;
    return true;
}
// Gren karmasi: GPU golgelendiricisi ayni 32 bit islemleri yapar.
static u32 MagLookHash(u32 x, u32 y, u32 seed) {
    u32 h = x * 0x8DA6B343u ^ y * 0xD8163841u ^ seed * 0xCB1AB31Fu;
    h ^= h >> 13;
    h *= 0x5BD1E995u;
    h ^= h >> 15;
    return h;
}
static f32 MagLookLut(const MagImage* lut, int s, int r, int g, int b, int shift) {
    return (f32)((((const u32*)lut->pixels)[g * lut->width + b * s + r] >> shift) & 255);
}
static f32 MagLookLerp(f32 a, f32 b, f32 t) {
    return a + (b - a) * t;
}
// LUT: uc dogrusal ornek ve karisim (0..255 araliginda; golgelendirici ayni sirayla hesaplar).
static void MagLookGradeColor(const MagImage* lut, int s, f32 amount, f32 v[3]) {
    f32 f[3], t[3];
    int l0[3], l1[3];
    for (int k = 0; k < 3; ++k) {
        f[k] = v[k] * (f32)(s - 1) / 255.0f;
        l0[k] = (int)f[k];
        l1[k] = l0[k] + 1 < s ? l0[k] + 1 : s - 1;
        t[k] = f[k] - (f32)l0[k];
    }
    f32 in[3] = {v[0], v[1], v[2]};
    for (int k = 0; k < 3; ++k) {
        int shift = 16 - 8 * k;
        f32 c00 =
            MagLookLerp(MagLookLut(lut, s, l0[0], l0[1], l0[2], shift), MagLookLut(lut, s, l1[0], l0[1], l0[2], shift), t[0]);
        f32 c10 =
            MagLookLerp(MagLookLut(lut, s, l0[0], l1[1], l0[2], shift), MagLookLut(lut, s, l1[0], l1[1], l0[2], shift), t[0]);
        f32 c01 =
            MagLookLerp(MagLookLut(lut, s, l0[0], l0[1], l1[2], shift), MagLookLut(lut, s, l1[0], l0[1], l1[2], shift), t[0]);
        f32 c11 =
            MagLookLerp(MagLookLut(lut, s, l0[0], l1[1], l1[2], shift), MagLookLut(lut, s, l1[0], l1[1], l1[2], shift), t[0]);
        f32 graded = MagLookLerp(MagLookLerp(c00, c10, t[1]), MagLookLerp(c01, c11, t[1]), t[2]);
        v[k] = in[k] + (graded - in[k]) * amount;
    }
}
static u32 mag_look_cache_color[4096], mag_look_cache_gen[4096], mag_look_generation;
static f32 mag_look_cache_value[4096][3]; // yalniz hiz; durum degil
// Yazilim cizici: LOOK komutu tampona (yerinde). grade: gorsel tutamaci+1 (0 yok).
// Yon, acisiz: (dx, dy) -> 0..4 (saga 0, asagi 1, sola 2, yukari 3). Iki komsu isin ayni yuzeye vurduysa (uzakliklari yakin)
// aradaki uzaklik duz duvar gibi hesaplanir (1/uzaklik dogrusal), ayri yuzeylerde iki isinin sonucu karistirilir: iki
// durumda da kenar tirtiksiz. Golgelendirici ayni hesabi yapar.
static f32 MagShadeAt(const f32* row, f32 soft, f32 dx, f32 dy, f32 dist) {
    const f32 p = dx / (fabsf(dx) + fabsf(dy) + 1e-6f), a = (dy >= 0 ? 1 - p : 3 + p) * (f32)(MAG_SHADE_RAYS / 4);
    const int i = (int)a;
    const f32 f = a - (f32)i;
    f32 d0 = row[i & (MAG_SHADE_RAYS - 1)], d1 = row[(i + 1) & (MAG_SHADE_RAYS - 1)];
    if (d0 < d1 * 1.3f && d1 < d0 * 1.3f) d0 = d1 = d0 * d1 / (d1 * (1 - f) + d0 * f);
    f32 s0 = (d0 - dist) / soft + 1, s1 = (d1 - dist) / soft + 1;
    s0 = s0 < 0 ? 0 : s0 > 1 ? 1 : s0;
    s1 = s1 < 0 ? 0 : s1 > 1 ? 1 : s1;
    return s0 + (s1 - s0) * f;
}
// Kabartili pikselin isiktan aldigi pay (relief.c; win32_d3d11.c `post` ile ayni hesap). 0: duz yuzey.
static f32 MagReliefLight(u32 p, f32 dx, f32 dy, f32 r) {
    if (!(p >> 24)) return 1;
    const f32 nx = (f32)(p >> 16 & 255) / 255.0f * 2 - 1, ny = (f32)(p >> 8 & 255) / 255.0f * 2 - 1,
              nz = (f32)(p & 255) / 255.0f * 2 - 1;
    const f32 k = nz - (nx * dx - ny * dy) / (0.3f * r);
    return k < 0 ? 0 : k > 1.8f ? 1.8f : k;
}
static void MagLookPixels(GameOffscreenBuffer* buffer, int pixel, int grade, f32 amount, f32 vignette, f32 grain, u32 seed,
                          f32 darkness, const MagFrameLight* lights, const f32 (*shade)[MAG_SHADE_RAYS], int light_count,
                          const u32* relief) {
    int W = buffer->width, H = buffer->height, N = pixel < 1 ? 1 : pixel, pitch = buffer->pitch / 4;
    u32* px = (u32*)buffer->memory;
    if (N > 1)
        for (int by = 0; by < H; by += N)
            for (int bx = 0; bx < W; bx += N) {
                int cx = bx + N / 2 < W ? bx + N / 2 : W - 1, cy = by + N / 2 < H ? by + N / 2 : H - 1;
                u32 c = px[cy * pitch + cx];
                for (int y = by; y < by + N && y < H; ++y)
                    for (int x = bx; x < bx + N && x < W; ++x) px[y * pitch + x] = c;
            }
    const MagImage* lut = grade > 0 && amount > 0 ? MagImageAt(grade - 1) : NULL;
    int s = lut ? lut->height : 0;
    if (lut && (s < 2 || lut->width != s * s)) lut = NULL;
    if (!lut && vignette <= 0 && grain <= 0 && darkness <= 0) return;
    u32 generation = ++mag_look_generation ? mag_look_generation : ++mag_look_generation;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            u32 c = px[y * pitch + x];
            f32 v[3] = {(f32)((c >> 16) & 255), (f32)((c >> 8) & 255), (f32)(c & 255)};
            if (lut) { // ayni renk ayni sonuc: kare icinde renk onbellegi (piksel sanatinda az renk)
                u32 rgb = c & 0xFFFFFF, slot = (rgb * 2654435761u) >> 20;
                if (mag_look_cache_gen[slot] == generation && mag_look_cache_color[slot] == rgb) {
                    v[0] = mag_look_cache_value[slot][0];
                    v[1] = mag_look_cache_value[slot][1];
                    v[2] = mag_look_cache_value[slot][2];
                } else {
                    MagLookGradeColor(lut, s, amount, v);
                    mag_look_cache_gen[slot] = generation;
                    mag_look_cache_color[slot] = rgb;
                    memcpy(mag_look_cache_value[slot], v, sizeof(f32) * 3);
                }
            }
            if (darkness > 0) { // isik: ornek noktasi (blok merkezi) karanlikla carpilir, isiklar geri verir (22.5a)
                int sx = N > 1 ? (x / N * N + N / 2 < W ? x / N * N + N / 2 : W - 1) : x,
                    sy = N > 1 ? (y / N * N + N / 2 < H ? y / N * N + N / 2 : H - 1) : y;
                f32 qx = (f32)sx + 0.5f, qy = (f32)sy + 0.5f, L[3] = {1.0f - darkness, 1.0f - darkness, 1.0f - darkness};
                for (int k = 0; k < light_count; ++k) {
                    const MagFrameLight* l = &lights[k];
                    f32 dx = qx - l->x, dy = qy - l->y;
                    if (fabsf(dx) >= l->r || fabsf(dy) >= l->r) continue;
                    f32 d2 = dx * dx + dy * dy;
                    if (d2 >= l->r * l->r) continue;
                    const f32 dist = sqrtf(d2);
                    f32 t = 1.0f - dist / l->r, f = t * t * darkness;
                    if (l->soft > 0) f *= MagShadeAt(shade[k], l->soft, dx, dy, dist);
                    if (relief) f *= MagReliefLight(relief[sy * W + sx], dx, dy, l->r);
                    L[0] += f * l->red;
                    L[1] += f * l->green;
                    L[2] += f * l->blue;
                }
                for (int k = 0; k < 3; ++k) v[k] *= L[k] > 1 ? 1 : L[k];
            }
            if (vignette > 0) {
                f32 dx = ((f32)x + 0.5f) / (f32)W * 2.0f - 1.0f, dy = ((f32)y + 0.5f) / (f32)H * 2.0f - 1.0f,
                    d = (dx * dx + dy * dy) * 0.5f, k = 1.0f - vignette * d;
                v[0] *= k;
                v[1] *= k;
                v[2] *= k;
            }
            if (grain > 0) {
                f32 n = (f32)((int)(MagLookHash((u32)(x / N), (u32)(y / N), seed) >> 24) - 128) * grain * 0.25f;
                v[0] += n;
                v[1] += n;
                v[2] += n;
            }
            u32 out = 0;
            for (int k = 0; k < 3; ++k) {
                f32 q = v[k] < 0 ? 0 : v[k] > 255 ? 255 : v[k];
                out |= (u32)(int)(q + 0.5f) << (16 - 8 * k);
            }
            px[y * pitch + x] = out;
        }
}
// --- Parcaciklar ve ekran gecisleri (Asama 22.4b): durum ve API; cizim effects.c (game_api.c) ---------------------------
// Hazir parcaciklar: ortam (ekran alani, sarar), kaynak (surekli, yasam dongusu) ve patlama (bir kez). Yayici durumu mag_fx
// (narrative_state.h; kayit ve geri sarma). Oda degisince yayicilar silinir; oda kaydi "particles" yeni odada kurar.
enum { MAG_FX_AMBIENT, MAG_FX_SOURCE, MAG_FX_BURST };
typedef struct {
    const char* name;
    int kind, count;
    f32 life, speed, spread, gravity, size, drift, grow;
    u32 color, color2;
} MagParticlePreset;
static const MagParticlePreset mag_particle_presets[MAG_PARTICLE_PRESETS] = {
    {"dust", MAG_FX_AMBIENT, 48, 0, 14, 0, 0, 2, 0, 0, 0xCFC6A8, 0x8F8A78},
    {"rain", MAG_FX_AMBIENT, 140, 0, 900, 0, 0, 1, 0, 0, 0x7F94AA, 0x9FB4C8},
    {"snow", MAG_FX_AMBIENT, 90, 0, 55, 0, 0, 2, 24, 0, 0xF2F4F8, 0xC9D3DE},
    {"embers", MAG_FX_SOURCE, 28, 1.6f, 70, 0.6f, -30, 2, 6, 0, 0xFF9A3C, 0xFFD27A},
    {"smoke", MAG_FX_SOURCE, 18, 2.4f, 35, 0.35f, -10, 6, 10, 1.5f, 0x6E7378, 0x9AA0A6},
    {"sparks", MAG_FX_BURST, 24, 0.6f, 260, 3.1415926f, 600, 2, 0, 0, 0xFFE08A, 0xFFFFFF},
    {"debris", MAG_FX_BURST, 18, 0.7f, 190, 3.1415926f, 700, 4, 0, 0, 0x8A6A48, 0x5C4632}, // kirilan nesnenin parcalari
    {"fog", MAG_FX_AMBIENT, 14, 0, 11, 0, 0, 0, 0, 0, 0xB9C2CC, 0xB9C2CC}, // yumusak bulutlar (effects.c)
};
static const char* mag_transition_names[4] = {"fade", "wipe", "iris", "pixel"};
static int MagFxPreset(const char* name) {
    for (int i = 0; name && i < MAG_PARTICLE_PRESETS; ++i)
        if (!strcmp(name, mag_particle_presets[i].name)) return i;
    return -1;
}
static int MagFxTransitionByName(const char* name) {
    for (int i = 0; name && i < 4; ++i)
        if (!strcmp(name, mag_transition_names[i])) return i;
    return -1;
}
// Bitmis yayici: patlama omrunu, sureli kaynak sure+omrunu, sureli ortam suresini doldurdu.
static bool MagFxDone(const MagEmitter* em) {
    if (!em->active) return true;
    const MagParticlePreset* p = &mag_particle_presets[em->preset];
    f32 age = (f32)(mag_sim_tick - em->start) * MAG_FIXED_STEP;
    if (p->kind == MAG_FX_BURST) return age > p->life;
    return em->seconds > 0 && age > em->seconds + (p->kind == MAG_FX_SOURCE ? p->life : 0);
}
int Particles(int preset, f32 x, f32 y, int milliseconds) {
    int kind = preset;
    if (kind < 0 || kind >= MAG_PARTICLE_PRESETS) {
        MagLookFail("PARTICLES: PARTICLES_* preset");
        return -1;
    }
    if (!isfinite(x) || !isfinite(y) || fabsf(x) > 1.0e6f || fabsf(y) > 1.0e6f || milliseconds < 0 || milliseconds > 3600000) {
        MagLookFail("PARTICLES: finite position, milliseconds 0..3600000");
        return -1;
    }
    f32 seconds = (f32)milliseconds / 1000.0f;
    int slot = -1;
    for (int i = 0; i < MAG_EMITTERS && slot < 0; ++i)
        if (MagFxDone(&mag_fx.emitters[i])) slot = i;
    if (slot < 0) {
        MagLookFail("PARTICLES: 48 EMITTERS IN USE (StopParticles)");
        return -1;
    }
    MagEmitter* em = &mag_fx.emitters[slot];
    memset(em, 0, sizeof(*em)); // dolgu baytlari da sifir: durum ozeti kararli
    em->active = true;
    em->preset = (u8)kind;
    em->x = x;
    em->y = y;
    em->seconds = seconds;
    em->start = mag_sim_tick;
    em->seed = MagLookHash((u32)mag_sim_tick, (u32)slot, ++mag_fx.serial);
    return slot;
}
bool StopParticles(int id) {
    if (id == -1) {
        memset(mag_fx.emitters, 0, sizeof(mag_fx.emitters));
        return true;
    }
    if (id < 0 || id >= MAG_EMITTERS || !mag_fx.emitters[id].active) return MagLookFail("STOP PARTICLES: unknown emitter");
    memset(&mag_fx.emitters[id], 0, sizeof(mag_fx.emitters[id]));
    return true;
}
bool RoomTransition(int style) {
    int k = style;
    if (k < 0 || k > 3) return MagLookFail("ROOM TRANSITION: TRANSITION_*");
    mag_fx.transition = mag_fx.transition_base = k;
    return true;
}
// --- Isik, karanlik ve ses (Asama 22.5a) -------------------------------------------------------------------------------
// Karanlik odanin degeridir (0..100); isiklar nesneye (ya da oyuncuya) baglidir ve onu izler. Cizim LOOK komutunda:
// her piksel (1-karanlik) ile carpilir, isiklar karanligin aldigini rengiyle ve (1-d/r)^2 dusumuyle geri verir; yazilim
// (MagLookPixels) ve D3D11 golgelendiricisi ayni hesap. Gorme: karanlikta Sees yaricapi oyuncunun bulundugu yerin isigiyla
// olceklenir (en az %25). Ses: Noise bir noktadan yaricap kadar duyulur; devriye/bekci duyunca oraya bakmaya gider (Heard).
// Kosan oyuncu ayar "run_noise N" ile kendiliginden ses cikarir. Oda degisince isiklar, karanlik ve bekleyen sesler sifirlanir.
static bool MagAtmosPosition(int object, f32* x, f32* y) {
    if (object == PLAYER) {
        if (!mag_player.active) return false;
        *x = mag_player.x + mag_player.width * 0.5f;
        *y = mag_player.y + mag_player.height * 0.5f;
        return true;
    }
    int i = MagObjectIndex(object);
    if (i < 0 || !mag_objects[i].active) return false;
    *x = mag_props[i].x + mag_props[i].w * 0.5f;
    *y = mag_props[i].y + mag_props[i].d * 0.5f;
    return true;
}
bool Darkness(int percent) {
    if (percent < 0 || percent > 100) return MagLookFail("DARKNESS 0..100");
    mag_atmos.darkness = (f32)percent / 100.0f;
    return true;
}
bool Light(int object, f32 radius, u32 color) {
    f32 x, y;
    if (!MagAtmosPosition(object, &x, &y)) return MagLookFail("LIGHT: player or an active object");
    if (!isfinite(radius) || radius < 0 || radius > 4000 || color > 0xFFFFFF)
        return MagLookFail("LIGHT: radius 0..4000 (0 removes), color RRGGBB");
    int slot = -1;
    for (int i = 0; i < MAG_LIGHTS; ++i)
        if (mag_atmos.lights[i].active && mag_atmos.lights[i].object == object) slot = i;
    if (radius == 0) {
        if (slot >= 0) memset(&mag_atmos.lights[slot], 0, sizeof(mag_atmos.lights[slot]));
        return true;
    }
    for (int i = 0; i < MAG_LIGHTS && slot < 0; ++i)
        if (!mag_atmos.lights[i].active) slot = i;
    if (slot < 0) return MagLookFail("LIGHT: 64 LIGHTS IN USE");
    MagLight* l = &mag_atmos.lights[slot];
    memset(l, 0, sizeof(*l));
    l->active = true;
    l->object = object;
    l->radius = radius;
    l->color = color;
    return true;
}
static bool MagLightReaches(f32 lx, f32 ly, f32 x, f32 y); // light_walls.c
// Noktadaki isik duzeyi 0..1 (kanallarin en buyugu): gorme icin.
static f32 MagLightLevel(f32 x, f32 y) {
    f32 level = 0;
    for (int i = 0; i < MAG_LIGHTS; ++i) {
        const MagLight* l = &mag_atmos.lights[i];
        f32 lx, ly;
        if (!l->active || !MagAtmosPosition(l->object, &lx, &ly)) continue;
        f32 dx = x - lx, dy = y - ly, d2 = dx * dx + dy * dy;
        if (d2 >= l->radius * l->radius || !MagLightReaches(lx, ly, x, y)) continue;
        f32 t = 1.0f - sqrtf(d2) / l->radius;
        u32 c = l->color;
        u32 m = ((c >> 16) & 255) > ((c >> 8) & 255) ? (c >> 16) & 255 : (c >> 8) & 255;
        if ((c & 255) > m) m = c & 255;
        level += t * t * (f32)m / 255.0f;
    }
    return level > 1 ? 1 : level;
}
static f32 MagSightFactor(f32 x, f32 y) {
    if (MagDarkness() <= 0) return 1;
    f32 f = 1.0f - MagDarkness() * (1.0f - MagLightLevel(x, y));
    return f < 0.25f ? 0.25f : f;
}
static bool MagNoiseAt(f32 x, f32 y, f32 radius) {
    if (mag_atmos.noise_count >= MAG_NOISES) return MagLookFail("NOISE: 8 NOISES PER STEP");
    MagNoise* n = &mag_atmos.noises[mag_atmos.noise_count++];
    n->x = x;
    n->y = y;
    n->radius = radius * MagBodyScale();
    return true;
}
bool Noise(int object, f32 radius) {
    f32 x, y;
    if (!isfinite(radius) || radius <= 0 || radius > 4000) return MagLookFail("NOISE: radius 1..4000");
    if (object == PLAYER) {
        if (!mag_player.active || mag_kit.hidden) return false;
        x = mag_player.x + mag_player.width * 0.5f;
        y = mag_player.y + mag_player.height;
    } // saklanan ses cikarmaz
    else {
        int i = MagObjectIndex(object);
        if (i < 0 || !mag_objects[i].active) return MagLookFail("NOISE: player or an active object");
        x = mag_props[i].x + mag_props[i].w * 0.5f;
        y = mag_props[i].y + mag_props[i].d;
    }
    return MagNoiseAt(x, y, radius);
}
bool Heard(int object) {
    int i = MagObjectIndex(object);
    return i >= 0 && mag_agents[i].heard != 0;
}
// --- Gerilim, muzik katmanlari ve yonetmen (Asama 22.5b) ------------------------------------------------------------
// Gerilim 0..100 hedefe dogru akar (yukari 40/sn, asagi 20/sn). Hedef: oyunun Tension degeri ile yonetmenin degerinin
// buyugu. Muzik katmanlari ana muzikle ayni konumda dongude calar; gerilim esigi gecince 1 sn'de acilir, altina inince kapanir.
// Yonetmen (istege bagli, deterministik): kovalama, arayan/duyan bekci, yakin dusman, dusuk can ve karanliktan ham deger;
// evreler birikim -> doruk (75'e ulasinca, en cok 5 sn) -> dinlenme (8 sn, hedef %35) -> birikim. Hepsi adim icinde, kayda girer.
bool Tension(int percent) {
    if (percent < 0 || percent > 100) return MagAudioFail("TENSION 0..100");
    mag_tension.manual = (f32)percent;
    return true;
}
int TensionLevel(void) {
    return (int)(mag_tension.tension + 0.5f);
}
bool Director(bool enabled) {
    mag_tension.director = enabled ? 1 : 0;
    mag_tension.phase = enabled ? 1 : 0;
    mag_tension.phase_time = 0;
    return true;
}
int DirectorPhase(void) {
    return mag_tension.director ? mag_tension.phase : 0;
}
static MagVoice* MagMainMusic(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* v = &mag_audio.voices[i];
        if (v->file[0] && v->bus == AUDIO_MUSIC && v->loop && !v->layer) return v;
    }
    return NULL;
}
static void MagClearLayers(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].layer) memset(&mag_audio.voices[i], 0, sizeof(mag_audio.voices[i]));
    mag_tension.layers = 0;
}
bool MusicLayer(int sound, int from) {
    if (sound < 0 || sound >= MAG_SOUND_LIMIT || !mag_sound_bindings[sound][0] || from < 1 || from > 100)
        return MagAudioFail("MUSIC LAYER: loaded sound, tension 1..100");
    int asset = MagFindSound(mag_sound_bindings[sound]);
    if (asset < 0) return MagAudioFail("MUSIC LAYER: sound not loaded");
    int layer = -1;
    for (int i = 0; i < mag_tension.layers; ++i)
        if (mag_tension.sound[i] == sound) layer = i;
    if (layer >= 0) {
        mag_tension.from[layer] = from;
        return true;
    } // ayni katman: esik degisir
    if (mag_tension.layers == MAG_TENSION_LAYERS) return MagAudioFail("MUSIC LAYER: 4 layers");
    int slot = -1;
    for (int i = 0; i < MAG_VOICE_LIMIT && slot < 0; ++i)
        if (!mag_audio.voices[i].file[0]) slot = i;
    if (slot < 0 || mag_audio.serial == UINT64_MAX) return MagAudioFail("Voice capacity 16; music layer rejected");
    const MagVoice* track = MagMainMusic();
    MagVoice* v = &mag_audio.voices[slot];
    memset(v, 0, sizeof(*v));
    strcpy_s(v->file, sizeof(v->file), mag_sound_bindings[sound]);
    v->serial = ++mag_audio.serial;
    v->bus = AUDIO_MUSIC;
    v->loop = true;
    v->layer = mag_tension.layers + 1;
    v->position = track ? track->position % mag_sounds[asset].frames : 0;
    v->gain = mag_tension.tension >= (f32)from ? 1000 : 0;
    v->pitch = 100;
    v->delay = track ? track->delay : 0; // ana muzikle ayni yerden
    if (v->gain) v->flags |= MAG_VOICE_LAYER_ON;
    mag_tension.sound[mag_tension.layers] = sound;
    mag_tension.from[mag_tension.layers] = from;
    ++mag_tension.layers;
    return true;
}
static f32 MagDirectorRaw(void) {
    f32 raw = mag_kit.chase_status == 1 ? 90.0f : 0.0f;
    f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height;
    for (int i = 0; i < mag_prop_count; ++i) {
        if (!mag_objects[i].active) continue;
        const MagBehaviorAgent* a = &mag_agents[i];
        if (a->mode && a->memory > 0)
            raw = fmaxf(raw, 70);
        else if (a->heard)
            raw = fmaxf(raw, 50);
        if (mag_enemies[i].defined && mag_enemies[i].life > 0 && !mag_enemies[i].surrendered && mag_player.active) {
            f32 dx = mag_props[i].x + mag_props[i].w * 0.5f - px, dy = mag_props[i].y + mag_props[i].d - py,
                d = sqrtf(dx * dx + dy * dy) / MagBodyScale();
            if (d < 600) raw = fmaxf(raw, 60.0f * (1.0f - d / 600.0f));
        }
    }
    if (mag_player.active && mag_max_health > 0 && mag_health * 10 < mag_max_health * 3) raw += 20;
    raw += MagDarkness() * 20.0f;
    return raw > 100 ? 100 : raw;
}
static void MagTensionTick(f32 dt) {
    if (dt <= 0) return;
    MagTensionState* t = &mag_tension;
    f32 target = t->manual;
    if (t->director) {
        t->raw = MagDirectorRaw();
        t->phase_time += dt;
        if (t->phase < 1 || t->phase > 3) t->phase = 1;
        if (t->phase == 1 && t->tension >= 75) {
            t->phase = 2;
            t->phase_time = 0;
        } else if (t->phase == 2 && (t->phase_time >= 5 || t->raw < 40)) {
            t->phase = 3;
            t->phase_time = 0;
        } else if (t->phase == 3 && t->phase_time >= 8) {
            t->phase = 1;
            t->phase_time = 0;
        }
        target = fmaxf(target, t->phase == 3 ? t->raw * 0.35f : t->raw);
    }
    t->target = target;
    t->tension = t->tension < target ? fminf(target, t->tension + 40.0f * dt) : fmaxf(target, t->tension - 20.0f * dt);
    int step = (int)(1000.0f * dt + 0.5f);
    if (step < 1) step = 1;
    bool bar = MagMusicCrossed(true); // 25.7f: tempolu muzikte katman olcu basinda acilir/kapanir
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* v = &mag_audio.voices[i];
        if (!v->file[0] || !v->layer || v->layer > t->layers) continue;
        if (bar) {
            if (t->tension >= (f32)t->from[v->layer - 1])
                v->flags |= MAG_VOICE_LAYER_ON;
            else
                v->flags &= ~MAG_VOICE_LAYER_ON;
        }
        int want = (v->flags & MAG_VOICE_LAYER_ON) ? 1000 : 0;
        v->gain =
            v->gain < want ? (v->gain + step > want ? want : v->gain + step) : (v->gain - step < want ? want : v->gain - step);
    }
}
// Konumlu sesin duzeyi ve yonu (25.7f, sunum): dinleyici oyuncunun ayagi (oyuncu yoksa ses ortada). Yaricapin %30'una
// kadar tam, yaricapta sessiz (karesel azalma); yon yaricapin %60'inda en cok %80 tek yana.
static void MagVoiceSpatial(const MagVoice* v, f32* gain, f32* pan) {
    *gain = 1.0f;
    *pan = 0.0f;
    if (!(v->flags & MAG_VOICE_POSITIONED) || !mag_player.active) return;
    f32 dx = v->x - (mag_player.x + mag_player.width * 0.5f), dy = v->y - (mag_player.y + mag_player.height),
        d = sqrtf(dx * dx + dy * dy), r = v->radius > 0 ? v->radius : 1200.0f;
    f32 k = d <= r * 0.3f ? 1.0f : d >= r ? 0.0f : 1.0f - (d - r * 0.3f) / (r * 0.7f);
    *gain = k * k;
    *pan = fmaxf(-0.8f, fminf(0.8f, dx / (r * 0.6f)));
}
