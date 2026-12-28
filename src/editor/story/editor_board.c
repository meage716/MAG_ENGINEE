// Hikaye panosu (Eksikler 12, 28.2): bolum -> sahne. Sahne kendi basina bir icerik degildir; var olan oda, konusma, sinematik ve
// gorevi bir araya toplayan yazar kaydidir: basligi, durumu, notu ve "bu sahne baslarken oyunun hali" (bayrak, deger, esya,
// gorev adimi, oyuncunun yeri). Onizleme sahneyi bu halle baslatir (EdBoardApply, editor_model.c Start'i ed_play_ready ile).
// Dosya data/board.mag (ekip notlari gibi: oyun okumaz, pakete girmez, git ile ekibe gider). Satirlar sirayla:
//   chapter|kimlik|baslik|not
//   scene|kimlik|baslik|durum|@room|@dialogue|@cinema|@quest|not        (ustundeki bolumun sahnesi)
//   start|flag|value|item|quest|ad|sayi, at|x|y                         (ustundeki sahnenin baslangici)
// Her islem dosyayi yeniden yazar: tek geri alma adimi. Ad degisen icerigin basvurusu EdRenameAsset ile tasinir.
enum { ED_BOARD_CHAPTERS = 64, ED_BOARD_SCENES = 400, ED_BOARD_STARTS = 40, ED_BOARD_NOTE = 600 };
enum { ED_BREF_ROOM, ED_BREF_TALK, ED_BREF_CINEMA, ED_BREF_QUEST, ED_BREFS };
enum { ED_BST_FLAG, ED_BST_VALUE, ED_BST_ITEM, ED_BST_QUEST, ED_BSTS };
static const MagContentType ed_board_types[ED_BREFS] = {MAG_CONTENT_ROOM, MAG_CONTENT_DIALOGUE, MAG_CONTENT_CINEMA, MAG_CONTENT_QUEST};
static const char* const ed_board_ref_names[ED_BREFS] = {"Oda", "Konuşma", "Sinematik", "Görev"};
static const char* ed_board_start_words[ED_BSTS] = {"flag", "value", "item", "quest"};
static const char* const ed_board_start_names[ED_BSTS] = {"Bayrak", "Değer", "Eşya", "Görev"};
typedef struct {
    int kind, n; // gorev: n = bulundugu adim (0: yeni basladi), -1: bitti
    char name[72]; // bayrak/deger adi, item.x, quest.x
} EdBoardStart;
typedef struct {
    char id[16], title[96], note[ED_BOARD_NOTE];
} EdBoardChapter;
typedef struct {
    char id[16], title[96], note[ED_BOARD_NOTE], ref[ED_BREFS][80];
    int chapter, status, starts, x, y;
    bool at; // oyuncunun yeri verildi
    EdBoardStart start[ED_BOARD_STARTS];
} EdBoardScene;
static struct {
    int chapters, scenes;
    EdBoardChapter chapter[ED_BOARD_CHAPTERS];
    EdBoardScene scene[ED_BOARD_SCENES]; // bolum sirasina gore ardisik
    unsigned revision;
    bool ready;
    wchar_t manifest[MAX_PATH];
} ed_board;

