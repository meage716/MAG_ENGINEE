// Anlati analizi (Asama 18.2): diyaloglar, gorevler ve oyun durumu oyun calistirilmadan denetlenir. Bulgular icerik
// grafiginin bulgu listesine (MagContentGraph) dosya:satir ile eklenir; project_check ve editor Sorunlar paneli gosterir.
//   hata  - hic secilemeyen secenek: kosulun istedigi bayrak/deger/esya/gorev durumu hicbir yerde olusmuyor
//   hata  - ulasilamayan dugum (giristen; hic secilemeyen secenekler kapali sayilir)
//   hata  - iki kez verilebilen odul: tekrarlanabilir secenek esya/deger/gorev ilerlemesi veriyor, kendi kosulunu kapatmiyor
//   hata  - tamamlanamayan gorev: baslatiliyor ama ilerletilmiyor (ya da tersi)
//   uyari - kodda okunan (Get(GAME, AD)) ama hicbir yerde set edilmeyen deger/bayrak
//   hata  - metinsiz dugumlerin dongusu (25.6a): oyuncu bir sey gormeden ayni dugumlere doner
// "Olusur": diyalog etkileri, gorev odulleri ve kod (Set/Add(GAME, AD), Once(AD), AddItem/Pickup, StartQuest/AdvanceQuest).
// Kodda cozulemeyen bir arguman (ifade, betigin kendi enum'u) o turun hepsini "olusabilir" sayar: yanlis hata verilmez.
typedef struct {
    bool flag[MAG_STATE_LIMIT], value[MAG_STATE_LIMIT], item[MAG_ITEM_MAX_KINDS], started[MN_QUESTS], advanced[MN_QUESTS],
        failed[MN_QUESTS], any_flag, any_value, any_item, any_quest;
} MnWrites;
// Butun oyun kodu (betikler + src/game/*.c) tek metin; bosluklar atilir ("Set(GAME,1,1)" kalibi icin).
static char* MnLoadCode(void) {
    const size_t one = 1u << 20; // tek dosya (ML_SOURCE_BYTES)
    size_t cap = 8u << 20, at = 0;
    char* all = malloc(cap);
    char* text = malloc(one);
    if (!all || !text) {
        free(all);
        free(text);
        return NULL;
    }
    all[0] = 0;
    static char extras[32][260];
    int extra = MagScriptExtras(&mag_project, extras, 32);
    for (int i = 0; i < mag_project.count + extra; ++i)
        if ((i >= mag_project.count || mag_project.entries[i].type == MAG_CONTENT_SCRIPT) &&
            MagReadDataText(i < mag_project.count ? mag_project.entries[i].file : extras[i - mag_project.count], text, one)) {
            for (const char* p = text; *p && at + 2 < cap; ++p)
                if (*p != ' ' && *p != '\t' && *p != '\r') all[at++] = *p;
            all[at++] = '\n';
            all[at] = 0;
        }
    wchar_t root[1024], pattern[1200];
    if (MagGraphDataPath("x", root, 1024)) {
        wchar_t* slash = wcsrchr(root, L'\\');
        if (slash) *slash = 0;
        swprintf_s(pattern, 1200, L"%ls\\..\\src\\game\\*.c", root);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW(pattern, &f);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                wchar_t path[1300];
                swprintf_s(path, 1300, L"%ls\\..\\src\\game\\%ls", root, f.cFileName);
                FILE* file = NULL;
                if (!_wfopen_s(&file, path, L"rb") && file) {
                    size_t n = fread(text, 1, one - 1, file);
                    text[n] = 0;
                    fclose(file);
                    for (const char* p = text; *p && at + 2 < cap; ++p)
                        if (*p != ' ' && *p != '\t' && *p != '\r') all[at++] = *p;
                    all[at++] = '\n';
                    all[at] = 0;
                }
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    free(text);
    return all;
}
// GAME adi/numarasi: bayrak 0..511, deger 512..1023 (project.mag flag/value adlari ya da sayi). -1: cozulemedi.
static int MnGameId(const char* token) {
    if (token[0] >= '0' && token[0] <= '9') {
        int n = atoi(token);
        return n >= 0 && n < 2 * MAG_STATE_LIMIT ? n : -1;
    }
    for (int i = 0; i < mag_project.flag_count; ++i) {
        char c[72];
        MagConstantName(mag_project.flags[i], c, sizeof(c));
        if (!strcmp(c, token)) return i;
    }
    for (int i = 0; i < mag_project.value_count; ++i) {
        char c[72];
        MagConstantName(mag_project.values[i], c, sizeof(c));
        if (!strcmp(c, token)) return MAG_STATE_LIMIT + i;
    }
    return -1;
}
static int MnItemId(const char* token) {
    if (token[0] >= '0' && token[0] <= '9') {
        int n = atoi(token);
        return n >= 0 && n < MAG_ITEM_MAX_KINDS ? n : -1;
    }
    int k = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ITEM) {
            char c[72];
            MagConstantName(mag_project.entries[i].id, c, sizeof(c));
            if (!strcmp(c, token)) return k;
            ++k;
        }
    return -1;
}
// call( kaliplarinin argument'indaki kelime (bosluksuz kodda). visit(token) her eslesmede cagrilir.
static void MnCalls(const char* code, const char* call, int argument, void (*visit)(MnWrites*, const char*, int), MnWrites* w,
                    int tag) {
    size_t n = strlen(call);
    for (const char* p = strstr(code, call); p; p = strstr(p + n, call)) {
        if (p > code && MagGraphWord(p[-1])) continue;
        const char* a = p + n;
        for (int k = 0; k < argument && a; ++k) {
            a = strchr(a, ',');
            if (a) ++a;
        }
        if (!a) continue;
        char token[72];
        size_t t = 0;
        while (t < 71 && MagGraphWord(a[t])) {
            token[t] = a[t];
            ++t;
        }
        token[t] = 0;
        visit(w, token, tag);
    }
}
static void MnVisitGame(MnWrites* w, const char* token, int tag) {
    (void)tag;
    int id = MnGameId(token);
    if (id < 0) {
        w->any_flag = w->any_value = true;
        return;
    }
    if (id < MAG_STATE_LIMIT)
        w->flag[id] = true;
    else
        w->value[id - MAG_STATE_LIMIT] = true;
}
static void MnVisitItem(MnWrites* w, const char* token, int tag) {
    (void)tag;
    int id = MnItemId(token);
    if (id < 0)
        w->any_item = true;
    else
        w->item[id] = true;
}
static void MnVisitQuest(MnWrites* w, const char* token, int tag) {
    int id = token[0] >= '0' && token[0] <= '9' ? atoi(token) : -1;
    if (id < 0 || id >= MN_QUESTS) {
        w->any_quest = true;
        return;
    }
    if (tag == 0)
        w->started[id] = true;
    else if (tag == 1)
        w->advanced[id] = true;
    else
        w->failed[id] = true;
}
static bool MnCompare_(i64 a, int op, i64 b) {
    switch (op) {
    case MN_EQ: return a == b;
    case MN_NE: return a != b;
    case MN_GE: return a >= b;
    case MN_LE: return a <= b;
    case MN_GT: return a > b;
    default: return a < b;
    }
}
// Kosul hic dogru olabilir mi? Yazilmayan bayrak/deger/esya 0 kalir; gorev durumu 0, baslarsa 1, ilerlerse 2, basarisizsa 3.
static bool MnRulePossible(const MnRule* r, const MnWrites* w) {
    switch (r->kind) {
    case MN_FLAG: return w->any_flag || w->flag[r->id] || MnCompare_(0, r->op, r->expected);
    case MN_VALUE: return w->any_value || w->value[r->id] || MnCompare_(0, r->op, r->expected);
    case MN_ITEM: return w->any_item || w->item[r->id] || MnCompare_(0, r->op, r->expected);
    case MN_QUEST_STATUS: {
        if (w->any_quest || MnCompare_(0, r->op, r->expected)) return true;
        if (w->started[r->id] && MnCompare_(1, r->op, r->expected)) return true;
        if (w->started[r->id] && w->advanced[r->id] && MnCompare_(2, r->op, r->expected)) return true;
        return w->started[r->id] && w->failed[r->id] && MnCompare_(3, r->op, r->expected);
    }
    case MN_COUNT: return true; // oynayis sayaci: oyuncu buyutur (Eksikler 7)
    default: return w->any_quest || w->advanced[r->id] || MnCompare_(0, r->op, r->expected);
    }
}
static bool MnChoicePossible(const MnChoice* c, const MnWrites* w, int* blocking) {
    *blocking = -1;
    if (!c->rules) return true;
    bool any = false;
    for (int i = 0; i < c->rules; ++i) {
        bool ok = MnRulePossible(&c->rule[i], w);
        if (!ok && *blocking < 0) *blocking = i;
        any = any || ok;
        if (!c->any && !ok) return false;
    }
    return c->any ? any : true;
}
// Kosuldaki hedefin okunur adi: value trust, item @item.key, quest @quest.x.
static void MnTarget(const MnDefinitions* defs, int kind, int id, char* out, size_t cap) {
    if (kind == MN_COUNT)
        sprintf_s(out, cap, "count %s", id >= 0 && id < MAG_COUNTS ? mag_count_names[id] : "?");
    else if (kind == MN_FLAG)
        sprintf_s(out, cap, "flag %s", id < mag_project.flag_count ? mag_project.flags[id] : "?");
    else if (kind == MN_VALUE)
        sprintf_s(out, cap, "value %s", id < mag_project.value_count ? mag_project.values[id] : "?");
    else if (kind == MN_ITEM) {
        int k = 0;
        const char* name = "?";
        for (int i = 0; i < mag_project.count; ++i)
            if (mag_project.entries[i].type == MAG_CONTENT_ITEM) {
                if (k == id) name = mag_project.entries[i].id;
                ++k;
            }
        sprintf_s(out, cap, "item @%s", name);
    } else
        sprintf_s(out, cap, "quest %s @%s", kind == MN_QUEST_STATUS ? "status" : "step",
                  defs->quests[id].defined ? defs->quests[id].key : "?");
    if (strstr(out, " ?")) {
        char number[16];
        sprintf_s(number, sizeof(number), " #%d", id);
        strcat_s(out, cap, number);
    }
}
static void MnFinding(MagContentGraph* g, bool error, const char* key, int line, const char* text) {
    int asset = MagFindContent(key);
    const char* file = asset >= 0 ? mag_project.entries[asset].file : key;
    wchar_t path[1024];
    bool full = asset >= 0 && MagGraphDataPath(file, path, 1024);
    int room = -1;
    MagGraphFinding_(g, error, room, file, full ? path : NULL, line, text);
}
static bool MnHasAlt(const MnDefinitions* defs, int node) { // dugumun akilli cevabi var mi (Eksikler 7)
    const MnDialogue* d = &defs->dialogues[defs->nodes[node].dialogue];
    for (int k = d->first_choice; k < d->first_choice + d->choice_count; ++k)
        if (defs->choices[k].alt && defs->choices[k].node == node) return true;
    return false;
}
static void MagAnalyzeNarrative(MagContentGraph* g, const MnDefinitions* defs) {
    static MnWrites w;
    memset(&w, 0, sizeof(w));
    char* code = MnLoadCode();
    // Yazanlar: diyalog etkileri, gorev odulleri, kod.
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < (pass ? defs->nodes_count : defs->choices_count); ++k) {
            int count =
                pass ? defs->nodes[k].effects : defs->choices[k].effects; // secenek etkileri ve dugum giris etkileri (25.6a)
            for (int e = 0; e < count; ++e) {
                const MnEffect* x = pass ? &defs->nodes[k].effect[e] : &defs->choices[k].effect[e];
                switch (x->kind) {
                case MN_SETFLAG: w.flag[x->id] = true; break;
                case MN_SETVALUE:
                case MN_ADDVALUE: w.value[x->id] = true; break;
                case MN_GIVE: w.item[x->id] = true; break;
                case MN_START: w.started[x->id] = true; break;
                case MN_ADVANCE: w.advanced[x->id] = true; break;
                case MN_FAIL: w.failed[x->id] = true; break;
                default: break;
                }
            }
        }
    for (int q = 0; q < MN_QUESTS; ++q)
        if (defs->quests[q].defined)
            for (int e = 0; e < defs->quests[q].rewards; ++e) {
                const MnEffect* x = &defs->quests[q].reward[e];
                if (x->kind == MN_SETFLAG)
                    w.flag[x->id] = true;
                else if (x->kind <= MN_ADDVALUE)
                    w.value[x->id] = true;
                else if (x->kind == MN_GIVE)
                    w.item[x->id] = true;
            }
    if (code) {
        MnCalls(code, "Set(GAME,", 0, MnVisitGame, &w, 0);
        MnCalls(code, "Add(GAME,", 0, MnVisitGame, &w, 0);
        MnCalls(code, "Once(", 0, MnVisitGame, &w, 0);
        MnCalls(code, "AddItem(", 0, MnVisitItem, &w, 0);
        MnCalls(code, "Pickup(", 1, MnVisitItem, &w, 0);
        MnCalls(code, "TradeItem(", 1, MnVisitItem, &w, 0);
        MnCalls(code, "StartQuest(", 0, MnVisitQuest, &w, 0);
        MnCalls(code, "AdvanceQuest(", 0, MnVisitQuest, &w, 1);
        MnCalls(code, "EndQuest(", 0, MnVisitQuest, &w, 1);
    }
    char text[240];
    // Hic secilemeyen secenekler.
    static bool dead[MN_CHOICES], reached[MN_NODES], seen[MN_NODES];
    static int stack[MN_NODES];
    memset(dead, 0, sizeof(dead));
    for (int k = 0; k < defs->choices_count; ++k) {
        const MnChoice* c = &defs->choices[k];
        int blocking;
        if (MnChoicePossible(c, &w, &blocking)) continue;
        dead[k] = true;
        const MnRule* r = &c->rule[blocking < 0 ? 0 : blocking];
        const MnDialogue* d = &defs->dialogues[defs->nodes[c->node].dialogue];
        char target[96];
        MnTarget(defs, r->kind, r->id, target, sizeof(target));
        static const char* ops[] = {"==", "!=", ">=", "<=", ">", "<"};
        sprintf_s(text, sizeof(text), "%s '%s' can never be %s: %s never becomes %s %lld (nothing sets it)",
                  c->alt ? "reply" : "choice", c->key, c->alt ? "said" : "chosen", target, ops[r->op], (long long)r->expected);
        MnFinding(g, true, d->key, r->line, text);
    }
    // Ulasilamayan dugumler: giristen dugum next'i ve secilebilen seceneklerin next'i.
    for (int s = 0; s < MN_DIALOGUES; ++s) {
        const MnDialogue* d = &defs->dialogues[s];
        if (!d->defined) continue;
        memset(reached, 0, sizeof(reached));
        const int node_end = d->first_node + d->node_count, choice_end = d->first_choice + d->choice_count;
        int entry = MnNodeIndex(defs, s, d->entry);
        if (entry < 0) continue;
        reached[entry] = true;
        for (bool changed = true; changed;) {
            changed = false;
            for (int i = d->first_node; i < node_end; ++i)
                if (reached[i]) {
                    int n = MnNodeIndex(defs, s, defs->nodes[i].next);
                    if (n >= 0 && !reached[n]) {
                        reached[n] = true;
                        changed = true;
                    }
                }
            for (int k = d->first_choice; k < choice_end; ++k)
                if (!dead[k] && !defs->choices[k].alt && reached[defs->choices[k].node]) {
                    int n = MnNodeIndex(defs, s, defs->choices[k].next);
                    if (n >= 0 && !reached[n]) {
                        reached[n] = true;
                        changed = true;
                    }
                }
        }
        for (int i = d->first_node; i < node_end; ++i)
            if (!reached[i]) {
                sprintf_s(text, sizeof(text), "node '%s' is never reached from entry '%s'", defs->nodes[i].key, d->entry);
                MnFinding(g, true, d->key, defs->nodes[i].line, text);
            }
    }
    // Metinsiz dugum dongusu (25.6a): metinsiz dugumden yalniz metinsiz dugumlere gidilerek ayni dugume donuluyor.
    for (int start = 0; start < defs->nodes_count; ++start) {
        const MnNode* s0 = &defs->nodes[start];
        if (s0->text[0] || MnHasAlt(defs, start)) continue;
        memset(seen, 0, sizeof(seen));
        int top = 0;
        stack[top++] = start;
        bool loop = false, smaller = false;
        while (top && !loop) {
            int at = stack[--top];
            const MnNode* n = &defs->nodes[at];
            const MnDialogue* own = &defs->dialogues[n->dialogue];
            for (int k = own->first_choice - 1; k < own->first_choice + own->choice_count; ++k) { // once next, sonra secenekler
                if (k >= own->first_choice && (defs->choices[k].node != at || defs->choices[k].alt)) continue;
                int to = MnNodeIndex(defs, n->dialogue, k < own->first_choice ? n->next : defs->choices[k].next);
                if (to < 0 || defs->nodes[to].text[0] || MnHasAlt(defs, to)) continue;
                if (to == start) {
                    loop = true;
                    break;
                }
                if (!seen[to]) {
                    seen[to] = true;
                    if (to < start) smaller = true;
                    stack[top++] = to;
                }
            }
        }
        if (loop && !smaller) {
            sprintf_s(text, sizeof(text),
                      "nodes without text loop forever from '%s': the player never sees a line (add text or an exit)", s0->key);
            MnFinding(g, true, defs->dialogues[s0->dialogue].key, s0->line, text);
        }
    }
    // Iki kez verilebilen odul: tekrarlanabilir secenek, kendi kosulunu degistirmeyen odul.
    for (int k = 0; k < defs->choices_count; ++k) {
        const MnChoice* c = &defs->choices[k];
        if (c->once || dead[k]) continue;
        int reward = -1;
        for (int e = 0; e < c->effects && reward < 0; ++e)
            if (c->effect[e].kind == MN_GIVE || c->effect[e].kind == MN_ADDVALUE || c->effect[e].kind == MN_ADVANCE) reward = e;
        if (reward < 0) continue;
        bool guarded = false;
        for (int i = 0; i < c->rules; ++i)
            for (int e = 0; e < c->effects; ++e) {
                const MnRule* r = &c->rule[i];
                const MnEffect* x = &c->effect[e];
                if ((r->kind == MN_FLAG && x->kind == MN_SETFLAG && r->id == x->id) ||
                    (r->kind == MN_VALUE && (x->kind == MN_SETVALUE || x->kind == MN_ADDVALUE) && r->id == x->id) ||
                    (r->kind == MN_ITEM && x->kind == MN_TAKE && r->id == x->id) ||
                    (r->kind >= MN_QUEST_STATUS && r->kind <= MN_QUEST_STEP && x->kind >= MN_START && x->kind <= MN_FAIL &&
                     r->id == x->id))
                    guarded = true;
            }
        if (guarded) continue;
        const MnDialogue* d = &defs->dialogues[defs->nodes[c->node].dialogue];
        sprintf_s(
            text, sizeof(text),
            "reward can be given twice: choice '%s' is repeatable and its condition does not change when the reward is given (use once or a guarding condition)",
            c->key);
        MnFinding(g, true, d->key, c->line, text);
    }
    // Yazi tipi kapsami (Asama 21.1, uyari): konusanin fontu (ya da ayarlardaki varsayilan) ve yedekleri metindeki bir harfi cizemiyor.
    {
        char fallback_font[64] = {0};
        for (int a = 0; a < mag_project.count && !fallback_font[0]; ++a)
            if (mag_project.entries[a].type == MAG_CONTENT_SETTINGS) {
                MagSettings s = {0};
                const char* chain[8];
                if (MagLoadSettings(mag_project.entries[a].file, &s, chain, 0))
                    strcpy_s(fallback_font, sizeof(fallback_font), s.font);
            }
        static MnLayout cover;
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < (pass ? defs->choices_count : defs->nodes_count); ++k) {
                const MnNode* node = pass ? &defs->nodes[defs->choices[k].node] : &defs->nodes[k];
                const MnDialogue* d = &defs->dialogues[node->dialogue];
                int speaker = node->character >= 0 ? node->character : d->character;
                const MnCharacter* who = speaker >= 0 ? &defs->characters[speaker] : NULL;
                const char* ref = who && who->font[0] ? who->font : fallback_font;
                if (!ref[0] || !strcmp(ref, "pixel")) continue;
                int font = MagFontFind(ref);
                if (font <= 0) continue;
                const char* body = MagExpand(pass ? defs->choices[k].text : node->text);
                if (!MnLayoutTextPx(body, pass && !defs->choices[k].alt ? NULL : who, 0, 0, 0, &cover)) continue;
                for (int i = 0; i < cover.count; ++i) {
                    size_t used;
                    u32 c = MagUTF8(body + cover.glyph[i].byte, cover.glyph[i].len, &used);
                    if (c == ' ' || c == '\n' || MagFontHas(MagFontResolve(font, c), c)) continue;
                    char glyph[8] = {0};
                    memcpy(glyph, body + cover.glyph[i].byte, cover.glyph[i].len < 7 ? cover.glyph[i].len : 7);
                    sprintf_s(text, sizeof(text),
                              "font %s cannot draw '%s' (U+%04X) in %s '%s' - add a font with this letter or a fallback", ref,
                              glyph, c, pass ? "choice" : "node", pass ? defs->choices[k].key : node->key);
                    MnFinding(g, false, d->key, pass ? defs->choices[k].line : node->line, text);
                    break;
                }
            }
    }
    // Gorevler: baslatilan ama ilerletilmeyen ya da tersi.
    for (int q = 0; q < MN_QUESTS; ++q) {
        const MnQuest* quest = &defs->quests[q];
        if (!quest->defined || w.any_quest) continue;
        int start_line = 0, advance_line = 0;
        const char* start_key = quest->key;
        const char* advance_key = quest->key;
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < (pass ? defs->nodes_count : defs->choices_count); ++k)
                for (int e = 0; e < (pass ? defs->nodes[k].effects : defs->choices[k].effects); ++e) {
                    const MnEffect* x = pass ? &defs->nodes[k].effect[e] : &defs->choices[k].effect[e];
                    const char* key =
                        defs->dialogues[pass ? defs->nodes[k].dialogue : defs->nodes[defs->choices[k].node].dialogue].key;
                    if (x->id == q && x->kind == MN_START && !start_line) {
                        start_line = x->line;
                        start_key = key;
                    }
                    if (x->id == q && x->kind == MN_ADVANCE && !advance_line) {
                        advance_line = x->line;
                        advance_key = key;
                    }
                }
        if (w.started[q] && !w.advanced[q]) {
            sprintf_s(text, sizeof(text), "quest @%s never completes: it is started but nothing advances it (%d steps)",
                      quest->key, quest->steps);
            MnFinding(g, true, start_key, start_line ? start_line : 1, text);
        } else if (w.advanced[q] && !w.started[q]) {
            sprintf_s(text, sizeof(text), "quest @%s is advanced but never started", quest->key);
            MnFinding(g, true, advance_key, advance_line ? advance_line : 1, text);
        }
    }
    // Kodda okunan ama hic set edilmeyen deger/bayrak (uyari).
    if (code && !w.any_flag && !w.any_value) {
        for (const char* p = strstr(code, "Get(GAME,"); p; p = strstr(p + 9, "Get(GAME,")) {
            char token[72];
            size_t t = 0;
            const char* a = p + 9;
            while (t < 71 && MagGraphWord(a[t])) {
                token[t] = a[t];
                ++t;
            }
            token[t] = 0;
            int id = MnGameId(token);
            if (id < 0 || (id < MAG_STATE_LIMIT ? w.flag[id] : w.value[id - MAG_STATE_LIMIT])) continue;
            sprintf_s(text, sizeof(text), "GAME %s is read in code but never set (Set/Add/Once or a dialogue effect)", token);
            bool told = false;
            for (int i = 0; i < g->finding_count; ++i) told = told || strstr(g->findings[i].text, text) != NULL;
            if (!told) MagGraphFinding_(g, false, -1, "project.mag", NULL, 1, text);
        }
    }
    // Ceviri (Asama 21.2): data/lang/<kod>.tsv. Eksik ya da bos ceviri kaynak dosya:satirla uyari; icerik kimligi gibi gorunup
    // projede olmayan ya da katalogda olmayan engine/ kimligi tsv:satirla uyari; isaretleri bozuk ceviri tsv:satirla hata.
    {
        wchar_t pattern[1024];
        if (MagGraphDataPath("lang", pattern, 1024) && !wcscat_s(pattern, 1024, L"\\*.tsv")) {
            WIN32_FIND_DATAW found;
            HANDLE h = FindFirstFileW(pattern, &found);
            MagTrTable table = {0};
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    char name[64];
                    if (!WideCharToMultiByte(CP_UTF8, 0, found.cFileName, -1, name, sizeof(name), NULL, NULL)) continue;
                    char* dot = strrchr(name, '.');
                    if (!dot) continue;
                    *dot = 0;
                    if (!MagLanguageCode(name)) continue;
                    char file[96];
                    sprintf_s(file, sizeof(file), "lang/%s.tsv", name);
                    wchar_t full[1024];
                    bool have_path = MagGraphDataPath(file, full, 1024);
                    char* data = NULL;
                    if (!MagTrReadFile(file, &data)) continue;
                    char error[200];
                    if (!MagTrParse(data, &table, error, sizeof(error))) {
                        int line = 0;
                        sscanf_s(error, "line %d", &line);
                        sprintf_s(text, sizeof(text), "%s: %s", file, error);
                        MagGraphFinding_(g, true, -1, file, have_path ? full : NULL, line ? line : 1, text);
                        free(data);
                        continue;
                    }
                    char id[112];
                    // Diyalog dugum ve secenekleri
                    for (int pass = 0; pass < 2; ++pass)
                        for (int k = 0; k < (pass ? defs->choices_count : defs->nodes_count); ++k) {
                            const MnNode* node = pass ? &defs->nodes[defs->choices[k].node] : &defs->nodes[k];
                            const MnDialogue* d = &defs->dialogues[node->dialogue];
                            if (!(pass ? defs->choices[k].text : node->text)[0])
                                continue; // metinsiz dugum ve kosul dali: cevrilecek metin yok (25.6a)
                            sprintf_s(id, sizeof(id), "%s/%s", d->key, pass ? defs->choices[k].key : node->key);
                            const int e = MagTrFind(&table, id);
                            if (e < 0) {
                                sprintf_s(text, sizeof(text), "%s: missing translation for %s", file, id);
                                MnFinding(g, false, d->key, pass ? defs->choices[k].line : node->line, text);
                                continue;
                            }
                            static MnLayout check;
                            int speaker = node->character >= 0 ? node->character : d->character;
                            const bool reply = pass && defs->choices[k].alt; // akilli cevap karakterin sozudur
                            const MnCharacter* who = (!pass || reply) && speaker >= 0 ? &defs->characters[speaker] : NULL;
                            if (!MnLayoutText(MagExpand(table.entries[e].text), who, 0, 0, &check)) {
                                sprintf_s(text, sizeof(text), "%s: translation of %s: %.120s", file, id, check.error);
                                MagGraphFinding_(g, true, -1, file, have_path ? full : NULL, table.entries[e].line, text);
                            }
                        }
                    // Karakter adlari, gorev basliklari, esya adlari ve aciklamalari
                    for (int a = 0; a < mag_project.count; ++a) {
                        if (mag_project.entries[a].type != MAG_CONTENT_UI) continue;
                        static MagScreenDef screen;
                        static char source[32768];
                        if (!MagReadDataText(mag_project.entries[a].file, source, sizeof(source))) continue;
                        memset(&screen, 0, sizeof(screen));
                        strcpy_s(screen.id, sizeof(screen.id), mag_project.entries[a].id);
                        if (!MagScreenParse(source, &screen)) continue;
                        const char* own = NULL;
                        for (int part = 0, at_line = 0; MagScreenWordAt(&screen, part, id, sizeof(id), &own, &at_line); ++part) {
                            const bool ok = MagTrFind(&table, id) >= 0;
                            if (!ok) {
                                sprintf_s(text, sizeof(text), "%s: missing translation for %s", file, id);
                                wchar_t src[1024];
                                bool p = MagGraphDataPath(mag_project.entries[a].file, src, 1024);
                                MagGraphFinding_(g, false, -1, mag_project.entries[a].file, p ? src : NULL, at_line, text);
                            }
                        }
                    }
                    for (int a = 0; a < mag_project.count; ++a) { // ara sahneler: alt yazi, secim, yazi katmani (Eksikler 8)
                        if (mag_project.entries[a].type != MAG_CONTENT_CINEMA) continue;
                        static MagCinemaDef scene;
                        static char source[262144];
                        if (!MagReadDataText(mag_project.entries[a].file, source, sizeof(source))) continue;
                        memset(&scene, 0, sizeof(scene));
                        scene.asset = a;
                        strcpy_s(scene.id, sizeof(scene.id), mag_project.entries[a].id);
                        if (!MagCinemaParse(source, &scene)) continue;
                        char key[48];
                        for (int part = 0, at_line = 0; MagCineTextAt(&scene, part, key, sizeof(key), NULL, &at_line); ++part) {
                            sprintf_s(id, sizeof(id), "%.60s/%.48s", scene.id, key);
                            const bool ok = MagTrFind(&table, id) >= 0;
                            if (ok) continue;
                            sprintf_s(text, sizeof(text), "%s: missing translation for %s", file, id);
                            wchar_t src[1024];
                            bool p = MagGraphDataPath(mag_project.entries[a].file, src, 1024);
                            MagGraphFinding_(g, false, -1, mag_project.entries[a].file, p ? src : NULL, at_line, text);
                        }
                    }
                    for (int a = 0; a < mag_project.count; ++a) {
                        MagContentType t = mag_project.entries[a].type;
                        if (t != MAG_CONTENT_CHARACTER && t != MAG_CONTENT_QUEST && t != MAG_CONTENT_ITEM) continue;
                        static char source[32768]; // belge esyalari (sayfalar) 4 KB'tan uzun olur
                        if (!MagReadDataText(mag_project.entries[a].file, source, sizeof(source))) continue;
                        int line = 0, page = 0, alias = 0;
                        bool pictured = false;
                        char numbered[16];
                        for (char* cursor = source; *cursor;) {
                            ++line;
                            char* row = cursor;
                            while (*cursor && *cursor != '\n') ++cursor;
                            if (*cursor) *cursor++ = 0;
                            const char* field = t == MAG_CONTENT_CHARACTER ? (!strncmp(row, "name|", 5) ? "name" : NULL)
                                                : t == MAG_CONTENT_QUEST   ? (!strncmp(row, "title|", 6)   ? "title"
                                                                              : !strncmp(row, "about|", 6) ? "about"
                                                                                                           : NULL)
                                                                           : (!strncmp(row, "name ", 5)           ? "name"
                                                                              : !strncmp(row, "description ", 12) ? "description"
                                                                                                                  : NULL);
                            // Belge sayfalari (item.x/page1) ve kosullu adlar (character.x/name2): metin tablosuyla ayni kimlikler.
                            if (t == MAG_CONTENT_ITEM && !strncmp(row, "page_image ", 11))
                                page += !page || pictured, pictured = true;
                            if (t == MAG_CONTENT_ITEM && !strncmp(row, "page ", 5)) {
                                ++page, pictured = false;
                                if (row[5] && row[5] != '\r')
                                    sprintf_s(numbered, sizeof(numbered), "page%d", page), field = numbered;
                            }
                            if (t == MAG_CONTENT_CHARACTER && !strncmp(row, "name_if|", 8))
                                sprintf_s(numbered, sizeof(numbered), "name%d", ++alias + 1), field = numbered;
                            if (t == MAG_CONTENT_QUEST && !strncmp(row, "step|", 5))
                                sprintf_s(numbered, sizeof(numbered), "step%d", atoi(row + 5)), field = numbered;
                            if (!field) continue;
                            sprintf_s(id, sizeof(id), "%s/%s", mag_project.entries[a].id, field);
                            const bool ok = MagTrFind(&table, id) >= 0;
                            if (!ok) {
                                sprintf_s(text, sizeof(text), "%s: missing translation for %s", file, id);
                                wchar_t src[1024];
                                bool p = MagGraphDataPath(mag_project.entries[a].file, src, 1024);
                                MagGraphFinding_(g, false, -1, mag_project.entries[a].file, p ? src : NULL, line, text);
                            }
                        }
                    }
                    // Ses altyazilari ve basarimlar: yazilari project.mag'dedir (Eksikler 19)
                    for (int k = 0; k < mag_project.sound_option_count + mag_project.award_count * 2; ++k) {
                        const int part = k - mag_project.sound_option_count;
                        const MagSoundOption* o = part < 0 ? &mag_project.sound_options[k] : NULL;
                        const MagAwardDef* d = part < 0 ? NULL : &mag_project.awards[part / 2];
                        if (o ? !o->caption[0] : part % 2 && !d->about[0]) continue;
                        if (o)
                            sprintf_s(id, sizeof(id), "%.70s/caption", o->sound + 1);
                        else
                            sprintf_s(id, sizeof(id), "award.%s/%s", d->name, part % 2 ? "about" : "title");
                        if (MagTrFind(&table, id) >= 0) continue;
                        sprintf_s(text, sizeof(text), "%s: missing translation for %s", file, id);
                        wchar_t src[1024];
                        const bool p = MagGraphDataPath("project.mag", src, 1024);
                        MagGraphFinding_(g, false, -1, "project.mag", p ? src : NULL, o ? o->line : d->line, text);
                    }
                    // Bilinmeyen kimlikler
                    for (int e = 0; e < table.count; ++e) {
                        const char* rid = table.entries[e].id;
                        bool known = true;
                        if (!strncmp(rid, "engine/", 7)) {
                            known = false;
                            for (int m = 0; m < MSG_COUNT; ++m) known = known || !strcmp(rid + 7, mag_message_ids[m]);
                        } else {
                            char owner[80];
                            const char* slash = strchr(rid, '/');
                            size_t n = slash ? (size_t)(slash - rid) : 0;
                            if (n && n < sizeof(owner)) {
                                memcpy(owner, rid, n);
                                owner[n] = 0;
                                if (!strncmp(owner, "dialogue.", 9) || !strncmp(owner, "character.", 10) ||
                                    !strncmp(owner, "quest.", 6) || !strncmp(owner, "item.", 5) || !strncmp(owner, "ui.", 3) ||
                                    !strncmp(owner, "cinema.", 7) || !strncmp(owner, "sound.", 6)) {
                                    int asset = MagFindContent(owner);
                                    known = asset >= 0;
                                    if (known && !strncmp(owner, "dialogue.", 9)) {
                                        char part[64];
                                        strncpy_s(part, sizeof(part), slash + 1, _TRUNCATE);
                                        char* voice = strrchr(part, '/');
                                        if (voice && !strcmp(voice, "/voice")) { // baska dilde seslendirme (Eksikler 18)
                                            const char* sound = table.entries[e].text;
                                            const int s = sound[0] == '@' ? MagFindContent(sound + 1) : -1;
                                            *voice = 0;
                                            if (s < 0 || mag_project.entries[s].type != MAG_CONTENT_SOUND) {
                                                sprintf_s(text, sizeof(text), "%s: voice of %.80s: %.80s is not a project sound",
                                                          file, rid, sound);
                                                MagGraphFinding_(g, true, -1, file, have_path ? full : NULL,
                                                                 table.entries[e].line, text);
                                            }
                                        }
                                        known = false;
                                        for (int s = 0; s < MN_DIALOGUES && !known; ++s)
                                            if (defs->dialogues[s].defined && !strcmp(defs->dialogues[s].key, owner)) {
                                                known = MnNodeIndex(defs, s, part) >= 0 || MnChoiceIndex(defs, s, part) >= 0;
                                            }
                                    }
                                }
                            }
                        }
                        if (!strncmp(rid, "award.", 6)) { // award.ad/title, award.ad/about
                            char award[40];
                            const char* slash = strchr(rid, '/');
                            sprintf_s(award, sizeof(award), "%.*s", (int)(slash ? min(slash - rid - 6, 30) : 0), rid + 6);
                            known = MagAwardByName(award) >= 0;
                        }
                        if (!known) {
                            sprintf_s(text, sizeof(text),
                                      "%s: unknown id %.80s (not in the project or the engine message catalog)", file, rid);
                            MagGraphFinding_(g, false, -1, file, have_path ? full : NULL, table.entries[e].line, text);
                        }
                    }
                    free(data);
                } while (FindNextFileW(h, &found));
                FindClose(h);
            }
            MagTrFree(&table);
        }
    }
    free(code);
}
