// Ekranin cizimi (screens.c icinden; Eksikler 9): yazi, dugme, gosterge bicimleri (dolu bar, simge dizisi, saat, kare seridi),
// secenek satiri, liste ve izgara, akan yazi (jenerik), onay kutusu. Oyun, editorun tuvali ve kucuk resimleri ayni fonksiyonu
// kullanir. Cizim durumu degistirmez: odak, sayfa ve kaydirma mag_screen'dedir (level: yigindaki sira, -1 editor, -2 gosterge).
enum { MAG_SCREEN_SAMPLE = -1, MAG_SCREEN_HUD_LEVEL = -2, MAG_ROLL_ROWS = 512 };
static u32 MagMix(u32 a, u32 b, int percent) { // a'dan b'ye yuzde
    u32 out = 0;
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    for (int k = 0; k < 24; k += 8)
        out |= (u32)(((int)((a >> k) & 255) * (100 - percent) + (int)((b >> k) & 255) * percent + 50) / 100) << k;
    return out;
}
static f32 mag_screen_alpha = 1; // giris animasyonu ve gosterge solmasi
static void MagScreenAlpha(f32 k) {
    MagFrameOpacity(mag_screen_alpha * k);
}
// Ustu cizili yazi (look=strike): degisen degerin eskisi, bosa cikan not.
static void MagScreenStrike(f32 x, f32 y, f32 w, f32 h, f32 s, u32 color) {
    if (w > 0) Rect(x - 2 * s, y + h * 0.45f, w + 4 * s, fmaxf(1, floorf(1.5f * s + 0.5f)), color);
}
static void MagScreenDrawText(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, const char* text, u32 color,
                              int align) {
    int font = MagScreenFont(d, it);
    f32 scale = r.s * (f32)it->size;
    if (scale < 0.05f) return;
    if (it->wrap) { // kutunun genisligine bolunur, ustten baslar; sigmayan satirlar cizilmez
        static char rows[48][MAG_WRAP_ROW];
        const f32 line = ((f32)MagFontLine(font) + 4) * scale;
        const int n = MagWrapText(font, text, (r.w - 12 * r.s) / scale, rows, 48);
        for (int i = 0; i < n && (f32)(i + 1) * line <= r.h + 0.5f; ++i) {
            const f32 w = (f32)TextMeasure(font, rows[i]) * scale;
            const f32 left = align == 1 ? r.x + (r.w - w) * 0.5f : align == 2 ? r.x + r.w - w - 6 * r.s : r.x + 6 * r.s;
            const f32 top = r.y + (f32)i * line + 2 * scale;
            MagFontText(font, left, top, color, rows[i], scale);
            if (it->look == 2) MagScreenStrike(left, top, w, (f32)MagFontLine(font) * scale, r.s, color);
        }
        return;
    }
    f32 tw = (f32)TextMeasure(font, text) * scale, th = (f32)MagFontLine(font) * scale;
    f32 x = align == 1 ? r.x + (r.w - tw) * 0.5f : align == 2 ? r.x + r.w - tw - 6 * r.s : r.x + 6 * r.s;
    f32 y = r.y + (r.h - th) * 0.5f + 2 * scale;
    MagFontText(font, x, y, color, text, scale);
    if (it->look == 2 && it->kind == SC_TEXT) MagScreenStrike(x, y, tw, th, r.s, color);
}
// Yazi verilen yere sigmiyorsa "..." ile kisalir (defterdeki uzun not); text yerinde degisir.
static void MagScreenFit(const MagScreenDef* d, const MagScreenItem* it, f32 s, f32 room, char* text) {
    const int font = MagScreenFont(d, it);
    const f32 scale = s * (f32)it->size;
    size_t n = strlen(text);
    if (scale < 0.05f || n < 4 || (f32)TextMeasure(font, text) * scale <= room) return;
    n -= 3;
    while (n) {
        --n;
        while (n && ((unsigned char)text[n] & 0xC0) == 0x80) --n; // UTF-8 harfinin basi
        memcpy(text + n, "...", 4);
        if ((f32)TextMeasure(font, text) * scale <= room) return;
    }
}
static void MagScreenFitRow(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, char* row) {
    MagScreenFit(d, it, r.s, r.w - 12 * r.s, row);
}
// Liste satiri: '\n' alt satir, '\t' (kalipta |) sonrasi saga yaslanir. row yerinde degisir.
static void MagScreenDrawRow(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, char* row, u32 color) {
    int lines = 1;
    for (const char* c = row; *c; ++c) lines += *c == '\n';
    MagScreenRect one = r;
    one.h = r.h / (f32)lines;
    if (lines > 1) { // cok satirli kart: satirlar yazinin boyunda, ortada
        const f32 line = ((f32)MagFontLine(MagScreenFont(d, it)) + 6) * r.s * (f32)it->size;
        if (line < one.h) {
            one.y = r.y + (r.h - line * (f32)lines) * 0.5f;
            one.h = line;
        }
    }
    for (int k = 0; k < lines; ++k) {
        char* end = strchr(row, '\n');
        if (end) *end = 0;
        char* right = strchr(row, '\t');
        f32 room = one.w - 12 * r.s;
        if (right) {
            *right++ = 0;
            MagScreenFit(d, it, r.s, room, right);
            MagScreenDrawText(d, it, one, right, color, 2);
            room -= (f32)TextMeasure(MagScreenFont(d, it), right) * r.s * (f32)it->size + 12 * r.s;
        }
        if (room > 8 * r.s) {
            MagScreenFit(d, it, r.s, room, row);
            MagScreenDrawText(d, it, one, row, k ? MagMix(color, d->panel, 30) : color, right ? 0 : it->align);
        }
        one.y += one.h;
        if (!end) break;
        row = end + 1;
    }
}
static u32 MagScreenShade(u32 own, u32 theme, u32 base) { // ogenin rengi, yoksa temanin, yoksa motorun
    return own ? own & 0xFFFFFF : theme ? theme & 0xFFFFFF : base;
}
static u32 MagScreenLift(u32 c) { // odaktaki liste: kendi renginin biraz acigi
    u32 out = 0;
    for (int k = 0; k < 24; k += 8) out |= (((c >> k) & 255) + (255 - ((c >> k) & 255)) / 14) << k;
    return out;
}
static void MagScreenImageFit(const char* ref, MagScreenRect r) { // orani korunarak kutuya sigar
    const int image = MagLoadImage(ref);
    const MagImage* im = MagImageAt(image);
    if (!im) return;
    const f32 s = fminf(r.w / (f32)im->width, r.h / (f32)im->height);
    MagDrawImageScaled(image, 0, 0, im->width, im->height, r.x + (r.w - (f32)im->width * s) * 0.5f,
                       r.y + (r.h - (f32)im->height * s) * 0.5f, s, s);
}
static void MagScreenOutline(MagScreenRect r, u32 color) {
    const f32 t = 2 * r.s;
    Rect(r.x, r.y, r.w, t, color);
    Rect(r.x, r.y + r.h - t, r.w, t, color);
    Rect(r.x, r.y, t, r.h, color);
    Rect(r.x + r.w - t, r.y, t, r.h, color);
}

