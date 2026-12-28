// Seviye Tasarimcisi ekraninin calisma alani (Asama 25.4a): oda ve tilemap boyama.
//
// Solda oda tuvali (hucreler, izgara, nesnelerin ana hatlari), sagda hep acik tileset paleti ve otomatik doseme kurallari.
// Arac cubugu: firca, dikdortgen, doldur, silgi, damlalik, kural; rastgele boyama; katman. Tuval: sol tik arac, sag tik
// surukleyerek kaydir, tekerlek yakinlastir. Tuslar (tuval ustundeyken): B firca, R dikdortgen, F doldur, E silgi,
// I damlalik, K kural, X rastgele. Her vurus fare birakilinca dosyaya yazilir (tek Geri al adimi, onizleme yenilenir).
// Pencere bilmez: kabuk (shell.c) cagirir, girdi shu.in'den gelir.

enum { LV_BRUSH, LV_RECT, LV_FILL, LV_ERASE, LV_PICK, LV_RULE, LV_TOOLS };
enum { LV_MODE_TILES, LV_MODE_OBJECTS, LV_MODE_WORLD, LV_MODE_RULES, LV_MODE_DATA }; // 25.4b; 25.11 olaylar, veritabani
static const char* lv_tool_names[LV_TOOLS] = {"Fırça", "Dikdörtgen", "Doldur", "Silgi", "Damlalık", "Kural"};
static const char lv_tool_keys[LV_TOOLS] = {'b', 'r', 'f', 'e', 'i', 'k'};
static void LoFit(void); // level_ease.c
static void LoRefit(void);
static struct {
    int tool;
    bool random;
    EdBrush brush;
    short selection[ED_BRUSH_MAX]; // paletten secilen hucreler (kural kumesi)
    int selection_count;
    int pal_c0, pal_r0, pal_c1, pal_r1; // palet secimi (hucre)
    bool pal_drag;
    f32 zoom, pan_x, pan_y; // tuval: dunya noktasi pan, ekran = (dunya - pan) * zoom
    f32 fit_w, fit_h, fit_zoom, fit_x, fit_y; // son LoFit: tuvalin boyu ve verdigi gorunum
    int fit_room_w, fit_room_h;
    bool drag, pan;
    int c0, r0, c1, r1; // arac suruklemesi (hucre)
    f32 pan_mx, pan_my;
    int hover_c, hover_r;
    GameOffscreenBuffer canvas;
    ShRect canvas_rect, palette_rect, pal_img; // son karenin yerlesimi (testler)
    f32 pal_k;
    char status[200];
    int room;
    int mode; // 25.4b: tilemap, nesneler, dunya
    bool plain; // sinematik: izgara cizilmez
    void (*overlay)(void); // tuvalin ustune cizen (nesne kipi)
    bool want_map; // Tiled / LDtk haritasi sec (kabuk)
    bool want_import; // kabuk gorsel iceri alma penceresini acsin (25.4b)
    // 25.4f: katmanlar (duzenlemede gizle, kilit; oyunu etkilemez), palet yakinlastirma/kaydirma, son karolar, kural amaci,
    // kurulum akisi (gorsel, hucre boyu), ses dinleme istegi.
    bool eye_off[MAG_TILE_LAYERS], lock[MAG_TILE_LAYERS];
    f32 detail_scroll, layer_scroll, side_scroll, side_content;
    bool pal_fit, pal_pan;
    f32 pal_ox, pal_oy, pal_mx, pal_my;
    GameOffscreenBuffer pal_buf;
    EdBrush recent[8];
    int recent_count;
    bool rule_wall; // kural araci: duvar (gecilmez) mi zemin mi
    int setup_image, setup_cell, setup_size, setup_set, setup_guess;
    bool setup_more;
    char want_sound[96]; // kabuk sesi calsin (win32_shell.c)
    bool want_scene; // 25.7b: katmanli sahne icin coklu PNG secimi (win32_shell.c)
} lv = {LV_BRUSH, false, {ED_BRUSH_TILE, -1, {0}, 1, 1, 1, false}, {0}, 0, 0, 0, 0, 0, false, 1.0f, .pal_fit = true,
        .setup_image = -1, .setup_set = -1};

static int LvRoom(int selected) {
    if (selected >= 0 && selected < ed.project.count && ed.project.entries[selected].type == MAG_CONTENT_ROOM) return selected;
    if (ed.loaded) {
        int a = EdFindAsset(ed.file);
        if (a >= 0) return a;
    }
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) return i;
    return -1;
}
// Oda degisince ya da dosya degisince belge yeniden okunur.
static void LvEnsure(int room) {
    if (room != ed_paint.room || (!ed_paint.open && lv.room != room)) {
        EdPaintOpen(room);
        lv.room = room;
        lv.pan_x = lv.pan_y = 0;
        memset(lv.eye_off, 0, sizeof(lv.eye_off));
        memset(lv.lock, 0, sizeof(lv.lock));
        lv.pal_fit = true;
        ed.error[0] = 0;
    } else
        EdPaintRefresh();
}
static void LvSetStatus(const char* text) {
    text = text ? EdExplained(text) : ""; // motorun Ingilizce iletisi Turkcesiyle gorunur
    size_t n = strlen(text);
    if (n >= sizeof(lv.status)) // uzun ileti: UTF-8 harfin ortasindan kesilmez
        for (n = sizeof(lv.status) - 1; n && ((unsigned char)text[n] & 0xC0) == 0x80;) --n;
    memcpy(lv.status, text, n);
    lv.status[n] = 0;
}

// --- Arac dugmeleri (dikdortgenlerle simge) -----------------------------------------------------------------------------
static bool LvToolButton(uint64_t id, ShRect r, int tool, bool on) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, shu.active == id ? t->pressed : ShHover(r) ? t->hover : on ? t->accent_soft : t->panel);
    u32 c = on ? t->accent : t->text;
    f32 s = fminf(r.w, r.h) * 0.46f, x = r.x + (r.w - s) * 0.5f, y = r.y + (r.h - s) * 0.5f, k = fmaxf(1, ShDp(1.5f));
    if (tool == LV_BRUSH) { // kalem: capraz basamaklar
        for (int i = 0; i < 5; ++i)
            ShFill((ShRect){x + s * 0.18f * (f32)i, y + s - s * 0.18f * (f32)(i + 1), s * 0.22f, s * 0.22f}, c);
    } else if (tool == LV_RECT) {
        ShFill((ShRect){x, y, s, k}, c);
        ShFill((ShRect){x, y + s - k, s, k}, c);
        ShFill((ShRect){x, y, k, s}, c);
        ShFill((ShRect){x + s - k, y, k, s}, c);
    } else if (tool == LV_FILL) {
        ShFill((ShRect){x, y + s * 0.3f, s * 0.8f, s * 0.7f}, c);
        ShFill((ShRect){x + s * 0.8f, y, s * 0.2f, s * 0.45f}, c);
    } else if (tool == LV_ERASE) {
        ShFill((ShRect){x, y + s * 0.35f, s * 0.5f, s * 0.4f}, c);
        ShFill((ShRect){x + s * 0.5f, y + s * 0.35f, s * 0.5f, k}, c);
        ShFill((ShRect){x + s * 0.5f, y + s * 0.75f - k, s * 0.5f, k}, c);
        ShFill((ShRect){x + s - k, y + s * 0.35f, k, s * 0.4f}, c);
    } else if (tool == LV_PICK) { // arti isareti
        ShFill((ShRect){x + s * 0.5f - k * 0.5f, y, k, s}, c);
        ShFill((ShRect){x, y + s * 0.5f - k * 0.5f, s, k}, c);
        ShFill((ShRect){x + s * 0.35f, y + s * 0.35f, s * 0.3f, s * 0.3f}, c);
    } else if (tool == LV_RULE) { // 3x3 kural izgarasi
        for (int j = 0; j < 3; ++j)
            for (int i = 0; i < 3; ++i)
                if (i == 1 || j == 1) ShFill((ShRect){x + (f32)i * s / 3, y + (f32)j * s / 3, s / 3 - k, s / 3 - k}, c);
    } else { // zar: rastgele
        ShFill((ShRect){x, y, s, k}, c);
        ShFill((ShRect){x, y + s - k, s, k}, c);
        ShFill((ShRect){x, y, k, s}, c);
        ShFill((ShRect){x + s - k, y, k, s}, c);
        ShFill((ShRect){x + s * 0.25f, y + s * 0.25f, s * 0.15f, s * 0.15f}, c);
        ShFill((ShRect){x + s * 0.6f, y + s * 0.6f, s * 0.15f, s * 0.15f}, c);
    }
    return clicked;
}

