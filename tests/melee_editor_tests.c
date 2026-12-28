// dovusun editor tarafi. Aseprite'in yanindaki <ad>_baglari.json: her bag (klip_yon) icin efekt Aseprite'i
// okunur, kareleri kirpilip efekt sayfasina (sprites/<ad>_fx.png, image.<ad>_fx) dizilir, 'fx' kayitlari karakter karesine
// gore yer (el capasi + hucredeki yer + kirpma - efekt kokeni), govdenin arkasi/onu ile yazilir; vurus karesi verilen
// klipler 'combo' olur; olmayan efekt dosyasi ve eslesmeyen bag uyari; yeniden iceri almada elle degistirilen dizi kalir.
// Animatorun Dovus bolumu: klibi diziye ekle/cikar, sira, alanlar, atilma secimi ve degerleri, hasar sonrasi dokunulmazlik.
// Fikstür: tools/make_aseprite_multi.py (fx_char*).
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x)                                                                                                              \
    do {                                                                                                                      \
        ++checks;                                                                                                             \
        if (!(x)) {                                                                                                           \
            fprintf(stderr, "FAIL %d: %s / %s / %s / %s / %s\n", __LINE__, #x, ed.error, MagAnimationError(), ase_report, an.status); \
            return 1;                                                                                                         \
        }                                                                                                                     \
    } while (0)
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
static void Bottom(void) { // ozellik paneli en alta (Dovus bolumu)
    AnHomeScroll = 100000;
    Frame(&none);
    Frame(&none);
}
static bool Press(uint64_t id) {
    ShRect r = {0};
    for (f32 y = 100000; r.w <= 0 && y >= 0; y = AnHomeScroll - 150) { // panel uzun: alttan yukari kaydirarak bul
        AnHomeScroll = y;
        Frame(&none);
        Frame(&none);
        r = ShFieldRect(id);
    }
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (strstr(shf.items[i], part)) {
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
            return true;
        }
    return false;
}
static bool Read(int asset) {
    wchar_t path[1024];
    return asset >= 0 && MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, sizeof(text));
}
static const MagAnimFx* FindFx(const MagAnimSet* set, int clip, int dir, int frame) {
    for (int i = 0; i < set->fx_count; ++i)
        if (set->fx[i].clip == clip && set->fx[i].direction == dir && set->fx[i].frame == frame) return &set->fx[i];
    return NULL;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], source[1024];
    CHECK(GetTempPathW(1024, base) > 0);
    CHECK(GetFullPathNameW(L"tests\\fixtures\\fx_char.aseprite", 1024, source, NULL));
    swprintf_s(root, 1100, L"%lsmag-meleeed-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, root);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));

    // 1) Tek dosya + baglar: sigdirilmis yol, efektler ve dizi.
    int anim = EdImportAseprite(source, "fx");
    CHECK(anim >= 0 && strstr(ase_report, "Dövüş: 4 efekt karesi, 2 vuruşluk dizi"));
    CHECK(strstr(ase_report, "1 efekt dosyası yok") && strstr(ase_report, "1 bağ eşleşen klip/yön bulamadı"));
    CHECK(EdFindAsset("@image.fx_fx") >= 0 && ed.project.entries[EdFindAsset("@image.fx_fx")].type == MAG_CONTENT_IMAGE);
    CHECK(Read(anim) && strstr(text, "\nfx_sheet @image.fx_fx\n") && strstr(text, "\ncombo vur1 auto hit=1\n") && strstr(text, "\ncombo vur2 hit=0\n"));
    CHECK(strstr(text, "\ncombo vur1") < strstr(text, "\ncombo vur2") && !strstr(text, "angle=120"));
    {
        static MagAnimSet set;
        static char copy[EX_BYTES];
        char sheet[256];
        strcpy_s(copy, sizeof(copy), text);
        CHECK(MagParseAnim(copy, &set, sheet) && set.fx_count == 4 && set.combo_count == 2);
        int vur1 = MAG_ANIM_COUNT;
        while (vur1 < MAG_ANIM_COUNT + set.custom_count && strcmp(set.custom_names[vur1 - MAG_ANIM_COUNT], "vur1")) ++vur1;
        CHECK(vur1 < MAG_ANIM_COUNT + set.custom_count && set.combo[0].clip == vur1 && set.combo[0].hit == 1);
        const MagAnimFx* a = FindFx(&set, vur1, 2, 1); // sag, 2. kare: efektin ilk karesi (4x3)
        const MagAnimFx* b = FindFx(&set, vur1, 2, 2); // sag, 3. kare: efektin ikinci karesi (6x2)
        const MagAnimFx* c = FindFx(&set, vur1, 1, 1); // sol: arkada
        CHECK(a && a->w == 4 && a->h == 3 && a->ox == 12 + 30 - 32 && a->oy == 22 + 31 - 32 && !a->behind);
        CHECK(b && b->w == 6 && b->h == 2 && b->ox == 14 + 34 - 32 && b->oy == 24 + 30 - 32);
        CHECK(c && c->behind && !FindFx(&set, vur1, 2, 0) && !FindFx(&set, vur1, 0, 1));
        CHECK(a->sx + a->w <= ase_fx_w && a->sy + a->h <= ase_fx_h);
        u32 red = ase_fx_sheet[(size_t)a->sy * ase_fx_w + a->sx], green = ase_fx_sheet[(size_t)b->sy * ase_fx_w + b->sx];
        CHECK(red == 0xFFE62828u && green == 0xFF28E628u);
    }
    // Motor animasyonu yukler (efekt sayfasi projede).
    {
        char ref[64];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[anim].id);
        CHECK(EdSetSettingKey("player_animation", ref));
    }

    // 2) Yeniden iceri alma: elle degistirilen dizi kalir, efektler yeniden yazilir.
    {
        char* line = strstr(text, "\ncombo vur1 auto hit=1\n");
        CHECK(line);
        static char edited[EX_BYTES];
        size_t head = (size_t)(line - text);
        snprintf(edited, sizeof(edited), "%.*s\ncombo vur1 auto hit=1 damage=200\n%s", (int)head, text, line + strlen("\ncombo vur1 auto hit=1\n"));
        wchar_t path[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) && EdWriteText(path, edited));
    }
    CHECK(EdReimportAseprite(anim, NULL));
    anim = EdFindAsset("@anim.fx");
    CHECK(Read(anim) && strstr(text, "\ncombo vur1 auto hit=1 damage=200\n") && strstr(text, "\ncombo vur2 hit=0\n") && strstr(text, "\nfx vur1 right 1 "));

    // 3) Animatorun Dovus bolumu.
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4, target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_ANIMATION;
    sh.preview = SH_PREVIEW_RIGHT;
    an.frozen = true;
    sh.selected_asset = anim;
    Frame(&none);
    Frame(&none);
    CHECK(an.anim == anim && an.set_ok && an.set.fx_count == 4);
    int vur2 = MAG_ANIM_COUNT;
    while (vur2 < MAG_ANIM_COUNT + an.set.custom_count && strcmp(an.set.custom_names[vur2 - MAG_ANIM_COUNT], "vur2")) ++vur2;
    CHECK(vur2 < MAG_ANIM_COUNT + an.set.custom_count);
    an.sheet_clip = vur2, an.sheet_clip_anim = anim;
    Frame(&none);
    CHECK(Press(ShId("an.combo", 0)));
    CHECK(Read(anim) && !strstr(text, "combo vur2") && an.set.combo_count == 1);
    CHECK(Press(ShId("an.combo", 0)));
    CHECK(Read(anim) && strstr(text, "\ncombo vur2 angle=60 reach=112 damage=100 hit=0 active=2 window=600\n"));
    CHECK(Press(ShId("an.cfield", 0) + 2)); // aci +5
    CHECK(Read(anim) && strstr(text, "\ncombo vur2 angle=65 "));
    CHECK(Press(ShId("an.cup", 0))); // vur2 one
    CHECK(Read(anim) && strstr(text, "\ncombo vur2 ") < strstr(text, "\ncombo vur1 ") && strstr(text, "\ncombo vur1 auto angle=60 damage=200 hit=1"));
    CHECK(an.set.combo_count == 2 && an.set.combo[0].clip == vur2);
    CHECK(Press(ShId("an.dash", 0)) && PickItem("vur1"));
    Frame(&none);
    CHECK(Read(anim) && strstr(text, "\ndash vur1 distance=160 time=180 guard=220 cooldown=400\n"));
    CHECK(Press(ShId("an.dfield", 3) + 2)); // bekleme +50
    CHECK(Read(anim) && strstr(text, "cooldown=450"));
    CHECK(Press(ShId("an.dash", 0)) && PickItem("Eski"));
    Frame(&none);
    CHECK(Read(anim) && !strstr(text, "\ndash "));
    CHECK(Press(ShId("an.hurtguard", 0) + 2));
    {
        char v[16];
        CHECK(EdSettingValue("hurt_guard", v, sizeof(v)) && !strcmp(v, "550"));
    }
    CHECK(Press(ShId("an.hitfeel", 0)) && PickItem("Dengeli"));
    Frame(&none);
    {
        char v[16];
        CHECK(EdSettingValue("hit_feel", v, sizeof(v)) && !strcmp(v, "balanced"));
        CHECK(Press(ShId("an.hitcam", 0)) && EdSettingValue("hit_camera", v, sizeof(v)) && !strcmp(v, "false"));
        CHECK(Press(ShId("an.hitcam", 0)) && !(EdSettingValue("hit_camera", v, sizeof(v)) && v[0]));
    }
    { // yayin kenarini surukle: menzil (vur1 dizide, vurus karesinde)
        an.dir_view = 2, an.dir = 2, an.paused = true;
        MagAnimCombo small_reach = an.set.combo[0];
        small_reach.reach = 16; // kucuk fikstur karakterde yay sahneye sigsin
        CHECK(AnComboWrite(&small_reach));
        Frame(&none);
        Frame(&none);
        ShRect pr = an.preview_rect;
        int before = (int)MagComboReach(&an.set, &an.set.combo[0], 2, 1), other = (int)MagComboReach(&an.set, &an.set.combo[0], 1, 1);
        f32 edge_x = pr.x + pr.w * 0.5f + an_arc_radius, gy = pr.y + pr.h * 0.86f;
        ShInput d = At(edge_x, gy);
        Frame(&d);
        d.pressed = d.down = true;
        Frame(&d);
        d.pressed = false;
        d.mx += 40;
        Frame(&d);
        CHECK(an_arc_drag);
        d.down = false;
        d.released = true;
        Frame(&d);
        Frame(&none);
        CHECK(!an_arc_drag && (int)MagComboReach(&an.set, &an.set.combo[0], 2, 1) > before); // yalniz bakilan yon
        CHECK((int)MagComboReach(&an.set, &an.set.combo[0], 1, 1) == other && an.set.combo[0].dir_reach[2] > 16 && !an.set.combo[0].dir_reach[1]);
    }
    { // cizimden kendisi ayarla: vur1'in efekti var; kapaninca olculen degerler elle yazilir, acinca silinir
        int vur1 = -1;
        for (int i = 0; i < an.set.combo_count; ++i)
            if (AnComboHasFx(an.set.combo[i].clip)) vur1 = i;
        CHECK(vur1 >= 0);
        an.sheet_clip = an.set.combo[vur1].clip, an.sheet_clip_anim = anim;
        Frame(&none);
        CHECK(an.set.combo[vur1].fit);
        int auto_right = (int)(MagComboReach(&an.set, &an.set.combo[vur1], 2, 1) + 0.5f), auto_hit = an.set.combo[vur1].hit;
        CHECK(Press(ShId("an.cauto", 0)) && !an.set.combo[vur1].fit);
        CHECK((int)(MagComboReach(&an.set, &an.set.combo[vur1], 2, 1) + 0.5f) == (auto_right < 8 ? 8 : auto_right) && an.set.combo[vur1].hit == auto_hit);
        CHECK(Read(anim) && strstr(text, "\ncombo vur1 angle=") && strstr(text, " right="));
        CHECK(Press(ShId("an.cauto", 0)) && an.set.combo[vur1].fit && !an.set.combo[vur1].dir_reach[2]);
        CHECK(Read(anim) && strstr(text, "\ncombo vur1 auto angle=") && !an.set.combo[vur1].dir_reach[1]);
        CHECK(Press(ShId("an.cdir", 0) + 2) && an.set.combo[vur1].fit && an.set.combo[vur1].dir_reach[2] > 0); // bu yon +8
        CHECK(Press(ShId("an.cdirreset", 0)) && !an.set.combo[vur1].dir_reach[2]);
        CHECK((int)(MagComboReach(&an.set, &an.set.combo[vur1], 2, 1) + 0.5f) == auto_right);
    }
    CHECK(Press(ShId("an.arcshow", 0)) && an_arc_hidden);
    CHECK(Press(ShId("an.arcshow", 0)) && !an_arc_hidden);
    CHECK(Press(ShId("an.fxshow", 0)) && an_fx_hidden);
    CHECK(Press(ShId("an.fxshow", 0)) && !an_fx_hidden);

    // 4) 23 Aralik: seviye ekraninin Kucult dugmesi efekt sayfasini kucultunce animator cokuyordu. Animasyon sayfasi artik
    // kucultulemez ve kirpilamaz; disaridan bozulursa animator ayakta kalir, Sorunlar soyler, geri alinca efektler doner.
    {
        int sheet = EdFindAsset("@image.fx_fx"), body = EdFindAsset("@image.fx");
        CHECK(sheet >= 0 && body >= 0 && EdImageSheetUser(sheet) == anim && EdImageSheetUser(body) == anim);
        CHECK(!EdImageFit(sheet, 4) && strstr(ed.error, "anim.fx") && !EdImageTrim(sheet) && !EdImageFit(body, 4) && !EdImageTrim(body));
        sh.role = SH_ROLE_LEVEL;
        lv.mode = LV_MODE_OBJECTS, lo.panel_tab = 1;
        sh.selected_asset = -1;
        for (int i = 0; i < ed.project.count && sh.selected_asset < 0; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_ROOM) sh.selected_asset = i;
        lo.img_sel = sheet + 1;
        for (int i = 0; i < 4; ++i) Frame(&none);
        CHECK(ShFieldRect(ShId("lo.imgsheet", 0)).w > 10 && ShFieldRect(ShId("lo.imgfit", 0)).w <= 0 && shu.overflow == 0);
        wchar_t png[1100];
        u32 dot = 0xFFFFFFFF;
        swprintf_s(png, 1100, L"%ls\\kucuk.png", root);
        CHECK(AseSavePng(png, &dot, 1, 1) && EdReimportImage(sheet, png));
        sh.role = SH_ROLE_ANIMATION;
        sh.selected_asset = anim;
        for (int i = 0; i < 4; ++i) Frame(&none);
        CHECK(an.set_ok && an_fx_broken && strstr(an.status, "Ctrl+Z"));
        static MagProjectReport report;
        FILE* sink = NULL;
        CHECK(!fopen_s(&sink, "NUL", "w") && sink);
        MagCheckProject(&report, sink);
        CHECK(report.errors == 1);
        mag_project = ed.project;
        CHECK(MagLoadAnim("@anim.fx") < 0 && strstr(MagAnimationError(), "fx rectangle outside"));
        EdJournalBreak();
        CHECK(EdUndoAll(false) > 0);
        for (int i = 0; i < 4; ++i) Frame(&none);
        CHECK(an.set_ok && !an_fx_broken && MagLoadAnim("@anim.fx") >= 0);
        MagCheckProject(&report, sink);
        fclose(sink);
        CHECK(report.errors == 0);
    }
    CHECK(shu.overflow == 0);
    printf("PASS: %d checks; bindings json -> trimmed effect sheet, fx records with anchor offsets and behind, combo from hit "
           "frames, missing effect and unmatched binding warned, reimport keeps edited combo, animator combat panel (combo on/off, "
           "fields, order, dash, hurt guard, hit feel and shake, hit arc (drag edge = reach of that direction), auto fit from the effect drawing, show effects), animation sheets cannot be shrunk and a broken effect sheet neither crashes nor passes the project check.\n",
           checks);
    return 0;
}
