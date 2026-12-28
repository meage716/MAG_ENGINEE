// Ozellik alanlari (Asama 25.4c): rol ekranlarinin her degeri duzenlemesi icin ortak denetimler.
//
// Her alan bir satirdir: solda etiket, sagda deger. Sayi: kutuya tiklayip yaz (Enter/baska yere tikla yazar, Esc birakir),
// kutuyu yatay surukle (birakinca yazar) ya da -/+ ile adim. Metin: tikla, yaz. Secim: tiklayinca liste acilir (ustte
// cizilir, disina tiklamak kapatir). Renk: hazir renk listesi ve onaltilik yazim. Ac/kapa. Alanlar degisince true doner;
// cagiran degeri dosyaya yazar. Yazilan deger Enter beklemez: baska yere tiklama, Tab, kaydirma, Ctrl+Z, rol degisimi ve
// pencere kapanisi once onu kaydeder (ShFrame'in kayit karesi); canli alanlarda (ShFieldsLive) yazmaya ara verince de.
// Tab / Shift+Tab alandan alana gecer, gorunmeyen alan kaydirilir; ipucu ShHint. Liste kareyi en son cizer (ShFieldsEnd) ve tiklamayi alttaki denetimlerden once alir
// (ShFieldsBegin).

enum { SH_POPUP_ITEMS = 1024 }; // odadaki her nesnenin olaylari sigar
static struct {
    uint64_t edit; // yazilan alan (shu.focus ile)
    char text[512]; // yazilan metin
    char base[512]; // alanin kayitli degeri (degisirse, or. geri al, yazi tazelenir)
    char out[512]; // bu karede kaydedilecek metin (ShFieldTyping true dondugunde)
    int caret, view; // imlec ve gorunen ilk bayt
    bool all, all_next; // hepsi secili (Tab, Ctrl+A, cift tik): yazinca silinir
    bool dirty; // kaydedilmemis yazim var
    bool flush, reload; // kayit karesi / geri aldan sonra yaziyi tazele
    bool live, live_commit; // canli kayit kapsami / bu kayit yazarken oldu
    bool sent, accepted; // son kayit gonderildi / deger degisti (kabul)
    int settled; // son kayittan bu yana kare
    double typed_ms, due_ms; // son tus; zamanlayiciya bir kez bildirilen
    struct {
        uint64_t id, panel;
        f32 dy; // gorunmeyen alan: panelin kaymasi gereken miktar
        bool hidden;
    } tab[512]; // bu karedeki yazi alanlari, cizim sirasiyla
    int tab_count;
    uint64_t last_focus, reveal; // reveal: kaydirilacak panel
    f32 reveal_dy;
    bool again; // odak/kaydirma degisti: bir kare daha ciz
    char hint[640], hint_was[640];
    ShRect hint_box;
    double hint_ms;
    bool hint_now, hint_due;
    uint64_t drag; // suruklenen sayi alani
    f32 drag_x;
    int drag_value, drag_now;
    bool drag_moved;
    uint64_t popup; // acik liste (sahibi)
    ShRect anchor; // listenin altinda acildigi satir
    int count, scroll, picked; // picked: bu karede secilen (-1 yok)
    uint64_t picked_for;
    char items[SH_POPUP_ITEMS][64];
    ShRect box; // listenin son yeri
    int lines;
    bool grid; // 25.4d: kucuk resim izgarasi (ogeler @image.x; ilki "(yok)" olabilir)
    char find[40]; // acik listede yazilan arama (28.2): yalniz uyan ogeler gorunur
    int map[SH_POPUP_ITEMS], shown, at; // gorunen ogelerin asil sirasi; at: ok tuslarinin durdugu satir (-1 yok)
    f32 head; // arama satirinin yuksekligi (kisa listede yalniz yazinca)
} shf = {0};
// Son karede cizilen alanlarin yeri (testler alana tiklar).
typedef struct {
    uint64_t id;
    ShRect r;
} ShFieldPlace;
static ShFieldPlace shf_seen[4096]; // 27.5: her tiklanabilir denetim (ShClick) de yazilir
static int shf_seen_count;
static void ShFieldSeen(uint64_t id, ShRect r) {
    if (shf_seen_count < 4096) shf_seen[shf_seen_count++] = (ShFieldPlace){id, r};
}
enum { SH_POPUP_ROW = 26 }; // acilir liste satiri (dp)
// Acilir kutunun asagi oku: simge yazi tipi varsa onun oku, yoksa ▾.
static void ShFieldChevron(ShRect r, u32 color) {
    if (ShIconReady())
        ShIcon(r, SHI_CHEVRON_DOWN, 10, color);
    else
        ShTextIn(SH_FONT_BODY, r, 12, color, "▾", SH_ALIGN_CENTER);
}
static ShRect ShFieldRect(uint64_t id) {
    for (int i = 0; i < shf_seen_count; ++i)
        if (shf_seen[i].id == id) return shf_seen[i].r;
    return (ShRect){-100, -100, 0, 0};
}