// "dialogue.eski_dost" -> "Eski dost"
static void EdStoryShortTitle(const char* id, char* out, size_t cap) {
    const char* dot = strchr(id, '.');
    strncpy_s(out, cap, dot && dot[1] ? dot + 1 : id, _TRUNCATE);
    for (char* p = out; *p; ++p)
        if (*p == '_') *p = ' ';
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 32);
}
// Tek satira iner; sigmazsa harf ortasindan kesilmez.
static void EdStoryOneLine(const char* text, char* out, size_t cap) {
    size_t n = 0;
    for (; *text && n + 1 < cap; ++text) out[n++] = *text == '\n' || *text == '\r' || *text == '\t' ? ' ' : *text;
    if (*text)
        while (n && ((unsigned char)*text & 0xC0) == 0x80) --n, --text;
    out[n] = 0;
}
static bool EdBoardPath(wchar_t* path) { return MagEditorAssetPath("board.mag", path, 1024); }
static void EdBoardEscape(const char* s, char* out, size_t cap) { // satir sonu \n, dikey cizgi / olur
    size_t n = 0;
    for (; *s && n + 3 < cap; ++s) {
        if (*s == '\r') continue;
        if (*s == '\n') out[n++] = '\\', out[n++] = 'n';
        else out[n++] = *s == '|' ? '/' : *s;
    }
    out[n] = 0;
}
static void EdBoardUnescape(const char* s, char* out, size_t cap) {
    size_t n = 0;
    for (; *s && n + 1 < cap; ++s) {
        if (s[0] == '\\' && s[1] == 'n') out[n++] = '\n', ++s;
        else out[n++] = *s;
    }
    out[n] = 0;
}
static void EdBoardLoad(void) {
    if (ed_board.ready && ed_board.revision == ed_revision && !wcsncmp(ed_board.manifest, ed_manifest_path, MAX_PATH - 1)) return;
    ed_board.ready = true, ed_board.revision = ed_revision;
    wcsncpy_s(ed_board.manifest, MAX_PATH, ed_manifest_path, _TRUNCATE);
    ed_board.chapters = ed_board.scenes = 0;
    wchar_t path[1024];
    char* text = malloc(ED_TEXT_BYTES * 2);
    if (!text) return;
    if (EdBoardPath(path) && EdRead(path, text, ED_TEXT_BYTES * 2))
        for (char* p = text; p;) {
            char* end = strchr(p, '\n');
            if (end) *end = 0;
            char* f[10] = {0};
            int k = p[0] && p[0] != '#' ? EdDlgFields(p, f, 10) : 0;
            p = end ? end + 1 : NULL;
            if (k < 3) continue;
            if (!strcmp(f[0], "chapter") && k >= 4 && ed_board.chapters < ED_BOARD_CHAPTERS) {
                EdBoardChapter* c = &ed_board.chapter[ed_board.chapters++];
                memset(c, 0, sizeof(*c));
                strncpy_s(c->id, sizeof(c->id), f[1], _TRUNCATE);
                strncpy_s(c->title, sizeof(c->title), f[2], _TRUNCATE);
                EdBoardUnescape(f[3], c->note, sizeof(c->note));
            } else if (!strcmp(f[0], "scene") && k >= 9 && ed_board.chapters && ed_board.scenes < ED_BOARD_SCENES) {
                EdBoardScene* s = &ed_board.scene[ed_board.scenes++];
                memset(s, 0, sizeof(*s));
                s->chapter = ed_board.chapters - 1;
                strncpy_s(s->id, sizeof(s->id), f[1], _TRUNCATE);
                strncpy_s(s->title, sizeof(s->title), f[2], _TRUNCATE);
                s->status = atoi(f[3]);
                if (s->status < 0 || s->status > 3) s->status = 0;
                for (int r = 0; r < ED_BREFS; ++r) strncpy_s(s->ref[r], sizeof(s->ref[r]), f[4 + r], _TRUNCATE);
                EdBoardUnescape(f[8], s->note, sizeof(s->note));
            } else if (ed_board.scenes && !strcmp(f[0], "at")) {
                EdBoardScene* s = &ed_board.scene[ed_board.scenes - 1];
                s->at = true, s->x = atoi(f[1]), s->y = atoi(f[2]);
            } else if (ed_board.scenes && !strcmp(f[0], "start") && k >= 4) {
                EdBoardScene* s = &ed_board.scene[ed_board.scenes - 1];
                int kind = EdDlgIndex(f[1], ed_board_start_words, ED_BSTS);
                if (kind < 0 || s->starts == ED_BOARD_STARTS) continue;
                EdBoardStart* w = &s->start[s->starts++];
                w->kind = kind, w->n = atoi(f[3]);
                strncpy_s(w->name, sizeof(w->name), f[2], _TRUNCATE);
            }
        }
    free(text);
}
static bool EdBoardStore(void) {
    const size_t cap = ED_TEXT_BYTES * 2;
    char* out = malloc(cap);
    if (!out) return EdFail("Bellek yetmedi.");
    size_t at = 0;
    bool ok = AseAppend(out, cap, &at, "# MAG hikaye panosu: bolumler ve sahneler (oyun okumaz)\n");
    char title[200], note[ED_BOARD_NOTE * 2];
    for (int c = 0; c < ed_board.chapters && ok; ++c) {
        const EdBoardChapter* h = &ed_board.chapter[c];
        EdBoardEscape(h->title, title, sizeof(title));
        EdBoardEscape(h->note, note, sizeof(note));
        ok = AseAppend(out, cap, &at, "chapter|%s|%s|%s\n", h->id, title, note);
        for (int i = 0; i < ed_board.scenes && ok; ++i) {
            const EdBoardScene* s = &ed_board.scene[i];
            if (s->chapter != c) continue;
            EdBoardEscape(s->title, title, sizeof(title));
            EdBoardEscape(s->note, note, sizeof(note));
            ok = AseAppend(out, cap, &at, "scene|%s|%s|%d|%s|%s|%s|%s|%s\n", s->id, title, s->status, s->ref[0], s->ref[1], s->ref[2], s->ref[3], note);
            if (ok && s->at) ok = AseAppend(out, cap, &at, "at|%d|%d\n", s->x, s->y);
            for (int k = 0; k < s->starts && ok; ++k)
                ok = AseAppend(out, cap, &at, "start|%s|%s|%d\n", ed_board_start_words[s->start[k].kind], s->start[k].name, s->start[k].n);
        }
    }
    wchar_t path[1024];
    if (!ok) (void)EdFail("Hikâye panosu çok büyük (en çok 512 KB).");
    else ok = (EdBoardPath(path) && EdWriteText(path, out)) || EdFail("Pano yazılamadı: proje açık değil ya da dosya kilitli.");
    free(out);
    ed_board.ready = false; // siralar dosyadan: bolum sirasina gore ardisik
    EdBoardLoad();
    return ok;
}
static void EdBoardId(char prefix, char* out, size_t cap) {
    for (int k = 1; k < 100000; ++k) {
        snprintf(out, cap, "%c%d", prefix, k);
        bool used = false;
        for (int i = 0; i < ed_board.chapters && !used; ++i) used = !strcmp(ed_board.chapter[i].id, out);
        for (int i = 0; i < ed_board.scenes && !used; ++i) used = !strcmp(ed_board.scene[i].id, out);
        if (!used) return;
    }
}
static int EdBoardFind(const char* id) {
    EdBoardLoad();
    for (int i = 0; i < ed_board.scenes; ++i)
        if (!strcmp(ed_board.scene[i].id, id)) return i;
    return -1;
}
static int EdBoardChapterFind(const char* id) {
    EdBoardLoad();
    for (int i = 0; i < ed_board.chapters; ++i)
        if (!strcmp(ed_board.chapter[i].id, id)) return i;
    return -1;
}
static int EdBoardChapterSize(int chapter) {
    int n = 0;
    for (int i = 0; i < ed_board.scenes; ++i) n += ed_board.scene[i].chapter == chapter;
    return n;
}