// --- Dugme, secenek ---------------------------------------------------------------------------------------------------
static void MagScreenButton(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, bool focused, bool here, bool live) {
    char text[2100];
    const u32 chosen = MagScreenShade(it->select, d->select, 0x716044);
    u32 color = it->color ? it->color & 0xFFFFFF : d->text;
    if ((focused || here) && it->on) color = it->on & 0xFFFFFF;
    if (!live) color = d->dim;
    const char* picture = (focused || here) && it->active[0] ? it->active : it->image;
    const int align = it->align ? it->align : 1;
    if (picture[0] || it->look) { // 25.7d: gorselli ya da gorunmez dugme (resmin ustunde tiklanan yer)
        if (!live) MagScreenAlpha(0.45f);
        if (it->look == 3) // cerceve resmi: dokuz dilim, dugmenin boyuna uzar
            (void)MagPresentSkin(picture, r.x, r.y, r.w, r.h);
        else if (picture[0])
            MagScreenImageFit(picture, r);
        if (!live) MagScreenAlpha(1);
        // Odak: kendi gorseli, isareti ya da yazi rengi varsa cerceve cizilmez.
        if (focused && !it->active[0] && !it->marker[0] && !it->on) MagScreenOutline(r, d->accent);
    } else {
        Rect(r.x, r.y, r.w, r.h, focused ? d->accent : MagScreenShade(it->border, d->border, 0x34404B));
        Rect(r.x + 2 * r.s, r.y + 2 * r.s, r.w - 4 * r.s, r.h - 4 * r.s,
             focused || here ? chosen : MagScreenShade(it->fill, d->button, 0x2A333C));
    }
    if (it->marker[0] && focused) { // odak isareti: yazinin solunda
        const f32 size = fminf(r.h * 0.7f, 48 * r.s);
        MagScreenImageFit(it->marker, (MagScreenRect){r.x + 6 * r.s, r.y + (r.h - size) * 0.5f, size, size, r.s});
    }
    if (it->text[0]) MagScreenDrawText(d, it, r, MagScreenText(d, it, text, sizeof(text)), color, align);
}
static void MagScreenChoice(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, bool focused, bool live) {
    char text[2100], value[160];
    const u32 color = !live ? d->dim : it->color ? it->color & 0xFFFFFF : d->text;
    if (it->look != 1) {
        Rect(r.x, r.y, r.w, r.h, focused ? d->accent : MagScreenShade(it->border, d->border, 0x34404B));
        Rect(r.x + 2 * r.s, r.y + 2 * r.s, r.w - 4 * r.s, r.h - 4 * r.s,
             focused ? MagScreenShade(it->select, d->select, 0x716044) : MagScreenShade(it->fill, d->button, 0x2A333C));
    } else if (focused)
        MagScreenOutline(r, d->accent);
    const bool label = it->text[0] != 0;
    MagScreenRect left = r, right = r;
    left.w = r.w * 0.5f;
    left.x += 6 * r.s;
    if (label) {
        right.x = r.x + r.w * 0.5f;
        right.w = r.w * 0.5f;
        MagScreenDrawText(d, it, left, MagScreenText(d, it, text, sizeof(text)), color, 0);
    }
    (void)MagScreenPartOf(MagScreenPart(d, it, "options", it->options), MagScreenChoiceNow(it), value, sizeof(value));
    const u32 mark = focused ? d->accent : d->dim;
    MagScreenFit(d, it, r.s, right.w - 56 * r.s, value);
    MagScreenDrawText(d, it, right, value, it->on && focused ? it->on & 0xFFFFFF : color, 1);
    right.x += 4 * r.s;
    right.w -= 8 * r.s;
    MagScreenDrawText(d, it, right, "<", mark, 0);
    MagScreenDrawText(d, it, right, ">", mark, 2);
}

