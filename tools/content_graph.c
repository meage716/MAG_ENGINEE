// Icerik grafigi (Asama 18.1): odalar, kapilar (hedef, kilit, kullanim olayi), esya kaynaklari ve olay kodu tek yapida.
// project_check ve editor ayni grafigi kullanir (project_validation.c icinden). Oyun calistirilmaz; veri ve kod okunur.
//
// Kilit: kapidaki "lock @item.x" ya da kapinin use olayinin kodunda sorulan esya (ItemCount/SpendItem/UseItem; biri
// yeter). Olayda Go(...) yoksa kapi o olayla hic gecilmez sayilir. Esya kaynagi: odadaki bagli olaylar (on/area/mini/
// kapi use), oda girisi (ROOM_AD) ve Start icinde AddItem / Pickup. Baslangic odasi: Start icindeki Room(ROOM_AD).
// Analiz: baslangictan ulasilabilirlik (esyalar toplandikca kilitler acilir). Bulgular:
//   hata  - anahtar yalniz kendi kilidinin arkasinda (takilma) ya da hicbir yerde verilmiyor
//   uyari - oda ulasilamiyor, kapi olayinda Go yok (kapi gecilmez)
#define MAG_GRAPH_EVENTS 256
typedef struct {
    char name[64], file[256];
    wchar_t path[512];
    int line;
    bool script;
    char* body;
} MagGraphEvent;
typedef struct {
    int room, target, line, lock, needs[8], need_count;
    bool blocked;
    char use[64];
} MagGraphDoor;
typedef struct {
    int room, item, line;
    char file[256], via[96];
    wchar_t path[512];
} MagGraphSource; // room -1: oyun basinda
typedef struct {
    bool error;
    char text[240], file[256];
    wchar_t path[512];
    int line;
    int room;
} MagGraphFinding;
typedef struct {
    MagGraphEvent events[MAG_GRAPH_EVENTS];
    int event_count;
    MagGraphDoor doors[256];
    int door_count;
    MagGraphSource sources[256];
    int source_count;
    MagGraphFinding findings[64];
    int finding_count, errors, warnings;
    int start, room_count, item_count, room_asset[MAG_CONTENT_LIMIT], item_asset[MAG_CONTENT_LIMIT];
    bool reached[MAG_CONTENT_LIMIT], have[MAG_CONTENT_LIMIT], script_entry;
} MagContentGraph;
static void MagGraphFree(MagContentGraph* g) {
    for (int i = 0; i < g->event_count; ++i) free(g->events[i].body);
    g->event_count = 0;
}
// Veri klasoru ve oyunun C kaynaklari (data/../src/game).
static bool MagGraphDataPath(const char* file, wchar_t* out, size_t cap) {
#if defined(MAG_EDITOR)
    if (mag_editor_root[0]) return MagEditorAssetPath(file, out, cap);
#endif
    wchar_t exe[1024];
    DWORD n = GetModuleFileNameW(NULL, exe, 1024);
    if (!n || n >= 1024) return false;
    wchar_t* slash = wcsrchr(exe, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    return swprintf_s(out, cap, L"%lsdata\\%hs", exe, file) > 0;
}
// project.mag'de yazmayan ama bir betigin include ile aldigi dosyalar (data/'ya gore; ic ice, her biri bir kez).
// Denetim, editorun kod listesi, kullanim ve ad degistirme bunlari da oyunun kodu sayar.
static int MagScriptExtras(const MagProject* p, char (*out)[260], int cap) {
    int n = 0, at = 0, registered = 0;
    char* text = malloc(262144);
    if (!text) return 0;
    while (registered < p->count || at < n) {
        const char* file = registered < p->count ? p->entries[registered].file : out[at++];
        if (registered < p->count && p->entries[registered++].type != MAG_CONTENT_SCRIPT) continue;
        wchar_t path[1024];
        FILE* f = NULL;
        if (!MagGraphDataPath(file, path, 1024) || _wfopen_s(&f, path, L"rb") || !f) continue;
        text[fread(text, 1, 262143, f)] = 0;
        fclose(f);
        for (const char* s = text; s && *s; s = strchr(s, '\n'), s = s ? s + 1 : s) {
            while (*s == ' ' || *s == '\t') ++s;
            if (strncmp(s, "include", 7)) continue;
            const char *line = strchr(s, '\n'), *q = strchr(s, '"'), *r = q ? strchr(q + 1, '"') : NULL;
            if (!r || (line && r > line) || r - q - 1 < 1 || r - q - 1 > 250) continue;
            char name[260];
            sprintf_s(name, sizeof(name), "%.*s", (int)(r - q - 1), q + 1);
            bool known = name[0] == '@'; // @script.x zaten listede
            for (int i = 0; i < p->count && !known; ++i)
                known = p->entries[i].type == MAG_CONTENT_SCRIPT && !_stricmp(p->entries[i].file, name);
            for (int i = 0; i < n && !known; ++i) known = !_stricmp(out[i], name);
            if (!known && n < cap) strcpy_s(out[n++], 260, name);
        }
    }
    free(text);
    return n;
}
static void MagGraphFinding_(MagContentGraph* g, bool error, int room, const char* file, const wchar_t* path, int line,
                             const char* text) {
    if (g->finding_count == 64) return;
    MagGraphFinding* f = &g->findings[g->finding_count++];
    *f = (MagGraphFinding){0};
    f->error = error;
    f->room = room;
    f->line = line;
    strcpy_s(f->text, sizeof(f->text), text);
    if (file) strcpy_s(f->file, sizeof(f->file), file);
    if (path) wcscpy_s(f->path, 512, path);
    if (error)
        ++g->errors;
    else
        ++g->warnings;
}
static int MagGraphRoomOf(const MagContentGraph* g, const char* reference) {
    int asset = reference[0] == '@' ? MagFindContent(reference + 1) : -1;
    for (int r = 0; r < g->room_count; ++r)
        if (g->room_asset[r] == asset) return r;
    return -1;
}
static int MagGraphItemOf(const MagContentGraph* g, const char* reference) {
    int asset = reference[0] == '@' ? MagFindContent(reference + 1) : -1;
    for (int k = 0; k < g->item_count; ++k)
        if (g->item_asset[k] == asset) return k;
    return -1;
}
static const char* MagGraphRoomId(const MagContentGraph* g, int room) {
    return room >= 0 ? mag_project.entries[g->room_asset[room]].id : "(start)";
}
static const char* MagGraphItemId(const MagContentGraph* g, int item) {
    return mag_project.entries[g->item_asset[item]].id;
}
// Tanim satirindan sonraki ilk { ... } govdesi (metin ve // yorumlari atlanir).
static char* MagGraphBody(const char* from) {
    const char* open = strchr(from, '{');
    if (!open) return NULL;
    int depth = 0;
    const char* p = open;
    for (; *p; ++p) {
        if (*p == '"') {
            for (++p; *p && *p != '"'; ++p)
                if (*p == '\\' && p[1]) ++p;
            if (!*p) break;
            continue;
        }
        if (*p == '/' && p[1] == '/') {
            while (*p && *p != '\n') ++p;
            if (!*p) break;
            continue;
        }
        if (*p == '{')
            ++depth;
        else if (*p == '}' && --depth == 0) {
            ++p;
            break;
        }
    }
    size_t n = (size_t)(p - open);
    char* body = malloc(n + 1);
    if (body) {
        memcpy(body, open, n);
        body[n] = 0;
    }
    return body;
}
// Kaynak metindeki olay/oda/Start tanimlari: C'de EVENT(Ad), ROOM(AD), void Start(void); betikte event Ad(), room AD, void Start().
static void MagGraphScan(MagContentGraph* g, const char* text, const char* file, const wchar_t* path, bool script) {
    int line = 1;
    for (const char* p = text; *p;) {
        const char* q = p;
        while (*q == ' ' || *q == '\t') ++q;
        char name[72] = "";
        const char* start = NULL;
        const char* prefix = "";
        if (!script && !strncmp(q, "EVENT(", 6))
            start = q + 6;
        else if (!script && !strncmp(q, "ROOM(", 5)) {
            start = q + 5;
            prefix = "ROOM_";
        } else if (script && !strncmp(q, "event ", 6))
            start = q + 6;
        else if (script && !strncmp(q, "room ", 5)) {
            start = q + 5;
            prefix = "ROOM_";
        } else if (!strncmp(q, "void Start(", 11)) {
            strcpy_s(name, sizeof(name), "Start");
        }
        if (start) {
            while (*start == ' ') ++start;
            size_t n = 0;
            char id[64];
            while (n < 63 && ((start[n] >= 'A' && start[n] <= 'Z') || (start[n] >= 'a' && start[n] <= 'z') ||
                              (start[n] >= '0' && start[n] <= '9') || start[n] == '_')) {
                id[n] = start[n];
                ++n;
            }
            id[n] = 0;
            if (n) sprintf_s(name, sizeof(name), "%s%s", prefix, id);
        }
        if (name[0] && g->event_count < MAG_GRAPH_EVENTS) {
            MagGraphEvent* e = &g->events[g->event_count];
            e->body = MagGraphBody(q);
            if (e->body) {
                strcpy_s(e->name, 64, name);
                strcpy_s(e->file, 256, file);
                if (path)
                    wcscpy_s(e->path, 512, path);
                else
                    e->path[0] = 0;
                e->line = line;
                e->script = script;
                ++g->event_count;
            }
        }
        const char* end = strchr(p, '\n');
        if (!end) break;
        p = end + 1;
        ++line;
    }
}
// Ad ile olay: oyunun girisi betikse betikteki tanim, degilse C tanimi onceliklidir.
static const MagGraphEvent* MagGraphEventOf(const MagContentGraph* g, const char* name) {
    const MagGraphEvent* other = NULL;
    for (int i = 0; i < g->event_count; ++i)
        if (!strcmp(g->events[i].name, name)) {
            if (g->events[i].script == g->script_entry) return &g->events[i];
            other = &g->events[i];
        }
    return other;
}
static bool MagGraphWord(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}
// Govdede call( cagrilarinin argument'indaki esya sabitleri (argument: 0 ilk, 1 ikinci).
static int MagGraphItemsIn(const MagContentGraph* g, const char* body, const char* call, int argument, int* out, int cap,
                           int count) {
    size_t n = strlen(call);
    for (const char* p = strstr(body, call); p; p = strstr(p + n, call)) {
        if (p > body && MagGraphWord(p[-1])) continue;
        const char* a = p + n;
        for (int k = 0; k < argument && a; ++k) {
            a = strchr(a, ',');
            if (a) ++a;
        }
        if (!a) continue;
        while (*a == ' ') ++a;
        char word[72];
        size_t w = 0;
        while (w < 71 && MagGraphWord(a[w])) {
            word[w] = a[w];
            ++w;
        }
        word[w] = 0;
        for (int k = 0; k < g->item_count; ++k) {
            char constant[72];
            MagConstantName(mag_project.entries[g->item_asset[k]].id, constant, sizeof(constant));
            if (!strcmp(word, constant)) {
                bool seen = false;
                for (int i = 0; i < count; ++i) seen = seen || out[i] == k;
                if (!seen && count < cap) out[count++] = k;
            }
        }
    }
    return count;
}
static int MagGraphGives(const MagContentGraph* g, const char* body, int* out, int cap) {
    int n = MagGraphItemsIn(g, body, "AddItem(", 0, out, cap, 0);
    return MagGraphItemsIn(g, body, "Pickup(", 1, out, cap, n);
}
static void MagGraphAddSourcesAt(MagContentGraph* g, int room, const char* event, const char* via, const char* file,
                                 const wchar_t* path, int line, int depth);
// Olayin actigi UI ekranlari (Screen("@ui.x")): ekrandaki "event:Ad" eylemleri de ayni odada kaynaktir (25.7d, masa yakin plani).
static void MagGraphScreenSources(MagContentGraph* g, int room, const char* body, const char* via, const char* file,
                                  const wchar_t* path, int line, int depth) {
    for (const char* p = strstr(body, "Screen(\"@"); p; p = strstr(p + 9, "Screen(\"@")) {
        char id[96];
        size_t n = 0;
        const char* a = p + 9;
        while (n < 95 && a[n] && a[n] != '"') {
            id[n] = a[n];
            ++n;
        }
        id[n] = 0;
        int asset = MagFindContent(id);
        if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_UI) continue;
        static char text[32768];
        static MagScreenDef screen; // bilesenlerin dugmeleri de icinde
        if (!MagReadDataText(mag_project.entries[asset].file, text, sizeof(text))) continue;
        memset(&screen, 0, sizeof(screen));
        strcpy_s(screen.id, sizeof(screen.id), id);
        (void)MagScreenParse(text, &screen);
        char names[48][64];
        int count = 0; // yerel: ic ice cagri static tanimi yeniden kullanir
        for (int q = 0; q < screen.count && count < 48; ++q)
            if (!strncmp(screen.item[q].action, "event:", 6) && screen.item[q].action[6])
                strncpy_s(names[count++], 64, screen.item[q].action + 6, _TRUNCATE);
        for (int i = 0; i < count; ++i) {
            char v[96];
            sprintf_s(v, sizeof(v), "%.50s @%.40s", via, id);
            MagGraphAddSourcesAt(g, room, names[i], v, file, path, line, depth + 1);
        }
    }
}
static void MagGraphDialogueSources(MagContentGraph* g, int room, const char* dialogue, const char* via, const char* file,
                                    const wchar_t* path, int line);
