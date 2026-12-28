// Animator (27.5d/e/f): yalniz hazir kare animasyonu. Ana ekran studyo (anim_studio.c); burada ust serit, karakter ekle
// karti, sayfa kurulumu ve studyonun sag panelindeki klip duzenleyici ile oyunda kullan bolumleri.
// Ekle: Aseprite (etiketler klip), PNG (tek durus, kare sayfasi, kare dizisi, yon resimleri), 3B manken (.glb) -> karakter
// ekle karti -> sayfa kurulumu (kareleri durumlara ata). Iskelet, isaret, hareket kutuphanesi ve YZ 27.5e'de kaldirildi.

static u32 AnMixC(u32 a, u32 b, f32 t) {
    u32 out = 0;
    for (int s = 0; s < 24; s += 8) out |= (u32)((f32)((a >> s) & 255) * t + (f32)((b >> s) & 255) * (1 - t) + 0.5f) << s;
    return out;
}
// Buyuk dugme: yazi sigmazsa sessizce kirpilir (dar panelde tasma sayilmaz).
static bool AnBigButton(uint64_t id, ShRect r, const char* label, int style) {
    const ShTheme* t = &shu.theme;
    bool clicked = ShClick(id, r);
    u32 fill = style == SH_BUTTON_PRIMARY ? (shu.active == id ? t->pressed
                                             : ShHover(r)     ? AnMixC(t->accent, 0xFFFFFF, 0.85f)
                                                              : t->accent)
               : shu.active == id         ? t->pressed
               : ShHover(r)               ? t->hover
               : style == SH_BUTTON_QUIET ? t->panel
                                          : t->panel_alt;
    ShFillRound(r, 6, fill);
    f32 w = fminf(ShTextWidth(SH_FONT_BODY, label, 13), r.w - ShDp(16));
    ShPvLine((ShRect){r.x + (r.w - w) * 0.5f, r.y, r.w - ShDp(8), r.h}, 13, style == SH_BUTTON_PRIMARY ? t->accent_text : t->text,
             label);
    return clicked;
}
static u32 AnMix(u32 a, u32 b, f32 t) {
    u32 out = 0;
    for (int s = 0; s < 24; s += 8) out |= (u32)((f32)((a >> s) & 255) * t + (f32)((b >> s) & 255) * (1 - t) + 0.5f) << s;
    return out;
}
static bool AnCharFiles(const wchar_t* const* paths, int n);
static bool AnSimpleImport(const wchar_t* path) { // win32_shell.c / birakma: PNG -> karakter ekle karti (27.5d)
    an.advanced = false;
    return AnCharFiles(&path, 1);
}
static void AnStepBar(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    f32 x = r.x, h = r.h;
    // 27.5d: adim cubugu yok; sayfa kurulumundayken "‹ Geri" karta doner.
    if (an.step != 0) {
        f32 w = ShDp(80);
        ShRect b = {x, r.y, w, h};
        ShFieldSeen(ShId("an.back", 0), b);
        if (LoRowButton(ShId("an.back", 0), b, "‹ Geri", false)) an.step = 0, EdCiClear();
        x += w + ShDp(6);
    } else {
        ShTextIn(SH_FONT_BOLD, (ShRect){x, r.y, ShDp(90), h}, 14, t->text, "Animatör", SH_ALIGN_LEFT);
        x += ShDp(90);
    }
    // Karakter secimi.
    int list[64], count = 0, at = -1;
    for (int i = 0; i < ed.project.count && count < 64; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ANIMATION) {
            if (i == an.anim) at = count;
            list[count++] = i;
        }
    f32 adv_w = ShDp(110), name_w = fminf(ShDp(220), r.x + r.w - adv_w - x - ShDp(80));
    if (name_w > ShDp(80)) {
        x += ShDp(12);
        if (LoSmallButton(ShId("an.sprev", 0), (ShRect){x, r.y, h, h}, "‹") && count)
            *selected = an.anim = list[at <= 0 ? count - 1 : at - 1];
        x += h + ShDp(4);
        ShFillRound((ShRect){x, r.y, name_w, h}, 5, t->panel_alt);
        ShPvLine((ShRect){x + ShDp(8), r.y, name_w - ShDp(12), h}, 12, t->text,
                 AnIsCharacter(an.anim) ? ed.project.entries[an.anim].id : "Karakter yok");
        x += name_w + ShDp(4);
        if (LoSmallButton(ShId("an.snext", 0), (ShRect){x, r.y, h, h}, "›") && count)
            *selected = an.anim = list[at < 0 || at + 1 >= count ? 0 : at + 1];
    }
    ShRect add = {r.x + r.w - adv_w, r.y, adv_w, h}; // 27.5d: "Gelismis" (iskelet, hareket uretimi) yok
    ShFieldSeen(ShId("an.addtop", 0), add);
    if (LoRowButton(ShId("an.addtop", 0), add, "+ Ekle…", false)) an.want_import = 4;
}
// Bilgi kutusu: satirlar (dim) ve vurgulu baslik.
static f32 AnInfoBox(ShRect r, const char* title, const char* const* lines, int count) {
    const ShTheme* t = &shu.theme;
    f32 line = ShDp(19), h = ShDp(30) + line * (f32)count + ShDp(6);
    ShFillRound((ShRect){r.x, r.y, r.w, h}, 6, t->panel_alt);
    ShPvLine((ShRect){r.x + ShDp(10), r.y + ShDp(4), r.w - ShDp(20), ShDp(24)}, 13, t->text, title);
    for (int i = 0; i < count; ++i)
        ShPvLine((ShRect){r.x + ShDp(10), r.y + ShDp(28) + line * (f32)i, r.w - ShDp(20), line}, 12, t->dim, lines[i]);
    return h;
}
// --- Karakter ekle (25.5g): siniflama karti ve sayfa kurulumu ---------------------------------------------------------
// Bellekteki gorseli hedefe olcekli cizer (damali zemin; alfa karisimi). k: olcek.
static void AnBlitImage(const MagImage* im, f32 x, f32 y, f32 k, ShRect clip) {
    GameOffscreenBuffer* t = shu.target;
    if (!im || !im->pixels || k <= 0) return;
    int x0 = (int)fmaxf(clip.x, x), y0 = (int)fmaxf(clip.y, y), x1 = (int)fminf(clip.x + clip.w, x + (f32)im->width * k),
        y1 = (int)fminf(clip.y + clip.h, y + (f32)im->height * k);
    for (int py = y0; py < y1; ++py) {
        if (py < 0 || py >= t->height) continue;
        u32* row = (u32*)((unsigned char*)t->memory + (size_t)py * (size_t)t->pitch);
        int sy = (int)(((f32)py + 0.5f - y) / k);
        if (sy < 0 || sy >= im->height) continue;
        for (int px = x0; px < x1; ++px) {
            if (px < 0 || px >= t->width) continue;
            int sx = (int)(((f32)px + 0.5f - x) / k);
            if (sx < 0 || sx >= im->width) continue;
            u32 c = im->pixels[sy * im->width + sx], a = c >> 24;
            u32 back = (((px - (int)x) / 8 + (py - (int)y) / 8) & 1) ? 0x2A3038 : 0x22272E;
            u32 out = 0;
            for (int s = 0; s < 24; s += 8) out |= ((((c >> s) & 255) * a + ((back >> s) & 255) * (255 - a)) / 255) << s;
            row[px] = out;
        }
    }
}
// Siniflama sonucu: gorsel, bulunan tur, tur dugmeleri, Devam.
static void AnCiPreview(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, 0x12161B);
    if (!ed_ci.sheet.pixels) {
        ShPvLine((ShRect){r.x + ShDp(12), r.y + ShDp(12), r.w - ShDp(24), ShDp(22)}, 13, t->dim, ed_ci_kind_names[ed_ci.kind]);
        return;
    }
    f32 k = fminf((r.w - ShDp(24)) / (f32)ed_ci.sheet.width, (r.h - ShDp(24)) / (f32)ed_ci.sheet.height);
    if (k > 1) k = floorf(k);
    f32 x = floorf(r.x + (r.w - (f32)ed_ci.sheet.width * k) * 0.5f), y = floorf(r.y + (r.h - (f32)ed_ci.sheet.height * k) * 0.5f);
    AnBlitImage(&ed_ci.sheet, x, y, k, r);
    if (ed_ci.kind == ED_CI_SHEET && ed_ci.cell_w > 0 && ed_ci.cell_h > 0 && (f32)ed_ci.cell_w * k >= 4) // hucreler
        for (int c = 0; c <= ed_ci.sheet.width / ed_ci.cell_w; ++c) ShFill((ShRect){x + (f32)(c * ed_ci.cell_w) * k, y, 1, (f32)ed_ci.sheet.height * k}, 0xC9A25F);
    if (ed_ci.kind == ED_CI_SHEET && ed_ci.cell_h > 0 && (f32)ed_ci.cell_h * k >= 4)
        for (int rr = 0; rr <= ed_ci.sheet.height / ed_ci.cell_h; ++rr) ShFill((ShRect){x, y + (f32)(rr * ed_ci.cell_h) * k, (f32)ed_ci.sheet.width * k, 1}, 0xC9A25F);
}
static void AnCiCard(ShRect right) {
    const ShTheme* t = &shu.theme;
    f32 y = right.y, rh = ShDp(30);
    ShFieldHeader((ShRect){right.x, y, right.w, ShDp(24)}, "BULUNAN");
    y += ShDp(26);
    char line[96];
    snprintf(line, sizeof(line), "%s · %d dosya", ed_ci_kind_names[ed_ci.kind], ed_ci.count);
    ShPvLine((ShRect){right.x, y, right.w, ShDp(22)}, 14, t->text, line);
    y += ShDp(24);
    ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(40)}, 12, t->dim, ed_ci.info, 2);
    y += ShDp(44);
    // Tur secimi (yanlis bulunduysa).
    bool aseprite = ed_ci.suggested == ED_CI_ASE_SHEET, views = ed_ci.suggested == ED_CI_VIEWS;
    // 27.5d: yalniz hazir animasyon: iskelet/parcali secenekleri yok (Aseprite her zaman etiketlerle kareli).
    static const int png_kinds[2] = {ED_CI_POSE, ED_CI_SHEET}, ase_kinds[1] = {ED_CI_ASE_SHEET}, view_kinds[2] = {ED_CI_VIEWS, ED_CI_SHEET};
    const int* kinds = aseprite ? ase_kinds : views ? view_kinds : png_kinds;
    int kn = aseprite ? 1 : 2;
    f32 bw = (right.w - ShDp(4) * (f32)(kn - 1)) / (f32)kn;
    for (int i = 0; i < kn; ++i) {
        char label[48];
        snprintf(label, sizeof(label), "%s%s",
                 aseprite ? "Kareli (etiketler)"
                 : views  ? (i ? "Kare dizisi" : "Yönler")
                          : (i == 0 ? "Tek duruş" : "Kareli sayfa"),
                 kinds[i] == ed_ci.suggested ? " ★" : "");
        ShRect b = {right.x + (f32)i * (bw + ShDp(4)), y, bw, rh};
        ShFieldSeen(ShId("an.cikind", kinds[i]), b);
        if (LoRowButton(ShId("an.cikind", kinds[i]), b, label, ed_ci.kind == kinds[i])) {
            bool compose = views && kinds[i] == ED_CI_SHEET && ed_ci.cell_w <= 0; // yonlerden kare dizisine: dosyalar seride
            if (compose && !EdCiCompose())
                AnSetStatus(ed.error);
            else {
                ed_ci.kind = kinds[i];
                if (compose) ed_ci.clips[MAG_ANIM_WALK] = (EdCiClip){true, 0, 0, ed_ci.count}, ed_ci.dirs = 1;
                if (ed_ci.kind == ED_CI_SHEET && !ed_ci.clips[MAG_ANIM_IDLE].on) ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, 0, 0, 1};
                if (ed_ci.kind == ED_CI_VIEWS) EdCiViewStrip();
            }
        }
    }
    y += rh + ShDp(8);
    if (ed_ci.kind == ED_CI_VIEWS && (ed_ci.views[1].pixels || ed_ci.views[2].pixels)) { // yanin baktigi yon
        ShRect flip = {right.x, y, right.w, rh};
        ShFieldSeen(ShId("an.ciflip", 0), flip);
        if (LoRowButton(ShId("an.ciflip", 0), flip, ed_ci.views[2].pixels ? "Sol ve sağ yanı değiştir" : "Yan resim sağa bakıyor (çevir)", ed_ci.side_flip))
            EdCiFlipSide();
        y += rh + ShDp(8);
    }
    static const char* what[7] = {"", "Tek kareli (duran) karakter olur; hareket için kare sayfası, kare dizisi ya da Aseprite ekle.",
                                  "Kareler seçilip durumlara (Bekle, Yürü…) atanır.", "Kareler sırayla dizilir, durumlara atanır.",
                                  "Aseprite etiketleri klip olur.", "Aseprite etiketleri klip olur.",
                                  "Her resim bir yön: dört yönlü duran karakter olur."};
    ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(40)}, 12, t->text, what[ed_ci.kind], 2);
    y += ShDp(44);
    ShRect go = {right.x, y, right.w, ShDp(38)}, cancel = {right.x, y + ShDp(44), right.w, ShDp(30)};
    ShFieldSeen(ShId("an.cigo", 0), go);
    ShFieldSeen(ShId("an.cicancel", 0), cancel);
    if (AnBigButton(ShId("an.cigo", 0), go, "Devam ›", SH_BUTTON_PRIMARY)) {
        char name[48];
        strcpy_s(name, sizeof(name), ed_ci.name);
        // 27.5d: her yol kareli karaktere gider (iskelet, isaret, sihirbaz yok).
        if (ed_ci.kind == ED_CI_VIEWS) {
            if (EdCiViewsToSheet()) {
                an.step = 3;
                AnSetStatus("Dört yönlü duran karakter hazır: kontrol et, Karakteri oluştur.");
            } else
                AnSetStatus(ed.error);
        } else if (ed_ci.kind == ED_CI_POSE) {
            ed_ci.kind = ED_CI_SHEET, ed_ci.dirs = 1, ed_ci.changed = true;
            ed_ci.cell_w = ed_ci.sheet.width, ed_ci.cell_h = ed_ci.sheet.height;
            memset(ed_ci.clips, 0, sizeof(ed_ci.clips));
            ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, 0, 0, 1};
            an.step = 3;
            AnSetStatus("Tek kareli karakter: Karakteri oluştur. Hareket için sonra kare sayfası ya da Aseprite ekle.");
        } else if (ed_ci.kind == ED_CI_SHEET) {
            an.step = 3;
            AnSetStatus("Karelerin üstünde sürükle, sonra durumu seç (Bekle, Yürü…).");
        } else {
            int sheet = EdImportAseprite(ed_ci.paths[0], name);
            if (sheet >= 0) an.anim = an.want_select = sheet, EdCiClear(), AnSetStatus("Aseprite karakteri içeri alındı.");
            else AnSetStatus(ed.error);
        }
    }
    if (AnBigButton(ShId("an.cicancel", 0), cancel, "Vazgeç", SH_BUTTON_QUIET)) EdCiClear();
}
// Dosyalar geldi (secim ya da birakma): siniflanir, kart gosterilir.
static bool AnCharFiles(const wchar_t* const* paths, int n) {
    if (!EdCiOpen(paths, n)) return AnSetStatus(ed.error), false;
    an.step = 0;
    AnSetStatus("Bulunanı kontrol et, gerekirse türü değiştir, sonra Devam.");
    return true;
}
// Sayfa kurulumu: solda hucreler (surukle: secim), sagda ad, hucre, yon, durumlar.
static const u32 an_ci_colors[MAG_ANIM_COUNT] = {0x61AFEF, 0x98C379, 0xE5C07B, 0xE06C75, 0xC678DD, 0x56B6C2,
                                                 0xD19A66, 0xBE5046, 0x7FD4A0, 0x4FA3D1, 0xA0A0A0, 0xFFFFFF};
