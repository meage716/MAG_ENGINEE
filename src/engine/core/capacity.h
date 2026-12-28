// Kapasiteler (Asama 22.2b): oda basina nesne (prop, alan, kapi, dusman ayni yuvalarda), dusman, esya, ses ve eylem sinirlari
// project.mag'den ayarlanir: "capacity props 256". Varsayilan kapasitede diziler statik yedek dizilerdir (motor baslamadan ve
// araclarda da gecerli); farkli kapasite istenince diziler arenadan yeniden ayrilir (Project, Player/Room'dan once).
// Kapasite asimi acik hatayla bildirilir (hata kanalinda KAPASITE).
// 27.3: kapasite proje iceriginden kendiliginden hesaplanir (project.c MagCapacityAuto: en kalabalik oda, esya/ses/eylem
// sayisi); 'capacity' satiri yalniz daha fazlasini istemek icindir. Kapasite bir calisma boyunca sabittir (Project'te
// kurulur). Kayit semasi kapasiteden bagimsizdir: daha kucuk kapasiteyle alinan kayit yuklenir (snapshot_codec.c).
// Tutamac = nesil * MAG_HANDLE_STRIDE + yuva (world_objects.c): kapasite degisse de tutamaclar gecerli kalir.
#ifndef MAG_CAPACITY_H
#define MAG_CAPACITY_H
#include <windows.h>
// Oyun durumundaki yapi bununla sifirlanir, "= (Tur){0}" ile degil: derleyici alanlar arasindaki dolgu baytlarini oldugu gibi
// birakabilir; iz ozeti ve kayit bayt bayt karsilastirildigindan ayni oyun geri sarmada farkli gorunur.
#define MAG_CLEAR(x) memset(&(x), 0, sizeof(x))
typedef struct {
    int props, enemies, items, sounds, actions;
} MagCapacity;
enum { MAG_PROP_DEFAULT = 128, MAG_ENEMY_DEFAULT = 32, MAG_ITEM_DEFAULT = 32, MAG_SOUND_DEFAULT = 32, MAG_ACTION_DEFAULT = 16 };
enum { MAG_PROP_MAX = 16384, MAG_ENEMY_MAX = 16384, MAG_ITEM_MAX_KINDS = 4096, MAG_SOUND_MAX = 4096, MAG_ACTION_MAX = 256 };
enum { MAG_HANDLE_STRIDE = MAG_PROP_MAX }; // tutamac adimi: kapasiteden bagimsiz (27.3)
enum { MAG_ROOM_TEXT_BYTES = 1 << 20 }; // oda dosyasi en cok 1 MiB (27.3; eskiden 32 KB)
static const MagCapacity mag_cap_default = {MAG_PROP_DEFAULT, MAG_ENEMY_DEFAULT, MAG_ITEM_DEFAULT, MAG_SOUND_DEFAULT,
                                            MAG_ACTION_DEFAULT};
static const MagCapacity mag_cap_min = {16, 1, 8, 8, 4};
static const MagCapacity mag_cap_max = {MAG_PROP_MAX, MAG_ENEMY_MAX, MAG_ITEM_MAX_KINDS, MAG_SOUND_MAX, MAG_ACTION_MAX};
static MagCapacity mag_cap = {MAG_PROP_DEFAULT, MAG_ENEMY_DEFAULT, MAG_ITEM_DEFAULT, MAG_SOUND_DEFAULT, MAG_ACTION_DEFAULT};
#define MAG_PROP_LIMIT (mag_cap.props)
#define MAG_ENEMY_LIMIT (mag_cap.enemies)
#define MAG_ITEM_LIMIT (mag_cap.items)
#define MAG_SOUND_LIMIT (mag_cap.sounds)
#define MAG_ACTION_LIMIT (mag_cap.actions)
static char mag_capacity_error[200];
static const char* MagCapacityError(void) {
    return mag_capacity_error;
}
// Kapasite dolu: hata kanalina (KAPASITE) acik metin. kind: "props", "enemies", "items", "sounds", "actions".
static void MagCapacityFull(const char* kind, int limit) {
    sprintf_s(mag_capacity_error, sizeof(mag_capacity_error),
              "CAPACITY %s %d FULL - RAISE IT WITH 'capacity %s N' IN project.mag", kind, limit, kind);
}
// Arena: tek ayirma alani; ayrilir ve islenir, tek tek serbest birakilmaz. Kapasite degisince bastan doldurulur.
enum { MAG_ARENA_RESERVE = 256u << 20 };
static unsigned char* mag_arena;
static size_t mag_arena_used, mag_arena_committed;
static void MagArenaReset(void) {
    mag_arena_used = 0;
}
static void* MagArenaAlloc(size_t bytes) {
    if (!mag_arena) {
        mag_arena = VirtualAlloc(NULL, MAG_ARENA_RESERVE, MEM_RESERVE, PAGE_NOACCESS);
        if (!mag_arena) return NULL;
    }
    size_t start = (mag_arena_used + 63) & ~(size_t)63;
    if (bytes > MAG_ARENA_RESERVE || start > MAG_ARENA_RESERVE - bytes) return NULL;
    size_t end = start + bytes;
    if (end > mag_arena_committed) {
        size_t commit = (end + 65535) & ~(size_t)65535;
        if (commit > MAG_ARENA_RESERVE) commit = MAG_ARENA_RESERVE;
        if (!VirtualAlloc(mag_arena + mag_arena_committed, commit - mag_arena_committed, MEM_COMMIT, PAGE_READWRITE)) return NULL;
        mag_arena_committed = commit;
    }
    mag_arena_used = end;
    memset(mag_arena + start, 0, bytes);
    return mag_arena + start;
}
#endif
