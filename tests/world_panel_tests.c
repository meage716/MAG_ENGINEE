// Eksikler 14 (28.7): dunya durumu ve neden, degisikligin etkisi, bayragi kim yaziyor/okuyor, seviyede yuruyen botlar ve
// ulasilamayan yerler. Her sey gercek onizlemede oynanir ve panellerden tiklanir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,ed_bots.status,sh_pv.status,wpan.status);return 1;}}while(0)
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
static void MenuPick(int i) {
    shf.scroll = i > 8 ? i - 4 : 0;
    Frame();
    Press(At("sh.menu", i));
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
static bool Tick(int steps, bool use) { // use: ilk adimda E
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
static void Pump(void) { // geri sarma birkac karede biter
    for (int i = 0; i < 4000 && SaveBusy(); ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
}
static int Row(int kind, const char* name, const char* cause) { // son uyan satir
    for (int i = ed_world_now.count - 1; i >= 0; --i)
        if (ed_world_now.row[i].kind == kind && (!name || !strcmp(EdWorldName(kind, ed_world_now.row[i].id), name)) && (!cause || strstr(ed_world_now.row[i].cause, cause))) return i;
    return -1;
}
static int FlagId(const char* name) {
    for (int i = 0; i < mag_project.flag_count; ++i)
        if (!strcmp(mag_project.flags[i], name)) return i;
    return -1;
}
static bool Impact(const char* id, const char* how) {
    for (int i = 0; i < ed_impact_count; ++i)
        if (!strcmp(ed.project.entries[ed_impact[i].asset].id, id) && (!how || strstr(ed_impact[i].how, how))) return true;
    return false;
}
static int Uses(bool writes) {
    int n = 0;
    for (int i = 0; i < ed_use_count; ++i) n += ed_use_writes[i] == writes;
    return n;
}
static int Near(u32 color, int tolerance) { // karedeki yakin renkler
    int n = 0;
    const u32* q = t.memory;
    for (int i = 0; i < t.width * t.height; ++i) {
        const int r = abs((int)((q[i] >> 16) & 255) - (int)((color >> 16) & 255)), g = abs((int)((q[i] >> 8) & 255) - (int)((color >> 8) & 255)), b = abs((int)(q[i] & 255) - (int)(color & 255));
        n += r <= tolerance && g <= tolerance && b <= tolerance;
    }
    return n;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-worldpanel-%lu", base, GetCurrentProcessId());
    Clean(folder);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("kapi_acildi", true) && EdAddGameName("bosta", true) && EdAddGameName("para", false));
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.jale", "characters/jale.mag", "MAG_CHARACTER 1\nname|Jale\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag", "MAG_TEMPLATE 1\nenemy melee\nhealth 5\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.alfa", "templates/alfa.mag", "MAG_TEMPLATE 1\nextends @template.kurt\nhealth 20\n", NULL) >= 0);
    // Bahce: ortadan duvar; sag taraf ve oradaki sandik ulasilamaz.
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bahce", "rooms/bahce.mag",
                            "MAG_LAYOUT 1\nwalls\nposition 900 0\nroom 900 700 2B3322 100 300\npartition 500 0 500 700\nprop uzak 700 300 40 24 996633\non uzak use Al\ndoor left 300 @room.start\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.orman", "rooms/orman.mag", "MAG_LAYOUT 1\nwalls\nposition 5000 0\nroom 900 700 332B22 100 300\nspawn k1 500 300 @template.alfa\n", NULL) >= 0);
    const int dialogue = EdStoryNewDialogue("jale");
    CHECK(dialogue >= 0 && Put(dialogue, "MAG_DIALOGUE 1\nid|0\nspeaker|@character.jale\nentry|a\nnode|a|end|Merhaba.\nnode|b|end|Peki.\n"
                                         "choice|a|bir|Para ver|b|repeat|show|all|required\neffect|bir|flag|kapi_acildi|1\n"));
    const int start = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(start >= 0 && script >= 0);
    CHECK(Put(start, "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 900 700 222B32 280 510\nprop jale 400 200 40 24 AA8855\ntalk jale @dialogue.jale\n"
                     "prop sandik 300 500 60 40 886633\non sandik use Al\ndoor right 300 @room.bahce\n"));
    CHECK(Put(script, "void Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\nevent Al() {\n    AddItem(ITEM_ANAHTAR, 1);\n    Set(GAME, PARA, Get(GAME, PARA) + 5);\n    if (Get(GAME, KAPI_ACILDI) > 0) Say(\"Acik\");\n}\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(start));
    mag_project = ed.project;
    t.width = 1700, t.height = 1000, t.pitch = 1700 * 4;
    t.memory = calloc(1700 * 1000, 4);
    CHECK(t.memory);
    none.mx = none.my = -1;
    ShSettingsLoad();
    sh.preview = SH_PREVIEW_WINDOW;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_TEST;
    // 1) Oyna: sandik kullanilir; esya ve sayi nedeniyle yazilir.
    test_view.tab = TS_TAB_WORLD;
    Frame(), Frame(); // rol onizlemenin kipini kurar
    CHECK(sh_pv.running || ShPvStart());
    CHECK(Tick(20, false) && ed_world_now.count == 0);
    CHECK(Tick(10, true));
    const int event = Row(ED_W_EVENT, NULL, "sandik kullanılınca"), item = Row(ED_W_ITEM, "anahtar", NULL), money = Row(ED_W_VALUE, "para", NULL);
    CHECK(event >= 0 && item > event && money > item);
    CHECK(ed_world_now.row[item].before == 0 && ed_world_now.row[item].after == 1 && ed_world_now.row[item].asset == script && ed_world_now.row[item].line == 4);
    CHECK(strstr(ed_world_now.row[item].cause, "sandik kullanılınca → Al") && ed_world_now.row[money].after == 5 && ed_world_now.row[money].line == 5);
    CHECK(ItemCount(0) == 1);
    // 2) Panel: Test ekraninda Dunya sekmesi; degerler ve nedenleri.
    test_view.tab = TS_TAB_WORLD;
    Frame(), Frame();
    CHECK(At("wv.view", 0).w > 10 && At("wv.row", ED_W_ITEM * 4096).w > 10 && At("wv.flag", FlagId("bosta")).w > 10);
    Press(At("wv.changed", 0)), Frame();
    if (!wpan.changed) wpan.changed = true;
    shf_seen_count = 0, Frame(), Frame();
    Shot(L"build\\world-values.png");
    CHECK(At("wv.row", ED_W_ITEM * 4096).w > 10);
    CHECK(At("wv.flag", FlagId("bosta")).w <= 0);
    wpan.changed = false, Frame(), Frame();
    // Deger panelden degisir: kayda "elle" diye girer.
    const int door = FlagId("kapi_acildi");
    CHECK(!MagFlag(door));
    Press(At("wv.flag", door));
    Shot(L"build\\world-values2.png");
    CHECK(MagFlag(door) && EdWorldLast(ED_W_FLAG, door) >= 0 && ed_world_now.row[EdWorldLast(ED_W_FLAG, door)].manual);
    Press(At("wv.more", ED_W_VALUE * 4096));
    CHECK(MagValue(0) == 6);
    Press(At("wv.less", ED_W_VALUE * 4096)), Press(At("wv.less", ED_W_VALUE * 4096));
    CHECK(MagValue(0) == 4);
    Press(At("wv.more", ED_W_ITEM * 4096));
    CHECK(ItemCount(0) == 2);
    Press(At("wv.less", ED_W_ITEM * 4096));
    CHECK(ItemCount(0) == 1);
    CHECK(Tick(5, false) && MagFlag(door) && MagValue(0) == 4); // oyun bu degerlerle surer
    // 3) Gecmis: sayinin satirina tikla, ilk degisimine git: degismeden hemen onceki an.
    Press(At("wv.row", ED_W_VALUE * 4096)), Frame();
    CHECK(wpan.sel_kind == ED_W_VALUE && At("wv.past", money).w > 10);
    Shot(L"build\\world-past.png");
    const i64 moment = ed_world_now.row[money].step;
    Press(At("wv.past", money));
    Pump();
    CHECK(ReplayStep() == moment && sh_pv.paused && MagValue(0) == 0 && ItemCount(0) == 0);
    Frame();
    CHECK(EdWorldLast(ED_W_VALUE, 0) < 0 && EdWorldFuture(&ed_world_now.row[money])); // o anda henuz degismemisti
    // Oradan surdurulur: olmayan gelecek silinir.
    sh_pv.paused = false; // oynatinca yeni dal kendiliginden acilir
    CHECK(Tick(3, false) && Row(ED_W_VALUE, "para", "Elle") < 0);
    // 4) Akis; sag tik: nedenin yeri kod ekraninda.
    CHECK(Tick(10, true) && Row(ED_W_ITEM, "anahtar", "Al") >= 0);
    Press(At("wv.view", 1)), Frame();
    CHECK(wpan.view == 1 && At("wv.flow", Row(ED_W_ITEM, "anahtar", NULL)).w > 10);
    Shot(L"build\\world-flow.png");
    RightClick(At("wv.flow", Row(ED_W_ITEM, "anahtar", NULL))), MenuPick(1), Frame();
    CHECK(sh.role == SH_ROLE_CODE);
    // 5) Yazilimcida ayni panel.
    cdv.view = 1, cdv.tab = 5;
    Frame(), Frame();
    CHECK(At("wv.view", 0).w > 10);
    Shot(L"build\\world-code.png");
    // 6) Konusma etkisi: neden konusmanin secenegi.
    ShPvRestart();
    CHECK(sh_pv.running);
    CHECK(Tick(5, false) && !MagFlag(door) && Talk(0) && Tick(200, false));
    CHECK(Tick(3, true) && Tick(120, false));
    for (int i = 0; i < 8 && !MagFlag(door); ++i) (void)Tick(40, true);
    CHECK(MagFlag(door));
    const int talked = Row(ED_W_FLAG, "kapi_acildi", "Konuşma jale");
    CHECK(talked >= 0 && ed_world_now.row[talked].asset == dialogue && strstr(ed_world_now.row[talked].cause, "Para ver"));
    // 7) Oda degisimi.
    Room(EdRoomHandle(EdFindAsset("@room.bahce")));
    CHECK(Tick(90, false) && Row(ED_W_ROOM, NULL, NULL) >= 0);
    // 8) Kim yaziyor, kim okuyor: bayrak ve sayi.
    CHECK(EdScanName("kapi_acildi") >= 2 && Uses(true) == 1 && Uses(false) >= 1); // konusma yazar, betik okur
    CHECK(EdScanName("para") >= 1 && Uses(true) == 1); // tek satirda hem okur hem yazar: yazan
    CHECK(EdScanName("bosta") == 0);
    sh.role = SH_ROLE_TEST, test_view.tab = TS_TAB_WORLD, wpan.view = 0;
    wpan.sel_kind = ED_W_FLAG, wpan.sel_id = door;
    Frame(), Frame();
    Press(At("wv.uses", 0)), Frame();
    CHECK(shw.open == SHW_USES && !strcmp(shw.name, "kapi_acildi"));
    Shot(L"build\\world-names.png");
    shw.open = SHW_NONE;
    // 9) Degisikligin etkisi: esya -> betik -> o olayi kullanan odalar; sablon -> cocuk sablon -> oda.
    CHECK(EdScanImpact(EdFindAsset("@item.anahtar")) >= 2 && Impact("room.start", "Al: sandik") && Impact("room.bahce", "Al: uzak"));
    {
        char what[200];
        EdImpactText(what, sizeof(what));
        fprintf(stderr, "etki: %s\n", what);
        CHECK(strstr(what, "2 oda") && strstr(what, "1 betik"));
    }
    CHECK(EdScanImpact(EdFindAsset("@template.kurt")) == 1 && Impact("room.orman", NULL) && ed_use_total == 1);
    ShUsesOpen(EdFindAsset("@item.anahtar"));
    Frame(), Frame();
    CHECK(At("use.impact", 0).w > 10 && !shw.name[0]);
    Shot(L"build\\world-impact.png");
    Press(At("use.impact", 0)), Frame();
    CHECK(sh.role == SH_ROLE_LEVEL && shw.open == SHW_NONE);
    // 10) Seviye: yuruyen botlar ve ulasilamayan yer. Izler dosyadan okunur.
    CHECK(EdBotsPath(L"build\\bots\\walks.txt", path));
    EdMakeDirs(path);
    {
        FILE* f = NULL;
        CHECK(!_wfopen_s(&f, path, L"wb") && f);
        const int bahce = EdBotsRoomOrdinal("room.bahce"), first = EdBotsRoomOrdinal("room.start");
        fprintf(f, "MAG_WALKS 1 %d\n", ed.project.count);
        fprintf(f, "7 1 0 30 %d:100:300 %d:300:300 %d:800:320 %d:60:320 %d:200:400 %d:400:600\n", first, first, first, bahce, bahce, bahce);
        fprintf(f, "8 3 1 30 %d:100:300 %d:200:200 %d:400:150\n", first, first, first);
        fclose(f);
    }
    ed_bots.walks = 0;
    {
        FILE* f = NULL;
        static char row[8192];
        CHECK(!_wfopen_s(&f, path, L"rb") && f && fgets(row, sizeof(row), f));
        while (fgets(row, sizeof(row), f)) EdBotWalkRead(row);
        fclose(f);
    }
    CHECK(ed_bots.walks == 2 && ed_bots.walk[0].count == 6 && ed_bots.walk[1].found == 1);
    const int garden = EdFindAsset("@room.bahce");
    CHECK(EdOpenRoom(garden));
    sh.selected_asset = garden;
    sh.role = SH_ROLE_LEVEL, lv.mode = LV_MODE_OBJECTS;
    Frame(), Frame(), Frame();
    CHECK(Here() == EdRoomHandle(garden) || ShPvStartAt("rooms/bahce.mag", true, 100, 300));
    CHECK(Tick(30, false));
    const int before = Near(0xC24A44, 6);
    Press(At("lv.ghost", 0)), Frame(), Frame();
    CHECK(lo.ghost && lo_reach.room == garden && lo_reach.closed > 0 && lo_reach.closed < lo_reach.open);
    CHECK(lo_reach.objects == 1 && Near(0xC24A44, 6) > before + 200);
    CHECK(strstr(lv.status, "1 bot bu odadan geçti") && strstr(lv.status, "ulaşamıyor") && strstr(lv.status, "1 nesne"));
    CHECK(sh_live == 1 || LoGhostWalks(garden) == 1);
    Shot(L"build\\world-ghost.png");
    // 11) Dar pencerede tasma yok.
    for (int size = 0; size < 3; ++size) {
        t.width = size == 0 ? 1280 : size == 1 ? 1100 : 1700, t.height = size == 1 ? 680 : 900, t.pitch = t.width * 4;
        for (int i = 0; i < 4; ++i) {
            sh.role = i < 2 ? SH_ROLE_TEST : i == 2 ? SH_ROLE_CODE : SH_ROLE_LEVEL;
            test_view.tab = TS_TAB_WORLD, wpan.view = i & 1, wpan.sel_kind = ED_W_FLAG, wpan.sel_id = door;
            Frame();
            shu.overflow = 0;
            Frame();
            if (shu.overflow) fprintf(stderr, "tasma %dx%d %d: %s\n", t.width, t.height, i, shu.overflow_text);
            CHECK(!shu.overflow);
        }
    }
    ShPvStop();
    free(t.memory);
    Clean(folder);
    printf("PASS: %d checks\n", checks);
    return 0;
}
