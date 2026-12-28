// Yaratiklar ve sablonlar seviye tuvalinde (23 Aralik 2026, kullanici istegi: "dusmanin boyutunu ayarlayamiyoruz; ekranda
// gordugum her seyi duzenleyebileyim; sablona tiklayinca sablona ozel duzenleme"). Gorunum motorun cozdugu sablondan gelir
// (MagSpawnResolve): bekleme karesi, yoksa tek resim, yoksa renkli govde; boy (scale) oyundaki gibi kutuyu da buyutur
// (alt orta sabit). Boy ve alanlar yaratikta fark ("alan=deger"), sablonda dosyanin satiridir. Sonuclar belge degisince
// (ed_revision) bir kez hesaplanir.
typedef struct {
    bool ok; // sablon cozuldu
    int kind; // 0 nesne, 1 dusman, 2 alan
    f32 w, d, height; // %100 boyda ayak kutusu (dusman 30 x 8) ve ustundeki govde
    f32 scale;
    int layer;
    u32 color;
    f32 rotation; // yalniz nesne (motor dusmani dondurmez)
    bool flip;
    int behavior; // 0 yok (dusman: hep saldirir), 1 devriye (bx, by), 2 bekci (bx yaricap), 3 yaninda yurur (bx uzaklik)
    f32 bx, by;
    int anim; // animasyon (proje icerigi) ya da -1
    bool drawn; // resim var: st karesi, kx/ky kare pikseli basina dunya pikseli (%100 boyda)
    EdStand st;
    f32 kx, ky;
    int palette; // cizimin paleti (28.4)
} EdCreature;
static EdCreature ed_creatures[ED_SPAWN_LIMIT]; // ed_spawns ile ayni sira
static MagWallLook ed_creature_walls;

