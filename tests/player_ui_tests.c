// Eksikler 9: oyuncu arayuzu. Ekran dilinin yeni ogeleri (sayfalar, kosullar, ipucu, onay kutusu, secenek satiri, izgara canta,
// filtre, resimli satir, tus atama, akan yazi, gosterge bicimleri ve izi, arka sahne, giris animasyonu), fare gezdirme, Esc ve
// menu tusu, ekran acan tus, kat ve isaretli harita, gostergenin solmasi, hasar parlamasi, olum ekrani, boss cubugu, arayuz
// sesleri, imlec, oyuncu tercihleri dosyasi, kayit karti; butun ogeler geri sarmada ayni.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagSaveError(),mag_screen_error);return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static wchar_t folder[1100], manifest[1200];
static f32 mouse_at_x = -1, mouse_at_y = -1;
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool One(int key, bool click) {
    GameInput in = {0};
    in.focused = true;
    if (key >= 0) in.keys[key].pressed = in.keys[key].is_down = true;
    in.mouse_x = mouse_at_x, in.mouse_y = mouse_at_y, in.mouse_inside = mouse_at_x >= 0;
    if (click) {
        in.mouse_left.pressed = in.mouse_left.is_down = true;
        in.mouse_press_x = mouse_at_x, in.mouse_press_y = mouse_at_y, in.mouse_press_inside = true;
    }
    return Engine_Step(&in);
}
static bool Steps(int n, int key) { // tus yalniz ilk adimda
    for (int i = 0; i < n; ++i)
        if (!One(i ? -1 : key, false)) return false;
    return true;
}
static bool WriteAsset(const char* ref, const char* text) {
    const int a = EdFindAsset(ref);
    wchar_t path[1024];
    const bool ok = a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdWriteText(path, text);
    MagDataSession(false);
    return ok;
}
static i64 Value_(const char* name) {
    const int id = MagGameValueId(name);
    return id < MAG_STATE_LIMIT ? MagFlag(id) : MagValue(id - MAG_STATE_LIMIT);
}
static bool Put(const char* name, i64 v) {
    const int id = MagGameValueId(name);
    return id < MAG_STATE_LIMIT ? MagSetFlag(id, v != 0) : MagSetValue(id - MAG_STATE_LIMIT, v);
}
static const MagScreenDef* Def(const char* ref) {
    return MagScreenDefOf(MagScreenAssetOf(ref));
}
static int ItemNo(const char* ref, const char* name) {
    const MagScreenDef* d = Def(ref);
    for (int i = 0; d && i < d->count; ++i)
        if (!strcmp(d->item[i].name, name)) return i;
    return -1;
}
static bool Stop_(void) {
    EdStop();
    return true;
}
static bool Loud(int bus, int percent) {
    Volume(bus, percent);
    return true;
}
static MagScreenRect Where_(const char* ref, const char* name) {
    return MagScreenBox(Def(ref), ItemNo(ref, name), MagScreenView(Def(ref), 1280, 720));
}
static const char* Focused(void) {
    const MagScreenDef* d = MagScreenTop();
    const int f = mag_screen.count ? mag_screen.focus[mag_screen.count - 1] : -1;
    return d && f >= 0 && f < d->count ? d->item[f].name : "";
}
static bool Shot(const wchar_t* file) {
    return Engine_Draw(&buffer) && AseSavePng(file, pixels, 1280, 720);
}
static u32 At(f32 x, f32 y) {
    return pixels[(int)y * 1280 + (int)x] & 0xFFFFFF;
}
static const char* Words(const char* text) {
    static char out[512];
    mag_screen_level = mag_screen.count - 1;
    MagScreenExpand(text, NULL, out, sizeof(out));
    mag_screen_level = -1;
    return out;
}
static bool Say_(const char* text, const char* want) { // sozcuk beklenen mi; degilse yazar
    const char* now = Words(text);
    if (strcmp(now, want)) fprintf(stderr, "sozcuk %s: '%s', beklenen '%s'\n", text, now, want);
    return !strcmp(now, want);
}
static bool Odak(const char* name) { // odak
    if (strcmp(Focused(), name)) fprintf(stderr, "odak '%s', beklenen '%s'\n", Focused(), name);
    return !strcmp(Focused(), name);
}
static bool Bad(const char* line, const char* wants) { // bu satir okunmaz, hata sebebi soyler
    static MagScreenDef d;
    char text[600];
    sprintf_s(text, sizeof(text), "MAG_SCREEN 1\n%s\n", line);
    const bool ok = MagScreenParse(text, &d);
    if (ok || !strstr(d.error, wants)) fprintf(stderr, "bekleme: %s -> %s\n", line, ok ? "okundu" : d.error);
    return !ok && strstr(d.error, wants) != NULL;
}
static void Picture(const char* name, int w, int h, u32 inside, u32 edge) {
    static u32 px[256 * 256];
    wchar_t path[1300];
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) px[y * w + x] = 0xFF000000u | (x < 3 || y < 3 || x >= w - 3 || y >= h - 3 ? edge : inside);
    swprintf_s(path, 1300, L"%ls\\%hs.png", folder, name);
    if (AseSavePng(path, px, w, h)) (void)EdImportImage(path, name);
}
static void WaveFile(const wchar_t* path, int frames) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return;
    u32 bytes = (u32)frames * 2, riff = 36 + bytes, sixteen = 16, rate = 48000, second = 96000;
    unsigned short pcm = 1, mono = 1, align = 2, bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&sixteen, 4, 1, f);
    fwrite(&pcm, 2, 1, f), fwrite(&mono, 2, 1, f), fwrite(&rate, 4, 1, f), fwrite(&second, 4, 1, f);
    fwrite(&align, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < frames; ++i) {
        short s = (short)((i / 40 % 2) * 4000 - 2000);
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
}
static int UiVoices(const char* name) {
    int n = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        n += mag_audio.voices[i].file[0] && mag_audio.voices[i].bus == AUDIO_UI && strstr(mag_audio.voices[i].file, name) != NULL;
    return n;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-oyuncu-%lu", base, GetCurrentProcessId());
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

    // 0) Dil: hatali satir ne istedigini soyler.
    CHECK(Bad("button a 0 0 10 10 page=0", "page 1..20") && Bad("text a 0 0 10 10 show=YOK", "show/enable"));
    CHECK(Bad("text a 0 0 10 10 show=!HEALTH<3", "show/enable") && Bad("text a 0 0 10 10 options=\"a|b\"", "choice"));
    CHECK(Bad("choice a 0 0 10 10 bind=OPTION.shake", "options=") && Bad("choice a 0 0 10 10 bind=OPTION.yok options=\"a|b\"", "bind:"));
    CHECK(Bad("choice a 0 0 10 10 bind=OPTION.shake options=\"a|b\" values=\"1\"", "same number"));
    CHECK(Bad("slider a 0 0 10 10 bind=LANGUAGE", "LANGUAGE is for choice") && Bad("gauge a 0 0 10 10 bind=HEALTH look=frames", "frames"));
    CHECK(Bad("button a 0 0 10 10 look=dots", "look:") && Bad("gauge a 0 0 10 10 dir=yan", "dir:") && Bad("list a 0 0 10 10 cols=40", "cols 1..16"));
    CHECK(Bad("button a 0 0 10 10 action=page:0", "action:") && Bad("button a 0 0 10 10 action=set:HEALTH=3", "action:"));
    CHECK(Bad("enter ziplama 300", "enter fade|rise") && Bad("roll a 0 0 10 10 source=inventory", "roll:") && Bad("text a 0 0 10 10 marker=@image.x", "marker="));
    {
        bool v = false;
        CHECK(MagScreenCond("GAME.x", NULL) && MagScreenCond("!GAME.x&HEALTH>=3&STAT.can.changed!=0", NULL) && !MagScreenCond("GAME.x&", NULL) && !MagScreenCond("", NULL));
        CHECK(MagScreenPartOf("a||c", -1, NULL, 0) == 3 && MagScreenPartOf("", -1, NULL, 0) == 0);
        (void)v;
    }

    // Proje.
    CHECK(EdAddGameName("kapi", true) && EdAddGameName("gece", true) && EdAddGameName("silindi", false) && EdAddGameName("bitti", false) && EdAddGameName("zorluk", false));
    Picture("elma", 32, 32, 0xD02020, 0xD02020);
    Picture("anahtar", 32, 32, 0xD0C020, 0xD0C020);
    Picture("hucre", 48, 48, 0x203040, 0x8090A0);
    Picture("dolu", 40, 40, 0x20C040, 0x20C040);
    Picture("bos", 40, 40, 0x303030, 0x303030);
    Picture("isaret", 16, 16, 0xFF00FF, 0xFF00FF);
    Picture("sekme", 60, 20, 0x00FFFF, 0x00FFFF);
    Picture("serit", 160, 40, 0x111111, 0x111111);
    Picture("ok", 12, 12, 0x12FE34, 0x12FE34);
    swprintf_s(path, 1300, L"%ls\\gez.wav", folder);
    WaveFile(path, 4800);
    CHECK(EdImportSound(path, "gez") >= 0);
    swprintf_s(path, 1300, L"%ls\\bas.wav", folder);
    WaveFile(path, 4800);
    CHECK(EdImportSound(path, "bas") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.elma", "items/elma.mag", "MAG_ITEM 1\nname Elma\ngroup consumable\nicon @image.elma\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.anahtar", "items/anahtar.mag", "MAG_ITEM 1\nname Anahtar\ngroup key\nicon @image.anahtar\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.jenerik", "items/jenerik.mag", "MAG_ITEM 1\nname Jenerik\ngroup quest\npage * Yapım\\nBir ekip\npage * Son\\nTeşekkürler\n", NULL) >= 0);
    CHECK(EdNewCinema("gece", 0) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.canta", "ui/canta.mag",
                            "MAG_SCREEN 1\nback true\nenter fade 300\npanel kutu 0 0 900 600 anchor=center\n"
                            "button b1 20 20 120 40 parent=kutu anchor=top-left text=\"Çanta\" action=page:1 tip=\"Eşyaların\"\n"
                            "button b2 150 20 120 40 parent=kutu anchor=top-left text=\"Defter\" action=page:2 tip=\"Notların\" active=@image.sekme\n"
                            "button b3 280 20 120 40 parent=kutu anchor=top-left text=\"Kapı\" action=page:2 enable=GAME.kapi\n"
                            "list esya 20 80 320 240 parent=kutu anchor=top-left source=inventory rows=3 cols=4 cell=@image.hucre page=1\n"
                            "list yemek 360 80 320 80 parent=kutu anchor=top-left source=inventory rows=2 filter=consumable look=picture row=\"{ROW.name}|x{ROW.count}\" page=1\n"
                            "text sayi 360 200 300 30 parent=kutu anchor=top-left text=\"{SELECTED.name}\" page=1 show=SELECTED\n"
                            "text gizli 360 240 300 30 parent=kutu anchor=top-left text=\"gece\" show=GAME.gece&!GAME.kapi\n"
                            "button sil 20 400 160 40 parent=kutu anchor=top-left text=\"Sil\" action=add:GAME.silindi=1 confirm=\"Silinsin mi?\" yes=\"Sil\" page=2 marker=@image.isaret\n"
                            "choice zor 20 460 360 40 parent=kutu anchor=top-left text=\"Zorluk\" bind=GAME.zorluk options=\"Kolay|Orta|Zor\" values=\"1|3|5\" page=2\n"
                            "text ipucu 20 540 600 30 parent=kutu anchor=top-left text=\"{TIP}\"\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.ayar", "ui/ayar.mag",
                            "MAG_SCREEN 1\nback true\npanel kutu 0 0 800 640 anchor=center\n"
                            "choice sars 20 20 360 36 parent=kutu anchor=top-left text=\"Sarsıntı\" bind=OPTION.shake options=\"Kapalı|Az|Tam\" values=\"0|50|100\"\n"
                            "choice dil 20 64 360 36 parent=kutu anchor=top-left text=\"Dil\" bind=LANGUAGE options=\"Türkçe|English\" values=\"tr|en\"\n"
                            "toggle ipuc 20 108 360 36 parent=kutu anchor=top-left text=\"İpuçları\" bind=OPTION.tips\n"
                            "slider muz 20 152 360 36 parent=kutu anchor=top-left text=\"Müzik\" bind=VOLUME.music max=100\n"
                            "list tus 20 200 500 360 parent=kutu anchor=top-left source=keys rows=9\n"
                            "button sifir 540 200 200 40 parent=kutu anchor=top-left text=\"Sıfırla\" action=keys:reset\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.jenerik", "ui/jenerik.mag",
                            "MAG_SCREEN 1\nback true\nbackdrop @cinema.gece\nroll yazi 0 0 600 300 anchor=center source=@item.jenerik speed=60 action=add:GAME.bitti=1 align=center\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.oldu", "ui/oldu.mag",
                            "MAG_SCREEN 1\npanel kutu 0 0 500 240 anchor=center\ntext t 0 20 400 40 parent=kutu anchor=top text=\"Öldün\"\nbutton son 0 90 300 40 parent=kutu anchor=top text=\"Son kayıt\" action=load:last enable=SAVES\n"
                            "button bas 0 140 300 40 parent=kutu anchor=top text=\"Baştan\" action=restart\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.kayit", "ui/kayit.mag",
                            "MAG_SCREEN 1\nback true\npanel kutu 0 0 800 500 anchor=center\nlist yuva 20 20 500 400 parent=kutu anchor=top-left source=saves rows=4 look=picture row=\"{ROW.room} {ROW.play}|{ROW.time}\\n{ROW.note}\" action=save:selected confirm=\"Üstüne yazılsın mı?\"\n"
                            "image resim 540 20 240 135 parent=kutu anchor=top-left image=@SLOT\ntext bilgi 540 170 240 30 parent=kutu anchor=top-left text=\"{SLOT.room} {SLOT.play}\"\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.harita", "ui/harita.mag",
                            "MAG_SCREEN 1\nback true\nmap harita 0 0 700 500 anchor=center floors=\"Bodrum|Zemin\" marker=@image.isaret\ntext kat 0 20 300 30 anchor=top text=\"{FLOOR.name}\"\n"
                            "button alt 20 0 80 40 anchor=left text=\"v\" action=floor:prev\nbutton ust 20 60 80 40 anchor=left text=\"^\" action=floor:next\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.gosterge", "ui/gosterge.mag",
                            "MAG_SCREEN 1\ngauge can 20 220 200 20 anchor=top-left bind=HEALTH max=HEALTH.max look=full fill=D03030 ghost=F0E0A0 track=202020 notches=4\n"
                            "gauge kalp 20 250 200 32 anchor=top-left bind=HEALTH.percent look=dots notches=5 image=@image.bos fill_image=@image.dolu\n"
                            "gauge dik 240 220 20 100 anchor=top-left bind=HEALTH.percent look=full dir=up fill=3080D0 track=202020\n"
                            "gauge saat 280 220 60 60 anchor=top-left bind=HEALTH.percent look=clock fill=80D080 track=101010\n"
                            "gauge kare 360 220 40 40 anchor=top-left bind=HEALTH.percent look=frames image=@image.serit frames=4\n"
                            "gauge boss 0 120 400 16 anchor=top bind=BOSS.percent look=full fill=A02060 track=202020 show=BOSS\n"
                            "text bossad 0 140 400 24 anchor=top text=\"{BOSS.name}\" show=BOSS align=center\n", NULL) >= 0);
    CHECK(EdSetSettingKey("pause", "@ui.canta") && EdSetSettingKey("death", "@ui.oldu") && EdSetSettingKey("death_delay", "500") && EdSetSettingKey("hud", "@ui.gosterge") &&
          EdSetSettingKey("map", "@ui.harita") && EdSetSettingKey("open_i", "@ui.ayar") && EdSetSettingKey("hurt_flash", "C01010") && EdSetSettingKey("cursor_ui", "@image.ok") &&
          EdSetSettingKey("ui_sound_move", "@sound.gez") && EdSetSettingKey("ui_sound_press", "@sound.bas") && EdSetSettingKey("preferences", "oyuncu_testi") && EdSetSettingKey("combat_hud", "false"));
    {
        static char room[8192];
        CHECK(EdRoomText(EdFindAsset("@room.start"), room, sizeof(room)));
        strcat_s(room, sizeof(room), "map 2 0 1\nmark @image.isaret 50 50\nmark @image.elma 20 80 kapi\n");
        CHECK(WriteAsset("@room.start", room));
        CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.golge", "templates/golge.mag", "MAG_TEMPLATE 1\nkind enemy\nsize 30 30\nhealth 100\nspeed 60\nboss 1\n", NULL) >= 0);
        CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bodrum", "rooms/bodrum.mag", "MAG_LAYOUT 1\nroom 640 360 202020 100 200\nspawn golge 420 200 @template.golge\nmap 2 0 0\ntitle Bodrum\n", NULL) >= 0);
    }
    static MagProjectReport report;
    CHECK(MagCheckProject(&report, stderr) && report.errors == 0);
    CHECK(EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && !Error()[0] && Steps(2, -1));
    CHECK(MagPlayerHealth(100));

    // 1) Sayfalar, ipucu, kosul: Esc acar ve kapatir; sekme sayfayi degistirir; gizli/soluk oge odak almaz.
    CHECK(AddItem(MagContentOrdinal("@item.elma", MAG_CONTENT_ITEM), 3) && AddItem(MagContentOrdinal("@item.anahtar", MAG_CONTENT_ITEM), 1) && AddItem(MagContentOrdinal("@item.jenerik", MAG_CONTENT_ITEM), 1));
    CHECK(Steps(1, KEY_ESCAPE) && ScreenShown("@ui.canta") && Engine_EscapeUsed() && UiVoices("bas") == 1);
    CHECK(Odak("b1") && Say_("{TIP}", "Eşyaların") && Say_("{SELECTED.name}", "Elma"));
    CHECK(Steps(1, KEY_RIGHT) && Odak("b2") && UiVoices("gez") >= 1 && Steps(1, KEY_ENTER) && mag_screen.page[0] == 2 && Say_("{TIP} {PAGE}", "Notların 2"));
    CHECK(!MagScreenSeen(Def("@ui.canta"), ItemNo("@ui.canta", "esya"), 2) && MagScreenSeen(Def("@ui.canta"), ItemNo("@ui.canta", "sil"), 2));
    CHECK(!MagScreenSeen(Def("@ui.canta"), ItemNo("@ui.canta", "gizli"), 2) && Put("gece", 1) && MagScreenSeen(Def("@ui.canta"), ItemNo("@ui.canta", "gizli"), 2));
    CHECK(Steps(1, KEY_RIGHT) && Odak("b2") && Put("kapi", 1) && Steps(1, KEY_RIGHT) && Odak("b3") && Steps(1, KEY_RIGHT) && Odak("b3")); // kosul tuttu, dugme canlandi; sagda baska yok
    CHECK(Shot(L"build\\oyuncu-sayfa.png"));
    // Onay: varsayilan vazgec; ok tusu Evet; Esc iptal, ekran acik kalir.
    CHECK(Steps(1, KEY_DOWN) && Odak("sil") && Steps(1, KEY_ENTER) && mag_screen.confirm && Shot(L"build\\oyuncu-onay.png") && Steps(1, KEY_ENTER) && !mag_screen.confirm && Value_("silindi") == 0);
    CHECK(Steps(1, KEY_ENTER) && Steps(1, KEY_ESCAPE) && !mag_screen.confirm && ScreenShown("@ui.canta") && Value_("silindi") == 0);
    CHECK(Steps(1, KEY_ENTER) && Steps(1, KEY_LEFT) && mag_screen.confirm_pick == 1 && Steps(1, KEY_ENTER) && Value_("silindi") == 1);
    {
        CHECK(Steps(1, KEY_ENTER) && mag_screen.confirm);
        const MagConfirmPlace p = MagConfirmLayout("Sil", MagText(MSG_CONFIRM_NO));
        mouse_at_x = p.bx[0] + 10, mouse_at_y = p.by + 10;
        CHECK(One(-1, false) && mag_screen.confirm_pick == 1 && One(-1, true) && Value_("silindi") == 2 && !mag_screen.confirm);
    }
    // Secenek satiri: klavye ve fare; degerler 1, 3, 5.
    CHECK(Steps(1, KEY_DOWN) && Odak("zor") && Steps(1, KEY_RIGHT) && Value_("zorluk") == 3 && Steps(1, KEY_RIGHT) && Value_("zorluk") == 5 && Steps(1, KEY_RIGHT) && Value_("zorluk") == 1 && Steps(1, KEY_LEFT) && Value_("zorluk") == 5);
    {
        const MagScreenRect r = Where_("@ui.canta", "zor");
        mouse_at_x = r.x + r.w * 0.6f, mouse_at_y = r.y + 10;
        CHECK(One(-1, true) && Value_("zorluk") == 3);
        mouse_at_x = r.x + r.w * 0.95f;
        CHECK(One(-1, true) && Value_("zorluk") == 5);
    }
    // Izgara: ok tuslari hucre hucre; fare gezdirince odak gelir, duran fare odagi geri almaz.
    mouse_at_x = mouse_at_y = -1;
    CHECK(Steps(1, KEY_P) && !ScreenShown("@ui.canta") && Steps(1, KEY_P) && ScreenShown("@ui.canta") && mag_screen.page[0] == 1); // P de menu tusu
    CHECK(Steps(1, KEY_DOWN) && Steps(1, KEY_DOWN) && Steps(1, KEY_DOWN) && Odak("esya"));
    CHECK(Steps(1, KEY_RIGHT) && Say_("{SELECTED.name}", "Anahtar") && Steps(1, KEY_RIGHT) && Say_("{SELECTED.name}", "Jenerik") && Steps(1, KEY_LEFT) && Say_("{SELECTED.name}", "Anahtar"));
    CHECK(Steps(30, -1) && Shot(L"build\\oyuncu-canta.png"));
    {
        const MagScreenRect r = Where_("@ui.canta", "esya");
        CHECK(At(r.x + r.w / 8, r.y + r.h / 6) == 0xD02020 && At(r.x + r.w * 3 / 8, r.y + r.h / 6) == 0xD0C020); // hucrelerde esya resimleri
        const MagScreenItem* food = &Def("@ui.canta")->item[ItemNo("@ui.canta", "yemek")];
        static char rows[32][MAG_SCREEN_ROW];
        CHECK(MagScreenListRows(food, rows, 32) == 1 && !strcmp(rows[0], "Elma\tx3")); // filtre ve saga yaslanan sutun
    }
    CHECK(Steps(1, KEY_RIGHT) && Steps(1, KEY_RIGHT) && Odak("yemek") && Steps(1, KEY_DOWN) && Odak("b1")); // satirin ucundan yandaki ogeye; altta kimse yoksa basa
    {
        const MagScreenRect r = Where_("@ui.canta", "b2");
        mouse_at_x = r.x + 5, mouse_at_y = r.y + 5;
        CHECK(One(-1, false) && Odak("b2") && One(-1, false) && One(KEY_LEFT, false) && Odak("b1") && One(-1, false) && Odak("b1"));
    }
    CHECK(Shot(L"build\\oyuncu-imlec.png") && At(mouse_at_x + 5, mouse_at_y + 5) == 0x12FE34 && Engine_CursorHidden()); // oyunun imleci
    mouse_at_x = mouse_at_y = -1;
    CHECK(Steps(1, KEY_ESCAPE) && !ScreenShown("@ui.canta") && Engine_EscapeUsed());
    { // nisangah ve ikinci hali: resim ortasindan, kosul tutunca oteki resim
        strcpy_s(mag_ui_config.cursor, 64, "@image.elma"), strcpy_s(mag_ui_config.cursor_alt, 64, "@image.ok"), strcpy_s(mag_ui_config.alt_when, 64, "HEALTH<50");
        mouse_at_x = 300, mouse_at_y = 300;
        CHECK(MagPlayerHealth(100) && One(-1, false) && Shot(L"build\\oyuncu-nisan.png"));
        const u32 whole = At(303, 303);
        CHECK(whole != 0x12FE34 && MagPlayerHealth(40) && One(-1, false) && Shot(L"build\\oyuncu-nisan.png") && At(303, 303) == 0x12FE34);
        CHECK(MagPlayerHealth(100) && One(-1, false) && Shot(L"build\\oyuncu-nisan.png") && At(303, 303) == whole);
        mag_ui_config.cursor[0] = mag_ui_config.cursor_alt[0] = 0;
        mouse_at_x = mouse_at_y = -1;
    }

    // 2) Ekran acan tus, secenekler, dil, tus atama.
    CHECK(Steps(1, KEY_I) && ScreenShown("@ui.ayar") && Steps(1, KEY_I) && !ScreenShown("@ui.ayar") && Steps(1, KEY_I));
    CHECK(Odak("sars") && MagShakeScale() == 1 && Steps(1, KEY_LEFT) && MagShakeScale() == 0.5f && Steps(1, KEY_LEFT) && MagShakeScale() == 0);
    CHECK(Steps(1, KEY_DOWN) && Odak("dil") && Steps(1, KEY_RIGHT) && !strcmp(mag_language, "en") && Steps(1, KEY_LEFT) && strcmp(mag_language, "en"));
    CHECK(Steps(1, KEY_DOWN) && Steps(1, KEY_ENTER) && !mag_options[OPTION_TIPS] && Steps(1, KEY_ENTER) && mag_options[OPTION_TIPS] == 1);
    CHECK(Steps(1, KEY_DOWN) && Steps(1, KEY_DOWN) && Odak("tus"));
    {
        const MagScreenItem* keys = &Def("@ui.ayar")->item[ItemNo("@ui.ayar", "tus")];
        static char rows[32][MAG_SCREEN_ROW];
        CHECK(MagScreenListRows(keys, rows, 32) == 9 && !strcmp(rows[0], "Sola yürü\tA"));
        // Kosma tusu F; sonra Kullan'a F verilince ikisi yer degistirir.
        for (int i = 0; i < 4; ++i) CHECK(Steps(1, KEY_DOWN));
        CHECK(Steps(1, KEY_ENTER) && mag_screen.wait_key == 5 && MagScreenListRows(keys, rows, 32) == 9 && strstr(rows[4], MagText(MSG_KEY_WAIT)) && Shot(L"build\\oyuncu-tuslar.png"));
        CHECK(Steps(1, KEY_F) && BoundKey(INPUT_RUN) == KEY_F && !mag_screen.wait_key);
        CHECK(Steps(1, KEY_DOWN) && Steps(1, KEY_ENTER) && Steps(1, KEY_F) && BoundKey(INPUT_USE) == KEY_F && BoundKey(INPUT_RUN) == KEY_E);
        CHECK(Steps(1, KEY_ENTER) && Steps(1, KEY_ESCAPE) && BoundKey(INPUT_USE) == KEY_F && ScreenShown("@ui.ayar")); // vazgec
        const MagScreenRect r = Where_("@ui.ayar", "sifir");
        mouse_at_x = r.x + 5, mouse_at_y = r.y + 5;
        CHECK(One(-1, true) && BoundKey(INPUT_USE) == KEY_E && BoundKey(INPUT_RUN) == KEY_SHIFT);
        mouse_at_x = mouse_at_y = -1;
    }
    CHECK(Steps(1, KEY_ESCAPE));

    // 3) Oyuncu tercihleri: yalniz degisenler yazilir, yeni oyunda geri gelir; eski kayit tercihi geri almaz.
    CHECK(UserSettings("oyuncu_testi") == false); // oyun surerken okunmaz
    mag_preferences_host = true;
    CHECK(Stop_() && EdPlay(1280, 720) && !Error()[0] && Steps(1, -1) && mag_preferences_active >= 0 && MagShakeScale() == 1);
    MagOptionWrite(OPTION_SHAKE, 50);
    mag_widgets.bindings[INPUT_USE - INPUT_LEFT] = KEY_F;
    CHECK(Loud(AUDIO_MUSIC, 40) && SaveGame("eski") && Pump());
    Engine_StoreUserSettings();
    {
        wchar_t file[1024];
        static char text[4096];
        CHECK(MagPreferencesPath("oyuncu_testi", file) && EdRead(file, text, sizeof(text)));
        CHECK(!strcmp(text, "MAG_PREFS 2\nvolume music 40\noption shake 50\nkey 5 F\n") || (fprintf(stderr, "%s", text), false));
        MagOptionWrite(OPTION_SHAKE, 0);
        CHECK(Loud(AUDIO_MUSIC, 70) && LoadGame("eski") && Pump() && Steps(1, -1) && mag_audio.target[AUDIO_MUSIC] == 700);
        mag_preferences_count = 0, mag_preferences_active = -1; // yeni surec gibi
        CHECK(Stop_() && EdPlay(1280, 720) && Steps(1, -1) && MagShakeScale() == 0.5f && BoundKey(INPUT_USE) == KEY_F && mag_audio.target[AUDIO_MUSIC] == 400);
        DeleteFileW(file);
        mag_preferences_count = 0, mag_preferences_active = -1, mag_preferences_host = false;
    }
    CHECK(Stop_() && EdPlay(1280, 720) && Steps(2, -1) && MagShakeScale() == 1);
    CHECK(MagPlayerHealth(100));

    // 4) Gosterge: bicimler, iz, parlama, solma, olum ekrani.
    CHECK(MagPlayerHealth(100) && Steps(40, -1) && Shot(L"build\\oyuncu-gosterge.png") && At(200, 230) == 0xD03030 && At(250, 230) == 0x3080D0 && At(180, 266) == 0x20C040);
    CHECK(MagHurt(40) && mag_health == 60 && Steps(2, -1) && mag_hud.hurt > 0.5f && Shot(L"build\\oyuncu-hasar.png"));
    CHECK(At(100, 230) == 0xD03030 && At(180, 226) != 0x202020 && At(180, 226) != 0xD03030 && At(250, 230) != 0x3080D0 && At(180, 266) != 0x20C040 && At(3, 400) != At(640, 400));
    CHECK(Steps(150, -1) && mag_hud.ghost[0] < 0.61f && mag_hud.hurt == 0);
    mag_options[OPTION_HUD] = MAG_HUD_FIGHT;
    CHECK(Steps(400, -1) && mag_hud.shown == 0 && Shot(L"build\\oyuncu-sade.png") && At(100, 230) != 0xD03030 && Steps(1, -1));
    (void)MagHurt(5);
    CHECK(Steps(15, -1) && mag_hud.shown == 1);
    mag_options[OPTION_HUD] = MAG_HUD_ALWAYS;
    CHECK(SaveGame("slot2") && Pump() && Steps(60, -1) && MagHurt(500) && mag_health == 0 && Steps(10, -1) && !ScreenShown("@ui.oldu") && Steps(1, KEY_P) && !ScreenShown("@ui.canta") && Steps(40, -1) && ScreenShown("@ui.oldu"));
    CHECK(Odak("son") && Shot(L"build\\oyuncu-olum.png") && Steps(1, KEY_ENTER) && Pump() && Steps(1, -1) && mag_health == 55 && !ScreenShown("@ui.oldu"));

    // 5) Kayit karti: oda, sure, resim; dolu yuvada onay ister, bos yuvada sormaz.
    CHECK(Screen("@ui.kayit") && mag_screen.slot == 1 && Steps(1, KEY_ENTER) && !mag_screen.confirm && Pump() && Steps(1, -1));
    CHECK(MagSaveInfoOf("slot1") && MagSaveInfoOf("slot1")->shot >= 0 && Steps(1, KEY_ENTER) && mag_screen.confirm && Steps(1, KEY_ESCAPE) && Shot(L"build\\oyuncu-kayit.png"));
    {
        const MagImage* im = MagImageAt(MagSaveInfoOf("slot1")->shot);
        CHECK(im && im->width == MAG_SHOT_W && im->height == MAG_SHOT_H);
        CHECK(MagScreenRead("SAVES") >= 2 && MagScreenLastSave() == 1);
        CHECK(SaveGame("slot3") && Pump()); // uretilen gorselle kayit; sonra yuklenir
        CHECK(LoadGame("slot3") && Pump() && !Error()[0]);
    }
    CHECK(!mag_screen.count); // yuklenen oyun ekranlari kapali baslar

    // 6) Akan yazi ve arka sahne: basili tutunca hizli, bitince eylem bir kez.
    CHECK(Screen("@ui.jenerik") && Steps(120, -1) && mag_screen.roll[0] > 119 && mag_screen.roll[0] < 122 && Shot(L"build\\oyuncu-jenerik.png"));
    CHECK(Steps(1, KEY_SPACE) && mag_screen.roll[0] > 123);
    for (int i = 0; i < 1200 && Value_("bitti") == 0; ++i) CHECK(Steps(1, KEY_SPACE));
    CHECK(Value_("bitti") == 1 && Steps(30, -1) && Value_("bitti") == 1 && Steps(1, KEY_ESCAPE) && !ScreenShown("@ui.jenerik"));

    // 7) Harita: katlar ve isaretler. 8) Boss cubugu.
    CHECK(Steps(1, KEY_M) && ScreenShown("@ui.harita") && Say_("{FLOOR.name}", "Zemin") && Shot(L"build\\oyuncu-harita.png"));
    CHECK(MagKitFloorMove(0, -1) == 0); // bodrum gezilmedi
    CHECK(Steps(1, KEY_M) && !ScreenShown("@ui.harita"));
    CHECK(Go(MAG_ROOM_BASE - MagContentOrdinal("@room.bodrum", MAG_CONTENT_ROOM)) && Steps(90, -1) && MagScreenRead("BOSS") == 1 && MagScreenRead("BOSS.percent") == 100 && Say_("{BOSS.name}", "Golge") && Shot(L"build\\oyuncu-boss.png") && At(640, 128) == 0xA02060);
    CHECK(Steps(1, KEY_M) && Say_("{FLOOR.name}", "Bodrum") && MagKitFloorMove(0, 1) == 1);
    {
        const MagScreenRect r = Where_("@ui.harita", "ust");
        mouse_at_x = r.x + 5, mouse_at_y = r.y + 5;
        CHECK(One(-1, true) && mag_screen.floor == 1 && Say_("{FLOOR.name}", "Zemin"));
        mouse_at_x = mouse_at_y = -1;
    }
    CHECK(Steps(1, KEY_ESCAPE));

    // 9) Geri sarma: ekranlarin durumu adim adim ayni.
    CHECK(Steps(1, KEY_I) && Steps(1, KEY_DOWN) && Steps(3, -1));
    {
        const i64 now = (i64)Engine_Tick();
        const MagTrace a = MagCaptureTrace();
        CHECK(ReplaySeek(now - 60) && Pump() && ReplaySeek(now) && Pump());
        const MagTrace b = MagCaptureTrace();
        CHECK(MagTraceDigest(&a) == MagTraceDigest(&b) && ScreenShown("@ui.ayar") && Odak("dil"));
        // Bir adim geri: ekran acik, secim bir once; ekranin acilmasindan onceye donunce kapali.
        CHECK(ReplaySeek(now - 4) && Pump() && ScreenShown("@ui.ayar") && Odak("sars") && ReplaySeek(now - 5) && Pump() && !mag_screen.count);
        CHECK(ReplaySeek(now) && Pump() && ScreenShown("@ui.ayar") && Odak("dil"));
    }
    CHECK(Stop_());
    printf("PASS player ui: %d checks\n", checks);
    return 0;
}
