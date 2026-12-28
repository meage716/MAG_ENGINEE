// Eksikler 10, ortak kabuk: ust cubuk (proje menusu, kayit durumu, Oyna, sorunlar, bildirimler), Ctrl+S / F5 / F1 / Ctrl+F her
// rolde, "Nerede kullaniliyor", soruna ve satira git, kapanan panel bolumleri, onizlemenin gorunum ve hiz menusu, oyunda
// cozumleme gorunumu (yalniz cizim: durum ve iz ayni kalir), oynaticinin --project klasoru.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lv.status,Error(),MagRoomError());return 1;}}while(0)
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
static void RClick(ShRect r) {
    ShInput in = none;
    in.inside = true, in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
}
static bool Press(const char* key, int index) {
    Frame(&none), Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    if (r.w <= 0) fprintf(stderr, "yok: %s %d\n", key, index);
    if (r.w <= 0) return false;
    Click(r);
    return true;
}
static int MenuAt(const char* part) { // acik menude bu yaziyi tasiyan oge
    for (int i = 0; i < shf.count; ++i)
        if (strstr(shf.items[i], part)) return i;
    return -1;
}
static bool Menu(const char* part) {
    const int at = MenuAt(part);
    if (!shf.popup || at < 0) return false;
    Click(ShFieldRect(ShId("sh.menu", at)));
    return true;
}
static void Key(void (*set)(ShInput*)) {
    ShInput in = none;
    set(&in);
    Frame(&in), Frame(&none);
}
static void KSave(ShInput* in) { in->save = true; }
static void KFind(ShInput* in) { in->find = true; }
static void KHelp(ShInput* in) { in->help = true; }
static void KEsc(ShInput* in) { in->escape = true; }
static void KEnter(ShInput* in) { in->enter = true; }
static void KBack(ShInput* in) { in->enter = in->shift = true; }
static void KPlay(ShInput* in) { in->play = true; }
static void KRoom(ShInput* in) { in->play_room = true; }
static void Type(const char* text) {
    while (*text) {
        ShInput in = none;
        for (; *text && in.char_count < 12; ++text) in.chars[in.char_count++] = (u32)(unsigned char)*text;
        Frame(&in);
    }
    Frame(&none);
}
static void Shot(const wchar_t* name) {
    Frame(&none), Frame(&none);
    u32* copy = malloc((size_t)target.width * (size_t)target.height * 4);
    if (!copy) return;
    for (int i = 0; i < target.width * target.height; ++i) copy[i] = ((u32*)target.memory)[i] | 0xFF000000u;
    AseSavePng(name, copy, target.width, target.height);
    free(copy);
}
static bool HasFile(const char* file, const char* needle) {
    wchar_t path[1024];
    static char text[262144];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle) != NULL;
}
static bool Put(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdWriteText(path, text);
}
static bool Step(int n) {
    GameInput in = {0};
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(&in)) return false;
    return true;
}
static void Settle(void) { for (int i = 0; i < 4; ++i) Frame(&none); }

