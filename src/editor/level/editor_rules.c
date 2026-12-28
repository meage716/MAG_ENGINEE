// Olay sayfasi (Asama 25.11a): kodsuz "ne zaman -> eger -> o zaman" kurallari. Kurallar oyunun kodunda (main.magc ya da
// src/game/main_game.c) isaretli bir bolumde durur: her kural bir yorum satiri (// @rule ...) ve ayni tetigin kurallari
// bir olay fonksiyonu (Kural_<oda>_<nesne>_<tetik>) olarak uretilir; tetik odanin mevcut baglantisiyla (on kaydi, alanin
// enter/exit'i) baglanir. Kod okunur kalir; bolum her kayitta yorum satirlarindan yeniden uretilir. Tetikte onceden elle
// yazilmis bir olay varsa ilk kural onu cagirir (kayip olmaz). "Bir kez" kosulu kural_<no> bayragini kendiliginden ekler.
// Davranis ekle (25.11b) da buradadir: nesneye ya da yaratiga tek tikla devriye, bekci, takip, kovalama, saklanma, isik,
// ses kaynagi, konusma, kayit noktasi, belge.

#define ED_RULE_LIMIT 128
#define ED_RULE_CONDS 6
#define ED_RULE_ACTS 10
typedef struct {
    char kind[12], arg[64];
    int n;
} EdRuleCond;
typedef struct {
    char kind[12], arg[64], text[250]; // betikte yazi en cok 256 bayt
    int n, m; // m: ikinci sayi (sure, hasar)
} EdRuleAct;
enum { ED_RULE_TEXT = 250, ED_RULE_LINE = 8192 };
typedef struct {
    int id;
    char room[64], object[32], trigger[12];
    int conds, acts;
    EdRuleCond cond[ED_RULE_CONDS];
    EdRuleAct act[ED_RULE_ACTS];
} EdRule;
static EdRule ed_rules[ED_RULE_LIMIT];
static int ed_rule_count;
static int ed_rule_focus = -1; // olaylar ekraninda secilecek kural (davranis ekle -> kural)

// Kosul ve eylem turleri: kimlik, Turkce ad, arguman turu (0 yok, 1 esya, 2 oyun degeri, 3 ses, 4 nesne, 5 oda, 6 ekran,
// 7 olay, 8 metin, 9 animasyon, 10 stat, 11 yetenek, 12 hedef: @hits son vurulanlar, @player oyuncu, @self kuralin nesnesi
// ya da oda nesnesi; 13 gorsel ve metin, 14 diyalog, 15 nesne (ya da @player) ve klip adi, 16 oynanis sayaci, 17 gorev, 18 ara sahne, 19 bolge, 20 basarim, 21 yoldas), kac sayi (0..2) ve birimleri, sayinin en azi.
typedef struct {
    const char *kind, *label;
    int arg, number;
    const char *unit, *unit2;
    int low;
} EdRuleKind;
static const EdRuleKind ed_rule_conds[] = {
    {"has", "Eşyası var", 1, true},       {"lacks", "Eşyası yok", 1, false},  {"flag", "Bayrak açık", 2, false},
    {"noflag", "Bayrak kapalı", 2, false}, {"atleast", "Değer en az", 2, true}, {"below", "Değer şundan az", 2, true},
    {"equal", "Değer eşit", 2, true},     {"once", "Yalnız bir kez", 0, false},
    {"health", "Oyuncunun canı en az", 0, 1}, {"hurtbelow", "Oyuncunun canı şundan az", 0, 1},
    {"stat", "Stat en az", 10, 1, NULL, NULL, -100000}, {"combo", "Vuruş dizisinin sırası", 0, 1, "."},
    {"chance", "Şansla", 0, 1, "%"},
    {"count", "Oynanış sayacı en az", 16, 1}, {"quest", "Görev sürüyor", 17}, {"questdone", "Görev bitti", 17},
    {"region", "Bölge düzeyi en az", 19, 1}, // Eksikler 16
    {"award", "Başarım kazanıldı", 20},
    {"companion", "Yoldaş yanımda", 21}, {"waiting", "Yoldaş bir yerde bekliyor", 21}, {"nocompanion", "Yoldaş değil", 21}, // Eksikler 19
};
// Hikaye kosul ve eylemleri (Eksikler 7): count/quest..., inspect/look/tip/talk/quest*/anim/music/note.
static const EdRuleKind ed_rule_acts[] = {
    {"say", "Söyle", 8, false},         {"inspect", "Yazıyla incele", 8}, {"look", "Yakından göster", 13},
    {"tip", "Tuş istemi göster", 8},    {"talk", "Konuşma başlat", 14},   {"give", "Eşya ver", 1, true},       {"take", "Eşya al", 1, true},
    {"set", "Değer yap", 2, true},      {"add", "Değere ekle", 2, true},     {"sound", "Ses çal", 3, false},
    {"music", "Müzik çal", 3},          {"queststart", "Görevi başlat", 17}, {"queststep", "Görevi ilerlet", 17},
    {"questend", "Görevi bitir", 17},   {"note", "Deftere yaz", 0},       {"anim", "Animasyon oynat", 15},
    {"stinger", "Vurgu çal", 3, false}, {"effect", "Efekt oynat", 9, false}, {"show", "Göster", 4, false},        {"hide", "Gizle", 4, false},
    {"appear", "Ortaya çıkar (odaya getir)", 4}, {"vanish", "Ortadan kaybet (dönebilir)", 4}, // PRESENT (Eksikler 16)
    {"otherside", "Öteki yüze geç", 0}, {"regionrate", "Bölgenin hızı", 19, 1, "%"}, {"award", "Başarım ver", 20},
    {"join", "Yoldaş olsun (oyuncuyla gelir)", 21}, {"stay", "Yoldaş burada beklesin", 21}, {"leave", "Yoldaş ayrılsın (evine döner)", 21},
    {"remove", "Kaldır (dönmez)", 4, false},     {"room", "Odaya git", 5, false},     {"screen", "Ekran aç", 6, false},
    {"cinema", "Ara sahne oynat", 18, false},
    {"wait", "Bekle (ms)", 0, true},    {"call", "Kodu çalıştır", 7, false},
    // Statlar ve yetenekler (Eksikler 6)
    {"heal", "Oyuncuya can ver", 0, 1, "can"},     {"hurt", "Oyuncuya hasar ver", 0, 1, "hasar"},
    {"around", "Çevreye vur", 0, 2, "px", "hasar"}, {"strike", "Hedefe vur", 12, 1, "hasar"},
    {"chain", "Vuruşu sıçrat", 0, 2, "hedef", "hasar"}, {"stun", "Sersemlet", 12, 1, "ms"},
    {"push", "Savur (eksi: çek)", 12, 1, "px", NULL, -2000}, {"slow", "Yavaşlat", 12, 2, "%", "ms"},
    {"boost", "Oyuncuyu güçlendir", 10, 2, "%", "ms", -100},
    {"stat", "Statı yap", 10, 1, NULL, NULL, -100000}, {"statadd", "Stata ekle", 10, 1, NULL, NULL, -100000},
    {"palette", "Rengini değiştir (palet)", 12, 1, "."},
    {"abilityon", "Yeteneği aç", 11, 0}, {"abilityoff", "Yeteneği kapat", 11, 0}, {"charge", "Yeteneğe hak ver", 11, 1, "hak"},
};
// Genel kurallar (oyuncu ve yetenek): oda "player"; olay her odada calisir (project.mag "on player ..." ve "ability ... event").
static const char ed_rule_global[] = "player";
static bool EdRuleIsGlobal(const char* room) { return !strcmp(room, ed_rule_global); }
static bool EdAbilityWrite(const MagAbilityDef* a); // editor_stats.c
static bool EdRuleTarget(const char* arg) { return !strcmp(arg, "@hits") || !strcmp(arg, "@player") || !strcmp(arg, "@self"); }
#define ED_RULE_COND_KINDS ((int)(sizeof(ed_rule_conds) / sizeof(ed_rule_conds[0])))
#define ED_RULE_ACT_KINDS ((int)(sizeof(ed_rule_acts) / sizeof(ed_rule_acts[0])))
static const EdRuleKind* EdRuleKindOf(const EdRuleKind* list, int count, const char* kind) {
    for (int i = 0; i < count; ++i)
        if (!strcmp(list[i].kind, kind)) return &list[i];
    return NULL;
}
// Tetikler: nesne kullanilinca/varinca, yaratik hasar/olum/varinca, alana girince/cikinca.
static const char* EdRuleTriggerLabel(const char* trigger) {
    static const char* keys[] = {"use", "arrive", "hurt", "death", "enter", "exit", "done", "surrender", "hit", "footstep", "ability", "phase"};
    static const char* labels[] = {"kullanılınca",  "varınca",            "hasar alınca", "ölünce",         "girince",     "çıkınca", "bitince",
                                   "teslim olunca", "vuruşu isabet edince", "adım atınca",  "yeteneği kullanılınca", "evre değişince"};
    for (int i = 0; i < 12; ++i)
        if (!strcmp(keys[i], trigger)) return labels[i];
    return trigger;
}