static const char* an_ci_states_tr[MAG_ANIM_COUNT] = {"Bekle", "Yürü", "Koş", "Saldırı", "Hasar", "Ölüm",
                                                     "Kaçın", "Eşya al", "Kapı aç", "Konuş", "Düş", "Tırman"};
static void AnSheetSetup(ShRect left, ShRect right) {
    const ShTheme* t = &shu.theme;
    if (ed_ci.kind != ED_CI_SHEET || !ed_ci.sheet.pixels) {
        an.step = 0;
        return;
    }
    // Sol: gorsel ve hucreler.
    ShFillRound(left, 6, 0x12161B);
    int cw = ed_ci.cell_w > 0 ? ed_ci.cell_w : ed_ci.sheet.width, ch = ed_ci.cell_h > 0 ? ed_ci.cell_h : ed_ci.sheet.height;
    int columns = ed_ci.sheet.width / cw, rows = ed_ci.sheet.height / ch;
    f32 k = fminf((left.w - ShDp(24)) / (f32)ed_ci.sheet.width, (left.h - ShDp(24)) / (f32)ed_ci.sheet.height);
    if (k > 1) k = floorf(k);
    f32 ox = floorf(left.x + ShDp(12)), oy = floorf(left.y + ShDp(12));
    an.ci_k = k, an.ci_x = ox, an.ci_y = oy;
    AnBlitImage(&ed_ci.sheet, ox, oy, k, left);
    for (int c = 0; c <= columns; ++c) ShFill((ShRect){ox + (f32)(c * cw) * k, oy, 1, (f32)(rows * ch) * k}, 0x5A6270);
    for (int rr = 0; rr <= rows; ++rr) ShFill((ShRect){ox, oy + (f32)(rr * ch) * k, (f32)(columns * cw) * k, 1}, 0x5A6270);
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) { // atanmis klipler: renkli cerceve ve ad (ayni hucrede baslayanlar alt alta)
        const EdCiClip* c = &ed_ci.clips[s];
        if (!c->on) continue;
        int stack = 0;
        for (int o = 0; o < s; ++o) stack += ed_ci.clips[o].on && ed_ci.clips[o].row == c->row && ed_ci.clips[o].col == c->col;
        ShRect b = {ox + (f32)(c->col * cw) * k + 1, oy + (f32)(c->row * ch) * k + 1, (f32)(c->count * cw) * k - 2, (f32)ch * k - 2};
        ShFill((ShRect){b.x, b.y, b.w, 2}, an_ci_colors[s]);
        ShFill((ShRect){b.x, b.y + b.h - 2, b.w, 2}, an_ci_colors[s]);
        ShRect tag = {b.x + ShDp(3), b.y + ShDp(3) + (f32)stack * ShDp(16), ShTextWidth(SH_FONT_BODY, an_ci_states_tr[s], 11) + ShDp(8), ShDp(15)};
        ShFillRound(tag, 3, 0x101419);
        ShPvLine((ShRect){tag.x + ShDp(4), tag.y, tag.w, tag.h}, 11, an_ci_colors[s], an_ci_states_tr[s]);
    }
    if (an.ci_sel_count > 0) { // secim
        ShRect b = {ox + (f32)(an.ci_sel_col * cw) * k, oy + (f32)(an.ci_sel_row * ch) * k, (f32)(an.ci_sel_count * cw) * k, (f32)ch * k};
        ShFill((ShRect){b.x, b.y, b.w, 3}, t->accent);
        ShFill((ShRect){b.x, b.y + b.h - 3, b.w, 3}, t->accent);
        ShFill((ShRect){b.x, b.y, 3, b.h}, t->accent);
        ShFill((ShRect){b.x + b.w - 3, b.y, 3, b.h}, t->accent);
    }
    ShRect grid = {ox, oy, (f32)(columns * cw) * k, (f32)(rows * ch) * k};
    uint64_t gid = ShId("an.cigrid", 0);
    if (ShHover(grid) && ShHover(left) && shu.in.pressed) {
        shu.active = gid;
        an.ci_drag_col = (int)((shu.in.mx - ox) / ((f32)cw * k));
        an.ci_sel_row = (int)((shu.in.my - oy) / ((f32)ch * k));
        an.ci_sel_col = an.ci_drag_col, an.ci_sel_count = 1;
    }
    if (shu.active == gid) {
        int c = (int)floorf((shu.in.mx - ox) / ((f32)cw * k));
        c = c < 0 ? 0 : c >= columns ? columns - 1 : c;
        an.ci_sel_col = c < an.ci_drag_col ? c : an.ci_drag_col;
        an.ci_sel_count = abs(c - an.ci_drag_col) + 1;
        if (!shu.in.down || shu.in.released) shu.active = 0;
    }
    // Sag: ayarlar.
    f32 y = right.y, rh = ShDp(26), gap = ShDp(4);
    ShFieldText(ShId("an.ciname", 0), (ShRect){right.x, y, right.w, rh}, "Karakterin adı", ed_ci.name, sizeof(ed_ci.name));
    y += rh + gap;
    int w = ed_ci.cell_w, h = ed_ci.cell_h;
    ShRect wr = {right.x, y, right.w * 0.5f - ShDp(2), rh}, hr = {right.x + right.w * 0.5f + ShDp(2), y, right.w * 0.5f - ShDp(2), rh};
    if (ShFieldNumber(ShId("an.cicw", 0), wr, "Hücre G", &w, 1, ed_ci.sheet.width, 1)) ed_ci.cell_w = w, an.ci_sel_count = 0;
    if (ShFieldNumber(ShId("an.cich", 0), hr, "Y", &h, 1, ed_ci.sheet.height, 1)) ed_ci.cell_h = h, an.ci_sel_count = 0;
    y += rh + ShDp(2);
    char info[96];
    snprintf(info, sizeof(info), "★ Tahmin %d × %d · %d × %d hücre%s", ed_ci.guess_w, ed_ci.guess_h, columns, rows,
             ed_ci.sheet.width % cw || ed_ci.sheet.height % ch ? " · tam bölünmüyor" : "");
    ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, ed_ci.sheet.width % cw || ed_ci.sheet.height % ch ? 0xE5C07B : t->dim, info);
    y += ShDp(22);
    { // yonler
        f32 half = right.w * 0.5f - ShDp(2);
        ShRect a = {right.x, y, half, rh}, b = {right.x + half + ShDp(4), y, half, rh};
        ShFieldSeen(ShId("an.cidirs", 1), a);
        ShFieldSeen(ShId("an.cidirs", 4), b);
        if (LoRowButton(ShId("an.cidirs", 1), a, "Tek yön (yandan)", ed_ci.dirs == 1)) ed_ci.dirs = 1;
        if (LoRowButton(ShId("an.cidirs", 4), b, "4 yön (satır/yön)", ed_ci.dirs == 4)) ed_ci.dirs = 4;
        y += rh + gap;
        if (ed_ci.dirs == 1) {
            a = (ShRect){right.x, y, half, rh}, b = (ShRect){right.x + half + ShDp(4), y, half, rh};
            ShFieldSeen(ShId("an.cifacing", 1), a);
            ShFieldSeen(ShId("an.cifacing", 2), b);
            if (LoRowButton(ShId("an.cifacing", 1), a, "Sola bakıyor", ed_ci.facing == 1)) ed_ci.facing = 1;
            if (LoRowButton(ShId("an.cifacing", 2), b, "Sağa bakıyor", ed_ci.facing == 2)) ed_ci.facing = 2;
            y += rh + ShDp(2);
            ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, t->dim, "Öbür yana aynalanır; yukarı/aşağı giderken son yana bakar.");
            y += ShDp(22);
        } else {
            ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, t->dim, "Her klip dört satır: aşağı, sol, sağ, yukarı.");
            y += ShDp(22);
        }
    }
    if (ed_ci.count > 1) { // kare dizisi: oyundaki boy (yeniden dizilir)
        int target = ed_ci.target_h;
        if (ShFieldNumber(ShId("an.citarget", 0), (ShRect){right.x, y, right.w, rh}, "En çok boy (px)", &target, 16, 1024, 8)) {
            ed_ci.target_h = target;
            EdCiClip keep[MAG_ANIM_COUNT];
            memcpy(keep, ed_ci.clips, sizeof(keep));
            if (EdCiCompose()) memcpy(ed_ci.clips, keep, sizeof(keep));
        }
        y += rh + gap;
    }
    ShFieldNumber(ShId("an.cifps", 0), (ShRect){right.x, y, right.w, rh}, "Kare hızı (fps)", &ed_ci.fps, 1, 60, 1);
    y += rh + ShDp(8);
    // Secili kareleri duruma ata.
    char head[64];
    snprintf(head, sizeof(head), an.ci_sel_count ? "SEÇİLİ %d KARE → DURUM" : "KARELERİ SÜRÜKLE, SONRA DURUM", an.ci_sel_count);
    ShFieldHeader((ShRect){right.x, y, right.w, ShDp(24)}, head);
    y += ShDp(26);
    f32 third = (right.w - ShDp(8)) / 3.0f;
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        ShRect b = {right.x + (f32)(s % 3) * (third + ShDp(4)), y + (f32)(s / 3) * (rh + ShDp(3)), third, rh};
        ShFieldSeen(ShId("an.cistate", s), b);
        char label[40];
        snprintf(label, sizeof(label), "%s%s", an_ci_states_tr[s], ed_ci.clips[s].on ? " ✓" : "");
        if (LoRowButton(ShId("an.cistate", s), b, label, ed_ci.clips[s].on)) {
            if (an.ci_sel_count > 0) {
                EdCiAssign(s, an.ci_sel_row, an.ci_sel_col, an.ci_sel_count);
                char done[96];
                snprintf(done, sizeof(done), "%s: %d kare atandı.", an_ci_states_tr[s], an.ci_sel_count);
                AnSetStatus(done);
            } else if (ed_ci.clips[s].on) {
                EdCiAssign(s, 0, 0, 0);
                AnSetStatus("Atama kaldırıldı.");
            } else
                AnSetStatus("Önce soldaki karelerin üstünde sürükle.");
        }
    }
    y += (f32)((MAG_ANIM_COUNT + 2) / 3) * (rh + ShDp(3)) + ShDp(8);
    // Secimin onizlemesi (kare hizinda).
    f32 pv = fminf(ShDp(96), right.y + right.h - y - ShDp(54));
    if (pv > ShDp(40) && an.ci_sel_count > 0) {
        ShRect box = {right.x, y, pv, pv};
        ShFillRound(box, 6, 0x12161B);
        int frame = (int)(an.clock_ms / (1000.0f / (f32)ed_ci.fps)) % an.ci_sel_count;
        MagImage cell = {0};
        static u32 cell_px[256 * 256];
        if (cw <= 256 && ch <= 256) {
            for (int yy = 0; yy < ch; ++yy)
                memcpy(cell_px + (size_t)yy * cw, ed_ci.sheet.pixels + (size_t)(an.ci_sel_row * ch + yy) * ed_ci.sheet.width + (size_t)(an.ci_sel_col + frame) * cw,
                       (size_t)cw * 4);
            cell.pixels = cell_px, cell.width = cw, cell.height = ch;
            f32 kk = fminf((pv - ShDp(8)) / (f32)cw, (pv - ShDp(8)) / (f32)ch);
            if (kk > 1) kk = floorf(kk);
            AnBlitImage(&cell, box.x + (pv - (f32)cw * kk) * 0.5f, box.y + (pv - (f32)ch * kk) * 0.5f, kk, box);
        }
        ShPvLine((ShRect){box.x + pv + ShDp(8), box.y, right.w - pv - ShDp(8), ShDp(20)}, 12, t->dim, "Seçimin önizlemesi");
        y += pv + ShDp(8);
    }
    ShRect make = {right.x, right.y + right.h - ShDp(40), right.w, ShDp(38)};
    ShFieldSeen(ShId("an.cimake", 0), make);
    if (AnBigButton(ShId("an.cimake", 0), make, "Karakteri oluştur", SH_BUTTON_PRIMARY)) {
        int made = EdCiFinishSheet();
        if (made >= 0) {
            an.anim = an.want_select = made;
            an.step = 0;
            an.ci_sel_count = 0;
            EdCiClear();
            AnSetStatus("Karakter oluştu. Oyunda görmek için sağda 'Oyuncunun animasyonu yap'.");
        } else
            AnSetStatus(ed.error);
    }
}
// Kareli karakter (27.8e): klip secici (durumlar ve adli ozel klipler) ve denetim listesi; bulguya tik -> onizleme o klip,
// yon ve karede durur (hatali kare kirmizi cerceveli). Donus: alttaki y.
// Ana ekranin sag paneli kayar: gorunen aralik disina dusen satir cizilmez (alttaki durum yazisina tasmaz).
static f32 an_home_top = -1e9f, an_home_bottom = 1e9f;
static bool AnHomeShow(f32 y, f32 h) {
    return y >= an_home_top - 0.5f && y + h <= an_home_bottom + 0.5f;
}
// Animator ana ekrani (27.5d, kullanici karari: otomatik animasyon uretme yok, yalniz hazir animasyonun kolay alinmasi).
// Solda buyuk onizleme (yonler). Sagda: karakter bilgisi; klip secici + secili klibin adi/durumu, fps'i, dongusu, silme;
// denetim (kare kare); oyunda kullan (oyuncunun animasyonu, olcek, tek yonlu sayfada bakis yonu); boyali cizim; ekle.
static f32 AnHomeScroll;
static void AnClipEditor(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    int clip = an.sheet_clip >= 0 && an.sheet_clip_anim == an.anim ? an.sheet_clip : MAG_ANIM_IDLE;
    if (clip >= MAG_ANIM_COUNT + an.set.custom_count || !EdCheckClip(&an.set, clip)->defined) clip = MAG_ANIM_IDLE;
    const MagAnimClip* c = EdCheckClip(&an.set, clip);
    if (!c->defined) return;
    char old[24];
    strcpy_s(old, sizeof(old), EdCheckClipName(&an.set, clip));
    // Ad / durum: durumlar listesi + "ozel ad" (yazilir).
    static char names[MAG_ANIM_COUNT + 1][40];
    static const char* items[MAG_ANIM_COUNT + 1];
    static const char* state_tr[MAG_ANIM_COUNT] = {"Bekle", "Yürü", "Koş", "Saldır", "Hasar", "Öl", "Kaç", "Al", "Aç", "Konuş", "Düş", "Tırman"};
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        snprintf(names[s], sizeof(names[s]), "%s (%s)", state_tr[s], mag_anim_names[s]);
        items[s] = names[s];
    }
    int picked = -1;
    char shown[48];
    if (clip < MAG_ANIM_COUNT)
        strcpy_s(shown, sizeof(shown), names[clip]);
    else
        snprintf(shown, sizeof(shown), "★ %s (özel)", old);
    if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.clipstate", 0), (ShRect){right.x, y, right.w, rh}, "Durum", shown, items, MAG_ANIM_COUNT, &picked) && picked >= 0 &&
        picked < MAG_ANIM_COUNT && strcmp(old, mag_anim_names[picked])) {
        bool ok = EdAnimClipEdit(an.anim, old, mag_anim_names[picked], 0, -1);
        if (ok) an.sheet_clip = picked;
        AnSetStatus(ok ? "Klip bu duruma bağlandı: oyunda o anda oynar." : ed.error);
    }
    y += rh + ShDp(4);
    static char custom[24];
    static int custom_for = -1;
    if (custom_for != clip) strcpy_s(custom, sizeof(custom), clip >= MAG_ANIM_COUNT ? old : ""), custom_for = clip;
    if (AnHomeShow(y, rh) && ShFieldText(ShId("an.clipname", 0), (ShRect){right.x, y, right.w, rh}, "Özel ad", custom, sizeof(custom)) && custom[0]) {
        char clean[24];
        if (!EdNameFromText(custom, clean, sizeof(clean))) AnSetStatus("Ad: harf, rakam, _ (harfle başlar).");
        else if (strcmp(clean, old)) {
            bool ok = EdAnimClipEdit(an.anim, old, clean, 0, -1);
            AnSetStatus(ok ? "Klip adı değişti: betikte PlayAnimation(nesne, \"ad\") ile oynar." : ed.error);
            custom_for = -1;
        }
    }
    y += rh + ShDp(4);
    int fps = c->fps;
    if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.clipfps", 0), (ShRect){right.x, y, right.w, rh}, "Kare hızı (fps)", &fps, 1, 60, 1))
        AnSetStatus(EdAnimClipEdit(an.anim, old, old, fps, -1) ? "Kare hızı yazıldı." : ed.error);
    y += rh + ShDp(4);
    bool loop = c->loop;
    if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.cliploop", 0), (ShRect){right.x, y, right.w, rh}, "Döngü", &loop))
        AnSetStatus(EdAnimClipEdit(an.anim, old, old, 0, loop ? 1 : 0) ? (loop ? "Klip döner." : "Klip bir kez oynar.") : ed.error);
    y += rh + ShDp(4);
    ShRect del = {right.x, y, right.w, rh};
    ShFieldSeen(ShId("an.clipdel", 0), del);
    if (clip == MAG_ANIM_IDLE) {
        if (AnHomeShow(y, rh)) ShPvLine(del, 12, t->dim, "Bekleme klibi silinemez (her karakterde olmalı).");
    } else if (AnHomeShow(y, rh) && LoRowButton(ShId("an.clipdel", 0), del, "Bu klibi sil", false)) {
        bool ok = EdAnimClipEdit(an.anim, old, NULL, 0, -1);
        if (ok) an.sheet_clip = MAG_ANIM_IDLE;
        AnSetStatus(ok ? "Klip silindi (Ctrl+Z geri getirir)." : ed.error);
    }
    (void)t;
    *yp = y + rh + ShDp(10);
}
static void AnUseInGame(ShRect right, f32* yp) {
    f32 y = *yp, rh = ShDp(26);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Oyunda kullan");
    y += ShDp(24);
    char ref[80], now[80] = "";
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[an.anim].id);
    EdSettingValue("player_animation", now, sizeof(now));
    bool player = !strcmp(now, ref);
    ShRect b = {right.x, y, right.w, ShDp(30)};
    if (AnHomeShow(y, ShDp(30))) ShFieldSeen(ShId("an.player", 0), b);
    if (AnHomeShow(y, ShDp(30)) && LoRowButton(ShId("an.player", 0), b, player ? "✓ Oyuncunun animasyonu" : "Oyuncunun animasyonu yap", player)) {
        bool ok = EdSetSettingKey("player_animation", player ? NULL : ref);
        AnSetStatus(ok ? (player ? "Oyuncu artık bu animasyonu kullanmıyor (ayar silindi)." : "Oyuncu bu animasyonla oynar (ayar: player_animation).") : ed.error);
    }
    y += ShDp(34);
    int scale = an.set.scale ? an.set.scale : 100;
    if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.scale", 0), (ShRect){right.x, y, right.w, rh}, "Oyundaki boy (%)", &scale, 25, 800, 5)) {
        char line[32], done[320];
        sprintf_s(line, sizeof(line), "scale %d", scale);
        const EdPlayer* p = EdPlayerView();
        bool mine = p->drawn && p->anim == an.anim; // oyuncunun animasyonu: hiz ve menzil de birlikte (seviye paneliyle ayni yol)
        bool ok = mine ? EdSetPlayerSize(scale) : EdAnimRecord(an.anim, "scale", scale == 100 ? NULL : line);
        snprintf(done, sizeof(done), mine && ed_player_carried[0] ? "Boy yazıldı; birlikte: %s." : "Boy yazıldı.", ed_player_carried);
        AnSetStatus(ok ? done : ed.error);
    }
    y += rh + ShDp(4);
    // 'native' karenin kendi piksel boyu (oda gorselleri gibi; piksel olcegi art_scale), yoksa kare oyuncunun
    // 30x40 kutusuna sigdirilir (eski kucuk sprite'lar). Altinda oyundaki boy ve ekranin yuzdesi.
    bool native = an.set.native;
    if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.native", 0), (ShRect){right.x, y, right.w, rh}, "Gerçek piksel boyu", &native))
        AnSetStatus(EdAnimRecord(an.anim, "native", native ? "native" : NULL)
                        ? (native ? "Çizim kendi piksel boyunda (oda görselleriyle aynı ölçek)." : "Çizim oyuncunun kutusuna sığdırılır.")
                        : ed.error);
    y += rh + ShDp(4);
    if (native) {
        static const char* scales[4] = {"1× (bir sanat pikseli = bir oyun pikseli)", "2×", "3×", "4×"};
        int picked = -1, now_scale = ed_art_scale >= 1 && ed_art_scale <= 4 ? ed_art_scale : 2;
        if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.artscale", 0), (ShRect){right.x, y, right.w, rh}, "Piksel ölçeği", scales[now_scale - 1], scales, 4, &picked) &&
            picked >= 0 && picked + 1 != now_scale) {
            char value[4];
            sprintf_s(value, sizeof(value), "%d", picked + 1);
            if (EdSetSettingKey("art_scale", picked == 1 ? NULL : value)) {
                ed_art_scale = mag_pixel_scale = picked + 1;
                AnSetStatus("Piksel ölçeği yazıldı (ayar art_scale: oda görselleri de bu ölçekte çizilir).");
            } else
                AnSetStatus(ed.error);
        }
        y += rh + ShDp(4);
    }
    { // paletler (28.4): ayni cizim baska renklerle
        int image = EdPaletteOwner(an.set.image), rows = image >= 0 ? EdPaletteRows(image) : 0;
        char label[96];
        if (rows) snprintf(label, sizeof(label), "Paletler (%d): renkleri düzenle…", rows);
        else strcpy_s(label, sizeof(label), "Paletler: aynı çizim başka renklerle…");
        if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.palettes", 0), (ShRect){right.x, y, right.w, rh});
        if (image >= 0 && AnHomeShow(y, rh) && LoRowButton(ShId("an.palettes", 0), (ShRect){right.x, y, right.w, rh}, label, false))
            (void)ShPaletteOpen(an.anim, player ? EdPlayerView()->palette : 1, player ? "Oyuncu" : NULL, player ? LiPlayerPaletteUse : NULL);
        y += rh + ShDp(4);
        if (image >= 0) { // kabarti (Eksikler 19): karanlikta isik cizimin egimine gore
            int picked = -1, power = EdReliefPercent(image);
            if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.relief", 0), (ShRect){right.x, y, right.w, rh}, "Kabartı (ışıkta hacim)", EdReliefShown(image), ed_relief_items, EdReliefChoices(image), &picked) && picked >= 0)
                AnSetStatus(EdReliefPick(image, picked) ? "Kabartı yazıldı: karanlık odada ışık çizimin eğimine göre vurur." : ed.error);
            y += rh + ShDp(4);
            if (EdReliefAsset(image) >= 0) {
                if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.reliefpower", 0), (ShRect){right.x, y, right.w, rh}, "Kabartı gücü (%)", &power, 10, 300, 10))
                    AnSetStatus(EdReliefLink(image, EdReliefAsset(image), power) ? "Kabartının gücü yazıldı." : ed.error);
                y += rh + ShDp(4);
            }
        }
    }
    if (an.set.height > 0 && AnHomeShow(y, ShDp(20))) {
        f32 k = (f32)scale / 100.0f, game_h = native ? (f32)an.set.height * (f32)ed_art_scale * k : 40.0f * 1.2f * k;
        int rw = 0, rhh = 0;
        char info[160];
        if (EdGameResolution(&rw, &rhh))
            snprintf(info, sizeof(info), "Oyunda kare %d px (ekran %dx%d, yüksekliğin %%%d'i).", (int)(game_h + 0.5f), rw, rhh,
                     (int)(game_h * 100.0f / (f32)rhh + 0.5f));
        else
            snprintf(info, sizeof(info), "Oyunda kare %d px yüksekliğinde.", (int)(game_h + 0.5f));
        ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, shu.theme.dim, info);
    }
    y += ShDp(22);
    if (an.set.directions == 1) { // tek yonlu sayfa: cizimin baktigi yan (oteki yan aynalanir)
        static const char* sides[2] = {"Sola bakıyor", "Sağa bakıyor"};
        int picked = -1, side = an.set.facing == 1 ? 0 : 1;
        if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.facing", 0), (ShRect){right.x, y, right.w, rh}, "Çizim", sides[side], sides, 2, &picked) && picked >= 0 && picked != side)
            AnSetStatus(EdAnimRecord(an.anim, "facing", picked ? "facing right" : "facing left") ? "Bakış yönü yazıldı." : ed.error);
        y += rh + ShDp(4);
    }
    if (AnHomeShow(y, ShDp(20))) ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, shu.theme.dim, "Nesneye: Seviye → nesneyi seç, sağ panelde Animasyon.");
    *yp = y + ShDp(26);
}
static void AnStudio(ShRect r); // anim_studio.c (27.5f)
static void AnSimpleScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    f32 bar = ShDp(32), status_h = ShDp(22), gap = ShDp(8);
    AnStepBar((ShRect){r.x, r.y, r.w, bar}, selected);
    if (an.want_select >= 0) {
        *selected = an.want_select;
        an.want_select = -1;
    }
    f32 body_y = r.y + bar + gap, body_h = r.h - bar - gap - status_h - ShDp(4);
    if (an.step != 3) an.step = 0; // 27.5e: yalniz studyo ve sayfa kurulumu
    if (an.step == 0 && ed_ci.kind == ED_CI_NONE) // 27.5f studyo: klipler | sahne + zaman seridi | ozellikler
        AnStudio((ShRect){r.x, body_y, r.w, body_h});
    else {
        f32 side = fminf(fmaxf(r.w * 0.44f, ShDp(260)), ShDp(620));
        ShRect left = {r.x, body_y, r.w - side - gap, body_h}, right = {r.x + r.w - side, body_y, side, body_h};
        if (an.step == 3)
            AnSheetSetup(left, right); // 25.5g: kareli sayfa kurulumu (yeni karakter)
        else {
            AnCiPreview(left); // eklenen dosyalarin siniflamasi (25.5g)
            AnCiCard(right);
        }
    }
    const char* hint = an.step == 0 ? (an.sheet_view ? "Sayfada bir satırın karelerinin üstünde sürükle, sağdan durumu ya da adlı klibi seç."
                                                     : "Klip seç; zaman şeridinde kareye tıkla, sağdan süresini ve ayak sesini ayarla. Boşluk oynat, oklar kare. Sağ tık: menü.")
                                    : "Karelerin üstünde sürükle, sonra sağdan durumu seç; Karakteri oluştur.";
    ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - status_h, r.w - ShDp(8), status_h}, 12, an.status[0] ? 0xE5C07B : t->dim,
             an.status[0] ? an.status : hint);
}