// --- Bolum islemleri -----------------------------------------------------------------------------------------------------
static int EdBoardChapterAdd(const char* title) {
    EdBoardLoad();
    if (ed_board.chapters == ED_BOARD_CHAPTERS) return EdFail("En çok 64 bölüm."), -1;
    EdBoardChapter* c = &ed_board.chapter[ed_board.chapters];
    memset(c, 0, sizeof(*c));
    EdBoardId('b', c->id, sizeof(c->id));
    if (title && *title) strncpy_s(c->title, sizeof(c->title), title, _TRUNCATE);
    else snprintf(c->title, sizeof(c->title), "Bölüm %d", ed_board.chapters + 1);
    int at = ed_board.chapters++;
    return EdBoardStore() ? at : -1;
}
static bool EdBoardChapterSet(int c, const char* title, const char* note) {
    EdBoardLoad();
    if (c < 0 || c >= ed_board.chapters) return EdFail("Bölüm yok.");
    if (title) {
        if (!*title) return EdFail("Bölümün başlığı boş olamaz.");
        strncpy_s(ed_board.chapter[c].title, sizeof(ed_board.chapter[c].title), title, _TRUNCATE);
    }
    if (note) strncpy_s(ed_board.chapter[c].note, sizeof(ed_board.chapter[c].note), note, _TRUNCATE);
    return EdBoardStore();
}
static bool EdBoardChapterDelete(int c) { // sahneleriyle birlikte; oda, konusma ve sinematikler projede kalir
    EdBoardLoad();
    if (c < 0 || c >= ed_board.chapters) return EdFail("Bölüm yok.");
    int n = 0;
    for (int i = 0; i < ed_board.scenes; ++i) {
        if (ed_board.scene[i].chapter == c) continue;
        if (n != i) ed_board.scene[n] = ed_board.scene[i];
        if (ed_board.scene[n].chapter > c) --ed_board.scene[n].chapter;
        ++n;
    }
    ed_board.scenes = n;
    memmove(&ed_board.chapter[c], &ed_board.chapter[c + 1], (size_t)(ed_board.chapters - c - 1) * sizeof(ed_board.chapter[0]));
    --ed_board.chapters;
    return EdBoardStore();
}
static int EdBoardChapterMove(int c, int delta) {
    EdBoardLoad();
    int to = c + delta;
    if (c < 0 || c >= ed_board.chapters || to < 0 || to >= ed_board.chapters) return -1;
    EdBoardChapter t = ed_board.chapter[c];
    ed_board.chapter[c] = ed_board.chapter[to];
    ed_board.chapter[to] = t;
    for (int i = 0; i < ed_board.scenes; ++i)
        ed_board.scene[i].chapter = ed_board.scene[i].chapter == c ? to : ed_board.scene[i].chapter == to ? c : ed_board.scene[i].chapter;
    return EdBoardStore() ? to : -1;
}

