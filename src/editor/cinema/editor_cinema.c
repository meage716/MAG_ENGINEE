// Sinematik rolunun modeli (Eksikler 8): acik ara sahne ed_cine.def'te durur; her islem sahneyi bastan yazar, motorun
// ayristiricisiyla denetler ve dosyaya koyar (gunluge girer: Ctrl+Z). Basarisiz islem belgeyi dosyadaki haline dondurur.
// Editorun dosyadaki kendi satirlari: "#@room @room.x" (oda sahnesinin plani) ve "#@note ..." yorumlari korunur.
typedef struct {
    int asset;
    bool ok;
    unsigned revision;
    char room[80]; // oda sahnesinin gectigi oda (@room.x); yalniz editor ve onizleme kullanir
    char notes[2048]; // dosyadaki yorum satirlari
    MagCinemaDef def;
} EdCine;
static EdCine ed_cine = {.asset = -1};
static MagCinemaDef ed_cine_check;
static char ed_cine_text[MAG_CINE_BYTES];
static const char* const ed_cine_cue_names[MAG_CC_KINDS] = {
    "Ses çal",       "Müzik",      "Ortam sesi", "Alt yazı",      "Konuşma başlat", "Sarsıntı",    "Olay çalıştır", "Bayrak",
    "Sayaç / değer", "Eşya ver",   "Eşya al",    "Görev",         "Yürüt",          "Yüzünü çevir", "Klip oynat",    "Göster",
    "Gizle",         "Efekt",      "Odaya geç",  "Tuşa kadar bekle", "Seçim",       "Yer imi",     "Yer imine git"};
static const char* const ed_cine_layer_names[MAG_CL_KINDS] = {"Görsel", "Animasyon", "Renk", "Yazı"};
static const char* const ed_cine_ease_names[MAG_CE_COUNT] = {"Düz", "Yavaş başla", "Yavaş bitir", "Yavaş başla ve bitir", "Sıçra (ara yok)"};
static const char* const ed_cine_end_names[MAG_CEND_KINDS] = {"Oyuna dön", "Odaya geç", "Olay çalıştır", "Ekran aç", "Sonraki sahne", "Konuşma başlat"};
static const MagContentType ed_cine_end_types[MAG_CEND_KINDS] = {0, MAG_CONTENT_ROOM, 0, MAG_CONTENT_UI, MAG_CONTENT_CINEMA, MAG_CONTENT_DIALOGUE};
// Isaretin basvurdugu icerik turu (0: icerik degil).
static MagContentType EdCineCueContent(int kind) {
    switch (kind) {
    case MAG_CC_SOUND:
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE: return MAG_CONTENT_SOUND;
    case MAG_CC_TALK: return MAG_CONTENT_DIALOGUE;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE: return MAG_CONTENT_ITEM;
    case MAG_CC_QUEST: return MAG_CONTENT_QUEST;
    case MAG_CC_EFFECT: return MAG_CONTENT_ANIMATION;
    case MAG_CC_ROOM: return MAG_CONTENT_ROOM;
    case MAG_CC_SAY: return MAG_CONTENT_CHARACTER;
    default: return 0;
    }
}
static bool EdCineOnObject(int kind) { // isaret odadaki bir nesneye mi (ya da oyuncuya)
    return kind == MAG_CC_MOVE || kind == MAG_CC_FACE || kind == MAG_CC_ANIM || kind == MAG_CC_SHOW || kind == MAG_CC_HIDE;
}

