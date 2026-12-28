// Normal haritali isik (Eksikler 19): project.mag `relief @image.x @image.y [guc]`. Isiga bakan yan aydinlanir, oteki yan
// koyulasir; aynali ve donmus cizimde egim de doner; kabartisiz gorsel eskisiyle birebir ayni; ondeki duz nesne kabartiyi
// orter; yazilim cizicisi ve D3D11 ayni kareyi verir; editorde cizimden uretme, guc, bagi kaldirma, yeniden iceri alma, paket.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),Error());return 1;}}while(0)
#include "click_driver.h"
static u32 soft[1280 * 720], before[1280 * 720], gpu[1280 * 720];
static GameOffscreenBuffer buffer = {soft, 1280, 720, 1280 * 4};
static double Compare(const u32* a, const u32* b, int* worst) {
    int bad = 0;
    *worst = 0;
    for (int i = 0; i < 1280 * 720; ++i) {
        int m = 0;
        for (int s = 0; s < 24; s += 8) m = max(m, abs((int)((a[i] >> s) & 255) - (int)((b[i] >> s) & 255)));
        *worst = max(*worst, m);
        bad += m > 8;
    }
    return (double)bad / (1280.0 * 720.0);
}
static int Bright(f32 x, f32 y) { // dunya noktasinin parlakligi
    const int sx = (int)((x - MagRenderCameraX()) * MagCameraZoom()), sy = (int)((y - MagRenderCameraY()) * MagCameraZoom());
    return sx < 0 || sy < 0 || sx >= 1280 || sy >= 720 ? -999 : (int)(soft[sy * 1280 + sx] >> 8 & 255);
}
static bool SaveShot(const wchar_t* path, const u32* px) {
    static u32 copy[1280 * 720];
    for (int i = 0; i < 1280 * 720; ++i) copy[i] = px[i] | 0xFF000000u;
    return AseSavePng(path, copy, 1280, 720);
}
static bool GoRoom(const char* id) {
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(id, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Engine_Step(NULL)) return false;
    for (int i = 0; i < 4; ++i)
        if (!Engine_Step(NULL)) return false;
    return !MagRoomError()[0];
}
static bool Lamp(int id, f32 x, f32 y) { return Set(id, Y, 60) && Set(id, X, x) && Set(id, Y, y) && Engine_Step(NULL) && Engine_Draw(&buffer); }
static const char* room_text = "MAG_LAYOUT 1\nroom 1280 720 C8C8C8 60 60\nprop yamac 300 300 96 48 FFFFFF\nsprite yamac @image.yamac\n"
                               "prop ayna 600 300 96 48 FFFFFF\nsprite ayna @image.yamac\nset ayna flip 1\n"
                               "prop donuk 900 300 96 48 FFFFFF\nsprite donuk @image.yamac\nset donuk rotation 90\n"
                               "prop top 600 560 96 48 FFFFFF\nsprite top @image.top\nprop fener 100 100 16 16 FFE0A0\n"
                               "darkness 90\nlight fener 1200 FFFFFF\n";
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-relief-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(folder, 1100, L"%lsmag-relief-%lu\\oyun", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    static u32 flat[48 * 48], slope[48 * 48], ball[48 * 48];
    for (int y = 0; y < 48; ++y)
        for (int x = 0; x < 48; ++x) {
            flat[y * 48 + x] = 0xFFA0A0A0u;
            slope[y * 48 + x] = 0xFFDA80DAu; // butun yuzey saga bakar (nx 0.71, ny 0, nz 0.71)
            ball[y * 48 + x] = (x - 24) * (x - 24) + (y - 24) * (y - 24) <= 22 * 22 ? 0xFFA0A0A0u : 0;
        }
    swprintf_s(png, 1200, L"%ls\\yamac.png", folder);
    CHECK(AseSavePng(png, flat, 48, 48) && EdImportImage(png, "yamac") >= 0);
    swprintf_s(png, 1200, L"%ls\\yamac_normal.png", folder);
    CHECK(AseSavePng(png, slope, 48, 48) && EdImportImage(png, "yamac_normal") >= 0);
    swprintf_s(png, 1200, L"%ls\\top.png", folder);
    CHECK(AseSavePng(png, ball, 48, 48) && EdImportImage(png, "top") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.gece", "rooms/gece.mag", room_text, NULL) >= 0);
    // 1) Dosya kurali: guc siniri, bir gorsele bir kabarti, ayni boy, kayitli gorsel.
    const int yamac = EdFindAsset("@image.yamac"), normal = EdFindAsset("@image.yamac_normal");
    CHECK(yamac >= 0 && normal >= 0 && !EdSetManifestLine("relief", "@image.yamac", NULL, "relief @image.yamac @image.yamac_normal 5"));
    CHECK(!EdSetManifestLine("relief", "@image.yamac", NULL, "relief @image.yamac @image.yok"));
    CHECK(!EdSetManifestLine("relief", "@image.yamac", NULL, "relief @image.yamac @image.yamac"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.gece")) && EdPlay(1280, 720) && GoRoom("@room.gece"));
    int lamp = Find("fener");
    CHECK(lamp >= 0 && Lamp(lamp, 520, 300) && MagReliefBuild(mag_frame.count, 1280, 720) == NULL); // baglanti yok: tampon kurulmaz
    memcpy(before, soft, sizeof(before));
    EdStop();
    CHECK(EdReliefLink(EdFindAsset("@image.yamac"), EdFindAsset("@image.yamac_normal"), 100));
    CHECK(EdReliefAsset(EdFindAsset("@image.yamac")) == EdFindAsset("@image.yamac_normal") && EdImageHelper(EdFindAsset("@image.yamac_normal")));
    // 2) Fener iki yamacin arasinda (x 520): soldaki saga bakar, isigi alir; aynali olan sola bakar, o da alir.
    CHECK(EdPlay(1280, 720) && GoRoom("@room.gece"));
    lamp = Find("fener");
    CHECK(lamp >= 0 && Lamp(lamp, 520, 310));
    CHECK(SaveShot(L"build\\kabarti-orta.png", soft));
    const int left_lit = Bright(340, 310), right_lit = Bright(650, 310);
    // Fener soldan gelince (x 160) soldaki karanlikta kalir; en sagda (x 800) aynali olan karanlikta kalir.
    CHECK(Lamp(lamp, 160, 310));
    const int left_dark = Bright(340, 310);
    CHECK(Lamp(lamp, 860, 310));
    const int right_dark = Bright(650, 310);
    fprintf(stderr, "yamac %d -> %d, aynali %d -> %d\n", left_lit, left_dark, right_lit, right_dark);
    CHECK(left_lit > left_dark + 40 && right_lit > right_dark + 40);
    // 90 derece (saat yonu) donmus yamac asagi bakar: alttan gelen isikta parlak, ustten gelende koyu.
    CHECK(Lamp(lamp, 990, 560));
    const int below = Bright(995, 350);
    CHECK(Lamp(lamp, 990, 120));
    const int above = Bright(995, 350);
    fprintf(stderr, "donmus: alttan %d, ustten %d\n", below, above);
    CHECK(below > above + 40);
    // 3) Iki cizici ayni kare.
    {
        int worst = 0;
        CHECK(Lamp(lamp, 520, 310) && MagGpuInit(NULL, 1280, 720, true) && Engine_Draw(&buffer) && MagGpuReadback(gpu));
        const double diff = Compare(soft, gpu, &worst);
        fprintf(stderr, "kabarti: farkli %.4f%%, en buyuk %d\n", diff * 100, worst);
        CHECK(diff < 0.0005 && worst <= 24);
        MagGpuShutdown();
    }
    EdStop();
    // 4) Guc: yariya inince fark azalir. Bag kalkinca kare eskisiyle birebir ayni.
    CHECK(EdReliefLink(EdFindAsset("@image.yamac"), EdFindAsset("@image.yamac_normal"), 50) && EdReliefPercent(EdFindAsset("@image.yamac")) == 50);
    CHECK(EdPlay(1280, 720) && GoRoom("@room.gece") && (lamp = Find("fener")) >= 0 && Lamp(lamp, 160, 310));
    CHECK(Bright(340, 310) > left_dark + 10);
    EdStop();
    CHECK(EdReliefLink(EdFindAsset("@image.yamac"), -1, 100) && EdPlay(1280, 720) && GoRoom("@room.gece") && (lamp = Find("fener")) >= 0 && Lamp(lamp, 520, 300));
    CHECK(!memcmp(before, soft, sizeof(soft)));
    EdStop();
    // 5) Cizimden uretme: topun saga bakan yani isigi alir, sola bakan yani koyu; ortasi duz.
    CHECK(EdReliefMake(EdFindAsset("@image.top")) && EdReliefAsset(EdFindAsset("@image.top")) == EdFindAsset("@image.top_kabarti"));
    {
        const MagImage* n = MagImageAt(MagLoadImage("@image.top_kabarti"));
        CHECK(n && n->width == 48 && n->height == 48);
        const u32 right = n->pixels[24 * 48 + 44], left = n->pixels[24 * 48 + 4], top = n->pixels[4 * 48 + 24], mid = n->pixels[24 * 48 + 24], out = n->pixels[0];
        CHECK((right >> 16 & 255) > 170 && (left >> 16 & 255) < 86 && (top >> 8 & 255) > 170 && abs((int)(mid >> 16 & 255) - 128) < 6 && out >> 24 == 0);
    }
    CHECK(EdPlay(1280, 720) && GoRoom("@room.gece") && (lamp = Find("fener")) >= 0 && Lamp(lamp, 860, 560));
    CHECK(SaveShot(L"build\\kabarti-top.png", soft));
    fprintf(stderr, "top: sag %d, sol %d\n", Bright(686, 560), Bright(610, 560));
    CHECK(Bright(686, 560) > Bright(610, 560) + 25);
    EdStop();
    // 6) Gorsel yenilenince uretilmis kabarti da yenilenir; Geri al ikisini birden geri getirir.
    {
        static u32 wide[64 * 48];
        for (int i = 0; i < 64 * 48; ++i) wide[i] = 0xFFA0A0A0u;
        swprintf_s(png, 1200, L"%ls\\genis.png", folder);
        CHECK(AseSavePng(png, wide, 64, 48) && EdReimportImage(EdFindAsset("@image.top"), png));
        const MagImage* n = MagImageAt(MagLoadImage("@image.top_kabarti"));
        CHECK(n && n->width == 64 && EdReliefAsset(EdFindAsset("@image.top")) >= 0);
        CHECK(!EdReliefLink(EdFindAsset("@image.top"), EdFindAsset("@image.yamac_normal"), 100)); // boylar farkli
    }
    // 7) Paket: gorselle birlikte kabartisi ve satiri tasinir.
    {
        int pick[1] = {EdFindAsset("@image.top")}, all[8], n = EdPackDeps(pick, 1, all, 8);
        CHECK(n == 2 && (all[0] == EdFindAsset("@image.top_kabarti") || all[1] == EdFindAsset("@image.top_kabarti")));
        CHECK(EdPackLineWord("relief"));
    }
    // 8) Seviye panelinde: nesne secilince Kabarti satiri; uret, guc, kaldir.
    CHECK(EdOpenRoom(EdFindAsset("@room.gece")));
    target.width = 1600, target.height = 1000, target.pitch = 1600 * 4, target.memory = calloc(1600 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.panels[SH_ROLE_LEVEL].preview = 340, sh.panels[SH_ROLE_LEVEL].side = 220;
    sh.selected_asset = EdFindAsset("@room.gece");
    Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none);
    lo.sel_kind = LO_SEL_PROP, lo.sel = 0; // yamac
    Frame(&none);
    CHECK(Secenek("li.relief", 0, "image.yamac_normal"));
    CHECK(EdReliefAsset(EdFindAsset("@image.yamac")) == EdFindAsset("@image.yamac_normal"));
    CHECK(Type("li.reliefpower", 0, "150") && EdReliefPercent(EdFindAsset("@image.yamac")) == 150);
    CHECK(Shot(L"build\\kabarti-editor.png"));
    CHECK(Secenek("li.relief", 0, "Yok") && EdReliefAsset(EdFindAsset("@image.yamac")) < 0);
    CHECK(Secenek("li.relief", 0, "Çizimden üret") && EdReliefAsset(EdFindAsset("@image.yamac")) == EdFindAsset("@image.yamac_kabarti"));
    free(target.memory);
    printf("PASS: %d checks; normal mapped light: direction, mirror, rotation, strength, GPU match, unchanged without relief, generate from drawing, reimport, package, editor rows\n", checks);
    return 0;
}
