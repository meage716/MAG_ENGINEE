// Senaryo gorunumu (Asama 25.6b): ayni diyalog duz metin olarak. Senarist tuval yerine senaryo gibi yazar; uygulayinca
// tuvalde gorunur (tek kaynak diyalog dosyasidir). Bicim:
//   == anahtar [Tur] (durum)        dugum basligi; tur yalniz konusma/secim disinda yazilir; durum: taslak, gözden geçir, tamam
//   // not                          dugumun notu (yalniz editor)
//   AD: metin                       konusan (karakterin adi) ve metin; ad yoksa diyalogun konusani
//   -> hedef                        devam: dugum anahtari, SON ya da @dialogue.x
//   * secenek metni -> hedef        secenek; sira korunur, kosul ve etkiler yerinde kalir
//   # ...                           bilgi (kosul, etki ozeti); okunurken atlanir
// Yeni baslik yeni konusma dugumu acar (tuvalde onceki dugumun sagina); metinden silinen dugum diyalogdan da silinir.
static const char* ed_story_status_names[4] = {"", "taslak", "gözden geçir", "tamam"};
static const u32 ed_story_status_colors[4] = {0, 0xE5C07B, 0x61AFEF, 0x98C379};

// Dugumun durumu ve notu (yalniz editor).
static bool EdStorySetStatus(int i, int status) {
    if (i < 0 || i >= ed_story.nodes || status < 0 || status > 3) return EdFail("Düğüm seçin.");
    ed_story.node[i].status = status;
    return EdStoryStore();
}
static bool EdStorySetNote(int i, const char* note) {
    if (i < 0 || i >= ed_story.nodes) return EdFail("Düğüm seçin.");
    strncpy_s(ed_story.node[i].note, sizeof(ed_story.node[i].note), note, _TRUNCATE);
    for (char* q = ed_story.node[i].note; *q; ++q)
        if (*q == '|' || *q == '\n' || *q == '\r') *q = ' ';
    return EdStoryStore();
}
// Karakter adi <-> basvuru (@character.x).
static bool EdScriptPersonName(const char* ref, char* out, size_t cap) {
    out[0] = 0;
    int a = ref && ref[0] ? EdFindAsset(ref) : -1;
    static MnCharacter who;
    if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_CHARACTER || !EdCharacterLoad(a, &who) || !who.name[0]) return false;
    strcpy_s(out, cap, who.name);
    return true;
}
static bool EdScriptPersonRef(const char* name, char* out, size_t cap) {
    static MnCharacter who;
    for (int a = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER && EdCharacterLoad(a, &who) && who.name[0] && !_stricmp(who.name, name)) {
            snprintf(out, cap, "@%s", ed.project.entries[a].id);
            return true;
        }
    return false;
}
static const char* EdScriptTarget(const char* next) { return !next[0] || !strcmp(next, "end") ? "SON" : next; }

