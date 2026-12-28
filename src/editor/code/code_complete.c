// Kod yazarken tamamlama (Eksikler 19): acilan liste (motor islevleri, sabitler, projenin adlari, dosyadaki adlar, dilin
// sozcukleri; yazi icinde "@icerik" ve nesne adlari) ve cagrinin imzasi (simdiki parametre belirgin). Liste ilk iki
// harfte, '.', "@ ve parametrenin turu belliyse '(' ile ','den sonra kendiliginden; Ctrl+Bosluk her yerde acar. Yukari/asagi secer,
// Enter ya da Tab yazar, Esc kapatir; fareyle de secilir. Kod alani: shell_text.c; ekran: code_screen.c.
enum { CC_FUNCTION, CC_CONSTANT, CC_WORD, CC_EVENT, CC_LOCAL, CC_ASSET, CC_OBJECT, CC_FIELD, CC_KINDS };
enum { CC_ITEMS = 200, CC_ROWS = 9 };
static const char* const cc_kind_labels[CC_KINDS] = {"işlev", "sabit", "sözcük", "olay", "bu dosyada", "içerik", "nesne", "alan"};
typedef struct {
    char name[64];
    int kind, api, score;
} CcItem;
static struct {
    bool open, forced;
    int start, count, sel, top;
    CcItem item[CC_ITEMS];
    ShRect box;
    char call[64]; // icinde durulan cagri ve parametre sirasi (-1: cagri yok)
    int arg, api;
    char own[200]; // betigin kendi olayinin imzasi
    unsigned revision; // sabitler ve nesneler projeden (ed_revision)
    int constants, objects;
} cc = {.arg = -1, .api = -1, .revision = 0xFFFFFFFFu};
static char cc_constant[ML_CONSTANTS][64];
static EdCodeObject cc_object[ED_CODE_OBJECTS];
static void CcRefresh(void) { // projeden gelen adlar
    if (cc.revision == ed_revision) return;
    cc.revision = ed_revision;
    mag_project = ed.project;
    cc.constants = MagScriptConstants();
    for (int i = 0; i < cc.constants; ++i) strcpy_s(cc_constant[i], 64, mag_script_all[i].name);
    cc.objects = EdCodeObjects(cc_object, ED_CODE_OBJECTS);
}
static bool CcLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
// Imlecin yeri: 0 kod, 1 yorum, 2 yazi (*quote: yazinin acilan tirnagi).
static int CcPlace(const char* t, int at, int* quote) {
    int state = 0;
    for (int i = 0; i < at && t[i]; ++i) {
        if (state == 0) {
            if (t[i] == '/' && t[i + 1] == '/') state = 1, ++i;
            else if (t[i] == '/' && t[i + 1] == '*') state = 3, ++i;
            else if (t[i] == '"' || t[i] == '\'') state = t[i] == '"' ? 2 : 4, *quote = i;
        } else if (state == 1) {
            if (t[i] == '\n') state = 0;
        } else if (state == 3) {
            if (t[i] == '*' && t[i + 1] == '/') state = 0, ++i;
        } else if (t[i] == '\\' && t[i + 1] && t[i + 1] != '\n')
            ++i;
        else if (t[i] == '\n' || t[i] == (state == 2 ? '"' : '\''))
            state = 0;
    }
    return state == 3 || state == 4 ? 1 : state;
}
static int CcApi(const char* name) {
    for (int i = 0; i < ED_API_COUNT; ++i)
        if (!strcmp(ed_api[i].name, name)) return i;
    return -1;
}
// Imleci saran cagri: adi ve kacinci parametre. Ifadenin basinda (; { }) durur; yazi icindeki ayrac sayilmaz.
static void CcCall(const char* t, int at) {
    cc.arg = cc.api = -1;
    cc.call[0] = cc.own[0] = 0;
    int depth = 0, commas = 0;
    for (int i = at - 1; i >= 0 && at - i < 2000; --i) {
        const char c = t[i];
        if (c == '"') { // yazinin basina atla
            int k = i - 1;
            while (k >= 0 && t[k] != '\n' && (t[k] != '"' || (k > 0 && t[k - 1] == '\\'))) --k;
            if (k >= 0 && t[k] == '"') i = k;
            continue;
        }
        if (c == ';' || c == '{' || c == '}') return;
        if (c == ')' || c == ']') ++depth;
        else if (c == '[' && depth) --depth;
        else if (c == ',' && !depth) ++commas;
        else if (c == '(') {
            if (depth) {
                --depth;
                continue;
            }
            int b = i;
            while (b > 0 && t[b - 1] == ' ') --b;
            int a = b;
            while (a > 0 && CcLetter(t[a - 1])) --a;
            if (a == b || b - a >= (int)sizeof(cc.call)) return;
            sprintf_s(cc.call, sizeof(cc.call), "%.*s", b - a, t + a);
            if (!strcmp(cc.call, "if") || !strcmp(cc.call, "while") || !strcmp(cc.call, "for") || !strcmp(cc.call, "foreach") || !strcmp(cc.call, "switch")) {
                cc.call[0] = 0;
                return;
            }
            cc.arg = commas, cc.api = CcApi(cc.call);
            if (cc.api < 0) { // betigin kendi olayi: tanimindaki parametreler
                char find[80];
                sprintf_s(find, sizeof(find), " %s(", cc.call);
                for (const char* p = t; (p = strstr(p, find)) != NULL; ++p) {
                    const char* line = p;
                    while (line > t && line[-1] != '\n') --line;
                    const char* close = strchr(p, ')');
                    const size_t n = close ? (size_t)(close - line + 1) : 0;
                    if (n && n < sizeof(cc.own) && !memchr(line, '\n', n) && CcLetter(*line) && strchr(close, '{') == close + strspn(close, ") ")) {
                        memcpy(cc.own, line, n), cc.own[n] = 0;
                        break;
                    }
                }
                if (!cc.own[0]) cc.arg = -1;
            }
            return;
        }
    }
}
// Imzanin k. parametresi: [*a, *b) araligi (bas ve sondaki bosluk disinda). Donus: var.
static bool CcParameter(const char* signature, int k, int* a, int* b) {
    const char* open = strchr(signature, '(');
    if (!open || k < 0) return false;
    int i = (int)(open - signature) + 1;
    for (; k > 0; --k) {
        while (signature[i] && signature[i] != ',' && signature[i] != ')') ++i;
        if (signature[i] != ',') return false;
        ++i;
    }
    while (signature[i] == ' ') ++i;
    *a = i;
    while (signature[i] && signature[i] != ',' && signature[i] != ')') ++i;
    *b = i;
    return *b > *a && strncmp(signature + *a, "void)", 5) != 0;
}
// Parametrenin adindan beklenen sabitler: item -> ITEM_, property -> nesne ozellikleri ... Donus: tur belli.
static bool CcExpected(char* prefix, size_t cap, bool* property) {
    static const char* const pairs[][2] = {{"item", "ITEM_"}, {"room", "ROOM_"}, {"sound", "SOUND_"}, {"image", "IMAGE_"}, {"key", "KEY_"}, {"trigger", "ON_"},
                                           {"ability", "ABILITY_"}, {"region", "REGION_"}, {"action", "ACTION_"}, {"template_id", "TEMPLATE_"}, {"preset", "PARTICLES_"},
                                           {"animation", "ANIMATION_"}, {"take", "ITEM_"}, {"give", "ITEM_"}};
    *property = false, prefix[0] = 0;
    int a, b;
    if (cc.api < 0 || !CcParameter(ed_api[cc.api].signature, cc.arg, &a, &b)) return false;
    char word[64];
    const char* s = ed_api[cc.api].signature;
    int k = b;
    while (k > a && CcLetter(s[k - 1])) --k;
    if (strncmp(s + a, "int", 3) || b - k >= (int)sizeof(word)) return false;
    memcpy(word, s + k, (size_t)(b - k)), word[b - k] = 0;
    if (!strcmp(word, "property")) return *property = true;
    if (!strcmp(word, "id")) { // Talk(DIALOGUE_), StartQuest(QUEST_)
        const char* n = ed_api[cc.api].name;
        if (strstr(n, "Quest")) strcpy_s(prefix, cap, "QUEST_");
        else if (!strncmp(n, "Talk", 4) || strstr(n, "Dialogue")) strcpy_s(prefix, cap, "DIALOGUE_");
        return prefix[0] != 0;
    }
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
        if (!strcmp(word, pairs[i][0])) return strcpy_s(prefix, cap, pairs[i][1]), true;
    return false;
}
// Ad yazilana uyuyor mu: 0 tam basi, 1 basi (buyuk/kucuk harf farkiyla), 2 icinde gecen, -1 uymaz.
static int CcMatch(const char* name, const char* typed, int n) {
    if (!strncmp(name, typed, (size_t)n)) return 0;
    if (!_strnicmp(name, typed, (size_t)n)) return 1;
    if (n < 3) return -1;
    for (const char* p = name + 1; *p; ++p)
        if (!_strnicmp(p, typed, (size_t)n)) return 2;
    return -1;
}
static void CcAdd(const char* name, int kind, int api, const char* typed, int n, int bonus) {
    const int m = CcMatch(name, typed, n);
    if (m < 0 || !name[0] || strlen(name) >= 64) return;
    const int score = m * 10 - bonus * 40 + (kind == CC_LOCAL ? 0 : kind == CC_EVENT ? 1 : kind == CC_WORD ? 2 : 3);
    int at = cc.count;
    for (int i = 0; i < cc.count; ++i) {
        if (!strcmp(cc.item[i].name, name)) return; // ilk kaynak kalir
        if (at == cc.count && (score < cc.item[i].score || (score == cc.item[i].score && _stricmp(name, cc.item[i].name) < 0))) at = i;
    }
    if (at >= CC_ITEMS) return;
    if (cc.count == CC_ITEMS) --cc.count;
    memmove(&cc.item[at + 1], &cc.item[at], (size_t)(cc.count - at) * sizeof(cc.item[0]));
    ++cc.count;
    CcItem* e = &cc.item[at];
    strcpy_s(e->name, sizeof(e->name), name);
    e->kind = kind, e->api = api, e->score = score;
}
static bool CcProperty(const char* name) { // nesne ozelligi sabiti (mag.h: X .. COMPANION)
    int first = -1;
    for (int i = 0; i < (int)(sizeof(mag_script_constants) / sizeof(mag_script_constants[0])); ++i) {
        if (first < 0 && !strcmp(mag_script_constants[i].name, "X")) first = i;
        if (first >= 0 && !strcmp(mag_script_constants[i].name, name)) return true;
        if (first >= 0 && !strcmp(mag_script_constants[i].name, "COMPANION")) return false;
    }
    return false;
}
// Dosyadaki adlar (yorum ve yazi disinda; yazilmakta olan sozcuk haric). fields: yalniz struct alanlari.
static void CcWords(const char* t, int caret, const char* typed, int n, bool fields) {
    int brace = 0, inside = 0;
    for (int i = 0; t[i];) {
        if (t[i] == '/' && t[i + 1] == '/') {
            while (t[i] && t[i] != '\n') ++i;
        } else if (t[i] == '/' && t[i + 1] == '*') {
            const char* end = strstr(t + i + 2, "*/");
            i = end ? (int)(end - t) + 2 : (int)strlen(t);
        } else if (t[i] == '"' || t[i] == '\'') {
            const char q = t[i++];
            while (t[i] && t[i] != q && t[i] != '\n') i += t[i] == '\\' && t[i + 1] ? 2 : 1;
            if (t[i]) ++i;
        } else if (CcLetter(t[i])) {
            const int a = i;
            while (CcLetter(t[i])) ++i;
            const bool here = caret >= a && caret <= i, number = t[a] >= '0' && t[a] <= '9';
            if (i - a == 6 && !memcmp(t + a, "struct", 6)) { // yalniz tanim: struct Ad {
                int k = i;
                while (t[k] == ' ' || t[k] == '\n' || CcLetter(t[k])) ++k;
                if (t[k] == '{') inside = brace + 1;
            }
            if (here || number || i - a < 2 || i - a >= 64) continue;
            char name[64];
            memcpy(name, t + a, (size_t)(i - a)), name[i - a] = 0;
            int k = i;
            while (t[k] == ' ') ++k;
            const bool field = inside && brace >= inside;
            if (fields) {
                if (field && (t[k] == ';' || t[k] == ',' || t[k] == '[')) CcAdd(name, CC_FIELD, -1, typed, n, 0);
            } else if (!field && CcApi(name) < 0) {
                const bool event = a > 6 && !memcmp(t + a - 6, "event ", 6);
                CcAdd(name, event ? CC_EVENT : CC_LOCAL, -1, typed, n, 0);
            }
        } else {
            if (t[i] == '{') ++brace;
            if (t[i] == '}' && --brace < inside) inside = 0;
            ++i;
        }
    }
}
static bool CcBound(const char* name) { // .magc'te cagrilabilir mi
    for (size_t i = 0; i < sizeof(mag_script_unbound) / sizeof(mag_script_unbound[0]); ++i)
        if (!strcmp(mag_script_unbound[i].name, name)) return false;
    return true;
}
static void CcClose(void) { cc.open = cc.forced = false, cc.count = 0, cc.box = (ShRect){0}; }
// Metin ya da imlec degisti: imza ve liste yenilenir.
static void CcUpdate(const char* t, int caret, bool magc, bool typed_now) {
    int quote = 0;
    const int place = CcPlace(t, caret, &quote);
    const bool was = cc.open, forced = cc.forced;
    char keep[64] = "";
    if (was && cc.sel < cc.count) strcpy_s(keep, sizeof(keep), cc.item[cc.sel].name);
    cc.arg = -1;
    if (place == 1) {
        CcClose();
        return;
    }
    CcCall(t, place == 2 ? quote : caret);
    if (!typed_now && !was) return;
    CcRefresh();
    cc.count = 0;
    int start = caret;
    if (place == 2) { // yazi: "@icerik" ya da nesne adi
        static const char* const named[] = {"Find", "Companion", "SetCompanion"};
        start = quote + 1;
        const char* typed = t + start;
        const int n = caret - start;
        if (n >= 64) {
            CcClose();
            return;
        }
        if (typed[0] == '@' && n > 0) {
            for (int i = 0; i < ed.project.count; ++i) {
                char id[72];
                snprintf(id, sizeof(id), "@%s", ed.project.entries[i].id);
                if (strlen(id) < 64) CcAdd(id, CC_ASSET, -1, typed, n, 0);
            }
            for (int i = 0; n >= 3 && i < cc.count;) // "@o": yalniz basi uyanlar yeter
                if (cc.item[i].score >= 20 && cc.count > 40) memmove(&cc.item[i], &cc.item[i + 1], (size_t)(--cc.count - i) * sizeof(cc.item[0]));
                else ++i;
        } else if (cc.api >= 0 && (!strcmp(cc.call, "Award") || !strcmp(cc.call, "Awarded"))) {
            for (int i = 0; i < ed.project.award_count; ++i) CcAdd(ed.project.awards[i].name, CC_OBJECT, -1, typed, n, 0);
        } else {
            bool object = false;
            for (size_t i = 0; i < sizeof(named) / sizeof(named[0]); ++i) object |= !strcmp(named[i], cc.call);
            const bool creature = strstr(cc.call, "Companion") != NULL;
            for (int i = 0; object && i < cc.objects; ++i)
                if (cc_object[i].type != ED_CODE_OBJECT_DOOR && (!creature || cc_object[i].type == ED_CODE_OBJECT_SPAWN)) CcAdd(cc_object[i].name, CC_OBJECT, -1, typed, n, 0);
        }
    } else {
        while (start > 0 && CcLetter(t[start - 1])) --start;
        const char* typed = t + start;
        const int n = caret - start;
        const bool member = start > 0 && t[start - 1] == '.' && !(start > 1 && t[start - 2] >= '0' && t[start - 2] <= '9');
        char expect[24] = "";
        bool property = false;
        const bool sure = !member && CcExpected(expect, sizeof(expect), &property);
        if ((n && typed[0] >= '0' && typed[0] <= '9') || n >= 64 || (!forced && !member && n < 2 && !(sure && n == 0) && !(sure && was))) {
            CcClose();
            return;
        }
        if (member)
            CcWords(t, caret, typed, n, true);
        else {
            for (int i = 0; i < cc.constants; ++i) {
                // ITEM_KEY gibi motor sabitleri esya degildir: icerik adlari yalniz projeden.
                const bool ours = i >= (int)(sizeof(mag_script_constants) / sizeof(mag_script_constants[0])), engine = !strcmp(expect, "KEY_") || !strcmp(expect, "ON_") || !strcmp(expect, "PARTICLES_");
                const bool wanted = sure && (property ? CcProperty(cc_constant[i]) : ours != engine && !strncmp(cc_constant[i], expect, strlen(expect)));
                if (n || forced ? true : wanted) CcAdd(cc_constant[i], CC_CONSTANT, -1, typed, n, wanted);
            }
            if (n || forced) {
                static const char* const script[] = {"event", "room", "wait", "until", "foreach", "in", "include", "string", "var", NULL};
                static const char* const both[] = {"if", "else", "while", "for", "return", "break", "continue", "struct", "int", "float", "bool", "void", "true", "false", NULL};
                CcWords(t, caret, typed, n, false);
                for (int i = 0; both[i]; ++i) CcAdd(both[i], CC_WORD, -1, typed, n, 0);
                for (int i = 0; magc && script[i]; ++i) CcAdd(script[i], CC_WORD, -1, typed, n, 0);
                for (int i = 0; i < ED_API_COUNT; ++i)
                    if (!magc || CcBound(ed_api[i].name)) CcAdd(ed_api[i].name, CC_FUNCTION, i, typed, n, 0);
                for (int i = 0; i < ed_event_count; ++i) CcAdd(ed_events[i].name, CC_EVENT, -1, typed, n, 0);
            }
        }
    }
    cc.start = start;
    // Tek oneri zaten yazilan sozcukse liste acilmaz.
    if (!cc.count || (cc.count == 1 && (int)strlen(cc.item[0].name) == caret - start && !strncmp(cc.item[0].name, t + start, (size_t)(caret - start)))) {
        CcClose();
        return;
    }
    cc.open = true, cc.sel = cc.top = 0;
    for (int i = 0; keep[0] && cc.start != caret && i < cc.count && i < CC_ROWS; ++i) // secim yerinde kalir (gorunen kisimda)
        if (!strcmp(cc.item[i].name, keep) && cc.item[i].score <= cc.item[0].score) cc.sel = i;
}
// Secileni yazar: islevde ayraclar da gelir, imlec aralarina konur.
static void CcAccept(int i) {
    if (i < 0 || i >= cc.count || sha.id != shu.focus) return;
    const CcItem e = cc.item[i];
    int end = sha.caret;
    while (e.kind != CC_ASSET && e.kind != CC_OBJECT && CcLetter(sha.text[end])) ++end; // sozcugun kalani da degisir
    ShAreaGroup(0);
    sha.anchor = cc.start, sha.caret = end;
    ShAreaInsert(e.name, false);
    const char next = sha.text[sha.caret];
    if (e.kind == CC_FUNCTION && next != '(') {
        const bool none = strstr(ed_api[e.api].signature, "(void)") != NULL;
        ShAreaInsert("()", false);
        if (!none) sha.caret = sha.anchor = sha.caret - 1;
    } else if ((e.kind == CC_ASSET || e.kind == CC_OBJECT) && next != '"') {
        ShAreaInsert("\"", false);
    } else if ((e.kind == CC_ASSET || e.kind == CC_OBJECT) && next == '"')
        sha.caret = sha.anchor = sha.caret + 1;
    ShAreaGroup(0);
    sha.changed = true;
    CcClose();
    if (e.kind == CC_FUNCTION) CcUpdate(sha.text, sha.caret, true, true); // parametrenin adlari hemen acilir
}
// Metin alanindan once: liste acikken tuslar ve tiklama onundur.
static void CcInput(uint64_t area) {
    ShInput* in = &shu.in;
    if (shu.focus != area || sha.id != area) {
        CcClose();
        cc.arg = -1;
        return;
    }
    if (in->complete) { // Ctrl+Bosluk
        cc.forced = true;
        CcUpdate(sha.text, sha.caret, cdv.files[cdv.file].magc, true);
        in->complete = false;
    }
    if (!cc.open) {
        if (in->escape && cc.arg >= 0) cc.arg = -1, in->escape = false; // once imza kapanir
        return;
    }
    if (ShHover(cc.box)) {
        const f32 row = cc.box.h / (f32)(cc.count < CC_ROWS ? cc.count : CC_ROWS);
        if (in->wheel) cc.top -= (int)in->wheel, in->wheel = 0;
        if (in->pressed) {
            const int at = cc.top + (int)((in->my - cc.box.y) / row);
            in->pressed = false;
            CcAccept(at);
            return;
        }
    } else if (in->pressed) {
        CcClose();
        return;
    }
    if (in->escape) {
        CcClose();
        in->escape = false;
        return;
    }
    if (in->up || in->down_key) {
        cc.sel += in->up ? -1 : 1;
        cc.sel = cc.sel < 0 ? cc.count - 1 : cc.sel >= cc.count ? 0 : cc.sel;
        if (cc.sel < cc.top) cc.top = cc.sel;
        if (cc.sel >= cc.top + CC_ROWS) cc.top = cc.sel - CC_ROWS + 1;
        in->up = in->down_key = false;
    }
    if (cc.top > cc.count - CC_ROWS) cc.top = cc.count - CC_ROWS;
    if (cc.top < 0) cc.top = 0;
    if ((in->enter && !in->ctrl) || in->tab) { // tam yazilmis sozcukte Enter yeni satirdir
        const char* name = cc.sel < cc.count ? cc.item[cc.sel].name : "";
        const bool whole = (int)strlen(name) == sha.caret - cc.start && !strncmp(name, sha.text + cc.start, strlen(name));
        if (in->enter && whole) {
            CcClose();
            return;
        }
        in->enter = in->tab = false;
        CcAccept(cc.sel);
    }
}
static f32 CcSignature(f32 x, f32 y, f32 w, const char* s) { // tek satir; simdiki parametre belirgin
    int a = 0, b = 0;
    if (!CcParameter(s, cc.arg, &a, &b)) a = b = 0;
    const int cut[4] = {0, a, b, (int)strlen(s)};
    f32 at = x;
    for (int k = 0; k < 3; ++k) {
        char part[200];
        snprintf(part, sizeof(part), "%.*s", cut[k + 1] - cut[k], s + cut[k]);
        if (!part[0]) continue;
        const int font = k == 1 ? SH_FONT_BOLD : SH_FONT_BODY;
        const f32 pw = ShTextWidth(font, part, 13);
        if (at + pw > x + w) return at - x;
        ShTextAt(font, at, y, 13, k == 1 ? shu.theme.accent : shu.theme.text, part);
        at += pw;
    }
    return at - x;
}
// Metin alanindan sonra: degisen metinle yenilenir, imlecin altina (yer yoksa ustune) cizilir.
static void CcDraw(uint64_t area, ShRect r, bool edited) {
    static int last = -1;
    const ShTheme* t = &shu.theme;
    if (shu.focus != area || sha.id != area) {
        last = -1;
        return;
    }
    if (edited || last != sha.caret) {
        if (!edited) CcClose(); // imlec gezdi: yalniz imza
        CcUpdate(sha.text, sha.caret, cdv.files[cdv.file].magc, edited);
        cc.forced = false;
    }
    last = sha.caret;
    const f32 lh = sh_code.caret_h, cx = sh_code.caret_x, cy = sh_code.caret_y;
    if (cy < r.y || cy + lh > r.y + r.h) return;
    const char* s = cc.api >= 0 ? ed_api[cc.api].signature : cc.own;
    if (cc.arg >= 0 && s[0]) { // imza: satirin ustunde (ilk satirda altinda)
        const char* note = cc.api >= 0 ? ed_api[cc.api].summary : "";
        f32 w = fmaxf(ShTextWidth(SH_FONT_BODY, s, 13) + ShDp(8), ShTextWidth(SH_FONT_BODY, note, 11)) + ShDp(16);
        if (w > r.w - ShDp(12)) w = r.w - ShDp(12);
        const f32 h = note[0] ? ShDp(42) : ShDp(24);
        ShRect box = {cx, cy - h - ShDp(4), w, h};
        if (box.y < r.y) box.y = cc.open ? cy + lh + ShDp(4) + (f32)(cc.count < CC_ROWS ? cc.count : CC_ROWS) * ShDp(22) + ShDp(50) : cy + lh + ShDp(4);
        if (box.x + w > r.x + r.w - ShDp(6)) box.x = r.x + r.w - ShDp(6) - w;
        if (box.y + h <= r.y + r.h) {
            ShFillRound(box, 4, t->border);
            ShFillRound(ShInset(box, 1), 3, t->panel);
            CcSignature(box.x + ShDp(8), box.y + ShDp(4), w - ShDp(16), s);
            if (note[0]) ShPvLine((ShRect){box.x + ShDp(8), box.y + ShDp(23), w - ShDp(16), ShDp(16)}, 11, t->dim, note);
        }
    }
    if (!cc.open) return;
    const int rows = cc.count < CC_ROWS ? cc.count : CC_ROWS;
    const f32 rh = ShDp(22), w = fminf(ShDp(360), r.w - ShDp(12)), about = ShDp(40);
    cc.box = (ShRect){cx - ShDp(24), cy + lh + ShDp(2), w, rh * (f32)rows};
    if (cc.box.y + cc.box.h + about > r.y + r.h) cc.box.y = cy - cc.box.h - about - ShDp(cc.arg >= 0 && s[0] ? 50.0f : 4.0f);
    if (cc.box.y < r.y) cc.box.y = r.y;
    if (cc.box.x + w > r.x + r.w - ShDp(6)) cc.box.x = r.x + r.w - ShDp(6) - w;
    if (cc.box.x < r.x) cc.box.x = r.x;
    ShFieldSeen(ShId("cc.list", 0), cc.box);
    ShFillRound((ShRect){cc.box.x - 1, cc.box.y - 1, w + 2, cc.box.h + about + 2}, 4, t->border);
    ShFillRound((ShRect){cc.box.x, cc.box.y, w, cc.box.h + about}, 3, t->panel);
    for (int i = 0; i < rows; ++i) {
        const CcItem* e = &cc.item[cc.top + i];
        static const u32 color[CC_KINDS] = {SH_CODE_CALL, SH_CODE_CONST, SH_CODE_FLOW, SH_CODE_CALL, SH_CODE_NAME, SH_CODE_STRING, SH_CODE_STRING, SH_CODE_NAME};
        ShRect row = {cc.box.x, cc.box.y + rh * (f32)i, w, rh};
        if (cc.top + i == cc.sel) ShFill(row, t->accent_soft);
        else if (ShHover(row)) ShFill(row, t->hover);
        const f32 kw = ShTextWidth(SH_FONT_BODY, cc_kind_labels[e->kind], 11);
        ShTextAt(SH_FONT_BODY, row.x + w - kw - ShDp(8), row.y + ShDp(4), 11, t->dim, cc_kind_labels[e->kind]);
        ShTextFit(SH_FONT_BODY, (ShRect){row.x + ShDp(8), row.y + ShDp(1), w - kw - ShDp(24), rh - ShDp(2)}, 13, color[e->kind], e->name, SH_ALIGN_LEFT);
    }
    if (cc.count > rows) { // kaydirma yeri
        const f32 k = cc.box.h * (f32)rows / (f32)cc.count;
        ShFill((ShRect){cc.box.x + w - ShDp(3), cc.box.y + cc.box.h * (f32)cc.top / (f32)cc.count, ShDp(3), k}, t->border);
    }
    const CcItem* e = &cc.item[cc.sel];
    ShFill((ShRect){cc.box.x, cc.box.y + cc.box.h, w, 1}, t->border);
    ShRect line = {cc.box.x + ShDp(8), cc.box.y + cc.box.h + ShDp(4), w - ShDp(16), ShDp(16)};
    ShPvLine(line, 11, t->text, e->kind == CC_FUNCTION ? ed_api[e->api].signature : e->name);
    line.y += ShDp(16);
    ShPvLine(line, 11, t->dim, e->kind == CC_FUNCTION ? ed_api[e->api].summary : "Enter ya da Tab yazar, Esc kapatır");
}
