// Kullanim kilavuzunun (docs/kullanici/KILAVUZ.md) "Kayip Anahtar" oyunu: kilavuzdaki adimlar sirasiyla, yalniz ekrandaki
// dugmelerle yapilir ve kilavuzun ekran goruntuleri buradan cikar (build/guide-*.png). Kilavuzda yazan bir dugme kalkar ya
// da yer degistirirse bu test duser. Ornek dosyalar: examples/kilavuz (tools/make_guide_samples.py).
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / lv %s / st %s / cv %s / so %s / ui %s / %s\n",__LINE__,#x,ed.error,lv.status,st.status,cv.status,so.status,uiv.status,Error());Shot(L"build\\guide-fail.png");return 1;}}while(0)
#include "click_driver.h"
static wchar_t samples[1024];
static const wchar_t* Sample(const wchar_t* name) {
    static wchar_t path[1200];
    swprintf_s(path, 1200, L"%ls\\%ls", samples, name);
    return path;
}
static bool DropAt(const wchar_t* name, int wx, int wy) { // ornek dosyayi odanin wx, wy noktasina birakir
    Frame(&none);
    ShDropFile(Sample(name), lv.canvas_rect.x + ((f32)wx - lv.pan_x) * lv.zoom, lv.canvas_rect.y + ((f32)wy - lv.pan_y) * lv.zoom);
    Frame(&none), Frame(&none);
    return EdPropIndex("x") < 0;
}
static bool ClickRoom(int wx, int wy, bool right) {
    Frame(&none);
    MouseAt(lv.canvas_rect.x + ((f32)wx - lv.pan_x) * lv.zoom, lv.canvas_rect.y + ((f32)wy - lv.pan_y) * lv.zoom, right);
    return true;
}
static bool ClickProp(const char* name, bool right) { // nesnenin gorselinin ortasi
    const int i = EdPropIndex(name);
    if (i < 0) return fprintf(stderr, "nesne yok: %s\n", name), false;
    const MagLayoutProp* p = &ed.doc.props[i];
    return ClickRoom(p->x + p->w / 2, p->y + p->d / 2 - 6, right) && lo.sel_kind == LO_SEL_PROP && lo.sel == i;
}
static bool Row(const char* title) { // sol varlik listesinden adiyla
    const int a = EdFindAsset(title);
    if (a < 0) return false;
    sh.selected_asset = a;
    Frame(&none), Frame(&none);
    return true;
}
static bool Preview(void) { // onizleme bir kac adim oynasin: ekran goruntusunde oyun gorunur
    Frame(&none);
    if (!Steps(90, 0)) return fprintf(stderr, "onizleme durdu: %s\n", sh_pv.status), false;
    Frame(&none);
    return true;
}
int main(void) {
    int checks = 0;
    { // Test rolunun botlari bu exe'yi isci olarak acar
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv && argc >= 3 && !wcscmp(argv[1], L"--bot-worker")) {
            const int code = EdBotWorker(argv[2]);
            LocalFree(argv);
            return code;
        }
        if (argv) LocalFree(argv);
    }
    wchar_t base[1024], root[1100], project[1200], manifest[1300];
    if (!GetTempPathW(1024, base) || !GetFullPathNameW(L"examples\\kilavuz", 1024, samples, NULL)) return 1;
    swprintf_s(root, 1100, L"%lsmag-guide-%lu", base, GetCurrentProcessId());
    target.width = 1600, target.height = 940, target.pitch = 1600 * 4;
    target.memory = calloc(1600u * 940u, 4);
    if (!target.memory) return 1;
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;

    // Bolum 1: bos proje, baslangic ekrani.
    swprintf_s(project, 1200, L"%ls\\Kay\x0131p Anahtar", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    ShRecentAdd(manifest);
    sh.screen = SH_START;
    Frame(&none), Frame(&none);
    CHECK(Shot(L"build\\guide-01-baslangic.png"));

    // Bolum 2: oda. Baslik, boy, duvar gorunusu, esyalar, Nermin Teyze.
    ShOpenRole(SH_ROLE_LEVEL);
    CHECK(Row("@room.start") && Press("lv.tab", LV_MODE_OBJECTS));
    CHECK(Type("li.title", 0, "Nermin Teyze'nin evi") && Type("li.rw", 0, "1120") && Type("li.rh", 0, "672"));
    CHECK(Press("li.wready", 1) && Type("li.rc", 0, "5B4636") && ed.doc.background == 0x5B4636);
    CHECK(Preview() && Shot(L"build\\guide-02-oda.png"));
    CHECK(DropAt(L"dolap.png", 250, 250) && EdPropIndex("dolap") >= 0);
    CHECK(DropAt(L"masa.png", 520, 330) && EdPropIndex("masa") >= 0);
    CHECK(DropAt(L"saksi.png", 960, 250) && EdPropIndex("saksi") >= 0);
    CHECK(DropAt(L"nermin.png", 720, 330) && EdPropIndex("nermin") >= 0);
    CHECK(Preview() && Shot(L"build\\guide-03-esyalar.png"));

    // Bolum 3: kahraman. Aseprite dosyasi birakilir, oyuncunun animasyonu yapilir.
    ShOpenRole(SH_ROLE_ANIMATION);
    Frame(&none);
    ShDropFile(Sample(L"kahraman.aseprite"), 700, 500);
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@anim.kahraman") >= 0 && Press("an.player", 0));
    char value[96];
    CHECK(EdSettingValue("player_animation", value, sizeof(value)) && !strcmp(value, "@anim.kahraman"));
    CHECK(Preview() && Shot(L"build\\guide-04-kahraman.png"));

    // Bolum 4: karakter ve portreler.
    ShOpenRole(SH_ROLE_STORY);
    Frame(&none);
    CHECK(Press("stb.section", ST_SEC_CHARACTER) && Press("stb.char", 1000) && Ask("Nermin Teyze"));
    {
        static wchar_t one[1200];
        wcscpy_s(one, 1200, Sample(L"nermin_normal.png"));
        const wchar_t* two[2] = {one, Sample(L"nermin_mutlu.png")};
        ShDropFiles(two, 2, 900, 500);
    }
    Frame(&none), Frame(&none);
    CHECK(Has("@character.nermin_teyze", "portrait|normal|@image.") && Has("@character.nermin_teyze", "portrait|mutlu|@image."));
    CHECK(Preview() && Shot(L"build\\guide-05-karakter.png"));

    // Bolum 5: konusma, secenekler, bayrak, gorev, kosul.
    CHECK(Press("stb.section", ST_SEC_DIALOGUE) && Press("st.first", 0));
    Frame(&none), Frame(&none);
    {
        const ShRect b = st.views[0].box;
        MouseAt(b.x + 20, b.y + 10, false);
    }
    CHECK(st.node >= 0 && Type("st.text", st.node, "Bahçe kapısının anahtarını kaybettim. Yardım eder misin?"));
    while (ed_story.choices < 2) CHECK(Press("st.cadd", 0));
    CHECK(Type("st.ctext", 0, "Tabii, ararım.") && Type("st.ctext", 1, "Anahtarı buldum!"));
    CHECK(Press("st.copen", 0) && Press("st.eadd", 50000) && Ask("Anahtarı arıyor"));
    CHECK(Press("st.eadd", 50000) && Secenek("st.eop", 50001, "Görev başlat") && Ask("Kayıp anahtar"));
    CHECK(Press("st.conce", 0));
    CHECK(Press("st.copen", 1) && Press("st.radd", 1) && Secenek("st.rkind", 8, "Eşya") && Ask("Bahçe anahtarı"));
    CHECK(Press("st.eadd", 50001) && Secenek("st.eop", 50008, "Görev ilerlet") && Press("st.conce", 1));
    CHECK(EdFindAsset("@item.bahce_anahtari") >= 0 && EdFindAsset("@quest.kayip_anahtar") >= 0 && ed.project.flag_count == 1);
    // Ikinci cevabin ardindan tesekkur: yeni kart, mutlu yuz.
    CHECK(Secenek("st.cnext", 1, "+ Yeni konuşma kartı") && ed_story.nodes == 2 && st.node == 1);
    CHECK(Type("st.text", 1, "Çok teşekkür ederim! Bahçe artık senin.") && Secenek("st.mood", 0, "mutlu"));
    CHECK(Has("@dialogue.diyalog1", "mutlu") && !strcmp(ed_story.choice[1].next, ed_story.node[1].key));
    {
        CHECK(Press("st.tool", 4)); // Sigdir
        const ShRect b = st.views[0].box;
        MouseAt(b.x + 20, b.y + 10, false);
    }
    CHECK(st.node == 0);
    CHECK(Preview() && Shot(L"build\\guide-06-konusma.png"));
    CHECK(Press("st.play", 0) && Steps(150, 0) && Talking() && Shot(L"build\\guide-07-onizleme.png"));

    // Bolum 6: konusma Nermin'e baglanir; dolabin kurali; kapinin kilidi.
    ShOpenRole(SH_ROLE_LEVEL);
    CHECK(Row("@room.start") && ClickProp("nermin", false) && Secenek("li.talk", 0, "@dialogue."));
    CHECK(Has("@room.start", "talk nermin @dialogue."));
    CHECK(Press("lv.tab", LV_MODE_RULES) && Secenek("ru.new", 0, "dolap"));
    CHECK(Press("ru.cadd", 0) && Press("ru.cadd", 0) && Secenek("ru.c.k", 1, "Bayrak açık") && !strcmp(ed_rules[lru.sel].cond[1].kind, "flag"));
    CHECK(Secenek("ru.a.k", 0, "Eşya ver"));
    CHECK(Press("ru.aadd", 0) && Type("ru.a.a", 1, "Dolabın arkasında bir anahtar buldun."));
    CHECK(Preview() && Shot(L"build\\guide-08-kural.png"));

    // Bolum 7: kapi. Bahce odasi, kilit, kapinin gorseli.
    CHECK(Press("lv.tab", LV_MODE_OBJECTS));
    EdStructureRefresh();
    CHECK(ed_door_count == 1);
    {
        int x, y, w, h;
        EdDoorRect(&ed_doors[0], &ed.doc, &x, &y, &w, &h);
        CHECK(ClickRoom(x + w / 2, y + h / 2, false) && lo.sel_kind == LO_SEL_DOOR);
    }
    CHECK(Secenek("li.lock", 0, "@item.bahce_anahtari") && Has("@room.start", "lock @item.bahce_anahtari"));
    CHECK(Preview() && Shot(L"build\\guide-09-kapi.png"));
    CHECK(Press("li.dgo", 0));
    Frame(&none), Frame(&none);
    CHECK(ed.asset == EdFindAsset("@room.second") && Type("li.title", 0, "Bahçe") && Press("li.wready", 0) && Type("li.rc", 0, "3F5B3A"));
    CHECK(DropAt(L"agac.png", 420, 220) && DropAt(L"agac.png", 700, 330) && EdPropIndex("agac2") >= 0);
    CHECK(EdFindAsset("@image.agac_2") < 0); // ayni resim ikinci kez alinmaz
    CHECK(Preview() && Shot(L"build\\guide-10-bahce.png"));

    // Bolum 8: ses. Ruzgar bahcede, adim sesi her yerde.
    ShOpenRole(SH_ROLE_SOUND);
    Frame(&none);
    ShDropFile(Sample(L"ruzgar.wav"), 700, 500);
    Frame(&none);
    ShDropFile(Sample(L"adim.wav"), 700, 500);
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@sound.ruzgar") >= 0 && EdFindAsset("@sound.adim") >= 0);
    CHECK(Secenek("so.room", 0, "@room.second") && Secenek("so.amb", 0, "ruzgar") && Has("@room.second", "ambience @sound.ruzgar"));
    CHECK(Press("so.addfloor", 0) && !strcmp(EdFootstepSound("default"), "@sound.adim"));
    CHECK(Press("so.feet", 0) && Has("@anim.kahraman", "event walk 2 1") && !Seen("so.feet", 0));
    CHECK(Preview() && Shot(L"build\\guide-11-ses.png"));

    // Bolum 9: arayuz.
    ShOpenRole(SH_ROLE_UI);
    Frame(&none);
    CHECK(Preview() && Shot(L"build\\guide-12-arayuz.png"));
    CHECK(Press("ui.make", 1) && EdFindAsset("@ui.main_menu") >= 0 && EdFindAsset("@ui.pause") >= 0);
    CHECK(Has("@ui.main_menu", "text=\"Kayıp Anahtar\""));
    CHECK(Preview() && Shot(L"build\\guide-13-menu.png"));

    // Bolum 10: acilis sahnesi ve odaya baglanmasi; son sahne ve onu acan kural.
    ShOpenRole(SH_ROLE_CINEMA);
    Frame(&none);
    CHECK(Press("cv.template", ED_CINE_OPENING));
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@cinema.acilis") >= 0);
    {
        int cue = -1;
        for (int i = 0; i < ed_cine.def.cue_count && cue < 0; ++i)
            if (ed_cine.def.cues[i].kind == MAG_CC_SAY) cue = i;
        CHECK(cue >= 0 && Press("cv.cue", cue) && cv.sel == CV_SEL_CUE && CvNow() > ed_cine.def.cues[cue].t);
        CHECK(Type("cv.text", 0, "O sabah Nermin Teyze'nin sesi bütün sokağı uyandırdı."));
        CHECK(Press("cv.cue", cue + 1) && Type("cv.text", 0, "Yine bir şeyini kaybetmiş olmalıydı."));
        CHECK(Press("cv.cue", cue) && Has("@cinema.acilis", "O sabah Nermin Teyze'nin") && Has("@cinema.acilis", "Yine bir şeyini"));
    }
    CHECK(Preview() && Shot(L"build\\guide-14-sinematik.png"));
    CHECK(Press("cv.new", 0) && Pick("Son kartları"));
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@cinema.son") >= 0 && Press("cv.home", 0));
    lo.sel_kind = LO_SEL_NONE;
    CHECK(Secenek("cv.end", 0, "Ekran aç") && Secenek("cv.endref", 0, "@ui.main_menu") && Has("@cinema.son", "@ui.main_menu"));
    CHECK(Press("cv.key", 1) && Type("cv.text", 0, "O gün bahçe yeniden açıldı."));
    CHECK(Press("cv.key", 5) && Type("cv.text", 0, "Nermin Teyze anahtarı bir daha kaybetmedi."));
    CHECK(Press("cv.key", 1) && Has("@cinema.son", "O gün bahçe") && Has("@cinema.son", "bir daha kaybetmedi"));
    CHECK(Preview() && Shot(L"build\\guide-15-son.png"));
    ShOpenRole(SH_ROLE_LEVEL);
    CHECK(Row("@room.start") && Press("lv.tab", LV_MODE_OBJECTS));
    lo.sel_kind = LO_SEL_NONE;
    CHECK(Secenek("li.cinema", 0, "@cinema.acilis") && Has("@room.start", "cinema @cinema.acilis once"));
    CHECK(Row("@room.second") && Press("lv.tab", LV_MODE_RULES) && Secenek("ru.new", 0, "agac"));
    CHECK(Secenek("ru.a.k", 0, "Ara sahne oynat") && Secenek("ru.a.a", 0, "@cinema.son"));
    CHECK(Preview() && Shot(L"build\\guide-16-son-kural.png"));
    CHECK(Errors() == 0);

    // Bolum 11: botlar oyunu bitirebiliyor mu.
    ShOpenRole(SH_ROLE_TEST);
    Frame(&none);
    CHECK(Secenek("ts.goal", 0, "Görev bitti: Kayıp anahtar"));
    ed_bot_priority = NORMAL_PRIORITY_CLASS;
    CHECK(Type("ts.trials", 0, "24") && Press("ts.start", 0) && ed_bots.running);
    for (int i = 0; i < 12000 && ed_bots.running; ++i) (void)EdBotsPoll(), Sleep(50);
    fprintf(stderr, "botlar: %s; bulgu %d, hedef %d, cokme %d\n", ed_bots.status, ed_bots.found_count, ed_bots.goals, ed_bots.crashes);
    for (int i = 0; i < ed_bots.found_count && i < 6; ++i) fprintf(stderr, "  %s: %s\n", ed_bots.found[i].kind, ed_bots.found[i].message);
    CHECK(!ed_bots.running && ed_bots.crashes == 0 && ed_bots.goals > 0);
    CHECK(Preview() && Shot(L"build\\guide-17-test.png"));
    CHECK(Press("ts.tab", TS_TAB_COVER) && Preview() && Shot(L"build\\guide-18-kapsama.png"));
    CHECK(Press("ts.tab", TS_TAB_ROUTE) && Preview() && Shot(L"build\\guide-19-rota.png"));

    // Bolum 12: paketleme menusu.
    CHECK(Press("top.project", 0) && shf.popup && Shot(L"build\\guide-20-paket.png"));
    {
        wchar_t exe[1200], out[1300], file[1400]; // oynaticinin yerine bos bir dosya: burada yalniz paketin ici sinanir
        CHECK(GetModuleFileNameW(NULL, exe, 1200) && wcsrchr(exe, L'\\'));
        wcscpy_s(wcsrchr(exe, L'\\') + 1, 40, L"mag_player.exe");
        CHECK(EdWriteQuiet(exe, "MZ") && Pick("Oyunu paketle"));
        swprintf_s(out, 1300, L"%ls\\dist\\Kay\x0131p Anahtar", project);
        static const wchar_t* const in[] = {L"Kay\x0131p Anahtar.exe", L"data\\project.mag", L"data\\main.magc", L"data\\rooms\\start.mag", L"data\\story"};
        static const wchar_t* const not_in[] = {L"tests", L"data\\tests", L"data\\.editor", L".editor", L"data\\board.mag", L"data\\notes.mag"};
        for (int i = 0; i < 5; ++i) {
            swprintf_s(file, 1400, L"%ls\\%ls", out, in[i]);
            CHECK(GetFileAttributesW(file) != INVALID_FILE_ATTRIBUTES);
        }
        for (int i = 0; i < 6; ++i) {
            swprintf_s(file, 1400, L"%ls\\%ls", out, not_in[i]);
            CHECK(GetFileAttributesW(file) == INVALID_FILE_ATTRIBUTES);
        }
    }
    printf("PASS: %d checks in %d clicks\n", checks, clicks);
    return 0;
}
