// Animatorde kareye ses ve efekt (Eksikler 5; model editor_anim_cues.c): secili karenin paneli (AnCuePanel), zaman seridinde
// isaretler ve karenin sag tik menusu, Dovus bolumunde vurus izi (AnHitPanel) ve uzayan silah (AnStretchPanel), sahnede efektin
// ve uzayan silahin oyundaki gorunusu (AnPreviewCues, AnPreviewStretch: cizim spots.c ile ortak).
static bool an_cue_mute = true; // oynatirken kare sesleri duyulur mu (varsayilan: yalniz Dinle)
static const char* an_cue_places[3] = {"Ayağında", "Gövdesinde", "Elinde"};

// Efekt animasyonlari (sahne icin): motorun onbellegine dokunmadan, en son alti.
static const MagAnimSet* AnEffectSet(const char* ref, int* image) {
    static struct {
        char ref[72];
        int image;
        unsigned stamp, revision;
        bool ok;
        MagAnimSet set;
    } kept[6];
    static unsigned stamp;
    static char text[EX_BYTES];
    int at = 0;
    for (int i = 0; i < 6; ++i) {
        if (kept[i].stamp && kept[i].revision == ed_revision && !strcmp(kept[i].ref, ref)) {
            kept[i].stamp = ++stamp;
            *image = kept[i].image;
            return kept[i].ok ? &kept[i].set : NULL;
        }
        if (kept[i].stamp < kept[at].stamp) at = i;
    }
    int asset = EdFindAsset(ref);
    char sheet[256];
    strcpy_s(kept[at].ref, sizeof(kept[at].ref), ref);
    kept[at].revision = ed_revision, kept[at].stamp = ++stamp;
    kept[at].ok = AnIsCharacter(asset) && MagReadDataText(ed.project.entries[asset].file, text, sizeof(text)) &&
                  MagParseAnim(text, &kept[at].set, sheet);
    kept[at].image = kept[at].ok ? MagLoadImage(sheet) : -1;
    if (!MagImageAt(kept[at].image)) kept[at].ok = false;
    *image = kept[at].image;
    return kept[at].ok ? &kept[at].set : NULL;
}
// --- Alanlar ---------------------------------------------------------------------------------------------------------
// "(yok)" + turun icerikleri. Donus: secildiyse true, ref dolar.
static bool AnAssetPick(uint64_t id, ShRect r, const char* label, int type, char* ref, size_t cap) {
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    int n = LiContent(type, true, items, refs, SH_POPUP_ITEMS), picked = -1;
    if (!ShFieldChoice(id, r, label, ref[0] ? ref : "(yok)", items, n, &picked) || picked < 0 || picked >= n) return false;
    const char* value = LiPicked(items, picked);
    if (!strcmp(value, ref)) return false;
    strcpy_s(ref, cap, value);
    return true;
}
static void AnListen(const char* ref) {
    strcpy_s(an.want_sound, sizeof(an.want_sound), ref);
}
// Ses satiri: secici + dinle dugmesi.
static bool AnSoundRow(const char* key, int index, ShRect r, char* ref, size_t cap) {
    f32 b = ref[0] ? r.h + ShDp(4) : 0;
    bool changed = AnAssetPick(ShId(key, index * 4), (ShRect){r.x, r.y, r.w - b, r.h}, "Ses", MAG_CONTENT_SOUND, ref, cap);
    if (b > 0) {
        ShRect play = {r.x + r.w - r.h, r.y, r.h, r.h};
        ShFieldSeen(ShId(key, index * 4 + 1), play);
        if (ShIconButton(ShId(key, index * 4 + 1), play, SH_ICON_PLAY, false)) AnListen(ref);
    }
    return changed;
}
// Secili karenin ses ve efektleri.
static void AnCuePanel(ShRect right, f32* yp, int clip, int frame) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    MagAnimCue list[ED_CUES + 1];
    memset(list, 0, sizeof(list));
    int n = EdAnimCuesAt(&an.set, clip, frame, list, ED_CUES), rows = n < 1 ? 1 : n + (an.cue_more && n < ED_CUES);
    bool changed = false;
    for (int i = 0; i < rows; ++i) {
        MagAnimCue* c = &list[i];
        ShRect r = {right.x, y, right.w, rh};
        if (AnHomeShow(y, rh)) changed |= AnSoundRow("an.csound", i, r, c->sound, sizeof(c->sound));
        y += rh + ShDp(4), r.y = y;
        if (AnHomeShow(y, rh)) changed |= AnAssetPick(ShId("an.ceffect", i), r, "Efekt", MAG_CONTENT_ANIMATION, c->effect, sizeof(c->effect));
        y += rh + ShDp(4), r.y = y;
        if (!c->effect[0]) continue;
        int picked = -1;
        if (AnHomeShow(y, rh) && ShFieldChoice(ShId("an.cplace", i), r, "Efektin yeri", an_cue_places[c->at], an_cue_places, 3, &picked) &&
            picked >= 0 && picked != c->at)
            c->at = picked, changed = true;
        y += rh + ShDp(4), r.y = y;
        bool turn = c->turn != 0;
        if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.cturn", i), r, "Bakılan yöne dönsün", &turn)) c->turn = turn, changed = true;
        y += rh + ShDp(4);
    }
    if (n && n < ED_CUES && !an.cue_more) {
        ShRect r = {right.x, y, right.w, rh};
        if (AnHomeShow(y, rh)) ShFieldSeen(ShId("an.cmore", 0), r);
        if (AnHomeShow(y, rh) && LoRowButton(ShId("an.cmore", 0), r, "+ Bu kareye bir tane daha", false)) an.cue_more = true;
        y += rh + ShDp(4);
    }
    if (changed) {
        bool ok = EdAnimCuesWrite(an.anim, &an.set, clip, frame, list, rows);
        AnSetStatus(ok ? "Kareye bağlandı: bu kare görününce oynar (oyunda da)." : ed.error);
        an.cue_more = false;
        AnRefresh();
        AnSeekFrame(EdCheckClip(&an.set, clip), frame);
    }
    bool hear = !an_cue_mute;
    if (an.set.cue_count) {
        if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.chear", 0), (ShRect){right.x, y, right.w, rh}, "Oynatırken sesleri duy", &hear)) an_cue_mute = !hear;
        y += rh + ShDp(4);
    }
    if (AnHomeShow(y, ShDp(34)))
        ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(34)}, 11, t->dim,
                   "Kamçının ıslığı, atılma tozu, kapı gıcırtısı: kare görününce bir kez. Zaman şeridinde sağ tık da bağlar.", 2);
    *yp = y + ShDp(38);
}
// Vurus tutunca dusmanin ustunde (karakterin butun vuruslari).
static void AnHitPanel(ShRect right, f32* yp) {
    f32 y = *yp, rh = ShDp(26);
    MagAnimCue hit = an.set.hit;
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Vuruş tutunca");
    y += ShDp(26);
    bool changed = AnHomeShow(y, rh) && AnSoundRow("an.hsound", 0, (ShRect){right.x, y, right.w, rh}, hit.sound, sizeof(hit.sound));
    y += rh + ShDp(4);
    if (AnHomeShow(y, rh))
        changed |= AnAssetPick(ShId("an.heffect", 0), (ShRect){right.x, y, right.w, rh}, "Efekt (düşmanda)", MAG_CONTENT_ANIMATION, hit.effect, sizeof(hit.effect));
    y += rh + ShDp(4);
    if (hit.effect[0]) {
        bool turn = hit.turn != 0;
        if (AnHomeShow(y, rh) && ShFieldToggle(ShId("an.hturn", 0), (ShRect){right.x, y, right.w, rh}, "Vuruş yönüne dönsün", &turn)) hit.turn = turn, changed = true;
        y += rh + ShDp(4);
    }
    if (changed) {
        AnSetStatus(EdAnimHitWrite(an.anim, &hit) ? "Vuruş izi yazıldı: her isabette düşmanın üstünde." : ed.error);
        AnRefresh();
    }
    *yp = y;
}
// Uzayan silah: secili klip oynarken el noktasindan nisan yonunde parca parca uzar (kamci).
static void AnStretchPanel(ShRect right, f32* yp) {
    const ShTheme* t = &shu.theme;
    f32 y = *yp, rh = ShDp(26);
    int c = AnStudioClip(), frames = EdCheckClip(&an.set, c)->count;
    const MagAnimStretch* now = EdAnimStretchAt(&an.set, c);
    MagAnimStretch s = now ? *now : (MagAnimStretch){.clip = c, .to = -1, .out = 120, .back = 120, .image = -1, .tip_image = -1};
    if (AnHomeShow(y, ShDp(22))) ShFieldHeader((ShRect){right.x, y, right.w, ShDp(22)}, "Uzayan silah (bu klip)");
    y += ShDp(26);
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    bool changed = false;
    for (int k = 0; k < (now ? 2 : 1); ++k) { // parca ve uc gorseli: kucuk resimli liste
        char* ref = k ? s.tip : s.part;
        int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, SH_POPUP_ITEMS), picked = -1;
        if (AnHomeShow(y, rh) &&
            ShFieldImage(ShId("an.simage", k), (ShRect){right.x, y, right.w, rh}, k ? "Uç görseli" : "Parça görseli", ref[0] ? ref : "(yok)", items, n, &picked) &&
            picked >= 0) {
            strcpy_s(ref, sizeof(s.part), LiPicked(items, picked));
            changed = true;
        }
        y += rh + ShDp(4);
    }
    if (now) {
        int last = s.to < 0 ? frames : s.to + 1, first = s.from + 1;
        struct {
            const char* name;
            int *value, low, high, step;
        } fields[5] = {{"Boy (px, 0 = vuruş menzili)", &s.reach, 0, 4096, 8}, {"İlk kare", &first, 1, frames, 1}, {"Son kare", &last, 1, frames, 1},
                       {"Uzama (ms)", &s.out, 0, 10000, 10},                  {"Geri dönüş (ms)", &s.back, 0, 10000, 10}};
        for (int i = 0; i < 5; ++i) {
            if (AnHomeShow(y, rh))
                changed |= ShFieldNumber(ShId("an.sfield", i * 4), (ShRect){right.x, y, right.w, rh}, fields[i].name, fields[i].value, fields[i].low, fields[i].high, fields[i].step);
            y += rh + ShDp(4);
        }
        s.from = first - 1;
        if (last < first) last = first;
        s.to = last >= frames ? -1 : last - 1;
    }
    if (changed) {
        bool ok = EdAnimStretchWrite(an.anim, &an.set, c, &s);
        AnSetStatus(!ok ? ed.error : s.part[0] ? "Uzayan silah yazıldı: klip oynarken elden nişan yönüne uzar." : "Uzayan silah kaldırıldı.");
        AnRefresh();
    }
    if (AnHomeShow(y, ShDp(34)))
        ShTextWrap(SH_FONT_BODY, (ShRect){right.x, y, right.w, ShDp(34)}, 11, t->dim,
                   "Sağa bakan küçük bir parça çiz (halat, zincir, ışık); motor yan yana dizer. Betikte Stretch(PLAYER, x, y, ms).", 2);
    *yp = y + ShDp(40);
}
// --- Takili parcalar (28.4): giysi, elde tutulan esya, yara, igne izi. Govdenin sayfasi degismez; motor resmi ustune cizer. ---
static bool an_wear_off[MAG_WEAR_MAX]; // sahnede gizlenen (goz); oyunu etkilemez
static int an_wear_sel = -1, an_wear_anim = -1; // acik parca (sahnede surukenir)
static struct {
    bool on;
    int x, y; // basinca parcanin yeri
    f32 mx, my;
} an_wear_drag;
static void AnWearShow(bool* show) { // sahnede cizilecekler: kosula bakilmaz, gozu kapali olanlar haric
    for (int i = 0; i < MAG_WEAR_MAX; ++i) show[i] = !an_wear_off[i];
}
static const char* an_wear_places[4] = {"Yere bastığı nokta", "Elinde", "Ayağında", "Karenin ortasında"};
static const char* an_wear_dirs[9] = {"Bütün yönler", "Aşağı", "Sol", "Sağ", "Yukarı", "Sol aşağı", "Sağ aşağı", "Sol yukarı", "Sağ yukarı"};
static void AnWearSave(const MagAnimWear* list, int n, const char* done) {
    AnSetStatus(EdAnimWearWrite(an.anim, list, n) ? done : ed.error);
    AnRefresh();
}
// Sahnede secili parca: cerceve; basip surukle = yeri (tam piksel, birakinca yazilir).
static void AnPreviewWear(ShRect r, int clip, int look, int frame, f32 left, f32 top, f32 scale, bool mirror) {
    if (an_wear_anim != an.anim) an_wear_anim = an.anim, an_wear_sel = -1, an_wear_drag.on = false, memset(an_wear_off, 0, sizeof(an_wear_off));
    if (an_wear_sel >= an.set.wear_count) an_wear_sel = -1;
    if (an_wear_sel < 0) {
        an_wear_drag.on = false;
        return;
    }
    MagAnimWear* k = &an.set.wear[an_wear_sel];
    f32 x, y, w, h;
    if (k->sheet) return; // kare sayfasi zaten yerinde cizili: cerceve butun kare olurdu
    if (!MagWearRect(&an.set, k, clip, look, frame, mirror, &x, &y, &w, &h)) return;
    ShRect box = {r.x + left + x * scale, r.y + top + y * scale, w * scale, h * scale};
    const bool over = ShHover(r) && shu.in.mx >= box.x && shu.in.mx < box.x + box.w && shu.in.my >= box.y && shu.in.my < box.y + box.h;
    if (over && shu.in.pressed && !an_wear_drag.on) {
        an_wear_drag.on = true, an_wear_drag.x = k->x, an_wear_drag.y = k->y, an_wear_drag.mx = shu.in.mx, an_wear_drag.my = shu.in.my;
        shu.in.pressed = false;
    }
    if (an_wear_drag.on) {
        int dx = (int)floorf((shu.in.mx - an_wear_drag.mx) / scale + 0.5f), dy = (int)floorf((shu.in.my - an_wear_drag.my) / scale + 0.5f);
        k->x = an_wear_drag.x + (mirror ? -dx : dx), k->y = an_wear_drag.y + dy;
        if (!shu.in.down) {
            an_wear_drag.on = false;
            if (dx || dy) {
                static MagAnimWear list[MAG_WEAR_MAX];
                memcpy(list, an.set.wear, sizeof(list));
                AnWearSave(list, an.set.wear_count, "Parçanın yeri yazıldı.");
            }
        }
    }
    const u32 color = an_wear_drag.on || over ? 0xFFF3A0 : 0xE5C07B;
    const f32 bx = box.x - r.x, by = box.y - r.y;
    Rect(bx, by, box.w, 1, color), Rect(bx, by + box.h, box.w, 1, color), Rect(bx, by, 1, box.h, color), Rect(bx + box.w, by, 1, box.h, color);
}
static void AnWearPanel(ShRect right, f32* yp) {
    AnRows L = AnRowsAt(right, *yp);
    static MagAnimWear list[MAG_WEAR_MAX + 1];
    int n = an.set.wear_count;
    memcpy(list, an.set.wear, sizeof(MagAnimWear) * (size_t)n);
    AnHead(&L, "Takılı parçalar (giysi, eşya, yara)");
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    for (int i = 0; i < n; ++i) {
        MagAnimWear* k = &list[i];
        const bool open = an_wear_sel == i && an_wear_anim == an.anim;
        ShRect r = AnNext(&L);
        if (AnShown(&L, r)) {
            char head[128], when[64] = "";
            if (k->when[0]) strcpy_s(when, sizeof(when), " · koşullu");
            char name_text[80];
            ShFriendlyName(k->picture + 1, name_text, sizeof(name_text));
            snprintf(head, sizeof(head), "%s%s", name_text, when);
            ShRect eye = {r.x + r.w - r.h, r.y, r.h, r.h}, name = {r.x, r.y, r.w - r.h - ShDp(4), r.h};
            ShFieldSeen(ShId("an.wear", i), name);
            if (LoRowButton(ShId("an.wear", i), name, head, open)) an_wear_sel = open ? -1 : i, an_wear_anim = an.anim;
            ShFieldSeen(ShId("an.weareye", i), eye);
            if (ShButtonIcon(ShId("an.weareye", i), eye, SHI_EYE, "", SH_BUTTON_QUIET, !an_wear_off[i])) an_wear_off[i] = !an_wear_off[i];
            ShHint(eye, "Sahnede göster / gizle (oyunu etkilemez)");
        }
        if (!open) continue;
        bool changed = false;
        int m = LiContent(MAG_CONTENT_IMAGE, false, items, refs, SH_POPUP_ITEMS), picked = -1;
        r = AnNext(&L);
        if (AnShown(&L, r) && ShFieldImage(ShId("an.wearimage", i), r, "Görseli", k->picture, items, m, &picked) && picked >= 0)
            strcpy_s(k->picture, sizeof(k->picture), LiPicked(items, picked)), k->image = -1, changed = true;
        const MagImage *im = MagImageAt(MagLoadImage(k->picture)), *sheet = MagImageAt(MagLoadImage(an.sheet_image));
        const bool fits = im && sheet && im->width == sheet->width && im->height == sheet->height;
        if (fits != k->sheet && changed) k->sheet = fits; // yeni gorsel: kare sayfasi mi, tek resim mi
        if (k->sheet) AnInfo(&L, fits ? "Kare kare çizilmiş: her kareye kendi hücresi." : "Sayfası ana sayfayla aynı boyda değil: çizilmiyor.");
        if (fits || k->sheet) changed |= AnTog(&L, "an.wearsheet", i, "Kare kare sayfa", &k->sheet);
        if (!k->sheet) {
            picked = -1;
            if (AnPick(&L, "an.wearat", i, "Yeri", an_wear_places[k->at], an_wear_places, 4, &picked) && picked >= 0 && picked != k->at) k->at = picked, changed = true;
            if (k->at == MAG_POINT_HAND) AnHint(&L, "El noktası olmayan karede çizilmez. Noktayı \"Noktalar\" düzenlemesinden koy.");
        }
        changed |= AnNum(&L, "an.wearx", i, "Sağa kaydır (px)", &k->x, -4096, 4096, 1);
        changed |= AnNum(&L, "an.weary", i, "Aşağı kaydır (px)", &k->y, -4096, 4096, 1);
        if (!k->sheet) AnHint(&L, "Sahnede sarı çerçevenin içinden sürükleyerek de taşınır.");
        picked = -1;
        if (AnPick(&L, "an.weardir", i, "Hangi yönde", an_wear_dirs[k->dir + 1], an_wear_dirs, an.set.directions == 8 ? 9 : an.set.directions == 1 ? 1 : 5, &picked) &&
            picked >= 0 && picked - 1 != k->dir)
            k->dir = picked - 1, changed = true;
        changed |= AnTog(&L, "an.wearback", i, "Gövdenin arkasında", &k->behind);
        changed |= AnCond(&L, "an.wearwhen", i, "Ne zaman takılı", k->when, sizeof(k->when));
        if (AnBtn(&L, "an.weardel", i, "Parçayı kaldır", false)) {
            memmove(&list[i], &list[i + 1], (size_t)(n - i - 1) * sizeof(list[0]));
            an_wear_sel = -1;
            AnWearSave(list, n - 1, "Parça kaldırıldı.");
            break;
        }
        if (changed) {
            AnWearSave(list, n, "Parça yazıldı.");
            break;
        }
    }
    if (an.set.wear_count < MAG_WEAR_MAX) {
        int m = LiContent(MAG_CONTENT_IMAGE, false, items, refs, SH_POPUP_ITEMS), picked = -1;
        ShRect r = AnNext(&L);
        if (AnShown(&L, r) && ShFieldImage(ShId("an.wearadd", 0), r, "+ Parça ekle", m ? "(görsel seç)" : "(projede görsel yok)", items, m, &picked) && picked >= 0) {
            MagAnimWear* k = &list[an.set.wear_count];
            *k = (MagAnimWear){.image = -1, .at = MAG_WEAR_CENTER, .dir = -1};
            strcpy_s(k->picture, sizeof(k->picture), LiPicked(items, picked));
            const MagImage *im = MagImageAt(MagLoadImage(k->picture)), *sheet = MagImageAt(MagLoadImage(an.sheet_image));
            k->sheet = im && sheet && im->width == sheet->width && im->height == sheet->height;
            if (!k->sheet && MagAnimPointAt(&an.set, MAG_POINT_HAND, MAG_ANIM_IDLE, an.dir, 0)) k->at = MAG_POINT_HAND;
            an_wear_sel = an.set.wear_count, an_wear_anim = an.anim;
            AnWearSave(list, an.set.wear_count + 1, "Parça eklendi: sahnede sürükle, ne zaman takılı olacağını seç.");
        }
    }

    AnWrap(&L, shu.theme.dim, "Karakterin çizimine dokunmadan üstüne biner; koşulu tutunca oyunda kendiliğinden görünür. Aseprite'ta adı + ile başlayan katman kare kare parça olur.");
    *yp = L.y - AnHomeScroll + ShDp(6);
}
// --- Zaman seridi ----------------------------------------------------------------------------------------------------
// Karenin sag ustunde: ses (sari) ve efekt (mor) isareti.
static void AnCueMarks(ShRect cell, int clip, int frame) {
    MagAnimCue list[ED_CUES];
    int n = EdAnimCuesAt(&an.set, clip, frame, list, ED_CUES);
    bool sound = false, effect = false;
    for (int i = 0; i < n; ++i) sound |= list[i].sound[0] != 0, effect |= list[i].effect[0] != 0;
    f32 s = ShDp(12), x = cell.x + cell.w - ShDp(16);
    if (AnFootAt(clip, frame) >= 0) x -= ShDp(12);
    if (effect) ShIcon((ShRect){x, cell.y + ShDp(2), s, s}, SHI_STAR, 10, 0xC678DD), x -= ShDp(13);
    if (sound) ShIcon((ShRect){x, cell.y + ShDp(2), s, s}, SHI_VOLUME, 10, 0xE5C07B);
}
enum { AN_F_PLAY, AN_F_SEP0, AN_F_EDIT, AN_F_SEP = AN_F_EDIT + AN_FM_COUNT, AN_F_SOUND, AN_F_EFFECT, AN_F_CLEAR, AN_F_SEP2, AN_F_LEFT, AN_F_RIGHT, AN_F_NOFOOT, AN_F_SEP3, AN_F_HIT, AN_F_COUNT };
static void AnFrameMenu(int clip, int frame, f32 x, f32 y) {
    static const char* items[AN_F_COUNT];
    MagAnimCue list[ED_CUES];
    bool any = EdAnimCuesAt(&an.set, clip, frame, list, ED_CUES) > 0, combo = false;
    for (int i = 0; i < an.set.combo_count; ++i) combo |= an.set.combo[i].clip == clip;
    int foot = AnFootAt(clip, frame);
    items[AN_F_PLAY] = "Buradan oynat\tBoşluk";
    items[AN_F_SEP0] = items[AN_F_SEP] = items[AN_F_SEP2] = items[AN_F_SEP3] = "-";
    AnFrameMenuItems(items + AN_F_EDIT, frame); // cogalt, bos, kopyala ... (anim_frames.c)
    items[AN_F_SOUND] = "Bu karede ses ▸";
    items[AN_F_EFFECT] = "Bu karede efekt ▸";
    items[AN_F_CLEAR] = any ? "Ses ve efektini kaldır" : "!Ses ve efektini kaldır";
    items[AN_F_LEFT] = foot == 0 ? "!Ayak sesi: sol (var)" : "Ayak sesi: sol";
    items[AN_F_RIGHT] = foot == 1 ? "!Ayak sesi: sağ (var)" : "Ayak sesi: sağ";
    items[AN_F_NOFOOT] = foot >= 0 ? "Ayak sesini kaldır" : "!Ayak sesini kaldır";
    items[AN_F_HIT] = combo ? "Vuruş karesi yap" : "!Vuruş karesi yap (klip dizide değil)";
    an.menu_clip = clip, an.menu_frame = frame, an.menu_x = x, an.menu_y = y;
    ShFieldMenuOpen(ShId("an.fmenu", 0), x, y, items, AN_F_COUNT);
}
static bool AnFootWrite(int clip, int frame, int foot) { // foot -1: kaldir
    char key[48], line[56];
    snprintf(key, sizeof(key), "event %s %d", EdAnimClipWord(&an.set, clip), frame);
    snprintf(line, sizeof(line), "%s %d", key, foot);
    return EdAnimRecord(an.anim, key, foot >= 0 ? line : NULL);
}
static void AnFrameMenuPicked(void) {
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    int picked = -1, clip = an.menu_clip, frame = an.menu_frame;
    if (ShFieldMenuPicked(ShId("an.fmenu", 0), &picked) && picked >= 0) {
        MagAnimCue none = {0};
        if (picked >= AN_F_EDIT && picked < AN_F_SEP) {
            AnFrameMenuDo(picked - AN_F_EDIT); // secimi ve kareyi kendisi ayarlar
            return;
        }
        if (picked == AN_F_PLAY) an.paused = false;
        else if (picked == AN_F_SOUND || picked == AN_F_EFFECT) { // alt menu: projenin sesleri ya da animasyonlari
            int n = LiContent(picked == AN_F_SOUND ? MAG_CONTENT_SOUND : MAG_CONTENT_ANIMATION, false, items, refs, SH_POPUP_ITEMS);
            an.menu_kind = picked;
            if (n) ShFieldMenuOpen(ShId("an.fpick", 0), an.menu_x, an.menu_y, items, n);
            else AnSetStatus(picked == AN_F_SOUND ? "Projede ses yok: Ses rolünden ekle." : "Projede animasyon yok: Animasyon ekle…");
        } else if (picked == AN_F_CLEAR)
            AnSetStatus(EdAnimCuesWrite(an.anim, &an.set, clip, frame, &none, 1) ? "Karenin ses ve efekti kaldırıldı." : ed.error);
        else if (picked >= AN_F_LEFT && picked <= AN_F_NOFOOT)
            AnSetStatus(AnFootWrite(clip, frame, picked == AN_F_NOFOOT ? -1 : picked - AN_F_LEFT) ? "Ayak sesi yazıldı (zemine göre çalar)." : ed.error);
        else if (picked == AN_F_HIT)
            for (int i = 0; i < an.set.combo_count; ++i)
                if (an.set.combo[i].clip == clip) {
                    MagAnimCombo k = an.set.combo[i];
                    k.hit = frame, k.given |= MAG_COMBO_HIT;
                    AnSetStatus(AnComboWrite(&k) ? "Vuruş karesi yazıldı (bütün yönler)." : ed.error);
                    break;
                }
        AnRefresh();
        AnSeekFrame(EdCheckClip(&an.set, clip), frame);
    }
    picked = -1;
    if (ShFieldMenuPicked(ShId("an.fpick", 0), &picked) && picked >= 0) {
        int n = LiContent(an.menu_kind == AN_F_SOUND ? MAG_CONTENT_SOUND : MAG_CONTENT_ANIMATION, false, items, refs, SH_POPUP_ITEMS);
        MagAnimCue list[ED_CUES + 1];
        memset(list, 0, sizeof(list));
        int count = EdAnimCuesAt(&an.set, clip, frame, list, ED_CUES), at = 0; // yeri bos olan ilk kayda, yoksa yenisine
        while (at < count && (an.menu_kind == AN_F_SOUND ? list[at].sound[0] : list[at].effect[0])) ++at;
        if (picked < n && at < ED_CUES) {
            MagAnimCue* c = &list[at];
            strcpy_s(an.menu_kind == AN_F_SOUND ? c->sound : c->effect, sizeof(c->sound), items[picked]);
            bool ok = EdAnimCuesWrite(an.anim, &an.set, clip, frame, list, at < count ? count : at + 1);
            AnSetStatus(ok ? "Kareye bağlandı: ayrıntısı sağda, Kare bölümünde." : ed.error);
            AnRefresh();
            AnSeekFrame(EdCheckClip(&an.set, clip), frame);
        }
    }
}
// Oynatirken kare sesleri: yeni kareye gecince.
static void AnCueSounds(void) {
    static int last_clip = -1, last_frame = -1, last_anim = -1;
    int c = AnStudioClip(), f = AnFrameOf(EdCheckClip(&an.set, c));
    bool fresh = c != last_clip || f != last_frame || an.anim != last_anim;
    last_clip = c, last_frame = f, last_anim = an.anim;
    if (!fresh || an_cue_mute || an.paused || an.frozen) return;
    MagAnimCue list[ED_CUES];
    int n = EdAnimCuesAt(&an.set, c, f, list, ED_CUES);
    for (int i = 0; i < n; ++i)
        if (list[i].sound[0]) {
            AnListen(list[i].sound);
            break;
        }
}
// --- Sahne -----------------------------------------------------------------------------------------------------------
// Sahnedeki olcek: karenin 1 pikseli oyunda kac dunya pikseli (oyundaki cizimle ayni hesap), oyuncunun govde boyu.
static f32 AnWorldScale(f32* body) {
    char text[24] = "";
    f32 k = EdSettingValue("player_scale", text, sizeof(text)) && text[0] ? (f32)atof(text) : 1.0f, sx = 1, sy = 1;
    if (body) *body = k;
    MagPoseScale(&an.set, 30 * k, 40 * k, &sx, &sy);
    return sx > 0 ? sx : 1.0f;
}
// left/top: karenin sol ustu, scale: karenin sahne buyutmesi, dir: 8 yonlu bakis, look: noktalarin yonu.
static void AnPreviewHand(int st, int dir, int frame, f32 left, f32 top, f32 scale, bool mirror, f32 cx, f32 middle, f32* x, f32* y) {
    const MagAnimPoint* hand = MagAnimPointAt(&an.set, MAG_POINT_HAND, st, dir, frame);
    *x = cx, *y = middle;
    if (hand) *x = left + (mirror ? (f32)an.set.width - (f32)hand->x : (f32)hand->x) * scale, *y = top + (f32)hand->y * scale;
}
static void AnPreviewEffect(const char* ref, f32 age, f32 angle, f32 x, f32 y, f32 scale, f32 world) {
    int image = -1;
    const MagAnimSet* set = age >= 0 ? AnEffectSet(ref, &image) : NULL;
    if (!set || age >= MagClipLength(&set->clips[MAG_ANIM_IDLE])) return;
    f32 k = (f32)mag_pixel_scale * (set->scale ? (f32)set->scale / 100.0f : 1.0f) * scale / world;
    MagDrawSpotFrame(set, image, age, angle, x, y, k, k < 0.999f);
}
static f32 AnFrameStart(const MagAnimClip* clip, int frame) {
    f32 at = 0;
    for (int f = 0; f < frame && f < clip->count; ++f) at += MagClipFrameTime(clip, f);
    return at;
}
static void AnPreviewCues(int st, int dir, int frame, f32 left, f32 top, f32 scale, bool mirror, f32 cx, f32 ground, bool behind) {
    if (an_fx_hidden || (!an.set.cue_count && !an.set.hit.effect[0] && !an.set.stretch_count)) return;
    const MagAnimClip* clip = EdCheckClip(&an.set, st);
    f32 body, world = AnWorldScale(&body), length = MagClipLength(clip), t = fmodf(an.ms / 1000.0f, fmaxf(0.001f, length));
    f32 middle = ground - 20 * body / world * scale, view = MagViewAngle(dir), hx, hy;
    AnPreviewHand(st, dir, frame, left, top, scale, mirror, cx, middle, &hx, &hy);
    for (int i = 0; i < an.set.cue_count; ++i) {
        const MagAnimCue* c = &an.set.cues[i];
        if (c->clip != st || !c->effect[0] || (c->at == MAG_CUE_FEET) != behind) continue;
        f32 age = t - AnFrameStart(clip, c->frame);
        if (age < 0 && clip->loop) age += length; // onceki turdan kalan
        bool hand = c->at == MAG_CUE_HAND;
        AnPreviewEffect(c->effect, age, c->turn ? view : 0, hand ? hx : cx, hand ? hy : c->at == MAG_CUE_CENTER ? middle : ground, scale, world);
    }
    const MagAnimCombo* combo = NULL;
    for (int i = 0; i < an.set.combo_count; ++i)
        if (an.set.combo[i].clip == st) combo = &an.set.combo[i];
    f32 cs = cosf(view * 0.0174532925f), sn = sinf(view * 0.0174532925f), reach = combo ? MagComboReach(&an.set, combo, dir, body) : 0;
    const MagAnimStretch* s = EdAnimStretchAt(&an.set, st);
    if (s && (dir == 3 || dir == 6 || dir == 7) == behind) {
        static MagAnimStretch shown; // gorseller sahne icin yuklenir
        shown = *s;
        shown.image = MagLoadImage(s->part), shown.tip_image = s->tip[0] ? MagLoadImage(s->tip) : -1;
        f32 far_px = (s->reach > 0 ? (f32)s->reach * body : reach > 0 ? reach : 160 * body) / world * scale;
        MagDrawStretchAt(&shown, hx, hy, hx + cs * far_px, hy + sn * far_px, MagStretchClipAmount(clip, s, t), scale, scale < 0.999f);
    }
    if (combo && an.set.hit.effect[0] && !behind) { // vurus izi: menzilin icinde duran bir dusmanda
        int first, last;
        MagComboFrames(&an.set, combo, dir, &first, &last);
        f32 at = reach * 0.75f / world * scale;
        AnPreviewEffect(an.set.hit.effect, t - AnFrameStart(clip, first), an.set.hit.turn ? view : 0, cx + cs * at, middle + sn * at, scale, world);
    }
}
