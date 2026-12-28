// Animator 2 (28.4), ekran: zaman seridinde kare secimi ve kare islemleri (model editor_anim_frames.c), sogan zari, sahnede
// nokta duzenleme (pivot, el, ayak) ve katman pozlama (model editor_poses.c).
//
// an.edit sahnenin kipi: yok, noktalar ya da katmanlar. Iki kip de tek yon gorunumunde calisir ve oynatmayi durdurur; sol tus
// sahnedeki noktayi ya da katmani tam piksel tasir. Katman yeri yalniz kullanicinin verdigi yerdir: ara poz uretilmez.
static const char* an_point_labels[MAG_POINT_COUNT] = {"Yere basma noktası (pivot)", "El noktası", "Ayak noktası (efekt)"};
static const u32 an_point_colors[MAG_POINT_COUNT] = {0xFFE04A, 0x61AFEF, 0x98C379};

// ---- secim ve kare islemleri ----
// Secili kareler; gosterilen kare secimin disina ciktiysa secim o karedir.
static void AnFrameSelection(int* first, int* count) {
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    int now = AnFrameOf(clip);
    if (an.sel_anim != an.anim || an.sel_clip != c || an.sel_count < 1 || an.sel_first + an.sel_count > clip->count || now < an.sel_first ||
        now >= an.sel_first + an.sel_count) {
        an.sel_anim = an.anim, an.sel_clip = c;
        an.sel_first = an.sel_anchor = now, an.sel_count = 1;
    }
    *first = an.sel_first, *count = an.sel_count;
}
static void AnFrameSelect(int f, bool extend) {
    int first, count;
    AnFrameSelection(&first, &count);
    const MagAnimClip* clip = EdCheckClip(&an.set, AnStudioClip());
    f = f < 0 ? 0 : f >= clip->count ? clip->count - 1 : f;
    if (!extend) an.sel_anchor = f;
    an.sel_first = f < an.sel_anchor ? f : an.sel_anchor;
    an.sel_count = abs(f - an.sel_anchor) + 1;
    AnSeekFrame(clip, f);
}
enum { AN_OP_DUP, AN_OP_BLANK, AN_OP_DELETE, AN_OP_COPY, AN_OP_CUT, AN_OP_PASTE, AN_OP_LEFT, AN_OP_RIGHT, AN_OP_REVERSE, AN_OP_PINGPONG };
static void AnFrameOp(int op) {
    int first, count, c = AnStudioClip(), select = -1, selected = 1;
    AnFrameSelection(&first, &count);
    const char* clip = EdCheckClipName(&an.set, c);
    char name[24], text[160];
    strcpy_s(name, sizeof(name), clip);
    int total = EdCheckClip(&an.set, c)->count;
    bool ok = false;
    ed.error[0] = 0;
    text[0] = 0;
    switch (op) {
    case AN_OP_DUP:
        ok = EdFramesDuplicate(an.anim, name, first, count), select = first + count, selected = count;
        snprintf(text, sizeof(text), "%d kare çoğaltıldı.", count);
        break;
    case AN_OP_BLANK:
        ok = EdFramesBlank(an.anim, name, first + count), select = first + count;
        snprintf(text, sizeof(text), "Boş kare eklendi (bütün yönlerde): PNG'den ya da katmanla çiz.");
        break;
    case AN_OP_DELETE:
    case AN_OP_CUT:
        ok = (op == AN_OP_DELETE || EdFramesCopy(an.anim, name, first, count)) && EdFramesDelete(an.anim, name, first, count);
        select = first < total - count ? first : total - count - 1;
        snprintf(text, sizeof(text), op == AN_OP_CUT ? "%d kare kesildi." : "%d kare silindi (Ctrl+Z geri getirir).", count);
        break;
    case AN_OP_COPY:
        ok = EdFramesCopy(an.anim, name, first, count);
        snprintf(text, sizeof(text), "%d kare kopyalandı: başka klibe de yapıştırılır (Ctrl+V).", count);
        break;
    case AN_OP_PASTE:
        ok = EdFramesPaste(an.anim, name, first + count), select = first + count, selected = ed_frame_board.count;
        snprintf(text, sizeof(text), "%d kare yapıştırıldı.", ed_frame_board.count);
        break;
    case AN_OP_LEFT:
    case AN_OP_RIGHT: {
        int to = op == AN_OP_LEFT ? first - 1 : first + 1;
        if (to < 0 || to + count > total) return;
        ok = EdFramesMove(an.anim, name, first, count, to), select = to, selected = count;
        snprintf(text, sizeof(text), "Kare taşındı.");
    } break;
    case AN_OP_REVERSE: {
        bool all = count < 2; // tek kare seciliyse butun klip
        ok = EdFramesReverse(an.anim, name, all ? 0 : first, all ? total : count), select = first, selected = count;
        snprintf(text, sizeof(text), all ? "Klibin kareleri ters çevrildi." : "Seçilen kareler ters çevrildi.");
    } break;
    case AN_OP_PINGPONG:
        ok = EdFramesPingPong(an.anim, name), select = first;
        snprintf(text, sizeof(text), "Geri dönüş eklendi: klip gidip gelir.");
        break;
    default: return;
    }
    AnSetStatus(ok ? text : ed.error[0] ? ed.error : "Yapılamadı.");
    if (!ok || op == AN_OP_COPY) return;
    AnRefresh();
    an.paused = true;
    an.sel_anim = an.anim, an.sel_clip = c;
    an.sel_first = an.sel_anchor = select, an.sel_count = selected;
    AnSeekFrame(EdCheckClip(&an.set, c), select);
}
// Zaman seridinin hucresi: tik sec, Shift+tik araligi genislet, surukle tasi. Donus: birakma yeri cizgisi icin kare (-1 yok).
static void AnFrameCell(ShRect cell, int f) {
    uint64_t id = ShId("an.frame", f);
    if (ShHover(cell) && shu.in.pressed) {
        int first, count;
        AnFrameSelection(&first, &count);
        an.drag_x = shu.in.mx, an.drag_from = f, an.dragging = false;
        if (shu.in.shift || f < first || f >= first + count) AnFrameSelect(f, shu.in.shift);
        else AnSeekFrame(EdCheckClip(&an.set, AnStudioClip()), f);
    }
    (void)ShClick(id, cell);
}
static void AnFrameDrag(ShRect area, f32 cw, int count) { // hucrelerden sonra: tasima cizgisi ve birakma
    if (an.drag_from < 0) return;
    if (shu.in.down && fabsf(shu.in.mx - an.drag_x) > ShDp(8) && !shu.in.shift) an.dragging = true;
    int at = (int)floorf((shu.in.mx - area.x + an.tl_scroll) / cw + 0.5f);
    at = at < 0 ? 0 : at > count ? count : at;
    if (an.dragging) {
        f32 x = area.x + (f32)at * cw - an.tl_scroll - ShDp(2);
        if (x >= area.x - ShDp(3) && x <= area.x + area.w) ShFill((ShRect){x - 1, area.y, ShDp(3), area.h}, shu.theme.accent);
        sh_live = 1;
    }
    if (shu.in.released || !shu.in.down) {
        bool moved = an.dragging && shu.in.released;
        int from = an.drag_from;
        an.drag_from = -1, an.dragging = false;
        if (!moved) {
            if (shu.in.released && !shu.in.shift) AnFrameSelect(from, false); // coklu secimin icine tek tik: yalniz o kare
            return;
        }
        int first, n, c = AnStudioClip();
        AnFrameSelection(&first, &n);
        int to = at <= first ? at : at >= first + n ? at - n : first;
        if (to == first) return;
        char name[24];
        strcpy_s(name, sizeof(name), EdCheckClipName(&an.set, c));
        bool ok = EdFramesMove(an.anim, name, first, n, to);
        AnSetStatus(ok ? "Kare taşındı (Ctrl+Z geri alır)." : ed.error);
        if (!ok) return;
        AnRefresh();
        an.paused = true;
        an.sel_first = an.sel_anchor = to, an.sel_count = n;
        AnSeekFrame(EdCheckClip(&an.set, c), to);
    }
}
// Oynatma cubugunun sagi: + bos kare, cogalt, sil, sogan zari. Donus: kullanilan genislik.
static f32 AnFrameButtons(ShRect r) {
    static const struct {
        const char* key;
        u32 icon;
        const char* hint;
    } buttons[4] = {{"an.fadd", SHI_ADD, "Boş kare ekle (seçili karenin sonrasına)"},
                    {"an.fdup", SHI_COPY, "Seçili kareleri çoğalt (Ctrl+D)"},
                    {"an.fdel", SHI_DELETE, "Seçili kareleri sil (Delete)"},
                    {"an.onion", SHI_LAYERS, "Soğan zarı: önceki kare kırmızı, sonraki mavi görünür"}};
    f32 b = r.h, w = 4 * (b + ShDp(4)), x = r.x + r.w - w;
    for (int i = 0; i < 4; ++i) {
        ShRect box = {x + (f32)i * (b + ShDp(4)) + ShDp(4), r.y, b, b};
        uint64_t id = ShId(buttons[i].key, 0);
        ShFieldSeen(id, box);
        bool on = i == 3 && an.onion;
        if (ShButtonIcon(id, box, buttons[i].icon, "", SH_BUTTON_NORMAL, on)) {
            if (i == 3) an.onion = !an.onion;
            else AnFrameOp(i == 0 ? AN_OP_BLANK : i == 1 ? AN_OP_DUP : AN_OP_DELETE);
        }
        ShHint(box, buttons[i].hint);
    }
    return w;
}
// Kare ops'un sag tik ogeleri (anim_cues.c menusu ekler).
enum { AN_FM_DUP, AN_FM_BLANK, AN_FM_COPY, AN_FM_CUT, AN_FM_PASTE, AN_FM_DELETE, AN_FM_LEFT, AN_FM_RIGHT, AN_FM_REVERSE, AN_FM_PINGPONG, AN_FM_PNG, AN_FM_SAVE, AN_FM_COUNT };
static void AnFrameMenuItems(const char** items, int frame) {
    const MagAnimClip* clip = EdCheckClip(&an.set, AnStudioClip());
    int first, count;
    AnFrameSelection(&first, &count);
    (void)frame;
    static char dup[48], del[48];
    snprintf(dup, sizeof(dup), count > 1 ? "%d kareyi çoğalt\tCtrl+D" : "Kareyi çoğalt\tCtrl+D", count);
    snprintf(del, sizeof(del), count > 1 ? "%d kareyi sil\tDelete" : "Kareyi sil\tDelete", count);
    items[AN_FM_DUP] = dup;
    items[AN_FM_BLANK] = "Sonrasına boş kare";
    items[AN_FM_COPY] = "Kopyala\tCtrl+C";
    items[AN_FM_CUT] = clip->count > count ? "Kes\tCtrl+X" : "!Kes\tCtrl+X";
    items[AN_FM_PASTE] = ed_frame_board.count ? "Sonrasına yapıştır\tCtrl+V" : "!Sonrasına yapıştır\tCtrl+V";
    items[AN_FM_DELETE] = clip->count > count ? del : "!Kareyi sil (son kare)";
    items[AN_FM_LEFT] = first > 0 ? "Sola taşı\tCtrl+←" : "!Sola taşı\tCtrl+←";
    items[AN_FM_RIGHT] = first + count < clip->count ? "Sağa taşı\tCtrl+→" : "!Sağa taşı\tCtrl+→";
    items[AN_FM_REVERSE] = count > 1 ? "Seçilenleri ters çevir" : clip->count > 1 ? "Klibi ters çevir" : "!Klibi ters çevir";
    items[AN_FM_PINGPONG] = clip->count > 2 ? "Geri dönüş ekle (1 2 3 2)" : "!Geri dönüş ekle (en az 3 kare)";
    items[AN_FM_PNG] = "Bu kareye PNG'den çizim al…";
    items[AN_FM_SAVE] = "Bu kareyi PNG olarak kaydet…";
}
static void AnFrameMenuDo(int item) {
    static const int ops[AN_FM_PNG] = {AN_OP_DUP, AN_OP_BLANK, AN_OP_COPY, AN_OP_CUT, AN_OP_PASTE, AN_OP_DELETE, AN_OP_LEFT, AN_OP_RIGHT, AN_OP_REVERSE, AN_OP_PINGPONG};
    if (item >= 0 && item < AN_FM_PNG) AnFrameOp(ops[item]);
    else if (item == AN_FM_PNG) an.want_import = 6; // win32_shell.c dosya secer
    else if (item == AN_FM_SAVE) an.want_import = 7;
}
static int AnCellRow(void) { // gosterilen yonun klip icindeki satiri
    const MagAnimClip* k = EdCheckClip(&an.set, AnStudioClip());
    return an.set.directions == 1 ? 0 : MagClipRow(&an.set, k, an.dir % (an.set.directions == 8 ? 8 : 4)) - k->row;
}
static void AnFramePngFile(const wchar_t* path) {
    int c = AnStudioClip(), f = AnFrameOf(EdCheckClip(&an.set, c));
    char name[24];
    strcpy_s(name, sizeof(name), EdCheckClipName(&an.set, c));
    AnSetStatus(EdFramePng(an.anim, name, AnCellRow(), f, path) ? "Çizim kareye kondu (yalnız bu yön)." : ed.error);
    AnRefresh();
    an.paused = true;
    AnSeekFrame(EdCheckClip(&an.set, c), f);
}
static void AnFrameSaveFile(const wchar_t* path) {
    int c = AnStudioClip();
    AnSetStatus(EdFrameSavePng(an.anim, EdCheckClipName(&an.set, c), AnCellRow(), AnFrameOf(EdCheckClip(&an.set, c)), path) ? "Kare PNG olarak kaydedildi." : ed.error);
}

