// Motorun giris noktalari ve kare dongusu: Engine_Start / Engine_Step / Engine_Draw, kisa oyun API'si (Button, Held, Axis, Clear ...),
// tiklama alanlari ve hata cizimi. Motorun ikinci birlesme dosyasidir: betik, anlati, ekranlar, hazir davranislar ve cizici burada eklenir.
#include "../mag_tools.h"
#include "../mag_engine.h"
#include "packages.h"
#include "internal.h"
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include "../language/language.c"
static MlProgram mag_script_program;
static MlState mag_script_state;
static bool mag_script_break_hit; // durma noktasina gelindi: adim sonunda zaman araclari durur
static char mag_script_file[260]; // Script() ile yuklenen dosya: ScriptReload ve Debug'da kendiliginden yeniden yukleme
static MlError mag_script_error;
static void MagResetScript(void);
static bool MagScriptValidate(const MlState*, const MlError*);
static void MagErrorsObserve(void);
static void MagErrorsDraw(GameOffscreenBuffer* buffer);
static void MagScriptRemap(MlState*, const int*, const int*);
static bool mag_script_stepped;

// Tek oyun/tek is parcacigi. Bu adresler Game donunce tutulmaz.
_Static_assert(KEY_COUNT <= MAG_KEY_SLOTS, "MagKey must fit GameInput.keys");
static GameOffscreenBuffer* mag_buffer;
static GameInput* mag_input;
static f32 mag_delta_time;
static bool mag_click_used;
static bool mag_started;
static u8 mag_default_state;
static uint64_t mag_sim_tick;
static GameInput mag_draw_input;
static void MagResetFrameClock(void);
static void MagPersistenceSession(void);
static void MagHistoryReset(void);
static bool MagHistoryCanStep(void);
static void MagHistoryRecordStep(const GameInput* input);
static void MagStepAnchorCheck(void);
static void MagStepDigestEnd(void);
static bool MagHistorySkip(bool skip);
static void MagHistoryLegacyBase(void);
static void MagHistoryLegacyCursor(int step);
static bool MagSaveBlocksStep(void);
static bool MagRestoreWindowBase(void);
static void MagHistoryNewWindow(void);
static void MagHistoryLegacySelect(bool b);
static bool MagHistoryLong(void);
static uint64_t MagStableAction(void (*action)(void));
#include "draw_commands.c"
#include "mirror.c" // ayna ve su yansimasi (Eksikler 16)
#include "effects.c" // parcaciklar ve ekran gecisleri (22.4b)
#include "tilemap.c" // hucre katmanlari (25.3a)
#include "light_walls.c" // isik duvardan gecmez (Eksikler 18)
#include "acoustics.c" // yanki ve bogukluk (Eksikler 18)
static void MagTimeMerge(GameInput* dst, const GameInput* src);
static bool MagCombatMouseAvailable(void) {
    return !mag_click_used;
}
static bool MagCombatMouse(f32* x, f32* y) {
    if (!mag_input) return false;
    if (MagMousePressed()) {
        if (!mag_input->mouse_press_inside) return false;
        *x = mag_input->mouse_press_x;
        *y = mag_input->mouse_press_y;
    } else {
        if (!MagMouseInside()) return false;
        *x = MouseX();
        *y = MouseY();
    }
    return isfinite(*x) && isfinite(*y);
}
static f32 MagUIPressX(void) {
    return mag_input ? mag_input->mouse_press_x : 0;
}
// Tiklama alanlari (canvas.c): bu adimda tiklanabilir dikdortgenler; botlar (tools/bot_core.c) bunlardan birine tiklar.
// Durum degil: her adimda yeniden dolar.
enum { MAG_CLICK_AREA_LIMIT = 256 };
static struct {
    f32 x, y, w, h;
} mag_click_areas[MAG_CLICK_AREA_LIMIT];
static int mag_click_area_count;
static void MagClickAreaNote(f32 x, f32 y, f32 w, f32 h) {
    if (mag_click_area_count >= MAG_CLICK_AREA_LIMIT || !isfinite(x) || !isfinite(y) || !isfinite(w) || !isfinite(h) || w <= 0 ||
        h <= 0)
        return;
    mag_click_areas[mag_click_area_count].x = x;
    mag_click_areas[mag_click_area_count].y = y;
    mag_click_areas[mag_click_area_count].w = w;
    mag_click_areas[mag_click_area_count].h = h;
    ++mag_click_area_count;
}
static bool MagUIConsumeClick(f32 x, f32 y, f32 w, f32 h) {
    MagClickAreaNote(x, y, w, h);
    if (!mag_input || mag_click_used || !MagMousePressed() || !mag_input->mouse_press_inside) return false;
    f32 px = mag_input->mouse_press_x, py = mag_input->mouse_press_y;
    if (px < x || px >= x + w || py < y || py >= y + h) return false;
    mag_click_used = true;
    return true;
}

