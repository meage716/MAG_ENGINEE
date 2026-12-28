// Animator 2 (28.4), ekran: zaman seridinde kare secimi (tik, Shift+tik), surukleyerek tasima, dugmeler, sag tik menusu ve
// tuslar; sogan zari; sahnede nokta surukleme (yalniz bu kare / butun kareler); katman kipi: dosya birakma, sahnede katmani
// tiklayip surukleme, ok tuslari, gizle, sira, Ctrl+S; kipten cikinca bekleyen kareler basilir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError(),an.status);return 1;}}while(0)
enum { W = 32, H = 48 };
static GameOffscreenBuffer target;
static ShInput none;
static char text[EX_BYTES];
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
static void ClickWith(f32 x, f32 y, bool shift) {
    ShInput in = At(x, y);
    in.shift = shift;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
}
static void Click(f32 x, f32 y) { ClickWith(x, y, false); }
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1) {
    ShInput in = At(x0, y0);
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    in.mx = (x0 + x1) * 0.5f, in.my = (y0 + y1) * 0.5f;
    Frame(&in);
    in.mx = x1, in.my = y1;
    Frame(&in);
    Frame(&in);
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static ShRect Field(uint64_t id) {
    Frame(&none);
    ShRect r = ShFieldRect(id);
    if (r.w > 0) return r;
    for (f32 y = 0; y < 6000; y += 200) {
        AnHomeScroll = y;
        Frame(&none);
        r = ShFieldRect(id);
        if (r.w > 0) return r;
        if (AnHomeScroll < y - 1) break;
    }
    return (ShRect){0, 0, 0, 0};
}
static bool Press(uint64_t id) {
    ShRect r = Field(id);
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (strstr(shf.items[i], part) && shf.items[i][0] != '!') {
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
            return true;
        }
    return false;
}
static void RClick(f32 x, f32 y) {
    ShInput in = At(x, y);
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
    Frame(&in);
}
static void Key(void (*set)(ShInput*)) { // fare sahnedeyken tus
    ShInput in = At(an.preview_rect.x + 5, an.preview_rect.y + 5);
    set(&in);
    Frame(&in);
    Frame(&none);
}
static void KDup(ShInput* i) { i->duplicate = true; }
static void KDel(ShInput* i) { i->del = true; }
static void KCopy(ShInput* i) { i->copy = true; }
static void KPaste(ShInput* i) { i->paste = true; }
static void KRight(ShInput* i) { i->right = true; }
static void KUpFast(ShInput* i) { i->up = i->shift = true; }
static void KMoveLeft(ShInput* i) { i->left = i->ctrl = true; }
static void KNext(ShInput* i) { i->chars[i->char_count++] = '.'; }
static void KSave(ShInput* i) { i->save = true; }
static void KUndo(ShInput* i) { i->undo = true; }
static bool Read(void) {
    wchar_t path[1024];
    return MagEditorAssetPath(ed.project.entries[an.anim].file, path, 1024) && EdRead(path, text, sizeof(text));
}
static bool Has(const char* line) {
    char needle[200];
    snprintf(needle, sizeof(needle), "\n%s\n", line);
    return Read() && strstr(text, needle);
}
static u32 Tone(int row, int col) { return 0xFF000000u | (u32)(row * 20 + 10) << 16 | (u32)(col * 20 + 10) << 8 | 0x40; }
static char order[80];
static const char* Order(void) { // yurumenin on satirindaki karelerin eski sirasi: "0 1 2 3" (? baska cizim, x bos)
    const MagImage* m = MagImageAt(MagLoadImage(an.sheet_image));
    const MagAnimClip* k = &an.set.clips[MAG_ANIM_WALK];
    order[0] = 0;
    for (int f = 0; f < k->count && m; ++f) {
        u32 p = m->pixels[(size_t)(k->row * H + 1) * m->width + (k->column + f) * W + 1];
        char one[8] = "?";
        if (!p) strcpy_s(one, 8, "x");
        for (int c = 0; c < 4; ++c)
            if (p == Tone(4, c)) snprintf(one, sizeof(one), "%d", c);
        if (f) strcat_s(order, sizeof(order), " ");
        strcat_s(order, sizeof(order), one);
    }
    return order;
}
static ShRect Cell(int f) { return ShFieldRect(ShId("an.frame", f)); }
static f32 MidX(ShRect r) { return r.x + r.w * 0.5f; }
static f32 MidY(ShRect r) { return r.y + r.h * 0.5f; }
// Karenin pikselinin sahnedeki yeri (AnPreview ile ayni hesap).
static void StageAt(f32 px, f32 py, f32* x, f32* y) {
    ShRect r = an.preview_rect;
    f32 scale = fminf(r.w * 0.7f / W, r.h * 0.72f / H) * (f32)an.zoom / 100.0f;
    int c = AnStudioClip(), f = AnFrameOf(EdCheckClip(&an.set, c));
    const MagAnimPoint* pivot = MagAnimPointAt(&an.set, MAG_POINT_PIVOT, c, an.dir, f);
    f32 left = r.w * 0.5f + an.pan_x - (pivot ? (f32)pivot->x : W * 0.5f) * scale, top = r.h * 0.86f + an.pan_y - (pivot ? (f32)pivot->y : (f32)H) * scale;
    *x = r.x + left + px * scale, *y = r.y + top + py * scale;
}
static u32 Sheet(int row, int frame, int x, int y) { // yurume karesinin pikseli
    const MagImage* m = MagImageAt(MagLoadImage(an.sheet_image));
    const MagAnimClip* k = &an.set.clips[MAG_ANIM_WALK];
    return m->pixels[(size_t)((k->row + row) * H + y) * m->width + (k->column + frame) * W + x];
}
static bool Shot(const wchar_t* path) { // ekran tamponunda alfa yok
    u32* m = target.memory;
    for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
    return AseSavePng(path, m, target.width, target.height);
}
static bool Fits(void) {
    if (shu.overflow) fprintf(stderr, "tasan: %s\n", shu.overflow_text);
    return shu.overflow == 0;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], file[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-kare2-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    static u32 px[4 * W * 8 * H];
    for (int y = 0; y < 8 * H; ++y)
        for (int x = 0; x < 4 * W; ++x) px[y * 4 * W + x] = y / H < 4 && x / W > 1 ? 0 : Tone(y / H, x / W);
    swprintf_s(file, 1300, L"%ls\\kisi.png", root);
    CHECK(AseSavePng(file, px, 4 * W, 8 * H) && EdImportImage(file, "kisi") >= 0);
    int anim = EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kisi", "animations/kisi.animag",
                                 "MAG_ANIM 1\nsheet @image.kisi 32 48\nclip idle 0 0 2 4 loop\nclip walk 4 0 4 8 loop\npoint pivot walk down 0 16 46\n", NULL);
    CHECK(anim >= 0);
    target.width = 1700, target.height = 950, target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 950, 4);
    CHECK(target.memory);
    ShSettingsLoad();
    sh.preview = SH_PREVIEW_WINDOW; // sahne genis kalsin
    sh.screen = SH_ROLE, sh.role = SH_ROLE_ANIMATION;
    sh.selected_asset = anim;
    an.frozen = true, an.paused = true;
    Frame(&none);
    Frame(&none);
    CHECK(an.anim == anim && an.set_ok);
    AnSelectClip(MAG_ANIM_WALK);
    an.dir = 0, an.dir_view = 0, an.paused = true;
    Frame(&none);
    CHECK(!strcmp(Order(), "0 1 2 3") && Cell(3).w > 0);

    // --- Secim: tik, Shift+tik; dugmeyle cogalt; Ctrl+Z.
    Click(MidX(Cell(1)), MidY(Cell(1)));
    CHECK(AnFrameOf(&an.set.clips[MAG_ANIM_WALK]) == 1 && an.sel_first == 1 && an.sel_count == 1);
    ClickWith(MidX(Cell(2)), MidY(Cell(2)), true);
    CHECK(an.sel_first == 1 && an.sel_count == 2 && AnFrameOf(&an.set.clips[MAG_ANIM_WALK]) == 2);
    CHECK(Press(ShId("an.fdup", 0)) && !strcmp(Order(), "0 1 2 1 2 3") && an.sel_first == 3 && an.sel_count == 2 && AnFrameOf(&an.set.clips[MAG_ANIM_WALK]) == 3);
    Key(KUndo);
    CHECK(!strcmp(Order(), "0 1 2 3"));
    // Surukle: 1. kare 3.'nun arkasina; iki kare birlikte basa.
    Drag(MidX(Cell(0)), MidY(Cell(0)), Cell(2).x + Cell(2).w, MidY(Cell(2)));
    CHECK(!strcmp(Order(), "1 2 0 3") && an.sel_first == 2 && an.sel_count == 1);
    Click(MidX(Cell(2)), MidY(Cell(2)));
    ClickWith(MidX(Cell(3)), MidY(Cell(3)), true);
    Drag(MidX(Cell(3)), MidY(Cell(3)), Cell(0).x + 2, MidY(Cell(0)));
    CHECK(!strcmp(Order(), "0 3 1 2") && an.sel_first == 0 && an.sel_count == 2);
    // Kucuk oynama tasimaz.
    Drag(MidX(Cell(1)), MidY(Cell(1)), MidX(Cell(1)) + 4, MidY(Cell(1)));
    CHECK(!strcmp(Order(), "0 3 1 2"));
    // Tuslar: Ctrl+C / V / D, Delete, Ctrl+ok; bos kare dugmesi.
    Click(MidX(Cell(1)), MidY(Cell(1)));
    Key(KCopy);
    Click(MidX(Cell(3)), MidY(Cell(3)));
    Key(KPaste);
    CHECK(!strcmp(Order(), "0 3 1 2 3") && an.sel_first == 4);
    Key(KMoveLeft);
    CHECK(!strcmp(Order(), "0 3 1 3 2") && an.sel_first == 3);
    Key(KDel);
    CHECK(!strcmp(Order(), "0 3 1 2"));
    Key(KDup);
    CHECK(!strcmp(Order(), "0 3 1 2 2"));
    CHECK(Press(ShId("an.fadd", 0)) && !strcmp(Order(), "0 3 1 2 2 x"));
    CHECK(Press(ShId("an.fdel", 0)) && !strcmp(Order(), "0 3 1 2 2"));
    // Sag tik: secimin disindaki kareyi secer; menu kare islemlerini ve sesi birlikte tasir.
    RClick(MidX(Cell(4)), MidY(Cell(4)));
    CHECK(an.sel_first == 4 && PickItem("Kareyi sil") && !strcmp(Order(), "0 3 1 2"));
    RClick(MidX(Cell(0)), MidY(Cell(0)));
    CHECK(PickItem("Klibi ters çevir") && !strcmp(Order(), "2 1 3 0"));
    RClick(MidX(Cell(0)), MidY(Cell(0)));
    CHECK(PickItem("Geri dönüş") && !strcmp(Order(), "2 1 3 0 3 1"));
    RClick(MidX(Cell(5)), MidY(Cell(5)));
    CHECK(PickItem("PNG'den") && sh.request == SH_REQ_IMPORT_CHARACTER && sh.request_arg == 6);
    sh.request = 0;
    {
        static u32 dot[10 * 10];
        for (int i = 0; i < 100; ++i) dot[i] = 0xFFFF0080u;
        swprintf_s(file, 1300, L"%ls\\cizim.png", root);
        CHECK(AseSavePng(file, dot, 10, 10));
        AnFramePngFile(file);
        Frame(&none);
        CHECK(Sheet(0, 5, 16, H - 3) == 0xFFFF0080u && !Sheet(0, 5, 1, 1) && Sheet(1, 5, 1, 1) == Tone(5, 1)); // yalniz bu yon
    }
    // Son kare silinmez, neden durum satirinda.
    AnSelectClip(MAG_ANIM_WALK);
    Frame(&none);
    ClickWith(MidX(Cell(0)), MidY(Cell(0)), false);
    ClickWith(MidX(Cell(5)), MidY(Cell(5)), true);
    Key(KDel);
    CHECK(an.sel_count == 6 && strstr(an.status, "en az bir kare") && an.set.clips[MAG_ANIM_WALK].count == 6);

    // --- Sogan zari: komsu karenin rengi sahnede belirir. Kare 1 dar cizilsin diye 0. kareye kucuk cizim konur.
    AnSeekFrame(&an.set.clips[MAG_ANIM_WALK], 5);
    Frame(&none);
    f32 sx, sy;
    StageAt(3, 3, &sx, &sy);
    u32 plain = ((u32*)target.memory)[(int)sy * target.width + (int)sx];
    CHECK(Press(ShId("an.onion", 0)) && an.onion);
    u32 ghost = ((u32*)target.memory)[(int)sy * target.width + (int)sx];
    CHECK(plain != ghost && (ghost >> 16 & 255) > (plain >> 16 & 255)); // onceki kare kirmizi
    CHECK(Shot(L"build\\animator-sogan.png"));
    CHECK(Press(ShId("an.onion", 0)) && !an.onion);

    // --- Noktalar: sahnede surukle.
    AnSeekFrame(&an.set.clips[MAG_ANIM_WALK], 2);
    CHECK(Press(ShId("an.edit", AN_EDIT_POINTS)) && an.edit == AN_EDIT_POINTS && an.dir_view == 0);
    f32 x0, y0, x1, y1;
    StageAt(16, 24, &x0, &y0); // el noktasi yok: ortada soluk durur
    StageAt(24, 20, &x1, &y1);
    Drag(x0, y0, x1, y1);
    CHECK(Has("point hand walk down 2 24 20") && an.point_kind == MAG_POINT_HAND);
    Key(KRight);
    CHECK(Has("point hand walk down 2 25 20"));
    CHECK(Shot(L"build\\animator-noktalar.png"));
    CHECK(Press(ShId("an.pointspread", MAG_POINT_HAND)) && Has("point hand walk down 0 25 20") && !Has("point hand walk down 2 25 20"));
    CHECK(Press(ShId("an.pointall", 0)) && an.point_all);
    StageAt(25, 20, &x0, &y0);
    StageAt(20, 30, &x1, &y1);
    Drag(x0, y0, x1, y1);
    CHECK(Has("point hand walk down 0 20 30"));
    an.point_all = false;
    CHECK(Press(ShId("an.editclose", 0)) && an.edit == AN_EDIT_NONE);

    // --- Katmanlar: birakilan PNG'ler katman olur, sahnede tiklayip suruklenir.
    CHECK(Press(ShId("an.edit", AN_EDIT_LAYERS)) && an.edit == AN_EDIT_LAYERS && !ed_pose.open);
    CHECK(Shot(L"build\\animator-katman-bos.png"));
    static u32 body[W * H], hat[W * H];
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            body[y * W + x] = x >= 8 && x < 24 && y >= 16 && y < 46 ? 0xFF406080u : 0;
            hat[y * W + x] = x >= 10 && x < 22 && y >= 8 && y < 16 ? (x < 16 ? 0xFFE04030u : 0xFFF0C040u) : 0;
        }
    wchar_t one[1300], two[1300];
    swprintf_s(one, 1300, L"%ls\\1_govde.png", root);
    swprintf_s(two, 1300, L"%ls\\2_sapka.png", root);
    CHECK(AseSavePng(one, body, W, H) && AseSavePng(two, hat, W, H));
    const wchar_t* files[2] = {two, one}; // sirasi ada gore
    ShDropFiles(files, 2, 0, 0);
    Frame(&none);
    CHECK(ed_pose.open && ed_pose.count == 3 && !strcmp(ed_pose.layer[1].name, "1_govde") && an.layer == 2);
    CHECK(ShFieldRect(ShId("an.layer", 2)).w > 0 && Sheet(0, 2, 12, 10) == 0xFFE04030u && Sheet(0, 2, 12, 20) == 0xFF406080u);
    // Alttaki kare cizimini kapat: yalniz katmanlar.
    CHECK(Press(ShId("an.layeye", 0)) && ed_pose.layer[0].off && !Sheet(0, 2, 1, 1));
    // Govdeyi tiklayip surukle: secilir ve yalniz bu karede tasinir.
    StageAt(16.5f, 30.5f, &x0, &y0);
    StageAt(19.5f, 28.5f, &x1, &y1);
    Drag(x0, y0, x1, y1);
    CHECK(an.layer == 1 && ed_pose.pose[2][1].x == 3 && ed_pose.pose[2][1].y == -2 && !ed_pose.pose[1][1].x && Sheet(0, 2, 26, 20) == 0xFF406080u && !Sheet(0, 1, 26, 20));
    // Ok tuslari 1, Shift 10 piksel; nokta sonraki kare.
    Key(KRight);
    Key(KUpFast);
    CHECK(ed_pose.pose[2][1].x == 4 && ed_pose.pose[2][1].y == -12);
    Key(KNext);
    CHECK(AnFrameOf(&an.set.clips[MAG_ANIM_WALK]) == 3 && !ed_pose.pose[3][1].x);
    CHECK(Press(ShId("an.lprev", 0)) && ed_pose.pose[3][1].x == 4 && ed_pose.pose[3][1].y == -12 && !ed_pose.pose[4][1].x);
    Key(KUndo);
    CHECK(!ed_pose.pose[3][1].x && ed_pose.pose[2][1].x == 4);
    // Sag tik sahnede katmanin menusu: gizle, aynala, sira.
    StageAt(12.5f, 10.5f, &x0, &y0);
    RClick(x0, y0);
    CHECK(an.layer == 2 && PickItem("Bu karede aynala") && ed_pose.pose[3][2].flip && Sheet(0, 3, 12, 10) == 0xFFF0C040u && Sheet(0, 2, 12, 10) == 0xFFE04030u);
    RClick(x0, y0);
    CHECK(PickItem("Arkaya al") && an.layer == 1 && ed_pose.pose[3][1].flip);
    RClick(x0, y0);
    CHECK(PickItem("Bu karede gizle") && ed_pose.pose[3][1].hide && !Sheet(0, 3, 12, 10));
    CHECK(Shot(L"build\\animator-katman.png"));
    // Buyuk sayfa: islem sahnede gorunur, sayfa Ctrl+S'te basilir.
    ed_pose_auto = 0;
    CHECK(Press(ShId("an.layer", 1)) && Press(ShId("an.lreset", 0)) && !ed_pose.pose[3][1].hide && ed_pose_dirty && ShFieldRect(ShId("an.lbake", 0)).w > 0);
    Key(KSave);
    CHECK(!ed_pose_dirty);
    CHECK(Press(ShId("an.layeye", 1)) && ed_pose_dirty);
    // Baska role gecince kip kapanir, bekleyen kareler basilir.
    sh.role = SH_ROLE_SOUND;
    Frame(&none);
    CHECK(an.edit == AN_EDIT_NONE && !ed_pose_dirty && !ed_pose.open);
    sh.role = SH_ROLE_ANIMATION;
    Frame(&none);
    {
        wchar_t png[1024];
        MagImage disk = {0};
        CHECK(MagEditorAssetPath(ed.project.entries[EdFindAsset("@image.kisi")].file, png, 1024) && EdLoadPng(png, &disk));
        const MagImage* m = MagImageAt(MagLoadImage(an.sheet_image));
        bool same = m->width == disk.width && m->height == disk.height;
        for (int i = 0; same && i < disk.width * disk.height; ++i) same = m->pixels[i] == disk.pixels[i];
        CHECK(same);
        free(disk.pixels);
    }
    // Sag tik menusunden kip ve dar pencerede tasma yok.
    CHECK(Press(ShId("an.edit", AN_EDIT_LAYERS)) && ed_pose.open && ed_pose.count == 3);
    CHECK(Shot(L"build\\animator-katman2.png") && Fits());
    target.width = 1100, target.height = 700, target.pitch = 1100 * 4; // en kucuk pencere
    Frame(&none);
    Frame(&none);
    CHECK(Shot(L"build\\animator-katman-dar.png") && Fits());
    fprintf(stderr, "PASS: %d checks\n", checks);
    return 0;
}
