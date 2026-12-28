// Seviye tasarimcisi kolayliklari (Asama 25.4d): her is tek harekette.
//
// Tuval cubugu: izgara, uzaklas/yaklas, olcek yuzdesi, Sigdir (oda tuvale sigar), 1:1, Kamera gorusu (oyuncunun
// basladigi yerde oyunun goruntusu, odanin kamera olcegiyle). Sag panel sekmeleri: Ekle (palet), Gorseller (kucuk resim
// izgarasi: tikla sonra tuvale tikla ya da surukle-birak; nesnenin ustune birakmak gorselini degistirir), Liste (odadaki
// her sey, arama; tiklayinca secer ve tuvali ona getirir). Kisayollar (yazi alani odakta degilken): Delete sil, Ctrl+D
// cogalt, Ctrl+C / Ctrl+V kopyala / yapistir (fare yerine; odalar arasi da), oklar 1 px (Shift ile izgara), R / Shift+R
// 15 derece dondur, F ayna, + / - olcek, 0 sigdir, Esc birak. Explorer'dan PNG birakmak gorseli iceri alir ve oraya koyar.

enum { LO_TAB_ADD, LO_TAB_IMAGES, LO_TAB_LIST, LO_TABS };
static const char* lo_tab_names[LO_TABS] = {"Ekle", "Görseller", "Liste"}; // Gorseller artik altta (LoImages)

// --- Tuval gorunumu -------------------------------------------------------------------------------------------------
static void LoFit(void) {
    ShRect c = lv.canvas_rect;
    if (c.w < 8 || c.h < 8 || !ed.loaded || ed.doc.width < 1 || ed.doc.height < 1) return;
    f32 z = fminf(c.w / (f32)ed.doc.width, c.h / (f32)ed.doc.height) * 0.94f;
    lv.zoom = z < 0.05f ? 0.05f : z > 8 ? 8 : z;
    lv.pan_x = (f32)ed.doc.width * 0.5f - c.w * 0.5f / lv.zoom;
    lv.pan_y = (f32)ed.doc.height * 0.5f - c.h * 0.5f / lv.zoom;
    lv.fit_w = c.w, lv.fit_h = c.h, lv.fit_zoom = lv.zoom, lv.fit_x = lv.pan_x, lv.fit_y = lv.pan_y;
    lv.fit_room_w = ed.doc.width, lv.fit_room_h = ed.doc.height;
}
// Tuvalin ya da odanin boyu degisti (gorseller seridi acildi, genislik yazildi): gorunume dokunulmadiysa oda yine sigar.
static void LoRefit(void) {
    if (lv.fit_w < 8 || lo.drag) return;
    if (lv.fit_w == lv.canvas_rect.w && lv.fit_h == lv.canvas_rect.h && lv.fit_room_w == ed.doc.width && lv.fit_room_h == ed.doc.height) return;
    if (lv.zoom == lv.fit_zoom && lv.pan_x == lv.fit_x && lv.pan_y == lv.fit_y) LoFit();
}
static void LoZoomBy(f32 k) {
    ShRect c = lv.canvas_rect;
    f32 cx = lv.pan_x + c.w * 0.5f / lv.zoom, cy = lv.pan_y + c.h * 0.5f / lv.zoom;
    f32 z = lv.zoom * k;
    lv.zoom = z < 0.05f ? 0.05f : z > 8 ? 8 : z;
    lv.pan_x = cx - c.w * 0.5f / lv.zoom;
    lv.pan_y = cy - c.h * 0.5f / lv.zoom;
}
static void LoCenterOn(f32 x, f32 y) {
    lv.pan_x = x - lv.canvas_rect.w * 0.5f / lv.zoom;
    lv.pan_y = y - lv.canvas_rect.h * 0.5f / lv.zoom;
}
// Kamera gorusu: oyunun goruntusu (960x540) odanin kamera olceginde, oyuncunun basladigi yerde (odaya kirpilir).
static void LoCameraView(f32* x, f32* y, f32* w, f32* h) {
    f32 z = (f32)EdLvRoomValue("camera_zoom", 100) / 100.0f;
    *w = 960.0f / z, *h = 540.0f / z;
    *x = (f32)ed.doc.x + 15 - *w * 0.5f, *y = (f32)ed.doc.y + 20 - *h * 0.5f;
    if (*x + *w > (f32)ed.doc.width) *x = (f32)ed.doc.width - *w;
    if (*y + *h > (f32)ed.doc.height) *y = (f32)ed.doc.height - *h;
    if (*x < 0) *x = 0;
    if (*y < 0) *y = 0;
}
static void LoToolbar(ShRect r) {
    f32 x = r.x, h = r.h, gap = ShDp(4), b = ShDp(26);
    char text[48];
    sprintf_s(text, sizeof(text), lo.snap > 1 ? "Izgara: %d" : "Izgara: kapalı", lo.snap);
    f32 w = ShTextWidth(SH_FONT_BODY, "Izgara: kapalı", 13) + ShDp(20);
    if (x + w <= r.x + r.w && LoRowButton(ShId("lo.snap", 0), (ShRect){x, r.y, w, h}, text, lo.snap > 1))
        lo.snap = lo.snap == 0 ? 8 : lo.snap == 8 ? 16 : lo.snap == 16 ? 32 : 0;
    x += w + gap * 2;
    if (x + b <= r.x + r.w && LoSmallButton(ShId("lo.zout", 0), (ShRect){x, r.y + (h - b) * 0.5f, b, b}, "-")) LoZoomBy(0.8f);
    x += b + gap;
    sprintf_s(text, sizeof(text), "%%%d", (int)(lv.zoom * 100.0f + 0.5f));
    if (x + ShDp(46) <= r.x + r.w) ShPvLine((ShRect){x, r.y, ShDp(46), h}, 12, shu.theme.dim, text);
    x += ShDp(46);
    if (x + b <= r.x + r.w && LoSmallButton(ShId("lo.zin", 0), (ShRect){x, r.y + (h - b) * 0.5f, b, b}, "+")) LoZoomBy(1.25f);
    x += b + gap;
    static const char* labels[3] = {"Sığdır", "1:1", "Kamera görüşü"};
    for (int i = 0; i < 3; ++i) {
        w = ShTextWidth(SH_FONT_BODY, labels[i], 13) + ShDp(20);
        if (x + w > r.x + r.w) break;
        if (LoRowButton(ShId("lo.view", i), (ShRect){x, r.y, w, h}, labels[i], i == 2 && lo.camera_view)) {
            if (i == 0) LoFit();
            if (i == 1) LoZoomBy(1.0f / lv.zoom);
            if (i == 2) lo.camera_view = !lo.camera_view;
        }
        x += w + gap;
    }
}

