// Enum kimligi kodda; sunum tanimi veride. Adet ve oyun davranisi dosyadan gelmez.
const char* MagItemError(void) {
    return mag_item_error;
}
static bool MagItemFail(const char* file, int line, const char* reason) {
    sprintf_s(mag_item_error, sizeof(mag_item_error), "ITEM %.110s:%d / %.100s", file ? file : "(null)", line, reason);
    return false;
}
typedef struct {
    MagItem item;
    char icon[256];
    MagItemExtra extra;
} MagItemData;
static bool MagParseItem(char* text, const char* file, MagItemData* result) {
    *result = (MagItemData){0};
    result->item.image = -1;
    result->item.weapon = -1;
    bool header = false;
    unsigned seen = 0;
    int line = 0;
    char* cursor = text;
    while (*cursor) {
        char* row = cursor;
        ++line;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        while (*row == ' ' || *row == '\t' || *row == '\r') ++row;
        // Oyuncunun okudugu metinde # serbest ("Oda #3"); oteki satirlarda # aciklama baslatir.
        char* comment =
            !strncmp(row, "page ", 5) || !strncmp(row, "name ", 5) || !strncmp(row, "description ", 12) ? NULL : strchr(row, '#');
        if (comment) *comment = 0;
        char* end = row + strlen(row);
        while (end > row && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) *--end = 0;
        if (!*row) continue;
        char* value = row;
        while (*value && *value != ' ' && *value != '\t') ++value;
        if (!*value && strcmp(row, "page"))
            return MagItemFail(file, line, "expected field and value"); // bos page: yalniz resimli sayfa
        if (*value) *value++ = 0;
        while (*value == ' ' || *value == '\t') ++value;
        if (!header) {
            if (strcmp(row, "MAG_ITEM") || strcmp(value, "1")) return MagItemFail(file, line, "expected MAG_ITEM 1");
            header = true;
            continue;
        }
        // page METIN (en cok 12, tekrarlanir) ve page_image @image.x (son sayfanin resmi; once gelirse yalniz resimli sayfa):
        // belge okuyucu; combine @item.b @item.c (en cok 4): bu + b -> c (21.6a).
        if (!strcmp(row, "page")) {
            if (result->extra.pages == MAG_ITEM_PAGES || strlen(value) >= sizeof(result->extra.page[0]))
                return MagItemFail(file, line, "page: at most 12 pages of 799 bytes");
            strcpy_s(result->extra.page[result->extra.pages++], sizeof(result->extra.page[0]), value);
            continue;
        }
        if (!strcmp(row, "page_image")) {
            MagItemExtra* x = &result->extra;
            if (value[0] != '@' || strlen(value) >= sizeof(x->picture[0]) || MagContentOrdinal(value, MAG_CONTENT_IMAGE) < 0)
                return MagItemFail(file, line, "page_image @image.x (a project image) after its page line");
            if (!x->pages || x->picture[x->pages - 1][0]) { // yazisiz sayfa
                if (x->pages == MAG_ITEM_PAGES) return MagItemFail(file, line, "page: at most 12 pages of 799 bytes");
                x->page[x->pages++][0] = 0;
            }
            strcpy_s(x->picture[x->pages - 1], sizeof(x->picture[0]), value);
            continue;
        }
        if (!strcmp(row, "combine")) {
            char with[80] = "", made[80] = "";
            int n = sscanf_s(value, "%79s %79s", with, (unsigned)sizeof(with), made, (unsigned)sizeof(made));
            int a = n == 2 ? MagContentOrdinal(with, MAG_CONTENT_ITEM) : -1,
                b = n == 2 ? MagContentOrdinal(made, MAG_CONTENT_ITEM) : -1;
            if (a < 0 || b < 0 || a >= MAG_ITEM_LIMIT || b >= MAG_ITEM_LIMIT)
                return MagItemFail(file, line, "combine @item.other @item.result (items of this project)");
            if (result->extra.combos == 4) return MagItemFail(file, line, "at most 4 combine lines");
            result->extra.with[result->extra.combos] = a;
            result->extra.result[result->extra.combos] = b;
            ++result->extra.combos;
            continue;
        }
        unsigned bit;
        if (!strcmp(row, "name"))
            bit = 1;
        else if (!strcmp(row, "group"))
            bit = 2;
        else if (!strcmp(row, "icon"))
            bit = 4;
        else if (!strcmp(row, "description"))
            bit = 8;
        else if (!strcmp(row, "heal"))
            bit = 16;
        else if (!strcmp(row, "weapon"))
            bit = 32;
        else if (!strcmp(row, "keep"))
            bit = 64;
        else
            return MagItemFail(file, line, "unknown field");
        if (seen & bit) return MagItemFail(file, line, "duplicate field");
        seen |= bit;
        if (bit == 1) {
            if (!MagItemLabelSet(&result->item, &result->extra, value))
                return MagItemFail(file, line, "name: 1..63 bytes of text");
        } else if (bit == 2) {
            static const char* groups[] = {"general", "key", "consumable", "quest"};
            int i = 0;
            for (; i < 4; ++i)
                if (!strcmp(value, groups[i])) break;
            if (i == 4) return MagItemFail(file, line, "unknown group");
            result->item.group = (MagItemGroup)i;
        } else if (bit == 4) {
            if (!*value || strlen(value) >= sizeof(result->icon)) return MagItemFail(file, line, "invalid icon path");
            strcpy_s(result->icon, sizeof(result->icon), value);
        } else if (bit == 16) {
            // heal N: UseItem oyuncuyu iyilestirir (can sistemi acik olmali).
            char* stop = NULL;
            long n = strtol(value, &stop, 10);
            if (!*value || !stop || *stop || n < 1 || n > 1000000) return MagItemFail(file, line, "heal 1..1000000");
            result->item.heal = (int)n;
        } else if (bit == 32) {
            static const char* weapons[] = {"unarmed", "knife", "sword", "longsword", "spear"};
            int i = 0;
            for (; i < 5; ++i)
                if (!strcmp(value, weapons[i])) break;
            if (i == 5) return MagItemFail(file, line, "weapon unarmed|knife|sword|longsword|spear");
            result->item.weapon = i;
        } else if (bit == 64) {
            if (strcmp(value, "true") && strcmp(value, "false")) return MagItemFail(file, line, "keep true|false");
            result->item.keep = !strcmp(value, "true");
        } else if (!MagItemTextCopy(result->extra.about, MAG_ITEM_ABOUT, value, true))
            return MagItemFail(file, line, "description: at most 399 bytes of text");
    }
    return header && (seen & 1) ? true : MagItemFail(file, line, "missing header or name");
}
bool ItemData(int type, const char* file) {
    file = MagContentPath(file, MAG_CONTENT_ITEM);
    mag_item_error[0] = 0;
    if (type < 0 || type >= MAG_ITEM_LIMIT)
        return MagItemFail(file, 0, "item id outside capacity (capacity items N in project.mag)");
    static char text[32768];
    static MagItemData data;
    if (!MagReadDataText(file, text, sizeof(text))) return MagItemFail(file, 0, "cannot read data file");
    if (!MagParseItem(text, file, &data)) return false;
    if (data.icon[0]) {
        data.item.image = MagLoadImage(data.icon);
        if (data.item.image < 0) return MagItemFail(file, 0, MagSpriteError());
    }
    // I/O ve dogrulama tamamlandi. Sahip olunan adet oldugu gibi korunur.
    data.item.defined = true; // Adet ayri dizide; tanim yukleme ona dokunmaz.
    if (!mag_items[type].defined) ++mag_item_count;
    mag_items[type] = data.item;
    mag_item_extra[type] = data.extra;
    return true;
}