// ---- sogan zari ----
// Komsu karenin golgesi: renge boyali, yari saydam, karakterin arkasinda.
static void AnGhost(int image, int sx, int sy, int fw, int fh, f32 left, f32 top, f32 scale, bool mirror, u32 tint, int alpha) {
    const MagImage* im = MagImageAt(image);
    GameOffscreenBuffer* b = &an.view;
    if (!im || sx < 0 || sy < 0 || sx + fw > im->width || sy + fh > im->height) return;
    int x0 = (int)fmaxf(0, left), y0 = (int)fmaxf(0, top), x1 = (int)fminf((f32)b->width, left + (f32)fw * scale), y1 = (int)fminf((f32)b->height, top + (f32)fh * scale);
    for (int y = y0; y < y1; ++y) {
        int v = (int)(((f32)y + 0.5f - top) / scale);
        if (v < 0 || v >= fh) continue;
        u32* row = (u32*)b->memory + (size_t)y * b->width;
        const u32* from = im->pixels + (size_t)(sy + v) * im->width + sx;
        for (int x = x0; x < x1; ++x) {
            int u = (int)(((f32)x + 0.5f - left) / scale);
            if (u < 0 || u >= fw) continue;
            u32 c = from[mirror ? fw - 1 - u : u];
            int a = (int)(c >> 24) * alpha / 255;
            if (!a) continue;
            u32 mixed = AnMix(c & 0xFFFFFF, tint, 0.35f);
            row[x] = AnMix(mixed, row[x] & 0xFFFFFF, (f32)a / 255.0f);
        }
    }
}
static void AnOnion(const MagAnimClip* clip, int image, int row, int frame, f32 left, f32 top, f32 scale, bool mirror) {
    if (!an.onion || clip->count < 2 || (!an.paused && an.edit == AN_EDIT_NONE)) return;
    int fw = an.set.width, fh = an.set.height;
    int prev = frame > 0 ? frame - 1 : clip->loop ? clip->count - 1 : -1, next = frame + 1 < clip->count ? frame + 1 : clip->loop ? 0 : -1;
    if (next >= 0 && next != prev) AnGhost(image, (clip->column + next) * fw, row * fh, fw, fh, left, top, scale, mirror, 0x4A90FF, 90);
    if (prev >= 0) AnGhost(image, (clip->column + prev) * fw, row * fh, fw, fh, left, top, scale, mirror, 0xFF5A4A, 110);
}

