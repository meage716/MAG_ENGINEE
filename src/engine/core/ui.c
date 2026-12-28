// Hazir HUD: Game'de istek topla, dunyadan sonra ekran uzayinda ciz.
static bool MagUIConsumeClick(f32 x, f32 y, f32 w, f32 h);
static bool MagCombatMouse(f32* x, f32* y);
static bool MagCombatMouseAvailable(void);
static char mag_ui_title[49], mag_ui_status[49], mag_ui_hint[97];
static void MagBeginUI(void) {
    MagBeginWidgets();
    mag_ui_title[0] = mag_ui_status[0] = mag_ui_hint[0] = 0;
}
static void MagResetUI(void) {
    MagResetWidgets();
    mag_ui_accent = 0xBFA77A;
    MagBeginUI();
}
static void MagUIText(char* out, int capacity, const char* text) {
    MagUTF8Copy(out, (size_t)capacity, text);
}
void UIAccent(u32 color) {
    mag_ui_accent = color & 0xFFFFFF;
}
void MagUITitle(const char* text) {
    MagUIText(mag_ui_title, 49, text);
}
void MagUIStatus(const char* text) {
    MagUIText(mag_ui_status, 49, text);
}
void UIHint(const char* text) {
    MagUIText(mag_ui_hint, 97, text);
}
static void MagUIPanelBg(f32 x, f32 y, f32 w, f32 h, u32 bg) {
    Rect(x + 4, y + 6, w, h, 0x101419);
    Rect(x, y, w, h, 0x47505A);
    Rect(x + 1, y + 1, w - 2, h - 2, bg);
}
static void MagUIPanel(f32 x, f32 y, f32 w, f32 h) {
    MagUIPanelBg(x, y, w, h, 0x20272F);
}
// Motorun kendi cizdigi pencereler (27.5g): ayar dosyasinda
//   window_<ad> [hide] [x=N] [y=N] [w=N] [h=N] [color=RRGGBB] [text=RRGGBB] [image=@image.x] [off=satir,...] [size=1..4]
//               [accent=|border=|healthbar=|stamina=|staminabar=|weapon=|barbg=RRGGBB]
//               [dim=|slot=|select=|choice=|chosen=|locked=|shade=RRGGBB]
// ad: talk (konusma kutusu), say (Say kutusu), title (oda basligi), hint (ipucu satiri), inspect (incele yazisi),
// reader (belge okuyucu), combat (can ve silah paneli), inventory (motorun envanteri), mini (hazir mini oyunlar), hidden
// (saklaniyorsun), chase (kac), bark (ara laf baloncugu: yeri karakterin ustu, w en cok genislik), boss (yenildin / boss asamasi). x/y eksi: sagdan/alttan; w/h 0 ya da eksi: ekran boyundan o kadar az. Verilmeyen deger
// motorun eski yeri ve rengidir. image: dokuz dilimli kutu resmi (konusma kutusundaki gibi). Durum degil (ayar).
enum {
    MAG_WIN_TALK,
    MAG_WIN_SAY,
    MAG_WIN_TITLE,
    MAG_WIN_HINT,
    MAG_WIN_INSPECT,
    MAG_WIN_READER,
    MAG_WIN_COMBAT,
    MAG_WIN_INVENTORY,
    MAG_WIN_MINI,
    MAG_WIN_HIDDEN,
    MAG_WIN_CHASE,
    MAG_WIN_BARK,
    MAG_WIN_BOSS,
    MAG_WIN_NOTE, // Inspect / LookAt: inceleme kutusu (Eksikler 7)
    MAG_WIN_TIP, // Tip: tus istemi
    MAG_WIN_CAPTION, // ara sahne: alt yazi, secim, atla yazisi (Eksikler 8)
    MAG_WIN_CONFIRM, // ekran dugmesinin onay kutusu (Eksikler 9)
    MAG_WIN_SAVE, // kayit bildirimi: kaydediliyor, kaydedildi, yuklenemedi (Eksikler 17)
    MAG_WIN_HISTORY, // konusma gecmisi (Eksikler 18)
    MAG_WIN_SOUND, // ses altyazisi (Eksikler 19)
    MAG_WIN_AWARD, // basarim bildirimi (Eksikler 19)
    MAG_WINS
};
enum { MAG_OFF_KEYS = 8 }; // off=keys: konusma ve Say'de tus yazisi yerine yanip sonen isaret
static const char* mag_window_names[MAG_WINS] = {"talk",      "say",     "title",   "hint",  "inspect", "reader", "combat",
                                                 "inventory", "mini",    "hidden",  "chase", "bark",    "boss",   "note",
                                                 "tip",       "caption", "confirm", "save",  "history", "sound",  "award"};