// --- Yazici -------------------------------------------------------------------------------------------------------------
static bool EdCineNum(char* out, size_t cap, size_t* at, const char* name, f32 v) { // en kisa yazim: 12, 12.5
    char n[32];
    snprintf(n, sizeof(n), "%.2f", (double)v);
    char* dot = strchr(n, '.');
    for (size_t k = strlen(n); dot && k && (n[k - 1] == '0' || n[k - 1] == '.'); --k) {
        const bool end = n[k - 1] == '.';
        n[k - 1] = 0;
        if (end) break;
    }
    return AseAppend(out, cap, at, " %s%s", name, !strcmp(n, "-0") ? "0" : n);
}
static void EdCineQuote(const char* text, char* out, size_t cap) {
    size_t n = 0;
    for (; *text && n + 3 < cap; ++text) {
        if (*text == '"' || *text == '\\') out[n++] = '\\';
        out[n++] = *text == '\n' || *text == '\r' ? ' ' : *text;
    }
    out[n] = 0;
}
static void EdCineLine(const char* text, char* out, size_t cap) { // cok satirli yazi dosyada \n ile tek satir
    size_t n = 0;
    for (; *text && n + 3 < cap; ++text) {
        if (*text == '\r') continue;
        if (*text == '\n') out[n++] = '\\', out[n++] = 'n';
        else out[n++] = *text;
    }
    while (n && out[n - 1] == ' ') --n;
    out[n] = 0;
}
static bool EdCineWriteCue(const MagCinemaDef* d, const MagCineCue* c, char* out, size_t cap, size_t* at) {
    (void)d;
    char line[600];
    bool ok = AseAppend(out, cap, at, "cue %d %s", c->t, mag_cine_cues[c->kind]);
    switch (c->kind) {
    case MAG_CC_SAY:
        EdCineLine(c->text, line, sizeof(line));
        ok = ok && AseAppend(out, cap, at, " %s %d %s %s", c->id, c->ms, c->ref[0] ? c->ref : "-", line[0] ? line : "...");
        break;
    case MAG_CC_SHAKE: ok = ok && AseAppend(out, cap, at, " %d %d", c->ms, c->n); break;
    case MAG_CC_FLAG: ok = ok && AseAppend(out, cap, at, " %s %d", c->ref, c->n); break;
    case MAG_CC_VALUE: ok = ok && AseAppend(out, cap, at, " %s %s %d", c->ref, c->word, c->n); break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE: ok = ok && AseAppend(out, cap, at, " %s %d", c->ref, c->n); break;
    case MAG_CC_QUEST:
    case MAG_CC_FACE:
    case MAG_CC_ANIM: ok = ok && AseAppend(out, cap, at, " %s %s", c->ref, c->word); break;
    case MAG_CC_MOVE:
        ok = ok && AseAppend(out, cap, at, " %s", c->ref) && EdCineNum(out, cap, at, "", c->x) && EdCineNum(out, cap, at, "", c->y) &&
             AseAppend(out, cap, at, " %d%s%s", c->ms, c->word[0] ? " " : "", c->word);
        break;
    case MAG_CC_EFFECT: ok = ok && AseAppend(out, cap, at, " %s", c->ref) && EdCineNum(out, cap, at, "", c->x) && EdCineNum(out, cap, at, "", c->y); break;
    case MAG_CC_ROOM:
        ok = ok && AseAppend(out, cap, at, " %s", c->ref);
        if (c->n) ok = ok && EdCineNum(out, cap, at, "", c->x) && EdCineNum(out, cap, at, "", c->y);
        break;
    case MAG_CC_CHOICE:
        ok = ok && AseAppend(out, cap, at, " %s", c->id);
        for (int k = 0; ok && k < c->n; ++k) {
            char text[200], target[40];
            if (!MagCineChoice(c, k, text, sizeof(text), target, sizeof(target))) break;
            EdCineQuote(text, line, sizeof(line));
            ok = AseAppend(out, cap, at, " \"%s\" %s", line, target);
        }
        break;
    case MAG_CC_WAIT: break;
    case MAG_CC_MARK:
    case MAG_CC_JUMP: ok = ok && AseAppend(out, cap, at, " %s", c->id); break;
    default: ok = ok && AseAppend(out, cap, at, " %s", c->ref); break;
    }
    return ok && AseAppend(out, cap, at, "\n");
}
static bool EdCineWrite(const MagCinemaDef* d, const char* room, const char* notes, char* out, size_t cap) {
    size_t at = 0;
    char line[600];
    out[0] = 0;
    bool ok = AseAppend(out, cap, &at, "MAG_CINEMA 1\n");
    if (room && room[0]) ok = ok && AseAppend(out, cap, &at, "#@room %s\n", room);
    if (notes && notes[0]) ok = ok && AseAppend(out, cap, &at, "%s", notes);
    if (d->title[0]) ok = ok && AseAppend(out, cap, &at, "title %s\n", d->title);
    ok = ok && AseAppend(out, cap, &at, "size %d %d\nlength %d\ncover %s\nfreeze %s\nback %06X\nskip %s\n", (int)d->w, (int)d->h, d->length,
                         d->cover ? "true" : "false", d->freeze ? "true" : "false", d->back, mag_cine_skips[d->skip]);
    if (d->bars) ok = ok && AseAppend(out, cap, &at, "bars %d\n", d->bars);
    if (d->loop >= 0) ok = ok && AseAppend(out, cap, &at, "loop %d\n", d->loop);
    for (int i = 0; ok && i < d->layer_count; ++i) {
        const MagCineLayer* l = &d->layers[i];
        ok = AseAppend(out, cap, &at, "layer %s %s", l->name, mag_cine_layers[l->kind]);
        if (l->kind == MAG_CL_TEXT) {
            EdCineLine(l->text, line, sizeof(line));
            ok = ok && AseAppend(out, cap, &at, " %s\n", line);
        } else if (l->kind == MAG_CL_COLOR)
            ok = ok && AseAppend(out, cap, &at, " %06X\n", l->color);
        else
            ok = ok && AseAppend(out, cap, &at, " %s%s%s%s\n", l->ref, l->clip[0] ? " " : "", l->clip, l->once ? " once" : "");
        char more[400] = "";
        size_t m = 0;
        if (l->depth != (l->kind >= MAG_CL_COLOR ? 0 : 100)) (void)AseAppend(more, sizeof(more), &m, " depth=%d", l->depth);
        if (l->tile) (void)AseAppend(more, sizeof(more), &m, " tile=%s", mag_cine_tiles[l->tile]);
        if (l->from) (void)AseAppend(more, sizeof(more), &m, " from=%d", l->from);
        if (l->to) (void)AseAppend(more, sizeof(more), &m, " to=%d", l->to);
        if (l->speed != 100) (void)AseAppend(more, sizeof(more), &m, " speed=%d", l->speed);
        if (l->palette) (void)AseAppend(more, sizeof(more), &m, " palette=%d", l->palette);
        if (l->view) (void)AseAppend(more, sizeof(more), &m, " view=%s", mag_cine_views[l->view]);
        if (l->size != 100) (void)AseAppend(more, sizeof(more), &m, " size=%d", l->size);
        if (l->align != 1) (void)AseAppend(more, sizeof(more), &m, " align=%s", mag_cine_aligns[l->align]);
        if (l->kind == MAG_CL_TEXT && l->color != 0xEBE9E3) (void)AseAppend(more, sizeof(more), &m, " color=%06X", l->color);
        if (l->font[0]) (void)AseAppend(more, sizeof(more), &m, " font=%s", l->font);
        if (more[0]) ok = ok && AseAppend(out, cap, &at, "option %s%s\n", l->name, more);
    }
    for (int i = 0; ok && i < d->key_count; ++i) {
        const MagCineKey* k = &d->keys[i];
        const bool camera = k->layer == MAG_CINE_CAMERA;
        ok = AseAppend(out, cap, &at, "key %s %d", camera ? "camera" : d->layers[k->layer].name, k->t);
        for (int p = 0; ok && p < MAG_CP_PROPS; ++p) {
            if (!(k->mask >> p & 1) || (camera && k->on[0] && p < 2)) continue;
            char name[16];
            snprintf(name, sizeof(name), "%s=", camera && p == MAG_CP_SCALE ? "zoom" : mag_cine_props[p]);
            ok = EdCineNum(out, cap, &at, name, k->v[p]);
        }
        if (camera && k->on[0]) ok = ok && AseAppend(out, cap, &at, " on=%s", k->on);
        if (k->ease != MAG_CE_INOUT) ok = ok && AseAppend(out, cap, &at, " ease=%s", mag_cine_eases[k->ease]);
        ok = ok && AseAppend(out, cap, &at, "\n");
    }
    for (int i = 0; ok && i < d->cue_count; ++i) ok = EdCineWriteCue(d, &d->cues[i], out, cap, &at);
    if (ok && d->end) {
        ok = AseAppend(out, cap, &at, "end %s %s", mag_cine_ends[d->end], d->end_ref);
        if (d->end == MAG_CEND_ROOM && d->end_xy) ok = ok && EdCineNum(out, cap, &at, "", d->end_x) && EdCineNum(out, cap, &at, "", d->end_y);
        ok = ok && AseAppend(out, cap, &at, "\n");
    }
    return ok || EdFail("Sahne çok büyük.");
}

// --- Ac, kaydet -----------------------------------------------------------------------------------------------------------
static bool EdCineOpen(int asset) {
    ed_cine.asset = asset;
    ed_cine.ok = false;
    ed_cine.revision = ed_revision;
    ed_cine.room[0] = ed_cine.notes[0] = 0;
    memset(&ed_cine.def, 0, sizeof(ed_cine.def));
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_CINEMA) return false;
    wchar_t path[1024];
    ed_cine.def.asset = asset;
    strcpy_s(ed_cine.def.id, sizeof(ed_cine.def.id), ed.project.entries[asset].id);
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, ed_cine_text, sizeof(ed_cine_text))) {
        strcpy_s(ed_cine.def.error, sizeof(ed_cine.def.error), "Dosya okunamadı.");
        return false;
    }
    for (const char* p = ed_cine_text; *p;) { // editorun satirlari ve yorumlar
        size_t n = strcspn(p, "\r\n");
        if (!strncmp(p, "#@room ", 7) && n < 7 + sizeof(ed_cine.room)) snprintf(ed_cine.room, sizeof(ed_cine.room), "%.*s", (int)(n - 7), p + 7);
        else if (*p == '#' && strlen(ed_cine.notes) + n + 2 < sizeof(ed_cine.notes)) {
            strncat_s(ed_cine.notes, sizeof(ed_cine.notes), p, n);
            strcat_s(ed_cine.notes, sizeof(ed_cine.notes), "\n");
        }
        p += n;
        while (*p == '\r' || *p == '\n') ++p;
    }
    return ed_cine.ok = MagCinemaParse(ed_cine_text, &ed_cine.def);
}
static bool EdCineRefresh(void) { // dosya disarida ya da geri alla degisti
    if (ed_cine.asset >= 0 && ed_cine.revision != ed_revision) (void)EdCineOpen(ed_cine.asset);
    return ed_cine.ok;
}
static bool EdCineStore(void) {
    static char text[MAG_CINE_BYTES];
    wchar_t path[1024];
    const int asset = ed_cine.asset;
    if (asset < 0 || asset >= ed.project.count) return EdFail("Sahne açık değil.");
    bool ok = EdCineWrite(&ed_cine.def, ed_cine.room, ed_cine.notes, text, sizeof(text));
    if (ok) {
        ed_cine_check.asset = asset;
        strcpy_s(ed_cine_check.id, sizeof(ed_cine_check.id), ed.project.entries[asset].id);
        ok = MagCinemaParse(text, &ed_cine_check) || EdFail(ed_cine_check.error);
    }
    if (ok) ok = (MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdWriteText(path, text)) || EdFail("Sahne yazılamadı.");
    char error[256];
    strcpy_s(error, sizeof(error), ed.error);
    (void)EdCineOpen(asset);
    if (!ok) strcpy_s(ed.error, sizeof(ed.error), error);
    else ed.error[0] = 0;
    return ok;
}