// ---- kip ----
static void AnEditMode(int mode) {
    if (an.edit == mode) mode = AN_EDIT_NONE;
    if (an.edit == AN_EDIT_LAYERS) {
        if (!EdPoseFlush()) { // sayfa yazilamadi: kipte kal, pozlar kaybolmasin
            AnSetStatus(ed.error);
            return;
        }
        EdPoseClose();
    }
    an.edit = mode;
    an.pull = 0;
    if (mode == AN_EDIT_NONE) return;
    an.sheet_view = false, an.paused = true;
    if (an.dir_view == 4) an.dir_view = an.dir < 4 ? an.dir : an.dir + 6; // tek yon
    AnHomeScroll = 0;
}
// Katman kipinde secili klip ve yonun pozlari acik mi.
static bool AnPoseReady(void) {
    return an.edit == AN_EDIT_LAYERS && EdPoseOpen(an.anim, &an.set, AnStudioClip(), AnCellRow(), an.sheet_image);
}
static int AnPoseFrame(void) {
    int f = AnFrameOf(EdCheckClip(&an.set, AnStudioClip()));
    return f < ed_pose.frames ? f : ed_pose.frames - 1;
}
static void AnPoseDone(bool ok, const char* text) {
    AnSetStatus(ok ? text : ed.error);
    int c = AnStudioClip(), f = AnFrameOf(EdCheckClip(&an.set, c));
    AnRefresh();
    AnSeekFrame(EdCheckClip(&an.set, c), f);
}
static void AnPoseNudge(int dx, int dy) {
    int f = AnPoseFrame(), l = an.layer;
    if (l < 0 || l >= ed_pose.count) {
        AnSetStatus("Önce bir katman seç (sahnede üstüne tıkla).");
        return;
    }
    EdPose* o = &ed_pose.pose[f][l];
    o->x = (short)(o->x + dx), o->y = (short)(o->y + dy);
    char text[96];
    snprintf(text, sizeof(text), "%.40s: %d, %d (kare %d)", ed_pose.layer[l].name, o->x, o->y, f + 1);
    AnPoseDone(EdPoseCommit(false), text);
}