// Parca renkleri. accent: cizgi, konusanin adi, isaretler; border: cerceve; healthbar..barbg can ve silah panelinin parcalari;
// dim: yardimci yazi, slot: ic kutu, select: secili satir, choice / chosen / locked: konusma secenekleri, shade: arka karartma.
enum {
    MAG_INK_ACCENT,
    MAG_INK_BORDER,
    MAG_INK_HEALTHBAR,
    MAG_INK_STAMINA,
    MAG_INK_STAMINABAR,
    MAG_INK_WEAPON,
    MAG_INK_BARBG,
    MAG_INK_DIM,
    MAG_INK_SLOT,
    MAG_INK_SELECT,
    MAG_INK_CHOICE,
    MAG_INK_CHOSEN,
    MAG_INK_LOCKED,
    MAG_INK_SHADE,
    MAG_INKS
};
static const char* const mag_window_inks[MAG_INKS] = {"accent", "border", "healthbar", "stamina", "staminabar",
                                                      "weapon", "barbg",  "dim",       "slot",    "select",
                                                      "choice", "chosen", "locked",    "shade"};
typedef struct {
    bool hide, has[4];
    f32 v[4]; // x y w h
    u32 color, text; // 0: verilmedi (siyah 1 yazilir)
    char image[64];
    u32 off; // kapali satirlar (off=ad,ad): combat health 1, stamina 2, weapon 4
    u32 ink[MAG_INKS]; // parca renkleri (MAG_INK_*; 0: motorun rengi, siyah 1 yazilir)
    int size; // combat, hidden, chase: yazi (ve cubuk) boyu 1..4 (0: verilmedi)
    char font[64]; // talk, say, note, tip: govde yazi tipi (@font.x)
    int pad; // talk, say, note: ic bosluk piksel 1..80 (0: verilmedi)
    int choices; // talk: secenekler 1 inside / 2 above (0: kutu alcaksa above)
} MagWindowLook;
static const char* const mag_window_parts[4] = {"health", "stamina", "weapon", "keys"};
static MagWindowLook mag_windows[MAG_WINS];
static int MagWindowId(const char* name) {
    for (int i = 0; i < MAG_WINS; ++i)
        if (!strcmp(name, mag_window_names[i])) return i;
    return -1;
}
static bool MagWindowHex(const char* s, u32* out) {
    if (strlen(s) != 6) return false;
    char* end = NULL;
    unsigned long v = strtoul(s, &end, 16);
    if (!end || *end) return false;
    *out = v ? (u32)v : 1;
    return true;
}
// "hide x=10 color=203040 ..." (kelimeler bosluklu). Gecersizse false.
static bool MagWindowParse(const char* text, MagWindowLook* out) {
    memset(out, 0, sizeof(*out));
    char copy[512];
    if (strlen(text) >= sizeof(copy)) return false;
    strcpy_s(copy, sizeof(copy), text);
    char* context = NULL;
    for (char* w = strtok_s(copy, " \t\r", &context); w; w = strtok_s(NULL, " \t\r", &context)) {
        static const char* keys[4] = {"x=", "y=", "w=", "h="};
        bool done = false;
        if (!strcmp(w, "hide")) out->hide = done = true;
        for (int k = 0; k < 4 && !done; ++k)
            if (!strncmp(w, keys[k], 2)) {
                char* end = NULL;
                long v = strtol(w + 2, &end, 10);
                if (!end || *end || end == w + 2 || v < -8192 || v > 8192) return false;
                out->has[k] = true, out->v[k] = (f32)v, done = true;
            }
        if (!done && !strncmp(w, "color=", 6))
            done = MagWindowHex(w + 6, &out->color);
        else if (!done && !strncmp(w, "text=", 5))
            done = MagWindowHex(w + 5, &out->text);
        else if (!done && !strncmp(w, "image=", 6) && w[6] == '@' && strlen(w + 6) < sizeof(out->image))
            strcpy_s(out->image, sizeof(out->image), w + 6), done = true;
        else if (!done && !strncmp(w, "font=", 5) && w[5] == '@' && strlen(w + 5) < sizeof(out->font))
            strcpy_s(out->font, sizeof(out->font), w + 5), done = true;
        else if (!done && !strcmp(w, "choices=inside"))
            out->choices = 1, done = true;
        else if (!done && !strcmp(w, "choices=above"))
            out->choices = 2, done = true;
        else if (!done && !strncmp(w, "pad=", 4)) {
            char* end = NULL;
            long v = strtol(w + 4, &end, 10);
            if (!end || *end || v < 1 || v > 80) return false;
            out->pad = (int)v, done = true;
        } else if (!done && !strncmp(w, "off=", 4)) { // off=health,stamina,weapon,keys
            char* part = w + 4;
            done = *part != 0;
            while (done && *part) {
                char* comma = strchr(part, ',');
                size_t n = comma ? (size_t)(comma - part) : strlen(part);
                int bit = -1;
                for (int k = 0; k < 4; ++k)
                    if (strlen(mag_window_parts[k]) == n && !strncmp(part, mag_window_parts[k], n)) bit = k;
                if (bit < 0)
                    done = false;
                else
                    out->off |= 1u << bit;
                part += n + (comma ? 1 : 0);
            }
        } else if (!done && !strncmp(w, "size=", 5) && w[5] >= '1' && w[5] <= '4' && !w[6])
            out->size = w[5] - '0', done = true;
        for (int k = 0; k < MAG_INKS && !done; ++k) {
            size_t n = strlen(mag_window_inks[k]);
            if (!strncmp(w, mag_window_inks[k], n) && w[n] == '=') done = MagWindowHex(w + n + 1, &out->ink[k]);
        }
        if (!done) return false;
    }
    return true;
}
// Pencerenin yeri (varsayilanlar yerinde verilir). Donus: gorunur mu.
static bool MagWindowRect(int id, f32* x, f32* y, f32* w, f32* h) {
    const MagWindowLook* l = &mag_windows[id];
    f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    if (l->has[0]) *x = l->v[0] < 0 ? W + l->v[0] : l->v[0];
    if (l->has[1]) *y = l->v[1] < 0 ? H + l->v[1] : l->v[1];
    if (l->has[2]) *w = l->v[2] <= 0 ? W + l->v[2] : l->v[2];
    if (l->has[3]) *h = l->v[3] <= 0 ? H + l->v[3] : l->v[3];
    return !l->hide;
}
static u32 MagWindowInk(int id, u32 fallback) {
    return mag_windows[id].text ? mag_windows[id].text : fallback;
}
static u32 MagWindowPart(int id, int ink, u32 fallback) { // parca rengi (MAG_INK_*)
    return mag_windows[id].ink[ink] ? mag_windows[id].ink[ink] : fallback;
}
static bool MagPresentSkin(const char* ref, f32 x, f32 y, f32 w, f32 h); // presentation.c (dokuz dilim)
// Cerceve: resim verildiyse dokuz dilim (donus true), yoksa panel (renk verildiyse o renk).
static bool MagWindowFrame(int id, f32 x, f32 y, f32 w, f32 h, u32 bg) {
    const MagWindowLook* l = &mag_windows[id];
    if (l->image[0] && MagPresentSkin(l->image, x, y, w, h)) return true;
    MagUIPanelBg(x, y, w, h, l->color ? l->color : bg);
    if (l->ink[MAG_INK_BORDER]) { // kendi cerceve rengi: ic zemin ayni
        Rect(x, y, w, h, l->ink[MAG_INK_BORDER]);
        Rect(x + 1, y + 1, w - 2, h - 2, l->color ? l->color : bg);
    }
    return false;
}
// Golgesiz bildirim kutusu (saklaniyorsun, kac): resim, kendi rengi ya da bg; border verildiyse ince cerceve.
static void MagWindowPlate(int id, f32 x, f32 y, f32 w, f32 h, u32 bg) {
    const MagWindowLook* l = &mag_windows[id];
    if (l->image[0] && MagPresentSkin(l->image, x, y, w, h)) return;
    if (l->ink[MAG_INK_BORDER]) Rect(x - 1, y - 1, w + 2, h + 2, l->ink[MAG_INK_BORDER]);
    Rect(x, y, w, h, l->color ? l->color : bg);
}
// Pencerenin icindeki motor yazisi: cizilir ve tiklanabilir kutusu kaydedilir (UI rolu: yaziya tikla, sagda duzenle).
static void MagWindowText(int id, int msg, f32 x, f32 y, u32 color, const char* text) {
    Text(x, y, color, text);
    MagUiHitAdd(4, msg, id, 0, x, y, fmaxf(24, (f32)TextWidth(text)), (f32)MagFontLine(MagFontCurrent()));
}