// Diyalogdan senaryo metni (giris dugumu once).
static bool EdStoryScriptText(const EdDialogue* d, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    int order[ED_DLG_NODES], count = 0, entry = EdDlgNodeAt(d, d->entry);
    if (entry >= 0) order[count++] = entry;
    for (int i = 0; i < d->nodes; ++i)
        if (i != entry) order[count++] = i;
    bool ok = true;
    for (int o = 0; o < count && ok; ++o) {
        const EdDlgNode* k = &d->node[order[o]];
        int type = EdNodeType(d, order[o]);
        bool spoken = type == ED_NODE_SAY || type == ED_NODE_CHOICE;
        ok = AseAppend(out, cap, &at, "%s== %s", o ? "\n" : "", k->key);
        if (ok && !spoken) ok = AseAppend(out, cap, &at, " [%s]", ed_node_names[type]);
        if (ok && k->status > 0 && k->status < 4) ok = AseAppend(out, cap, &at, " (%s)", ed_story_status_names[k->status]);
        if (ok) ok = AseAppend(out, cap, &at, "\n");
        if (ok && k->note[0]) ok = AseAppend(out, cap, &at, "// %s\n", k->note);
        for (int e = 0; e < k->effects && ok; ++e) {
            char label[160];
            EdStoryEffectLabel(&k->effect[e], label, sizeof(label));
            ok = AseAppend(out, cap, &at, "# girince: %s\n", label);
        }
        if (ok && k->text[0]) {
            char name[96];
            bool named = EdScriptPersonName(k->who[0] ? k->who : d->speaker, name, sizeof(name));
            ok = named ? AseAppend(out, cap, &at, "%s: %s\n", name, k->text) : AseAppend(out, cap, &at, "%s\n", k->text);
        }
        int choices = 0;
        for (int j = 0; j < d->choices && ok; ++j) { // akilli cevaplar burada yalniz okunur (kartta duzenlenir)
            const EdDlgChoice* c = &d->choice[j];
            if (strcmp(c->alt, k->key)) continue;
            char rules[200] = "";
            EdStoryRulesLabel(c, rules, sizeof(rules));
            ok = AseAppend(out, cap, &at, "# [%s] %s\n", rules[0] ? rules : c->once ? "ilk kez" : "her zaman", c->text);
        }
        for (int j = 0; j < d->choices && ok; ++j) {
            const EdDlgChoice* c = &d->choice[j];
            if (strcmp(c->node, k->key)) continue;
            ++choices;
            char rules[200] = "";
            if (c->rules || c->effects) EdStoryRulesLabel(c, rules, sizeof(rules));
            ok = AseAppend(out, cap, &at, "* %s%s-> %s%s%s\n", c->text, c->text[0] ? " " : "", EdScriptTarget(c->next), rules[0] ? "   # " : "",
                           rules);
        }
        if (ok && (!choices || (strcmp(k->next, "end") && k->next[0]))) ok = AseAppend(out, cap, &at, "-> %s\n", EdScriptTarget(k->next));
    }
    return ok || EdFail("Senaryo metni çok uzun.");
}

