// Oteki yuz odalari (Eksikler 16; motor room_text.c): dosyada 'mirror_of @room.x [scene]' ve yalniz farklar yazar. Editor
// odayi acilmis haliyle acar ve duzenler; kaydederken temel odanin aynadaki haliyle karsilastirir, yalniz farklari yazar.
// Odayi okuyan herkes EdRoomRead, yazan herkes EdRoomStore kullanir (olagan odada dosyanin kendisidir).

static bool EdWriteText(const wchar_t* path, const char* text); // editor_links.c
static bool EdNameRecord(const char* word); // editor_structure.c
static bool EdNameSlot(char* const* w, int k);
static int EdOtherSideOf(int room);
static int EdRegisterContent(MagContentType type, const char* id, const char* file, const char* body, const wchar_t* copy_from);
enum { ED_DIFF_LINES = 8192 };
typedef struct {
    int count;
    char* at[ED_DIFF_LINES]; // tek bosluklu satir
    u32 hash[ED_DIFF_LINES];
    bool used[ED_DIFF_LINES];
    size_t bytes;
    char text[ED_TEXT_BYTES];
} EdLineSet;
// Satirlari tek bicime getirir (bosluk, renk harfleri); yorum ve baslik satirlari atlanir.
static bool EdLinesOf(const char* text, EdLineSet* set) {
    static char line[2048], flat[2048];
    char* w[MAG_FLIP_WORDS];
    set->count = 0;
    set->bytes = 0;
    for (const char *p = text, *next; *p; p = next) {
        next = MagRoomLine(p, line, sizeof(line));
        if (!strncmp(line, "title ", 6)) {
            size_t len = strlen(line);
            while (len && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) line[--len] = 0;
            strcpy_s(flat, sizeof(flat), line);
        } else {
            const int n = MagRoomWords(line, w, MAG_FLIP_WORDS);
            if (!n || !strcmp(w[0], "MAG_LAYOUT") || !strcmp(w[0], "mirror_of")) continue;
            if ((!strcmp(w[0], "room") && n > 3) || (!strcmp(w[0], "prop") && n > 6))
                for (char* c = w[w[0][0] == 'r' ? 3 : 6]; *c; ++c) *c = (char)toupper((unsigned char)*c);
            MagRoomJoin(w, n, flat, sizeof(flat));
        }
        const size_t len = strlen(flat) + 1;
        if (set->count == ED_DIFF_LINES || set->bytes + len > sizeof(set->text)) return false;
        memcpy(set->text + set->bytes, flat, len);
        set->at[set->count] = set->text + set->bytes;
        set->hash[set->count] = MagTextHash(flat);
        set->used[set->count++] = false;
        set->bytes += len;
    }
    return true;
}
// a'daki her satirin b'deki esini isaretler (used). Donus: esi olmayan satir sayisi (iki tarafta).
static int EdLinesMatch(EdLineSet* a, EdLineSet* b) {
    int alone = 0;
    for (int i = 0; i < b->count; ++i) b->used[i] = false;
    for (int i = 0; i < a->count; ++i) {
        a->used[i] = false;
        for (int k = 0; k < b->count && !a->used[i]; ++k)
            if (!b->used[k] && a->hash[i] == b->hash[k] && !strcmp(a->at[i], b->at[k])) a->used[i] = b->used[k] = true;
        alone += !a->used[i];
    }
    for (int i = 0; i < b->count; ++i) alone += !b->used[i];
    return alone;
}
static void EdLinesLast(EdLineSet* set) { // ayni kimlikli satirlardan yalniz sonuncusu kalir
    char key[512], other[512];
    int n = 0;
    for (int i = 0; i < set->count; ++i) {
        bool later = false;
        MagRoomKey(set->at[i], key, sizeof(key));
        for (int k = i + 1; k < set->count && !later && strcmp(key, set->at[i]); ++k) {
            MagRoomKey(set->at[k], other, sizeof(other));
            later = !strcmp(key, other);
        }
        if (!later) set->at[n] = set->at[i], set->hash[n++] = set->hash[i];
    }
    set->count = n;
}
static void EdRoomFresh(void) { // temel odalarin diskteki hali (oturum onbellegi degil); oteki yuz tablosu surum basina bir kez
    mag_room_disk = ed_revision + 1;
}
// Odanin acilmis metni (diskteki hali).
static bool EdRoomUnfoldText(char* text, size_t cap) {
    char id[96];
    if (!MagRoomMirrorOf(text, id, sizeof(id), NULL)) return true;
    const u32 before = mag_room_disk;
    EdRoomFresh();
    const bool ok = MagRoomUnfold(text, cap);
    mag_room_disk = before;
    return ok;
}
static bool EdRoomRead(int room, char* text, size_t cap) {
    wchar_t path[1024];
    return room >= 0 && room < ed.project.count && MagEditorAssetPath(ed.project.entries[room].file, path, 1024) &&
           EdRead(path, text, cap) && (ed.project.entries[room].type != MAG_CONTENT_ROOM || EdRoomUnfoldText(text, cap));
}
// Oda oteki yuz mu: temelinin kimligi (yoksa false).
static bool EdRoomMirror(int room, char* base, size_t cap, bool* scene) {
    wchar_t path[1024];
    char* text = malloc(ED_TEXT_BYTES);
    const bool ok = text && room >= 0 && room < ed.project.count && ed.project.entries[room].type == MAG_CONTENT_ROOM &&
                    MagEditorAssetPath(ed.project.entries[room].file, path, 1024) && EdRead(path, text, ED_TEXT_BYTES) &&
                    MagRoomMirrorOf(text, base, cap, scene);
    free(text);
    return ok;
}
// Acilmis metinden (full) yalniz farklari yazar. compact: hic gelmeyen ad tek 'without ad' satiri olur.
static bool EdRoomDiffPass(const char* base, bool scene, EdLineSet* made, EdLineSet* mine, const char* full, bool compact, char* out,
                           size_t cap) {
    size_t at = (size_t)sprintf_s(out, cap, "MAG_LAYOUT 1\nmirror_of @%s%s\n", base, scene ? " scene" : "");
    static char dropped[256][48];
    char key[512], other[512], second[48];
    int drops = 0;
#define ED_DIFF_PUT(...)                                                  \
    do {                                                                  \
        const int put_n = snprintf(out + at, cap - at, __VA_ARGS__);      \
        if (put_n < 0 || (size_t)put_n >= cap - at) return false;         \
        at += (size_t)put_n;                                              \
    } while (0)
    (void)EdLinesMatch(made, mine);
    for (int i = 0; i < made->count; ++i) {
        if (made->used[i]) continue;
        bool replaced = false;
        MagRoomKey(made->at[i], key, sizeof(key));
        for (int k = 0; k < mine->count && !replaced; ++k) {
            if (mine->used[k]) continue;
            MagRoomKey(mine->at[k], other, sizeof(other));
            replaced = !strcmp(key, other);
        }
        if (replaced) continue;
        second[0] = 0;
        if (compact && sscanf_s(made->at[i], "%*s %47s", second, (unsigned)sizeof(second)) == 1 && MagLayoutName(second) &&
            strcmp(second, "player")) {
            bool alive = false, known = false;
            for (int k = 0; k < mine->count && !alive; ++k) {
                char word[48] = "";
                alive = sscanf_s(mine->at[k], "%*s %47s", word, (unsigned)sizeof(word)) == 1 && !strcmp(word, second);
            }
            for (int k = 0; k < made->count && !known; ++k) { // gercekten nesne, alan ya da yaratik adi
                char kind[16] = "", word[48] = "";
                known = sscanf_s(made->at[k], "%15s %47s", kind, (unsigned)sizeof(kind), word, (unsigned)sizeof(word)) == 2 &&
                        !strcmp(word, second) && MagFlipWord(kind, " prop area spawn ");
            }
            if (!alive && known) {
                bool done = false;
                for (int k = 0; k < drops; ++k) done |= !strcmp(dropped[k], second);
                if (!done && drops < 256) {
                    strcpy_s(dropped[drops++], sizeof(dropped[0]), second);
                    ED_DIFF_PUT("without %s\n", second);
                    done = true;
                }
                if (done) continue;
            }
        }
        ED_DIFF_PUT("without %s\n", compact ? key : made->at[i]); // kimlik yeter: temelde degeri degisse de dusmeye devam eder
    }
    for (int k = 0; k < mine->count; ++k)
        if (!mine->used[k]) ED_DIFF_PUT("%s\n", mine->at[k]);
    for (const char* p = full; *p;) { // yorumlar kalir
        const char* end = strchr(p, '\n');
        const size_t len = end ? (size_t)(end - p) : strlen(p);
        if (*p == '#') ED_DIFF_PUT("%.*s\n", (int)len, p);
        p += len + (end ? 1 : 0);
    }
#undef ED_DIFF_PUT
    return true;
}
static bool EdRoomDiff(const char* base, bool scene, const char* full, char* out, size_t cap) {
    static EdLineSet made, mine, back;
    char* text = malloc(ED_TEXT_BYTES);
    if (!text) return EdFail("Bellek yetmedi.");
    char other[96];
    sprintf_s(text, ED_TEXT_BYTES, "MAG_LAYOUT 1\nmirror_of @%s%s\n", base, scene ? " scene" : "");
    bool ok = EdRoomUnfoldText(text, ED_TEXT_BYTES) && !MagRoomMirrorOf(text, other, sizeof(other), NULL);
    if (!ok) {
        free(text);
        return EdFail("Öteki yüzün asıl odası bulunamadı ya da okunamadı; değişiklik kaydedilmedi.");
    }
    ok = EdLinesOf(text, &made) && EdLinesOf(full, &mine);
    for (int pass = 0; ok && pass < 3; ++pass) { // yazilan farklar acilinca tam bu odayi vermeli
        if (pass == 2) EdLinesLast(&mine); // ayni kayit iki kez yazilmis: motorda da sonuncusu gecerli
        if (!EdRoomDiffPass(base, scene, &made, &mine, full, pass != 1, out, cap)) break;
        strcpy_s(text, ED_TEXT_BYTES, out);
        if (EdRoomUnfoldText(text, ED_TEXT_BYTES) && EdLinesOf(text, &back) && EdLinesMatch(&back, &mine) == 0) {
            free(text);
            return true;
        }
    }
    free(text);
    return EdFail("Öteki yüzün farkları yazılamadı; değişiklik kaydedilmedi.");
}
// Odanin yeni metnini yazar: oteki yuzde yalniz farklar.
static bool EdRoomStore(int room, const char* full) {
    wchar_t path[1024];
    char base[96];
    bool scene = false;
    if (room < 0 || room >= ed.project.count || !MagEditorAssetPath(ed.project.entries[room].file, path, 1024)) return false;
    if (!EdRoomMirror(room, base, sizeof(base), &scene)) return EdWriteText(path, full);
    char* out = malloc(ED_TEXT_BYTES);
    const bool ok = out && EdRoomDiff(base, scene, full, out, ED_TEXT_BYTES) && EdWriteText(path, out);
    free(out);
    return ok;
}