// --- Sahne islemleri -----------------------------------------------------------------------------------------------------
// Sahneyi dizide 'before' sahnesinin onune koyar (before < 0: bolumun sonuna). Donus: kimlikten yeni sirasi.
static int EdBoardPut(const EdBoardScene* s, int before) {
    if (ed_board.scenes == ED_BOARD_SCENES) return EdFail("En çok 400 sahne."), -1;
    int at = before >= 0 && before < ed_board.scenes ? before : ed_board.scenes;
    memmove(&ed_board.scene[at + 1], &ed_board.scene[at], (size_t)(ed_board.scenes - at) * sizeof(*s));
    ed_board.scene[at] = *s;
    ++ed_board.scenes;
    return at;
}
static int EdBoardSceneAdd(int chapter, int after, const char* title) { // after: bu sahneden sonra (< 0: bolumun sonu)
    EdBoardLoad();
    if (chapter < 0 || chapter >= ed_board.chapters) return EdFail("Önce bir bölüm ekle."), -1;
    static EdBoardScene s;
    memset(&s, 0, sizeof(s));
    EdBoardId('s', s.id, sizeof(s.id));
    s.chapter = chapter, s.status = 1;
    if (title && *title) strncpy_s(s.title, sizeof(s.title), title, _TRUNCATE);
    else snprintf(s.title, sizeof(s.title), "Sahne %d", EdBoardChapterSize(chapter) + 1);
    char id[16];
    strcpy_s(id, sizeof(id), s.id);
    if (EdBoardPut(&s, after >= 0 && after + 1 < ed_board.scenes ? after + 1 : -1) < 0 || !EdBoardStore()) return -1;
    return EdBoardFind(id);
}
static bool EdBoardSceneDelete(int i) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return EdFail("Sahne yok.");
    memmove(&ed_board.scene[i], &ed_board.scene[i + 1], (size_t)(ed_board.scenes - i - 1) * sizeof(ed_board.scene[0]));
    --ed_board.scenes;
    return EdBoardStore();
}
static int EdBoardSceneCopy(int i) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return -1;
    static EdBoardScene s;
    s = ed_board.scene[i];
    EdBoardId('s', s.id, sizeof(s.id));
    if (strlen(s.title) + 9 < sizeof(s.title)) strcat_s(s.title, sizeof(s.title), " (kopya)");
    char id[16];
    strcpy_s(id, sizeof(id), s.id);
    if (EdBoardPut(&s, i + 1) < 0 || !EdBoardStore()) return -1;
    return EdBoardFind(id);
}
// Sahneyi baska bolume/siraya tasir: before o bolumdeki bir sahne (onune) ya da -1 (sonuna).
static int EdBoardSceneMove(int i, int chapter, int before) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes || chapter < 0 || chapter >= ed_board.chapters) return -1;
    if (before == i) return i;
    static EdBoardScene s;
    s = ed_board.scene[i];
    s.chapter = chapter;
    char id[16];
    strcpy_s(id, sizeof(id), s.id);
    memmove(&ed_board.scene[i], &ed_board.scene[i + 1], (size_t)(ed_board.scenes - i - 1) * sizeof(s));
    --ed_board.scenes;
    if (before > i) --before;
    if (EdBoardPut(&s, before) < 0 || !EdBoardStore()) return -1;
    return EdBoardFind(id);
}
static bool EdBoardSceneSet(int i, const char* title, const char* note, int status) { // NULL / -1: degismez
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return EdFail("Sahne yok.");
    EdBoardScene* s = &ed_board.scene[i];
    if (title) {
        if (!*title) return EdFail("Sahnenin başlığı boş olamaz.");
        strncpy_s(s->title, sizeof(s->title), title, _TRUNCATE);
    }
    if (note) strncpy_s(s->note, sizeof(s->note), note, _TRUNCATE);
    if (status >= 0 && status < 4) s->status = status;
    return EdBoardStore();
}
static int EdBoardAsset(int i, int ref) { // sahnenin bagli icerigi; yoksa ya da silindiyse -1
    if (i < 0 || i >= ed_board.scenes || !ed_board.scene[i].ref[ref][0]) return -1;
    int a = EdFindAsset(ed_board.scene[i].ref[ref]);
    return a >= 0 && ed.project.entries[a].type == ed_board_types[ref] ? a : -1;
}
static bool EdBoardLink(int i, int ref, int asset) { // asset < 0: bagi kaldirir
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes || ref < 0 || ref >= ED_BREFS) return EdFail("Sahne yok.");
    EdBoardScene* s = &ed_board.scene[i];
    if (asset < 0) s->ref[ref][0] = 0;
    else if (asset >= ed.project.count || ed.project.entries[asset].type != ed_board_types[ref]) return EdFail("Bu tür buraya bağlanmaz.");
    else snprintf(s->ref[ref], sizeof(s->ref[ref]), "@%s", ed.project.entries[asset].id);
    if (ref == ED_BREF_ROOM) s->at = false; // yer baska odanindi
    return EdBoardStore();
}
// Sahnenin adindan yeni oda/konusma/sinematik/gorev kurar ve baglar. Donus: varlik ya da -1.
static int EdBoardCreate(int i, int ref) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes || ref < 0 || ref >= ED_BREFS) return EdFail("Sahne yok."), -1;
    char base[48], name[48], title[96], id[16];
    strcpy_s(title, sizeof(title), ed_board.scene[i].title);
    strcpy_s(id, sizeof(id), ed_board.scene[i].id);
    if (!EdNameFromText(title, base, sizeof(base))) strcpy_s(base, sizeof(base), "sahne");
    for (int k = 1; k < 1000; ++k) {
        char at[80];
        if (k == 1) strcpy_s(name, sizeof(name), base);
        else snprintf(name, sizeof(name), "%.36s_%d", base, k);
        snprintf(at, sizeof(at), "@%s.%s", mag_content_types[ed_board_types[ref]], name);
        if (EdFindAsset(at) < 0) break;
    }
    int a = ref == ED_BREF_TALK ? EdStoryNewDialogue(name) : ref == ED_BREF_CINEMA ? EdNewCinema(name, ED_CINE_OPENING)
            : ref == ED_BREF_QUEST ? EdNewQuest(name, title, 1) : EdCreateNamed(MAG_CONTENT_ROOM, name);
    if (a < 0) return -1;
    char made[80];
    snprintf(made, sizeof(made), "@%s", ed.project.entries[a].id);
    if (!EdBoardLink(EdBoardFind(id), ref, a)) return -1;
    return EdFindAsset(made);
}

