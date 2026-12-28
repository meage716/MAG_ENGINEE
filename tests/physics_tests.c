// 27.7: belirlenimci kucuk fizik. Kabul: kodsuz sandik itme bulmacasi. Oda kaydi 'body sandik' sandigi govde yapar; oyuncu
// saga yuruyerek iter; sandik 'plaka' alanina girince alanin giris olayi calisir (bayrak acilir). Agir govde yavas gider;
// Push firlatir, surtunme durdurur, duvara carpinca durur, sekme geri dondurur; 'force' alani ivme ve buz verir; sabit
// govde itilmez. Ayni girdi ayni sonucu verir; geri sarip yeniden yurutmek ayni yere getirir; govdeler kayit bolgesinde.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static GameInput Right(void) {
    GameInput in = {0};
    in.d.is_down = true;
    return in;
}
static bool Steps(int n, bool right) {
    for (int i = 0; i < n; ++i) {
        GameInput in = right ? Right() : (GameInput){0};
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static f32 PropX(const char* name) {
    int id = MagObjectIndex(Find(name));
    return id >= 0 ? mag_props[id].x : -1;
}
static uint64_t Trace(void) {
    uint64_t h = 1469598103934665603ull;
    for (int k = 0; k < mag_body_count; ++k) {
        int id = MagObjectIndex(mag_bodies[k].object);
        f32 v[4] = {id >= 0 ? mag_props[id].x : 0, id >= 0 ? mag_props[id].y : 0, mag_bodies[k].vx, mag_bodies[k].vy};
        const unsigned char* p = (const unsigned char*)v;
        for (size_t i = 0; i < sizeof(v); ++i) h = (h ^ p[i]) * 1099511628211ull;
    }
    return h;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-physics-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("plaka_basildi", true));
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    {
        wchar_t path[1024];
        // Oyuncu 200,420'den baslar (ayak ~460); sandik onunde, plaka ilerde. Sag duvar dibinde top, ortada buz ve ruzgar.
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, path, 1024) &&
              EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 2400 900 222B32 200 420\n"
                                "prop sandik 290 440 40 30 AA8855\nbody sandik\n"
                                "area plaka 600 430 80 60 enter PlakaBasildi\n"
                                "prop agir 290 640 40 30 885533\nbody agir mass 3\n"
                                "prop kaya 900 640 40 30 777777\nbody kaya fixed\n"
                                "prop top 1200 200 20 20 DDDD22\nbody top friction 100 bounce 0.5\n"
                                "prop disk 1200 300 20 20 22DDDD\nbody disk\n"
                                "area buz 1000 280 600 80\nforce buz 0 0 friction 10\n"
                                "prop yaprak 1700 600 20 20 22AA22\nbody yaprak friction 0\n"
                                "area ruzgar 1650 560 200 100\nforce ruzgar 200 0\n"));
        CHECK(MagEditorAssetPath(ed.project.entries[script].file, path, 1024) &&
              EdWriteText(path, "void Start() { }\nvoid Game() { PlayerControl(); }\n"
                                "event PlakaBasildi() { Set(GAME, PLAKA_BASILDI, 1); }\n"));
    }
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Engine_Step(NULL) && !MagRoomError()[0]);
    CHECK(mag_body_count == 6 && mag_force_count == 2);
    // 1) Itme: oyuncu saga yurur, sandik onunde gider, plakaya girince olay calisir.
    f32 box0 = PropX("sandik");
    CHECK(!Get(GAME, MagGameValueId("plaka_basildi")));
    CHECK(Steps(30, true));
    f32 box1 = PropX("sandik");
    CHECK(box1 > box0 + 20 && mag_player.x + mag_player.width <= box1 + 0.5f); // oyuncu sandigin arkasinda
    for (int i = 0; i < 400 && !Get(GAME, MagGameValueId("plaka_basildi")); ++i) CHECK(Steps(1, true));
    CHECK(Get(GAME, MagGameValueId("plaka_basildi")) == 1);
    CHECK(Steps(10, false)); // durunca sandik da durur
    f32 rest = PropX("sandik");
    CHECK(Steps(30, false) && PropX("sandik") == rest);
    // 2) Agir govde yavas: ayni itiste daha az yol.
    {
        Place(PLAYER, 200, 655 - mag_player.height); // ayaklar sandik hizasinda
        CHECK(Steps(2, false));
        f32 a0 = PropX("agir");
        CHECK(Steps(40, true));
        f32 a1 = PropX("agir");
        CHECK(a1 > a0 && a1 - a0 < (box1 - box0)); // 3 kat agir: yavas
    }
    // 3) Sabit govde itilmez.
    {
        f32 k0 = PropX("kaya");
        Place(PLAYER, 850, 655 - mag_player.height);
        CHECK(Steps(40, true) && PropX("kaya") == k0);
    }
    // 4) Firlatma, surtunme, buz, sekme.
    {
        int top = Find("top"), disk = Find("disk");
        CHECK(!Push(Find("kaya"), 100, 0) && !Push(Find("plaka"), 100, 0)); // sabit ve alan
        CHECK(Push(disk, 400, 0));
        CHECK(Steps(60, false));
        f32 on_ice = PropX("disk") - 1200; // buzda surtunme %10: uzun kayar
        CHECK(Push(top, -800, 0));
        f32 t0 = PropX("top");
        CHECK(Steps(30, false) && PropX("top") < t0); // sola gidiyor
        {
            int k0 = MagBodyIndex(top);
            bool bounced = false;
            for (int i = 0; i < 700; ++i) {
                CHECK(Steps(1, false));
                if (mag_bodies[k0].vx > 0) bounced = true; // sol duvardan sekti
            }
            CHECK(bounced);
        }
        int k = MagBodyIndex(top);
        CHECK(k >= 0 && mag_bodies[k].vx == 0 && mag_bodies[k].vy == 0); // durdu
        CHECK(on_ice > 300); // 400 px/sn, %10 surtunme
    }
    // 5) Ruzgar alani: surtunmesiz yaprak alanda hizlanir.
    {
        CHECK(PropX("yaprak") > 1850); // alandan cikana kadar hizlandi, surtunmesiz kaydi
    }
    // 6) Belirlenim: geri sarip yeniden yurutmek ayni sonuc; govdeler kayit bolgesinde.
    {
        i64 here = ReplayStep();
        uint64_t now = Trace();
        CHECK(ReplaySeek(here - 700) && Pump()); // topun sekip durdugu araligin basina
        CHECK(Trace() != now);                  // o anda govdeler baska yerde
        CHECK(ReplaySeek(here) && Pump());      // yeniden yurutme: ayni yer, ayni hiz
        CHECK(Trace() == now);
        bool listed = false;
        for (size_t i = 0; i < MAG_DISK_COUNT; ++i) listed = listed || !strcmp(mag_disk_regions[i].name, "mag_bodies");
        CHECK(listed);
    }
    // 7) Koddan govde ve betik baglari.
    {
        int s = Find("sandik");
        CHECK(Body(s, 0) && MagBodyIndex(s) < 0 && Body(s, 2) && MagBodyIndex(s) >= 0 && !Body(Find("plaka"), 1));
        MlHost host = MagScriptHostInfo();
        static MlProgram program;
        MlError error = {0};
        CHECK(MlCompile(&program, "void T() { bool a = Push(Find(\"top\"), 100, 0); bool b = Body(Find(\"top\"), 2); }", &host, &error));
    }
    // 8) Hatali kayitlar.
    {
        wchar_t path[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, path, 1024) &&
              EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 2400 900 222B32 200 420\nprop sandik 290 440 40 30 AA8855\nbody sandik mass 0\n"));
    }
    EdStop();
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720) && Engine_Step(NULL));
    CHECK(strstr(MagRoomError(), "body"));
    EdStop();
    printf("PASS: %d checks; physics: the player pushes a body onto a plate and the area's enter event runs (no code), heavy body "
           "slower, fixed body stays, Push throws, friction stops, ice slides far, wind accelerates, rewind and replay land on the "
           "same state, Body from code, script bindings, bad records rejected.\n",
           checks);
    return 0;
}
