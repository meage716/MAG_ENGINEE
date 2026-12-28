// Ara sahne oynaticisi (Eksikler 8). Dosya bicimi ve sinirlar cinema.h'de. Uc bolum: ayristirici (motor, editor ve denetim
// ortak), saf cizim (sahnenin herhangi bir ani: oyun, editor tuvali ve ekranlarin arkasi ayni fonksiyon) ve oynatma (durum).
// --- Ayristirici ------------------------------------------------------------------------------------------------------
static bool MagCineFail(MagCinemaDef* d, int line, const char* reason) {
    if (line > 0)
        sprintf_s(d->error, sizeof(d->error), "CINEMA line %d: %.120s", line, reason);
    else
        sprintf_s(d->error, sizeof(d->error), "CINEMA: %.120s", reason);
    d->line = line;
    return d->ok = false;
}
// Siradaki kelime; "..." icinde bosluk olabilir (\" ve \\ kacisi). Satir bittiyse false.
static bool MagCineWord(const char** at, char* out, size_t cap) {
    const char* p = *at;
    while (*p == ' ' || *p == '\t') ++p;
    if (!*p) return false;
    size_t n = 0;
    if (*p == '"') {
        for (++p; *p && *p != '"'; ++p) {
            if (*p == '\\' && (p[1] == '"' || p[1] == '\\')) ++p;
            if (n + 1 < cap) out[n++] = *p;
        }
        if (*p == '"') ++p;
    } else
        for (; *p && *p != ' ' && *p != '\t'; ++p)
            if (n + 1 < cap) out[n++] = *p;
    out[n] = 0;
    *at = p;
    return true;
}
static const char* MagCineRest(const char* p) {
    while (*p == ' ' || *p == '\t') ++p;
    return p;
}
static bool MagCineNumber(const char* s, f32* out) {
    char* end = NULL;
    f32 v = strtof(s, &end);
    if (!end || end == s || *end || !isfinite(v) || fabsf(v) > 1.0e6f) return false;
    *out = v;
    return true;
}
static bool MagCineInt(const char* s, int low, int high, int* out) {
    char* end = NULL;
    long v = strtol(s, &end, 10);
    if (!end || end == s || *end || v < low || v > high) return false;
    *out = (int)v;
    return true;
}
static int MagCineIndex(const char* s, const char* const* list, int n) {
    for (int i = 0; i < n; ++i)
        if (!strcmp(s, list[i])) return i;
    return -1;
}
static int MagCineLayerOf(const MagCinemaDef* d, const char* name) {
    if (!strcmp(name, "camera")) return MAG_CINE_CAMERA;
    for (int i = 0; i < d->layer_count; ++i)
        if (!strcmp(d->layers[i].name, name)) return i;
    return -2;
}
static bool MagCineName(const char* s) { // katman, isaret ve alt yazi adi
    if (!*s || strlen(s) >= 32) return false;
    for (; *s; ++s)
        if (!isalnum((unsigned char)*s) && *s != '_') return false;
    return true;
}
static bool MagCineLayerLine(MagCinemaDef* d, const char* p, int line) {
    char kind[16], word[72];
    if (d->layer_count == MAG_CINE_LAYERS) return MagCineFail(d, line, "at most 64 layers");
    MagCineLayer* l = &d->layers[d->layer_count];
    memset(l, 0, sizeof(*l));
    l->line = line;
    l->depth = l->size = l->speed = 100;
    l->align = 1;
    l->color = 0xEBE9E3;
    if (!MagCineWord(&p, l->name, sizeof(l->name)) || !MagCineName(l->name) || !strcmp(l->name, "camera"))
        return MagCineFail(d, line, "layer NAME image|anim|color|text ... (letters, digits, _)");
    if (MagCineLayerOf(d, l->name) != -2) return MagCineFail(d, line, "layer name used twice");
    if (!MagCineWord(&p, kind, sizeof(kind)) || (l->kind = MagCineIndex(kind, mag_cine_layers, MAG_CL_KINDS)) < 0)
        return MagCineFail(d, line, "layer kind: image, anim, color or text");
    if (l->kind == MAG_CL_TEXT || l->kind == MAG_CL_COLOR) l->depth = 0; // kamerayla gitmez (secenek depth ile gider)
    if (l->kind == MAG_CL_TEXT) {
        p = MagCineRest(p);
        if (strlen(p) >= sizeof(l->text)) return MagCineFail(d, line, "text layer: at most 255 bytes");
        strcpy_s(l->text, sizeof(l->text), p);
    } else if (l->kind == MAG_CL_COLOR) {
        if (!MagCineWord(&p, word, sizeof(word)) || !MagWindowHex(word, &l->color))
            return MagCineFail(d, line, "layer NAME color RRGGBB");
    } else {
        if (!MagCineWord(&p, l->ref, sizeof(l->ref)) || l->ref[0] != '@')
            return MagCineFail(d, line, "layer NAME image @image.x / anim @anim.x [clip] [once]");
        while (l->kind == MAG_CL_ANIM && MagCineWord(&p, word, sizeof(word))) {
            if (!strcmp(word, "once"))
                l->once = true;
            else if (!l->clip[0] && strlen(word) < sizeof(l->clip))
                strcpy_s(l->clip, sizeof(l->clip), word);
            else
                return MagCineFail(d, line, "layer NAME anim @anim.x [clip] [once]");
        }
    }
    ++d->layer_count;
    return true;
}
static bool MagCineOptionLine(MagCinemaDef* d, const char* p, int line) {
    char word[96];
    int at = MagCineWord(&p, word, sizeof(word)) ? MagCineLayerOf(d, word) : -2;
    if (at < 0) return MagCineFail(d, line, "option: unknown layer");
    MagCineLayer* l = &d->layers[at];
    while (MagCineWord(&p, word, sizeof(word))) {
        char* v = strchr(word, '=');
        bool good = v != NULL;
        if (v) {
            *v++ = 0;
            if (!strcmp(word, "depth"))
                good = MagCineInt(v, -400, 400, &l->depth);
            else if (!strcmp(word, "size"))
                good = MagCineInt(v, 5, 400, &l->size);
            else if (!strcmp(word, "speed"))
                good = MagCineInt(v, 1, 1000, &l->speed);
            else if (!strcmp(word, "palette")) // cizimin paleti (28.4)
                good = MagCineInt(v, 0, 255, &l->palette);
            else if (!strcmp(word, "from"))
                good = MagCineInt(v, 0, MAG_CINE_MAX_MS, &l->from);
            else if (!strcmp(word, "to"))
                good = MagCineInt(v, 0, MAG_CINE_MAX_MS, &l->to);
            else if (!strcmp(word, "tile"))
                good = (l->tile = MagCineIndex(v, mag_cine_tiles, 4)) >= 0;
            else if (!strcmp(word, "align"))
                good = (l->align = MagCineIndex(v, mag_cine_aligns, 3)) >= 0;
            else if (!strcmp(word, "view"))
                good = (l->view = MagCineIndex(v, mag_cine_views, 4)) >= 0;
            else if (!strcmp(word, "color"))
                good = MagWindowHex(v, &l->color);
            else if (!strcmp(word, "font"))
                good = v[0] == '@' && strlen(v) < sizeof(l->font) && !strcpy_s(l->font, sizeof(l->font), v);
            else
                good = false;
        }
        if (!good) return MagCineFail(d, line, "option: depth size speed palette from to tile align view color font");
    }
    return true;
}
static bool MagCineKeyLine(MagCinemaDef* d, const char* p, int line) {
    char word[96];
    if (d->key_count == MAG_CINE_KEYS) return MagCineFail(d, line, "at most 2048 keys");
    MagCineKey k = {.ease = MAG_CE_INOUT};
    k.layer = MagCineWord(&p, word, sizeof(word)) ? MagCineLayerOf(d, word) : -2;
    if (k.layer == -2) return MagCineFail(d, line, "key: unknown layer (write the layer line first)");
    if (!MagCineWord(&p, word, sizeof(word)) || !MagCineInt(word, 0, MAG_CINE_MAX_MS, &k.t))
        return MagCineFail(d, line, "key LAYER milliseconds x= y= scale= rot= alpha= w= h= ease=");
    while (MagCineWord(&p, word, sizeof(word))) {
        char* v = strchr(word, '=');
        if (!v) return MagCineFail(d, line, "key: name=value");
        *v++ = 0;
        int prop = MagCineIndex(word, mag_cine_props, MAG_CP_PROPS);
        if (k.layer == MAG_CINE_CAMERA && !strcmp(word, "zoom")) prop = MAG_CP_SCALE;
        if (!strcmp(word, "ease")) {
            if ((k.ease = MagCineIndex(v, mag_cine_eases, MAG_CE_COUNT)) < 0)
                return MagCineFail(d, line, "ease: linear, in, out, inout or hold");
        } else if (!strcmp(word, "on") && k.layer == MAG_CINE_CAMERA && *v && strlen(v) < sizeof(k.on))
            strcpy_s(k.on, sizeof(k.on), v);
        else if (prop < 0 || !MagCineNumber(v, &k.v[prop]) || (prop == MAG_CP_SCALE && (k.v[prop] < 1 || k.v[prop] > 6400)) ||
                 (prop == MAG_CP_ALPHA && (k.v[prop] < 0 || k.v[prop] > 100)) || (prop >= MAG_CP_W && k.v[prop] < 0))
            return MagCineFail(d, line, "key: x y scale(1..6400) rot alpha(0..100) w h ease; camera: x y zoom alpha on");
        else
            k.mask |= 1 << prop;
    }
    if (k.on[0]) k.mask |= 3;
    if (!k.mask) return MagCineFail(d, line, "key without a value");
    // Katmana, sonra zamana gore yerine; ayni anda ikinci anahtar oncekiyle birlesir (sonraki deger gecer).
    int at = d->key_count;
    while (at > 0 && (d->keys[at - 1].layer > k.layer || (d->keys[at - 1].layer == k.layer && d->keys[at - 1].t > k.t))) --at;
    if (at > 0 && d->keys[at - 1].layer == k.layer && d->keys[at - 1].t == k.t) {
        MagCineKey* old = &d->keys[at - 1];
        for (int i = 0; i < MAG_CP_PROPS; ++i)
            if (k.mask >> i & 1) old->v[i] = k.v[i];
        old->mask |= k.mask;
        old->ease = k.ease;
        if (k.on[0]) strcpy_s(old->on, sizeof(old->on), k.on);
        return true;
    }
    memmove(&d->keys[at + 1], &d->keys[at], (size_t)(d->key_count - at) * sizeof(k));
    d->keys[at] = k;
    ++d->key_count;
    return true;
}
static bool MagCineCueLine(MagCinemaDef* d, const char* p, int line) {
    char word[600], more[96];
    if (d->cue_count == MAG_CINE_CUES) return MagCineFail(d, line, "at most 512 cues");
    MagCineCue c = {.line = line};
    if (!MagCineWord(&p, word, sizeof(word)) || !MagCineInt(word, 0, MAG_CINE_MAX_MS, &c.t) ||
        !MagCineWord(&p, word, sizeof(word)) || (c.kind = MagCineIndex(word, mag_cine_cues, MAG_CC_KINDS)) < 0)
        return MagCineFail(d, line, "cue milliseconds KIND ... (sound music say talk shake event move choice ...)");
    const char* wrong = NULL;
    bool ref = false; // ilk arguman ref'e
    switch (c.kind) {
    case MAG_CC_SOUND:
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE:
        ref = true;
        wrong = c.kind == MAG_CC_SOUND ? "cue T sound @sound.x" : "cue T music|ambience @sound.x|none";
        break;
    case MAG_CC_TALK: ref = true, wrong = "cue T talk @dialogue.x"; break;
    case MAG_CC_EVENT: ref = true, wrong = "cue T event EventName"; break;
    case MAG_CC_SHOW:
    case MAG_CC_HIDE: ref = true, wrong = "cue T show|hide OBJECT"; break;
    case MAG_CC_FLAG: ref = true, wrong = "cue T flag NAME 0|1"; break;
    case MAG_CC_VALUE: ref = true, wrong = "cue T value NAME set|add N"; break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE: ref = true, wrong = "cue T give|take @item.x [N]"; break;
    case MAG_CC_QUEST: ref = true, wrong = "cue T quest @quest.x start|step|end"; break;
    case MAG_CC_MOVE: ref = true, wrong = "cue T move OBJECT x y milliseconds [run]"; break;
    case MAG_CC_FACE: ref = true, wrong = "cue T face OBJECT down|left|right|up"; break;
    case MAG_CC_ANIM: ref = true, wrong = "cue T anim OBJECT clip|none"; break;
    case MAG_CC_EFFECT: ref = true, wrong = "cue T effect @anim.x x y"; break;
    case MAG_CC_ROOM: ref = true, wrong = "cue T room @room.x [x y]"; break;
    default: break;
    }
    if (ref && (!MagCineWord(&p, c.ref, sizeof(c.ref)) || !c.ref[0])) return MagCineFail(d, line, wrong);
    bool good = true;
    switch (c.kind) {
    case MAG_CC_SOUND:
    case MAG_CC_TALK: good = c.ref[0] == '@'; break;
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE: good = c.ref[0] == '@' || !strcmp(c.ref, "none"); break;
    case MAG_CC_SAY:
        wrong = "cue T say ID milliseconds @character.x|- text";
        good = MagCineWord(&p, c.id, sizeof(c.id)) && MagCineName(c.id) && MagCineWord(&p, more, sizeof(more)) &&
               MagCineInt(more, 0, 600000, &c.ms) && MagCineWord(&p, c.ref, sizeof(c.ref)) &&
               (c.ref[0] == '@' || !strcmp(c.ref, "-"));
        p = MagCineRest(p);
        good = good && *p && strlen(p) < sizeof(c.text) && !strcpy_s(c.text, sizeof(c.text), p);
        p = "";
        break;
    case MAG_CC_SHAKE:
        wrong = "cue T shake milliseconds power(1..100)";
        good = MagCineWord(&p, more, sizeof(more)) && MagCineInt(more, 1, 60000, &c.ms) && MagCineWord(&p, more, sizeof(more)) &&
               MagCineInt(more, 1, 100, &c.n);
        break;
    case MAG_CC_FLAG: good = MagCineWord(&p, more, sizeof(more)) && MagCineInt(more, 0, 1, &c.n); break;
    case MAG_CC_VALUE:
        good = MagCineWord(&p, c.word, sizeof(c.word)) && (!strcmp(c.word, "set") || !strcmp(c.word, "add")) &&
               MagCineWord(&p, more, sizeof(more)) && MagCineInt(more, -1000000000, 1000000000, &c.n);
        break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE:
        c.n = 1;
        good = c.ref[0] == '@' && (!MagCineWord(&p, more, sizeof(more)) || MagCineInt(more, 1, MAG_ITEM_MAX, &c.n));
        break;
    case MAG_CC_QUEST:
        good = c.ref[0] == '@' && MagCineWord(&p, c.word, sizeof(c.word)) &&
               (!strcmp(c.word, "start") || !strcmp(c.word, "step") || !strcmp(c.word, "end"));
        break;
    case MAG_CC_MOVE:
        good = MagCineWord(&p, more, sizeof(more)) && MagCineNumber(more, &c.x) && MagCineWord(&p, more, sizeof(more)) &&
               MagCineNumber(more, &c.y) && MagCineWord(&p, more, sizeof(more)) && MagCineInt(more, 0, 600000, &c.ms) &&
               (!MagCineWord(&p, c.word, sizeof(c.word)) || !strcmp(c.word, "run") || !strcmp(c.word, "walk"));
        break;
    case MAG_CC_FACE:
        good = MagCineWord(&p, c.word, sizeof(c.word)) && (c.n = MagCineIndex(c.word, mag_cine_views, 4)) >= 0;
        break;
    case MAG_CC_ANIM: good = MagCineWord(&p, c.word, sizeof(c.word)) && strlen(c.word) < 24; break;
    case MAG_CC_EFFECT:
        good = c.ref[0] == '@' && MagCineWord(&p, more, sizeof(more)) && MagCineNumber(more, &c.x) &&
               MagCineWord(&p, more, sizeof(more)) && MagCineNumber(more, &c.y);
        break;
    case MAG_CC_ROOM:
        good = c.ref[0] == '@';
        if (good && MagCineWord(&p, more, sizeof(more)))
            c.n = 1, good = MagCineNumber(more, &c.x) && MagCineWord(&p, more, sizeof(more)) && MagCineNumber(more, &c.y);
        break;
    case MAG_CC_CHOICE: { // "metin" hedef ciftleri -> "metin\nhedef\n"
        wrong = "cue T choice ID \"text\" mark \"text\" mark ... (1..6 choices, target: mark name or end)";
        good = MagCineWord(&p, c.id, sizeof(c.id)) && MagCineName(c.id);
        size_t used = 0;
        while (good && MagCineWord(&p, word, sizeof(word))) {
            size_t a = strlen(word);
            good = c.n < MAG_CINE_CHOICES && a && a < 160 && !strchr(word, '\n') && MagCineWord(&p, more, sizeof(more)) &&
                   MagCineName(more) && used + a + strlen(more) + 3 < sizeof(c.text);
            if (!good) break;
            used += (size_t)snprintf(c.text + used, sizeof(c.text) - used, "%s\n%s\n", word, more);
            ++c.n;
        }
        good = good && c.n > 0;
    } break;
    case MAG_CC_MARK:
    case MAG_CC_JUMP:
        wrong = "cue T mark NAME / jump NAME|end";
        good = MagCineWord(&p, c.id, sizeof(c.id)) && MagCineName(c.id) && (c.kind != MAG_CC_MARK || strcmp(c.id, "end"));
        break;
    default: break;
    }
    if (!good) return MagCineFail(d, line, wrong ? wrong : "cue");
    if (*MagCineRest(p)) return MagCineFail(d, line, wrong ? wrong : "cue: too many words");
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* o = &d->cues[i];
        if (!c.id[0] || strcmp(o->id, c.id)) continue;
        if (c.kind == MAG_CC_MARK && o->kind == MAG_CC_MARK) return MagCineFail(d, line, "mark name used twice");
        if ((c.kind == MAG_CC_SAY || c.kind == MAG_CC_CHOICE) && (o->kind == MAG_CC_SAY || o->kind == MAG_CC_CHOICE))
            return MagCineFail(d, line, "say/choice id used twice (translations use it)");
    }
    int at = d->cue_count;
    while (at > 0 && d->cues[at - 1].t > c.t) --at; // ayni anda: dosyadaki sira
    memmove(&d->cues[at + 1], &d->cues[at], (size_t)(d->cue_count - at) * sizeof(c));
    d->cues[at] = c;
    ++d->cue_count;
    return true;
}
static int MagCineMark(const MagCinemaDef* d, const char* name) { // isaretin sirasi; "end": sayi; yoksa -1
    if (!strcmp(name, "end")) return d->cue_count;
    for (int i = 0; i < d->cue_count; ++i)
        if (d->cues[i].kind == MAG_CC_MARK && !strcmp(d->cues[i].id, name)) return i;
    return -1;
}
// Secimin k. satiri: metin ve hedef.
static bool MagCineChoice(const MagCineCue* c, int k, char* text, size_t cap, char* target, size_t target_cap) {
    const char* p = c->text;
    for (int i = 0; *p; ++i) {
        const char *a = strchr(p, '\n'), *b = a ? strchr(a + 1, '\n') : NULL;
        if (!b) return false;
        if (i == k) {
            snprintf(text, cap, "%.*s", (int)(a - p), p);
            snprintf(target, target_cap, "%.*s", (int)(b - a - 1), a + 1);
            return true;
        }
        p = b + 1;
    }
    return false;
}
// Sahnenin cevrilecek yazilari sirayla: alt yazi (kimligi), secim satiri (kimlik/1..), yazi katmani (adi). Bitince false.
static bool MagCineTextAt(const MagCinemaDef* d, int index, char* key, size_t cap, char* text_or_null, int* line) {
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        const int n = c->kind == MAG_CC_SAY ? 1 : c->kind == MAG_CC_CHOICE ? c->n : 0;
        if (index >= n) {
            index -= n;
            continue;
        }
        char target[40], own[200] = "";
        *line = c->line;
        if (c->kind == MAG_CC_SAY)
            snprintf(key, cap, "%s", c->id);
        else
            snprintf(key, cap, "%s/%d", c->id, index + 1),
                (void)MagCineChoice(c, index, own, sizeof(own), target, sizeof(target));
        if (text_or_null) snprintf(text_or_null, sizeof(c->text), "%s", c->kind == MAG_CC_SAY ? c->text : own);
        return true;
    }
    for (int i = 0; i < d->layer_count; ++i) {
        const MagCineLayer* l = &d->layers[i];
        if (l->kind != MAG_CL_TEXT || !l->text[0] || index--) continue;
        *line = l->line;
        snprintf(key, cap, "%s", l->name);
        if (text_or_null) snprintf(text_or_null, sizeof(d->cues[0].text), "%s", l->text);
        return true;
    }
    return false;
}
static bool MagCinemaParse(const char* text, MagCinemaDef* d) {
    int asset = d->asset;
    char id[80];
    strcpy_s(id, sizeof(id), d->id);
    memset(d, 0, sizeof(*d));
    d->asset = asset;
    strcpy_s(d->id, sizeof(d->id), id);
    d->w = 960, d->h = 540;
    d->length = 5000;
    d->loop = -1;
    d->cover = d->freeze = true;
    d->back = 1;
    bool header = false;
    int line = 0;
    for (const char* cursor = text; *cursor;) {
        char row[1024], word[96];
        size_t n = strcspn(cursor, "\n");
        ++line;
        if (n >= sizeof(row)) return MagCineFail(d, line, "line too long (1023 bytes)");
        memcpy(row, cursor, n);
        while (n && (row[n - 1] == '\r' || row[n - 1] == ' ' || row[n - 1] == '\t')) --n;
        row[n] = 0;
        cursor += strcspn(cursor, "\n");
        if (*cursor) ++cursor;
        const char* p = MagCineRest(row);
        if (!*p || *p == '#' || !strncmp(p, "//", 2)) continue;
        if (!header) {
            if (strcmp(p, "MAG_CINEMA 1")) return MagCineFail(d, line, "expected MAG_CINEMA 1");
            header = true;
            continue;
        }
        const char* rest = p;
        (void)MagCineWord(&rest, word, sizeof(word));
        char a[96] = "", b[96] = "";
        const char* tail = rest;
        (void)(MagCineWord(&tail, a, sizeof(a)) && MagCineWord(&tail, b, sizeof(b)));
        bool good = true;
        const char* wrong = "";
        if (!strcmp(word, "layer")) {
            if (!MagCineLayerLine(d, rest, line)) return false;
        } else if (!strcmp(word, "option")) {
            if (!MagCineOptionLine(d, rest, line)) return false;
        } else if (!strcmp(word, "key")) {
            if (!MagCineKeyLine(d, rest, line)) return false;
        } else if (!strcmp(word, "cue")) {
            if (!MagCineCueLine(d, rest, line)) return false;
        } else if (!strcmp(word, "title"))
            snprintf(d->title, sizeof(d->title), "%s", MagCineRest(rest));
        else if (!strcmp(word, "size")) {
            int w = 0, h = 0;
            good = MagCineInt(a, 64, 4096, &w) && MagCineInt(b, 64, 4096, &h), wrong = "size WIDTH HEIGHT (64..4096)";
            d->w = (f32)w, d->h = (f32)h;
        } else if (!strcmp(word, "length"))
            good = MagCineInt(a, 100, MAG_CINE_MAX_MS, &d->length), wrong = "length milliseconds (100..3600000)";
        else if (!strcmp(word, "loop"))
            good = MagCineInt(a, 0, MAG_CINE_MAX_MS, &d->loop), wrong = "loop milliseconds";
        else if (!strcmp(word, "bars"))
            good = MagCineInt(a, 0, 400, &d->bars), wrong = "bars pixels (0..400)";
        else if (!strcmp(word, "cover") || !strcmp(word, "freeze")) {
            bool on = !strcmp(a, "true");
            good = on || !strcmp(a, "false"), wrong = "cover|freeze true|false";
            *(word[0] == 'c' ? &d->cover : &d->freeze) = on;
        } else if (!strcmp(word, "skip"))
            good = (d->skip = MagCineIndex(a, mag_cine_skips, 3)) >= 0, wrong = "skip hold|tap|off";
        else if (!strcmp(word, "back"))
            good = MagWindowHex(a, &d->back), wrong = "back RRGGBB";
        else if (!strcmp(word, "end")) {
            wrong = "end room @room.x [x y] | event Name | screen @ui.x | cinema @cinema.x | talk @dialogue.x";
            d->end = MagCineIndex(a, mag_cine_ends, MAG_CEND_KINDS);
            good = d->end > 0 && b[0] && strlen(b) < sizeof(d->end_ref) && (d->end == MAG_CEND_EVENT || b[0] == '@');
            if (good) strcpy_s(d->end_ref, sizeof(d->end_ref), b);
            char x[32], y[32];
            d->end_xy = 0;
            if (good && MagCineWord(&tail, x, sizeof(x))) {
                good = d->end == MAG_CEND_ROOM && MagCineNumber(x, &d->end_x) && MagCineWord(&tail, y, sizeof(y)) &&
                       MagCineNumber(y, &d->end_y);
                d->end_xy = good;
            }
        } else
            return MagCineFail(d, line,
                               "unknown record (title size length cover freeze back bars skip loop layer option key cue end)");
        if (!good) return MagCineFail(d, line, wrong);
    }
    if (!header) return MagCineFail(d, 0, "expected MAG_CINEMA 1");
    if (d->loop >= d->length) return MagCineFail(d, 0, "loop must be before the end (length)");
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (c->kind == MAG_CC_JUMP && MagCineMark(d, c->id) < 0) return MagCineFail(d, c->line, "jump: no mark with this name");
        for (int k = 0; c->kind == MAG_CC_CHOICE && k < c->n; ++k) {
            char label[200], target[40];
            if (!MagCineChoice(c, k, label, sizeof(label), target, sizeof(target)) || MagCineMark(d, target) < 0)
                return MagCineFail(d, c->line, "choice: no mark with this name");
        }
    }
    return d->ok = true;
}
static MagCinemaDef* mag_cinema_defs[MAG_CINE_DEFS];
static int mag_cinema_next;
static void MagCinemaForget(void) { // icerik degisti (proje acildi, veri oturumu yenilendi)
    for (int i = 0; i < MAG_CINE_DEFS; ++i)
        if (mag_cinema_defs[i]) mag_cinema_defs[i]->asset = -1;
}
static const MagCinemaDef* MagCinemaDefOf(int asset) {
    if (asset < 0 || asset >= mag_project.count || mag_project.entries[asset].type != MAG_CONTENT_CINEMA) return NULL;
    for (int i = 0; i < MAG_CINE_DEFS; ++i)
        if (mag_cinema_defs[i] && mag_cinema_defs[i]->asset == asset &&
            !strcmp(mag_cinema_defs[i]->id, mag_project.entries[asset].id))
            return mag_cinema_defs[i];
    int slot = mag_cinema_next;
    mag_cinema_next = (mag_cinema_next + 1) % MAG_CINE_DEFS;
    if (!mag_cinema_defs[slot]) mag_cinema_defs[slot] = calloc(1, sizeof(MagCinemaDef));
    MagCinemaDef* d = mag_cinema_defs[slot];
    if (!d) return NULL;
    static char text[MAG_CINE_BYTES];
    d->asset = asset;
    strcpy_s(d->id, sizeof(d->id), mag_project.entries[asset].id);
    if (!MagReadDataText(mag_project.entries[asset].file, text, sizeof(text)))
        MagCineFail(d, 0, "cannot read the file");
    else
        (void)MagCinemaParse(text, d);
    if (!d->ok) snprintf(mag_cinema_error, sizeof(mag_cinema_error), "%s", d->error);
    return d;
}

