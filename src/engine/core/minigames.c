// Hazir mini oyunlar: sabit kapasite, tek etkin oturum.
// Ortak sozlesme (21.6b): her tur ayni yasam dongusunu izler. Baslat: MiniStart / oda kaydi mini / MiniTask. Bitir: kendi
// kurali ya da MiniFinish(id, kazandi). Vazgec: P (INPUT_MENU) ya da MiniCancel. Sonuc: MiniStatus / MiniResult; oda kaydinda
// done (kazanildi), fail (kaybedildi), cancel (vazgecildi) olaylari. Kayit: mini oyun surerken alinan kayit yuklenince mini
// oyun ayni yerden surer; kazanilan mini oyun kayitta kilitli kalir. MINI_CUSTOM: veride "event Ad" fonksiyonu mini oyun suresince her karede calisir
// (dunya durur, cizimi kendisi yapar, MiniFinish ile biter).
#include <stdlib.h>
#define MAG_MINI_LIMIT 64
typedef struct {
    bool defined;
    MagMiniType type;
    int difficulty, result;
    f32 seconds;
    char left[4][33], right[4][33];
    int rows;
    char event[48];
} MagMini;
static MagMini mag_minis[MAG_MINI_LIMIT];
static int mag_mini = -1, mag_mini_tries, mag_mini_cursor, mag_mini_wheels[3];
static unsigned mag_mini_marks;
static f32 mag_mini_remaining, mag_mini_position;
static bool MagMiniValid(int id) {
    return id >= 0 && id < MAG_MINI_LIMIT && mag_minis[id].defined;
}
static void MagResetMinis(void) {
    memset(mag_minis, 0, sizeof(mag_minis));
    mag_mini = -1;
}
bool MiniActive(void) {
    return mag_mini >= 0;
}
bool MiniGame(int id, MagMiniType type) {
    if (id < 0 || id >= MAG_MINI_LIMIT || type < MINI_LOCK || type > MINI_CUSTOM || MiniActive()) return false;
    if (mag_minis[id].defined) return mag_minis[id].type == type;
    mag_minis[id].defined = true;
    mag_minis[id].type = type;
    mag_minis[id].difficulty = 1;
    return true;
}
bool MiniDifficulty(int id, int level) {
    if (!MagMiniValid(id) || MiniActive() || level < 1 || level > 5) return false;
    mag_minis[id].difficulty = level;
    return true;
}
bool MiniTime(int id, int milliseconds) {
    if (!MagMiniValid(id) || MiniActive() || milliseconds < 0 || milliseconds > 3600000) return false;
    mag_minis[id].seconds = (f32)milliseconds / 1000.0f;
    return true;
}
static int MagMiniParse(const char* text, char rows[4][33]) {
    if (!text || !text[0]) return 0;
    int row = 0, col = 0;
    for (int i = 0; i < 133 && text[i]; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n') {
            if (!col || row == 3) return 0;
            rows[row++][col] = 0;
            col = 0;
            continue;
        }
        if (col == 32) return 0;
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '/')) return 0;
        rows[row][col++] = (char)c;
    }
    if (!col) return 0;
    rows[row][col] = 0;
    return row + 1;
}
bool MiniDocuments(int id, const char* left, const char* right) {
    if (!MagMiniValid(id) || MiniActive() || mag_minis[id].type != MINI_DOCUMENTS) return false;
    char a[4][33] = {{0}}, b[4][33] = {{0}};
    int rows = MagMiniParse(left, a);
    if (!rows || MagMiniParse(right, b) != rows) return false;
    memcpy(mag_minis[id].left, a, sizeof(a));
    memcpy(mag_minis[id].right, b, sizeof(b));
    mag_minis[id].rows = rows;
    return true;
}
bool MiniStart(int id) {
    if (!MagMiniValid(id) || MiniActive() || Talking() || MagTransitioning() || mag_room_pending) return false;
    MagMini* m = &mag_minis[id];
    if (m->result || (m->type == MINI_DOCUMENTS && !m->rows) || (m->type == MINI_CUSTOM && !m->event[0])) return false;
    mag_mini = id;
    m->result = 0;
    mag_mini_remaining = m->seconds;
    mag_mini_tries = 6 - m->difficulty;
    mag_mini_cursor = 0;
    mag_mini_marks = 0;
    mag_mini_position = 0;
    for (int i = 0; i < 3; ++i) mag_mini_wheels[i] = 0;
    return true;
}
static bool MagMiniResult(int id, int result) {
    if (!MagMiniValid(id) || mag_minis[id].result != result) return false;
    mag_minis[id].result = 0;
    return true;
}
bool MagMiniWon(int id) {
    return MagMiniResult(id, 1);
}
bool MagMiniFailed(int id) {
    return MagMiniResult(id, 2);
}
bool MagMiniCancelled(int id) {
    return MagMiniResult(id, 3);
}
static void MagMiniFinish(int result) {
    mag_minis[mag_mini].result = result;
    mag_mini = -1;
}
bool MiniFinish(int id, bool won) {
    if (!MiniActive() || mag_mini != id) return false;
    MagMiniFinish(won ? 1 : 2);
    return true;
}
int MiniCurrent(void) {
    return mag_mini;
}
bool MiniEvent(int id, const char* name) {
    if (!MagMiniValid(id) || MiniActive() || mag_minis[id].type != MINI_CUSTOM || !name || !name[0] ||
        strlen(name) >= sizeof(mag_minis[id].event))
        return false;
    strcpy_s(mag_minis[id].event, sizeof(mag_minis[id].event), name);
    return true;
}
static int MagMiniTarget(int wheel) {
    return (mag_minis[mag_mini].difficulty + wheel * 2) % 8;
}
static void MagTickMini(f32 dt) {
    if (!MiniActive()) return;
    MagMini* m = &mag_minis[mag_mini];
    if (MagKeyPressed((MagKey)BoundKey(INPUT_MENU))) {
        MagMiniFinish(3);
        return;
    }
    if (m->seconds > 0) {
        mag_mini_remaining -= dt;
        if (mag_mini_remaining <= 0) {
            MagMiniFinish(2);
            return;
        }
    }
    if (m->type == MINI_CUSTOM) return; // kurali kendi olay fonksiyonu isletir (game_api.c)
    if (m->type == MINI_LOCK) {
        mag_mini_position = Clamp(mag_mini_position + Axis(KEY_A, KEY_D) * 35 * fminf(dt, 0.05f), 0, 100);
    } else if (m->type == MINI_ALIGN) {
        if (MagKeyPressed(KEY_A)) mag_mini_cursor = (mag_mini_cursor + 2) % 3;
        if (MagKeyPressed(KEY_D)) mag_mini_cursor = (mag_mini_cursor + 1) % 3;
        if (MagKeyPressed(KEY_W)) mag_mini_wheels[mag_mini_cursor] = (mag_mini_wheels[mag_mini_cursor] + 1) % 8;
        if (MagKeyPressed(KEY_S)) mag_mini_wheels[mag_mini_cursor] = (mag_mini_wheels[mag_mini_cursor] + 7) % 8;
    } else {
        if (MagKeyPressed(KEY_W)) mag_mini_cursor = (mag_mini_cursor + m->rows - 1) % m->rows;
        if (MagKeyPressed(KEY_S)) mag_mini_cursor = (mag_mini_cursor + 1) % m->rows;
        if (MagKeyPressed(KEY_SPACE)) mag_mini_marks ^= 1u << mag_mini_cursor;
    }
    if (MagKeyPressed(KEY_E)) {
        bool won = true;
        if (m->type == MINI_LOCK)
            won = fabsf(mag_mini_position - (35 + 7 * m->difficulty)) <= 12 - 2 * m->difficulty;
        else if (m->type == MINI_ALIGN) {
            for (int i = 0; i < 3; ++i)
                if (mag_mini_wheels[i] != MagMiniTarget(i)) won = false;
        } else {
            for (int i = 0; i < m->rows; ++i)
                if (((mag_mini_marks >> i) & 1u) != (unsigned)(strcmp(m->left[i], m->right[i]) != 0)) won = false;
        }
        if (won)
            MagMiniFinish(1);
        else if (--mag_mini_tries == 0)
            MagMiniFinish(2);
    }
}
// Pencerenin yeri (window_mini): varsayilan 1040x480; ekrana sigmiyorsa kuculur. Gizlenemez (dunya durur).
static MagUiHit MagMiniPlace(void) {
    const f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    MagUiHit r = {0};
    r.w = fminf(1040, W - 16), r.h = fminf(480, H - 72);
    r.x = fmaxf(8, (W - r.w) * 0.5f), r.y = fmaxf(0, fminf(120, H - 64 - r.h));
    (void)MagWindowRect(MAG_WIN_MINI, &r.x, &r.y, &r.w, &r.h);
    r.w = fmaxf(r.w, 560), r.h = fmaxf(r.h, 400);
    return r;
}
// Mini oyunun gorunen hali: oyunda etkin oturumdan, editorun UI rolunde ornek degerlerden doldurulur.
typedef struct {
    int type, difficulty, tries, seconds; // seconds < 0: suresiz
    int cursor, wheels[3], targets[3], rows;
    unsigned marks;
    f32 position; // kilit: 0..100
    const char *left[4], *right[4];
} MagMiniView;
static void MagDrawMiniView(const MagMiniView* v) {
    const int id = MAG_WIN_MINI;
    const u32 accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent), ink = MagWindowInk(id, 0xEBE9E3),
              dim = MagWindowPart(id, MAG_INK_DIM, 0xADB5BC), line = MagWindowPart(id, MAG_INK_BORDER, 0x47505A),
              slot = MagWindowPart(id, MAG_INK_SLOT, 0x171E25);
    const MagUiHit r = MagMiniPlace();
    const f32 x = r.x, y = r.y, foot_y = (f32)mag_view_h - 56, foot_w = (f32)mag_view_w - 48;
    if (v->type != MINI_CUSTOM) { // kendi mini oyununun ekranini olay fonksiyonu cizer
        static const MagMessage titles[] = {MSG_MINI_TITLE_LOCK, MSG_MINI_TITLE_COMPARE, MSG_MINI_TITLE_ALIGN};
        char status[MAG_TEXT_CUSTOM_BYTES + 32];
        MagWindowFrame(id, x, y, r.w, r.h, 0x20272F);
        MagUiHitAdd(2, id, -1, -1, x, y, r.w, r.h);
        MagWindowText(id, titles[v->type], x + 28, y + 24, accent, MagText(titles[v->type]));
        if (v->seconds >= 0)
            (void)snprintf(status, sizeof(status), MagText(MSG_MINI_STATUS), v->tries, v->seconds);
        else
            (void)snprintf(status, sizeof(status), MagText(MSG_MINI_STATUS_FREE), v->tries);
        MagWindowText(id, v->seconds >= 0 ? MSG_MINI_STATUS : MSG_MINI_STATUS_FREE, x + 28, y + 56, dim, status);
        if (v->type == MINI_LOCK) {
            const f32 bar = r.w - 160;
            MagWindowText(id, MSG_MINI_ANGLE, x + 28, y + 110, ink, MagText(MSG_MINI_ANGLE));
            Rect(x + 80, y + 200, bar, 8, line);
            Rect(x + 80 + v->position * bar / 100, y + 186, 4, 36, accent);
            f32 proximity = 1 - fabsf(v->position - (f32)(35 + 7 * v->difficulty)) / 100;
            Rect(x + 80, y + 280, bar, 20, slot);
            Rect(x + 80, y + 280, bar * proximity, 20, accent);
            MagWindowText(id, MSG_MINI_FEEL, x + 80, y + 320, dim, MagText(MSG_MINI_FEEL));
        } else if (v->type == MINI_ALIGN) {
            const f32 step = (r.w - 320) / 3, left = x + 160 * r.w / 1040;
            MagWindowText(id, MSG_MINI_PIECE, x + 28, y + 110, ink, MagText(MSG_MINI_PIECE));
            for (int i = 0; i < 3; ++i) {
                const f32 wx = left + (f32)i * step, ww = fminf(160, step - 8);
                Rect(wx, y + 180, ww, 140, i == v->cursor ? accent : line);
                Rect(wx + 2, y + 182, ww - 4, 136, slot);
                char value[MAG_TEXT_CUSTOM_BYTES + 32];
                (void)snprintf(value, sizeof(value), MagText(MSG_MINI_WHEEL), v->wheels[i], v->targets[i]);
                MagWindowText(id, MSG_MINI_WHEEL, wx + 46, y + 240, ink, value);
            }
            MagWindowText(id, MSG_MINI_TARGET, left, y + 350, dim, MagText(MSG_MINI_TARGET));
        } else {
            MagWindowText(id, MSG_MINI_MARK, x + 28, y + 104, dim, MagText(MSG_MINI_MARK));
            for (int i = 0; i < v->rows; ++i) {
                f32 ry = y + 152 + (f32)i * 52.0f;
                Rect(x + 24, ry - 8, r.w - 48, 44, i == v->cursor ? MagWindowPart(id, MAG_INK_SELECT, 0x39434D) : slot);
                Text(x + 32, ry, accent, (v->marks & (1u << i)) ? "X" : "-");
                Text(x + 64, ry, ink, v->left[i]);
                Text(x + 550 * r.w / 1040, ry, ink, v->right[i]);
            }
        }
        MagWindowText(id, MSG_MINI_CONFIRM, x + 28, y + r.h - 44, accent, MagText(MSG_MINI_CONFIRM));
    }
    MagWindowFrame(id, 24, foot_y, foot_w, 36, 0x20272F); // alt satir: dunya durdu
    MagUiHitAdd(2, id, -1, -1, 24, foot_y, foot_w, 36);
    MagWindowText(id, MSG_MINI_PAUSED, 40, foot_y + 12, dim, MagText(MSG_MINI_PAUSED));
}
static void MagDrawMini(void) {
    if (!MiniActive()) return;
    const MagMini* m = &mag_minis[mag_mini];
    MagMiniView v = {.type = m->type,
                     .difficulty = m->difficulty,
                     .tries = mag_mini_tries,
                     .cursor = mag_mini_cursor,
                     .seconds = m->seconds > 0 ? (int)ceilf(mag_mini_remaining) : -1,
                     .rows = m->rows,
                     .marks = mag_mini_marks,
                     .position = mag_mini_position};
    for (int i = 0; i < 3; ++i) v.wheels[i] = mag_mini_wheels[i], v.targets[i] = MagMiniTarget(i);
    for (int i = 0; i < 4; ++i) v.left[i] = m->left[i], v.right[i] = m->right[i];
    MagDrawMiniView(&v);
}
