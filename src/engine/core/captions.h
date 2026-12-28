// Ses altyazisi (Eksikler 19): duymayan ya da sesi kapali oynayan oyuncu icin calan sesin yazisi ("[kapi gicirdar]").
// Yazi project.mag'de: caption @sound.x Metin. Gorunmesi oyuncunun secenegi (OPTION.captions), penceresi window_sound.
#ifndef MAG_CAPTIONS_H
#define MAG_CAPTIONS_H
enum { MAG_CAPTION_LINES = 3 };
typedef struct {
    int option, side; // project.mag'deki ses satirinin sirasi; -1 solda, 1 sagda, 0 ortada
    i64 left_us;
} MagCaptionLine;
typedef struct {
    uint64_t heard[32]; // MAG_VOICE_LIMIT: duyulan sesin sirasi; duyulmuyorsa 0
    MagCaptionLine line[MAG_CAPTION_LINES]; // en eski ustte
    int count;
} MagCaptionState;
static MagCaptionState mag_captions;
static void MagResetCaptions(void) {
    memset(&mag_captions, 0, sizeof(mag_captions));
}
static void MagCaptionsTick(void); // captions.c
static void MagCaptionsDraw(void);
static bool MagCaptionsValidate(const MagCaptionState* c);
#endif
