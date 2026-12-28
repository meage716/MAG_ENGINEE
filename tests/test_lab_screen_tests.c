// Eksikler 13 (28.5/28.6), Test Laboratuvari editorde: sorunlar Turkce okunur; bot kosusu bulguyu, kapsamayi, rotayi ve
// sureleri getirir; Hata Merkezi bulguyu saklar (durum, not, yeniden cikan, duzeldi mi), kurallar ekrandan yazilir ve
// oynarken de denetlenir; kapsamadan yerine gidilir, hedef yapilir; hikaye tuvalinde hic gorulmeyen kart; bot onizlemede oynar.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,ed_bots.status,sh_pv.status,test_view.status);return 1;}}while(0)
static GameOffscreenBuffer t;
static ShInput none;
static void Frame(void) { ShFrame(&t, &none, 1.0f); }
static void PressAt(f32 x, f32 y, bool right) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    ShFrame(&t, &in, 1.0f);
    if (right) in.rpressed = in.rdown = true;
    else in.pressed = in.down = true;
    ShFrame(&t, &in, 1.0f);
    in.pressed = in.down = in.rpressed = in.rdown = false;
    if (!right) in.released = true;
    ShFrame(&t, &in, 1.0f);
}
static void Press(ShRect r) { PressAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false); }
static void RightClick(ShRect r) { PressAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, true); }
static ShRect At(const char* key, int index) { return ShFieldRect(ShId(key, index)); }
static bool Seen(const char* key, int index) {
    ShRect r = At(key, index);
    return r.w > 6 && r.y > 0 && r.y + r.h <= (f32)t.height + 1;
}
static void MenuPick(int i) { // acik menuden sec
    shf.scroll = i > 8 ? i - 4 : 0;
    Frame();
    Press(At("sh.menu", i));
}
static bool Wait(void) {
    ed_bot_priority = NORMAL_PRIORITY_CLASS; // sonraki kosular
    for (int i = 0; i < 12000 && ed_bots.running; ++i) {
        (void)EdBotsPoll();
        Sleep(50);
    }
    return !ed_bots.running;
}
static void Shot(const wchar_t* name) {
    Frame();
    u32* q = (u32*)t.memory;
    for (int i = 0; i < t.width * t.height; ++i) q[i] |= 0xFF000000u;
    AseSavePng(name, q, t.width, t.height);
}
static void Clean(const wchar_t* folder) {
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
}
static bool Put(int asset, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdWriteText(path, text);
}
static int CoverAt(int kind, const char* part) { // listedeki yeri
    for (int i = 0; i < ed_cover_count; ++i)
        if (ed_cover[i].kind == kind && strstr(ed_cover[i].key, part)) return i;
    return -1;
}
int main(void) {
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv && argc >= 3 && !wcscmp(argv[1], L"--bot-worker")) {
            const int code = EdBotWorker(argv[2]);
            LocalFree(argv);
            return code;
        }
        if (argv) LocalFree(argv);
    }
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-testlab-%lu", base, GetCurrentProcessId());
    Clean(folder);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("kapi_acildi", true) && EdAddGameName("gizli", true));
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.jale", "characters/jale.mag", "MAG_CHARACTER 1\nname|Jale\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bahce", "rooms/bahce.mag", "MAG_LAYOUT 1\nwalls\nposition 900 0\nroom 900 700 2B3322 100 300\ndoor left 300 @room.start\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.kapali", "rooms/kapali.mag", "MAG_LAYOUT 1\nwalls\nposition 5000 0\nroom 900 700 332B22 100 300\n", NULL) >= 0);
    const int dialogue = EdStoryNewDialogue("jale");
    CHECK(dialogue >= 0 && Put(dialogue, "MAG_DIALOGUE 1\nid|0\nspeaker|@character.jale\nentry|a\nnode|a|end|Merhaba.\nnode|b|end|Peki.\nnode|c|end|Bunu kimse duymaz.\n"
                                         "choice|a|bir|Selam|b|repeat|show|all|required\nchoice|a|iki|Gizli soz|c|repeat|show|all|required\ncondition|iki|flag|gizli|eq|1\n"));
    const int start = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(start >= 0 && script >= 0);
    CHECK(Put(start, "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 900 700 222B32 100 300\nprop jale 400 200 40 24 AA8855\ntalk jale @dialogue.jale\n"
                     "prop sandik 300 500 60 40 886633\non sandik use Al\ndoor right 300 @room.bahce\n"));
    CHECK(Put(script, "void Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"
                      "event Al() { AddItem(ITEM_ANAHTAR, 1); Set(GAME, KAPI_ACILDI, 1); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(start));
    mag_project = ed.project;
    // 1) Sorunlar Turkce okunur; taninmayan ileti aynen kalir.
    {
        char say[520];
        strcpy_s(say, sizeof(say), EdExplained("BOYLE BIR ILETI YOK 123"));
        CHECK(!strcmp(say, "BOYLE BIR ILETI YOK 123"));
    }
    {
        char say[200];
        ShCondText("ROOM.room.bahce&!GAME.gizli&ITEM.item.anahtar>=1", say, sizeof(say));
        fprintf(stderr, "kosul: %s\n", say);
        CHECK(strstr(say, "bahce ve değil: ") && strstr(say, "Anahtar (en az 1)"));
    }
    // 2) Ekran: bes sekme; ayarlar.
    t.width = 1700, t.height = 1000, t.pitch = 1700 * 4;
    t.memory = calloc(1700 * 1000, 4);
    CHECK(t.memory);
    none.mx = none.my = -1;
    ShSettingsLoad();
    sh.preview = SH_PREVIEW_WINDOW;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_TEST;
    Frame(), Frame();
    for (int i = 0; i < TS_TABS; ++i) CHECK(Seen("ts.tab", i));
    CHECK(Seen("ts.style", 0) && Seen("ts.watch", 0) && Seen("ts.draw", 0));
    // Kisilik listeden: Hizli (0 = hepsi, 1 karisik, 2 kesifci, 3 tamamlayici, 4 hizli).
    Press(At("ts.style", 0)), MenuPick(4), Frame();
    CHECK(ed_bots.style == BOT_RUNNER);
    // 3) Kurallar: ekle, doldur; bilinmeyen ad kirmizi.
    test_view.tab = TS_TAB_RULES;
    Frame(), Frame();
    CHECK(Seen("ts.rnew", 0) && ed_intent_count == 0);
    Press(At("ts.rnew", 0)), MenuPick(BOT_RULE_NEVER), Frame(), Frame();
    Shot(L"build\\testlab-kurallar.png");
    CHECK(ed_intent_count == 1 && test_view.rule == 0 && ed_intents[0].kind == BOT_RULE_NEVER && Seen("ts.rule", 0) && Seen("ts.rexpect", 0));
    {
        BotRule rule = ed_intents[0];
        strcpy_s(rule.title, sizeof(rule.title), "Anahtar bahçeye götürülmez");
        strcpy_s(rule.when, sizeof(rule.when), "ROOM.room.bahce");
        strcpy_s(rule.expect, sizeof(rule.expect), "ITEM.item.yok>=1");
        CHECK(EdIntentSet(0, &rule));
        Frame();
        CHECK(ed_intent_bad[0] && strstr(ed_intent_why[0], "yok"));
        strcpy_s(rule.expect, sizeof(rule.expect), "ITEM.item.anahtar>=1");
        CHECK(EdIntentSet(0, &rule));
        EdIntentsLoad();
        CHECK(!ed_intent_bad[0]);
        // Tur listesinden oda turu: kosul oda ister; geri alinir.
        const int before = ed_intents[0].kind;
        EdJournalBreak();
        Frame(), Press(At("ts.rkind", 0)), MenuPick(BOT_RULE_ENTER), Frame(), Frame();
        CHECK(ed_intents[0].kind == BOT_RULE_ENTER && Seen("ts.rroom", 0));
        CHECK(EdUndoAll(false) == ED_UNDO_FILES);
        EdIntentsLoad();
        CHECK(ed_intents[0].kind == before);
    }
    const int reach = EdIntentNew(BOT_RULE_REACH, "Bahçeye ulaşılır");
    CHECK(reach == 1);
    {
        BotRule rule = ed_intents[reach];
        strcpy_s(rule.expect, sizeof(rule.expect), "ROOM.room.bahce");
        CHECK(EdIntentSet(reach, &rule));
    }
    Frame(), Shot(L"build\\testlab-kurallar.png");
    // Sag tik menusu: cogalt, sil, denetlemeyi durdur.
    RightClick(At("ts.rule", 1)), MenuPick(2), Frame();
    CHECK(ed_intent_count == 3);
    RightClick(At("ts.rule", 2)), MenuPick(4), Frame();
    CHECK(ed_intent_count == 2);
    // 4) Kosu: hedef bahce; kural bozulur (anahtari alan bot bahceye girer), kapsama ve rota gelir.
    test_view.tab = TS_TAB_FINDS;
    ed_bots.style = -1;
    strcpy_s(ed_bots.goal, sizeof(ed_bots.goal), "ROOM.room.bahce&ITEM.item.anahtar>=1");
    ed_bots.draw = true;
    test_view.trials = 18, test_view.seconds = 60, test_view.workers = 2, test_view.seed = 1;
    Frame(), Press(At("ts.start", 0));
    CHECK(ed_bots.running && Wait());
    fprintf(stderr, "kosu: %s; bulgu %d, hedef %d, rota %d nokta\n", ed_bots.status, ed_bots.found_count, ed_bots.goals, ed_bots.route.count);
    for (int i = 0; i < ed_bots.found_count && i < 6; ++i) fprintf(stderr, "  %s %s: %s\n", ed_bots.found[i].kind, ed_bots.found[i].room, ed_bots.found[i].message);
    CHECK(ed_bots.done == 18 && ed_bots.crashes == 0 && ed_bots.goals > 0 && ed_bots.route.count > 1);
    for (int i = 0; i < ed_bots.found_count; ++i) CHECK(strcmp(ed_bots.found[i].kind, "error")); // kilitli secenege basmak hata degildir
    int rule_find = -1;
    for (int i = 0; i < ed_bots.found_count; ++i)
        if (!strcmp(ed_bots.found[i].kind, "rule") && strstr(ed_bots.found[i].message, "götürülmez")) rule_find = i;
    CHECK(rule_find >= 0);
    Frame(), Frame(), Shot(L"build\\testlab-bulgular.png");
    // 5) Hata Merkezi: kayit var; durum, not; ayni hata yeniden cikinca "yeniden cikti".
    EdIssuesLoad();
    CHECK(EdIssuesOpen() >= 1);
    int issue = -1;
    for (int i = 0; i < ed_issue_count; ++i)
        if (!strcmp(ed_issues[i].kind, "rule") && strstr(ed_issues[i].message, "götürülmez")) issue = i;
    CHECK(issue >= 0 && ed_issues[issue].steps > 0 && ed_issues[issue].goal[0]);
    Press(At("ts.tab", TS_TAB_ISSUES)), Frame();
    CHECK(test_view.tab == TS_TAB_ISSUES && Seen("ts.issue", issue));
    Press(At("ts.issue", issue)), Frame(), Frame();
    CHECK(test_view.issue == issue && Seen("ts.ido", 0) && Seen("ts.ido", 3) && Seen("ts.istatus", issue) && Seen("ts.inote", ed_issues[issue].number));
    Shot(L"build\\testlab-hatalar.png");
    CHECK(EdIssueSetNote(issue, "Kapıda anahtar bırakılsın"));
    Press(At("ts.istatus", issue)), MenuPick(ED_ISSUE_FIXED), Frame();
    CHECK(ed_issues[issue].status == ED_ISSUE_FIXED);
    {
        EdBotFinding f;
        EdIssueFinding(&ed_issues[issue], &f);
        const int count = ed_issues[issue].count;
        EdIssueFound(&f, "bot");
        CHECK(ed_issues[issue].status == ED_ISSUE_AGAIN && ed_issues[issue].count == count + 1 && EdIssuesSave());
    }
    swprintf_s(path, 1300, L"%ls\\tests\\issues.mag", project);
    {
        static char text[65536];
        CHECK(EdRead(path, text, sizeof(text)) && strstr(text, "Kapıda anahtar bırakılsın") && strstr(text, "|again|"));
    }
    // Onizlemede ac: ayni bot o ana kadar oynar ve durur.
    Frame(), Press(At("ts.ido", 0));
    for (int i = 0; i < 4000 && sh_pv.bot; ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
    CHECK(sh_pv.running && sh_pv.paused && Here() == EdRoomHandle(EdFindAsset("@room.bahce")) && ItemCount(1) + ItemCount(0) >= 1);
    // Sag tik: + gerileme testi; kural kaldirilinca yeniden dene temiz gecer -> "duzeldi mi?".
    RightClick(At("ts.issue", issue)), MenuPick(TS_I_REG), Frame();
    {
        EdBotFinding reg[4];
        CHECK(EdBotRegressionLoad(reg, 4) == 1 && reg[0].goal[0]);
    }
    {
        BotRule rule = ed_intents[0];
        rule.on = false;
        CHECK(EdIntentSet(0, &rule));
    }
    CHECK(EdIssueRetry(issue) && Wait());
    CHECK(ed_issues[issue].passed);
    Frame(), Frame(), Shot(L"build\\testlab-duzeldi.png");
    // 6) Kapsama: kapali oda ve gizli secenek hic gorulmedi; yerine git, hedef yap; sureler.
    Press(At("ts.edges", 0)); // uc durumlarla
    CHECK(ed_bots.edges && EdBotsStart(12, 60, 2, 100, NULL) && Wait());
    CHECK(ed_bots.walks >= 12 && ed_bots.walk[0].count > 1); // seviye tuvalindeki izler
    {
        int edged = 0;
        for (int i = 0; i < 12; ++i) edged += ed_bots.walk[i].style >> 4 != 0;
        CHECK(edged >= 6);
        ed_bots.edges = false;
    }
    Press(At("ts.tab", TS_TAB_COVER)), Frame();
    CHECK(EdCoverRefresh() && Seen("ts.ckind", BOT_SEE_ROOM) && Seen("ts.ckind", BOT_SEE_KINDS));
    fprintf(stderr, "kapsama oda %d/%d kart %d/%d secenek %d/%d bayrak %d/%d esya %d/%d\n", ed_cover_hit[BOT_SEE_ROOM], ed_cover_all[BOT_SEE_ROOM], ed_cover_hit[BOT_SEE_NODE],
            ed_cover_all[BOT_SEE_NODE], ed_cover_hit[BOT_SEE_CHOICE], ed_cover_all[BOT_SEE_CHOICE], ed_cover_hit[BOT_SEE_FLAG], ed_cover_all[BOT_SEE_FLAG], ed_cover_hit[BOT_SEE_ITEM],
            ed_cover_all[BOT_SEE_ITEM]);
    const int closed = CoverAt(BOT_SEE_ROOM, "room.kapali"), hidden = CoverAt(BOT_SEE_FLAG, "gizli");
    CHECK(closed >= 0 && !ed_cover[closed].trials && hidden >= 0 && !ed_cover[hidden].trials);
    CHECK(EdCoverTrials(BOT_SEE_NODE, "dialogue.jale", "a", NULL) > 0 && EdCoverTrials(BOT_SEE_NODE, "dialogue.jale", "c", NULL) == 0);
    Press(At("ts.ckind", BOT_SEE_ROOM)), Frame();
    CHECK(Seen("ts.cover", closed));
    Press(At("ts.cover", closed)), Frame(), Shot(L"build\\testlab-kapsama.png");
    Press(At("ts.cgoal", 0)), Frame();
    CHECK(!strcmp(ed_bots.goal, "ROOM.room.kapali"));
    Press(At("ts.ckind", BOT_SEE_KINDS)), Frame(), Shot(L"build\\testlab-sureler.png");
    {
        bool steps = false, draws = false;
        for (int i = 0; i < BOT_HEAT_ROOMS; ++i) steps |= ed_bots.perf[i].steps > 0, draws |= ed_bots.perf[i].draws > 0;
        CHECK(steps && draws);
    }
    // 7) Rota: gecilen odalar, harita; bota izlet.
    strcpy_s(ed_bots.goal, sizeof(ed_bots.goal), "ROOM.room.bahce");
    CHECK(EdBotsStart(6, 60, 2, 300, NULL) && Wait() && ed_bots.route.count > 1);
    Press(At("ts.tab", TS_TAB_ROUTE)), Frame(), Frame();
    CHECK(Seen("ts.rroomtab", 0) && Seen("ts.routeplay", 0) && Seen("ts.routelevel", 0));
    Shot(L"build\\testlab-rota.png");
    Press(At("ts.routeplay", 0));
    CHECK(sh_pv.bot && sh_pv.running);
    for (int i = 0; i < 3600 && sh_pv.bot; ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
    CHECK(Here() == EdRoomHandle(EdFindAsset("@room.bahce")));
    // 8) Kapsamadan yerine git: konusma karti Senarist tuvalinde, kapsama acik.
    test_view.tab = TS_TAB_COVER, test_view.cover_kind = BOT_SEE_NODE;
    Frame();
    CHECK(EdCoverRefresh());
    const int node = CoverAt(BOT_SEE_NODE, "/c");
    CHECK(node >= 0);
    test_view.cover_sel = node;
    Frame(), Press(At("ts.cgo", 0)), Frame(), Frame();
    CHECK(sh.role == SH_ROLE_STORY && st.asset == dialogue && st.cover);
    st.zoom = 1;
    Frame(), Frame(), Shot(L"build\\testlab-tuval.png");
    // 9) Kural oynarken de denetlenir: bozulunca haber ve hata kaydi (kaynak onizleme).
    {
        BotRule rule = ed_intents[0];
        rule.on = true;
        strcpy_s(rule.when, sizeof(rule.when), "");
        strcpy_s(rule.title, sizeof(rule.title), "Anahtar alınmaz");
        CHECK(EdIntentSet(0, &rule));
        sh.role = SH_ROLE_CODE;
        Frame(), Frame();
        CHECK(ShPvStart());
        for (int i = 0; i < 30; ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
        const int before = ed_issue_count;
        AddItem(0, 1); // tek esya: anahtar
        for (int i = 0; i < 30; ++i) (void)ShPvTick(NULL, 1.0 / 60.0);
        CHECK(ed_issue_count == before + 1 && !strcmp(ed_issues[ed_issue_count - 1].source, "preview"));
    }
    // 9b) Donan bot yakalanir; yalnizca sirasini bekleyen (makine dolu) bot donmus sayilmaz.
    {
        const int quiet = ed_bot_quiet_ms;
        ed_bot_quiet_ms = 1500;
        ed_bots.goal[0] = 0;
        test_view.tab = TS_TAB_FINDS, test_view.trials = 4, test_view.seconds = 5, test_view.workers = 2, test_view.seed = 1;
        sh.role = SH_ROLE_TEST;
        (void)_putenv_s("MAG_BOT_HANG", "2");
        (void)_putenv_s("MAG_BOT_WAIT", "3");
        Frame(), Frame(), Press(At("ts.start", 0));
        CHECK(ed_bots.running && Wait());
        (void)_putenv_s("MAG_BOT_HANG", "");
        (void)_putenv_s("MAG_BOT_WAIT", "");
        fprintf(stderr, "donma: %s; donan %d\n", ed_bots.status, ed_bots.hangs);
        CHECK(ed_bots.done == 4 && ed_bots.hangs == 1 && ed_bots.crashes == 0);
        int hung = 0;
        for (int i = 0; i < ed_bots.found_count; ++i) hung += !strcmp(ed_bots.found[i].kind, "hang") && ed_bots.found[i].seed == 2;
        CHECK(hung == 1);
        ed_bot_quiet_ms = quiet;
    }
    // 10) Icerik adi degisince kural ve hata kaydi da degisir.
    CHECK(EdRenameAsset(EdFindAsset("@item.anahtar"), "eski_anahtar"));
    EdIntentsLoad();
    CHECK(strstr(ed_intents[0].expect, "item.eski_anahtar") && !ed_intent_bad[0]);
    // 11) Dar pencerede tasma yok.
    sh.role = SH_ROLE_TEST;
    for (int size = 0; size < 3; ++size) {
        t.width = size == 0 ? 1280 : size == 1 ? 1100 : 1700, t.height = size == 1 ? 680 : 900, t.pitch = t.width * 4;
        for (int i = 0; i < TS_TABS; ++i) {
            test_view.tab = i;
            Frame();
            shu.overflow = 0;
            Frame();
            if (shu.overflow) fprintf(stderr, "tasma %dx%d sekme %d: %s\n", t.width, t.height, i, shu.overflow_text);
            CHECK(!shu.overflow);
        }
    }
    ShPvStop();
    free(t.memory);
    Clean(folder);
    printf("PASS: %d checks\n", checks);
    return 0;
}