// --- Tuval ---------------------------------------------------------------------------------------------------------------
static bool LvBuffer(GameOffscreenBuffer* b, int w, int h) {
    if (w < 8 || h < 8) return false;
    if (b->memory && b->width == w && b->height == h) return true;
    void* m = realloc(b->memory, (size_t)w * (size_t)h * 4);
    if (!m) return false;
    *b = (GameOffscreenBuffer){m, w, h, w * 4};
    return true;
}
static void LvCellAt(f32 mx, f32 my, int* c, int* r) {
    const MagTileMap* m = &ed_paint.map;
    f32 wx = (mx - lv.canvas_rect.x) / lv.zoom + lv.pan_x, wy = (my - lv.canvas_rect.y) / lv.zoom + lv.pan_y;
    *c = (int)floorf((wx - m->x) / m->set.size_w);
    *r = (int)floorf((wy - m->y) / m->set.size_h);
}
// Tuvali kendi tamponuna cizer (kirpma kendiliginden), sonra hedefe aktarir.
static void LvDrawCanvas(ShRect r) {
    lv.canvas_rect = r;
    int w = (int)r.w, h = (int)r.h;
    if (!LvBuffer(&lv.canvas, w, h)) return;
    GameOffscreenBuffer* target = shu.target;
    mag_buffer = &lv.canvas;
    MagImageTarget(&lv.canvas);
    Rect(0, 0, (f32)w, (f32)h, 0x111111);
    if (!ed_paint.open) { // tilemap yok: odanin kendisi
        if (ed.loaded)
            Rect(-lv.pan_x * lv.zoom, -lv.pan_y * lv.zoom, (f32)ed.doc.width * lv.zoom, (f32)ed.doc.height * lv.zoom,
                 ed.doc.background); // odanin zemin rengi
    } else {
        const MagTileMap* m = &ed_paint.map;
        f32 sw = m->set.size_w, sh = m->set.size_h, z = lv.zoom;
        // Oda zemini (izgaranin tamami).
        Rect((m->x - lv.pan_x) * z, (m->y - lv.pan_y) * z, (f32)m->columns * sw * z, (f32)m->rows * sh * z, 0x1A1A1A);
        int image = MagTilesSheet(m); // ters haritada ters resim
        const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
        int per_row = im && m->set.cell_w > 0 ? im->width / m->set.cell_w : 0;
        int c0 = (int)floorf((lv.pan_x - m->x) / sw), r0 = (int)floorf((lv.pan_y - m->y) / sh);
        int c1 = (int)floorf((lv.pan_x + (f32)w / z - m->x) / sw), r1 = (int)floorf((lv.pan_y + (f32)h / z - m->y) / sh);
        if (c0 < 0) c0 = 0;
        if (r0 < 0) r0 = 0;
        if (c1 >= m->columns) c1 = m->columns - 1;
        if (r1 >= m->rows) r1 = m->rows - 1;
        for (int i = 0; i < m->layer_count; ++i) {
            const MagTileLayer* l = &m->layers[i];
            if (lv.eye_off[i]) continue; // yalniz duzenlemede gizli (oyunu etkilemez)
            bool dim = i != ed_paint.layer && (l->hidden || l->parallax != 100);
            for (int rr = r0; rr <= r1 && per_row; ++rr)
                for (int cc = c0; cc <= c1; ++cc) {
                    int t = l->cells[rr * m->columns + cc];
                    if (t < 0 || (t / per_row + 1) * m->set.cell_h > im->height) {
                        if (l->hidden && t >= 0)
                            Rect((m->x + (f32)cc * sw - lv.pan_x) * z, (m->y + (f32)rr * sh - lv.pan_y) * z, sw * z, sh * z,
                                 0x5A2A2A);
                        continue;
                    }
                    f32 left = floorf((m->x + (f32)cc * sw - lv.pan_x) * z),
                        right = floorf((m->x + (f32)(cc + 1) * sw - lv.pan_x) * z);
                    f32 top = floorf((m->y + (f32)rr * sh - lv.pan_y) * z),
                        bottom = floorf((m->y + (f32)(rr + 1) * sh - lv.pan_y) * z);
                    if (dim) continue;
                    MagDrawImageScaled(image, (t % per_row) * m->set.cell_w, (t / per_row) * m->set.cell_h, m->set.cell_w,
                                       m->set.cell_h, left, top, (right - left + 0.01f) / (f32)m->set.cell_w,
                                       (bottom - top + 0.01f) / (f32)m->set.cell_h);
                }
        }
        // Izgara (yakinken) ve nesnelerin ana hatlari.
        if (sw * z >= 12 && !lv.plain)
            for (int cc = c0; cc <= c1 + 1; ++cc)
                Rect((m->x + (f32)cc * sw - lv.pan_x) * z, (m->y + (f32)r0 * sh - lv.pan_y) * z, 1, (f32)(r1 - r0 + 1) * sh * z,
                     0x2A2A2A);
        if (sh * z >= 12 && !lv.plain)
            for (int rr = r0; rr <= r1 + 1; ++rr)
                Rect((m->x + (f32)c0 * sw - lv.pan_x) * z, (m->y + (f32)rr * sh - lv.pan_y) * z, (f32)(c1 - c0 + 1) * sw * z, 1,
                     0x2A2A2A);
        if (lv.mode == LV_MODE_TILES && ed.loaded && lv.room >= 0 && !strcmp(ed.file, ed.project.entries[lv.room].file))
            for (int i = 0; i < ed.doc.count; ++i) {
                const MagLayoutProp* p = &ed.doc.props[i];
                f32 x = ((f32)p->x - lv.pan_x) * z, y = ((f32)p->y - lv.pan_y) * z, pw = (f32)p->w * z, pd = (f32)p->d * z;
                Rect(x, y, pw, 1, 0xBFA77A);
                Rect(x, y + pd - 1, pw, 1, 0xBFA77A);
                Rect(x, y, 1, pd, 0xBFA77A);
                Rect(x + pw - 1, y, 1, pd, 0xBFA77A);
            }
        // Uzerine gelinen hucre ya da surukleme dikdortgeni.
        int a0 = lv.drag ? lv.c0 : lv.hover_c, b0 = lv.drag ? lv.r0 : lv.hover_r, a1 = lv.drag ? lv.c1 : lv.hover_c,
            b1 = lv.drag ? lv.r1 : lv.hover_r;
        if (a1 < a0) {
            int t = a0;
            a0 = a1;
            a1 = t;
        }
        if (b1 < b0) {
            int t = b0;
            b0 = b1;
            b1 = t;
        }
        if (lv.tool == LV_BRUSH && !lv.drag && lv.brush.kind == ED_BRUSH_TILE && !lv.random && lv.brush.w > 1) {
            a1 = a0 + lv.brush.w - 1;
            b1 = b0 + lv.brush.h - 1;
        }
        if (lv.mode == LV_MODE_TILES && a0 >= 0 && b0 >= 0 && a0 < m->columns && b0 < m->rows) {
            f32 x = (m->x + (f32)a0 * sw - lv.pan_x) * z, y = (m->y + (f32)b0 * sh - lv.pan_y) * z,
                ww = (f32)(a1 - a0 + 1) * sw * z, hh = (f32)(b1 - b0 + 1) * sh * z;
            u32 col = lv.tool == LV_ERASE ? 0xE06C75 : lv.tool == LV_RULE ? 0x56B6C2 : 0xC9A25F;
            Rect(x, y, ww, 2, col);
            Rect(x, y + hh - 2, ww, 2, col);
            Rect(x, y, 2, hh, col);
            Rect(x + ww - 2, y, 2, hh, col);
        }
    }
    if (lv.overlay) lv.overlay();
    mag_buffer = target;
    MagImageTarget(target);
    // Hedefe kopya.
    for (int j = 0; j < h; ++j) {
        int y = (int)r.y + j;
        if (y < 0 || y >= target->height) continue;
        u32* row = (u32*)((unsigned char*)target->memory + (size_t)y * (size_t)target->pitch);
        const u32* from = (const u32*)lv.canvas.memory + (size_t)j * (size_t)w;
        int x0 = (int)r.x;
        for (int i = 0; i < w; ++i)
            if (x0 + i >= 0 && x0 + i < target->width) row[x0 + i] = from[i];
    }
}
static void LvApplyRelease(void) {
    if (lv.tool == LV_RECT) EdPaintRect(lv.c0, lv.r0, lv.c1, lv.r1, &lv.brush);
    if (lv.tool == LV_PICK) {
        EdPaintPick(lv.c0, lv.r0, lv.c1, lv.r1, &lv.brush);
        lv.random = false;
        lv.tool = LV_BRUSH;
        LvSetStatus("Damlalık: bölge fırçaya alındı (desen).");
    }
    if (lv.tool == LV_RULE) {
        char name[32];
        int k = 1;
        for (;; ++k) {
            sprintf_s(name, sizeof(name), "kural%d", k);
            bool used = false;
            for (int a = 0; a < ed_paint.map.set.auto_count; ++a) used |= !strcmp(ed_paint.map.set.autos[a].name, name);
            if (!used) break;
        }
        int masks = EdPaintRuleFromSample(lv.c0, lv.r0, lv.c1, lv.r1, lv.selection, lv.selection_count, name, lv.rule_wall);
        char text[200];
        if (masks) {
            sprintf_s(text, sizeof(text), "Kural $%s üretildi: örnekte %d/16 komşuluk görüldü, gerisi en yakından. %s.", name,
                      masks, lv.rule_wall ? "Duvar: geçilmez" : "Zemin: üzerinde yürünür");
            lv.brush.kind = ED_BRUSH_GROUP;
            lv.brush.group = ed_paint.map.set.auto_count - 1;
            lv.tool = LV_BRUSH;
        } else
            sprintf_s(text, sizeof(text), "%s", ed.error);
        LvSetStatus(text);
    }
    if (!EdPaintStrokeEnd()) LvSetStatus(ed.error);
}
static void LvCanvasInput(ShRect r) {
    const ShInput* in = &shu.in;
    bool hover = ShHover(r);
    if (hover)
        LvCellAt(in->mx, in->my, &lv.hover_c, &lv.hover_r);
    else
        lv.hover_c = lv.hover_r = -1;
    // Tekerlek: imlecin altindaki nokta yerinde kalacak bicimde yakinlastir.
    if (hover && in->wheel) {
        f32 wx = (in->mx - r.x) / lv.zoom + lv.pan_x, wy = (in->my - r.y) / lv.zoom + lv.pan_y;
        lv.zoom = fminf(8, fmaxf(0.125f, lv.zoom * (in->wheel > 0 ? 1.25f : 0.8f)));
        lv.pan_x = wx - (in->mx - r.x) / lv.zoom;
        lv.pan_y = wy - (in->my - r.y) / lv.zoom;
    }
    // Sag tik suruklemesi: kaydir; surukleme olmadan birakmak menu acar (27.5c: araclar, rastgele, sigdir).
    static f32 rclick_x, rclick_y;
    static bool rclick;
    if (hover && in->rpressed) {
        lv.pan = true;
        lv.pan_mx = in->mx;
        lv.pan_my = in->my;
        rclick = true, rclick_x = in->mx, rclick_y = in->my;
    }
    if (lv.pan) {
        lv.pan_x -= (in->mx - lv.pan_mx) / lv.zoom;
        lv.pan_y -= (in->my - lv.pan_my) / lv.zoom;
        lv.pan_mx = in->mx;
        lv.pan_my = in->my;
        if (fabsf(in->mx - rclick_x) + fabsf(in->my - rclick_y) > ShDp(4)) rclick = false;
        if (!in->rdown) {
            lv.pan = false;
            if (rclick) {
                static char labels[LV_TOOLS + 3][48];
                static const char* items[LV_TOOLS + 3];
                for (int t = 0; t < LV_TOOLS; ++t) {
                    sprintf_s(labels[t], 48, "%s%s\t%c", t == lv.tool ? "✓ " : "", lv_tool_names[t], lv_tool_keys[t] - 32);
                    items[t] = labels[t];
                }
                items[LV_TOOLS] = "-";
                sprintf_s(labels[LV_TOOLS + 1], 48, "%sRastgele boyama\tX", lv.random ? "✓ " : "");
                items[LV_TOOLS + 1] = labels[LV_TOOLS + 1];
                items[LV_TOOLS + 2] = "Odayı sığdır";
                ShFieldMenuOpen(ShId("lv.cmenu", 0), rclick_x, rclick_y, items, LV_TOOLS + 3);
            }
            rclick = false;
        }
    }
    {
        int picked = -1;
        if (ShFieldMenuPicked(ShId("lv.cmenu", 0), &picked)) {
            if (picked >= 0 && picked < LV_TOOLS) lv.tool = picked;
            if (picked == LV_TOOLS + 1) lv.random = !lv.random;
            if (picked == LV_TOOLS + 2) LoFit();
        }
    }
    // Tuslar.
    if (hover && !shu.focus)
        for (int i = 0; i < in->char_count; ++i) {
            u32 ch = in->chars[i] | 32;
            for (int t = 0; t < LV_TOOLS; ++t)
                if (ch == (u32)lv_tool_keys[t]) lv.tool = t;
            if (ch == 'x') lv.random = !lv.random;
        }
    uint64_t id = ShId("lv.canvas", 0);
    bool locked = ed_paint.layer >= 0 && ed_paint.layer < MAG_TILE_LAYERS && lv.lock[ed_paint.layer] && lv.tool != LV_PICK;
    if (hover && in->pressed && locked) {
        LvSetStatus("Bu katman kilitli: katman listesindeki kilidi aç.");
        return;
    }
    if (hover && in->pressed) {
        shu.active = id;
        lv.drag = true;
        lv.c0 = lv.c1 = lv.hover_c;
        lv.r0 = lv.r1 = lv.hover_r;
        EdPaintStrokeBegin();
        EdBrush erase = {ED_BRUSH_ERASE};
        EdBrush brush = lv.brush;
        brush.random = lv.random && brush.kind == ED_BRUSH_TILE;
        if (lv.tool == LV_BRUSH) EdPaintBrush(lv.hover_c, lv.hover_r, &brush);
        if (lv.tool == LV_ERASE) EdPaintBrush(lv.hover_c, lv.hover_r, &erase);
        if (lv.tool == LV_FILL) EdPaintFill(lv.hover_c, lv.hover_r, &brush);
    } else if (lv.drag && shu.active == id && in->down) {
        if (lv.hover_c != lv.c1 || lv.hover_r != lv.r1) {
            EdBrush erase = {ED_BRUSH_ERASE};
            EdBrush brush = lv.brush;
            brush.random = lv.random && brush.kind == ED_BRUSH_TILE;
            if (lv.tool == LV_BRUSH) EdPaintBrush(lv.hover_c, lv.hover_r, &brush);
            if (lv.tool == LV_ERASE) EdPaintBrush(lv.hover_c, lv.hover_r, &erase);
        }
        lv.c1 = lv.hover_c;
        lv.r1 = lv.hover_r;
    }
    if (lv.drag && (in->released || !in->down)) {
        lv.drag = false;
        if (lv.tool == LV_RECT) {
            EdBrush brush = lv.brush;
            brush.random = lv.random && brush.kind == ED_BRUSH_TILE;
            lv.brush.random = brush.random;
            LvApplyRelease();
            lv.brush.random = false;
        } else
            LvApplyRelease();
        if (shu.active == id) shu.active = 0;
    }
}
// Karo, katman ve kural icin ortak gecis turleri (Eksikler 4).
static const int lv_kinds[4] = {0, MAG_TILE_SOLID, MAG_TILE_LOW, MAG_TILE_PIT};
static const char* const lv_kind_names[4] = {"Yürünür", "Duvar (geçilmez)", "Alçak engel (atılınca geçilir)", "Çukur (düşülür)"};
static const char* const lv_kind_help[4] = {
    "Üzerinde yürünür.", "Geçilmez (duvar gibi).", "Alçak engel: yürüyen durur, atılan (Boşluk) üstünden geçer.",
    "Çukur: üstüne yürüyen düşer, hasar alır ve son güvenli yerine döner. Atılırken düşülmez."};