// --- Sahnenin bir ani -------------------------------------------------------------------------------------------------
static f32 MagCineEase(int ease, f32 p) {
    switch (ease) {
    case MAG_CE_IN: return p * p;
    case MAG_CE_OUT: return 1 - (1 - p) * (1 - p);
    case MAG_CE_INOUT: return p * p * (3 - 2 * p);
    case MAG_CE_HOLD: return 0;
    }
    return p;
}
// Ozelligin ms anindaki degeri: onceki ve sonraki anahtar arasinda; anahtar yoksa fallback.
static f32 MagCineAt(const MagCinemaDef* d, int layer, int prop, f32 ms, f32 fallback) {
    int low = 0, high = d->key_count; // katmanin ilk anahtari (sirali liste)
    while (low < high) {
        int mid = (low + high) / 2;
        if (d->keys[mid].layer < layer)
            low = mid + 1;
        else
            high = mid;
    }
    const MagCineKey *a = NULL, *b = NULL;
    for (int i = low; i < d->key_count && d->keys[i].layer == layer; ++i) {
        const MagCineKey* k = &d->keys[i];
        if (!(k->mask >> prop & 1)) continue;
        if ((f32)k->t <= ms)
            a = k;
        else {
            b = k;
            break;
        }
    }
    if (!a) return b ? b->v[prop] : fallback;
    if (!b) return a->v[prop];
    return a->v[prop] + (b->v[prop] - a->v[prop]) * MagCineEase(b->ease, (ms - (f32)a->t) / (f32)(b->t - a->t));
}
// Katmanin ms anindaki yeri: ekran dikdortgeni (donmeden once), donme, gorunurluk. Donus: gorunur mu. Editor de bunu kullanir.
typedef struct {
    f32 x, y, w, h, scale, rot, alpha; // x, y: ortasi; scale: kaynak pikselin ekran boyu
    int image, sx, sy, sw, sh;
    bool flip;
} MagCineSpot;
static f32 MagCineTextScale(const MagCineLayer* l, f32 k) {
    return Clamp((f32)l->size / 100.0f * k, 0.05f, 4.0f);
}
static const char* MagCineText(const MagCinemaDef* d, const char* key, const char* own) {
    char id[128];
    snprintf(id, sizeof(id), "%s/%s", d->id, key);
    return MagExpandPlain(MagTr(id, own));
}
static bool MagCineSpotAt(const MagCinemaDef* d, int index, f32 ms, f32 x, f32 y, f32 w, f32 h, f32 dx, f32 dy, MagCineSpot* s) {
    const MagCineLayer* l = &d->layers[index];
    const f32 k = fminf(w / d->w, h / d->h), cx = d->w * 0.5f, cy = d->h * 0.5f;
    memset(s, 0, sizeof(*s));
    s->image = -1;
    const f32 depth = (f32)l->depth / 100.0f;
    const f32 pan_x = d->cover ? MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_X, ms, cx) - cx : 0,
              pan_y = d->cover ? MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_Y, ms, cy) - cy : 0,
              zoom = d->cover ? MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_SCALE, ms, 100) / 100.0f : 1;
    const f32 z = fmaxf(0.01f, 1 + (zoom - 1) * depth);
    const f32 px = (MagCineAt(d, index, MAG_CP_X, ms, cx) - cx - (pan_x + dx) * depth) * z + cx,
              py = (MagCineAt(d, index, MAG_CP_Y, ms, cy) - cy - (pan_y + dy) * depth) * z + cy;
    s->x = x + (w - d->w * k) * 0.5f + px * k;
    s->y = y + (h - d->h * k) * 0.5f + py * k;
    s->scale = MagCineAt(d, index, MAG_CP_SCALE, ms, 100) / 100.0f * z * k;
    s->rot = MagCineAt(d, index, MAG_CP_ROT, ms, 0);
    s->alpha = Clamp(MagCineAt(d, index, MAG_CP_ALPHA, ms, 100) / 100.0f, 0, 1);
    if (l->kind == MAG_CL_IMAGE) {
        s->image = MagLoadImage(l->ref);
        const MagImage* im = MagImageAt(s->image);
        if (!im) return false;
        s->sw = im->width, s->sh = im->height;
    } else if (l->kind == MAG_CL_ANIM) {
        const char* file = MagContentPath(l->ref, MAG_CONTENT_ANIMATION);
        int set_index = file ? MagLoadAnim(file) : -1;
        mag_anim_warning[0] = 0; // sahnede yurume klibi beklenmez
        if (set_index < 0) return false;
        MagAnimSet* set = &mag_anim_sets[set_index];
        int id = l->clip[0] ? MagAnimClipId(set, l->clip) : MAG_ANIM_IDLE;
        if (id < 0 || !MagSetHasClip(set, id)) return false;
        const MagAnimClip* clip = MagAnimClipAt(set, id);
        const f32 length = MagClipLength(clip);
        f32 age = fmaxf(0, ms - (f32)l->from) / 1000.0f * (f32)l->speed / 100.0f;
        age = length <= 0 ? 0 : l->once ? fminf(age, length - 0.001f) : fmodf(age, length);
        int row = MagClipRow(set, clip, l->view);
        s->image = set->image;
        s->sx = (clip->column + MagClipFrameAt(clip, age)) * set->width, s->sy = row * set->height;
        s->sw = set->width, s->sh = set->height;
        s->flip = set->directions == 1 && set->facing && (l->view == 1 || l->view == 2) && l->view != set->facing;
    } else if (l->kind == MAG_CL_COLOR) {
        s->w = MagCineAt(d, index, MAG_CP_W, ms, d->w) * s->scale;
        s->h = MagCineAt(d, index, MAG_CP_H, ms, d->h) * s->scale;
    } else {
        const char* text = MagCineText(d, l->name, l->text);
        int font = l->font[0] ? MagFontFind(l->font) : MagFontCurrent();
        f32 ts = MagCineTextScale(l, s->scale), widest = 0, lines = 0;
        for (const char* p = text; *p;) {
            char row[256];
            size_t n = strcspn(p, "\n");
            snprintf(row, sizeof(row), "%.*s", (int)(n < 255 ? n : 255), p);
            widest = fmaxf(widest, (f32)TextMeasure(font < 0 ? 0 : font, row));
            ++lines;
            p += n + (p[n] ? 1 : 0);
        }
        s->w = widest * ts, s->h = lines * (f32)MagFontLine(font < 0 ? 0 : font) * ts;
        s->x += l->align == 0 ? s->w * 0.5f : l->align == 2 ? -s->w * 0.5f : 0; // hiza: yerin solu, ortasi, sagi
    }
    if (s->image >= 0) s->w = (f32)s->sw * s->scale, s->h = (f32)s->sh * s->scale;
    return ms >= (f32)l->from && (!l->to || ms < (f32)l->to);
}
static void MagCineLayerDraw(const MagCinemaDef* d, int index, const MagCineSpot* s, f32 opacity, f32 x, f32 y, f32 w, f32 h) {
    const MagCineLayer* l = &d->layers[index];
    MagFrameOpacity(s->alpha * opacity);
    if (l->kind == MAG_CL_COLOR)
        Rect(s->x - s->w * 0.5f, s->y - s->h * 0.5f, s->w, s->h, l->color);
    else if (l->kind == MAG_CL_TEXT) {
        const char* text = MagCineText(d, l->name, l->text);
        int font = l->font[0] ? MagFontFind(l->font) : MagFontCurrent();
        if (font < 0) font = 0;
        const f32 ts = MagCineTextScale(l, s->scale), line = (f32)MagFontLine(font) * ts;
        f32 ty = s->y - s->h * 0.5f;
        for (const char* p = text; *p; ty += line) {
            char row[256];
            size_t n = strcspn(p, "\n");
            snprintf(row, sizeof(row), "%.*s", (int)(n < 255 ? n : 255), p);
            const f32 rw = (f32)TextMeasure(font, row) * ts;
            const f32 tx = l->align == 0 ? s->x - s->w * 0.5f : l->align == 2 ? s->x + s->w * 0.5f - rw : s->x - rw * 0.5f;
            MagFontText(font, floorf(tx), floorf(ty), l->color, row, ts);
            p += n + (p[n] ? 1 : 0);
        }
    } else if (s->w > 0 && s->h > 0) {
        int nx0 = 0, nx1 = 0, ny0 = 0, ny1 = 0; // dosenen gorsel: goruse giren kopyalar
        if (l->tile & 1) nx0 = (int)floorf((x - s->x) / s->w - 0.5f), nx1 = (int)ceilf((x + w - s->x) / s->w + 0.5f);
        if (l->tile & 2) ny0 = (int)floorf((y - s->y) / s->h - 0.5f), ny1 = (int)ceilf((y + h - s->y) / s->h + 0.5f);
        if (nx1 - nx0 > 256) nx0 = nx1 = 0;
        if (ny1 - ny0 > 256) ny0 = ny1 = 0;
        const bool area = mag_image_area, whole = s->scale < 0.999f || fabsf(s->scale - floorf(s->scale + 0.5f)) < 0.001f;
        mag_image_area = s->scale < 0.999f; // kuculen gorsel alan ortalamasiyla
        mag_image_palette = l->palette;
        for (int j = ny0; j <= ny1; ++j)
            for (int i = nx0; i <= nx1; ++i) {
                const f32 cx = s->x + (f32)i * s->w, cy = s->y + (f32)j * s->h;
                if (s->rot || s->flip ||
                    !whole) // kesirli buyutme: ortasindan, kenarlar piksele yuvarlanmadan (yakinlasmada titremez)
                    MagDrawImageTransformed(s->image, s->sx, s->sy, s->sw, s->sh, (f32)s->sw * 0.5f, (f32)s->sh * 0.5f, cx, cy,
                                            s->rot, s->scale, s->scale, s->flip);
                else
                    MagDrawImageScaled(s->image, s->sx, s->sy, s->sw, s->sh, cx - s->w * 0.5f, cy - s->h * 0.5f, s->scale,
                                       s->scale);
            }
        mag_image_area = area;
        mag_image_palette = 0;
    }
}
// Sahnenin ms ani verilen dikdortgene (oran korunur). dx, dy: sarsinti, sahne pikseli.
static void MagCinemaScene(const MagCinemaDef* d, f32 ms, f32 x, f32 y, f32 w, f32 h, f32 dx, f32 dy) {
    if (!d || !d->ok || w <= 0 || h <= 0) return;
    const u8 before = mag_frame_fade;
    const f32 opacity = Clamp(MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_ALPHA, ms, 100) / 100.0f, 0, 1) * (f32)(255 - before) / 255.0f;
    const f32 k = fminf(w / d->w, h / d->h);
    MagFrameOpacity(opacity);
    if (d->cover) Rect(x, y, w, h, d->back);
    for (int i = 0; i < d->layer_count; ++i) {
        MagCineSpot s;
        if (MagCineSpotAt(d, i, ms, x, y, w, h, dx, dy, &s) && s.alpha > 0) MagCineLayerDraw(d, i, &s, opacity, x, y, w, h);
    }
    MagFrameOpacity(opacity);
    if (d->bars) {
        const f32 bar = (h - d->h * k) * 0.5f + (f32)d->bars * k;
        Rect(x, y, w, bar, 0);
        Rect(x, y + h - bar, w, bar, 0);
    }
    mag_frame_fade = before;
}

