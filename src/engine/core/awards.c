// Basarimlar (Eksikler 19): kosullar saniyede birkac kez denetlenir, kazanilan basarim bir kez bildirilir. Kazanilanlar butun
// kayitlarda ortaktir (profil; tale.c MagProfilePush/Pull), yeni oyun silmez. Bildirim penceresi window_award.
#include "awards.h"

enum { MAG_AWARD_SHOW = 4500000, MAG_AWARD_SLIDE = 250000 }; // us
static int MagAwardByName(const char* name) {
    for (int i = 0; name && i < mag_project.award_count; ++i)
        if (!strcmp(mag_project.awards[i].name, name)) return i;
    return -1;
}
static int MagAwardCount(void) { // kazanilanlar
    int n = 0;
    for (int i = 0; i < mag_project.award_count; ++i) n += mag_awards.earned[i] != 0;
    return n;
}
static const char* MagAwardText(int award, bool about) {
    char key[64];
    const MagAwardDef* d = &mag_project.awards[award];
    snprintf(key, sizeof(key), "award.%s/%s", d->name, about ? "about" : "title");
    return MagTr(key, about ? d->about : d->title);
}
static void MagAwardGive(int award) {
    if (mag_awards.earned[award]) return;
    mag_awards.earned[award] = 1;
    if (mag_awards.waiting < MAG_AWARD_QUEUE) mag_awards.queue[mag_awards.waiting++] = award;
}
bool Award(const char* name) {
    const int i = MagAwardByName(name);
    if (i < 0 || mag_awards.earned[i]) return false;
    MagAwardGive(i);
    return true;
}
bool Awarded(const char* name) {
    const int i = MagAwardByName(name);
    return i >= 0 && mag_awards.earned[i];
}
static void MagAwardsTick(void) {
    MagAwardState* a = &mag_awards;
    for (int i = (int)(mag_sim_tick % 8); i < mag_project.award_count; i += 8) {
        bool yes = false;
        const char* cond = mag_project.awards[i].cond;
        if (!a->earned[i] && cond[0] && MagScreenCond(cond, &yes) && yes) MagAwardGive(i);
    }
    if (!a->waiting) return;
    if (!a->shown_us) MagScreenSound(MAG_UIS_AWARD);
    a->shown_us += 1000000 / 60;
    if (a->shown_us < MAG_AWARD_SHOW) return;
    a->shown_us = 0;
    memmove(a->queue, a->queue + 1, sizeof(a->queue[0]) * (MAG_AWARD_QUEUE - 1));
    a->queue[--a->waiting] = 0;
}
static bool MagAwardsValidate(const MagAwardState* a) { // yuklenen kayit (snapshot_codec.c)
    if (a->waiting < 0 || a->waiting > MAG_AWARD_QUEUE || a->shown_us < 0) return false;
    for (int i = 0; i < a->waiting; ++i)
        if (a->queue[i] < 0 || a->queue[i] >= MAG_AWARD_LIMIT) return false;
    for (int i = 0; i < MAG_AWARD_LIMIT; ++i)
        if (a->earned[i] > 1) return false;
    return true;
}
// Bildirim: solda resim (yoksa vurgu cizgisi), kucuk ust yazi ve baslik. slide 0..1: ustten kayarak gelir. Oyun ve ornek ortak.
static void MagDrawAwardNote(int image, const char* title, f32 slide) {
    const int id = MAG_WIN_AWARD, font = MagWindowFont(id);
    const f32 W = (f32)mag_view_w, line = (f32)MagFontLine(font), icon = image >= 0 ? 44.0f : 0.0f;
    const char* head = MagText(MSG_AWARD);
    f32 w = fmaxf((f32)TextMeasure(font, title), (f32)TextMeasure(font, head)) + 40 + (icon > 0 ? icon + 12 : 0),
        h = 2 * line + 26;
    w = Clamp(w, 240, W - 40);
    f32 x = (W - w) * 0.5f, y = 24;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return;
    if (slide < 1) y = y < (f32)mag_view_h * 0.5f ? y - (y + h) * (1 - slide) : y + ((f32)mag_view_h - y) * (1 - slide);
    MagWindowPlate(id, x, y, w, h, 0x161C21);
    const u32 accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent);
    if (!mag_windows[id].image[0]) Rect(x, y, 3, h, accent);
    f32 left = x + 20;
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (im) {
        const f32 k = fminf(icon / (f32)im->width, icon / (f32)im->height);
        MagDrawImageScaled(image, 0, 0, im->width, im->height, left + (icon - (f32)im->width * k) * 0.5f,
                           y + (h - (f32)im->height * k) * 0.5f, k, k);
        left += icon + 12;
    }
    const f32 top = y + (h - 2 * line - 6) * 0.5f;
    MagWindowText(id, MSG_AWARD, left, top, accent, head);
    MagFontText(font, left, top + line + 6, MagWindowInk(id, 0xEBE9E3), title, 1);
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
}
static void MagAwardsDraw(void) {
    const MagAwardState* a = &mag_awards;
    if (!a->waiting || a->queue[0] >= mag_project.award_count) return;
    const i64 now = a->shown_us, end = MAG_AWARD_SHOW - now;
    f32 k = fminf(1, (f32)(now < end ? now : end) / (f32)MAG_AWARD_SLIDE);
    const MagAwardDef* d = &mag_project.awards[a->queue[0]];
    MagDrawAwardNote(d->image[0] ? MagLoadImage(d->image) : -1, MagAwardText(a->queue[0], false), 1 - (1 - k) * (1 - k));
}
