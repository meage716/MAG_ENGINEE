// Senarist modeli (Asama 25.6a): rol ekraninin actigi diyalog (ed_story) ve islemleri. Her islem belgeyi denetler
// (EdDlgCheck), dosyaya yazar (EdWriteText: ortak geri al gunlugunde tek adim), yeniden okur (satir numaralari sorun
// rozetleri icin guncel kalir) ve proje sorunlarini yeniler. Denetim reddederse bellekteki degisiklik atilir.
//
// Dugum turu editorundur (#@pos besinci alan); motorun anlami icerikten gelir: metinli dugum konusma (secenekleriyle
// secim), metinsiz dugum girince etkilerini uygular ve kendiliginden ilerler (secenekleri kosul dalidir: ilk uygun olan;
// hicbiri uymazsa next), next|@dialogue.x baska diyalogun girisine atlar.
enum {
    ED_NODE_SAY,
    ED_NODE_CHOICE,
    ED_NODE_BRANCH,
    ED_NODE_VALUE,
    ED_NODE_QUEST,
    ED_NODE_EVENT,
    ED_NODE_SCENE,
    ED_NODE_JUMP,
    ED_NODE_TYPES
};
static const char* ed_node_types[ED_NODE_TYPES] = {"say", "choice", "branch", "value", "quest", "event", "scene", "jump"};
static const char* ed_node_names[ED_NODE_TYPES] = {"Konuşma", "Seçim", "Koşul", "Değer", "Görev", "Olay", "Ara sahne", "Atla"};
static const u32 ed_node_colors[ED_NODE_TYPES] = {0x61AFEF, 0xC678DD, 0xE5C07B, 0x98C379, 0x56B6C2, 0xE06C75, 0xD19A66, 0xABB2BF};
static EdDialogue ed_story; // acik diyalog
static int ed_story_asset = -1;
static uint64_t ed_story_revision;

