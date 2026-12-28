#ifndef MAG_H
#define MAG_H
#include "mag_types.h"

// Ortak C turleri; fonksiyon sozlesmeleri api/catalog.inc kaynagindan uretilir.
typedef struct { int id,parent; i64 fork_step; bool protected_branch; char name[64],reason[128]; } MagBranchInfo;
// Film seridi ani (Asama 20.4): kayitli bir secim; kaynak diyalog dosyasi ve secim satiri.
typedef struct { i64 step; int line; char dialogue[64],node[48],choice[48],text[97],file[128]; } MagStoryMoment;

typedef enum {
    KEY_W, KEY_A, KEY_S, KEY_D, KEY_R,
    KEY_P, KEY_SPACE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ESCAPE, KEY_SHIFT, KEY_E, KEY_F,
    KEY_1, KEY_2, KEY_3, KEY_4, KEY_MOUSE_LEFT, KEY_TAB, KEY_ENTER,
    KEY_B, KEY_C, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_Q, KEY_T, KEY_U, KEY_V, KEY_X, KEY_Y, KEY_Z,
    KEY_0, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12,
    KEY_CTRL, KEY_ALT, KEY_BACKSPACE, KEY_MOUSE_RIGHT,
    KEY_COUNT
} MagKey;

typedef enum { UI_TOP_LEFT, UI_TOP_RIGHT, UI_CENTER, UI_BOTTOM_LEFT, UI_BOTTOM_RIGHT } MagAnchor;
// Eylemler tuslardan ayri bir aralikta: Pressed/Held/Released hem tus hem eylem alir.
// Oyunun kendi eylemleri INPUT_CUSTOM, INPUT_CUSTOM+1, ... (en fazla 32 eylem).
typedef enum { INPUT_LEFT=100, INPUT_RIGHT, INPUT_UP, INPUT_DOWN, INPUT_RUN, INPUT_USE, INPUT_ATTACK, INPUT_DODGE, INPUT_MENU, INPUT_CUSTOM } MagInputAction;

typedef enum { AUDIO_EFFECTS, AUDIO_MUSIC, AUDIO_AMBIENCE, AUDIO_UI } MagAudioBus;
// CLIP_PICKUP / CLIP_OPEN / CLIP_TALK / CLIP_FALL yalniz Play / PlayClip ile oynar (motor kendiliginden secmez);
// CLIP_CLIMB oyuncu merdivendeyken kendiliginden.
typedef enum { CLIP_IDLE, CLIP_WALK, CLIP_RUN, CLIP_ATTACK, CLIP_HURT, CLIP_DEATH, CLIP_DODGE, CLIP_PICKUP, CLIP_OPEN, CLIP_TALK, CLIP_FALL, CLIP_CLIMB } MagClip;

typedef enum { BEHAVIOR_NONE, BEHAVIOR_IDLE, BEHAVIOR_PATROL, BEHAVIOR_CHASE, BEHAVIOR_RETURN, BEHAVIOR_FOLLOW, BEHAVIOR_MOVE, BEHAVIOR_BLOCKED,
               BEHAVIOR_FLEE } MagBehavior; // BEHAVIOR_FLEE: kacis yolunda (Flee)
typedef enum { BOSS_BRUTE, BOSS_DUELIST, BOSS_HUNTER } MagBossStyle;
typedef enum { MINI_NONE, MINI_RUNNING, MINI_WON, MINI_FAILED, MINI_CANCELLED } MagMiniStatus;

typedef enum { HIT_NONE, HIT_SOFT, HIT_BALANCED, HIT_HEAVY } MagHitFeel;

typedef enum { SIDE_LEFT, SIDE_RIGHT, SIDE_TOP, SIDE_BOTTOM } MagSide;

typedef enum { GROUP_WORLD, GROUP_ACTOR, GROUP_DECOR, GROUP_TRIGGER,
               GROUP_1, GROUP_2, GROUP_3, GROUP_4 } MagGroup;

typedef enum { FACE_DOWN, FACE_LEFT, FACE_RIGHT, FACE_UP } MagDirection;

typedef enum { ITEM_GENERAL, ITEM_KEY, ITEM_CONSUMABLE, ITEM_QUEST } MagItemGroup;