// --- Gosterge ---------------------------------------------------------------------------------------------------------
static f32 MagScreenFraction(const MagScreenItem* it) {
    i64 v = it->bind[0] ? MagScreenRead(it->bind) : 0;
    const i64 most = it->max_bind[0] ? MagScreenRead(it->max_bind) : it->max;
    if (mag_screen_sample && !v) return 0.7f; // tuvalde dolu kismin rengi gorunsun
    return most > 0 ? Clamp((f32)v / (f32)most, 0, 1) : 0;
}
// Dikdortgenin dolan parcasi; dir 0 saga, 1 sola, 2 yukari, 3 asagi.
static MagScreenRect MagScreenPartial(MagScreenRect r, f32 from, f32 to, int dir) {
    MagScreenRect o = r;
    if (dir < 2) {
        o.w = r.w * (to - from);
        o.x = dir ? r.x + r.w * (1 - to) : r.x + r.w * from;
    } else {
        o.h = r.h * (to - from);
        o.y = dir == 2 ? r.y + r.h * (1 - to) : r.y + r.h * from;
    }
    return o;
}
// Gorselin ayni parcasi, kutuya uzatilarak.
static void MagScreenImagePart(const char* ref, MagScreenRect r, f32 t, int dir, int frame, int frames) {
    const int image = MagLoadImage(ref);
    const MagImage* im = MagImageAt(image);
    if (!im || t <= 0) return;
    const int fw = im->width / (frames > 0 ? frames : 1), fh = im->height;
    int sx = 0, sy = 0, sw = fw, sh = fh;
    if (dir < 2) {
        sw = (int)lroundf((f32)fw * t);
        if (dir) sx = fw - sw;
    } else {
        sh = (int)lroundf((f32)fh * t);
        if (dir == 2) sy = fh - sh;
    }
    if (sw < 1 || sh < 1) return;
    const f32 kx = r.w / (f32)fw, ky = r.h / (f32)fh;
    MagDrawImageScaled(image, frame * fw + sx, sy, sw, sh, r.x + (f32)sx * kx, r.y + (f32)sy * ky, kx, ky);
}
// Saat: tepeden saat yonunde dolmayan dilim karartilir (yetenegin bekleme suresi simgenin ustunde).
static void MagScreenClock(MagScreenRect r, f32 t, u32 color) {
    if (t >= 1) return;
    const f32 step = fmaxf(1, floorf(2 * r.s + 0.5f));
    for (f32 y = 0; y < r.h; y += step) {
        f32 run = -1;
        for (f32 x = 0;; x += step) {
            bool in = x < r.w;
            if (in) {
                f32 a = atan2f(x + step * 0.5f - r.w * 0.5f, -(y + step * 0.5f - r.h * 0.5f)) / 6.2831853f;
                in = (a < 0 ? a + 1 : a) >= t;
            }
            if (in && run < 0) run = x;
            if (!in && run >= 0) {
                Rect(r.x + run, r.y + y, fminf(x, r.w) - run, fminf(step, r.h - y), color);
                run = -1;
            }
            if (x >= r.w) break;
        }
    }
}
static int MagScreenGhostSlot(const MagScreenDef* d, int index) { // izi olan kacinci gosterge (mag_hud.ghost sirasi)
    int k = 0;
    for (int i = 0; i < index; ++i) k += d->item[i].kind == SC_GAUGE && d->item[i].ghost != 0;
    return k < MAG_HUD_GHOSTS ? k : -1;
}
static void MagScreenGauge(const MagScreenDef* d, int index, MagScreenRect r, bool focused, int level) {
    const MagScreenItem* it = &d->item[index];
    char text[2100];
    const f32 t = MagScreenFraction(it);
    const u32 color = it->color ? it->color & 0xFFFFFF : d->text,
              track = focused ? MagScreenShade(it->select, d->select, 0x716044) : MagScreenShade(it->track, d->border, 0x34404B);
    u32 fill = it->fill ? it->fill & 0xFFFFFF : d->accent;
    if (it->pulse && t * 100 <= (f32)it->pulse && !mag_screen_sample) // azalinca yanip soner; parlama secenegiyle hafifler
        fill = MagMix(fill, 0xFFFFFF, (int)((sinf((f32)(mag_sim_tick % 6000) * 0.14f) * 0.5f + 0.5f) * 55 * MagFlashScale()));
    const int look = it->kind == SC_SLIDER ? SG_LINE : it->look == SG_LINE && (it->fill_image[0] || it->dir) ? SG_FULL : it->look;
    f32 ghost = 0;
    if (it->ghost) {
        const int slot = MagScreenGhostSlot(d, index);
        ghost = mag_screen_sample ? fminf(1, t + 0.15f) : level == MAG_SCREEN_HUD_LEVEL && slot >= 0 ? mag_hud.ghost[slot] : 0;
    }
    switch (look) {
    case SG_HIDDEN: return;
    case SG_LINE: // ince cizgi: ilk gosterge bicimi, kaydirici da boyle
        Rect(r.x, r.y, r.w, r.h, track);
        if (ghost > t) Rect(r.x + r.w * t, r.y + r.h - 6 * r.s, r.w * (ghost - t), 6 * r.s, it->ghost & 0xFFFFFF);
        Rect(r.x, r.y + r.h - 6 * r.s, r.w * t, 6 * r.s, fill);
        break;
    case SG_FULL: {
        if (!it->image[0] || it->track) Rect(r.x, r.y, r.w, r.h, track);
        if (ghost > t) {
            const MagScreenRect g = MagScreenPartial(r, t, ghost, it->dir);
            Rect(g.x, g.y, g.w, g.h, it->ghost & 0xFFFFFF);
        }
        if (it->fill_image[0])
            MagScreenImagePart(it->fill_image, r, t, it->dir, 0, 1);
        else {
            const MagScreenRect p = MagScreenPartial(r, 0, t, it->dir);
            if (p.w > 0 && p.h > 0) Rect(p.x, p.y, p.w, p.h, fill);
        }
        for (int k = 1; k < it->notches; ++k) { // bolmeler
            const f32 at = (f32)k / (f32)it->notches;
            if (it->dir < 2)
                Rect(r.x + r.w * at - r.s, r.y, 2 * r.s, r.h, track);
            else
                Rect(r.x, r.y + r.h * at - r.s, r.w, 2 * r.s, track);
        }
        if (it->image[0]) { // cerceve en ustte
            const int image = MagLoadImage(it->image);
            const MagImage* im = MagImageAt(image);
            if (im) MagDrawImageScaled(image, 0, 0, im->width, im->height, r.x, r.y, r.w / (f32)im->width, r.h / (f32)im->height);
        }
    } break;
    case SG_DOTS: { // simge dizisi: image bos, fill_image dolu simge; resimsizse kareler
        const int n = it->notches > 0 ? it->notches : 5;
        const f32 gap = 4 * r.s, along = (it->dir < 2 ? r.w : r.h);
        const f32 size = fminf(it->dir < 2 ? r.h : r.w, (along - gap * (f32)(n - 1)) / (f32)n);
        for (int k = 0; k < n; ++k) {
            const f32 at = (size + gap) * (f32)k, part = Clamp(t * (f32)n - (f32)k, 0, 1);
            MagScreenRect one = {it->dir == 0   ? r.x + at
                                 : it->dir == 1 ? r.x + r.w - at - size
                                                : r.x,
                                 it->dir == 2   ? r.y + r.h - at - size
                                 : it->dir == 3 ? r.y + at
                                                : r.y + (it->dir < 2 ? (r.h - size) * 0.5f : 0),
                                 size, size, r.s};
            if (it->image[0])
                MagScreenImageFit(it->image, one);
            else
                Rect(one.x, one.y, size, size, track);
            if (it->fill_image[0])
                MagScreenImagePart(it->fill_image, one, part, it->dir, 0, 1);
            else if (part > 0) {
                const MagScreenRect p = MagScreenPartial(one, 0, part, it->dir);
                Rect(p.x, p.y, p.w, p.h, fill);
            }
        }
    } break;
    case SG_CLOCK:
        if (it->image[0])
            MagScreenImageFit(it->image, r);
        else
            Rect(r.x, r.y, r.w, r.h, fill);
        MagScreenAlpha(it->image[0] ? 0.72f : 1);
        MagScreenClock(r, t, MagScreenShade(it->track, 0, 0x101419));
        MagScreenAlpha(1);
        break;
    case SG_FRAMES: { // kare seridi: bos -> dolu
        const int n = it->frames > 1 ? it->frames : 1;
        MagScreenImagePart(it->image, r, 1, 0, (int)lroundf(t * (f32)(n - 1)), n);
    } break;
    }
    if (it->text[0]) MagScreenDrawText(d, it, r, MagScreenText(d, it, text, sizeof(text)), color, it->align);
}