// Animasyonun (ya da gorselin) duran karesi: proje icerigi basina bir kez okunur.
typedef struct {
    int asset, width, height, scale;
    bool drawn, native;
    EdStand st;
} EdFigure;
enum { ED_FIGURES = 48 };
static EdFigure ed_figures[ED_FIGURES];
static int ed_figure_count, ed_figure_next;
static const EdFigure* EdFigureOf(int asset) {
    static unsigned revision = 0xFFFFFFFFu;
    if (revision != ed_revision) revision = ed_revision, ed_figure_count = ed_figure_next = 0;
    for (int i = 0; i < ed_figure_count; ++i)
        if (ed_figures[i].asset == asset) return &ed_figures[i];
    EdFigure* f = &ed_figures[ed_figure_next];
    ed_figure_next = (ed_figure_next + 1) % ED_FIGURES;
    if (ed_figure_count < ED_FIGURES) ++ed_figure_count;
    memset(f, 0, sizeof(*f));
    f->asset = asset;
    const MagContent* e = &ed.project.entries[asset];
    if (e->type == MAG_CONTENT_IMAGE) { // tek resim: alt orta ayak noktasi
        const MagImage* im = MagImageAt(MagLoadImage(e->file));
        if (!im || im->width < 1 || im->height < 1) return f;
        f->st = (EdStand){MagLoadImage(e->file), 0, 0, im->width, im->height, 0, 0, im->width, im->height, (f32)im->width * 0.5f, (f32)im->height};
        f->drawn = true;
        return f;
    }
    static MagAnimSet set; // buyuk
    static char text[EX_BYTES];
    char sheet[256];
    if (!MagReadDataText(e->file, text, sizeof(text)) || !MagParseAnim(text, &set, sheet)) return f;
    f->width = set.width, f->height = set.height, f->scale = set.scale, f->native = set.native;
    f->drawn = EdStandOf(&set, sheet, &f->st);
    return f;
}
// Cozulmus sablondan gorunum.
static void EdCreatureFrom(const MagTemplate* t, EdCreature* c) {
    memset(c, 0, sizeof(*c));
    c->ok = true;
    c->kind = t->kind;
    c->w = t->kind == 1 ? 30 : t->w, c->d = t->kind == 1 ? 8 : t->d;
    c->height = t->kind == 1 ? (t->set[HEIGHT] ? t->value[HEIGHT] : 32) : 0;
    c->scale = t->set[SCALE] && t->value[SCALE] >= 0.25f && t->value[SCALE] <= 8 ? t->value[SCALE] : 1;
    c->layer = t->set[LAYER] ? (int)t->value[LAYER] : 0;
    c->color = t->set[COLOR] ? (u32)t->value[COLOR] : t->kind == 1 ? MagEnemyColor(MAG_ENEMY_COLOR, t->set[BOSS] || t->set[BOSS_STYLE]) : 0xC8A050;
    c->behavior = t->behavior, c->bx = t->bx, c->by = t->by;
    if (t->kind == 0) c->rotation = t->set[ROTATION] ? t->value[ROTATION] : 0, c->flip = t->set[FLIP] && t->value[FLIP] != 0;
    c->palette = t->set[PALETTE] ? (int)t->value[PALETTE] : 0;
    c->anim = -1;
    int asset = -1;
    if (t->set[ANIMATION]) {
        const char* file = MagContentFileAt(MAG_CONTENT_ANIMATION, (int)t->value[ANIMATION]);
        asset = c->anim = file ? EdFindAsset(file) : -1;
    }
    const EdFigure* f = asset >= 0 ? EdFigureOf(asset) : NULL;
    if (f && f->drawn) {
        static MagAnimSet set; // yalniz olcek alanlari kullanilir
        set.width = f->width, set.height = f->height, set.scale = f->scale, set.native = f->native;
        MagPoseScale(&set, c->w, c->height + c->d, &c->kx, &c->ky);
        c->st = f->st, c->drawn = true;
        return;
    }
    if (!t->set[SPRITE]) return;
    const char* file = MagContentFileAt(MAG_CONTENT_IMAGE, (int)t->value[SPRITE]);
    asset = file ? EdFindAsset(file) : -1;
    f = asset >= 0 ? EdFigureOf(asset) : NULL;
    if (f && f->drawn) c->st = f->st, c->kx = c->ky = (f32)mag_pixel_scale, c->drawn = true;
}
// Odadaki yaratiklarin gorunumu (ed_spawns sirasiyla). Oda kaydi 'set ad scale X' ve 'layer ad ...' sablonun ustune yazar.
static const EdCreature* EdCreatureOf(int index) {
    static unsigned revision = 0xFFFFFFFFu;
    static int asset = -1, count = -1, pixel = 0;
    if (index < 0 || index >= ed_spawn_count) return NULL;
    if (revision != ed_revision || asset != ed.asset || count != ed_spawn_count || pixel != mag_pixel_scale) {
        revision = ed_revision, asset = ed.asset, count = ed_spawn_count, pixel = mag_pixel_scale;
        ed_creature_walls = EdWallLook();
        for (int i = 0; i < ed_spawn_count; ++i) {
            MagTemplate t;
            EdCreature* c = &ed_creatures[i];
            if (!EdSpawnTemplateOf(&ed_spawns[i], &t)) { // sablon okunamadi: isaret kutusu
                *c = (EdCreature){.kind = 0, .w = (f32)ed_spawns[i].w, .d = (f32)ed_spawns[i].d, .scale = 1, .color = 0xE06C75, .anim = -1};
                continue;
            }
            EdCreatureFrom(&t, c);
            f32 s = EdLvPropValue(ed_spawns[i].name, "scale", 0);
            if (s >= 0.25f && s <= 8) c->scale = s;
            c->palette = (int)EdLvPropValue(ed_spawns[i].name, "palette", (f32)c->palette);
            int layer = EdLayerOf(ed.extras, ed_spawns[i].name);
            if (layer) c->layer = layer;
        }
    }
    return &ed_creatures[index];
}
// Sablonun kendi gorunumu (farksiz).
static const EdCreature* EdTemplateCreature(int template_asset) {
    static EdCreature c;
    static unsigned revision = 0xFFFFFFFFu;
    static int asset = -1;
    if (revision == ed_revision && asset == template_asset) return &c;
    revision = ed_revision, asset = template_asset;
    EdSpawn s = {0};
    sprintf_s(s.ref, 64, "@%s", ed.project.entries[template_asset].id);
    MagTemplate t;
    if (EdSpawnTemplateOf(&s, &t))
        EdCreatureFrom(&t, &c);
    else
        c = (EdCreature){.w = 40, .d = 30, .scale = 1, .color = 0xE06C75, .anim = -1};
    return &c;
}
// Ayak kutusu dunyada (motor: MagPropScale; alt orta sabit, buyuyen kutu duvardan iceri kayar). (x, y) oda kaydindaki yer.
static void EdCreatureBox(const EdCreature* c, f32 scale, f32 x, f32 y, f32* bx, f32* by, f32* bw, f32* bd) {
    f32 oy = c->kind == 1 ? y + 32 : y;
    *bw = c->w * scale, *bd = c->d * scale;
    *bx = x + (c->w - *bw) * 0.5f, *by = oy + c->d - *bd;
    if (scale == 1) return;
    const MagWallLook* l = &ed_creature_walls;
    *bx = fmaxf(l->side, fminf(*bx, (f32)ed.doc.width - l->side - *bw));
    *by = fmaxf(l->top, fminf(*by, (f32)ed.doc.height - l->bottom - *bd));
}
// Gorunen dikdortgen: resmin dolu pikselleri; resim yoksa dusmanda govde, nesne/alanda kutu.
static void EdCreatureRect(const EdCreature* c, f32 scale, f32 x, f32 y, f32* rx, f32* ry, f32* rw, f32* rh) {
    f32 bx, by, bw, bd;
    EdCreatureBox(c, scale, x, y, &bx, &by, &bw, &bd);
    *rx = bx, *ry = by - c->height * scale, *rw = bw, *rh = bd + c->height * scale;
    if (!c->drawn) return;
    const EdStand* s = &c->st;
    *rx = bx + bw * 0.5f + ((f32)s->x0 - s->px) * c->kx * scale;
    *ry = by + bd + ((f32)s->y0 - s->py) * c->ky * scale;
    *rw = (f32)(s->x1 - s->x0) * c->kx * scale;
    *rh = (f32)(s->y1 - s->y0) * c->ky * scale;
}
// Dunya noktasi yaratigin ustunde mi: ayak kutusu, cizimin dolu pikseli ya da renkli govde.
static bool EdCreatureAt(const EdCreature* c, f32 x, f32 y, f32 wx, f32 wy) {
    f32 bx, by, bw, bd, rx, ry, rw, rh;
    EdCreatureBox(c, c->scale, x, y, &bx, &by, &bw, &bd);
    if (wx >= bx && wy >= by && wx < bx + bw && wy < by + bd) return true;
    EdCreatureRect(c, c->scale, x, y, &rx, &ry, &rw, &rh);
    if (!c->drawn) return wx >= rx && wy >= ry && wx < rx + rw && wy < ry + rh;
    return EdStandAt(&c->st, (int)floorf((wx - bx - bw * 0.5f) / (c->kx * c->scale) + c->st.px),
                     (int)floorf((wy - by - bd) / (c->ky * c->scale) + c->st.py));
}
static int EdCreaturePercent(const EdCreature* c) {
    return (int)floorf(c->scale * 100 + 0.5f);
}

