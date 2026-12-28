// Ara sahne oynaticisi (Eksikler 8, Sinematik Yonetmen): icerik turu cinema (cinemas/*.mag). Sahne bir zaman cizelgesidir:
// katmanlar (gorsel, animasyon, renk, yazi) anahtar karelerle hareket eder; kamera kayar ve yakinlasir; isaretler (cue) ses,
// alt yazi, sarsinti, konusma, olay, oyuncu yurutme ve secim calistirir. Uygulama cinema.c (game_api.c'de screens.c oncesi).
//
//   MAG_CINEMA 1
//   title Catilar
//   size 960 540                 koordinat olcusu (sahnenin eni ve boyu)
//   length 20000                 ms
//   cover true                   true: oyunu orter; false: odanin ustunde oynar, kamera odayi gezer
//   freeze true                  sahne surerken dunya durur
//   back 05070A   bars 36        zemin rengi, sinema seridi (piksel)
//   skip hold                    hold: kullan tusunu basili tut; tap: bir kez bas; off
//   loop 4000                    (istege bagli) sona gelince bu ana doner; menunun arkasi icin
//   layer gok image @image.gok
//   layer kate anim @anim.kate cekim [once]
//   layer perde color 000000
//   layer yazi text LONDRA, 1878
//   option gok depth=30 tile=x from=0 to=9000 font=@font.x color=EBE9E3 size=200 align=center view=down speed=100
//   key gok 0 x=480 y=270 scale=100 rot=0 alpha=0
//   key gok 1500 alpha=100 ease=inout      bu ana nasil gelinir: linear, in, out, inout, hold
//   key camera 0 x=480 y=270 zoom=100
//   cue 1200 sound @sound.ruzgar
//   cue 2000 say s1 3500 @character.kate Metin     (konusan yoksa -; sure 0: tusa basinca surer)
//   cue 9000 choice "Git" gitti "Kal" kaldi        (hedef: mark adi ya da end)
//   end room @room.cati 320 410
//
// Atlanan sahne oynanan sahneyle ayni duruma varir: atlama, kalan isaretleri sirayla uygular (yalniz tek seferlik ses, alt yazi
// ve sarsinti gecilir); secim ve konusmada durur, cunku onlara oyuncu karar verir.
#ifndef MAG_CINEMA_H
#define MAG_CINEMA_H
enum {
    MAG_CINE_LAYERS = 64,
    MAG_CINE_KEYS = 2048,
    MAG_CINE_CUES = 512,
    MAG_CINE_DEFS = 8,
    MAG_CINE_ACTORS = 16,
    MAG_CINE_SEEN = 128,
    MAG_CINE_CHOICES = 6,
    MAG_CINE_CAMERA = -1,
    MAG_CINE_BYTES = 262144,
    MAG_CINE_MAX_MS = 3600000
};
enum { MAG_CL_IMAGE, MAG_CL_ANIM, MAG_CL_COLOR, MAG_CL_TEXT, MAG_CL_KINDS };
enum { MAG_CP_X, MAG_CP_Y, MAG_CP_SCALE, MAG_CP_ROT, MAG_CP_ALPHA, MAG_CP_W, MAG_CP_H, MAG_CP_PROPS };
enum { MAG_CE_LINEAR, MAG_CE_IN, MAG_CE_OUT, MAG_CE_INOUT, MAG_CE_HOLD, MAG_CE_COUNT };
enum {
    MAG_CC_SOUND,
    MAG_CC_MUSIC,
    MAG_CC_AMBIENCE,
    MAG_CC_SAY,
    MAG_CC_TALK,
    MAG_CC_SHAKE,
    MAG_CC_EVENT,
    MAG_CC_FLAG,
    MAG_CC_VALUE,
    MAG_CC_GIVE,
    MAG_CC_TAKE,
    MAG_CC_QUEST,
    MAG_CC_MOVE,
    MAG_CC_FACE,
    MAG_CC_ANIM,
    MAG_CC_SHOW,
    MAG_CC_HIDE,
    MAG_CC_EFFECT,
    MAG_CC_ROOM,
    MAG_CC_WAIT,
    MAG_CC_CHOICE,
    MAG_CC_MARK,
    MAG_CC_JUMP,
    MAG_CC_KINDS
};
enum { MAG_CEND_NONE, MAG_CEND_ROOM, MAG_CEND_EVENT, MAG_CEND_SCREEN, MAG_CEND_CINEMA, MAG_CEND_TALK, MAG_CEND_KINDS };
enum { MAG_CSKIP_HOLD, MAG_CSKIP_TAP, MAG_CSKIP_OFF };
static const char* const mag_cine_layers[MAG_CL_KINDS] = {"image", "anim", "color", "text"};
static const char* const mag_cine_props[MAG_CP_PROPS] = {"x", "y", "scale", "rot", "alpha", "w", "h"};
static const char* const mag_cine_eases[MAG_CE_COUNT] = {"linear", "in", "out", "inout", "hold"};
static const char* const mag_cine_cues[MAG_CC_KINDS] = {
    "sound", "music", "ambience", "say",  "talk", "shake",  "event", "flag", "value",  "give", "take", "quest",
    "move",  "face",  "anim",     "show", "hide", "effect", "room",  "wait", "choice", "mark", "jump"};
