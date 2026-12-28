// Eksikler 8, editor: Sinematik rolu. Bos projede sablon karti, katman surukleme ve anahtarlar, zaman cizelgesi (oynatma basi,
// anahtar, isaret, sure), sag panel, geri al, oda sahnesinde yuruyus yolu, oyunda izle, PNG/ses birakma ve denetimler.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,cv.status,Error(),ed_cine.def.error);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static void MouseAt(f32 x, f32 y, bool right) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    Frame(&in);
    if (right) in.rpressed = in.rdown = true;
    else in.pressed = in.down = true;
    Frame(&in);
    in.rpressed = in.rdown = in.pressed = in.down = false;
    in.released = !right;
    Frame(&in);
    Frame(&none);
}
static void Click(ShRect r) { MouseAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false); }
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1) {
    ShInput in = none;
    in.inside = true, in.mx = x0, in.my = y0;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    for (int i = 1; i <= 4; ++i) in.mx = x0 + (x1 - x0) * (f32)i / 4, in.my = y0 + (y1 - y0) * (f32)i / 4, Frame(&in);
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static bool Seen(const char* key, int index) {
    ShRect r = ShFieldRect(ShId(key, index));
    return r.w > 1 && r.y > 0 && r.y + r.h <= (f32)target.height + 1;
}
static bool Press(const char* key, int index) {
    if (!Seen(key, index)) return false;
    Click(ShFieldRect(ShId(key, index)));
    return true;
}
static void Chars(const char* text) {
    ShInput in = none;
    in.select_all = true;
    Frame(&in);
    in.select_all = false, in.backspace = true;
    for (int i = 0; i < 40; ++i) Frame(&in);
    in.backspace = false;
    while (*text) {
        in.char_count = 0;
        for (; *text && in.char_count < 12; ++text) in.chars[in.char_count++] = (u32)(unsigned char)*text;
        Frame(&in);
    }
    in.char_count = 0;
}
static bool Type(const char* key, int index, const char* text, bool enter) {
    if (!Seen(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    MouseAt(r.x + r.w * 0.62f, r.y + r.h * 0.5f, false);
    Chars(text);
    if (enter) {
        ShInput in = none;
        in.enter = true;
        Frame(&in), Frame(&none);
    }
    return true;
}
static bool Pick(const char* item) { // acik listeden
    if (!shf.popup) return false;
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
    if (!Seen(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    MouseAt(r.x + r.w - 20, r.y + r.h * 0.5f, false);
    return Pick(item);
}
static bool HasRef(const char* ref, const char* needle) {
    int a = EdFindAsset(ref);
    wchar_t path[1024];
    static char text[262144];
    return a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle) != NULL;
}
static void Shot(const wchar_t* name) {
    u32* copy = malloc((size_t)target.width * (size_t)target.height * 4);
    if (!copy) return;
    for (int i = 0; i < target.width * target.height; ++i) copy[i] = ((u32*)target.memory)[i] | 0xFF000000u;
    AseSavePng(name, copy, target.width, target.height);
    free(copy);
}
static int Errors(void) { // project_check hatalari
    static MagProjectReport report;
    ed.links_stale = true;
    EdRefreshLinks();
    mag_project = ed.project;
    MagCheckProject(&report, stderr);
    return report.errors;
}
static ShRect Canvas(f32 x, f32 y) { return (ShRect){cv.scene.x + x * cv.k - 1, cv.scene.y + y * cv.k - 1, 2, 2}; }
static void Key(bool del, bool undo, u32 c) {
    ShInput in = none;
    in.inside = true, in.mx = cv.canvas_rect.x + 8, in.my = cv.canvas_rect.y + 8;
    in.del = del, in.undo = undo;
    if (c) in.chars[0] = c, in.char_count = 1;
    Frame(&in), Frame(&none);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-cineed-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    static u32 px[200 * 120];
    for (int y = 0; y < 120; ++y)
        for (int x = 0; x < 200; ++x) px[y * 200 + x] = 0xFF203040u + (u32)(y / 2) * 0x010101u;
    swprintf_s(png, 1200, L"%ls\\Gök yüzü.png", folder);
    CHECK(AseSavePng(png, px, 200, 120));
    int start = EdFindAsset("@room.start");
    {
        wchar_t path[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[start].file, path, 1024) &&
              EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 300 450\nprop masa 600 400 60 40 885533\nprop dolap 900 400 60 40 885533\n"));
    }
    CHECK(EdLvRoom(EdFindAsset("@room.start")));
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    ShOpenRole(SH_ROLE_CINEMA);
    sh.preview = SH_PREVIEW_RIGHT;
    Frame(&none), Frame(&none);

    // A. Bos proje: sablon kartlari; kart sahneyi kurar.
    CHECK(Seen("cv.template", 0) && Seen("cv.template", 4) && shu.overflow == 0);
    Shot(L"build\\cinema-empty.png");
    CHECK(Press("cv.template", ED_CINE_OPENING));
    CHECK(EdFindAsset("@cinema.acilis") >= 0 && ed_cine.ok && ed_cine.def.layer_count == 5 && ed_cine.def.cue_count == 2);
    Frame(&none);
    CHECK(sh.selected_asset == ed_cine.asset && Seen("cv.canvas", 0) && Seen("cv.ruler", 0) && Seen("cv.title", 0));
    cv.frozen = true;
    CHECK(shu.overflow == 0);
    CvGo(3000);
    Frame(&none);
    Shot(L"build\\cinema-opening.png");
    CHECK(Errors() == 0);
    const int asset = ed_cine.asset;

    // B. Tuval: yaziyi surukle -> hareketi olan ozellik degilse yer degisir; anahtar koyunca o an degisir. Ctrl+Z geri alir.
    MagCinemaDef* d = &ed_cine.def;
    {
        const int l = MagCineLayerOf(d, "baslik");
        CHECK(l >= 0);
        const f32 x0 = EdCineValue(l, MAG_CP_X, 3000), y0 = EdCineValue(l, MAG_CP_Y, 3000);
        ShRect at = Canvas(x0, y0);
        Click(at);
        CHECK(cv.sel == CV_SEL_LAYER && cv.layer == l && Seen("cv.name", 0) && Seen("cv.x", 0));
        Drag(at.x, at.y, at.x + 50 * cv.k, at.y + 60 * cv.k);
        CHECK(fabsf(EdCineValue(l, MAG_CP_X, 3000) - (x0 + 50)) <= 1 && fabsf(EdCineValue(l, MAG_CP_Y, 3000) - (y0 + 60)) <= 1);
        CHECK(EdCineKeyCount(l, MAG_CP_X) == 1);
        CHECK(HasRef("@cinema.acilis", "key baslik 1500 x="));
        Key(false, true, 0); // Ctrl+Z
        CHECK(fabsf(EdCineValue(l, MAG_CP_X, 3000) - x0) < 0.5f);
        Key(false, false, 'k');
        CHECK(cv.key >= 0 && d->keys[cv.key].t == 3000 && EdCineKeyCount(l, MAG_CP_X) == 2);
        CvGo(4000);
        Frame(&none);
        at = Canvas(EdCineValue(l, MAG_CP_X, 4000), EdCineValue(l, MAG_CP_Y, 4000));
        Drag(at.x, at.y, at.x + 80 * cv.k, at.y); // baska anda surukle: orada yeni durak
        CHECK(EdCineKeyCount(l, MAG_CP_X) == 3 && fabsf(EdCineValue(l, MAG_CP_X, 4000) - (x0 + 80)) <= 1 && fabsf(EdCineValue(l, MAG_CP_X, 3000) - x0) < 0.5f);
        // Olcek kosesi.
        MagCineSpot s;
        f32 p[5][2];
        const f32 was = EdCineValue(l, MAG_CP_SCALE, 4000);
        CHECK(CvSpot(l, &s));
        CvCorners(&s, p);
        Drag(p[2][0], p[2][1], s.x + (p[2][0] - s.x) * 1.5f, s.y + (p[2][1] - s.y) * 1.5f);
        CHECK(fabsf(EdCineValue(l, MAG_CP_SCALE, 4000) - was * 1.5f) <= 4);
        CHECK(Seen("cv.kease", 0) && Seen("cv.scale", 0) && shu.overflow == 0);
        Shot(L"build\\cinema-layer.png");
        // Oklar: tuvalin ustunde iter, cizelgede zamani tasir.
        ShInput in = none;
        in.inside = true, in.mx = cv.canvas_rect.x + 8, in.my = cv.canvas_rect.y + 8, in.right = true;
        const f32 xn = EdCineValue(l, MAG_CP_X, 4000);
        Frame(&in);
        CHECK(fabsf(EdCineValue(l, MAG_CP_X, 4000) - (xn + 1)) < 0.5f);
        in.mx = cv.track.x + 5, in.my = cv.track.y + 5;
        Frame(&in);
        CHECK(CvNow() == 4100);
        // Kamera secili: tuvali surukle, o anda oraya bakar; kipirdamadan tik katmani secer.
        CvSelect(CV_SEL_CAMERA, 0);
        Frame(&none);
        const f32 cx = EdCineValue(MAG_CINE_CAMERA, MAG_CP_X, 4100), cz = EdCineValue(MAG_CINE_CAMERA, MAG_CP_SCALE, 4100) / 100;
        at = Canvas(400, 200);
        Drag(at.x, at.y, at.x - 60 * cv.k * cz, at.y);
        CHECK(cv.sel == CV_SEL_CAMERA && fabsf(EdCineValue(MAG_CINE_CAMERA, MAG_CP_X, 4100) - (cx + 60)) <= 1.5f);
        CHECK(EdUndoAll(false));
        Frame(&none);
        CHECK(fabsf(EdCineValue(MAG_CINE_CAMERA, MAG_CP_X, 4100) - cx) < 0.6f);
        CvSelect(CV_SEL_LAYER, l);
        Frame(&none);
    }

    // C. Zaman cizelgesi.
    {
        Frame(&none);
        ShRect ruler = ShFieldRect(ShId("cv.ruler", 0));
        MouseAt(CvX(6000), ruler.y + 6, false);
        CHECK(CvNow() == 6000 && CvSayAt(6000) == 0);
        Shot(L"build\\cinema-caption.png");
        CHECK(Press("cv.cue", 0) && cv.sel == CV_SEL_CUE && cv.cue == 0 && Seen("cv.text", 0) && Seen("cv.ms", 0));
        // Yazi: baska yere tiklayinca yazilir.
        Click(ShFieldRect(ShId("cv.text", 0)));
        Chars("Sis yine geldi.");
        CHECK(Press("cv.cue", 1));
        CHECK(cv.cue == 1 && !strcmp(d->cues[1].text, "İkincisi de buraya.") && HasRef("@cinema.acilis", "say s1 2600 - Sis yine geldi."));
        // Isareti surukle, ucundan uzat.
        ShRect b = ShFieldRect(ShId("cv.cue", 1));
        Drag(b.x + 20, b.y + 8, b.x + 20 + 500 * cv.px, b.y + 8);
        CHECK(d->cues[1].t == 9100 && cv.cue == 1);
        b = ShFieldRect(ShId("cv.cue", 1));
        Drag(b.x + b.w - 2, b.y + 8, b.x + b.w - 2 + 300 * cv.px, b.y + 8);
        CHECK(d->cues[1].ms == 2500 || d->cues[1].ms == 2550 || d->cues[1].ms == 2450);
        // Anahtari surukle.
        const int l = MagCineLayerOf(d, "perde"), k = EdCineKeyFind(l, 1800);
        CHECK(k >= 0);
        b = ShFieldRect(ShId("cv.key", k));
        Drag(b.x + b.w * 0.5f, b.y + b.h * 0.5f, b.x + b.w * 0.5f + 700 * cv.px, b.y + b.h * 0.5f);
        CHECK(EdCineKeyFind(l, 2500) >= 0 && EdCineKeyFind(l, 1800) < 0 && cv.sel == CV_SEL_LAYER && cv.layer == l && cv.key >= 0);
        // Sag tik: gecis ve silme.
        b = ShFieldRect(ShId("cv.key", cv.key));
        MouseAt(b.x + b.w * 0.5f, b.y + b.h * 0.5f, true);
        CHECK(Pick(ed_cine_ease_names[MAG_CE_HOLD]) && d->keys[cv.key].ease == MAG_CE_HOLD);
        // Ses seridine sag tik: isaret listesi.
        b = ShFieldRect(ShId("cv.lane", CV_LANE_FLOW));
        MouseAt(CvX(7000), b.y + b.h * 0.5f, true);
        CHECK(Pick("Yer imi") && d->cue_count == 3 && cv.sel == CV_SEL_CUE && d->cues[cv.cue].kind == MAG_CC_MARK && d->cues[cv.cue].t == 7000);
        CHECK(Type("cv.name", 0, "sonra", true) && HasRef("@cinema.acilis", "cue 7000 mark sonra"));
        // Secim: hedef yer imi.
        CvGo(8000);
        Frame(&none);
        CHECK(Press("cv.addcueb", 0) && Pick("Seçim") && d->cues[cv.cue].kind == MAG_CC_CHOICE);
        CHECK(Type("cv.ctext", 0, "Kapiyi ac", true) && Secenek("cv.cgo", 0, "sonra") && Press("cv.cadd", 0) && d->cues[cv.cue].n == 2);
        CHECK(HasRef("@cinema.acilis", "\"Kapiyi ac\" sonra") && shu.overflow == 0);
        Shot(L"build\\cinema-choice-edit.png");
        // Son: kirmizi cizgi surukle; geri al.
        ruler = ShFieldRect(ShId("cv.ruler", 0));
        Drag(CvX(12000), ruler.y + 6, CvX(11000), ruler.y + 6);
        CHECK(d->length == 11000);
        Key(false, true, 0);
        CHECK(d->length == 12000);
        // Sil: isaret, Ctrl+Z ile gelir.
        CHECK(cv.sel == CV_SEL_CUE);
        const int n = d->cue_count;
        Key(true, false, 0);
        CHECK(d->cue_count == n - 1);
        Key(false, true, 0);
        CHECK(d->cue_count == n && Errors() == 0);
        // Yakinlastir: cetvelde tekerlek; fare altindaki an yerinde kalir.
        ShInput in = none;
        in.inside = true, in.mx = CvX(5000), in.my = ruler.y + 6, in.wheel = 1;
        const f32 x5 = CvX(5000);
        for (int i = 0; i < 5; ++i) Frame(&in);
        CHECK(cv.tl_zoom > 2.5f && fabsf(CvX(5000) - x5) < 6);
        cv.tl_zoom = 1, cv.t0 = 0;
        Frame(&none);
    }

    // D. Katman ekle: PNG birak (yer, olcek), sirasi, cogalt, sil.
    {
        CvGo(0);
        CHECK(CvDropFile(png) && EdFindAsset("@image.gok_yuzu") >= 0);
        CHECK(cv.sel == CV_SEL_LAYER && d->layers[cv.layer].kind == MAG_CL_IMAGE && cv.layer == d->layer_count - 1);
        Frame(&none), Frame(&none); // cizelge yeni satira gore bir kare sonra buyur
        Shot(L"build\\cinema-image.png");
        const int l = cv.layer;
        ShRect head = ShFieldRect(ShId("cv.track", l + 1));
        MouseAt(head.x + 40, head.y + 8, true);
        CHECK(Pick("Arkaya al"));
        CHECK(cv.layer == l - 1 && d->layers[l - 1].kind == MAG_CL_IMAGE);
        CHECK(Press("cv.dup", 0) || (cv.panel_scroll = 4000, Frame(&none), Frame(&none), Press("cv.dup", 0)));
        CHECK(d->layer_count == 7 && cv.sel == CV_SEL_LAYER);
        Key(true, false, 0);
        CHECK(d->layer_count == 6);
    }

    // E. Oynat: saat ilerler, kabuk her adimda yeniden cizilir; sona gelince durur.
    {
        CvSelect(CV_SEL_SCENE, 0);
        CvGo(0);
        cv.frozen = false;
        CHECK(Press("cv.play", 0) && cv.play && sh_live == 2);
        for (int i = 0; i < 8; ++i) Sleep(16), Frame(&none);
        CHECK(cv.ms > 60 && cv.ms < 2000);
        Key(false, false, ' ');
        CHECK(!cv.play);
        Frame(&none);
        CHECK(sh_live == 0);
        cv.frozen = true;
    }

    // F. Oyunda izle: onizleme sahneyi oynatma basindan oynatir.
    {
        CvGo(6100);
        Frame(&none);
        CHECK(Press("cv.game", 0));
        Frame(&none);
        CHECK(sh_pv.running && CinemaActive() && CinemaTime() >= 6000 && CinemaTime() < 6400);
        Shot(L"build\\cinema-preview.png");
    }
    (void)asset;

    // G. Oda sahnesi: sablon, oda gorunumunde sag tikla yurut, kamera gezisi, oyundaki yer ayni, odaya girince oynar.
    {
        ShPvStop();
        CHECK(EdLvRoom(EdFindAsset("@room.start")));
        CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kukla", "templates/kukla.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\nspeed 0\n", NULL) >= 0);
        CHECK(EdPlaceSpawn(EdFindAsset("@template.kukla"), 1000, 600) >= 0 && EdLvSave() && ed_spawn_count == 1);
        Frame(&none);
        CHECK(Press("cv.new", 0) && Pick(ed_cine_templates[ED_CINE_ROOM][0]));
        Frame(&none), Frame(&none);
        CHECK(ed_cine.ok && !d->cover && ed_cine.def.w == 960 && EdCineRoom() && Seen("cv.view_", 1));
        CHECK(Press("cv.view_", 1) && cv.plan);
        Frame(&none);
        CvGo(d->length);
        f32 fx, fy;
        CHECK(EdCineFeetAt(ed_spawns[0].name, CvNow(), &fx, &fy));
        ShRect at = Canvas(fx, fy - 20);
        Click(at);
        CHECK(!strcmp(cv.actor, ed_spawns[0].name));
        at = Canvas(1300, 700);
        MouseAt(at.x + 1, at.y + 1, true);
        CHECK(Pick(CvObjectName(ed_spawns[0].name)));
        CHECK(cv.sel == CV_SEL_CUE && d->cues[cv.cue].kind == MAG_CC_MOVE && fabsf(d->cues[cv.cue].x - 1300) <= 1);
        const int cue = cv.cue, stop = d->cues[cue].t + d->cues[cue].ms;
        CHECK(d->length >= stop && EdCineFeetAt(ed_spawns[0].name, stop, &fx, &fy) && fabsf(fx - 1300) <= 1 && fabsf(fy - 700) <= 1);
        at = Canvas(1300, 700); // hedefi surukle
        ShRect to = Canvas(1200, 760);
        Drag(at.x + 1, at.y + 1, to.x + 1, to.y + 1);
        CHECK(fabsf(d->cues[cue].x - 1200) <= 2 && fabsf(d->cues[cue].y - 760) <= 2);
        CvGo(stop);
        Frame(&none);
        at = Canvas(700, 300);
        MouseAt(at.x + 1, at.y + 1, true);
        CHECK(Pick("Kamera buraya baksın") && cv.sel == CV_SEL_CAMERA && cv.key >= 0);
        f32 cx, cy, zoom;
        EdCineCamera(stop, &cx, &cy, &zoom);
        CHECK(fabsf(cx - 700) <= 2 && fabsf(cy - 300) <= 2 && shu.overflow == 0);
        Frame(&none);
        Shot(L"build\\cinema-plan.png");
        cv.plan = false;
        CvGo(stop / 2);
        Frame(&none);
        Shot(L"build\\cinema-room-edit.png");
        CHECK(Errors() == 0);
        // Oyunda izle: motor ayni yerde.
        const int mid = stop - 200;
        CvGo(mid);
        Frame(&none);
        CHECK(Press("cv.game", 0) && sh_pv.running && CinemaActive() && CinemaTime() >= mid - 20 && CinemaTime() < mid + 60);
        int o = Find(ed_spawns[0].name);
        CHECK(o >= 0 && EdCineFeetAt(ed_spawns[0].name, CinemaTime(), &fx, &fy));
        fprintf(stderr, "oyun %.1f %.1f editor %.1f %.1f\n", Get(o, FOOT_X), Get(o, FOOT_Y), fx, fy);
        CHECK(fabsf(Get(o, FOOT_X) - fx) <= 3 && fabsf(Get(o, FOOT_Y) - fy) <= 3);
        // Odaya girince oynasin.
        CvSelect(CV_SEL_SCENE, 0);
        Frame(&none), Frame(&none);
        cv.panel_scroll = 0;
        Frame(&none);
        CHECK(Press("cv.enter", 0) || (cv.panel_scroll = 200, Frame(&none), Frame(&none), Press("cv.enter", 0)));
        CHECK(HasRef("@room.start", "cinema @cinema.oda_sahnesi once"));
        ShPvStop();
    }

    // H. Denetim: olmayan ses, bayrak, nesne ve tanimsiz olay; nesnenin adi degisince sahne de degisir.
    {
        const int before = Errors();
        CHECK(before == 0);
        CHECK(EdLvRoom(EdFindAsset("@room.start")));
        CvGo(1000);
        const int at = EdCineCueAdd(MAG_CC_ANIM, 1000, "masa");
        CHECK(at >= 0 && HasRef("@cinema.oda_sahnesi", "cue 1000 anim masa"));
        CHECK(EdLvRename("masa", "yazi_masasi") && EdLvSave() && HasRef("@cinema.oda_sahnesi", "cue 1000 anim yazi_masasi") && Errors() == 0);
        wchar_t path[1024];
        static char text[65536], bad[65536];
        CHECK(MagEditorAssetPath(ed.project.entries[ed_cine.asset].file, path, 1024) && EdRead(path, text, sizeof(text)));
        snprintf(bad, sizeof(bad), "%scue 1500 sound @sound.yok\ncue 1500 flag olmayan 1\ncue 1600 face hayalet down\ncue 1700 event Tanimsiz\ncue 1800 say s9 500 - {renk}x\n", text);
        CHECK(EdWriteText(path, bad));
        MagDataSession(false);
        ed.links_stale = true;
        EdRefreshLinks();
        CHECK(Errors() == 4);
        bool event = false;
        for (int i = 0; i < ed_problem_count; ++i) event |= strstr(ed_problems[i].text, "event Tanimsiz is not defined") != NULL;
        CHECK(event);
        CHECK(EdWriteText(path, text));
        MagDataSession(false);
        CHECK(Errors() == 0);
    }

    // I. Ceviri tablosu, olay sayfasi eylemi, seviye panelinin alani ve adi degisen sahne.
    {
        static char table[65536];
        CHECK(EdTextTable(table, sizeof(table)) > 0 && strstr(table, "cinema.acilis/baslik\tŞEHİR ADI, YIL") && strstr(table, "cinema.acilis/s1\tSis yine geldi."));
        CHECK(strstr(table, "/1\tKapiyi ac"));
        ShOpenRole(SH_ROLE_LEVEL);
        CHECK(EdLvRoom(EdFindAsset("@room.start")));
        CHECK(EdRulesLoad());
        const int r = EdRuleNew("dolap", "use");
        CHECK(r >= 0);
        strcpy_s(ed_rules[r].act[0].kind, sizeof(ed_rules[r].act[0].kind), "cinema");
        strcpy_s(ed_rules[r].act[0].arg, sizeof(ed_rules[r].act[0].arg), "@cinema.acilis");
        strcpy_s(ed_rules[r].act[1].kind, sizeof(ed_rules[r].act[1].kind), "say");
        strcpy_s(ed_rules[r].act[1].text, sizeof(ed_rules[r].act[1].text), "Bitti");
        ed_rules[r].acts = 2;
        CHECK(EdRulesSave() && HasRef("@script.main", "Cinema(\"@cinema.acilis\");") && HasRef("@script.main", "wait until !CinemaActive();") && Errors() == 0);
        CHECK(EdRenameAsset(EdFindAsset("@cinema.acilis"), "giris") && EdFindAsset("@cinema.giris") >= 0);
        CHECK(HasRef("@script.main", "Cinema(\"@cinema.giris\");") && Errors() == 0);
        const int made = EdRoomCinemaAdd();
        CHECK(made >= 0 && HasRef("@room.start", "cinema @cinema.start_sahne once") && Errors() == 0);
    }

    // J. UI rolu: ara sahne yazisinin penceresi.
    {
        ShOpenRole(SH_ROLE_UI);
        Frame(&none);
        uiv.engine = -1;
        for (int k = 0; k < UI_ENGINE; ++k)
            if (ui_engine[k].window == MAG_WIN_CAPTION) uiv.engine = k;
        uiv.gallery = false;
        ui_sample_kind[MAG_WIN_CAPTION] = 1;
        Frame(&none), Frame(&none);
        Shot(L"build\\cinema-window.png");
        CHECK(shu.overflow == 0);
    }
    free(target.memory);
    printf("cinema editor: %d checks\n", checks);
    return 0;
}