// --- Sahnenin baslangic hali -----------------------------------------------------------------------------------------------
static bool EdBoardStartAdd(int i, int kind) { // ilk uygun ad ile
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes || kind < 0 || kind >= ED_BSTS) return EdFail("Sahne yok.");
    EdBoardScene* s = &ed_board.scene[i];
    if (s->starts == ED_BOARD_STARTS) return EdFail("Bir sahnede en çok 40 başlangıç değeri.");
    char name[72] = "";
    const int count = kind == ED_BST_FLAG ? ed.project.flag_count : kind == ED_BST_VALUE ? ed.project.value_count : ed.project.count;
    for (int k = 0; k < count && !name[0]; ++k) { // sahnede henuz olmayan ilk ad
        const char* at = kind == ED_BST_FLAG ? ed.project.flags[k] : kind == ED_BST_VALUE ? ed.project.values[k] : ed.project.entries[k].id;
        if (kind == ED_BST_ITEM && ed.project.entries[k].type != MAG_CONTENT_ITEM) continue;
        if (kind == ED_BST_QUEST && ed.project.entries[k].type != MAG_CONTENT_QUEST) continue;
        bool used = false;
        for (int j = 0; j < s->starts && !used; ++j) used = s->start[j].kind == kind && !strcmp(s->start[j].name, at);
        if (!used) strncpy_s(name, sizeof(name), at, _TRUNCATE);
    }
    if (!name[0]) {
        static const char* const none[ED_BSTS] = {"Projede başka bayrak yok: Değerler sekmesinden ya da diyalogda ekle.", "Projede başka değer yok.",
                                                  "Projede başka eşya yok.", "Projede başka görev yok."};
        return EdFail(none[kind]);
    }
    EdBoardStart* w = &s->start[s->starts++];
    w->kind = kind, w->n = kind != ED_BST_QUEST;
    strcpy_s(w->name, sizeof(w->name), name);
    return EdBoardStore();
}
static bool EdBoardStartSet(int i, int k, const char* name, int n) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes || k < 0 || k >= ed_board.scene[i].starts) return EdFail("Satır yok.");
    EdBoardStart* w = &ed_board.scene[i].start[k];
    if (name && *name) strncpy_s(w->name, sizeof(w->name), name, _TRUNCATE);
    w->n = n;
    return EdBoardStore();
}
static bool EdBoardStartDelete(int i, int k) { // k < 0: hepsi
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return EdFail("Sahne yok.");
    EdBoardScene* s = &ed_board.scene[i];
    if (k < 0) s->starts = 0, s->at = false;
    else if (k < s->starts) {
        memmove(&s->start[k], &s->start[k + 1], (size_t)(s->starts - k - 1) * sizeof(s->start[0]));
        --s->starts;
    }
    return EdBoardStore();
}
static bool EdBoardStartsFrom(int i, int other) { // onceki sahnenin baslangicini kopyalar (oyuncunun yeri haric)
    EdBoardLoad();
    if (i < 0 || other < 0 || i >= ed_board.scenes || other >= ed_board.scenes) return EdFail("Önceki sahne yok.");
    memcpy(ed_board.scene[i].start, ed_board.scene[other].start, sizeof(ed_board.scene[i].start));
    ed_board.scene[i].starts = ed_board.scene[other].starts;
    return EdBoardStore();
}
static int EdBoardItem(const char* id) { // esyanin oyundaki numarasi: dosyadaki kacinci esya
    int k = 0;
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_ITEM) continue;
        if (!strcmp(ed.project.entries[a].id, id)) return k;
        ++k;
    }
    return -1;
}
static int EdBoardQuest(const char* id) {
    static EdQuestRow rows[MN_QUESTS];
    int n = EdQuestRows(rows, MN_QUESTS);
    for (int i = 0; i < n; ++i)
        if (!strcmp(ed.project.entries[rows[i].asset].id, id)) return rows[i].slot;
    return -1;
}
// Calisan onizlemenin su anki halini sahnenin baslangici yapar (sifir olmayan her sey + oyuncunun yeri, sahnenin odasindaysa).
static bool EdBoardCapture(int i, const char* room_file) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return EdFail("Sahne yok.");
    if (!mag_started) return EdFail("Önce önizlemeyi çalıştır: sahnenin başına kadar oyna, sonra al.");
    EdBoardScene* s = &ed_board.scene[i];
    s->starts = 0;
    int left_out = 0;
#define ED_CAPTURE(k, text, value)                                                             \
    do {                                                                                       \
        if (s->starts == ED_BOARD_STARTS) ++left_out;                                          \
        else {                                                                                 \
            EdBoardStart* w = &s->start[s->starts++];                                          \
            w->kind = (k), w->n = (value);                                                     \
            strncpy_s(w->name, sizeof(w->name), (text), _TRUNCATE);                            \
        }                                                                                      \
    } while (0)
    for (int k = 0; k < ed.project.flag_count; ++k) {
        int id = MagGameValueId(ed.project.flags[k]);
        if (id >= 0 && Get(GAME, id) != 0) ED_CAPTURE(ED_BST_FLAG, ed.project.flags[k], 1);
    }
    for (int k = 0; k < ed.project.value_count; ++k) {
        int id = MagGameValueId(ed.project.values[k]), v = id >= 0 ? (int)Get(GAME, id) : 0;
        if (v) ED_CAPTURE(ED_BST_VALUE, ed.project.values[k], v);
    }
    for (int a = 0, k = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type == MAG_CONTENT_QUEST) {
            int slot = EdBoardQuest(ed.project.entries[a].id), status = Quest(slot);
            if (status == 1) ED_CAPTURE(ED_BST_QUEST, ed.project.entries[a].id, QuestStep(slot));
            if (status == 2) ED_CAPTURE(ED_BST_QUEST, ed.project.entries[a].id, -1);
        }
        if (ed.project.entries[a].type != MAG_CONTENT_ITEM) continue;
        int count = ItemCount(k++);
        if (count) ED_CAPTURE(ED_BST_ITEM, ed.project.entries[a].id, count);
    }