// --- Yardimcilar ----------------------------------------------------------------------------------------------------------
static void EdCineName(const char* base, bool cue, char* out) { // bos ad: katman (cue false) ya da isaret kimligi
    char clean[32], name[48];
    size_t n = 0;
    for (const char* p = base; *p && n < 24; ++p)
        if (isalnum((unsigned char)*p) || *p == '_') clean[n++] = *p;
    clean[n] = 0;
    if (!n || !strcmp(clean, "camera") || !strcmp(clean, "end")) strcpy_s(clean, sizeof(clean), cue ? "s" : "katman");
    for (int k = cue ? 1 : 0; k < 5000; ++k) {
        if (!k) strcpy_s(name, sizeof(name), clean);
        else snprintf(name, sizeof(name), cue ? "%s%d" : "%s_%d", clean, cue ? k : k + 1);
        bool used = false;
        if (cue)
            for (int i = 0; i < ed_cine.def.cue_count && !used; ++i) used = !strcmp(ed_cine.def.cues[i].id, name);
        else
            used = MagCineLayerOf(&ed_cine.def, name) != -2;
        if (!used) break;
    }
    strcpy_s(out, 32, name);
}
static int EdCineKeyFind(int layer, int t) { // t anindaki anahtar (yarim kareden yakin)
    for (int i = 0; i < ed_cine.def.key_count; ++i)
        if (ed_cine.def.keys[i].layer == layer && abs(ed_cine.def.keys[i].t - t) <= 8) return i;
    return -1;
}
static int EdCineKeyCount(int layer, int prop) { // ozelligin anahtar sayisi (prop < 0: hepsi)
    int n = 0;
    for (int i = 0; i < ed_cine.def.key_count; ++i)
        n += ed_cine.def.keys[i].layer == layer && (prop < 0 || (ed_cine.def.keys[i].mask >> prop & 1));
    return n;
}
static void EdCineKeySort(void) { // katmana, sonra zamana gore (yazici ve MagCineAt bu sirayi bekler)
    MagCinemaDef* d = &ed_cine.def;
    for (int i = 1; i < d->key_count; ++i) {
        MagCineKey k = d->keys[i];
        int j = i;
        for (; j > 0 && (d->keys[j - 1].layer > k.layer || (d->keys[j - 1].layer == k.layer && d->keys[j - 1].t > k.t)); --j) d->keys[j] = d->keys[j - 1];
        d->keys[j] = k;
    }
}
static int EdCineCueSort(int follow) { // zamana gore; donus: follow'un yeni sirasi
    MagCinemaDef* d = &ed_cine.def;
    static MagCineCue c;
    for (int i = 1; i < d->cue_count; ++i) {
        c = d->cues[i];
        int j = i;
        for (; j > 0 && d->cues[j - 1].t > c.t; --j) d->cues[j] = d->cues[j - 1];
        if (j == i) continue;
        d->cues[j] = c;
        if (follow == i) follow = j;
        else if (follow >= j && follow < i) ++follow;
    }
    return follow;
}
static void EdCineKeyDrop(int index) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->key_count) return;
    memmove(&d->keys[index], &d->keys[index + 1], (size_t)(d->key_count - index - 1) * sizeof(d->keys[0]));
    --d->key_count;
}
static f32 EdCineBase(int layer, int prop) { // anahtarsiz deger
    const MagCinemaDef* d = &ed_cine.def;
    switch (prop) {
    case MAG_CP_X: return d->w * 0.5f;
    case MAG_CP_Y: return d->h * 0.5f;
    case MAG_CP_SCALE:
    case MAG_CP_ALPHA: return 100;
    case MAG_CP_W: return d->w;
    case MAG_CP_H: return d->h;
    default: (void)layer; return 0;
    }
}
static void EdCineCamera(int ms, f32* cx, f32* cy, f32* zoom);
static f32 EdCineValue(int layer, int prop, int ms) {
    if (layer == MAG_CINE_CAMERA && prop < 2 && !ed_cine.def.cover) { // oda sahnesi: gercekten bakilan yer
        f32 cx, cy, zoom;
        EdCineCamera(ms, &cx, &cy, &zoom);
        return prop ? cy : cx;
    }
    return MagCineAt(&ed_cine.def, layer, prop, (f32)ms, EdCineBase(layer, prop));
}
// Bellekte: ozelligi ms anina yazar. Kural: ozelligin en cok bir anahtari varsa o degisir (hareketsiz katman), yoksa ms'te
// anahtar acilir. Kameranin duragini kullanici kendisi koyar: baska bir anda degisen deger o ana ikinci durak olur (hareket).
// shift: butun anahtarlar ayni fark kadar kayar (yol bozulmaz). Donus: degisen anahtarin sirasi.
static int EdCinePut(int layer, int prop, int ms, f32 value, bool shift) {
    MagCinemaDef* d = &ed_cine.def;
    const int count = EdCineKeyCount(layer, prop);
    if (shift && count) {
        const f32 delta = value - EdCineValue(layer, prop, ms);
        int last = -1;
        for (int i = 0; i < d->key_count; ++i)
            if (d->keys[i].layer == layer && (d->keys[i].mask >> prop & 1)) d->keys[i].v[prop] += delta, last = i;
        return last;
    }
    int at = EdCineKeyFind(layer, ms);
    if (count == 1 && layer != MAG_CINE_CAMERA && (at < 0 || !(d->keys[at].mask >> prop & 1))) { // tek anahtar: hep o deger
        for (int i = 0; i < d->key_count; ++i)
            if (d->keys[i].layer == layer && (d->keys[i].mask >> prop & 1)) return d->keys[i].v[prop] = value, d->keys[i].on[0] = 0, i;
    }
    if (at < 0 && !count) { // hic yazilmamis: katmanin ilk anahtarina
        for (int i = 0; i < d->key_count && at < 0; ++i)
            if (d->keys[i].layer == layer) at = i;
        if (at < 0) ms = 0;
    }
    if (at < 0) {
        if (d->key_count == MAG_CINE_KEYS) return -1;
        MagCineKey k = {.layer = layer, .t = ms, .ease = MAG_CE_INOUT};
        d->keys[d->key_count++] = k;
        EdCineKeySort();
        at = EdCineKeyFind(layer, ms);
    }
    d->keys[at].v[prop] = value;
    d->keys[at].mask |= 1 << prop;
    if (prop < 2) d->keys[at].on[0] = 0;
    return at;
}
static int EdCineOfType(MagContentType type) {
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == type) return i;
    return -1;
}

