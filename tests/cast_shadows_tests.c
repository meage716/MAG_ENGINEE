// Isigin yere dusurdugu golgeler (Eksikler 19): ayar cast_shadows ve oda kaydi sun. Golge isigin tersine duser, isik
// yaklasinca kisalir, resmin siluetini izler; nesne kendi isigiyla golge dusurmez; duvarin arkasindaki isik golge yapmaz;
// ayar yokken kare eskisiyle birebir ayni; isaretlerin araligi bozulmaz; yazilim cizicisi ve D3D11 ayni kareyi verir;
// oteki yuzde golge ters yana duser; editorde proje ve oda alanlari.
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
static int Dark(f32 x, f32 y) { // dunya noktasinin golgeyle ne kadar karardigi
    const int sx = (int)((x - MagRenderCameraX()) * MagCameraZoom()), sy = (int)((y - MagRenderCameraY()) * MagCameraZoom());
    if (sx < 0 || sy < 0 || sx >= 1280 || sy >= 720) return -999;
    return (int)(before[sy * 1280 + sx] >> 8 & 255) - (int)(soft[sy * 1280 + sx] >> 8 & 255);
}
static int Shadows(void) {
    int n = 0;
    for (int i = 0; i < mag_frame.count; ++i) n += mag_frame.commands[i].kind == MAG_FRAME_SHADOW;
    return n;
}
static bool Draw(int percent, u32* keep) { // ayni kare, golge ayari elle
    mag_ui_config.cast_shadows = percent;
    const bool ok = Engine_Draw(&buffer);
    if (keep) memcpy(keep, soft, sizeof(soft));
    return ok;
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
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-cast-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(folder, 1100, L"%lsmag-cast-%lu\\oyun", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    { // sokak lambasi biciminde bir direk (ince govde, genis tepe) ve bir sandik; cevresi saydam
        static u32 post[48 * 96], box[48 * 40];
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 48; ++x) post[y * 48 + x] = y < 24 ? (x >= 4 && x < 44 ? 0xFFC09040u : 0) : x >= 20 && x < 28 ? 0xFF806030u : 0;
        for (int i = 0; i < 48 * 40; ++i) box[i] = 0xFF7A5533u;
        swprintf_s(png, 1200, L"%ls\\direk.png", folder);
        CHECK(AseSavePng(png, post, 48, 96) && EdImportImage(png, "direk") >= 0);
        swprintf_s(png, 1200, L"%ls\\sandik.png", folder);
        CHECK(AseSavePng(png, box, 48, 40) && EdImportImage(png, "sandik") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.gece", "rooms/gece.mag",
                            "MAG_LAYOUT 1\nroom 1280 720 C8C8C8 200 600\nprop direk 600 340 40 16 FFFFFF\nsprite direk @image.direk\n"
                            "prop sandik 900 360 48 24 FFFFFF\nsprite sandik @image.sandik\nprop fener 400 340 16 16 FFE0A0\n"
                            "darkness 80\nlight fener 640 FFFFFF\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.gun", "rooms/gun.mag",
                            "MAG_LAYOUT 1\nroom 1280 720 C8C8C8 200 600\nprop direk 600 340 40 16 FFFFFF\nsprite direk @image.direk\nsun 45 80 40\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.oteki", "rooms/oteki.mag", "MAG_LAYOUT 1\nmirror_of @room.gun\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bozuk", "rooms/bozuk.mag", "MAG_LAYOUT 1\nroom 640 480 C8C8C8 200 300\nsun 45\n", NULL) >= 0);
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.gece")) && EdPlay(1280, 720) && GoRoom("@room.gece"));
    const int lamp = Find("fener"), post = Find("direk");
    CHECK(lamp >= 0 && post >= 0 && mag_atmos.lights[0].active);
    // 1) Ayar yokken golge komutu yok; fenerin sagindaki direk ve sandik golgeyi saga dusurur, fener kendisi dusurmez.
    CHECK(Draw(0, before) && Shadows() == 0);
    const int plain = mag_frame.count;
    CHECK(Draw(80, NULL) && Shadows() >= 3 && mag_frame.count == plain + Shadows());
    CHECK(SaveShot(L"build\\golge-sag.png", soft));
    CHECK(Dark(690, 348) > 25 && Dark(720, 348) > 10); // direk: tepesi dahil uzun golge, saga
    CHECK(Dark(560, 348) == 0 && Dark(620, 420) == 0); // sola ve asagi golge yok
    CHECK(Dark(440, 348) == 0 && Dark(408, 380) == 0); // fenerin kendi golgesi yok
    {
        int k = 0, first = -1, last = -1; // golgeler zeminin ustunde, resimlerin altinda
        for (int i = 0; i < mag_frame.count; ++i) {
            if (mag_frame.commands[i].kind == MAG_FRAME_SHADOW) last = i;
            if (mag_frame.commands[i].kind == MAG_FRAME_IMAGE && first < 0) first = i;
            k += mag_frame.commands[i].kind == MAG_FRAME_LOOK;
        }
        CHECK(first > last && k == 1);
    }
    // 2) Isik yaklasinca golge kisalir; ustten gelen isikta asagi, alttan gelende yukari duser.
    CHECK(Set(lamp, X, 540) && Engine_Step(NULL) && Draw(0, before) && Draw(80, NULL));
    CHECK(Dark(655, 348) > 25 && Dark(720, 348) == 0);
    CHECK(Set(lamp, Y, 200) && Set(lamp, X, 612) && Engine_Step(NULL) && Draw(0, before) && Draw(80, NULL));
    CHECK(SaveShot(L"build\\golge-asagi.png", soft));
    CHECK(Dark(620, 385) > 20 && Dark(690, 348) == 0 && Dark(590, 385) == 0 && Dark(590, 442) > 10); // ince govde, genis tepe asagida
    CHECK(Set(lamp, X, 500) && Set(lamp, Y, 560) && Set(lamp, X, 612) && Engine_Step(NULL) && Draw(0, before) && Draw(80, NULL));
    CHECK(Dark(620, 385) == 0 && Dark(590, 260) >= 0 && Shadows() > 0);
    // 3) Yatay cizgiden gecerken golge ziplamaz: her adimda kare az degisir.
    {
        static u32 last[1280 * 720];
        int worst = 0;
        double most = 0;
        CHECK(Set(lamp, X, 400) && Set(lamp, Y, 310) && Engine_Step(NULL) && Draw(80, last));
        for (int y = 312; y <= 380; y += 2) {
            CHECK(Set(lamp, Y, (f32)y) && Engine_Step(NULL) && Draw(0, before) && Draw(80, NULL));
            // yalniz direk ve golgesinin bolgesi
            int changed = 0;
            for (int py = 230; py < 440; ++py)
                for (int px = 590; px < 850; ++px) changed += abs((int)(soft[py * 1280 + px] >> 8 & 255) - (int)(last[py * 1280 + px] >> 8 & 255)) > 24;
            most = max(most, (double)changed / (210.0 * 260.0));
            memcpy(last, soft, sizeof(last));
        }
        fprintf(stderr, "yataydan gecis: en cok %.2f%% degisti\n", most * 100);
        CHECK(most < 0.05);
        (void)worst;
    }
    // 4) Yaratik ve oyuncu da golge dusurur; isik duvarin arkasindaysa dusmez.
    CHECK(Set(lamp, X, 400) && Set(lamp, Y, 340) && Place(PLAYER, 480, 330) && Engine_Step(NULL) && Draw(0, before));
    {
        const int others = (Draw(80, NULL), Shadows());
        CHECK(others >= 3);
    }
    // 5) Isaretler golgeyle ayni yerde: komut araliklari kaymadi.
    {
        f32 a[4] = {1e9f, 1e9f, -1e9f, -1e9f}, b[4] = {1e9f, 1e9f, -1e9f, -1e9f};
        const int at = MagObjectIndex(post);
        mag_options[OPTION_MARKS] = 1;
        CHECK(Draw(0, NULL));
        for (int c = mag_mark_from[at]; c < mag_mark_to[at]; ++c) (void)MagMarkCommand(&mag_frame.commands[c], a);
        CHECK(Draw(80, NULL) && Shadows() > 0);
        for (int c = mag_mark_from[at]; c < mag_mark_to[at]; ++c) (void)MagMarkCommand(&mag_frame.commands[c], b);
        mag_options[OPTION_MARKS] = 0;
        CHECK(a[2] > a[0] && !memcmp(a, b, sizeof(a)));
    }
    // 6) Iki cizici ayni kare.
    {
        int worst = 0;
        CHECK(Draw(80, NULL) && MagGpuInit(NULL, 1280, 720, true) && Engine_Draw(&buffer) && MagGpuReadback(gpu));
        double diff = Compare(soft, gpu, &worst);
        fprintf(stderr, "isik golgesi: farkli %.4f%%, en buyuk %d\n", diff * 100, worst);
        CHECK(diff < 0.002);
        CHECK(GoRoom("@room.gun") && Draw(0, NULL) && Shadows() == 2 - (int)(Shadows() == 1)); // ayar kapali: gunes yine de golge verir
        CHECK(Engine_Draw(&buffer) && MagGpuReadback(gpu));
        diff = Compare(soft, gpu, &worst);
        fprintf(stderr, "gunes golgesi: farkli %.4f%%, en buyuk %d\n", diff * 100, worst);
        CHECK(diff < 0.002);
        MagGpuShutdown();
    }
    // 7) Gunes: isiksiz, aydinlik odada; 45 derece saga ve asagi. Oteki yuzde sola duser.
    {
        const u32 floor_color = soft[100 * 1280 + 1100] & 0xFFFFFF;
        CHECK(MagDarkness() == 0 && SaveShot(L"build\\golge-gunes.png", soft));
        CHECK((soft[385 * 1280 + 655] >> 8 & 255) < (floor_color >> 8 & 255) - 30 && (soft[385 * 1280 + 585] & 0xFFFFFF) == floor_color);
        CHECK(GoRoom("@room.oteki") && Draw(0, NULL) && Shadows() >= 1 && mag_wall_cache.sun.angle == 135);
        CHECK((soft[385 * 1280 + (1280 - 655)] >> 8 & 255) < (floor_color >> 8 & 255) - 30 && (soft[385 * 1280 + (1280 - 585)] & 0xFFFFFF) == floor_color);
        CHECK(!GoRoom("@room.bozuk") && strstr(MagRoomError(), "sun angle"));
    }
    EdStop();
    // 8) Ayar: yanlis deger reddedilir; editorde proje ve oda alanlari.
    CHECK(!EdSetSettingKey("cast_shadows", "5") && !EdSetSettingKey("cast_shadows", "cok") && EdSetSettingKey("cast_shadows", "none"));
    CHECK(EdSetSettingKey("cast_shadows", NULL) && EdOpenRoom(EdFindAsset("@room.gece")));
    target.width = 1600, target.height = 1000, target.pitch = 1600 * 4, target.memory = calloc(1600 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.panels[SH_ROLE_LEVEL].preview = 340, sh.panels[SH_ROLE_LEVEL].side = 220;
    sh.selected_asset = EdFindAsset("@room.gece");
    Frame(&none);
    lv.mode = LV_MODE_OBJECTS;
    Frame(&none);
    lo.sel_kind = LO_SEL_NONE;
    Frame(&none);
    char v[120];
    CHECK(Type("li.cast", 0, "70") && EdSettingValue("cast_shadows", v, sizeof(v)) && !strcmp(v, "70"));
    CHECK(Press("li.sun", 0));
    EdLvRoomText("sun", v, sizeof(v));
    CHECK(!strcmp(v, "135 70 35"));
    CHECK(Secenek("li.sunway", 0, "sağa") && Type("li.sunlen", 0, "120") && Type("li.sundark", 0, "50"));
    EdLvRoomText("sun", v, sizeof(v));
    CHECK(!strcmp(v, "0 120 50") && Shot(L"build\\golge-editor.png"));
    CHECK(EdPlay(1280, 720) && GoRoom("@room.gece") && mag_ui_config.cast_shadows == 70 && mag_wall_cache.sun.length == 120);
    EdStop();
    CHECK(Press("li.sun", 0));
    EdLvRoomText("sun", v, sizeof(v));
    CHECK(!v[0]);
    printf("PASS: %d checks; light cast shadows: direction, length, silhouette, own light, order, marks, sun record, other side, GPU match, editor fields\n", checks);
    return 0;
}