// ---- noktalar ----
static int AnPointDir(void) {
    return an.set.directions == 1 ? (an.set.facing ? an.set.facing : 2) : an.dir % (an.set.directions == 8 ? 8 : 4);
}
static void AnPointKey(char* key, size_t cap, int kind, int frame) {
    snprintf(key, cap, "point %s %s %s %d", mag_point_names[kind], EdCheckClipName(&an.set, AnStudioClip()), mag_direction8_names[AnPointDir()], frame);
}
static bool AnPointOwn(int kind, int frame) { // karenin kendi noktasi
    int c = AnStudioClip(), d = AnPointDir();
    if (c < MAG_ANIM_COUNT && d < 4) return an.set.points[kind][c][d][frame].defined;
    for (int i = 0; i < an.set.xpoint_count; ++i)
        if (an.set.xpoints[i].kind == kind && an.set.xpoints[i].clip == c && an.set.xpoints[i].direction == d && an.set.xpoints[i].frame == frame) return true;
    return false;
}
// all: butun kareler ayni nokta (ilk kareye yazilir, karelerin kendi noktalari kalkar).
static void AnPointSet(int kind, int frame, int x, int y, bool all) {
    char key[96], line[128];
    bool ok = true;
    x = x < 0 ? 0 : x > an.set.width ? an.set.width : x, y = y < 0 ? 0 : y > an.set.height ? an.set.height : y;
    const int count = EdCheckClip(&an.set, AnStudioClip())->count;
    for (int f = 1; all && f < count && ok; ++f)
        if (AnPointOwn(kind, f)) AnPointKey(key, sizeof(key), kind, f), ok = EdAnimRecord(an.anim, key, NULL);
    AnPointKey(key, sizeof(key), kind, all ? 0 : frame);
    snprintf(line, sizeof(line), "%s %d %d", key, x, y);
    ok = ok && EdAnimRecord(an.anim, key, line);
    char text[128];
    snprintf(text, sizeof(text), all ? "%s: bütün karelerde %d, %d." : frame ? "%s: bu karede %d, %d." : "%s: %d, %d (kendi noktası olmayan kareler de bunu kullanır).", an_point_labels[kind], x, y);
    AnPoseDone(ok, text);
}
static void AnPointClear(int kind, int frame) {
    char key[96];
    AnPointKey(key, sizeof(key), kind, frame);
    AnPoseDone(EdAnimRecord(an.anim, key, NULL), "Nokta kaldırıldı.");
}

