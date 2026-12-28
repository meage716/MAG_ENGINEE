// Takili parcalar (28.4): '.animag' 'wear' satirlari (resim, kare sayfasi, kosul, yon, arkada), oyundaki cizim; animatorde
// parca ekle, sahnede surukle, kodsuz kosul satirlari, sil, geri al; Aseprite'ta '+' ile baslayan katmanlar kendi sayfasina;
// kare islemleri parca sayfalarini da tasir; proje denetimi, yeniden adlandirma, paket; portrenin ustune binen katman.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError(),an.status);return 1;}}while(0)
enum { W = 16, H = 24, BODY = 0x808080, HAT = 0xE030D0, BAND = 0x30D0E0 };
static GameOffscreenBuffer target;
static ShInput none;
static char text[262144];
static MagAnimSet set;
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
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static ShRect Field(const char* key, int index) {
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    for (f32 y = 0; r.w <= 0 && y < 6000; y += 150) {
        AnHomeScroll = y;
        Frame(&none);
        r = ShFieldRect(ShId(key, index));
        if (AnHomeScroll < y - 1) break;
    }
    return r;
}
static bool Press(const char* key, int index) {
    ShRect r = Field(key, index);
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (!strcmp(shf.items[i], part)) {
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            for (int k = 0; r.w <= 0 && k < 400; ++k) { // uzun liste kayar
                ShRect box = ShFieldRect(ShId("sh.menu", shf.scroll));
                ShInput in = At(box.x + 5, box.y + 5);
                in.wheel = i < shf.scroll ? 1.0f : -1.0f;
                Frame(&in);
                Frame(&none);
                r = ShFieldRect(ShId("sh.menu", i));
            }
            if (r.w <= 0) return false;
            Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
            return true;
        }
    fprintf(stderr, "listede yok: %s (%d oge)\n", part, shf.count);
    return false;
}
static bool Pick(const char* key, int index, const char* item) {
    ShRect r = Field(key, index);
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.8f, r.y + r.h * 0.5f);
    return PickItem(item);
}
static bool Read(const char* file) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text));
}
static bool Has(const char* file, const char* part) { return Read(file) && strstr(text, part); }
static int Count(const GameOffscreenBuffer* b, u32 color) {
    int n = 0;
    for (int i = 0; i < b->width * b->height; ++i) n += (((const u32*)b->memory)[i] & 0xFFFFFF) == color;
    return n;
}
static bool Draw(void) { return Engine_Step(NULL) && Engine_Draw(&sh_pv.frame); }
static int Seen(u32 color) { return Count(&sh_pv.frame, color); }
static bool Parse(const char* row) {
    static char copy[2000], sheet[256];
    snprintf(copy, sizeof(copy), "MAG_ANIM 1\nsheet a.png 16 24\nclip idle 0 0 2 4 loop\npoint hand idle left 0 4 5\n%s\n", row);
    return MagParseAnim(copy, &set, sheet);
}
static bool Fits(void) {
    if (shu.overflow) fprintf(stderr, "tasan: %s\n", shu.overflow_text);
    return shu.overflow == 0;
}
static bool Shot(const wchar_t* path) {
    u32* m = target.memory;
    for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
    return AseSavePng(path, m, target.width, target.height);
}
static bool Fill(const wchar_t* folder, const char* name, int w, int h, u32 color) { // tek renk gorsel
    static u32 px[512 * 512];
    wchar_t file[1300];
    for (int i = 0; i < w * h; ++i) px[i] = 0xFF000000u | color;
    swprintf_s(file, 1300, L"%ls\\%hs.png", folder, name);
    return AseSavePng(file, px, w, h) && EdImportImage(file, name) >= 0;
}
// Animasyon sayfasinin (ya da parca sayfasinin) klip karesindeki pikseli.
static u32 Cell(const char* image, int clip, int dir, int frame, int x, int y) {
    const MagImage* m = MagImageAt(MagLoadImage(image));
    const MagAnimClip* k = EdCheckClip(&an.set, clip);
    if (!m) return 1;
    return m->pixels[(size_t)((MagClipRow(&an.set, k, dir)) * an.set.height + y) * m->width + (k->column + frame) * an.set.width + x];
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], file[1300], here[1024];
    CHECK(GetTempPathW(1024, base) > 0 && GetCurrentDirectoryW(1024, here) > 0);
    swprintf_s(root, 1100, L"%lsmag-parca-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));

    // --- Kayit.
    CHECK(Parse("wear @image.sapka") && set.wear_count == 1 && set.wear[0].at == MAG_WEAR_CENTER && set.wear[0].dir == -1 && !set.wear[0].sheet);
    CHECK(Parse("wear @image.sapka at hand x -3 y 4 dir left behind when HEALTH<30&!GAME.gece"));
    CHECK(set.wear[0].at == MAG_POINT_HAND && set.wear[0].x == -3 && set.wear[0].y == 4 && set.wear[0].dir == 1 && set.wear[0].behind);
    CHECK(!strcmp(set.wear[0].when, "HEALTH<30&!GAME.gece"));
    CHECK(Parse("wear @image.kolye sheet when SAVES") && set.wear[0].sheet);
    const char* bad[] = {"wear", "wear sapka.png", "wear @image.a at head", "wear @image.a x", "wear @image.a x 9999", "wear @image.a dir up2",
                         "wear @image.a when", "wear @image.a when HEALTH<", "wear @image.a loud"};
    for (int i = 0; i < 9; ++i) CHECK(!Parse(bad[i]));
    {
        char many[900] = "";
        for (int i = 0; i < 17; ++i) strcat_s(many, sizeof(many), "wear @image.a\n");
        CHECK(!Parse(many));
    }

    // --- Oyunda: tek yonlu 16x24 oyuncu; sapka 6x4, arkada bant.
    CHECK(Fill(root, "govde", W, H, BODY) && Fill(root, "sapka", 6, 4, HAT) && Fill(root, "bant", 20, 2, BAND));
    CHECK(EdAddGameName("yara", true) && EdAddGameName("gun", false));
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kisi", "animations/kisi.animag",
                            "MAG_ANIM 1\nsheet @image.govde 16 24\ndirections 1\nnative\nclip idle 0 0 1 4 loop\nclip walk 0 0 1 4 loop\n", NULL) >= 0);
    CHECK(EdSetSettingKey("player_animation", "@anim.kisi"));
    #define KISI EdFindAsset("@anim.kisi")
    static MagAnimWear list[MAG_WEAR_MAX];
    list[0] = (MagAnimWear){.picture = "@image.sapka", .image = -1, .y = -10, .at = MAG_WEAR_CENTER, .dir = -1, .when = "GAME.yara"};
    list[1] = (MagAnimWear){.picture = "@image.bant", .image = -1, .y = 2, .at = MAG_WEAR_CENTER, .dir = -1, .behind = true};
    CHECK(EdAnimWearWrite(KISI, list, 2) && Has("animations/kisi.animag", "wear @image.sapka y -10 when GAME.yara\nwear @image.bant y 2 behind"));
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
    ShPvStart();
    CHECK(sh_pv.running && !sh_pv.failed && Draw());
    const int unit = Seen(BAND) / 8; // bandin iki yandan gorunen 2x2 parcasi: 8 piksel
    const int body = Seen(BODY);
    CHECK(unit >= 1 && Seen(BAND) == unit * 8 && Seen(HAT) == 0 && body == W * H * unit); // bant arkada: govde tam
    CHECK(Set(GAME, MagGameValueId("yara"), 1) && Draw() && Seen(HAT) == 6 * 4 * unit); // kosul tutunca
    CHECK(Seen(BODY) < body && Set(GAME, MagGameValueId("yara"), 0) && Draw() && Seen(HAT) == 0 && Seen(BODY) == body);
    CHECK(Set(GAME, MagGameValueId("yara"), 1) && Draw());
    if (MagGpuInit(NULL, sh_pv.frame.width, sh_pv.frame.height, true) && MagGpuActive()) { // ekran karti ayni kareyi verir
        u32* gpu = malloc((size_t)sh_pv.frame.width * sh_pv.frame.height * 4);
        CHECK(gpu && MagGpuDraw() && MagGpuReadback(gpu));
        int n = 0;
        for (int i = 0; i < sh_pv.frame.width * sh_pv.frame.height; ++i) n += (gpu[i] & 0xFFFFFF) == HAT;
        CHECK(n == 6 * 4 * unit);
        free(gpu);
        MagGpuShutdown();
    }
    ShPvStop();
    Frame(&none);

    // --- Animator: ekle, surukle, kosul, yon, arkada, sil, geri al.
    CHECK(EdAnimWearWrite(KISI, NULL, 0) && !Has("animations/kisi.animag", "wear"));
    sh.role = SH_ROLE_ANIMATION, sh.preview = SH_PREVIEW_WINDOW, sh.selected_asset = KISI;
    an.frozen = an.paused = true;
    Frame(&none), Frame(&none);
    CHECK(an.anim == KISI && an.set_ok && an.set.wear_count == 0);
    CHECK(Pick("an.wearadd", 0, "@image.sapka") && an.set.wear_count == 1 && an.set.wear[0].at == MAG_WEAR_CENTER && an_wear_sel == 0 && Fits());
    {
        ShRect r = an.preview_rect;
        f32 scale = fminf(r.w * 0.7f / W, r.h * 0.72f / H) * (f32)an.zoom / 100.0f;
        f32 cx = r.x + r.w * 0.5f + an.pan_x, cy = r.y + r.h * 0.86f + an.pan_y - H * 0.5f * scale;
        CHECK(Count(&an.view, HAT) > (int)(20 * scale * scale)); // sahnede
        Drag(cx, cy, cx + 2.2f * scale, cy - 9.9f * scale);
        CHECK(an.set.wear[0].x == 2 && an.set.wear[0].y == -10 && Has("animations/kisi.animag", "wear @image.sapka x 2 y -10"));
        EdJournalBreak();
        CHECK(EdUndoAll(false) && !Has("animations/kisi.animag", "y -10") && EdUndoAll(true) && Has("animations/kisi.animag", "x 2 y -10"));
        Frame(&none);
    }
    CHECK(Pick("an.wearwhen", 0, "Olay: yara") && !strcmp(an.set.wear[0].when, "GAME.yara"));
    CHECK(Pick("an.wearwhen", 4, "yoksa / kapalıysa") && !strcmp(an.set.wear[0].when, "!GAME.yara"));
    CHECK(Press("an.wearwhen", 255) && Pick("an.wearwhen", 16, "Can (yüzde)") && !strcmp(an.set.wear[0].when, "!GAME.yara&HEALTH.percent<=30") && Fits());
    CHECK(Pick("an.wearwhen", 20, "en az") && !strcmp(an.set.wear[0].when, "!GAME.yara&HEALTH.percent>=30"));
    CHECK(Shot(L"build\\wear-panel.png"));
    CHECK(Pick("an.wearwhen", 0, "(koşul yok)") && !strcmp(an.set.wear[0].when, "HEALTH.percent>=30"));
    CHECK(Pick("an.wearwhen", 0, "Sayı: gun") && !strcmp(an.set.wear[0].when, "GAME.gun>=30") && Has("animations/kisi.animag", "when GAME.gun>=30"));
    CHECK(Press("an.wearback", 0) && an.set.wear[0].behind && Press("an.wearback", 0) && !an.set.wear[0].behind);
    CHECK(Pick("an.wearat", 0, "Elinde") && an.set.wear[0].at == MAG_POINT_HAND && Count(&an.view, HAT) == 0 && Fits()); // el noktasi yok
    CHECK(Pick("an.wearat", 0, "Yere bastığı nokta") && an.set.wear[0].at == MAG_POINT_PIVOT);
    CHECK(Press("an.weareye", 0) && an_wear_off[0] && Count(&an.view, HAT) == 0 && Press("an.weareye", 0) && !an_wear_off[0]);
    CHECK(Pick("an.wearadd", 0, "@image.bant") && an.set.wear_count == 2 && an_wear_sel == 1 && Fits());
    CHECK(Press("an.weardel", 1) && an.set.wear_count == 1 && !strcmp(an.set.wear[0].picture, "@image.sapka"));

    // --- Kosul metni: ayristir, birlestir, sigmayan.
    {
        const char* conds[] = {"SAVES", "!GAME.yara", "GAME.gun>=2&!GAME.yara&ITEM.item.x", "HEALTH<30", "STAT.x.max!=4", "COUNT.deaths>3&BOSS.phase=2"};
        ShCondPart part[SH_COND_MAX];
        char out[64];
        for (int i = 0; i < 6; ++i) CHECK(ShCondJoin(part, ShCondSplit(conds[i], part, SH_COND_MAX), out, sizeof(out)) && !strcmp(out, conds[i]));
        CHECK(!ShCondJoin(part, ShCondSplit("GAME.abcdefghijklmnopqrstuvwxyz&GAME.abcdefghijklmnopqrstuvwxyz1", part, 4), out, 40));
    }

    // --- Proje denetimi: olmayan olay ve gorsel.
    {
        static MagProjectReport report;
        FILE* sink = NULL;
        CHECK(!tmpfile_s(&sink) && sink);
        MagCheckProject(&report, sink);
        const int errors = report.errors;
        CHECK(EdAnimRecord(KISI, "wear", "wear @image.sapka when GAME.yok1"));
        MagCheckProject(&report, sink);
        CHECK(report.errors == errors + 1);
        CHECK(EdAnimRecord(KISI, "wear", "wear @image.sapka when GAME.yara"));
        MagCheckProject(&report, sink);
        CHECK(report.errors == errors);
        fclose(sink);
    }

    // --- Aseprite: '+' katmanlari.
    swprintf_s(file, 1300, L"%ls\\tests\\fixtures\\wear_char.aseprite", here);
    int kate = EdImportAseprite(file, "kate");
    CHECK(kate >= 0 && strstr(ase_report, "3 takılı parça"));
    CHECK(EdFindAsset("@image.kate_kolye") >= 0 && EdFindAsset("@image.kate_yara") >= 0 && EdFindAsset("@image.kate_pelerin") >= 0);
    CHECK(Has("animations/kate.animag", "wear @image.kate_kolye sheet") && Has("animations/kate.animag", "wear @image.kate_yara sheet") &&
          Has("animations/kate.animag", "wear @image.kate_pelerin sheet"));
    sh.selected_asset = EdFindAsset("@anim.kate");
    Frame(&none), Frame(&none);
    CHECK(an.anim == EdFindAsset("@anim.kate") && an.set_ok && an.set.wear_count == 3 && an.set.width == 32);
    AnSelectClip(MAG_ANIM_WALK);
    Frame(&none);
    CHECK(Cell("@image.kate", MAG_ANIM_WALK, 0, 1, 16, 14) >> 24 && (Cell("@image.kate", MAG_ANIM_WALK, 0, 1, 16, 14) & 0xFF0000) != 0xC80000); // govdede parca yok
    CHECK(Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 0, 15, 14) == 0xFFC82828 && Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 1, 15, 14) == 0 &&
          Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 1, 17, 14) == 0xFFC82828);
    CHECK(Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 0, 10, 30) == 0 && Cell("@image.kate_yara", MAG_ANIM_WALK, 3, 1, 11, 21) == 0xFF28C828); // gizli katman da
    CHECK(Cell("@image.kate_pelerin", MAG_ANIM_IDLE, 2, 0, 24, 18) == 0xFF2828C8 && Cell("@image.kate_pelerin", MAG_ANIM_IDLE, 2, 0, 15, 14) == 0);
    // Kare islemi: cogaltilan karenin parcasi da cogalir; geri al ikisini de geri getirir.
    EdJournalBreak();
    CHECK(EdFramesDuplicate(an.anim, "walk", 1, 1));
    Frame(&none);
    CHECK(an.set.clips[MAG_ANIM_WALK].count == 3 && Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 2, 17, 14) == 0xFFC82828 &&
          Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 0, 15, 14) == 0xFFC82828);
    {
        const MagImage *a = MagImageAt(MagLoadImage("@image.kate")), *b = MagImageAt(MagLoadImage("@image.kate_kolye"));
        CHECK(a && b && a->width == b->width && a->height == b->height);
    }
    CHECK(EdFramesMove(an.anim, "walk", 0, 1, 3)); // ilk kare sona
    Frame(&none);
    CHECK(Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 2, 15, 14) == 0xFFC82828 && Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 0, 15, 14) == 0);
    CHECK(EdFramesCopy(an.anim, "walk", 2, 1) && EdFramesPaste(an.anim, "walk", 0));
    Frame(&none);
    CHECK(an.set.clips[MAG_ANIM_WALK].count == 4 && Cell("@image.kate_kolye", MAG_ANIM_WALK, 0, 0, 15, 14) == 0xFFC82828);
    // Yeniden al: renk degisir, elle duzenlenen kareler ve secilen kosul kalir.
    an_wear_sel = 0, an_wear_anim = an.anim;
    CHECK(Pick("an.wearwhen", 0, "Olay: yara") && Has("animations/kate.animag", "wear @image.kate_kolye sheet when GAME.yara"));
    swprintf_s(file, 1300, L"%ls\\tests\\fixtures\\wear_char_v2.aseprite", here);
    CHECK(EdReimportAseprite(an.anim, file) && strstr(ase_report, "3 takılı parça"));
    Frame(&none);
    CHECK(Has("animations/kate.animag", "wear @image.kate_kolye sheet when GAME.yara") && an.set.wear_count == 3);
    {
        const MagImage* b = MagImageAt(MagLoadImage("@image.kate_kolye"));
        int yellow = 0, red = 0;
        for (int i = 0; b && i < b->width * b->height; ++i) yellow += b->pixels[i] == 0xFFDCC828, red += b->pixels[i] == 0xFFC82828;
        CHECK(yellow >= 12 * 4 && (red == 0 || an.set.clips[MAG_ANIM_WALK].count == 4));
        const MagImage* a = MagImageAt(MagLoadImage("@image.kate"));
        CHECK(a && b && a->width == b->width && a->height == b->height);
    }
    CHECK(Shot(L"build\\wear-kate.png") && Fits());

    // --- Esya kosulu: ad degisince izler, kullanilan esya silinmez, paket olayi ve esyayi da tasir.
    CHECK(EdCreateNamed(MAG_CONTENT_ITEM, "kolye") >= 0 && EdAnimRecord(EdFindAsset("@anim.kisi"), "wear", "wear @image.sapka when ITEM.item.kolye&GAME.yara"));
    CHECK(EdRenameAsset(EdFindAsset("@item.kolye"), "madalyon") && Has("animations/kisi.animag", "when ITEM.item.madalyon&GAME.yara"));
    CHECK(EdScanUses(EdFindAsset("@item.madalyon")) >= 1 && ed_use_blocking >= 1 && !EdDeleteAsset(EdFindAsset("@item.madalyon")));
    {
        int pick = EdFindAsset("@anim.kisi");
        wchar_t pack[1300];
        char report[200];
        swprintf_s(pack, 1300, L"%ls\\kisi.magpaket", root);
        CHECK(EdPackExport(&pick, 1, pack) >= 4); // animasyon, govde, sapka, esya
        swprintf_s(project, 1200, L"%ls\\ikinci", root);
        CHECK(EdNewProject(project, false));
        swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
        CHECK(EdOpenProject(manifest) && EdCreateNamed(MAG_CONTENT_ITEM, "madalyon") >= 0); // ayni adda baska esya
        CHECK(EdPackImport(pack, report, sizeof(report)) >= 4 && EdFindAsset("@item.madalyon_2") >= 0);
        CHECK(Has("animations/kisi.animag", "when ITEM.item.madalyon_2&GAME.yara") && EdRead(ed_manifest_path, text, sizeof(text)) && strstr(text, "flag yara") && !strstr(text, "value gun"));
        static MagProjectReport check;
        FILE* sink = NULL;
        CHECK(!tmpfile_s(&sink) && sink);
        MagCheckProject(&check, sink);
        CHECK(check.errors == 0);
        fclose(sink);
    }

    // --- Portrenin ustune binen katman.
    {
        static MnCharacter who;
        char row[300] = "MAG_CHARACTER 1\nname|Kate\nportrait|normal|@image.yuz\noverlay|@image.damar|flag|yara|eq|1\n", copy[300];
        CHECK(Fill(root, "yuz", 40, 40, 0xC0A080) && Fill(root, "damar", 40, 40, 0x602080));
        strcpy_s(copy, sizeof(copy), row);
        CHECK(MnParseCharacter(copy, &who) && who.overlays == 1);
        strcpy_s(copy, sizeof(copy), "MAG_CHARACTER 1\nname|Kate\noverlay|damar.png|flag|yara|eq|1\n");
        CHECK(!MnParseCharacter(copy, &who));
        strcpy_s(copy, sizeof(copy), row);
        CHECK(MnParseCharacter(copy, &who));
        GameOffscreenBuffer* old = mag_buffer;
        mag_buffer = &target;
        MagImageTarget(&target);
        memset(target.memory, 0, (size_t)target.width * target.height * 4);
        mag_talk_look.big = false;
        who.overlay[0].rule.id = MagGameValueId("yara");
        MagPresentDrawPortrait(&who, 0, false, 100, 100);
        CHECK(Count(&target, 0xC0A080) == 96 * 96 && Count(&target, 0x602080) == 0);
        CHECK(Set(GAME, MagGameValueId("yara"), 1));
        MagPresentDrawPortrait(&who, 0, false, 100, 100);
        CHECK(Count(&target, 0x602080) == 96 * 96);
        mag_buffer = old;
        MagImageTarget(old);
        int c = EdCreateNamed(MAG_CONTENT_CHARACTER, "kate");
        CHECK(c >= 0);
        EdAlias over[MN_OVERLAYS + 1];
        memset(over, 0, sizeof(over));
        strcpy_s(over[0].name, sizeof(over[0].name), "@image.damar");
        strcpy_s(over[0].rule.kind, sizeof(over[0].rule.kind), "flag"), strcpy_s(over[0].rule.id, sizeof(over[0].rule.id), "yara");
        strcpy_s(over[0].rule.op, sizeof(over[0].rule.op), "eq"), strcpy_s(over[0].rule.value, sizeof(over[0].rule.value), "1");
        CHECK(EdCharacterSetAliases(c, "overlay", over, 1) && EdCharacterAliases(c, "overlay", over) == 1 && !strcmp(over[0].name, "@image.damar"));
        CHECK(EdCharacterAliases(c, "name_if", over) == 0);
    }
    fprintf(stderr, "wear_tests: PASS (%d checks)\n", checks);
    return 0;
}
