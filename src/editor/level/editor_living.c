// Yasayan dunya editorde (Eksikler 16): 'when' kosulu, boss arenasi, ayna ve su yansimasi, odanin bolgesi (oda kayitlari);
// sablonun saldirilari ('move') ve evreleri ('phases', 'phase'). Kayitlar motorun okudugu satirlardir; yazan her islem
// motorun ayristiricisindan gecer (oda: EdLvSave, sablon: EdTemplateWrite).

// --- Ne zaman var -------------------------------------------------------------------------------------------------------
typedef struct {
    char cond[64];
    bool enter; // yalniz odaya girince bakilir (oyuncunun gozunun onunde kaybolmaz)
} EdWhen;
static EdWhen EdLvWhen(const char* name) {
    EdWhen w = {"", false};
    char rest[200], word[16] = "";
    EdLvObjectRecord("when", name, rest, sizeof(rest));
    if (rest[0] && strcmp(rest, "on")) (void)sscanf_s(rest, "%63s %15s", w.cond, (unsigned)sizeof(w.cond), word, (unsigned)sizeof(word));
    w.enter = !strcmp(word, "enter");
    return w;
}
static bool EdLvSetWhen(const char* name, const EdWhen* w) { // kosul bos: kayit silinir
    char rest[96];
    if (!w->cond[0]) return EdLvSetObjectRecord("when", name, NULL);
    if (!MagScreenCond(w->cond, NULL)) return EdFail("Koşul okunamadı.");
    snprintf(rest, sizeof(rest), "%s%s", w->cond, w->enter ? " enter" : "");
    return EdLvSetObjectRecord("when", name, rest);
}

// --- Boss arenasi -------------------------------------------------------------------------------------------------------
typedef struct {
    bool on;
    char area[32], music[72], done[64];
} EdArena;
static EdArena EdLvArena(const char* creature) {
    EdArena a = {0};
    char rest[300], copy[300], *w[ED_WORDS];
    EdLvObjectRecord("arena", creature, rest, sizeof(rest));
    a.on = rest[0] != 0;
    const int n = EdWords(rest, copy, sizeof(copy), w);
    for (int k = 0; k + 1 < n; k += 2) {
        if (!strcmp(w[k], "area")) strncpy_s(a.area, sizeof(a.area), w[k + 1], _TRUNCATE);
        if (!strcmp(w[k], "music")) strncpy_s(a.music, sizeof(a.music), w[k + 1], _TRUNCATE);
        if (!strcmp(w[k], "done")) strncpy_s(a.done, sizeof(a.done), w[k + 1], _TRUNCATE);
    }
    return a;
}
static bool EdLvSetArena(const char* creature, const EdArena* a) {
    char rest[260] = "";
    if (!a->on) return EdLvSetObjectRecord("arena", creature, NULL);
    if (a->area[0]) sprintf_s(rest, sizeof(rest), "area %s", a->area);
    if (a->music[0]) snprintf(rest + strlen(rest), sizeof(rest) - strlen(rest), "%smusic %s", rest[0] ? " " : "", a->music);
    if (a->done[0]) snprintf(rest + strlen(rest), sizeof(rest) - strlen(rest), "%sdone %s", rest[0] ? " " : "", a->done);
    return EdLvSetObjectRecord("arena", creature, rest);
}

