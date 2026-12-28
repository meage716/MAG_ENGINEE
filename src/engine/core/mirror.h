// Ayna ve su yansimasi (Eksikler 16): oda kaydi 'mirror alan [water] [player|all] [delay MS] [as @anim.x] [opacity %]
// [tint RRGGBB %] [floor N]'. Alan camin (suyun) dikdortgenidir; yansima onun disina tasmaz. Aynada karakterin onu ve arkasi
// yer degistirir. delay: yansima o kadar geriden gelir. REFLECTION 0 olan karakterin yansimasi yoktur.
#ifndef MAG_MIRROR_H
#define MAG_MIRROR_H
enum { MAG_MIRROR_LIMIT = 8, MAG_MIRROR_STEPS = 128 };
typedef struct {
    char area[32], as[72];
    bool water;
    int show, delay, opacity, dim, floor_, set; // show: 0 oyuncu ve yaratiklar, 1 yalniz oyuncu, 2 nesneler de; delay: adim
    u32 color; // floor_: camin altindan yere uzaklik (-1 kendiliginden); set: as animasyonu (-1 yok)
} MagMirrorDef;
// --- Durum: yalniz aynali odada dolar; yeni alan yalniz sona ---
typedef struct {
    f32 x, y;
    int set, state, frame, variant, direction, side;
} MagMirrorStep;
typedef struct {
    int head, count;
    MagMirrorStep step[MAG_MIRROR_STEPS];
} MagMirrorTrail;
static MagMirrorTrail mag_mirror_trail;
static const char* MagMirrorRecord(char** w, int n, MagMirrorDef* out); // NULL: tamam, degilse beklenen yazim
static void MagMirrorTick(void);
static void MagMirrorsBegin(void); // su yansimalari zeminin hemen ustune
static void MagMirrorsUntil(f32 foot);
#endif
