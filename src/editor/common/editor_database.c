// Veritabani (Asama 25.11c): esyalar, sablonlar (yaratik/nesne) ve karakterler tabloda; sutunlar dosyanin alanlaridir.
// Hucre "alan deger" satirini (karakterde "alan|deger") degistirir, eklenir ya da bos deger satiri siler; dosya turunun
// ayristiricisiyla denetlenip yazilir (tek Geri al adimi). Toplu duzenleme: secili satirlarin bir sutununa ayni deger.
enum { ED_DB_ITEMS, ED_DB_TEMPLATES, ED_DB_CHARACTERS, ED_DB_TABLES };
typedef struct {
    const char *key, *label;
    int kind; // 0 metin, 1 sayi, 2 secim (choices kelimeleri), 3 basvuru (choices icerik turu)
    const char* choices;
    int width; // dp
} EdDbColumn;
static const EdDbColumn ed_db_item_columns[] = {
    {"name", "Ad", 0, NULL, 140},           {"group", "Grup", 2, "general key consumable quest", 100},
    {"icon", "Simge", 3, "image", 130},     {"description", "Açıklama", 0, NULL, 230},
    {"heal", "İyileştirir", 1, NULL, 80},   {"keep", "Kullanınca kalır", 2, "true false", 90},
};
static const EdDbColumn ed_db_template_columns[] = {
    {"kind", "Tür", 2, "prop enemy area", 80},        {"extends", "Temel", 3, "template", 120},
    {"animation", "Animasyon", 3, "animation", 120}, {"sprite", "Görsel", 3, "image", 120},
    {"max_health", "Can", 1, NULL, 70},             {"damage", "Hasar", 1, NULL, 70},
    {"speed", "Hız", 1, NULL, 70},                  {"size", "Boyut (g d)", 0, NULL, 90},
    {"patrol", "Devriye (dx dy)", 0, NULL, 100},    {"guard", "Bekçi", 1, NULL, 70},
    {"follow", "Takip", 1, NULL, 70},               {"color", "Renk", 0, NULL, 80},
};
static const EdDbColumn ed_db_character_columns[] = {
    {"name", "Ad", 0, NULL, 160}, {"font", "Yazı tipi", 0, NULL, 130}, {"portrait", "Portre (ruh hâli|@görsel)", 0, NULL, 260}};
