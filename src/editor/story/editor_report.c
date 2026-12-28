// Onizleme raporu (Eksikler 12, 28.2): canli onizlemede gecilen dugumler, verilen kararlar ve degisen bayrak, deger, esya, gorev.
// Kaynak iki yerdir: anlatimin izi (narrative.c mag_talk_hook: dugum, secim, akilli cevap, kosul dali) ve her oyun adimindan
// sonra oncekiyle karsilastirma. Yalniz onizlemenin kendi adimlari yazilir (preview.c EdReportBegin/End); geri sarinca o andan
// sonraki satirlar bir sonraki canli adimda silinir. Oyunun durumuna dokunmaz.
enum { ED_REP_START, ED_REP_NODE, ED_REP_CHOICE, ED_REP_ALT, ED_REP_BRANCH, ED_REP_FLAG, ED_REP_VALUE, ED_REP_ITEM, ED_REP_QUEST, ED_REP_ROOM, ED_REP_KINDS };
enum { ED_REPORT_ROWS = 2048 };
typedef struct {
    i64 step;
    int kind;
    char asset[72], key[48], text[200]; // asset: dosya; key: dugum (ED_REP_NODE..BRANCH), ad (bayrak ...)
    int from, to;
} EdReportRow;
static struct {
    EdReportRow row[ED_REPORT_ROWS];
    int count, dropped;
    unsigned serial; // satir eklendi/silindi: ekran sona kayar
    bool on, base;
    i64 last;
    int room;
    int flag_id[MAG_GAME_VALUE_LIMIT], value_id[MAG_GAME_VALUE_LIMIT];
    i64 flag[MAG_GAME_VALUE_LIMIT], value[MAG_GAME_VALUE_LIMIT], flag0[MAG_GAME_VALUE_LIMIT], value0[MAG_GAME_VALUE_LIMIT];
    int item[MAG_ITEM_MAX_KINDS], item0[MAG_ITEM_MAX_KINDS], items;
    int quest[MN_QUESTS], quest0[MN_QUESTS]; // durum * 1000 + adim
} ed_report;
static EdReportRow* EdReportPush(int kind, const char* asset, const char* key, const char* text) {
    if (ed_report.count == ED_REPORT_ROWS) { // eskiler gider
        memmove(&ed_report.row[0], &ed_report.row[ED_REPORT_ROWS / 4], (size_t)(ED_REPORT_ROWS - ED_REPORT_ROWS / 4) * sizeof(ed_report.row[0]));
        ed_report.count -= ED_REPORT_ROWS / 4, ed_report.dropped += ED_REPORT_ROWS / 4;
    }
    EdReportRow* r = &ed_report.row[ed_report.count++];
    memset(r, 0, sizeof(*r));
    r->step = ReplayStep(), r->kind = kind;
    strncpy_s(r->asset, sizeof(r->asset), asset ? asset : "", _TRUNCATE);
    strncpy_s(r->key, sizeof(r->key), key ? key : "", _TRUNCATE);
    EdStoryOneLine(text ? text : "", r->text, sizeof(r->text));
    ++ed_report.serial;
    return r;
}
static void EdReportHook(int kind, int index) { // narrative.c: 0 dugum, 1 secim, 2 akilli cevap, 3 kosul dali
    if (!ed_report.on) return;
    if (!kind) {
        const MnNode* n = &mag_narrative_def.nodes[index];
        const MnDialogue* d = &mag_narrative_def.dialogues[n->dialogue];
        char text[260];
        if (n->text[0]) snprintf(text, sizeof(text), "%s%s%.180s", n->character >= 0 || d->character >= 0 ? mag_narrative_def.characters[n->character >= 0 ? n->character : d->character].name : "",
                                 n->character >= 0 || d->character >= 0 ? ": " : "", n->text);
        else snprintf(text, sizeof(text), "(%s)", n->effects ? "değer / olay" : "koşul");
        (void)EdReportPush(ED_REP_NODE, d->key, n->key, text);
        return;
    }
    const MnChoice* c = &mag_narrative_def.choices[index];
    const MnNode* n = &mag_narrative_def.nodes[c->node];
    (void)EdReportPush(kind == 1 ? ED_REP_CHOICE : kind == 2 ? ED_REP_ALT : ED_REP_BRANCH, mag_narrative_def.dialogues[n->dialogue].key, n->key,
                       c->text[0] ? c->text : c->key);
}
static int EdReportQuest(int slot) {
    int status = Quest(slot);
    return status < 0 ? 0 : status * 1000 + QuestStep(slot);
}
static void EdReportRead(void) {
    for (int i = 0; i < ed.project.flag_count; ++i) ed_report.flag[i] = ed_report.flag_id[i] >= 0 ? (i64)Get(GAME, ed_report.flag_id[i]) : 0;
    for (int i = 0; i < ed.project.value_count; ++i) ed_report.value[i] = ed_report.value_id[i] >= 0 ? (i64)Get(GAME, ed_report.value_id[i]) : 0;
    for (int i = 0; i < ed_report.items; ++i) ed_report.item[i] = ItemCount(i);
    for (int i = 0; i < MN_QUESTS; ++i) ed_report.quest[i] = EdReportQuest(i);
    ed_report.room = Here();
}
// Onizleme basladi (oyunun hali kurulduktan sonra): temiz rapor. from: baslangicin adi (sahne ya da "Yeni oyun").
static void EdReportStart(const char* from) {
    ed_report.count = ed_report.dropped = 0;
    ed_report.on = false, ed_report.base = true;
    ed_report.last = ReplayStep();
    ++ed_report.serial;
    mag_talk_hook = EdReportHook;
    ed_report.items = 0;
    for (int a = 0; a < ed.project.count; ++a) ed_report.items += ed.project.entries[a].type == MAG_CONTENT_ITEM;
    if (ed_report.items > MAG_ITEM_MAX_KINDS) ed_report.items = MAG_ITEM_MAX_KINDS;
    for (int i = 0; i < ed.project.flag_count; ++i) ed_report.flag_id[i] = MagGameValueId(ed.project.flags[i]);
    for (int i = 0; i < ed.project.value_count; ++i) ed_report.value_id[i] = MagGameValueId(ed.project.values[i]);
    EdReportRead();
    memcpy(ed_report.flag0, ed_report.flag, sizeof(ed_report.flag));
    memcpy(ed_report.value0, ed_report.value, sizeof(ed_report.value));
    memcpy(ed_report.item0, ed_report.item, sizeof(ed_report.item));
    memcpy(ed_report.quest0, ed_report.quest, sizeof(ed_report.quest));
    (void)EdReportPush(ED_REP_START, "", "", from ? from : "Yeni oyun");
}
static void EdReportBegin(void) { // canli adimdan once
    const i64 now = ReplayStep();
    if (now != ed_report.last) { // geri sarildi (ya da kare kare gecmiste gezildi): gelecekteki satirlar gider, karsilastirma yeniden baslar
        int before = ed_report.count;
        while (ed_report.count > 1 && ed_report.row[ed_report.count - 1].step > now) --ed_report.count;
        if (before != ed_report.count) ++ed_report.serial;
        EdReportRead();
    }
    ed_report.on = true;
}
static void EdReportChange(int kind, const char* key, i64 from, i64 to) {
    char text[200];
    if (kind == ED_REP_FLAG) snprintf(text, sizeof(text), "%s %s", key, to ? "açıldı" : "kapandı");
    else snprintf(text, sizeof(text), "%s: %lld → %lld", key, (long long)from, (long long)to);
    EdReportRow* r = EdReportPush(kind, "", key, text);
    r->from = (int)from, r->to = (int)to;
}
static const char* EdReportQuestText(int v, char* out, size_t cap) {
    const int status = v / 1000;
    if (status == 1) snprintf(out, cap, "adım %d", v % 1000);
    else snprintf(out, cap, "%s", !status ? "başlamadı" : status == 2 ? "bitti" : "başarısız");
    return out;
}
static const char* EdReportItem(int item) { // oyundaki numaradan esyanin adi
    for (int a = 0, k = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ITEM && k++ == item) return ed.project.entries[a].id + 5; // "item."
    return "?";
}
static void EdReportEnd(void) { // canli adimdan sonra: ne degisti
    ed_report.on = false;
    ed_report.last = ReplayStep();
    if (!mag_started) return;
    for (int i = 0; i < ed.project.flag_count; ++i) {
        i64 v = ed_report.flag_id[i] >= 0 ? (i64)Get(GAME, ed_report.flag_id[i]) : 0;
        if (v != ed_report.flag[i]) EdReportChange(ED_REP_FLAG, ed.project.flags[i], ed_report.flag[i], v), ed_report.flag[i] = v;
    }
    for (int i = 0; i < ed.project.value_count; ++i) {
        i64 v = ed_report.value_id[i] >= 0 ? (i64)Get(GAME, ed_report.value_id[i]) : 0;
        if (v != ed_report.value[i]) EdReportChange(ED_REP_VALUE, ed.project.values[i], ed_report.value[i], v), ed_report.value[i] = v;
    }
    for (int i = 0; i < ed_report.items; ++i) {
        int v = ItemCount(i);
        if (v != ed_report.item[i]) EdReportChange(ED_REP_ITEM, EdReportItem(i), ed_report.item[i], v), ed_report.item[i] = v;
    }
    for (int i = 0; i < MN_QUESTS; ++i) {
        int v = EdReportQuest(i);
        if (v == ed_report.quest[i]) continue;
        char a[32], b[32], text[200];
        snprintf(text, sizeof(text), "%.120s: %s → %s", mag_narrative_def.quests[i].title, EdReportQuestText(ed_report.quest[i], a, sizeof(a)), EdReportQuestText(v, b, sizeof(b)));
        EdReportRow* r = EdReportPush(ED_REP_QUEST, "", mag_narrative_def.quests[i].key, text);
        r->from = ed_report.quest[i], r->to = v;
        ed_report.quest[i] = v;
    }
    if (Here() != ed_report.room) {
        ed_report.room = Here();
        for (int a = 0; a < ed.project.count; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_ROOM && EdRoomHandle(a) == ed_report.room) {
                char title[96];
                EdStoryShortTitle(ed.project.entries[a].id, title, sizeof(title));
                (void)EdReportPush(ED_REP_ROOM, ed.project.entries[a].id, "", title);
                break;
            }
    }
}
// Ozet: diyalogda gecilen ayri dugum sayisi, karar sayisi (upto: bu adima kadar).
static int EdReportNodes(const char* asset, i64 upto) {
    int n = 0;
    for (int i = 0; i < ed_report.count; ++i) {
        const EdReportRow* r = &ed_report.row[i];
        if (r->kind != ED_REP_NODE || r->step > upto || strcmp(r->asset, asset)) continue;
        bool seen = false;
        for (int k = 0; k < i && !seen; ++k) seen = ed_report.row[k].kind == ED_REP_NODE && !strcmp(ed_report.row[k].asset, asset) && !strcmp(ed_report.row[k].key, r->key);
        n += !seen;
    }
    return n;
}
static int EdReportCount(int kind, i64 upto) {
    int n = 0;
    for (int i = 0; i < ed_report.count; ++i) n += ed_report.row[i].kind == kind && ed_report.row[i].step <= upto;
    return n;
}
static const char* const ed_report_names[ED_REP_KINDS] = {"Başlangıç", "Satır", "Karar", "Akıllı cevap", "Koşul", "Bayrak", "Değer", "Eşya", "Görev", "Oda"};
// Raporun metni (panoya): inceleyene gonderilebilir.
static void EdReportText(char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < ed_report.count; ++i) {
        const EdReportRow* r = &ed_report.row[i];
        const double s = (double)r->step / 60.0;
        if (!AseAppend(out, cap, &at, "%d:%04.1f  %s  %s%s%s%s%s\n", (int)(s / 60.0), s - 60.0 * (int)(s / 60.0), ed_report_names[r->kind], r->text,
                       r->kind <= ED_REP_BRANCH && r->kind > 0 ? "  [" : "", r->kind <= ED_REP_BRANCH && r->kind > 0 ? r->asset : "",
                       r->kind <= ED_REP_BRANCH && r->kind > 0 ? "/" : "", r->kind <= ED_REP_BRANCH && r->kind > 0 ? r->key : ""))
            return;
        if (r->kind <= ED_REP_BRANCH && r->kind > 0 && at) --at, (void)AseAppend(out, cap, &at, "]\n");
    }
}