// --- Katmanlar --------------------------------------------------------------------------------------------------------------
// Katman ekler ve yazar; donus: sirasi (-1: olmadi). asset: gorsel ya da animasyon.
static int EdCineLayerAdd(int kind, int asset, const char* text, int ms) {
    MagCinemaDef* d = &ed_cine.def;
    if (!ed_cine.ok) return EdFail("Önce bir sahne aç."), -1;
    if (d->layer_count == MAG_CINE_LAYERS) return EdFail("En çok 64 katman."), -1;
    MagCineLayer l = {.kind = kind, .depth = kind >= MAG_CL_COLOR ? 0 : 100, .size = 100, .speed = 100, .align = 1, .color = 0xEBE9E3};
    MagCineKey k = {.layer = d->layer_count, .t = 0, .ease = MAG_CE_INOUT, .mask = 3};
    k.v[MAG_CP_X] = floorf(d->w * 0.5f), k.v[MAG_CP_Y] = floorf(d->h * 0.5f);
    if (kind == MAG_CL_IMAGE || kind == MAG_CL_ANIM) {
        const MagContentType want = kind == MAG_CL_IMAGE ? MAG_CONTENT_IMAGE : MAG_CONTENT_ANIMATION;
        if (asset < 0) asset = EdCineOfType(want);
        if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != want)
            return EdFail(kind == MAG_CL_IMAGE ? "Projede görsel yok: PNG'yi bu ekrana bırak." : "Projede animasyon yok: Animatör'de karakter ekle."), -1;
        snprintf(l.ref, sizeof(l.ref), "@%s", ed.project.entries[asset].id);
        EdCineName(EdAssetName(asset), false, l.name);
        if (kind == MAG_CL_IMAGE) { // sahneden buyuk gorsel sahneyi tam ortecek boyda baslar
            const MagImage* im = MagImageAt(MagLoadImage(l.ref));
            if (im && ((f32)im->width > d->w * 1.02f || (f32)im->height > d->h * 1.02f)) {
                k.v[MAG_CP_SCALE] = fmaxf(1, ceilf(fmaxf(d->w / (f32)im->width, d->h / (f32)im->height) * 100));
                k.mask |= 1 << MAG_CP_SCALE;
            }
        }
    } else if (kind == MAG_CL_COLOR) {
        EdCineName("renk", false, l.name);
        l.color = 0;
    } else {
        EdCineName("yazi", false, l.name);
        snprintf(l.text, sizeof(l.text), "%s", text && *text ? text : "Yazı");
        l.size = 200;
    }
    if (ms > 0) l.from = ms;
    d->layers[d->layer_count++] = l;
    d->keys[d->key_count++] = k;
    EdCineKeySort();
    const int made = d->layer_count - 1;
    return EdCineStore() ? made : -1;
}
static void EdCineRemap(const int* to) { // katman sirasi degisti: anahtarlar yeni sirayla; to[i] < 0 silinir
    MagCinemaDef* d = &ed_cine.def;
    int n = 0;
    for (int i = 0; i < d->key_count; ++i) {
        MagCineKey k = d->keys[i];
        if (k.layer >= 0) k.layer = to[k.layer];
        if (k.layer >= 0 || d->keys[i].layer == MAG_CINE_CAMERA) d->keys[n++] = k;
    }
    d->key_count = n;
    EdCineKeySort();
}
static bool EdCineLayerDelete(int index) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->layer_count) return EdFail("Katman seçili değil.");
    int to[MAG_CINE_LAYERS];
    for (int i = 0; i < d->layer_count; ++i) to[i] = i == index ? -2 : i > index ? i - 1 : i;
    memmove(&d->layers[index], &d->layers[index + 1], (size_t)(d->layer_count - index - 1) * sizeof(d->layers[0]));
    --d->layer_count;
    EdCineRemap(to);
    return EdCineStore();
}
static int EdCineLayerMove(int index, int target) { // cizim sirasi: buyuk sira onde
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->layer_count) return -1;
    target = target < 0 ? 0 : target >= d->layer_count ? d->layer_count - 1 : target;
    if (target == index) return index;
    int to[MAG_CINE_LAYERS];
    for (int i = 0; i < d->layer_count; ++i)
        to[i] = i == index ? target : index < target && i > index && i <= target ? i - 1 : index > target && i >= target && i < index ? i + 1 : i;
    MagCineLayer l = d->layers[index];
    if (index < target) memmove(&d->layers[index], &d->layers[index + 1], (size_t)(target - index) * sizeof(l));
    else memmove(&d->layers[target + 1], &d->layers[target], (size_t)(index - target) * sizeof(l));
    d->layers[target] = l;
    EdCineRemap(to);
    return EdCineStore() ? target : -1;
}
static int EdCineLayerCopy(int index) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->layer_count) return -1;
    if (d->layer_count == MAG_CINE_LAYERS) return EdFail("En çok 64 katman."), -1;
    MagCineLayer l = d->layers[index];
    EdCineName(l.name, false, l.name);
    const int at = d->layer_count;
    d->layers[d->layer_count++] = l;
    const int keys = d->key_count;
    for (int i = 0; i < keys && d->key_count < MAG_CINE_KEYS; ++i)
        if (d->keys[i].layer == index) {
            d->keys[d->key_count] = d->keys[i];
            d->keys[d->key_count].layer = at;
            if (d->keys[i].mask & 1) d->keys[d->key_count].v[0] += 24;
            ++d->key_count;
        }
    EdCineKeySort();
    if (!EdCineStore()) return -1;
    return EdCineLayerMove(at, index + 1);
}
static bool EdCineLayerRename(int index, const char* name) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->layer_count) return false;
    if (!strcmp(d->layers[index].name, name)) return true;
    if (!MagCineName(name) || !strcmp(name, "camera")) return EdFail("Katman adı: harf, rakam ve _ (en çok 31).");
    if (MagCineLayerOf(d, name) != -2) return EdFail("Bu adda bir katman var.");
    strcpy_s(d->layers[index].name, sizeof(d->layers[index].name), name);
    return EdCineStore();
}
// Katmani zamanda kaydirir: gorundugu aralik ve butun anahtarlari.
static void EdCineLayerShift(int index, int delta) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->layer_count) return;
    MagCineLayer* l = &d->layers[index];
    int first = l->from;
    for (int i = 0; i < d->key_count; ++i)
        if (d->keys[i].layer == index && d->keys[i].t > 0 && d->keys[i].t < first) first = d->keys[i].t;
    if (first + delta < 0) delta = -first;
    l->from += delta;
    if (l->to) l->to = l->to + delta > l->from ? l->to + delta : l->from + 1;
    int own = EdCineKeyCount(index, -1);
    for (int i = 0; own > 1 && i < d->key_count; ++i)
        if (d->keys[i].layer == index) d->keys[i].t = d->keys[i].t + delta < 0 ? 0 : d->keys[i].t + delta;
    EdCineKeySort();
}

