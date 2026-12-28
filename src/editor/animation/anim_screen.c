// Animator ekrani cekirdegi (27.5e: iskelet, isaret, hareket kutuphanesi ve animasyon yapay zekasi kaldirildi).
//
// Durum (an), secili animasyonun ayrismis hali (an.set, onbellek ed_revision ile), buyuk onizleme (yalniz kare sayfasi:
// secili klip, yon, kare; tek yonlu sayfada ayna; denetimde bulgusu olan kare kirmizi cerceveli), saat ve birakilan dosya.
// Ekranin kendisi anim_simple.c (ana ekran, karakter ekle karti, sayfa kurulumu).
static struct {
    int anim, dir, dir_view, step, want_import, want_select, zoom;
    bool paused, frozen, advanced; // advanced: eski sekmeli ekran yok (27.5e); kabuk uyumu icin hep false
    f32 ms, clock_ms;
    ULONGLONG clock;
    char status[400];
    // onbellek
    unsigned revision;
    int cached_anim;
    MagAnimSet set;
    char sheet_image[256];
    bool set_ok;
    // onizleme
    ShRect preview_rect;
    GameOffscreenBuffer view;
    int state; // -1: klip secimi gecerli
    int sheet_clip, sheet_clip_anim; // secili klip (durum ya da MAG_ANIM_COUNT + ozel klip; -1 bekleme)
    // 25.5g sayfa kurulumu: hucre tuvali; secim (satir, ilk sutun, kare sayisi)
    f32 ci_k, ci_x, ci_y;
    int ci_sel_row, ci_sel_col, ci_sel_count, ci_drag_col;
    // studyo (27.5f): oynatma hizi (an_speeds sirasi), sayfa gorunumu (yeni klip icin hucre secimi), kaydirmalar
    int speed;
    bool sheet_view;
    f32 clip_scroll, tl_scroll, sv_scroll;
    int sv_row, sv_col, sv_count, sv_drag;
    char new_clip[24];
    f32 pan_x, pan_y; // tek yon sahnesinin kaymasi (orta tus surukleme)
    bool panning;
    f32 pan_mx, pan_my;
    // kareye bagli ses/efekt (Eksikler 5, anim_cues.c)
    bool cue_more; // "+ bir tane daha" acik
    int menu_clip, menu_frame, menu_kind; // karenin sag tik menusu
    f32 menu_x, menu_y;
    char want_sound[96]; // dinlenecek ses (shell.c calar)
    // 28.4 (anim_frames.c): kare secimi ve tasima, sogan zari, sahnede duzenleme kipi (noktalar, katmanlar)
    int sel_anim, sel_clip, sel_first, sel_count, sel_anchor;
    int drag_from; // zaman seridinde basilan kare (-1 yok)
    bool dragging, onion, point_all;
    f32 drag_x;
    int edit, point_kind, layer, over_layer; // edit: AN_EDIT_*
    int pull, pull_px, pull_py, pull_x, pull_y; // sahnede suruklenen nokta (tur + 1) ya da katman (1)
} an;
enum { AN_EDIT_NONE, AN_EDIT_POINTS, AN_EDIT_LAYERS };
static void AnOnion(const MagAnimClip* clip, int image, int row, int frame, f32 left, f32 top, f32 scale, bool mirror); // anim_frames.c
static void AnStageEdit(ShRect r, int frame, f32 left, f32 top, f32 scale, bool mirror);
static bool AnLayerFiles(const wchar_t* const* paths, int n);
static void AnPreviewCues(int st, int dir, int frame, f32 left, f32 top, f32 scale, bool mirror, f32 cx, f32 ground, bool behind); // anim_cues.c
static f32 AnWorldScale(f32* body);
static void AnDefaults(void) {
    if (an.zoom) return;
    an.anim = an.state = an.want_select = -1;
    an.cached_anim = -2;
    an.revision = 0xFFFFFFFFu;
    an.dir = 0;
    an.dir_view = 4;
    an.zoom = 100;
    an.sheet_clip = an.sheet_clip_anim = -1;
    an.speed = 2;
    an.drag_from = an.layer = an.over_layer = -1;
}
static void AnSetStatus(const char* text) {
    MagUTF8Copy(an.status, sizeof(an.status), text ? EdExplained(text) : ""); // motorun Ingilizce iletisi Turkcesiyle
}
static bool AnBuffer(GameOffscreenBuffer* b, int w, int h) {
    if (w < 4 || h < 4) return false;
    if (b->memory && b->width == w && b->height == h) return true;
    void* m = realloc(b->memory, (size_t)w * (size_t)h * 4);
    if (!m) return false;
    *b = (GameOffscreenBuffer){m, w, h, w * 4};
    return true;
}
// Cizim hedefi (senarist tuvali de kullanir).
static void AnTarget(GameOffscreenBuffer* b) {
    mag_buffer = b;
    MagImageTarget(b);
    mag_image_key = 0;
}
static void AnPresent(const GameOffscreenBuffer* b, ShRect r) {
    GameOffscreenBuffer* target = shu.target;
    for (int j = 0; j < b->height; ++j) {
        int y = (int)r.y + j;
        if (y < 0 || y >= target->height) continue;
        u32* row = (u32*)((unsigned char*)target->memory + (size_t)y * (size_t)target->pitch);
        const u32* from = (const u32*)b->memory + (size_t)j * (size_t)b->width;
        for (int i = 0; i < b->width; ++i) {
            int x = (int)r.x + i;
            if (x >= 0 && x < target->width) row[x] = from[i];
        }
    }
}
static bool AnIsCharacter(int asset) {
    return asset >= 0 && asset < ed.project.count && ed.project.entries[asset].type == MAG_CONTENT_ANIMATION;
}
// Efekt sayfasi okunamiyor ya da kayitlardan kucuk (gorsel sonradan degismis): efektler cizilmez, durum satiri soyler.
static bool an_fx_broken;
static void AnRefresh(void) {
    if (an.revision == ed_revision && an.cached_anim == an.anim) return;
    an.revision = ed_revision;
    an.cached_anim = an.anim;
    static char anim_text[EX_BYTES];
    an.set_ok = AnIsCharacter(an.anim) && MagReadDataText(ed.project.entries[an.anim].file, anim_text, sizeof(anim_text)) &&
                MagParseAnim(anim_text, &an.set, an.sheet_image);
    an_fx_broken = false;
    if (an.set_ok && an.set.fx_sheet[0]) {
        const MagImage* fx = MagImageAt(MagLoadImage(an.set.fx_sheet));
        an_fx_broken = !fx || !MagCheckAnimFx(&an.set, fx);
        if (an_fx_broken)
            AnSetStatus("Vuruş efektlerinin görseli eksik ya da boyu değişmiş: Ctrl+Z ile geri al ya da karakteri yeniden içeri al.");
        else
            MagComboMeasure(&an.set, fx); // 'auto' vuruslar
    }
}
static void AnSimpleScreen(ShRect r, int* selected); // anim_simple.c
// Buyuk onizleme: secili klibin karesi (saat an.ms), yon an.dir; zemin cizgisi ve golge.
// vurus efektleri (fx kayitlari) sahnede, oyundaki gibi govdenin arkasinda ya da onunde. an_fx_hidden: gizle.
static bool an_fx_hidden;
static void AnPreviewFx(int st, int dir, int frame, f32 left, f32 top, f32 scale, bool mirror, bool behind) {
    if (an_fx_hidden || an_fx_broken || !an.set.fx_count || !an.set.fx_sheet[0]) return;
    int image = MagLoadImage(an.set.fx_sheet);
    if (!MagImageAt(image)) return;
    for (int i = 0; i < an.set.fx_count; ++i) {
        const MagAnimFx* f = &an.set.fx[i];
        if (f->clip != st || f->direction != dir || f->frame != frame || (f->behind != 0) != behind) continue;
        f32 x = mirror ? left + (f32)(an.set.width - f->ox - f->w) * scale : left + (f32)f->ox * scale, y = top + (f32)f->oy * scale;
        mag_image_area = an.set.native; // sahne kucultuyorsa oyundaki gibi
        if (mirror)
            MagDrawImageTransformed(image, f->sx, f->sy, f->w, f->h, 0, 0, x + (f32)f->w * scale, y, 0, scale, scale, true);
        else
            MagDrawImageScaled(image, f->sx, f->sy, f->w, f->h, x, y, scale, scale);
        mag_image_area = false;
    }
}
// Vurus alani: secili klip dizideyse oyundaki yay (menzil x govde olcegi, aci) ayak noktasindan, bakilan
// yone; dunya pikseli sahneye karenin cizim olcegiyle cevrilir (native: art_scale x scale). Vurus karelerinde parlak.
// Yayin kenarini tutup surukle: bakilan yonun menzili (birakinca yazilir).
static bool an_arc_hidden, an_arc_drag;
static f32 an_arc_radius;
static bool AnComboWrite(const MagAnimCombo* k); // anim_studio.c
static const char* an_dir8_names[8] = {"Ön", "Sol", "Sağ", "Arka", "Sol-ön", "Sağ-ön", "Sol-arka", "Sağ-arka"};
static void AnPreviewArc(ShRect r, int st, int dir, int frame, f32 cx, f32 cy, f32 scale) {
    if (an_arc_hidden) return;
    const MagAnimCombo* c = NULL;
    for (int i = 0; i < an.set.combo_count; ++i)
        if (an.set.combo[i].clip == st) c = &an.set.combo[i];
    if (!c) {
        an_arc_drag = false;
        return;
    }
    static const f32 dirs[8][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}, {-0.7071f, 0.7071f}, {0.7071f, 0.7071f}, {-0.7071f, -0.7071f}, {0.7071f, -0.7071f}};
    f32 body_k, world = AnWorldScale(&body_k);
    f32 radius = MagComboReach(&an.set, c, dir, body_k) / world * scale, half = (f32)c->angle * 0.5f * 0.0174532925f;
    f32 base = atan2f(dirs[dir & 7][1], dirs[dir & 7][0]);
    f32 mx = shu.in.mx - r.x - cx, my = shu.in.my - r.y - cy, md = sqrtf(mx * mx + my * my);
    f32 off = fabsf(remainderf(atan2f(my, mx) - base, 6.2831853f));
    bool grab = ShHover(r) && fabsf(md - radius) < ShDp(12) && off <= half + 0.2f;
    if (grab && shu.in.pressed && !an_arc_drag) {
        an_arc_drag = true;
        shu.in.pressed = false; // sahnenin diger tiklari (yon, duraklat) almasin
    }
    if (an_arc_drag) {
        radius = fmaxf(4, md);
        int reach = (int)(md * world / (body_k * scale) + 0.5f);
        reach = reach < 8 ? 8 : reach > 4096 ? 4096 : reach;
        char tip[48];
        snprintf(tip, sizeof(tip), "Menzil %d px", reach); // yalniz bu yon
        Rect(cx + mx + 8, cy + my - 18, (f32)strlen(tip) * 6 + 8, 16, 0x101418);
        Text(cx + mx + 12, cy + my - 14, 0xFFE04A, tip);
        if (!shu.in.down) {
            an_arc_drag = false;
            MagAnimCombo edit = *c;
            edit.dir_reach[dir & 7] = reach;
            char done[80];
            snprintf(done, sizeof(done), "Menzil yazıldı: %s %d px.", an_dir8_names[dir & 7], reach);
            AnSetStatus(AnComboWrite(&edit) ? done : ed.error);
        }
    }
    an_arc_radius = radius;
    int first, last;
    MagComboFrames(&an.set, c, dir, &first, &last);
    bool active = frame >= first && frame <= last;
    u32 color = an_arc_drag || grab ? 0xFFF3A0 : active ? 0xFFE04A : 0x7A6A2A;
    int steps = (int)(radius * half * 2 / 3) + 8;
    for (int i = 0; i <= steps; ++i) { // yay
        f32 a = base - half + 2 * half * (f32)i / (f32)steps;
        Rect(cx + cosf(a) * radius - 1, cy + sinf(a) * radius - 1, 3, 3, color);
    }
    for (int e = 0; e < 2; ++e) // kenarlar
        for (f32 d = 0; d < radius; d += 4) {
            f32 a = base + (e ? half : -half);
            Rect(cx + cosf(a) * d - 1, cy + sinf(a) * d - 1, 2, 2, color);
        }
}
static void AnWearShow(bool* show); // anim_cues.c (28.4)
static void AnPreviewWear(ShRect r, int clip, int look, int frame, f32 left, f32 top, f32 scale, bool mirror);
static void AnPreview(ShRect r) {
    an.preview_rect = r;
    if (!AnBuffer(&an.view, (int)r.w, (int)r.h)) return;
    f32 w = r.w, h = r.h, zoom = (f32)an.zoom / 100.0f, ground = h * 0.86f + an.pan_y, cx = w * 0.5f + an.pan_x;
    GameOffscreenBuffer* old = mag_buffer;
    mag_buffer = &an.view;
    MagImageTarget(&an.view);
    Rect(0, 0, w, h, 0x12161B);
    for (f32 x = 0; x < w; x += 16) Rect(x, ground, 1, h - ground, 0x232A33);
    for (f32 y = ground; y < h; y += 16) Rect(0, y, w, 1, 0x232A33);
    Rect(0, ground, w, 1, 0x3A4552);
    if (an.set_ok && AnIsCharacter(an.anim)) {
        int st = an.state >= 0 ? an.state : MAG_ANIM_IDLE;
        if (an.sheet_clip >= 0 && an.sheet_clip_anim == an.anim && an.sheet_clip < MAG_ANIM_COUNT + an.set.custom_count) st = an.sheet_clip;
        if (st < MAG_ANIM_COUNT && !an.set.clips[st].defined) st = MAG_ANIM_IDLE;
        const MagAnimClip* clip = st < MAG_ANIM_COUNT ? &an.set.clips[st] : &an.set.customs[st - MAG_ANIM_COUNT];
        int image = MagLoadImage(an.sheet_image), fw = an.set.width, fh = an.set.height;
        int frame = MagClipFrameAt(clip, fmodf(an.ms / 1000.0f, fmaxf(0.001f, MagClipLength(clip))));
        if (frame >= clip->count) frame = clip->count - 1;
        if (frame < 0) frame = 0;
        f32 scale = fminf(w * 0.7f / (f32)fw, h * 0.72f / (f32)fh) * zoom;
        // Tek yonlu sayfa (25.5g): tek satir; istenen yan cizilenin tersiyse aynalanir (yukari/asagi: cizilen yan).
        bool one = an.set.directions == 1;
        int facing = an.set.facing ? an.set.facing : 2, look = one ? facing : an.dir; // capraz: kendi noktasi, yoksa yanin (oyundaki gibi)
        bool mirror = one && (an.dir & 3) != facing && ((an.dir & 3) == 1 || (an.dir & 3) == 2);
        const MagAnimPoint* pivot = MagAnimPointAt(&an.set, MAG_POINT_PIVOT, st, look, frame);
        f32 pivot_x = pivot ? (f32)pivot->x : (f32)fw * 0.5f;
        if (mirror) pivot_x = (f32)fw - pivot_x;
        f32 left = cx - pivot_x * scale, top = ground - (pivot ? (f32)pivot->y : (f32)fh) * scale;
        for (int k = 0; k < 4; ++k) // golge
            Rect(cx - (f32)fw * scale * 0.3f * (1 - 0.18f * (f32)k), ground - 2 + (f32)k, (f32)fw * scale * 0.6f * (1 - 0.18f * (f32)k), 1,
                 0x0A0C0F);
        int dirs = an.set.directions == 8 ? 8 : 4, row = one ? clip->row : MagClipRow(&an.set, clip, an.dir % dirs);
        int fx_dir = one ? facing : an.dir % dirs;
        AnPreviewCues(st, fx_dir, frame, left, top, scale, mirror, cx, ground, true);
        AnOnion(clip, image, row, frame, left, top, scale, mirror);
        AnPreviewFx(st, fx_dir, frame, left, top, scale, mirror, true);
        mag_image_area = an.set.native;
        bool wears[MAG_WEAR_MAX];
        AnWearShow(wears);
        const int cell_x = (clip->column + frame) * fw, cell_y = row * fh, view = an.dir % dirs;
        MagDrawWears(&an.set, st, look, view, frame, cell_x, cell_y, left, top, scale, scale, mirror, true, wears);
        if (MagImageAt(image) && mirror)
            MagDrawImageTransformed(image, (clip->column + frame) * fw, row * fh, fw, fh, 0, 0, left + (f32)fw * scale, top, 0, scale, scale, true);
        else if (MagImageAt(image))
            MagDrawImageScaled(image, (clip->column + frame) * fw, row * fh, fw, fh, left, top, scale, scale);
        MagDrawWears(&an.set, st, look, view, frame, cell_x, cell_y, left, top, scale, scale, mirror, false, wears);
        mag_image_area = false;
        AnPreviewFx(st, fx_dir, frame, left, top, scale, mirror, false);
        AnPreviewCues(st, fx_dir, frame, left, top, scale, mirror, cx, ground, false);
        if (an.edit == AN_EDIT_NONE) AnPreviewWear(r, st, look, frame, left, top, scale, mirror);
        if (an.edit == AN_EDIT_NONE) AnPreviewArc(r, st, one ? facing : an.dir % dirs, frame, cx, ground, scale);
        AnStageEdit(r, frame, left, top, scale, mirror);
        if (an.edit == AN_EDIT_NONE && EdCheckHas(an.anim, st, one ? 0 : an.dir % dirs, frame)) { // 27.8e: denetimde bulgusu olan kare
            f32 bw = (f32)fw * scale, bh = (f32)fh * scale;
            Rect(left, top, bw, 2, 0xE5534B);
            Rect(left, top + bh - 2, bw, 2, 0xE5534B);
            Rect(left, top, 2, bh, 0xE5534B);
            Rect(left + bw - 2, top, 2, bh, 0xE5534B);
        }
    }
    mag_buffer = old;
    MagImageTarget(old);
    AnPresent(&an.view, r);
}
static void AnScreen(ShRect r, int* selected) {
    static int last_selected = -2;
    AnDefaults();
    an.advanced = false;
    if (an.want_select >= 0) an.anim = an.want_select, an.want_select = -1; // yeni eklenen karakter
    else if (*selected != last_selected && AnIsCharacter(*selected)) an.anim = *selected; // listeden secildi
    if (!AnIsCharacter(an.anim))
        for (int i = 0; i < ed.project.count; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_ANIMATION) {
                an.anim = i;
                break;
            }
    if (AnIsCharacter(an.anim) && *selected != an.anim) *selected = an.anim; // canli onizleme bu karakteri oynatir
    last_selected = *selected;
    AnRefresh();
    ULONGLONG now = GetTickCount64(); // saat (testlerde donuk)
    f32 dt = an.clock && !an.frozen ? (f32)(now - an.clock) : 0;
    an.clock = now;
    if (dt > 100) dt = 100;
    an.clock_ms += dt;
    static const f32 speeds[5] = {0.25f, 0.5f, 1.0f, 1.5f, 2.0f};
    if (!an.paused) sh_live = 1;
    if (!an.paused) an.ms = fmodf(an.ms + dt * speeds[an.speed >= 0 && an.speed < 5 ? an.speed : 2], 600000.0f);
    AnSimpleScreen(r, selected);
}
// bir karakterin birden cok Aseprite dosyasi (Kate: hareket, kamci, yetenek ...) tek animasyon olur.
// Tuval yuksekligi en cok dosyanin yuksekligi olanlar alinir (foy, portre gibi baska boydakiler atlanir); genisligi farkli
// olan (kamcili klipler genis tuvalde) en genis hucrenin ortasina konur, taban ayni. Ad: dosya adlarinin ortak oneki
// ('kate_hareket', 'kate_kamci' -> kate); doluysa _2. append >= 0: o animasyonun kaynaklarina eklenir ve yeniden alinir.
static bool AnAsepritePath(const wchar_t* p) {
    const wchar_t* ext = wcsrchr(p, L'.');
    return ext && (!_wcsicmp(ext, L".aseprite") || !_wcsicmp(ext, L".ase"));
}
static bool AnAseCanvas(const wchar_t* path, int* w, int* h) {
    unsigned char head[12];
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    bool ok = fread(head, 1, sizeof(head), f) == sizeof(head) && head[4] == 0xE0 && head[5] == 0xA5;
    fclose(f);
    if (ok) *w = head[8] | head[9] << 8, *h = head[10] | head[11] << 8;
    return ok;
}
static int AnImportAsepriteMany(const wchar_t* const* paths, int n, int append) {
    static wchar_t src[4096];
    int w[16], h[16], used = 0, best = -1, best_votes = 0, skipped = 0;
    const wchar_t* keep[16];
    for (int i = 0; i < n && used < 16; ++i)
        if (AnAsepritePath(paths[i]) && AnAseCanvas(paths[i], &w[used], &h[used])) keep[used++] = paths[i];
    for (int i = 0; i < used; ++i) { // en cok dosyanin tuval yuksekligi; genislik farkli olabilir (dar tuval ortalanir)
        int votes = 0;
        for (int k = 0; k < used; ++k) votes += h[k] == h[i];
        if (votes > best_votes) best = i, best_votes = votes;
    }
    if (best < 0) return AnSetStatus("Aseprite dosyası okunamadı."), -1;
    src[0] = 0;
    if (append >= 0) { // var olan kaynaklar + yeniler
        static char base[EX_BYTES];
        static wchar_t stored[4096];
        if (!AseReadBase(ed.project.entries[append].id, stored, base, sizeof(base)) || !stored[0])
            return AnSetStatus("Bu animasyon Aseprite'tan alınmamış."), -1;
        wcscpy_s(src, 4096, stored);
    }
    char name[64] = "";
    for (int i = 0; i < used; ++i) {
        if (h[i] != h[best]) {
            ++skipped;
            continue;
        }
        if (append >= 0 && wcsstr(src, keep[i])) continue; // zaten kaynak
        if (wcslen(src) + wcslen(keep[i]) + 2 >= 4096) return AnSetStatus("Çok dosya."), -1;
        if (src[0]) wcscat_s(src, 4096, L"|");
        wcscat_s(src, 4096, keep[i]);
        char one[64];
        EdImageName(keep[i], one, sizeof(one));
        if (!name[0]) strcpy_s(name, sizeof(name), one);
        else { // ortak onek, alt cizgide biter
            size_t k = 0;
            while (name[k] && name[k] == one[k]) ++k;
            name[k] = 0;
        }
    }
    { // ortak onek kelime ortasinda bitmesin: 'kate_ka' (kamci, kacin) -> kate; 'kate_' -> kate
        char* cut = strrchr(name, '_');
        if (cut && used > 1) *cut = 0;
        size_t k = strlen(name);
        while (k && name[k - 1] == '_') name[--k] = 0;
        if (k < 2) EdImageName(keep[best], name, sizeof(name));
    }
    char note[160] = "";
    if (skipped) snprintf(note, sizeof(note), "%d dosya başka boyda, alınmadı. ", skipped);
    if (append >= 0) {
        bool ok = EdReimportAseprite(append, src);
        if (!ok) return AnSetStatus(ed.error), -1;
        char text[640];
        snprintf(text, sizeof(text), "%s%.560s", note, ase_report);
        AnSetStatus(text);
        return append;
    }
    char free_name[64];
    strcpy_s(free_name, sizeof(free_name), name);
    for (int k = 2; k < 100; ++k) { // ad doluysa _2, _3 ...
        char ref[96];
        sprintf_s(ref, sizeof(ref), "@anim.%s", free_name);
        if (EdFindAsset(ref) < 0) break;
        sprintf_s(free_name, sizeof(free_name), "%.36s_%d", name, k);
    }
    int anim = EdImportAseprite(src, free_name);
    if (anim < 0) return AnSetStatus(ed.error), -1;
    an.anim = an.want_select = anim;
    char text[640];
    snprintf(text, sizeof(text), "%s%.560s", note, ase_report);
    AnSetStatus(text);
    ShToast("Aseprite dosyaları tek karakter olarak içeri alındı.");
    return anim;
}
// Birakilan dosya: Aseprite (etiketler klip), PNG (karakter ekle karti), 3B manken (.glb).
static bool AnSimpleImport(const wchar_t* path);
static bool AnDropFile(const wchar_t* path, f32 x, f32 y) {
    (void)x, (void)y;
    const wchar_t* ext = wcsrchr(path, L'.');
    char name[64];
    EdImageName(path, name, sizeof(name));
    if (ext && (!_wcsicmp(ext, L".aseprite") || !_wcsicmp(ext, L".ase"))) {
        char base[64];
        strcpy_s(base, sizeof(base), name);
        for (int k = 2; k < 100; ++k) { // ad doluysa _2, _3 ...
            char ref[96];
            sprintf_s(ref, sizeof(ref), "@anim.%s", name);
            if (EdFindAsset(ref) < 0) break;
            sprintf_s(name, sizeof(name), "%.36s_%d", base, k);
        }
        int sheet = EdImportAseprite(path, name);
        if (sheet < 0) return AnSetStatus(ed.error), false;
        an.anim = an.want_select = sheet;
        AnSetStatus("Aseprite karakteri içeri alındı: etiketler klip oldu.");
        return true;
    }
    if (ext && !_wcsicmp(ext, L".png")) return AnSimpleImport(path);
    if (ext && !_wcsicmp(ext, L".glb")) { // 27.8: 3B manken (iskeletli glTF) -> 4 yonlu kare sayfasi
        char free_name[64];
        strcpy_s(free_name, sizeof(free_name), name);
        for (int k = 2; k < 100; ++k) { // ad doluysa _2, _3 ...
            char ref[96];
            sprintf_s(ref, sizeof(ref), "@anim.%s", free_name);
            if (EdFindAsset(ref) < 0) break;
            sprintf_s(free_name, sizeof(free_name), "%.36s_%d", name, k);
        }
        int anim = EdImportGlb(path, free_name, 48, 4);
        if (anim < 0) return AnSetStatus(ed.error), false;
        an.anim = an.want_select = anim;
        AnSetStatus(ed_mq_report);
        ShToast(ed_mq_report);
        return true;
    }
    AnSetStatus("Animatöre Aseprite (.aseprite), PNG ya da 3B manken (.glb) bırakılır.");
    return false;
}