// --- Yazma ----------------------------------------------------------------------------------------------------------
// Yaratigin alani: sablondakiyle ayni deger fark olarak yazilmaz (ayni alanin eski farki kalkar).
static bool EdSpawnChange(EdSpawn* s, const char* key, const char* value) {
    static EdTplView v;
    bool same = !value[0];
    if (!same && EdTemplateView(s->ref, NULL, &v))
        for (int k = 0; k < v.count; ++k) same = same || (!strcmp(v.f[k].key, key) && !strcmp(v.f[k].value, value));
    if (!same) return EdSpawnPut(s, key, value);
    for (int k = 0; k < s->over; ++k)
        if (!strcmp(EdTplSlot(s->key[k]), EdTplSlot(key))) {
            char old[24];
            strcpy_s(old, sizeof(old), s->key[k]);
            return EdSpawnPut(s, old, "");
        }
    return true;
}
static bool EdSpawnSet(int index, const char* key, const char* value) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Yaratık seç.");
    EdSpawn s = ed_spawns[index];
    return EdSpawnChange(&s, key, value) && EdSetSpawn(index, &s);
}
static void EdPercentText(int percent, char* out, size_t cap) {
    snprintf(out, cap, "%g", (double)percent / 100.0);
}
// Yaratigin boyu (%25..%800): fark olarak yazilir, sablonunkiyle ayniysa fark kalkar.
static bool EdSetSpawnSize(int index, int percent) {
    if (percent < 25 || percent > 800) return EdFail("Boy %25 ile %800 arasında olmalı.");
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Yaratık seç.");
    int asset = EdFindAsset(ed_spawns[index].ref);
    if (asset < 0) return EdFail("Yaratığın şablonu projede yok.");
    if (EdLvPropValue(ed_spawns[index].name, "scale", 0) > 0 && !EdLvSetPropValue(ed_spawns[index].name, "scale", 0, 0))
        return false; // eski 'set ad scale' kaydi farkin ustune yazardi
    char v[16];
    EdPercentText(percent, v, sizeof(v));
    return EdSpawnOverride(index, "scale", percent == EdCreaturePercent(EdTemplateCreature(asset)) ? "" : v);
}
static bool EdSetTemplateSize(int asset, int percent) {
    if (percent < 25 || percent > 800) return EdFail("Boy %25 ile %800 arasında olmalı.");
    char v[16], base[64] = "";
    EdPercentText(percent, v, sizeof(v));
    static EdTplView view;
    sprintf_s(base, sizeof(base), "@%s", ed.project.entries[asset].id);
    if (percent == 100 && EdTemplateView(base, NULL, &view) && !view.base[0]) v[0] = 0; // %100 varsayilan: satir gerekmez
    return EdTemplateSet(asset, "scale", v);
}
// Bu yaratigin farklari ayni sablondan gelen butun yaratiklara (acik odada, tek Geri al adimi). Donus: degisen sayisi ya da -1.
static int EdSpawnApplyAll(int index) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Yaratık seç.") ? 0 : -1;
    static char text[2][ED_EXTRAS_BYTES];
    const EdSpawn* from = &ed_spawns[index];
    int at = 0, n = 0;
    strcpy_s(text[0], ED_EXTRAS_BYTES, ed.extras);
    for (int i = 0; i < ed_spawn_count; ++i) {
        if (i == index || strcmp(ed_spawns[i].ref, from->ref)) continue;
        EdSpawn s = ed_spawns[i];
        char line[512], old[512];
        s.over = from->over;
        memcpy(s.key, from->key, sizeof(s.key));
        memcpy(s.value, from->value, sizeof(s.value));
        if (!EdSpawnLine(&s, line, sizeof(line)) || !EdSpawnLine(&ed_spawns[i], old, sizeof(old))) return EdFail(ed_spawn_full) ? 0 : -1;
        if (!strcmp(line, old)) continue;
        if (!EdRewrite(text[at], s.row, line, NULL, NULL, NULL, NULL, text[1 - at], ED_EXTRAS_BYTES)) return -1;
        at = 1 - at, ++n;
    }
    if (n && !EdCommitExtras(text[at])) return -1;
    EdStructureRefresh();
    return n;
}
// Farklar sablona yazilir (sablonu kullanan her oda) ve bu yaratiktan kalkar.
static bool EdSpawnToTemplate(int index) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Yaratık seç.");
    EdSpawn s = ed_spawns[index];
    int asset = EdFindAsset(s.ref);
    if (asset < 0) return EdFail("Yaratığın şablonu projede yok.");
    if (!s.over) return EdFail("Bu yaratığın farkı yok: şablonla aynı.");
    static char text[2][ED_TEMPLATE_BYTES];
    int at = 0;
    if (!EdTemplateDisk(asset, text[0], ED_TEMPLATE_BYTES)) return EdFail("Şablon dosyası okunamadı.");
    for (int k = 0; k < s.over; ++k, at = 1 - at)
        if (!EdTplSetText(text[at], s.key[k], s.value[k], text[1 - at], ED_TEMPLATE_BYTES)) return false;
    if (!EdTemplateWrite(asset, text[at])) return false;
    s.over = 0;
    return EdSetSpawn(index, &s);
}
// Sablonu kullanan yaratiklar: butun odalarda (acik belgede kaydedilmemis hali). rooms: kac odada.
static int EdTemplateUsers(int asset, int* rooms) {
    static unsigned revision = 0xFFFFFFFFu;
    static int last = -1, total, in_rooms;
    if (revision != ed_revision || last != asset) {
        revision = ed_revision, last = asset, total = in_rooms = 0;
        static char text[ED_TEXT_BYTES];
        char ref[72];
        sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
        size_t len = strlen(ref);
        for (int i = 0; i < ed.project.count; ++i) {
            if (ed.project.entries[i].type != MAG_CONTENT_ROOM || !EdRoomText(i, text, sizeof(text))) continue;
            int here = 0;
            for (const char* p = text; *p;) {
                const char* end = strchr(p, '\n');
                if (!end) end = p + strlen(p);
                if (!strncmp(p, "spawn ", 6))
                    for (const char* q = p; (q = strstr(q, ref)) != NULL && q < end; ++q)
                        if (q[-1] == ' ' && (q[len] == ' ' || q[len] == '\r' || q[len] == '\n' || !q[len])) {
                            ++here;
                            break;
                        }
                p = *end ? end + 1 : end;
            }
            total += here, in_rooms += here > 0;
        }
    }
    if (rooms) *rooms = in_rooms;
    return total;
}