// --- Anahtarlar ---------------------------------------------------------------------------------------------------------------
// ms'te anahtar: o andaki degerler yazilir (hareketin duragi). Katman oynamiyorsa bile deger ayni kalir. Donus: sira.
static int EdCineKeyAdd(int layer, int ms) {
    MagCinemaDef* d = &ed_cine.def;
    if (EdCineKeyFind(layer, ms) >= 0) return EdCineKeyFind(layer, ms);
    if (d->key_count == MAG_CINE_KEYS) return EdFail("En çok 2048 anahtar."), -1;
    MagCineKey k = {.layer = layer, .t = ms, .ease = MAG_CE_INOUT};
    for (int p = 0; p < MAG_CP_PROPS; ++p)
        if (EdCineKeyCount(layer, p) || p < 2 || (layer == MAG_CINE_CAMERA && p == MAG_CP_SCALE)) k.v[p] = floorf(EdCineValue(layer, p, ms) + 0.5f), k.mask |= 1 << p;
    if (layer == MAG_CINE_CAMERA && !d->cover) { // oda sahnesi: o anda baktigi yer; birini izliyorsa onu izlemeye devam eder
        f32 cx, cy, zoom;
        EdCineCamera(ms, &cx, &cy, &zoom);
        k.v[0] = floorf(cx + 0.5f), k.v[1] = floorf(cy + 0.5f);
        const MagCineKey* last = NULL;
        for (int i = 0; i < d->key_count && d->keys[i].layer == MAG_CINE_CAMERA && d->keys[i].t < ms; ++i)
            if (d->keys[i].mask & 3) last = &d->keys[i];
        if (!last) strcpy_s(k.on, sizeof(k.on), "player");
        else strcpy_s(k.on, sizeof(k.on), last->on);
    }
    d->keys[d->key_count++] = k;
    EdCineKeySort();
    if (layer == MAG_CINE_CAMERA && ms > 0 && EdCineKeyCount(layer, -1) == 1) { // kameranin yola cikacagi yer
        MagCineKey start = k;
        start.t = 0;
        d->keys[d->key_count++] = start;
        EdCineKeySort();
    }
    return EdCineStore() ? EdCineKeyFind(layer, ms) : -1;
}
static int EdCineKeyMove(int index, int ms) { // baska anahtarin ustune gelirse onunla birlesir
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->key_count) return -1;
    const int layer = d->keys[index].layer;
    ms = ms < 0 ? 0 : ms > MAG_CINE_MAX_MS ? MAG_CINE_MAX_MS : ms;
    for (int i = 0; i < d->key_count; ++i)
        if (i != index && d->keys[i].layer == layer && abs(d->keys[i].t - ms) <= 8) {
            MagCineKey* k = &d->keys[index];
            for (int p = 0; p < MAG_CP_PROPS; ++p)
                if (!(k->mask >> p & 1) && (d->keys[i].mask >> p & 1)) k->v[p] = d->keys[i].v[p], k->mask |= 1 << p;
            EdCineKeyDrop(i);
            if (i < index) --index;
            break;
        }
    d->keys[index].t = ms;
    EdCineKeySort();
    return EdCineStore() ? EdCineKeyFind(layer, ms) : -1;
}
static bool EdCineKeyDelete(int index) {
    if (index < 0 || index >= ed_cine.def.key_count) return EdFail("Anahtar seçili değil.");
    EdCineKeyDrop(index);
    return EdCineStore();
}

// --- Isaretler ----------------------------------------------------------------------------------------------------------------
static int EdCineCueAdd(int kind, int ms, const char* object) {
    MagCinemaDef* d = &ed_cine.def;
    if (!ed_cine.ok) return EdFail("Önce bir sahne aç."), -1;
    if (d->cue_count == MAG_CINE_CUES) return EdFail("En çok 512 işaret."), -1;
    MagCineCue* c = &d->cues[d->cue_count];
    memset(c, 0, sizeof(*c));
    c->kind = kind, c->t = ms;
    const MagContentType type = EdCineCueContent(kind);
    if (type && kind != MAG_CC_SAY) {
        int a = EdCineOfType(type);
        if (a < 0) {
            char m[160];
            snprintf(m, sizeof(m), "'%s' için projede uygun içerik yok.", ed_cine_cue_names[kind]);
            return EdFail(m), -1;
        }
        snprintf(c->ref, sizeof(c->ref), "@%s", ed.project.entries[a].id);
    }
    if (EdCineOnObject(kind)) strcpy_s(c->ref, sizeof(c->ref), object && *object ? object : "player");
    switch (kind) {
    case MAG_CC_SAY:
        EdCineName("s", true, c->id);
        c->ms = 3000;
        strcpy_s(c->ref, sizeof(c->ref), "-");
        strcpy_s(c->text, sizeof(c->text), "Alt yazı");
        break;
    case MAG_CC_SHAKE: c->ms = 400, c->n = 30; break;
    case MAG_CC_EVENT: {
        EdScanEvents();
        if (!ed_event_count) return EdFail("Projede olay yok: Yazılımcı ekranında ya da olay sayfasında yaz."), -1;
        strcpy_s(c->ref, sizeof(c->ref), ed_events[0].name);
    } break;
    case MAG_CC_FLAG:
        if (!ed.project.flag_count && !EdAddGameName("sahne_izlendi", true)) return -1;
        strcpy_s(c->ref, sizeof(c->ref), ed.project.flags[0]);
        c->n = 1;
        break;
    case MAG_CC_VALUE:
        if (!ed.project.value_count && !EdAddGameName("sahne_sayisi", false)) return -1;
        strcpy_s(c->ref, sizeof(c->ref), ed.project.values[0]);
        strcpy_s(c->word, sizeof(c->word), "add");
        c->n = 1;
        break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE: c->n = 1; break;
    case MAG_CC_QUEST: strcpy_s(c->word, sizeof(c->word), "start"); break;
    case MAG_CC_MOVE: c->ms = 2000, c->x = 400, c->y = 400; break;
    case MAG_CC_FACE: strcpy_s(c->word, sizeof(c->word), "down"); break;
    case MAG_CC_ANIM: strcpy_s(c->word, sizeof(c->word), "none"); break;
    case MAG_CC_EFFECT: c->x = floorf(d->w * 0.5f), c->y = floorf(d->h * 0.5f); break;
    case MAG_CC_CHOICE:
        EdCineName("c", true, c->id);
        strcpy_s(c->text, sizeof(c->text), "Devam et\nend\n");
        c->n = 1;
        break;
    case MAG_CC_MARK: EdCineName("yer", true, c->id); break;
    case MAG_CC_JUMP: {
        int m = -1;
        for (int i = 0; i < d->cue_count; ++i)
            if (d->cues[i].kind == MAG_CC_MARK && m < 0) m = i;
        strcpy_s(c->id, sizeof(c->id), m >= 0 ? d->cues[m].id : "end");
    } break;
    default: break;
    }
    ++d->cue_count;
    int at = EdCineCueSort(d->cue_count - 1);
    return EdCineStore() ? at : -1;
}
static int EdCineCueMove(int index, int ms) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->cue_count) return -1;
    d->cues[index].t = ms < 0 ? 0 : ms > MAG_CINE_MAX_MS ? MAG_CINE_MAX_MS : ms;
    index = EdCineCueSort(index);
    return EdCineStore() ? index : -1;
}
static bool EdCineCueDelete(int index) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->cue_count) return EdFail("İşaret seçili değil.");
    if (d->cues[index].kind == MAG_CC_MARK) // yer imine giden atlama ve secimler sahnenin sonuna gider
        for (int i = 0; i < d->cue_count; ++i) {
            MagCineCue* c = &d->cues[i];
            if (c->kind == MAG_CC_JUMP && !strcmp(c->id, d->cues[index].id)) strcpy_s(c->id, sizeof(c->id), "end");
            if (c->kind != MAG_CC_CHOICE) continue;
            char out[512] = "", text[200], target[40];
            for (int k = 0; k < c->n && MagCineChoice(c, k, text, sizeof(text), target, sizeof(target)); ++k)
                (void)snprintf(out + strlen(out), sizeof(out) - strlen(out), "%s\n%s\n", text, strcmp(target, d->cues[index].id) ? target : "end");
            strcpy_s(c->text, sizeof(c->text), out);
        }
    memmove(&d->cues[index], &d->cues[index + 1], (size_t)(d->cue_count - index - 1) * sizeof(d->cues[0]));
    --d->cue_count;
    return EdCineStore();
}
static int EdCineCueCopy(int index, int ms) {
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->cue_count) return -1;
    if (d->cue_count == MAG_CINE_CUES) return EdFail("En çok 512 işaret."), -1;
    MagCineCue* c = &d->cues[d->cue_count];
    *c = d->cues[index];
    c->t = ms;
    if (c->kind == MAG_CC_SAY || c->kind == MAG_CC_CHOICE || c->kind == MAG_CC_MARK) EdCineName(c->kind == MAG_CC_SAY ? "s" : c->kind == MAG_CC_CHOICE ? "c" : "yer", true, c->id);
    ++d->cue_count;
    int at = EdCineCueSort(d->cue_count - 1);
    return EdCineStore() ? at : -1;
}
// Secimin k. satirini yazar; text NULL: satiri siler; k == c->n: yeni satir.
static bool EdCineChoiceSet(int index, int k, const char* text, const char* target) {
    MagCineCue* c = index >= 0 && index < ed_cine.def.cue_count ? &ed_cine.def.cues[index] : NULL;
    if (!c || c->kind != MAG_CC_CHOICE || k < 0 || k > c->n || k >= MAG_CINE_CHOICES) return EdFail("Seçimde en çok 6 satır olur.");
    if (!text && c->n == 1) return EdFail("Seçimde en az bir satır kalır; seçimin kendisini sil.");
    char out[512] = "", was[200], goes[40];
    const int count = k == c->n ? c->n + 1 : c->n;
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const bool mine = i == k;
        if (mine && !text) continue;
        if (!mine && !MagCineChoice(c, i, was, sizeof(was), goes, sizeof(goes))) continue;
        char line[200];
        EdCineLine(mine ? text : was, line, 156);
        (void)snprintf(out + strlen(out), sizeof(out) - strlen(out), "%s\n%s\n", line[0] ? line : "...", mine ? (target && *target ? target : "end") : goes);
        ++n;
    }
    strcpy_s(c->text, sizeof(c->text), out);
    c->n = n;
    return EdCineStore();
}
static bool EdCineMarkRename(int index, const char* name) { // yer imi: ona gidenler de yeni ada
    MagCinemaDef* d = &ed_cine.def;
    if (index < 0 || index >= d->cue_count || d->cues[index].kind != MAG_CC_MARK) return false;
    char old[32];
    strcpy_s(old, sizeof(old), d->cues[index].id);
    if (!strcmp(old, name)) return true;
    if (!MagCineName(name) || !strcmp(name, "end")) return EdFail("Yer imi adı: harf, rakam ve _ (en çok 31).");
    if (MagCineMark(d, name) >= 0) return EdFail("Bu adda bir yer imi var.");
    for (int i = 0; i < d->cue_count; ++i) {
        MagCineCue* c = &d->cues[i];
        if ((c->kind == MAG_CC_MARK || c->kind == MAG_CC_JUMP) && !strcmp(c->id, old)) strcpy_s(c->id, sizeof(c->id), name);
        if (c->kind != MAG_CC_CHOICE) continue;
        char out[512] = "", text[200], target[40];
        for (int k = 0; k < c->n && MagCineChoice(c, k, text, sizeof(text), target, sizeof(target)); ++k)
            (void)snprintf(out + strlen(out), sizeof(out) - strlen(out), "%s\n%s\n", text, strcmp(target, old) ? target : name);
        strcpy_s(c->text, sizeof(c->text), out);
    }
    return EdCineStore();
}