// --- Ayna, su -----------------------------------------------------------------------------------------------------------
typedef struct {
    bool on, water;
    int show, delay, opacity, dim, floor_; // show: 0 oyuncu ve yaratiklar, 1 yalniz oyuncu, 2 nesneler de; delay ms; -1: olagan
    u32 color;
    char as[72];
} EdMirror;
static EdMirror EdLvMirror(const char* area) {
    EdMirror m = {.opacity = -1, .floor_ = -1};
    char rest[300], copy[300], *w[ED_WORDS];
    EdLvObjectRecord("mirror", area, rest, sizeof(rest));
    m.on = rest[0] != 0;
    const int n = EdWords(rest, copy, sizeof(copy), w);
    for (int k = 0; k < n; ++k) {
        const char* v = k + 1 < n ? w[k + 1] : "0";
        if (!strcmp(w[k], "water")) m.water = true;
        else if (!strcmp(w[k], "player")) m.show = 1;
        else if (!strcmp(w[k], "all")) m.show = 2;
        else if (!strcmp(w[k], "delay")) m.delay = atoi(v), ++k;
        else if (!strcmp(w[k], "opacity")) m.opacity = atoi(v), ++k;
        else if (!strcmp(w[k], "floor")) m.floor_ = atoi(v), ++k;
        else if (!strcmp(w[k], "as")) strncpy_s(m.as, sizeof(m.as), v, _TRUNCATE), ++k;
        else if (!strcmp(w[k], "tint")) m.color = (u32)strtoul(v, NULL, 16), m.dim = k + 2 < n ? atoi(w[k + 2]) : 0, k += 2;
    }
    if (m.opacity < 0) m.opacity = m.water ? 40 : 100;
    return m;
}
static bool EdLvSetMirror(const char* area, const EdMirror* m) {
    char rest[260] = "";
    size_t at = 0;
    if (!m->on) return EdLvSetObjectRecord("mirror", area, NULL);
#define ED_MIRROR_PUT(...) at += (size_t)snprintf(rest + at, sizeof(rest) - at, __VA_ARGS__)
    if (m->water) ED_MIRROR_PUT(" water");
    if (m->show) ED_MIRROR_PUT(m->show == 1 ? " player" : " all");
    if (m->delay > 0) ED_MIRROR_PUT(" delay %d", m->delay);
    if (m->as[0]) ED_MIRROR_PUT(" as %s", m->as);
    if (m->opacity != (m->water ? 40 : 100)) ED_MIRROR_PUT(" opacity %d", m->opacity);
    if (m->dim > 0) ED_MIRROR_PUT(" tint %06X %d", m->color & 0xFFFFFF, m->dim);
    if (m->floor_ >= 0) ED_MIRROR_PUT(" floor %d", m->floor_);
#undef ED_MIRROR_PUT
    return EdLvSetObjectRecord("mirror", area, rest[0] ? rest + 1 : "");
}

