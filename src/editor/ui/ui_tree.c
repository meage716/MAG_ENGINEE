// UI/UX ekraninin secim, agac ve bilesen kismi (28.4; model editor_ui_tree.c). Tuval: tikla sec, Shift+tikla ekle/cikar, bos
// yerden ya da Shift ile surukle = cerceveyle sec, surukle = secilenlerin hepsi birlikte tasinir (kenar ve orta cizgilerine
// yapisir, Alt kapatir). Grup ve bilesen bir butun secilir, cift tik icine girer. Sol listede Ogeler: ekranin agaci (goz ve kilit
// yalniz editorde), surukle = sira ya da baska panel. Sagda coklu secim, bilesen ve gezinme satirlari.
typedef struct {
    char name[32];
    bool off, lock, shut, open; // gizle, kilitle, daralt; bilesen kapali durur, open acar
} UiFlagRow;
static struct {
    int list[MAG_SCREEN_ITEMS], count; // birden cok secim; tek secimde 0 (uiv.sel)
    int tab;                           // sol liste: 0 ekranlar, 1 ogeler
    bool nav;                          // gezinme cizgileri
    UiFlagRow flag[MAG_SCREEN_ITEMS];
    int flags, asset;
    int single;                 // cok secilide basilan oge: surukleme olmadan birakilirsa yalniz o secilir
    int shift_hit;              // Shift ile basilan oge
    f32 from_x, from_y;         // cercevenin baslangici (kabuk pikseli)
    int dx, dy;                 // surukleme (tasarim birimi)
    f32 guide_x, guide_y;       // yapisilan cizgi (tasarim birimi), -1 yok
    f32 scroll, content;        // agac
    int drag, drop, drop_where; // agacta suruklenen, ustundeki satir, 0 ustune 1 altina 2 icine
    bool dragging;
    f32 press_y;
    int act[24], acts; // sag tik menusu
    f32 at_x, at_y;    // menunun acildigi yer: tasarim birimi (tuval), -1 agac
    f32 menu_x, menu_y;
    int parent; // ekleme menusunun paneli
    int comps[40], comp_count;
    int component; // listede sag tiklanan bilesen
} uit = {.single = -1, .shift_hit = -1, .guide_x = -1, .guide_y = -1, .drag = -1, .drop = -1, .asset = -1};
// --- Secim -----------------------------------------------------------------------------------------------------------
static UiFlagRow* UiFlag(int i, bool make) {
    static UiFlagRow none;
    const char* name = ed_ui.def.item[i].name;
    for (int k = 0; k < uit.flags; ++k)
        if (!strcmp(uit.flag[k].name, name)) return &uit.flag[k];
    memset(&none, 0, sizeof(none));
    if (!make || uit.flags == MAG_SCREEN_ITEMS) return &none;
    UiFlagRow* f = &uit.flag[uit.flags++];
    memset(f, 0, sizeof(*f));
    strcpy_s(f->name, sizeof(f->name), name);
    return f;
}
static bool UiIsOff(int i) {
    for (; i >= 0; i = ed_ui.def.item[i].parent)
        if (UiFlag(i, false)->off) return true;
    return false;
}
static bool UiIsLocked(int i) {
    for (; i >= 0; i = ed_ui.def.item[i].parent)
        if (UiFlag(i, false)->lock) return true;
    return false;
}
static bool UiPicked(int i) {
    for (int k = 0; k < uit.count; ++k)
        if (uit.list[k] == i) return true;
    return !uit.count && i >= 0 && i == uiv.sel;
}
static int UiPickList(int* out) {
    if (!uit.count) return uiv.sel >= 0 ? (out[0] = uiv.sel, 1) : 0;
    memcpy(out, uit.list, (size_t)uit.count * sizeof(int));
    return uit.count;
}
static void UiPickSet(const int* list, int n) {
    const int was = uiv.sel;
    if (n > 1) memmove(uit.list, list, (size_t)n * sizeof(int));
    uiv.sel = n ? list[n - 1] : -1;
    uit.count = n > 1 ? n : 0;
    if (was != uiv.sel) uiv.form_scroll = 0;
}
static void UiPickToggle(int i) {
    int list[MAG_SCREEN_ITEMS + 1], n = UiPickList(list), k = 0;
    while (k < n && list[k] != i) ++k;
    if (k < n) memmove(&list[k], &list[k + 1], (size_t)(--n - k) * sizeof(int));
    else if (n < MAG_SCREEN_ITEMS) list[n++] = i;
    UiPickSet(list, n);
}
static void UiPickSync(void) { // her karede: baska ekran, silinen oge ya da baska yerden secim coklu secimi bitirir
    if (uit.asset != uiv.asset) uit.asset = uiv.asset, uit.flags = uit.count = 0, uit.scroll = 0, uit.drag = -1;
    if (uiv.asset < 0 || !ed_ui.ok) uit.count = 0;
    bool keep = uit.count > 1;
    for (int k = 0; k < uit.count; ++k) keep = keep && uit.list[k] < ed_ui.def.count;
    if (!keep || !UiPicked(uiv.sel)) uit.count = 0;
    if (uit.drag >= ed_ui.def.count) uit.drag = -1;
}
// Bir butun duran kap: bilesenin yeri ya da grup (gorunmez panel).
static bool UiIsBox(int i) {
    const MagScreenItem* it = &ed_ui.def.item[i];
    return (it->use && EdUiRoot(&ed_ui.def, i) == i) || (it->kind == SC_PANEL && it->look == 1 && !it->image[0]);
}
static int UiWhole(int hit, bool deeper) { // tiklanan ogenin secilecek butunu; secim zaten icindeyse ogenin kendisi
    int target = hit;
    for (int p = hit; p >= 0; p = ed_ui.def.item[p].parent)
        if (UiIsBox(p) && !(uiv.sel >= 0 && EdUiInside(&ed_ui.def, uiv.sel, p)) && !(deeper && uiv.sel == p)) target = p;
    return target;
}
static int UiHitAt(f32 px, f32 py) { // tuval pikseli; gizli ve kilitli oge tiklanmaz
    const MagScreenDef* d = &ed_ui.def;
    const MagScreenRect view = MagScreenView(d, (f32)ui_sizes[uiv.res][0], (f32)ui_sizes[uiv.res][1]);
    const bool keep = mag_screen_sample;
    int hit = -1;
    mag_screen_sample = true;
    for (int i = d->count - 1; i >= 0 && hit < 0; --i) {
        const MagScreenRect b = MagScreenBox(d, i, view);
        if (px >= b.x && px < b.x + b.w && py >= b.y && py < b.y + b.h && MagScreenSeen(d, i, uiv.page) && !UiIsOff(i) && !UiIsLocked(i)) hit = i;
    }
    mag_screen_sample = keep;
    return hit;
}
// Tuvalde cizilen kopya: gizlenenler yok, suruklenenler yeni yerinde.
static const MagScreenDef* UiShown(void) {
    static MagScreenDef shown;
    int tops[MAG_SCREEN_ITEMS], list[MAG_SCREEN_ITEMS];
    bool any = uiv.drag == 1 || uiv.drag == 2;
    for (int k = 0; k < uit.flags && !any; ++k) any = uit.flag[k].off;
    if (!any) return &ed_ui.def;
    shown = ed_ui.def;
    for (int i = 0; i < shown.count; ++i)
        if (UiFlag(i, false)->off) shown.item[i].page = 21;
    if (uiv.drag == 1) {
        const int n = EdUiTops(&shown, list, UiPickList(list), tops);
        for (int k = 0; k < n; ++k) shown.item[tops[k]].x += (f32)uit.dx, shown.item[tops[k]].y += (f32)uit.dy;
    } else if (uiv.drag == 2 && uiv.sel >= 0)
        shown.item[uiv.sel].w = (f32)uiv.moved[2], shown.item[uiv.sel].h = (f32)uiv.moved[3];
    return &shown;
}
// Kenar ve orta cizgilerine yapisma: tasinan dis kutunun uc cizgisi, gorunen ogelerin ve ekranin uc cizgisine.
static void UiSnap(int* dx, int* dy) {
    const MagScreenDef* d = &ed_ui.def;
    int list[MAG_SCREEN_ITEMS], tops[MAG_SCREEN_ITEMS];
    static bool take[MAG_SCREEN_ITEMS];
    f32 b[4];
    uit.guide_x = uit.guide_y = -1;
    const int n = EdUiTops(d, list, UiPickList(list), tops);
    if (!n || shu.in.alt || !EdUiBounds(d, tops, n, b)) return;
    (void)EdUiBlock(d, tops, n, take);
    const f32 k = UiDesignScale(), limit = ShDp(5) / (k > 0 ? k : 1);
    f32 best_x = limit, best_y = limit, move_x = 0, move_y = 0;
    const bool keep = mag_screen_sample;
    mag_screen_sample = true;
    for (int i = -1; i < d->count; ++i) {
        if (i >= 0 && (take[i] || !MagScreenSeen(d, i, uiv.page) || UiIsOff(i) || (d->item[i].use && EdUiRoot(d, i) != i))) continue;
        const MagScreenRect r = EdUiAbs(d, i);
        const f32 xs[3] = {r.x, r.x + r.w * 0.5f, r.x + r.w}, ys[3] = {r.y, r.y + r.h * 0.5f, r.y + r.h};
        for (int a = 0; a < 3; ++a) {
            const f32 mx = b[0] + (b[2] - b[0]) * 0.5f * (f32)a + (f32)*dx, my = b[1] + (b[3] - b[1]) * 0.5f * (f32)a + (f32)*dy;
            for (int c = 0; c < 3; ++c) {
                if ((a == 1) != (c == 1)) continue; // orta yalniz ortaya
                if (fabsf(xs[c] - mx) < best_x) best_x = fabsf(xs[c] - mx), move_x = xs[c] - mx, uit.guide_x = xs[c];
                if (fabsf(ys[c] - my) < best_y) best_y = fabsf(ys[c] - my), move_y = ys[c] - my, uit.guide_y = ys[c];
            }
        }
    }
    mag_screen_sample = keep;
    if (uit.guide_x >= 0) *dx = (int)floorf((f32)*dx + move_x + 0.5f);
    if (uit.guide_y >= 0) *dy = (int)floorf((f32)*dy + move_y + 0.5f);
}
static ShRect UiMarquee(void) {
    const f32 x = fminf(uit.from_x, shu.in.mx), y = fminf(uit.from_y, shu.in.my);
    return (ShRect){x, y, fabsf(shu.in.mx - uit.from_x), fabsf(shu.in.my - uit.from_y)};
}
static void UiMarqueePick(bool add) {
    const ShRect m = UiMarquee();
    int list[MAG_SCREEN_ITEMS + 1], n = add ? UiPickList(list) : 0;
    const bool keep = mag_screen_sample;
    mag_screen_sample = true;
    for (int i = 0; i < ed_ui.def.count; ++i) {
        const ShRect b = UiItemRect(i, NULL);
        const bool inside = b.x >= m.x && b.y >= m.y && b.x + b.w <= m.x + m.w && b.y + b.h <= m.y + m.h;
        const bool touch = b.x < m.x + m.w && b.x + b.w > m.x && b.y < m.y + m.h && b.y + b.h > m.y;
        if (!(ed_ui.def.item[i].kind == SC_PANEL ? inside : touch) || !MagScreenSeen(&ed_ui.def, i, uiv.page) || UiIsOff(i) || UiIsLocked(i)) continue;
        const int whole = UiWhole(i, false);
        bool had = false;
        for (int k = 0; k < n; ++k) had = had || list[k] == whole;
        if (!had && n < MAG_SCREEN_ITEMS) list[n++] = whole;
    }
    mag_screen_sample = keep;
    int tops[MAG_SCREEN_ITEMS];
    n = EdUiTops(&ed_ui.def, list, n, tops); // panelle birlikte icindekiler ayrica secilmez
    UiPickSet(tops, n);
}
// --- Islemler (tus, menu, panel ortak) ---------------------------------------------------------------------------------
enum {
    UM_OPEN, UM_DETACH, UM_REVERT, UM_GROUP, UM_UNGROUP, UM_MAKE, UM_DUP, UM_COPY, UM_PASTE, UM_DEL, UM_ALIGN, UM_SPREADX, UM_SPREADY,
    UM_ORDER, UM_CHILD, UM_USE, UM_ADD, UM_ALL, UM_SEP
};
static void UiMakeComponent(void) {
    int list[MAG_SCREEN_ITEMS], n = UiPickList(list);
    char name[48] = "bilesen";
    if (n == 1 && strncmp(ed_ui.def.item[list[0]].name, "grup", 4)) strcpy_s(name, sizeof(name), ed_ui.def.item[list[0]].name);
    const int a = EdUiMakeComponent(list, n, name);
    int root = -1;
    if (a >= 0)
        for (int u = 0; u < ed_ui.def.uses; ++u)
            if (EdFindAsset(ed_ui.def.use[u].ref) == a) root = ed_ui.def.use[u].first;
    if (a >= 0) UiPickSet(&root, root >= 0);
    UiStatus(a >= 0, "Bileşen oldu. Adı: sol listede Bileşenler, F2. Başka ekrana: sağ tık → Bileşen ekle.");
}
static void UiDo(int act) {
    int list[MAG_SCREEN_ITEMS], made[MAG_SCREEN_ITEMS], n = UiPickList(list);
    const int i = n ? list[n - 1] : -1;
    if (act == UM_DUP && n) {
        const int k = EdUiDuplicateMany(list, n, made);
        if (k) UiPickSet(made, k);
        UiStatus(k > 0, "Çoğaltıldı.");
    } else if (act == UM_DEL && n) {
        const bool ok = EdUiDeleteMany(list, n);
        if (ok) UiPickSet(NULL, 0);
        UiStatus(ok, "Silindi.");
    } else if (act == UM_COPY && n)
        UiStatus(EdUiCopy(list, n), "Kopyalandı: başka ekranda da Ctrl+V ile yapıştır.");
    else if (act == UM_PASTE) {
        const int into = i >= 0 && ed_ui.def.item[i].kind == SC_PANEL && !ed_ui.def.item[i].use && n == 1 ? i : -1;
        const int k = EdUiPaste(into, made);
        if (k) UiPickSet(made, k);
        UiStatus(k > 0, "Yapıştırıldı.");
    } else if (act == UM_GROUP && n) {
        const int g = EdUiGroup(list, n);
        if (g >= 0) UiPickSet(&g, 1);
        UiStatus(g >= 0, "Gruplandı: birlikte taşınır. İçine girmek için çift tıkla.");
    } else if (act == UM_UNGROUP && i >= 0) {
        const bool ok = EdUiUngroup(i);
        if (ok) UiPickSet(NULL, 0);
        UiStatus(ok, "Grup çözüldü: içindekiler yerinde.");
    } else if (act == UM_MAKE && n)
        UiMakeComponent();
    else if (act == UM_DETACH && i >= 0)
        UiStatus(EdUiDetach(i), "Bileşenden ayrıldı: artık bu ekranın kendi öğeleri.");
    else if (act == UM_REVERT && i >= 0)
        UiStatus(EdUiRevert(i), "Bileşendeki hâline döndü.");
    else if (act == UM_OPEN && i >= 0 && ed_ui.def.item[i].use)
        uiv.goto_asset = EdFindAsset(ed_ui.def.use[ed_ui.def.item[i].use - 1].ref), uiv.goto_item = -1;
    else if (act == UM_SPREADX || act == UM_SPREADY)
        UiStatus(EdUiSpread(list, n, act == UM_SPREADY), "Aralar eşitlendi.");
    else if (act == UM_ALL) {
        int k = 0;
        for (int j = 0; j < ed_ui.def.count; ++j)
            if (ed_ui.def.item[j].parent < 0 && !UiIsOff(j) && !UiIsLocked(j) && (!ed_ui.def.item[j].page || ed_ui.def.item[j].page == uiv.page)) list[k++] = j;
        if (k == 1 && ed_ui.def.item[list[0]].kind == SC_PANEL && !ed_ui.def.item[list[0]].use) { // tek panel: icindekiler
            const int p = list[0];
            for (int j = k = 0; j < ed_ui.def.count; ++j)
                if (ed_ui.def.item[j].parent == p && !UiIsOff(j) && !UiIsLocked(j)) list[k++] = j;
        }
        UiPickSet(list, k);
    }
}
static void UiKeys(void) { // yazi alani odakta degilken
    ShInput* in = &shu.in;
    if (in->escape && (uiv.drag || uit.dragging)) { // surukleme iptal
        uiv.drag = 0, uit.drag = -1, uit.dragging = in->escape = false;
        uit.guide_x = uit.guide_y = -1;
    }
    if (shu.focus || uiv.drag || uit.dragging) return;
    int list[MAG_SCREEN_ITEMS];
    const int n = UiPickList(list);
    if (in->select_all) UiDo(UM_ALL), in->select_all = false;
    else if (in->paste) UiDo(UM_PASTE), in->paste = false;
    if (!n) return;
    if (in->del) UiDo(UM_DEL), in->del = false;
    else if (in->duplicate) UiDo(UM_DUP), in->duplicate = false;
    else if (in->copy) UiDo(UM_COPY), in->copy = false;
    else if (in->cut) {
        if (EdUiCopy(list, n)) UiDo(UM_DEL);
        in->cut = false;
    } else if (in->group) UiDo(in->shift ? UM_UNGROUP : UM_GROUP), in->group = false;
    else if (in->escape) { // iceriden disari: once kabi, sonra hicbiri
        int p = ed_ui.def.item[uiv.sel].parent;
        while (p >= 0 && !UiIsBox(p)) p = ed_ui.def.item[p].parent;
        UiPickSet(&p, n == 1 && p >= 0);
        in->escape = false;
    } else if (in->left || in->right || in->up || in->down_key) {
        const int step = in->shift ? 16 : 4;
        UiStatus(EdUiMoveMany(list, n, in->right ? step : in->left ? -step : 0, in->down_key ? step : in->up ? -step : 0), "Kaydırıldı.");
    }
}
// Sag tik menusu: secili ogeler (hit >= 0) ya da bos yer. x, y tasarim birimi; agacta -1.
static void UiMenuOpen(int hit, f32 x, f32 y) {
    static const char* labels[] = {"Bileşeni aç", "Bileşenden ayır", "Bileşendeki hâline döndür", "Grupla\tCtrl+G", "Grubu çöz\tCtrl+Shift+G", "Bileşen yap",
                                   "Çoğalt\tCtrl+D", "Kopyala\tCtrl+C", "Yapıştır\tCtrl+V", "Sil\tDelete", "Hizala ▸", "Yatay aralıkları eşitle",
                                   "Dikey aralıkları eşitle", "Öne / arkaya ▸", "İçine ekle ▸", "Bileşen ekle ▸", "Ekle ▸", "Hepsini seç\tCtrl+A", "-"};
    static const char* items[24];
    const MagScreenDef* d = &ed_ui.def;
    if (hit >= 0 && !UiPicked(hit)) UiPickSet(&hit, 1);
    if (hit < 0) UiPickSet(NULL, 0);
    uit.at_x = x, uit.at_y = y, uit.menu_x = shu.in.mx, uit.menu_y = shu.in.my, uit.acts = 0;
    uit.comp_count = d->component ? 0 : EdUiComponents(uit.comps, 40);
#define UI_ACT(a_) (uit.act[uit.acts++] = (a_))
    if (hit < 0) {
        UI_ACT(UM_ADD);
        if (uit.comp_count) UI_ACT(UM_USE);
        if (ed_ui_clip.tops) UI_ACT(UM_PASTE);
        if (d->count) UI_ACT(UM_ALL);
    } else if (uit.count > 1) {
        UI_ACT(UM_DUP), UI_ACT(UM_COPY), UI_ACT(UM_DEL), UI_ACT(UM_SEP), UI_ACT(UM_ALIGN);
        if (uit.count > 2) UI_ACT(UM_SPREADX), UI_ACT(UM_SPREADY);
        UI_ACT(UM_SEP), UI_ACT(UM_GROUP);
        if (!d->component) UI_ACT(UM_MAKE);
    } else {
        const MagScreenItem* it = &d->item[hit];
        const bool root = EdUiRoot(d, hit) == hit, inner = it->use && !root;
        if (it->use) {
            UI_ACT(UM_OPEN);
            if (EdUiChanged(hit)) UI_ACT(UM_REVERT);
            UI_ACT(UM_DETACH), UI_ACT(UM_SEP);
        }
        if (!inner) UI_ACT(UM_DUP), UI_ACT(UM_COPY);
        if (ed_ui_clip.tops && it->kind == SC_PANEL && !it->use) UI_ACT(UM_PASTE);
        if (!inner) UI_ACT(UM_DEL), UI_ACT(UM_SEP), UI_ACT(UM_ALIGN), UI_ACT(UM_ORDER);
        if (it->kind == SC_PANEL && !it->use) {
            UI_ACT(UM_CHILD);
            if (uit.comp_count) UI_ACT(UM_USE);
            if (!(d->component && !hit)) UI_ACT(UM_SEP), UI_ACT(UM_UNGROUP);
        }
        if (!it->use && !d->component) UI_ACT(UM_MAKE);
    }
#undef UI_ACT
    if (uit.acts && uit.act[uit.acts - 1] == UM_SEP) --uit.acts;
    for (int k = 0; k < uit.acts; ++k) items[k] = labels[uit.act[k]];
    ShFieldMenuOpen(ShId("ui.cmenu", 0), uit.menu_x, uit.menu_y, items, uit.acts);
}
static void UiMenuPicked(void) {
    int picked = -1, list[MAG_SCREEN_ITEMS];
    if (ShFieldMenuPicked(ShId("ui.cmenu", 0), &picked) && picked >= 0 && picked < uit.acts) {
        const int act = uit.act[picked];
        if (act == UM_ALIGN) {
            static const char* modes[6] = {"Sola", "Yatay ortaya", "Sağa", "Üste", "Dikey ortaya", "Alta"};
            ShFieldMenuOpen(ShId("ui.calign", 0), uit.menu_x, uit.menu_y, modes, 6);
        } else if (act == UM_ORDER) {
            static const char* orders[4] = {"Bir öne", "Bir arkaya", "En öne", "En arkaya"};
            ShFieldMenuOpen(ShId("ui.corder", 0), uit.menu_x, uit.menu_y, orders, 4);
        } else if (act == UM_CHILD || act == UM_ADD) {
            uit.parent = act == UM_CHILD ? uiv.sel : ed_ui.def.component && ed_ui.def.count ? 0 : -1;
            ShFieldMenuOpen(ShId("ui.cadd", 0), uit.menu_x, uit.menu_y, ui_kind_labels, SC_KINDS);
        } else if (act == UM_USE) {
            static char names[40][64];
            static const char* items[40];
            for (int k = 0; k < uit.comp_count; ++k) ShFriendlyName(ed.project.entries[uit.comps[k]].id, names[k], sizeof(names[k])), items[k] = names[k];
            uit.parent = uiv.sel;
            ShFieldMenuOpen(ShId("ui.cuse", 0), uit.menu_x, uit.menu_y, items, uit.comp_count);
        } else
            UiDo(act);
    }
    if (ShFieldMenuPicked(ShId("ui.calign", 0), &picked) && picked >= 0 && picked < 6) {
        const int n = UiPickList(list);
        UiStatus(EdUiAlignMany(list, n, picked), "Hizalandı.");
    }
    if (ShFieldMenuPicked(ShId("ui.corder", 0), &picked) && picked >= 0 && picked < 4) {
        const int k = EdUiRaise(uiv.sel, picked);
        if (k >= 0) UiPickSet(&k, 1);
        UiStatus(k >= 0, "Sıra değişti: listede alttaki öndedir.");
    }
    if (ShFieldMenuPicked(ShId("ui.cadd", 0), &picked) && picked >= 0 && picked < SC_KINDS) {
        const int k = UiAddItem(picked, uit.parent);
        if (k >= 0 && uit.at_x >= 0 && uit.parent < 0 && ed_ui.def.item[k].anchor == 0) { // ust duzeyde tikin yerine
            const MagScreenItem* it = &ed_ui.def.item[k];
            (void)EdUiBox(k, (int)uit.at_x, (int)uit.at_y, (int)it->w, (int)it->h);
        }
        if (k >= 0) UiPickSet(&k, 1);
        UiStatus(k >= 0, "Öğe eklendi: ayarları sağ panelde.");
    }
    if (ShFieldMenuPicked(ShId("ui.cuse", 0), &picked) && picked >= 0 && picked < uit.comp_count) {
        const MagScreenRect p = EdUiAbs(&ed_ui.def, uit.parent);
        const int k = EdUiUse(uit.comps[picked], uit.parent, uit.at_x >= 0 ? (int)(uit.at_x - (uit.parent >= 0 ? p.x : 0)) : 16, uit.at_x >= 0 ? (int)(uit.at_y - (uit.parent >= 0 ? p.y : 0)) : 16);
        if (k >= 0) UiPickSet(&k, 1);
        UiStatus(k >= 0, "Bileşen eklendi: yazısı, resmi, eylemi burada değişebilir; yeri ve boyu bileşende.");
    }
}
// --- Tuval -------------------------------------------------------------------------------------------------------------
// Basis, surukleme, birakma. s: tuval pikseli / cozunurluk pikseli.
static void UiCanvasInput(ShRect r, f32 s, bool hover) {
    const ShInput* in = &shu.in;
    const ShRect sel = uiv.sel >= 0 ? UiItemRect(uiv.sel, NULL) : (ShRect){0};
    const ShRect grip = {sel.x + sel.w - ShDp(6), sel.y + sel.h - ShDp(6), ShDp(12), ShDp(12)};
    const f32 k = UiDesignScale() > 0 ? UiDesignScale() : 1;
    (void)r;
    if (hover && in->pressed && !uiv.drag) {
        shu.focus = 0; // kisayollar tuvale
        uit.single = uit.shift_hit = -1, uit.dx = uit.dy = 0;
        uit.from_x = uiv.drag_x = in->mx, uit.from_y = uiv.drag_y = in->my;
        if (!uit.count && uiv.sel >= 0 && ShHover(grip) && !ed_ui.def.item[uiv.sel].use) {
            const MagScreenItem* it = &ed_ui.def.item[uiv.sel];
            uiv.box[0] = (int)it->x, uiv.box[1] = (int)it->y, uiv.box[2] = (int)it->w, uiv.box[3] = (int)it->h;
            memcpy(uiv.moved, uiv.box, sizeof(uiv.box));
            uiv.drag = 2;
        } else {
            int hit = UiHitAt((in->mx - uiv.canvas.x) / s, (in->my - uiv.canvas.y) / s);
            if (hit >= 0) hit = UiWhole(hit, in->double_click);
            if (in->shift) uiv.drag = 4, uit.shift_hit = hit;
            else if (hit < 0) uiv.drag = 3;
            else {
                if (uit.count > 1 && UiPicked(hit)) uit.single = hit;
                else UiPickSet(&hit, 1);
                uiv.drag = 1;
            }
        }
    }
    if (!uiv.drag) return;
    const int dx = (int)((in->mx - uiv.drag_x) / k), dy = (int)((in->my - uiv.drag_y) / k);
    const bool far_ = fabsf(in->mx - uit.from_x) > ShDp(4) || fabsf(in->my - uit.from_y) > ShDp(4);
    if (uiv.drag == 1) {
        uit.dx = dx / 4 * 4, uit.dy = dy / 4 * 4;
        uit.guide_x = uit.guide_y = -1;
        if (far_) UiSnap(&uit.dx, &uit.dy);
        else uit.dx = uit.dy = 0;
    } else if (uiv.drag == 2)
        uiv.moved[2] = max(8, uiv.box[2] + dx / 4 * 4), uiv.moved[3] = max(8, uiv.box[3] + dy / 4 * 4);
    if (in->down) return;
    const int mode = uiv.drag;
    int list[MAG_SCREEN_ITEMS];
    const int n = UiPickList(list);
    uiv.drag = 0;
    uit.guide_x = uit.guide_y = -1;
    if (mode == 1 && (uit.dx || uit.dy)) UiStatus(EdUiMoveMany(list, n, uit.dx, uit.dy), "Taşındı.");
    else if (mode == 1 && uit.single >= 0) UiPickSet(&uit.single, 1);
    else if (mode == 2 && memcmp(uiv.moved, uiv.box, sizeof(uiv.box)))
        UiStatus(EdUiBox(uiv.sel, uiv.moved[0], uiv.moved[1], uiv.moved[2], uiv.moved[3]), "Boyutlandı.");
    else if (mode >= 3 && far_) UiMarqueePick(mode == 4);
    else if (mode == 3) UiPickSet(NULL, 0);
    else if (mode == 4 && uit.shift_hit >= 0) UiPickToggle(uit.shift_hit);
}
static void UiLine(f32 x0, f32 y0, f32 x1, f32 y1, ShRect clip, u32 color) {
    const f32 dx = x1 - x0, dy = y1 - y0;
    const int n = (int)fmaxf(fabsf(dx), fabsf(dy)) + 1;
    for (int i = 0; i <= n; ++i) ShFillClip((ShRect){x0 + dx * (f32)i / (f32)n, y0 + dy * (f32)i / (f32)n, 2, 2}, clip, color);
}
static void UiNavOverlay(ShRect r) { // Tab numaralari, secili ogeden oklarla gidilen yerler, bulgular
    const MagScreenDef* d = &ed_ui.def;
    MagScreenNavIssue issue[MAG_NAV_MAX];
    const int found = MagScreenNavCheck(d, issue, MAG_NAV_MAX);
    const bool keep = mag_screen_sample;
    int order[MAG_SCREEN_ITEMS], n = 0;
    mag_screen_sample = true;
    for (int i = 0; i < d->count; ++i)
        if (MagScreenFocusable(&d->item[i]) && MagScreenSeen(d, i, uiv.page) && !UiIsOff(i)) order[n++] = i;
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && d->item[order[k]].focus < d->item[order[k - 1]].focus; --k) {
            const int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    if (uiv.sel >= 0 && MagScreenFocusable(&d->item[uiv.sel]) && MagScreenSeen(d, uiv.sel, uiv.page)) {
        const ShRect a = UiItemRect(uiv.sel, NULL);
        static const int way[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int k = 0; k < 4; ++k) {
            const int to = MagScreenToward(d, uiv.sel, way[k][0], way[k][1]);
            if (to < 0) continue;
            const ShRect b = UiItemRect(to, NULL);
            const f32 x0 = a.x + a.w * 0.5f * (f32)(1 + way[k][0]), y0 = a.y + a.h * 0.5f * (f32)(1 + way[k][1]);
            const f32 x1 = b.x + b.w * 0.5f * (f32)(1 - way[k][0]), y1 = b.y + b.h * 0.5f * (f32)(1 - way[k][1]);
            UiLine(x0, y0, x1, y1, r, 0x61AFEF);
            ShFillClip((ShRect){x1 - ShDp(3), y1 - ShDp(3), ShDp(6), ShDp(6)}, r, 0x61AFEF);
        }
    }
    for (int i = 0; i < n; ++i) {
        const ShRect b = UiItemRect(order[i], NULL);
        bool bad = false;
        char label[8];
        for (int k = 0; k < found; ++k) bad = bad || issue[k].item == order[i];
        snprintf(label, sizeof(label), "%d", i + 1);
        const ShRect badge = {b.x - ShDp(4), b.y - ShDp(8), ShTextWidth(SH_FONT_BOLD, label, 11) + ShDp(10), ShDp(17)};
        if (badge.x < r.x || badge.y < r.y || badge.x + badge.w > r.x + r.w || badge.y + badge.h > r.y + r.h) continue;
        ShFillRound(badge, 4, bad ? 0xC0504D : 0x2B6CB0);
        ShTextIn(SH_FONT_BOLD, badge, 11, 0xFFFFFF, label, 1);
    }
    mag_screen_sample = keep;
}
static void UiCanvasMarks(ShRect r) { // secim cizgileri, tutamac, hizalama cizgileri, cerceve
    const ShTheme* t = &shu.theme;
    int list[MAG_SCREEN_ITEMS];
    const int n = UiPickList(list);
    const f32 k = UiDesignScale();
    if (uit.nav) UiNavOverlay(r);
    for (int i = 0; i < n; ++i) {
        ShRect b = UiItemRect(list[i], uiv.drag == 2 && list[i] == uiv.sel ? uiv.moved : NULL);
        if (uiv.drag == 1) b.x += (f32)uit.dx * k, b.y += (f32)uit.dy * k;
        const bool whole = UiIsBox(list[i]);
        ShOutlineClip(b, r, whole ? 0x61AFEF : t->accent);
        if (list[i] != uiv.sel) continue;
        ShFieldSeen(ShId("ui.sel", 0), b);
        if (n == 1 && !ed_ui.def.item[list[i]].use) {
            const ShRect grip = {b.x + b.w - ShDp(6), b.y + b.h - ShDp(6), ShDp(12), ShDp(12)};
            ShFillClip(grip, r, t->accent);
            ShFieldSeen(ShId("ui.grip", 0), grip);
        }
    }
    if (uiv.drag == 1 && (uit.guide_x >= 0 || uit.guide_y >= 0)) {
        const MagScreenRect view = MagScreenView(&ed_ui.def, (f32)ui_sizes[uiv.res][0], (f32)ui_sizes[uiv.res][1]);
        if (uit.guide_x >= 0) ShFillClip((ShRect){uiv.canvas.x + (view.x + uit.guide_x * view.s) * uiv.scale, r.y, 1, r.h}, r, 0xE06C75);
        if (uit.guide_y >= 0) ShFillClip((ShRect){r.x, uiv.canvas.y + (view.y + uit.guide_y * view.s) * uiv.scale, r.w, 1}, r, 0xE06C75);
    }
    if (uiv.drag >= 3) ShOutlineClip(UiMarquee(), r, 0x61AFEF);
}
// --- Ogeler (agac) -------------------------------------------------------------------------------------------------------
typedef struct {
    int item, depth;
    bool folds, shut;
} UiTreeRow;
static int UiTreeRows(UiTreeRow* out, int parent, int depth, int n) {
    const MagScreenDef* d = &ed_ui.def;
    for (int i = 0; i < d->count; ++i) {
        if (d->item[i].parent != parent) continue;
        bool folds = false;
        for (int k = i + 1; k < d->count && !folds; ++k) folds = d->item[k].parent == i;
        const UiFlagRow* f = UiFlag(i, false);
        const bool use = d->item[i].use && EdUiRoot(d, i) == i;
        const bool shut = folds && (use ? !f->open && !(uiv.sel >= 0 && EdUiInside(d, uiv.sel, i)) : f->shut);
        out[n++] = (UiTreeRow){i, depth, folds, shut};
        if (folds && !shut) n = UiTreeRows(out, i, depth + 1, n);
    }
    return n;
}
static u32 UiKindIcon(const MagScreenItem* it) {
    static const u32 icons[SC_KINDS] = {SHI_BOX, SHI_FONT, SHI_PICTURE, SHI_PLAY, SHI_CHECK, SHI_RULER, SHI_LIST, SHI_FLAG, SHI_GRID, SHI_CHECKLIST, SHI_DOCUMENT};
    return it->use && EdUiRoot(&ed_ui.def, (int)(it - ed_ui.def.item)) == (int)(it - ed_ui.def.item) ? SHI_CUBE : it->kind == SC_PANEL && it->look == 1 ? SHI_LAYERS : icons[it->kind];
}
static void UiTree(ShRect r) {
    const ShTheme* t = &shu.theme;
    const MagScreenDef* d = &ed_ui.def;
    static UiTreeRow rows[MAG_SCREEN_ITEMS];
    const int n = UiTreeRows(rows, -1, 0, 0);
    const f32 rh = ShDp(24), foot = ShDp(34);
    const ShRect area = {r.x, r.y, r.w, r.h - foot};
    if (ShHover(area) && shu.in.wheel) uit.scroll -= shu.in.wheel * rh * 3;
    uit.content = (f32)n * (rh + ShDp(1));
    uit.scroll = fmaxf(0, fminf(uit.scroll, uit.content - area.h));
    static int shown_sel = -1;
    if (shown_sel != uiv.sel) { // tuvalde secilen satir gorunsun
        shown_sel = uiv.sel;
        for (int k = 0; k < n; ++k)
            if (rows[k].item == uiv.sel) {
                const f32 y = (f32)k * (rh + ShDp(1));
                if (y < uit.scroll) uit.scroll = y;
                if (y + rh > uit.scroll + area.h) uit.scroll = y + rh - area.h;
            }
    }
    uit.drop = -1;
    for (int k = 0; k < n; ++k) {
        const int i = rows[k].item;
        const MagScreenItem* it = &d->item[i];
        const ShRect row = {area.x, area.y + (f32)k * (rh + ShDp(1)) - uit.scroll, area.w, rh};
        if (row.y < area.y - 0.5f || row.y + row.h > area.y + area.h + 0.5f) continue;
        const bool over = ShHover(row), on = UiPicked(i), off = UiIsOff(i), lock = UiIsLocked(i);
        ShFieldSeen(ShId("ui.tree", i), row);
        if (on || over) ShFillRound(row, 4, on ? ShMix(t->accent, t->panel, 0.7f) : t->hover);
        f32 x = row.x + ShDp(4) + (f32)min(rows[k].depth, 8) * ShDp(12);
        const ShRect fold = {x, row.y, ShDp(16), rh}, eye = {row.x + row.w - ShDp(44), row.y + ShDp(2), ShDp(20), rh - ShDp(4)},
                     key = {row.x + row.w - ShDp(22), eye.y, eye.w, eye.h};
        bool taken = false;
        if (rows[k].folds) {
            ShIcon(fold, rows[k].shut ? SHI_CHEVRON_RIGHT : SHI_CHEVRON_DOWN, 9, t->dim);
            if (ShClick(ShId("ui.fold", i), fold)) {
                UiFlagRow* f = UiFlag(i, true);
                if (it->use) f->open = rows[k].shut;
                else f->shut = !rows[k].shut;
            }
            taken = ShHover(fold);
        }
        x += ShDp(18);
        ShIcon((ShRect){x, row.y, ShDp(16), rh}, UiKindIcon(it), 12, it->use ? 0x61AFEF : t->dim);
        x += ShDp(20);
        const bool marks = over || UiFlag(i, false)->off || UiFlag(i, false)->lock;
        if (marks) {
            const bool eye_off = UiFlag(i, false)->off, locked = UiFlag(i, false)->lock;
            if (ShButtonIcon(ShId("ui.eye", i), eye, eye_off ? SHI_EYE_OFF : SHI_EYE, NULL, SH_BUTTON_QUIET, eye_off)) UiFlag(i, true)->off = !eye_off;
            if (ShButtonIcon(ShId("ui.lock", i), key, locked ? SHI_LOCK : SHI_UNLOCK, NULL, SH_BUTTON_QUIET, locked)) UiFlag(i, true)->lock = !locked;
            ShHint(eye, "Yalnız editörde gizler (oyunda görünür).");
            ShHint(key, "Kilitli öğe tuvalde seçilmez; arkasındakine tıklanır.");
            taken = taken || ShHover(eye) || ShHover(key);
        }
        char label[96], text[64];
        MagUTF8Copy(text, sizeof(text), it->text);
        for (char* c = text; *c; ++c)
            if (*c == '\n' || *c == '\r') *c = ' ';
        const char* name = it->name;
        if (it->use && EdUiRoot(d, i) != i) name += strlen(d->item[EdUiRoot(d, i)].name) + 1; // bilesendeki adi
        if (text[0]) snprintf(label, sizeof(label), "%s · %s", text, name);
        else strcpy_s(label, sizeof(label), name);
        ShPvLine((ShRect){x, row.y, (marks ? eye.x : row.x + row.w) - x - ShDp(4), rh}, 12, off || lock ? t->dim : t->text, label);
        if (over && !taken && shu.in.pressed) {
            shu.focus = 0;
            uit.drag = i, uit.dragging = false, uit.press_y = shu.in.my;
            if (shu.in.shift || shu.in.ctrl) UiPickToggle(i), uit.drag = -1;
            else if (!UiPicked(i)) UiPickSet(&i, 1);
            if (it->page) uiv.page = it->page;
        }
        if (over && shu.in.rpressed) {
            UiMenuOpen(i, -1, -1);
            shu.in.rpressed = false;
        }
        if (over && uit.dragging) {
            const f32 at = (shu.in.my - row.y) / rh;
            const bool panel = it->kind == SC_PANEL && !it->use;
            uit.drop = i;
            uit.drop_where = panel ? (at < 0.25f ? 0 : at > 0.75f && !(rows[k].folds && !rows[k].shut) ? 1 : 2) : at < 0.5f ? 0 : 1;
            if (uit.drop_where == 2) ShOutline(row, t->accent);
            else ShFill((ShRect){row.x + ShDp(4) + (f32)rows[k].depth * ShDp(12), uit.drop_where ? row.y + rh - 1 : row.y - 1, row.w - ShDp(8) - (f32)rows[k].depth * ShDp(12), 2}, t->accent);
        }
    }
    if (!n) ShTextWrap(SH_FONT_BODY, (ShRect){area.x + ShDp(6), area.y + ShDp(6), area.w - ShDp(12), ShDp(60)}, 12, t->dim, "Ekranda öğe yok. Tuvale sağ tıkla: Ekle.", 3);
    if (uit.drag >= 0 && shu.in.down && fabsf(shu.in.my - uit.press_y) > ShDp(5)) uit.dragging = true;
    if (uit.drag >= 0 && !shu.in.down) {
        if (uit.dragging && uit.drop >= 0) {
            static char names[MAG_SCREEN_ITEMS][32];
            int list[MAG_SCREEN_ITEMS], tops[MAG_SCREEN_ITEMS];
            const int count = EdUiTops(d, list, UiPickList(list), tops);
            char target[32];
            const int to = EdUiRoot(d, uit.drop); // bilesenin icine birakilmaz: yanina
            const int where = to == uit.drop ? uit.drop_where : 1;
            strcpy_s(target, sizeof(target), d->item[to].name);
            for (int k = 0; k < count; ++k) strcpy_s(names[k], 32, d->item[tops[k]].name);
            bool ok = count > 0;
            int last = -1;
            for (int k = 0; k < count && ok; ++k) { // her tasimadan sonra numaralar degisir: adla bul
                int item = -1, at = -1, before = -1;
                for (int j = 0; j < ed_ui.def.count; ++j) {
                    if (!strcmp(ed_ui.def.item[j].name, names[where == 1 ? count - 1 - k : k])) item = j;
                    if (!strcmp(ed_ui.def.item[j].name, target)) at = j;
                }
                if (item < 0 || at < 0 || item == at) continue;
                const int parent = where == 2 ? at : ed_ui.def.item[at].parent;
                if (where == 0) before = at;
                else if (where == 1) // sonraki kardesin onune
                    for (int j = at + 1; j < ed_ui.def.count && before < 0; ++j)
                        if (ed_ui.def.item[j].parent == parent && j != item) before = j;
                last = EdUiPlaceIn(item, parent, before);
                ok = last >= 0;
            }
            if (ok && last >= 0) UiPickSet(&last, 1);
            UiStatus(ok, "Taşındı: listede alttaki öğe öndedir, ekrandaki yeri aynı.");
        } else if (!uit.dragging && UiPicked(uit.drag) && uit.count > 1)
            UiPickSet(&uit.drag, 1);
        uit.drag = -1, uit.dragging = false;
    }
    if (ShHover(area) && shu.in.rpressed) UiMenuOpen(-1, -1, -1), shu.in.rpressed = false;
    const ShRect add = {r.x, r.y + r.h - ShDp(30), r.w, ShDp(28)};
    if (LoRowButton(ShId("ui.treeadd", 0), add, "+ Öğe ekle", false)) {
        uit.at_x = -1, uit.menu_x = add.x, uit.menu_y = add.y;
        uit.parent = uiv.sel >= 0 && d->item[uiv.sel].kind == SC_PANEL && !d->item[uiv.sel].use ? uiv.sel : d->component && d->count ? 0 : -1;
        ShFieldMenuOpen(ShId("ui.cadd", 0), add.x, add.y, ui_kind_labels, SC_KINDS);
    }
}
// --- Sag panel -----------------------------------------------------------------------------------------------------------
static bool UiManyForm(AnRows* L) { // birden cok oge
    const MagScreenDef* d = &ed_ui.def;
    int list[MAG_SCREEN_ITEMS];
    const int n = UiPickList(list);
    if (n < 2) return false;
    char head[48];
    snprintf(head, sizeof(head), "%d öğe seçili", n);
    AnHead(L, head);
    AnInfo(L, "Birlikte taşınır. Shift+tık ekler ya da çıkarır.");
    const ShRect row = AnNext(L);
    static const char* marks[6] = {"Sol", "Orta", "Sağ", "Üst", "Orta", "Alt"};
    const f32 w = (row.w - ShDp(15)) / 6;
    for (int k = 0; k < 6 && AnShown(L, row); ++k)
        if (LoRowButton(ShId("ui.malign", k), (ShRect){row.x + (f32)k * (w + ShDp(3)), row.y, w, row.h}, marks[k], false)) {
            UiStatus(EdUiAlignMany(list, n, k), "Birbirine hizalandı.");
            return true;
        }
    static const struct {
        int act;
        const char *id, *label, *hint;
    } acts[] = {{UM_SPREADX, "ui.mspread", "Yatay aralıkları eşitle", "En soldaki ve en sağdaki yerinde kalır, aradakiler eşit aralıkla dizilir."},
                {UM_SPREADY, "ui.mspread", "Dikey aralıkları eşitle", "En üstteki ve en alttaki yerinde kalır, aradakiler eşit aralıkla dizilir."},
                {UM_GROUP, "ui.mgroup", "Grupla (Ctrl+G)", "Görünmez bir panele konur: birlikte taşınır, birlikte gizlenir. İçine çift tıkla girilir."},
                {UM_MAKE, "ui.mmake", "Bileşen yap", "Bir kez çiz, birçok ekranda kullan: bileşen değişince hepsi değişir."},
                {UM_DUP, "ui.mdup", "Çoğalt (Ctrl+D)", NULL},
                {UM_COPY, "ui.mcopy", "Kopyala (Ctrl+C)", "Başka bir ekranı açıp Ctrl+V ile yapıştırabilirsin."},
                {UM_DEL, "ui.mdel", "Sil (Delete)", NULL}};
    for (int k = 0; k < (int)(sizeof(acts) / sizeof(*acts)); ++k) {
        if ((k < 2 && n < 3) || (acts[k].act == UM_MAKE && d->component)) continue;
        const bool go = AnBtn(L, acts[k].id, acts[k].act == UM_SPREADY, acts[k].label, false);
        if (acts[k].hint) AnHint(L, acts[k].hint);
        if (go) {
            UiDo(acts[k].act);
            return true;
        }
    }
    AnHead(L, "HEPSİNİN AYARI");
    // Deger ilk ogeninkidir; degisince secilenlerin hepsine yazilir.
    const MagScreenItem* it = &d->item[list[0]];
    static const char* const keys[2] = {"color", "fill"};
    static const char* const labels[2] = {"Yazı rengi", "Zemin rengi"};
    const u32 now[2] = {it->color ? it->color : d->text, it->fill ? it->fill : d->panel};
    char key[16] = "", value[80] = "";
    for (int k = 0; k < 2; ++k) {
        u32 c = now[k] & 0xFFFFFF;
        char id[16];
        snprintf(id, sizeof(id), "ui.mc%d", k);
        if (UiColorRow(L, id, labels[k], &c)) strcpy_s(key, sizeof(key), keys[k]), snprintf(value, sizeof(value), "%06X", c & 0xFFFFFF);
    }
    int size = it->size, page = it->page;
    if (AnNum(L, "ui.msize", 0, "Yazı boyu", &size, 1, 4, 1)) strcpy_s(key, sizeof(key), "size"), snprintf(value, sizeof(value), "%d", size);
    if (d->pages && AnNum(L, "ui.mpage", 0, "Sayfa (0: hepsi)", &page, 0, 20, 1)) strcpy_s(key, sizeof(key), "page"), snprintf(value, sizeof(value), "%d", page);
    char show[64];
    strcpy_s(show, sizeof(show), it->show);
    if (AnCond(L, "ui.mshow", 0, "Ne zaman görünür", show, sizeof(show))) strcpy_s(key, sizeof(key), "show"), strcpy_s(value, sizeof(value), show);
    if (key[0]) {
        static MagScreenDef def;
        bool ok = EdUiBegin(&def);
        for (int k = 0; k < n && ok; ++k) {
            const bool text = strcmp(key, "color") && strcmp(key, "size");
            if (!text && def.item[list[k]].kind == SC_IMAGE) continue;
            ok = ExScreenSetOn(&def, list[k], key, value);
        }
        UiStatus(ok && EdUiCommit(&def), "Seçilenlerin hepsine yazıldı.");
        return true;
    }
    return false;
}
static int UiHosts(int component, int* out, int cap) { // bilesenin durdugu ekranlar
    char ref[80];
    int n = 0;
    snprintf(ref, sizeof(ref), " @%s ", ed.project.entries[component].id);
    for (int a = 0; a < ed.project.count && n < cap; ++a) {
        static char text[EX_BYTES];
        wchar_t path[1024];
        if (ed.project.entries[a].type != MAG_CONTENT_UI || a == component || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (const char* p = strstr(text, "\nuse "); p; p = strstr(p + 5, "\nuse ")) {
            const char *at = strstr(p, ref), *end = strchr(p + 1, '\n');
            if (at && (!end || at < end)) {
                out[n++] = a;
                break;
            }
        }
    }
    return n;
}
static void UiComponentForm(AnRows* L) { // acik dosya bir bilesen
    static int hosts[64], count, seen_asset = -1;
    static unsigned seen = 0xFFFFFFFFu;
    if (seen != ed_revision || seen_asset != uiv.asset) seen = ed_revision, seen_asset = uiv.asset, count = UiHosts(uiv.asset, hosts, 64);
    AnHead(L, "BİLEŞEN");
    AnInfo(L, "Burada değişen her şey kullanıldığı bütün ekranlarda değişir.");
    char label[128];
    snprintf(label, sizeof(label), count ? "Kullanan ekran: %d" : "Henüz hiçbir ekranda kullanılmıyor.", count);
    AnInfo(L, label);
    for (int k = 0; k < count; ++k) {
        char name[96];
        ShFriendlyName(ed.project.entries[hosts[k]].id, name, sizeof(name));
        snprintf(label, sizeof(label), "%s ekranını aç", name);
        if (AnBtn(L, "ui.host", k, label, false)) uiv.goto_asset = hosts[k], uiv.goto_item = -1;
    }
}
static bool UiUseForm(AnRows* L, const MagScreenDef* d) { // secili oge bir bilesenden geliyor
    const MagScreenItem* it = &d->item[uiv.sel];
    if (!it->use) return false;
    const MagScreenUse* u = &d->use[it->use - 1];
    const bool root = uiv.sel == u->first;
    char name[96], label[160];
    ShFriendlyName(u->ref + 1, name, sizeof(name));
    AnHead(L, "BİLEŞENDEN GELİYOR");
    snprintf(label, sizeof(label), root ? "%s bileşeni. Yeri burada, boyu ve içi bileşende değişir." : "%s bileşeninin öğesi: buradaki değişiklik yalnız bu ekranda.", name);
    AnInfo(L, label);
    if (AnBtn(L, "ui.useopen", 0, "Bileşeni aç", false)) return UiDo(UM_OPEN), true;
    AnHint(L, "Bileşenin kendisini açar: oradaki değişiklik bütün ekranlara yansır.");
    if (EdUiChanged(uiv.sel)) {
        if (AnBtn(L, "ui.userevert", 0, "Bileşendeki hâline döndür", false)) return UiDo(UM_REVERT), true;
        AnHint(L, "Bu ekranda yapılan değişiklikleri siler.");
    }
    if (!root) {
        if (AnBtn(L, "ui.useroot", 0, "Bileşenin bütününü seç", false)) {
            UiPickSet(&u->first, 1);
            return true;
        }
        return false;
    }
    if (AnBtn(L, "ui.usedetach", 0, "Bileşenden ayır", false)) return UiDo(UM_DETACH), true;
    AnHint(L, "Buradaki kopya bağımsız öğelere döner; bileşen değişince artık değişmez.");
    for (int k = 1; k < u->count; ++k) { // icindekiler: tikla, burada degistir
        const MagScreenItem* c = &d->item[u->first + k];
        const char* child = c->name + strlen(it->name) + 1;
        snprintf(label, sizeof(label), "%s%s%s%s", EdUiChanged(u->first + k) ? "● " : "", c->text[0] ? c->text : child, c->text[0] ? " · " : "", c->text[0] ? child : "");
        if (AnBtn(L, "ui.usechild", k, label, false)) {
            const int at = u->first + k;
            UiPickSet(&at, 1);
            return true;
        }
    }
    return false;
}
static bool UiNavForm(AnRows* L, const MagScreenDef* d) {
    MagScreenNavIssue issue[MAG_NAV_MAX];
    const int n = MagScreenNavCheck(d, issue, MAG_NAV_MAX);
    AnHead(L, "GEZİNME");
    (void)AnTog(L, "ui.nav", 0, "Tuvalde göster", &uit.nav);
    AnHint(L, "Sayılar Tab sırasını, çizgiler seçili öğeden ok tuşlarıyla gidilen yeri gösterir.");
    if (!n) AnInfo(L, "Her düğmeye klavyeyle ulaşılıyor, sorun yok.");
    for (int k = 0; k < n; ++k) {
        char text[200];
        EdUiNavText(d, &issue[k], text, sizeof(text));
        const bool go = AnBtn(L, "ui.navissue", k, text, false);
        AnHint(L, text);
        if (go && issue[k].item >= 0) {
            UiPickSet(&issue[k].item, 1);
            if (d->item[issue[k].item].page) uiv.page = d->item[issue[k].item].page;
            uit.nav = true;
            return true;
        }
    }
    if (AnBtn(L, "ui.navfix", 0, "Tab sırasını yerleşime göre düzelt", false)) {
        UiStatus(EdUiFixOrder(), "Tab sırası yukarıdan aşağıya, soldan sağa.");
        return true;
    }
    return false;
}
static int UiSelected(void) {
    int list[MAG_SCREEN_ITEMS];
    return UiPickList(list);
}
static int UiListTab(ShRect r) { // Ekranlar | Ogeler (acik ekranin agaci)
    const bool open = uiv.asset >= 0 && !uiv.gallery && ed_ui.ok;
    static const char* const labels[2] = {"Ekranlar", "Öğeler"};
    f32 x = r.x;
    for (int k = 0; k < (open ? 2 : 1); ++k) {
        const f32 w = fminf(ShTabWidth(labels[k]), open ? r.w * ShTabWidth(labels[k]) / (ShTabWidth(labels[0]) + ShTabWidth(labels[1])) : r.w);
        if (ShTab(ShId("ui.tab", k), (ShRect){x, r.y, w, r.h}, labels[k], (open ? uit.tab : 0) == k)) uit.tab = k;
        x += w;
    }
    return open ? uit.tab : 0;
}
