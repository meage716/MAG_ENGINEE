// Animator studyosu (27.5f, kullanici: animator yeniden tasarlansin; yalniz hazir kare animasyonu). Uc sutun:
// - Solda klipler: kucuk resim, Turkce durum adi ya da adli ozel klip (★), kare sayisi, hiz, dongu, denetim isareti;
//   tikla sec, sag tik menusu, + Yeni klip (sayfadan).
// - Ortada sahne: yon dugmeleri (4 ya da 8 yon, Dort yon izgarasi), yakinlastirma, Sayfa gorunumu; altta oynatma cubugu
//   (basa, geri, oynat/duraklat, ileri, hiz) ve zaman seridi (karelerin kucuk resimleri, sureleri, ayak sesi, hatali kare).
// - Sagda ozellikler (kayar): klip (durum, ozel ad, fps, dongu, sil), secili kare (suresi, ayak sesi), denetim, oyunda kullan.
// Sayfa gorunumu: butun sayfa hucre izgarasiyla, var olan klipler renkli; bir satirda surukle -> secili kareler bir duruma ya
// da adli ozel klibe yazilir. Klavye (fare studyodayken): Bosluk oynat/duraklat, sol/sag kare, yukari/asagi klip.
static const char* an_state_tr[MAG_ANIM_COUNT] = {"Bekle", "Yürü", "Koş", "Saldır", "Hasar", "Ölüm",
                                                  "Kaçın", "Eşya al", "Kapı aç", "Konuş", "Düş", "Tırman"};
static const char* an_speed_names[5] = {"Hız ×0,25", "Hız ×0,5", "Hız ×1", "Hız ×1,5", "Hız ×2"};

static int AnStudioClip(void) {
    int c = an.sheet_clip >= 0 && an.sheet_clip_anim == an.anim ? an.sheet_clip : MAG_ANIM_IDLE;
    if (c >= MAG_ANIM_COUNT + an.set.custom_count || !EdCheckClip(&an.set, c)->defined) c = MAG_ANIM_IDLE;
    return c;
}
static void AnClipLabel(int c, char* out, size_t cap) {
    if (c < MAG_ANIM_COUNT) snprintf(out, cap, "%s", an_state_tr[c]);
    else snprintf(out, cap, "★ %s", an.set.custom_names[c - MAG_ANIM_COUNT]);
}
static int AnFrameOf(const MagAnimClip* c) {
    int f = MagClipFrameAt(c, fmodf(an.ms / 1000.0f, fmaxf(0.001f, MagClipLength(c))));
    return f < 0 ? 0 : f >= c->count ? c->count - 1 : f;
}
// O kareye git (duraklar): karenin ortasina.
static void AnSeekFrame(const MagAnimClip* c, int f) {
    if (c->count <= 0) return;
    f = (f % c->count + c->count) % c->count;
    f32 t = 0;
    for (int k = 0; k < f; ++k) t += MagClipFrameTime(c, k);
    an.ms = (t + MagClipFrameTime(c, f) * 0.5f) * 1000.0f;
    an.paused = true;
}
static void AnSelectClip(int c) {
    an.sheet_clip = c, an.sheet_clip_anim = an.anim, an.ms = 0, an.paused = false, an.sheet_view = false, an.tl_scroll = 0;
}
// Klibin bu yondeki satiri; tek yonlu sayfada istenen yan cizilenin tersiyse ayna.
static int AnClipRow(const MagAnimClip* c, int dir, bool* mirror) {
    bool one = an.set.directions == 1;
    int facing = an.set.facing ? an.set.facing : 2, dirs = an.set.directions == 8 ? 8 : 4;
    *mirror = one && (dir & 3) != facing && ((dir & 3) == 1 || (dir & 3) == 2);
    return one ? c->row : MagClipRow(&an.set, c, dir % dirs); // rows=1/4 kliplerde motorla ayni satir
}
// Sayfanin bir hucresi hedefe (oran korunur, buyutmede tam kat, alfa karisimi; hedefin disina cizmez).
static void AnCell(ShRect dst, int col, int row, bool mirror) {
    const MagImage* im = MagImageAt(MagLoadImage(an.sheet_image));
    int fw = an.set.width, fh = an.set.height;
    if (!im || !im->pixels || fw <= 0 || fh <= 0 || (col + 1) * fw > im->width || (row + 1) * fh > im->height) return;
    f32 k = fminf(dst.w / (f32)fw, dst.h / (f32)fh);
    if (k >= 1) k = floorf(k);
    if (k <= 0) return;
    f32 x0 = floorf(dst.x + (dst.w - (f32)fw * k) * 0.5f), y0 = floorf(dst.y + (dst.h - (f32)fh * k) * 0.5f);
    GameOffscreenBuffer* t = shu.target;
    int ax = (int)fmaxf(dst.x, x0), ay = (int)fmaxf(dst.y, y0), bx = (int)fminf(dst.x + dst.w, x0 + (f32)fw * k),
        by = (int)fminf(dst.y + dst.h, y0 + (f32)fh * k);
    for (int py = ay; py < by; ++py) {
        if (py < 0 || py >= t->height) continue;
        u32* out = (u32*)((unsigned char*)t->memory + (size_t)py * (size_t)t->pitch);
        int sy = (int)(((f32)py + 0.5f - y0) / k);
        if (sy < 0 || sy >= fh) continue;
        for (int px = ax; px < bx; ++px) {
            if (px < 0 || px >= t->width) continue;
            int sx = (int)(((f32)px + 0.5f - x0) / k);
            if (sx < 0 || sx >= fw) continue;
            if (mirror) sx = fw - 1 - sx;
            u32 c = im->pixels[(size_t)(row * fh + sy) * (size_t)im->width + (size_t)(col * fw + sx)], a = c >> 24;
            if (!a) continue;
            u32 b = out[px], mix = 0;
            for (int s = 0; s < 24; s += 8) mix |= ((((c >> s) & 255) * a + ((b >> s) & 255) * (255 - a)) / 255) << s;
            out[px] = mix;
        }
    }
}
static bool AnClipHasFinding(int c) {
    if (ed_check_anim != an.anim) return false;
    for (int i = 0; i < ed_check_count; ++i)
        if (ed_check[i].clip == c) return true;
    return false;
}
// Ayak olayi (0 sol, 1 sag; -1 yok) bu karede mi.
// Kareye bagli ses/efekt, vurus izi, uzayan silah (anim_cues.c).
static void AnCuePanel(ShRect right, f32* yp, int clip, int frame);
static void AnHitPanel(ShRect right, f32* yp);
static void AnStretchPanel(ShRect right, f32* yp);
static void AnWearPanel(ShRect right, f32* yp);
static void AnCueMarks(ShRect cell, int clip, int frame);
static void AnFrameMenu(int clip, int frame, f32 x, f32 y);
static void AnFrameMenuPicked(void);
static void AnCueSounds(void);
static bool AnFootWrite(int clip, int frame, int foot);
// 28.4 (anim_frames.c): kare secimi, kare islemleri, noktalar, katman pozlama
static void AnFrameSelection(int* first, int* count);
static void AnFrameSelect(int f, bool extend);
static void AnFrameCell(ShRect cell, int f);
static void AnFrameDrag(ShRect area, f32 cw, int count);
static f32 AnFrameButtons(ShRect r);
static bool AnFrameKeys(void);
static void AnEditMode(int mode);
static f32 AnEditButtons(f32 x, f32 y, f32 h, f32 limit);
static void AnEditMenus(void);
static void AnPointsPanel(ShRect right, f32* yp);
static void AnLayersPanel(ShRect right, f32* yp);
static void AnLayerMenu(int layer, f32 x, f32 y);
static int AnFootAt(int c, int f) {
    for (int i = 0; i < an.set.event_count; ++i)
        if (an.set.events[i].clip == c && an.set.events[i].frame == f && an.set.events[i].id < 2) return an.set.events[i].id;
    return -1;
}
// --- Sag tik menusu --------------------------------------------------------------------------------------------------
enum { AN_M_PLAY, AN_M_PREV, AN_M_NEXT, AN_M_SEP1, AN_M_NEWCLIP, AN_M_DELETE, AN_M_SEP2, AN_M_PLAYER, AN_M_ADD,
       AN_M_SEP3, AN_M_POINTS, AN_M_LAYERS, AN_M_ONION, AN_M_SEP4, AN_M_REIMPORT, AN_M_ASEADD, AN_M_COUNT };
