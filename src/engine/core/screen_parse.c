// Ekran dosyasi (MAG_SCREEN 1): ogeler, kosullar, renkler, bilesenler (use) okunur ve denetlenir; MagScreenDefOf onbellegi.
// screens.c icinden eklenir (MagScreenDef ve MagScreenItem orada). Dosya bicimi: docs/kullanici/README.md, Arayuz.
static void MagScreenClear(void) {
    memset(&mag_screen, 0, sizeof(mag_screen));
    mag_screen.item = mag_screen.quest = -1;
    mag_screen.slot = 1;
    mag_screen_pause = mag_screen_map = -1;
    mag_screen_hud = mag_screen_hud_base = -1;
    mag_quit_requested = mag_screen_ate = false;
}
static bool MagScreenAte(void) {
    return mag_screen_ate;
}
// Hazir ekranlar (Asama 21.4): ayar dosyasindaki menu/pause ekranlari, cikis istegi, karede yenen girdi.
bool QuitGame(void) {
    mag_quit_requested = true;
    return true;
}
bool Engine_QuitRequested(void) {
    return mag_quit_requested;
}
static const char* const mag_screen_buses[4] = {"effects", "music", "ambience", "ui"};
static MagScreenDef mag_screen_defs[MAG_SCREEN_DEFS];
static int mag_screen_def_count; // dosyadan turetilen onbellek
static char mag_screen_error[256];
static const char* MagScreenError(void) {
    return mag_screen_error;
}
static bool MagScreenFail(MagScreenDef* d, int line, const char* reason) {
    sprintf_s(d->error, sizeof(d->error), "SCREEN %.60s:%d / %.120s", d->id, line, reason);
    return false;
}
static void MagCinemaForget(void); // cinema.c
static void MagScreensReset(void) {
    MagCinemaForget();
    mag_screen_def_count = 0;
    mag_screen_error[0] = 0;
}
static bool MagScreenHex(const char* s, u32* out) {
    if (strlen(s) != 6) return false;
    u32 v = 0;
    for (int i = 0; i < 6; ++i) {
        char c = s[i];
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return false;
        v = v * 16 + (u32)d;
    }
    *out = v;
    return true;
}
static bool MagScreenNumber(const char* s, int min, int max, int* out) {
    char* e = NULL;
    long v = strtol(s, &e, 10);
    if (!s[0] || !e || *e || v < min || v > max) return false;
    *out = (int)v;
    return true;
}
static bool MagScreenName(const char* s) {
    size_t n = strlen(s);
    if (!n || n >= 32) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= '0' && s[i] <= '9') || s[i] == '_')) return false;
    return true;
}
// key=value ya da key="deger" (\" kacis). Sonraki belirteci keser.
static char* MagScreenToken(char** cursor, char** value) {
    char* p = *cursor;
    while (*p == ' ' || *p == '\t') ++p;
    if (!*p) return NULL;
    char* key = p;
    *value = NULL;
    while (*p && *p != ' ' && *p != '\t' && *p != '=') ++p;
    if (*p == '=') {
        *p++ = 0;
        if (*p == '"') {
            ++p;
            char* w = p;
            *value = w;
            while (*p && *p != '"') {
                if (p[0] == '\\' && (p[1] == '"' || p[1] == '\\')) ++p;
                *w++ = *p++;
            }
            if (*p == '"') ++p;
            *w = 0;
            char* after = p;
            if (*after) {
                *after = 0;
                ++p;
            }
        } else {
            *value = p;
            while (*p && *p != ' ' && *p != '\t') ++p;
            if (*p) *p++ = 0;
        }
    } else if (*p)
        *p++ = 0;
    *cursor = p;
    return key;
}
static bool MagScreenWritable(const char* b) { // set/add/toggle eylemleri: oyun degeri ya da oyuncunun secenegi
    return (!strncmp(b, "GAME.", 5) && b[5]) || !strcmp(b, "TEXTSPEED") || !strcmp(b, "UISCALE") ||
           (!strncmp(b, "OPTION.", 7) && MagOptionByName(b + 7) >= 0) || (!strncmp(b, "VOLUME.", 7) && b[7]);
}
static bool MagScreenAction(const char* a) {
    if (!strcmp(a, "load:last") || !strcmp(a, "keys:reset")) return true;
    if (!strncmp(a, "page:", 5) || !strncmp(a, "floor:", 6)) {
        const char* to = strchr(a, ':') + 1;
        int n;
        return !strcmp(to, "next") || !strcmp(to, "prev") || (a[0] == 'p' && MagScreenNumber(to, 1, 20, &n));
    }
    if (!a[0] || !strcmp(a, "close") || !strcmp(a, "back") || !strcmp(a, "restart") || !strcmp(a, "quit")) return true;
    if (!strncmp(a, "save:", 5) || !strncmp(a, "load:", 5)) {
        int n;
        return !strcmp(a + 5, "selected") || MagScreenNumber(a + 5, 1, 99, &n);
    }
    if (!strcmp(a, "history")) return true; // konusma gecmisi (Eksikler 18)
    if (!strcmp(a, "read:selected") || !strcmp(a, "combine:selected")) return true; // belge okuyucu, esya birlestirme (21.6a)
    if (!strncmp(a, "open:@", 6) || !strncmp(a, "event:", 6) || !strncmp(a, "language:", 9))
        return a[strchr(a, ':') - a + 1] != 0;
    if (!strncmp(a, "set:", 4) || !strncmp(a, "add:", 4)) {
        const char* eq = strchr(a, '=');
        char bind[72];
        if (!eq || !eq[1] || eq - (a + 4) >= (ptrdiff_t)sizeof(bind)) return false;
        memcpy(bind, a + 4, (size_t)(eq - (a + 4)));
        bind[eq - (a + 4)] = 0;
        return MagScreenWritable(bind);
    }
    return !strncmp(a, "toggle:", 7) && MagScreenWritable(a + 7);
}
static bool MagScreenBind(const char* b) {
    if (!b[0] || !strcmp(b, "HEALTH") || !strcmp(b, "TEXTSPEED") || !strcmp(b, "UISCALE") || (!strncmp(b, "GAME.", 5) && b[5]) ||
        (!strncmp(b, "ITEM.", 5) && b[5]) || !strcmp(b, "STAMINA") || (!strncmp(b, "STAT.", 5) && b[5]) ||
        (!strncmp(b, "ABILITY.", 8) && b[8]) || // Eksikler 6
        (!strncmp(b, "COMPANION.", 10) && b[10]) || // Eksikler 19
        (!strncmp(b, "AWARD.", 6) && b[6]) || !strcmp(b, "AWARDS") || !strcmp(b, "AWARDS.max") || // Eksikler 19
        !strcmp(b, "REGION") || (!strncmp(b, "REGION.", 7) && b[7]) || // Eksikler 16
        (!strncmp(b, "ROOM.", 5) && b[5]) || (!strncmp(b, "VISITED.", 8) && b[8]) ||
        (!strncmp(b, "QUEST.", 6) && b[6])) // Eksikler 13
        return true;
    static const char* const more[] = {"HEALTH.max", "HEALTH.percent", "STAMINA.max", "STAMINA.percent", "BOSS",     "BOSS.life",
                                       "BOSS.max",   "BOSS.percent",   "BOSS.phase",  "SAVES",           "SELECTED", "PAGE",
                                       "LANGUAGE",   "FLOOR",          "PLAYTIME"}; // Eksikler 9
    for (int i = 0; i < (int)(sizeof(more) / sizeof(*more)); ++i)
        if (!strcmp(b, more[i])) return true;
    if (!strncmp(b, "OPTION.", 7)) return MagOptionByName(b + 7) >= 0;
    if (!strncmp(b, "COUNT.", 6)) return MagCountByName(b + 6) >= 0; // oynayis sayaci (Eksikler 7)
    if (!strncmp(b, "VOLUME.", 7))
        for (int i = 0; i < 4; ++i)
            if (!strcmp(b + 7, mag_screen_buses[i])) return true;
    return false;
}
// "quest.x.done" -> gorevin adi; donus: 0 durum, 1 active, 2 done, 3 failed, 4 step.
static int MagScreenQuestPart(const char* s, char* key, size_t cap) {
    static const char* const parts[4] = {".active", ".done", ".failed", ".step"};
    strncpy_s(key, cap, s, _TRUNCATE);
    char* tail = strrchr(key, '.');
    for (int i = 0; i < 4 && tail; ++i)
        if (!strcmp(tail, parts[i])) {
            *tail = 0;
            return i + 1;
        }
    return 0;
}
// Kosul: "GAME.anahtar", "!GAME.kapi", "HEALTH<30", "GAME.gun>=2&!GAME.gece". value NULL: yalniz yazimi denetlenir.
static i64 MagScreenRead(const char* bind);
static bool MagScreenCond(const char* s, bool* value) {
    static const char* const ops[6] = {"<=", ">=", "!=", "=", "<", ">"};
    if (value) *value = true;
    for (;;) {
        const bool flip = *s == '!';
        if (flip) ++s;
        char bind[64];
        const size_t len = strcspn(s, "=!<>&");
        if (!len || len >= sizeof(bind)) return false;
        memcpy(bind, s, len);
        bind[len] = 0;
        if (!MagScreenBind(bind)) return false;
        s += len;
        int op = -1;
        i64 n = 0;
        if (*s && *s != '&') {
            for (int i = 0; i < 6 && op < 0; ++i)
                if (!strncmp(s, ops[i], strlen(ops[i]))) op = i, s += strlen(ops[i]);
            if (op == 3 && *s == '=') ++s; // koddaki aliskanlikla '==' de olur
            char* end = NULL;
            n = _strtoi64(s, &end, 10);
            if (op < 0 || flip || end == s || (*end && *end != '&')) return false;
            s = end;
        }
        if (value && *value) {
            const i64 v = MagScreenRead(bind);
            *value = op < 0    ? (v != 0) != flip
                     : op == 0 ? v <= n
                     : op == 1 ? v >= n
                     : op == 2 ? v != n
                     : op == 3 ? v == n
                     : op == 4 ? v < n
                               : v > n;
        }
        if (!*s) return true;
        ++s; // &
    }
}
// Listedeki '|' ile ayrilmis parca; donus: parca sayisi (index -1: yalniz sayar).
static int MagScreenPartOf(const char* list, int index, char* out, size_t cap) {
    int n = 0;
    if (out) out[0] = 0;
    if (!list[0]) return 0;
    for (const char* p = list;; ++n) {
        const char* bar = strchr(p, '|');
        const size_t len = bar ? (size_t)(bar - p) : strlen(p);
        if (n == index && out) {
            char one[512];
            const size_t take = len < sizeof(one) ? len : sizeof(one) - 1;
            memcpy(one, p, take);
            one[take] = 0;
            MagUTF8Copy(out, cap, one);
        }
        if (!bar) return n + 1;
        p = bar + 1;
    }
}
// Eksikler 9 ozellikleri. 0: baska ozellik, 1: alindi, -1: hatali (d->error yazildi).
static int MagScreenExtra(MagScreenDef* d, MagScreenItem* it, const char* key, const char* v, int line) {
    static const char* const filters[] = {"general", "key", "consumable", "quest", "document", "weapon"};
    static const char* const dirs[4] = {"right", "left", "up", "down"};
    char* to = NULL;
    size_t cap = 0;
    const char* wrong = NULL;
    int number = 0, *in = NULL, least = 0, most = 0;
    const int kind = it->kind;
    if (!strcmp(key, "page")) {
        in = &it->page, least = 1, most = 20, wrong = "page 1..20 (0 or missing: every page)";
    } else if (!strcmp(key, "show") || !strcmp(key, "enable")) {
        to = key[0] == 's' ? it->show : it->enable, cap = 64;
        wrong = "show/enable: condition like GAME.key, !GAME.key, HEALTH<30, GAME.day>=2&!GAME.night (at most 63 bytes)";
        if (!MagScreenCond(v, NULL)) to = NULL;
    } else if (!strcmp(key, "active") || !strcmp(key, "marker") || !strcmp(key, "cell") || !strcmp(key, "fill_image")) {
        to = key[0] == 'a' ? it->active : key[0] == 'm' ? it->marker : key[0] == 'c' ? it->cell : it->fill_image, cap = 64;
        wrong = "active=, marker= (button), cell= (list with cols), fill_image= (gauge): @image.x";
        if (v[0] != '@' || !(key[0] == 'a'   ? kind == SC_BUTTON
                             : key[0] == 'm' ? kind == SC_BUTTON || kind == SC_MAP
                             : key[0] == 'c' ? kind == SC_LIST
                                             : kind == SC_GAUGE))
            to = NULL;
    } else if (!strcmp(key, "tip")) {
        to = it->tip, cap = sizeof(it->tip), wrong = "tip too long (95 bytes); shown by {TIP}";
    } else if (!strcmp(key, "confirm") || !strcmp(key, "yes") || !strcmp(key, "no")) {
        to = key[0] == 'c' ? it->confirm : key[0] == 'y' ? it->yes : it->no, cap = key[0] == 'c' ? 120 : 32;
        wrong = "confirm= (119 bytes), yes= and no= (31 bytes): buttons and lists";
        if (kind != SC_BUTTON && kind != SC_LIST) to = NULL;
    } else if (!strcmp(key, "options") || !strcmp(key, "values")) {
        to = key[0] == 'o' ? it->options : it->values, cap = key[0] == 'o' ? sizeof(it->options) : sizeof(it->values);
        wrong = "options=\"a|b|c\" (159 bytes) and values=\"1|2|3\" (95 bytes) are for choice";
        if (kind != SC_CHOICE || !v[0]) to = NULL;
    } else if (!strcmp(key, "floors")) {
        to = it->options, cap = sizeof(it->options), wrong = "floors=\"cellar|ground|attic\" (map; 159 bytes)";
        if (kind != SC_MAP || !v[0]) to = NULL;
    } else if (!strcmp(key, "filter")) {
        to = it->filter, cap = sizeof(it->filter);
        wrong = "filter: general, key, consumable, quest, document, weapon (inventory list)";
        bool known = false;
        for (int i = 0; i < 6; ++i) known = known || !strcmp(v, filters[i]);
        if (kind != SC_LIST || !known) to = NULL;
    } else if (!strcmp(key, "dir")) {
        for (int i = 0; i < 4; ++i)
            if (!strcmp(v, dirs[i])) it->dir = i, ++number;
        if (kind == SC_GAUGE && number) return 1;
        wrong = "dir: right, left, up, down (gauge)";
    } else if (!strcmp(key, "ghost")) {
        if (kind == SC_GAUGE && MagScreenHex(v, &it->ghost)) {
            it->ghost |= 0x1000000;
            return 1;
        }
        wrong = "ghost=RRGGBB (gauge)";
    } else if (!strcmp(key, "cols")) {
        in = kind == SC_LIST ? &it->cols : NULL, least = 1, most = 16, wrong = "cols 1..16 (list as a grid)";
    } else if (!strcmp(key, "frames")) {
        in = kind == SC_GAUGE ? &it->frames : NULL, least = 1, most = 64, wrong = "frames 1..64 (gauge look=frames)";
    } else if (!strcmp(key, "notches")) {
        in = kind == SC_GAUGE ? &it->notches : NULL, least = 1, most = 60, wrong = "notches 1..60 (gauge)";
    } else if (!strcmp(key, "pulse")) {
        in = kind == SC_GAUGE ? &it->pulse : NULL, least = 1, most = 100,
        wrong = "pulse 1..100 (percent; the gauge blinks below it)";
    } else if (!strcmp(key, "speed")) {
        in = kind == SC_ROLL ? &it->speed : NULL, least = 5, most = 1000, wrong = "speed 5..1000 pixels per second (roll)";
    } else
        return 0;
    if (in && MagScreenNumber(v, least, most, in)) return 1;
    if (to && strlen(v) < cap) {
        strcpy_s(to, cap, v);
        return 1;
    }
    MagScreenFail(d, line, wrong);
    return -1;
}
static const struct {
    const char* word;
    int kind, value;
} mag_screen_looks[] = {{"flat", SC_PANEL, 2},         {"strike", SC_TEXT, 2},          {"frame", SC_BUTTON, 3},
                        {"line", SC_GAUGE, SG_LINE},   {"full", SC_GAUGE, SG_FULL},     {"dots", SC_GAUGE, SG_DOTS},
                        {"clock", SC_GAUGE, SG_CLOCK}, {"frames", SC_GAUGE, SG_FRAMES}, {"picture", SC_LIST, SL_PICTURE}};
