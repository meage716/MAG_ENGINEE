// Palet degistirme (28.4): cizimin renkleri palet resminden; nesne, oyuncu, ara sahne katmani PALETTE numarasiyla secer.
// Motor: renkler birebir, donen ve aynalanan cizim, gecersiz numara, geri sarma, ekran karti = yazilim, onbellek dolunca
// cizim kendi renkleriyle kalir. Editor: cizimden palet uret, satir ekle/sil, renk yaz, geri al, eksik renkleri ekle, palet
// penceresi (cizime tikla, renk yaz, burada kullan), olay sayfasi eylemi, proje denetimi, paket.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagProjectError());return 1;}}while(0)
enum { W = 16, H = 24, COAT = 0x203040, SKIN = 0xC08060, LINE = 0x101010, RED = 0xAA2020, BLUE = 0x2050D0 };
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
    in.mx = x;
    in.my = y;
    return in;
}
static void ClickAt(f32 x, f32 y, bool ctrl) {
    ShInput in = At(x, y);
    in.ctrl = ctrl;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
}
static bool Press(const char* key, int index) {
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    for (f32 y = 0; r.w <= 0 && y < 4000; y += 200) { // seviye paneli kayar
        li.scroll = y;
        Frame(&none);
        r = ShFieldRect(ShId(key, index));
    }
    if (r.w <= 0) return false;
    ClickAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
    return true;
}
static bool Type(const char* key, int index, const char* value) { // alana yaz, Enter
    ShRect r = ShFieldRect(ShId(key, index));
    if (r.w <= 0) return false;
    ClickAt(r.x + r.w * 0.62f, r.y + r.h * 0.5f, false);
    ShInput in = At(r.x + r.w * 0.62f, r.y + r.h * 0.5f);
    in.select_all = in.ctrl = true;
    Frame(&in);
    in = At(r.x + r.w * 0.62f, r.y + r.h * 0.5f);
    for (const char* p = value; *p; ++p) in.chars[in.char_count++] = *p;
    Frame(&in);
    in = At(r.x + r.w * 0.62f, r.y + r.h * 0.5f);
    in.enter = true;
    Frame(&in);
    Frame(&none);
    return true;
}
static u32 Pixel(int x, int y) { // cizim: dis cizgi, ceket, ten; cevresi saydam
    if (x < 2 || x > 13 || y < 2) return 0;
    if (x == 2 || x == 13 || y == 2) return 0xFF000000u | LINE;
    return 0xFF000000u | (y < 10 ? SKIN : COAT);
}
static int Count(const GameOffscreenBuffer* b, u32 color) {
    int n = 0;
    for (int i = 0; i < b->width * b->height; ++i) n += (((const u32*)b->memory)[i] & 0xFFFFFF) == color;
    return n;
}
static bool Draw(void) { return Engine_Step(NULL) && Engine_Draw(&sh_pv.frame); }
static int Seen(u32 color) { return Count(&sh_pv.frame, color); }
static bool RoomHas(const char* line) {
    wchar_t path[1024];
    return MagEditorAssetPath(ed.file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, line);
}
static bool ManifestHas(const char* line) { return EdRead(ed_manifest_path, text, sizeof(text)) && strstr(text, line); }
static void FillBig(u32* p, int w, int h) {
    for (int i = 0; i < w * h; ++i) p[i] = 0xFF000000u | COAT;
}
static bool Shot(const wchar_t* path) {
    u32* m = target.memory;
    for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
    return AseSavePng(path, m, target.width, target.height);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], file[1300], pack[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-palet-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    static u32 px[W * H];
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) px[y * W + x] = Pixel(x, y);
    swprintf_s(file, 1300, L"%ls\\nobetci.png", root);
    CHECK(AseSavePng(file, px, W, H) && EdImportImage(file, "nobetci") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kisi", "animations/kisi.animag",
                            "MAG_ANIM 1\nsheet @image.nobetci 16 24\ndirections 1\nnative\nclip idle 0 0 1 4 loop\nclip walk 0 0 1 4 loop\n", NULL) >= 0);

    // --- Model: cizimden palet, satir, renk, geri al.
    #define IMAGE EdFindAsset("@image.nobetci")
    u32 colors[MAG_PALETTE_COLORS];
    CHECK(EdPaletteColors(IMAGE, colors, MAG_PALETTE_COLORS) == 3 && colors[0] == LINE); // griler once
    CHECK(EdPaletteAsset(IMAGE) < 0 && EdPaletteRows(IMAGE) == 0);
    EdJournalBreak();
    CHECK(EdPaletteNew(IMAGE) && EdPaletteRows(IMAGE) == 1 && EdFindAsset("@image.nobetci_palet") >= 0);
    CHECK(ManifestHas("palette @image.nobetci @image.nobetci_palet"));
    EdJournalBreak();
    CHECK(EdUndoAll(false) && EdPaletteRows(IMAGE) == 0 && EdFindAsset("@image.nobetci_palet") < 0 && !ManifestHas("palette"));
    CHECK(EdUndoAll(true) && EdPaletteRows(IMAGE) == 1);
    int coat = -1, skin = -1;
    for (int i = 0; i < 3; ++i) coat = colors[i] == COAT ? i : coat, skin = colors[i] == SKIN ? i : skin;
    CHECK(coat > 0 && skin > 0);
    u32 row[3] = {colors[0], colors[1], colors[2]};
    row[coat] = RED;
    EdJournalBreak();
    CHECK(EdPaletteWrite(IMAGE, 1, row, 3));
    int added = 0;
    EdJournalBreak();
    CHECK(EdPaletteAdd(IMAGE, 1, &added) && added == 2 && EdPaletteRows(IMAGE) == 2);
    row[coat] = BLUE;
    EdJournalBreak();
    CHECK(EdPaletteWrite(IMAGE, 2, row, 3) && (EdPaletteImage(IMAGE)->pixels[2 * 3 + coat] & 0xFFFFFF) == BLUE);
    CHECK((EdPaletteImage(IMAGE)->pixels[coat] & 0xFFFFFF) == COAT && (EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == RED);
    EdJournalBreak();
    CHECK(EdUndoAll(false) && (EdPaletteImage(IMAGE)->pixels[2 * 3 + coat] & 0xFFFFFF) == RED && EdUndoAll(true));
    CHECK((EdPaletteImage(IMAGE)->pixels[2 * 3 + coat] & 0xFFFFFF) == BLUE);
    CHECK(!EdPaletteWrite(IMAGE, 3, row, 3) && !EdPaletteWrite(IMAGE, 0, row, 3)); // ilk satir cizimin renkleri: yazilmaz
    // Yazim denetimi: gorsel iki kez, ayni gorsel, kayitsiz palet.
    {
        static MagProject check;
        char bad[400];
        const char* lines[4] = {"palette @image.a @image.a", "palette @image.a", "palette @image.a @image.yok", "palette @image.a @image.b\npalette @image.a @image.b"};
        for (int i = 0; i < 4; ++i) {
            snprintf(bad, sizeof(bad), "MAG_PROJECT 1\nimage image.a a.png\nimage image.b b.png\n%s\n", lines[i]);
            CHECK(!MagParseProject(bad, &check));
        }
        snprintf(bad, sizeof(bad), "MAG_PROJECT 1\npalette @image.a @image.b\nimage image.a a.png\nimage image.b b.png\n");
        CHECK(MagParseProject(bad, &check) && check.palette_count == 1);
    }

    // --- Oda: iki nesne ve animasyonlu oyuncu; oyundaki cizim.
    target.width = 1600, target.height = 950, target.pitch = 1600 * 4;
    target.memory = calloc(1600 * 950, 4);
    CHECK(target.memory);
    ShSettingsLoad();
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none), Frame(&none);
    CHECK(ed.loaded && EdLvSetRoomShape(ed.doc.width, ed.doc.height, 0x202020, 300, 300) && EdLvSave());
    for (int i = ed.doc.count - 1; i >= 0; --i) {
        ed.selected = i;
        CHECK(EdDelete() && EdLvSave());
    }
    CHECK(EdSetSettingKey("player_animation", "@anim.kisi"));
    static MagLayout next;
    next = ed.doc;
    for (int i = 0; i < 2; ++i) {
        MagLayoutProp* p = &next.props[next.count++];
        memset(p, 0, sizeof(*p));
        strcpy_s(p->name, sizeof(p->name), i ? "ikinci" : "kutu");
        p->x = 120 + i * 200, p->y = 200, p->w = 30, p->d = 12, p->color = 0x8A8A8A;
        strcpy_s(p->sprite, sizeof(p->sprite), "@image.nobetci");
    }
    CHECK(EdCommitAll(&next, ed.extras) && EdLvSave());
    ShPvStart();
    CHECK(sh_pv.running && !sh_pv.failed && Draw());
    int one = Seen(COAT) / 3, body = Seen(SKIN); // iki nesne ve oyuncu ayni boyda
    CHECK(one > 200 && Seen(COAT) == one * 3 && Seen(RED) == 0 && MagPaletteCount(MagLoadImage("sprites/nobetci.png")) == 2);
    int box = Find("kutu");
    CHECK(Get(box, PALETTE) == 0 && Set(box, PALETTE, 1) && Get(box, PALETTE) == 1 && Draw());
    CHECK(Seen(RED) == one && Seen(COAT) == one * 2 && Seen(SKIN) == body);
    CHECK(Set(PLAYER, PALETTE, 2) && Get(PLAYER, PALETTE) == 2 && Draw());
    CHECK(Seen(RED) == one && Seen(COAT) == one && Seen(BLUE) == one && Seen(SKIN) == body);
    CHECK(mag_image_palette == 0); // sonraki cizime sizmaz
    CHECK(!Set(box, PALETTE, -1) && !Set(box, PALETTE, 256) && Get(box, PALETTE) == 1);
    CHECK(Set(box, PALETTE, 200) && Draw() && Seen(RED) == 0 && Seen(COAT) == one * 2); // olmayan palet: kendi renkleri
    CHECK(Set(box, PALETTE, 1) && Set(box, FLIP, 1) && Draw() && Seen(RED) == one);
    CHECK(Set(box, ROTATION, 90) && Draw() && Seen(RED) > one * 9 / 10 && Seen(RED) < one * 11 / 10);
    // Ekran karti ayni kareyi verir.
    if (MagGpuInit(NULL, sh_pv.frame.width, sh_pv.frame.height, true) && MagGpuActive()) {
        u32* gpu = malloc((size_t)sh_pv.frame.width * sh_pv.frame.height * 4);
        CHECK(gpu && Draw() && MagGpuReadback(gpu));
        int red = 0, bad = 0;
        for (int i = 0; i < sh_pv.frame.width * sh_pv.frame.height; ++i) {
            red += (gpu[i] & 0xFFFFFF) == RED;
            bad += (gpu[i] & 0xFFFFFF) != (((u32*)sh_pv.frame.memory)[i] & 0xFFFFFF);
        }
        fprintf(stderr, "gpu red %d, soft red %d, differing %d\n", red, Seen(RED), bad);
        CHECK(red > one * 9 / 10 && bad < sh_pv.frame.width * sh_pv.frame.height / 200);
        free(gpu);
        MagGpuShutdown();
    }
    // Geri sarma: palet oyun durumudur.
    CHECK(Draw());
    i64 here = (i64)mag_game_ticks;
    CHECK(Draw() && Set(box, PALETTE, 2) && Draw() && Draw() && Seen(BLUE) >= one * 2 - one / 5);
    CHECK(ReplaySeek(here));
    for (int i = 0; i < 30000 && SaveBusy(); ++i) MagServiceSave(&sh_pv.frame), Sleep(1);
    CHECK(Get(box, PALETTE) == 1 && Engine_Draw(&sh_pv.frame) && Seen(RED) > one / 2);
    // Ara sahne katmani: ayni gorsel iki katmanda, biri paletle.
    {
        CHECK(EdRegisterContent(MAG_CONTENT_CINEMA, "cinema.gece", "cinemas/gece.mag",
                                "MAG_CINEMA 1\ntitle Gece\nsize 960 540\nlength 4000\nlayer sol image @image.nobetci\nkey sol 0 x=200 y=300 scale=400\n"
                                "layer sag image @image.nobetci\noption sag palette=2\nkey sag 0 x=700 y=300 scale=400\n", NULL) >= 0);
        ShPvStop();
        ShPvStart();
        CHECK(Cinema("@cinema.gece"));
        for (int i = 0; i < 40; ++i) CHECK(Draw());
        CHECK(Seen(COAT) > 1000 && Seen(BLUE) == Seen(COAT) && Seen(RED) == 0 && mag_image_palette == 0);
        ShPvStop();
        ShPvStart();
        CHECK(Draw());
    }
    // Onbellek: bir karede cok sayida farkli kare. Yer kalmayinca cizim kendi renkleriyle; sonraki kare yine dogru.
    {
        int big = MagMakeImage("palet_buyuk", 1024, 64, FillBig);
        CHECK(big >= 0);
        mag_palette_link[big] = mag_palette_link[MagLoadImage("sprites/nobetci.png")];
        CHECK(mag_palette_link[big] > 0);
        for (int pass = 0; pass < 3; ++pass) {
            MagFrameBegin();
            (void)MagFrameClear(0);
            mag_image_palette = 1;
            for (int i = 0; i < 700; ++i) MagDrawImageScaled(big, i, pass * 8, 8, 8, (f32)(i % 80) * 10, (f32)(i / 80) * 10, 1, 1);
            mag_image_palette = 0;
            mag_frame.recording = false;
            MagFrameRaster(&sh_pv.frame);
            int red = Seen(RED) / 64, own = Seen(COAT) / 64;
            CHECK(red + own == 700 && red >= 400 && mag_recolor_count <= MAG_RECOLOR_CELLS);
        }
        CHECK(mag_image_bytes < MAG_IMAGE_BYTES && mag_recolor_bytes <= MAG_RECOLOR_BYTES);
    }

    // --- Seviye ekrani: nesnenin paneli, palet penceresi.
    lo.sel_kind = LO_SEL_PROP, lo.sel = 0;
    Frame(&none);
    CHECK(Press("li.palettes", 0) && shp.open && shp.row == 1 && shp.view[0].w > 50 && shp.view[1].w > 50);
    CHECK(shu.overflow == 0);
    CHECK(!ShFieldRect(ShId("li.palettes", 0)).w || shp.open);
    // Cizimde cekete tikla: o renk secilir; yeni rengi yaz.
    ClickAt(shp.view[1].x + shp.ox + 8.5f * shp.zoom, shp.view[1].y + shp.oy + 16.5f * shp.zoom, false);
    CHECK(shp.open && shp.pick == coat && shp.sel[coat] && !shp.sel[skin]);
    ClickAt(shp.view[0].x + shp.ox + 8.5f * shp.zoom, shp.view[0].y + shp.oy + 6.5f * shp.zoom, true); // Ctrl: ten de
    CHECK(shp.sel[coat] && shp.sel[skin]);
    ClickAt(shp.view[0].x + shp.ox + 8.5f * shp.zoom, shp.view[0].y + shp.oy + 16.5f * shp.zoom, false);
    CHECK(shp.sel[coat] && !shp.sel[skin] && shp.pick == coat);
    CHECK(Type("pal.pick", 0, "44AA66") && (EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == 0x44AA66);
    CHECK((EdPaletteImage(IMAGE)->pixels[3 + skin] & 0xFFFFFF) == SKIN && shp.open);
    { // geri al pencere acikken de calisir
        ShInput in = none;
        in.undo = true;
        Frame(&in);
        CHECK((EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == RED && shp.open);
        in.undo = false, in.redo = true;
        Frame(&in);
        CHECK((EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == 0x44AA66);
    }
    CHECK(Shot(L"build\\palet-penceresi.png"));
    // Ton: secili renk; deger tabandan hesaplanir, birikmez.
    CHECK(Type("pal.hue", 0, "120"));
    u32 turned = EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF;
    CHECK(turned == ShPaletteShift(0x44AA66, 120, 0, 0) && shp.hue == 120);
    CHECK(Type("pal.hue", 0, "0") && (EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == ShPaletteShift(0x44AA66, 0, 0, 0));
    CHECK(Press("pal.reset", 0) && (EdPaletteImage(IMAGE)->pixels[3 + coat] & 0xFFFFFF) == COAT);
    CHECK(Press("pal.row", 2) && shp.row == 2 && Press("pal.add", 0) && shp.row == 3 && EdPaletteRows(IMAGE) == 3);
    CHECK((EdPaletteImage(IMAGE)->pixels[3 * 3 + coat] & 0xFFFFFF) == BLUE);
    CHECK(Press("pal.drop", 0) && EdPaletteRows(IMAGE) == 2 && shp.row == 2);
    CHECK(Press("pal.use", 0) && !shp.open && RoomHas("set kutu palette 2"));
    Frame(&none);
    CHECK(ShFieldRect(ShId("li.palette", 0)).w > 0 && EdLvPropValue("kutu", "palette", 0) == 2);
    // Tuval oyundaki rengi gosterir (nesnenin yeri).
    lo.plain = true;
    Frame(&none);
    CHECK(Count(&target, BLUE) > 30);
    lo.plain = false;
    // Oyuncu: ayar.
    lo.sel_kind = LO_SEL_START, lo.sel = 0;
    Frame(&none);
    CHECK(Press("li.ppalettes", 0) && shp.open && !strcmp(shp.label, "Oyuncu"));
    CHECK(Press("pal.row", 2) && shp.row == 2);
    CHECK(Press("pal.use", 0) && !shp.open);
    char setting[80];
    CHECK(EdSettingValue("player_palette", setting, sizeof(setting)) && !strcmp(setting, "2") && EdPlayerView()->palette == 2);
    ShPvStop();
    ShPvStart();
    CHECK(Draw() && Get(PLAYER, PALETTE) == 2 && Get(Find("kutu"), PALETTE) == 2 && Seen(BLUE) == one * 2);
    // Kapat: X, Esc, disari tik; varlik menusu ve animator de acar.
    int player_row = 2;
    CHECK(ShPaletteOpen(IMAGE, player_row, NULL, NULL) && Press("pal.close", 0) && !shp.open);
    CHECK(ShPaletteOpen(EdFindAsset("@anim.kisi"), 1, NULL, NULL));
    Frame(&none);
    Frame(&none);
    CHECK(shp.open && ShFieldRect(ShId("pal.use", 0)).w <= 0);
    ShInput esc = none;
    esc.escape = true;
    Frame(&esc);
    CHECK(!shp.open);
    CHECK(!ShPaletteOpen(EdFindAsset("@room.start"), 1, NULL, NULL));
    sh.role = SH_ROLE_ANIMATION, sh.selected_asset = EdFindAsset("@anim.kisi");
    an.frozen = an.paused = true;
    Frame(&none), Frame(&none);
    {
        ShRect r = {0};
        for (f32 y = 0; y < 3000 && r.w <= 0; y += 150) AnHomeScroll = y, Frame(&none), r = ShFieldRect(ShId("an.palettes", 0));
        CHECK(r.w > 0);
        ClickAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
        CHECK(shp.open && !strcmp(shp.label, "Oyuncu") && shp.row == 2);
        ClickAt(5, 5, false);
        CHECK(!shp.open);
    }
    sh.role = SH_ROLE_LEVEL, sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none), Frame(&none);

    // --- Cizim degisti: yeni renk palete eklenir.
    px[20 * W + 8] = 0xFF66FF33u;
    EdJournalBreak();
    CHECK(AseSavePng(file, px, W, H) && EdReimportImage(IMAGE, file));
    CHECK(EdPaletteMissing(IMAGE, false) == 1);
    CHECK(ShPaletteOpen(IMAGE, 1, NULL, NULL) && Press("pal.grow", 0) && EdPaletteMissing(IMAGE, false) == 0 && EdPaletteImage(IMAGE)->width == 4);
    CHECK((EdPaletteImage(IMAGE)->pixels[2 * 4 + 3] & 0xFFFFFF) == 0x66FF33 && (EdPaletteImage(IMAGE)->pixels[2 * 4 + coat] & 0xFFFFFF) == BLUE);
    shp.open = false;

    // --- Sablon ve yaratik: alan, panel dugmesi.
    MagTemplate t;
    {
        char copy[200] = "MAG_TEMPLATE 1\nkind enemy\nanimation @anim.kisi\npalette 2\n";
        CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.bekci", "templates/bekci.mag", copy, NULL) >= 0);
        CHECK(MagParseTemplate("templates/bekci.mag", &t, 0) && t.set[PALETTE] && t.value[PALETTE] == 2);
    }

    // --- Olay sayfasi: kullaninca rengi degissin.
    {
        int r1 = EdRuleNew("kutu", "use");
        CHECK(r1 >= 0);
        EdRule* r = &ed_rules[r1];
        r->acts = 1;
        strcpy_s(r->act[0].kind, sizeof(r->act[0].kind), "palette");
        strcpy_s(r->act[0].arg, sizeof(r->act[0].arg), "ikinci");
        r->act[0].n = 1;
        CHECK(EdRuleCommit());
        wchar_t path[1024];
        CHECK(MagEditorAssetPath("main.magc", path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, "Set(Find(\"ikinci\"), PALETTE, 1)"));
    }

    // --- Proje denetimi: olmayan palet ve baglanmamis gorsel uyarilir.
    {
        static MagProjectReport report;
        FILE* sink = NULL;
        CHECK(!tmpfile_s(&sink) && sink);
        MagCheckProject(&report, sink);
        int warnings = report.warnings, errors = report.errors;
        CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdLvSetPropValue("ikinci", "palette", 9, 0) && EdLvSave());
        MagCheckProject(&report, sink);
        CHECK(report.warnings == warnings + 1 && report.errors == errors);
        CHECK(EdLvSetPropValue("ikinci", "palette", 0, 0) && EdLvSave() && EdPaletteLink(IMAGE, -1) && !ManifestHas("palette @"));
        MagCheckProject(&report, sink);
        CHECK(report.warnings >= warnings + 3 && report.errors == errors); // kutu, player_palette, template.bekci
        CHECK(EdPaletteLink(IMAGE, EdFindAsset("@image.nobetci_palet")) && EdPaletteRows(IMAGE) == 2);
        MagCheckProject(&report, sink);
        CHECK(report.warnings == warnings && report.errors == errors);
        fclose(sink);
    }

    // --- Yeniden adlandirma bagi da gunceller; silinen palet bagiyla gider.
    CHECK(EdRenameAsset(EdFindAsset("@image.nobetci_palet"), "renkler") && ManifestHas("palette @image.nobetci @image.renkler") && EdPaletteRows(IMAGE) == 2);

    // --- Paket: gorsel secilince paleti ve bagi da gider.
    {
        int pick = IMAGE;
        char report[200];
        swprintf_s(pack, 1300, L"%ls\\nobetci.magpaket", root);
        CHECK(EdPackExport(&pick, 1, pack) == 2);
        swprintf_s(project, 1200, L"%ls\\ikinci", root);
        CHECK(EdNewProject(project, false));
        swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
        CHECK(EdOpenProject(manifest) && EdPackImport(pack, report, sizeof(report)) == 2);
        CHECK(EdPaletteRows(IMAGE) == 2 && ManifestHas("palette @image.nobetci @image.renkler"));
        CHECK(EdPackImport(pack, report, sizeof(report)) == 0); // hepsi var
        CHECK(EdDeleteAsset(EdFindAsset("@image.renkler")) && !ManifestHas("palette @") && EdPaletteRows(IMAGE) == 0);
    }
    fprintf(stderr, "palette_tests: PASS (%d checks)\n", checks);
    return 0;
}