void Clear(u32 color) {
    if (mag_record_draw) {
        MagDrawCommand* c = MagDrawPush(MAG_DRAW_CLEAR);
        if (c) c->color = color;
        return;
    }
    if (MagFrameClear(color)) return; // kare listesi (22.2a)
    if (mag_buffer != NULL) Engine_ClearBackground(mag_buffer, color);
}

void Rect(f32 x, f32 y, f32 width, f32 height, u32 color) {
    if (mag_record_draw) {
        MagDrawCommand* c = MagDrawPush(MAG_DRAW_RECT);
        if (c) {
            c->x = x;
            c->y = y;
            c->w = width;
            c->h = height;
            c->color = color;
        }
        return;
    }
    if (MagFrameRect(x, y, width, height, color)) return; // kare listesi (22.2a)
    if (mag_text_mask.data) { // 5x7 glif dikdortgeni maskeye (22.3), yazilim cizicinin tam sayi kurallariyla
        if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) || width <= 0 || height <= 0) return;
        int x0 = (int)x - mag_text_mask.x, y0 = (int)y - mag_text_mask.y, x1 = (int)(x + width) - mag_text_mask.x,
            y1 = (int)(y + height) - mag_text_mask.y;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > mag_text_mask.w) x1 = mag_text_mask.w;
        if (y1 > mag_text_mask.h) y1 = mag_text_mask.h;
        for (int py = y0; py < y1; ++py)
            memset(mag_text_mask.data + py * mag_text_mask.w + x0, 255, (size_t)(x1 > x0 ? x1 - x0 : 0));
        return;
    }
    if (mag_buffer == NULL || !isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) || width <= 0 || height <= 0)
        return;

    f32 right = x + width;
    f32 bottom = y + height;
    if (!isfinite(right) || !isfinite(bottom)) return;
    f32 screen_w = (f32)mag_buffer->width;
    f32 screen_h = (f32)mag_buffer->height;
    if (right <= 0 || bottom <= 0 || x >= screen_w || y >= screen_h) return;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (right > screen_w) right = screen_w;
    if (bottom > screen_h) bottom = screen_h;
    Engine_DrawRectangle(mag_buffer, x, y, right, bottom, color);
}

static const ButtonState* MagFindKey(MagKey key) {
    if (mag_input == NULL || (int)key < 0 || (int)key >= KEY_COUNT) return NULL;
    return &mag_input->keys[key];
}

bool MagKeyDown(MagKey key) {
    const ButtonState* b = MagFindKey(key);
    return b != NULL && b->is_down;
}
bool MagKeyPressed(MagKey key) {
    const ButtonState* b = MagFindKey(key);
    return b != NULL && b->pressed;
}
bool MagKeyReleased(MagKey key) {
    const ButtonState* b = MagFindKey(key);
    return b != NULL && b->released;
}
// Tek girdi modeli: tus (KEY_...) ya da eslenmis eylem (INPUT_...) ayni uc fonksiyonla okunur.
bool Pressed(int input) {
    return input >= INPUT_LEFT ? MagActionPressed(input) : MagKeyPressed((MagKey)input);
}
bool Held(int input) {
    return input >= INPUT_LEFT ? MagActionDown(input) : MagKeyDown((MagKey)input);
}
bool Released(int input) {
    return input >= INPUT_LEFT ? MagActionReleased(input) : MagKeyReleased((MagKey)input);
}
f32 MouseX(void) {
    return mag_input != NULL ? mag_input->mouse_x : 0;
}
f32 MouseY(void) {
    return mag_input != NULL ? mag_input->mouse_y : 0;
}
bool MagMouseInside(void) {
    return mag_input != NULL && mag_input->mouse_inside;
}
bool MagMouseDown(void) {
    return mag_input != NULL && mag_input->mouse_left.is_down;
}
bool MagMousePressed(void) {
    return mag_input != NULL && mag_input->mouse_left.pressed;
}
bool MagMouseReleased(void) {
    return mag_input != NULL && mag_input->mouse_left.released;
}

static bool MagPointInside(f32 px, f32 py, f32 x, f32 y, f32 w, f32 h) {
    return isfinite(x) && isfinite(y) && isfinite(w) && isfinite(h) && w > 0 && h > 0 && px >= x && py >= y &&
           (double)px < (double)x + w && (double)py < (double)y + h;
}

