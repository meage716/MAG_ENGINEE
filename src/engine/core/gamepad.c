// Oyun kolu (Eksikler 18): platform kolun durumunu verir (Engine_PadInput; Windows'ta win32_pad.c, XInput), burada klavye ve
// fare tuslarina cevrilir. Oyun, kayit, geri sarma ve botlar yalniz tuslari gorur. Dugme -> eylem eslemesi ayar dosyasindan
// (pad_<dugme> eylem|yetenek|tus|none); eylem oyuncunun kendi tus secimini izler (BoundKey). Ekranda, konusmada ve mini
// oyunda dugmeler sabittir: A sec, B geri. Son kullanilan aygit kolsa tus istemleri kolun dugmesini yazar. Durum degildir.
static struct {
    bool on, used; // takili; oyuncu su an kolu kullaniyor
    bool held[KEY_COUNT], mine[KEY_COUNT]; // kolun bastigi tuslar; mine: basildi kenari bizden
    bool pulse; // kol cikti: duraklatma tusu bir kare basili
    f32 repeat[4]; // ekranda basili tutulan yon (sn)
    f32 aim_x, aim_y; // son nisan yonu
    f32 real_x, real_y; // platformun verdigi fare
} mag_pad;
static const char* const mag_pad_labels[MAG_PAD_BUTTONS] = {"A",    "B",     "X",  "Y",  "LB", "RB", "LT", "RT",
                                                            "BACK", "START", "LS", "RS", "",   "",   "",   ""};