// --- Gorselden nesne ------------------------------------------------------------------------------------------------
// Gorselin adindan nesne adi kok'u (@image.masa -> masa).
static void LoStem(const char* ref, char* out, size_t cap) {
    const char* dot = strrchr(ref, '.');
    strcpy_s(out, cap, dot ? dot + 1 : ref);
    for (char* c = out; *c; ++c)
        if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_')) *c = '_';
    if (!out[0] || (out[0] >= '0' && out[0] <= '9')) strcpy_s(out, cap, "nesne");
}
// Gorsel tuvale: imlecin oldugu yere gorselin ortasi gelir; kutu gorselin genisliginde ve dorte biri derinliginde.
// Nesnenin ustune birakilirsa o nesnenin gorseli degisir. Donus: nesne sirasi ya da -1.
static int LoPlaceImage(int asset, f32 wx, f32 wy) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_IMAGE) return -1;
    char ref[80];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    EdStructureRefresh();
    EdLvRecords();
    int kind = LO_SEL_NONE, hit = -1;
    LoHitTest(wx, wy, &kind, &hit);
    if (kind == LO_SEL_PROP) { // nesnenin gorseli degisir
        const MagLayoutProp* p = &ed.doc.props[hit];
        if (!EdLvSetProp(hit, p->x, p->y, p->w, p->d, p->color, ref) || !EdLvSave()) {
            LvSetStatus(ed.error);
            return -1;
        }
        LvSetStatus("Nesnenin görseli değişti.");
        lo.sel_kind = LO_SEL_PROP, lo.sel = hit;
        EdSelect(hit);
        return hit;
    }
    const MagImage* im = MagImageAt(MagLoadImage(ref));
    int iw = im ? im->width * mag_pixel_scale : 64, ih = im ? im->height * mag_pixel_scale : 48;
    int w = iw < 8 ? 8 : iw, d = ih / 4 < 8 ? 8 : ih / 4;
    int x = EdLvSnap((int)(wx - (f32)w * 0.5f), lo.snap), y = EdLvSnap((int)(wy + (f32)ih * 0.5f) - d, lo.snap);
    if (x + w > ed.doc.width) x = ed.doc.width - w;
    if (y + d > ed.doc.height) y = ed.doc.height - d;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    int i = EdLvPlaceProp(x + w / 2, y + d / 2);
    if (i < 0 || !EdLvSetProp(i, x, y, w, d, 0xBFA77A, ref)) {
        LvSetStatus(ed.error);
        return -1;
    }
    char stem[32], name[32];
    LoStem(ref, stem, sizeof(stem));
    if (EdLvImageName(stem, name, sizeof(name))) EdLvRename(ed.doc.props[i].name, name);
    if (!EdLvSave()) LvSetStatus(ed.error);
    lo.sel_kind = LO_SEL_PROP, lo.sel = i;
    EdSelect(i);
    LvSetStatus("Görselli nesne yerleşti: köşeden ölçekle, üstteki tutamaçla döndür.");
    return i;
}
// Hazir harita (Tiled .tmx, LDtk .ldtk): gorseli, karo seti ve haritasiyla gelir, acik odaya baglanir.
static bool LoMapFile(const wchar_t* path) {
    const wchar_t* ext = wcsrchr(path, L'.');
    return ext && (!_wcsicmp(ext, L".tmx") || !_wcsicmp(ext, L".ldtk"));
}
static bool LoImportMap(const wchar_t* path) {
    char base[48], name[64], ref[96];
    EdImageName(path, name, sizeof(name));
    snprintf(base, sizeof(base), "%.36s", name);
    for (int k = 2; k < 100; ++k) { // ayni adla once alinmissa _2
        sprintf_s(ref, sizeof(ref), "@tileset.%s", name);
        if (EdFindAsset(ref) < 0) break;
        snprintf(name, sizeof(name), "%s_%d", base, k);
    }
    if (EdDirty()) (void)EdLvSave();
    const int room = ed.asset;
    char text[200];
    if (!EdImportTilemap(path, name)) {
        LvSetStatus(ed.error);
        return false;
    }
    sprintf_s(ref, sizeof(ref), "@tileset.%s", name);
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM)
        snprintf(text, sizeof(text), "Harita alındı (%s): bir oda açıp Karolar'da bu karo setini seç.", ed_ti_file);
    else if (!EdAttachTiles(room, ed_ti_file)) {
        LvSetStatus(ed.error);
        return false;
    } else {
        snprintf(text, sizeof(text), "Harita alındı ve odaya bağlandı: karo seti tileset.%s. Karolar kipinde boyayabilirsin.", name);
        lv.mode = LV_MODE_TILES, lo.fit_pending = true;
    }
    LvSetStatus(text);
    return true;
}
// Explorer'dan dosya: PNG iceri alinir; tuvalin ustune birakildiysa oraya nesne olarak konur.
static bool LoDropFile(const wchar_t* path, f32 sx, f32 sy) {
    const wchar_t* ext = wcsrchr(path, L'.');
    if (LoMapFile(path)) return LoImportMap(path);
    if (!ext || _wcsicmp(ext, L".png")) {
        LvSetStatus("Seviye ekranına PNG görsel ya da Tiled / LDtk haritası bırakılır.");
        return false;
    }
    char name[64];
    EdImageName(path, name, sizeof(name));
    int asset = EdImageSame(path); // ayni resim ikinci kez: yeni dosya degil, yeni nesne
    if (asset < 0) asset = EdImportImageTrimmed(path, name); // nesne: bos tuval kenarlari kirpilir (25.7b)
    if (asset < 0) {
        LvSetStatus(ed.error);
        return false;
    }
    ShRect c = lv.canvas_rect;
    if (lv.mode == LV_MODE_OBJECTS && sx >= c.x && sy >= c.y && sx < c.x + c.w && sy < c.y + c.h)
        return LoPlaceImage(asset, LoWorldX(sx), LoWorldY(sy)) >= 0;
    LvSetStatus("Görsel içeri alındı: Görseller sekmesinden tuvale sürükle.");
    return true;
}

