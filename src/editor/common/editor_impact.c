// Degisikligin etkisi (Eksikler 14, 28.7): "bunu degistirirsem ne etkilenir?" Kullanim taramasinin (editor_manage.c) ustune
// dolayli etki: gorsel -> animasyon -> sablon -> oda gibi zincirler. Oda, betik ve ayar zincirin sonudur (oda kapiyla her odaya
// baglidir; betik her seyi anar): betikte kullanim, satirin fonksiyonundan o fonksiyonu olay yapan odaya baglanir.
// Bayrak ve sayilar icin EdScanName: adin gectigi satirlar, yazan (degistiren) ve okuyan ayri.
typedef struct {
    int asset, via, depth; // via: zincirdeki onceki icerik
    char how[96]; // betik: "KapiAc: kapi kullanılınca"
} EdImpactRow;
enum { ED_IMPACT_LIMIT = 256 };
static EdImpactRow ed_impact[ED_IMPACT_LIMIT];
static int ed_impact_count, ed_impact_types[MAG_CONTENT_TYPES]; // dogrudan + dolayli, tur basina
static bool ed_use_writes[ED_USES_MAX]; // EdScanName: satir degeri degistirir
static bool EdImpactEnds(int type) { return type == MAG_CONTENT_ROOM || type == MAG_CONTENT_SCRIPT || type == MAG_CONTENT_SETTINGS; }
static bool EdImpactAdd(int asset, int via, int depth, const char* how) {
    for (int i = 0; i < ed_impact_count; ++i)
        if (ed_impact[i].asset == asset) return false;
    if (ed_impact_count >= ED_IMPACT_LIMIT) return false;
    EdImpactRow* r = &ed_impact[ed_impact_count++];
    r->asset = asset, r->via = via, r->depth = depth;
    strncpy_s(r->how, sizeof(r->how), how ? how : "", _TRUNCATE);
    return true;
}
// Betikteki satirin icinde bulundugu olay ya da fonksiyon.
static bool EdFunctionAt(const char* text, int line, char* out, size_t cap) {
    out[0] = 0;
    int at = 1;
    for (const char* p = text; *p && at <= line; ++at) {
        const char* end = strchr(p, '\n');
        if (*p != ' ' && *p != '\t' && *p != '/' && *p != '}' && *p != '{') { // fonksiyon basi: satir basinda "tur Ad("
            const char* open = strchr(p, '(');
            if (open && (!end || open < end)) {
                const char* e = open;
                while (e > p && e[-1] == ' ') --e;
                const char* s = e;
                while (s > p && (isalnum((unsigned char)s[-1]) || s[-1] == '_')) --s;
                if (s > p && e > s && (size_t)(e - s) < cap) memcpy(out, s, (size_t)(e - s)), out[e - s] = 0;
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return out[0] != 0;
}
// O fonksiyonu olay yapan odalar.
static void EdImpactRooms(const char* function, int via, int depth, char* text) {
    for (int a = 0; a < ed.project.count; ++a) {
        const MagContent* c = &ed.project.entries[a];
        if (c->type != MAG_CONTENT_ROOM || !EdRoomRead(a, text, ED_TEXT_BYTES)) continue;
        const char* hit = EdFindToken(text, text, function, false);
        if (!hit) continue;
        while (hit > text && hit[-1] != '\n') --hit;
        char word[32] = "", object[40] = "", kind[24] = "", how[96];
        (void)sscanf_s(hit, "%31s %39s %23s", word, (unsigned)sizeof(word), object, (unsigned)sizeof(object), kind, (unsigned)sizeof(kind));
        if (!strcmp(word, "on")) snprintf(how, sizeof(how), "%.40s: %.30s %s", function, object, EdRuleTriggerLabel(kind));
        else snprintf(how, sizeof(how), "%.40s: %.30s", function, object);
        (void)EdImpactAdd(a, via, depth, how);
    }
}
// Dogrudan kullanimlar ed_use_list'te kalir (EdScanUses en son hedef icin yeniden calisir). Donus: dolayli sayisi.
static int EdScanImpact(int asset) {
    ed_impact_count = 0;
    memset(ed_impact_types, 0, sizeof(ed_impact_types));
    if (asset < 0 || asset >= ed.project.count) return 0;
    char* text = malloc(ED_TEXT_BYTES);
    if (!text) return 0;
    static int queue[ED_IMPACT_LIMIT + 1], depth_of[ED_IMPACT_LIMIT + 1];
    static bool seen[MAG_CONTENT_LIMIT], direct[MAG_CONTENT_LIMIT];
    memset(seen, 0, sizeof(seen)), memset(direct, 0, sizeof(direct));
    int head = 0, tail = 0;
    queue[tail] = asset, depth_of[tail++] = 0, seen[asset] = true;
    while (head < tail && head < 64) { // 64 icerik: buyuk projede de bir saniyenin altinda
        const int from = queue[head], depth = depth_of[head++];
        (void)EdScanUses(from);
        for (int i = 0; i < ed_use_count; ++i) {
            const EdUse u = ed_use_list[i];
            const bool code = u.asset == -2 || (u.asset >= 0 && ed.project.entries[u.asset].type == MAG_CONTENT_SCRIPT);
            if (code) { // hangi olay, hangi oda
                char function[64], label[96];
                wchar_t path[1024];
                strcpy_s(label, sizeof(label), u.where);
                char* colon = strrchr(label, ':');
                if (colon) *colon = 0;
                const char* file = u.asset >= 0 ? ed.project.entries[u.asset].file : label;
                if (strstr(file, ".magc") && MagEditorAssetPath(file, path, 1024) && EdRead(path, text, ED_TEXT_BYTES) && EdFunctionAt(text, u.line, function, sizeof(function)))
                    EdImpactRooms(function, u.asset >= 0 ? u.asset : from, depth + 1, text);
            }
            if (u.asset < 0) continue;
            if (!depth) direct[u.asset] = true;
            if (seen[u.asset]) continue;
            seen[u.asset] = true;
            if (depth) (void)EdImpactAdd(u.asset, from, depth + 1, NULL);
            if (!EdImpactEnds(ed.project.entries[u.asset].type) && tail <= ED_IMPACT_LIMIT) queue[tail] = u.asset, depth_of[tail++] = depth + 1;
        }
    }
    free(text);
    (void)EdScanUses(asset);
    for (int i = 0; i < ed_impact_count;) // dogrudan listesinde olan yinelenmez (betik uzerinden gelen aciklamali kalir)
        if (direct[ed_impact[i].asset] && !ed_impact[i].how[0]) ed_impact[i] = ed_impact[--ed_impact_count];
        else ++i;
    for (int a = 0; a < ed.project.count; ++a)
        if (direct[a]) ++ed_impact_types[ed.project.entries[a].type];
    for (int i = 0; i < ed_impact_count; ++i)
        if (!direct[ed_impact[i].asset]) ++ed_impact_types[ed.project.entries[ed_impact[i].asset].type];
    return ed_impact_count;
}
// "3 oda, 2 konuşma, 1 ekran" (hic yoksa bos).
static void EdImpactText(char* out, size_t cap) {
    static const struct {
        int type;
        const char* name;
    } names[] = {{MAG_CONTENT_ROOM, "oda"}, {MAG_CONTENT_DIALOGUE, "konuşma"}, {MAG_CONTENT_CINEMA, "ara sahne"}, {MAG_CONTENT_QUEST, "görev"}, {MAG_CONTENT_TEMPLATE, "şablon"},
                 {MAG_CONTENT_ANIMATION, "animasyon"}, {MAG_CONTENT_CHARACTER, "karakter"}, {MAG_CONTENT_ITEM, "eşya"}, {MAG_CONTENT_UI, "ekran"}, {MAG_CONTENT_SCRIPT, "betik"}, {MAG_CONTENT_SETTINGS, "ayar dosyası"}};
    size_t at = 0;
    out[0] = 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && at + 40 < cap; ++i)
        if (ed_impact_types[names[i].type]) at += (size_t)snprintf(out + at, cap - at, "%s%d %s", at ? ", " : "", ed_impact_types[names[i].type], names[i].name);
}
// Bayrak ya da sayinin gectigi satirlar (ed_use_list; ed_use_writes: degistiren). Donus: toplam.
static bool EdNameWrites(const char* line, const char* name, const char* constant) {
    char probe[120];
    if (!strncmp(line, "effect|", 7) || strstr(line, "|effect|")) return true; // konusma etkisi
    snprintf(probe, sizeof(probe), "Set(GAME, %s", constant);
    if (strstr(line, probe)) return true;
    snprintf(probe, sizeof(probe), "Once(%s", constant);
    if (strstr(line, probe)) return true;
    snprintf(probe, sizeof(probe), " flag %s ", name);
    const char* cue = strstr(line, "cue ");
    if (cue == line && strstr(line, probe)) return true;
    snprintf(probe, sizeof(probe), " value %s ", name);
    if (cue == line && strstr(line, probe)) return true;
    if (strstr(line, "// @rule")) { // kosullar | eylemler
        const char* second = strchr(line, '|');
        second = second ? strchr(second + 1, '|') : NULL;
        return second && strstr(second, name);
    }
    return false;
}
static int EdScanName(const char* name) {
    ed_use_count = ed_use_total = ed_use_blocking = ed_use_removable = 0;
    memset(ed_use_writes, 0, sizeof(ed_use_writes));
    char constant[72], cond[80];
    MagConstantName(name, constant, sizeof(constant));
    snprintf(cond, sizeof(cond), "GAME.%s", name);
    char* text = malloc(ED_TEXT_BYTES);
    if (!text || !name[0]) return free(text), 0;
    const int extra = EdExtraScripts();
    for (int i = 0; i < ed.project.count + extra; ++i) {
        const char* file = i < ed.project.count ? ed.project.entries[i].file : ed_extra_scripts[i - ed.project.count];
        const int type = i < ed.project.count ? (int)ed.project.entries[i].type : MAG_CONTENT_SCRIPT;
        wchar_t path[1024];
        if (!EdTextContent(type) || !MagEditorAssetPath(file, path, 1024) || !EdRead(path, text, ED_TEXT_BYTES)) continue;
        const char* tokens[3] = {type == MAG_CONTENT_SCRIPT ? constant : cond, type == MAG_CONTENT_SCRIPT ? cond : name, NULL};
        for (int k = 0; tokens[k]; ++k) {
            const bool path_token = k == 0 ? type != MAG_CONTENT_SCRIPT : type == MAG_CONTENT_SCRIPT;
            for (const char* p = EdFindToken(text, text, tokens[k], path_token); p; p = EdFindToken(text, p + 1, tokens[k], path_token)) {
                const int before = ed_use_count;
                EdUseAdd(i < ed.project.count ? i : -2, file, text, p, false);
                if (ed_use_count == before) continue;
                const char* start = p;
                while (start > text && start[-1] != '\n') --start;
                char line[400];
                size_t n = strcspn(start, "\r\n");
                if (n >= sizeof(line)) n = sizeof(line) - 1;
                memcpy(line, start, n), line[n] = 0;
                char* first = line;
                while (*first == ' ' || *first == '\t') ++first;
                ed_use_writes[before] = EdNameWrites(first, name, constant);
            }
        }
    }
    if (EdRead(ed_manifest_path, text, ED_TEXT_BYTES)) // basarimin kosulu (Eksikler 19)
        for (const char* p = EdFindToken(text, text, cond, true); p; p = EdFindToken(text, p + 1, cond, true)) EdUseAdd(-1, "project.mag", text, p, false);
    free(text);
    return ed_use_total;
}
