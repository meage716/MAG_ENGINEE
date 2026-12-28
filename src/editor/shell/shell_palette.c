// Palet penceresi (28.4): bir gorselin renk paletleri. Solda cizimin asli ve secili palet (cizimde bir yere tiklamak o rengi
// secer), sagda paletler, renkler ve renk degistirme. Seviye, animator, ara sahne ve varlik listesi buradan acar;
// acan yer isterse "burada kullan" dugmesiyle palet numarasini kendi nesnesine yazdirir. Model: common/editor_palette.c.
static struct {
    bool open, fresh;
    char ref[72]; // "@image.x" (siralar kayabilir)
    int image, sx, sy, sw, sh; // onizlenen kare (gorsel tablosu); sw 0: butun gorsel
    int row, pick, anchor; // secili palet; son secilen renk
    bool sel[MAG_PALETTE_COLORS];
    u32 base[MAG_PALETTE_COLORS]; // ton/doygunluk/parlaklik bu renklerden hesaplanir
    int base_row, base_n, hue, sat, val;
    unsigned revision;
    int missing;
    bool (*use)(int row);
    char label[80], status[300];
    f32 scroll;
    ShRect view[2]; // onizlemeler: test ve tik
    f32 zoom, ox, oy;
} shp;
static void ShPaletteForget(void) { shp.base_n = 0, shp.hue = shp.sat = shp.val = 0; }
// label ve use NULL olabilir. Kare verilmezse animasyonun bekleme karesi, yoksa butun gorsel.
static bool ShPaletteOpen(int asset, int row, const char* label, bool (*use)(int)) {
    if (asset < 0 || asset >= ed.project.count) return false;
    const MagContent* e = &ed.project.entries[asset];
    int sx = 0, sy = 0, sw = 0, sh_px = 0;
    if (e->type == MAG_CONTENT_ANIMATION) {
        const EdFigure* f = EdFigureOf(asset);
        if (!f->drawn) return false;
        sx = f->st.sx, sy = f->st.sy, sw = f->st.fw, sh_px = f->st.fh;
        asset = EdPaletteOwner(f->st.image);
    } else if (e->type == MAG_CONTENT_IMAGE) { // bir animasyonun sayfasi: onun bekleme karesi
        for (int i = 0; i < ed.project.count && !sw; ++i) {
            if (ed.project.entries[i].type != MAG_CONTENT_ANIMATION) continue;
            const EdFigure* f = EdFigureOf(i);
            if (f->drawn && EdPaletteOwner(f->st.image) == asset) sx = f->st.sx, sy = f->st.sy, sw = f->st.fw, sh_px = f->st.fh;
        }
    } else
        asset = -1;
    if (asset < 0) return false;
    memset(&shp, 0, sizeof(shp));
    snprintf(shp.ref, sizeof(shp.ref), "@%s", ed.project.entries[asset].id);
    shp.sx = sx, shp.sy = sy, shp.sw = sw, shp.sh = sh_px;
    shp.pick = shp.anchor = -1;
    shp.row = row > 0 ? row : 1;
    shp.use = use;
    snprintf(shp.label, sizeof(shp.label), "%s", label ? label : "");
    shp.revision = ed_revision - 1;
    shu.focus = 0;
    shp.open = shp.fresh = true;
    return true;
}
static void ShPaletteSay(bool ok, const char* text) { snprintf(shp.status, sizeof(shp.status), "%s", ok ? text : EdExplained(ed.error)); }
// Onizleme: which 0 asli, 1 secili palet. Donus: tiklanan pikselin rengi (0xRRGGBB) ya da -1.
static int ShPaletteView(int asset, int which, ShRect r) {
    static GameOffscreenBuffer view;
    int w = (int)r.w, h = (int)r.h, image = MagLoadImage(ed.project.entries[asset].file);
    const MagImage* im = MagImageAt(image);
    if (!im || w < 16 || h < 16) return -1;
    if (view.width != w || view.height != h) {
        free(view.memory);
        view = (GameOffscreenBuffer){.memory = malloc((size_t)w * (size_t)h * 4), .width = w, .height = h, .pitch = w * 4};
        if (!view.memory) {
            view.width = 0;
            return -1;
        }
    }
    int sx = shp.sx, sy = shp.sy, sw = shp.sw, sh_px = shp.sh;
    if (!sw || sx + sw > im->width || sy + sh_px > im->height) sx = sy = 0, sw = im->width, sh_px = im->height;
    int x0, y0, x1, y1;
    MagImage cell = {.width = sw, .height = sh_px};
    (void)cell;
    x0 = sw, y0 = sh_px, x1 = y1 = 0; // karenin dolu kismi buyuk gorunsun
    for (int y = 0; y < sh_px; ++y)
        for (int x = 0; x < sw; ++x)
            if (im->pixels[(size_t)(sy + y) * im->width + sx + x] >> 24) x0 = x < x0 ? x : x0, x1 = x + 1 > x1 ? x + 1 : x1, y0 = y < y0 ? y : y0, y1 = y + 1;
    if (x1 <= x0) x0 = y0 = 0, x1 = sw, y1 = sh_px;
    f32 z = fminf(((f32)w - 12) / (f32)(x1 - x0), ((f32)h - 12) / (f32)(y1 - y0));
    if (z >= 1) z = floorf(z);
    f32 ox = floorf(((f32)w - (f32)(x1 - x0) * z) * 0.5f - (f32)x0 * z), oy = floorf(((f32)h - (f32)(y1 - y0) * z) * 0.5f - (f32)y0 * z);
    GameOffscreenBuffer* old = mag_buffer;
    mag_buffer = &view;
    MagImageTarget(&view);
    Rect(0, 0, (f32)w, (f32)h, shu.theme.bg);
    mag_image_area = z < 1;
    mag_image_palette = which ? shp.row : 0;
    MagDrawImageScaled(image, sx, sy, sw, sh_px, ox, oy, z, z);
    mag_image_palette = 0;
    mag_image_area = false;
    mag_buffer = old;
    MagImageTarget(old);
    ShBlitClip(&view, r, r);
    ShOutline(r, shu.theme.border);
    shp.view[which] = r, shp.zoom = z, shp.ox = ox, shp.oy = oy;
    if (!shu.in.pressed || !ShHover(r)) return -1;
    int px = (int)floorf((shu.in.mx - r.x - ox) / z), py = (int)floorf((shu.in.my - r.y - oy) / z);
    if (px < 0 || py < 0 || px >= sw || py >= sh_px) return -1;
    u32 c = im->pixels[(size_t)(sy + py) * im->width + sx + px];
    return c >> 24 ? (int)(c & 0xFFFFFF) : -1;
}
static void ShPalettePick(int i, int n) { // Ctrl: ekle/cikar, Shift: aralik
    if (shu.in.shift && shp.anchor >= 0) {
        int a = shp.anchor < i ? shp.anchor : i, b = shp.anchor < i ? i : shp.anchor;
        for (int k = 0; k < n; ++k) shp.sel[k] = (shu.in.ctrl && shp.sel[k]) || (k >= a && k <= b);
    } else if (shu.in.ctrl) {
        shp.sel[i] = !shp.sel[i], shp.anchor = i;
    } else {
        int count = 0;
        for (int k = 0; k < n; ++k) count += shp.sel[k];
        bool only = shp.sel[i] && count == 1;
        memset(shp.sel, 0, sizeof(shp.sel));
        shp.sel[i] = !only, shp.anchor = i; // secili tek renge yeniden tik: birakir
    }
    shp.pick = shp.sel[i] ? i : -1;
    ShPaletteForget();
}
static u32 ShPaletteShift(u32 c, int hue, int sat, int val) {
    f32 h = 0, s = 0, v = 0;
    ShRgbToHsv(c, &h, &s, &v);
    s *= 1 + (f32)sat / 100.0f, v *= 1 + (f32)val / 100.0f;
    return ShHsvToRgb(h + (f32)hue / 360.0f, s < 0 ? 0 : s > 1 ? 1 : s, v < 0 ? 0 : v > 1 ? 1 : v);
}
static void ShPalettePanel(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    if (shp.fresh) shu.in.pressed = shu.in.released = false, shp.fresh = false;
    int asset = EdFindAsset(shp.ref);
    if (asset < 0) {
        shp.open = false;
        return;
    }
    ShDarken(90);
    f32 pw = fminf(ShDp(900), w - ShDp(24)), ph = fminf(ShDp(580), h - ShDp(40));
    ShRect box = {floorf((w - pw) * 0.5f), floorf((h - ph) * 0.5f), pw, ph};
    ShFillRound((ShRect){box.x, box.y + ShDp(4), box.w, box.h}, 10, 0x080808);
    ShFillRound(box, 9, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(box, 1), 8, t->panel);
    ShFieldSeen(ShId("pal.box", 0), box);
    f32 x = box.x + ShDp(14), y = box.y + ShDp(12), iw = box.w - ShDp(28), rh = ShDp(26);
    char line[320];
    snprintf(line, sizeof(line), "Paletler: %s", ed.project.entries[asset].id);
    ShPvLine((ShRect){x, y, iw - ShDp(40), ShDp(24)}, 15, t->text, line);
    ShRect close = {box.x + box.w - ShDp(40), y, ShDp(26), ShDp(26)};
    ShFieldSeen(ShId("pal.close", 0), close);
    bool shut = ShButtonIcon(ShId("pal.close", 0), close, SHI_CLOSE, NULL, SH_BUTTON_QUIET, false);
    y += ShDp(30);
    bool popup = shf.popup || shcp.owner; // acik liste ya da renk paneli kendi tikini alir
    if (shut || (!popup && !shu.focus && shu.in.escape) || (!popup && shu.in.pressed && !ShHover(box))) {
        shp.open = false, shu.focus = 0;
        return;
    }
    if (shp.revision != ed_revision) shp.revision = ed_revision, shp.missing = EdPaletteMissing(asset, false), ShPaletteForget();
    const MagImage* p = EdPaletteImage(asset);
    int rows = p ? p->height - 1 : 0, n = p ? (p->width < MAG_PALETTE_COLORS ? p->width : MAG_PALETTE_COLORS) : 0;
    if (shp.row > rows) shp.row = rows > 0 ? rows : 1;
    f32 by = box.y + box.h - ShDp(44), left = floorf(iw * 0.46f), gap = ShDp(14);
    f32 vh = by - y - ShDp(26), vw = p ? floorf((left - ShDp(8)) * 0.5f) : left;
    // Sol: asli ve paletli.
    int color = -1;
    for (int k = 0; k < (p ? 2 : 1); ++k) {
        ShRect v = {x + (f32)k * (vw + ShDp(8)), y + ShDp(20), vw, vh - ShDp(20)};
        snprintf(line, sizeof(line), k ? "Palet %d" : "Aslı (0)", shp.row);
        ShPvLine((ShRect){v.x, y, v.w, ShDp(18)}, 12, t->dim, line);
        int c = ShPaletteView(asset, k, v);
        if (c >= 0) color = c;
    }
    f32 rx = x + left + gap, rw = iw - left - gap;
    if (!p) { // henuz palet yok
        f32 ty = y + ShDp(20);
        const char* why = "Aynı çizimi başka renklerle kullanmak için: kan lekeli Kate, mavi giysili nöbetçi, gece paleti. Çizim dosyası çoğalmaz.\n"
                          "Palet oluştur: çizimin renkleri bulunur, sen değiştirirsin. Sonra nesnenin, yaratığın ya da oyuncunun Palet numarasını seçersin; "
                          "kodda Set(nesne, PALETTE, 2).";
        int lines = ShWrapLines(SH_FONT_BODY, rw, 13, why);
        ShTextWrap(SH_FONT_BODY, (ShRect){rx, ty, rw, (f32)(lines + 1) * ShLineHeight(13)}, 13, t->text, why, lines + 1);
        ty += (f32)(lines + 1) * ShLineHeight(13);
        ShRect make = {rx, ty, fminf(rw, ShDp(240)), ShDp(34)};
        ShFieldSeen(ShId("pal.new", 0), make);
        if (ShButton(ShId("pal.new", 0), make, "Çizimin renklerinden palet oluştur", SH_BUTTON_PRIMARY)) {
            ed.error[0] = 0;
            ShPaletteSay(EdPaletteNew(asset), "Palet 1 hazır. Çizimde bir yere tıkla: o renk seçilir.");
            shp.row = 1;
        }
        ty += ShDp(44);
        static const char* items[200];
        static char refs[200][72];
        int count = LiContent(MAG_CONTENT_IMAGE, false, items, refs, 200), picked = -1;
        if (ShFieldChoice(ShId("pal.link", 0), (ShRect){rx, ty, rw, rh}, "Hazır palet resmi", "Seç…", items, count, &picked) && picked >= 0) {
            int a = EdFindAsset(refs[picked]);
            const MagImage* q = a >= 0 ? MagImageAt(MagLoadImage(ed.project.entries[a].file)) : NULL;
            if (!q || q->height < 2 || q->width > MAG_PALETTE_COLORS || q->height > 256)
                snprintf(shp.status, sizeof(shp.status), "Bu resim palet değil: her sütun bir renk (en çok 256), ilk satır çizimin renkleri, alttaki satırlar paletler.");
            else
                ShPaletteSay(EdPaletteLink(asset, a), "Palet resmi bağlandı.");
        }
    } else {
        // Palet numaralari.
        f32 bx = rx, bw = ShDp(34), ty = y;
        for (int i = 1; i <= rows; ++i) {
            if (bx + bw > rx + rw + 0.5f) bx = rx, ty += ShDp(30);
            ShRect b = {bx, ty, bw - ShDp(4), ShDp(26)};
            char num[8];
            snprintf(num, sizeof(num), "%d", i);
            ShFieldSeen(ShId("pal.row", i), b);
            if (ShButton(ShId("pal.row", i), b, num, i == shp.row ? SH_BUTTON_PRIMARY : SH_BUTTON_NORMAL)) shp.row = i, ShPaletteForget();
            bx += bw;
        }
        ty += ShDp(32);
        ShRect add = {rx, ty, ShDp(150), rh}, drop = {rx + ShDp(156), ty, ShDp(120), rh};
        ShFieldSeen(ShId("pal.add", 0), add);
        if (LoRowButton(ShId("pal.add", 0), add, "+ Bundan yeni palet", false)) {
            int row = shp.row;
            ed.error[0] = 0;
            bool ok = EdPaletteAdd(asset, shp.row, &row);
            snprintf(line, sizeof(line), "Palet %d eklendi (%d numaralı paletin kopyası).", row, shp.row);
            ShPaletteSay(ok, line);
            shp.row = row;
            return;
        }
        if (rows > 1) {
            ShFieldSeen(ShId("pal.drop", 0), drop);
            if (LoRowButton(ShId("pal.drop", 0), drop, "Sonuncuyu sil", false)) {
                ed.error[0] = 0;
                ShPaletteSay(EdPaletteDropLast(asset), "Son palet silindi (Ctrl+Z geri alır).");
                return;
            }
        }
        ty += rh + ShDp(8);
        u32 now[MAG_PALETTE_COLORS], from[MAG_PALETTE_COLORS];
        for (int i = 0; i < n; ++i) {
            from[i] = p->pixels[i] & 0xFFFFFF;
            u32 c = p->pixels[(size_t)shp.row * p->width + i];
            now[i] = c >> 24 ? c & 0xFFFFFF : from[i];
        }
        if (color >= 0) { // cizimde tiklanan renk
            int at = -1;
            for (int i = 0; i < n && at < 0; ++i)
                if (from[i] == (u32)color) at = i;
            if (at >= 0) ShPalettePick(at, n);
        }
        int selected = 0;
        for (int i = 0; i < n; ++i) selected += shp.sel[i];
        // Renkler: ust yari cizimin rengi, alt yari yenisi.
        f32 cell = ShDp(28), form = 5 * (rh + ShDp(4)) + ShDp(26);
        int cols = (int)(rw / cell);
        if (cols < 1) cols = 1;
        ShRect grid = {rx, ty, rw, by - ShDp(8) - form - ty};
        f32 content = (f32)((n + cols - 1) / cols) * cell;
        if (content < grid.h) grid.h = content;
        if (ShHover(grid) && shu.in.wheel) shp.scroll -= shu.in.wheel * cell, shu.in.wheel = 0;
        if (shp.scroll > content - grid.h) shp.scroll = content - grid.h;
        if (shp.scroll < 0) shp.scroll = 0;
        for (int i = 0; i < n; ++i) {
            ShRect c = {rx + (f32)(i % cols) * cell, grid.y + (f32)(i / cols) * cell - shp.scroll, cell - ShDp(4), cell - ShDp(4)};
            if (c.y < grid.y - 0.5f || c.y + c.h > grid.y + grid.h + 0.5f) continue;
            ShFieldSeen(ShId("pal.color", i), c);
            if (shp.sel[i]) ShFill((ShRect){c.x - ShDp(2), c.y - ShDp(2), c.w + ShDp(4), c.h + ShDp(4)}, t->accent);
            ShFill(c, from[i]);
            ShFill((ShRect){c.x, c.y + floorf(c.h * 0.4f), c.w, c.h - floorf(c.h * 0.4f)}, now[i]);
            if (from[i] != now[i]) ShFill((ShRect){c.x, c.y + floorf(c.h * 0.4f) - 1, c.w, 2}, 0xFFFFFF);
            if (ShClick(ShId("pal.color", i), c)) ShPalettePick(i, n);
        }
        ty = grid.y + grid.h + ShDp(6);
        snprintf(line, sizeof(line), selected ? "%d renk seçili (Ctrl ya da Shift ile çoğalt)" : "%d renk: hepsi değişir; tek renk için çizime ya da kutuya tıkla", selected ? selected : n);
        ShPvLine((ShRect){rx, ty, rw, ShDp(18)}, 12, t->dim, line);
        ty += ShDp(22);
        if (!shp.base_n || shp.base_row != shp.row) memcpy(shp.base, now, sizeof(now)), shp.base_n = n, shp.base_row = shp.row, shp.hue = shp.sat = shp.val = 0;
        bool write = false;
        if (selected == 1 && shp.pick >= 0 && shp.pick < n) {
            u32 c = now[shp.pick];
            if (ShFieldColor(ShId("pal.pick", 0), (ShRect){rx, ty, rw, rh}, "Yeni renk", &c)) now[shp.pick] = c & 0xFFFFFF, write = true, shp.base_n = 0;
        } else
            ShPvLine((ShRect){rx, ty, rw, rh}, 12, t->dim, "Seçili renkleri birlikte kaydır:");
        ty += rh + ShDp(4);
        bool shift = false;
        shift |= ShFieldNumber(ShId("pal.hue", 0), (ShRect){rx, ty, rw, rh}, "Ton (°)", &shp.hue, -180, 180, 5);
        ty += rh + ShDp(4);
        shift |= ShFieldNumber(ShId("pal.sat", 0), (ShRect){rx, ty, rw, rh}, "Doygunluk %", &shp.sat, -100, 200, 5);
        ty += rh + ShDp(4);
        shift |= ShFieldNumber(ShId("pal.val", 0), (ShRect){rx, ty, rw, rh}, "Parlaklık %", &shp.val, -100, 200, 5);
        ty += rh + ShDp(4);
        int hue = shp.hue, sat = shp.sat, val = shp.val;
        if (shift) {
            for (int i = 0; i < n; ++i)
                if (!selected || shp.sel[i]) now[i] = ShPaletteShift(shp.base[i], hue, sat, val);
            write = true;
        }
        ShRect reset = {rx, ty, ShDp(130), rh}, unlink = {rx + ShDp(136), ty, ShDp(120), rh};
        ShFieldSeen(ShId("pal.reset", 0), reset);
        if (LoRowButton(ShId("pal.reset", 0), reset, "Aslına döndür", false)) {
            for (int i = 0; i < n; ++i)
                if (!selected || shp.sel[i]) now[i] = from[i];
            write = true, shp.base_n = 0, shift = false;
        }
        ShFieldSeen(ShId("pal.unlink", 0), unlink);
        if (LoRowButton(ShId("pal.unlink", 0), unlink, "Paleti ayır", false)) {
            ed.error[0] = 0;
            ShPaletteSay(EdPaletteLink(asset, -1), "Çizim artık paletsiz (palet resmi projede duruyor).");
            return;
        }
        if (write) {
            u32 base[MAG_PALETTE_COLORS];
            bool keep = shift && shp.base_n;
            memcpy(base, shp.base, sizeof(base));
            ed.error[0] = 0;
            ShPaletteSay(EdPaletteWrite(asset, shp.row, now, n), "Yazıldı.");
            shp.revision = ed_revision;
            if (keep) memcpy(shp.base, base, sizeof(base)), shp.base_n = n, shp.hue = hue, shp.sat = sat, shp.val = val;
            return;
        }
        if (shp.missing > 0) {
            snprintf(line, sizeof(line), "Çizimdeki %d yeni rengi palete ekle", shp.missing);
            ShRect grow = {x, by - ShDp(30), left, rh};
            ShFieldSeen(ShId("pal.grow", 0), grow);
            if (LoRowButton(ShId("pal.grow", 0), grow, line, false)) {
                ed.error[0] = 0;
                ShPaletteSay(EdPaletteMissing(asset, true) > 0, "Yeni renkler eklendi: paletlerde şimdilik aynı renkte.");
                return;
            }
        }
        if (shp.use) {
            snprintf(line, sizeof(line), "%.60s bu paleti kullansın (%d)", shp.label, shp.row);
            f32 uw = fminf(ShDp(300), iw * 0.5f);
            ShRect use = {x + iw - uw, by, uw, ShDp(32)};
            ShFieldSeen(ShId("pal.use", 0), use);
            if (ShButton(ShId("pal.use", 0), use, line, SH_BUTTON_PRIMARY)) {
                bool (*fn)(int) = shp.use;
                ed.error[0] = 0;
                if (fn(shp.row)) shp.open = false;
                else ShPaletteSay(false, "");
                return;
            }
            iw -= uw + ShDp(10);
        }
    }
    if (shp.status[0]) ShPvLine((ShRect){x, by, iw, ShDp(32)}, 12, 0xE5C07B, shp.status);
}
