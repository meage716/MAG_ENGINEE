// Yaratik ve sablon ozellikleri (23 Aralik 2026, kullanici istegi: "sablona tiklayinca sablona ozel duzenleme yok").
// Ikisi ayni alan satirlarini kullanir: yaratikta degisiklik yalniz o yaratiga yazilir (fark), sablonda dosyaya yazilir ve
// ondan gelen butun yaratiklar degisir. Deger yazilmamissa motorun kullanacagi deger gorunur. "•": sablondan (varyantta
// tabandan) farkli; yanindaki × eski degere doner. Model: editor_creature.c, editor_templates.c.
typedef struct {
    int spawn; // ed_spawns sirasi; -1: sablonun kendisi
    int asset; // sablon (proje icerigi) ya da -1
    const EdTplView* view; // gecerli alanlar
    const EdTplView* below; // farkin altindaki deger: yaratikta sablon, varyantta taban; yoksa NULL
    const EdCreature* c;
} LtForm;
static struct {
    bool more; // Ayrintilar acik
} lt;

static const EdTplField* LtFind(const EdTplView* v, const char* key) {
    for (int k = 0; v && k < v->count; ++k)
        if (!strcmp(v->f[k].key, key)) return &v->f[k];
    return NULL;
}
static bool LtOwn(const LtForm* f, const char* key) { // bu yaratiga / bu varyanta ozel mi
    if (!f->below) return false;
    for (int k = 0; k < f->view->count; ++k)
        if (!strcmp(EdTplSlot(f->view->f[k].key), EdTplSlot(key)) && !strcmp(f->view->f[k].key, key))
            return f->view->f[k].origin == (f->spawn >= 0 ? 2 : 0);
    return false;
}
// Alanin gecerli degeri; oda kaydi "set ad alan N" sablonun ustune yazar (oyunla ayni). Yoksa fallback.
static f32 LtValue(const LtForm* f, const char* key, f32 fallback) {
    const EdTplField* t = LtFind(f->view, key);
    f32 v = t ? (f32)atof(t->value) : fallback;
    return f->spawn >= 0 ? EdLvPropValue(ed_spawns[f->spawn].name, key, v) : v;
}
// Yazar: altindaki degerle ayniysa fark kalkar. value "": alan kapanir (alttan geliyorsa off degeri yazilir).
static void LtSet(const LtForm* f, const char* key, const char* value, const char* off) {
    const EdTplField* base = NULL;
    for (int k = 0; f->below && k < f->below->count; ++k)
        if (!strcmp(EdTplSlot(f->below->f[k].key), EdTplSlot(key))) base = &f->below->f[k];
    const char* put = value[0] ? value : base ? off : "";
    if (base && !strcmp(base->key, key) && !strcmp(base->value, put)) put = "";
    bool ok;
    if (f->spawn >= 0) {
        const char* name = ed_spawns[f->spawn].name;
        f32 none = -123456;
        ok = EdLvPropValue(name, key, none) == none || EdLvSetPropValue(name, key, none, none); // eski 'set' kaydi farki ezerdi
        ok = ok && EdSpawnSet(f->spawn, key, put) && EdLvSave();
    } else
        ok = EdTemplateSet(f->asset, key, put);
    if (!ok) LvSetStatus(ed.error);
}
// Palet penceresinin "burada kullan" dugmesi: yaratik (adiyla) ya da sablon.
static char lt_palette_name[32];
static int lt_palette_template = -1;
static bool LtPaletteUse(int row) {
    char value[12];
    snprintf(value, sizeof(value), "%d", row);
    if (lt_palette_template >= 0) return EdTemplateSet(lt_palette_template, "palette", value);
    for (int i = 0; i < ed_spawn_count; ++i)
        if (!strcmp(ed_spawns[i].name, lt_palette_name)) return EdSpawnSet(i, "palette", value) && EdLvSave();
    return EdFail("Yaratık bulunamadı.");
}
static void LtReset(const LtForm* f, const char* key) {
    LtSet(f, key, "", "");
    if (f->below && LtOwn(f, key) && f->spawn < 0) LvSetStatus("Tabandaki değere döndü.");
}
// Satirin yeri: farkliysa etikete • eklenir ve sagda × (eski degere don) durur.
static bool LtRow(LiRows* L, const LtForm* f, const char* key, const char* label, bool removable, char* text, size_t cap, ShRect* r) {
    bool own = LtOwn(f, key);
    snprintf(text, cap, "%s%s", own ? "• " : "", label);
    *r = LiNext(L);
    if (!LiShown(L, *r)) return false;
    if (own || (removable && LtFind(f->view, key))) {
        f32 b = ShDp(24);
        char id[40];
        snprintf(id, sizeof(id), "lt.x.%s", key);
        ShRect x = {r->x + r->w - b, r->y + ShDp(1), b, r->h - ShDp(2)};
        ShFieldSeen(ShId(id, 0), x);
        ShHint(x, !own ? "Bu satırı kaldır" : f->spawn >= 0 ? "Şablondaki değere dön" : "Tabandaki değere dön");
        if (LoSmallButton(ShId(id, 0), x, "×")) {
            if (own)
                LtReset(f, key);
            else
                LtSet(f, key, "", "");
            return false;
        }
        r->w -= b + ShDp(3);
    }
    return true;
}
static void LtNumber(LiRows* L, const LtForm* f, const char* key, const char* label, f32 fallback, int low, int high, int step) {
    char text[80], value[24], id[40];
    ShRect r;
    if (!LtRow(L, f, key, label, false, text, sizeof(text), &r)) return;
    f32 exact = LtValue(f, key, fallback);
    int v = (int)floorf(exact + 0.5f);
    snprintf(id, sizeof(id), "lt.%s", key);
    if (!ShFieldNumber(ShId(id, 0), r, text, &v, low, high, step)) return;
    snprintf(value, sizeof(value), "%d", v);
    LtSet(f, key, value, value);
}
// Secenekler: words[i] dosyaya yazilan (NULL: alan yok), labels[i] ekranda.
static void LtChoice(LiRows* L, const LtForm* f, const char* key, const char* label, const char* const* words,
                     const char* const* labels, int n, const char* fallback, const char* off) {
    char text[80], id[40], now[64];
    ShRect r;
    if (!LtRow(L, f, key, label, false, text, sizeof(text), &r)) return;
    const EdTplField* t = LtFind(f->view, key);
    strcpy_s(now, sizeof(now), t ? t->value : fallback);
    int at = -1, picked = -1;
    for (int i = 0; i < n; ++i)
        if (!strcmp(words[i] ? words[i] : off, now) || (!words[i] && !now[0])) at = i;
    snprintf(id, sizeof(id), "lt.%s", key);
    if (ShFieldChoice(ShId(id, 0), r, text, at >= 0 ? labels[at] : now, labels, n, &picked) && picked >= 0 && picked < n)
        LtSet(f, key, words[picked] ? words[picked] : "", off);
}
static void LtRef(LiRows* L, const LtForm* f, const char* key, const char* label, int type) {
    static const char* items[200];
    static char refs[200][72];
    char text[80], id[40];
    int n = LiContent(type, true, items, refs, 200), picked = -1;
    const EdTplField* t = LtFind(f->view, key);
    const char* now = t && strcmp(t->value, "none") ? t->value : "";
    f32 keep = L->h;
    ShRect r;
    if (type == MAG_CONTENT_IMAGE) L->h = ShDp(48);
    bool shown = LtRow(L, f, key, label, false, text, sizeof(text), &r);
    L->h = keep;
    if (!shown) return;
    snprintf(id, sizeof(id), "lt.%s", key);
    bool hit = type == MAG_CONTENT_IMAGE ? ShFieldImage(ShId(id, 0), r, text, now, items, n, &picked)
                                         : ShFieldChoice(ShId(id, 0), r, text, now[0] ? now : "(yok)", items, n, &picked);
    if (hit) LtSet(f, key, LiPicked(items, picked), "none");
}
static void LtColor(LiRows* L, const LtForm* f, const char* label) {
    char text[80], value[16];
    ShRect r;
    if (!LtRow(L, f, "color", label, false, text, sizeof(text), &r)) return;
    u32 color = f->c->color;
    if (!ShFieldColor(ShId("lt.color", 0), r, text, &color)) return;
    snprintf(value, sizeof(value), "%06X", color & 0xFFFFFF);
    LtSet(f, "color", value, value);
}
static void LtMs(LiRows* L, const LtForm* f, const char* key, const char* label, int fallback) { // ekranda ms, dosyada saniye
    char text[80], value[24], id[40];
    ShRect r;
    if (!LtRow(L, f, key, label, false, text, sizeof(text), &r)) return;
    int v = (int)floorf(LtValue(f, key, 0) * 1000.0f + 0.5f);
    if (v <= 0) v = fallback;
    snprintf(id, sizeof(id), "lt.%s", key);
    if (!ShFieldNumber(ShId(id, 0), r, text, &v, 50, 60000, 50)) return;
    snprintf(value, sizeof(value), "%g", v / 1000.0);
    LtSet(f, key, value, value);
}
// Projenin statlari ve hasar turu (Eksikler 6): yazilmayan stat notr degerindedir (0; yuzde gorevlilerde 100).
static void LtStats(LiRows* L, const LtForm* f) {
    LiHeader(L, "STATLAR");
    if (ed.project.damage_count) {
        const char *words[MAG_DAMAGE_LIMIT + 1], *labels[MAG_DAMAGE_LIMIT + 1];
        int n = 0;
        for (int i = 0; i < ed.project.damage_count; ++i) words[n] = i ? ed.project.damages[i].name : NULL, labels[n++] = ed.project.damages[i].name;
        LtChoice(L, f, "damage_type", "Vuruşunun türü", words, labels, n, "", ed.project.damages[0].name);
    }
    for (int i = 0; i < ed.project.stat_count; ++i) {
        const MagStatDef* d = &ed.project.stats[i];
        if (d->role == MAG_ROLE_HEALTH || d->role == MAG_ROLE_DAMAGE) continue; // ustte: Cani, Vurusu
        bool percent = d->role == MAG_ROLE_SPEED || d->role == MAG_ROLE_ATTACK_SPEED || d->role == MAG_ROLE_REACH;
        char label[64];
        snprintf(label, sizeof(label), percent ? "%s (%%)" : "%s", d->name);
        LtNumber(L, f, d->name, label, percent ? 100.0f : 0.0f, (int)d->low, (int)d->high, 5);
    }
    if (LiButton(L, "lt.stats", ed.project.stat_count ? "Statları düzenle…" : "Stat ekle (zırh, saldırı hızı…)")) lo_goto_stats = true;
}
static void LtToggle(LiRows* L, const LtForm* f, const char* key, const char* label, bool fallback) {
    char text[80], id[40];
    ShRect r;
    if (!LtRow(L, f, key, label, false, text, sizeof(text), &r)) return;
    bool on = LtValue(f, key, fallback ? 1.0f : 0.0f) != 0;
    snprintf(id, sizeof(id), "lt.%s", key);
    if (ShFieldToggle(ShId(id, 0), r, text, &on)) LtSet(f, key, on ? "1" : "0", on ? "1" : "0");
}
// Boyu: yuzde, altinda oyundaki piksel boyu.
static void LtSize(LiRows* L, const LtForm* f) {
    char text[80], line[200];
    ShRect r;
    int size = EdCreaturePercent(f->c);
    if (LtRow(L, f, "scale", "Boyu %", false, text, sizeof(text), &r) && ShFieldNumber(ShId("lt.scale", 0), r, text, &size, 25, 800, 5)) {
        if (f->spawn >= 0)
            LoSetSpawnSize(size);
        else
            LoSetTemplateSize(f->asset, size);
        return;
    }
    f32 x, y, w, h, bx, by, bw, bd;
    int gw = 960, gh = 540;
    EdCreatureRect(f->c, f->c->scale, 0, 0, &x, &y, &w, &h);
    EdCreatureBox(f->c, f->c->scale, 0, 0, &bx, &by, &bw, &bd);
    (void)EdGameResolution(&gw, &gh);
    if (f->c->kind == 1)
        snprintf(line, sizeof(line), "Oyunda %d px yüksek (ekran %d px); çarpışma kutusu %d × %d.", (int)(h + 0.5f), gh, (int)(bw + 0.5f), (int)(bd + 0.5f));
    else
        snprintf(line, sizeof(line), "Oyunda %d × %d px; kutusu %d × %d.", (int)(w + 0.5f), (int)(h + 0.5f), (int)(bw + 0.5f), (int)(bd + 0.5f));
    LiInfo(L, line);
}
// Hareket davranisi: tek alan (patrol | guard | follow), secince uygun varsayilan degerle gelir.
static void LtBehavior(LiRows* L, const LtForm* f) {
    static const char* keys[4] = {NULL, "patrol", "guard", "follow"};
    static const char* first[4] = {NULL, "160 0", "300", "120"};
    const char* labels[4] = {f->c->kind == 1 ? "Hep saldırır" : "Yerinde durur", "Devriye gezer", "Bekçi: yaklaşanı vurur", "Oyuncunun yanında yürür"};
    int now = f->c->behavior, picked = -1, n = f->c->kind == 1 ? 4 : 2;
    const char* key = now ? keys[now] : LtFind(f->view, "guard") ? "guard" : "patrol";
    char text[80], value[40];
    ShRect r;
    if (now >= n) n = 4;
    if (LtRow(L, f, key, "Hareket", false, text, sizeof(text), &r) &&
        ShFieldChoice(ShId("lt.behavior", 0), r, text, labels[now], labels, n, &picked) && picked >= 0 && picked < n && picked != now) {
        if (picked)
            LtSet(f, keys[picked], first[picked], "");
        else { // kapat: alttan geliyorsa "guard 0" davranisi siler
            bool inherited = false;
            for (int k = 0; f->below && k < f->below->count; ++k) inherited |= !strcmp(EdTplSlot(f->below->f[k].key), "behavior");
            LtSet(f, inherited ? "guard" : key, inherited ? "0" : "", "0");
        }
        return;
    }
    int a = (int)f->c->bx, b = (int)f->c->by;
    if (now == 1) {
        bool change = LiNumber(L, "lt.pdx", 0, "Devriye: sağa/sola (px)", &a, -4000, 4000, 8);
        change |= LiNumber(L, "lt.pdy", 0, "Devriye: aşağı/yukarı (px)", &b, -4000, 4000, 8);
        if (change) snprintf(value, sizeof(value), "%d %d", a, b), LtSet(f, "patrol", value, value);
        if (f->spawn >= 0) LiInfo(L, "Ucunu tuvalde mavi noktadan da sürüklersin.");
    } else if (now == 2 && LiNumber(L, "lt.guardr", 0, "Bekçi yarıçapı (px)", &a, 10, 10000, 20))
        snprintf(value, sizeof(value), "%d", a), LtSet(f, "guard", value, value);
    else if (now == 3 && LiNumber(L, "lt.followd", 0, "Uzaklık (px)", &a, 20, 2000, 20))
        snprintf(value, sizeof(value), "%d", a), LtSet(f, "follow", value, value);
}
// Sablonun ve yaratigin butun alanlari.
static void LtFields(LiRows* L, const LtForm* f) {
    static const char* boss_words[5] = {NULL, "1", "brute", "duelist", "hunter"};
    static const char* boss_labels[5] = {"(değil)", "Boss", "Boss: iri (yavaş, güçlü)", "Boss: düellocu (hızlı)", "Boss: avcı"};
    static const char* side_words[4] = {"0", "1", "2", "3"};
    static const char* side_labels[4] = {"aşağı", "sol", "sağ", "yukarı"};
    static const char* layer_words[3] = {"-1", "0", "1"};
    static const char* layer_labels[3] = {"arka", "normal", "ön"};
    static const char* group_words[4] = {"0", "2", "3", "1"};
    static const char* group_labels[4] = {"engel (geçilmez)", "süs (içinden geçilir)", "tetik", "canlı"};
    const EdTplField* boss = LtFind(f->view, "boss");
    bool enemy = f->c->kind == 1, area = f->c->kind == 2;
    int style = !boss ? -1 : !strcmp(boss->value, "brute") ? 0 : !strcmp(boss->value, "duelist") ? 1 : !strcmp(boss->value, "hunter") ? 2 : -1;
    LiHeader(L, "GÖRÜNÜM");
    if (!area) LtSize(L, f);
    if (enemy) LtRef(L, f, "animation", "Animasyon", MAG_CONTENT_ANIMATION);
    if (!area && f->c->anim < 0) LtRef(L, f, "sprite", enemy ? "Tek resim" : "Görsel", MAG_CONTENT_IMAGE);
    if (!area && (!f->c->drawn || LtFind(f->view, "color"))) LtColor(L, f, "Renk (görsel yokken)");
    if (!enemy) { // kutu
        char text[80], value[40];
        ShRect r;
        int w = (int)f->c->w, d = (int)f->c->d;
        bool change = LtRow(L, f, "size", "Kutu genişliği", false, text, sizeof(text), &r) && ShFieldNumber(ShId("lt.w", 0), r, text, &w, 2, 4000, 4);
        change |= LiNumber(L, "lt.d", 0, "Kutu derinliği", &d, 2, 4000, 4);
        if (change) {
            snprintf(value, sizeof(value), "%d %d", w, d);
            LtSet(f, "size", value, value);
            return;
        }
    }
    if (!area && f->c->drawn && (LtFind(f->view, "palette") || MagPaletteCount(f->c->st.image) > 0))
        LtNumber(L, f, "palette", "Palet (0: kendi renkleri)", 0, 0, MagPaletteCount(f->c->st.image) > 0 ? MagPaletteCount(f->c->st.image) : 255, 1);
    if (!area && f->c->drawn && LiButton(L, "lt.palettes", MagPaletteCount(f->c->st.image) > 0 ? "Paletleri düzenle…" : "Rengini değiştir (palet)…")) {
        strcpy_s(lt_palette_name, sizeof(lt_palette_name), f->spawn >= 0 ? ed_spawns[f->spawn].name : "");
        lt_palette_template = f->spawn >= 0 ? -1 : f->asset;
        (void)ShPaletteOpen(EdPaletteOwner(f->c->st.image), f->c->palette, f->spawn >= 0 ? lt_palette_name : "Şablon", LtPaletteUse);
    }
    if (!area && f->c->drawn) LiRelief(L, EdPaletteOwner(f->c->st.image));
    if (!enemy && !area) {
        LtNumber(L, f, "rotation", "Döndürme °", 0, -180, 180, 15);
        LtToggle(L, f, "flip", "Ayna (yatay)", false);
    }
    if (enemy) LtChoice(L, f, "facing", "İlk bakış yönü", side_words, side_labels, 4, "0", "0");
    if (enemy) {
        static const int health[3] = {400, 220, 280}, damage[3] = {30, 12, 18}, speed[3] = {65, 140, 110}, phase[3] = {50, 35, 60}; // MagSetBossStyle
        LiHeader(L, "DÖVÜŞ");
        LtNumber(L, f, "max_health", "Canı", style >= 0 ? (f32)health[style] : 60, 1, 1000000, 10);
        LtNumber(L, f, "damage", "Vuruşu (hasar)", style >= 0 ? (f32)damage[style] : 10, 1, 1000000, 1);
        LtNumber(L, f, "speed", "Hızı (px/sn)", style >= 0 ? (f32)speed[style] : 80, 0, 1000, 10);
        LtChoice(L, f, "boss", "Boss", boss_words, boss_labels, 5, "", "0");
        if (f->c->ok && boss && strcmp(boss->value, "0")) LtNumber(L, f, "phase_at", "2. evre (can % altında)", style >= 0 ? (f32)phase[style] : 50, 1, 99, 5);
        LtNumber(L, f, "attack_range", "Vuruş menzili (px, 0: gövde boyu)", 0, 0, 5000, 10);
        LtMs(L, f, "attack_windup", "Vuruş öncesi hazırlık (ms)", 700);
        LtMs(L, f, "attack_delay", "İki vuruş arası bekleme (ms)", 1000);
        LtNumber(L, f, "damage_taken", "Aldığı hasar %", 100, 0, 1000, 5);
        LtToggle(L, f, "surrender", "Canı bitince teslim olur (ölmez)", false);
        LtStats(L, f);
        if (f->spawn >= 0 && LiButton(L, "lt.tomoves", "Saldırıları ve evreleri (şablonda)…")) LoSelectTemplate(f->asset, ed_spawns[f->spawn].name);
    }
    if (!area) {
        LiHeader(L, "HAREKET");
        LtBehavior(L, f);
        static const char* mate_words[3] = {"0", "1", "2"};
        static const char* mate_labels[3] = {"değil", "oyuncuyla gelir", "çağrılana kadar bekler"};
        if (enemy) LtChoice(L, f, "companion", "Yoldaş", mate_words, mate_labels, 3, "0", "0");
        if (enemy) LtNumber(L, f, "jump", "Atlayış mesafesi (px, 0: atlamaz)", 0, 0, 1000, 20);
        if (!enemy) LtToggle(L, f, "low", "Alçak engel (atılınca geçilir)", false);
        if (!enemy && f->c->behavior) LtNumber(L, f, "speed", "Hızı (px/sn)", 120, 1, 1000, 10);
    }
    if (LiButton(L, "lt.more", lt.more ? "Ayrıntıları gizle ▾" : "Ayrıntılar (katman, görünürlük, süre…) ▸")) lt.more = !lt.more;
    static const char* known[] = {"kind",     "scale", "animation", "sprite", "color",  "size",    "rotation", "flip",     "facing", "max_health", "damage", "speed", "boss",
                                  "phase_at", "patrol", "guard",    "follow", "layer",  "visible", "height",   "lifetime", "group",  "health", "jump",  "low",
                                  "attack_range", "attack_windup", "attack_delay", "damage_taken", "surrender", "damage_type", "palette", "reflection", "present", "companion"};
    if (lt.more) {
        if (!area) LtChoice(L, f, "layer", "Katman", layer_words, layer_labels, 3, "0", "0");
        LtToggle(L, f, "visible", "Başta görünür", true);
        LtToggle(L, f, "present", "Başta odada (kapalıysa olay getirir)", true);
        if (!area) LtToggle(L, f, "reflection", "Aynada ve suda görünür", true);
        if (!area) LtNumber(L, f, "height", "Gövde yüksekliği (px)", enemy ? 32.0f : 0.0f, 0, 1000, 4);
        LtNumber(L, f, "lifetime", "Kaç saniye kalsın (0: hep)", 0, 0, 3600, 1);
        if (enemy) LtNumber(L, f, "health", "Başlangıç canı", LtValue(f, "max_health", style >= 0 ? 400.0f : 60.0f), 1, 1000000, 10);
        if (!area) LtChoice(L, f, "group", "Çarpışma", group_words, group_labels, 4, enemy ? "1" : "0", enemy ? "1" : "0");
    }
    for (int k = 0; k < f->view->count; ++k) { // ekranda satiri olmayan alan: duz yazi, × ile kaldirilir
        const EdTplField* t = &f->view->f[k];
        bool has = false;
        for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); ++i) has |= !strcmp(t->key, known[i]);
        for (int i = 0; enemy && i < ed.project.stat_count; ++i) has |= !strcmp(t->key, ed.project.stats[i].name);
        if (has) continue;
        char text[80], value[64], key[24];
        ShRect r;
        strcpy_s(value, sizeof(value), t->value), strcpy_s(key, sizeof(key), t->key);
        if (LtRow(L, f, key, key, true, text, sizeof(text), &r) && ShFieldText(ShId("lt.text", k), r, text, value, sizeof(value)))
            LtSet(f, key, value, "");
    }
}