static const char* LvKindName(int kind) {
    return lv_kind_names[kind & MAG_TILE_SOLID ? 1 : kind & MAG_TILE_LOW ? 2 : kind & MAG_TILE_PIT ? 3 : 0];
}

// --- Palet ---------------------------------------------------------------------------------------------------------------
// Tileset gorseli hucre izgarasiyla; tik tek hucre, surukleme bolge (desen ya da rastgele kume). Altinda kurallar ($ad).
static bool LoRowButton(uint64_t id, ShRect r, const char* label, bool on); // level_objects_screen.c
static bool LoSmallButton(uint64_t id, ShRect r, const char* label);
// Dikey akis (25.4f): satirlar sirayla; tamami gorunen satir cizilir, alan kayar (tekerlek).
typedef struct {
    ShRect area;
    f32 y, scroll;
} LvFlow;
static ShRect LvNext(LvFlow* F, f32 h) {
    ShRect r = {F->area.x, F->y - F->scroll, F->area.w, h};
    F->y += h + ShDp(3);
    return r;
}
static bool LvShown(const LvFlow* F, ShRect r) {
    return r.y >= F->area.y - 0.5f && r.y + r.h <= F->area.y + F->area.h + 0.5f;
}
// Simge dugmesi: goz (0; acik = duzenlemede gorunur) ya da kilit (1; acik = kilitli).
static bool LvIconToggle(uint64_t id, ShRect r, int kind, bool on) {
    bool clicked = ShClick(id, r);
    ShFieldSeen(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 4, shu.active == id ? t->pressed : ShHover(r) ? t->hover : kind == 1 && on ? t->accent_soft : t->panel);
    f32 cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f, s = fminf(r.w, r.h) * 0.34f, k = fmaxf(1, ShDp(1.5f));
    if (kind == 0) { // goz: badem ve bebek; kapaliysa soluk ve capraz
        u32 c = on ? t->text : t->dim;
        ShFillRound((ShRect){cx - s, cy - s * 0.55f, 2 * s, s * 1.1f}, s * 0.55f, c);
        ShFillRound((ShRect){cx - s * 0.42f, cy - s * 0.42f, s * 0.84f, s * 0.84f}, s * 0.42f, t->panel);
        ShFillRound((ShRect){cx - s * 0.22f, cy - s * 0.22f, s * 0.44f, s * 0.44f}, s * 0.22f, c);
        if (!on)
            for (int i = -4; i <= 4; ++i) ShFill((ShRect){cx + (f32)i * s * 0.25f - k * 0.5f, cy + (f32)i * s * 0.25f - k * 0.5f, k, k}, 0xE06C75);
    } else { // kilit: govde ve halka
        u32 c = on ? t->accent : t->dim;
        ShFill((ShRect){cx - s * 0.75f, cy - s * 0.05f, s * 1.5f, s * 1.0f}, c);
        ShFill((ShRect){cx - s * 0.5f, cy - s * 0.85f, k, s * 0.8f}, c);
        ShFill((ShRect){cx + s * 0.5f - k, cy - s * 0.85f, k, on ? s * 0.8f : s * 0.4f}, c); // acik kilitte halka kisa
        ShFill((ShRect){cx - s * 0.5f, cy - s * 0.85f, s, k}, c);
    }
    return clicked;
}
// Katman listesi (25.4e, 25.4f): sec; goz (yalniz duzenlemede gizler), kilit (boyamayi engeller), Duvar (gecilmez), Ustte
// (oyuncunun onunde), sil. Uzun liste kayar. Altinda secili katmanin adi ve "Oyunda gizli" (oyunda cizilmez).
// Katmanin "ne zaman var" satirlari (level_living_panel.c; kosul satirlari shell_cond.c'de). y ilerler.
static bool LvLayerWhen(ShRect area, f32* y, f32 row, f32 scroll, char* v, size_t cap);
static int LvWhenRows(const char* v);
static void LvLayers(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    MagTileMap* m = &ed_paint.map;
    f32 row = ShDp(26), y = r.y + ShDp(4);
    static const char* presets[4] = {"+ Zemin", "+ Duvar (geçilmez)", "+ Dekor (üstte)", "+ Boş katman"};
    int picked = -1;
    if (ShFieldChoice(ShId("lv.addlayer", 0), (ShRect){r.x + ShDp(4), y, r.w - ShDp(8), row}, NULL, "+ Katman ekle", presets, 4,
                      &picked) &&
        picked >= 0) {
        static const char* bases[4] = {"zemin", "duvar", "dekor", "katman"};
        char name[32];
        for (int k = 1; k < 100; ++k) {
            if (k == 1)
                strcpy_s(name, sizeof(name), bases[picked]);
            else
                sprintf_s(name, sizeof(name), "%s%d", bases[picked], k);
            bool used = false;
            for (int i = 0; i < m->layer_count; ++i) used = used || !strcmp(m->layers[i].name, name);
            if (!used) break;
        }
        bool ok =
            EdPaintAddLayer(name, picked == 2) && (picked != 1 || EdPaintSetLayer(ed_paint.layer, NULL, MAG_TILE_SOLID, false, false));
        LvSetStatus(ok ? "Katman eklendi: boyamak için seçili." : ed.error);
    }
    y += row + ShDp(4);
    // Liste: kayar (tekerlek).
    const f32 full = row * 3 + ShDp(12) +
                     (ed_paint.layer >= 0 && ed_paint.layer < m->layer_count ? (f32)LvWhenRows(m->layers[ed_paint.layer].when) * (row + ShDp(3)) : 0);
    f32 detail = fminf(full, fmaxf(row * 3 + ShDp(12), r.y + r.h - y - row * 2)), list_h = r.y + r.h - y - detail;
    ShRect list = {r.x, y, r.w, list_h};
    f32 content = (row + ShDp(2)) * (f32)m->layer_count, max_scroll = fmaxf(0, content - list_h);
    if (ShHover(list) && shu.in.wheel) lv.layer_scroll -= (f32)shu.in.wheel * (row + ShDp(2));
    lv.layer_scroll = fminf(fmaxf(lv.layer_scroll, 0), max_scroll);
    for (int i = 0; i < m->layer_count; ++i) {
        f32 ry = y + (f32)i * (row + ShDp(2)) - lv.layer_scroll;
        if (ry < list.y - 0.5f || ry + row > list.y + list.h + 0.5f) continue;
        MagTileLayer* l = &m->layers[i];
        bool on = ed_paint.layer == i;
        f32 icon = ShDp(24), bw[3] = {ShDp(50), ShDp(46), ShDp(22)}, x = r.x + r.w - ShDp(4);
        for (int k = 0; k < 3; ++k) x -= bw[k] + ShDp(2);
        x -= 2 * (icon + ShDp(2));
        ShRect name = {r.x + ShDp(4), ry, x - r.x - ShDp(6), row};
        ShFieldSeen(ShId("lv.layerrow", i), name);
        if (ShClick(ShId("lv.layerrow", i), name)) ed_paint.layer = i;
        ShFillRound(name, 4, on ? t->accent_soft : ShHover(name) ? t->hover : t->panel);
        char label[48];
        snprintf(label, sizeof(label), "%s%s", l->name, l->hidden ? " (oyunda gizli)" : "");
        ShPvLine((ShRect){name.x + ShDp(6), name.y, name.w - ShDp(8), name.h}, 12, on ? t->accent : lv.eye_off[i] ? t->dim : t->text,
                 label);
        x += ShDp(2);
        bool visible = !lv.eye_off[i];
        if (LvIconToggle(ShId("lv.layereye", i), (ShRect){x, ry, icon, row}, 0, visible)) {
            lv.eye_off[i] = visible;
            LvSetStatus(visible ? "Katman yalnız düzenlemede gizlendi (oyunda görünür)." : "Katman yeniden görünüyor.");
        }
        x += icon + ShDp(2);
        if (LvIconToggle(ShId("lv.layerlock", i), (ShRect){x, ry, icon, row}, 1, lv.lock[i])) {
            lv.lock[i] = !lv.lock[i];
            LvSetStatus(lv.lock[i] ? "Katman kilitlendi: üstüne boyanmaz." : "Kilit açıldı.");
        }
        x += icon + ShDp(2);
        const char* labels[3] = {l->kind == MAG_TILE_LOW ? "Alçak" : l->kind == MAG_TILE_PIT ? "Çukur" : "Duvar", "Üstte", "×"};
        static const int flag_of[3] = {0, 1, 3}; // lv.layerflag i*4+k: 0 duvar, 1 ustte, 2 oyunda gizli (asagida), 3 sil
        bool flags[2] = {l->kind != 0, l->above};
        for (int k = 0; k < 3; ++k) {
            ShRect b = {x, ry, bw[k], row};
            x += bw[k] + ShDp(2);
            uint64_t id = ShId("lv.layerflag", i * 4 + flag_of[k]);
            ShFieldSeen(id, b);
            if (!(k < 2 ? LoRowButton(id, b, labels[k], flags[k]) : LoSmallButton(id, b, labels[k]))) continue;
            bool ok = k < 2 ? EdPaintSetLayer(i, NULL, k == 0 ? (l->kind ? 0 : MAG_TILE_SOLID) : l->kind, k == 1 ? !l->above : l->above, l->hidden)
                            : EdPaintDeleteLayer(i);
            if (ok && k == 2) { // silinenin ardindakiler kayar
                for (int j = i; j + 1 < MAG_TILE_LAYERS; ++j) lv.eye_off[j] = lv.eye_off[j + 1], lv.lock[j] = lv.lock[j + 1];
                lv.eye_off[MAG_TILE_LAYERS - 1] = lv.lock[MAG_TILE_LAYERS - 1] = false;
            }
            LvSetStatus(ok ? (k == 0 ? "Duvar: bu katmanın dolu hücreleri geçilmez (alçak engel ve çukur: aşağıdaki Geçiş)."
                              : k == 1 ? "Üstte: oyuncunun önünde çizilir."
                                       : "Katman silindi.")
                           : ed.error);
            return;
        }
    }
    if (max_scroll > 0) { // kaydirma cubugu
        f32 bar_h = list_h * list_h / content;
        ShFillRound((ShRect){r.x + r.w - ShDp(3), list.y + (list_h - bar_h) * lv.layer_scroll / max_scroll, ShDp(2), bar_h}, 1, t->dim);
    }
    y = r.y + r.h - detail + ShDp(4);
    if (ed_paint.layer >= 0 && ed_paint.layer < m->layer_count) { // secilinin adi ve oyundaki gorunurlugu
        const ShRect box = {r.x, y, r.w, detail - ShDp(4)}; // sigmazsa tekerlekle kayar
        const f32 most = fmaxf(0, full - detail);
        if (ShHover(box) && shu.in.wheel) lv.detail_scroll -= (f32)shu.in.wheel * row, shu.in.wheel = 0;
        lv.detail_scroll = fminf(fmaxf(lv.detail_scroll, 0), most);
        y -= lv.detail_scroll;
#define LV_DETAIL_SEEN (y >= box.y - 0.5f && y + row <= box.y + box.h + 0.5f)
        char name[32];
        strcpy_s(name, sizeof(name), m->layers[ed_paint.layer].name);
        MagTileLayer* l = &m->layers[ed_paint.layer];
        if (LV_DETAIL_SEEN && ShFieldText(ShId("lv.layername", 0), (ShRect){r.x + ShDp(4), y, r.w - ShDp(8), row}, "Adı", name, sizeof(name)))
            LvSetStatus(EdPaintSetLayer(ed_paint.layer, name, l->kind, l->above, l->hidden) ? "Katmanın adı değişti."
                                                                                             : ed.error);
        y += row + ShDp(2);
        int pass = -1;
        if (LV_DETAIL_SEEN && ShFieldChoice(ShId("lv.layerkind", 0), (ShRect){r.x + ShDp(4), y, r.w - ShDp(8), row}, "Geçiş", LvKindName(l->kind),
                          lv_kind_names, 4, &pass) &&
            pass >= 0) {
            LvSetStatus(EdPaintSetLayer(ed_paint.layer, NULL, lv_kinds[pass], l->above, l->hidden) ? lv_kind_help[pass] : ed.error);
            return;
        }
        y += row + ShDp(2);
        bool hidden = l->hidden;
        if (LV_DETAIL_SEEN && ShFieldToggle(ShId("lv.layerflag", ed_paint.layer * 4 + 2), (ShRect){r.x + ShDp(4), y, r.w - ShDp(8), row},
                          "Oyunda gizli", &hidden))
            LvSetStatus(EdPaintSetLayer(ed_paint.layer, NULL, l->kind, l->above, hidden)
                            ? (hidden ? "Oyunda gizli: oyunda çizilmez (düzenlemede gizlemek için göz)." : "Oyunda yeniden çizilir.")
                            : ed.error);
        y += row + ShDp(3) + lv.detail_scroll;
        char when[64];
        strcpy_s(when, sizeof(when), l->when);
        if (LvLayerWhen((ShRect){r.x + ShDp(4), box.y, r.w - ShDp(8), box.h}, &y, row, lv.detail_scroll, when, sizeof(when)))
            LvSetStatus(EdPaintLayerWhen(ed_paint.layer, when) ? (when[0] ? "Katman yalnız bu koşul tutarken oyunda var (karosu da, engeli de)." : "Katman her zaman var.")
                                                               : ed.error);
#undef LV_DETAIL_SEEN
    }
}
// Fircanin karolari (tekil, gecerli); kural fircasinda kuralin 16 parcasi.
static int LvBrushTiles(short* out, int cap) {
    const MagTileset* s = &ed_paint.map.set;
    int n = 0;
    if (lv.brush.kind == ED_BRUSH_GROUP && lv.brush.group >= 0 && lv.brush.group < s->auto_count) {
        for (int k = 0; k < 16 && n < cap; ++k) {
            bool seen = false;
            for (int j = 0; j < n; ++j) seen = seen || out[j] == s->autos[lv.brush.group].tiles[k];
            if (!seen) out[n++] = s->autos[lv.brush.group].tiles[k];
        }
    } else if (lv.brush.kind == ED_BRUSH_TILE)
        for (int i = 0; i < lv.brush.count && n < cap; ++i) {
            if (lv.brush.tiles[i] < 0) continue;
            bool seen = false;
            for (int j = 0; j < n; ++j) seen = seen || out[j] == lv.brush.tiles[i];
            if (!seen) out[n++] = lv.brush.tiles[i];
        }
    return n;
}
// Fircayi kucuk resim olarak cizer (desende ilk karo; kuralda ic parca).
static void LvBrushThumb(ShRect r, const EdBrush* b) {
    const MagTileset* s = &ed_paint.map.set;
    int image = MagLoadImage(s->image);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    int t = b->kind == ED_BRUSH_GROUP ? (b->group >= 0 && b->group < s->auto_count ? s->autos[b->group].tiles[15] : -1)
                                      : (b->count ? b->tiles[0] : -1);
    if (!im || t < 0 || s->cell_w < 1) return;
    int per_row = im->width / s->cell_w;
    if (!per_row || (t / per_row + 1) * s->cell_h > im->height) return;
    f32 k = fminf(r.w / (f32)s->cell_w, r.h / (f32)s->cell_h);
    MagDrawImageScaled(image, (t % per_row) * s->cell_w, (t / per_row) * s->cell_h, s->cell_w, s->cell_h,
                       floorf(r.x + (r.w - (f32)s->cell_w * k) * 0.5f), floorf(r.y + (r.h - (f32)s->cell_h * k) * 0.5f), k, k);
}
static void LvRemember(const EdBrush* b) { // son kullanilanlar (en yeni basta, tekrar yok)
    for (int i = 0; i < lv.recent_count; ++i) {
        const EdBrush* o = &lv.recent[i];
        if (o->kind == b->kind && o->group == b->group && o->count == b->count && o->w == b->w &&
            !memcmp(o->tiles, b->tiles, sizeof(short) * (size_t)b->count)) {
            memmove(&lv.recent[1], &lv.recent[0], sizeof(EdBrush) * (size_t)i);
            lv.recent[0] = *b;
            return;
        }
    }
    int n = lv.recent_count < 8 ? lv.recent_count : 7;
    memmove(&lv.recent[1], &lv.recent[0], sizeof(EdBrush) * (size_t)n);
    lv.recent[0] = *b;
    lv.recent_count = n + 1;
}
// Kuralin kosesini kucuk deneme alaninda gosterir: sabit bir sekil, her hucrenin komsu maskesi kuraldan karo secer.
static void LvRuleDemo(ShRect r, int g) {
    static const char* shape[4] = {".####.", "######", "##..##", ".##.#."};
    const MagTileset* s = &ed_paint.map.set;
    int image = MagLoadImage(s->image);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (!im || g < 0 || g >= s->auto_count || s->cell_w < 1) return;
    int per_row = im->width / s->cell_w;
    f32 k = fminf(r.w / (6.0f * (f32)s->cell_w), r.h / (4.0f * (f32)s->cell_h));
    if (k > 1) k = floorf(k);
    f32 cw = (f32)s->cell_w * k, ch = (f32)s->cell_h * k, ox = floorf(r.x + (r.w - 6 * cw) * 0.5f), oy = r.y;
    ShFill((ShRect){ox, oy, 6 * cw, 4 * ch}, 0x111111);
#define LV_IN(x, y) ((x) >= 0 && (x) < 6 && (y) >= 0 && (y) < 4 && shape[y][x] == '#')
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 6; ++x) {
            if (!LV_IN(x, y)) continue;
            int mask = (LV_IN(x, y - 1) ? 1 : 0) | (LV_IN(x + 1, y) ? 2 : 0) | (LV_IN(x, y + 1) ? 4 : 0) | (LV_IN(x - 1, y) ? 8 : 0);
            int t = s->autos[g].tiles[mask];
            if (t < 0 || !per_row || (t / per_row + 1) * s->cell_h > im->height) continue;
            MagDrawImageScaled(image, (t % per_row) * s->cell_w, (t / per_row) * s->cell_h, s->cell_w, s->cell_h, ox + (f32)x * cw,
                               oy + (f32)y * ch, k, k);
        }