static const char* const mag_cine_ends[MAG_CEND_KINDS] = {"none", "room", "event", "screen", "cinema", "talk"};
static const char* const mag_cine_skips[3] = {"hold", "tap", "off"};
static const char* const mag_cine_views[4] = {"down", "left", "right", "up"};
static const char* const mag_cine_aligns[3] = {"left", "center", "right"};
static const char* const mag_cine_tiles[4] = {"none", "x", "y", "xy"};
typedef struct {
    char name[32], ref[72], clip[24], font[72], text[256];
    int kind, line, depth, tile, size, align, view, speed, palette, from, to; // depth ve size yuzde; to 0: sahnenin sonu
    u32 color;
    bool once;
} MagCineLayer;
typedef struct {
    int layer, t, mask, ease; // layer: MAG_CINE_CAMERA ya da katman sirasi; mask: verilen ozellikler (1 << MAG_CP_*)
    f32 v[MAG_CP_PROPS];
    char on[32]; // kamera: bu nesneyi (ya da player) ortala; x, y yerine
} MagCineKey;
typedef struct {
    int t, kind, line, ms, n; // ms: sure; n: sayi (sarsinti gucu, deger, adet, bayrak)
    f32 x, y;
    char id[32], ref[72], word[32]; // id: alt yazinin kimligi, isaret adi; ref: icerik ya da ad; word: klip, yon, islem
    char text[512]; // alt yazi; secimde "metin\nhedef\n..." ciftleri
} MagCineCue;
typedef struct {
    int asset, line, layer_count, key_count, cue_count;
    char id[80], error[160], title[96];
    f32 w, h;
    int length, bars, skip, loop; // loop -1: yok
    bool ok, cover, freeze;
    u32 back;
    int end, end_xy;
    char end_ref[72];
    f32 end_x, end_y;
    MagCineLayer layers[MAG_CINE_LAYERS];
    MagCineKey keys[MAG_CINE_KEYS]; // katmana, sonra zamana gore sirali
    MagCineCue cues[MAG_CINE_CUES]; // zamana gore sirali
} MagCinemaDef;
// Oynayan sahne. Durum + disk: kayit, geri sarma ve yeniden oynatma sahnenin ortasinda da ayni sonucu verir. Yeni alan yalniz sona.
typedef struct {
    int cue; // yuruten isaret + 1
    f32 x, y; // baslangic ayak noktasi
} MagCineActor;
typedef struct {
    int asset, tick, next,
        wait; // asset: icerik sirasi + 1; tick: sahne saati (60/sn); wait: MAG_CC_WAIT, CHOICE, SAY, TALK ya da 0
    int cue, choice, hold, hint; // cue: bekleyen isaret; hold: atlama tusu kac adimdir basili; hint: atla yazisinin kalan adimi
    int say, say_end; // gorunen alt yazi (isaret + 1) ve bitis ani (ms)
    int shake, shake_from, shake_end; // guc, ms
    bool cutscene, follow, camera, place; // onceki kilit; kameranin onceki hali; sahne kamerayi kullandi; oda degisince yer
    bool ghost; // cue hide player: oyuncu sahnede cizilmez
    bool skipping, closing; // atlama oda degisiminden sonra surer; bitti, son oda kuruluyor
    f32 zoom, camera_x, camera_y, place_x, place_y;
    MagCineActor actors[MAG_CINE_ACTORS];
    int actor_count, seen_count;
    uint64_t seen[MAG_CINE_SEEN]; // bir kez oynanan sahnelerin ozeti (oda kaydi "cinema @x once")
    int until; // 0: atlama sona kadar; degilse bu ana (ms) kadar uygulanir ve sahne oradan oynar (MagCinemaFrom)
} MagCinemaState;
static MagCinemaState mag_cinema;
static char mag_cinema_error[160];
static void MagResetCinema(void) {
    memset(&mag_cinema, 0, sizeof(mag_cinema));
    mag_cinema_error[0] = 0;
}
static bool MagCinemaCovers(void); // sahne oyunu tamamen ortuyor
static bool MagCinemaFreezes(void); // sahne surerken dunya durur
static bool MagCinemaCuts(void); // sahne oyunu orterken arkada oda degisir: kararma yok
static bool MagCineWalks(int object, bool* run); // sahne bu nesneyi (PLAYER) yurutuyor
static void MagCinemaTick(f32 dt);
static void MagCinemaActors(void); // yurutulen oyuncu ve nesneler (MagEndExploration icinde)
static void MagCinemaDraw(void);
static void MagCinemaPlaced(void); // oda kuruldu: bekleyen yer
static bool MagCinemaEnter(const char* ref, bool once); // oda kaydi
static bool MagCinemaValidate(const MagCinemaState* s);
static const MagCinemaDef* MagCinemaDefOf(int asset);
static bool MagCinemaParse(const char* text, MagCinemaDef* d);
static void MagCinemaScene(const MagCinemaDef* d, f32 ms, f32 x, f32 y, f32 w, f32 h, f32 dx, f32 dy);
#endif
