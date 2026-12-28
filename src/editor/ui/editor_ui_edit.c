// UI/UX rolu modeli (Asama 25.9): ekran belgesi (MAG_SCREEN 1) klasik calisma alanindan (ex) bagimsiz acilir ve her islem
// dosyaya yazilir (tek Geri al adimi). Ogeler ekle/tasi/boyutla/hizala/cogalt/sil, ozellik (ExScreenSetOn), tema, tasarim
// cozunurlugu. HUD (oyun sirasinda hep gorunen ekran): hazir HUD ve HUD ogeleri, ayar 'hud @ui.x'.
static struct {
    int asset;
    unsigned revision;
    bool ok;
    MagScreenDef def;
} ed_ui = {-1, 0xFFFFFFFFu, false, {0}};
static bool EdUiOpen(int asset) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_UI) return EdFail("Ekran seç.");
    if (ed_ui.asset == asset && ed_ui.revision == ed_revision) return ed_ui.ok || EdFail(ed_ui.def.error);
    static char text[EX_BYTES];
    wchar_t path[1024];
    ed_ui.asset = asset;
    ed_ui.revision = ed_revision;
    ed_ui.ok = MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
               EdScreenParseText(text, &ed_ui.def, ed.project.entries[asset].id);
    if (!ed_ui.ok) return EdFail(ed_ui.def.error[0] ? ed_ui.def.error : "Ekran dosyası okunamadı.");
    return true;
}
static bool EdUiCommit(const MagScreenDef* w) {
    static char text[EX_BYTES];
    wchar_t path[1024];
    ed.error[0] = 0;
    if (!EdScreenWrite(w, text, sizeof(text))) return ed.error[0] ? false : EdFail("Ekran dosyası çok büyük.");
    static MagScreenDef check;
    if (!EdScreenParseText(text, &check, ed.project.entries[ed_ui.asset].id)) return EdFail(check.error);
    if (!MagEditorAssetPath(ed.project.entries[ed_ui.asset].file, path, 1024) || !EdWriteText(path, text)) return EdFail("Ekran dosyası yazılamadı.");
    MagDataSession(mag_data_session); // onizleme calisirken de yeni dosya okunur (bilesen baska ekranda)
    MagScreensReset(); // motorun onbellegi (onizleme) yeniden okur
    ed_ui.def = check;
    ed_ui.revision = ed_revision;
    return true;
}
static bool EdUiBegin(MagScreenDef* w) {
    if (ed_ui.asset < 0 || !EdUiOpen(ed_ui.asset)) return false;
    *w = ed_ui.def;
    return true;
}
static int EdUiAdd(int kind, int parent) {
    static MagScreenDef w;
    if (!EdUiBegin(&w)) return -1;
    if (w.component && parent < 0 && w.count) parent = 0; // bilesende her sey ilk panelin icinde
    if (parent >= 0 && parent < w.count && w.item[parent].use) return EdFail("Bileşenin içine öğe eklemek için bileşeni aç."), -1;
    if (!EdScreenNewItem(&w, kind, parent)) return -1;
    ++w.count;
    return EdUiCommit(&w) ? w.count - 1 : -1;
}
static bool EdUiRenameInHosts(int component, const char* from, const char* to); // editor_ui_tree.c
static bool EdUiSet(int i, const char* key, const char* value) {
    static MagScreenDef w;
    if (!EdUiBegin(&w)) return false;
    char from[32] = "";
    if (w.component && i >= 0 && i < w.count && !strcmp(key, "name")) strcpy_s(from, sizeof(from), w.item[i].name);
    return ExScreenSetOn(&w, i, key, value) && EdUiCommit(&w) &&
           (!from[0] || !strcmp(from, value) || EdUiRenameInHosts(ed_ui.asset, from, value));
}
static bool EdUiBox(int i, int x, int y, int width, int height) {
    static MagScreenDef w;
    if (!EdUiBegin(&w) || i < 0 || i >= w.count) return false;
    w.item[i].x = (f32)(x / 4 * 4), w.item[i].y = (f32)(y / 4 * 4);
    if (w.item[i].use) { // bilesenin boyu ve icindekilerin yeri kendisinde
        if (i != w.use[w.item[i].use - 1].first || (f32)width != w.item[i].w || (f32)height != w.item[i].h)
            return EdFail("Bileşenin içindeki yer ve boy bileşenin kendisinde değişir: Bileşeni aç.");
        return EdUiCommit(&w);
    }
    w.item[i].w = (f32)((width < 8 ? 8 : width) / 4 * 4), w.item[i].h = (f32)((height < 8 ? 8 : height) / 4 * 4);
    return EdUiCommit(&w);
}
// Hizala: 0 sol, 1 yatay orta, 2 sag, 3 ust, 4 dikey orta, 5 alt (ebeveyne ya da ekrana gore; ankrajla).
static bool EdUiAlign(int i, int mode) {
    static MagScreenDef w;
    if (!EdUiBegin(&w) || i < 0 || i >= w.count || mode < 0 || mode > 5) return false;
    MagScreenItem* it = &w.item[i];
    int col = it->anchor % 3, row = it->anchor / 3;
    if (mode < 3) col = mode, it->x = 0;
    else row = mode - 3, it->y = 0;
    it->anchor = row * 3 + col;
    return EdUiCommit(&w);
}
static bool EdUiTheme(const char* key, const char* value) {
    static MagScreenDef w;
    if (!EdUiBegin(&w)) return false;
    u32 c = 0;
    if (!strcmp(key, "modal")) w.modal = !strcmp(value, "true");
    else if (!strcmp(key, "back")) w.back = !strcmp(value, "true");
    else if (!strcmp(key, "font")) {
        if (value[0] && value[0] != '@' && strcmp(value, "pixel")) return EdFail("Yazı tipi @font.ad ya da pixel.");
        strcpy_s(w.font, sizeof(w.font), value);
    } else if (!strcmp(key, "design")) {
        int dw = 0, dh = 0;
        if (sscanf_s(value, "%d %d", &dw, &dh) != 2 || dw < 320 || dh < 240 || dw > 3840 || dh > 2160) return EdFail("Tasarım ölçüsü 320x240 .. 3840x2160.");
        w.design_w = dw, w.design_h = dh;
    } else if (!strcmp(key, "backdrop")) { // arkada oynayan ara sahne; bos: yok
        if (value[0] && value[0] != '@') return EdFail("Arka sahne @cinema.ad.");
        strcpy_s(w.backdrop, sizeof(w.backdrop), value);
    } else if (!strcmp(key, "enter")) { // acilirken: "fade 300", "rise 300"; bos: yok
        char kind[8] = "";
        int ms = 0;
        if (value[0] && (sscanf_s(value, "%7s %d", kind, (unsigned)sizeof(kind), &ms) != 2 || ms < 50 || ms > 3000 ||
                         (strcmp(kind, "fade") && strcmp(kind, "rise"))))
            return EdFail("Açılış: fade ya da rise, 50..3000 ms.");
        w.enter = !kind[0] ? 0 : kind[0] == 'f' ? 1 : 2, w.enter_ms = ms;
    } else if (!strcmp(key, "button") || !strcmp(key, "border") || !strcmp(key, "select")) { // boş: motorun rengi
        u32* own = key[0] == 's' ? &w.select : key[1] == 'u' ? &w.button : &w.border;
        if (value[0] && !MagScreenHex(value, &c)) return EdFail("Renk RRGGBB.");
        *own = value[0] ? c | 0x1000000 : 0;
    } else if (!MagScreenHex(value, &c))
        return EdFail("Renk RRGGBB.");
    else if (!strcmp(key, "panel")) w.panel = c;
    else if (!strcmp(key, "accent")) w.accent = c;
    else if (!strcmp(key, "text")) w.text = c;
    else if (!strcmp(key, "dim")) w.dim = c;
    else return EdFail("Tema: panel, accent, text, dim, button, border, select, font, modal, back, design.");
    return EdUiCommit(&w);
}
// --- HUD -------------------------------------------------------------------------------------------------------------
// Ekranin HUD olup olmadigi (ayar dosyasindaki hud).
static bool EdUiIsHud(int asset) {
    char value[96];
    return asset >= 0 && EdSettingValue("hud", value, sizeof(value)) && !strcmp(value + 1, ed.project.entries[asset].id);
}
static bool EdUiSetHud(int asset) {
    char ref[80];
    if (asset >= 0) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    return EdSetSettingKey("hud", asset >= 0 ? ref : NULL);
}
// Hazir HUD ogeleri: can cubugu, esya sayaci, deger metni, mini harita, simge, ipucu metni.
enum { ED_HUD_HEALTH, ED_HUD_ITEM, ED_HUD_VALUE, ED_HUD_MAP, ED_HUD_ICON, ED_HUD_HINT, ED_HUD_DOTS, ED_HUD_STAMINA, ED_HUD_BOSS, ED_HUD_ABILITY, ED_HUD_CARD, ED_HUD_KINDS };
static const char* ed_hud_labels[ED_HUD_KINDS] = {"Can çubuğu", "Eşya sayacı", "Oyun değeri", "Mini harita", "Simge", "İpucu metni",
                                                  "Can simgeleri", "Dayanıklılık çubuğu", "Boss can çubuğu", "Yetenek (saat gibi dolar)", "Karakter kartı (statlar)"};