// Kare basi: acik listeye tiklama alttaki denetimlere gitmez.
static void ShColorInput(void);
static void ShColorDraw(void);
static void ShFieldsHint(void);
static void ShFieldsTab(void);
// Soluk oge ('!' ile baslayan: su an yapilamaz) yalniz sag tik menusunde; alan listesinde "!GAME.x" gercek bir degerdir.
static bool ShPopupOff(const char* item) {
    return shf.anchor.h <= 0 && item[0] == '!';
}
// Arama metni: kucuk harf, Turkce harfler duz ("Ş" = "s", "ı" = "i"), alt cizgi ve nokta bosluk.
static void ShFold(const char* s, char* out, size_t cap) {
    static const char pairs[][4] = {"çc", "Çc", "ğg", "Ğg", "ıi", "İi", "öo", "Öo", "şs", "Şs", "üu", "Üu", "âa", "îi", "ûu"};
    size_t n = 0;
    while (*s && n + 1 < cap) {
        bool done = false;
        for (int k = 0; k < (int)(sizeof(pairs) / sizeof(pairs[0])) && !done; ++k)
            if (s[0] == pairs[k][0] && s[1] == pairs[k][1]) out[n++] = pairs[k][2], s += 2, done = true;
        if (done) continue;
        out[n++] = *s == '_' || *s == '.' ? ' ' : (char)((unsigned char)*s < 128 ? tolower((unsigned char)*s) : *s);
        ++s;
    }
    out[n] = 0;
}
// Yazilan her kelime metinde geciyor mu ("kapi arka": iki kelime de; sira onemsiz).
static bool ShMatch(const char* text, const char* query) {
    char hay[256], need[80];
    ShFold(query, need, sizeof(need));
    char *next = NULL, *word = strtok_s(need, " ", &next);
    if (!word) return true;
    ShFold(text, hay, sizeof(hay));
    for (; word; word = strtok_s(NULL, " ", &next))
        if (!strstr(hay, word)) return false;
    return true;
}
// Listede ve secicide "@item.bahce_anahtari" yerine "Bahçe anahtarı" (yazilan ad; yoksa kimligin okunur hali).
static const char* ShRefShown(const char* item) {
    static char names[4][96];
    static int turn;
    if (!item || item[0] != '@' || EdFindAsset(item) < 0) return item;
    char* out = names[turn = (turn + 1) & 3];
    ShFriendlyName(item, out, sizeof(names[0]));
    return out;
}
static void ShPopupMap(void) { // aramaya uyan ogeler; arama yokken hepsi (ayraclar yalniz o zaman)
    shf.shown = 0;
    for (int i = 0; i < shf.count; ++i) {
        const char* item = shf.items[i];
        if (shf.find[0] && (!strcmp(item, "-") || (!ShMatch(ShPopupOff(item) ? item + 1 : item, shf.find) && !ShMatch(ShRefShown(item), shf.find)))) continue;
        shf.map[shf.shown++] = i;
    }
    if (shf.at >= shf.shown) shf.at = shf.shown - 1;
}
static int ShPopupCols(void) { return shf.grid ? 5 : 1; }
static bool ShPopupFree(int row) { // secilebilen satir: ayrac ve soluk oge degil
    const char* item = shf.items[shf.map[row]];
    return strcmp(item, "-") && !ShPopupOff(item);
}
static void ShPopupOpen(uint64_t id, bool grid, ShRect anchor, const char* const* items, int count) {
    shf.popup = id;
    shf.grid = grid;
    shf.anchor = anchor;
    shf.count = count < SH_POPUP_ITEMS ? count : SH_POPUP_ITEMS;
    shf.scroll = 0;
    shf.find[0] = 0, shf.at = -1, shf.head = 0;
    for (int i = 0; i < shf.count; ++i) strncpy_s(shf.items[i], 64, items[i], _TRUNCATE); // uzun oge cokertmez
    ShPopupMap();
}
static void ShPopupMove(int step) { // ok tuslari: secilebilen sonraki satir, gorunecek kadar kaydirir
    int at = shf.at;
    for (int k = 0; k < shf.shown; ++k) {
        at = shf.at < 0 && !k ? (step > 0 ? 0 : shf.shown - 1) : at + step;
        if (at < 0 || at >= shf.shown) return;
        if (!ShPopupFree(at)) continue;
        shf.at = at;
        const int line = at / ShPopupCols();
        if (line < shf.scroll) shf.scroll = line;
        if (line >= shf.scroll + shf.lines) shf.scroll = line - shf.lines + 1;
        return;
    }
}
static void ShPopupPick(int row) {
    shf.picked = shf.map[row];
    shf.picked_for = shf.popup;
    shf.popup = 0;
}
static void ShPopupKeys(void) { // yazi aramaya gider; oklar gezer, Enter secer (alttaki alan ve kisayollar almaz)
    ShInput* in = &shu.in;
    size_t n = strlen(shf.find);
    const size_t before = n;
    for (int i = 0; i < in->char_count; ++i) {
        const u32 c = in->chars[i];
        char out[5] = {0};
        int m = 0;
        if (c < 32 || c == 127 || (c == ' ' && !n)) continue;
        if (c < 128) out[m++] = (char)c;
        else if (c < 0x800) out[m++] = (char)(0xC0 | c >> 6), out[m++] = (char)(0x80 | (c & 63));
        else continue;
        if (n + (size_t)m + 1 > sizeof(shf.find)) break;
        memcpy(shf.find + n, out, (size_t)m + 1);
        n += (size_t)m;
    }
    in->char_count = 0;
    if (in->backspace && n) {
        do --n;
        while (n && ((unsigned char)shf.find[n] & 0xC0) == 0x80);
        shf.find[n] = 0;
    }
    in->backspace = false;
    if (n != before) {
        ShPopupMap();
        shf.scroll = 0, shf.at = -1;
        if (n) ShPopupMove(1); // ilk uyan secili: Enter onu alir
    }
    const int cols = ShPopupCols();
    if (in->up) ShPopupMove(-cols);
    if (in->down_key) ShPopupMove(shf.at < 0 ? 1 : cols);
    if (cols > 1 && in->left) ShPopupMove(-1);
    if (cols > 1 && in->right) ShPopupMove(1);
    in->up = in->down_key = in->left = in->right = false;
    if (in->enter && shf.at >= 0 && shf.at < shf.shown && ShPopupFree(shf.at)) ShPopupPick(shf.at);
    in->enter = false;
}
static f32 ShPopupHead(ShRect r) { // arama satiri; donus: yuksekligi
    const ShTheme* t = &shu.theme;
    if (shf.count <= 14 && !shf.find[0]) return 0;
    ShTextFit(SH_FONT_BODY, (ShRect){r.x + ShDp(12), r.y + ShDp(3), r.w - ShDp(24), r.h - ShDp(4)}, 12, shf.find[0] ? t->accent : t->dim,
              shf.find[0] ? shf.find : "Yazarak ara", SH_ALIGN_LEFT);
    ShFill((ShRect){r.x + ShDp(8), r.y + r.h - 1, r.w - ShDp(16), 1}, t->border);
    return r.h;
}
static void ShFieldsBegin(void) {
    shf_seen_count = 0;
    shf.tab_count = 0;
    shf.live = false;
    shf.hint_now = false;
    shf.picked = -1;
    shf.picked_for = 0;
    ShColorInput(); // acik renk paneli tiklamayi once alir
    if (!shf.popup) return;
    ShPopupKeys();
    if (!shf.popup) return; // Enter secti
    if (shu.in.wheel && ShHover(shf.box)) {
        const int rows = (shf.shown + ShPopupCols() - 1) / ShPopupCols();
        shf.scroll -= shu.in.wheel > 0 ? (shf.grid ? 1 : 3) : (shf.grid ? -1 : -3);
        if (shf.scroll > rows - shf.lines) shf.scroll = rows - shf.lines;
        if (shf.scroll < 0) shf.scroll = 0;
        shu.in.wheel = 0;
    }
    if (shu.in.pressed) {
        if (ShHover(shf.box)) {
            f32 row = ShDp(SH_POPUP_ROW);
            const f32 my = shu.in.my - shf.box.y - shf.head;
            int i = my < 0 ? -1 : shf.scroll + (int)((my - ShDp(4)) / row);
            if (shf.grid) { // izgara: satir x sutun
                f32 cell = ShDp(64);
                int cols = (int)((shf.box.w - ShDp(4)) / cell), col = (int)((shu.in.mx - shf.box.x - ShDp(2)) / cell);
                i = my >= 0 && col >= 0 && col < cols ? (shf.scroll + (int)((my - ShDp(2)) / cell)) * cols + col : -1;
            }
            if (my < 0) { // arama satiri: liste acik kalir
                shu.in.pressed = shu.in.released = false;
                return;
            }
            // Ayrac ("-") ve soluk ('!' ile baslayan: su an yapilamaz) secilmez (27.5c).
            if (i >= 0 && i < shf.shown && ShPopupFree(i)) ShPopupPick(i);
        }
        shf.popup = 0;
        shu.in.pressed = false; // tiklama listenindi
        shu.in.released = false;
    }
    if (shu.in.escape) shf.popup = 0, shu.in.escape = false; // yalniz liste kapanir; alttaki secim kalir
}
static bool ShThumb(ShRect r, const char* ref);
static void ShFieldsGrid(void) {
    const ShTheme* t = &shu.theme;
    GameOffscreenBuffer* target = shu.target;
    f32 cell = ShDp(64);
    int cols = ShPopupCols(), rows = (shf.shown + cols - 1) / cols, fit = (int)(((f32)target->height - ShDp(12)) / cell);
    shf.lines = rows < 4 ? rows : 4;
    if (shf.lines > fit) shf.lines = fit > 1 ? fit : 1;
    if (shf.scroll > rows - shf.lines) shf.scroll = rows - shf.lines;
    if (shf.scroll < 0) shf.scroll = 0;
    shf.head = shf.count > 14 || shf.find[0] ? ShDp(SH_POPUP_ROW) : 0;
    f32 w = (f32)cols * cell + ShDp(4), h = (f32)(shf.lines ? shf.lines : 1) * cell + ShDp(4) + shf.head;
    f32 x = shf.anchor.x + shf.anchor.w - w, y = shf.anchor.y + shf.anchor.h;
    if (x < ShDp(4)) x = ShDp(4);
    if (y + h > (f32)target->height - ShDp(4)) y = shf.anchor.y - h;
    if (y < ShDp(4)) y = ShDp(4);
    shf.box = (ShRect){x, y, w, h};
    ShFillRound(shf.box, 6, t->border);
    ShFillRound(ShInset(shf.box, 1), 5, t->panel_alt);
    y += ShPopupHead((ShRect){x, y, w, ShDp(SH_POPUP_ROW)});
    if (!shf.shown) ShPvLine((ShRect){x + ShDp(12), y, w - ShDp(20), ShDp(30)}, 12, t->dim, "Uyan görsel yok");
    for (int v = shf.scroll * cols; v < shf.shown && v < (shf.scroll + shf.lines) * cols; ++v) {
        int row = v / cols - shf.scroll, col = v % cols, k = shf.map[v];
        ShRect c = {x + ShDp(2) + (f32)col * cell, y + ShDp(2) + (f32)row * cell, cell - ShDp(2), cell - ShDp(2)};
        ShFieldSeen(ShId("sh.menu", k), c);
        ShFillRound(c, 4, v == shf.at ? t->accent_soft : ShHover(c) ? t->hover : t->bg);
        if (!ShThumb((ShRect){c.x + ShDp(4), c.y + ShDp(3), c.w - ShDp(8), c.h - ShDp(18)}, shf.items[k]))
            ShPvLine((ShRect){c.x + ShDp(6), c.y, c.w - ShDp(8), c.h - ShDp(14)}, 11, t->dim, "yok");
        const char* name = strrchr(shf.items[k], '.');
        ShPvLine((ShRect){c.x + ShDp(3), c.y + c.h - ShDp(15), c.w - ShDp(6), ShDp(14)}, 10, t->dim,
                 name ? name + 1 : shf.items[k]);
    }
}
static void ShFieldsEnd(void) {
    ShFieldsTab();
    ShColorDraw();
    if (!shf.popup) {
        ShFieldsHint();
        return;
    }
    if (shf.grid) {
        ShFieldsGrid();
        return;
    }
    const ShTheme* t = &shu.theme;
    f32 row = ShDp(SH_POPUP_ROW), w = fmaxf(shf.anchor.w, ShDp(180));
    for (int k = 0; k < shf.count; ++k) { // en uzun oge + kisayol sigsin (ekrandan tasmadan)
        const char* tab = strchr(shf.items[k], '\t');
        f32 need = ShTextWidth(SH_FONT_BODY, ShRefShown(shf.items[k]), 13) + (tab ? ShDp(30) : 0) + ShDp(36);
        if (need > w) w = fminf(need, (f32)shu.target->width - ShDp(16));
    }
    GameOffscreenBuffer* target = shu.target;
    int fit = (int)(((f32)target->height - ShDp(12)) / row) - 1;
    int most = shf.anchor.h <= 0 ? 28 : 12; // sag tik menusu (yuksekliksiz cipa) kaydirmasiz butun satirlar; secim listesi 12
    shf.head = shf.count > 14 && shf.anchor.h > 0 || shf.find[0] ? row : 0;
    if (shf.head > 0 && fit > 2) --fit;
    shf.lines = shf.shown < most ? shf.shown : most;
    if (shf.lines > fit) shf.lines = fit > 1 ? fit : 1;
    if (shf.scroll > shf.shown - shf.lines) shf.scroll = shf.shown - shf.lines;
    if (shf.scroll < 0) shf.scroll = 0;
    f32 h = (f32)(shf.lines ? shf.lines : 1) * row + ShDp(8) + shf.head;
    f32 x = shf.anchor.x + shf.anchor.w - w, y = shf.anchor.y + shf.anchor.h + ShDp(2);
    if (x < ShDp(4)) x = ShDp(4);
    if (x + w > (f32)target->width - ShDp(4)) x = (f32)target->width - ShDp(4) - w;
    if (y + h > (f32)target->height - ShDp(4)) y = shf.anchor.y - h - ShDp(2);
    if (y < ShDp(4)) y = ShDp(4);
    shf.box = (ShRect){x, y, w, h};
    ShFillRound((ShRect){x + ShDp(1), y + ShDp(3), w, h}, 7, 0x0A0A0A); // golge
    ShFillRound(shf.box, 6, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(shf.box, 1), 5, ShMix(t->panel_alt, 0xFFFFFF, 0.02f));
    if (shf.head > 0) (void)ShPopupHead((ShRect){x, y, w, row});
    y += shf.head, h -= shf.head;
    if (!shf.shown) ShPvLine((ShRect){x + ShDp(14), y + ShDp(4), w - ShDp(24), row}, 13, t->dim, "Uyan yok");
    for (int k = 0; k < shf.lines && shf.scroll + k < shf.shown; ++k) {
        ShRect r = {x + ShDp(4), y + ShDp(4) + (f32)k * row, w - ShDp(8), row};
        const int own = shf.map[shf.scroll + k];
        const char* item = shf.items[own];
        ShFieldSeen(ShId("sh.menu", own), r);
        if (!strcmp(item, "-")) { // ayrac
            ShFill((ShRect){r.x + ShDp(6), r.y + r.h * 0.5f, r.w - ShDp(12), 1}, t->border);
            continue;
        }
        bool off = ShPopupOff(item); // soluk: su an yapilamaz
        if (off) ++item;
        if ((ShHover(r) || shf.scroll + k == shf.at) && !off) ShFillRound(r, 4, t->accent_soft);
        const char* tab = strchr(item, '\t'); // "Etiket\tKisayol": kisayol sagda soluk
        char label[96];
        if (tab) snprintf(label, sizeof(label), "%.*s", (int)(tab - item), item);
        else MagTextCut(label, sizeof(label), ShRefShown(item));
        f32 kw = tab ? ShTextWidth(SH_FONT_BODY, tab + 1, 12) + ShDp(10) : 0;
        ShPvLine((ShRect){r.x + ShDp(10), r.y, r.w - ShDp(20) - kw, r.h}, 13, off ? ShMix(t->dim, t->panel_alt, 0.4f) : t->text, label);
        if (tab) ShPvLine((ShRect){r.x + r.w - kw - ShDp(6), r.y, kw, r.h}, 12, t->dim, tab + 1);
    }
    if (shf.shown > shf.lines)
        ShFill((ShRect){x + w - ShDp(4), y + h * (f32)shf.scroll / (f32)shf.shown, ShDp(3), h * (f32)shf.lines / (f32)shf.shown},
               t->dim);
}
// Baglam menusu (25.11b): listeyi (x, y)'de acar; secim sonraki karede ShFieldMenuPicked ile.
static void ShFieldMenuOpen(uint64_t id, f32 x, f32 y, const char* const* items, int count) {
    if (count <= 0) return;
    ShPopupOpen(id, false, (ShRect){x, y, ShDp(220), 0}, items, count);
}
static bool ShFieldMenuPicked(uint64_t id, int* picked) {
    if (shf.picked_for != id || shf.picked < 0) return false;
    *picked = shf.picked;
    shf.picked_for = 0;
    return true;
}
static bool ShFieldButton(uint64_t id, ShRect r, const char* label) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 5, shu.active == id ? t->pressed : ShHover(r) ? t->hover : t->panel_alt);
    ShPvLine((ShRect){r.x + (r.w - ShTextWidth(SH_FONT_BODY, label, 13)) * 0.5f, r.y, r.w, r.h}, 13, t->text, label);
    return clicked;
}
static void ShFieldLabel(ShRect r, f32 split, const char* label) {
    if (split > 0) ShPvLine((ShRect){r.x, r.y, split - ShDp(6), r.h}, 12, shu.theme.dim, label);
}
// Etiket payi: etiketsiz alan (NULL ya da "") butun satiri kullanir (25.6a: dar satirlarda yan yana alanlar).
static f32 ShFieldSplit(ShRect r, const char* label) {
    return label && label[0] ? fminf(r.w * 0.45f, ShDp(120)) : 0;
}
static double shf_test_ms; // testler zamani ileri alir
static double ShNowMs(void) {
    return MagNowUs() * 0.001 + shf_test_ms;
}
enum { SH_LIVE_MS = 450, SH_HINT_MS = 280 };
static void ShClipSet(const char* text, int n); // shell_text.c
static bool ShClipGet(char* out, size_t cap);
// Bu cagridan sonraki alanlar yazarken kendiliginden kaydeder (kareyi baslatan ShFieldsBegin kapatir).
static void ShFieldsLive(bool on) {
    shf.live = on;
}
// Zamanlayici sorar: yazimi kaydetmek, ipucunu gostermek ya da odagi cizmek icin yeni kare gerekli mi (her olay bir kez).
static bool ShFieldsDue(void) {
    if (shf.again) {
        shf.again = false;
        return true;
    }
    double now = ShNowMs();
    if (shf.edit && shf.dirty && shf.due_ms != shf.typed_ms && now - shf.typed_ms >= SH_LIVE_MS) {
        shf.due_ms = shf.typed_ms;
        return true;
    }
    if (shf.hint_was[0] && shf.hint_due && now - shf.hint_ms >= SH_HINT_MS) {
        shf.hint_due = false;
        return true;
    }
    return false;
}
// Tab sirasi: alan cizildigi sirayla kaydolur. Kaydirmali panel (panel != 0) gorunmeyen alani da bildirir.
static void ShFieldTabStop(uint64_t id) {
    if (shf.tab_count < 512) shf.tab[shf.tab_count].id = id, shf.tab[shf.tab_count].hidden = false, ++shf.tab_count;
}
static void ShFieldHidden(uint64_t id, ShRect r, ShRect area, uint64_t panel) {
    if (!panel || shf.tab_count >= 512) return;
    shf.tab[shf.tab_count].id = id, shf.tab[shf.tab_count].hidden = true, shf.tab[shf.tab_count].panel = panel;
    shf.tab[shf.tab_count].dy = r.y < area.y ? r.y - area.y - ShDp(6) : r.y + r.h - area.y - area.h + ShDp(6);
    ++shf.tab_count;
}
// Panel basinda: odaklanan gorunmeyen alan icin kaydirma miktari.
static f32 ShFieldScroll(uint64_t panel) {
    if (shf.reveal != panel) return 0;
    shf.reveal = 0;
    return shf.reveal_dy;
}
static void ShFieldsTab(void) {
    int at = -1;
    for (int i = 0; i < shf.tab_count && at < 0; ++i)
        if (shf.tab[i].id == shu.focus) at = i;
    if (shu.in.tab && at >= 0) {
        at = (at + (shu.in.shift ? shf.tab_count - 1 : 1)) % shf.tab_count;
        shu.focus = shf.tab[at].id;
        shu.in.tab = false;
        shf.all_next = true;
        shf.popup = 0;
        shf.again = true;
    }
    if (shu.focus != shf.last_focus && at >= 0 && shf.tab[at].hidden) {
        shf.reveal = shf.tab[at].panel, shf.reveal_dy = shf.tab[at].dy;
        shf.again = true;
    }
    shf.last_focus = shu.focus;
}
// Ipucu: imlec r ustunde durunca kutu acilir; satirlar \n ile, '\x01' ile baslayan satir vurgulu.
static void ShHint(ShRect r, const char* text) {
    if (!text || !text[0] || shf.popup || shu.in.down || !ShHover(r)) return;
    strncpy_s(shf.hint, sizeof(shf.hint), text, _TRUNCATE);
    shf.hint_now = true;
}
static void ShFieldsHint(void) {
    shf.hint_box = (ShRect){0, 0, 0, 0};
    if (!shf.hint_now) {
        shf.hint_was[0] = 0;
        return;
    }
    if (strcmp(shf.hint, shf.hint_was)) {
        bool open = shf.hint_was[0] && ShNowMs() - shf.hint_ms >= SH_HINT_MS; // acikken komsu alana gecis beklemez
        strcpy_s(shf.hint_was, sizeof(shf.hint_was), shf.hint);
        if (!open) shf.hint_ms = ShNowMs(), shf.hint_due = true;
    }
    if (ShNowMs() - shf.hint_ms < SH_HINT_MS) return;
    const ShTheme* t = &shu.theme;
    char lines[14][200];
    bool strong[14];
    int count = 0;
    f32 most = ShDp(330), widest = 0;
    for (const char* p = shf.hint; *p && count < 14;) { // sozcukle sar
        bool mark = *p == '\x01';
        if (mark) ++p;
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        do {
            char row[200] = "";
            size_t used = 0;
            while (p + used < end) {
                size_t e = used;
                while (p + e < end && p[e] == ' ') ++e;
                while (p + e < end && p[e] != ' ') ++e;
                if (e >= sizeof(row) - 1) break;
                char trial[200];
                snprintf(trial, sizeof(trial), "%.*s", (int)e, p);
                if (used && ShTextWidth(SH_FONT_BODY, trial, 12) > most) break;
                strcpy_s(row, sizeof(row), trial);
                used = e;
            }
            if (!used) used = (size_t)(end - p) < 1 ? 0 : 1;
            strcpy_s(lines[count], sizeof(lines[count]), row);
            strong[count] = mark;
            f32 rw = ShTextWidth(SH_FONT_BODY, row, 12);
            if (rw > widest) widest = rw;
            ++count;
            p += used;
            while (p < end && *p == ' ') ++p;
        } while (p < end && count < 14);
        if (p < end) break;
        p = *end ? end + 1 : end;
    }
    f32 row_h = ShDp(18), w = widest + ShDp(22), h = (f32)count * row_h + ShDp(12);
    f32 x = shu.in.mx + ShDp(14), y = shu.in.my + ShDp(20);
    if (x + w > (f32)shu.target->width - ShDp(4)) x = (f32)shu.target->width - ShDp(4) - w;
    if (y + h > (f32)shu.target->height - ShDp(4)) y = shu.in.my - h - ShDp(8);
    if (x < ShDp(4)) x = ShDp(4);
    if (y < ShDp(4)) y = ShDp(4);
    shf.hint_box = (ShRect){x, y, w, h};
    ShFillRound(shf.hint_box, 6, ShMix(t->border, 0xFFFFFF, 0.12f));
    ShFillRound(ShInset(shf.hint_box, 1), 5, t->bg);
    for (int i = 0; i < count; ++i)
        ShPvLine((ShRect){x + ShDp(10), y + ShDp(6) + (f32)i * row_h, w - ShDp(12), row_h}, 12, strong[i] ? t->accent : t->text, lines[i]);
}
static int ShFieldNext(const char* s, int i) { // bir sonraki UTF-8 harfi
    if (s[i]) ++i;
    while (((u8)s[i] & 0xC0) == 0x80) ++i;
    return i;
}
static int ShFieldPrev(const char* s, int i) {
    if (i > 0) --i;
    while (i > 0 && ((u8)s[i] & 0xC0) == 0x80) --i;
    return i;
}
static f32 ShFieldWidth(const char* s, int from, int to) {
    char part[512];
    snprintf(part, sizeof(part), "%.*s", to - from, s + from);
    return ShTextWidth(SH_FONT_BODY, part, 12);
}
// Kutudaki yazinin imlec altindaki bayti (view: gorunen ilk bayt).
static int ShFieldAt(ShRect box, const char* s, int view, f32 mx) {
    f32 at = mx - box.x - ShDp(6);
    int i = view;
    while (s[i]) {
        int n = ShFieldNext(s, i);
        if (at < (ShFieldWidth(s, view, i) + ShFieldWidth(s, view, n)) * 0.5f) break;
        i = n;
    }
    return i;
}
static void ShFieldTyped(void) {
    shf.dirty = true;
    shf.sent = shf.accepted = false;
    shf.typed_ms = ShNowMs();
}
static void ShFieldErase(int from, int to) {
    memmove(shf.text + from, shf.text + to, strlen(shf.text + to) + 1);
    shf.caret = from;
    ShFieldTyped();
}
static void ShFieldInsert(const char* add, size_t cap) {
    if (shf.all) ShFieldErase(0, (int)strlen(shf.text)), shf.all = false;
    size_t n = strlen(add), len = strlen(shf.text), room = (cap < sizeof(shf.text) ? cap : sizeof(shf.text)) - 1;
    if (!n || len + n > room) return;
    memmove(shf.text + shf.caret + n, shf.text + shf.caret, len - (size_t)shf.caret + 1);
    memcpy(shf.text + shf.caret, add, n);
    shf.caret += (int)n;
    ShFieldTyped();
}
static bool ShFieldSend(bool live) { // yazilani cagirana ver
    strcpy_s(shf.out, sizeof(shf.out), shf.text);
    shf.dirty = false;
    shf.live_commit = live;
    shf.sent = true, shf.accepted = false, shf.settled = 0;
    return true;
}
// Canli kayitta henuz tamam olmayan deger (sinirin altindaki sayi, yarim renk): yazma, alan birakilinca kaydedilir.
static void ShFieldHold(void) {
    shf.dirty = true;
    shf.sent = false;
    shf.typed_ms = shf.due_ms = 1e300;
}
// Metin yazimi: odak bu alandayken harfler imlece eklenir. Donus true: shf.out kaydedilecek metin (Enter, odak gitti, kayit
// karesi ya da canli kayit). Esc kaydedilmemis yazimi birakir. cap: cagiranin tamponu (fazlasi yazilmaz).
static bool ShFieldTyping(uint64_t id, ShRect box, const char* shown, bool digits, size_t cap) {
    const ShTheme* t = &shu.theme;
    ShFieldTabStop(id);
    bool focused = shu.focus == id, send = false;
    if (shf.edit == id && !focused) { // odak gitti
        shf.edit = 0;
        if (shf.dirty) send = ShFieldSend(false);
    }
    if (focused && shf.edit != id) {
        shf.edit = id;
        strncpy_s(shf.text, sizeof(shf.text), shown, _TRUNCATE);
        strcpy_s(shf.base, sizeof(shf.base), shf.text);
        shf.caret = (int)strlen(shf.text);
        shf.view = 0;
        shf.all = shf.all_next;
        shf.dirty = shf.sent = shf.reload = false;
    } else if (focused && shu.in.pressed && ShHover(box)) { // ikinci tik: imlec; cift tik: hepsi
        shf.caret = ShFieldAt(box, shf.text, shf.view, shu.in.mx);
        shf.all = shu.in.double_click;
    }
    if (focused) {
        shf.all_next = false;
        if (shf.sent && ++shf.settled > 3) shf.sent = false;
        if (shf.reload || strncmp(shf.base, shown, sizeof(shf.base) - 1)) { // deger disaridan degisti (geri al) ya da kaydedildi
            bool own = shf.sent && !shf.reload;
            strncpy_s(shf.base, sizeof(shf.base), shown, _TRUNCATE);
            if (own) shf.accepted = true;
            else if (!shf.dirty) {
                strcpy_s(shf.text, sizeof(shf.text), shf.base);
                shf.caret = (int)strlen(shf.text), shf.all = false, shf.accepted = true;
            }
            shf.reload = false;
        }
        int len = (int)strlen(shf.text);
        if (shf.caret > len) shf.caret = len;
        ShInput* in = &shu.in;
        if (in->select_all) shf.all = true;
        if (in->copy || in->cut) ShClipSet(shf.text, -1);
        if (in->cut && len) ShFieldErase(0, len), shf.all = false;
        if (in->paste) {
            char clip[512], one[512];
            if (ShClipGet(clip, sizeof(clip))) {
                int n = 0;
                for (const char* p = clip; *p && *p != '\n' && *p != '\r'; ++p) // tek satir
                    if ((u8)*p >= 32 && (!digits || (*p >= '0' && *p <= '9') || *p == '-' || *p == '.')) one[n++] = *p;
                one[n] = 0;
                ShFieldInsert(one, cap);
            }
        }
        if (in->left) shf.caret = shf.all ? 0 : ShFieldPrev(shf.text, shf.caret), shf.all = false;
        if (in->right) shf.caret = shf.all ? (int)strlen(shf.text) : ShFieldNext(shf.text, shf.caret), shf.all = false;
        if (in->home) shf.caret = 0, shf.all = false;
        if (in->end) shf.caret = (int)strlen(shf.text), shf.all = false;
        if ((in->backspace || in->del) && shf.all) {
            if (shf.text[0]) ShFieldErase(0, (int)strlen(shf.text));
            shf.all = false;
        } else if (in->backspace && shf.caret > 0)
            ShFieldErase(ShFieldPrev(shf.text, shf.caret), shf.caret);
        else if (in->del && shf.text[shf.caret])
            ShFieldErase(shf.caret, ShFieldNext(shf.text, shf.caret));
        for (int i = 0; i < in->char_count; ++i) {
            u32 c = in->chars[i];
            if (c < 32 || c == 127) continue;
            if (digits && !((c >= '0' && c <= '9') || c == '-' || c == '.')) continue;
            char utf8[5] = {0};
            if (c < 0x80)
                utf8[0] = (char)c;
            else if (c < 0x800)
                utf8[0] = (char)(0xC0 | (c >> 6)), utf8[1] = (char)(0x80 | (c & 63));
            else
                utf8[0] = (char)(0xE0 | (c >> 12)), utf8[1] = (char)(0x80 | ((c >> 6) & 63)), utf8[2] = (char)(0x80 | (c & 63));
            ShFieldInsert(utf8, cap);
        }
        in->char_count = 0; // tuslar baska kisayola gitmesin
        in->left = in->right = in->home = in->end = in->del = in->backspace = false;
        in->select_all = in->copy = in->cut = in->paste = false;
        if (in->escape) {
            shf.edit = 0;
            shf.dirty = shf.all = false;
            shu.focus = 0;
            focused = false;
            in->escape = false;
        } else if (in->enter) {
            in->enter = false;
            shu.focus = 0;
            shf.edit = 0;
            send = ShFieldSend(false);
        } else if (shf.dirty && (shf.flush || (shf.live && ShNowMs() - shf.typed_ms >= SH_LIVE_MS)))
            send = ShFieldSend(!shf.flush);
    }
    // Kaydedilemeyen yazi (or. eksik %d): alan acikken kirmizi cerceve; durum satiri nedenini yazar.
    bool refused = focused && !digits && shf.sent && !shf.accepted && shf.settled > 1 && strcmp(shf.text, shown);
    static uint64_t refused_id;
    if (refused) refused_id = id;
    else if (refused_id == id && (!focused || shf.dirty || !strcmp(shf.text, shown))) refused_id = 0;
    ShFillRound(box, 5, refused_id == id ? t->danger : focused ? t->accent : ShHover(box) ? ShMix(t->border, 0xFFFFFF, 0.1f) : t->border);
    ShFillRound(ShInset(box, 1), 4, t->bg);
    ShRect text = {box.x + ShDp(6), box.y, box.w - ShDp(12), box.h};
    if (!focused) {
        ShPvLine(text, 12, t->text, send ? shf.out : shown);
        return send;
    }
    if (shf.view > shf.caret) shf.view = shf.caret;
    while (shf.view < shf.caret && ShFieldWidth(shf.text, shf.view, shf.caret) > text.w - ShDp(2)) shf.view = ShFieldNext(shf.text, shf.view);
    int last = (int)strlen(shf.text);
    while (last > shf.view && ShFieldWidth(shf.text, shf.view, last) > text.w) last = ShFieldPrev(shf.text, last);
    char visible[512];
    snprintf(visible, sizeof(visible), "%.*s", last - shf.view, shf.text + shf.view);
    f32 shown_w = ShFieldWidth(shf.text, shf.view, last);
    if (shf.all && last > shf.view)
        ShFill((ShRect){text.x - 1, box.y + ShDp(4), shown_w + 2, box.h - ShDp(8)}, ShMix(t->accent, t->bg, 0.6f));
    ShPvLine(text, 12, t->text, visible);
    if (!shf.all) ShFill((ShRect){text.x + ShFieldWidth(shf.text, shf.view, shf.caret), box.y + ShDp(5), 1, box.h - ShDp(10)}, t->accent);
    return send;
}
// Sayi alani. Donus: deger degisti (yazildi).
static bool ShFieldNumber(uint64_t id, ShRect r, const char* label, int* value, int low, int high, int step) {
    ShFieldSeen(id, r);
    f32 split = ShFieldSplit(r, label), b = ShDp(20);
    bool buttons = r.w - split >= ShDp(100); // dar satirda -/+ yok: deger her zaman gorunur
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + ShDp(2), r.w - split - (buttons ? 2 * b + ShDp(6) : 0), r.h - ShDp(4)};
    bool changed = false;
    int v = *value;
    // Surukleme: kutuya basip yatay cek; az hareket = tiklama (yazim).
    if (shu.in.pressed && ShHover(box) && shu.focus != id) {
        shf.drag = id;
        shf.drag_x = shu.in.mx;
        shf.drag_value = shf.drag_now = v;
        shf.drag_moved = false;
        shu.active = id;
    }
    if (shf.drag == id) {
        f32 dx = shu.in.mx - shf.drag_x;
        if (fabsf(dx) > ShDp(3)) shf.drag_moved = true;
        if (shf.drag_moved) {
            int n = shf.drag_value + (int)(dx / ShDp(4)) * (step > 0 ? step : 1);
            shf.drag_now = n < low ? low : n > high ? high : n;
        }
        if (!shu.in.down || shu.in.released) {
            shf.drag = 0;
            if (shf.drag_moved && shf.drag_now != v) {
                *value = shf.drag_now;
                changed = true;
            } else if (!shf.drag_moved)
                shu.focus = id; // tiklama: yaz
        }
    }
    char shown[32];
    sprintf_s(shown, sizeof(shown), "%d", shf.drag == id && shf.drag_moved ? shf.drag_now : v);
    if (ShFieldTyping(id, box, shown, true, 16)) {
        char* end = NULL;
        long n = strtol(shf.out, &end, 10);
        if (shf.live_commit && (end == shf.out || n < low || n > high))
            ShFieldHold(); // "3" -> "300" yazilirken sinira cekme
        else if (end != shf.out) {
            n = n < low ? low : n > high ? high : n;
            if ((int)n != v) {
                *value = (int)n;
                changed = true;
            }
        }
    }
    if (!buttons) return changed;
    if (ShFieldButton(id + 1, (ShRect){r.x + r.w - 2 * b - ShDp(2), r.y + (r.h - b) * 0.5f, b, b}, "-") && v - step >= low) {
        *value = v - step;
        changed = true;
    }
    if (ShFieldButton(id + 2, (ShRect){r.x + r.w - b, r.y + (r.h - b) * 0.5f, b, b}, "+") && v + step <= high) {
        *value = v + step;
        changed = true;
    }
    return changed;
}
// Metin alani (ad, baslik, olay adi).
static bool ShFieldText(uint64_t id, ShRect r, const char* label, char* value, size_t cap) {
    ShFieldSeen(id, r);
    f32 split = ShFieldSplit(r, label);
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + ShDp(2), r.w - split, r.h - ShDp(4)};
    if (shu.in.pressed && ShHover(box)) shu.focus = id;
    if (ShFieldTyping(id, box, value, false, cap) && strcmp(shf.out, value)) {
        strcpy_s(value, cap, shf.out);
        return true;
    }
    return false;
}
// Secim: liste ogeleri (ilki genelde "(yok)"). Donus: secildi; *picked secilen sira.
static bool ShFieldChoice(uint64_t id, ShRect r, const char* label, const char* shown, const char* const* items, int count,
                          int* picked) {
    ShFieldSeen(id, r);
    const ShTheme* t = &shu.theme;
    f32 split = ShFieldSplit(r, label);
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + ShDp(2), r.w - split, r.h - ShDp(4)};
    if (ShClick(id, box) && count > 0) ShPopupOpen(id, false, box, items, count);
    ShFillRound(box, 4, shf.popup == id ? t->accent : ShHover(box) ? ShMix(t->border, 0xFFFFFF, 0.1f) : t->border);
    ShFillRound(ShInset(box, 1), 3, ShHover(box) ? ShMix(t->panel_alt, 0xFFFFFF, 0.03f) : t->panel_alt);
    ShPvLine((ShRect){box.x + ShDp(8), box.y, box.w - ShDp(28), box.h}, 12, t->text, ShRefShown(shown));
    ShFieldChevron((ShRect){box.x + box.w - ShDp(22), box.y, ShDp(18), box.h}, t->dim);
    if (shf.picked_for == id && shf.picked >= 0) {
        *picked = shf.picked;
        shf.picked_for = 0;
        return true;
    }
    return false;
}
// Ac/kapa.
static bool ShFieldToggle(uint64_t id, ShRect r, const char* label, bool* on) {
    ShFieldSeen(id, r);
    const ShTheme* t = &shu.theme;
    f32 split = ShFieldSplit(r, label);
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + (r.h - ShDp(16)) * 0.5f, ShDp(30), ShDp(16)};
    bool clicked = ShClick(id, (ShRect){box.x, r.y, r.w - split, r.h});
    ShFillRound(box, 8, *on ? t->accent : t->border);
    ShFillRound((ShRect){*on ? box.x + box.w - ShDp(14) : box.x + ShDp(2), box.y + ShDp(2), ShDp(12), ShDp(12)}, 6, t->text);
    if (clicked) *on = !*on;
    return clicked;
}
// Renk: ornek kutu + onaltilik yazim; liste hazir renkler.
static const u32 sh_palette[24] = {0xFFFFFF, 0xD9E2EF, 0xABB2BF, 0x5C6370, 0x2B2F36, 0x000000, 0xE06C75, 0xBE5046,
                                   0xD19A66, 0xE5C07B, 0xFFD38A, 0xC9A25F, 0x98C379, 0x56B6C2, 0x61AFEF, 0x8AB4FF,
                                   0xC678DD, 0xBFA77A, 0x866C4F, 0x222B32, 0x2B2632, 0x30332F, 0x292D32, 0xC4FFF1};