static bool LiPair(LiRows* L, const char* key, const char* a, const char* b, int* hit) { // yan yana iki dugme
    ShRect r = LiNext(L);
    *hit = -1;
    if (!LiShown(L, r)) return false;
    f32 w = (r.w - ShDp(4)) * 0.5f;
    for (int i = 0; i < 2; ++i) {
        ShRect box = {r.x + (f32)i * (w + ShDp(4)), r.y, w, r.h};
        ShFieldSeen(ShId(key, i), box);
        if (LoRowButton(ShId(key, i), box, i ? b : a, false)) *hit = i;
    }
    return *hit >= 0;
}
static void LtMoves(LiRows* L, int asset, const EdCreature* c); // level_living_panel.c
// Kacis yolu (Eksikler 4): oyuncu yaklasinca siradaki duraga kosar; son durakta olay.
static void LiFlee(LiRows* L, int index) {
    char name[32], text[120], suggest[64];
    strcpy_s(name, sizeof(name), ed_spawns[index].name);
    LiHeader(L, "KAÇIŞ");
    EdFlee f = EdLvFlee(name);
    bool on = f.on, go = false;
    if (LiToggle(L, "li.flee", "Oyuncudan kaçar", &on)) {
        LiSave(on ? EdAddBehavior(name, ED_BEH_FLEE) : EdLvSetKeyed("flee", name, NULL));
        return;
    }
    if (!f.on) return;
    bool change = LiNumber(L, "li.fleer", 0, "Kaçma yarıçapı (px)", &f.radius, 10, 10000, 20);
    LiSuggest(name, "Kacti", suggest, sizeof(suggest));
    change |= LiEvent(L, "li.fleedone", "Son durakta", f.done, sizeof(f.done), suggest, &go);
    if (change) LiSave(EdLvSetFlee(name, &f));
    LiGo(go, f.done);
    bool adding = lo.place == LO_PLACE_FLEE;
    if (LiButton(L, "li.fleeadd", adding ? "Durak eklemeyi bitir" : "+ Durak ekle (tuvale tıkla)")) {
        lo.place = adding ? LO_PLACE_NONE : LO_PLACE_FLEE;
        strcpy_s(lo.flee_name, sizeof(lo.flee_name), name);
        LvSetStatus(adding ? "Kaçış yolu hazır." : "Tuvalde sırayla duraklara tıkla. Enter ya da Esc bitirir.");
    }
    int at = lo.corner >= 0 && lo.corner < f.count ? lo.corner : f.count - 1;
    snprintf(text, sizeof(text), "%d. durağı sil", at + 1);
    if (f.count > 1 && LiButton(L, "li.fleedel", text)) {
        for (int i = at; i + 1 < f.count; ++i) f.x[i] = f.x[i + 1], f.y[i] = f.y[i + 1];
        --f.count;
        LiSave(EdLvSetFlee(name, &f));
        return;
    }
    snprintf(text, sizeof(text), "%d durak. Mor noktaları tuvalde sürükle; halka oyuncunun ne kadar yaklaşınca kaçtığı.", f.count);
    LiInfo(L, text);
}
static void LiSpawn(LiRows* L, int index) {
    EdSpawn s = ed_spawns[index];
    const EdCreature* c = EdCreatureOf(index);
    char name[32], text[240];
    int hit;
    strcpy_s(name, sizeof(name), s.name);
    LiHeader(L, "YARATIK");
    const char* problem = EdSpawnProblem(index);
    if (problem) {
        snprintf(text, sizeof(text), "⚠ %s", problem);
        LiInfo(L, text);
    }
    int asset = EdFindAsset(s.ref);
    if (LiPair(L, "li.spawnact", "Şablonu düzenle", "Çoğalt", &hit)) {
        if (hit == 0)
            LoSelectTemplate(asset, s.name);
        else
            LoDuplicate();
        return;
    }
    if (LiText(L, "li.name", "Ad", name, sizeof(name))) {
        LiSave(EdObjectRename(s.name, name));
        return;
    }
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_TEMPLATE, false, items, refs, 200), picked = -1;
    if (LiChoice(L, "li.tpl", "Şablon", s.ref, items, n, &picked)) {
        strcpy_s(s.ref, sizeof(s.ref), items[picked]);
        LiSave(EdSetSpawn(index, &s));
        return;
    }
    int x = s.x, y = s.y;
    bool change = LiNumber(L, "li.x", 0, "X", &x, 0, ed.doc.width, 8);
    change |= LiNumber(L, "li.y", 0, "Y", &y, 0, ed.doc.height, 8);
    if (change) {
        s.x = x;
        s.y = y;
        LiSave(EdSetSpawn(index, &s));
        return;
    }
    static EdTplView view, below;
    if (c->ok && asset >= 0 && EdSpawnView(index, &view) && EdTemplateView(s.ref, NULL, &below)) {
        LtForm f = {index, asset, &view, &below, c};
        unsigned before = ed_revision;
        LtFields(L, &f);
        if (before != ed_revision) return; // siralar ve gorunum yenilensin
    } else
        LiInfo(L, "Alanlar için şablonu düzelt: “Şablonu düzenle”.");
    if (s.over) {
        LiHeader(L, "FARKLAR (• YALNIZ BU YARATIKTA)");
        if (LiButton(L, "li.toall", "Aynı şablondaki hepsine uygula (bu oda)")) {
            int changed = EdSpawnApplyAll(index);
            if (changed < 0 || !EdLvSave())
                LvSetStatus(ed.error);
            else {
                snprintf(text, sizeof(text), "%d yaratık “%s” gibi oldu. Ctrl+Z geri alır.", changed, s.name);
                LvSetStatus(text);
            }
            return;
        }
        if (LiButton(L, "li.totpl", "Şablona yaz (bütün odalar)")) {
            int rooms = 0, users = EdTemplateUsers(asset, &rooms);
            LiSave(EdSpawnToTemplate(index));
            snprintf(text, sizeof(text), "Farklar şablona yazıldı: %d yaratık, %d oda.", users, rooms);
            if (!ed.error[0]) LvSetStatus(text);
            return;
        }
        if (LiButton(L, "li.nodiff", "Farkları sil (şablona dön)")) {
            s.over = 0;
            LiSave(EdSetSpawn(index, &s));
            return;
        }
    }
    if (c->anim >= 0 && LiButton(L, "li.canim", "Animatörde aç")) lo_goto_anim = c->anim;
    LiHeader(L, "OLAYLAR VE DAVRANIŞ");
    LiAddBehavior(L, s.name, NULL);
    LiEventRow(L, "li.ehurt", s.name, "hurt", "Hasar alınca", "Hasar");
    LiEventRow(L, "li.edeath", s.name, "death", "Ölünce", "Olum");
    if (LtFind(&view, "surrender") && atof(LtFind(&view, "surrender")->value)) LiEventRow(L, "li.esurr", s.name, "surrender", "Teslim olunca", "Teslim");
    LiEventRow(L, "li.earr", s.name, "arrive", "Varınca", "Var");
    LiHeader(L, "KOVALAMA");
    EdChase chase = EdLvChase(s.name);
    bool go_done = false, go_caught = false;
    static const char* areas[ED_AREA_LIMIT + 1];
    bool cc = LiToggle(L, "li.chase", "Kovalar", &chase.on);
    if (cc && chase.on && !chase.trigger[0] && ed_area_count) strcpy_s(chase.trigger, sizeof(chase.trigger), ed_areas[0].name);
    if (chase.on) {
        int a = LiAreas(areas, ED_AREA_LIMIT + 1, false);
        if (!a) LiInfo(L, "Kovalama için önce bir alan yerleştir (tetik).");
        if (a && LiChoice(L, "li.ctrig", "Tetik alanı", chase.trigger[0] ? chase.trigger : "(seç)", areas, a, &picked)) {
            strcpy_s(chase.trigger, sizeof(chase.trigger), areas[picked]);
            cc = true;
        }
        a = LiAreas(areas, ED_AREA_LIMIT + 1, true);
        if (LiChoice(L, "li.cesc", "Kaçış alanı", chase.escape[0] ? chase.escape : "(yok)", areas, a, &picked)) {
            strcpy_s(chase.escape, sizeof(chase.escape), LiPicked(areas, picked));
            cc = true;
        }
        cc |= LiNumber(L, "li.ctime", 0, "Süre (sn, 0 sınırsız)", &chase.time, 0, 3600, 5);
        char s1[64], s2[64];
        LiSuggest(s.name, "Kurtuldu", s1, sizeof(s1));
        LiSuggest(s.name, "Yakaladi", s2, sizeof(s2));
        cc |= LiEvent(L, "li.cdone", "Kurtulunca", chase.done, sizeof(chase.done), s1, &go_done);
        cc |= LiEvent(L, "li.ccaught", "Yakalanınca", chase.caught, sizeof(chase.caught), s2, &go_caught);
    }
    if (cc) LiSave(EdLvSetChase(s.name, &chase));
    LiGo(go_done, chase.done);
    LiGo(go_caught, chase.caught);
    if (c->kind == 1) LiFlee(L, index);
    if (c->kind == 1) LiArena(L, s.name);
    if (c->kind == 2) LiMirror(L, s.name);
    LiWhen(L, s.name);
    LiLight(L, s.name);
}
// Sablonun oyundaki gorunumu, kutuya sigdirilmis (buyurken en cok 2 kat).
static void LtPreview(LiRows* L, const EdCreature* c) {
    static GameOffscreenBuffer view;
    f32 keep = L->h;
    L->h = ShDp(120);
    ShRect r = LiNext(L);
    L->h = keep;
    int w = (int)r.w, h = (int)r.h;
    if (!LiShown(L, r) || !LvBuffer(&view, w, h)) return;
    f32 rx, ry, rw, rh, bx, by, bw, bd;
    EdCreatureRect(c, c->scale, 0, 0, &rx, &ry, &rw, &rh);
    EdCreatureBox(c, c->scale, 0, 0, &bx, &by, &bw, &bd);
    f32 x0 = fminf(rx, bx), y0 = fminf(ry, by), x1 = fmaxf(rx + rw, bx + bw), y1 = fmaxf(ry + rh, by + bd);
    f32 z = fminf(((f32)w - 16) / fmaxf(1, x1 - x0), ((f32)h - 16) / fmaxf(1, y1 - y0));
    z = z > 2 ? 2 : z >= 1 ? floorf(z) : z;
    f32 ox = ((f32)w - (x1 - x0) * z) * 0.5f - x0 * z, oy = (f32)h - 8 - y1 * z;
    GameOffscreenBuffer* old = mag_buffer;
    mag_buffer = &view;
    MagImageTarget(&view);
    Rect(0, 0, (f32)w, (f32)h, shu.theme.bg);
    if (c->kind == 2)
        Rect(bx * z + ox, by * z + oy, bw * z, bd * z, 0x2D5F64);
    else if (c->drawn) {
        const EdStand* st = &c->st;
        f32 cx = (bx + bw * 0.5f) * z + ox, feet = (by + bd) * z + oy, kx = c->kx * c->scale * z, ky = c->ky * c->scale * z;
        mag_image_area = true; // panel onizlemesi: kucultulurken cizgiler kopmasin
        mag_image_palette = c->palette;
        MagDrawImageTransformed(st->image, st->sx, st->sy, st->fw, st->fh, st->px, st->py, cx, feet, c->rotation, kx, ky, c->flip);
        mag_image_area = false;
        mag_image_palette = 0;
    } else {
        Rect(rx * z + ox, ry * z + oy, rw * z, rh * z, c->color);
        if (c->kind == 1) Rect((rx + 5 * c->scale) * z + ox, (ry + 6 * c->scale) * z + oy, (rw - 10 * c->scale) * z, 7 * c->scale * z, 0x20272F);
    }
    mag_buffer = old;
    MagImageTarget(old);
    ShBlitClip(&view, r, r);
}
// Sablonun paneli: listede tiklayinca, yaratikta cift tik ya da "Sablonu duzenle" ile acilir.
static void LiTemplate(LiRows* L, int asset) {
    static EdTplView view, below;
    char ref[72], name[48], text[240];
    int hit, picked = -1, rooms = 0, users = EdTemplateUsers(asset, &rooms);
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    LiHeader(L, "ŞABLON");
    int from = lo.tpl_from[0] ? EdSpawnIndex(lo.tpl_from) : -1;
    if (from >= 0) {
        snprintf(text, sizeof(text), "← “%s” yaratığına dön", lo.tpl_from);
        if (LiButton(L, "lt.back", text)) {
            lo.sel_kind = LO_SEL_SPAWN, lo.sel = from;
            return;
        }
    }
    const EdCreature* c = EdTemplateCreature(asset);
    LtPreview(L, c);
    snprintf(text, sizeof(text), users ? "Buradaki değişiklik bu şablondan gelen %d yaratığın hepsini değiştirir (%d oda)." : "Henüz hiçbir odada kullanılmıyor: “Odaya yerleştir” ile koy.", users, rooms);
    LiInfo(L, text);
    if (LiPair(L, "lt.act", "Odaya yerleştir", "Varyant oluştur", &hit)) {
        if (hit == 0) {
            lo.place = LO_PLACE_SPAWN, lo.place_arg = asset;
            LvSetStatus("Yerleştirmek için tuvale tıkla (Esc vazgeçer).");
        } else {
            EdFreeName(asset, EdAssetName(asset), name, sizeof(name));
            if (EdDirty()) EdLvSave();
            int made = EdNewVariant(asset, name);
            if (made < 0)
                LvSetStatus(ed.error);
            else {
                LoSelectTemplate(made, "");
                LvSetStatus("Varyant hazır: tabandaki her şeyi alır, burada değiştirdiğin alan yalnız onda farklı olur.");
            }
        }
        return;
    }
    if (LiPair(L, "lt.act2", "Yeniden adlandır", "Çoğalt", &hit)) {
        if (hit == 0)
            ShAskRename(asset);
        else
            ShAskDuplicate(asset);
        return;
    }
    if (!EdTemplateView(ref, NULL, &view)) {
        snprintf(text, sizeof(text), "⚠ %s", view.error[0] ? view.error : ed.error);
        LiInfo(L, text);
        if (LiButton(L, "lt.open", "Dosyayı aç")) (void)ShBrokenOpen(asset, text);
        return;
    }
    static const char* kind_words[3] = {"enemy", "prop", "area"};
    static const char* kind_labels[3] = {"Düşman", "Nesne", "Alan (görünmez tetik)"};
    LtForm f = {-1, asset, &view, NULL, c};
    if (view.base[0] && EdTemplateView(view.base, NULL, &below)) f.below = &below;
    unsigned before = ed_revision;
    LtChoice(L, &f, "kind", "Tür", kind_words, kind_labels, 3, "prop", "prop");
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_TEMPLATE, true, items, refs, 200), m = 0;
    for (int i = 0; i < n; ++i)
        if (strcmp(items[i], ref)) items[m++] = items[i]; // kendisi taban olamaz
    if (before == ed_revision && LiChoice(L, "lt.extends", "Taban şablon", view.base[0] ? view.base : "(yok)", items, m, &picked)) {
        if (!EdTemplateSet(asset, "extends", LiPicked(items, picked))) LvSetStatus(ed.error);
        return;
    }
    if (before != ed_revision) return;
    if (!c->ok) {
        MagTemplate t;
        EdSpawn s = {0};
        strcpy_s(s.ref, sizeof(s.ref), ref);
        (void)EdSpawnTemplateOf(&s, &t);
        snprintf(text, sizeof(text), "⚠ %.200s", MagEventError());
        LiInfo(L, text);
    }
    LtFields(L, &f);
    if (before != ed_revision) return;
    if (c->kind == 1) LtMoves(L, asset, c);
    if (before == ed_revision && c->anim >= 0 && LiButton(L, "li.canim", "Animatörde aç")) lo_goto_anim = c->anim;
}
