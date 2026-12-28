// Enum kimlikli esyalar; gorsel ad kimlikten bagimsizdir.
#include <stdio.h>
// MAG_ITEM_LIMIT: capacity.h (project.mag 'capacity items N', 22.2b)
#define MAG_ITEM_MAX 999
typedef struct {
    bool defined;
    char name[25]; // kayit ve denetim icin kisa ad; oyuncunun gordugu ad MagItemExtra.label
    int image;
    MagItemGroup group;
    char reserved_description[4]
                             [25]; // eskiden aciklama satirlari; kayit duzeni degismesin diye duruyor (metin: MagItemExtra.about)
    int heal, weapon;
    bool keep;
} MagItem;
static char mag_item_error[256];
static MagItem mag_items_fixed[MAG_ITEM_DEFAULT];
static MagItem* mag_items = mag_items_fixed; // kapasite (22.2b)
// Belge sayfalari ve birlestirme tarifleri (21.6a): veriden gelir, durum degildir (ItemData her yuklemede yazar).
// Ad ve aciklama da buradadir: her harf ve noktalama serbest, oldugu gibi gorunur; cizerken yere gore satirlara bolunur.
enum { MAG_ITEM_PAGES = 12, MAG_ITEM_PAGE = 800, MAG_ITEM_LABEL = 64, MAG_ITEM_ABOUT = 400 };
typedef struct {
    char label[MAG_ITEM_LABEL], about[MAG_ITEM_ABOUT];
    int pages, combos, with[4], result[4];
    char page[MAG_ITEM_PAGES][MAG_ITEM_PAGE];
    char picture[MAG_ITEM_PAGES][64]; // sayfanin resmi (page_image; Eksikler 7): yazinin ustunde, kalan yere sigar
} MagItemExtra;
static MagItemExtra mag_item_extra_fixed[MAG_ITEM_DEFAULT];
static MagItemExtra* mag_item_extra = mag_item_extra_fixed;
static int mag_item_amounts_fixed[MAG_ITEM_DEFAULT];
static int* mag_item_amounts = mag_item_amounts_fixed; // Tanimdan ayri oynanis durumu.
static int mag_item_count, mag_inventory_page, mag_inventory_selected;
static bool mag_inventory_visible;
static void MagResetInventory(void) {
    mag_item_error[0] = 0;
    memset(mag_items, 0, (size_t)MAG_ITEM_LIMIT * sizeof(*mag_items));
    mag_item_count = 0;
    memset(mag_item_amounts, 0, (size_t)MAG_ITEM_LIMIT * sizeof(*mag_item_amounts));
    mag_inventory_page = 0;
    mag_inventory_selected = -1;
    mag_inventory_visible = false;
}
static bool MagValidItem(int item) {
    return item >= 0 && item < MAG_ITEM_LIMIT && mag_items[item].defined;
}
int Item(int type) {
    if (type < 0 || type >= MAG_ITEM_LIMIT) return -1;
    if (!mag_items[type].defined) {
        mag_items[type].defined = true;
        mag_items[type].image = -1;
        mag_items[type].weapon = -1;
        (void)snprintf(mag_items[type].name, 25, "Eşya %d", type);
        memset(&mag_item_extra[type], 0, sizeof(mag_item_extra[type]));
        strcpy_s(mag_item_extra[type].label, MAG_ITEM_LABEL, mag_items[type].name);
        ++mag_item_count;
    }
    return type;
}
// Oyuncuya gorunen metin: gecerli UTF-8, denetim karakteri yok, sinira sigar. lines: \n ve satir sonu yeni satirdir.
static bool MagItemTextCopy(char* target, size_t cap, const char* text, bool lines) {
    if (!text) return false;
    char out[MAG_ITEM_ABOUT];
    size_t n = 0;
    const size_t size = strlen(text);
    for (size_t at = 0, used; at < size; at += used) {
        const u32 c = MagUTF8(text + at, size - at, &used);
        const bool escaped = lines && text[at] == '\\' && text[at + 1] == 'n';
        if (!used || c == 0xFFFD || (c < 32 && !(lines && c == '\n')) || c == 127) return false;
        if (escaped) used = 2;
        if (n + (escaped ? 1 : used) >= cap) return false;
        if (escaped)
            out[n++] = '\n';
        else
            memcpy(out + n, text + at, used), n += used;
    }
    memcpy(target, out, n);
    target[n] = 0;
    return true;
}
static bool MagItemLabelSet(MagItem* item, MagItemExtra* extra, const char* name) {
    if (!name || !name[strspn(name, " ")] || !MagItemTextCopy(extra->label, MAG_ITEM_LABEL, name, false)) return false;
    MagUTF8Copy(item->name, sizeof(item->name), extra->label);
    return true;
}
bool ItemName(int item, const char* name) {
    return MagValidItem(item) && MagItemLabelSet(&mag_items[item], &mag_item_extra[item], name);
}
bool ItemDescription(int item, const char* text) {
    return MagValidItem(item) && MagItemTextCopy(mag_item_extra[item].about, MAG_ITEM_ABOUT, text, true);
}
bool ItemIcon(int item, const char* file) {
    if (!MagValidItem(item)) return false;
    int image = MagLoadImage(file);
    if (image < 0) return false;
    mag_items[item].image = image;
    return true;
}
bool ItemGroup(int item, MagItemGroup group) {
    if (!MagValidItem(item) || group < ITEM_GENERAL || group > ITEM_QUEST) return false;
    mag_items[item].group = group;
    return true;
}
int ItemCount(int item) {
    return MagValidItem(item) ? mag_item_amounts[item] : 0;
}
bool MagHasItem(int item) {
    return ItemCount(item) > 0;
}
bool MagTakeItem(int item) {
    if (!MagValidItem(item) || mag_item_amounts[item] == MAG_ITEM_MAX) return false;
    MagNarrativeObserve(MN_ITEM, item, mag_item_amounts[item], mag_item_amounts[item] + 1);
    ++mag_item_amounts[item];
    return true;
}
bool MagUseItem(int item) {
    if (!MagHasItem(item)) return false;
    MagNarrativeObserve(MN_ITEM, item, mag_item_amounts[item], mag_item_amounts[item] - 1);
    --mag_item_amounts[item];
    return true;
}
void MagInventory(void) {
    mag_inventory_visible = true;
}
static bool MagUIHit(f32 x, f32 y, f32 w, f32 h) {
    return MagMouseInside() && MouseX() >= x && MouseX() < x + w && MouseY() >= y && MouseY() < y + h;
}
static bool MagUIClick(f32 x, f32 y, f32 w, f32 h) {
    return MagUIConsumeClick(x, y, w, h);
}
// Esya adi/aciklamasi etkin dilde (item.x/name, item.x/description); ceviri yoksa dosyadaki metin.
static const char* MagItemText(int item, bool description) {
    const char* own = description                     ? mag_item_extra[item].about
                      : mag_item_extra[item].label[0] ? mag_item_extra[item].label
                                                      : mag_items[item].name;
    int k = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ITEM) {
            if (k == item) {
                char id[96];
                sprintf_s(id, sizeof(id), "%s/%s", mag_project.entries[i].id, description ? "description" : "name");
                return MagTr(id, own);
            }
            ++k;
        }
    return own;
}
static MagMessage MagGroupMessage(MagItemGroup group) {
    static const MagMessage names[] = {MSG_GROUP_GENERAL, MSG_GROUP_KEY, MSG_GROUP_CONSUMABLE, MSG_GROUP_QUEST};
    return names[group];
}
static void MagPictureFit(int id, f32 x, f32 y, f32 size) { // gorsel kareye sigdirilir; yoksa bos kutu
    const MagImage* image = MagImageAt(id);
    if (image) {
        f32 scale = fminf(size / image->width, size / image->height);
        scale = fminf(scale, 64);
        MagDrawImageScaled(id, 0, 0, image->width, image->height, x + (size - image->width * scale) * 0.5f,
                           y + (size - image->height * scale) * 0.5f, scale, scale);
    } else {
        Rect(x + size * 0.25f, y + size * 0.25f, size * 0.5f, size * 0.5f, 0x39434D);
        Text(x + size * 0.5f - 6, y + size * 0.5f - 7, mag_ui_accent, "-");
    }
}
static void MagItemPicture(int item, f32 x, f32 y, f32 size) {
    MagPictureFit(mag_items[item].image, x, y, size);
}
// Pencerenin yeri (window_inventory) ve icindeki izgara: cizim ve tiklama ayni olculerden. Varsayilan 1000x460; ekrana
// sigmiyorsa kuculur. Gizlenemez (acikken dunya durur).
typedef struct {
    f32 x, y, w, h, slot_w, slot_h, divide;
} MagInvLayout;
static MagInvLayout MagInvPlace(void) {
    f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    MagInvLayout l = {0};
    l.w = fminf(1000, W - 16), l.h = fminf(460, H - 16);
    l.x = fmaxf(8, (W - l.w) * 0.5f), l.y = fmaxf(112, (H - l.h) * 0.5f);
    if (l.y + l.h > H - 8) l.y = fmaxf(8, H - 8 - l.h);
    (void)MagWindowRect(MAG_WIN_INVENTORY, &l.x, &l.y, &l.w, &l.h);
    l.w = fmaxf(l.w, 600), l.h = fmaxf(l.h, 300);
    l.slot_w = floorf((l.w - 416) / 4), l.slot_h = floorf((l.h - 196) / 2);
    l.divide = l.x + 24 + 4 * l.slot_w + 62;
    return l;
}
static MagUiHit MagInvSlot(const MagInvLayout* l, int slot) { // yuvanin kutusu
    MagUiHit r = {l->x + 24 + (f32)(slot % 4) * (l->slot_w + 12), l->y + 102 + (f32)(slot / 4) * (l->slot_h + 14), l->slot_w,
                  l->slot_h};
    return r;
}
// Pencerenin icerigi: oyunda cantadan, editorun UI rolunde ornek esyalardan doldurulur.
typedef struct {
    int count, selected, hover, page, pages; // count: gorunen yuva; selected / hover yuva sirasi (-1 yok)
    struct {
        const char* name;
        int image, amount;
    } slot[8];
    int group; // MagItemGroup
    const char *name, *text; // secili esya (name NULL: yok) ve aciklamasi
    int image, amount;
} MagInvView;
enum { MAG_WRAP_ROW = 256 };
static int MagWrapText(int font, const char* p, f32 max_w, char rows[][MAG_WRAP_ROW], int cap); // play_kit.c
int TextMeasure(int font, const char* text);
// Metni genislige bolup en cok 'most' satir cizer; sigmayan son satir "..." ile biter. Donus: satir sayisi.
static int MagDrawWrapped(f32 x, f32 y, f32 w, int most, f32 line, u32 color, const char* text) {
    static char rows[17][MAG_WRAP_ROW];
    const int font = MagFontCurrent();
    if (most < 1 || !text) return 0;
    if (most > 16) most = 16;
    int n = MagWrapText(font, text, w, rows, most + 1);
    if (n > most) {
        char* last = rows[(n = most) - 1];
        size_t k = strlen(last);
        if (k > MAG_WRAP_ROW - 4) k = MAG_WRAP_ROW - 4;
        for (;;) {
            while (k && (((unsigned char)last[k] & 0xC0) == 0x80 || last[k - 1] == ' ')) --k;
            strcpy_s(last + k, MAG_WRAP_ROW - k, "...");
            if (!k || (f32)TextMeasure(font, last) <= w) break;
            --k;
        }
    }
    for (int i = 0; i < n; ++i) Text(x, y + (f32)i * line, color, rows[i]);
    return n;
}
static void MagDrawInventoryView(const MagInvLayout* l, const MagInvView* v) {
    const f32 step = (f32)MagFontLine(MagFontCurrent()) + 4; // satir araligi
    const int id = MAG_WIN_INVENTORY;
    const f32 x = l->x, y = l->y;
    const u32 accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent), ink = MagWindowInk(id, 0xEBE9E3),
              dim = MagWindowPart(id, MAG_INK_DIM, 0xADB5BC), line = MagWindowPart(id, MAG_INK_BORDER, 0x47505A),
              slot_bg = MagWindowPart(id, MAG_INK_SLOT, 0x171E25), names = mag_windows[id].text ? ink : 0xD9E2EF,
              chosen = MagWindowPart(id, MAG_INK_SELECT, accent);
    MagWindowFrame(id, x, y, l->w, l->h, 0x20272F);
    MagUiHitAdd(2, id, -1, -1, x, y, l->w, l->h);
    MagWindowText(id, MSG_INV_TITLE, x + 24, y + 24, ink, MagText(MSG_INV_TITLE));
    MagWindowText(id, MSG_INV_HINT, x + 24, y + 52, dim, MagText(MSG_INV_HINT));
    Rect(x + 24, y + 82, l->w - 48, 1, line);
    for (int slot = 0; slot < 8; ++slot) {
        MagUiHit s = MagInvSlot(l, slot);
        Rect(s.x, s.y, s.w, s.h, slot < v->count && slot == v->selected ? chosen : slot == v->hover ? 0x697681 : 0x39434D);
        Rect(s.x + 1, s.y + 1, s.w - 2, s.h - 2, slot_bg);
        if (slot >= v->count) continue;
        char number[16];
        f32 picture = fminf(72, s.h - 60);
        MagPictureFit(v->slot[slot].image, s.x + (s.w - picture) * 0.5f, s.y + 8, picture);
        MagDrawWrapped(s.x + 10, s.y + s.h - 2 - 2 * step, s.w - 16, 2, step, names, v->slot[slot].name);
        (void)snprintf(number, sizeof(number), "%d", v->slot[slot].amount);
        Rect(s.x + s.w - 50, s.y + 4, 46, 20, mag_windows[id].color ? mag_windows[id].color : 0x20272F);
        Text(s.x + s.w - 46, s.y + 7, accent, number);
    }
    const f32 d = l->divide, dx = d + 20, dw = x + l->w - 24 - dx;
    Rect(d, y + 102, 1, l->h - 180, line);
    if (v->name) {
        char amount[MAG_TEXT_CUSTOM_BYTES + 16];
        MagPictureFit(v->image, d + (dw + 18 - 96) * 0.5f, y + 108, 96);
        f32 ty = y + 212;
        ty += (f32)MagDrawWrapped(dx, ty, dw, 2, step, ink, v->name) * step + 8;
        const MagMessage group = MagGroupMessage((MagItemGroup)v->group);
        MagWindowText(id, group, dx, ty, accent, MagText(group));
        (void)snprintf(amount, sizeof(amount), MagText(MSG_INV_AMOUNT), v->amount);
        MagWindowText(id, MSG_INV_AMOUNT, dx + fmaxf(0, dw - (f32)TextWidth(amount)), ty, dim, amount); // turun saginda
        ty += step + 12;
        MagDrawWrapped(dx, ty, dw, (int)((y + l->h - 54 - ty) / step), step, names, v->text);
    } else
        MagWindowText(id, MSG_INV_EMPTY, dx, y + 262, dim, MagText(MSG_INV_EMPTY));
    const f32 foot = y + l->h - 46, grid = 4 * l->slot_w + 36;
    MagWindowText(id, MSG_INV_BACK, x + 32, foot, accent, MagText(MSG_INV_BACK));
    MagWindowText(id, MSG_INV_NEXT, x + 24 + grid - 110, foot, accent, MagText(MSG_INV_NEXT));
    char page[MAG_TEXT_CUSTOM_BYTES + 32];
    (void)snprintf(page, sizeof(page), MagText(MSG_INV_PAGE), v->page + 1, v->pages);
    MagWindowText(id, MSG_INV_PAGE, x + 24 + grid * 0.5f - 42, foot, dim, page);
    MagWindowText(id, MSG_INV_CLOSE, dx, foot, dim, MagText(MSG_INV_CLOSE));
}
static void MagTickInventory(void) {
    if (!mag_inventory_visible || Talking()) return;
    int owned[MAG_ITEM_MAX_KINDS], count = 0;
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
        if (MagHasItem(i)) owned[count++] = i;
    int pages = count ? (count + 7) / 8 : 1;
    if (mag_inventory_page >= pages) mag_inventory_page = pages - 1;
    if (!MagHasItem(mag_inventory_selected)) mag_inventory_selected = count ? owned[mag_inventory_page * 8] : -1;
    const MagInvLayout l = MagInvPlace();
    const f32 foot = l.y + l.h - 52;
    int old_page = mag_inventory_page;
    if (MagUIClick(l.x + 24, foot, 100, 28) && mag_inventory_page > 0) --mag_inventory_page;
    if (MagUIClick(l.x + 24 + 4 * l.slot_w + 36 - 118, foot, 100, 28) && mag_inventory_page + 1 < pages) ++mag_inventory_page;
    if (old_page != mag_inventory_page) mag_inventory_selected = owned[mag_inventory_page * 8];
    for (int slot = 0; slot < 8; ++slot) {
        int index = mag_inventory_page * 8 + slot;
        const MagUiHit s = MagInvSlot(&l, slot);
        if (index < count && MagUIClick(s.x, s.y, s.w, s.h)) mag_inventory_selected = owned[index];
    }
}
static void MagDrawInventory(void) {
    if (!mag_inventory_visible || Talking()) return;
    int owned[MAG_ITEM_MAX_KINDS], count = 0;
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
        if (MagHasItem(i)) owned[count++] = i;
    const MagInvLayout l = MagInvPlace();
    MagInvView v = {.selected = -1, .hover = -1, .page = mag_inventory_page, .pages = count ? (count + 7) / 8 : 1};
    for (int slot = 0; slot < 8; ++slot) {
        const MagUiHit s = MagInvSlot(&l, slot);
        const int index = mag_inventory_page * 8 + slot;
        if (MagUIHit(s.x, s.y, s.w, s.h)) v.hover = slot;
        if (index >= count) continue;
        const int item = owned[index];
        if (item == mag_inventory_selected) v.selected = slot;
        v.slot[v.count].name = MagItemText(item, false);
        v.slot[v.count].image = mag_items[item].image;
        v.slot[v.count++].amount = ItemCount(item);
    }
    if (mag_inventory_selected >= 0) {
        const int item = mag_inventory_selected;
        v.name = MagItemText(item, false), v.group = mag_items[item].group, v.text = MagItemText(item, true);
        v.image = mag_items[item].image, v.amount = ItemCount(item);
    }
    MagDrawInventoryView(&l, &v);
}
