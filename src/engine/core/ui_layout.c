// Immediate declarations, retained render data: drawing never handles input.
#define MAG_WIDGET_LIMIT 64
typedef struct {
    int anchor, w, h;
} MagPanel;
typedef struct {
    int kind, id, panel, y, h, value, enabled;
    char text[257];
} MagWidget;
typedef struct {
    MagPanel panels[8];
    MagWidget items[MAG_WIDGET_LIMIT];
    int panels_count, count, current, cursor, enabled, focus, previous[64], previous_count;
    int scale, preview_w, preview_h, modal, bindings[32];
    char error[128];
} MagWidgets;
static MagWidgets mag_widgets;
static bool MagWidgetFail(const char* message) {
    strcpy_s(mag_widgets.error, 128, message);
    return false;
}
const char* MagUIError(void) {
    return mag_widgets.error;
}
static void MagDefaultKeys(void) { // varsayilan tuslar (ekran eylemi keys:reset de)
    for (int i = 0; i < 32; ++i) mag_widgets.bindings[i] = -1;
    const int defaults[] = {KEY_A, KEY_D, KEY_W, KEY_S, KEY_SHIFT, KEY_E, KEY_MOUSE_LEFT, KEY_SPACE, KEY_P};
    for (int i = 0; i < 9; ++i) mag_widgets.bindings[i] = defaults[i];
}
static void MagResetWidgets(void) {
    memset(&mag_widgets, 0, sizeof(mag_widgets));
    mag_widgets.current = -1;
    mag_widgets.focus = -1;
    mag_widgets.scale = 100;
    mag_widgets.enabled = 1;
    MagDefaultKeys();
}
// Eylem eslemesi. Eylemler INPUT_LEFT'ten baslar; dizide sira = eylem - INPUT_LEFT.
static int MagActionSlot(int action) {
    int slot = action - INPUT_LEFT;
    return slot >= 0 && slot < 32 ? slot : -1;
}
bool Bind(int action, int key) {
    int slot = MagActionSlot(action);
    if (slot < 0 || key < 0 || key >= KEY_COUNT) return false;
    if (action == INPUT_ATTACK || action == INPUT_DODGE) {
        int other = action == INPUT_ATTACK ? INPUT_DODGE : INPUT_ATTACK;
        if (key == KEY_ESCAPE || key == BoundKey(other)) return false;
    }
    mag_widgets.bindings[slot] = key;
    return true;
}
int BoundKey(int action) {
    int slot = MagActionSlot(action);
    if (slot >= MAG_ABILITY_SLOT && mag_widgets.bindings[slot] < 0 && slot - MAG_ABILITY_SLOT < mag_project.ability_count)
        return mag_project.abilities[slot - MAG_ABILITY_SLOT].key; // yetenegin varsayilan tusu (Eksikler 6)
    return slot >= 0 ? mag_widgets.bindings[slot] : -1;
}
bool UIHasFocus(void) {
    return mag_widgets.modal != 0 || MagScreenModal() || MagScreenAte() || MagKitReading() || MagFlowOpen();
} // modal ekran (21.3) oyun girdisini alir
static bool MagActionKey(int action, int* key) {
    *key = BoundKey(action);
    return !UIHasFocus() && *key >= 0 && (*key != KEY_MOUSE_LEFT || MagCombatMouseAvailable());
}
bool MagActionDown(int action) {
    int key;
    return MagActionKey(action, &key) && MagKeyDown((MagKey)key);
}
bool MagActionPressed(int action) {
    int key;
    return MagActionKey(action, &key) && MagKeyPressed((MagKey)key);
}
bool MagActionReleased(int action) {
    int key;
    return MagActionKey(action, &key) && MagKeyReleased((MagKey)key);
}
void UIModal(bool enabled) {
    mag_widgets.modal = enabled ? 1 : 0;
}
void UIEnabled(bool enabled) {
    mag_widgets.enabled = enabled ? 1 : 0;
}
bool UIScale(int percent) {
    if (percent < 75 || percent > 200) return false;
    mag_widgets.scale = percent;
    return true;
}
int UIScaleLevel(void) {
    return mag_widgets.scale;
}
bool UIPreview(int width, int height) {
    if ((width || height) && (width < 640 || width > 3840 || height < 360 || height > 2160)) return false;
    mag_widgets.preview_w = width;
    mag_widgets.preview_h = height;
    return true;
}
static void MagWidgetGeometry(int panel, f32* x, f32* y, f32* scale) {
    const MagPanel* p = &mag_widgets.panels[panel];
    f32 vw = mag_widgets.preview_w ? (f32)mag_widgets.preview_w : (f32)mag_view_w;
    f32 vh = mag_widgets.preview_h ? (f32)mag_widgets.preview_h : (f32)mag_view_h;
    f32 fit = fminf((f32)mag_view_w / vw, (f32)mag_view_h / vh);
    *scale = fit * (f32)mag_widgets.scale / 100.0f;
    f32 left = ((f32)mag_view_w - vw * fit) * 0.5f, top = ((f32)mag_view_h - vh * fit) * 0.5f;
    *scale = fminf(*scale, fminf((vw - 32) * fit / p->w, (vh - 32) * fit / p->h));
    f32 w = p->w * (*scale), h = p->h * (*scale), margin = 16 * fit;
    *x = left + margin;
    *y = top + margin;
    if (p->anchor == UI_TOP_RIGHT || p->anchor == UI_BOTTOM_RIGHT) *x = left + vw * fit - w - margin;
    if (p->anchor == UI_BOTTOM_LEFT || p->anchor == UI_BOTTOM_RIGHT) *y = top + vh * fit - h - margin;
    if (p->anchor == UI_CENTER) {
        *x = left + (vw * fit - w) * 0.5f;
        *y = top + (vh * fit - h) * 0.5f;
    }
}
static void MagBeginWidgets(void) {
    if (MagKeyPressed(KEY_TAB) && mag_widgets.previous_count) {
        int i = 0;
        for (; i < mag_widgets.previous_count && mag_widgets.previous[i] != mag_widgets.focus; ++i) {}
        int direction = MagKeyDown(KEY_SHIFT) ? -1 : 1;
        if (i == mag_widgets.previous_count) i = direction > 0 ? -1 : 0;
        mag_widgets.focus = mag_widgets.previous[(i + direction + mag_widgets.previous_count) % mag_widgets.previous_count];
    }
    mag_widgets.count = mag_widgets.panels_count = 0;
    mag_widgets.current = -1;
    mag_widgets.enabled = 1;
    mag_widgets.error[0] = 0;
}
static void MagEndWidgets(void) {
    mag_widgets.previous_count = 0;
    bool found = false;
    for (int i = 0; i < mag_widgets.count; ++i) {
        MagWidget* w = &mag_widgets.items[i];
        if (w->kind && w->enabled) {
            mag_widgets.previous[mag_widgets.previous_count++] = w->id;
            if (w->id == mag_widgets.focus) found = true;
        }
    }
    if (!found) mag_widgets.focus = mag_widgets.previous_count ? mag_widgets.previous[0] : -1;
}
bool UIPanel(int anchor, int width, int height) {
    if (anchor < 0 || anchor > UI_BOTTOM_RIGHT || width < 120 || width > 1600 || height < 60 || height > 1600 ||
        mag_widgets.panels_count == 8)
        return MagWidgetFail("Panel: anchor, width 120..1600, height 60..1600; max 8");
    int i = mag_widgets.panels_count++;
    mag_widgets.panels[i] = (MagPanel){anchor, width, height};
    mag_widgets.current = i;
    mag_widgets.cursor = 20;
    return true;
}
void UIEnd(void) {
    mag_widgets.current = -1;
}
// One bounded line; prefer a space break, split only words longer than a row.
static size_t MagWidgetLine(const char* text, size_t limit, int columns, char* out) {
    size_t at = 0, last_space = 0, end = 0, used = 0;
    int col = 0;
    while (at < limit && text[at] && col < columns) {
        size_t n;
        u32 c = MagUTF8(text + at, limit - at, &n);
        if (!n) break;
        if (c == '\n') {
            end = at;
            used = at + n;
            goto done;
        }
        if (c == ' ') last_space = at + 1;
        at += n;
        ++col;
    }
    end = used = at;
    if (at < limit && text[at] && text[at] != '\n' && text[at] != ' ' && last_space) {
        end = last_space - 1;
        used = last_space;
    } else if (at < limit && text[at] == '\n')
        ++used;
    while (used < limit && text[used] == ' ') ++used;
done:
    if (out) {
        memcpy(out, text, end);
        out[end] = 0;
    }
    return used;
}
static int MagWidgetLines(const char* text, int columns) {
    size_t at = 0;
    int lines = 0;
    if (!text) return 1;
    while (at < 256 && text[at]) {
        size_t n = MagWidgetLine(text + at, 256 - at, columns, NULL);
        if (!n) break;
        at += n;
        ++lines;
    }
    return lines ? lines : 1;
}
static MagWidget* MagWidgetAdd(int kind, int id, const char* text, int value) {
    if (mag_widgets.current < 0 || mag_widgets.count == 64 || !text) {
        MagWidgetFail("Widget requires panel and text; max 64");
        return NULL;
    }
    if (kind) {
        if (id < 0 || id > 1023) {
            MagWidgetFail("Widget ID must be 0..1023");
            return NULL;
        }
        for (int i = 0; i < mag_widgets.count; ++i)
            if (mag_widgets.items[i].kind && mag_widgets.items[i].id == id) {
                MagWidgetFail("Duplicate widget ID");
                return NULL;
            }
    }
    MagPanel* p = &mag_widgets.panels[mag_widgets.current];
    char copy[257];
    MagUTF8Copy(copy, sizeof(copy), text);
    int lines = MagWidgetLines(copy, (p->w - 40) / 12), height = kind ? 40 : lines * 22;
    if (kind && lines > 1) {
        MagWidgetFail("Control label too long; use UIMessage for wrapping");
        return NULL;
    }
    if (mag_widgets.cursor + height > p->h - 12) {
        MagWidgetFail("Panel overflow; increase height or shorten content");
        return NULL;
    }
    MagWidget* w = &mag_widgets.items[mag_widgets.count++];
    memset(w, 0, sizeof(*w));
    w->kind = kind;
    w->id = id;
    w->panel = mag_widgets.current;
    w->y = mag_widgets.cursor;
    w->h = height;
    w->value = value;
    w->enabled = mag_widgets.enabled;
    strcpy_s(w->text, sizeof(w->text), copy);
    mag_widgets.cursor += height + 10;
    return w;
}
void MagUIMessage(const char* text) {
    (void)MagWidgetAdd(0, 0, text, 0);
}
static bool MagWidgetClick(MagWidget* w) {
    if (!w || !w->enabled) return false;
    f32 x, y, s;
    MagWidgetGeometry(w->panel, &x, &y, &s);
    if (MagUIConsumeClick(x + 12 * s, y + w->y * s, (mag_widgets.panels[w->panel].w - 24) * s, w->h * s)) {
        mag_widgets.focus = w->id;
        return true;
    }
    return mag_widgets.focus == w->id && MagKeyPressed(KEY_ENTER);
}
bool UIButton(int id, const char* text) {
    return MagWidgetClick(MagWidgetAdd(1, id, text, 0));
}
bool UIToggle(int id, const char* text, bool value) {
    MagWidget* w = MagWidgetAdd(2, id, text, value ? 1 : 0);
    if (MagWidgetClick(w)) value = !value;
    if (w) w->value = value ? 1 : 0;
    return value;
}
int UISlider(int id, const char* text, int value) {
    if (value < 0 || value > 100) {
        MagWidgetFail("Slider value must be 0..100");
        return value;
    }
    MagWidget* w = MagWidgetAdd(3, id, text, value);
    if (!w || !w->enabled) return value;
    f32 x, y, s;
    MagWidgetGeometry(w->panel, &x, &y, &s);
    if (MagUIConsumeClick(x + 12 * s, y + w->y * s, (mag_widgets.panels[w->panel].w - 24) * s, w->h * s)) {
        mag_widgets.focus = id;
        value = (int)Clamp((MagUIPressX() - x - 12 * s) / ((mag_widgets.panels[w->panel].w - 24) * s) * 100, 0, 100);
    }
    if (mag_widgets.focus == id) {
        if (MagKeyPressed(KEY_LEFT)) value -= 5;
        if (MagKeyPressed(KEY_RIGHT)) value += 5;
    }
    value = value < 0 ? 0 : value > 100 ? 100 : value;
    w->value = value;
    return value;
}
static void MagWidgetText(f32 x, f32 y, f32 scale, int columns, const char* text, u32 color) {
    char line[257];
    size_t at = 0;
    while (at < 256 && text[at]) {
        size_t n = MagWidgetLine(text + at, 256 - at, columns, line);
        if (!n) break;
        TextScale(x, y, color, line, scale);
        y += 22 * scale;
        at += n;
    }
}
static void MagDrawWidgets(void) {
    for (int i = 0; i < mag_widgets.panels_count; ++i) {
        f32 x, y, s;
        MagWidgetGeometry(i, &x, &y, &s);
        Rect(x, y, mag_widgets.panels[i].w * s, mag_widgets.panels[i].h * s, 0x20272F);
        Rect(x, y, 3 * s, mag_widgets.panels[i].h * s, mag_ui_accent);
    }
    for (int i = 0; i < mag_widgets.count; ++i) {
        const MagWidget* w = &mag_widgets.items[i];
        f32 x, y, s;
        MagWidgetGeometry(w->panel, &x, &y, &s);
        x += 12 * s;
        y += w->y * s;
        f32 width = (mag_widgets.panels[w->panel].w - 24) * s;
        if (w->kind) {
            Rect(x, y, width, w->h * s, w->id == mag_widgets.focus ? 0x716044 : 0x34404B);
            if (w->kind == 3) Rect(x, y + 34 * s, width * (f32)w->value / 100.0f, 6 * s, mag_ui_accent);
        }
        MagWidgetText(x + 8 * s, y + 10 * s, s, (mag_widgets.panels[w->panel].w - 40) / 12, w->text,
                      w->enabled ? 0xEBE9E3 : 0x78818B);
        if (w->kind == 2) Rect(x + width - 12 * s, y + 5 * s, 6 * s, 6 * s, w->value ? 0x71CBA5 : 0x9B6871);
    }
    if (mag_widgets.preview_w) {
        char label[80];
        sprintf_s(label, sizeof(label), "UI PREVIEW %d x %d", mag_widgets.preview_w, mag_widgets.preview_h);
        Text((f32)mag_view_w - 320, 28, mag_ui_accent, label);
    }
    if (mag_widgets.error[0]) Text(16, (f32)mag_view_h - 146, 0xF26B7A, mag_widgets.error);
}
static bool MagValidateWidgets(const MagWidgets* w) {
    if (w->panels_count < 0 || w->panels_count > 8 || w->count < 0 || w->count > 64 || w->previous_count < 0 ||
        w->previous_count > 64 || w->current < -1 || w->current >= w->panels_count || w->scale < 75 || w->scale > 200 ||
        w->focus < -1 || w->focus > 1023 || w->enabled < 0 || w->enabled > 1 || w->modal < 0 || w->modal > 1 ||
        !memchr(w->error, 0, 128))
        return false;
    if ((w->preview_w || w->preview_h) &&
        (w->preview_w < 640 || w->preview_w > 3840 || w->preview_h < 360 || w->preview_h > 2160))
        return false;
    for (int i = 0; i < 32; ++i)
        if (w->bindings[i] < -1 || w->bindings[i] >= KEY_COUNT) return false;
    for (int i = 0; i < w->previous_count; ++i)
        if (w->previous[i] < 0 || w->previous[i] > 1023) return false;
    for (int i = 0; i < w->panels_count; ++i)
        if (w->panels[i].anchor < 0 || w->panels[i].anchor > 4 || w->panels[i].w < 120 || w->panels[i].w > 1600 ||
            w->panels[i].h < 60 || w->panels[i].h > 1600)
            return false;
    for (int i = 0; i < w->count; ++i) {
        const MagWidget* item = &w->items[i];
        if (item->kind < 0 || item->kind > 3 || item->id < 0 || item->id > 1023 || item->panel < 0 ||
            item->panel >= w->panels_count || item->y < 0 || item->y > 1600 || item->h < 1 || item->h > 1600 ||
            item->enabled < 0 || item->enabled > 1 || item->value < 0 || item->value > 100 || !memchr(item->text, 0, 257))
            return false;
    }
    return true;
}

