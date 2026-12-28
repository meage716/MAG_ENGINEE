// Eksikler 4 (editor): gecis ve engel seviye ekranindan. Panelde alcak engel, kirilabilir nesne (can, ses, parcacik, kirik
// hali, kalici, olay), alanda cukur (kendi hasari, olay), yaratikta atlayis mesafesi ve kacis yolu, oyuncuda dusme hasari;
// paletten alcak duvar ve cukur; tuvalde duraga tiklama, duragi ve yaricapi surukleme; sag tik eylemleri; kacan dusmani
// kopyala + yapistir (duraklar birlikte kayar), ad degisince kayitlar tasinir; hatali yol reddedilir; motor odayi hatasiz
// yukler; yerlesim tasmaz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { EdJournalBreak(); ShFrame(&target, in, 1.0f); }
static f32 SX(f32 wx) { return lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom; }
static f32 SY(f32 wy) { return lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom; }
static ShInput At(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true;
    in.mx = x, in.my = y;
    return in;
}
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
static void Middle(ShRect r) { Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f); }
static void RClick(f32 wx, f32 wy) {
    ShInput in = At(SX(wx), SY(wy));
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
}
static bool Menu(int act) {
    if (shf.popup != ShId("lo.cmenu", 0)) return false;
    for (int i = 0; i < lm.count; ++i)
        if (lm.act[i] == act) {
            Middle(ShFieldRect(ShId("sh.menu", i)));
            return true;
        }
    return false;
}
static bool Offered(int act) {
    for (int i = 0; i < lm.count; ++i)
        if (lm.act[i] == act) return true;
    return false;
}
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1) {
    ShInput in = At(SX(x0), SY(y0));
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    for (int k = 1; k <= 5; ++k) {
        in.mx = SX(x0 + (x1 - x0) * (f32)k / 5), in.my = SY(y0 + (y1 - y0) * (f32)k / 5);
        Frame(&in);
    }
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static ShRect Field(const char* key, int index) {
    for (f32 y = 0; y <= li.content + 40; y += 40) {
        li.scroll = y;
        Frame(&none);
        ShRect r = ShFieldRect(ShId(key, index));
        if (r.w > 10 && r.y > 0) return r;
    }
    return (ShRect){-100, -100, 0, 0};
}
static bool Shown(const char* key) { return Field(key, 0).w > 10; }
static f32 Split(ShRect r) { return fminf(r.w * 0.45f, ShDp(120)); }
static void Toggle(const char* key) {
    ShRect r = Field(key, 0);
    Click(r.x + Split(r) + ShDp(14), r.y + r.h * 0.5f);
}
static void Type(const char* key, const char* text) {
    ShRect r = Field(key, 0);
    f32 x = r.x + Split(r) + 6, y = r.y + r.h * 0.5f;
    Click(x, y);
    ShInput in = At(x, y);
    in.backspace = true;
    for (int i = 0; i < 48; ++i) Frame(&in);
    in.backspace = false;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0, in.enter = true;
    Frame(&in);
    Frame(&none);
}
static bool PickItem(const char* key, const char* item) {
    ShRect r = Field(key, 0);
    Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
    if (!shf.popup) return false;
    for (int i = 0; i < shf.count; ++i)
        if (!strcmp(shf.items[i], item)) {
            shf.scroll = i >= 8 ? i - 4 : 0;
            Frame(&none);
            Click(shf.box.x + ShDp(30), shf.box.y + shf.head + ShDp(2) + (f32)(i - shf.scroll) * ShDp(24) + ShDp(12));
            return true;
        }
    return false;
}
static bool ChooseImage(const char* key, const char* item) {
    ShRect r = Field(key, 0);
    Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
    if (!shf.popup || !shf.grid) return false;
    for (int i = 0; i < shf.count; ++i)
        if (!strcmp(shf.items[i], item)) {
            f32 cell = ShDp(64);
            shf.scroll = 0;
            Frame(&none);
            Click(shf.box.x + ShDp(2) + (f32)(i % 5) * cell + cell * 0.5f, shf.box.y + shf.head + ShDp(2) + (f32)(i / 5) * cell + cell * 0.5f);
            return true;
        }
    return false;
}
static bool Place_(int row) { // paletten sec
    lo.panel_tab = 0, lo.palette_scroll = 0;
    Frame(&none);
    ShRect r = {0};
    for (int k = 0; k < 24 && r.w < 10; ++k) lo.palette_scroll = k, Frame(&none), r = ShFieldRect(ShId("lo.place", row));
    if (r.w < 10) return false;
    Middle(r);
    return true;
}
static bool FleeDone(const char* n) { EdFlee f = EdLvFlee(n); return f.done[0] != 0; }
static bool PitEvent(const char* n) { EdPit p = EdLvPit(n); return p.event[0] != 0; }
static bool Has(const char* text) { return strstr(ed.extras, text) != NULL; }
static void Select(int kind, int index) {
    lo.sel_kind = kind, lo.sel = index;
    Frame(&none);
    Frame(&none);
}
static int SpawnOf(const char* name) {
    EdStructureRefresh();
    for (int i = 0; i < ed_spawn_count; ++i)
        if (!strcmp(ed_spawns[i].name, name)) return i;
    return -1;
}
static int PropIndex(const char* name) {
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, name)) return i;
    return -1;
}
static bool SaveTone(const wchar_t* path) {
    static short data[9600];
    for (int i = 0; i < 9600; ++i) data[i] = (short)(8000 * sinf((f32)i * 0.06f));
    unsigned head[11] = {0x46464952u, 36 + sizeof(data), 0x45564157u, 0x20746D66u, 16, 0x00010001u, 48000, 96000, 0x00100002u,
                         0x61746164u, sizeof(data)};
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    bool ok = fwrite(head, sizeof(head), 1, f) == 1 && fwrite(data, sizeof(data), 1, f) == 1;
    fclose(f);
    return ok;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], file[1300];
    char line[200], name[32], other[32];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-obsed-%lu", base, GetCurrentProcessId());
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
    {
        static u32 px[16 * 24];
        for (int i = 0; i < 16 * 24; ++i) px[i] = 0xFF8A6A40u;
        swprintf_s(file, 1300, L"%ls\\kirik.png", folder);
        CHECK(AseSavePng(file, px, 16, 24) && EdImportImage(file, "kirik") >= 0);
        swprintf_s(file, 1300, L"%ls\\catirti.wav", folder);
        CHECK(SaveTone(file) && EdImportSound(file, "catirti") >= 0);
    }
    CHECK(EdAddContent(MAG_CONTENT_TEMPLATE, "hirsiz",
                       "MAG_TEMPLATE 1\nkind enemy\nmax_health 30\ndamage 1\nspeed 200\ncolor E06C75\n") >= 0);
    ed_open_dry = true;
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    int start = EdFindAsset("@room.start");
    sh.selected_asset = start;
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none);
    Frame(&none);
    CHECK(ed.loaded && lv.canvas_rect.w > 100);
    lv.zoom = fminf(lv.canvas_rect.w / 1600.0f, lv.canvas_rect.h / 900.0f) * 0.95f, lv.pan_x = lv.pan_y = 0, lo.snap = 0;

    // 1) Nesne: alcak engel, sonra kirilabilir (can, ses, parcacik, kirik hali, kalici, olay).
    RClick(600, 500);
    CHECK(Menu(LM_PROP));
    Middle(ShFieldRect(ShId("sh.menu", 0)));
    int p = ed.doc.count - 1;
    strcpy_s(name, sizeof(name), ed.doc.props[p].name);
    f32 cx = (f32)ed.doc.props[p].x + (f32)ed.doc.props[p].w * 0.5f, cy = (f32)ed.doc.props[p].y + (f32)ed.doc.props[p].d * 0.5f;
    Select(LO_SEL_PROP, p);
    Toggle("li.low");
    CHECK(EdLvPropValue(name, "low", 0) == 1 && !EdDirty());
    CHECK(!Shown("li.bhealth"));
    Toggle("li.break");
    CHECK(EdLvBreak(name).on && Shown("li.bhealth"));
    Type("li.bhealth", "45");
    CHECK(EdLvBreak(name).health == 45);
    CHECK(PickItem("li.bsound", "@sound.catirti") && !strcmp(EdLvBreak(name).sound, "@sound.catirti"));
    CHECK(PickItem("li.beffect", "Kıvılcım") && !strcmp(EdLvBreak(name).effect, "sparks"));
    CHECK(ChooseImage("li.bimage", "@image.kirik") && !strcmp(EdLvBreak(name).broken, "@image.kirik"));
    Toggle("li.bkeep");
    sprintf_s(line, sizeof(line), "break %s 45 effect sparks sound @sound.catirti broken @image.kirik keep", name);
    CHECK(Has(line));
    Middle(Field("li.ebreak", 9)); // → olay yoksa yazilir ve koda gidilir
    {
        char event[64];
        EdLvEvent(name, "death", event, sizeof(event));
        CHECK(event[0]);
    }
    // Sag tik: alcak engeli kapat, davranis ekle listesinde ikisi de var.
    RClick(cx, cy);
    CHECK(Offered(LM_LOW_TOGGLE) && Menu(LM_LOW_TOGGLE) && EdLvPropValue(name, "low", 0) == 0);
    Select(LO_SEL_PROP, PropIndex(name));
    Toggle("li.break");
    CHECK(!EdLvBreak(name).on && !Has("break "));
    CHECK(EdAddBehavior(name, ED_BEH_BREAK) && EdLvBreak(name).on && EdAddBehavior(name, ED_BEH_LOW) && EdLvPropValue(name, "low", 0) == 1);

    // 2) Cukur: paletten; kendi hasari, olay; sag tikla alan olur ve yeniden cukur.
    int areas = (EdStructureRefresh(), ed_area_count);
    CHECK(Place_(7) && lo.place == LO_PLACE_PIT);
    Click(SX(1000), SY(300));
    EdStructureRefresh();
    CHECK(ed_area_count == areas + 1 && lo.sel_kind == LO_SEL_AREA);
    int area = lo.sel;
    strcpy_s(other, sizeof(other), ed_areas[area].name);
    CHECK(EdLvPit(other).on && EdLvPit(other).damage == -1);
    lo.place = LO_PLACE_NONE;
    Toggle("li.pitown");
    CHECK(EdLvPit(other).damage == 10);
    Type("li.pitdmg", "35");
    Middle(Field("li.pitfall", 9));
    CHECK(EdLvPit(other).damage == 35 && PitEvent(other));
    sprintf_s(line, sizeof(line), "pit %s damage 35 fall %s", other, EdLvPit(other).event);
    CHECK(Has(line));
    f32 ax = (f32)ed_areas[area].x + 20, ay = (f32)ed_areas[area].y + 20;
    RClick(ax, ay);
    CHECK(Menu(LM_PIT_TOGGLE) && !EdLvPit(other).on);
    RClick(ax, ay);
    CHECK(Menu(LM_PIT_TOGGLE) && EdLvPit(other).on);

    // 3) Alcak duvar: paletten, iki nokta, Enter; panelden ve sag tiktan degisir.
    CHECK(Place_(6) && lo.place == LO_PLACE_PARTITION && lo.wall_low);
    Click(SX(200), SY(700));
    Click(SX(500), SY(700));
    {
        ShInput in = At(SX(500), SY(700));
        in.enter = true;
        Frame(&in);
        Frame(&none);
    }
    lo.place = LO_PLACE_NONE;
    {
        int rec = -1;
        for (int i = 0; i < ed_lv_record_count; ++i)
            if (ed_lv_records[i].kind == ED_REC_PARTITION) rec = i;
        CHECK(rec >= 0 && ed_lv_records[rec].low);
        const short* w = ed_lv_records[rec].pts;
        CHECK(ed_lv_records[rec].pts_n == 2 && abs(w[0] - 200) <= 4 && abs(w[2] - 500) <= 4 && w[1] == w[3] && abs(w[1] - 700) <= 4);
        Select(LO_SEL_RECORD, rec);
        Toggle("li.wlow");
        Frame(&none);
        CHECK(Has("partition ") && !ed_lv_records[rec].low);
        RClick(350, 700);
        CHECK(Menu(LM_LOW_TOGGLE));
        Frame(&none);
        CHECK(ed_lv_records[rec].low);
    }

    // 4) Kacan dusman: panelden ac, tuvalde duraklara tikla, duragi ve yaricapi surukle.
    CHECK(EdPlaceSpawn(EdFindAsset("@template.hirsiz"), 300, 300) >= 0 && EdLvSave());
    EdStructureRefresh();
    int s = ed_spawn_count - 1;
    strcpy_s(other, sizeof(other), ed_spawns[s].name);
    Select(LO_SEL_SPAWN, s);
    Toggle("li.flee");
    CHECK(EdLvFlee(other).on && EdLvFlee(other).count == 1);
    Type("li.fleer", "320");
    CHECK(EdLvFlee(other).radius == 320);
    Middle(Field("li.fleeadd", 0));
    CHECK(lo.place == LO_PLACE_FLEE);
    Click(SX(700), SY(200));
    Click(SX(1200), SY(600));
    {
        ShInput in = none;
        in.inside = true, in.escape = true;
        Frame(&in);
        Frame(&none);
    }
    CHECK(lo.place == LO_PLACE_NONE && EdLvFlee(other).count == 3);
    Select(LO_SEL_SPAWN, SpawnOf(other));
    {
        EdFlee f = EdLvFlee(other);
        f32 bx, by, bw, bd;
        LoCreatureBox(SpawnOf(other), &bx, &by, &bw, &bd);
        CHECK(fabsf((f32)f.x[1] + bw * 0.5f - 700) <= 2 && fabsf((f32)f.y[1] + bd * 0.5f - 200) <= 2);
        Drag((f32)f.x[1] + bw * 0.5f, (f32)f.y[1] + bd * 0.5f, 800, 260);
        EdFlee g = EdLvFlee(other);
        CHECK(g.count == 3 && fabsf((f32)g.x[1] + bw * 0.5f - 800) <= 3 && fabsf((f32)g.y[1] + bd * 0.5f - 260) <= 3 && g.x[2] == f.x[2]);
        LoCreatureBox(SpawnOf(other), &bx, &by, &bw, &bd);
        Drag(bx + bw * 0.5f + 320, by + bd, bx + bw * 0.5f + 400, by + bd);
        CHECK(abs(EdLvFlee(other).radius - 400) <= 4);
        EdUndoAll(false);
        CHECK(EdLvFlee(other).radius == 320); // tek geri al adimi
        EdUndoAll(true);
    }
    Middle(Field("li.fleedone", 9));
    CHECK(FleeDone(other));
    // Kopyala + yapistir: duraklar yaratikla birlikte kayar. Ad degisir: kayit tasinir.
    {
        EdFlee f = EdLvFlee(other);
        int spawns = ed_spawn_count, sx = ed_spawns[SpawnOf(other)].x;
        Select(LO_SEL_SPAWN, SpawnOf(other));
        LoCopy();
        RClick(700, 420);
        CHECK(Menu(LM_PASTE));
        EdStructureRefresh();
        CHECK(ed_spawn_count == spawns + 1);
        EdFlee g = EdLvFlee(ed_spawns[ed_spawn_count - 1].name);
        CHECK(g.on && g.count == 3 && g.x[0] - f.x[0] == ed_spawns[ed_spawn_count - 1].x - sx && !strcmp(g.done, f.done));
        CHECK(EdLvRename(other, "kacak") && EdLvSave() && !EdLvFlee(other).on && EdLvFlee("kacak").count == 3);
        CHECK(EdLvRename(name, "fici") && EdLvSave() && EdLvBreak("fici").on);
    }
    // Sag tik: son durak silinir; davranis listesi atlamayi yazar; panelde atlayis mesafesi.
    {
        int k = SpawnOf("kacak");
        Select(LO_SEL_SPAWN, k);
        f32 bx, by, bw, bd;
        LoCreatureBox(k, &bx, &by, &bw, &bd);
        RClick(bx + bw * 0.5f, by + bd * 0.5f);
        CHECK(Offered(LM_FLEE_POINT) && Menu(LM_FLEE_DROP) && EdLvFlee("kacak").count == 2);
        CHECK(EdAddBehavior("kacak", ED_BEH_JUMP));
        k = SpawnOf("kacak");
        CHECK(k >= 0 && Has("jump=160"));
        Select(LO_SEL_SPAWN, k);
        CHECK(Shown("lt.jump"));
        Type("lt.jump", "240");
        CHECK(Has("jump=240") && !Has("jump=160"));
    }
    // 5) Oyuncu: dusme hasari projenin ayarina yazilir.
    Select(LO_SEL_START, 0);
    Type("li.pfall", "25");
    CHECK(PickItem("li.pfallsound", "@sound.catirti"));
    {
        char value[96];
        CHECK(EdSettingValue("fall_damage", value, sizeof(value)) && !strcmp(value, "25"));
        CHECK(EdSettingValue("fall_sound", value, sizeof(value)) && !strcmp(value, "@sound.catirti"));
    }
    // 6) Hatali yol kaydedilmez; dogrusu motorda calisir.
    {
        EdFlee f = EdLvFlee("kacak");
        f.x[1] = 99999;
        CHECK(!EdLvSetFlee("kacak", &f));
        CHECK(EdLvFlee("kacak").count == 2);
    }
    CHECK(EdOpenRoom(start) && EdPlay(960, 540));
    {
        GameInput in = {0};
        for (int i = 0; i < 5; ++i) CHECK(Engine_Step(&in));
        CHECK(!MagRoomError()[0] && mag_pit_count == 1 && mag_break_count == 1 && mag_flee_count == 2);
        int thief = MagObjectIndex(Find("kacak"));
        CHECK(thief >= 0 && mag_agents[thief].jump == 240 && Get(Find("fici"), LOW) == 1);
    }
    EdStop();
    // 7) Yerlesim: butun yeni satirlar acikken tasma yok.
    shu.overflow = 0;
    Select(LO_SEL_PROP, PropIndex("fici"));
    for (f32 y = 0; y < li.content; y += 120) li.scroll = y, Frame(&none);
    Select(LO_SEL_SPAWN, SpawnOf("kacak"));
    for (f32 y = 0; y < li.content; y += 120) li.scroll = y, Frame(&none);
    CHECK(shu.overflow == 0);
    li.scroll = 0;
    Frame(&none);
    {
        u32* q = target.memory;
        for (int i = 0; i < 1700 * 1000; ++i) q[i] |= 0xFF000000u;
        AseSavePng(L"obstacles-editor.png", q, 1700, 1000);
    }
    sh.screen = SH_START;
    Frame(&none);
    free(target.memory);
    SHFileOperationW(&op);
    printf("PASS: %d checks; level screen edits low obstacles, breakables, pits, low walls, enemy jump and flee routes: panel fields, "
           "palette, canvas dragging, right-click, copy/paste, rename, undo; the engine loads the room.\n",
           checks);
    return 0;
}
