// UI bilesenleri ve oge agaci (28.4): 'component true' dosyasi, 'use' satiri (yalniz farklar), editorde bilesen yap / kullan /
// ayir / dondur, ad degisince kullanan ekranlar; grupla, coz, sirala, baska panele koy, kopyala; tuvalde cerceve, Shift, cizgiye
// yapisma, cift tik; ogeler sekmesi, goz, kilit; ok tuslariyla gezinme ve denetimi; oyunda bilesenin dugmesi calisir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,uiv.status,Error());return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static char text[262144];
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static ShInput At(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true;
    in.mx = x, in.my = y;
    return in;
}
static void ClickWith(f32 x, f32 y, bool shift, bool twice) {
    ShInput in = At(x, y);
    in.shift = shift;
    Frame(&in);
    for (int k = 0; k < (twice ? 2 : 1); ++k) {
        in.pressed = in.down = true, in.double_click = k == 1, in.released = false;
        Frame(&in);
        in.pressed = in.down = in.double_click = false, in.released = true;
        Frame(&in);
    }
    Frame(&none);
}
static void Click(f32 x, f32 y) { ClickWith(x, y, false, false); }
static void RClick(f32 x, f32 y) {
    ShInput in = At(x, y);
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
    Frame(&none);
}
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1, bool shift, bool alt) {
    ShInput in = At(x0, y0);
    in.shift = shift, in.alt = alt;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    in.mx = (x0 + x1) * 0.5f, in.my = (y0 + y1) * 0.5f;
    Frame(&in);
    in.mx = x1, in.my = y1;
    Frame(&in);
    Frame(&in);
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static ShRect Field(const char* key, int index) {
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    for (f32 y = 0; r.w <= 0 && y < 6000; y += 120) {
        uiv.form_scroll = y;
        Frame(&none);
        r = ShFieldRect(ShId(key, index));
        if (uiv.form_scroll < y - 1) break;
    }
    return r;
}
static bool Press(const char* key, int index) {
    ShRect r = Field(key, index);
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (!strncmp(shf.items[i], part, strlen(part))) {
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            if (r.w <= 0) return false;
            Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
            return true;
        }
    fprintf(stderr, "listede yok: %s (%d oge)\n", part, shf.count);
    return false;
}
static bool Shot(const wchar_t* path) {
    u32* m = target.memory;
    Frame(&none);
    for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
    if (shu.overflow) fprintf(stderr, "tasan: %s\n", shu.overflow_text);
    return AseSavePng(path, m, target.width, target.height) && !shu.overflow;
}
static bool Read(const char* ref) {
    wchar_t path[1024];
    const int a = EdFindAsset(ref);
    return a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text));
}
static bool Has(const char* ref, const char* part) { return Read(ref) && strstr(text, part); }
static int OgeNo(const char* name) {
    for (int i = 0; i < ed_ui.def.count; ++i)
        if (!strcmp(ed_ui.def.item[i].name, name)) return i;
    return -1;
}
static MagScreenRect Abs(const char* name) { return EdUiAbs(&ed_ui.def, OgeNo(name)); }
static bool Same(MagScreenRect a, MagScreenRect b) { return fabsf(a.x - b.x) < 1.1f && fabsf(a.y - b.y) < 1.1f && a.w == b.w && a.h == b.h; }
static MagScreenDef def;
static bool Parse(const char* body) {
    static char copy[8000];
    snprintf(copy, sizeof(copy), "MAG_SCREEN 1\n%s", body);
    memset(&def, 0, sizeof(def));
    strcpy_s(def.id, sizeof(def.id), "ui.deneme");
    return MagScreenParse(copy, &def);
}
static int DefItem(const char* name) {
    for (int i = 0; i < def.count; ++i)
        if (!strcmp(def.item[i].name, name)) return i;
    return -1;
}
static GameInput input;
static GameOffscreenBuffer game;
static bool Step(int key) {
    memset(&input, 0, sizeof(input));
    input.focused = true;
    if (key >= 0) input.keys[key].pressed = input.keys[key].is_down = true;
    return Engine_Step(&input) && Engine_Draw(&game) && !Error()[0];
}
static const char* Focus(void) {
    const MagScreenDef* d = MagScreenDefOf(mag_screen.asset[mag_screen.count - 1]);
    return d && mag_screen.focus[mag_screen.count - 1] >= 0 ? d->item[mag_screen.focus[mag_screen.count - 1]].name : "";
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-bilesen-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("altin", false) && EdAddGameName("acik", true));

    // --- 1) Dosya: bilesen ve yerleri.
    const char* card = "MAG_SCREEN 1\ncomponent true\npanel kart 0 0 300 120 anchor=center\n"
                       "text ad 12 8 200 24 parent=kart anchor=top-left text=\"Başlık\" color=FFFFFF\n"
                       "button git 12 60 160 40 parent=kart anchor=top-left text=\"Git\" action=close tip=\"Kapatır\"\n";
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.kart", "screens/kart.mag", card, NULL) >= 0);
    CHECK(EdUiIsComponent(EdFindAsset("@ui.kart")));
    mag_project = ed.project;
    MagScreensReset();
    CHECK(Parse("panel zemin 0 0 900 500 anchor=center\nuse k1 @ui.kart 20 30 parent=zemin ad.text=\"Birinci\"\nuse k2 @ui.kart 20 170 parent=zemin git.action=quit git.tip=\"\" fill=203040 show=GAME.acik\n"));
    CHECK(def.count == 7 && def.uses == 2 && DefItem("k1") == 1 && DefItem("k1_ad") == 2 && DefItem("k2_git") == 6);
    CHECK(def.item[2].parent == 1 && def.item[1].parent == 0 && def.item[5].parent == 4 && def.item[1].w == 300 && def.item[1].x == 20);
    CHECK(!strcmp(def.item[2].text, "Birinci") && !strcmp(def.item[5].text, "Başlık") && !strcmp(def.item[6].action, "quit") && !def.item[6].tip[0]);
    CHECK(def.item[4].fill && !def.item[1].fill && !strcmp(def.item[4].show, "GAME.acik") && !strcmp(def.item[3].tip, "Kapatır"));
    { // ceviri anahtari: degismeyen yazi bilesenin, degisen bu ekranin
        char key[128];
        MagScreenKey(&def, &def.item[2], 0, key, sizeof(key));
        CHECK(!strcmp(key, "ui.deneme/k1_ad/text") || strstr(key, "k1_ad"));
        MagScreenKey(&def, &def.item[5], 0, key, sizeof(key));
        CHECK(strstr(key, "ui.kart") && strstr(key, "ad") && !strstr(key, "k2"));
    }
    CHECK(!Parse("use k1 @ui.yok 0 0\n") && !Parse("use k1 @ui.kart 0\n") && !Parse("use k1 @ui.kart 0 0 ad.x=9\n") && !Parse("text k1_ad 0 0 9 9\nuse k1 @ui.kart 0 0\n"));
    CHECK(!Parse("component true\nuse k1 @ui.kart 0 0\n"));
    CHECK(Parse("use k1 @ui.kart 0 0 yok.text=\"x\"\n") && !strcmp(def.lost, "k1.yok"));
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.ic", "screens/ic.mag", "MAG_SCREEN 1\ncomponent true\npanel p 0 0 200 200\nuse k @ui.kart 0 0 parent=p\n", NULL) >= 0);
    mag_project = ed.project;
    MagScreensReset();
    CHECK(!Parse("use k1 @ui.ic 0 0\n") && EdDeleteContent(EdFindAsset("@ui.ic"), true, true));

    // --- 2) Editor: yazici yalniz farklari yazar; okunan ile yazilan ayni.
    const char* menu = "MAG_SCREEN 1\nmodal true\nback true\npanel zemin 0 0 900 500 anchor=center\n"
                       "text baslik 40 20 300 30 parent=zemin anchor=top-left text=\"Menü\"\n"
                       "button b1 40 80 200 40 parent=zemin anchor=top-left text=\"Bir\" action=close\n"
                       "button b2 60 150 200 40 parent=zemin anchor=top-left text=\"İki\" action=quit\n"
                       "button b3 40 260 200 40 parent=zemin anchor=top-left text=\"Üç\" action=add:GAME.altin=5\n";
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.menu", "screens/menu.mag", menu, NULL) >= 0 && EdRegisterContent(MAG_CONTENT_UI, "ui.harita", "screens/harita.mag", "MAG_SCREEN 1\nback true\npanel p 0 0 600 400 anchor=center\n", NULL) >= 0);
    const int screen = EdFindAsset("@ui.menu"), other = EdFindAsset("@ui.harita"), kart = EdFindAsset("@ui.kart");
    CHECK(EdUiOpen(screen));
    int k = EdUiUse(kart, OgeNo("zemin"), 500, 80);
    CHECK(k == 5 && ed_ui.def.count == 8 && ed_ui.def.uses == 1 && !strcmp(ed_ui.def.item[k].name, "kart") && Has("@ui.menu", "\nuse kart @ui.kart 500 80 parent=zemin") && !strstr(text, "kart_ad"));
    CHECK(EdUiSet(k + 1, "text", "Ayarlar") && EdUiSet(k + 2, "tip", "") && EdUiSet(k + 2, "action", "open:@ui.harita"));
    CHECK(Has("@ui.menu", " ad.text=\"Ayarlar\"") && strstr(text, " git.tip=\"\"") && strstr(text, " git.action=\"open:@ui.harita\"") && !strstr(text, "git.text"));
    CHECK(EdUiChanged(k + 1) && EdUiChanged(k + 2) && !EdUiChanged(k));
    CHECK(!EdUiBox(k + 1, 1, 1, 50, 20) && strstr(ed.error, "bileşenin kendisinde") && !EdUiSet(k, "w", "50") && !EdUiSet(k + 1, "name", "baska"));
    CHECK(EdUiBox(k, 520, 100, 300, 120) && Has("@ui.menu", "\nuse kart @ui.kart 520 100"));
    CHECK(EdUiSet(k, "name", "ayar") && OgeNo("ayar_git") == k + 2 && Has("@ui.menu", "\nuse ayar @ui.kart") && EdUiChanged(k + 2));
    CHECK(EdUiRevert(k + 2) && !strcmp(ed_ui.def.item[k + 2].action, "close") && !Has("@ui.menu", "git."));
    CHECK(EdUiSet(k + 2, "action", "open:@ui.harita"));
    // Bilesen degisir: kullanan ekran da degisir, buradaki fark kalir.
    CHECK(EdUiOpen(kart) && ed_ui.def.component && EdUiSet(0, "fill", "102030") && EdUiSet(1, "text", "Genel") && EdUiSet(2, "text", "Aç") && EdUiSet(2, "x", "20"));
    CHECK(EdUiOpen(screen) && !strcmp(ed_ui.def.item[k + 1].text, "Ayarlar") && !strcmp(ed_ui.def.item[k + 2].text, "Aç") && ed_ui.def.item[k + 2].x == 20 && (ed_ui.def.item[k].fill & 0xFFFFFF) == 0x102030);
    CHECK(EdUiOpen(kart) && EdUiSet(1, "name", "isim") && Has("@ui.menu", " isim.text=\"Ayarlar\"") && !strstr(text, " ad.text"));
    CHECK(EdUiOpen(screen) && !strcmp(ed_ui.def.item[k + 1].text, "Ayarlar") && OgeNo("ayar_isim") == k + 1);
    // Cogalt, sil, ayir.
    k = EdUiDuplicate(OgeNo("ayar"));
    CHECK(k == 8 && ed_ui.def.uses == 2 && ed_ui.def.count == 11 && !strcmp(ed_ui.def.item[k + 1].text, "Ayarlar") && Has("@ui.menu", "\nuse ayar_2 @ui.kart"));
    CHECK(EdUiDetach(k + 1) && ed_ui.def.uses == 1 && ed_ui.def.count == 11 && Has("@ui.menu", "\npanel ayar_2 ") && strstr(text, "\ntext ayar_2_isim "));
    EdJournalBreak();
    CHECK(EdUiDelete(k) && ed_ui.def.count == 8 && EdUndoAll(false) && EdUiOpen(screen) && ed_ui.def.count == 11 && EdUndoAll(true) && EdUiOpen(screen) && ed_ui.def.count == 8);

    // --- 3) Grup, sira, yer, hizala, dagit, kopyala.
    const MagScreenRect b1 = Abs("b1"), b2 = Abs("b2"), b3 = Abs("b3");
    int list[8] = {OgeNo("b1"), OgeNo("b2")};
    int g = EdUiGroup(list, 2);
    CHECK(g >= 0 && !strcmp(ed_ui.def.item[g].name, "grup") && ed_ui.def.item[g].look == 1 && ed_ui.def.item[OgeNo("b1")].parent == g && Same(Abs("b1"), b1) && Same(Abs("b2"), b2));
    CHECK(Abs("grup").x == b1.x && Abs("grup").w == b2.x + b2.w - b1.x && Has("@ui.menu", "\npanel grup ") && strstr(text, "look=hidden"));
    CHECK(EdUiMoveMany(&g, 1, 10, 20) && Abs("b1").x == b1.x + 10 && Abs("b2").y == b2.y + 20 && EdUiMoveMany(&g, 1, -10, -20));
    CHECK(EdUiUngroup(g) && OgeNo("grup") < 0 && Same(Abs("b1"), b1) && Same(Abs("b2"), b2) && ed_ui.def.item[OgeNo("b1")].parent == OgeNo("zemin"));
    list[0] = OgeNo("b1"), list[1] = OgeNo("b2"), list[2] = OgeNo("b3");
    CHECK(EdUiAlignMany(list, 3, 0) && Abs("b2").x == b1.x && EdUiSpread(list, 3, true));
    CHECK(Abs("b1").y == b1.y && Abs("b3").y == b3.y && Abs("b2").y == b1.y + (b3.y - b1.y) / 2);
    CHECK(EdUiRaise(OgeNo("b1"), 2) == ed_ui.def.count - 1 && !strcmp(ed_ui.def.item[ed_ui.def.count - 1].name, "b1") && EdUiRaise(OgeNo("b1"), 3) == 1);
    CHECK(EdUiRaise(OgeNo("b1"), 0) == 2 && EdUiRaise(OgeNo("b1"), 1) == 1 && ed_ui.def.uses == 1 && OgeNo("ayar_git") == OgeNo("ayar") + 2);
    {
        const MagScreenRect at = Abs("b2");
        const int out = EdUiPlaceIn(OgeNo("b2"), -1, -1);
        CHECK(out == ed_ui.def.count - 1 && ed_ui.def.item[out].parent < 0 && Same(Abs("b2"), at));
        CHECK(EdUiPlaceIn(OgeNo("zemin"), OgeNo("zemin"), -1) < 0 && EdUiPlaceIn(OgeNo("b2"), OgeNo("ayar"), -1) < 0);
        CHECK(EdUiPlaceIn(OgeNo("b2"), OgeNo("zemin"), OgeNo("b3")) >= 0 && OgeNo("b2") < OgeNo("b3") && Same(Abs("b2"), at));
    }
    {
        int made[MAG_SCREEN_ITEMS];
        list[0] = OgeNo("b1"), list[1] = OgeNo("ayar");
        CHECK(EdUiCopy(list, 2) && EdUiOpen(other) && EdUiPaste(0, made) == 2 && ed_ui.def.count == 5 && ed_ui.def.uses == 1);
        CHECK(!strcmp(ed_ui.def.item[made[1]].name, "ayar") && ed_ui.def.item[made[1]].parent == 0 && !strcmp(ed_ui.def.item[made[1] + 1].text, "Ayarlar"));
        CHECK(Has("@ui.harita", "\nuse ayar @ui.kart") && EdUiPaste(0, made) == 2 && OgeNo("b1_2") >= 0 && OgeNo("ayar_2_git") >= 0);
        CHECK(EdUiOpen(kart) && EdUiPaste(0, made) == 0 && strstr(ed.error, "bileşen konmaz"));
    }

    // --- 4) Secimden bilesen.
    CHECK(EdUiOpen(screen));
    list[0] = OgeNo("b2"), list[1] = OgeNo("b3");
    const MagScreenRect was = Abs("b3");
    EdJournalBreak();
    const int made_component = EdUiMakeComponent(list, 2, "Çift Düğme");
    CHECK(made_component >= 0 && !strcmp(ed.project.entries[made_component].id, "ui.cift_dugme") && EdUiIsComponent(made_component));
    CHECK(ed_ui.def.uses == 2 && OgeNo("cift_dugme_b3") >= 0 && Same(Abs("cift_dugme_b3"), was) && ed_ui.def.item[OgeNo("cift_dugme")].parent == OgeNo("zemin") && Has("@ui.menu", "\nuse cift_dugme @ui.cift_dugme"));
    CHECK(Has("@ui.cift_dugme", "component true") && strstr(text, "button b2 ") && strstr(text, "action=\"add:GAME.altin=5\""));
    EdJournalBreak();
    CHECK(EdUndoAll(false) && EdUiOpen(EdFindAsset("@ui.menu")) && OgeNo("b3") >= 0 && EdUndoAll(true) && EdUiOpen(EdFindAsset("@ui.menu")) && OgeNo("cift_dugme_b3") >= 0);
    CHECK(EdFindAsset("@ui.cift_dugme") >= 0);

    // --- 5) Ekran: rol UI, cerceve, Shift, surukleme, cizgi, cift tik, agac.
    target.width = 1600, target.height = 900, target.pitch = 6400;
    target.memory = calloc((size_t)target.width * target.height, 4);
    CHECK(target.memory);
    ShSettingsLoad();
    sh.screen = SH_ROLE, sh.role = SH_ROLE_UI, sh.preview = SH_PREVIEW_WINDOW, sh.ui_scale = 100;
    Frame(&none);
    CHECK(Press("ui.all", 0) && uiv.gallery);
    sh.selected_asset = EdFindAsset("@ui.menu");
    Frame(&none);
    Frame(&none);
    CHECK(ed_ui.ok && uiv.asset == EdFindAsset("@ui.menu") && Shot(L"build\\ui-tuval.png"));
    {
        const ShRect a = UiItemRect(OgeNo("baslik"), NULL), z = UiItemRect(OgeNo("zemin"), NULL), c = UiItemRect(OgeNo("ayar_git"), NULL);
        Click(a.x + 20, a.y + a.h * 0.5f);
        CHECK(uiv.sel == OgeNo("baslik") && !uit.count);
        const ShRect b = UiItemRect(OgeNo("b1"), NULL);
        ClickWith(b.x + 20, b.y + b.h * 0.5f, true, false);
        CHECK(uit.count == 2 && uiv.sel == OgeNo("b1") && Field("ui.malign", 0).w > 0 && Shot(L"build\\ui-coklu.png"));
        // Bilesene tik butununu, cift tik icini secer.
        Click(c.x + c.w * 0.5f, c.y + c.h * 0.5f);
        CHECK(uiv.sel == OgeNo("ayar") && !uit.count && Field("ui.useopen", 0).w > 0 && Field("ui.usechild", 2).w > 0 && Shot(L"build\\ui-bilesen.png"));
        ClickWith(c.x + c.w * 0.5f, c.y + c.h * 0.5f, false, true);
        CHECK(uiv.sel == OgeNo("ayar_git") && Field("ui.box", 0).w <= 0 && Field("ui.useroot", 0).w > 0);
        ShInput esc = none;
        esc.escape = true;
        Frame(&esc);
        CHECK(uiv.sel == OgeNo("ayar"));
        // Bos yerden cerceve (panelin disi): hepsi.
        Drag(z.x - 12, z.y - 12, z.x + z.w + 10, z.y + z.h + 10, false, false);
        CHECK(uiv.sel == OgeNo("zemin") && !uit.count);
        Drag(a.x - 6, a.y - 4, b.x + b.w + 4, b.y + b.h + 4, true, false); // Shift: panelin ustunden baslar, secime ekler
        CHECK(uit.count == 0 && uiv.sel == OgeNo("zemin")); // zaten panelin icindeler
        Click(z.x + z.w - 8, z.y + z.h - 8);
        ClickWith(z.x + z.w - 8, z.y + z.h - 8, true, false);
        CHECK(uiv.sel < 0);
        Drag(a.x - 6, a.y - 4, b.x + b.w + 4, b.y + b.h + 4, true, false);
        CHECK(uit.count == 2 && UiPicked(OgeNo("baslik")) && UiPicked(OgeNo("b1")));
        // Birlikte surukle: Alt ile cizgiye yapismaz.
        const MagScreenRect t0 = Abs("baslik"), u0 = Abs("b1");
        const f32 s = UiDesignScale();
        Drag(b.x + 20, b.y + 10, b.x + 20 + 40 * s, b.y + 10 + 24 * s, false, true);
        CHECK(uit.count == 2 && fabsf(Abs("baslik").x - t0.x - Abs("b1").x + u0.x) < 0.5f && Abs("b1").x > u0.x + 30 && Abs("b1").y > u0.y + 14);
        CHECK(EdUndoAll(false));
        Frame(&none);
        CHECK(Abs("b1").x == u0.x && Abs("baslik").y == t0.y);
        // Cizgiye yapisma: b1'in solu basligin soluna 3 birim kala tam oturur.
        CHECK(EdUiSet(OgeNo("b1"), "x", "71"));
        Frame(&none);
        const ShRect q = UiItemRect(OgeNo("b1"), NULL);
        Click(q.x + 20, q.y + 10);
        CHECK(!uit.count && uiv.sel == OgeNo("b1"));
        Drag(q.x + 20, q.y + 10, q.x + 20 - 28 * s, q.y + 10, false, false);
        CHECK(Abs("b1").x == Abs("baslik").x);
    }
    { // agac
        const int n = ed_ui.def.count;
        CHECK(Press("ui.tab", 1) && uit.tab == 1 && Field("ui.tree", OgeNo("b1")).w > 0 && ShFieldRect(ShId("ui.tree", OgeNo("ayar_git"))).w <= 0);
        CHECK(Press("ui.fold", OgeNo("ayar")) && Field("ui.tree", OgeNo("ayar_git")).w > 0);
        ShRect a = Field("ui.tree", OgeNo("b1")), b = Field("ui.tree", OgeNo("baslik"));
        Click(a.x + a.w * 0.6f, a.y + a.h * 0.5f);
        CHECK(uiv.sel == OgeNo("b1"));
        // Basligin ustune birak: sirasi degisir, yeri degismez.
        const MagScreenRect at = Abs("b1");
        const int order = OgeNo("b1") < OgeNo("baslik");
        Drag(a.x + a.w * 0.6f, a.y + a.h * 0.5f, b.x + b.w * 0.6f, order ? b.y + b.h - 3 : b.y + 3, false, false);
        CHECK(ed_ui.def.count == n && (OgeNo("b1") < OgeNo("baslik")) != order && Same(Abs("b1"), at) && uiv.sel == OgeNo("b1"));
        // Goz: tuvalde yok, dosyada var. Kilit: tiklanmaz.
        a = Field("ui.tree", OgeNo("b1"));
        ShInput over = At(a.x + a.w * 0.6f, a.y + a.h * 0.5f);
        Frame(&over);
        Frame(&over);
        ShRect eye = ShFieldRect(ShId("ui.eye", OgeNo("b1"))), lock = ShFieldRect(ShId("ui.lock", OgeNo("b1")));
        CHECK(eye.w > 0 && lock.w > 0 && Shot(L"build\\ui-agac.png"));
        Click(eye.x + eye.w * 0.5f, eye.y + eye.h * 0.5f);
        CHECK(UiIsOff(OgeNo("b1")) && Has("@ui.menu", "button b1 "));
        const ShRect c = UiItemRect(OgeNo("b1"), NULL);
        Click(c.x + 20, c.y + c.h * 0.5f);
        CHECK(uiv.sel == OgeNo("zemin"));
        eye = Field("ui.eye", OgeNo("b1"));
        Click(eye.x + eye.w * 0.5f, eye.y + eye.h * 0.5f);
        a = Field("ui.tree", OgeNo("zemin"));
        over = At(a.x + a.w * 0.6f, a.y + a.h * 0.5f);
        Frame(&over);
        Frame(&over);
        lock = ShFieldRect(ShId("ui.lock", OgeNo("zemin")));
        Click(lock.x + lock.w * 0.5f, lock.y + lock.h * 0.5f);
        CHECK(!UiIsOff(OgeNo("b1")) && UiIsLocked(OgeNo("b1")));
        UiPickSet(NULL, 0);
        Click(c.x + 20, c.y + c.h * 0.5f);
        CHECK(uiv.sel < 0);
        lock = Field("ui.lock", OgeNo("zemin"));
        Click(lock.x + lock.w * 0.5f, lock.y + lock.h * 0.5f);
        CHECK(!UiIsLocked(OgeNo("b1")) && Press("ui.tab", 0));
    }
    { // tuslar ve sag tik: grupla, coz, bilesen yap, ac
        const int n = ed_ui.def.count;
        int two[2] = {OgeNo("baslik"), OgeNo("b1")};
        UiPickSet(two, 2);
        ShInput key = none;
        key.group = key.ctrl = true;
        Frame(&key);
        CHECK(ed_ui.def.count == n + 1 && uiv.sel == OgeNo("grup") && !uit.count);
        const ShRect b = UiItemRect(OgeNo("b1"), NULL);
        UiPickSet(NULL, 0);
        Click(b.x + 20, b.y + b.h * 0.5f);
        CHECK(uiv.sel == OgeNo("grup"));
        ClickWith(b.x + 20, b.y + b.h * 0.5f, false, true);
        CHECK(uiv.sel == OgeNo("b1"));
        const int grup = OgeNo("grup");
        UiPickSet(&grup, 1);
        key.shift = true;
        Frame(&key);
        CHECK(ed_ui.def.count == n && OgeNo("grup") < 0);
        const ShRect c = UiItemRect(OgeNo("b1"), NULL);
        RClick(c.x + 20, c.y + c.h * 0.5f);
        CHECK(shf.popup == ShId("ui.cmenu", 0) && Shot(L"build\\ui-menu.png") && PickItem("Bileşen yap"));
        CHECK(EdFindAsset("@ui.b1") >= 0 && EdUiIsComponent(EdFindAsset("@ui.b1")) && ed_ui.def.uses == 3 && OgeNo("b1_b1") >= 0 && uiv.sel == OgeNo("b1"));
        CHECK(Press("ui.useopen", 0));
        Frame(&none);
        CHECK(uiv.asset == EdFindAsset("@ui.b1") && ed_ui.def.component && Field("ui.host", 0).w > 0 && Field("ui.place", 0).w <= 0 && Shot(L"build\\ui-bilesen-dosya.png"));
        CHECK(Press("ui.host", 0));
        Frame(&none);
        CHECK(uiv.asset == EdFindAsset("@ui.menu"));
        const ShRect z = UiItemRect(OgeNo("zemin"), NULL);
        RClick(z.x - 20, z.y + 40);
        CHECK(PickItem("Bileşen ekle") && PickItem("Kart") && ed_ui.def.uses == 4 && ed_ui.def.item[uiv.sel].use == 4);
        ShInput del = none;
        del.del = true;
        Frame(&del);
        CHECK(ed_ui.def.uses == 3 && uiv.sel < 0);
    }
    { // gezinme
        Frame(&none);
        CHECK(Field("ui.nav", 0).w > 0 && EdUiAdd(SC_BUTTON, OgeNo("zemin")) >= 0);
        const int bos = ed_ui.def.count - 1;
        CHECK(EdUiSet(bos, "action", "") && EdUiSet(bos, "text", "Boş"));
        MagScreenNavIssue issue[MAG_NAV_MAX];
        int n = MagScreenNavCheck(&ed_ui.def, issue, MAG_NAV_MAX), idle = 0;
        for (int i = 0; i < n; ++i) idle += issue[i].kind == MAG_NAV_IDLE && issue[i].item == bos;
        CHECK(idle == 1 && Press("ui.nav", 0) && uit.nav && Press("ui.navissue", 0) && uiv.sel >= 0 && Shot(L"build\\ui-gezinme.png"));
        static MagProjectReport report;
        MagDataSession(false);
        CHECK(MagCheckProject(&report, stderr) && report.errors == 0 && report.warnings > 0);
        CHECK(EdUiDelete(bos) && EdUiFixOrder());
        uit.nav = false;
        CHECK(Parse("modal true\nbutton a 0 0 90 30 action=page:1 page=1\nbutton b 0 0 90 30 action=close page=2\n") && (n = MagScreenNavCheck(&def, issue, MAG_NAV_MAX)) == 1 && issue[0].kind == MAG_NAV_PAGE);
        CHECK(Parse("modal true\ntext a 0 0 90 30 text=\"x\"\n") && MagScreenNavCheck(&def, issue, MAG_NAV_MAX) == 1 && issue[0].kind == MAG_NAV_STUCK);
        CHECK(Parse("modal true\nback true\nbutton a 0 0 90 30 action=close\nbutton b 10 10 90 30 action=quit\n") && (n = MagScreenNavCheck(&def, issue, MAG_NAV_MAX)) >= 1 && (issue[0].kind == MAG_NAV_OVERLAP || issue[n - 1].kind == MAG_NAV_OVERLAP));
    }

    // --- 5b) Karakter karti, ustu cizili yazi, toplam oynama suresi.
    CHECK(EdSetManifestLine("stat", "guc", NULL, "stat guc 10 min 0") && EdSetManifestLine("stat", "zirh", NULL, "stat zirh 0"));
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.kimlik", "screens/kimlik.mag", "MAG_SCREEN 1\nback true\n", NULL) >= 0 && EdUiOpen(EdFindAsset("@ui.kimlik")));
    CHECK(EdUiHudAdd(ED_HUD_CARD) == 0 && ed_ui.def.count == 10 && Has("@ui.kimlik", "text=\"Guc\"") && strstr(text, "look=strike") && strstr(text, "show=\"!STAT.guc.grown\""));
    sh.selected_asset = EdFindAsset("@ui.kimlik");
    Frame(&none);
    Frame(&none);
    UiPickSet(NULL, 0);
    CHECK(Shot(L"build\\ui-karakter.png"));
    {
        const int two = 4;
        UiPickSet(&two, 1);
        Frame(&none);
        CHECK(Field("ui.strike", 0).w > 0);
    }

    // --- 6) Oyun: ok tuslari yerlesime gore, bilesenin dugmesi calisir, isaretli yaziyla.
    const char* grid = "MAG_SCREEN 1\nmodal true\nback true\nbutton sol 100 100 200 40 text=\"Sol\" action=close\nbutton sag 400 100 200 40 text=\"Sağ\" action=close\n"
                       "use kutu @ui.kart 100 200 isim.text=\"Kutu\" git.action=\"add:GAME.altin=7\"\nbutton alt 400 400 200 40 text=\"Alt\" action=close\n";
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.izgara", "screens/izgara.mag", grid, NULL) >= 0);
    game.width = 1280, game.height = 720, game.pitch = 5120;
    game.memory = calloc(1280 * 720, 4);
    CHECK(game.memory && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Step(-1) && Screen("@ui.izgara") && Step(-1));
    CHECK(MagScreenRead("STAT.guc.start") == 10 && MagScreenRead("STAT.guc.grown") == 0 && Set(PLAYER, MAG_STAT_BASE + MagStatByName("guc"), 14) && MagScreenRead("STAT.guc.grown") == 1 && MagScreenRead("STAT.guc") == 14);
    mag_tale.total_steps = 3600 * 90, mag_tale.steps = 3600 * 5;
    CHECK(MagScreenRead("PLAYTIME") == 95);
    CHECK(!strcmp(Focus(), "sol") && Step(KEY_RIGHT) && !strcmp(Focus(), "sag") && Step(-1) && Step(KEY_RIGHT) && !strcmp(Focus(), "sag"));
    CHECK(Step(-1) && Step(KEY_LEFT) && !strcmp(Focus(), "sol") && Step(-1) && Step(KEY_DOWN) && !strcmp(Focus(), "kutu_git"));
    CHECK(Step(-1) && Step(KEY_ENTER) && MagValue(MagGameValueId("altin") - MAG_STATE_LIMIT) == 7);
    CHECK(Step(-1) && Step(KEY_DOWN) && !strcmp(Focus(), "alt") && Step(-1) && Step(KEY_DOWN) && !strcmp(Focus(), "sol") && Step(-1) && Step(KEY_UP) && !strcmp(Focus(), "sol"));
    EdStop();
    { // liste: bilesenler ayri baslikta
        ShPvStop();
        Frame(&none);
        CHECK(Press("ui.tab", 0));
        int screens[256], count = UiScreens(screens, 256), at = -1;
        for (int i = 0; i < count; ++i)
            if (screens[i] == EdFindAsset("@ui.kart")) at = i;
        ShRect r = ShFieldRect(ShId("ui.comp", at));
        for (int i = 0; i < 40 && r.w <= 0; ++i) {
            uiv.list_scroll = (f32)i * 40;
            Frame(&none);
            r = ShFieldRect(ShId("ui.comp", at));
        }
        CHECK(at >= 0 && r.w > 0 && ShFieldRect(ShId("ui.screen", at)).w <= 0);
        RClick(r.x + 30, r.y + r.h * 0.5f);
        CHECK(PickItem("Aç") && uiv.asset == EdFindAsset("@ui.kart"));
        CHECK(EdRenameAsset(EdFindAsset("@ui.kart"), "bilgi_karti") && Has("@ui.izgara", "\nuse kutu @ui.bilgi_karti "));
        CHECK(!EdDeleteAsset(EdFindAsset("@ui.bilgi_karti")));
    }
    printf("PASS ui components: %d checks\n", checks);
    return 0;
}
