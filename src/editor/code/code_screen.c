// Yazilimci rolu ekrani (Asama 25.8). Ustte dosya (main.magc, src/game/*.c|h), Kaydet (Ctrl+S) ve Denetle; solda kod
// (satir numarali; olukta tik kesme noktasi; hata satiri kirmizi, durulan satir sari); sagda dort sekme: Hatalar (tikla
// satira git; derleme, calisirken ve C derleme hatalari), Hata ayikla (kesme noktalari, durulan satir ve o karenin satir
// izi, Devam/Adim, betik degiskenleri, oyun degerleri, Watch), API (katalogdan ara, imza/ornek, imlece ekle), Sablonlar
// (hazir olaylar projenin adlariyla). Onizleme oyunu girisinden calistirir. Model: editor_code.c.
static void ShSettingsSave(void); // shell.c (disaridaki editor tercihi)
static void CmScreen(ShRect r); // code_map.c (27.5g)
static struct {
    EdCodeFile files[32];
    int file_count, file;
    unsigned listed, loaded;
    char text[SH_AREA_BYTES], saved[SH_AREA_BYTES];
    int caret; // son imlec (bayt), sekmeye gecince ekleme yeri
    int tab;
    EdCodeError errors[32];
    int error_count, error_line;
    bool building, unreadable; // unreadable: dosya okunamadi; kaydetme kapali (yarim metin dosyayi keserdi)
    char query[64];
    int api_sel, trace_sel, seen_hits, hit_line;
    f32 side_scroll, side_content;
    char status[240];
    char object_query[48]; // 25.8+: Nesneler sekmesinde ara
    ULONGLONG checked, mtime; // dosya disarida (Visual Studio) degisince yeniden okunur
    int view; // 27.5g: 0 kod haritasi (varsayilan), 1 kod alani
    bool finding; // Ctrl+F: kodda arama satiri
    char find[64];
    int find_at, find_count, find_index;
} cdv = {.file = 0, .listed = 0xFFFFFFFFu, .loaded = 0xFFFFFFFFu, .tab = 4, .api_sel = -1, .trace_sel = -1};
static void CdStatus(bool ok, const char* text) { strncpy_s(cdv.status, sizeof(cdv.status), ok ? text : EdExplained(ed.error), _TRUNCATE); }
static uint64_t CdId(void) { return ShId("cd.code", 0); }
#include "code_complete.c" // yazarken acilan oneri listesi ve imza (Eksikler 19)
// Yazilan metin (alan odaktaysa calisma kopyasi).
static const char* CdLive(void) { return sha.id == CdId() ? sha.text : cdv.text; }
static bool CdDirty(void) { return strcmp(CdLive(), cdv.saved) != 0; }
static ULONGLONG CdFileTime(const wchar_t* path);
static void CdLoad(int file) {
    if (file < 0 || file >= cdv.file_count) return;
    if (sha.id == CdId()) sha.id = 0, shu.focus = 0;
    sh_code.scroll = 0, sh_code.found_a = sh_code.found_b = 0;
    cdv.file = file;
    cdv.text[0] = cdv.saved[0] = 0;
    // Okunamayan (ya da alana sigmayan) dosya yarim gosterilmez: kaydetmek dosyayi keserdi.
    cdv.unreadable = !EdCodeRead(&cdv.files[file], cdv.text, sizeof(cdv.text));
    if (!cdv.unreadable) strcpy_s(cdv.saved, sizeof(cdv.saved), cdv.text);
    else cdv.text[0] = 0, CdStatus(true, "Dosya okunamadı ya da çok büyük (256 KB üstü): dışarıdaki editörde aç.");
    cdv.error_count = 0, cdv.error_line = 0, cdv.caret = 0;
    cdv.loaded = ed_revision;
    cdv.mtime = CdFileTime(cdv.files[file].path); // kendi okumamiz "disarida degisti" sayilmaz
}
static void CdList(void) { // dosya listesi (proje degisince yenilenir; acik dosya adiyla bulunur)
    char open[64] = "";
    if (cdv.file >= 0 && cdv.file < cdv.file_count) strcpy_s(open, sizeof(open), cdv.files[cdv.file].name);
    cdv.file_count = EdCodeFiles(cdv.files, 32);
    for (int i = 0; open[0] && i < cdv.file_count; ++i)
        if (!strcmp(cdv.files[i].name, open)) cdv.file = i;
}
// Baska ekrandan (sorunlar, kullanimlar, Ctrl+P): betik ya da C dosyasini acar, satira gider. Yazilan kod once kaydedilir.
static bool CdSave(void);
static bool CdGoToFile(const char* name, int line) {
    if (cdv.listed != ed_revision || !cdv.file_count) CdList();
    for (int i = 0; i < cdv.file_count; ++i) {
        if (strcmp(cdv.files[i].name, name)) continue;
        if (i != cdv.file || !cdv.saved[0]) {
            if (cdv.file >= 0 && cdv.file < cdv.file_count && !cdv.unreadable && cdv.saved[0] && CdDirty()) (void)CdSave();
            CdLoad(i);
        }
        cdv.view = 1;
        if (line > 0) sh_code.goto_line = line;
        return true;
    }
    return false;
}
static void CdCheck(void) {
    const EdCodeFile* f = &cdv.files[cdv.file];
    cdv.error_count = EdCodeCheck(f, CdLive(), cdv.errors, 32);
    if (!f->magc) {
        cdv.building = EdDllBuild(false);
        CdStatus(cdv.building, "C derleniyor (arka planda)...");
        return;
    }
    cdv.error_line = cdv.error_count ? cdv.errors[0].line : 0;
    if (cdv.error_count) cdv.tab = 0, sh_code.goto_line = cdv.error_line;
    CdStatus(true, cdv.error_count ? "Hata var: satıra gidildi." : "Kod derlendi, hata yok.");
}
static bool CdSave(void) {
    if (cdv.file < 0 || cdv.file >= cdv.file_count || cdv.unreadable) return false;
    if (sha.id == CdId()) strcpy_s(cdv.text, sizeof(cdv.text), sha.text);
    if (!EdCodeWrite(&cdv.files[cdv.file], cdv.text)) return CdStatus(false, ""), false;
    strcpy_s(cdv.saved, sizeof(cdv.saved), cdv.text);
    cdv.loaded = ed_revision;
    cdv.mtime = CdFileTime(cdv.files[cdv.file].path); // kendi kaydimiz "disarida degisti" sayilmaz (yeniden okuma imleci kaydirirdi)
    CdCheck();
    if (!cdv.error_count && cdv.files[cdv.file].magc) CdStatus(true, "Kaydedildi; önizleme yeni kodla sürüyor.");
    return true;
}
// Imlecin yerine (alan odakta degilse son imlece) metin ekler ve o satira gider.
static void CdInsert(const char* s, bool at_end) {
    if (sha.id == CdId()) {
        cdv.caret = sha.caret;
        strcpy_s(cdv.text, sizeof(cdv.text), sha.text);
        sha.id = 0, shu.focus = 0;
    }
    size_t n = strlen(cdv.text), k = strlen(s);
    size_t at = at_end ? n : (size_t)(cdv.caret < 0 ? 0 : cdv.caret > (int)n ? (int)n : cdv.caret);
    if (n + k + 1 >= sizeof(cdv.text)) {
        EdFail("Kod dosyası dolu.");
        CdStatus(false, "");
        return;
    }
    memmove(cdv.text + at + k, cdv.text + at, n - at + 1);
    memcpy(cdv.text + at, s, k);
    int line = 1;
    for (size_t i = 0; i < at; ++i) line += cdv.text[i] == '\n';
    sh_code.goto_line = line + (s[0] == '\n');
}
static void CdGo(int line) {
    if (line > 0) sh_code.goto_line = line;
}
static ULONGLONG CdFileTime(const wchar_t* path) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    return GetFileAttributesExW(path, GetFileExInfoStandard, &a) ? ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime : 0;
}
// Imlecin satiri (1'den).
static bool CdWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
static int CdCaretLine(void) {
    const char* text = CdLive();
    int line = 1, at = sha.id == CdId() ? sha.caret : cdv.caret;
    for (int i = 0; i < at && text[i]; ++i) line += text[i] == '\n';
    return line;
}
// Olayin tanimina git: dosyasi acilir (gerekirse once kaydedilir), satira gidilir.
static bool CdGoToFunction(const char* function) {
    EdScanEvents();
    int e = EdEventIndex(function);
    if (e < 0) return EdFail("Olay kodda yok.");
    wchar_t want[1024], have[1024];
    if (!GetFullPathNameW(ed_events[e].path, 1024, want, NULL)) return EdFail("Dosya yolu bulunamadı.");
    for (int i = 0; i < cdv.file_count; ++i)
        if (GetFullPathNameW(cdv.files[i].path, 1024, have, NULL) && !_wcsicmp(want, have)) {
            if (i != cdv.file) {
                if (CdDirty()) (void)CdSave();
                CdLoad(i);
            }
            CdGo(ed_events[e].line);
            return true;
        }
    return EdFail("Olayın dosyası kod listesinde yok.");
}
// Disaridaki editorde ac (Visual Studio, VS Code, Not Defteri): once kaydedilir, imlecin satirinda acilir.
static bool CdOpenOutside(void) {
    if (CdDirty() && !CdSave()) return false;
    return EdOpenLocation(cdv.files[cdv.file].path, CdCaretLine());
}
// --- Sag panel ---
static void CdErrors(AnRows* L) {
    const ShTheme* t = &shu.theme;
    AnHead(L, "HATALAR");
    int shown = 0;
    if (MagScriptError()[0] && cdv.files[cdv.file].magc) {
        char text[260];
        snprintf(text, sizeof(text), "Çalışırken, satır %d: %.200s", mag_script_error.line, MagScriptError());
        if (AnBtn(L, "cd.rterr", 0, text, false)) CdGo(mag_script_error.line);
        ++shown;
    }
    for (int i = 0; i < cdv.error_count; ++i) {
        char text[260];
        snprintf(text, sizeof(text), "Satır %d: %.220s", cdv.errors[i].line, cdv.errors[i].text);
        if (AnBtn(L, "cd.err", i, text, cdv.errors[i].line == cdv.error_line)) cdv.error_line = cdv.errors[i].line, CdGo(cdv.errors[i].line);
        ++shown;
    }
    if (!shown) AnInfo(L, cdv.building ? "C derleniyor..." : "Hata yok. Kaydet (Ctrl+S) kodu denetler.");
    (void)t;
}
static void CdDebug(AnRows* L) {
    bool magc = cdv.files[cdv.file].magc;
    AnHead(L, "KESME NOKTALARI");
    if (!magc) AnInfo(L, "C kodunda kesme noktası Visual Studio ile; burada oyun dili (main.magc).");
    for (int i = 0; i < mag_script_break_count; ++i) {
        char text[64];
        snprintf(text, sizeof(text), "Satır %d   (tıkla: git · olukta tık: kaldır)", mag_script_breaks[i]);
        if (AnBtn(L, "cd.bp", i, text, mag_script_breaks[i] == cdv.hit_line)) CdGo(mag_script_breaks[i]);
    }
    if (magc && !mag_script_break_count) AnInfo(L, "Satır numarasının yanına tıkla: o satır çalışınca önizleme durur.");
    if (cdv.hit_line && sh_pv.paused) {
        AnHead(L, "DURDU");
        AnInfo(L, mag_script_break_text);
        ShRect r = AnNext(L);
        if (AnShown(L, r)) {
            f32 w = (r.w - ShDp(6)) / 2;
            ShRect a = {r.x, r.y, w, r.h}, b = {r.x + w + ShDp(6), r.y, w, r.h};
            ShFieldSeen(ShId("cd.cont", 0), a);
            ShFieldSeen(ShId("cd.step", 0), b);
            if (LoRowButton(ShId("cd.cont", 0), a, "▶ Devam", false)) ShPvPause(false), cdv.hit_line = 0;
            if (LoRowButton(ShId("cd.step", 0), b, "Bir kare", false)) ShPvStep();
        }
        int n = MagScriptTraceCount();
        if (n) AnInfo(L, "Bu karede çalışan satırlar (değerleriyle):");
        for (int i = 0; i < n && i < 40; ++i) {
            const char* row = mag_script_trace[i].text;
            if (AnBtn(L, "cd.tr", i, row, i == cdv.trace_sel)) {
                cdv.trace_sel = i;
                const char* colon = strchr(row, ':');
                CdGo(colon ? atoi(colon + 1) : 0);
            }
        }
    }
    static char lines[80][96];
    if (!sh_pv.running) {
        AnInfo(L, "Önizleme çalışınca değişkenler ve oyun değerleri burada.");
        return;
    }
    int n = EdCodeGlobals(lines, 80);
    AnHead(L, "BETİK DEĞİŞKENLERİ");
    for (int i = 0; i < n; ++i) AnInfo(L, lines[i]);
    if (!n) AnInfo(L, "(genel değişken yok)");
    n = EdCodeGameValues(lines, 80);
    AnHead(L, "OYUN DEĞERLERİ VE WATCH");
    for (int i = 0; i < n; ++i) AnInfo(L, lines[i]);
    if (!n) AnInfo(L, "(bayrak, değer ya da Watch yok)");
}
static void CdApi(AnRows* L) {
    AnTxt(L, "cd.q", 0, "Ara", cdv.query, sizeof(cdv.query));
    static int hits[400];
    int n = EdApiSearch(cdv.query, hits, 400);
    if (cdv.api_sel >= 0) {
        const EdApiEntry* e = &ed_api[cdv.api_sel];
        AnHead(L, e->name);
        AnInfo(L, e->signature);
        ShRect r = AnNext(L);
        r.h = ShDp(52);
        AnGrow(L, r.h - ShDp(26));
        if (AnShown(L, r)) ShTextWrap(SH_FONT_BODY, r, 12, shu.theme.text, e->summary, 3);
        AnInfo(L, e->parameters);
        AnInfo(L, e->returns);
        char example[300];
        snprintf(example, sizeof(example), "Örnek: %.280s", e->example);
        AnInfo(L, example);
        if (AnBtn(L, "cd.add", 0, "İmlece ekle", false)) {
            char line[400];
            snprintf(line, sizeof(line), "%s\n", e->example);
            CdInsert(line, false);
            CdStatus(true, "Örnek eklendi; değerleri değiştir.");
        }
        AnHead(L, "SONUÇLAR");
    }
    char count[48];
    snprintf(count, sizeof(count), "%d fonksiyon", n);
    AnInfo(L, count);
    for (int i = 0; i < n && i < 120; ++i) {
        char row[200];
        snprintf(row, sizeof(row), "%s — %.150s", ed_api[hits[i]].name, ed_api[hits[i]].summary);
        if (AnBtn(L, "cd.api", i, row, hits[i] == cdv.api_sel)) cdv.api_sel = hits[i], L->scroll = 0, cdv.side_scroll = 0;
    }
}
// Oyundaki butun nesneler (odalara gore) ve olaylari: tikla koduna git, VS ile dista ac, olayi yoksa ekle.
static void CdObjects(AnRows* L) {
    static EdCodeObject objects[ED_CODE_OBJECTS];
    static unsigned listed = 0xFFFFFFFFu;
    static int n;
    if (listed != ed_revision) listed = ed_revision, n = EdCodeObjects(objects, ED_CODE_OBJECTS);
    AnTxt(L, "cd.objq", 0, "Ara", cdv.object_query, sizeof(cdv.object_query));
    static const char* types[4] = {"nesne", "yaratık", "alan", "kapı"};
    static const char* add_kind[4] = {"use", "death", "enter", ""};
    static const char* add_word[4] = {"Kullan", "Olum", "Gir", ""};
    int room = -1, shown = 0;
    for (int i = 0; i < n; ++i) {
        EdCodeObject* o = &objects[i];
        if (cdv.object_query[0] && !EdApiHas(o->name, cdv.object_query) && !(o->events && EdApiHas(o->event[0].function, cdv.object_query))) continue;
        if (o->room != room) room = o->room, AnHead(L, ed.project.entries[room].id);
        ++shown;
        for (int k = 0; k < o->events; ++k) {
            char text[160];
            snprintf(text, sizeof(text), "%s (%s) · %s → %s", o->name, types[o->type], EdRuleTriggerLabel(o->event[k].kind), o->event[k].function);
            ShRect r = AnNext(L);
            if (!AnShown(L, r)) continue;
            f32 vs = ShDp(34);
            ShRect go = {r.x, r.y, r.w - vs - ShDp(4), r.h}, out = {r.x + r.w - vs, r.y, vs, r.h};
            ShFieldSeen(ShId("cd.obj", i * 8 + k), go);
            ShFieldSeen(ShId("cd.objvs", i * 8 + k), out);
            if (LoRowButton(ShId("cd.obj", i * 8 + k), go, text, false)) CdStatus(CdGoToFunction(o->event[k].function), "Olayın koduna gidildi.");
            if (LoSmallButton(ShId("cd.objvs", i * 8 + k), out, "VS")) {
                EdScanEvents();
                int e = EdEventIndex(o->event[k].function);
                CdStatus(e >= 0 && EdOpenLocation(ed_events[e].path, ed_events[e].line), "Dışarıda açıldı.");
            }
        }
        if (!o->events && o->type == ED_CODE_OBJECT_DOOR) {
            char text[120];
            snprintf(text, sizeof(text), "%s · olay yok (seviye ekranında kapının Kullanınca alanı)", o->name);
            AnInfo(L, text);
        }
        if (!o->events && o->type != ED_CODE_OBJECT_DOOR) {
            char text[160];
            snprintf(text, sizeof(text), "%s (%s) · + %s olayı ekle", o->name, types[o->type], EdRuleTriggerLabel(add_kind[o->type]));
            if (AnBtn(L, "cd.objadd", i, text, false)) { // odaya bagla, koda bos olay ekle, ona git
                char fn[64];
                LiSuggest(o->name, add_word[o->type], fn, sizeof(fn));
                bool ok = (ed.loaded && ed.asset == o->room) || (!EdDirty() && EdOpenRoom(o->room));
                if (ok) {
                    EdStructureRefresh();
                    if (o->type == ED_CODE_OBJECT_AREA) {
                        ok = false;
                        for (int a = 0; a < ed_area_count; ++a)
                            if (!strcmp(ed_areas[a].name, o->name)) {
                                EdArea next = ed_areas[a];
                                strcpy_s(next.enter, sizeof(next.enter), fn);
                                ok = EdSetArea(a, &next);
                            }
                    } else
                        ok = EdSetLink(o->name, add_kind[o->type], fn);
                    ok = ok && EdSave();
                }
                if (ok) {
                    bool dry = ed_open_dry;
                    if (CdDirty()) (void)CdSave();
                    ed_open_dry = true; // kod editorde acilir, disarida degil
                    ok = EdGoToEvent(fn);
                    ed_open_dry = dry;
                    cdv.listed = 0xFFFFFFFFu; // dosya yeniden okunur
                    cdv.loaded = 0xFFFFFFFFu;
                }
                if (ok) {
                    cdv.file_count = EdCodeFiles(cdv.files, 32);
                    cdv.listed = ed_revision;
                    ok = CdGoToFunction(fn);
                    if (ok) {
                        CdLoad(cdv.file);
                        (void)CdGoToFunction(fn);
                    }
                }
                char m[160];
                snprintf(m, sizeof(m), "Olay eklendi ve bağlandı: %s", fn);
                CdStatus(ok, m);
                return;
            }
        }
    }
    if (!shown) AnInfo(L, n ? "Aramaya uyan nesne yok." : "Odalarda nesne yok.");
}
static void CdTemplates(AnRows* L) {
    AnHead(L, "HAZIR OLAYLAR");
    AnInfo(L, "Tıkla: olay dosyanın sonuna eklenir (projenin eşya/oda/ses adlarıyla).");
    for (int k = 0; k < ED_CODE_TEMPLATES; ++k)
        if (AnBtn(L, "cd.tpl", k, ed_code_templates[k].label, false)) {
            static char text[1024];
            char name[64];
            if (EdCodeTemplateText(k, cdv.files[cdv.file].magc, text, sizeof(text), name, sizeof(name))) {
                CdInsert(text, true);
                char m[160];
                snprintf(m, sizeof(m), "Olay eklendi: %s. Kaydet, sonra seviye ekranında bir nesneye bağla.", name);
                CdStatus(true, m);
            } else
                CdStatus(false, "");
        }
    AnHead(L, "KISAYOLLAR");
    AnInfo(L, "Ctrl+S kaydet ve denetle · Tab dört boşluk · olukta tık kesme noktası");
}
// Kodda arama (Ctrl+F): step 0 yazarken (bulundugu yerden), +1 sonraki, -1 onceki; basa/sona sarar. Buyuk/kucuk harf ayrimi yok.
static void CdFind(int step) {
    const char* s = cdv.text;
    const int n = (int)strlen(cdv.find), len = (int)strlen(s);
    cdv.find_count = cdv.find_index = 0;
    sh_code.found_a = sh_code.found_b = 0;
    if (!n) return;
    int first = -1, last = -1, before = -1, after = -1, at = -1;
    for (int i = 0; i + n <= len; ++i) {
        if (_strnicmp(s + i, cdv.find, (size_t)n)) continue;
        ++cdv.find_count;
        if (first < 0) first = i;
        last = i;
        if (i < cdv.find_at) before = i;
        if (i >= cdv.find_at + (step > 0) && after < 0) after = i;
    }
    if (!cdv.find_count) return;
    at = step < 0 ? (before >= 0 ? before : last) : (after >= 0 ? after : first);
    for (int i = 0; i <= at; ++i) cdv.find_index += !_strnicmp(s + i, cdv.find, (size_t)n);
    cdv.find_at = at;
    sh_code.found_a = at, sh_code.found_b = at + n, sh_code.reveal = at + 1;
}
static void CdFindClose(bool to_code) { // bulunan yer secili olarak koda donulur
    cdv.finding = false;
    if (to_code) shu.focus = CdId();
    else sh_code.found_a = sh_code.found_b = 0;
}
// Arama satiri. Donus: kapladigi yukseklik.
static f32 CdFindBar(ShRect r) {
    const ShTheme* t = &shu.theme;
    const uint64_t id = ShId("cd.find", 0);
    const f32 h = ShDp(30), b = ShDp(26);
    if (shu.focus == id) { // tuslar yazi kutusundan once
        ShInput* in = &shu.in;
        if (in->enter) CdFind(in->shift ? -1 : 1), in->enter = false;
        if (in->escape) {
            in->escape = false;
            CdFindClose(true);
            return 0;
        }
    }
    ShRect box = {r.x, r.y, fmaxf(ShDp(120), fminf(ShDp(320), r.w - 3 * b - ShDp(130))), h - ShDp(2)};
    ShFieldSeen(id, box);
    if (ShTextBox(id, box, cdv.find, sizeof(cdv.find), "Kodda ara")) CdFind(0);
    f32 x = box.x + box.w + ShDp(6);
    char count[32] = "";
    if (cdv.find[0]) sprintf_s(count, sizeof(count), cdv.find_count ? "%d / %d" : "yok", cdv.find_index, cdv.find_count);
    ShPvLine((ShRect){x, r.y, ShDp(76), h}, 12, cdv.find[0] && !cdv.find_count ? t->danger : t->dim, count);
    x += ShDp(80);
    ShRect prev = {x, r.y + ShDp(1), b, b}, next = {x + b + ShDp(2), r.y + ShDp(1), b, b}, close = {x + 2 * b + ShDp(8), r.y + ShDp(1), b, b};
    if (ShButtonIcon(ShId("cd.fprev", 0), prev, SHI_CHEVRON_UP, NULL, SH_BUTTON_QUIET, false)) CdFind(-1);
    if (ShButtonIcon(ShId("cd.fnext", 0), next, SHI_CHEVRON_DOWN, NULL, SH_BUTTON_QUIET, false)) CdFind(1);
    if (ShButtonIcon(ShId("cd.fclose", 0), close, SHI_CLOSE, NULL, SH_BUTTON_QUIET, false)) CdFindClose(false);
    return h + ShDp(4);
}
static void CdScreen(ShRect r) {
    const ShTheme* t = &shu.theme;
    if (cdv.listed != ed_revision) {
        char keep[64] = "";
        if (cdv.file >= 0 && cdv.file < cdv.file_count) strcpy_s(keep, sizeof(keep), cdv.files[cdv.file].name);
        cdv.file_count = EdCodeFiles(cdv.files, 32);
        cdv.listed = ed_revision;
        int found = 0;
        for (int i = 0; i < cdv.file_count; ++i)
            if (!strcmp(cdv.files[i].name, keep)) found = i;
        static char disk[SH_AREA_BYTES];
        bool same_file = cdv.loaded != 0xFFFFFFFFu && found == cdv.file;
        if (cdv.file_count && (!same_file || (!CdDirty() && EdCodeRead(&cdv.files[found], disk, sizeof(disk)) && strcmp(disk, cdv.saved))))
            CdLoad(found); // ilk acilis ya da dosya disarida degisti (kaydedilmemis yazi korunur)
        else
            cdv.file = found;
    }
    if (!cdv.file_count) {
        const f32 w = fminf(ShDp(460), r.w - ShDp(20)), x = r.x + (r.w - w) * 0.5f, y = r.y + r.h * 0.25f;
        ShTextIn(SH_FONT_BOLD, (ShRect){x, y, w, ShDp(28)}, 16, t->text, "Projede oyun kodu yok", SH_ALIGN_CENTER);
        ShTextWrap(SH_FONT_BODY, (ShRect){x, y + ShDp(32), w, ShDp(40)}, 13, t->dim, "Ana betik oyunun girişidir: ilk odayı açar, kuralların buraya yazılır. Kod yazmadan da çalışır; olaylar ve davranışlar Seviye ekranında kurulur.", 3);
        const ShRect add = {x + w * 0.5f - ShDp(110), y + ShDp(92), ShDp(220), ShDp(36)};
        ShFieldSeen(ShId("cd.newmain", 0), add);
        if (ShButton(ShId("cd.newmain", 0), add, "Ana betiği oluştur", SH_BUTTON_PRIMARY)) {
            if ((!EdDirty() || EdLvSave()) && EdNewMainScript() >= 0) cdv.listed = ed_revision - 1, ShToast("main.magc hazır.");
            else ShToast(ed.error);
        }
        return;
    }
    if (cdv.building) { // C: arka plan derlemesi (onizleme de yoklayabilir: sonuc ed_dll.last)
        int k = ed_dll.building ? EdDllPoll() : ed_dll.last;
        if (k) {
            cdv.building = false;
            cdv.error_count = EdCodeBuildErrors(cdv.files[cdv.file].name, cdv.errors, 32);
            cdv.error_line = cdv.error_count ? cdv.errors[0].line : 0;
            if (cdv.error_count) cdv.tab = 0, CdGo(cdv.error_line);
            CdStatus(k > 0, k > 0 ? "C derlendi; önizleme yeni DLL ile." : "");
        }
    }
    if (shu.in.save) {
        shu.in.save = false;
        (void)CdSave();
    }
    if (GetTickCount64() - cdv.checked > 700) { // disaridaki editorde (Visual Studio) kaydedildi mi
        cdv.checked = GetTickCount64();
        ULONGLONG now = CdFileTime(cdv.files[cdv.file].path);
        if (cdv.mtime && now != cdv.mtime && !CdDirty()) {
            int keep = CdCaretLine();
            CdLoad(cdv.file);
            CdStatus(true, "Dosya dışarıda değişti: yeniden okundu.");
            CdGo(keep);
        }
        cdv.mtime = now;
    }
    // Yeni kesme noktasi durmasi: hata ayiklama sekmesi ve satir.
    if (sh_pv.break_hits != cdv.seen_hits) {
        cdv.seen_hits = sh_pv.break_hits;
        cdv.hit_line = EdCodeBreakLine();
        cdv.tab = 1, cdv.trace_sel = -1, cdv.side_scroll = 0, cdv.view = 1;
        CdGo(cdv.hit_line);
    }
    if (!sh_pv.paused) cdv.hit_line = 0;
    // Ust serit: gorunum (Kod haritasi | Kod), sonra kod alaninin dugmeleri.
    f32 h = ShDp(28), x = r.x;
    {
        static const char* views[2] = {"Kod haritası", "Kod"};
        for (int i = 0; i < 2; ++i) {
            f32 w = ShTabWidth(views[i]);
            ShRect tab = {x, r.y, w, h};
            ShFieldSeen(ShId("cd.view", i), tab);
            if (ShTab(ShId("cd.view", i), tab, views[i], cdv.view == i)) cdv.view = i;
            x += w + ShDp(2);
        }
        x += ShDp(10);
    }
    if (cdv.view == 0) { // kod haritasi: disaridaki editor secimi ve haritanin kendisi
        if (shu.in.find) shu.focus = ShId("cm.q", 0), shu.in.find = false;
        char label[48];
        snprintf(label, sizeof(label), "Kod dışarıda: %s", ed_code_editor_names[ed_code_editor]);
        int chosen = -1;
        ShRect pick = {x, r.y, ShDp(230), h};
        if (pick.x + pick.w <= r.x + r.w &&
            ShFieldChoice(ShId("cd.editor", 0), pick, "", label, ed_code_editor_names, ED_CODE_EDITORS, &chosen) && chosen >= 0) {
            ed_code_editor = chosen;
            ShSettingsSave();
        }
        CmScreen((ShRect){r.x, r.y + h + ShDp(8), r.w, r.h - h - ShDp(8)});
        return;
    }
    static const char* names[32];
    static char labels[32][72];
    for (int i = 0; i < cdv.file_count; ++i) snprintf(labels[i], 72, "%s%s", cdv.files[i].name, i == cdv.file && CdDirty() ? " •" : ""), names[i] = labels[i];
    int picked = -1;
    if (ShFieldChoice(ShId("cd.file", 0), (ShRect){x, r.y, ShDp(240), h}, "", names[cdv.file], names, cdv.file_count, &picked) && picked >= 0 &&
        picked != cdv.file) {
        if (CdDirty()) (void)CdSave();
        CdLoad(picked);
    }
    x += ShDp(246);
    ShRect save = {x, r.y, ShDp(110), h}, check = {x + ShDp(114), r.y, ShDp(110), h};
    ShFieldSeen(ShId("cd.save", 0), save);
    ShFieldSeen(ShId("cd.check", 0), check);
    if (ShButton(ShId("cd.save", 0), save, "Kaydet", CdDirty() ? SH_BUTTON_PRIMARY : 0)) (void)CdSave();
    if (LoRowButton(ShId("cd.check", 0), check, cdv.files[cdv.file].magc ? "Denetle" : "Derle", false)) CdCheck();
    x += ShDp(232);
    { // disaridaki editor: Visual Studio'da ac (tercih listesi yaninda)
        char label[48];
        snprintf(label, sizeof(label), "%s'da aç", ed_code_editor_names[ed_code_editor]);
        if (ed_code_editor == ED_CODE_NOTEPAD) snprintf(label, sizeof(label), "Not Defteri'nde aç");
        ShRect open = {x, r.y, ShDp(170), h}, pick = {x + ShDp(172), r.y, ShDp(26), h};
        if (open.x + open.w + pick.w + ShDp(4) <= r.x + r.w) {
            ShFieldSeen(ShId("cd.open", 0), open);
            if (LoRowButton(ShId("cd.open", 0), open, label, false)) CdStatus(CdOpenOutside(), "Dışarıdaki editörde açıldı (kaydettiğinde burası yeniler).");
            int chosen = -1;
            if (ShFieldChoice(ShId("cd.editor", 0), pick, "", "", ed_code_editor_names, ED_CODE_EDITORS, &chosen) && chosen >= 0) {
                ed_code_editor = chosen;
                ShSettingsSave();
            }
            x += open.w + pick.w + ShDp(8);
        }
    }
    ShPvLine((ShRect){x, r.y, r.x + r.w - x, h}, 12, cdv.status[0] ? 0xE5C07B : t->dim,
             cdv.status[0] ? cdv.status : "Kodu yaz, Ctrl+S kaydeder ve denetler. Önizleme yeni kodla sürer.");
    // Kod alani.
    f32 top = r.y + h + ShDp(8), sw = fmaxf(ShDp(300), r.w * 0.36f);
    sw = ShInnerSplit(5, (ShRect){r.x, top, r.w, r.y + r.h - top}, sw, ShDp(8), true); // kenardan surukle
    ShRect area = {r.x, top, r.w - sw - ShDp(8), r.y + r.h - top};
    if (shu.in.find) { // Ctrl+F: secili sozcukle basla
        shu.in.find = false;
        const int a = sha.anchor < sha.caret ? sha.anchor : sha.caret, b = sha.anchor < sha.caret ? sha.caret : sha.anchor;
        if (sha.id == CdId()) {
            cdv.find_at = a;
            if (b > a && b - a < (int)sizeof(cdv.find) && !memchr(sha.text + a, '\n', (size_t)(b - a)))
                sprintf_s(cdv.find, sizeof(cdv.find), "%.*s", b - a, sha.text + a);
            strcpy_s(cdv.text, sizeof(cdv.text), sha.text); // yazilan metin alanda kalir (kaydedilmemis isareti durur)
            sha.id = 0;
        }
        cdv.finding = true;
        shu.focus = ShId("cd.find", 0);
        CdFind(0);
    }
    if (cdv.finding) {
        const f32 used = CdFindBar(area);
        area.y += used, area.h -= used;
    }
    sh_code.mark_count = 0;
    if (cdv.files[cdv.file].magc)
        for (int i = 0; i < mag_script_break_count && i < 32; ++i) sh_code.marks[sh_code.mark_count++] = mag_script_breaks[i];
    sh_code.error_line = cdv.error_line;
    sh_code.hit_line = cdv.hit_line;
    ShFieldSeen(CdId(), area);
    // 27.5c sag tik: kes/kopyala/yapistir/tumunu sec (bir sonraki karede metin alanina tus olarak), API'de ara, kesme noktasi.
    static int cd_inject; // 1 kes 2 kopyala 3 yapistir 4 tumunu sec
    if (cd_inject) {
        shu.focus = CdId();
        shu.in.cut = cd_inject == 1, shu.in.copy = cd_inject == 2, shu.in.paste = cd_inject == 3, shu.in.select_all = cd_inject == 4;
        cd_inject = 0;
    }
    if (ShHover(area) && shu.in.rpressed) {
        static const char* items[10] = {"Kes\tCtrl+X", "Kopyala\tCtrl+C", "Yapıştır\tCtrl+V", "Tümünü seç\tCtrl+A", "-",
                                        "API'de ara (imleçteki ad)", "Bu satıra kesme noktası", "-", "Kaydet\tCtrl+S", "Denetle"};
        ShFieldMenuOpen(ShId("cd.cmenu", 0), shu.in.mx, shu.in.my, items, 10);
        shu.in.rpressed = false;
    }
    {
        int chosen = -1;
        if (ShFieldMenuPicked(ShId("cd.cmenu", 0), &chosen)) {
            if (chosen >= 0 && chosen <= 3) cd_inject = chosen + 1;
            else if (chosen == 5) { // imlecteki kelime
                int a = cdv.caret, b = cdv.caret, n = (int)strlen(cdv.text);
                while (a > 0 && CdWordChar(cdv.text[a - 1])) --a;
                while (b < n && CdWordChar(cdv.text[b])) ++b;
                snprintf(cdv.query, sizeof(cdv.query), "%.*s", b - a < 63 ? b - a : 63, cdv.text + a);
                cdv.tab = 2, cdv.side_scroll = 0, cdv.api_sel = -1;
                CdStatus(true, cdv.query[0] ? "API panelinde arandı." : "İmleç bir adın üstünde değil.");
            } else if (chosen == 6) {
                if (cdv.files[cdv.file].magc) {
                    int line = CdCaretLine();
                    bool on = ScriptBreak(line);
                    char m[80];
                    snprintf(m, sizeof(m), on ? "Kesme noktası: satır %d." : "Kesme noktası kaldırıldı: satır %d.", line);
                    CdStatus(true, m);
                } else
                    CdStatus(true, "C kodunda kesme noktası yok (Visual Studio ile ayıklanır).");
            } else if (chosen == 8) (void)CdSave();
            else if (chosen == 9) CdCheck();
        }
    }
    CcInput(CdId());
    const int result = ShTextArea(CdId(), area, cdv.text, sizeof(cdv.text), 14, SH_AREA_MULTILINE | SH_AREA_CODE, "Kod");
    CcDraw(CdId(), area, result == SH_AREA_EDIT);
    if (sha.id == CdId()) cdv.caret = sha.caret;
    if (sh_code.clicked_line > 0) { // olukta tik: kesme noktasi
        if (cdv.files[cdv.file].magc) {
            bool on = ScriptBreak(sh_code.clicked_line);
            char m[80];
            snprintf(m, sizeof(m), on ? "Kesme noktası: satır %d (önizleme orada durur)." : "Kesme noktası kaldırıldı: satır %d.", sh_code.clicked_line);
            CdStatus(true, m);
        } else
            CdStatus(true, "C kodunda kesme noktası yok (Visual Studio ile ayıklanır).");
        sh_code.clicked_line = 0;
    }
    // Sag panel.
    ShRect side = {area.x + area.w + ShDp(8), top, sw, area.h};
    static const char* tabs[6] = {"Hatalar", "Ayıkla", "API", "Şablon", "Nesneler", "Dünya"};
    static const int order[6] = {4, 0, 1, 5, 2, 3}; // Nesneler basta
    f32 tx = side.x, th = ShDp(28);
    ShFill((ShRect){side.x, side.y + th - 1, side.w, 1}, t->border);
    for (int j = 0; j < 6; ++j) {
        int i = order[j];
        f32 w = ShTabWidth(tabs[i]);
        if (tx + w > side.x + side.w) break;
        ShFieldSeen(ShId("cd.tab", i), (ShRect){tx, side.y, w, th});
        if (ShTab(ShId("cd.tab", i), (ShRect){tx, side.y, w, th}, tabs[i], cdv.tab == i)) {
            if (cdv.tab != i) cdv.side_scroll = 0;
            cdv.tab = i;
        }
        tx += w + ShDp(1);
    }
    ShRect panel = {side.x, side.y + th + ShDp(6), side.w, side.h - th - ShDp(6)};
    if (cdv.tab == 5) { // calisma anindaki degerler, gecmisleri ve nedenleri (28.7)
        WvPanel(panel);
        return;
    }
    ShFillRound(panel, 6, t->panel_alt);
    ShRect inner = ShInset(panel, 8);
    if (ShHover(inner) && shu.in.wheel) cdv.side_scroll -= shu.in.wheel * ShDp(60);
    if (cdv.side_scroll > cdv.side_content - inner.h) cdv.side_scroll = cdv.side_content - inner.h;
    if (cdv.side_scroll < 0) cdv.side_scroll = 0;
    AnRows L = {inner, inner.y, ShDp(24), cdv.side_scroll};
    if (cdv.tab == 0) CdErrors(&L);
    else if (cdv.tab == 1) CdDebug(&L);
    else if (cdv.tab == 2) CdApi(&L);
    else if (cdv.tab == 3) CdTemplates(&L);
    else CdObjects(&L);
    cdv.side_content = L.y - inner.y;
}