static void MagDrawUI(void) {
    const char* title = mag_ui_title[0] ? mag_ui_title : mag_room_title;
    f32 x = 24, y = 24, w = 620, h = 80;
    if ((title[0] || mag_ui_status[0]) && !(mag_talk_look.big && (Talking() || TalkActive())) && // buyuk portre ustte (25.7d)
        MagWindowRect(MAG_WIN_TITLE, &x, &y, &w, &h)) {
        MagUiHitAdd(2, MAG_WIN_TITLE, -1, -1, x, y, w, h);
        if (!MagWindowFrame(MAG_WIN_TITLE, x, y, w, h, 0x20272F))
            Rect(x, y, 3, h, MagWindowPart(MAG_WIN_TITLE, MAG_INK_ACCENT, mag_ui_accent));
        Text(x + 20, y + 18, MagWindowInk(MAG_WIN_TITLE, 0xEBE9E3), title);
        Text(x + 20, y + 50, MagWindowPart(MAG_WIN_TITLE, MAG_INK_ACCENT, mag_ui_accent), mag_ui_status);
    }
    x = 24, y = (f32)mag_view_h - 56, w = (f32)mag_view_w - 48, h = 36;
    if (mag_ui_hint[0] && !Talking() && MagWindowRect(MAG_WIN_HINT, &x, &y, &w, &h)) {
        MagUiHitAdd(2, MAG_WIN_HINT, -1, -1, x, y, w, h);
        MagWindowFrame(MAG_WIN_HINT, x, y, w, h, 0x20272F);
        Text(x + 16, y + 12, MagWindowInk(MAG_WIN_HINT, 0xADB5BC), mag_ui_hint);
    }
}
