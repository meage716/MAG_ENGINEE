// Dunya paneli (Eksikler 14, 28.7): onizlemede oynanan oyunun butun hali ve nedeni. "Degerler": oda, can, bayrak, sayi, esya,
// gorev, stat; her satirda son degisimin ani ve nedeni, tiklayinca gecmisi. "Akis": olaylar ve degisiklikler sirayla.
// Deger buradan degistirilir (dal denemek icin), degisimin anina gidilir, nedenin yeri (betik satiri, konusma karti) acilir,
// bayragi ya da sayiyi kimin yazdigi ve okudugu gorulur. Test ve Yazilimci rolunde ayni panel. Model: editor_world.c.
static struct {
    int view, kind, sel_kind, sel_id, menu_row; // view 0 degerler, 1 akis; kind: 0 hepsi, 1 + ED_W_...
    bool changed; // yalniz degisenler
    char find[48];
    f32 scroll, flow_scroll, past_scroll;
    char status[200];
    ULONGLONG said; // iletinin zamani: birkac saniye sonra gider
    char shown[200];
} wpan = {.sel_kind = -1, .menu_row = -1};
static int wv_go_asset = -1, wv_go_line; // nedenin yeri (shell.c acar)
static char wv_uses[64]; // adi kim kullaniyor penceresi (shell.c)
static f32 WvScroll(ShRect list, f32 total, f32 at) {
    if (ShHover(list) && shu.in.wheel) at -= shu.in.wheel * ShDp(60);
    if (at > total - list.h) at = total - list.h;
    return at < 0 ? 0 : at;
}
static const char* WvTime(i64 step, char* out, size_t cap) {
    snprintf(out, cap, "%d:%04.1f", (int)(step / 3600), (double)(step % 3600) / 60.0);
    return out;
}
static i64 WvNow(int kind, int id) {
    if (kind == ED_W_ROOM) return Here();
    if (kind == ED_W_HEALTH) return MagHealth();
    if (kind == ED_W_FLAG) return MagFlag(id);
    if (kind == ED_W_VALUE) return MagValue(id);
    if (kind == ED_W_ITEM) return ItemCount(id);
    if (kind == ED_W_QUEST) return Quest(id) < 0 ? 0 : Quest(id);
    if (kind == ED_W_QSTEP) return QuestStep(id) < 0 ? 0 : QuestStep(id);
    if (kind == ED_W_STAT) return (i64)roundf(Stat(PLAYER, MAG_STAT_BASE + id) * 1000.0f);
    return 0;
}
// Degeri elle degistir: kayda "elle" diye yazilir.
static void WvSet(int kind, int id, i64 v) {
    bool ok = false;
    if (kind == ED_W_HEALTH) ok = Set(PLAYER, HEALTH, (f32)v);
    else if (kind == ED_W_FLAG) ok = MagSetFlag(id, v != 0);
    else if (kind == ED_W_VALUE) ok = MagSetValue(id, v);
    else if (kind == ED_W_ITEM) ok = v > ItemCount(id) ? AddItem(id, (int)v - ItemCount(id)) : v < ItemCount(id) && SpendItem(id, ItemCount(id) - (int)v);
    else if (kind == ED_W_STAT) ok = Set(PLAYER, MAG_STAT_BASE + id, (f32)v / 1000.0f);
    if (ok) EdWorldDiff("Elle değiştirildi (editörden)");
    snprintf(wpan.status, sizeof(wpan.status), "%s", ok ? "Önizlemede değişti: oyun bu değerle sürer." : "Bu değer bu hâle getirilemedi.");
}
static void WvGoCause(const EdWorldRow* r) {
    if (r->asset < 0) {
        snprintf(wpan.status, sizeof(wpan.status), "Bu değişimin gidilecek bir yeri yok: %.120s.", r->cause);
        return;
    }
    wv_go_asset = r->asset, wv_go_line = r->line;
}
static void WvGoMoment(const EdWorldRow* r) { // degismeden hemen onceki an
    if (ShPvSeek(r->step)) snprintf(wpan.status, sizeof(wpan.status), "Değişmeden hemen önceki an: kare kare ilerlet ya da oynat.");
    else snprintf(wpan.status, sizeof(wpan.status), "%s", sh_pv.status);
}
static void WvMenu(int row) { // akistaki ya da gecmisteki satira sag tik
    const EdWorldRow* r = &ed_world_now.row[row];
    const bool named = r->kind == ED_W_FLAG || r->kind == ED_W_VALUE;
    const char* items[4] = {"O ana git", r->asset >= 0 ? "Nedenin yerini aç" : "!Nedenin yerini aç", named ? "Kim yazıyor, kim okuyor" : "!Kim yazıyor, kim okuyor", "Bu anı yapay zekâ için paketle…"};
    wpan.menu_row = row;
    ShFieldMenuOpen(ShId("wv.menu", 0), shu.in.mx, shu.in.my, items, 4);
    shu.in.rpressed = false;
}
static u32 WvColor(int kind) {
    static const u32 colors[ED_W_KINDS] = {0x8A94A0, 0x61AFEF, 0xE0605A, 0x5FBF77, 0xE5C07B, 0xC9A26A, 0xC678DD, 0xC678DD, 0x56B6C2};
    return colors[kind];
}
static bool WvMatch(const char* text) { return !wpan.find[0] || ShMatch(text, wpan.find); }
// --- Degerler ----------------------------------------------------------------------------------------------------------
static int WvList(short* kinds, short* ids, int cap) { // gorunecek degerler
    static const int limits[ED_W_KINDS] = {[ED_W_ROOM] = 1, [ED_W_HEALTH] = 1, [ED_W_QUEST] = MN_QUESTS, [ED_W_QSTEP] = MN_QUESTS};
    int n = 0;
    for (int k = ED_W_ROOM; k < ED_W_KINDS; ++k) {
        if (wpan.kind && wpan.kind - 1 != k) continue;
        const int count = k == ED_W_FLAG ? mag_project.flag_count : k == ED_W_VALUE ? mag_project.value_count : k == ED_W_ITEM ? MAG_ITEM_LIMIT : k == ED_W_STAT ? mag_project.stat_count : limits[k];
        for (int i = 0; i < count && n < cap; ++i) {
            if (k == ED_W_HEALTH && !mag_combat_enabled) continue;
            if (k == ED_W_ITEM && !mag_items[i].defined) continue;
            if ((k == ED_W_QUEST || k == ED_W_QSTEP) && (!mag_narrative.enabled || !mag_narrative_def.quests[i].defined)) continue;
            if (!WvMatch(EdWorldName(k, i)) || (wpan.changed && EdWorldLast(k, i) < 0)) continue;
            kinds[n] = (short)k, ids[n++] = (short)i;
        }
    }
    return n;
}
static void WvValues(ShRect r) {
    const ShTheme* t = &shu.theme;
    enum { WV_ROWS = 2048 };
    static short kinds[WV_ROWS], ids[WV_ROWS];
    const int n = WvList(kinds, ids, WV_ROWS);
    const f32 rh = ShDp(26), step = rh + ShDp(2), bw = ShDp(22);
    wpan.scroll = WvScroll(r, step * (f32)n, wpan.scroll);
    if (!n) ShTextWrap(SH_FONT_BODY, r, 12, t->dim, wpan.changed ? "Henüz değişen bir şey yok: önizlemede oyna." : "Bu ada uyan değer yok.", 2);
    const f32 name_w = r.w * 0.30f, value_w = fmaxf(ShDp(96), r.w * 0.20f);
    for (int i = 0; i < n; ++i) {
        ShRect row = {r.x, r.y + step * (f32)i - wpan.scroll, r.w, rh};
        if (row.y < r.y - 0.5f || row.y + row.h > r.y + r.h + 0.5f) continue;
        const int kind = kinds[i], id = ids[i], last = EdWorldLast(kind, id);
        const i64 now = WvNow(kind, id);
        const uint64_t at = ShId("wv.row", kind * 4096 + id);
        ShFieldSeen(at, row);
        const bool sel = wpan.sel_kind == kind && wpan.sel_id == id;
        const bool fresh = last >= 0 && ReplayStep() - ed_world_now.row[last].step < 90; // yeni degisen parlar
        ShFillRound(row, 4, sel ? t->accent_soft : ShHover(row) ? t->hover : fresh ? ShMix(t->panel, WvColor(kind), 0.25f) : t->panel);
        ShFill((ShRect){row.x, row.y + ShDp(4), ShDp(3), row.h - ShDp(8)}, WvColor(kind));
        char text[200], when[24];
        ShTextFit(SH_FONT_BODY, (ShRect){row.x + ShDp(9), row.y, name_w - ShDp(9), row.h}, 13, t->text, EdWorldName(kind, id), SH_ALIGN_LEFT);
        EdWorldValueText(kind, now, text, sizeof(text));
        ShRect v = {row.x + name_w, row.y, value_w, row.h};
        const bool flag = kind == ED_W_FLAG, number = kind == ED_W_VALUE || kind == ED_W_ITEM || kind == ED_W_HEALTH || kind == ED_W_STAT;
        const bool on_value = (flag || number) && ShHover(v); // degerin dugmeleri satiri secmez
        if (flag) { // tikla: ac/kapat
            ShRect b = {v.x, v.y + ShDp(2), fminf(ShDp(64), v.w), v.h - ShDp(4)};
            ShFieldSeen(ShId("wv.flag", id), b);
            if (LoRowButton(ShId("wv.flag", id), b, text, now != 0)) WvSet(kind, id, !now);
        } else {
            ShTextFit(SH_FONT_BOLD, (ShRect){v.x, v.y, number ? v.w - bw * 2 - ShDp(6) : v.w, v.h}, 13, t->text, text, SH_ALIGN_LEFT);
            if (number) {
                ShRect less = {v.x + v.w - bw * 2 - ShDp(4), v.y + ShDp(2), bw, v.h - ShDp(4)}, more = {v.x + v.w - bw - ShDp(2), less.y, bw, less.h};
                const i64 by = (kind == ED_W_STAT ? 1000 : 1) * (shu.in.shift ? 10 : 1);
                ShFieldSeen(ShId("wv.less", kind * 4096 + id), less), ShFieldSeen(ShId("wv.more", kind * 4096 + id), more);
                if (LoSmallButton(ShId("wv.less", kind * 4096 + id), less, "−")) WvSet(kind, id, kind == ED_W_ITEM && now < by ? 0 : now - by);
                if (LoSmallButton(ShId("wv.more", kind * 4096 + id), more, "+")) WvSet(kind, id, now + by);
            }
        }
        if (last >= 0) snprintf(text, sizeof(text), "%s  %s", WvTime(ed_world_now.row[last].step, when, sizeof(when)), ed_world_now.row[last].cause);
        else strcpy_s(text, sizeof(text), "değişmedi");
        ShPvLine((ShRect){v.x + v.w + ShDp(8), row.y, row.x + row.w - v.x - v.w - ShDp(14), row.h}, 12, t->dim, text);
        if (!on_value && ShClick(at, row)) wpan.sel_kind = sel ? -1 : kind, wpan.sel_id = id, wpan.past_scroll = 0;
        if (ShHover(row) && shu.in.rpressed && last >= 0) WvMenu(last);
    }
}
// Bir satir: an, once -> sonra, neden. Donus: satir tiklandi.
static bool WvRow(const char* key, int index, ShRect row, bool names) {
    const ShTheme* t = &shu.theme;
    const EdWorldRow* e = &ed_world_now.row[index];
    const uint64_t id = ShId(key, index);
    ShFieldSeen(id, row);
    if (ShHover(row)) ShFillRound(row, 4, t->hover);
    char when[24], from[48], to[48], text[260];
    ShPvLine((ShRect){row.x + ShDp(4), row.y, ShDp(52), row.h}, 12, t->dim, WvTime(e->step, when, sizeof(when)));
    if (e->kind == ED_W_EVENT) snprintf(text, sizeof(text), "%s", e->cause);
    else {
        EdWorldValueText(e->kind, e->before, from, sizeof(from)), EdWorldValueText(e->kind, e->after, to, sizeof(to));
        snprintf(text, sizeof(text), "%s%s%s → %s", names ? EdWorldName(e->kind, e->id) : "", names ? ": " : "", from, to);
    }
    const bool future = EdWorldFuture(e); // geri sarildi: soluk
    const f32 split = e->kind == ED_W_EVENT ? row.w - ShDp(64) : (row.w - ShDp(64)) * (names ? 0.45f : 0.3f);
    ShPvLine((ShRect){row.x + ShDp(58), row.y, split, row.h}, 13, future ? ShMix(t->panel_alt, t->dim, 0.6f) : e->kind == ED_W_EVENT ? t->dim : WvColor(e->kind), text);
    if (e->kind != ED_W_EVENT) ShPvLine((ShRect){row.x + ShDp(64) + split, row.y, row.w - ShDp(68) - split, row.h}, 12, future ? ShMix(t->panel_alt, t->dim, 0.6f) : t->text, e->cause);
    if (ShHover(row) && shu.in.rpressed) WvMenu(index);
    return ShClick(id, row);
}
static void WvPast(ShRect r) { // secili degerin gecmisi, yeniden eskiye
    const ShTheme* t = &shu.theme;
    ShFill((ShRect){r.x, r.y, r.w, 1}, t->border);
    char text[160], shown[64];
    EdWorldValueText(wpan.sel_kind, WvNow(wpan.sel_kind, wpan.sel_id), shown, sizeof(shown));
    snprintf(text, sizeof(text), "%s: %s", EdWorldName(wpan.sel_kind, wpan.sel_id), shown);
    const bool named = wpan.sel_kind == ED_W_FLAG || wpan.sel_kind == ED_W_VALUE;
    const f32 bw = named ? fminf(ShDp(170), r.w * 0.45f) : 0;
    ShPvLine((ShRect){r.x + ShDp(4), r.y + ShDp(6), r.w - bw - ShDp(10), ShDp(22)}, 14, t->text, text);
    if (named) {
        ShRect b = {r.x + r.w - bw, r.y + ShDp(5), bw, ShDp(24)};
        ShFieldSeen(ShId("wv.uses", 0), b);
        if (LoRowButton(ShId("wv.uses", 0), b, "Kim yazıyor, okuyor", false)) strcpy_s(wv_uses, sizeof(wv_uses), EdWorldName(wpan.sel_kind, wpan.sel_id));
    }
    ShRect list = {r.x, r.y + ShDp(34), r.w, r.h - ShDp(34)};
    static int rows[ED_WORLD_ROWS];
    int n = 0;
    for (int i = ed_world_now.count - 1; i >= 0; --i)
        if (ed_world_now.row[i].kind == wpan.sel_kind && ed_world_now.row[i].id == wpan.sel_id) rows[n++] = i;
    const f32 step = ShDp(24);
    wpan.past_scroll = WvScroll(list, step * (f32)n, wpan.past_scroll);
    if (!n) ShPvLine((ShRect){list.x + ShDp(4), list.y, list.w, ShDp(22)}, 12, t->dim, "Bu oynayışta hiç değişmedi.");
    for (int i = 0; i < n; ++i) {
        ShRect row = {list.x, list.y + step * (f32)i - wpan.past_scroll, list.w, step};
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        if (WvRow("wv.past", rows[i], row, false)) WvGoMoment(&ed_world_now.row[rows[i]]);
        ShHint(row, "Tıkla: değişmeden hemen önceki ana git. Sağ tık: nedenin yerini aç.");
    }
}
static void WvFlow(ShRect r) {
    static int rows[ED_WORLD_ROWS];
    int n = 0;
    char text[300];
    for (int i = ed_world_now.count - 1; i >= 0; --i) {
        const EdWorldRow* e = &ed_world_now.row[i];
        if (wpan.kind && e->kind != wpan.kind - 1) continue;
        if (wpan.changed && e->kind == ED_W_EVENT) continue;
        snprintf(text, sizeof(text), "%s %s", e->kind == ED_W_EVENT ? "" : EdWorldName(e->kind, e->id), e->cause);
        if (WvMatch(text)) rows[n++] = i;
    }
    const f32 step = ShDp(24);
    wpan.flow_scroll = WvScroll(r, step * (f32)n, wpan.flow_scroll);
    if (!n) ShTextWrap(SH_FONT_BODY, r, 12, shu.theme.dim, "Önizlemede oyna: kullanılan her nesne, çalışan her olay ve değişen her değer sırayla burada görünür.", 3);
    for (int i = 0; i < n; ++i) {
        ShRect row = {r.x, r.y + step * (f32)i - wpan.flow_scroll, r.w, step};
        if (row.y < r.y - 0.5f || row.y + row.h > r.y + r.h + 0.5f) continue;
        if (WvRow("wv.flow", rows[i], row, true)) WvGoMoment(&ed_world_now.row[rows[i]]);
        ShHint(row, "Tıkla: o ana git. Sağ tık: nedenin yerini aç.");
    }
}
static void WvPanel(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    r = ShInset(r, 8);
    int picked = -1;
    if (ShFieldMenuPicked(ShId("wv.menu", 0), &picked) && wpan.menu_row >= 0 && wpan.menu_row < ed_world_now.count) {
        const EdWorldRow* e = &ed_world_now.row[wpan.menu_row];
        if (picked == 0) WvGoMoment(e);
        if (picked == 1) WvGoCause(e);
        if (picked == 2) strcpy_s(wv_uses, sizeof(wv_uses), EdWorldName(e->kind, e->id));
        if (picked == 3) EdExportMoment();
    }
    if (!mag_started || !sh_pv.running) {
        ShTextWrap(SH_FONT_BODY, r, 13, t->dim, "Önizleme çalışmıyor. Oyun başlayınca bütün değerleri, son ne zaman ve neden değiştikleri burada görünür.", 3);
        return;
    }
    const f32 h = ShDp(26);
    static const char* const views[2] = {"Değerler", "Akış"};
    f32 x = r.x;
    for (int i = 0; i < 2; ++i) {
        ShRect tab = {x, r.y, ShTabWidth(views[i]), h};
        ShFieldSeen(ShId("wv.view", i), tab);
        if (ShTab(ShId("wv.view", i), tab, views[i], wpan.view == i)) wpan.view = i;
        x += tab.w + ShDp(2);
    }
    char clock[64], when[24];
    snprintf(clock, sizeof(clock), "%s%s", WvTime(ReplayStep(), when, sizeof(when)), sh_pv.paused ? " · duraklatıldı" : "");
    ShPvLine((ShRect){x + ShDp(8), r.y, r.x + r.w - x - ShDp(8), h}, 12, t->dim, clock);
    f32 y = r.y + h + ShDp(4);
    // Ara, tur, yalniz degisenler: dar panelde iki satir.
    const bool narrow = r.w < ShDp(430);
    const f32 fw = narrow ? r.w : r.w * 0.38f;
    (void)ShFieldText(ShId("wv.find", 0), (ShRect){r.x, y, fw, h}, "Ara", wpan.find, sizeof(wpan.find));
    f32 rest_x = narrow ? r.x : r.x + fw + ShDp(6), rest = narrow ? r.w : r.w - fw - ShDp(6);
    if (narrow) y += h + ShDp(4);
    const char* kinds[ED_W_KINDS + 1] = {"Hepsi"};
    for (int i = 0; i < ED_W_KINDS; ++i) kinds[i + 1] = ed_world_kinds[i];
    int kind = -1;
    if (ShFieldChoice(ShId("wv.kind", 0), (ShRect){rest_x, y, rest * 0.5f - ShDp(3), h}, "Tür", kinds[wpan.kind], kinds, ED_W_KINDS + 1, &kind) && kind >= 0) wpan.kind = kind, wpan.scroll = wpan.flow_scroll = 0;
    (void)ShFieldToggle(ShId("wv.changed", 0), (ShRect){rest_x + rest * 0.5f + ShDp(3), y, rest * 0.5f - ShDp(3), h}, "Yalnız değişen", &wpan.changed);
    y += h + ShDp(6);
    if (strcmp(wpan.status, wpan.shown)) strcpy_s(wpan.shown, sizeof(wpan.shown), wpan.status), wpan.said = GetTickCount64();
    if (wpan.status[0] && GetTickCount64() - wpan.said > 8000) wpan.status[0] = wpan.shown[0] = 0;
    if (wpan.status[0]) {
        ShPvLine((ShRect){r.x, r.y + r.h - ShDp(18), r.w, ShDp(18)}, 12, 0xE5C07B, wpan.status);
        r.h -= ShDp(20);
    }
    ShRect body = {r.x, y, r.w, r.y + r.h - y};
    if (wpan.view == 1) {
        WvFlow(body);
        return;
    }
    if (wpan.sel_kind > 0) {
        const f32 past = fminf(ShDp(190), body.h * 0.45f);
        WvPast((ShRect){body.x, body.y + body.h - past, body.w, past});
        body.h -= past + ShDp(4);
    }
    WvValues(body);
}
