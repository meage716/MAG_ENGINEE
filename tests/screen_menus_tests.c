// 27.5c: rol ekranlarinin sag tik menuleri (seviye ayri: level_menus_tests.c). Senarist tuvali: bos yere yeni dugum (tur alt
// menusu), dugume cogalt, durum (alt menu), sil; sag surukleme kaydirir. UI tuvali: bos yere oge ekle (tur alt menusu), ogeye
// cogalt, hizala, sil. Ses kutuphanesi: odanin ortam sesi / muzigi yap. Kod alani: API'de ara, kesme noktasi. Menuler tasmaz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,st.status,uiv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { EdJournalBreak(); ShFrame(&target, in, 1.0f); }
static void RClick(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
}
static void ClickRect(ShRect r) {
    ShInput in = none;
    in.inside = true, in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false, in.released = true;
    Frame(&in);
}
// Sol listedeki ya da sag formdaki satir: gorunene kadar kaydirir.
static ShRect Row(const char* key, int i) {
    ShRect r = ShFieldRect(ShId(key, i));
    if (r.w > 0) return r;
    for (int part = 0; part < 2; ++part) {
        f32* scroll = part ? &uiv.form_scroll : &uiv.list_scroll;
        for (int k = 0; k < 40; ++k) {
            *scroll = (f32)k * 100;
            Frame(&none);
            Frame(&none);
            r = ShFieldRect(ShId(key, i));
            if (r.w > 0) return r;
        }
        *scroll = 0;
        Frame(&none);
    }
    return r;
}
static void MenuItem(int i) { ClickRect(ShFieldRect(ShId("sh.menu", i))); }
static int StcIndex(int act) {
    for (int i = 0; i < stc.count; ++i)
        if (stc.act[i] == act) return i;
    return -1;
}
static int UmIndex(int act) {
    for (int i = 0; i < uit.acts; ++i)
        if (uit.act[i] == act) return i;
    return -1;
}
static bool SaveWav(const wchar_t* path) {
    int n = 4410;
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    u32 data = (u32)n * 2, h[11] = {0x46464952u, 36 + data, 0x45564157u, 0x20746D66u, 16, 1u | (1u << 16), 44100, 88200, 2u | (16u << 16), 0x61746164u, data};
    fwrite(h, 4, 11, f);
    for (int i = 0; i < n; ++i) {
        short s = (short)(8000 * sinf(0.05f * (f32)i));
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], wav[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-scmenu-%lu", base, GetCurrentProcessId());
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE, op.pFrom = from, op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    target.width = 1400, target.height = 900, target.pitch = 1400 * 4;
    target.memory = calloc(1400 * 900, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.preview = SH_PREVIEW_RIGHT;

    // 1) Senarist.
    CHECK(EdCreateNamed(MAG_CONTENT_CHARACTER, "anlatici") >= 0);
    int dlg = EdCreateNamed(MAG_CONTENT_DIALOGUE, "giris");
    CHECK(dlg >= 0);
    sh.role = SH_ROLE_STORY, sh.selected_asset = dlg;
    Frame(&none);
    Frame(&none);
    CHECK(ed_story.nodes == 1 && st.canvas.w > 200);
    int nodes = ed_story.nodes;
    f32 emx = st.canvas.x + st.canvas.w * 0.7f, emy = st.canvas.y + st.canvas.h * 0.7f; // bos yer
    RClick(emx, emy);
    CHECK(shf.popup == ShId("st.cmenu", 0) && stc.node < 0);
    MenuItem(StcIndex(SC_NEW));
    CHECK(shf.popup == ShId("st.cnew", 0));
    MenuItem(ED_NODE_SAY);
    CHECK(ed_story.nodes == nodes + 1);
    int made = ed_story.nodes - 1;
    f32 nx = StSX((f32)ed_story.node[made].x + 40), ny = StSY((f32)ed_story.node[made].y + 12);
    RClick(nx, ny);
    CHECK(stc.node == made);
    MenuItem(StcIndex(SC_DUP));
    CHECK(ed_story.nodes == nodes + 2);
    RClick(nx, ny);
    MenuItem(StcIndex(SC_STATUS));
    CHECK(shf.popup == ShId("st.cstatus", 0));
    MenuItem(2);
    CHECK(ed_story.node[st.node].status == 2);
    RClick(nx, ny);
    MenuItem(StcIndex(SC_DEL));
    CHECK(ed_story.nodes == nodes + 1);
    { // sag surukleme kaydirir, menu yok
        f32 px = st.pan_x;
        ShInput in = none;
        in.inside = true, in.mx = emx, in.my = emy;
        Frame(&in);
        in.rpressed = in.rdown = true;
        Frame(&in);
        in.rpressed = false, in.mx -= 100;
        Frame(&in);
        in.rdown = false;
        Frame(&in);
        CHECK(!shf.popup && st.pan_x > px);
    }
    RClick(nx, ny);
    Frame(&none);
    CHECK(shu.overflow == 0);
    shf.popup = 0;

    // 2) UI. Hic ekran secili degilken butun ekranlar (yuvalar sablonuyla, motorun cizdikleri); yuva sablonu tek dugmeyle
    // projeye eklenir ve oyunda kullanilir.
    sh.role = SH_ROLE_UI, sh.selected_asset = -1;
    Frame(&none);
    Frame(&none);
    CHECK(uiv.gallery && ShFieldRect(ShId("ui.gslot", 1)).w > 0 && shu.overflow == 0);
    uiv.list_scroll = 400; // liste uzadi (basarimlar): motorun pencereleri asagida
    Frame(&none), Frame(&none);
    CHECK(ShFieldRect(ShId("ui.engine", 0)).w > 0 && shu.overflow == 0);
    uiv.list_scroll = 0;
    Frame(&none), Frame(&none);
    ClickRect(ShFieldRect(ShId("ui.gslot", 1))); // Duraklatma: projede yok, sablon gorunur
    Frame(&none);
    CHECK(!uiv.gallery && uiv.slot == 1 && uiv.asset < 0 && ShFieldRect(ShId("ui.slotadd", 0)).w > 0);
    ClickRect(ShFieldRect(ShId("ui.slotadd", 0)));
    Frame(&none);
    {
        int pause = EdFindAsset("@ui.pause");
        char value[96] = "";
        CHECK(pause >= 0 && uiv.asset == pause && uiv.slot < 0 && EdSettingValue("pause", value, sizeof(value)) && !strcmp(value, "@ui.pause"));
        CHECK(UiAssetSlot(pause) == 1 && ed_ui.ok);
    }
    uiv.list_scroll = 400;
    Frame(&none), Frame(&none);
    ClickRect(ShFieldRect(ShId("ui.engine", 0))); // motorun cizdigi: rolune git
    Frame(&none);
    CHECK(uiv.engine == 0 && ShFieldRect(ShId("ui.goto", 0)).w > 0);
    ClickRect(ShFieldRect(ShId("ui.goto", 0)));
    Frame(&none);
    CHECK(sh.role == SH_ROLE_STORY);
    sh.role = SH_ROLE_UI;
    int screen = EdCreateNamed(MAG_CONTENT_UI, "menu1");
    CHECK(screen >= 0);
    sh.role = SH_ROLE_UI, sh.selected_asset = screen;
    Frame(&none);
    Frame(&none);
    CHECK(ed_ui.ok && uiv.canvas.w > 100);
    int items = ed_ui.def.count;
    RClick(uiv.canvas.x + uiv.canvas.w * 0.08f, uiv.canvas.y + uiv.canvas.h * 0.08f); // sol ust kose: panelin disi
    CHECK(shf.popup == ShId("ui.cmenu", 0) && uiv.sel < 0);
    MenuItem(0); // Buraya ekle
    CHECK(shf.popup == ShId("ui.cadd", 0));
    MenuItem(3); // Dugme
    CHECK(ed_ui.def.count == items + 1 && ed_ui.def.item[ed_ui.def.count - 1].kind == 3);
    int b = ed_ui.def.count - 1;
    {
        ShRect r = UiItemRect(b, NULL);
        RClick(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        CHECK(uiv.sel == b && shf.popup == ShId("ui.cmenu", 0));
        MenuItem(UmIndex(UM_DUP)); // cogalt
        CHECK(ed_ui.def.count == items + 2);
        r = UiItemRect(uiv.sel, NULL);
        RClick(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        MenuItem(UmIndex(UM_ALIGN)); // hizala ▸
        CHECK(shf.popup == ShId("ui.calign", 0));
        MenuItem(1); // yatay orta
        CHECK(ed_ui.def.item[uiv.sel].anchor % 3 == 1);
        r = UiItemRect(uiv.sel, NULL);
        RClick(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        MenuItem(UmIndex(UM_DEL)); // sil
        CHECK(ed_ui.def.count == items + 1);
    }
    { // tekerlek imlecin altindaki noktayi sabit tutarak yakinlastirir, orta tus kaydirir, "Sigdir" doner; tuval panele kirpilir
        ShRect fit = uiv.canvas;
        f32 mx = fit.x + fit.w * 0.25f, my = fit.y + fit.h * 0.3f, u = (mx - fit.x) / fit.w;
        ShInput in = none;
        in.inside = true, in.mx = mx, in.my = my, in.wheel = 2;
        Frame(&in);
        in.wheel = 0;
        Frame(&in);
        CHECK(uiv.zoom.zoom > 1.2f && uiv.canvas.w > fit.w * 1.2f && fabsf(uiv.canvas.x + u * uiv.canvas.w - mx) < 2);
        CHECK(ShFieldRect(ShId("ui.canvas", 0)).w <= fit.w + ShDp(16) + 1 && ShFieldRect(ShId("ui.zoomfit", 0)).w > 0 && shu.overflow == 0);
        f32 x0 = uiv.canvas.x;
        in.mpressed = in.mdown = true;
        Frame(&in);
        in.mpressed = false, in.mx += 30;
        Frame(&in);
        in.mdown = false;
        Frame(&in);
        CHECK(fabsf(uiv.canvas.x - (x0 + 30)) < 2);
        // sag tusla surukleme de kaydirir ve menu acmaz; kipirdamadan sag tik menuyu birakinca acar
        x0 = uiv.canvas.x;
        f32 y0 = uiv.canvas.y;
        in.rpressed = in.rdown = true;
        Frame(&in);
        in.rpressed = false, in.mx -= 40, in.my += 20;
        Frame(&in);
        in.rdown = false;
        Frame(&in);
        CHECK(fabsf(uiv.canvas.x - (x0 - 40)) < 2 && fabsf(uiv.canvas.y - (y0 + 20)) < 2 && shf.popup == 0);
        RClick(in.mx, in.my);
        CHECK(shf.popup != 0);
        Frame(&(ShInput){.inside = true, .escape = true});
        CHECK(shf.popup == 0);
        ClickRect(ShFieldRect(ShId("ui.zoomfit", 0)));
        Frame(&none);
        CHECK(!ShZoomed(&uiv.zoom) && fabsf(uiv.canvas.w - fit.w) < 1);
    }
    { // listenin sag tik menusu: motorun cizdigi ipucu satiri gizlenir; ekran silinmek uzere sorulur
        ShRect row = Row("ui.engine", 3);
        CHECK(row.w > 0);
        RClick(row.x + row.w * 0.5f, row.y + row.h * 0.5f);
        CHECK(shf.popup == ShId("ui.lmenu", 0) && ulm.kind == UL_ENGINE && ulm.act[1] == ULA_HIDE);
        MenuItem(1);
        char v[96];
        CHECK(EdSettingValue("window_hint", v, sizeof(v)) && strstr(v, "hide"));
        int i = 0;
        while (i < 64 && (Row("ui.screen", i).w <= 0)) ++i;
        row = Row("ui.screen", i);
        CHECK(row.w > 0);
        RClick(row.x + row.w * 0.5f, row.y + row.h * 0.5f);
        CHECK(shf.popup == ShId("ui.lmenu", 0) && ulm.kind == UL_SCREEN && ulm.act[ulm.count - 1] == ULA_DELETE);
        MenuItem(ulm.count - 1);
        CHECK(shd.kind == SH_ASK_DELETE && shu.overflow == 0);
        shd.kind = SH_ASK_NONE;
    }
    { // renk paneli: kutuya basinca acilir; hazir renk yazilir; alanda surukleyip birakinca yeni renk; disari tik kapatir
        ClickRect(Row("ui.engine", 0));
        ShRect f = ShFieldRect(ShId("ui.wcolor", 20));
        CHECK(f.w > 0);
        ClickRect((ShRect){f.x + f.w - ShDp(16), f.y + ShDp(4), ShDp(8), f.h - ShDp(8)}); // ok
        CHECK(shcp.owner == ShId("ui.wcolor", 20) && ShFieldRect(ShId("sh.color.sv", 0)).w > 0);
        ClickRect(ShFieldRect(ShId("sh.color.sw", 6))); // 0xE06C75
        Frame(&none);
        char v[160];
        CHECK(EdSettingValue("window_talk", v, sizeof(v)) && strstr(v, "color=E06C75") && shcp.recent_count >= 1);
        ShRect sv = ShFieldRect(ShId("sh.color.sv", 0));
        ShInput in = none;
        in.inside = true, in.mx = sv.x + sv.w * 0.1f, in.my = sv.y + sv.h * 0.9f;
        Frame(&in);
        in.pressed = in.down = true;
        Frame(&in);
        in.pressed = false, in.mx = sv.x + 2, in.my = sv.y + sv.h - 2; // sol alt: siyaha yakin
        Frame(&in);
        in.down = false, in.released = true;
        Frame(&in);
        in.released = false;
        Frame(&in);
        CHECK(EdSettingValue("window_talk", v, sizeof(v)) && !strstr(v, "color=E06C75") && shu.overflow == 0);
        ClickRect((ShRect){4, 4, 4, 4}); // disari
        CHECK(shcp.owner == 0);
    }
    { // yazi tipi: hazir font tek tikla projeye kopyalanir (lisansiyla) ve ekranin temasina yazilir
        UiOpenAsset(screen, &sh.selected_asset);
        uiv.sel = -1;
        Frame(&none);
        Frame(&none);
        ShRect f = ShFieldRect(ShId("ui.font", 0));
        for (int k = 0; k < 20 && f.w <= 0; ++k) { // ozellikler kayar
            ShInput in = none;
            in.inside = true, in.mx = ShFieldRect(ShId("ui.c0", 0)).x + 20, in.my = ShFieldRect(ShId("ui.c0", 0)).y + 5, in.wheel = -1;
            Frame(&in);
            Frame(&none);
            f = ShFieldRect(ShId("ui.font", 0));
        }
        CHECK(f.w > 0);
        ClickRect(f);
        CHECK(shf.popup != 0 && !strcmp(shf.items[0], "(oyunun)") && !strncmp(shf.items[2], "Hazır: Press Start", 18));
        CHECK(!strncmp(shf.items[shf.count - 1], "Dosyadan yükle", 14));
        MenuItem(2);
        Frame(&none);
        int font = EdFindAsset("@font.press_start");
        CHECK(font >= 0 && !strcmp(ed_ui.def.font, "@font.press_start"));
        wchar_t p[1024];
        static char text[4096];
        CHECK(MagEditorAssetPath("fonts/press_start.mag", p, 1024) && EdRead(p, text, sizeof(text)) && strstr(text, "license OFL-1.1"));
        CHECK(MagEditorAssetPath("fonts/press_start.OFL.txt", p, 1024) && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES);
        CHECK(strstr(uiv.status, "Yazı tipi yazıldı") && shu.overflow == 0);
        ClickRect(ShFieldRect(ShId("ui.font", 0)));
        MenuItem(shf.count - 1); // dosyadan: kabuk dosya secer
        CHECK(uiv.want_font || sh.request == SH_REQ_IMPORT_FONT);
        sh.request = SH_REQ_NONE;
    }
    { // harita ogesinin ic parcalari: renkler, kutu boyu, gezilmemis oda yazisi panelden; dosyaya yazilir, motor okur
        int m = EdUiAdd(SC_MAP, -1);
        CHECK(m >= 0);
        uiv.sel = m;
        Frame(&none);
        Frame(&none);
        ShRect c0 = {0};
        for (int k = 0; k < 30 && (c0 = ShFieldRect(ShId("ui.map0", 0))).w <= 0; ++k) {
            ShInput in = none;
            ShRect any = ShFieldRect(ShId("ui.focus", 0)).w > 0 ? ShFieldRect(ShId("ui.focus", 0)) : ShFieldRect(ShId("ui.c0", 0));
            in.inside = true, in.mx = any.x + 20, in.my = any.y + 5, in.wheel = -1;
            Frame(&in);
            Frame(&none);
        }
        CHECK(c0.w > 0 && shu.overflow == 0);
        CHECK(EdUiSet(m, "here", "FF0000") && EdUiSet(m, "line", "00FF00") && EdUiSet(m, "box", "50") && EdUiSet(m, "text", "??"));
        const MagScreenItem* mi = &ed_ui.def.item[m];
        CHECK((mi->here & 0xFFFFFF) == 0xFF0000 && (mi->link & 0xFFFFFF) == 0x00FF00 && mi->box == 50 && !strcmp(mi->text, "??"));
        static char text[EX_BYTES];
        CHECK(EdScreenWrite(&ed_ui.def, text, sizeof(text)) && strstr(text, "here=FF0000") && strstr(text, "line=00FF00") && strstr(text, "box=50"));
        static MagScreenDef parsed;
        CHECK(EdScreenParseText(text, &parsed, "ui.test") && (parsed.item[m].here & 0xFFFFFF) == 0xFF0000 && parsed.item[m].box == 50);
        Frame(&none);
        ShRect reset = ShFieldRect(ShId("ui.mapreset", 0));
        CHECK(reset.w > 0);
        ClickRect(reset);
        CHECK(!ed_ui.def.item[m].here && !ed_ui.def.item[m].box && !ed_ui.def.item[m].text[0]);
        CHECK(EdUiDelete(m));
        uiv.sel = -1;
    }
    { // motorun yazilari: UI rolunde liste; ayar 'text KIMLIK metin' yer tutucular denetlenir, MagText projenin yazisini verir
        ClickRect(Row("ui.texts", 0));
        Frame(&none);
        CHECK(uiv.texts && ShFieldRect(ShId("ui.text_msg", MSG_INSPECT)).w > 0 && shu.overflow == 0);
        CHECK(EdSetSettingKey("text INV_AMOUNT", "Adet: %d tane"));
        char v[160];
        CHECK(EdSettingValue("text INV_AMOUNT", v, sizeof(v)) && !strcmp(v, "Adet: %d tane"));
        CHECK(!EdSetSettingKey("text INV_AMOUNT", "Adet: %s")); // yer tutucu turu farkli: reddedilir
        CHECK(!EdSetSettingKey("text YOK_BOYLE", "x"));
        static char stext[512];
        MagSettings ps;
        strcpy_s(stext, sizeof(stext), "MAG_SETTINGS 1\ntext INV_AMOUNT Adet: %d tane\ntext INSPECT %s - BAK\n");
        memset(&ps, 0, sizeof(ps));
        CHECK(MagParseSettings(stext, "t.mag", &ps) && ps.text_count == 2);
        strcpy_s(mag_text_custom[MSG_INV_AMOUNT], MAG_TEXT_CUSTOM_BYTES, "Adet: %d tane");
        CHECK(!strcmp(MagText(MSG_INV_AMOUNT), "Adet: %d tane"));
        memset(mag_text_custom, 0, sizeof(mag_text_custom));
        CHECK(EdSetSettingKey("text INV_AMOUNT", NULL) && !EdSettingValue("text INV_AMOUNT", v, sizeof(v)));
        Frame(&none);
        CHECK(ShFieldRect(ShId("ui.text_msg", MSG_INV_AMOUNT)).w > 0 || MSG_INV_AMOUNT > 20); // listede (kaydirma disinda olabilir)
        ClickRect(Row("ui.all", 0));
        CHECK(!uiv.texts && uiv.gallery);
    }
    { // onizlemede sag tik: imlecin altindaki arayuz kutusu (motorun kaydettigi) UI rolunde acilir
        int keep_w = sh_pv.frame.width, keep_h = sh_pv.frame.height;
        ShRect keep_screen = sh_pv_screen, keep_seen = sh_pv_seen;
        sh_pv.frame.width = 960, sh_pv.frame.height = 540;
        sh_pv_screen = sh_pv_seen = (ShRect){1000, 100, 480, 270}; // yari olcek
        mag_ui_hit_count = 0;
        MagUiHitAdd(2, MAG_WIN_HINT, -1, -1, 0, 500, 960, 40);
        MagUiHitAdd(1, 0, screen, 1, 100, 100, 200, 60);
        ShInput in = none;
        in.inside = true, in.mx = 1000 + 150 * 0.5f, in.my = 100 + 120 * 0.5f, in.rpressed = true;
        ShBegin(&target, &in, 1.0f);
        UiPreviewPick();
        ShEnd();
        Frame(&none);
        CHECK(uiv.asset == screen && uiv.sel == 1 && !uiv.gallery);
        in.mx = 1000 + 480 * 0.5f, in.my = 100 + 520 * 0.5f;
        mag_ui_hit_count = 0; // kare arada gercek onizlemeyi cizmis olabilir
        sh_pv.frame.width = 960, sh_pv.frame.height = 540;
        sh_pv_screen = sh_pv_seen = (ShRect){1000, 100, 480, 270};
        MagUiHitAdd(2, MAG_WIN_HINT, -1, -1, 0, 500, 960, 40);
        ShBegin(&target, &in, 1.0f);
        UiPreviewPick();
        ShEnd();
        CHECK(uiv.engine >= 0 && ui_engine[uiv.engine].window == MAG_WIN_HINT);
        mag_ui_hit_count = 0;
        sh_pv.frame.width = keep_w, sh_pv.frame.height = keep_h, sh_pv_screen = keep_screen, sh_pv_seen = keep_seen;
        uiv.engine = UiEngineOf(MAG_WIN_COMBAT); // can ve silah paneli: motorun cizimi ornek degerlerle
        Frame(&none);
        Frame(&none);
        {
            int lit = 0, rw = ui_sizes[uiv.res][0];
            const u32* fp = (const u32*)uiv.frame.memory;
            for (int y = 30; fp && y < 60; ++y)
                for (int x = rw - 340; x < rw - 30; ++x) lit += (fp[y * rw + x] & 0xFFFFFF) != 0x1B2128;
            CHECK(lit > 500 && shu.overflow == 0);
        }
        CHECK(EdSetSettingKey("window_combat", "x=40 y=300 color=402020")); // panel de bir pencere: yeri ve rengi UI'dan
        Frame(&none);
        Frame(&none);
        {
            int rw = ui_sizes[uiv.res][0];
            const u32* fp = (const u32*)uiv.frame.memory;
            CHECK(fp && (fp[320 * rw + 100] & 0xFFFFFF) == 0x402020 && ShFieldRect(ShId("ui.wbox_move", 0)).w > 0);
        }
        CHECK(EdSetSettingKey("window_combat", NULL));
        Frame(&none);
        Frame(&none);
        { // pencereyi ornekte surukle: tasi, sonra koseden boyutlandir
            int rw = ui_sizes[uiv.res][0], rh = ui_sizes[uiv.res][1];
            for (int step = 0; step < 2; ++step) {
                ShRect g = ShFieldRect(ShId(step ? "ui.wbox_size" : "ui.wbox_move", 0));
                CHECK(g.w > 0);
                ShInput mv = none;
                mv.inside = true, mv.mx = g.x + g.w * 0.5f, mv.my = g.y + g.h * (step ? 0.5f : 0.9f);
                Frame(&mv);
                mv.pressed = mv.down = true;
                Frame(&mv);
                mv.pressed = false, mv.mx -= step ? -20.0f : 24.0f, mv.my += step ? 10.0f : 60.0f;
                Frame(&mv);
                mv.down = false, mv.released = true;
                Frame(&mv);
                Frame(&none);
                char wv[256];
                MagWindowLook wl;
                f32 x, y, w, h;
                CHECK(EdSettingValue("window_combat", wv, sizeof(wv)) && MagWindowParse(wv, &wl) && wl.has[0] && wl.has[1]);
                UiWindowEffective(MAG_WIN_COMBAT, &wl, (f32)rw, (f32)rh, &x, &y, &w, &h);
                CHECK(x < (f32)rw - 370 && y > 30);
                CHECK(step ? wl.has[2] && w > 340 && h > 142 : !wl.has[2] && wl.v[0] < 0); // sag yarida: sag kenardan
            }
            CHECK(EdSetSettingKey("window_combat", NULL));
            Frame(&none);
            Frame(&none);
        }
        { // Enter'siz kayit, geri al, Tab, ipucu, parca renkleri (22 Aralik)
            const uint64_t health = ShId("ui.text_msg", MSG_HUD_HEALTH), fist = ShId("ui.text_msg", MSG_WEAPON_FIST);
            char tv[256];
            ShInput k = none;
            ClickRect(ShFieldRect(ShId("ui.wpart", 0))); // ornekte tik: sagdaki alan secili, hepsi isaretli
            Frame(&none);
            Frame(&none);
            CHECK(shu.focus == health && shf.edit == health && shf.all && !strcmp(shf.text, "CAN %d / %d"));
            k.home = true;
            Frame(&k); // imlec basa
            k = none, k.chars[0] = 'X', k.char_count = 1;
            Frame(&k);
            CHECK(!strcmp(shf.text, "XCAN %d / %d") && shf.dirty && !EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)));
            CHECK(!ShFieldsDue());
            shf_test_ms += 1000; // yazmaya ara: Enter'siz kaydolur
            CHECK(ShFieldsDue());
            Frame(&none);
            CHECK(EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)) && !strcmp(tv, "XCAN %d / %d") && !shf.dirty);
            Frame(&none);
            Frame(&none);
            CHECK(shu.focus == health && !strcmp(shf.text, "XCAN %d / %d"));
            k = none, k.chars[0] = 'Y', k.char_count = 1;
            Frame(&k); // henuz kaydedilmedi
            k = none, k.undo = true;
            Frame(&k); // once kaydeder, sonra geri alir: yalniz son harf gider
            Frame(&none);
            CHECK(EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)) && !strcmp(tv, "XCAN %d / %d") && !strcmp(shf.text, "XCAN %d / %d"));
            Frame(&k);
            Frame(&none);
            CHECK(!EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)) && !strcmp(shf.text, "CAN %d / %d"));
            k = none, k.redo = true;
            Frame(&k);
            Frame(&none);
            CHECK(EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)) && !strcmp(shf.text, "XCAN %d / %d"));
            k = none, k.undo = true;
            Frame(&k);
            Frame(&none);
            // Eksik isaret kaydedilmez, neden yazilir, yazilan silinmez.
            k = none, k.end = true;
            Frame(&k);
            k = none, k.backspace = true;
            Frame(&k);
            shf_test_ms += 1000;
            Frame(&none);
            CHECK(!EdSettingValue("text HUD_HEALTH", tv, sizeof(tv)) && !strcmp(shf.text, "CAN %d / %") && strstr(uiv.status, "aynı sırada"));
            k = none, k.chars[0] = 'd', k.char_count = 1;
            Frame(&k);
            // Tab: siradaki alan; yazilan kaydolur; Shift+Tab geri; gorunmeyen alan kaydirilir.
            k = none, k.tab = true;
            Frame(&k);
            Frame(&none);
            CHECK(shu.focus == ShId("ui.wcolor", 0) && shf.edit == shu.focus && shf.all);
            k = none, k.tab = k.shift = true;
            Frame(&k);
            Frame(&none);
            CHECK(shu.focus == health);
            bool reached = false;
            for (int i = 0; i < 30 && !reached; ++i) { // Tab ile paneldeki her alana: hepsi cizilir (panel kayar)
                k = none, k.tab = true;
                Frame(&k);
                Frame(&none);
                Frame(&none);
                CHECK(shf.edit == shu.focus && shu.focus);
                reached = shu.focus == ShId("ui.wcolor", 28); // son alan: cubuk zemini
            }
            CHECK(reached);
            while (shu.focus != fist) {
                k = none, k.tab = true;
                Frame(&k);
                Frame(&none);
                Frame(&none);
            }
            k = none, k.chars[0] = 'Q', k.char_count = 1; // hepsi secili: yazinca eskisinin yerine
            Frame(&k);
            CHECK(!strcmp(shf.text, "Q") && ui_wpart == MSG_WEAPON_FIST);
            ShRect up = ShFieldRect(ShId("ui.text_msg", MSG_HUD_STAMINA)); // ustteki alana tik: yazilan kaybolmaz
            if (up.w > 0) ClickRect((ShRect){up.x + up.w * 0.6f, up.y, up.w * 0.3f, up.h});
            else k = none, k.tab = true, Frame(&k);
            CHECK(EdSettingValue("text WEAPON_FIST", tv, sizeof(tv)) && !strcmp(tv, "Q"));
            CHECK(EdSetSettingKey("text WEAPON_FIST", NULL));
            k = none, k.escape = true;
            Frame(&k);
            CHECK(shu.focus == 0);
            // Ipucu: etiketin ustunde aciklama, %d'nin ustunde o isaret vurgulu.
            ClickRect(ShFieldRect(ShId("ui.wpart", 0)));
            Frame(&none);
            Frame(&none);
            k = none, k.escape = true;
            Frame(&k);
            ShRect hr = ShFieldRect(health);
            CHECK(hr.w > 0);
            k = none, k.inside = true, k.mx = hr.x + 6, k.my = hr.y + hr.h * 0.5f;
            Frame(&k);
            CHECK(shf.hint_box.w == 0);
            shf_test_ms += 1000;
            Frame(&k);
            CHECK(shf.hint_box.w > 0 && strstr(shf.hint, "şimdiki canı") && strstr(shf.hint, "Oyunda: CAN 88 / 100") && !strchr(shf.hint, 1));
            f32 split = ShFieldSplit(hr, "x"), at = hr.x + split + ShDp(6) + ShFieldWidth("CAN %d / %d", 0, 5);
            k.mx = at;
            Frame(&k);
            CHECK(strstr(shf.hint, "\x01%d : oyuncunun") != NULL);
            k.mx = hr.x + split + ShDp(6) + ShFieldWidth("CAN %d / %d", 0, 11) - 2;
            Frame(&k);
            CHECK(strstr(shf.hint, "\x01%d : en çok can") != NULL && shu.overflow == 0);
            for (int m = 0; m < MSG_COUNT; ++m) { // her yer tutucunun aciklamasi var
                int ph_at, ph_end, n = 0;
                for (int i = 0; UiPlaceholder(mag_message_text[m][0], i, &ph_at, &ph_end); i = ph_end) ++n;
                bool used = ui_text_help[m].where != NULL;
                CHECK(used == (m != MSG_CHOICE_CAPTION && m != MSG_CHOICE_LOCKED));
                if (used) CHECK((n == 0 || ui_text_help[m].args[n - 1]) && (n >= 5 || !ui_text_help[m].args[n]));
            }
            // Parca renkleri ve boy: cizimde gorunur.
            CHECK(EdSetSettingKey("window_combat", "x=40 y=40 size=2 healthbar=11AA22 stamina=AA1122 staminabar=2211AA weapon=AAAA11 barbg=010203 border=F0F1F2"));
            Frame(&none);
            Frame(&none);
            {
                int rw = ui_sizes[uiv.res][0];
                const u32* fp = (const u32*)uiv.frame.memory;
#define PX(x_, y_) (fp[(y_) * rw + (x_)] & 0xFFFFFF)
                CHECK(PX(80, 40 + 90) == 0x11AA22 && PX(40 + 32 + 600, 40 + 90) == 0x010203 && PX(40, 60) == 0xF0F1F2);
                CHECK(PX(80, 40 + 24 + 100 + 8) == 0x2211AA);
#undef PX
            }
            CHECK(!strcmp(mag_window_inks[MAG_INK_BARBG], "barbg") && EdSetSettingKey("window_combat", NULL));
            { // uzun ozel yazi motorun kucuk tamponlarini tasirmaz (kisalir)
                char keep[MAG_TEXT_CUSTOM_BYTES], longest[MAG_TEXT_CUSTOM_BYTES] = "%d";
                memcpy(keep, mag_text_custom[MSG_SLOT], sizeof(keep));
                memset(longest + 2, 'A', sizeof(longest) - 3), longest[sizeof(longest) - 1] = 0;
                strcpy_s(mag_text_custom[MSG_SLOT], MAG_TEXT_CUSTOM_BYTES, longest);
                char head[48];
                (void)snprintf(head, sizeof(head), MagText(MSG_SLOT), 1);
                CHECK(strlen(head) == 47);
                memcpy(mag_text_custom[MSG_SLOT], keep, sizeof(keep));
            }
            Frame(&none);
            Frame(&none);
        }
        { // icindeki yazilar: ornekte tikla, sagda o yazi; satiri kapat
            ShRect part = ShFieldRect(ShId("ui.wpart", 0));
            CHECK(part.w > 0);
            ClickRect(part);
            Frame(&none);
            CHECK(ui_wpart == MSG_HUD_HEALTH && ShFieldRect(ShId("ui.text_msg", MSG_HUD_HEALTH)).w > 0 &&
                  ShFieldRect(ShId("ui.text_msg", MSG_WEAPON_SPEAR)).w > 0);
            CHECK(EdSetSettingKey("text HUD_HEALTH", "HP %d/%d"));
            CHECK(EdSetSettingKey("window_combat", "off=health,weapon"));
            char wv[256];
            MagWindowLook wl;
            CHECK(EdSettingValue("window_combat", wv, sizeof(wv)) && MagWindowParse(wv, &wl) && wl.off == 5);
            CHECK(!MagWindowParse("off=foot", &wl));
            CHECK(EdSetSettingKey("window_combat", NULL) && EdSetSettingKey("text HUD_HEALTH", NULL));
        }
        uiv.engine = -1;
    }
    { // motorun butun pencereleri: her yazi ornekte gorunur ve tiklanir, form tasmaz, ornek onizlemenin kutularini bozmaz
        uiv.gallery = false, uiv.asset = uiv.slot = -1;
        int windows = 0, seen = 0;
        for (int e = 0; e < UI_ENGINE; ++e) {
            const int id = ui_engine[e].window;
            const char* const* names;
            const int kinds = UiSampleKinds(id, &names);
            ++windows;
            for (int kind = 0; kind < (kinds ? kinds : 1); ++kind) {
                int msgs[UI_WTEXTS];
                const char* labels[UI_WTEXTS];
                uiv.engine = e, ui_wpart = -1, ui_sample_kind[id] = kind, shu.focus = 0;
                Frame(&none);
                if (shu.overflow || ui_wdrawn.id != id)
                    fprintf(stderr, "pencere %s hal %d: tasma %d, cizilen %d\n", mag_window_names[id], kind, shu.overflow, ui_wdrawn.id);
                CHECK(shu.overflow == 0 && ui_wdrawn.id == id && ui_wdrawn.w > 8 && ui_wdrawn.h > 8);
                for (int k = 0, n = UiWindowTexts(id, msgs, labels); k < n; ++k) {
                    ui_wpart = msgs[k];
                    Frame(&none);
                    bool found = false;
                    for (int q = 0; q < ui_wpart_count; ++q) found = found || ui_wparts[q].id == msgs[k];
                    if (!found) fprintf(stderr, "pencere %s yazi %s\n", mag_window_names[id], mag_message_ids[msgs[k]]);
                    const int own = UiKindOfText(id, msgs[k]); // ornek yazinin gorundugu hale gecer
                    CHECK(found && (own < 0 || ui_sample_kind[id] == own));
                    ++seen;
                }
            }
        }
        CHECK(windows == MAG_WINS && seen >= 60);
        // Acikken dunyayi durduran pencerede gizleme dugmesi yok; saklanma yazisinda var.
        ui_wpart = -1, uiv.engine = UiEngineOf(MAG_WIN_MINI);
        Frame(&none);
        CHECK(ShFieldRect(ShId("ui.wshow", 0)).w <= 0 && ShFieldRect(ShId("ui.wkind", 0)).w > 0);
        uiv.engine = UiEngineOf(MAG_WIN_HIDDEN);
        Frame(&none);
        CHECK(ShFieldRect(ShId("ui.wshow", 0)).w > 0 && ShFieldRect(ShId("ui.wsize", 0)).w > 0);
        // Renk ve boy ayardan cizime gelir; boy 1 de yazilir (kacis yazisi kendiliginden 2 kat).
        CHECK(EdSetSettingKey("window_hidden", "x=100 y=100 w=300 h=40 color=112233 border=445566"));
        Frame(&none);
        CHECK((((const u32*)uiv.frame.memory)[110 * ui_sizes[uiv.res][0] + 104] & 0xFFFFFF) == 0x112233);
        MagWindowLook wl;
        char wv[256];
        UiWindowLookOf(MAG_WIN_CHASE, &wl);
        wl.size = 1;
        CHECK(UiWindowWrite(MAG_WIN_CHASE, &wl) && EdSettingValue("window_chase", wv, sizeof(wv)) && strstr(wv, "size=1"));
        CHECK(EdSetSettingKey("window_hidden", NULL) && EdSetSettingKey("window_chase", NULL));
        // Onizlemede motorun yazisina sag tik: penceresi acilir, o yazi secilir.
        int keep_w = sh_pv.frame.width, keep_h = sh_pv.frame.height;
        ShRect keep_screen = sh_pv_screen, keep_seen = sh_pv_seen;
        sh_pv.frame.width = 960, sh_pv.frame.height = 540;
        sh_pv_screen = sh_pv_seen = (ShRect){1000, 100, 480, 270};
        mag_ui_hit_count = 0;
        MagUiHitAdd(2, MAG_WIN_INVENTORY, -1, -1, 0, 0, 960, 540);
        MagUiHitAdd(4, MSG_INV_EMPTY, MAG_WIN_INVENTORY, 0, 100, 100, 200, 20);
        ShInput in = none;
        in.inside = true, in.mx = 1000 + 150 * 0.5f, in.my = 100 + 110 * 0.5f, in.rpressed = true;
        ShBegin(&target, &in, 1.0f);
        UiPreviewPick();
        ShEnd();
        CHECK(uiv.engine == UiEngineOf(MAG_WIN_INVENTORY) && ui_wpart == MSG_INV_EMPTY);
        mag_ui_hit_count = 0;
        sh_pv.frame.width = keep_w, sh_pv.frame.height = keep_h, sh_pv_screen = keep_screen, sh_pv_seen = keep_seen;
        Frame(&none);
        CHECK(ui_sample_kind[MAG_WIN_INVENTORY] == 1); // bos canta gosterilir
        ui_wpart = -1, uiv.engine = -1;
    }
    { // gorevler ekrani: listenin bosken yazani, satir kalibi, renkler ve motorun sozcukleri panelden; dosyada kalir
        if (EdFindAsset("@ui.quests") < 0) CHECK(EdReadyScreenAdd("quests", NULL) >= 0);
        const int quests = EdFindAsset("@ui.quests");
        const float keep_height = (float)target.height;
        free(target.memory);
        target.height = 1600, target.memory = calloc(1400 * 1600, 4); // form kaydirmadan butun gorunsun
        CHECK(quests >= 0 && target.memory);
        UiOpenAsset(quests, &sh.selected_asset);
        Frame(&none);
        CHECK(uiv.asset == quests && ed_ui.def.back); // hazir ekran P ile kapanir
        int list = -1, text = -1;
        for (int k = 0; k < ed_ui.def.count; ++k)
            if (ed_ui.def.item[k].kind == SC_LIST) list = k;
            else if (ed_ui.def.item[k].kind == SC_TEXT && strstr(ed_ui.def.item[k].text, "{QUEST.")) text = k;
        CHECK(list >= 0 && text >= 0);
        uiv.sel = list;
        Frame(&none);
        Frame(&none);
        static const char* fields[] = {"ui.source", "ui.row", "ui.rowadd", "ui.empty", "ui.rows", "ui.talign", "ui.size", "ui.ifont", "ui.color", "ui.fill", "ui.showfocus", "ui.showempty"};
        for (int k = 0; k < (int)(sizeof(fields) / sizeof(fields[0])); ++k) {
            if (Row(fields[k], 0).w <= 0) fprintf(stderr, "alan yok: %s\n", fields[k]);
            CHECK(Row(fields[k], 0).w > 0);
        }
        CHECK(ShFieldRect(ShId("ui.icolor", 20)).w > 0 && ShFieldRect(ShId("ui.text_msg", MSG_QUEST_ACTIVE)).w > 0 && shu.overflow == 0);
        const size_t bytes = (size_t)uiv.frame.width * (size_t)uiv.frame.height * 4;
        u32* before = (u32*)malloc(bytes);
        CHECK(before != NULL);
        memcpy(before, uiv.frame.memory, bytes);
        ClickRect(ShFieldRect(ShId("ui.showempty", 0)));
        Frame(&none);
        CHECK(ui_show_empty && memcmp(before, uiv.frame.memory, bytes)); // tuval bos halini gosterir
        memcpy(before, uiv.frame.memory, bytes);
        ShRect er = ShFieldRect(ShId("ui.empty", 0)); // yazi yazilirken kendiliginden kaydolur
        ClickRect((ShRect){er.x + er.w * 0.7f, er.y, 20, er.h});
        ShInput in = none;
        const char* typed = "Defter bos";
        for (int k = 0; typed[k]; ++k) in.chars[in.char_count++] = (u32)(unsigned char)typed[k];
        Frame(&in);
        shf_test_ms += 1000;
        Frame(&none);
        Frame(&none);
        CHECK(strstr(ed_ui.def.item[list].empty, "Defter bos") && memcmp(before, uiv.frame.memory, bytes));
        in = none, in.enter = true;
        Frame(&in);
        Frame(&none);
        CHECK(EdUiSet(list, "row", "{ROW.title} ({ROW.step})"));
        ClickRect(ShFieldRect(ShId("ui.rowadd", 0)));
        MenuItem(1);
        CHECK(!strcmp(ed_ui.def.item[list].row, "{ROW.title} ({ROW.step}) {ROW.status}"));
        CHECK(EdUiSet(list, "select", "AA5500") && EdUiSet(list, "fill", "102030"));
        Frame(&none);
        wchar_t path[1024];
        static char file[EX_BYTES], table[EX_BYTES];
        CHECK(MagEditorAssetPath("screens/quests.mag", path, 1024) && EdRead(path, file, sizeof(file)));
        CHECK(strstr(file, "back true") && strstr(file, "empty=") && strstr(file, "Defter bos") && strstr(file, "select=AA5500") && strstr(file, "fill=102030"));
        CHECK(EdTextTable(table, sizeof(table)) > 0 && strstr(table, "/empty\t") && strstr(table, "/row\t{ROW.title}")); // ceviri tablosunda
        ClickRect(ShFieldRect(ShId("ui.showempty", 0)));
        CHECK(!ui_show_empty);
        Frame(&none);
        memcpy(before, uiv.frame.memory, bytes);
        ClickRect(ShFieldRect(ShId("ui.showfocus", 0)));
        Frame(&none);
        CHECK(ui_show_focus && memcmp(before, uiv.frame.memory, bytes)); // secili satirin rengi tuvalde
        ClickRect(ShFieldRect(ShId("ui.showfocus", 0)));
        ClickRect(ShFieldRect(ShId("ui.colorreset", 0)));
        CHECK(!ed_ui.def.item[list].select && !ed_ui.def.item[list].fill);
        uiv.sel = text; // yaziya deger ekle: sureyle gorevin adi
        Frame(&none);
        Frame(&none);
        char was[160];
        strcpy_s(was, sizeof(was), ed_ui.def.item[text].text);
        ClickRect(ShFieldRect(ShId("ui.textadd", 0)));
        CHECK(shf.popup != 0 && !strcmp(shf.items[0], "Görevin adı"));
        MenuItem(0);
        CHECK(strlen(ed_ui.def.item[text].text) > strlen(was) && strstr(ed_ui.def.item[text].text + strlen(was), "{QUEST.title}") && shu.overflow == 0);
        uiv.sel = -1; // temanin dugme renkleri
        Frame(&none);
        Frame(&none);
        CHECK(ShFieldRect(ShId("ui.c4", 0)).w > 0 && ShFieldRect(ShId("ui.c6", 0)).w > 0 && shu.overflow == 0);
        CHECK(EdUiTheme("button", "334455") && (ed_ui.def.button & 0xFFFFFF) == 0x334455);
        Frame(&none);
        ClickRect(ShFieldRect(ShId("ui.themereset", 0)));
        CHECK(!ed_ui.def.button && ed_ui.def.back);
        free(before);
        free(target.memory);
        target.height = (int)keep_height, target.memory = calloc(1400 * 900, 4);
        CHECK(target.memory && target.height == 900);
        Frame(&none);
    }
    { // notlar ust cubukta: acik ekranin yerine not eklenir, Tumu'nde gorunur, kendi notu silinir
        UiOpenAsset(screen, &sh.selected_asset);
        Frame(&none);
        Frame(&none);
        ShRect nb = ShFieldRect(ShId("top.notes", 0));
        CHECK(nb.w > 0);
        ClickRect(nb);
        CHECK(shn.open && ShFieldRect(ShId("notes.input", 0)).w > 0);
        char here[64];
        strcpy_s(here, sizeof(here), shn.key);
        ShInput in = none;
        in.inside = true, in.mx = 5, in.my = 300;
        const char* msg = "Basligi buyut";
        for (int k = 0; msg[k]; ++k) in.chars[in.char_count++] = (u32)(unsigned char)msg[k];
        Frame(&in);
        in = none;
        in.inside = true, in.enter = true;
        Frame(&in);
        Frame(&none);
        CHECK(EdNotesCount(here) == 1 && !strncmp(here, "ui:", 3) && strstr(shn.status, "eklendi"));
        ClickRect(ShFieldRect(ShId("notes.tab", 1)));
        CHECK(shn.tab == 1 && ShNotesCount(1) >= 1 && shu.overflow == 0);
        int last = ed_tnote_count - 1;
        ClickRect(ShFieldRect(ShId("notes.del", last)));
        CHECK(EdNotesCount(here) == 0);
        ClickRect(ShFieldRect(ShId("top.notes", 0)));
        CHECK(!shn.open);
    }

    // 3) Ses: odanin ortam sesi.
    swprintf_s(wav, 1300, L"%ls\\ruzgar.wav", folder);
    CHECK(SaveWav(wav) && EdImportSound(wav, "ruzgar") >= 0);
    sh.role = SH_ROLE_SOUND, sh.selected_asset = EdFindAsset("@sound.ruzgar");
    Frame(&none);
    Frame(&none);
    {
        ShRect row = ShFieldRect(ShId("so.row", 0));
        CHECK(row.w > 0 && so.room >= 0);
        RClick(row.x + row.w * 0.6f, row.y + row.h * 0.5f);
        CHECK(shf.popup == ShId("so.cmenu", 0));
        MenuItem(2); // ortam sesi
        char now[96];
        CHECK(EdLvRoom(so.room));
        EdLvRoomText("ambience", now, sizeof(now));
        CHECK(!strcmp(now, "@sound.ruzgar"));
    }

    // 4) Kod: API'de ara.
    sh.role = SH_ROLE_CODE;
    cdv.view = 1; // kod alani (varsayilan kod haritasi, 27.5g)
    Frame(&none);
    Frame(&none);
    {
        ShRect area = ShFieldRect(CdId());
        CHECK(area.w > 100);
        const char* at = strstr(cdv.text, "Room(");
        CHECK(at != NULL);
        cdv.caret = (int)(at - cdv.text) + 2;
        RClick(area.x + area.w * 0.5f, area.y + area.h * 0.3f);
        CHECK(shf.popup == ShId("cd.cmenu", 0));
        cdv.caret = (int)(at - cdv.text) + 2;
        if (sha.id == CdId()) sha.caret = sha.anchor = cdv.caret;
        MenuItem(5);
        CHECK(cdv.tab == 2 && !strcmp(cdv.query, "Room"));
    }
    sh.screen = SH_START;
    Frame(&none);
    free(target.memory);
    SHFileOperationW(&op);
    printf("PASS: %d checks; screen right-click menus: story canvas new node by type, duplicate, status, delete, right-drag pans; UI "
           "canvas add by type at the click, duplicate, align, delete; sound row makes the room ambience; code area searches the API "
           "for the word under the caret; menus fit.\n",
           checks);
    return 0;
}
