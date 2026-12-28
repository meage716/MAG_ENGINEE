// Eksikler 16: ayna ve su yansimasi. Aynada on ve arka yer degistirir, yansima camin disina tasmaz, gecikme, baskasinin
// yansimasi (as), REFLECTION 0, yaratik ve nesne yansimasi, kosullu ayna, su yansimasi (dikey ters), cerceve sirasi, ton; ekran
// kartiyla ayni goruntu; geri sarma; hatali satirlar.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError()[0]?MagAnimationError():Error(),MagRoomError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Steps(int n, char key) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        if (key == 'd') in.d.is_down = true;
        if (key == 'e') in.e.pressed = in.e.is_down = i == 0;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static i64 Value(const char* name) {
    return (i64)Get(GAME, MagGameValueId(name));
}
static bool Put(const char* name, int value) {
    return Set(GAME, MagGameValueId(name), (f32)value) && Steps(1, 0);
}
static bool GoRoom(const char* room) {
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(room, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Steps(1, 0)) return false;
    return Steps(2, 0) && !MagRoomError()[0];
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static u32 Pixel(f32 wx, f32 wy) {
    const f32 z = MagCameraZoom();
    const int x = (int)((wx - MagRenderCameraX()) * z), y = (int)((wy - MagRenderCameraY()) * z);
    return x >= 0 && y >= 0 && x < 1280 && y < 720 ? pixels[y * 1280 + x] & 0xFFFFFF : 0;
}
static bool AtFoot(f32 x, f32 y) { // oyuncunun ayagini oraya koyar
    return Place(PLAYER, x - mag_player.width * 0.5f, y - mag_player.height);
}
static u32 gpu[1280 * 720];
static bool Has(f32 x0, f32 y0, f32 x1, f32 y1, u32 color) { // dunya dikdortgeninde o renk var mi
    for (f32 y = y0 + 0.5f; y < y1; y += 1)
        for (f32 x = x0 + 0.5f; x < x1; x += 1)
            if (Pixel(x, y) == color) return true;
    return false;
}
static bool Draw(void) {
    if (!Engine_Draw(&buffer) || !MagGpuReadback(gpu)) return false;
    int far_ = 0;
    for (int i = 0; i < 1280 * 720; ++i)
        for (int s = 0; s < 24; s += 8) far_ += abs((int)((pixels[i] >> s) & 255) - (int)((gpu[i] >> s) & 255)) > 3;
    if (far_ > 400) fprintf(stderr, "ekran karti farki %d\n", far_);
    return far_ <= 400; // kenar piksellerinde yuvarlama
}
static bool Face(int direction) {
    return Set(PLAYER, FACING, (f32)direction) && Steps(1, 0);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], file[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-mirror-%lu", base, GetCurrentProcessId());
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
    // 1) Satirlar.
    MagMirrorDef def;
    {
        char row[] = "mirror ayna delay 250 tint 203040 30 floor 12 opacity 80 player";
        char* w[16];
        int n = 0;
        char* context = NULL;
        for (char* v = strtok_s(row, " ", &context); v; v = strtok_s(NULL, " ", &context)) w[n++] = v;
        CHECK(!MagMirrorRecord(w, n, &def) && def.delay == 15 && def.dim == 30 && def.color == 0x203040 && def.floor_ == 12 && def.opacity == 80 &&
              def.show == 1 && !def.water);
        CHECK(MagMirrorRecord(w, 1, &def) && MagMirrorRecord(w, 3, &def)); // ad yok, delay degersiz
    }
    // 2) Proje: kare rengi yonu soyler (asagi kirmizi, sol yesil, sag mavi, yukari sari).
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest) && EdAddGameName("kirik", true));
    {
        static u32 px[32 * 96], one[16 * 96], pot[20 * 20], frame[60 * 60];
        static const u32 rows[4] = {0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFF00};
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 32; ++x) px[y * 32 + x] = rows[y / 24];
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 16; ++x) one[y * 16 + x] = y / 24 == 0 ? 0xFFFF00FF : 0xFF00FFFF;
        for (int i = 0; i < 400; ++i) pot[i] = i / 20 < 10 ? 0xFFFF8000 : 0xFF804000; // ust yarisi acik
        for (int i = 0; i < 3600; ++i) frame[i] = 0xFF303030;
        swprintf_s(file, 1200, L"%ls\\kisi.png", folder);
        CHECK(AseSavePng(file, px, 32, 96) && EdImportImage(file, "kisi") >= 0);
        swprintf_s(file, 1200, L"%ls\\baska.png", folder);
        CHECK(AseSavePng(file, one, 16, 96) && EdImportImage(file, "baska") >= 0);
        swprintf_s(file, 1200, L"%ls\\saksi.png", folder);
        CHECK(AseSavePng(file, pot, 20, 20) && EdImportImage(file, "saksi") >= 0);
        swprintf_s(file, 1200, L"%ls\\cerceve.png", folder);
        CHECK(AseSavePng(file, frame, 60, 60) && EdImportImage(file, "cerceve") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.kisi", "sprites/kisi.animag",
                            "MAG_ANIM 1\nsheet @image.kisi 16 24\nclip idle 0 0 1 4 loop\nclip walk 0 0 2 8 loop\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.baska", "sprites/baska.animag",
                            "MAG_ANIM 1\nsheet @image.baska 16 24\nclip idle 0 0 1 4 loop\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 100\nguard 1\nanimation @anim.baska\n", NULL) >= 0);
    const int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0 && EdSetSettingKey("player_animation", "@anim.kisi"));
    CHECK(WriteFile_(ed.project.entries[script].file, "void Start() { }\nvoid Game() { PlayerControl(); }\n"));
    // Ust duvar 120: ayna 300..400 x 20..110 (cerceve ondan buyuk, ayagi 118'de); su 700..900 x 400..500.
    static const char* const base_room = "MAG_LAYOUT 1\nwalls front\nposition 0 0\nroom 1200 720 222B32 330 200\n"
                                         "prop cerceve 290 114 120 4 303030\nsprite cerceve @image.cerceve\nset cerceve scale 1\n"
                                         "area ayna 300 20 100 90\narea su 700 400 200 100\nprop saksi 560 300 40 10 AA8855\nsprite saksi @image.saksi\n"
                                         "spawn kurt 335 120 @template.kurt\n";
    static char text[4096];
    sprintf_s(text, sizeof(text), "%smirror ayna delay 0\nmirror su water opacity 100\nwhen ayna !GAME.kirik\n", base_room);
    CHECK(WriteFile_(ed.project.entries[room].file, text));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720) && MagGpuInit(NULL, 1280, 720, true));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && mag_when_cache.mirror_count == 2);
    fprintf(stderr, "duvar %.0f oyuncu %.0fx%.0f\n", mag_wall_top, mag_player.width, mag_player.height);
    CHECK(Set(Find("kurt"), PRESENT, 0) && Steps(1, 0));
    // 3) Ayna: sirti donuk oyuncunun onu gorunur; camin disina tasmaz; uzaklasinca yansima kuculmez, yukari kayar.
    CHECK(AtFoot(350, mag_wall_top + 40) && Face(FACE_UP) && Draw());
    CHECK(Has(300, 20, 400, 110, 0xFF0000) && !Has(300, 20, 400, 100, 0xFFFF00));
    CHECK(!Has(240, 0, 299, 114, 0xFF0000) && !Has(300, 0, 400, 19, 0xFF0000)); // yalniz camin icinde
    CHECK(Face(FACE_DOWN) && Draw() && Has(300, 20, 400, 100, 0xFFFF00) && Face(FACE_LEFT) && Draw() && Has(300, 20, 400, 100, 0x00FF00));
    CHECK(AtFoot(350, mag_wall_top + 400) && Face(FACE_UP) && Draw() && !Has(300, 20, 400, 110, 0xFF0000)); // cok uzakta: cam disinda
    CHECK(AtFoot(200, mag_wall_top + 40) && Steps(1, 0) && Draw() && !Has(300, 20, 400, 110, 0xFF0000)); // yanda
    // 4) REFLECTION 0 ve kosullu ayna.
    CHECK(AtFoot(350, mag_wall_top + 40) && Steps(1, 0) && Get(PLAYER, REFLECTION) == 1 && Set(PLAYER, REFLECTION, 0) && Draw() &&
          !Has(300, 20, 400, 110, 0xFF0000) && Set(PLAYER, REFLECTION, 1) && !Set(PLAYER, REFLECTION, 2));
    CHECK(Set(GAME, MagGameValueId("kirik"), 1) && Steps(2, 0) && Draw() && !Has(300, 20, 400, 110, 0xFF0000) && Set(GAME, MagGameValueId("kirik"), 0));
    CHECK(AtFoot(800, 600) && Set(Find("kurt"), PRESENT, 1) && Steps(3, 0) && Draw());
    CHECK(Has(300, 20, 400, 110, 0x00FFFF) && Set(Find("kurt"), REFLECTION, 0) && Draw() && !Has(300, 20, 400, 110, 0x00FFFF)); // arkasi (turkuaz)
    CHECK(Get(Find("kurt"), REFLECTION) == 0 && Remove(Find("kurt")));
    // 5) Su: ayagin altinda bas asagi; suyun disinda yok; nesneler yalniz 'all' ile.
    CHECK(AtFoot(800, 420) && Face(FACE_DOWN) && Draw() && Has(780, 424, 820, 450, 0xFF0000) && !Has(780, 502, 820, 520, 0xFF0000));
    CHECK(Place(Find("saksi"), 720, 410) && Steps(1, 0) && Draw() && !Has(720, 422, 760, 460, 0x804000));
    // 6) Gecikme, baskasinin yansimasi, ton; geri sarmada ayni.
    EdStop();
    MagGpuShutdown();
    sprintf_s(text, sizeof(text), "%smirror ayna delay 500 as @anim.baska tint 0000FF 0\nmirror su water all opacity 100\n", base_room);
    CHECK(WriteFile_(ed.project.entries[room].file, text) && EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720) &&
          MagGpuInit(NULL, 1280, 720, true));
    TimeTools(true);
    CHECK(Remove(Find("kurt")) && AtFoot(350, mag_wall_top + 40) && Face(FACE_UP) && Steps(60, 0) && Draw() && Has(300, 20, 400, 110, 0xFF00FF)); // baskasinin onu
    const i64 step = ReplayStep();
    CHECK(AtFoot(600, 300) && Steps(20, 0) && Draw() && Has(300, 20, 400, 110, 0xFF00FF) && Steps(15, 0) && Draw() && !Has(300, 20, 400, 110, 0xFF00FF));
    CHECK(ReplaySeek(step - 1) && Pump() && Draw() && Has(300, 20, 400, 110, 0xFF00FF) && ReplayFork());
    CHECK(Place(Find("saksi"), 720, 410) && Steps(1, 0) && Draw() && Has(720, 421, 760, 432, 0x804000) && Has(720, 442, 760, 458, 0xFF8000)); // bas asagi
    CHECK(SaveGame("ayna") && Pump() && LoadGame("ayna") && Pump() && Steps(2, 0) && Draw());
    // 7) Hatali satirlar.
    static const char* const bad[] = {"mirror yok\n", "mirror saksi\n", "mirror ayna delay\n", "mirror ayna as @anim.yok\n", "mirror ayna tint kirmizi 5\n"};
    EdStop();
    MagGpuShutdown();
    for (int i = 0; i < 5; ++i) {
        sprintf_s(text, sizeof(text), "%s%s", base_room, bad[i]);
        CHECK(WriteFile_(ed.project.entries[room].file, text) && EdOpenProject(manifest));
        (void)EdOpenRoom(room);
        (void)EdPlay(1280, 720);
        CHECK(MagRoomError()[0]);
        EdStop();
    }
    printf("PASS: %d checks; mirrors: front and back swapped, inside the glass only, delay, another person, REFLECTION 0, creatures, condition, water "
           "upside down, objects, same picture on the graphics card, rewind, bad lines.\n",
           checks);
    return 0;
}
