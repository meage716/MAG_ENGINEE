// Diyalog ve gorev duzenleyici (Asama 20.1). Diyalog dosyasi (MAG_DIALOGUE 1) bir modele okunur; grafik alaninda
// dugum, secenek, baglanti, kosul ve etki bu modelde degisir ve dosya yeniden yazilir (her islem tek geri alma adimi).
// Kosul/etki kimlikleri listeden secilen ADLARDIR (flag kapi_acik, value guven, item.anahtar); gorevler basliklariyla
// secilir. Dugum ve secenek anahtarlari bir kez uretilir ve degismez: metnin kararli kimligi <diyalog>/<anahtar>.
// Grafik konumlari motorun yok saydigi yorum satirlarinda: #@pos|anahtar|x|y. Karakter biyografisi ve lore ayri bir
// 'lore' icerigindedir; motor okumaz, bu yuzden lore degisikligi oyunu degistirmez.
// 25.6a: dugumun konusani (who|anahtar|@character.x), girince etkileri (do|anahtar|islem|hedef|miktar); metinsiz dugum
// kendiliginden ilerler (secenekleri kosul dalidir); next|@dialogue.x baska diyaloga atlar. Editorun dugum turu #@pos'un
// besinci alaninda, sahne cercevesi #@group|baslik|x|y|g|y satirinda (motor yok sayar).
typedef struct {
    char kind[8], id[64], op[4], value[24];
    int line; // dosyadaki satir (sorun rozetleri, 25.6a)
} EdDlgRule;
typedef struct {
    char op[8], target[64], amount[24];
    int line;
} EdDlgEffect;
typedef struct {
    char key[48], next[48], text[2049];
    int x, y;
    char who[72], type[12]; // 25.6a: konusan (bos: diyalogun), editor turu (bos: icerikten)
    int effects, line; // girince etkiler; dosyadaki satir (sorun rozetleri)
    EdDlgEffect effect[8];
    char note[160]; // 25.6b: yazarin notu (yalniz editor, '#@note')
    int status;     // 25.6b: 0 yok, 1 taslak, 2 gozden gecir, 3 tamam ('#@status')
    char picture[72]; // Eksikler 7: yakindan bakilan resim (picture|dugum|@image.x)
    bool best;        // metinsiz dugumde en ozel dal kazanir (pick|dugum|best)
    char voice[72], late[48]; // Eksikler 18: satirin sesi (voice|); sure dolunca secilen secenek (bos: ustunde durulan)
    int tenths;               // secmek icin sure, saniyenin onda biri (time|); 0: suresiz
} EdDlgNode;
// Eksikler 7: alt dolu ise secenek degil, o dugumun akilli cevabidir (alt|dugum|...); node bos kalir, boylece secenek
// sayan ve cizen kodun hicbiri onu secenek sanmaz. Kosullari secenekle ayni dizide ve ayni islemlerle degisir.
enum { ED_CHOICE_TEXT = MN_CHOICE_TEXT }; // motorla ayni sinir
typedef struct {
    char key[48], node[48], text[2049], next[48], alt[48];
    bool once, hidden, any;
    int rules, effects, line;
    EdDlgRule rule[8];
    EdDlgEffect effect[8];
    char voice[72]; // akilli cevabin sesi
} EdDlgChoice;
typedef struct {
    char title[64];
    int x, y, w, h;
} EdDlgGroup; // 25.6a: sahne cercevesi (yalniz editor)
enum { ED_DLG_NODES = 256, ED_DLG_CHOICES = 512, ED_NAME_LIST = 512 }; // tek diyalog; secim listesinde ad sayisi
typedef struct {
    char id[8], speaker[72], entry[48], script[72];
    int nodes, choices, groups;
    EdDlgNode node[ED_DLG_NODES];
    EdDlgChoice choice[ED_DLG_CHOICES];
    EdDlgGroup group[16];
} EdDialogue;
enum { ED_DLG_KINDS = 6 };
static const char* ed_dlg_kinds[ED_DLG_KINDS] = {"flag", "value", "item", "quest", "step", "count"}; // count: olum, yukleme ...
static const char* ed_dlg_ops[6] = {"eq", "ne", "ge", "le", "gt", "lt"};
static const char* ed_dlg_effects[9] = {"flag", "set", "add", "give", "take", "start", "advance", "fail", "after"};
static bool EdSecondsRead(const char* text, int* tenths);
static int EdDlgFields(char* row, char** cells, int max) {
    int count = 0;
    char* start = row;
    for (char* p = row;; ++p)
        if (*p == '|' || !*p) {
            bool end = !*p;
            *p = 0;
            if (count == max) return -1;
            while (*start == ' ' || *start == '\t') ++start;
            char* tail = start + strlen(start);
            while (tail > start && (tail[-1] == ' ' || tail[-1] == '\t' || tail[-1] == '\r')) *--tail = 0;
            cells[count++] = start;
            if (end) break;
            start = p + 1;
        }
    return count;
}
static bool EdDlgKey(const char* key) {
    size_t n = strlen(key);
    if (!n || n > 47) return false;
    for (const char* p = key; *p; ++p)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-' || *p == '.')) return false;
    return true;
}
static int EdDlgNodeAt(const EdDialogue* d, const char* key) {
    for (int i = 0; i < d->nodes; ++i)
        if (!strcmp(d->node[i].key, key)) return i;
    return -1;
}
static int EdDlgChoiceAt(const EdDialogue* d, const char* key) {
    for (int i = 0; i < d->choices; ++i)
        if (!strcmp(d->choice[i].key, key)) return i;
    return -1;
}
static bool EdDlgCopy(char* out, size_t cap, const char* in) {
    if (strlen(in) >= cap) return false;
    strcpy_s(out, cap, in);
    return true;
}
static bool EdDlgParse(const char* text, EdDialogue* d) {
    memset(d, 0, sizeof(*d));
    static char copy[EX_BYTES];
    if (strlen(text) >= sizeof(copy)) return EdFail("Diyalog 32 KiB'i aşıyor.");
    strcpy_s(copy, sizeof(copy), text);
    bool header = false;
    int line = 0;
    char* cursor = copy;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        int n = EdDlgFields(row, c, 12);
        if (n < 0) return EdFail("Diyalog: çok fazla alan.");
        if (!c[0][0]) continue;
        if (!strcmp(c[0], "#@pos") && (n == 4 || n == 5)) {
            int i = EdDlgNodeAt(d, c[1]);
            if (i >= 0) {
                d->node[i].x = atoi(c[2]);
                d->node[i].y = atoi(c[3]);
                if (n == 5) strncpy_s(d->node[i].type, sizeof(d->node[i].type), c[4], _TRUNCATE);
            }
            continue;
        }
        if (!strcmp(c[0], "#@note") && n == 3) { // 25.6b
            int i = EdDlgNodeAt(d, c[1]);
            if (i >= 0) strncpy_s(d->node[i].note, sizeof(d->node[i].note), c[2], _TRUNCATE);
            continue;
        }
        if (!strcmp(c[0], "#@status") && n == 3) {
            int i = EdDlgNodeAt(d, c[1]), s = atoi(c[2]);
            if (i >= 0 && s >= 0 && s <= 3) d->node[i].status = s;
            continue;
        }
        if (!strcmp(c[0], "#@group") && n == 6 && d->groups < 16) {
            EdDlgGroup* g = &d->group[d->groups++];
            strncpy_s(g->title, sizeof(g->title), c[1], _TRUNCATE);
            g->x = atoi(c[2]), g->y = atoi(c[3]), g->w = atoi(c[4]), g->h = atoi(c[5]);
            continue;
        }
        if (c[0][0] == '#') continue;
        if (!header) {
            if (n != 1 || strcmp(c[0], "MAG_DIALOGUE 1")) return EdFail("Diyalog: MAG_DIALOGUE 1 bekleniyor.");
            header = true;
            continue;
        }
        bool ok = true;
        if (!strcmp(c[0], "id") && n == 2)
            ok = EdDlgCopy(d->id, sizeof(d->id), c[1]);
        else if (!strcmp(c[0], "speaker") && n == 2)
            ok = EdDlgCopy(d->speaker, sizeof(d->speaker), c[1]);
        else if (!strcmp(c[0], "script") && n == 2)
            ok = EdDlgCopy(d->script, sizeof(d->script), c[1]);
        else if (!strcmp(c[0], "entry") && n == 2)
            ok = EdDlgCopy(d->entry, sizeof(d->entry), c[1]);
        else if (!strcmp(c[0], "node") && n == 4) {
            if (d->nodes == ED_DLG_NODES) return EdFail("Diyalog: en fazla 256 düğüm.");
            EdDlgNode* k = &d->node[d->nodes++];
            ok = EdDlgCopy(k->key, sizeof(k->key), c[1]) && EdDlgCopy(k->next, sizeof(k->next), c[2]) &&
                 EdDlgCopy(k->text, sizeof(k->text), c[3]);
            k->x = 40 + (d->nodes - 1) % 4 * 260;
            k->y = 40 + (d->nodes - 1) / 4 * 200;
            k->line = line;
        } else if (!strcmp(c[0], "choice") && n == 9) {
            if (d->choices == ED_DLG_CHOICES) return EdFail("Diyalog: en fazla 512 seçenek.");
            EdDlgChoice* k = &d->choice[d->choices++];
            ok = EdDlgCopy(k->node, sizeof(k->node), c[1]) && EdDlgCopy(k->key, sizeof(k->key), c[2]) &&
                 EdDlgCopy(k->text, ED_CHOICE_TEXT, c[3]) && EdDlgCopy(k->next, sizeof(k->next), c[4]);
            k->once = !strcmp(c[5], "once");
            k->hidden = !strcmp(c[6], "hide");
            k->any = !strcmp(c[7], "any");
            k->line = line;
        } else if (!strcmp(c[0], "alt") && n == 6) { // Eksikler 7: akilli cevap
            if (d->choices == ED_DLG_CHOICES) return EdFail("Diyalog: en fazla 512 seçenek ve akıllı cevap.");
            if (EdDlgNodeAt(d, c[1]) < 0) return EdFail("Diyalog: akıllı cevap bilinmeyen düğüme.");
            EdDlgChoice* k = &d->choice[d->choices++];
            ok = EdDlgCopy(k->alt, sizeof(k->alt), c[1]) && EdDlgCopy(k->key, sizeof(k->key), c[2]) &&
                 EdDlgCopy(k->text, sizeof(k->text), c[5]);
            strcpy_s(k->next, sizeof(k->next), "end");
            k->once = !strcmp(c[3], "once");
            k->any = !strcmp(c[4], "any");
            k->line = line;
        } else if (!strcmp(c[0], "pick") && n == 3) {
            int i = EdDlgNodeAt(d, c[1]);
            if (i < 0) return EdFail("Diyalog: pick bilinmeyen düğüme.");
            d->node[i].best = !strcmp(c[2], "best");
        } else if (!strcmp(c[0], "picture") && n == 3) {
            int i = EdDlgNodeAt(d, c[1]);
            if (i < 0) return EdFail("Diyalog: resim bilinmeyen düğüme.");
            ok = EdDlgCopy(d->node[i].picture, sizeof(d->node[i].picture), c[2]);
        } else if (!strcmp(c[0], "time") && (n == 3 || n == 4)) { // Eksikler 18
            int i = EdDlgNodeAt(d, c[1]);
            if (i < 0 || !EdSecondsRead(c[2], &d->node[i].tenths)) return EdFail("Diyalog: süre 1-600 saniye olmalı ve düğümünden sonra yazılmalı.");
            ok = EdDlgCopy(d->node[i].late, sizeof(d->node[i].late), n == 4 ? c[3] : "");
        } else if (!strcmp(c[0], "voice") && (n == 3 || n == 4)) {
            int i = EdDlgNodeAt(d, c[1]), j = n == 4 ? EdDlgChoiceAt(d, c[3]) : -1;
            if (i < 0 || (n == 4 && (j < 0 || strcmp(d->choice[j].alt, c[1])))) return EdFail("Diyalog: ses bilinmeyen satıra.");
            ok = EdDlgCopy(j >= 0 ? d->choice[j].voice : d->node[i].voice, sizeof(d->node[i].voice), c[2]);
        } else if (!strcmp(c[0], "condition") && n == 6) {
            int j = EdDlgChoiceAt(d, c[1]);
            if (j < 0 || d->choice[j].rules == 8) return EdFail("Diyalog: koşul bilinmeyen seçeneğe ya da 8'den fazla.");
            EdDlgRule* r = &d->choice[j].rule[d->choice[j].rules++];
            r->line = line;
            ok = EdDlgCopy(r->kind, sizeof(r->kind), c[2]) && EdDlgCopy(r->id, sizeof(r->id), c[3]) &&
                 EdDlgCopy(r->op, sizeof(r->op), c[4]) && EdDlgCopy(r->value, sizeof(r->value), c[5]);
        } else if (!strcmp(c[0], "effect") && n == 5) {
            int j = EdDlgChoiceAt(d, c[1]);
            if (j < 0 || d->choice[j].effects == 8) return EdFail("Diyalog: etki bilinmeyen seçeneğe ya da 8'den fazla.");
            EdDlgEffect* e = &d->choice[j].effect[d->choice[j].effects++];
            e->line = line;
            ok = EdDlgCopy(e->op, sizeof(e->op), c[2]) && EdDlgCopy(e->target, sizeof(e->target), c[3]) &&
                 EdDlgCopy(e->amount, sizeof(e->amount), c[4]);
        } else if (!strcmp(c[0], "who") && n == 3) {
            int i = EdDlgNodeAt(d, c[1]);
            if (i < 0) return EdFail("Diyalog: konuşan bilinmeyen düğüme.");
            ok = EdDlgCopy(d->node[i].who, sizeof(d->node[i].who), c[2]);
        } else if (!strcmp(c[0], "do") && n == 5) {
            int i = EdDlgNodeAt(d, c[1]);
            if (i < 0 || d->node[i].effects == 8) return EdFail("Diyalog: düğüm etkisi bilinmeyen düğüme ya da 8'den fazla.");
            EdDlgEffect* e = &d->node[i].effect[d->node[i].effects++];
            e->line = line;
            ok = EdDlgCopy(e->op, sizeof(e->op), c[2]) && EdDlgCopy(e->target, sizeof(e->target), c[3]) &&
                 EdDlgCopy(e->amount, sizeof(e->amount), c[4]);
        } else {
            char m[96];
            snprintf(m, sizeof(m), "Diyalog satır %d: bilinmeyen kayıt.", line);
            return EdFail(m);
        }
        if (!ok) {
            char m[96];
            snprintf(m, sizeof(m), "Diyalog satır %d: alan çok uzun.", line);
            return EdFail(m);
        }
    }
    return header ? true : EdFail("Diyalog: MAG_DIALOGUE 1 bekleniyor.");
}
// Metin '|' ve satir sonu tasiyamaz: '/' ve bosluk olur.
static void EdDlgClean(char* text) {
    for (char* p = text; *p; ++p) {
        if (*p == '|')
            *p = '/';
        else if (*p == '\r' || *p == '\n' || *p == '\t')
            *p = ' ';
    }
}
// Saniye alani: "4", "4.5", "4,5"; bos ya da 0 suresiz. tenths: onda bir saniye (motor en az 1, en cok 600 saniye alir).
static bool EdSecondsRead(const char* text, int* tenths) {
    int whole = 0, tenth = 0, digits = 0;
    while (*text == ' ') ++text;
    for (; *text >= '0' && *text <= '9' && digits < 4; ++text, ++digits) whole = whole * 10 + (*text - '0');
    if (digits && (*text == '.' || *text == ',') && text[1] >= '0' && text[1] <= '9') tenth = text[1] - '0', text += 2;
    while (*text == ' ') ++text;
    const int v = whole * 10 + tenth;
    if (*text || (v && (v < 10 || v > 6000))) return false;
    *tenths = v;
    return true;
}
static void EdSecondsWrite(int tenths, char* out, size_t cap) {
    if (tenths % 10) snprintf(out, cap, "%d.%d", tenths / 10, tenths % 10);
    else snprintf(out, cap, "%d", tenths / 10);
}
static bool EdDlgWrite(const EdDialogue* d, char* out, size_t cap) {
    size_t at = 0;
    bool ok = AseAppend(out, cap, &at, "MAG_DIALOGUE 1\nid|%s\nspeaker|%s\n", d->id, d->speaker);
    if (ok && d->script[0]) ok = AseAppend(out, cap, &at, "script|%s\n", d->script);
    if (ok) ok = AseAppend(out, cap, &at, "entry|%s\n", d->entry);
    for (int i = 0; i < d->nodes && ok; ++i) {
        const EdDlgNode* k = &d->node[i];
        ok = AseAppend(out, cap, &at, "node|%s|%s|%s\n", k->key, k->next, k->text);
        if (ok && k->who[0]) ok = AseAppend(out, cap, &at, "who|%s|%s\n", k->key, k->who);
        if (ok && k->picture[0]) ok = AseAppend(out, cap, &at, "picture|%s|%s\n", k->key, k->picture);
        if (ok && k->best) ok = AseAppend(out, cap, &at, "pick|%s|best\n", k->key);
        if (ok && k->voice[0]) ok = AseAppend(out, cap, &at, "voice|%s|%s\n", k->key, k->voice);
        bool choices = false, late = false; // silinen secenek sureyi bozmaz
        for (int j = 0; j < d->choices; ++j)
            if (!strcmp(d->choice[j].node, k->key)) choices = true, late = late || !strcmp(d->choice[j].key, k->late);
        if (ok && k->tenths && choices && k->text[0]) {
            char seconds[16];
            EdSecondsWrite(k->tenths, seconds, sizeof(seconds));
            ok = AseAppend(out, cap, &at, "time|%s|%s|%s\n", k->key, seconds, late ? k->late : "");
        }
        for (int e = 0; e < k->effects && ok; ++e)
            ok = AseAppend(out, cap, &at, "do|%s|%s|%s|%s\n", k->key, k->effect[e].op, k->effect[e].target, k->effect[e].amount);
    }
    for (int j = 0; j < d->choices && ok; ++j) {
        const EdDlgChoice* c = &d->choice[j];
        ok = c->alt[0] ? AseAppend(out, cap, &at, "alt|%s|%s|%s|%s|%s\n", c->alt, c->key, c->once ? "once" : "repeat",
                                   c->any ? "any" : "all", c->text)
                       : AseAppend(out, cap, &at, "choice|%s|%s|%s|%s|%s|%s|%s|required\n", c->node, c->key, c->text, c->next,
                                   c->once ? "once" : "repeat", c->hidden ? "hide" : "show", c->any ? "any" : "all");
        if (ok && c->alt[0] && c->voice[0]) ok = AseAppend(out, cap, &at, "voice|%s|%s|%s\n", c->alt, c->voice, c->key);
        for (int r = 0; r < c->rules && ok; ++r)
            ok = AseAppend(out, cap, &at, "condition|%s|%s|%s|%s|%s\n", c->key, c->rule[r].kind, c->rule[r].id, c->rule[r].op,
                           c->rule[r].value);
        for (int e = 0; e < c->effects && ok; ++e)
            ok = AseAppend(out, cap, &at, "effect|%s|%s|%s|%s\n", c->key, c->effect[e].op, c->effect[e].target,
                           c->effect[e].amount);
    }
    for (int i = 0; i < d->nodes && ok; ++i)
        ok = d->node[i].type[0]
                 ? AseAppend(out, cap, &at, "#@pos|%s|%d|%d|%s\n", d->node[i].key, d->node[i].x, d->node[i].y, d->node[i].type)
                 : AseAppend(out, cap, &at, "#@pos|%s|%d|%d\n", d->node[i].key, d->node[i].x, d->node[i].y);
    for (int g = 0; g < d->groups && ok; ++g)
        ok = AseAppend(out, cap, &at, "#@group|%s|%d|%d|%d|%d\n", d->group[g].title, d->group[g].x, d->group[g].y, d->group[g].w,
                       d->group[g].h);
    for (int i = 0; i < d->nodes && ok; ++i) { // 25.6b: not ve durum
        if (d->node[i].note[0]) ok = AseAppend(out, cap, &at, "#@note|%s|%s\n", d->node[i].key, d->node[i].note);
        if (ok && d->node[i].status) ok = AseAppend(out, cap, &at, "#@status|%s|%d\n", d->node[i].key, d->node[i].status);
    }
    return ok || EdFail("Diyalog 32 KiB'i aşıyor.");
}
// Adli kimlikler: bayrak/deger adlari project.mag'den, esyalar item.x, gorevler slot numarasi (basligiyla secilir).
static bool EdDlgInteger(const char* text) {
    if (!text[0]) return false;
    const char* p = text;
    if (*p == '-') ++p;
    if (!*p) return false;
    for (; *p; ++p)
        if (*p < '0' || *p > '9') return false;
    return strlen(text) < 19;
}
static bool EdDlgName(const char* name, int kind) {
    if (EdDlgInteger(name)) return true;
    if (kind == 0) {
        for (int i = 0; i < ed.project.flag_count; ++i)
            if (!strcmp(ed.project.flags[i], name)) return true;
        return false;
    }
    if (kind == 1) {
        for (int i = 0; i < ed.project.value_count; ++i)
            if (!strcmp(ed.project.values[i], name)) return true;
        return false;
    }
    if (kind == 2) {
        char ref[80];
        snprintf(ref, sizeof(ref), "%s%s", name[0] == '@' ? "" : "@", name);
        int a = EdFindAsset(ref);
        return a >= 0 && ed.project.entries[a].type == MAG_CONTENT_ITEM;
    }
    return kind == ED_DLG_KINDS - 1 && MagCountByName(name) >= 0;
}
static int EdDlgIndex(const char* text, const char** list, int n) {
    for (int i = 0; i < n; ++i)
        if (!strcmp(text, list[i])) return i;
    return -1;
}
// Sunum (Asama 20.3): karakter dosyasindaki portreler (portrait|duygu|@image.x) ve dugum metni isaretleri.
static bool EdCharacterLoad(int asset, MnCharacter* out) {
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_CHARACTER)
        return EdFail("Karakter projede yok.");
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Karakter dosyası okunamadı.");
    if (!MnParseCharacter(text, out)) {
        char m[300];
        snprintf(m, sizeof(m), "Karakter: %s", mag_narrative_error);
        return EdFail(m);
    }
    return true;
}
// Portre ekler ya da ayni duygunun gorselini degistirir; image<0 ise duyguyu siler. Diger satirlar aynen kalir.
static bool EdSetPortrait(int asset, const char* mood, int image) {
    static MnCharacter check;
    if (!EdCharacterLoad(asset, &check)) return false;
    if (!EdDlgKey(mood) || strlen(mood) > 23) return EdFail("Duygu adı: a-z 0-9 _ - . (en fazla 23).");
    if (image >= 0 && (image >= ed.project.count || ed.project.entries[image].type != MAG_CONTENT_IMAGE))
        return EdFail("Portre bir proje görseli olmalı.");
    if (image < 0 && MnMoodIndex(&check, mood) < 0) return EdFail("Bu duygu yok.");
    if (image >= 0 && MnMoodIndex(&check, mood) < 0 && check.portraits == MN_PORTRAITS) return EdFail("En fazla 16 duygu.");
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES];
    wchar_t path[1024];
    size_t at = 0;
    out[0] = 0;
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Karakter dosyası okunamadı.");
    for (char* cursor = text; *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        char row[400];
        strcpy_s(row, sizeof(row), line);
        char* c[12];
        int k = EdDlgFields(row, c, 12);
        if (k == 3 && !strcmp(c[0], "portrait") && !strcmp(c[1], mood)) continue;
        if (k == 3 && image < 0 && (!strcmp(c[0], "mouth") || !strcmp(c[0], "blink")) && !strcmp(c[1], mood)) continue; // canli portresi de
        if (!AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Karakter dosyası çok büyük.");
    }
    if (image >= 0 && !AseAppend(out, sizeof(out), &at, "portrait|%s|@%s\n", mood, ed.project.entries[image].id))
        return EdFail("Karakter dosyası çok büyük.");
    static char verify[ED_TEXT_BYTES];
    strcpy_s(verify, sizeof(verify), out);
    if (!MnParseCharacter(verify, &check)) return EdFail("Portre satırı geçersiz.");
    return EdWriteText(path, out);
}
// Isaret denetimi: dugum metninde duygu konusanin portrelerinde olmali; secenek metninde {mood} yok.
static bool EdMarkupCheck(const char* text, const MnCharacter* who, const char* where) {
    static MnLayout layout;
    if (MnLayoutText(MagExpand(text), who, 0, 0, &layout)) return true; // {key use}, {value x} once yazilir (Eksikler 7)
    char m[300];
    snprintf(m, sizeof(m), "%s: %s", where, layout.error);
    return EdFail(m);
}
// Oyundaki duzen (genislik pikseli, konusma paneli: 3 satir/sayfa, portre varsa dar): sayfa sayisi ya da -1.
static int EdPresentPages(const char* speaker, const char* text, int width, char* out, size_t cap) {
    static MnCharacter who;
    static MnLayout layout;
    int a = EdFindAsset(speaker);
    bool have = a >= 0 && ed.project.entries[a].type == MAG_CONTENT_CHARACTER && EdCharacterLoad(a, &who);
    bool portrait = have && who.portraits > 0;
    int px = (width - 48 - (portrait ? 112 : 0)) / 12 * 12;
    px = px < 144 ? 144 : px > 720 ? 720 : px;
    int font = have && who.font[0] ? MagFontFind(who.font) : MagFontCurrent();
    if (font < 0) font = 0;
    int per = 64 / MagFontLine(font);
    if (per < 1) per = 1; // 21.1: konusanin fontu
    if (!MnLayoutTextPx(MagExpand(text), have ? &who : NULL, font, px, 0, &layout)) {
        snprintf(out, cap, "%s", layout.error);
        return -1;
    }
    int pages = layout.lines ? (layout.lines + per - 1) / per : 1;
    snprintf(out, cap, "Oyunda (%d px): %d sayfa, %d satır, satır %d px%s%s", width, pages, layout.lines, px,
             portrait ? ", portre solda" : "", font ? ", kendi fontu" : "");
    return pages;
}
// Etki: islem, hedef (bayrak/deger adi, esya, gorev yuvasi ya da betik olayi) ve miktar.
static bool EdDlgEffectOk(const EdDlgEffect* x) {
    int op = EdDlgIndex(x->op, ed_dlg_effects, 9);
    const char* t = x->target;
    return op >= 0 && EdDlgInteger(x->amount) &&
           (op == 8   ? EdIdentifier(t)
            : op >= 5 ? EdDlgInteger(t)
                      : EdDlgName(t, op == 0   ? 0
                                     : op <= 2 ? 1
                                               : 2));
}
// Hedef: end, bu diyalogun dugumu ya da @dialogue.x (baska diyalogun girisi).
static bool EdDlgTarget(const EdDialogue* d, const char* next) {
    if (!strcmp(next, "end") || EdDlgNodeAt(d, next) >= 0) return true;
    int a = next[0] == '@' ? EdFindAsset(next) : -1;
    return a >= 0 && ed.project.entries[a].type == MAG_CONTENT_DIALOGUE;
}
static bool EdDlgCheck(const EdDialogue* d) {
    if (!EdDlgInteger(d->id)) return EdFail("Diyalog: id (yuva) gerekli.");
    {
        int a = EdFindAsset(d->speaker);
        if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_CHARACTER)
            return EdFail("Diyalog: konuşan projede kayıtlı bir karakter olmalı.");
    }
    if (!d->nodes || EdDlgNodeAt(d, d->entry) < 0) return EdFail("Diyalog: giriş düğümü yok.");
    for (int i = 0; i < d->nodes; ++i) {
        if (!EdDlgKey(d->node[i].key)) return EdFail("Diyalog: düğüm anahtarı geçersiz.");
        for (int k = 0; k < i; ++k)
            if (!strcmp(d->node[k].key, d->node[i].key)) return EdFail("Diyalog: aynı düğüm anahtarı iki kez.");
        if (!EdDlgTarget(d, d->node[i].next)) return EdFail("Diyalog: düğümün devam hedefi yok.");
        if (d->node[i].picture[0]) {
            int a = EdFindAsset(d->node[i].picture);
            if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_IMAGE)
                return EdFail("Diyalog: satırın resmi projede kayıtlı bir görsel olmalı.");
        }
        if (d->node[i].voice[0]) {
            int a = EdFindAsset(d->node[i].voice);
            if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_SOUND) return EdFail("Diyalog: satırın sesi projede kayıtlı bir ses olmalı.");
        }
        if (d->node[i].who[0]) {
            int a = EdFindAsset(d->node[i].who);
            if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_CHARACTER)
                return EdFail("Diyalog: düğümün konuşanı projede kayıtlı bir karakter olmalı.");
        }
        for (int e = 0; e < d->node[i].effects; ++e)
            if (!EdDlgEffectOk(&d->node[i].effect[e]))
                return EdFail("Diyalog: düğüm etkisi geçersiz (işlem, hedef ya da miktar).");
    }
    {
        static MnCharacter who, own;
        if (!EdCharacterLoad(EdFindAsset(d->speaker), &who)) return false;
        for (int i = 0; i < d->nodes; ++i) {
            char where[96];
            snprintf(where, sizeof(where), "Düğüm %s", d->node[i].key);
            const MnCharacter* speaker = &who;
            if (d->node[i].who[0]) {
                if (!EdCharacterLoad(EdFindAsset(d->node[i].who), &own)) return false;
                speaker = &own;
            }
            if (!EdMarkupCheck(d->node[i].text, speaker, where)) return false;
        }
        for (int j = 0; j < d->choices; ++j) {
            char where[96];
            const EdDlgChoice* c = &d->choice[j];
            int owner = c->alt[0] ? EdDlgNodeAt(d, c->alt) : -1;
            const MnCharacter* speaker = NULL; // secenekte {mood} yok; akilli cevabi dugumun konusani soyler
            if (owner >= 0) {
                speaker = &who;
                if (d->node[owner].who[0]) {
                    if (!EdCharacterLoad(EdFindAsset(d->node[owner].who), &own)) return false;
                    speaker = &own;
                }
            }
            snprintf(where, sizeof(where), "%s %s", c->alt[0] ? "Akıllı cevap" : "Secenek", c->key);
            if (!EdMarkupCheck(c->text, speaker, where)) return false;
        }
    }
    for (int j = 0; j < d->choices; ++j) {
        const EdDlgChoice* c = &d->choice[j];
        int owner = EdDlgNodeAt(d, c->alt[0] ? c->alt : c->node);
        if (!EdDlgKey(c->key) || owner < 0) return EdFail("Diyalog: seçenek anahtarı ya da düğümü geçersiz.");
        if (c->alt[0] && !c->text[0]) return EdFail("Diyalog: akıllı cevap boş olamaz.");
        if (c->alt[0] && !d->node[owner].text[0]) return EdFail("Diyalog: akıllı cevap yalnız konuşan satırda olur.");
        if (!c->alt[0] && !c->text[0] && d->node[owner].text[0])
            return EdFail("Diyalog: seçenek metni gerekli (oyuncu görür); yalnız metinsiz düğümün dalları metinsizdir.");
        for (int k = 0; k < j; ++k)
            if (!strcmp(d->choice[k].key, c->key)) return EdFail("Diyalog: aynı seçenek anahtarı iki kez.");
        if (!c->alt[0] && !EdDlgTarget(d, c->next)) return EdFail("Diyalog: seçeneğin hedefi yok.");
        for (int r = 0; r < c->rules; ++r) {
            int kind = EdDlgIndex(c->rule[r].kind, ed_dlg_kinds, ED_DLG_KINDS);
            if (kind < 0 || EdDlgIndex(c->rule[r].op, ed_dlg_ops, 6) < 0 || !EdDlgInteger(c->rule[r].value) ||
                !(kind == 3 || kind == 4 ? EdDlgInteger(c->rule[r].id) : EdDlgName(c->rule[r].id, kind)))
                return EdFail("Diyalog: koşul geçersiz (tür, ad, karşılaştırma ya da değer).");
        }
        for (int e = 0; e < c->effects; ++e)
            if (!EdDlgEffectOk(&c->effect[e])) return EdFail("Diyalog: etki geçersiz (işlem, hedef ya da miktar).");
    }
    return true;
}
// Gorev listesi (slot, baslik) gorev dosyalarindan.
typedef struct {
    int slot, asset;
    char title[128];
} EdQuestRow;
// Gorev dosyalari yalniz degisince (ed_revision, baska proje) yeniden okunur; her karede degil.
static int EdQuestRows(EdQuestRow* out, int cap) {
    static EdQuestRow rows[MN_QUESTS];
    static int n;
    static unsigned revision;
    static wchar_t manifest[MAX_PATH];
    static bool ready;
    if (ready && revision == ed_revision && !wcsncmp(manifest, ed_manifest_path, MAX_PATH - 1)) {
        int k = n < cap ? n : cap;
        memcpy(out, rows, (size_t)k * sizeof(*out));
        return k;
    }
    n = 0, ready = true, revision = ed_revision;
    wcsncpy_s(manifest, MAX_PATH, ed_manifest_path, _TRUNCATE);
    static char text[ED_TEXT_BYTES];
    for (int a = 0; a < ed.project.count && n < MN_QUESTS; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_QUEST) continue;
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        EdQuestRow row = {-1, a, ""};
        for (char* cursor = text; *cursor;) {
            char* r = cursor;
            while (*cursor && *cursor != '\n') ++cursor;
            if (*cursor) *cursor++ = 0;
            char* c[12];
            int k = EdDlgFields(r, c, 12);
            if (k == 2 && !strcmp(c[0], "id"))
                row.slot = atoi(c[1]);
            else if (k == 2 && !strcmp(c[0], "title"))
                strncpy_s(row.title, sizeof(row.title), c[1], _TRUNCATE);
        }
        if (row.slot >= 0) rows[n++] = row;
    }
    int k = n < cap ? n : cap;
    memcpy(out, rows, (size_t)k * sizeof(*out));
    return k;
}
// Secim listeleri: tur icin adlar (gorunen ad ve dosyaya yazilan belirtec).
static const char* const ed_count_labels[MAG_COUNTS] = {"ölüm sayısı", "kayıttan yükleme",          "kayıt sayısı",
                                                         "atlanan satır", "oynama süresi (dakika)", "oyunu açma (bütün kayıtlar)"};
