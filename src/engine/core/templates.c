// Sablonlar (MAG_TEMPLATE 1): Spawn(x, y, TEMPLATE_X) ve oda kaydi spawn; tabandan alan alma, yaratiga ozel farklar.
// v2.c icinden eklenir.
// ---------------------------------------------------------------------------
// Sablonlar: Spawn(x, y, TEMPLATE_*). MAG_TEMPLATE 1 dosyasi nesneyi tek yerde tarif eder.
// ---------------------------------------------------------------------------
typedef struct {
    int kind; // 0 prop, 1 enemy, 2 area
    f32 w, d;
    int set[PROPERTY_COUNT];
    f32 value[PROPERTY_COUNT];
    int behavior;
    f32 bx, by; // 1 patrol (goreli), 2 guard, 3 follow
    bool stat_set[MAG_STAT_LIMIT]; // projenin statlari (Eksikler 6): 'zirh 25'
    f32 stat[MAG_STAT_LIMIT];
    MagMoveSet moves; // saldirilar ve evreler (boss.c, Eksikler 16)
} MagTemplate;
static bool MagTemplateFail(const char* file, int line, const char* reason) {
    sprintf_s(mag_event_error, sizeof(mag_event_error), "TEMPLATE %.60s:%d / %.60s", file ? file : "(null)", line, reason);
    return false;
}
static bool MagParseTemplate(const char* file, MagTemplate* t, int depth);
// Tek alan: sablon satiri ya da spawn farki (w[0] alan adi, en fazla 3 deger).
#define MAG_TEMPLATE_BYTES 16384 // sablon dosyasi (saldiri satirlariyla uzar)
static bool MagTemplateField(const char* file, int line, MagTemplate* t, char** w, int n) {
    f32 a = 0, b = 0;
    if (!strcmp(w[0], "move") || !strcmp(w[0], "phases") || !strcmp(w[0], "phase")) {
        if (!strcmp(file, "spawn")) return MagTemplateFail(file, line, "move and phase belong to the template");
        const char* say = MagMoveField(&t->moves, w, n);
        return say ? MagTemplateFail(file, line, say) : true;
    }
    if (!strcmp(w[0], "kind")) {
        static const char* kinds[] = {"prop", "enemy", "area"};
        int k = 0;
        for (; k < 3 && n == 2; ++k)
            if (!strcmp(w[1], kinds[k])) break;
        if (n != 2 || k == 3) return MagTemplateFail(file, line, "kind prop|enemy|area");
        t->kind = k;
    } else if (!strcmp(w[0], "size")) {
        if (n != 3 || !MagNumber(w[1], &a) || !MagNumber(w[2], &b) || a <= 0 || b <= 0)
            return MagTemplateFail(file, line, "size width depth");
        t->w = a;
        t->d = b;
    } else if (!strcmp(w[0], "patrol") || !strcmp(w[0], "guard") || !strcmp(w[0], "follow")) {
        bool patrol = w[0][0] == 'p';
        if (n != (patrol ? 3 : 2) || !MagNumber(w[1], &a) || (patrol && !MagNumber(w[2], &b)))
            return MagTemplateFail(file, line, "patrol dx dy / guard radius / follow distance");
        t->behavior = patrol ? 1 : a <= 0 ? 0 : w[0][0] == 'g' ? 2 : 3; // guard 0: tabandaki davranis kapanir (hep saldirir)
        t->bx = a;
        t->by = patrol ? b : 0;
    } else if (!strcmp(w[0], "animation") || !strcmp(w[0], "sprite")) {
        bool anim = w[0][0] == 'a';
        if (n == 2 && !strcmp(w[1], "none")) { // tabandaki animasyon/resim kapanir
            t->set[anim ? ANIMATION : SPRITE] = 0;
            return true;
        }
        int k = n == 2 ? MagContentOrdinal(w[1], anim ? MAG_CONTENT_ANIMATION : MAG_CONTENT_IMAGE) : -1;
        if (k < 0) return MagTemplateFail(file, line, anim ? "animation @anim.id|none" : "sprite @image.id|none");
        int p = anim ? ANIMATION : SPRITE;
        t->set[p] = 1;
        t->value[p] = (f32)k;
    } else if (!strcmp(w[0], "boss")) {
        // boss 1: boss olarak isaretle; boss brute|duelist|hunter: hazir stil (can, hasar, hiz, evre).
        static const char* styles[] = {"brute", "duelist", "hunter"};
        int k = 0;
        for (; k < 3 && n == 2; ++k)
            if (!strcmp(w[1], styles[k])) break;
        if (n == 2 && !strcmp(w[1], "0")) // tabandaki boss kapanir
            t->set[BOSS] = t->set[BOSS_STYLE] = 0;
        else if (n == 2 && !strcmp(w[1], "1")) {
            t->set[BOSS] = 1;
            t->value[BOSS] = 1;
        } else if (n != 2 || k == 3)
            return MagTemplateFail(file, line, "boss 0|1|brute|duelist|hunter");
        else {
            t->set[BOSS_STYLE] = 1;
            t->value[BOSS_STYLE] = (f32)k;
        }
    } else if (!strcmp(w[0], "color")) {
        char* end = NULL;
        long c = n == 2 ? strtol(w[1], &end, 16) : -1;
        if (n != 2 || !end || *end || c < 0 || c > 0xFFFFFF) return MagTemplateFail(file, line, "color RRGGBB");
        t->set[COLOR] = 1;
        t->value[COLOR] = (f32)c;
    } else if (!strcmp(w[0], "damage_type")) { // tur adi ya da sirasi
        int k = n == 2 ? MagDamageTypeByName(w[1]) : 0;
        if (!k && (n != 2 || strcmp(w[1], "none")))
            return MagTemplateFail(file, line, "damage_type name|none (project.mag damage)");
        t->set[DAMAGE_TYPE] = 1;
        t->value[DAMAGE_TYPE] = (f32)k;
    } else if (MagStatByName(w[0]) >= 0) {
        int k = MagStatByName(w[0]);
        if (n != 2 || !MagNumber(w[1], &a) || a < mag_project.stats[k].low || a > mag_project.stats[k].high)
            return MagTemplateFail(file, line, "stat value outside its min..max");
        t->stat_set[k] = true;
        t->stat[k] = a;
    } else {
        int p = MagPropertyByName(w[0]);
        if (p < 0 || n != 2 || !MagNumber(w[1], &a)) return MagTemplateFail(file, line, "unknown field or value");
        t->set[p] = 1;
        t->value[p] = a;
    }
    return true;
}
// Metinden sablon (editor kaydetmeden dogrular); extends zinciri diskten okunur.
static bool MagParseTemplateText(const char* file, char* text, MagTemplate* t, int depth) {
    int line = 0;
    bool header = false;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* w[56];
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word; word = strtok_s(NULL, " \t\r", &context)) {
            if (n == (n && (!strcmp(w[0], "move") || !strcmp(w[0], "phase")) ? 56 : 4))
                return MagTemplateFail(file, line, "too many fields");
            w[n++] = word;
        }
        if (!n) continue;
        if (!header) {
            if (n != 2 || strcmp(w[0], "MAG_TEMPLATE") || strcmp(w[1], "1"))
                return MagTemplateFail(file, line, "expected MAG_TEMPLATE 1");
            header = true;
            continue;
        }
        if (!strcmp(w[0], "extends")) {
            const char* base = n == 2 ? MagContentPath(w[1], MAG_CONTENT_TEMPLATE) : NULL;
            if (base && file && !strcmp(base, file)) return MagTemplateFail(file, line, "a template cannot extend itself");
            if (!base || !MagParseTemplate(base, t, depth + 1))
                return depth ? false : MagTemplateFail(file, line, "extends @template.id");
        } else if (!MagTemplateField(file, line, t, w, n))
            return false;
    }
    return header || MagTemplateFail(file, line, "missing MAG_TEMPLATE header");
}
static bool MagParseTemplate(const char* file, MagTemplate* t, int depth) {
    if (!file) return MagTemplateFail(file, 0, "unknown template");
    if (depth > 4) return MagTemplateFail(file, 0, "extends chain deeper than 4");
    char text[MAG_TEMPLATE_BYTES];
    if (!MagReadDataText(file, text, sizeof(text))) return MagTemplateFail(file, 0, "cannot read template");
    return MagParseTemplateText(file, text, t, depth);
}
// Nesneye ozel fark (Asama 21.5): "alan=deger", birden cok deger virgulle (patrol=80,0). Sablon degisince fark korunur;
// farki olmayan alan sablondan gelir. kind ve extends sablona aittir.
static bool MagSpawnOverride(MagTemplate* t, const char* word) {
    char copy[96];
    if (strlen(word) >= sizeof(copy)) return MagTemplateFail("spawn", 0, "override too long");
    strcpy_s(copy, sizeof(copy), word);
    char* eq = strchr(copy, '=');
    if (!eq || eq == copy || !eq[1]) return MagTemplateFail("spawn", 0, "override field=value");
    *eq = 0;
    char* w[4];
    int n = 1;
    w[0] = copy;
    char* context = NULL;
    for (char* v = strtok_s(eq + 1, ",", &context); v; v = strtok_s(NULL, ",", &context)) {
        if (n == 4) return MagTemplateFail("spawn", 0, "override has too many values");
        w[n++] = v;
    }
    if (!strcmp(w[0], "kind") || !strcmp(w[0], "extends"))
        return MagTemplateFail("spawn", 0, "kind and extends belong to the template");
    return MagTemplateField("spawn", 0, t, w, n);
}
// Sablon + farklar: nesne kurulmadan once butun degerler cozulur (editor ayni yolu dogrulamada kullanir).
static bool MagSpawnResolve(int template_id, char** overrides, int count, MagTemplate* t) {
    const char* file = MagContentFileAt(MAG_CONTENT_TEMPLATE, template_id);
    memset(t, 0, sizeof(*t));
    t->w = 40;
    t->d = 30;
    MagMoveSetDefault(&t->moves);
    if (!file) {
        MagEventFail("SPAWN: UNKNOWN TEMPLATE - CHECK project.mag");
        return false;
    }
    if (!MagParseTemplate(file, t, 0)) return false;
    for (int i = 0; i < count; ++i)
        if (!MagSpawnOverride(t, overrides[i])) return false;
    return true;
}
// Oteki yuz (room_text.c): yaratigin gorusteki taban eni ve yone bagli farklari. w: spawn kaydi; farklar yerinde ters cevrilir,
// sablondan gelen devriye ve resim icin satira eklenecek farklar extra'ya yazilir.
static bool MagSpawnFlipFields(char** w, int n, f32* width, char* extra, size_t cap) {
    static MagTemplate t;
    static char changed[56][96];
    const int id = MagContentOrdinal(w[4], MAG_CONTENT_TEMPLATE);
    if (id < 0 || !MagSpawnResolve(id, w + 5, n - 5, &t)) return false;
    *width = t.kind == 1 ? 30 : t.w;
    if (!extra) return true;
    bool patrol = false, flip = false;
    for (int k = 5; k < n && k < 56; ++k) {
        f32 a = 0, b = 0;
        if (sscanf_s(w[k], "patrol=%f,%f", &a, &b) == 2)
            sprintf_s(changed[k], 96, "patrol=%.10g,%.10g", (double)(a ? -a : 0), (double)b), patrol = true;
        else if (sscanf_s(w[k], "rotation=%f", &a) == 1)
            sprintf_s(changed[k], 96, "rotation=%.10g", (double)(a ? -a : 0));
        else if (sscanf_s(w[k], "facing=%f", &a) == 1)
            sprintf_s(changed[k], 96, "facing=%d", a == 1 ? 2 : a == 2 ? 1 : (int)a);
        else if (sscanf_s(w[k], "flip=%f", &a) == 1)
            strcpy_s(changed[k], 96, a != 0 ? "flip=0" : "flip=1"), flip = true;
        else
            continue;
        w[k] = changed[k];
    }
    if (t.behavior == 1 && !patrol && t.bx != 0) sprintf_s(extra, cap, " patrol=%.10g,%.10g", (double)-t.bx, (double)t.by);
    if (t.set[SPRITE] && !t.set[ANIMATION] && !flip)
        strcat_s(extra, cap, t.set[FLIP] && t.value[FLIP] != 0 ? " flip=0" : " flip=1");
    return true;
}
static bool MagTemplateMoves(int template_id, MagMoveSet* out) { // boss.c onbellegi
    static MagTemplate t;
    if (!MagSpawnResolve(template_id, NULL, 0, &t)) return false;
    *out = t.moves;
    return true;
}
int Spawn(f32 x, f32 y, int template_id) {
    return MagSpawnWith(x, y, template_id, NULL, 0);
}
static int MagSpawnWith(f32 x, f32 y, int template_id, char** overrides, int count) {
    MagTemplate t;
    if (!MagSpawnResolve(template_id, overrides, count, &t)) return -1;
    int object = t.kind == 1 ? Enemy(x, y) : t.kind == 2 ? Area(x, y, t.w, t.d) : Prop(x, y, t.w, t.d);
    if (object < 0) {
        MagEventFail("SPAWN: OBJECT DOES NOT FIT HERE");
        return -1;
    }
    // Sira onemli: azami can once, can sonra; boss stili kendi degerlerini kurar, sonra ozel degerler.
    static const int order[] = {BOSS_STYLE,    MAX_HEALTH,   HEALTH,    DAMAGE,      SPEED,        BOSS,
                                PHASE_AT,      HEIGHT,       SCALE,     COLOR,       VISIBLE,      FACING,
                                GROUP,         LIFETIME,     ANIMATION, SPRITE,      LAYER,        ROTATION,
                                FLIP,          LOW,          JUMP,      DAMAGE_TYPE, DAMAGE_TAKEN, ATTACK_RANGE,
                                ATTACK_WINDUP, ATTACK_DELAY, SURRENDER, PALETTE,     REFLECTION,   PRESENT};
    if (t.kind == 1 && t.set[HEALTH] && !t.set[MAX_HEALTH] && t.value[HEALTH] > Get(object, MAX_HEALTH)) {
        t.set[MAX_HEALTH] = true; // yalniz 'health 500' yazildi: azami can da odur (eskiden 60'ta kalirdi)
        t.value[MAX_HEALTH] = t.value[HEALTH];
    }
    for (size_t k = 0; k < sizeof(order) / sizeof(order[0]); ++k) {
        int p = order[k];
        if (t.kind != 1 && (p == BOSS_STYLE || p == BOSS || p == PHASE_AT || p == MAX_HEALTH || p == HEALTH || p == DAMAGE ||
                            p == ANIMATION || p == JUMP || p == DAMAGE_TYPE || p == DAMAGE_TAKEN || p == ATTACK_RANGE ||
                            p == ATTACK_WINDUP || p == ATTACK_DELAY || p == SURRENDER))
            continue; // yalniz dusmanin alanlari: tur degisince odayi bozmaz, dusmana donunce geri gelir
        if ((p == PHASE_AT && !t.set[BOSS] && !t.set[BOSS_STYLE]) || (p == GROUP && t.kind == 2) || (p == LOW && t.kind != 0))
            continue;
        if (t.set[p] && !Set(object, p, t.value[p])) {
            char text[80];
            sprintf_s(text, sizeof(text), "SPAWN: %s VALUE REJECTED", mag_property_names[p]);
            MagEventFail(text);
            Remove(object);
            return -1;
        }
    }
    mag_spawn_companion = t.kind == 1 && t.set[COMPANION] ? Clamp(roundf(t.value[COMPANION]), 0, 2) : 0;
    for (int k = 0; k < mag_project.stat_count && t.kind == 1; ++k)
        if (t.stat_set[k]) (void)MagStatSet(object, k, t.stat[k]);
    if (t.kind == 1 && MagRegionFactor(HEALTH) != 1) { // bolgenin sertligi: canla dogar (Eksikler 16)
        MagEnemy* e = &mag_enemies[MagObjectSlot(object)];
        const f32 k = MagRegionFactor(HEALTH);
        e->maximum = (int)Clamp(roundf((f32)e->maximum * k), 1, 1000000);
        e->life = (int)Clamp(roundf((f32)e->life * k), 1, (f32)e->maximum);
    }
    if (t.kind == 1) mag_enemies[MagObjectSlot(object)].template_id = template_id + 1; // saldirilari ve evreleri sablonda
    const MagProp* p = &mag_props[MagObjectSlot(object)];
    if (t.behavior == 1) // goreli: oldugu yerden (dusmanin kutusu ayaginda, y'nin 32 altinda; eskiden egik yururdu)
        (void)Patrol(object, p->x + t.bx, p->y + t.by);
    else if (t.behavior == 2)
        (void)Guard(object, t.bx);
    else if (t.behavior == 3)
        (void)Follow(object, PLAYER, t.bx);
    return object;
}
