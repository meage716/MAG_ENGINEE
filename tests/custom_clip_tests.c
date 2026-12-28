// 27.8a: adli ozel klipler. .animag'da durum adi olmayan 'clip <ad> ...' ozel klip olur; PlayAnimation(nesne, "ad")
// oda kaydi 'anim' olan nesnede (once: son karesinde kalir, loop: doner) ve oyuncuda (once bitince hareket doner,
// ClipDone) klibi oynatir; bos ad durdurur; bilinmeyen ad ve animasyonsuz nesne false; cizim sayfanin dogru satirini
// kullanir; oynayan klip kayit bolgesindedir (geri sarma geri getirir); betikten de cagrilir.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagAnimationError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
// Cizilen komutlar arasinda sayfanin y satirindan (kare boyu 8) kaynak alan resim var mi.
static bool DrewRow(int row) {
    for (int i = 0; i < mag_frame.count; ++i) {
        const MagFrameCommand* c = &mag_frame.commands[i];
        if ((c->kind == MAG_FRAME_IMAGE || c->kind == MAG_FRAME_IMAGE_X) && c->sy == row * 8 && c->height == 8) return true;
    }
    return false;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-customclip-%lu", base, GetCurrentProcessId());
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
    // Sayfa: 8x8 kareler, 4 sutun, 56 satir (12 durum x 4 + iki ozel klip x 4). Her satir kendi renginde.
    static u32 sheet[32 * 448];
    for (int y = 0; y < 448; ++y)
        for (int x = 0; x < 32; ++x) sheet[y * 32 + x] = 0xFF000000u | (u32)((y / 8) * 4 << 16) | 0x2040u;
    swprintf_s(path, 1300, L"%ls\\data\\sprites\\moreau.png", folder);
    {
        wchar_t dir[1300];
        swprintf_s(dir, 1300, L"%ls\\data\\sprites", folder);
        CreateDirectoryW(dir, NULL);
        swprintf_s(dir, 1300, L"%ls\\data\\animations", folder);
        CreateDirectoryW(dir, NULL);
    }
    CHECK(AseSavePng(path, sheet, 32, 448));
    swprintf_s(path, 1300, L"%ls\\data\\animations\\moreau.animag", folder);
    CHECK(EdWriteText(path, "MAG_ANIM 1\nsheet @image.moreau 8 8\nclip idle 0 0 2 4 loop\nclip walk 4 0 2 8 loop\n"
                            "clip otur 48 0 3 10 once\nclip seans 52 0 2 6 loop\n"));
    CHECK(EdProjectAppend("image image.moreau sprites/moreau.png") && EdProjectAppend("animation anim.moreau animations/moreau.animag"));
    swprintf_s(path, 1300, L"%ls/data/animations/kate.animag", folder);
    CHECK(EdWriteText(path, "MAG_ANIM 1\nsheet @image.moreau 8 8\ndirections 8\nclip idle 0 0 2 4 loop\nclip walk 8 0 2 8 loop\n"));
    CHECK(EdProjectAppend("animation anim.kate animations/kate.animag"));
    int room = EdFindAsset("@room.start");
    CHECK(room >= 0);
    {
        wchar_t rp[1024];
        static char text[ED_TEXT_BYTES];
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, rp, 1024) && EdRead(rp, text, sizeof(text)));
        strcat_s(text, sizeof(text), "prop moreau 600 500 20 10 D9E2EF\nanim moreau @anim.moreau\nprop sandik 800 500 20 10 D9E2EF\n");
        CHECK(EdWriteText(rp, text));
    }
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    CHECK(Engine_Step(NULL));
    int moreau = Find("moreau"), sandik = Find("sandik");
    CHECK(moreau >= 0 && sandik >= 0);
    // Nesne: bilinmeyen ad ve animasyonsuz nesne false.
    CHECK(!PlayAnimation(moreau, "yok") && !PlayAnimation(sandik, "seans") && !PlayAnimation(moreau, NULL));
    CHECK(Engine_Draw(&buffer) && DrewRow(0)); // bekleme (asagi)
    CHECK(PlayAnimation(moreau, "seans") && mag_prop_play_count == 1 && mag_prop_plays[0].clip == MAG_ANIM_COUNT + 1);
    CHECK(Engine_Step(NULL) && Engine_Draw(&buffer) && DrewRow(52) && !DrewRow(0));
    // once klip son karesinde kalir: 3 kare 10 fps = 0.3 sn; 2 sn sonra hala son kare.
    CHECK(PlayAnimation(moreau, "otur") && mag_prop_play_count == 1);
    for (int i = 0; i < 120; ++i) CHECK(Engine_Step(NULL));
    CHECK(Engine_Draw(&buffer) && DrewRow(48));
    {
        bool last = false;
        for (int i = 0; i < mag_frame.count; ++i)
            if (mag_frame.commands[i].sy == 48 * 8 && mag_frame.commands[i].sx == 2 * 8) last = true;
        CHECK(last);
    }
    // Geri sarma: oynayan klip durumdadir.
    {
        static MagPropPlay saved[32];
        memcpy(saved, mag_prop_plays, sizeof(saved));
        int count = mag_prop_play_count;
        CHECK(PlayAnimation(moreau, "") && mag_prop_play_count == 0); // durdur
        CHECK(Engine_Step(NULL) && Engine_Draw(&buffer) && DrewRow(0));
        memcpy(mag_prop_plays, saved, sizeof(saved));
        mag_prop_play_count = count;
    }
    bool listed = false;
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) listed = listed || !strcmp(mag_disk_regions[i].name, "mag_prop_plays");
    CHECK(listed);
    // Oyuncu: once ozel klip bitince hareket doner.
    CHECK(PlayerAnimation("@anim.moreau"));
    CHECK(Engine_Step(NULL));
    CHECK(PlayAnimation(PLAYER, "otur") && mag_player_pose.manual && mag_player_pose.forced == MAG_ANIM_COUNT);
    CHECK(Engine_Step(NULL) && mag_player_pose.state == MAG_ANIM_COUNT);
    bool done = false;
    for (int i = 0; i < 60 && !done; ++i) {
        CHECK(Engine_Step(NULL));
        done = ClipDone();
    }
    CHECK(done && !mag_player_pose.manual && mag_player_pose.state < MAG_ANIM_COUNT);
    CHECK(PlayAnimation(PLAYER, "seans") && Engine_Step(NULL) && mag_player_pose.state == MAG_ANIM_COUNT + 1);
    CHECK(PlayAnimation(PLAYER, "") && Engine_Step(NULL) && mag_player_pose.state < MAG_ANIM_COUNT);
    // Sekiz yon (27.8b): capraz yuruyuste sayfanin capraz satiri, dururken son yon; dort yonlu tanim capraz satir istemez.
    CHECK(PlayerAnimation("@anim.kate") && Engine_Step(NULL));
    {
        GameInput in = {0};
        in.d.is_down = in.s.is_down = true;
        for (int i = 0; i < 6; ++i) CHECK(Engine_Step(&in));
        CHECK(mag_player_pose.direction == 5 && mag_player_pose.state == MAG_ANIM_WALK);
        CHECK(Engine_Draw(&buffer) && DrewRow(8 + 5)); // yurume, sag-asagi
        GameInput none_in = {0};
        for (int i = 0; i < 3; ++i) CHECK(Engine_Step(&none_in));
        CHECK(mag_player_pose.direction == 5 && Engine_Draw(&buffer) && DrewRow(0 + 5)); // bekleme, son yon
        in.s.is_down = false;
        for (int i = 0; i < 4; ++i) CHECK(Engine_Step(&in));
        CHECK(mag_player_pose.direction == 2 && Engine_Draw(&buffer) && DrewRow(8 + 2)); // yalniz sag
        in.d.is_down = false;
        in.a.is_down = in.w.is_down = true;
        for (int i = 0; i < 4; ++i) CHECK(Engine_Step(&in));
        CHECK(mag_player_pose.direction == 6 && Engine_Draw(&buffer) && DrewRow(8 + 6)); // sol-yukari
    }
    CHECK(PlayerAnimation("@anim.moreau") && Engine_Step(NULL));
    {
        GameInput in = {0};
        in.d.is_down = in.s.is_down = true;
        for (int i = 0; i < 4; ++i) CHECK(Engine_Step(&in));
        CHECK(mag_player_pose.direction < 4 && Engine_Draw(&buffer) && (DrewRow(4 + 0) || DrewRow(4 + 2))); // dort yonlu
    }
    // Betikten.
    {
        MlHost host = MagScriptHostInfo();
        static MlProgram program;
        MlError error = {0};
        CHECK(MlCompile(&program, "void T() { bool a = PlayAnimation(Find(\"moreau\"), \"seans\"); }", &host, &error));
    }
    // Ayristirma: ozel klip adi sinirlari.
    {
        static MagAnimSet set;
        memset(&set, 0, sizeof(set));
        char text[256];
        strcpy_s(text, sizeof(text), "MAG_ANIM 1\nsheet @image.moreau 8 8\nclip idle 0 0 2 4 loop\nclip otur 48 0 3 10 once\nclip otur 52 0 2 6 loop\n");
        char image[256];
        CHECK(!MagParseAnim(text, &set, image) && strstr(MagAnimationError(), "duplicate"));
    }
    EdStop();
    printf("PASS: %d checks; custom named clips: parsed from .animag, PlayAnimation on an anim prop (loop cycles, once holds its last "
           "frame, empty name stops, unknown name and plain props refused) and on the player (once returns to movement, ClipDone), "
           "drawn from the right sheet row, playing clip in the save regions, callable from script; eight directions: diagonal walk and idle draw the diagonal row, four-direction sets stay four.\n",
           checks);
    return 0;
}
