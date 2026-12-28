// Eksikler 15 (28.8): yapay zeka icin paket. Oynanan oyundan, nesneden, varliktan, sorundan ve bot bulgusundan menuyle acilir;
// metinde ilgili kod, dosya, deger ve nedenler vardir, bilgisayarin klasor yollari yoktur, sonundaki JSON gecerlidir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,sh_pv.status,ed_export.title);return 1;}}while(0)
static GameOffscreenBuffer t;
static ShInput none;
static void Frame(void) { ShFrame(&t, &none, 1.0f); }
static void PressAt(f32 x, f32 y, bool right) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    ShFrame(&t, &in, 1.0f);
    if (right) in.rpressed = in.rdown = true;
    else in.pressed = in.down = true;
    ShFrame(&t, &in, 1.0f);
    in.pressed = in.down = in.rpressed = in.rdown = false;
    if (!right) in.released = true;
    ShFrame(&t, &in, 1.0f);
}
static void Press(ShRect r) { PressAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false); }
static void RightClick(ShRect r) { PressAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, true); }
static ShRect At(const char* key, int index) { return ShFieldRect(ShId(key, index)); }
static void Type(const char* text) {
    ShInput in = none;
    in.inside = true;
    for (; *text; ++text) in.chars[in.char_count++] = (unsigned char)*text;
    ShFrame(&t, &in, 1.0f);
}
static void Shot(const wchar_t* name) {
    Frame();
    u32* q = (u32*)t.memory;
    for (int i = 0; i < t.width * t.height; ++i) q[i] |= 0xFF000000u;
    AseSavePng(name, q, t.width, t.height);
}
static void Clean(const wchar_t* folder) {
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
}
static bool Put(int asset, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdWriteText(path, text);
}
static bool Tick(int steps, bool use) {
    static GameInput in;
    for (int i = 0; i < steps; ++i) {
        memset(&in, 0, sizeof(in));
        in.focused = true;
        if (use && !i) in.e.pressed = in.e.is_down = true;
        sh_pv.focus = true;
        (void)ShPvTick(&in, 1.0 / 60.0);
        if (!sh_pv.running) return false;
    }
    return true;
}
static bool Has(const char* text) { return ed_export.text && strstr(ed_export.text, text) != NULL; }
// Kucuk JSON denetimi: metin gecerli mi. Donus: degerin sonu ya da NULL.
static const char* Json(const char* p, int depth) {
    while (isspace((unsigned char)*p)) ++p;
    if (depth > 12) return NULL;
    if (*p == '"') {
        for (++p; *p && *p != '"'; ++p) {
            if ((unsigned char)*p < 32) return NULL;
            if (*p == '\\' && !strchr("\"\\nt", *++p)) return NULL;
        }
        return *p ? p + 1 : NULL;
    }
    if (*p == '{' || *p == '[') {
        const char close = *p == '{' ? '}' : ']';
        for (++p;; ++p) {
            while (isspace((unsigned char)*p)) ++p;
            if (*p == close) return p + 1;
            if (close == '}') {
                if (*p != '"' || (p = Json(p, depth + 1)) == NULL) return NULL;
                while (isspace((unsigned char)*p)) ++p;
                if (*p++ != ':') return NULL;
            }
            if ((p = Json(p, depth + 1)) == NULL) return NULL;
            while (isspace((unsigned char)*p)) ++p;
            if (*p == close) return p + 1;
            if (*p != ',') return NULL;
        }
    }
    if (*p == '-' || isdigit((unsigned char)*p)) {
        for (++p; isdigit((unsigned char)*p) || *p == '.';) ++p;
        return p;
    }
    return NULL;
}
static bool JsonOk(const char* text) {
    const char* end = Json(text, 0);
    while (end && isspace((unsigned char)*end)) ++end;
    return end && !*end;
}
static bool Leaks(const char* text) { // bilgisayarin yollari metinde olmamali
    char path[1100], other[1100];
    WideCharToMultiByte(CP_UTF8, 0, mag_editor_root, -1, path, sizeof(path), NULL, NULL);
    strcpy_s(other, sizeof(other), path);
    for (char* c = other; *c; ++c)
        if (*c == '\\') *c = '/';
    char user[256] = "", folder[300] = "";
    GetEnvironmentVariableA("USERNAME", user, sizeof(user));
    if (user[0]) snprintf(folder, sizeof(folder), "\\%s\\", user);
    return strstr(text, path) || strstr(text, other) || (folder[0] && strstr(text, folder));
}
static char clip[ED_EXPORT_BYTES];
static void Clip(const char* text) { strcpy_s(clip, sizeof(clip), text); }
static int MenuIndex(const char* label) { // acik menude satirin sirasi
    for (int i = 0; i < shf.count; ++i)
        if (!strncmp(shf.items[i], label, strlen(label))) return i;
    return -1;
}
static bool MenuPick(const char* label) {
    const int i = MenuIndex(label);
    if (i < 0) return false;
    Press(At("sh.menu", i));
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-export-%lu", base, GetCurrentProcessId());
    Clean(folder);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("kapi_acildi", true) && EdAddGameName("para", false));
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    const int start = EdFindAsset("@room.start"), script = EdFindAsset("@script.main"), item = EdFindAsset("@item.anahtar");
    CHECK(start >= 0 && script >= 0 && item >= 0);
    CHECK(Put(start, "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 900 700 222B32 280 510\nprop jale 400 200 40 24 AA8855\n"
                     "prop sandik 300 500 60 40 886633\non sandik use Al\n"));
    CHECK(Put(script, "void Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n// Al(): sandigi acar\nevent Al() {\n    AddItem(ITEM_ANAHTAR, 1);\n"
                      "    Set(GAME, PARA, Get(GAME, PARA) + 5);\n    if (Get(GAME, KAPI_ACILDI) > 0) { Say(\"Çok\"); }\n    Set(GAME, KAPI_ACILDI, 1);\n}\nevent Baska() { Say(\"baska\"); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(start));
    mag_project = ed.project;
    t.width = 1700, t.height = 1000, t.pitch = 1700 * 4;
    t.memory = calloc(1700 * 1000, 4);
    CHECK(t.memory);
    none.mx = none.my = -1;
    sh_clip_set = Clip;
    ShSettingsLoad();
    sh.preview = SH_PREVIEW_WINDOW;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_TEST;
    // 1) Oynanan an: Dunya panelinde sag tik. Deger, neden ve onu yazan fonksiyonun tamami pakettedir.
    test_view.tab = TS_TAB_WORLD;
    Frame(), Frame();
    CHECK(sh_pv.running || ShPvStart());
    CHECK(Tick(20, false) && Tick(10, true));
    wpan.view = 1, Frame(), Frame();
    ShRect row = {0};
    for (int i = 0; i < ed_world_now.count && row.w < 10; ++i) row = At("wv.flow", i);
    CHECK(row.w > 10);
    RightClick(row), Frame();
    CHECK(MenuPick("Bu anı yapay zekâ"));
    Frame(), Frame();
    CHECK(shw.open == SHW_EXPORT && ed_export.kind == ED_EX_MOMENT && ed_export.size > 500 && !ed_export.cut);
    Shot(L"build\\export-moment.png");
    CHECK(Has("- Oda: start") && Has("para = 5") && Has("anahtar = 1") && Has("Açık bayraklar: kapi_acildi"));
    CHECK(Has("sandik kullanılınca → Al") && Has("event Al() {") && Has("Set(GAME, KAPI_ACILDI, 1);\n}\n") && !Has("event Baska()"));
    CHECK(Has("### room.start") && Has("on sandik use Al") && Has("`bool AddItem(") + Has("AddItem(") > 0 && Has("Kodda geçen motor fonksiyonları"));
    CHECK(!Leaks(ed_export.text) && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, ed_export.text, -1, NULL, 0) > 0);
    // 2) Soru yazilir, parca kapatilir; metin hemen yenilenir.
    Press(At("exp.ask", 0));
    Type("Neden para bes artiyor?");
    Frame(), Frame();
    CHECK(Has("**Soru:** Neden para bes artiyor?"));
    CHECK(At("exp.part", ED_EXP_FILES).w > 10);
    Press(At("exp.part", ED_EXP_FILES)), Frame();
    CHECK(ed_export.off[ED_EXP_FILES] && !Has("### room.start") && Has("event Al() {") && Has("Neden para"));
    Press(At("exp.part", ED_EXP_FILES)), Frame();
    CHECK(Has("### room.start"));
    // 3) Kopyala ve kaydet: pano, .md ve gecerli .json.
    Press(At("exp.copy", 0)), Frame();
    CHECK(ed_export.saved[0] && !strcmp(clip, ed_export.text) && strstr(ed_export.saved, "build/ai/"));
    CHECK(EdBotsPath(L"build\\ai", path));
    char* text = malloc(ED_EXPORT_BYTES);
    CHECK(text);
    {
        wchar_t file[1400], name[260];
        MultiByteToWideChar(CP_UTF8, 0, strrchr(ed_export.saved, '/') + 1, -1, name, 260);
        swprintf_s(file, 1400, L"%ls\\%ls", path, name);
        CHECK(EdRead(file, text, ED_EXPORT_BYTES) && !strcmp(text, ed_export.text));
        wcscpy_s(wcsrchr(file, L'.'), 6, L".json");
        CHECK(EdRead(file, text, ED_EXPORT_BYTES) && JsonOk(text) && !Leaks(text));
        CHECK(strstr(text, "\"values\": {\"para\": 5}") && strstr(text, "\"flags\": {\"kapi_acildi\": 1}") && strstr(text, "\"kind\": \"moment\""));
    }
    Press(At("panel.close", 0)), Frame();
    CHECK(shw.open == SHW_NONE && !ed_export.open);
    // 4) Nesne: seviyede sag tik. Bagli olayin kodu, odanin dosyasi; oyunun hali girmez.
    sh.role = SH_ROLE_LEVEL, sh.selected_asset = start, lv.mode = LV_MODE_OBJECTS;
    Frame(), Frame(), Frame();
    PressAt(lv.canvas_rect.x + (330 - lv.pan_x) * lv.zoom, lv.canvas_rect.y + (520 - lv.pan_y) * lv.zoom, true), Frame();
    CHECK(!strcmp(lm.name, "sandik") && MenuPick("Yapay zekâ için paketle"));
    Frame(), Frame();
    CHECK(shw.open == SHW_EXPORT && ed_export.kind == ED_EX_OBJECT && Has("room.start odasındaki sandik") && Has("event Al() {") && Has("on sandik use Al") && !Has("## Oyunun hâli"));
    CHECK(At("exp.part", ED_EXP_STATE).w <= 0 || ed_export.kind == ED_EX_OBJECT);
    Press(At("panel.close", 0)), Frame();
    // 5) Varlik: listeden sag tik. Kullanildigi yerler ve kullanan fonksiyon.
    sh.role = SH_ROLE_LEVEL, lv.mode = LV_MODE_DATA;
    EdExportAsset(item);
    Frame(), Frame();
    CHECK(shw.open == SHW_EXPORT && Has("## Nerede kullanılıyor") && Has("AddItem(ITEM_ANAHTAR, 1);") && Has("### item.anahtar") && Has("`main.magc`"));
    Press(At("panel.close", 0)), Frame();
    // 6) Sorun: Sorunlar penceresinde sag tik; satir ve cevresi isaretli.
    CHECK(Put(start, "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 900 700 222B32 280 510\nprop sandik 300 500 60 40 886633\ntalk sandik @dialogue.yok\non sandik use Al\n"));
    ed.links_stale = true, EdRefreshLinks();
    CHECK(ed_problem_count > 0);
    ShPanelOpen(SHW_PROBLEMS), Frame(), Frame();
    CHECK(At("problem.row", 0).w > 10);
    Shot(L"build\\export-problems.png");
    RightClick(At("problem.row", 0)), Frame();
    CHECK(MenuPick("Yapay zekâ için paketle"));
    Frame(), Frame();
    CHECK(shw.open == SHW_EXPORT && ed_export.kind == ED_EX_PROBLEM && Has("## Ne oldu") && Has("dialogue.yok"));
    Shot(L"build\\export-problem.png");
    Press(At("panel.close", 0)), Frame();
    // 7) Bot bulgusu: an once oynatilir, sonra paket yazilir; tohum JSON'da.
    CHECK(Put(start, "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 900 700 222B32 280 510\nprop sandik 300 500 60 40 886633\non sandik use Al\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(start));
    mag_project = ed.project;
    sh.role = SH_ROLE_TEST, test_view.tab = 0;
    Frame(), Frame();
    EdBotFinding* f = &ed_bots.found[0];
    memset(f, 0, sizeof(*f));
    f->seed = 7, f->step = 120, f->steps = 600, f->style = 0;
    strcpy_s(f->kind, sizeof(f->kind), "stuck"), strcpy_s(f->message, sizeof(f->message), "C:\\Users\\deneme \"tirnak\""), strcpy_s(f->room, sizeof(f->room), "room.start");
    ed_bots.found_count = 1;
    test_view.sel = 0, Frame(), Frame();
    TsExport(f);
    for (int i = 0; i < 400 && (sh_pv.bot || SaveBusy()); ++i) (void)ShPvTick(NULL, 1.0 / 60.0), Frame();
    Frame(), Frame();
    CHECK(shw.open == SHW_EXPORT && !sh_pv.bot && !ed_export.wait && Has("## Nasıl tekrarlanır") && Has("Tohum 7") && Has("## Oyunun hâli"));
    CHECK(EdExportSave());
    {
        const char* json = strstr(ed_export.text, "```json\n");
        CHECK(json);
        strcpy_s(text, ED_EXPORT_BYTES, json + 8);
        char* end = strstr(text, "```");
        CHECK(end);
        *end = 0;
        CHECK(JsonOk(text) && strstr(text, "\"seed\": 7") && strstr(text, "\\\"tirnak\\\""));
    }
    CHECK(shu.overflow == 0);
    // 8) Sinir: cok buyuk veri bellegi tasirmaz, kesildigini soyler.
    ed_export.size = ED_EXPORT_BYTES - 40, ed_export.cut = false;
    memset(ed_export.text, 'x', ed_export.size), ed_export.text[ed_export.size] = 0;
    EdExOut("%s", "bu satir kirk bayttan uzun olsun diye uzatilmis bir metindir");
    CHECK(ed_export.cut && ed_export.size < ED_EXPORT_BYTES && !ed_export.text[ed_export.size]);
    free(text), free(t.memory);
    ShPvStop();
    Clean(folder);
    fprintf(stderr, "PASS: %d checks\n", checks);
    return 0;
}
