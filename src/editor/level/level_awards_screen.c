// Veritabani -> Basarimlar (Eksikler 19): solda liste, sagda secilinin basligi, aciklamasi, kosulu ve resmi. Kosul kodsuz
// satirlarla yazilir (AnCond); tutunca oyun basarimi kendisi verir. Model: editor_awards.c.

static struct {
    int sel;
    f32 list_scroll, list_content, form_scroll, form_content;
} aw;
static int aw_goto_asset = -1; // UI rolunde acilacak ekran (shell.c)
static bool AwNewDone(const char* id, const char* text) {
    (void)id;
    const int i = EdAwardAdd(text);
    if (i >= 0) aw.sel = i, aw.form_scroll = 0;
    LdbStatus(i >= 0, "Başarım eklendi: sağda ne olunca kazanılacağını seç.");
    return i >= 0;
}
static void AwDelete(int i) {
    LdbStatus(EdStatDelete(ED_ST_AWARD, i), "Başarım silindi.");
}
static void AwList(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    ShRect add = {area.x, area.y + area.h - ShDp(28), area.w, ShDp(28)};
    ShFieldSeen(ShId("aw.add", 0), add);
    if (LoRowButton(ShId("aw.add", 0), add, "+ Yeni başarım", false))
        ShAskWord("Yeni başarım", "Oyuncunun göreceği ad. Örnek: İlk adım.", "", AwNewDone);
    area.h -= ShDp(34);
    if (ShHover(area) && shu.in.wheel) aw.list_scroll -= shu.in.wheel * ShDp(60);
    aw.list_scroll = Clamp(aw.list_scroll, 0, fmaxf(0, aw.list_content - area.h));
    f32 y = area.y - aw.list_scroll;
    static int menu_award = -1;
    for (int i = 0; i < ed.project.award_count; ++i, y += ShDp(46)) {
        const MagAwardDef* d = &ed.project.awards[i];
        ShRect row = {area.x, y, area.w, ShDp(44)};
        if (row.y < area.y - 1 || row.y + row.h > area.y + area.h + 1) continue;
        ShFieldSeen(ShId("aw.row", i), row);
        if (ShHover(row)) ShFillRound(row, 4, t->hover);
        if (aw.sel == i) ShFillRound(row, 4, t->accent_soft);
        ShTextFit(SH_FONT_BOLD, (ShRect){row.x + ShDp(8), row.y + ShDp(3), row.w - ShDp(16), ShDp(20)}, 13, t->text, d->title, SH_ALIGN_LEFT);
        char cond[200] = "Yalnız kod ya da olay sayfası verir";
        if (d->cond[0]) ShCondText(d->cond, cond, sizeof(cond));
        ShPvLine((ShRect){row.x + ShDp(8), row.y + ShDp(23), row.w - ShDp(16), ShDp(18)}, 12, d->cond[0] ? t->dim : 0xE5C07B, cond);
        if (ShClick(ShId("aw.row", i), row)) aw.sel = i, aw.form_scroll = 0;
        if (ShHover(row) && shu.in.rpressed) {
            static const char* const menu[] = {"Yukarı taşı", "Aşağı taşı", "-", "Sil\tDelete"};
            menu_award = aw.sel = i;
            ShFieldMenuOpen(ShId("aw.menu", 0), shu.in.mx, shu.in.my, menu, 4);
            shu.in.rpressed = false;
        }
    }
    aw.list_content = y + aw.list_scroll - area.y;
    int picked = -1;
    if (ShFieldMenuPicked(ShId("aw.menu", 0), &picked) && menu_award >= 0 && menu_award < ed.project.award_count) {
        if (picked < 2) {
            const int step = picked ? 1 : -1;
            const bool ok = EdAwardMove(menu_award, step);
            if (ok) aw.sel = menu_award + step;
            LdbStatus(ok, "Sırası değişti.");
        } else if (picked == 3)
            AwDelete(menu_award);
    }
    if (ShHover(r) && !shu.focus && shu.in.del && aw.sel >= 0 && aw.sel < ed.project.award_count) shu.in.del = false, AwDelete(aw.sel);
}
static void AwForm(ShRect r) {
    ShFillRound(r, 6, shu.theme.panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) aw.form_scroll -= shu.in.wheel * ShDp(60);
    aw.form_scroll = Clamp(aw.form_scroll, 0, fmaxf(0, aw.form_content - area.h));
    AnRows L = {area, area.y, ShDp(26), aw.form_scroll};
    if (aw.sel < 0 || aw.sel >= ed.project.award_count) {
        AnHead(&L, "BAŞARIMLAR");
        AnInfo(&L, "Oyuncunun bir kez kazandığı ödül: adı ekranın üstünde çıkar, yeni oyunda da kalır.");
        AnInfo(&L, "Soldan yeni bir tane ekle, sonra ne olunca kazanılacağını seç. Kod gerekmez.");
        return;
    }
    MagAwardDef d = ed.project.awards[aw.sel];
    const int i = aw.sel;
    bool changed = false;
    AnHead(&L, "BAŞARIM");
    changed |= AnTxt(&L, "aw.title", i, "Adı", d.title, sizeof(d.title));
    AnHint(&L, "Oyuncunun göreceği ad. Kazanınca ekranın üstünde çıkar.");
    changed |= AnTxt(&L, "aw.about", i, "Açıklaması", d.about, sizeof(d.about));
    AnHint(&L, "Başarımlar ekranındaki listede yazar. Örnek: Evden ilk kez çık.");
    AnHead(&L, "NE OLUNCA KAZANILIR");
    changed |= AnCond(&L, "aw.cond", i, "Şu olunca", d.cond, sizeof(d.cond));
    if (!d.cond[0]) {
        char m[120];
        snprintf(m, sizeof(m), "Koşul yok: yalnız kod verir (Award(\"%s\")).", d.name);
        AnInfo(&L, m);
    }
    AnHead(&L, "GÖRÜNÜŞ");
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    const int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, SH_POPUP_ITEMS);
    int picked = -1;
    if (AnPick(&L, "aw.image", i, "Resmi", d.image[0] ? d.image : "(yok)", items, n, &picked) && picked >= 0)
        strcpy_s(d.image, sizeof(d.image), picked ? items[picked] : ""), changed = true;
    changed |= AnTog(&L, "aw.hidden", i, "Kazanılana kadar gizli", &d.hidden);
    AnHint(&L, "Listede \"Gizli başarım\" diye görünür: adı oyunun sonunu söylemesin.");
    if (changed) {
        LdbStatus(EdAwardWrite(&d), "Yazıldı.");
        return;
    }
    if (AnBtn(&L, "aw.try", 0, "▶ Bildirimini önizlemede göster", false)) {
        const bool live = mag_started && sh_pv.running && i < mag_project.award_count;
        if (live) mag_awards.earned[i] = 0, mag_awards.waiting = 0, mag_awards.shown_us = 0, MagAwardGive(i);
        LdbStatus(live || EdFail("Önce önizlemeyi çalıştır."), "Bildirim önizlemede çıktı.");
    }
    AnHint(&L, "Bildirimin yeri, rengi ve yazı tipi: UI/UX rolü, Motorun ekranları, Başarım bildirimi.");
    const int screen = EdFindAsset("@ui.awards");
    if (AnBtn(&L, "aw.screen", 0, screen < 0 ? "Hazır başarımlar ekranını ekle" : "Başarımlar ekranını düzenle", false)) {
        const int a = screen >= 0 ? screen : EdReadyScreenAdd("awards", NULL);
        if (a >= 0) aw_goto_asset = a;
        LdbStatus(a >= 0, "Başarımlar ekranı hazır: menüdeki bir düğmeye Ekran aç işiyle bağla.");
        return;
    }
    AnHead(&L, "KODDAKİ ADI");
    char name[40];
    strcpy_s(name, sizeof(name), d.name);
    if (AnTxt(&L, "aw.name", i, "Kısa ad", name, sizeof(name))) {
        LdbStatus(EdStatRename(ED_ST_AWARD, i, name), "Kısa ad değişti; kullanıldığı her yerde güncellendi.");
        return;
    }
    AnHint(&L, "Koşullarda ve kodda geçen ad (AWARD.ad). Oyuncu görmez.");
    if (AnBtn(&L, "aw.del", 0, "Başarımı sil", false)) AwDelete(i);
    aw.form_content = L.y + aw.form_scroll - area.y + ShDp(20);
}
static void LdbAwards(ShRect r) {
    const f32 foot = ShDp(24), gap = ShDp(8), left = Clamp(r.w * 0.36f, ShDp(180), ShDp(360));
    const f32 h = r.h - foot;
    AwList((ShRect){r.x, r.y, left, h});
    AwForm((ShRect){r.x + left + gap, r.y, r.w - left - gap, h});
    char m[160];
    snprintf(m, sizeof(m), "%d başarım. Ekranda: {AWARDS} / {AWARDS.max}, listede kaynak: Başarımlar.", ed.project.award_count);
    ShPvLine((ShRect){r.x, r.y + r.h - foot, r.w, foot}, 12, ldb.status[0] ? 0xE5C07B : shu.theme.dim, ldb.status[0] ? ldb.status : m);
}