// --- Oyun kodu ve bolum --------------------------------------------------------------------------------------------
static bool EdRulesPath(wchar_t* path, bool* magc) {
    int script = EdFindAsset("@script.main");
    *magc = script >= 0 && MagEditorAssetPath(ed.project.entries[script].file, path, 1024);
    if (!*magc) swprintf_s(path, 1024, L"%ls\\..\\src\\game\\main_game.c", mag_editor_root);
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES || EdFail("Oyun kodu bulunamadı (main.magc ya da src/game/main_game.c).");
}
static const char ed_rules_begin[] = "// @rules-begin";
static const char ed_rules_end[] = "// @rules-end";
// Metin: kural yorumuna ve Say'e girmesin diye ayiricilar ve tirnak temizlenir.
static void EdRuleCleanText(char* s) {
    for (char* c = s; *c; ++c)
        if (*c == '|' || *c == ';' || *c == '\r' || *c == '\n' || *c == '\t') *c = ' ';
        else if (*c == '"') *c = '\'';
        else if (*c == '\\') *c = '/';
}
static bool EdRuleName(const char* s) { // oyun degeri adi: a-z 0-9 _
    if (!s[0] || strlen(s) >= 32 || !(s[0] >= 'a' && s[0] <= 'z')) return false;
    for (const char* c = s; *c; ++c)
        if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_')) return false;
    return true;
}
// "tur [arguman] [sayi] [sayi]" (metinli say haric).
static bool EdRuleItem(const char* item, const EdRuleKind* list, int count, char* kind, char* arg, int* n, int* m) {
    char w[4][64] = {"", "", "", ""};
    int got = sscanf_s(item, "%11s %63s %63s %63s", w[0], 64u, w[1], 64u, w[2], 64u, w[3], 64u);
    const EdRuleKind* k = got >= 1 ? EdRuleKindOf(list, count, w[0]) : NULL;
    if (!k) return false;
    strcpy_s(kind, 12, w[0]);
    strcpy_s(arg, 64, k->arg ? w[1] : "");
    const char *first = w[k->arg ? 2 : 1], *second = w[k->arg ? 3 : 2];
    *n = first[0] ? atoi(first) : 1;
    *m = second[0] ? atoi(second) : 0;
    return true;
}
// Yorum satiri: "// @rule ID ODA NESNE TETIK | kosul ; kosul | eylem ; eylem".
static bool EdRuleParse(const char* line, EdRule* r) {
    memset(r, 0, sizeof(*r));
    const char* p = strstr(line, "@rule ");
    if (!p) return false;
    char head[200], conds[600] = "";
    static char acts[ED_RULE_LINE];
    p += 6;
    const char* bar1 = strchr(p, '|');
    const char* bar2 = bar1 ? strchr(bar1 + 1, '|') : NULL;
    if (!bar1 || !bar2 || (size_t)(bar1 - p) >= sizeof(head)) return false;
    memcpy(head, p, (size_t)(bar1 - p));
    head[bar1 - p] = 0;
    size_t cn = (size_t)(bar2 - bar1 - 1);
    if (cn >= sizeof(conds)) return false;
    memcpy(conds, bar1 + 1, cn);
    conds[cn] = 0;
    strncpy_s(acts, sizeof(acts), bar2 + 1, _TRUNCATE);
    size_t an = strlen(acts);
    while (an && (acts[an - 1] == '\r' || acts[an - 1] == '\n' || acts[an - 1] == ' ')) acts[--an] = 0;
    if (sscanf_s(head, "%d %63s %31s %11s", &r->id, r->room, (unsigned)sizeof(r->room), r->object, (unsigned)sizeof(r->object),
                 r->trigger, (unsigned)sizeof(r->trigger)) != 4)
        return false;
    char* ctx = NULL;
    for (char* item = strtok_s(conds, ";", &ctx); item && r->conds < ED_RULE_CONDS; item = strtok_s(NULL, ";", &ctx)) {
        EdRuleCond* c = &r->cond[r->conds];
        int m = 0;
        if (EdRuleItem(item, ed_rule_conds, ED_RULE_COND_KINDS, c->kind, c->arg, &c->n, &m)) ++r->conds;
    }
    ctx = NULL;
    for (char* item = strtok_s(acts, ";", &ctx); item && r->acts < ED_RULE_ACTS; item = strtok_s(NULL, ";", &ctx)) {
        EdRuleAct* a = &r->act[r->acts];
        while (*item == ' ') ++item;
        a->n = 1;
        char kind[12] = "";
        int used = 0;
        const EdRuleKind* d = sscanf_s(item, "%11s %n", kind, (unsigned)sizeof(kind), &used) == 1 ? EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, kind) : NULL;
        if (d && (d->arg == 8 || d->arg == 13 || d->arg == 15)) { // sonu metin
            strcpy_s(a->kind, sizeof(a->kind), kind);
            const char* rest = item + used;
            if (d->arg != 8) {
                int skip = 0;
                if (sscanf_s(rest, "%63s %n", a->arg, (unsigned)sizeof(a->arg), &skip) == 1) rest += skip ? skip : (int)strlen(rest);
                if (!strcmp(a->arg, "-")) a->arg[0] = 0;
            }
            strncpy_s(a->text, sizeof(a->text), rest, _TRUNCATE);
            size_t k = strlen(a->text);
            while (k && a->text[k - 1] == ' ') a->text[--k] = 0;
            ++r->acts;
            continue;
        }
        if (EdRuleItem(item, ed_rule_acts, ED_RULE_ACT_KINDS, a->kind, a->arg, &a->n, &a->m)) ++r->acts;
    }
    return true;
}
static void EdRuleHeader(const EdRule* r, char* out, size_t cap) {
    size_t at = 0;
    at += (size_t)snprintf(out, cap, "// @rule %d %s %s %s |", r->id, r->room, r->object, r->trigger);
    for (int i = 0; i < r->conds && at < cap; ++i) {
        const EdRuleCond* c = &r->cond[i];
        const EdRuleKind* k = EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, c->kind);
        if (!k) continue;
        if (!k->arg)
            at += (size_t)snprintf(out + at, cap - at, k->number ? "%s %s %d" : "%s %s", i ? " ;" : "", c->kind, c->n);
        else
            at += (size_t)snprintf(out + at, cap - at, k->number ? "%s %s %s %d" : "%s %s %s", i ? " ;" : "", c->kind, c->arg, c->n);
    }
    if (at < cap) at += (size_t)snprintf(out + at, cap - at, " |");
    for (int i = 0; i < r->acts && at < cap; ++i) {
        const EdRuleAct* a = &r->act[i];
        const EdRuleKind* k = EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, a->kind);
        if (!k) continue;
        if (k->arg == 8)
            at += (size_t)snprintf(out + at, cap - at, "%s %s %s", i ? " ;" : "", a->kind, a->text);
        else if (k->arg == 13 || k->arg == 15)
            at += (size_t)snprintf(out + at, cap - at, "%s %s %s %s", i ? " ;" : "", a->kind, a->arg[0] ? a->arg : "-", a->text);
        else if (!k->arg)
            at += (size_t)snprintf(out + at, cap - at, k->number == 2 ? "%s %s %d %d" : "%s %s %d", i ? " ;" : "", a->kind, a->n, a->m);
        else
            at += (size_t)snprintf(out + at, cap - at, k->number == 2 ? "%s %s %s %d %d" : k->number ? "%s %s %s %d" : "%s %s %s", i ? " ;" : "",
                                   a->kind, a->arg, a->n, a->m);
    }
}
// Kuralin fonksiyon adi: Kural_<oda>_<nesne>_<tetik> (oda kimliginin noktadan sonrasi).
static void EdRuleFunction(const char* room, const char* object, const char* trigger, char* out, size_t cap) {
    const char* dot = strchr(room, '.');
    snprintf(out, cap, "Kural_%s_%s_%s", dot ? dot + 1 : room, object, trigger);
}
static void EdRuleConstant(const char* ref, char* out, size_t cap) { // @item.anahtar -> ITEM_ANAHTAR; ad -> AD
    MagConstantName(ref[0] == '@' ? ref + 1 : ref, out, cap);
}
static int EdStoryNumber(const char* ref) { // diyalog / gorev dosyasindaki id (C girisinde sabit yok)
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    int a = EdFindAsset(ref);
    if (a < 0 || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) return -1;
    const char* row = strstr(text, "\nid|");
    return row ? atoi(row + 4) : -1;
}
// Bir tetigin kurallarindan fonksiyon metni (dil: magc ya da C).
static bool EdRuleGroupCode(int first, bool magc, const char* nl, char* out, size_t cap) {
    const EdRule* g = &ed_rules[first];
    char fn[128];
    EdRuleFunction(g->room, g->object, g->trigger, fn, sizeof(fn));
    size_t at = 0;
#define ED_EMIT(...)                                                              \
    do {                                                                          \
        int k_ = snprintf(out + at, cap - at, __VA_ARGS__);                       \
        if (k_ < 0 || (size_t)k_ >= cap - at) return EdFail("Olay sayfası kodu çok uzun."); \
        at += (size_t)k_;                                                         \
    } while (0)
    ED_EMIT(magc ? "event %s() {%s" : "EVENT(%s) {%s", fn, nl);
    // Kuralin nesnesi: alanda ve genel kuralda oyuncu.
    char self[64] = "PLAYER";
    if (!EdRuleIsGlobal(g->room) && strcmp(g->trigger, "enter") && strcmp(g->trigger, "exit")) snprintf(self, sizeof(self), "Find(\"%s\")", g->object);
    for (int i = first; i < ed_rule_count; ++i) {
        const EdRule* r = &ed_rules[i];
        if (strcmp(r->room, g->room) || strcmp(r->object, g->object) || strcmp(r->trigger, g->trigger)) continue;
        ED_EMIT("    // kural %d%s", r->id, nl);
        char test[600] = "";
        size_t tl = 0;
        bool once = false;
        for (int k = 0; k < r->conds; ++k) {
            const EdRuleCond* c = &r->cond[k];
            char name[80], piece[160] = "";
            EdRuleConstant(c->arg, name, sizeof(name));
            if (!strcmp(c->kind, "has")) snprintf(piece, sizeof(piece), "ItemCount(%s) >= %d", name, c->n);
            else if (!strcmp(c->kind, "lacks")) snprintf(piece, sizeof(piece), "ItemCount(%s) == 0", name);
            else if (!strcmp(c->kind, "flag")) snprintf(piece, sizeof(piece), "Get(GAME, %s) != 0", name);
            else if (!strcmp(c->kind, "noflag")) snprintf(piece, sizeof(piece), "Get(GAME, %s) == 0", name);
            else if (!strcmp(c->kind, "atleast")) snprintf(piece, sizeof(piece), "Get(GAME, %s) >= %d", name, c->n);
            else if (!strcmp(c->kind, "below")) snprintf(piece, sizeof(piece), "Get(GAME, %s) < %d", name, c->n);
            else if (!strcmp(c->kind, "equal")) snprintf(piece, sizeof(piece), "Get(GAME, %s) == %d", name, c->n);
            else if (!strcmp(c->kind, "once")) once = true;
            else if (!strcmp(c->kind, "health")) snprintf(piece, sizeof(piece), "Get(PLAYER, HEALTH) >= %d", c->n);
            else if (!strcmp(c->kind, "hurtbelow")) snprintf(piece, sizeof(piece), "Get(PLAYER, HEALTH) < %d", c->n);
            else if (!strcmp(c->kind, "stat")) snprintf(piece, sizeof(piece), "Stat(PLAYER, STAT_%s) >= %d", name, c->n);
            else if (!strcmp(c->kind, "combo")) snprintf(piece, sizeof(piece), "Get(PLAYER, COMBO_STEP) == %d", c->n);
            else if (!strcmp(c->kind, "chance")) snprintf(piece, sizeof(piece), "Random(1, 100) <= %d", c->n);
            else if (!strcmp(c->kind, "count")) snprintf(piece, sizeof(piece), "PlayCount(COUNT_%s) >= %d", name, c->n);
            else if (!strcmp(c->kind, "quest") || !strcmp(c->kind, "questdone")) {
                if (!magc) snprintf(name, sizeof(name), "%d", EdStoryNumber(c->arg));
                snprintf(piece, sizeof(piece), "Quest(%s) == %d", name, c->kind[5] ? 2 : 1);
            } else if (!strcmp(c->kind, "region")) snprintf(piece, sizeof(piece), "RegionLevel(REGION_%s) >= %d", name, c->n);
            else if (!strcmp(c->kind, "award")) snprintf(piece, sizeof(piece), "Awarded(\"%s\")", c->arg);
            else if (!strcmp(c->kind, "companion") || !strcmp(c->kind, "waiting") || !strcmp(c->kind, "nocompanion"))
                snprintf(piece, sizeof(piece), c->kind[0] == 'n' ? "Companion(\"%s\") <= 0" : c->kind[0] == 'w' ? "Companion(\"%s\") == 2" : "Companion(\"%s\") == 1", c->arg);
            if (piece[0]) tl += (size_t)snprintf(test + tl, sizeof(test) - tl, "%s%s", tl ? " && " : "", piece);
        }
        int depth = 1;
        if (test[0]) ED_EMIT("%*sif (%s) {%s", depth++ * 4, "", test, nl);
        if (once) ED_EMIT("%*sif (Once(KURAL_%d)) {%s", depth++ * 4, "", r->id, nl);
        for (int k = 0; k < r->acts; ++k) {
            const EdRuleAct* a = &r->act[k];
            char name[80];
            const EdRuleKind* d = EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, a->kind);
            if (!d) continue;
            EdRuleConstant(a->arg, name, sizeof(name));
            int pad = depth * 4;
            if ((d->arg == 14 || d->arg == 17) && !magc) snprintf(name, sizeof(name), "%d", EdStoryNumber(a->arg)); // C: dosyadaki numara
            if (!strcmp(a->kind, "say")) ED_EMIT("%*sSay(\"%s\");%s", pad, "", a->text, nl);
            else if (!strcmp(a->kind, "inspect")) ED_EMIT("%*sInspect(\"%s\");%s", pad, "", a->text, nl);
            else if (!strcmp(a->kind, "tip")) ED_EMIT("%*sTip(\"%s\");%s", pad, "", a->text, nl);
            else if (!strcmp(a->kind, "look")) ED_EMIT("%*sLookAt(\"%s\", \"%s\");%s", pad, "", a->arg, a->text, nl);
            else if (!strcmp(a->kind, "talk")) ED_EMIT("%*sTalk(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "music")) ED_EMIT("%*sMusic(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "queststart")) ED_EMIT("%*sStartQuest(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "queststep")) ED_EMIT("%*sAdvanceQuest(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "questend")) ED_EMIT("%*sEndQuest(%s, true);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "note")) ED_EMIT("%*sJournalAdd();%s", pad, "", nl);
            else if (!strcmp(a->kind, "anim")) {
                if (!strcmp(a->arg, "@player")) ED_EMIT("%*sPlayAnimation(PLAYER, \"%s\");%s", pad, "", a->text, nl);
                else if (!strcmp(a->arg, "@self")) ED_EMIT("%*sPlayAnimation(%s, \"%s\");%s", pad, "", self, a->text, nl);
                else ED_EMIT("%*sPlayAnimation(Find(\"%s\"), \"%s\");%s", pad, "", a->arg, a->text, nl);
            }
            else if (!strcmp(a->kind, "give")) ED_EMIT("%*sAddItem(%s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "take")) ED_EMIT("%*sSpendItem(%s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "set")) ED_EMIT("%*sSet(GAME, %s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "add")) ED_EMIT("%*sAdd(GAME, %s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "sound")) ED_EMIT("%*sSound(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "stinger")) ED_EMIT("%*sStinger(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "effect")) { // kuralin nesnesinde; alan kuralinda oyuncuda
                ED_EMIT("%*sEffectOn(%s, \"%s\", 0);%s", pad, "", self, a->arg, nl);
            } else if (!strcmp(a->kind, "show") || !strcmp(a->kind, "hide"))
                ED_EMIT("%*sSet(Find(\"%s\"), VISIBLE, %d);%s", pad, "", a->arg, a->kind[0] == 's' ? 1 : 0, nl);
            else if (!strcmp(a->kind, "appear") || !strcmp(a->kind, "vanish"))
                ED_EMIT("%*sSet(Find(\"%s\"), PRESENT, %d);%s", pad, "", a->arg, a->kind[0] == 'a' ? 1 : 0, nl);
            else if (!strcmp(a->kind, "otherside")) ED_EMIT("%*sOtherSide();%s", pad, "", nl);
            else if (!strcmp(a->kind, "regionrate")) ED_EMIT("%*sRegionRate(REGION_%s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "award")) ED_EMIT("%*sAward(\"%s\");%s", pad, "", a->arg, nl);
            else if (!strcmp(a->kind, "join") || !strcmp(a->kind, "stay") || !strcmp(a->kind, "leave"))
                ED_EMIT("%*sSetCompanion(\"%s\", %d);%s", pad, "", a->arg, a->kind[0] == 'j' ? 1 : a->kind[0] == 's' ? 2 : 0, nl);
            else if (!strcmp(a->kind, "remove")) ED_EMIT("%*sRemove(Find(\"%s\"));%s", pad, "", a->arg, nl);
            else if (!strcmp(a->kind, "room")) ED_EMIT("%*sRoom(%s);%s", pad, "", name, nl);
            else if (!strcmp(a->kind, "screen")) ED_EMIT("%*sScreen(\"%s\");%s", pad, "", a->arg, nl);
            else if (!strcmp(a->kind, "cinema")) {
                ED_EMIT("%*sCinema(\"%s\");%s", pad, "", a->arg, nl);
                if (magc && k + 1 < r->acts) ED_EMIT("%*swait until !CinemaActive();%s", pad, "", nl); // sonraki eylemler sahneden sonra
            }
            else if (!strcmp(a->kind, "wait")) {
                if (!magc) return EdFail("Bekle yalnız oyun dilinde (main.magc) olur.");
                ED_EMIT("%*swait %d;%s", pad, "", a->n, nl);
            } else if (!strcmp(a->kind, "call")) ED_EMIT("%*s%s();%s", pad, "", a->arg, nl);
            else if (!strcmp(a->kind, "heal")) ED_EMIT("%*sAdd(PLAYER, HEALTH, %d);%s", pad, "", a->n, nl);
            else if (!strcmp(a->kind, "hurt")) ED_EMIT("%*sStrike(%s, PLAYER, %d, 0);%s", pad, "", self, a->n, nl);
            else if (!strcmp(a->kind, "around"))
                ED_EMIT("%*sHitCircle(Get(%s, FOOT_X), Get(%s, FOOT_Y), %d, %d);%s", pad, "", self, self, a->n, a->m, nl);
            else if (!strcmp(a->kind, "chain")) {
                // Son vurulandan en yakin yeni hedefe, sirayla.
                const char* type = magc ? "object" : "int";
                int id = r->id * 100 + k;
                ED_EMIT("%*s%s son_%d = PLAYER;%s", pad, "", type, id, nl);
                if (magc) ED_EMIT("%*sforeach (h_%d in hits) { son_%d = h_%d; }%s", pad, "", id, id, id, nl);
                else ED_EMIT("%*sif (Collection(COLLECTION_HITS)) son_%d = CollectionAt(COLLECTION_HITS, Collection(COLLECTION_HITS) - 1);%s", pad, "", id, nl);
                ED_EMIT("%*sfor (int k_%d = 0; k_%d < %d; ++k_%d) {%s", pad, "", id, id, a->n, id, nl);
                ED_EMIT("%*s%s hedef_%d = NextTarget(son_%d, 320);%s", pad + 4, "", type, id, id, nl);
                ED_EMIT("%*sif (!Exists(hedef_%d)) { break; }%s", pad + 4, "", id, nl);
                ED_EMIT("%*sStrike(PLAYER, hedef_%d, %d, 0);%s", pad + 4, "", id, a->m, nl);
                ED_EMIT("%*sson_%d = hedef_%d;%s%*s}%s", pad + 4, "", id, id, nl, pad, "", nl);
            } else if (d->arg == 12) {
                char call[160], target[80];
                bool hits = !strcmp(a->arg, "@hits");
                if (hits) snprintf(target, sizeof(target), magc ? "v_%d" : "CollectionAt(COLLECTION_HITS, v_%d)", r->id * 100 + k);
                else if (!strcmp(a->arg, "@player")) strcpy_s(target, sizeof(target), "PLAYER");
                else if (!strcmp(a->arg, "@self")) strcpy_s(target, sizeof(target), self);
                else snprintf(target, sizeof(target), "Find(\"%s\")", a->arg);
                if (!strcmp(a->kind, "strike")) snprintf(call, sizeof(call), "Strike(PLAYER, %s, %d, 0)", target, a->n);
                else if (!strcmp(a->kind, "stun")) snprintf(call, sizeof(call), "Stun(%s, %d)", target, a->n);
                else if (!strcmp(a->kind, "palette")) snprintf(call, sizeof(call), "Set(%s, PALETTE, %d)", target, a->n < 0 ? 0 : a->n > 255 ? 255 : a->n);
                else if (!strcmp(a->kind, "push")) snprintf(call, sizeof(call), "Knockback(%s, %s, %d)", target, !strcmp(a->arg, "@player") ? self : "PLAYER", a->n);
                else snprintf(call, sizeof(call), "Boost(%s, SPEED, %d, %d, %d)", target, -a->n, a->m, r->id * 100 + k);
                if (hits && magc) ED_EMIT("%*sforeach (v_%d in hits) { %s; }%s", pad, "", r->id * 100 + k, call, nl);
                else if (hits)
                    ED_EMIT("%*sfor (int v_%d = 0; v_%d < Collection(COLLECTION_HITS); ++v_%d) %s;%s", pad, "", r->id * 100 + k, r->id * 100 + k,
                            r->id * 100 + k, call, nl);
                else ED_EMIT("%*s%s;%s", pad, "", call, nl);
            } else if (!strcmp(a->kind, "boost")) ED_EMIT("%*sBoost(PLAYER, STAT_%s, %d, %d, %d);%s", pad, "", name, a->n, a->m, r->id * 100 + k, nl);
            else if (!strcmp(a->kind, "stat")) ED_EMIT("%*sSet(PLAYER, STAT_%s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "statadd")) ED_EMIT("%*sAdd(PLAYER, STAT_%s, %d);%s", pad, "", name, a->n, nl);
            else if (!strcmp(a->kind, "abilityon") || !strcmp(a->kind, "abilityoff"))
                ED_EMIT("%*sSetAbility(ABILITY_%s, %s);%s", pad, "", name, a->kind[8] == 'n' ? "true" : "false", nl);
            else if (!strcmp(a->kind, "charge")) ED_EMIT("%*sAbilityGive(ABILITY_%s, %d);%s", pad, "", name, a->n, nl);
        }
        while (--depth > 0) ED_EMIT("%*s}%s", depth * 4, "", nl);
    }
    ED_EMIT("}%s", nl);
#undef ED_EMIT
    return true;
}
// Butun kurallarin bolumu (tetik gruplari ilk gorulus sirasinda).
static bool EdRulesBlock(bool magc, const char* nl, char* out, size_t cap) {
    size_t at = 0;
    int k = snprintf(out, cap, "%s: olay sayfası (editör yazar; kurallar aşağıdaki @rule satırlarından yeniden üretilir)%s", ed_rules_begin, nl);
    if (k < 0 || (size_t)k >= cap) return EdFail("Olay sayfası kodu çok uzun.");
    at = (size_t)k;
    static char code[32768];
    for (int i = 0; i < ed_rule_count; ++i) {
        bool seen = false;
        for (int j = 0; j < i && !seen; ++j)
            seen = !strcmp(ed_rules[j].room, ed_rules[i].room) && !strcmp(ed_rules[j].object, ed_rules[i].object) &&
                   !strcmp(ed_rules[j].trigger, ed_rules[i].trigger);
        if (seen) continue;
        for (int j = i; j < ed_rule_count; ++j)
            if (!strcmp(ed_rules[j].room, ed_rules[i].room) && !strcmp(ed_rules[j].object, ed_rules[i].object) &&
                !strcmp(ed_rules[j].trigger, ed_rules[i].trigger)) {
                static char head[ED_RULE_LINE];
                EdRuleHeader(&ed_rules[j], head, sizeof(head));
                k = snprintf(out + at, cap - at, "%s%s", head, nl);
                if (k < 0 || (size_t)k >= cap - at) return EdFail("Olay sayfası kodu çok uzun.");
                at += (size_t)k;
            }
        if (!EdRuleGroupCode(i, magc, nl, code, sizeof(code))) return false;
        k = snprintf(out + at, cap - at, "%s", code);
        if (k < 0 || (size_t)k >= cap - at) return EdFail("Olay sayfası kodu çok uzun.");
        at += (size_t)k;
    }
    k = snprintf(out + at, cap - at, "%s%s", ed_rules_end, nl);
    return (k >= 0 && (size_t)k < cap - at) || EdFail("Olay sayfası kodu çok uzun.");
}
// Koddan kurallar (bolum yoksa bos liste).
static bool EdRulesLoad(void) {
    ed_rule_count = 0;
    wchar_t path[1024];
    bool magc;
    if (!EdRulesPath(path, &magc)) return false;
    static char text[262144];
    if (!EdRead(path, text, sizeof(text))) return EdFail("Oyun kodu okunamadı.");
    const char* b = strstr(text, ed_rules_begin);
    const char* e = b ? strstr(b, ed_rules_end) : NULL;
    for (const char* p = b; p && p < e && ed_rule_count < ED_RULE_LIMIT;) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        static char line[ED_RULE_LINE];
        if (n < sizeof(line)) {
            memcpy(line, p, n);
            line[n] = 0;
            if (strstr(line, "// @rule ") && EdRuleParse(line, &ed_rules[ed_rule_count])) ++ed_rule_count;
        }
        p = end ? end + 1 : NULL;
    }
    return true;
}
// Kurallarin oyun degerleri: once bayraklari ve yazilan degerler kayitli olmali (yoksa bayrak olarak eklenir).
static bool EdRulesNames(void) {
    for (int i = 0; i < ed_rule_count; ++i) {
        const EdRule* r = &ed_rules[i];
        char want[ED_RULE_CONDS + ED_RULE_ACTS][40];
        int n = 0;
        for (int k = 0; k < r->conds; ++k) {
            const EdRuleKind* kind = EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, r->cond[k].kind);
            if (!strcmp(r->cond[k].kind, "once")) snprintf(want[n++], 40, "kural_%d", r->id);
            else if (kind && kind->arg == 2) strcpy_s(want[n++], 40, r->cond[k].arg);
        }
        for (int k = 0; k < r->acts; ++k) {
            const EdRuleKind* kind = EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, r->act[k].kind);
            if (kind && kind->arg == 2) strcpy_s(want[n++], 40, r->act[k].arg);
        }
        for (int k = 0; k < n; ++k) {
            if (!EdRuleName(want[k])) {
                char m[120];
                snprintf(m, sizeof(m), "Kural %d: değer adı '%.40s' (a-z 0-9 _, harfle başlar).", r->id, want[k]);
                return EdFail(m);
            }
            bool known = false;
            for (int v = 0; v < ed.project.value_count && !known; ++v) known = !strcmp(ed.project.values[v], want[k]);
            for (int v = 0; v < ed.project.flag_count && !known; ++v) known = !strcmp(ed.project.flags[v], want[k]);
            if (!known && !EdAddGameName(want[k], true)) return false;
        }
    }
    return true;
}
// Arguman turunun icerik turu; icerik degilse 0.
static MagContentType EdRuleContent(int arg) {
    static const MagContentType types[19] = {0, MAG_CONTENT_ITEM, 0, MAG_CONTENT_SOUND, 0, MAG_CONTENT_ROOM, MAG_CONTENT_UI, 0, 0,
                                             MAG_CONTENT_ANIMATION, 0, 0, 0, MAG_CONTENT_IMAGE, MAG_CONTENT_DIALOGUE, 0, 0, MAG_CONTENT_QUEST, MAG_CONTENT_CINEMA};
    return arg >= 0 && arg < 19 ? types[arg] : 0;
}
// Kurallarin basvurulari: esya, ses, oda, ekran kayitli; olay adi gecerli.
static bool EdRulesCheck(void) {
    for (int i = 0; i < ed_rule_count; ++i) {
        for (int k = 0; k < ed_rules[i].acts; ++k) EdRuleCleanText(ed_rules[i].act[k].text); // Say metni tek satir, ayiricisiz
        const EdRule* r = &ed_rules[i];
        char m[160];
        for (int k = 0; k < r->conds + r->acts; ++k) {
            bool cond = k < r->conds;
            const char* kind = cond ? r->cond[k].kind : r->act[k - r->conds].kind;
            const char* arg = cond ? r->cond[k].arg : r->act[k - r->conds].arg;
            const EdRuleKind* d = cond ? EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, kind) : EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, kind);
            if (!d) continue;
            if (!cond && d->arg == 15 && !EdIdentifier(r->act[k - r->conds].text)) {
                snprintf(m, sizeof(m), "Kural %d: 'Animasyon oynat' için klip adı yaz (örn. otur).", r->id);
                return EdFail(m);
            }
            if (d->arg == 10 || d->arg == 11) {
                bool known = false;
                for (int s = 0; d->arg == 10 && s < ed.project.stat_count; ++s) known |= !strcmp(ed.project.stats[s].name, arg);
                for (int s = 0; d->arg == 11 && s < ed.project.ability_count; ++s) known |= !strcmp(ed.project.abilities[s].name, arg);
                if (!known) {
                    snprintf(m, sizeof(m), "Kural %d: '%s' için %s seç (Veritabanı → %s).", r->id, d->label, d->arg == 10 ? "stat" : "yetenek",
                             d->arg == 10 ? "Statlar" : "Yetenekler");
                    return EdFail(m);
                }
            } else if (d->arg == 19) {
                bool known = false;
                for (int s = 0; s < ed.project.region_count; ++s) known |= !strcmp(ed.project.regions[s].name, arg);
                if (!known) {
                    snprintf(m, sizeof(m), "Kural %d: '%s' için bölge seç (Veritabanı → Bölgeler).", r->id, d->label);
                    return EdFail(m);
                }
            } else if (d->arg == 20) {
                bool known = false;
                for (int s = 0; s < ed.project.award_count; ++s) known |= !strcmp(ed.project.awards[s].name, arg);
                if (!known) {
                    snprintf(m, sizeof(m), "Kural %d: '%s' için başarım seç (Veritabanı → Başarımlar).", r->id, d->label);
                    return EdFail(m);
                }
            } else if (d->arg == 16) {
                if (MagCountByName(arg) < 0) {
                    snprintf(m, sizeof(m), "Kural %d: hangi sayaç? Listeden seç.", r->id);
                    return EdFail(m);
                }
            } else if (EdRuleContent(d->arg)) {
                int a = EdFindAsset(arg);
                if (a < 0 || ed.project.entries[a].type != EdRuleContent(d->arg)) {
                    snprintf(m, sizeof(m), "Kural %d: '%s' için içerik seç (%.50s).", r->id, d->label, arg[0] ? arg : "boş");
                    return EdFail(m);
                }
            } else if (((d->arg == 4 || d->arg == 12 || d->arg == 15 || d->arg == 21) && !arg[0]) || (d->arg == 7 && !EdIdentifier(arg))) {
                snprintf(m, sizeof(m), "Kural %d: '%s' için ad yaz.", r->id, d->label);
                return EdFail(m);
            }
        }
    }
    return true;
}
// Genel tetigin (oyuncu olayi ya da yetenek) su anki olayi ve baglanmasi (fn "" siler). project.mag'e yazar.
static void EdRuleGlobalEvent(const char* object, const char* trigger, char* out, size_t cap) {
    out[0] = 0;
    if (!strcmp(trigger, "ability")) {
        for (int i = 0; i < ed.project.ability_count; ++i)
            if (!strcmp(ed.project.abilities[i].name, object)) strcpy_s(out, cap, ed.project.abilities[i].event);
        return;
    }
    for (int i = 0; i < ed.project.player_event_count; ++i)
        if (!strcmp(ed.project.player_events[i].event, trigger)) strcpy_s(out, cap, ed.project.player_events[i].name);
}
static bool EdRuleGlobalBind(const char* object, const char* trigger, const char* fn) {
    char now[64], line[120] = "";
    EdRuleGlobalEvent(object, trigger, now, sizeof(now));
    if (!strcmp(now, fn)) return true;
    if (!EdLvSave()) return false;
    if (!strcmp(trigger, "ability")) {
        for (int i = 0; i < ed.project.ability_count; ++i)
            if (!strcmp(ed.project.abilities[i].name, object)) {
                MagAbilityDef next = ed.project.abilities[i];
                strcpy_s(next.event, sizeof(next.event), fn);
                return EdAbilityWrite(&next);
            }
        return fn[0] ? EdFail("Kuralın yeteneği artık yok.") : true;
    }
    if (fn[0]) snprintf(line, sizeof(line), "on player %s %s", trigger, fn);
    return EdSetManifestLine("on", "player", trigger, line);
}
static bool EdRulesBindGlobal(void) {
    static const char* events[4] = {"hit", "hurt", "death", "footstep"};
    char prefix[32], fn[128], now[64];
    snprintf(prefix, sizeof(prefix), "Kural_%s_", ed_rule_global);
    for (int i = 0; i < ed_rule_count; ++i) {
        const EdRule* r = &ed_rules[i];
        if (!EdRuleIsGlobal(r->room)) continue;
        EdRuleFunction(r->room, r->object, r->trigger, fn, sizeof(fn));
        if (!EdRuleGlobalBind(r->object, r->trigger, fn)) return false;
    }
    for (int k = 0; k < 4 + ed.project.ability_count; ++k) { // kurali kalmamis genel baglantilar
        char object[32];
        strcpy_s(object, sizeof(object), k < 4 ? ed_rule_global : ed.project.abilities[k - 4].name);
        const char* trigger = k < 4 ? events[k] : "ability";
        EdRuleGlobalEvent(object, trigger, now, sizeof(now));
        if (strncmp(now, prefix, strlen(prefix))) continue;
        bool used = false;
        for (int i = 0; i < ed_rule_count && !used; ++i) {
            EdRuleFunction(ed_rules[i].room, ed_rules[i].object, ed_rules[i].trigger, fn, sizeof(fn));
            used = EdRuleIsGlobal(ed_rules[i].room) && !strcmp(fn, now);
        }
        if (!used && !EdRuleGlobalBind(object, trigger, "")) return false;
    }
    return true;
}
// Acik odanin tetikleri kurallara baglanir; kurali kalmayan eski Kural_ baglantilari silinir.
static bool EdRulesBind(void) {
    if (!EdRulesBindGlobal()) return false;
    if (!ed.loaded || ed.asset < 0) return true;
    const char* room = ed.project.entries[ed.asset].id;
    char prefix[96];
    EdRuleFunction(room, "", "", prefix, sizeof(prefix));
    prefix[strlen(prefix) - 1] = 0; // "Kural_oda_"
    EdStructureRefresh();
    for (int i = 0; i < ed_rule_count; ++i) {
        const EdRule* r = &ed_rules[i];
        if (strcmp(r->room, room)) continue;
        char fn[128];
        EdRuleFunction(r->room, r->object, r->trigger, fn, sizeof(fn));
        bool area_trigger = !strcmp(r->trigger, "enter") || !strcmp(r->trigger, "exit");
        if (area_trigger) {
            int a = -1;
            for (int k = 0; k < ed_area_count; ++k)
                if (!strcmp(ed_areas[k].name, r->object)) a = k;
            if (a < 0) {
                char m[120];
                snprintf(m, sizeof(m), "Kural %d: '%s' alanı bu odada yok.", r->id, r->object);
                return EdFail(m);
            }
            EdArea next = ed_areas[a];
            char* field = r->trigger[1] == 'n' ? next.enter : next.exit;
            if (strcmp(field, fn)) {
                strcpy_s(field, 64, fn);
                if (!EdSetArea(a, &next)) return false;
                EdStructureRefresh();
            }
        } else {
            char now[64];
            EdLvEvent(r->object, r->trigger, now, sizeof(now));
            if (strcmp(now, fn) && !EdSetLink(r->object, r->trigger, fn)) return false;
        }
    }
    // Kurali kalmamis Kural_ baglantilari.
    static EdLink links[ED_LINK_LIMIT];
    int n = EdParseLinks(ed.extras, links, ED_LINK_LIMIT);
    for (int k = n - 1; k >= 0; --k) {
        if (strncmp(links[k].function, prefix, strlen(prefix))) continue;
        bool used = false;
        for (int i = 0; i < ed_rule_count && !used; ++i) {
            char fn[128];
            EdRuleFunction(ed_rules[i].room, ed_rules[i].object, ed_rules[i].trigger, fn, sizeof(fn));
            used = !strcmp(fn, links[k].function);
        }
        if (used) continue;
        if (links[k].editable) { // on kaydi
            if (!EdSetLink(links[k].target, links[k].kind, "")) return false;
        } else {
            EdStructureRefresh();
            for (int a = 0; a < ed_area_count; ++a)
                if (!strcmp(ed_areas[a].name, links[k].target)) {
                    EdArea next = ed_areas[a];
                    if (!strcmp(next.enter, links[k].function)) next.enter[0] = 0;
                    if (!strcmp(next.exit, links[k].function)) next.exit[0] = 0;
                    if (!EdSetArea(a, &next)) return false;
                }
        }
    }
    return EdLvSave();
}
// Kurallari koda yazar (dil denetimiyle), oyun degerlerini kaydeder ve acik odayi baglar. Basarisizsa kod degismez.
static bool EdRulesSave(void) {
    if (!EdRulesCheck() || !EdRulesNames()) return false;
    wchar_t path[1024];
    bool magc;
    if (!EdRulesPath(path, &magc)) return false;
    char* text = malloc(262144);
    char* next = malloc(262144);
    char* block = malloc(131072);
    bool ok = text && next && block && EdRead(path, text, 262144);
    if (ok) {
        const char* nl = strstr(text, "\r\n") ? "\r\n" : "\n";
        ok = EdRulesBlock(magc, nl, block, 131072);
        if (ok) {
            char* b = strstr(text, ed_rules_begin);
            char* e = b ? strstr(b, ed_rules_end) : NULL;
            if (e) {
                e += strlen(ed_rules_end);
                while (*e == '\r' || *e == '\n') ++e;
            }
            size_t n = strlen(text);
            if (b && e)
                snprintf(next, 262144, "%.*s%s%s", (int)(b - text), text, ed_rule_count ? block : "", e);
            else if (ed_rule_count)
                snprintf(next, 262144, "%s%s%s%s", text, n && text[n - 1] != '\n' ? nl : "", nl, block);
            else
                strcpy_s(next, 262144, text);
        }
    }
    if (ok && magc) {
        MlError error = {0};
        mag_project = ed.project;
        ok = ExCompile(next, &error);
        if (!ok) {
            char m[300];
            snprintf(m, sizeof(m), "Olay sayfası derlenmedi: %.240s", ed.error);
            EdFail(m);
        }
    }
    if (ok && strcmp(next, text)) ok = EdWriteText(path, next) || EdFail("Oyun koduna yazılamadı.");
    free(text);
    free(next);
    free(block);
    if (ok) {
        EdScanEvents();
        ed.links_stale = true;
        ok = EdRulesBind();
    }
    return ok;
}
// Yeni kural (acik odada). Tetikte elle yazilmis olay varsa once onu cagiran kural eklenir. Donus: sira ya da -1.
static int EdRuleNew(const char* object, const char* trigger) {
    bool ability = !strcmp(trigger, "ability"), global = ability || !strcmp(object, ed_rule_global);
    if (!global && (!ed.loaded || ed.asset < 0)) return EdFail("Önce bir oda aç."), -1;
    if (ed_rule_count + 2 > ED_RULE_LIMIT) return EdFail("En çok 128 kural."), -1;
    if (!object[0] || (!ability && MagEventKindByName(trigger) < 0)) return EdFail("Tetik seç."), -1;
    int id = 1;
    for (int i = 0; i < ed_rule_count; ++i)
        if (ed_rules[i].id >= id) id = ed_rules[i].id + 1;
    char room[64];
    strcpy_s(room, sizeof(room), global ? ed_rule_global : ed.project.entries[ed.asset].id);
    char fn[128], now[64] = "";
    EdRuleFunction(room, object, trigger, fn, sizeof(fn));
    bool area_trigger = !strcmp(trigger, "enter") || !strcmp(trigger, "exit");
    EdStructureRefresh();
    if (global)
        EdRuleGlobalEvent(object, trigger, now, sizeof(now));
    else if (area_trigger) {
        for (int k = 0; k < ed_area_count; ++k)
            if (!strcmp(ed_areas[k].name, object)) strcpy_s(now, sizeof(now), trigger[1] == 'n' ? ed_areas[k].enter : ed_areas[k].exit);
    } else
        EdLvEvent(object, trigger, now, sizeof(now));
    bool group = false;
    for (int i = 0; i < ed_rule_count; ++i)
        group |= !strcmp(ed_rules[i].room, room) && !strcmp(ed_rules[i].object, object) && !strcmp(ed_rules[i].trigger, trigger);
    if (now[0] && strcmp(now, fn) && !group) { // eski olay korunur
        EdRule* keep = &ed_rules[ed_rule_count++];
        memset(keep, 0, sizeof(*keep));
        keep->id = id++;
        strcpy_s(keep->room, sizeof(keep->room), room);
        strcpy_s(keep->object, sizeof(keep->object), object);
        strcpy_s(keep->trigger, sizeof(keep->trigger), trigger);
        keep->acts = 1;
        strcpy_s(keep->act[0].kind, sizeof(keep->act[0].kind), "call");
        strcpy_s(keep->act[0].arg, sizeof(keep->act[0].arg), now);
    }
    EdRule* r = &ed_rules[ed_rule_count++];
    memset(r, 0, sizeof(*r));
    r->id = id;
    strcpy_s(r->room, sizeof(r->room), room);
    strcpy_s(r->object, sizeof(r->object), object);
    strcpy_s(r->trigger, sizeof(r->trigger), trigger);
    r->acts = 1;
    strcpy_s(r->act[0].kind, sizeof(r->act[0].kind), "say");
    strcpy_s(r->act[0].text, sizeof(r->act[0].text), "...");
    int index = ed_rule_count - 1;
    if (!EdRulesSave()) {
        EdRulesLoad();
        return -1;
    }
    return index;
}
static bool EdRuleDelete(int i) {
    if (i < 0 || i >= ed_rule_count) return EdFail("Kural seç.");
    EdRule gone = ed_rules[i];
    for (int k = i; k + 1 < ed_rule_count; ++k) ed_rules[k] = ed_rules[k + 1];
    --ed_rule_count;
    // Tetikte yalniz korunan eski olay kaldiysa (kosulsuz tek "Kodu calistir") baglanti ona geri verilir.
    int left = -1, count = 0;
    for (int k = 0; k < ed_rule_count; ++k)
        if (!strcmp(ed_rules[k].room, gone.room) && !strcmp(ed_rules[k].object, gone.object) && !strcmp(ed_rules[k].trigger, gone.trigger))
            left = k, ++count;
    char restore[64] = "";
    if (count == 1 && !ed_rules[left].conds && ed_rules[left].acts == 1 && !strcmp(ed_rules[left].act[0].kind, "call")) {
        strcpy_s(restore, sizeof(restore), ed_rules[left].act[0].arg);
        for (int k = left; k + 1 < ed_rule_count; ++k) ed_rules[k] = ed_rules[k + 1];
        --ed_rule_count;
    }
    if (!EdRulesSave()) return EdRulesLoad(), false;
    if (restore[0] && EdRuleIsGlobal(gone.room)) return EdRuleGlobalBind(gone.object, gone.trigger, restore);
    if (restore[0] && ed.loaded && ed.asset >= 0 && !strcmp(gone.room, ed.project.entries[ed.asset].id)) {
        if (!strcmp(gone.trigger, "enter") || !strcmp(gone.trigger, "exit")) {
            EdStructureRefresh();
            for (int a = 0; a < ed_area_count; ++a)
                if (!strcmp(ed_areas[a].name, gone.object)) {
                    EdArea next = ed_areas[a];
                    strcpy_s(gone.trigger[1] == 'n' ? next.enter : next.exit, 64, restore);
                    if (!EdSetArea(a, &next)) return false;
                }
        } else if (!EdSetLink(gone.object, gone.trigger, restore))
            return false;
        return EdLvSave();
    }
    return true;
}
// Ayni tetikteki onceki/sonraki kuralla yer degistirir (calisma sirasi).
static int EdRuleMove(int i, int dir) {
    if (i < 0 || i >= ed_rule_count) return EdFail("Kural seç."), -1;
    for (int j = i + dir; j >= 0 && j < ed_rule_count; j += dir)
        if (!strcmp(ed_rules[j].room, ed_rules[i].room) && !strcmp(ed_rules[j].object, ed_rules[i].object) &&
            !strcmp(ed_rules[j].trigger, ed_rules[i].trigger)) {
            EdRule t = ed_rules[i];
            ed_rules[i] = ed_rules[j];
            ed_rules[j] = t;
            if (!EdRulesSave()) return EdRulesLoad(), -1;
            return j;
        }
    return i;
}
// Kuralin degisikligi: cagiran ed_rules[i]'yi degistirip bunu cagirir; olmazsa koddaki hale doner.
static bool EdRuleCommit(void) {
    if (EdRulesSave()) return true;
    char keep[sizeof(ed.error)];
    strcpy_s(keep, sizeof(keep), ed.error);
    EdRulesLoad();
    return EdFail(keep);
}
// Kuralin fonksiyonu (kod gorunumu).
static bool EdRuleCode(int i, char* out, size_t cap) {
    if (i < 0 || i >= ed_rule_count) return false;
    wchar_t path[1024];
    bool magc = true;
    if (!EdRulesPath(path, &magc)) magc = true;
    int first = i;
    for (int j = 0; j < i; ++j)
        if (!strcmp(ed_rules[j].room, ed_rules[i].room) && !strcmp(ed_rules[j].object, ed_rules[i].object) &&
            !strcmp(ed_rules[j].trigger, ed_rules[i].trigger)) {
            first = j;
            break;
        }
    return EdRuleGroupCode(first, magc, "\n", out, cap);
}
// Kart icin Turkce ozet: "dolap kullanılınca · ANAHTAR varsa · NOT ver, söyle".
static void EdRuleSummary(const EdRule* r, char* when, size_t wcap, char* what, size_t cap) {
    snprintf(when, wcap, "%s %s", EdRuleIsGlobal(r->room) && !strcmp(r->object, ed_rule_global) ? "Oyuncunun" : r->object, EdRuleTriggerLabel(r->trigger));
    size_t at = 0;
    what[0] = 0;
    for (int k = 0; k < r->conds && at < cap; ++k) {
        const EdRuleKind* d = EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, r->cond[k].kind);
        const char* arg = strchr(r->cond[k].arg, '.') ? strchr(r->cond[k].arg, '.') + 1 : r->cond[k].arg;
        if (d && d->arg == 16 && MagCountByName(arg) >= 0) arg = ed_count_labels[MagCountByName(arg)];
        if (d && (d->arg == 1 || d->arg == 17)) arg = EdItemShown(r->cond[k].arg);
        at += (size_t)snprintf(what + at, cap - at, "%s%s%s%s", k ? ", " : "eğer ", d ? d->label : "?", arg[0] ? " " : "", arg);
    }
    if (r->conds && at < cap) at += (size_t)snprintf(what + at, cap - at, " → ");
    for (int k = 0; k < r->acts && at < cap; ++k) {
        const EdRuleKind* d = EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, r->act[k].kind);
        const char* arg = r->act[k].text[0] ? r->act[k].text : !strcmp(r->act[k].arg, "@hits") ? "vurulanlar" : !strcmp(r->act[k].arg, "@player") ? "oyuncu"
                          : !strcmp(r->act[k].arg, "@self") ? "kendisi" : strchr(r->act[k].arg, '.') ? strchr(r->act[k].arg, '.') + 1 : r->act[k].arg;
        if (d && !r->act[k].text[0] && (d->arg == 1 || d->arg == 17)) arg = EdItemShown(r->act[k].arg);
        at += (size_t)snprintf(what + at, cap - at, "%s%s%s%s", k ? ", " : "", d ? d->label : "?", arg[0] ? ": " : "", arg);
    }
}