// --- Temel oda degisince --------------------------------------------------------------------------------------------------
// Farklar temeldeki adlara baglanir: ad degisince oteki yuzde de degisir, silinince o ada yazilan farklar da gider.
static bool EdTwinEdit(int base, const char* from, const char* to) { // to NULL: from'un satirlari silinir
    char* text = malloc(ED_TEXT_BYTES);
    char* out = malloc(ED_TEXT_BYTES);
    bool ok = text && out;
    for (int a = 0; ok && a < ed.project.count; ++a) {
        wchar_t path[1024];
        char id[96];
        if (ed.project.entries[a].type != MAG_CONTENT_ROOM || !EdRoomMirror(a, id, sizeof(id), NULL) ||
            strcmp(id, ed.project.entries[base].id) || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) ||
            !EdRead(path, text, ED_TEXT_BYTES))
            continue;
        bool changed = false;
        size_t at = 0;
        static char line[2048];
        char *w[MAG_FLIP_WORDS], flat[2048];
        for (const char *p = text, *next; *p && ok; p = next) {
            next = MagRoomLine(p, line, sizeof(line));
            size_t len = (size_t)(next - p);
            const char* put = p;
            const int n = *p == '#' ? 0 : MagRoomWords(line, w, MAG_FLIP_WORDS);
            const int skip = n && !strcmp(w[0], "without");
            bool hit = false;
            if (n > skip && strcmp(w[skip], "title"))
                for (int k = 1; k < n; ++k)
                    if (!strcmp(w[k], from) && (skip && n == 2 ? k == 1 : k > skip && (EdNameRecord(w[skip]) || MagFlipWord(w[skip], " prop area spawn sprite ")) && EdNameSlot(w + skip, k - skip))) {
                        hit = true;
                        if (to) w[k] = (char*)to;
                    }
            if (hit) {
                changed = true;
                if (!to) continue;
                MagRoomJoin(w, n, flat, sizeof(flat));
                strcat_s(flat, sizeof(flat), "\n");
                put = flat, len = strlen(flat);
            }
            ok = at + len + 1 < ED_TEXT_BYTES;
            if (ok) memcpy(out + at, put, len), at += len;
        }
        out[ok ? at : 0] = 0;
        if (ok && changed) ok = EdWriteText(path, out);
    }
    free(text), free(out);
    return ok || EdFail("Öteki yüzdeki farklar güncellenemedi.");
}
static bool EdTwinRename(const char* from, const char* to) {
    return !ed.loaded || ed.mirror[0] || EdOtherSideOf(ed.asset) < 0 || EdTwinEdit(ed.asset, from, to);
}
static void EdTwinNames(const char* text, char names[][32], int* count, int cap) {
    static char line[2048];
    char* w[MAG_FLIP_WORDS];
    *count = 0;
    for (const char *p = text, *next; *p && *count < cap; p = next) {
        next = MagRoomLine(p, line, sizeof(line));
        if (MagRoomWords(line, w, MAG_FLIP_WORDS) >= 2 && MagFlipWord(w[0], " prop area spawn ") && strlen(w[1]) < 32)
            strcpy_s(names[(*count)++], 32, w[1]);
    }
}
// Temel oda kaydedildi: silinen adlar.
static bool EdTwinHeal(const char* before, const char* after) {
    static char was[MAG_LAYOUT_LIMIT][32], now[MAG_LAYOUT_LIMIT][32];
    int n = 0, m = 0;
    if (ed.mirror[0] || ed.asset < 0 || EdOtherSideOf(ed.asset) < 0) return true;
    EdTwinNames(before, was, &n, MAG_LAYOUT_LIMIT);
    EdTwinNames(after, now, &m, MAG_LAYOUT_LIMIT);
    for (int i = 0; i < n; ++i) {
        bool alive = false;
        for (int k = 0; k < m && !alive; ++k) alive = !strcmp(was[i], now[k]);
        if (!alive && !EdTwinEdit(ed.asset, was[i], NULL)) return false;
    }
    return true;
}

