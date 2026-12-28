// Oyuncu seviye tuvalinde (23 Aralik 2026): bekleme karesi baslangic noktasinda oyundaki boyuyla cizilir; ustundeki dolu
// pikselden secilir (saydam yerinden degil), suruklenir, sag ust koseden / +- ile / panelden / sag tik menusunden
// boyutlanir (.animag scale; animasyonsuz oyuncuda ayar player_scale); oyunun cizdigi dikdortgen
// tuvaldekiyle ayni; derinlik sirasi oyunla ayni; geri al; hizlar ve animasyon panelden; Animatorde ac.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { ShFrame(&target, in, 1.0f); }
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
static bool Setting(const char* key, const char* want) {
    char v[80];
    bool has = EdSettingValue(key, v, sizeof(v)) && v[0];
    return want ? has && !strcmp(v, want) : !has;
}
static bool Menu(int act) { // oyuncuya sag tik, satiri sec
    f32 x, y, w, h;
    EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &x, &y, &w, &h);
    LoContextMenu(SX((f32)ed.doc.x + 15), SY((f32)ed.doc.y + 20));
    Frame(&none);
    if (lm.kind != LO_SEL_START || !shf.popup) return false;
    int row = -1;
    for (int i = 0; i < lm.count; ++i) if (lm.act[i] == act) row = i;
    if (row < 0) return false;
    ShRect r = ShFieldRect(ShId("sh.menu", row));
    if (r.w < 4) r = (ShRect){shf.box.x, shf.box.y + shf.head + ShDp(2) + (f32)(row - shf.scroll) * ShDp(24), shf.box.w, ShDp(24)};
    Click(r.x + ShDp(20), r.y + r.h * 0.5f);
    return true;
}
// Oyunun cizdigi karakterin kapladigi yer, tuvalin hesabiyla (EdPlayerRect) ayni mi?
static bool SameAsGame(void) {
    const u32* f = sh_pv.frame.memory;
    int lx = 1 << 30, ly = 1 << 30, hx = -1, hy = -1;
    for (int v = 0; v < sh_pv.frame.height; ++v)
        for (int u = 0; u < sh_pv.frame.width; ++u)
            if ((f[(size_t)v * (size_t)sh_pv.frame.width + (size_t)u] & 0xFFFFFF) == 0xC03020)
                lx = u < lx ? u : lx, ly = v < ly ? v : ly, hx = u > hx ? u : hx, hy = v > hy ? v : hy;
    f32 x, y, w, h, z = MagCameraZoom();
    EdPlayerRect(Get(PLAYER, X), Get(PLAYER, Y), &x, &y, &w, &h);
    return hx > 0 && abs(lx - (int)((x - MagCameraX()) * z)) <= 1 && abs(ly - (int)((y - MagCameraY()) * z)) <= 1 &&
           abs(hx + 1 - (int)((x + w - MagCameraX()) * z)) <= 1 && abs(hy + 1 - (int)((y + h - MagCameraY()) * z)) <= 1;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200], path[1024];
    static char text[65536];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-player-%lu", base, GetCurrentProcessId());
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
    Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none), Frame(&none);
    lo.snap = 0;
    CHECK(ed.loaded && EdLvSetRoomShape(1600, 900, 0x202020, 500, 500) && EdLvSave());
    for (int i = ed.doc.count - 1; i >= 0; --i) { // bos oda
        ed.selected = i;
        CHECK(EdDelete() && EdLvSave());
    }
    lv.zoom = 1, lv.pan_x = lv.pan_y = 380;
    Frame(&none);

    // 1) Animasyonsuz oyuncu: renkli kutu; sag alt koseden buyur (player_scale); tek Ctrl+Z.
    const EdPlayer* p = EdPlayerView();
    CHECK(p->anim < 0 && !p->drawn && p->body == 1 && EdPlayerSize() == 100);
    CHECK(Canvas(515, 530) == p->color);
    Click(SX(515), SY(520));
    CHECK(lo.sel_kind == LO_SEL_START);
    DragW(530, 540, 560, 580); // sag alt kose: 2 kat, baslangic noktasi ayni
    CHECK(Setting("player_scale", "2") && EdPlayerSize() == 200 && ed.doc.x == 500 && ed.doc.y == 500);
    CHECK(Canvas(540, 560) == p->color);
    CHECK(EdUndoAll(false));
    Frame(&none);
    CHECK(Setting("player_scale", NULL) && ed.doc.x == 500 && ed.doc.y == 500 && EdPlayerSize() == 100);
    {
        lo.sel_kind = LO_SEL_START, lo.sel = 0;
        ShRect r = Field("li.pcolor", 0);
        CHECK(r.w > 10 && Field("li.pbody", 0).w <= 10);
        CHECK(EdSetSettingKey("player_color", "123456"));
        Frame(&none), Frame(&none);
        CHECK(Canvas(515, 530) == 0x123456);
    }

    // 2) Kare sayfasi: 32x40 hucre, karakter ortada 10x30 (alt 2 piksel bos, pivot ayakta); native.
    {
        static u32 px[64 * 160];
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 2; ++col)
                for (int y = 8; y < 38; ++y)
                    for (int x = 11; x < 21; ++x) px[(row * 40 + y) * 64 + col * 32 + x] = 0xFF000000u | (u32)(row == 0 ? 0xC03020 : 0x2030C0);
        swprintf_s(png, 1200, L"%ls\\kiz.png", folder);
        CHECK(AseSavePng(png, px, 64, 160) && EdImportImage(png, "kiz") >= 0);
        CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kiz", "animations/kiz.animag", "MAG_ANIM 1\nsheet @image.kiz 32 40\nnative\nclip idle 0 0 1 4 loop\nclip walk 0 0 2 8 loop\n"
                                                         "point pivot idle down 0 16 38\npoint pivot idle up 0 16 38\n", NULL) >= 0);
    }
    int anim = EdFindAsset("@anim.kiz");
    lo.sel_kind = LO_SEL_START, lo.sel = 0;
    Frame(&none);
    {
        ShRect r = Field("li.panim", 0);
        CHECK(r.w > 10);
        Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
        CHECK(shf.popup);
        int idx = -1;
        for (int i = 0; i < shf.count; ++i) if (!strcmp(shf.items[i], "@anim.kiz")) idx = i;
        CHECK(idx > 0);
        Click(shf.box.x + ShDp(30), shf.box.y + shf.head + ShDp(2) + (f32)(idx - shf.scroll) * ShDp(24) + ShDp(12));
        CHECK(Setting("player_animation", "@anim.kiz"));
    }
    p = EdPlayerView();
    CHECK(p->anim == anim && p->drawn && p->stand.x0 == 11 && p->stand.x1 == 21 && p->stand.y0 == 8 && p->stand.y1 == 38);
    f32 x, y, w, h;
    EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &x, &y, &w, &h); // 2 dunya pikseli / sanat pikseli
    CHECK(w == 20 && h == 60 && y + h == 540 && x == 505);
    Frame(&none);
    CHECK(Canvas(510, 495) == 0xC03020); // kutunun ustunde kalan govde de gorunur

    // 3) Oyunun cizdigi yer tuvaldekiyle ayni (onizleme karesinde ayni dunya noktalari).
    CHECK(ShPvStartAt(ed.project.entries[start].file, false, 0, 0));
    CHECK(sh_pv.running && !sh_pv.failed && Engine_Step(NULL) && Engine_Draw(&sh_pv.frame));
    CHECK(SameAsGame());

    // 4) Govdeden sec, saydam yerden secilmez; koseden buyut: yalniz cizim (scale), kutu ve baslangic ayni.
    lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
    Click(SX(510), SY(495));
    CHECK(lo.sel_kind == LO_SEL_START);
    lo.sel_kind = LO_SEL_NONE;
    Click(SX(490), SY(495));
    CHECK(lo.sel_kind != LO_SEL_START);
    Click(SX(510), SY(495));
    DragW(525, 480, 525, 450); // boy 60 -> 90
    CHECK(MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) && EdRead(path, text, sizeof(text)));
    CHECK(strstr(text, "scale 150") && EdPlayerSize() == 150 && ed.doc.x == 500 && ed.doc.y == 500 && Setting("player_scale", NULL));
    EdPlayerRect(500, 500, &x, &y, &w, &h);
    CHECK(w == 30 && h == 90 && y + h == 540 && lo.sel_kind == LO_SEL_START);
    Frame(&none);
    CHECK(Canvas(505, 470) == 0xC03020);
    CHECK(ShPvReload() && Engine_Step(NULL) && Engine_Draw(&sh_pv.frame) && SameAsGame()); // yeni boy oyunda da ayni
    CHECK(EdUndoAll(false));
    Frame(&none);
    CHECK(EdPlayerSize() == 100);
    CHECK(EdUndoAll(true));
    Frame(&none);
    CHECK(EdPlayerSize() == 150);

    // 5) Panel, +/- ve sag tik menusu.
    lo.sel_kind = LO_SEL_START, lo.sel = 0;
    {
        ShRect r = Field("li.psize", 0);
        CHECK(r.w > 10);
        Type(r, "80");
        CHECK(EdPlayerSize() == 80);
        r = Field("li.psize1", 0);
        Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        CHECK(EdPlayerSize() == 100 && EdRead(path, text, sizeof(text)) && !strstr(text, "scale"));
        r = Field("li.pwalk", 0);
        Type(r, "300");
        CHECK(Setting("walk_speed", "300") && EdPlayerView()->walk == 300);
        r = Field("li.prun", 0);
        Type(r, "450");
        CHECK(Setting("run_speed", "450"));
        r = Field("li.sx", 0);
        Type(r, "520");
        CHECK(ed.doc.x == 520);
    }
    lo.sel_kind = LO_SEL_START;
    Char('+');
    CHECK(EdPlayerSize() == 110);
    Char('-');
    CHECK(EdPlayerSize() == 100);
    CHECK(Menu(LM_BIGGER) && EdPlayerSize() == 110);
    CHECK(Menu(LM_SMALLER) && EdPlayerSize() == 100);
    LoSetPlayerSize(5000);
    CHECK(EdPlayerSize() == 800);
    LoSetPlayerSize(100);
    CHECK(EdPlayerSize() == 100);
    // 5b) Boy hizi, kosu sesini, atilmayi ve elle yazilan menzili birlikte goturur; tek Ctrl+Z hepsini geri alir; kapatilabilir.
    {
        static char before[65536];
        CHECK(EdRead(path, before, sizeof(before)));
        snprintf(text, sizeof(text), "%sclip k1 0 0 2 8 once\ncombo k1 reach=200  down=100 damage=120\ndash none distance=160 time=180\n", before);
        CHECK(EdWriteText(path, text));
        CHECK(EdSetSettingKey("walk_speed", "480") && EdSetSettingKey("run_speed", "672") && EdSetSettingKey("run_noise", "640"));
        EdAnimCachesReset();
        EdJournalBreak();
        LoSetPlayerSize(65);
        CHECK(EdPlayerSize() == 65 && Setting("walk_speed", "312") && Setting("run_speed", "437") && Setting("run_noise", "416"));
        CHECK(EdRead(path, text, sizeof(text)) && strstr(text, "combo k1 reach=130  down=65 damage=120") && strstr(text, "dash none distance=104 time=180"));
        CHECK(strstr(lv.status, "480 → 312") && strstr(lv.status, "160 → 104"));
        EdJournalBreak();
        CHECK(EdUndoAll(false));
        CHECK(EdPlayerSize() == 100 && Setting("walk_speed", "480") && Setting("run_noise", "640") && EdRead(path, text, sizeof(text)) && strstr(text, "distance=160"));
        lo.sel_kind = LO_SEL_START;
        ShRect r = Field("li.pcarry", 0);
        CHECK(r.w > 10);
        Click(r.x + r.w - ShDp(16), r.y + r.h * 0.5f);
        CHECK(!ed_player_carry);
        LoSetPlayerSize(65);
        CHECK(EdPlayerSize() == 65 && Setting("walk_speed", "480") && EdRead(path, text, sizeof(text)) && strstr(text, "distance=160"));
        ed_player_carry = true;
        CHECK(EdSetPlayerSize(100) && EdWriteText(path, before) && EdSetSettingKey("walk_speed", "300") && EdSetSettingKey("run_speed", "450") && EdSetSettingKey("run_noise", NULL));
        EdAnimCachesReset();
        Frame(&none);
    }

    // 6) Surukle: baslangic tasinir, cizim surerken fareyle gider.
    {
        ShInput in = At(SX(530), SY(495));
        Frame(&in);
        in.pressed = in.down = true;
        Frame(&in);
        in.pressed = false;
        in.mx = SX(630);
        Frame(&in);
        CHECK(Canvas(630, 495) == 0xC03020 && Canvas(530, 495) != 0xC03020 && ed.doc.x == 520);
        in.down = false, in.released = true;
        Frame(&in);
        Frame(&none);
        CHECK(ed.doc.x == 620 && lo.sel_kind == LO_SEL_START);
    }

    // 7) Derinlik oyunla ayni: onunde duran nesne govdeyi kapatir ve tiklaninca o secilir; arkada kalan kapatmaz.
    CHECK(EdLvSetRoomShape(1600, 900, 0x202020, 500, 500));
    {
        static u32 px[20 * 40];
        for (int i = 0; i < 20 * 40; ++i) px[i] = 0xFF00AA00u;
        swprintf_s(png, 1200, L"%ls\\dolap.png", folder);
        CHECK(EdLvSave() && AseSavePng(png, px, 20, 40) && EdImportImage(png, "dolap") >= 0);
    }
    int box = EdLvPlaceProp(515, 600);
    CHECK(box >= 0 && EdLvSetProp(box, 505, 545, 20, 15, 0x00AA00, "@image.dolap") && EdLvSave()); // gorsel 495..535, 480..560
    lo.sel_kind = LO_SEL_NONE, EdSelect(-1);
    Frame(&none);
    CHECK(Canvas(510, 495) == 0x00AA00 && EdPlayerStartProblem() == NULL);
    Click(SX(510), SY(495));
    CHECK(lo.sel_kind == LO_SEL_PROP && lo.sel == box);
    CHECK(EdSetPlayerBody(150) && EdPlayerStartProblem() != NULL && EdSetPlayerBody(100)); // buyuk govde kutuya basar: panel uyarir
    CHECK(EdLvSetProp(box, 490, 470, 50, 30, 0x00AA00, "") && EdLvSave());
    lo.sel_kind = LO_SEL_NONE, EdSelect(-1);
    Frame(&none);
    CHECK(Canvas(510, 495) == 0xC03020 && Canvas(495, 495) == 0x00AA00 && EdPlayerStartProblem() == NULL);
    Click(SX(510), SY(495));
    CHECK(lo.sel_kind == LO_SEL_START);
    Click(SX(495), SY(495));
    CHECK(lo.sel_kind == LO_SEL_PROP && lo.sel == box);

    // 8) Ayar yoksa oyunun kendi verdigi animasyon (betikte PlayerAnimation) onizlemeden ogrenilir.
    CHECK(EdSetSettingKey("player_animation", NULL));
    ed_player_live[0] = 0, ed_player_dirty = true;
    CHECK(ShPvStartAt(ed.project.entries[start].file, false, 0, 0) && PlayerAnimation("@anim.kiz"));
    CHECK(EdPlayerView()->anim == anim && EdPlayerView()->drawn);
    CHECK(EdSetSettingKey("player_animation", "@anim.kiz"));

    // 9) Yerlesim tasmaz; cift tik ve dugme animatoru acar.
    lo.sel_kind = LO_SEL_START, lo.sel = 0;
    const int sizes[3][2] = {{1600, 1000}, {1100, 650}, {1920, 1080}};
    for (int k = 0; k < 3; ++k) {
        GameOffscreenBuffer t2 = {0};
        t2.width = sizes[k][0], t2.height = sizes[k][1], t2.pitch = t2.width * 4;
        t2.memory = calloc((size_t)t2.width * t2.height, 4);
        CHECK(t2.memory);
        for (f32 scroll = 0; scroll < 800; scroll += 80) {
            li.scroll = scroll;
            ShFrame(&t2, &none, 1.0f);
            CHECK(shu.overflow == 0);
        }
        free(t2.memory);
    }
    Frame(&none);
    CHECK(Menu(LM_ANIMATOR));
    Frame(&none);
    CHECK(sh.role == SH_ROLE_ANIMATION && sh.selected_asset == anim);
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
    printf("PASS: %d checks; player on the level canvas: real idle frame at the in-game size, pick by opaque pixel, drag, corner grip / +- / panel / context menu size, undo, depth order as in the game\n", checks);
    return 0;
}
