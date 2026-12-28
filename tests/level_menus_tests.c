// 27.5c: seviye tuvalinin sag tik menusu. Bos yere: buraya nesne / isik / alan / yaratik (alt menu: sablon), oyuncu
// baslangici, yapistir; nesneye: cogalt, kopyala + yapistir, 90 derece dondur, cevir, one getir, kullaninca (koda git:
// baglanti yazilir), bundan sablon yap, sil; sag surukleme menu acmaz (kaydirir); menu tasmaz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { EdJournalBreak(); ShFrame(&target, in, 1.0f); }
static f32 SX(f32 wx) { return lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom; }
static f32 SY(f32 wy) { return lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom; }
static void RClick(f32 wx, f32 wy) {
    ShInput in = none;
    in.inside = true;
    in.mx = SX(wx), in.my = SY(wy);
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
}
static void ClickRect(ShRect r) {
    ShInput in = none;
    in.inside = true;
    in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
}
// Acik menude eylemi sec (yoksa false).
static bool Pick(int act) {
    if (shf.popup != ShId("lo.cmenu", 0)) return false;
    for (int i = 0; i < lm.count; ++i)
        if (lm.act[i] == act) {
            ClickRect(ShFieldRect(ShId("sh.menu", i)));
            return true;
        }
    return false;
}
static bool Has(const char* text) { return strstr(ed.extras, text) != NULL; }
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-lvmenu-%lu", base, GetCurrentProcessId());
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE, op.pFrom = from, op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    {static u32 px[16 * 24];for (int i = 0; i < 16 * 24; ++i) px[i] = 0xFF8A6A40u;wchar_t png[1300];swprintf_s(png, 1300, L"%ls\\masa.png", folder);
     CHECK(AseSavePng(png, px, 16, 24) && EdImportImage(png, "masa") >= 0);}
    ed_open_dry = true;
    target.width = 1400, target.height = 900, target.pitch = 1400 * 4;
    target.memory = calloc(1400 * 900, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.selected_asset = EdFindAsset("@room.start");
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none);
    Frame(&none);
    CHECK(ed.loaded && lv.canvas_rect.w > 100);
    lv.zoom = fminf(lv.canvas_rect.w / 1600.0f, lv.canvas_rect.h / 900.0f) * 0.95f, lv.pan_x = lv.pan_y = 0, lo.snap = 16;
    CHECK(lv.zoom > 0.1f); // oda tuvale sigar
    // Bos yer: nesne.
    int props = ed.doc.count;
    RClick(600, 500);
    CHECK(shf.popup == ShId("lo.cmenu", 0) && lm.kind == LO_SEL_NONE);
    CHECK(Pick(LM_PROP) && shf.popup == ShId("lo.cprop", 0) && lm.images[0] == -1); // Nesne ▸ bos kutu ya da gorsel
    ClickRect(ShFieldRect(ShId("sh.menu", 0)));
    CHECK(ed.doc.count == props + 1 && !EdDirty());
    { // Nesne ▸ gorsel: gorselli nesne; soldaki varlik listesinden tuvale surukle-birak da nesne yapar.
        RClick(300, 300);
        CHECK(Pick(LM_PROP) && shf.popup == ShId("lo.cprop", 0));
        int k = -1, masa = EdFindAsset("@image.masa");
        for (int i = 0; i < lm.image_count; ++i)
            if (lm.images[i] == masa) k = i;
        CHECK(k >= 2);
        ClickRect(ShFieldRect(ShId("sh.menu", k)));
        CHECK(ed.doc.count == props + 2 && !strcmp(ed.doc.props[ed.doc.count - 1].sprite, "@image.masa"));
        ShRect row = ShFieldRect(ShId("assets.row", masa));
        CHECK(row.w > 0);
        ShInput in = none;
        in.inside = true, in.mx = row.x + row.w * 0.5f, in.my = row.y + row.h * 0.5f;
        Frame(&in);
        in.pressed = in.down = true;
        Frame(&in);
        in.pressed = false;
        for (int s = 1; s <= 6; ++s) in.mx = row.x + (SX(1000) - row.x) * (f32)s / 6, in.my = row.y + (SY(600) - row.y) * (f32)s / 6, Frame(&in);
        in.down = false, in.released = true;
        Frame(&in);
        Frame(&none);
        CHECK(ed.doc.count == props + 3 && !strcmp(ed.doc.props[ed.doc.count - 1].sprite, "@image.masa"));
        for (int u = 0; u < 8 && ed.doc.count > props + 1; ++u) EdUndoAll(false); // geri al: iki yeni nesne gider
        CHECK(ed.doc.count == props + 1);
    }
    int p = ed.doc.count - 1;
    char name[32];
    strcpy_s(name, sizeof(name), ed.doc.props[p].name);
    f32 cx = (f32)ed.doc.props[p].x + (f32)ed.doc.props[p].w * 0.5f, cy = (f32)ed.doc.props[p].y + (f32)ed.doc.props[p].d * 0.5f;
    // Nesneye: cogalt, kopyala + bos yere yapistir.
    RClick(cx, cy);
    CHECK(lm.kind == LO_SEL_PROP && !strcmp(lm.name, name));
    CHECK(Pick(LM_DUP) && ed.doc.count == props + 2);
    RClick(cx, cy);
    CHECK(Pick(LM_COPY));
    RClick(1200, 300);
    bool pasted = Pick(LM_PASTE);
    CHECK(pasted && ed.doc.count == props + 3);
    // Dondur, cevir, one getir.
    RClick(cx, cy);
    strcpy_s(name, sizeof(name), lm.name); // ustteki (kopya ayni yerde olabilir)
    CHECK(Pick(LM_TURN) && fabsf(EdLvPropValue(name, "rotation", 0) - 90) < 0.5f);
    RClick(cx, cy);
    CHECK(Pick(LM_FLIP) && EdLvPropValue(name, "flip", 0) != 0);
    RClick(cx, cy);
    char layer[64];
    sprintf_s(layer, sizeof(layer), "layer %s front", name);
    CHECK(Pick(LM_FRONT) && Has(layer));
    // Kullaninca: baglanti yazilir (kod acilmaz: ed_open_dry).
    RClick(cx, cy);
    CHECK(Pick(LM_USE));
    {
        char fn[64];
        EdLvEvent(name, "use", fn, sizeof(fn));
        CHECK(fn[0] != 0);
    }
    // Bundan sablon yap; sonra bos yere yaratik (alt menuden sablon).
    int templates = 0;
    for (int i = 0; i < ed.project.count; ++i) templates += ed.project.entries[i].type == MAG_CONTENT_TEMPLATE;
    RClick(cx, cy);
    CHECK(Pick(LM_TEMPLATE));
    int now = 0;
    for (int i = 0; i < ed.project.count; ++i) now += ed.project.entries[i].type == MAG_CONTENT_TEMPLATE;
    CHECK(now == templates + 1);
    EdStructureRefresh();
    int spawns = ed_spawn_count;
    RClick(300, 700);
    CHECK(Pick(LM_SPAWN) && shf.popup == ShId("lo.cspawn", 0) && lm.template_count >= 1);
    ClickRect(ShFieldRect(ShId("sh.menu", 0)));
    EdStructureRefresh();
    CHECK(ed_spawn_count == spawns + 1);
    // Bos yer: isik, alan, oyuncu baslangici.
    RClick(900, 650);
    CHECK(Pick(LM_LIGHT) && Has("light "));
    int areas = 0;
    EdStructureRefresh();
    areas = ed_area_count;
    RClick(1300, 700);
    CHECK(Pick(LM_AREA));
    EdStructureRefresh();
    CHECK(ed_area_count == areas + 1);
    RClick(800, 400);
    CHECK(Pick(LM_START) && abs(ed.doc.x - (800 - 15)) <= 16 && abs(ed.doc.y - (400 - 40)) <= 16);
    // Sil (nesneye).
    int before = ed.doc.count;
    RClick(cx, cy);
    CHECK(Pick(LM_DEL) && ed.doc.count == before - 1);
    // Sag surukleme kaydirir, menu acmaz.
    {
        f32 px = lv.pan_x;
        ShInput in = none;
        in.inside = true;
        in.mx = SX(600), in.my = SY(500);
        Frame(&in);
        in.rpressed = in.rdown = true;
        Frame(&in);
        in.rpressed = false;
        in.mx += 80;
        Frame(&in);
        in.rdown = false;
        Frame(&in);
        CHECK(!shf.popup && lv.pan_x < px);
    }
    // Menu tasmaz.
    RClick(cx, cy);
    Frame(&none);
    CHECK(shu.overflow == 0 && shf.box.x >= 0 && shf.box.x + shf.box.w <= 1400);
    sh.screen = SH_START;
    Frame(&none);
    free(target.memory);
    SHFileOperationW(&op);
    printf("PASS: %d checks; level canvas right-click menu: empty spot places object / light / area / creature (template submenu) / "
           "player start, paste; object menu duplicates, copies, turns, flips, brings to front, links the use event, makes a template, "
           "deletes; right-drag pans without a menu; menu fits the window.\n",
           checks);
    return 0;
}