// --- Yarat, bagimsiz yap --------------------------------------------------------------------------------------------------
// Odanin oteki yuzu: temel odanin adina _oteki eklenir. scene: yalniz gorunus (yaratik, konusma, olay, ses gelmez).
static int EdOtherSideOf(int room) { // varsa oteki yuzu, yoksa -1
    char base[96];
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && EdRoomMirror(i, base, sizeof(base), NULL) &&
            !strcmp(base, ed.project.entries[room].id))
            return i;
    return -1;
}
static int EdOtherSideNew(int room, bool scene) {
    char base[96], name[48], id[64], file[96], body[256];
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM) return EdFail("Oda seçin."), -1;
    if (EdRoomMirror(room, base, sizeof(base), NULL)) return EdFail("Bu oda zaten bir öteki yüz; asıl odadan yaratılır."), -1;
    if (EdDirty() && !EdSave()) return -1;
    const char* own = strchr(ed.project.entries[room].id, '.');
    for (int k = 1; k < 100; ++k) { // bos ad
        snprintf(name, sizeof(name), k > 1 ? "%.30s_oteki_%d" : "%.30s_oteki", own ? own + 1 : "oda", k);
        sprintf_s(id, sizeof(id), "@room.%s", name);
        if (EdFindAsset(id) < 0) break;
    }
    sprintf_s(file, sizeof(file), "rooms/%s.mag", name);
    sprintf_s(body, sizeof(body), "MAG_LAYOUT 1\nmirror_of @%.90s%s\n", ed.project.entries[room].id, scene ? " scene" : "");
    return EdRegisterContent(MAG_CONTENT_ROOM, id + 1, file, body, NULL);
}
// Oteki yuz bagimsiz oda olur: acilmis metin yazilir, temel odadaki degisiklikler artik gelmez.
static bool EdOtherSideFree(int room) {
    wchar_t path[1024];
    char base[96], keep[256];
    if (!EdRoomMirror(room, base, sizeof(base), NULL)) return EdFail("Bu oda bir öteki yüz değil.");
    if (EdDirty() && !EdSave()) return false;
    char* text = malloc(ED_TEXT_BYTES);
    const bool open = ed.loaded && ed.asset == room;
    strcpy_s(keep, sizeof(keep), ed.project.entries[room].file);
    bool ok = text && EdRoomRead(room, text, ED_TEXT_BYTES) && !strstr(text, "\nmirror_of ") &&
              MagEditorAssetPath(keep, path, 1024) && EdWriteText(path, text);
    free(text);
    if (!ok) return EdFail("Oda bağımsız yapılamadı.");
    MagDataSession(false);
    if (open) (void)EdOpenRoom(room);
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
