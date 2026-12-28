// Eksikler 17: yalniz klasik pencerede kalmis isler rol ekranlarinda, gercek tiklamayla: nesneyi kilitle ve editorde gizle (sag
// tik, liste), Tiled/LDtk haritasi (dugme, birakma), gorseli dosyadan yenile, onizlemede basarim, cevirmen tablosu.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lv.status,Error(),MagRoomError());return 1;}}while(0)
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

static bool Repo(wchar_t* out, size_t cap) { // depo koku (ornek haritalar)
    if (!GetCurrentDirectoryW((DWORD)cap, out)) return false;
    for (int k = 0; k < 8; ++k) {
        wchar_t probe[1200];
        swprintf_s(probe, 1200, L"%ls\\examples\\tilemaps\\dungeon.tmx", out);
        if (GetFileAttributesW(probe) != INVALID_FILE_ATTRIBUTES) return true;
        wchar_t* cut = wcsrchr(out, L'\\');
        if (!cut) return false;
        *cut = 0;
    }
    return false;
}
static ShRect At(f32 wx, f32 wy) { // dunya noktasinin tuvaldeki yeri
    return (ShRect){lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom - 1, lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom - 1, 2, 2};
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], file[1300], repo[1024];
    CHECK(GetTempPathW(1024, base) > 0 && Repo(repo, 1024));
    swprintf_s(folder, 1100, L"%lsmag-gaps-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    static u32 pixels[64 * 64];
    for (int i = 0; i < 64 * 64; ++i) pixels[i] = 0xFF0000FFu;
    swprintf_s(file, 1300, L"%ls\\fon.png", folder);
    CHECK(AseSavePng(file, pixels, 32, 32) && EdImportImage(file, "fon") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\n", NULL) >= 0);
    CHECK(Write(RoomFile("@room.start"), "MAG_LAYOUT 1\nroom 1280 720 222B32 100 650\n"
                                         "prop on 480 420 300 40 445566\nprop arka 560 400 100 30 AA8844\nspawn canavar 900 300 @template.kurt\n"));
    CHECK(EdOpenProject(manifest) && EdLvRoom(EdFindAsset("@room.start")));
    mag_project = ed.project;
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1920 * 1080, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.panels[SH_ROLE_LEVEL].side = 200;
    sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none), Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none), Frame(&none);

    // 1) Kilitle: ustteki nesne tuvalde secilmez, altindaki secilir; proje yeniden acilinca da kilitli.
    Click(At(600, 430));
    CHECK(lo.sel_kind == LO_SEL_PROP && !strcmp(ed.doc.props[lo.sel].name, "on"));
    CHECK(RightClick(At(600, 430).x, At(600, 430).y) && MenuPick("Kilitle"));
    CHECK(EdHeld("on") == ED_HELD_LOCK && lo.sel_kind == LO_SEL_NONE && strstr(lv.status, "Kilitlendi"));
    Click(At(600, 425));
    CHECK(lo.sel_kind == LO_SEL_PROP && !strcmp(ed.doc.props[lo.sel].name, "arka"));
    CHECK(EdOpenProject(manifest) && EdLvRoom(EdFindAsset("@room.start")));
    ed_held.project[0] = 0; // dosyadan
    CHECK(EdHeld("on") == ED_HELD_LOCK && EdHeld("arka") == 0);
    // Yaratik gizlenir: cizilmez, secilmez.
    Frame(&none), Frame(&none);
    CHECK(LoCreatureAt(915, 330) == 0 || LoCreatureAt(910, 320) == 0);
    CHECK(EdHold("canavar", ED_HELD_HIDE, true) && LoCreatureAt(915, 330) < 0 && LoCreatureAt(910, 320) < 0);
    // Liste sekmesi: goz ve kilit simgeleri.
    CHECK(Press("lo.ptab", LO_TAB_LIST));
    CHECK(Press("lo.lock", LO_SEL_PROP * 10000 + 0) && EdHeld("on") == 0);
    CHECK(Press("lo.eye", LO_SEL_PROP * 10000 + 1) && EdHeld("arka") == ED_HELD_HIDE);
    Shot(L"build\\bosluk-liste.png");
    CHECK(RightClick(At(200, 200).x, At(200, 200).y) && MenuPick("Kilitleri") && !EdHeldAny());
    CHECK(Has(".editor/kilit.txt", "") && !Has(".editor/kilit.txt", "canavar"));

    // 2) Hazir harita: Karolar kipinde dugme istegi kabuga gider; dosya secilince odaya baglanir ve oynar.
    lo.panel_tab = LO_TAB_ADD;
    lv.mode = LV_MODE_TILES;
    sh.request = SH_REQ_NONE;
    CHECK(Press("lv.map", 0) && sh.request == SH_REQ_IMPORT_MAP);
    sh.request = SH_REQ_NONE;
    swprintf_s(file, 1300, L"%ls\\examples\\tilemaps\\dungeon.tmx", repo);
    ShDropFile(file, 10, 10);
    CHECK(strstr(lv.status, "odaya bağlandı") && EdFindAsset("@tileset.dungeon") >= 0 && Has(RoomFile("@room.start"), "tiles tilemaps/dungeon.mag"));
    Frame(&none), Frame(&none);
    CHECK(lv.mode == LV_MODE_TILES && ed_paint.map.layer_count == 3);
    Shot(L"build\\bosluk-harita.png");
    CHECK(EdNewContent(MAG_CONTENT_ROOM, "zindan") >= 0 && EdLvRoom(EdFindAsset("@room.zindan")));
    swprintf_s(file, 1300, L"%ls\\examples\\tilemaps\\dungeon.ldtk", repo);
    CHECK(LoImportMap(file) && EdFindAsset("@tileset.dungeon_2") >= 0 && Has(RoomFile("@room.zindan"), "tiles tilemaps/dungeon_2.mag")); // ayni ad: _2

    // 3) Gorseli dosyadan yenile: sag tik istegi; kimlik ayni, piksel yeni. Sayfa olan gorselin boyu degisirse uyarir.
    int image = EdFindAsset("@image.fon");
    CHECK(image >= 0);
    strcpy_s(sh.asset_query, sizeof(sh.asset_query), "fon");
    sh.asset_scroll = 0;
    Frame(&none), Frame(&none);
    ShRect row = ShFieldRect(ShId("assets.row", image));
    Shot(L"build\\bosluk-varlik.png");
    CHECK(row.w > 0 && RightClick(row.x + 30, row.y + 8) && MenuPick("Dosyadan yenile"));
    CHECK(sh.request == SH_REQ_REIMPORT_IMAGE && sh.request_arg == image);
    sh.request = SH_REQ_NONE, sh.asset_query[0] = 0;
    for (int i = 0; i < 64 * 64; ++i) pixels[i] = 0xFF00FF00u;
    swprintf_s(file, 1300, L"%ls\\yeni.png", folder);
    CHECK(AseSavePng(file, pixels, 64, 64) && ShReimportImage(image, file));
    const MagImage* im = MagImageAt(MagLoadImage("@image.fon"));
    CHECK(im && im->width == 64 && (im->pixels[0] & 0xFFFFFF) == 0x00FF00);
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.taban", "tilesets/taban.mag", "MAG_TILESET 1\nimage @image.fon\ncell 16 16\nsize 32 32\n", NULL) >= 0);
    CHECK(AseSavePng(file, pixels, 32, 64));
    const int news = sh_news_count;
    CHECK(ShReimportImage(image, file) && sh_news_count == news + 1 && strstr(sh_news[sh_news_count - 1].text, "boyu değişti"));

    // 4) Onizleme: basarim kutusu goz menusunden.
    static GameInput idle;
    ShPvSetRoom(RoomFile("@room.start"));
    for (int i = 0; i < 30; ++i) (void)ShPvTick(&idle, 1.0 / 60.0), Frame(&none);
    CHECK(sh_pv.running && !sh_pv.metrics);
    CHECK(Press("pv.view", 0) && MenuPick("     Başarım") && sh_pv.metrics);
    Frame(&none);
    Shot(L"build\\bosluk-basarim.png");
    CHECK(shu.overflow == 0);

    // 5) Oyna menusu: yalniz .magc varsa giris secimi yok; C de varsa secilir.
    CHECK(Press("top.playmenu", 0) && shf.count == 4);
    {
        ShInput esc = none;
        esc.escape = true;
        Frame(&esc);
        Frame(&none);
    }

    // 6) Cevirmen tablosu: dil bolumunde.
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "mektup") >= 0 && EdNewLanguage("en") >= 0);
    sh.role = SH_ROLE_STORY, stb.section = ST_SEC_LANG;
    Frame(&none), Frame(&none);
    sh_folder_want = false;
    CHECK(Press("stb.export", 0) && Has("lang/tum_metinler.tsv", "item.mektup"));
    CHECK(sh.request == SH_REQ_FOLDER && wcsstr(sh_folder, L"lang"));
    Shot(L"build\\bosluk-ceviri.png");
    CHECK(shu.overflow == 0);
    // 6b) Oyunun genel yazi tipi UI rolunun "Oyunun ayarlari"nda: hazir font tek tikla, boy, eksik harfler, piksel yaziya donus.
    CHECK(Write(ed.project.entries[EdFindAsset("@item.mektup")].file, "MAG_ITEM 1\nname Mektup\ngroup general\ndescription Bir mektup.\npage \xE2\x98\x85 Sevgili dost\n")); // yildiz VT323'te yok
    sh.role = SH_ROLE_UI;
    Frame(&none), Frame(&none);
    CHECK(Press("ui.game", 0) && uiv.game && Secenek("ug.font", 0, "Hazır: VT323"));
    {
        char now[80];
        CHECK(EdSettingValue("font", now, sizeof(now)) && !strcmp(now, "@font.vt323") && EdFindAsset("@font.vt323") >= 0);
        CHECK(Type("ug.fontsize", 0, "32") && EdFontSize(EdFindAsset("@font.vt323")) == 32 && Has("fonts/vt323.mag", "size 32") && Has("fonts/vt323.mag", "license OFL-1.1"));
        CHECK(EdFontMissing(MagFontFind("@font.vt323"), text, sizeof(text)) >= 1 && strstr(text, "\xE2\x98\x85"));
        Frame(&none);
        Shot(L"build\\bosluk-font.png");
        CHECK(shu.overflow == 0);
        // Dosyadan yukle: istek oyunun geneline gider, acik ekrana degil.
        CHECK(Secenek("ug.font", 0, "Dosyadan yükle") && sh.request == SH_REQ_IMPORT_FONT && uiv.font_game);
        wchar_t ttf[1024];
        CHECK(MagEditorAssetPath("fonts/vt323.ttf", ttf, 1024));
        UiFontImported(ttf);
        CHECK(EdSettingValue("font", now, sizeof(now)) && !strcmp(now, "@font.vt323_2") && !uiv.font_game);
        CHECK(Secenek("ug.font", 0, "(motorun piksel yazısı)") && !EdSettingValue("font", now, sizeof(now)));
    }
    // 6c) Yazi tipi paylasimi: .magpaket TTF'yi ve lisansi da tasir; ayni font ikinci kez eklenmez, ayni adla baska TTF yeni adla gelir.
    {
        wchar_t here[1024], pack[1200], other[1200], there[1300], ttf[1024];
        char report[200];
        CHECK(MagEditorAssetPath("project.mag", here, 1024) && GetTempPathW(1024, pack));
        swprintf_s(other, 1200, L"%lsmag-font-%lu", pack, GetCurrentProcessId());
        swprintf_s(there, 1300, L"%ls\\data\\project.mag", other);
        swprintf_s(pack + wcslen(pack), 100, L"mag-font-%lu.magpaket", GetCurrentProcessId());
        const int font = EdFindAsset("@font.vt323");
        CHECK(EdPackExport(&font, 1, pack) == 1);
        CHECK(EdNewProject(other, false) && EdOpenProject(there));
        CHECK(EdPackImport(pack, report, sizeof(report)) == 1 && EdFindAsset("@font.vt323") >= 0 && Has("fonts/vt323.OFL.txt", "OPEN FONT LICENSE"));
        CHECK(MagEditorAssetPath("fonts/vt323.ttf", ttf, 1024) && GetFileAttributesW(ttf) != INVALID_FILE_ATTRIBUTES);
        MagFontsReset();
        mag_project = ed.project;
        CHECK(MagFontFind("@font.vt323") > 0);
        CHECK(EdPackImport(pack, report, sizeof(report)) == 0 && strstr(report, "1 zaten"));
        CHECK(Write("fonts/vt323.ttf", "baska bir font"));
        CHECK(EdPackImport(pack, report, sizeof(report)) == 1 && Has("fonts/vt323_2.mag", "file fonts/vt323_2.ttf"));
        MagFontsReset();
        mag_project = ed.project;
        CHECK(MagFontFind("@font.vt323_2") > 0);
        DeleteFileW(pack);
        CHECK(EdOpenProject(here));
        mag_project = ed.project;
        wchar_t from[1210] = {0};
        wcscpy_s(from, 1200, other);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE, op.pFrom = from, op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    // Icerik turu olmayan rolde (Test) bos liste "+ ile ekle" demez.
    sh.role = SH_ROLE_TEST;
    Frame(&none), Frame(&none);
    CHECK(ShFieldRect(ShId("assets.add", 0)).w == 0 && shu.overflow == 0);
    // 7) Buyuk project.mag (64 KB'tan buyuk): icerik ekleme, satir degistirme, adim sesi ve kimlik degistirme yine calisir.
    static char big[300000];
    CHECK(MagEditorAssetPath("project.mag", manifest, 1024) && EdRead(manifest, text, sizeof(text)));
    size_t at = (size_t)snprintf(big, sizeof(big), "%s", text);
    for (int i = 0; i < 1500; ++i) at += (size_t)snprintf(big + at, sizeof(big) - at, "# uretim notu %04d: bu satir projenin buyudugunu gosterir, icerik degil, yalniz aciklama\n", i);
    CHECK(at > 100000 && EdWriteText(manifest, big) && EdOpenProject(manifest) && EdLvRoom(EdFindAsset("@room.start")));
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "fener") >= 0 && EdAddGameName("yagmur", true));
    CHECK(EdSetManifestLine("palette", "@image.fon", NULL, "palette @image.fon @image.dungeon") && ed.project.palette_count == 1);
    CHECK(EdRenameAsset(EdFindAsset("@item.fener"), "lamba") && EdFindAsset("@item.lamba") >= 0);
    CHECK(EdRead(manifest, big, sizeof(big)) && strstr(big, "uretim notu 1499") && strstr(big, "item.lamba"));
    // Buyuk ayar dosyasi: cizim ayari editorde de okunur; buyuk karo seti oyunda acilir.
    at = (size_t)snprintf(big, sizeof(big), "MAG_SETTINGS 1\n");
    for (int i = 0; i < 160; ++i) at += (size_t)snprintf(big + at, sizeof(big) - at, "# ayar notu %04d: motorun yazilari ve pencereleri cok olunca dosya buyur\n", i);
    snprintf(big + at, sizeof(big) - at, "art_scale 3\n");
    CHECK(at > 9000 && EdRegisterContent(MAG_CONTENT_SETTINGS, "settings.buyuk", "settings/buyuk.mag", big, NULL) >= 0);
    {
        int first = -1;
        for (int i = 0; i < ed.project.count && first < 0; ++i) first = ed.project.entries[i].type == MAG_CONTENT_SETTINGS ? i : -1;
        CHECK(first >= 0 && Write(ed.project.entries[first].file, big));
        EdArtRefresh();
        CHECK(ed_art_scale == 3);
    }
    at = (size_t)snprintf(big, sizeof(big), "MAG_TILESET 1\nimage @image.dungeon\ncell 16 16\nsize 32 32\n");
    for (int i = 0; i < 700; ++i) at += (size_t)snprintf(big + at, sizeof(big) - at, "# karo notu %04d: kurallar ve malzemeler cok olunca dosya buyur\n", i);
    CHECK(at > 40000 && EdRegisterContent(MAG_CONTENT_TILESET, "tileset.buyuk", "tilesets/buyuk.mag", big, NULL) >= 0);
    CHECK(Write("tilemaps/buyuk.mag", "MAG_TILEMAP 1\ntileset @tileset.buyuk\ngrid 8 8\nlayer zemin\nrow 0 1 1\n"));
    {
        static MagTileMap map;
        static char body[4096];
        char why[200] = "";
        CHECK(EdRead(manifest, text, sizeof(text)) && MagParseProject(text, &mag_project));
        CHECK(MagReadDataTextDisk("tilemaps/buyuk.mag", body, sizeof(body)));
        CHECK(MagTilemapParse(body, "tilemaps/buyuk.mag", &map, why, sizeof(why)) || (fprintf(stderr, "%s\n", why), false));
    }
    printf("PASS: %d checks; role screens: lock and hide in the canvas, Tiled/LDtk maps, refresh a picture, performance box, translator table, the game font with its size and missing letters, fonts inside .magpaket, a large project.mag.\n", checks);
    return 0;
}
