// Seviye paneli: yasayan dunyanin alanlari (Eksikler 16). "Ne zaman var" kosulu (nesne, yaratik, alan, kapi), boss arenasi,
// ayna ve su yansimasi, odanin bolgesi ve oteki yuzu; sablonda saldirilar ve evreler. Model: editor_living.c,
// editor_other_side.c. shell_cond.c'den sonra gelir; level_inspector.c yalniz bildirimlerini gorur.
static bool LiCond(LiRows* L, const char* key, const char* label, char* v, size_t cap) {
    AnRows rows = {.area = L->area, .y = L->y, .h = L->h, .scroll = li.scroll, .closed = L->closed};
    const bool changed = AnCond(&rows, key, 0, label, v, cap);
    L->y = rows.y;
    return changed;
}
static int LvWhenRows(const char* v) { // kosulun kac satiri var (level_screen.c katman kutusu)
    ShCondPart part[SH_COND_MAX];
    const int n = ShCondSplit(v, part, SH_COND_MAX);
    return n ? n * 2 + (n < SH_COND_MAX) : 1;
}
static bool LvLayerWhen(ShRect area, f32* y, f32 row, f32 scroll, char* v, size_t cap) {
    AnRows rows = {.area = area, .y = *y, .h = row, .scroll = scroll};
    const bool changed = AnCond(&rows, "lv.layerwhen", ed_paint.layer, "Şu olunca var", v, cap);
    *y = rows.y;
    return changed;
}
static void LiWhen(LiRows* L, const char* name) {
    LiHeader(L, "NE ZAMAN VAR");
    EdWhen w = EdLvWhen(name);
    bool change = LiCond(L, "li.when", "Şu olunca var", w.cond, sizeof(w.cond));
    if (w.cond[0]) {
        change |= LiToggle(L, "li.whenenter", "Yalnız odaya girince değişsin", &w.enter);
        LiInfo(L, "Koşul tutmuyorsa oyunda yoktur: görünmez, çarpmaz, kullanılmaz. Tuvalde yine görünür ki düzenleyebilesin.");
    }
    if (change) LiSave(EdLvSetWhen(name, &w));
}
static void LiArena(LiRows* L, const char* name) {
    static const char* areas[ED_AREA_LIMIT + 1];
    static const char* items[200];
    static char refs[200][72];
    char suggest[64];
    int picked = -1;
    bool go = false;
    LiHeader(L, "BOSS DÖVÜŞÜ (ARENA)");
    EdArena a = EdLvArena(name);
    const bool was = a.on;
    if (LiToggle(L, "li.arena", "Dövüş başlayınca kapılar kapansın", &a.on) && a.on != was) {
        LiSave(EdLvSetArena(name, &a));
        return;
    }
    if (!a.on) return;
    bool change = false;
    int n = LiAreas(areas, ED_AREA_LIMIT + 1, true);
    if (LiChoice(L, "li.arenaarea", "Dövüş şu alana girince başlar", a.area[0] ? a.area : "(görünce)", areas, n, &picked)) {
        strcpy_s(a.area, sizeof(a.area), LiPicked(areas, picked));
        change = true;
    }
    n = LiContent(MAG_CONTENT_SOUND, true, items, refs, 200), picked = -1;
    if (LiChoice(L, "li.arenamusic", "Dövüş müziği", a.music[0] ? a.music : "(odanınki)", items, n, &picked)) {
        strcpy_s(a.music, sizeof(a.music), LiPicked(items, picked));
        change = true;
    }
    LiSuggest(name, "Yenildi", suggest, sizeof(suggest));
    change |= LiEvent(L, "li.arenadone", "Yenilince", a.done, sizeof(a.done), suggest, &go);
    if (change) LiSave(EdLvSetArena(name, &a));
    LiGo(go, a.done);
    LiInfo(L, "Kapılar boss yenilene kadar açılmaz; yenilince odanın müziği döner. Oyuncu ölürse dövüş baştan başlar.");
}
static void LiMirror(LiRows* L, const char* name) {
    static const char* const kinds[3] = {"(yok)", "Ayna (duvarda)", "Su (yerde)"};
    static const char* const shows[3] = {"Oyuncu ve yaratıklar", "Yalnız oyuncu", "Nesneler de"};
    static const char* items[200];
    static char refs[200][72];
    int picked = -1;
    bool change = false;
    LiHeader(L, "YANSIMA");
    EdMirror m = EdLvMirror(name);
    if (LiChoice(L, "li.mirror", "Bu alan yansıtır", kinds[m.on ? 1 + m.water : 0], kinds, 3, &picked) && picked >= 0) {
        m.on = picked > 0;
        if (m.on && m.water != (picked == 2)) m.water = picked == 2, m.opacity = m.water ? 40 : 100;
        LiSave(EdLvSetMirror(name, &m));
        return;
    }
    if (!m.on) return;
    if (LiChoice(L, "li.mirshow", "Kimleri", shows[m.show], shows, 3, &picked) && picked >= 0) m.show = picked, change = true;
    change |= LiNumber(L, "li.miropacity", 0, "Belirginlik %", &m.opacity, 1, 100, 5);
    change |= LiNumber(L, "li.mirdelay", 0, "Gecikme (ms, 0: anında)", &m.delay, 0, 2000, 50);
    int n = LiContent(MAG_CONTENT_ANIMATION, true, items, refs, 200);
    picked = -1;
    if (LiChoice(L, "li.miras", "Oyuncunun yerine görünen", m.as[0] ? m.as : "(kendisi)", items, n, &picked)) {
        strcpy_s(m.as, sizeof(m.as), LiPicked(items, picked));
        change = true;
    }
    change |= LiNumber(L, "li.mirdim", 0, "Renk katkısı %", &m.dim, 0, 100, 5);
    if (m.dim > 0) change |= LiColor(L, "li.mircolor", "Katkı rengi", &m.color);
    if (!m.water) {
        bool own = m.floor_ >= 0;
        if (LiToggle(L, "li.mirown", "Camın altından yere uzaklık elle", &own)) m.floor_ = own ? 16 : -1, change = true;
        if (own) change |= LiNumber(L, "li.mirfloor", 0, "Uzaklık (px)", &m.floor_, 0, 2000, 4);
    }
    LiInfo(L, m.water ? "Alanın üstünde duranların baş aşağı yansıması zeminde görünür."
                      : "Alan camın kendisidir: duvardaki yerine koy. Önünde duran, camda önü arkası değişmiş görünür.");
    if (change) LiSave(EdLvSetMirror(name, &m));
}
// Odanin bolgesi (project.mag region) ve oteki yuzu.
static void LiRegion(LiRows* L) {
    const char* items[MAG_REGION_LIMIT + 1] = {"(yok)"};
    char now[64];
    int picked = -1;
    LiHeader(L, "BÖLGE");
    EdLvRoomText("region", now, sizeof(now));
    for (int i = 0; i < ed.project.region_count; ++i) items[i + 1] = ed.project.regions[i].name;
    if ((ed.project.region_count || now[0]) &&
        LiChoice(L, "li.region", "Bu oda şu bölgede", now[0] ? now : "(yok)", items, ed.project.region_count + 1, &picked))
        LiSave(EdLvSetRoomText("region", picked > 0 ? items[picked] : NULL));
    if (LiButton(L, "li.regions", ed.project.region_count ? "Bölgeleri düzenle…" : "Bölge ekle (zamanla bozulan yer)…")) lo_goto_regions = true;
}
static void LiOtherSide(LiRows* L) {
    char text[300], shown[48];
    LiHeader(L, "ÖTEKİ YÜZ");
    snprintf(text, sizeof(text), "@%s", ed.mirror); // ed.mirror: kimlik, @'siz
    const int base = ed.mirror[0] ? EdFindAsset(text) : -1, twin = EdOtherSideOf(ed.asset);
    if (base >= 0) {
        ShFriendlyName(ed.project.entries[base].id, shown, sizeof(shown));
        snprintf(text, sizeof(text), "Bu oda “%s” odasının aynadaki hâli%s. Dosyada yalnız farklar durur: asıl odada değişen her şey buraya da gelir.", shown,
                 ed.mirror_scene ? " (yalnız görünüşü)" : "");
        LiInfo(L, text);
        if (LiButton(L, "li.osbase", "Asıl odayı aç")) lo_goto_room = base;
        if (LiButton(L, "li.osfree", "Bağımsız odaya çevir")) {
            if (EdOtherSideFree(ed.asset)) LvSetStatus("Artık bağımsız bir oda: asıl odadaki değişiklikler gelmez. Ctrl+Z geri alır.");
            else LvSetStatus(ed.error);
        }
    } else if (twin >= 0) {
        ShFriendlyName(ed.project.entries[twin].id, shown, sizeof(shown));
        snprintf(text, sizeof(text), "Aynadaki hâli: “%s”. Burada değişen her şey oraya da geçer.", shown);
        LiInfo(L, text);
        if (LiButton(L, "li.osgo", "Öteki yüzünü aç")) lo_goto_room = twin;
    } else {
        int hit;
        LiInfo(L, "Odanın sağı solu ters bir ikizi: aynı eşyalar, kendi farkları. Oyuncu aynadan geçince aynı yerin karşılığında durur.");
        if (LiPair(L, "li.osnew", "Yarat (her şeyiyle)", "Yalnız görünüşü", &hit)) {
            const int made = EdOtherSideNew(ed.asset, hit == 1);
            if (made < 0) LvSetStatus(ed.error);
            else LoOtherSideMade(made);
        }
    }
}

