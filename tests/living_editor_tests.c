// Eksikler 16, editor: bolgeler, kosullu nesneler, aynalar, boss dovusu, saldirilar ve evreler, oteki yuz kod yazmadan. Hepsi
// kabuktan gercek tiklamayla: Veritabani -> Bolgeler (ekle, adlandir, esik, gorunus, duzey sil), nesnede "Şu olunca var",
// yaratikta arena, alanda yansima, sablonda saldiri ve evre, Dunya'da sag tik ile oteki yuz ve bolge, karo katmaninda kosul,
// kurallar (evre degisince, oteki yuze gec, ortaya cikar, bolgenin hizi), adlarin birlikte tasinmasi ve oyunda calismasi.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lv.status,lru.status,ldb.status,Error(),MagRoomError());return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static void Click(ShRect r) {
    ShInput in = none;
    in.inside = true, in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static bool Seen(const char* key, int index) {
    ShRect r = ShFieldRect(ShId(key, index));
    return r.w > 6 && r.y > 0 && r.y + r.h <= (f32)target.height;
}
// Alan panelde asagidaysa panel (ozellikler) ya da tablo kaydirilir.
static bool Find_(const char* key, int index) {
    Frame(&none);
    if (Seen(key, index)) return true;
    for (int k = 0; k < 60; ++k) {
        li.scroll = (f32)k * 90, ldb.scroll = (f32)k * 90, lo.palette_scroll = k, lv.detail_scroll = (f32)k * 26;
        Frame(&none);
        if (Seen(key, index)) return true;
    }
    return false;
}
static bool Press(const char* key, int index) {
    if (!Find_(key, index)) return false;
    Click(ShFieldRect(ShId(key, index)));
    return true;
}
static bool Type(const char* key, int index, const char* text) {
    if (!Find_(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    ShRect right = {r.x + r.w * 0.62f, r.y, 4, r.h};
    Click(right);
    ShInput in = none;
    in.inside = true, in.mx = right.x, in.my = right.y + right.h * 0.5f;
    in.select_all = true;
    Frame(&in);
    in.select_all = false, in.backspace = true;
    for (int i = 0; i < 40; ++i) Frame(&in);
    in.backspace = false;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0, in.enter = true;
    Frame(&in);
    Frame(&none);
    return true;
}
static bool MenuPick(const char* item) {
    int at = -1;
    for (int i = 0; i < shf.count && at < 0; ++i)
        if (!strncmp(shf.items[i], item, strlen(item))) at = i;
    if (at < 0) return false;
    ShInput in = none;
    in.inside = true, in.mx = shf.box.x + 20, in.my = shf.box.y + 20;
    for (int k = 0; k < 200 && (at < shf.scroll || at >= shf.scroll + shf.lines); ++k) in.wheel = at < shf.scroll ? 1.0f : -1.0f, Frame(&in);
    Frame(&none);
    Click(ShFieldRect(ShId("sh.menu", at)));
    return true;
}
static bool Secenek(const char* key, int index, const char* item) {
    if (!Find_(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    Click((ShRect){r.x + r.w - 24, r.y, 8, r.h});
    return shf.popup && MenuPick(item);
}
static bool RightClick(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    Frame(&in);
    in.rdown = in.rpressed = true;
    Frame(&in);
    in.rdown = in.rpressed = false;
    Frame(&in);
    Frame(&none);
    return shf.popup != 0;
}
static char text[262144];
static bool Has(const char* file, const char* needle) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle) != NULL;
}
static const char* RoomFile(const char* id) {
    const int a = EdFindAsset(id);
    return a >= 0 ? ed.project.entries[a].file : "yok";
}
static bool Write(const char* file, const char* body) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, body);
}
static void Shot(const wchar_t* name) {
    u32* copy = malloc((size_t)target.width * (size_t)target.height * 4);
    if (!copy) return;
    for (int i = 0; i < target.width * target.height; ++i) copy[i] = ((u32*)target.memory)[i] | 0xFF000000u;
    AseSavePng(name, copy, target.width, target.height);
    free(copy);
}
static bool Select(int kind, const char* name) {
    int at = -1;
    EdStructureRefresh();
    if (kind == LO_SEL_PROP)
        for (int i = 0; i < ed.doc.count; ++i) at = !strcmp(ed.doc.props[i].name, name) ? i : at;
    if (kind == LO_SEL_SPAWN)
        for (int i = 0; i < ed_spawn_count; ++i) at = !strcmp(ed_spawns[i].name, name) ? i : at;
    if (kind == LO_SEL_AREA)
        for (int i = 0; i < ed_area_count; ++i) at = !strcmp(ed_areas[i].name, name) ? i : at;
    lv.mode = LV_MODE_OBJECTS;
    lo.sel_kind = kind, lo.sel = at, li.scroll = 0;
    Frame(&none), Frame(&none);
    return at >= 0;
}
static int Region(const char* name) {
    for (int i = 0; i < ed.project.region_count; ++i)
        if (!strcmp(ed.project.regions[i].name, name)) return i;
    return -1;
}
static int Errors(void) {
    ed.links_stale = true, EdRefreshLinks();
    int n = 0;
    for (int i = 0; i < ed_problem_count; ++i)
        if (ed_problems[i].error) ++n, fprintf(stderr, "  sorun: %s\n", ed_problems[i].text);
    return n;
}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], file[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-living-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(EdNewContent(MAG_CONTENT_ROOM, "koridor") >= 0 && EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.dev", "templates/dev.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 300\ndamage 12\nspeed 60\nboss 1\n", NULL) >= 0);
    CHECK(EdAddGameName("gece", true));
    static u32 sheet[16 * 3 * 16];
    for (int i = 0; i < 16 * 3 * 16; ++i) sheet[i] = 0xFF000000u | (u32)(0x304050 + (i % 48) / 16 * 0x202020);
    swprintf_s(file, 1300, L"%ls\\karo.png", folder);
    CHECK(AseSavePng(file, sheet, 16 * 3, 16) && EdImportImage(file, "karo") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.taban", "tilesets/taban.mag", "MAG_TILESET 1\nimage @image.karo\ncell 16 16\nsize 40 40\n", NULL) >= 0);
    CHECK(Write("tilemaps/salon.mag", "MAG_TILEMAP 1\ntileset @tileset.taban\ngrid 32 18\nlayer zemin\nrow 6 1 1 0\nlayer pas\nrow 7 2 2\n"));
    CHECK(Write(RoomFile("@room.start"), "MAG_LAYOUT 1\nwalls front\nroom 1280 720 222B32 300 450\nposition 0 0\ntiles tilemaps/salon.mag\n"
                                         "prop dolap 500 300 64 24 445566\nprop kutu 700 500 40 30 AA8844\narea cam 200 90 80 60\narea golet 800 560 200 80\n"
                                         "area meydan 560 200 500 300\nspawn canavar 900 300 @template.dev\ndoor right 420 @room.koridor\n"));
    CHECK(Write(RoomFile("@room.koridor"), "MAG_LAYOUT 1\nwalls front\nroom 1280 720 222B32 300 450\nposition 1280 0\ndoor left 420 @room.start\n"));
    CHECK(EdOpenProject(manifest) && EdLvRoom(EdFindAsset("@room.start")));
    mag_project = ed.project;

    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1920 * 1080, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_WINDOW;
    sh.panels[SH_ROLE_LEVEL].side = 200;
    sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none), Frame(&none);

    // 1) Oda paneli -> Veritabani -> Bolgeler: yeni bolge acik odayi da icine alir
    lv.mode = LV_MODE_OBJECTS, lo.sel_kind = LO_SEL_ROOM, lo.sel = 0;
    CHECK(Press("li.regions", 0));
    Frame(&none), Frame(&none);
    CHECK(lv.mode == LV_MODE_DATA && ldb.tab == 6 && Press("rgn.add", 0));
    CHECK(ed.project.region_count == 1 && ed.project.regions[0].level_count == 3 && Has("project.mag", "value bolge_1") && Has(RoomFile("@room.start"), "region bolge_1"));
    CHECK(Type("rgn.name", 0, "curume") && Region("curume") == 0 && Has("project.mag", "region curume value bolge_1") && Has("project.mag", "region_level curume 3"));
    CHECK(Has(RoomFile("@room.start"), "region curume"));
    CHECK(Type("rgn.rate", 0, "600") && ed.project.regions[0].rate == 60 && Type("rgn.hp", 0, "40") && ed.project.regions[0].health == 40);
    CHECK(Type("rgn.at", 1 * 4, "30") && ed.project.regions[0].levels[0] == 30); // birinci esik
    CHECK(Type("rgn.vig", 2 * 4, "60") && ed.project.regions[0].look[2].vignette == 60 && ed.project.regions[0].look[1].vignette == 20);
    CHECK(Secenek("rgn.fx", 3, "Kar") && ed.project.regions[0].look[3].particles == 2 && EdRegionShown(&ed.project.regions[0], 2).particles == -2);
    CHECK(Press("rgn.ladd", 0) && ed.project.regions[0].level_count == 4 && ed.project.regions[0].levels[3] == 88 && EdRegionShown(&ed.project.regions[0], 4).particles == 2);
    CHECK(Press("rgn.ldel", 1) && ed.project.regions[0].level_count == 3 && ed.project.regions[0].levels[0] == 50 && ed.project.regions[0].look[1].vignette == 60 &&
          ed.project.regions[0].look[2].particles == 2 && !ed.project.regions[0].look[3].line);
    CHECK(Press("rgn.del", 0) && ed.project.region_count == 1 && strstr(ldb.status, "kullanılıyor")); // oda kullaniyor
    ldb.scroll = 0;
    Frame(&none);
    Shot(L"build\\yasayan-bolgeler.png");

    // 2) Kosullu nesne: secilerek; bolgenin adi degisince kosul da degisir
    CHECK(Select(LO_SEL_PROP, "dolap") && Secenek("li.when", 0, "Bölge düzeyi: curume"));
    CHECK(Has(RoomFile("@room.start"), "when dolap REGION.curume>=1"));
    CHECK(Type("li.when", 8, "2") && Has(RoomFile("@room.start"), "when dolap REGION.curume>=2"));
    CHECK(Press("li.whenenter", 0) && Has(RoomFile("@room.start"), "when dolap REGION.curume>=2 enter"));
    CHECK(Press("li.reflect", 0) && Has(RoomFile("@room.start"), "set dolap reflection"));
    lv.mode = LV_MODE_DATA, ldb.tab = 6, ldb.scroll = 0;
    CHECK(Type("rgn.name", 0, "pas") && Region("pas") == 0 && Has(RoomFile("@room.start"), "when dolap REGION.pas>=2 enter") && Has("project.mag", "region_level pas"));

    // 3) Boss dovusu, kapi kosulu
    CHECK(Select(LO_SEL_SPAWN, "canavar") && Press("li.arena", 0) && Has(RoomFile("@room.start"), "arena canavar"));
    CHECK(Secenek("li.arenaarea", 0, "meydan") && Has(RoomFile("@room.start"), "arena canavar area meydan"));
    lo.sel_kind = LO_SEL_DOOR, lo.sel = 0, li.scroll = 0;
    CHECK(Secenek("li.dwhen", 0, "Olay: gece") && Has(RoomFile("@room.start"), "door right 420 @room.koridor when GAME.gece"));

    // 4) Yansima: alan panelinden ayna, sag tikla "Davranis ekle", bos yerden "Su yansimasi"
    CHECK(Select(LO_SEL_AREA, "cam") && Secenek("li.mirror", 0, "Ayna") && Has(RoomFile("@room.start"), "mirror cam"));
    CHECK(Type("li.mirdelay", 0, "300") && Has(RoomFile("@room.start"), "mirror cam delay 300"));
    CHECK(Select(LO_SEL_AREA, "golet"));
    li.scroll = 0;
    CHECK(EdAddBehavior("golet", ED_BEH_WATER) && Has(RoomFile("@room.start"), "mirror golet water"));
    Frame(&none);
    CHECK(Secenek("li.mirror", 0, "(yok)") && !Has(RoomFile("@room.start"), "mirror golet"));
    CHECK(Press("lo.place", 9)); // paletten su
    CHECK(lo.place == LO_PLACE_WATER);
    LoPlace(1000, 600);
    CHECK(Has(RoomFile("@room.start"), "area su") && Has(RoomFile("@room.start"), "mirror su") && lo.sel_kind == LO_SEL_AREA);
    Frame(&none);
    Shot(L"build\\yasayan-yansima.png");

    // 5) Sablon: saldirilar ve evreler
    lo.sel_kind = LO_SEL_TEMPLATE, lo.tpl_id[0] = 0;
    strcpy_s(lo.tpl_id, sizeof(lo.tpl_id), "template.dev");
    lo.sel = EdFindAsset("@template.dev"), li.scroll = 0;
    CHECK(Secenek("lt.moveadd", 0, ed_move_presets[1].label) && Has("templates/dev.mag", "move ") && lmv.pick[0]);
    char pick[32];
    strcpy_s(pick, sizeof(pick), lmv.pick);
    CHECK(Type("lt.mradius", 0, "140") && Has("templates/dev.mag", "radius 140"));
    CHECK(Type("lt.mwindup", 0, "900") && Has("templates/dev.mag", "windup 900"));
    CHECK(Type("lt.mname", 0, "ezme") && Has("templates/dev.mag", "move ezme") && !strcmp(lmv.pick, "ezme"));
    CHECK(Secenek("lt.moveadd", 0, ed_move_presets[5].label));
    CHECK(Secenek("lt.msummon", 0, "@template.kurt") && Has("templates/dev.mag", "summon @template.kurt"));
    CHECK(Secenek("lt.phases", 0, "3 evre") && Has("templates/dev.mag", "phases 66 33"));
    CHECK(Type("lt.pspeed", 2 * 4, "150") && Has("templates/dev.mag", "phase 3 speed 150"));
    CHECK(Type("lt.pevent1", 0, "DevKizdi") && Has("templates/dev.mag", "event DevKizdi"));
    CHECK(Press("lt.move", 0) && Secenek("lt.mphase", 0, "2. evreden sonra") && Has("templates/dev.mag", "phase 2-4"));
    Shot(L"build\\yasayan-saldiri.png");
    // tabandan gelen saldiri: varyantta kapatilir
    const int variant = EdNewVariant(EdFindAsset("@template.dev"), "dev_kucuk");
    CHECK(variant >= 0);
    strcpy_s(lo.tpl_id, sizeof(lo.tpl_id), "template.dev_kucuk");
    lo.sel_kind = LO_SEL_TEMPLATE, lo.sel = variant, li.scroll = 0;
    CHECK(Press("lt.move", 0) && Press("lt.mdel", 0) && Has(ed.project.entries[variant].file, "none"));

    // 6) Karo katmani: kosul ve oteki yuzde ayirma
    sh.selected_asset = EdFindAsset("@room.start");
    lv.mode = LV_MODE_TILES, lo.sel_kind = LO_SEL_NONE;
    CHECK(EdPaintOpen(EdFindAsset("@room.start")));
    ed_paint.layer = 1;
    Frame(&none), Frame(&none);
    Shot(L"build\\yasayan-katman.png");
    CHECK(Secenek("lv.layerwhen", 1 * 256, "Bölge düzeyi: pas") && Has("tilemaps/salon.mag", "layer pas when REGION.pas>=1"));
    Shot(L"build\\yasayan-katman.png");

    // 7) Dunya: sag tikla oteki yuz ve bolge
    lv.mode = LV_MODE_WORLD;
    Frame(&none), Frame(&none);
    int at = -1;
    EdWorldRefresh();
    for (int i = 0; i < ed_world_count; ++i)
        if (ed_world[i].asset == EdFindAsset("@room.start")) at = i;
    CHECK(at >= 0);
    ShRect box = LoWorldBox(&ed_world[at]);
    CHECK(box.w > 40);
    CHECK(RightClick(box.x + box.w * 0.5f, box.y + box.h * 0.5f) && MenuPick("Öteki yüzünü yarat"));
    const int twin = EdOtherSideOf(EdFindAsset("@room.start"));
    CHECK(twin >= 0 && Has(ed.project.entries[twin].file, "mirror_of @room.start"));
    EdWorldRefresh();
    CHECK(ed_world_count == 4);
    char twin_id[64];
    strcpy_s(twin_id, sizeof(twin_id), ed.project.entries[twin].id);
    Frame(&none), Frame(&none);
    Shot(L"build\\yasayan-dunya.png");
    lo.wfloor = 0; // oteki yuz bir ust katta duruyor
    Frame(&none), Frame(&none);
    int hall = -1;
    for (int i = 0; i < ed_world_count; ++i)
        if (ed_world[i].asset == EdFindAsset("@room.koridor")) hall = i;
    box = LoWorldBox(&ed_world[hall]);
    CHECK(RightClick(box.x + box.w * 0.5f, box.y + box.h * 0.5f) && MenuPick("Bölgesi"));
    Frame(&none);
    CHECK(shf.popup && MenuPick("pas") && Has(RoomFile("@room.koridor"), "region pas"));

    // 8) Kurallar: aynaya dokununca oteki yuz; evre degisince; ortaya cikar; bolgenin hizi
    CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdAddBehavior("kutu", ED_BEH_OTHERSIDE) && Has("main.magc", "OtherSide();"));
    sh.selected_asset = EdFindAsset("@room.start");
    lv.mode = LV_MODE_RULES;
    Frame(&none), Frame(&none);
    CHECK(Secenek("ru.new", 0, "canavar · evre değişince"));
    CHECK(Has(RoomFile("@room.start"), "on canavar phase Kural_start_canavar_phase"));
    CHECK(Secenek("ru.a.k", 0, "Ortaya çıkar") && Has("main.magc", "PRESENT, 1);"));
    Shot(L"build\\yasayan-kural.png");
    CHECK(Secenek("ru.a.a", 0, "kutu") && Secenek("ru.a.a", 0, "dolap") && Has("main.magc", "Set(Find(\"dolap\"), PRESENT, 1);"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 1, "Bölgenin hızı") && Has("main.magc", "RegionRate(REGION_PAS, 50);"));
    CHECK(Press("ru.cadd", 0) && Secenek("ru.c.k", 0, "Bölge düzeyi en az") && Has("main.magc", "RegionLevel(REGION_PAS) >= 1"));
    Shot(L"build\\yasayan-kural.png");
    lv.mode = LV_MODE_DATA, ldb.tab = 6, ldb.scroll = 0;
    CHECK(Type("rgn.name", 0, "curume") && Has("main.magc", "REGION_CURUME") && !Has("main.magc", "REGION_PAS") && Has("main.magc", "region curume 1") &&
          Has("tilemaps/salon.mag", "REGION.curume>=1") && Has(RoomFile("@room.koridor"), "region curume"));

    // 9) Denetim: tanimsiz olay uyari, hata yok; yanlis bolge adi hata
    CHECK(Errors() == 0);
    bool warned = false;
    for (int i = 0; i < ed_problem_count; ++i) warned |= strstr(ed_problems[i].text, "DevKizdi") != NULL;
    CHECK(warned);
    char say[400];
    CHECK(EdExplainSay("phase 2: event DevKizdi is not defined", say, sizeof(say)) && strstr(say, "2. evre 'DevKizdi'"));

    for (int i = 0; i < ed_problem_count; ++i) { // aynadan gidilen oda "gidilemez" sayilmaz; aciklama Turkce
        CHECK(!strstr(ed_problems[i].text, "@room.start_oteki"));
        CHECK(!strstr(ed_problems[i].text, "DevKizdi") || strstr(ed_problems[i].say, "2. evre 'DevKizdi'"));
    }
    // Bozuk kosul, bolge ve klip denetimde yakalanir
    CHECK(Has(RoomFile("@room.koridor"), "region curume") && EdLvRoom(EdFindAsset("@room.koridor")) && EdLvSetRoomText("region", "yok") && EdLvSave() && Errors() == 1);
    CHECK(strstr(ed_problems[0].text, "region yok is not in project.mag") || strstr(ed_problems[1].text, "region yok is not in project.mag"));
    static const char hall_room[] = "MAG_LAYOUT 1\nwalls front\nroom 1280 720 222B32 300 450\nposition 1280 0\nregion curume\nprop kapi 600 300 40 30 445566\n"
                                    "when kapi REGION.%s>=1\ndoor left 420 @room.start\n";
    char body[400];
    snprintf(body, sizeof(body), hall_room, "yok");
    CHECK(Write(RoomFile("@room.koridor"), body) && Errors() > 0);
    snprintf(body, sizeof(body), hall_room, "curume");
    CHECK(Write(RoomFile("@room.koridor"), body) && Errors() == 0);
    CHECK(EdLvRoom(EdFindAsset("@room.koridor")));
    CHECK(Has("templates/kurt.mag", "kind enemy"));
    CHECK(Write("templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\nmove isir shape arc event KurtIsirdi summon @template.olmayan\n") && Errors() > 0);
    CHECK(Write("templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\n") && Errors() == 0);
    CHECK(EdGoToEvent("DevKizdi") && Has("main.magc", "event DevKizdi()")); // panelde → : yoksa yazar

    // 10) Oyunda: aynadan gecis, evre kurali ve bolge
    CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Steps(30) && !MagRoomError()[0]);
    CHECK(!Get(Find("dolap"), PRESENT) && Get(Find("canavar"), PHASE) == 1);
    CHECK(Set(Find("canavar"), HEALTH, 150) && Steps(30) && Get(Find("canavar"), PHASE) == 2);
    CHECK(Place(PLAYER, Get(Find("kutu"), X), Get(Find("kutu"), Y) + 40) && Steps(3));
    MagKitFire("Kural_start_kutu_use");
    CHECK(Steps(120) && Here() == MAG_ROOM_BASE - MagContentOrdinal("@room.start_oteki", MAG_CONTENT_ROOM) && !strcmp(twin_id, "room.start_oteki"));
    EdStop();

    // 11) Oteki yuz odasinda: karolari ayir, asil odaya don; hicbir pencerede yazi tasmaz
    CHECK(EdLvRoom(EdFindAsset("@room.start_oteki")));
    sh.selected_asset = EdFindAsset("@room.start_oteki");
    lv.mode = LV_MODE_TILES;
    CHECK(EdPaintOpen(EdFindAsset("@room.start_oteki")));
    Frame(&none), Frame(&none);
    CHECK(Press("lv.detach", 0) && Has(RoomFile("@room.start_oteki"), "tiles ") && !(ed_paint.mirror > 0));
    lv.mode = LV_MODE_OBJECTS, lo.sel_kind = LO_SEL_ROOM, lo.sel = 0, li.scroll = 0;
    CHECK(ed.mirror[0] && Has(RoomFile("@room.start_oteki"), "mirror_of"));
    Frame(&none), Frame(&none);
    Shot(L"build\\yasayan-oteki.png");
    CHECK(Find_("li.regions", 0));
    Shot(L"build\\yasayan-oteki.png");
    CHECK(Find_("li.osbase", 0));
    CHECK(Find_("li.osfree", 0));
    Shot(L"build\\yasayan-oteki.png");
    CHECK(Press("li.osfree", 0) && !Has(RoomFile("@room.start_oteki"), "mirror_of"));
    static const int sizes[3][2] = {{1700, 1000}, {1280, 720}, {1920, 1080}};
    for (int k = 0; k < 3; ++k) {
        target.width = sizes[k][0], target.height = sizes[k][1], target.pitch = sizes[k][0] * 4;
        lv.mode = LV_MODE_DATA, ldb.tab = 6;
        for (int s = 0; s < 6; ++s) {
            ldb.scroll = (f32)s * 160;
            shu.overflow = 0;
            Frame(&none);
            if (shu.overflow) fprintf(stderr, "tasma: %d x %d, %d\n", target.width, target.height, shu.overflow);
            CHECK(!shu.overflow);
        }
    }
    // 12) Paket: ekran bolgeyi ve stati kullaniyor, sablon stati ve hasar turunu; ikinci projeye hepsi gelir
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    CHECK(EdSetManifestLine("stat", "zirh", NULL, "stat zirh 5 min 0 max 100") && EdSetManifestLine("stat", "inat", NULL, "stat inat 1") &&
          EdSetManifestLine("damage", "ates", NULL, "damage ates zirh") && EdSetManifestLine("ability", "isik", NULL, "ability isik cooldown 2 event DevKizdi"));
    CHECK(Write("templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\nmove isir shape arc type ates\n"));
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.bozulma", "ui/bozulma.mag",
                            "MAG_SCREEN 1\ndesign 1280 720\ngauge b 20 20 200 20 bind=REGION.curume.percent max=100\n", NULL) >= 0);
    CHECK(Errors() == 0);
    int chosen[2] = {EdFindAsset("@template.kurt"), EdFindAsset("@ui.bozulma")};
    wchar_t pack[1300];
    char report[200];
    swprintf_s(pack, 1300, L"%ls\\yasayan.magpaket", folder);
    CHECK(EdPackExport(chosen, 2, pack) == 2);
    swprintf_s(project, 1200, L"%ls\\ikinci", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(EdPackImport(pack, report, sizeof(report)) == 2);
    CHECK(ed.project.damage_count == 1 && ed.project.stat_count == 1 && ed.project.ability_count == 0 && Region("curume") == 0);
    CHECK(ed.project.regions[0].level_count == 3 && ed.project.regions[0].look[1].vignette == 60 && ed.project.regions[0].health == 40);
    CHECK(EdPackImport(pack, report, sizeof(report)) == 0 && ed.project.region_count == 1);
    printf("PASS: %d checks; living world in the editor: regions tab, conditions by picking, arena, mirrors, moves and phases, other side and region from the world map, layer condition, rules, renames everywhere, in the game.\n", checks);
    return 0;
}