bool Button(f32 x, f32 y, f32 width, f32 height, const char* label) {
    if (mag_input == NULL || (!mag_record_draw && mag_buffer == NULL) || !isfinite(x) || !isfinite(y) || !isfinite(width) ||
        !isfinite(height) || width <= 0 || height <= 0)
        return false;
    bool hover = MagMouseInside() && MagPointInside(MouseX(), MouseY(), x, y, width, height);
    Rect(x, y, width, height, hover ? 0x006AE4DE : 0x0026374E);
    Text(x + 12, y + (height - 14) * 0.5f, hover ? 0x000B1120 : 0x00D9E2EF, label);
    MagClickAreaNote(x, y, width, height);
    bool clicked = !mag_click_used && MagMousePressed() && mag_input->mouse_press_inside &&
                   MagPointInside(mag_input->mouse_press_x, mag_input->mouse_press_y, x, y, width, height);
    if (clicked) mag_click_used = true;
    return clicked;
}

f32 DeltaTime(void) {
    return mag_delta_time;
}

f32 Axis(int negative, int positive) {
    return (f32)((int)Held(positive) - (int)Held(negative));
}

f32 Clamp(f32 value, f32 minimum, f32 maximum) {
    // Gecersiz aralik veya sayi icin acik sonuc: NaN.
    if (!isfinite(value) || !isfinite(minimum) || !isfinite(maximum) || minimum > maximum) return NAN;
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

bool Overlap(f32 ax, f32 ay, f32 aw, f32 ah, f32 bx, f32 by, f32 bw, f32 bh) {
    if (!isfinite(ax) || !isfinite(ay) || !isfinite(aw) || !isfinite(ah) || !isfinite(bx) || !isfinite(by) || !isfinite(bw) ||
        !isfinite(bh) || aw <= 0 || ah <= 0 || bw <= 0 || bh <= 0)
        return false;
    // Toplamlari double ile hesapla: buyuk float degerleri tasmasin.
    return (double)ax < (double)bx + bw && (double)bx < (double)ax + aw && (double)ay < (double)by + bh &&
           (double)by < (double)ay + ah;
}

// Ozgun 5x7 piksel alfabesi: A-Z ve 0-9. Her satir 5 bit tutar.
static const u8 mag_glyphs[36][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
    {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16}, {14, 17, 16, 23, 17, 17, 14}, {17, 17, 17, 31, 17, 17, 17},
    {31, 4, 4, 4, 4, 4, 31},      {7, 2, 2, 2, 18, 18, 12},     {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
    {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
    {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17}, {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},
    {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
    {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},     {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
    {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},     {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
    {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},       {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14}};

// Isaretler (28 Aralik): metinde yazilabilen her ASCII isaret ve sik kullanilan tipografik isaretler.
static const struct {
    unsigned short code;
    u8 row[7];
} mag_glyph_signs[] = {
    {'#', {10, 10, 31, 10, 31, 10, 10}},  {'$', {4, 15, 20, 14, 5, 30, 4}},    {'%', {24, 25, 2, 4, 8, 19, 3}},
    {'&', {12, 18, 20, 8, 21, 18, 13}},   {'*', {0, 21, 14, 31, 14, 21, 0}},   {'@', {14, 17, 1, 13, 21, 21, 14}},
    {'^', {4, 10, 17, 0, 0, 0, 0}},       {'_', {0, 0, 0, 0, 0, 0, 31}},       {'`', {8, 4, 0, 0, 0, 0, 0}},
    {'{', {2, 4, 4, 8, 4, 4, 2}},         {'}', {8, 4, 4, 2, 4, 4, 8}},        {'|', {4, 4, 4, 4, 4, 4, 4}},
    {'~', {0, 0, 8, 21, 2, 0, 0}},        {92, {16, 16, 8, 4, 2, 1, 1}},       {0x2026, {0, 0, 0, 0, 0, 0, 21}},
    {0xA3, {6, 9, 8, 28, 8, 8, 31}},      {0x20AC, {7, 8, 30, 8, 30, 8, 7}},   {0xB0, {4, 10, 4, 0, 0, 0, 0}},
    {0x2022, {0, 0, 14, 14, 14, 0, 0}},   {0xB7, {0, 0, 0, 4, 0, 0, 0}},       {0xAB, {0, 5, 10, 20, 10, 5, 0}},
    {0xBB, {0, 20, 10, 5, 10, 20, 0}},    {0xBF, {4, 0, 4, 8, 16, 17, 14}},    {0xA1, {4, 0, 4, 4, 4, 4, 4}},
    {0xDF, {12, 18, 18, 20, 18, 17, 22}}, {0xD7, {0, 0, 17, 10, 4, 10, 17}},   {0x2192, {0, 4, 2, 31, 2, 4, 0}},
    {0x2190, {0, 4, 8, 31, 8, 4, 0}},     {0x2191, {4, 14, 21, 4, 4, 4, 4}},   {0x2193, {4, 4, 4, 4, 21, 14, 4}},
    {0x2020, {4, 4, 31, 4, 4, 4, 4}},     {0xA7, {14, 16, 14, 17, 14, 1, 14}}, {0xBD, {16, 17, 18, 4, 11, 17, 3}}};
// Aksanli Latin harfler (Fransizca, Almanca, Ispanyolca, Italyanca ... cevirileri): taban harf ve isaret.
// 1 sedil, 4 iki nokta, 5 sapka, 6 sag yatik, 7 sol yatik, 8 dalga, 9 halka.
static int MagPixelAccent(u32* c) {
    static const char base[] = "AAAAAA?CEEEEIIII?NOOOOO?OUUUUY";
    static const u8 mark[] = {7, 6, 5, 8, 4, 9, 0, 1, 7, 6, 5, 4, 7, 6, 5, 4, 0, 8, 7, 6, 5, 8, 4, 0, 0, 7, 6, 5, 4, 6};
    const u32 upper = *c >= 0xE0 && *c <= 0xFD ? *c - 32 : *c;
    if (upper < 0xC0 || upper > 0xDD || upper == 0xD7 || base[upper - 0xC0] == '?') return 0;
    *c = (u32)base[upper - 0xC0];
    return mark[upper - 0xC0];
}
// Yerlesik 5x7 harf (font 0, "pixel"): A-Z, 0-9, Turkce ve Bati Avrupa harfleri, noktalama; bilinmeyen harf kutu.
static void MagPixelGlyph(u32 c, f32 x, f32 y, u32 color, f32 scale) {
    int accent = 0;
    switch (c) {
    case 'i':
        c = 'I';
        accent = 3;
        break;
    case 0xE2:
    case 0xC2:
        c = 'A';
        accent = 5;
        break;
    case 0xEE:
    case 0xCE:
        c = 'I';
        accent = 5;
        break;
    case 0xFB:
    case 0xDB:
        c = 'U';
        accent = 5;
        break;
    case 0xC7:
    case 0xE7:
        c = 'C';
        accent = 1;
        break;
    case 0x11E:
    case 0x11F:
        c = 'G';
        accent = 2;
        break;
    case 0x130:
        c = 'I';
        accent = 3;
        break;
    case 0x131: c = 'I'; break;
    case 0xD6:
    case 0xF6:
        c = 'O';
        accent = 4;
        break;
    case 0x15E:
    case 0x15F:
        c = 'S';
        accent = 1;
        break;
    case 0xDC:
    case 0xFC:
        c = 'U';
        accent = 4;
        break;
    case 0x2018:
    case 0x2019: c = 39; break;
    case 0x201C:
    case 0x201D: c = 34; break;
    case 0x2013:
    case 0x2014: c = '-'; break;
    }
    if (!accent) accent = MagPixelAccent(&c);
    if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
    const u8* sign = NULL;
    for (int i = 0; i < (int)(sizeof(mag_glyph_signs) / sizeof(mag_glyph_signs[0])); ++i)
        if (mag_glyph_signs[i].code == c) sign = mag_glyph_signs[i].row;
    if (accent >= 6 && accent <= 9) { // sag yatik, sol yatik, dalga, halka
        static const u8 top[4][2] = {{2, 4}, {8, 4}, {10, 20}, {14, 10}};
        for (int row = 0; row < 2; ++row)
            for (int col = 0; col < 5; ++col)
                if (top[accent - 6][row] & (1u << (4 - col)))
                    Rect(x + (f32)col * 2 * scale, y + (f32)(row * 2 - 5) * scale, 2 * scale, 2 * scale, color);
    }
    int index = c >= 'A' && c <= 'Z' ? c - 'A' : (c >= '0' && c <= '9' ? 26 + c - '0' : -1);
    if (accent == 1) Rect(x + (4) * scale, y + (14) * scale, (4) * scale, (2) * scale, color);
    if (accent == 2) {
        Rect(x + (2) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
        Rect(x + (4) * scale, y + (-2) * scale, (4) * scale, (2) * scale, color);
        Rect(x + (8) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
    }
    if (accent == 3) Rect(x + (4) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
    if (accent == 5) {
        Rect(x + (4) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
        Rect(x + (2) * scale, y + (-2) * scale, (2) * scale, (2) * scale, color);
        Rect(x + (6) * scale, y + (-2) * scale, (2) * scale, (2) * scale, color);
    }
    if (accent == 4) {
        Rect(x + (2) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
        Rect(x + (6) * scale, y + (-4) * scale, (2) * scale, (2) * scale, color);
    }
    for (int row = 0; row < 7; ++row) {
        u8 bits = index >= 0 ? mag_glyphs[index][row] : 0;
        if (c == '-') bits = row == 3 ? 14 : 0;
        if (c == '/') bits = (u8)(1u << (row < 5 ? row : 4));
        if (c == '.') bits = row == 6 ? 4 : 0;
        if (sign)
            bits = sign[row];
        else if (index < 0 && c != ' ' && c != '-' && c != '/' && c != '.') {
            switch (c) {
            case ':': bits = (row == 2 || row == 5) ? 4 : 0; break;
            case ',': bits = row == 5 ? 4 : row == 6 ? 8 : 0; break;
            case ';': bits = row == 2 || row == 5 ? 4 : row == 6 ? 8 : 0; break;
            case '!': bits = row < 4 || row == 6 ? 4 : 0; break;
            case '?': {
                const u8 g[7] = {14, 17, 1, 2, 4, 0, 4};
                bits = g[row];
            } break;
            case 39: bits = row < 2 ? 4 : 0; break;
            case 34: bits = row < 2 ? 10 : 0; break;
            case '=': bits = row == 2 || row == 4 ? 31 : 0; break;
            case '+': bits = row == 3 ? 31 : row > 0 && row < 6 ? 4 : 0; break;
            case '(': bits = row == 0 || row == 6 ? 2 : row == 1 || row == 5 ? 4 : 8; break;
            case ')': bits = row == 0 || row == 6 ? 8 : row == 1 || row == 5 ? 4 : 2; break;
            case '[': bits = row == 0 || row == 6 ? 14 : 8; break;
            case ']': bits = row == 0 || row == 6 ? 14 : 2; break;
            case '<': bits = row == 3 ? 8 : row == 2 || row == 4 ? 4 : row == 1 || row == 5 ? 2 : 0; break;
            case '>': bits = row == 3 ? 2 : row == 2 || row == 4 ? 4 : row == 1 || row == 5 ? 8 : 0; break;
            default: bits = row == 0 || row == 6 ? 31 : 17; break;
            }
        }
        for (int col = 0; col < 5; ++col) {
            if (bits & (1u << (4 - col))) Rect(x + col * 2.0f * scale, y + row * 2.0f * scale, 2 * scale, 2 * scale, color);
        }
    }
}

#include "fonts.c"
#include "canvas.c" // gorsel cizimi ve tiklama alanlari (kart ve parti oyunlari)

void TextScale(f32 x, f32 y, u32 color, const char* text, f32 scale) {
    if (!isfinite(scale) || scale < 0.05f || scale > 4.0f) return;
    if (mag_record_draw) {
        if (!text) return;
        MagDrawCommand* c = MagDrawPush(MAG_DRAW_TEXT);
        if (c) {
            c->x = x;
            c->y = y;
            c->color = color;
            c->w = scale;
            c->image = MagFontCurrent();
            MagUTF8Copy(c->text, sizeof(c->text), text);
        }
        return;
    }
    if (mag_buffer == NULL || text == NULL || !isfinite(x) || !isfinite(y)) return;
    MagFontText(MagFontCurrent(), x, y, color, text, scale); // varsayilan font (FontDefault / ayar font); bos: 5x7
}

void Text(f32 x, f32 y, u32 color, const char* text) {
    TextScale(x, y, color, text, 1.0f);
}

static bool MagBufferValid(const GameOffscreenBuffer* buffer) {
    return buffer && buffer->memory && buffer->width > 0 && buffer->height > 0 && buffer->width <= INT_MAX / 4 &&
           buffer->height <= (INT_MAX / 4) / buffer->width && buffer->pitch == buffer->width * 4;
}
static void MagPortableBase(void); // save_portable.c
static void MagProjectBindings(void); // v2.c
static void MagSimulate(GameInput* input, f32 dt, int width, int height) {
    GameInput quiet = {0};
    if (!input) input = &quiet;
    mag_input = input;
    mag_delta_time = isfinite(dt) && dt >= 0 ? dt : 0;
    mag_click_used = false;
    mag_click_area_count = 0;
    mag_draw_fade = 0;
    if (!mag_started || MagTakeRestart()) {
        mag_restart = false;
        MagResetPackages(width, height);
        mag_started = true;
        mag_sim_tick = 0;
        mag_draw_count = 0;
        mag_draw_error[0] = 0;
        MagResetScript();
        mag_record_draw = true;
        // Varsayilan: kayit araclari acik ve bos oyun durumu. Oyunun C degiskenleri kayda
        // girecekse State() ile bildirilir; GAME degerleri, nesneler ve odalar zaten motorda.
        MagRemember(&mag_default_state, 1);
        TimeTools(true);
        Start();
        mag_record_draw = false;
        MagProjectBindings();
        MagPortableBase();
        if (mag_start_only) {
            mag_input = NULL;
            return;
        }
    }
    bool mini_frame = MiniActive();
    f32 mini_dt = mag_delta_time;
    bool entered_room = mini_frame ? false : MagApplyRoom(mag_delta_time);
    if (input->combat_view.pressed) MagCombatView(!mag_combat_view);
    bool hit_stopped = MagTickFeedback(mag_delta_time);
    GameInput merged = {0};
    if (hit_stopped)
        MagTimeMerge(&mag_hit_pending, input);
    else {
        merged = mag_hit_pending;
        MagTimeMerge(&merged, input);
        mag_hit_pending = (GameInput){0};
        input = &merged;
        mag_input = input;
    }
    if (entered_room || MagTransitioning() || mini_frame || hit_stopped) {
        mag_input = &quiet;
        mag_delta_time = 0;
    }
    bool clock_active = mag_delta_time > 0 && !Talking() && !entered_room && !MagTransitioning();
    if (dt > 0 && isfinite(dt)) {
        MagAdvanceClocks(clock_active && !MagCinemaFreezes()); // ara sahne oyunun saatlerini durdurur (Eksikler 8)
        MagTickAudio();
        MagCaptionsTick(); // ses altyazisi (Eksikler 19)
        MagAwardsTick(); // basarimlarin kosullari ve bildirimi (Eksikler 19)
    }
    if (!mini_frame && !hit_stopped) {
        MagBeginPackages();
        if (!MagFlowInput()) MagNarrativeInput(); // konusma gecmisi acikken girdi onundadir (Eksikler 18)
        MagScreenInput(); // UI ekranlari: odak, dugme eylemleri, ayarlar (21.3)
        MagCinemaTick(mag_delta_time); // ara sahne (Eksikler 8)
        const bool world_active = clock_active && !MagCinemaFreezes();
        if (world_active) {
            MagTickAction();
            MagTickCameraPan();
        }
        mag_draw_count = 0;
        mag_draw_error[0] = 0;
        mag_record_draw = true;
        if (world_active) MagDispatchJobs();
        MagDispatchEvents();
        if (!MagCinemaFreezes()) {
            MagKitTick(mag_delta_time); // kovalama (21.6b)
            MagTensionTick(mag_delta_time); // gerilim, muzik katmanlari, yonetmen (22.5b)
            if (world_active) MagRegionsTick(mag_delta_time); // bolgelerin degeri ve duzeyi (Eksikler 16)
            MagWhenTick(false); // kosullu nesneler
            if (world_active) MagArenaTick(); // boss arenasi: kapilar, muzik (Eksikler 16)
            if (world_active) MagPartyTick(); // geride kalan yoldas (Eksikler 19)
        }
        MagCameraZoomTick(mag_delta_time); // kamera olcegi: oda, bolge ve kod (25.4d)
        mag_script_stepped = false;
        double game_begin = MagNowUs();
        Game();
        // Script() ile yuklenen betik her adimda kendiliginden calisir (ScriptStep cagrilmadiysa).
        if (!mag_script_stepped && mag_script_state.active == 1) (void)ScriptStep();
        mag_metrics.sum_game_us += MagNowUs() - game_begin;
        MagEndWidgets();
        mag_record_draw = false;
        if (MiniActive()) {
            mag_input = &quiet;
            mag_delta_time = 0;
        }
        {
            double world = MagNowUs();
            MagEndPackages(mag_delta_time);
            mag_metrics.sum_world_us += MagNowUs() - world;
        } // dunya: hareket, davranis, dovus (22.6 dokum)
        MagPresentTick(mag_delta_time); // daktilo: konusma oyun saatini durdursa da ilerler
        MagFlowStep(); // kendiliginden ilerleme, hizli gecme, sureli secenek (Eksikler 18)
        MagHudTick(dt > 0 && isfinite(dt) ? dt : 0); // gosterge solmasi, hasar parlamasi, olum ekrani (Eksikler 9)
        MagTaleTick(mag_delta_time); // ipucu suresi, konusanin sesi ve temasi (Eksikler 7)
        if (world_active) MagFinishAnimationStep();
        if (!MiniActive()) MagTickInventory();
    }
    if (mini_frame) {
        mag_input = input;
        MagTickMini(mini_dt);
        // Ozel mini oyun (21.6b): olay fonksiyonu her karede; cizimi kaydedilir (dunya durur).
        if (MiniActive() && mag_minis[mag_mini].type == MINI_CUSTOM) {
            mag_draw_count = 0;
            mag_draw_error[0] = 0;
            mag_record_draw = true;
            MagKitFire(mag_minis[mag_mini].event);
            mag_record_draw = false;
        }
    }
    mag_draw_input = *input;
    Engine_BeginInputFrame(&mag_draw_input);
    mag_input = NULL;
    mag_delta_time = 0;
    if (dt > 0 && isfinite(dt) && !mini_frame) {
        MagMirrorTick(); // aynanin gecikmesi: oyuncunun son halleri (Eksikler 16)
        MagTickSpots(); // efektler ve nesne animasyonunun kare kayitlari (Eksikler 5)
        MagTickBeams(); // isinlar (Eksikler 6)
    }
    if (dt > 0 && isfinite(dt)) ++mag_sim_tick;
    MagErrorsObserve(); // tek hata kanali: adim sonunda paket hatalarini oku
}
static void MagInitialize(int width, int height) {
    mag_started = false;
    mag_restart = false;
    GameInput quiet = {0};
    MagSimulate(&quiet, 0, width, height);
}
bool Engine_Start(int width, int height) {
    if (SaveBusy() || width < 1 || height < 1 || width > INT_MAX / 4 || height > (INT_MAX / 4) / width) return false;
    MagResetFrameClock();
    MagDataSession(true);
    MagInitialize(width, height);
    MagPersistenceSession();
    MagHistoryReset();
    return true;
}
bool Engine_Step(const GameInput* input) {
    if (!mag_started) return false;
    GameInput copy = input ? *input : (GameInput){0};
    if (MagSaveBlocksStep() || (MagStoryPhase() > 1 && !mag_story_stepping) || !MagHistoryCanStep()) return false;
    double anchor = MagNowUs();
    MagStepAnchorCheck(); // adim disi degisiklik: capa (22.1)
    MagNarrativeEncodeInput(&copy);
    double begin = MagNowUs();
    mag_metrics.vm_step = 0;
    mag_metrics.sum_anchor_us += begin - anchor;
    MagSimulate(&copy, MAG_FIXED_STEP, mag_view_w, mag_view_h);
    double used = MagNowUs() - begin;
    mag_metrics.step_us = used;
    mag_metrics.step_avg_us = mag_metrics.steps ? mag_metrics.step_avg_us * 0.95 + used * 0.05 : used;
    if (used > mag_metrics.step_max_us) mag_metrics.step_max_us = used;
    ++mag_metrics.steps;
    mag_metrics.vm_last = mag_metrics.vm_step;
    mag_metrics.vm_total += mag_metrics.vm_step; // olcum (22.2a)
    mag_metrics.sum_sim_us += used;
    double history = MagNowUs();
    MagHistoryRecordStep(&copy);
    double digest = MagNowUs();
    MagStepDigestEnd(); // dokum (22.6)
    mag_metrics.sum_history_us += digest - history;
    mag_metrics.sum_digest_us += MagNowUs() - digest;
    return true;
}
uint64_t Engine_Tick(void) {
    return mag_sim_tick;
}
// Kare (22.2a): once butun cizim komut listesine kaydedilir (MagFrameBegin..), sonra liste pikselle islenir. Pikseli
// listeden baska hicbir sey yazmaz; ayni liste ikinci tampona islenirse ayni resim cikar (tests/frame_list_tests.c).
static void MagFrameRaster(GameOffscreenBuffer* buffer);
static void MagDrawBarks(void); // presentation.c (25.6c)
static int mag_debug_view; // debug_view.c
static void MagDrawDebugView(void);
static void MagDrawMarks(void); // vision.c (Eksikler 19)
static void MagFrameVision(void);
bool Engine_Draw(GameOffscreenBuffer* buffer) {
    if (!mag_started || !MagBufferValid(buffer) || buffer->width != mag_view_w || buffer->height != mag_view_h) return false;
    double begin = MagNowUs();
    mag_buffer = buffer;
    MagImageTarget(buffer);
    mag_input = &mag_draw_input;
    if (!mag_frame_session) MagFrameBegin(); // oturumda liste surer (22.3)
    MagTilesConditions(); // geri sarma ve yukleme sonrasi (Eksikler 16)
    Clear(MagBackground());
    MagDrawRecorded();
    MagDrawPackages();
    MagDrawParticles();
    {
        MagLookValues look = MagFrameLookValues();
        MagFrameLight lights[MAG_LIGHTS];
        int lit = MagFrameLights(lights, (f32)buffer->width, (f32)buffer->height);
        MagFrameLook(&look, (u32)mag_sim_tick, MagDarkness(), lights, lit);
    } // gorunum ve isik: dunya katmani burada biter (22.4a, 22.5a)
    mag_frame.world = mag_frame.count;
    if (mag_debug_view) MagDrawDebugView(); // cozumleme gorunumu: dunyanin ustunde, arayuzun altinda (Eksikler 10)
    MagDrawMarks(); // karanlikta da gorunur: isiktan sonra
    if (mag_cinema.asset) MagCinemaDraw();
    if (MagCinemaCovers())
        mag_frame.world =
            mag_frame
                .count; // tam ekran sahne: kayit resminde o gorunur // ara sahne: oyunun arayuzu gizli; konusma ve ekranlar ustunde (Eksikler 8)
    else {
        MagDrawHurtFlash(); // Eksikler 9
        MagDrawBarks();
        MagScreenDrawHud();
        MagTipDraw(); // tus istemi (Eksikler 7)
        MagDrawUI();
        MagDrawCombatHUD(); // ara laf baloncuklari dunyanin ustunde, arayuzun altinda (25.6c); HUD konusma kutusunun altinda
        if (!MiniActive()) MagDrawInventory();
    }
    MagDrawMini();
    MagDrawBehavior();
    MagDrawActionView();
    MagNarrativeDraw();
    MagDrawWidgets();
    MagScreenDraw();
    MagKitDraw();
    MagFlowDraw();
    MagDrawTransition(mag_fade_amount);
    MagCaptionsDraw(); // ses altyazisi ve basarim gecisin de ustunde (Eksikler 19)
    MagAwardsDraw();
    MagDrawCursor(); // en ustte: imlec gorseli (Eksikler 9)
    if (MagScriptError()[0]) Text(16, mag_view_h - 124.0f, 0xF26B7A, "SCRIPT ERROR - SEE ScriptError AND ScriptLine");
    if (MagTimingError()[0]) Text(16, mag_view_h - 102.0f, 0xF26B7A, MagTimingError());
    if (MagDrawError()[0]) Text(16, mag_view_h - 80.0f, 0xF26B7A, MagDrawError());
    if (mag_frame.dropped) {
        char t[96];
        sprintf_s(t, sizeof(t), "DRAW FRAME LIST FULL - %d COMMANDS DROPPED (MAX %d)", mag_frame.dropped, MAG_FRAME_LIMIT);
        Text(16, mag_view_h - 58.0f, 0xF26B7A, t);
    }
    MagFrameVision(); // renk korlugu ve karsitlik: her seyin ustunde
    double built = MagNowUs();
    if (!mag_frame_session) {
        mag_frame.recording = false;
        MagFrameRaster(buffer);
    }
    double done = MagNowUs();
    mag_metrics.build_us = built - begin;
    mag_metrics.raster_us = done - built;
    mag_metrics.frame_avg_us = mag_metrics.frames ? mag_metrics.frame_avg_us * 0.95 + (done - begin) * 0.05 : done - begin;
    ++mag_metrics.frames;
    mag_metrics.commands = mag_frame.count;
    mag_metrics.text_bytes = mag_frame.text_used;
    mag_metrics.dropped = mag_frame.dropped;
    if (mag_frame.count > mag_metrics.peak_commands) mag_metrics.peak_commands = mag_frame.count;
    mag_buffer = NULL;
    MagImageTarget(NULL);
    mag_input = NULL;
    return true;
}
// Eski derslerin tek-adim arayuzu. Platform normalde Engine_TimeFrame kullanir.
void GameUpdateAndRender(GameOffscreenBuffer* buffer, GameInput* input, f32 dt) {
    if (!MagBufferValid(buffer)) return;
    MagSimulate(input, dt, buffer->width, buffer->height);
    (void)Engine_Draw(buffer);
}
#include "time_tools.c"
#include "audio_validate.c"
#include "script.c"
#include "narrative.c"
#include "storyboard.c"
#include "tale.c" // sayaclar, ortak hafiza, ipucu, inceleme, defter, konusma sesi (Eksikler 7)
#include "talk_flow.c" // konusma gecmisi, otomatik ilerleme, sureli secenek, seslendirme (Eksikler 18)

#include "user_settings.c"
#include "playtest.c" // 23.3b oyuncu test kaydi (time_tools.c, persistence sonrasi)
#include "errors.c"
#include "properties.c"
#include "v2.c"
#include "play_kit.c"
#include "cinema.c" // ara sahne oynaticisi (Eksikler 8)
#include "vision.c" // renk korlugu, yuksek karsitlik, isaretler (Eksikler 19)
#include "cast_shadows.c" // isigin yere dusurdugu golgeler (Eksikler 19)
#include "relief.c" // normal haritali isik: gorselin kabartisi (Eksikler 19)
#include "debug_view.c" // cozumleme gorunumu: carpisma kutulari, alanlar, dusman gorusu (Eksikler 10)
#include "comfort.c" // oyuncu rahatligi: secenekler, gosterge, olum ekrani, imlec (Eksikler 9)
#include "gamepad.c" // oyun kolu -> tuslar (Eksikler 18)
#include "save_info.c" // kayit karti: oda, sure, not, kucuk resim
#include "screens.c"
#include "captions.c" // ses altyazisi (Eksikler 19)
#include "awards.c" // basarimlar (Eksikler 19)
#include "save_portable.c" // guncellenen oyunda kayit: ilerleme adlariyla (Eksikler 2b)
#include "recovery.c" // kaza kurtarma: cokme satirlari ve kaldigi yerden devam (Eksikler 3)
#include "metrics.c"
#include "../../platform/win32_d3d11.c" // D3D11 cizici (22.3)
