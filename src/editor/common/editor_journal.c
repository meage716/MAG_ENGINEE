// Ortak geri al/yinele (25.1b). Uc kaynak tek sirada: oda belgesi (ed.history), icerik belgesi (ex.history) ve
// dosya gunlugu. Gunluk, editorun proje klasorunde yaptigi dosya islemlerini (yeni icerik, baglama, iceri alma,
// silme, tasima ...) yazmadan once dosyanin eski haliyle kaydeder; bir kullanici eylemi (bir pencere iletisi) tek
// adimdir. Oda ve icerik belgesinin kendi Kaydet'i gunluge girmez: onlarin bellekteki gecmisi vardir.
// Her adim ed_undo_seq'ten bir sira alir; Geri al en buyuk siradakini, Yinele geri alinanlarin en kucugunu secer.
#define ED_JOURNAL_GROUPS 100
#define ED_JOURNAL_FILE_MAX (16u << 20)
#define ED_JOURNAL_BYTES ((size_t)64 << 20)
typedef struct {
    wchar_t path[1024];
    bool exists[2]; // 0: islemden onceki hal, 1: sonraki hal (ilk geri almada okunur)
    char* bytes[2];
    DWORD size[2];
} EdJournalFile;
typedef struct {
    int seq, count, capacity;
    bool too_big;
    EdJournalFile* files;
} EdJournalGroup;
static struct {
    EdJournalGroup* undo[ED_JOURNAL_GROUPS];
    EdJournalGroup* redo[ED_JOURNAL_GROUPS];
    int undo_count, redo_count;
    unsigned serial, group_serial; // serial: ileti sirasi; group_serial: acik adimin iletisi
    bool open;
    size_t bytes;
    wchar_t root[1024]; // gunlugun ait oldugu proje (baska proje acilinca gunluk bosalir)
    char last[200]; // son geri al/yinele aciklamasi (durum satiri)
} ed_journal;
enum { ED_UNDO_NONE, ED_UNDO_ROOM, ED_UNDO_CONTENT, ED_UNDO_FILES };