// --- Alt yazi, secim ve atla yazisi (motor penceresi 'caption'; UI rolu ayni fonksiyonla ornek gosterir) --------------------
// Donus: kutunun ustu. draw false: yalniz yer (adimda, secimin tiklama alanlari icin).
static f32 MagDrawCaptionView(const MnCharacter* who, const char* text, f32 floor_y, f32 opacity, bool draw) {
    const int id = MAG_WIN_CAPTION, font = MagTalkFont(id, who), line = MagFontLine(font) + 3;
    const f32 W = (f32)mag_view_w;
    const MagWindowLook* look = &mag_windows[id];
    static MnLayout layout;
    const f32 pad = look->pad ? (f32)look->pad : 14;
    f32 limit = look->has[2] ? (look->v[2] <= 0 ? W + look->v[2] : look->v[2]) - 2 * pad : fminf(720, W - 96);
    if (!text || !*text || limit < 60 || !MnLayoutTextPx(MagExpand(text), who, font, (int)limit, 0, &layout)) return floor_y;
    const char* shown = MagExpand(text);
    int right = 0;
    for (int i = 0; i < layout.count; ++i)
        if (!layout.glyph[i].hidden) {
            size_t used;
            int end =
                layout.glyph[i].x + MagFontAdvance(font, 0, MagUTF8(shown + layout.glyph[i].byte, layout.glyph[i].len, &used));
            if (end > right) right = end;
        }
    const char* name = who ? MnCharacterName(who) : "";
    const f32 name_w = name[0] ? (f32)TextMeasure(font, name) : 0, head = name[0] ? (f32)line : 0;
    f32 w = fmaxf((f32)right, name_w) + 2 * pad, h = (f32)layout.lines * (f32)line + head + 2 * pad - 3, x = (W - w) * 0.5f,
        y = floor_y - h;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return floor_y;
    if (!draw) return y;
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
    const u8 before = mag_frame_fade;
    MagFrameOpacity(opacity * (look->image[0] || look->color ? 1.0f : 0.62f)); // kendi gorunusu verilmediyse yari saydam zemin
    MagWindowPlate(id, x, y, w, h, 0x080B0E);
    MagFrameOpacity(opacity);
    f32 ty = y + pad;
    if (name[0]) {
        MagFontText(font, floorf(x + pad), floorf(ty), MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent), name, 1);
        ty += head;
    }
    (void)MagPresentDrawPage(&layout, font, line, shown, 0, layout.lines, -1, 0, floorf(x + pad), floorf(ty),
                             MagWindowInk(id, 0xF1EFE8), 0, -1);
    mag_frame_fade = before;
    return y;
}
// Secim satirinin yeri; rows: satir sayisi, floor_y: listenin alti.
static void MagCineChoiceRect(const char* const* labels, int rows, int k, f32 floor_y, f32* x, f32* y, f32* w, f32* h) {
    const int font = MagWindowFont(MAG_WIN_CAPTION);
    f32 widest = 160;
    for (int i = 0; i < rows; ++i) widest = fmaxf(widest, (f32)TextMeasure(font, labels[i]));
    *w = fminf(widest + 48, (f32)mag_view_w - 32);
    *h = (f32)MagFontLine(font) + 14;
    *x = ((f32)mag_view_w - *w) * 0.5f;
    *y = floor_y - 10 - (f32)(rows - k) * (*h + 6);
}
static void MagDrawCaptionChoices(const char* const* labels, int rows, int selected, f32 floor_y) {
    const int id = MAG_WIN_CAPTION, font = MagWindowFont(id);
    const u8 before = mag_frame_fade;
    for (int k = 0; k < rows; ++k) {
        f32 x, y, w, h;
        MagCineChoiceRect(labels, rows, k, floor_y, &x, &y, &w, &h);
        MagFrameOpacity(k == selected ? 0.92f : 0.7f);
        Rect(x, y, w, h, k == selected ? MagWindowPart(id, MAG_INK_SELECT, 0x3A3427) : 0x080B0E);
        MagFrameOpacity(1);
        if (k == selected) Rect(x, y, 3, h, MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent));
        MagFontText(font, floorf(x + 24), floorf(y + 7),
                    k == selected ? MagWindowPart(id, MAG_INK_CHOSEN, 0xFFF4DA) : MagWindowPart(id, MAG_INK_CHOICE, 0xC9CED2),
                    labels[k], 1);
    }
    mag_frame_fade = before;
}
static void MagDrawSkipHint(int message, f32 progress, f32 opacity) { // sag ust: "[E] basili tut: gec" ve dolan cizgi
    const int id = MAG_WIN_CAPTION;
    const char* text = MagExpandPlain(MagText(message));
    const f32 w = (f32)TextWidth(text), x = (f32)mag_view_w - w - 24, y = 18;
    const u8 before = mag_frame_fade;
    MagFrameOpacity(opacity * 0.6f);
    Rect(x - 10, y - 7, w + 20, (f32)MagFontLine(MagFontCurrent()) + 16, 0x080B0E);
    MagFrameOpacity(opacity);
    MagWindowText(id, message, x, y, MagWindowPart(id, MAG_INK_DIM, 0xC9CED2), text);
    if (progress > 0)
        Rect(x - 10, y + (f32)MagFontLine(MagFontCurrent()) + 7, (w + 20) * Clamp(progress, 0, 1), 2,
             MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent));
    mag_frame_fade = before;
}

