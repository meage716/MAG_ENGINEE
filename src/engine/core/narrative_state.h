#ifndef MAG_NARRATIVE_STATE_H
#define MAG_NARRATIVE_STATE_H
// Butun oyun icin sinirlar (Eksikler 2; eskiden 16 karakter, 32 gorev, 32 diyalog, 128 dugum, 256 secenek). Dugum ve
// secenek dizileri icerik kadar yer tutar (MnDefinitions.nodes/choices buyur); quests ve used kayda sabit boyla girer.
enum {
    MN_CHARACTERS = 64,
    MN_QUESTS = 128,
    MN_DIALOGUES = 512,
    MN_NODES = 8192,
    MN_CHOICES = 4096,
    MN_RULES = 8,
    MN_EFFECTS = 8,
    MN_LOG = 128
};
enum { MN_FLAG, MN_VALUE, MN_ITEM, MN_QUEST_STATUS, MN_QUEST_STEP, MN_COUNT }; // MN_COUNT: oynayis sayaclari (tale.h)
enum { MN_EQ, MN_NE, MN_GE, MN_LE, MN_GT, MN_LT };
enum { MN_SETFLAG, MN_SETVALUE, MN_ADDVALUE, MN_GIVE, MN_TAKE, MN_START, MN_ADVANCE, MN_FAIL, MN_AFTER };
typedef struct {
    int kind, id, op;
    i64 expected;
    int line;
} MnRule;
typedef struct {
    int kind, id;
    i64 amount;
    char event[64];
    int line;
} MnEffect;
enum { MN_PORTRAITS = 16 };
typedef struct {
    char mood[24], image[64], mouth[64], blink[64];
} MnPortrait; // image: @image.x; mouth, blink: bu duygunun canli portre katmanlari (Eksikler 18)
// Karaktere ozel konusma gorunusu (Eksikler 7): karakter dosyasinda look|anahtar|deger. 0 / bos: verilmedi.
typedef struct {
    char box[64], plate[64], theme[64], voice[64]; // kutu ve etiket resmi, konusurken calan tema, harf tiki
    u32 text, name, echo, edge; // renkler (siyah 1 yazilir); echo: bir an geriden gelen golge yazi, edge: titreyen kenar
    int speed; // yazi hizi yuzde (100: oyunun hizi)
    int pause; // satir sonunda bekleme ms
    int shake; // kutunun titremesi piksel
    int hush; // konusurken muzik ve ortam sesinin kisilmasi yuzde
    int pale; // konusurken ekran kenarlarinin kararmasi yuzde
    int pitch; // harf tikinin perdesi yuzde
} MnTalkStyle;
enum { MN_ALIASES = 4 };
typedef struct {
    char name[96];
    MnRule rule;
} MnAlias; // kosul tutarken gorunen ad: ilk tutan (Aynadaki adam -> Valentin)
enum { MN_OVERLAYS = 4 };
typedef struct {
    char image[64];
    MnRule rule;
} MnOverlay; // portrenin ustune ayni cerceveyle cizilen resim (28.4): kosulu tutanlarin hepsi, dosyadaki sirayla
typedef struct {
    char key[64], name[96], font[64];
    MnPortrait portrait[MN_PORTRAITS];
    int portraits;
    MnTalkStyle look;
    MnAlias alias[MN_ALIASES];
    int aliases;
    MnOverlay overlay[MN_OVERLAYS];
    int overlays;
    char mouth[64], blink[64]; // canli portre (Eksikler 18): acik agiz ve kapali goz katmani; duygunun kendisininki once
} MnCharacter; // font: @font.x (bos: varsayilan)
enum { MN_QUEST_STEPS = 32, MN_QUEST_TEXT = 301 };
typedef struct {
    bool defined;
    char key[64], title[128];
    int steps, rewards;
    MnEffect reward[4];
    char about[MN_QUEST_TEXT], goal[MN_QUEST_STEPS][MN_QUEST_TEXT]; // oyuncunun okudugu ozet ve adim adim hedef
} MnQuest;
typedef struct {
    char key[48], next[48], text[2049], who[64];
    int dialogue, line, character, effects;
    MnEffect effect[MN_EFFECTS];
    bool best; // pick|dugum|best: metinsiz dugumde tutan dallarin en ozeli (Eksikler 7)
    char image[64]; // picture|dugum|@image.x: konusulurken yakindan bakilan resim
    int time_ms; // time|dugum|saniye|secenek: secim suresi (0 yok) ve sure bitince secilen (Eksikler 18)
    char time_to[48], voice[64]; // voice|dugum|@sound.x: satirin seslendirmesi
} MnNode; // 25.6a: who/character dugumun konusani (-1: diyalogun), effect girince; metinsiz dugum kendiliginden ilerler
// alt: akilli cevap (Eksikler 7): dugumun metninin yerine, kosullari tutunca soylenen metin; secenek degildir.
enum { MN_CHOICE_TEXT = 301 }; // secenek en cok 300 bayt (uzunu alt satira gecer); akilli cevap dugum metni kadar uzun olabilir
typedef struct {
    char key[48], next[48], text[2049];
    int node, line;
    bool once, hidden, any, alt;
    int rules, effects;
    MnRule rule[MN_RULES];
    MnEffect effect[MN_EFFECTS];
    uint64_t stable;
    char voice[64]; // voice|dugum|@sound.x|cevap: akilli cevabin sesi
} MnChoice;
typedef struct {
    bool defined;
    char key[64], speaker[64], entry[48], script[64];
    int character;
    uint64_t script_fingerprint;
    int first_node, node_count, first_choice, choice_count; // diyalogun dugum ve secenekleri dizilerde ardisiktir
} MnDialogue;
// Ara laf (25.6c): oda kaydi "bark ad @dialogue.x [yaricap]" (v2.c); oda kurulurken dolar, durum degil (kayit acilinca oda
// yeniden kurulur). Cizim presentation.c MagDrawBarks.
typedef struct {
    int object, slot;
    f32 radius;
} MagBark;
enum { MAG_BARK_LIMIT = 64, MAG_PROP_ANIM_LIMIT = 128 };
static MagBark mag_barks[MAG_BARK_LIMIT];
static int mag_bark_count;
// Nesne animasyonu (oyun denemesi): oda kaydi "anim ad @anim.x [down|left|right|up]" (v2.c); oda kurulurken dolar, durum degil.
// Durumsuz cizim (exploration.c MagDrawPropAnim): bekleme klibi adim sayacindan; oyuncu onunla konusurken talk klibi ve
// oyuncuya doner. Nesnenin gorseli yerine cizilir, boyu nesnenin piksel olcegi.
typedef struct {
    int object, set, dir;
} MagPropAnim;
static MagPropAnim mag_prop_anims[MAG_PROP_ANIM_LIMIT];
static int mag_prop_anim_count;
// Nesnede oynayan klip (27.8a): PlayAnimation(nesne, "ad") yazar; durum ve disk bolgesi (kayitla doner). Oda degisince
// tutamaclar olur, giris de kendiliginden gecersiz kalir (cizim tutamaci yeniden bulamaz). loop klip doner, once klip
// son karesinde kalir (diz cokmus son poz gibi).
typedef struct {
    int object, clip;
    uint64_t start;
} MagPropPlay;
static MagPropPlay mag_prop_plays[MAG_PROP_ANIM_LIMIT];
static int mag_prop_play_count;
// Fizik (27.7, physics.c): govdeler ve alan kuvvetleri; durum ve disk bolgesi. Oda kurulurken kayitlardan dolar.
enum { MAG_BODY_LIMIT = 64, MAG_FORCE_LIMIT = 16 };
typedef struct {
    int object;
    f32 vx, vy, mass, friction, bounce;
    bool fixed;
} MagBody;
typedef struct {
    int object;
    f32 fx, fy;
    int friction; // surtunme carpani yuzde (100 = degismez)
} MagForce;
static MagBody mag_bodies[MAG_BODY_LIMIT];
static int mag_body_count;
static MagForce mag_forces[MAG_FORCE_LIMIT];
static int mag_force_count;
typedef struct {
    MnCharacter characters[MN_CHARACTERS];
    MnQuest quests[MN_QUESTS];
    MnDialogue dialogues[MN_DIALOGUES];
    MnNode* nodes;
    MnChoice* choices;
    int characters_count, nodes_count, choices_count, nodes_room, choices_room;
    uint64_t fingerprint;
} MnDefinitions; // nodes/choices: MnLoadDefinitions ayirir, MnFreeDefinitions birakir
typedef struct {
    int status, step, rewards;
} MnQuestState;
typedef struct {
    i64 tick, before, after;
    int kind, id, line;
    char event[96];
} MnChange;
typedef struct {
    i64 tick;
    uint64_t choice;
} MnDecision;
typedef struct {
    int enabled, dialogue, node, page, focus, why, why_page;
    uint64_t fingerprint;
    MnQuestState quests[MN_QUESTS];
    unsigned char used[MN_CHOICES];
    MnChange log[MN_LOG];
    int log_count, log_cursor;
    MnDecision decisions[MN_LOG];
    int decision_count, decision_cursor;
    int alt, reserved; // acik dugumde secilen akilli cevap: choices sirasi + 1
} MnState;
static char mag_narrative_context[96];
static int mag_narrative_source_line;
static MnDefinitions mag_narrative_def;
static MnState mag_narrative;
static char mag_narrative_error[256];
static void MagResetNarrative(void);
static void MagNarrativeObserve(int kind, int id, i64 before, i64 after);
// Editor (Eksikler 14): bayrak, sayi, esya ya da gorev yazilirken (MN_FLAG ..., numara, once, sonra). Oyunda NULL; oyunu degistirmez.
static void (*mag_change_hook)(int kind, int id, i64 before, i64 after);
static bool MagNarrativeValidate(const MnState* state);
static void MagNarrativeInput(void);
static void MagNarrativeDraw(void);
static void MagNarrativeEncodeInput(GameInput* input);
// Sunum (Asama 20.3, presentation.c): daktilo, portre ve metin efektleri Say ve konusmada ortak.
typedef struct {
    i64 elapsed_us;
    uint64_t key;
    int skip, cps, say_speaker, say_page;
} MagPresentState;
static MagPresentState mag_present;
static void MagPresentReset(void);
static void MagPresentTick(f32 dt);
static bool MagPresentDone(void);
static void MagPresentSkip(void);
static void MagPresentSayInput(void);
static void MagPresentDrawSay(void);
static bool MagPresentSayValid(const char* text, int speaker);
// Film seridi (Asama 20.4, storyboard.c): arka planda yeniden yurutme sirasinda dis adimlar beklenir.
static bool mag_story_stepping;
static int MagStoryPhase(void);
static void MagStoryService(void);
// Yazi tipleri (Asama 21.1, fonts.c): varsayilan font adi durum bolgesinde ("" = yerlesik 5x7).
static char mag_font_default[64];
static void MagFontText(int font, f32 x, f32 y, u32 color, const char* text, f32 scale);
static void MagFontsReset(void);
static int MagFontFind(const char* ref);
static int MagFontCurrent(void);
static int MagFontLine(int font);
static int MagFontAdvance(int font, u32 prev, u32 c);
// Gorsel UI ekranlari (Asama 21.3, screens.c). Acik ekran yigini durum bolgesinde.
enum { MAG_SCREEN_STACK = 8, MAG_SCREEN_LISTS = 6 };
typedef struct {
    int count, asset[MAG_SCREEN_STACK], focus[MAG_SCREEN_STACK], item, quest, slot;
    int scroll[MAG_SCREEN_STACK][MAG_SCREEN_LISTS], select[MAG_SCREEN_STACK][MAG_SCREEN_LISTS]; // her listenin kendi secimi
    char pressed[32];
    int note; // defter listesinde secili not (0 en yeni; Eksikler 7)
    int page[MAG_SCREEN_STACK], confirm, confirm_pick, wait_key, floor; // Eksikler 9: sayfa, onay (oge+1), beklenen tus (eylem+1)
    uint64_t opened[MAG_SCREEN_STACK]; // acildigi adim (giris animasyonu, arka sahne)
    f32 roll[MAG_SCREEN_STACK], pointer_x, pointer_y; // akan yazinin yeri (tasarim pikseli)
    bool pointer_moved;
} MagScreenState; // item/quest/slot: listelerde secili (21.4)
static MagScreenState mag_screen;
static void MagScreenInput(void);
static void MagScreenDraw(void);
// Hazir davranislar (Asama 21.6a, play_kit.c): gezilen odalar, acik belge ve sayfasi, kayit noktasi, birlestirmede ilk esya.
enum { MAG_KIT_ROOMS = 256 };
typedef struct {
    bool visited[MAG_KIT_ROOMS], at_save, points_only, hidden, chase_armed, chase_timed, chase_seen, chase_has_escape;
    int reading, page, save_cost, combine, chase_enemy, chase_trigger, chase_escape, chase_status;
    f32 chase_left, chase_seconds, chase_hid;
    char note[96], chase_done[48], chase_caught[48];
} MagKitState; // reading/combine: esya+1, save_cost: bedel esyasi+1; chase_status 0 yok 1 suruyor 2 kacildi 3 yakalandi (21.6b)
static MagKitState mag_kit;
// Gorunum (Asama 22.4a, look.c): son islem degerleri. base oyun geneli (ayar dosyasi, API), now gecerli (oda kaydi "look").
typedef struct {
    int pixel, grade;
    f32 vignette, grain, amount;
} MagLookValues; // pixel 0/1 kapali; grade: gorsel tutamaci+1 (0 yok), amount karisim
typedef struct {
    MagLookValues now, base;
} MagLookState;
static MagLookState mag_look;
// Parcaciklar ve ekran gecisleri (Asama 22.4b, look.c + effects.c). Yayici: hazir ad, konum, sure, tohum, baslangic adimi.
enum { MAG_EMITTERS = 48, MAG_PARTICLE_PRESETS = 8 };
enum { MAG_TRANSITION_FADE, MAG_TRANSITION_WIPE, MAG_TRANSITION_IRIS, MAG_TRANSITION_PIXEL };
typedef struct {
    uint64_t start;
    f32 x, y, seconds;
    u32 seed;
    bool active;
    u8 preset;
} MagEmitter;
typedef struct {
    MagEmitter emitters[MAG_EMITTERS];
    int transition, transition_base;
    u32 serial;
} MagFxState; // transition: oda kaydi o odada, base oyun geneli
static MagFxState mag_fx;
static uint64_t mag_sim_tick; // game_api.c'deki adim sayaci (ayni birim; gecici tanim)
// Isik, karanlik ve ses (Asama 22.5a, look.c). Isik nesneye bagli (tutamac; PLAYER olabilir). Sesler davranis adiminda islenir.
enum { MAG_LIGHTS = 64, MAG_NOISES = 8 };
typedef struct {
    f32 radius;
    int object;
    u32 color;
    bool active;
} MagLight;
typedef struct {
    f32 x, y, radius;
} MagNoise;
typedef struct {
    MagLight lights[MAG_LIGHTS];
    MagNoise noises[MAG_NOISES];
    int noise_count;
    f32 darkness, run_noise;
} MagAtmosState; // darkness 0..1; run_noise: kosan oyuncunun ses yaricapi (ayar)
static MagAtmosState mag_atmos;
// Gerilim (Asama 22.5b, look.c): gecerli/hedef/oyunun degeri, yonetmen evresi (0 kapali 1 birikim 2 doruk 3 dinlenme), muzik katmanlari.
enum { MAG_TENSION_LAYERS = 4 };
typedef struct {
    f32 tension, target, manual, raw, phase_time;
    int director, phase, layers, sound[MAG_TENSION_LAYERS], from[MAG_TENSION_LAYERS];
} MagTensionState;
static MagTensionState mag_tension;
// Tilemap hucre degisiklikleri (Asama 25.3b, tilemap.c SetTile): oda sirasi, katman, hucre, yeni deger (-1 bos).
enum { MAG_TILE_EDITS = 256 };
typedef struct {
    short room, layer, column, row, tile;
} MagTileEdit;
typedef struct {
    MagTileEdit edits[MAG_TILE_EDITS];
    int count;
} MagTileState;
static MagTileState mag_tile_state;
static f32 MagSightFactor(f32 x, f32 y);
static bool MagNoiseAt(f32 x, f32 y, f32 radius);
static void MagKitClear(void);
static bool MagKitInput(void);
static void MagKitDraw(void);
static bool MagKitReading(void);
static void MagKitVisit(int ordinal);
static void MagKitUseSavePoint(int cost);
static void MagKitUseRead(int item);
static bool MagKitSaveGate(void);
static void MagKitCombineSelected(int item);
static bool MagKitWord(const char* bind, char* out, size_t cap);
// Ekranda gorunen arayuz kutulari (son kare; editorun UI rolu onizlemede sag tikla kaynagina gider). Durum degil; kare
// listesi baslarken (MagFrameBegin) silinir. kind 1 ekran ogesi (asset, item), 2 motor penceresi (id MAG_WIN_*;
// can ve silah paneli de), 4 pencerenin icindeki yazi (id MSG_*, asset pencere, item satir).
enum { MAG_UI_HITS = 128 };
typedef struct {
    f32 x, y, w, h;
    int kind, id, asset, item;
} MagUiHit;
static MagUiHit mag_ui_hits[MAG_UI_HITS];
static int mag_ui_hit_count;
static void MagUiHitAdd(int kind, int id, int asset, int item, f32 x, f32 y, f32 w, f32 h) {
    if (mag_ui_hit_count >= MAG_UI_HITS || w <= 0 || h <= 0) return;
    mag_ui_hits[mag_ui_hit_count++] = (MagUiHit){x, y, w, h, kind, id, asset, item};
}
// Harita ogesinin gorunusu (ekran dosyasinda map ogesinin here= room= unknown= line= box= text=; 0: varsayilan).
typedef struct {
    u32 accent, here, room, unknown, line, text, dim; // here/room/unknown: kutu kenari, ici biraz koyu
    int box; // kutunun hucredeki payi, yuzde (0: 72)
    const char* mark; // bilinen ama gezilmemis oda yazisi (bos: "?")
    int floor; // bakilan katin simdiki odanin katindan farki (Eksikler 9)
    const char* here_image; // simdiki odanin isareti (@image.x) ya da bos
} MagMapStyle;
static bool mag_screen_sample; // editorun tuvali: ornek degerler (screens.c); oyunda hep false
static void MagKitDrawMap(f32 x, f32 y, f32 w, f32 h, f32 s, const MagMapStyle* st);
static void MagKitMapReset(void);
static void MagKitTick(f32 dt);
static void MagKitFire(const char* name);
static void MagKitEnterRoom(int ordinal);
static void MagKitUseHide(int object);
static bool MagKitChaseRecord(int enemy, int trigger, int escape, f32 seconds, const char* done, const char* caught);
static bool MagScreenModal(void);
static void MagScreensReset(void);
static void MagScreenClear(void);
static const char* MagScreenError(void);
static bool MagScreenAte(void);
static bool MagScreenSettings(const char* menu, const char* pause, const char* map, const char* hud);
// HUD (25.9): oyun sirasinda hep cizilen, girdi almayan ekran. Ayar 'hud @ui.x' (taban), oda kaydi 'hud @ui.x|none' o oda
// icin; durum degil (veriden kurulur). Icerik sirasi; -1 yok.
static int mag_screen_hud = -1, mag_screen_hud_base = -1;
static void MagScreenDrawHud(void);
#endif
