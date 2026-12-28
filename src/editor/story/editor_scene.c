// Ara sahne duzenleyici (Asama 20.2). Ara sahne, betikteki bir olaydir: '// @cutscene Baslik' satirinin hemen altindaki
// 'event Ad() {'. Govdesinin her satiri bir adimdir; taninan kaliplar gorsel adimdir, digerleri 'kod' adimi olarak aynen
// kalir. Tek kaynak metindir: gorsel duzenleyici satirlari okur ve yazar, metinde yapilan degisiklik dogrudan gorunur.
enum {
    SCN_WAIT,
    SCN_WAIT_UNTIL,
    SCN_SAY,
    SCN_CAMERA,
    SCN_FOLLOW,
    SCN_MOVE,
    SCN_PLAY,
    SCN_SOUND,
    SCN_MUSIC,
    SCN_LOCK,
    SCN_UNLOCK,
    SCN_CODE,
    SCN_KINDS
};
static const char* ed_scene_kinds[SCN_KINDS] = {"bekle",     "koşulu bekle", "konus", "kamera", "kamera oyuncuyu izler",
                                                "yuru",      "animasyon",    "ses",   "muzik",  "kilitle",
                                                "kilidi aç", "kod"};
typedef struct {
    int kind;
    char a[320], b[96], c[64];
} EdSceneStep;
typedef struct {
    char title[96], name[64];
    size_t body, end;
} EdSceneInfo; // body: govdenin ilk satiri, end: kapanis '}' satiri (bayt)
static const char* EdSceneTrim(const char* p, const char* end, size_t* n) {
    while (p < end && (*p == ' ' || *p == '\t')) ++p;
    const char* e = end;
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) --e;
    *n = (size_t)(e - p);
    return p;
}
// Sahneleri bulur. Donus: sayi.
static int EdSceneList(const char* text, EdSceneInfo* out, int cap) {
    int n = 0;
    for (const char* p = text; *p && n < cap;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        size_t len;
        const char* t = EdSceneTrim(p, end, &len);
        if (len > 13 && !strncmp(t, "// @cutscene ", 13)) {
            EdSceneInfo* s = &out[n];
            memset(s, 0, sizeof(*s));
            size_t tl = len - 13 < 95 ? len - 13 : 95;
            memcpy(s->title, t + 13, tl);
            s->title[tl] = 0;
            const char* q = *end ? end + 1 : end;
            const char* qe = strchr(q, '\n');
            if (!qe) qe = q + strlen(q);
            size_t ql;
            const char* h = EdSceneTrim(q, qe, &ql);
            if (ql > 8 && !strncmp(h, "event ", 6)) {
                const char* name = h + 6;
                const char* paren = memchr(name, '(', ql - 6);
                if (paren && paren - name < 63 && memchr(h, '{', ql)) {
                    memcpy(s->name, name, (size_t)(paren - name));
                    s->name[paren - name] = 0;
                    // Govde: kapanis, derinligi sifira indiren satir (dizgi icindeki parantezler sayilmaz).
                    int depth = 1;
                    const char* line = *qe ? qe + 1 : qe;
                    s->body = (size_t)(line - text);
                    while (*line) {
                        const char* le = strchr(line, '\n');
                        if (!le) le = line + strlen(line);
                        bool quote = false;
                        for (const char* c = line; c < le; ++c) {
                            if (*c == '"' && (c == line || c[-1] != '\\'))
                                quote = !quote;
                            else if (!quote && *c == '{')
                                ++depth;
                            else if (!quote && *c == '}')
                                --depth;
                        }
                        if (depth <= 0) {
                            s->end = (size_t)(line - text);
                            ++n;
                            break;
                        }
                        line = *le ? le + 1 : le;
                    }
                }
            }
        }
        p = *end ? end + 1 : end;
    }
    return n;
}
// Dizgi kacisi: Say("...") icin.
static void EdSceneUnquote(const char* in, size_t n, char* out, size_t cap) {
    size_t k = 0;
    for (size_t i = 0; i < n && k + 1 < cap; ++i) {
        if (in[i] == '\\' && i + 1 < n) {
            ++i;
            out[k++] = in[i] == 'n' ? '\n' : in[i];
        } else
            out[k++] = in[i];
    }
    out[k] = 0;
}
static bool EdSceneQuote(const char* in, char* out, size_t cap) {
    size_t k = 0;
    for (; *in; ++in) {
        if (k + 3 >= cap) return false;
        if (*in == '"' || *in == '\\') out[k++] = '\\';
        if (*in == '\n') {
            out[k++] = '\\';
            out[k++] = 'n';
            continue;
        }
        if (*in == '\r') continue;
        out[k++] = *in;
    }
    out[k] = 0;
    return true;
}
// 'Ad(a, b, c);' kalibi: arguman metinlerini ayirir (dizgiler korunur). Donus: arguman sayisi ya da -1.
static int EdSceneCall(const char* line, size_t n, const char* name, char args[4][320]) {
    size_t ln = strlen(name);
    if (n < ln + 3 || strncmp(line, name, ln) || line[ln] != '(' || line[n - 1] != ';' || line[n - 2] != ')') return -1;
    int count = 0;
    size_t start = ln + 1, depth = 0;
    bool quote = false;
    for (size_t i = ln + 1; i < n - 1; ++i) {
        char c = line[i];
        if (c == '"' && line[i - 1] != '\\')
            quote = !quote;
        else if (!quote && c == '(')
            ++depth;
        else if (!quote && c == ')') {
            if (!depth) {
                if (count == 4) return -1;
                size_t a = start, b = i;
                while (a < b && line[a] == ' ') ++a;
                while (b > a && line[b - 1] == ' ') --b;
                if (b - a >= 320) return -1;
                memcpy(args[count], line + a, b - a);
                args[count][b - a] = 0;
                if (b > a || count) ++count;
                return i == n - 2 ? count : -1;
            }
            --depth;
        } else if (!quote && !depth && c == ',') {
            if (count == 4) return -1;
            size_t a = start, b = i;
            while (a < b && line[a] == ' ') ++a;
            while (b > a && line[b - 1] == ' ') --b;
            if (b - a >= 320) return -1;
            memcpy(args[count], line + a, b - a);
            args[count][b - a] = 0;
            ++count;
            start = i + 1;
        }
    }
    return -1;
}
static bool EdSceneName(const char* expr, char* name, size_t cap) {
    size_t n = strlen(expr);
    if (n > 8 && !strncmp(expr, "Find(\"", 6) && !strcmp(expr + n - 2, "\")")) {
        if (n - 8 >= cap) return false;
        memcpy(name, expr + 6, n - 8);
        name[n - 8] = 0;
        return true;
    }
    if (!strcmp(expr, "PLAYER")) {
        strcpy_s(name, cap, "PLAYER");
        return true;
    }
    return false;
}
static void EdSceneStepParse(const char* line, size_t n, EdSceneStep* s) {
    memset(s, 0, sizeof(*s));
    char args[4][320];
    int k;
    s->kind = SCN_CODE;
    size_t keep = n < 319 ? n : 319;
    memcpy(s->a, line, keep);
    s->a[keep] = 0;
    if (n > 11 && !strncmp(line, "wait until ", 11) && line[n - 1] == ';') {
        s->kind = SCN_WAIT_UNTIL;
        size_t m = n - 12 < 319 ? n - 12 : 319;
        memcpy(s->a, line + 11, m);
        s->a[m] = 0;
        return;
    }
    if (n > 6 && !strncmp(line, "wait ", 5) && line[n - 1] == ';') {
        bool digits = true;
        for (size_t i = 5; i < n - 1; ++i) digits = digits && line[i] >= '0' && line[i] <= '9';
        if (digits && n > 6) {
            s->kind = SCN_WAIT;
            memcpy(s->a, line + 5, n - 6);
            s->a[n - 6] = 0;
        }
        return;
    }
    static const char* say_tail = " wait until !Talking();";
    size_t tail = strlen(say_tail);
    if (n > tail && !strncmp(line + n - tail, say_tail, tail) && (k = EdSceneCall(line, n - tail, "Say", args)) == 1 &&
        args[0][0] == '"') {
        size_t m = strlen(args[0]);
        if (m >= 2 && args[0][m - 1] == '"') {
            s->kind = SCN_SAY;
            EdSceneUnquote(args[0] + 1, m - 2, s->a, sizeof(s->a));
        }
        return;
    }
    if ((k = EdSceneCall(line, n, "CameraPan", args)) == 3) {
        s->kind = SCN_CAMERA;
        strcpy_s(s->a, sizeof(s->a), args[0]);
        strncpy_s(s->b, sizeof(s->b), args[1], _TRUNCATE);
        strncpy_s(s->c, sizeof(s->c), args[2], _TRUNCATE);
        return;
    }
    static const char *follow = "Follow(CAMERA, PLAYER, 0);", *lock = "Cutscene(true);", *unlock = "Cutscene(false);";
    if (n == strlen(follow) && !strncmp(line, follow, n)) {
        s->kind = SCN_FOLLOW;
        s->a[0] = 0;
        return;
    }
    if ((k = EdSceneCall(line, n, "MoveTo", args)) == 3) {
        char name[96];
        if (EdSceneName(args[0], name, sizeof(name)) && strcmp(name, "PLAYER")) {
            s->kind = SCN_MOVE;
            strcpy_s(s->a, sizeof(s->a), name);
            strncpy_s(s->b, sizeof(s->b), args[1], _TRUNCATE);
            strncpy_s(s->c, sizeof(s->c), args[2], _TRUNCATE);
        }
        return;
    }
    if ((k = EdSceneCall(line, n, "Play", args)) == 2) {
        char name[96];
        if (EdSceneName(args[0], name, sizeof(name))) {
            s->kind = SCN_PLAY;
            strcpy_s(s->a, sizeof(s->a), name);
            strncpy_s(s->b, sizeof(s->b), args[1], _TRUNCATE);
        }
        return;
    }
    if ((k = EdSceneCall(line, n, "Sound", args)) == 1) {
        s->kind = SCN_SOUND;
        strcpy_s(s->a, sizeof(s->a), args[0]);
        return;
    }
    if ((k = EdSceneCall(line, n, "Music", args)) == 1) {
        s->kind = SCN_MUSIC;
        strcpy_s(s->a, sizeof(s->a), args[0]);
        return;
    }
    if (n == strlen(lock) && !strncmp(line, lock, n)) {
        s->kind = SCN_LOCK;
        s->a[0] = 0;
        return;
    }
    if (n == strlen(unlock) && !strncmp(line, unlock, n)) {
        s->kind = SCN_UNLOCK;
        s->a[0] = 0;
        return;
    }
}
// Sahnenin adimlari (bos satirlar atlanir).
static int EdSceneSteps(const char* text, const EdSceneInfo* scene, EdSceneStep* out, int cap) {
    int n = 0;
    for (const char* p = text + scene->body; p < text + scene->end && n < cap;) {
        const char* end = strchr(p, '\n');
        if (!end || end > text + scene->end) end = text + scene->end;
        size_t len;
        const char* t = EdSceneTrim(p, end, &len);
        if (len) EdSceneStepParse(t, len, &out[n++]);
        p = end < text + scene->end ? end + 1 : end;
    }
    return n;
}
static bool EdSceneStepLine(const EdSceneStep* s, char* out, size_t cap) {
    char q[700];
    switch (s->kind) {
    case SCN_WAIT: return snprintf(out, cap, "wait %s;", s->a) > 0;
    case SCN_WAIT_UNTIL: return snprintf(out, cap, "wait until %s;", s->a) > 0;
    case SCN_SAY: return EdSceneQuote(s->a, q, sizeof(q)) && snprintf(out, cap, "Say(\"%s\"); wait until !Talking();", q) > 0;
    case SCN_CAMERA: return snprintf(out, cap, "CameraPan(%s, %s, %s);", s->a, s->b, s->c) > 0;
    case SCN_FOLLOW: return snprintf(out, cap, "Follow(CAMERA, PLAYER, 0);") > 0;
    case SCN_MOVE:
        return EdSceneQuote(s->a, q, sizeof(q)) && snprintf(out, cap, "MoveTo(Find(\"%s\"), %s, %s);", q, s->b, s->c) > 0;
    case SCN_PLAY:
        if (!strcmp(s->a, "PLAYER")) return snprintf(out, cap, "Play(PLAYER, %s);", s->b) > 0;
        return EdSceneQuote(s->a, q, sizeof(q)) && snprintf(out, cap, "Play(Find(\"%s\"), %s);", q, s->b) > 0;
    case SCN_SOUND: return snprintf(out, cap, "Sound(%s);", s->a) > 0;
    case SCN_MUSIC: return snprintf(out, cap, "Music(%s);", s->a) > 0;
    case SCN_LOCK: return snprintf(out, cap, "Cutscene(true);") > 0;
    case SCN_UNLOCK: return snprintf(out, cap, "Cutscene(false);") > 0;
    default: return snprintf(out, cap, "%s", s->a) > 0;
    }
}
// Sahne govdesini adimlarla yeniden yazar; metnin geri kalani aynen kalir.
static bool EdSceneWrite(const char* text, const EdSceneInfo* scene, const EdSceneStep* steps, int count, char* out, size_t cap) {
    size_t at = 0;
    if (scene->body >= cap) return false;
    memcpy(out, text, scene->body);
    at = scene->body;
    for (int i = 0; i < count; ++i) {
        char line[800];
        if (!EdSceneStepLine(&steps[i], line, sizeof(line)) || !AseAppend(out, cap, &at, "    %s\n", line))
            return EdFail("Sahne metni çok uzun.");
    }
    size_t rest = strlen(text + scene->end);
    if (at + rest + 1 > cap) return EdFail("Sahne metni çok uzun.");
    memcpy(out + at, text + scene->end, rest + 1);
    return true;
}
// Yeni sahne: metnin sonuna '// @cutscene Baslik' + 'event SceneAd() { ... }'.
static bool EdSceneAdd(const char* text, const char* title, char* out, size_t cap, char* name, size_t name_cap) {
    if (!title[0] || strlen(title) > 80 || strchr(title, '\n')) return EdFail("Sahne başlığı 1..80 karakter.");
    char id[64] = "Scene";
    size_t k = 5;
    for (const char* p = title; *p && k < 40; ++p) {
        unsigned char c = (unsigned char)*p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            char ch = (char)(k == 5 && c >= 'a' && c <= 'z' ? c - 32 : c);
            id[k++] = ch;
        }
    }
    id[k] = 0;
    if (k == 5) strcpy_s(id, sizeof(id), "SceneNew");
    char unique[64];
    strcpy_s(unique, sizeof(unique), id);
    for (int n = 2; strstr(text, unique) && n < 100; ++n) snprintf(unique, sizeof(unique), "%s%d", id, n);
    size_t at = 0, len = strlen(text);
    if (len + 1 > cap) return false;
    memcpy(out, text, len + 1);
    at = len;
    if (!AseAppend(out, cap, &at,
                   "%s\n// @cutscene %s\nevent %s() {\n    Cutscene(true);\n    wait 500;\n    Cutscene(false);\n}\n",
                   len && text[len - 1] != '\n' ? "\n" : "", title, unique))
        return EdFail("Betik çok uzun.");
    strcpy_s(name, name_cap, unique);
    return true;
}
// Belge islemi (betik acikken): adimlarla sahneyi yazar; derlenmeyen sonuc reddedilir.
static bool ExSceneSet(int scene, const EdSceneStep* steps, int count) {
    if (!ex.active || ed.project.entries[ex.asset].type != MAG_CONTENT_SCRIPT) return EdFail("Bir betik açın.");
    static EdSceneInfo scenes[32];
    int n = EdSceneList(ex.text, scenes, 32);
    if (scene < 0 || scene >= n) return EdFail("Sahne yok.");
    static char out[EX_BYTES];
    return EdSceneWrite(ex.text, &scenes[scene], steps, count, out, sizeof(out)) && ExCommit(out);
}
static bool ExSceneNew(const char* title) {
    if (!ex.active || ed.project.entries[ex.asset].type != MAG_CONTENT_SCRIPT) return EdFail("Bir betik açın.");
    static char out[EX_BYTES];
    char name[64];
    return EdSceneAdd(ex.text, title, out, sizeof(out), name, sizeof(name)) && ExCommit(out);
}