// --- Oynatma ----------------------------------------------------------------------------------------------------------
enum { MAG_CINE_HOLD_STEPS = 48, MAG_CINE_HINT_STEPS = 180 };
static bool MagScreenModal(void); // screens.c
static void MagCinemaRelease(void);
static int MagCineMs(void) {
    return (int)((i64)mag_cinema.tick * 1000 / 60);
}
static const MagCinemaDef* MagCinemaNow(void) {
    const MagCinemaDef* d = mag_cinema.asset ? MagCinemaDefOf(mag_cinema.asset - 1) : NULL;
    return d && d->ok ? d : NULL;
}
static bool MagCinemaCovers(void) {
    const MagCinemaDef* d = MagCinemaNow();
    return d && d->cover;
}
static bool MagCinemaFreezes(void) {
    const MagCinemaDef* d = MagCinemaNow();
    return d && d->freeze;
}
static bool MagCinemaCuts(void) {
    return MagCinemaCovers() && !mag_cinema.closing;
}
bool CinemaActive(void) {
    return mag_cinema.asset != 0;
}
int CinemaTime(void) {
    return mag_cinema.asset ? MagCineMs() : 0;
}
static bool MagCinemaStart(int asset) {
    if (mag_cinema.asset) return false;
    const MagCinemaDef* d = MagCinemaDefOf(asset);
    if (!d || !d->ok) return false;
    mag_cinema.asset = asset + 1;
    mag_cinema.tick = mag_cinema.next = mag_cinema.wait = mag_cinema.cue = mag_cinema.choice = 0;
    mag_cinema.hold = -1; // sahneyi baslatan tus birakilmadan atlama sayilmaz
    mag_cinema.hint = 0;
    mag_cinema.say = mag_cinema.say_end = mag_cinema.shake = mag_cinema.shake_from = mag_cinema.shake_end = 0;
    mag_cinema.cutscene = mag_cutscene;
    mag_cinema.camera = mag_cinema.place = mag_cinema.skipping = mag_cinema.closing = mag_cinema.ghost = false;
    mag_cinema.until = 0;
    mag_cinema.actor_count = 0;
    mag_cutscene = true;
    return true;
}
bool Cinema(const char* scene) {
    int asset = scene && scene[0] == '@' ? MagFindContent(scene + 1) : -1;
    if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_CINEMA) {
        snprintf(mag_cinema_error, sizeof(mag_cinema_error),
                 "CINEMA: unknown cinema content %.80s (cinema cinema.x cinemas/x.mag)", scene ? scene : "");
        return false;
    }
    return MagCinemaStart(asset);
}
static bool MagCinemaEnter(const char* ref, bool once) {
    if (mag_cinema.asset && !mag_cinema.closing) return true; // sahne surerken oda degisti: yeni odanin sahnesi oynamaz
    uint64_t hash = MnHash(ref, UINT64_C(14695981039346656037));
    for (int i = 0; once && i < mag_cinema.seen_count; ++i)
        if (mag_cinema.seen[i] == hash) return true;
    const bool place = mag_cinema.place;
    const f32 x = mag_cinema.place_x, y = mag_cinema.place_y;
    if (mag_cinema.closing) MagCinemaRelease(); // biten sahne bu odada kapandi; yenisi baslar
    if (!Cinema(ref)) return false;
    mag_cinema.place = place, mag_cinema.place_x = x, mag_cinema.place_y = y;
    if (once && mag_cinema.seen_count < MAG_CINE_SEEN) mag_cinema.seen[mag_cinema.seen_count++] = hash;
    return true;
}
// Nesne: player ya da odadaki adi; ayak noktasi okunur ve yazilir.
static int MagCineObject(const char* name) {
    return !strcmp(name, "player") ? PLAYER : Find(name);
}
static bool MagCineFeet(int object, f32* x, f32* y) {
    f32 height;
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    if (object != PLAYER && id < 0) return false;
    if (id >= 0) {
        *x = mag_props[id].x + mag_props[id].w * 0.5f, *y = mag_props[id].y + mag_props[id].d;
        return true;
    }
    return MagSpotBody(PLAYER, x, y, &height);
}
static void MagCinePut(int object, f32 x, f32 y) {
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    if (object == PLAYER) {
        mag_player.x = x - mag_player.width * 0.5f;
        mag_player.y = y - mag_player.height;
    } else if (id >= 0) {
        mag_props[id].x = x - mag_props[id].w * 0.5f;
        mag_props[id].y = y - mag_props[id].d;
        mag_objects[id].moving = false;
    }
}
static void MagCineFace(int object, int direction) {
    if (object == PLAYER)
        mag_direction = direction;
    else
        (void)MagFace(object, (MagDirection)direction);
}
static int MagCineHeading(f32 dx, f32 dy) {
    return fabsf(dy) >= fabsf(dx) ? (dy > 0 ? 0 : 3) : (dx > 0 ? 2 : 1);
}
static bool MagCineWalks(int object, bool* run) { // sahne bu nesneyi yurutuyor mu (oyuncu ve nesne klibi)
    const MagCinemaDef* d = mag_cinema.actor_count ? MagCinemaNow() : NULL;
    for (int i = 0; d && i < mag_cinema.actor_count; ++i) {
        int cue = mag_cinema.actors[i].cue - 1;
        if (cue < 0 || cue >= d->cue_count || MagCineObject(d->cues[cue].ref) != object) continue;
        if (run) *run = !strcmp(d->cues[cue].word, "run");
        return true;
    }
    return false;
}
static void MagCinemaActors(void) {
    const MagCinemaDef* d = mag_cinema.actor_count ? MagCinemaNow() : NULL;
    if (!d) return;
    const int ms = MagCineMs();
    int n = 0;
    for (int i = 0; i < mag_cinema.actor_count; ++i) {
        MagCineActor a = mag_cinema.actors[i];
        const MagCineCue* c = &d->cues[a.cue - 1];
        int object = MagCineObject(c->ref);
        f32 x, y;
        if (!MagCineFeet(object, &x, &y)) continue;
        const f32 p = c->ms <= 0 ? 1 : Clamp((f32)(ms - c->t) / (f32)c->ms, 0, 1);
        const f32 tx = a.x + (c->x - a.x) * p, ty = a.y + (c->y - a.y) * p;
        if (tx != x || ty != y) {
            MagCineFace(object, MagCineHeading(c->x - a.x, c->y - a.y));
            MagCinePut(object, tx, ty);
        }
        if (p < 1) mag_cinema.actors[n++] = a;
    }
    if (n < mag_cinema.actor_count) memset(mag_cinema.actors + n, 0, (size_t)(mag_cinema.actor_count - n) * sizeof(MagCineActor));
    mag_cinema.actor_count = n;
}
static void MagCinemaSettle(const MagCinemaDef* d) { // suren yurumeler hedefinde biter
    for (int i = 0; i < mag_cinema.actor_count; ++i) {
        const MagCineCue* c = &d->cues[mag_cinema.actors[i].cue - 1];
        f32 x, y;
        int object = MagCineObject(c->ref);
        if (!MagCineFeet(object, &x, &y)) continue;
        const MagCineActor* a = &mag_cinema.actors[i];
        if (c->x != a->x || c->y != a->y) MagCineFace(object, MagCineHeading(c->x - a->x, c->y - a->y));
        MagCinePut(object, c->x, c->y);
    }
    memset(mag_cinema.actors, 0, sizeof(mag_cinema.actors));
    mag_cinema.actor_count = 0;
}
static bool MagCineRoom(const char* ref, bool place, f32 x, f32 y) {
    int ordinal = MagContentOrdinal(ref, MAG_CONTENT_ROOM);
    if (ordinal < 0 || !Room(MAG_ROOM_BASE - ordinal)) return false;
    mag_cinema.place = place;
    mag_cinema.place_x = x, mag_cinema.place_y = y;
    return true;
}
static void MagCinemaCameraBack(bool place) { // place: kamera sabitse eski yerine de doner
    if (!mag_cinema.camera) return;
    mag_cinema.camera = false;
    mag_camera_follow = mag_cinema.follow;
    mag_camera_scale = mag_cinema.zoom;
    if (place && !mag_cinema.follow) mag_camera_x = mag_cinema.camera_x, mag_camera_y = mag_cinema.camera_y;
    mag_camera_zoom_now = MagCameraZoomTarget();
    MagUpdateCamera();
}
static void MagCinemaRelease(void) { // kilit ve kamera onceki haline
    MagCinemaCameraBack(true);
    mag_cutscene = mag_cinema.cutscene;
    uint64_t seen[MAG_CINE_SEEN];
    int count = mag_cinema.seen_count;
    memcpy(seen, mag_cinema.seen, sizeof(seen));
    memset(&mag_cinema, 0, sizeof(mag_cinema));
    memcpy(mag_cinema.seen, seen, sizeof(seen));
    mag_cinema.seen_count = count;
}
static void MagCinemaPlaced(void) {
    if (mag_cinema.place && mag_player.active) MagCinePut(PLAYER, mag_cinema.place_x, mag_cinema.place_y);
    mag_cinema.place = false;
    MagCinemaCameraBack(false); // yeni oda: kamera bastan (oncekinin yeri gecersiz)
    if (mag_cinema.closing) MagCinemaRelease();
}
static void MagCinemaFinish(const MagCinemaDef* d) {
    MagCinemaSettle(d);
    const int end = d->end;
    char ref[72];
    strcpy_s(ref, sizeof(ref), d->end_ref);
    if (end == MAG_CEND_ROOM && MagCineRoom(ref, d->end_xy != 0, d->end_x, d->end_y)) {
        mag_cinema.closing = true; // oda kurulana kadar son kare ekranda (MagCinemaPlaced kapatir)
        mag_cinema.wait = 0;
        return;
    }
    MagCinemaRelease();
    if (end == MAG_CEND_EVENT)
        MagKitFire(ref);
    else if (end == MAG_CEND_SCREEN)
        (void)Screen(ref);
    else if (end == MAG_CEND_CINEMA)
        (void)Cinema(ref);
    else if (end == MAG_CEND_TALK)
        (void)Talk(MnJumpTarget(&mag_narrative_def, ref));
}
static void MagCinemaJump(const MagCinemaDef* d, const char* name) {
    int at = MagCineMark(d, name);
    MagCinemaSettle(d);
    mag_cinema.say = mag_cinema.shake = 0;
    if (at < 0 || at >= d->cue_count) {
        mag_cinema.next = d->cue_count;
        mag_cinema.tick = (d->length * 60 + 999) / 1000;
        return;
    }
    mag_cinema.next = at + 1;
    mag_cinema.tick = (d->cues[at].t * 60 + 999) / 1000;
}
// Bir isareti uygular. skip: atlaniyor (tek seferlik ses, alt yazi, sarsinti gecilir). Donus false: sahne burada bekliyor.
static bool MagCineDo(const MagCinemaDef* d, int index, bool skip) {
    const MagCineCue* c = &d->cues[index];
    int id = c->ref[0] == '@' && (c->kind == MAG_CC_SOUND || c->kind == MAG_CC_MUSIC || c->kind == MAG_CC_AMBIENCE)
                 ? MagContentOrdinal(c->ref, MAG_CONTENT_SOUND)
                 : -1;
    int object = c->kind == MAG_CC_MOVE || c->kind == MAG_CC_FACE || c->kind == MAG_CC_ANIM || c->kind == MAG_CC_SHOW ||
                         c->kind == MAG_CC_HIDE
                     ? MagCineObject(c->ref)
                     : -1;
    switch (c->kind) {
    case MAG_CC_SOUND:
        if (!skip) (void)Sound(id);
        break;
    case MAG_CC_MUSIC:
        if (id >= 0)
            (void)Music(id);
        else
            MagStopTrack(AUDIO_MUSIC), mag_audio.next_music[0] = 0;
        break;
    case MAG_CC_AMBIENCE:
        if (id >= 0)
            (void)Ambience(id);
        else
            MagStopTrack(AUDIO_AMBIENCE);
        break;
    case MAG_CC_SAY:
        if (skip) break;
        mag_cinema.say = index + 1;
        mag_cinema.say_end = c->t + c->ms;
        {
            char caption[128]; // gecmise de yazilir (talk_flow.c)
            snprintf(caption, sizeof(caption), "%s/%s", d->id, c->id);
            MagFlowSaid(MagTr(caption, c->text), c->ref[0] == '@' ? MagFindContent(c->ref + 1) : -1);
        }
        if (!c->ms) {
            mag_cinema.wait = MAG_CC_SAY;
            mag_cinema.cue = index;
            return false;
        }
        break;
    case MAG_CC_SHAKE:
        if (skip) break;
        mag_cinema.shake = c->n;
        mag_cinema.shake_from = c->t;
        mag_cinema.shake_end = c->t + c->ms;
        break;
    case MAG_CC_TALK:
        mag_cinema.say = 0;
        if (!Talk(MnJumpTarget(&mag_narrative_def, c->ref)) || !Talking()) break; // konusma acilmadi: sahne surer
        mag_cinema.wait = MAG_CC_TALK;
        mag_cinema.cue = index;
        return false;
    case MAG_CC_EVENT: MagKitFire(c->ref); break;
    case MAG_CC_FLAG: (void)MagSetFlag(MagGameValueId(c->ref), c->n != 0); break;
    case MAG_CC_VALUE: {
        int value = MagGameValueId(c->ref) - MAG_GAME_VALUE_LIMIT;
        (void)(!strcmp(c->word, "add") ? MagAddValue(value, c->n) : MagSetValue(value, c->n));
    } break;
    case MAG_CC_GIVE:
    case MAG_CC_TAKE: {
        int item = MagContentOrdinal(c->ref, MAG_CONTENT_ITEM);
        for (int i = 0; item >= 0 && i < c->n; ++i)
            if (!(c->kind == MAG_CC_GIVE ? MagTakeItem(item) : MagUseItem(item))) break;
    } break;
    case MAG_CC_QUEST: {
        int quest = MnReference(c->ref, MAG_CONTENT_QUEST);
        quest = quest >= 0 ? MagStoryNumber(mag_project.entries[quest].file) : -1;
        (void)(!strcmp(c->word, "start")  ? StartQuest(quest)
               : !strcmp(c->word, "step") ? AdvanceQuest(quest)
                                          : EndQuest(quest, true));
    } break;
    case MAG_CC_MOVE: {
        f32 x, y;
        if (!MagCineFeet(object, &x, &y)) break;
        for (int i = 0; i < mag_cinema.actor_count; ++i) // ayni nesnenin eski yurumesi biter
            if (MagCineObject(d->cues[mag_cinema.actors[i].cue - 1].ref) == object)
                mag_cinema.actors[i--] = mag_cinema.actors[--mag_cinema.actor_count];
        if (skip || c->ms <= 0 || mag_cinema.actor_count == MAG_CINE_ACTORS) {
            if (c->x != x || c->y != y) MagCineFace(object, MagCineHeading(c->x - x, c->y - y));
            MagCinePut(object, c->x, c->y);
        } else
            mag_cinema.actors[mag_cinema.actor_count++] = (MagCineActor){index + 1, x, y};
    } break;
    case MAG_CC_FACE: MagCineFace(object, c->n); break;
    case MAG_CC_ANIM: (void)PlayAnimation(object, !strcmp(c->word, "none") ? "" : c->word); break;
    case MAG_CC_SHOW:
    case MAG_CC_HIDE:
        if (object == PLAYER)
            mag_cinema.ghost = c->kind == MAG_CC_HIDE; // sahne bitince gorunur
        else
            (void)Set(object, VISIBLE, c->kind == MAG_CC_SHOW ? 1.0f : 0.0f);
        break;
    case MAG_CC_EFFECT:
        if (!skip) (void)Effect(c->ref, c->x, c->y, 0);
        break;
    case MAG_CC_ROOM: (void)MagCineRoom(c->ref, c->n != 0, c->x, c->y); break;
    case MAG_CC_WAIT:
        if (skip) break;
        mag_cinema.wait = MAG_CC_WAIT;
        mag_cinema.cue = index;
        return false;
    case MAG_CC_CHOICE:
        mag_cinema.wait = MAG_CC_CHOICE;
        mag_cinema.cue = index;
        mag_cinema.choice = 0;
        return false;
    case MAG_CC_JUMP:
        if (!skip || MagCineMark(d, c->id) > index) MagCinemaJump(d, c->id); // atlarken geri donus yok: dongu biter
        break;
    default: break;
    }
    return true;
}
// Kalan isaretler sirayla uygulanir. Oda degisirse yeni oda kurulunca surer (skipping); secim ve konusmada durur.
static void MagCinemaSkipOn(const MagCinemaDef* d) {
    MagCinemaSettle(d);
    mag_cinema.say = mag_cinema.shake = mag_cinema.wait = 0;
    mag_cinema.skipping = true;
    int say = 0;
    for (int guard = 0; guard < MAG_CINE_CUES * 4 && mag_cinema.asset; ++guard) {
        if (MagTransitioning()) return;
        const int until = mag_cinema.until;
        if (mag_cinema.next >= d->cue_count || d->cues[mag_cinema.next].t > d->length) break;
        if (until && d->cues[mag_cinema.next].t >= until) break;
        const int index = mag_cinema.next++;
        const MagCineCue* c = &d->cues[index];
        mag_cinema.tick = (c->t * 60 + 999) / 1000;
        if (c->kind == MAG_CC_SAY) say = index + 1;
        // Bir ana kadar uygulaniyorsa o anda suren yurume yarida kalir, o andan surer.
        const bool walking = until && c->kind == MAG_CC_MOVE && c->t + c->ms > until;
        if (!MagCineDo(d, index, !walking)) {
            mag_cinema.skipping = false;
            mag_cinema.until = 0;
            if (mag_cinema.wait == MAG_CC_CHOICE && say) { // sorunun kendisi secimin ustunde gorunsun
                const MagCineCue* s = &d->cues[say - 1];
                if (!s->ms || s->t + s->ms >= d->cues[index].t) mag_cinema.say = say, mag_cinema.say_end = d->cues[index].t + 1;
            }
            return;
        }
    }
    mag_cinema.skipping = false;
    if (!mag_cinema.asset) return;
    if (mag_cinema.until) {
        const int until = mag_cinema.until;
        mag_cinema.until = 0;
        mag_cinema.tick = (until * 60 + 999) / 1000;
        if (say && d->cues[say - 1].t + d->cues[say - 1].ms > until)
            mag_cinema.say = say, mag_cinema.say_end = d->cues[say - 1].t + d->cues[say - 1].ms;
        return;
    }
    mag_cinema.tick = (d->length * 60 + 999) / 1000;
    MagCinemaFinish(d);
}
// Editorun "buradan oynat"i: ms'ten onceki isaretler uygulanir, sahne ms'ten oynar.
static bool MagCinemaFrom(int asset, int ms) {
    if (!MagCinemaStart(asset)) return false;
    const MagCinemaDef* d = MagCinemaNow();
    if (!d || ms <= 0) return d != NULL;
    mag_cinema.until = ms >= d->length ? d->length - 1 : ms;
    MagCinemaSkipOn(d);
    return true;
}
bool CinemaSkip(void) {
    const MagCinemaDef* d = MagCinemaNow();
    if (!d || mag_cinema.closing || mag_cinema.wait == MAG_CC_CHOICE || mag_cinema.wait == MAG_CC_TALK || Talking()) return false;
    MagCinemaSkipOn(d);
    return true;
}
// Odanin ustunde oynayan sahne odanin kamerasini gezdirir; ilk anahtar 0'da degilse kamera oldugu yerden yola cikar.
static void MagCinemaCamera(const MagCinemaDef* d) {
    if (d->cover || !d->key_count || d->keys[0].layer != MAG_CINE_CAMERA || !mag_player.active) return;
    if (!mag_cinema.camera) {
        mag_cinema.camera = true;
        mag_cinema.follow = mag_camera_follow;
        mag_cinema.zoom = mag_camera_scale;
        mag_cinema.camera_x = mag_camera_x, mag_cinema.camera_y = mag_camera_y;
    }
    const int ms = MagCineMs();
    const MagCineKey *a = NULL, *b = NULL;
    for (int i = 0; i < d->key_count && d->keys[i].layer == MAG_CINE_CAMERA; ++i) {
        if (!(d->keys[i].mask & 3)) continue;
        if (d->keys[i].t <= ms)
            a = &d->keys[i];
        else {
            b = &d->keys[i];
            break;
        }
    }
    f32 from[2], to[2];
    const f32 half_w = MagViewWorldW() * 0.5f, half_h = MagViewWorldH() * 0.5f;
    from[0] = mag_cinema.camera_x + half_w, from[1] = mag_cinema.camera_y + half_h;
    f32 p = 0;
    for (int side = 0; side < 2; ++side) {
        const MagCineKey* k = side ? b : a;
        f32* v = side ? to : from;
        if (!k) continue;
        if (k->mask & 1) v[0] = k->v[0];
        if (k->mask & 2) v[1] = k->v[1];
        f32 x, y;
        if (k->on[0] && MagCineFeet(MagCineObject(k->on), &x, &y)) v[0] = x, v[1] = y - mag_player.height * 0.5f;
        if (side) {
            if (!(k->mask & 1)) v[0] = from[0];
            if (!(k->mask & 2)) v[1] = from[1];
            p = MagCineEase(k->ease, (f32)(ms - (a ? a->t : 0)) / (f32)(k->t - (a ? a->t : 0)));
        }
    }
    if (!b) to[0] = from[0], to[1] = from[1];
    mag_camera_follow = false;
    mag_camera_pan.active = false;
    mag_camera_scale = mag_cinema.zoom * MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_SCALE, (f32)ms, 100) / 100.0f;
    mag_camera_zoom_now = MagCameraZoomTarget();
    mag_camera_x = from[0] + (to[0] - from[0]) * p - MagViewWorldW() * 0.5f;
    mag_camera_y = from[1] + (to[1] - from[1]) * p - MagViewWorldH() * 0.5f;
    MagUpdateCamera();
}
static f32 MagCineCaptionFloor(const MagCinemaDef* d) { // alt yazinin alti: seridin ustu
    const f32 k = fminf((f32)mag_view_w / d->w, (f32)mag_view_h / d->h);
    return (f32)mag_view_h - 18 - ((f32)mag_view_h - d->h * k) * 0.5f - (f32)d->bars * k;
}
static int MagCineChoiceLabels(const MagCinemaDef* d, const MagCineCue* c, char labels[MAG_CINE_CHOICES][200],
                               const char** list) {
    for (int k = 0; k < c->n; ++k) {
        char text[200] = "", target[40], key[48];
        (void)MagCineChoice(c, k, text, sizeof(text), target, sizeof(target));
        snprintf(key, sizeof(key), "%s/%d", c->id, k + 1);
        snprintf(labels[k], 200, "%s", MagCineText(d, key, text));
        list[k] = labels[k];
    }
    return c->n;
}
static f32 MagCineCaptionTop(const MagCinemaDef* d, bool draw) { // gorunen alt yazinin ustu (yoksa tabani)
    f32 floor_y = MagCineCaptionFloor(d);
    if (!mag_cinema.say || mag_cinema.say > d->cue_count) return floor_y;
    const MagCineCue* c = &d->cues[mag_cinema.say - 1];
    char id[128];
    snprintf(id, sizeof(id), "%s/%s", d->id, c->id);
    const MnCharacter* who = c->ref[0] == '@' ? MagPresentWho(MagFindContent(c->ref + 1)) : NULL;
    const int ms = MagCineMs();
    f32 fade = draw ? Clamp((f32)(ms - c->t) / 150.0f, 0.2f, 1) : 0;
    if (c->ms) fade = fminf(fade, Clamp((f32)(mag_cinema.say_end - ms) / 150.0f, 0, 1));
    if (mag_cinema.wait) fade = 1;
    return MagDrawCaptionView(who, MagTr(id, c->text), floor_y, fade, draw);
}
static void MagCinemaChoose(const MagCinemaDef* d, int k) {
    const MagCineCue* c = &d->cues[mag_cinema.cue];
    char text[200], target[40];
    if (!MagCineChoice(c, k, text, sizeof(text), target, sizeof(target))) return;
    mag_cinema.wait = 0;
    MagCinemaJump(d, target);
}
static void MagCinemaTick(f32 dt) {
    if (!mag_cinema.asset) return;
    const MagCinemaDef* d = MagCinemaNow();
    if (!d) { // sahne dosyasi bozuk ya da kalkmis: oyun kilitli kalmaz
        MagCinemaRelease();
        return;
    }
    mag_cutscene = true;
    if (dt <= 0 || mag_cinema.closing || MagTransitioning() || MagScreenModal() || Talking() || MiniActive()) return;
    if (mag_cinema.skipping) {
        MagCinemaSkipOn(d);
        return;
    }
    if (mag_cinema.wait == MAG_CC_TALK) { // konusma bitti: bu adimin tusu konusmanindi
        mag_cinema.wait = 0;
        mag_cinema.hold = -1;
        return;
    }
    const bool down = MagActionDown(INPUT_USE) || MagKeyDown(KEY_SPACE);
    const bool pressed =
        !mag_use_consumed && (MagActionPressed(INPUT_USE) || MagKeyPressed(KEY_SPACE) || MagKeyPressed(KEY_MOUSE_LEFT));
    if (mag_cinema.hint > 0) --mag_cinema.hint;
    if (pressed || down) mag_cinema.hint = MAG_CINE_HINT_STEPS;
    if (mag_cinema.wait == MAG_CC_CHOICE) {
        const MagCineCue* c = &d->cues[mag_cinema.cue];
        static char labels[MAG_CINE_CHOICES][200];
        const char* list[MAG_CINE_CHOICES];
        const int rows = MagCineChoiceLabels(d, c, labels, list);
        const f32 top = MagCineCaptionTop(d, false);
        for (int k = 0; k < rows; ++k) {
            f32 x, y, w, h;
            MagCineChoiceRect(list, rows, k, top, &x, &y, &w, &h);
            if (MagUIConsumeClick(x, y, w, h)) {
                MagCinemaChoose(d, k);
                return;
            }
        }
        if (MagKeyPressed(KEY_DOWN) || MagKeyPressed(KEY_S)) mag_cinema.choice = (mag_cinema.choice + 1) % rows;
        if (MagKeyPressed(KEY_UP) || MagKeyPressed(KEY_W)) mag_cinema.choice = (mag_cinema.choice + rows - 1) % rows;
        if (!mag_use_consumed && (MagActionPressed(INPUT_USE) || MagKeyPressed(KEY_SPACE))) MagCinemaChoose(d, mag_cinema.choice);
        return;
    }
    if (mag_cinema.wait) { // tus bekleniyor (wait ya da suresiz alt yazi)
        if (!pressed) return;
        if (mag_cinema.wait == MAG_CC_SAY) mag_cinema.say = 0;
        mag_cinema.wait = 0;
        mag_cinema.hold = -1;
    } else if (d->skip == MAG_CSKIP_HOLD) {
        if (!down)
            mag_cinema.hold = 0;
        else if (mag_cinema.hold >= 0 && ++mag_cinema.hold >= MAG_CINE_HOLD_STEPS) {
            MagCinemaSkipOn(d);
            return;
        }
    } else if (d->skip == MAG_CSKIP_TAP && pressed && mag_cinema.hold >= 0) {
        MagCinemaSkipOn(d);
        return;
    } else if (!down)
        mag_cinema.hold = 0;
    for (int guard = 0; guard < MAG_CINE_CUES * 2; ++guard) {
        if (mag_cinema.next >= d->cue_count || d->cues[mag_cinema.next].t > MagCineMs()) break;
        if (!MagCineDo(d, mag_cinema.next++, false)) {
            MagCinemaCamera(d);
            return; // sahne bekliyor
        }
        if (!mag_cinema.asset || MagTransitioning()) return;
    }
    if (mag_cinema.say && MagCineMs() >= mag_cinema.say_end) mag_cinema.say = 0;
    MagCinemaCamera(d);
    if (MagCineMs() < d->length) {
        ++mag_cinema.tick;
        return;
    }
    if (d->loop < 0) {
        MagCinemaFinish(d);
        return;
    }
    MagCinemaSettle(d);
    mag_cinema.tick = (d->loop * 60 + 999) / 1000;
    mag_cinema.next = 0;
    while (mag_cinema.next < d->cue_count && d->cues[mag_cinema.next].t < d->loop) ++mag_cinema.next;
}
static void MagCinemaDraw(void) {
    const MagCinemaDef* d = MagCinemaNow();
    if (!d) return;
    const int ms = MagCineMs();
    f32 dx = 0, dy = 0;
    if (mag_cinema.shake && ms < mag_cinema.shake_end) { // giderek azalan titreme; ayni an hep ayni yer
        u32 h = (u32)mag_cinema.tick * 2654435761u;
        h ^= h >> 15;
        h *= 0x85EBCA6Bu;
        h ^= h >> 13;
        f32 left = (f32)(mag_cinema.shake_end - ms) / (f32)(mag_cinema.shake_end - mag_cinema.shake_from) * MagShakeScale();
        dx = ((f32)(h & 255) / 127.5f - 1) * (f32)mag_cinema.shake * left;
        dy = ((f32)(h >> 8 & 255) / 127.5f - 1) * (f32)mag_cinema.shake * left;
    }
    MagCinemaScene(d, (f32)ms, 0, 0, (f32)mag_view_w, (f32)mag_view_h, dx, dy);
    if (mag_cinema.closing) return;
    const f32 top = MagCineCaptionTop(d, true);
    if (mag_cinema.wait == MAG_CC_CHOICE) {
        static char labels[MAG_CINE_CHOICES][200];
        const char* list[MAG_CINE_CHOICES];
        const int rows = MagCineChoiceLabels(d, &d->cues[mag_cinema.cue], labels, list);
        MagDrawCaptionChoices(list, rows, mag_cinema.choice, top);
    } else if (mag_cinema.wait == MAG_CC_WAIT || mag_cinema.wait == MAG_CC_SAY)
        MagDrawSkipHint(MSG_CINEMA_NEXT, 0, 1);
    else if (d->skip != MAG_CSKIP_OFF && mag_cinema.hint > 0)
        MagDrawSkipHint(d->skip == MAG_CSKIP_HOLD ? MSG_CINEMA_HOLD : MSG_CINEMA_SKIP,
                        (f32)mag_cinema.hold / (f32)MAG_CINE_HOLD_STEPS, fminf(1, (f32)mag_cinema.hint / 30.0f));
}
// Guncellenen oyunda yarim kalan sahne (save_portable.c): kalan isaretler ilk adimda uygulanir.
static void MagCinemaResume(int asset, int next) {
    if (asset < 0 || !MagCinemaStart(asset)) return;
    mag_cinema.next = next < 0 ? 0 : next < MagCinemaNow()->cue_count ? next : MagCinemaNow()->cue_count;
    mag_cinema.skipping = true;
}
static bool MagCinemaValidate(const MagCinemaState* s) {
    if (s->asset < 0 || s->asset > mag_project.count || s->tick < 0 || s->tick > MAG_CINE_MAX_MS / 16 || s->next < 0 ||
        s->next > MAG_CINE_CUES || s->wait < 0 || s->wait >= MAG_CC_KINDS || s->cue < 0 || s->cue >= MAG_CINE_CUES ||
        s->choice < 0 || s->choice >= MAG_CINE_CHOICES || s->until < 0 || s->until > MAG_CINE_MAX_MS || s->say < 0 ||
        s->say > MAG_CINE_CUES || s->actor_count < 0 || s->actor_count > MAG_CINE_ACTORS || s->seen_count < 0 ||
        s->seen_count > MAG_CINE_SEEN || !isfinite(s->zoom) || !isfinite(s->camera_x) || !isfinite(s->camera_y) ||
        !isfinite(s->place_x) || !isfinite(s->place_y))
        return false;
    for (int i = 0; i < s->actor_count; ++i)
        if (s->actors[i].cue < 1 || s->actors[i].cue > MAG_CINE_CUES || !isfinite(s->actors[i].x) || !isfinite(s->actors[i].y))
            return false;
    if (!s->asset) return true;
    const MagCinemaDef* d = MagCinemaDefOf(s->asset - 1);
    if (!d || !d->ok) return true; // sahne kalkmis: ilk adimda kapanir (MagCinemaTick)
    for (int i = 0; i < s->actor_count; ++i)
        if (s->actors[i].cue > d->cue_count) return false;
    return s->next <= d->cue_count && s->say <= d->cue_count && (!s->wait || s->cue < d->cue_count);
}