// --- Liste ve izgara --------------------------------------------------------------------------------------------------
static void MagScreenList(const MagScreenDef* d, int index, MagScreenRect r, bool focused, int level) {
    const MagScreenItem* it = &d->item[index];
    static char rows[MAG_SCREEN_LIST][MAG_SCREEN_ROW];
    static int ids[MAG_SCREEN_LIST];
    const u32 chosen = MagScreenShade(it->select, d->select, 0x716044), color = it->color ? it->color & 0xFFFFFF : d->text,
              fill = it->fill ? it->fill & 0xFFFFFF : 0x232B33, back = focused ? MagScreenLift(fill) : fill;
    const int n = mag_screen_empty == index ? 0 : MagScreenListOf(d, it, rows, ids, MAG_SCREEN_LIST);
    const int slot = MagScreenListSlot(d, index), cols = it->cols > 0 ? it->cols : 1;
    const int scroll = level >= 0 ? mag_screen.scroll[level][slot] : 0, select = level >= 0 ? mag_screen.select[level][slot] : 0;
    const f32 row_h = r.h / (f32)it->rows, col_w = r.w / (f32)cols;
    if (it->look != SL_HIDDEN) Rect(r.x, r.y, r.w, r.h, back);
    bool pictures = !strcmp(it->source, "saves"); // hicbir satirin resmi yoksa resim yeri ayrilmaz
    for (int k = 0; k < n && !pictures && it->look == SL_PICTURE && !it->cols; ++k)
        pictures = MagImageAt(MagScreenRowPicture(it, ids[k])) != NULL;
    for (int k = 0; k < it->rows * cols; ++k) {
        const int at = scroll + k;
        MagScreenRect rr = {r.x + col_w * (f32)(k % cols), r.y + row_h * (f32)(k / cols), col_w, row_h, r.s};
        const bool grid = it->cols > 0;
        if (grid) { // hucreler arasi bosluk; bos hucre de gorunur
            const f32 pad = 3 * r.s;
            rr.x += pad, rr.y += pad, rr.w -= 2 * pad, rr.h -= 2 * pad;
            if (it->cell[0])
                (void)MagPresentSkin(it->cell, rr.x, rr.y, rr.w, rr.h);
            else if (it->look != SL_HIDDEN)
                Rect(rr.x, rr.y, rr.w, rr.h, MagMix(back, 0x000000, 25));
        } else if (at >= n)
            break;
        if (at >= n) continue;
        const bool current = at == select;
        if (current && !grid) Rect(rr.x, rr.y, rr.w, rr.h, focused ? chosen : MagMix(back, chosen, 45));
        if (current && grid) {
            if (!it->cell[0]) Rect(rr.x, rr.y, rr.w, rr.h, focused ? chosen : MagMix(back, chosen, 45));
            MagScreenOutline(rr, focused ? d->accent : MagMix(back, d->accent, 50));
        }
        const int picture = it->look == SL_PICTURE || grid ? MagScreenRowPicture(it, ids[at]) : -1;
        if (grid) {
            const MagImage* im = MagImageAt(picture);
            char count[16] = "";
            if (!strcmp(it->source, "inventory")) {
                const int have = mag_screen_sample ? (at ? 1 : 2) : ItemCount(ids[at]);
                if (have > 1) sprintf_s(count, sizeof(count), "%d", have);
            }
            if (im) {
                const f32 size = fminf(rr.w, rr.h) * 0.8f, s = fminf(size / (f32)im->width, size / (f32)im->height);
                MagDrawImageScaled(picture, 0, 0, im->width, im->height, rr.x + (rr.w - (f32)im->width * s) * 0.5f,
                                   rr.y + (rr.h - (f32)im->height * s) * 0.5f, s, s);
            } else { // resimsiz: adi
                MagScreenFitRow(d, it, rr, rows[at]);
                MagScreenDrawText(d, it, rr, rows[at], color, 1);
            }
            if (count[0]) {
                MagScreenRect low = {rr.x, rr.y + rr.h * 0.6f, rr.w, rr.h * 0.4f, r.s};
                MagScreenDrawText(d, it, low, count, color, 2);
            }
            continue;
        }
        if (it->look == SL_PICTURE && pictures) { // satirin solunda resim (kayitta ekran goruntusu, cantada esya)
            const f32 pad = 4 * r.s, ph = rr.h - 2 * pad, pw = !strcmp(it->source, "saves") ? ph * 16 / 9 : ph;
            const MagImage* im = MagImageAt(picture);
            if (im) {
                const f32 s = fminf(pw / (f32)im->width, ph / (f32)im->height);
                MagDrawImageScaled(picture, 0, 0, im->width, im->height, rr.x + pad + (pw - (f32)im->width * s) * 0.5f,
                                   rr.y + pad + (ph - (f32)im->height * s) * 0.5f, s, s);
            } else
                Rect(rr.x + pad, rr.y + pad, pw, ph, MagMix(back, 0x000000, 30));
            rr.x += pw + 2 * pad;
            rr.w -= pw + 2 * pad;
        }
        MagScreenDrawRow(d, it, rr, rows[at], color);
    }
    if (n > it->rows * cols) { // uzun liste: sagda konum cizgisi
        const f32 all = (f32)((n + cols - 1) / cols), first = (f32)(scroll / cols), bar = r.h * (f32)it->rows / all;
        Rect(r.x + r.w - 3 * r.s, r.y + r.h * first / all, 3 * r.s, bar, MagMix(back, d->accent, 60));
    }
    if (!n) {
        MagScreenRect rr = {r.x, r.y, r.w, row_h, r.s};
        MagScreenDrawText(d, it, rr,
                          it->empty[0] ? MagScreenPart(d, it, "empty", it->empty) : MagText(MagScreenEmptyMessage(it->source)),
                          d->dim, it->align);
    }
}