#undef LV_IN
}
// Secili karonun zemini: uzerinde yurunur, malzeme, malzemenin adim sesi (dinle).
static void LvTileProps(LvFlow* F) {
    const ShTheme* t = &shu.theme;
    const MagTileset* s = &ed_paint.map.set;
    short tiles[64];
    int n = LvBrushTiles(tiles, 64);
    bool group = lv.brush.kind == ED_BRUSH_GROUP;
    if (!n) return;
    ShRect head = LvNext(F, ShDp(24));
    if (LvShown(F, head)) ShFieldHeader(head, group ? "KURALIN ZEMİNİ" : n > 1 ? "SEÇİLİ KAROLARIN ZEMİNİ" : "KARONUN ZEMİNİ");
    int kind = group ? s->autos[lv.brush.group].kind : s->flags[tiles[0]], pass = -1;
    ShRect r = LvNext(F, ShDp(26));
    if (LvShown(F, r) && ShFieldChoice(ShId("lv.pass", 0), r, "Geçiş", LvKindName(kind), lv_kind_names, 4, &pass) && pass >= 0) {
        bool ok = group ? EdAutoSetKind(lv.brush.group, lv_kinds[pass]) : EdTileSetProps(tiles, n, lv_kinds[pass], NULL);
        LvSetStatus(ok ? lv_kind_help[pass] : ed.error);
        return;
    }
    // Malzeme: hazirlar ve tilesetteki diger adlar.
    const char* items[1 + 8 + MAG_TILE_NAMES];
    const char* values[1 + 8 + MAG_TILE_NAMES];
    int count = 0;
    items[count] = "(yok)", values[count++] = "";
    for (int i = 0; i < 8; ++i) items[count] = ed_floor_names_tr[i], values[count++] = ed_floor_presets[i];
    for (int i = 0; i < s->floor_count; ++i) {
        bool preset = false;
        for (int j = 0; j < 8; ++j) preset = preset || !strcmp(s->floors[i], ed_floor_presets[j]);
        if (!preset) items[count] = s->floors[i], values[count++] = s->floors[i];
    }
    const char* floor = s->floor[tiles[0]] >= 0 ? s->floors[(int)s->floor[tiles[0]]] : "";
    int picked = -1;
    r = LvNext(F, ShDp(26));
    if (LvShown(F, r) && ShFieldChoice(ShId("lv.floor", 0), r, "Malzeme", floor[0] ? EdFloorLabel(floor) : "(yok)", items, count, &picked) &&
        picked >= 0) {
        LvSetStatus(EdTileSetProps(tiles, n, -1, values[picked]) ? "Malzeme yazıldı (adım sesi buna göre çalar)." : ed.error);
        return;
    }
    if (!floor[0]) return;
    // Malzemenin adim sesi (project.mag) ve dinle.
    const char* sounds[64];
    char refs[64][72];
    int sn = 0;
    sounds[sn++] = "(yok)";
    refs[0][0] = 0;
    for (int i = 0; i < ed.project.count && sn < 64; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_SOUND) {
            sprintf_s(refs[sn], 72, "@%s", ed.project.entries[i].id);
            sounds[sn] = refs[sn];
            ++sn;
        }
    const char* now = EdFootstepSound(floor);
    r = LvNext(F, ShDp(26));
    ShRect choice = {r.x, r.y, r.w - ShDp(70), r.h}, play = {r.x + r.w - ShDp(66), r.y, ShDp(66), r.h};
    picked = -1;
    if (LvShown(F, r) &&
        ShFieldChoice(ShId("lv.footstep", 0), choice, "Adım sesi", now[0] ? now : "(yok)", sounds, sn, &picked) && picked >= 0) {
        LvSetStatus(EdSetFootstep(floor, refs[picked]) ? "Adım sesi bağlandı: bu malzemede yürürken çalar." : ed.error);
        return;
    }
    if (LvShown(F, r)) {
        ShFieldSeen(ShId("lv.listen", 0), play);
        if (LoRowButton(ShId("lv.listen", 0), play, "▶ Dinle", false)) {
            if (now[0])
                strcpy_s(lv.want_sound, sizeof(lv.want_sound), now);
            else
                LvSetStatus("Önce bu malzemeye bir adım sesi seç.");
        }
    }
    (void)t;
}
// Palet (25.4f): yakinlasir (tekerlek, - + Sigdir), kayar (sag tik), secili karo buyuk, son kullanilanlar, zemin
// ozellikleri ve kurallar (gecilmez/yurunur, kucuk deneme alani). Gorsel kendi tamponunda cizilir (kirpilir).
static void LvPalette(ShRect r) {
    lv.palette_rect = r;
    const ShTheme* t = &shu.theme;
    const MagTileset* s = &ed_paint.map.set;
    ShFill(r, 0x131313);
    int image = MagLoadImage(s->image);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    f32 y = r.y + ShDp(4);
    if (!im || s->cell_w < 1) {
        ShPvLine((ShRect){r.x + ShDp(6), y, r.w - ShDp(12), ShDp(20)}, 12, t->dim, "Tileset görseli yok");
        return;
    }
    int columns = im->width / s->cell_w, rows = im->height / s->cell_h;
    // Ust satir: yakinlastirma.
    f32 bh = ShDp(24), bx = r.x + ShDp(6);
    const char* zl[3] = {"−", "+", "Sığdır"};
    for (int k = 0; k < 3; ++k) {
        f32 w = k < 2 ? bh : ShDp(54);
        ShRect b = {bx, y, w, bh};
        ShFieldSeen(ShId("lv.palzoom", k), b);
        if (LoSmallButton(ShId("lv.palzoom", k), b, zl[k])) {
            if (k == 2)
                lv.pal_fit = true;
            else {
                f32 cx = lv.pal_img.x + lv.pal_img.w * 0.5f, cy = lv.pal_img.y + lv.pal_img.h * 0.5f, old = lv.pal_k;
                lv.pal_k = fminf(16, fmaxf(0.25f, lv.pal_k * (k ? 1.5f : 1 / 1.5f)));
                lv.pal_ox += (cx - lv.pal_img.x) - (cx - lv.pal_img.x) * lv.pal_k / old;
                lv.pal_oy += (cy - lv.pal_img.y) - (cy - lv.pal_img.y) * lv.pal_k / old;
                lv.pal_fit = false;
            }
        }
        bx += w + ShDp(4);
    }
    char zoom[48];
    snprintf(zoom, sizeof(zoom), "%%%d · %d×%d hücre", (int)(lv.pal_k * 100 + 0.5f), columns, rows);
    ShPvLine((ShRect){bx + ShDp(4), y, r.x + r.w - bx - ShDp(8), bh}, 12, t->dim, zoom);
    y += bh + ShDp(4);
    // Gorsel alani.
    f32 view_h = fminf(fmaxf(r.h * 0.42f, ShDp(90)), ShDp(420));
    ShRect view = {r.x + ShDp(4), y, r.w - ShDp(8), view_h};
    if (lv.pal_fit) {
        f32 k = (view.w - ShDp(4)) / (f32)im->width;
        if (k > 4) k = floorf(k);
        lv.pal_k = k;
        lv.pal_ox = ShDp(2), lv.pal_oy = ShDp(2);
    }
    const ShInput* in = &shu.in;
    if (ShHover(view) && in->wheel) { // imlecin altindaki nokta yerinde kalir
        f32 old = lv.pal_k, mx = in->mx - view.x, my = in->my - view.y;
        lv.pal_k = fminf(16, fmaxf(0.25f, lv.pal_k * (in->wheel > 0 ? 1.25f : 0.8f)));
        lv.pal_ox = mx - (mx - lv.pal_ox) * lv.pal_k / old;
        lv.pal_oy = my - (my - lv.pal_oy) * lv.pal_k / old;
        lv.pal_fit = false;
    }
    if (ShHover(view) && in->rpressed) lv.pal_pan = true, lv.pal_mx = in->mx, lv.pal_my = in->my;
    if (lv.pal_pan) {
        lv.pal_ox += in->mx - lv.pal_mx, lv.pal_oy += in->my - lv.pal_my;
        lv.pal_mx = in->mx, lv.pal_my = in->my;
        lv.pal_fit = false;
        if (!in->rdown) lv.pal_pan = false;
    }
    f32 k = lv.pal_k, iw = (f32)im->width * k, ih = (f32)im->height * k; // gorsel gorunumden tamamen cikmaz
    f32 lo_x = fminf(ShDp(2), view.w - iw - ShDp(2)), hi_x = fmaxf(ShDp(2), view.w - iw - ShDp(2));
    f32 lo_y = fminf(ShDp(2), view.h - ih - ShDp(2)), hi_y = fmaxf(ShDp(2), view.h - ih - ShDp(2));
    lv.pal_ox = fminf(fmaxf(lv.pal_ox, lo_x), hi_x);
    lv.pal_oy = fminf(fmaxf(lv.pal_oy, lo_y), hi_y);
    ShRect img = {view.x + floorf(lv.pal_ox), view.y + floorf(lv.pal_oy), iw, ih};
    lv.pal_img = img;
    f32 cw = (f32)s->cell_w * k, ch = (f32)s->cell_h * k;
    if (LvBuffer(&lv.pal_buf, (int)view.w, (int)view.h)) { // kendi tamponunda: kirpilir
        GameOffscreenBuffer* target = shu.target;
        mag_buffer = &lv.pal_buf;
        MagImageTarget(&lv.pal_buf);
        Rect(0, 0, view.w, view.h, 0x0E0E0E);
        f32 ox = img.x - view.x, oy = img.y - view.y;
        Rect(ox, oy, iw, ih, 0x1A1A1A);
        MagDrawImageScaled(image, 0, 0, im->width, im->height, ox, oy, k, k);
        if (cw >= 10) { // hucre cizgileri
            for (int c = 0; c <= columns; ++c) Rect(ox + (f32)c * cw, oy, 1, ih, 0x303030);
            for (int rr = 0; rr <= rows; ++rr) Rect(ox, oy + (f32)rr * ch, iw, 1, 0x303030);
        }
        int sc0 = lv.pal_c0 < lv.pal_c1 ? lv.pal_c0 : lv.pal_c1, sc1 = lv.pal_c0 < lv.pal_c1 ? lv.pal_c1 : lv.pal_c0;
        int sr0 = lv.pal_r0 < lv.pal_r1 ? lv.pal_r0 : lv.pal_r1, sr1 = lv.pal_r0 < lv.pal_r1 ? lv.pal_r1 : lv.pal_r0;
        if ((lv.brush.kind == ED_BRUSH_TILE && lv.selection_count) || lv.pal_drag) {
            f32 x = ox + (f32)sc0 * cw, yy = oy + (f32)sr0 * ch, w = (f32)(sc1 - sc0 + 1) * cw, h = (f32)(sr1 - sr0 + 1) * ch;
            Rect(x, yy, w, 2, t->accent);
            Rect(x, yy + h - 2, w, 2, t->accent);
            Rect(x, yy, 2, h, t->accent);
            Rect(x + w - 2, yy, 2, h, t->accent);
        }
        mag_buffer = target;
        MagImageTarget(target);
        for (int j = 0; j < (int)view.h; ++j) {
            int ty = (int)view.y + j;
            if (ty < 0 || ty >= target->height) continue;
            u32* row = (u32*)((unsigned char*)target->memory + (size_t)ty * (size_t)target->pitch);
            const u32* from = (const u32*)lv.pal_buf.memory + (size_t)j * (size_t)lv.pal_buf.width;
            for (int i = 0; i < (int)view.w; ++i)
                if ((int)view.x + i >= 0 && (int)view.x + i < target->width) row[(int)view.x + i] = from[i];
        }
    }
    uint64_t id = ShId("lv.palette", 0);
    if (ShHover(view) && ShHover(img) && in->pressed) {
        shu.active = id;
        lv.pal_drag = true;
        lv.pal_c0 = lv.pal_c1 = (int)((in->mx - img.x) / cw);
        lv.pal_r0 = lv.pal_r1 = (int)((in->my - img.y) / ch);
    }
    if (lv.pal_drag && in->down) {
        int c = (int)floorf((in->mx - img.x) / cw), rr = (int)floorf((in->my - img.y) / ch);
        lv.pal_c1 = c < 0 ? 0 : c >= columns ? columns - 1 : c;
        lv.pal_r1 = rr < 0 ? 0 : rr >= rows ? rows - 1 : rr;
    }
    if (lv.pal_drag && (in->released || !in->down)) {
        lv.pal_drag = false;
        if (shu.active == id) shu.active = 0;
        int a0 = lv.pal_c0 < lv.pal_c1 ? lv.pal_c0 : lv.pal_c1, a1 = lv.pal_c0 < lv.pal_c1 ? lv.pal_c1 : lv.pal_c0;
        int b0 = lv.pal_r0 < lv.pal_r1 ? lv.pal_r0 : lv.pal_r1, b1 = lv.pal_r0 < lv.pal_r1 ? lv.pal_r1 : lv.pal_r0;
        memset(&lv.brush, 0, sizeof(lv.brush));
        lv.brush.kind = ED_BRUSH_TILE;
        lv.brush.w = a1 - a0 + 1;
        lv.brush.h = b1 - b0 + 1;
        while (lv.brush.w * lv.brush.h > ED_BRUSH_MAX) --lv.brush.h;
        lv.brush.count = lv.brush.w * lv.brush.h;
        for (int j = 0; j < lv.brush.h; ++j)
            for (int i = 0; i < lv.brush.w; ++i) lv.brush.tiles[j * lv.brush.w + i] = (short)((b0 + j) * columns + a0 + i);
        lv.selection_count = lv.brush.count;
        memcpy(lv.selection, lv.brush.tiles, sizeof(short) * (size_t)lv.brush.count);
        LvRemember(&lv.brush);
        if (lv.tool == LV_ERASE || lv.tool == LV_PICK) lv.tool = LV_BRUSH;
    }
    // Altta kayan akis: secili, son kullanilanlar, zemin, kurallar.
    ShRect below = {r.x + ShDp(6), view.y + view.h + ShDp(6), r.w - ShDp(12), r.y + r.h - view.y - view.h - ShDp(8)};
    if (below.h < ShDp(30)) return;
    if (ShHover(below) && in->wheel) lv.side_scroll -= (f32)in->wheel * ShDp(40);
    lv.side_scroll = fminf(fmaxf(lv.side_scroll, 0), fmaxf(0, lv.side_content - below.h));
    LvFlow F = {below, below.y, lv.side_scroll};
    { // secili: buyuk onizleme
        ShRect row = LvNext(&F, ShDp(56));
        if (LvShown(&F, row)) {
            ShRect box = {row.x, row.y, ShDp(56), ShDp(56)};
            ShFillRound(box, 4, 0x0E0E0E);
            LvBrushThumb(ShInset(box, 4), &lv.brush);
            char info[96];
            if (lv.brush.kind == ED_BRUSH_GROUP && lv.brush.group >= 0 && lv.brush.group < s->auto_count)
                snprintf(info, sizeof(info), "Kural $%s", s->autos[lv.brush.group].name);
            else if (lv.brush.kind == ED_BRUSH_TILE && lv.brush.count > 1)
                snprintf(info, sizeof(info), "Desen %d × %d", lv.brush.w, lv.brush.h);
            else if (lv.brush.kind == ED_BRUSH_TILE && lv.brush.count == 1)
                snprintf(info, sizeof(info), "Karo %d  ·  Sütun %d, satır %d", lv.brush.tiles[0], columns ? lv.brush.tiles[0] % columns : 0,
                         columns ? lv.brush.tiles[0] / columns : 0);
            else
                snprintf(info, sizeof(info), "Paletten karo seç");
            ShPvLine((ShRect){box.x + box.w + ShDp(8), box.y + ShDp(6), row.w - box.w - ShDp(10), ShDp(20)}, 13, t->text, info);
            ShPvLine((ShRect){box.x + box.w + ShDp(8), box.y + ShDp(28), row.w - box.w - ShDp(10), ShDp(20)}, 12, t->dim,
                     lv.random ? "Rastgele boyama açık" : "Tekerlek: yakınlaştır · sağ tık: kaydır");
        }
    }
    if (lv.recent_count) { // son kullanilanlar
        ShRect row = LvNext(&F, ShDp(32));
        if (LvShown(&F, row)) {
            f32 sz = ShDp(30);
            for (int i = 0; i < lv.recent_count && row.x + (f32)(i + 1) * (sz + ShDp(3)) <= row.x + row.w + 0.5f; ++i) {
                ShRect b = {row.x + (f32)i * (sz + ShDp(3)), row.y, sz, sz};
                ShFieldSeen(ShId("lv.recent", i), b);
                if (ShClick(ShId("lv.recent", i), b)) {
                    lv.brush = lv.recent[i];
                    if (lv.brush.kind == ED_BRUSH_TILE && lv.brush.count && columns) { // palet secimi de oraya
                        lv.selection_count = lv.brush.count;
                        memcpy(lv.selection, lv.brush.tiles, sizeof(short) * (size_t)lv.brush.count);
                        lv.pal_c0 = lv.brush.tiles[0] % columns, lv.pal_r0 = lv.brush.tiles[0] / columns;
                        lv.pal_c1 = lv.pal_c0 + lv.brush.w - 1, lv.pal_r1 = lv.pal_r0 + lv.brush.h - 1;
                    }
                    if (lv.tool == LV_ERASE || lv.tool == LV_PICK) lv.tool = LV_BRUSH;
                }
                ShFillRound(b, 4, ShHover(b) ? t->hover : 0x0E0E0E);
                LvBrushThumb(ShInset(b, 3), &lv.recent[i]);
            }
        }
    }
    LvTileProps(&F);
    // Kurallar: sec, gecilmez/yurunur; secili kuralin deneme alani.
    if (s->auto_count) {
        ShRect head = LvNext(&F, ShDp(24));
        if (LvShown(&F, head)) ShFieldHeader(head, "OTOMATİK DÖŞEME KURALLARI");
    }
    for (int a = 0; a < s->auto_count; ++a) {
        ShRect b = LvNext(&F, ShDp(24));
        bool on = lv.brush.kind == ED_BRUSH_GROUP && lv.brush.group == a;
        if (LvShown(&F, b)) {
            ShRect name = {b.x, b.y, b.w - ShDp(78), b.h}, kind = {b.x + b.w - ShDp(74), b.y, ShDp(74), b.h};
            ShFieldSeen(ShId("lv.auto", a), name);
            if (ShClick(ShId("lv.auto", a), name)) {
                lv.brush.kind = ED_BRUSH_GROUP;
                lv.brush.group = a;
                LvRemember(&lv.brush);
                if (lv.tool != LV_BRUSH && lv.tool != LV_RECT && lv.tool != LV_FILL) lv.tool = LV_BRUSH;
            }
            ShFillRound(name, 5, on ? t->accent_soft : ShHover(name) ? t->hover : t->panel);
            char label[48];
            sprintf_s(label, sizeof(label), "$%s", s->autos[a].name);
            ShPvLine((ShRect){name.x + ShDp(8), name.y, name.w - ShDp(12), name.h}, 12, on ? t->accent : t->text, label);
            ShFieldSeen(ShId("lv.autosolid", a), kind);
            if (LoRowButton(ShId("lv.autosolid", a), kind,
                            s->autos[a].kind == MAG_TILE_LOW   ? "Alçak"
                            : s->autos[a].kind == MAG_TILE_PIT ? "Çukur"
                            : s->autos[a].kind                 ? "Geçilmez"
                                                               : "Yürünür",
                            s->autos[a].kind != 0)) {
                LvSetStatus(EdAutoSetKind(a, s->autos[a].kind ? 0 : MAG_TILE_SOLID) ? "Kuralın geçilmezliği değişti." : ed.error);
                return;
            }
        }
        if (on) { // deneme alani: koseler
            ShRect demo = LvNext(&F, fminf(ShDp(96), F.area.w * 4 / 6));
            if (LvShown(&F, demo)) LvRuleDemo(demo, a);
        }
    }
    lv.side_content = F.y - below.y;
}

