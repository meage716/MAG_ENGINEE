// Oyuncu rahatligi (comfort.h): secenekler, gostergenin solmasi, hasar parlamasi, olum sayaci, imlec cizimi.
static int MagOptionRead(int id) {
    if (id < 0 || id >= MAG_OPTIONS) return 0;
    if (mag_options[id] >= 0) return mag_options[id];
    return id == OPTION_HUD ? mag_ui_config.hud_show : id == OPTION_INTEGER ? mag_view_upscale : 0;
}
static void MagOptionWrite(int id, int value) {
    if (id < 0 || id >= MAG_OPTIONS) return;
    mag_options[id] = value < 0 ? 0 : value > mag_option_most[id] ? mag_option_most[id] : value;
    if (id == OPTION_INTEGER) mag_view_upscale = mag_options[id];
}
// Dovus ya da tehlike: gosterge 'fight' kipinde bunlardan biri surerken gorunur.
static bool MagHudBusy(void) {
    if (mag_kit.chase_status == 1 || mag_swing_running || mag_dodge_time > 0) return true;
    if (mag_combat_enabled && mag_max_health > 0 && mag_health * 10 < mag_max_health * 3) return true;
    const f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height;
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagEnemy* e = &mag_enemies[i];
        if (!mag_objects[i].active || !e->defined || e->life <= 0 || e->surrendered) continue;
        const f32 dx = mag_props[i].x + mag_props[i].w * 0.5f - px, dy = mag_props[i].y + mag_props[i].d - py;
        const f32 range = 600 * MagBodyScale();
        if ((mag_agents[i].mode ? mag_agents[i].memory > 0 : true) && dx * dx + dy * dy < range * range) return true;
    }
    return false;
}
static void MagHudTick(f32 dt) {
    MagHudState* h = &mag_hud;
    if (!isfinite(dt) || dt <= 0) return;
    const bool alive = mag_player.active && mag_combat_enabled, dead = alive && mag_health <= 0;
    if (!h->ready || !alive) h->health = mag_health, h->ready = alive;
    const bool hurt = mag_health < h->health;
    if (hurt) h->hurt = 1;
    h->hurt = fmaxf(0, h->hurt - dt / 0.45f);
    if (hurt || mag_health != h->health || MagHudBusy())
        h->calm = 0;
    else
        h->calm = fminf(3600, h->calm + dt);
    h->health = mag_health;
    const int mode = MagOptionRead(OPTION_HUD);
    const bool seen = mode != MAG_HUD_HIDDEN && (mode == MAG_HUD_ALWAYS || h->calm * 1000 < (f32)mag_ui_config.hud_calm);
    const f32 want = seen ? 1.0f : 0.0f;
    h->shown = h->shown < want ? fminf(want, h->shown + dt / 0.15f) : fmaxf(want, h->shown - dt / 0.6f);
    if (!dead)
        h->dead = 0, h->dead_open = false;
    else
        h->dead = fminf(3600, h->dead + dt);
    if (dead && !h->dead_open && mag_ui_config.death[0] && h->dead * 1000 >= (f32)mag_ui_config.death_ms)
        h->dead_open = true, (void)Screen(mag_ui_config.death);
    MagScreenHudTick(dt);
}
static f32 MagHudOpacity(void) { // editorun ornek cizimi hep tam gorunur
    return mag_screen_sample ? 1 : mag_hud.shown;
}
// Hasar: ekranin kenarlarinda renkli parlama (ayar hurt_flash RRGGBB); gucu oyuncunun parlama secenegiyle azalir.
static void MagDrawHurtFlash(void) {
    const f32 k = mag_hud.hurt * mag_hud.hurt * MagFlashScale();
    if (!mag_ui_config.hurt || k < 0.02f) return;
    const u8 before = mag_frame_fade;
    const f32 W = (f32)mag_view_w, H = (f32)mag_view_h, band = fminf(W, H) * 0.02f;
    for (int i = 0; i < 6; ++i) { // icten disa koyulasan ic ice cerceveler
        const f32 e = band * (f32)i;
        MagFrameOpacity(k * 0.55f * (1 - (f32)i / 6.0f));
        Rect(e, e, W - 2 * e, band, mag_ui_config.hurt & 0xFFFFFF);
        Rect(e, H - e - band, W - 2 * e, band, mag_ui_config.hurt & 0xFFFFFF);
        Rect(e, e + band, band, H - 2 * (e + band), mag_ui_config.hurt & 0xFFFFFF);
        Rect(W - e - band, e + band, band, H - 2 * (e + band), mag_ui_config.hurt & 0xFFFFFF);
    }
    mag_frame_fade = before;
}
// Imlec: ayar cursor (oyunda nisan, ortasindan) ve cursor_ui (ekranlarda ok, sol ustunden). cursor_alt: oyunda, kosul
// (cursor_alt_when) tutarken nisanin yerine cizilen resim (yuk dolu, yetenek hazir).
static bool MagHidesCursor(void) {
    return mag_ui_config.cursor[0] || mag_ui_config.cursor_ui[0];
}
bool Engine_CursorHidden(void) {
    return mag_started && (MagHidesCursor() || MagPadUsed()); // kolla oynarken fare ortada durmaz
}
int Engine_Fullscreen(void) {
    return mag_options[OPTION_FULLSCREEN];
}
void Engine_SetFullscreen(bool on) {
    mag_options[OPTION_FULLSCREEN] = on;
}
static void MagDrawCursor(void) {
    if (!MagHidesCursor() || !mag_input || !mag_input->mouse_inside) return;
    const bool ui = UIHasFocus() || TalkActive() || mag_cinema.asset;
    const char* ref =
        (ui && mag_ui_config.cursor_ui[0]) || !mag_ui_config.cursor[0] ? mag_ui_config.cursor_ui : mag_ui_config.cursor;
    const bool aim = ref == mag_ui_config.cursor;
    bool alt = aim && mag_ui_config.cursor_alt[0] && mag_ui_config.alt_when[0];
    if (alt && (!MagScreenCond(mag_ui_config.alt_when, &alt) || !alt)) alt = false;
    const int image = MagLoadImage(alt ? mag_ui_config.cursor_alt : ref);
    const MagImage* im = MagImageAt(image);
    if (!im) return;
    MagDrawImageScaled(image, 0, 0, im->width, im->height, floorf(mag_input->mouse_x) - (aim ? (f32)(im->width / 2) : 0),
                       floorf(mag_input->mouse_y) - (aim ? (f32)(im->height / 2) : 0), 1, 1);
}
