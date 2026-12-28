// Surumlu ayar semasi: editor ve dil icin dosyadan bagimsiz dogrulama siniri.
enum {
    MAG_SET_SCALE,
    MAG_SET_WALK,
    MAG_SET_RUN,
    MAG_SET_COLOR,
    MAG_SET_ACCENT,
    MAG_SET_FADE,
    MAG_SET_FEEL,
    MAG_SET_CAMERA,
    MAG_SET_AIM,
    MAG_SET_TEXT,
    MAG_SET_PIXEL,
    MAG_SET_VIGNETTE,
    MAG_SET_GRAIN,
    MAG_SET_UPSCALE,
    MAG_SET_NOISE,
    MAG_SET_ART,
    MAG_SET_PORTRAIT,
    MAG_SET_VOL_EFFECTS,
    MAG_SET_VOL_MUSIC,
    MAG_SET_VOL_AMBIENCE,
    MAG_SET_VOL_UI,
    MAG_SET_ART_SCALE,
    MAG_SET_HURT_GUARD,
    MAG_SET_FALL_DAMAGE,
    MAG_SET_BOSS_STUN,
    MAG_SET_STUN_AGAIN,
    MAG_SET_TIP_TIME,
    MAG_SET_DEATH_DELAY,
    MAG_SET_HUD_CALM,
    MAG_SET_PLAYER_PALETTE,
    MAG_SET_COUNT
};
typedef struct {
    const char* name;
    f32 minimum, maximum;
} MagSettingSpec;
static const MagSettingSpec mag_setting_specs[MAG_SET_COUNT] = {
    {"player_scale", 0.25f, 8},
    {"walk_speed", 0, 10000},
    {"run_speed", 0, 10000},
    {"player_color", 0, 16777215},
    {"ui_accent", 0, 16777215},
    {"room_fade", 0, 2},
    {"hit_feel", 0, 3},
    {"hit_camera", 0, 1},
    {"aim_mouse", 0, 1},
    {"text_speed", 0, 1000},
    {"pixel", 1, 8},
    {"vignette", 0, 100},
    {"grain", 0, 100},
    {"upscale", 0, 1}, // vignette/grain yuzde (23.1) // gorunum (22.4a)
    {"run_noise", 0, 4000}, // kosan oyuncunun ses yaricapi (22.5a)
    {"art", 0, 1}, // 25.7: pixel (en yakin piksel) | painted (boyali: yumusak olcekleme)
    {"portrait", 0, 1}, // 25.7c: small (yazinin yaninda) | big (kutunun ustunde, gorsel roman gibi)
    {"volume_effects", 0, 100},
    {"volume_music", 0, 100},
    {"volume_ambience", 0, 100},
    {"volume_ui", 0, 100}, // 25.7e: karistiricinin varsayilani (yuzde)
    {"art_scale", 1, 4}, // dunya pikseli / sanat pikseli (oda gorselleri, native animasyon; varsayilan 2)
    {"hurt_guard", 0, 5000}, // hasardan sonra dokunulmazlik ms (varsayilan 500); verilince oyuncu yanip soner
    {"fall_damage", 0, 1000000}, // Eksikler 4: cukura dusunce alinan hasar (varsayilan 10)
    {"boss_stun", 0, 100}, // Eksikler 6: bosslarda sersemletme suresinin yuzdesi (varsayilan 100)
    {"stun_again", 0, 60000}, // Eksikler 6: bu ms icinde ikinci sersemletme yari surer (varsayilan 0: hep tam)
    {"tip_time", 500, 60000}, // Eksikler 7: tus isteminin ekranda kalma suresi ms (varsayilan 5000)
    {"death_delay", 0, 20000}, // Eksikler 9: olumden sonra 'death' ekraninin acilmasina kadar ms (varsayilan 1500)
    {"hud_calm", 500, 60000}, // Eksikler 9: hud_show fight: hareket bitince gosterge bu kadar ms sonra solar (varsayilan 4000)
    {"player_palette", 0, 255} // 28.4: oyuncunun paleti (0: cizimin kendi renkleri)
};
typedef struct {
    f32 values[MAG_SET_COUNT];
    unsigned present;
    char parent[256], font[64], language[16], menu[64], pause[64], map[64], hud[64], grade[64], transition[16], box[64],
        name_box[64], player_anim[64], fall_sound[64], journal[72];
    int save_anywhere, director, combat_hud, playtest, talk_cancel;
    int res_w, res_h; // oyunun ic cozunurlugu (resolution 960x540); platform oyun acilmadan okur
    MagWindowLook windows[MAG_WINS]; // 27.5g motor pencereleri (ui.c)
    unsigned window_set;
    struct {
        short id;
        char text[MAG_TEXT_CUSTOM_BYTES];
    } texts[MSG_COUNT]; // motor yazilari: text KIMLIK metin (translation.c)
    int text_count;
    struct { // Eksikler 9 (comfort.h)
        char sound[4][64], death[64], cursor[64], cursor_ui[64], cursor_alt[64], alt_when[64], profile[49];
        int hud_show, open_count, set; // hud_show: MAG_HUD_* + 1
        int autosave, see_through, light_walls, sound_walls, cast_shadows; // + 1
        char pad[MAG_PAD_BUTTONS][48];
        int gamepad; // 1 kapali, 2 acik
        int talk_key[3]; // history_key, auto_key, skip_key: tus + 2 (1: none, 0: verilmedi)
        u32 hurt;
        struct {
            int key;
            char ref[64];
        } open[MAG_OPEN_KEYS];
    } ui;
} MagSettings; // director 1 acik 2 kapali (22.5b) // map: M ile acilan ekran, save_anywhere 1 evet / 2 yalniz kayit noktasi (21.6a) // font: @font.x ya da pixel (21.1); language: en, tr (21.2)
static char mag_settings_error[256];
enum { MAG_SETTINGS_BYTES = 32768 }; // ayar dosyasi: butun motor yazilari ve pencereler degisse de sigar
static int mag_playtest_setting; // 23.3b oyuncu test kaydi: 0 verilmedi, 1 acik, 2 kapali (playtest.c okur)
// Ayar taramasi (22.6, araclar): verilirse Settings() istenen profil yerine bunu yukler (bot_run --sweep).
static char mag_settings_override[64];
void MagSettingsOverride(const char* id) {
    strcpy_s(mag_settings_override, sizeof(mag_settings_override), id && strlen(id) < sizeof(mag_settings_override) ? id : "");
}
const char* MagSettingsError(void) {
    return mag_settings_error;
}
static bool MagSettingsFail(const char* file, int line, const char* reason) {
    sprintf_s(mag_settings_error, sizeof(mag_settings_error), "SETTINGS %.110s:%d / %.100s", file ? file : "(null)", line,
              reason);
    return false;
}
// Yalniz ASCII ondalik; isletim sistemi diline, locale'e veya us gosterimine bagli degil.
static bool MagSettingValue(int index, const char* word, f32* out) {
    if (index == MAG_SET_ART) {
        if (!strcmp(word, "pixel")) {
            *out = 0;
            return true;
        }
        if (!strcmp(word, "painted")) {
            *out = 1;
            return true;
        }
        return false;
    }
    if (index == MAG_SET_PORTRAIT) {
        if (!strcmp(word, "small")) {
            *out = 0;
            return true;
        }
        if (!strcmp(word, "big")) {
            *out = 1;
            return true;
        }
        return false;
    }
    if (index == MAG_SET_FEEL) {
        static const char* names[] = {"none", "soft", "balanced", "heavy"};
        for (int i = 0; i < 4; ++i)
            if (!strcmp(word, names[i])) {
                *out = (f32)i;
                return true;
            }
        return false;
    }
    if (index == MAG_SET_UPSCALE) { // pencereye buyutme: fit (oran korunur) / integer (tam sayi kat)
        if (!strcmp(word, "fit")) {
            *out = 0;
            return true;
        }
        if (!strcmp(word, "integer")) {
            *out = 1;
            return true;
        }
        return false;
    }
    if (index == MAG_SET_CAMERA || index == MAG_SET_AIM) {
        if (!strcmp(word, "true")) {
            *out = 1;
            return true;
        }
        if (!strcmp(word, "false")) {
            *out = 0;
            return true;
        }
        return false;
    }
    if (index == MAG_SET_COLOR || index == MAG_SET_ACCENT) {
        if (strlen(word) != 6) return false;
        u32 color = 0;
        for (int i = 0; i < 6; ++i) {
            char c = word[i];
            int digit;
            if (c >= '0' && c <= '9')
                digit = c - '0';
            else if (c >= 'a' && c <= 'f')
                digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                digit = c - 'A' + 10;
            else
                return false;
            color = color * 16 + (u32)digit;
        }
        *out = (f32)color;
        return true;
    }
    double value = 0, place = 0.1;
    bool dot = false;
    int digits = 0, fraction = 0;
    if (!word[0] || strlen(word) > 16 || word[0] == '.') return false;
    for (const char* p = word; *p; ++p) {
        if (*p == '.' && !dot) {
            dot = true;
            continue;
        }
        if (*p < '0' || *p > '9') return false;
        ++digits;
        if (dot) {
            if (++fraction > 6) return false;
            value += (*p - '0') * place;
            place *= 0.1;
        } else
            value = value * 10 + (*p - '0');
    }
    if (!digits || (dot && !fraction) || value < mag_setting_specs[index].minimum || value > mag_setting_specs[index].maximum)
        return false;
    *out = (f32)value;
    return true;
}
// Oyun kolu dugmesinin isi: eylem, tus, yetenek sirasi; degilse -1 yetenek adi olabilir (proje bilir).
static int MagPadWord(const char* word) {
    static const char* const actions[] = {"none", "use", "attack", "dodge", "run", "menu", "left", "right", "up", "down"};
    for (int i = 0; i < 10; ++i)
        if (!strcmp(word, actions[i])) return i;
    if (!strncmp(word, "ability", 7) && word[7] >= '1' && word[7] <= '8' && !word[8]) return 10;
    return MagKeyByName(word) >= 0 ? 11 : -1;
}
// Oyuncu arayuzu ayarlari (Eksikler 9): ui_sound_move|press|back|award @sound.x, death @ui.x, cursor @image.x, cursor_ui @image.x,
// cursor_alt @image.x ve cursor_alt_when KOSUL (nisangahin ikinci hali), hud_show always|fight|hidden, hurt_flash RRGGBB, preferences ad, open_<tus> @ui.x. 0: baska anahtar, 1: alindi, -1: hatali.
static int MagSettingsUi(const char* key, const char* value, MagSettings* s, const char** wrong) {
    static const char* const sounds[4] = {"ui_sound_move", "ui_sound_press", "ui_sound_back", "ui_sound_award"};
    char* to = NULL;
    *wrong = "@sound.x / @ui.x / @image.x, once";
    for (int i = 0; i < 4; ++i)
        if (!strcmp(key, sounds[i])) to = s->ui.sound[i];
    if (!strcmp(key, "death")) to = s->ui.death;
    if (!strcmp(key, "cursor")) to = s->ui.cursor;
    if (!strcmp(key, "cursor_ui")) to = s->ui.cursor_ui;
    if (!strcmp(key, "cursor_alt")) to = s->ui.cursor_alt;
    if (to) {
        if (to[0] || value[0] != '@' || strlen(value) >= 64) return -1;
        strcpy_s(to, 64, value);
    } else if (!strcmp(key, "cursor_alt_when")) {
        *wrong = "cursor_alt_when CONDITION (as in show=), at most 63 bytes, once";
        if (s->ui.alt_when[0] || !value[0] || strlen(value) >= 64) return -1;
        strcpy_s(s->ui.alt_when, 64, value);
    } else if (!strcmp(key, "hud_show")) {
        *wrong = "hud_show always|fight|hidden, once";
        const int mode = !strcmp(value, "always") ? 1 : !strcmp(value, "fight") ? 2 : !strcmp(value, "hidden") ? 3 : 0;
        if (s->ui.hud_show || !mode) return -1;
        s->ui.hud_show = mode;
    } else if (!strcmp(key, "hurt_flash")) {
        *wrong = "hurt_flash RRGGBB, once";
        if (s->ui.hurt || !MagWindowHex(value, &s->ui.hurt)) return -1;
        s->ui.hurt |= 1u << 24;
    } else if (!strcmp(key, "preferences")) {
        *wrong = "preferences NAME (letters, digits, - and _; at most 48), once";
        if (s->ui.profile[0] || strlen(value) > 48) return -1;
        for (const char* p = value; *p; ++p)
            if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '-' || *p == '_'))
                return -1;
        strcpy_s(s->ui.profile, sizeof(s->ui.profile), value);
    } else if (!strcmp(key, "autosave")) { // Eksikler 18: kayitlarin yaninda kendi yuvasi (saves/auto)
        static const char* const words[4] = {"none", "room", "quest", "both"};
        *wrong = "autosave none|room|quest|both, once";
        int mode = 0;
        while (mode < 4 && strcmp(value, words[mode])) ++mode;
        if (s->ui.autosave || mode == 4) return -1;
        s->ui.autosave = mode + 1;
    } else if (!strcmp(key, "light_walls")) {
        *wrong = "light_walls true or false, once";
        if (s->ui.light_walls || (strcmp(value, "true") && strcmp(value, "false"))) return -1;
        s->ui.light_walls = !strcmp(value, "true") ? 2 : 1;
    } else if (!strcmp(key, "sound_walls")) {
        *wrong = "sound_walls true or false, once";
        if (s->ui.sound_walls || (strcmp(value, "true") && strcmp(value, "false"))) return -1;
        s->ui.sound_walls = !strcmp(value, "true") ? 2 : 1;
    } else if (!strcmp(key, "cast_shadows")) {
        *wrong = "cast_shadows none or 10..100 (percent), once";
        const int percent = !strcmp(value, "none") ? 0 : atoi(value);
        if (s->ui.cast_shadows || strspn(value, strcmp(value, "none") ? "0123456789" : "none") != strlen(value) ||
            (strcmp(value, "none") && (percent < 10 || percent > 100 || strlen(value) > 3)))
            return -1;
        s->ui.cast_shadows = percent + 1;
    } else if (!strcmp(key, "see_through")) {
        *wrong = "see_through none or 10..90 (percent still visible), once";
        const int percent = !strcmp(value, "none") ? 0 : atoi(value);
        if (s->ui.see_through || (strcmp(value, "none") && (percent < 10 || percent > 90 || strlen(value) != 2))) return -1;
        s->ui.see_through = percent + 1;
    } else if (!strcmp(key, "history_key") || !strcmp(key, "auto_key") || !strcmp(key, "skip_key")) { // Eksikler 18
        *wrong = "history_key|auto_key|skip_key KEY or none, once";
        int* at = &s->ui.talk_key[key[0] == 'h' ? 0 : key[0] == 'a' ? 1 : 2];
        const int k = !strcmp(value, "none") ? -1 : MagKeyByName(value);
        if (*at || (k < 0 && strcmp(value, "none"))) return -1;
        *at = k + 2;
    } else if (!strncmp(key, "pad_", 4)) { // pad_a use: oyun kolunun dugmesi (gamepad.c)
        *wrong = "pad_<a|b|x|y|lb|rb|lt|rt|back|start|ls|rs> use|attack|dodge|run|menu|ability1..8|<ability>|<key>|none, once";
        int b = 0;
        while (b < MAG_PAD_UP && strcmp(key + 4, mag_pad_names[b])) ++b;
        if (b == MAG_PAD_UP || s->ui.pad[b][0] || strlen(value) >= sizeof(s->ui.pad[b])) return -1;
        for (const char* p = value; *p; ++p)
            if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_')) return -1;
        strcpy_s(s->ui.pad[b], sizeof(s->ui.pad[b]), value);
    } else if (!strcmp(key, "gamepad")) {
        *wrong = "gamepad true or false, once";
        if (s->ui.gamepad || (strcmp(value, "true") && strcmp(value, "false"))) return -1;
        s->ui.gamepad = !strcmp(value, "true") ? 2 : 1;
    } else if (!strncmp(key, "open_", 5)) {
        *wrong = "open_<key> @ui.x (at most 8, once for each key; not esc, p, enter)";
        const int k = MagKeyByName(key + 5);
        if (k < 0 || k == KEY_ESCAPE || k == KEY_ENTER || k == KEY_P || value[0] != '@' || strlen(value) >= 64 ||
            s->ui.open_count == MAG_OPEN_KEYS)
            return -1;
        for (int i = 0; i < s->ui.open_count; ++i)
            if (s->ui.open[i].key == k) return -1;
        s->ui.open[s->ui.open_count].key = k;
        strcpy_s(s->ui.open[s->ui.open_count++].ref, 64, value);
    } else
        return 0;
    s->ui.set = 1;
    return 1;
}
static void MagSettingsUiMerge(MagSettings* to, const MagSettings* from) {
    for (int i = 0; i < 3; ++i)
        if (from->ui.sound[i][0]) strcpy_s(to->ui.sound[i], 64, from->ui.sound[i]);
    if (from->ui.death[0]) strcpy_s(to->ui.death, 64, from->ui.death);
    if (from->ui.cursor[0]) strcpy_s(to->ui.cursor, 64, from->ui.cursor);
    if (from->ui.cursor_ui[0]) strcpy_s(to->ui.cursor_ui, 64, from->ui.cursor_ui);
    if (from->ui.cursor_alt[0]) strcpy_s(to->ui.cursor_alt, 64, from->ui.cursor_alt);
    if (from->ui.alt_when[0]) strcpy_s(to->ui.alt_when, 64, from->ui.alt_when);
    if (from->ui.profile[0]) strcpy_s(to->ui.profile, sizeof(to->ui.profile), from->ui.profile);
    if (from->ui.hud_show) to->ui.hud_show = from->ui.hud_show;
    if (from->ui.hurt) to->ui.hurt = from->ui.hurt;
    if (from->ui.autosave) to->ui.autosave = from->ui.autosave;
    if (from->ui.see_through) to->ui.see_through = from->ui.see_through;
    if (from->ui.cast_shadows) to->ui.cast_shadows = from->ui.cast_shadows;
    if (from->ui.light_walls) to->ui.light_walls = from->ui.light_walls;
    if (from->ui.sound_walls) to->ui.sound_walls = from->ui.sound_walls;
    for (int i = 0; i < 3; ++i)
        if (from->ui.talk_key[i]) to->ui.talk_key[i] = from->ui.talk_key[i];
    for (int i = 0; i < MAG_PAD_BUTTONS; ++i)
        if (from->ui.pad[i][0]) strcpy_s(to->ui.pad[i], sizeof(to->ui.pad[i]), from->ui.pad[i]);
    if (from->ui.gamepad) to->ui.gamepad = from->ui.gamepad;
    for (int i = 0; i < from->ui.open_count; ++i) {
        int at = 0;
        while (at < to->ui.open_count && to->ui.open[at].key != from->ui.open[i].key) ++at;
        if (at == MAG_OPEN_KEYS) continue;
        to->ui.open[at] = from->ui.open[i];
        if (at == to->ui.open_count) ++to->ui.open_count;
    }
}
static bool MagSettingsUiApply(const char* file, const MagSettings* s) {
    const char* const images[3] = {s->ui.cursor, s->ui.cursor_ui, s->ui.cursor_alt};
    for (int i = 0; i < 4; ++i)
        if (s->ui.sound[i][0] && MagContentOrdinal(s->ui.sound[i], MAG_CONTENT_SOUND) < 0)
            return MagSettingsFail(file, 0, "ui_sound_*: project sound");
    for (int i = 0; i < 3; ++i)
        if (images[i][0] && MagContentOrdinal(images[i], MAG_CONTENT_IMAGE) < 0)
            return MagSettingsFail(file, 0, "cursor/cursor_ui/cursor_alt: project image");
    if (s->ui.alt_when[0] && !MagScreenCond(s->ui.alt_when, NULL))
        return MagSettingsFail(file, 0, "cursor_alt_when: condition like GAME.key, !GAME.key, ABILITY.key>=100");
    if (s->ui.death[0] && MagContentOrdinal(s->ui.death, MAG_CONTENT_UI) < 0)
        return MagSettingsFail(file, 0, "death: project ui screen");
    for (int i = 0; i < s->ui.open_count; ++i)
        if (MagContentOrdinal(s->ui.open[i].ref, MAG_CONTENT_UI) < 0)
            return MagSettingsFail(file, 0, "open_<key>: project ui screen");
    memcpy(mag_ui_config.sound, s->ui.sound, sizeof(mag_ui_config.sound));
    strcpy_s(mag_ui_config.death, 64, s->ui.death);
    strcpy_s(mag_ui_config.cursor, 64, s->ui.cursor);
    strcpy_s(mag_ui_config.cursor_ui, 64, s->ui.cursor_ui);
    strcpy_s(mag_ui_config.cursor_alt, 64, s->ui.cursor_alt);
    strcpy_s(mag_ui_config.alt_when, 64, s->ui.alt_when);
    strcpy_s(mag_ui_config.profile, sizeof(mag_ui_config.profile), s->ui.profile);
    mag_ui_config.hud_show = s->ui.hud_show ? s->ui.hud_show - 1 : MAG_HUD_ALWAYS;
    mag_ui_config.hurt = s->ui.hurt;
    mag_ui_config.autosave = s->ui.autosave ? s->ui.autosave - 1 : 0;
    mag_ui_config.see_through = s->ui.see_through ? s->ui.see_through - 1 : 0;
    mag_ui_config.cast_shadows = s->ui.cast_shadows ? s->ui.cast_shadows - 1 : 0;
    mag_ui_config.light_walls = s->ui.light_walls == 2;
    mag_ui_config.sound_walls = s->ui.sound_walls == 2;
    mag_ui_config.pad_off = s->ui.gamepad == 1;
    memcpy(mag_ui_config.pad, s->ui.pad, sizeof(mag_ui_config.pad));
    if (s->ui.talk_key[0]) mag_flow_config.history_key = s->ui.talk_key[0] - 2;
    if (s->ui.talk_key[1]) mag_flow_config.auto_key = s->ui.talk_key[1] - 2;
    if (s->ui.talk_key[2]) mag_flow_config.skip_key = s->ui.talk_key[2] - 2;
    mag_ui_config.open_count = s->ui.open_count;
    for (int i = 0; i < s->ui.open_count; ++i) {
        mag_ui_config.open[i].key = s->ui.open[i].key;
        strcpy_s(mag_ui_config.open[i].ref, 64, s->ui.open[i].ref);
    }
    if (s->present & (1u << MAG_SET_DEATH_DELAY)) mag_ui_config.death_ms = (int)s->values[MAG_SET_DEATH_DELAY];
    if (s->present & (1u << MAG_SET_HUD_CALM)) mag_ui_config.hud_calm = (int)s->values[MAG_SET_HUD_CALM];
    MagUserPreferences(s->ui.profile); // en son: oyuncunun tercihleri projenin ayarindan once gelir
    return true;
}
static bool MagParseSettings(char* text, const char* file, MagSettings* result) {
    *result = (MagSettings){0};
    bool header = false;
    int line = 0;
    char* cursor = text;
    while (*cursor) {
        char* row = cursor;
        ++line;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* context = NULL;
        char* key = strtok_s(row, " \t\r", &context);
        if (!key) continue;
        if (header && !strncmp(key, "window_", 7)) { // 27.5g: window_<ad> [hide] [x= y= w= h=] [color= text=] [image=]
            int id = MagWindowId(key + 7);
            MagWindowLook look;
            if (id < 0 || (result->window_set & (1u << id)) || !MagWindowParse(context ? context : "", &look))
                return MagSettingsFail(
                    file, line,
                    "window_talk|say|title|hint|inspect|reader|combat|inventory|mini|hidden|chase|bark|boss|note|tip|caption|confirm|save|history [hide] [x=N y=N w=N h=N] [color=RRGGBB text=RRGGBB] [image=@image.x] [font=@font.x] [pad=1..80] [choices=inside|above] [off=health,stamina,weapon,keys] [size=1..4] [accent|border|healthbar|stamina|staminabar|weapon|barbg|dim|slot|select|choice|chosen|locked|shade=RRGGBB], once");
            result->windows[id] = look;
            result->window_set |= 1u << id;
            continue;
        }
        if (header && !strcmp(key, "text")) { // motor yazisi: text KIMLIK metin (yer tutucular yerlesikle ayni)
            char* id_word = strtok_s(NULL, " \t\r", &context);
            int id = id_word ? MagMessageId(id_word) : -1;
            char* body = context ? context : (char*)"";
            while (*body == ' ' || *body == '\t') ++body;
            size_t n = strlen(body);
            while (n && (body[n - 1] == ' ' || body[n - 1] == '\r' || body[n - 1] == '\t')) body[--n] = 0;
            if (id < 0) return MagSettingsFail(file, line, "text: engine text id (api/messages.inc, e.g. INV_AMOUNT)");
            if (!n || n >= MAG_TEXT_CUSTOM_BYTES) return MagSettingsFail(file, line, "text: 1..159 bytes");
            if (!MagTextFormatOk(body, mag_message_text[id][0]))
                return MagSettingsFail(file, line, "text: keep the %s/%d placeholders of the engine text, in the same order");
            int at = 0;
            while (at < result->text_count && result->texts[at].id != id) ++at;
            if (at == result->text_count) {
                if (at >= (int)(sizeof(result->texts) / sizeof(result->texts[0])))
                    return MagSettingsFail(file, line, "text: too many");
                ++result->text_count;
            }
            result->texts[at].id = (short)id;
            strcpy_s(result->texts[at].text, sizeof(result->texts[at].text), body);
            continue;
        }
        char* value = strtok_s(NULL, " \t\r", &context);
        if (!value || strtok_s(NULL, " \t\r", &context)) return MagSettingsFail(file, line, "expected key and value");
        if (!header) {
            if (strcmp(key, "MAG_SETTINGS") || strcmp(value, "1")) return MagSettingsFail(file, line, "expected MAG_SETTINGS 1");
            header = true;
            continue;
        }
        if (!strcmp(key, "font")) {
            if (result->font[0] || (strcmp(value, "pixel") && value[0] != '@') || strlen(value) >= sizeof(result->font))
                return MagSettingsFail(file, line, "font: @font.x or pixel, once");
            strcpy_s(result->font, sizeof(result->font), value);
            continue;
        }
        if (!strcmp(key, "director")) {
            if (result->director || (strcmp(value, "true") && strcmp(value, "false")))
                return MagSettingsFail(file, line, "director true|false, once");
            result->director = !strcmp(value, "true") ? 1 : 2;
            continue;
        }
        if (!strcmp(key, "talk_cancel")) { // Eksikler 7: P konusmayi yarida birakir mi
            if (result->talk_cancel || (strcmp(value, "true") && strcmp(value, "false")))
                return MagSettingsFail(file, line, "talk_cancel true|false, once");
            result->talk_cancel = !strcmp(value, "true") ? 1 : 2;
            continue;
        }
        if (!strcmp(key, "journal")) { // Eksikler 7: defterin satirlari bu diyalogdan
            if (result->journal[0] || value[0] != '@' || strlen(value) >= sizeof(result->journal))
                return MagSettingsFail(file, line, "journal: @dialogue.x, once");
            strcpy_s(result->journal, sizeof(result->journal), value);
            continue;
        }
        if (!strcmp(key, "combat_hud")) { // 25.7d
            if (result->combat_hud || (strcmp(value, "true") && strcmp(value, "false")))
                return MagSettingsFail(file, line, "combat_hud true|false, once");
            result->combat_hud = !strcmp(value, "true") ? 1 : 2;
            continue;
        }
        if (!strcmp(key, "player_animation")) { // 27.5d: oyuncunun animasyonu (kodsuz; Set(PLAYER, ANIMATION, ...) degistirir)
            if (result->player_anim[0] || value[0] != '@' || strlen(value) >= sizeof(result->player_anim))
                return MagSettingsFail(file, line, "player_animation @anim.x, once");
            strcpy_s(result->player_anim, sizeof(result->player_anim), value);
            continue;
        }
        if (!strcmp(key, "resolution")) { // oyunun ic cozunurlugu GENxYUK (pencere tam katla buyutur)
            int w = 0, h = 0;
            char tail = 0;
            if (result->res_w || sscanf_s(value, "%dx%d%c", &w, &h, &tail, 1u) != 2 || w < 320 || h < 180 || w > 3840 ||
                h > 2160 || (w & 1) || (h & 1))
                return MagSettingsFail(file, line, "resolution WxH (320x180..3840x2160, even), once");
            result->res_w = w, result->res_h = h;
            continue;
        }
        if (!strcmp(key, "playtest")) { // 23.3b: oyuncu test kaydi (playtest.c)
            if (result->playtest || (strcmp(value, "true") && strcmp(value, "false")))
                return MagSettingsFail(file, line, "playtest true|false, once");
            result->playtest = !strcmp(value, "true") ? 1 : 2;
            continue;
        }
        if (!strcmp(key, "save_anywhere")) {
            if (result->save_anywhere || (strcmp(value, "true") && strcmp(value, "false")))
                return MagSettingsFail(file, line, "save_anywhere true|false, once");
            result->save_anywhere = !strcmp(value, "true") ? 1 : 2;
            continue;
        }
        if (!strcmp(key, "menu") || !strcmp(key, "pause") || !strcmp(key, "map") || !strcmp(key, "hud")) { // hud: 25.9
            char* field = key[0] == 'p'   ? result->pause
                          : key[0] == 'h' ? result->hud
                          : key[1] == 'e' ? result->menu
                                          : result->map;
            if (field[0] || value[0] != '@' || strlen(value) >= 64)
                return MagSettingsFail(file, line, "menu/pause/map/hud: @ui.x, once");
            strcpy_s(field, 64, value);
            continue;
        }
        if (!strcmp(key, "room_transition")) {
            if (result->transition[0] || MagFxTransitionByName(value) < 0)
                return MagSettingsFail(file, line, "room_transition fade|wipe|iris|pixel, once");
            strcpy_s(result->transition, sizeof(result->transition), value);
            continue;
        }
        if (!strcmp(key, "anim_palette")) { // 27.8c: editorun animasyon denetimi icin palet gorseli; oyun kullanmaz
            if (value[0] != '@' || strlen(value) >= 64) return MagSettingsFail(file, line, "anim_palette: @image.x");
            continue;
        }
        if (!strcmp(key, "dialogue_box") || !strcmp(key, "name_box")) { // 25.7c: konusma kutusu ve isim etiketi gorseli
            char* field = key[0] == 'd' ? result->box : result->name_box;
            if (field[0] || value[0] != '@' || strlen(value) >= 64)
                return MagSettingsFail(file, line, "dialogue_box/name_box: @image.x, once");
            strcpy_s(field, 64, value);
            continue;
        }
        if (!strcmp(key, "fall_sound")) { // Eksikler 4: cukura dusme sesi
            if (result->fall_sound[0] || value[0] != '@' || strlen(value) >= sizeof(result->fall_sound))
                return MagSettingsFail(file, line, "fall_sound: @sound.x, once");
            strcpy_s(result->fall_sound, sizeof(result->fall_sound), value);
            continue;
        }
        if (!strcmp(key, "grade")) {
            if (result->grade[0] || value[0] != '@' || strlen(value) >= sizeof(result->grade))
                return MagSettingsFail(file, line, "grade: @image.x (LUT strip), once");
            strcpy_s(result->grade, sizeof(result->grade), value);
            continue;
        }
        if (!strcmp(key, "language")) {
            if (result->language[0] || !MagLanguageCode(value))
                return MagSettingsFail(file, line, "language: 2..8 letters (en, tr), once");
            strcpy_s(result->language, sizeof(result->language), value);
            continue;
        }
        if (!strcmp(key, "extends")) {
            if (result->parent[0] || result->present || result->font[0] || result->language[0] || result->menu[0] ||
                result->pause[0] || result->map[0] || result->grade[0] || result->transition[0] || result->box[0] ||
                result->name_box[0] || result->fall_sound[0] || result->journal[0] || result->talk_cancel || result->combat_hud ||
                result->director || result->save_anywhere || result->window_set || result->res_w || result->text_count ||
                result->ui.set || strlen(value) >= sizeof(result->parent))
                return MagSettingsFail(file, line, "extends must appear once before settings");
            strcpy_s(result->parent, sizeof(result->parent), value);
            continue;
        }
        const char* wrong = NULL;
        const int ui = MagSettingsUi(key, value, result, &wrong);
        if (ui < 0) return MagSettingsFail(file, line, wrong);
        if (ui) continue;
        int i = 0;
        for (; i < MAG_SET_COUNT; ++i)
            if (!strcmp(key, mag_setting_specs[i].name)) break;
        if (i == MAG_SET_COUNT) return MagSettingsFail(file, line, "unknown setting");
        if (result->present & (1u << i)) return MagSettingsFail(file, line, "duplicate setting");
        if (!MagSettingValue(i, value, &result->values[i]) ||
            ((i == MAG_SET_PIXEL || i == MAG_SET_ART_SCALE || i == MAG_SET_PLAYER_PALETTE) &&
             result->values[i] != floorf(result->values[i])))
            return MagSettingsFail(file, line, "invalid value or range");
        result->present |= 1u << i;
    }
    return header ? true : MagSettingsFail(file, line, "missing header");
}
static bool MagLoadSettings(const char* file, MagSettings* result, const char** chain, int depth) {
    file = MagContentPath(file, MAG_CONTENT_SETTINGS);
    if (!file || !file[0]) return MagSettingsFail(file, 0, "missing path");
    if (depth == 8) return MagSettingsFail(file, 0, "maximum 8 profiles in chain");
    for (int i = 0; i < depth; ++i)
        if (!_stricmp(chain[i], file)) return MagSettingsFail(file, 0, "profile cycle");
    chain[depth] = file;
    static char text[MAG_SETTINGS_BYTES]; // ayristirinca local'e kopyalanir: ozyineleme uzerine yazabilir
    MagSettings local;
    if (!MagReadDataText(file, text, sizeof(text))) return MagSettingsFail(file, 0, "cannot read data file");
    if (!MagParseSettings(text, file, &local)) return false;
    if (local.parent[0] && !MagLoadSettings(local.parent, result, chain, depth + 1)) return false;
    for (int i = 0; i < MAG_SET_COUNT; ++i)
        if (local.present & (1u << i)) result->values[i] = local.values[i];
    if (local.font[0]) strcpy_s(result->font, sizeof(result->font), local.font);
    if (local.language[0]) strcpy_s(result->language, sizeof(result->language), local.language);
    if (local.menu[0]) strcpy_s(result->menu, sizeof(result->menu), local.menu);
    if (local.pause[0]) strcpy_s(result->pause, sizeof(result->pause), local.pause);
    if (local.map[0]) strcpy_s(result->map, sizeof(result->map), local.map);
    if (local.hud[0]) strcpy_s(result->hud, sizeof(result->hud), local.hud);
    if (local.save_anywhere) result->save_anywhere = local.save_anywhere;
    if (local.playtest) result->playtest = local.playtest;
    if (local.res_w) result->res_w = local.res_w, result->res_h = local.res_h;
    if (local.player_anim[0]) strcpy_s(result->player_anim, sizeof(result->player_anim), local.player_anim);
    if (local.director) result->director = local.director;
    if (local.combat_hud) result->combat_hud = local.combat_hud;
    if (local.talk_cancel) result->talk_cancel = local.talk_cancel;
    if (local.journal[0]) strcpy_s(result->journal, sizeof(result->journal), local.journal);
    if (local.grade[0]) strcpy_s(result->grade, sizeof(result->grade), local.grade);
    if (local.transition[0]) strcpy_s(result->transition, sizeof(result->transition), local.transition);
    if (local.box[0]) strcpy_s(result->box, sizeof(result->box), local.box);
    if (local.name_box[0]) strcpy_s(result->name_box, sizeof(result->name_box), local.name_box);
    if (local.fall_sound[0]) strcpy_s(result->fall_sound, sizeof(result->fall_sound), local.fall_sound);
    for (int i = 0; i < MAG_WINS; ++i)
        if (local.window_set & (1u << i)) result->windows[i] = local.windows[i];
    result->window_set |= local.window_set;
    for (int i = 0; i < local.text_count; ++i) {
        int at = 0;
        while (at < result->text_count && result->texts[at].id != local.texts[i].id) ++at;
        if (at == result->text_count && at < (int)(sizeof(result->texts) / sizeof(result->texts[0]))) ++result->text_count;
        if (at < result->text_count) result->texts[at] = local.texts[i];
    }
    result->present |= local.present;
    MagSettingsUiMerge(result, &local);
    return true;
}
bool Settings(const char* file) {
    mag_settings_error[0] = 0;
    if (mag_settings_override[0]) file = mag_settings_override;
    if (mag_player.active || mag_room_current || mag_room_pending || mag_room_building || MagTransitioning())
        return MagSettingsFail(file, 0, "call in Start before Player or Room");
    MagSettings settings = {0};
    const char* chain[8];
    if (!MagLoadSettings(file, &settings, chain, 0)) return false;
    f32* v = settings.values;
    unsigned p = settings.present;
    // Tek duruma bagli kontrol once yapilir. PlayerScale basarisizlikta yazmaz.
    if ((p & (1u << MAG_SET_SCALE)) && !MagPlayerScale(v[MAG_SET_SCALE]))
        return MagSettingsFail(file, 0, "player scale does not fit initial world");
    if (p & (1u << MAG_SET_WALK)) (void)MagWalkSpeed(v[MAG_SET_WALK]);
    if (p & (1u << MAG_SET_RUN)) (void)MagRunSpeed(v[MAG_SET_RUN]);
    if (p & (1u << MAG_SET_COLOR)) MagPlayerColor((u32)v[MAG_SET_COLOR]);
    if (p & (1u << MAG_SET_PLAYER_PALETTE)) mag_player.palette = (int)v[MAG_SET_PLAYER_PALETTE];
    if (p & (1u << MAG_SET_ACCENT)) UIAccent((u32)v[MAG_SET_ACCENT]);
    if (p & (1u << MAG_SET_FADE)) (void)RoomFade((int)(v[MAG_SET_FADE] * 1000.0f + 0.5f)); // dosyada saniye
    if (p & (1u << MAG_SET_FEEL)) (void)HitFeel((MagHitFeel)(int)v[MAG_SET_FEEL]);
    if (p & (1u << MAG_SET_CAMERA)) HitCamera(v[MAG_SET_CAMERA] != 0);
    if (p & (1u << MAG_SET_AIM)) AimMouse(v[MAG_SET_AIM] != 0);
    if (p & (1u << MAG_SET_TEXT)) (void)TextSpeed((int)v[MAG_SET_TEXT]);
    if (settings.font[0] && !FontDefault(settings.font))
        return MagSettingsFail(file, 0, "font cannot be loaded (see FONT error)");
    if (settings.language[0] && !Language(settings.language))
        return MagSettingsFail(file, 0, "language cannot be set (see DIL error)");
    if ((settings.menu[0] || settings.pause[0] || settings.map[0] || settings.hud[0]) &&
        !MagScreenSettings(settings.menu, settings.pause, settings.map, settings.hud))
        return MagSettingsFail(file, 0, "menu/pause/map/hud screen cannot be opened (see EKRAN error)");
    if (settings.save_anywhere) mag_kit.points_only = settings.save_anywhere == 2;
    if (settings.playtest) mag_playtest_setting = settings.playtest; // 23.3b
    if (settings.player_anim[0] && !PlayerAnimation(settings.player_anim))
        return MagSettingsFail(file, 0, "player_animation cannot be loaded (see ANIMASYON error)");
    // Gorunum (22.4a): taban degerler; odalar "look" kaydiyla degistirir.
    if (p & (1u << MAG_SET_PIXEL)) (void)PixelSize((int)v[MAG_SET_PIXEL]);
    if (p & (1u << MAG_SET_VIGNETTE)) (void)Vignette((int)(v[MAG_SET_VIGNETTE] + 0.5f));
    if (p & (1u << MAG_SET_GRAIN)) (void)Grain((int)(v[MAG_SET_GRAIN] + 0.5f));
    if (p & (1u << MAG_SET_UPSCALE)) mag_view_upscale = (int)v[MAG_SET_UPSCALE];
    if (p & (1u << MAG_SET_ART)) mag_art_smooth = (int)v[MAG_SET_ART]; // 25.7 boyali cizim
    if (p & (1u << MAG_SET_ART_SCALE)) mag_pixel_scale = (int)v[MAG_SET_ART_SCALE]; // oda gorselleri ve native animasyon
    if (p & (1u << MAG_SET_HURT_GUARD)) mag_hurt_guard = v[MAG_SET_HURT_GUARD] / 1000.0f, mag_hurt_blink = true;
    if (p & (1u << MAG_SET_FALL_DAMAGE)) mag_fall_damage = (int)v[MAG_SET_FALL_DAMAGE];
    if (p & (1u << MAG_SET_BOSS_STUN)) mag_boss_stun = (int)v[MAG_SET_BOSS_STUN];
    if (p & (1u << MAG_SET_STUN_AGAIN)) mag_stun_again = (int)v[MAG_SET_STUN_AGAIN];
    if (settings.fall_sound[0]) {
        if (MagContentOrdinal(settings.fall_sound, MAG_CONTENT_SOUND) < 0)
            return MagSettingsFail(file, 0, "fall_sound: project sound");
        strcpy_s(mag_fall_sound, sizeof(mag_fall_sound), settings.fall_sound);
    }
    if (p & (1u << MAG_SET_PORTRAIT)) mag_talk_look.big = (int)v[MAG_SET_PORTRAIT]; // 25.7c konusma gorunusu
    for (int bus = 0; bus < 4; ++bus)
        if (p & (1u << (MAG_SET_VOL_EFFECTS + bus)))
            (void)Volume(bus, (int)(v[MAG_SET_VOL_EFFECTS + bus] + 0.5f)); // 25.7e karistirici
    if ((settings.box[0] && MagContentOrdinal(settings.box, MAG_CONTENT_IMAGE) < 0) ||
        (settings.name_box[0] && MagContentOrdinal(settings.name_box, MAG_CONTENT_IMAGE) < 0))
        return MagSettingsFail(file, 0, "dialogue_box/name_box: project image");
    if (settings.box[0]) strcpy_s(mag_talk_look.box, sizeof(mag_talk_look.box), settings.box);
    for (int i = 0; i < MAG_WINS; ++i) // 27.5g motor pencereleri
        if (settings.window_set & (1u << i)) {
            if (settings.windows[i].image[0] && MagContentOrdinal(settings.windows[i].image, MAG_CONTENT_IMAGE) < 0)
                return MagSettingsFail(file, 0, "window_*: image must be a project image");
            if (settings.windows[i].font[0] && MagContentOrdinal(settings.windows[i].font, MAG_CONTENT_FONT) < 0)
                return MagSettingsFail(file, 0, "window_*: font must be a project font");
            mag_windows[i] = settings.windows[i];
        }
    if (settings.name_box[0]) strcpy_s(mag_talk_look.name, sizeof(mag_talk_look.name), settings.name_box);
    for (int i = 0; i < settings.text_count; ++i)
        strcpy_s(mag_text_custom[settings.texts[i].id], MAG_TEXT_CUSTOM_BYTES, settings.texts[i].text);
    if (settings.transition[0]) (void)RoomTransition(MagFxTransitionByName(settings.transition)); // 22.4b
    if (p & (1u << MAG_SET_NOISE)) mag_atmos.run_noise = v[MAG_SET_NOISE];
    if (settings.director) (void)Director(settings.director == 1);
    if (settings.combat_hud) mag_combat_hud_off = settings.combat_hud == 2;
    if (settings.talk_cancel) mag_talk_cancel = settings.talk_cancel == 1;
    if (p & (1u << MAG_SET_TIP_TIME)) mag_tip_ms = (int)v[MAG_SET_TIP_TIME];
    if (settings.journal[0]) {
        if (MagContentOrdinal(settings.journal, MAG_CONTENT_DIALOGUE) < 0)
            return MagSettingsFail(file, 0, "journal: project dialogue");
        strcpy_s(mag_journal, sizeof(mag_journal), settings.journal);
    }
    if (settings.grade[0]) {
        int image = MagContentOrdinal(settings.grade, MAG_CONTENT_IMAGE);
        if (image < 0 || !ColorGrade(image, 100))
            return MagSettingsFail(file, 0, "grade: project image, LUT strip S*S x S (see LOOK error)");
    }
    return MagSettingsUiApply(file, &settings);
}
// oyunun ic cozunurlugu, motor baslamadan (platform pencereyi ve tamponu buna gore kurar). Proje listesindeki
// ilk ayar dosyasi (oynaticinin ve editorun yukledigi) ve onun extends zinciri okunur; ayar yoksa false, *w ve *h degismez.
bool Engine_ProjectResolution(int* w, int* h) {
    static MagProject project; // 4096 kayit: yigina sigmaz
    static char text[1 << 20];
    char error[sizeof(mag_settings_error)], project_error[sizeof(mag_project_error)];
    if (!w || !h || !MagReadDataText("project.mag", text, sizeof(text))) return false;
    strcpy_s(error, sizeof(error), mag_settings_error); // bu okuma oyunun hata kanalina iz birakmaz
    strcpy_s(project_error, sizeof(project_error), mag_project_error);
    bool found = false;
    if (MagParseProject(text, &project)) {
        const char* file = NULL;
        for (int i = 0; i < project.count && !file; ++i)
            if (project.entries[i].type == MAG_CONTENT_SETTINGS) file = project.entries[i].file;
        char path[256];
        static char buffer[MAG_SETTINGS_BYTES];
        MagSettings s;
        for (int depth = 0; file && depth < 8 && !found; ++depth) {
            strcpy_s(path, sizeof(path), file);
            if (!MagReadDataText(path, buffer, sizeof(buffer)) || !MagParseSettings(buffer, path, &s)) break;
            if (s.res_w) {
                *w = s.res_w, *h = s.res_h, found = true;
                break;
            }
            file = NULL; // extends: @settings.x ya da yol
            for (int i = 0; i < project.count && s.parent[0] && !file; ++i)
                if (project.entries[i].type == MAG_CONTENT_SETTINGS &&
                    (!strcmp(project.entries[i].file, s.parent) ||
                     (s.parent[0] == '@' && !strcmp(project.entries[i].id, s.parent + 1))))
                    file = project.entries[i].file;
            if (!file && s.parent[0] && s.parent[0] != '@') file = s.parent; // listede olmayan yol (MagLoadSettings gibi)
        }
    }
    strcpy_s(mag_settings_error, sizeof(mag_settings_error), error);
    strcpy_s(mag_project_error, sizeof(mag_project_error), project_error);
    return found;
}
