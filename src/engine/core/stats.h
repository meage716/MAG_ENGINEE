// Statlar, hasar turleri, guclenmeler ve yetenekler (Eksikler 6): project.mag tanimlari, durum ve bildirimler.
// Tanimlar (stat, damage, ability satirlari) veridir, MagProject'te durur; ayristirma project.c, uygulama stats.c
// (packages.c'de spots.c sonrasi). Stat numarasi project.mag'deki siradir: yeni satir sona eklenir.
#ifndef MAG_STATS_H
#define MAG_STATS_H
enum {
    MAG_STAT_BASE = 1000, // Get/Set'te stat ozelligi: MAG_STAT_BASE + sira (STAT_AD sabiti)
    MAG_STAT_LIMIT = 24,
    MAG_DAMAGE_LIMIT = 8,
    MAG_ABILITY_LIMIT = 16,
    MAG_ABILITY_SLOT = 16, // tus eslemesinde yetenegin yuvasi (INPUT_LEFT + 16 + sira)
    MAG_BOOST_LIMIT = 128,
    MAG_STRUCK_LIMIT = 64,
    MAG_BEAM_LIMIT = 16
};
// Statin motordaki gorevi ('as ...'); yoksa yalniz oyunun sayisi.
enum {
    MAG_ROLE_NONE,
    MAG_ROLE_HEALTH, // azami can (MAX_HEALTH ile ayni deger)
    MAG_ROLE_DAMAGE, // saldiri gucu (DAMAGE ile ayni deger)
    MAG_ROLE_SPEED, // yurume/kosu/dusman hizi, yuzde
    MAG_ROLE_ATTACK_SPEED, // dizi, silah ve dusman saldirisinin hizi, yuzde
    MAG_ROLE_REACH, // vurus menzili, yuzde
    MAG_ROLE_HASTE, // yetenek beklemesi: taban x 100 / (100 + deger)
    MAG_ROLE_LIFESTEAL, // verilen hasarin yuzdesi kadar can
    MAG_ROLE_COUNT
};
static const char* const mag_stat_roles[MAG_ROLE_COUNT] = {"none",         "health", "damage", "speed",
                                                           "attack_speed", "reach",  "haste",  "lifesteal"};
typedef struct {
    char name[32];
    f32 start, low, high; // start: oyuncunun baslangici; dusman 0'dan (yuzde gorevlerinde 100'den) baslar
    int role, line;
} MagStatDef;
typedef struct {
    char name[32], resist_name[32];
    int resist, line; // resist: direnc statinin sirasi, -1 yok
} MagDamageDef;
typedef struct {
    char name[32], event[64], clip[32], cost_name[32];
    int key, charges, cost, cost_value, line; // key -1: yalniz UseAbility; cost_value: sayac sirasi, -2 stamina, -1 yok
    f32 cooldown; // saniye
    bool locked; // SetAbility acana kadar kapali
} MagAbilityDef;
// --- Durum: kayda girer; yeni alan yalniz sona ---
typedef struct {
    int charges;
    f32 cool; // siradaki hakkin dolmasina kalan (saniye)
    bool off;
} MagAbilityState;
typedef struct {
    f32 stat[MAG_STAT_LIMIT], taken, stun, steal; // taken: alinan hasar yuzdesi - 100; steal: can calmanin kusurati
    f32 push_x, push_y, push_left; // savrulma: kalan yol ve sure
    int hits, type; // hits: isabet sayaci (ON_HIT); type: saldirisinin turu (0: ilk tur)
    MagAbilityState ability[MAG_ABILITY_LIMIT];
} MagHero;
typedef struct {
    int object, property, percent, source;
    f32 left; // saniye; -1: suresiz
} MagBoost;
typedef struct {
    uint64_t start;
    int image, from, to, ms; // image: icerik sirasi + 1
} MagBeam;
static MagHero mag_hero;
static MagBoost mag_boosts[MAG_BOOST_LIMIT];
static int mag_boost_count;
static int mag_struck[MAG_STRUCK_LIMIT]; // son vurusun hedefleri (foreach ... in hits)
static int mag_struck_count;
static MagBeam mag_beams[MAG_BEAM_LIMIT];
static int mag_beam_count;
static int mag_boss_stun = 100, mag_stun_again; // ayar boss_stun (yuzde), stun_again (ms); durum degil
static void MagStatsProject(void); // proje yuklenince: baslangic degerleri
static void MagResetStats(void);
static void MagResetStatsRoom(void);
static void MagTickStats(f32 dt);
static void MagTickAbilities(void);
static void MagTickBeams(void);
static void MagDrawBeams(void);
static f32 MagStatNeutral(int stat);
static f32 MagStatGet(int object, int stat);
static bool MagStatSet(int object, int stat, f32 value);
static int MagStatByName(const char* name);
static int MagDamageTypeByName(const char* name);
static int MagAbilityByName(const char* name);
static f32 MagMovePercent(int object); // 1 normal
static f32 MagAttackSpeed(int object); // 1 normal
static f32 MagReachFactor(int object); // 1 normal
static f32 MagBoostOf(int object, int property); // yuzde toplami
static int MagAttackPowerOf(int object); // guclenmeyle saldiri gucu
static int MagResistDamage(int attacker, int target, int amount, int type); // 0: hic hasar yok
static void MagLifesteal(int attacker, int dealt);
static void MagStruckBegin(void);
static void MagStruckAdd(int handle);
static bool MagHeroStunned(void);
static bool MagLineClear(f32 x0, f32 y0, f32 x1, f32 y1, int ignore); // combat.c: dusman olmayan engel yoksa
static int MagSurrenderClip(int enemy);
static int MagStunClip(int enemy);
#endif
