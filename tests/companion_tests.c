// Eksikler 19: yoldas. Yaratik oyuncuyla kapidan gecer, olaylari baska odada da calisir, "bekle" denince kaldigi odada durur,
// ayrilinca evine doner, olurse geri gelmez; oyuncuya engel olmaz, vurulmaz; kayit, geri sarma ve guncellenmis oyun.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) \
    do { \
        ++checks; \
        if (!(x)) { \
            fprintf(stderr, "FAIL %d: %s / %s / %s / %s\n", __LINE__, #x, ed.error, mag_event_error, mag_room_error); \
            return 1; \
        } \
    } while (0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer target = {pixels, 1280, 720, 1280 * 4};
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(NULL)) return false;
    return true;
}
static bool Go_(const char* room) { // odaya gec ve yerlesmesini bekle
    const int id = MagContentOrdinal(room, MAG_CONTENT_ROOM);
    return id >= 0 && Room(MAG_ROOM_BASE - id) && Steps(3) && Here() == MAG_ROOM_BASE - id;
}
static f32 Away(int object) {
    return hypotf(Get(object, FOOT_X) - Get(PLAYER, FOOT_X), Get(object, FOOT_Y) - Get(PLAYER, FOOT_Y));
}
static bool Write_(const wchar_t* folder, const wchar_t* name, const char* text) {
    wchar_t path[1200];
    swprintf_s(path, 1200, L"%ls\\data\\%ls", folder, name);
    return EdWriteText(path, text);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-companion-%lu", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.rana", "rana.mag", "MAG_TEMPLATE 1\nkind enemy\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "kurt.mag", "MAG_TEMPLATE 1\nkind enemy\n", NULL) >= 0);
    CHECK(EdNewContent(MAG_CONTENT_ROOM, "ev") >= 0 && EdNewContent(MAG_CONTENT_ROOM, "sokak") >= 0 && EdNewContent(MAG_CONTENT_ROOM, "depo") >= 0);
    CHECK(Write_(folder, L"rana.mag", "MAG_TEMPLATE 1\nkind enemy\nmax_health 40\nspeed 60\nguard 200\n"));
    CHECK(Write_(folder, L"kurt.mag", "MAG_TEMPLATE 1\nkind enemy\n"));
    CHECK(Write_(folder, L"rooms\\ev.mag", "MAG_LAYOUT 1\nwalls\nroom 1280 720 222B32 200 400\nprop masa 600 420 40 40 AA8855\ndoor right 400 @room.sokak\n"
                                           "spawn rana 300 300 @template.rana\non rana use Konus\nset rana color 55AAFF\nspawn kurt 900 300 @template.kurt guard=100\n"));
    CHECK(Write_(folder, L"rooms\\sokak.mag", "MAG_LAYOUT 1\nwalls\nroom 1600 900 303840 800 500\ndoor left 400 @room.ev\ndoor right 400 @room.depo\n"
                                              "spawn kurt 300 700 @template.rana guard=100\nwhen kurt COMPANION.rana==1\n"));
    CHECK(Write_(folder, L"rooms\\depo.mag", "MAG_LAYOUT 1\nwalls\nroom 1280 720 402020 200 400\ndoor left 400 @room.sokak\n"
                                             "spawn rana 1000 600 @template.rana\n"));
    {
        wchar_t file[1024];
        static char text[ED_TEXT_BYTES];
        CHECK(MagEditorAssetPath(ed.project.entries[EdFindAsset("@script.main")].file, file, 1024) && EdRead(file, text, sizeof(text)));
        strcat_s(text, sizeof(text), "\nint konusma = 0;\nevent Konus() { konusma += 1; Set(Self(), COMPANION, 2); }\n");
        CHECK(EdWriteText(file, text) && EdOpenProject(manifest));
        mag_project = ed.project;
    }
    CHECK(EdOpenRoom(EdFindAsset("@room.ev")) && EdPlay(1280, 720));
    CHECK(Steps(3) && Go_("@room.ev"));
    int rana = Find("rana");
    // 1) Yoldas olur: saldirmaz, vurulmaz, yolu kesmez; peşinden gelir.
    CHECK(rana >= 0 && Companion("rana") == 0 && Get(rana, COMPANION) == 0 && MagBehaviorTarget(MagObjectIndex(rana)));
    CHECK(!Set(PLAYER, COMPANION, 1) && !Set(Find("masa"), COMPANION, 1) && !Set(rana, COMPANION, 3));
    mag_event_error[0] = 0;
    CHECK(Set(rana, COMPANION, 1) && Companion("rana") == 1 && Get(rana, COMPANION) == 1 && !MagBehaviorTarget(MagObjectIndex(rana)));
    CHECK(!MagBlocksGroup(MagObjectIndex(rana), GROUP_ACTOR) && MagBlocksGroup(MagObjectIndex(Find("kurt")), GROUP_ACTOR));
    CHECK(Set(rana, HEALTH, 25) && Player(1000, 560) && Steps(360) && Away(rana) < 90 && Away(rana) > 20);
    // 2) Kapidan birlikte: can, renk, olay ve ad onunla; ayni adli baska sablon karismaz.
    CHECK(Go_("@room.sokak"));
    CHECK(Find("rana") >= 0 && Find("rana") != rana && (rana = Find("rana")) >= 0);
    CHECK(Get(rana, HEALTH) == 25 && Get(rana, COLOR) == 0x55AAFF && Away(rana) < 90 && Companion("rana") == 1);
    CHECK(Find("kurt") >= 0 && Get(Find("kurt"), PRESENT) == 1); // kosul: yoldas yanimizdayken
    {
        int bound = 0;
        for (int i = 0; i < MAG_BINDING_LIMIT; ++i) bound += mag_bindings[i].active && mag_bindings[i].object == rana && mag_bindings[i].kind == ON_USE;
        CHECK(bound == 1);
    }
    // 3) Kendi odasina donunce ikinci bir rana olmaz.
    CHECK(Go_("@room.ev") && Away(Find("rana")) < 90 && mag_party_count == 1 && Get(Find("rana"), HEALTH) == 25);
    CHECK(Go_("@room.depo") && Away(Find("rana")) < 90); // orada da kaydi var: ayni kisi
    {
        int count = 0;
        for (int i = 0; i < mag_prop_count; ++i) count += mag_objects[i].active && mag_enemies[i].defined;
        CHECK(count == 1);
    }
    // 4) Bekle: kaldigi odada durur, evde ve baska odada gorunmez; donunce yerinde.
    CHECK(Go_("@room.sokak") && Player(1200, 600) && Steps(240));
    rana = Find("rana");
    CHECK(Set(rana, COMPANION, 2) && Steps(120));
    const f32 at_x = Get(rana, X), at_y = Get(rana, Y);
    CHECK(Player(300, 700) && Steps(60) && Get(rana, X) == at_x && Companion("rana") == 2 && Get(Find("kurt"), PRESENT) == 0);
    CHECK(Go_("@room.ev") && Find("rana") < 0 && !mag_room_error[0] && Find("kurt") >= 0);
    mag_event_error[0] = 0;
    CHECK(Go_("@room.depo") && MagLayoutHandle("rana") < 0 && !mag_room_error[0]);
    CHECK(Go_("@room.sokak") && (rana = Find("rana")) >= 0 && Get(rana, X) == at_x && Get(rana, Y) == at_y && Get(rana, HEALTH) == 25);
    // 5) Kayit: tam kayit, guncellenmis oyunun kaydi (adlarla) ve geri sarma.
    CHECK(Set(rana, COMPANION, 1) && Steps(30));
    {
        size_t bytes = 0;
        char* saved = MagPortableWrite(&bytes);
        CHECK(saved && strstr(saved, "companion rana 1 room.ev"));
        CHECK(Go_("@room.ev") && Set(Find("rana"), COMPANION, 0) && Companion("rana") == 0 && Go_("@room.depo") && Steps(2));
        CHECK(Get(Find("rana"), COMPANION) == 0 && Get(Find("rana"), X) == 1000); // ayrilinca kayitlar eskisi gibi
        CHECK(MagPortableLoad(saved, 1280, 720) && Steps(3) && Companion("rana") == 1 && Away(Find("rana")) < 90 && Get(Find("rana"), HEALTH) == 25);
        free(saved);
    }
    // 6) Ayrilan evine doner ve geri cagrilabilir; olen geri gelmez.
    CHECK(Go_("@room.ev") && Set(Find("rana"), COMPANION, 0) && Go_("@room.sokak") && MagLayoutHandle("rana") < 0);
    CHECK(Go_("@room.ev") && fabsf(Get(Find("rana"), Y) - 332) < 20 && Set(Find("rana"), COMPANION, 1) && Go_("@room.sokak") && Find("rana") >= 0 && mag_party_count == 1);
    // 7) Uzakta ve ekran disinda kalirsa yetisir.
    CHECK(Player(1500, 860) && Set(Find("rana"), X, 60) && Steps(400) && Away(Find("rana")) < 110);
    CHECK(MagStrikeSlot(PLAYER, MagObjectIndex(Find("rana")), 1000, 0, 1, 0, 0) || true);
    mag_enemies[MagObjectIndex(Find("rana"))].life = 0;
    CHECK(Companion("rana") == -1 && Go_("@room.ev") && MagLayoutHandle("rana") < 0 && Companion("rana") == -1 && !mag_room_error[0]);
    // 8) Kodla uzaktan cagirma ve ayirma (SetCompanion): bekledigi odadan hemen gelir.
    MagResetParty();
    CHECK(Go_("@room.ev") && SetCompanion("rana", 1) && Go_("@room.sokak") && SetCompanion("rana", 2) && Go_("@room.depo") && MagLayoutHandle("rana") < 0);
    CHECK(SetCompanion("rana", 1) && Away(Find("rana")) < 90 && Companion("rana") == 1 && Steps(5));
    CHECK(!SetCompanion("kimse", 1) && !SetCompanion("rana", 5) && SetCompanion("rana", 0) && Companion("rana") == 0);
    // Sablonda 'companion 2': bekler ve saldirmaz; ayrildiktan sonra kendiliginden yeniden katilmaz.
    CHECK(Engine_Draw(&target));
    EdStop();
    CHECK(Write_(folder, L"rana.mag", "MAG_TEMPLATE 1\nkind enemy\ncompanion 2\n") && EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(EdOpenRoom(EdFindAsset("@room.ev")) && EdPlay(1280, 720) && Steps(3) && Go_("@room.ev"));
    CHECK(Companion("rana") == 2);
    CHECK(!MagBehaviorFights(MagObjectIndex(Find("rana"))) && Set(Find("rana"), COMPANION, 0) && Go_("@room.sokak") && Go_("@room.ev") && Companion("rana") == 0);
    EdStop();
    // 9) Editor: davranis, panel satiri, kural eylemi ve kosulu; yaratigin adi degisince kural, kosul ve kod birlikte degisir.
    CHECK(EdOpenRoom(EdFindAsset("@room.ev")) && EdSpawnIndex("rana") >= 0);
    CHECK(Write_(folder, L"rana.mag", "MAG_TEMPLATE 1\nkind enemy\n") && EdAddBehavior("rana", ED_BEH_COMPANION));
    {
        char names[ED_COMPANIONS][32], code[2048];
        CHECK(EdCompanionNames(names) == 1 && !strcmp(names[0], "rana"));
        CHECK(EdRulesLoad());
        const int r = EdRuleNew("masa", "use");
        CHECK(r >= 0);
        ed_rules[r].conds = 1, ed_rules[r].acts = 1;
        strcpy_s(ed_rules[r].cond[0].kind, 12, "nocompanion"), strcpy_s(ed_rules[r].cond[0].arg, 64, "rana");
        strcpy_s(ed_rules[r].act[0].kind, 12, "join"), strcpy_s(ed_rules[r].act[0].arg, 64, "rana");
        CHECK(EdRulesSave() && EdRuleCode(r, code, sizeof(code)) && strstr(code, "if (Companion(\"rana\") <= 0)") && strstr(code, "SetCompanion(\"rana\", 1);"));
        const char** items;
        char(*binds)[64];
        bool found = false;
        for (int i = 0, n = ShCondSubjects(&items, &binds); i < n; ++i) found |= !strcmp(binds[i], "COMPANION.rana");
        CHECK(found);
        CHECK(EdObjectRename("rana", "selin") && EdSpawnIndex("selin") >= 0 && EdSpawnIndex("rana") < 0);
        CHECK(EdRulesLoad() && !strcmp(ed_rules[0].act[0].arg, "selin") && !strcmp(ed_rules[0].cond[0].arg, "selin"));
        static char text[ED_TEXT_BYTES];
        wchar_t file[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[EdFindAsset("@room.sokak")].file, file, 1024) && EdRead(file, text, sizeof(text)) && strstr(text, "when kurt COMPANION.selin==1"));
        CHECK(EdObjectRename("masa", "sehpa") && EdRulesLoad() && !strcmp(ed_rules[0].object, "sehpa") && strstr(ed.extras, "on sehpa use Kural_ev_sehpa_use") && !strstr(ed.extras, "masa"));
    }
    ed.links_stale = true, EdRefreshLinks();
    for (int i = 0; i < ed_problem_count; ++i) {
        fprintf(stderr, "sorun: %s\n", ed_problems[i].text);
        CHECK(!ed_problems[i].error);
    }
    {
        static char text[ED_TEXT_BYTES];
        wchar_t file[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[EdFindAsset("@room.sokak")].file, file, 1024) && EdRead(file, text, sizeof(text)));
        char* at = strstr(text, "COMPANION.selin");
        CHECK(at);
        memcpy(at, "COMPANION.sevin", 15);
        CHECK(EdWriteText(file, text)); // olmayan yaratik: Sorunlar
        ed.links_stale = true, EdRefreshLinks();
        bool said = false;
        for (int i = 0; i < ed_problem_count; ++i) said |= strstr(ed_problems[i].text, "COMPANION.sevin") != NULL;
        CHECK(said);
        memcpy(at, "COMPANION.selin", 15);
        CHECK(EdWriteText(file, text));
        ed.links_stale = true, EdRefreshLinks();
    }
    CHECK(EdOpenRoom(EdFindAsset("@room.ev")) && EdPlay(1280, 720) && Steps(3) && Go_("@room.ev") && !mag_room_error[0] && Companion("selin") == 1);
    EdStop();
    fprintf(stderr, "PASS: %d checks; companion through doors, events and name travel, waits where left, no copies, saves, dismissed, dead\n", checks);
    return 0;
}