// --- Saldirilar ve evreler (sablon) ---------------------------------------------------------------------------------------
typedef struct {
    MagMoveSet set; // zincirin sonucu (taban + bu sablon)
    bool own[MAG_MOVE_LIMIT]; // satir bu sablonda
    bool own_cuts, own_phase[MAG_PHASE_LIMIT];
    char base[64]; // extends; bos: yok
} EdMoves;
static bool EdMoveKey(const char* key) { return !strcmp(key, "move") || !strcmp(key, "phase") || !strcmp(key, "phases"); }
static bool EdMovesChain(const char* text, int depth, EdMoves* m) {
    char line[1024], copy[1024], *w[MAG_FLIP_WORDS];
    char* base = NULL;
    for (const char *p = text, *next; *p; p = next) { // once taban
        next = MagRoomLine(p, line, sizeof(line));
        strcpy_s(copy, sizeof(copy), line);
        copy[strcspn(copy, "#")] = 0;
        if (MagRoomWords(copy, w, MAG_FLIP_WORDS) != 2 || strcmp(w[0], "extends")) continue;
        const int a = EdFindAsset(w[1]);
        if (depth >= 4 || a < 0 || ed.project.entries[a].type != MAG_CONTENT_TEMPLATE) return EdFail("Şablonun tabanı okunamadı.");
        if (!depth) strcpy_s(m->base, sizeof(m->base), w[1]);
        base = malloc(ED_TEMPLATE_BYTES);
        const bool ok = base && EdTemplateDisk(a, base, ED_TEMPLATE_BYTES) && EdMovesChain(base, depth + 1, m);
        free(base);
        if (!ok) return EdFail("Şablonun tabanı okunamadı.");
        break;
    }
    if (!depth) memset(m->own, 0, sizeof(m->own));
    for (const char *p = text, *next; *p; p = next) {
        next = MagRoomLine(p, line, sizeof(line));
        strcpy_s(copy, sizeof(copy), line);
        copy[strcspn(copy, "#")] = 0;
        const int n = MagRoomWords(copy, w, MAG_FLIP_WORDS);
        if (!n || !EdMoveKey(w[0])) continue;
        const int before = m->set.count;
        int gone = -1;
        if (!strcmp(w[0], "move") && n == 3 && !strcmp(w[2], "none"))
            for (int i = 0; i < before; ++i)
                if (!strcmp(m->set.move[i].name, w[1])) gone = i;
        const char* say = MagMoveField(&m->set, w, n);
        if (say) return EdFail(say);
        if (depth) continue;
        if (gone >= 0) memmove(m->own + gone, m->own + gone + 1, (size_t)(before - gone - 1) * sizeof(bool)), m->own[before - 1] = false;
        else if (!strcmp(w[0], "move")) {
            for (int i = 0; i < m->set.count; ++i)
                if (!strcmp(m->set.move[i].name, w[1])) m->own[i] = true;
        } else if (!strcmp(w[0], "phases")) m->own_cuts = true;
        else m->own_phase[atoi(w[1]) - 1] = true;
    }
    return true;
}
static bool EdMovesLoad(int asset, EdMoves* m) {
    memset(m, 0, sizeof(*m));
    MagMoveSetDefault(&m->set);
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_TEMPLATE) return EdFail("Şablon seç.");
    char* text = malloc(ED_TEMPLATE_BYTES);
    EdEngineData(); // hasar turleri ve basvurular projeden
    const bool ok = text && EdTemplateDisk(asset, text, ED_TEMPLATE_BYTES) && EdMovesChain(text, 0, m);
    free(text);
    return ok;
}
// Saldirinin satiri: olagan degerler yazilmaz (dosya okunur kalir).
static void EdMoveLine(const MagMove* m, char* out, size_t cap) {
    size_t at = 0;
    const f32 reach = m->shape == MAG_MOVE_ARC ? 70.0f : 220.0f, active = m->shape == MAG_MOVE_CHARGE ? 0.35f : 0.12f;
    const f32 high = m->shape == MAG_MOVE_NONE ? 600.0f : m->shape == MAG_MOVE_CIRCLE && m->at_player ? 400.0f : m->shape == MAG_MOVE_CIRCLE ? m->radius : m->reach;
#define ED_MOVE_PUT(...) at += (size_t)snprintf(out + at, at < cap ? cap - at : 0, __VA_ARGS__)
#define ED_MOVE_MS(word, value, usual) \
    if (fabsf((value) - (usual)) > 0.0004f) ED_MOVE_PUT(" " word " %d", (int)((value) * 1000 + 0.5f))
    ED_MOVE_PUT("move %s shape %s", m->name, mag_move_shapes[m->shape]);
    if (m->from != 1 || m->to != MAG_PHASE_LIMIT) {
        if (m->from == m->to) ED_MOVE_PUT(" phase %d", m->from);
        else ED_MOVE_PUT(" phase %d-%d", m->from, m->to);
    }
    if (m->low > 0 || fabsf(m->high - high) > 0.5f) ED_MOVE_PUT(" range %.10g %.10g", (double)m->low, (double)m->high);
    ED_MOVE_MS("windup", m->windup, 0.6f);
    ED_MOVE_MS("active", m->active, active);
    ED_MOVE_MS("recover", m->recover, 0.4f);
    ED_MOVE_MS("cooldown", m->cooldown, 0.0f);
    if (m->shape != MAG_MOVE_CIRCLE && m->shape != MAG_MOVE_NONE && fabsf(m->reach - reach) > 0.5f) ED_MOVE_PUT(" reach %.10g", (double)m->reach);
    if (m->shape == MAG_MOVE_ARC && fabsf(m->half_angle - 45) > 0.4f) ED_MOVE_PUT(" angle %.10g", (double)m->half_angle * 2);
    if (m->shape == MAG_MOVE_CIRCLE) ED_MOVE_PUT(" radius %.10g%s", (double)m->radius, m->at_player ? " at player" : "");
    if ((m->shape == MAG_MOVE_LINE || m->shape == MAG_MOVE_CHARGE) && fabsf(m->width - 40) > 0.5f) ED_MOVE_PUT(" width %.10g", (double)m->width);
    if (m->track) ED_MOVE_PUT(" track");
    if (m->damage > 0) ED_MOVE_PUT(" damage %d", m->damage);
    if (m->type > 0 && m->type <= ed.project.damage_count) ED_MOVE_PUT(" type %s", ed.project.damages[m->type - 1].name);
    if (m->push != 0) ED_MOVE_PUT(" push %.10g", (double)m->push);
    ED_MOVE_MS("stun", m->stun, 0.0f);
    if (m->shape == MAG_MOVE_CHARGE) ED_MOVE_MS("crash", m->crash, 0.0f);
    if (m->clip[0]) ED_MOVE_PUT(" clip %s", m->clip);
    if (m->hit > 0) ED_MOVE_PUT(" hit %d", m->hit);
    if (m->event[0]) ED_MOVE_PUT(" event %s", m->event);
    if (m->summon[0]) ED_MOVE_PUT(" summon %s %d", m->summon, m->summon_count < 1 ? 1 : m->summon_count);
    if (m->color != 0xE2574C) ED_MOVE_PUT(" color %06X", m->color & 0xFFFFFF);
#undef ED_MOVE_MS
#undef ED_MOVE_PUT
}
static void EdPhaseLine(int phase, const MagPhaseDef* p, char* out, size_t cap) {
    size_t at = (size_t)snprintf(out, cap, "phase %d", phase + 1);
#define ED_PHASE_PUT(...) at += (size_t)snprintf(out + at, at < cap ? cap - at : 0, __VA_ARGS__)
    ED_PHASE_PUT(" speed %d damage %d rate %d", p->speed, p->damage, p->rate); // hepsi: tabanin degerini de ezer
    if (p->time > 0) ED_PHASE_PUT(" time %d", (int)(p->time * 1000 + 0.5f));
    if (p->clip[0]) ED_PHASE_PUT(" clip %s", p->clip);
    if (p->event[0]) ED_PHASE_PUT(" event %s", p->event);
    if (p->music[0]) ED_PHASE_PUT(" music %s", p->music);
#undef ED_PHASE_PUT
}
// Sablon metninde 'w0 w1' ile baslayan satir (w1 NULL: yalniz w0) degisir; yoksa sona eklenir; line NULL: silinir.
static bool EdMoveStore(int asset, const char* w0, const char* w1, const char* line) {
    char* text = malloc(ED_TEMPLATE_BYTES);
    char* next = malloc(ED_TEMPLATE_BYTES);
    size_t at = 0;
    bool ok = text && next && EdTemplateDisk(asset, text, ED_TEMPLATE_BYTES), done = false;
    if (text && next && !ok) (void)EdFail("Şablon okunamadı.");
    for (const char* p = ok ? text : ""; *p && ok;) {
        const char* end = strchr(p, '\n');
        const size_t len = end ? (size_t)(end - p) : strlen(p);
        char a[32] = "", b[48] = "";
        (void)sscanf_s(p, "%31s %47s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b));
        if (*p != '\n' && *p != '\r' && !strcmp(a, w0) && (!w1 || !strcmp(b, w1))) {
            const size_t size = line && !done ? strlen(line) : 0;
            ok = at + size + 2 < ED_TEMPLATE_BYTES;
            if (ok && size) memcpy(next + at, line, size), at += size, next[at++] = '\n';
            done = true;
        } else {
            ok = at + len + 2 < ED_TEMPLATE_BYTES;
            if (ok) memcpy(next + at, p, len), at += len, next[at++] = '\n';
        }
        p += len + (end ? 1 : 0);
    }
    if (ok && !done && line) {
        const size_t size = strlen(line);
        ok = at + size + 2 < ED_TEMPLATE_BYTES;
        if (ok) memcpy(next + at, line, size), at += size, next[at++] = '\n';
    }
    if (ok) next[at] = 0;
    else (void)(at && EdFail("Şablon dosyası 16 KB sınırını aştı."));
    ok = ok && EdTemplateWrite(asset, next);
    free(text), free(next);
    return ok;
}
static int EdMoveFind(const EdMoves* m, const char* name) {
    for (int i = 0; i < m->set.count; ++i)
        if (!strcmp(m->set.move[i].name, name)) return i;
    return -1;
}
// name: degisen saldiri (bos: yeni). Adi da degisebilir (tabandan gelen saldirinin adi degismez).
static bool EdMoveSet(int asset, const char* name, const MagMove* next) {
    EdMoves m;
    char line[1024];
    if (!EdMovesLoad(asset, &m)) return false;
    const int at = name[0] ? EdMoveFind(&m, name) : -1;
    if (!MagPlainName(next->name)) return EdFail("Saldırının adı: küçük harf, rakam ve _ (boşluksuz).");
    if (strcmp(name, next->name) && EdMoveFind(&m, next->name) >= 0) return EdFail("Bu adla bir saldırı var.");
    if (at < 0 && m.set.count == MAG_MOVE_LIMIT) return EdFail("En çok 12 saldırı.");
    if (at >= 0 && strcmp(name, next->name) && m.base[0]) {
        EdMoves base;
        if (EdMovesLoad(EdFindAsset(m.base), &base) && EdMoveFind(&base, name) >= 0) return EdFail("Tabandan gelen saldırının adı değişmez.");
    }
    EdMoveLine(next, line, sizeof(line));
    return EdMoveStore(asset, "move", at >= 0 ? name : next->name, line);
}
static bool EdMoveDelete(int asset, const char* name) {
    EdMoves m, base;
    char line[64];
    if (!EdMovesLoad(asset, &m) || EdMoveFind(&m, name) < 0) return EdFail("Saldırı bulunamadı.");
    const bool below = m.base[0] && EdMovesLoad(EdFindAsset(m.base), &base) && EdMoveFind(&base, name) >= 0;
    sprintf_s(line, sizeof(line), "move %s none", name);
    return EdMoveStore(asset, "move", name, below ? line : NULL);
}
// Sirasi degisir (dovus saldirilari bu sirayla dener): yalniz bu sablonda yazili komsuyla yer degistirir.
static bool EdMoveShift(int asset, const char* name, int by) {
    EdMoves m;
    char a[1024], b[1024];
    if (!EdMovesLoad(asset, &m)) return false;
    const int at = EdMoveFind(&m, name), to = at + by;
    if (at < 0 || to < 0 || to >= m.set.count) return false;
    if (!m.own[at] || !m.own[to]) return EdFail("Tabandan gelen saldırıların sırası tabanda değişir.");
    EdMoveLine(&m.set.move[at], a, sizeof(a));
    EdMoveLine(&m.set.move[to], b, sizeof(b));
    return EdMoveStore(asset, "move", m.set.move[at].name, "move zz_yer_tutucu shape none") &&
           EdMoveStore(asset, "move", m.set.move[to].name, a) && EdMoveStore(asset, "move", "zz_yer_tutucu", b);
}
// Evre sayisi (1: evresiz). Esikler can yuzdesi, azalan.
static bool EdPhaseCuts(int asset, const int* cut, int count) {
    char line[64] = "phases";
    for (int i = 0; i < count; ++i) snprintf(line + strlen(line), sizeof(line) - strlen(line), " %d", cut[i]);
    EdMoves m;
    if (!EdMovesLoad(asset, &m)) return false;
    if (!count) strcpy_s(line, sizeof(line), "phases none");
    return EdMoveStore(asset, "phases", NULL, count || m.base[0] ? line : NULL);
}
static bool EdPhaseSet(int asset, int phase, const MagPhaseDef* p) {
    char line[400], number[8];
    if (phase < 0 || phase >= MAG_PHASE_LIMIT) return false;
    EdPhaseLine(phase, p, line, sizeof(line));
    sprintf_s(number, sizeof(number), "%d", phase + 1);
    return EdMoveStore(asset, "phase", number, line);
}
// Hazir saldirilar: secince calisir, sonra ayarlanir.
typedef struct {
    const char *label, *name;
    MagMove move;
} EdMovePreset;
static const EdMovePreset ed_move_presets[] = {
    {"Savurma (önündeki yay)", "savurma", {.shape = MAG_MOVE_ARC, .windup = 0.5f, .active = 0.12f, .recover = 0.4f, .reach = 90, .half_angle = 60, .high = 90, .push = 60}},
    {"Yere vurma (çevresindeki daire)", "yere_vurma", {.shape = MAG_MOVE_CIRCLE, .windup = 0.8f, .active = 0.15f, .recover = 0.6f, .cooldown = 3, .radius = 130, .high = 130, .push = 120}},
    {"Atılma (duvara çarpınca sersemler)", "atilma", {.shape = MAG_MOVE_CHARGE, .windup = 0.7f, .active = 0.45f, .recover = 0.6f, .cooldown = 4, .reach = 360, .width = 60, .low = 120, .high = 420, .push = 160, .crash = 1.2f}},
    {"Düz vuruş (çizgi: ışın, diken, mızrak)", "duz_vurus", {.shape = MAG_MOVE_LINE, .windup = 0.7f, .active = 0.15f, .recover = 0.5f, .cooldown = 2.5f, .reach = 320, .width = 50, .high = 320}},
    {"Oyuncunun altından patlama", "patlama", {.shape = MAG_MOVE_CIRCLE, .at_player = true, .track = true, .windup = 0.9f, .active = 0.15f, .recover = 0.4f, .cooldown = 5, .radius = 80, .high = 600}},
    {"Yardımcı çağırma", "cagirma", {.shape = MAG_MOVE_NONE, .windup = 1.0f, .active = 0.1f, .recover = 0.5f, .cooldown = 12, .high = 900, .summon_count = 2}},
    {"Yalnız olay (betikte yazılır)", "ozel", {.shape = MAG_MOVE_NONE, .windup = 0.8f, .active = 0.1f, .recover = 0.4f, .cooldown = 6, .high = 600}},
};
enum { ED_MOVE_PRESETS = sizeof(ed_move_presets) / sizeof(*ed_move_presets) };
// Hazir saldiriyi ekler; ad doluysa _2. Donus: yeni saldirinin adi out'ta.
static bool EdMoveAdd(int asset, int preset, char* out, size_t cap) {
    EdMoves m;
    if (preset < 0 || preset >= ED_MOVE_PRESETS || !EdMovesLoad(asset, &m)) return false;
    MagMove next = ed_move_presets[preset].move;
    next.from = 1, next.to = MAG_PHASE_LIMIT, next.color = 0xE2574C;
    if (!next.radius) next.radius = 60;
    if (!next.half_angle) next.half_angle = 45;
    if (!next.width) next.width = 40;
    if (!next.reach) next.reach = next.shape == MAG_MOVE_ARC ? 70.0f : 220.0f;
    for (int k = 1; k < 100; ++k) {
        snprintf(next.name, sizeof(next.name), k > 1 ? "%s_%d" : "%s", ed_move_presets[preset].name, k);
        if (EdMoveFind(&m, next.name) < 0) break;
    }
    if (next.summon_count) { // ilk baska dusman sablonu
        for (int a = 0; a < ed.project.count && !next.summon[0]; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_TEMPLATE && a != asset) snprintf(next.summon, sizeof(next.summon), "@%.70s", ed.project.entries[a].id);
        if (!next.summon[0]) return EdFail("Çağırmak için projede başka bir yaratık şablonu olmalı.");
    }
    strcpy_s(out, cap, next.name);
    return EdMoveSet(asset, "", &next);
}