// --- Sag panel: Gorseller ve Liste ----------------------------------------------------------------------------------
// Katmanli sahne (25.7b): ayni tuvaldeki PNG'ler acik odaya yerleri bozulmadan.
static bool EdLvWriteWalls(const MagWallLook* l); // level_inspector.c
static bool LoSceneFiles(const wchar_t* const* paths, int n) {
    int wall = 0, placed = EdSceneImport(paths, n, &wall);
    char text[200];
    if (placed > 0 && wall > 0 && EdWallsOn()) { // boyali duvarin tabani ust duvar olur
        MagWallLook l = EdWallLook();
        if (l.style == MAG_WALL_FLAT) l.side = l.bottom = 16;
        l.top = (f32)wall;
        if (!EdLvWriteWalls(&l) || !EdLvSave()) wall = 0;
    } else
        wall = 0;
    if (placed > 0)
        snprintf(text, sizeof(text), "Katmanlı sahne: %d katman yerleşti (büyükler arkada, çarpışmasız)%s. Ctrl+Z geri alır.", placed,
                 wall ? "; üst duvar boyalı duvarın tabanında" : "");
    LvSetStatus(placed > 0 ? text : ed.error);
    if (placed > 0) lv.mode = LV_MODE_OBJECTS, lo.fit_pending = true;
    return placed > 0;
}
// Birden cok dosya birakildi: ayni olculu PNG'ler katmanli sahne; tek dosya nesne.
static bool LoDropFiles(const wchar_t* const* paths, int n, f32 sx, f32 sy) {
    if (n >= 2) return LoSceneFiles(paths, n);
    return n == 1 && LoDropFile(paths[0], sx, sy);
}
// Gorsel tarayicisi (Unity'nin Project penceresi gibi): rol ekraninin altinda genis serit. Ust satir: arama, ice alma,
// secili gorselin islemleri, kucuk resim boyu; altinda kaydirilan izgara. Tikla: yerlestirme kipi; surukle: tuvale birak.
static int lo_thumb = 100; // kucuk resim boyu dp
static void LoImages(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel);
    r = ShInset(r, 8);
    f32 h = ShDp(28), gap = ShDp(6), x = r.x, y = r.y, right = r.x + r.w;
    // Satir akisi: sigmayan dugme alt satira iner.
#define LO_FLOW(width) \
    do { \
        if (x > r.x && x + (width) > right) x = r.x, y += h + gap; \
    } while (0)
    f32 title_w = ShTextWidth(SH_FONT_BOLD, "Görseller", 13) + ShDp(16);
    ShTextIn(SH_FONT_BOLD, (ShRect){x + ShDp(4), y, title_w, h}, 13, t->text, "Görseller", SH_ALIGN_LEFT);
    x += ShDp(4);
    x += title_w;
    f32 find_w = fminf(ShDp(220), r.w - title_w);
    ShTextBox(ShId("lo.imgfind", 0), (ShRect){x, y, find_w, h}, lo.image_query, sizeof(lo.image_query), "Ara…");
    x += find_w + gap;
    f32 w = ShTextWidth(SH_FONT_BODY, "+ Görsel içeri al", 13) + ShDp(24);
    LO_FLOW(w);
    ShFieldSeen(ShId("lo.imgadd", 0), (ShRect){x, y, w, h});
    if (LoRowButton(ShId("lo.imgadd", 0), (ShRect){x, y, w, h}, "+ Görsel içeri al", false)) lv.want_import = true;
    x += w + gap;
    w = ShTextWidth(SH_FONT_BODY, "+ Katmanlı sahne", 13) + ShDp(24);
    LO_FLOW(w);
    ShFieldSeen(ShId("lo.scene", 0), (ShRect){x, y, w, h});
    if (LoRowButton(ShId("lo.scene", 0), (ShRect){x, y, w, h}, "+ Katmanlı sahne", false)) lv.want_scene = true;
    x += w + gap;
    int sel = lo.img_sel - 1; // img_sel: secili gorsel + 1 (0 yok)
    int user = EdImageSheetUser(sel);
    if (user >= 0) { // karakterin ya da karo setinin sayfasi: dosyayi degistiren dugmeler yok
        char note[200], name[64];
        ShFriendlyName(ed.project.entries[user].id, name, sizeof(name));
        snprintf(note, sizeof(note), "%.60s bunu kare sayfası olarak kullanıyor; dosyası burada değiştirilemez.", name);
        w = fminf(ShTextWidth(SH_FONT_BODY, note, 13) + ShDp(16), r.w);
        LO_FLOW(w);
        ShFieldSeen(ShId("lo.imgsheet", 0), (ShRect){x, y, w, h});
        ShPvLine((ShRect){x, y, w, h}, 13, t->dim, note);
        x += w + gap;
    } else if (sel >= 0 && sel < ed.project.count && ed.project.entries[sel].type == MAG_CONTENT_IMAGE) {
        w = ShTextWidth(SH_FONT_BODY, "Kırp (boş kenar)", 13) + ShDp(24);
        LO_FLOW(w);
        ShRect trim = {x, y, w, h};
        x += w + gap;
        w = ShTextWidth(SH_FONT_BODY, "Parçalara ayır", 13) + ShDp(24);
        LO_FLOW(w);
        ShRect split = {x, y, w, h};
        x += w + gap;
        ShFieldSeen(ShId("lo.imgtrim", 0), trim);
        ShFieldSeen(ShId("lo.imgsplit", 0), split);
        if (LoRowButton(ShId("lo.imgtrim", 0), trim, "Kırp (boş kenar)", false))
            LvSetStatus(EdImageTrim(sel) ? "Boş kenarlar kırpıldı (Ctrl+Z geri alır)." : ed.error);
        if (LoRowButton(ShId("lo.imgsplit", 0), split, "Parçalara ayır", false)) {
            int first = -1, made = EdImageSplit(sel, &first);
            char text[120];
            snprintf(text, sizeof(text), "%d parça ayrı görsel oldu.", made);
            LvSetStatus(made > 0 ? text : ed.error);
            if (made > 0) lo.img_sel = first + 1;
        }
        // Oyun boyu (25.7d): buyuk boyali resim oyunda gorunecegi boya (ekran pikseli) kucultulur.
        static int fit_h = 200;
        w = ShDp(170);
        LO_FLOW(w);
        ShRect num = {x, y, w, h};
        x += w + gap;
        w = ShTextWidth(SH_FONT_BODY, "Dosyayı küçült", 13) + ShDp(24);
        LO_FLOW(w);
        ShRect fit = {x, y, w, h};
        x += w + gap;
        ShFieldSeen(ShId("lo.imgfith", 0), num);
        ShFieldSeen(ShId("lo.imgfit", 0), fit);
        ShFieldNumber(ShId("lo.imgfith", 0), num, "Yeni boy", &fit_h, 8, 2048, 10);
        ShHint(fit, "Görsel dosyasını soldaki boya (piksel) küçültür; dosyanın kendisi değişir. Ctrl+Z geri alır.");
        if (LoRowButton(ShId("lo.imgfit", 0), fit, "Dosyayı küçült", false))
            LvSetStatus(EdImageFit(sel, fit_h) ? "Görsel dosyası küçültüldü (Ctrl+Z geri alır)." : ed.error);
    }
    // Kucuk resim boyu: - +
    LO_FLOW(h * 2 + gap);
    if (LoSmallButton(ShId("lo.thumb", 0), (ShRect){x, y, h, h}, "-")) lo_thumb = lo_thumb > 64 ? lo_thumb - 16 : 64;
    if (LoSmallButton(ShId("lo.thumb", 1), (ShRect){x + h + gap, y, h, h}, "+")) lo_thumb = lo_thumb < 176 ? lo_thumb + 16 : 176;