#undef ED_CAPTURE
    int room = EdBoardAsset(i, ED_BREF_ROOM);
    if (room < 0 && room_file && *room_file && EdFindAsset(room_file) >= 0) { // sahnenin odasi yoksa bulunulan oda
        room = EdFindAsset(room_file);
        snprintf(s->ref[ED_BREF_ROOM], sizeof(s->ref[0]), "@%s", ed.project.entries[room].id);
    }
    s->at = room >= 0 && room_file && !strcmp(ed.project.entries[room].file, room_file);
    if (s->at) s->x = (int)Get(PLAYER, X), s->y = (int)Get(PLAYER, Y);
    if (!EdBoardStore()) return false;
    return !left_out || EdFail("İlk 40 değer alındı; kalanlar sığmadı.");
}
// Oyunun Start'i calisti, oda daha kurulmadi (editor_model.c ed_play_ready): sahnenin hali uygulanir. Donus: uygulanamayan satir.
static int EdBoardApply(int i) {
    EdBoardLoad();
    if (i < 0 || i >= ed_board.scenes) return 0;
    const EdBoardScene* s = &ed_board.scene[i];
    int bad = 0;
    bool quests = false;
    for (int k = 0; k < s->starts; ++k) quests |= s->start[k].kind == ED_BST_QUEST;
    if (quests && !mag_narrative.enabled) (void)Narrative();
    for (int k = 0; k < s->starts; ++k) {
        const EdBoardStart* w = &s->start[k];
        bool ok = false;
        if (w->kind == ED_BST_FLAG || w->kind == ED_BST_VALUE) {
            int id = MagGameValueId(w->name);
            ok = id >= 0 && Set(GAME, id, (f32)w->n);
        } else if (w->kind == ED_BST_ITEM) {
            int item = EdBoardItem(w->name), have = item >= 0 ? ItemCount(item) : 0;
            ok = item >= 0 && (w->n <= have || AddItem(item, w->n - have));
        } else {
            int slot = EdBoardQuest(w->name);
            ok = slot >= 0 && Quest(slot) >= 0 && (Quest(slot) != 0 || StartQuest(slot));
            if (ok && w->n < 0) { // bitmis gorev: odulu verilmeden (oduller zaten bayrak ve esya olarak yazili)
                mag_narrative.quests[slot].status = 2;
                mag_narrative.quests[slot].step = mag_narrative_def.quests[slot].steps;
            } else if (ok)
                mag_narrative.quests[slot].step = w->n < mag_narrative_def.quests[slot].steps ? w->n : mag_narrative_def.quests[slot].steps;
        }
        bad += !ok;
    }
    return bad;
}
// Kartta ve formda: kirik bag, acilmayan baslangic. Donus: sorun sayisi, ilkinin aciklamasi out'ta.
static int EdBoardProblems(int i, char* out, size_t cap) {
    int n = 0;
    if (cap) out[0] = 0;
    if (i < 0 || i >= ed_board.scenes) return 0;
    const EdBoardScene* s = &ed_board.scene[i];
    for (int r = 0; r < ED_BREFS; ++r)
        if (s->ref[r][0] && EdBoardAsset(i, r) < 0 && !n++) snprintf(out, cap, "%s artık yok: %s", ed_board_ref_names[r], s->ref[r]);
    for (int k = 0; k < s->starts; ++k) {
        const EdBoardStart* w = &s->start[k];
        bool ok = false;
        if (w->kind == ED_BST_FLAG)
            for (int j = 0; j < ed.project.flag_count && !ok; ++j) ok = !strcmp(ed.project.flags[j], w->name);
        else if (w->kind == ED_BST_VALUE)
            for (int j = 0; j < ed.project.value_count && !ok; ++j) ok = !strcmp(ed.project.values[j], w->name);
        else {
            char ref[80];
            snprintf(ref, sizeof(ref), "@%s", w->name);
            ok = EdFindAsset(ref) >= 0;
        }
        if (!ok && !n++) snprintf(out, cap, "Başlangıçta %s yok: %s", ed_board_start_names[w->kind], w->name);
    }
    return n;
}
// Var olan projeden pano: her odanin konusmalari birer sahne; konusmasiz oda tek sahne; odasiz konusma ve sinematikler sona.
static bool EdBoardFromProject(void) {
    EdBoardLoad();
    if (ed_board.chapters) return EdFail("Pano boş değil.");
    if (EdBoardChapterAdd("Bölüm 1") < 0) return false;
    static bool used[MAG_CONTENT_LIMIT];
    static char text[MAG_ROOM_TEXT_BYTES];
    memset(used, 0, sizeof(used));
    for (int pass = 0; pass < 2; ++pass)
        for (int a = 0; a < ed.project.count && ed_board.scenes < ED_BOARD_SCENES; ++a) {
            const MagContentType type = ed.project.entries[a].type;
            if (pass ? used[a] || (type != MAG_CONTENT_DIALOGUE && type != MAG_CONTENT_CINEMA) : type != MAG_CONTENT_ROOM) continue;
            int made = 0;
            if (!pass && EdRoomText(a, text, sizeof(text)))
                for (const char* p = text; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : NULL) {
                    char word[16], name[64], ref[80];
                    if (sscanf_s(p, "%15s %63s %79s", word, (unsigned)sizeof(word), name, (unsigned)sizeof(name), ref, (unsigned)sizeof(ref)) != 3 ||
                        strcmp(word, "talk"))
                        continue;
                    int d = EdFindAsset(ref);
                    if (d < 0 || ed.project.entries[d].type != MAG_CONTENT_DIALOGUE || used[d] || ed_board.scenes == ED_BOARD_SCENES) continue;
                    EdBoardScene* s = &ed_board.scene[ed_board.scenes];
                    memset(s, 0, sizeof(*s));
                    EdBoardId('s', s->id, sizeof(s->id));
                    EdStoryShortTitle(ed.project.entries[d].id, s->title, sizeof(s->title));
                    snprintf(s->ref[ED_BREF_ROOM], sizeof(s->ref[0]), "@%s", ed.project.entries[a].id);
                    snprintf(s->ref[ED_BREF_TALK], sizeof(s->ref[0]), "@%s", ed.project.entries[d].id);
                    ++ed_board.scenes, ++made;
                    used[d] = true;
                }
            if (made || ed_board.scenes == ED_BOARD_SCENES) continue;
            EdBoardScene* s = &ed_board.scene[ed_board.scenes];
            memset(s, 0, sizeof(*s));
            EdBoardId('s', s->id, sizeof(s->id));
            EdStoryShortTitle(ed.project.entries[a].id, s->title, sizeof(s->title));
            snprintf(s->ref[type == MAG_CONTENT_ROOM ? ED_BREF_ROOM : type == MAG_CONTENT_CINEMA ? ED_BREF_CINEMA : ED_BREF_TALK], sizeof(s->ref[0]),
                     "@%s", ed.project.entries[a].id);
            ++ed_board.scenes;
        }
    return EdBoardStore();
}

