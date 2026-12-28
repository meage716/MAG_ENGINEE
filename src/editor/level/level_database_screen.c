// Seviye tasarimcisi "Veritabanı" kipi (Asama 25.11c/d): Eşyalar | Şablonlar | Karakterler tabloda (her hucre dosyanin bir
// alani; yaz, sec), satirlarin solunda secim kutusu ve altta toplu duzenleme (secili satirlarin bir sutununa ayni deger),
// yeni satir. Paket sekmesi: icerik sec, bagimliliklarla .magpaket olarak disa aktar ya da paketi ice aktar (dosya
// secimi kabukta: SH_REQ_EXPORT_PACKAGE / SH_REQ_IMPORT_PACKAGE). Model: editor_database.c, editor_packages.c.
static struct {
    int tab; // 0..2 tablo, 3 paket, 4 statlar, 5 yetenekler, 6 bolgeler
    f32 scroll, hscroll;
    bool pick[ED_PACK_LIMIT * 2]; // satir secimi (icerik sirasi; tablo ve paket ayni dizi)
    int bulk_col;
    char bulk_value[MAG_ITEM_ABOUT], new_name[40];
    bool want_export, want_import;
    char status[240];
} ldb = {0};
static int ldb_menu_row = -1; // 27.5b: sag tik menusunun satiri
static void LdbStatus(bool ok, const char* text) { strncpy_s(ldb.status, sizeof(ldb.status), ok ? text : EdExplained(ed.error), _TRUNCATE); }
static bool LdbPicked(int asset) { return asset >= 0 && asset < ED_PACK_LIMIT * 2 && ldb.pick[asset]; }
// Secili satirlar (tablo turunden ya da paket icin hepsi).
static int LdbSelection(int* out, int cap, int table) {
    int n = 0;
    for (int a = 0; a < ed.project.count && a < ED_PACK_LIMIT * 2 && n < cap; ++a)
        if (ldb.pick[a] && (table < 0 || ed.project.entries[a].type == ed_db_tables[table].type)) out[n++] = a;
    return n;
}
// Hucre: secim/basvuru listesi ya da yazi kutusu. Donus: yeni deger yazildi.
static bool LdbCell(int asset, int row, int col, const EdDbColumn* c, ShRect box) {
    char value[MAG_ITEM_ABOUT + 16];
    EdDbGet(asset, c->key, value, sizeof(value));
    uint64_t id = ShId("db.cell", row * 64 + col);
    if (c->kind == 2 || c->kind == 3) {
        static const char* items[200];
        static char refs[200][72];
        int n = 0, picked = -1;
        items[n++] = "(yok)";
        if (c->kind == 2) {
            static char words[16][24];
            char copy[128];
            strcpy_s(copy, sizeof(copy), c->choices);
            char* ctx = NULL;
            for (char* w = strtok_s(copy, " ", &ctx); w && n < 16; w = strtok_s(NULL, " ", &ctx)) strcpy_s(words[n], 24, w), items[n] = words[n], ++n;
        } else {
            MagContentType type = MAG_CONTENT_IMAGE;
            for (int t = 0; t < MAG_CONTENT_TYPES; ++t)
                if (!strcmp(mag_content_types[t], c->choices)) type = (MagContentType)t;
            for (int a = 0; a < ed.project.count && n < 200; ++a)
                if (ed.project.entries[a].type == type && a != asset) snprintf(refs[n], 72, "@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
        }
        if (ShFieldChoice(id, box, "", value[0] ? value : "—", items, n, &picked) && picked >= 0) {
            bool ok = EdDbSet(asset, c->key, picked ? items[picked] : "");
            LdbStatus(ok, "Yazıldı.");
            return ok;
        }
        return false;
    }
    if (ShFieldText(id, box, "", value, sizeof(value))) {
        bool ok = EdDbSet(asset, c->key, value);
        LdbStatus(ok, "Yazıldı.");
        return ok;
    }
    return false;
}
static void LdbTable(ShRect r, int table, int* selected) {
    const ShTheme* t = &shu.theme;
    const EdDbTable* tb = &ed_db_tables[table];
    static int rows[256];
    int n = EdDbRows(table, rows, 256);
    {
        int picked = -1;
        if (ShFieldMenuPicked(ShId("db.menu", 0), &picked) && ldb_menu_row >= 0 && ldb_menu_row < ed.project.count) {
            if (picked == 0) ShAskRename(ldb_menu_row);
            if (picked == 1) ShAskDuplicate(ldb_menu_row);
            if (picked == 2) ShAskDelete(ldb_menu_row);
        }
        bool row_sel = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == tb->type;
        if (row_sel && shu.focus == 0 && !shf.popup && ShHover(r)) { // satir kisayollari
            if (shu.in.del) ShAskDelete(*selected);
            if (shu.in.f2) ShAskRename(*selected);
            if (shu.in.duplicate) ShAskDuplicate(*selected);
            shu.in.del = shu.in.f2 = shu.in.duplicate = false;
        }
    }
    // Sutun genislikleri: dp; sigmazsa yatay kaydirma (Shift+teker).
    f32 idw = ShDp(150), check = ShDp(26), total = check + idw;
    for (int c = 0; c < tb->count; ++c) total += ShDp((f32)tb->columns[c].width) + ShDp(4);
    f32 bottom = ShDp(64), rh = ShDp(28);
    ShRect grid = {r.x, r.y, r.w, r.h - bottom};
    ShFillRound(grid, 6, t->panel_alt);
    if (ShHover(grid) && shu.in.wheel) {
        if (shu.in.shift)
            ldb.hscroll -= shu.in.wheel * ShDp(80);
        else
            ldb.scroll -= shu.in.wheel * ShDp(60);
    }
    f32 max_h = total - grid.w + ShDp(12);
    if (ldb.hscroll > max_h) ldb.hscroll = max_h;
    if (ldb.hscroll < 0) ldb.hscroll = 0;
    f32 max_v = (f32)(n + 1) * (rh + ShDp(2)) - grid.h + ShDp(12);
    if (ldb.scroll > max_v) ldb.scroll = max_v;
    if (ldb.scroll < 0) ldb.scroll = 0;
    f32 x0 = grid.x + ShDp(6) - ldb.hscroll, y = grid.y + ShDp(6);
    // Baslik.
    {
        f32 x = x0 + check;
        ShPvLine((ShRect){x, y, idw, rh}, 12, t->dim, "Kimlik");
        x += idw;
        for (int c = 0; c < tb->count; ++c) {
            f32 w = ShDp((f32)tb->columns[c].width);
            if (x + w > grid.x && x < grid.x + grid.w) ShPvLine((ShRect){x + ShDp(4), y, w - ShDp(4), rh}, 12, t->dim, tb->columns[c].label);
            x += w + ShDp(4);
        }
        y += rh + ShDp(2);
    }
    ShFill((ShRect){grid.x + ShDp(4), y - ShDp(2), grid.w - ShDp(8), 1}, t->border);
    for (int i = 0; i < n; ++i) {
        f32 ry = y + (f32)i * (rh + ShDp(2)) - ldb.scroll;
        if (ry < y || ry + rh > grid.y + grid.h - ShDp(4)) continue;
        int a = rows[i];
        f32 x = x0;
        ShRect box = {x, ry + ShDp(4), ShDp(20), ShDp(20)};
        ShFieldSeen(ShId("db.pick", i), box);
        if (x + check <= grid.x + grid.w && box.x >= grid.x && ShClick(ShId("db.pick", i), box) && a < ED_PACK_LIMIT * 2) ldb.pick[a] = !ldb.pick[a];
        if (box.x >= grid.x) {
            ShFillRound(box, 4, LdbPicked(a) ? t->accent : t->border);
            ShFillRound(ShInset(box, 2), 3, LdbPicked(a) ? t->accent : t->bg);
        }
        x += check;
        ShRect idr = {x, ry, idw - ShDp(6), rh};
        if (idr.x >= grid.x - 1) {
            bool on = *selected == a;
            if (on) ShFillRound(idr, 4, StMix(t->accent, t->panel, 0.7f));
            ShPvLine((ShRect){idr.x + ShDp(4), idr.y, idr.w - ShDp(4), idr.h}, 12, t->text, ed.project.entries[a].id);
            if (ShClick(ShId("db.row", i), idr)) *selected = a;
            if (ShHover(idr) && shu.in.rpressed) { // 27.5b: sag tik satir menusu
                static const char* items[3] = {"Yeniden adlandır   F2", "Çoğalt   Ctrl+D", "Sil   Delete"};
                *selected = a;
                ldb_menu_row = a;
                ShFieldMenuOpen(ShId("db.menu", 0), shu.in.mx, shu.in.my, items, 3);
                shu.in.rpressed = false;
            }
        }
        x += idw;
        for (int c = 0; c < tb->count; ++c) {
            f32 w = ShDp((f32)tb->columns[c].width);
            ShRect cell = {x, ry + ShDp(1), w, rh - ShDp(2)};
            if (cell.x >= grid.x && cell.x + cell.w <= grid.x + grid.w && LdbCell(a, i, c, &tb->columns[c], cell)) return;
            x += w + ShDp(4);
        }
    }
    if (!n) ShTextWrap(SH_FONT_BODY, ShInset((ShRect){grid.x, y, grid.w, rh * 2}, 8), 13, t->dim, "Bu tabloda satır yok: aşağıdan yeni ekle.", 2);
    // Alt: toplu duzenleme ve yeni satir.
    f32 by = r.y + r.h - bottom + ShDp(6);
    static int picked_rows[256];
    int pc = LdbSelection(picked_rows, 256, table);
    static const char* labels[64];
    for (int c = 0; c < tb->count; ++c) labels[c] = tb->columns[c].label;
    if (ldb.bulk_col < 0 || ldb.bulk_col >= tb->count) ldb.bulk_col = 0;
    char info[64];
    snprintf(info, sizeof(info), "Seçili: %d", pc);
    ShPvLine((ShRect){r.x, by, ShDp(80), rh}, 12, pc ? t->text : t->dim, info);
    f32 x = r.x + ShDp(84);
    int picked = -1;
    if (ShFieldChoice(ShId("db.bcol", 0), (ShRect){x, by, ShDp(150), rh}, "", labels[ldb.bulk_col], labels, tb->count, &picked) && picked >= 0)
        ldb.bulk_col = picked;
    x += ShDp(154);
    ShFieldText(ShId("db.bval", 0), (ShRect){x, by, ShDp(150), rh}, "", ldb.bulk_value, sizeof(ldb.bulk_value));
    x += ShDp(154);
    ShRect apply = {x, by, ShDp(150), rh};
    ShFieldSeen(ShId("db.bapply", 0), apply);
    if (LoRowButton(ShId("db.bapply", 0), apply, "Seçilenlere uygula", false)) {
        int k = pc ? EdDbSetMany(picked_rows, pc, tb->columns[ldb.bulk_col].key, ldb.bulk_value) : (EdFail("Önce satır seç (soldaki kutular)."), -1);
        char m[96];
        snprintf(m, sizeof(m), "%d satır değişti.", k);
        LdbStatus(k >= 0, m);
    }
    x += ShDp(160);
    if (x + ShDp(250) <= r.x + r.w) {
        ShFieldText(ShId("db.nname", 0), (ShRect){x, by, ShDp(140), rh}, "", ldb.new_name, sizeof(ldb.new_name));
        ShRect add = {x + ShDp(144), by, ShDp(100), rh};
        ShFieldSeen(ShId("db.new", 0), add);
        if (LoRowButton(ShId("db.new", 0), add, "+ Yeni", false)) {
            int a = EdDbNew(table, ldb.new_name);
            if (a >= 0) *selected = a, ldb.new_name[0] = 0;
            LdbStatus(a >= 0, "Yeni satır eklendi.");
        }
        bool row_sel = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == tb->type;
        ShRect del = {x + ShDp(250), by, ShDp(90), rh};
        if (row_sel && del.x + del.w <= r.x + r.w && LoRowButton(ShId("db.del", 0), del, "Sil", false)) ShAskDelete(*selected);
    }
    ShPvLine((ShRect){r.x, by + rh + ShDp(4), r.w, ShDp(20)}, 12, ldb.status[0] ? 0xE5C07B : t->dim,
             ldb.status[0] ? ldb.status : "Hücreye tıkla, yaz, Enter. Sol kutularla satır seç, toplu değiştir. Shift+teker yatay kaydırır.");
}
static void LdbPackages(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 bottom = ShDp(64), rh = ShDp(26);
    ShRect list = {r.x, r.y, r.w, r.h - bottom};
    ShFillRound(list, 6, t->panel_alt);
    if (ShHover(list) && shu.in.wheel) ldb.scroll -= shu.in.wheel * ShDp(60);
    int shown = 0;
    f32 y = list.y + ShDp(6) - ldb.scroll;
    for (int a = 0; a < ed.project.count && a < ED_PACK_LIMIT * 2; ++a) {
        MagContentType type = ed.project.entries[a].type;
        if (type == MAG_CONTENT_ROOM || type == MAG_CONTENT_SCRIPT || type == MAG_CONTENT_SETTINGS) continue;
        ShRect row = {list.x + ShDp(6), y, list.w - ShDp(12), rh};
        y += rh + ShDp(2);
        ++shown;
        if (row.y < list.y || row.y + row.h > list.y + list.h) continue;
        ShRect box = {row.x, row.y + ShDp(3), ShDp(20), ShDp(20)};
        ShFieldSeen(ShId("pk.pick", a), row);
        if (ShClick(ShId("pk.pick", a), row)) ldb.pick[a] = !ldb.pick[a];
        ShFillRound(box, 4, ldb.pick[a] ? t->accent : t->border);
        ShFillRound(ShInset(box, 2), 3, ldb.pick[a] ? t->accent : t->bg);
        ShPvLine((ShRect){row.x + ShDp(28), row.y, row.w * 0.5f, row.h}, 13, t->text, ed.project.entries[a].id);
        ShPvLine((ShRect){row.x + row.w * 0.55f, row.y, row.w * 0.45f, row.h}, 11, t->dim, ed.project.entries[a].file);
    }
    f32 total = (f32)shown * (rh + ShDp(2));
    if (ldb.scroll > total - list.h + ShDp(8)) ldb.scroll = total - list.h + ShDp(8);
    if (ldb.scroll < 0) ldb.scroll = 0;
    static int sel[256], all[ED_PACK_LIMIT];
    int n = LdbSelection(sel, 256, -1), deps = n ? EdPackDeps(sel, n, all, ED_PACK_LIMIT) : 0;
    f32 by = r.y + r.h - bottom + ShDp(6);
    char info[96];
    snprintf(info, sizeof(info), "Seçili %d · bağımlılıklarla %d içerik", n, deps);
    ShPvLine((ShRect){r.x, by, ShDp(260), ShDp(28)}, 12, n ? t->text : t->dim, info);
    ShRect exb = {r.x + ShDp(264), by, ShDp(170), ShDp(28)}, im = {exb.x + exb.w + ShDp(6), by, ShDp(150), ShDp(28)};
    ShFieldSeen(ShId("pk.export", 0), exb);
    ShFieldSeen(ShId("pk.import", 0), im);
    if (ShButton(ShId("pk.export", 0), exb, "Dışa aktar (.magpaket)", SH_BUTTON_PRIMARY)) {
        if (n) ldb.want_export = true;
        else {
            EdFail("Önce pakete girecek içeriği seç.");
            LdbStatus(false, "");
        }
    }
    if (LoRowButton(ShId("pk.import", 0), im, "Paket içe aktar…", false)) ldb.want_import = true;
    ShPvLine((ShRect){r.x, by + ShDp(32), r.w, ShDp(20)}, 12, ldb.status[0] ? 0xE5C07B : t->dim,
             ldb.status[0] ? ldb.status : "Şablon, ekran, eşya, karakter seç: görselleri, animasyonları ve sesleri kendiliğinden pakete girer.");
}
static void LdbStats(ShRect r); // level_stats_screen.c
static void LdbAbilities(ShRect r);
static void LdbRegions(ShRect r); // level_regions_screen.c
static void LdbAwards(ShRect r); // level_awards_screen.c
static void LoDatabase(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    static const char* tabs[8] = {"Eşyalar", "Şablonlar", "Karakterler", "Paket", "Statlar", "Yetenekler", "Bölgeler", "Başarımlar"};
    static const int order[8] = {0, 1, 2, 4, 5, 6, 7, 3};
    if (lo_goto_stats) { // seviye panelinden: "Statları düzenle"
        if (ldb.tab != 4) ldb.scroll = 0, ldb.status[0] = 0;
        ldb.tab = 4;
        lo_goto_stats = false;
    }
    if (lo_goto_regions) { // oda panelinden: "Bölgeleri düzenle"
        if (ldb.tab != 6) ldb.scroll = 0, ldb.status[0] = 0;
        ldb.tab = 6;
        lo_goto_regions = false;
    }
    f32 x = r.x, h = ShDp(28);
    ShFill((ShRect){r.x, r.y + h - 1, r.w, 1}, t->border);
    for (int k = 0; k < 8; ++k) {
        int i = order[k];
        f32 w = ShTabWidth(tabs[i]);
        ShFieldSeen(ShId("db.tab", i), (ShRect){x, r.y, w, h});
        if (ShTab(ShId("db.tab", i), (ShRect){x, r.y, w, h}, tabs[i], ldb.tab == i)) {
            if (ldb.tab != i) ldb.scroll = ldb.hscroll = 0, ldb.status[0] = 0;
            ldb.tab = i;
        }
        x += w + ShDp(2);
    }
    ShRect body = {r.x, r.y + h + ShDp(6), r.w, r.h - h - ShDp(6)};
    if (ldb.tab < 3)
        LdbTable(body, ldb.tab, selected);
    else if (ldb.tab == 4)
        LdbStats(body);
    else if (ldb.tab == 5)
        LdbAbilities(body);
    else if (ldb.tab == 6)
        LdbRegions(body);
    else if (ldb.tab == 7)
        LdbAwards(body);
    else
        LdbPackages(body);
}
// Kabugun dosya secimi sonrasi (win32_shell.c) ve paket dosyasi birakma.
static bool LdbExportFile(const wchar_t* path) {
    static int sel[256];
    int n = LdbSelection(sel, 256, -1), k = EdPackExport(sel, n, path);
    char m[120];
    snprintf(m, sizeof(m), "Paket yazıldı: %d içerik.", k);
    LdbStatus(k >= 0, m);
    return k >= 0;
}
static bool LdbImportFile(const wchar_t* path) {
    char report[200];
    int k = EdPackImport(path, report, sizeof(report));
    LdbStatus(k >= 0, report);
    if (k >= 0) ldb.tab = 3;
    return k >= 0;
}
static bool LdbPackageFile(const wchar_t* path) {
    const wchar_t* ext = path ? wcsrchr(path, L'.') : NULL;
    return ext && !_wcsicmp(ext, L".magpaket");
}