#undef LO_FLOW
    y += h + gap;
    // Izgara: aramaya uyan gorseller.
    ShRect grid = {r.x, y, r.w, r.y + r.h - y};
    char q[48];
    int qn = 0;
    for (; lo.image_query[qn] && qn < 47; ++qn) q[qn] = (char)tolower((unsigned char)lo.image_query[qn]);
    q[qn] = 0;
    static int list[MAG_CONTENT_LIMIT];
    int n = 0;
    for (int i = 0; i < ed.project.count; ++i) {
        if (ed.project.entries[i].type != MAG_CONTENT_IMAGE) continue;
        if (!qn && (EdImageSheetUser(i) >= 0 || EdImageHelper(i))) continue; // sayfa, palet ve kabarti nesne olmaz; aranirsa cikar
        if (qn) {
            char name[96];
            int k = 0;
            for (; ed.project.entries[i].id[k] && k < 95; ++k) name[k] = (char)tolower((unsigned char)ed.project.entries[i].id[k]);
            name[k] = 0;
            if (!strstr(name, q)) continue;
        }
        list[n++] = i;
    }
    if (!n) {
        ShPvLine((ShRect){grid.x, grid.y, grid.w, ShDp(22)}, 13, t->dim, qn ? "Aramaya uyan görsel yok." : "Projede görsel yok. Explorer'dan buraya ya da tuvale bırak.");
        return;
    }
    f32 cell = ShDp((f32)lo_thumb);
    int cols = (int)(grid.w / cell);
    if (cols < 1) return;
    cell = grid.w / (f32)cols;
    f32 cell_h = fminf(cell, ShDp((f32)lo_thumb) + ShDp(8));
    int rows = (n + cols - 1) / cols, fit = (int)(grid.h / cell_h);
    if (fit < 1) return;
    bool strip = fit == 1; // tek satir sigiyor: yatay serit, teker bir kare kaydirir (satir satir ziplamaz)
    int first, last;
    if (strip) {
        if (ShHover(grid) && shu.in.wheel) lo.image_scroll -= shu.in.wheel > 0 ? 1 : -1;
        if (lo.image_scroll > n - cols) lo.image_scroll = n - cols;
        if (lo.image_scroll < 0) lo.image_scroll = 0;
        if (n > cols) { // yatay kaydirma cubugu
            f32 bar_w = grid.w * (f32)cols / (f32)n, bar_x = grid.x + (grid.w - bar_w) * (f32)lo.image_scroll / (f32)(n - cols);
            ShFillRound((ShRect){bar_x, grid.y + grid.h - ShDp(4), bar_w, ShDp(4)}, 2, t->border);
            cell_h = fminf(cell_h, grid.h - ShDp(6));
        }
        first = lo.image_scroll, last = lo.image_scroll + cols;
    } else {
        if (ShHover(grid) && shu.in.wheel) lo.image_scroll -= shu.in.wheel > 0 ? 1 : -1;
        if (lo.image_scroll > rows - fit) lo.image_scroll = rows - fit;
        if (lo.image_scroll < 0) lo.image_scroll = 0;
        if (rows > fit) { // kaydirma cubugu
            f32 bar_h = grid.h * (f32)fit / (f32)rows, bar_y = grid.y + (grid.h - bar_h) * (f32)lo.image_scroll / (f32)(rows - fit);
            ShFillRound((ShRect){grid.x + grid.w - ShDp(4), bar_y, ShDp(4), bar_h}, 2, t->border);
            grid.w -= ShDp(8);
        }
        first = lo.image_scroll * cols, last = (lo.image_scroll + fit) * cols;
    }
    for (int k = first; k < n && k < last; ++k) {
        int row = strip ? 0 : k / cols - lo.image_scroll, col = strip ? k - first : k % cols, a = list[k];
        ShRect c = {grid.x + (f32)col * cell, grid.y + (f32)row * cell_h, cell - ShDp(6), cell_h - ShDp(6)};
        lo.image_rects[k < 256 ? k : 255] = c;
        uint64_t id = ShId("lo.img", a);
        if (ShHover(c) && shu.in.pressed) {
            shu.active = id;
            lo.img_sel = a + 1; // kirp / parcalara ayir icin secili
            lo.drag_asset = a; // surukle-birak ya da tikla
            lo.drag_from_x = shu.in.mx, lo.drag_from_y = shu.in.my;
        }
        bool on = (lo.place == LO_PLACE_IMAGE && lo.place_arg == a) || lo.img_sel == a + 1;
        ShFillRound(c, 5, on ? t->accent : ShHover(c) ? t->hover : t->border);
        ShFillRound(ShInset(c, 1), 4, t->bg);
        char ref[80];
        sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        ShThumb((ShRect){c.x + ShDp(5), c.y + ShDp(5), c.w - ShDp(10), c.h - ShDp(28)}, ref);
        const char* id_text = strchr(ed.project.entries[a].id, '.');
        ShPvLine((ShRect){c.x + ShDp(5), c.y + c.h - ShDp(21), c.w - ShDp(10), ShDp(18)}, 12, on ? t->text : t->dim, id_text ? id_text + 1 : ref);
    }
}
static void LoImageDrag(void) {
    if (lo.drag_asset < 0) return;
    char ref[80];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[lo.drag_asset].id);
    bool moved = fabsf(shu.in.mx - lo.drag_from_x) + fabsf(shu.in.my - lo.drag_from_y) > ShDp(6);
    if (moved && shu.in.down) // hayalet kucuk resim imlecte
        ShThumb((ShRect){shu.in.mx - ShDp(24), shu.in.my - ShDp(24), ShDp(48), ShDp(48)}, ref);
    if (shu.in.released || !shu.in.down) {
        if (moved && ShHover(lv.canvas_rect))
            LoPlaceImage(lo.drag_asset, LoWorldX(shu.in.mx), LoWorldY(shu.in.my));
        else if (!moved) { // tikla: yerlestirme kipi
            bool on = lo.place == LO_PLACE_IMAGE && lo.place_arg == lo.drag_asset;
            lo.place = on ? LO_PLACE_NONE : LO_PLACE_IMAGE;
            lo.place_arg = lo.drag_asset;
        }
        lo.drag_asset = -1;
    }
}
// Liste: odadaki her sey; arama; tiklayinca sec ve tuvali getir.
static void LoList(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 h = ShDp(26);
    ShTextBox(ShId("lo.find", 0), (ShRect){r.x, r.y, r.w, h}, lo.list_query, sizeof(lo.list_query), "Ara…");
    ShRect body = {r.x, r.y + h + ShDp(6), r.w, r.h - h - ShDp(6)};
    EdStructureRefresh();
    EdLvRecords();
    typedef struct {
        int kind, index;
        char name[48], detail[48];
        f32 x, y;
    } Row;
    enum { ROWS = 2048 }; // nesne, yaratik, alan (256) + kapi + isik/parcacik/kamera/bolme
    static Row rows[ROWS];
    int n = 0;
    rows[n++] = (Row){LO_SEL_START, 0, "Oyuncu", "başlangıç", (f32)ed.doc.x + 15, (f32)ed.doc.y + 20};
    for (int i = 0; i < ed.doc.count && n < ROWS; ++i) {
        const MagLayoutProp* p = &ed.doc.props[i];
        rows[n] = (Row){LO_SEL_PROP, i, "", "nesne", (f32)p->x + (f32)p->w * 0.5f, (f32)p->y + (f32)p->d * 0.5f};
        strcpy_s(rows[n++].name, 48, p->name);
    }
    for (int i = 0; i < ed_spawn_count && n < ROWS; ++i) {
        rows[n] = (Row){LO_SEL_SPAWN, i, "", "yaratık", (f32)ed_spawns[i].x + 15, (f32)ed_spawns[i].y + 6};
        strcpy_s(rows[n++].name, 48, ed_spawns[i].name);
    }
    for (int i = 0; i < ed_area_count && n < ROWS; ++i) {
        rows[n] = (Row){LO_SEL_AREA,
                        i,
                        "",
                        "alan",
                        (f32)ed_areas[i].x + (f32)ed_areas[i].w * 0.5f,
                        (f32)ed_areas[i].y + (f32)ed_areas[i].d * 0.5f};
        strcpy_s(rows[n++].name, 48, ed_areas[i].name);
    }
    for (int i = 0; i < ed_door_count && n < ROWS; ++i) {
        int x, y, w, d;
        EdDoorRect(&ed_doors[i], &ed.doc, &x, &y, &w, &d);
        rows[n] = (Row){LO_SEL_DOOR, i, "", "kapı", (f32)x + (f32)w * 0.5f, (f32)y + (f32)d * 0.5f};
        sprintf_s(rows[n++].name, 48, "%s → %s", ed_sides[ed_doors[i].side], ed_doors[i].target);
    }
    static const char* kinds[5] = {"ışık", "parçacık", "kamera", "ölçek", "duvar"};
    for (int i = 0; i < ed_lv_record_count && n < ROWS; ++i) {
        const EdLvRecord* rec = &ed_lv_records[i];
        if (rec->kind == ED_REC_SET_SCALE) continue;
        rows[n] = (Row){LO_SEL_RECORD,
                        i,
                        "",
                        "",
                        (f32)rec->x + (rec->kind == ED_REC_CAMERA ? (f32)rec->w * 0.5f : 0),
                        (f32)rec->y + (rec->kind == ED_REC_CAMERA ? (f32)rec->h * 0.5f : 0)};
        strcpy_s(rows[n].detail, 48, kinds[rec->kind]);
        strcpy_s(rows[n++].name, 48,
                 rec->kind == ED_REC_LIGHT       ? rec->name
                 : rec->kind == ED_REC_PARTICLES ? rec->preset
                 : rec->kind == ED_REC_PARTITION ? "iç bölme"
                                                 : "bölge");
    }
    char q[48];
    size_t qn = 0;
    for (; lo.list_query[qn] && qn < 47; ++qn) q[qn] = (char)tolower((unsigned char)lo.list_query[qn]);
    q[qn] = 0;
    f32 row_h = ShDp(26);
    int fit = (int)(body.h / row_h), shown = 0, skip = lo.list_scroll;
    if (ShHover(body) && shu.in.wheel) lo.list_scroll -= shu.in.wheel > 0 ? 3 : -3;
    if (lo.list_scroll < 0) lo.list_scroll = 0;
    for (int i = 0; i < n && shown < fit; ++i) {
        char low[48];
        size_t k = 0;
        for (; rows[i].name[k] && k < 47; ++k) low[k] = (char)tolower((unsigned char)rows[i].name[k]);
        low[k] = 0;
        if (q[0] && !strstr(low, q) && !strstr(rows[i].detail, q)) continue;
        if (skip > 0) {
            --skip;
            continue;
        }
        ShRect row = {body.x, body.y + (f32)shown * row_h, body.w, row_h - ShDp(2)};
        bool on = lo.sel_kind == rows[i].kind && lo.sel == rows[i].index;
        if (rows[i].kind == LO_SEL_PROP || rows[i].kind == LO_SEL_SPAWN) { // kilit ve goz (yalniz editorde)
            const int held = EdHeld(rows[i].name), code = rows[i].kind * 10000 + rows[i].index;
            const f32 b = row.h;
            ShRect eye = {row.x + row.w - b, row.y, b, b}, lock = {eye.x - b, row.y, b, b};
            ShFieldSeen(ShId("lo.eye", code), eye);
            ShFieldSeen(ShId("lo.lock", code), lock);
            if (ShButtonIcon(ShId("lo.eye", code), eye, held & ED_HELD_HIDE ? SHI_EYE_OFF : SHI_EYE, NULL, SH_BUTTON_QUIET, (held & ED_HELD_HIDE) != 0))
                (void)EdHold(rows[i].name, ED_HELD_HIDE, !(held & ED_HELD_HIDE));
            if (ShButtonIcon(ShId("lo.lock", code), lock, held & ED_HELD_LOCK ? SHI_LOCK : SHI_UNLOCK, NULL, SH_BUTTON_QUIET, (held & ED_HELD_LOCK) != 0))
                (void)EdHold(rows[i].name, ED_HELD_LOCK, !(held & ED_HELD_LOCK));
            ShHint(eye, "Yalnız editörde gizle: altındakini görmek ve seçmek için. Oyunda görünür.");
            ShHint(lock, "Kilitle: tuvalde tıklayınca seçilmez, yanlışlıkla taşınmaz.");
            row.w -= b * 2 + ShDp(2);
        }
        if (ShListItem(ShId("lo.row", rows[i].kind * 10000 + rows[i].index), row, rows[i].name, rows[i].detail, on)) {
            lo.sel_kind = rows[i].kind;
            lo.sel = rows[i].index;
            if (rows[i].kind == LO_SEL_PROP) EdSelect(rows[i].index);
            LoCenterOn(rows[i].x, rows[i].y);
        }
        ++shown;
    }
    (void)t;
}
static void LoPanelTabs(ShRect r) {
    f32 x = r.x;
    ShFill((ShRect){r.x, r.y + r.h - 1, r.w, 1}, shu.theme.border);
    for (int i = 0; i < LO_TABS; ++i) {
        if (i == LO_TAB_IMAGES) continue; // gorseller altta
        f32 w = ShTabWidth(lo_tab_names[i]);
        if (x + w > r.x + r.w) break;
        if (ShTab(ShId("lo.ptab", i), (ShRect){x, r.y, w, r.h}, lo_tab_names[i], lo.panel_tab == i || (i == LO_TAB_ADD && lo.panel_tab == LO_TAB_IMAGES))) lo.panel_tab = i;
        x += w + ShDp(2);
    }
}