// --- Akan yazi --------------------------------------------------------------------------------------------------------
// Kaynak: source=@item.x belgesinin sayfalari ya da text=. "* " ile baslayan satir baslik (vurgu rengi).
static int MagScreenRollRows(const MagScreenDef* d, const MagScreenItem* it, char rows[][MAG_WRAP_ROW], int cap) {
    static char all[MAG_ITEM_PAGES * (MAG_ITEM_PAGE + 4)];
    all[0] = 0;
    if (it->source[0] == '@') {
        const int item = MagContentOrdinal(it->source, MAG_CONTENT_ITEM);
        if (item >= 0 && item < MAG_ITEM_LIMIT)
            for (int p = 0; p < mag_item_extra[item].pages; ++p) {
                if (all[0]) strcat_s(all, sizeof(all), "\n\n");
                strcat_s(all, sizeof(all), MagKitPage(item, p));
            }
    } else
        (void)MagScreenText(d, it, all, sizeof(all));
    return MagWrapText(MagScreenFont(d, it), all, (it->w - 12) / (f32)it->size, rows, cap);
}
static f32 MagScreenRollLine(const MagScreenDef* d, const MagScreenItem* it) { // tasarim pikseli
    return ((f32)MagFontLine(MagScreenFont(d, it)) + 6) * (f32)it->size;
}
static char mag_roll_rows[MAG_ROLL_ROWS][MAG_WRAP_ROW];
static void MagScreenRoll(const MagScreenDef* d, const MagScreenItem* it, MagScreenRect r, int level) {
    const int n = MagScreenRollRows(d, it, mag_roll_rows, MAG_ROLL_ROWS), font = MagScreenFont(d, it);
    const f32 line = MagScreenRollLine(d, it) * r.s, scale = r.s * (f32)it->size, edge = fminf(48 * r.s, r.h * 0.2f);
    const f32 at = level >= 0 ? mag_screen.roll[level] * r.s : r.h; // editorde yazinin basi ustte
    for (int i = 0; i < n; ++i) {
        const f32 y = r.y + r.h - at + (f32)i * line;
        if (y < r.y || y + line > r.y + r.h || !mag_roll_rows[i][0]) continue;
        const bool head = !strncmp(mag_roll_rows[i], "* ", 2);
        const char* text = mag_roll_rows[i] + (head ? 2 : 0);
        const f32 w = (f32)TextMeasure(font, text) * scale;
        if (level >= 0) MagScreenAlpha(Clamp(fminf(y - r.y, r.y + r.h - y - line) / edge, 0, 1)); // kenarda solar
        MagFontText(font,
                    it->align == 1   ? r.x + (r.w - w) * 0.5f
                    : it->align == 2 ? r.x + r.w - w - 6 * r.s
                                     : r.x + 6 * r.s,
                    y,
                    head        ? d->accent
                    : it->color ? it->color & 0xFFFFFF
                                : d->text,
                    text, scale);
    }
    MagScreenAlpha(1);
}