static void AnStudioMenu(f32 x, f32 y) {
    static const char* items[AN_M_COUNT];
    items[AN_M_PLAY] = an.paused ? "Oynat\tBoşluk" : "Duraklat\tBoşluk";
    items[AN_M_PREV] = "Önceki kare\t←";
    items[AN_M_NEXT] = "Sonraki kare\t→";
    items[AN_M_SEP1] = items[AN_M_SEP2] = "-";
    items[AN_M_NEWCLIP] = "Yeni klip (sayfadan)";
    items[AN_M_DELETE] = AnStudioClip() == MAG_ANIM_IDLE ? "!Klibi sil (bekleme silinemez)" : "Klibi sil";
    items[AN_M_PLAYER] = "Oyuncunun animasyonu yap";
    items[AN_M_ADD] = "Animasyon ekle…";
    items[AN_M_SEP3] = items[AN_M_SEP4] = "-";
    items[AN_M_POINTS] = an.edit == AN_EDIT_POINTS ? "Nokta düzenlemeyi bitir" : "Noktaları düzenle (yere basma, el, ayak)";
    items[AN_M_LAYERS] = an.edit == AN_EDIT_LAYERS ? "Katman pozlamayı bitir" : "Katmanları pozla (kare kare, elle)";
    items[AN_M_ONION] = an.onion ? "Soğan zarını kapat" : "Soğan zarı (önceki / sonraki kare)";
    bool from_ase = AseHasBase(an.anim); // Aseprite kaynakli animasyon (bir ya da birden cok dosya)
    items[AN_M_REIMPORT] = from_ase ? "Aseprite'tan yeniden al" : "!Aseprite'tan yeniden al (Aseprite'tan alınmadı)";
    items[AN_M_ASEADD] = from_ase ? "Aseprite dosyası ekle…" : "!Aseprite dosyası ekle…";
    ShFieldMenuOpen(ShId("an.cmenu", 0), x, y, items, AN_M_COUNT);
}
static void AnStudioMenuPicked(void) {
    int picked = -1;
    if (!ShFieldMenuPicked(ShId("an.cmenu", 0), &picked)) return;
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    if (picked == AN_M_PLAY) an.paused = !an.paused;
    else if (picked == AN_M_PREV) AnSeekFrame(clip, AnFrameOf(clip) - 1);
    else if (picked == AN_M_NEXT) AnSeekFrame(clip, AnFrameOf(clip) + 1);
    else if (picked == AN_M_NEWCLIP) an.sheet_view = true, an.sv_count = 0;
    else if (picked == AN_M_DELETE && c != MAG_ANIM_IDLE) {
        bool ok = EdAnimClipEdit(an.anim, EdCheckClipName(&an.set, c), NULL, 0, -1);
        if (ok) an.sheet_clip = MAG_ANIM_IDLE;
        AnSetStatus(ok ? "Klip silindi (Ctrl+Z geri getirir)." : ed.error);
    } else if (picked == AN_M_PLAYER) {
        char ref[80];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[an.anim].id);
        AnSetStatus(EdSetSettingKey("player_animation", ref) ? "Oyuncu bu animasyonla oynar (ayar: player_animation)." : ed.error);
    } else if (picked == AN_M_ADD)
        an.want_import = 4;
    else if (picked == AN_M_POINTS || picked == AN_M_LAYERS) AnEditMode(picked == AN_M_POINTS ? AN_EDIT_POINTS : AN_EDIT_LAYERS);
    else if (picked == AN_M_ONION) an.onion = !an.onion, an.paused = an.paused || an.onion;
    else if (picked == AN_M_REIMPORT && AseHasBase(an.anim)) // butun kaynak dosyalar; elle degisiklikler korunur
        AnSetStatus(EdReimportAseprite(an.anim, NULL) ? ase_report : ed.error);
    else if (picked == AN_M_ASEADD && AseHasBase(an.anim))
        an.want_import = 5; // win32_shell.c: dosya secilir, kaynaklara eklenir
}
// --- Klipler ---------------------------------------------------------------------------------------------------------
static void AnClipList(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    int ids[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM], n = 0;
    for (int c = 0; c < MAG_ANIM_COUNT + an.set.custom_count; ++c)
        if (EdCheckClip(&an.set, c)->defined) ids[n++] = c;
    char head[48];
    snprintf(head, sizeof(head), "Klipler · %d", n);
    ShFieldHeader((ShRect){r.x + ShDp(8), r.y + ShDp(6), r.w - ShDp(16), ShDp(22)}, head);
    ShRect list = {r.x + ShDp(4), r.y + ShDp(32), r.w - ShDp(8), r.h - ShDp(32) - ShDp(44)};
    f32 row_h = ShDp(46);
    if (ShHover(list) && shu.in.wheel) an.clip_scroll -= shu.in.wheel * row_h;
    f32 most = fmaxf(0, (f32)n * (row_h + ShDp(2)) - list.h);
    an.clip_scroll = an.clip_scroll < 0 ? 0 : an.clip_scroll > most ? most : an.clip_scroll;
    int current = AnStudioClip();
    for (int i = 0; i < n; ++i) {
        int c = ids[i];
        const MagAnimClip* clip = EdCheckClip(&an.set, c);
        ShRect row = {list.x, list.y + (f32)i * (row_h + ShDp(2)) - an.clip_scroll, list.w, row_h};
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        uint64_t id = ShId("an.clip", c);
        bool on = c == current && !an.sheet_view;
        ShFillRound(row, 5, on ? t->accent_soft : ShHover(row) ? t->hover : t->panel);
        if (on) ShFillRound((ShRect){row.x, row.y + ShDp(6), ShDp(3), row.h - ShDp(12)}, 1, t->accent);
        ShRect thumb = {row.x + ShDp(6), row.y + ShDp(4), row.h - ShDp(8), row.h - ShDp(8)};
        ShFillRound(thumb, 4, 0x12161B);
        bool mirror;
        int srow = AnClipRow(clip, an.dir_view < 4 || an.dir_view >= 10 ? an.dir : 0, &mirror);
        AnCell(ShInset(thumb, 2), clip->column, srow, mirror);
        char name[48], sub[64];
        AnClipLabel(c, name, sizeof(name));
        snprintf(sub, sizeof(sub), "%d kare · %d fps · %s", clip->count, clip->fps, clip->loop ? "döner" : "bir kez");
        f32 tx = thumb.x + thumb.w + ShDp(8), tw = row.x + row.w - tx - ShDp(18);
        ShTextFit(SH_FONT_BOLD, (ShRect){tx, row.y + ShDp(5), tw, ShDp(18)}, 13, t->text, name, SH_ALIGN_LEFT);
        ShTextFit(SH_FONT_BODY, (ShRect){tx, row.y + ShDp(23), tw, ShDp(16)}, 11, t->dim, sub, SH_ALIGN_LEFT);
        if (AnClipHasFinding(c)) ShFillRound((ShRect){row.x + row.w - ShDp(14), row.y + ShDp(8), ShDp(7), ShDp(7)}, 3, 0xE5534B);
        ShFieldSeen(id, row);
        if (ShClick(id, row)) AnSelectClip(c);
        if (ShHover(row) && shu.in.rpressed) {
            AnSelectClip(c);
            AnStudioMenu(shu.in.mx, shu.in.my);
            shu.in.rpressed = false;
        }
    }
    if (!n) ShPvLine((ShRect){list.x + ShDp(8), list.y, list.w - ShDp(16), ShDp(22)}, 12, t->dim, "Klip yok.");
    ShRect add = {r.x + ShDp(6), r.y + r.h - ShDp(38), r.w - ShDp(12), ShDp(32)};
    ShFieldSeen(ShId("an.newclip", 0), add);
    if (ShButtonIcon(ShId("an.newclip", 0), add, SHI_ADD, "Yeni klip (sayfadan)", SH_BUTTON_NORMAL, an.sheet_view)) an.sheet_view = !an.sheet_view, an.sv_count = 0;
}
// --- Sayfa gorunumu: hucre secimi -> yeni klip ------------------------------------------------------------------------
static const u32 an_state_colors[MAG_ANIM_COUNT] = {0x61AFEF, 0x98C379, 0xE5C07B, 0xE06C75, 0xC678DD, 0x56B6C2,
                                                    0xD19A66, 0xBE5046, 0x7FD4A0, 0x4FA3D1, 0xA0A0A0, 0xFFFFFF};