// --- Kopyala, yapistir, cogalt ----------------------------------------------------------------------------------------
// Pano: secilenin satirlari (nesnede nesneye bagli kayitlar da) ve yeri; yapistirmada ad yenilenir.
static struct {
    int kind;
    MagLayoutProp prop;
    char lines[16][512];
    int line_count;
    f32 x, y;
} lo_clip;
static void LoCopy(void) {
    int x, y, w, h;
    if (!LoSelRect(&x, &y, &w, &h)) return;
    lo_clip.kind = lo.sel_kind;
    lo_clip.line_count = 0;
    lo_clip.x = (f32)x + (f32)w * 0.5f, lo_clip.y = (f32)y + (f32)h * 0.5f;
    const char* name = NULL;
    if (lo.sel_kind == LO_SEL_PROP) {
        lo_clip.prop = ed.doc.props[lo.sel];
        name = lo_clip.prop.name;
    } else if (lo.sel_kind == LO_SEL_SPAWN) {
        EdSpawnLine(&ed_spawns[lo.sel], lo_clip.lines[lo_clip.line_count++], 512);
        name = ed_spawns[lo.sel].name;
    } else if (lo.sel_kind == LO_SEL_AREA) {
        EdAreaLine(&ed_areas[lo.sel], lo_clip.lines[lo_clip.line_count++], 512);
        name = ed_areas[lo.sel].name;
    } else if (lo.sel_kind == LO_SEL_RECORD) {
        EdLvRowText(ed_lv_records[lo.sel].row, lo_clip.lines[lo_clip.line_count++], 512);
        if (ed_lv_records[lo.sel].kind == ED_REC_LIGHT) { // isik: tasiyici alan da
            for (int i = 0; i < ed_area_count; ++i)
                if (!strcmp(ed_areas[i].name, ed_lv_records[lo.sel].name)) {
                    lo_clip.kind = LO_SEL_AREA;
                    EdAreaLine(&ed_areas[i], lo_clip.lines[0], 512);
                    EdLvRowText(ed_lv_records[lo.sel].row, lo_clip.lines[lo_clip.line_count++], 512);
                    name = ed_areas[i].name;
                }
        }
    } else {
        lo_clip.kind = LO_SEL_NONE;
        return;
    }
    // Ada bagli kayitlar (on, set, layer, talk, mini, read, hide, savepoint, light, chase).
    if (name)
        for (int r = 0; lo_clip.line_count < 16; ++r) {
            char line[512], copy[512], *words[ED_WORDS];
            if (!EdLvRowText(r, line, sizeof(line))) break;
            int n = EdWords(line, copy, sizeof(copy), words);
            bool ref = n >= 2 && strcmp(words[0], "spawn") && strcmp(words[0], "area") && !strcmp(words[1], name);
            bool dup = false;
            for (int k = 0; k < lo_clip.line_count; ++k) dup = dup || !strcmp(lo_clip.lines[k], line);
            if (ref && !dup) strcpy_s(lo_clip.lines[lo_clip.line_count++], 512, line);
        }
    LvSetStatus("Kopyalandı: Ctrl+V farenin yerine yapıştırır (başka odaya da).");
}
// Satirdaki ilk kelimeden sonra adi yeni adla degistir (k == 1; kovalamada 2. kelime alan adi olabilir).
static void LoRename(const char* line, const char* from, const char* to, char* out, size_t cap) {
    char copy[512], *w[ED_WORDS];
    int n = EdWords(line, copy, sizeof(copy), w);
    size_t at = 0;
    out[0] = 0;
    for (int k = 0; k < n; ++k) {
        int c = sprintf_s(out + at, cap - at, "%s%s", k ? " " : "", k == 1 && !strcmp(w[k], from) ? to : w[k]);
        if (c < 0) return;
        at += (size_t)c;
    }
}
static bool LoPasteAt(f32 cx, f32 cy) {
    if (lo_clip.kind == LO_SEL_NONE || !ed.loaded) return false;
    f32 dx = cx - lo_clip.x, dy = cy - lo_clip.y;
    char name[32], from[32] = "";
    bool ok = true;
    if (lo_clip.kind == LO_SEL_PROP) {
        MagLayoutProp p = lo_clip.prop;
        strcpy_s(from, sizeof(from), p.name);
        char stem[32];
        strcpy_s(stem, sizeof(stem), p.name);
        size_t n = strlen(stem);
        while (n && ((stem[n - 1] >= '0' && stem[n - 1] <= '9') || stem[n - 1] == '_')) stem[--n] = 0;
        if (!n || !EdLvFreeName(stem, name, sizeof(name))) return EdFail("Ad bulunamadı.");
        int i = EdLvPlaceProp(p.x + p.w / 2, p.y + p.d / 2);
        int x = EdLvSnap((int)((f32)p.x + dx), lo.snap), y = EdLvSnap((int)((f32)p.y + dy), lo.snap);
        if (x + p.w > ed.doc.width) x = ed.doc.width - p.w;
        if (y + p.d > ed.doc.height) y = ed.doc.height - p.d;
        ok = i >= 0 && EdLvSetProp(i, x < 0 ? 0 : x, y < 0 ? 0 : y, p.w, p.d, p.color, p.sprite) &&
             EdLvRename(ed.doc.props[i].name, name);
        if (ok) lo.sel_kind = LO_SEL_PROP, lo.sel = i, EdSelect(i);
    }
    for (int k = 0; k < lo_clip.line_count && ok; ++k) {
        char line[512], copy[512], *w[ED_WORDS], moved[640];
        strcpy_s(line, sizeof(line), lo_clip.lines[k]);
        int n = EdWords(line, copy, sizeof(copy), w);
        if (k == 0 && (lo_clip.kind == LO_SEL_SPAWN || lo_clip.kind == LO_SEL_AREA) && n >= 4) { // yeni ad ve yer
            strcpy_s(from, sizeof(from), w[1]);
            char stem[32];
            strcpy_s(stem, sizeof(stem), w[1]);
            size_t m = strlen(stem);
            while (m && ((stem[m - 1] >= '0' && stem[m - 1] <= '9') || stem[m - 1] == '_')) stem[--m] = 0;
            if (!m || !EdLvFreeName(stem, name, sizeof(name))) return EdFail("Ad bulunamadı.");
            int x = EdLvSnap(atoi(w[2]) + (int)dx, lo.snap), y = EdLvSnap(atoi(w[3]) + (int)dy, lo.snap);
            size_t at = (size_t)sprintf_s(moved, sizeof(moved), "%s %s %d %d", w[0], name, x < 0 ? 0 : x, y < 0 ? 0 : y);
            for (int j = 4; j < n; ++j) at += (size_t)sprintf_s(moved + at, sizeof(moved) - at, " %s", w[j]);
            ok = EdLvPutRow(-1, moved);
            continue;
        }
        if (lo_clip.kind == LO_SEL_RECORD && k == 0 && !strncmp(lo_clip.lines[k], "partition ", 10)) { // bolme duvari: noktalar kayar
            int ddx = EdLvSnap((int)dx, lo.snap), ddy = EdLvSnap((int)dy, lo.snap), idx = 0;
            size_t at = (size_t)sprintf_s(moved, sizeof(moved), "partition");
            const char* q = lo_clip.lines[k] + 10;
            char* end = NULL;
            for (long v = strtol(q, &end, 10); end != q && at + 16 < sizeof(moved); q = end, v = strtol(q, &end, 10), ++idx)
                at += (size_t)sprintf_s(moved + at, sizeof(moved) - at, " %d", (int)v + ((idx & 1) ? ddy : ddx));
            ok = EdLvPutRow(-1, moved);
            continue;
        }
        if (lo_clip.kind == LO_SEL_RECORD && k == 0 && n >= 4 && !strcmp(w[0], "particles") && strcmp(w[2], "time")) {
            size_t at = (size_t)sprintf_s(moved, sizeof(moved), "particles %s %d %d", w[1], (int)cx, (int)cy);
            for (int j = 4; j < n; ++j) at += (size_t)sprintf_s(moved + at, sizeof(moved) - at, " %s", w[j]);
            ok = EdLvPutRow(-1, moved);
            continue;
        }
        if (lo_clip.kind == LO_SEL_RECORD && k == 0 && n >= 5 && !strcmp(w[0], "camera")) {
            size_t at = (size_t)sprintf_s(moved, sizeof(moved), "camera %d %d %s %s", (int)(cx - (f32)atoi(w[3]) * 0.5f),
                                          (int)(cy - (f32)atoi(w[4]) * 0.5f), w[3], w[4]);
            for (int j = 5; j < n; ++j) at += (size_t)sprintf_s(moved + at, sizeof(moved) - at, " %s", w[j]);
            ok = EdLvPutRow(-1, moved);
            continue;
        }
        if (from[0] && !strcmp(w[0], "flee")) { // kacis yolu yaratikla birlikte kayar, odadan tasmaz
            size_t at = (size_t)sprintf_s(moved, sizeof(moved), "flee %s %s", name, n > 2 ? w[2] : "220");
            int j = 3, fdx = EdLvSnap((int)dx, lo.snap), fdy = EdLvSnap((int)dy, lo.snap);
            EdStructureRefresh();
            for (; j + 1 < n && strcmp(w[j], "done"); j += 2) {
                int x = atoi(w[j]) + fdx, y = atoi(w[j + 1]) + fdy;
                LoFleeClamp(ed_spawn_count - 1, &x, &y);
                at += (size_t)sprintf_s(moved + at, sizeof(moved) - at, " %d %d", x, y);
            }
            if (j + 1 < n) sprintf_s(moved + at, sizeof(moved) - at, " done %s", w[j + 1]);
            ok = EdLvPutRow(-1, moved);
            continue;
        }
        if (from[0]) {
            LoRename(lo_clip.lines[k], from, name, moved, sizeof(moved));
            ok = EdLvPutRow(-1, moved);
        }
    }
    if (!ok || !EdLvSave()) {
        LvSetStatus(ed.error);
        return false;
    }
    EdStructureRefresh();
    EdLvRecords();
    if (lo_clip.kind == LO_SEL_SPAWN) lo.sel_kind = LO_SEL_SPAWN, lo.sel = ed_spawn_count - 1;
    if (lo_clip.kind == LO_SEL_AREA) lo.sel_kind = LO_SEL_AREA, lo.sel = ed_area_count - 1;
    if (lo_clip.kind == LO_SEL_RECORD) lo.sel_kind = LO_SEL_RECORD, lo.sel = ed_lv_record_count - 1;
    LvSetStatus("Yapıştırıldı.");
    return true;
}
static void LoDuplicate(void) {
    if (lo.sel_kind == LO_SEL_PROP && EdMarkCount() > 1) { // grup: hepsi +16
        if (!EdAdd(true) || !EdLvSave())
            LvSetStatus(ed.error);
        else
            lo.sel = ed.selected;
        return;
    }
    if (lo.sel_kind == LO_SEL_TEMPLATE) {
        ShAskDuplicate(lo.sel);
        return;
    }
    int x, y, w, h;
    if (!LoSelRect(&x, &y, &w, &h) || lo.sel_kind == LO_SEL_DOOR || lo.sel_kind == LO_SEL_START || lo.sel_kind == LO_SEL_ROOM)
        return;
    LoCopy();
    LoPasteAt((f32)x + (f32)w * 0.5f + 16, (f32)y + (f32)h * 0.5f + 16);
}
// Secilenin yerini kaydir (oklar).
static void LoNudge(int dx, int dy) {
    bool ok = true;
    if (lo.sel_kind == LO_SEL_PROP)
        ok = EdMarkCount() > 1 ? EdMoveGroup(dx, dy) : EdMove(lo.sel, ed.doc.props[lo.sel].x + dx, ed.doc.props[lo.sel].y + dy);
    else if (lo.sel_kind == LO_SEL_SPAWN) {
        EdSpawn s = ed_spawns[lo.sel];
        s.x += dx, s.y += dy;
        if (s.resolved) EdSpawnInside(&s);
        ok = EdSetSpawn(lo.sel, &s);
    } else if (lo.sel_kind == LO_SEL_AREA) {
        EdArea a = ed_areas[lo.sel];
        a.x += dx, a.y += dy;
        ok = EdSetArea(lo.sel, &a);
    } else if (lo.sel_kind == LO_SEL_DOOR) {
        EdDoor d = ed_doors[lo.sel];
        d.offset += d.side < 2 ? dy : dx;
        ok = EdSetDoor(lo.sel, &d);
    } else if (lo.sel_kind == LO_SEL_RECORD) {
        EdLvRecord r = ed_lv_records[lo.sel];
        if (r.kind == ED_REC_LIGHT) return;
        r.x += dx, r.y += dy, r.has_pos = true;
        ok = EdLvSetRecord(lo.sel, &r);
    } else if (lo.sel_kind == LO_SEL_START)
        ok = EdLvSetRoomShape(ed.doc.width, ed.doc.height, ed.doc.background, ed.doc.x + dx, ed.doc.y + dy);
    else
        return;
    if (!ok || !EdLvSave()) LvSetStatus(ed.error);
}
// Nesnenin donmesi, aynasi, olcegi (kisayollar ve dugmeler).
static void LoTurn(f32 degrees) {
    if (lo.sel_kind != LO_SEL_PROP) return;
    const char* name = ed.doc.props[lo.sel].name;
    f32 a = EdLvPropValue(name, "rotation", 0) + degrees;
    while (a > 180) a -= 360;
    while (a <= -180) a += 360;
    if (!EdLvSetPropValue(name, "rotation", a, 0) || !EdLvSave()) LvSetStatus(ed.error);
}
static void LoFlip(void) {
    if (lo.sel_kind != LO_SEL_PROP) return;
    const char* name = ed.doc.props[lo.sel].name;
    if (!EdLvSetPropValue(name, "flip", EdLvPropValue(name, "flip", 0) != 0 ? 0.0f : 1.0f, 0) || !EdLvSave())
        LvSetStatus(ed.error);
}
static void LoScaleBy(f32 k) {
    if (lo.sel_kind == LO_SEL_START) { // oyuncu: %5 adim
        LoSetPlayerSize((int)floorf((f32)EdPlayerSize() * k / 5.0f + 0.5f) * 5);
        return;
    }
    if (lo.sel_kind == LO_SEL_SPAWN || lo.sel_kind == LO_SEL_TEMPLATE) { // yaratik ve sablon: %5 adim
        const EdCreature* c = lo.sel_kind == LO_SEL_SPAWN ? EdCreatureOf(lo.sel) : EdTemplateCreature(lo.sel);
        if (c->kind == 2) return;
        int now = EdCreaturePercent(c), next = (int)floorf((f32)now * k / 5.0f + 0.5f) * 5;
        if (next == now) next += k > 1 ? 5 : -5;
        if (lo.sel_kind == LO_SEL_SPAWN)
            LoSetSpawnSize(next);
        else
            LoSetTemplateSize(lo.sel, next);
        return;
    }
    if (lo.sel_kind != LO_SEL_PROP) return;
    const char* name = ed.doc.props[lo.sel].name;
    f32 s = floorf(EdLvPropScale(name) * k * 20.0f + 0.5f) / 20.0f; // %5 adim
    if (!EdLvSetPropScale(name, s) || !EdLvSave()) LvSetStatus(ed.error);
}
// Kisayollar (yazi alani odakta degilken; seviye ekraninin ustundeyken).
static void LoKeys(bool inside) {
    const ShInput* in = &shu.in;
    if (shu.focus || !inside) return;
    if (in->escape) {
        lo.place = LO_PLACE_NONE;
        lo.sel_kind = LO_SEL_NONE;
        lo.sel = -1;
        EdSelect(-1);
    }
    if (in->del) LoDelete();
    if (in->duplicate) LoDuplicate();
    if (in->copy) LoCopy();
    if (in->paste) {
        bool over = ShHover(lv.canvas_rect);
        f32 x = over ? LoWorldX(in->mx) : lo_clip.x + 24, y = over ? LoWorldY(in->my) : lo_clip.y + 24;
        LoPasteAt(x, y);
    }
    int step = in->shift ? (lo.snap > 1 ? lo.snap : 8) : 1;
    if (in->left) LoNudge(-step, 0);
    if (in->right) LoNudge(step, 0);
    if (in->up) LoNudge(0, -step);
    if (in->down_key) LoNudge(0, step);
    for (int i = 0; i < in->char_count; ++i) {
        u32 c = in->chars[i];
        if (c == 'r') LoTurn(15);
        if (c == 'R') LoTurn(-15);
        if (c == 'f' || c == 'F') LoFlip();
        if (c == '+' || c == '=') LoScaleBy(1.1f);
        if (c == '-') LoScaleBy(1.0f / 1.1f);
        if (c == '0') LoFit();
    }
}
