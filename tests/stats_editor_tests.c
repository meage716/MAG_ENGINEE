// Eksikler 6, editor: statlar, hasar turleri ve yetenekler kod yazmadan. Hazir set, tabloda yazma, yeniden adlandirma
// (sablon, oda, ekran, betik, kural birlikte), kullanilan statin silinmemesi, yaratik panelinde stat, yetenek karti,
// "her odada" kurallar (yetenek, vurus isabet edince) ve bu kurallarin oyunda calismasi.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lru.status,ldb.status,Error(),MagRoomError());return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static void Click(ShRect r) {
    ShInput in = none;
    in.inside = true, in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static bool Seen(const char* key, int index) {
    ShRect r = ShFieldRect(ShId(key, index));
    return r.w > 6 && r.y > 0 && r.y + r.h <= (f32)target.height;
}
static bool Press(const char* key, int index) {
    if (!Seen(key, index)) return false;
    Click(ShFieldRect(ShId(key, index)));
    return true;
}
static bool Type(const char* key, int index, const char* text) { // alanin sag yarisina yaz
    if (!Seen(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    ShRect right = {r.x + r.w * 0.62f, r.y, 4, r.h};
    Click(right);
    ShInput in = none;
    in.inside = true, in.mx = right.x, in.my = right.y + right.h * 0.5f;
    in.select_all = true;
    Frame(&in);
    in.select_all = false, in.backspace = true;
    for (int i = 0; i < 40; ++i) Frame(&in);
    in.backspace = false;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0, in.enter = true;
    Frame(&in);
    Frame(&none);
    return true;
}
static bool Secenek(const char* key, int index, const char* item) {
    if (!Seen(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    Click((ShRect){r.x + r.w - 24, r.y, 8, r.h});
    if (!shf.popup) return false;
    int at = -1;
    for (int i = 0; i < shf.count && at < 0; ++i)
        if (!strcmp(shf.items[i], item)) at = i;
    if (at < 0) return false;
    ShInput in = none; // uzun liste: teker
    in.inside = true, in.mx = shf.box.x + 20, in.my = shf.box.y + 20;
    for (int k = 0; k < 200 && (at < shf.scroll || at >= shf.scroll + shf.lines); ++k) in.wheel = at < shf.scroll ? 1.0f : -1.0f, Frame(&in);
    Frame(&none);
    Click(ShFieldRect(ShId("sh.menu", at)));
    return true;
}
static bool HasFile(const char* file, const char* needle) {
    wchar_t path[1024];
    static char text[262144];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle) != NULL;
}
static bool Write(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static int StatOf(const char* name) {
    for (int i = 0; i < ed.project.stat_count; ++i)
        if (!strcmp(ed.project.stats[i].name, name)) return i;
    return -1;
}
static void Data(int tab) {
    lv.mode = LV_MODE_DATA, ldb.tab = tab, ldb.scroll = 0;
    Frame(&none), Frame(&none);
}
static void Shot(const wchar_t* name) {
    u32* copy = malloc((size_t)target.width * (size_t)target.height * 4);
    if (!copy) return;
    for (int i = 0; i < target.width * target.height; ++i) copy[i] = ((u32*)target.memory)[i] | 0xFF000000u;
    AseSavePng(name, copy, target.width, target.height);
    free(copy);
}
static bool Steps(int n, int key) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        if (key >= 0 && !i) in.keys[key].is_down = in.keys[key].pressed = true;
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-stated-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    int start = EdFindAsset("@room.start");
    CHECK(start >= 0);
    char room[260];
    strcpy_s(room, sizeof(room), ed.project.entries[start].file);
    CHECK(Write(room, "MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 300 450\n"));
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.hayalet", "templates/hayalet.mag",
                            "MAG_TEMPLATE 1\nkind enemy\nsize 40 30\nmax_health 100\ndamage 10\nspeed 0\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.durum", "ui/durum.mag",
                            "MAG_SCREEN 1\ndesign 1280 720\ntext zirh 20 20 200 20 text=\"Zirh {STAT.zirh}\" size=1\ngauge guc 20 60 200 20 bind=ABILITY.girdap max=100\n", NULL) >= 0);
    CHECK(EdLvRoom(EdFindAsset("@room.start")));

    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT;
    sh.panels[SH_ROLE_LEVEL].preview = 300, sh.panels[SH_ROLE_LEVEL].side = 200;
    sh.selected_asset = EdFindAsset("@room.start");
    Frame(&none), Frame(&none);

    // 1) Hazir set ekrandan; ikinci kez hicbir sey eklemez.
    Data(4);
    CHECK(Press("stt.ready", 0) && ed.project.stat_count == 8 && ed.project.damage_count == 2);
    CHECK(HasFile("project.mag", "stat can 100 min 1 as health") && HasFile("project.mag", "damage fiziksel zirh"));
    CHECK(EdStatReadySet() == 0);
    Data(4);
    Shot(L"stat-tablo.png");
    // 2) Tabloda yaz: baslangic, gorev; sira korunur.
    int zirh = StatOf("zirh");
    CHECK(zirh == 2 && Type("stt.start", zirh * 4, "20") && ed.project.stats[zirh].start == 20 && StatOf("zirh") == 2);
    CHECK(Secenek("stt.role", zirh, "Vuruş menzili (%)") && ed.project.stats[zirh].role == MAG_ROLE_REACH);
    CHECK(Secenek("stt.role", zirh, "—") && ed.project.stats[zirh].role == 0);
    CHECK(Press("stt.add", 0) && ed.project.stat_count == 9 && !strcmp(ed.project.stats[8].name, "stat_1"));
    CHECK(Type("stt.name", 8, "yuk") && StatOf("yuk") == 8);
    CHECK(!EdStatRename(ED_ST_STAT, 8, "damage") && !EdStatRename(ED_ST_STAT, 8, "Buyuk Ad") && !EdStatRename(ED_ST_STAT, 8, "zirh"));
    CHECK(Press("dmg.add", 0) && ed.project.damage_count == 3 && Type("dmg.name", 2, "yildirim") && !strcmp(ed.project.damages[2].name, "yildirim"));
    CHECK(Secenek("dmg.res", 2, "direnc") && !strcmp(ed.project.damages[2].resist_name, "direnc"));

    // 3) Yaratik: panelde proje statlari ve hasar turu (sablonda), yaratikta fark.
    CHECK(EdDbSet(EdFindAsset("@template.hayalet"), "zirh", "50") && EdDbSet(EdFindAsset("@template.hayalet"), "damage_type", "yildirim"));
    CHECK(!EdDbSet(EdFindAsset("@template.hayalet"), "damage_type", "yok"));
    CHECK(EdLvRoom(EdFindAsset("@room.start")));
    CHECK(EdPlaceSpawn(EdFindAsset("@template.hayalet"), 420, 420) >= 0 && EdPlaceSpawn(EdFindAsset("@template.hayalet"), 520, 420) >= 0 &&
          EdPlaceSpawn(EdFindAsset("@template.hayalet"), 640, 420) >= 0 && EdLvSave());
    EdStructureRefresh();
    CHECK(ed_spawn_count == 3);
    lv.mode = LV_MODE_OBJECTS;
    lo.sel_kind = LO_SEL_SPAWN, lo.sel = 1;
    Frame(&none), Frame(&none);
    {
        bool found = false;
        for (f32 y = 0; y <= li.content + 60 && !found; y += 40) {
            li.scroll = y;
            Frame(&none), Frame(&none);
            found = Seen("lt.zirh", 0);
        }
        CHECK(found && Type("lt.zirh", 0, "75"));
        Shot(L"stat-yaratik.png");
        CHECK(EdLvSave() && HasFile(room, "zirh=75"));
        CHECK(Seen("lt.stats", 0) || (li.scroll += 200, Frame(&none), Frame(&none), Seen("lt.stats", 0)));
        CHECK(Press("lt.stats", 0));
        Frame(&none);
        CHECK(lv.mode == LV_MODE_DATA && ldb.tab == 4);
    }

    // 4) Yetenek karti: ad, tus, bekleme, hak; Kural yaz -> her odada kural.
    Data(5);
    CHECK(Press("abl.add", 0) && ed.project.ability_count == 1 && Type("abl.name", 0, "girdap") && !strcmp(ed.project.abilities[0].name, "girdap"));
    CHECK(Secenek("abl.key", 0, "Q") && ed.project.abilities[0].key == KEY_Q);
    CHECK(Type("abl.cool", 0, "2000") && fabsf(ed.project.abilities[0].cooldown - 2) < 0.001f);
    CHECK(Type("abl.char", 0, "2") && ed.project.abilities[0].charges == 2);
    CHECK(Secenek("abl.cost", 0, "stamina") && ed.project.abilities[0].cost == 1);
    CHECK(HasFile("project.mag", "ability girdap key q cooldown 2 charges 2 cost stamina 1"));
    CHECK(Secenek("abl.cost", 0, "(bedelsiz)") && !ed.project.abilities[0].cost);
    Shot(L"yetenek-kart.png");
    CHECK(Press("abl.rule", 0) && lv.mode == LV_MODE_RULES && ed_rule_count == 1);
    Frame(&none), Frame(&none);
    CHECK(lru.sel == 0 && !strcmp(ed_rules[0].room, "player") && !strcmp(ed_rules[0].object, "girdap"));
    CHECK(!strcmp(ed.project.abilities[0].event, "Kural_player_girdap_ability") && HasFile("main.magc", "event Kural_player_girdap_ability()"));
    // Eylemi listeden sec: cevreye vur, sersemlet, sicrat, guclendir, stata ekle.
    CHECK(Secenek("ru.a.k", 0, "Çevreye vur") && !strcmp(ed_rules[0].act[0].kind, "around") && ed_rules[0].act[0].n == 120 && ed_rules[0].act[0].m == 10);
    CHECK(Type("ru.a.n", 0, "160") && ed_rules[0].act[0].n == 160 && Type("ru.a.n", 1, "30") && ed_rules[0].act[0].m == 30);
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 1, "Sersemlet") && !strcmp(ed_rules[0].act[1].arg, "@hits") && ed_rules[0].act[1].n == 500);
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 2, "Vuruşu sıçrat") && ed_rules[0].act[2].n == 3 && ed_rules[0].act[2].m == 10);
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 3, "Oyuncuyu güçlendir") && Secenek("ru.a.a", 3, "hiz") && !strcmp(ed_rules[0].act[3].arg, "hiz"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 4, "Stata ekle") && Secenek("ru.a.a", 4, "yuk"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 5, "Savur (eksi: çek)") && Secenek("ru.a.a", 5, "Son vurulanlar"));
    CHECK(HasFile("main.magc", "HitCircle(") && HasFile("main.magc", "NextTarget(") && HasFile("main.magc", "Boost(PLAYER, STAT_HIZ, 30, 3000"));
    Shot(L"yetenek-kural.png");
    CHECK(shu.overflow == 0);
    // Vurus isabet edince (her odada): dizinin ucuncu vurusunda can ver.
    int hit = EdRuleNew("player", "hit");
    CHECK(hit >= 0 && HasFile("project.mag", "on player hit Kural_player_player_hit"));
    strcpy_s(ed_rules[hit].act[0].kind, 12, "statadd"), strcpy_s(ed_rules[hit].act[0].arg, 64, "yuk"), ed_rules[hit].act[0].n = 7;
    CHECK(EdRuleCommit());
    {
        EdRulesLoad();
        CHECK(ed_rule_count == 2 && ed_rules[0].acts == 6 && ed_rules[0].act[0].n == 160 && ed_rules[0].act[0].m == 30 && !strcmp(ed_rules[0].act[5].arg, "@hits"));
    }

    // 5) Yeniden adlandirma her yerde: sablon, oda farki, hasar turu, ekran, betik, kural.
    {
        wchar_t path[1024];
        static char text[262144];
        CHECK(MagEditorAssetPath("main.magc", path, 1024) && EdRead(path, text, sizeof(text)));
        strcat_s(text, sizeof(text), "\nevent ZirhOku() { int n = 0; for (int i = 0; i < 3; ++i) { ++n; } if (Get(PLAYER, STAT_ZIRH) > n) { Say(\"kalin\"); } }\n");
        CHECK(EdWriteText(path, text));
        CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdProjectAppend("value yildirim_say"));
        mag_project = ed.project;
        CHECK(EdStatRename(ED_ST_STAT, StatOf("zirh"), "kabuk"));
        CHECK(HasFile("project.mag", "stat kabuk 20") && HasFile("project.mag", "damage fiziksel kabuk") && !HasFile("project.mag", " zirh"));
        CHECK(HasFile("templates/hayalet.mag", "kabuk 50") && HasFile(room, "kabuk=75") && !HasFile(room, "zirh="));
        CHECK(HasFile("ui/durum.mag", "{STAT.kabuk}") && HasFile("ui/durum.mag", "bind=ABILITY.girdap") && HasFile("ui/durum.mag", "text zirh 20") && HasFile("main.magc", "STAT_KABUK") && !HasFile("main.magc", "STAT_ZIRH"));
        CHECK(EdStatRename(ED_ST_DAMAGE, 2, "elektrik") && HasFile("templates/hayalet.mag", "damage_type elektrik") && HasFile("project.mag", "value yildirim_say"));
        CHECK(EdStatRename(ED_ST_STAT, StatOf("yuk"), "gerilim") && EdRulesLoad() && !strcmp(ed_rules[0].act[4].arg, "gerilim") && HasFile("main.magc", "Add(PLAYER, STAT_GERILIM, 5)"));
        CHECK(EdStatRename(ED_ST_ABILITY, 0, "firtina") && EdRulesLoad() && !strcmp(ed_rules[0].object, "firtina") && HasFile("ui/durum.mag", "bind=ABILITY.firtina"));
        CHECK(!strcmp(ed.project.abilities[0].event, "Kural_player_firtina_ability") && HasFile("main.magc", "event Kural_player_firtina_ability()") && !HasFile("main.magc", "girdap"));
        // Kullanilan silinmez, yerini soyler; kullanilmayan silinir.
        CHECK(!EdStatDelete(ED_ST_STAT, StatOf("kabuk")) && strstr(ed.error, "kabuk") && strstr(ed.error, ":"));
        EdJournalBreak(); // pencerede her islem ayri bir geri alma adimi
        CHECK(EdStatDelete(ED_ST_STAT, StatOf("can_calma")) && StatOf("can_calma") < 0);
        CHECK(EdUndoAll(false) && HasFile("project.mag", "stat can_calma"));
    }

    // 6) Oyunda: Q ile uc dusman vurulur, sersemler, oyuncu hizlanir; project_check temiz.
    CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdLvSave());
    CHECK(ShPvStartAt(room, true, 480, 460));
    CHECK(!Error()[0] && Steps(3, -1) && Get(PLAYER, X) > 100);
    {
        int a = Find(ed_spawns[0].name), b = Find(ed_spawns[1].name), c = Find(ed_spawns[2].name);
        CHECK(a >= 0 && b >= 0 && c >= 0 && Get(b, HEALTH) == 100 && Get(b, MAG_STAT_BASE + StatOf("kabuk")) == 75 && Get(a, MAG_STAT_BASE + StatOf("kabuk")) == 50);
        CHECK(AbilityCharges(0) == 2);
        CHECK(Steps(2, KEY_Q) && !Error()[0]);
        CHECK(AbilityCharges(0) == 1);
        CHECK(Get(a, HEALTH) < 100 && Get(b, HEALTH) < 100);
        CHECK(Get(a, STUNNED) == 1 && Stat(PLAYER, MAG_STAT_BASE + StatOf("hiz")) == 130 && Get(PLAYER, MAG_STAT_BASE + StatOf("gerilim")) == 5);
    }
    static MagProjectReport report;
    MagCheckProject(&report, stderr);
    CHECK(!report.errors);

    // 7) Kural silinince baglar kalkar.
    CHECK(EdRulesLoad() && EdRuleDelete(1) && !HasFile("project.mag", "on player"));
    CHECK(EdRuleDelete(0) && !ed.project.abilities[0].event[0] && !HasFile("main.magc", "@rule"));
    printf("PASS stats_editor (%d checks)\n", checks);
    return 0;
}
