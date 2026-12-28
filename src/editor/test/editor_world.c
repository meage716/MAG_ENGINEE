// Dunya durumu ve neden (Eksikler 14, 28.7): onizlemede oynanan oyunun olaylari ve degisen her degeri (oda, can, bayrak, sayi,
// esya, gorev, stat) nedeniyle birlikte yazilir: hangi olay, hangi konusma secenegi, hangi betik satiri. Bayrak, sayi, esya ve
// gorev yazildigi anda yakalanir (narrative.c mag_change_hook); gerisi adimin sonunda oncekiyle karsilastirilir. Yalniz
// onizlemenin canli adimlari yazilir; geri sarilinca o andan sonraki satirlar bir sonraki canli adimda silinir. Oyunun
// durumuna dokunmaz.
enum { ED_W_EVENT, ED_W_ROOM, ED_W_HEALTH, ED_W_FLAG, ED_W_VALUE, ED_W_ITEM, ED_W_QUEST, ED_W_QSTEP, ED_W_STAT, ED_W_KINDS };
enum { ED_WORLD_ROWS = 4096 };
typedef struct {
    i64 step, before, after;
    int kind, id, asset, line; // asset/line: nedenin yeri (-1 yok)
    bool manual; // editorden elle degisti
    char cause[116];
} EdWorldRow;
static struct {
    EdWorldRow row[ED_WORLD_ROWS];
    int count;
    unsigned serial;
    bool on, ready;
    i64 last, at; // at: surmekte olan adimin basi
    int room, health, event_object, event_kind;
    char event[64]; // adimda calisan son olay: "sandik kullanılınca"
    bool flag[MAG_GAME_VALUE_LIMIT];
    i64 value[MAG_GAME_VALUE_LIMIT];
    int item[MAG_ITEM_MAX_KINDS], quest[MN_QUESTS], step[MN_QUESTS];
    f32 stat[MAG_STAT_LIMIT];
} ed_world_now;
static const char* const ed_world_kinds[ED_W_KINDS] = {"Olay", "Oda", "Can", "Bayrak", "Sayı", "Eşya", "Görev", "Görev adımı", "Stat"};
static const char* EdWorldObject(int handle) {
    if (handle == PLAYER) return "Oyuncu";
    for (int k = 0; k < mag_layout_count; ++k)
        if (mag_layout_handles[k] == handle) return mag_layout_names[k];
    return "bir nesne";
}
static const char* EdWorldEventName(int kind) {
    static const char* const names[] = {"kullanılınca", "girince", "çıkınca", "varınca", "hasar alınca", "ölünce", "bitince", "adım atınca", "başaramayınca", "vazgeçince", "vuruşu isabet edince", "teslim olunca"};
    return kind >= 0 && kind < (int)(sizeof(names) / sizeof(names[0])) ? names[kind] : "olayı";
}
static int EdWorldEntry(int type, int ordinal) { // oyundaki numaradan icerik
    for (int a = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == type && ordinal-- == 0) return a;
    return -1;
}
static const char* EdWorldEntryName(int type, int ordinal) {
    const int a = EdWorldEntry(type, ordinal);
    const char* dot = a >= 0 ? strchr(ed.project.entries[a].id, '.') : NULL;
    return dot ? dot + 1 : "?";
}
static const char* EdWorldName(int kind, int id) { // satirin adi
    if (kind == ED_W_ROOM) return "Oda";
    if (kind == ED_W_HEALTH) return "Can";
    if (kind == ED_W_FLAG) return id >= 0 && id < mag_project.flag_count ? mag_project.flags[id] : "?";
    if (kind == ED_W_VALUE) return id >= 0 && id < mag_project.value_count ? mag_project.values[id] : "?";
    if (kind == ED_W_ITEM) return EdWorldEntryName(MAG_CONTENT_ITEM, id);
    if (kind == ED_W_STAT) return id >= 0 && id < mag_project.stat_count ? mag_project.stats[id].name : "?";
    if ((kind == ED_W_QUEST || kind == ED_W_QSTEP) && id >= 0 && id < MN_QUESTS && mag_narrative_def.quests[id].defined)
        return mag_narrative_def.quests[id].title[0] ? mag_narrative_def.quests[id].title : mag_narrative_def.quests[id].key;
    return "?";
}
static void EdWorldValueText(int kind, i64 v, char* out, size_t cap) {
    if (kind == ED_W_FLAG) strcpy_s(out, cap, v ? "açık" : "kapalı");
    else if (kind == ED_W_ROOM) snprintf(out, cap, "%.40s", v <= MAG_ROOM_BASE && v > MAG_ROOM_BASE - MAG_CONTENT_LIMIT ? EdWorldEntryName(MAG_CONTENT_ROOM, (int)(MAG_ROOM_BASE - v)) : "kodla kurulan oda");
    else if (kind == ED_W_QUEST) strcpy_s(out, cap, v == 1 ? "sürüyor" : v == 2 ? "bitti" : v == 3 ? "başarısız" : "başlamadı");
    else if (kind == ED_W_STAT) snprintf(out, cap, "%.4g", (double)v / 1000.0);
    else snprintf(out, cap, "%lld", (long long)v);
}
static EdWorldRow* EdWorldPush(int kind, int id, i64 before, i64 after) {
    if (ed_world_now.count == ED_WORLD_ROWS) { // eskiler gider
        memmove(&ed_world_now.row[0], &ed_world_now.row[ED_WORLD_ROWS / 4], (size_t)(ED_WORLD_ROWS - ED_WORLD_ROWS / 4) * sizeof(ed_world_now.row[0]));
        ed_world_now.count -= ED_WORLD_ROWS / 4;
    }
    EdWorldRow* r = &ed_world_now.row[ed_world_now.count++];
    memset(r, 0, sizeof(*r));
    r->step = ed_world_now.on ? ed_world_now.at : ReplayStep(), r->kind = kind, r->id = id, r->before = before, r->after = after, r->asset = -1;
    ++ed_world_now.serial;
    return r;
}
// Su an kim yaziyor: betik satiri, konusma secenegi, gorev odulu, sinematik, olay; hicbiri degilse motorun kendisi.
static void EdWorldCause(EdWorldRow* r) {
    const char* context = mag_narrative_context;
    if (!strncmp(context, "script/", 7)) {
        const char* file = MagScriptLineFile(mag_narrative_source_line);
        r->line = mag_narrative_source_line % ML_LINE_FILE;
        r->asset = EdFindAsset(file);
        const char* shown = file[0] == '@' && strchr(file, '.') ? strchr(file, '.') + 1 : file; // @script.main -> main
        snprintf(r->cause, sizeof(r->cause), "%s%s%.40s (%.24s:%d)", ed_world_now.event, ed_world_now.event[0] ? " → " : "", context + 7, shown, r->line);
        return;
    }
    if (!strncmp(context, "quest/", 6)) {
        snprintf(r->cause, sizeof(r->cause), "Görev ödülü: %.*s", (int)strcspn(context + 6, "/"), context + 6);
        return;
    }
    if (mag_cinema.asset > 0 && !context[0]) {
        r->asset = mag_cinema.asset - 1;
        snprintf(r->cause, sizeof(r->cause), "Sinematik: %.60s", r->asset < ed.project.count ? ed.project.entries[r->asset].id : "?");
        return;
    }
    if (context[0] && mag_narrative.dialogue >= 0) {
        const MnDialogue* d = &mag_narrative_def.dialogues[mag_narrative.dialogue];
        const char* slash = strrchr(context, '/');
        const char* key = slash ? slash + 1 : "";
        const char* words = "";
        for (int i = d->first_choice; i < d->first_choice + d->choice_count; ++i)
            if (!strcmp(mag_narrative_def.choices[i].key, key)) words = mag_narrative_def.choices[i].text;
        char first[64];
        EdStoryOneLine(words, first, sizeof(first));
        char reference[72];
        snprintf(reference, sizeof(reference), "@%s", d->key);
        r->asset = EdFindAsset(reference), r->line = mag_narrative_source_line;
        const char* name = r->asset >= 0 && strchr(ed.project.entries[r->asset].id, '.') ? strchr(ed.project.entries[r->asset].id, '.') + 1 : d->key;
        if (first[0]) snprintf(r->cause, sizeof(r->cause), "Konuşma %.30s: '%s'", name, first);
        else snprintf(r->cause, sizeof(r->cause), "Konuşma %.30s: %.40s kartı", name, key);
        return;
    }
    snprintf(r->cause, sizeof(r->cause), "%s", ed_world_now.event[0] ? ed_world_now.event : ed.entry == ED_ENTRY_C ? "Oyunun C kodu" : "Oyunun kendisi");
}
static void EdWorldChanged(int kind, int id, i64 before, i64 after) { // narrative.c MagNarrativeObserve
    if (!ed_world_now.on || before == after || id < 0) return;
    static const int kinds[] = {ED_W_FLAG, ED_W_VALUE, ED_W_ITEM, ED_W_QUEST, ED_W_QSTEP};
    if (kind < 0 || kind >= (int)(sizeof(kinds) / sizeof(kinds[0]))) return;
    const int as = kinds[kind];
    if (as == ED_W_FLAG && id < MAG_GAME_VALUE_LIMIT) ed_world_now.flag[id] = after != 0;
    if (as == ED_W_VALUE && id < MAG_GAME_VALUE_LIMIT) ed_world_now.value[id] = after;
    if (as == ED_W_ITEM && id < MAG_ITEM_MAX_KINDS) ed_world_now.item[id] = (int)after;
    if (as == ED_W_QUEST && id < MN_QUESTS) ed_world_now.quest[id] = (int)after;
    if (as == ED_W_QSTEP && id < MN_QUESTS) ed_world_now.step[id] = (int)after;
    EdWorldCause(EdWorldPush(as, id, before, after));
}
static void (*ed_world_event_next)(int object, int kind); // botun kapsama kancasi (varsa) da calissin
static void EdWorldEvent(int object, int kind) { // v2.c mag_event_hook
    if (ed_world_event_next) ed_world_event_next(object, kind);
    if (!ed_world_now.on) return;
    snprintf(ed_world_now.event, sizeof(ed_world_now.event), "%.40s %s", EdWorldObject(object), EdWorldEventName(kind));
    ed_world_now.event_object = object, ed_world_now.event_kind = kind;
    if (kind == ON_FOOTSTEP) return; // her adimda yazilmaz
    EdWorldRow* r = EdWorldPush(ED_W_EVENT, kind, 0, object);
    strcpy_s(r->cause, sizeof(r->cause), ed_world_now.event);
}
// Karsilastirma: note yoksa yalniz golge yenilenir (baslangic, geri sarma).
static void EdWorldDiff(const char* note) {
    if (!mag_started) return;
#define ED_WORLD_CHECK(kind, id, was, now)                                    \
    do {                                                                      \
        const i64 a_ = (i64)(was), b_ = (i64)(now);                           \
        if (a_ != b_ && note) {                                               \
            EdWorldRow* r_ = EdWorldPush(kind, id, a_, b_);                   \
            if (note[0]) strcpy_s(r_->cause, sizeof(r_->cause), note), r_->manual = true; \
            else EdWorldCause(r_);                                            \
        }                                                                     \
    } while (0)
    ED_WORLD_CHECK(ED_W_ROOM, 0, ed_world_now.room, Here());
    ed_world_now.room = Here();
    ED_WORLD_CHECK(ED_W_HEALTH, 0, ed_world_now.health, MagHealth());
    ed_world_now.health = MagHealth();
    for (int i = 0; i < mag_project.flag_count; ++i) {
        ED_WORLD_CHECK(ED_W_FLAG, i, ed_world_now.flag[i], MagFlag(i));
        ed_world_now.flag[i] = MagFlag(i);
    }
    for (int i = 0; i < mag_project.value_count; ++i) {
        ED_WORLD_CHECK(ED_W_VALUE, i, ed_world_now.value[i], MagValue(i));
        ed_world_now.value[i] = MagValue(i);
    }
    for (int i = 0; i < MAG_ITEM_LIMIT && i < MAG_ITEM_MAX_KINDS; ++i) {
        const int n = mag_items[i].defined ? ItemCount(i) : 0;
        ED_WORLD_CHECK(ED_W_ITEM, i, ed_world_now.item[i], n);
        ed_world_now.item[i] = n;
    }
    for (int i = 0; i < MN_QUESTS; ++i) {
        const int status = Quest(i) < 0 ? 0 : Quest(i), step = QuestStep(i) < 0 ? 0 : QuestStep(i);
        ED_WORLD_CHECK(ED_W_QUEST, i, ed_world_now.quest[i], status);
        ED_WORLD_CHECK(ED_W_QSTEP, i, ed_world_now.step[i], step);
        ed_world_now.quest[i] = status, ed_world_now.step[i] = step;
    }
    for (int i = 0; i < mag_project.stat_count; ++i) {
        const f32 v = Stat(PLAYER, MAG_STAT_BASE + i);
        ED_WORLD_CHECK(ED_W_STAT, i, roundf(ed_world_now.stat[i] * 1000.0f), roundf(v * 1000.0f));
        ed_world_now.stat[i] = v;
    }
#undef ED_WORLD_CHECK
}
static void EdWorldStart(void) { // onizleme basladi: temiz kayit
    ed_world_now.count = 0;
    ed_world_now.on = false, ed_world_now.ready = true;
    ed_world_now.event[0] = 0;
    ++ed_world_now.serial;
    EdWorldDiff(NULL);
    ed_world_now.last = ReplayStep();
}
static void EdWorldBegin(void) { // canli adimdan once
    if (!ed_world_now.ready) return;
    const i64 now = ReplayStep();
    if (now != ed_world_now.last) { // geri sarildi: gelecekteki satirlar gider
        const int before = ed_world_now.count;
        while (ed_world_now.count && ed_world_now.row[ed_world_now.count - 1].step >= now) --ed_world_now.count;
        ed_world_now.serial += before != ed_world_now.count;
        EdWorldDiff(NULL);
    } else
        EdWorldDiff("Elle değiştirildi (editörden)"); // degerler panelinden
    ed_world_now.event[0] = 0;
    ed_world_now.on = true, ed_world_now.at = now;
    mag_change_hook = EdWorldChanged;
    if (mag_event_hook != EdWorldEvent) ed_world_event_next = mag_event_hook, mag_event_hook = EdWorldEvent;
}
static void EdWorldEnd(void) { // canli adimdan sonra
    if (!ed_world_now.on) return;
    mag_change_hook = NULL;
    if (mag_event_hook == EdWorldEvent) mag_event_hook = ed_world_event_next;
    ed_world_event_next = NULL;
    EdWorldDiff("");
    ed_world_now.on = false;
    ed_world_now.last = ReplayStep();
}
static bool EdWorldFuture(const EdWorldRow* r) { // geri sarildi: bu satir henuz olmadi
    const i64 now = ReplayStep();
    return r->step > now || (r->step == now && !r->manual);
}
static int EdWorldLast(int kind, int id) { // o degerin su ana kadarki son degisikligi (satir sirasi; -1 hic)
    for (int i = ed_world_now.count - 1; i >= 0; --i)
        if (ed_world_now.row[i].kind == kind && ed_world_now.row[i].id == id && !EdWorldFuture(&ed_world_now.row[i])) return i;
    return -1;
}