// ---- sahne ----
static void AnFrameBox(f32 x, f32 y, f32 w, f32 h, u32 color, bool dashed) { // an.view'a
    const f32 step = dashed ? 6.0f : 0;
    if (!dashed) {
        Rect(x, y, w, 1, color), Rect(x, y + h - 1, w, 1, color), Rect(x, y, 1, h, color), Rect(x + w - 1, y, 1, h, color);
        return;
    }
    for (f32 i = 0; i < w; i += step * 2) Rect(x + i, y, fminf(step, w - i), 1, color), Rect(x + i, y + h - 1, fminf(step, w - i), 1, color);
    for (f32 i = 0; i < h; i += step * 2) Rect(x, y + i, 1, fminf(step, h - i), color), Rect(x + w - 1, y + i, 1, fminf(step, h - i), color);
}
static bool AnLayerBox(int frame, int layer, short out[4]) { // hucre koordinatinda
    const EdPose* o = &ed_pose.pose[frame][layer];
    const short* b = ed_pose.box[EdPoseCel(&ed_pose, frame, layer)];
    if (b[2] <= b[0]) return false;
    out[0] = (short)(b[0] + o->x), out[1] = (short)(b[1] + o->y), out[2] = (short)(b[2] + o->x), out[3] = (short)(b[3] + o->y);
    return true;
}
// Karakter cizildikten sonra: fare girdisi ve isaretler. left/top/scale: karenin sahnedeki yeri (r'ye gore).
static void AnStageEdit(ShRect r, int frame, f32 left, f32 top, f32 scale, bool mirror) {
    if (an.edit == AN_EDIT_NONE) return;
    const int fw = an.set.width, fh = an.set.height;
    const f32 fx = (shu.in.mx - r.x - left) / scale, fy = (shu.in.my - r.y - top) / scale;
    const int px = mirror ? fw - 1 - (int)floorf(fx) : (int)floorf(fx), py = (int)floorf(fy);
    const bool over = ShHover(r) && shu.focus == 0;
    if (an.edit == AN_EDIT_POINTS) {
        for (int k = 0; k < MAG_POINT_COUNT; ++k) {
            const MagAnimPoint* p = MagAnimPointAt(&an.set, k, AnStudioClip(), AnPointDir(), frame);
            f32 x = p ? (f32)p->x : (f32)fw * 0.5f, y = p ? (f32)p->y : (f32)fh * (k == MAG_POINT_HAND ? 0.5f : 1.0f);
            f32 sx = left + (mirror ? (f32)fw - x : x) * scale, sy = top + y * scale;
            if (over && shu.in.pressed && !an.pull && fabsf(shu.in.mx - r.x - sx) < ShDp(9) && fabsf(shu.in.my - r.y - sy) < ShDp(9)) {
                an.pull = k + 1, an.point_kind = k;
                shu.in.pressed = false;
            }
            if (an.pull == k + 1) {
                int nx = (int)floorf((mirror ? (f32)fw - fx : fx) + 0.5f), ny = (int)floorf(fy + 0.5f);
                nx = nx < 0 ? 0 : nx > fw ? fw : nx, ny = ny < 0 ? 0 : ny > fh ? fh : ny;
                sx = left + (f32)(mirror ? fw - nx : nx) * scale, sy = top + (f32)ny * scale;
                if (!shu.in.down) {
                    an.pull = 0;
                    if (!p || nx != p->x || ny != p->y) AnPointSet(k, frame, nx, ny, an.point_all);
                }
            }
            u32 color = p ? an_point_colors[k] : AnMix(an_point_colors[k], 0x12161B, 0.45f); // tanimsiz: soluk
            f32 size = an.point_kind == k ? 9.0f : 6.0f;
            Rect(sx - size, sy - 1, size * 2 + 1, 3, 0x101419), Rect(sx - 1, sy - size, 3, size * 2 + 1, 0x101419);
            Rect(sx - size, sy, size * 2 + 1, 1, color), Rect(sx, sy - size, 1, size * 2 + 1, color);
            Rect(sx - 2, sy - 2, 5, 5, color);
        }
        return;
    }
    AnFrameBox(left, top, (f32)fw * scale, (f32)fh * scale, 0x3A4552, false); // karenin siniri
    if (!AnPoseReady()) return;
    if (an.layer >= ed_pose.count) an.layer = ed_pose.count - 1;
    int hit = over && !an.pull ? EdPoseHit(&ed_pose, frame, px, py) : -1;
    an.over_layer = hit;
    if (over && shu.in.pressed && !an.pull) {
        short b[4];
        int take = hit;
        if (take < 0 && an.layer >= 0 && AnLayerBox(frame, an.layer, b) && px >= b[0] && px < b[2] && py >= b[1] && py < b[3]) take = an.layer;
        if (take >= 0) {
            an.layer = take, an.pull = 1;
            an.pull_px = px, an.pull_py = py;
            an.pull_x = ed_pose.pose[frame][take].x, an.pull_y = ed_pose.pose[frame][take].y;
            shu.in.pressed = false;
            an.paused = true;
        }
    }
    if (an.pull && an.layer >= 0) {
        EdPose* o = &ed_pose.pose[frame][an.layer];
        int nx = an.pull_x + px - an.pull_px, ny = an.pull_y + py - an.pull_py;
        if (shu.in.escape) nx = an.pull_x, ny = an.pull_y, an.pull = 0; // vazgec
        if (nx != o->x || ny != o->y) {
            o->x = (short)nx, o->y = (short)ny;
            EdPoseShow(EdCheckClip(&an.set, AnStudioClip()), an.sheet_image, frame); // yalniz bu kare
        }
        char tip[48];
        snprintf(tip, sizeof(tip), "%d, %d", o->x, o->y);
        Rect(shu.in.mx - r.x + 12, shu.in.my - r.y - 18, (f32)strlen(tip) * 6 + 8, 16, 0x101418);
        Text(shu.in.mx - r.x + 16, shu.in.my - r.y - 14, 0xFFE04A, tip);
        if (an.pull && !shu.in.down) {
            an.pull = 0;
            if (o->x != an.pull_x || o->y != an.pull_y) {
                char text[96];
                snprintf(text, sizeof(text), "%.40s: %d, %d (kare %d)", ed_pose.layer[an.layer].name, o->x, o->y, frame + 1);
                AnPoseDone(EdPoseCommit(false), text);
            }
        }
    }
    for (int pass = 0; pass < 2; ++pass) {
        int l = pass ? an.layer : hit;
        short b[4];
        if (l < 0 || l >= ed_pose.count || (!pass && l == an.layer) || !AnLayerBox(frame, l, b)) continue;
        f32 x = left + (f32)(mirror ? fw - b[2] : b[0]) * scale;
        AnFrameBox(x - 1, top + (f32)b[1] * scale - 1, (f32)(b[2] - b[0]) * scale + 2, (f32)(b[3] - b[1]) * scale + 2, pass ? shu.theme.accent : 0x8A94A0, true);
    }
}

