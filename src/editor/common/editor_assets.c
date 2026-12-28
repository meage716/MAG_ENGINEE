// Content documents share a bounded text-history transaction boundary.
#define EX_BYTES ED_TEXT_BYTES // 27.3b (eskiden ED_TEXT_BYTES)
#define EX_HISTORY 65
typedef struct {
    int kind, anchor, width, height, scale;
    u32 accent;
    char title[128], message[256], button[128];
} ExUI;
typedef struct {
    int asset, at, count;
    bool active;
    char text[EX_BYTES], saved[EX_BYTES], history[EX_HISTORY][EX_BYTES];
    int history_seq[EX_HISTORY]; // ortak geri al sirasi (editor_journal.c)
    MagAnimSet anim;
    char sheet[256];
    ExUI ui;
    int kind;
    MlError diagnostic;
} ExDocument;
static ExDocument ex;
enum { EX_ANIMATION = 1, EX_UI, EX_CODE, EX_DIALOGUE, EX_FONT, EX_SCREEN, EX_TPL };
static void ExScreenDecode(void); // editor_screens.c (21.3)
// Diyalog duzenleyici (editor_dialogue.c, Asama 20.1).
static void ExDlgDecode(void);
static bool ExDlgValidate(const char* text);
static bool ExAtomic(const char* relative, const char* expected, const char* text) {
    wchar_t path[1024] = {0}, temp[1100];
    static char current[EX_BYTES];
    if (!MagEditorAssetPath(relative, path, 1024)) return EdFail("Geçersiz içerik yolu.");
    if (expected) {
        if (!EdRead(path, current, sizeof(current)) || strcmp(current, expected))
            return EdFail("Dosya dışarıdan değişti; kaydetme iptal edildi.");
    } else if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES)
        return EdFail("Dosya zaten var.");
    swprintf_s(temp, 1100, L"%ls.edit-%lu.tmp", path, GetCurrentProcessId());
    HANDLE f = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return EdFail("Geçici dosya oluşturulamadı.");
    DWORD n = (DWORD)strlen(text), written = 0;
    bool ok = WriteFile(f, text, n, &written, NULL) && written == n && FlushFileBuffers(f);
    CloseHandle(f);
    if (ok && expected) ok = EdRead(path, current, sizeof(current)) && !strcmp(current, expected);
    if (ok) ok = MoveFileExW(temp, path, (expected ? MOVEFILE_REPLACE_EXISTING : 0) | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) {
        DeleteFileW(temp);
        return EdFail("Kayıt çakışması/yazma hatası; değişiklikler bellekte korundu.");
    }
    return true;
}
static bool ExHex(char* out, size_t cap, const char* in) {
    static const char h[] = "0123456789ABCDEF";
    size_t n = strlen(in);
    if (n * 2 + 1 > cap) return false;
    for (size_t i = 0; i < n; ++i) {
        unsigned c = (unsigned char)in[i];
        out[i * 2] = h[c >> 4];
        out[i * 2 + 1] = h[c & 15];
    }
    out[n * 2] = 0;
    return true;
}
static bool ExUnhex(char* out, size_t cap, const char* in) {
    size_t n = strlen(in);
    if (n % 2 || n / 2 >= cap) return false;
    for (size_t i = 0; i < n; i += 2) {
        unsigned v = 0;
        for (int j = 0; j < 2; ++j) {
            char c = in[i + j];
            int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return false;
            v = v * 16 + (unsigned)d;
        }
        if (!v) return false;
        out[i / 2] = (char)v;
    }
    out[n / 2] = 0;
    return true;
}
static bool ExQuote(char* out, size_t cap, const char* in) {
    size_t at = 0;
    for (; *in; ++in) {
        unsigned char c = (unsigned char)*in;
        if (c < 32) return false;
        if (at + 3 >= cap) return false;
        if (c == '"' || c == '\\') out[at++] = '\\';
        out[at++] = (char)c;
    }
    out[at] = 0;
    return true;
}
static bool ExUIGenerate(const ExUI* u, char* out, size_t cap) {
    if (u->kind < 0 || u->kind > 2 || u->anchor < 0 || u->anchor > 4 || u->width < 240 || u->width > 1000 || u->height < 280 ||
        u->height > 1000 || u->scale < 75 || u->scale > 200 || u->accent > 0xFFFFFF)
        return EdFail("Panel: genişlik 240..1000, yükseklik 280..1000, ölçek 75..200.");
    MagWidgets previous = mag_widgets;
    MagResetWidgets();
    UIPanel(u->anchor, u->width, u->height);
    MagUIMessage(u->title);
    MagUIMessage(u->message);
    if (u->kind == 2) {
        MagWidgetAdd(2, 2, "Ses", 1);
        MagWidgetAdd(3, 3, "Ses duzeyi", 50);
    } else if (u->kind == 1)
        MagWidgetAdd(1, 2, "Ayarlar", 0);
    MagWidgetAdd(1, 1, u->button, 0);
    bool fits = !MagUIError()[0];
    mag_widgets = previous;
    if (!fits) return EdFail("Metin panele sığmıyor. Paneli büyütün veya metni kısaltın.");
    char a[512], b[1024], c[512], ha[256], hb[512], hc[256];
    if (!ExQuote(a, sizeof(a), u->title) || !ExQuote(b, sizeof(b), u->message) || !ExQuote(c, sizeof(c), u->button) ||
        !ExHex(ha, sizeof(ha), u->title) || !ExHex(hb, sizeof(hb), u->message) || !ExHex(hc, sizeof(hc), u->button) || !a[0] ||
        !b[0] || !c[0])
        return EdFail("Panel metinleri boş veya geçersiz.");
    int n = snprintf(
        out, cap,
        "// MAG_UI 1\n// layout %d %d %d %d %d %u\n// title %s\n// message %s\n// button %s\nbool PanelAccepted=false;\nbool PanelSound=true;\nint PanelVolume=50;\nvoid Game(){\n UIScale(%d); UIAccent(%u);\n UIPanel(%d,%d,%d);\n UIText(\"%s\");\n UIText(\"%s\");\n%s PanelAccepted=UIButton(1,\"%s\");\n UIEnd();\n}\n",
        u->kind, u->anchor, u->width, u->height, u->scale, u->accent, ha, hb, hc, u->scale, u->accent, u->anchor, u->width,
        u->height, a, b,
        u->kind == 2   ? " PanelSound=UIToggle(2,\"Ses\",PanelSound);\n PanelVolume=UISlider(3,\"Ses duzeyi\",PanelVolume);\n"
        : u->kind == 1 ? " UIButton(2,\"Ayarlar\");\n"
                       : "",
        c);
    return n > 0 && (size_t)n < cap;
}
static bool ExUIParse(const char* text, ExUI* u) {
    char a[256], b[512], c[256];
    int count = sscanf_s(text, "// MAG_UI 1\n// layout %d %d %d %d %d %u\n// title %255s\n// message %511s\n// button %255s",
                         &u->kind, &u->anchor, &u->width, &u->height, &u->scale, &u->accent, a, (unsigned)sizeof(a), b,
                         (unsigned)sizeof(b), c, (unsigned)sizeof(c));
    if (count != 9 || !ExUnhex(u->title, sizeof(u->title), a) || !ExUnhex(u->message, sizeof(u->message), b) ||
        !ExUnhex(u->button, sizeof(u->button), c))
        return false;
    static char canonical[EX_BYTES];
    if (!ExUIGenerate(u, canonical, sizeof(canonical))) return false;
    size_t at = 0;
    for (const char* p = text; *p; ++p) {
        if (*p == '\r') continue;
        if (canonical[at++] != *p) return false;
    }
    return canonical[at] == 0;
}
static bool ExCompile(const char* text, MlError* error) {
    MlProgram* p = malloc(sizeof(*p));
    if (!p) return EdFail("Derleyici belleği ayrılamadı.");
    MlHost host = MagScriptHostInfo();
    bool ok = MlCompile(p, text, &host, error);
    if (!ok) MagScriptExplain(error); // betige acilmayan fonksiyonun gerekcesi (27.2)
    if (ok)
        for (int i = 0; i < p->functions_count; ++i)
            if ((!strcmp(p->functions[i].sig.name, "Start") || !strcmp(p->functions[i].sig.name, "Game")) &&
                (p->functions[i].sig.argc || p->functions[i].sig.type != ML_VOID)) {
                ok = MlFail(error, 0, 0, "Start/Game must be void without arguments");
                break;
            }
    free(p);
    if (!ok) {
        snprintf(ed.error, sizeof(ed.error), "%.60s%sSatır %d:%d - %.180s", error->file, error->file[0] ? " " : "", error->line,
                 error->column, EdExplained(error->text));
    }
    return ok;
}
static bool ExValidate(const char* text) {
    MagContentType type = ed.project.entries[ex.asset].type;
    if (type == MAG_CONTENT_TEMPLATE) return EdTemplateValidate(ex.asset, text); // 21.5: zincir, dongu ve alanlar
    if (type == MAG_CONTENT_UI) {
        static char copy[EX_BYTES];
        static MagScreenDef check;
        memset(&check, 0, sizeof(check));
        strcpy_s(check.id, sizeof(check.id), ed.project.entries[ex.asset].id);
        strcpy_s(copy, sizeof(copy), text);
        if (!MagScreenParse(copy, &check)) return EdFail(check.error);
        const char* ref = NULL;
        MagContentType want = MAG_CONTENT_IMAGE;
        for (int k = 0; MagScreenRefAt(&check, k, &ref, &want); ++k) {
            const int a = EdFindAsset(ref);
            if (a >= 0 && ed.project.entries[a].type == want) continue;
            char why[160];
            snprintf(why, sizeof(why), "UI: %s projede yok (%s olmalı).", ref, mag_content_types[want]);
            return EdFail(why);
        }
        char bind[72];
        const MagScreenItem* it = NULL;
        for (int k = 0; MagScreenBindAt(&check, k, bind, &it); ++k)
            if (!strncmp(bind, "GAME.", 5) && MagGameValueId(bind + 5) < 0)
                return EdFail("UI: bind=GAME.ad project.mag'de flag ya da value olmalı.");
        return true;
    }
    if (type == MAG_CONTENT_FONT) {
        static char copy[EX_BYTES];
        static MagFont check;
        memset(&check, 0, sizeof(check));
        strcpy_s(copy, sizeof(copy), text);
        if (!MagFontParse(copy, ed.project.entries[ex.asset].file, &check)) return EdFail(MagFontError());
        if (check.image_ref[0]) {
            int a = EdFindAsset(check.image_ref);
            if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_IMAGE)
                return EdFail("Resimden font: image @image.ad projede kayıtlı bir görsel olmalı.");
        }
        if (check.ttf) {
            u8* data = NULL;
            size_t size = 0;
            bool ok = MagFontReadFile(check.path, &data, &size);
            free(data);
            if (!ok) return EdFail("Font dosyası (file) bulunamadı ya da 16 MiB'dan büyük.");
        }
        if (check.fallback_ref[0] && strcmp(check.fallback_ref, "pixel")) {
            int a = EdFindAsset(check.fallback_ref);
            if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_FONT || a == ex.asset)
                return EdFail("Yedek font projede başka bir font olmalı (ya da pixel).");
        }
        return true;
    }
    if (type == MAG_CONTENT_DIALOGUE) return ExDlgValidate(text);
    if (type == MAG_CONTENT_ANIMATION) {
        static char copy[EX_BYTES], sheet[256];
        static MagAnimSet a;
        strcpy_s(copy, sizeof(copy), text);
        if (!MagParseAnim(copy, &a, sheet)) return EdFail(MagAnimationError());
        int asset = EdFindAsset(sheet);
        if (asset < 0 || ed.project.entries[asset].type != MAG_CONTENT_IMAGE) return EdFail("Projedeki bir görseli seçin.");
        const MagImage* image = MagImageAt(MagLoadImage(sheet));
        if (image && !MagCheckAnimImage(&a, image)) return EdFail(MagAnimationError());
        return true;
    }
    return ExCompile(text, &ex.diagnostic);
}
static void ExDecode(void) {
    if (ex.kind == EX_ANIMATION) {
        static char copy[EX_BYTES];
        strcpy_s(copy, sizeof(copy), ex.text);
        MagParseAnim(copy, &ex.anim, ex.sheet);
    } else if (ex.kind == EX_UI)
        ExUIParse(ex.text, &ex.ui);
    else if (ex.kind == EX_SCREEN)
        ExScreenDecode();
    else if (ex.kind == EX_DIALOGUE)
        ExDlgDecode();
}
static bool ExDirty(void) {
    return ex.active && strcmp(ex.text, ex.saved) != 0;
}
static bool ExCommit(const char* text) {
    if (strlen(text) >= EX_BYTES) return EdFail("İçerik en fazla 256 KB olabilir.");
    if (!ExValidate(text)) return false;
    if (!strcmp(text, ex.text)) return true;
    if (ex.at == EX_HISTORY - 1) {
        memmove(ex.history, ex.history + 1, (EX_HISTORY - 1) * EX_BYTES);
        memmove(ex.history_seq, ex.history_seq + 1, (EX_HISTORY - 1) * sizeof(ex.history_seq[0]));
        --ex.at;
    }
    strcpy_s(ex.text, sizeof(ex.text), text);
    strcpy_s(ex.history[++ex.at], EX_BYTES, text);
    ex.history_seq[ex.at] = ++ed_undo_seq;
    ex.count = ex.at + 1;
    EdJournalDropRedo();
    ExDecode();
    ed.error[0] = 0;
    return true;
}
static bool ExHistory(bool redo) {
    int next = ex.at + (redo ? 1 : -1);
    if (next < 0 || next >= ex.count) return false;
    ex.at = next;
    strcpy_s(ex.text, sizeof(ex.text), ex.history[next]);
    ExDecode();
    return true;
}
static bool ExOpen(int asset) {
    if (asset < 0 || asset >= ed.project.count || ExDirty()) return false;
    MagContent* a = &ed.project.entries[asset];
    if (a->type != MAG_CONTENT_ANIMATION && a->type != MAG_CONTENT_SCRIPT && a->type != MAG_CONTENT_RIG &&
        a->type != MAG_CONTENT_MOTION && a->type != MAG_CONTENT_DIALOGUE && a->type != MAG_CONTENT_FONT &&
        a->type != MAG_CONTENT_UI && a->type != MAG_CONTENT_TEMPLATE)
        return false;
    if (a->type == MAG_CONTENT_FONT) {
        const char* e = strrchr(a->file, '.');
        if (!e || _stricmp(e, ".mag")) return EdFail("Bu font bir tanım dosyası değil: İçerik > Font ekle ile tanım oluşturun.");
    }
    wchar_t path[1024] = {0};
    static char text[EX_BYTES];
    if (!MagEditorAssetPath(a->file, path, 1024) || !EdRead(path, text, sizeof(text))) return EdFail("İçerik okunamadı.");
    memset(&ex, 0, sizeof(ex));
    ex.asset = asset;
    ex.kind = a->type == MAG_CONTENT_ANIMATION  ? EX_ANIMATION
              : a->type == MAG_CONTENT_DIALOGUE ? EX_DIALOGUE
              : a->type == MAG_CONTENT_FONT     ? EX_FONT
              : a->type == MAG_CONTENT_UI       ? EX_SCREEN
              : a->type == MAG_CONTENT_TEMPLATE ? EX_TPL
                                                : EX_CODE;
    if (ex.kind == EX_CODE && ExUIParse(text, &ex.ui)) ex.kind = EX_UI;
    // Invalid scripts remain editable; invalid animation records need the programmer.
    if (ex.kind == EX_ANIMATION && !ExValidate(text)) ex.kind = EX_CODE;
    if (ex.kind == EX_DIALOGUE && !ExValidate(text)) {
        ex.kind = EX_CODE;
    }
    ex.active = true;
    ex.count = 1;
    strcpy_s(ex.text, sizeof(ex.text), text);
    strcpy_s(ex.saved, sizeof(ex.saved), text);
    strcpy_s(ex.history[0], EX_BYTES, text);
    ExDecode();
    return true;
}
static void ExDeleteDraft(void); // editor_journal.c: kaydedilince taslak silinir
static bool ExSave(void) {
    if (!ex.active) return false;
    if (!ExValidate(ex.text)) return false;
    if (!ExDirty()) return true;
    if (!ExAtomic(ed.project.entries[ex.asset].file, ex.saved, ex.text)) return false;
    strcpy_s(ex.saved, sizeof(ex.saved), ex.text);
    ExDeleteDraft();
    ++ed_revision;
    ed.links_stale = true;
    MagDataSession(false);
    EdRefreshLinks();
    ed.error[0] = 0;
    return true;
}
// Replace only matching records: unrelated grips, phases, comments and clips survive.
static bool ExRecord(const char* source, const char* prefix, const char* replacement, char* out) {
    size_t at = 0;
    bool found = false;
    for (const char* p = source; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        const char* q = p;
        while (q < end && (*q == ' ' || *q == '\t')) ++q;
        bool match = (size_t)(end - q) >= strlen(prefix) && !strncmp(q, prefix, strlen(prefix));
        const char* value = match ? replacement : p;
        size_t n = match ? strlen(replacement) : (size_t)(end - p);
        if (at + n + 2 >= EX_BYTES) return false;
        if (!match || !found) {
            memcpy(out + at, value, n);
            at += n;
            out[at++] = '\n';
        }
        if (match) found = true;
        p = *end ? end + 1 : end;
    }
    if (!found && replacement[0]) {
        size_t n = strlen(replacement);
        if (at + n + 2 >= EX_BYTES) return false;
        memcpy(out + at, replacement, n);
        at += n;
        out[at++] = '\n';
    }
    out[at] = 0;
    return true;
}
static bool ExClip(int clip, int row, int column, int count, int fps, bool loop, int width, int height, const char* sheet) {
    if (clip < 0 || clip >= MAG_ANIM_COUNT) return false;
    static char a[EX_BYTES], b[EX_BYTES], line[512], prefix[80];
    snprintf(line, sizeof(line), "sheet %s %d %d", sheet, width, height);
    if (!ExRecord(ex.text, "sheet ", line, a)) return false;
    snprintf(line, sizeof(line), "clip %s %d %d %d %d %s", mag_anim_names[clip], row, column, count, fps, loop ? "loop" : "once");
    snprintf(prefix, sizeof(prefix), "clip %s ", mag_anim_names[clip]);
    return ExRecord(a, prefix, line, b) && ExCommit(b);
}
static bool ExEvent(int clip, int frame, int id, bool remove) {
    if (clip < 0 || clip >= MAG_ANIM_COUNT) return false;
    static char line[128], prefix[128], out[EX_BYTES];
    snprintf(prefix, sizeof(prefix), "event %s %d %d", mag_anim_names[clip], frame, id);
    snprintf(line, sizeof(line), "%s", remove ? "" : prefix);
    // Exact token boundary avoids event 1 matching event 10.
    size_t at = 0;
    bool matched = false;
    for (const char* p = ex.text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        const char* q = p;
        while (q < end && (*q == ' ' || *q == '\t')) ++q;
        size_t len = strlen(prefix);
        bool hit = (size_t)(end - q) >= len && !strncmp(q, prefix, len) &&
                   (q + len == end || q[len] == '\r' || q[len] == ' ' || q[len] == '#');
        if (hit) matched = true;
        if (!hit) {
            size_t n = (size_t)(end - p);
            if (at + n + 2 >= sizeof(out)) return false;
            memcpy(out + at, p, n);
            at += n;
            out[at++] = '\n';
        }
        p = *end ? end + 1 : end;
    }
    if (!remove) {
        size_t n = strlen(line);
        if (at + n + 2 >= sizeof(out)) return false;
        memcpy(out + at, line, n);
        at += n;
        out[at++] = '\n';
    }
    out[at] = 0;
    return (matched || !remove) && ExCommit(out);
}
// Sprite sayfasi duzenleyici (Asama 19.1): sayfa surukleyerek bolunur, klip kareler surukleyerek kurulur, kare suresi
// zaman seridinde kenar surukleyerek, pivot/el/ayak karenin uzerine tiklayarak verilir. Hicbir adimda sayi yazilmaz;
// her islem tek geri alma adimidir ve ilgisiz kayitlar (yorum, grip, olay) korunur.
static const MagImage* ExSheetImage(void) {
    return ex.sheet[0] ? MagImageAt(MagLoadImage(ex.sheet)) : NULL;
}
// total'in want'a en yakin boleni (esitlikte buyuk olan).
static int ExSnapDivisor(int total, int want) {
    int best = total;
    for (int d = 1; d <= total; ++d)
        if (total % d == 0) {
            int a = abs(d - want), b = abs(best - want);
            if (a < b || (a == b && d > best)) best = d;
        }
    return best;
}
// Yeni sayfa icin ilk tahmin: dort yon satiri sigacak kare yuksekligi, ona en yakin genislik.
static void ExGuessSlice(int image_w, int image_h, int* w, int* h) {
    *h = ExSnapDivisor(image_h, image_h >= 96 ? 24 : image_h / 4);
    while (*h > 1 && image_h / *h < 4) *h = ExSnapDivisor(image_h, *h - 1);
    *w = ExSnapDivisor(image_w, *h * 2 / 3 > 0 ? *h * 2 / 3 : 1);
}
// Kayit suzgeci: drop true donen satirlar atilir; digerleri aynen kalir.
typedef bool (*ExDropFn)(char** words, int count, const void* context);
static bool ExFilter(const char* source, ExDropFn drop, const void* context, char* out) {
    size_t at = 0;
    for (const char* p = source; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        size_t n = (size_t)(end - p);
        bool remove = false;
        char row[512];
        if (n < sizeof(row)) {
            memcpy(row, p, n);
            row[n] = 0;
            char* hash = strchr(row, '#');
            if (hash) *hash = 0;
            char* words[8];
            int count = 0;
            char* context_words = NULL;
            for (char* w = strtok_s(row, " \t\r", &context_words); w && count < 8; w = strtok_s(NULL, " \t\r", &context_words))
                words[count++] = w;
            remove = count > 0 && drop(words, count, context);
        }
        if (!remove) {
            if (at + n + 2 >= EX_BYTES) return false;
            memcpy(out + at, p, n);
            at += n;
            out[at++] = '\n';
        }
        p = *end ? end + 1 : end;
    }
    out[at] = 0;
    return true;
}
typedef struct {
    int clip, count;
} ExPrune;
// Klip kisalinca disarda kalan olay, sure, nokta ve (saldiri icin) grip ve evre kayitlari.
static bool ExDropBeyond(char** w, int n, const void* context) {
    const ExPrune* c = context;
    const char* name = mag_anim_names[c->clip];
    if ((!strcmp(w[0], "event") || !strcmp(w[0], "time")) && n >= 3 && !strcmp(w[1], name)) return atoi(w[2]) >= c->count;
    if (!strcmp(w[0], "point") && n >= 5 && !strcmp(w[2], name)) return atoi(w[4]) >= c->count;
    if (!strcmp(w[0], "grip") && n >= 3 && c->clip == MAG_ANIM_ATTACK) return atoi(w[2]) >= c->count;
    if (!strcmp(w[0], "attack_frames") && n >= 3 && c->clip == MAG_ANIM_ATTACK) return atoi(w[1]) + atoi(w[2]) >= c->count;
    return false;
}
static bool ExClipLine(char* out, size_t cap, int clip, int row, int column, int count, int fps, bool loop) {
    return snprintf(out, cap, "clip %s %d %d %d %d %s", mag_anim_names[clip], row, column, count, fps, loop ? "loop" : "once") >
           0;
}
// Bir klibi yeni hucrelere tasir: disarda kalan kayitlar budanir, sonra klip satiri yazilir (cikis 'out').
static bool ExPlaceClip(const char* source, int clip, int row, int column, int count, int fps, bool loop, char* out) {
    static char pruned[EX_BYTES];
    ExPrune prune = {clip, count};
    char line[160], prefix[64];
    if (!ExFilter(source, ExDropBeyond, &prune, pruned)) return false;
    ExClipLine(line, sizeof(line), clip, row, column, count, fps, loop);
    snprintf(prefix, sizeof(prefix), "clip %s ", mag_anim_names[clip]);
    return ExRecord(pruned, prefix, line, out);
}
static bool ExDropOutside(char** w, int n, const void* context) {
    const int* s = context;
    if (!strcmp(w[0], "point") && n >= 7) return atoi(w[5]) > s[0] || atoi(w[6]) > s[1];
    if (!strcmp(w[0], "grip") && n >= 5) return atoi(w[3]) >= s[0] || atoi(w[4]) >= s[1];
    return false;
}
// Sayfayi bol: surukleyerek cizilen ilk karenin olcusu gorselin bolenine oturur. Klipler piksel konumlarina gore yeni
// izgaraya tasinir; sigmayanlar kirpilir.
static bool ExSlice(int width, int height) {
    const MagImage* image = ExSheetImage();
    if (!image) return EdFail("Önce sayfa görselini seçin.");
    if (width < 1 || height < 1) return EdFail("İlk kareyi sürükleyerek çizin.");
    width = ExSnapDivisor(image->width, width);
    height = ExSnapDivisor(image->height, height);
    int columns = image->width / width, rows = image->height / height;
    if (rows < 4) return EdFail("Dört yön satırı sığmalı: kare yüksekliği görselin en fazla dörtte biri olabilir.");
    static char a[EX_BYTES], b[EX_BYTES];
    char line[320];
    snprintf(line, sizeof(line), "sheet %s %d %d", ex.sheet, width, height);
    if (!ExRecord(ex.text, "sheet ", line, a)) return false;
    for (int c = 0; c < MAG_ANIM_COUNT; ++c) {
        const MagAnimClip* k = &ex.anim.clips[c];
        if (!k->defined) continue;
        int row = k->row * ex.anim.height / height, column = k->column * ex.anim.width / width,
            count = k->count * ex.anim.width / width;
        if (count < 1) count = 1;
        if (row + 4 > rows) row = rows - 4;
        if (column >= columns) column = 0;
        if (column + count > columns) count = columns - column;
        if (count > 64) count = 64;
        if (!ExPlaceClip(a, c, row, column, count, k->fps, k->loop, b)) return false;
        memcpy(a, b, strlen(b) + 1);
    }
    // Noktalar ve gripler yeni karenin icinde kalmali.
    int size[2] = {width, height};
    if (!ExFilter(a, ExDropOutside, size, b)) return false;
    return ExCommit(b);
}
// Kareleri surukleyerek klip: ayni satirda c0..c1. Satir secili yonun satiridir; klibin ilk yon satiri ondan hesaplanir.
static bool ExClipCells(int clip, int direction, int c0, int row, int c1) {
    if (clip < 0 || clip >= MAG_ANIM_COUNT || direction < 0 || direction > 3) return false;
    const MagImage* image = ExSheetImage();
    if (!image) return EdFail("Önce sayfa görselini seçin.");
    int columns = image->width / ex.anim.width, rows = image->height / ex.anim.height;
    if (c0 > c1) {
        int t = c0;
        c0 = c1;
        c1 = t;
    }
    if (c0 < 0 || c1 >= columns || row < 0 || row >= rows) return EdFail("Sürükleme sayfanın dışında.");
    int first = row - direction;
    if (first < 0 || first + 4 > rows)
        return EdFail("Bu satır seçili yön için uygun değil: yön sırası aşağı, sol, sağ, yukarı (dört satır).");
    if (c1 - c0 + 1 > 64) return EdFail("Bir klip en fazla 64 kare olabilir.");
    const MagAnimClip* k = &ex.anim.clips[clip];
    int fps = k->defined ? k->fps : 8;
    bool loop = k->defined ? k->loop : clip <= MAG_ANIM_RUN;
    static char out[EX_BYTES];
    return ExPlaceClip(ex.text, clip, first, c0, c1 - c0 + 1, fps, loop, out) && ExCommit(out);
}
// Kare suresi (ms, 10'un kati). Klibin esit suresine (+-5 ms) donerse kayit silinir.
static int ExFrameMs(int clip, int frame) {
    const MagAnimClip* k = &ex.anim.clips[clip];
    return k->ms[frame] ? k->ms[frame] : (int)(1000.0f / (f32)k->fps + 0.5f);
}
static bool ExDropTime(char** w, int n, const void* context) {
    const int* c = context;
    return !strcmp(w[0], "time") && n >= 3 && !strcmp(w[1], mag_anim_names[c[0]]) && atoi(w[2]) == c[1];
}
static bool ExFrameTime(int clip, int frame, int ms) {
    if (clip < 0 || clip >= MAG_ANIM_COUNT || !ex.anim.clips[clip].defined || frame < 0 || frame >= ex.anim.clips[clip].count)
        return EdFail("Önce klibin karelerini seçin.");
    int same = (int)(1000.0f / (f32)ex.anim.clips[clip].fps + 0.5f);
    ms = abs(ms - same) <= 5 ? same : (ms + 5) / 10 * 10;
    if (ms < 10) ms = 10;
    if (ms > 10000) ms = 10000;
    static char a[EX_BYTES];
    char line[96], prefix[64];
    int key[2] = {clip, frame};
    if (!ExFilter(ex.text, ExDropTime, key, a)) return false;
    if (ms == same) return ExCommit(a);
    snprintf(line, sizeof(line), "time %s %d %d", mag_anim_names[clip], frame, ms);
    snprintf(prefix, sizeof(prefix), "time %s %d ", mag_anim_names[clip], frame);
    static char b[EX_BYTES];
    return ExRecord(a, prefix, line, b) && ExCommit(b);
}
// Nokta (pivot/el/ayak) karenin pikselinde. all: klibin bu yonundeki butun karelere (ilk kare + ozel kareler silinir).
typedef struct {
    int kind, clip, direction, frame;
    bool all;
} ExPointKey;
static bool ExDropPoint(char** w, int n, const void* context) {
    const ExPointKey* k = context;
    if (strcmp(w[0], "point") || n < 5) return false;
    return !strcmp(w[1], mag_point_names[k->kind]) && !strcmp(w[2], mag_anim_names[k->clip]) &&
           !strcmp(w[3], mag_direction_names[k->direction]) && (k->all || atoi(w[4]) == k->frame);
}
static bool ExPoint(int kind, int clip, int direction, int frame, int x, int y, bool all, bool remove) {
    if (kind < 0 || kind >= MAG_POINT_COUNT || clip < 0 || clip >= MAG_ANIM_COUNT || direction < 0 || direction > 3 ||
        !ex.anim.clips[clip].defined || frame < 0 || frame >= ex.anim.clips[clip].count)
        return EdFail("Önce klibin karesini seçin.");
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > ex.anim.width) x = ex.anim.width;
    if (y > ex.anim.height) y = ex.anim.height;
    ExPointKey key = {kind, clip, direction, frame, all};
    static char a[EX_BYTES];
    if (!ExFilter(ex.text, ExDropPoint, &key, a)) return false;
    if (remove) return ExCommit(a);
    size_t at = strlen(a);
    int n = snprintf(a + at, EX_BYTES - at, "point %s %s %s %d %d %d\n", mag_point_names[kind], mag_anim_names[clip],
                     mag_direction_names[direction], all ? 0 : frame, x, y);
    if (n < 0 || at + (size_t)n >= EX_BYTES) return false;
    return ExCommit(a);
}
// Yeni animasyon: secili gorselden; izgara tahmin edilir (sonra surukleyerek duzeltilir), bekleme klibi ilk kare.
static int ExNewAnimation(const char* name, int image) {
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    if (image < 0 || image >= ed.project.count || ed.project.entries[image].type != MAG_CONTENT_IMAGE) {
        EdFail("Önce içerik listesinde sayfa görselini seçin.");
        return -1;
    }
    char sheet[80];
    snprintf(sheet, sizeof(sheet), "@%s", ed.project.entries[image].id);
    const MagImage* picture = MagImageAt(MagLoadImage(sheet));
    if (!picture) {
        EdFail("Görsel okunamadı.");
        return -1;
    }
    if (picture->height < 4) {
        EdFail("Görsel dört yön satırı için çok küçük.");
        return -1;
    }
    int w, h;
    ExGuessSlice(picture->width, picture->height, &w, &h);
    char id[64], file[96], body[512];
    snprintf(id, sizeof(id), "anim.%s", name);
    snprintf(file, sizeof(file), "animations/%s.animag", name);
    snprintf(
        body, sizeof(body),
        "MAG_ANIM 1\n# Editörde oluşturuldu. Sayfayı bölmek için ilk kareyi sürükleyin; klip için kareleri sürükleyin.\nsheet %s %d %d\nclip idle 0 0 1 4 loop\n",
        sheet, w, h);
    return EdRegisterContent(MAG_CONTENT_ANIMATION, id, file, body, NULL);
}