// --- Oda sahnesi: nesneler ve yurume yolu -----------------------------------------------------------------------------------------
static int ed_cine_room_asset = -1;
static unsigned ed_cine_room_revision;
static MagLayout ed_cine_room; // oda sahnesinin odasi (diskteki hali)
static const MagLayout* EdCineRoom(void) {
    int a = ed_cine.room[0] ? EdFindAsset(ed_cine.room) : -1;
    if (a >= 0 && ed.project.entries[a].type != MAG_CONTENT_ROOM) a = -1;
    if (a < 0) return ed_cine_room_asset = -1, NULL;
    if (a == ed_cine_room_asset && ed_cine_room_revision == ed_revision) return ed_cine_room.width ? &ed_cine_room : NULL;
    static char text[MAG_ROOM_TEXT_BYTES];
    ed_cine_room_asset = a, ed_cine_room_revision = ed_revision;
    memset(&ed_cine_room, 0, sizeof(ed_cine_room));
    if (!EdRoomText(a, text, sizeof(text)) || !MagParseLayout(text, &ed_cine_room)) ed_cine_room.width = 0;
    return ed_cine_room.width ? &ed_cine_room : NULL;
}
static bool EdCineFeetAtStart(const char* object, f32* x, f32* y) { // sahne basinda ayak noktasi
    const MagLayout* room = EdCineRoom();
    if (!room) return false;
    if (!strcmp(object, "player")) {
        *x = (f32)room->x + 15, *y = (f32)room->y + 40;
        return true;
    }
    for (int i = 0; i < room->count; ++i)
        if (!strcmp(room->props[i].name, object)) {
            *x = (f32)room->props[i].x + (f32)room->props[i].w * 0.5f, *y = (f32)(room->props[i].y + room->props[i].d);
            return true;
        }
    if (ed.loaded && ed.asset == ed_cine_room_asset) // yaratiklar: oda editorde acikken
        for (int i = 0; i < ed_spawn_count; ++i)
            if (!strcmp(ed_spawns[i].name, object)) {
                const EdCreature* c = EdCreatureOf(i);
                f32 bx, by, bw, bd;
                EdCreatureBox(c, c->scale, (f32)ed_spawns[i].x, (f32)ed_spawns[i].y, &bx, &by, &bw, &bd);
                *x = bx + bw * 0.5f, *y = by + bd;
                return true;
            }
    return false;
}
// Nesnenin ms anindaki ayak noktasi (yurut isaretlerine gore).
static bool EdCineFeetAt(const char* object, int ms, f32* x, f32* y) {
    const MagCinemaDef* d = &ed_cine.def;
    if (!EdCineFeetAtStart(object, x, y)) return false;
    for (int i = 0; i < d->cue_count && d->cues[i].t <= ms; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (c->kind != MAG_CC_MOVE || strcmp(c->ref, object)) continue;
        int end = c->t + c->ms;
        for (int k = i + 1; k < d->cue_count; ++k) // yeni yurume eskisini keser
            if (d->cues[k].kind == MAG_CC_MOVE && !strcmp(d->cues[k].ref, object)) {
                if (d->cues[k].t < end) end = d->cues[k].t;
                break;
            }
        const f32 p = c->ms <= 0 ? 1 : Clamp((f32)((ms < end ? ms : end) - c->t) / (f32)c->ms, 0, 1);
        *x += (c->x - *x) * p, *y += (c->y - *y) * p;
    }
    return true;
}

