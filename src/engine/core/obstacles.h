// Gecis ve engel (Eksikler 4): durum ve bildirimler. Uygulama obstacles.c (packages.c'de physics.c sonrasi).
#ifndef MAG_OBSTACLES_H
#define MAG_OBSTACLES_H
enum { MAG_PIT_LIMIT = 32, MAG_FLEE_LIMIT = 16, MAG_FLEE_POINTS = 16, MAG_BREAK_LIMIT = 64, MAG_KEEP_LIMIT = 512 };
// Karo ve engel turleri. Yuruyen oyuncuyu gecilmez ve alcak; atilani yalniz gecilmez; dusmani cukur da durdurur.
enum { MAG_TILE_SOLID = 1, MAG_TILE_HIDE = 2, MAG_TILE_LADDER = 4, MAG_TILE_LOW = 8, MAG_TILE_PIT = 16 };
enum {
    MAG_BLOCK_AIR = MAG_TILE_SOLID,
    MAG_BLOCK_WALK = MAG_TILE_SOLID | MAG_TILE_LOW,
    MAG_BLOCK_ACTOR = MAG_TILE_SOLID | MAG_TILE_LOW | MAG_TILE_PIT
};
typedef struct {
    bool air, safe; // air: bu atilmada alcak engel gecilir; safe: guvenli yer var
    int damage; // suren dususun hasari
    f32 fall, lock, safe_x, safe_y; // fall: dususten kalan sure; lock: donunce kisa bekleme
} MagGround; // yeni alan yalniz sona
typedef struct {
    int object, damage; // damage -1: ayardaki fall_damage
    char event[48];
} MagPit;
typedef struct {
    int object, count;
    f32 radius, x[MAG_FLEE_POINTS], y[MAG_FLEE_POINTS];
    char done[48];
} MagFlee;
typedef struct {
    int object, life, maximum, effect, sound, broken; // effect/sound/broken: sira + 1 (0 yok)
    u32 key; // keep: oda + ad ozeti (0: odaya donunce yeniden saglam)
    f32 flash;
    int anim; // kirilinca oynayan efekt animasyonu: icerik sirasi + 1 (0 yok)
} MagBreakable; // yeni alan yalniz sona
static MagGround mag_ground;
static MagPit mag_pits[MAG_PIT_LIMIT];
static int mag_pit_count;
static MagFlee mag_flees[MAG_FLEE_LIMIT];
static int mag_flee_count;
static MagBreakable mag_breaks[MAG_BREAK_LIMIT];
static int mag_break_count;
static u32 mag_kept[MAG_KEEP_LIMIT]; // kirik kalan nesneler (oda + ad ozeti); oyun boyunca
static int mag_kept_count;
static void MagSweepFeet(f32* px, f32* py, f32 dx, f32 dy, bool air); // exploration.c
static bool MagPitRect(f32 x, f32 y, f32 w, f32 d);
static f32 MagPitSweep(f32 at, f32 next, f32 size, f32 cross, f32 cross_size, bool horizontal);
static bool MagPartitionPath(f32 ax, f32 ay, f32 bx, f32 by, f32 w, f32 d, int block);
static void MagTickGround(f32 dt);
static void MagTickBreaks(f32 dt);
static f32 MagFallShrink(void);
static f32 MagBreakShake(int id);
static void MagDashPlan(f32 speed, f32 dt);
static void MagDashLand(void);
static bool MagHitTarget(int i, f32 px, f32 py, f32* tx, f32* ty, f32* half);
static bool MagBreakHit(int id, int damage);
static MagFlee* MagFleeOf(int object);
static void MagKitFire(const char* name); // play_kit.c
static f32 MagEnemyLift(int id); // gameplay.c: ziplayan dusmanin yuksekligi
#endif
