// Eksikler 19: ses altyazisi (duymayan oyuncu) ve basarimlar. Yalniz tiklamayla yazilir, oyunda gorunur, kayitta ve profilde kalir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagProjectError(),MagSaveError(),Error());return 1;}}while(0)
#include "click_driver.h"
static bool WriteWav(const wchar_t* path, int frames) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    const u32 data = (u32)frames * 2, riff = 36 + data, size = 16, rate = 48000, per = 96000;
    const unsigned short format = 1, channels = 1, block = 2, bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&size, 4, 1, f);
    fwrite(&format, 2, 1, f), fwrite(&channels, 2, 1, f), fwrite(&rate, 4, 1, f), fwrite(&per, 4, 1, f);
    fwrite(&block, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&data, 4, 1, f);
    for (int i = 0; i < frames; ++i) {
        const short v = (short)(i % 100 * 80);
        fwrite(&v, 2, 1, f);
    }
    return fclose(f) == 0;
}
static bool Line(const char* want) { // project.mag'de bu satir var mi
    static char text[ED_MANIFEST_BYTES];
    if (!EdRead(ed_manifest_path, text, sizeof(text))) return false;
    const char* p = strstr(text, want);
    return p && (p == text || p[-1] == '\n') && (p[strlen(want)] == '\r' || p[strlen(want)] == '\n' || !p[strlen(want)]);
}
static bool Step_(int n) {
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(NULL)) return false;
    return true;
}
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) MagServiceSave(&target), Sleep(1);
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Window_(int window) { // cizilen karede motor penceresi
    if (!Engine_Draw(&target)) return false;
    for (int i = 0; i < mag_ui_hit_count; ++i)
        if (mag_ui_hits[i].kind == 2 && mag_ui_hits[i].id == window) return true;
    return false;
}
static bool Reports(const char* text) { // project_check ciktisi
    static MagProjectReport report;
    FILE* f = NULL;
    if (tmpfile_s(&f) || !f) return false;
    (void)MagCheckProject(&report, f);
    static char all[1 << 20];
    rewind(f);
    const size_t n = fread(all, 1, sizeof(all) - 1, f);
    all[n] = 0;
    fclose(f);
    return strstr(all, text) != NULL;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], path[1300];
    if (!GetTempPathW(1024, base)) return 1;
    swprintf_s(root, 1100, L"%lsmag-access-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700u * 1000u, 4);
    CHECK(target.memory);
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    static const char* const sounds[4] = {"damla", "kapi", "kapi2", "yagmur"};
    for (int i = 0; i < 4; ++i) {
        swprintf_s(path, 1300, L"%ls\\s%d.wav", root, i);
        CHECK(WriteWav(path, 24000) && EdImportSound(path, sounds[i]) >= 0);
    }
    const int coin = EdNewContent(MAG_CONTENT_ITEM, "sikke");
    CHECK(coin >= 0 && EdAddGameName("kapi_acildi", true) && EdAddGameName("tur", false));

    // 1) project.mag satirlari: gecerli ve hatali yazimlar.
    {
        static MagProject p;
        char good[] = "MAG_PROJECT 1\nroom room.a rooms/a.mag\nsound sound.k sounds/k.wav\nimage image.r sprites/r.png\n"
                      "caption @sound.k kapı gıcırdar, uzakta   \naward ilk GAME.gun>=2&!GAME.x @image.r hidden |  İlk adım | Evden çık, dolaş.\naward son none | Son\n"
                      "value gun\nflag x\n";
        CHECK(MagParseProject(good, &p) && p.award_count == 2 && p.sound_option_count == 1);
        CHECK(!strcmp(p.sound_options[0].caption, "kapı gıcırdar, uzakta") && !strcmp(p.awards[0].title, "İlk adım") && !strcmp(p.awards[0].about, "Evden çık, dolaş."));
        CHECK(p.awards[0].hidden && !strcmp(p.awards[0].image, "@image.r") && !strcmp(p.awards[0].cond, "GAME.gun>=2&!GAME.x") && !p.awards[1].cond[0] && !p.awards[1].about[0]);
        static const char* const bad[] = {"caption @sound.k", "caption kapi metin", "caption @sound.yok metin", "caption @sound.k a\ncaption @sound.k b", "award ilk none", "award ilk none |  | x",
                                          "award Ilk none | x", "award ilk bozuk | x", "award ilk none @image.yok | x", "award ilk none hidden hidden | x", "award ilk none | a | b | c",
                                          "award ilk none | a\naward ilk none | b", "award"};
        for (int i = 0; i < (int)(sizeof(bad) / sizeof(*bad)); ++i) {
            char text[400];
            snprintf(text, sizeof(text), "MAG_PROJECT 1\nroom room.a rooms/a.mag\nsound sound.k sounds/k.wav\n%s\n", bad[i]);
            if (MagParseProject(text, &p)) fprintf(stderr, "kabul edildi: %s\n", bad[i]);
            CHECK(!p.award_count || p.award_count < 3);
            strcpy_s(text, sizeof(text), "MAG_PROJECT 1\nroom room.a rooms/a.mag\nsound sound.k sounds/k.wav\n");
            strcat_s(text, sizeof(text), bad[i]);
            CHECK(!MagParseProject(text, &p));
        }
    }

    // 2) Ses rolu: altyazi tek alana yazilir; cesidi de ayni yaziyi verir.
    ShOpenRole(SH_ROLE_SOUND);
    Frame(&none), Frame(&none);
    CHECK(Press("so.row", 1) && sh.selected_asset == EdFindAsset("@sound.kapi"));
    CHECK(Type("so.caption", 0, "kapı gıcırdar") && Line("caption @sound.kapi kapı gıcırdar") && shu.overflow == 0);
    CHECK(Shot(L"build\\sound-caption.png"));
    CHECK(EdSoundAlt(EdFindAsset("@sound.kapi"), EdFindAsset("@sound.kapi2"), true));
    CHECK(EdSoundSetCaption(EdFindAsset("@sound.yagmur"), "yağmur") && EdSoundSetCaption(EdFindAsset("@sound.damla"), "su damlar"));
    CHECK(!EdSoundSetCaption(EdFindAsset("@sound.damla"), "a # b") && Line("caption @sound.damla su damlar"));

    // 3) Seviye rolu, Veritabani, Basarimlar: ekle, kosul sec, sira, ad, sil. Kod yok.
    ShOpenRole(SH_ROLE_LEVEL);
    lv.mode = LV_MODE_DATA;
    Frame(&none), Frame(&none);
    CHECK(Press("db.tab", 7) && Shot(L"build\\awards-empty.png") && shu.overflow == 0);
    CHECK(Press("aw.add", 0) && Ask("Kapıyı aç") && ed.project.award_count == 1 && !strcmp(ed.project.awards[0].name, "kapiyi_ac"));
    CHECK(Type("aw.about", 0, "Bahçe kapısını aç.") && Line("award kapiyi_ac none | Kapıyı aç | Bahçe kapısını aç."));
    CHECK(Secenek("aw.cond", 0, "Olay: kapi_acildi") && !strcmp(ed.project.awards[0].cond, "GAME.kapi_acildi"));
    CHECK(Press("aw.add", 0) && Ask("Koleksiyoncu") && ed.project.award_count == 2 && aw.sel == 1);
    CHECK(Secenek("aw.cond", 256, "Eşya: Sikke") && !strncmp(ed.project.awards[1].cond, "ITEM.item.sikke", 15));
    CHECK(Press("aw.hidden", 1) && ed.project.awards[1].hidden);
    CHECK(Press("aw.add", 0) && Ask("Kod verir") && Shot(L"build\\awards.png") && shu.overflow == 0);
    CHECK(EdAwardMove(2, -1) && !strcmp(ed.project.awards[1].name, "kod_verir") && EdAwardMove(1, 1) && !strcmp(ed.project.awards[1].name, "koleksiyoncu") && !EdAwardMove(2, 1));
    CHECK(EdAwardWrite(&ed.project.awards[0]) && !EdAwardWrite(&(MagAwardDef){.name = "x", .title = "a|b"}) && ed.project.award_count == 3);
    // Esyanin adi degisince kosul da degisir; esya basarimda kullanilirken silinemez.
    CHECK(EdRenameAsset(EdFindAsset("@item.sikke"), "altin") && !strncmp(ed.project.awards[1].cond, "ITEM.item.altin", 15));
    CHECK(EdScanUses(EdFindAsset("@item.altin")) == 1 && ed_use_blocking == 1 && EdScanName("kapi_acildi") >= 1);

    // 4) Hazir ekran: liste kazanilani ve gizliyi ayirir. Ayarlar ekraninda altyazi secenegi.
    CHECK(Press("aw.screen", 0) && EdFindAsset("@ui.awards") >= 0);
    Frame(&none), Frame(&none);
    CHECK(sh.role == SH_ROLE_UI && Shot(L"build\\awards-screen.png"));
    CHECK(EdReadyScreenAdd("settings", NULL) >= 0);
    ShOpenRole(SH_ROLE_LEVEL);
    { // olay sayfasindan da verilir; ad degisince kural da degisir
        CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdRulesLoad());
        const int rule = EdRuleNew("player", "death");
        CHECK(rule >= 0);
        EdRule* r = &ed_rules[rule];
        r->conds = r->acts = 1;
        memset(&r->cond[0], 0, sizeof(r->cond[0])), memset(&r->act[0], 0, sizeof(r->act[0]));
        strcpy_s(r->cond[0].kind, sizeof(r->cond[0].kind), "award"), strcpy_s(r->cond[0].arg, sizeof(r->cond[0].arg), "koleksiyoncu");
        strcpy_s(r->act[0].kind, sizeof(r->act[0].kind), "award"), strcpy_s(r->act[0].arg, sizeof(r->act[0].arg), "kapiyi_ac");
        CHECK(EdRuleCommit() && Has("@script.main", "if (Awarded(\"koleksiyoncu\"))") && Has("@script.main", "Award(\"kapiyi_ac\");"));
    }
    CHECK(EdStatRename(ED_ST_AWARD, 0, "kapi_odulu") && Has("@script.main", "Award(\"kapi_odulu\");") && !Has("@script.main", "kapiyi_ac") && !strcmp(ed.project.awards[0].name, "kapi_odulu") && !strcmp(ed.project.awards[0].title, "Kapıyı aç"));
    CHECK(!Reports("ERROR"));
    {
        MagAwardDef odd = ed.project.awards[2];
        strcpy_s(odd.cond, sizeof(odd.cond), "GAME.yok&AWARD.olmayan");
        CHECK(EdAwardWrite(&odd) && Reports("ERROR [project] project.mag:") && Reports("GAME.yok is not a project.mag flag") && Reports("AWARD.olmayan is not a project.mag award"));
        odd.cond[0] = 0;
        CHECK(EdAwardWrite(&odd) && !Reports("ERROR"));
    }

    // 5) Ceviri tablosu ve ikinci dil.
    {
        int count = 0;
        char* table = EdTextTableAll(&count);
        CHECK(table && strstr(table, "sound.kapi/caption\tkapı gıcırdar\n") && strstr(table, "award.kapi_odulu/title\tKapıyı aç\n") && strstr(table, "award.kapi_odulu/about\tBahçe kapısını aç.\n"));
        free(table);
        CHECK(EdNewLanguage("en") && EdSetTranslation("en", "sound.kapi/caption", "door creaks") && EdSetTranslation("en", "award.kapi_odulu/title", "Open the door"));
    }

    // 6) Oyun: kosul tutunca bir kez bildirim, yavasca kapanir; kod da verebilir.
    CHECK(EdLvRoom(EdFindAsset("@room.start")) && EdSetSettingKey("menu", NULL) && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Step_(60));
    target.width = 1280, target.height = 720, target.pitch = 1280 * 4;
    CHECK(MagAwardCount() == 0 && !Awarded("kapi_odulu") && !Window_(MAG_WIN_AWARD));
    CHECK(Set(GAME, MagGameValueId("kapi_acildi"), 1) && Step_(20));
    CHECK(Awarded("kapi_odulu"));
    CHECK(Window_(MAG_WIN_AWARD) && Shot(L"build\\award-note.png"));
    CHECK(Award("kod_verir") && !Award("kod_verir") && !Award("yok") && mag_awards.waiting == 2 && MagAwardCount() == 2);
    CHECK(Step_(300) && mag_awards.waiting == 1 && Step_(300) && !mag_awards.waiting && !Window_(MAG_WIN_AWARD));
    bool yes = false;
    CHECK(MagScreenCond("AWARDS=2&AWARDS.max=3&AWARD.kapi_odulu&!AWARD.koleksiyoncu", &yes) && yes);
    CHECK(Screen("@ui.awards") && Step_(3) && Engine_Draw(&target) && Shot(L"build\\awards-play.png"));
    {
        const MagScreenDef* d = MagScreenDefOf(EdFindAsset("@ui.awards"));
        static char rows[8][MAG_SCREEN_ROW];
        const MagScreenItem* list = NULL;
        for (int i = 0; d && i < d->count; ++i)
            if (d->item[i].kind == SC_LIST) list = &d->item[i];
        CHECK(list && MagScreenListRows(list, rows, 8) == 3 && strstr(rows[0], "Kapıyı aç") && strstr(rows[0], "Kazanıldı") && strstr(rows[1], "Gizli başarım") && !strstr(rows[1], "Koleksiyoncu"));
    }
    CHECK(ScreenClose("@ui.awards") && Step_(3));

    // 7) Altyazi: secenek kapaliyken cizilmez; acinca yazar, yon isareti verir, sure bitince gider.
    const int door = MagContentOrdinal("@sound.kapi", MAG_CONTENT_SOUND), rain = MagContentOrdinal("@sound.yagmur", MAG_CONTENT_SOUND), drip = MagContentOrdinal("@sound.damla", MAG_CONTENT_SOUND);
    CHECK(Sound(door) && Step_(2) && mag_captions.count == 1 && !Window_(MAG_WIN_SOUND));
    MagOptionWrite(OPTION_CAPTIONS, 1);
    CHECK(Window_(MAG_WIN_SOUND) && !strcmp(MagCaptionText(mag_captions.line[0].option), "kapı gıcırdar") && mag_captions.line[0].side == 0 && Shot(L"build\\caption-play.png"));
    CHECK(Step_(200) && !mag_captions.count && !Window_(MAG_WIN_SOUND));
    CHECK(SoundAt(door, mag_player.x + 500, mag_player.y) && Step_(2) && mag_captions.count == 1 && mag_captions.line[0].side == 1);
    CHECK(SoundAt(door, mag_player.x - 500, mag_player.y) && Step_(2) && mag_captions.count == 1 && mag_captions.line[0].side == -1);
    CHECK(Step_(200) && SoundAt(door, mag_player.x + 3000, mag_player.y) && Step_(2) && !mag_captions.count); // duyulmayacak kadar uzakta
    CHECK(Step_(60) && Ambience(rain) && Step_(2) && mag_captions.count == 1 && mag_captions.line[0].left_us > 3000000);
    CHECK(Step_(400) && !mag_captions.count); // suren ses bir kez yazilir
    CHECK(Sound(drip) && Step_(2) && mag_captions.count == 1 && Sound(door) && Step_(2) && mag_captions.count == 2);
    CHECK(Volume(AUDIO_EFFECTS, 0) && Step_(200) && Sound(door) && Step_(2) && mag_captions.count == 1); // sesi kisik oynayan da gorur
    CHECK(Language("en") && !strcmp(MagCaptionText(mag_captions.line[0].option), "door creaks") && !strcmp(MagAwardText(0, false), "Open the door") && Language("tr"));

    // 8) Kayit: basarimlar ve gorunen altyazi doner; geri sarma basarimi da geri alir.
    CHECK(SaveGame("basarim") && Pump());
    mag_awards.earned[0] = 0;
    memset(&mag_captions, 0, sizeof(mag_captions));
    CHECK(LoadGame("basarim") && Pump() && Awarded("kapi_odulu") && !Awarded("koleksiyoncu") && mag_captions.count == 1);
    EdStop();

    // 9) Profil: yeni oyun ve programin yeniden acilmasi basarimi silmez.
    {
        wchar_t profile[1300];
        swprintf_s(profile, 1300, L"%ls\\profil.txt", root);
        Engine_ProfileBegin(profile);
        CHECK(EdPlay(1280, 720) && Step_(30) && !Awarded("kapi_odulu") && Award("kapi_odulu"));
        mag_profile.written = 0;
        Engine_ProfileFrame();
        Engine_ProfileEnd();
        EdStop();
        Engine_ProfileBegin(profile);
        CHECK(EdPlay(1280, 720) && Step_(30) && Awarded("kapi_odulu") && !Awarded("kod_verir") && !mag_awards.waiting);
        Engine_ProfileEnd();
        EdStop();
    }

    // 10) Goz rahatligi: renk korlugu donusumu karisan iki rengi ayirir, griyi bozmaz; ekran karti ayni kareyi cizer.
    {
        f32 m[3][4];
        for (int kind = 1; kind <= 3; ++kind) {
            MagVisionMatrix(kind, 0, m);
            for (int k = 0; k < 3; ++k) CHECK(fabsf(m[k][0] + m[k][1] + m[k][2] - 1) < 0.01f && m[k][3] == 0); // gri gri kalir
        }
        static u32 dots[3] = {0xC83232, 0x808080, 0x32A032};
        u32 work[3];
        GameOffscreenBuffer b = {work, 3, 1, 12};
        memcpy(work, dots, sizeof(work)), MagVisionPixels(&b, 2, 0);
        CHECK(abs((int)(work[1] & 255) - 128) <= 1 && (int)(work[0] & 255) > (int)(work[2] & 255) + 40); // fark maviye tasindi
        memcpy(work, dots, sizeof(work)), MagVisionPixels(&b, 0, 1);
        CHECK((work[1] & 255) == 187 && (work[0] >> 16) == 255);
    }
    const int room = EdFindAsset("@room.start");
    wchar_t file[1024];
    static char text[ED_TEXT_BYTES];
    CHECK(EdLvRoom(room) && MagEditorAssetPath(ed.project.entries[room].file, file, 1024) && EdRead(file, text, sizeof(text)));
    CHECK(EdWriteText(file, "MAG_LAYOUT 1\nwalls\nroom 1280 720 222B32 200 400\nprop masa 500 400 40 30 AA8855\nprop dolap 800 400 40 30 885533\n"
                            "on masa use Oku\ndarkness 80\n"));
    {
        const int script = EdFindAsset("@script.main");
        CHECK(MagEditorAssetPath(ed.project.entries[script].file, file, 1024) && EdRead(file, text, sizeof(text)));
        strcat_s(text, sizeof(text), "\nevent Oku() { Say(\"Masa.\"); }\n");
        CHECK(EdWriteText(file, text) && EdOpenProject(manifest));
        mag_project = ed.project;
    }
    CHECK(EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Step_(60));
    static u32 plain[1280 * 720], gpu[1280 * 720];
    mag_save_note.until = 0; // "KAYDEDILDI" gercek saatle kaybolur: iki kare ayni olsun
    CHECK(Engine_Draw(&target));
    memcpy(plain, target.memory, sizeof(plain));
    MagOptionWrite(OPTION_MARKS, 1);
    CHECK(Engine_Draw(&target) && Shot(L"build\\access-marks.png"));
    {
        int x0 = 1280, x1 = 0, marks = 0;
        for (int i = 0; i < 1280 * 720; ++i)
            if ((((u32*)target.memory)[i] & 0xFFFFFF) == 0xFFE14D && (plain[i] & 0xFFFFFF) != 0xFFE14D) x0 = min(x0, i % 1280), x1 = max(x1, i % 1280), ++marks;
        const f32 left = (500 - MagRenderCameraX()) * MagCameraZoom(), right = (540 - MagRenderCameraX()) * MagCameraZoom();
        CHECK(marks > 40 && x0 > (int)left - 14 && x0 < (int)left && x1 > (int)right && x1 < (int)right + 14); // yalniz masa, dolap degil
    }
    for (int kind = 0; kind < 4; ++kind) {
        MagOptionWrite(OPTION_COLOR, kind), MagOptionWrite(OPTION_CONTRAST, kind != 1);
        CHECK(Engine_Draw(&target) && mag_frame.commands[mag_frame.count - 1].kind == MAG_FRAME_VISION);
        if (kind == 2) CHECK(Shot(L"build\\access-contrast.png"));
        CHECK(MagGpuInit(NULL, 1280, 720, true) && MagGpuReadback(gpu));
        int bad = 0;
        for (int i = 0; i < 1280 * 720; ++i)
            for (int s = 0; s < 24; s += 8) bad += abs((int)(((u32*)target.memory)[i] >> s & 255) - (int)(gpu[i] >> s & 255)) > 2;
        fprintf(stderr, "renk %d: %d farkli\n", kind, bad);
        CHECK(bad < 1280 * 720 / 200);
    }
    MagGpuReleaseAll();
    MagOptionWrite(OPTION_COLOR, 0), MagOptionWrite(OPTION_CONTRAST, 0), MagOptionWrite(OPTION_MARKS, 0);
    mag_save_note.until = 0;
    CHECK(Engine_Draw(&target) && !memcmp(plain, target.memory, sizeof(plain)));
    CHECK(Screen("@ui.settings") && Step_(3) && (mag_screen.page[mag_screen.count - 1] = 4) == 4 && Step_(3) && Engine_Draw(&target) && Shot(L"build\\access-page.png"));
    EdStop();

    // 11) Silme: kullanilan basarim once oradan kalkar.
    CHECK(EdUiOpen(EdFindAsset("@ui.awards")) && EdUiSet(0, "show", "AWARD.kod_verir") && !EdStatDelete(ED_ST_AWARD, 2) && strstr(ed.error, "kod_verir"));
    CHECK(EdUiSet(0, "show", "") && EdStatDelete(ED_ST_AWARD, 2) && ed.project.award_count == 2);
    CHECK(EdSoundSetCaption(EdFindAsset("@sound.damla"), "") && !Line("caption @sound.damla su damlar"));
    printf("PASS: %d checks; sound captions (editor field, alternates, side marks, loops once, muted player, translation) and awards (editor list, conditions without code, hidden, order, rename, screen, note, save, rewind, profile); colour blind and high contrast views (software = GPU), marks around usable things.\n", checks);
    return 0;
}