// --- Ekran ---------------------------------------------------------------------------------------------------------------
// Tilemap yoksa (25.4f): 1) var olan tileset'i sec, ya da 2) gorseli sec, hucre cizgilerini gor, boyu sec (tahmin edilir),
// Uygula: tileset ve tilemap birlikte kurulur. Ozel olculer ve dunyadaki boy Ayrintilar'da.
static void LvCreate(ShRect r, int room) {
    const ShTheme* t = &shu.theme;
    f32 x = r.x + ShDp(8), y = r.y + ShDp(8), w = fminf(r.w - ShDp(16), ShDp(420)), row = ShDp(28);
    ShTextWrap(SH_FONT_BODY, (ShRect){x, y, r.w - ShDp(16), ShDp(40)}, 13, t->dim,
               "Bu odada tilemap yok. Var olan bir tileset seç ya da bir görselden yenisini kur.", 2);
    y += ShDp(44);
    // 1) Var olan tilesetler.
    const char* sets[64];
    int set_of[64], sn = 0;
    for (int i = 0; i < ed.project.count && sn < 64; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_TILESET) set_of[sn] = i, sets[sn++] = ed.project.entries[i].id;
    if (sn) {
        int picked = -1;
        if (lv.setup_set < 0 || lv.setup_set >= ed.project.count || ed.project.entries[lv.setup_set].type != MAG_CONTENT_TILESET)
            lv.setup_set = set_of[0];
        ShFieldHeader((ShRect){x, y, w, row}, "VAR OLAN TILESET");
        y += row;
        if (ShFieldChoice(ShId("lv.setupset", 0), (ShRect){x, y, w, row}, "Tileset", ed.project.entries[lv.setup_set].id, sets, sn,
                          &picked) &&
            picked >= 0)
            lv.setup_set = set_of[picked];
        y += row + ShDp(4);
        ShRect go = {x, y, w, ShDp(34)};
        ShFieldSeen(ShId("lv.create", 0), go);
        if (ShButton(ShId("lv.create", 0), go, "Bu tileset ile tilemap kur", SH_BUTTON_PRIMARY)) {
            char ref[96];
            sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[lv.setup_set].id);
            LvSetStatus(EdPaintCreate(room, ref) ? "Tilemap kuruldu: paletten bir karo seç ve boya." : ed.error);
        }
        y += ShDp(46);
    }
    // 2) Hazir harita: Tiled ya da LDtk.
    ShFieldHeader((ShRect){x, y, w, row}, "HAZIR HARİTA");
    y += row;
    if (LoRowButton(ShId("lv.map", 0), (ShRect){x, y, w, row}, "+ Tiled / LDtk haritası al…", false)) lv.want_map = true;
    ShHint((ShRect){x, y, w, row}, "Tiled (.tmx) ya da LDtk (.ldtk) dosyası: görseli, karo seti ve katmanlarıyla gelir. Dosyayı buraya da bırakabilirsin.");
    y += row + ShDp(8);
    // 3) Gorselden yeni tileset.
    const char* images[200];
    int image_of[200], in = 0;
    for (int i = 0; i < ed.project.count && in < 200; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_IMAGE) image_of[in] = i, images[in++] = ed.project.entries[i].id;
    ShFieldHeader((ShRect){x, y, w, row}, "GÖRSELDEN YENİ TILESET");
    y += row;
    if (!in) {
        ShTextWrap(SH_FONT_BODY, (ShRect){x, y, w, ShDp(40)}, 13, t->text, "Projede görsel yok: önce tileset görselini içeri al.", 2);
        y += ShDp(44);
        if (y + ShDp(40) < r.y + r.h && ShButton(ShId("lv.import", 0), (ShRect){x, y, w, ShDp(34)}, "Görsel içeri al…", SH_BUTTON_PRIMARY))
            lv.want_import = true;
        return;
    }
    bool valid = lv.setup_image >= 0 && lv.setup_image < ed.project.count && ed.project.entries[lv.setup_image].type == MAG_CONTENT_IMAGE;
    int picked = -1;
    if (ShFieldChoice(ShId("lv.setupimage", 0), (ShRect){x, y, w - ShDp(110), row}, "Görsel",
                      valid ? ed.project.entries[lv.setup_image].id : "seç…", images, in, &picked) &&
        picked >= 0)
        lv.setup_image = image_of[picked], lv.setup_cell = 0, valid = true;
    if (ShButton(ShId("lv.import", 0), (ShRect){x + w - ShDp(104), y, ShDp(104), row}, "İçeri al…", SH_BUTTON_QUIET))
        lv.want_import = true;
    y += row + ShDp(6);
    if (!valid) {
        ShPvLine((ShRect){x, y, w, ShDp(20)}, 12, t->dim, "Bir görsel seç: hücre çizgileri üstünde görünür.");
        return;
    }
    char image_ref[96];
    sprintf_s(image_ref, sizeof(image_ref), "@%s", ed.project.entries[lv.setup_image].id);
    int image = MagLoadImage(image_ref);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (!im) {
        ShPvLine((ShRect){x, y, w, ShDp(20)}, 12, 0xE06C75, "Görsel okunamadı.");
        return;
    }
    if (lv.setup_cell <= 0) lv.setup_cell = lv.setup_guess = EdTileSizeGuess(im), lv.setup_size = 0; // gorsel secilince bir kez
    // Hucre boyu: hazirlar (tahmin yildizli).
    static const int sizes[6] = {8, 16, 24, 32, 48, 64};
    int guess = lv.setup_guess;
    f32 bx = x;
    ShPvLine((ShRect){bx, y, ShDp(80), row}, 12, t->dim, "Hücre:");
    bx += ShDp(64);
    for (int k = 0; k < 6; ++k) {
        char label[16];
        snprintf(label, sizeof(label), "%d%s", sizes[k], sizes[k] == guess ? " ★" : "");
        f32 bw = ShTextWidth(SH_FONT_BODY, label, 12) + ShDp(16);
        if (bx + bw > x + w) break;
        ShRect b = {bx, y, bw, row};
        ShFieldSeen(ShId("lv.cell", sizes[k]), b);
        if (LoRowButton(ShId("lv.cell", sizes[k]), b, label, lv.setup_cell == sizes[k])) lv.setup_cell = sizes[k];
        bx += bw + ShDp(4);
    }
    y += row + ShDp(4);
    if (lv.setup_more) { // ozel olcu ve dunyadaki boy
        int cell = lv.setup_cell, size = lv.setup_size ? lv.setup_size : lv.setup_cell <= 16 ? lv.setup_cell * 2 : lv.setup_cell;
        if (ShFieldNumber(ShId("lv.cellcustom", 0), (ShRect){x, y, w, row}, "Özel hücre (px)", &cell, 1, 512, 1)) lv.setup_cell = cell;
        y += row + ShDp(2);
        if (ShFieldNumber(ShId("lv.cellsize", 0), (ShRect){x, y, w, row}, "Oyunda boyu (px)", &size, 1, 1024, 1)) lv.setup_size = size;
        y += row + ShDp(4);
    }
    if (LoRowButton(ShId("lv.setupmore", 0), (ShRect){x, y, ShDp(150), ShDp(24)}, lv.setup_more ? "Ayrıntıları gizle ▾" : "Ayrıntılar ▸",
                    lv.setup_more))
        lv.setup_more = !lv.setup_more;
    y += ShDp(30);
    // Uygula.
    int cell = lv.setup_cell;
    char info[160];
    bool clean = im->width % cell == 0 && im->height % cell == 0;
    snprintf(info, sizeof(info), "%d × %d px → %d × %d hücre%s", im->width, im->height, im->width / cell, im->height / cell,
             clean ? "" : " (görsel hücreye tam bölünmüyor: kenar kesilir)");
    ShPvLine((ShRect){x, y, w, ShDp(20)}, 12, clean ? t->dim : 0xE5C07B, info);
    y += ShDp(24);
    ShRect go = {x, y, w, ShDp(34)};
    ShFieldSeen(ShId("lv.tileset", 0), go);
    if (ShButton(ShId("lv.tileset", 0), go, "Uygula: tileset ve tilemap kur", SH_BUTTON_PRIMARY)) {
        const char* id = ed.project.entries[lv.setup_image].id;
        const char* dot = strchr(id, '.');
        char name[64], ref[96];
        sprintf_s(name, sizeof(name), "%s", dot ? dot + 1 : id);
        int size = lv.setup_size ? lv.setup_size : cell <= 16 ? cell * 2 : cell;
        sprintf_s(ref, sizeof(ref), "@tileset.%s", name);
        int set = EdFindAsset(ref); // ayni gorselden onceden kurulmussa o
        if (set < 0) set = EdNewTileset(lv.setup_image, name, cell, size);
        if (set < 0)
            LvSetStatus(ed.error);
        else {
            sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[set].id);
            LvSetStatus(EdPaintCreate(room, ref) ? "Tileset ve tilemap kuruldu: paletten bir karo seç ve boya." : ed.error);
        }
    }
    y += ShDp(42);
    // Hucre cizgileriyle onizleme (kalan alanda).
    f32 ph = r.y + r.h - y - ShDp(4);
    if (ph < ShDp(60)) return;
    f32 k = fminf(w / (f32)im->width, ph / (f32)im->height);
    if (k > 1) k = floorf(k);
    ShRect pic = {x, y, (f32)im->width * k, (f32)im->height * k};
    ShFill(pic, 0x0E0E0E);
    MagDrawImageScaled(image, 0, 0, im->width, im->height, pic.x, pic.y, k, k);
    if ((f32)cell * k >= 3) {
        for (int c = 0; c <= im->width / cell; ++c) ShFill((ShRect){pic.x + (f32)(c * cell) * k, pic.y, 1, pic.h}, 0xC9A25F);
        for (int rr = 0; rr <= im->height / cell; ++rr) ShFill((ShRect){pic.x, pic.y + (f32)(rr * cell) * k, pic.w, 1}, 0xC9A25F);
    }
}
// Odasiz proje (kart/parti oyunu, 26 Ekim): ne yapilacagi yazar; secili gorsel buyuk gosterilir.
static void LvNoRoom(ShRect r, int selected) {
    const ShTheme* t = &shu.theme;
    ShRect in = ShInset(r, 8);
    f32 y = in.y + ShTextWrap(SH_FONT_BODY, in, 13, t->dim,
                              "Projede oda yok: bu oyun ekranını kodla çiziyor (kart ya da parti oyunu). Oyun sağdaki önizlemede "
                              "oynar; kod Yazılımcı'da, botlar Test'te. Görselleri soldaki listeden seçince burada büyük görünür.",
                              4) + ShDp(10);
    if (selected < 0 || selected >= ed.project.count || ed.project.entries[selected].type != MAG_CONTENT_IMAGE) return;
    int image = MagLoadImage(ed.project.entries[selected].file);
    const MagImage* im = MagImageAt(image);
    if (!im) return;
    char info[160];
    sprintf_s(info, sizeof(info), "%s · %s · %d × %d", ed.project.entries[selected].id, ed.project.entries[selected].file, im->width, im->height);
    ShPvLine((ShRect){in.x, y, in.w, ShDp(20)}, 12, t->text, info);
    y += ShDp(26);
    f32 ph = in.y + in.h - y, k = fminf(in.w / (f32)im->width, ph / (f32)im->height);
    if (k <= 0) return;
    if (k > 1) k = floorf(k);
    ShRect pic = {in.x, y, (f32)im->width * k, (f32)im->height * k};
    ShFill(pic, 0x0E0E0E);
    MagDrawImageScaled(image, 0, 0, im->width, im->height, pic.x, pic.y, k, k);
}
static void LvScreen(ShRect r, int selected) {
    int room = LvRoom(selected);
    if (room < 0) {
        LvNoRoom(r, selected);
        return;
    }
    const ShTheme* t = &shu.theme;
    LvEnsure(room);
    f32 bar = ShDp(34), gap = ShDp(6), status_h = ShDp(22);
    ShRect status = {r.x, r.y + r.h - status_h, r.w, status_h};
    if (shu.in.pressed && !ShHover(status)) lv.status[0] = 0; // tik eski iletiyi siler (bu karenin iletisi kalir)
    if (!ed_paint.open) {
        LvCreate((ShRect){r.x, r.y, r.w, r.h - status_h}, room);
        ShPvLine((ShRect){status.x + ShDp(4), status.y, status.w - ShDp(8), status.h}, 12, t->dim, lv.status);
        return;
    }
    // Arac cubugu.
    f32 x = r.x;
    for (int i = 0; i < LV_TOOLS; ++i) {
        if (LvToolButton(ShId("lv.tool", i), (ShRect){x, r.y, ShDp(30), ShDp(30)}, i, lv.tool == i)) lv.tool = i;
        x += ShDp(32);
    }
    if (LvToolButton(ShId("lv.random", 0), (ShRect){x, r.y, ShDp(30), ShDp(30)}, LV_TOOLS, lv.random)) lv.random = !lv.random;
    x += ShDp(38);
    if (lv.tool == LV_RULE) { // kural araci: once amac (zemin kurali yolu kapatmaz)
        static const char* kinds[2] = {"Zemin kuralı", "Duvar kuralı"};
        for (int k = 0; k < 2; ++k) {
            f32 w = ShTextWidth(SH_FONT_BODY, kinds[k], 12) + ShDp(20);
            ShRect b = {x, r.y + ShDp(2), w, ShDp(26)};
            ShFieldSeen(ShId("lv.rulekind", k), b);
            if (LoRowButton(ShId("lv.rulekind", k), b, kinds[k], lv.rule_wall == (k == 1))) lv.rule_wall = k == 1;
            x += w + ShDp(4);
        }
        x += ShDp(4);
    }
    // Secili katman (katman listesi paletin ustunde, LvLayers).
    f32 rest = r.x + r.w - x;
    if (rest > ShDp(70)) {
        char label[64];
        sprintf_s(label, sizeof(label), "Katman: %s", ed_paint.map.layers[ed_paint.layer].name);
        ShPvLine((ShRect){x + ShDp(4), r.y, fminf(rest, ShDp(220)), ShDp(30)}, 13, t->dim, label);
    }
    // Tuval ve palet.
    f32 body_y = r.y + bar + gap, body_h = r.h - bar - gap - status_h - ShDp(2);
    f32 pal_w = fminf(fmaxf(r.w * 0.40f, ShDp(140)), ShDp(560));
    if (r.w - pal_w - gap < ShDp(80)) pal_w = fmaxf(ShDp(60), r.w - gap - ShDp(80));
    pal_w = ShInnerSplit(1, (ShRect){r.x, body_y, r.w, body_h}, pal_w, gap, true); // kenardan surukle
    ShRect canvas = {r.x, body_y, r.w - pal_w - gap, body_h};
    ShRect palette = {r.x + r.w - pal_w, body_y, pal_w, body_h};
    if (canvas.w > 8 && canvas.h > 8) {
        LvCanvasInput(canvas);
        LvDrawCanvas(canvas);
    }
    if (palette.h > ShDp(120)) { // katmanlar ustte, palet altta
        f32 rows = (f32)(ed_paint.map.layer_count < 5 ? ed_paint.map.layer_count : 5);
        const int chosen = ed_paint.layer;
        const f32 when = chosen >= 0 && chosen < ed_paint.map.layer_count ? (f32)LvWhenRows(ed_paint.map.layers[chosen].when) * ShDp(29) : 0;
        f32 lh = fminf(ShDp(38) + ShDp(28) * rows + ShDp(90) + when, palette.h * 0.5f); // liste + secilinin satirlari + kosulu
        LvLayers((ShRect){palette.x, palette.y, palette.w, lh});
        palette.y += lh + ShDp(6), palette.h -= lh + ShDp(6);
    }
    if (palette.h > ShDp(40)) LvPalette(palette);
    // Oteki yuz: karolar asil odayla ortak.
    if (ed_paint.mirror > 0 && status.w > ShDp(260)) {
        const f32 w = ShTextWidth(SH_FONT_BODY, "Karoları ayır", 12) + ShDp(20);
        ShRect b = {status.x + status.w - w, status.y, w, status.h};
        ShFieldSeen(ShId("lv.detach", 0), b);
        ShHint(b, "Bu odaya kendi karo dosyasını ver: şimdiki hâli kopyalanır, asıl oda artık etkilenmez.");
        if (LoRowButton(ShId("lv.detach", 0), b, "Karoları ayır", false)) LvSetStatus(EdPaintDetach() ? "Karolar ayrıldı: artık yalnız bu oda değişir." : ed.error);
        status.w -= w + ShDp(6);
    }
    // Durum satiri.
    char text[220];
    if (lv.status[0])
        strcpy_s(text, sizeof(text), lv.status);
    else if (ed_paint.mirror > 0)
        strcpy_s(text, sizeof(text), "Öteki yüz: karolar asıl odayla ortak, burada boyanan orada da (ters) değişir.");
    else if (lv.hover_c >= 0)
        sprintf_s(text, sizeof(text), "%s  ·  Hücre %d, %d  ·  Katman: %s", lv_tool_names[lv.tool], lv.hover_c, lv.hover_r,
                  ed_paint.map.layers[ed_paint.layer].name);
    else
        sprintf_s(text, sizeof(text), "%s  ·  Sağ tık: kaydır  ·  Tekerlek: yakınlaştır", lv_tool_names[lv.tool]);
    ShPvLine((ShRect){status.x + ShDp(4), status.y, status.w - ShDp(8), status.h}, 12, lv.status[0] ? 0xE5C07B : t->dim, text);
}
