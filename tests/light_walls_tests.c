// Isik duvardan gecmez (Eksikler 18): ayar light_walls. Karo duvari ve bolme duvari isigi keser, duvarin kendisi aydinlanir,
// alcak engel kesmez; ayar kapaliyken eski gorunum; yazilim cizicisi ve D3D11 ayni kareyi verir; gorme de ayni kurali izler.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLookError(),MagRoomError());return 1;}}while(0)
static u32 soft[1280 * 720], gpu[1280 * 720], open_frame[1280 * 720];
static GameOffscreenBuffer buffer = {soft, 1280, 720, 1280 * 4};
static double Compare(int* worst) {
    int bad = 0;
    *worst = 0;
    for (int i = 0; i < 1280 * 720; ++i) {
        int m = 0;
        for (int s = 0; s < 24; s += 8) {
            const int d = abs((int)((soft[i] >> s) & 255) - (int)((gpu[i] >> s) & 255));
            if (d > m) m = d;
        }
        if (m > *worst) *worst = m;
        bad += m > 8;
    }
    return (double)bad / (1280.0 * 720.0);
}
static int Lit(const u32* px, f32 x, f32 y) { // dunya noktasinin parlakligi 0..255
    const int sx = (int)((x - MagRenderCameraX()) * MagCameraZoom()), sy = (int)((y - MagRenderCameraY()) * MagCameraZoom());
    if (sx < 0 || sy < 0 || sx >= 1280 || sy >= 720) return -1;
    const u32 c = px[sy * 1280 + sx];
    return (int)((((c >> 16) & 255) + ((c >> 8) & 255) + (c & 255)) / 3);
}
static bool Shot(const wchar_t* path, u32* px) {
    static u32 copy[1280 * 720];
    for (int i = 0; i < 1280 * 720; ++i) copy[i] = px[i] | 0xFF000000u;
    return AseSavePng(path, copy, 1280, 720);
}
static bool Enter(const char* id) { // odaya gec, gecis bitsin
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
    swprintf_s(folder, 1100, L"%lsmag-light-walls-%lu", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    // Karo seti: 0 zemin, 1 duvar, 2 alcak engel. Oda beyaz: isigin kendisi olculur.
    {
        static u32 px[96 * 32];
        for (int i = 0; i < 96 * 32; ++i) px[i] = i % 96 < 32 ? 0xFFC8C8C8u : i % 96 < 64 ? 0xFFE0D0B0u : 0xFFB0C0B0u;
        swprintf_s(png, 1200, L"%ls\\karolar.png", folder);
        CHECK(AseSavePng(png, px, 96, 32) && EdImportImage(png, "karolar") >= 0);
        CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.ev", "tilesets/ev.mag", "MAG_TILESET 1\nimage @image.karolar\ncell 32 32\nsize 32 32\nsolid 1\nlow 2\n", NULL) >= 0);
        char map[8192];
        int at = sprintf_s(map, sizeof(map), "MAG_TILEMAP 1\ntileset @tileset.ev\ngrid 40 22\nlayer zemin\n");
        for (int r = 0; r < 22; ++r) {
            at += sprintf_s(map + at, sizeof(map) - (size_t)at, "row %d", r);
            for (int c = 0; c < 40; ++c) { // dikey duvar 20-21. sutunda (kapi boslugu 8-9. satir), alcak engel 10. sutunda
                const int tile = (c == 20 || c == 21) && r != 8 && r != 9 ? 1 : c == 10 && r > 4 && r < 9 ? 2 : 0;
                at += sprintf_s(map + at, sizeof(map) - (size_t)at, " %d%s", tile, c == 39 ? "\n" : "");
            }
        }
        wchar_t path[1300];
        swprintf_s(path, 1300, L"%ls\\data\\tilemaps", folder);
        CreateDirectoryW(path, NULL);
        wcscat_s(path, 1300, L"\\ev.mag");
        CHECK(EdWriteText(path, map));
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.karo", "rooms/karo.mag",
                            "MAG_LAYOUT 1\nroom 1280 704 C8C8C8 200 560\ntiles tilemaps/ev.mag\nprop lamba 480 200 16 16 FFFFFF\n"
                            "darkness 100\nlight lamba 520 FFFFFF\n", NULL) >= 0);
    int room = EdFindAsset("@room.karo");
    CHECK(room >= 0 && EdOpenRoom(room) && EdPlay(1280, 720) && Enter("@room.karo"));
    if (!MagTilesReady()) fprintf(stderr, "karo: %s\n", mag_tiles.error);
    CHECK(mag_atmos.lights[0].active && MagTilesReady());
    // 1) Ayar yokken isik duvardan gecer (eski gorunum).
    CHECK(Engine_Draw(&buffer) && !mag_ui_config.light_walls && mag_frame.lights[0].soft == 0);
    memcpy(open_frame, soft, sizeof(soft));
    const f32 lx = 488, ly = 208;
    CHECK(Lit(soft, lx + 40, ly) > 120 && Lit(soft, 760, ly) > 20);
    CHECK(MagLightLevel(760, ly) > 0.1f);
    EdStop();
    // 2) Ayar acik: duvarin arkasi karanlik, duvarin kendisi ve onu aydinlik.
    CHECK(!EdSetSettingKey("light_walls", "belki"));
    CHECK(EdSetSettingKey("light_walls", "true"));
    CHECK(EdOpenRoom(room) && EdPlay(1280, 720));
    CHECK(mag_ui_config.light_walls);
    CHECK(Enter("@room.karo"));
    CHECK(Engine_Draw(&buffer) && mag_frame.lights[0].soft > 0);
    CHECK(Shot(L"build\\isik-duvar.png", soft) && Shot(L"build\\isik-duvarsiz.png", open_frame));
    CHECK(Lit(soft, lx + 40, ly) == Lit(open_frame, lx + 40, ly) && Lit(soft, 630, ly) == Lit(open_frame, 630, ly)); // onu ayni
    CHECK(Lit(soft, 650, ly) > 30 && Lit(soft, 760, ly) == 0 && Lit(open_frame, 760, ly) > 20); // duvar aydinlik, arkasi degil
    CHECK(Lit(soft, 300, ly) == Lit(open_frame, 300, ly)); // alcak engel kesmez
    CHECK(MagLightLevel(760, ly) == 0 && MagLightLevel(600, ly) > 0.3f); // gorme: duvarin arkasindaki karanlikta
    // Kapi boslugundan gecen isik: bosluk hizasinda duvarin otesi aydinlik.
    {
        const f32 gx = 656, gy = 288, k = 90.0f / sqrtf((gx - lx) * (gx - lx) + (gy - ly) * (gy - ly)); // lambadan bosluga giden cizginin devami
        CHECK(Lit(soft, gx + (gx - lx) * k, gy + (gy - ly) * k) > 0);
    }
    // 3) Duvardaki lamba: kendi duvari kesmez.
    const int lamp = Find("lamba");
    CHECK(lamp >= 0 && Set(lamp, X, 640) && Engine_Step(NULL) && Engine_Draw(&buffer) && Lit(soft, 600, ly) > 60 && Lit(soft, 720, ly) > 60);
    CHECK(Set(lamp, X, 480) && Engine_Step(NULL));
    // 4) Iki cizici ayni kare: isik + duvar, sonra piksel bloklariyla.
    int worst = 0;
    CHECK(MagGpuInit(NULL, 1280, 720, true) && Engine_Draw(&buffer) && MagGpuReadback(gpu));
    double diff = Compare(&worst);
    fprintf(stderr, "duvarli isik: farkli %.4f%%, en buyuk %d\n", diff * 100, worst);
    CHECK(diff < 0.002);
    CHECK(PixelSize(4) && Engine_Draw(&buffer) && MagGpuReadback(gpu));
    diff = Compare(&worst);
    fprintf(stderr, "piksel blogu ile: farkli %.4f%%, en buyuk %d\n", diff * 100, worst);
    CHECK(diff < 0.002 && PixelSize(1));
    MagGpuShutdown();
    // 5) Bolme duvari: onundeki isik yuzunu aydinlatir, arkasi karanlik; arkadaki isik one gecmez.
    EdStop();
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bolme", "rooms/bolme.mag",
                            "MAG_LAYOUT 1\nroom 1280 704 C8C8C8 200 560\nwalls front\npartition 300 360 1000 360\nprop on 640 460 16 16 FFFFFF\n"
                            "darkness 100\nlight on 420 FFFFFF\n", NULL) >= 0);
    room = EdFindAsset("@room.bolme");
    CHECK(room >= 0 && EdOpenRoom(room) && EdPlay(1280, 720) && Enter("@room.bolme"));
    CHECK(Engine_Draw(&buffer) && mag_wall_cache.part_count == 1 && mag_frame.lights[0].soft > 0);
    const f32 face = MagPartitionHeight(MagWallLookNow()), thick = MagPartitionThick(MagWallLookNow(), mag_wall > 0);
    CHECK(Shot(L"build\\isik-bolme.png", soft) && face > 10);
    CHECK(Lit(soft, 648, 360 - face * 0.5f) > 20 && Lit(soft, 648, 360 - face - thick * 2 - 24) == 0 && Lit(soft, 648, 420) > 100);
    CHECK(Set(Find("on"), Y, 200) && Engine_Step(NULL) && Engine_Draw(&buffer));
    CHECK(Shot(L"build\\isik-bolme-arka.png", soft));
    CHECK(Lit(soft, 648, 240) > 100 && Lit(soft, 648, 420) == 0 && MagLightLevel(648, 420) == 0);
    // 6) Sure: 64 isik, her biri 256 isin.
    {
        const double t0 = MagNowUs();
        static f32 row[MAG_SHADE_RAYS];
        for (int i = 0; i < 64; ++i) (void)MagLightShade(100 + (f32)i * 12, 300, 300, 1, row);
        const double us = MagNowUs() - t0;
        fprintf(stderr, "64 isigin isinlari: %.0f us\n", us);
        CHECK(us < 40000);
    }
    EdStop();
    printf("PASS: %d checks; light stops at solid tiles and partition walls, lights the wall itself, passes gaps and low obstacles; software and D3D11 agree; sight follows.\n", checks);
    return 0;
}
