// Hikaye anlatimi (Eksikler 7): oynayis sayaclari (olum, yukleme ...), butun kayitlarda ortak hafiza, tus istemi (Tip),
// inceleme kutusu (Inspect), yakindan bakma (LookAt), defter ve metin isaretleri ({key use}, {value x}, {count deaths}).
// Uygulama tale.c (game_api.c'de narrative.c sonrasi); durum mag_tale (durum + disk).
#ifndef MAG_TALE_H
#define MAG_TALE_H
enum { MAG_COUNTS = 6, MAG_TIPS = 128, MAG_NOTES = 64, MAG_NOTE_BYTES = 256, MAG_SPEAKER_NOTE = -2 };
static const char* const mag_count_names[MAG_COUNTS] = {"deaths", "loads", "saves", "skips", "minutes", "opens"};
static int MagCountByName(const char* name) {
    for (int i = 0; i < MAG_COUNTS; ++i)
        if (!strcmp(name, mag_count_names[i])) return i;
    return -1;
}
typedef struct {
    uint64_t source; // diyalog/dugum/anahtar ozeti: dil degisince yeniden bulunur (0: yalniz metin)
    char text[MAG_NOTE_BYTES];
} MagNote;
// Yeni alan yalniz sona (kayit uyumu).
typedef struct {
    uint64_t run; // oynanisin kimligi (yalniz oyun penceresinde verilir; 0: yok)
    i64 counts[MAG_COUNTS], steps; // steps: oynanan adim (minutes bundan)
    uint64_t seen[MAG_TIPS]; // bir kez gosterilen istemler (metin ozeti)
    int seen_count, note_count;
    char tip[256];
    i64 tip_us;
    int tip_key, tip_reserved; // tip_key: bu tusa basilinca istem kapanir (tus + 1)
    char look[72]; // LookAt: Say acikken gosterilen resim
    MagNote notes[MAG_NOTES];
    f32 hush, pale; // konusanin muzigi kismasi ve ekrani karartmasi (0..1, yumusak)
    uint64_t voice_key;
    int voice_shown, voice_reserved; // harf tiki
    i64 total_steps; // oyuncunun oteki oynanislarinin toplam suresi (profil; PLAYTIME)
} MagTaleState;
static MagTaleState mag_tale;
static char mag_journal[72]; // ayar journal @dialogue.x; durum degil (MagInitialize siler)
static int mag_tip_ms = 5000; // ayar tip_time
static bool mag_tale_loaded; // kayit yuklendi (recovery.c otomatik kaydin baslangicini yeniler)
static bool mag_talk_cancel = true; // ayar talk_cancel: P konusmayi yarida birakir
static void MagResetTale(void) {
    memset(&mag_tale, 0, sizeof(mag_tale));
    mag_journal[0] = 0;
    mag_tip_ms = 5000;
}
static i64 MagCountRead(int id);
static const char* MagExpand(const char* text); // konusma metni: tuslar {cap}..{/cap} olur
static const char* MagExpandPlain(const char* text); // duz yazi: tuslar [E] olur
static void MagTaleDeath(void);
static void MagTaleLoaded(const MagTaleState* before);
static void MagTaleTick(f32 dt);
static void MagTipDraw(void);
static bool MagTaleValidate(const MagTaleState* t);
#endif