static int EdStoryChoiceCount(const EdDialogue* d, int node) {
    int n = 0;
    for (int j = 0; j < d->choices; ++j) n += !strcmp(d->choice[j].node, d->node[node].key);
    return n;
}
// Dugumun turu: kayitli tur; yoksa icerikten (metin, secenek, etki, atlama).
static int EdNodeType(const EdDialogue* d, int i) {
    const EdDlgNode* k = &d->node[i];
    for (int t = 0; t < ED_NODE_TYPES; ++t)
        if (!strcmp(k->type, ed_node_types[t])) return t;
    int choices = EdStoryChoiceCount(d, i);
    if (k->text[0]) return choices ? ED_NODE_CHOICE : ED_NODE_SAY;
    if (choices) return ED_NODE_BRANCH;
    for (int e = 0; e < k->effects; ++e) {
        int op = EdDlgIndex(k->effect[e].op, ed_dlg_effects, 9);
        if (op >= 5 && op <= 7) return ED_NODE_QUEST;
        if (op == 8) return ED_NODE_EVENT;
        if (op >= 0) return ED_NODE_VALUE;
    }
    return k->next[0] == '@' ? ED_NODE_JUMP : ED_NODE_VALUE;
}
static bool EdStoryLoad(int asset) {
    static char text[EX_BYTES];
    wchar_t path[1024];
    ed_story_asset = -1;
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_DIALOGUE) return false;
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Diyalog dosyası okunamadı.");
    if (!EdDlgParse(text, &ed_story)) return false;
    ed_story_asset = asset;
    ed_story_revision = ed_revision;
    return true;
}
// Acik diyalog: ayni varlik ve degismemis proje ise yeniden okunmaz (dis degisiklik, geri al: yeniden okunur).
static bool EdStoryOpen(int asset) {
    if (asset == ed_story_asset && ed_story_revision == ed_revision) return true;
    return EdStoryLoad(asset);
}
static bool EdStoryStore(void) {
    int asset = ed_story_asset;
    if (asset < 0) return EdFail("Diyalog açık değil.");
    static char text[EX_BYTES];
    wchar_t path[1024];
    bool ok = EdDlgCheck(&ed_story) && EdDlgWrite(&ed_story, text, sizeof(text)) &&
              MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdWriteText(path, text);
    char error[256];
    strcpy_s(error, sizeof(error), ed.error);
    EdStoryLoad(asset); // basarisizsa degisiklik atilir; basariliysa satirlar guncel
    if (!ok) {
        strcpy_s(ed.error, sizeof(ed.error), error[0] ? error : "Diyalog yazılamadı.");
        return false;
    }
    ed.links_stale = true;
    EdRefreshLinks(); // sorun rozetleri
    return true;
}
static void EdStoryKey(char prefix, char* out) {
    char key[48] = ""; // once gecici: out dizideki kaydin kendisi olabilir (kendini bulmasin)
    for (int k = 1; k < 10000; ++k) {
        snprintf(key, sizeof(key), "%c%d", prefix, k);
        if (EdDlgNodeAt(&ed_story, key) < 0 && EdDlgChoiceAt(&ed_story, key) < 0) break;
    }
    strcpy_s(out, 48, key);
}
// Adlar listesi (tur icin ilk ad): bayrak, deger, esya, gorev yuvasi.
static bool EdStoryFirstName(int kind, char* out, size_t cap) {
    static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
    int n = EdDlgChoices(kind, names, labels, ED_NAME_LIST);
    if (!n) return false;
    strcpy_s(out, cap, names[0]);
    return true;
}
static bool EdStoryHasScript(void) {
    if (ed_story.script[0]) return true;
    int main = EdFindAsset("@script.main");
    if (main < 0) return false;
    strcpy_s(ed_story.script, sizeof(ed_story.script), "@script.main"); // olay etkisi diyalogun betigindeki olayi cagirir
    return true;
}
// Yeni dugum (tur varsayilanlariyla). Donus: sirasi ya da -1.
static int EdStoryAddNode(int type, int x, int y) {
    if (ed_story_asset < 0 || type < 0 || type >= ED_NODE_TYPES) return -1;
    if (ed_story.nodes == ED_DLG_NODES) {
        EdFail("Bir diyalogda en fazla 256 düğüm.");
        return -1;
    }
    EdDlgNode* k = &ed_story.node[ed_story.nodes];
    memset(k, 0, sizeof(*k));
    EdStoryKey('n', k->key);
    strcpy_s(k->next, sizeof(k->next), "end");
    strcpy_s(k->type, sizeof(k->type), ed_node_types[type]);
    k->x = x, k->y = y;
    int index = ed_story.nodes++;
    if (type == ED_NODE_SAY || type == ED_NODE_CHOICE)
        strcpy_s(k->text, sizeof(k->text), type == ED_NODE_SAY ? "Yeni satır." : "Ne dersin?");
    if (type == ED_NODE_CHOICE || type == ED_NODE_BRANCH)
        for (int c = 0; c < (type == ED_NODE_CHOICE ? 2 : 1) && ed_story.choices < 256; ++c) {
            EdDlgChoice* ch = &ed_story.choice[ed_story.choices++];
            memset(ch, 0, sizeof(*ch));
            EdStoryKey('c', ch->key);
            strcpy_s(ch->node, sizeof(ch->node), k->key);
            strcpy_s(ch->text, sizeof(ch->text), type == ED_NODE_BRANCH ? "" : c ? "Hayır." : "Evet.");
            strcpy_s(ch->next, sizeof(ch->next), "end");
            if (type == ED_NODE_BRANCH) { // ornek kosul: ilk deger ya da bayrak
                char name[64];
                EdDlgRule* r = &ch->rule[0];
                if (EdStoryFirstName(1, name, sizeof(name))) {
                    strcpy_s(r->kind, sizeof(r->kind), "value"), strcpy_s(r->id, sizeof(r->id), name);
                    strcpy_s(r->op, sizeof(r->op), "ge"), strcpy_s(r->value, sizeof(r->value), "1");
                    ch->rules = 1;
                } else if (EdStoryFirstName(0, name, sizeof(name))) {
                    strcpy_s(r->kind, sizeof(r->kind), "flag"), strcpy_s(r->id, sizeof(r->id), name);
                    strcpy_s(r->op, sizeof(r->op), "eq"), strcpy_s(r->value, sizeof(r->value), "1");
                    ch->rules = 1;
                }
            }
        }
    char name[64];
    EdDlgEffect* e = &k->effect[0];
    if (type == ED_NODE_VALUE) {
        if (EdStoryFirstName(1, name, sizeof(name)))
            strcpy_s(e->op, sizeof(e->op), "add"), strcpy_s(e->target, sizeof(e->target), name),
                strcpy_s(e->amount, sizeof(e->amount), "1"), k->effects = 1;
        else if (EdStoryFirstName(0, name, sizeof(name)))
            strcpy_s(e->op, sizeof(e->op), "flag"), strcpy_s(e->target, sizeof(e->target), name),
                strcpy_s(e->amount, sizeof(e->amount), "1"), k->effects = 1;
    }
    if (type == ED_NODE_QUEST && EdStoryFirstName(3, name, sizeof(name)))
        strcpy_s(e->op, sizeof(e->op), "start"), strcpy_s(e->target, sizeof(e->target), name),
            strcpy_s(e->amount, sizeof(e->amount), "1"), k->effects = 1;
    if ((type == ED_NODE_EVENT || type == ED_NODE_SCENE) && EdStoryHasScript()) {
        char event[64] = "";
        if (type == ED_NODE_SCENE) { // ilk ara sahne
            int script = EdFindAsset(ed_story.script);
            wchar_t path[1024];
            static char source[262144];
            static EdSceneInfo scenes[32];
            if (script >= 0 && MagEditorAssetPath(ed.project.entries[script].file, path, 1024) &&
                EdRead(path, source, sizeof(source)) && EdSceneList(source, scenes, 32) > 0)
                strcpy_s(event, sizeof(event), scenes[0].name);
        }
        if (!event[0]) snprintf(event, sizeof(event), "%s%s", type == ED_NODE_SCENE ? "AraSahne" : "DiyalogOlay", k->key + 1);
        strcpy_s(e->op, sizeof(e->op), "after"), strcpy_s(e->target, sizeof(e->target), event),
            strcpy_s(e->amount, sizeof(e->amount), "1");
        k->effects = 1;
    }
    if (type == ED_NODE_JUMP)
        for (int a = 0; a < ed.project.count; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_DIALOGUE && a != ed_story_asset) {
                snprintf(k->next, sizeof(k->next), "@%s", ed.project.entries[a].id);
                break;
            }
    if (!ed_story.entry[0]) strcpy_s(ed_story.entry, sizeof(ed_story.entry), k->key);
    if ((type == ED_NODE_EVENT || type == ED_NODE_SCENE) && k->effects) { // olay tanimi yoksa koda eklenir
        EdScanEvents();
        if (EdEventIndex(k->effect[0].target) < 0) {
            bool dry = ed_open_dry;
            ed_open_dry = true;
            bool made = EdGoToEvent(k->effect[0].target);
            ed_open_dry = dry;
            if (!made) return -1;
        }
    }
    return EdStoryStore() ? index : -1;
}
static void EdStoryClean(char* text) {
    EdDlgClean(text);
}
static bool EdStorySetText(int i, const char* text) {
    if (i < 0 || i >= ed_story.nodes) return false;
    char clean[2049];
    strncpy_s(clean, sizeof(clean), text, _TRUNCATE);
    EdStoryClean(clean);
    int type = EdNodeType(&ed_story, i);
    if (!clean[0] && (type == ED_NODE_SAY || type == ED_NODE_CHOICE))
        return EdFail("Konuşma metni boş olamaz (metinsiz düğüm için türü değiştir).");
    strcpy_s(ed_story.node[i].text, sizeof(ed_story.node[i].text), clean);
    return EdStoryStore();
}
// Satirin basindaki {mood x} (duygu): okur ya da degistirir ("" kaldirir).
static void EdStoryMood(const char* text, char* out, size_t cap) {
    out[0] = 0;
    if (strncmp(text, "{mood ", 6)) return;
    const char* close = strchr(text, '}');
    if (!close) return;
    size_t n = (size_t)(close - text - 6);
    if (n >= cap) n = cap - 1;
    memcpy(out, text + 6, n);
    out[n] = 0;
}
static bool EdStorySetMood(int i, const char* mood) {
    if (i < 0 || i >= ed_story.nodes) return false;
    char* text = ed_story.node[i].text;
    char rest[2049];
    const char* body = text;
    if (!strncmp(text, "{mood ", 6) && strchr(text, '}')) {
        body = strchr(text, '}') + 1;
        while (*body == ' ') ++body;
    }
    strcpy_s(rest, sizeof(rest), body);
    if (mood && mood[0])
        snprintf(text, sizeof(ed_story.node[i].text), "{mood %s} %s", mood, rest);
    else
        strcpy_s(text, sizeof(ed_story.node[i].text), rest);
    return EdStoryStore();
}
static bool EdStorySetWho(int i, const char* ref) {
    if (i < 0 || i >= ed_story.nodes) return false;
    strcpy_s(ed_story.node[i].who, sizeof(ed_story.node[i].who), ref && strcmp(ref, ed_story.speaker) ? ref : "");
    return EdStoryStore();
}
// Hedef: end, dugum anahtari ya da @dialogue.x. choice < 0: dugumun devami; >= 0: secenegin.
static bool EdStoryLink(int node, int choice, const char* target) {
    if (choice >= 0) {
        if (choice >= ed_story.choices) return false;
        strcpy_s(ed_story.choice[choice].next, sizeof(ed_story.choice[choice].next), target);
    } else {
        if (node < 0 || node >= ed_story.nodes) return false;
        strcpy_s(ed_story.node[node].next, sizeof(ed_story.node[node].next), target);
    }
    return EdStoryStore();
}
static bool EdStorySetEntry(int i) {
    if (i < 0 || i >= ed_story.nodes) return false;
    strcpy_s(ed_story.entry, sizeof(ed_story.entry), ed_story.node[i].key);
    return EdStoryStore();
}
// Turu degistir: metinli turlere yer tutucu metin, metinsiz turlerde metin kalkar (Ctrl+Z geri getirir).
static bool EdStorySetType(int i, int type) {
    if (i < 0 || i >= ed_story.nodes || type < 0 || type >= ED_NODE_TYPES) return false;
    EdDlgNode* k = &ed_story.node[i];
    strcpy_s(k->type, sizeof(k->type), ed_node_types[type]);
    if (type == ED_NODE_SAY || type == ED_NODE_CHOICE) {
        if (!k->text[0]) strcpy_s(k->text, sizeof(k->text), "Yeni satır.");
        for (int j = 0; j < ed_story.choices; ++j) // oyuncu secenegi metinsiz olamaz
            if (!strcmp(ed_story.choice[j].node, k->key) && !ed_story.choice[j].text[0])
                strcpy_s(ed_story.choice[j].text, sizeof(ed_story.choice[j].text), "Seçenek.");
    } else {
        k->text[0] = 0, k->voice[0] = 0;
        for (int j = ed_story.choices - 1; j >= 0; --j) // metinsiz dugum konusmaz: akilli cevaplari da gider
            if (!strcmp(ed_story.choice[j].alt, k->key)) {
                memmove(&ed_story.choice[j], &ed_story.choice[j + 1], (size_t)(ed_story.choices - j - 1) * sizeof(EdDlgChoice));
                --ed_story.choices;
            }
    }
    if (type == ED_NODE_JUMP && k->next[0] != '@')
        for (int a = 0; a < ed.project.count; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_DIALOGUE && a != ed_story_asset) {
                snprintf(k->next, sizeof(k->next), "@%s", ed.project.entries[a].id);
                break;
            }
    return EdStoryStore();
}
static bool EdStoryMoveMany(const int* list, int count, int dx, int dy) {
    for (int n = 0; n < count; ++n)
        if (list[n] >= 0 && list[n] < ed_story.nodes) {
            ed_story.node[list[n]].x += dx;
            ed_story.node[list[n]].y += dy;
        }
    return EdStoryStore();
}
static bool EdStoryMove(int i, int x, int y) {
    if (i < 0 || i >= ed_story.nodes) return false;
    ed_story.node[i].x = x, ed_story.node[i].y = y;
    return EdStoryStore();
}
static void EdStoryDropNode(int i) {
    char key[48];
    strcpy_s(key, sizeof(key), ed_story.node[i].key);
    for (int j = ed_story.choices - 1; j >= 0; --j)
        if (!strcmp(ed_story.choice[j].node, key) || !strcmp(ed_story.choice[j].alt, key)) {
            memmove(&ed_story.choice[j], &ed_story.choice[j + 1], (size_t)(ed_story.choices - j - 1) * sizeof(EdDlgChoice));
            --ed_story.choices;
        }
    memmove(&ed_story.node[i], &ed_story.node[i + 1], (size_t)(ed_story.nodes - i - 1) * sizeof(EdDlgNode));
    --ed_story.nodes;
    for (int k = 0; k < ed_story.nodes; ++k)
        if (!strcmp(ed_story.node[k].next, key)) strcpy_s(ed_story.node[k].next, 48, "end");
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].next, key)) strcpy_s(ed_story.choice[j].next, 48, "end");
}
// Dugumleri sil (secenekleriyle; onlara giden baglantilar Son olur). Hepsi silinemez.
static bool EdStoryDelete(const int* list, int count) {
    bool drop[ED_DLG_NODES] = {0};
    int left = ed_story.nodes;
    for (int n = 0; n < count; ++n)
        if (list[n] >= 0 && list[n] < ed_story.nodes && !drop[list[n]]) drop[list[n]] = true, --left;
    if (left == ed_story.nodes) return false;
    if (left <= 0) return EdFail("Son düğüm silinemez.");
    for (int i = ed_story.nodes - 1; i >= 0; --i)
        if (drop[i]) EdStoryDropNode(i);
    if (EdDlgNodeAt(&ed_story, ed_story.entry) < 0) strcpy_s(ed_story.entry, sizeof(ed_story.entry), ed_story.node[0].key);
    return EdStoryStore();
}
// Pano: dugumler ve secenekleri; yapistirinca yeni anahtarlar, aralarindaki baglantilar yeni anahtarlara gider.
enum { ED_STORY_CLIP = 192 }; // panodaki secenek ve akilli cevap
static struct {
    int nodes, choices, x, y;
    EdDlgNode node[32];
    EdDlgChoice choice[ED_STORY_CLIP];
} ed_story_clip;
static int EdStoryCopy(const int* list, int count) {
    ed_story_clip.nodes = ed_story_clip.choices = 0;
    int left = 1 << 30, top = 1 << 30;
    for (int n = 0; n < count && ed_story_clip.nodes < 32; ++n) {
        int i = list[n];
        if (i < 0 || i >= ed_story.nodes) continue;
        ed_story_clip.node[ed_story_clip.nodes++] = ed_story.node[i];
        if (ed_story.node[i].x < left) left = ed_story.node[i].x;
        if (ed_story.node[i].y < top) top = ed_story.node[i].y;
        for (int j = 0; j < ed_story.choices && ed_story_clip.choices < ED_STORY_CLIP; ++j)
            if (!strcmp(ed_story.choice[j].node, ed_story.node[i].key) || !strcmp(ed_story.choice[j].alt, ed_story.node[i].key))
                ed_story_clip.choice[ed_story_clip.choices++] = ed_story.choice[j];
    }
    ed_story_clip.x = left, ed_story_clip.y = top;
    return ed_story_clip.nodes;
}
// Yapistir (x, y: sol ust). Donus: ilk yeni dugumun sirasi ya da -1; first/count yeni dugumler.
static int EdStoryPaste(int x, int y, int* count_out) {
    if (count_out) *count_out = 0;
    if (!ed_story_clip.nodes || ed_story_asset < 0) return -1;
    if (ed_story.nodes + ed_story_clip.nodes > ED_DLG_NODES || ed_story.choices + ed_story_clip.choices > ED_DLG_CHOICES) {
        EdFail("Diyalog dolu (256 düğüm, 512 seçenek).");
        return -1;
    }
    char old_keys[32][48], new_keys[32][48];
    int first = ed_story.nodes;
    for (int n = 0; n < ed_story_clip.nodes; ++n) {
        EdDlgNode* k = &ed_story.node[ed_story.nodes];
        *k = ed_story_clip.node[n];
        strcpy_s(old_keys[n], 48, k->key);
        EdStoryKey('n', k->key);
        strcpy_s(new_keys[n], 48, k->key);
        k->x = x + (k->x - ed_story_clip.x), k->y = y + (k->y - ed_story_clip.y);
        ++ed_story.nodes;
    }
    for (int c = 0; c < ed_story_clip.choices; ++c) {
        EdDlgChoice* ch = &ed_story.choice[ed_story.choices];
        *ch = ed_story_clip.choice[c];
        EdStoryKey('c', ch->key);
        for (int n = 0; n < ed_story_clip.nodes; ++n) // sure dolunca secilen secenek (Eksikler 18)
            if (ed_story_clip.node[n].late[0] && !strcmp(ed_story_clip.node[n].late, ed_story_clip.choice[c].key)) strcpy_s(ed_story.node[first + n].late, 48, ch->key);
        for (int n = 0; n < ed_story_clip.nodes; ++n)
            if (ch->alt[0] ? !strcmp(ch->alt, old_keys[n]) : !strcmp(ch->node, old_keys[n])) {
                strcpy_s(ch->alt[0] ? ch->alt : ch->node, 48, new_keys[n]);
                break; // yeni anahtar baska bir eski anahtarla ayni olabilir
            }
        ++ed_story.choices;
    }
    // Baglantilar: kopyalananlar arasindakiler yeni anahtara; disaridakiler bu diyalogda varsa kalir, yoksa Son.
    for (int i = first; i < ed_story.nodes; ++i) {
        char* targets[1 + ED_STORY_CLIP];
        int t = 0;
        targets[t++] = ed_story.node[i].next;
        for (int j = 0; j < ed_story.choices; ++j)
            if (!strcmp(ed_story.choice[j].node, ed_story.node[i].key)) targets[t++] = ed_story.choice[j].next;
        for (int k = 0; k < t; ++k) {
            bool mapped = false;
            for (int n = 0; n < ed_story_clip.nodes && !mapped; ++n)
                if (!strcmp(targets[k], old_keys[n])) strcpy_s(targets[k], 48, new_keys[n]), mapped = true;
            if (!mapped && !EdDlgTarget(&ed_story, targets[k])) strcpy_s(targets[k], 48, "end");
        }
    }
    if (!EdStoryStore()) return -1;
    if (count_out) *count_out = ed_story_clip.nodes;
    return first;
}
static int EdStoryDuplicate(const int* list, int count, int* count_out) {
    if (!EdStoryCopy(list, count)) return -1;
    return EdStoryPaste(ed_story_clip.x + 40, ed_story_clip.y + 40, count_out);
}
// --- Secenekler --------------------------------------------------------------------------------------------------------
static int EdStoryAddChoice(int node) {
    if (node < 0 || node >= ed_story.nodes) return -1;
    if (ed_story.choices == ED_DLG_CHOICES) {
        EdFail("Bir diyalogda en fazla 512 seçenek ve akıllı cevap.");
        return -1;
    }
    bool branch = !ed_story.node[node].text[0];
    EdDlgChoice* c = &ed_story.choice[ed_story.choices];
    memset(c, 0, sizeof(*c));
    EdStoryKey('c', c->key);
    strcpy_s(c->node, sizeof(c->node), ed_story.node[node].key);
    strcpy_s(c->text, sizeof(c->text), branch ? "" : "Yeni seçenek.");
    strcpy_s(c->next, sizeof(c->next), "end");
    int index = ed_story.choices++;
    return EdStoryStore() ? index : -1;
}
// Akilli cevap (Eksikler 7): satirin metni yerine, kosulu tutunca soylenen baska metin (en ozel olan kazanir; bir kez
// olanlar soylenince siradakine gecer). flag: "bu olaydan sonra" kisa yolu, kosulu hazir gelir. Donus: sirasi ya da -1.
static int EdStoryAddAlt(int node, const char* flag) {
    if (node < 0 || node >= ed_story.nodes) return -1;
    if (!ed_story.node[node].text[0]) {
        EdFail("Akıllı cevap konuşan satıra eklenir (bu düğümün metni yok).");
        return -1;
    }
    if (ed_story.choices == ED_DLG_CHOICES) {
        EdFail("Bir diyalogda en fazla 512 seçenek ve akıllı cevap.");
        return -1;
    }
    EdDlgChoice* c = &ed_story.choice[ed_story.choices];
    memset(c, 0, sizeof(*c));
    EdStoryKey('a', c->key);
    strcpy_s(c->alt, sizeof(c->alt), ed_story.node[node].key);
    strcpy_s(c->text, sizeof(c->text), "Başka cevap.");
    strcpy_s(c->next, sizeof(c->next), "end");
    if (flag) {
        EdDlgRule* r = &c->rule[c->rules++];
        strcpy_s(r->kind, sizeof(r->kind), "flag"), strcpy_s(r->op, sizeof(r->op), "eq"), strcpy_s(r->value, sizeof(r->value), "1");
        strcpy_s(r->id, sizeof(r->id), flag);
    } else
        c->once = true; // kosulsuz: yalniz ilk gelisinde soylenir, sonra satirin kendi metni
    int index = ed_story.choices++;
    return EdStoryStore() ? index : -1;
}
static int EdStoryAltCount(const EdDialogue* d, int node) {
    int n = 0;
    for (int j = 0; j < d->choices; ++j) n += !strcmp(d->choice[j].alt, d->node[node].key);
    return n;
}
static bool EdStorySetPicture(int i, const char* image) { // "" kaldirir
    if (i < 0 || i >= ed_story.nodes) return false;
    strcpy_s(ed_story.node[i].picture, sizeof(ed_story.node[i].picture), image);
    return EdStoryStore();
}
static bool EdStorySetBest(int i, bool best) {
    if (i < 0 || i >= ed_story.nodes) return false;
    ed_story.node[i].best = best;
    return EdStoryStore();
}
static bool EdStorySetChoiceText(int j, const char* text) {
    if (j < 0 || j >= ed_story.choices) return false;
    static char clean[2049];
    strncpy_s(clean, ed_story.choice[j].alt[0] ? sizeof(clean) : ED_CHOICE_TEXT, text, _TRUNCATE);
    for (size_t n = strlen(clean); n && ((u8)text[n] & 0xC0) == 0x80 && text[n];) { // yarim harf kalmasin
        clean[--n] = 0;
        if (((u8)text[n] & 0xC0) != 0x80) break;
    }
    EdStoryClean(clean);
    strcpy_s(ed_story.choice[j].text, sizeof(ed_story.choice[j].text), clean);
    return EdStoryStore();
}
static bool EdStorySetChoiceFlags(int j, bool once, bool hidden, bool any) {
    if (j < 0 || j >= ed_story.choices) return false;
    ed_story.choice[j].once = once, ed_story.choice[j].hidden = hidden, ed_story.choice[j].any = any;
    return EdStoryStore();
}
static bool EdStoryDeleteChoice(int j) {
    if (j < 0 || j >= ed_story.choices) return false;
    memmove(&ed_story.choice[j], &ed_story.choice[j + 1], (size_t)(ed_story.choices - j - 1) * sizeof(EdDlgChoice));
    --ed_story.choices;
    return EdStoryStore();
}
// Secenek sirasi (kosul dalinda ilk uyan kazanir): ayni dugumun bir onceki / sonraki secenegiyle yer degistirir.
static bool EdStoryMoveChoice(int j, int dir) {
    if (j < 0 || j >= ed_story.choices) return false;
    int k = j;
    do k += dir;
    while (k >= 0 && k < ed_story.choices &&
           (strcmp(ed_story.choice[k].node, ed_story.choice[j].node) || strcmp(ed_story.choice[k].alt, ed_story.choice[j].alt)));
    if (k < 0 || k >= ed_story.choices) return false;
    static EdDlgChoice swap;
    swap = ed_story.choice[j];
    ed_story.choice[j] = ed_story.choice[k];
    ed_story.choice[k] = swap;
    return EdStoryStore();
}
static bool EdStoryAddRule(int j) {
    if (j < 0 || j >= ed_story.choices) return false;
    EdDlgChoice* c = &ed_story.choice[j];
    if (c->rules == 8) return EdFail("Seçenek başına en fazla 8 koşul.");
    EdDlgRule* r = &c->rule[c->rules];
    memset(r, 0, sizeof(*r));
    char name[64];
    if (EdStoryFirstName(1, name, sizeof(name)))
        strcpy_s(r->kind, sizeof(r->kind), "value"), strcpy_s(r->id, sizeof(r->id), name), strcpy_s(r->op, sizeof(r->op), "ge");
    else if (EdStoryFirstName(0, name, sizeof(name)))
        strcpy_s(r->kind, sizeof(r->kind), "flag"), strcpy_s(r->id, sizeof(r->id), name), strcpy_s(r->op, sizeof(r->op), "eq");
    else if (EdStoryFirstName(2, name, sizeof(name)))
        strcpy_s(r->kind, sizeof(r->kind), "item"), strcpy_s(r->id, sizeof(r->id), name), strcpy_s(r->op, sizeof(r->op), "ge");
    else
        return EdFail("Koşul için önce bir değer, bayrak ya da eşya ekle (project.mag).");
    strcpy_s(r->value, sizeof(r->value), "1");
    ++c->rules;
    return EdStoryStore();
}
static bool EdStorySetRule(int j, int r, const char* kind, const char* id, const char* op, const char* value) {
    if (j < 0 || j >= ed_story.choices || r < 0 || r >= ed_story.choice[j].rules) return false;
    EdDlgRule* x = &ed_story.choice[j].rule[r];
    if (kind) strcpy_s(x->kind, sizeof(x->kind), kind);
    if (id) strcpy_s(x->id, sizeof(x->id), id);
    if (op) strcpy_s(x->op, sizeof(x->op), op);
    if (value) strcpy_s(x->value, sizeof(x->value), value);
    return EdStoryStore();
}
static bool EdStoryDeleteRule(int j, int r) {
    if (j < 0 || j >= ed_story.choices || r < 0 || r >= ed_story.choice[j].rules) return false;
    EdDlgChoice* c = &ed_story.choice[j];
    memmove(&c->rule[r], &c->rule[r + 1], (size_t)(c->rules - r - 1) * sizeof(EdDlgRule));
    --c->rules;
    return EdStoryStore();
}
// Etki listesi: dugumun (node) ya da secenegin.
static EdDlgEffect* EdStoryEffects(bool node, int index, int** count) {
    if (node && index >= 0 && index < ed_story.nodes) return *count = &ed_story.node[index].effects, ed_story.node[index].effect;
    if (!node && index >= 0 && index < ed_story.choices)
        return *count = &ed_story.choice[index].effects, ed_story.choice[index].effect;
    return NULL;
}
static bool EdStoryAddEffect(bool node, int index, const char* op) {
    int* count;
    EdDlgEffect* list = EdStoryEffects(node, index, &count);
    if (!list) return false;
    if (*count == 8) return EdFail("En fazla 8 etki.");
    EdDlgEffect* e = &list[*count];
    memset(e, 0, sizeof(*e));
    int o = EdDlgIndex(op ? op : "add", ed_dlg_effects, 9);
    if (o < 0) o = 2;
    strcpy_s(e->op, sizeof(e->op), ed_dlg_effects[o]);
    strcpy_s(e->amount, sizeof(e->amount), "1");
    char name[64] = "";
    if (o == 8) {
        if (!EdStoryHasScript()) return EdFail("Olay için oyunun betiği (main.magc) gerekir.");
        snprintf(name, sizeof(name), "DiyalogOlay%d", ed_story.nodes + ed_story.choices);
    } else if (!EdStoryFirstName(o == 0 ? 0 : o <= 2 ? 1 : o <= 4 ? 2 : 3, name, sizeof(name)))
        return EdFail(o == 0   ? "Önce bir bayrak ekle (project.mag)."
                      : o <= 2 ? "Önce bir değer ekle (project.mag)."
                      : o <= 4 ? "Önce bir eşya ekle."
                               : "Önce bir görev ekle.");
    strcpy_s(e->target, sizeof(e->target), name);
    ++*count;
    if (o == 8) {
        EdScanEvents();
        if (EdEventIndex(name) < 0) {
            bool dry = ed_open_dry;
            ed_open_dry = true;
            bool made = EdGoToEvent(name);
            ed_open_dry = dry;
            if (!made) return false;
        }
    }
    return EdStoryStore();
}
static bool EdStorySetEffect(bool node, int index, int e, const char* op, const char* target, const char* amount) {
    int* count;
    EdDlgEffect* list = EdStoryEffects(node, index, &count);
    if (!list || e < 0 || e >= *count) return false;
    EdDlgEffect* x = &list[e];
    if (op && strcmp(op, x->op)) { // islem degisince hedef o turun ilk adi olur
        int o = EdDlgIndex(op, ed_dlg_effects, 9);
        if (o < 0) return false;
        strcpy_s(x->op, sizeof(x->op), op);
        char name[64] = "";
        if (o == 8)
            snprintf(name, sizeof(name), "DiyalogOlay%d", index + 1);
        else
            EdStoryFirstName(o == 0 ? 0 : o <= 2 ? 1 : o <= 4 ? 2 : 3, name, sizeof(name));
        strcpy_s(x->target, sizeof(x->target), name);
        strcpy_s(x->amount, sizeof(x->amount), "1");
        if (o == 8 && !EdStoryHasScript()) return EdFail("Olay için oyunun betiği (main.magc) gerekir.");
    }
    if (target) strcpy_s(x->target, sizeof(x->target), target);
    if (amount) strcpy_s(x->amount, sizeof(x->amount), amount);
    if (!strcmp(x->op, "after")) { // olay tanimi yoksa koda eklenir
        if (!EdIdentifier(x->target)) return EdFail("Olay adı: harf, rakam ve _ (rakamla başlamaz).");
        EdScanEvents();
        if (EdEventIndex(x->target) < 0) {
            bool dry = ed_open_dry;
            ed_open_dry = true;
            bool made = EdGoToEvent(x->target);
            ed_open_dry = dry;
            if (!made) return false;
        }
    }
    return EdStoryStore();
}
static bool EdStoryDeleteEffect(bool node, int index, int e) {
    int* count;
    EdDlgEffect* list = EdStoryEffects(node, index, &count);
    if (!list || e < 0 || e >= *count) return false;
    memmove(&list[e], &list[e + 1], (size_t)(*count - e - 1) * sizeof(EdDlgEffect));
    --*count;
    return EdStoryStore();
}
// --- Sahne cerceveleri, diyalog ayarlari ------------------------------------------------------------------------------------
static int EdStoryAddGroup(const char* title, int x, int y, int w, int h) {
    if (ed_story.groups == 16) {
        EdFail("En fazla 16 çerçeve.");
        return -1;
    }
    EdDlgGroup* g = &ed_story.group[ed_story.groups];
    memset(g, 0, sizeof(*g));
    strncpy_s(g->title, sizeof(g->title), title, _TRUNCATE);
    EdStoryClean(g->title);
    g->x = x, g->y = y, g->w = w < 120 ? 120 : w, g->h = h < 80 ? 80 : h;
    int index = ed_story.groups++;
    return EdStoryStore() ? index : -1;
}
static bool EdStorySetGroup(int g, const char* title, int x, int y, int w, int h) {
    if (g < 0 || g >= ed_story.groups) return false;
    EdDlgGroup* k = &ed_story.group[g];
    if (title) {
        strncpy_s(k->title, sizeof(k->title), title, _TRUNCATE);
        EdStoryClean(k->title);
    }
    k->x = x, k->y = y, k->w = w < 120 ? 120 : w, k->h = h < 80 ? 80 : h;
    return EdStoryStore();
}
static bool EdStoryDeleteGroup(int g) {
    if (g < 0 || g >= ed_story.groups) return false;
    memmove(&ed_story.group[g], &ed_story.group[g + 1], (size_t)(ed_story.groups - g - 1) * sizeof(EdDlgGroup));
    --ed_story.groups;
    return EdStoryStore();
}
static bool EdStorySetSpeaker(const char* ref) {
    strcpy_s(ed_story.speaker, sizeof(ed_story.speaker), ref);
    return EdStoryStore();
}
static bool EdStorySetScript(const char* ref) {
    strcpy_s(ed_story.script, sizeof(ed_story.script), ref ? ref : "");
    return EdStoryStore();
}
// Yeni diyalog: konusan yoksa "anlatici" karakteri olusur. Donus: varlik ya da -1.
static int EdStoryNewDialogue(const char* name) {
    int character = -1;
    for (int a = 0; a < ed.project.count && character < 0; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) character = a;
    if (character < 0) character = EdNewContent(MAG_CONTENT_CHARACTER, "anlatici");
    if (character < 0) return -1;
    return EdNewDialogue(name, character);
}
// Dugum boyu tahmini (dunya birimi; otomatik yerlesim ve kucuk harita).
static int EdStoryNodeHeight(int i) {
    int text = (int)strlen(ed_story.node[i].text), lines = text ? (text + 31) / 32 : 0;
    if (lines > 12) lines = 12;
    lines += EdStoryAltCount(&ed_story, i) + (ed_story.node[i].picture[0] != 0) + (ed_story.node[i].voice[0] != 0) + (ed_story.node[i].tenths != 0);
    return 34 + lines * 17 + EdStoryChoiceCount(&ed_story, i) * 24 + 26;
}
// Otomatik yerlesim: giristen derinlige gore sutunlar, sutunda bulunma sirasiyla; ulasilmayanlar en sagda.
static bool EdStoryAutoLayout(void) {
    int depth[ED_DLG_NODES], order[ED_DLG_NODES], count = 0;
    for (int i = 0; i < ED_DLG_NODES; ++i) depth[i] = -1;
    int entry = EdDlgNodeAt(&ed_story, ed_story.entry);
    if (entry < 0) return EdFail("Giriş düğümü yok.");
    depth[entry] = 0;
    order[count++] = entry;
    for (int at = 0; at < count; ++at) {
        int i = order[at];
        const char* outs[1 + ED_DLG_CHOICES];
        int n = 0;
        outs[n++] = ed_story.node[i].next;
        for (int j = 0; j < ed_story.choices; ++j)
            if (!strcmp(ed_story.choice[j].node, ed_story.node[i].key)) outs[n++] = ed_story.choice[j].next;
        for (int k = 0; k < n; ++k) {
            int to = EdDlgNodeAt(&ed_story, outs[k]);
            if (to >= 0 && depth[to] < 0) depth[to] = depth[i] + 1, order[count++] = to;
        }
    }
    int last = 0;
    for (int i = 0; i < ed_story.nodes; ++i)
        if (depth[i] > last) last = depth[i];
    for (int i = 0; i < ed_story.nodes; ++i)
        if (depth[i] < 0) depth[i] = last + 1, order[count++] = i;
    int column_y[130];
    for (int c = 0; c < 130; ++c) column_y[c] = 40;
    for (int at = 0; at < count; ++at) {
        int i = order[at], c = depth[i] < 129 ? depth[i] : 129;
        ed_story.node[i].x = 40 + c * 300;
        ed_story.node[i].y = column_y[c];
        column_y[c] += EdStoryNodeHeight(i) + 40;
    }
    return EdStoryStore();
}
// --- Okunur etiketler ---------------------------------------------------------------------------------------------------
static void EdStoryQuestTitle(const char* slot, char* out, size_t cap) {
    static EdQuestRow rows[MN_QUESTS];
    int n = EdQuestRows(rows, MN_QUESTS);
    for (int i = 0; i < n; ++i)
        if (rows[i].slot == atoi(slot)) {
            strncpy_s(out, cap, rows[i].title, _TRUNCATE);
            return;
        }
    snprintf(out, cap, "görev %s", slot);
}
static const char* EdStoryShort(const char* id) { // item.anahtar -> esyanin adi
    if (!strncmp(id, "item.", 5) || !strncmp(id, "@item.", 6)) {
        const char* shown = EdItemShown(id);
        if (shown != id) return shown;
    }
    const char* dot = strchr(id, '.');
    return id[0] == '@' || (dot && !strncmp(id, "item.", 5)) ? (dot ? dot + 1 : id) : id;
}
static void EdStoryRuleLabel(const EdDlgRule* r, char* out, size_t cap) {
    static const char* ops[6] = {"=", "≠", "≥", "≤", ">", "<"};
    int op = EdDlgIndex(r->op, ed_dlg_ops, 6), kind = EdDlgIndex(r->kind, ed_dlg_kinds, ED_DLG_KINDS);
    const char* o = op >= 0 ? ops[op] : "?";
    if (kind == 0 && op == 0 && (!strcmp(r->value, "1") || !strcmp(r->value, "0")))
        snprintf(out, cap, "%s%s", r->value[0] == '1' ? "" : "değil ", r->id);
    else if (kind == 3 || kind == 4) {
        static const char* status[4] = {"başlamadı", "sürüyor", "bitti", "başarısız"};
        char title[128];
        EdStoryQuestTitle(r->id, title, sizeof(title));
        int v = atoi(r->value);
        if (kind == 3 && op == 0 && v >= 0 && v <= 3)
            snprintf(out, cap, "%s: %s", title, status[v]);
        else
            snprintf(out, cap, "%s %s %s %s", title, kind == 4 ? "adım" : "durum", o, r->value);
    } else
        snprintf(out, cap, "%s %s %s", kind == 5 && MagCountByName(r->id) >= 0 ? ed_count_labels[MagCountByName(r->id)] : EdStoryShort(r->id),
                 o, r->value);
}
static void EdStoryEffectLabel(const EdDlgEffect* e, char* out, size_t cap) {
    int op = EdDlgIndex(e->op, ed_dlg_effects, 9);
    char title[128];
    switch (op) {
    case 0: snprintf(out, cap, "%s = %s", e->target, e->amount); break;
    case 1: snprintf(out, cap, "%s = %s", e->target, e->amount); break;
    case 2: snprintf(out, cap, "%s %s%s", e->target, e->amount[0] == '-' ? "" : "+", e->amount); break;
    case 3: snprintf(out, cap, "+%s %s", e->amount, EdStoryShort(e->target)); break;
    case 4: snprintf(out, cap, "-%s %s", e->amount, EdStoryShort(e->target)); break;
    case 5:
    case 6:
    case 7:
        EdStoryQuestTitle(e->target, title, sizeof(title));
        snprintf(out, cap, "%s %s", title, op == 5 ? "başlar" : op == 6 ? "ilerler" : "başarısız");
        break;
    case 8: snprintf(out, cap, "%s()", e->target); break;
    default: snprintf(out, cap, "%s %s %s", e->op, e->target, e->amount); break;
    }
}
// Secenegin kosullari tek satir: "güven ≥ 3 ve kapi_acik" (any: "veya").
static void EdStoryRulesLabel(const EdDlgChoice* c, char* out, size_t cap) {
    out[0] = 0;
    for (int r = 0; r < c->rules; ++r) {
        char one[160];
        EdStoryRuleLabel(&c->rule[r], one, sizeof(one));
        if (r) strncat_s(out, cap, c->any ? " veya " : " ve ", _TRUNCATE);
        strncat_s(out, cap, one, _TRUNCATE);
    }
}
// Hedefin okunur adi: Son, dugumun metni ya da diger diyalog.
static void EdStoryTargetLabel(const char* target, char* out, size_t cap) {
    if (!strcmp(target, "end")) {
        strcpy_s(out, cap, "Son");
        return;
    }
    if (target[0] == '@') {
        snprintf(out, cap, "→ %s", target + 1);
        return;
    }
    int i = EdDlgNodeAt(&ed_story, target);
    if (i < 0) {
        snprintf(out, cap, "%s (yok)", target);
        return;
    }
    char text[64];
    const char* t = ed_story.node[i].text;
    if (!strncmp(t, "{mood ", 6) && strchr(t, '}')) t = strchr(t, '}') + 1;
    while (*t == ' ') ++t;
    strncpy_s(text, sizeof(text), t[0] ? t : ed_node_names[EdNodeType(&ed_story, i)], _TRUNCATE);
    if (strlen(t) > 30) {
        int n = 30;
        while (n > 0 && ((u8)text[n] & 0xC0) == 0x80) --n;
        text[n] = 0;
        strcat_s(text, sizeof(text), "…");
    }
    snprintf(out, cap, "%s · %s", target, text);
}
// --- Sorunlar (rozetler) --------------------------------------------------------------------------------------------------
// Bulgunun icerigi: "dosya:satir" dosyasindan (koseli parantezdeki kimlik denetimin kaynagidir, dosya degil).
static int EdProblemAsset(const EdProblem* p) {
    for (int a = 0; p->file[0] && a < ed.project.count; ++a)
        if (!strcmp(ed.project.entries[a].file, p->file)) return a;
    return p->asset;
}
// Proje denetiminin bu diyaloga ait bulgusu hangi dugumde: dugum, secenek, kosul ya da etki satiri.
static int EdStoryProblemNode(const EdProblem* p) {
    if (ed_story_asset < 0 || EdProblemAsset(p) != ed_story_asset || p->line <= 0) return -1;
    for (int i = 0; i < ed_story.nodes; ++i) {
        const EdDlgNode* k = &ed_story.node[i];
        if (k->line == p->line) return i;
        for (int e = 0; e < k->effects; ++e)
            if (k->effect[e].line == p->line) return i;
    }
    for (int j = 0; j < ed_story.choices; ++j) {
        const EdDlgChoice* c = &ed_story.choice[j];
        bool hit = c->line == p->line;
        for (int r = 0; r < c->rules && !hit; ++r) hit = c->rule[r].line == p->line;
        for (int e = 0; e < c->effects && !hit; ++e) hit = c->effect[e].line == p->line;
        if (hit) return EdDlgNodeAt(&ed_story, c->alt[0] ? c->alt : c->node);
    }
    return -1;
}
static int EdStoryNodeProblems(int node, bool* error) {
    int n = 0;
    *error = false;
    for (int i = 0; i < ed_problem_count; ++i)
        if (EdStoryProblemNode(&ed_problems[i]) == node) {
            ++n;
            *error = *error || ed_problems[i].error;
        }
    return n;
}
