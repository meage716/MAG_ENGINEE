// Dusmanin saldirilari ve evreleri (Eksikler 16): sablonun 'move', 'phases', 'phase' satirlari; oda kaydi 'arena'.
// Tanimlar veridir (sablondan okunur, onbellekte durur); calisan saldiri ve bekleme sureleri MagEnemy'de durumdur.
#ifndef MAG_BOSS_H
#define MAG_BOSS_H
enum { MAG_MOVE_LIMIT = 12, MAG_PHASE_LIMIT = 4 };
enum { MAG_MOVE_ARC, MAG_MOVE_CIRCLE, MAG_MOVE_LINE, MAG_MOVE_CHARGE, MAG_MOVE_NONE, MAG_MOVE_SHAPES };
static const char* const mag_move_shapes[MAG_MOVE_SHAPES] = {"arc", "circle", "line", "charge", "none"};
typedef struct {
    char name[32], clip[32], event[64], summon[72];
    int shape, from, to; // from..to: evreler (1..4)
    bool at_player, track; // at_player: merkez oyuncunun yeri; track: hazirlik bitene kadar oyuncuyu izler
    int damage, type, summon_count, hit; // damage 0: dusmanin gucu; hit: klibin vurus karesi (1'den; 0 verilmedi)
    u32 color; // yerdeki isaret
    f32 windup, active, recover, cooldown; // saniye
    f32 low, high; // oyuncu bu uzakliktayken secilir
    f32 reach, half_angle, radius, width, push, stun, crash; // crash: atilirken duvara carparsa sersemleme
} MagMove;
typedef struct {
    int speed, damage, rate; // yuzde
    f32 time; // evreye gecis: dokunulmaz ve durur
    char clip[32], event[64], music[72];
} MagPhaseDef;
typedef struct {
    int template_id; // sira + 1; 0 bos
    int count, cut_count, cut[MAG_PHASE_LIMIT - 1]; // cut: can yuzdesi esikleri (azalan)
    MagMove move[MAG_MOVE_LIMIT];
    MagPhaseDef phase[MAG_PHASE_LIMIT];
} MagMoveSet;
// --- Durum: kayda girer; yeni alan yalniz sona ---
typedef struct {
    bool engaged, over; // over: bu odadaki dovus bitti
} MagArenaState;
static MagArenaState mag_boss_arena;
static bool MagTemplateMoves(int template_id, MagMoveSet* out); // v2.c
static const MagMoveSet* MagMoveSetOf(int template_plus); // MagEnemy.template_id; saldirisi ve evresi yoksa NULL
static void MagMoveSetsReset(void);
static void MagMoveSetDefault(MagMoveSet* s);
static const char* MagMoveField(MagMoveSet* s, char** w, int n); // NULL: tamam, degilse beklenen yazim
static bool MagMovesTick(int i, f32 dt, f32 px, f32 py, bool idle); // true: dusman saldirilarini bununla yapar
static f32 MagPhaseFactor(int object, int property); // SPEED, DAMAGE, COMBO_SPEED
static bool MagPhaseGuard(int i); // evreye gecis suruyor: hasar almaz
static bool MagMoveHold(int i); // saldirir ya da evre degistirir: davranis yurutmez
static f32 MagMoveStand(int i); // yaklasacagi uzaklik; saldirisi yoksa 0
static bool MagMovePose(int i, int* state, int* direction); // calisan saldirinin/gecisin klibi
static void MagMovePoseFrame(int i);
static void MagDrawMoveMarks(void);
static void MagArenaTick(void);
static void MagFireAs(int object, const char* name); // olay; Self() = object
#endif
