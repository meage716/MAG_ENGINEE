// Seviye tuvalinin sag tik menusu (27.5c "ekranlar insan kullanimina"): sag tusa basip birakmak (surukleme kaydirir) tikin
// altindakine gore menu acar. Nesne: kopyala, yapistir, cogalt, sil, one/arkaya, dondur, cevir, gorsel, davranis ekle,
// sablon yap, kullaninca (koda git), buradan oyna. Yaratik / kapi / alan / isik ve diger kayitlar: kopyala, cogalt, sil,
// davranis (yaratik), buradan oyna. Yaratik ayrica: boy, sablonu duzenle, ayni sablondakilere uygula, Animatorde ac. Kapi:
// goturdugu odayi ac. Oyuncu: buyut, kucult, %100, Animatorde ac. Bos yer: yapistir, buraya nesne / yaratik / isik / parcacik / alan / bolme duvari,
// oyuncu baslangici buraya, buradan oyna, sigdir. Alt menuler (davranis, yaratik sablonu) ayni yerde ikinci liste olarak acilir.
enum {
    LM_COPY, LM_PASTE, LM_DUP, LM_DEL, LM_FRONT, LM_NORMAL, LM_BACK, LM_TURN, LM_FLIP, LM_IMAGE, LM_BEHAVIOR, LM_TEMPLATE, LM_USE,
    LM_PLAY, LM_PROP, LM_SPAWN, LM_LIGHT, LM_PARTICLES, LM_AREA, LM_WALL, LM_START, LM_FIT, LM_SEP,
    LM_BIGGER, LM_SMALLER, LM_SIZE1, LM_ANIMATOR, // oyuncu ve yaratik (23 Aralik 2026)
    LM_EDIT_TEMPLATE, LM_SAME, LM_TO_TEMPLATE, LM_GO_ROOM,
    LM_LOCK, LM_HIDE, LM_RELEASE, // tuvalde kilitle / gizle / hepsini birak (Eksikler 17)
    LM_PIT, LM_LOW_WALL, LM_PIT_TOGGLE, LM_LOW_TOGGLE, LM_FLEE_POINT, LM_FLEE_DROP, // Eksikler 4
    LM_EXPORT, // 28.8
    LM_MIRROR, LM_WATER // Eksikler 16
};
static struct {
    int act[32], count; // menu satirlarinin eylemleri
    f32 wx, wy, sx, sy; // tikin dunya ve ekran yeri
    int kind, hit; // tikin altindaki (LO_SEL_*)
    char name[32]; // nesne/yaratik adi
    int sub; // 0 ana menu, 1 davranis, 2 yaratik sablonu
    int templates[32], template_count;
    int images[64], image_count; // Nesne ▸ alt menusu: 0 bos kutu, sonra gorseller
} lm;
// Boy ve Animatorde ac oyuncunun ya da tiklanan yaratigin.
static int LmPercent(void) {
    return lm.kind == LO_SEL_SPAWN ? EdCreaturePercent(EdCreatureOf(lm.hit)) : EdPlayerSize();
}
static int LmAnim(void) {
    return lm.kind == LO_SEL_SPAWN ? EdCreatureOf(lm.hit)->anim : EdPlayerView()->anim;
}
static const char* LmLabel(int act) {
    switch (act) {
    case LM_COPY: return "Kopyala\tCtrl+C";
    case LM_PASTE: return lo_clip.kind == LO_SEL_NONE ? "!Yapıştır\tCtrl+V" : "Yapıştır\tCtrl+V";
    case LM_DUP: return "Çoğalt\tCtrl+D";
    case LM_DEL: return "Sil\tDelete";
    case LM_FRONT: return "Öne getir (oyuncunun önünde)";
    case LM_NORMAL: return "Normal sıra";
    case LM_BACK: return "Arkaya gönder (zemin süsü)";
    case LM_TURN: return "90° döndür\tR";
    case LM_FLIP: return "Yatay çevir\tF";
    case LM_IMAGE: return "Görseli değiştir…";
    case LM_BEHAVIOR: return "Davranış ekle ▸";
    case LM_TEMPLATE: return "Bundan şablon yap";
    case LM_USE: return "Kullanınca… (koda git)";
    case LM_PLAY: return "Buradan oyna";
    case LM_PROP: return "Nesne ▸";
    case LM_SPAWN: return "Yaratık ▸";
    case LM_LIGHT: return "Işık";
    case LM_PARTICLES: return "Parçacık";
    case LM_AREA: return "Alan (tetik)";
    case LM_WALL: return "Bölme duvarı çiz";
    case LM_START: return "Oyuncu başlangıcı";
    case LM_BIGGER: return "Büyüt\t+";
    case LM_SMALLER: return "Küçült\t-";
    case LM_SIZE1: return LmPercent() == 100 ? "!Boyu %100 yap" : "Boyu %100 yap";
    case LM_ANIMATOR: return LmAnim() < 0 ? "!Animatörde aç" : "Animatörde aç";
    case LM_EDIT_TEMPLATE: return "Şablonu düzenle\tçift tık";
    case LM_SAME: return ed_spawns[lm.hit].over ? "Aynı şablondakilere uygula" : "!Aynı şablondakilere uygula";
    case LM_TO_TEMPLATE: return ed_spawns[lm.hit].over ? "Farklarını şablona yaz" : "!Farklarını şablona yaz";
    case LM_GO_ROOM: return EdFindAsset(ed_doors[lm.hit].target) < 0 ? "!Götürdüğü odayı aç" : "Götürdüğü odayı aç\tçift tık";
    case LM_LOCK: return "Kilitle (seçilmesin)";
    case LM_HIDE: return "Editörde gizle";
    case LM_RELEASE: return "Kilitleri ve gizlileri kaldır";
    case LM_PIT: return "Çukur";
    case LM_MIRROR: return "Ayna (duvardaki cam)";
    case LM_WATER: return "Su yansıması";
    case LM_LOW_WALL: return "Alçak duvar çiz";
    case LM_PIT_TOGGLE: return EdLvPit(lm.name).on ? "Çukur olmasın" : "Çukur yap";
    case LM_LOW_TOGGLE:
        return lm.kind == LO_SEL_RECORD ? (ed_lv_records[lm.hit].low ? "Tam boy duvar yap" : "Alçak duvar yap (atlanır)")
                                        : (EdLvPropValue(lm.name, "low", 0) != 0 ? "Alçak engel olmasın" : "Alçak engel yap (atlanır)");
    case LM_FLEE_POINT: return "Kaçış durağı ekle…";
    case LM_FLEE_DROP: return EdLvFlee(lm.name).count > 1 ? "Son durağı sil" : "Kaçmayı kaldır";
    case LM_FIT: return "Odayı sığdır\t0";
    case LM_EXPORT: return "Yapay zekâ için paketle…";
    default: return "-";
    }
}
static void LmAdd(int act) {
    if (lm.count < 32) lm.act[lm.count++] = act;
}
// Sag tik birakildi: (sx, sy) ekran yeri.
static void LoContextMenu(f32 sx, f32 sy) {
    lm.sx = sx, lm.sy = sy;
    lm.wx = LoWorldX(sx), lm.wy = LoWorldY(sy);
    lm.count = 0;
    lm.sub = 0;
    lm.name[0] = 0;
    EdStructureRefresh();
    EdLvRecords();
    LoHitTest(lm.wx, lm.wy, &lm.kind, &lm.hit);
    if (lm.kind == LO_SEL_ROOM) lm.kind = LO_SEL_NONE, lm.hit = -1;
    if (lm.kind == LO_SEL_RECORD || lm.kind == LO_SEL_AREA) // nesnenin ustundeki isik/alan: menu alttaki nesnenin (eski kural)
        for (int i = ed.doc.count - 1; i >= 0; --i)
            if (lm.wx >= (f32)ed.doc.props[i].x && lm.wy >= (f32)ed.doc.props[i].y &&
                lm.wx <= (f32)(ed.doc.props[i].x + ed.doc.props[i].w) && lm.wy <= (f32)(ed.doc.props[i].y + ed.doc.props[i].d)) {
                lm.kind = LO_SEL_PROP, lm.hit = i;
                break;
            }
    if (lm.kind != LO_SEL_NONE) { // tik secer (gorulsun)
        lo.sel_kind = lm.kind, lo.sel = lm.hit;
        EdSelect(lm.kind == LO_SEL_PROP ? lm.hit : -1);
    }
    if (lm.kind == LO_SEL_PROP && lm.hit >= 0 && lm.hit < ed.doc.count) {
        strcpy_s(lm.name, sizeof(lm.name), ed.doc.props[lm.hit].name);
        int order[] = {LM_COPY, LM_PASTE, LM_DUP, LM_DEL, LM_SEP, LM_IMAGE, LM_TURN, LM_FLIP, LM_FRONT, LM_NORMAL, LM_BACK, LM_SEP,
                       LM_BEHAVIOR, LM_LOW_TOGGLE, LM_USE, LM_TEMPLATE, LM_SEP, LM_LOCK, LM_HIDE, LM_SEP, LM_PLAY, LM_EXPORT};
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) LmAdd(order[i]);
    } else if (lm.kind == LO_SEL_SPAWN && lm.hit >= 0 && lm.hit < ed_spawn_count) {
        strcpy_s(lm.name, sizeof(lm.name), ed_spawns[lm.hit].name);
        int order[] = {LM_COPY, LM_PASTE, LM_DUP, LM_DEL, LM_SEP, LM_BIGGER, LM_SMALLER, LM_SIZE1, LM_SEP, LM_EDIT_TEMPLATE, LM_SAME, LM_TO_TEMPLATE,
                       LM_ANIMATOR, LM_SEP, LM_BEHAVIOR, LM_FLEE_POINT, LM_FLEE_DROP, LM_SEP, LM_LOCK, LM_HIDE, LM_SEP, LM_PLAY, LM_EXPORT};
        bool enemy = EdCreatureOf(lm.hit)->kind == 1, flees = EdLvFlee(lm.name).on;
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i)
            if ((order[i] != LM_FLEE_POINT || enemy) && (order[i] != LM_FLEE_DROP || flees)) LmAdd(order[i]);
    } else if (lm.kind == LO_SEL_START) {
        int order[] = {LM_BIGGER, LM_SMALLER, LM_SIZE1, LM_SEP, LM_ANIMATOR, LM_SEP, LM_PASTE, LM_PLAY, LM_FIT};
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) LmAdd(order[i]);
    } else if (lm.kind == LO_SEL_DOOR) {
        int order[] = {LM_GO_ROOM, LM_SEP, LM_PASTE, LM_DEL, LM_SEP, LM_PLAY};
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) LmAdd(order[i]);
    } else if (lm.kind != LO_SEL_NONE) { // alan, isik, parcacik, kamera, bolme duvari
        int order[] = {LM_COPY, LM_PASTE, LM_DUP, LM_DEL, LM_SEP, LM_BEHAVIOR, LM_PIT_TOGGLE, LM_LOW_TOGGLE, LM_PLAY};
        if (lm.kind == LO_SEL_AREA) strcpy_s(lm.name, sizeof(lm.name), ed_areas[lm.hit].name);
        bool wall = lm.kind == LO_SEL_RECORD && ed_lv_records[lm.hit].kind == ED_REC_PARTITION;
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i)
            if (((order[i] != LM_PIT_TOGGLE && order[i] != LM_BEHAVIOR) || lm.kind == LO_SEL_AREA) && (order[i] != LM_LOW_TOGGLE || wall)) LmAdd(order[i]);
    } else {
        int order[] = {LM_PASTE, LM_SEP, LM_PROP, LM_SPAWN, LM_LIGHT, LM_PARTICLES, LM_AREA, LM_PIT, LM_MIRROR, LM_WATER, LM_WALL, LM_LOW_WALL, LM_SEP, LM_START, LM_PLAY, LM_FIT};
        for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) LmAdd(order[i]);
        if (EdHeldAny()) LmAdd(LM_RELEASE);
    }
    static const char* items[32];
    for (int i = 0; i < lm.count; ++i) items[i] = LmLabel(lm.act[i]);
    ShFieldMenuOpen(ShId("lo.cmenu", 0), sx, sy, items, lm.count);
}
static void LmPlay(void) {
    if (EdDirty()) EdLvSave();
    bool ok = ShPvStartAt(ed.project.entries[ed.asset].file, true, lm.wx - 15, lm.wy - 40);
    if (ok) sh_pv.focus = true;
    LvSetStatus(ok ? "Önizleme bu noktadan başladı (klavye önizlemede; Esc bırakır)." : sh_pv.status);
}
static void LmDo(int act) {
    int x = EdLvSnap((int)lm.wx, lo.snap), y = EdLvSnap((int)lm.wy, lo.snap);
    switch (act) {
    case LM_COPY: LoCopy(); LvSetStatus("Kopyalandı: sağ tık → Yapıştır ya da Ctrl+V."); break;
    case LM_PASTE: if (!LoPasteAt(lm.wx, lm.wy)) LvSetStatus(ed.error[0] ? ed.error : "Panoda bir şey yok."); break;
    case LM_DUP: LoDuplicate(); break;
    case LM_DEL: LoDelete(); break;
    case LM_LOCK:
    case LM_HIDE:
        if (!EdHold(lm.name, act == LM_LOCK ? ED_HELD_LOCK : ED_HELD_HIDE, true)) {
            LvSetStatus(ed.error);
            break;
        }
        lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
        EdSelect(-1);
        LvSetStatus(act == LM_LOCK ? "Kilitlendi: tuvalde seçilmez. Listeden (kilit simgesi) ya da boş yere sağ tıkla açılır."
                                   : "Editörde gizlendi (oyunda görünür). Listeden (göz simgesi) ya da boş yere sağ tıkla açılır.");
        break;
    case LM_RELEASE: LvSetStatus(EdHeldClear() ? "Odadaki kilitler ve gizlemeler kalktı." : ed.error); break;
    case LM_FRONT:
    case LM_NORMAL:
    case LM_BACK:
        if (!EdSetLayer(act == LM_FRONT ? 1 : act == LM_BACK ? -1 : 0) || !EdLvSave()) LvSetStatus(ed.error);
        else LvSetStatus(act == LM_FRONT ? "Öne alındı." : act == LM_BACK ? "Arkaya gönderildi." : "Normal sıraya döndü.");
        break;
    case LM_TURN: LoTurn(90); break;
    case LM_FLIP: LoFlip(); break;
    case LM_IMAGE: LvSetStatus("Alttaki görsellerden birini nesnenin üstüne sürükle; sağ panelde Görsel alanından da seçilir."); break;
    case LM_TEMPLATE: {
        char base[48], name[48];
        if (!EdNameFromText(lm.name, base, sizeof(base))) strcpy_s(base, sizeof(base), "sablon");
        strcpy_s(name, sizeof(name), base);
        for (int k = 2; k < 100; ++k) {
            char ref[96];
            sprintf_s(ref, sizeof(ref), "@template.%s", name);
            if (EdFindAsset(ref) < 0) break;
            sprintf_s(name, sizeof(name), "%.36s_%d", base, k);
        }
        int t = EdTemplateFromObject(name);
        char text[120];
        sprintf_s(text, sizeof(text), "Şablon oluştu: template.%s (Ekle sekmesinden yaratık/nesne olarak yerleştirilir).", name);
        LvSetStatus(t >= 0 ? text : ed.error);
        if (t >= 0) ShToast(text);
    } break;
    case LM_USE: {
        char fn[64];
        EdLvEvent(lm.name, "use", fn, sizeof(fn));
        if (!fn[0]) {
            LiSuggest(lm.name, "Kullan", fn, sizeof(fn));
            if (!EdSetLink(lm.name, "use", fn) || !EdLvSave()) {
                LvSetStatus(ed.error);
                break;
            }
        }
        LiGo(true, fn);
    } break;
    case LM_PLAY: LmPlay(); break;
    case LM_EXPORT:
        if (EdDirty() && !EdLvSave()) LvSetStatus(ed.error);
        else EdExportObject(ed.asset, lm.name);
        break;
    case LM_PROP: { // alt menu: bos kutu ya da projedeki bir gorselle nesne
        static char names[64][64];
        static const char* items[64];
        lm.image_count = 0;
        items[lm.image_count] = "Boş kutu (görselsiz)";
        lm.images[lm.image_count++] = -1;
        items[lm.image_count] = "-";
        lm.images[lm.image_count++] = -2;
        for (int i = 0; i < ed.project.count && lm.image_count < 64; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_IMAGE) {
                ShFriendlyName(ed.project.entries[i].id, names[lm.image_count], 64);
                items[lm.image_count] = names[lm.image_count];
                lm.images[lm.image_count++] = i;
            }
        ShFieldMenuOpen(ShId("lo.cprop", 0), lm.sx, lm.sy, items, lm.image_count);
    } break;
    case LM_LIGHT: lo.place = LO_PLACE_LIGHT; LoPlace(lm.wx, lm.wy); break;
    case LM_PARTICLES: lo.place = LO_PLACE_PARTICLES, lo.place_arg = 0; LoPlace(lm.wx, lm.wy); break;
    case LM_AREA: lo.place = LO_PLACE_AREA; LoPlace(lm.wx, lm.wy); break;
    case LM_PIT: lo.place = LO_PLACE_PIT; LoPlace(lm.wx, lm.wy); break;
    case LM_MIRROR: lo.place = LO_PLACE_MIRROR; LoPlace(lm.wx, lm.wy); break;
    case LM_WATER: lo.place = LO_PLACE_WATER; LoPlace(lm.wx, lm.wy); break;
    case LM_WALL:
    case LM_LOW_WALL: lo.place = LO_PLACE_PARTITION, lo.wall_n = 0, lo.wall_low = act == LM_LOW_WALL; LoPlace(lm.wx, lm.wy); break;
    case LM_PIT_TOGGLE: {
        EdPit pit = EdLvPit(lm.name);
        pit.on = !pit.on;
        LvSetStatus(EdLvSetPit(lm.name, &pit) && EdLvSave() ? (pit.on ? "Çukur oldu: içine yürüyen düşer." : "Artık çukur değil.") : ed.error);
    } break;
    case LM_LOW_TOGGLE: {
        bool ok, low;
        if (lm.kind == LO_SEL_RECORD) {
            EdLvRecord r = ed_lv_records[lm.hit];
            low = r.low = !r.low;
            ok = EdLvSetRecord(lm.hit, &r);
        } else {
            low = EdLvPropValue(lm.name, "low", 0) == 0;
            ok = EdLvSetPropValue(lm.name, "low", low ? 1.0f : 0.0f, 0);
        }
        LvSetStatus(!ok || !EdLvSave() ? ed.error : low ? "Alçak engel: yürüyen durur, atılan (Boşluk) geçer." : "Tam engel oldu.");
    } break;
    case LM_FLEE_POINT:
        lo.place = LO_PLACE_FLEE;
        strcpy_s(lo.flee_name, sizeof(lo.flee_name), lm.name);
        LvSetStatus("Tuvalde sırayla duraklara tıkla. Enter ya da Esc bitirir.");
        break;
    case LM_FLEE_DROP: {
        EdFlee f = EdLvFlee(lm.name);
        f.on = --f.count > 0;
        LvSetStatus(EdLvSetFlee(lm.name, &f) && EdLvSave() ? (f.on ? "Son durak silindi." : "Artık kaçmıyor.") : ed.error);
    } break;
    case LM_START: {
        int sx = x - 15, sy = y - 40;
        sx = sx < 0 ? 0 : sx > ed.doc.width - 30 ? ed.doc.width - 30 : sx;
        sy = sy < 0 ? 0 : sy > ed.doc.height - 40 ? ed.doc.height - 40 : sy;
        if (!EdLvSetRoomShape(ed.doc.width, ed.doc.height, ed.doc.background, sx, sy) || !EdLvSave()) LvSetStatus(ed.error);
        else LvSetStatus("Oyuncu bu odada buradan başlar.");
    } break;
    case LM_FIT: LoFit(); break;
    case LM_BIGGER: LoScaleBy(1.1f); break;
    case LM_SMALLER: LoScaleBy(1.0f / 1.1f); break;
    case LM_SIZE1: if (lm.kind == LO_SEL_SPAWN) LoSetSpawnSize(100); else LoSetPlayerSize(100); break;
    case LM_ANIMATOR: lo_goto_anim = LmAnim(); break;
    case LM_GO_ROOM: lo_goto_room = EdFindAsset(ed_doors[lm.hit].target); break;
    case LM_EDIT_TEMPLATE: LoSelectTemplate(EdFindAsset(ed_spawns[lm.hit].ref), lm.name); break;
    case LM_SAME: {
        char text[120];
        int n = EdSpawnApplyAll(lm.hit);
        snprintf(text, sizeof(text), "%d yaratık “%s” gibi oldu. Ctrl+Z geri alır.", n, lm.name);
        LvSetStatus(n >= 0 && EdLvSave() ? text : ed.error);
    } break;
    case LM_TO_TEMPLATE: LvSetStatus(EdSpawnToTemplate(lm.hit) && EdLvSave() ? "Farklar şablona yazıldı: aynı şablondaki her yaratık böyle." : ed.error); break;
    case LM_BEHAVIOR: { // alt menu: davranislar
        static const char* items[16];
        lo.menu_count = EdBehaviors(lm.name, lo.menu_kinds);
        strcpy_s(lo.menu_object, sizeof(lo.menu_object), lm.name);
        for (int i = 0; i < lo.menu_count; ++i) items[i] = ed_behavior_labels[lo.menu_kinds[i]];
        ShFieldMenuOpen(ShId("lo.menu", 0), lm.sx, lm.sy, items, lo.menu_count); // LoCanvasInput sonucu uygular
    } break;
    case LM_SPAWN: { // alt menu: yaratik sablonlari
        static char names[32][64];
        static const char* items[32];
        lm.template_count = 0;
        for (int i = 0; i < ed.project.count && lm.template_count < 32; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_TEMPLATE) {
                ShFriendlyName(ed.project.entries[i].id, names[lm.template_count], 64);
                items[lm.template_count] = names[lm.template_count];
                lm.templates[lm.template_count++] = i;
            }
        if (!lm.template_count) {
            LvSetStatus("Şablon yok: sağ panelde + Düşman şablonu ya da bir nesneye sağ tık → Bundan şablon yap.");
            break;
        }
        ShFieldMenuOpen(ShId("lo.cspawn", 0), lm.sx, lm.sy, items, lm.template_count);
    } break;
    default: break;
    }
}
// Ekle listesindeki sablona sag tik.
static int lm_template = -1;
static void LoTemplateMenu(int asset) {
    static const char* items[7] = {"Odaya yerleştir", "Düzenle", "-", "Yeniden adlandır…", "Çoğalt…", "-", "Sil…"};
    lm_template = asset;
    LoSelectTemplate(asset, "");
    ShFieldMenuOpen(ShId("lo.tplmenu", 0), shu.in.mx, shu.in.my, items, 7);
}
// Her kare: secilen menu satirini uygular.
static void LoContextPicked(void) {
    int picked = -1;
    if (ShFieldMenuPicked(ShId("lo.tplmenu", 0), &picked) && lm_template >= 0 && lm_template < ed.project.count) {
        LoSelectTemplate(lm_template, "");
        if (picked == 0) lo.place = LO_PLACE_SPAWN, lo.place_arg = lm_template, LvSetStatus("Yerleştirmek için tuvale tıkla (Esc vazgeçer).");
        if (picked == 3) ShAskRename(lm_template);
        if (picked == 4) ShAskDuplicate(lm_template);
        if (picked == 6) ShAskDelete(lm_template);
    }
    if (ShFieldMenuPicked(ShId("lo.cmenu", 0), &picked) && picked >= 0 && picked < lm.count) LmDo(lm.act[picked]);
    if (ShFieldMenuPicked(ShId("lo.cprop", 0), &picked) && picked >= 0 && picked < lm.image_count && lm.images[picked] != -2) {
        if (lm.images[picked] < 0) {
            lo.place = LO_PLACE_PROP;
            LoPlace(lm.wx, lm.wy);
        } else if (LoPlaceImage(lm.images[picked], lm.wx, lm.wy) < 0)
            LvSetStatus(ed.error);
    }
    if (ShFieldMenuPicked(ShId("lo.cspawn", 0), &picked) && picked >= 0 && picked < lm.template_count) {
        lo.place = LO_PLACE_SPAWN, lo.place_arg = lm.templates[picked];
        LoPlace(lm.wx, lm.wy);
    }
}
