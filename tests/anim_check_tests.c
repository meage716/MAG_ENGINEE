// 27.8c: birakilan kare animasyonunun denetimi. Bekleme klibinde taban kaymasi, yurumede kopuk parca, yari saydam piksel ve
// palet disi renk bulunur; temiz kareler sorun vermez; 'art painted' yari saydami serbest birakir; rapor ice alma metnine
// eklenir. Kareler elle kurulur (Aseprite dosyasi gerekmez).
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ase_check);return 1;}}while(0)
static u32 frames[6][16 * 16];
static void Box(int f, int x, int y, int w, int h, u32 c) {
    for (int j = y; j < y + h; ++j)
        for (int i = x; i < x + w; ++i) frames[f][j * 16 + i] = c;
}
static void Setup(void) {
    memset(frames, 0, sizeof(frames));
    memset(ase_clips, 0, sizeof(ase_clips));
    ase_eight = false;
    ase_custom_count = 0;
    ase.width = ase.height = 16;
    ase.frames = 6;
    ase.frame_pixels = &frames[0][0];
    for (int f = 0; f < 6; ++f) Box(f, 5, 2, 6, 13, 0xFF336699); // govde, taban satiri 14
    ase_clips[MAG_ANIM_IDLE].defined = ase_clips[MAG_ANIM_WALK].defined = true;
    ase_clips[MAG_ANIM_IDLE].count = ase_clips[MAG_ANIM_WALK].count = 3;
    for (int d = 0; d < 4; ++d)
        for (int i = 0; i < 3; ++i) ase_clips[MAG_ANIM_IDLE].frames[d][i] = i, ase_clips[MAG_ANIM_WALK].frames[d][i] = 3 + i;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-animcheck-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    // Temiz.
    Setup();
    AseCheck();
    CHECK(ase_check_count == 0 && !ase_check[0]);
    // Taban kaymasi (bekleme 2. kare bir satir yukarida bitiyor ama iki piksel fark gerekir).
    Setup();
    Box(1, 5, 13, 6, 2, 0);
    AseCheck();
    CHECK(ase_check_count == 4 && strstr(ase_check, "idle aşağı: taban 2 piksel")); // dort yon ayni kareyi kullanir
    // Kopuk parca (yurume 2. kare).
    Setup();
    Box(4, 0, 0, 2, 2, 0xFF336699);
    AseCheck();
    CHECK(strstr(ase_check, "walk aşağı 2. kare: kopuk parça") && !strstr(ase_check, "idle"));
    // Tek piksellik kir sayilmaz.
    Setup();
    Box(4, 0, 0, 1, 1, 0xFF336699);
    AseCheck();
    CHECK(ase_check_count == 0);
    // Yari saydam piksel; boyali cizimde serbest.
    Setup();
    frames[2][3 * 16 + 7] = 0x80336699;
    AseCheck();
    CHECK(strstr(ase_check, "1 karede yari saydam piksel"));
    CHECK(EdSetSettingKey("art", "painted"));
    AseCheck();
    CHECK(!strstr(ase_check, "yari saydam"));
    CHECK(EdSetSettingKey("art", NULL));
    // Palet disi renk.
    {
        static u32 pal[4] = {0xFF336699, 0xFF000000, 0xFFFFFFFF, 0xFF808080};
        wchar_t png[1300];
        swprintf_s(png, 1300, L"%ls\\palet.png", folder);
        CHECK(AseSavePng(png, pal, 4, 1) && EdImportImage(png, "palet") >= 0);
        CHECK(EdSetSettingKey("anim_palette", "@image.palet"));
        Setup();
        AseCheck();
        CHECK(ase_check_count == 0);
        Box(0, 6, 4, 2, 2, 0xFFFF0000); // kirmizi palette yok
        AseCheck();
        CHECK(strstr(ase_check, "1 karede palet dışı renk"));
    }
    // Rapor: ice alma metnine eklenir.
    AseReport("Aseprite içeri alındı");
    CHECK(strstr(ase_report, "Denetim: ") && strstr(ase_report, "palet dışı"));
    Setup();
    AseReport("Aseprite içeri alındı");
    CHECK(strstr(ase_report, "Denetim temiz"));
    ase.frame_pixels = NULL;
    // 27.8e: projedeki sayfali animasyon kare kare denetlenir; animatorde bulguya tik onizlemeyi o kareye goturur.
    {
        Setup();
        Box(4, 0, 0, 2, 2, 0xFF336699); // yurume 2. kare: kopuk parca
        static u32 sheet[16 * 3 * 16 * 12];
        int sw = 16 * 3;
        for (int row = 0; row < 12; ++row) // satir 0-3 idle, 4-7 walk, 8-11 ozel klip (yurume kareleri: kopuk parca sayilmaz)
            for (int col = 0; col < 3; ++col) {
                int f = row < 4 ? col : 3 + col;
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) sheet[(size_t)(row * 16 + y) * sw + col * 16 + x] = frames[f][y * 16 + x];
            }
        wchar_t png[1300];
        swprintf_s(png, 1300, L"%ls\\kutu.png", folder);
        CHECK(AseSavePng(png, sheet, sw, 16 * 12) && EdImportImage(png, "kutu") >= 0);
        int anim = EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kutu", "animations/kutu.animag",
                                     "MAG_ANIM 1\nsheet @image.kutu 16 16\nclip idle 0 0 3 6 loop\nclip walk 4 0 3 8 loop\nclip otur 8 0 3 6 loop\n", NULL);
        CHECK(anim >= 0);
        CHECK(EdAnimCheck(anim) == 4 && ed_check[0].clip == MAG_ANIM_WALK && ed_check[0].dir == 0 && ed_check[0].frame == 1 &&
              strstr(ed_check[0].text, "walk aşağı 2. kare: kopuk parça"));
        CHECK(EdCheckHas(anim, MAG_ANIM_WALK, 2, 1) && !EdCheckHas(anim, MAG_ANIM_WALK, 2, 0) && !EdCheckHas(anim, MAG_ANIM_COUNT, 0, 1));
        // Animator (basit akis): klip secicide ozel klip, denetim satiri tiklaninca onizleme yurume / sag / 2. karede durur.
        static u32 px[1400 * 900];
        GameOffscreenBuffer target = {px, 1400, 900, 1400 * 4};
        ShInput none = {0};
        none.mx = none.my = -1;
        sh.screen = SH_ROLE;
        sh.role = SH_ROLE_ANIMATION;
        sh.preview = SH_PREVIEW_RIGHT;
        sh.selected_asset = anim;
        ShFrame(&target, &none, 1.0f);
        an.advanced = false;
        an.step = 0;
        an.anim = anim;
        ShFrame(&target, &none, 1.0f);
        ShFrame(&target, &none, 1.0f);
        CHECK(shu.overflow == 0);
        ShRect row = ShFieldRect(ShId("an.check", 2));
        CHECK(row.w > 0);
        ShInput in = none;
        in.inside = true;
        in.mx = row.x + row.w * 0.5f, in.my = row.y + row.h * 0.5f;
        ShFrame(&target, &in, 1.0f);
        in.pressed = in.down = true;
        ShFrame(&target, &in, 1.0f);
        in.pressed = in.down = false;
        in.released = true;
        ShFrame(&target, &in, 1.0f);
        CHECK(an.sheet_clip == MAG_ANIM_WALK && an.paused && an.dir == ed_check[2].dir && an.ms > 0);
        an.sheet_clip = MAG_ANIM_COUNT; // ozel klip onizlenir
        ShFrame(&target, &none, 1.0f);
        CHECK(shu.overflow == 0);
        sh.screen = SH_START;
        ShFrame(&target, &none, 1.0f);
    }
    printf("PASS: %d checks; frame animation check: base drift, detached part (not single-pixel dirt), semi-transparent pixels "
           "(allowed in painted art), colours outside the project palette, report appended to the import message; project sheet "
           "checked frame by frame (custom clips skip the detached-part rule), animator lists findings and jumps the preview to the "
           "frame, custom clips preview.\n",
           checks);
    return 0;
}