// Karakter karti: projenin statlari satir satir. Deger oyunun basindakinden farkliysa eskisi ustu cizili, yenisi yaninda.
static int EdUiStatCard(void) {
    static MagScreenDef w;
    enum { ROWS = 12, STEP = 32 };
    const int n = ed.project.stat_count < ROWS ? ed.project.stat_count : ROWS;
    if (!n) return EdFail("Projede stat yok: Seviye rolü > Veritabanı > Statlar."), -1;
    if (!EdUiBegin(&w)) return -1;
    if (w.component) return EdFail("Kartı bir ekrana ekle; sonra seçip Bileşen yap."), -1;
    const int panel = w.count;
    if (!EdScreenNewItem(&w, SC_PANEL, -1)) return -1;
    ++w.count;
    w.item[panel].w = 440, w.item[panel].h = (f32)(72 + n * STEP);
    for (int k = -1; k < n; ++k)
        for (int part = 0; part < (k < 0 ? 1 : 4); ++part) { // ad, ayni deger, eski deger, yeni deger
            const int at = w.count;
            if (!EdScreenNewItem(&w, SC_TEXT, panel)) return -1;
            ++w.count;
            MagScreenItem* it = &w.item[at];
            const char* stat = k < 0 ? "" : ed.project.stats[k].name;
            it->x = part == 0 ? 24.0f : part == 3 ? 336.0f : 244.0f, it->y = k < 0 ? 16.0f : (f32)(60 + k * STEP);
            it->w = part == 0 ? (k < 0 ? 392.0f : 212.0f) : 84.0f, it->h = k < 0 ? 32.0f : 28.0f;
            it->align = part ? 2 : 0, it->size = k < 0 ? 2 : 1;
            if (k < 0) strcpy_s(it->text, sizeof(it->text), "Karakter");
            else if (!part) {
                strcpy_s(it->text, sizeof(it->text), stat);
                for (char* c = it->text; *c; ++c) *c = *c == '_' ? ' ' : *c;
                if (it->text[0] >= 'a' && it->text[0] <= 'z') it->text[0] = it->text[0] == 'i' ? 'I' : (char)(it->text[0] - 32);
            }
            else snprintf(it->text, sizeof(it->text), part == 2 ? "{STAT.%s.start}" : "{STAT.%s}", stat);
            if (part) snprintf(it->show, sizeof(it->show), part == 1 ? "!STAT.%s.grown" : "STAT.%s.grown", stat);
            if (part == 2) it->look = 2, it->color = 0x1000000 | (w.dim & 0xFFFFFF);
            if (part == 3) it->color = 0x1000000 | (w.accent & 0xFFFFFF);
        }
    return EdUiCommit(&w) ? panel : -1;
}
static int EdUiHudAdd(int kind) {
    static const int types[ED_HUD_KINDS] = {SC_GAUGE, SC_TEXT, SC_TEXT, SC_MAP, SC_IMAGE, SC_TEXT, SC_GAUGE, SC_GAUGE, SC_GAUGE, SC_GAUGE, SC_PANEL};
    if (kind < 0 || kind >= ED_HUD_KINDS) return EdFail("HUD öğesi seç."), -1;
    if (kind == ED_HUD_CARD) return EdUiStatCard();
    if (kind == ED_HUD_ABILITY && !ed.project.ability_count)
        return EdFail("Projede yetenek yok: Seviye rolü > Veritabanı > Yetenekler."), -1;
    int i = EdUiAdd(types[kind], -1);
    if (i < 0) return -1;
    static MagScreenDef w;
    if (!EdUiBegin(&w)) return -1;
    MagScreenItem* it = &w.item[i];
    char text[160] = "";
    int item = -1, flag = ed.project.flag_count ? 0 : -1;
    for (int a = 0; a < ed.project.count && item < 0; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ITEM) item = a;
    it->anchor = 0, it->x = 16, it->y = 16 + (f32)(i % 8) * 40;
    switch (kind) {
    case ED_HUD_HEALTH:
        strcpy_s(it->bind, sizeof(it->bind), "HEALTH"), strcpy_s(it->text, sizeof(it->text), "Can"), it->w = 260, it->h = 28;
        break;
    case ED_HUD_ITEM:
        if (item >= 0) snprintf(text, sizeof(text), "%s: {ITEM.%s}", ed.project.entries[item].id + 5, ed.project.entries[item].id);
        strcpy_s(it->text, sizeof(it->text), item >= 0 ? text : "Eşya: (projede eşya yok)"), it->w = 260;
        break;
    case ED_HUD_VALUE:
        if (flag >= 0) snprintf(text, sizeof(text), "%s: {GAME.%s}", ed.project.flags[0], ed.project.flags[0]);
        strcpy_s(it->text, sizeof(it->text), flag >= 0 ? text : "Değer: {GAME.ad}"), it->w = 260;
        break;
    case ED_HUD_MAP: it->anchor = 2, it->x = -16, it->w = 260, it->h = 160; break;
    case ED_HUD_ICON: it->w = it->h = 48; break;
    case ED_HUD_HINT:
        it->anchor = 7, it->y = -16, it->w = 640, it->align = 1;
        strcpy_s(it->text, sizeof(it->text), "E ile kullan");
        break;
    case ED_HUD_DOTS:
        strcpy_s(it->bind, sizeof(it->bind), "HEALTH.percent"), it->text[0] = 0;
        it->look = SG_DOTS, it->notches = 5, it->w = 180, it->h = 28, it->pulse = 25, it->fill = 0x1C04048;
        break;
    case ED_HUD_STAMINA:
        strcpy_s(it->bind, sizeof(it->bind), "STAMINA.percent"), it->text[0] = 0;
        it->look = SG_FULL, it->w = 200, it->h = 10, it->fill = 0x17FA35A;
        break;
    case ED_HUD_BOSS: // yalniz boss dovusunde gorunur
        strcpy_s(it->bind, sizeof(it->bind), "BOSS.percent"), strcpy_s(it->show, sizeof(it->show), "BOSS");
        strcpy_s(it->text, sizeof(it->text), "{BOSS.name}");
        it->anchor = 7, it->x = 0, it->y = -72, it->w = 640, it->h = 26, it->align = 1;
        it->look = SG_FULL, it->fill = 0x1A03048, it->ghost = 0x1F0E0A0;
        break;
    case ED_HUD_ABILITY:
        snprintf(it->bind, sizeof(it->bind), "ABILITY.%s", ed.project.abilities[0].name), it->text[0] = 0;
        it->look = SG_CLOCK, it->w = it->h = 52;
        break;
    }
    return EdUiCommit(&w) ? i : -1;
}
// Hazir HUD: ui.hud (modal degil, girdi almaz) can cubugu ve ipucuyla; ayar dosyasina hud.
static const char ed_ready_hud_body[] =
    "MAG_SCREEN 1\n# HUD (Aşama 25.9): oyun sırasında hep görünür, girdi almaz. UI/UX rolünde düzenlenir.\ndesign 1280 720\nmodal false\n"
    "theme panel=20272F accent=BFA77A text=EBE9E3 dim=78818B\n"
    "gauge health 16 16 260 28 anchor=top-left text=\"Can\" bind=HEALTH\n"
    "text hint 0 -16 640 32 anchor=bottom align=center text=\"E ile kullan\"\n";