// ---- paneller ----
static AnRows AnRowsAt(ShRect right, f32 y) {
    return (AnRows){.area = right, .y = y + AnHomeScroll, .h = ShDp(26), .scroll = AnHomeScroll};
}
static void AnWrap(AnRows* L, u32 color, const char* text) { // gerektigi kadar satir
    ShRect r = AnNext(L);
    int lines = ShWrapLines(SH_FONT_BODY, r.w, 12, text);
    f32 h = ShLineHeight(12) * (f32)lines;
    AnGrow(L, h - L->h);
    r.h = h;
    if (AnShown(L, r)) ShTextWrap(SH_FONT_BODY, r, 12, color, text, lines);
}
static void AnPointsPanel(ShRect right, f32* yp) {
    AnRows L = AnRowsAt(right, *yp);
    int f = AnFrameOf(EdCheckClip(&an.set, AnStudioClip()));
    AnHead(&L, "Noktalar");
    AnWrap(&L, shu.theme.dim, "Sahnede noktayı sürükle (tam piksel). Yere basma: karakterin yeri ve gölgesi; el: tutulan eşya ve efekt; ayak: efekt.");
    if (AnTog(&L, "an.pointall", 0, "Bütün karelere yaz", &an.point_all)) AnSetStatus(an.point_all ? "Nokta bu yönün bütün karelerine yazılır." : "Nokta yalnız gösterilen kareye yazılır.");
    for (int k = 0; k < MAG_POINT_COUNT; ++k) {
        const MagAnimPoint* p = MagAnimPointAt(&an.set, k, AnStudioClip(), AnPointDir(), f);
        char head[96];
        bool own = AnPointOwn(k, f);
        snprintf(head, sizeof(head), "%s%s", an_point_labels[k], !p ? " · yok" : own ? "" : " · ilk kareden");
        if (AnBtn(&L, "an.pointkind", k, head, an.point_kind == k)) an.point_kind = k;
        int x = p ? p->x : an.set.width / 2, y = p ? p->y : k == MAG_POINT_HAND ? an.set.height / 2 : an.set.height;
        if (an.point_kind != k) continue;
        bool moved = AnNum(&L, "an.pointx", k, "X", &x, 0, an.set.width, 1);
        moved |= AnNum(&L, "an.pointy", k, "Y", &y, 0, an.set.height, 1);
        if (moved) AnPointSet(k, f, x, y, an.point_all);
        else if (p && !an.point_all && AnBtn(&L, "an.pointspread", k, "Bütün karelere uygula", false)) AnPointSet(k, f, p->x, p->y, true);
        else if (own && AnBtn(&L, "an.pointdel", k, "Bu karenin noktasını kaldır", false)) AnPointClear(k, f);
    }
    if (AnBtn(&L, "an.editclose", 0, "Bitti", false)) AnEditMode(an.edit);
    *yp = L.y - AnHomeScroll + ShDp(8);
}
enum { AN_L_UP, AN_L_DOWN, AN_L_SEP, AN_L_FLIP, AN_L_HIDE, AN_L_ALL, AN_L_AFTER, AN_L_RESET, AN_L_SEP2, AN_L_DELETE, AN_L_COUNT };
static void AnLayerMenu(int layer, f32 x, f32 y) {
    static const char* items[AN_L_COUNT];
    const EdPose* o = &ed_pose.pose[AnPoseFrame()][layer];
    an.layer = layer;
    items[AN_L_UP] = layer + 1 < ed_pose.count ? "Öne al" : "!Öne al (en önde)";
    items[AN_L_DOWN] = layer > 0 ? "Arkaya al" : "!Arkaya al (en arkada)";
    items[AN_L_SEP] = items[AN_L_SEP2] = "-";
    items[AN_L_FLIP] = o->flip ? "Aynalamayı kaldır" : "Bu karede aynala";
    items[AN_L_HIDE] = o->hide ? "Bu karede göster" : "Bu karede gizle";
    items[AN_L_ALL] = "Yerini bütün karelere uygula";
    items[AN_L_AFTER] = "Yerini sonraki karelere uygula";
    items[AN_L_RESET] = "Bu karede ilk yerine döndür";
    items[AN_L_DELETE] = ed_pose.count > 1 ? "Katmanı sil" : "!Katmanı sil (tek katman)";
    ShFieldMenuOpen(ShId("an.lmenu", 0), x, y, items, AN_L_COUNT);
}
static void AnLayerDo(int item) {
    int l = an.layer, f = AnPoseFrame();
    if (l < 0 || l >= ed_pose.count) {
        AnSetStatus("Önce bir katman seç.");
        return;
    }
    EdPose* o = &ed_pose.pose[f][l];
    if (item == AN_L_UP || item == AN_L_DOWN) {
        int step = item == AN_L_UP ? 1 : -1;
        bool ok = EdPoseMoveLayer(l, step);
        if (ok) an.layer = l + step;
        AnPoseDone(ok, "Katman sırası değişti (bütün karelerde).");
    } else if (item == AN_L_FLIP || item == AN_L_HIDE) {
        if (item == AN_L_FLIP) o->flip = !o->flip;
        else o->hide = !o->hide;
        AnPoseDone(EdPoseCommit(false), "Yalnız bu karede değişti.");
    } else if (item == AN_L_ALL || item == AN_L_AFTER) {
        for (int i = item == AN_L_ALL ? 0 : f; i < ed_pose.frames; ++i) ed_pose.pose[i][l].x = o->x, ed_pose.pose[i][l].y = o->y, ed_pose.pose[i][l].flip = o->flip;
        AnPoseDone(EdPoseCommit(false), item == AN_L_ALL ? "Katmanın yeri bütün karelerde aynı." : "Katmanın yeri buradan sona kadar aynı.");
    } else if (item == AN_L_RESET) {
        o->x = o->y = 0, o->flip = o->hide = false;
        AnPoseDone(EdPoseCommit(false), "Katman bu karede ilk yerinde.");
    } else if (item == AN_L_DELETE) {
        bool ok = EdPoseDeleteLayer(l);
        if (ok && an.layer >= ed_pose.count) an.layer = ed_pose.count - 1;
        AnPoseDone(ok, "Katman silindi (Ctrl+Z geri getirir).");
    }
}
// Secilen ya da birakilan dosyalar katman olur: Aseprite katmanlariyla, her PNG bir katman (adlarina gore alttan uste).
static bool AnLayerFiles(const wchar_t* const* paths, int n) {
    if (an.edit != AN_EDIT_LAYERS || !an.set_ok || n < 1) return false;
    int c = AnStudioClip(), row = AnCellRow(), pngs = 0;
    static const wchar_t* list[ED_CI_FILES];
    bool ok = true;
    ed.error[0] = 0;
    (void)AnPoseReady();
    int before = ed_pose.open ? ed_pose.count : 0;
    for (int i = 0; i < n && ok; ++i) {
        const wchar_t* ext = wcsrchr(paths[i], L'.');
        if (AnAsepritePath(paths[i])) ok = EdPoseAddAse(an.anim, &an.set, c, row, paths[i]);
        else if (ext && !_wcsicmp(ext, L".png") && pngs < ED_CI_FILES) list[pngs++] = paths[i];
        else ok = EdFail("Katman: Aseprite ya da PNG.");
    }
    for (int i = 1; i < pngs; ++i)
        for (int j = i; j > 0 && EdNaturalCompare(list[j - 1], list[j]) > 0; --j) {
            const wchar_t* t = list[j];
            list[j] = list[j - 1], list[j - 1] = t;
        }
    if (ok && pngs) ok = EdPoseAddPng(an.anim, &an.set, c, row, an.sheet_image, list, pngs);
    char text[128];
    snprintf(text, sizeof(text), "%d katman eklendi: sahnede sürükle, kare kare yerleştir.", ed_pose.open ? ed_pose.count - before : 0);
    if (ok && ed_pose.open) an.layer = ed_pose.count - 1;
    AnPoseDone(ok, text);
    return true;
}
static void AnLayersPanel(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    AnRows L = AnRowsAt(right, *yp);
    AnHead(&L, "Katmanlar");
    bool ready = AnPoseReady();
    if (!ready) {
        AnWrap(&L, t->dim,
               "Bu klibin bu yönünde katman yok. Katmanlı bir dosya ya da PNG'ler ekle: her katmanı kare kare elle yerleştirirsin. Dosyayı sahneye de "
               "bırakabilirsin. Kareler sayfaya basılır, oyun normal kare sayfası görür.");
    } else {
        int f = AnPoseFrame();
        for (int l = ed_pose.count - 1; l >= 0; --l) { // en ondeki ustte
            ShRect row = AnNext(&L);
            if (!AnShown(&L, row)) continue;
            ShRect eye = {row.x, row.y, row.h, row.h}, name = {row.x + row.h + ShDp(4), row.y, row.w - row.h - ShDp(4), row.h};
            ShFieldSeen(ShId("an.layeye", l), eye);
            if (ShButtonIcon(ShId("an.layeye", l), eye, ed_pose.layer[l].off ? SHI_EYE_OFF : SHI_EYE, "", SH_BUTTON_NORMAL, false)) {
                ed_pose.layer[l].off = !ed_pose.layer[l].off;
                AnPoseDone(EdPoseCommit(false), ed_pose.layer[l].off ? "Katman bütün karelerde kapalı." : "Katman açık.");
            }
            char label[80];
            const EdPose* o = &ed_pose.pose[f][l];
            snprintf(label, sizeof(label), "%s%s", ed_pose.layer[l].name, o->hide ? " · bu karede gizli" : o->x || o->y || o->flip ? " · oynatıldı" : "");
            ShFieldSeen(ShId("an.layer", l), name);
            if (LoRowButton(ShId("an.layer", l), name, label, an.layer == l)) an.layer = l;
            if (ShHover(row) && shu.in.rpressed) AnLayerMenu(l, shu.in.mx, shu.in.my), shu.in.rpressed = false;
        }
        if (an.layer >= 0 && an.layer < ed_pose.count) {
            EdPose* o = &ed_pose.pose[f][an.layer];
            EdPoseLayer* y = &ed_pose.layer[an.layer];
            char head[96];
            snprintf(head, sizeof(head), "Kare %d: %.60s", f + 1, y->name);
            AnHead(&L, head);
            int vx = o->x, vy = o->y, cel = o->cel + 1;
            bool moved = AnNum(&L, "an.lx", 0, "Sağa (px)", &vx, -2000, 2000, 1);
            moved |= AnNum(&L, "an.ly", 0, "Aşağı (px)", &vy, -2000, 2000, 1);
            if (y->cels > 1) moved |= AnNum(&L, "an.lcel", 0, "Çizim", &cel, 1, y->cels, 1);
            bool flip = o->flip, hide = o->hide;
            moved |= AnTog(&L, "an.lflip", 0, "Aynala", &flip);
            moved |= AnTog(&L, "an.lhide", 0, "Bu karede gizle", &hide);
            if (moved) {
                *o = (EdPose){(short)vx, (short)vy, (unsigned char)(cel - 1), flip, hide};
                AnPoseDone(EdPoseCommit(false), "Yalnız bu karede değişti.");
            }
            if (AnBtn(&L, "an.lall", 0, "Yerini bütün karelere uygula", false)) AnLayerDo(AN_L_ALL);
            if (AnBtn(&L, "an.lreset", 0, "Bu karede ilk yerine döndür", false)) AnLayerDo(AN_L_RESET);
            char name[48];
            strcpy_s(name, sizeof(name), y->name);
            if (AnTxt(&L, "an.lname", an.layer, "Katmanın adı", name, sizeof(name)) && name[0] && strcmp(name, y->name)) {
                strcpy_s(y->name, sizeof(y->name), name);
                AnPoseDone(EdPoseCommit(false), "Katmanın adı değişti.");
            }
        }
        AnHead(&L, "Bütün katmanlar");
        if (AnBtn(&L, "an.lprev", 0, f > 0 ? "Önceki karenin pozunu al" : "Önceki karenin pozunu al (ilk karedesin)", false) && f > 0) {
            for (int l = 0; l < ed_pose.count; ++l) {
                unsigned char cel = ed_pose.pose[f][l].cel;
                ed_pose.pose[f][l] = ed_pose.pose[f - 1][l];
                ed_pose.pose[f][l].cel = cel; // cizim karenin kendisinin
            }
            AnPoseDone(EdPoseCommit(false), "Önceki karenin pozu alındı: buradan değiştir.");
        }
        if (ed_pose_dirty && AnBtn(&L, "an.lbake", 0, "Sayfaya bas (Ctrl+S)", true)) AnPoseDone(EdPoseBake(), "Kareler sayfaya basıldı.");
    }
    if (AnBtn(&L, "an.layadd", 0, "+ Aseprite'ın katmanları…", false)) an.want_import = 8;
    if (AseHasBase(an.anim) && AnBtn(&L, "an.layadd", 1, "+ Karakterin kendi dosyasının katmanları", false)) {
        static char base[EX_BYTES];
        static wchar_t source[4096];
        int before = ready ? ed_pose.count : 0;
        bool ok = AseReadBase(ed.project.entries[an.anim].id, source, base, sizeof(base)) && EdPoseAddAse(an.anim, &an.set, AnStudioClip(), AnCellRow(), source);
        char text[96];
        snprintf(text, sizeof(text), "%d katman alındı.", ed_pose.open ? ed_pose.count - before : 0);
        AnPoseDone(ok, text);
    }
    if (AnBtn(&L, "an.layadd", 2, "+ PNG katman…", false)) an.want_import = 9;
    if (!ready && AnBtn(&L, "an.layadd", 3, "+ Şimdiki kareleri alt katman yap", false))
        AnPoseDone(EdPoseAddFrames(an.anim, &an.set, AnStudioClip(), AnCellRow(), an.sheet_image), "Kareler alt katman oldu: üstüne katman ekle.");
    if (ready) AnWrap(&L, t->dim, "Sürükle ya da ok tuşları: 1 piksel (Shift: 10). , ve . önceki / sonraki kare. Ara poz üretilmez.");
    if (ready && AnBtn(&L, "an.lremove", 0, "Katmanları bırak (kareler kalır)", false)) AnPoseDone(EdPoseRemove(), "Katmanlar bırakıldı: kareler sayfada.");
    if (AnBtn(&L, "an.editclose", 0, "Bitti", false)) AnEditMode(an.edit);
    *yp = L.y - AnHomeScroll + ShDp(8);
}
static void AnEditMenus(void) {
    int picked = -1;
    if (ShFieldMenuPicked(ShId("an.lmenu", 0), &picked) && picked >= 0 && AnPoseReady()) AnLayerDo(picked);
}
// Sahnenin ust cubugundaki kip dugmeleri. Donus: kullanilan genislik.
static f32 AnEditButtons(f32 x, f32 y, f32 h, f32 limit) {
    static const char* labels[2] = {"Noktalar", "Katmanlar"};
    static const char* hints[2] = {"Yere basma, el ve ayak noktalarını sahnede sürükle", "Katmanlı dosyayı kare kare elle pozla"};
    static const u32 icons[2] = {SHI_TARGET, SHI_LAYERS};
    f32 start = x, wide = ShTextWidth(SH_FONT_BODY, labels[0], 12) + ShTextWidth(SH_FONT_BODY, labels[1], 12) + ShDp(52);
    const bool icon = x + wide > limit; // dar sahne: yalniz simge (daha da darsa sag tik menusunde)
    for (int i = 0; i < 2; ++i) {
        f32 w = icon ? h : ShTextWidth(SH_FONT_BODY, labels[i], 12) + ShDp(24);
        if (x + w > limit) break;
        ShRect b = {x, y, w, h};
        ShFieldSeen(ShId("an.edit", i + 1), b);
        if (icon ? ShButtonIcon(ShId("an.edit", i + 1), b, icons[i], "", SH_BUTTON_NORMAL, an.edit == i + 1) : LoRowButton(ShId("an.edit", i + 1), b, labels[i], an.edit == i + 1))
            AnEditMode(i + 1);
        ShHint(b, hints[i]);
        x += w + ShDp(4);
    }
    return x - start;
}
// Kare ve katman tuslari. Donus: ok tuslari kullanildi (kareye gecmesin).
static bool AnFrameKeys(void) {
    const ShInput* in = &shu.in;
    int c = AnStudioClip(), f = AnFrameOf(EdCheckClip(&an.set, c));
    for (int i = 0; i < in->char_count; ++i)
        if (in->chars[i] == ',' || in->chars[i] == '.') AnFrameSelect(f + (in->chars[i] == ',' ? -1 : 1), false), an.paused = true;
    if (an.sheet_view) return false;
    if (in->copy) AnFrameOp(AN_OP_COPY);
    if (in->cut) AnFrameOp(AN_OP_CUT);
    if (in->paste) AnFrameOp(AN_OP_PASTE);
    if (in->duplicate) AnFrameOp(AN_OP_DUP);
    if (in->del) {
        if (an.edit == AN_EDIT_LAYERS && ed_pose.open) AnLayerDo(AN_L_DELETE);
        else AnFrameOp(AN_OP_DELETE);
    }
    if (in->ctrl && (in->left || in->right)) return AnFrameOp(in->left ? AN_OP_LEFT : AN_OP_RIGHT), true;
    if (an.edit == AN_EDIT_LAYERS && ed_pose.open && (in->left || in->right || in->up || in->down_key)) {
        int step = in->shift ? 10 : 1;
        AnPoseNudge(in->left ? -step : in->right ? step : 0, in->up ? -step : in->down_key ? step : 0);
        return true;
    }
    if (an.edit == AN_EDIT_POINTS && (in->left || in->right || in->up || in->down_key)) {
        int step = in->shift ? 10 : 1;
        const MagAnimPoint* p = MagAnimPointAt(&an.set, an.point_kind, c, AnPointDir(), f);
        int x = p ? p->x : an.set.width / 2, y = p ? p->y : an.set.height;
        AnPointSet(an.point_kind, f, x + (in->left ? -step : in->right ? step : 0), y + (in->up ? -step : in->down_key ? step : 0), an.point_all);
        return true;
    }
    if (in->shift && (in->left || in->right)) return AnFrameSelect(f + (in->left ? -1 : 1), true), an.paused = true, true;
    return false;
}
