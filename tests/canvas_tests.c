// 25 Ekim (tek ekranli oyun): 2B tuval ve odasiz oyunlar. ImageLoad/ImageWidth/ImageHeight/DrawImage/DrawImagePart
// yazilim cizicide dogru pikselleri verir (olcek, parca; gecersiz tutamac ve tasan parca cizilmez); ClickArea tiklamayi
// bir kez verir (ayni karede ilk soran alir) ve alanlar botlara gorunur; betik (.magc) ayni API'yi kullanir. Odasiz
// proje: Oynat ve kabuk onizlemesi oda olmadan oyunun girisini calistirir; Test rolunun botlari (bu exe --bot-worker)
// odasiz arayuz oyununu tiklayarak oynar: ekranlar arasinda ilerler ve son ekrandaki kural ihlalini her denemede bulur.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagScriptError(),ed_bots.status);return 1;}}while(0)
static const char* game_script=
    "// odasiz arayuz oyunu: uc ekran (GAME 512.. sayaclar)\n"
    "int ekran = 0;\n"
    "int kart = -1;\n"
    "void Start() { kart = ImageLoad(\"card.png\"); }\n"
    "void Game() {\n"
    "    Rect(0, 0, 1280, 720, 2109504); // 0x203040\n"
    "    DrawImage(kart, 100, 100, 40, 20);\n"
    "    Set(GAME, 514, ImageWidth(kart) * 100 + ImageHeight(kart));\n"
    "    if (ekran == 0) {\n"
    "        if (ClickArea(200, 300, 200, 80)) { Set(GAME, 512, Get(GAME, 512) + 1); }\n"
    "        if (ClickArea(300, 300, 200, 80)) { Set(GAME, 513, Get(GAME, 513) + 1); }\n"
    "        if (ClickArea(900, 500, 200, 80)) { ekran = 1; }\n"
    "    } else {\n"
    "        if (ekran == 1) {\n"
    "            if (ClickArea(100, 600, 150, 60)) { ekran = 0; }\n"
    "            if (ClickArea(1000, 100, 150, 60)) { ekran = 2; }\n"
    "        } else {\n"
    "            Expect(ekran < 2, \"SON EKRANA ULASILDI\");\n"
    "        }\n"
    "    }\n"
    "}\n";