static void EdJournalFree(EdJournalGroup* g) {
    if (!g) return;
    for (int i = 0; i < g->count; ++i)
        for (int s = 0; s < 2; ++s) {
            ed_journal.bytes -= g->files[i].size[s];
            free(g->files[i].bytes[s]);
        }
    free(g->files);
    free(g);
}
static void EdJournalDropRedo(void) {
    while (ed_journal.redo_count) EdJournalFree(ed_journal.redo[--ed_journal.redo_count]);
}
static void EdJournalClear(void) {
    EdJournalDropRedo();
    while (ed_journal.undo_count) EdJournalFree(ed_journal.undo[--ed_journal.undo_count]);
    ed_journal.open = false;
    ed_journal.bytes = 0;
}
// Yeni kullanici eylemi: sonraki dosya islemleri yeni adima yazilir (ileti dongusu her iletide cagirir).
static void EdJournalBreak(void) {
    ++ed_journal.serial;
}
static bool EdJournalRoot(wchar_t* root) {
    if (!mag_editor_root[0] || !GetFullPathNameW(mag_editor_root, 1024, root, NULL)) return false;
    size_t n = wcslen(root);
    while (n && (root[n - 1] == L'\\' || root[n - 1] == L'/')) root[--n] = 0;
    if (_wcsicmp(root, ed_journal.root)) {
        EdJournalClear();
        wcscpy_s(ed_journal.root, 1024, root);
    }
    return n > 0;
}
static bool EdJournalLoad(const wchar_t* path, char** bytes, DWORD* size, bool* too_big) {
    *bytes = NULL;
    *size = 0;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER n;
    bool ok = GetFileSizeEx(h, &n) != 0;
    if (ok && n.QuadPart > ED_JOURNAL_FILE_MAX) {
        *too_big = true;
        ok = false;
    }
    if (ok) {
        *bytes = malloc(n.QuadPart ? (size_t)n.QuadPart : 1);
        DWORD got = 0;
        ok = *bytes && ReadFile(h, *bytes, (DWORD)n.QuadPart, &got, NULL) && got == (DWORD)n.QuadPart;
        if (ok) *size = got;
    }
    CloseHandle(h);
    if (!ok) {
        free(*bytes);
        *bytes = NULL;
        *size = 0;
    }
    return true; // dosya var (okunamadiysa too_big ya da bos)
}
static bool EdJournalWrite(const wchar_t* path, const char* bytes, DWORD size) {
    wchar_t temp[1100];
    if (swprintf_s(temp, 1100, L"%ls.undo-%lu.tmp", path, GetCurrentProcessId()) < 0) return false;
    EdMakeDirs(path);
    HANDLE h = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = (!size || WriteFile(h, bytes, size, &wrote, NULL)) && wrote == size && FlushFileBuffers(h);
    CloseHandle(h);
    if (ok) ok = EdReplaceFile(temp, path);
    if (!ok) DeleteFileW(temp);
    return ok;
}
// Yeni adim acilinca butun yinele zincirleri biter (dallanan gecmis tutulmaz).
static EdJournalGroup* EdJournalGroupNow(void) {
    if (ed_journal.open && ed_journal.undo_count && ed_journal.group_serial == ed_journal.serial)
        return ed_journal.undo[ed_journal.undo_count - 1];
    EdJournalDropRedo();
    if (ed.loaded) ed.history_count = ed.history_at + 1;
    if (ex.active) ex.count = ex.at + 1;
    if (ed_journal.undo_count == ED_JOURNAL_GROUPS) {
        EdJournalFree(ed_journal.undo[0]);
        memmove(ed_journal.undo, ed_journal.undo + 1, (ED_JOURNAL_GROUPS - 1) * sizeof(ed_journal.undo[0]));
        --ed_journal.undo_count;
    }
    EdJournalGroup* g = calloc(1, sizeof(*g));
    if (!g) return NULL;
    g->seq = ++ed_undo_seq;
    ed_journal.undo[ed_journal.undo_count++] = g;
    ed_journal.open = true;
    ed_journal.group_serial = ed_journal.serial;
    return g;
}
// Geri alinabilen dosyalar: icerik klasoru (data) ve projenin tests klasoru (kurallar, gerileme testleri; botlarin kendiliginden
// yazdigi hata kaydi degil). Donus: gosterilecek adin basladigi yer, 0: izlenmez.
static size_t EdJournalInside(const wchar_t* root, const wchar_t* full) {
    size_t n = wcslen(root);
    if (!_wcsnicmp(full, root, n) && full[n] == L'\\') return n + 1;
    while (n && root[n - 1] != L'\\') --n; // projenin klasoru
    if (!n || _wcsnicmp(full, root, n) || _wcsnicmp(full + n, L"tests\\", 6) || !_wcsicmp(full + n, L"tests\\issues.mag")) return 0;
    return n;
}
// Dosya degismeden hemen once cagrilir. Proje klasoru disindaki yollar (build/, taslaklar, gecici dosyalar) yazilmaz.
static bool EdJournalTouch(const wchar_t* path) {
    wchar_t root[1024], full[1024];
    if (!path || !path[0] || !EdJournalRoot(root) || !GetFullPathNameW(path, 1024, full, NULL)) return true;
    if (!EdJournalInside(root, full)) return true;
    ++ed_revision; // canli onizleme yenilenir (25.2a)
    EdJournalGroup* g = EdJournalGroupNow();
    if (!g) return true;
    for (int i = 0; i < g->count; ++i)
        if (!_wcsicmp(g->files[i].path, full)) return true; // adimdaki ilk hal korunur
    if (g->count == g->capacity) {
        int next = g->capacity ? g->capacity * 2 : 8;
        EdJournalFile* grown = realloc(g->files, (size_t)next * sizeof(*grown));
        if (!grown) {
            g->too_big = true;
            return true;
        }
        g->files = grown;
        g->capacity = next;
    }
    EdJournalFile* f = &g->files[g->count++];
    memset(f, 0, sizeof(*f));
    wcscpy_s(f->path, 1024, full);
    f->exists[0] = EdJournalLoad(full, &f->bytes[0], &f->size[0], &g->too_big);
    ed_journal.bytes += f->size[0];
    // Bellek siniri: en eski adimlar dusurulur (acik adim kalir).
    while (ed_journal.bytes > ED_JOURNAL_BYTES && ed_journal.undo_count > 1) {
        EdJournalFree(ed_journal.undo[0]);
        memmove(ed_journal.undo, ed_journal.undo + 1, (size_t)(ed_journal.undo_count - 1) * sizeof(ed_journal.undo[0]));
        --ed_journal.undo_count;
    }
    return true;
}
static bool EdJournalSame(const wchar_t* full, const char* relative) {
    wchar_t path[1024], abs[1024];
    return relative && relative[0] && MagEditorAssetPath(relative, path, 1024) && GetFullPathNameW(path, 1024, abs, NULL) &&
           !_wcsicmp(abs, full);
}
// Dosya adimini geri alir (redo: yineler). Etkilenen acik oda/icerik kaydedilmemisse reddedilir; sonra proje,
// oda ve icerik belgesi dosyalardan yeniden okunur.
static bool EdJournalApply(bool redo) {
    wchar_t root[1024];
    if (!EdJournalRoot(root)) return false;
    int* count = redo ? &ed_journal.redo_count : &ed_journal.undo_count;
    if (!*count) return false;
    EdJournalGroup* g = (redo ? ed_journal.redo : ed_journal.undo)[*count - 1];
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (g->too_big) return EdFail("Bu adımda 16 MiB'tan büyük dosya var; geri alınamaz.");
    wchar_t manifest[1024] = {0};
    GetFullPathNameW(ed_manifest_path, 1024, manifest, NULL);
    const char* content = ex.active ? ed.project.entries[ex.asset].file : NULL;
    bool project = false, room = false, document = false;
    for (int i = 0; i < g->count; ++i) {
        project |= !_wcsicmp(g->files[i].path, manifest);
        room |= ed.loaded && EdJournalSame(g->files[i].path, ed.file);
        document |= EdJournalSame(g->files[i].path, content);
    }
    if ((project || room) && EdDirty()) return EdFail("Odada kaydedilmemiş değişiklik var: önce kaydet ya da geri al.");
    if ((project || document) && ExDirty()) return EdFail("İçerikte kaydedilmemiş değişiklik var: önce kaydet ya da geri al.");
    int to = redo ? 1 : 0, from = 1 - to;
    bool ok = true;
    ++ed_revision;
    for (int i = 0; i < g->count; ++i) { // simdiki hal ters yone saklanir
        EdJournalFile* f = &g->files[i];
        ed_journal.bytes -= f->size[from];
        free(f->bytes[from]);
        f->exists[from] = EdJournalLoad(f->path, &f->bytes[from], &f->size[from], &g->too_big);
        ed_journal.bytes += f->size[from];
    }
    for (int i = 0; i < g->count; ++i) {
        EdJournalFile* f = &g->files[i];
        if (f->exists[to])
            ok &= EdJournalWrite(f->path, f->bytes[to], f->size[to]);
        else if (!DeleteFileW(f->path) && GetLastError() != ERROR_FILE_NOT_FOUND)
            ok = false;
    }
    --*count;
    if (redo)
        ed_journal.undo[ed_journal.undo_count++] = g;
    else
        ed_journal.redo[ed_journal.redo_count++] = g;
    ed_journal.open = false;
    // Yeniden okuma: proje ya da acik oda degistiyse proje bastan; yoksa yalniz onbellekler.
    char keep_room[256], keep_content[256];
    strcpy_s(keep_room, sizeof(keep_room), ed.loaded ? ed.file : "");
    strcpy_s(keep_content, sizeof(keep_content), content ? content : "");
    bool had_content = ex.active, content_dirty = ExDirty();
    if (project || room)
        EdReopenProject(keep_room[0] ? keep_room : NULL);
    else {
        MagFreeImages();
        MagFreeSounds();
        mag_anim_set_count = 0;
        MagDataSession(false);
        MagFontsReset();
        ed.links_stale = true;
        EdRefreshLinks();
    }
    if (had_content && !content_dirty) {
        ex.active = false;
        int a = EdFindAsset(keep_content);
        if (a >= 0) ExOpen(a);
    } else if (had_content)
        ExDecode();
    char name[160] = "?";
    if (g->count) {
        WideCharToMultiByte(CP_UTF8, 0, g->files[0].path + EdJournalInside(root, g->files[0].path), -1, name, sizeof(name), NULL, NULL);
        for (char* c = name; *c; ++c)
            if (*c == '\\') *c = '/';
    }
    if (g->count > 1)
        sprintf_s(ed_journal.last, sizeof(ed_journal.last), "%s: %s ve %d dosya daha", redo ? "Yinelendi" : "Geri alındı", name,
                  g->count - 1);
    else
        sprintf_s(ed_journal.last, sizeof(ed_journal.last), "%s: %s", redo ? "Yinelendi" : "Geri alındı", name);
    return ok || EdFail("Dosyalar geri yazılamadı.");
}
// Siradaki geri al (redo: yinele) adiminin kaynagi.
static int EdUndoNext(bool redo) {
    int which = ED_UNDO_NONE, best = 0, seq[4] = {0};
    bool has[4] = {false};
    if (ed.loaded && !ed.playing) {
        has[ED_UNDO_ROOM] = redo ? ed.history_at + 1 < ed.history_count : ed.history_at > 0;
        if (has[ED_UNDO_ROOM]) seq[ED_UNDO_ROOM] = ed.history_seq[redo ? ed.history_at + 1 : ed.history_at];
    }
    if (ex.active) {
        has[ED_UNDO_CONTENT] = redo ? ex.at + 1 < ex.count : ex.at > 0;
        if (has[ED_UNDO_CONTENT]) seq[ED_UNDO_CONTENT] = ex.history_seq[redo ? ex.at + 1 : ex.at];
    }
    int files = redo ? ed_journal.redo_count : ed_journal.undo_count;
    if (files) {
        has[ED_UNDO_FILES] = true;
        seq[ED_UNDO_FILES] = (redo ? ed_journal.redo : ed_journal.undo)[files - 1]->seq;
    }
    for (int k = ED_UNDO_ROOM; k <= ED_UNDO_FILES; ++k)
        if (has[k] && (which == ED_UNDO_NONE || (redo ? seq[k] < best : seq[k] > best))) {
            which = k;
            best = seq[k];
        }
    return which;
}
// Ortak Geri al / Yinele: hangi aracta yapildiysa yapilsin son adim. Donus: geri alinan kaynak (0: yok ya da hata).
static int EdUndoAll(bool redo) {
    wchar_t root[1024];
    EdJournalRoot(root);
    int which = EdUndoNext(redo);
    bool ok = false;
    if (which == ED_UNDO_ROOM) {
        ok = redo ? EdRedo() : EdUndo();
        sprintf_s(ed_journal.last, sizeof(ed_journal.last), "%s: oda (%s)", redo ? "Yinelendi" : "Geri alındı", ed.file);
    } else if (which == ED_UNDO_CONTENT) {
        ok = ExHistory(redo);
        sprintf_s(ed_journal.last, sizeof(ed_journal.last), "%s: içerik (%s)", redo ? "Yinelendi" : "Geri alındı",
                  ed.project.entries[ex.asset].id);
    } else if (which == ED_UNDO_FILES)
        ok = EdJournalApply(redo);
    else
        sprintf_s(ed_journal.last, sizeof(ed_journal.last), "%s", redo ? "Yinelenecek adım yok" : "Geri alınacak adım yok");
    return ok ? which : ED_UNDO_NONE;
}

