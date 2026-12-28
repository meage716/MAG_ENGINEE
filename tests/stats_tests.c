// Eksikler 6: statlar, hasar turleri, guclenmeler, sersemletme, savurma, teslim olma, yetenekler. Tanimlar project.mag'de;
// oyun yalniz .magc ile yazilir. Direnc formulu, can calma, hiz ve menzil statlari, ON_HIT / ON_SURRENDER, 'hits'
// koleksiyonu, sicrayan vurus, tusla calisan yetenek (bedel, bekleme, hak), sablonda stat, dusman vurus ayarlari,
// ekranda {STAT.x} {ABILITY.x}, tam ve tasinabilir kayit, geri sarma, hatali satirlar.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagSaveError());return 1;}}while(0)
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
        if (key == 'q' && !i) in.keys[KEY_Q].pressed = in.keys[KEY_Q].is_down = true;
        if (key == 'r' && !i) in.keys[KEY_R].pressed = in.keys[KEY_R].is_down = true;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool Click(f32 x, f32 y) { // dunyada (x, y)'ye nisan alip vur
    GameInput in = {0};
    f32 zoom = MagCameraZoom();
    in.mouse_x = (x - MagRenderCameraX()) * zoom;
    in.mouse_y = (y - MagRenderCameraY()) * zoom;
    in.mouse_press_x = in.mouse_x, in.mouse_press_y = in.mouse_y;
    in.mouse_inside = in.mouse_press_inside = in.focused = true;
    in.mouse_left.pressed = in.mouse_left.is_down = true;
    return Engine_Step(&in);
}
static i64 Value_(const char* name) {
    return MagValue(MagGameValueId(name) - MAG_STATE_LIMIT);
}
static int StatId(const char* name) {
    return MAG_STAT_BASE + MagStatByName(name);
}
static int Life(const char* name) {
    return (int)Get(Find(name), HEALTH);
}
static bool Near(f32 a, f32 b) {
    return fabsf(a - b) < 0.01f;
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
static bool Lines(const char* extra) { // proje satirlari gecerli mi
    static char text[4096];
    static MagProject p;
    sprintf_s(text, sizeof(text), "MAG_PROJECT 1\nroom room.a rooms/a.mag\nvalue yuk\n%s", extra);
    memset(&p, 0, sizeof(p));
    bool ok = MagParseProject(text, &p);

    return ok;
}
int main(void) {
    int checks = 0;
    // 0) Satir denetimi.
    CHECK(Lines("stat zirh 5\ndamage fiziksel zirh\nability perde key q cooldown 10 cost yuk 15 event Perde\n"));
    CHECK(Lines("damage ates ates_direnci\nstat ates_direnci 0 min -50 max 200\n")); // sira onemsiz
    CHECK(!Lines("stat Zirh 5\n") && !Lines("stat zirh\n") && !Lines("stat zirh 5 min 6\n") && !Lines("stat zirh 5 as yok\n"));
    CHECK(!Lines("stat health 5\n") && !Lines("stat a 1 as haste\nstat b 1 as haste\n") && !Lines("stat a 1\nstat a 2\n"));
    CHECK(!Lines("damage ates yok\n") && !Lines("damage a\ndamage a\n") && !Lines("ability a cost yok 3\n") && !Lines("ability a key yok\n"));
    CHECK(!Lines("ability a charges 0\n") && !Lines("ability a cooldown -1\n") && !Lines("ability a hiz 3\n") && Lines("ability a cost stamina 3 locked\n"));
    CHECK(MagKeyByName("q") == KEY_Q && MagKeyByName("space") == KEY_SPACE && MagKeyByName("right_mouse") == KEY_MOUSE_RIGHT && MagKeyByName("yok") < 0);

    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-stats-%lu", base, GetCurrentProcessId());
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
    CHECK(EdAddGameName("yuk", false) && EdAddGameName("vurus", false) && EdAddGameName("hedef", false) && EdAddGameName("teslim", false) &&
          EdAddGameName("perde_sayisi", false) && EdAddGameName("sicrama", false) && EdAddGameName("yarali", false));
    {
        static u32 px[32 * 8];
        for (int i = 0; i < 32 * 8; ++i) px[i] = 0xFF66CCFF;
        swprintf_s(png, 1200, L"%ls\\isin.png", folder);
        CHECK(AseSavePng(png, px, 32, 8) && EdImportImage(png, "isin") >= 0);
    }
    { // tanimlar
        static char text[65536];
        FILE* f = NULL;
        CHECK(_wfopen_s(&f, manifest, L"rb") == 0 && f);
        text[fread(text, 1, sizeof(text) - 1, f)] = 0;
        fclose(f);
        strcat_s(text, sizeof(text),
                 "stat can 100 as health\nstat guc 20 as damage\nstat zirh 0 min -100 max 500\nstat ates_direnci 0\n"
                 "stat hareket 100 as speed\nstat saldiri_hizi 100 as attack_speed\nstat menzil 100 as reach\nstat acele 0 as haste\n"
                 "stat can_calma 0 as lifesteal\n"
                 "damage fiziksel zirh\ndamage ates ates_direnci\n"
                 "ability perde key q cooldown 2 cost yuk 15 event Perde\nability atis key r cooldown 1 charges 3 event Atis\n"
                 "ability kapali cooldown 1 locked\n");
        CHECK(WriteFile_("project.mag", text));
    }
    CHECK(EdOpenProject(manifest));
    CHECK(ed.project.stat_count == 9 && ed.project.damage_count == 2 && ed.project.ability_count == 3);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 200\nspeed 0\nzirh 100\nates_direnci 25\ndamage 10\ndamage_type ates\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.insan", "templates/insan.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nhealth 50\nspeed 0\nsurrender 1\nattack_range 200\nattack_windup 0.2\nattack_delay 0.5\n",
                            NULL) >= 0);
    // B: uzaga vuran insan; C: bos oda
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.insan", "rooms/insan.mag",
                            "MAG_LAYOUT 1\nroom 1200 700 222B32 200 300\nspawn insan 340 320 @template.insan\non insan surrender Teslim\n", NULL) >= 0);
    int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    CHECK(WriteFile_(ed.project.entries[room].file,
                     "MAG_LAYOUT 1\nroom 1600 900 222B32 400 400\nspawn k1 470 420 @template.kurt\nspawn k2 620 420 @template.kurt\n"
                     "spawn k3 770 420 @template.kurt\nspawn k4 1400 420 @template.kurt zirh=0\nprop kasa 300 700 40 30 AA8855\nbreak kasa 5\n"));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "void Start() { On(PLAYER, ON_HIT, Vurdu); }\n"
                     "void Game() { PlayerControl(); Fight(); }\n"
                     "event Vurdu() { Add(GAME, VURUS, 1); foreach (o in hits) { Add(GAME, HEDEF, 1); }\n"
                     "  object son = PLAYER; int adim = 0; foreach (o in hits) { son = o; }\n"
                     "  while (adim < 2) { object o2 = NextTarget(son, 200); if (Exists(o2)) { Strike(PLAYER, o2, 40, DAMAGE_ATES); Beam(\"@image.isin\", son, o2, 100); son = o2; Add(GAME, SICRAMA, 1); } adim = adim + 1; } }\n"
                     "event Teslim() { Add(GAME, TESLIM, 1); }\n"
                     "event Perde() { Add(GAME, PERDE_SAYISI, 1); Boost(PLAYER, DAMAGE_TAKEN, -50, 1000, 7); }\n"
                     "event Atis() { HitCircle(Get(PLAYER, X), Get(PLAYER, Y), 500, 10); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    TimeTools(true);
    CHECK(Steps(3, 0) && !MagRoomError()[0] && !Error()[0]);

    // 1) Baslangic degerleri; gorevli statlar motorun ozelligiyle ayni.
    int zirh = StatId("zirh"), guc = StatId("guc"), can = StatId("can"), hiz = StatId("hareket");
    CHECK(Get(PLAYER, can) == 100 && Get(PLAYER, MAX_HEALTH) == 100 && Get(PLAYER, guc) == 20 && Get(PLAYER, DAMAGE) == 20 && Get(PLAYER, hiz) == 100);
    CHECK(Set(PLAYER, guc, 30) && Get(PLAYER, DAMAGE) == 30 && Set(PLAYER, DAMAGE, 20) && Get(PLAYER, guc) == 20);
    CHECK(Get(Find("k1"), zirh) == 100 && Get(Find("k4"), zirh) == 0 && Get(Find("k1"), StatId("ates_direnci")) == 25 && Get(Find("k1"), DAMAGE_TYPE) == 2);
    CHECK(Set(PLAYER, zirh, 9999) && Get(PLAYER, zirh) == 500 && Set(PLAYER, zirh, 0) && Set(PLAYER, can, 120) && Get(PLAYER, HEALTH) == 120 && Set(PLAYER, can, 100) && Get(PLAYER, HEALTH) == 100);
    CHECK(!Set(Find("kasa"), zirh, 5) && Get(Find("kasa"), zirh) == 0);

    // 2) Hasar: 100 zirh yarisi; tur 'ates' direnci 25 -> %80; eksi zirh arttirir; ham Damage dirence bakmaz.
    CHECK(Strike(PLAYER, Find("k1"), 40, 0) == 20 && Life("k1") == 180 && Strike(PLAYER, Find("k1"), 40, 2) == 32 && Life("k1") == 148);
    CHECK(Set(Find("k1"), zirh, -100) && Strike(PLAYER, Find("k1"), 40, 1) == 60 && Life("k1") == 88 && Set(Find("k1"), zirh, 100));
    CHECK(Damage(Find("k1"), 10) && Life("k1") == 78 && Set(Find("k1"), DAMAGE_TAKEN, 0) && Strike(PLAYER, Find("k1"), 40, 0) == 0 && Set(Find("k1"), DAMAGE_TAKEN, 100));
    CHECK(Set(Find("k1"), HEALTH, 200) && Strike(PLAYER, Find("kasa"), 3, 0) == 3 && Strike(PLAYER, 999999, 3, 0) == 0 && Strike(PLAYER, Find("k1"), 3, 9) == 0);
    // Can calma: kusurat birikir.
    CHECK(Set(PLAYER, HEALTH, 50) && Set(PLAYER, StatId("can_calma"), 5) && Strike(PLAYER, Find("k4"), 10, 0) == 10 && Get(PLAYER, HEALTH) == 50 &&
          Strike(PLAYER, Find("k4"), 10, 0) == 10 && Get(PLAYER, HEALTH) == 51 && Set(PLAYER, StatId("can_calma"), 0) && Set(PLAYER, HEALTH, 100));

    // 3) Guclenme: ayni kaynak yenilenir, baska kaynak toplanir, sure biter; hiz statiyla birlikte yuruyusu etkiler.
    CHECK(Boost(PLAYER, DAMAGE, 50, 500, 1) && Stat(PLAYER, DAMAGE) == 30 && Boost(PLAYER, guc, 50, 500, 1) && Stat(PLAYER, DAMAGE) == 30);
    CHECK(Boost(PLAYER, DAMAGE, 25, 0, 2) && Stat(PLAYER, guc) == 35 && Get(PLAYER, DAMAGE) == 20 && Steps(40, 0) && Stat(PLAYER, DAMAGE) == 25);
    CHECK(Boost(PLAYER, DAMAGE, 0, 0, 2) && Stat(PLAYER, DAMAGE) == 20 && mag_boost_count == 0 && !Boost(PLAYER, X, 10, 100, 1) && !Boost(Find("kasa"), SPEED, 10, 100, 1) &&
          !Boost(PLAYER, can, 10, 100, 1));
    {
        CHECK(Place(PLAYER, 200, 100) && Steps(1, 0));
        f32 x0 = mag_player.x;
        CHECK(Steps(30, 'd'));
        f32 plain = mag_player.x - x0;
        CHECK(Set(PLAYER, hiz, 150) && Boost(PLAYER, SPEED, 100, 0, 1) && Place(PLAYER, 200, 100) && Steps(1, 0));
        x0 = mag_player.x;
        CHECK(Steps(30, 'd') && fabsf(mag_player.x - x0 - plain * 3) < 2 && Near(Stat(PLAYER, hiz), 300));
        CHECK(Set(PLAYER, hiz, 100) && Boost(PLAYER, SPEED, 0, 0, 1));
        // Sersem oyuncu yurumez.
        CHECK(Stun(PLAYER, 300) && Get(PLAYER, STUNNED) == 1 && Place(PLAYER, 200, 100));
        x0 = mag_player.x;
        CHECK(Steps(10, 'd') && mag_player.x == x0 && Steps(20, 'd') && mag_player.x > x0 && Get(PLAYER, STUNNED) == 0);
    }

    // 4) Vurus: ON_HIT, hits, sicrama (k2 ve k3), isin. Olayin icindeki Strike yeniden ON_HIT calistirmaz.
    CHECK(Place(PLAYER, 400, 400) && Steps(2, 0));
    int l2 = Life("k2"), l3 = Life("k3");
    i64 v0 = Value_("vurus");
    CHECK(Click(Get(Find("k1"), X) + 10, Get(Find("k1"), Y)) && Steps(30, 0));
    fprintf(stderr, "vurus %lld hedef %lld sicrama %lld k1 %d k2 %d->%d k3 %d->%d\n", Value_("vurus"), Value_("hedef"), Value_("sicrama"), Life("k1"), l2, Life("k2"), l3, Life("k3"));
    CHECK(Value_("vurus") == v0 + 1 && Value_("hedef") == 1 && Value_("sicrama") == 2);
    CHECK(Life("k1") == 190 && Life("k2") == l2 - 32 && Life("k3") == l3 - 32); // 20 x 100/200; 40 x 100/125
    CHECK(HitCircle(Get(Find("k2"), X), Get(Find("k2"), Y), 60, 0) == 1 && Collection(COLLECTION_HITS) == 1 && CollectionAt(COLLECTION_HITS, 0) == Find("k2"));
    CHECK(NextTarget(Find("k2"), 40) == -1 && Life("k2") == l2 - 32);

    // 5) Dusman: sersemletme, savurma, cekme.
    {
        int k = Find("k3");
        f32 x = Get(k, X);
        CHECK(Stun(k, 500) && Get(k, STUNNED) == 1 && Knockback(k, PLAYER, 60) && Steps(12, 0) && Get(k, X) > x + 55 && Get(k, X) < x + 61);
        CHECK(Steps(25, 0) && Get(k, STUNNED) == 0 && Knockback(k, PLAYER, -60) && Steps(12, 0) && fabsf(Get(k, X) - x) < 2);
        CHECK(!Stun(k, 0) && !Stun(Find("kasa"), 100) && !Knockback(k, k, 5) && !Beam("@image.yok", PLAYER, k, 100) && !Beam("@image.isin", PLAYER, k, 0));
        ClearError();
        CHECK(Beam("@image.isin", PLAYER, k, 100) && mag_beam_count == 1 && Steps(8, 0) && mag_beam_count == 0);
        mag_stun_again = 5000;
        CHECK(Stun(k, 400) && Steps(26, 0) && Get(k, STUNNED) == 0 && Stun(k, 400) && Steps(14, 0) && Get(k, STUNNED) == 0);
        mag_stun_again = 0;
        mag_enemies[MagObjectIndex(k)].stun_again = 0;
    }

    // 6) Yetenek: tus, bedel, bekleme, hak; kapali yetenek acilir; acele statiyla bekleme kisalir.
    int perde = MagAbilityByName("perde"), atis = MagAbilityByName("atis"), kapali = MagAbilityByName("kapali");
    CHECK(AbilityCharges(perde) == 1 && AbilityCharges(atis) == 3 && AbilityCharges(kapali) == 0 && !UseAbility(kapali));
    CHECK(Steps(3, 'q') && Value_("perde_sayisi") == 0 && AbilityTime(perde) == 0); // yuk yok
    CHECK(Set(GAME, MagGameValueId("yuk"), 20) && Steps(1, 'q') && Value_("perde_sayisi") == 1 && Value_("yuk") == 5 && AbilityCharges(perde) == 0);
    CHECK(AbilityTime(perde) > 1900 && AbilityTime(perde) <= 2000 && Near(Stat(PLAYER, DAMAGE_TAKEN), 50));
    CHECK(Set(GAME, MagGameValueId("yuk"), 20) && Steps(1, 'q') && Value_("perde_sayisi") == 1);
    {
        char word[64];
        CHECK(MagScreenWord("ABILITY.perde.time", word, sizeof(word)) && !strcmp(word, "2") && MagScreenWord("ABILITY.atis.charges", word, sizeof(word)) &&
              !strcmp(word, "3") && MagScreenWord("STAT.guc", word, sizeof(word)) && !strcmp(word, "20") && MagScreenRead("ABILITY.perde") < 10 &&
              MagScreenBind("STAMINA") && !MagScreenBind("STAT.") && MagScreenRead("ABILITY.atis") == 100);
    }
    CHECK(Steps(125, 0) && AbilityCharges(perde) == 1 && AbilityTime(perde) == 0 && Near(Stat(PLAYER, DAMAGE_TAKEN), 100));
    int before = Life("k1");
    CHECK(Steps(2, 'r') && Steps(2, 'r') && Steps(2, 'r') && AbilityCharges(atis) == 0 && !UseAbility(atis) && Life("k1") == before - 15);
    CHECK(Steps(60, 0) && AbilityCharges(atis) == 1 && AbilityGive(atis, 9) && AbilityCharges(atis) == 3 && AbilityTime(atis) == 0);
    CHECK(Set(PLAYER, StatId("acele"), 100) && UseAbility(atis) && AbilityTime(atis) == 500 && Set(PLAYER, StatId("acele"), 0));
    CHECK(SetAbility(kapali, true) && AbilityCharges(kapali) == 1 && UseAbility(kapali) && SetAbility(kapali, false) && !SetAbility(99, true));
    CHECK(Bind(INPUT_LEFT + MAG_ABILITY_SLOT, KEY_F) && BoundKey(INPUT_LEFT + MAG_ABILITY_SLOT) == KEY_F && Bind(INPUT_LEFT + MAG_ABILITY_SLOT, KEY_Q));

    // 7) Tam kayit ve tasinabilir kayit statlari, yetenekleri, guclenmeyi geri getirir.
    CHECK(Set(PLAYER, zirh, 33) && Boost(PLAYER, DAMAGE, 40, 0, 3) && UseAbility(atis) && Steps(2, 0) && SaveGame("statlar") && Pump());
    int time_left = AbilityTime(atis), hak = AbilityCharges(atis);
    CHECK(Set(PLAYER, zirh, 0) && Boost(PLAYER, DAMAGE, 0, 0, 3) && Steps(30, 0) && LoadGame("statlar") && Pump() && Steps(1, 0));
    CHECK(Get(PLAYER, zirh) == 33 && Stat(PLAYER, DAMAGE) == 28 && AbilityCharges(atis) == hak && abs(AbilityTime(atis) - time_left) < 40);
    {
        size_t n = 0;
        char* text = MagPortableWrite(&n);
        CHECK(text && strstr(text, "stat zirh 33") && strstr(text, "ability atis 1 0") && strstr(text, "ability kapali 0 1") && !strstr(text, "stat guc"));
        free(text);
    }
    // Geri sarma: ayni an, ayni statlar.
    CHECK(Set(PLAYER, zirh, 77) && Steps(30, 0) && Get(PLAYER, zirh) == 77);
    CHECK(Set(PLAYER, zirh, 33) && Boost(PLAYER, DAMAGE, 0, 0, 3));

    // 8) Teslim olan insan: cani bitince olmez, vurmaz, vurulmaz; uzaktan vurur (attack_range 200, windup 0.2).
    CHECK(GoRoom("room.insan"));
    int insan = Find("insan");
    CHECK(insan >= 0 && Get(insan, ATTACK_RANGE) == 200 && Near(Get(insan, ATTACK_WINDUP), 0.2f) && Get(insan, SURRENDER) == 1);
    CHECK(Set(PLAYER, zirh, 0) && Set(PLAYER, HEALTH, 100));
    {
        int hits = mag_enemies[MagObjectIndex(insan)].hits;
        CHECK(Steps(20, 0) && Get(PLAYER, HEALTH) == 90 && mag_enemies[MagObjectIndex(insan)].hits == hits + 1); // 140 piksel uzaktan
    }
    CHECK(Set(PLAYER, zirh, 100) && Steps(60, 0) && Get(PLAYER, HEALTH) < 90 && fmodf(Get(PLAYER, HEALTH), 5) == 0); // zirh yariya indirir
    CHECK(Strike(PLAYER, insan, 500, 0) == 50 && Get(insan, SURRENDERED) == 1 && Get(insan, HEALTH) == 1 && Steps(2, 0) && Value_("teslim") == 1);
    int now = (int)Get(PLAYER, HEALTH);
    CHECK(Steps(120, 0) && Get(PLAYER, HEALTH) == now && Strike(PLAYER, insan, 500, 0) == 0 && Collection(COLLECTION_ENEMIES) == 0 && Value_("teslim") == 1);
    CHECK(SaveGame("teslim") && Pump() && LoadGame("teslim") && Pump() && Steps(1, 0) && Get(Find("insan"), SURRENDERED) == 1);
    CHECK(!Error()[0] && !MagRoomError()[0]);



    printf("PASS: %d checks, stats and abilities\n", checks);
    return 0;
}