static bool EdCineMoves(const char* object) { // sahnede yuruyor mu
    for (int i = 0; i < ed_cine.def.cue_count; ++i)
        if (ed_cine.def.cues[i].kind == MAG_CC_MOVE && !strcmp(ed_cine.def.cues[i].ref, object)) return true;
    return false;
}
static bool EdCineHidden(const char* object, int ms) { // goster/gizle isaretleri
    bool hidden = false;
    for (int i = 0; i < ed_cine.def.cue_count && ed_cine.def.cues[i].t <= ms; ++i) {
        const MagCineCue* c = &ed_cine.def.cues[i];
        if ((c->kind == MAG_CC_SHOW || c->kind == MAG_CC_HIDE) && !strcmp(c->ref, object)) hidden = c->kind == MAG_CC_HIDE;
    }
    return hidden;
}
// Oda sahnesinin kamerasi, motordaki gibi (MagCinemaCamera): bakilan nokta ve yakinlik. Kamera anahtari yoksa oyuncuyu izler.
static void EdCineLook(const MagCineKey* k, int ms, f32* x, f32* y) {
    if (k->mask & 1) *x = k->v[0];
    if (k->mask & 2) *y = k->v[1];
    f32 fx, fy;
    if (k->on[0] && EdCineFeetAt(k->on, ms, &fx, &fy)) *x = fx, *y = fy - 20;
}
static void EdCineCamera(int ms, f32* cx, f32* cy, f32* zoom) {
    const MagCinemaDef* d = &ed_cine.def;
    const f32 room = (f32)EdLvRoomValue("camera_zoom", 100) / 100.0f;
    *cx = d->w * 0.5f, *cy = d->h * 0.5f;
    if (EdCineFeetAt("player", ms, cx, cy)) *cy -= 20;
    *zoom = fmaxf(0.05f, room);
    if (!d->key_count || d->keys[0].layer != MAG_CINE_CAMERA) return;
    *zoom = fmaxf(0.05f, room * MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_SCALE, (f32)ms, 100) / 100.0f);
    const MagCineKey *a = NULL, *b = NULL;
    for (int i = 0; i < d->key_count && d->keys[i].layer == MAG_CINE_CAMERA; ++i) {
        if (!(d->keys[i].mask & 3) && !d->keys[i].on[0]) continue;
        if (d->keys[i].t <= ms) a = &d->keys[i];
        else {
            b = &d->keys[i];
            break;
        }
    }
    if (a) EdCineLook(a, ms, cx, cy);
    if (!b) return;
    f32 tx = *cx, ty = *cy;
    EdCineLook(b, ms, &tx, &ty);
    const int from = a ? a->t : 0;
    const f32 p = MagCineEase(b->ease, (f32)(ms - from) / (f32)(b->t - from));
    *cx += (tx - *cx) * p, *cy += (ty - *cy) * p;
}
static bool EdCineCameraKey(int key, f32* cx, f32* cy) { // anahtarin baktigi nokta; yer vermeyen anahtar: false
    const MagCineKey* k = &ed_cine.def.keys[key];
    if (!(k->mask & 3) && !k->on[0]) return false;
    f32 zoom;
    EdCineCamera(k->t, cx, cy, &zoom);
    return true;
}
// Nesnenin animasyonundaki klipler; items[0] "none" (kendi haline doner).
static int EdCineClips(const char* object, const char** items, int cap) {
    static MagAnimSet set;
    static char text[MAG_ANIM_TEXT_BYTES], ref[256], image[256];
    wchar_t path[1024];
    ref[0] = 0;
    if (!strcmp(object, "player")) (void)EdSettingValue("player_animation", ref, sizeof(ref));
    else EdLvObjectRecord("anim", object, ref, sizeof(ref));
    ref[strcspn(ref, " ")] = 0;
    int n = 0;
    items[n++] = "Kendi hâline dön";
    int a = ref[0] == '@' ? EdFindAsset(ref) : -1;
    if (a < 0 || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text)) || !MagParseAnim(text, &set, image)) return n;
    for (int i = 0; i < MAG_ANIM_COUNT && n < cap; ++i)
        if (set.clips[i].defined) items[n++] = mag_anim_names[i];
    for (int i = 0; i < set.custom_count && n < cap; ++i) items[n++] = set.custom_names[i];
    return n;
}
// Sahne dosyasinin odasi (#@room satiri); yoksa bos.
static void EdCineRoomOf(const char* file, char* out, size_t cap) {
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES];
    out[0] = 0;
    if (!MagEditorAssetPath(file, path, 1024) || !EdRead(path, text, sizeof(text))) return;
    const char* p = strstr(text, "#@room ");
    if (!p) return;
    p += 7;
    const size_t n = strcspn(p, "\r\n ");
    if (n < cap) memcpy(out, p, n), out[n] = 0;
}

// Acik odada nesnenin adi degisti: o odanin sahnelerindeki oyuncular ve kameranin baktigi ad da degisir (her dosya geri alinabilir).
static bool EdCineRenameObject(const char* from, const char* to) {
    char room[80];
    if (!ed.loaded || ed.asset < 0) return true;
    snprintf(room, sizeof(room), "@%s", ed.project.entries[ed.asset].id);
    char* text = malloc(ED_TEXT_BYTES);
    char* next = malloc(ED_TEXT_BYTES);
    bool ok = text && next;
    for (int a = 0; ok && a < ed.project.count; ++a) {
        const MagContent* e = &ed.project.entries[a];
        char own[80];
        wchar_t path[1024];
        if (e->type != MAG_CONTENT_CINEMA) continue;
        EdCineRoomOf(e->file, own, sizeof(own));
        if (strcmp(own, room) || !MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, ED_TEXT_BYTES)) continue;
        size_t at = 0;
        bool changed = false;
        for (const char* p = text; *p && ok;) {
            const char* end = strchr(p, '\n');
            const size_t len = end ? (size_t)(end - p) + 1 : strlen(p);
            char kind[16] = "", name[40] = "";
            int t = 0, skip = 0;
            const char* cut = NULL; // degisecek adin yeri
            if (sscanf_s(p, "cue %d %15s %n%39s", &t, kind, (unsigned)sizeof(kind), &skip, name, (unsigned)sizeof(name)) == 3 && !strcmp(name, from) &&
                (!strcmp(kind, "move") || !strcmp(kind, "face") || !strcmp(kind, "anim") || !strcmp(kind, "show") || !strcmp(kind, "hide")))
                cut = p + skip;
            else if (!strncmp(p, "key camera ", 11)) {
                const char* on = strstr(p, " on=");
                if (on && on < p + len && strcspn(on + 4, " \r\n") == strlen(from) && !strncmp(on + 4, from, strlen(from))) cut = on + 4;
            }
            if (at + len + 40 >= ED_TEXT_BYTES) ok = false;
            else if (cut) {
                at += (size_t)snprintf(next + at, ED_TEXT_BYTES - at, "%.*s%s%.*s", (int)(cut - p), p, to, (int)(len - (size_t)(cut - p) - strlen(from)), cut + strlen(from));
                changed = true;
            } else memcpy(next + at, p, len), at += len;
            p += len;
        }
        next[ok ? at : 0] = 0;
        if (ok && changed) ok = EdWriteText(path, next);
    }
    free(text), free(next);
    if (ok) MagDataSession(false);
    return ok || EdFail("Ara sahnelerdeki ad değiştirilemedi.");
}

// --- Yeni sahne ---------------------------------------------------------------------------------------------------------------------
enum { ED_CINE_EMPTY, ED_CINE_OPENING, ED_CINE_ROOM, ED_CINE_ENDING, ED_CINE_BACKDROP, ED_CINE_TEMPLATES };
static const char* const ed_cine_templates[ED_CINE_TEMPLATES][2] = {
    {"Boş sahne", "Oyunu örten, 5 saniyelik boş bir sahne. Katmanları sen eklersin."},
    {"Açılış", "Karanlıktan açılan katmanlı görüntü, yer ve tarih yazısı, alt yazılar, yavaş kamera."},
    {"Oda sahnesi", "Seçili odanın üstünde oynar: sinema şeridi iner, oyuncu yürür, alt yazı çıkar, kamera gezer."},
    {"Son kartları", "Siyah zeminde sırayla beliren kapanış yazıları."},
    {"Menü arkası", "Bitmeyen, dönen görüntü: ana menünün arkasında kullanmak için."}};