// Dikdortgeni kirpma alanina kirpip doldurur.
static void AnFillIn(ShRect b, u32 color, ShRect clip) {
    f32 x0 = fmaxf(b.x, clip.x), y0 = fmaxf(b.y, clip.y), x1 = fminf(b.x + b.w, clip.x + clip.w), y1 = fminf(b.y + b.h, clip.y + clip.h);
    if (x1 > x0 && y1 > y0) ShFill((ShRect){x0, y0, x1 - x0, y1 - y0}, color);
}
static void AnSheetView(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, 0x12161B);
    const MagImage* im = MagImageAt(MagLoadImage(an.sheet_image));
    int fw = an.set.width, fh = an.set.height;
    if (!im || !im->pixels || fw <= 0 || fh <= 0) {
        ShPvLine(ShInset(r, 12), 13, t->dim, "Sayfa okunamadı.");
        return;
    }
    int cols = im->width / fw, rows = im->height / fh, dirs = an.set.directions == 1 ? 1 : an.set.directions == 8 ? 8 : 4;
    // Genislige sigar (hucre en cok 96 dp, buyutmede tam kat); uzun sayfa tekerlekle kayar.
    f32 k = fminf((r.w - ShDp(24)) / (f32)im->width, ShDp(96) / (f32)fw);
    if (k > 1) k = floorf(k);
    f32 full = (f32)im->height * k + ShDp(24);
    if (ShHover(r) && shu.in.wheel) an.sv_scroll -= shu.in.wheel * (f32)fh * k;
    f32 most = fmaxf(0, full - r.h);
    an.sv_scroll = an.sv_scroll < 0 ? 0 : an.sv_scroll > most ? most : an.sv_scroll;
    f32 ox = floorf(r.x + (r.w - (f32)im->width * k) * 0.5f), oy = floorf(r.y + ShDp(12) - an.sv_scroll);
    AnBlitImage(im, ox, oy, k, r);
    for (int c = 0; c <= cols; ++c) AnFillIn((ShRect){ox + (f32)(c * fw) * k, oy, 1, (f32)(rows * fh) * k}, 0x3A424C, r);
    for (int rr = 0; rr <= rows; ++rr) AnFillIn((ShRect){ox, oy + (f32)(rr * fh) * k, (f32)(cols * fw) * k, 1}, 0x3A424C, r);
    if (most > 0) { // kaydirma cubugu
        f32 bh = fmaxf(ShDp(24), r.h * r.h / full), by = r.y + (r.h - bh) * an.sv_scroll / most;
        ShFillRound((ShRect){r.x + r.w - ShDp(5), by, ShDp(3), bh}, 1.5f, 0x5A6270);
    }
    for (int c = 0; c < MAG_ANIM_COUNT + an.set.custom_count; ++c) { // var olan klipler
        const MagAnimClip* clip = EdCheckClip(&an.set, c);
        if (!clip->defined) continue;
        u32 color = c < MAG_ANIM_COUNT ? an_state_colors[c] : 0xC9A25F;
        ShRect b = {ox + (f32)(clip->column * fw) * k + 1, oy + (f32)(clip->row * fh) * k + 1, (f32)(clip->count * fw) * k - 2, (f32)(MagClipRows(&an.set, clip) * fh) * k - 2};
        AnFillIn((ShRect){b.x, b.y, b.w, 2}, color, r);
        AnFillIn((ShRect){b.x, b.y + b.h - 2, b.w, 2}, color, r);
        char name[48];
        AnClipLabel(c, name, sizeof(name));
        ShRect tag = {b.x + ShDp(3), b.y + ShDp(3), ShTextWidth(SH_FONT_BODY, name, 11) + ShDp(8), ShDp(15)};
        if (tag.w < b.w && tag.y >= r.y && tag.y + tag.h <= r.y + r.h) {
            ShFillRound(tag, 3, 0x101419);
            ShPvLine((ShRect){tag.x + ShDp(4), tag.y, tag.w, tag.h}, 11, color, name);
        }
    }
    ShRect grid = {ox, oy, (f32)(cols * fw) * k, (f32)(rows * fh) * k};
    an.ci_k = k, an.ci_x = ox, an.ci_y = oy; // testler hucre yerini bulur
    uint64_t gid = ShId("an.svgrid", 0);
    ShFieldSeen(gid, grid);
    if (ShHover(grid) && ShHover(r) && shu.in.pressed) {
        shu.active = gid;
        an.sv_drag = (int)((shu.in.mx - ox) / ((f32)fw * k));
        an.sv_row = (int)((shu.in.my - oy) / ((f32)fh * k));
        an.sv_col = an.sv_drag, an.sv_count = 1;
    }
    if (shu.active == gid) {
        int c = (int)floorf((shu.in.mx - ox) / ((f32)fw * k));
        c = c < 0 ? 0 : c >= cols ? cols - 1 : c;
        an.sv_col = c < an.sv_drag ? c : an.sv_drag;
        an.sv_count = abs(c - an.sv_drag) + 1;
        if (!shu.in.down || shu.in.released) shu.active = 0;
    }
    if (an.sv_count > 0) {
        int span = an.sv_row + dirs <= rows ? dirs : 1;
        ShRect b = {ox + (f32)(an.sv_col * fw) * k, oy + (f32)(an.sv_row * fh) * k, (f32)(an.sv_count * fw) * k, (f32)(span * fh) * k};
        ShRect lines[4] = {{b.x, b.y, b.w, 3}, {b.x, b.y + b.h - 3, b.w, 3}, {b.x, b.y, 3, b.h}, {b.x + b.w - 3, b.y, 3, b.h}};
        for (int i = 0; i < 4; ++i) AnFillIn(lines[i], t->accent, r);
    }
}
// Sayfa gorunumunde sag panel: secimi bir duruma ya da adli klibe yaz.
static void AnSheetPanel(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Yeni klip");
    y += ShDp(26);
    int dirs = an.set.directions == 1 ? 1 : an.set.directions == 8 ? 8 : 4;
    char info[128];
    if (an.sv_count > 0)
        snprintf(info, sizeof(info), "Seçili: satır %d, %d. kareden %d kare%s.", an.sv_row + 1, an.sv_col + 1, an.sv_count, dirs > 1 ? " (yönler alttaki satırlarda)" : "");
    else
        snprintf(info, sizeof(info), "Soldaki sayfada bir satırın karelerinin üstünde sürükle.");
    if (AnHomeShow(y, ShDp(36))) ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(36)}, 12, an.sv_count ? t->text : t->dim, info, 2);
    y += ShDp(40);
    if (AnHomeShow(y, ShDp(20))) ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, t->dim, "Durumu seç (var olanın yerine geçer):");
    y += ShDp(22);
    f32 third = (right.w - ShDp(8)) / 3.0f;
    int fps = EdCheckClip(&an.set, AnStudioClip())->fps;
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        ShRect b = {right.x + (f32)(s % 3) * (third + ShDp(4)), y + (f32)(s / 3) * (rh + ShDp(3)), third, rh};
        char label[40];
        snprintf(label, sizeof(label), "%s%s", an_state_tr[s], an.set.clips[s].defined ? " ✓" : "");
        if (!AnHomeShow(b.y, b.h)) continue;
        ShFieldSeen(ShId("an.svstate", s), b);
        if (LoRowButton(ShId("an.svstate", s), b, label, false)) {
            if (an.sv_count <= 0) {
                AnSetStatus("Önce soldaki sayfada kareleri seç.");
                continue;
            }
            static const bool loops[MAG_ANIM_COUNT] = {true, true, true, false, false, false, false, false, false, true, true, true};
            char key[32], line[96];
            snprintf(key, sizeof(key), "clip %s", mag_anim_names[s]);
            snprintf(line, sizeof(line), "clip %s %d %d %d %d %s", mag_anim_names[s], an.sv_row, an.sv_col, an.sv_count, fps > 0 ? fps : 8, loops[s] ? "loop" : "once");
            bool ok = EdAnimRecord(an.anim, key, line);
            if (ok) AnSelectClip(s);
            AnSetStatus(ok ? "Klip yazıldı: oyunda bu durumda oynar." : ed.error);
        }
    }
    y += (f32)((MAG_ANIM_COUNT + 2) / 3) * (rh + ShDp(3)) + ShDp(8);
    if (AnHomeShow(y, rh)) ShFieldText(ShId("an.svname", 0), (ShRect){right.x, y, right.w, rh}, "Adlı klip", an.new_clip, sizeof(an.new_clip));
    y += rh + ShDp(4);
    ShRect add = {right.x, y, right.w, rh};
    if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.svadd", 0), add);
    if (AnHomeShow(y, rh) && LoRowButton(ShId("an.svadd", 0), add, "Adlı klip olarak ekle (PlayAnimation)", false)) {
        char clean[24];
        if (an.sv_count <= 0) AnSetStatus("Önce soldaki sayfada kareleri seç.");
        else if (!EdNameFromText(an.new_clip, clean, sizeof(clean))) AnSetStatus("Ad: harf, rakam, _ (harfle başlar).");
        else {
            char key[48], line[96];
            snprintf(key, sizeof(key), "clip %s", clean);
            snprintf(line, sizeof(line), "clip %s %d %d %d %d once", clean, an.sv_row, an.sv_col, an.sv_count, fps > 0 ? fps : 8);
            bool ok = EdAnimRecord(an.anim, key, line);
            if (ok) {
                an.new_clip[0] = 0;
                AnRefresh();
                for (int i = 0; i < an.set.custom_count; ++i)
                    if (!strcmp(an.set.custom_names[i], clean)) AnSelectClip(MAG_ANIM_COUNT + i);
            }
            AnSetStatus(ok ? "Adlı klip eklendi: betikte PlayAnimation(nesne, \"ad\")." : ed.error);
        }
    }
    y += rh + ShDp(8);
    ShRect back = {right.x, y, right.w, rh};
    if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.svclose", 0), back);
    if (AnHomeShow(y, rh) && LoRowButton(ShId("an.svclose", 0), back, "‹ Klibe dön", false)) an.sheet_view = false;
    *yp = y + rh + ShDp(10);
}
// --- Sahne, oynatma cubugu, zaman seridi -----------------------------------------------------------------------------
static const char* AnClipRecordName(int c);
static void AnTimeline(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    if (!clip->defined || clip->count <= 0) return;
    int now = AnFrameOf(clip), dirs = an.set.directions == 8 ? 8 : 4, dir = an.dir_view < 4 || an.dir_view >= 10 ? an.dir : 0;
    bool one = an.set.directions == 1;
    ShRect area = ShInset(r, 6);
    f32 cw = fminf(ShDp(84), fmaxf(ShDp(56), area.w / (f32)clip->count)), total = cw * (f32)clip->count;
    if (ShHover(area) && shu.in.wheel) an.tl_scroll -= shu.in.wheel * cw;
    f32 most = fmaxf(0, total - area.w);
    an.tl_scroll = an.tl_scroll < 0 ? 0 : an.tl_scroll > most ? most : an.tl_scroll;
    int sel_first, sel_count;
    AnFrameSelection(&sel_first, &sel_count);
    for (int f = 0; f < clip->count; ++f) {
        ShRect cell = {area.x + (f32)f * cw - an.tl_scroll, area.y, cw - ShDp(4), area.h};
        if (cell.x < area.x - 0.5f || cell.x + cell.w > area.x + area.w + 0.5f) continue;
        uint64_t id = ShId("an.frame", f);
        bool on = f == now || (f >= sel_first && f < sel_first + sel_count);
        ShFillRound(cell, 4, on ? t->accent_soft : ShHover(cell) ? t->hover : t->panel);
        if (f == now) ShFillRound((ShRect){cell.x, cell.y + cell.h - ShDp(3), cell.w, ShDp(3)}, 1, t->accent);
        bool mirror;
        int row = AnClipRow(clip, dir, &mirror);
        ShRect pic = {cell.x + ShDp(4), cell.y + ShDp(16), cell.w - ShDp(8), cell.h - ShDp(36)};
        ShFillRound(pic, 3, 0x12161B);
        AnCell(ShInset(pic, 1), clip->column + f, row, mirror);
        if (EdCheckHas(an.anim, c, one ? 0 : dir % dirs, f)) { // hatali kare
            ShRect lines[4] = {{pic.x, pic.y, pic.w, 2}, {pic.x, pic.y + pic.h - 2, pic.w, 2}, {pic.x, pic.y, 2, pic.h}, {pic.x + pic.w - 2, pic.y, 2, pic.h}};
            for (int i = 0; i < 4; ++i) ShFill(lines[i], 0xE5534B);
        }
        char num[8], ms[24];
        snprintf(num, sizeof(num), "%d", f + 1);
        ShPvLine((ShRect){cell.x + ShDp(5), cell.y, cell.w - ShDp(10), ShDp(16)}, 11, on ? t->text : t->dim, num);
        int foot = AnFootAt(c, f);
        if (foot >= 0) { // ayak sesi: sol / sag
            ShRect dot = {cell.x + cell.w - ShDp(13), cell.y + ShDp(4), ShDp(8), ShDp(8)};
            ShFillRound(dot, 4, foot ? 0x61AFEF : 0x98C379);
        }
        AnCueMarks(cell, c, f);
        snprintf(ms, sizeof(ms), "%d ms", (int)(MagClipFrameTime(clip, f) * 1000.0f + 0.5f));
        ShTextIn(SH_FONT_BODY, (ShRect){cell.x, cell.y + cell.h - ShDp(19), cell.w, ShDp(16)}, 11, clip->ms[f] ? t->accent : t->dim, ms, SH_ALIGN_CENTER);
        ShFieldSeen(id, cell);
        AnFrameCell(cell, f);
        if (ShHover(cell) && shu.in.rpressed) { // karenin menusu: kare islemleri, ses, efekt, ayak sesi, vurus karesi
            if (f < sel_first || f >= sel_first + sel_count) AnFrameSelect(f, false);
            else AnSeekFrame(clip, f);
            AnFrameMenu(c, f, shu.in.mx, shu.in.my);
            shu.in.rpressed = false;
        }
    }
    AnFrameDrag(area, cw, clip->count);
}
static void AnTransport(ShRect r) {
    const ShTheme* t = &shu.theme;
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    f32 b = r.h, x = r.x;
    static const int icons[4] = {SH_ICON_RESTART, SH_ICON_REWIND, SH_ICON_PLAY, SH_ICON_STEP};
    static const char* keys[4] = {"an.tfirst", "an.tprev", "an.tplay", "an.tnext"};
    for (int i = 0; i < 4; ++i) {
        ShRect btn = {x, r.y, b + ShDp(6), b};
        ShFieldSeen(ShId(keys[i], 0), btn);
        int icon = i == 2 && !an.paused ? SH_ICON_PAUSE : icons[i];
        if (ShIconButton(ShId(keys[i], 0), btn, icon, i == 2 && !an.paused)) {
            if (i == 0) AnSeekFrame(clip, 0);
            else if (i == 1) AnSeekFrame(clip, AnFrameOf(clip) - 1);
            else if (i == 2) an.paused = !an.paused;
            else AnSeekFrame(clip, AnFrameOf(clip) + 1);
        }
        x += b + ShDp(10);
    }
    int picked = -1;
    if (x + 4 * (b + ShDp(4)) <= r.x + r.w) r.w -= AnFrameButtons(r) + ShDp(4); // sagda kare dugmeleri (dar sahnede sag tik ve tuslar)
    ShRect sp = {x + ShDp(4), r.y, ShDp(110), b};
    if (sp.x + sp.w > r.x + r.w) return; // dar sahne: yalniz oynatma dugmeleri
    if (ShFieldChoice(ShId("an.speed", 0), sp, "", an_speed_names[an.speed], an_speed_names, 5, &picked) && picked >= 0) an.speed = picked;
    x += ShDp(122);
    if (clip->defined) {
        char line[96], name[48];
        AnClipLabel(c, name, sizeof(name));
        int f = AnFrameOf(clip);
        snprintf(line, sizeof(line), "%s · kare %d / %d · %d ms · toplam %.2f sn", name, f + 1, clip->count,
                 (int)(MagClipFrameTime(clip, f) * 1000.0f + 0.5f), (double)MagClipLength(clip));
        ShPvLine((ShRect){x, r.y, r.x + r.w - x, b}, 12, t->dim, line);
    }
}
static void AnStage(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 bar = ShDp(28), gap = ShDp(6), x = r.x;
    // Yonler: "Tum yonler" izgarasi (8 yonlu sayfada pusula gibi 3x3: caprazlar koselerde, dort yonde 2x2) ya da secilen
    // tek yon buyuk. Karakter degisince izgara acilir (karakterin butun yonleri bir bakista).
    static int seen_anim = -2;
    if (an.anim != seen_anim) seen_anim = an.anim, an.dir_view = 4;
    bool eight = an.set.directions == 8;
    {
        const char* all = "Tüm yönler";
        f32 w = ShTextWidth(SH_FONT_BODY, all, 12) + ShDp(20);
        ShRect b = {x, r.y, w, bar};
        ShFieldSeen(ShId("an.dirview", 4), b);
        if (LoRowButton(ShId("an.dirview", 4), b, all, an.dir_view == 4 && !an.sheet_view)) an.dir_view = 4, an.sheet_view = false;
        x += w + ShDp(6);
        int count = eight ? 8 : 4, now = an.dir_view == 4 ? -1 : an.dir_view >= 10 ? an.dir_view - 6 : an.dir_view, picked = -1;
        char shown[40];
        snprintf(shown, sizeof(shown), "Tek yön: %s", now >= 0 && now < 8 ? an_dir8_names[now] : "seç");
        f32 cw = ShDp(150);
        if (x + cw <= r.x + r.w - ShDp(200)) {
            ShRect c = {x, r.y, cw, bar};
            if (ShFieldChoice(ShId("an.dirpick", 0), c, NULL, shown, an_dir8_names, count, &picked) && picked >= 0 && picked < count)
                an.dir_view = picked < 4 ? picked : picked + 6, an.sheet_view = false;
            x += cw + ShDp(6);
        }
        x += AnEditButtons(x, r.y, bar, r.x + r.w - ShDp(170));
        if (an.edit && (an.dir_view == 4 || an.sheet_view)) AnEditMode(an.edit); // izgara ve sayfa gorunumunde duzenleme yok
    }
    if (an.dir_view < 4) an.dir = an.dir_view;
    else if (an.dir_view >= 10) an.dir = an.dir_view - 6;
    sh_pv.stage_dir = an.dir_view == 4 ? -1 : an.dir; // yandaki canli sahne ayni yone bakar (Tum yonler: sirayla doner)
    { // sagda: sayfa gorunumu, uzaklas/yaklas
        f32 rx = r.x + r.w;
        ShRect zin = {rx - bar, r.y, bar, bar}, zout = {rx - 2 * bar - ShDp(3), r.y, bar, bar};
        f32 sw = ShTextWidth(SH_FONT_BODY, "Sayfa", 12) + ShDp(40);
        bool fits = x + sw + 2 * bar + ShDp(9) <= rx; // dar sahnede yakinlastirma yalniz tekerlekle
        if (!fits) zout.x = rx + ShDp(6);
        if (fits && ShIconButtonText(ShId("an.zoomin", 0), zin, "+")) an.zoom = an.zoom >= 1600 ? 1600 : an.zoom + 25;
        if (fits && ShIconButtonText(ShId("an.zoomout", 0), zout, "-")) an.zoom = an.zoom <= 25 ? 25 : an.zoom - 25;
        ShRect sv = {zout.x - sw - ShDp(6), r.y, sw, bar};
        ShFieldSeen(ShId("an.sheetview", 0), sv);
        if (ShButtonIcon(ShId("an.sheetview", 0), sv, SHI_GRID, "Sayfa", SH_BUTTON_NORMAL, an.sheet_view)) an.sheet_view = !an.sheet_view, an.sv_count = 0;
    }
    f32 tl_h = ShDp(96), tr_h = ShDp(30);
    ShRect area = {r.x, r.y + bar + gap, r.w, r.h - bar - gap - tr_h - tl_h - 2 * gap};
    if (an.sheet_view)
        AnSheetView(area);
    else if (an.dir_view == 4) {
        int keep = an.dir, cols = eight ? 3 : 2;
        f32 cw = floorf((area.w - gap * (f32)(cols - 1)) / (f32)cols), ch = floorf((area.h - gap * (f32)(cols - 1)) / (f32)cols);
        // 8 yon: ust sira sol-arka, arka, sag-arka; orta sol, (bos), sag; alt sol-on, on, sag-on. 4 yon: on, sol / arka, sag.
        static const int grid8[9] = {6, 3, 7, 1, -1, 2, 4, 0, 5}, grid4[4] = {0, 1, 3, 2};
        for (int i = 0; i < cols * cols; ++i) {
            int d = eight ? grid8[i] : grid4[i];
            if (d < 0) continue;
            ShRect cell = {area.x + (f32)(i % cols) * (cw + gap), area.y + (f32)(i / cols) * (ch + gap), cw, ch};
            an.dir = d;
            AnPreview(cell);
            ShPvLine((ShRect){cell.x + ShDp(8), cell.y + ShDp(4), cell.w - ShDp(16), ShDp(20)}, 12, t->dim, an_dir8_names[d]);
            uint64_t pick = ShId("an.dircell", d); // hucreye cift tik: o yon buyuk
            ShFieldSeen(pick, cell);
            if (ShHover(cell) && shu.in.double_click) an.dir_view = d < 4 ? d : d + 6;
        }
        an.dir = keep;
    } else
        AnPreview(area);
    if (!an.sheet_view) { // tekerlek: yakinlas/uzaklas (tek yonde imlecin altindaki nokta yerinde), orta tus: kaydir
        ShInput* in = &shu.in;
        if (ShHover(area) && in->wheel) {
            int was = an.zoom > 0 ? an.zoom : 100, next = (int)((f32)was * (in->wheel > 0 ? 1.25f : 0.8f) + 0.5f);
            next = next < 25 ? 25 : next > 1600 ? 1600 : next;
            if (an.dir_view != 4) { // zemin noktasi (cx, ground) imlece gore olceklenir
                f32 ratio = (f32)next / (f32)was, ox = area.x + area.w * 0.5f + an.pan_x, oy = area.y + area.h * 0.86f + an.pan_y;
                an.pan_x += (in->mx - ox) * (1 - ratio), an.pan_y += (in->my - oy) * (1 - ratio);
            }
            an.zoom = next;
            in->wheel = 0;
        }
        static ShPanDrag drag; // orta ya da sag tusla surukle: kaydir (sag tik kipirdamadan birakilinca menu)
        f32 dx, dy;
        if (ShDragPan(area, &drag, &dx, &dy) && an.dir_view != 4) an.pan_x += dx, an.pan_y += dy;
        if (an.dir_view == 4) an.pan_x = an.pan_y = 0; // izgarada her hucre ortada
        an.pan_x = fmaxf(-area.w * 0.5f, fminf(area.w * 0.5f, an.pan_x));
        an.pan_y = fmaxf(-area.h * 0.8f, fminf(area.h * 0.2f, an.pan_y));
        ShZoom z = {(f32)an.zoom / 100.0f, an.pan_x, an.pan_y, {0}};
        ShZoomBadge(&z, area, "an.zoomfit");
        if (!ShZoomed(&z)) an.zoom = 100, an.pan_x = an.pan_y = 0;
    }
    if (ShHover(area) && shu.in.rpressed && !an.sheet_view) {
        if (an.edit == AN_EDIT_LAYERS && ed_pose.open && an.over_layer >= 0) AnLayerMenu(an.over_layer, shu.in.mx, shu.in.my);
        else AnStudioMenu(shu.in.mx, shu.in.my);
        shu.in.rpressed = false;
    }
    AnTransport((ShRect){r.x, area.y + area.h + gap, r.w, tr_h});
    AnTimeline((ShRect){r.x, area.y + area.h + gap + tr_h + gap, r.w, tl_h});
}
// Secili kare: suresi (time), ayak sesi (event 0/1), sesi ve efekti (cue).
static void AnFramePanel(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    int f = AnFrameOf(clip);
    char head[32];
    snprintf(head, sizeof(head), "Kare %d", f + 1);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, head);
    y += ShDp(26);
    int ms = clip->ms[f];
    if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.ftime", 0), (ShRect){right.x, y, right.w, rh}, "Süre (ms, 0 = hız)", &ms, 0, 10000, 10)) {
        char key[48], line[64];
        snprintf(key, sizeof(key), "time %s %d", AnClipRecordName(c), f);
        snprintf(line, sizeof(line), "%s %d", key, ms);
        AnSetStatus(EdAnimRecord(an.anim, key, ms > 0 ? line : NULL) ? (ms > 0 ? "Kare süresi yazıldı." : "Kare klibin hızına döndü.") : ed.error);
        AnRefresh(); // sureler degisti: ayni karede kal
        AnSeekFrame(EdCheckClip(&an.set, c), f);
        clip = EdCheckClip(&an.set, c);
    }
    y += rh + ShDp(4);
    static const char* feet[3] = {"Yok", "Sol ayak", "Sağ ayak"};
    int foot = AnFootAt(c, f), picked = -1;
    if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.ffoot", 0), (ShRect){right.x, y, right.w, rh}, "Ayak sesi", feet[foot + 1], feet, 3, &picked) && picked >= 0 &&
        picked != foot + 1) {
        AnSetStatus(AnFootWrite(c, f, picked - 1) ? (picked ? "Ayak sesi bu karede: zemine göre çalar." : "Ayak sesi kaldırıldı.") : ed.error);
    }
    y += rh + ShDp(4);
    if (AnHomeShow(y, ShDp(20))) ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 11, t->dim, "Ayak sesi project.mag footstep tablosundan, zemine göre.");
    y += ShDp(24);
    AnCuePanel(right, &y, c, f);
    *yp = y;
}
static void AnCheckList(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp;
    int total = EdAnimCheck(an.anim);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Denetim");
    y += ShDp(26);
    if (total <= 0) {
        if (AnHomeShow(y, ShDp(20)))
            ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 12, total == 0 ? 0x6CC28A : t->dim,
                     total == 0 ? "Temiz: kopuk parça, taban kayması, yarı saydam piksel yok." : "Sayfa okunamadı.");
        *yp = y + ShDp(28);
        return;
    }
    int rows = ed_check_count < 6 ? ed_check_count : 6;
    for (int i = 0; i < rows; ++i) {
        const EdCheckFinding* f = &ed_check[i];
        ShRect b = {right.x, y, right.w, ShDp(24)};
        if (AnHomeShow(b.y, b.h)) ShFieldSeen(ShId("an.check", i), b);
        if (AnHomeShow(b.y, b.h) && LoRowButton(ShId("an.check", i), b, f->text, false)) {
            AnSelectClip(f->clip);
            an.dir = an.set.directions == 8 || f->dir < 4 ? f->dir : (f->dir == 4 || f->dir == 6) ? 1 : 2;
            an.dir_view = an.dir < 4 ? an.dir : an.dir + 6;
            const MagAnimClip* clip = EdCheckClip(&an.set, f->clip);
            if (f->frame >= 0) AnSeekFrame(clip, f->frame);
            else an.paused = true;
            AnSetStatus(f->text);
        }
        y += ShDp(26);
    }
    if (total > rows) {
        char more[48];
        snprintf(more, sizeof(more), "+%d bulgu daha", total - rows);
        if (AnHomeShow(y, ShDp(18))) ShPvLine((ShRect){right.x, y, right.w, ShDp(18)}, 12, t->dim, more);
        y += ShDp(20);
    }
    *yp = y + ShDp(8);
}
// dovus (motorun genel parcalari). Secili klip dizide mi (sol tik; sira, aci, menzil, hasar, vurus karesi,
// etkin kare, sonraki vurus suresi), atilma (Bosluk) klibi ve degerleri, hasardan sonra dokunulmazlik (ayar hurt_guard),
// efektleri sahnede goster. Kayitlar .animag'a yazilir (combo, dash); motor dogrular. Oyuna ozgu kurallar (mizrak, atilma
// haklari, carpma) oyunun betiginde: ornek examples/dovus/kamci_dovusu.magc.
static const char* AnClipRecordName(int c) {
    return c < MAG_ANIM_COUNT ? mag_anim_names[c] : an.set.custom_names[c - MAG_ANIM_COUNT];
}
static bool AnComboWrite(const MagAnimCombo* k) {
    char key[48], line[400];
    const char* name = AnClipRecordName(k->clip);
    size_t at = 0;
    int given = k->fit ? k->given : MAG_COMBO_REACH | MAG_COMBO_HIT | MAG_COMBO_ACTIVE; // 'auto': yalniz elle verilenler yazilir
    snprintf(key, sizeof(key), "combo %s", name);
    bool ok = AseAppend(line, sizeof(line), &at, "combo %s%s angle=%d", name, k->fit ? " auto" : "", k->angle);
    if (given & MAG_COMBO_REACH) ok = ok && AseAppend(line, sizeof(line), &at, " reach=%d", k->reach);
    ok = ok && AseAppend(line, sizeof(line), &at, " damage=%d", k->damage);
    if (given & MAG_COMBO_HIT) ok = ok && AseAppend(line, sizeof(line), &at, " hit=%d", k->hit);
    if (given & MAG_COMBO_ACTIVE) ok = ok && AseAppend(line, sizeof(line), &at, " active=%d", k->active);
    ok = ok && AseAppend(line, sizeof(line), &at, " window=%d", k->window);
    for (int d = 0; d < 8 && ok; ++d)
        if (k->dir_reach[d]) ok = AseAppend(line, sizeof(line), &at, " %s=%d", mag_direction8_names[d], k->dir_reach[d]);
    return ok && EdAnimRecord(an.anim, key, line);
}
// Klibin vurus efekti (cizimi) var mi: 'auto' ancak o zaman olcebilir.
static bool AnComboHasFx(int clip) {
    for (int i = 0; i < an.set.fx_count; ++i)
        if (an.set.fx[i].clip == clip) return true;
    return false;
}
// 'auto' kapanirken motorun olctugu degerler elle yazilmis gibi kalir: oyunda hicbir sey degismez.
static void AnComboFreeze(MagAnimCombo* k) {
    int longest = 0;
    for (int d = 0; d < 8; ++d) {
        if (an.set.directions != 8 && d >= 4) break;
        int reach = (int)(MagComboReach(&an.set, k, d, 1) + 0.5f);
        k->dir_reach[d] = reach < 8 ? 8 : reach > 4096 ? 4096 : reach;
        if (k->dir_reach[d] > longest) longest = k->dir_reach[d];
    }
    if (!(k->given & MAG_COMBO_REACH)) k->reach = longest;
    k->fit = false;
}
// Dizinin sirasi: butun combo kayitlari silinip yeni sirayla eklenir.
static bool AnComboOrder(const MagAnimCombo* list, int count) {
    if (!EdAnimRecord(an.anim, "combo", NULL)) return false;
    for (int i = 0; i < count; ++i)
        if (!AnComboWrite(&list[i])) return false;
    return true;
}
// Klip secici: "Yok"/"Eski" + butun klipler. Donus: secilen klip (-1 yok, -2 eski) ya da -3 degismedi.
static int AnClipPick(uint64_t id, ShRect r, const char* label, int now, const char* none, const char* old) {
    static char names[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 2][40];
    static const char* items[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 2];
    static int ids[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 2];
    int n = 0, shown = 0;
    if (old) snprintf(names[n], 40, "%s", old), ids[n++] = -2;
    snprintf(names[n], 40, "%s", none), ids[n++] = -1;
    for (int c = 0; c < MAG_ANIM_COUNT + an.set.custom_count; ++c)
        if (EdCheckClip(&an.set, c)->defined) AnClipLabel(c, names[n], 40), ids[n++] = c;
    for (int i = 0; i < n; ++i) {
        items[i] = names[i];
        if (ids[i] == now) shown = i;
    }
    int picked = -1;
    if (ShFieldChoice(id, r, label, items[shown], items, n, &picked) && picked >= 0 && picked < n && picked != shown) return ids[picked];
    return -3;
}
static void AnCombatPanel(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Dövüş");
    y += ShDp(26);
    int c = AnStudioClip(), at = -1;
    char label[48], text[120];
    MagAnimCombo list[MAG_COMBO_MAX];
    int count = an.set.combo_count;
    memcpy(list, an.set.combo, sizeof(list));
    for (int i = 0; i < count; ++i)
        if (list[i].clip == c) at = i;
    AnClipLabel(c, label, sizeof(label));
    bool in = at >= 0;
    snprintf(text, sizeof(text), "Dizide (sol tık): %s", label);
    ShRect tb = {right.x, y, right.w, rh};
    if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.combo", 0), tb);
    if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.combo", 0), tb, text, &in)) {
        if (in && count == MAG_COMBO_MAX)
            AnSetStatus("Dizide en çok 8 vuruş.");
        else if (in) {
            MagAnimCombo k = {c, 60, 112, 100, 0, 2, 600};
            k.fit = AnComboHasFx(c); // efekti olan klibi motor cizimden ayarlar
            AnSetStatus(AnComboWrite(&k) ? "Klip dizinin sonuna eklendi: oyunda sol tıkla sırayla." : ed.error);
        } else {
            char key[48];
            snprintf(key, sizeof(key), "combo %s", AnClipRecordName(c));
            AnSetStatus(EdAnimRecord(an.anim, key, NULL) ? "Klip diziden çıkarıldı." : ed.error);
        }
        AnRefresh();
        count = an.set.combo_count;
        memcpy(list, an.set.combo, sizeof(list));
        at = -1;
        for (int i = 0; i < count; ++i)
            if (list[i].clip == c) at = i;
    }
    y += rh + ShDp(4);
    if (at >= 0) {
        MagAnimCombo k = list[at];
        int frames = EdCheckClip(&an.set, c)->count;
        snprintf(text, sizeof(text), "Sıra %d / %d", at + 1, count);
        f32 bw = ShDp(64);
        if (AnHomeShow(y, rh)) {
            ShPvLine((ShRect){right.x, y + ShDp(4), right.w - 2 * bw - ShDp(8), ShDp(20)}, 12, t->text, text);
            ShRect up = {right.x + right.w - 2 * bw - ShDp(4), y, bw, rh}, down = {right.x + right.w - bw, y, bw, rh};
            ShFieldSeen(ShId("an.cup", 0), up);
            ShFieldSeen(ShId("an.cdown", 0), down);
            int to = -1;
            if (LoRowButton(ShId("an.cup", 0), up, "Önce", false) && at > 0) to = at - 1;
            if (LoRowButton(ShId("an.cdown", 0), down, "Sonra", false) && at + 1 < count) to = at + 1;
            if (to >= 0) {
                MagAnimCombo swap = list[at];
                list[at] = list[to];
                list[to] = swap;
                AnSetStatus(AnComboOrder(list, count) ? "Dizinin sırası yazıldı." : ed.error);
            }
        }
        y += rh + ShDp(4);
        struct {
            const char* name;
            int *value, low, high, step;
        } fields[6] = {{"Yay açısı (°)", &k.angle, 1, 360, 5},       {"Menzil, bütün yönler (px)", &k.reach, 8, 4096, 16},
                       {"Hasar (%)", &k.damage, 1, 1000, 10},       {"Vuruş karesi", &k.hit, 0, frames - 1, 1},
                       {"Etkin kare sayısı", &k.active, 1, 64, 1}, {"Sonraki vuruş süresi (ms)", &k.window, 0, 10000, 50}};
        bool changed = false;
        if (AnComboHasFx(c)) {
            bool fit = k.fit;
            ShRect fb = {right.x, y, right.w, rh};
            if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.cauto", 0), fb);
            if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.cauto", 0), fb, "Çizimden kendisi ayarla", &fit)) {
                if (fit) {
                    k.fit = true, k.given = 0;
                    memset(k.dir_reach, 0, sizeof(k.dir_reach));
                } else
                    AnComboFreeze(&k);
                AnSetStatus(!AnComboWrite(&k) ? ed.error : fit ? "Menzil ve vuruş kareleri çizimden ölçüldü." : "Ölçülen değerler yazıldı; artık elle değişir.");
                AnRefresh();
                *yp = y; // kayit degisti: panel sonraki karede yeni degerlerle
                return;
            }
            y += rh + ShDp(4);
        }
        for (int i = 0; i < 6; ++i) {
            if (i == 1 && k.fit && !(k.given & MAG_COMBO_REACH)) continue; // menzil cizimden, yone gore: asagida
            int shown_value = i == 3 ? *fields[i].value + 1 : *fields[i].value; // vurus karesi 1'den sayilir
            int low = i == 3 ? 1 : fields[i].low, high = i == 3 ? frames : fields[i].high;
            // Cizimden ayarlanan vurusun karesi yone gore: bakilan yonunki gosterilir; elle yazilirsa butun yonlerde o kare.
            bool own_hit = i == 3 && k.fit, back_hit = own_hit && (k.given & MAG_COMBO_HIT) != 0;
            const char* field_name = fields[i].name;
            char hit_name[64];
            if (own_hit) {
                int d = an.set.directions == 1 ? (an.set.facing ? an.set.facing : 2) : an.dir % (an.set.directions == 8 ? 8 : 4), first, last;
                MagComboFrames(&an.set, &k, d, &first, &last);
                shown_value = first + 1;
                snprintf(hit_name, sizeof(hit_name), back_hit ? "Vuruş karesi, bütün yönler" : "Vuruş karesi: %s", an_dir8_names[d]);
                field_name = hit_name;
            }
            f32 hit_w = back_hit ? ShDp(64) : 0;
            if (back_hit && AnHomeShow(y, rh)) {
                ShRect hb = {right.x + right.w - hit_w + ShDp(4), y, hit_w - ShDp(4), rh};
                ShFieldSeen(ShId("an.chitreset", 0), hb);
                if (LoRowButton(ShId("an.chitreset", 0), hb, "Çizimden", false)) {
                    k.given &= ~MAG_COMBO_HIT;
                    changed = true;
                }
            }
            if (AnHomeShow(y, rh) &&
                ShFieldNumber(ShId("an.cfield", i), (ShRect){right.x, y, right.w - hit_w, rh}, field_name, &shown_value, low, high, fields[i].step)) {
                *fields[i].value = i == 3 ? shown_value - 1 : shown_value;
                if (i == 1) memset(k.dir_reach, 0, sizeof(k.dir_reach)); // butun yonler ayni
                k.given |= i == 1 ? MAG_COMBO_REACH : i == 3 ? MAG_COMBO_HIT : i == 4 ? MAG_COMBO_ACTIVE : 0;
                changed = true;
            }
            y += rh + ShDp(4);
            if (i != 1 && !(i == 0 && k.fit && !(k.given & MAG_COMBO_REACH))) continue;
            // Sahnede bakilan yonun menzili; yazilmissa Geri al olcuye (auto) ya da butun yonlerin degerine doner.
            int d = an.set.directions == 1 ? (an.set.facing ? an.set.facing : 2) : an.dir % (an.set.directions == 8 ? 8 : 4);
            int reach = (int)(MagComboReach(&an.set, &k, d, 1) + 0.5f);
            f32 back = k.dir_reach[d] ? ShDp(64) : 0;
            char name[64];
            snprintf(name, sizeof(name), "Menzil: %s (px)", an_dir8_names[d]);
            if (AnHomeShow(y, rh)) {
                if (ShFieldNumber(ShId("an.cdir", 0), (ShRect){right.x, y, right.w - back, rh}, name, &reach, 8, 4096, 8)) {
                    k.dir_reach[d] = reach;
                    changed = true;
                }
                if (back > 0) {
                    ShRect rb = {right.x + right.w - back + ShDp(4), y, back - ShDp(4), rh};
                    ShFieldSeen(ShId("an.cdirreset", 0), rb);
                    if (LoRowButton(ShId("an.cdirreset", 0), rb, "Geri al", false)) {
                        k.dir_reach[d] = 0;
                        changed = true;
                    }
                }
            }
            y += rh + ShDp(4);
        }
        if (changed) AnSetStatus(AnComboWrite(&k) ? "Vuruş yazıldı." : ed.error);
        if (AnHomeShow(y, ShDp(20)))
            ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 11, t->dim, "Vuruş karesinde yay içindeki düşmana bir kez vurur.");
        y += ShDp(24);
    }
    AnHitPanel(right, &y);
    AnStretchPanel(right, &y);
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Atılma ve isabet");
    y += ShDp(26);
    // Atilma (Bosluk)
    const MagAnimDash* da = &an.set.dash;
    int pick = !AnHomeShow(y, rh) ? -3 : AnClipPick(ShId("an.dash", 0), (ShRect){right.x, y, right.w, rh}, "Atılma (Boşluk)", da->defined ? da->clip : -2, "Klipsiz", "Eski kaçınma");
    if (pick != -3) {
        char line[160];
        if (pick == -2)
            AnSetStatus(EdAnimRecord(an.anim, "dash", NULL) ? "Atılma kaldırıldı: eski kaçınma (dayanıklılık)." : ed.error);
        else {
            snprintf(line, sizeof(line), "dash %s distance=%d time=%d guard=%d cooldown=%d", pick < 0 ? "none" : AnClipRecordName(pick),
                     da->defined ? da->distance : 160, da->defined ? da->time : 180, da->defined ? da->guard : 220, da->defined ? da->cooldown : 400);
            AnSetStatus(EdAnimRecord(an.anim, "dash", line) ? "Atılma yazıldı: oyunda Boşluk." : ed.error);
        }
        AnRefresh();
    }
    y += rh + ShDp(4);
    if (da->defined) {
        MagAnimDash s = *da;
        struct {
            const char* name;
            int *value, low, high, step;
        } fields[4] = {{"Mesafe (px)", &s.distance, 8, 2048, 8}, {"Süre (ms)", &s.time, 30, 2000, 10},
                       {"Dokunulmazlık (ms)", &s.guard, 0, 5000, 10}, {"Bekleme (ms)", &s.cooldown, 0, 60000, 50}};
        bool changed = false;
        for (int i = 0; i < 4; ++i) {
            int v = *fields[i].value;
            if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.dfield", i), (ShRect){right.x, y, right.w, rh}, fields[i].name, &v, fields[i].low, fields[i].high, fields[i].step)) {
                *fields[i].value = v;
                changed = true;
            }
            y += rh + ShDp(4);
        }
        if (changed) {
            char line[160];
            snprintf(line, sizeof(line), "dash %s distance=%d time=%d guard=%d cooldown=%d", s.clip < 0 ? "none" : AnClipRecordName(s.clip), s.distance,
                     s.time, s.guard, s.cooldown);
            AnSetStatus(EdAnimRecord(an.anim, "dash", line) ? "Atılma yazıldı." : ed.error);
        }
    }
    { // hasardan sonra dokunulmazlik (proje ayari)
        char now[24] = "";
        int guard = EdSettingValue("hurt_guard", now, sizeof(now)) && now[0] ? atoi(now) : 500;
        if (AnHomeShow(y, rh) && ShFieldNumber(ShId("an.hurtguard", 0), (ShRect){right.x, y, right.w, rh}, "Hasar sonrası dokunulmaz (ms)", &guard, 0, 5000, 50)) {
            char value[16];
            snprintf(value, sizeof(value), "%d", guard);
            AnSetStatus(EdSetSettingKey("hurt_guard", value) ? "Ayar yazıldı (hurt_guard): karakter bu sürede yanıp söner." : ed.error);
        }
        y += rh + ShDp(4);
    }
    { // sersemletme (Eksikler 6): boss payi ve art arda sersemletme
        static const struct {
            const char *id, *key, *label, *done;
            int usual, high, step;
        } rows[2] = {{"an.bossstun", "boss_stun", "Boss sersemletme payı (%)", "Ayar yazıldı (boss_stun): boss bu oranda sersemler; 0 hiç.", 100, 100, 10},
                     {"an.stunagain", "stun_again", "Üst üste sersemletme yarılanır (ms içinde)", "Ayar yazıldı (stun_again): bu sürede ikinci sersemletme yarı sürer; 0 kapalı.", 0, 60000, 500}};
        for (int k = 0; k < 2; ++k) {
            char now[24] = "";
            int v = EdSettingValue(rows[k].key, now, sizeof(now)) && now[0] ? atoi(now) : rows[k].usual;
            if (AnHomeShow(y, rh) && ShFieldNumber(ShId(rows[k].id, 0), (ShRect){right.x, y, right.w, rh}, rows[k].label, &v, 0, rows[k].high, rows[k].step)) {
                char value[16];
                snprintf(value, sizeof(value), "%d", v);
                AnSetStatus(EdSetSettingKey(rows[k].key, value) ? rows[k].done : ed.error);
            }
            y += rh + ShDp(4);
        }
    }
    { // vurus hissi (proje ayari hit_feel): isabette kisa duraklama, dusmani geri itme, sarsinti
        static const char* feel_words[4] = {"none", "soft", "balanced", "heavy"};
        static const char* feel_names[4] = {"Yok", "Yumuşak", "Dengeli", "Ağır"};
        char now[24] = "";
        int feel = 0, picked = -1;
        if (EdSettingValue("hit_feel", now, sizeof(now)))
            for (int i = 0; i < 4; ++i)
                if (!strcmp(now, feel_words[i])) feel = i;
        if (AnHomeShow(y, rh) &&
            ShFieldChoice(ShId("an.hitfeel", 0), (ShRect){right.x, y, right.w, rh}, "Vuruş hissi", feel_names[feel], feel_names, 4, &picked) &&
            picked >= 0 && picked < 4)
            AnSetStatus(EdSetSettingKey("hit_feel", feel_words[picked])
                            ? "Ayar yazıldı (hit_feel): isabette kısa duraklama ve düşmanı geri itme."
                            : ed.error);
        y += rh + ShDp(4);
        bool shake = !(EdSettingValue("hit_camera", now, sizeof(now)) && !strcmp(now, "false"));
        if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.hitcam", 0), (ShRect){right.x, y, right.w, rh}, "İsabette ekran sarsılsın", &shake))
            AnSetStatus(EdSetSettingKey("hit_camera", shake ? NULL : "false") ? "Ayar yazıldı (hit_camera)." : ed.error);
        y += rh + ShDp(4);
    }
    bool arc = !an_arc_hidden;
    if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.arcshow", 0), (ShRect){right.x, y, right.w, rh}, "Vuruş alanını sahnede göster", &arc))
        an_arc_hidden = !arc;
    y += rh + ShDp(4);
    if (AnHomeShow(y, ShDp(34)))
        ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(34)}, 11, t->dim,
                   "Sarı yay vuruşun oyunda değdiği yer; vuruş karelerinde parlar. Menzil için yayın kenarını sahnede sürükle.", 2);
    y += ShDp(38);
    if (AnHomeShow(y, ShDp(34)))
        ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(34)}, 11, t->dim,
                   "Mızrak, atılma hakları, güçlenme gibi oyuna özgü kurallar oyunun betiğinde (örnek: examples/dovus/kamci_dovusu.magc).", 2);
    y += ShDp(38);
    bool shown = !an_fx_hidden;
    if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.fxshow", 0), (ShRect){right.x, y, right.w, rh}, "Efektleri sahnede göster", &shown)) an_fx_hidden = !shown;
    y += rh + ShDp(4);
    snprintf(text, sizeof(text), an.set.fx_count ? "Efekt: %d kare (Aseprite yanındaki _baglari.json'dan)." : "Efekt yok: Aseprite yanına <ad>_baglari.json koyup yeniden al.",
             an.set.fx_count);
    if (AnHomeShow(y, ShDp(20))) ShPvLine((ShRect){right.x, y, right.w, ShDp(20)}, 11, t->dim, text);
    *yp = y + ShDp(28);
}
static void AnProperties(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect right = ShInset(r, 10);
    if (ShHover(right) && shu.in.wheel) AnHomeScroll -= shu.in.wheel * ShDp(60);
    if (AnHomeScroll < 0) AnHomeScroll = 0;
    f32 top = right.y, y = right.y - AnHomeScroll;
    an_home_top = right.y, an_home_bottom = right.y + right.h;
    const bool editing = an.edit != AN_EDIT_NONE && !an.sheet_view; // nokta ya da katman kipinde yalniz o panel
    if (an.sheet_view)
        AnSheetPanel(right, &y);
    else if (editing) {
        if (an.edit == AN_EDIT_POINTS) AnPointsPanel(right, &y);
        else AnLayersPanel(right, &y);
    } else {
        if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Klip");
        y += ShDp(26);
        AnClipEditor(right, &y);
        AnFramePanel(right, &y);
    }
    if (!editing) AnCheckList(right, &y);
    if (!editing) AnUseInGame(right, &y);
    if (!editing) { // projenin cizimi (25.7): boyali karakter ve dekor yumusak olceklenir
        bool painted = mag_art_smooth != 0;
        if (AnHomeShow(y, ShDp(26)) && ShFieldToggle(ShId("an.art", 0), (ShRect){right.x, y, right.w, ShDp(26)}, "Boyalı çizim (proje)", &painted)) {
            bool ok = EdSetSettingKey("art", painted ? "painted" : "pixel");
            if (ok) mag_art_smooth = painted, EdAnimCachesReset();
            AnSetStatus(ok ? (painted ? "Boyalı çizim: resimler yumuşak ölçeklenir." : "Piksel sanatı: resimler keskin ölçeklenir.") : ed.error);
        }
        y += ShDp(32);
    }
    if (!an.sheet_view && !editing) AnWearPanel(right, &y); // 28.4: giysi, esya, yara
    if (!an.sheet_view && !editing) AnCombatPanel(right, &y); // dizi, mizrak, atilma
    f32 content = y + AnHomeScroll - top;
    if (AnHomeScroll > content - right.h) AnHomeScroll = fmaxf(0, content - right.h);
    an_home_top = -1e9f, an_home_bottom = 1e9f;
}
// Klavye: fare studyodayken, yazi alani odakta degilken.
static void AnStudioKeys(ShRect r) {
    if (shu.focus != 0 || !ShHover(r)) return;
    int c = AnStudioClip();
    const MagAnimClip* clip = EdCheckClip(&an.set, c);
    for (int i = 0; i < shu.in.char_count; ++i)
        if (shu.in.chars[i] == ' ') an.paused = !an.paused;
    if (AnFrameKeys()) return; // kopyala, sil, tasi; katman ve nokta kipinde oklar piksel tasir
    if (shu.in.left) AnSeekFrame(clip, AnFrameOf(clip) - 1);
    if (shu.in.right) AnSeekFrame(clip, AnFrameOf(clip) + 1);
    if (shu.in.home) AnSeekFrame(clip, 0);
    if (shu.in.up || shu.in.down_key) { // onceki / sonraki klip
        int ids[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM], n = 0, at = 0;
        for (int k = 0; k < MAG_ANIM_COUNT + an.set.custom_count; ++k)
            if (EdCheckClip(&an.set, k)->defined) {
                if (k == c) at = n;
                ids[n++] = k;
            }
        if (n) AnSelectClip(ids[(at + (shu.in.up ? n - 1 : 1)) % n]);
    }
}
// Bos durum: karakter yok ya da okunamadi.
static void AnStudioEmpty(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    f32 w = fminf(ShDp(520), r.w - ShDp(40)), x = r.x + (r.w - w) * 0.5f, y = r.y + r.h * 0.22f;
    bool broken = AnIsCharacter(an.anim);
    const char* lines[4] = {"Aseprite (.aseprite): etiketler klip olur.", "PNG: kare sayfası, kare dizisi, tek duruş ya da yön resimleri.",
                            "3B manken (.glb): bütün hareketler 4 yönlü kareye pişer.", "Dosyayı ya da klasörü bu ekrana bırakabilirsin."};
    y += AnInfoBox((ShRect){x, y, w, 0}, broken ? "Bu animasyon okunamadı (eski iskeletli biçim kaldırıldı)" : "Henüz animasyon yok", lines, 4) + ShDp(14);
    ShRect add = {x, y, w, ShDp(40)};
    ShFieldSeen(ShId("an.add", 0), add);
    if (AnBigButton(ShId("an.add", 0), add, "Animasyon ekle…", SH_BUTTON_PRIMARY)) an.want_import = 4;
    y += ShDp(52);
    bool painted = mag_art_smooth != 0; // projenin cizimi (karakterler ve dekor)
    if (ShFieldToggle(ShId("an.art", 0), (ShRect){x, y, w, ShDp(26)}, "Boyalı çizim (proje)", &painted)) {
        bool ok = EdSetSettingKey("art", painted ? "painted" : "pixel");
        if (ok) mag_art_smooth = painted, EdAnimCachesReset();
        AnSetStatus(ok ? (painted ? "Boyalı çizim: resimler yumuşak ölçeklenir." : "Piksel sanatı: resimler keskin ölçeklenir.") : ed.error);
    }
}
static void AnStudio(ShRect r) {
    if (!an.set_ok && AnIsCharacter(an.anim)) { // kayitli animasyon ama dosyasi okunamiyor
        ShBroken(r, an.anim, MagAnimationError());
        return;
    }
    if (!an.set_ok || !AnIsCharacter(an.anim)) {
        AnStudioEmpty(r);
        return;
    }
    EdAnimCheck(an.anim);
    AnStudioMenuPicked();
    AnFrameMenuPicked();
    AnEditMenus();
    AnStudioKeys(r);
    AnCueSounds();
    f32 gap = ShDp(8), lw = fminf(fmaxf(r.w * 0.17f, ShDp(170)), ShDp(250));
    if (r.w < ShDp(620)) { // dar alan (kucuk pencere, genis onizleme): uc sutun sigmaz, ozellikler alta iner
        f32 top = r.h * 0.6f;
        lw = ShDp(170);
        AnClipList((ShRect){r.x, r.y, lw, top});
        AnStage((ShRect){r.x + lw + gap, r.y, r.w - lw - gap, top});
        AnProperties((ShRect){r.x, r.y + top + gap, r.w, r.h - top - gap});
        return;
    }
    f32 side = fminf(fmaxf(r.w * 0.27f, ShDp(260)), ShDp(420));
    side = ShInnerSplit(3, (ShRect){r.x + lw + gap, r.y, r.w - lw - gap, r.h}, side, gap, true); // kenardan surukle
    AnClipList((ShRect){r.x, r.y, lw, r.h});
    AnStage((ShRect){r.x + lw + gap, r.y, r.w - lw - side - 2 * gap, r.h});
    AnProperties((ShRect){r.x + r.w - side, r.y, side, r.h});
}