static u32 frame[1280 * 720];
static GameOffscreenBuffer buffer = {frame, 1280, 720, 1280 * 4};
static u32 Px(int x, int y) { return frame[y * 1280 + x] & 0xFFFFFF; }
static bool Click(f32 x, f32 y) {
    GameInput in = {0};
    in.mouse_x = in.mouse_press_x = x, in.mouse_y = in.mouse_press_y = y;
    in.mouse_inside = in.mouse_press_inside = true;
    in.mouse_left.pressed = in.mouse_left.is_down = true;
    if (!Engine_Step(&in)) return false;
    GameInput up = {0};
    up.mouse_x = x, up.mouse_y = y, up.mouse_inside = true, up.mouse_left.released = true;
    return Engine_Step(&up);
}
static bool Wait(void) {
    for (int i = 0; i < 12000 && ed_bots.running; ++i) {
        (void)EdBotsPoll();
        Sleep(50);
    }
    return !ed_bots.running;
}
int main(void) {
    {int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argv&&argc>=3&&!wcscmp(argv[1],L"--bot-worker")){int code=EdBotWorker(argv[2]);LocalFree(argv);return code;}if(argv)LocalFree(argv);}
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-canvas-%lu", base, GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder, NULL));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(path, 1300, L"%ls\\data", folder);
    CHECK(CreateDirectoryW(path, NULL));
    // Odasiz proje: yalniz betik ve bir gorsel (4 x 2: ust satir kirmizi/yesil/mavi/beyaz, alt satir sari).
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdWriteText(manifest, "MAG_PROJECT 1\nimage image.card card.png\nscript script.main main.magc\n"));
    {u32 card[8] = {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu, 0xFFFFFF00u, 0xFFFFFF00u, 0xFFFFFF00u, 0xFFFFFF00u};
     swprintf_s(path, 1300, L"%ls\\data\\card.png", folder);CHECK(AseSavePng(path, card, 4, 2));}
    swprintf_s(path, 1300, L"%ls\\data\\main.magc", folder);
    CHECK(EdWriteText(path, game_script));
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(!ed.loaded && ed.entry == ED_ENTRY_SCRIPT);
    // 1) Odasiz Oynat: betik girisi oda acmadan calisir; gorsel olculeri ve cizim.
    CHECK(EdPlay(1280, 720));
    CHECK(Engine_Step(NULL) && !MagScriptError()[0]);
    CHECK(Get(GAME, 514) == 402); // 4 x 2
    CHECK(mag_click_area_count == 3);
    CHECK(Engine_Draw(&buffer));
    CHECK(Px(105, 105) == 0xFF0000 && Px(115, 105) == 0x00FF00 && Px(125, 105) == 0x0000FF && Px(135, 105) == 0xFFFFFF);
    CHECK(Px(105, 115) == 0xFFFF00 && Px(139, 119) == 0xFFFF00 && Px(141, 105) == 0x203040 && Px(99, 105) == 0x203040);
    // 2) ClickArea: tiklama bir kez; ust uste binen alanlarda ilk soran alir; alan disi tiklama sayilmaz.
    CHECK(Click(350, 340));
    CHECK(Get(GAME, 512) == 1 && Get(GAME, 513) == 0);
    CHECK(Click(450, 340));
    CHECK(Get(GAME, 512) == 1 && Get(GAME, 513) == 1);
    CHECK(Click(10, 10));
    CHECK(Get(GAME, 512) == 1 && Get(GAME, 513) == 1);
    {GameInput held = {0}; held.mouse_x = held.mouse_press_x = 350, held.mouse_y = held.mouse_press_y = 340;
     held.mouse_inside = held.mouse_press_inside = true; held.mouse_left.is_down = true; // basili tutmak tiklama degil
     CHECK(Engine_Step(&held) && Get(GAME, 512) == 1);}
    CHECK(Click(1000, 540) && mag_click_area_count == 2); // ikinci ekran: iki alan
    // 3) Dogrudan C: DrawImagePart parcasi, DrawImage olcegi; gecersiz tutamac ve tasan parca cizilmez.
    {int card = ImageLoad("card.png");
     CHECK(card >= 0 && ImageLoad("@image.card") == card && ImageWidth(card) == 4 && ImageHeight(card) == 2);
     CHECK(ImageWidth(-1) == 0 && ImageHeight(999) == 0 && ImageLoad("yok.png") < 0 && Error()[0]);
     ClearError();
     memset(frame, 0, sizeof(frame));
     MagImageTarget(&buffer);
     DrawImagePart(card, 1, 0, 2, 1, 10, 10, 40, 10); // yesil + mavi
     CHECK(Px(15, 15) == 0x00FF00 && Px(45, 15) == 0x0000FF && Px(55, 15) == 0 && Px(15, 25) == 0);
     DrawImagePart(card, 3, 0, 2, 1, 200, 10, 40, 10); // tasan parca
     DrawImage(-1, 300, 10, 40, 40);
     DrawImage(card, 400, 10, 0, 40);
     CHECK(Px(210, 15) == 0 && Px(310, 15) == 0 && Px(405, 15) == 0);
     DrawImage(card, 500, 100, 8, 4); // 2 kat
     CHECK(Px(500, 100) == 0xFF0000 && Px(507, 101) == 0xFFFFFF && Px(503, 103) == 0xFFFF00);
     MagImageTarget(NULL);}
    EdStop();
    // 4) Kabuk onizlemesi odasiz projede oyunun girisini calistirir.
    sh_pv.mode = SH_PV_ENTRY;
    CHECK(ShPvStart() && sh_pv.running && !sh_pv.failed);
    for (int i = 0; i < 10; ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
    CHECK(sh_pv.running && Get(GAME, 514) == 402);
    ShPvStop();
    // 5) Botlar odasiz arayuz oyununu oynar: her deneme uc ekrani gecip son ekrandaki kurali bulur.
    CHECK(EdBotsStart(6, 30, 2, 1, NULL));
    CHECK(Wait());
    fprintf(stderr, "bots: done %d found %d crashes %d status %s\n", ed_bots.done, ed_bots.found_count, ed_bots.crashes, ed_bots.status);
    CHECK(ed_bots.done == 6 && ed_bots.crashes == 0 && ed_bots.found_count == 6);
    for (int i = 0; i < ed_bots.found_count; ++i) CHECK(!strcmp(ed_bots.found[i].kind, "expect") && strstr(ed_bots.found[i].message, "SON EKRANA ULASILDI"));
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; 2D canvas: ImageLoad/ImageWidth/ImageHeight, DrawImage scale and DrawImagePart pixels (invalid handle and overflowing part not drawn), ClickArea once per click with first asker winning, areas visible to bots; script uses the same API; roomless project plays from its own entry (Play and shell preview); bots play the roomless UI game through three screens and find the end-screen rule in every trial.\n", checks);
    return 0;
}