// --- Oyun bu yaratikla odayi acar mi (Enemy, MagSpawnWith ile ayni kurallar)? NULL: sorun yok. ----------------------
// 'set ad ozellik deger' kaydi row satirindan once mi (motor kayitlari sirayla uygular)?
static f32 EdPropValueBefore(const char* name, const char* property, f32 fallback, int row) {
    int r = 0;
    f32 value = fallback;
    for (const char* p = ed.extras; *p && r < row; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line) && !strncmp(p, "set", 3)) {
            memcpy(line, p, len);
            line[len] = 0;
            if (EdWords(line, copy, sizeof(copy), w) == 4 && !strcmp(w[1], name) && !strcmp(w[2], property)) value = (f32)atof(w[3]);
        }
        if (!end) break;
        p = end + 1;
    }
    return value;
}
static const char* EdSpawnProblemNow(int index) {
    const EdCreature* c = EdCreatureOf(index);
    if (!c) return NULL;
    const EdSpawn* s = &ed_spawns[index];
    static char text[240];
    if (!c->ok) {
        MagTemplate t;
        (void)EdSpawnTemplateOf(s, &t);
        snprintf(text, sizeof(text), "Şablon okunamadı: oyun bu odayı açmaz. %.120s", MagEventError());
        return text;
    }
    f32 x = (f32)s->x, y = (f32)s->y;
    if (c->kind != 1) {
        if (x + c->w > (f32)ed.doc.width || y + c->d > (f32)ed.doc.height) return "Kutusu odanın dışına taşıyor: oyun bu odayı açmaz.";
        return NULL;
    }
    const MagWallLook* l = &ed_creature_walls;
    if (x < l->side || y < l->top || x + 30 > (f32)ed.doc.width - l->side || y + 40 > (f32)ed.doc.height - l->bottom)
        return "Duvarın içinde: oyun bu odayı açmaz. İçeri taşı.";
    for (int i = 0; i < ed.doc.count; ++i) {
        const MagLayoutProp* q = &ed.doc.props[i];
        f32 bx, by, bw, bd;
        EdLvPropBox(i, &bx, &by, &bw, &bd);
        if (!Overlap(x, y + 32, 30, 8, (f32)q->x, (f32)q->y, (f32)q->w, (f32)q->d) && !Overlap(x, y + 32, 30, 8, bx, by, bw, bd)) continue;
        int group = (int)EdPropValueBefore(q->name, "group", GROUP_WORLD, s->row);
        if (group == GROUP_DECOR || group == GROUP_TRIGGER) continue;
        f32 k = EdPropValueBefore(q->name, "scale", 1, s->row), w = (f32)q->w * k, d = (f32)q->d * k;
        if (!Overlap(x, y + 32, 30, 8, (f32)q->x + ((f32)q->w - w) * 0.5f, (f32)(q->y + q->d) - d, w, d)) continue;
        snprintf(text, sizeof(text), "Ayağı “%s” nesnesinin kutusunda: oyun bu odayı açmaz. Birini taşı.", q->name);
        return text;
    }
    for (int i = 0; i < ed_spawn_count; ++i) { // once yerlesen yaratiklar
        const EdCreature* o = &ed_creatures[i];
        if (i == index || ed_spawns[i].row > s->row || o->kind == 2) continue;
        f32 bx, by, bw, bd;
        EdCreatureBox(o, o->scale, (f32)ed_spawns[i].x, (f32)ed_spawns[i].y, &bx, &by, &bw, &bd);
        if (!Overlap(x, y + 32, 30, 8, bx, by, bw, bd)) continue;
        snprintf(text, sizeof(text), "“%s” ile üst üste: oyun bu odayı açmaz. Birini taşı.", ed_spawns[i].name);
        return text;
    }
    f32 body = EdPlayerView()->body;
    if (Overlap(x, y + 32, 30, 8, (f32)ed.doc.x, (f32)ed.doc.y + 32 * body, 30 * body, 8 * body))
        return "Oyuncunun başladığı yerde: oyun bu odayı açmaz. Yaratığı ya da oyuncuyu taşı.";
    if (c->behavior == 1) { // devriye ucu duvarda: motor devriyeyi kurmaz, yaratik hep saldirir
        f32 bx, by, bw, bd;
        EdCreatureBox(c, c->scale, x, y, &bx, &by, &bw, &bd);
        bx += c->bx, by += c->by;
        if (bx < l->side || by < l->top + c->height * c->scale || bx + bw > (f32)ed.doc.width - l->side || by + bd > (f32)ed.doc.height - l->bottom)
            return "Devriyenin ucu duvarda: devriye çalışmaz. Ucu içeri sürükle.";
    }
    return NULL;
}
// Butun yaratiklarin sorunu, belge degisince bir kez (tuvalde kirmizi cerceve, panelde aciklama).
static const char* EdSpawnProblem(int index) {
    static char text[ED_SPAWN_LIMIT][160];
    static unsigned revision = 0xFFFFFFFFu;
    static int asset = -1, count = -1;
    if (index < 0 || index >= ed_spawn_count) return NULL;
    if (revision != ed_revision || asset != ed.asset || count != ed_spawn_count) {
        revision = ed_revision, asset = ed.asset, count = ed_spawn_count;
        for (int i = 0; i < ed_spawn_count; ++i) {
            const char* p = EdSpawnProblemNow(i);
            strncpy_s(text[i], sizeof(text[i]), p ? p : "", _TRUNCATE);
        }
    }
    return text[index][0] ? text[index] : NULL;
}
