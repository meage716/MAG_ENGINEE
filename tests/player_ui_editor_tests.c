// Eksikler 9, editor: oyuncunun arayuzu kod yazmadan. Hazir ekranlar (olum, tuslar, izgara canta, jenerik), secim ogesi, gosterge
// gorunusleri, izgara liste, onay sorusu, sayfalar, kosul ve ipucu, ekranin acilisi ve acan tusu, "Oyunun ayarlari" sayfasi,
// onay kutusu penceresi, haritanin katlari ve isaretleri; sonunda oyun oynanir: tus cantayi acar, olunce olum ekrani gelir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,uiv.status,lv.status,Error(),MagRoomError());return 1;}}while(0)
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
// Satir gorunene kadar formu (ya da listeyi, seviye panelini) kaydirir.
static ShRect Row(const char* key, int index) {
    const uint64_t id = ShId(key, index);
    Frame(&none), Frame(&none), Frame(&none); // kaydirma otursun
    ShRect r = ShFieldRect(id);
    f32* scrolls[4] = {&uiv.form_scroll, &uiv.list_scroll, &li.scroll, &uiv.game_scroll};
    for (int part = 0; part < 4 && r.w <= 0; ++part) {
        for (int k = 0; k < 40 && r.w <= 0; ++k) {
            *scrolls[part] = (f32)k * 120;
            Frame(&none), Frame(&none);
            r = ShFieldRect(id);
        }
        if (r.w <= 0) *scrolls[part] = 0, Frame(&none);
    }
    return r;
}
static bool Press(const char* key, int index) {
    ShRect r = Row(key, index);
    if (r.w <= 0) return false;
    Click(r);
    return true;
}
static bool Type(const char* key, int index, const char* text) {
    ShRect r = Row(key, index);
    if (r.w <= 0) return false;
    Click((ShRect){r.x + r.w * 0.66f, r.y, 4, r.h});
    ShInput in = none;
    in.select_all = true;
    Frame(&in);
    in.select_all = false, in.backspace = true;
    Frame(&in);
    in.backspace = false;
    while (*text) {
        in.char_count = 0;
        for (; *text && in.char_count < 12; ++text) in.chars[in.char_count++] = (u32)(unsigned char)*text;
        Frame(&in);
    }
    in.char_count = 0, in.enter = true;
    Frame(&in), Frame(&none);
    return true;
}
static bool Pick(const char* key, int index, const char* item) {
    ShRect r = Row(key, index);
    if (r.w <= 0) fprintf(stderr, "satir yok: %s %d\n", key, index);
    if (r.w <= 0) return false;
    Click((ShRect){r.x + r.w - 24, r.y, 8, r.h});
    if (!shf.popup) {
        fprintf(stderr, "acilmadi: %s %d (%.0f %.0f %.0f %.0f) kaydirma %.0f\n", key, index, r.x, r.y, r.w, r.h, uiv.form_scroll);
        return false;
    }
    int at = -1;
    for (int i = 0; i < shf.count && at < 0; ++i)
        if (!strcmp(shf.items[i], item)) at = i;
    if (at < 0) {
        for (int i = 0; i < shf.count && i < 40; ++i) fprintf(stderr, "[%s] ", shf.items[i]);
        return false;
    }
    if (ShFieldRect(ShId("sh.menu", at)).w <= 0) {
        ShInput in = none;
        in.inside = true, in.mx = shf.box.x + 20, in.my = shf.box.y + 20;
        for (int k = 0; k < 200 && (at < shf.scroll || at >= shf.scroll + shf.lines); ++k) in.wheel = at < shf.scroll ? 1.0f : -1.0f, Frame(&in);
        Frame(&none);
    }
    Click(ShFieldRect(ShId("sh.menu", at)));
    return true;
}
static bool HasFile(const char* file, const char* needle) {
    wchar_t path[1024];
    static char text[262144];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle) != NULL;
}
static bool Setting(const char* key, const char* want) {
    char now[96] = "";
    const bool have = EdSettingValue(key, now, sizeof(now));
    if (!want) return !have;
    if (have && !strcmp(now, want)) return true;
    fprintf(stderr, "ayar %s = '%s' (beklenen '%s')\n", key, now, want);
    return false;
}
static void Shot(const wchar_t* name) {
    Frame(&none), Frame(&none);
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
static int Errors(void) {
    static MagProjectReport report;
    ed.links_stale = true;
    EdRefreshLinks();
    mag_project = ed.project;
    MagCheckProject(&report, stderr);
    return report.errors;
}
static int Kind(int kind) { // acik ekranda bu turden son oge
    int k = -1;
    for (int i = 0; i < ed_ui.def.count; ++i)
        if (ed_ui.def.item[i].kind == kind) k = i;
    return k;
}
static bool NewItem(int kind) { // secimi birak, "+ Oge" listesinden ekle
    uiv.sel = -1;
    return Pick("ui.add", 0, ui_kind_labels[kind]) && uiv.sel >= 0 && ed_ui.def.item[uiv.sel].kind == kind;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-uied-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    {
        static u32 px[64 * 16];
        for (int i = 0; i < 64 * 16; ++i) px[i] = 0xFF000000u | (u32)((i % 64) / 16 * 40 + 60) << 16 | 0x4060u;
        swprintf_s(png, 1200, L"%ls\\kareler.png", folder);
        CHECK(AseSavePng(png, px, 64, 16) && EdImportImage(png, "kareler") >= 0);
        swprintf_s(png, 1200, L"%ls\\ok.png", folder);
        CHECK(AseSavePng(png, px, 16, 16) && EdImportImage(png, "ok") >= 0);
    }
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "zil") >= 0 && EdAddGameName("anahtar", true) && EdAddGameName("gun", false));
    CHECK(EdNewCinema("menu_arka", 0) >= 0);
    target.width = 1500, target.height = 900, target.pitch = 1500 * 4;
    target.memory = calloc(1500 * 900, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.preview = SH_PREVIEW_WINDOW, sh.role = SH_ROLE_UI, sh.selected_asset = -1;
    Frame(&none), Frame(&none);

    // 1) Hazir ekranlar: ayarlari ekle -> tuslar ekrani da gelir (dugmesi bosa gitmez); olum ekrani ayara baglanir.
    CHECK(EdReadyScreenAdd("settings", NULL) >= 0 && EdFindAsset("@ui.keys") >= 0);
    UiOpenAsset(EdFindAsset("@ui.settings"), &sh.selected_asset);
    Frame(&none), Frame(&none);
    CHECK(ed_ui.def.pages == 4 && uiv.page == 1 && shu.overflow == 0);
    CHECK(ShFieldRect(ShId("ui.pagetab", 2)).w > 0);
    const size_t bytes = (size_t)uiv.frame.width * (size_t)uiv.frame.height * 4;
    u32* before = malloc(bytes);
    CHECK(before != NULL);
    memcpy(before, uiv.frame.memory, bytes);
    Click(ShFieldRect(ShId("ui.pagetab", 2)));
    CHECK(uiv.page == 2 && memcmp(before, uiv.frame.memory, bytes)); // tuval ikinci sayfayi cizer
    free(before);
    Shot(L"build\\oyuncu-ed-sayfa.png");
    CHECK(Press("ui.game", 0) && uiv.game && shu.overflow == 0);
    CHECK(Press("ug.deathadd", 0) && Setting("death", "@ui.death") && ed_ui.def.enter == 1 && ed_ui.def.enter_ms == 900);

    // 2) Bos ekran: secim ogesi tek tikla dogru deger, yazi ve karsiliklar; ekle, degistir, sil.
    CHECK(EdCreateNamed(MAG_CONTENT_UI, "deneme") >= 0);
    UiOpenAsset(EdFindAsset("@ui.deneme"), &sh.selected_asset);
    Frame(&none);
    CHECK(NewItem(SC_CHOICE) && Kind(SC_CHOICE) == uiv.sel);
    CHECK(Pick("ui.choice", 0, "Yazı hızı"));
    const MagScreenItem* it = &ed_ui.def.item[uiv.sel];
    CHECK(!strcmp(it->bind, "TEXTSPEED") && !strcmp(it->values, "20|40|80|0") && strstr(it->options, "Hızlı"));
    CHECK(Press("ui.optadd", 0) && MagScreenPartOf(it->options, -1, NULL, 0) == 5);
    CHECK(Type("ui.optname", 4, "Cok hizli") && Type("ui.optvalue", 4, "95"));
    CHECK(strstr(it->options, "|Cok hizli") && strstr(it->values, "|95"));
    CHECK(Type("ui.optname", 4, "") && MagScreenPartOf(it->options, -1, NULL, 0) == 4 && !strcmp(it->values, "20|40|80|0"));
    CHECK(Pick("ui.choice", 0, "Zorluk (oyun değeri zorluk)") && MagGameValueId("zorluk") >= 0 && !strcmp(it->bind, "GAME.zorluk"));
    CHECK(Pick("ui.choice", 0, "Dil") && HasFile("screens/deneme.mag", "options=\"Türkçe|English\" values=\"tr|en\""));
    CHECK(shu.overflow == 0);
    Shot(L"build\\oyuncu-ed-secim.png");

    // 3) Gosterge: dolu, simgeler, kare kare (gorsel kendiliginden), iz, yanip sonme, en cok degerden.
    CHECK(NewItem(SC_GAUGE) && Kind(SC_GAUGE) == uiv.sel);
    it = &ed_ui.def.item[uiv.sel];
    CHECK(Pick("ui.bindpick", 0, "Dayanıklılık (yüzde)") && !strcmp(it->bind, "STAMINA.percent"));
    CHECK(Pick("ui.glook", 0, "Dolu kutu") && it->look == SG_FULL);
    CHECK(Pick("ui.gdir", 0, "Aşağıdan yukarı") && it->dir == 2);
    CHECK(Press("ui.gghost", 0) && it->ghost);
    CHECK(Type("ui.gpulse", 0, "30") && it->pulse == 30 && Type("ui.gnotch", 0, "4") && it->notches == 4);
    CHECK(Pick("ui.maxbind", 0, "STAMINA.max") && !strcmp(it->max_bind, "STAMINA.max"));
    CHECK(Pick("ui.maxbind", 0, "(sayı)") && !it->max_bind[0] && it->max == 100);
    CHECK(Pick("ui.glook", 0, "Kare kare resim") && it->look == SG_FRAMES && it->image[0] && it->frames == 4);
    CHECK(Pick("ui.glook", 0, "Yan yana simgeler") && it->look == SG_DOTS && shu.overflow == 0);
    CHECK(Pick("ui.gfill", 0, "@image.ok") && !strcmp(it->fill_image, "@image.ok"));

    // 4) Liste: izgara, suzgec, tus kaynagi; dugme: onay sorusu, isaret, kosul, ipucu.
    CHECK(NewItem(SC_LIST) && Kind(SC_LIST) == uiv.sel);
    it = &ed_ui.def.item[uiv.sel];
    CHECK(Pick("ui.source", 0, "Çantadaki eşyalar") && Pick("ui.llook", 0, "Izgara") && it->cols == 5);
    CHECK(Type("ui.cols", 0, "4") && it->cols == 4 && Pick("ui.cell", 0, "@image.ok") && !strcmp(it->cell, "@image.ok"));
    CHECK(Pick("ui.filter", 0, "Anahtarlar") && !strcmp(it->filter, "key") && shu.overflow == 0);
    CHECK(Pick("ui.source", 0, "Oyuncunun tuşları") && !strcmp(it->source, "keys"));
    CHECK(NewItem(SC_BUTTON) && Kind(SC_BUTTON) == uiv.sel);
    it = &ed_ui.def.item[uiv.sel];
    CHECK(Pick("ui.actpick", 0, "Son kayıttan devam et") && !strcmp(it->action, "load:last"));
    CHECK(Press("ui.group", 1) && Type("ui.confirm", 0, "Emin misin?") && !strcmp(it->confirm, "Emin misin?") && Type("ui.yes", 0, "Olur") && !strcmp(it->yes, "Olur"));
    CHECK(Press("ui.group", 2) && Pick("ui.marker", 0, "@image.ok") && !strcmp(it->marker, "@image.ok"));
    CHECK(Press("ui.group", 0) && Pick("ui.enable", 0, "Kayıt dosyası") && !strcmp(it->enable, "SAVES"));
    CHECK(Pick("ui.show", 0, "Olay: anahtar") && !strcmp(it->show, "GAME.anahtar") && Pick("ui.show", 4, "yoksa / kapalıysa") && !strcmp(it->show, "!GAME.anahtar"));
    CHECK(Pick("ui.show", 4, "varsa / açıksa") && !strcmp(it->show, "GAME.anahtar"));
    CHECK(Type("ui.tip", 0, "Kayit yoksa soluk") && !strcmp(it->tip, "Kayit yoksa soluk"));
    CHECK(Press("ui.tipadd", 0) && Kind(SC_TEXT) >= 0 && !strcmp(ed_ui.def.item[Kind(SC_TEXT)].text, "{TIP}"));
    CHECK(shu.overflow == 0);
    uiv.sel = Kind(SC_BUTTON);
    CHECK(Type("ui.page", 0, "2") && ed_ui.def.item[uiv.sel].page == 2 && ed_ui.def.pages == 2 && uiv.page == 2);
    Shot(L"build\\oyuncu-ed-dugme.png");
    { // ikinci sayfaya eklenen oge o sayfanindir; birinci sayfada gorunmez ve tiklanmaz
        const int n = ed_ui.def.count;
        CHECK(NewItem(SC_ROLL) && ed_ui.def.count == n + 1 && ed_ui.def.item[n].page == 2);
        CHECK(Pick("ui.rollsource", 0, "@item.zil") && !strcmp(ed_ui.def.item[n].source, "@item.zil") && Type("ui.speed", 0, "80") && ed_ui.def.item[n].speed == 80);
        CHECK(Pick("ui.actpick", 0, "Geri dön") && !strcmp(ed_ui.def.item[n].action, "back"));
        Click(ShFieldRect(ShId("ui.pagetab", 1)));
        CHECK(uiv.page == 1 && uiv.sel < 0);
        const MagScreenRect b = MagScreenBox(&ed_ui.def, n, MagScreenView(&ed_ui.def, (f32)uiv.frame.width, (f32)uiv.frame.height));
        mag_screen_sample_page = 1;
        CHECK(ExScreenHit(&ed_ui.def, (f32)uiv.frame.width, (f32)uiv.frame.height, b.x + 4, b.y + b.h - 4) != n);
    }

    // 5) Ekranin kendisi: acilis, arka sahne, acan tus (kod yok).
    CHECK(Pick("ui.enter", 0, "Belirerek") && ed_ui.def.enter == 1 && Type("ui.enterms", 0, "400") && ed_ui.def.enter_ms == 400);
    CHECK(Pick("ui.backdrop", 0, "@cinema.menu_arka") && HasFile("screens/deneme.mag", "backdrop @cinema.menu_arka"));
    CHECK(Pick("ui.openkey", 0, "J") && Setting("open_j", "@ui.deneme") && Pick("ui.openkey", 0, "K") && Setting("open_j", NULL) && Setting("open_k", "@ui.deneme"));
    CHECK(Pick("ui.openkey", 0, "(yok)") && Setting("open_k", NULL) && shu.overflow == 0);

    // 6) Izgara canta ve jenerik "Oyunun ekranlari"ndan eklenir; canta I ile acilsin.
    int bag = -1, credits = -1;
    for (int s = 0; s < UI_SLOTS; ++s) bag = !strcmp(ui_slots[s].ready, "bag") ? s : bag, credits = !strcmp(ui_slots[s].ready, "credits") ? s : credits;
    CHECK(bag >= 0 && credits >= 0);
    CHECK(Press("ui.slot", bag) && uiv.slot == bag && Press("ui.slotadd", 0) && EdFindAsset("@ui.bag") >= 0 && ed_ui.def.pages == 3);
    Shot(L"build\\oyuncu-ed-canta.png");
    CHECK(Pick("ui.openkey", 0, "I") && Setting("open_i", "@ui.bag"));
    CHECK(Press("ui.slot", credits) && Press("ui.slotadd", 0) && Kind(SC_ROLL) >= 0 && shu.overflow == 0);

    // 7) Oyunun ayarlari: gostergeler, parlama, imlec, saklama adi, tuslar.
    CHECK(Press("ui.game", 0) && uiv.game);
    CHECK(Pick("ug.hudshow", 0, "Yalnız gerektiğinde") && Setting("hud_show", "fight") && Type("ug.hudcalm", 0, "2500") && Setting("hud_calm", "2500"));
    CHECK(Press("ug.hurt", 0) && Setting("hurt_flash", "B02020") && Type("ug.deathms", 0, "300") && Setting("death_delay", "300"));
    CHECK(Pick("ug.cursor", 0, "@image.ok") && Setting("cursor", "@image.ok") && Pick("ug.cursor", 0, "(yok)") && Setting("cursor", NULL));
    CHECK(Type("ug.prefs", 0, "deneme_oyunu") && Setting("preferences", "deneme_oyunu") && Type("ug.prefs", 0, "") && Setting("preferences", NULL));
    CHECK(Pick("ug.openadd", 0, "J") && Row("ug.open", 1).w > 0 && Pick("ug.open", 1, "@ui.credits") && Setting("open_j", "@ui.credits"));
    CHECK(Pick("ug.open", 1, "(tuşu kaldır)") && Setting("open_j", NULL) && Setting("open_i", "@ui.bag") && shu.overflow == 0);
    Shot(L"build\\oyuncu-ed-ayarlar.png");

    // 8) HUD: can simgeleri, boss cubugu; yetenek yokken acik uyari.
    {
        const int hud = EdCreateNamed(MAG_CONTENT_UI, "gosterge");
        CHECK(hud >= 0);
        UiOpenAsset(hud, &sh.selected_asset);
        Frame(&none);
        CHECK(EdUiSetHud(hud) && Setting("hud", "@ui.gosterge"));
        CHECK(EdUiHudAdd(ED_HUD_DOTS) >= 0 && EdUiHudAdd(ED_HUD_STAMINA) >= 0 && EdUiHudAdd(ED_HUD_BOSS) >= 0 && EdUiHudAdd(ED_HUD_ABILITY) < 0);
        CHECK(!strcmp(ed_ui.def.item[Kind(SC_GAUGE)].show, "BOSS") && HasFile("screens/gosterge.mag", "look=dots") && HasFile("screens/gosterge.mag", "{BOSS.name}"));
        Frame(&none), Frame(&none);
        CHECK(shu.overflow == 0);
        Shot(L"build\\oyuncu-ed-hud.png");
    }

    // 9) Harita: Dunya'da kat, seviye panelinde kat ve isaret; tasiyinca kat kalir; geri al.
    sh.role = SH_ROLE_LEVEL;
    const int hall = EdWorldNewRoom("salon", 1, 0), cellar = EdWorldNewRoom("mahzen", 1, 1);
    CHECK(hall >= 0 && cellar >= 0 && EdWorldConnect(hall, cellar));
    sh.selected_asset = hall, lv.mode = LV_MODE_WORLD;
    Frame(&none), Frame(&none);
    EdWorldRefresh();
    int w = 0;
    while (w < ed_world_count && ed_world[w].asset != hall) ++w;
    CHECK(w < ed_world_count && ed_world[w].floor == 0);
    RClick(LoWorldBox(&ed_world[w]));
    CHECK(shf.popup == ShId("lo.wmenu", 0) && !strcmp(shf.items[5], "Üst kata al"));
    Click(ShFieldRect(ShId("sh.menu", 5)));
    EdWorldRefresh();
    CHECK(lo.wfloor == 1 && ed_world[w].floor == 1 && HasFile(ed.project.entries[hall].file, "map 1 0 1"));
    CHECK(EdWorldMove(hall, 3, 2) && HasFile(ed.project.entries[hall].file, "map 3 2 1") && EdWorldMove(hall, 1, 0));
    Frame(&none), Frame(&none);
    CHECK(ShFieldRect(ShId("lo.wfloor", 0)).w > 0 && ShFieldRect(ShId("lo.wfloor", 2)).w > 0 && shu.overflow == 0);
    Shot(L"build\\oyuncu-ed-kat.png");
    Click(ShFieldRect(ShId("lo.wfloor", 0)));
    CHECK(lo.wfloor == 0);
    lv.mode = LV_MODE_OBJECTS, sh.selected_asset = hall;
    Frame(&none), Frame(&none);
    lo.sel_kind = LO_SEL_ROOM, lo.sel = -1;
    CHECK(Type("li.mfloor", 0, "2") && HasFile(ed.project.entries[hall].file, "map 1 0 2"));
    CHECK(Press("li.markadd", 0) && HasFile(ed.project.entries[hall].file, "mark @image."));
    CHECK(Type("li.markx", 0, "20") && Pick("li.markf0", 0, "anahtar kapalıyken"));
    CHECK(HasFile(ed.project.entries[hall].file, " 20 50 !anahtar") && shu.overflow == 0);
    CHECK(Press("li.markd0", 0) && !HasFile(ed.project.entries[hall].file, "mark @image."));
    EdJournalBreak();
    CHECK(EdUndoAll(false) && strstr(ed.extras, " 20 50 !anahtar"));

    // 10) Onay kutusu penceresi UI'dan duzenlenir.
    sh.role = SH_ROLE_UI;
    int e = 0;
    while (e < UI_ENGINE && ui_engine[e].window != MAG_WIN_CONFIRM) ++e;
    CHECK(e < UI_ENGINE && Press("ui.engine", e) && ui_wdrawn.id == MAG_WIN_CONFIRM && shu.overflow == 0);
    CHECK(ShFieldRect(ShId("ui.wshow", 0)).w <= 0 && Row("ui.wcolor", 44).w > 0); // gizlenemez: soru cevapsiz kalmaz
    Shot(L"build\\oyuncu-ed-onay.png");

    // 11) Oyun: denetim hatasiz; tus cantayi acar ve kapatir; olunce olum ekrani gelir, "Son kayittan devam et" kayit yokken soluk.
    {
        UiOpenAsset(EdFindAsset("@ui.deneme"), &sh.selected_asset); // deneme ekrani: denetimde hata yok
        CHECK(Errors() == 0);
        CHECK(EdLvSave() && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && Engine_Start(1280, 720) && Steps(3, -1));
        CHECK(!mag_screen.count && Steps(2, KEY_I) && mag_screen.count == 1 && Steps(2, KEY_I) && !mag_screen.count);
        MagPlayerHealth(100);
        CHECK(Steps(2, -1));
        Damage(PLAYER, 1000);
        CHECK(Steps(200, -1) && mag_screen.count == 1);
        const MagScreenDef* d = MagScreenDefOf(mag_screen.asset[0]);
        CHECK(d && d->count >= 4 && strstr(d->item[1].text, "Öldün"));
        int load = -1;
        for (int k = 0; k < d->count; ++k)
            if (!strcmp(d->item[k].action, "load:last")) load = k;
        CHECK(load >= 0 && !MagScreenLive(d, load));
        EdStop();
    }
    printf("PASS: %d checks; player UI from the editor: ready death/keys/bag/credits screens, choice, gauge looks, grid list, confirm, pages, conditions, tip, open keys, game UI settings, map floors and marks, played without code.\n", checks);
    return 0;
}