static int EdDlgChoices(int kind, char names[][64], char labels[][128], int cap) { // kind 5: oynanis sayaclari
    int n = 0;
    if (kind == ED_DLG_KINDS - 1) {
        for (; n < MAG_COUNTS && n < cap; ++n) strcpy_s(names[n], 64, mag_count_names[n]), strcpy_s(labels[n], 128, ed_count_labels[n]);
        return n;
    }
    if (kind == 0)
        for (int i = 0; i < ed.project.flag_count && n < cap; ++i, ++n) {
            strcpy_s(names[n], 64, ed.project.flags[i]);
            snprintf(labels[n], 128, "%s", ed.project.flags[i]);
        }
    else if (kind == 1)
        for (int i = 0; i < ed.project.value_count && n < cap; ++i, ++n) {
            strcpy_s(names[n], 64, ed.project.values[i]);
            snprintf(labels[n], 128, "%s", ed.project.values[i]);
        }
    else if (kind == 2) {
        for (int a = 0; a < ed.project.count && n < cap; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_ITEM) {
                strcpy_s(names[n], 64, ed.project.entries[a].id);
                snprintf(labels[n], 128, "%s", EdItemShown(ed.project.entries[a].id));
                ++n;
            }
    } else {
        static EdQuestRow rows[MN_QUESTS];
        int q = EdQuestRows(rows, MN_QUESTS);
        for (int i = 0; i < q && n < cap; ++i, ++n) {
            snprintf(names[n], 64, "%d", rows[i].slot);
            snprintf(labels[n], 128, "%s", rows[i].title);
        }
    }
    return n;
}
// ---- belge islemleri (EX_DIALOGUE) ----
static EdDialogue ex_dlg, ed_dlg_work;
static void ExDlgDecode(void) {
    if (!EdDlgParse(ex.text, &ex_dlg)) memset(&ex_dlg, 0, sizeof(ex_dlg));
}
static bool ExDlgValidate(const char* text) {
    static EdDialogue check;
    return EdDlgParse(text, &check) && EdDlgCheck(&check);
}
static bool ExDlgCommit(void) {
    static char text[EX_BYTES];
    return EdDlgWrite(&ed_dlg_work, text, sizeof(text)) && ExCommit(text);
}
static bool ExDlgBegin(void) {
    if (ex.kind != EX_DIALOGUE) return EdFail("Diyalog açık değil.");
    ed_dlg_work = ex_dlg;
    return true;
}
static void ExDlgUniqueKey(char prefix, char* out) {
    for (int k = 1; k < 1000; ++k) {
        snprintf(out, 48, "%c%d", prefix, k);
        if (EdDlgNodeAt(&ed_dlg_work, out) < 0 && EdDlgChoiceAt(&ed_dlg_work, out) < 0) return;
    }
}
static int ExDlgAddNode(int x, int y) {
    if (!ExDlgBegin()) return -1;
    if (ed_dlg_work.nodes == ED_DLG_NODES) {
        EdFail("Bir diyalogda en fazla 256 düğüm.");
        return -1;
    }
    EdDlgNode* k = &ed_dlg_work.node[ed_dlg_work.nodes];
    memset(k, 0, sizeof(*k));
    ExDlgUniqueKey('n', k->key);
    strcpy_s(k->next, sizeof(k->next), "end");
    strcpy_s(k->text, sizeof(k->text), "Yeni metin.");
    k->x = x;
    k->y = y;
    int index = ed_dlg_work.nodes++;
    if (!ed_dlg_work.entry[0]) strcpy_s(ed_dlg_work.entry, sizeof(ed_dlg_work.entry), k->key);
    return ExDlgCommit() ? index : -1;
}
static bool ExDlgSetNode(int i, const char* text) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return false;
    if (!text[0]) return EdFail("Düğüm metni boş olamaz.");
    if (!EdDlgCopy(ed_dlg_work.node[i].text, sizeof(ed_dlg_work.node[i].text), text))
        return EdFail("Düğüm metni en fazla 2048 bayt.");
    EdDlgClean(ed_dlg_work.node[i].text);
    return ExDlgCommit();
}
static bool ExDlgMove(int i, int x, int y) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return false;
    ed_dlg_work.node[i].x = x;
    ed_dlg_work.node[i].y = y;
    return ExDlgCommit();
}
static bool ExDlgLinkNode(int i, const char* target) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return false;
    if (strcmp(target, "end") && EdDlgNodeAt(&ed_dlg_work, target) < 0) return EdFail("Hedef düğüm yok.");
    strcpy_s(ed_dlg_work.node[i].next, 48, target);
    return ExDlgCommit();
}
static bool ExDlgSetEntry(int i) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return false;
    strcpy_s(ed_dlg_work.entry, 48, ed_dlg_work.node[i].key);
    return ExDlgCommit();
}
static bool ExDlgDeleteNode(int i) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return false;
    if (ed_dlg_work.nodes == 1) return EdFail("Son düğüm silinemez.");
    char key[48];
    strcpy_s(key, 48, ed_dlg_work.node[i].key);
    for (int j = ed_dlg_work.choices - 1; j >= 0; --j)
        if (!strcmp(ed_dlg_work.choice[j].node, key) || !strcmp(ed_dlg_work.choice[j].alt, key)) {
            memmove(&ed_dlg_work.choice[j], &ed_dlg_work.choice[j + 1],
                    (size_t)(ed_dlg_work.choices - j - 1) * sizeof(EdDlgChoice));
            --ed_dlg_work.choices;
        }
    memmove(&ed_dlg_work.node[i], &ed_dlg_work.node[i + 1], (size_t)(ed_dlg_work.nodes - i - 1) * sizeof(EdDlgNode));
    --ed_dlg_work.nodes;
    for (int k = 0; k < ed_dlg_work.nodes; ++k)
        if (!strcmp(ed_dlg_work.node[k].next, key)) strcpy_s(ed_dlg_work.node[k].next, 48, "end");
    for (int j = 0; j < ed_dlg_work.choices; ++j)
        if (!strcmp(ed_dlg_work.choice[j].next, key)) strcpy_s(ed_dlg_work.choice[j].next, 48, "end");
    if (!strcmp(ed_dlg_work.entry, key)) strcpy_s(ed_dlg_work.entry, 48, ed_dlg_work.node[0].key);
    return ExDlgCommit();
}
static int ExDlgAddChoice(int i) {
    if (!ExDlgBegin() || i < 0 || i >= ed_dlg_work.nodes) return -1;
    if (ed_dlg_work.choices == ED_DLG_CHOICES) {
        EdFail("Bir diyalogda en fazla 512 seçenek.");
        return -1;
    }
    EdDlgChoice* c = &ed_dlg_work.choice[ed_dlg_work.choices];
    memset(c, 0, sizeof(*c));
    ExDlgUniqueKey('c', c->key);
    strcpy_s(c->node, 48, ed_dlg_work.node[i].key);
    strcpy_s(c->text, sizeof(c->text), "Secenek");
    strcpy_s(c->next, 48, "end");
    int index = ed_dlg_work.choices++;
    return ExDlgCommit() ? index : -1;
}
static bool ExDlgSetChoice(int j, const char* text, bool once, bool hidden, bool any) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices) return false;
    if (!text[0]) return EdFail("Seçenek metni boş olamaz.");
    if (!EdDlgCopy(ed_dlg_work.choice[j].text, ED_CHOICE_TEXT, text))
        return EdFail("Seçenek metni en çok 300 bayt (Türkçe harf iki bayt sayılır).");
    EdDlgClean(ed_dlg_work.choice[j].text);
    ed_dlg_work.choice[j].once = once;
    ed_dlg_work.choice[j].hidden = hidden;
    ed_dlg_work.choice[j].any = any;
    return ExDlgCommit();
}
static bool ExDlgLinkChoice(int j, const char* target) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices) return false;
    if (strcmp(target, "end") && EdDlgNodeAt(&ed_dlg_work, target) < 0) return EdFail("Hedef düğüm yok.");
    strcpy_s(ed_dlg_work.choice[j].next, 48, target);
    return ExDlgCommit();
}
static bool ExDlgDeleteChoice(int j) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices) return false;
    memmove(&ed_dlg_work.choice[j], &ed_dlg_work.choice[j + 1], (size_t)(ed_dlg_work.choices - j - 1) * sizeof(EdDlgChoice));
    --ed_dlg_work.choices;
    return ExDlgCommit();
}
static bool ExDlgAddRule(int j, const char* kind, const char* id, const char* op, const char* value) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices) return false;
    EdDlgChoice* c = &ed_dlg_work.choice[j];
    if (c->rules == 8) return EdFail("Seçenek başına en fazla 8 koşul.");
    EdDlgRule* r = &c->rule[c->rules++];
    if (!EdDlgCopy(r->kind, sizeof(r->kind), kind) || !EdDlgCopy(r->id, sizeof(r->id), id) ||
        !EdDlgCopy(r->op, sizeof(r->op), op) || !EdDlgCopy(r->value, sizeof(r->value), value))
        return EdFail("Koşul alanı çok uzun.");
    return ExDlgCommit();
}
static bool ExDlgDeleteRule(int j, int r) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices || r < 0 || r >= ed_dlg_work.choice[j].rules) return false;
    EdDlgChoice* c = &ed_dlg_work.choice[j];
    memmove(&c->rule[r], &c->rule[r + 1], (size_t)(c->rules - r - 1) * sizeof(EdDlgRule));
    --c->rules;
    return ExDlgCommit();
}
static bool ExDlgAddEffect(int j, const char* op, const char* target, const char* amount) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices) return false;
    EdDlgChoice* c = &ed_dlg_work.choice[j];
    if (c->effects == 8) return EdFail("Seçenek başına en fazla 8 etki.");
    EdDlgEffect* e = &c->effect[c->effects++];
    if (!EdDlgCopy(e->op, sizeof(e->op), op) || !EdDlgCopy(e->target, sizeof(e->target), target) ||
        !EdDlgCopy(e->amount, sizeof(e->amount), amount))
        return EdFail("Etki alanı çok uzun.");
    return ExDlgCommit();
}
static bool ExDlgDeleteEffect(int j, int e) {
    if (!ExDlgBegin() || j < 0 || j >= ed_dlg_work.choices || e < 0 || e >= ed_dlg_work.choice[j].effects) return false;
    EdDlgChoice* c = &ed_dlg_work.choice[j];
    memmove(&c->effect[e], &c->effect[e + 1], (size_t)(c->effects - e - 1) * sizeof(EdDlgEffect));
    --c->effects;
    return ExDlgCommit();
}
static bool ExDlgSetSpeaker(const char* ref) {
    if (!ExDlgBegin()) return false;
    if (!EdDlgCopy(ed_dlg_work.speaker, sizeof(ed_dlg_work.speaker), ref)) return false;
    return ExDlgCommit();
}
// ---- yeni icerik, adli degerler, konusma baglama ----
static bool EdProjectAppend(const char* line) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    char* text = malloc(ED_MANIFEST_BYTES);
    char* next = malloc(ED_MANIFEST_BYTES);
    static MagProject check;
    static char copy[ED_MANIFEST_BYTES];
    bool ok = false;
    if (text && next && EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES)) {
        size_t n = strlen(text);
        if (sprintf_s(next, ED_MANIFEST_BYTES, "%s%s%s\n", text, n && text[n - 1] != '\n' ? "\n" : "", line) > 0) {
            strcpy_s(copy, sizeof(copy), next);
            if (!MagParseProject(copy, &check))
                EdFail(MagProjectError());
            else if (!EdWriteText(ed_manifest_path, next))
                EdFail("project.mag yazılamadı.");
            else
                ok = EdReopenProject(ed.loaded ? ed.file : NULL);
        }
    } else
        EdFail("project.mag okunamadı.");
    free(text);
    free(next);
    return ok;
}
// Adli oyun durumu: flag (0/1) ya da value (sayac). Kosul ve etkiler listeden bunlari secer.
static bool EdAddGameName(const char* name, bool flag) {
    size_t n = strlen(name);
    if (!n || n >= 32) return EdFail("Ad: a-z 0-9 _ (en fazla 31).");
    for (size_t i = 0; i < n; ++i)
        if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= '0' && name[i] <= '9') || name[i] == '_'))
            return EdFail("Ad: a-z 0-9 _ (en fazla 31).");
    char constant[72];
    MagConstantName(name, constant, sizeof(constant));
    for (size_t k = 0; k < sizeof(mag_script_constants) / sizeof(mag_script_constants[0]); ++k)
        if (!strcmp(mag_script_constants[k].name, constant)) return EdFail("Bu ad bir motor sabiti; başka ad seçin.");
    char line[64];
    snprintf(line, sizeof(line), "%s %s", flag ? "flag" : "value", name);
    return EdProjectAppend(line);
}
static int EdFreeSlot(MagContentType type, int limit) {
    static bool used[MN_DIALOGUES];
    memset(used, 0, sizeof(used));
    static char text[ED_TEXT_BYTES];
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != type) continue;
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (char* cursor = text; *cursor;) {
            char* r = cursor;
            while (*cursor && *cursor != '\n') ++cursor;
            if (*cursor) *cursor++ = 0;
            char* c[12];
            int k = EdDlgFields(r, c, 12);
            if (k == 2 && !strcmp(c[0], "id")) {
                int s = atoi(c[1]);
                if (s >= 0 && s < limit) used[s] = true;
                break;
            }
        }
    }
    for (int s = 0; s < limit; ++s)
        if (!used[s]) return s;
    return -1;
}
// Yeni diyalog: dialogue.<ad>, story/<ad>_talk.mag; konusan karakter; tek giris dugumu.
static int EdNewDialogue(const char* name, int character) {
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    if (character < 0 || character >= ed.project.count || ed.project.entries[character].type != MAG_CONTENT_CHARACTER) {
        EdFail("Önce konuşan karakteri seçin (Yeni karakter).");
        return -1;
    }
    int slot = EdFreeSlot(MAG_CONTENT_DIALOGUE, MN_DIALOGUES);
    if (slot < 0) {
        EdFail("En fazla 512 diyalog.");
        return -1;
    }
    char id[64], file[96], body[512];
    snprintf(id, sizeof(id), "dialogue.%s", name);
    snprintf(file, sizeof(file), "story/%s_talk.mag", name);
    snprintf(body, sizeof(body), "MAG_DIALOGUE 1\nid|%d\nspeaker|@%s\nentry|n1\nnode|n1|end|Merhaba.\n#@pos|n1|40|40\n", slot,
             ed.project.entries[character].id);
    return EdRegisterContent(MAG_CONTENT_DIALOGUE, id, file, body, NULL);
}
// Yeni gorev: quest.<ad>, story/quest_<ad>.mag.
static int EdNewQuest(const char* name, const char* title, int steps) {
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    if (steps < 1 || steps > 32 || !title[0] || strlen(title) >= 120 || strchr(title, '|')) {
        EdFail("Görev: başlık (|' siz) ve 1..32 adım.");
        return -1;
    }
    int slot = EdFreeSlot(MAG_CONTENT_QUEST, MN_QUESTS);
    if (slot < 0) {
        EdFail("En fazla 128 görev.");
        return -1;
    }
    char id[64], file[96], body[512];
    snprintf(id, sizeof(id), "quest.%s", name);
    snprintf(file, sizeof(file), "story/quest_%s.mag", name);
    snprintf(body, sizeof(body), "MAG_QUEST 1\nid|%d\ntitle|%s\nsteps|%d\n", slot, title, steps);
    return EdRegisterContent(MAG_CONTENT_QUEST, id, file, body, NULL);
}
// Gorev formu: baslik, adim sayisi ve odul (en fazla 4: flag/set/add/give, hedef adli). Kimlik (id) korunur.
typedef struct {
    char op[8], target[64], amount[24];
} EdQuestReward;
static bool EdQuestSave(int asset, const char* title, int steps, const EdQuestReward* rewards, int count) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_QUEST)
        return EdFail("Bir görev seçin.");
    if (!title[0] || strlen(title) >= 120 || strchr(title, '|') || steps < 1 || steps > 32 || count < 0 || count > 4)
        return EdFail("Görev: başlık, 1..32 adım, en fazla 4 ödül.");
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Görev okunamadı.");
    char slot[16] = "", extends[96] = "";
    static char words[16384]; // ozet ve adim yazilari oldugu gibi kalir (silinen adiminki duser)
    size_t used = 0;
    words[0] = 0;
    for (char* cursor = text; *cursor;) {
        char* r = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        int k = EdDlgFields(r, c, 12);
        if (k == 2 && !strcmp(c[0], "id"))
            strncpy_s(slot, sizeof(slot), c[1], _TRUNCATE);
        else if (k == 2 && !strcmp(c[0], "extends"))
            strncpy_s(extends, sizeof(extends), c[1], _TRUNCATE);
        else if (k == 2 && !strcmp(c[0], "about"))
            (void)AseAppend(words, sizeof(words), &used, "about|%s\n", c[1]);
        else if (k == 3 && !strcmp(c[0], "step") && atoi(c[1]) <= steps)
            (void)AseAppend(words, sizeof(words), &used, "step|%s|%s\n", c[1], c[2]);
    }
    size_t at = 0;
    bool ok = AseAppend(out, sizeof(out), &at, "MAG_QUEST 1\n");
    if (ok && extends[0]) ok = AseAppend(out, sizeof(out), &at, "extends|%s\n", extends);
    if (ok) ok = AseAppend(out, sizeof(out), &at, "id|%s\ntitle|%s\nsteps|%d\n%s", slot, title, steps, words);
    for (int i = 0; i < count && ok; ++i) {
        int op = EdDlgIndex(rewards[i].op, ed_dlg_effects, 4);
        if (op < 0 || !EdDlgInteger(rewards[i].amount) || !EdDlgName(rewards[i].target, op == 0 ? 0 : op <= 2 ? 1 : 2))
            return EdFail("Ödül geçersiz (flag/set/add/give, adlı hedef, miktar).");
        ok = AseAppend(out, sizeof(out), &at, "reward|%s|%s|%s\n", rewards[i].op, rewards[i].target, rewards[i].amount);
    }
    if (!ok || !EdWriteText(path, out)) return EdFail("Görev yazılamadı.");
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// Nesneye konusma bagla: oda dosyasina 'talk <ad> @dialogue.x' (ayni nesnenin eski talk kaydinin yerine).
static bool EdBindTalk(int room, const char* object, int dialogue) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM || dialogue < 0 ||
        dialogue >= ed.project.count || ed.project.entries[dialogue].type != MAG_CONTENT_DIALOGUE)
        return EdFail("Oda ve diyalog seçin.");
    if (!EdIdentifier(object)) return EdFail("Nesne adı geçersiz.");
    bool open = ed.loaded && !strcmp(ed.file, ed.project.entries[room].file);
    if (open && EdDirty()) return EdFail("Odayı önce kaydedin.");
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES];
    if (!EdRoomRead(room, text, sizeof(text))) return EdFail("Oda okunamadı.");
    if (!strstr(text, object)) return EdFail("Bu adla bir nesne odada yok.");
    char line[160], prefix[80];
    snprintf(line, sizeof(line), "talk %s @%s", object, ed.project.entries[dialogue].id);
    snprintf(prefix, sizeof(prefix), "talk %s ", object);
    if (!ExRecord(text, prefix, line, out) || !EdRoomStore(room, out)) return EdFail("Oda yazılamadı.");
    MagDataSession(false);
    if (open) EdOpenRoom(room);
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// ---- karakter ve lore kitabi (lore.book, lore/book.mag; motor okumaz) ----
typedef struct {
    char kind[12], key[72], title[128], text[1024];
} EdLoreEntry;
static EdLoreEntry ed_lore[128];
static int ed_lore_count;
static int EdLoreAsset(void) {
    for (int a = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_LORE) return a;
    return -1;
}
static bool EdLoreLoad(void) {
    ed_lore_count = 0;
    int a = EdLoreAsset();
    if (a < 0) return true;
    wchar_t path[1024];
    static char text[EX_BYTES];
    if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Lore kitabı okunamadı.");
    bool header = false;
    for (char* cursor = text; *cursor;) {
        char* r = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        int k = EdDlgFields(r, c, 12);
        if (k < 1 || !c[0][0] || c[0][0] == '#') continue;
        if (!header) {
            if (strcmp(c[0], "MAG_LORE 1")) return EdFail("Lore: MAG_LORE 1 bekleniyor.");
            header = true;
            continue;
        }
        if (ed_lore_count == 128) break;
        EdLoreEntry* e = &ed_lore[ed_lore_count];
        memset(e, 0, sizeof(*e));
        if (!strcmp(c[0], "character") && k == 3) {
            strcpy_s(e->kind, sizeof(e->kind), "character");
            strncpy_s(e->key, sizeof(e->key), c[1], _TRUNCATE);
            strncpy_s(e->text, sizeof(e->text), c[2], _TRUNCATE);
            ++ed_lore_count;
        } else if (!strcmp(c[0], "entry") && k == 4) {
            strcpy_s(e->kind, sizeof(e->kind), "entry");
            strncpy_s(e->key, sizeof(e->key), c[1], _TRUNCATE);
            strncpy_s(e->title, sizeof(e->title), c[2], _TRUNCATE);
            strncpy_s(e->text, sizeof(e->text), c[3], _TRUNCATE);
            ++ed_lore_count;
        }
    }
    return true;
}
static bool EdLoreWrite(void) {
    static char out[EX_BYTES];
    size_t at = 0;
    bool ok =
        AseAppend(out, sizeof(out), &at,
                  "MAG_LORE 1\n# Karakter ve lore kitabı (editör). Oyun bu dosyayı okumaz; değişiklik oyunu değiştirmez.\n");
    for (int i = 0; i < ed_lore_count && ok; ++i) {
        const EdLoreEntry* e = &ed_lore[i];
        ok = !strcmp(e->kind, "character") ? AseAppend(out, sizeof(out), &at, "character|%s|%s\n", e->key, e->text)
                                           : AseAppend(out, sizeof(out), &at, "entry|%s|%s|%s\n", e->key, e->title, e->text);
    }
    if (!ok) return EdFail("Lore kitabı 32 KiB'i aşıyor.");
    int a = EdLoreAsset();
    if (a < 0) return EdRegisterContent(MAG_CONTENT_LORE, "lore.book", "lore/book.mag", out, NULL) >= 0;
    wchar_t path[1024];
    return MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdWriteText(path, out)
               ? true
               : EdFail("Lore kitabı yazılamadı.");
}
static bool EdLoreSet(const char* kind, const char* key, const char* title, const char* text) {
    if (!EdLoreLoad()) return false;
    if (strcmp(kind, "character") && strcmp(kind, "entry")) return false;
    if (!strcmp(kind, "character")) {
        int a = EdFindAsset(key);
        if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_CHARACTER) return EdFail("Karakter projede yok.");
    } else if (!EdDlgKey(key))
        return EdFail("Lore anahtarı: a-z 0-9 _ - .");
    int i = 0;
    for (; i < ed_lore_count; ++i)
        if (!strcmp(ed_lore[i].kind, kind) && !strcmp(ed_lore[i].key, key)) break;
    if (i == ed_lore_count) {
        if (ed_lore_count == 128) return EdFail("En fazla 128 lore kaydı.");
        memset(&ed_lore[i], 0, sizeof(ed_lore[i]));
        ++ed_lore_count;
    }
    EdLoreEntry* e = &ed_lore[i];
    strcpy_s(e->kind, sizeof(e->kind), kind);
    strncpy_s(e->key, sizeof(e->key), key, _TRUNCATE);
    strncpy_s(e->title, sizeof(e->title), title ? title : "", _TRUNCATE);
    strncpy_s(e->text, sizeof(e->text), text, _TRUNCATE);
    EdDlgClean(e->title);
    EdDlgClean(e->text);
    return EdLoreWrite();
}
static bool EdLoreDelete(const char* kind, const char* key) {
    if (!EdLoreLoad()) return false;
    for (int i = 0; i < ed_lore_count; ++i)
        if (!strcmp(ed_lore[i].kind, kind) && !strcmp(ed_lore[i].key, key)) {
            memmove(&ed_lore[i], &ed_lore[i + 1], (size_t)(ed_lore_count - i - 1) * sizeof(EdLoreEntry));
            --ed_lore_count;
            return EdLoreWrite();
        }
    return EdFail("Lore kaydı yok.");
}
// ---- metin tablosu: kararli kimlik <icerik>/<anahtar> -> metin (yerellestirme icin) ----
static int EdTextTable(char* out, size_t cap) {
    size_t at = 0;
    int n = 0;
    static char text[EX_BYTES];
    static EdDialogue d;
    out[0] = 0;
    for (int a = 0; a < ed.project.count; ++a) {
        MagContentType t = ed.project.entries[a].type;
        if (t != MAG_CONTENT_DIALOGUE && t != MAG_CONTENT_QUEST && t != MAG_CONTENT_CHARACTER && t != MAG_CONTENT_ITEM &&
            t != MAG_CONTENT_UI && t != MAG_CONTENT_CINEMA)
            continue;
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        const char* id = ed.project.entries[a].id;
        if (t == MAG_CONTENT_CINEMA) { // Eksikler 8: alt yazilar, secimler, yazi katmanlari
            static MagCinemaDef scene;
            memset(&scene, 0, sizeof(scene));
            scene.asset = a;
            strcpy_s(scene.id, sizeof(scene.id), id);
            char key[48], own[512];
            int line = 0;
            for (int k = 0; MagCinemaParse(text, &scene) && MagCineTextAt(&scene, k, key, sizeof(key), own, &line); ++k) {
                if (!AseAppend(out, cap, &at, "%s/%s\t%s\n", id, key, own)) return -1;
                ++n;
            }
            continue;
        }
        if (t == MAG_CONTENT_UI) {
            static MagScreenDef screen;
            memset(&screen, 0, sizeof(screen));
            strcpy_s(screen.id, sizeof(screen.id), id);
            char key[128];
            const char* own = NULL;
            for (int k = 0, ok = MagScreenParse(text, &screen); ok && MagScreenWordAt(&screen, k, key, sizeof(key), &own, NULL); ++k) {
                if (!AseAppend(out, cap, &at, "%s\t%s\n", key, own)) return -1;
                ++n;
            }
            continue;
        } // 21.3: ekran metinleri
        if (t == MAG_CONTENT_ITEM) {
            int page = 0;
            bool pictured = false; // son sayfanin resmi var
            for (char* cursor = text; *cursor;) {
                char* r = cursor;
                while (*cursor && *cursor != '\n') ++cursor;
                if (*cursor) *cursor++ = 0;
                size_t rn = strlen(r);
                if (rn && r[rn - 1] == '\r') r[--rn] = 0;
                if (!strncmp(r, "page ", 5)) { // belge sayfalari: item.x/page1 ...
                    if (!AseAppend(out, cap, &at, "%s/page%d\t%s\n", id, ++page, r + 5)) return -1;
                    ++n, pictured = false;
                    continue;
                }
                if (!strncmp(r, "page_image ", 11)) page += !page || pictured, pictured = true; // yazisiz sayfa da sayilir
                const char* field = !strncmp(r, "name ", 5) ? "name" : !strncmp(r, "description ", 12) ? "description" : NULL;
                if (!field) continue;
                if (!AseAppend(out, cap, &at, "%s/%s\t%s\n", id, field, r + strlen(field) + 1)) return -1;
                ++n;
            }
            continue;
        } // 21.2: esyalar
        if (t == MAG_CONTENT_DIALOGUE) {
            if (!EdDlgParse(text, &d)) continue;
            for (int i = 0; i < d.nodes; ++i)
                if (d.node[i].text[0]) { // metinsiz dugum ve kosul dali cevrilmez (25.6a)
                    if (!AseAppend(out, cap, &at, "%s/%s\t%s\n", id, d.node[i].key, d.node[i].text)) return -1;
                    ++n;
                }
            for (int j = 0; j < d.choices; ++j)
                if (d.choice[j].text[0]) {
                    if (!AseAppend(out, cap, &at, "%s/%s\t%s\n", id, d.choice[j].key, d.choice[j].text)) return -1;
                    ++n;
                }
        } else {
            int alias = 0;
            for (char* cursor = text; *cursor;) {
                char* r = cursor;
                while (*cursor && *cursor != '\n') ++cursor;
                if (*cursor) *cursor++ = 0;
                char* c[12];
                int k = EdDlgFields(r, c, 12);
                if (k == 6 && t == MAG_CONTENT_CHARACTER && !strcmp(c[0], "name_if")) { // kosullu ad: character.x/name2 ...
                    if (!AseAppend(out, cap, &at, "%s/name%d\t%s\n", id, ++alias + 1, c[1])) return -1;
                    ++n;
                }
                if (k == 3 && t == MAG_CONTENT_QUEST && !strcmp(c[0], "step") && c[2][0]) { // adimin hedefi: quest.x/step1 ...
                    if (!AseAppend(out, cap, &at, "%s/step%d\t%s\n", id, atoi(c[1]), c[2])) return -1;
                    ++n;
                }
                if (k == 2 && ((t == MAG_CONTENT_QUEST && (!strcmp(c[0], "title") || (!strcmp(c[0], "about") && c[1][0]))) ||
                               (t == MAG_CONTENT_CHARACTER && !strcmp(c[0], "name")))) {
                    if (!AseAppend(out, cap, &at, "%s/%s\t%s\n", id, c[0], c[1])) return -1;
                    ++n;
                }
            }
        }
    }
    for (int k = 0; k < ed.project.sound_option_count; ++k) { // ses altyazilari ve basarimlar project.mag'de (Eksikler 19)
        const MagSoundOption* o = &ed.project.sound_options[k];
        if (!o->caption[0]) continue;
        if (!AseAppend(out, cap, &at, "%s/caption\t%s\n", o->sound + 1, o->caption)) return -1;
        ++n;
    }
    for (int k = 0; k < ed.project.award_count * 2; ++k) {
        const MagAwardDef* award = &ed.project.awards[k / 2];
        const char* own = k % 2 ? award->about : award->title;
        if (!own[0]) continue;
        if (!AseAppend(out, cap, &at, "award.%s/%s\t%s\n", award->name, k % 2 ? "about" : "title", own)) return -1;
        ++n;
    }
    return n;
}
// Tablonun tamami, boyu ne olursa olsun (cagiran free eder; NULL: bellek yetmedi).
static char* EdTextTableAll(int* count) {
    for (size_t cap = 262144; cap <= (size_t)256 << 20; cap *= 4) {
        char* table = malloc(cap);
        if (!table) break;
        const int n = EdTextTable(table, cap);
        if (n >= 0) {
            if (count) *count = n;
            return table;
        }
        free(table);
    }
    return NULL;
}
static bool EdExportTexts(void) {
    char* table = EdTextTableAll(NULL);
    if (!table) return EdFail("Bellek yetmedi.");
    wchar_t path[1024], folder[1024];
    bool ok = false;
    if (MagEditorAssetPath("lang", folder, 1024) &&
             (CreateDirectoryW(folder, NULL) || GetLastError() == ERROR_ALREADY_EXISTS) &&
             MagEditorAssetPath("lang/tum_metinler.tsv", path, 1024)) // alt cizgi: dil kodu sayilmaz
        ok = EdWriteText(path, table) || EdFail("lang/tum_metinler.tsv yazılamadı.");
    free(table);
    return ok;
}
