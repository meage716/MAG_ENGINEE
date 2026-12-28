// Film seridi (Asama 20.4). Bir dalin anlati anlari (secimler) kayitli girdilerden okunur; simulasyon gerekmez.
// Ana gitmek: snapshot + arka planda yeniden yurutme (ReplaySeek). Secimi degistirmek: o anda adli yeni dal acilir,
// farkli secim uygulanir, eski dalin sonraki girdileri arka planda yeniden yurutulur. Eski gelecekteki bir secim artik
// gecersizse yurutme orada durur ve nedeni gercek kural calistiricisindan (ChoiceWhy) yazilir. Dallar adim adim
// karsilastirilir: ilk farkli girdi ve ilk farkli durum (kayittaki iz ozeti). Her aciklamanin kaynagi (diyalog/secim/satir) tutulur.
#include <stdarg.h>
enum { MAG_STORY_MOMENTS = 256, MAG_STORY_BUDGET = 60 };
typedef struct {
    int phase, origin, branch, moment;
    bool retake;
    i64 step;
    uint64_t stable, old_stable, *nodes;
    size_t count, position;
    char name[64];
} MagStoryOp;
static MagStoryOp mag_story_op;
static int MagStoryPhase(void) {
    return mag_story_op.phase;
}
static MagStoryMoment mag_story_moments[MAG_STORY_MOMENTS];
static int mag_story_moment_count, mag_story_list_branch = -1;
static char mag_story_text[4096];
static MagStoryMoment mag_story_source;
static int MagStoryChoice(uint64_t stable) {
    if (!mag_narrative.enabled || !stable) return -1;
    for (int i = 0; i < mag_narrative_def.choices_count; ++i)
        if (mag_narrative_def.choices[i].stable == stable && !mag_narrative_def.choices[i].alt) return i;
    return -1;
}
static void MagStoryFill(MagStoryMoment* m, i64 step, uint64_t stable) {
    memset(m, 0, sizeof(*m));
    m->step = step;
    int c = MagStoryChoice(stable);
    if (c < 0) {
        strcpy_s(m->choice, sizeof(m->choice), "?");
        strcpy_s(m->text, sizeof(m->text), "(anlatı tanımı yüklü değil ya da seçim silinmiş)");
        return;
    }
    const MnChoice* choice = &mag_narrative_def.choices[c];
    const MnNode* node = &mag_narrative_def.nodes[choice->node];
    const MnDialogue* d = &mag_narrative_def.dialogues[node->dialogue];
    strcpy_s(m->dialogue, sizeof(m->dialogue), d->key);
    strcpy_s(m->node, sizeof(m->node), node->key);
    strcpy_s(m->choice, sizeof(m->choice), choice->key);
    strcpy_s(m->text, sizeof(m->text), choice->text);
    m->line = choice->line;
    int asset = MagFindContent(d->key);
    if (asset >= 0) strcpy_s(m->file, sizeof(m->file), mag_project.entries[asset].file);
}
// Dalin dugumleri derinlige gore (0..bas). Capa kayitlari ayni derinligi yeniden yazar; zincir en sonuncuyu tutar.
static uint64_t* MagStoryChain(int index, size_t* length) {
    *length = 0;
    uint64_t head = mag_history.branches[index].head;
    if (!head) return NULL;
    size_t depth = (size_t)mag_history.index[head - 1].depth;
    uint64_t* chain = calloc(depth + 1, sizeof(uint64_t));
    if (!chain) return NULL;
    for (uint64_t node = head; node; node = mag_history.index[node - 1].parent) {
        size_t d = (size_t)mag_history.index[node - 1].depth;
        if (d <= depth && !chain[d]) chain[d] = node;
    }
    *length = depth + 1;
    return chain;
}
static bool MagStoryRecord(uint64_t node, MagHistoryRecord* r) {
    u8* snapshot = NULL;
    bool ok = MagHistoryRead(&mag_history, node, r, &snapshot);
    free(snapshot);
    return ok;
}
static bool MagStoryIdle(void) {
    return mag_history.file && !SaveBusy() && !mag_story_op.phase && !mag_input;
}
int StoryMoments(int branch) {
    mag_story_moment_count = 0;
    mag_story_list_branch = -1;
    if (!MagStoryIdle()) return -1;
    int index = branch <= 0 ? mag_history.branch : MagBranchIndex(branch);
    if (index < 0) return -1;
    size_t n;
    uint64_t* chain = MagStoryChain(index, &n);
    if (!chain) return -1;
    for (size_t d = 1; d < n && mag_story_moment_count < MAG_STORY_MOMENTS; ++d) {
        MagHistoryRecord r;
        if (!chain[d] || !MagStoryRecord(chain[d], &r)) {
            free(chain);
            return -1;
        }
        if (r.input.story_choice) MagStoryFill(&mag_story_moments[mag_story_moment_count++], (i64)d, r.input.story_choice);
    }
    free(chain);
    mag_story_list_branch = index;
    return mag_story_moment_count;
}
bool StoryMomentAt(int index, MagStoryMoment* out) {
    if (index < 0 || index >= mag_story_moment_count || !out) return false;
    *out = mag_story_moments[index];
    return true;
}
bool StoryBusy(void) {
    return mag_story_op.phase != 0;
}
const char* StoryText(void) {
    return mag_story_text;
}
bool StorySource(MagStoryMoment* out) {
    if (!out || !mag_story_source.dialogue[0]) return false;
    *out = mag_story_source;
    return true;
}
static void MagStoryFinish(void) {
    free(mag_story_op.nodes);
    memset(&mag_story_op, 0, sizeof(mag_story_op));
    mag_story_stepping = false;
}
static bool MagStoryFail(const char* text) {
    strcpy_s(mag_story_text, sizeof(mag_story_text), text);
    MagStoryFinish();
    return false;
}
static bool MagStoryBegin(int index, bool retake) {
    if (!MagStoryIdle()) return MagStoryFail("Film şeridi meşgul ya da geçmiş kaydı kapalı.");
    if (index < 0 || index >= mag_story_moment_count || mag_story_list_branch != mag_history.branch)
        return MagStoryFail("An seçilemedi: listeyi etkin dal için yenileyin (StoryMoments).");
    MagStoryOp* op = &mag_story_op;
    memset(op, 0, sizeof(*op));
    op->moment = index;
    op->retake = retake;
    op->origin = mag_history.branch;
    op->step = mag_story_moments[index].step;
    return true;
}
bool StorySeek(int index) {
    if (!MagStoryBegin(index, false)) return false;
    if (!ReplaySeek(mag_story_op.step - 1)) return MagStoryFail(MagSaveError()[0] ? MagSaveError() : "Ana gidilemedi.");
    mag_story_op.phase = 1;
    mag_story_text[0] = 0;
    return true;
}
bool StoryRetake(int index, const char* choice, const char* name) {
    if (!choice || !MagStoryBegin(index, true)) return false;
    MagStoryOp* op = &mag_story_op;
    const MagStoryMoment* m = &mag_story_moments[index];
    int dialogue = -1;
    for (int i = 0; i < MN_DIALOGUES; ++i)
        if (mag_narrative_def.dialogues[i].defined && !strcmp(mag_narrative_def.dialogues[i].key, m->dialogue)) dialogue = i;
    int target = dialogue >= 0 ? MnChoiceIndex(&mag_narrative_def, dialogue, choice) : -1;
    if (target < 0 || strcmp(mag_narrative_def.nodes[mag_narrative_def.choices[target].node].key, m->node))
        return MagStoryFail("Bu anda böyle bir seçenek yok (aynı düğümün seçeneği olmalı).");
    if (!strcmp(choice, m->choice)) return MagStoryFail("Aynı seçim: farklı bir seçenek seçin.");
    if (!name || !MagBranchName(name, -1)) return MagStoryFail("Dal adı geçersiz ya da kullanılıyor.");
    size_t n;
    uint64_t* chain = MagStoryChain(op->origin, &n);
    if (!chain) return MagStoryFail("Dal zinciri okunamadı.");
    op->count = n - (size_t)op->step;
    op->nodes = malloc(op->count * sizeof(uint64_t));
    if (!op->nodes) {
        free(chain);
        return MagStoryFail("Bellek yetmedi.");
    }
    memcpy(op->nodes, chain + op->step, op->count * sizeof(uint64_t));
    free(chain);
    op->stable = mag_narrative_def.choices[target].stable;
    strcpy_s(op->name, sizeof(op->name), name);
    MagHistoryRecord r;
    if (!MagStoryRecord(op->nodes[0], &r)) return MagStoryFail("Kayıt okunamadı.");
    op->old_stable = r.input.story_choice;
    if (!ReplaySeek(op->step - 1)) return MagStoryFail(MagSaveError()[0] ? MagSaveError() : "Ana gidilemedi.");
    op->phase = 1;
    mag_story_text[0] = 0;
    return true;
}
static void MagStoryAppend(const char* format, ...) {
    size_t at = strlen(mag_story_text);
    if (at + 1 >= sizeof(mag_story_text)) return;
    va_list args;
    va_start(args, format);
    vsnprintf(mag_story_text + at, sizeof(mag_story_text) - at, format, args);
    va_end(args);
}
static void MagStorySetSource(int choice) {
    memset(&mag_story_source, 0, sizeof(mag_story_source));
    if (choice < 0) return;
    MagStoryFill(&mag_story_source, mag_story_op.step, mag_narrative_def.choices[choice].stable);
}
// Andaki secenekler: gercek degerlendirici (ChoiceWhy) ile.
static void MagStoryExplainMoment(void) {
    const MagStoryMoment* m = &mag_story_moments[mag_story_op.moment];
    snprintf(mag_story_text, sizeof(mag_story_text), "Adım %lld öncesi / %s / düğüm %s / seçilen: %s (%s)\n", (long long)m->step,
             m->dialogue, m->node, m->choice, m->text);
    if (!TalkActive()) {
        MagStoryAppend("Bu anda konuşma açık değil.");
        return;
    }
    for (int i = 0; i < ChoiceCount(); ++i) {
        const char* key = ChoiceAt(i);
        MagStoryAppend("- %s: %s\n  %s\n", key, ChoiceAvailable(key) ? "seçilebilir" : "kilitli", ChoiceWhy(key));
    }
    for (int i = 0; i < mag_narrative_def.choices_count; ++i)
        if (!strcmp(mag_narrative_def.choices[i].key, m->choice) &&
            !strcmp(mag_narrative_def.nodes[mag_narrative_def.choices[i].node].key, m->node))
            MagStorySetSource(i);
}
static const char* MagStoryEffects(int choice, char* out, size_t cap) {
    static const char* names[] = {"flag", "set", "add", "give", "take", "start", "advance", "fail", "after"};
    out[0] = 0;
    if (choice < 0) return out;
    const MnChoice* c = &mag_narrative_def.choices[choice];
    size_t at = 0;
    for (int e = 0; e < c->effects && at + 48 < cap; ++e) {
        const MnEffect* f = &c->effect[e];
        int n = f->kind == MN_AFTER
                    ? snprintf(out + at, cap - at, "%s%s %s %lld", e ? ", " : "", names[f->kind], f->event, (long long)f->amount)
                    : snprintf(out + at, cap - at, "%s%s %d %lld", e ? ", " : "", names[f->kind], f->id, (long long)f->amount);
        if (n > 0) at += (size_t)n;
    }
    if (!c->effects) strcpy_s(out, cap, "etki yok");
    return out;
}
static void MagStoryService(void) {
    MagStoryOp* op = &mag_story_op;
    if (!op->phase || SaveBusy()) return;
    if (op->phase == 1) {
        if (MagSaveError()[0]) {
            MagStoryFail(MagSaveError());
            return;
        }
        if (!op->retake) {
            MagStoryExplainMoment();
            MagStoryFinish();
            return;
        }
        op->phase = 2;
    }
    if (op->phase == 2) {
        int target = MagStoryChoice(op->stable), old = MagStoryChoice(op->old_stable);
        const char* key = mag_narrative_def.choices[target].key;
        if (!TalkActive() || MnCurrentChoice(key) < 0) {
            MagStoryFail("Bu anda konuşma o düğümde değil; seçim değiştirilemez.");
            return;
        }
        if (!ChoiceAvailable(key)) {
            snprintf(mag_story_text, sizeof(mag_story_text), "'%s' bu anda seçilemez. Neden (kural çalıştırıcısı):\n%s", key,
                     ChoiceWhy(key));
            MagStorySetSource(target);
            MagStoryFinish();
            return;
        }
        char reason[128];
        snprintf(reason, sizeof(reason), "Film şeridi: adım %lld %.40s yerine %.40s", (long long)op->step,
                 old >= 0 ? mag_narrative_def.choices[old].key : "?", key);
        int id = MagBranchCreate(op->name, reason, true);
        if (id < 0) {
            MagStoryFail(MagSaveError()[0] ? MagSaveError() : "Dal açılamadı.");
            return;
        }
        op->branch = id - 1;
        MagHistoryRecord r;
        GameInput input;
        if (!MagStoryRecord(op->nodes[0], &r) || !MagUnpackInput(&r.input, &input)) {
            MagStoryFail("Kayıt okunamadı.");
            return;
        }
        input.story_choice = op->stable;
        input.story_tagged = 1;
        mag_story_stepping = true;
        bool ok = Engine_Step(&input);
        mag_story_stepping = false;
        if (!ok) {
            MagStoryFail("Seçim adımı yürütülemedi.");
            return;
        }
        snprintf(mag_story_text, sizeof(mag_story_text), "Yeni dal '%s': adım %lld '%s' yerine '%s' seçildi.\n", op->name,
                 (long long)op->step, old >= 0 ? mag_narrative_def.choices[old].key : "?", key);
        op->position = 1;
        op->phase = 3;
    }
    if (op->phase == 3) {
        for (int budget = 0; budget < MAG_STORY_BUDGET && op->position < op->count; ++budget, ++op->position) {
            MagHistoryRecord r;
            GameInput input;
            if (!MagStoryRecord(op->nodes[op->position], &r) || !MagUnpackInput(&r.input, &input)) {
                MagStoryAppend("Eski kayıt okunamadı; yürütme durdu.");
                MagStoryFinish();
                return;
            }
            int later = MagStoryChoice(input.story_choice);
            if (input.story_choice &&
                (later < 0 || !TalkActive() || mag_narrative_def.choices[later].node != mag_narrative.node ||
                 !ChoiceAvailable(mag_narrative_def.choices[later].key))) {
                i64 at = op->step + (i64)op->position;
                const char* k = later >= 0 ? mag_narrative_def.choices[later].key : "?";
                MagStoryAppend("Eski gelecek adım %lld'de ayrıldı: eski dalda seçilen '%s' bu dalda ", (long long)at, k);
                if (later < 0)
                    MagStoryAppend("tanımlı değil.");
                else if (!TalkActive() || mag_narrative_def.choices[later].node != mag_narrative.node)
                    MagStoryAppend("sunulmuyor: konuşma %s.", TalkActive() ? TalkNode() : "kapalı");
                else
                    MagStoryAppend("kilitli. Neden (kural calistiricisi):\n%s", ChoiceWhy(k));
                op->step = at;
                MagStorySetSource(later);
                MagStoryFinish();
                return;
            }
            mag_story_stepping = true;
            bool ok = Engine_Step(&input);
            mag_story_stepping = false;
            if (!ok) {
                MagStoryAppend("Adım %lld yürütülemedi; dal burada biter.", (long long)(op->step + (i64)op->position));
                MagStoryFinish();
                return;
            }
        }
        if (op->position < op->count) return; // sonraki karede devam: arka planda
        MagStoryAppend("Eski dalın kalan %zu adımı yeni dalda yeniden yürütüldü.", op->count - 1);
        MagStorySetSource(MagStoryChoice(op->stable));
        MagStoryFinish();
    }
}
// Iki dal: ortak gecmisten sonra ilk farkli girdi ve ilk farkli durum (her adimin kayitli iz ozeti).
int StoryCompare(int a, int b) {
    mag_story_text[0] = 0;
    int ia = MagBranchIndex(a), ib = MagBranchIndex(b);
    if (!MagStoryIdle() || ia < 0 || ib < 0) {
        strcpy_s(mag_story_text, sizeof(mag_story_text), "Karşılaştırma için iki geçerli dal seçin.");
        return -2;
    }
    size_t na, nb;
    uint64_t* ca = MagStoryChain(ia, &na);
    uint64_t* cb = MagStoryChain(ib, &nb);
    if (!ca || !cb) {
        free(ca);
        free(cb);
        strcpy_s(mag_story_text, sizeof(mag_story_text), "Dal zinciri okunamadı.");
        return -2;
    }
    size_t common = na < nb ? na : nb, d = 0;
    while (d < common && ca[d] == cb[d]) ++d;
    i64 input_step = -1, state_step = -1;
    MagHistoryRecord ra = {0}, rb = {0}, da = {0}, db = {0};
    for (; d < common && (input_step < 0 || state_step < 0); ++d) {
        if (!MagStoryRecord(ca[d], &ra) || !MagStoryRecord(cb[d], &rb)) {
            free(ca);
            free(cb);
            strcpy_s(mag_story_text, sizeof(mag_story_text), "Kayıt okunamadı.");
            return -2;
        }
        MagDiskInput ia2 = ra.input, ib2 = rb.input;
        ia2.trace = ib2.trace = 0;
        if (input_step < 0 && memcmp(&ia2, &ib2, sizeof(ia2))) {
            input_step = (i64)d;
            da = ra;
            db = rb;
        }
        if (state_step < 0 && ra.input.trace != rb.input.trace) state_step = (i64)d;
    }
    free(ca);
    free(cb);
    const char* an = mag_history.branches[ia].name;
    const char* bn = mag_history.branches[ib].name;
    if (state_step < 0 && input_step < 0) {
        if (na == nb)
            snprintf(mag_story_text, sizeof(mag_story_text), "'%s' ve '%s' aynı: %zu adım.", an, bn, na - 1);
        else
            snprintf(mag_story_text, sizeof(mag_story_text), "Ortak %zu adım aynı; '%s' %zu, '%s' %zu adım.", common - 1, an,
                     na - 1, bn, nb - 1);
        return -1;
    }
    snprintf(mag_story_text, sizeof(mag_story_text),
             "A '%s' / B '%s'\nİlk farklı durum: adım %lld. İlk farklı girdi: adım %lld.\n", an, bn, (long long)state_step,
             (long long)input_step);
    if (input_step >= 0 && (da.input.story_choice || db.input.story_choice)) {
        int ca2 = MagStoryChoice(da.input.story_choice), cb2 = MagStoryChoice(db.input.story_choice);
        char ea[256], eb[256];
        MagStoryAppend("Seçim: A '%s' (%s) / B '%s' (%s)\n", ca2 >= 0 ? mag_narrative_def.choices[ca2].key : "-",
                       MagStoryEffects(ca2, ea, sizeof(ea)), cb2 >= 0 ? mag_narrative_def.choices[cb2].key : "-",
                       MagStoryEffects(cb2, eb, sizeof(eb)));
        memset(&mag_story_source, 0, sizeof(mag_story_source));
        int src = cb2 >= 0 ? cb2 : ca2;
        if (src >= 0) MagStoryFill(&mag_story_source, input_step, mag_narrative_def.choices[src].stable);
    } else if (input_step >= 0)
        MagStoryAppend("Fark oyuncu girdisinde (seçim değil).\n");
    MagStoryAppend("Neden: %s / %s", mag_history.branches[ia].reason, mag_history.branches[ib].reason);
    return (int)(state_step >= 0 ? state_step : input_step);
}
