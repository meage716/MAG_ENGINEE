// Yapay zeka icin disa aktar (Eksikler 15, 28.8). Motorun icinde yapay zeka yok, motor hicbir yere bir sey gondermez: bir
// bulgunun, sorunun, nesnenin, varligin ya da onizlemedeki anin verisi tek metinde toplanir (Markdown, sonunda JSON),
// <proje>/build/ai/<zaman>.md ve .json olarak yazilir, panoya kopyalanir; nereye yapistirilacagi kullanicinin isidir.
// Parcalar: ne oldu, nasil tekrarlanir, oyunun o anki hali, son olaylar ve nedenleri, ilgili kod (fonksiyonun tamami),
// ilgili dosyalar, kodda gecen motor fonksiyonlarinin imzasi, oyun dilinin ozeti. Metinde bilgisayarin klasor yollari
// bulunmaz (EdExClean). Pencere: shell/shell_export.c.
enum { ED_EX_NONE, ED_EX_FINDING, ED_EX_PROBLEM, ED_EX_OBJECT, ED_EX_ASSET, ED_EX_MOMENT };
enum { ED_EXP_STATE, ED_EXP_EVENTS, ED_EXP_CODE, ED_EXP_FILES, ED_EXP_API, ED_EXP_JSON, ED_EXP_COUNT };
enum { ED_EXPORT_BYTES = 256 * 1024, ED_EX_FUNCTIONS = 24 };
static const char* const ed_export_parts[ED_EXP_COUNT] = {"Oyunun hâli", "Son olaylar", "İlgili kod", "İlgili dosyalar", "Motor bilgisi", "JSON"};
static struct {
    bool open, wait, cut, off[ED_EXP_COUNT]; // wait: bulgunun ani onizlemede oynatiliyor
    int kind, asset, line, error;
    EdBotFinding finding;
    char title[160], message[520], say[520], object[64], question[1000], saved[260];
    char* text;
    size_t size;
    struct {
        char file[80], name[64];
        int line;
    } function[ED_EX_FUNCTIONS];
    int functions;
} ed_export;
static void EdExOut(const char* format, ...) {
    if (!ed_export.text || ed_export.cut) return;
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(ed_export.text + ed_export.size, ED_EXPORT_BYTES - ed_export.size, format, args);
    va_end(args);
    if (n < 0 || ed_export.size + (size_t)n >= ED_EXPORT_BYTES) { // sigmadi: UTF-8 harfin ortasinda kalmaz
        ed_export.text[ed_export.size] = 0;
        ed_export.cut = true;
        return;
    }
    ed_export.size += (size_t)n;
}
static void EdExBlock(const char* text, size_t n) { // kod blogu icinde metin; ``` metinde gecerse blok bozulmasin
    for (size_t i = 0; i < n; ++i) {
        if (text[i] == '\r') continue;
        if (!strncmp(text + i, "```", 3)) {
            EdExOut("'''"), i += 2;
            continue;
        }
        size_t k = i;
        while (k < n && text[k] != '\r' && strncmp(text + k, "```", 3)) ++k;
        EdExOut("%.*s", (int)(k - i), text + i);
        i = k - 1;
    }
    if (n && text[n - 1] != '\n') EdExOut("\n");
}
// Bilgisayardaki klasor adlari pakete girmez: proje kokü ve kullanici klasoru.
static void EdExSwap(const char* from, const char* to) {
    const size_t a = strlen(from), b = strlen(to);
    if (a < 4 || b > a || !ed_export.text) return;
    for (char* p = ed_export.text; (p = strstr(p, from)) != NULL; p += b) {
        memcpy(p, to, b);
        memmove(p + b, p + a, ed_export.size - (size_t)(p - ed_export.text) - a + 1);
        ed_export.size -= a - b;
    }
}
static void EdExClean(void) {
    char path[1100], other[1100];
    wchar_t home[1024];
    for (int k = 0; k < 2; ++k) {
        const wchar_t* from = mag_editor_root;
        if (k) {
            const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", home, 1024);
            if (!n || n >= 1024) continue;
            from = home;
        }
        if (!WideCharToMultiByte(CP_UTF8, 0, from, -1, path, sizeof(path), NULL, NULL)) continue;
        size_t n = strlen(path);
        while (n && (path[n - 1] == '\\' || path[n - 1] == '/')) path[--n] = 0;
        EdExSwap(path, k ? "~" : "."); // C:\a\b
        size_t m = 0;
        for (size_t i = 0; path[i] && m + 2 < sizeof(other); ++i) other[m++] = path[i] == '\\' ? '/' : path[i];
        other[m] = 0;
        EdExSwap(other, k ? "~" : "."); // C:/a/b
        m = 0;
        for (size_t i = 0; path[i] && m + 3 < sizeof(other); ++i) {
            if (path[i] == '\\') other[m++] = '\\';
            other[m++] = path[i];
        }
        other[m] = 0;
        EdExSwap(other, k ? "~" : "."); // JSON: C:\\a\\b
    }
}
static void EdExJson(const char* s) { // tirnakli JSON metni
    EdExOut("\"");
    for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
        if (*p == '"' || *p == '\\') EdExOut("\\%c", *p);
        else if (*p == '\n') EdExOut("\\n");
        else if (*p == '\t') EdExOut("\\t");
        else if (*p >= 32) EdExOut("%c", *p);
    }
    EdExOut("\"");
}
// --- Kod ---------------------------------------------------------------------------------------------------------------
static bool EdExRead(const char* file, char* text) { // betik ya da icerik dosyasi (data/ goreli)
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdRead(path, text, ED_TEXT_BYTES) && EdRoomUnfoldText(text, ED_TEXT_BYTES);
}
static void EdExFunction(const char* file, int line, const char* text) { // satirin fonksiyonu listeye (yinelenmez)
    char name[64];
    if (ed_export.functions >= ED_EX_FUNCTIONS || line <= 0 || !EdFunctionAt(text, line, name, sizeof(name))) return;
    for (int i = 0; i < ed_export.functions; ++i)
        if (!strcmp(ed_export.function[i].file, file) && !strcmp(ed_export.function[i].name, name)) return;
    strcpy_s(ed_export.function[ed_export.functions].file, 80, file);
    strcpy_s(ed_export.function[ed_export.functions].name, 64, name);
    ed_export.function[ed_export.functions++].line = line;
}
static void EdExFunctionNamed(const char* name, char* text) { // adla: hangi betikte tanimliysa
    const int extra = EdExtraScripts();
    for (int i = 0; i < ed.project.count + extra; ++i) {
        if (i < ed.project.count && ed.project.entries[i].type != MAG_CONTENT_SCRIPT) continue;
        const char* file = i < ed.project.count ? ed.project.entries[i].file : ed_extra_scripts[i - ed.project.count];
        if (!EdExRead(file, text)) continue;
        int line = 1;
        for (const char* p = text; *p; ++line) {
            const char* end = strchr(p, '\n');
            char found[64];
            const char* hit = strstr(p, name);
            if (hit && (!end || hit < end) && *p != ' ' && *p != '\t' && EdFunctionAt(text, line, found, sizeof(found)) && !strcmp(found, name)) {
                EdExFunction(file, line, text);
                return;
            }
            if (!end) break;
            p = end + 1;
        }
    }
}
static void EdExCodeRows(char* text) { // EdScanUses'in betik satirlari
    for (int i = 0; i < ed_use_count; ++i) {
        const EdUse* u = &ed_use_list[i];
        if (u->asset != -2 && (u->asset < 0 || ed.project.entries[u->asset].type != MAG_CONTENT_SCRIPT)) continue;
        char label[96];
        strcpy_s(label, sizeof(label), u->where);
        char* colon = strrchr(label, ':');
        if (colon) *colon = 0;
        const char* file = u->asset >= 0 ? ed.project.entries[u->asset].file : label;
        if (strstr(file, ".magc") && EdExRead(file, text)) EdExFunction(file, u->line, text);
    }
}
static size_t EdExBody(const char* text, const char* name, int near_line, const char** out, int* first) { // fonksiyonun metni
    int line = 1;
    for (const char* p = text; *p; ++line) {
        const char* end = strchr(p, '\n');
        char found[64];
        const char* hit = strstr(p, name);
        if (line <= near_line && hit && (!end || hit < end) && *p != ' ' && *p != '\t' && *p != '/' && EdFunctionAt(text, line, found, sizeof(found)) && !strcmp(found, name)) {
            const char* stop = p;
            for (int k = 0; k < 160 && *stop; ++k) { // satir basindaki } ile biter
                const char* next = strchr(stop, '\n');
                const bool last = *stop == '}' || (k == 0 && next && next > stop + 1 && (next[-1] == '}' || (next[-1] == '\r' && next[-2] == '}')));
                stop = next ? next + 1 : stop + strlen(stop);
                if (last) break;
            }
            *out = p, *first = line;
            return (size_t)(stop - p);
        }
        if (!end) break;
        p = end + 1;
    }
    return 0;
}
// --- Parcalar ----------------------------------------------------------------------------------------------------------
static const char* EdExKind(void) {
    static const char* const names[] = {"", "Bot bulgusu ya da hata kaydı", "Editörün sorunu", "Odadaki nesne", "Varlık", "Oyundaki an"};
    return names[ed_export.kind];
}
static bool EdExLive(void) { return mag_started && sh_pv.running; }
static i64 EdExValue(int kind, int id) { // su anki deger
    if (kind == ED_W_FLAG) return MagFlag(id);
    if (kind == ED_W_VALUE) return MagValue(id);
    if (kind == ED_W_ITEM) return mag_items[id].defined ? ItemCount(id) : 0;
    if (kind == ED_W_QUEST) return Quest(id) < 0 ? 0 : Quest(id);
    return (i64)roundf(Stat(PLAYER, MAG_STAT_BASE + id) * 1000.0f);
}
static void EdExState(void) {
    EdExOut("## Oyunun hâli\n\n");
    if (!EdExLive()) {
        EdExOut("Önizleme çalışmıyordu; bu paket yalnız dosyalardan yapıldı.\n\n");
        return;
    }
    char value[48];
    EdWorldValueText(ED_W_ROOM, Here(), value, sizeof(value));
    EdExOut("- An: %.1f sn (adım %lld, saniyede 60 adım)\n- Oda: %s\n", (double)ReplayStep() / 60.0, (long long)ReplayStep(), value);
    if (mag_player.active) EdExOut("- Oyuncu: x %.0f, y %.0f, boy %.0f\n", mag_player.x, mag_player.y, mag_player.height);
    if (mag_combat_enabled) EdExOut("- Can: %d\n", MagHealth());
    if (TalkActive()) EdExOut("- Açık konuşma: %s, kart %s\n", mag_narrative_def.dialogues[mag_narrative.dialogue].key, mag_narrative_def.nodes[mag_narrative.node].key);
    if (Error()[0]) EdExOut("- Motorun hatası: %s\n", Error());
    static const char* const heads[ED_W_KINDS] = {[ED_W_FLAG] = "Açık bayraklar", [ED_W_VALUE] = "Sayılar", [ED_W_ITEM] = "Çanta", [ED_W_QUEST] = "Görevler", [ED_W_STAT] = "Statlar"};
    for (int kind = ED_W_FLAG; kind < ED_W_KINDS; ++kind) {
        if (!heads[kind]) continue;
        int n = 0;
        const int count = kind == ED_W_FLAG ? mag_project.flag_count : kind == ED_W_VALUE ? mag_project.value_count : kind == ED_W_ITEM ? MAG_ITEM_LIMIT : kind == ED_W_QUEST ? MN_QUESTS : mag_project.stat_count;
        for (int i = 0; i < count; ++i) {
            const i64 v = EdExValue(kind, i);
            if (!v || (kind == ED_W_ITEM && !mag_items[i].defined) || (kind == ED_W_QUEST && !mag_narrative_def.quests[i].defined)) continue;
            EdWorldValueText(kind, v, value, sizeof(value));
            EdExOut(n ? ", " : "- %s: ", heads[kind]);
            if (kind == ED_W_FLAG) EdExOut("%s", EdWorldName(kind, i));
            else EdExOut("%s = %s", EdWorldName(kind, i), value);
            ++n;
        }
        EdExOut(n ? "\n" : "- %s: yok\n", heads[kind]);
    }
    EdExOut("\n");
}
static void EdExEvents(void) {
    if (!EdExLive() || !ed_world_now.count) return;
    EdExOut("## Son olaylar ve değişiklikler (yeniden eskiye)\n\n");
    for (int i = ed_world_now.count - 1, n = 0; i >= 0 && n < 40; --i) {
        const EdWorldRow* r = &ed_world_now.row[i];
        if (EdWorldFuture(r)) continue;
        ++n;
        if (r->kind == ED_W_EVENT) EdExOut("- %.1f sn: %s\n", (double)r->step / 60.0, r->cause);
        else {
            char from[48], to[48];
            EdWorldValueText(r->kind, r->before, from, sizeof(from)), EdWorldValueText(r->kind, r->after, to, sizeof(to));
            EdExOut("- %.1f sn: %s **%s**: %s → %s (neden: %s)\n", (double)r->step / 60.0, ed_world_kinds[r->kind], EdWorldName(r->kind, r->id), from, to, r->cause);
        }
    }
    EdExOut("\n");
}
static void EdExCode(char* text) {
    if (!ed_export.functions) return;
    EdExOut("## İlgili kod\n\n");
    for (int i = 0; i < ed_export.functions; ++i) {
        const char* body = NULL;
        int first = 0;
        if (!EdExRead(ed_export.function[i].file, text)) continue;
        const size_t n = EdExBody(text, ed_export.function[i].name, ed_export.function[i].line, &body, &first);
        if (!n) continue;
        EdExOut("`%s`, satır %d, `%s`:\n\n```c\n", ed_export.function[i].file, first, ed_export.function[i].name);
        EdExBlock(body, n);
        EdExOut("```\n\n");
    }
}
static void EdExFile(int asset, int around, char* text) { // around > 0: buyuk dosyada o satirin cevresi
    if (asset < 0 || asset >= ed.project.count || !EdTextContent(ed.project.entries[asset].type) || !EdExRead(ed.project.entries[asset].file, text)) return;
    int lines = 1;
    for (const char* p = text; *p; ++p) lines += *p == '\n';
    const int from = lines > 160 && around > 0 ? (around > 40 ? around - 40 : 1) : 1, to = lines > 160 ? from + (around > 0 ? 80 : 160) : lines;
    EdExOut("### %s (`%s`%s)\n\n```\n", ed.project.entries[asset].id, ed.project.entries[asset].file, lines > 160 ? ", bir bölümü" : "");
    int line = 1;
    for (const char* p = text; *p && line <= to; ++line) {
        const char* end = strchr(p, '\n');
        const size_t n = end ? (size_t)(end - p) + 1 : strlen(p);
        if (line >= from) {
            if (from > 1 || around > 0) EdExOut("%4d%s ", line, line == around ? ">" : " ");
            EdExBlock(p, n);
        }
        p += n;
    }
    EdExOut("```\n\n");
}
static void EdExFiles(char* text) {
    int assets[8], lines[8], n = 0;
#define ED_EX_ADD(a, l)                                      \
    do {                                                     \
        const int a_ = (a);                                  \
        bool have_ = a_ < 0 || n >= 8;                       \
        for (int q_ = 0; q_ < n; ++q_) have_ |= assets[q_] == a_; \
        if (!have_) assets[n] = a_, lines[n++] = (l);        \
    } while (0)
    ED_EX_ADD(ed_export.asset, ed_export.line);
    if (ed_export.finding.room[0]) {
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", ed_export.finding.room);
        ED_EX_ADD(EdFindAsset(ref), 0);
    }
    if (EdExLive() && (ed_export.kind == ED_EX_FINDING || ed_export.kind == ED_EX_MOMENT)) {
        if (TalkActive()) {
            char ref[72];
            snprintf(ref, sizeof(ref), "@%s", mag_narrative_def.dialogues[mag_narrative.dialogue].key);
            ED_EX_ADD(EdFindAsset(ref), 0);
        }
        if (Here() <= MAG_ROOM_BASE && Here() > MAG_ROOM_BASE - MAG_CONTENT_LIMIT) ED_EX_ADD(EdWorldEntry(MAG_CONTENT_ROOM, MAG_ROOM_BASE - Here()), 0);
    }
    if (ed_export.kind == ED_EX_OBJECT && ed_export.asset >= 0 && EdExRead(ed.project.entries[ed_export.asset].file, text)) { // nesnenin baglandigi icerikler
        for (const char* p = text; *p;) {
            const char* end = strchr(p, '\n');
            const size_t size = end ? (size_t)(end - p) : strlen(p);
            char row[400];
            snprintf(row, sizeof(row), "%.*s", (int)(size < 399 ? size : 399), p);
            if (EdFindToken(row, row, ed_export.object, false))
                for (const char* at = strchr(row, '@'); at; at = strchr(at + 1, '@')) {
                    char ref[72] = "";
                    (void)sscanf_s(at, "%71[@a-zA-Z0-9_.]", ref, (unsigned)sizeof(ref));
                    const int a = EdFindAsset(ref);
                    if (a >= 0 && EdTextContent(ed.project.entries[a].type) && ed.project.entries[a].type != MAG_CONTENT_ROOM) ED_EX_ADD(a, 0);
                }
            if (!end) break;
            p = end + 1;
        }
    }
#undef ED_EX_ADD
    if (!n) return;
    EdExOut("## İlgili dosyalar\n\n");
    for (int i = 0; i < n; ++i) EdExFile(assets[i], lines[i], text);
}
static void EdExApi(void) { // pakette adi gecen motor fonksiyonlari
    EdExOut("## Motor bilgisi\n\n"
            "MAG Engine, C17 ile yazılmış 2B hikâye oyunu motorudur. Oyun `data/` altındaki metin dosyalarından ve oyun dilinden (`.magc`) oluşur; bütün içerik `data/project.mag` listesindedir ve `@tür.ad` ile anılır, betikte sabiti `TÜR_AD` olur (`@item.anahtar` → `ITEM_ANAHTAR`).\n\n"
            "- `.magc` C'ye benzer: `int bool number string object`, `struct`, dizi, `if while for foreach`. Üçlü `?:` ve varsayılan argüman yoktur; `if` koşulu `bool` ister (`Get(GAME, X) > 0`).\n"
            "- `Start()` bir kez, `Game()` saniyede 60 kez, `event Ad()` odada bağlı olduğu olayda çalışır; `wait 500;` ve `wait until koşul;` bekler. Süreler milisaniye.\n"
            "- Oda dosyasında `on nesne use Ad` nesneyi olaya, `talk nesne @dialogue.x` konuşmaya bağlar.\n"
            "- Oyun değerleri `Get(GAME, AD)` / `Set(GAME, AD, değer)`; eşya `AddItem`, `SpendItem`, `ItemCount`.\n"
            "- Oyun belirlenimcidir: aynı tohum aynı oynanışı verir.\n\n");
    int n = 0;
    const size_t end = ed_export.size;
    for (int i = 0; i < ED_API_COUNT && n < 60; ++i) {
        const size_t size = strlen(ed_api[i].name);
        bool found = false;
        for (const char* p = ed_export.text; !found && (p = strstr(p, ed_api[i].name)) != NULL && (size_t)(p - ed_export.text) < end; p += size)
            found = (p == ed_export.text || !(isalnum((unsigned char)p[-1]) || p[-1] == '_')) && p[size] == '(';
        if (!found) continue;
        if (!n++) EdExOut("Kodda geçen motor fonksiyonları:\n\n");
        EdExOut("- `%s`: %s\n", ed_api[i].signature, ed_api[i].summary);
    }
    EdExOut("\n");
}
static void EdExJsonAll(void) {
    const EdBotFinding* f = &ed_export.finding;
    EdExOut("{\n  \"format\": \"mag-export-1\",\n  \"kind\": ");
    static const char* const kinds[] = {"none", "finding", "problem", "object", "asset", "moment"};
    EdExJson(kinds[ed_export.kind]);
    EdExOut(",\n  \"title\": "), EdExJson(ed_export.title);
    EdExOut(",\n  \"message\": "), EdExJson(ed_export.message);
    EdExOut(",\n  \"question\": "), EdExJson(ed_export.question);
    if (ed_export.asset >= 0) EdExOut(",\n  \"asset\": "), EdExJson(ed.project.entries[ed_export.asset].id), EdExOut(",\n  \"file\": "), EdExJson(ed.project.entries[ed_export.asset].file);
    if (ed_export.line > 0) EdExOut(",\n  \"line\": %d", ed_export.line);
    if (ed_export.object[0]) EdExOut(",\n  \"object\": "), EdExJson(ed_export.object);
    if (f->steps) {
        EdExOut(",\n  \"replay\": {\"seed\": %llu, \"step\": %d, \"style\": ", (unsigned long long)f->seed, f->step);
        EdExJson(BotStyleWord(f->style)), EdExOut(", \"profile\": "), EdExJson(f->profile), EdExOut(", \"goal\": "), EdExJson(f->goal), EdExOut("}");
    }
    if (f->room[0]) EdExOut(",\n  \"room\": "), EdExJson(f->room);
    if (EdExLive()) {
        EdExOut(",\n  \"state\": {\"step\": %lld, \"room\": ", (long long)ReplayStep());
        char value[48];
        EdWorldValueText(ED_W_ROOM, Here(), value, sizeof(value));
        EdExJson(value);
        EdExOut(", \"x\": %.0f, \"y\": %.0f, \"health\": %d", mag_player.x, mag_player.y, MagHealth());
        static const struct {
            int kind;
            const char* key;
        } maps[] = {{ED_W_FLAG, "flags"}, {ED_W_VALUE, "values"}, {ED_W_ITEM, "items"}};
        for (int m = 0; m < 3; ++m) {
            EdExOut(", \"%s\": {", maps[m].key);
            const int count = m == 0 ? mag_project.flag_count : m == 1 ? mag_project.value_count : MAG_ITEM_LIMIT;
            for (int i = 0, n = 0; i < count; ++i) {
                if (m == 2 && !mag_items[i].defined) continue;
                const i64 v = EdExValue(maps[m].kind, i);
                if (!v) continue;
                EdExOut(n++ ? ", " : ""), EdExJson(EdWorldName(maps[m].kind, i)), EdExOut(": %lld", (long long)v);
            }
            EdExOut("}");
        }
        EdExOut("}");
        EdExOut(",\n  \"events\": [");
        for (int i = ed_world_now.count - 1, n = 0; i >= 0 && n < 40; --i) {
            const EdWorldRow* r = &ed_world_now.row[i];
            if (EdWorldFuture(r)) continue;
            EdExOut("%s\n    {\"step\": %lld, \"kind\": ", n++ ? "," : "", (long long)r->step);
            EdExJson(ed_world_kinds[r->kind]);
            if (r->kind != ED_W_EVENT) EdExOut(", \"name\": "), EdExJson(EdWorldName(r->kind, r->id)), EdExOut(", \"before\": %lld, \"after\": %lld", (long long)r->before, (long long)r->after);
            EdExOut(", \"cause\": "), EdExJson(r->cause), EdExOut("}");
        }
        EdExOut("\n  ]");
    }
    EdExOut("\n}\n");
}
// Paketi yeniden yaz (secim ya da soru degisince de).
static bool EdExportBuild(void) {
    if (!ed_export.text) ed_export.text = malloc(ED_EXPORT_BYTES);
    char* text = malloc(ED_TEXT_BYTES);
    if (!ed_export.text || !text) return free(text), EdFail("Bellek yetmedi.");
    ed_export.size = 0, ed_export.text[0] = 0, ed_export.cut = false, ed_export.functions = 0;
    if (ed_export.asset >= ed.project.count) ed_export.asset = -1;
    const EdBotFinding* f = &ed_export.finding;
    // Kodun nereleri ilgili: nesnenin olaylari, sorunun satiri, varligi kullanan kod, son degisikliklerin nedeni.
    if (ed_export.kind == ED_EX_OBJECT && ed_export.asset >= 0) {
        char* room = malloc(ED_TEXT_BYTES);
        if (room && EdExRead(ed.project.entries[ed_export.asset].file, room))
            for (const char* p = room; *p;) {
                const char* end = strchr(p, '\n');
                char word[32] = "", object[64] = "", kind[24] = "", function[64] = "";
                if (sscanf_s(p, "%31s %63s %23s %63s", word, (unsigned)sizeof(word), object, (unsigned)sizeof(object), kind, (unsigned)sizeof(kind), function, (unsigned)sizeof(function)) == 4 &&
                    !strcmp(word, "on") && !strcmp(object, ed_export.object))
                    EdExFunctionNamed(function, text);
                if (!end) break;
                p = end + 1;
            }
        free(room);
    }
    if ((ed_export.kind == ED_EX_PROBLEM || ed_export.kind == ED_EX_ASSET) && ed_export.asset >= 0) {
        const char* file = ed.project.entries[ed_export.asset].file;
        if (ed.project.entries[ed_export.asset].type == MAG_CONTENT_SCRIPT) {
            if (ed_export.line > 0 && EdExRead(file, text)) EdExFunction(file, ed_export.line, text);
        } else {
            (void)EdScanUses(ed_export.asset);
            EdExCodeRows(text);
        }
    }
    if (EdExLive() && (ed_export.kind == ED_EX_FINDING || ed_export.kind == ED_EX_MOMENT)) {
        for (int i = ed_world_now.count - 1, n = 0; i >= 0 && n < 12; --i) {
            const EdWorldRow* r = &ed_world_now.row[i];
            if (EdWorldFuture(r) || r->asset < 0 || ed.project.entries[r->asset].type != MAG_CONTENT_SCRIPT) continue;
            ++n;
            if (EdExRead(ed.project.entries[r->asset].file, text)) EdExFunction(ed.project.entries[r->asset].file, r->line, text);
        }
    }
    EdExOut("# %s\n\n", ed_export.title);
    if (ed_export.question[0]) EdExOut("**Soru:** %s\n\n", ed_export.question);
    EdExOut("Bu metin MAG Engine editöründen dışa aktarıldı (%s).\n\n", EdExKind());
    if (ed_export.message[0]) {
        EdExOut("## Ne oldu\n\n- %s\n", ed_export.say[0] ? ed_export.say : ed_export.message);
        if (ed_export.say[0] && strcmp(ed_export.say, ed_export.message)) EdExOut("- Motorun iletisi: `%s`\n", ed_export.message);
        if (ed_export.asset >= 0 && ed_export.line > 0) EdExOut("- Yeri: `%s`, satır %d\n", ed.project.entries[ed_export.asset].file, ed_export.line);
        if (f->room[0]) EdExOut("- Oda: %s\n", f->room);
        EdExOut("\n");
    }
    if (f->steps) {
        EdExOut("## Nasıl tekrarlanır\n\nTohum %llu, bot `%s`, %.1f. saniye (adım %d)", (unsigned long long)f->seed, BotStyleWord(f->style), (double)f->step / 60.0, f->step);
        if (f->goal[0]) EdExOut(", hedef `%s`", f->goal);
        if (f->profile[0]) EdExOut(", ayar `%s`", f->profile);
        EdExOut(". Aynı tohum aynı oynanışı verir: Test rolü → bulgu → Önizlemede aç.\n\n");
    }
    if (ed_export.kind == ED_EX_ASSET && ed_export.asset >= 0) { // nerede kullaniliyor, degisirse ne etkilenir
        char what[200];
        (void)EdScanImpact(ed_export.asset);
        EdImpactText(what, sizeof(what));
        EdExOut("## Nerede kullanılıyor\n\n%s\n\n", ed_use_count ? what : "Hiçbir yerde kullanılmıyor.");
        for (int i = 0; i < ed_use_count; ++i) EdExOut("- `%s`: `%s`\n", ed_use_list[i].where, ed_use_list[i].text);
        for (int i = 0; i < ed_impact_count; ++i) EdExOut("- dolaylı: %s%s%s\n", ed.project.entries[ed_impact[i].asset].id, ed_impact[i].how[0] ? ", " : "", ed_impact[i].how);
        EdExOut("\n");
    }
    if (!ed_export.off[ED_EXP_STATE] && (ed_export.kind == ED_EX_FINDING || ed_export.kind == ED_EX_MOMENT)) EdExState();
    if (!ed_export.off[ED_EXP_EVENTS] && (ed_export.kind == ED_EX_FINDING || ed_export.kind == ED_EX_MOMENT)) EdExEvents();
    if (!ed_export.off[ED_EXP_CODE]) EdExCode(text);
    if (!ed_export.off[ED_EXP_FILES]) EdExFiles(text);
    if (!ed_export.off[ED_EXP_API]) EdExApi();
    if (!ed_export.off[ED_EXP_JSON]) EdExOut("## JSON\n\n```json\n"), EdExJsonAll(), EdExOut("```\n");
    EdExClean();
    free(text);
    return true;
}
// Yaz: build/ai/<zaman>.md ve .json. Donus: yazildi; ed_export.saved proje klasorune gore yolu.
static bool EdExportSave(void) {
    if (!ed_export.text || !ed_export.size) return EdFail("Paket boş.");
    SYSTEMTIME now;
    GetLocalTime(&now);
    wchar_t name[80], path[1100];
    for (int k = 0; k < 50; ++k) {
        swprintf_s(name, 80, k ? L"build\\ai\\%04d%02d%02d-%02d%02d%02d_%d.md" : L"build\\ai\\%04d%02d%02d-%02d%02d%02d.md", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, k);
        if (!EdBotsPath(name, path)) return EdFail("Proje klasörü bulunamadı.");
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) break;
    }
    EdMakeDirs(path);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return EdFail("Paket yazılamadı (build/ai).");
    bool ok = fwrite(ed_export.text, 1, ed_export.size, f) == ed_export.size;
    ok = !fclose(f) && ok;
    // JSON ayrica (metinde kapali olsa da).
    static char keep[260];
    WideCharToMultiByte(CP_UTF8, 0, name, -1, keep, sizeof(keep), NULL, NULL);
    for (char* c = keep; *c; ++c)
        if (*c == '\\') *c = '/';
    const size_t size = ed_export.size;
    char* copy = malloc(size + 1);
    if (ok && copy) {
        memcpy(copy, ed_export.text, size + 1);
        ed_export.size = 0, ed_export.text[0] = 0;
        const bool cut = ed_export.cut;
        ed_export.cut = false;
        EdExJsonAll();
        EdExClean();
        wcscpy_s(wcsrchr(path, L'.'), 6, L".json");
        f = NULL;
        if (!ed_export.cut && !_wfopen_s(&f, path, L"wb") && f) {
            fwrite(ed_export.text, 1, ed_export.size, f);
            fclose(f);
        }
        memcpy(ed_export.text, copy, size + 1);
        ed_export.size = size, ed_export.cut = cut;
    }
    free(copy);
    if (!ok) return EdFail("Paket yazılamadı (build/ai).");
    strcpy_s(ed_export.saved, sizeof(ed_export.saved), keep);
    return true;
}
// --- Istekler (ekranlar) -------------------------------------------------------------------------------------------------
static void EdExportStart(int kind, const char* title) {
    ed_export.kind = kind, ed_export.asset = -1, ed_export.line = 0, ed_export.error = 0, ed_export.wait = false, ed_export.open = true;
    memset(&ed_export.finding, 0, sizeof(ed_export.finding));
    ed_export.message[0] = ed_export.say[0] = ed_export.object[0] = ed_export.saved[0] = ed_export.question[0] = 0;
    strncpy_s(ed_export.title, sizeof(ed_export.title), title, _TRUNCATE);
}
static void EdExportSay(const char* message) {
    strncpy_s(ed_export.message, sizeof(ed_export.message), message, _TRUNCATE);
    if (!EdExplainSay(message, ed_export.say, sizeof(ed_export.say))) ed_export.say[0] = 0;
}
static void EdExportFinding(const EdBotFinding* f, const char* kind) { // cagiran bulgunun anini onizlemede acar
    char title[160];
    snprintf(title, sizeof(title), "%s: %.110s", kind, EdExplained(f->message));
    EdExportStart(ED_EX_FINDING, title);
    ed_export.finding = *f;
    EdExportSay(f->message);
}
static void EdExportProblem(const EdProblem* p) {
    char title[160];
    snprintf(title, sizeof(title), "%s: %.120s", p->error ? "Hata" : "Uyarı", p->say);
    EdExportStart(ED_EX_PROBLEM, title);
    ed_export.asset = EdProblemAsset(p), ed_export.line = p->line, ed_export.error = p->error;
    EdExportSay(p->text);
    strcpy_s(ed_export.say, sizeof(ed_export.say), p->say);
}
static void EdExportObject(int room, const char* object) {
    char title[160];
    snprintf(title, sizeof(title), "%.60s odasındaki %.60s", room >= 0 ? ed.project.entries[room].id : "?", object);
    EdExportStart(ED_EX_OBJECT, title);
    ed_export.asset = room;
    strncpy_s(ed_export.object, sizeof(ed_export.object), object, _TRUNCATE);
}
static void EdExportAsset(int asset) {
    if (asset < 0 || asset >= ed.project.count) return;
    EdExportStart(ED_EX_ASSET, ed.project.entries[asset].id);
    ed_export.asset = asset;
}
static void EdExportMoment(void) {
    char title[160];
    snprintf(title, sizeof(title), "Oyunun %.1f. saniyesi", (double)ReplayStep() / 60.0);
    EdExportStart(ED_EX_MOMENT, title);
    if (Error()[0]) EdExportSay(Error());
}
