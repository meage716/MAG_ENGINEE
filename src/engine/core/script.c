// Oyun dilinin motor baglari: .magc programini yukler (Script), motor fonksiyonlarini VM'e baglar (generated/script_bindings.inc),
// olay cagrilari (MagScriptCall), yeniden yukleme (MagScriptSwap/Remap), satir izi (MagScriptTrace*). Derleyici ve VM language/language.c'de.
/* Included after persistence: scripts share the real engine transaction/state. */
#define ML_BIND_SIGNATURES
static const MlSignature mag_script_signatures[] = {
#include "../generated/script_bindings.inc"
    {"After", ML_INT, 2, {ML_INT, ML_FUNCTION}},
    {"Every", ML_INT, 2, {ML_INT, ML_FUNCTION}},
    {"Cancel", ML_BOOL, 1, {ML_INT}},
    {"Scheduled", ML_BOOL, 1, {ML_INT}},
    {"On", ML_BOOL, 3, {ML_OBJECT, ML_INT, ML_FUNCTION}}};
enum { MAG_SCRIPT_SPECIALS = 5 };
#undef ML_BIND_SIGNATURES
#define ML_ENUM(n) {#n, n}
// mag.h enum sabitlerinin tamami (tools/catalog --check ayni listeyi dogrular).
static const MlConstant mag_script_constants[] = {ML_ENUM(KEY_W),
                                                  ML_ENUM(KEY_A),
                                                  ML_ENUM(KEY_S),
                                                  ML_ENUM(KEY_D),
                                                  ML_ENUM(KEY_R),
                                                  ML_ENUM(KEY_P),
                                                  ML_ENUM(KEY_SPACE),
                                                  ML_ENUM(KEY_UP),
                                                  ML_ENUM(KEY_DOWN),
                                                  ML_ENUM(KEY_LEFT),
                                                  ML_ENUM(KEY_RIGHT),
                                                  ML_ENUM(KEY_ESCAPE),
                                                  ML_ENUM(KEY_SHIFT),
                                                  ML_ENUM(KEY_E),
                                                  ML_ENUM(KEY_F),
                                                  ML_ENUM(KEY_1),
                                                  ML_ENUM(KEY_2),
                                                  ML_ENUM(KEY_3),
                                                  ML_ENUM(KEY_4),
                                                  ML_ENUM(KEY_MOUSE_LEFT),
                                                  ML_ENUM(KEY_TAB),
                                                  ML_ENUM(KEY_ENTER),
                                                  ML_ENUM(KEY_B),
                                                  ML_ENUM(KEY_C),
                                                  ML_ENUM(KEY_G),
                                                  ML_ENUM(KEY_H),
                                                  ML_ENUM(KEY_I),
                                                  ML_ENUM(KEY_J),
                                                  ML_ENUM(KEY_K),
                                                  ML_ENUM(KEY_L),
                                                  ML_ENUM(KEY_M),
                                                  ML_ENUM(KEY_N),
                                                  ML_ENUM(KEY_O),
                                                  ML_ENUM(KEY_Q),
                                                  ML_ENUM(KEY_T),
                                                  ML_ENUM(KEY_U),
                                                  ML_ENUM(KEY_V),
                                                  ML_ENUM(KEY_X),
                                                  ML_ENUM(KEY_Y),
                                                  ML_ENUM(KEY_Z),
                                                  ML_ENUM(KEY_0),
                                                  ML_ENUM(KEY_5),
                                                  ML_ENUM(KEY_6),
                                                  ML_ENUM(KEY_7),
                                                  ML_ENUM(KEY_8),
                                                  ML_ENUM(KEY_9),
                                                  ML_ENUM(KEY_F1),
                                                  ML_ENUM(KEY_F2),
                                                  ML_ENUM(KEY_F3),
                                                  ML_ENUM(KEY_F4),
                                                  ML_ENUM(KEY_F5),
                                                  ML_ENUM(KEY_F6),
                                                  ML_ENUM(KEY_F7),
                                                  ML_ENUM(KEY_F8),
                                                  ML_ENUM(KEY_F9),
                                                  ML_ENUM(KEY_F10),
                                                  ML_ENUM(KEY_F11),
                                                  ML_ENUM(KEY_F12),
                                                  ML_ENUM(KEY_CTRL),
                                                  ML_ENUM(KEY_ALT),
                                                  ML_ENUM(KEY_BACKSPACE),
                                                  ML_ENUM(KEY_MOUSE_RIGHT),
                                                  ML_ENUM(UI_TOP_LEFT),
                                                  ML_ENUM(UI_TOP_RIGHT),
                                                  ML_ENUM(UI_CENTER),
                                                  ML_ENUM(UI_BOTTOM_LEFT),
                                                  ML_ENUM(UI_BOTTOM_RIGHT),
                                                  ML_ENUM(INPUT_LEFT),
                                                  ML_ENUM(INPUT_RIGHT),
                                                  ML_ENUM(INPUT_UP),
                                                  ML_ENUM(INPUT_DOWN),
                                                  ML_ENUM(INPUT_RUN),
                                                  ML_ENUM(INPUT_USE),
                                                  ML_ENUM(INPUT_ATTACK),
                                                  ML_ENUM(INPUT_DODGE),
                                                  ML_ENUM(INPUT_MENU),
                                                  ML_ENUM(INPUT_CUSTOM),
                                                  ML_ENUM(AUDIO_EFFECTS),
                                                  ML_ENUM(AUDIO_MUSIC),
                                                  ML_ENUM(AUDIO_AMBIENCE),
                                                  ML_ENUM(AUDIO_UI),
                                                  ML_ENUM(PARTICLES_DUST),
                                                  ML_ENUM(PARTICLES_RAIN),
                                                  ML_ENUM(REGION_HERE),
                                                  ML_ENUM(PARTICLES_SNOW),
                                                  ML_ENUM(PARTICLES_EMBERS),
                                                  ML_ENUM(PARTICLES_SMOKE),
                                                  ML_ENUM(PARTICLES_SPARKS),
                                                  ML_ENUM(PARTICLES_DEBRIS),
                                                  ML_ENUM(PARTICLES_FOG),
                                                  ML_ENUM(TRANSITION_FADE),
                                                  ML_ENUM(TRANSITION_WIPE),
                                                  ML_ENUM(TRANSITION_IRIS),
                                                  ML_ENUM(TRANSITION_PIXEL),
                                                  ML_ENUM(CLIP_IDLE),
                                                  ML_ENUM(CLIP_WALK),
                                                  ML_ENUM(CLIP_RUN),
                                                  ML_ENUM(CLIP_ATTACK),
                                                  ML_ENUM(CLIP_HURT),
                                                  ML_ENUM(CLIP_DEATH),
                                                  ML_ENUM(CLIP_DODGE),
                                                  ML_ENUM(CLIP_PICKUP),
                                                  ML_ENUM(CLIP_OPEN),
                                                  ML_ENUM(CLIP_TALK),
                                                  ML_ENUM(CLIP_FALL),
                                                  ML_ENUM(CLIP_CLIMB),
                                                  ML_ENUM(BEHAVIOR_NONE),
                                                  ML_ENUM(BEHAVIOR_IDLE),
                                                  ML_ENUM(BEHAVIOR_PATROL),
                                                  ML_ENUM(BEHAVIOR_CHASE),
                                                  ML_ENUM(BEHAVIOR_RETURN),
                                                  ML_ENUM(BEHAVIOR_FOLLOW),
                                                  ML_ENUM(BEHAVIOR_MOVE),
                                                  ML_ENUM(BEHAVIOR_BLOCKED),
                                                  ML_ENUM(BEHAVIOR_FLEE),
                                                  ML_ENUM(BOSS_BRUTE),
                                                  ML_ENUM(BOSS_DUELIST),
                                                  ML_ENUM(BOSS_HUNTER),
                                                  ML_ENUM(MINI_NONE),
                                                  ML_ENUM(MINI_RUNNING),
                                                  ML_ENUM(MINI_WON),
                                                  ML_ENUM(MINI_FAILED),
                                                  ML_ENUM(MINI_CANCELLED),
                                                  ML_ENUM(HIT_NONE),
                                                  ML_ENUM(HIT_SOFT),
                                                  ML_ENUM(HIT_BALANCED),
                                                  ML_ENUM(HIT_HEAVY),
                                                  ML_ENUM(SIDE_LEFT),
                                                  ML_ENUM(SIDE_RIGHT),
                                                  ML_ENUM(SIDE_TOP),
                                                  ML_ENUM(SIDE_BOTTOM),
                                                  ML_ENUM(GROUP_WORLD),
                                                  ML_ENUM(GROUP_ACTOR),
                                                  ML_ENUM(GROUP_DECOR),
                                                  ML_ENUM(GROUP_TRIGGER),
                                                  ML_ENUM(GROUP_1),
                                                  ML_ENUM(GROUP_2),
                                                  ML_ENUM(GROUP_3),
                                                  ML_ENUM(GROUP_4),
                                                  ML_ENUM(FACE_DOWN),
                                                  ML_ENUM(FACE_LEFT),
                                                  ML_ENUM(FACE_RIGHT),
                                                  ML_ENUM(FACE_UP),
                                                  ML_ENUM(ITEM_GENERAL),
                                                  ML_ENUM(ITEM_KEY),
                                                  ML_ENUM(ITEM_CONSUMABLE),
                                                  ML_ENUM(ITEM_QUEST),
                                                  ML_ENUM(MINI_LOCK),
                                                  ML_ENUM(MINI_DOCUMENTS),
                                                  ML_ENUM(MINI_ALIGN),
                                                  ML_ENUM(MINI_CUSTOM),
                                                  ML_ENUM(WEAPON_UNARMED),
                                                  ML_ENUM(WEAPON_KNIFE),
                                                  ML_ENUM(WEAPON_SWORD),
                                                  ML_ENUM(WEAPON_LONGSWORD),
                                                  ML_ENUM(WEAPON_SPEAR),
                                                  ML_ENUM(X),
                                                  ML_ENUM(Y),
                                                  ML_ENUM(WIDTH),
                                                  ML_ENUM(HEIGHT),
                                                  ML_ENUM(SCALE),
                                                  ML_ENUM(COLOR),
                                                  ML_ENUM(VISIBLE),
                                                  ML_ENUM(FACING),
                                                  ML_ENUM(SPEED),
                                                  ML_ENUM(WALK_SPEED),
                                                  ML_ENUM(RUN_SPEED),
                                                  ML_ENUM(USE_RANGE),
                                                  ML_ENUM(HEALTH),
                                                  ML_ENUM(MAX_HEALTH),
                                                  ML_ENUM(STAMINA),
                                                  ML_ENUM(MAX_STAMINA),
                                                  ML_ENUM(DAMAGE),
                                                  ML_ENUM(ATTACK_DELAY),
                                                  ML_ENUM(WEAPON),
                                                  ML_ENUM(LIFETIME),
                                                  ML_ENUM(GROUP),
                                                  ML_ENUM(MOVING),
                                                  ML_ENUM(BEHAVIOR),
                                                  ML_ENUM(BOSS),
                                                  ML_ENUM(BOSS_STYLE),
                                                  ML_ENUM(PHASE),
                                                  ML_ENUM(PHASE_AT),
                                                  ML_ENUM(ZOOM),
                                                  ML_ENUM(BACKGROUND),
                                                  ML_ENUM(ANIMATION),
                                                  ML_ENUM(SPRITE),
                                                  ML_ENUM(DEPTH),
                                                  ML_ENUM(LAYER),
                                                  ML_ENUM(ROTATION),
                                                  ML_ENUM(FLIP),
                                                  ML_ENUM(PALETTE),
                                                  ML_ENUM(COMBO_REACH),
                                                  ML_ENUM(COMBO_SPEED),
                                                  ML_ENUM(COMBO_ANGLE),
                                                  ML_ENUM(DASH_READY),
                                                  ML_ENUM(DASHING),
                                                  ML_ENUM(DRAW_SCALE),
                                                  ML_ENUM(LOW),
                                                  ML_ENUM(REFLECTION),
                                                  ML_ENUM(PRESENT),
                                                  ML_ENUM(COMPANION),
                                                  ML_ENUM(JUMP),
                                                  ML_ENUM(DAMAGE_TYPE),
                                                  ML_ENUM(DAMAGE_TAKEN),
                                                  ML_ENUM(COMBO_STEP),
                                                  ML_ENUM(ATTACK_RANGE),
                                                  ML_ENUM(ATTACK_WINDUP),
                                                  ML_ENUM(SURRENDER),
                                                  ML_ENUM(SURRENDERED),
                                                  ML_ENUM(STUNNED),
                                                  ML_ENUM(FOOT_X),
                                                  ML_ENUM(FOOT_Y),
                                                  ML_ENUM(ON_USE),
                                                  ML_ENUM(ON_ENTER),
                                                  ML_ENUM(ON_EXIT),
                                                  ML_ENUM(ON_ARRIVE),
                                                  ML_ENUM(ON_HURT),
                                                  ML_ENUM(ON_DEATH),
                                                  ML_ENUM(ON_DONE),
                                                  ML_ENUM(ON_FOOTSTEP),
                                                  ML_ENUM(ON_FAIL),
                                                  ML_ENUM(ON_CANCEL),
                                                  ML_ENUM(ON_HIT),
                                                  ML_ENUM(ON_SURRENDER),
                                                  ML_ENUM(ON_PHASE),
                                                  ML_ENUM(COLLECTION_OBJECTS),
                                                  ML_ENUM(COLLECTION_ENEMIES),
                                                  ML_ENUM(COLLECTION_DOORS),
                                                  ML_ENUM(COLLECTION_AREAS),
                                                  ML_ENUM(COLLECTION_INVENTORY),
                                                  ML_ENUM(COLLECTION_HITS),
                                                  ML_ENUM(COUNT_DEATHS),
                                                  ML_ENUM(COUNT_LOADS),
                                                  ML_ENUM(COUNT_SAVES),
                                                  ML_ENUM(COUNT_SKIPS),
                                                  ML_ENUM(COUNT_MINUTES),
                                                  ML_ENUM(COUNT_OPENS),
                                                  ML_ENUM(VIEW_NONE),
                                                  ML_ENUM(VIEW_WORLD),
                                                  ML_ENUM(VIEW_COMBAT),
                                                  ML_ENUM(VIEW_BEHAVIOR),
                                                  ML_ENUM(VIEW_ACTION),
                                                  {"PLAYER", PLAYER, ML_OBJECT},
                                                  {"CAMERA", CAMERA, ML_OBJECT},
                                                  {"GAME", GAME, ML_OBJECT}};