// --- Davranis ekle (25.11b) ----------------------------------------------------------------------------------------
enum { ED_BEH_PATROL, ED_BEH_GUARD, ED_BEH_FOLLOW, ED_BEH_CHASE, ED_BEH_HIDE, ED_BEH_LIGHT, ED_BEH_SOUND, ED_BEH_TALK,
       ED_BEH_SAVE, ED_BEH_READ, ED_BEH_RULE, ED_BEH_FLEE, ED_BEH_JUMP, ED_BEH_LOW, ED_BEH_BREAK, ED_BEH_INSPECT,
       ED_BEH_OTHERSIDE, ED_BEH_ARENA, ED_BEH_MIRROR, ED_BEH_WATER, ED_BEH_PIT, ED_BEH_COMPANION, ED_BEH_COUNT }; // Eksikler 16; son ucu alanlarin
static const char* ed_behavior_labels[ED_BEH_COUNT] = {"Devriye gezsin", "Bekçi olsun (yaklaşanı vurur)", "Yanında yürüsün (saldırmaz)", "Kovalasın",
                                                       "Saklanma yeri", "Işık", "Ses kaynağı", "Konuşma",
                                                       "Kayıt noktası", "Belge (okunur)", "Kural ekle (kullanılınca)", "Kaçsın (oyuncudan)", "Atlasın (engel ve çukur)",
                                                       "Alçak engel (atılınca geçilir)", "Kırılabilir", "İncelenebilir (yazı gösterir)",
                                                       "Öteki yüze geçiş (kullanılınca)", "Boss dövüşü (kapılar kapanır)", "Ayna (duvardaki cam)", "Su yansıması", "Çukur (düşülür)", "Yoldaş olsun (kapıdan da gelir)"};
