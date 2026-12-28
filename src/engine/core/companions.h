// Yoldaslar (Eksikler 19): COMPANION ozelligi verilen yaratik oyuncuyla kapidan gecer, "bekle" denince kaldigi odada durur.
// Kim oldugu adi ve sablonuyla bellidir: baska odada ayni ad ve sablonla bir kayit varsa o da ayni kisidir (iki tane olmaz).
#ifndef MAG_COMPANIONS_H
#define MAG_COMPANIONS_H
enum { MAG_PARTY = 16 };
enum { MAG_PARTY_NONE, MAG_PARTY_FOLLOWS, MAG_PARTY_WAITS, MAG_PARTY_HOME, MAG_PARTY_DEAD }; // HOME: ayrildi, kendi odasina doner
typedef struct {
    char name[32]; // oda dosyasindaki ad; bos: yuva bos
    int home, tpl, mode, room; // home/room: oda sirasi + 1 (room 0: yolda); tpl: sablon sirasi
    int object, life, apart; // object: bu odadaki tutamaci; apart: oyuncudan uzak kaldigi adim
    f32 x, y; // bekledigi yer
} MagCompanion; // yeni alan yalniz sona
static MagCompanion mag_party[MAG_PARTY]; // durum + disk
static int mag_party_count;
static void MagResetParty(void) { // yeni oyun (MagInitialize)
    memset(mag_party, 0, sizeof(mag_party));
    mag_party_count = 0;
}
static bool mag_enemy_unchecked; // yoldas once oyuncunun yerinde dogar, sonra yanina konur (combat.c Enemy); durum degil
static bool MagPartySet(int object, int mode);
static int MagPartyMode(int object);
static void MagPartyGather(void);
static void MagPartyLeave(void);
static void MagPartyTick(void);
static f32 MagPartySpeed(int slot, f32 speed);
static const MagCompanion* MagPartyAt(int slot); // nesne yuvasi -> yoldas (yanimizda ya da bekleyen), yoksa NULL
static bool MagPartyValidate(const MagCompanion* p, int count);
#endif
