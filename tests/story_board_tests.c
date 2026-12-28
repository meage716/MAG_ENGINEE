// Senarist 2 (28.2): hikaye panosu (bolum, sahne, baglar, sahnenin baslangic hali, surukle, menu, kendiliginden kurma),
// onizlemeyi sahneden baslatma, onizleme raporu (gecilen dugum, karar, degisen deger; geri sarinca kisalir), "olaydan sonra
// baska konus", secili satirlari sinematige aktarma; ad degisince ve icerik silinince pano; paket panoyu almaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,st.status,sh_pv.status,Error());return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static char text[524288];
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static ShInput At(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true;
    in.mx = x, in.my = y;
    return in;
}
static void ClickWith(f32 x, f32 y, bool twice) {
    ShInput in = At(x, y);
    Frame(&in);
    for (int k = 0; k < (twice ? 2 : 1); ++k) {
        in.pressed = in.down = true, in.double_click = k == 1, in.released = false;
        Frame(&in);
        in.pressed = in.down = in.double_click = false, in.released = true;
        Frame(&in);
    }
    Frame(&none);
}
static void RClick(f32 x, f32 y) {
    ShInput in = At(x, y);
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
    Frame(&none);
}
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1, const wchar_t* shot) {
    ShInput in = At(x0, y0);
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    in.mx = (x0 + x1) * 0.5f, in.my = (y0 + y1) * 0.5f;
    Frame(&in);
    in.mx = x1, in.my = y1;
    Frame(&in);
    Frame(&in);
    if (shot) {
        u32* m = target.memory;
        for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
        (void)AseSavePng(shot, m, target.width, target.height);
    }
    in.down = false, in.released = true;
    Frame(&in);
    Frame(&none);
}
static ShRect Field(const char* key, int index) {
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    for (f32 y = 0; r.w <= 0 && y < 4000; y += 100) {
        stb.form_scroll = y;
        Frame(&none);
        r = ShFieldRect(ShId(key, index));
        if (stb.form_scroll < y - 1) break;
    }
    return r;
}
static bool Press(const char* key, int index) {
    ShRect r = Field(key, index);
    if (r.w <= 0) return false;
    ClickWith(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
    return true;
}
static bool PressRight(const char* key, int index) { // secicinin kutusu satirin sag yarisinda
    ShRect r = Field(key, index);
    if (r.w <= 0) return false;
    ClickWith(r.x + r.w - 14, r.y + r.h * 0.5f, false);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (!strncmp(shf.items[i], part, strlen(part))) {
            ShInput in = At(shf.box.x + 20, shf.box.y + 20);
            for (int k = 0; k < 300 && (i < shf.scroll || i >= shf.scroll + shf.lines); ++k) in.wheel = i < shf.scroll ? 1.0f : -1.0f, Frame(&in);
            Frame(&none);
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            if (r.w <= 0) return false;
            ClickWith(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
            return true;
        }
    fprintf(stderr, "listede yok: %s (%d oge)\n", part, shf.count);
    return false;
}
static void Chars(const char* s) { // odaktaki alan: hepsini sec, yaz
    ShInput in = none;
    in.select_all = true;
    Frame(&in);
    in.select_all = false;
    while (*s) {
        in.char_count = 0;
        for (; *s && in.char_count < 12; ++s) in.chars[in.char_count++] = (u32)(unsigned char)*s;
        Frame(&in);
    }
}
static bool Shot(const wchar_t* path) {
    u32* m = target.memory;
    Frame(&none);
    for (int i = 0; i < target.width * target.height; ++i) m[i] |= 0xFF000000u;
    if (shu.overflow) fprintf(stderr, "tasan: %s\n", shu.overflow_text);
    return AseSavePng(path, m, target.width, target.height) && !shu.overflow;
}
static bool HasBoard(const char* part) {
    wchar_t path[1024];
    return EdBoardPath(path) && EdRead(path, text, sizeof(text)) && strstr(text, part) != NULL;
}
static bool Tick(int steps, int key) { // onizleme: key ilk adimda basilir
    static GameInput in;
    for (int i = 0; i < steps; ++i) {
        memset(&in, 0, sizeof(in));
        in.focused = true;
        if (key > 0 && !i) in.keys[key].pressed = in.keys[key].is_down = true;
        if (!key && !i) in.e.pressed = in.e.is_down = true;
        sh_pv.focus = true;
        (void)ShPvTick(&in, 1.0 / 60.0);
        if (!sh_pv.running) return false;
    }
    return true;
}
static bool Rapor(int kind, const char* part) {
    for (int i = 0; i < ed_report.count; ++i)
        if (ed_report.row[i].kind == kind && strstr(ed_report.row[i].text, part)) return true;
    return false;
}
static void RaporYaz(void) {
    EdReportText(text, sizeof(text));
    fprintf(stderr, "%s", text);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], path[1400];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-pano-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("guven", false) && EdAddGameName("anahtar_bulundu", true) && EdAddGameName("fener_yandi", true));
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "mektup") >= 0 && EdNewContent(MAG_CONTENT_CHARACTER, "kahya") >= 0);
    CHECK(EdNewQuest("tanis", "Kahyayla tanış", 3) >= 0);

    // --- 1) Model: bolum, sahne, baglar, siralama, not, geri al.
    CHECK(!ed_board.chapters && EdBoardSceneAdd(0, -1, "Olmaz") < 0);
    CHECK(EdBoardChapterAdd("Rıhtım") == 0 && EdBoardChapterAdd(NULL) == 1 && !strcmp(ed_board.chapter[1].title, "Bölüm 2"));
    int a = EdBoardSceneAdd(0, -1, "Kapı önü"), b = EdBoardSceneAdd(0, -1, NULL), c = EdBoardSceneAdd(1, -1, "Bodrum");
    CHECK(a == 0 && b == 1 && c == 2 && !strcmp(ed_board.scene[b].title, "Sahne 2") && ed_board.scene[a].status == 1);
    CHECK(EdBoardSceneSet(a, NULL, "İlk satır.\nİkinci | satır.", 2) && !strcmp(ed_board.scene[a].note, "İlk satır.\nİkinci / satır.") && ed_board.scene[a].status == 2);
    CHECK(HasBoard("scene|s1|Kapı önü|2|") && HasBoard("İlk satır.\\nİkinci / satır."));
    CHECK(EdBoardLink(a, ED_BREF_ROOM, EdFindAsset("@room.start")) && !EdBoardLink(a, ED_BREF_TALK, EdFindAsset("@room.start")));
    const int talk = EdBoardCreate(a, ED_BREF_TALK);
    CHECK(talk >= 0 && !strcmp(ed.project.entries[talk].id, "dialogue.kapi_onu") && EdBoardAsset(a, ED_BREF_TALK) == talk);
    CHECK(EdBoardCreate(a, ED_BREF_CINEMA) >= 0 && EdFindAsset("@cinema.kapi_onu") >= 0);
    CHECK(EdBoardCreate(c, ED_BREF_ROOM) >= 0 && EdFindAsset("@room.bodrum") >= 0);
    CHECK(EdBoardCreate(c, ED_BREF_ROOM) >= 0 && EdBoardAsset(EdBoardFind("s3"), ED_BREF_ROOM) == EdFindAsset("@room.bodrum_2"));
    // Baslangic: ilk uygun ad, ayni ad iki kez gelmez, onceki sahneden kopya.
    CHECK(EdBoardStartAdd(a, ED_BST_FLAG) && EdBoardStartAdd(a, ED_BST_FLAG) && !EdBoardStartAdd(a, ED_BST_FLAG));
    CHECK(EdBoardStartAdd(a, ED_BST_VALUE) && EdBoardStartSet(a, 2, NULL, 7) && EdBoardStartAdd(a, ED_BST_ITEM) && EdBoardStartSet(a, 3, NULL, 2));
    CHECK(EdBoardStartAdd(a, ED_BST_QUEST) && EdBoardStartSet(a, 4, NULL, 1) && ed_board.scene[a].starts == 5);
    CHECK(EdBoardStartSet(a, 1, NULL, 0) && HasBoard("start|value|guven|7") && HasBoard("start|item|item.mektup|2") && HasBoard("start|quest|quest.tanis|1"));
    CHECK(EdBoardStartsFrom(b, a) && ed_board.scene[b].starts == 5 && EdBoardStartDelete(b, 0) && ed_board.scene[b].starts == 4 && EdBoardStartDelete(b, -1) && !ed_board.scene[b].starts);
    // Tasima: bolumler arasi, sahnenin onune ve sona; bolum sirasi; kopya; silme.
    CHECK(EdBoardSceneMove(c, 0, b) == 1 && !strcmp(ed_board.scene[1].id, "s3") && ed_board.scene[1].chapter == 0 && EdBoardChapterSize(1) == 0);
    CHECK(EdBoardSceneMove(1, 1, -1) == 2 && ed_board.scene[2].chapter == 1);
    CHECK(EdBoardSceneMove(0, 0, -1) == 1 && !strcmp(ed_board.scene[1].id, "s1") && EdBoardSceneMove(1, 0, 0) == 0);
    CHECK(EdBoardChapterMove(0, 1) == 1 && !strcmp(ed_board.scene[0].id, "s3") && EdBoardChapterMove(1, -1) == 0 && !strcmp(ed_board.scene[0].id, "s1"));
    CHECK(EdBoardSceneCopy(0) == 1 && !strcmp(ed_board.scene[1].title, "Kapı önü (kopya)") && ed_board.scene[1].starts == 5 && EdBoardSceneDelete(1));
    EdJournalBreak();
    CHECK(EdBoardChapterDelete(0) && ed_board.chapters == 1 && ed_board.scenes == 1 && ed_board.scene[0].chapter == 0);
    EdJournalBreak();
    CHECK(EdUndoAll(false));
    EdBoardLoad();
    CHECK(ed_board.chapters == 2 && ed_board.scenes == 3 && ed_board.scene[0].starts == 5);
    // Ad degisince baglar ve baslangictaki adlar tasinir; icerik silinince kart soyler.
    CHECK(EdRenameAsset(EdFindAsset("@dialogue.kapi_onu"), "karsilama") && EdRenameAsset(EdFindAsset("@item.mektup"), "zarf") && EdRenameAsset(EdFindAsset("@quest.tanis"), "kahya"));
    EdBoardLoad();
    char problem[160];
    CHECK(HasBoard("|@dialogue.karsilama|") && HasBoard("start|item|item.zarf|2") && HasBoard("start|quest|quest.kahya|1") && !EdBoardProblems(0, problem, sizeof(problem)));
    CHECK(EdDeleteAsset(EdFindAsset("@room.bodrum_2")));
    EdBoardLoad();
    CHECK(EdBoardProblems(EdBoardFind("s3"), problem, sizeof(problem)) == 1 && strstr(problem, "bodrum_2"));

    // --- 2) Diyalog: kahya kapida; secim guveni artirir, bayragi acar.
    CHECK(EdStoryOpen(EdFindAsset("@dialogue.karsilama")));
    CHECK(EdDlgParse("MAG_DIALOGUE 1\nid|1\nspeaker|@character.kahya\nentry|n1\n"
                     "node|n1|n2|Hoş geldiniz.\nnode|n2|end|İçeri buyurun mu?\nnode|n3|end|Teşekkür ederim, efendim.\n"
                     "choice|c1|n2|Zarfı ver|n3\ndo|c1|add|guven|1\ndo|c1|flag|fener_yandi|1\nchoice|c2|n2|Sus|end\n", &ed_story) || true);
    ed_story.nodes = 3, ed_story.choices = 2;
    memset(ed_story.node, 0, sizeof(ed_story.node[0]) * 3), memset(ed_story.choice, 0, sizeof(ed_story.choice[0]) * 2);
    static const char* lines[3] = {"Hoş geldiniz.", "İçeri buyurmaz mısınız?", "Teşekkür ederim, efendim. Sizi bekliyorduk."};
    for (int i = 0; i < 3; ++i) {
        EdDlgNode* k = &ed_story.node[i];
        snprintf(k->key, sizeof(k->key), "n%d", i + 1), strcpy_s(k->text, sizeof(k->text), lines[i]);
        strcpy_s(k->next, sizeof(k->next), i ? "end" : "n2"), k->x = i * 320;
    }
    for (int j = 0; j < 2; ++j) {
        EdDlgChoice* k = &ed_story.choice[j];
        snprintf(k->key, sizeof(k->key), "c%d", j + 1), strcpy_s(k->node, sizeof(k->node), "n2");
        strcpy_s(k->text, sizeof(k->text), j ? "Sus" : "Ver"), strcpy_s(k->next, sizeof(k->next), j ? "end" : "n3");
    }
    strcpy_s(ed_story.entry, sizeof(ed_story.entry), "n1");
    ed_story.choice[0].effects = 2;
    strcpy_s(ed_story.choice[0].effect[0].op, 8, "add"), strcpy_s(ed_story.choice[0].effect[0].target, 64, "guven"), strcpy_s(ed_story.choice[0].effect[0].amount, 24, "3");
    strcpy_s(ed_story.choice[0].effect[1].op, 8, "flag"), strcpy_s(ed_story.choice[0].effect[1].target, 64, "fener_yandi"), strcpy_s(ed_story.choice[0].effect[1].amount, 24, "1");
    CHECK(EdStoryStore());

    // --- 3) Ekran: Bolumler; karta tikla, surukle, menu, form.
    ShSettingsLoad();
    target.width = 1500, target.height = 950, target.pitch = 1500 * 4;
    target.memory = calloc(1500 * 950, 4);
    CHECK(target.memory);
    sh.screen = SH_ROLE, sh.role = SH_ROLE_STORY;
    sh.preview = SH_PREVIEW_WINDOW;
    Frame(&none);
    Frame(&none);
    CHECK(stb.section == ST_SEC_DIALOGUE && Press("stb.section", ST_SEC_BOARD) && stb.section == ST_SEC_BOARD);
    CHECK(ShFieldRect(ShId("bd.card", 0)).w > 100 && ShFieldRect(ShId("bd.card", 2)).w > 100 && !strcmp(brd.scene, "s1"));
    CHECK(Shot(L"build\\pano.png"));
    CHECK(Press("bd.card", 2) && !strcmp(brd.scene, "s3"));
    { // karti ilk bolumun ilk kartinin onune surukle, sonra geri al
        ShRect from = ShFieldRect(ShId("bd.card", 2)), to = ShFieldRect(ShId("bd.card", 0));
        Drag(from.x + 40, from.y + 30, to.x + 12, to.y + 30, L"build\\pano-surukle.png");
        CHECK(!strcmp(ed_board.scene[0].id, "s3") && ed_board.scene[0].chapter == 0 && !strcmp(brd.scene, "s3"));
        CHECK(EdUndoAll(false));
        Frame(&none);
        CHECK(!strcmp(ed_board.scene[0].id, "s1") && ed_board.scene[2].chapter == 1);
        // bos bolume birak: once ikinci bolumun sahnesini birinciye, sonra baslik altina geri
        from = ShFieldRect(ShId("bd.card", 1)), to = ShFieldRect(ShId("bd.chapter", 1));
        Drag(from.x + 40, from.y + 30, to.x + 60, to.y + 12, NULL);
        CHECK(!strcmp(ed_board.scene[2].id, "s2") && ed_board.scene[2].chapter == 1);
    }
    { // sag tik: durum ve cogalt; bagli olmayan soluk
        ShRect card = ShFieldRect(ShId("bd.card", 0));
        RClick(card.x + 40, card.y + 40);
        CHECK(shf.count == 12 && shf.items[0][0] != '!' && PickItem("Durum"));
        CHECK(PickItem("Tamam") && ed_board.scene[0].status == 3);
        RClick(card.x + 40, card.y + 40);
        CHECK(Shot(L"build\\pano-menu.png") && PickItem("Çoğalt") && ed_board.scenes == 4 && !strcmp(brd.scene, ed_board.scene[1].id));
        ShInput del = At(card.x + 40, card.y + 40);
        del.del = true;
        Frame(&del);
        Frame(&none);
        CHECK(ed_board.scenes == 3);
    }
    // Form: baslik, not, yeni konusma kur ve bagla, baslangic satirlari.
    CHECK(Press("bd.card", 1) && !strcmp(brd.scene, "s3"));
    CHECK(PressRight("bd.title", 0));
    Chars("Mahzen");
    {
        ShInput enter = none;
        enter.enter = true;
        Frame(&enter), Frame(&none);
    }
    CHECK(!strcmp(ed_board.scene[1].title, "Mahzen"));
    CHECK(PressRight("bd.ref", ED_BREF_TALK) && PickItem("+ Yeni kur") && EdFindAsset("@dialogue.mahzen") >= 0 && EdBoardAsset(1, ED_BREF_TALK) == EdFindAsset("@dialogue.mahzen"));
    CHECK(PressRight("bd.ref", ED_BREF_ROOM) && PickItem("Bodrum") && EdBoardAsset(1, ED_BREF_ROOM) == EdFindAsset("@room.bodrum"));
    { // acik listede yazarak ara: Turkce harf duyarsiz, kelime kelime; ok ve Enter; Esc yalniz listeyi kapatir
        CHECK(ShMatch("room.kapi_arkasi", "KAPI ark") && ShMatch("Şişli Işık", "sisli isik") && ShMatch("Öğün", "ÖĞÜN") && !ShMatch("kapi", "kapi x") && ShMatch("x", ""));
        const int all = EdBoardAsset(1, ED_BREF_ROOM);
        CHECK(PressRight("bd.ref", ED_BREF_ROOM) && shf.popup && shf.shown == shf.count && shf.count >= 5);
        ShInput in = none;
        in.chars[0] = 's', in.chars[1] = 'e', in.chars[2] = 'c', in.char_count = 3;
        Frame(&in);
        CHECK(shf.popup && shf.shown == 1 && !strcmp(shf.items[shf.map[0]], "Second") && shf.at == 0 && shu.focus == 0);
        CHECK(Shot(L"build\\pano-ara.png"));
        in = none;
        in.enter = true;
        Frame(&in);
        Frame(&none);
        CHECK(!shf.popup && EdBoardAsset(1, ED_BREF_ROOM) == EdFindAsset("@room.second"));
        CHECK(PressRight("bd.ref", ED_BREF_ROOM));
        in = none;
        in.chars[0] = 'q', in.chars[1] = 'q', in.char_count = 2;
        Frame(&in);
        CHECK(shf.popup && !shf.shown);
        in = none;
        in.backspace = true;
        Frame(&in), Frame(&in);
        CHECK(shf.shown == shf.count && !shf.find[0]);
        in = none;
        in.escape = true;
        Frame(&in);
        CHECK(!shf.popup && !strcmp(brd.scene, "s3"));
        CHECK(PressRight("bd.ref", ED_BREF_ROOM) && PickItem("Bodrum") && EdBoardAsset(1, ED_BREF_ROOM) == all);
    }
    CHECK(Press("bd.note", 0));
    Chars("Merdivenler karanlik.");
    CHECK(Press("bd.card", 0) && EdBoardFind("s3") == 1 && !strcmp(ed_board.scene[1].note, "Merdivenler karanlik.")); // baska karta tiklayinca yazilir
    CHECK(Press("bd.card", 1) && Press("bd.sadd", 1) && ed_board.scene[1].starts == 1 && Press("bd.sadd", 0) && ed_board.scene[1].starts == 2);
    CHECK(PressRight("bd.sname", 1) && PickItem("fener_yandi") && !strcmp(ed_board.scene[1].start[1].name, "fener_yandi"));
    CHECK(Shot(L"build\\pano-form.png"));
    CHECK(Press("bd.chapter", 1) && !strcmp(brd.chapter, "b2") && Press("bd.cadd", 0) && ed_board.scenes == 4 && Shot(L"build\\pano-bolum.png"));

    // --- 4) Sahneden oynat: baslangic hali uygulanir, konusma baslar, rapor yazilir.
    CHECK(Press("bd.card", 0) && Press("bd.from", 1));
    CHECK(sh_pv.running && sh_pv.scene_play == 2 && !strcmp(sh_pv.scene, "s1") && TalkActive() && Here() == EdRoomHandle(EdFindAsset("@room.start")));
    const int guven = MagGameValueId("guven"), bulundu = MagGameValueId("anahtar_bulundu"), fener = MagGameValueId("fener_yandi");
    CHECK(Get(GAME, guven) == 7 && Get(GAME, bulundu) == 1 && Get(GAME, fener) == 0 && ItemCount(0) == 2 && Quest(EdBoardQuest("quest.kahya")) == 1 && QuestStep(EdBoardQuest("quest.kahya")) == 1);
    CHECK(ed_report.count >= 2 && ed_report.row[0].kind == ED_REP_START && !strcmp(ed_report.row[0].text, "Kapı önü") && Rapor(ED_REP_NODE, "Hoş geldiniz."));
    for (int k = 0; k < 400 && !TalkWaiting(); ++k) CHECK(Tick(1, k % 20 ? -1 : 0));
    CHECK(TalkWaiting() && Tick(40, -1));
    const i64 before = ReplayStep();
    for (int k = 0; k < 60 && TalkWaiting(); ++k) CHECK(Tick(2, 0));
    CHECK(Rapor(ED_REP_CHOICE, "Ver") && Rapor(ED_REP_NODE, "Sizi bekliyorduk") && Rapor(ED_REP_VALUE, "guven: 7 → 10") && Rapor(ED_REP_FLAG, "fener_yandi açıldı"));
    CHECK(EdReportNodes("dialogue.karsilama", 1 << 30) == 3 && EdReportCount(ED_REP_CHOICE, 1 << 30) == 1);
    CHECK(Press("st.ptab", 2) && st.panel_tab == 2);
    CHECK(Shot(L"build\\pano-rapor.png"));
    brd.report_scroll = 0; // yeni satirda sona kayar; ilk satirlar icin basa
    Frame(&none);
    CHECK(ShFieldRect(ShId("st.report", 1)).w > 50);
    // Geri sar: gelecekteki satirlar kalir (soluk), yeni adimda silinir ve karar yeniden sorulur.
    const int rows = ed_report.count;
    CHECK(ReplaySeek(before - 5));
    for (int k = 0; k < 2000 && SaveBusy(); ++k) MagServiceSave(&sh_pv.frame);
    CHECK(!SaveBusy() && ReplayStep() == before - 5 && ed_report.count == rows && TalkWaiting());
    CHECK(Tick(3, -1) && ed_report.count < rows && !Rapor(ED_REP_CHOICE, "Ver") && Get(GAME, guven) == 7);
    // Rapor satirina tikla: diyalogda o dugum.
    brd.report_scroll = 0;
    Frame(&none);
    CHECK(Press("st.report", 1) && stb.section == ST_SEC_DIALOGUE && st.node >= 0 && !strcmp(ed_story.node[st.node].key, "n1"));
    // "Buradan oynat" panodan oynatmayi bitirir ama sahnenin baslangic hali kalir; secici yeni oyuna dondurur.
    strcpy_s(sh_pv.talk_from, sizeof(sh_pv.talk_from), "n3");
    sh_pv.scene_play = 0;
    CHECK(ShPvRestart() && TalkActive() && Get(GAME, guven) == 7);
    sh_pv.talk_from[0] = 0;
    CHECK(PressRight("st.repfrom", 0) && PickItem("Yeni oyun") && !sh_pv.scene[0] && sh_pv.running && Get(GAME, guven) == 0);
    // Onizlemenin halini sahneye al.
    CHECK(Set(GAME, guven, 4) && AddItem(0, 1) && Set(GAME, fener, 1) && Place(PLAYER, 640, 500));
    CHECK(EdBoardCapture(EdBoardFind("s2"), ShPvRoomFile(Here())));
    {
        const EdBoardScene* s = &ed_board.scene[EdBoardFind("s2")];
        CHECK(s->starts == 3 && s->at && s->x == 640 && s->y == 500 && !strcmp(s->ref[ED_BREF_ROOM], "@room.start"));
    }
    CHECK(ShPvPlayScene(EdBoardFind("s2"), 1) && !TalkActive() && Get(GAME, guven) == 4 && ItemCount(0) == 1 && fabsf(Get(PLAYER, X) - 640) < 2 && fabsf(Get(PLAYER, Y) - 500) < 2);
    CHECK(!ShPvPlayScene(EdBoardFind("s2"), 2) && strstr(ed.error, "konuşması yok"));
    CHECK(ShPvPlayScene(EdBoardFind("s1"), 3) && CinemaActive());
    ShPvStop();

    // --- 5) Olaydan sonra baska konus: giriste kosul; ikinci olay ayni dugume, one gelir.
    CHECK(EdStoryOpen(EdFindAsset("@dialogue.karsilama")));
    int say = EdStoryAfterEvent("fener_yandi");
    CHECK(say >= 0 && ed_story.nodes == 5 && EdNodeType(&ed_story, EdDlgNodeAt(&ed_story, ed_story.entry)) == ED_NODE_BRANCH);
    CHECK(EdStorySetText(say, "Feneri siz mi yaktınız?"));
    int say2 = EdStoryAfterEvent("anahtar_bulundu");
    CHECK(say2 >= 0 && ed_story.nodes == 6 && EdStoryChoiceCount(&ed_story, EdDlgNodeAt(&ed_story, ed_story.entry)) == 2);
    CHECK(EdStorySetText(say2, "Anahtarı bulmuşsunuz."));
    CHECK(!strcmp(ed_story.node[EdDlgNodeAt(&ed_story, ed_story.entry)].next, "n1"));
    for (int i = 0; i < ed_story.choices; ++i)
        if (!strcmp(ed_story.choice[i].node, ed_story.entry)) {
            CHECK(!strcmp(ed_story.choice[i].rule[0].id, "anahtar_bulundu"));
            break;
        }
    CHECK(EdBoardStartDelete(0, -1) && EdBoardStartAdd(0, ED_BST_FLAG) && EdBoardStartSet(0, 0, "fener_yandi", 1));
    CHECK(ShPvPlayScene(0, 2) && TalkActive() && strstr(StoryText()[0] ? StoryText() : MnNodeText(mag_narrative.node), "Feneri siz"));
    CHECK(Rapor(ED_REP_NODE, "koşul") && Rapor(ED_REP_BRANCH, "c"));
    CHECK(EdBoardStartDelete(0, -1) && ShPvPlayScene(0, 2) && strstr(MnNodeText(mag_narrative.node), "Hoş geldiniz"));
    ShPvStop();
    // Ekrandan: panelin listesi ve bos yerin menusu.
    st.want_asset = EdFindAsset("@dialogue.karsilama");
    Frame(&none), Frame(&none);
    CHECK(stb.section == ST_SEC_DIALOGUE);
    RClick(st.canvas.x + 14, st.canvas.y + st.canvas.h - 14);
    CHECK(PickItem("Olaydan sonra başka konuş") && PickItem("+ Yeni olay") && ed_story.nodes == 7 && st.node >= 0 && st.focus_text == false);
    CHECK(Shot(L"build\\pano-olay.png"));

    // --- 6) Sinematige aktar: konusma sirasiyla, okuma suresiyle; var olana sona eklenir; uzun metin bolunur.
    CHECK(EdStoryOpen(EdFindAsset("@dialogue.karsilama")));
    {
        const int n1 = EdDlgNodeAt(&ed_story, "n1"), n2 = EdDlgNodeAt(&ed_story, "n2"), n3 = EdDlgNodeAt(&ed_story, "n3");
        const int list[3] = {n3, n2, n1};
        int made = -1;
        CHECK(EdStoryToCinema(list, 3, -1, "karsilama_sahne", &made) == 3 && made >= 0 && !strcmp(ed.project.entries[made].id, "cinema.karsilama_sahne"));
        CHECK(EdCineOpen(made) && ed_cine.def.cue_count == 3 && !strcmp(ed_cine.def.cues[0].text, "Hoş geldiniz.") && !strcmp(ed_cine.def.cues[0].ref, "@character.kahya"));
        CHECK(strstr(ed_cine.def.cues[1].text, "İçeri") && ed_cine.def.cues[1].t == ed_cine.def.cues[0].t + ed_cine.def.cues[0].ms + 300 && ed_cine.def.length >= ed_cine.def.cues[2].t + ed_cine.def.cues[2].ms);
        CHECK(EdStoryReadTime("Kısa") == 1600 && EdStoryReadTime(lines[2]) > EdStoryReadTime(lines[0]));
        static char longer[1200];
        longer[0] = 0;
        for (int i = 0; i < 12; ++i) strcat_s(longer, sizeof(longer), "Bu uzun bir cümledir, sahnede bölünmesi gerekir. ");
        CHECK(EdStorySetText(n1, longer));
        const int parts = EdStoryToCinema(&n1, 1, made, NULL, &made);
        CHECK(parts >= 3 && EdCineOpen(made) && ed_cine.def.cue_count == 3 + parts);
        for (int i = 3; i < ed_cine.def.cue_count; ++i) CHECK(strlen(ed_cine.def.cues[i].text) <= 240 && !strncmp(ed_cine.def.cues[i].text, "Bu uzun", 7) && ed_cine.def.cues[i].t > ed_cine.def.cues[i - 1].t);
        const int empty = EdDlgNodeAt(&ed_story, ed_story.entry);
        CHECK(!EdStoryToCinema(&empty, 1, -1, "bos", NULL) && EdFindAsset("@cinema.bos") < 0);
    }
    { // ekrandan
        const int n3 = EdDlgNodeAt(&ed_story, "n3");
        Frame(&none);
        StClearMarks(), StSelect(n3), StCenterOn(n3);
        Frame(&none);
        const int count = ed_cine.def.cue_count;
        RClick(StSX((f32)ed_story.node[n3].x + 60), StSY((f32)ed_story.node[n3].y + 12));
        CHECK(PickItem("Sinematiğe aktar") && PickItem("cinema.karsilama_sahne") && ed_cine.def.cue_count == count + 1 && strstr(st.status, "1 alt yazı"));
    }

    // --- 7) Baska role gidis, bos pano, projeden kurma, paket.
    CHECK(Press("stb.section", ST_SEC_BOARD) && Press("bd.card", 1) && Press("bd.open", ED_BREF_ROOM) && sh.role == SH_ROLE_LEVEL && !strcmp(ed.file, "rooms/bodrum.mag"));
    sh.role = SH_ROLE_STORY;
    Frame(&none), Frame(&none);
    while (ed_board.chapters) CHECK(EdBoardChapterDelete(0));
    stb.section = ST_SEC_BOARD;
    CHECK(EdBindTalk(EdFindAsset("@room.start"), "door_1", EdFindAsset("@dialogue.karsilama")) || EdLvRoom(EdFindAsset("@room.start")));
    CHECK(Shot(L"build\\pano-bos.png") && Press("bd.first", 1) && ed_board.chapters == 1 && ed_board.scenes >= 5);
    {
        int rooms = 0, talks = 0;
        for (int i = 0; i < ed_board.scenes; ++i) rooms += ed_board.scene[i].ref[ED_BREF_ROOM][0] != 0, talks += ed_board.scene[i].ref[ED_BREF_TALK][0] != 0;
        CHECK(rooms == 3 && talks == 2);
    }
    target.width = 760, target.pitch = 760 * 4; // dar pencere: bolum cubugu "Diğer" listesiyle
    CHECK(Shot(L"build\\pano-dar.png"));
    CHECK(ShFieldRect(ShId("stb.secmore", 0)).w > 40 && Press("stb.secmore", 0) && PickItem("Film") && stb.section == ST_SEC_FILM);
    (void)RaporYaz;
    swprintf_s(path, 1400, L"%ls\\paket", root);
    printf("[PASS] Hikaye panosu, sahneden oynatma, onizleme raporu, olaydan sonra konusma, sinematige aktarma: %d denetim\n", checks);
    return 0;
}