static void MagGraphPassage(MagContentGraph* g, int room, int target, int line);
// Ara sahne (Eksikler 8): verdigi esyalar, calistirdigi olaylar ve konusmalar o odada kaynaktir; "room" isareti ve sonu oda
// degistirir (kilitsiz gecis gibi sayilir).
static void MagGraphCinemaSources(MagContentGraph* g, int room, const char* cinema, const char* via, const char* file,
                                  const wchar_t* path, int line, int depth) {
    const int asset = cinema[0] == '@' ? MagFindContent(cinema + 1) : -1;
    if (depth > 4 || asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_CINEMA) return;
    char* text = malloc(262144); // ic ice sahne: static metin yeniden kullanilamaz
    if (!text) return;
    char v[96];
    sprintf_s(v, sizeof(v), "%.50s @%.40s", via, mag_project.entries[asset].id);
    if (MagReadDataText(mag_project.entries[asset].file, text, 262144))
        for (const char* p = text; p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
            char word[16] = "", kind[16] = "", ref[80] = "";
            int t = 0;
            const bool cue = sscanf_s(p, "cue %d %15s %79s", &t, kind, (unsigned)sizeof(kind), ref, (unsigned)sizeof(ref)) == 3;
            if (!cue && (sscanf_s(p, "%15s %15s %79s", word, (unsigned)sizeof(word), kind, (unsigned)sizeof(kind), ref,
                                  (unsigned)sizeof(ref)) != 3 ||
                         strcmp(word, "end")))
                continue;
            if (!strcmp(kind, "event"))
                MagGraphAddSourcesAt(g, room, ref, v, file, path, line, depth + 1);
            else if (!strcmp(kind, "talk"))
                MagGraphDialogueSources(g, room, ref, v, file, path, line);
            else if (!strcmp(kind, "cinema"))
                MagGraphCinemaSources(g, room, ref, via, file, path, line, depth + 1);
            else if (cue && !strcmp(kind, "give") && MagGraphItemOf(g, ref) >= 0 && g->source_count < 256) {
                MagGraphSource* s = &g->sources[g->source_count++];
                *s = (MagGraphSource){0};
                s->room = room;
                s->item = MagGraphItemOf(g, ref);
                s->line = line;
                strcpy_s(s->file, 256, file);
                strcpy_s(s->via, sizeof(s->via), v);
                if (path) wcscpy_s(s->path, 512, path);
            } else if (!strcmp(kind, "room"))
                MagGraphPassage(g, room >= 0 ? room : g->start, MagGraphRoomOf(g, ref), line);
        }
    free(text);
}
// Kapisiz gecis: ara sahne, aynadan oteki yuz (Eksikler 16).
static void MagGraphPassage(MagContentGraph* g, int room, int target, int line) {
    if (room < 0 || target < 0 || g->door_count >= 256) return;
    for (int i = 0; i < g->door_count; ++i)
        if (g->doors[i].room == room && g->doors[i].target == target && g->doors[i].lock < 0 && !g->doors[i].use[0]) return;
    MagGraphDoor* d = &g->doors[g->door_count++];
    *d = (MagGraphDoor){0};
    d->room = room, d->target = target, d->line = line, d->lock = -1;
}
static int MagGraphRoomIndex(const MagContentGraph* g, int asset) {
    for (int r = 0; r < g->room_count && asset >= 0; ++r)
        if (g->room_asset[r] == asset) return r;
    return -1;
}
static void MagGraphAddSourcesAt(MagContentGraph* g, int room, const char* event, const char* via, const char* file,
                                 const wchar_t* path, int line, int depth) {
    const MagGraphEvent* e = MagGraphEventOf(g, event);
    if (!e || depth > 2) return;
    if (room >= 0 && strstr(e->body, "OtherSide(")) { // iki yonlu: oteki yuz ayni kurali miras alir
        const int twin = MagGraphRoomIndex(g, MagRoomTwin(g->room_asset[room]));
        MagGraphPassage(g, room, twin, line), MagGraphPassage(g, twin, room, line);
    }
    int items[16], n = MagGraphGives(g, e->body, items, 16);
    for (int i = 0; i < n && g->source_count < 256; ++i) {
        MagGraphSource* s = &g->sources[g->source_count++];
        *s = (MagGraphSource){0};
        s->room = room;
        s->item = items[i];
        s->line = line;
        strcpy_s(s->file, 256, file);
        sprintf_s(s->via, sizeof(s->via), "%.60s -> %.30s", via, event);
        if (path) wcscpy_s(s->path, 512, path);
    }
    MagGraphScreenSources(g, room, e->body, via, file, path, line, depth);
    for (const char* p = strstr(e->body, "Cinema(\"@"); p; p = strstr(p + 9, "Cinema(\"@")) {
        char ref[96];
        sprintf_s(ref, sizeof(ref), "%.*s", (int)(strcspn(p + 8, "\"") < 90 ? strcspn(p + 8, "\"") : 90), p + 8);
        MagGraphCinemaSources(g, room, ref, via, file, path, line, depth + 1);
    }
}
static void MagGraphAddSources(MagContentGraph* g, int room, const char* event, const char* via, const char* file,
                               const wchar_t* path, int line) {
    MagGraphAddSourcesAt(g, room, event, via, file, path, line, 0);
}
// Konusma (25.8+ oyun denemesi): odadaki talk/bark kaydinin diyalogu secenek ya da dugum etkisiyle esya verir (effect|..|give|@item.x, do|..|give|@item.x).
static void MagGraphDialogueSources(MagContentGraph* g, int room, const char* dialogue, const char* via, const char* file,
                                    const wchar_t* path, int line) {
    int asset = dialogue[0] == '@' ? MagFindContent(dialogue + 1) : -1;
    if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_DIALOGUE) return;
    static char text[65536];
    if (!MagReadDataText(mag_project.entries[asset].file, text, sizeof(text))) return;
    for (const char* p = strstr(text, "|give|@"); p && g->source_count < 256; p = strstr(p + 7, "|give|@")) {
        char ref[80];
        size_t n = 0;
        const char* a = p + 6;
        while (n < 79 && a[n] && a[n] != '|' && a[n] != '\r' && a[n] != '\n') {
            ref[n] = a[n];
            ++n;
        }
        ref[n] = 0;
        int item = MagGraphItemOf(g, ref);
        if (item < 0) continue;
        MagGraphSource* s = &g->sources[g->source_count++];
        *s = (MagGraphSource){0};
        s->room = room;
        s->item = item;
        s->line = line;
        strcpy_s(s->file, 256, file);
        sprintf_s(s->via, sizeof(s->via), "%.60s -> %.30s", via, mag_project.entries[asset].id);
        if (path) wcscpy_s(s->path, 512, path);
    }
}
// Oteki yuzun acilmis satiri kendi dosyasinda kacinci satir (yoksa mirror_of satiri).
static int MagGraphOwnLine(const char* own, const char* row) {
    int line = 1, base = 1;
    const size_t n = strcspn(row, "\r\n");
    for (const char* p = own; p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL, ++line) {
        if (n && strcspn(p, "\r\n") == n && !strncmp(p, row, n)) return line;
        if (!strncmp(p, "mirror_of", 9)) base = line;
    }
    return base;
}
static void MagGraphUndefined(MagContentGraph* g, const char* what, const char* name, const char* event, const char* file,
                              int line) {
    if (!event[0] || MagGraphEventOf(g, event)) return;
    char message[220];
    sprintf_s(message, sizeof(message), "%s %.40s: event %.60s is not defined", what, name, event);
    wchar_t path[1024];
    const bool full = MagGraphDataPath(file, path, 1024);
    MagGraphFinding_(g, false, -1, file, full ? path : NULL, line, message);
}
// Sablonun saldiri ve evre olaylari (Eksikler 16): yaratigin odasinda kaynak; room -1: yalniz tanimsiz olay denetimi.
static void MagGraphMoves(MagContentGraph* g, int room, const char* reference, const char* via, const char* file,
                          const wchar_t* path, int line) {
    static MagMoveSet set;
    const int ordinal = MagContentOrdinal(reference, MAG_CONTENT_TEMPLATE),
              asset = reference[0] == '@' ? MagFindContent(reference + 1) : -1;
    if (ordinal < 0 || asset < 0 || !MagTemplateMoves(ordinal, &set)) return;
    const MagMoveSet own = set; // olaylar ic ice yeniden okumasin
    for (int k = 0; k < own.count + own.cut_count + 1; ++k) {
        const bool phase = k >= own.count;
        const char* event = phase ? own.phase[k - own.count].event : own.move[k].event;
        if (!event[0]) continue;
        if (room >= 0) {
            MagGraphAddSources(g, room, event, via, file, path, line);
            continue;
        }
        char name[40];
        if (phase)
            sprintf_s(name, sizeof(name), "%d", k - own.count + 1);
        else
            strcpy_s(name, sizeof(name), own.move[k].name);
        int at = 1;
        static char body[MAG_TEMPLATE_BYTES];
        if (MagReadDataText(mag_project.entries[asset].file, body, sizeof(body))) {
            const char* hit = strstr(body, event);
            if (!hit) continue; // temel sablondan: orada soylenir
            for (const char* p = body; p < hit; ++p) at += *p == '\n';
        }
        MagGraphUndefined(g, phase ? "phase" : "move", name, event, mag_project.entries[asset].file, at);
    }
}
// Grafigi kurar ve analiz eder. Donus: hata sayisi (bulgular g->findings).
static int MagBuildContentGraph(MagContentGraph* g) {
    memset(g, 0, sizeof(*g));
    g->start = -1;
    for (int i = 0; i < mag_project.count; ++i) {
        if (mag_project.entries[i].type == MAG_CONTENT_ROOM && g->room_count < MAG_CONTENT_LIMIT)
            g->room_asset[g->room_count++] = i;
        if (mag_project.entries[i].type == MAG_CONTENT_ITEM && g->item_count < MAG_CONTENT_LIMIT)
            g->item_asset[g->item_count++] = i;
    }
    g->script_entry = MagFindContent("script.main") >= 0;
    char* text = malloc(262144);
    if (!text) return 0;
    // Kod: betikler (.magc) ve oyunun C kaynaklari.
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_SCRIPT && MagReadDataText(mag_project.entries[i].file, text, 262144)) {
            wchar_t path[1024];
            bool full = MagGraphDataPath(mag_project.entries[i].file, path, 1024);
            MagGraphScan(g, text, mag_project.entries[i].file, full ? path : NULL, true);
        }
    {
        static char extras[32][260];
        int extra = MagScriptExtras(&mag_project, extras, 32);
        for (int i = 0; i < extra; ++i)
            if (MagReadDataText(extras[i], text, 262144)) {
                wchar_t path[1024];
                bool full = MagGraphDataPath(extras[i], path, 1024);
                MagGraphScan(g, text, extras[i], full ? path : NULL, true);
            }
    }
    {
        wchar_t root[1024], dir[1100], pattern[1200];
        if (MagGraphDataPath("x", root, 1024)) {
            wchar_t* slash = wcsrchr(root, L'\\');
            if (slash) *slash = 0;
            swprintf_s(dir, 1100, L"%ls\\..\\src\\game", root);
            swprintf_s(pattern, 1200, L"%ls\\*.c", dir);
            WIN32_FIND_DATAW f;
            HANDLE h = FindFirstFileW(pattern, &f);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    wchar_t path[1300], full[1300];
                    char label[300];
                    swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
                    if (!GetFullPathNameW(path, 1300, full, NULL)) continue;
                    sprintf_s(label, sizeof(label), "src/game/%ls", f.cFileName);
                    FILE* file = NULL;
                    if (!_wfopen_s(&file, full, L"rb") && file) {
                        size_t n = fread(text, 1, 262143, file);
                        text[n] = 0;
                        fclose(file);
                        MagGraphScan(g, text, label, full, false);
                    }
                } while (FindNextFileW(h, &f));
                FindClose(h);
            }
        }
    }
    // Baslangic: Start'taki Room(ROOM_AD) ve oyun basinda verilen esyalar.
    const MagGraphEvent* start = MagGraphEventOf(g, "Start");
    if (start) {
        const char* r = strstr(start->body, "Room(ROOM_");
        if (r) {
            char word[72];
            size_t w = 0;
            r += 5;
            while (w < 71 && MagGraphWord(r[w])) {
                word[w] = r[w];
                ++w;
            }
            word[w] = 0;
            for (int k = 0; k < g->room_count; ++k) {
                char constant[72];
                MagConstantName(mag_project.entries[g->room_asset[k]].id, constant, sizeof(constant));
                if (!strcmp(constant, word)) g->start = k;
            }
        }
        MagGraphAddSources(g, -1, "Start", "oyun basi", start->file, start->path, start->line);
    }
    if (g->start < 0 && g->room_count) g->start = 0;
    // Odalar: kapilar, bagli olaylar ve oda girisi.
    for (int r = 0; r < g->room_count; ++r) {
        const MagContent* room = &mag_project.entries[g->room_asset[r]];
        wchar_t path[1024];
        bool full = MagGraphDataPath(room->file, path, 1024);
        // Oda girisi olayi: ROOM(OFFICE) / room OFFICE -> sabit adi (room.office -> ROOM_OFFICE).
        char enter[72];
        MagConstantName(room->id, enter, sizeof(enter));
        {
            const MagGraphEvent* e = MagGraphEventOf(g, enter);
            if (e) MagGraphAddSources(g, r, enter, "oda girisi", e->file, e->path, e->line);
        }
        if (!MagReadRoomText(room->file, text, 262144)) continue;
        static char own[262144]; // oteki yuz: bulgu dosyadaki satiri gosterir (miras alinan satirda mirror_of)
        char base[128];
        const bool twin = MagReadDataText(room->file, own, sizeof(own)) && MagRoomMirrorOf(own, base, sizeof(base), NULL);
        int line = 1, row_index = 0;
        for (char* p = text; *p;) {
            char* end = strchr(p, '\n');
            if (end) *end = 0;
            line = twin ? MagGraphOwnLine(own, p) : ++row_index;
            char row[512], *w[12];
            int n = 0;
            char* context = NULL;
            strcpy_s(row, sizeof(row), p);
            char* hash = strchr(row, '#');
            if (hash) *hash = 0;
            for (char* t = strtok_s(row, " \t\r", &context); t && n < 12; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
            if (n >= 4 && !strcmp(w[0], "door") && g->door_count < 256) {
                MagGraphDoor* d = &g->doors[g->door_count++];
                *d = (MagGraphDoor){0};
                d->room = r;
                d->target = MagGraphRoomOf(g, w[3]);
                d->line = line;
                d->lock = -1;
                for (int k = 4; k + 1 < n; k += 2) {
                    if (!strcmp(w[k], "lock"))
                        d->lock = MagGraphItemOf(g, w[k + 1]);
                    else if (!strcmp(w[k], "use"))
                        strcpy_s(d->use, 64, w[k + 1]);
                }
                if (d->use[0]) {
                    const MagGraphEvent* e = MagGraphEventOf(g, d->use);
                    if (e) {
                        d->need_count = MagGraphItemsIn(g, e->body, "ItemCount(", 0, d->needs, 8, 0);
                        d->need_count = MagGraphItemsIn(g, e->body, "SpendItem(", 0, d->needs, 8, d->need_count);
                        d->need_count = MagGraphItemsIn(g, e->body, "UseItem(", 0, d->needs, 8, d->need_count);
                        d->blocked = !strstr(e->body, "Go(");
                    }
                    char via[96];
                    sprintf_s(via, sizeof(via), "door %s %s", w[1], w[2]);
                    MagGraphAddSources(g, r, d->use, via, room->file, full ? path : NULL, line);
                }
            } else if (n >= 3 && (!strcmp(w[0], "talk") || !strcmp(w[0], "bark"))) {
                char via[96];
                sprintf_s(via, sizeof(via), "%s %s", w[0], w[1]);
                MagGraphDialogueSources(g, r, w[2], via, room->file, full ? path : NULL, line);
            } else if (n >= 2 && !strcmp(w[0], "cinema")) {
                MagGraphCinemaSources(g, r, w[1], "oda girisi", room->file, full ? path : NULL, line, 0);
            } else if (n >= 5 && !strcmp(w[0], "spawn")) { // saldiri ve evre olaylari (Eksikler 16)
                char via[96];
                sprintf_s(via, sizeof(via), "spawn %s", w[1]);
                MagGraphMoves(g, r, w[4], via, room->file, full ? path : NULL, line);
            } else if (n >= 4 && !strcmp(w[0], "arena")) {
                for (int k = 2; k + 1 < n; k += 2)
                    if (!strcmp(w[k], "done")) {
                        char via[96];
                        sprintf_s(via, sizeof(via), "arena %s", w[1]);
                        MagGraphUndefined(g, "arena", w[1], w[k + 1], room->file, line);
                        MagGraphAddSources(g, r, w[k + 1], via, room->file, full ? path : NULL, line);
                    }
            } else if (n == 2 && !strcmp(w[0], "region") && MagRegionByName(w[1]) >= 0) {
                char via[96];
                const MagRegionDef* d = &mag_project.regions[MagRegionByName(w[1])];
                sprintf_s(via, sizeof(via), "region %s", w[1]);
                if (d->event[0]) MagGraphAddSources(g, r, d->event, via, "project.mag", NULL, d->line);
            } else if (n == 4 && !strcmp(w[0], "on")) {
                char via[96];
                sprintf_s(via, sizeof(via), "%s %s", w[1], w[2]);
                MagGraphAddSources(g, r, w[3], via, room->file, full ? path : NULL, line);
            } else if (n >= 8 && !strcmp(w[0], "area")) {
                for (int k = 6; k + 1 < n; k += 2)
                    if (strcmp(w[k], "floor")) {
                        char via[96];
                        sprintf_s(via, sizeof(via), "%s %s", w[1], w[k]);
                        MagGraphAddSources(g, r, w[k + 1], via, room->file, full ? path : NULL, line);
                    }
            }
            // mini oyun sonuclari (21.6b: done/fail/cancel); kilit analizinde her sonuc olayi esya verebilir. (Duzeltme 21.7: once
            // area dongusu bu dali yutuyordu, mini done kaynagi hic sayilmiyordu.)
            else if (n >= 5 && !strcmp(w[0], "mini")) {
                for (int k = 3; k + 1 < n; k += 2)
                    if (!strcmp(w[k], "done") || !strcmp(w[k], "fail") || !strcmp(w[k], "cancel")) {
                        char via[96];
                        sprintf_s(via, sizeof(via), "%s %s", w[1], w[k]);
                        MagGraphAddSources(g, r, w[k + 1], via, room->file, full ? path : NULL, line);
                    }
            }
            if (!end) break;
            p = end + 1;
        }
    }
    // Ara sahnenin olaylari: tanimsizsa sahne o anda bir sey yapmaz (Eksikler 8).
    for (int a = 0; a < mag_project.count; ++a) {
        const MagContent* c = &mag_project.entries[a];
        if (c->type != MAG_CONTENT_CINEMA || !MagReadDataText(c->file, text, 262144)) continue;
        int line = 1;
        for (const char* p = text; p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL, ++line) {
            char event[80] = "";
            int t = 0;
            if (sscanf_s(p, "cue %d event %79s", &t, event, (unsigned)sizeof(event)) != 2 &&
                sscanf_s(p, "end event %79s", event, (unsigned)sizeof(event)) != 1)
                continue;
            if (MagGraphEventOf(g, event)) continue;
            char message[200];
            sprintf_s(message, sizeof(message), "cinema: event %.60s is not defined", event);
            wchar_t path[1024];
            const bool full = MagGraphDataPath(c->file, path, 1024);
            MagGraphFinding_(g, false, -1, c->file, full ? path : NULL, line, message);
        }
    }
    for (int a = 0; a < mag_project.count; ++a) // saldiri ve evre olaylari; bolgelerin olaylari (Eksikler 16)
        if (mag_project.entries[a].type == MAG_CONTENT_TEMPLATE) {
            char ref[80];
            sprintf_s(ref, sizeof(ref), "@%s", mag_project.entries[a].id);
            MagGraphMoves(g, -1, ref, "", "", NULL, 0);
        }
    for (int i = 0; i < mag_project.region_count; ++i)
        MagGraphUndefined(g, "region", mag_project.regions[i].name, mag_project.regions[i].event, "project.mag",
                          mag_project.regions[i].line);
    // Yetenek ve oyuncu olaylari (Eksikler 6): her odada calisabilir; tanimsiz olay uyarisi.
    for (int i = 0; i < mag_project.ability_count + mag_project.player_event_count; ++i) {
        int p = i - mag_project.ability_count;
        const char* event = p < 0 ? mag_project.abilities[i].event : mag_project.player_events[p].name;
        if (!event[0] || MagGraphEventOf(g, event)) continue;
        char message[200];
        sprintf_s(message, sizeof(message), "%s %.40s: event %.60s is not defined", p < 0 ? "ability" : "on player",
                  p < 0 ? mag_project.abilities[i].name : mag_project.player_events[p].event, event);
        wchar_t manifest[1024];
        bool full = MagGraphDataPath("project.mag", manifest, 1024);
        MagGraphFinding_(g, false, -1, "project.mag", full ? manifest : NULL,
                         p < 0 ? mag_project.abilities[i].line : mag_project.player_events[p].line, message);
    }
    for (int i = 0; i < mag_project.ability_count; ++i)
        if (mag_project.abilities[i].event[0]) {
            char via[96];
            sprintf_s(via, sizeof(via), "ability %s", mag_project.abilities[i].name);
            MagGraphAddSources(g, -1, mag_project.abilities[i].event, via, "project.mag", NULL, mag_project.abilities[i].line);
        }
    for (int i = 0; i < mag_project.player_event_count; ++i)
        MagGraphAddSources(g, -1, mag_project.player_events[i].name, "on player", "project.mag", NULL,
                           mag_project.player_events[i].line);
    free(text);
    // Ulasilabilirlik: toplanan esyalarla acilan kapilar, sabit noktaya kadar.
    for (int i = 0; i < g->source_count; ++i)
        if (g->sources[i].room < 0) g->have[g->sources[i].item] = true;
    if (g->start >= 0) g->reached[g->start] = true;
    for (bool changed = true; changed;) {
        changed = false;
        for (int i = 0; i < g->source_count; ++i) {
            const MagGraphSource* s = &g->sources[i];
            if (s->room >= 0 && g->reached[s->room] && !g->have[s->item]) {
                g->have[s->item] = true;
                changed = true;
            }
        }
        for (int i = 0; i < g->door_count; ++i) {
            const MagGraphDoor* d = &g->doors[i];
            if (d->target < 0 || !g->reached[d->room] || g->reached[d->target] || d->blocked) continue;
            bool open = d->lock < 0 || g->have[d->lock];
            if (open && d->need_count) {
                open = false;
                for (int k = 0; k < d->need_count; ++k) open = open || g->have[d->needs[k]];
            }
            if (open) {
                g->reached[d->target] = true;
                changed = true;
            }
        }
    }
    // Bulgular: ulasilan odadan cikan ama acilamayan kapilar (hedef baska yoldan da ulasilmiyorsa).
    for (int i = 0; i < g->door_count; ++i) {
        const MagGraphDoor* d = &g->doors[i];
        if (d->target < 0 || !g->reached[d->room] || g->reached[d->target]) continue;
        const MagContent* room = &mag_project.entries[g->room_asset[d->room]];
        wchar_t path[1024];
        bool full = MagGraphDataPath(room->file, path, 1024);
        char message[240];
        if (d->blocked) {
            sprintf_s(message, sizeof(message), "door to @%s: event %.40s never calls Go - the door never opens",
                      MagGraphRoomId(g, d->target), d->use);
            MagGraphFinding_(g, false, d->room, room->file, full ? path : NULL, d->line, message);
            continue;
        }
        int keys[9], n = 0;
        if (d->lock >= 0 && !g->have[d->lock]) keys[n++] = d->lock;
        bool code_open = !d->need_count;
        for (int k = 0; k < d->need_count; ++k) code_open = code_open || g->have[d->needs[k]];
        if (!code_open)
            for (int k = 0; k < d->need_count && n < 9; ++k) keys[n++] = d->needs[k];
        for (int k = 0; k < n; ++k) {
            int item = keys[k], where = -1;
            for (int s_ = 0; s_ < g->source_count && where < 0; ++s_)
                if (g->sources[s_].item == item) where = s_;
            if (where < 0)
                sprintf_s(message, sizeof(message),
                          "door to @%s needs @%s, but no event gives it (AddItem/Pickup) - the door can never open",
                          MagGraphRoomId(g, d->target), MagGraphItemId(g, item));
            else
                sprintf_s(
                    message, sizeof(message),
                    "softlock: key @%s for the door to @%s is only in @%s (%s:%d %s), which is reachable only through that locked door",
                    MagGraphItemId(g, item), MagGraphRoomId(g, d->target), MagGraphRoomId(g, g->sources[where].room),
                    g->sources[where].file, g->sources[where].line, g->sources[where].via);
            MagGraphFinding_(g, true, d->room, room->file, full ? path : NULL, d->line, message);
        }
    }
    for (int r = 0; r < g->room_count; ++r)
        if (!g->reached[r]) {
            bool behind_lock = false;
            for (int i = 0; i < g->door_count; ++i)
                behind_lock = behind_lock || (g->doors[i].target == r && g->reached[g->doors[i].room]);
            if (!behind_lock) {
                char text_[240];
                const MagContent* room = &mag_project.entries[g->room_asset[r]];
                wchar_t path[1024];
                bool full = MagGraphDataPath(room->file, path, 1024);
                sprintf_s(text_, sizeof(text_),
                          "room @%s is not reachable from the start room @%s through doors (Go from code is not followed)",
                          room->id, MagGraphRoomId(g, g->start));
                MagGraphFinding_(g, false, r, room->file, full ? path : NULL, 1, text_);
            }
        }
    return g->errors;
}