typedef enum { MINI_LOCK, MINI_DOCUMENTS, MINI_ALIGN, MINI_CUSTOM } MagMiniType; // MINI_CUSTOM: kendi olay fonksiyonuyla (21.6b)

typedef enum { WEAPON_UNARMED, WEAPON_KNIFE, WEAPON_SWORD, WEAPON_LONGSWORD, WEAPON_SPEAR } MagWeapon;

// Her nesne bir tutamactir: Prop/Enemy/Trigger'in dondurdugu kimlikler ve asagidaki sabitler.
typedef enum { PLAYER = -2, CAMERA = -3, GAME = -4 } MagHandle;
// Collection / CollectionAt ve betikte foreach (o in objects | enemies | doors | areas | inventory | hits).
typedef enum { COLLECTION_OBJECTS, COLLECTION_ENEMIES, COLLECTION_DOORS, COLLECTION_AREAS, COLLECTION_INVENTORY,
               COLLECTION_HITS } MagCollection; // hits: son vurusun (vurus, HitLine, HitCircle, Strike) hedefleri

// Get/Set/Add ile okunan ve yazilan ozellikler. Hangi nesnede gecerli olduklari katalogda.
typedef enum {
    X, Y, WIDTH, HEIGHT, SCALE, COLOR, VISIBLE, FACING,
    SPEED, WALK_SPEED, RUN_SPEED, USE_RANGE,
    HEALTH, MAX_HEALTH, STAMINA, MAX_STAMINA, DAMAGE, ATTACK_DELAY, WEAPON,
    LIFETIME, GROUP, MOVING, BEHAVIOR,
    BOSS, BOSS_STYLE, PHASE, PHASE_AT,
    ZOOM, BACKGROUND, ANIMATION, SPRITE, DEPTH,
    LAYER, // cizim katmani: -1 arka (zemin, hep altta), 0 normal (ayak cizgisine gore), 1 on (hep ustte)
    ROTATION, // derece; yalniz gorsel (carpisma kutusu donmez)
    FLIP, // 1: gorsel yatay aynali
    COMBO_REACH, COMBO_SPEED, // oyuncu: dizi vuruslarinin menzili ve hizi, yuzde (100 normal)
    COMBO_ANGLE, // oyuncu: dizi vuruslarinin yay genisligi, yuzde (100 normal; 360 dereceyi gecmez)
    DASH_READY, DASHING, // oyuncu: 0 iken atilma baslamaz (betik haklari yonetir); atilma suruyor mu (salt okunur)
    DRAW_SCALE, // cizimin bir pikseli oyunda kac piksel (salt okunur): boy degisince betikteki mesafeler de uysun
    LOW, // nesne: 1 alcak engel (yuruyen durur, atilan ustunden gecer; gorusu ve vurusu kesmez)
    JUMP, // dusman: yol ararken alcak engeli ve cukuru en cok bu kadar piksel atlayarak gecer (0 atlamaz)
    DAMAGE_TYPE, // vuruslarinin turu: DAMAGE_AD sabiti (project.mag damage satiri); 0 ilk tur
    DAMAGE_TAKEN, // aldigi hasar, yuzde (100 normal, 50 yarisi, 0 hic); Damage'in ham hasarina islemez
    COMBO_STEP, // oyuncu: suren dizi vurusunun sirasi (1, 2, 3 ...), vurmuyorsa 0 (salt okunur)
    ATTACK_RANGE, // dusman: vurus menzili, piksel (0: olagan, govde boyu)
    ATTACK_WINDUP, // dusman: vurustan onceki hazirlik, saniye (0: olagan 0.7)
    SURRENDER, SURRENDERED, // dusman: 1 ise cani bitince olmez, teslim olur; teslim oldu mu (salt okunur)
    STUNNED, // Stun ile sersem mi (salt okunur)
    FOOT_X, FOOT_Y, // ayagin yerdeki noktasi (salt okunur): mesafe, vurus ve isik bundan olculur; PLAYER ve nesne
    PALETTE, // cizimin paleti: 0 kendi renkleri, N palet resminin N. satiri (project.mag palette); yalniz gorsel
    REFLECTION, // aynada ve suda yansir mi: 1 evet, 0 hayir (oda kaydi mirror); PLAYER ve nesne
    PRESENT, // nesne: 0 odadan cekilir (cizilmez, carpismaz, dusunmez; tutamaci ve ayarlari durur), 1 geri gelir
    COMPANION, // yaratik: 1 yoldas (oyuncuyla kapidan gecer), 2 oldugu yerde bekler, 0 degil; oda dosyasinda adi olmali
    PROPERTY_COUNT
} MagProperty;