// --- Onay kutusu (motor penceresi 'confirm') --------------------------------------------------------------------------
typedef struct {
    f32 x, y, w, h, by, bw, bh, bx[2];
} MagConfirmPlace;
static MagConfirmPlace MagConfirmLayout(const char* yes, const char* no) {
    MagConfirmPlace p = {0};
    p.w = fminf(520, (f32)mag_view_w - 32), p.h = 168;
    p.x = ((f32)mag_view_w - p.w) * 0.5f, p.y = ((f32)mag_view_h - p.h) * 0.5f;
    (void)MagWindowRect(MAG_WIN_CONFIRM, &p.x, &p.y, &p.w, &p.h);
    p.bh = (f32)MagFontLine(MagFontCurrent()) + 20;
    p.bw = fminf(fmaxf(130, (f32)(TextWidth(yes) > TextWidth(no) ? TextWidth(yes) : TextWidth(no)) + 36), (p.w - 56) * 0.5f);
    p.by = p.y + p.h - p.bh - 20;
    p.bx[0] = p.x + p.w * 0.5f - p.bw - 8;
    p.bx[1] = p.x + p.w * 0.5f + 8;
    return p;
}
static void MagDrawConfirmView(const char* text, const char* yes, const char* no, int pick) { // pick 0 hayir, 1 evet
    const int id = MAG_WIN_CONFIRM, font = MagWindowFont(id);
    const MagConfirmPlace p = MagConfirmLayout(yes, no);
    const u8 before = mag_frame_fade;
    if (!mag_screen_sample) {
        MagFrameOpacity(0.55f);
        Rect(0, 0, (f32)mag_view_w, (f32)mag_view_h, 0x05070A);
    }
    MagFrameOpacity(1);
    MagUiHitAdd(2, id, -1, -1, p.x, p.y, p.w, p.h);
    (void)MagWindowFrame(id, p.x, p.y, p.w, p.h, 0x20272F);
    static char rows[4][MAG_WRAP_ROW];
    const int n = MagWrapText(font, text, p.w - 56, rows, 4);
    const f32 line = (f32)MagFontLine(font) + 5, top = p.y + (p.by - p.y - line * (f32)n) * 0.5f;
    for (int i = 0; i < n; ++i)
        MagFontText(font, floorf(p.x + (p.w - (f32)TextMeasure(font, rows[i])) * 0.5f), floorf(top + line * (f32)i),
                    MagWindowInk(id, 0xEBE9E3), rows[i], 1);
    for (int k = 0; k < 2; ++k) { // evet solda, hayir sagda
        const bool on = k == 0 ? pick != 0 : pick == 0;
        const char* word = k ? no : yes;
        Rect(p.bx[k], p.by, p.bw, p.bh, on ? MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent) : 0x34404B);
        Rect(p.bx[k] + 2, p.by + 2, p.bw - 4, p.bh - 4, on ? MagWindowPart(id, MAG_INK_SELECT, 0x716044) : 0x2A333C);
        MagWindowText(id, k ? MSG_CONFIRM_NO : MSG_CONFIRM_YES, floorf(p.bx[k] + (p.bw - (f32)TextWidth(word)) * 0.5f),
                      floorf(p.by + 10),
                      on ? MagWindowPart(id, MAG_INK_CHOSEN, 0xFFF4DA) : MagWindowPart(id, MAG_INK_CHOICE, 0xC9CED2), word);
    }
    mag_frame_fade = before;
}