#undef ML_ENUM
// Motorun dondurdugu metin (Error, TalkNode, Tr ...) betigin metin tablosuna eklenir; deger o tablodaki siradir (21.2).
// Ayni metin yeniden eklenmez; tablo doluysa -1. ScriptReload metin degerlerini metinleriyle esler.
static int64_t MagScriptIntern(const char* text) {
    if (!text) text = "";
    if (strlen(text) >= 257) return -1;
    for (int i = 0; i < mag_script_program.strings_count; ++i)
        if (!strcmp(mag_script_program.strings[i], text)) return i;
    if (mag_script_program.strings_count >= ML_STRINGS) return -1;
    int i = mag_script_program.strings_count++;
    strcpy_s(mag_script_program.strings[i], 257, text);
    return i;
}
// Betige acilmayan bir motor fonksiyonu cagrildiysa gerekcesini hataya ekler (27.2; liste api/script_unbound.inc).
#define MAG_UNBOUND(n, why) {#n, why},
static const struct {
    const char* name;
    const char* why;
} mag_script_unbound[] = {
#include "../../../api/script_unbound.inc"
};
#undef MAG_UNBOUND
static void MagScriptExplain(MlError* error) {
    const char* key = "unsupported engine binding '";
    const char* at = strstr(error->text, key);
    if (!at) return;
    at += strlen(key);
    for (size_t i = 0; i < sizeof(mag_script_unbound) / sizeof(mag_script_unbound[0]); ++i) {
        size_t n = strlen(mag_script_unbound[i].name);
        if (!strncmp(at, mag_script_unbound[i].name, n) && at[n] == '\'') {
            size_t used = strlen(error->text);
            snprintf(error->text + used, sizeof(error->text) - used, " - betikte kullanilmaz: %s", mag_script_unbound[i].why);
            return;
        }
    }
}
static bool MagScriptHost(void* context, int binding, const MlValue* args, MlValue* result, MlError* error) {
    (void)context;
    switch (binding) {
#define ML_BIND_CASES
#include "../generated/script_bindings.inc"
#undef ML_BIND_CASES
    default: break;
    }
    int special = binding - ((int)(sizeof(mag_script_signatures) / sizeof(mag_script_signatures[0])) - MAG_SCRIPT_SPECIALS);
    if (special == 0 || special == 1) {
        if (args[0].n < 1 || args[0].n > 86400000 || mag_script_state.order >= INT_MAX / ML_JOBS)
            return MlFail(error, 0, 0, "After/Every delay or ID limit");
        int slot = 0;
        while (slot < ML_JOBS && mag_script_state.jobs[slot].function >= 0) ++slot;
        if (slot == ML_JOBS) return MlFail(error, 0, 0, "Script timer capacity 64");
        int64_t period = (args[0].n * 60 + 999) / 1000, order = ++mag_script_state.order;
        if (mag_game_ticks > (uint64_t)(INT64_MAX - period)) return MlFail(error, 0, 0, "Script clock range");
        int handle = (int)(order * ML_JOBS + slot);
        mag_script_state.jobs[slot] =
            (MlJob){(int)args[1].n, handle, (int64_t)mag_game_ticks + period, special ? period : 0, order};
        *result = (MlValue){handle, ML_INT};
        return true;
    }
    if (special == 2 || special == 3) {
        int i = args[0].n >= 0 ? (int)(args[0].n % ML_JOBS) : -1;
        bool found = i >= 0 && mag_script_state.jobs[i].function >= 0 && mag_script_state.jobs[i].handle == args[0].n;
        if (found && special == 2) mag_script_state.jobs[i].function = -1;
        *result = (MlValue){found, ML_BOOL};
        return true;
    }
    if (special == 4) {
        // On(nesne, OLAY, Fonksiyon): betik fonksiyonu parametresiz void olmalidir.
        const MlSignature* sig = args[2].n >= 0 && args[2].n < mag_script_program.functions_count
                                     ? &mag_script_program.functions[args[2].n].sig
                                     : NULL;
        if (!sig || sig->argc || sig->type != ML_VOID)
            return MlFail(error, 0, 0, "On: event function must be void and take no arguments");
        if (args[0].n < INT_MIN || args[0].n > INT_MAX || args[1].n < 0 || args[1].n > ON_PHASE)
            return MlFail(error, 0, 0, "On: object or event range");
        *result = (MlValue){MagBindingAdd((int)args[0].n, (int)args[1].n, 0, 0, (int)args[2].n, NULL), ML_BOOL};
        return true;
    }
    return MlFail(error, 0, 0, "Unknown host binding");
}
static void MagScriptTrace(const char* function, int line) {
    sprintf_s(mag_narrative_context, sizeof(mag_narrative_context), "script/%.63s", function);
    mag_narrative_source_line = line;
}
// Durma noktalari: satira gelindiginde yerel degerler yazilir, adim bitince oyun duraklar (Debug zaman araclari).
static int mag_script_breaks[16], mag_script_break_count;
static char mag_script_break_text[512];
static int MagScriptValueText(char* out, size_t size, const char* name, MlValue v) {
    if (v.type == ML_NUMBER) {
        unsigned long long a = v.n < 0 ? 0ULL - (unsigned long long)v.n : (unsigned long long)v.n;
        return snprintf(out, size, " %s=%s%llu.%03llu", name, v.n < 0 ? "-" : "", a / ML_SCALE, a % ML_SCALE);
    }
    if (v.type == ML_BOOL) return snprintf(out, size, " %s=%s", name, v.n ? "true" : "false");
    if (v.type == ML_STRING && v.n >= 0 && v.n < mag_script_program.strings_count)
        return snprintf(out, size, " %s=\"%.40s\"", name, mag_script_program.strings[v.n]);
    if (v.type == ML_OBJECT) return snprintf(out, size, " %s=#%lld", name, (long long)v.n);
    return snprintf(out, size, " %s=%lld", name, (long long)v.n);
}
// Satir satir (Asama 18.4): durma noktasindan sonra ayni karede calisan her satir yerel degerleriyle kaydedilir; zaman
// araclari durunca YUKARI/ASAGI ile gezilir. VM durdurulmaz: satirlar karenin sonunda geriye donuk incelenir.
typedef struct {
    char text[230];
} MagScriptTraceRow;
static MagScriptTraceRow mag_script_trace[128];
static int mag_script_trace_count, mag_script_trace_cursor;
static bool mag_script_tracing;
static uint64_t mag_script_trace_tick;
// Satirin dosyasi: include edilen dosyanin adi, ana dosyada Script() ile verilen ad (27.3b).
static const char* MagScriptLineFile(int line) {
    int file = line / ML_LINE_FILE;
    return file > 0 && file < mag_script_program.files_count ? mag_script_program.files[file] : mag_script_file;
}
static void MagScriptTraceRecord(int function, int line, const MlValue* locals) {
    if (mag_script_trace_count == 128) return;
    const MlFunction* fn = &mag_script_program.functions[function];
    char* out = mag_script_trace[mag_script_trace_count++].text;
    int used = snprintf(out, 230, "%s:%d %s", MagScriptLineFile(line), line % ML_LINE_FILE, fn->sig.name);
    for (int j = 0; j < fn->locals && used > 0 && used < 229; ++j)
        if (locals[j].type != ML_VOID) {
            int n = MagScriptValueText(out + used, 230 - (size_t)used, fn->names[j], locals[j]);
            if (n < 0) break;
            used += n;
        }
}
static int MagScriptTraceCount(void) {
    return mag_script_trace_count;
}
static int MagScriptTraceMove(int delta) {
    int c = mag_script_trace_cursor + delta;
    if (c < 0) c = 0;
    if (c >= mag_script_trace_count) c = mag_script_trace_count - 1;
    mag_script_trace_cursor = c < 0 ? 0 : c;
    return mag_script_trace_cursor;
}
// index<0: imlecteki satir, "i/n dosya:satir fonksiyon yereller".
static const char* MagScriptTraceText(int index) {
    static char text[260];
    if (index < 0) index = mag_script_trace_cursor;
    if (index < 0 || index >= mag_script_trace_count) return "";
    sprintf_s(text, sizeof(text), "%d/%d %s", index + 1, mag_script_trace_count, mag_script_trace[index].text);
    return text;
}
static void MagScriptTraceStop(void) {
    mag_script_tracing = false;
}
static void MagScriptTraceClear(void) {
    mag_script_trace_count = mag_script_trace_cursor = 0;
    mag_script_tracing = false;
}
static void MagScriptLineHook(int function, int line, const MlValue* locals) {
    if (function < 0 || function >= mag_script_program.functions_count) return;
    if (mag_script_tracing && mag_sim_tick != mag_script_trace_tick)
        mag_script_tracing = false; // iz yalniz durma noktasinin karesi
    if (mag_script_tracing) {
        MagScriptTraceRecord(function, line, locals);
        return;
    }
    if (mag_script_break_hit) return;
    for (int i = 0; i < mag_script_break_count; ++i)
        if (mag_script_breaks[i] == line) {
            const MlFunction* fn = &mag_script_program.functions[function];
            int used = snprintf(mag_script_break_text, sizeof(mag_script_break_text), "DUR %s:%d %s", MagScriptLineFile(line),
                                line % ML_LINE_FILE, fn->sig.name);
            for (int j = 0; j < fn->locals && used > 0 && (size_t)used < sizeof(mag_script_break_text) - 1; ++j)
                if (locals[j].type != ML_VOID) {
                    int n = MagScriptValueText(mag_script_break_text + used, sizeof(mag_script_break_text) - (size_t)used,
                                               fn->names[j], locals[j]);
                    if (n < 0) break;
                    used += n;
                }
            mag_script_break_hit = true;
            mag_script_trace_count = mag_script_trace_cursor = 0;
            mag_script_tracing = true;
            mag_script_trace_tick = mag_sim_tick;
            MagScriptTraceRecord(function, line, locals);
            return;
        }
}
bool ScriptBreak(int line) {
    if (line < 1) return false;
    for (int i = 0; i < mag_script_break_count; ++i)
        if (mag_script_breaks[i] == line) {
            mag_script_breaks[i] = mag_script_breaks[--mag_script_break_count];
            if (!mag_script_break_count) mag_script_break_text[0] = 0;
            return false;
        }
    if (mag_script_break_count == 16) return false;
    mag_script_breaks[mag_script_break_count++] = line;
    return true;
}
// Diyalog ve gorevin dosyasindaki numara (id|N): Talk(DIALOGUE_X), StartQuest(QUEST_X). Dosya okunamazsa -1.
static int MagStoryNumber(const char* file) {
    static char text[MAG_ROOM_TEXT_BYTES];
    if (!MagReadDataText(file, text, sizeof(text))) return -1;
    const char* row = strstr(text, "\nid|");
    return row ? atoi(row + 4) : -1;
}
// Motor sabitleri + project.mag'den gelen adlar (ROOM_OFFICE, ITEM_BATTERY, TRUST ...).
static MlConstant mag_script_all[ML_CONSTANTS];
static char mag_script_names[MAG_CONTENT_LIMIT + 2 * MAG_GAME_VALUE_LIMIT + MAG_STAT_LIMIT + MAG_DAMAGE_LIMIT +
                             MAG_ABILITY_LIMIT + MAG_REGION_LIMIT][64];