// --- Saldirilar ve evreler (sablon paneli) ----------------------------------------------------------------------------------
static struct {
    int asset;
    unsigned revision;
    bool ok;
    EdMoves m;
    char pick[32], error[160]; // acik saldiri
} lmv = {-1};
static int LmvClips(int anim, const char* items[], int cap) { // animasyonun klipleri; items[0] bos: olagan
    static MagAnimSet set;
    static int asset = -1;
    static unsigned revision;
    static bool ok;
    int n = 0;
    if (asset != anim || revision != ed_revision) {
        static char text[EX_BYTES];
        char image[256];
        asset = anim, revision = ed_revision;
        ok = anim >= 0 && MagReadDataText(ed.project.entries[anim].file, text, sizeof(text)) && MagParseAnim(text, &set, image);
    }
    items[n++] = "(olağan)";
    for (int c = 0; ok && c < MAG_ANIM_COUNT + set.custom_count && n < cap; ++c)
        if (EdCheckClip(&set, c)->count > 0) items[n++] = EdCheckClipName(&set, c);
    return n;
}
static bool LiMsRow(LiRows* L, const char* key, const char* label, f32* seconds, int low, int high, int step) {
    int ms = (int)(*seconds * 1000 + 0.5f);
    if (!LiNumber(L, key, 0, label, &ms, low, high, step)) return false;
    *seconds = (f32)ms / 1000.0f;
    return true;
}
static bool LiPxRow(LiRows* L, const char* key, const char* label, f32* v, int low, int high, int step) {
    int n = (int)floorf(*v + 0.5f);
    if (!LiNumber(L, key, 0, label, &n, low, high, step)) return false;
    *v = (f32)n;
    return true;
}
static void LtMoveForm(LiRows* L, int asset, const EdCreature* c, const MagMove* old, bool own) {
    static const char* const shapes[MAG_MOVE_SHAPES] = {"Savurma: önündeki yay", "Daire: çevresi ya da oyuncunun yeri", "Çizgi: ışın, diken, mızrak",
                                                        "Atılma: üstüne koşar", "İşaretsiz: çağırma ya da olay"};
    static const char* clips[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 1];
    static const char* items[200];
    static char refs[200][72];
    MagMove m = *old;
    char name[32], suggest[64], text[160];
    int picked = -1, n, hit;
    bool change = false, go = false;
    strcpy_s(name, sizeof(name), m.name);
    if (LiText(L, "lt.mname", "Adı", name, sizeof(name))) {
        strcpy_s(m.name, sizeof(m.name), name);
        if (EdMoveSet(asset, old->name, &m)) strcpy_s(lmv.pick, sizeof(lmv.pick), name);
        else LvSetStatus(ed.error);
        return;
    }
    if (LiChoice(L, "lt.mshape", "Şekli", shapes[m.shape], shapes, MAG_MOVE_SHAPES, &picked) && picked >= 0 && picked != m.shape) {
        m.shape = picked;
        m.reach = picked == MAG_MOVE_ARC ? 70.0f : 220.0f, m.active = picked == MAG_MOVE_CHARGE ? 0.35f : 0.12f, m.low = 0;
        m.high = picked == MAG_MOVE_NONE ? 600.0f : picked == MAG_MOVE_CIRCLE ? m.radius : m.reach;
        change = true;
    }
    if (m.shape == MAG_MOVE_CIRCLE) {
        if (LiToggle(L, "lt.mplayer", "Oyuncunun durduğu yere", &m.at_player)) m.high = m.at_player ? 400.0f : m.radius, change = true;
        const f32 radius = m.radius;
        if (LiPxRow(L, "lt.mradius", "Yarıçapı (px)", &m.radius, 1, 5000, 10)) {
            if (m.high == radius) m.high = m.radius; // baslama uzakligi elle verilmediyse vurabilecegi yer
            change = true;
        }
    } else if (m.shape != MAG_MOVE_NONE) {
        const f32 reach = m.reach;
        if (LiPxRow(L, "lt.mreach", "Uzunluğu (px)", &m.reach, 1, 5000, 10)) {
            if (m.high == reach) m.high = m.reach;
            change = true;
        }
        if (m.shape == MAG_MOVE_ARC) {
            f32 whole = m.half_angle * 2;
            if (LiPxRow(L, "lt.mangle", "Yayın açısı °", &whole, 5, 360, 5)) m.half_angle = whole * 0.5f, change = true;
        } else
            change |= LiPxRow(L, "lt.mwidth", "Genişliği (px)", &m.width, 1, 2000, 5);
    }
    change |= LiMsRow(L, "lt.mwindup", "Hazırlık (ms; yerde işaret büyür)", &m.windup, 0, 20000, 50);
    change |= LiMsRow(L, "lt.mactive", m.shape == MAG_MOVE_CHARGE ? "Koşma süresi (ms)" : "Vurma süresi (ms)", &m.active, 0, 20000, 10);
    change |= LiMsRow(L, "lt.mrecover", "Sonra durma (ms; oyuncunun fırsatı)", &m.recover, 0, 20000, 50);
    change |= LiMsRow(L, "lt.mcool", "Yeniden kullanma (ms)", &m.cooldown, 0, 600000, 500);
    if (m.shape != MAG_MOVE_NONE) {
        change |= LiNumber(L, "lt.mdamage", 0, "Hasarı (0: yaratığın vuruşu)", &m.damage, 0, 1000000, 1);
        if (ed.project.damage_count) {
            const char* types[MAG_DAMAGE_LIMIT + 1] = {"(yaratığınki)"};
            for (int i = 0; i < ed.project.damage_count; ++i) types[i + 1] = ed.project.damages[i].name;
            picked = -1;
            if (LiChoice(L, "lt.mtype", "Hasar türü", types[m.type >= 0 && m.type <= ed.project.damage_count ? m.type : 0], types, ed.project.damage_count + 1, &picked) && picked >= 0)
                m.type = picked, change = true;
        }
        change |= LiPxRow(L, "lt.mpush", "İtme (px)", &m.push, -2000, 2000, 20);
        change |= LiMsRow(L, "lt.mstun", "Oyuncuyu sersemletme (ms)", &m.stun, 0, 20000, 100);
        change |= LiColor(L, "lt.mcolor", "Yerdeki işaretin rengi", &m.color);
    }
    if (m.shape == MAG_MOVE_CHARGE) change |= LiMsRow(L, "lt.mcrash", "Duvara çarpınca sersemleme (ms)", &m.crash, 0, 20000, 100);
    change |= LiToggle(L, "lt.mtrack", "Hazırlıkta oyuncuyu izlesin", &m.track);
    change |= LiPxRow(L, "lt.mlow", "En az uzaklık (px)", &m.low, 0, 4999, 10);
    change |= LiPxRow(L, "lt.mhigh", "En çok uzaklık (px)", &m.high, 1, 5000, 10);
    if (m.high <= m.low) m.high = m.low + 10;
    if (lmv.m.set.cut_count) {
        static char spans[10][24];
        static const char* span_items[10];
        int at = 0, now = 0, from[10], to[10];
        const int phases = lmv.m.set.cut_count + 1;
        for (int a = 1; a <= phases; ++a)
            for (int b = phases; b >= a; --b) {
                snprintf(spans[at], sizeof(spans[at]), a == 1 && b == phases ? "Hep" : a == b ? "Yalnız %d. evre" : b == phases ? "%d. evreden sonra" : "%d. – %d. evre", a, b);
                from[at] = a, to[at] = b == phases ? MAG_PHASE_LIMIT : b;
                if (m.from == a && (m.to > phases ? phases : m.to) == b) now = at;
                span_items[at] = spans[at], ++at;
            }
        picked = -1;
        if (LiChoice(L, "lt.mphase", "Hangi evrede", spans[now], span_items, at, &picked) && picked >= 0) m.from = from[picked], m.to = to[picked], change = true;
    }
    n = LmvClips(c->anim, clips, MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 1), picked = -1;
    if (LiChoice(L, "lt.mclip", "Klibi", m.clip[0] ? m.clip : clips[0], clips, n, &picked) && picked >= 0) {
        strcpy_s(m.clip, sizeof(m.clip), picked ? clips[picked] : "");
        if (!picked) m.hit = 0;
        change = true;
    }
    if (m.clip[0]) change |= LiNumber(L, "lt.mhit", 0, "Vuruş karesi (0: kendiliğinden)", &m.hit, 0, 64, 1);
    n = LiContent(MAG_CONTENT_TEMPLATE, true, items, refs, 200), picked = -1;
    if (LiChoice(L, "lt.msummon", "Çağırdığı yaratık", m.summon[0] ? m.summon : "(yok)", items, n, &picked)) {
        strcpy_s(m.summon, sizeof(m.summon), LiPicked(items, picked));
        if (m.summon[0] && m.summon_count < 1) m.summon_count = 1;
        change = true;
    }
    if (m.summon[0]) change |= LiNumber(L, "lt.mcount", 0, "En çok kaç tane birden", &m.summon_count, 1, 16, 1);
    LiSuggest(ed.project.entries[asset].id, m.name, suggest, sizeof(suggest));
    change |= LiEvent(L, "lt.mevent", "Vurunca çalışan olay", m.event, sizeof(m.event), suggest, &go);
    if (change && !EdMoveSet(asset, old->name, &m)) LvSetStatus(ed.error);
    LiGo(go, m.event);
    if (change) return;
    if (LiPair(L, "lt.mmove", "↑ Daha önce", "↓ Daha sonra", &hit)) {
        if (!EdMoveShift(asset, old->name, hit ? 1 : -1) && ed.error[0]) LvSetStatus(ed.error);
        return;
    }
    snprintf(text, sizeof(text), own ? "“%s” saldırısını sil" : "“%s” bu yaratıkta olmasın", old->name);
    if (LiButton(L, "lt.mdel", text)) {
        if (EdMoveDelete(asset, old->name)) lmv.pick[0] = 0, LvSetStatus("Saldırı silindi. Ctrl+Z geri alır.");
        else LvSetStatus(ed.error);
    }
}
static void LtMoves(LiRows* L, int asset, const EdCreature* c) {
    static const char* const cut_words[MAG_PHASE_LIMIT] = {"Evresiz", "2 evre", "3 evre", "4 evre"};
    static const char* const icons[MAG_MOVE_SHAPES] = {"yay", "daire", "çizgi", "atılma", "işaretsiz"};
    static const int usual[3][3] = {{50, 0, 0}, {66, 33, 0}, {75, 50, 25}};
    char text[200];
    int picked = -1;
    if (lmv.asset != asset || lmv.revision != ed_revision) {
        if (lmv.asset != asset) lmv.pick[0] = 0;
        lmv.asset = asset, lmv.revision = ed_revision;
        lmv.ok = EdMovesLoad(asset, &lmv.m);
        lmv.revision = ed_revision;
        strcpy_s(lmv.error, sizeof(lmv.error), lmv.ok ? "" : ed.error);
    }
    LiHeader(L, "SALDIRILAR");
    if (!lmv.ok) {
        LiInfo(L, lmv.error);
        return;
    }
    const EdMoves* m = &lmv.m;
    if (!m->set.count) LiInfo(L, "Saldırı eklenmezse yaratık olağan tek vuruşunu yapar.");
    for (int i = 0; i < m->set.count; ++i) {
        const MagMove* o = &m->set.move[i];
        const bool open = !strcmp(lmv.pick, o->name);
        ShRect r = LiNext(L);
        snprintf(text, sizeof(text), "%s %s · %s%s", open ? "▾" : "▸", o->name, icons[o->shape], m->own[i] ? "" : " · tabandan");
        if (LiShown(L, r)) {
            ShFieldSeen(ShId("lt.move", i), r);
            if (LoRowButton(ShId("lt.move", i), r, text, open)) strcpy_s(lmv.pick, sizeof(lmv.pick), open ? "" : o->name);
        }
        if (open && !strcmp(lmv.pick, o->name)) {
            const MagMove copy = *o;
            LtMoveForm(L, asset, c, &copy, m->own[i]);
            if (lmv.revision != ed_revision) return;
        }
    }
    const char* presets[ED_MOVE_PRESETS];
    for (int i = 0; i < ED_MOVE_PRESETS; ++i) presets[i] = ed_move_presets[i].label;
    if (m->set.count < MAG_MOVE_LIMIT && LiChoice(L, "lt.moveadd", "+ Saldırı ekle", "(seç)", presets, ED_MOVE_PRESETS, &picked) && picked >= 0) {
        if (!EdMoveAdd(asset, picked, lmv.pick, sizeof(lmv.pick))) LvSetStatus(ed.error);
        else LvSetStatus("Saldırı eklendi: yukarıdan aşağıya sırayla dener, uzaklığı uygun olanı yapar.");
        return;
    }
    if (m->set.count) LiInfo(L, "Sırayla dener: evresi, uzaklığı ve beklemesi uygun olan ilk saldırı yapılır; sonra bir alttan devam eder.");
    LiHeader(L, "EVRELER");
    picked = -1;
    const int cuts = m->set.cut_count;
    if (LiChoice(L, "lt.phases", "Can azaldıkça", cut_words[cuts], cut_words, MAG_PHASE_LIMIT, &picked) && picked >= 0 && picked != cuts) {
        if (!EdPhaseCuts(asset, picked ? usual[picked - 1] : NULL, picked)) LvSetStatus(ed.error);
        return;
    }
    if (!cuts) return;
    static const char* clips[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 1];
    static const char* items[200];
    static char refs[200][72];
    const int clip_count = LmvClips(c->anim, clips, MAG_ANIM_COUNT + MAG_ANIM_CUSTOM + 1), sounds = LiContent(MAG_CONTENT_SOUND, true, items, refs, 200);
    for (int i = 0; i <= cuts; ++i) {
        static const char* const keys[MAG_PHASE_LIMIT][4] = {{"lt.pclip0", "lt.pevent0", "lt.pmusic0", ""}, {"lt.pclip1", "lt.pevent1", "lt.pmusic1", ""},
                                                             {"lt.pclip2", "lt.pevent2", "lt.pmusic2", ""}, {"lt.pclip3", "lt.pevent3", "lt.pmusic3", ""}};
        MagPhaseDef p = m->set.phase[i];
        bool change = false, go = false;
        if (i) {
            int cut[MAG_PHASE_LIMIT - 1];
            memcpy(cut, m->set.cut, sizeof(cut));
            snprintf(text, sizeof(text), "%d. evre: can %% kaça inince", i + 1);
            if (LiNumber(L, "lt.pcut", i, text, &cut[i - 1], i < cuts ? cut[i] + 1 : 1, i > 1 ? cut[i - 2] - 1 : 99, 5)) {
                if (!EdPhaseCuts(asset, cut, cuts)) LvSetStatus(ed.error);
                return;
            }
        } else
            LiInfo(L, "1. evre: canı doluyken");
        change |= LiNumber(L, "lt.pspeed", i, "Hızı %", &p.speed, 0, 1000, 10);
        change |= LiNumber(L, "lt.pdamage", i, "Hasarı %", &p.damage, 0, 1000, 10);
        change |= LiNumber(L, "lt.prate", i, "Saldırı sıklığı %", &p.rate, 10, 1000, 10);
        if (i) {
            char suggest[64], what[16];
            int ms = (int)(p.time * 1000 + 0.5f);
            if (LiNumber(L, "lt.ptime", i, "Geçişte durma (ms; hasar almaz)", &ms, 0, 20000, 100)) p.time = (f32)ms / 1000.0f, change = true;
            picked = -1;
            if (LiChoice(L, keys[i][0], "Geçiş klibi", p.clip[0] ? p.clip : "(yok)", clips, clip_count, &picked) && picked >= 0)
                strcpy_s(p.clip, sizeof(p.clip), picked ? clips[picked] : ""), change = true;
            snprintf(what, sizeof(what), "Evre%d", i + 1);
            LiSuggest(ed.project.entries[asset].id, what, suggest, sizeof(suggest));
            change |= LiEvent(L, keys[i][1], "Geçince çalışan olay", p.event, sizeof(p.event), suggest, &go);
            picked = -1;
            if (LiChoice(L, keys[i][2], "Müziği", p.music[0] ? p.music : "(değişmez)", items, sounds, &picked))
                strcpy_s(p.music, sizeof(p.music), LiPicked(items, picked)), change = true;
        }
        if (change && !EdPhaseSet(asset, i, &p)) LvSetStatus(ed.error);
        LiGo(go, p.event);
        if (change) return;
    }
}
