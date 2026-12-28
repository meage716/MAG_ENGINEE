// Yapay zeka icin paket penceresi (Eksikler 15, 28.8): bulgu, hata kaydi, sorun, nesne, varlik ya da oyundaki an icin
// editor_export.c'nin topladigi metni gosterir; soru yazilir, istenmeyen parca kapatilir, "Kopyala ve kaydet" panoya ve
// build/ai/ klasorune yazar. Motor hicbir yere bir sey gondermez. shell.c icinden, shell_bar.c'den sonra.
static struct {
    f32 scroll;
    int lines;
    bool built;
} shx;
static void ShExportWindow(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    ShRect r = ShPanelBox(w, h, ShDp(720), ShDp(760), "Yapay zekâ için paket");
    if (r.w <= 0) {
        ed_export.open = false;
        return;
    }
    if (!shx.built) { // bulguda once an oynatilir; surerken bekler
        if (ed_export.wait && sh_pv.bot) {
            ShTextWrap(SH_FONT_BODY, (ShRect){r.x, r.y, r.w, ShDp(44)}, 13, t->dim, sh_pv.status[0] ? sh_pv.status : "Bulgunun anı oynatılıyor…", 2);
            sh_live = sh_live > 1 ? sh_live : 1;
            return;
        }
        ed_export.wait = false;
        shx.built = EdExportBuild();
        shx.scroll = 0, shx.lines = 1;
        for (size_t i = 0; i < ed_export.size; ++i) shx.lines += ed_export.text[i] == '\n';
        if (!shx.built) {
            ShTextWrap(SH_FONT_BODY, r, 13, t->danger, ed.error, 3);
            return;
        }
    }
    ShPvLine((ShRect){r.x, r.y, r.w, ShDp(22)}, 13, t->text, ed_export.title);
    ShPvLine((ShRect){r.x, r.y + ShDp(22), r.w, ShDp(20)}, 12, t->dim, "Motor bunu hiçbir yere göndermez: kopyalar, sen istediğin yapay zekâya yapıştırırsın.");
    f32 y = r.y + ShDp(48);
    // Soru.
    const uint64_t ask = ShId("exp.ask", 0);
    static char question[1000];
    if (shu.focus != ask && strcmp(question, ed_export.question)) strcpy_s(question, sizeof(question), ed_export.question);
    const ShRect area = {r.x, y, r.w, ShDp(58)};
    ShFieldSeen(ask, area);
    ShAreaLeave(ask, area);
    (void)ShTextArea(ask, area, question, sizeof(question), 13, SH_AREA_MULTILINE, "Ne soracaksın? (isteğe bağlı) Örnek: Bot neden bu kapıda takılıyor?");
    {
        const char* now = shu.focus == ask ? sha.text : question;
        if (strcmp(now, ed_export.question)) strncpy_s(ed_export.question, sizeof(ed_export.question), now, _TRUNCATE), shx.built = false;
    }
    y += area.h + ShDp(8);
    // Parcalar.
    f32 x = r.x;
    for (int i = 0; i < ED_EXP_COUNT; ++i) {
        const bool moment = ed_export.kind == ED_EX_FINDING || ed_export.kind == ED_EX_MOMENT;
        if (i <= ED_EXP_EVENTS && !moment) continue; // oyunun hali yalniz bulgu ve anda
        const ShRect b = {x, y, ShTextWidth(SH_FONT_BODY, ed_export_parts[i], 13) + ShDp(22), ShDp(26)};
        if (b.x + b.w > r.x + r.w) break;
        ShFieldSeen(ShId("exp.part", i), b);
        if (LoRowButton(ShId("exp.part", i), b, ed_export_parts[i], !ed_export.off[i])) ed_export.off[i] = !ed_export.off[i], shx.built = false;
        x += b.w + ShDp(6);
    }
    y += ShDp(34);
    // Metin: gonderilecek ne varsa burada.
    const ShRect box = {r.x, y, r.w, r.y + r.h - ShDp(38) - y};
    ShFillRound(box, 5, t->bg);
    const ShRect list = ShInset(box, 6);
    const f32 row = ShDp(18);
    if (ShHover(box) && shu.in.wheel) shx.scroll -= shu.in.wheel * ShDp(90), shu.in.wheel = 0;
    const f32 most = row * (f32)shx.lines - list.h;
    if (shx.scroll > most) shx.scroll = most;
    if (shx.scroll < 0) shx.scroll = 0;
    const char* p = ed_export.text;
    for (int i = 0; p && *p; ++i) {
        const char* end = strchr(p, '\n');
        const f32 ly = list.y + row * (f32)i - shx.scroll;
        if (ly + row > list.y + list.h) break;
        if (ly >= list.y - 0.5f) {
            char line[260];
            size_t n = end ? (size_t)(end - p) : strlen(p);
            if (n > 250)
                for (n = 250; n && ((unsigned char)p[n] & 0xC0) == 0x80;) --n;
            memcpy(line, p, n), line[n] = 0;
            for (char* c = line; *c; ++c)
                if (*c == '\t') *c = ' ';
            ShPvLine((ShRect){list.x, ly, list.w, row}, 12, p[0] == '#' ? t->accent : t->text, line);
        }
        p = end ? end + 1 : NULL;
    }
    // Alt cubuk.
    char info[320];
    if (ed_export.saved[0]) snprintf(info, sizeof(info), "Panoda ve %s", ed_export.saved);
    else snprintf(info, sizeof(info), "%.1f KB%s", (double)ed_export.size / 1024.0, ed_export.cut ? " · çok uzundu, sonu kesildi: bir parçayı kapat" : "");
    const f32 bh = ShDp(30), by = r.y + r.h - bh, cw = ShDp(180), fw = ShDp(130);
    ShPvLine((ShRect){r.x, by, r.w - cw - fw - ShDp(16), bh}, 12, ed_export.saved[0] ? 0x6CC28A : t->dim, info);
    const ShRect folder = {r.x + r.w - cw - fw - ShDp(8), by, fw, bh}, copy = {r.x + r.w - cw, by, cw, bh};
    ShFieldSeen(ShId("exp.folder", 0), folder), ShFieldSeen(ShId("exp.copy", 0), copy);
    if (ed_export.saved[0] && LoRowButton(ShId("exp.folder", 0), folder, "Klasörü aç", false)) {
        wchar_t path[1100];
        if (EdBotsPath(L"build\\ai", path) && !ed_open_dry) ShellExecuteW(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL);
    }
    if (ShButton(ShId("exp.copy", 0), copy, "Kopyala ve kaydet", SH_BUTTON_PRIMARY)) {
        if (!shx.built) shx.built = EdExportBuild();
        if (EdExportSave()) {
            if (sh_clip_set) sh_clip_set(ed_export.text);
            ShToast("Paket panoda: yapay zekâya yapıştır.");
        } else
            ShNewsAdd(ed.error, true, true);
    }
}
static void ShExportFrame(void) { // ekranlar ed_export.open der; pencere burada acilir
    if (!ed_export.open || shw.open == SHW_EXPORT) return;
    shx.built = false;
    ShPanelOpen(SHW_EXPORT);
}
