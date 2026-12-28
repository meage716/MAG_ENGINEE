// Kapsama evreni (Eksikler 13, 28.5): oyunda gorulebilecek her sey proje dosyalarindan cikarilir; botlarin gordugu
// (ed_bots.seen, bot_cover.c) buna bolunur: hangi oda, konusma karti, secenek, olay, esya, gorev, sinematik, ekran hic gorulmedi.
// Liste dosyalar degisince (ed_revision) ya da yeni sonuc gelince yenilenir. Gorulmemis olmak hata degildir: botlar sure
// yettigi kadar gezer; cok denemede de cikmayan yer (kart, secenek) buyuk olasilikla erisilmezdir.
enum { ED_COVER_LIMIT = 16384 };
typedef struct {
    int kind, asset, line, trials;
    char key[116], label[112];
} EdCoverItem;
static EdCoverItem* ed_cover; // [ED_COVER_LIMIT]
static int ed_cover_count, ed_cover_all[BOT_SEE_KINDS], ed_cover_hit[BOT_SEE_KINDS];
static const char* const ed_cover_names[BOT_SEE_KINDS] = {"Odalar", "Konuşma kartları", "Seçenekler", "Akıllı cevaplar", "Olaylar (bayrak)", "Eşyalar",
                                                          "Başlayan görevler", "Biten görevler", "", "Odadaki etkileşimler", "Sinematikler", "Ekranlar", "Ulaşma kuralları"};