// On(nesne, OLAY, fonksiyon) olaylari. Fonksiyon EVENT(Ad) ile tanimlanir; Self() olayin sahibidir.
// ON_FOOTSTEP: animasyonun ayak olayi (kare olayi 0 sol / 1 sag); zemin sesi project.mag footstep tablosundan.
// ON_FAIL / ON_CANCEL: mini oyun kaybedildi / vazgecildi (21.6b; ON_DONE kazanildi).
// ON_HIT: karakterin kendi vurusu tuttu (oyuncuda dizi ve silah, dusmanda saldirisi); hedefler 'hits' koleksiyonunda.
// ON_SURRENDER: dusman teslim oldu (SURRENDER 1). ON_PHASE: boss sonraki evreye gecti (Get(boss, PHASE)).
typedef enum { ON_USE, ON_ENTER, ON_EXIT, ON_ARRIVE, ON_HURT, ON_DEATH, ON_DONE, ON_FOOTSTEP, ON_FAIL, ON_CANCEL,
               ON_HIT, ON_SURRENDER, ON_PHASE } MagEventKind;
// Gelistirme gorunumleri (mag_tools.h: DebugView).
typedef enum { VIEW_NONE = 0, VIEW_WORLD = 1, VIEW_COMBAT = 2, VIEW_BEHAVIOR = 4, VIEW_ACTION = 8 } MagDebugView;
// Hazir parcaciklar ve oda gecisleri (Particles, RoomTransition). Veri dosyalarinda adlari: dust, rain, snow, embers, smoke,
// sparks, debris, fog / fade, wipe, iris, pixel.
typedef enum { PARTICLES_DUST, PARTICLES_RAIN, PARTICLES_SNOW, PARTICLES_EMBERS, PARTICLES_SMOKE, PARTICLES_SPARKS, PARTICLES_DEBRIS,
               PARTICLES_FOG } MagParticles;
enum { REGION_HERE = -1 }; // bulunulan odanin bolgesi (RegionLevel, RegionRate)
// PlayCount: olum, kayit yukleme, kaydetme, yaziyi bitmeden gecme, oynanan dakika, oyunun bu bilgisayarda acilisi.
typedef enum { COUNT_DEATHS, COUNT_LOADS, COUNT_SAVES, COUNT_SKIPS, COUNT_MINUTES, COUNT_OPENS } MagPlayCounter;
typedef enum { TRANSITION_FADE, TRANSITION_WIPE, TRANSITION_IRIS, TRANSITION_PIXEL } MagTransition;
// Icerik kimlikleri project.mag'den uretilir (src/game/content.h): ROOM_* oda tutamacidir,
// ACTION_* eylemleri CLIP_* kliplerinden ayirmak icin MAG_ACTION_BASE'den baslar.
enum { MAG_ROOM_BASE = -1000, MAG_ACTION_BASE = 1000 };

// EVENT(Ad) { ... } bir olay fonksiyonu tanimlar ve program baslarken adiyla kaydeder.
// Kayit adi kalicidir: kayit dosyasi fonksiyonu adiyla geri bulur. ROOM(AD) odaya girince calisir.
void MagRegisterEvent(const char* name, void (*action)(void));
#if defined(_MSC_VER)
#pragma section(".CRT$XCU", read)
#if defined(_WIN64)
#define MAG_SYMBOL_PREFIX ""
#else
#define MAG_SYMBOL_PREFIX "_"
#endif
#define MAG_AT_STARTUP(f) static void f(void); \
    __declspec(allocate(".CRT$XCU")) void (*f##_startup)(void) = f; \
    __pragma(comment(linker, "/include:" MAG_SYMBOL_PREFIX #f "_startup")) \
    static void f(void)
#else
#define MAG_AT_STARTUP(f) __attribute__((constructor)) static void f(void)
#endif
#define MAG_EVENT_DEFINE(name, key) static void name(void); \
    MAG_AT_STARTUP(MagEventStartup_##name) { MagRegisterEvent(key, name); } \
    static void name(void)

#include "generated/api_core.h"
#endif