static int MagPadKey(int button) { // oyunda dugmenin tusu; -1 yok
    const char* word = mag_ui_config.pad[button][0] ? mag_ui_config.pad[button] : mag_pad_defaults[button];
    if (!strcmp(word, "none")) return -1;
    if (!strncmp(word, "ability", 7) && word[7] >= '1' && word[7] <= '8' && !word[8]) {
        const int a = word[7] - '1';
        return a < mag_project.ability_count ? BoundKey(INPUT_LEFT + MAG_ABILITY_SLOT + a) : -1;
    }
    return MagTokenKey(word);
}
static bool MagPadMenu(void) {
    return UIHasFocus() || mag_inventory_open || TalkActive() || mag_dialog[0];
}
// Tusun kol uzerindeki adi (kol kullanilmiyorsa NULL).
static const char* MagPadLabel(int key) {
    if (!mag_pad.used || key < 0) return NULL;
    if (TalkActive() && key == mag_flow_config.history_key) return "Y";
    if (TalkActive() && key == mag_flow_config.skip_key) return "B";
    for (int i = 0; i < MAG_PAD_BUTTONS; ++i)
        if (mag_pad_labels[i][0] && MagPadKey(i) == key) return mag_pad_labels[i];
    return key == KEY_ENTER || key == KEY_SPACE ? "A" : NULL;
}
static bool MagPadUsed(void) {
    return mag_pad.used;
}
bool Engine_PadHolds(int key) {
    return key >= 0 && key < KEY_COUNT && mag_pad.held[key];
}
static void MagPadPress(GameInput* in, int key, bool down) {
    if (down && !in->keys[key].is_down) mag_pad.mine[key] = true;
    if (key == KEY_MOUSE_LEFT)
        Engine_SetMouseLeft(in, down);
    else
        Engine_SetButton(&in->keys[key], down);
}
// Oyuncunun ortasi ekranda; nisan yonunde ileride bir nokta (fareyle nisan alan oyun kolla da oynansin).
static void MagPadAim(GameInput* in, const EnginePad* pad) {
    const f32 r = sqrtf(pad->rx * pad->rx + pad->ry * pad->ry), l = sqrtf(pad->lx * pad->lx + pad->ly * pad->ly);
    if (r > 0.35f)
        mag_pad.aim_x = pad->rx / r, mag_pad.aim_y = pad->ry / r;
    else if (l > 0.35f)
        mag_pad.aim_x = pad->lx / l, mag_pad.aim_y = pad->ly / l;
    if (mag_pad.aim_x == 0 && mag_pad.aim_y == 0) mag_pad.aim_y = 1;
    if (!mag_player.active) return;
    const f32 zoom = MagCameraZoom(), far_away = fminf((f32)mag_view_w, (f32)mag_view_h) * 0.25f;
    const f32 x = (mag_player.x + mag_player.width * 0.5f - MagRenderCameraX()) * zoom + mag_pad.aim_x * far_away,
              y = (mag_player.y + mag_player.height * 0.5f - MagRenderCameraY()) * zoom + mag_pad.aim_y * far_away;
    in->mouse_x = Clamp(x, 0, (f32)mag_view_w - 1);
    in->mouse_y = Clamp(y, 0, (f32)mag_view_h - 1);
    in->mouse_inside = true;
}
// Her karede, klavye ve fareden sonra, oyun adimindan once. pad NULL ya da takili degil: kolun tuslari birakilir.
void Engine_PadInput(GameInput* in, const EnginePad* pad, f32 dt) {
    if (!in || !mag_started) return;
    if (!isfinite(dt) || dt < 0) dt = 0;
    bool other = fabsf(in->mouse_x - mag_pad.real_x) > 4 || fabsf(in->mouse_y - mag_pad.real_y) > 4;
    for (int k = 0; k < KEY_COUNT; ++k) {
        if (in->keys[k].pressed && !mag_pad.held[k] && !mag_pad.mine[k]) other = true;
        if (!in->keys[k].pressed && !mag_pad.held[k]) mag_pad.mine[k] = false;
    }
    mag_pad.real_x = in->mouse_x, mag_pad.real_y = in->mouse_y;
    if (other) mag_pad.used = false; // klavye ya da fare: istemler yeniden klavye tuslarini yazar
    bool down[KEY_COUNT] = {0};
    in->move_percent = in->move_angle = 0;
    const bool plugged = pad && pad->connected && !mag_ui_config.pad_off, menu = MagPadMenu(), mini = MiniActive();
    bool pulse = false;
    if (plugged) {
        const f32 size = sqrtf(pad->lx * pad->lx + pad->ly * pad->ly);
        unsigned b = pad->buttons;
        if (pad->lt > 0.35f) b |= 1u << MAG_PAD_LT;
        if (pad->rt > 0.35f) b |= 1u << MAG_PAD_RT;
        bool way[4]; // sol, sag, yukari, asagi: sekiz yon
        way[0] = (size > 0.3f && pad->lx < -0.38f * size) || (b >> MAG_PAD_LEFT & 1);
        way[1] = (size > 0.3f && pad->lx > 0.38f * size) || (b >> MAG_PAD_RIGHT & 1);
        way[2] = (size > 0.3f && pad->ly < -0.38f * size) || (b >> MAG_PAD_UP & 1);
        way[3] = (size > 0.3f && pad->ly > 0.38f * size) || (b >> MAG_PAD_DOWN & 1);
        if (b || size > 0.3f || fabsf(pad->rx) > 0.4f || fabsf(pad->ry) > 0.4f) mag_pad.used = true;
        if (menu && !mini) { // ekran ve konusma: A sec, B geri (konusmada hizli gec), Y gecmis, yonler ok tuslari
            static const int arrows[4] = {KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN};
            for (int i = 0; i < 4; ++i) {
                bool on = way[i];
                mag_pad.repeat[i] = on ? mag_pad.repeat[i] + dt : 0;
                if (mag_pad.repeat[i] > 0.42f) mag_pad.repeat[i] -= 0.11f, on = false; // basili tutunca listede ilerler
                down[arrows[i]] = on;
            }
            const bool talk = TalkActive() && !UIHasFocus();
            const int back = !talk ? KEY_ESCAPE : mag_flow_config.skip_key >= 0 ? mag_flow_config.skip_key : KEY_ESCAPE;
            down[KEY_E] = b >> MAG_PAD_A & 1;
            if (b >> MAG_PAD_B & 1) down[back] = true;
            if (b >> MAG_PAD_START & 1) down[KEY_ESCAPE] = true;
            if (b >> MAG_PAD_RB & 1) down[KEY_TAB] = true;
            if ((b >> MAG_PAD_Y & 1) && TalkActive() && mag_flow_config.history_key >= 0)
                down[mag_flow_config.history_key] = true;
        } else {
            for (int i = 0; i < 4; ++i) {
                const int key = mini ? (i == 0 ? KEY_A : i == 1 ? KEY_D : i == 2 ? KEY_W : KEY_S) : BoundKey(INPUT_LEFT + i);
                if (way[i] && key >= 0) down[key] = true;
                mag_pad.repeat[i] = 0;
            }
            if (!mini && size > 0.3f && !(b >> MAG_PAD_UP & 15)) { // cubuk ne kadar itilirse o kadar hizli, tam itilen yone
                const f32 push = Clamp((size - 0.3f) / 0.6f, 0, 1);
                in->move_percent = (u32)(7 + (int)(push * 13 + 0.5f)) * 5; // 35..100, beser
                in->move_angle = (u32)((int)(atan2f(pad->ly, pad->lx) * 57.29578f + 360.5f) % 360);
            }
            for (int i = 0; i < MAG_PAD_UP; ++i) {
                int key = MagPadKey(i);
                if (mini) key = i == MAG_PAD_A ? KEY_E : i == MAG_PAD_X ? KEY_SPACE : i == MAG_PAD_B ? BoundKey(INPUT_MENU) : key;
                if (key >= 0 && key < KEY_COUNT && (b >> i & 1)) down[key] = true;
            }
        }
    } else {
        // Kol cikti: oyun kendi duraklatma ekranini acar (baslangic ekraninda ya da konusmada gerek yok).
        pulse = mag_pad.on && mag_pad.used && pad && !menu && !mini && Engine_EscapeUsed();
        mag_pad.used = mag_pad.used && !mag_pad.on;
        memset(mag_pad.repeat, 0, sizeof(mag_pad.repeat));
    }
    mag_pad.on = plugged;
    if (pulse) down[KEY_ESCAPE] = true;
    if (mag_pad.used) {
        if (menu || mini)
            in->mouse_inside = false; // ekranda odak kolda: duran fare satir secmesin
        else
            MagPadAim(in, pad);
    }
    for (int k = 0; k < KEY_COUNT; ++k) {
        if (down[k] == mag_pad.held[k]) continue;
        mag_pad.held[k] = down[k];
        MagPadPress(in, k, down[k]);
    }
    mag_pad.pulse = pulse;
}
static int MagStickPush(int* angle) {
    if (!mag_input || !mag_input->move_percent) return 0;
    if (angle) *angle = (int)mag_input->move_angle;
    return (int)mag_input->move_percent;
}
// Titresim 0..1: isabet, hasar ve ara sahnenin sarsintisi; oyuncunun OPTION.rumble secenegiyle.
f32 Engine_PadRumble(void) {
    if (!mag_started || !mag_pad.used || UIHasFocus()) return 0;
    f32 k = mag_hud.hurt * 0.9f;
    if (mag_hit_pulse > 0 && mag_hit_pulse_length > 0)
        k = fmaxf(k, (f32)mag_hit_feel * 0.2f * mag_hit_pulse / mag_hit_pulse_length);
    const int ms = MagCineMs();
    if (mag_cinema.asset && mag_cinema.shake && ms < mag_cinema.shake_end)
        k = fmaxf(k, fminf(0.8f, (f32)mag_cinema.shake * 0.06f));
    return fminf(1, k) * (f32)mag_options[OPTION_RUMBLE] / 100.0f;
}
