// Efekt ve kare sesi (Eksikler 5): bir noktada bir kez oynayan efektler, nesneyle giden efektler ve elden hedefe parca
// parca uzayan silah. Uygulama spots.c (packages.c'de obstacles.c sonrasi). Kare kayitlari (cue, hit, stretch) animag.c'de.
#ifndef MAG_SPOTS_H
#define MAG_SPOTS_H
enum { MAG_SPOT_LIMIT = 48, MAG_REACH_LIMIT = 8 };
// Efektin kendi animasyonu (bekleme klibi) baslangic adimindan oynar: durum yalniz ne, nerede, ne zaman. Yeni alan yalniz sona.
typedef struct {
    uint64_t start;
    f32 x, y, base, angle; // base: cizim sirasi (ayak cizgisi); object doluysa x, y onun ayak noktasindan uzaklik
    int anim, object, ms, reserved; // anim: icerik sirasi + 1; ms 0: klip bir kez
} MagSpot;
typedef struct {
    uint64_t start;
    int object, ms;
    f32 x, y;
} MagReach; // Stretch: elden (x, y)'ye uzanan parca
static MagSpot mag_spots[MAG_SPOT_LIMIT];
static int mag_spot_count;
static MagReach mag_reaches[MAG_REACH_LIMIT];
static int mag_reach_count;
static void MagTickSpots(void);
static void MagResetSpots(void);
static bool MagSpotFire(int animation, f32 x, f32 y, f32 base); // icerik sirasiyla, verilen derinlikte
static bool MagPropAnimPose(int k, int index, int speaker, uint64_t tick, MagAnimPose* pose); // exploration.c
static int MagPropSpeaker(void);
static MagAnimPose* MagPoseOf(int object); // v2.c
static void MagSpotsBegin(void);
static void MagSpotsUntil(f32 foot);
static void MagHitMark(const MagAnimPose* pose, int object, f32 fx, f32 fy);
static void MagCueFire(int object, const MagAnimPose* pose, f32 center, f32 feet, f32 width, f32 height);
static void MagDrawStretch(int object, const MagAnimPose* pose, f32 center, f32 feet, f32 width, f32 height, bool behind);
#endif