static const char* ShFriendlyNameOf(const char* id); // asagida: ekranda okunan ad
static void EdCoverAdd(int kind, int asset, int line, const char* key, const char* label) {
    if (ed_cover_count == ED_COVER_LIMIT) return;
    EdCoverItem* c = &ed_cover[ed_cover_count++];
    memset(c, 0, sizeof(*c));
    c->kind = kind, c->asset = asset, c->line = line;
    strncpy_s(c->key, sizeof(c->key), key, _TRUNCATE);
    strncpy_s(c->label, sizeof(c->label), label, _TRUNCATE);
    const BotSeen* s = ed_bots.seen ? BotSeenAt(ed_bots.seen, kind, c->key, false) : NULL;
    c->trials = s ? s->trials : 0;
    ++ed_cover_all[kind];
    ed_cover_hit[kind] += c->trials > 0;
}
static const char* ShFriendlyNameOf(const char* id) { // "room.eski_ev" -> basligi, yoksa "Eski ev" (kisa omurlu)
    static char out[4][64];
    static int at;
    at = (at + 1) & 3;
    const char* shown = EdItemShown(id); // yazilan ad varsa (oda basligi, esya adi, sahne adi)
    if (shown != id) {
        MagTextCut(out[at], sizeof(out[at]), shown);
        return out[at];
    }
    const char* p = strchr(id, '.');
    strncpy_s(out[at], sizeof(out[at]), p ? p + 1 : id, _TRUNCATE);
    for (char* c = out[at]; *c; ++c)
        if (*c == '_') *c = ' ';
    if (out[at][0] >= 'a' && out[at][0] <= 'z') out[at][0] = (char)(out[at][0] - 32);
    return out[at];
}
static void EdCoverCut(char* out, size_t cap, const char* text) { // ilk satir, UTF-8 harfi bolunmeden
    size_t n = strcspn(text, "\r\n");
    if (n >= cap) {
        n = cap - 1;
        while (n && ((unsigned char)text[n] & 0xC0) == 0x80) --n;
    }
    memcpy(out, text, n);
    out[n] = 0;
}
static void EdCoverDialogue(int asset, const char* text) {
    static EdDialogue d;
    if (!EdDlgParse(text, &d)) return;
    char key[160], label[112], cut[64];
    const char* id = ed.project.entries[asset].id;
    for (int i = 0; i < d.nodes; ++i) {
        snprintf(key, sizeof(key), "%s/%s", id, d.node[i].key);
        EdCoverCut(cut, sizeof(cut), d.node[i].text[0] ? d.node[i].text : "(yazısız kart)");
        snprintf(label, sizeof(label), "%s · %s", ShFriendlyNameOf(id), cut);
        EdCoverAdd(BOT_SEE_NODE, asset, d.node[i].line, key, label);
    }
    for (int i = 0; i < d.choices; ++i) {
        const EdDlgChoice* c = &d.choice[i];
        const bool alt = c->alt[0] != 0;
        snprintf(key, sizeof(key), "%s/%s/%s", id, alt ? c->alt : c->node, c->key);
        EdCoverCut(cut, sizeof(cut), c->text[0] ? c->text : c->key);
        snprintf(label, sizeof(label), "%s · %s", ShFriendlyNameOf(id), cut);
        EdCoverAdd(alt ? BOT_SEE_ALT : BOT_SEE_CHOICE, asset, c->line, key, label);
    }
}
static void EdCoverRoom(int asset, char* text) { // etkilesimler: on, talk, read, hide, savepoint
    static const char* const uses[] = {"talk", "read", "hide", "savepoint", "mini"};
    int line = 0;
    for (char* p = text; p;) {
        ++line;
        char* end = strchr(p, '\n');
        if (end) *end = 0;
        char word[16] = "", name[40] = "", kind[16] = "", key[116], label[112];
        const int n = sscanf_s(p, "%15s %39s %15s", word, (unsigned)sizeof(word), name, (unsigned)sizeof(name), kind, (unsigned)sizeof(kind));
        bool use = n >= 2 && !strcmp(word, "on") && n == 3;
        for (size_t k = 0; k < sizeof(uses) / sizeof(uses[0]) && n >= 2; ++k)
            if (!strcmp(word, uses[k])) use = true, strcpy_s(kind, sizeof(kind), "use");
        if (use && strcmp(kind, "footstep")) {
            const bool whole = !strcmp(name, "room"), player = !strcmp(name, "player") || !strcmp(name, "game");
            static const char* const words[][2] = {{"use", "kullanma"}, {"enter", "girme"}, {"exit", "çıkma"},       {"hurt", "vurulma"}, {"death", "ölüm"},
                                                   {"done", "bitme"},   {"fail", "kaybetme"}, {"cancel", "vazgeçme"}, {"arrive", "varma"}, {"hit", "vurma"}, {"surrender", "teslim"}, {"phase", "evre"}};
            const char* say = kind;
            for (size_t k = 0; k < sizeof(words) / sizeof(words[0]); ++k)
                if (!strcmp(kind, words[k][0])) say = words[k][1];
            snprintf(key, sizeof(key), "%s/%s/%s", player ? "" : ed.project.entries[asset].id, name, kind);
            snprintf(label, sizeof(label), "%s · %s · %s", ShFriendlyNameOf(ed.project.entries[asset].id), whole ? "oda" : ShFriendlyNameOf(name), say);
            bool twice = false; // ayni nesnede talk + on use tek etkilesim sayilir
            for (int i = ed_cover_count - 1; i >= 0 && ed_cover[i].asset == asset && !twice; --i) twice = !strcmp(ed_cover[i].key, key);
            if (!twice) EdCoverAdd(BOT_SEE_EVENT, asset, line, key, label);
        }
        p = end ? end + 1 : NULL;
    }
}
static bool EdCoverRefresh(void) { // donus: liste var
    static unsigned revision;
    static int runs = -1, trials = -1;
    static wchar_t of[1024];
    (void)EdBotsLoad();
    if (!ed_cover) ed_cover = calloc(ED_COVER_LIMIT, sizeof(*ed_cover));
    if (!ed_cover) return false;
    if (revision == ed_revision && runs == ed_bots.runs && trials == ed_bots.seen_trials && !wcscmp(of, ed_manifest_path)) return true;
    static ULONGLONG last; // botlar oynarken saniyede bir yeter
    if (ed_bots.running && GetTickCount64() - last < 1000 && ed_cover_count) return true;
    last = GetTickCount64();
    revision = ed_revision, runs = ed_bots.runs, trials = ed_bots.seen_trials;
    wcscpy_s(of, 1024, ed_manifest_path);
    ed_cover_count = 0;
    memset(ed_cover_all, 0, sizeof(ed_cover_all));
    memset(ed_cover_hit, 0, sizeof(ed_cover_hit));
    char* text = malloc(ED_TEXT_BYTES);
    if (!text) return false;
    for (int a = 0; a < ed.project.count; ++a) {
        const MagContent* c = &ed.project.entries[a];
        const bool reads = c->type == MAG_CONTENT_ROOM || c->type == MAG_CONTENT_DIALOGUE || c->type == MAG_CONTENT_UI;
        if (reads && !EdRoomRead(a, text, ED_TEXT_BYTES)) continue;
        const char* name = ShFriendlyNameOf(c->id);
        if (c->type == MAG_CONTENT_ROOM) EdCoverAdd(BOT_SEE_ROOM, a, 0, c->id, name), EdCoverRoom(a, text);
        else if (c->type == MAG_CONTENT_DIALOGUE) EdCoverDialogue(a, text);
        else if (c->type == MAG_CONTENT_ITEM) EdCoverAdd(BOT_SEE_ITEM, a, 0, c->id, name);
        else if (c->type == MAG_CONTENT_QUEST) EdCoverAdd(BOT_SEE_QUEST, a, 0, c->id, name), EdCoverAdd(BOT_SEE_QUEST_DONE, a, 0, c->id, name);
        else if (c->type == MAG_CONTENT_CINEMA) EdCoverAdd(BOT_SEE_CINEMA, a, 0, c->id, name);
        else if (c->type == MAG_CONTENT_UI) { // bilesen ve HUD ekran olarak acilmaz
            char hud[80] = "", ref[104];
            snprintf(ref, sizeof(ref), "@%s", c->id);
            if (!strstr(text, "component true") && !(EdSettingValue("hud", hud, sizeof(hud)) && !strcmp(hud, ref))) EdCoverAdd(BOT_SEE_SCREEN, a, 0, c->id, name);
        }
    }
    for (int i = 0; i < ed.project.flag_count; ++i) EdCoverAdd(BOT_SEE_FLAG, -1, 0, ed.project.flags[i], ShFriendlyNameOf(ed.project.flags[i]));
    for (int i = 0; i < ed_intent_count; ++i)
        if (ed_intents[i].on && ed_intents[i].kind == BOT_RULE_REACH)
            EdCoverAdd(BOT_SEE_RULE, -1, i + 1, ed_intents[i].id, ed_intents[i].title[0] ? ed_intents[i].title : ed_intents[i].expect);
    free(text);
    return true;
}
// Hikaye tuvali icin: kartin ya da secenegin kac denemede gorundugu; -1 olcum yok.
static int EdCoverTrials(int kind, const char* dialogue, const char* node, const char* choice) {
    (void)EdBotsLoad();
    if (!ed_bots.seen || !ed_bots.seen_trials) return -1;
    char key[160];
    if (choice) snprintf(key, sizeof(key), "%s/%s/%s", dialogue, node, choice);
    else snprintf(key, sizeof(key), "%s/%s", dialogue, node);
    key[115] = 0;
    const BotSeen* s = BotSeenAt(ed_bots.seen, kind, key, false);
    return s ? s->trials : 0;
}