// Renk paneli (kullanici istegi): doygunluk/parlaklik alani, ton seridi, hazir renkler, son kullanilanlar, eski/yeni.
// Surukleme bitince ya da hazir renge basinca sahibine yazilir (her karede dosya yazilmaz, geri al tek adim).
static struct {
    uint64_t owner, result_for;
    ShRect anchor, box, sv, hue;
    f32 h, s, v;
    u32 start, result;
    int drag; // 1 alan, 2 ton
    u32 recent[10];
    int recent_count;
} shcp;
static u32 ShHsvToRgb(f32 h, f32 s, f32 v) {
    h = fmodf(h, 1.0f) * 6.0f;
    if (h < 0) h += 6.0f;
    int i = (int)h;
    f32 f = h - (f32)i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), r, g, b;
    switch (i % 6) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    default: r = v, g = p, b = q; break;
    }
    return (u32)(r * 255 + 0.5f) << 16 | (u32)(g * 255 + 0.5f) << 8 | (u32)(b * 255 + 0.5f);
}
static void ShRgbToHsv(u32 c, f32* h, f32* s, f32* v) {
    f32 r = (f32)((c >> 16) & 255) / 255, g = (f32)((c >> 8) & 255) / 255, b = (f32)(c & 255) / 255;
    f32 mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), d = mx - mn;
    *v = mx, *s = mx > 0 ? d / mx : 0;
    if (d <= 0) return; // gri: ton degismez (onceki ton kalir)
    f32 hh = mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d;
    hh /= 6;
    *h = hh < 0 ? hh + 1 : hh;
}
static u32 ShColorNow(void) { return ShHsvToRgb(shcp.h, shcp.s, shcp.v); }
static void ShColorOpen(uint64_t id, ShRect anchor, u32 color) {
    shcp.owner = id, shcp.anchor = anchor, shcp.start = color & 0xFFFFFF, shcp.drag = 0;
    shcp.h = 0, shcp.s = 0, shcp.v = 0;
    ShRgbToHsv(shcp.start, &shcp.h, &shcp.s, &shcp.v);
    shf.popup = 0;
}
static void ShColorCommit(u32 c) {
    c &= 0xFFFFFF;
    shcp.result = c, shcp.result_for = shcp.owner;
    int k = 0;
    while (k < shcp.recent_count && shcp.recent[k] != c) ++k;
    if (k == shcp.recent_count && shcp.recent_count < 10) ++shcp.recent_count;
    if (k >= shcp.recent_count) k = shcp.recent_count - 1;
    for (; k > 0; --k) shcp.recent[k] = shcp.recent[k - 1];
    shcp.recent[0] = c;
}
// Panelin yerlesimi: alanlar ve hazir renk kutulari.
static ShRect ShColorSwatch(int i) { // 0..23 hazir, 24..33 son kullanilanlar
    f32 cell = ShDp(18), x0 = shcp.box.x + ShDp(10), y0 = shcp.sv.y + shcp.sv.h + ShDp(10);
    if (i < 24) return (ShRect){x0 + (f32)(i % 12) * cell, y0 + (f32)(i / 12) * cell, cell - ShDp(2), cell - ShDp(2)};
    i -= 24;
    return (ShRect){x0 + (f32)i * cell, y0 + 2 * cell + ShDp(22), cell - ShDp(2), cell - ShDp(2)};
}
static void ShColorLayout(void) {
    GameOffscreenBuffer* target = shu.target;
    f32 w = ShDp(236), h = ShDp(320);
    f32 x = shcp.anchor.x + shcp.anchor.w - w, y = shcp.anchor.y + shcp.anchor.h + ShDp(2);
    if (x < ShDp(4)) x = ShDp(4);
    if (target && x + w > (f32)target->width - ShDp(4)) x = (f32)target->width - ShDp(4) - w;
    if (target && y + h > (f32)target->height - ShDp(4)) y = shcp.anchor.y - h - ShDp(2);
    if (y < ShDp(4)) y = ShDp(4);
    shcp.box = (ShRect){x, y, w, h};
    shcp.sv = (ShRect){x + ShDp(10), y + ShDp(10), ShDp(182), ShDp(140)};
    shcp.hue = (ShRect){x + ShDp(200), y + ShDp(10), ShDp(26), ShDp(140)};
}
static void ShColorInput(void) {
    if (!shcp.owner) return;
    ShColorLayout();
    ShInput* in = &shu.in;
    if (ShHover(shcp.box) && in->wheel) in->wheel = 0;
    if (shcp.drag && in->down) {
        if (shcp.drag == 1) {
            shcp.s = fminf(1, fmaxf(0, (in->mx - shcp.sv.x) / shcp.sv.w));
            shcp.v = fminf(1, fmaxf(0, 1 - (in->my - shcp.sv.y) / shcp.sv.h));
        } else
            shcp.h = fminf(0.9999f, fmaxf(0, (in->my - shcp.hue.y) / shcp.hue.h));
    } else if (shcp.drag) {
        shcp.drag = 0;
        ShColorCommit(ShColorNow());
    }
    if (in->pressed) {
        if (ShHover(shcp.sv)) shcp.drag = 1;
        else if (ShHover(shcp.hue)) shcp.drag = 2;
        else if (ShHover(shcp.box)) {
            for (int i = 0; i < 24 + shcp.recent_count; ++i)
                if (ShHover(ShColorSwatch(i))) {
                    u32 c = i < 24 ? sh_palette[i] : shcp.recent[i - 24];
                    ShRgbToHsv(c, &shcp.h, &shcp.s, &shcp.v);
                    ShColorCommit(c);
                }
            ShRect back = {shcp.box.x + ShDp(10), shcp.box.y + shcp.box.h - ShDp(34), ShDp(52), ShDp(24)};
            if (ShHover(back)) { // eski renge don
                ShRgbToHsv(shcp.start, &shcp.h, &shcp.s, &shcp.v);
                ShColorCommit(shcp.start);
            }
        } else if (!ShHover(shcp.anchor))
            shcp.owner = 0; // disari tik kapatir
        if (shcp.drag) { // basinca hemen o renk
            if (shcp.drag == 1) {
                shcp.s = fminf(1, fmaxf(0, (in->mx - shcp.sv.x) / shcp.sv.w));
                shcp.v = fminf(1, fmaxf(0, 1 - (in->my - shcp.sv.y) / shcp.sv.h));
            } else
                shcp.h = fminf(0.9999f, fmaxf(0, (in->my - shcp.hue.y) / shcp.hue.h));
        }
        if (ShHover(shcp.box)) in->pressed = false, in->released = false;
    }
    if (in->escape) shcp.owner = 0, shcp.drag = 0;
}
static void ShColorPixels(ShRect r, int mode) { // 1: doygunluk x parlaklik (secili ton), 2: ton seridi
    GameOffscreenBuffer* d = shu.target;
    int x0 = (int)r.x, y0 = (int)r.y, w = (int)r.w, h = (int)r.h;
    for (int j = 0; j < h; ++j) {
        int y = y0 + j;
        if (y < 0 || y >= d->height) continue;
        u32* row = (u32*)d->memory + (size_t)y * (size_t)(d->pitch / 4);
        u32 hue_c = ShHsvToRgb((f32)j / (f32)(h > 1 ? h - 1 : 1), 1, 1);
        for (int i = 0; i < w; ++i) {
            int x = x0 + i;
            if (x < 0 || x >= d->width) continue;
            row[x] = mode == 2 ? hue_c : ShHsvToRgb(shcp.h, (f32)i / (f32)(w > 1 ? w - 1 : 1), 1 - (f32)j / (f32)(h > 1 ? h - 1 : 1));
        }
    }
}
static void ShColorDraw(void) {
    if (!shcp.owner) return;
    const ShTheme* t = &shu.theme;
    ShColorLayout();
    ShRect b = shcp.box;
    ShFillRound((ShRect){b.x + ShDp(1), b.y + ShDp(3), b.w, b.h}, 7, 0x0A0A0A);
    ShFillRound(b, 6, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(b, 1), 5, ShMix(t->panel_alt, 0xFFFFFF, 0.02f));
    ShFieldSeen(ShId("sh.color", 0), b);
    ShFieldSeen(ShId("sh.color.sv", 0), shcp.sv);
    ShFieldSeen(ShId("sh.color.hue", 0), shcp.hue);
    ShColorPixels(shcp.sv, 1);
    ShColorPixels(shcp.hue, 2);
    f32 mx = shcp.sv.x + shcp.s * shcp.sv.w, my = shcp.sv.y + (1 - shcp.v) * shcp.sv.h, m = ShDp(5);
    ShOutline((ShRect){mx - m, my - m, 2 * m, 2 * m}, shcp.v > 0.5f ? 0x000000 : 0xFFFFFF);
    ShOutline((ShRect){mx - m - 1, my - m - 1, 2 * m + 2, 2 * m + 2}, shcp.v > 0.5f ? 0xFFFFFF : 0x000000);
    f32 hy = shcp.hue.y + shcp.h * shcp.hue.h;
    ShOutline((ShRect){shcp.hue.x - 2, hy - 2, shcp.hue.w + 4, 4}, 0xFFFFFF);
    for (int i = 0; i < 24 + shcp.recent_count; ++i) {
        ShRect sw = ShColorSwatch(i);
        u32 c = i < 24 ? sh_palette[i] : shcp.recent[i - 24];
        ShFieldSeen(ShId("sh.color.sw", i), sw);
        ShFill(sw, ShHover(sw) ? 0xFFFFFF : t->border);
        ShFill(ShInset(sw, 1), c);
    }
    ShTextIn(SH_FONT_BODY, (ShRect){b.x + ShDp(10), ShColorSwatch(0).y + ShDp(36), b.w - ShDp(20), ShDp(20)}, 11, t->dim,
             shcp.recent_count ? "Son kullanılanlar" : "Son kullanılanlar: henüz yok", SH_ALIGN_LEFT);
    // Alt: eski renk (basinca doner) | yeni renk ve onaltilik deger.
    ShRect back = {b.x + ShDp(10), b.y + b.h - ShDp(34), ShDp(52), ShDp(24)}, now = {back.x + back.w, back.y, ShDp(52), back.h};
    ShFieldSeen(ShId("sh.color.back", 0), back);
    ShFill(back, shcp.start);
    ShFill(now, ShColorNow());
    ShOutline((ShRect){back.x, back.y, back.w + now.w, back.h}, t->border);
    char hex[24];
    sprintf_s(hex, sizeof(hex), "#%06X", ShColorNow());
    ShTextIn(SH_FONT_BODY, (ShRect){now.x + now.w + ShDp(10), back.y, b.x + b.w - now.x - now.w - ShDp(20), back.h}, 13, t->text, hex,
             SH_ALIGN_LEFT);
}
static bool ShFieldColor(uint64_t id, ShRect r, const char* label, u32* color) {
    ShFieldSeen(id, r);
    f32 split = ShFieldSplit(r, label), sw = ShDp(22);
    ShFieldLabel(r, split, label);
    ShRect swatch = {r.x + split, r.y + ShDp(3), sw, r.h - ShDp(6)};
    bool open = shcp.owner == id;
    ShFillRound(swatch, 4, open || ShHover(swatch) ? shu.theme.accent : shu.theme.border);
    ShFill(ShInset(swatch, 2), open ? ShColorNow() : *color & 0xFFFFFF);
    char hex[16];
    sprintf_s(hex, sizeof(hex), "%06X", *color & 0xFFFFFF);
    ShRect rest = {swatch.x + sw + ShDp(4), r.y, r.x + r.w - swatch.x - sw - ShDp(4), r.h};
    ShRect box = {rest.x, r.y + ShDp(2), rest.w - ShDp(26), r.h - ShDp(4)};
    bool changed = false;
    if (shu.in.pressed && ShHover(box)) shu.focus = id;
    if (ShFieldTyping(id, box, hex, false, 7)) {
        char* end = NULL;
        unsigned long v = strtoul(shf.out, &end, 16);
        if (shf.live_commit && strlen(shf.out) != 6)
            ShFieldHold(); // yarim renk
        else if (end != shf.out && !*end && strlen(shf.out) <= 6 && (u32)v != (*color & 0xFFFFFF)) {
            *color = (u32)v;
            changed = true;
        }
    }
    ShRect drop = {rest.x + rest.w - ShDp(22), r.y + ShDp(2), ShDp(22), r.h - ShDp(4)};
    bool click_swatch = ShClick(id + 2, swatch), click_drop = ShClick(id + 1, drop);
    if (click_swatch || click_drop) {
        if (open) shcp.owner = 0;
        else ShColorOpen(id, (ShRect){swatch.x, r.y, drop.x + drop.w - swatch.x, r.h}, *color);
    }
    ShFillRound(drop, 4, ShHover(drop) ? shu.theme.hover : shu.theme.panel_alt);
    ShFieldChevron(drop, shu.theme.dim);
    if (shcp.result_for == id) {
        shcp.result_for = 0;
        if (shcp.result != (*color & 0xFFFFFF)) {
            *color = shcp.result;
            changed = true;
        }
    }
    return changed;
}
// Bolum basligi: cumle duzeninde yari kalin yazi, sagina dogru ince cizgi ("Karonun zemini ─────").
static void ShFieldHeader(ShRect r, const char* title) {
    char text[160];
    ShSentence(title, text, sizeof(text));
    f32 tw = fminf(ShTextWidth(SH_FONT_BOLD, text, 12), r.w);
    ShRect box = {r.x, r.y + ShDp(4), tw + ShDp(1), r.h - ShDp(4)};
    if (tw >= r.w) // dar panel: tasma sayilmaz, kisaltilir
        ShPvLine(box, 12, shu.theme.text, text);
    else
        ShTextIn(SH_FONT_BOLD, box, 12, shu.theme.text, text, SH_ALIGN_LEFT);
    f32 lx = r.x + tw + ShDp(10);
    if (lx < r.x + r.w) ShFill((ShRect){lx, box.y + box.h * 0.5f, r.x + r.w - lx, 1}, shu.theme.border);
}
// Kapanabilen bolum: basliga tiklaninca icindeki satirlar gizlenir (AnHead, LiHeader). Durum basligin adiyla ve rolle
// saklanir, kabuk ayarlarina yazilir (section satirlari); en cok SH_SECTIONS bolum, eskisi duser. Donus: kapali.
enum { SH_SECTIONS = 64 };
static uint64_t sh_sections[SH_SECTIONS];
static int sh_section_count, sh_section_scope; // scope: rol (ayni ad iki rolde ayri)
static bool sh_sections_dirty;
static uint64_t ShSectionKey(const char* title) { // sayilar ve parantez adin parcasi degil: "KLIPLER (12)"
    uint64_t h = UINT64_C(1469598103934665603) ^ (uint64_t)(sh_section_scope + 1);
    for (const char* p = title; *p && *p != '('; ++p) {
        if (*p >= '0' && *p <= '9') continue;
        h ^= (u8)*p;
        h *= UINT64_C(1099511628211);
    }
    return h ? h : 1;
}
static bool ShSectionClosed(uint64_t key) {
    for (int i = 0; i < sh_section_count; ++i)
        if (sh_sections[i] == key) return true;
    return false;
}
static void ShSectionSet(uint64_t key, bool closed) {
    int at = 0;
    while (at < sh_section_count && sh_sections[at] != key) ++at;
    if (closed == (at < sh_section_count)) return;
    if (!closed)
        memmove(&sh_sections[at], &sh_sections[at + 1], (size_t)(--sh_section_count - at) * sizeof(*sh_sections));
    else {
        if (sh_section_count == SH_SECTIONS) memmove(sh_sections, sh_sections + 1, (size_t)--sh_section_count * sizeof(*sh_sections));
        sh_sections[sh_section_count++] = key;
    }
    sh_sections_dirty = true;
}
static bool ShSectionHeader(ShRect r, bool shown, const char* title) {
    const uint64_t key = ShSectionKey(title);
    bool closed = ShSectionClosed(key);
    if (!shown) return closed;
    const f32 icon = ShDp(18);
    if (ShClick(key, r)) ShSectionSet(key, closed = !closed);
    const bool hover = ShHover(r);
    ShFieldHeader((ShRect){r.x, r.y, r.w - icon - ShDp(6), r.h}, title);
    const ShRect at = {r.x + r.w - icon - ShDp(6), r.y + ShDp(4), icon, r.h - ShDp(4)}; // kaydirma cubuguna binmez
    if (ShIconReady()) ShIcon(at, closed ? SHI_CHEVRON_RIGHT : SHI_CHEVRON_DOWN, 9, hover || closed ? shu.theme.text : shu.theme.dim);
    else ShTextIn(SH_FONT_BODY, at, 12, shu.theme.dim, closed ? "+" : "-", SH_ALIGN_CENTER);
    return closed;
}
// Metin + liste: yazilabilir ya da listeden secilir (olay adi, zemin). Donus: degisti.
static bool ShFieldTextList(uint64_t id, ShRect r, const char* label, char* value, size_t cap, const char* const* items,
                            int count) {
    ShFieldSeen(id, r);
    f32 split = ShFieldSplit(r, label), drop_w = ShDp(22);
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + ShDp(2), r.w - split - drop_w - ShDp(2), r.h - ShDp(4)};
    ShRect drop = {r.x + r.w - drop_w, r.y + ShDp(2), drop_w, r.h - ShDp(4)};
    bool changed = false;
    if (shu.in.pressed && ShHover(box)) shu.focus = id;
    if (ShFieldTyping(id, box, value, false, cap) && strcmp(shf.out, value)) {
        strcpy_s(value, cap, shf.out);
        changed = true;
    }
    if (ShClick(id + 1, drop) && count > 0) ShPopupOpen(id + 1, false, (ShRect){box.x, box.y, box.w + drop_w + ShDp(2), box.h}, items, count);
    ShFillRound(drop, 4, ShHover(drop) ? shu.theme.hover : shu.theme.panel_alt);
    ShFieldChevron(drop, shu.theme.dim);
    if (shf.picked_for == id + 1 && shf.picked >= 0) {
        const char* v = items[shf.picked];
        if (!strcmp(v, "(yok)")) v = "";
        shf.picked_for = 0;
        if (strcmp(v, value)) {
            strcpy_s(value, cap, v);
            changed = true;
        }
    }
    return changed;
}
// Kucuk resim: gorseli r icine en-boy koruyarak (buyurken tam katlarla, piksel net) cizer. Donus: cizildi.
static bool ShThumb(ShRect r, const char* ref) {
    int image = ref && ref[0] == '@' ? MagLoadImage(ref) : -1;
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (!im || r.w < 2 || r.h < 2) return false;
    f32 k = fminf(r.w / (f32)im->width, r.h / (f32)im->height);
    if (k > 1) k = floorf(k);
    f32 w = (f32)im->width * k, h = (f32)im->height * k;
    MagDrawImageScaled(image, 0, 0, im->width, im->height, floorf(r.x + (r.w - w) * 0.5f), floorf(r.y + (r.h - h) * 0.5f), k, k);
    return true;
}
// Gorsel alani (25.4d): solda etiket, sagda kucuk resim ve ad; tiklayinca kucuk resim izgarasindan secilir.
// items: "(yok)" ve/veya @image.x. Donus: secildi; *picked secilen sira.
static bool ShFieldImage(uint64_t id, ShRect r, const char* label, const char* current, const char* const* items, int count,
                         int* picked) {
    ShFieldSeen(id, r);
    const ShTheme* t = &shu.theme;
    f32 split = ShFieldSplit(r, label);
    ShFieldLabel(r, split, label);
    ShRect box = {r.x + split, r.y + ShDp(2), r.w - split, r.h - ShDp(4)};
    if (ShClick(id, box) && count > 0) ShPopupOpen(id, true, box, items, count);
    ShFillRound(box, 5, shf.popup == id ? t->accent : ShHover(box) ? t->hover : t->border);
    ShFillRound(ShInset(box, 1), 4, t->bg);
    f32 side = box.h - ShDp(6);
    ShRect pic = {box.x + ShDp(3), box.y + ShDp(3), side, side};
    if (!ShThumb(pic, current)) ShFill(pic, t->panel_alt);
    const char* name = current && current[0] ? ShRefShown(current) : "(yok)";
    ShPvLine((ShRect){pic.x + side + ShDp(6), box.y, box.w - side - ShDp(28), box.h}, 12, t->text, name);
    ShFieldChevron((ShRect){box.x + box.w - ShDp(22), box.y, ShDp(18), box.h}, t->dim);
    if (shf.picked_for == id && shf.picked >= 0) {
        *picked = shf.picked;
        shf.picked_for = 0;
        return true;
    }
    return false;
}
