// Eksikler 7, editor: hikaye araclari kod yazmadan. Olay sayfasinin hikaye eylemleri (incele, yakindan goster, tus istemi,
// konusma, gorev, defter) ve kosullari (sayac, gorev), "incelenebilir" davranisi, belgeler (sayfa, resim, yarim kalan yazi),
// karakterin baska adi ve gorunusu, degerler panelinin sayaclari, defter ekrani, bolunen yazi, defterin kaynagi ve denetimler.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lru.status,st.status,Error(),MagRoomError());return 1;}}while(0)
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
static void Chars(const char* text, bool multiline) { // odaktaki alana: hepsini sec, sil, yaz, bitir
    ShInput in = none;
    in.select_all = true;
    Frame(&in);
    in.select_all = false, in.backspace = true;
    for (int i = 0; i < 40; ++i) Frame(&in);
    in.backspace = false;
    while (*text) {
        in.char_count = 0;
        in.enter = multiline && *text == '\n';
        if (in.enter) ++text;
        for (; *text && *text != '\n' && !in.enter && in.char_count < 12; ++text) in.chars[in.char_count++] = (u32)(unsigned char)*text;
        Frame(&in);
    }
    in.char_count = 0, in.enter = false;
    if (!multiline) in.enter = true, Frame(&in), Frame(&none);
}
static bool Type(const char* key, int index, const char* text) {
    if (!Seen(key, index)) return false;
    ShRect r = ShFieldRect(ShId(key, index));
    Click((ShRect){r.x + r.w * (key[3] == 'c' && key[5] == 'n' ? 0.25f : 0.62f), r.y, 4, r.h}); // "ru.c.n": sagda -/+ var
    Chars(text, false);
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
    ShInput in = none;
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
static bool HasRef(const char* ref, const char* needle) {
    int a = EdFindAsset(ref);
    return a >= 0 && HasFile(ed.project.entries[a].file, needle);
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
static bool Use(const char* name) {
    int o = Find(name);
    return o >= 0 && Place(PLAYER, Get(o, X) + 10, Get(o, Y) + 70) && Steps(2, -1) && Steps(1, KEY_E) && Steps(2, -1);
}
static int Errors(void) { // project_check hatalari
    static MagProjectReport report;
    ed.links_stale = true;
    EdRefreshLinks();
    mag_project = ed.project;
    MagCheckProject(&report, stderr);
    return report.errors;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-storyed-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    {
        u32 px[16 * 16];
        for (int i = 0; i < 256; ++i) px[i] = 0xFF30A060;
        swprintf_s(png, 1200, L"%ls\\foto.png", folder);
        CHECK(AseSavePng(png, px, 16, 16) && EdImportImage(png, "foto") >= 0);
    }
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER, "teyze") >= 0 && EdNewContent(MAG_CONTENT_ITEM, "zil") >= 0);
    CHECK(EdNewDialogue("ilk", EdFindAsset("@character.teyze")) >= 0 && EdNewDialogue("ikinci", EdFindAsset("@character.teyze")) >= 0);
    CHECK(EdNewQuest("kapi", "Kapıyı bul", 3) >= 0 && EdNewQuest("mektup", "Mektubu oku", 1) >= 0);
    int start = EdFindAsset("@room.start");
    {
        wchar_t path[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[start].file, path, 1024) &&
              EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 300 450\nprop masa 600 400 60 40 885533\nprop dolap 900 400 60 40 885533\n"));
    }
    CHECK(EdLvRoom(EdFindAsset("@room.start")));
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;

    // A. Olay sayfasi: davranistan gelen kural, sonra hikaye eylemleri.
    sh.screen = SH_ROLE, sh.role = SH_ROLE_LEVEL, sh.preview = SH_PREVIEW_RIGHT, sh.selected_asset = start;
    {
        int kinds[16], n = EdBehaviors("masa", kinds);
        bool inspect = false;
        for (int i = 0; i < n; ++i) inspect |= kinds[i] == ED_BEH_INSPECT;
        CHECK(inspect && EdAddBehavior("masa", ED_BEH_INSPECT) && ed_rule_count == 1 && !strcmp(ed_rules[0].act[0].kind, "inspect"));
        CHECK(HasRef("@script.main", "Inspect(\"Burada bir şey var.\");"));
    }
    lv.mode = LV_MODE_RULES, ed_rule_focus = 0;
    Frame(&none), Frame(&none);
    CHECK(lru.sel == 0 && Type("ru.a.a", 0, "Eski bir masa") && !strcmp(ed_rules[0].act[0].text, "Eski bir masa"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 1, "Görevi başlat") && !strcmp(ed_rules[0].act[1].kind, "queststart"));
    CHECK(!strcmp(ed_rules[0].act[1].arg, "@quest.kapi") && HasRef("@script.main", "StartQuest(QUEST_KAPI);"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 2, "Tuş istemi göster") && HasRef("@script.main", "Tip(\"{key use} bas.\");"));
    CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 3, "Deftere yaz") && HasRef("@script.main", "JournalAdd();"));
    Shot(L"build\\story-kit-rules.png");
    CHECK(shu.overflow == 0);
    {   // ikinci kural: gorev surerken resimli inceleme, sonra gorev biter
        int r = EdRuleNew("dolap", "use");
        CHECK(r == 1);
        ed_rule_focus = r;
        Frame(&none), Frame(&none);
        CHECK(lru.sel == r && Press("ru.cadd", 0) && Secenek("ru.c.k", 0, "Görev sürüyor") && !strcmp(ed_rules[r].cond[0].arg, "@quest.kapi"));
        CHECK(Press("ru.cadd", 0) && Secenek("ru.c.k", 1, "Oynanış sayacı en az") && !strcmp(ed_rules[r].cond[1].arg, "deaths"));
        CHECK(Type("ru.c.n", 4, "2") && ed_rules[r].cond[1].n == 2 && HasRef("@script.main", "PlayCount(COUNT_DEATHS) >= 2"));
        CHECK(Secenek("ru.a.k", 0, "Yakından göster") && !strcmp(ed_rules[r].act[0].arg, "@image.foto"));
        CHECK(Type("ru.a.a", 1000, "Eski foto") && HasRef("@script.main", "LookAt(\"@image.foto\", \"Eski foto\");"));
        CHECK(Press("ru.aadd", 0) && Secenek("ru.a.k", 1, "Görevi bitir") && HasRef("@script.main", "EndQuest(QUEST_KAPI, true);"));
        CHECK(HasRef("@script.main", "Quest(QUEST_KAPI) == 1"));
    }
    {   // ucuncu: olurse konusma (ikinci diyalog, numarasi 1), oyuncunun animasyonu
        int r = EdRuleNew("dolap", "use");
        CHECK(r == 2);
        EdRule* q = &ed_rules[r];
        q->conds = 1;
        strcpy_s(q->cond[0].kind, sizeof(q->cond[0].kind), "questdone"), strcpy_s(q->cond[0].arg, sizeof(q->cond[0].arg), "@quest.kapi");
        strcpy_s(q->act[0].kind, sizeof(q->act[0].kind), "talk"), strcpy_s(q->act[0].arg, sizeof(q->act[0].arg), "@dialogue.ikinci"), q->act[0].text[0] = 0;
        CHECK(EdRulesSave() && HasRef("@script.main", "Talk(DIALOGUE_IKINCI);"));
    }
    {   // kural metni dosyadan aynen geri gelir (yazida bosluk, gorselin yaninda yazi)
        static EdRule kept[4];
        int n = ed_rule_count;
        memcpy(kept, ed_rules, sizeof(EdRule) * (size_t)n);
        CHECK(n == 3 && EdRulesLoad() && ed_rule_count == n);
        for (int i = 0; i < n; ++i)
            for (int k = 0; k < kept[i].acts; ++k)
                CHECK(!strcmp(kept[i].act[k].kind, ed_rules[i].act[k].kind) && !strcmp(kept[i].act[k].arg, ed_rules[i].act[k].arg) &&
                      !strcmp(kept[i].act[k].text, ed_rules[i].act[k].text));
        CHECK(!strcmp(ed_rules[1].act[0].text, "Eski foto"));
    }
    CHECK(Errors() == 0);

    // B. Belgeler: yeni belge, sayfa yazisi, resim, sayfa ekle/sil; yazarken baska belgeye gecince yazi kendi belgesinde kalir.
    sh.role = SH_ROLE_STORY, sh.selected_asset = EdFindAsset("@dialogue.ilk");
    Frame(&none), Frame(&none);
    CHECK(Press("stb.section", ST_SEC_DOC) && stb.section == ST_SEC_DOC && Press("stb.doc", 1000));
    int belge = EdFindAsset("@item.belge1");
    CHECK(belge >= 0 && stb.doc == belge && HasRef("@item.belge1", "page Belgenin metni."));
    CHECK(Press("stb.doc", 1000) && EdFindAsset("@item.belge2") >= 0);
    Frame(&none);
    belge = EdFindAsset("@item.belge1");
    CHECK(Press("stb.doc", 0) && stb.doc == belge);
    CHECK(Press("stb.doctext", 0));
    Chars("Sevgili Kate,\ngel", true);
    CHECK(Press("stb.doc", 1) && stb.doc == EdFindAsset("@item.belge2")); // yazi bitmeden baska belge
    CHECK(HasRef("@item.belge1", "page Sevgili Kate,\\ngel") && HasRef("@item.belge2", "page Belgenin metni."));
    CHECK(Press("stb.doc", 0) && Press("stb.docadd", 0));
    {
        static EdPage page[MAG_ITEM_PAGES];
        char name[64];
        belge = EdFindAsset("@item.belge1");
        CHECK(EdItemPages(belge, page, name, sizeof(name)) == 2 && !strcmp(page[0].text, "Sevgili Kate,\ngel") && !page[1].text[0]);
        CHECK(Secenek("stb.docimage", 1, "@image.foto") && HasRef("@item.belge1", "page_image @image.foto"));
        CHECK(EdItemPages(belge, page, name, sizeof(name)) == 2 && !strcmp(page[1].picture, "@image.foto") && !page[0].picture[0]);
        CHECK(Press("stb.docop", 4) && EdItemPages(belge, page, name, sizeof(name)) == 2 && !strcmp(page[0].picture, "@image.foto")); // yukari
        CHECK(Press("stb.docop", 1) && EdItemPages(belge, page, name, sizeof(name)) == 2 && !strcmp(page[1].picture, "@image.foto")); // asagi
        CHECK(shu.overflow == 0);
        Shot(L"build\\story-kit-doc.png");
        strcpy_s(page[0].text, sizeof(page[0].text), "a # b");
        CHECK(EdItemSetPages(belge, page, 2) && EdItemPages(belge, page, name, sizeof(name)) == 2 && !strchr(page[0].text, '#'));
        CHECK(Press("stb.docop", 6) && EdItemPages(belge, page, name, sizeof(name)) == 1);
        CHECK(!EdItemSetPages(belge, page, 13));
        CHECK(Type("stb.docname", 0, "Kate mektubu") && HasRef("@item.belge1", "name Kate mektubu"));
        page[0].picture[0] = 0, strcpy_s(page[0].picture, sizeof(page[0].picture), "@image.foto");
        CHECK(EdItemSetPages(belge, page, 1) && Errors() == 0);
    }

    // C. Karakter: baska ad ve konusma gorunusu.
    int teyze = EdFindAsset("@character.teyze");
    sh.selected_asset = teyze;
    Frame(&none), Frame(&none);
    CHECK(stb.section == ST_SEC_CHARACTER);
    stb.form_scroll = 100000;
    Frame(&none), Frame(&none);
    CHECK(Press("stb.addalias", 0) && HasRef("@character.teyze", "name_if|Yeni ad|flag|"));
    {
        EdAlias list[MN_ALIASES + 1];
        CHECK(EdCharacterAliases(teyze, "name_if", list) == 1 && EdCharacterLook(teyze, "speed", "60") && EdCharacterLook(teyze, "text", "C0A080"));
        CHECK(HasRef("@character.teyze", "look|speed|60") && EdCharacterLook(teyze, "speed", NULL) && !HasRef("@character.teyze", "look|speed"));
        CHECK(!EdCharacterLook(teyze, "speed", "5000") && EdCharacterLook(teyze, "plate", "@image.foto") && Errors() == 0);
        CHECK(!EdCharacterLook(teyze, "voice", "@sound.yok") || Errors() > 0); // olmayan ses denetimde gorunur
        CHECK(EdCharacterLook(teyze, "voice", NULL) && Errors() == 0);
    }

    // D. Defter: kaynak diyalog ayari, hazir ekran, bolunen yazi kaybolmaz.
    sh.selected_asset = EdFindAsset("@dialogue.ikinci");
    stb.section = ST_SEC_DIALOGUE;
    Frame(&none), Frame(&none);
    {
        char v[80];
        CHECK(EdSetSettingKey("journal", "@dialogue.ikinci") && EdSettingValue("journal", v, sizeof(v)) && !strcmp(v, "@dialogue.ikinci"));
        CHECK(Errors() == 0);
        int a = EdReadyScreenAdd("journal", NULL);
        CHECK(a >= 0 && EdUiOpen(a) && ed_ui.def.count > 4);
        int note = -1, list = -1;
        for (int i = 0; i < ed_ui.def.count; ++i) {
            if (!strcmp(ed_ui.def.item[i].name, "note")) note = i;
            if (!strcmp(ed_ui.def.item[i].name, "notes")) list = i;
        }
        CHECK(note >= 0 && list >= 0 && ed_ui.def.item[note].wrap && !strcmp(ed_ui.def.item[list].source, "notes"));
        CHECK(EdUiSet(note, "size", "2") && HasRef("@ui.journal", "wrap=true") && ed_ui.def.item[note].wrap); // yazinca dusmez
        CHECK(EdUiSet(note, "wrap", "false") && !ed_ui.def.item[note].wrap && EdUiSet(note, "wrap", "true") && ed_ui.def.item[note].wrap);
        CHECK(EdReadyScreens() >= 0 && Errors() == 0);
        sh.role = SH_ROLE_UI, sh.selected_asset = EdFindAsset("@ui.journal");
        Frame(&none), Frame(&none);
        UiOpenAsset(sh.selected_asset, &sh.selected_asset);
        uiv.sel = note;
        Frame(&none), Frame(&none);
        CHECK(Seen("ui.wrap", 0) && Press("ui.wrap", 0) && !ed_ui.def.item[note].wrap && Press("ui.wrap", 0) && ed_ui.def.item[note].wrap);
        uiv.sel = list;
        Frame(&none), Frame(&none);
        CHECK(Seen("ui.source", 0) && Seen("ui.row", 0) && shu.overflow == 0);
        Shot(L"build\\story-kit-journal.png");
    }

    // E. Degerler paneli: sayac arttir, bayragi ortak yap.
    CHECK(EdAddGameName("kapi_acik", true));
    sh.role = SH_ROLE_STORY, sh.selected_asset = EdFindAsset("@dialogue.ilk"), st.panel_tab = 1;
    Frame(&none), Frame(&none);
    if (sh_pv.running && mag_started) {
        CHECK(Seen("st.cplus", COUNT_DEATHS));
        int before = PlayCount(COUNT_DEATHS);
        CHECK(Press("st.cplus", COUNT_DEATHS) && PlayCount(COUNT_DEATHS) == before + 1 && Press("st.cminus", COUNT_DEATHS) && PlayCount(COUNT_DEATHS) == before);
        int flag = 0;
        while (flag < ed.project.flag_count && strcmp(ed.project.flags[flag], "kapi_acik")) ++flag;
        CHECK(flag < ed.project.flag_count && Seen("st.vflag", flag));
        ShRect r = ShFieldRect(ShId("st.vflag", flag));
        ShInput in = none;
        in.inside = true, in.mx = r.x + 20, in.my = r.y + r.h * 0.5f, in.rpressed = true;
        Frame(&in), Frame(&none);
        CHECK(shf.popup == ShId("st.vmenu", 0));
        Click(ShFieldRect(ShId("sh.menu", 0)));
        CHECK(HasFile("project.mag", "flag kapi_acik forever") && ed.project.flag_forever[flag]);
    } else
        CHECK(!"onizleme calismiyor");

    // F. Oyunda: kurallar gercekten calisir.
    ShPvStop();
    CHECK(EdSetSettingKey("menu", NULL) && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Engine_Start(1280, 720) && Steps(3, -1));
    CHECK(Use("masa") && Talking() && !strcmp(mag_dialog, "Eski bir masa") && Quest(0) == 1 && JournalCount() == 1);
    for (int i = 0; i < 40 && Talking(); ++i) CHECK(Steps(1, KEY_E));
    CHECK(Use("dolap") && !Talking()); // olum sayaci 2'den az
    mag_tale.counts[COUNT_DEATHS] = 2;
    CHECK(Use("dolap") && Talking() && !strcmp(mag_tale.look, "@image.foto") && Quest(0) == 2);
    for (int i = 0; i < 40 && Talking(); ++i) CHECK(Steps(1, KEY_E));
    CHECK(Use("dolap") && TalkActive() && mag_narrative.dialogue == MnJumpTarget(&mag_narrative_def, "@dialogue.ikinci"));
    EdStop();
    fprintf(stderr, "PASS story_kit_editor (%d checks)\n", checks);
    return 0;
}