typedef struct {
    MagContentType type;
    const char* label;
    const EdDbColumn* columns;
    int count;
    char separator;
} EdDbTable;
static EdDbTable ed_db_tables[ED_DB_TABLES] = { // sablon sutunlari projenin statlariyla uzar (EdDbRefresh)
    {MAG_CONTENT_ITEM, "Eşyalar", ed_db_item_columns, (int)(sizeof(ed_db_item_columns) / sizeof(ed_db_item_columns[0])), ' '},
    {MAG_CONTENT_TEMPLATE, "Şablonlar", ed_db_template_columns, (int)(sizeof(ed_db_template_columns) / sizeof(ed_db_template_columns[0])), ' '},
    {MAG_CONTENT_CHARACTER, "Karakterler", ed_db_character_columns, (int)(sizeof(ed_db_character_columns) / sizeof(ed_db_character_columns[0])), '|'},
};
static void EdDbRefresh(void) { // Eksikler 6: dovus alanlari ve projenin statlari sablon tablosunda
    static EdDbColumn all[64];
    static char types[MAG_DAMAGE_LIMIT * 34];
    int n = (int)(sizeof(ed_db_template_columns) / sizeof(ed_db_template_columns[0]));
    memcpy(all, ed_db_template_columns, sizeof(ed_db_template_columns));
    all[n++] = (EdDbColumn){"attack_range", "Vuruş menzili", 1, NULL, 90};
    all[n++] = (EdDbColumn){"damage_taken", "Aldığı hasar %", 1, NULL, 100};
    if (ed.project.damage_count) {
        types[0] = 0;
        for (int i = 0; i < ed.project.damage_count; ++i) {
            if (i) strcat_s(types, sizeof(types), " ");
            strcat_s(types, sizeof(types), ed.project.damages[i].name);
        }
        all[n++] = (EdDbColumn){"damage_type", "Hasar türü", 2, types, 100};
    }
    for (int i = 0; i < ed.project.stat_count && n < 64; ++i)
        if (ed.project.stats[i].role != MAG_ROLE_HEALTH && ed.project.stats[i].role != MAG_ROLE_DAMAGE)
            all[n++] = (EdDbColumn){ed.project.stats[i].name, ed.project.stats[i].name, 1, NULL, 90};
    ed_db_tables[1].columns = all;
    ed_db_tables[1].count = n;
}
static int EdDbTableOf(int asset) {
    if (asset < 0 || asset >= ed.project.count) return -1;
    for (int t = 0; t < ED_DB_TABLES; ++t)
        if (ed_db_tables[t].type == ed.project.entries[asset].type) return t;
    return -1;
}
static int EdDbRows(int table, int* assets, int cap) {
    EdDbRefresh();
    int n = 0;
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == ed_db_tables[table].type) assets[n++] = a;
    return n;
}
static bool EdDbRead(int asset, char* text, size_t cap) {
    wchar_t path[1024];
    return asset >= 0 && asset < ed.project.count && MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, cap);
}
// Satirin alani ve degeri (ayirici: bosluk ya da '|').
static bool EdDbSplit(const char* line, char sep, char* key, size_t kcap, const char** value) {
    while (*line == ' ' || *line == '\t') ++line;
    const char* end = line;
    while (*end && *end != sep && *end != '\r' && *end != '\n' && (sep != ' ' || *end != '\t')) ++end;
    size_t n = (size_t)(end - line);
    if (!n || n >= kcap) return false;
    memcpy(key, line, n);
    key[n] = 0;
    while (*end == sep || (sep == ' ' && *end == '\t')) ++end;
    *value = end;
    return true;
}
// Alanin ilk degeri (yoksa bos).
static void EdDbValueIn(const char* text, char sep, const char* key, char* out, size_t cap) {
    out[0] = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        char line[512], k[48];
        const char* v;
        if (n < sizeof(line)) {
            memcpy(line, p, n);
            line[n] = 0;
            if (line[0] != '#' && EdDbSplit(line, sep, k, sizeof(k), &v) && !strcmp(k, key)) {
                MagTextCut(out, cap, v);
                size_t m = strlen(out);
                while (m && (out[m - 1] == '\r' || out[m - 1] == ' ')) out[--m] = 0;
                return;
            }
        }
        if (!end) break;
        p = end + 1;
    }
}
static bool EdDbGet(int asset, const char* key, char* out, size_t cap) {
    static char text[32768];
    int t = EdDbTableOf(asset);
    out[0] = 0;
    if (t < 0 || !EdDbRead(asset, text, sizeof(text))) return false;
    EdDbValueIn(text, ed_db_tables[t].separator, key, out, cap);
    return true;
}
// Dosya turunun ayristiricisi.
static bool EdDbValidate(int asset, const char* text) {
    static char copy[32768];
    strcpy_s(copy, sizeof(copy), text);
    MagContentType type = ed.project.entries[asset].type;
    mag_project = ed.project;
    if (type == MAG_CONTENT_ITEM) {
        static MagItemData d;
        if (!MagParseItem(copy, ed.project.entries[asset].file, &d)) return EdFail(MagItemError());
        return true;
    }
    if (type == MAG_CONTENT_TEMPLATE) return EdTemplateValidate(asset, text);
    if (type == MAG_CONTENT_CHARACTER) {
        static MnCharacter ch;
        memset(&ch, 0, sizeof(ch));
        if (!MnParseCharacter(copy, &ch)) return EdFail(mag_narrative_error[0] ? mag_narrative_error : "Karakter dosyası geçersiz.");
        return true;
    }
    return EdFail("Bu tablo değil.");
}
// Alanin yeni metni: ilk satir degisir (bos deger siler), yoksa sona eklenir.
static bool EdDbSet(int asset, const char* key, const char* value) {
    int t = EdDbTableOf(asset);
    if (t < 0) return EdFail("Bu içerik tabloda değil.");
    const bool words = ed.project.entries[asset].type == MAG_CONTENT_ITEM && (!strcmp(key, "name") || !strcmp(key, "description")); // metinde # serbest
    if (strchr(value, '\n') || (!words && strchr(value, '#'))) return EdFail("Değer tek satır olmalı (# olmaz).");
    static char text[32768], next[32768];
    if (!EdDbRead(asset, text, sizeof(text))) return EdFail("Dosya okunamadı.");
    char sep = ed_db_tables[t].separator;
    const char* nl = strstr(text, "\r\n") ? "\r\n" : "\n";
    size_t at = 0;
    bool done = false;
    next[0] = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        char line[512], k[48];
        const char* v;
        bool hit = false;
        if (n < sizeof(line)) {
            memcpy(line, p, n);
            line[n] = 0;
            hit = !done && line[0] != '#' && EdDbSplit(line, sep, k, sizeof(k), &v) && !strcmp(k, key);
        }
        if (hit) {
            done = true;
            if (value[0]) at += (size_t)snprintf(next + at, sizeof(next) - at, "%s%c%s%s", key, sep, value, nl);
        } else
            at += (size_t)snprintf(next + at, sizeof(next) - at, "%.*s%s", (int)(n && p[n - 1] == '\r' ? n - 1 : n), p, end ? nl : "");
        if (at >= sizeof(next)) return EdFail("Dosya çok uzun.");
        if (!end) break;
        p = end + 1;
    }
    if (!done && value[0]) {
        if (at && next[at - 1] != '\n') at += (size_t)snprintf(next + at, sizeof(next) - at, "%s", nl);
        snprintf(next + at, sizeof(next) - at, "%s%c%s%s", key, sep, value, nl);
    }
    if (!strcmp(next, text)) return true;
    if (!EdDbValidate(asset, next)) return false;
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdWriteText(path, next)) return EdFail("Dosya yazılamadı.");
    return true;
}
// Toplu: secili satirlarin bir alanina ayni deger. Donus: degisen sayisi (ilk hatada durur, -1).
static int EdDbSetMany(const int* assets, int n, const char* key, const char* value) {
    int changed = 0;
    for (int i = 0; i < n; ++i) {
        char before[512];
        EdDbGet(assets[i], key, before, sizeof(before));
        if (!EdDbSet(assets[i], key, value)) {
            char m[300];
            snprintf(m, sizeof(m), "%s: %.240s", ed.project.entries[assets[i]].id, ed.error);
            EdFail(m);
            return -1;
        }
        changed += strcmp(before, value) != 0;
    }
    return changed;
}
// Yeni satir: esya ve karakter EdNewContent, sablon bos yaratik.
static int EdDbNew(int table, const char* name) {
    if (table == ED_DB_TEMPLATES)
        return EdAddContent(MAG_CONTENT_TEMPLATE, name, "MAG_TEMPLATE 1\nkind enemy\nmax_health 3\ndamage 1\nspeed 120\n");
    return EdNewContent(ed_db_tables[table].type, name);
}