enum { MAG_SCREEN_LOOKS = sizeof(mag_screen_looks) / sizeof(mag_screen_looks[0]) };
static int MagScreenLookOf(int kind, const char* v) { // look= sozcugu; -1: bu ogede yok
    if (!strcmp(v, "hidden")) return 1;
    if (!strcmp(v, "box")) return 0;
    for (int i = 0; i < MAG_SCREEN_LOOKS; ++i)
        if (mag_screen_looks[i].kind == kind && !strcmp(v, mag_screen_looks[i].word)) return mag_screen_looks[i].value;
    return -1;
}
static const char* MagScreenLookWord(int kind, int look) { // dosyaya yazilan sozcuk
    if (look == 1) return "hidden";
    for (int i = 0; i < MAG_SCREEN_LOOKS; ++i)
        if (mag_screen_looks[i].kind == kind && mag_screen_looks[i].value == look) return mag_screen_looks[i].word;
    return "box";
}
static u32* MagScreenColorOf(MagScreenItem* it, const char* key) { // select, border, track, on, off alanlari
    return !strcmp(key, "select")   ? &it->select
           : !strcmp(key, "border") ? &it->border
           : !strcmp(key, "track")  ? &it->track
           : !strcmp(key, "on")     ? &it->on
                                    : &it->off;
}
static void MagScreenOwn(MagScreenItem* it, const char* key) { // bilesenin bu yerinde degisen yazi (cevirisi de buraya ait)
    static const char* const words[] = {"text", "empty", "row", "tip", "confirm", "yes", "no", "options"};
    for (int i = 0; it->use && i < 8; ++i)
        if (!strcmp(key, words[i])) it->own |= 1 << i;
}
// Ogenin bir ozelligi (key=value). Bilesenin yerinde de ayni kurallar gecerlidir.
static bool MagScreenAttribute(MagScreenDef* d, MagScreenItem* it, const char* key, const char* v, int line) {
    const int kind = it->kind;
    if (!strcmp(key, "parent")) {
        int found = -1;
        for (int i = 0; i < d->count; ++i)
            if (!strcmp(d->item[i].name, v) && d->item[i].kind == SC_PANEL) found = i;
        if (found < 0) return MagScreenFail(d, line, "parent must be an earlier panel");
        it->parent = found;
    } else if (!strcmp(key, "anchor")) {
        it->anchor = -1;
        for (int a = 0; a < 9; ++a)
            if (!strcmp(v, mag_screen_anchors[a])) it->anchor = a;
        if (it->anchor < 0)
            return MagScreenFail(d, line,
                                 "anchor: top-left, top, top-right, left, center, right, bottom-left, bottom, bottom-right");
    } else if (!strcmp(key, "align")) {
        it->align = !strcmp(v, "left") ? 0 : !strcmp(v, "center") ? 1 : !strcmp(v, "right") ? 2 : -1;
        if (it->align < 0) return MagScreenFail(d, line, "align: left, center, right");
    } else if (!strcmp(key, "text")) {
        if (strlen(v) >= sizeof(it->text)) return MagScreenFail(d, line, "text too long (159 bytes)");
        strcpy_s(it->text, sizeof(it->text), v);
    } else if (!strcmp(key, "empty") || !strcmp(key, "row")) {
        const size_t cap = key[0] == 'e' ? sizeof(it->empty) : sizeof(it->row);
        if (kind != SC_LIST || strlen(v) >= cap)
            return MagScreenFail(d, line, "empty= (95 bytes) and row= (159 bytes) are for lists");
        strcpy_s(key[0] == 'e' ? it->empty : it->row, cap, v);
    } else if (!strcmp(key, "font")) {
        if ((v[0] != '@' && strcmp(v, "pixel")) || strlen(v) >= sizeof(it->font))
            return MagScreenFail(d, line, "font=@font.x or pixel");
        strcpy_s(it->font, sizeof(it->font), v);
    } else if (!strcmp(key, "image")) {
        if (v[0] != '@' || strlen(v) >= sizeof(it->image)) return MagScreenFail(d, line, "image=@image.x");
        strcpy_s(it->image, sizeof(it->image), v);
    } else if (!strcmp(key, "action")) {
        if (strlen(v) >= sizeof(it->action) || !MagScreenAction(v))
            return MagScreenFail(
                d, line,
                "action: close, back, open:@ui.x, event:Name, set:GAME.x=N, add:GAME.x=N, toggle:GAME.x, language:code, save:N, load:N, load:last, page:N|next|prev, floor:next|prev, keys:reset, read:selected, combine:selected, restart, quit");
        strcpy_s(it->action, sizeof(it->action), v);
    } else if (!strcmp(key, "bind")) {
        if (strlen(v) >= sizeof(it->bind) || !MagScreenBind(v))
            return MagScreenFail(
                d, line,
                "bind: GAME.x, HEALTH, STAMINA, ITEM.item.x, STAT.x, ABILITY.x, COUNT.x, OPTION.x, VOLUME.x, BOSS.percent ...");
        strcpy_s(it->bind, sizeof(it->bind), v);
    } else if (!strcmp(key, "source")) {
        if (kind == SC_ROLL ? v[0] != '@' || strlen(v) >= sizeof(it->source)
                            : strcmp(v, "inventory") && strcmp(v, "text") && strcmp(v, "quests") && strcmp(v, "saves") &&
                                  strcmp(v, "notes") && strcmp(v, "keys") && strcmp(v, "awards"))
            return MagScreenFail(
                d, line,
                "source: inventory, quests, saves, notes, keys or text (rows separated by |); roll: @item.x (its pages)");
        strcpy_s(it->source, sizeof(it->source), v);
    } else if (!strcmp(key, "color")) {
        if (!MagScreenHex(v, &it->color)) return MagScreenFail(d, line, "color=RRGGBB");
        it->color |= 0x1000000;
    } else if (!strcmp(key, "fill")) {
        if (!MagScreenHex(v, &it->fill)) return MagScreenFail(d, line, "fill=RRGGBB");
        it->fill |= 0x1000000;
    } else if (!strcmp(key, "select") || !strcmp(key, "border") || !strcmp(key, "track") || !strcmp(key, "on") ||
               !strcmp(key, "off")) {
        u32* c = MagScreenColorOf(it, key);
        if (!MagScreenHex(v, c)) return MagScreenFail(d, line, "colors: select= border= track= on= off=RRGGBB");
        *c |= 0x1000000;
    } else if (!strcmp(key, "size")) {
        if (!MagScreenNumber(v, 1, 4, &it->size)) return MagScreenFail(d, line, "size 1..4");
    } else if (!strcmp(key, "max")) {
        if (!MagScreenNumber(v, 1, 1000000, &it->max)) { // sayi ya da bag (HEALTH.max, STAT.can)
            if (kind != SC_GAUGE || !v[0] || !MagScreenBind(v) || strlen(v) >= sizeof(it->max_bind))
                return MagScreenFail(d, line, "max 1..1000000 (gauge: also a value, like max=HEALTH.max)");
            strcpy_s(it->max_bind, sizeof(it->max_bind), v);
        }
    } else if (!strcmp(key, "rows")) {
        if (!MagScreenNumber(v, 1, 32, &it->rows)) return MagScreenFail(d, line, "rows 1..32");
    } else if (!strcmp(key, "focus")) {
        if (!MagScreenNumber(v, 0, 999, &it->focus)) return MagScreenFail(d, line, "focus order 0..999");
    } else if (!strcmp(key, "here") || !strcmp(key, "room") || !strcmp(key, "unknown") || !strcmp(key, "line")) {
        u32* c = key[0] == 'h' ? &it->here : key[0] == 'r' ? &it->room : key[0] == 'u' ? &it->unknown : &it->link;
        if (!MagScreenHex(v, c)) return MagScreenFail(d, line, "map colors: here= room= unknown= line=RRGGBB");
        *c |= 0x1000000;
    } else if (!strcmp(key, "box")) {
        if (!MagScreenNumber(v, 30, 100, &it->box)) return MagScreenFail(d, line, "box 30..100 (percent of the cell)");
    } else if (!strcmp(key, "wrap")) {
        if (kind != SC_TEXT || (strcmp(v, "true") && strcmp(v, "false"))) return MagScreenFail(d, line, "wrap=true|false (text)");
        it->wrap = !strcmp(v, "true");
    } else if (!strcmp(key, "look")) {
        it->look = MagScreenLookOf(kind, v);
        if (it->look < 0)
            return MagScreenFail(
                d, line,
                "look: box, hidden; panel: flat; text: strike; button: frame; gauge: line, full, dots, clock, frames; list: picture");
    } // 25.7d
    else {
        const int more = MagScreenExtra(d, it, key, v, line); // Eksikler 9
        if (more < 0) return false;
        if (!more)
            return MagScreenFail(
                d, line,
                "unknown attribute (parent, anchor, align, text, font, image, action, bind, source, color, fill, size, max, rows, focus, look, wrap, page, show, enable, tip, confirm ...; see the guide, chapter UI)");
    }
    MagScreenOwn(it, key);
    return true;
}
// Ozelligi varsayilanina dondurur (bilesenin yerinde bos deger: oge.image="").
static bool MagScreenErase(MagScreenItem* it, const char* key) {
#define MAG_SCREEN_AT(field) offsetof(MagScreenItem, field), sizeof(((MagScreenItem*)0)->field)
    static const struct {
        const char* key;
        size_t at, size;
    } all[] = {{"text", MAG_SCREEN_AT(text)},     {"empty", MAG_SCREEN_AT(empty)},     {"row", MAG_SCREEN_AT(row)},
               {"font", MAG_SCREEN_AT(font)},     {"image", MAG_SCREEN_AT(image)},     {"action", MAG_SCREEN_AT(action)},
               {"bind", MAG_SCREEN_AT(bind)},     {"source", MAG_SCREEN_AT(source)},   {"color", MAG_SCREEN_AT(color)},
               {"fill", MAG_SCREEN_AT(fill)},     {"align", MAG_SCREEN_AT(align)},     {"look", MAG_SCREEN_AT(look)},
               {"wrap", MAG_SCREEN_AT(wrap)},     {"show", MAG_SCREEN_AT(show)},       {"enable", MAG_SCREEN_AT(enable)},
               {"active", MAG_SCREEN_AT(active)}, {"marker", MAG_SCREEN_AT(marker)},   {"cell", MAG_SCREEN_AT(cell)},
               {"tip", MAG_SCREEN_AT(tip)},       {"confirm", MAG_SCREEN_AT(confirm)}, {"yes", MAG_SCREEN_AT(yes)},
               {"no", MAG_SCREEN_AT(no)},         {"options", MAG_SCREEN_AT(options)}, {"floors", MAG_SCREEN_AT(options)},
               {"values", MAG_SCREEN_AT(values)}, {"filter", MAG_SCREEN_AT(filter)},   {"page", MAG_SCREEN_AT(page)},
               {"cols", MAG_SCREEN_AT(cols)},     {"frames", MAG_SCREEN_AT(frames)},   {"notches", MAG_SCREEN_AT(notches)},
               {"pulse", MAG_SCREEN_AT(pulse)},   {"speed", MAG_SCREEN_AT(speed)},     {"ghost", MAG_SCREEN_AT(ghost)},
               {"here", MAG_SCREEN_AT(here)},     {"room", MAG_SCREEN_AT(room)},       {"unknown", MAG_SCREEN_AT(unknown)},
               {"line", MAG_SCREEN_AT(link)},     {"box", MAG_SCREEN_AT(box)},         {"select", MAG_SCREEN_AT(select)},
               {"border", MAG_SCREEN_AT(border)}, {"track", MAG_SCREEN_AT(track)},     {"on", MAG_SCREEN_AT(on)},
               {"off", MAG_SCREEN_AT(off)},       {"dir", MAG_SCREEN_AT(dir)},         {"fill_image", MAG_SCREEN_AT(fill_image)},
               {"max", MAG_SCREEN_AT(max_bind)},  {"size", MAG_SCREEN_AT(size)},       {"rows", MAG_SCREEN_AT(rows)}};
#undef MAG_SCREEN_AT
    for (int i = 0; i < (int)(sizeof(all) / sizeof(*all)); ++i)
        if (!strcmp(all[i].key, key)) {
            memset((char*)it + all[i].at, 0, all[i].size);
            if (!strcmp(key, "max")) it->max = 100;
            if (!strcmp(key, "size")) it->size = 1;
            if (!strcmp(key, "rows")) it->rows = 4;
            return true;
        }
    return false;
}
// Ozellikler bitince ogenin kendi kurallari.
static bool MagScreenFinish(MagScreenDef* d, MagScreenItem* it, int line) {
    const int kind = it->kind;
    if (kind == SC_IMAGE && !it->image[0]) return MagScreenFail(d, line, "image needs image=@image.x");
    if ((kind == SC_SLIDER || kind == SC_GAUGE) && it->bind[0] && !strcmp(it->bind, "HEALTH") && kind == SC_SLIDER)
        return MagScreenFail(d, line, "slider cannot write HEALTH");
    if (kind == SC_CHOICE && (!it->options[0] || !it->bind[0]))
        return MagScreenFail(d, line, "choice needs bind= and options=\"a|b|c\"");
    if (kind == SC_CHOICE && it->values[0] &&
        MagScreenPartOf(it->values, -1, NULL, 0) != MagScreenPartOf(it->options, -1, NULL, 0))
        return MagScreenFail(d, line, "choice: values= and options= need the same number of parts");
    if (kind == SC_GAUGE && it->look == SG_FRAMES && !it->image[0])
        return MagScreenFail(d, line, "gauge look=frames needs image=@image.x and frames=N");
    if (kind != SC_CHOICE && !strcmp(it->bind, "LANGUAGE")) return MagScreenFail(d, line, "LANGUAGE is for choice");
    if (kind == SC_ROLL && !it->speed) it->speed = 40;
    if (it->page > d->pages) d->pages = it->page;
    return true;
}
static bool MagScreenParse(char* text, MagScreenDef* d);
// Bilesenin dosyasi; NULL: yok ya da hatali (why yazildi).
static const MagScreenDef* MagScreenComponent(const char* ref, char why[200]) {
    static MagScreenDef comp;
    static char text[32768];
    const int a = ref[0] == '@' ? MagFindContent(ref + 1) : -1;
    if (a < 0 || mag_project.entries[a].type != MAG_CONTENT_UI) return sprintf_s(why, 200, "unknown component %.60s", ref), NULL;
    memset(&comp, 0, sizeof(comp));
    comp.asset = a;
    strcpy_s(comp.id, sizeof(comp.id), mag_project.entries[a].id);
    if (!MagReadDataText(mag_project.entries[a].file, text, sizeof(text)))
        return sprintf_s(why, 200, "cannot read component %.60s", ref), NULL;
    static bool inside; // parca parcanin icine girmez (kendini cagiran dosya donguye girmesin)
    if (inside) return sprintf_s(why, 200, "a component cannot hold another component"), NULL;
    inside = true;
    const bool read = MagScreenParse(text, &comp);
    inside = false;
    if (!read) return strncpy_s(why, 200, comp.error, _TRUNCATE), NULL;
    if (!comp.component) return sprintf_s(why, 200, "%.60s is not a component (component true)", ref), NULL;
    bool one = comp.count > 0 && comp.item[0].kind == SC_PANEL;
    for (int i = 1; i < comp.count; ++i) one = one && comp.item[i].parent >= 0;
    if (!one) return sprintf_s(why, 200, "component %.60s: everything must be inside its first panel", ref), NULL;
    return &comp;
}
// Bilesenin ogelerini ekranin sonuna koyar (yazilan farklar haric). Editor de farki bununla bulur.
static bool MagScreenPlace(MagScreenDef* d, const MagScreenDef* comp, const char* ref, const char* name, int x, int y, int line) {
    char why[160];
    if (d->uses == MAG_SCREEN_USES) return MagScreenFail(d, line, "at most 32 components");
    if (d->count + comp->count > MAG_SCREEN_ITEMS) return MagScreenFail(d, line, "at most 160 elements (components count too)");
    MagScreenUse* u = &d->use[d->uses];
    const int base = d->count;
    strcpy_s(u->name, sizeof(u->name), name);
    strcpy_s(u->ref, sizeof(u->ref), ref);
    u->first = base, u->count = comp->count;
    for (int i = 0; i < comp->count; ++i) {
        MagScreenItem* it = &d->item[base + i];
        *it = comp->item[i];
        it->use = d->uses + 1, it->own = 0, it->line = line;
        it->focus = base + it->focus > 999 ? 999 : base + it->focus;
        it->parent = i ? base + it->parent : -1;
        if (!i) it->x = (f32)x, it->y = (f32)y, it->anchor = 0;
        if ((i ? sprintf_s(why, sizeof(why), "%s_%s", name, comp->item[i].name) : sprintf_s(why, sizeof(why), "%s", name)) >= 32)
            return MagScreenFail(d, line, "component name too long (name_element at most 31)");
        strcpy_s(it->name, sizeof(it->name), why);
        for (int k = 0; k < base; ++k)
            if (!strcmp(d->item[k].name, it->name)) return MagScreenFail(d, line, "duplicate element name");
        if (it->page > d->pages) d->pages = it->page;
    }
    d->count += comp->count;
    ++d->uses;
    return true;
}
static bool MagScreenUseRow(MagScreenDef* d, char* p, int line) { // "use" satirinin gerisi
    char* f[4];
    char why[200];
    int x, y;
    for (int i = 0; i < 4; ++i) {
        char* v;
        f[i] = MagScreenToken(&p, &v);
        if (!f[i] || v) return MagScreenFail(d, line, "use NAME @ui.component X Y [parent= anchor= ...] [element.text=...]");
    }
    if (d->component) return MagScreenFail(d, line, "a component cannot hold another component");
    if (!MagScreenName(f[0]) || strlen(f[1]) >= 64 || !MagScreenNumber(f[2], -4096, 4096, &x) ||
        !MagScreenNumber(f[3], -4096, 4096, &y))
        return MagScreenFail(d, line, "use NAME @ui.component X Y [parent= anchor= ...] [element.text=...]");
    const MagScreenDef* comp = MagScreenComponent(f[1], why);
    if (!comp) return MagScreenFail(d, line, why);
    if (!MagScreenPlace(d, comp, f[1], f[0], x, y, line)) return false;
    const MagScreenUse u = d->use[d->uses - 1];
    char *key, *v;
    while ((key = MagScreenToken(&p, &v))) {
        if (!v) return MagScreenFail(d, line, "attribute needs key=value");
        char* dot = strchr(key, '.');
        MagScreenItem* it = &d->item[u.first];
        if (dot) {
            *dot++ = 0;
            it = NULL;
            for (int k = 0; k < u.count && !it; ++k)
                if (!strcmp(comp->item[k].name, key)) it = &d->item[u.first + k];
            if (!it) { // bilesenden silinmis oge: ekran yine acilir, proje denetimi soyler
                sprintf_s(d->lost, sizeof(d->lost), "%s.%s", u.name, key);
                continue;
            }
            if (!strcmp(dot, "parent") || !strcmp(dot, "anchor"))
                return MagScreenFail(d, line, "places inside a component are changed in the component");
            key = dot;
        } else if (!strcmp(key, "parent")) { // kendi icine konamaz
            for (int k = 0; k < u.count; ++k)
                if (!strcmp(d->item[u.first + k].name, v)) return MagScreenFail(d, line, "parent must be an earlier panel");
        }
        if (!v[0] && MagScreenErase(it, key)) {
            MagScreenOwn(it, key);
            continue;
        }
        if (!MagScreenAttribute(d, it, key, v, line)) return false;
    }
    for (int k = 0; k < u.count; ++k)
        if (!MagScreenFinish(d, &d->item[u.first + k], line)) return false;
    return true;
}
static bool MagScreenParse(char* text, MagScreenDef* d) {
    int asset = d->asset;
    char id[64];
    strcpy_s(id, sizeof(id), d->id);
    memset(d, 0, sizeof(*d));
    d->asset = asset;
    strcpy_s(d->id, sizeof(d->id), id);
    d->design_w = 1280;
    d->design_h = 720;
    d->panel = 0x20272F;
    d->accent = 0xBFA77A;
    d->text = 0xEBE9E3;
    d->dim = 0x78818B;
    bool header = false;
    int line = 0;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(row);
        while (n && (row[n - 1] == '\r' || row[n - 1] == ' ')) row[--n] = 0;
        char* p = row;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p || *p == '#') continue;
        if (!header) {
            if (strcmp(p, "MAG_SCREEN 1")) return MagScreenFail(d, line, "expected MAG_SCREEN 1");
            header = true;
            continue;
        }
        char* value;
        char* word = MagScreenToken(&p, &value);
        if (!strcmp(word, "back")) {
            char* v;
            char* t = MagScreenToken(&p, &v);
            if (!t || (strcmp(t, "true") && strcmp(t, "false")))
                return MagScreenFail(d, line, "back true|false (P closes the screen)");
            d->back = !strcmp(t, "true");
            continue;
        }
        if (!strcmp(word, "component")) {
            char* v;
            char* t = MagScreenToken(&p, &v);
            if (!t || (strcmp(t, "true") && strcmp(t, "false")) || d->count)
                return MagScreenFail(d, line, "component true|false (before the elements)");
            d->component = !strcmp(t, "true");
            continue;
        }
        if (!strcmp(word, "use")) {
            if (!MagScreenUseRow(d, p, line)) return false;
            continue;
        }
        if (!strcmp(word, "backdrop")) {
            char* v;
            char* t = MagScreenToken(&p, &v);
            if (!t || t[0] != '@' || strlen(t) >= sizeof(d->backdrop))
                return MagScreenFail(d, line, "backdrop @cinema.x (a scene drawn behind the screen)");
            strcpy_s(d->backdrop, sizeof(d->backdrop), t);
            continue;
        }
        if (!strcmp(word, "enter")) {
            char* v;
            char* t = MagScreenToken(&p, &v);
            char* ms = t ? MagScreenToken(&p, &v) : NULL;
            d->enter = !t ? 0 : !strcmp(t, "fade") ? 1 : !strcmp(t, "rise") ? 2 : 0;
            if (!d->enter || !ms || !MagScreenNumber(ms, 50, 3000, &d->enter_ms))
                return MagScreenFail(d, line, "enter fade|rise MILLISECONDS (50..3000)");
            continue;
        }
        if (!strcmp(word, "modal")) {
            char* v;
            char* t = MagScreenToken(&p, &v);
            if (!t || (strcmp(t, "true") && strcmp(t, "false"))) return MagScreenFail(d, line, "modal true|false");
            d->modal = !strcmp(t, "true");
            continue;
        }
        if (!strcmp(word, "design")) {
            char* v;
            char* a = MagScreenToken(&p, &v);
            char* b = a ? MagScreenToken(&p, &v) : NULL;
            if (!a || !b || !MagScreenNumber(a, 320, 3840, &d->design_w) || !MagScreenNumber(b, 240, 2160, &d->design_h))
                return MagScreenFail(d, line, "design W H (320..3840 x 240..2160)");
            continue;
        }
        if (!strcmp(word, "theme")) {
            char* key;
            char* v;
            while ((key = MagScreenToken(&p, &v))) {
                bool ok = v != NULL;
                if (ok && !strcmp(key, "panel"))
                    ok = MagScreenHex(v, &d->panel);
                else if (ok && !strcmp(key, "accent"))
                    ok = MagScreenHex(v, &d->accent);
                else if (ok && !strcmp(key, "text"))
                    ok = MagScreenHex(v, &d->text);
                else if (ok && !strcmp(key, "dim"))
                    ok = MagScreenHex(v, &d->dim);
                else if (ok && (!strcmp(key, "button") || !strcmp(key, "border") || !strcmp(key, "select"))) {
                    u32* c = key[0] == 's' ? &d->select : key[1] == 'u' ? &d->button : &d->border;
                    ok = MagScreenHex(v, c);
                    *c |= 0x1000000;
                } else if (ok && !strcmp(key, "font")) {
                    ok = (v[0] == '@' || !strcmp(v, "pixel")) && strlen(v) < sizeof(d->font);
                    if (ok) strcpy_s(d->font, sizeof(d->font), v);
                } else
                    ok = false;
                if (!ok)
                    return MagScreenFail(d, line, "theme panel= accent= text= dim= button= border= select=RRGGBB font=@font.x");
            }
            continue;
        }
        int kind = -1;
        for (int k = 0; k < SC_KINDS; ++k)
            if (!strcmp(word, mag_screen_kinds[k])) kind = k;
        if (kind < 0)
            return MagScreenFail(
                d, line,
                "unknown element (panel, text, image, button, toggle, slider, list, gauge, map, choice, roll, use) or header (modal, back, design, theme, backdrop, enter, component)");
        if (d->count == MAG_SCREEN_ITEMS) return MagScreenFail(d, line, "at most 160 elements");
        MagScreenItem* it = &d->item[d->count];
        memset(it, 0, sizeof(*it));
        it->kind = kind;
        it->parent = -1;
        it->size = 1;
        it->max = 100;
        it->rows = 4;
        it->line = line;
        it->focus = d->count;
        char* fields[5];
        for (int i = 0; i < 5; ++i) {
            char* v;
            fields[i] = MagScreenToken(&p, &v);
            if (!fields[i] || v) return MagScreenFail(d, line, "element needs: kind name x y w h");
        }
        int x, y, w, h;
        if (!MagScreenName(fields[0]) || !MagScreenNumber(fields[1], -4096, 4096, &x) ||
            !MagScreenNumber(fields[2], -4096, 4096, &y) || !MagScreenNumber(fields[3], 1, 4096, &w) ||
            !MagScreenNumber(fields[4], 1, 4096, &h))
            return MagScreenFail(d, line, "name a-z0-9_ (max 31), x y -4096..4096, w h 1..4096");
        for (int i = 0; i < d->count; ++i)
            if (!strcmp(d->item[i].name, fields[0])) return MagScreenFail(d, line, "duplicate element name");
        strcpy_s(it->name, sizeof(it->name), fields[0]);
        it->x = (f32)x;
        it->y = (f32)y;
        it->w = (f32)w;
        it->h = (f32)h;
        char* key;
        char* v;
        while ((key = MagScreenToken(&p, &v))) {
            if (!v) return MagScreenFail(d, line, "attribute needs key=value");
            if (!MagScreenAttribute(d, it, key, v, line)) return false;
        }
        if (!MagScreenFinish(d, it, line)) return false;
        ++d->count;
    }
    if (!header) return MagScreenFail(d, line, "expected MAG_SCREEN 1");
    d->ok = true;
    return true;
}
static const MagScreenDef* MagScreenDefOf(int asset) {
    if (asset < 0 || asset >= mag_project.count || mag_project.entries[asset].type != MAG_CONTENT_UI) return NULL;
    for (int i = 0; i < mag_screen_def_count; ++i)
        if (mag_screen_defs[i].asset == asset && !strcmp(mag_screen_defs[i].id, mag_project.entries[asset].id))
            return &mag_screen_defs[i];
    int slot = mag_screen_def_count < MAG_SCREEN_DEFS ? mag_screen_def_count++ : (asset % MAG_SCREEN_DEFS);
    MagScreenDef* d = &mag_screen_defs[slot];
    memset(d, 0, sizeof(*d));
    d->asset = asset;
    strcpy_s(d->id, sizeof(d->id), mag_project.entries[asset].id);
    static char text[32768];
    if (!MagReadDataText(mag_project.entries[asset].file, text, sizeof(text))) {
        MagScreenFail(d, 0, "cannot read screen file");
    } else
        MagScreenParse(text, d);
    if (!d->ok) strcpy_s(mag_screen_error, sizeof(mag_screen_error), d->error);
    return d;
}
