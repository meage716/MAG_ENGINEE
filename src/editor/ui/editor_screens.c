// UI duzenleyici (Asama 21.3): ekran dosyasi (MAG_SCREEN 1) motorun ayristiricisiyla okunur, burada degistirilir ve tek bicimde
// yeniden yazilir. Ogeler ekle/tasi/boyutla/hizala (ebeveyne gore ankraj)/sil; ozellikler (metin, eylem, bag, font ...).
// Oyun kodu degismez: ekran yalniz Screen("@ui.ad") ile acilir. Yorum satirlari yeniden yazmada korunmaz.
static MagScreenDef ex_screen; // acik alanin cozulmus hali
static void EdScreenQuote(char* out, size_t cap, const char* in) {
    size_t at = 0;
    if (cap < 3) {
        if (cap) out[0] = 0;
        return;
    }
    out[at++] = '"';
    for (const char* p = in; *p && at + 4 < cap; ++p) {
        if (*p == '\n') { // gercek satir sonu dosyayi bolerdi: motorun anladigi \n yazimina cevrilir
            out[at++] = '\\', out[at++] = '\\', out[at++] = 'n';
            continue;
        }
        if (*p == '"' || *p == '\\') out[at++] = '\\';
        out[at++] = *p;
    }
    out[at++] = '"';
    out[at] = 0;
}
// Eksikler 9 ozellikleri: ayristirici MagScreenExtra (screens.c); burada yalniz alanin yeri (yazma ve silme icin).
enum { ED_SCREEN_STRINGS = 14, ED_SCREEN_NUMBERS = 6 };
static char* EdScreenString(MagScreenItem* it, int k, const char** key, size_t* cap) {
    static const char* const keys[ED_SCREEN_STRINGS] = {"show", "enable", "active",  "marker", "cell",    "fill_image", "tip",
                                                        "confirm", "yes", "no",      "options", "values", "filter",     "max"};
    char* const at[ED_SCREEN_STRINGS] = {it->show, it->enable, it->active, it->marker, it->cell,   it->fill_image, it->tip,
                                         it->confirm, it->yes, it->no,     it->options, it->values, it->filter,    it->max_bind};
    static const size_t caps[ED_SCREEN_STRINGS] = {64, 64, 64, 64, 64, 64, 96, 120, 32, 32, 160, 96, 16, 64};
    *key = k == 10 && it->kind == SC_MAP ? "floors" : keys[k];
    if (cap) *cap = caps[k];
    return at[k];
}
static int* EdScreenNumber(MagScreenItem* it, int k, const char** key) {
    static const char* const keys[ED_SCREEN_NUMBERS] = {"page", "cols", "frames", "notches", "pulse", "speed"};
    int* const at[ED_SCREEN_NUMBERS] = {&it->page, &it->cols, &it->frames, &it->notches, &it->pulse, &it->speed};
    *key = keys[k];
    return at[k];
}
static const char* const ed_screen_dirs[4] = {"right", "left", "up", "down"};
// Oge ozelligini bosalt; false: bu listede yok.
static bool EdScreenClear(MagScreenItem* it, const char* key) {
    const char* name;
    for (int k = 0; k < ED_SCREEN_STRINGS; ++k) {
        char* at = EdScreenString(it, k, &name, NULL);
        if (!strcmp(name, key)) return at[0] = 0, true;
    }
    for (int k = 0; k < ED_SCREEN_NUMBERS; ++k) {
        int* at = EdScreenNumber(it, k, &name);
        if (!strcmp(name, key)) return *at = 0, true;
    }
    if (!strcmp(key, "dir")) return it->dir = 0, true;
    if (!strcmp(key, "ghost")) return it->ghost = 0, true;
    return false;
}
// Yeni oge: turune gore baslangic boyu, yazisi, zorunlu alanlari. Ekrana daha eklenmez (d->count degismez).
static bool EdScreenNewItem(MagScreenDef* w, int kind, int parent) {
    if (kind < 0 || kind >= SC_KINDS) return EdFail("Öğe türü geçersiz.");
    if (w->count == MAG_SCREEN_ITEMS) return EdFail("En çok 160 öğe.");
    if (parent >= 0 && (parent >= w->count || w->item[parent].kind != SC_PANEL || kind == SC_PANEL)) parent = -1;
    MagScreenItem* it = &w->item[w->count];
    memset(it, 0, sizeof(*it));
    it->kind = kind, it->parent = parent, it->size = 1, it->max = 100, it->rows = 4, it->focus = w->count;
    static const int sizes[SC_KINDS][2] = {{480, 300}, {300, 32}, {96, 96},   {240, 44},  {240, 40}, {240, 40},
                                           {300, 160}, {240, 24}, {480, 320}, {400, 40}, {640, 400}};
    it->w = (f32)sizes[kind][0], it->h = (f32)sizes[kind][1];
    if (kind == SC_PANEL)
        it->anchor = 4;
    else
        it->x = 24, it->y = 24 + (f32)(w->count % 6) * 48;
    static const char* const texts[SC_KINDS] = {"",         "Metin", "", "Düğme", "Seçenek", "Ayar", "", "Gösterge", "",
                                                "Sarsıntı", "* Yapım\\nAdın"};
    strcpy_s(it->text, sizeof(it->text), texts[kind]);
    if (kind == SC_IMAGE) {
        for (int a = 0; a < ed.project.count && !it->image[0]; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_IMAGE)
                snprintf(it->image, sizeof(it->image), "@%s", ed.project.entries[a].id);
        if (!it->image[0]) return EdFail("Resim öğesi için projede bir görsel gerekli.");
    }
    if (kind == SC_LIST) strcpy_s(it->source, sizeof(it->source), "inventory");
    if (kind == SC_CHOICE) { // calisan bir ornek: ekran sarsintisi
        strcpy_s(it->bind, sizeof(it->bind), "OPTION.shake");
        strcpy_s(it->options, sizeof(it->options), "Kapalı|Az|Tam");
        strcpy_s(it->values, sizeof(it->values), "0|50|100");
    }
    if (kind == SC_ROLL) it->speed = 40, it->align = 1;
    for (int n = 1; n < 1000; ++n) {
        snprintf(it->name, sizeof(it->name), "%s%d", mag_screen_kinds[kind], n);
        bool used = false;
        for (int i = 0; i < w->count; ++i) used = used || !strcmp(w->item[i].name, it->name);
        if (!used) break;
    }
    return true;
}
static const char* const ed_screen_colors[5] = {"select", "border", "track", "on", "off"};
// Ogenin varsayilandan farkli ozellikleri: dosyadaki sirayla "anahtar" ve "deger" (gerekiyorsa tirnakli).
typedef struct {
    char key[12], value[400];
} EdScreenPair;
enum { ED_SCREEN_PAIRS = 64 };
static int EdScreenPairs(const MagScreenItem* it, EdScreenPair* out) {
    int n = 0;
#define ED_PAIR(name_, ...) (strcpy_s(out[n].key, sizeof(out[n].key), name_), snprintf(out[n].value, sizeof(out[n].value), __VA_ARGS__), ++n)
#define ED_QUOTED(name_, text_) (strcpy_s(out[n].key, sizeof(out[n].key), name_), EdScreenQuote(out[n].value, sizeof(out[n].value), text_), ++n)
    if (it->align) ED_PAIR("align", "%s", it->align == 1 ? "center" : "right");
    if (it->text[0]) ED_QUOTED("text", it->text);
    if (it->empty[0]) ED_QUOTED("empty", it->empty);
    if (it->row[0]) ED_QUOTED("row", it->row);
    if (it->font[0]) ED_PAIR("font", "%s", it->font);
    if (it->image[0]) ED_PAIR("image", "%s", it->image);
    if (it->action[0]) ED_QUOTED("action", it->action);
    if (it->bind[0]) ED_PAIR("bind", "%s", it->bind);
    if (it->source[0]) ED_PAIR("source", "%s", it->source);
    if (it->color) ED_PAIR("color", "%06X", it->color & 0xFFFFFF);
    if (it->fill) ED_PAIR("fill", "%06X", it->fill & 0xFFFFFF);
    if (it->size != 1) ED_PAIR("size", "%d", it->size);
    if (it->max != 100 && !it->max_bind[0]) ED_PAIR("max", "%d", it->max);
    if (it->rows != 4) ED_PAIR("rows", "%d", it->rows);
    if (it->look) ED_PAIR("look", "%s", MagScreenLookWord(it->kind, it->look));
    for (int k = 0; k < ED_SCREEN_STRINGS; ++k) {
        const char *key, *own = EdScreenString((MagScreenItem*)it, k, &key, NULL);
        if (own[0]) ED_QUOTED(key, own);
    }
    for (int k = 0; k < ED_SCREEN_NUMBERS; ++k) {
        const char* key;
        const int own = *EdScreenNumber((MagScreenItem*)it, k, &key);
        if (own) ED_PAIR(key, "%d", own);
    }
    if (it->dir) ED_PAIR("dir", "%s", ed_screen_dirs[it->dir]);
    if (it->ghost) ED_PAIR("ghost", "%06X", it->ghost & 0xFFFFFF);
    if (it->wrap) ED_PAIR("wrap", "true");
    for (int k = 0; k < 5; ++k) {
        const u32 own = *MagScreenColorOf((MagScreenItem*)it, ed_screen_colors[k]);
        if (own) ED_PAIR(ed_screen_colors[k], "%06X", own & 0xFFFFFF);
    }
    static const char* map_keys[4] = {"here", "room", "unknown", "line"};
    const u32 map_colors[4] = {it->here, it->room, it->unknown, it->link};
    for (int k = 0; k < 4; ++k)
        if (map_colors[k]) ED_PAIR(map_keys[k], "%06X", map_colors[k] & 0xFFFFFF);
    if (it->box) ED_PAIR("box", "%d", it->box);
#undef ED_PAIR
#undef ED_QUOTED
    return n;
}
// Bilesenin yeri: yalniz bilesenden farkli olan yazilir. moved: icindeki bir ogenin yeri degismis (bilesende degismeli).
static bool EdScreenWriteUse(const MagScreenDef* d, int use, char* out, size_t cap, size_t* at) {
    static MagScreenDef made;
    static EdScreenPair now[ED_SCREEN_PAIRS], base[ED_SCREEN_PAIRS];
    const MagScreenUse* u = &d->use[use];
    const MagScreenItem* root = &d->item[u->first];
    char why[200];
    const MagScreenDef* comp = MagScreenComponent(u->ref, why);
    if (!comp) return EdFail(why);
    memset(&made, 0, sizeof(made));
    if (comp->count != u->count || !MagScreenPlace(&made, comp, u->ref, root->name, (int)root->x, (int)root->y, 0))
        return EdFail("Bileşenin öğeleri değişmiş: ekranı yeniden aç.");
    if (!AseAppend(out, cap, at, "use %s %s %d %d", root->name, u->ref, (int)root->x, (int)root->y)) return false;
    if (root->parent >= 0 && !AseAppend(out, cap, at, " parent=%s", d->item[root->parent].name)) return false;
    if (root->anchor && !AseAppend(out, cap, at, " anchor=%s", mag_screen_anchors[root->anchor])) return false;
    for (int k = 0; k < u->count; ++k) {
        const MagScreenItem *it = &d->item[u->first + k], *from = &made.item[k];
        char head[40] = "";
        if (k) snprintf(head, sizeof(head), "%s.", comp->item[k].name);
        if (it->w != from->w || it->h != from->h || (k && (it->x != from->x || it->y != from->y || it->anchor != from->anchor)))
            return EdFail("Bileşenin içindeki yer ve boy bileşenin kendisinde değişir: Bileşeni aç.");
        const int n = EdScreenPairs(it, now), m = EdScreenPairs(from, base);
        for (int i = 0; i < n; ++i) {
            bool same = false;
            for (int j = 0; j < m; ++j) same = same || (!strcmp(now[i].key, base[j].key) && !strcmp(now[i].value, base[j].value));
            if (!same && !AseAppend(out, cap, at, " %s%s=%s", head, now[i].key, now[i].value)) return false;
        }
        for (int j = 0; j < m; ++j) { // bilesende var, burada yok
            bool kept = false;
            for (int i = 0; i < n; ++i) kept = kept || !strcmp(now[i].key, base[j].key);
            if (!kept && !AseAppend(out, cap, at, " %s%s=\"\"", head, base[j].key)) return false;
        }
        if (it->focus - u->first != from->focus && !AseAppend(out, cap, at, " %sfocus=%d", head, it->focus)) return false;
    }
    return AseAppend(out, cap, at, "\n");
}
static bool EdScreenWrite(const MagScreenDef* d, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    if (!AseAppend(out, cap, &at, "MAG_SCREEN 1\n%sdesign %d %d\nmodal %s\n%stheme panel=%06X accent=%06X text=%06X dim=%06X%s%s",
                   d->component ? "component true\n" : "", d->design_w, d->design_h, d->modal ? "true" : "false",
                   d->back ? "back true\n" : "", d->panel, d->accent, d->text, d->dim, d->font[0] ? " font=" : "", d->font))
        return false;
    static const char* const theme_keys[3] = {"button", "border", "select"};
    const u32 theme_colors[3] = {d->button, d->border, d->select};
    for (int k = 0; k < 3; ++k)
        if (theme_colors[k] && !AseAppend(out, cap, &at, " %s=%06X", theme_keys[k], theme_colors[k] & 0xFFFFFF)) return false;
    if (!AseAppend(out, cap, &at, "\n")) return false;
    if (d->backdrop[0] && !AseAppend(out, cap, &at, "backdrop %s\n", d->backdrop)) return false;
    if (d->enter && !AseAppend(out, cap, &at, "enter %s %d\n", d->enter == 1 ? "fade" : "rise", d->enter_ms)) return false;
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        static EdScreenPair pair[ED_SCREEN_PAIRS];
        if (it->use) {
            if (!EdScreenWriteUse(d, it->use - 1, out, cap, &at)) return false;
            i = d->use[it->use - 1].first + d->use[it->use - 1].count - 1;
            continue;
        }
        if (!AseAppend(out, cap, &at, "%s %s %d %d %d %d", mag_screen_kinds[it->kind], it->name, (int)it->x, (int)it->y,
                       (int)it->w, (int)it->h))
            return false;
        if (it->parent >= 0 && !AseAppend(out, cap, &at, " parent=%s", d->item[it->parent].name)) return false;
        if (it->anchor && !AseAppend(out, cap, &at, " anchor=%s", mag_screen_anchors[it->anchor])) return false;
        const int n = EdScreenPairs(it, pair);
        for (int k = 0; k < n; ++k)
            if (!AseAppend(out, cap, &at, " %s=%s", pair[k].key, pair[k].value)) return false;
        if (it->focus != i && !AseAppend(out, cap, &at, " focus=%d", it->focus)) return false;
        if (!AseAppend(out, cap, &at, "\n")) return false;
    }
    return true;
}
// Ogeleri verilen sirayla (eski numaralar) yeniden dizer; listede olmayan silinir. Ebeveyn cocugundan once, bilesenin ogeleri
// ard arda olmali. Varsayilan Tab sirasi yeni siraya uyar.
static bool EdScreenOrder(MagScreenDef* w, const int* order, int n) {
    static MagScreenDef old;
    static int to[MAG_SCREEN_ITEMS];
    old = *w;
    for (int i = 0; i < MAG_SCREEN_ITEMS; ++i) to[i] = -1;
    w->count = w->uses = 0;
    for (int k = 0; k < n; ++k) {
        const int i = order[k];
        if (i < 0 || i >= old.count || to[i] >= 0) return *w = old, EdFail("Öğe sırası bozuk.");
        MagScreenItem* it = &w->item[k];
        *it = old.item[i];
        to[i] = k;
        if (it->parent >= 0 && to[it->parent] < 0) return *w = old, EdFail("Panel içindekilerden önce gelmeli.");
        if (it->parent >= 0) it->parent = to[it->parent];
        if (it->use) {
            const MagScreenUse* u = &old.use[it->use - 1];
            if (i == u->first) {
                if (w->uses == MAG_SCREEN_USES) return *w = old, EdFail("En çok 32 bileşen.");
                w->use[w->uses] = *u;
                w->use[w->uses++].first = k;
            }
            if (!w->uses || w->use[w->uses - 1].first + i - u->first != k) return *w = old, EdFail("Bileşenin öğeleri birlikte durur.");
            it->focus = it->focus - u->first + w->use[w->uses - 1].first;
            it->use = w->uses;
        } else if (it->focus == i)
            it->focus = k;
        w->count = k + 1;
    }
    for (int u = 0; u < w->uses; ++u)
        if (w->use[u].first + w->use[u].count > w->count) return *w = old, EdFail("Bileşenin öğeleri birlikte durur.");
    return true;
}
// Alinan ogeler (take) ve icindekiler gider.
static bool EdScreenDrop(MagScreenDef* w, bool* take) {
    static int order[MAG_SCREEN_ITEMS];
    int n = 0;
    for (int i = 0; i < w->count; ++i)
        if (w->item[i].use && take[i])
            for (int k = 0; k < w->use[w->item[i].use - 1].count; ++k) take[w->use[w->item[i].use - 1].first + k] = true;
    for (int i = 0; i < w->count; ++i) {
        if (w->item[i].parent >= 0 && take[w->item[i].parent]) take[i] = true;
        if (!take[i]) order[n++] = i;
    }
    return EdScreenOrder(w, order, n);
}
static bool EdScreenParseText(const char* text, MagScreenDef* d, const char* id) {
    static char copy[EX_BYTES];
    strcpy_s(copy, sizeof(copy), text);
    memset(d, 0, sizeof(*d));
    d->asset = -1;
    strcpy_s(d->id, sizeof(d->id), id);
    return MagScreenParse(copy, d);
}
static void ExScreenDecode(void) {
    if (!EdScreenParseText(ex.text, &ex_screen, ed.project.entries[ex.asset].id)) ex_screen.ok = false;
}
static bool ExScreenCommit(const MagScreenDef* d) {
    static char text[EX_BYTES];
    if (!EdScreenWrite(d, text, sizeof(text))) return EdFail("Ekran dosyası çok büyük.");
    return ExCommit(text);
}
static bool ExScreenBegin(MagScreenDef* work) {
    if (ex.kind != EX_SCREEN || !ex_screen.ok)
        return EdFail("UI ekranı açık değil ya da dosya bozuk (metin görünümünde düzeltin).");
    *work = ex_screen;
    return true;
}
static int ExScreenAdd(int kind, int parent) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w)) return -1;
    if (!EdScreenNewItem(&w, kind, parent)) return -1;
    ++w.count;
    return ExScreenCommit(&w) ? w.count - 1 : -1;
}
static bool ExScreenMove(int i, int x, int y) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w) || i < 0 || i >= w.count) return false;
    w.item[i].x = (f32)(x / 4 * 4);
    w.item[i].y = (f32)(y / 4 * 4);
    return ExScreenCommit(&w);
}
static bool ExScreenResize(int i, int width, int height) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w) || i < 0 || i >= w.count) return false;
    if (width < 8) width = 8;
    if (height < 8) height = 8;
    w.item[i].w = (f32)(width / 4 * 4);
    w.item[i].h = (f32)(height / 4 * 4);
    return ExScreenCommit(&w);
}
// Hizala: 0 sol, 1 yatay orta, 2 sag, 3 ust, 4 dikey orta, 5 alt (ebeveyne ya da ekrana gore; ankraj ve konum).
static bool ExScreenAlign(int i, int mode) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w) || i < 0 || i >= w.count || mode < 0 || mode > 5) return false;
    MagScreenItem* it = &w.item[i];
    int col = it->anchor % 3, row = it->anchor / 3;
    if (mode < 3) {
        col = mode;
        it->x = 0;
    } else {
        row = mode - 3;
        it->y = 0;
    }
    it->anchor = row * 3 + col;
    return ExScreenCommit(&w);
}
static bool ExScreenDelete(int i) {
    static MagScreenDef w;
    static bool take[MAG_SCREEN_ITEMS];
    if (!ExScreenBegin(&w) || i < 0 || i >= w.count) return false;
    memset(take, 0, sizeof(take));
    take[i] = true;
    return EdScreenDrop(&w, take) && ExScreenCommit(&w);
}
// Ozellik: name, x, y, w, h, text, action, bind, font, image, source, anchor, align, size, rows, max, focus, color, fill, parent.
static bool ExScreenSetOn(MagScreenDef* w, int i, const char* key, const char* value) {
    if (i < 0 || i >= w->count) return false;
    MagScreenItem* it = &w->item[i];
    int n = atoi(value);
    if (it->use && (!strcmp(key, "w") || !strcmp(key, "h") ||
                    (i != w->use[it->use - 1].first && (!strcmp(key, "x") || !strcmp(key, "y") || !strcmp(key, "anchor") || !strcmp(key, "parent")))))
        return EdFail("Bileşenin içindeki yer ve boy bileşenin kendisinde değişir: Bileşeni aç.");
    if (!strcmp(key, "name") && it->use) { // bilesenin yeri: icindekilerin adi da degisir
        const MagScreenUse u = w->use[it->use - 1];
        const size_t old = strlen(w->item[u.first].name);
        char now[80];
        if (i != u.first) return EdFail("Bileşenin içindeki ad bileşenin kendisinde değişir.");
        for (int k = 0; k < u.count; ++k) {
            snprintf(now, sizeof(now), "%s%s", value, k ? w->item[u.first + k].name + old : "");
            if (!MagScreenName(now)) return EdFail("Ad: a-z 0-9 _ (bileşende öğe adıyla birlikte en çok 31 harf).");
            for (int j = 0; j < w->count; ++j)
                if ((j < u.first || j >= u.first + u.count) && !strcmp(w->item[j].name, now)) return EdFail("Bu ad başka öğede.");
        }
        for (int k = u.count - 1; k >= 0; --k) {
            snprintf(now, sizeof(now), "%s%s", value, k ? w->item[u.first + k].name + old : "");
            strcpy_s(w->item[u.first + k].name, 32, now);
        }
        strcpy_s(w->use[it->use - 1].name, 32, value);
    } else if (!strcmp(key, "name")) {
        if (!MagScreenName(value)) return EdFail("Öge adı: a-z 0-9 _ (en fazla 31).");
        for (int k = 0; k < w->count; ++k)
            if (k != i && !strcmp(w->item[k].name, value)) return EdFail("Bu ad başka ögede.");
        strcpy_s(it->name, sizeof(it->name), value);
    } else if (!strcmp(key, "x"))
        it->x = (f32)n;
    else if (!strcmp(key, "y"))
        it->y = (f32)n;
    else if (!strcmp(key, "w"))
        it->w = (f32)(n < 1 ? 1 : n);
    else if (!strcmp(key, "h"))
        it->h = (f32)(n < 1 ? 1 : n);
    else if (!strcmp(key, "size"))
        it->size = n;
    else if (!strcmp(key, "rows"))
        it->rows = n;
    else if (!strcmp(key, "max")) { // sayi ya da (gosterge) bir bag: HEALTH.max
        const bool number = value[0] >= '0' && value[0] <= '9';
        if (!number && (it->kind != SC_GAUGE || !MagScreenBind(value) || strlen(value) >= sizeof(it->max_bind)))
            return EdFail("En çok: sayı ya da HEALTH.max gibi bir değer.");
        it->max = number ? n : 100;
        strcpy_s(it->max_bind, sizeof(it->max_bind), number ? "" : value);
    }
    else if (!strcmp(key, "focus"))
        it->focus = n;
    else if (!strcmp(key, "wrap"))
        it->wrap = !strcmp(value, "true");
    else if (!strcmp(key, "look")) {
        const int look = MagScreenLookOf(it->kind, value[0] ? value : "box");
        if (look < 0) return EdFail("Bu öğenin böyle bir görünüşü yok.");
        it->look = look;
    }
    else if (!strcmp(key, "anchor")) {
        int a = -1;
        for (int k = 0; k < 9; ++k)
            if (!strcmp(value, mag_screen_anchors[k])) a = k;
        if (a < 0) return EdFail("Ankraj: top-left ... bottom-right.");
        it->anchor = a;
    } else if (!strcmp(key, "align"))
        it->align = !strcmp(value, "center") ? 1 : !strcmp(value, "right") ? 2 : 0;
    else if (!strcmp(key, "box"))
        it->box = !value[0] || n == 0 ? 0 : n < 30 ? 30 : n > 100 ? 100 : n;
    else if (!strcmp(key, "here") || !strcmp(key, "room") || !strcmp(key, "unknown") || !strcmp(key, "line")) {
        u32 c = 0;
        if (value[0] && !MagScreenHex(value, &c)) return EdFail("Renk RRGGBB.");
        u32* f = key[0] == 'h' ? &it->here : key[0] == 'r' ? &it->room : key[0] == 'u' ? &it->unknown : &it->link;
        *f = value[0] ? c | 0x1000000 : 0;
    } else if (!strcmp(key, "select") || !strcmp(key, "border") || !strcmp(key, "track") || !strcmp(key, "on") || !strcmp(key, "off")) {
        u32 c = 0;
        if (value[0] && !MagScreenHex(value, &c)) return EdFail("Renk RRGGBB.");
        *MagScreenColorOf(it, key) = value[0] ? c | 0x1000000 : 0;
    } else if (!strcmp(key, "color") || !strcmp(key, "fill")) {
        u32 c = 0;
        if (value[0] && !MagScreenHex(value, &c)) return EdFail("Renk RRGGBB.");
        if (key[0] == 'c')
            it->color = value[0] ? c | 0x1000000 : 0;
        else
            it->fill = value[0] ? c | 0x1000000 : 0;
    } else if (!strcmp(key, "parent")) {
        int p = -1;
        for (int k = 0; k < i; ++k)
            if (!strcmp(w->item[k].name, value) && w->item[k].kind == SC_PANEL) p = k;
        if (value[0] && p < 0) return EdFail("Ebeveyn daha önceki bir panel olmalı.");
        it->parent = p;
    } else {
        char* field = !strcmp(key, "text")     ? it->text
                      : !strcmp(key, "action") ? it->action
                      : !strcmp(key, "bind")   ? it->bind
                      : !strcmp(key, "font")   ? it->font
                      : !strcmp(key, "image")  ? it->image
                      : !strcmp(key, "source") ? it->source
                      : !strcmp(key, "empty")  ? it->empty
                      : !strcmp(key, "row")    ? it->row
                                               : NULL;
        size_t cap = !strcmp(key, "text")     ? sizeof(it->text)
                     : !strcmp(key, "action") ? sizeof(it->action)
                     : !strcmp(key, "bind")   ? sizeof(it->bind)
                     : !strcmp(key, "source") ? sizeof(it->source)
                     : !strcmp(key, "empty")  ? sizeof(it->empty)
                     : !strcmp(key, "row")    ? sizeof(it->row)
                                              : 64;
        if (!field) { // Eksikler 9 ozellikleri: motorun ayristiricisi denetler
            if (!value[0]) return EdScreenClear(it, key) || EdFail("Bilinmeyen özellik.");
            MagScreenDef* check = w;
            const int took = MagScreenExtra(check, it, key, value, 0);
            if (took > 0) return true;
            w->ok = true; // MagScreenFail tanimi bozuk isaretler; belge oldugu gibi kaldi
            char why[240];
            snprintf(why, sizeof(why), "%s", took < 0 ? w->error : "Bilinmeyen özellik.");
            w->error[0] = 0;
            return EdFail(why);
        }
        if (strlen(value) >= cap) return EdFail("Değer çok uzun.");
        strcpy_s(field, cap, value);
    }
    return true;
}
static bool ExScreenSet(int i, const char* key, const char* value) {
    static MagScreenDef w;
    return ExScreenBegin(&w) && ExScreenSetOn(&w, i, key, value) && ExScreenCommit(&w);
}
// Ozellik panelinin alanlari tek geri alma adiminda.
static bool ExScreenSetMany(int i, const char* const* keys, const char* const* values, int n) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w)) return false;
    for (int k = 0; k < n; ++k)
        if (!ExScreenSetOn(&w, i, keys[k], values[k])) return false;
    return ExScreenCommit(&w);
}
static bool ExScreenTheme(const char* key, const char* value) {
    static MagScreenDef w;
    if (!ExScreenBegin(&w)) return false;
    u32 c;
    if (!strcmp(key, "modal"))
        w.modal = !strcmp(value, "true");
    else if (!strcmp(key, "font")) {
        if (value[0] && value[0] != '@' && strcmp(value, "pixel")) return EdFail("Font @font.ad ya da pixel.");
        strcpy_s(w.font, sizeof(w.font), value);
    } else if (!MagScreenHex(value, &c))
        return EdFail("Renk RRGGBB.");
    else if (!strcmp(key, "panel"))
        w.panel = c;
    else if (!strcmp(key, "accent"))
        w.accent = c;
    else if (!strcmp(key, "text"))
        w.text = c;
    else if (!strcmp(key, "dim"))
        w.dim = c;
    else
        return EdFail("Tema: panel, accent, text, dim, font, modal.");
    return ExScreenCommit(&w);
}
// Onizlemede (vw x vh) noktadaki en ustteki oge; yoksa -1.
static int ExScreenHit(const MagScreenDef* d, f32 vw, f32 vh, f32 px, f32 py) {
    MagScreenRect view = MagScreenView(d, vw, vh);
    const bool keep = mag_screen_sample;
    int hit = -1;
    mag_screen_sample = true; // kosula bakilmaz, sayfaya bakilir (mag_screen_sample_page)
    for (int i = d->count - 1; i >= 0 && hit < 0; --i) {
        MagScreenRect r = MagScreenBox(d, i, view);
        if (MagScreenSeen(d, i, mag_screen_sample_page) && px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h) hit = i;
    }
    mag_screen_sample = keep;
    return hit;
}
// Yeni ekran: ortada panel, baslik ve kapatma dugmesi; ui.ad, screens/ad.mag.
static int EdNewScreen(const char* name) {
    if (!EdContentName(name)) {
        EdFail("Ekran adı: küçük harf, rakam ve _ (en fazla 40).");
        return -1;
    }
    char id[64], file[96], body[1024];
    snprintf(id, sizeof(id), "ui.%s", name);
    snprintf(file, sizeof(file), "screens/%s.mag", name);
    snprintf(
        body, sizeof(body),
        "MAG_SCREEN 1\n# Görsel UI ekranı (Aşama 21.3): editörde UI alanında düzenlenir. Oyun kodu: Screen(\"@ui.%s\").\ndesign 1280 720\nmodal true\ntheme panel=20272F accent=BFA77A text=EBE9E3 dim=78818B\n"
        "panel root 0 0 480 300 anchor=center\ntext title 0 24 480 40 parent=root align=center text=\"%s\" size=2\nbutton close 120 220 240 44 parent=root text=\"Kapat\" action=close\n",
        name, name);
    return EdRegisterContent(MAG_CONTENT_UI, id, file, body, NULL);
}
// Hazir ekranlar (Asama 21.4): ana menu, duraklat, ayarlar, kayit/yukle, envanter, esya inceleme, gorev gunlugu, defter, harita. Birbirine
// bagli ekranlar olusturulur (var olanlara dokunulmaz) ve ayar dosyasina 'menu @ui.main_menu' ve 'pause @ui.pause' yazilir:
// oyun Start'ta ana menuyle acilir, P duraklatir; kod gerekmez. Ekranlar sonra UI alaninda serbestce degistirilir.
#define ED_SCR_HEAD \
    "MAG_SCREEN 1\n# Hazır ekran (Aşama 21.4): UI alanında değiştirilebilir.\ndesign 1280 720\nmodal true\nback %s\ntheme panel=20272F accent=BFA77A text=EBE9E3 dim=78818B\n"