// Icerik belgesi taslagi (25.1b): odadaki gibi build/editor-drafts/ altina; Kaydet ya da "kaydetme" siler.
static uint64_t ex_draft_hash;
static void ExDeleteDraft(void) {
    wchar_t path[1300];
    if (ex.active && EdDraftPath(ed.project.entries[ex.asset].file, path, 1300)) DeleteFileW(path);
    ex_draft_hash = 0;
}
static bool ExDraftExists(void) {
    wchar_t path[1300];
    return ex.active && EdDraftPath(ed.project.entries[ex.asset].file, path, 1300) &&
           GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
static bool ExWriteDraft(void) {
    if (!ex.active) return false;
    if (!ExDirty()) {
        if (ex_draft_hash) ExDeleteDraft();
        return false;
    }
    uint64_t h = EdTextHash(ex.text);
    if (h == ex_draft_hash) return true;
    size_t cap = strlen(ex.text) + 64;
    char* text = malloc(cap);
    wchar_t path[1300], dir[1300];
    bool ok = false;
    if (text && EdDraftPath(ed.project.entries[ex.asset].file, path, 1300)) {
        sprintf_s(text, cap, "MAG_DRAFT 1 %016llx\n%s", (unsigned long long)EdTextHash(ex.saved), ex.text);
        swprintf_s(dir, 1300, L"%ls\\..\\build", mag_editor_root);
        CreateDirectoryW(dir, NULL);
        wcscat_s(dir, 1300, L"\\editor-drafts");
        CreateDirectoryW(dir, NULL);
        ok = EdWriteText(path, text);
        if (ok) ex_draft_hash = h;
    }
    free(text);
    return ok;
}
// Acik icerigin taslagini belgeye yukler (kaydedilmemis olur; Geri al dosyadaki hale dondurur). stale: dosya
// taslaktan sonra disaridan degismis.
static bool ExRecoverDraft(bool* stale) {
    *stale = false;
    if (!ex.active) return EdFail("Önce içeriği aç.");
    wchar_t path[1300];
    char* text = malloc(EX_BYTES + 64);
    bool ok = false;
    if (!text)
        EdFail("Bellek yetmedi.");
    else if (!EdDraftPath(ed.project.entries[ex.asset].file, path, 1300) || !EdRead(path, text, EX_BYTES + 64))
        EdFail("Bu içeriğin taslağı yok.");
    else {
        unsigned long long base = 0;
        char* body = strchr(text, '\n');
        if (sscanf_s(text, "MAG_DRAFT 1 %llx", &base) != 1 || !body)
            EdFail("Taslak bozuk.");
        else {
            ++body;
            *stale = base != EdTextHash(ex.saved);
            ok = ExCommit(body);
            if (ok) ex_draft_hash = EdTextHash(body);
        }
    }
    free(text);
    return ok;
}
