// Test kurallari modeli (Eksikler 13, 28.6): tests/rules.mag'in editor tarafi. Dil ve degerlendirme tools/bot_rules.c (botlar,
// onizleme ve buradaki denetim ayni kodu kullanir). Kosullar arayuz ekranlarinin dilinde; satirlari AnCond cizer.
static BotRule ed_intents[BOT_RULE_LIMIT];
static int ed_intent_count;
static bool ed_intent_bad[BOT_RULE_LIMIT]; // kosuldaki oda, esya, bayrak ... projede yok
static char ed_intent_why[BOT_RULE_LIMIT][96];
static const char* const ed_intent_kinds[BOT_RULE_KINDS] = {"Her zaman", "Odaya girince", "Odadan çıkınca", "Asla olmasın", "En çok bir kez olsun", "Bir kez olunca bozulmasın",
                                                            "Süre içinde olsun", "Bir oynanışta olsun"};
static bool EdIntentPath(wchar_t* path) { return EdBotsPath(L"tests\\rules.mag", path); }
// Kosuldaki adlar projede var mi. Donus: hepsi var; yoksa why.
static bool EdIntentKnown(const char* cond, char* why, size_t cap) {
    for (const char* p = cond; p && *p;) {
        char bind[64];
        const size_t n = strcspn(p, "&");
        strncpy_s(bind, sizeof(bind), p, n < 63 ? n : 63);
        p = p[n] ? p + n + 1 : NULL;
        char* name = bind[0] == '!' ? bind + 1 : bind;
        name[strcspn(name, "<>=!")] = 0;
        char ref[80] = "";
        if (!strncmp(name, "ROOM.", 5) || !strncmp(name, "VISITED.", 8) || !strncmp(name, "ITEM.", 5)) sprintf_s(ref, sizeof(ref), "@%.70s", strchr(name, '.') + 1);
        if (!strncmp(name, "QUEST.", 6)) ref[0] = '@', (void)MagScreenQuestPart(name + 6, ref + 1, sizeof(ref) - 1);
        if (ref[0] && EdFindAsset(ref) < 0) {
            snprintf(why, cap, "%s projede yok", ref);
            return false;
        }
        if (!strncmp(name, "GAME.", 5)) {
            bool found = false;
            for (int i = 0; i < ed.project.flag_count; ++i) found = found || !strcmp(ed.project.flags[i], name + 5);
            for (int i = 0; i < ed.project.value_count; ++i) found = found || !strcmp(ed.project.values[i], name + 5);
            if (!found) {
                snprintf(why, cap, "'%s' adlı bayrak ya da değer yok", name + 5);
                return false;
            }
        }
    }
    return true;
}
static void EdIntentCheck(int i) {
    const BotRule* r = &ed_intents[i];
    ed_intent_why[i][0] = 0;
    const bool room = r->kind == BOT_RULE_ENTER || r->kind == BOT_RULE_LEAVE, within = r->kind == BOT_RULE_WITHIN;
    if (!r->expect[0]) strcpy_s(ed_intent_why[i], sizeof(ed_intent_why[i]), "Beklenen boş");
    else if ((room || within) && !r->when[0]) strcpy_s(ed_intent_why[i], sizeof(ed_intent_why[i]), room ? "Oda seçilmemiş" : "Ne zaman boş");
    else if (EdIntentKnown(r->when, ed_intent_why[i], sizeof(ed_intent_why[i])) && EdIntentKnown(r->expect, ed_intent_why[i], sizeof(ed_intent_why[i])))
        (void)EdIntentKnown(r->except, ed_intent_why[i], sizeof(ed_intent_why[i]));
    ed_intent_bad[i] = ed_intent_why[i][0] != 0;
}
static void EdIntentsLoad(void) { // dosya ya da proje degisince
    static wchar_t of[1024];
    static FILETIME time;
    static unsigned revision;
    wchar_t path[1100];
    if (!EdIntentPath(path)) return;
    WIN32_FILE_ATTRIBUTE_DATA info = {0};
    (void)GetFileAttributesExW(path, GetFileExInfoStandard, &info);
    if (wcscmp(of, ed_manifest_path) || CompareFileTime(&info.ftLastWriteTime, &time)) {
        wcscpy_s(of, 1024, ed_manifest_path);
        time = info.ftLastWriteTime;
        static char text[65536];
        ed_intent_count = 0;
        text[0] = 0;
        if (EdRead(path, text, sizeof(text))) {
            BotRulesRead(text);
            ed_intent_count = bot_rule_count;
            memcpy(ed_intents, bot_rules, sizeof(bot_rules));
        } else
            bot_rule_count = 0;
        BotRulesStart(); // onizleme yeni kurallarla baslar
        revision = ed_revision - 1;
    }
    if (revision == ed_revision) return;
    revision = ed_revision;
    for (int i = 0; i < ed_intent_count; ++i) EdIntentCheck(i);
}
static bool EdIntentsWrite(void) {
    wchar_t path[1100], dir[1100];
    if (!EdIntentPath(path) || !EdBotsPath(L"tests", dir)) return EdFail("Proje yolu bulunamadı.");
    CreateDirectoryW(dir, NULL);
    static char text[65536];
    size_t at = (size_t)snprintf(text, sizeof(text), "# Test kuralları (Test ekranı): botlar ve önizleme her adımda denetler; oyuna girmez.\n");
    for (int i = 0; i < ed_intent_count && at < sizeof(text); ++i) {
        const BotRule* r = &ed_intents[i];
        at += (size_t)snprintf(text + at, sizeof(text) - at, "rule|%s|%s|%s|%s|%s|%s|%s|%d|%s\n", r->id, r->on ? "on" : "off", r->warning ? "warning" : "error",
                               bot_rule_words[r->kind], r->when[0] ? r->when : "-", r->expect[0] ? r->expect : "-", r->except[0] ? r->except : "-", r->seconds, r->title);
    }
    if (at >= sizeof(text)) return EdFail("Kurallar çok uzun.");
    return EdWriteQuiet(path, text) || EdFail("tests/rules.mag yazılamadı.");
}
static int EdIntentNew(int kind, const char* title) { // donus: sirasi, -1 hata
    EdIntentsLoad();
    if (ed_intent_count == BOT_RULE_LIMIT) return EdFail("En çok 128 kural."), -1;
    BotRule r = {.kind = kind, .on = true, .seconds = 30};
    for (int n = 1;; ++n) {
        snprintf(r.id, sizeof(r.id), "kural_%d", n);
        bool used = false;
        for (int i = 0; i < ed_intent_count; ++i) used = used || !strcmp(ed_intents[i].id, r.id);
        if (!used) break;
    }
    strncpy_s(r.title, sizeof(r.title), title, _TRUNCATE);
    ed_intents[ed_intent_count++] = r;
    if (EdIntentsWrite()) return ed_intent_count - 1;
    --ed_intent_count;
    return -1;
}
// Alanlar denetlenerek yazilir; bozuk kosul eski haliyle kalir.
static bool EdIntentSet(int i, const BotRule* rule) {
    if (i < 0 || i >= ed_intent_count) return EdFail("Kural bulunamadı.");
    if (!BotRuleCondOk(rule->when) || !BotRuleCondOk(rule->expect) || !BotRuleCondOk(rule->except)) return EdFail("Koşul okunamadı.");
    const BotRule old = ed_intents[i];
    ed_intents[i] = *rule;
    for (char* p = ed_intents[i].title; *p; ++p)
        if (*p == '|' || *p == '\n' || *p == '\r') *p = ' ';
    if (EdIntentsWrite()) return true;
    ed_intents[i] = old;
    return false;
}
static bool EdIntentDelete(int i) {
    if (i < 0 || i >= ed_intent_count) return EdFail("Kural bulunamadı.");
    memmove(&ed_intents[i], &ed_intents[i + 1], (size_t)(ed_intent_count - i - 1) * sizeof(ed_intents[0]));
    --ed_intent_count;
    return EdIntentsWrite();
}
static bool EdIntentCopy(int i) {
    if (i < 0 || i >= ed_intent_count) return EdFail("Kural bulunamadı.");
    const BotRule r = ed_intents[i];
    const int at = EdIntentNew(r.kind, r.title);
    if (at < 0) return false;
    BotRule copy = r;
    strcpy_s(copy.id, sizeof(copy.id), ed_intents[at].id);
    return EdIntentSet(at, &copy);
}
// Kuralin cumlesi (liste): "Depo odasından çıkınca: Jale teslim".
static void EdIntentText(const BotRule* r, char* out, size_t cap) {
    if (r->title[0]) snprintf(out, cap, "%s", r->title);
    else snprintf(out, cap, "%s: %s%s%s", ed_intent_kinds[r->kind], r->when, r->when[0] ? " → " : "", r->expect[0] ? r->expect : "(boş)");
}
