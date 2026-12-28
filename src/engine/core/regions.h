// Yasayan dunya (Eksikler 16): kosullu nesneler, oda metni ve bolgeler. packages.c'de project.c'den once.
// Tanimlar veridir (project.mag 'region', 'region_level'; oda 'when', 'region'); durum yalniz MagRegionState'tir.
#ifndef MAG_REGIONS_H
#define MAG_REGIONS_H
enum { MAG_REGION_LIMIT = 16, MAG_REGION_LEVELS = 8, MAG_WHEN_LIMIT = 128 };
// Bir duzeyin gorunusu ve sesi. Verilmeyen alan (-1 / bos) bir onceki duzeyden gelir.
typedef struct {
    int vignette, grain, darkness, pixel, amount, particles, line; // yuzde; amount: renk tablosunun gucu
    char grade[72], ambience[72], music[72];
} MagRegionLevel;
typedef struct {
    char name[32], value_name[32], event[64];
    int value, line; // value: sayac sirasi (project.mag 'value')
    f32 rate; // dakikada puan
    int maximum, levels[MAG_REGION_LEVELS], level_count;
    int health, damage, speed; // deger en yuksekken dusmanlara eklenen yuzde
    MagRegionLevel look[MAG_REGION_LEVELS + 1]; // 0: ilk esigin alti
} MagRegionDef;
// --- Durum: kayda girer; yeni alan yalniz sona ---
typedef struct {
    f32 carry, since; // carry: sayaca yazilmamis kusurat; since: duzey degiseli gecen sure (sn)
    int percent, level, before; // percent: RegionRate - 100
    bool started; // ilk duzey olay calistirmaz
} MagRegionState;
static MagRegionState mag_regions[MAG_REGION_LIMIT];
typedef struct { // OtherSide(): oda kurulunca oyuncu ayni yerin aynadaki karsiligina konur
    bool pending;
    f32 x, y; // onceki odadaki yeri (sol ust)
    int direction;
} MagCrossing;
static MagCrossing mag_crossing;
static void MagCrossingPlaced(void);
static bool MagReadRoomText(const char* file, char* text, size_t cap); // room_text.c
static bool MagScreenCond(const char* s, bool* value);
static void MagRegionsReset(void);
static void MagWhenTick(bool entering);
static void MagRegionsTick(f32 dt);
static int MagRegionByName(const char* name);
static f32 MagRegionFactor(int property); // HEALTH, DAMAGE, SPEED: bu odadaki dusmanlarin carpani
static f32 MagDarkness(void); // odanin ve bolgenin karanligi, 0..1
static bool MagDoorShut(int id, bool say); // v2.c: anahtar, kosul ya da boss arenasi
static void MagDataRoom(void);
static void MagKitFire(const char* name);
static void MagBindingsRefresh(int object); // v2.c
#endif