static const struct {
    const char* name;
    const char* body;
} ed_ready_screens[] = {
    {"main_menu", ED_SCR_HEAD
     "panel root 0 0 480 400 anchor=center\ntext title 0 24 480 48 parent=root align=center text=\"Ana Menü\" size=2\n"
     "button new_game 90 100 300 48 parent=root text=\"Yeni oyun\" action=close\nbutton continue 90 160 300 48 parent=root text=\"Son kayıttan devam et\" action=load:last enable=SAVES\n"
     "button settings 90 220 300 48 parent=root text=\"Ayarlar\" action=open:@ui.settings\nbutton quit 90 280 300 48 parent=root text=\"Çıkış\" action=quit\n"},
    {"pause", ED_SCR_HEAD
     "panel root 0 0 480 470 anchor=center\ntext title 0 20 480 44 parent=root align=center text=\"Duraklatıldı\" size=2\n"
     "button resume 90 80 300 44 parent=root text=\"Devam\" action=close\nbutton inventory 90 132 300 44 parent=root text=\"Envanter\" action=open:@ui.inventory\n"
     "button quests 90 184 300 44 parent=root text=\"Görevler\" action=open:@ui.quests\nbutton saves 90 236 300 44 parent=root text=\"Kaydet / Yükle\" action=open:@ui.saves\n"
     "button settings 90 288 300 44 parent=root text=\"Ayarlar\" action=open:@ui.settings\nbutton restart 90 340 300 44 parent=root text=\"Baştan başla\" action=restart\nbutton quit 90 392 300 44 parent=root text=\"Çıkış\" action=quit\n"},
    {"settings", ED_SCR_HEAD // iki sayfa: ses ve dil, gorunus; oyuncunun secenekleri
     "panel root 0 0 560 560 anchor=center\ntext title 0 16 560 44 parent=root align=center text=\"Ayarlar\" size=2\n"
     "slider music 80 122 400 40 parent=root text=\"Müzik {VOLUME.music}\" bind=VOLUME.music page=1\nslider effects 80 168 400 40 parent=root text=\"Efektler {VOLUME.effects}\" bind=VOLUME.effects page=1\n"
     "slider ambience 80 214 400 40 parent=root text=\"Ortam {VOLUME.ambience}\" bind=VOLUME.ambience page=1\nslider ui_volume 80 260 400 40 parent=root text=\"Arayüz {VOLUME.ui}\" bind=VOLUME.ui page=1\n"
     "slider text_speed 80 306 400 40 parent=root text=\"Yazı hızı {TEXTSPEED}\" bind=TEXTSPEED max=100 page=1\nslider ui_scale 80 352 400 40 parent=root text=\"Arayüz ölçeği {UISCALE}\" bind=UISCALE max=200 page=1\n"
     "button turkish 80 408 196 40 parent=root text=\"Türkçe\" action=language:tr page=1\nbutton english 284 408 196 40 parent=root text=\"English\" action=language:en page=1\n"
     "choice screen 60 122 440 40 parent=root text=\"Ekran\" bind=OPTION.fullscreen options=\"Pencere|Tam ekran\" values=\"0|1\" page=2\n"
     "choice shake 60 168 440 40 parent=root text=\"Sarsıntı\" bind=OPTION.shake options=\"Kapalı|Az|Tam\" values=\"0|50|100\" page=2\n"
     "choice flash 60 214 440 40 parent=root text=\"Parlama\" bind=OPTION.flash options=\"Kapalı|Az|Tam\" values=\"0|50|100\" page=2\n"
     "choice hud 60 260 440 40 parent=root text=\"Göstergeler\" bind=OPTION.hud options=\"Hep|Gerekince|Gizli\" values=\"0|1|2\" page=2\n"
     "choice tips 60 306 440 40 parent=root text=\"Tuş istemleri\" bind=OPTION.tips options=\"Kapalı|Açık\" values=\"0|1\" page=2\n"
     "choice rumble 60 352 440 40 parent=root text=\"Kol titreşimi\" bind=OPTION.rumble options=\"Kapalı|Az|Tam\" values=\"0|50|100\" page=2\n"
     "button keys 130 408 300 40 parent=root text=\"Tuşlar\" action=open:@ui.keys page=2\n"
     "choice talk_auto 60 122 440 40 parent=root text=\"Otomatik ilerle\" bind=OPTION.auto options=\"Kapalı|Yavaş|Orta|Hızlı\" values=\"0|1|2|3\" page=3\n"
     "choice talk_skip 60 168 440 40 parent=root text=\"Hızlı geç\" bind=OPTION.skip options=\"Okunanları|Hepsini\" values=\"0|1\" page=3\n"
     "choice talk_timer 60 214 440 40 parent=root text=\"Seçim süresi\" bind=OPTION.timer options=\"Normal|İki kat|Süresiz\" values=\"0|1|2\" page=3\n"
     "choice run 60 260 440 40 parent=root text=\"Koşu\" bind=OPTION.run options=\"Basılı tut|Aç / kapa\" values=\"0|1\" page=3\n"
     "choice captions 60 122 440 40 parent=root text=\"Ses altyazısı\" bind=OPTION.captions options=\"Kapalı|Açık\" values=\"0|1\" page=4\n"
     "choice color 60 168 440 40 parent=root text=\"Renk görme\" bind=OPTION.color options=\"Olağan|Kırmızı zayıf|Yeşil zayıf|Mavi zayıf\" values=\"0|1|2|3\" page=4\n"
     "choice contrast 60 214 440 40 parent=root text=\"Yüksek karşıtlık\" bind=OPTION.contrast options=\"Kapalı|Açık\" values=\"0|1\" page=4\n"
     "choice marks 60 260 440 40 parent=root text=\"İşaretler\" bind=OPTION.marks options=\"Kapalı|Açık\" values=\"0|1\" page=4\n"
     "text marks_help 60 304 440 28 parent=root align=center color=78818B text=\"Kullanılabilir şeyler belirginleşir.\" page=4\n"
     "slider voice 80 306 400 40 parent=root text=\"Konuşma sesi {OPTION.voice}\" bind=OPTION.voice page=3\n"
     "button back 130 488 300 44 parent=root text=\"Geri\" action=back\n"
     "button tab_sound 50 70 112 38 parent=root text=\"Ses, dil\" action=page:1\nbutton tab_view 166 70 112 38 parent=root text=\"Görünüş\" action=page:2\n"
     "button tab_talk 282 70 112 38 parent=root text=\"Konuşma\" action=page:3\nbutton tab_access 398 70 112 38 parent=root text=\"Erişim\" action=page:4\n"},
    {"keys", ED_SCR_HEAD
     "panel root 0 0 640 560 anchor=center\ntext title 0 16 640 44 parent=root align=center text=\"Tuşlar\" size=2\n"
     "list binds 60 76 520 360 parent=root source=keys rows=9\ntext help 60 442 520 28 parent=root align=center color=78818B text=\"Satırı seç, Enter'a bas, sonra yeni tuşa.\"\n"
     "button reset 60 490 250 44 parent=root text=\"Varsayılana döndür\" action=keys:reset confirm=\"Bütün tuşlar varsayılana dönsün mü?\"\nbutton back 330 490 250 44 parent=root text=\"Geri\" action=back\n"},
    {"death", "MAG_SCREEN 1\n# Ölüm ekranı (Eksikler 9): oyuncu ölünce açılır (ayar death, death_delay).\ndesign 1280 720\nmodal true\nback false%.0s\n"
     "theme panel=0B0709 accent=B9535C text=EBE9E3 dim=78818B\nenter fade 900\n"
     "panel veil 0 0 1280 720 anchor=center look=flat\ntext title 0 -120 800 72 anchor=center align=center color=C9555F size=3 text=\"Öldün\"\n"
     "button load 0 -10 340 48 anchor=center text=\"Son kayıttan devam et\" action=load:last enable=SAVES\n"
     "button restart 0 50 340 48 anchor=center text=\"Baştan başla\" action=restart\nbutton quit 0 110 340 48 anchor=center text=\"Çıkış\" action=quit\n"},
    {"saves", ED_SCR_HEAD
     "panel root 0 0 560 480 anchor=center\ntext title 0 20 560 44 parent=root align=center text=\"Kaydet / Yükle\" size=2\n"
     "list slots 60 80 440 240 parent=root source=saves rows=6\nbutton save 60 340 210 44 parent=root text=\"Kaydet\" action=save:selected\nbutton load 290 340 210 44 parent=root text=\"Yükle\" action=load:selected\n"
     "button back 130 410 300 44 parent=root text=\"Geri\" action=back\n"},
    {"inventory", ED_SCR_HEAD
     "panel root 0 0 560 480 anchor=center\ntext title 0 20 560 44 parent=root align=center text=\"Envanter\" size=2\n"
     "list items 60 80 440 270 parent=root source=inventory rows=7 action=open:@ui.item\ntext note 60 356 440 32 parent=root align=center text=\"{KIT.note}\"\n"
     "button combine 60 410 210 44 parent=root text=\"Birleştir\" action=combine:selected\nbutton back 290 410 210 44 parent=root text=\"Geri\" action=back\n"},
    {"item", ED_SCR_HEAD
     "panel root 0 0 560 440 anchor=center\nimage picture 0 24 560 128 parent=root image=@SELECTED\ntext name 0 164 560 44 parent=root align=center text=\"{SELECTED.name}\" size=2\n"
     "text description 40 220 480 80 parent=root align=center text=\"{SELECTED.description}\"\ntext count 0 310 560 32 parent=root align=center text=\"Adet: {SELECTED.count}\"\n"
     "button read 60 370 210 44 parent=root text=\"Oku\" action=read:selected\nbutton back 290 370 210 44 parent=root text=\"Geri\" action=back\n"},
    {"quests", ED_SCR_HEAD
     "panel root 0 0 600 560 anchor=center\ntext title 0 20 600 44 parent=root align=center text=\"Görevler\" size=2\n"
     "list log 50 80 500 220 parent=root source=quests rows=6\ntext quest 50 316 500 36 parent=root text=\"{QUEST.title}\"\ntext status 50 350 500 32 parent=root text=\"Durum: {QUEST.status}  {QUEST.step}\"\n"
     "text goal 50 388 500 90 parent=root text=\"{QUEST.goal}\" wrap=true color=BFA77A\n"
     "button notes 50 490 240 44 parent=root text=\"Defter\" action=open:@ui.journal\nbutton back 310 490 240 44 parent=root text=\"Geri\" action=back\n"},
    {"journal", ED_SCR_HEAD // karakterin notlari (JournalAdd, ayar journal): solda liste, sagda secili not
     "panel root 0 0 880 520 anchor=center\ntext title 0 20 880 44 parent=root align=center text=\"Defter\" size=2\n"
     "list notes 40 84 320 340 parent=root source=notes rows=9 row=\"{ROW.count}. {ROW.name}\" empty=\"Henüz not yok.\"\n"
     "text now 390 84 450 60 parent=root text=\"{JOURNAL}\" wrap=true color=BFA77A\ntext note 390 160 450 264 parent=root text=\"{NOTE.text}\" wrap=true\n"
     "button back 290 444 300 44 parent=root text=\"Geri\" action=back\n"},
    {"map",
     ED_SCR_HEAD "panel root 0 0 760 560 anchor=center\ntext title 0 16 760 44 parent=root align=center text=\"Harita\" size=2\n"
                 "map rooms 30 70 700 400 parent=root\nbutton back 230 490 300 44 parent=root text=\"Geri (M)\" action=back\n"},
};
enum { ED_READY_SCREENS = sizeof(ed_ready_screens) / sizeof(ed_ready_screens[0]) };
// Tek tek eklenen sablonlar (hepsini ekle bunlari almaz): izgara canta ve jenerik.
static const struct {
    const char* name;
    const char* body;
} ed_extra_screens[] = {
    {"bag", ED_SCR_HEAD // sekmeli izgara: esyalar, anahtarlar, belgeler; sagda secili esya
     "panel root 0 0 980 560 anchor=center\ntext title 40 18 400 44 parent=root text=\"Çanta\" size=2\n"
     "list items 40 124 540 350 parent=root source=inventory cols=6 rows=4 page=1\n"
     "list tools 40 124 540 350 parent=root source=inventory filter=key cols=6 rows=4 page=2\n"
     "list papers 40 124 540 350 parent=root source=inventory filter=document cols=6 rows=4 page=3\n"
     "image picture 620 76 320 170 parent=root image=@SELECTED\ntext name 620 256 320 40 parent=root align=center text=\"{SELECTED.name}\" show=SELECTED\n"
     "text description 620 300 320 130 parent=root align=center wrap=true text=\"{SELECTED.description}\" show=SELECTED\n"
     "text note 40 484 540 28 parent=root text=\"{KIT.note}\"\n"
     "button read 620 440 154 40 parent=root text=\"Oku\" action=read:selected show=SELECTED\nbutton combine 786 440 154 40 parent=root text=\"Birleştir\" action=combine:selected show=SELECTED\n"
     "button back 700 496 160 40 parent=root text=\"Geri\" action=back\n"
     "button tab_items 40 76 172 38 parent=root text=\"Hepsi\" action=page:1\nbutton tab_tools 224 76 172 38 parent=root text=\"Anahtarlar\" action=page:2\nbutton tab_papers 408 76 172 38 parent=root text=\"Belgeler\" action=page:3\n"},
    {"awards", ED_SCR_HEAD // basarimlar (Eksikler 19): kazanilanin resmi gorunur
     "panel root 0 0 720 560 anchor=center\ntext title 0 20 720 44 parent=root align=center text=\"Başarımlar\" size=2\n"
     "text count 0 66 720 28 parent=root align=center color=BFA77A text=\"{AWARDS} / {AWARDS.max}\"\n"
     "list all 50 104 620 370 parent=root source=awards rows=7 row=\"{ROW.name}|{ROW.status}\" look=picture empty=\"Henüz başarım yok.\"\n"
     "button back 210 490 300 44 parent=root text=\"Geri\" action=back\n"},
    {"credits", ED_SCR_HEAD
     "enter fade 800\npanel veil 0 0 1280 720 anchor=center look=flat fill=0B0D10\n"
     "roll lines 0 0 800 640 anchor=center align=center speed=45 action=back text=\"* Oyun\\nOyunun adı\\n\\n* Yazan\\nAdın\\n\\n* Çizen\\nAdın\\n\\n* Müzik\\nAdın\\n\\nOynadığın için teşekkürler\"\n"},
};
enum { ED_EXTRA_SCREENS = sizeof(ed_extra_screens) / sizeof(ed_extra_screens[0]) };
// Ana menunun basligi projenin adiyla gelir (klasor adi); cok uzunsa "Ana Menü" kalir.
static void EdReadyTitle(char* body, size_t cap) {
    wchar_t root[1024];
    char name[128] = "", out[4096];
    wcscpy_s(root, 1024, mag_editor_root);
    wchar_t* up = wcsrchr(root, L'\\');
    if (!up) return;
    *up = 0;
    const wchar_t* folder = wcsrchr(root, L'\\');
    static const char mark[] = "text=\"Ana Menü\"";
    char* at = strstr(body, mark);
    if (!at || !folder || !WideCharToMultiByte(CP_UTF8, 0, folder + 1, -1, name, sizeof(name), NULL, NULL) || !name[0] || strlen(name) > 28) return;
    if (snprintf(out, sizeof(out), "%.*stext=\"%s\"%s", (int)(at - body), body, name, at + sizeof(mark) - 1) >= (int)cap) return;
    strcpy_s(body, cap, out);
    // Uzun ad panelin iki yanina tasabilir: baslik kutusu genisler (yazi kucultulmez, dugmelerin yeri degismez).
    static const char narrow[] = "text title 0 24 480 48", wide[] = "text title -200 24 880 48";
    char* box = strstr(body, narrow);
    if (box && strlen(name) > 18 && snprintf(out, sizeof(out), "%.*s%s%s", (int)(box - body), body, wide, box + sizeof(narrow) - 1) < (int)cap)
        strcpy_s(body, cap, out);
}
static int EdReadyScreens(void) {
    int made = 0;
    for (int i = 0; i < ED_READY_SCREENS; ++i) {
        char ref[80];
        snprintf(ref, sizeof(ref), "@ui.%s", ed_ready_screens[i].name);
        if (EdFindAsset(ref) >= 0) continue;
        char body[4096], id[64], file[96];
        snprintf(body, sizeof(body), ed_ready_screens[i].body, strcmp(ed_ready_screens[i].name, "main_menu") ? "true" : "false");
        EdReadyTitle(body, sizeof(body));
        snprintf(id, sizeof(id), "ui.%s", ed_ready_screens[i].name);
        snprintf(file, sizeof(file), "screens/%s.mag", ed_ready_screens[i].name);
        if (EdRegisterContent(MAG_CONTENT_UI, id, file, body, NULL) < 0) return -1;
        ++made;
    }
    if (!EdSetSettingKey("menu", "@ui.main_menu") || !EdSetSettingKey("pause", "@ui.pause") || !EdSetSettingKey("map", "@ui.map") ||
        !EdSetSettingKey("death", "@ui.death"))
        return -1;
    return made;
}
// Onizleme (21.4): verilen cozunurlukte ve dilde/uzatmada tasan ogeler; out: "resume (en: 312 > 288 px), ..." donus: sayi.
static int EdScreenOverflowReport(const MagScreenDef* d, int width, int height, const char* language, int pseudo, char* out,
                                  size_t cap) {
    char keep[16];
    strcpy_s(keep, sizeof(keep), mag_language);
    int keep_pseudo = mag_screen_pseudo;
    strcpy_s(mag_language, sizeof(mag_language), language ? language : "");
    mag_screen_pseudo = pseudo;
    char names[32][32];
    int widths[32], boxes[32];
    int n = MagScreenOverflow(d, (f32)width, (f32)height, names, widths, boxes, 32);
    strcpy_s(mag_language, sizeof(mag_language), keep);
    mag_screen_pseudo = keep_pseudo;
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < n; ++i)
        if (!AseAppend(out, cap, &at, "%s%s (%d > %d px)", i ? ", " : "", names[i], widths[i], boxes[i])) break;
    return n;
}
