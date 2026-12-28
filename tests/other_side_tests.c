// Eksikler 16: oteki yuz (mirror_of). Temel oda soldan saga ters cevrilir (cizilen kare birebir aynadaki hali), yalniz farklar
// yazilir: without, ayni kaydin yerine gecme, ek satirlar; kapilar oteki yuzler arasinda baglanir; scene: yalniz gorunus;
// karolar ve otomatik doseme ters; geri alma ve hata iletileri; project_check acilmis odayi gorur.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError()[0]?MagAnimationError():Error(),MagRoomError());return 1;}}while(0)
static u32 pixels[1280 * 720], first[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static char text[MAG_ROOM_TEXT_BYTES];
static bool Steps(int n) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool GoRoom(const char* room) {
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(room, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Steps(1)) return false;
    return Steps(2) && !MagRoomError()[0];
}
static bool WriteFile_(const char* file, const char* body) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, body);
}
static bool Open(const char* id) { // acilmis metin
    const int a = EdFindAsset(id);
    return a >= 0 && MagReadRoomText(mag_project.entries[a].file, text, sizeof(text));
}
static bool Line(const char* line) { // metinde tam satir olarak var mi
    char key[512];
    sprintf_s(key, sizeof(key), "\n%s\n", line);
    return strstr(text, key) != NULL;
}
static int Lines(const char* start) {
    int n = 0;
    char key[128];
    sprintf_s(key, sizeof(key), "\n%s", start);
    for (const char* p = text; (p = strstr(p, key)) != NULL; ++p) ++n;
    return n;
}
static bool Raw(const char* id) { // dosyanin kendisi
    const int a = EdFindAsset(id);
    wchar_t path[1024];
    return a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text));
}
static int PropNo(const char* name) {
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, name)) return i;
    return -1;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], file[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-other-%lu", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    // Resimler: nesne (sol yarisi kirmizi, sag yarisi mavi), karolar (0 duz, 1 capraz, 2..17 otomatik parcalar: baglandigi yanda serit).
    static u32 art[32 * 32], sheet[16 * 18 * 16];
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x) art[y * 32 + x] = x < 16 ? 0xFFFF0000u : y < 10 ? 0 : 0xFF0000FFu;
    for (int t = 0; t < 18; ++t)
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const int m = t - 2;
                u32 c = t == 0 ? 0xFF303A30u : t == 1 ? (x > y ? 0xFF806020u : 0xFF206080u) : 0xFF555555u;
                if (t >= 2 && (((m & 1) && y < 3) || ((m & 2) && x > 12) || ((m & 4) && y > 12) || ((m & 8) && x < 3))) c = 0xFFCC44CCu;
                sheet[y * 16 * 18 + t * 16 + x] = c;
            }
    swprintf_s(file, 1200, L"%ls\\dolap.png", folder);
    CHECK(AseSavePng(file, art, 32, 32) && EdImportImage(file, "dolap") >= 0);
    swprintf_s(file, 1200, L"%ls\\karo.png", folder);
    CHECK(AseSavePng(file, sheet, 16 * 18, 16) && EdImportImage(file, "karo") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET, "tileset.taban", "tilesets/taban.mag",
                            "MAG_TILESET 1\nimage @image.karo\ncell 16 16\nsize 40 40\nauto yol 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17\n",
                            NULL) >= 0);
    CHECK(WriteFile_("tilemaps/salon.mag", "MAG_TILEMAP 1\ntileset @tileset.taban\ngrid 32 18\nlayer zemin\n"
                                           "row 6 1 1 0 0 $yol $yol $yol 1 . . 0\nrow 7 . . . . $yol . 1 1\nrow 8 . . . . $yol $yol\n"));
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\npatrol 120 0\n", NULL) >= 0);
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    CHECK(EdNewContent(MAG_CONTENT_ROOM, "salon") >= 0 && EdNewContent(MAG_CONTENT_ROOM, "koridor") >= 0 &&
          EdNewContent(MAG_CONTENT_ROOM, "salon_oteki") >= 0 && EdNewContent(MAG_CONTENT_ROOM, "koridor_oteki") >= 0 &&
          EdNewContent(MAG_CONTENT_ROOM, "salon_bos") >= 0);
    const char* room = "MAG_LAYOUT 1\ntitle Büyük salon  odası\nwalls front\nposition 100 0\nroom 1280 720 203040 600 500\n"
                       "tiles tilemaps/salon.mag\npartition 400 200 400 420 560 420\nprop dolap 200 300 64 24 445566\n"
                       "sprite dolap @image.dolap\nprop kutu 900 500 40 30 AA8844\nset kutu rotation 20\nset kutu flip 1\n"
                       "area lamba 1000 300 20 20 enter LambaGir\nlight lamba 160 FFCC88\ndarkness 20\n"
                       "door left 420 @room.koridor lock @item.anahtar\ndoor top 300 @room.koridor\n"
                       "spawn kurt1 300 560 @template.kurt facing=1 patrol=-90,0\nspawn kurt2 700 600 @template.kurt\n"
                       "on dolap use DolapAc\nset dolap color FF8800\nforce lamba 50 0\nparticles dust 900 600\ncamera 0 0 640 720\n"
                       "wall_face left 334455\nlayer kutu back\n";
    CHECK(WriteFile_("rooms/salon.mag", room));
    CHECK(WriteFile_("rooms/koridor.mag", "MAG_LAYOUT 1\nwalls flat\nposition -1180 0\nroom 1280 720 222222 600 400\ndoor right 420 @room.salon\n"));
    CHECK(WriteFile_("rooms/salon_oteki.mag",
                     "MAG_LAYOUT 1\r\nmirror_of @room.salon\r\n# farklar\r\nwithout kurt2\r\nwithout set dolap color\r\ndarkness 70\r\n"
                     "set kutu rotation 5\r\nprop ayna 40 300 30 20 99AABB\r\n"));
    CHECK(WriteFile_("rooms/koridor_oteki.mag", "MAG_LAYOUT 1\nmirror_of @room.koridor\n"));
    CHECK(WriteFile_("rooms/salon_bos.mag", "MAG_LAYOUT 1\nmirror_of @room.salon scene\nwithout light\nwithout darkness\n"));
    const int script = EdFindAsset("@script.main");
    CHECK(script >= 0 && WriteFile_(ed.project.entries[script].file, "event LambaGir() { }\nevent DolapAc() { }\nvoid Start() { }\nvoid Game() { PlayerControl(); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.salon")) && EdPlay(1280, 720));

    // 1) Metin: aynalanmis satirlar, kendi satirlari, dusenler
    CHECK(Open("@room.salon_oteki"));
    CHECK(!strstr(text, "mirror_of") && !strstr(text, "without") && !strncmp(text, "MAG_LAYOUT 1\n", 13));
    CHECK(Line("title Büyük salon  odası") && Line("room 1280 720 203040 650 500") && Line("position -1380 0"));
    CHECK(Line("prop dolap 1016 300 64 24 445566") && Line("set dolap flip 1") && Line("sprite dolap @image.dolap"));
    CHECK(Line("prop kutu 340 500 40 30 AA8844") && Line("set kutu flip 0") && Line("set kutu rotation 5") && Lines("set kutu rotation") == 1);
    CHECK(Line("partition 880 200 880 420 720 420") && Line("area lamba 260 300 20 20 enter LambaGir"));
    CHECK(Line("darkness 70") && Lines("darkness") == 1 && Lines("set dolap color") == 0 && Lines("spawn kurt2") == 0);
    CHECK(Line("door right 420 @room.koridor_oteki lock @item.anahtar") && Line("door top 980 @room.koridor_oteki"));
    CHECK(Line("spawn kurt1 950 560 @template.kurt facing=2 patrol=90,0") && Line("on dolap use DolapAc"));
    CHECK(Line("force lamba -50 0") && Line("particles dust 380 600") && Line("camera 640 0 640 720") && Line("wall_face right 334455"));
    CHECK(Line("tiles tilemaps/salon.mag mirror") && Line("prop ayna 40 300 30 20 99AABB"));
    CHECK(Open("@room.koridor_oteki") && Line("door left 420 @room.salon_oteki"));
    // yalniz gorunus: yaratik, olay, kilit yok; tek kelime 'without' kaydin kendisi
    CHECK(Open("@room.salon_bos") && !Lines("spawn") && !Lines("on ") && Line("area lamba 260 300 20 20") &&
          Line("door right 420 @room.koridor_oteki") && !Lines("light") && !Lines("darkness") && !Lines("force") && Line("layer kutu back"));

    // 2) Oyunda: kare birebir aynadaki hali (oyuncu ve isik disinda fark yok)
    CHECK(WriteFile_("rooms/koridor_oteki.mag", "MAG_LAYOUT 1\nmirror_of @room.salon\nwithout spawn\n") &&
          WriteFile_("rooms/salon.mag", room));
    EdStop();
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.salon")) && EdPlay(1280, 720) && Steps(3));
    CHECK(Remove(Find("kurt1")) && Remove(Find("kurt2")) && Darkness(0));
    CHECK(StopParticles(-1) && Steps(1));
    mag_player.active = false;
    CHECK(Engine_Draw(&buffer));
    memcpy(first, pixels, sizeof(first));
    mag_player.active = true;
    CHECK(GoRoom("@room.koridor_oteki") && Darkness(0) && StopParticles(-1) && Steps(1));
    mag_player.active = false;
    CHECK(Engine_Draw(&buffer));
    int far_ = 0;
    for (int y = 190; y < 720; ++y)
        for (int x = 0; x < 1280; ++x)
            for (int s = 0; s < 24; s += 8)
                far_ += abs((int)((first[y * 1280 + x] >> s) & 255) - (int)((pixels[y * 1280 + 1279 - x] >> s) & 255)) > 12;
    if (far_ > 8000) fprintf(stderr, "ayna farki %d\n", far_);
    CHECK(far_ <= 8000);
    CHECK(TileAt("zemin", 1280 - 20, 260) == 1 && TileAt("zemin", 20, 260) == -1); // karolar da yer degistirdi

    // 3) OtherSide: oyuncu ayni yerin aynadaki karsiligina gecer, bir daha cagirinca geri doner
    CHECK(WriteFile_("rooms/salon.mag", room) && WriteFile_("rooms/koridor_oteki.mag", "MAG_LAYOUT 1\nmirror_of @room.koridor\n"));
    EdStop();
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.koridor")) && EdPlay(1280, 720) && Steps(3));
    CHECK(Player(200, 300) && Steps(1));
    mag_direction = 1;
    CHECK(OtherSide() && Steps(90) && Here() == MAG_ROOM_BASE - MagContentOrdinal("@room.koridor_oteki", MAG_CONTENT_ROOM));
    CHECK(fabsf(mag_player.x - (1280 - 200 - mag_player.width)) < 1 && fabsf(mag_player.y - 300) < 1 && mag_direction == 2);
    CHECK(OtherSide() && Steps(90) && Here() == MAG_ROOM_BASE - MagContentOrdinal("@room.koridor", MAG_CONTENT_ROOM));
    CHECK(fabsf(mag_player.x - 200) < 1 && mag_direction == 1);
    EdStop();

    // 4) Editor: oteki yuz acilmis haliyle duzenlenir, dosyada yalniz farklar durur
    CHECK(WriteFile_("rooms/salon_oteki.mag", "MAG_LAYOUT 1\nmirror_of @room.salon\n# farklar\n"));
    const int other = EdFindAsset("@room.salon_oteki"), salon = EdFindAsset("@room.salon");
    CHECK(EdOpenRoom(other) && !strcmp(ed.mirror, "room.salon") && PropNo("dolap") >= 0 && ed.doc.props[PropNo("dolap")].x == 1016);
    CHECK(!EdDirty() && EdMove(PropNo("dolap"), 900, 320) && EdSave());
    CHECK(Raw("@room.salon_oteki") && Line("mirror_of @room.salon") && Line("prop dolap 900 320 64 24 445566") && Line("# farklar"));
    CHECK(Lines("prop") == 1 && !Lines("without") && !Lines("room") && !Lines("tiles") && !Lines("door"));
    EdSelect(PropNo("kutu"));
    CHECK(EdDelete() && EdSave() && Raw("@room.salon_oteki") && Line("without kutu") && Lines("without") == 1 && Lines("prop") == 1);
    CHECK(Open("@room.salon_oteki") && !strstr(text, "kutu"));
    CHECK(EdLvAppend("darkness 60") && EdSave() && Raw("@room.salon_oteki"));
    // asil odadaki degisiklik gelir, farklar kalir
    CHECK(EdOpenRoom(salon) && !ed.mirror[0] && EdMove(PropNo("dolap"), 300, 300) && EdLvSetPropScale("dolap", 1.5f) && EdSave());
    CHECK(Open("@room.salon_oteki") && Line("prop dolap 900 320 64 24 445566") && Line("set dolap scale 1.5"));
    // asil odada ad degisir: fark da yeni adla surer; silinince farki da gider
    CHECK(EdLvRename("dolap", "gardirop") && EdSave() && Raw("@room.salon_oteki"));
    CHECK( Line("prop gardirop 900 320 64 24 445566") && !strstr(text, "dolap"));
    CHECK(Open("@room.salon_oteki") && Lines("prop gardirop") == 1 && EdLvRename("kutu", "sandik") && EdSave() && Raw("@room.salon_oteki") && Line("without sandik"));
    EdSelect(PropNo("gardirop"));
    CHECK(EdDelete() && EdSave() && Raw("@room.salon_oteki") && !Lines("prop") && Line("without sandik") && !strstr(text, "gardirop"));
    // oteki yuzde kapi kaldirmak yalniz orada
    CHECK(EdRoomDropDoors(other, EdFindAsset("@room.koridor_oteki")) == 2 && Raw("@room.salon_oteki") && Lines("without door") == 2);
    CHECK(Open("@room.salon_oteki") && !Lines("door") && Open("@room.salon") && Lines("door") == 2);
    // dosyada elle silinen fark geri gelir; kendi olayi, konusmasi ve bagimsiz yapma
    CHECK(EdOpenRoom(other) && EdLvAppend("on lamba use DolapAc") && EdSave() && Raw("@room.salon_oteki") && Line("on lamba use DolapAc"));
    EdScanUses(salon);
    CHECK(ed_use_blocking > 0); // asil oda silinemez
    CHECK(EdOtherSideNew(salon, false) >= 0); // ikinci oteki yuz: baska ad
    CHECK(EdFindAsset("@room.salon_oteki_2") >= 0 && Raw("@room.salon_oteki_2") && Line("mirror_of @room.salon") && EdOtherSideNew(EdFindAsset("@room.salon_oteki_2"), true) < 0);
    CHECK(EdOpenRoom(EdFindAsset("@room.salon_oteki")) && EdOtherSideFree(ed.asset) && !ed.mirror[0] && Raw("@room.salon_oteki") && !Lines("mirror_of") && Line("on lamba use DolapAc") &&
          Line("darkness 60") && Lines("tiles") == 1);
    CHECK(!EdOtherSideFree(ed.asset));

    fprintf(stderr, "PASS: %d checks; other side: flipped lines, own lines replace, without, twin doors, scene only, tiles, same picture in the mirror, OtherSide, edited as a room and saved as differences.\n", checks);
    return 0;
}