static int MagScriptConstants(void) {
    int n = 0, named = 0;
    for (size_t i = 0; i < sizeof(mag_script_constants) / sizeof(mag_script_constants[0]); ++i)
        mag_script_all[n++] = mag_script_constants[i];
    int ordinal[MAG_CONTENT_TYPES] = {0};
    for (int i = 0; i < mag_project.count && n < ML_CONSTANTS; ++i) {
        MagContent* e = &mag_project.entries[i];
        int k = ordinal[e->type]++;
        if (e->type == MAG_CONTENT_DIALOGUE || e->type == MAG_CONTENT_QUEST) { // DIALOGUE_X, QUEST_X (Eksikler 7)
            int number = MagStoryNumber(e->file);
            if (number < 0) continue;
            MagConstantName(e->id, mag_script_names[named], 64);
            mag_script_all[n++] = (MlConstant){mag_script_names[named++], number, 0};
            continue;
        }
        if (e->type == MAG_CONTENT_SETTINGS || (e->type >= MAG_CONTENT_SCRIPT && e->type <= MAG_CONTENT_SCENARIO) ||
            e->type >= MAG_CONTENT_RIG)
            continue; // eski rig/motion (27.5e kaldirildi) ve sonraki turler @ad ile
        MagConstantName(e->id, mag_script_names[named], 64);
        int64_t value = e->type == MAG_CONTENT_ROOM ? MAG_ROOM_BASE - k : e->type == MAG_CONTENT_ACTION ? MAG_ACTION_BASE + k : k;
        mag_script_all[n++] = (MlConstant){mag_script_names[named++], value, e->type == MAG_CONTENT_ROOM ? ML_OBJECT : 0};
    }
    for (int i = 0; i < mag_project.flag_count && n < ML_CONSTANTS; ++i) {
        MagConstantName(mag_project.flags[i], mag_script_names[named], 64);
        mag_script_all[n++] = (MlConstant){mag_script_names[named++], i, 0};
    }
    for (int i = 0; i < mag_project.value_count && n < ML_CONSTANTS; ++i) {
        MagConstantName(mag_project.values[i], mag_script_names[named], 64);
        mag_script_all[n++] = (MlConstant){mag_script_names[named++], MAG_STATE_LIMIT + i, 0};
    }
    // STAT_ZIRH, DAMAGE_ATES, ABILITY_PERDE (Eksikler 6)
    int extra = mag_project.stat_count + mag_project.damage_count + mag_project.ability_count;
    for (int i = 0; i < extra && n < ML_CONSTANTS; ++i) {
        int d = i - mag_project.stat_count, a = d - mag_project.damage_count;
        char id[64];
        sprintf_s(id, sizeof(id), "%s_%s",
                  d < 0   ? "stat"
                  : a < 0 ? "damage"
                          : "ability",
                  d < 0   ? mag_project.stats[i].name
                  : a < 0 ? mag_project.damages[d].name
                          : mag_project.abilities[a].name);
        MagConstantName(id, mag_script_names[named], 64);
        mag_script_all[n++] = (MlConstant){mag_script_names[named++], d < 0 ? MAG_STAT_BASE + i : a < 0 ? d + 1 : a, 0};
    }
    for (int i = 0; i < mag_project.region_count && n < ML_CONSTANTS; ++i) { // REGION_LIMAN (Eksikler 16)
        char id[64];
        sprintf_s(id, sizeof(id), "region_%s", mag_project.regions[i].name);
        MagConstantName(id, mag_script_names[named], 64);
        mag_script_all[n++] = (MlConstant){mag_script_names[named++], i, 0};
    }
    return n;
}
// include "dosya" (27.3b): yol data/ altina goredir ya da @script.kimlik. Yeniden yuklemede kaynak klasorunden okunur.
static bool mag_script_from_source;
static bool MagScriptReadInclude(void* context, const char* name, char* buffer, size_t capacity) {
    (void)context;
    const char* file = MagContentPath(name, MAG_CONTENT_SCRIPT);
    if (!file) return false;
    return mag_script_from_source ? MagReadSourceText(file, buffer, capacity) : MagReadDataText(file, buffer, capacity);
}
static MlHost MagScriptHostInfo(void) {
    MlHost host = {mag_script_signatures, (int)(sizeof(mag_script_signatures) / sizeof(mag_script_signatures[0])),
                   MagScriptHost,         NULL,
                   mag_script_all,        MagScriptConstants(),
                   MagScriptTrace,        (int64_t)mag_game_ticks,
                   mag_event_self,        mag_script_break_count ? MagScriptLineHook : NULL,
                   MagScriptReadInclude};
    return host;
}
static bool mag_script_running;
static u8* mag_script_rollback;
static size_t mag_script_rollback_capacity;
static int mag_script_image_base, mag_script_anim_base;
static char mag_script_source[ML_SOURCE_BYTES];
static void MagScriptCopy(u8* buffer, bool restore) {
    size_t at = 0;
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        const MagDiskRegion* r = &mag_disk_regions[i];
        if (restore)
            memcpy(r->address, buffer + at, r->size);
        else
            memcpy(buffer + at, r->address, r->size);
        at += r->size;
    }
    if (restore)
        memcpy(&mag_click_used, buffer + at, sizeof(mag_click_used));
    else
        memcpy(buffer + at, &mag_click_used, sizeof(mag_click_used));
    at += sizeof(mag_click_used);
    if (restore)
        memcpy(&mag_object_serial, buffer + at, sizeof(mag_object_serial));
    else
        memcpy(buffer + at, &mag_object_serial, sizeof(mag_object_serial));
}
static bool MagScriptBegin(void) {
    if (mag_script_running) return false;
    size_t size = sizeof(mag_click_used) + sizeof(mag_object_serial);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) size += mag_disk_regions[i].size;
    if (size > mag_script_rollback_capacity) {
        void* memory = realloc(mag_script_rollback, size);
        if (!memory) return MlFail(&mag_script_error, 0, 0, "Transaction allocation failed");
        mag_script_rollback = memory;
        mag_script_rollback_capacity = size;
    }
    MagScriptCopy(mag_script_rollback, false);
    mag_script_image_base = mag_image_count;
    mag_script_anim_base = mag_anim_set_count;
    mag_script_running = true;
    return true;
}
static bool MagScriptEnd(bool success) {
    if (!success) {
        MlError error = mag_script_error;
        MagDiscardNewImages(mag_script_image_base);
        mag_anim_set_count = mag_script_anim_base;
        MagScriptCopy(mag_script_rollback, true);
        mag_script_error = error;
        mag_script_state.active = -1;
    }
    mag_narrative_context[0] = 0;
    mag_narrative_source_line = 0;
    mag_script_running = false;
    return success;
}
static bool MagScriptInvokeRaw(int function, int* budget);
static bool MagScriptInvoke(int function, int* budget) {
    int before = *budget;
    bool ok = MagScriptInvokeRaw(function, budget);
    mag_metrics.vm_step += before - *budget;
    return ok;
} // VM olcumu (22.2a)
static bool MagScriptInvokeRaw(int function, int* budget) {
    MlHost host = MagScriptHostInfo();
    MlValue result = {0};
    return MlRun(&mag_script_program, &mag_script_state, function, &host, budget, &result, &mag_script_error);
}
static bool MagScriptEntry(const char* name, bool required, int* budget) {
    int fn = MlFind(&mag_script_program, name);
    if (fn < 0) return !required || MlFail(&mag_script_error, 0, 0, "Unknown script event: %s", name);
    if (mag_script_program.functions[fn].sig.type != ML_VOID)
        return MlFail(&mag_script_error, 0, 0, "Entry must return void: %s", name);
    return MagScriptInvoke(fn, budget);
}
static void MagResetScript(void) {
    memset(&mag_script_state, 0, sizeof(mag_script_state));
    memset(&mag_script_error, 0, sizeof(mag_script_error));
}
bool Script(const char* file) {
    if (mag_script_running) return false;
    mag_script_state.active = 0;
    char* source = malloc(ML_SOURCE_BYTES);
    if (!source) return false;
    memset(&mag_script_error, 0, sizeof(mag_script_error));
    if (!MagReadDataText(MagContentPath(file, MAG_CONTENT_SCRIPT), source, ML_SOURCE_BYTES)) {
        free(source);
        return MlFail(&mag_script_error, 0, 0, "Cannot read script (max 1 MiB): %s", file ? file : "NULL");
    }
    if (!mag_script_program.fingerprint || strcmp(source, mag_script_source)) {
        MlProgram* next = malloc(sizeof(*next));
        MlHost host = MagScriptHostInfo();
        if (!next) {
            free(source);
            return MlFail(&mag_script_error, 0, 0, "Program allocation failed");
        }
        if (!MlCompile(next, source, &host, &mag_script_error)) {
            MagScriptExplain(&mag_script_error);
            free(next);
            free(source);
            return false;
        }
        for (int i = 0; i < next->functions_count; ++i)
            if ((!strcmp(next->functions[i].sig.name, "Start") || !strcmp(next->functions[i].sig.name, "Game")) &&
                (next->functions[i].sig.type != ML_VOID || next->functions[i].sig.argc)) {
                free(next);
                free(source);
                return MlFail(&mag_script_error, 0, 0, "Start/Game must be void and take no arguments");
            }
        mag_script_program = *next;
        free(next);
        strcpy_s(mag_script_source, sizeof(mag_script_source), source);
    }
    free(source);
    strcpy_s(mag_script_file, sizeof(mag_script_file), file);
    MlReset(&mag_script_program, &mag_script_state);
    // Yeniden yuklenen betigin eski On baglantilari gecersiz: Start yeniden baglar.
    for (int i = 0; i < mag_binding_count; ++i)
        if (mag_bindings[i].active && mag_bindings[i].script >= 0) mag_bindings[i].active = false;
    if (!MagScriptBegin()) return false;
    int budget = ML_BUDGET;
    return MagScriptEnd(MagScriptEntry("Start", false, &budget));
}
bool ScriptEvent(const char* name) {
    if (!name || mag_script_state.active != 1 || !MagScriptBegin()) return false;
    int budget = ML_BUDGET;
    return MagScriptEnd(MagScriptEntry(name, true, &budget));
}
bool ScriptStep(void) {
    mag_script_stepped = true;
    if (mag_script_state.active != 1 || !MagScriptBegin()) return false;
    int budget = ML_BUDGET;
    bool ok = true;
    int64_t order = mag_script_state.order;
    // Bekleyen olaylar (wait): diyalog surerken de ilerler ki "wait until !Talking()" calissin.
    if (mag_delta_time > 0 && !MagTransitioning() && !MiniActive()) {
        for (int resumed = 0; ok && resumed < ML_FIBERS; ++resumed) {
            int chosen = -1;
            for (int i = 0; i < ML_FIBERS; ++i) {
                MlFiber* w = &mag_script_state.fibers[i];
                if (w->function < 0 || w->order > order || (uint64_t)w->due > mag_game_ticks) continue;
                if (chosen < 0 || w->due < mag_script_state.fibers[chosen].due ||
                    (w->due == mag_script_state.fibers[chosen].due && w->order < mag_script_state.fibers[chosen].order))
                    chosen = i;
            }
            if (chosen < 0) break;
            MlHost host = MagScriptHostInfo();
            int previous = mag_event_self;
            mag_event_self = mag_script_state.fibers[chosen].tag;
            {
                int before = budget;
                ok = MlResume(&mag_script_program, &mag_script_state, chosen, &host, &budget, &mag_script_error);
                mag_metrics.vm_step += before - budget;
            }
            mag_event_self = previous;
        }
    }
    if (ok && mag_delta_time > 0 && !Talking() && !MagTransitioning() && !MiniActive()) {
        for (int dispatched = 0; dispatched < ML_JOBS; ++dispatched) {
            int chosen = -1;
            for (int i = 0; i < ML_JOBS; ++i) {
                MlJob* j = &mag_script_state.jobs[i];
                if (j->function < 0 || j->order > order || (uint64_t)j->due > mag_game_ticks) continue;
                if (chosen < 0 || j->due < mag_script_state.jobs[chosen].due ||
                    (j->due == mag_script_state.jobs[chosen].due && j->order < mag_script_state.jobs[chosen].order))
                    chosen = i;
            }
            if (chosen < 0) break;
            MlJob* j = &mag_script_state.jobs[chosen];
            int fn = j->function;
            if (j->period) {
                if (j->due > INT64_MAX - j->period) {
                    ok = MlFail(&mag_script_error, 0, 0, "Timer overflow");
                    break;
                }
                j->due += j->period;
            } else
                j->function = -1;
            if (!MagScriptInvoke(fn, &budget)) {
                ok = false;
                break;
            }
            if (Talking() || MiniActive()) break;
        }
    }
    if (ok) ok = MagScriptEntry("Game", false, &budget);
    return MagScriptEnd(ok);
}
// On ile baglanan betik fonksiyonunu motorun olay aninda calistirir.
static bool MagScriptCall(int function) {
    if (mag_script_state.active != 1 || function < 0 || function >= mag_script_program.functions_count || !MagScriptBegin())
        return false;
    int budget = ML_BUDGET;
    return MagScriptEnd(MagScriptInvoke(function, &budget));
}
const char* MagScriptError(void) {
    return mag_script_error.text;
}
int MagScriptLine(void) {
    return mag_script_error.line;
}
static bool MagScriptValidate(const MlState* state, const MlError* error) {
    if (!memchr(error->text, 0, sizeof(error->text)) || state->active < -1 || state->active > 1) return false;
    if (!state->active) return true;
    if (state->fingerprint != mag_script_program.fingerprint || state->order < 0 || state->order > INT_MAX / ML_JOBS)
        return false;
    for (int i = 0; i < mag_script_program.global_count; ++i) {
        MlValue v = state->globals[i];
        if (v.type != mag_script_program.global_types[i]) return false;
        if (v.type == ML_BOOL && v.n != 0 && v.n != 1) return false;
        if (v.type == ML_STRING && (v.n < 0 || v.n >= mag_script_program.strings_count)) return false;
        if (v.type == ML_OBJECT && (v.n < MAG_ROOM_BASE - MAG_CONTENT_LIMIT || v.n > INT_MAX)) return false;
    }
    for (int i = 0; i < ML_JOBS; ++i) {
        const MlJob* j = &state->jobs[i];
        if (j->function == -1) continue;
        if (j->function < 0 || j->function >= mag_script_program.functions_count || j->handle < 0 || j->handle % ML_JOBS != i ||
            j->handle / ML_JOBS != j->order || j->due < 0 || j->period < 0 || j->period > 5184000 || j->order < 1 ||
            j->order > state->order)
            return false;
        const MlSignature* sig = &mag_script_program.functions[j->function].sig;
        if (sig->argc || sig->type != ML_VOID) return false;
    }
    for (int i = 0; i < ML_FIBERS; ++i) {
        const MlFiber* w = &state->fibers[i];
        if (w->function == -1) continue;
        if (w->function < 0 || w->function >= mag_script_program.functions_count ||
            !mag_script_program.functions[w->function].event)
            return false;
        const MlFunction* f = &mag_script_program.functions[w->function];
        int end = w->function + 1 < mag_script_program.functions_count ? mag_script_program.functions[w->function + 1].entry
                                                                       : mag_script_program.count;
        if (w->pc <= f->entry || w->pc >= end || w->due < 0 || w->order < 1 || w->order > state->order || w->pad) return false;
        for (int k = 0; k < ML_LOCALS; ++k) {
            MlValue v = w->locals[k];
            if (k >= f->locals ? (v.n || v.type) : (v.type != f->types[k] && v.type != ML_VOID)) return false;
        }
    }
    return true;
}
static void MagScriptRemapValue(MlValue* v, const int* old, const int* next) {
    if (v->type != ML_OBJECT) return;
    int64_t handle = v->n;
    if (handle < 0) return;
    v->n = -1;
    for (int k = 0; k < MAG_PROP_LIMIT; ++k)
        if (handle == old[k]) {
            v->n = next[k];
            break;
        }
}
static void MagScriptRemap(MlState* state, const int* old, const int* next) {
    for (int i = 0; i < mag_script_program.global_count; ++i) MagScriptRemapValue(&state->globals[i], old, next);
    for (int i = 0; i < ML_FIBERS; ++i)
        if (state->fibers[i].function >= 0) {
            for (int k = 0; k < ML_LOCALS; ++k) MagScriptRemapValue(&state->fibers[i].locals[k], old, next);
            MlValue tag = {state->fibers[i].tag, ML_OBJECT};
            MagScriptRemapValue(&tag, old, next);
            state->fibers[i].tag = (int)tag.n;
        }
}
// Anında yeniden yukleme: yeni kaynak derlenir, global degerler ADLA eslesir. Ayni adli global
// tur degistirdiyse yukleme reddedilir ve eski betik calismaya devam eder. Bekleyen wait'ler iptal olur.
static bool MagScriptSwap(const char* source) {
    if (mag_script_running || mag_script_state.active != 1)
        return MlFail(&mag_script_error, 0, 0, "ScriptReload: no running script");
    MlHost host = MagScriptHostInfo();
    // Degisiklik yok: ana metin ayni ve (include varsa) acilmis kaynagin parmak izi de ayni.
    if (!strcmp(source, mag_script_source) &&
        (mag_script_program.files_count <= 1 || MlFingerprint(source, &host) == mag_script_program.fingerprint))
        return true;
    MlProgram* next = malloc(sizeof(*next));
    MlState* fresh = malloc(sizeof(*fresh));
    MlError error = {0};
    bool ok = next && fresh;
    if (!ok) MlFail(&error, 0, 0, "Reload allocation failed");
    if (ok) ok = MlCompile(next, source, &host, &error);
    if (!ok) MagScriptExplain(&error);
    for (int i = 0; ok && i < next->functions_count; ++i)
        if ((!strcmp(next->functions[i].sig.name, "Start") || !strcmp(next->functions[i].sig.name, "Game")) &&
            (next->functions[i].sig.type != ML_VOID || next->functions[i].sig.argc))
            ok = MlFail(&error, 0, 0, "Start/Game must be void and take no arguments");
    if (ok) {
        MlReset(next, fresh);
        fresh->order = mag_script_state.order;
        for (int i = 0; ok && i < next->global_count; ++i)
            for (int j = 0; j < mag_script_program.global_count; ++j)
                if (!strcmp(next->globals[i], mag_script_program.globals[j])) {
                    MlValue v = mag_script_state.globals[j];
                    if (next->global_types[i] != mag_script_program.global_types[j]) {
                        ok =
                            MlFail(&error, 0, 0, "ScriptReload: global %s changed type - restart the game (R)", next->globals[i]);
                        break;
                    }
                    if (v.type == ML_STRING) {
                        const char* text = mag_script_program.strings[v.n];
                        int k = 0;
                        while (k < next->strings_count && strcmp(next->strings[k], text)) ++k;
                        if (k == next->strings_count) {
                            if (k == ML_STRINGS) {
                                ok = MlFail(&error, 0, 0, "ScriptReload: string capacity");
                                break;
                            }
                            strcpy_s(next->strings[k], 257, text);
                            ++next->strings_count;
                        }
                        v.n = k;
                    }
                    fresh->globals[i] = v;
                    break;
                }
    }
    if (ok) {
        for (int i = 0; i < ML_JOBS; ++i) {
            MlJob j = mag_script_state.jobs[i];
            if (j.function < 0) continue;
            int fn = MlFind(next, mag_script_program.functions[j.function].sig.name);
            if (fn >= 0 && !next->functions[fn].sig.argc && next->functions[fn].sig.type == ML_VOID) {
                j.function = fn;
                fresh->jobs[i] = j;
            }
        }
        for (int i = 0; i < mag_binding_count; ++i)
            if (mag_bindings[i].active && mag_bindings[i].script >= 0) {
                int fn = MlFind(next, mag_script_program.functions[mag_bindings[i].script].sig.name);
                if (fn >= 0 && !next->functions[fn].sig.argc && next->functions[fn].sig.type == ML_VOID)
                    mag_bindings[i].script = fn;
                else
                    mag_bindings[i].active = false;
            }
        mag_script_program = *next;
        mag_script_state = *fresh;
        strcpy_s(mag_script_source, sizeof(mag_script_source), source);
        memset(&mag_script_error, 0, sizeof(mag_script_error));
    } else
        mag_script_error = error;
    free(next);
    free(fresh);
    return ok;
}
bool ScriptReload(void) {
    if (!mag_script_file[0]) return MlFail(&mag_script_error, 0, 0, "ScriptReload: Script() was not called");
    char* source = malloc(ML_SOURCE_BYTES);
    if (!source) return false;
    mag_script_from_source = true; // include edilenler de kaynak klasorunden
    bool ok = MagReadSourceText(MagContentPath(mag_script_file, MAG_CONTENT_SCRIPT), source, ML_SOURCE_BYTES)
                  ? MagScriptSwap(source)
                  : MlFail(&mag_script_error, 0, 0, "Cannot read script: %s", mag_script_file);
    mag_script_from_source = false;
    free(source);
    return ok;
}
