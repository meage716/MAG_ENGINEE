// Basarimlar (Eksikler 19): project.mag'deki 'award ad KOSUL [@image.x] [hidden] | Baslik | Aciklama' satirlari. Kosul (UI'daki
// show= ile ayni yazim) tutunca ya da Award("ad") cagrilinca kazanilir; oyuncunun profil dosyasinda saklanir (tale.c).
#ifndef MAG_AWARDS_H
#define MAG_AWARDS_H
enum { MAG_AWARD_LIMIT = 64, MAG_AWARD_QUEUE = 8 };
typedef struct {
    char name[28], cond[64], image[72]; // cond bos: yalniz kod verir
    char title[96], about[240];
    bool hidden; // kazanilana kadar adi gorunmez
    int line;
} MagAwardDef;
typedef struct {
    u8 earned[MAG_AWARD_LIMIT];
    int queue[MAG_AWARD_QUEUE], waiting; // gosterilecek bildirimler; ilki ekranda
    i64 shown_us; // ekrandaki bildirimin gecen suresi
} MagAwardState;
static MagAwardState mag_awards;
static void MagResetAwards(void) { // yeni oyun (MagInitialize); profildekiler MagProfilePush ile geri gelir
    memset(&mag_awards, 0, sizeof(mag_awards));
}
static bool MagScreenCond(const char* s, bool* value); // screens.c
static int MagAwardByName(const char* name); // awards.c
static int MagAwardCount(void);
static const char* MagAwardText(int award, bool about);
static void MagAwardsTick(void);
static void MagAwardsDraw(void);
static bool MagAwardsValidate(const MagAwardState* a);
#endif