// --- Olaydan sonra baska konus (28.2) -----------------------------------------------------------------------------------
// Diyalogun girisine kosul dugumu koyar: olay (bayrak) olduysa yeni satirlardan, yoksa eski girişten. Giris zaten kosul
// dugumuyse yeni olay onun ilk dali olur (son olay once denenir). Donus: yeni konusmanin dugumu ya da -1.
static int EdStoryAfterEvent(const char* flag) {
    if (ed_story_asset < 0 || !flag || !*flag) return EdFail("Önce bir diyalog aç ve olayı seç."), -1;
    const int old = EdDlgNodeAt(&ed_story, ed_story.entry);
    if (old < 0) return EdFail("Diyaloğun girişi yok: önce bir konuşma düğümü ekle."), -1;
    if (ed_story.nodes + 2 > ED_DLG_NODES || ed_story.choices + 1 > ED_DLG_CHOICES) return EdFail("Diyalogda yer kalmadı (256 düğüm, 512 seçenek)."), -1;
    int top = ed_story.node[0].y;
    for (int i = 1; i < ed_story.nodes; ++i) top = ed_story.node[i].y < top ? ed_story.node[i].y : top;
    const int x = ed_story.node[old].x, y = ed_story.node[old].y;
    char old_key[48], say_key[48];
    strcpy_s(old_key, sizeof(old_key), ed_story.node[old].key);
    const int say = EdStoryAddNode(ED_NODE_SAY, x, top - 200);
    if (say < 0) return -1;
    strcpy_s(say_key, sizeof(say_key), ed_story.node[say].key);
    strcpy_s(ed_story.node[say].text, sizeof(ed_story.node[say].text), "Olaydan sonraki ilk söz.");
    strcpy_s(ed_story.node[say].who, sizeof(ed_story.node[say].who), ed_story.node[old].who);
    int branch = old;
    const EdDlgNode* k = &ed_story.node[old];
    const bool reuse = !k->text[0] && !k->effects && !k->best && EdStoryChoiceCount(&ed_story, old);
    EdDlgChoice made;
    memset(&made, 0, sizeof(made));
    if (!reuse) {
        EdDlgNode* b = &ed_story.node[ed_story.nodes];
        memset(b, 0, sizeof(*b));
        EdStoryKey('n', b->key);
        strcpy_s(b->type, sizeof(b->type), ed_node_types[ED_NODE_BRANCH]);
        strcpy_s(b->next, sizeof(b->next), old_key);
        b->x = x - 320, b->y = y;
        branch = ed_story.nodes++;
        strcpy_s(ed_story.entry, sizeof(ed_story.entry), b->key);
    }
    EdStoryKey('c', made.key);
    strcpy_s(made.node, sizeof(made.node), ed_story.node[branch].key);
    strcpy_s(made.next, sizeof(made.next), say_key);
    strcpy_s(made.rule[0].kind, sizeof(made.rule[0].kind), "flag"), strcpy_s(made.rule[0].id, sizeof(made.rule[0].id), flag);
    strcpy_s(made.rule[0].op, sizeof(made.rule[0].op), "eq"), strcpy_s(made.rule[0].value, sizeof(made.rule[0].value), "1");
    made.rules = 1;
    int at = ed_story.choices;
    for (int j = 0; j < ed_story.choices && at == ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].node, made.node)) at = j; // dugumun ilk dali
    memmove(&ed_story.choice[at + 1], &ed_story.choice[at], (size_t)(ed_story.choices - at) * sizeof(made));
    ed_story.choice[at] = made;
    ++ed_story.choices;
    if (!EdStoryStore()) return -1;
    return EdDlgNodeAt(&ed_story, say_key);
}

