// Animator: sprite sayfasi alani.
// Sprite sayfasi duzenleyici (Asama 19.1). Solda sayfa (izgara, klibin hucreleri, tekerlekle kaydirma), sagda buyutulmus
// kare ve noktalari, altta zaman seridi (kare genisligi suresiyle orantili, sag kenar surukelenir). Sayi yazilmaz.
typedef struct {
    f32 sx, sy, scale, fx, fy, fscale, per_ms;
    int sw, sh, tx, ty, tw, th, columns, rows;
} ExGeo;
enum { EX_TOOL_CELLS, EX_TOOL_SLICE, EX_TOOL_PIVOT, EX_TOOL_HAND, EX_TOOL_FOOT };
static int ex_drag, ex_drag_c0, ex_drag_r0, ex_drag_c1, ex_drag_frame, ex_drag_ms;
static f32 ex_drag_x0, ex_drag_y0, ex_drag_x1, ex_drag_y1, ex_drag_per_ms, ex_drag_left, ex_scroll;
static int ExClipTotalMs(int clip) {
    int total = 0;
    for (int f = 0; f < ex.anim.clips[clip].count; ++f) total += ExFrameMs(clip, f);
    return total;
}
static bool ExGeometry(int w, int h, ExGeo* g) {
    memset(g, 0, sizeof(*g));
    if (ex.anim.width < 1 || ex.anim.height < 1) return false;
    const MagImage* image = ExSheetImage();
    g->th = 40;
    g->tx = 8;
    g->ty = h - g->th - 8;
    g->tw = w - 16;
    int top = 8, area = g->ty - 8 - top;
    g->sw = (w - 24) * 3 / 5;
    g->sh = area;
    if (area < 40 || g->sw < 40 || g->tw < 40) return false;
    g->sx = 8;
    g->sy = (f32)top;
    if (image) {
        g->columns = image->width / ex.anim.width;
        g->rows = image->height / ex.anim.height;
        g->scale = fminf(8, fminf((f32)g->sw / (f32)image->width, 72.0f / (f32)ex.anim.height));
        f32 limit = image->height * g->scale - (f32)g->sh;
        if (ex_scroll > limit) ex_scroll = limit;
        if (ex_scroll < 0) ex_scroll = 0;
    }
    int fw = w - 24 - g->sw;
    g->fscale = fminf(16, fminf((fw - 16.0f) / (f32)ex.anim.width, (area - 40.0f) / (f32)ex.anim.height));
    if (g->fscale < 0.25f) g->fscale = 0.25f;
    g->fx = 16.0f + g->sw + (fw - ex.anim.width * g->fscale) * 0.5f;
    g->fy = top + 28.0f + (area - 40.0f - ex.anim.height * g->fscale) * 0.5f;
    const MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
    int total = c->defined ? ExClipTotalMs(ex_selected_clip) * 5 / 4 : 1000;
    g->per_ms = ex_drag == 3 ? ex_drag_per_ms : (f32)g->tw / (f32)(total > 1000 ? total : 1000);
    return true;
}
static void ExOutline(f32 x, f32 y, f32 w, f32 h, f32 t, u32 color) {
    Rect(x, y, w, t, color);
    Rect(x, y + h - t, w, t, color);
    Rect(x, y, t, h, color);
    Rect(x + w - t, y, t, h, color);
}
static f32 ExBoxWidth(const ExGeo* g, int frame) {
    int ms = ex_drag == 3 && frame == ex_drag_frame ? ex_drag_ms : ExFrameMs(ex_selected_clip, frame);
    return fmaxf(8.0f, (f32)ms * g->per_ms);
}
static void ExPaintSheet(int w, int h) {
    ExGeo g;
    if (!ExGeometry(w, h, &g)) {
        Text(12, 12, 0xFFD27A, "PENCERE ÇOK KÜÇÜK");
        return;
    }
    int id = ex.sheet[0] ? MagLoadImage(ex.sheet) : -1;
    const MagImage* image = MagImageAt(id);
    const MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
    int cw = ex.anim.width, ch = ex.anim.height;
    f32 fw = cw * g.scale, fh = ch * g.scale, oy = g.sy - ex_scroll;
    if (image) {
        MagDrawImageScaled(id, 0, 0, image->width, image->height, g.sx, oy, g.scale, g.scale);
        u32 grid = 0x3A4652;
        if (ex_drag == 2) {
            int dx = (int)fabsf(ex_drag_x1 - ex_drag_x0), dy = (int)fabsf(ex_drag_y1 - ex_drag_y0);
            if (dx > 0 && dy > 0) {
                cw = ExSnapDivisor(image->width, dx);
                ch = ExSnapDivisor(image->height, dy);
                grid = 0x71CBA5;
            }
        }
        for (int x = 0; x <= image->width; x += cw) Rect(g.sx + x * g.scale, oy, 1, image->height * g.scale, grid);
        for (int y = 0; y <= image->height; y += ch) Rect(g.sx, oy + y * g.scale, image->width * g.scale, 1, grid);
        if (ex_drag == 2)
            ExOutline(g.sx + fminf(ex_drag_x0, ex_drag_x1) * g.scale, oy + fminf(ex_drag_y0, ex_drag_y1) * g.scale,
                      fabsf(ex_drag_x1 - ex_drag_x0) * g.scale, fabsf(ex_drag_y1 - ex_drag_y0) * g.scale, 2, 0x71CBA5);
        else if (c->defined && ex_drag != 1)
            for (int d = 0; d < 4; ++d)
                for (int f = 0; f < c->count; ++f) {
                    bool here = d == ex_selected_direction;
                    ExOutline(g.sx + (c->column + f) * fw, oy + (c->row + d) * fh, fw, fh, here ? 2.0f : 1.0f,
                              here ? (f == ex_selected_frame ? 0xFFD27A : 0xBFA77A) : 0x5E7C99);
                }
        if (ex_drag == 1) {
            int a = ex_drag_c0 < ex_drag_c1 ? ex_drag_c0 : ex_drag_c1, b = ex_drag_c0 < ex_drag_c1 ? ex_drag_c1 : ex_drag_c0;
            for (int col = a; col <= b; ++col) ExOutline(g.sx + col * fw, oy + ex_drag_r0 * fh, fw, fh, 2, 0x71CBA5);
        }
    }
    // Sayfa alaninin disi ortulur; sag tarafta kare, altta serit.
    Rect(0, 0, (f32)w, g.sy, 0x151B22);
    Rect(0, g.sy + g.sh, (f32)w, (f32)h - (g.sy + g.sh), 0x151B22);
    Rect(g.sx + g.sw, 0, (f32)w - (g.sx + g.sw), (f32)h, 0x151B22);
    if (!image) Text(g.sx, g.sy, 0xFFD27A, "SAYFA GORSELI YOK: ASAGIDAN SECIN");
    Text(16.0f + g.sw, 10, 0xFFD27A, "PIVOT");
    Text(100.0f + g.sw, 10, 0x71CBA5, "EL");
    Text(148.0f + g.sw, 10, 0x6FB7FF, "AYAK");
    Rect(g.fx - 1, g.fy - 1, cw * g.fscale + 2, ch * g.fscale + 2, 0x2A3440);
    cw = ex.anim.width;
    ch = ex.anim.height;
    if (image && c->defined)
        MagDrawImageScaled(id, (c->column + ex_selected_frame) * cw, (c->row + ex_selected_direction) * ch, cw, ch, g.fx, g.fy,
                           g.fscale, g.fscale);
    static const u32 colors[MAG_POINT_COUNT] = {0xFFD27A, 0x71CBA5, 0x6FB7FF};
    for (int k = 0; k < MAG_POINT_COUNT && c->defined; ++k) {
        const MagAnimPoint* p = MagAnimPointAt(&ex.anim, k, ex_selected_clip, ex_selected_direction, ex_selected_frame);
        f32 px, py;
        u32 color;
        if (p) {
            px = p->x;
            py = p->y;
            color = p == &ex.anim.points[k][ex_selected_clip][ex_selected_direction][ex_selected_frame]
                        ? colors[k]
                        : (colors[k] >> 1) & 0x7F7F7F;
        } else if (k == MAG_POINT_PIVOT) {
            px = cw * 0.5f;
            py = (f32)ch;
            color = 0x6A737D;
        } else
            continue;
        f32 x = g.fx + px * g.fscale, y = g.fy + py * g.fscale;
        if (k == MAG_POINT_PIVOT) {
            Rect(x - 7, y - 1, 15, 3, color);
            Rect(x - 1, y - 7, 3, 15, color);
        } else
            ExOutline(x - 4, y - 4, 9, 9, 2, color);
    }
    Rect((f32)g.tx, (f32)g.ty, (f32)g.tw, (f32)g.th, 0x1F2731);
    if (c->defined) {
        f32 x = (f32)g.tx;
        for (int f = 0; f < c->count; ++f) {
            f32 bw = ExBoxWidth(&g, f);
            int ms = ex_drag == 3 && f == ex_drag_frame ? ex_drag_ms : ExFrameMs(ex_selected_clip, f);
            Rect(x + 1, g.ty + 2.0f, bw - 2, g.th - 4.0f, f == ex_selected_frame ? 0x4A5F73 : c->ms[f] ? 0x3B4A3A : 0x2E3A46);
            Rect(x + bw - 3, g.ty + 2.0f, 2, g.th - 4.0f, 0xBFA77A);
            for (int e = 0; e < ex.anim.event_count; ++e)
                if (ex.anim.events[e].clip == ex_selected_clip && ex.anim.events[e].frame == f)
                    Rect(x + 3, g.ty + 3.0f, 5, 5, 0x71CBA5);
            char label[32];
            if (bw > 110)
                snprintf(label, sizeof(label), "%d  %dMS", f + 1, ms);
            else
                snprintf(label, sizeof(label), "%d", f + 1);
            if (bw > 14) Text(x + 6, g.ty + 14.0f, 0xE6E6E6, label);
            x += bw;
        }
    } else
        Text(g.tx + 6.0f, g.ty + 14.0f, 0xFFD27A, "KLIP YOK: SAYFADA KARELERI SURUKLEYIN");
}
static int ExTimelineHit(const ExGeo* g, int mx, int my, bool* edge, f32* left) {
    const MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
    if (!c->defined || my < g->ty || my > g->ty + g->th) return -1;
    f32 x = (f32)g->tx;
    for (int f = 0; f < c->count; ++f) {
        f32 bw = ExBoxWidth(g, f);
        if (mx >= x && mx < x + bw) {
            *edge = mx >= x + bw - 7;
            *left = x;
            return f;
        }
        x += bw;
    }
    return -1;
}
// Secili klibin satirlari gorunsun.
static void ExReveal(void) {
    RECT r;
    ExGeo g;
    GetClientRect(ex_preview, &r);
    if (!ExGeometry(r.right, r.bottom, &g) || !ex.anim.clips[ex_selected_clip].defined) return;
    f32 fh = ex.anim.height * g.scale, y = ex.anim.clips[ex_selected_clip].row * fh;
    if (y < ex_scroll || y + 4 * fh > ex_scroll + g.sh) ex_scroll = y - fh * 0.5f;
    ExGeometry(r.right, r.bottom, &g);
    InvalidateRect(ex_preview, NULL, FALSE);
}
static bool ExReady(void) {
    if (ex_pending && !ExApply()) {
        EdStatus();
        return false;
    }
    return true;
}
static void ExMouse(UINT m, int mx, int my) {
    RECT r;
    ExGeo g;
    GetClientRect(ex_preview, &r);
    if (ex_notes_mode || !ex.active || ex.kind != EX_ANIMATION || !ExGeometry(r.right, r.bottom, &g)) return;
    int tool = (int)SendMessageW(ex_tool, CB_GETCURSEL, 0, 0);
    f32 ix = g.scale > 0 ? (mx - g.sx) / g.scale : -1, iy = g.scale > 0 ? (my - g.sy + ex_scroll) / g.scale : -1;
    if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN) {
        if (!ExReady()) return;
        bool edge = false;
        f32 left = 0;
        int frame = ExTimelineHit(&g, mx, my, &edge, &left);
        if (frame >= 0) {
            if (m == WM_LBUTTONDOWN) {
                ex_selected_frame = frame;
                SendMessageW(ex_frame, CB_SETCURSEL, (WPARAM)frame, 0);
                if (edge) {
                    ex_drag = 3;
                    ex_drag_frame = frame;
                    ex_drag_left = left;
                    ex_drag_per_ms = g.per_ms;
                    ex_drag_ms = ExFrameMs(ex_selected_clip, frame);
                    SetCapture(ex_preview);
                }
                InvalidateRect(ex_preview, NULL, FALSE);
            }
            return;
        }
        bool sheet = g.scale > 0 && mx >= g.sx && mx < g.sx + g.sw && my >= g.sy && my < g.sy + g.sh && ix >= 0 && iy >= 0 &&
                     ix < (f32)(g.columns * ex.anim.width) && iy < (f32)(g.rows * ex.anim.height);
        if (sheet && m == WM_LBUTTONDOWN) {
            if (tool == EX_TOOL_SLICE) {
                ex_drag = 2;
                ex_drag_x0 = ex_drag_x1 = floorf(ix);
                ex_drag_y0 = ex_drag_y1 = floorf(iy);
            } else {
                ex_drag = 1;
                ex_drag_c0 = ex_drag_c1 = (int)ix / ex.anim.width;
                ex_drag_r0 = (int)iy / ex.anim.height;
            }
            SetCapture(ex_preview);
            InvalidateRect(ex_preview, NULL, FALSE);
            return;
        }
        f32 px = (mx - g.fx) / g.fscale, py = (my - g.fy) / g.fscale;
        if (mx > g.sx + g.sw && px >= -2 && py >= -2 && px <= ex.anim.width + 2.0f && py <= ex.anim.height + 2.0f) {
            if (tool < EX_TOOL_PIVOT) {
                EdFail("Nokta için Pivot, El ya da Ayak aracını seçin.");
                EdStatus();
                return;
            }
            bool all = SendMessageW(ex_all, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (ExPoint(tool - EX_TOOL_PIVOT, ex_selected_clip, ex_selected_direction, ex_selected_frame, (int)floorf(px + 0.5f),
                        (int)floorf(py + 0.5f), all, m == WM_RBUTTONDOWN))
                ExShowFields();
            EdStatus();
        }
        return;
    }
    if (m == WM_MOUSEMOVE && ex_drag) {
        if (ex_drag == 1) {
            int col = (int)floorf(ix / (f32)ex.anim.width);
            if (col < 0) col = 0;
            if (col >= g.columns) col = g.columns - 1;
            ex_drag_c1 = col;
        } else if (ex_drag == 2) {
            const MagImage* image = ExSheetImage();
            if (image) {
                ex_drag_x1 = fminf((f32)image->width, fmaxf(0, floorf(ix + 0.5f)));
                ex_drag_y1 = fminf((f32)image->height, fmaxf(0, floorf(iy + 0.5f)));
            }
        } else {
            int ms = (int)(((f32)mx - ex_drag_left) / ex_drag_per_ms);
            ms = (ms + 5) / 10 * 10;
            ex_drag_ms = ms < 10 ? 10 : ms > 10000 ? 10000 : ms;
        }
        InvalidateRect(ex_preview, NULL, FALSE);
        return;
    }
    if (m == WM_LBUTTONUP && ex_drag) {
        int kind = ex_drag;
        ex_drag = 0;
        ReleaseCapture();
        const MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
        if (kind == 1) {
            bool inside = c->defined && ex_drag_r0 == c->row + ex_selected_direction && ex_drag_c0 >= c->column &&
                          ex_drag_c0 < c->column + c->count;
            if (ex_drag_c0 == ex_drag_c1 && inside)
                ex_selected_frame = ex_drag_c0 - c->column;
            else if (ExClipCells(ex_selected_clip, ex_selected_direction, ex_drag_c0, ex_drag_r0, ex_drag_c1))
                ex_selected_frame = 0;
        } else if (kind == 2)
            ExSlice((int)fabsf(ex_drag_x1 - ex_drag_x0), (int)fabsf(ex_drag_y1 - ex_drag_y0));
        else
            ExFrameTime(ex_selected_clip, ex_drag_frame, ex_drag_ms);
        ExShowFields();
        EdStatus();
    }
}
// --check-sheet: klip, kare suresi, pivot ve bolme yalniz fareyle kurulur; sonra hepsi geri alinir.
static bool ExSheetProbe(void) {
    SendMessageW(ex_tool, CB_SETCURSEL, EX_TOOL_CELLS, 0);
    ex_selected_clip = MAG_ANIM_WALK;
    ex_selected_direction = 0;
    ex_selected_frame = 0;
    ex_scroll = 0;
    ExShowFields();
    RECT r;
    ExGeo g;
    GetClientRect(ex_preview, &r);
    if (!ExGeometry(r.right, r.bottom, &g) || g.scale <= 0) return EdFail("sheet probe: no sheet view");
    int at = ex.at;
    bool ok = true;
    f32 fw = ex.anim.width * g.scale, fh = ex.anim.height * g.scale;
    ExMouse(WM_LBUTTONDOWN, (int)(g.sx + 1.5f * fw), (int)(g.sy + 0.5f * fh));
    ExMouse(WM_MOUSEMOVE, (int)(g.sx + 3.5f * fw), (int)(g.sy + 0.5f * fh));
    ExMouse(WM_LBUTTONUP, (int)(g.sx + 3.5f * fw), (int)(g.sy + 0.5f * fh));
    const MagAnimClip* c = &ex.anim.clips[MAG_ANIM_WALK];
    ok = c->row == 0 && c->column == 1 && c->count == 3;
    if (!ok) return EdFail("sheet probe: drag did not build the clip");
    ExGeometry(r.right, r.bottom, &g);
    f32 left = g.tx + ExBoxWidth(&g, 0), edge = left + ExBoxWidth(&g, 1) - 3;
    int y = g.ty + g.th / 2, before = ExFrameMs(MAG_ANIM_WALK, 1);
    ExMouse(WM_LBUTTONDOWN, (int)edge, y);
    ExMouse(WM_MOUSEMOVE, (int)edge + 60, y);
    ExMouse(WM_LBUTTONUP, (int)edge + 60, y);
    if (!c->ms[1] || c->ms[1] <= before || ex_selected_frame != 1) return EdFail("sheet probe: frame time drag");
    SendMessageW(ex_tool, CB_SETCURSEL, EX_TOOL_PIVOT, 0);
    ExGeometry(r.right, r.bottom, &g);
    ExMouse(WM_LBUTTONDOWN, (int)(g.fx + 8 * g.fscale), (int)(g.fy + 24 * g.fscale));
    const MagAnimPoint* p = &ex.anim.points[MAG_POINT_PIVOT][MAG_ANIM_WALK][0][1];
    if (!p->defined || p->x != 8 || p->y != 24) return EdFail("sheet probe: pivot click");
    SendMessageW(ex_tool, CB_SETCURSEL, EX_TOOL_SLICE, 0);
    ExGeometry(r.right, r.bottom, &g);
    ExMouse(WM_LBUTTONDOWN, (int)(g.sx + 0.2f * g.scale), (int)(g.sy + 0.2f * g.scale));
    ExMouse(WM_MOUSEMOVE, (int)(g.sx + 32.2f * g.scale), (int)(g.sy + 48.2f * g.scale));
    ExMouse(WM_LBUTTONUP, (int)(g.sx + 32.2f * g.scale), (int)(g.sy + 48.2f * g.scale));
    if (ex.anim.width != 32 || ex.anim.height != 48) return EdFail("sheet probe: slice drag");
    while (ex.at > at) ExHistory(false);
    SendMessageW(ex_tool, CB_SETCURSEL, EX_TOOL_CELLS, 0);
    ex_selected_frame = 0;
    ExShowFields();
    return ok && !strcmp(ex.text, ex.saved);
}