static void EdScriptTrim(char* s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = 0;
    size_t k = 0;
    while (s[k] == ' ' || s[k] == '\t') ++k;
    if (k) memmove(s, s + k, n - k + 1);
}
static bool EdScriptFail(int line, const char* reason) {
    char m[200];
    snprintf(m, sizeof(m), "Senaryo satır %d: %s", line, reason);
    return EdFail(m);
}
// Hedef: SON -> end; anahtar ya da @dialogue.x oldugu gibi.
static void EdScriptTargetIn(const char* text, char* out, size_t cap) {
    if (!_stricmp(text, "SON") || !_stricmp(text, "end"))
        strcpy_s(out, cap, "end");
    else
        strncpy_s(out, cap, text, _TRUNCATE);
}
// Senaryo metnini diyaloga uygular (gecerliyse yazar). bad_line: hatali satir (0: yok).
static bool EdStoryApplyScript(const char* text, int* bad_line) {
    static EdDialogue d;
    static char copy[65536];
    static char body[2100];
    if (bad_line) *bad_line = 0;
    if (ed_story_asset < 0) return EdFail("Diyalog açık değil.");
    if (strlen(text) >= sizeof(copy)) return EdFail("Senaryo metni çok uzun.");
    d = ed_story;
    strcpy_s(copy, sizeof(copy), text);
    bool seen[ED_DLG_NODES] = {0};
    int current = -1, choice_index = 0, line = 0, last_x = 40, last_y = 40, first = -1;
    bool has_text = false;
    char who[72] = "";
    body[0] = 0;
#define ED_SCRIPT_FAIL(r) do { if (bad_line) *bad_line = line; return EdScriptFail(line, r); } while (0)
    // Dugum bitti: metin, konusan, fazla secenekler.
    for (char* cursor = copy;;) {
        bool end = !*cursor;
        char* row = cursor;
        if (!end) {
            ++line;
            while (*cursor && *cursor != '\n') ++cursor;
            if (*cursor) *cursor++ = 0;
            EdScriptTrim(row);
        }
        bool header = !end && !strncmp(row, "==", 2);
        if ((header || end) && current >= 0) {
            EdDlgNode* k = &d.node[current];
            if (has_text || k->text[0]) {
                EdDlgClean(body);
                strncpy_s(k->text, sizeof(k->text), body, _TRUNCATE);
                strcpy_s(k->who, sizeof(k->who), who);
            }
            for (int j = 0, nth = 0; j < d.choices;) { // metinde olmayan secenekler silinir
                if (!strcmp(d.choice[j].node, k->key) && nth++ >= choice_index) {
                    memmove(&d.choice[j], &d.choice[j + 1], (size_t)(d.choices - j - 1) * sizeof(d.choice[0]));
                    --d.choices;
                } else
                    ++j;
            }
            last_x = k->x, last_y = k->y;
        }
        if (end) break;
        if (!row[0] || row[0] == '#') continue;
        if (header) {
            char* p = row + 2;
            while (*p == ' ') ++p;
            char key[48] = "";
            size_t n = 0;
            while (*p && *p != ' ' && *p != '[' && *p != '(' && n < 47) key[n++] = *p++;
            key[n] = 0;
            int status = 0;
            char* open = strrchr(p, '(');
            if (open) {
                char word[32] = "";
                strncpy_s(word, sizeof(word), open + 1, _TRUNCATE);
                char* close = strchr(word, ')');
                if (close) *close = 0;
                for (int s = 1; s < 4; ++s)
                    if (!_stricmp(word, ed_story_status_names[s])) status = s;
                if (!status) ED_SCRIPT_FAIL("durum: taslak, gözden geçir ya da tamam");
            }
            if (!key[0]) { // anahtarsiz baslik: yeni anahtar
                for (int k = 1; k < 10000; ++k) {
                    snprintf(key, sizeof(key), "n%d", k);
                    if (EdDlgNodeAt(&d, key) < 0 && EdDlgChoiceAt(&d, key) < 0) break;
                }
            }
            if (!EdDlgKey(key)) ED_SCRIPT_FAIL("düğüm adı: harf, rakam, _ (en çok 47)");
            current = EdDlgNodeAt(&d, key);
            if (current >= 0 && seen[current]) ED_SCRIPT_FAIL("bu düğüm adı iki kez yazılmış");
            if (current < 0) {
                if (d.nodes == ED_DLG_NODES) ED_SCRIPT_FAIL("en çok 256 düğüm");
                if (EdDlgChoiceAt(&d, key) >= 0) ED_SCRIPT_FAIL("bu ad bir seçeneğin");
                current = d.nodes++;
                EdDlgNode* k = &d.node[current];
                memset(k, 0, sizeof(*k));
                strcpy_s(k->key, sizeof(k->key), key);
                strcpy_s(k->next, sizeof(k->next), "end");
                k->x = last_x + 280, k->y = last_y;
            }
            seen[current] = true;
            if (first < 0) first = current;
            d.node[current].status = status;
            d.node[current].note[0] = 0;
            choice_index = 0;
            has_text = false;
            body[0] = 0;
            who[0] = 0;
            continue;
        }
        if (current < 0) ED_SCRIPT_FAIL("önce '== ad' ile bir düğüm başlat");
        EdDlgNode* k = &d.node[current];
        if (!strncmp(row, "//", 2)) { // not
            char* note = row + 2;
            while (*note == ' ') ++note;
            size_t have = strlen(k->note);
            if (have && have + 1 < sizeof(k->note)) strcat_s(k->note, sizeof(k->note), " ");
            strncat_s(k->note, sizeof(k->note), note, _TRUNCATE);
            for (char* q = k->note; *q; ++q)
                if (*q == '|') *q = '/';
            continue;
        }
        if (!strncmp(row, "->", 2)) {
            char* target = row + 2;
            EdScriptTrim(target);
            if (!target[0]) ED_SCRIPT_FAIL("'->' arkasına hedef yaz (düğüm adı, SON ya da @dialogue.x)");
            EdScriptTargetIn(target, k->next, sizeof(k->next));
            continue;
        }
        if (row[0] == '*') { // secenek: metin -> hedef [# bilgi]
            char line_text[600];
            strncpy_s(line_text, sizeof(line_text), row + 1, _TRUNCATE);
            char* info = strstr(line_text, "   # ");
            if (info) *info = 0;
            char* arrow = strstr(line_text, "->");
            for (char* q = arrow; q && (q = strstr(q + 2, "->"));) arrow = q;
            if (!arrow) ED_SCRIPT_FAIL("seçenek: '* metin -> hedef'");
            *arrow = 0;
            char target[64];
            EdScriptTrim(arrow + 2);
            EdScriptTargetIn(arrow + 2, target, sizeof(target));
            EdScriptTrim(line_text);
            EdDlgClean(line_text);
            if (!target[0]) ED_SCRIPT_FAIL("seçeneğin hedefi yok");
            if (strlen(line_text) >= ED_CHOICE_TEXT) ED_SCRIPT_FAIL("seçenek metni en çok 300 bayt");
            int j = -1;
            for (int c = 0, nth = 0; c < d.choices && j < 0; ++c)
                if (!strcmp(d.choice[c].node, k->key) && nth++ == choice_index) j = c;
            if (j < 0) {
                if (d.choices == ED_DLG_CHOICES) ED_SCRIPT_FAIL("en çok 512 seçenek");
                j = d.choices++;
                EdDlgChoice* c = &d.choice[j];
                memset(c, 0, sizeof(*c));
                strcpy_s(c->node, sizeof(c->node), k->key);
                for (int n = 1; n < 10000; ++n) {
                    snprintf(c->key, sizeof(c->key), "c%d", n);
                    bool used = EdDlgNodeAt(&d, c->key) >= 0;
                    for (int q = 0; q < d.choices && !used; ++q) used = q != j && !strcmp(d.choice[q].key, c->key);
                    if (!used) break;
                }
            }
            strcpy_s(d.choice[j].text, sizeof(d.choice[j].text), line_text);
            strcpy_s(d.choice[j].next, sizeof(d.choice[j].next), target);
            ++choice_index;
            continue;
        }
        // Metin satiri: ilk satirda "AD: " karakter adiysa konusandir.
        char* say = row;
        if (!has_text) {
            char* colon = strstr(row, ": ");
            if (colon && colon - row < 64) {
                char name[72];
                memcpy(name, row, (size_t)(colon - row));
                name[colon - row] = 0;
                char ref[96];
                if (EdScriptPersonRef(name, ref, sizeof(ref))) {
                    if (strcmp(ref, d.speaker)) strncpy_s(who, sizeof(who), ref, _TRUNCATE);
                    say = colon + 2;
                }
            }
        }
        if (strlen(body) + strlen(say) + 2 >= sizeof(d.node[0].text)) ED_SCRIPT_FAIL("düğüm metni en çok 2048 bayt");
        if (body[0]) strcat_s(body, sizeof(body), " ");
        strcat_s(body, sizeof(body), say);
        has_text = true;
    }
    line = 0;
    // Metinde olmayan dugumler silinir (secenekleriyle).
    for (int i = d.nodes - 1; i >= 0; --i) {
        if (seen[i]) continue;
        for (int j = 0; j < d.choices;)
            if (!strcmp(d.choice[j].node, d.node[i].key) || !strcmp(d.choice[j].alt, d.node[i].key)) {
                memmove(&d.choice[j], &d.choice[j + 1], (size_t)(d.choices - j - 1) * sizeof(d.choice[0]));
                --d.choices;
            } else
                ++j;
        memmove(&d.node[i], &d.node[i + 1], (size_t)(d.nodes - i - 1) * sizeof(d.node[0]));
        memmove(&seen[i], &seen[i + 1], (size_t)(d.nodes - i - 1) * sizeof(seen[0]));
        --d.nodes;
        if (first > i) --first;
    }
    if (!d.nodes) return EdFail("Senaryo boş: en az bir '== ad' düğümü yaz.");
    if (EdDlgNodeAt(&d, d.entry) < 0) strcpy_s(d.entry, sizeof(d.entry), d.node[first >= 0 ? first : 0].key);
    // Hedefler var mi (yanlis yazilan ad en sik hata).
    for (int i = 0; i < d.nodes; ++i) {
        const char* targets[1 + ED_DLG_CHOICES];
        int nt = 0;
        targets[nt++] = d.node[i].next;
        for (int j = 0; j < d.choices; ++j)
            if (!strcmp(d.choice[j].node, d.node[i].key)) targets[nt++] = d.choice[j].next;
        for (int t = 0; t < nt; ++t)
            if (strcmp(targets[t], "end") && targets[t][0] != '@' && EdDlgNodeAt(&d, targets[t]) < 0) {
                char m[160];
                snprintf(m, sizeof(m), "'%s' düğümünün hedefi '%s' yok (düğüm adı, SON ya da @dialogue.x).", d.node[i].key, targets[t]);
                return EdFail(m);
            }
    }
#undef ED_SCRIPT_FAIL
    ed_story = d;
    return EdStoryStore();
}
