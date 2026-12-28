// Ses altyazisi (Eksikler 19). Her adimda calan seslere bakilir: yazisi olan bir ses duyulur olunca satiri acilir, tekrar
// calarsa suresi yenilenir. Oyuncunun ses duzeyi onemsizdir (sesi kapali oynayan da gorsun); uzakligin ve gerilim
// katmaninin sessizligi onemlidir. Durum her zaman ilerler, secenek yalniz cizimi acar: geri sarmada ayni satirlar gorunur.
#include "captions.h"

static const char* MagCaptionText(int option) {
    if (option < 0 || option >= mag_project.sound_option_count) return "";
    const MagSoundOption* o = &mag_project.sound_options[option];
    char key[96];
    snprintf(key, sizeof(key), "%s/caption", o->sound + 1);
    return MagTr(key, o->caption);
}
// Dosyanin altyazisi: sesin kendisi ya da cesitlerinden biri.
static int MagCaptionOf(const char* file) {
    for (int k = 0; k < mag_project.sound_option_count; ++k) {
        const MagSoundOption* o = &mag_project.sound_options[k];
        if (!o->caption[0]) continue;
        for (int i = -1; i < o->alt_count; ++i) {
            const int id = MagContentOrdinal(i < 0 ? o->sound : o->alts[i], MAG_CONTENT_SOUND);
            if (id >= 0 && id < MAG_SOUND_LIMIT && !strcmp(mag_sound_bindings[id], file)) return k;
        }
    }
    return -1;
}
static void MagCaptionAdd(int option, int side, i64 us) {
    MagCaptionState* c = &mag_captions;
    for (int i = 0; i < c->count; ++i)
        if (c->line[i].option == option) {
            c->line[i].side = side;
            if (c->line[i].left_us < us) c->line[i].left_us = us;
            return;
        }
    if (c->count == MAG_CAPTION_LINES) {
        memmove(c->line, c->line + 1, sizeof(c->line[0]) * (MAG_CAPTION_LINES - 1));
        --c->count;
    }
    MagCaptionLine* l = &c->line[c->count++];
    MAG_CLEAR(*l);
    l->option = option, l->side = side, l->left_us = us;
}
static void MagCaptionsTick(void) {
    MagCaptionState* c = &mag_captions;
    const i64 step = 1000000 / 60;
    for (int i = 0; i < c->count;) {
        c->line[i].left_us -= step;
        if (c->line[i].left_us > 0) {
            ++i;
            continue;
        }
        memmove(c->line + i, c->line + i + 1, sizeof(c->line[0]) * (size_t)(c->count - i - 1));
        --c->count;
        memset(&c->line[c->count], 0, sizeof(c->line[0]));
    }
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* v = &mag_audio.voices[i];
        f32 gain = 0, pan = 0;
        if (v->file[0]) MagVoiceSpatial(v, &gain, &pan);
        if (!v->file[0] || v->delay > 0 || gain * (f32)v->gain < 60) {
            c->heard[i] = 0;
            continue;
        }
        if (c->heard[i] == v->serial) continue;
        c->heard[i] = v->serial;
        const int option = MagCaptionOf(v->file);
        if (option >= 0) MagCaptionAdd(option, pan < -0.3f ? -1 : pan > 0.3f ? 1 : 0, v->loop ? 4000000 : 2500000);
    }
}
static bool MagCaptionsValidate(const MagCaptionState* c) { // yuklenen kayit (snapshot_codec.c)
    if (c->count < 0 || c->count > MAG_CAPTION_LINES) return false;
    for (int i = 0; i < c->count; ++i)
        if (c->line[i].option < 0 || c->line[i].option >= MAG_SOUND_OPTION_LIMIT || c->line[i].side < -1 || c->line[i].side > 1 ||
            c->line[i].left_us < 0)
            return false;
    return true;
}
// Satirlar alttan yukari dizilir; pencerenin alt kenari yerinde durur. Oyun ve UI rolundeki ornek ortak.
static void MagDrawCaptionLines(const char* const* text, const int* side, int count) {
    const int id = MAG_WIN_SOUND, font = MagWindowFont(id);
    const f32 line = (f32)MagFontLine(font) + 6, W = (f32)mag_view_w, H = (f32)mag_view_h;
    f32 w = 0;
    char row[MAG_CAPTION_LINES][MAG_CAPTION_BYTES + 16];
    if (count > MAG_CAPTION_LINES) count = MAG_CAPTION_LINES;
    for (int i = 0; i < count; ++i) {
        snprintf(row[i], sizeof(row[i]), "%s[%s]%s", side[i] < 0 ? "< " : "", text[i], side[i] > 0 ? " >" : "");
        w = fmaxf(w, (f32)TextMeasure(font, row[i]));
    }
    if (!count) return;
    const MagWindowLook* l = &mag_windows[id];
    f32 h = (f32)count * line + 14, x, y;
    w = fminf(w + 28, W - 16);
    x = W - 24 - w, y = H - 262 - h;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return;
    if (l->has[0] && !l->has[2] && l->v[0] < 0) x = W + l->v[0] - w; // eksi x: sagdan, kutu yazinin genisliginde
    MagWindowPlate(id, x, y, w, h, 0x101419);
    for (int i = 0; i < count; ++i) MagFontText(font, x + 14, y + 8 + (f32)i * line, MagWindowInk(id, 0xDDE2E5), row[i], 1);
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
}
static void MagCaptionsDraw(void) {
    if (!mag_options[OPTION_CAPTIONS] || !mag_captions.count) return;
    const char* text[MAG_CAPTION_LINES];
    char copy[MAG_CAPTION_LINES][MAG_CAPTION_BYTES];
    int side[MAG_CAPTION_LINES];
    for (int i = 0; i < mag_captions.count; ++i) {
        MagTextCut(copy[i], sizeof(copy[i]), MagCaptionText(mag_captions.line[i].option));
        text[i] = copy[i], side[i] = mag_captions.line[i].side;
    }
    MagDrawCaptionLines(text, side, mag_captions.count);
}
