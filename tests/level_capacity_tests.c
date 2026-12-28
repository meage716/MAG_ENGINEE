// Kalabalik oda (23 Aralik 2026): editor eskiden 64 nesnede duruyor, 32'den sonraki alan/yaratigi gostermiyor, 17. yaratiga
// baglanan olayi "bu odada yok" diye reddediyordu. Simdi sinir motorunki: nesne + alan + yaratik birlikte 256.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static double FrameMs(int n) {
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
    for (int i = 0; i < n; ++i) {
        ShInput in = none;
        in.inside = true, in.mx = lv.canvas_rect.x + 40 + (f32)i * 3, in.my = lv.canvas_rect.y + 60 + (f32)i * 2; // fare tuvalde
        ShFrame(&target, &in, 1.0f);
    }
    QueryPerformanceCounter(&b);
    return (double)(b.QuadPart - a.QuadPart) * 1000 / (double)f.QuadPart / n;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-capacity-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    target.width = 1600, target.height = 1000, target.pitch = 1600 * 4;
    target.memory = calloc(1600 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    ed_open_dry = true;
    int start = EdFindAsset("@room.start");
    CHECK(start >= 0 && EdLvRoom(start));
    for (int i = ed.doc.count - 1; i >= 0; --i) {
        ed.selected = i;
        CHECK(EdDelete());
    }
    CHECK(EdLvSetRoomShape(4000, 3000, 0x202020, 3900, 2900) && EdLvSave());
    int base_names = EdRoomNames(&ed.doc, ed.extras);
    CHECK(base_names == EdRowsOf(ed.extras, "area") + EdRowsOf(ed.extras, "spawn"));

    // 1) 20 yaratik (17. ve sonrasina olay baglanir), 40 alan, gerisi nesne: toplam 256.
    char foe[96];
    {
        int t = EdFindAsset("@template.guard");
        if (t < 0) t = EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.guard", "templates/guard.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\n", NULL);
        CHECK(t >= 0);
        for (int i = 0; i < 20; ++i) CHECK(EdPlaceSpawn(t, 100 + i * 60, 2500) >= 0);
        EdStructureRefresh();
        CHECK(ed_spawn_count == 20);
        strcpy_s(foe, sizeof(foe), ed_spawns[19].name);
        CHECK(EdSetLink(foe, "death", "SonDusman") && EdLvSetObjectRecord("layer", foe, "front"));
    }
    for (int i = 0; i < 40; ++i) {
        char name[32];
        sprintf_s(name, sizeof(name), "alan%d", i);
        CHECK(EdAddArea(name) >= 0);
        EdStructureRefresh();
        EdArea a = ed_areas[ed_area_count - 1];
        a.x = 50 + i * 90, a.y = 2700, a.w = 60, a.d = 40;
        CHECK(EdSetArea(ed_area_count - 1, &a));
    }
    EdStructureRefresh();
    CHECK(ed_area_count == 40 && !strcmp(ed_areas[39].name, "alan39"));
    CHECK(EdSetLink(ed_areas[39].name, "enter", "AlanaGirdi") || EdAreaNamed(ed.extras, "alan39"));
    int objects = MAG_LAYOUT_LIMIT - 60 - base_names;
    CHECK(objects > 180);
    for (int i = 0; i < objects; ++i) {
        ed.selected = -1;
        CHECK(EdAdd(false));
        int at = ed.doc.count - 1;
        CHECK(EdLvSetProp(at, 60 + (i % 40) * 90, 100 + (i / 40) * 200, 40, 20, 0x446688, NULL));
    }
    CHECK(ed.doc.count == objects && EdRoomNames(&ed.doc, ed.extras) == MAG_LAYOUT_LIMIT);

    // 2) Dolu: nesne, kopya, alan ve yaratik nedeniyle reddedilir; oda degismez.
    ed.error[0] = 0;
    CHECK(!EdAdd(false) && strstr(ed.error, "256"));
    ed.selected = 0, ed.error[0] = 0;
    CHECK(!EdAdd(true) && strstr(ed.error, "256"));
    ed.error[0] = 0;
    CHECK(EdAddArea("fazla") < 0 && strstr(ed.error, "256"));
    ed.error[0] = 0;
    CHECK(EdPlaceSpawn(EdFindAsset("@template.guard"), 100, 100) < 0 && strstr(ed.error, "256"));
    CHECK(ed.doc.count == objects && EdLvSave());

    // 3) Yeniden acilir, oyunda da hepsi vardir.
    CHECK(EdReloadOpenRoom() && ed.doc.count == objects);
    EdStructureRefresh();
    CHECK(ed_spawn_count == 20 && ed_area_count == 40);
    char last[32];
    strcpy_s(last, sizeof(last), ed.doc.props[objects - 1].name);
    CHECK(ShPvStartAt(ed.project.entries[start].file, false, 0, 0) && sh_pv.running && !sh_pv.failed);
    CHECK(Engine_Step(NULL) && Exists(Find(last)) && Exists(Find("alan39")) && Exists(Find(foe)));

    // 4) Hepsi birlikte: isaretle, hizala, kaydir, olcekle, katman; son nesne kurala secilebilir.
    ed.selected = 0;
    for (int i = 0; i < ed.doc.count; ++i) ed.marked[i] = true;
    CHECK(EdMarkCount() == objects && EdMoveGroup(4, 4));
    CHECK(ed.doc.props[objects - 1].x == 64 + ((objects - 1) % 40) * 90);
    CHECK(EdAlign(2) && ed.doc.props[objects - 1].y == ed.doc.props[0].y);
    CHECK(EdUndo());
    for (int i = 0; i < objects; ++i)
        if (i % 2) CHECK(EdLvSetPropScale(ed.doc.props[i].name, 1.5f));
    CHECK(EdLvSetObjectRecord("layer", last, "front") && EdLayerOf(ed.extras, last) == 1 && EdLayerOf(ed.extras, foe) == 1);
    CHECK(EdLvPropScale(ed.doc.props[1].name) == 1.5f && EdLvPropScale(ed.doc.props[0].name) == 1);
    CHECK(EdLvSetPropScale(ed.doc.props[1].name, 2) && EdLvPropScale(ed.doc.props[1].name) == 2);
    CHECK(EdUndo() && EdLvPropScale(ed.doc.props[1].name) == 1.5f);
    CHECK(EdLayerOf("  layer kutu back\nlayer\tlamba front\n", "kutu") == -1 && EdLayerOf("  layer kutu back\nlayer\tlamba front\n", "lamba") == 1);
    CHECK(EdLvSetObjectRecord("layer", last, NULL) && EdLayerOf(ed.extras, last) == 0);
    CHECK(EdLvSave());
    {
        static const char* labels[LRU_TRIGGERS];
        static char texts[LRU_TRIGGERS][64], names[LRU_TRIGGERS][32], triggers[LRU_TRIGGERS][12];
        int n = LruTriggers(labels, texts, names, triggers, LRU_TRIGGERS), found = 0;
        for (int i = 0; i < n; ++i) found += !strcmp(names[i], last) || !strcmp(names[i], "alan39") || !strcmp(names[i], foe);
        CHECK(n == objects * 2 + 20 * 5 + 40 * 2 + 4 && found == 2 + 2 + 5 && n < SH_POPUP_ITEMS);
    }

    // 5) Ekran: son nesne tuvalde secilir, liste hepsini gosterir; dolu odada kare suresi.
    sh.selected_asset = start;
    ShFrame(&target, &none, 1.0f);
    lv.mode = LV_MODE_OBJECTS;
    for (int i = 0; i < 3; ++i) ShFrame(&target, &none, 1.0f);
    {
        const MagLayoutProp* p = &ed.doc.props[objects - 1];
        lo.sel_kind = LO_SEL_NONE;
        LoPick((f32)p->x + 5, (f32)p->y + 5);
        CHECK(lo.sel_kind == LO_SEL_PROP && lo.sel == objects - 1);
    }
    lo.panel_tab = LO_TAB_LIST;
    double ms = FrameMs(30);
    CHECK(shu.overflow == 0);

    // 6) Silmek yer acar.
    ed.selected = objects - 1;
    memset(ed.marked, 0, sizeof(ed.marked));
    CHECK(EdDelete() && EdAdd(false) && ed.doc.count == objects && EdLvSave());

    // 7) Elle yazilmis, sinirdan kalabalik oda: alan silinebilir (azaltmak hep serbest), eklemek reddedilir.
    {
        static char extras[ED_EXTRAS_BYTES];
        strcpy_s(extras, sizeof(extras), ed.extras);
        strcat_s(extras, sizeof(extras), "area fazla1 10 10 20 20\narea fazla2 40 10 20 20\n");
        strcpy_s(ed.extras, sizeof(ed.extras), extras);
        CHECK(EdRoomNames(&ed.doc, ed.extras) == MAG_LAYOUT_LIMIT + 2);
        ed.error[0] = 0;
        CHECK(EdAddArea("fazla3") < 0 && strstr(ed.error, "256"));
        ed.selected = 0;
        CHECK(EdDelete() && EdRoomNames(&ed.doc, ed.extras) == MAG_LAYOUT_LIMIT + 1);
    }
    sh.screen = SH_START;
    free(target.memory);
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    printf("PASS: %d checks; crowded room: 256 names (objects + areas + creatures) in the editor and the game, clear refusal when full, events on every creature, frame %.1f ms\n",
           checks, ms);
    return 0;
}
