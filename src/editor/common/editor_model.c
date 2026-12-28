// Editor documents are separate from all runtime snapshot/state regions.
#define ED_HISTORY 65
// Bir odadaki kayitlar. Nesne, alan ve yaratik adlari motorda ayni tabloyu paylasir: toplam MAG_LAYOUT_LIMIT (256).
#define ED_AREA_LIMIT MAG_LAYOUT_LIMIT
#define ED_SPAWN_LIMIT MAG_LAYOUT_LIMIT
#define ED_DOOR_LIMIT 64
#define ED_LINK_LIMIT 1024 // olay baglantilari (on, door use, area enter/exit, mini done)
typedef struct {
    MagProject project;
    MagLayout doc, saved, play_doc, history[ED_HISTORY];
    int history_at, history_count, selected, asset, role, play_entry, entry;
    int history_seq[ED_HISTORY]; // ortak geri al sirasi (editor_journal.c)
    bool loaded, playing, paused, play_c;
    // Coklu secim: selected birincil nesne, marked gruptaki digerleri (Ctrl+tik / bant). Geri al zincirine girmez.
    bool marked[MAG_LAYOUT_LIMIT];
    // Secili oda yapisi (editor_structure.c): pick_kind ED_PICK_DOOR / ED_PICK_AREA, pick ilgili dizideki sira.
    int pick_kind, pick;
    // Oda verisinin v2 kayitlari (title, door, area, on, spawn, mini, set ...): baglanti paneli bunlari duzenler.
    char extras[ED_EXTRAS_BYTES], saved_extras[ED_EXTRAS_BYTES], history_extras[ED_HISTORY][ED_EXTRAS_BYTES];
    char file[256], original[ED_TEXT_BYTES], error[256];
    MagProjectReport report;
    bool links_stale;
    char mirror[96]; // acik oda bir oteki yuz ise temelinin kimligi (editor_other_side.c); bos: olagan oda
    bool mirror_scene; // yalniz gorunusu alir
} MagEditor;
static MagEditor ed;
// Ortak geri al (25.1b, editor_journal.c): her adim bir sira alir; dosya islemleri yazmadan once gunluge girer.
static int ed_undo_seq;
// Canli onizleme (25.2a, shell/preview.c): belge ya da proje dosyasi her degistiginde artar; onizleme kendini yeniler.
static unsigned ed_revision;
// Oynatmanin baslangic odasi (dosya); bossa acik oda (ed.file).
static char ed_play_room[256];
// Onizleme rol kipleri (25.2b, shell/preview.c): girisin kendi odasi (ed_play_from_start), oda yerine sahne kurucusu ve
// oyun karesi yerine kip karesi (animator sahnesi).
static bool ed_play_from_start, ed_play_narrative; // narrative: diyalog onizlemesi icin Start'ta Narrative()
static void (*ed_play_stage)(void), (*ed_play_tick)(void);
static bool EdJournalTouch(const wchar_t* path);
static bool EdRoomUnfoldText(char* text, size_t cap); // editor_other_side.c
static bool EdRoomRead(int room, char* text, size_t cap);
static bool EdRoomDiff(const char* base, bool scene, const char* full, char* out, size_t cap);
static bool EdTwinHeal(const char* before, const char* after);
static bool EdReplaceFile(const wchar_t* temp, const wchar_t* path);
static bool EdPoseFlush(void); // animation/editor_poses.c
static void EdJournalDropRedo(void);
static bool EdDllAvailable(void);
static void EdDeleteDraft(const char* file); // editor_draft.c: kaydedilince taslak silinir
// Oda yapisi (editor_structure.c): kapi/alan kayitlari gecerli mi, ad bir alanda kullaniliyor mu.
static bool EdStructureCheck(const MagLayout* d, const char* extras);
static int EdRoomNames(const MagLayout* d, const char* extras); // nesne + alan + yaratik
static bool EdRoomFull(void);
static bool EdAreaNamed(const char* extras, const char* name);
static bool EdRewrite(const char* extras, int row, const char* line, const char* rename_from, const char* rename_to,
                      const char* drop_name, const char* append, char* out, size_t cap);
