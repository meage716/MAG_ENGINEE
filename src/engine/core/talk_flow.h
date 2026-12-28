// Konusmanin akisi (Eksikler 18): konusma gecmisi, kendiliginden ilerleme, okunmus yaziyi hizli gecme, sureli secenek ve
// satirin seslendirmesi. Uygulama talk_flow.c (game_api.c'de tale.c sonrasi); durum mag_flow (durum + disk).
#ifndef MAG_TALK_FLOW_H
#define MAG_TALK_FLOW_H
enum { MAG_HISTORY = 64, MAG_HISTORY_BYTES = 512 };
enum { MAG_LINE_NODE = 1, MAG_LINE_CHOICE, MAG_LINE_SAY };
// Gecmisin satiri. NODE: index dugum, alt akilli cevap + 1; CHOICE: index secilen secenek; SAY: who konusan karakterin icerik
// sirasi (-1 yok), yazi text'te. Dugum ve secenek yazisi gosterilirken okunur: dil degisince gecmis de degisir.
typedef struct {
    int kind, index, alt, who;
    char text[MAG_HISTORY_BYTES];
} MagTalkLine;
// Yeni alan yalniz sona (kayit uyumu).
typedef struct {
    MagTalkLine line[MAG_HISTORY]; // halka: next siradaki yazilacak yer
    int count, next;
    int open, scroll; // gecmis penceresi acik; alttan kac satir yukarida
    int fresh, hold; // fresh: bu satir ilk kez goruluyor; hold: hizli gecmede iki satir arasi adim
    i64 wait_us, timer_us; // kendiliginden ilerlemenin ve sureli secenegin sayaci
    uint64_t page; // wait_us hangi sayfaya ait
    u8 read[MN_NODES / 8], read_reply[MN_CHOICES / 8]; // okunmus dugum ve akilli cevaplar
    int run; // kosu acik (OPTION.run: tusa basinca acilir, basinca kapanir)
} MagTalkFlow;
static MagTalkFlow mag_flow;
static void MagProfileRecall(void); // tale.c
static void MagProfileRead(int node, int alt);
static bool mag_flow_ate; // bu adimin girdisini gecmis penceresi aldi (durum degil: her adim yeniden)
// Ayar dosyasindan gelenler (durum degil; MagInitialize siler). Tus -1: yok.
static struct {
    int history_key, auto_key, skip_key;
} mag_flow_config = {KEY_TAB, -1, KEY_CTRL};
static void MagResetFlow(void) {
    memset(&mag_flow, 0, sizeof(mag_flow));
    mag_flow_config.history_key = KEY_TAB;
    mag_flow_config.auto_key = -1;
    mag_flow_config.skip_key = KEY_CTRL;
}
static void MagFlowEnter(int node, int alt); // konusma dugumu acildi (narrative.c)
static void MagFlowChosen(int choice);
static void MagFlowSaid(const char* text, int who); // Say, Inspect ve ara sahne yazisi
static bool MagFlowInput(void); // gecmis penceresinin girdisi (screens.c)
static void MagFlowStep(void);
static void MagFlowDraw(void);
static int MagFlowVoiceLevel(void); // calan satir sesinin duzeyi 0..100, yoksa -1 (agiz; presentation.c)
static bool MagRunning(void); // oyuncu kosuyor mu: kosu tusu basili ya da acik (OPTION.run)
static bool MagFlowOpen(void) {
    return mag_flow.open != 0;
}
static i64 MagFlowTimeLimit(void); // acik dugumun secim suresi us; 0 suresiz
static int MagFlowTimeChoice(void); // sure bitince secilecek secenek (choices sirasi) ya da -1
static bool MagFlowVoicePlaying(void);
static bool MagFlowValidate(const MagTalkFlow* f);
#endif