// --- Ekran ------------------------------------------------------------------------------------------------------------
static int MagScreenAgeMs(int level) {
    if (level < 0) return 1 << 24; // editor ve gosterge: animasyon bitmis
    const uint64_t age = mag_sim_tick > mag_screen.opened[level] ? mag_sim_tick - mag_screen.opened[level] : 0;
    return age > 600000 ? 10000000 : (int)(age * 1000 / 60);
}
static void MagScreenBackdrop(const MagScreenDef* d, f32 vw, f32 vh, int level) { // arkada donen sahne (icerik turu cinema)
    const int asset = MagFindContent(d->backdrop + 1);
    const MagCinemaDef* c = asset >= 0 && mag_project.entries[asset].type == MAG_CONTENT_CINEMA ? MagCinemaDefOf(asset) : NULL;
    if (!c || !c->ok || c->length <= 0) return;
    int ms = level < 0 ? 0 : MagScreenAgeMs(level);
    if (c->loop >= 0 && c->loop < c->length && ms >= c->length)
        ms = c->loop + (ms - c->loop) % (c->length - c->loop);
    else if (ms > c->length)
        ms %= c->length;
    Rect(0, 0, vw, vh, c->back);
    MagCinemaScene(c, (f32)ms, 0, 0, vw, vh, 0, 0);
}
// Ekrani verilen gorunume cizer. focus: odakli oge (-1 yok); level: yigindaki sira ya da MAG_SCREEN_SAMPLE / HUD_LEVEL.
static void MagScreenDrawDef(const MagScreenDef* d, f32 vw, f32 vh, int focus, int level) {
    if (!d || !d->ok) {
        Text(16, 16, 0xF26B7A, d ? d->error : "SCREEN missing");
        return;
    }
    const u8 before = mag_frame_fade;
    const int outer = mag_screen_level, age = MagScreenAgeMs(level);
    const f32 enter = d->enter && age < d->enter_ms ? (f32)age / (f32)d->enter_ms : 1;
    MagScreenRect view = MagScreenView(d, vw, vh);
    mag_screen_level = level;
    if (d->enter == 2) view.y += (1 - enter) * (1 - enter) * 32 * view.s; // yukari dogru belirir
    mag_screen_alpha = enter * (level == MAG_SCREEN_HUD_LEVEL ? MagHudOpacity() : 1);
    MagScreenAlpha(1);
    if (d->backdrop[0]) MagScreenBackdrop(d, vw, vh, level);
    char text[2100];
    const int page = MagScreenPage();
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        if (!MagScreenSeen(d, i, page)) continue;
        const MagScreenRect r = MagScreenBox(d, i, view);
        const u32 fill = it->fill ? it->fill & 0xFFFFFF : d->panel, color = it->color ? it->color & 0xFFFFFF : d->text;
        const bool focused = i == focus, live = MagScreenLive(d, i);
        MagUiHitAdd(1, 0, d->asset, i, r.x, r.y, r.w, r.h);
        switch (it->kind) {
        case SC_PANEL:
            if (it->look == 1 || (it->image[0] && MagPresentSkin(it->image, r.x, r.y, r.w, r.h))) break; // gorunmez ya da resimli
            if (!it->look) Rect(r.x + 4 * r.s, r.y + 6 * r.s, r.w, r.h, 0x101419);
            Rect(r.x, r.y, r.w, r.h, fill);
            if (!it->look) Rect(r.x, r.y, 3 * r.s, r.h, MagScreenShade(it->border, 0, d->accent));
            break;
        case SC_TEXT: MagScreenDrawText(d, it, r, MagScreenText(d, it, text, sizeof(text)), color, it->align); break;
        case SC_IMAGE: {
            const f32 size = fminf(r.w, r.h);
            if (!strcmp(it->image, "@SELECTED")) { // secili esya; editorun tuvalinde ilk esyanin resmi
                const int item = mag_screen_sample ? 0 : mag_screen.item;
                if (mag_screen_sample)
                    MagPictureFit(mag_items[0].defined ? mag_items[0].image : -1, r.x + (r.w - size) * 0.5f,
                                  r.y + (r.h - size) * 0.5f, size);
                else if (item >= 0 && ItemCount(item) > 0)
                    MagItemPicture(item, r.x + (r.w - size) * 0.5f, r.y + (r.h - size) * 0.5f, size);
            } else if (!strcmp(it->image, "@SLOT")) { // secili kaydin ekran resmi
                const int image = MagScreenSlotPicture(mag_screen.slot);
                const MagImage* im = MagImageAt(image);
                if (im) {
                    const f32 s = fminf(r.w / (f32)im->width, r.h / (f32)im->height);
                    MagDrawImageScaled(image, 0, 0, im->width, im->height, r.x + (r.w - (f32)im->width * s) * 0.5f,
                                       r.y + (r.h - (f32)im->height * s) * 0.5f, s, s);
                } else if (mag_screen_sample)
                    Rect(r.x, r.y, r.w, r.h, MagMix(d->panel, 0x000000, 30));
            } else
                MagScreenImageFit(it->image, r);
        } break;
        case SC_BUTTON: MagScreenButton(d, it, r, focused, MagScreenHere(it, page), live); break;
        case SC_CHOICE: MagScreenChoice(d, it, r, focused, live); break;
        case SC_TOGGLE: {
            const bool on = mag_screen_sample || (it->bind[0] && MagScreenRead(it->bind) != 0);
            MagScreenRect left = {r.x, r.y, r.w - r.h, r.h, r.s}; // yazi isigin solunda
            const u32 chosen = MagScreenShade(it->select, d->select, 0x716044);
            Rect(r.x, r.y, r.w, r.h, focused ? chosen : MagScreenShade(it->fill, d->button, 0x34404B));
            Rect(r.x + r.w - r.h + 6 * r.s, r.y + 6 * r.s, r.h - 12 * r.s, r.h - 12 * r.s,
                 on ? MagScreenShade(it->on, 0, 0x71CBA5) : MagScreenShade(it->off, 0, 0x9B6871));
            MagScreenDrawText(d, it, left, MagScreenText(d, it, text, sizeof(text)), live ? color : d->dim, it->align);
        } break;
        case SC_SLIDER:
        case SC_GAUGE: MagScreenGauge(d, i, r, focused, level); break;
        case SC_LIST: MagScreenList(d, i, r, focused, level); break;
        case SC_ROLL: MagScreenRoll(d, it, r, level); break;
        case SC_MAP: {
            if (it->look != 1) Rect(r.x, r.y, r.w, r.h, it->fill ? fill : 0x1A2026);
            MagMapStyle st = {d->accent, it->here, it->room, it->unknown, it->link,
                              color,     d->dim,   it->box,  it->text,    level >= 0 ? mag_screen.floor : 0,
                              it->marker};
            MagKitDrawMap(r.x, r.y, r.w, r.h, r.s, &st);
        } break;
        }
    }
    mag_screen_alpha = 1;
    mag_screen_level = outer;
    mag_frame_fade = before;
}