int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], path[1400];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-bar-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    target.width = 1600, target.height = 900, target.pitch = 1600 * 4;
    target.memory = calloc(1600 * 900, 4);
    CHECK(target.memory && ShFontsLoad());
    swprintf_s(project, 1200, L"%ls\\cubuk", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    memset(&none, 0, sizeof(none));
    none.mx = none.my = -1;

    // --- Icerik: iki oda, esya, diyalog, betik ---
    const int item = EdCreateNamed(MAG_CONTENT_ITEM, "pas_anahtar"), who = EdCreateNamed(MAG_CONTENT_CHARACTER, "kapici"),
              talk = EdCreateNamed(MAG_CONTENT_DIALOGUE, "bekci");
    CHECK(item >= 0 && who >= 0 && talk >= 0);
    const int first = EdFindAsset("@room.start") >= 0 ? EdFindAsset("@room.start") : 0;
    CHECK(ed.project.entries[first].type == MAG_CONTENT_ROOM);
    CHECK(Put(ed.project.entries[first].file, "MAG_LAYOUT 1\ntitle Baslangic\nwalls\nroom 1200 700 30343C 200 300\nprop masa 500 300 80 50 8B5A2B\nprop dolap 900 420 60 60 556677\n"
                                              "area kosu 300 500 200 80\nmap 0 0\n"));
    MagDataSession(false);
    CHECK(EdOpenProject(manifest));
    const int room = EdFindAsset("@room.start") >= 0 ? EdFindAsset("@room.start") : first, key_item = EdFindAsset("@item.pas_anahtar"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && key_item >= 0 && script >= 0);
    ShOpenRole(SH_ROLE_LEVEL);
    sh.selected_asset = room;
    lv.mode = LV_MODE_OBJECTS;
    Settle();
    CHECK(ed.loaded && ed.doc.count == 2 && shu.overflow == 0);

    // --- Ust cubuk: her sey yerinde, pencere darken de ---
    static const char* tops[] = {"top.home", "top.project", "top.search", "top.save", "top.play", "top.playmenu", "top.problems", "top.bell", "top.undo", "top.redo", "top.notes", "top.more"};
    for (int w = 0; w < 3; ++w) {
        target.width = w == 0 ? 1600 : w == 1 ? 1280 : 1000, target.pitch = target.width * 4;
        Settle();
        ShRect seen[12];
        for (int i = 0; i < 12; ++i) {
            seen[i] = ShFieldRect(ShId(tops[i], 0));
            if (seen[i].w <= 0) fprintf(stderr, "%s yok (%d)\n", tops[i], target.width);
            CHECK(seen[i].w > 0 && seen[i].x >= 0 && seen[i].x + seen[i].w <= (f32)target.width + 0.5f);
            for (int k = 0; k < i; ++k) {
                const bool apart = seen[k].x + seen[k].w <= seen[i].x + 0.5f || seen[i].x + seen[i].w <= seen[k].x + 0.5f;
                if (!apart) fprintf(stderr, "%s x %s (%d)\n", tops[k], tops[i], target.width);
                CHECK(apart);
            }
        }
        CHECK(shu.overflow == 0);
        Shot(w == 0 ? L"build\\bar-1600.png" : w == 1 ? L"build\\bar-1280.png" : L"build\\bar-1000.png");
    }
    target.width = 1600, target.pitch = 1600 * 4;
    CHECK(Press("top.project", 0) && shf.popup && MenuAt("içerik") >= 0 && MenuAt("Proje klasörünü aç") >= 0 && MenuAt("Yedekler") >= 0);
    Shot(L"build\\bar-project.png");
    CHECK(Menu("Proje klasörünü aç") && sh.request == SH_REQ_FOLDER && wcsstr(sh_folder, L"cubuk"));
    sh.request = 0;

    // --- Kaydet: her rolde, her sey ---
    CHECK(ShUnsaved() == 0);
    EdSelect(0);
    (void)EdMove(0, ed.doc.props[0].x + 5, ed.doc.props[0].y);
    CHECK(EdDirty() && ShUnsaved() == 1);
    Key(KSave);
    CHECK(!EdDirty() && ShUnsaved() == 0 && HasFile(ed.file, "prop masa 505 300"));
    (void)EdMove(0, ed.doc.props[0].x + 5, ed.doc.props[0].y);
    CHECK(ShUnsaved() == 1 && Press("top.save", 0) && ShUnsaved() == 0 && HasFile(ed.file, "prop masa 510 300"));
    CHECK(Press("top.undo", 0) && !EdDirty() && HasFile(ed.file, "prop masa 505 300")); // geri al dosyaya da yansir
    CHECK(Press("top.redo", 0) && !EdDirty() && HasFile(ed.file, "prop masa 510 300"));

    // --- Varlik listesi: arama, Enter, nerede kullaniliyor ---
    CHECK(Put(ed.project.entries[room].file, "MAG_LAYOUT 1\ntitle Baslangic\nwalls\nroom 1200 700 30343C 200 300\nprop masa 500 300 80 50 8B5A2B\nprop dolap 900 420 60 60 556677\n"
                                             "area kosu 300 500 200 80\nmap 0 0\ntalk dolap @dialogue.bekci\ndoor right 300 @room.start lock @item.pas_anahtar\n"));
    MagDataSession(false);
    CHECK(EdReopenProject(NULL));
    ShOpenRole(SH_ROLE_LEVEL);
    sh.selected_asset = room;
    Settle();
    Key(KFind);
    CHECK(shu.focus == ShId("assets.find", 0));
    Type("anahtar");
    CHECK(!strcmp(sh.asset_query, "anahtar") && ShFieldRect(ShId("assets.row", key_item)).w > 0 && ShFieldRect(ShId("assets.row", room)).w <= 0);
    Shot(L"build\\bar-find.png");
    Key(KEsc);
    CHECK(!sh.asset_query[0] && ShFieldRect(ShId("assets.row", room)).w > 0);
    {
        ShRect r = ShFieldRect(ShId("assets.row", key_item));
        CHECK(r.w > 0);
        RClick(r);
        CHECK(shf.popup && Menu("Nerede kullanılıyor"));
    }
    CHECK(shw.open == SHW_USES && shw.asset == key_item && ed_use_count >= 1);
    Shot(L"build\\bar-uses.png");
    {
        int row = -1;
        for (int i = 0; i < ed_use_count; ++i)
            if (ed_use_list[i].asset == room) row = i;
        CHECK(row >= 0);
        lo.sel_kind = LO_SEL_NONE;
        CHECK(Press("use.row", row));
        Settle();
        CHECK(shw.open == SHW_NONE && sh.role == SH_ROLE_LEVEL && sh.selected_asset == room && lo.sel_kind == LO_SEL_DOOR && lo.focus_line_room == -1);
    }

    // --- Sorunlar: sayi, liste, satirin nesnesine git ---
    CHECK(Put(ed.project.entries[room].file, "MAG_LAYOUT 1\ntitle Baslangic\nwalls\nroom 1200 700 30343C 200 300\nprop masa 500 300 80 50 8B5A2B\nprop dolap 900 420 60 60 556677\n"
                                             "area kosu 300 500 200 80\nmap 0 0\ntalk dolap @dialogue.yokki\n"));
    MagDataSession(false);
    CHECK(EdReopenProject(NULL));
    ed.links_stale = true, EdRefreshLinks();
    CHECK(ed_problem_errors > 0);
    Settle();
    CHECK(Press("top.problems", 0) && shw.open == SHW_PROBLEMS);
    Shot(L"build\\bar-problems.png");
    ShOpenRole(SH_ROLE_SOUND);
    Settle();
    if (shw.open != SHW_PROBLEMS) CHECK(Press("top.problems", 0));
    CHECK(Press("problem.tab", 1) && ShFieldRect(ShId("problem.row", 0)).w <= 0); // ses rolunde sorun yok
    CHECK(Press("problem.tab", 0) && ShFieldRect(ShId("problem.row", 0)).w > 0);
    CHECK(Press("problem.row", 0));
    Settle();
    CHECK(shw.open == SHW_NONE && sh.role == SH_ROLE_LEVEL && sh.selected_asset == room && lo.sel_kind == LO_SEL_PROP && lo.sel == 1);
    CHECK(Put(ed.project.entries[room].file, "MAG_LAYOUT 1\ntitle Baslangic\nwalls\nroom 1200 700 30343C 200 300\nprop masa 500 300 80 50 8B5A2B\nprop dolap 900 420 60 60 556677\n"
                                             "area kosu 300 500 200 80\nmap 0 0\ntalk dolap @dialogue.bekci\n"));
    MagDataSession(false);
    CHECK(EdReopenProject(NULL));
    ed.links_stale = true, EdRefreshLinks();
    CHECK(ed_problem_errors == 0);

    // --- Satira git: oda satirinin nesnesi, alani; betik satiri; bilinmeyen icerik ---
    CHECK(ShGoLine(room, 7, NULL));
    Settle();
    CHECK(lo.sel_kind == LO_SEL_AREA && lo.sel == 0);
    CHECK(ShGoLine(room, 2, NULL));
    Settle();
    CHECK(lo.sel_kind == LO_SEL_ROOM);
    CHECK(ShGoLine(script, 3, NULL));
    Settle();
    CHECK(sh.role == SH_ROLE_CODE && cdv.view == 1 && cdv.file >= 0 && strstr(cdv.files[cdv.file].name, "main.magc"));
    CHECK(ShGoAsset(talk) && sh.role == SH_ROLE_STORY && !ShGoAsset(-1) && !ShGoAsset(9999));

    // --- Kodda arama ---
    CHECK(Put("main.magc", "// deneme\nvoid Start() {\n    Room(ROOM_START);\n    int sayi = 1;\n    sayi = sayi + 2;\n}\nvoid Game() {\n}\n"));
    ed.links_stale = true;
    CHECK(ShGoLine(script, 1, NULL));
    Settle();
    Key(KFind);
    CHECK(cdv.finding && shu.focus == ShId("cd.find", 0));
    cdv.find[0] = 0, cdv.find_at = 0;
    Type("SAYI");
    CHECK(cdv.find_count == 3 && cdv.find_index == 1);
    CHECK(ShErrorLine("LAYOUT line 12: x") == 12 && ShErrorLine("ui.x:7 / y") == 7 && ShErrorLine("x") == 1);
    const int one = cdv.find_at;
    Key(KEnter);
    CHECK(cdv.find_index == 2 && cdv.find_at > one);
    Key(KEnter), Key(KEnter);
    CHECK(cdv.find_index == 1 && cdv.find_at == one); // sona gelince basa sarar
    Key(KBack);
    CHECK(cdv.find_index == 3);
    Shot(L"build\\bar-code-find.png");
    Key(KEsc);
    CHECK(!cdv.finding && ShFieldRect(ShId("cd.find", 0)).w <= 0);
    Settle();
    CHECK(sha.id && sha.caret - sha.anchor == 4); // bulunan sozcuk secili, yazmaya hazir
    shu.focus = 0;
    Settle();

    // --- Kisayollar (F1): her rolde o rolun tablosu ---
    for (int role = 0; role < SH_ROLES; ++role) {
        ShOpenRole(role);
        Settle();
        Key(KHelp);
        CHECK(shw.open == SHW_HELP && sh_help_roles[role][0].key);
        Settle();
        CHECK(shu.overflow == 0);
        if (role == SH_ROLE_LEVEL) Shot(L"build\\bar-help.png");
        CHECK(Press("help.tab", 1) && shw.tab == 1);
        Key(KEsc);
        CHECK(shw.open == SHW_NONE);
    }

    // --- Bildirimler ---
    ShOpenRole(SH_ROLE_LEVEL);
    Settle();
    sh_news_count = sh_news_unread = 0;
    ShNewsAdd("Paket hazır.", false, true);
    ShNewsAdd("Betik hatası: main.magc:3", true, true);
    CHECK(sh_news_count == 2 && sh_news_unread == 2);
    CHECK(Press("top.bell", 0));
    CHECK(shw.open == SHW_NEWS);
    CHECK(sh_news_unread == 0);
    Shot(L"build\\bar-news.png");
    CHECK(Press("news.clear", 0) && sh_news_count == 0);
    CHECK(Press("panel.close", 0) && shw.open == SHW_NONE);
    for (int i = 0; i < 100; ++i) { char text[16]; sprintf_s(text, sizeof(text), "olay %d", i); ShNewsAdd(text, false, false); } // liste dolunca en eski duser
    CHECK(sh_news_count > 0 && sh_news_count <= (int)(sizeof(sh_news) / sizeof(sh_news[0])));

    // --- Kapanan bolumler: satirlar gizlenir, ayar dosyasina yazilir, geri gelir ---
    sh.selected_asset = room;
    lv.mode = LV_MODE_OBJECTS;
    lo.sel_kind = LO_SEL_PROP, lo.sel = 0;
    EdSelect(0);
    Settle();
    {
        const int before = shf_seen_count;
        uint64_t header = 0;
        sh_section_scope = sh.role;
        static const char* names[] = {"NESNE", "GÖRSEL"};
        for (int i = 0; i < 2 && !header; ++i)
            if (ShFieldRect(ShSectionKey(names[i])).w > 0) header = ShSectionKey(names[i]);
        if (!header) fprintf(stderr, "bolum basligi yok (%d kayit)\n", before);
        CHECK(header);
        CHECK(!ShSectionClosed(header));
        Click(ShFieldRect(header));
        Settle();
        CHECK(ShSectionClosed(header) && shf_seen_count < before);
        Shot(L"build\\bar-section.png");
        sh_section_count = 0; // yeniden acilis: ayar dosyasindan
        ShSettingsLoad();
        CHECK(ShSectionClosed(header));
        Settle();
        Click(ShFieldRect(header));
        Settle();
        CHECK(!ShSectionClosed(header) && shf_seen_count >= before);
        for (int i = 0; i < 200; ++i) ShSectionSet((uint64_t)i + 1, true);
        CHECK(sh_section_count == SH_SECTIONS && ShSectionClosed(200) && !ShSectionClosed(1));
        sh_section_count = 0;
    }

    // --- Oyna: F5 bastan, Shift+F5 bu odadan; onizleme calisir, tam ekran istenir ---
    sh_pv_want_full = false;
    Key(KPlay);
    fprintf(stderr, "F5: calisiyor %d, oyun %d, tam ekran %d, odak %d, '%s', son '%s'\n", sh_pv.running, sh_pv.play_game, sh_pv_want_full, sh_pv.focus, sh_pv.status, shd.toast);
    CHECK(sh_pv.running && sh_pv.play_game && sh_pv_want_full && sh_pv.focus);
    Settle();
    CHECK(sh_pv.play_game && sh_pv.mode == SH_PV_ENTRY); // rol karesi kipi degistirmez
    sh_pv.play_game = false, sh_pv_want_full = false, sh_pv.focus = false;
    Key(KRoom);
    CHECK(sh_pv.running && sh_pv_want_full);
    sh_pv.play_game = false, sh_pv_want_full = false, sh_pv.focus = false;
    Settle();
    CHECK(sh_pv.running && !Error()[0]);

    // --- Onizleme: gorunum ve hiz menusu ---
    CHECK(Press("pv.view", 0) && shf.popup && MenuAt("Çarpışma") == 0 && MenuAt("Hız %200") > 0);
    Shot(L"build\\bar-view.png");
    CHECK(Menu("Çarpışma") && mag_debug_view == MAG_VIEW_SOLID);
    CHECK(Press("pv.view", 0) && Menu("Hepsini göster") && mag_debug_view == MAG_VIEW_ALL);
    Shot(L"build\\bar-debug.png");
    CHECK(Press("pv.view", 0) && Menu("Hiçbirini") && mag_debug_view == 0);
    {
        int64_t steps[3];
        static const int speeds[3] = {25, 100, 400};
        for (int k = 0; k < 3; ++k) {
            sh_pv.speed = speeds[k], sh_pv.accumulator = 0, sh_pv.paused = false;
            const int64_t start = ReplayStep();
            GameInput in = {0};
            for (int i = 0; i < 40; ++i) (void)ShPvTick(&in, 0.05);
            steps[k] = ReplayStep() - start;
        }
        fprintf(stderr, "2 sn: %%25 %lld, %%100 %lld, %%400 %lld adim\n", (long long)steps[0], (long long)steps[1], (long long)steps[2]);
        CHECK(steps[0] >= 28 && steps[0] <= 32 && steps[1] >= 118 && steps[1] <= 122 && steps[2] > 240 && steps[2] <= 482);
        sh_pv.speed = 0;
    }

    // --- Cozumleme gorunumu: yalniz cizim ---
    EdLvSave();
    ShPvStop();
    CHECK(EdOpenRoom(room) && EdPlay(960, 540) && Step(30));
    {
        static u32 shots[3][960 * 540];
        uint64_t digest[3];
        for (int k = 0; k < 3; ++k) {
            GameOffscreenBuffer b = {shots[k], 960, 540, 960 * 4};
            mag_debug_view = k == 1 ? MAG_VIEW_ALL : 0;
            Engine_Draw(&b);
            digest[k] = MagStateDigest();
        }
        CHECK(memcmp(shots[0], shots[1], sizeof(shots[0])) != 0);
        CHECK(memcmp(shots[0], shots[2], sizeof(shots[0])) == 0);
        CHECK(digest[0] == digest[1] && digest[1] == digest[2]);
    }
    EdStop();

    // --- Bozuk icerik: her rol, her kip cizilir; tasma ve cokme yok, sorunlar sayilir ---
    {
        static const struct {
            MagContentType type;
            const char *name, *text;
        } bad[] = {{MAG_CONTENT_ANIMATION, "bozuk_anim", "MAG_ANIM 1\nsheet @image.yok 32 48\nclip idle 0 4 6 loop\nbu satir ne\n"},
                   {MAG_CONTENT_DIALOGUE, "bozuk_konusma", "id|7\nnode|a|olmayan||Metin\n"},
                   {MAG_CONTENT_UI, "bozuk_ekran", "MAG_UI 1\nlabel\nbutton x\n"},
                   {MAG_CONTENT_CINEMA, "bozuk_sahne", "MAG_CINEMA 1\nlength on saniye\nlayer\n"},
                   {MAG_CONTENT_TEMPLATE, "bozuk_sablon", "MAG_TEMPLATE 1\nkind ucan\n"},
                   {MAG_CONTENT_TILESET, "bozuk_karo", "MAG_TILESET 1\ntile @image.yok\n"},
                   {MAG_CONTENT_ROOM, "bozuk_oda", "MAG_LAYOUT 1\nroom\nprop masa\n"}};
        for (int i = 0; i < (int)(sizeof(bad) / sizeof(bad[0])); ++i) {
            char id[64], file[96];
            sprintf_s(id, sizeof(id), "%s.%s", mag_content_types[bad[i].type], bad[i].name);
            sprintf_s(file, sizeof(file), "%s.%s", bad[i].name, bad[i].type == MAG_CONTENT_ANIMATION ? "animag" : "mag");
            if (EdRegisterContent(bad[i].type, id, file, bad[i].text, NULL) < 0) fprintf(stderr, "%s: %s\n", id, ed.error);
        }
        CHECK(Put("bozuk_oda.mag", "MAG_LAYOUT 1\nroom\nprop masa\n") || EdFindAsset("@room.bozuk_oda") < 0);
        MagDataSession(false);
        CHECK(EdReopenProject(NULL));
        ed.links_stale = true, EdRefreshLinks();
        fprintf(stderr, "bozuk proje: %d icerik, %d sorun (%d hata)\n", ed.project.count, ed_problem_count, ed_problem_errors);
        CHECK(ed_problem_errors > 0);
        for (int role = 0; role < SH_ROLES; ++role) {
            ShOpenRole(role);
            for (int i = 0; i < ed.project.count; ++i) { // her bozuk icerik secilir
                if (!strstr(ed.project.entries[i].id, "bozuk") || !ShRoleOwns(role, ed.project.entries[i].type)) continue;
                (void)ShGoAsset(i);
                Settle();
                if (shu.overflow) fprintf(stderr, "tasma: rol %d, %s\n", role, ed.project.entries[i].id);
                CHECK(sh.role == role && shu.overflow == 0);
                const MagContentType type = ed.project.entries[i].type;
                if (type != MAG_CONTENT_TILESET && type != MAG_CONTENT_TEMPLATE) { // ortak kart: dosyayi ac, yedekten getir
                    if (ShFieldRect(ShId("broken.open", 0)).w <= 0) fprintf(stderr, "kart yok: rol %d, %s\n", role, ed.project.entries[i].id);
                    CHECK(ShFieldRect(ShId("broken.open", 0)).w > 0 && ShFieldRect(ShId("broken.backup", 0)).w > 0);
                    CHECK(Press("broken.backup", 0) && shb.open);
                    Key(KEsc);
                    CHECK(!shb.open);
                }
                wchar_t name[80];
                swprintf_s(name, 80, L"build\\bozuk-%d-%d.png", role, (int)ed.project.entries[i].type);
                Shot(name);
            }
            for (int mode = 0; role == SH_ROLE_LEVEL && mode < 5; ++mode) {
                lv.mode = mode;
                Settle();
                CHECK(shu.overflow == 0);
            }
            CHECK(Press("top.problems", 0) && shw.open == SHW_PROBLEMS);
            for (int k = 0; k < 40; ++k) { // sonuna kadar kayar
                ShInput in = none;
                ShRect box = ShFieldRect(ShId("panel.box", 0));
                in.inside = true, in.mx = box.x + box.w * 0.5f, in.my = box.y + box.h * 0.6f, in.wheel = -1;
                Frame(&in);
            }
            CHECK(shu.overflow == 0);
            Key(KEsc);
        }
    }
    // --- Bos proje: yalniz proje dosyasi ---
    {
        swprintf_s(path, 1400, L"%ls\\bos\\data", folder);
        wchar_t up[1300];
        swprintf_s(up, 1300, L"%ls\\bos", folder);
        CHECK(CreateDirectoryW(up, NULL) && CreateDirectoryW(path, NULL));
        wcscat_s(path, 1400, L"\\project.mag");
        CHECK(EdWriteText(path, "MAG_PROJECT 1\nsettings settings.main settings.mag\n"));
        const bool open = EdOpenProject(path);
        fprintf(stderr, "bos proje: %s\n", open ? "acildi" : ed.error);
        CHECK(open);
            for (int role = 0; role < SH_ROLES; ++role) {
                ShOpenRole(role);
                Settle();
                if (shu.overflow) fprintf(stderr, "bos projede tasma: rol %d\n", role);
                CHECK(shu.overflow == 0);
                wchar_t name[80];
                swprintf_s(name, 80, L"build\\bos-%d.png", role);
                Shot(name);
                Key(KPlay); // oynatilacak bir sey yok: aciklama, cokme yok
                sh_pv.play_game = false, sh_pv_want_full = false, sh_pv.focus = false;
                Key(KSave);
            }
        ShOpenRole(SH_ROLE_SOUND); // Esc her ekranda birakir
        strcpy_s(so.playing, sizeof(so.playing), "@sound.x");
        Key(KEsc);
        CHECK(!so.playing[0]);
        ShOpenRole(SH_ROLE_TEST);
        test_view.sel = 0;
        Key(KEsc);
        CHECK(test_view.sel < 0);
        CHECK(so.room < 0); // ayar dosyasi oda sanilmaz
        ShOpenRole(SH_ROLE_CODE);
        Settle();
        CHECK(EdFindAsset("@script.main") < 0 && Press("cd.newmain", 0) && EdFindAsset("@script.main") >= 0 && HasFile("main.magc", "void Game()"));
        Settle();
        CHECK(ShFieldRect(ShId("cd.newmain", 0)).w <= 0 && cdv.file_count == 1);
    }

    // --- Oynatici: --project klasoru ---
    {
        wchar_t exe[1200], user[1200];
        CHECK(!MagHomeSet(L"Z:\\yok\\boyle\\klasor") && MagHomeSet(project));
        CHECK(MagExeFile(exe, 1200) > 0 && wcsstr(exe, L"cubuk\\oyna.exe") && MagUserFile(user, 1200) > 0 && wcsstr(user, L"cubuk\\build\\oyna\\oyna.exe"));
        swprintf_s(path, 1400, L"%ls\\build\\oyna", project);
        CHECK(GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
        // Verinin bu klasorden okunmasi gercek oynaticiyla sinanir (build.bat [SMOKE]); editor yapisi kendi kokunu okur.
        mag_home[0] = 0;
    }
    printf("PASS: %d checks; top bar at three widths, project menu, save everywhere, undo reaches the file, asset search, where-used, go to problem/room line/script line, code search, shortcuts per role, notifications, collapsible sections persisted, F5 and Shift+F5, preview view and speed menu, debug view is drawing only, player project folder.\n", checks);
    return 0;
}