static int EdUiReadyHud(void) {
    int a = EdFindAsset("@ui.hud");
    if (a < 0) {
        a = EdRegisterContent(MAG_CONTENT_UI, "ui.hud", "screens/hud.mag", ed_ready_hud_body, NULL);
        if (a < 0) return -1;
    }
    return EdUiSetHud(a) ? EdFindAsset("@ui.hud") : -1;
}
// Hazir sablonun metni (ekrani olusturmadan gostermek icin): ad "hud" ya da ed_ready_screens'teki ad. Donus: tamam.
static bool EdReadyScreenText(const char* name, char* out, size_t cap) {
    if (!strcmp(name, "hud")) return strcpy_s(out, cap, ed_ready_hud_body) == 0;
    for (int i = 0; i < ED_EXTRA_SCREENS; ++i)
        if (!strcmp(ed_extra_screens[i].name, name)) return snprintf(out, cap, ed_extra_screens[i].body, "true") > 0;
    for (int i = 0; i < ED_READY_SCREENS; ++i)
        if (!strcmp(ed_ready_screens[i].name, name)) return snprintf(out, cap, ed_ready_screens[i].body, strcmp(name, "main_menu") ? "true" : "false") > 0;
    return false;
}
// Tek hazir ekran projeye (varsa dokunulmaz); setting doluysa ayar dosyasina o anahtarla baglanir (menu/pause/map/hud).
static int EdReadyScreenAdd(const char* name, const char* setting) {
    char ref[80], id[64], file[96];
    static char body[4096];
    snprintf(ref, sizeof(ref), "@ui.%s", name);
    int a = EdFindAsset(ref);
    if (a < 0) {
        if (!EdReadyScreenText(name, body, sizeof(body))) return EdFail("Hazır ekran yok."), -1;
        EdReadyTitle(body, sizeof(body));
        snprintf(id, sizeof(id), "ui.%s", name);
        snprintf(file, sizeof(file), "screens/%s.mag", name);
        a = EdRegisterContent(MAG_CONTENT_UI, id, file, body, NULL);
        if (a < 0) return -1;
        // Dugmelerinin actigi hazir ekranlar da gelir; yoksa dugme bosa giderdi.
        char next[8][40];
        int n = 0;
        for (const char* p = strstr(body, "open:@ui."); p && n < 8; p = strstr(p + 1, "open:@ui.")) {
            const size_t len = strcspn(p + 9, " \r\n");
            if (len < sizeof(next[0])) memcpy(next[n], p + 9, len), next[n++][len] = 0;
        }
        for (int i = 0; i < n; ++i) {
            char other[80];
            snprintf(other, sizeof(other), "@ui.%s", next[i]);
            if (EdFindAsset(other) < 0 && EdReadyScreenAdd(next[i], NULL) < 0) return -1; // body burada degisir (static)
        }
    }
    if (setting && !EdSetSettingKey(setting, ref)) return -1;
    return EdFindAsset(ref);
}
