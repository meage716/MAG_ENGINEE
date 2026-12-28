// Sinematik rolunun ozellik paneli: secili anahtar, katman, kamera, olay ya da sahnenin ayarlari.
// cinema_screen.c icinden eklenir (cv, CvDone, CvSelect oradan).
// Cok satirli yazi; odak giderken yazilir. Donus: yazildi.
static bool CvArea(AnRows* L, const char* key, const char* target, char* value, size_t cap, int lines, const char* placeholder) {
    const f32 keep = L->h;
    L->h = ShAreaHeight(13, L->area.w, value, lines, 6);
    const ShRect r = AnNext(L);
    const uint64_t id = ShId(target, 0); // alan kaydin kendisine ait: secim degisince yazi baska kayda gitmez
    L->h = keep;
    if (!AnShown(L, r)) return false;
    ShFieldSeen(ShId(key, 0), r);
    ShAreaLeave(id, r);
    const int result = ShTextArea(id, r, value, cap, 13, SH_AREA_MULTILINE, placeholder);
    if (sha.id == id) cv.area_id = id, strcpy_s(cv.area_key, sizeof(cv.area_key), target);
    return result == SH_AREA_COMMIT;
}
static void CvStoreText(const char* target, const char* text) {
    MagCinemaDef* d = &ed_cine.def;
    char line[600];
    EdCineLine(text, line, sizeof(line));
    if (!strncmp(target, "cue:", 4))
        for (int i = 0; i < d->cue_count; ++i)
            if (d->cues[i].kind == MAG_CC_SAY && !strcmp(d->cues[i].id, target + 4) && strcmp(d->cues[i].text, line)) {
                strncpy_s(d->cues[i].text, sizeof(d->cues[i].text), line, _TRUNCATE);
                CvDone(EdCineStore(), "Alt yazı yazıldı.");
                return;
            }
    if (!strncmp(target, "layer:", 6)) {
        const int l = MagCineLayerOf(d, target + 6);
        if (l >= 0 && strcmp(d->layers[l].text, line)) {
            strncpy_s(d->layers[l].text, sizeof(d->layers[l].text), line, _TRUNCATE);
            CvDone(EdCineStore(), "Yazı değişti.");
        }
    }
}
static void CvShowText(const char* text, char* out, size_t cap) { // dosyadaki \n alanda satir
    size_t n = 0;
    for (; *text && n + 1 < cap; ++text)
        if (*text == '\\' && text[1] == 'n') out[n++] = '\n', ++text;
        else out[n++] = *text;
    out[n] = 0;
}
// "Su an" degerleri: katmanin ya da kameranin oynatma basindaki hali.
static bool CvValueRow(AnRows* L, int track, int prop, const char* key, const char* label, int low, int high, int step) {
    int v = (int)floorf(EdCineValue(track, prop, CvNow()) + 0.5f);
    if (!AnNum(L, key, 0, label, &v, low, high, step)) return false;
    if (track == MAG_CINE_CAMERA && prop < 2 && !ed_cine.def.cover) { // oda sahnesi: bu ana durak; artik birine degil bir yere bakar
        const int at = EdCineKeyAdd(track, CvNow());
        if (at < 0) return CvDone(false, "");
        ed_cine.def.keys[at].on[0] = 0, ed_cine.def.keys[at].mask |= 3;
    }
    cv.key = EdCinePut(track, prop, CvNow(), (f32)v, false);
    return CvDone(EdCineStore(), track == MAG_CINE_CAMERA && EdCineKeyCount(track, prop) > 1 ? "Kamera durağı: önceki duraktan buraya motor götürür."
                               : EdCineKeyCount(track, prop) > 1              ? "Bu andaki anahtar değişti."
                                                                              : "Değişti.");
}
static bool CvKeyPanel(AnRows* L, int track) { // secili anahtar; donus: degisti
    MagCinemaDef* d = &ed_cine.def;
    if (cv.key < 0 || cv.key >= d->key_count) {
        if (AnBtn(L, "cv.keyadd", 0, "+ Buraya anahtar koy (K)", false)) return CvAddKey(track, CvNow()), true;
        AnHint(L, "Oynatma başındaki ana, şu andaki değerlerle bir durak koyar. İki durak arasındaki hareketi motor oynatır.");
        return false;
    }
    MagCineKey* k = &d->keys[cv.key];
    AnHead(L, "Seçili anahtar");
    int t = k->t, picked = -1;
    if (AnNum(L, "cv.kt", 0, "Zaman (ms)", &t, 0, MAG_CINE_MAX_MS, 50)) {
        cv.key = EdCineKeyMove(cv.key, t);
        CvDone(cv.key >= 0, "Anahtar taşındı.");
        cv.ms = Clamp((f32)t, 0, (f32)d->length);
        return true;
    }
    if (AnPick(L, "cv.kease", 0, "Buraya geliş", ed_cine_ease_names[k->ease], ed_cine_ease_names, MAG_CE_COUNT, &picked)) {
        k->ease = picked;
        return CvDone(EdCineStore(), "Geçiş değişti."), true;
    }
    AnHint(L, "Bir önceki duraktan buraya nasıl gelinir. Sıçra: arada hareket yok, bu anda birden değişir.");
    if (AnBtn(L, "cv.kdel", 0, "Anahtarı sil", false)) return CvDelete(), true;
    return false;
}
static void CvCameraPanel(AnRows* L) {
    MagCinemaDef* d = &ed_cine.def;
    AnHead(L, "Kamera");
    if (CvKeyPanel(L, MAG_CINE_CAMERA)) return;
    AnHead(L, "Bu anda");
    if (!d->cover) {
        const int at = EdCineKeyFind(MAG_CINE_CAMERA, CvNow());
        char on[32] = "";
        if (at >= 0) strcpy_s(on, sizeof(on), d->keys[at].on);
        if (at >= 0 && CvObjectPick(L, "cv.on", "Kime bakar", on, sizeof(on), "Bir yere")) {
            MagCineKey* k = &d->keys[at];
            strcpy_s(k->on, sizeof(k->on), on);
            if (on[0]) k->mask |= 3;
            CvDone(EdCineStore(), on[0] ? "Kamera ona bakıyor." : "Kamera bir yere bakıyor.");
            return;
        }
        if (at < 0) AnInfo(L, EdCineKeyCount(MAG_CINE_CAMERA, -1) ? "İki durak arasında: değiştirirsen bu ana durak konur." : "Kamera durağı yok: oyuncuyu izler.");
        if (on[0]) {
            if (CvValueRow(L, MAG_CINE_CAMERA, MAG_CP_SCALE, "cv.zoomv", "Yakınlık %", 10, 1600, 5)) return;
            return;
        }
    }
    if (CvValueRow(L, MAG_CINE_CAMERA, MAG_CP_X, "cv.x", d->cover ? "Orta X" : "Oda X", -100000, 100000, 1)) return;
    if (CvValueRow(L, MAG_CINE_CAMERA, MAG_CP_Y, "cv.y", d->cover ? "Orta Y" : "Oda Y", -100000, 100000, 1)) return;
    if (CvValueRow(L, MAG_CINE_CAMERA, MAG_CP_SCALE, "cv.zoomv", "Yakınlık %", 10, 1600, 5)) return;
    if (d->cover && CvValueRow(L, MAG_CINE_CAMERA, MAG_CP_ALPHA, "cv.alpha", "Görünürlük %", 0, 100, 5)) return;
    AnHint(L, "Tuvali sürükle: kamera bu anda oraya bakar.");
    if (d->cover) AnHint(L, "Bütün sahnenin görünürlüğü: 0'a inerse altındaki oyun görünür.");
}
static void CvPalette(AnRows* L, MagCineLayer* l) { // katmanin paleti (28.4)
    int asset = EdFindAsset(l->ref);
    if (asset < 0) return;
    const EdFigure* f = EdFigureOf(asset);
    const int image = f->drawn ? EdPaletteOwner(f->st.image) : -1, rows = image >= 0 ? EdPaletteRows(image) : 0;
    if ((rows > 0 || l->palette > 0) && AnNum(L, "cv.palette", 0, "Palet (0: kendi)", &l->palette, 0, rows > 0 ? rows : 255, 1)) {
        (void)CvDone(EdCineStore(), "Palet değişti.");
        return;
    }
    if (image >= 0 && AnBtn(L, "cv.palettes", 0, rows ? "Paletleri düzenle…" : "Rengini değiştir (palet)…", false))
        (void)ShPaletteOpen(asset, l->palette, NULL, NULL);
}
static void CvLayerPanel(AnRows* L) {
    MagCinemaDef* d = &ed_cine.def;
    const int i = cv.layer;
    MagCineLayer* l = &d->layers[i];
    char name[32];
    strcpy_s(name, sizeof(name), l->name);
    AnHead(L, ed_cine_layer_names[l->kind]);
    if (AnTxt(L, "cv.name", 0, "Ad", name, sizeof(name))) { (void)CvDone(EdCineLayerRename(i, name), "Ad değişti."); return; }
    int picked = -1;
    if (l->kind == MAG_CL_IMAGE) {
        static const char* items[ED_NAME_LIST];
        static char refs[ED_NAME_LIST][72];
        const int n = LiContent(MAG_CONTENT_IMAGE, false, items, refs, ED_NAME_LIST);
        const ShRect r = AnNext(L);
        if (AnShown(L, r) && ShFieldImage(ShId("cv.image", 0), r, "Görsel", l->ref, items, n, &picked) && picked >= 0) {
            strcpy_s(l->ref, sizeof(l->ref), refs[picked]);
            { (void)CvDone(EdCineStore(), "Görsel değişti."); return; }
        }
        CvPalette(L, l);
    } else if (l->kind == MAG_CL_ANIM) {
        if (CvContentPick(L, "cv.anim", "Animasyon", MAG_CONTENT_ANIMATION, l->ref, sizeof(l->ref), NULL)) {
            l->clip[0] = 0;
            { (void)CvDone(EdCineStore(), "Animasyon değişti."); return; }
        }
        static const char* clips[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM];
        const char* file = MagContentPath(l->ref, MAG_CONTENT_ANIMATION);
        const int set_index = file ? MagLoadAnim(file) : -1;
        const MagAnimSet* set = set_index >= 0 ? &mag_anim_sets[set_index] : NULL;
        int n = 0;
        for (int c = 0; set && c < MAG_ANIM_COUNT + set->custom_count; ++c)
            if (MagSetHasClip(set, c)) clips[n++] = c < MAG_ANIM_COUNT ? mag_anim_names[c] : set->custom_names[c - MAG_ANIM_COUNT];
        if (AnPick(L, "cv.clip", 0, "Klip", l->clip[0] ? l->clip : "idle", clips, n, &picked)) {
            strcpy_s(l->clip, sizeof(l->clip), clips[picked]);
            { (void)CvDone(EdCineStore(), "Klip değişti."); return; }
        }
        static const char* const views[] = {"Aşağı", "Sol", "Sağ", "Yukarı", "Sol aşağı", "Sağ aşağı", "Sol yukarı", "Sağ yukarı"};
        if (AnPick(L, "cv.view", 0, "Bakış", views[l->view & 7], views, set && set->directions == 8 ? 8 : 4, &picked)) {
            l->view = picked;
            { (void)CvDone(EdCineStore(), "Bakış yönü değişti."); return; }
        }
        if (AnNum(L, "cv.speed", 0, "Hız %", &l->speed, 5, 1000, 5)) { (void)CvDone(EdCineStore(), "Hız değişti."); return; }
        bool once = l->once;
        if (AnTog(L, "cv.once", 0, "Bir kez oynat", &once)) { l->once = once, (void)CvDone(EdCineStore(), "Değişti."); return; }
        CvPalette(L, l);
    } else if (l->kind == MAG_CL_TEXT) {
        char text[256], target[48];
        CvShowText(l->text, text, sizeof(text));
        snprintf(target, sizeof(target), "layer:%s", l->name);
        if (CvArea(L, "cv.text", target, text, sizeof(text), 2, "Yazı")) { CvStoreText(target, text); return; }
        if (CvContentPick(L, "cv.font", "Yazı tipi", MAG_CONTENT_FONT, l->font, sizeof(l->font), "")) { (void)CvDone(EdCineStore(), "Yazı tipi değişti."); return; }
        if (AnNum(L, "cv.size", 0, "Boy %", &l->size, 10, 800, 10)) { (void)CvDone(EdCineStore(), "Boy değişti."); return; }
        static const char* const aligns[] = {"Sola", "Ortaya", "Sağa"};
        if (AnPick(L, "cv.align", 0, "Hizala", aligns[l->align], aligns, 3, &picked)) { l->align = picked, (void)CvDone(EdCineStore(), "Hiza değişti."); return; }
    }
    if (l->kind == MAG_CL_TEXT || l->kind == MAG_CL_COLOR) {
        const ShRect r = AnNext(L);
        if (AnShown(L, r) && ShFieldColor(ShId("cv.color", 0), r, "Renk", &l->color)) { (void)CvDone(EdCineStore(), "Renk değişti."); return; }
    }
    if (CvKeyPanel(L, i)) return;
    AnHead(L, "Bu anda");
    if (CvValueRow(L, i, MAG_CP_X, "cv.x", "X", -100000, 100000, 1)) return;
    if (CvValueRow(L, i, MAG_CP_Y, "cv.y", "Y", -100000, 100000, 1)) return;
    if (l->kind == MAG_CL_COLOR) {
        if (CvValueRow(L, i, MAG_CP_W, "cv.w", "En", 1, 100000, 10)) return;
        if (CvValueRow(L, i, MAG_CP_H, "cv.h", "Boy", 1, 100000, 10)) return;
    } else if (CvValueRow(L, i, MAG_CP_SCALE, "cv.scale", "Ölçek %", 1, 6400, 5)) return;
    if ((l->kind == MAG_CL_IMAGE || l->kind == MAG_CL_ANIM) && CvValueRow(L, i, MAG_CP_ROT, "cv.rot", "Dönme °", -3600, 3600, 5)) return;
    if (CvValueRow(L, i, MAG_CP_ALPHA, "cv.alpha", "Görünürlük %", 0, 100, 5)) return;
    AnHead(L, "Katman");
    if (AnNum(L, "cv.depth", 0, "Kamerayla %", &l->depth, 0, 400, 5)) { (void)CvDone(EdCineStore(), "Derinlik değişti."); return; }
    AnHint(L, "Kamera gezince ne kadar kayar: 100 tam, 30 uzaktaki gökyüzü gibi az, 0 hiç (yazı, perde), 150 öndeki dal gibi çok.");
    if (l->kind == MAG_CL_IMAGE) {
        static const char* const tiles[] = {"Yok", "Yatay", "Dikey", "İki yönde"};
        if (AnPick(L, "cv.tile", 0, "Döşe", tiles[l->tile & 3], tiles, 4, &picked)) { l->tile = picked, (void)CvDone(EdCineStore(), "Döşeme değişti."); return; }
        AnHint(L, "Görsel yan yana yinelenir: kayan gökyüzü, yağmur, sokak.");
    }
    int from = l->from, to = l->to;
    if (AnNum(L, "cv.from", 0, "Başlar (ms)", &from, 0, MAG_CINE_MAX_MS, 50)) { l->from = from, (void)CvDone(EdCineStore(), "Başlangıç değişti."); return; }
    if (AnNum(L, "cv.to", 0, "Biter (ms)", &to, 0, MAG_CINE_MAX_MS, 50)) { l->to = to, (void)CvDone(EdCineStore(), "Bitiş değişti."); return; }
    AnHint(L, "0: sahnenin sonuna kadar görünür.");
    if (AnBtn(L, "cv.dup", 0, "Çoğalt", false)) { CvDuplicate(); return; }
    if (AnBtn(L, "cv.del", 0, "Katmanı sil", false)) CvDelete();
}
static int CvTargets(const char** items, const char** names, int cap) { // yer imleri + son
    int n = 0;
    names[n] = "end", items[n++] = "Sahnenin sonu";
    for (int i = 0; i < ed_cine.def.cue_count && n < cap; ++i)
        if (ed_cine.def.cues[i].kind == MAG_CC_MARK) names[n] = ed_cine.def.cues[i].id, items[n++] = ed_cine.def.cues[i].id;
    return n;
}
static void CvCuePanel(AnRows* L) {
    MagCinemaDef* d = &ed_cine.def;
    const int i = cv.cue;
    MagCineCue* c = &d->cues[i];
    int t = c->t, picked = -1;
    AnHead(L, ed_cine_cue_names[c->kind]);
    if (AnNum(L, "cv.t", 0, "Zaman (ms)", &t, 0, MAG_CINE_MAX_MS, 50)) {
        cv.cue = EdCineCueMove(i, t);
        if (!CvDone(cv.cue >= 0, "İşaret taşındı.")) CvSelect(CV_SEL_SCENE, 0);
        return;
    }
    bool ch = false;
    const char* said = "Değişti.";
    const MagContentType type = EdCineCueContent(c->kind);
    switch (c->kind) {
    case MAG_CC_SOUND:
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE:
        ch = CvContentPick(L, "cv.ref", c->kind == MAG_CC_SOUND ? "Ses" : c->kind == MAG_CC_MUSIC ? "Müzik" : "Ortam", type, c->ref, sizeof(c->ref), c->kind == MAG_CC_SOUND ? NULL : "none");
        if (c->ref[0] == '@' && AnBtn(L, "cv.listen", 0, "▶ Dinle", false)) strcpy_s(cv.want_play, sizeof(cv.want_play), c->ref);
        break;
    case MAG_CC_SAY: {
        char text[512], target[48];
        ch = CvContentPick(L, "cv.ref", "Konuşan", type, c->ref, sizeof(c->ref), "-");
        CvShowText(c->text, text, sizeof(text));
        snprintf(target, sizeof(target), "cue:%s", c->id);
        if (CvArea(L, "cv.text", target, text, sizeof(text), 3, "Alt yazı")) { CvStoreText(target, text); return; }
        ch |= AnNum(L, "cv.ms", 0, "Süre (ms)", &c->ms, 0, 600000, 100);
        AnHint(L, "0: oyuncu tuşa basana kadar ekranda kalır ve sahne bekler.");
    } break;
    case MAG_CC_TALK:
        ch = CvContentPick(L, "cv.ref", "Diyalog", type, c->ref, sizeof(c->ref), NULL);
        AnInfo(L, "Konuşma bitene kadar sahne bekler.");
        break;
    case MAG_CC_SHAKE:
        ch = AnNum(L, "cv.ms", 0, "Süre (ms)", &c->ms, 1, 60000, 50);
        ch |= AnNum(L, "cv.n", 0, "Güç", &c->n, 1, 100, 5);
        break;
    case MAG_CC_EVENT: {
        static const char* items[ED_NAME_LIST];
        const int n = LiEvents(items, ED_NAME_LIST);
        if (AnPick(L, "cv.ref", 0, "Olay", c->ref, items + 1, n - 1, &picked)) strcpy_s(c->ref, sizeof(c->ref), items[picked + 1]), ch = true;
        if (AnBtn(L, "cv.code", 0, "Koda git", false)) CvDone(EdGoToEvent(c->ref), "Kod açıldı.");
    } break;
    case MAG_CC_FLAG:
    case MAG_CC_VALUE: {
        const bool flag = c->kind == MAG_CC_FLAG;
        static const char* items[MAG_GAME_VALUE_LIMIT];
        const int n = flag ? ed.project.flag_count : ed.project.value_count;
        for (int k = 0; k < n; ++k) items[k] = flag ? ed.project.flags[k] : ed.project.values[k];
        if (AnPick(L, "cv.ref", 0, flag ? "Bayrak" : "Değer", c->ref, items, n, &picked)) strcpy_s(c->ref, sizeof(c->ref), items[picked]), ch = true;
        char fresh[32] = "";
        if (AnTxt(L, "cv.newname", 0, "Yeni ad", fresh, sizeof(fresh)) && fresh[0]) {
            const MagCineCue keep = *c;
            if (!EdLvSave() || !EdAddGameName(fresh, flag)) { (void)CvDone(false, ""); return; }
            (void)EdCineOpen(ed_cine.asset);
            d->cues[i] = keep;
            strcpy_s(d->cues[i].ref, sizeof(d->cues[i].ref), fresh);
            { (void)CvDone(EdCineStore(), "Yeni ad eklendi ve seçildi."); return; }
        }
        if (flag) {
            bool on = c->n != 0;
            if (AnTog(L, "cv.flag", 0, "Açık", &on)) c->n = on, ch = true;
        } else {
            static const char* const ops[] = {"Ekle", "Bu değeri ver"};
            if (AnPick(L, "cv.op", 0, "İşlem", ops[!strcmp(c->word, "set")], ops, 2, &picked)) strcpy_s(c->word, sizeof(c->word), picked ? "set" : "add"), ch = true;
            ch |= AnNum(L, "cv.n", 0, "Miktar", &c->n, -1000000, 1000000, 1);
        }
    } break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE:
        ch = CvContentPick(L, "cv.ref", "Eşya", type, c->ref, sizeof(c->ref), NULL);
        ch |= AnNum(L, "cv.n", 0, "Adet", &c->n, 1, MAG_ITEM_MAX, 1);
        break;
    case MAG_CC_QUEST: {
        static const char* const ops[] = {"Başlat", "İlerlet", "Bitir"};
        static const char* const words[] = {"start", "step", "end"};
        const int now = !strcmp(c->word, "step") ? 1 : !strcmp(c->word, "end") ? 2 : 0;
        ch = CvContentPick(L, "cv.ref", "Görev", type, c->ref, sizeof(c->ref), NULL);
        if (AnPick(L, "cv.op", 0, "İşlem", ops[now], ops, 3, &picked)) strcpy_s(c->word, sizeof(c->word), words[picked]), ch = true;
    } break;
    case MAG_CC_MOVE:
    case MAG_CC_FACE:
    case MAG_CC_ANIM:
    case MAG_CC_SHOW:
    case MAG_CC_HIDE: {
        ch = CvObjectPick(L, "cv.object", "Kim", c->ref, sizeof(c->ref), NULL);
        if (c->kind == MAG_CC_MOVE) {
            int x = (int)c->x, y = (int)c->y;
            if (AnNum(L, "cv.cx", 0, "Hedef X", &x, -100000, 100000, 8)) c->x = (f32)x, ch = true;
            if (AnNum(L, "cv.cy", 0, "Hedef Y", &y, -100000, 100000, 8)) c->y = (f32)y, ch = true;
            ch |= AnNum(L, "cv.ms", 0, "Süre (ms)", &c->ms, 0, 600000, 100);
            bool run = !strcmp(c->word, "run");
            if (AnTog(L, "cv.run", 0, "Koşar", &run)) strcpy_s(c->word, sizeof(c->word), run ? "run" : "walk"), ch = true;
            if (!d->cover) AnInfo(L, "Oda görünüşünde hedef noktasını sürükle.");
        } else if (c->kind == MAG_CC_FACE) {
            static const char* const names[] = {"Aşağı", "Sol", "Sağ", "Yukarı"};
            if (AnPick(L, "cv.op", 0, "Yön", names[c->n & 3], names, 4, &picked)) strcpy_s(c->word, sizeof(c->word), mag_cine_views[picked]), ch = true;
        } else if (c->kind == MAG_CC_ANIM) {
            static const char* clips[1 + MAG_ANIM_COUNT + MAG_ANIM_CUSTOM];
            const int n = EdCineClips(c->ref, clips, 1 + MAG_ANIM_COUNT + MAG_ANIM_CUSTOM);
            if (AnPick(L, "cv.op", 0, "Klip", !strcmp(c->word, "none") ? "Kendi hâline dön" : c->word, clips, n, &picked))
                strcpy_s(c->word, sizeof(c->word), picked ? clips[picked] : "none"), ch = true;
        }
    } break;
    case MAG_CC_EFFECT: {
        int x = (int)c->x, y = (int)c->y;
        ch = CvContentPick(L, "cv.ref", "Efekt", type, c->ref, sizeof(c->ref), NULL);
        if (AnNum(L, "cv.cx", 0, "Oda X", &x, -100000, 100000, 8)) c->x = (f32)x, ch = true;
        if (AnNum(L, "cv.cy", 0, "Oda Y", &y, -100000, 100000, 8)) c->y = (f32)y, ch = true;
    } break;
    case MAG_CC_ROOM: {
        int x = (int)c->x, y = (int)c->y;
        bool at = c->n != 0;
        ch = CvContentPick(L, "cv.ref", "Oda", type, c->ref, sizeof(c->ref), NULL);
        if (AnTog(L, "cv.at", 0, "Yerini ben veririm", &at)) c->n = at, ch = true;
        if (at) {
            if (AnNum(L, "cv.cx", 0, "Oyuncu X", &x, 0, 100000, 8)) c->x = (f32)x, ch = true;
            if (AnNum(L, "cv.cy", 0, "Oyuncu Y", &y, 0, 100000, 8)) c->y = (f32)y, ch = true;
        }
    } break;
    case MAG_CC_CHOICE: {
        const char *items[MAG_CINE_CUES + 1], *names[MAG_CINE_CUES + 1];
        const int n = CvTargets(items, names, MAG_CINE_CUES + 1);
        for (int k = 0; k < c->n; ++k) {
            char text[200], target[40];
            if (!MagCineChoice(c, k, text, sizeof(text), target, sizeof(target))) break;
            char label[24];
            snprintf(label, sizeof(label), "Seçenek %d", k + 1);
            if (AnTxt(L, "cv.ctext", k, label, text, sizeof(text))) { (void)CvDone(EdCineChoiceSet(i, k, text, target), "Seçenek yazıldı."); return; }
            if (AnPick(L, "cv.cgo", k, "    gider", !strcmp(target, "end") ? "Sahnenin sonu" : target, items, n, &picked))
                { (void)CvDone(EdCineChoiceSet(i, k, text, names[picked]), "Hedef değişti."); return; }
            if (c->n > 1 && AnBtn(L, "cv.cdel", k, "Bu seçeneği sil", false)) { (void)CvDone(EdCineChoiceSet(i, k, NULL, NULL), "Seçenek silindi."); return; }
        }
        if (c->n < MAG_CINE_CHOICES && AnBtn(L, "cv.cadd", 0, "+ Seçenek", false)) { (void)CvDone(EdCineChoiceSet(i, c->n, "Yeni seçenek", "end"), "Seçenek eklendi."); return; }
        AnInfo(L, "Hedef: çizelgeye koyduğun bir yer imi.");
    } break;
    case MAG_CC_WAIT: AnInfo(L, "Oyuncu tuşa basana kadar sahne durur."); break;
    case MAG_CC_MARK: {
        char name[32];
        strcpy_s(name, sizeof(name), c->id);
        if (AnTxt(L, "cv.name", 0, "Ad", name, sizeof(name))) { (void)CvDone(EdCineMarkRename(i, name), "Yer iminin adı değişti."); return; }
        AnInfo(L, "Seçimler ve atlamalar buraya gelir.");
    } break;
    case MAG_CC_JUMP: {
        const char *items[MAG_CINE_CUES + 1], *names[MAG_CINE_CUES + 1];
        const int n = CvTargets(items, names, MAG_CINE_CUES + 1);
        if (AnPick(L, "cv.op", 0, "Nereye", !strcmp(c->id, "end") ? "Sahnenin sonu" : c->id, items, n, &picked)) strcpy_s(c->id, sizeof(c->id), names[picked]), ch = true;
    } break;
    default: break;
    }
    if (ch) { (void)CvDone(EdCineStore(), said); return; }
    if (AnBtn(L, "cv.watch", 0, "▶ Oyunda buradan izle", false)) { CvWatch(c->t); return; }
    if (AnBtn(L, "cv.dup", 0, "Çoğalt", false)) { CvDuplicate(); return; }
    if (AnBtn(L, "cv.del", 0, "İşareti sil", false)) CvDelete();
}
static void CvScenePanel(AnRows* L) {
    MagCinemaDef* d = &ed_cine.def;
    int picked = -1;
    char title[sizeof(d->title)], v[300];
    strcpy_s(title, sizeof(title), d->title);
    AnHead(L, "Sahne");
    if (AnTxt(L, "cv.title", 0, "Başlık", title, sizeof(title))) { strcpy_s(d->title, sizeof(d->title), title), (void)CvDone(EdCineStore(), "Başlık yazıldı."); return; }
    int length = d->length;
    if (AnNum(L, "cv.length", 0, "Süre (ms)", &length, 100, MAG_CINE_MAX_MS, 500)) { d->length = length, (void)CvDone(EdCineStore(), "Süre değişti."); return; }
    static const char* const where[] = {"Oyunu örter", "Odanın üstünde"};
    if (AnPick(L, "cv.cover", 0, "Nerede", where[!d->cover], where, 2, &picked)) {
        d->cover = picked == 0;
        if (!d->cover && !ed_cine.room[0] && ed.loaded && ed.asset >= 0) snprintf(ed_cine.room, sizeof(ed_cine.room), "@%s", ed.project.entries[ed.asset].id);
        { (void)CvDone(EdCineStore(), picked ? "Sahne odanın üstünde oynar: oyuncular yürür, kamera odayı gezer." : "Sahne oyunu örter."); return; }
    }
    AnHint(L, "Oyunu örter: kendi çizimlerinle tam ekran sahne. Odanın üstünde: oyunun odasında, oyuncularla.");
    if (!d->cover) {
        char room[80];
        strcpy_s(room, sizeof(room), ed_cine.room);
        if (CvContentPick(L, "cv.room", "Odası", MAG_CONTENT_ROOM, room, sizeof(room), NULL)) {
            strcpy_s(ed_cine.room, sizeof(ed_cine.room), room);
            { (void)CvDone(EdCineStore(), "Oda seçildi."); return; }
        }
    }
    bool freeze = d->freeze;
    if (AnTog(L, "cv.freeze", 0, "Oyun durur", &freeze)) { d->freeze = freeze, (void)CvDone(EdCineStore(), "Değişti."); return; }
    AnHint(L, "Sahne sürerken düşmanlar, sayaçlar ve oda durur.");
    if (d->cover) {
        const ShRect r = AnNext(L);
        if (AnShown(L, r) && ShFieldColor(ShId("cv.back", 0), r, "Zemin rengi", &d->back)) { (void)CvDone(EdCineStore(), "Zemin rengi değişti."); return; }
    }
    if (AnNum(L, "cv.bars", 0, "Sinema şeridi", &d->bars, 0, (int)d->h / 2, 4)) { (void)CvDone(EdCineStore(), "Şerit değişti."); return; }
    static const char* const skips[] = {"Tuşu basılı tutunca", "Tek basışta", "Atlanamaz"};
    if (AnPick(L, "cv.skip", 0, "Atlama", skips[d->skip], skips, 3, &picked)) { d->skip = picked, (void)CvDone(EdCineStore(), "Atlama değişti."); return; }
    AnHint(L, "Atlanan sahne, izlenen sahneyle aynı sonuca varır: eşya, bayrak, görev ve oyuncuların yeri aynı kalır.");
    AnHead(L, "Bitince");
    if (AnPick(L, "cv.end", 0, "Sonra", ed_cine_end_names[d->end], ed_cine_end_names, MAG_CEND_KINDS, &picked)) {
        const int was = d->end;
        d->end = picked, d->end_xy = 0, d->end_ref[0] = 0;
        if (picked == MAG_CEND_EVENT) {
            const char* items[2];
            if (LiEvents(items, 2) > 1) strcpy_s(d->end_ref, sizeof(d->end_ref), items[1]);
        } else if (picked) {
            const int a = EdCineOfType(ed_cine_end_types[picked]);
            if (a >= 0) snprintf(d->end_ref, sizeof(d->end_ref), "@%s", ed.project.entries[a].id);
        }
        if (picked && !d->end_ref[0]) { d->end = was, (void)EdCineOpen(ed_cine.asset), CvStatus("Projede buna uygun içerik yok."); return; }
        { (void)CvDone(EdCineStore(), "Sahne bitince olacak değişti."); return; }
    }
    if (d->end == MAG_CEND_EVENT) {
        static const char* items[ED_NAME_LIST];
        const int n = LiEvents(items, ED_NAME_LIST);
        if (AnPick(L, "cv.endref", 0, "Olay", d->end_ref, items + 1, n - 1, &picked)) { strcpy_s(d->end_ref, sizeof(d->end_ref), items[picked + 1]), (void)CvDone(EdCineStore(), "Değişti."); return; }
    } else if (d->end && CvContentPick(L, "cv.endref", "Hangisi", ed_cine_end_types[d->end], d->end_ref, sizeof(d->end_ref), NULL))
        { (void)CvDone(EdCineStore(), "Değişti."); return; }
    if (d->end == MAG_CEND_ROOM) {
        bool at = d->end_xy != 0;
        int x = (int)d->end_x, y = (int)d->end_y;
        if (AnTog(L, "cv.endat", 0, "Yerini ben veririm", &at)) { d->end_xy = at, (void)CvDone(EdCineStore(), "Değişti."); return; }
        if (at) {
            bool ch = AnNum(L, "cv.endx", 0, "Oyuncu X", &x, 0, 100000, 8);
            ch |= AnNum(L, "cv.endy", 0, "Oyuncu Y", &y, 0, 100000, 8);
            if (ch) { d->end_x = (f32)x, d->end_y = (f32)y, (void)CvDone(EdCineStore(), "Değişti."); return; }
        }
    }
    bool loop = d->loop >= 0;
    if (AnTog(L, "cv.loop", 0, "Sona gelince döner", &loop)) { d->loop = loop ? 0 : -1, (void)CvDone(EdCineStore(), loop ? "Sahne döner (atlanmadıkça bitmez)." : "Sahne sonunda biter."); return; }
    if (loop && AnNum(L, "cv.loopat", 0, "Döndüğü an (ms)", &d->loop, 0, d->length - 1, 100)) { (void)CvDone(EdCineStore(), "Değişti."); return; }
    // Ne zaman oynar: odaya girince (oda kaydi), olay sayfasi, kod.
    AnHead(L, "Ne zaman oynar");
    if (ed.loaded && ed.asset >= 0) {
        char mine[80], label[120], shown[64];
        snprintf(mine, sizeof(mine), "@%s", ed.project.entries[ed_cine.asset].id);
        EdLvRoomText("cinema", v, sizeof(v));
        const size_t n = strlen(mine);
        bool here = !strncmp(v, mine, n) && (!v[n] || v[n] == ' '), once = here && strstr(v + n, "once") != NULL;
        ShFriendlyName(ed.project.entries[ed.asset].id, shown, sizeof(shown));
        snprintf(label, sizeof(label), "“%s” odasına girince", shown);
        if (AnTog(L, "cv.enter", 0, label, &here)) {
            snprintf(v, sizeof(v), "%s once", mine);
            { (void)CvDone(EdLvSetRoomText("cinema", here ? v : "") && EdLvSave(), here ? "Odaya ilk girişte oynar." : "Oda girişinden kaldırıldı."); return; }
        }
        if (here && AnTog(L, "cv.enteronce", 0, "Yalnız ilk girişte", &once)) {
            snprintf(v, sizeof(v), "%s%s", mine, once ? " once" : "");
            { (void)CvDone(EdLvSetRoomText("cinema", v) && EdLvSave(), "Değişti."); return; }
        }
        static int rooms[MAG_CONTENT_LIMIT];
        static char refs[MAG_CONTENT_LIMIT][80];
        static const char* others[MAG_CONTENT_LIMIT];
        const int playing = EdCineRooms(ed_cine.asset, rooms, MAG_CONTENT_LIMIT);
        for (int k = 0; k < playing; ++k) {
            if (rooms[k] == ed.asset) continue;
            bool on = true;
            ShFriendlyName(ed.project.entries[rooms[k]].id, shown, sizeof(shown));
            snprintf(label, sizeof(label), "“%s” odasına girince", shown);
            if (AnTog(L, "cv.enterat", k, label, &on)) { (void)CvDone(EdCineRoomSet(rooms[k], ""), "Oda girişinden kaldırıldı."); return; }
        }
        int n2 = 0;
        for (int i = 0; i < ed.project.count; ++i) {
            bool has = ed.project.entries[i].type != MAG_CONTENT_ROOM || i == ed.asset;
            for (int k = 0; k < playing && !has; ++k) has = rooms[k] == i;
            if (!has) snprintf(refs[n2], sizeof(refs[0]), "@%s", ed.project.entries[i].id), others[n2] = refs[n2], ++n2;
        }
        int chosen = -1;
        if (n2 && AnPick(L, "cv.enteradd", 0, "+ Odaya girince", "(oda seç)", others, n2, &chosen) && chosen >= 0 && chosen < n2) {
            snprintf(v, sizeof(v), "%s once", mine);
            { (void)CvDone(EdCineRoomSet(EdFindAsset(others[chosen]), v), "Odaya ilk girişte oynar."); return; }
        }
    }
    AnInfo(L, "Olay sayfasında: Ara sahne oynat. Betikte: Cinema(\"@…\");");
    if (AnBtn(L, "cv.watch", 0, "▶ Oyunda baştan izle", false)) { CvWatch(0); return; }
    char key[96];
    snprintf(key, sizeof(key), "%s", ed.project.entries[ed_cine.asset].id);
    AnNotes(L, key);
}
static void CvPanel(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    const ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) cv.panel_scroll -= shu.in.wheel * ShDp(60);
    if (cv.panel_scroll > cv.panel_content - area.h) cv.panel_scroll = cv.panel_content - area.h;
    if (cv.panel_scroll < 0) cv.panel_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), cv.panel_scroll, .panel = ShId("cv.panel", 0)};
    if (cv.sel == CV_SEL_LAYER) CvLayerPanel(&L);
    else if (cv.sel == CV_SEL_CAMERA) CvCameraPanel(&L);
    else if (cv.sel == CV_SEL_CUE) CvCuePanel(&L);
    else CvScenePanel(&L);
    if (L.y > area.y + 1 && cv.drag == CV_DRAG_NONE) cv.panel_content = L.y - area.y;
    if (cv.panel_content > area.h) {
        const f32 k = area.h / cv.panel_content;
        ShFill((ShRect){r.x + r.w - ShDp(4), area.y + cv.panel_scroll * k, ShDp(3), area.h * k}, t->dim);
    }
}