// Katmanlar (2.5D cizim sirasi): oda kaydi "layer ad back|front"; kayit yoksa normal. Gizle/kilitle yalniz editor gorunumudur
// (belgeye yazilmaz): gizli katman cizilmez, gizli ya da kilitli katmandaki nesne sahnede secilmez. Sira: [0] arka, [1] normal, [2] on.
static bool ed_layer_hide[3], ed_layer_lock[3];
// Oda metni degismedikce kayitlar yeniden okunmaz: 256 nesnelik odada her kare ve her fare hareketi hepsini sorar.
static struct {
    char text[ED_EXTRAS_BYTES];
    bool ready;
    int count;
    struct {
        char name[64];
        signed char layer;
    } row[1024];
} ed_layers;
static int EdLayerOf(const char* extras, const char* name) {
    if (!ed_layers.ready || strcmp(ed_layers.text, extras)) {
        strcpy_s(ed_layers.text, sizeof(ed_layers.text), extras);
        ed_layers.ready = true;
        ed_layers.count = 0;
        for (const char* p = extras; *p && ed_layers.count < 1024;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            size_t len = (size_t)(end - p);
            char line[512], a[16], b[64], c[16];
            if (len < sizeof(line)) {
                memcpy(line, p, len);
                line[len] = 0;
                if (sscanf_s(line, "%15s %63s %15s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c, (unsigned)sizeof(c)) == 3 &&
                    !strcmp(a, "layer")) {
                    strcpy_s(ed_layers.row[ed_layers.count].name, 64, b);
                    ed_layers.row[ed_layers.count++].layer = !strcmp(c, "back") ? -1 : !strcmp(c, "front") ? 1 : 0;
                }
            }
            p = *end ? end + 1 : end;
        }
    }
    for (int i = 0; i < ed_layers.count; ++i)
        if (!strcmp(ed_layers.row[i].name, name)) return ed_layers.row[i].layer;
    return 0;
}
static int EdHeld(const char* name); // editor_locks.c: kilitli ya da editorde gizli
static bool EdLayerPickable(const char* name) {
    int k = EdLayerOf(ed.extras, name) + 1;
    return !ed_layer_hide[k] && !ed_layer_lock[k] && !EdHeld(name);
}
// Oynat girisi: betik (script.main), C kodu (DLL, editor_dll.c) veya yalniz oda onizlemesi.
enum { ED_ENTRY_SCRIPT, ED_ENTRY_C, ED_ENTRY_PREVIEW };
static wchar_t ed_manifest_path[1024]; // acik projenin project.mag yolu (yeni icerik ekleme)
static bool EdFail(const char* text) {
    MagTextCut(ed.error, sizeof(ed.error), text); // uzun aciklama kisalir (harf ortadan bolunmez), editor kapanmaz
    return false;
}
static bool EdRead(const wchar_t* path, char* out, size_t capacity) {
    FILE* file = NULL;
    if (_wfopen_s(&file, path, L"rb") || !file) return false;
    size_t n = fread(out, 1, capacity - 1, file);
    bool ok = !ferror(file) && fgetc(file) == EOF && !ferror(file) && !memchr(out, 0, n);
    fclose(file);
    out[n] = 0;
    return ok;
}
// Dosyanin tamami (boyu sinirsiz sayilan metinler: ceviri tablosu). Okunamazsa NULL; cagiran free eder.
static char* EdReadAll(const wchar_t* path) {
    FILE* file = NULL;
    if (_wfopen_s(&file, path, L"rb") || !file) return NULL;
    _fseeki64(file, 0, SEEK_END);
    const long long n = _ftelli64(file);
    _fseeki64(file, 0, SEEK_SET);
    char* text = n >= 0 && n <= 256ll << 20 ? malloc((size_t)n + 1) : NULL;
    const bool ok = text && fread(text, 1, (size_t)n, file) == (size_t)n;
    fclose(file);
    if (!ok) return free(text), NULL;
    text[n] = 0;
    return text;
}
static bool EdDirty(void) {
    return ed.loaded && (memcmp(&ed.doc, &ed.saved, sizeof(ed.doc)) != 0 || strcmp(ed.extras, ed.saved_extras) != 0);
}
static bool EdExtractExtras(const char* text, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    const char* q = text;
    while (*q) {
        const char* end = strchr(q, '\n');
        if (!end) end = q + strlen(q);
        char line[512];
        size_t len = (size_t)(end - q);
        if (len < sizeof(line)) {
            memcpy(line, q, len);
            line[len] = 0;
            char* hash = strchr(line, '#');
            if (hash) *hash = 0;
            size_t l = strlen(line);
            while (l && (line[l - 1] == '\r' || line[l - 1] == ' ' || line[l - 1] == '\t')) line[--l] = 0;
            char word[32] = {0};
            sscanf_s(line, "%31s", word, (unsigned)sizeof(word));
            if (word[0] && MagRoomExtraRecord(word)) {
                if (at + l + 2 >= cap) return false;
                memcpy(out + at, line, l);
                at += l;
                out[at++] = '\n';
                out[at] = 0;
            }
        }
        q = *end ? end + 1 : end;
    }
    return true;
}
static int EdFindAsset(const char* reference) {
    for (int i = 0; i < ed.project.count; ++i)
        if ((reference[0] == '@' && !strcmp(reference + 1, ed.project.entries[i].id)) ||
            !strcmp(reference, ed.project.entries[i].file))
            return i;
    return -1;
}
static bool EdValidate(const MagLayout* d) {
    if (d->width < 64 || d->height < 80 || d->width > 100000 || d->height > 100000 || d->count < 0 || d->count > MAG_LAYOUT_LIMIT ||
        d->background > 0xFFFFFF || d->x < 0 || d->y < 0 || d->x + 30 > d->width || d->y + 40 > d->height)
        return EdFail("Odanın ölçüsü ya da başlangıç noktası sınırların dışında.");
    for (int i = 0; i < d->count; ++i) {
        const MagLayoutProp* p = &d->props[i];
        if (!MagLayoutName(p->name) || p->x < 0 || p->y < 0 || p->w < 1 || p->d < 1 || p->w > 100000 || p->d > 100000 ||
            p->x > d->width - p->w || p->y > d->height - p->d || p->color > 0xFFFFFF)
            return EdFail("Nesne odanın dışında ya da ölçüsü, adı veya rengi geçersiz.");
        for (int j = 0; j < i; ++j)
            if (!strcmp(p->name, d->props[j].name)) return EdFail("Bu adda bir nesne var: ad odada tek olmalı.");
        if (p->sprite[0]) {
            int asset = EdFindAsset(p->sprite);
            if (asset < 0 || ed.project.entries[asset].type != MAG_CONTENT_IMAGE)
                return EdFail("Görsel projede kayıtlı olmalı (@image.ad).");
        }
        if (Overlap((f32)d->x, (f32)d->y + 32, 30, 8, (f32)p->x, (f32)p->y, (f32)p->w, (f32)p->d))
            return EdFail("Nesne oyuncunun başlangıç noktasını kapatıyor.");
    }
    return true;
}
// Sorunlar paneli: proje denetiminin (project_check ile ayni: baglantilar, kilit grafigi, anlati) hata ve uyarilari.
// Mesaj "dosya:satir ..." ile basliyorsa satir bilinir; oda dosyasi editorde acilir, digerleri kaynakta.
typedef struct {
    bool error;
    int asset, line;
    char text[400], file[256];
    wchar_t path[1024];
    char say[520]; // ekranda: Turkcesi (editor_explain.c)
} EdProblem;
static EdProblem ed_problems[128];
static int ed_problem_count, ed_problem_errors;
static bool EdExplainSay(const char* message, char* out, size_t cap); // editor_explain.c
static bool EdExplainForm(const char* message, char* out, size_t cap);
static void EdExplainNames(const char* file, char* say, size_t cap);
static void EdReadProblems(FILE* report) {
    ed_problem_count = ed_problem_errors = 0;
    rewind(report);
    char line[700];
    while (fgets(line, sizeof(line), report) && ed_problem_count < 128) {
        bool error = !strncmp(line, "ERROR [", 7);
        if (!error && strncmp(line, "WARNING [", 9)) continue;
        char* id = strchr(line, '[') + 1;
        char* close = strchr(id, ']');
        if (!close) continue;
        *close = 0;
        char* message = close + 1;
        while (*message == ' ') ++message;
        size_t n = strlen(message);
        while (n && (message[n - 1] == '\n' || message[n - 1] == '\r')) message[--n] = 0;
        EdProblem* p = &ed_problems[ed_problem_count++];
        *p = (EdProblem){0};
        p->error = error;
        ed_problem_errors += error;
        p->asset = EdFindAsset(id);
        for (int i = 0; i < ed.project.count && p->asset < 0; ++i)
            if (!strcmp(ed.project.entries[i].id, id)) p->asset = i;
        strcpy_s(p->text, sizeof(p->text), message);
        if (!EdExplainSay(message, p->say, sizeof(p->say))) (void)EdExplainForm(message, p->say, sizeof(p->say));
        // "rooms/a.mag:4 ..." / "src/game/main_game.c:12 ..."
        char* space = strchr(message, ' ');
        char* colon = strchr(message, ':');
        if (space && colon && colon < space && colon[1] >= '0' && colon[1] <= '9') {
            size_t f = (size_t)(colon - message);
            if (f < sizeof(p->file)) {
                memcpy(p->file, message, f);
                p->file[f] = 0;
                p->line = atoi(colon + 1);
                if (!strncmp(p->file, "src/", 4)) {
                    wchar_t rel[300];
                    if (MultiByteToWideChar(CP_UTF8, 0, p->file, -1, rel, 300)) {
                        for (wchar_t* c = rel; *c; ++c)
                            if (*c == L'/') *c = L'\\';
                        swprintf_s(p->path, 1024, L"%ls\\..\\%ls", mag_editor_root, rel);
                    }
                } else if (!MagEditorAssetPath(p->file, p->path, 1024))
                    p->path[0] = 0;
            }
        }
        EdExplainNames(p->file, p->say, sizeof(p->say));
    }
}
static void EdRefreshLinks(void) {
    mag_project = ed.project;
    if (ed.links_stale) {
        MagDataSession(false);
        if (!ed.playing) {
            MagFontsReset();
            MagScreensReset();
        }
        FILE* report = tmpfile();
        if (report) {
            MagCheckProject(&ed.report, report);
            EdReadProblems(report);
            fclose(report);
            ed.links_stale = false;
        } else
            memset(&ed.report, 0, sizeof(ed.report));
    }
    if (ed.loaded) {
        int room = EdFindAsset(ed.file);
        if (room >= 0) {
            memset(ed.report.uses[room], 0, sizeof(ed.report.uses[room]));
            for (int i = 0; i < ed.doc.count; ++i) {
                int target = EdFindAsset(ed.doc.props[i].sprite);
                if (target >= 0) MagReportUse(&ed.report, room, target);
            }
        }
    }
}
// Projenin cizim kipi (25.7): ayar dosyasindaki 'art painted' editorun cizimini de yumusatir (onizleme, tuval, kartlar).
static int ed_art_scale = 2; // projenin art_scale ayari (editor ve onizleme ayni olcekte cizer)
static void EdArtRefresh(void) {
    mag_art_smooth = 0;
    ed_art_scale = mag_pixel_scale = 2; // 'art_scale N': oda gorsellerinin ve native animasyonlarin piksel olcegi (tuval de ayni)
    for (int i = 0; i < ed.project.count; ++i) {
        if (ed.project.entries[i].type != MAG_CONTENT_SETTINGS) continue;
        wchar_t path[1024];
        static char text[MAG_SETTINGS_BYTES];
        if (!MagEditorAssetPath(ed.project.entries[i].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (const char* p = text; *p;) {
            if (!strncmp(p, "art painted", 11)) mag_art_smooth = 1;
            if (!strncmp(p, "art_scale ", 10) && p[10] >= '1' && p[10] <= '4' && (p[11] < '0' || p[11] > '9'))
                ed_art_scale = mag_pixel_scale = p[10] - '0';
            const char* end = strchr(p, '\n');
            p = end ? end + 1 : p + strlen(p);
        }
        return; // ilk ayar dosyasi (EdSetSettingKey ile ayni)
    }
}
static bool EdOpenProject(const wchar_t* manifest) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur, değişiklikleri kaydet ya da bırak.");
    if (wcscmp(manifest, ed_manifest_path)) (void)EdPoseFlush(); // baska proje: katman pozlarinin bekleyen kareleri basilir
    wchar_t absolute[1024], absolute_manifest[1024];
    DWORD length = GetFullPathNameW(manifest, 1024, absolute, NULL);
    wcscpy_s(absolute_manifest, 1024, absolute);
    if (!length || length >= 1024) return EdFail("Geçersiz proje yolu.");
    static char text[ED_MANIFEST_BYTES];
    static MagProject candidate;
    if (!EdRead(absolute, text, sizeof(text))) return EdFail("Proje dosyası (project.mag) okunamadı.");
    if (!MagParseProject(text, &candidate)) {
        char why[320];
        snprintf(why, sizeof(why), "project.mag okunamadı: %.250s", mag_project_error);
        return EdFail(why);
    }
    wchar_t* slash = wcsrchr(absolute, L'\\');
    if (!slash) return EdFail("Projenin klasörü bulunamadı.");
    *slash = 0;
    MagFreeImages();
    MagFreeSounds();
    mag_anim_set_count = 0;
    MagDataSession(false);
    wcscpy_s(ed_manifest_path, 1024, absolute_manifest);
    wcscpy_s(mag_editor_root, 1024, absolute);
    memset(&ed, 0, sizeof(ed));
    ed.project = candidate;
    ed.links_stale = true;
    ed.selected = ed.asset = -1;
    ed.entry = EdFindAsset("@script.main") >= 0 ? ED_ENTRY_SCRIPT : EdDllAvailable() ? ED_ENTRY_C : ED_ENTRY_PREVIEW;
    mag_project = candidate;
    MagFontsReset();
    EdArtRefresh();
    EdRefreshLinks();
    ++ed_revision;
    return true;
}
static bool EdOpenRoom(int asset) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur, değişiklikleri kaydet ya da bırak.");
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_ROOM)
        return EdFail("Listeden bir oda seç.");
    wchar_t path[1024] = {0};
    static char text[ED_TEXT_BYTES], copy[ED_TEXT_BYTES];
    MagLayout d;
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return EdFail("Oda okunamadı.");
    static char raw[ED_TEXT_BYTES];
    char mirror[96] = "";
    bool scene = false;
    strcpy_s(raw, sizeof(raw), text);
    if (!MagRoomMirrorOf(raw, mirror, sizeof(mirror), &scene)) mirror[0] = 0;
    if (mirror[0]) (void)EdRoomUnfoldText(text, sizeof(text)); // oteki yuz acilmis haliyle duzenlenir
    strcpy_s(copy, sizeof(copy), text);
    if (!MagParseLayout(copy, &d)) return EdFail(MagLayoutError());
    if (!EdValidate(&d)) return false;
    if (!EdExtractExtras(text, ed.extras, sizeof(ed.extras))) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
    strcpy_s(ed.saved_extras, sizeof(ed.saved_extras), ed.extras);
    strcpy_s(ed.history_extras[0], sizeof(ed.history_extras[0]), ed.extras);
    ed.doc = ed.saved = ed.history[0] = d;
    ed.history_at = 0;
    ed.history_count = 1;
    ed.selected = -1;
    memset(ed.marked, 0, sizeof(ed.marked));
    ed.pick_kind = 0;
    ed.asset = asset;
    ed.loaded = true;
    strcpy_s(ed.file, 256, ed.project.entries[asset].file);
    strcpy_s(ed.original, sizeof(ed.original), raw);
    strcpy_s(ed.mirror, sizeof(ed.mirror), mirror);
    ed.mirror_scene = scene;
    ed.error[0] = 0;
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// Belge ve oda kayitlari birlikte tek geri alma adimi olur. Kapi/alan kayitlari yeni oda olcusune gore de denetlenir.
static bool EdCommitAll(const MagLayout* next, const char* extras) {
    if (!ed.loaded || ed.playing) return EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
    if (!EdValidate(next)) return false;
    if (strlen(extras) >= sizeof(ed.extras)) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
    if (!EdStructureCheck(next, extras)) return false;
    if (!memcmp(&ed.doc, next, sizeof(*next)) && !strcmp(ed.extras, extras)) return true;
    if (ed.history_at == ED_HISTORY - 1) {
        memmove(ed.history, ed.history + 1, (ED_HISTORY - 1) * sizeof(MagLayout));
        memmove(ed.history_extras, ed.history_extras + 1, (ED_HISTORY - 1) * sizeof(ed.history_extras[0]));
        memmove(ed.history_seq, ed.history_seq + 1, (ED_HISTORY - 1) * sizeof(ed.history_seq[0]));
        --ed.history_at;
    }
    if (extras != ed.extras) strcpy_s(ed.extras, sizeof(ed.extras), extras);
    ed.doc = *next;
    ed.history[++ed.history_at] = *next;
    strcpy_s(ed.history_extras[ed.history_at], sizeof(ed.history_extras[0]), ed.extras);
    ed.history_seq[ed.history_at] = ++ed_undo_seq;
    ed.history_count = ed.history_at + 1;
    EdJournalDropRedo();
    ++ed_revision;
    ed.error[0] = 0;
    return true;
}
static bool EdCommit(const MagLayout* next) {
    return EdCommitAll(next, ed.extras);
}
// Baglanti/yapi degisikligi: ayni geri al zincirine girer, nesne duzeni degismez.
static bool EdCommitExtras(const char* text) {
    return EdCommitAll(&ed.doc, text);
}
static bool EdUndo(void) {
    if (ed.playing || ed.history_at <= 0) return false;
    ed.doc = ed.history[--ed.history_at];
    ++ed_revision;
    strcpy_s(ed.extras, sizeof(ed.extras), ed.history_extras[ed.history_at]);
    ed.selected = -1;
    memset(ed.marked, 0, sizeof(ed.marked));
    ed.pick_kind = 0;
    ed.error[0] = 0;
    return true;
}
static bool EdRedo(void) {
    if (ed.playing || ed.history_at + 1 >= ed.history_count) return false;
    ed.doc = ed.history[++ed.history_at];
    ++ed_revision;
    strcpy_s(ed.extras, sizeof(ed.extras), ed.history_extras[ed.history_at]);
    ed.selected = -1;
    memset(ed.marked, 0, sizeof(ed.marked));
    ed.pick_kind = 0;
    ed.error[0] = 0;
    return true;
}
static bool EdMove(int index, int x, int y) {
    if (index < 0 || index >= ed.doc.count) return false;
    MagLayout next = ed.doc;
    next.props[index].x = x;
    next.props[index].y = y;
    return EdCommit(&next);
}
// Coklu secim: birincil nesne (selected) her zaman gruptadir; tek secim marked bos demektir.
static bool EdMarked(int i) {
    return ed.selected >= 0 && i >= 0 && i < ed.doc.count && (i == ed.selected || ed.marked[i]);
}
static int EdMarkCount(void) {
    int n = 0;
    for (int i = 0; i < ed.doc.count; ++i) n += EdMarked(i);
    return n;
}
static void EdSelect(int i) {
    memset(ed.marked, 0, sizeof(ed.marked));
    ed.pick_kind = 0;
    ed.selected = i >= 0 && i < ed.doc.count ? i : -1;
}
static void EdToggleMark(int i) {
    if (i < 0 || i >= ed.doc.count) return;
    if (ed.selected < 0) {
        EdSelect(i);
        return;
    }
    if (!EdMarked(i)) {
        ed.marked[i] = true;
        ed.marked[ed.selected] = true;
        ed.selected = i;
        return;
    }
    ed.marked[i] = false;
    if (i == ed.selected) {
        ed.selected = -1;
        for (int k = ed.doc.count - 1; k >= 0; --k)
            if (ed.marked[k]) {
                ed.selected = k;
                break;
            }
    }
}
// Bant secimi (dunya koordinati): dikdortgene degen butun nesneler; add ise mevcut gruba eklenir.
static int EdMarkRect(f32 x0, f32 y0, f32 x1, f32 y1, bool add) {
    if (x1 < x0) {
        f32 t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y1 < y0) {
        f32 t = y0;
        y0 = y1;
        y1 = t;
    }
    if (!add)
        EdSelect(-1);
    else if (ed.selected >= 0)
        ed.marked[ed.selected] = true;
    for (int i = 0; i < ed.doc.count; ++i) {
        const MagLayoutProp* p = &ed.doc.props[i];
        if (p->x < x1 && p->x + p->w > x0 && p->y - 40 < y1 && p->y + p->d > y0 && EdLayerPickable(p->name)) {
            ed.marked[i] = true;
            ed.selected = i;
        }
    }
    if (ed.selected >= 0) ed.marked[ed.selected] = false;
    return EdMarkCount();
}
static bool EdMoveGroup(int dx, int dy) {
    if (ed.selected < 0) return false;
    MagLayout next = ed.doc;
    for (int i = 0; i < next.count; ++i)
        if (EdMarked(i)) {
            next.props[i].x += dx;
            next.props[i].y += dy;
        }
    return EdCommit(&next);
}
// Hizalama secili grubun kutusuna gore (y ayak kutusu): 0 sol, 1 sag, 2 ust, 3 alt, 4 yatay orta, 5 dikey orta,
// 6 yatay dagit, 7 dikey dagit (uclar yerinde kalir, aradaki bosluklar esitlenir).
static bool EdAlign(int mode) {
    if (ed.playing || !ed.loaded) return EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
    int idx[MAG_LAYOUT_LIMIT], n = 0;
    for (int i = 0; i < ed.doc.count; ++i)
        if (EdMarked(i)) idx[n++] = i;
    if (mode < 0 || mode > 7) return false;
    if (n < (mode >= 6 ? 3 : 2))
        return EdFail(mode >= 6 ? "Dağıt: en az 3 nesne seç (Ctrl+tık)."
                                : "Hizala: en az 2 nesne seç (Ctrl+tık).");
    MagLayout next = ed.doc;
    int left = INT_MAX, top = INT_MAX, right = INT_MIN, bottom = INT_MIN;
    for (int k = 0; k < n; ++k) {
        const MagLayoutProp* p = &next.props[idx[k]];
        if (p->x < left) left = p->x;
        if (p->y < top) top = p->y;
        if (p->x + p->w > right) right = p->x + p->w;
        if (p->y + p->d > bottom) bottom = p->y + p->d;
    }
    if (mode < 6)
        for (int k = 0; k < n; ++k) {
            MagLayoutProp* p = &next.props[idx[k]];
            switch (mode) {
            case 0: p->x = left; break;
            case 1: p->x = right - p->w; break;
            case 2: p->y = top; break;
            case 3: p->y = bottom - p->d; break;
            case 4: p->x = (left + right - p->w) / 2; break;
            default: p->y = (top + bottom - p->d) / 2; break;
            }
        }
    else {
        bool h = mode == 6;
        for (int k = 1; k < n; ++k) {
            int v = idx[k], j = k;
            while (j > 0 && (h ? next.props[idx[j - 1]].x > next.props[v].x : next.props[idx[j - 1]].y > next.props[v].y)) {
                idx[j] = idx[j - 1];
                --j;
            }
            idx[j] = v;
        }
        int sum = 0;
        for (int k = 0; k < n; ++k) sum += h ? next.props[idx[k]].w : next.props[idx[k]].d;
        int gaps = (h ? right - left : bottom - top) - sum, at = h ? left : top;
        for (int k = 0; k < n; ++k) {
            MagLayoutProp* p = &next.props[idx[k]];
            if (h)
                p->x = at;
            else
                p->y = at;
            at += (h ? p->w : p->d) + (gaps * (k + 1)) / (n - 1) - (gaps * k) / (n - 1);
        }
    }
    return EdCommit(&next);
}
static bool EdAdd(bool duplicate) {
    if (!ed.loaded) return EdFail("Önce bir oda aç.");
    int sources[MAG_LAYOUT_LIMIT], n = 0;
    if (duplicate && ed.selected >= 0)
        for (int i = 0; i < ed.doc.count; ++i)
            if (EdMarked(i)) sources[n++] = i;
    int adding = n ? n : 1;
    if (EdRoomNames(&ed.doc, ed.extras) + adding > MAG_LAYOUT_LIMIT) return EdRoomFull();
    MagLayout next = ed.doc;
    int first = next.count, serial = 1;
    for (int k = 0; k < adding; ++k) {
        MagLayoutProp* p = &next.props[next.count];
        if (n) {
            *p = ed.doc.props[sources[k]];
            p->x += 16;
            p->y += 16;
        } else {
            *p = (MagLayoutProp){0};
            p->x = ed.doc.width / 2;
            p->y = ed.doc.height / 2;
            p->w = 64;
            p->d = 24;
            p->color = 0xBFA77A;
        }
        bool used;
        do {
            sprintf_s(p->name, 32, "object_%d", serial++);
            used = false;
            for (int i = 0; i < next.count; ++i)
                if (!strcmp(p->name, next.props[i].name)) used = true;
            used = used || EdAreaNamed(ed.extras, p->name);
        } while (used);
        ++next.count;
    }
    // Kopyalar kaynagin katmanini alir.
    char extras[ED_EXTRAS_BYTES];
    strcpy_s(extras, sizeof(extras), ed.extras);
    for (int k = 0; k < n; ++k) {
        int layer = EdLayerOf(ed.extras, ed.doc.props[sources[k]].name);
        size_t at = strlen(extras);
        if (layer && sprintf_s(extras + at, sizeof(extras) - at, "layer %s %s\n", next.props[first + k].name,
                               layer < 0 ? "back" : "front") < 0)
            return EdFail("Oda kayıtları 64 KB sınırını aştı.");
    }
    if (!EdCommitAll(&next, extras)) return false;
    EdSelect(next.count - 1);
    for (int i = first; i < next.count - 1; ++i) ed.marked[i] = true;
    return true;
}
static bool EdDelete(void) {
    if (ed.selected < 0 || ed.selected >= ed.doc.count) return false;
    MagLayout next = ed.doc;
    // Silinen nesneye bagli on/set/mini/layer kayitlari da gider (motor adsiz kaydi reddeder); tek geri alma adimi.
    char extras[ED_EXTRAS_BYTES], work[ED_EXTRAS_BYTES];
    strcpy_s(extras, sizeof(extras), ed.extras);
    for (int i = ed.doc.count - 1; i >= 0; --i)
        if (EdMarked(i)) {
            if (!EdRewrite(extras, -1, NULL, NULL, NULL, ed.doc.props[i].name, NULL, work, sizeof(work))) return false;
            strcpy_s(extras, sizeof(extras), work);
            memmove(next.props + i, next.props + i + 1, (size_t)(next.count - i - 1) * sizeof(MagLayoutProp));
            memset(&next.props[--next.count], 0, sizeof(MagLayoutProp));
        }
    if (!EdCommitAll(&next, extras)) return false;
    EdSelect(-1);
    return true;
}
static bool EdSerialize(const MagLayout* d, char* out, size_t cap) {
    size_t at = 0;
    int n = sprintf_s(out, cap, "MAG_LAYOUT 1\nroom %d %d %06X %d %d\n", d->width, d->height, d->background, d->x, d->y);
    if (n < 0) return false;
    at = (size_t)n;
    for (int i = 0; i < d->count; ++i) {
        const MagLayoutProp* p = &d->props[i];
        n = snprintf(out + at, cap - at, "prop %s %d %d %d %d %06X\n", p->name, p->x, p->y, p->w, p->d, p->color);
        if (n < 0 || (size_t)n >= cap - at) return false;
        at += (size_t)n;
        if (p->sprite[0]) {
            n = snprintf(out + at, cap - at, "sprite %s %s\n", p->name, p->sprite);
            if (n < 0 || (size_t)n >= cap - at) return false;
            at += (size_t)n;
        }
    }
    // v2 oda kayitlari (title, walls, door, area, on, spawn, mini, set ...) editorde duzenlenmez; aynen korunur.
    {
        size_t l = strlen(ed.extras);
        if (l + 1 >= cap - at) return false;
        memcpy(out + at, ed.extras, l + 1);
        at += l;
    }
    // Preserve comments verbatim, collected after the normalized records.
    const char* p = ed.original;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        const char* comment = memchr(p, '#', (size_t)(end - p));
        if (comment) {
            size_t bytes = (size_t)(end - comment);
            if (bytes + 2 >= cap - at) return false;
            memcpy(out + at, comment, bytes);
            at += bytes;
            out[at++] = '\n';
            out[at] = 0;
        }
        p = *end ? end + 1 : end;
    }
    return true;
}
static bool EdSave(void) {
    if (!ed.loaded || ed.playing) return EdFail("Kaydetmeden önce önizlemeyi durdur.");
    if (!EdDirty()) return true;
    if (!EdValidate(&ed.doc)) return false;
    wchar_t path[1024] = {0}, temp[1080];
    static char current[ED_TEXT_BYTES], output[ED_TEXT_BYTES];
    if (!MagEditorAssetPath(ed.file, path, 1024) || !EdRead(path, current, sizeof(current)))
        return EdFail("Odanın dosyası okunamadı; kaydetme iptal edildi.");
    if (strcmp(current, ed.original))
        return EdFail("Dosya editörün dışında değişti; kaydetme iptal edildi. Değişikliklerini koruyup odayı yeniden aç.");
    if (!EdSerialize(&ed.doc, output, sizeof(output))) return EdFail("Oda dosyası 256 KB sınırını aşıyor.");
    if (ed.mirror[0]) { // oteki yuz: yalniz farklar
        static char differences[ED_TEXT_BYTES];
        if (!EdRoomDiff(ed.mirror, ed.mirror_scene, output, differences, sizeof(differences))) return false;
        strcpy_s(output, sizeof(output), differences);
    }
    if (swprintf_s(temp, 1080, L"%ls.editor-%lu.tmp", path, GetCurrentProcessId()) < 0) return false;
    HANDLE file = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return EdFail("Geçici kayıt dosyası oluşturulamadı.");
    DWORD wrote = 0, bytes = (DWORD)strlen(output);
    bool ok = WriteFile(file, output, bytes, &wrote, NULL) && wrote == bytes && FlushFileBuffers(file);
    CloseHandle(file);
    if (ok) ok = EdRead(path, current, sizeof(current)) && !strcmp(current, ed.original);
    if (ok) ok = EdReplaceFile(temp, path);
    if (!ok) {
        DeleteFileW(temp);
        return EdFail("Dosya yazılamadı ya da dışarıdan değişti; eski dosya duruyor.");
    }
    ed.saved = ed.doc;
    strcpy_s(ed.saved_extras, sizeof(ed.saved_extras), ed.extras);
    (void)EdTwinHeal(ed.original, output); // oteki yuz: silinen adlarin farklari da gider
    strcpy_s(ed.original, sizeof(ed.original), output);
    ed.error[0] = 0;
    EdDeleteDraft(ed.file);
    MagDataSession(false);
    ed.links_stale = true;
    EdRefreshLinks();
    ++ed_revision;
    return true;
}
// Ustte gorunen nesne secilir: once on katman, katman icinde ayak cizgisi asagida olan. Gizli/kilitli katman atlanir.
static int EdHit(f32 x, f32 y) {
    int selected = -1, best = 0;
    for (int i = 0; i < ed.doc.count; ++i) {
        MagLayoutProp* p = &ed.doc.props[i];
        if (!(x >= p->x && x < p->x + p->w && y >= p->y - 40 && y < p->y + p->d) || !EdLayerPickable(p->name)) continue;
        int score = EdLayerOf(ed.extras, p->name) * 1000000 + p->y;
        if (selected < 0 || score >= best) {
            selected = i;
            best = score;
        }
    }
    return selected;
}
static void EdPreviewRoom(void) {
    const MagLayout* d = &ed.play_doc;
    RoomSize(d->width, d->height);
    Background(d->background);
    Player((f32)d->x, (f32)d->y);
    MagCameraFollow();
    for (int i = 0; i < d->count; ++i) {
        const MagLayoutProp* p = &d->props[i];
        MagColor(p->color);
        int object = Prop((f32)p->x, (f32)p->y, (f32)p->w, (f32)p->d);
        if (p->sprite[0]) PropSprite(object, p->sprite);
        if (object >= 0) {
            (void)MagNameObject(p->name, object);
            int layer = EdLayerOf(ed.extras, p->name);
            if (layer) (void)Set(object, LAYER, (f32)layer);
        }
    }
}
// Oynat: proje girisi script.main varsa oyunun gercek kodu calisir, duzenlenen odadan baslar.
// Kaydedilmemis oda belgesi oyuna okunur (dosya degismez). Giris yoksa yalniz oda onizlemesi.
// Acik odanin tutamaci: ed.asset icerik listesindeki secime gore degisebilir, acik oda ed.file'dir.
static int EdRoomHandle(int asset) {
    int ordinal = 0;
    for (int i = 0; i < asset; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) ++ordinal;
    return MAG_ROOM_BASE - ordinal;
}
// C girisi: oyun DLL'inin Start/Game fonksiyonlari (editor_dll.c yukler ve anlik degistirir).
static void (*ed_game_start)(void), (*ed_game_step)(void);
static void EdDllUnload(void);
static void (*ed_play_ready)(void); // oyunun Start'i calisti, oda daha kurulmadi: hikaye panosunun sahne baslangici (28.2)
void Start(void) {
    mag_project = ed.project;
    mag_pixel_scale = ed_art_scale; // MagInitialize 2'ye dondurur; animator sahnesi ayar dosyasini okumaz
    // Esya, ses, eylem ve mini oyun kayitlari oyundaki gibi Project() ile kurulur (C girisi kendi Start'inda cagirir).
    if (!ed.play_c) {
        char manifest[260];
        const wchar_t* slash = wcsrchr(ed_manifest_path, L'\\');
        if (slash && WideCharToMultiByte(CP_UTF8, 0, slash + 1, -1, manifest, 260, NULL, NULL) && !Project(manifest))
            mag_project = ed.project;
        if (ed_play_narrative && !TalkActive() && !mag_narrative.enabled) (void)Narrative();
    }
    // Odasiz oyun (kart/parti oyunu, 25 Ekim): istenen oda yoksa oyun kendi girisinde kalir.
    int play_room = EdFindAsset(ed_play_room[0] ? ed_play_room : ed.file);
    if (ed.play_c) {
        if (ed_game_start) {
            ed_game_start();
            if (ed_play_ready) ed_play_ready();
            if (!ed_play_from_start && play_room >= 0) (void)Room(EdRoomHandle(play_room));
        }
        return;
    }
    if (ed.play_entry < 0) {
        if (ed_play_ready) ed_play_ready();
        MagRoomFn(ed_play_stage ? ed_play_stage : EdPreviewRoom);
        return;
    }
    char id[80];
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_SETTINGS) {
            sprintf_s(id, sizeof(id), "@%s", ed.project.entries[i].id);
            (void)Settings(id);
            break;
        }
    RoomFade(0);
    sprintf_s(id, sizeof(id), "@%s", ed.project.entries[ed.play_entry].id);
    const bool ran = Script(id);
    if (ran && ed_play_ready) ed_play_ready();
    if (ran && !ed_play_from_start && play_room >= 0) (void)Room(EdRoomHandle(play_room));
}
void Game(void) {
    if (ed_play_tick) {
        ed_play_tick();
        return;
    }
    if (ed.play_c) {
        if (ed_game_step) ed_game_step();
        return;
    }
    if (ed.play_entry < 0) {
        Walk();
        Run();
        UIHint("WASD / Shift - scene preview; stop to edit");
    }
}
static bool EdPlay(int width, int height) {
    // Odasiz proje (kart/parti oyunu): betik ya da C girisi oda acmadan oynar.
    if (!ed.loaded && ed.entry == ED_ENTRY_PREVIEW) return EdFail("Önizleme için bir oda aç.");
    if (ed.loaded && !EdValidate(&ed.doc)) return false;
    if (ed.entry == ED_ENTRY_SCRIPT && EdFindAsset("@script.main") < 0)
        return EdFail("Projede script.main yok: oyun C ile ya da oda önizlemesiyle başlamalı.");
    if (ed.entry == ED_ENTRY_C && !ed_game_start) return EdFail("Oyunun C kodu (DLL) yüklü değil.");
    ed.play_doc = ed.doc;
    ed_play_room[0] = 0;
    ed_play_from_start = ed_play_narrative = false;
    ed_play_stage = ed_play_tick = NULL;
    ed_play_ready = NULL;
    ed.play_c = ed.entry == ED_ENTRY_C;
    ed.play_entry = ed.entry == ED_ENTRY_SCRIPT ? EdFindAsset("@script.main") : -1;
    ed.paused = false;
    if ((ed.play_entry >= 0 || ed.play_c) && ed.loaded) {
        if (!EdSerialize(&ed.doc, mag_editor_override_text, sizeof(mag_editor_override_text)))
            return EdFail("Oda dosyası 256 KB sınırını aşıyor.");
        strcpy_s(mag_editor_override_name, sizeof(mag_editor_override_name), ed.file);
    }
    ed.playing = true;
    MagDataSession(false);
    ClearError();
    if (!EdGuardStart(width, height)) {
        ed.playing = false;
        mag_editor_override_name[0] = 0;
        return EdFail(ed_guard_text[0] ? ed_guard_text : "Önizleme başlatılamadı.");
    }
    if (MagScriptError()[0]) {
        char text[200];
        sprintf_s(text, sizeof(text), "Script: %.180s", MagScriptError());
        ed.playing = false;
        mag_editor_override_name[0] = 0;
        return EdFail(text);
    }
    return true;
}
static void EdStop(void) {
    ed.playing = ed.paused = ed.play_c = false;
    mag_editor_override_name[0] = 0;
    MagDataSession(false);
    EdDllUnload();
}
// Duraklatilmis oyunda nesne tasima; "Kaynaga yaz" canli konumlari belgeye yazar (ayri ve acik eylem).
static int EdLiveObject(int index) {
    return ed.playing && index >= 0 && index < ed.doc.count &&
                   Here() == (ed.play_entry >= 0 || ed.play_c ? EdRoomHandle(EdFindAsset(ed.file)) : Here())
               ? Find(ed.doc.props[index].name)
               : -1;
}
static bool EdLiveMove(int index, int x, int y) {
    int h = EdLiveObject(index);
    if (h < 0) return EdFail("Nesne oynanan odada yok.");
    return Place(h, (f32)x, (f32)y) || EdFail("Nesne oraya konamaz.");
}
static int EdLiveHit(f32 x, f32 y) {
    int selected = -1;
    for (int i = 0; i < ed.doc.count; ++i) {
        int h = EdLiveObject(i);
        if (h < 0) continue;
        f32 px = Get(h, X), py = Get(h, Y);
        const MagLayoutProp* p = &ed.doc.props[i];
        if (x >= px && x < px + p->w && y >= py - 40 && y < py + p->d) selected = i;
    }
    return selected;
}
static int EdWriteBack(void) {
    if (!ed.playing) {
        EdFail("Önce odayı oynat.");
        return -1;
    }
    MagLayout next = ed.doc;
    int changed = 0;
    for (int i = 0; i < next.count; ++i) {
        int h = EdLiveObject(i);
        if (h < 0) continue;
        int x = (int)lroundf(Get(h, X)), y = (int)lroundf(Get(h, Y));
        if (x != next.props[i].x || y != next.props[i].y) {
            next.props[i].x = x;
            next.props[i].y = y;
            ++changed;
        }
    }
    if (!changed) return 0;
    ed.playing = false;
    bool ok = EdCommit(&next);
    ed.playing = true;
    return ok ? changed : -1;
}