static int EdNewCinema(const char* name, int kind) {
    char body[3000], room[80] = "";
    int w = 960, h = 540;
    (void)EdGameResolution(&w, &h);
    const int cx = w / 2, cy = h / 2;
    if (kind == ED_CINE_ROOM) {
        int a = ed.loaded && ed.asset >= 0 ? ed.asset : EdCineOfType(MAG_CONTENT_ROOM);
        if (a < 0) return EdFail("Oda sahnesi için önce bir oda ekle (Seviye)."), -1;
        snprintf(room, sizeof(room), "@%s", ed.project.entries[a].id);
        static char text[MAG_ROOM_TEXT_BYTES];
        static MagLayout layout;
        if (!EdRoomText(a, text, sizeof(text)) || !MagParseLayout(text, &layout)) return EdFail("Oda okunamadı."), -1;
        const int px = layout.x + 15, py = layout.y + 40, to = px + 240 < layout.width - 40 ? px + 240 : px - 160;
        sprintf_s(body, sizeof(body),
                  "MAG_CINEMA 1\n#@room %s\ntitle Oda sahnesi\nsize %d %d\nlength 7000\ncover false\nfreeze true\nback 000000\nskip hold\nbars 40\n"
                  "key camera 0 on=player zoom=100\nkey camera 5000 on=player zoom=115\nkey camera 7000 zoom=100\n"
                  "cue 500 move player %d %d 2500 walk\ncue 3200 face player down\ncue 3400 say s1 2800 - Buraya kendi alt yazını yaz.\n",
                  room, w, h, to, py);
    } else if (kind == ED_CINE_OPENING)
        sprintf_s(body, sizeof(body),
                  "MAG_CINEMA 1\ntitle Açılış\nsize %d %d\nlength 12000\ncover true\nfreeze true\nback 05070A\nskip hold\nbars 36\n"
                  "layer gece color 1B2740\nlayer ufuk color 2E3F5C\noption ufuk depth=30\nlayer zemin color 0C1118\noption zemin depth=100\n"
                  "layer baslik text ŞEHİR ADI, YIL\noption baslik size=200\nlayer perde color 000000\n"
                  "key camera 0 x=%d y=%d zoom=100 ease=linear\nkey camera 12000 x=%d zoom=112 ease=linear\n"
                  "key gece 0 x=%d y=%d w=%d h=%d\nkey ufuk 0 x=%d y=%d w=%d h=%d\nkey zemin 0 x=%d y=%d w=%d h=%d\n"
                  "key baslik 1500 x=%d y=%d alpha=0\nkey baslik 2600 alpha=100\nkey baslik 4600 alpha=100 ease=hold\nkey baslik 5600 alpha=0\n"
                  "key perde 0 x=%d y=%d alpha=100\nkey perde 1800 alpha=0\nkey perde 10800 alpha=0 ease=hold\nkey perde 12000 alpha=100\n"
                  "cue 5800 say s1 2600 - İlk cümleni buraya yaz.\ncue 8600 say s2 2200 - İkincisi de buraya.\n",
                  w, h, cx - 40, cy, cx + 40, cx, cy, w + 200, h + 100, cx, h * 2 / 3, w + 200, h / 2, cx, h - 40, w + 300, 160, cx, h / 4, cx, cy);
    else if (kind == ED_CINE_ENDING)
        sprintf_s(body, sizeof(body),
                  "MAG_CINEMA 1\ntitle Son\nsize %d %d\nlength 12500\ncover true\nfreeze true\nback 000000\nskip hold\n"
                  "layer kart1 text Birinci kapanış yazısı.\noption kart1 size=150\nlayer kart2 text İkinci kapanış yazısı.\noption kart2 size=150\n"
                  "layer kart3 text SON\noption kart3 size=300\n"
                  "key kart1 500 x=%d y=%d alpha=0\nkey kart1 1500 alpha=100\nkey kart1 3700 alpha=100 ease=hold\nkey kart1 4500 alpha=0\n"
                  "key kart2 4700 x=%d y=%d alpha=0\nkey kart2 5700 alpha=100\nkey kart2 7900 alpha=100 ease=hold\nkey kart2 8700 alpha=0\n"
                  "key kart3 9000 x=%d y=%d alpha=0\nkey kart3 10200 alpha=100\nkey kart3 11700 alpha=100 ease=hold\nkey kart3 12500 alpha=0\n",
                  w, h, cx, cy, cx, cy, cx, cy);
    else if (kind == ED_CINE_BACKDROP)
        sprintf_s(body, sizeof(body),
                  "MAG_CINEMA 1\ntitle Menü arkası\nsize %d %d\nlength 12000\ncover true\nfreeze true\nback 0A0E14\nskip off\nloop 0\n"
                  "layer gok color 141C2A\nlayer sis color 2B3A52\noption sis depth=50\n"
                  "key gok 0 x=%d y=%d\nkey sis 0 x=%d y=%d w=%d h=%d alpha=30\nkey sis 6000 x=%d alpha=60\nkey sis 12000 x=%d alpha=30\n",
                  w, h, cx, cy, cx - 60, h * 3 / 4, w + 300, h / 2, cx + 60, cx - 60);
    else
        sprintf_s(body, sizeof(body), "MAG_CINEMA 1\nsize %d %d\nlength 5000\ncover true\nfreeze true\nback 05070A\nskip hold\n", w, h);
    if (!EdContentName(name)) return EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en çok 40)."), -1;
    char id[64], file[96];
    sprintf_s(id, sizeof(id), "cinema.%s", name);
    sprintf_s(file, sizeof(file), "cinemas/%s.mag", name);
    return EdRegisterContent(MAG_CONTENT_CINEMA, id, file, body, NULL);
}
// Sahneyi girisinde oynatan odalar (oda kaydi "cinema @x [once]"). Icerik degisince yeniden okunur.
static int EdCineRooms(int asset, int* rooms, int cap) {
    static int found[MAG_CONTENT_LIMIT], count, of = -1;
    static unsigned at = 0xFFFFFFFFu;
    if (at != ed_revision || of != asset) {
        static char text[ED_TEXT_BYTES];
        char mine[80];
        at = ed_revision, of = asset, count = 0;
        snprintf(mine, sizeof(mine), "@%s", ed.project.entries[asset].id);
        for (int i = 0; i < ed.project.count; ++i) {
            if (ed.project.entries[i].type != MAG_CONTENT_ROOM || !EdRoomText(i, text, sizeof(text))) continue;
            for (const char* line = text; line && *line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL) {
                if (strncmp(line, "cinema ", 7)) continue;
                const char* ref = line + 7 + strspn(line + 7, " \t");
                const size_t n = strlen(mine);
                if (!strncmp(ref, mine, n) && strchr(" \t\r\n", ref[n])) { // satir sonu da ayrac ('\0' dahil)
                    found[count++] = i;
                    break;
                }
            }
        }
    }
    const int n = count < cap ? count : cap;
    memcpy(rooms, found, (size_t)n * sizeof(*rooms));
    return n;
}
static bool EdCineRoomSet(int room, const char* value) { // odanin giris sahnesi; oda acilir ve kaydedilir
    return EdLvRoom(room) && EdLvSetRoomText("cinema", value) && EdLvSave();
}
// Seviye ekraninin dugmesi: acik odaya sahne kurar ve odaya ilk giriste oynatir. Donus: sahnenin sirasi ya da -1.
static int EdRoomCinemaAdd(void) {
    if (!ed.loaded || ed.asset < 0) return EdFail("Önce bir oda aç."), -1;
    if (EdDirty() && !EdLvSave()) return -1;
    char name[48], record[96], base[40];
    const char* dot = strchr(ed.project.entries[ed.asset].id, '.');
    snprintf(base, sizeof(base), "%.24s_sahne", dot ? dot + 1 : "oda");
    strcpy_s(name, sizeof(name), base);
    for (int k = 2; k < 100; ++k) {
        char ref[64];
        snprintf(ref, sizeof(ref), "@cinema.%s", name);
        if (EdFindAsset(ref) < 0) break;
        snprintf(name, sizeof(name), "%s_%d", base, k);
    }
    const int made = EdNewCinema(name, ED_CINE_ROOM);
    if (made < 0) return -1;
    snprintf(record, sizeof(record), "@cinema.%s once", name);
    return EdLvSetRoomText("cinema", record) && EdLvSave() ? made : -1;
}