// --- Sinematige aktar (28.2) -----------------------------------------------------------------------------------------------
// Okuma suresi: 0,9 sn + harf basina 55 ms (1,6 .. 9 sn).
static int EdStoryReadTime(const char* text) {
    int letters = 0;
    for (const char* p = text; *p; ++p) letters += ((unsigned char)*p & 0xC0) != 0x80;
    int ms = 900 + letters * 55;
    ms = ms < 1600 ? 1600 : ms > 9000 ? 9000 : ms;
    return ms / 100 * 100;
}
// Secili konusma dugumleri (list; konusma sirasiyla: kimsenin gitmedigi dugumden 'sonra' zinciriyle, kalanlar tuvaldeki yere
// gore) sinematigin sonuna alt yazi olarak eklenir. Uzun metin cumle sonunda bolunur. cinema < 0: yeni sahne kurulur.
// Donus: eklenen alt yazi sayisi, *made: sinematigin sirasi. Diyalog degismez.
static int EdStoryToCinema(const int* list, int count, int cinema, const char* name, int* made) {
    static int order[ED_DLG_NODES];
    static bool in[ED_DLG_NODES], done[ED_DLG_NODES];
    memset(in, 0, sizeof(in)), memset(done, 0, sizeof(done));
    int n = 0, left = 0;
    for (int i = 0; i < count; ++i)
        if (list[i] >= 0 && list[i] < ed_story.nodes && ed_story.node[list[i]].text[0] && !in[list[i]]) in[list[i]] = true, ++left;
    if (!left) return EdFail("Konuşan bir satır seç (metni olan düğümler aktarılır)."), 0;
    while (n < left) {
        int first = -1;
        for (int pass = 0; pass < 2 && first < 0; ++pass)
            for (int i = 0; i < ed_story.nodes; ++i) {
                if (!in[i] || done[i]) continue;
                bool target = false;
                for (int k = 0; k < ed_story.nodes && !target && !pass; ++k) target = in[k] && !done[k] && k != i && !strcmp(ed_story.node[k].next, ed_story.node[i].key);
                const EdDlgNode* a = &ed_story.node[i];
                if (!target && (first < 0 || a->x < ed_story.node[first].x || (a->x == ed_story.node[first].x && a->y < ed_story.node[first].y))) first = i;
            }
        for (int i = first; i >= 0 && in[i] && !done[i]; i = EdDlgNodeAt(&ed_story, ed_story.node[i].next)) done[i] = true, order[n++] = i;
    }
    char ref[80];
    if (cinema < 0) {
        cinema = EdNewCinema(name, 0);
        if (cinema < 0) return 0;
    }
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[cinema].id);
    if (!EdCineOpen(cinema)) return EdFail(ed_cine.def.error[0] ? ed_cine.def.error : "Sinematik açılamadı."), 0;
    MagCinemaDef* d = &ed_cine.def;
    int t = 0, added = 0;
    for (int i = 0; i < d->cue_count; ++i)
        if (d->cues[i].kind == MAG_CC_SAY && d->cues[i].t + d->cues[i].ms > t) t = d->cues[i].t + d->cues[i].ms;
    t = t ? t + 300 : 500;
    for (int k = 0; k < n; ++k) {
        const EdDlgNode* node = &ed_story.node[order[k]];
        const char* who = node->who[0] ? node->who : ed_story.speaker;
        const char* start = node->text; // alt yazida portre yok: bastaki duygu etiketi tasinmaz
        while (!strncmp(start, "{mood ", 6) && strchr(start, '}'))
            for (start = strchr(start, '}') + 1; *start == ' ';) ++start;
        for (const char* p = start; *p;) {
            size_t len = strlen(p), cut = len;
            if (len > 240) { // cumle sonu, yoksa bosluk, yoksa harf siniri
                cut = 0;
                for (size_t i = 40; i < 240; ++i)
                    if ((p[i] == '.' || p[i] == '!' || p[i] == '?' || p[i] == '\n') && (p[i + 1] == ' ' || p[i + 1] == '\n' || p[i] == '\n')) cut = i + 1;
                for (size_t i = 239; i > 40 && !cut; --i)
                    if (p[i] == ' ') cut = i;
                if (!cut)
                    for (cut = 240; cut && ((unsigned char)p[cut] & 0xC0) == 0x80;) --cut;
            }
            if (d->cue_count == MAG_CINE_CUES || t + 1600 > MAG_CINE_MAX_MS) {
                (void)EdFail("Sinematik doldu: ilk satırlar aktarıldı.");
                k = n;
                break;
            }
            MagCineCue* c = &d->cues[d->cue_count];
            memset(c, 0, sizeof(*c));
            c->kind = MAG_CC_SAY, c->t = t;
            EdCineName("s", true, c->id);
            strncpy_s(c->ref, sizeof(c->ref), who[0] ? who : "-", _TRUNCATE);
            snprintf(c->text, sizeof(c->text), "%.*s", (int)cut, p);
            c->ms = EdStoryReadTime(c->text);
            t += c->ms + 300;
            ++d->cue_count, ++added;
            p += cut;
            while (*p == ' ' || *p == '\n' || *p == '\r') ++p;
        }
    }
    if (d->length < t + 500) d->length = t + 500 > MAG_CINE_MAX_MS ? MAG_CINE_MAX_MS : t + 500;
    (void)EdCineCueSort(-1);
    if (!EdCineStore()) return 0;
    if (made) *made = EdFindAsset(ref);
    return added;
}