static int EdSpawnIndex(const char* name) {
    EdStructureRefresh();
    for (int i = 0; i < ed_spawn_count; ++i)
        if (!strcmp(ed_spawns[i].name, name)) return i;
    return -1;
}
static int EdPropIndex(const char* name) {
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, name)) return i;
    return -1;
}
static int EdAreaIndex(const char* name) {
    EdStructureRefresh();
    for (int i = 0; i < ed_area_count; ++i)
        if (!strcmp(ed_areas[i].name, name)) return i;
    return -1;
}
// Nesnenin turune uyan davranislar (yaratik: hareket ve kovalama; nesne: kullanma, isik, ses).
static int EdBehaviors(const char* object, int* kinds) {
    int n = 0;
    if (EdSpawnIndex(object) >= 0) {
        static const int k[] = {ED_BEH_PATROL, ED_BEH_GUARD, ED_BEH_FOLLOW, ED_BEH_COMPANION, ED_BEH_CHASE, ED_BEH_FLEE, ED_BEH_JUMP, ED_BEH_ARENA, ED_BEH_LIGHT, ED_BEH_RULE};
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) kinds[n++] = k[i];
    } else if (EdPropIndex(object) >= 0) {
        static const int k[] = {ED_BEH_HIDE, ED_BEH_LOW, ED_BEH_BREAK, ED_BEH_INSPECT, ED_BEH_TALK, ED_BEH_READ, ED_BEH_SAVE, ED_BEH_OTHERSIDE, ED_BEH_LIGHT, ED_BEH_SOUND, ED_BEH_RULE};
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) kinds[n++] = k[i];
    } else if (EdAreaIndex(object) >= 0) {
        static const int k[] = {ED_BEH_MIRROR, ED_BEH_WATER, ED_BEH_PIT, ED_BEH_LIGHT, ED_BEH_RULE};
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) kinds[n++] = k[i];
    }
    return n;
}
static int EdFirstOf(MagContentType type) {
    for (int a = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == type) return a;
    return -1;
}
// Davranisi varsayilan degerleriyle ekler (sonra ozellikler panelinde ayarlanir). Kaydeder.
static bool EdAddBehavior(const char* object, int kind) {
    if (!ed.loaded) return EdFail("Önce bir oda aç.");
    int s = EdSpawnIndex(object), p = EdPropIndex(object);
    const int zone = s < 0 && p < 0 ? EdAreaIndex(object) : -1;
    if (s < 0 && p < 0 && zone < 0) return EdFail("Odada böyle bir nesne yok.");
    if (zone >= 0 && kind != ED_BEH_MIRROR && kind != ED_BEH_WATER && kind != ED_BEH_PIT && kind != ED_BEH_LIGHT && kind != ED_BEH_RULE)
        return EdFail("Bu davranış alanlarda olmaz.");
    char ref[80];
    switch (kind) {
    case ED_BEH_PATROL:
    case ED_BEH_GUARD:
    case ED_BEH_FOLLOW: { // tek hareket davranisi: digerleri temizlenir
        if (s < 0) return EdFail("Hareket davranışı yalnız yaratıklarda.");
        static const char* keys[3] = {"patrol", "guard", "follow"};
        static const char* values[3] = {"160 0", "300", "120"};
        int me = kind - ED_BEH_PATROL;
        for (int k = 0; k < 3; ++k)
            if (k != me && !EdSpawnOverride(s, keys[k], "")) return false;
        return EdSpawnOverride(s, keys[me], values[me]) && EdLvSave();
    }
    case ED_BEH_CHASE: {
        if (s < 0) return EdFail("Kovalama yalnız yaratıklarda.");
        EdChase c = EdLvChase(object);
        c.on = true;
        if (!c.trigger[0]) { // tetik alani: yaratigin cevresinde yeni alan
            char area[32];
            snprintf(area, sizeof(area), "%.24s_tetik", object);
            int a = EdAddArea(area);
            if (a < 0) return false;
            EdArea next = ed_areas[a];
            int x = ed_spawns[s].x - 300, y = ed_spawns[s].y - 200;
            next.x = x < 0 ? 0 : x, next.y = y < 0 ? 0 : y, next.w = 600, next.d = 400;
            if (next.x + next.w > ed.doc.width) next.w = ed.doc.width - next.x;
            if (next.y + next.d > ed.doc.height) next.d = ed.doc.height - next.y;
            if (!EdSetArea(a, &next)) return false;
            strcpy_s(c.trigger, sizeof(c.trigger), next.name);
        }
        return EdLvSetChase(object, &c) && EdLvSave();
    }
    case ED_BEH_FLEE: { // ilk durak: yaratigin yaninda (odanin genis tarafina)
        if (s < 0) return EdFail("Kaçış yalnız düşmanlarda.");
        EdFlee f = EdLvFlee(object);
        if (!f.count) {
            int side = ed_spawns[s].x < ed.doc.width / 2 ? 240 : -240, x = ed_spawns[s].x + side, y = ed_spawns[s].y + 32;
            x = x < 32 ? 32 : x > ed.doc.width - 96 ? ed.doc.width - 96 : x;
            f.x[0] = x, f.y[0] = y, f.count = 1;
        }
        f.on = true;
        return EdLvSetFlee(object, &f) && EdLvSave();
    }
    case ED_BEH_COMPANION: return s < 0 ? EdFail("Yoldaş yalnız yaratıklarda.") : EdSpawnOverride(s, "companion", "1") && EdLvSave();
    case ED_BEH_JUMP: return s < 0 ? EdFail("Atlama yalnız düşmanlarda.") : EdSpawnOverride(s, "jump", "160") && EdLvSave();
    case ED_BEH_LOW: return EdLvSetPropValue(object, "low", 1, 0) && EdLvSave();
    case ED_BEH_BREAK: {
        EdBreak b = EdLvBreak(object);
        b.on = true;
        return EdLvSetBreak(object, &b) && EdLvSave();
    }
    case ED_BEH_HIDE: return EdLvSetObjectRecord("hide", object, "") && EdLvSave();
    case ED_BEH_SAVE: return EdLvSetObjectRecord("savepoint", object, "") && EdLvSave();
    case ED_BEH_LIGHT: return EdLvSetObjectRecord("light", object, "220 FFD38A") && EdLvSave();
    case ED_BEH_TALK:
    case ED_BEH_READ: {
        int a = EdFirstOf(kind == ED_BEH_TALK ? MAG_CONTENT_DIALOGUE : MAG_CONTENT_ITEM);
        if (a < 0) return EdFail(kind == ED_BEH_TALK ? "Projede diyalog yok: önce senaristte yaz." : "Projede eşya yok.");
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        return EdLvSetObjectRecord(kind == ED_BEH_TALK ? "talk" : "read", object, ref) && EdLvSave();
    }
    case ED_BEH_SOUND: {
        int a = EdFirstOf(MAG_CONTENT_SOUND);
        if (a < 0) return EdFail("Projede ses yok: önce ses rolünde içeri al.");
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        const MagLayoutProp* q = &ed.doc.props[p];
        return EdLvSetEmitter(-1, ref, q->x + q->w / 2, q->y + q->d / 2, 800);
    }
    case ED_BEH_RULE: return EdRulesLoad() && EdRuleNew(object, s >= 0 ? "death" : zone >= 0 ? "enter" : "use") >= 0;
    case ED_BEH_INSPECT: { // kullanilinca inceleme kutusu; yazisi olay sayfasinda
        if (!EdRulesLoad() || EdRuleNew(object, "use") < 0) return false;
        EdRuleAct* a = &ed_rules[ed_rule_count - 1].act[0];
        strcpy_s(a->kind, sizeof(a->kind), "inspect");
        strcpy_s(a->text, sizeof(a->text), "Burada bir şey var.");
        return EdRulesSave();
    }
    case ED_BEH_OTHERSIDE: { // aynaya dokun: ayni yerin karsiligi (oteki yuz de ayni kurali miras alir: geri doner)
        if (!ed.mirror[0] && EdOtherSideOf(ed.asset) < 0) return EdFail("Bu odanın öteki yüzü yok: oda panelinde Öteki yüz → Yarat.");
        if (!EdRulesLoad() || EdRuleNew(object, "use") < 0) return false;
        EdRuleAct* a = &ed_rules[ed_rule_count - 1].act[0];
        memset(a, 0, sizeof(*a));
        strcpy_s(a->kind, sizeof(a->kind), "otherside");
        a->n = 1;
        return EdRulesSave();
    }
    case ED_BEH_ARENA: {
        if (s < 0) return EdFail("Boss dövüşü yalnız düşmanlarda.");
        EdArena a = EdLvArena(object);
        a.on = true;
        return EdLvSetArena(object, &a) && EdLvSave();
    }
    case ED_BEH_MIRROR:
    case ED_BEH_WATER: {
        if (zone < 0) return EdFail("Yansıma bir alandır: önce camın ya da suyun yerine alan koy.");
        EdMirror m = EdLvMirror(object);
        m.on = true, m.water = kind == ED_BEH_WATER, m.opacity = m.water ? 40 : 100;
        return EdLvSetMirror(object, &m) && EdLvSave();
    }
    case ED_BEH_PIT: {
        if (zone < 0) return EdFail("Çukur bir alandır.");
        EdPit pit = EdLvPit(object);
        pit.on = true;
        return EdLvSetPit(object, &pit) && EdLvSave();
    }
    }
    return EdFail("Bilinmeyen davranış.");
}