static const char* const mag_key_names[] = {
    "W",  "A",  "S",  "D",   "R",   "P",   "SPACE", "UP",  "DOWN",      "LEFT",       "RIGHT", "ESC", "SHIFT",
    "E",  "F",  "1",  "2",   "3",   "4",   "MOUSE", "TAB", "ENTER",     "B",          "C",     "G",   "H",
    "I",  "J",  "K",  "L",   "M",   "N",   "O",     "Q",   "T",         "U",          "V",     "X",   "Y",
    "Z",  "0",  "5",  "6",   "7",   "8",   "9",     "F1",  "F2",        "F3",         "F4",    "F5",  "F6",
    "F7", "F8", "F9", "F10", "F11", "F12", "CTRL",  "ALT", "BACKSPACE", "RIGHT MOUSE"};
_Static_assert(sizeof(mag_key_names) / sizeof(mag_key_names[0]) == KEY_COUNT, "key label for every key");
// Veri dosyasindaki tus adi (q, Q, space, mouse, right_mouse); yoksa -1.
static int MagKeyByName(const char* name) {
    for (int i = 0; i < KEY_COUNT; ++i) {
        const char *a = name, *b = mag_key_names[i];
        while (*a && *b && (*a == *b || (*a >= 'a' && *a <= 'z' && *a - 32 == *b) || (*a == '_' && *b == ' '))) ++a, ++b;
        if (!*a && !*b) return i;
    }
    return -1;
}
static const char* MagPadLabel(int key); // gamepad.c
static const char* MagInputLabel(int action) {
    int key = BoundKey(action);
    const char* pad = MagPadLabel(key);
    if (pad) return pad;
    return key >= 0 && key < KEY_COUNT ? mag_key_names[key] : "?";
}
