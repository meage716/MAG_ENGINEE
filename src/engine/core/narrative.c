// Anlati calisma ani: konusma (Talk, Choose, ChoiceAt ...), gorevler (AdvanceQuest ...), anlati islemleri (MnBegin/MnApply/MnEnd),
// konusma kutusu girdisi ve cizimi. Veri narrative_data.c'de, sunum presentation.c'de; durum narrative_state.h'de (durum + disk).
#include "narrative_data.c"
#include "presentation.c"
static bool mag_narrative_transaction;
static u8* mag_narrative_backup;
static size_t mag_narrative_backup_size;
static void MagResetNarrative(void) {
    memset(&mag_narrative, 0, sizeof(mag_narrative));
    mag_narrative.dialogue = mag_narrative.node = -1;
    mag_narrative_error[0] = 0;
    mag_narrative_context[0] = 0;
    mag_narrative_source_line = 0;
}
bool Narrative(void) {
    if (!MagCanLoadProject() || mag_script_running || !mag_project.count)
        return MnError(0, "Narrative belongs in Start after Project, before scene/script setup");
    MnDefinitions* next = malloc(sizeof(*next));
    if (!next) return MnError(0, "Definition allocation failed");
    bool ok = MnLoadDefinitions(next);
    if (ok) {
        MnFreeDefinitions(&mag_narrative_def);
        mag_narrative_def = *next; // diziler devredildi
        MagResetNarrative();
        mag_narrative.enabled = 1;
        mag_narrative.fingerprint = next->fingerprint;
        MagProfileRecall(); // onceki oynayislarda okunmus satirlar (tale.c)
    }
    free(next);
    return ok;
}
const char* MagNarrativeError(void) {
    return mag_narrative_error;
}
bool TalkActive(void) {
    return mag_narrative.enabled && mag_narrative.node >= 0;
}
static i64 MnTick(void) {
    return (i64)mag_sim_tick + (mag_delta_time > 0 ? 1 : 0);
}
static void MagNarrativeObserve(int kind, int id, i64 before, i64 after) {
    if (mag_change_hook) mag_change_hook(kind, id, before, after);
    if (!mag_narrative.enabled || before == after) return;
    MnChange* log = &mag_narrative.log[mag_narrative.log_cursor];
    memset(log, 0, sizeof(*log));
    log->kind = kind;
    log->id = id;
    log->before = before;
    log->after = after;
    log->tick = MnTick();
    log->line = mag_narrative_source_line;
    strcpy_s(log->event, sizeof(log->event), mag_narrative_context[0] ? mag_narrative_context : "game code / source not tracked");
    mag_narrative.log_cursor = (mag_narrative.log_cursor + 1) % MN_LOG;
    if (mag_narrative.log_count < MN_LOG) ++mag_narrative.log_count;
}
static const MnChange* MnLastChange(int kind, int id) {
    for (int n = 0; n < mag_narrative.log_count; ++n) {
        int i = (mag_narrative.log_cursor + MN_LOG - 1 - n) % MN_LOG;
        const MnChange* change = &mag_narrative.log[i];
        if (change->kind == kind && change->id == id) return change;
    }
    return NULL;
}
static i64 MnReadValue(int kind, int id) {
    switch (kind) {
    case MN_FLAG: return MagFlag(id);
    case MN_VALUE: return MagValue(id);
    case MN_ITEM: return ItemCount(id);
    case MN_QUEST_STATUS: return mag_narrative.quests[id].status;
    case MN_QUEST_STEP: return mag_narrative.quests[id].step;
    case MN_COUNT: return MagCountRead(id); // oynayis sayaci (tale.c)
    default: return 0;
    }
}
static bool MnCompare(i64 value, int op, i64 expected) {
    switch (op) {
    case MN_EQ: return value == expected;
    case MN_NE: return value != expected;
    case MN_GE: return value >= expected;
    case MN_LE: return value <= expected;
    case MN_GT: return value > expected;
    case MN_LT: return value < expected;
    default: return false;
    }
}
static bool MnRuleMet(const MnRule* rule) {
    return MnCompare(MnReadValue(rule->kind, rule->id), rule->op, rule->expected);
}
typedef struct {
    bool result, values[MN_RULES];
    i64 actual[MN_RULES];
} MnEvaluation;
static MnEvaluation MnEvaluate(const MnChoice* choice) {
    MnEvaluation result = {0};
    result.result = !choice->any || choice->rules == 0;
    for (int i = 0; i < choice->rules; ++i) {
        const MnRule* rule = &choice->rule[i];
        result.actual[i] = MnReadValue(rule->kind, rule->id);
        result.values[i] = MnCompare(result.actual[i], rule->op, rule->expected);
        if (choice->any)
            result.result = result.result || result.values[i];
        else
            result.result = result.result && result.values[i];
    }
    return result;
}
// Dugumun akilli cevabi (Eksikler 7): kosullari tutanlarin en ozeli (cok kosul once), esitlikte kullanilmamis, sonra dosya
// sirasi. 'once' bir kez soylenir. -1: dugumun kendi metni.
static int MnWeight(const MnChoice* c) {
    return c->any && c->rules ? 1 : c->rules;
}
static int MnPickAlt(int node) {
    const MnDialogue* d = &mag_narrative_def.dialogues[mag_narrative_def.nodes[node].dialogue];
    int best = -1, score = -1;
    for (int i = d->first_choice; i < d->first_choice + d->choice_count; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->node != node || !c->alt || (c->once && mag_narrative.used[i]) || !MnEvaluate(c).result) continue;
        int weight = MnWeight(c) * 2 + (mag_narrative.used[i] ? 0 : 1);
        if (weight > score) score = weight, best = i;
    }
    return best;
}
// Metinsiz dugumun dali: ilk tutan (pick best: en ozel tutan). -1: next.
static int MnPickBranch(int node) {
    const MnDialogue* d = &mag_narrative_def.dialogues[mag_narrative_def.nodes[node].dialogue];
    int best = -1, score = -1;
    for (int i = d->first_choice; i < d->first_choice + d->choice_count; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->node != node || c->alt || (c->once && mag_narrative.used[i]) || !MnEvaluate(c).result) continue;
        if (!mag_narrative_def.nodes[node].best) return i;
        if (MnWeight(c) > score) score = MnWeight(c), best = i;
    }
    return best;
}
static int MnCurrentChoice(const char* key) {
    if (!TalkActive() || !key) return -1;
    int index = MnChoiceIndex(&mag_narrative_def, mag_narrative.dialogue, key);
    return index >= 0 && !mag_narrative_def.choices[index].alt && mag_narrative_def.choices[index].node == mag_narrative.node
               ? index
               : -1;
}
bool ChoiceAvailable(const char* key) {
    int i = MnCurrentChoice(key);
    if (i < 0) return false;
    const MnChoice* choice = &mag_narrative_def.choices[i];
    return !(choice->once && mag_narrative.used[i]) && MnEvaluate(choice).result;
}
// Acik diyalogun secenekleri [first, end): dizinin tamami yerine yalniz bu aralik gezilir.
static void MnTalkChoices(int* first, int* end) {
    *first = *end = 0;
    if (mag_narrative.dialogue < 0) return;
    const MnDialogue* d = &mag_narrative_def.dialogues[mag_narrative.dialogue];
    *first = d->first_choice;
    *end = d->first_choice + d->choice_count;
}
int ChoiceCount(void) {
    if (!TalkActive()) return 0;
    int count = 0, i, end;
    for (MnTalkChoices(&i, &end); i < end; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->node != mag_narrative.node || c->alt) continue;
        if (c->hidden && !ChoiceAvailable(c->key)) continue;
        ++count;
    }
    return count;
}
const char* ChoiceAt(int index) {
    if (index < 0 || !TalkActive()) return "";
    int i, end;
    for (MnTalkChoices(&i, &end); i < end; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->node != mag_narrative.node || c->alt || (c->hidden && !ChoiceAvailable(c->key))) continue;
        if (!index--) return c->key;
    }
    return "";
}
static bool MnHasChoices(void) {
    int i, end;
    for (MnTalkChoices(&i, &end); i < end; ++i)
        if (mag_narrative_def.choices[i].node == mag_narrative.node && !mag_narrative_def.choices[i].alt) return true;
    return false;
}
const char* ChoiceWhy(const char* key) {
    static char text[2049];
    int index = MnCurrentChoice(key);
    text[0] = 0;
    if (index < 0) {
        strncpy_s(text, sizeof(text), MagText(MSG_WHY_NOT_HERE), _TRUNCATE);
        return text;
    }
    const MnChoice* choice = &mag_narrative_def.choices[index];
    if (choice->once && mag_narrative.used[index]) {
        strncpy_s(text, sizeof(text), MagText(MSG_WHY_USED), _TRUNCATE);
        return text;
    }
    MnEvaluation evaluation = MnEvaluate(choice);
    const char* kinds[] = {MagText(MSG_WHY_FLAG),         MagText(MSG_WHY_VALUE),      MagText(MSG_WHY_ITEM),
                           MagText(MSG_WHY_QUEST_STATUS), MagText(MSG_WHY_QUEST_STEP), MagText(MSG_WHY_COUNT)};
    const char* ops[] = {"=", "!=", ">=", "<=", ">", "<"};
    (void)snprintf(text, sizeof(text), "%s / %s:%d", MagText(evaluation.result ? MSG_WHY_MET : MSG_WHY_UNMET),
                   mag_narrative_def.dialogues[mag_narrative.dialogue].key, choice->line);
    for (int i = 0; i < choice->rules; ++i) {
        size_t at = strlen(text);
        if (at > sizeof(text) - 400) break;
        const MnRule* rule = &choice->rule[i];
        const MnChange* change = MnLastChange(rule->kind, rule->id);
        sprintf_s(text + at, sizeof(text) - at, "\n%s[%d]: %lld %s %lld -> %s", kinds[rule->kind], rule->id,
                  (long long)evaluation.actual[i], ops[rule->op], (long long)rule->expected,
                  MagText(evaluation.values[i] ? MSG_YES : MSG_NO));
        at = strlen(text);
        if (change)
            (void)snprintf(text + at, sizeof(text) - at, MagText(MSG_WHY_LAST_CHANGE), change->event, change->line,
                           (long long)change->tick, (long long)change->before, (long long)change->after);
        else
            strncat_s(text, sizeof(text), MagText(MSG_WHY_NO_LOG), _TRUNCATE);
    }
    return text;
}
i64 ChoiceCauseStep(const char* key) {
    int index = MnCurrentChoice(key);
    if (index < 0) return -1;
    const MnChoice* choice = &mag_narrative_def.choices[index];
    MnEvaluation e = MnEvaluate(choice);
    for (int i = 0; i < choice->rules; ++i)
        if (!e.values[i]) {
            const MnChange* change = MnLastChange(choice->rule[i].kind, choice->rule[i].id);
            if (change) return change->tick;
        }
    return -1;
}
static int MnColumns(void) {
    int columns = (mag_view_w - 48) / 12;
    return columns < 12 ? 12 : columns > 60 ? 60 : columns;
}
// Returns the next UTF-8 line boundary. Splits long words only on codepoint boundaries.
static int MnLine(const char* text, int start, int columns, char* output, size_t capacity) {
    int p = start, last_space = -1, count = 0;
    if (output && capacity) output[0] = 0;
    while (text[p] && text[p] != '\n' && count < columns) {
        if (text[p] == ' ') last_space = p;
        unsigned char c = (unsigned char)text[p];
        int bytes = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        ++p;
        for (int b = 1; b < bytes && text[p] && ((unsigned char)text[p] & 0xC0) == 0x80; ++b) ++p;
        ++count;
    }
    int end = p, next = p;
    if (text[p] && text[p] != '\n' && count == columns && last_space > start) {
        end = last_space;
        next = last_space + 1;
    } else if (text[p] == '\n')
        ++next;
    while (text[next] == ' ') ++next;
    if (output && capacity) {
        size_t n = (size_t)(end - start);
        if (n >= capacity) n = capacity - 1;
        memcpy(output, text + start, n);
        output[n] = 0;
    }
    return next;
}
// Sayfa sonu: isaretli metnin olculen duzeninden (portre varsa dar sutun); 3 satir.
static int MnPageEnd(const char* text, int start) {
    static MnLayout layout;
    const MnCharacter* who = MnSpeaker();
    int font = MagTalkFont(MAG_WIN_TALK, who);
    MagTalkBox box;
    (void)MagTalkPlace(MAG_WIN_TALK, who, font, &box);
    if (!MnLayoutTextPx(text, who, font, box.width, 0, &layout)) return (int)strlen(text);
    int end = MnLineOf(&layout, start) + box.lines;
    return end < layout.lines ? layout.line_byte[end] : (int)strlen(text);
}
bool TalkWaiting(void) {
    if (!TalkActive() || !MnHasChoices()) return false;
    const char* text = MnNodeText(mag_narrative.node);
    return !text[MnPageEnd(text, mag_narrative.page)];
}
const char* TalkNode(void) {
    return TalkActive() ? mag_narrative_def.nodes[mag_narrative.node].key : "";
}
bool TalkCancel(void) {
    if (!TalkActive()) return false;
    mag_narrative.dialogue = mag_narrative.node = -1;
    mag_narrative.page = mag_narrative.focus = mag_narrative.why = mag_narrative.why_page = mag_narrative.alt = 0;
    return true;
}
static bool MnApply(const MnEffect* effect);
static MnEvaluation MnEvaluate(const MnChoice* choice);
static bool MnBegin(void);
static bool MnEnd(bool ok);
// Hedefe git (25.6a): end biter; @dialogue.x o diyalogun girisine atlar; digeri bu diyalogun dugumu. Girilen dugumun
// etkileri uygulanir; metinsiz dugum kendiliginden ilerler: ilk uygun secenegi (kosul dali, etkileriyle), yoksa next.
// En cok 64 metinsiz adim (dongu hatadir). Islem icinde cagrilir: hata hepsini geri alir.
// Editorun onizleme raporu (28.2): girilen dugum (0), secilen secenek (1), akilli cevap (2), kosul dali (3). Oyunda NULL.
static void (*mag_talk_hook)(int kind, int index);
static bool MnGo(const char* key) {
    char target[48];
    strcpy_s(target, sizeof(target), key);
    for (int hop = 0; hop < 64; ++hop) {
        if (!strcmp(target, "end")) {
            TalkCancel();
            return true;
        }
        int node = -1;
        if (target[0] == '@') {
            int s = MnJumpTarget(&mag_narrative_def, target);
            if (s >= 0) {
                mag_narrative.dialogue = s;
                node = MnNodeIndex(&mag_narrative_def, s, mag_narrative_def.dialogues[s].entry);
            }
        } else
            node = MnNodeIndex(&mag_narrative_def, mag_narrative.dialogue, target);
        if (node < 0) return MnError(0, "Dialogue target does not exist");
        mag_narrative.node = node;
        mag_narrative.page = mag_narrative.focus = mag_narrative.why = mag_narrative.why_page = mag_narrative.alt = 0;
        const MnNode* n = &mag_narrative_def.nodes[node];
        sprintf_s(mag_narrative_context, sizeof(mag_narrative_context), "%.45s/%.47s",
                  mag_narrative_def.dialogues[n->dialogue].key, n->key);
        if (mag_talk_hook) mag_talk_hook(0, node);
        for (int i = 0; i < n->effects; ++i)
            if (!MnApply(&n->effect[i])) return MnError(n->effect[i].line, "Node effect failed; all effects rolled back");
        int alt = MnPickAlt(node); // akilli cevap: dugumun metninin yerine
        if (alt >= 0) {
            const MnChoice* c = &mag_narrative_def.choices[alt];
            for (int k = 0; k < c->effects; ++k)
                if (!MnApply(&c->effect[k])) return MnError(c->effect[k].line, "Reply effect failed; all effects rolled back");
            mag_narrative.used[alt] = 1;
            if (mag_talk_hook) mag_talk_hook(2, alt);
            mag_narrative.alt = alt + 1;
            MagFlowEnter(node, alt);
            return true;
        }
        if (n->text[0]) {
            MagFlowEnter(node, -1);
            return true;
        }
        const char* next = n->next;
        int branch = MnPickBranch(node);
        if (branch >= 0) {
            const MnChoice* c = &mag_narrative_def.choices[branch];
            for (int k = 0; k < c->effects; ++k)
                if (!MnApply(&c->effect[k])) return MnError(c->effect[k].line, "Branch effect failed; all effects rolled back");
            mag_narrative.used[branch] = 1;
            if (mag_talk_hook) mag_talk_hook(3, branch);
            next = c->next;
        }
        strcpy_s(target, sizeof(target), next);
    }
    return MnError(0, "Dialogue loops through nodes without text");
}
static bool MnGoSafe(const char* key) {
    if (mag_narrative_transaction) return MnGo(key);
    if (!MnBegin()) return false;
    return MnEnd(MnGo(key));
}
// Diyalogu bir dugumden baslatir (Talk girisle; editorun "buradan oynat"i dugumun anahtariyla).
static bool MagTalkFrom(int id, const char* key) {
    if (!mag_narrative.enabled || id < 0 || id >= MN_DIALOGUES || !mag_narrative_def.dialogues[id].defined || Talking() ||
        MiniActive() || MagTransitioning())
        return false;
    if (!key || !key[0]) key = mag_narrative_def.dialogues[id].entry;
    if (MnNodeIndex(&mag_narrative_def, id, key) < 0) return false;
    bool own = !mag_narrative_transaction;
    if (own && !MnBegin()) return false;
    mag_narrative.dialogue = id;
    mag_narrative.node = -1;
    mag_narrative.page = mag_narrative.focus = mag_narrative.why = mag_narrative.why_page = mag_narrative.alt = 0;
    bool ok = MnGo(key);
    if (own)
        ok = MnEnd(ok);
    else if (!ok)
        mag_narrative.dialogue = mag_narrative.node = -1;
    if (ok) mag_modal_frame = mag_use_consumed = true;
    return ok;
}
bool Talk(int id) {
    return MagTalkFrom(id, NULL);
}
bool TalkNext(void) {
    if (!TalkActive()) return false;
    const MnNode* node = &mag_narrative_def.nodes[mag_narrative.node];
    const char* body = MnNodeText(mag_narrative.node);
    int next = MnPageEnd(body, mag_narrative.page);
    if (body[next]) {
        mag_narrative.page = next;
        return true;
    }
    if (MnHasChoices()) return false;
    return MnGoSafe(node->next);
}
static bool MnBegin(void) {
    if (mag_narrative_transaction) return MnError(0, "Nested narrative transaction");
    size_t size = sizeof(mag_click_used) + sizeof(mag_object_serial);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) size += mag_disk_regions[i].size;
    if (size > mag_narrative_backup_size) {
        void* memory = realloc(mag_narrative_backup, size);
        if (!memory) return MnError(0, "Transaction allocation failed");
        mag_narrative_backup = memory;
        mag_narrative_backup_size = size;
    }
    MagScriptCopy(mag_narrative_backup, false);
    mag_narrative_transaction = true;
    mag_narrative_error[0] = 0;
    return true;
}
static bool MnEnd(bool ok) {
    if (!ok) {
        char error[256];
        strcpy_s(error, sizeof(error), mag_narrative_error);
        MagScriptCopy(mag_narrative_backup, true);
        strcpy_s(mag_narrative_error, sizeof(mag_narrative_error), error);
    }
    mag_narrative_transaction = false;
    mag_narrative_context[0] = 0;
    mag_narrative_source_line = 0;
    return ok;
}
static bool MnQuestValid(int id) {
    return mag_narrative.enabled && id >= 0 && id < MN_QUESTS && mag_narrative_def.quests[id].defined;
}
int Quest(int id) {
    return MnQuestValid(id) ? mag_narrative.quests[id].status : -1;
}
int QuestStep(int id) {
    return MnQuestValid(id) ? mag_narrative.quests[id].step : -1;
}
// Gorevin yazisi etkin dilde: part 0 ozet (quest.x/about), 1.. adimin hedefi (quest.x/step1). Yer tutucular acilir.
static const char* MagQuestText(int id, int part) {
    if (!MnQuestValid(id) || part < 0 || part > mag_narrative_def.quests[id].steps) return "";
    const MnQuest* quest = &mag_narrative_def.quests[id];
    char key[96];
    if (part)
        sprintf_s(key, sizeof(key), "%s/step%d", quest->key, part);
    else
        sprintf_s(key, sizeof(key), "%s/about", quest->key);
    return MagExpandPlain(MagTr(key, part ? quest->goal[part - 1] : quest->about));
}
// Oyuncunun simdi yapacagi is: suren gorevin siradaki adimi. id -1: en son degisen suren gorev.
const char* QuestGoal(int id) {
    if (id < 0 && mag_narrative.enabled) {
        for (int n = 0; n < mag_narrative.log_count && id < 0; ++n) {
            const MnChange* c = &mag_narrative.log[(mag_narrative.log_cursor + MN_LOG - 1 - n) % MN_LOG];
            if ((c->kind == MN_QUEST_STATUS || c->kind == MN_QUEST_STEP) && Quest(c->id) == 1) id = c->id;
        }
        for (int q = 0; q < MN_QUESTS && id < 0; ++q)
            if (Quest(q) == 1) id = q;
    }
    return Quest(id) == 1 ? MagQuestText(id, QuestStep(id) + 1) : "";
}
bool MagQuestDone(int id) {
    return Quest(id) == 2;
}
bool MagQuestFailed(int id) {
    return Quest(id) == 3;
}
static void MnQuestStatus(int id, int status) {
    int previous = mag_narrative.quests[id].status;
    mag_narrative.quests[id].status = status;
    MagNarrativeObserve(MN_QUEST_STATUS, id, previous, status);
}
bool StartQuest(int id) {
    if (!MnQuestValid(id) || Quest(id) != 0) return false;
    MnQuestStatus(id, 1);
    return true;
}
bool MagFailQuest(int id) {
    if (!MnQuestValid(id) || Quest(id) != 1) return false;
    MnQuestStatus(id, 3);
    return true;
}
static bool MnApply(const MnEffect* effect);
static bool MnComplete(int id) {
    if (!MnQuestValid(id) || Quest(id) != 1 || QuestStep(id) < mag_narrative_def.quests[id].steps) return false;
    MnQuest* quest = &mag_narrative_def.quests[id];
    sprintf_s(mag_narrative_context, sizeof(mag_narrative_context), "quest/%.63s/reward", quest->key);
    for (int i = 0; i < quest->rewards; ++i)
        if (!MnApply(&quest->reward[i])) return false;
    ++mag_narrative.quests[id].rewards;
    MnQuestStatus(id, 2);
    return true;
}
static bool MnAdvance(int id) {
    if (!MnQuestValid(id) || Quest(id) != 1 || QuestStep(id) >= mag_narrative_def.quests[id].steps) return false;
    int previous = mag_narrative.quests[id].step++;
    MagNarrativeObserve(MN_QUEST_STEP, id, previous, previous + 1);
    return QuestStep(id) == mag_narrative_def.quests[id].steps ? MnComplete(id) : true;
}
bool MagCompleteQuest(int id) {
    if (!MnBegin()) return false;
    bool ok = MnComplete(id);
    if (!ok) MnError(0, "Quest cannot complete or reward failed; nothing committed");
    return MnEnd(ok);
}
// EndQuest(id, true): gorev hangi adimda olursa olsun biter, oduller tek islemde verilir.
static bool MagFinishQuest(int id) {
    if (!MnBegin()) return false;
    bool ok = MnQuestValid(id) && Quest(id) == 1;
    while (ok && QuestStep(id) < mag_narrative_def.quests[id].steps) {
        int previous = mag_narrative.quests[id].step++;
        MagNarrativeObserve(MN_QUEST_STEP, id, previous, previous + 1);
    }
    ok = ok && MnComplete(id);
    if (!ok) MnError(0, "Quest is not active or its reward failed; nothing committed");
    return MnEnd(ok);
}
bool AdvanceQuest(int id) {
    if (!MnBegin()) return false;
    bool ok = MnAdvance(id);
    if (!ok) MnError(0, "Quest cannot advance or reward failed; nothing committed");
    return MnEnd(ok);
}
static bool MnApply(const MnEffect* e) {
    mag_narrative_source_line = e->line;
    switch (e->kind) {
    case MN_SETFLAG: return MagSetFlag(e->id, e->amount != 0);
    case MN_SETVALUE: return MagSetValue(e->id, e->amount);
    case MN_ADDVALUE: return MagAddValue(e->id, e->amount);
    case MN_GIVE:
        if (!MagValidItem(e->id) || e->amount > MAG_ITEM_MAX - ItemCount(e->id)) return false;
        for (i64 i = 0; i < e->amount; ++i)
            if (!MagTakeItem(e->id)) return false;
        return true;
    case MN_TAKE:
        if (ItemCount(e->id) < e->amount) return false;
        for (i64 i = 0; i < e->amount; ++i)
            if (!MagUseItem(e->id)) return false;
        return true;
    case MN_START: return StartQuest(e->id);
    case MN_ADVANCE: return MnAdvance(e->id);
    case MN_FAIL: return MagFailQuest(e->id);
    case MN_AFTER: {
        if (mag_narrative.dialogue < 0 ||
            mag_narrative_def.dialogues[mag_narrative.dialogue].script_fingerprint != mag_script_program.fingerprint)
            return false;
        int fn = MlFind(&mag_script_program, e->event);
        if (mag_script_state.active != 1 || fn < 0 || mag_script_program.functions[fn].sig.argc ||
            mag_script_program.functions[fn].sig.type != ML_VOID)
            return false;
        MlValue args[] = {{e->amount, ML_INT}, {fn, ML_FUNCTION}}, result;
        MlError error = {0};
        return MagScriptHost(NULL, (int)(sizeof(mag_script_signatures) / sizeof(mag_script_signatures[0])) - 4, args, &result,
                             &error);
    }
    default: return false;
    }
}
bool Choose(const char* key) {
    int index = MnCurrentChoice(key);
    if (index < 0 || !ChoiceAvailable(key)) return MnError(0, "Choice is no longer valid; waiting for a new choice");
    if (!MnBegin()) return false;
    const MnChoice* choice = &mag_narrative_def.choices[index];
    sprintf_s(mag_narrative_context, sizeof(mag_narrative_context), "%.45s/%.47s",
              mag_narrative_def.dialogues[mag_narrative.dialogue].key, choice->key);
    for (int i = 0; i < choice->effects; ++i)
        if (!MnApply(&choice->effect[i])) {
            MnError(choice->effect[i].line, "Choice effect failed; all effects rolled back");
            return MnEnd(false);
        }
    mag_narrative.used[index] = 1;
    if (mag_talk_hook) mag_talk_hook(1, index);
    MagFlowChosen(index);
    mag_narrative.decisions[mag_narrative.decision_cursor] = (MnDecision){MnTick(), choice->stable};
    mag_narrative.decision_cursor = (mag_narrative.decision_cursor + 1) % MN_LOG;
    if (mag_narrative.decision_count < MN_LOG) ++mag_narrative.decision_count;
    return MnEnd(MnGo(choice->next));
}
static f32 MnDrawLines(const char* text, int start, int lines, f32 x, f32 y, u32 color) {
    int p = start;
    char line[257];
    for (int i = 0; i < lines && text[p]; ++i) {
        p = MnLine(text, p, MnColumns(), line, sizeof(line));
        Text(x, y, color, line);
        y += 20;
    }
    return y;
}
// Alttaki tus yazisi: su an calismayan tusun parcasi yazilmaz (talk_cancel false: P; surumde F). Parcalar "  " ya da " / " ile
// ayrilir; projenin kendi yazisinda da gecerli.
static const char* MnKeysText(MagMessage message) {
    static char out[MAG_TEXT_CUSTOM_BYTES + 64];
    strncpy_s(out, sizeof(out), MagText(message), _TRUNCATE);
    for (int k = 0; k < 2; ++k) {
        if (k ? mag_talk_cancel : mag_time_controls) continue;
        const char key = k ? 'P' : 'F';
        for (char* p = out; *p; ++p)
            if (p[0] == key && p[1] == ':' && (p == out || p[-1] == ' ')) {
                char* end = p;
                while (*end && strncmp(end, "  ", 2) && strncmp(end, " / ", 3)) ++end;
                while (*end == ' ' || *end == '/') ++end;
                memmove(p, end, strlen(end) + 1);
                break;
            }
    }
    size_t n = strlen(out);
    while (n && (out[n - 1] == ' ' || out[n - 1] == '/')) out[--n] = 0;
    return out;
}
// Secenekler: konusma kutusunun icinde ya da ustunde kendi panelinde (window_talk choices=above; alcak kutuda kendiliginden).
// Uzun secenek alt satira gecer (en cok 4 satir). Oyun, UI rolundeki ornek ve fare ayni yerlesimi kullanir.
typedef struct {
    char text[512];
    bool open; // kosulu tutuyor
} MagChoiceRow;
enum { MAG_CHOICE_ROWS = 64, MAG_CHOICE_SHOWN = 5 };
typedef struct {
    f32 x, y, step; // ilk satirin yeri; step: tek satirlik secenegin yuksekligi
    int width, first, shown;
    f32 h[MAG_CHOICE_SHOWN];
    int lines[MAG_CHOICE_SHOWN];
} MagChoiceList;
static int MagChoiceLines(const char* text, int font, int width, int* widest) {
    static MnLayout layout;
    if (!MnLayoutTextPx(text, NULL, font, width, 0, &layout)) return 1;
    for (int g = 0; widest && g < layout.count; ++g)
        if (layout.glyph[g].x + 16 > *widest && !layout.glyph[g].hidden) *widest = layout.glyph[g].x + 16;
    return layout.lines < 1 ? 1 : layout.lines > 4 ? 4 : layout.lines;
}
static void MagChoicePlace(const MagTalkBox* box, int font, const MagChoiceRow* row, int count, int focus, MagChoiceList* l) {
    const MagWindowLook* look = &mag_windows[MAG_WIN_TALK];
    const f32 line = (f32)MagFontLine(font);
    memset(l, 0, sizeof(*l));
    l->step = fmaxf(24, line + 4);
    l->x = box->x;
    l->y = box->y + 66;
    l->width = box->width;
    f32 room = 24.0f * MAG_CHOICE_SHOWN;
    if (!box->above) {
        const f32 inside = box->top + box->bh - (look->off & MAG_OFF_KEYS ? 6 : 22) - l->y; // tus satirinin ustu
        f32 need = 0;
        for (int i = 0; i < count && need <= inside + box->slack; ++i)
            need += l->step + (f32)(MagChoiceLines(row[i].text, font, l->width - 16, NULL) - 1) * line;
        const f32 up = Clamp(need - inside, 0, box->slack);
        l->y -= up;
        room = inside + up;
    }
    if (box->above) { // sagda, kutunun ustunde: en uzun secenek kadar genis
        int widest = 120;
        const int most = (int)(box->bw * 0.7f) - 48;
        for (int i = 0; i < count; ++i) (void)MagChoiceLines(row[i].text, font, most, &widest);
        l->width = (widest > most ? most : widest) + 16;
        room = fmaxf(room, fminf(box->top - 72, 260));
    }
    // Odaktaki secenek gorunur kalir: once ustundekiler, sonra altindakiler sigdigi kadar.
    f32 used = 0;
    int first = focus, last = focus;
    for (int side = 0, i = focus; count && side < 2; ++side) {
        for (; i >= 0 && i < count && (i == focus || last - first + 1 < MAG_CHOICE_SHOWN); i += side ? 1 : -1) {
            const f32 h = l->step + (f32)(MagChoiceLines(row[i].text, font, l->width - 16, NULL) - 1) * line;
            if (i != focus && used + h > room) break;
            used += h;
            if (i < first) first = i;
            if (i > last) last = i;
        }
        i = focus + 1;
    }
    l->first = first;
    l->shown = count ? last - first + 1 : 0;
    for (int k = 0; k < l->shown; ++k) {
        l->lines[k] = MagChoiceLines(row[first + k].text, font, l->width - 16, NULL);
        l->h[k] = l->step + (f32)(l->lines[k] - 1) * line;
    }
    if (box->above) {
        l->x = box->left + box->bw - ((f32)l->width + 32) + 16;
        l->y = box->top - ((count ? used : l->step) + 16) - (box->plate ? 34.0f : 8.0f) + 11;
    }
}
static void MagDrawChoiceRows(const MagTalkBox* box, int font, u32 ink, u32 accent, const MagChoiceRow* row, int count,
                              int focus) {
    const MagWindowLook* look = &mag_windows[MAG_WIN_TALK];
    MagChoiceList l;
    MagChoicePlace(box, font, row, count, focus, &l);
    f32 x = l.x, y = l.y;
    if (box->above) {
        f32 w = (f32)l.width + 32, h = 16 + (count ? 0 : l.step), py = y - 3;
        for (int k = 0; k < l.shown; ++k) h += l.h[k];
        if (!mag_windows[MAG_WIN_TALK].image[0] || !MagPresentSkin(mag_windows[MAG_WIN_TALK].image, x - 16, py - 8, w, h)) {
            u32 edge = look->ink[MAG_INK_BORDER];
            if (edge) Rect(x - 17, py - 9, w + 2, h + 2, edge);
            Rect(x - 16, py - 8, w, h, look->color ? look->color : 0x142127);
        }
    }
    for (int k = 0; k < l.shown; y += l.h[k++]) {
        const int i = l.first + k;
        const bool on = i == focus;
        if (on) Rect(x - 8, y - 3, (f32)l.width + 16, l.h[k] - 2, MagWindowPart(MAG_WIN_TALK, MAG_INK_SELECT, 0x22343C));
        if (on) Text(x - 2, y, accent, ">");
        MagPresentDrawRich(row[i].text, font, l.width - 16, l.lines[k], x + 14, y,
                           !row[i].open ? MagWindowPart(MAG_WIN_TALK, MAG_INK_LOCKED, 0x6E7E84)
                           : on         ? MagWindowPart(MAG_WIN_TALK, MAG_INK_CHOSEN, 0xF2E6C8)
                                        : MagWindowPart(MAG_WIN_TALK, MAG_INK_CHOICE, 0xC5CED3));
    }
    for (int k = 0; k < 4; ++k) { // yukarida / asagida gorunmeyen secenek var: sagda kucuk ok
        const f32 half = (f32)k + 1, ax = x + (f32)l.width;
        if (l.first > 0) Rect(ax - half, l.y + (f32)k, half * 2, 1, accent);
        if (l.first + l.shown < count) Rect(ax - half, y - 10 - (f32)k, half * 2, 1, accent);
    }
    if (!count) MagWindowText(MAG_WIN_TALK, MSG_CHOICE_NONE, x, box->above ? y : box->y + 84, ink, MnKeysText(MSG_CHOICE_NONE));
}
// Acik dugumun secenekleri; start: ilk satirin ChoiceAt sirasi. Donus: satir sayisi.
static int MnChoiceRows(MagChoiceRow row[MAG_CHOICE_ROWS], int* start) {
    int total = ChoiceCount(), n = 0;
    *start = mag_narrative.focus >= MAG_CHOICE_ROWS ? mag_narrative.focus - MAG_CHOICE_ROWS + 1 : 0;
    for (int i = *start; i < total && n < MAG_CHOICE_ROWS; ++i) {
        const char* key = ChoiceAt(i);
        int index = MnCurrentChoice(key);
        MagTextCut(row[n].text, sizeof(row[n].text), index < 0 ? "" : MnChoiceText(index));
        row[n++].open = index >= 0 && ChoiceAvailable(key);
    }
    return n;
}
static void MnDrawChoices(const MagTalkBox* box, int font, u32 ink, u32 accent) {
    static MagChoiceRow row[MAG_CHOICE_ROWS];
    int start, n = MnChoiceRows(row, &start), focus = mag_narrative.focus - start;
    MagDrawChoiceRows(box, font, ink, accent, row, n, focus < 0 || focus >= n ? 0 : focus);
}
// Yazinin altinda kalan bosluk: kisa sorunun uzun secenekleri yukaridan baslar.
static f32 MnChoiceSlack(int font) {
    MagPresentSource s;
    static MnLayout layout;
    if (!MagPresentCurrent(&s) || !MnLayoutTextPx(s.text, s.who, s.font, s.width, 0, &layout)) return 0;
    const MagPresentPage page = MagPresentPageOf(&layout, &s);
    return fmaxf(0, 66 - (f32)(page.end - page.first) * (f32)MagFontLine(font) - 8);
}
// Farenin altindaki secenek (ChoiceAt sirasi) ya da -1.
static int MnChoiceUnder(f32 px, f32 py) {
    static MagChoiceRow row[MAG_CHOICE_ROWS];
    const MnCharacter* who = MnSpeaker();
    const int font = MagTalkFont(MAG_WIN_TALK, who);
    int start, n = MnChoiceRows(row, &start), focus = mag_narrative.focus - start;
    MagTalkBox box;
    MagChoiceList l;
    (void)MagTalkPlace(MAG_WIN_TALK, who, font, &box);
    box.slack = MnChoiceSlack(font);
    MagChoicePlace(&box, font, row, n, focus < 0 || focus >= n ? 0 : focus, &l);
    f32 y = l.y - 3;
    for (int k = 0; k < l.shown; y += l.h[k++])
        if (px >= l.x - 8 && px < l.x + (f32)l.width + 8 && py >= y && py < y + l.h[k]) return start + l.first + k;
    return -1;
}
static void MagNarrativeEncodeInput(GameInput* input) {
    if (input->story_tagged) return;
    input->story_tagged = 1;
    input->story_choice = 0;
    if (mag_flow.open) return; // konusma gecmisi onde
    const i64 limit = TalkWaiting() && MagPresentDone() ? MagFlowTimeLimit() : 0;
    if (limit && mag_flow.timer_us >= limit) { // sure bitti: secim oyuncununki gibi kaydedilir
        const int late = MagFlowTimeChoice();
        if (late >= 0) input->story_choice = mag_narrative_def.choices[late].stable;
        return;
    }
    if (TalkWaiting() && MagPresentDone() && !mag_narrative.why && !(input->p.pressed && mag_talk_cancel) &&
        !(input->f.pressed && mag_time_controls)) {
        int focus = mag_narrative.focus, count = ChoiceCount();
        const bool click = input->mouse_left.pressed && input->mouse_press_inside && MagTalkClickReady();
        if (click)
            focus = MnChoiceUnder(input->mouse_press_x, input->mouse_press_y);
        else if (!input->e.pressed && !input->space.pressed)
            return;
        else if (count) {
            if (input->down.pressed || input->s.pressed) focus = (focus + 1) % count;
            if (input->up.pressed || input->w.pressed) focus = (focus + count - 1) % count;
            if (focus >= count) focus = 0;
        }
        int index = focus < 0 ? -1 : MnCurrentChoice(ChoiceAt(focus));
        if (index >= 0) input->story_choice = mag_narrative_def.choices[index].stable;
    }
}
static bool MagBackPressed(void); // screens.c: Esc ya da menu tusu
static void MagNarrativeInput(void) {
    if (!TalkActive()) return;
    const bool click = MagTalkClick();
    if (MagBackPressed() && mag_talk_cancel) { // ayar talk_cancel false: konusma yarida birakilamaz
        ++mag_tale.counts[COUNT_SKIPS];
        TalkCancel();
        return;
    }
    if (MagKeyPressed(KEY_F) && mag_time_controls) { // gelistirici: secenek neden kilitli (surumde kapali)
        mag_narrative.why = !mag_narrative.why;
        mag_narrative.why_page = 0;
        return;
    }
    int count = ChoiceCount();
    if (TalkWaiting() && count) {
        // Fare kipirdayinca altindaki secenek secili olur; kipirdamayan fare tuslarin isine karismaz.
        if (mag_input && mag_input->mouse_inside && !mag_narrative.why && MagPresentDone() &&
            (mag_input->mouse_x != mag_screen.pointer_x || mag_input->mouse_y != mag_screen.pointer_y)) {
            const int under = MnChoiceUnder(mag_input->mouse_x, mag_input->mouse_y);
            if (under >= 0) mag_narrative.focus = under;
        }
        if (MagKeyPressed(KEY_DOWN) || MagKeyPressed(KEY_S)) {
            mag_narrative.focus = (mag_narrative.focus + 1) % count;
            mag_narrative.why_page = 0;
        }
        if (MagKeyPressed(KEY_UP) || MagKeyPressed(KEY_W)) {
            mag_narrative.focus = (mag_narrative.focus + count - 1) % count;
            mag_narrative.why_page = 0;
        }
        if (mag_narrative.focus >= count) mag_narrative.focus = 0;
    }
    if (mag_narrative.why) {
        const char* why = ChoiceWhy(ChoiceAt(mag_narrative.focus));
        if ((size_t)mag_narrative.why_page > strlen(why)) mag_narrative.why_page = 0;
        if (MagKeyPressed(KEY_E) || MagKeyPressed(KEY_SPACE)) {
            int p = mag_narrative.why_page;
            for (int n = 0; n < 8 && why[p]; ++n) p = MnLine(why, p, MnColumns(), NULL, 0);
            mag_narrative.why_page = why[p] ? p : 0;
        }
        if (MagKeyPressed(KEY_R) && !mag_save_replaying && !mag_history_replaying) {
            i64 step = ChoiceCauseStep(ChoiceAt(mag_narrative.focus));
            if (step >= 0) ReplaySeek(step);
        }
        return;
    }
    if (mag_input && mag_input->story_choice) {
        int i, end;
        for (MnTalkChoices(&i, &end); i < end; ++i)
            if (mag_narrative_def.choices[i].stable == mag_input->story_choice &&
                mag_narrative_def.choices[i].node == mag_narrative.node) {
                // Kilitli (gorunen ama kosulu tutmayan) secenekte tusa basmak bir sey yapmaz: hata degildir.
                if (ChoiceAvailable(mag_narrative_def.choices[i].key)) Choose(mag_narrative_def.choices[i].key);
                return;
            }
        MnError(0, "Recorded choice does not belong to this node; waiting");
        return;
    }
    // Secenek beklerken bos yere tiklamak bir sey yapmaz.
    if ((click && !(count && TalkWaiting() && MagPresentDone())) || MagKeyPressed(KEY_E) || MagKeyPressed(KEY_SPACE)) {
        if (!MagPresentDone()) {
            ++mag_tale.counts[COUNT_SKIPS]; // yazi bitmeden gecti
            MagPresentSkip();
        } else
            TalkNext();
    } // daktilo: once sayfayi tamamla
}
static void MagNarrativeDraw(void) {
    if (!TalkActive()) return;
    const MnCharacter* who = MnSpeaker();
    const int font = MagTalkFont(MAG_WIN_TALK, who);
    MagTalkBox box;
    (void)MagTalkPlace(MAG_WIN_TALK, who, font, &box); // pencere gorunumu (27.5g; konusma kutusu gizlenemez)
    MagTaleLookDraw(box.top); // yakindan bakilan resim (Eksikler 7)
    MagTalkShake(who, &box);
    MagUiHitAdd(2, MAG_WIN_TALK, -1, -1, box.left, box.top, box.bw, box.bh);
    u32 ink = MagWindowInk(MAG_WIN_TALK, 0xE1E7EB);
    const u32 accent = MagWindowPart(MAG_WIN_TALK, MAG_INK_ACCENT, mag_ui_accent), name = MagTalkNameInk(who, accent);
    MagTalkFrame(MAG_WIN_TALK, who, &box, 0x142127);
    if (!box.plate)
        Text(box.left + 16, box.top + 10, name, MnCharacterName(who));
    else if (mag_narrative.why)
        MagPresentPlate(who, box.left, box.top, name);
    if (mag_narrative.why) {
        const char* reason = ChoiceWhy(ChoiceAt(mag_narrative.focus));
        int start = (size_t)mag_narrative.why_page <= strlen(reason) ? mag_narrative.why_page : 0;
        MnDrawLines(reason, start, 8, box.left + 16, box.top + 32, ink);
        MagWindowText(MAG_WIN_TALK, MSG_WHY_KEYS, box.left + 16, box.top + box.bh - 22, accent, MagText(MSG_WHY_KEYS));
        return;
    }
    const bool done = MagPresentDone(), waiting = TalkWaiting();
    MagPresentDrawCurrent(box.x - (MagPresentPortrait(who) ? 112.0f : 0), box.y, box.x - 112, box.y, ink, box.top);
    if (box.plate) MagPresentPlate(who, box.left, box.top, name);
    if (waiting && done) {
        box.slack = MnChoiceSlack(font);
        MnDrawChoices(&box, font, ink, accent);
    }
    MagFlowMarks(MAG_WIN_TALK, &box, waiting && done, accent);
    const MagMessage keys = !done ? MSG_TALK_FINISH : waiting ? MSG_TALK_CHOOSE : MSG_TALK_CONTINUE;
    if (!(mag_windows[MAG_WIN_TALK].off & MAG_OFF_KEYS))
        MagWindowText(MAG_WIN_TALK, keys, box.left + 16, box.top + box.bh - 20, accent, MnKeysText(keys));
    else if (done && !waiting)
        MagTalkMore(&box, accent);
}
static bool MagNarrativeValidate(const MnState* state) {
    if (state->enabled != 0 && state->enabled != 1) return false;
    if (!state->enabled) return true;
    if (state->fingerprint != mag_narrative_def.fingerprint || state->dialogue < -1 || state->dialogue >= MN_DIALOGUES ||
        state->node < -1 || state->node >= mag_narrative_def.nodes_count || state->page < 0 || state->page > 2048 ||
        state->focus < 0 || state->focus >= MN_CHOICES || state->why < 0 || state->why > 1 || state->why_page < 0 ||
        state->why_page > 2048 || state->log_count < 0 || state->log_count > MN_LOG || state->log_cursor < 0 ||
        state->log_cursor >= MN_LOG || state->decision_count < 0 || state->decision_count > MN_LOG ||
        state->decision_cursor < 0 || state->decision_cursor >= MN_LOG)
        return false;
    if ((state->node < 0) != (state->dialogue < 0)) return false;
    if (state->node >= 0 && (!mag_narrative_def.dialogues[state->dialogue].defined ||
                             mag_narrative_def.nodes[state->node].dialogue != state->dialogue ||
                             (state->alt < 0 || state->alt > mag_narrative_def.choices_count) ||
                             (state->alt && (!mag_narrative_def.choices[state->alt - 1].alt ||
                                             mag_narrative_def.choices[state->alt - 1].node != state->node))))
        return false;
    if (state->node >= 0) { // sayfa metnin icinde ve bir harfin basinda (sayac iceren metnin boyu degisebilir: basa doner)
        const char* text = state->alt ? MnChoiceText(state->alt - 1) : MnNodeOwnText(state->node);
        const char* source =
            state->alt ? mag_narrative_def.choices[state->alt - 1].text : mag_narrative_def.nodes[state->node].text;
        if ((size_t)state->page > strlen(text) || ((unsigned char)text[state->page] & 0xC0) == 0x80)
            return strchr(source, '{') != NULL;
    }
    for (int i = 0; i < MN_QUESTS; ++i) {
        const MnQuestState* q = &state->quests[i];
        if (q->status < 0 || q->status > 3 || q->step < 0 || q->step > mag_narrative_def.quests[i].steps || q->rewards < 0 ||
            q->rewards > 1 || (q->rewards != (q->status == 2 ? 1 : 0)) || (!q->status && q->step) ||
            (q->status && !mag_narrative_def.quests[i].defined) ||
            (q->status == 2 && (q->rewards != 1 || q->step != mag_narrative_def.quests[i].steps)))
            return false;
    }
    for (int i = 0; i < MN_CHOICES; ++i)
        if (state->used[i] > 1 || (i >= mag_narrative_def.choices_count && state->used[i])) return false;
    for (int i = 0; i < MN_LOG; ++i)
        if (!memchr(state->log[i].event, 0, sizeof(state->log[i].event)) || state->log[i].kind < 0 ||
            state->log[i].kind > MN_COUNT || state->log[i].id < 0 || state->log[i].id > MnLastId(state->log[i].kind) ||
            state->log[i].tick < 0)
            return false;
    return true;
}
