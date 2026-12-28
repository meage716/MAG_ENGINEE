// Yaratiklar ve sablonlar seviye tasarimcisinda (23 Aralik 2026, kullanici istegi: "dusmanin boyutunu ayarlayamiyoruz ...
// sablona tiklayinca sablona ozel duzenleme yok"): tuvaldeki cizim oyununkiyle ayni; sec, tasi, koseden / +- / panel /
// menuden boy; devriye ucu, bekci yaricapi, isik yaricapi tutamaclari; sablon paneli dosyayi yazar ve butun yaratiklar
// degisir; varyant, taban, tur; farklari hepsine / sablona yaz; sorun uyarisi motorun oda acma karariyla ayni; motor:
// duz devriye, olcekli dusman, kapatilan alanlar.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) {
    EdJournalBreak(); // pencerede her ileti bir adim
    ShFrame(&target, in, 1.0f);
}
static ShInput At(f32 x, f32 y) { ShInput in = none; in.inside = true; in.mx = x; in.my = y; return in; }
static f32 SX(f32 wx) { return lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom; }
static f32 SY(f32 wy) { return lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom; }
static void Click(f32 x, f32 y) {
    ShInput in = At(x, y);
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
}
static void DragW(f32 x0, f32 y0, f32 x1, f32 y1) {
    if (SY(y0) > lv.canvas_rect.y + lv.canvas_rect.h || SX(x0) > lv.canvas_rect.x + lv.canvas_rect.w) fprintf(stderr, "drag outside the canvas: %g,%g\n", (double)x0, (double)y0);
    ShInput in = At(SX(x0), SY(y0));
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    for (int k = 1; k <= 5; ++k) {
        in.mx = SX(x0 + (x1 - x0) * (f32)k / 5);
        in.my = SY(y0 + (y1 - y0) * (f32)k / 5);
        Frame(&in);
    }
    in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
}
static void Char(u32 c) {
    ShInput in = At(lv.canvas_rect.x + lv.canvas_rect.w * 0.5f, lv.canvas_rect.y + 4);
    in.chars[0] = c;
    in.char_count = 1;
    Frame(&in);
    Frame(&none);
}
static f32 Split(ShRect r) { return fminf(r.w * 0.45f, ShDp(120)); }
static ShRect Field(const char* key, int index) {
    for (f32 y = 0; y <= li.content + 40; y += 40) {
        li.scroll = y;
        Frame(&none);
        ShRect r = ShFieldRect(ShId(key, index));
        if (r.w > 10 && r.y > 0) return r;
    }
    return (ShRect){-100, -100, 0, 0};
}
static void Type(ShRect r, const char* text) {
    f32 x = r.x + Split(r) + 6, y = r.y + r.h * 0.5f;
    Click(x, y);
    ShInput in = At(x, y);
    for (int i = 0; i < 24; ++i) in.backspace = true, Frame(&in);
    in.backspace = false;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0;
    in.enter = true;
    Frame(&in);
    Frame(&none);
}
static u32 Canvas(f32 wx, f32 wy) { // tuvaldeki piksel
    int x = (int)SX(wx), y = (int)SY(wy);
    return ((u32*)target.memory)[(size_t)y * (size_t)target.width + (size_t)x] & 0xFFFFFF;
}
static char room_file[260];
static int anim, tpl;
static bool Has(const char* line) { // acik oda (geri al bellekte calisir, dosyaya Ctrl+S / sonraki islem yazar)
    return strstr(ed.extras, line) != NULL;
}
static bool Tpl(const char* id, const char* line) { // sablon dosyasinda; line "!x": yok
    wchar_t path[1024];
    static char t[8192];
    int a = EdFindAsset(id);
    if (a < 0 || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, t, sizeof(t))) return false;
    return line[0] == '!' ? !strstr(t, line + 1) : strstr(t, line) != NULL;
}
static int Row(const char* item) { // acik listede satir
    for (int i = 0; i < shf.count; ++i)
        if (strstr(shf.items[i], item)) return i;
    return -1;
}
static bool PickItem(const char* item) {
    int idx = shf.popup ? Row(item) : -1;
    if (idx < 0) return false;
    ShRect r = ShFieldRect(ShId("sh.menu", idx));
    if (r.w < 4) r = (ShRect){shf.box.x, shf.box.y + shf.head + ShDp(2) + (f32)(idx - shf.scroll) * ShDp(24), shf.box.w, ShDp(24)};
    Click(r.x + ShDp(30), r.y + r.h * 0.5f);
    return true;
}
static bool ChooseItem(const char* key, const char* item) {
    ShRect r = Field(key, 0);
    if (r.w < 10) return false;
    Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
    return PickItem(item);
}
static bool Press(const char* key, int index) {
    ShRect r = Field(key, index);
    if (r.w < 4) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static void Select(int kind, int i) {
    lo.sel_kind = kind, lo.sel = i;
    EdSelect(-1);
    Frame(&none);
}
static bool Menu(int s, const char* item) { // yaratiga sag tik
    f32 x, y, w, h;
    LoCreatureRect(s, &x, &y, &w, &h);
    LoContextMenu(SX(x + w * 0.5f), SY(y + h * 0.5f));
    Frame(&none);
    return lm.kind == LO_SEL_SPAWN && lm.hit == s && PickItem(item);
}
static bool GameOpens(void) { // oyun odayi acti mi (motorun karari)
    if (!ShPvStartAt(room_file, false, 0, 0)) return false;
    if (MagRoomError()[0]) return false;
    EdStructureRefresh();
    for (int i = 0; i < ed_spawn_count; ++i) // yerlesim reddi baska alana yazilir: yaratiklar gercekten orada mi
        if (Find(ed_spawns[i].name) < 0) return false;
    return true;
}
// Oyunun cizdigi renkli yer tuvalin hesabiyla ayni mi (EdCreatureRect)?
static bool SameAsGame(int s, u32 color) {
    if (!GameOpens() || !Engine_Draw(&sh_pv.frame)) return false;
    const u32* f = sh_pv.frame.memory;
    int lx = 1 << 30, ly = 1 << 30, hx = -1, hy = -1;
    for (int v = 0; v < sh_pv.frame.height; ++v)
        for (int u = max(0, ed_spawns[s].x - 120); u < min(sh_pv.frame.width, ed_spawns[s].x + 150); ++u) // komsu yaratiklar disarida
            if ((f[(size_t)v * (size_t)sh_pv.frame.width + (size_t)u] & 0xFFFFFF) == color)
                lx = u < lx ? u : lx, ly = v < ly ? v : ly, hx = u > hx ? u : hx, hy = v > hy ? v : hy;
    f32 x, y, w, h, z = MagCameraZoom();
    const EdCreature* c = EdCreatureOf(s);
    EdCreatureRect(c, c->scale, (f32)ed_spawns[s].x, (f32)ed_spawns[s].y, &x, &y, &w, &h);
    bool ok = hx > 0 && abs(lx - (int)((x - MagCameraX()) * z)) <= 1 && abs(ly - (int)((y - MagCameraY()) * z)) <= 1 &&
              abs(hx + 1 - (int)((x + w - MagCameraX()) * z)) <= 1 && abs(hy + 1 - (int)((y + h - MagCameraY()) * z)) <= 1;
    if (!ok) fprintf(stderr, "game %d,%d..%d,%d canvas %g,%g %gx%g (camera %g,%g)\n", lx, ly, hx, hy, (double)x, (double)y, (double)w, (double)h, (double)MagCameraX(), (double)MagCameraY());
    return ok;
}
static unsigned seed = 7;
static int Rnd(int n) {
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned)n);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-creature-%lu", base, GetCurrentProcessId());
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
    sh.panels[SH_ROLE_LEVEL].preview = 300, sh.panels[SH_ROLE_LEVEL].side = 200;
    ed_open_dry = true;
    int start = EdFindAsset("@room.start");
    sh.selected_asset = start;
    strcpy_s(room_file, sizeof(room_file), ed.project.entries[start].file);
    Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none), Frame(&none);
    lo.snap = 0;
    CHECK(ed.loaded && EdLvSetRoomShape(1600, 900, 0x202020, 700, 400) && EdLvSave());
    for (int i = ed.doc.count - 1; i >= 0; --i) {
        ed.selected = i;
        CHECK(EdDelete() && EdLvSave());
    }
    // Karsilastirmada oyunun pencereleri yaratigin ustune gelmesin; kare yaratigi butunuyle gorsun.
    CHECK(EdSetSettingKey("resolution", "1280x720") && EdSetSettingKey("window_hint", "hide") && EdSetSettingKey("window_title", "hide") && EdSetSettingKey("combat_hud", "false"));
    tpl = EdAddContent(MAG_CONTENT_TEMPLATE, "canavar", "MAG_TEMPLATE 1\nkind enemy\nmax_health 30\ndamage 1\nspeed 120\ncolor E06C75\nguard 160\n");
    CHECK(tpl >= 0);
    lv.zoom = 1, lv.pan_x = 300, lv.pan_y = 300;
    Frame(&none);

    // 1) Yerlestir (listeden tik + tuvale tik): govde oyundaki gibi 30 x 40, sablonun rengiyle; oyunla ayni yerde.
    {
        ShRect r = ShFieldRect(ShId("lo.tpl", tpl));
        for (int k = 1; r.w <= 10 && k < 20; ++k) lo.palette_scroll = k, Frame(&none), r = ShFieldRect(ShId("lo.tpl", tpl)); // liste kayar
        CHECK(r.w > 10);
        Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        CHECK(lo.place == LO_PLACE_SPAWN && lo.sel_kind == LO_SEL_TEMPLATE && lo.sel == tpl); // hem elde hem panelde
        Click(SX(500), SY(500));
        EdStructureRefresh();
        CHECK(ed_spawn_count == 1 && lo.sel_kind == LO_SEL_SPAWN && lo.place == LO_PLACE_NONE);
    }
    EdSpawn first = ed_spawns[0];
    first.x = 500, first.y = 500;
    CHECK(EdSetSpawn(0, &first) && EdLvSave());
    Frame(&none);
    CHECK(Canvas(515, 530) == 0xE06C75 && Canvas(515, 509) == 0x20272F && Canvas(515, 495) != 0xE06C75);
    CHECK(SameAsGame(0, 0xE06C75));

    // 2) Govdeden sec, koseden buyut: ayak yerinde, fark scale; oyunda ayni; Ctrl+Z.
    lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
    Click(SX(515), SY(525));
    CHECK(lo.sel_kind == LO_SEL_SPAWN && lo.sel == 0);
    DragW(530, 500, 530, 480); // 40 -> 60
    CHECK(Has("scale=1.5") && ed_spawns[0].x == 500 && ed_spawns[0].y == 500 && EdCreaturePercent(EdCreatureOf(0)) == 150);
    Frame(&none);
    CHECK(Canvas(515, 485) == 0x20272F || Canvas(495, 520) == 0xE06C75);
    CHECK(SameAsGame(0, 0xE06C75));
    {
        f32 x, y, w, h;
        LoCreatureRect(0, &x, &y, &w, &h);
        CHECK(w == 45 && h == 60 && strstr(lv.status, "%150 (60 px)"));
    }
    CHECK(EdUndoAll(false));
    Frame(&none);
    CHECK(!Has("scale") && EdCreaturePercent(EdCreatureOf(0)) == 100);
    lo.sel_kind = LO_SEL_SPAWN, lo.sel = 0;
    Char('+');
    CHECK(Has("scale=1.1"));
    Char('-');
    CHECK(!Has("scale=")); // sablonla ayni: fark kalmaz
    CHECK(Menu(0, "Büyüt") && Has("scale=1.1") && Menu(0, "Boyu %100") && !Has("scale="));
    Select(LO_SEL_SPAWN, 0);
    Type(Field("lt.scale", 0), "200");
    CHECK(Has("scale=2") && EdCreaturePercent(EdCreatureOf(0)) == 200 && SameAsGame(0, 0xE06C75));
    CHECK(Press("lt.x.scale", 0) && !Has("scale=")); // × sablondaki degere doner
    {
        ShInput in = At(SX(515), SY(525)); // tasi: cizim fareyle gider
        Frame(&in);
        in.pressed = in.down = true;
        Frame(&in);
        in.pressed = false, in.mx = SX(615);
        Frame(&in);
        CHECK(Canvas(615, 530) == 0xE06C75 && Canvas(515, 530) != 0xE06C75 && ed_spawns[0].x == 500);
        in.down = false, in.released = true;
        Frame(&in);
        Frame(&none);
        CHECK(ed_spawns[0].x == 600 && ed_spawns[0].y == 500);
        DragW(615, 520, 515, 520);
        CHECK(ed_spawns[0].x == 500);
    }

    // 3) Panelden her alan: yazilmamis olanlar da gorunur, yalniz bu yaratiga yazilir; sablon degismez.
    Select(LO_SEL_SPAWN, 0);
    Type(Field("lt.max_health", 0), "75");
    CHECK(Has("max_health=75") && Tpl("@template.canavar", "max_health 30"));
    Type(Field("lt.damage", 0), "4");
    Type(Field("lt.speed", 0), "200");
    CHECK(Has("damage=4") && Has("speed=200"));
    CHECK(ChooseItem("lt.boss", "düellocu") && Has("boss=duelist"));
    CHECK(ChooseItem("lt.boss", "(değil)") && !Has("boss="));
    CHECK(ChooseItem("lt.behavior", "Devriye") && Has("patrol=160,0"));
    Type(Field("lt.pdy", 0), "40");
    CHECK(Has("patrol=160,40"));
    CHECK(ChooseItem("lt.behavior", "Hep saldırır") && Has("guard=0") && EdCreatureOf(0)->behavior == 0); // sablonun bekcisi kapandi
    CHECK(Press("lt.x.guard", 0) && !Has("guard=") && EdCreatureOf(0)->behavior == 2);
    CHECK(Press("lt.more", 0));
    CHECK(ChooseItem("lt.layer", "ön") && Has("layer=1") && EdCreatureOf(0)->layer == 1);
    CHECK(GameOpens() && Get(Find(ed_spawns[0].name), MAX_HEALTH) == 75 && Get(Find(ed_spawns[0].name), LAYER) == 1);

    // 4) Farklar: ayni sablondakilere uygula, sablona yaz. 7'den cok fark motorda da okunur.
    int second = EdPlaceSpawn(tpl, 900, 500), third = EdPlaceSpawn(tpl, 1100, 500);
    CHECK(second == 1 && third == 2 && EdLvSave());
    Select(LO_SEL_SPAWN, 0);
    CHECK(Press("li.toall", 0) && EdCreatureOf(2)->layer == 1 && ed_spawns[1].over == ed_spawns[0].over && ed_spawns[1].x == 900);
    CHECK(EdUndoAll(false));
    EdStructureRefresh();
    CHECK(ed_spawns[1].over == 0 && ed_spawns[2].over == 0);
    CHECK(EdSpawnOverride(0, "facing", "3") && EdSpawnOverride(0, "height", "40") && EdSpawnOverride(0, "visible", "1") && EdSpawnOverride(0, "lifetime", "0") &&
          EdSpawnOverride(0, "color", "4060C0") && EdSpawnOverride(0, "scale", "1.5") && EdLvSave());
    CHECK(ed_spawns[0].over == 10 && GameOpens() && Get(Find(ed_spawns[0].name), DAMAGE) == 4 && (u32)Get(Find(ed_spawns[0].name), COLOR) == 0x4060C0);
    Select(LO_SEL_SPAWN, 0);
    {
        LoCopy();
        CHECK(LoPasteAt(700, 700));
        EdStructureRefresh();
        CHECK(ed_spawn_count == 4 && ed_spawns[3].over == 10 && !strcmp(ed_spawns[3].value[0], ed_spawns[0].value[0]));
        CHECK(EdUndoAll(false));
        EdStructureRefresh();
        CHECK(ed_spawn_count == 3);
    }
    Select(LO_SEL_SPAWN, 0);
    CHECK(Press("li.nodiff", 0) && ed_spawns[0].over == 0);
    Type(Field("lt.max_health", 0), "90");
    CHECK(Press("li.totpl", 0) && Tpl("@template.canavar", "max_health 90") && ed_spawns[0].over == 0 && !Has("max_health"));

    // 5) Sablon: cift tik ya da "Sablonu duzenle" panelini acar; degisiklik dosyaya yazilir, uc yaratik da degisir.
    {
        ShInput in = At(SX(515), SY(525));
        in.pressed = in.down = in.double_click = true;
        Frame(&in);
        in.pressed = in.down = in.double_click = false, in.released = true;
        Frame(&in);
        Frame(&none);
        CHECK(lo.sel_kind == LO_SEL_TEMPLATE && lo.sel == EdFindAsset("@template.canavar") && !strcmp(lo.tpl_from, ed_spawns[0].name));
    }
    int rooms = 0;
    CHECK(EdTemplateUsers(tpl, &rooms) == 3 && rooms == 1);
    Type(Field("lt.scale", 0), "150");
    CHECK(Tpl("@template.canavar", "scale 1.5") && EdCreaturePercent(EdCreatureOf(0)) == 150 && EdCreaturePercent(EdCreatureOf(2)) == 150 && !Has("scale="));
    CHECK(EdUndoAll(false));
    Frame(&none);
    CHECK(Tpl("@template.canavar", "!scale") && EdCreaturePercent(EdCreatureOf(2)) == 100 && lo.sel_kind == LO_SEL_TEMPLATE);
    Char('+');
    CHECK(Tpl("@template.canavar", "scale 1.1"));
    Char('-');
    CHECK(Tpl("@template.canavar", "!scale")); // %100 varsayilan: satir kalmaz
    Type(Field("lt.damage", 0), "7");
    CHECK(ChooseItem("lt.behavior", "Oyuncunun yanında") && Tpl("@template.canavar", "follow 120") && Tpl("@template.canavar", "!guard") && Tpl("@template.canavar", "damage 7"));
    Type(Field("lt.followd", 0), "90");
    CHECK(Tpl("@template.canavar", "follow 90") && EdCreatureOf(1)->behavior == 3);
    CHECK(ChooseItem("lt.behavior", "Hep saldırır") && Tpl("@template.canavar", "!follow") && EdCreatureOf(1)->behavior == 0);
    CHECK(Press("lt.back", 0) && lo.sel_kind == LO_SEL_SPAWN && lo.sel == 0);
    CHECK(Press("li.spawnact", 0) && lo.sel_kind == LO_SEL_TEMPLATE);

    // 6) Animasyon: kare sayfasi (32x40 hucre, karakter ortada 10x30, native). Tuval, secim ve oyun ayni.
    {
        static u32 px[64 * 160];
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 2; ++col)
                for (int v = 8; v < 38; ++v)
                    for (int u = 11; u < 21; ++u) px[(row * 40 + v) * 64 + col * 32 + u] = 0xFF000000u | (u32)(row == 0 ? 0xC03020 : 0x2030C0);
        swprintf_s(png, 1200, L"%ls\\kurt.png", folder);
        CHECK(AseSavePng(png, px, 64, 160) && EdImportImage(png, "kurt") >= 0);
        CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kurt", "animations/kurt.animag", "MAG_ANIM 1\nsheet @image.kurt 32 40\nnative\nclip idle 0 0 1 4 loop\nclip walk 0 0 2 8 loop\n"
                                                         "point pivot idle down 0 16 38\npoint pivot idle up 0 16 38\n", NULL) >= 0);
    }
    Frame(&none);
    CHECK(lo.sel_kind == LO_SEL_TEMPLATE && !strcmp(lo.tpl_id, "template.canavar")); // siralar kaydi, secim ayni sablon
    CHECK(ChooseItem("lt.animation", "@anim.kurt") && Tpl("@template.canavar", "animation @anim.kurt"));
    anim = EdFindAsset("@anim.kurt");
    CHECK(ChooseItem("lt.behavior", "ekçi") && Tpl("@template.canavar", "guard 300"));
    Type(Field("lt.guardr", 0), "100");
    CHECK(Tpl("@template.canavar", "guard 100")); // oyuncuyu gormez: yerinde, asagi bakar
    CHECK(EdCreatureOf(0)->drawn && EdCreatureOf(0)->anim == anim);
    lo.sel_kind = LO_SEL_NONE;
    Frame(&none);
    CHECK(Canvas(515, 485) == 0xC03020 && Canvas(515, 530) == 0xC03020 && Canvas(502, 500) != 0xC03020);
    CHECK(SameAsGame(0, 0xC03020));
    Click(SX(515), SY(485)); // kutunun ustundeki bas
    CHECK(lo.sel_kind == LO_SEL_SPAWN && lo.sel == 0);
    lo.sel_kind = LO_SEL_NONE;
    Click(SX(494), SY(490)); // saydam yer (2 sanat pikseli pay var)
    CHECK(lo.sel_kind != LO_SEL_SPAWN);
    Click(SX(515), SY(485));
    DragW(525, 480, 525, 450); // boy 60 -> 90
    CHECK(Has("scale=1.5") && SameAsGame(0, 0xC03020));
    CHECK(Menu(0, "Animatörde aç"));
    Frame(&none);
    CHECK(sh.role == SH_ROLE_ANIMATION && sh.selected_asset == anim);
    sh.role = SH_ROLE_LEVEL, sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none), Frame(&none);
    lv.zoom = 1, lv.pan_x = 300, lv.pan_y = 300;
    Select(LO_SEL_SPAWN, 0);
    CHECK(ChooseItem("lt.animation", "(yok)") && Has("animation=none") && !EdCreatureOf(0)->drawn && EdCreatureOf(1)->drawn && GameOpens());
    CHECK(Press("li.nodiff", 0) && EdCreatureOf(0)->drawn);

    // 7) Derinlik: onundeki nesne yaratigi kapatir ve o secilir; arkasindaki kapatmaz.
    {
        int box = EdLvPlaceProp(515, 700);
        CHECK(box >= 0 && EdLvSetProp(box, 505, 545, 20, 15, 0x00AA00, "") && EdLvSave());
        int far_box = EdLvPlaceProp(515, 760);
        CHECK(far_box >= 0 && EdLvSetProp(far_box, 490, 470, 50, 20, 0x0000AA, "") && EdLvSave());
        lo.sel_kind = LO_SEL_NONE, EdSelect(-1);
        Frame(&none);
        CHECK(Canvas(515, 480) == 0xC03020 && Canvas(495, 480) == 0x0000AA);
        Click(SX(515), SY(481));
        CHECK(lo.sel_kind == LO_SEL_SPAWN);
        Click(SX(495), SY(481));
        CHECK(lo.sel_kind == LO_SEL_PROP && lo.sel == far_box);
        Click(SX(515), SY(552));
        CHECK(lo.sel_kind == LO_SEL_PROP && lo.sel == box);
        for (int i = ed.doc.count - 1; i >= 0; --i) {
            ed.selected = i;
            CHECK(EdDelete() && EdLvSave());
        }
    }

    // 8) Tuvalde devriye ucu, bekci ve isik yaricapi.
    CHECK(EdSpawnOverride(0, "patrol", "80 0") && EdLvSave());
    Select(LO_SEL_SPAWN, 0);
    DragW(595, 536, 595, 616); // ayak ortasi 515,536
    CHECK(Has("patrol=80,80"));
    CHECK(EdSpawnOverride(0, "guard", "100") && EdLvSave());
    Select(LO_SEL_SPAWN, 0);
    DragW(415, 540, 365, 540);
    CHECK(Has("guard=150") && !Has("patrol="));
    CHECK(EdLvSetObjectRecord("light", ed_spawns[0].name, "120 FFD38A") && EdLvSave());
    EdLvRecords();
    Select(LO_SEL_SPAWN, 0);
    {
        int row = LoLightRow();
        CHECK(row >= 0 && ed_lv_records[row].x == 515 && ed_lv_records[row].y == 536);
        DragW(635, 536, 715, 536);
        char want[64];
        sprintf_s(want, sizeof(want), "light %s 200 FFD38A", ed_spawns[0].name);
        CHECK(Has(want));
        CHECK(GameOpens() && mag_atmos.lights[0].active);
        f32 lx, ly;
        CHECK(MagAtmosPosition(mag_atmos.lights[0].object, &lx, &ly) && fabsf(lx - 515) <= 1 && fabsf(ly - 536) <= 1); // halka oyundaki isikla ayni yerde
        CHECK(EdLvRename(ed_spawns[0].name, "bas_canavar") && EdLvSave() && Has("light bas_canavar 200"));
    }

    // 9) Soldaki listeden sablon, sag tik menusu, yeniden adlandirma, varyant, taban, tur.
    sh.selected_asset = EdFindAsset("@template.canavar");
    lo.sel_kind = LO_SEL_NONE;
    Frame(&none);
    CHECK(lo.sel_kind == LO_SEL_TEMPLATE && ed.loaded && lv.mode == LV_MODE_OBJECTS && lo.place == LO_PLACE_NONE);
    CHECK(Press("lt.act", 1) && EdFindAsset("@template.canavar_2") >= 0 && lo.sel == EdFindAsset("@template.canavar_2") && Tpl("@template.canavar_2", "extends @template.canavar"));
    Type(Field("lt.max_health", 0), "500");
    CHECK(Tpl("@template.canavar_2", "max_health 500") && Tpl("@template.canavar", "max_health 90"));
    CHECK(Press("lt.x.max_health", 0) && Tpl("@template.canavar_2", "!max_health"));
    CHECK(ChooseItem("lt.animation", "(yok)") && Tpl("@template.canavar_2", "animation none") && !EdTemplateCreature(lo.sel)->drawn && EdCreatureOf(0)->drawn);
    CHECK(EdRenameAsset(lo.sel, "dev"));
    Frame(&none);
    CHECK(lo.sel_kind == LO_SEL_TEMPLATE && lo.sel == EdFindAsset("@template.dev"));
    {
        int plain = EdAddContent(MAG_CONTENT_TEMPLATE, "sade", "MAG_TEMPLATE 1\nkind enemy\ndamage 3\n");
        CHECK(plain >= 0);
        LoSelectTemplate(plain, "");
        Frame(&none);
        CHECK(ChooseItem("lt.extends", "@template.dev") && Tpl("@template.sade", "MAG_TEMPLATE 1\nextends @template.dev\nkind enemy\ndamage 3"));
        MagTemplate t;
        EdSpawn s = {0};
        strcpy_s(s.ref, sizeof(s.ref), "@template.sade");
        CHECK(EdSpawnTemplateOf(&s, &t) && t.value[DAMAGE] == 3 && t.value[MAX_HEALTH] == 90); // kendi degeri tabanin ustunde
        CHECK(ChooseItem("lt.extends", "(yok)") && Tpl("@template.sade", "!extends"));
        CHECK(ChooseItem("lt.kind", "Nesne") && Tpl("@template.sade", "kind prop")); // damage satiri durur, odayi bozmaz
        Type(Field("lt.w", 0), "64");
        CHECK(Tpl("@template.sade", "size 64 30"));
        int s4 = EdPlaceSpawn(EdFindAsset("@template.sade"), 620, 400);
        CHECK(s4 >= 0 && EdLvSave() && GameOpens() && Find(ed_spawns[s4].name) >= 0);
        Select(LO_SEL_SPAWN, s4); // nesne sablonu: kutu tutamaci "size" farki
        DragW((f32)ed_spawns[s4].x + 64, (f32)ed_spawns[s4].y + 30, (f32)ed_spawns[s4].x + 100, (f32)ed_spawns[s4].y + 50);
        CHECK(Has("size=100,50") && GameOpens() && Get(Find(ed_spawns[s4].name), DEPTH) == 50);
        ed.pick_kind = ED_PICK_SPAWN, ed.pick = s4;
        CHECK(EdDeleteStructure() && EdLvSave());
    }

    // 9b) Kapi: cift tik ve menu goturdugu odayi acar.
    {
        int second_room = EdFindAsset("@room.second"), dx, dy, dw, dh;
        EdStructureRefresh();
        EdDoorRect(&ed_doors[0], &ed.doc, &dx, &dy, &dw, &dh);
        lv.pan_x = 1300, lv.pan_y = 200;
        Frame(&none);
        ShInput in = At(SX((f32)dx + (f32)dw * 0.5f), SY((f32)dy + (f32)dh * 0.5f));
        in.pressed = in.down = in.double_click = true;
        Frame(&in);
        in.pressed = in.down = in.double_click = false, in.released = true;
        Frame(&in);
        Frame(&none);
        CHECK(second_room >= 0 && sh.selected_asset == second_room && !strcmp(ed.file, ed.project.entries[second_room].file));
        EdStructureRefresh();
        CHECK(ed_door_count == 1);
        EdDoorRect(&ed_doors[0], &ed.doc, &dx, &dy, &dw, &dh);
        lv.pan_x = (f32)dx - 100, lv.pan_y = (f32)dy - 100;
        Frame(&none);
        LoContextMenu(SX((f32)dx + (f32)dw * 0.5f), SY((f32)dy + (f32)dh * 0.5f));
        Frame(&none);
        CHECK(lm.kind == LO_SEL_DOOR && PickItem("Götürdüğü odayı aç"));
        Frame(&none), Frame(&none);
        CHECK(sh.selected_asset == EdFindAsset("@room.start") && !strcmp(ed.file, room_file));
        EdStructureRefresh();
    }

    // 10) Sorun uyarisi motorla ayni: rastgele yerlerde yaratik, nesne ve oyuncu; oyun odayi aciyorsa uyari yok.
    while (ed_spawn_count > 2) {
        ed.pick_kind = ED_PICK_SPAWN, ed.pick = ed_spawn_count - 1;
        CHECK(EdDeleteStructure() && EdLvSave());
    }
    CHECK(EdLvSetObjectRecord("light", ed_spawns[0].name, NULL));
    for (int i = 0; i < 2; ++i) {
        EdSpawn s = ed_spawns[i];
        s.over = 0, s.x = 60 + 200 * i, s.y = 200;
        CHECK(EdSetSpawn(i, &s));
    }
    EdStructureRefresh();
    ed.pick_kind = ED_PICK_DOOR, ed.pick = 0; // kucuk odada kapinin yeri kalmaz
    CHECK(ed_door_count == 1 && EdDeleteStructure() && EdLvSave());
    CHECK(EdLvSetRoomShape(400, 300, 0x202020, 180, 150));
    int prop = EdLvPlaceProp(100, 100);
    CHECK(prop >= 0 && EdLvSetProp(prop, 100, 110, 60, 40, 0x00AA00, "") && EdLvSave());
    int good = 0, bad = 0;
    for (int k = 0; k < 120; ++k) {
        for (int i = 0; i < 2; ++i) {
            EdSpawn s = ed_spawns[i];
            s.x = Rnd(400), s.y = Rnd(300);
            s.over = 0;
            if (k % 3 == i) s.over = 1, strcpy_s(s.key[0], 24, "scale"), strcpy_s(s.value[0], 48, k % 2 ? "1.75" : "0.5");
            CHECK(EdSetSpawn(i, &s));
        }
        CHECK(EdLvSave());
        bool warned = EdSpawnProblem(0) || EdSpawnProblem(1);
        bool opened = GameOpens();
        if (warned == opened) fprintf(stderr, "%d: (%d,%d) (%d,%d) editor '%s' '%s' game '%s'\n", k, ed_spawns[0].x, ed_spawns[0].y, ed_spawns[1].x, ed_spawns[1].y,
                                      EdSpawnProblem(0) ? EdSpawnProblem(0) : "", EdSpawnProblem(1) ? EdSpawnProblem(1) : "", MagRoomError());
        CHECK(warned != opened);
        opened ? ++good : ++bad;
    }
    CHECK(good > 20 && bad > 20);
    // Suruklemek ve koymak duvarin icine sokmaz.
    lv.zoom = 1, lv.pan_x = lv.pan_y = -50;
    {
        EdSpawn s = ed_spawns[0];
        s.x = 300, s.y = 200, s.over = 0;
        CHECK(EdSetSpawn(0, &s) && EdLvSave());
        Select(LO_SEL_SPAWN, 0);
        DragW(315, 225, 395, 295);
        CHECK(!strstr(EdSpawnProblem(0) ? EdSpawnProblem(0) : "", "Duvar") && ed_spawns[0].x > 300 && ed_spawns[0].x + 30 < 400);
    }

    // 11) Motor: devriye duz gider (eskiden ayak kutusu yuzunden egik); vurus menzili boyla buyur.
    {
        EdSpawn s = ed_spawns[0];
        s.x = 60, s.y = 220, s.over = 1;
        strcpy_s(s.key[0], 24, "patrol"), strcpy_s(s.value[0], 48, "200 0");
        CHECK(EdLvSetProp(prop, 300, 60, 30, 20, 0x00AA00, "") && EdSetSpawn(0, &s));
        s = ed_spawns[1];
        s.x = 330, s.y = 100;
        CHECK(EdSetSpawn(1, &s) && EdLvSetRoomShape(400, 300, 0x202020, 40, 60) && EdPlayerStartProblem() == NULL && EdLvSave() && GameOpens());
        int o = Find(ed_spawns[0].name);
        f32 x0 = Get(o, X), y0 = Get(o, Y);
        for (int i = 0; i < 60; ++i) CHECK(Engine_Step(NULL));
        if (fabsf(Get(o, Y) - y0) >= 0.5f) fprintf(stderr, "patrol %g,%g -> %g,%g\n", (double)x0, (double)y0, (double)Get(o, X), (double)Get(o, Y));
        CHECK(Get(o, X) > x0 + 30 && fabsf(Get(o, Y) - y0) < 0.5f);
    }

    // 12) Yerlesim: yaratik ve sablon panelleri kucuk pencerede ve butun kaydirmalarda tasmaz.
    const int sizes[3][2] = {{1600, 1000}, {1100, 650}, {1920, 1080}};
    for (int k = 0; k < 3; ++k) {
        GameOffscreenBuffer t2 = {0};
        t2.width = sizes[k][0], t2.height = sizes[k][1], t2.pitch = t2.width * 4;
        t2.memory = calloc((size_t)t2.width * t2.height, 4);
        CHECK(t2.memory);
        for (int kind = 0; kind < 2; ++kind)
            for (f32 scroll = 0; scroll < 1200; scroll += 90) {
                if (kind)
                    LoSelectTemplate(EdFindAsset("@template.dev"), ed_spawns[0].name);
                else
                    lo.sel_kind = LO_SEL_SPAWN, lo.sel = 0;
                li.kind = lo.sel_kind, li.sel = lo.sel, li.scroll = scroll;
                ShFrame(&t2, &none, 1.0f);
                CHECK(shu.overflow == 0);
            }
        free(t2.memory);
    }
    // 13) Silme onayla: kullanilan sablon silinmez, kullanilmayan silinir.
    LoSelectTemplate(EdFindAsset("@template.dev"), "");
    Frame(&none);
    LoDelete();
    CHECK(ShAskOpen() && shd.kind == SH_ASK_DELETE);
    ShAskApply();
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@template.dev") < 0 && lo.sel_kind != LO_SEL_TEMPLATE);
    sh.screen = SH_START;
    Frame(&none);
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
    printf("PASS: %d checks; creatures and templates on the level canvas: drawn as in the game, size by corner / +- / panel / menu, every field per creature or in the template file, patrol / guard / light handles, variants, warnings match what the game accepts (%d open, %d refused)\n", checks, good, bad);
    return 0;
}
