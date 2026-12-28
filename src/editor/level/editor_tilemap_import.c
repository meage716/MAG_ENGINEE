// Tilemap icin Tiled (.tmx) ve LDtk (.ldtk) iceri alma (Asama 25.3b). Kaynak harita ara bir yapiya okunur, sonra projeye
// uc icerik yazilir: tileset gorseli (image.<ad>), tileset (tileset.<ad>, tilesets/<ad>.mag) ve tilemap dosyasi
// (tilemaps/<ad>.mag). EdAttachTiles bir odaya "tiles" kaydini ekler.
//
// Tiled: ortogonal, sonlu harita; tek tileset (icinde ya da harici .tsx); veri csv, base64 ya da base64+zlib. Hucre
// ozellikleri tile property'lerinden: solid / hide / ladder (bool), floor / trigger (metin); tile animasyonu canli hucre
// olur. Katman: visible="0" gizli, parallaxx paralaks, property "above" (bool) on plan.
// LDtk: ilk seviye; Tiles ve AutoLayer katmanlari, IntGrid degerleri (>0) gizli carpisma katmani olur. Tileset enum
// etiketleri Solid / Hide / Ladder, ozel veri satirlari "floor ad" / "trigger ad". Katman adi Above, Front ya da Roof ile
// basliyorsa on plan. LDtk ustteki katmani once yazar: sira ters cevrilir.

#define ED_TI_LAYERS 8
#define ED_TI_COLLISION 1023 // IntGrid carpisma hucresi (gorselde yok, cizilmez)
typedef struct {
    int columns, rows, tile_w, tile_h;
    wchar_t image[1024];
    int layer_count;
    struct {
        char name[32];
        bool above, hidden;
        int parallax;
        short* cells;
    } layers[ED_TI_LAYERS];
    u8 flags[1024]; // 1 solid, 2 hide, 4 ladder
    char floor[1024][24], trigger[1024][24];
    struct {
        short tile, count, frames[16];
        int ms;
    } anims[64];
    int anim_count;
} EdTileImport;
static EdTileImport ed_ti;
static char ed_ti_file[256]; // son iceri alinan tilemap dosyasi

static void EdTiReset(void) {
    for (int i = 0; i < ed_ti.layer_count; ++i) free(ed_ti.layers[i].cells);
    memset(&ed_ti, 0, sizeof(ed_ti));
}
static bool EdTiLayer(const char* name, bool above, bool hidden, int parallax) {
    if (ed_ti.layer_count == ED_TI_LAYERS) return EdFail("En çok 8 katman içeri alınır.");
    if (ed_ti.columns < 1 || ed_ti.rows < 1 || ed_ti.columns > 512 || ed_ti.rows > 512)
        return EdFail("Harita 1..512 x 1..512 hücre olmalı.");
    int k = ed_ti.layer_count++;
    char clean[32] = "";
    int n = 0;
    for (const char* c = name; *c && n < 31; ++c)
        clean[n++] = (char)(((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9')) ? *c : '_');
    if (!n) sprintf_s(clean, sizeof(clean), "layer%d", k);
    for (int i = 0; i < k; ++i)
        if (!strcmp(ed_ti.layers[i].name, clean)) sprintf_s(clean + (n > 26 ? 26 : n), 6, "_%d", k);
    strcpy_s(ed_ti.layers[k].name, 32, clean);
    ed_ti.layers[k].above = above;
    ed_ti.layers[k].hidden = hidden;
    ed_ti.layers[k].parallax = parallax < 0 ? 0 : parallax > 200 ? 200 : parallax;
    ed_ti.layers[k].cells = malloc((size_t)ed_ti.columns * (size_t)ed_ti.rows * sizeof(short));
    if (!ed_ti.layers[k].cells) return EdFail("Bellek yetmedi.");
    for (int i = 0; i < ed_ti.columns * ed_ti.rows; ++i) ed_ti.layers[k].cells[i] = -1;
    return true;
}
static char* EdTiReadFile(const wchar_t* path, size_t* size) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return NULL;
    _fseeki64(f, 0, SEEK_END);
    long long n = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    char* text = n >= 0 && n < (64ll << 20) ? malloc((size_t)n + 1) : NULL;
    if (text && fread(text, 1, (size_t)n, f) != (size_t)n) {
        free(text);
        text = NULL;
    }
    fclose(f);
    if (text) {
        text[n] = 0;
        if (size) *size = (size_t)n;
    }
    return text;
}
// Kaynak dosyanin klasorune gore yol (UTF-8 goreli yol).
static bool EdTiRelative(const wchar_t* from_file, const char* relative, wchar_t* out, size_t cap) {
    wchar_t rel[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, relative, -1, rel, 1024)) return false;
    for (wchar_t* c = rel; *c; ++c)
        if (*c == L'/') *c = L'\\';
    wcscpy_s(out, cap, from_file);
    wchar_t* slash = wcsrchr(out, L'\\');
    if (slash)
        slash[1] = 0;
    else
        out[0] = 0;
    wchar_t joined[2048];
    swprintf_s(joined, 2048, L"%ls%ls", out, rel);
    return GetFullPathNameW(joined, (DWORD)cap, out, NULL) > 0;
}
static void EdTiCellProps(int tile, const char* key, const char* value) {
    if (tile < 0 || tile >= 1024) return;
    bool on = !_stricmp(value, "true") || !strcmp(value, "1");
    if (!_stricmp(key, "solid") && on) ed_ti.flags[tile] |= 1;
    if (!_stricmp(key, "hide") && on) ed_ti.flags[tile] |= 2;
    if (!_stricmp(key, "ladder") && on) ed_ti.flags[tile] |= 4;
    if (!_stricmp(key, "floor") && EdContentName(value)) strcpy_s(ed_ti.floor[tile], 24, value);
    if (!_stricmp(key, "trigger") && EdContentName(value)) strcpy_s(ed_ti.trigger[tile], 24, value);
}

// --- Tiled ---------------------------------------------------------------------------------------------------------------

// "<tag" etiketinin baslangici ([from, end) icinde; end NULL ise metin sonu).
static const char* EdXmlFind(const char* from, const char* end, const char* tag) {
    size_t n = strlen(tag);
    for (const char* p = strstr(from, "<"); p && (!end || p < end); p = strstr(p + 1, "<"))
        if (!strncmp(p + 1, tag, n) &&
            (p[n + 1] == ' ' || p[n + 1] == '>' || p[n + 1] == '/' || p[n + 1] == '\t' || p[n + 1] == '\r' || p[n + 1] == '\n'))
            return p;
    return NULL;
}
// Etiketin (ilk '>'e kadar) ozniteligi.
static bool EdXmlAttr(const char* tag, const char* attr, char* out, size_t cap) {
    const char* close = strchr(tag, '>');
    size_t n = strlen(attr);
    for (const char* p = tag; p && (!close || p < close); ++p) {
        p = strstr(p, attr);
        if (!p || (close && p > close)) break;
        if ((p[-1] == ' ' || p[-1] == '\t' || p[-1] == '\n' || p[-1] == '\r') && p[n] == '=' &&
            (p[n + 1] == '"' || p[n + 1] == '\'')) {
            char quote = p[n + 1];
            const char* v = p + n + 2;
            const char* e = strchr(v, quote);
            if (!e || (size_t)(e - v) >= cap) return false;
            memcpy(out, v, (size_t)(e - v));
            out[e - v] = 0;
            return true;
        }
    }
    return false;
}
static int EdXmlInt(const char* tag, const char* attr, int fallback) {
    char v[32];
    return EdXmlAttr(tag, attr, v, sizeof(v)) ? atoi(v) : fallback;
}
static bool EdXmlClosed(const char* tag) {
    const char* close = strchr(tag, '>');
    return close && close > tag && close[-1] == '/';
}
static int EdB64(char c) {
    return c >= 'A' && c <= 'Z'   ? c - 'A'
           : c >= 'a' && c <= 'z' ? c - 'a' + 26
           : c >= '0' && c <= '9' ? c - '0' + 52
           : c == '+'             ? 62
           : c == '/'             ? 63
                                  : -1;
}
static size_t EdBase64(const char* in, const char* end, unsigned char* out, size_t cap) {
    size_t n = 0;
    int bits = 0, value = 0;
    for (const char* p = in; p < end; ++p) {
        int v = EdB64(*p);
        if (v < 0) continue;
        value = (value << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (n < cap) out[n] = (unsigned char)((value >> bits) & 255);
            ++n;
        }
    }
    return n;
}
// Tileset govdesi: hucre olcusu, gorsel, ozellikler, animasyonlar. dir_file: goreli yollarin dosyasi.
static bool EdTiTiledSet(const char* set, const wchar_t* dir_file) {
    ed_ti.tile_w = EdXmlInt(set, "tilewidth", ed_ti.tile_w);
    ed_ti.tile_h = EdXmlInt(set, "tileheight", ed_ti.tile_h);
    if (EdXmlInt(set, "margin", 0) || EdXmlInt(set, "spacing", 0))
        return EdFail("Tiled: margin/spacing'li tileset desteklenmiyor.");
    const char* image = EdXmlFind(set, NULL, "image");
    char source[512];
    if (!image || !EdXmlAttr(image, "source", source, sizeof(source)) || !EdTiRelative(dir_file, source, ed_ti.image, 1024))
        return EdFail("Tiled: tileset görseli yok (image source).");
    for (const char* t = EdXmlFind(set, NULL, "tile"); t; t = EdXmlFind(t + 1, NULL, "tile")) {
        int id = EdXmlInt(t, "id", -1);
        if (id < 0 || id >= 1024 || EdXmlClosed(t)) continue;
        const char* end = strstr(t, "</tile>");
        if (!end) break;
        for (const char* p = EdXmlFind(t, end, "property"); p; p = EdXmlFind(p + 1, end, "property")) {
            char key[32], value[64];
            if (EdXmlAttr(p, "name", key, sizeof(key)) && EdXmlAttr(p, "value", value, sizeof(value)))
                EdTiCellProps(id, key, value);
        }
        const char* frame = EdXmlFind(t, end, "frame");
        if (frame && ed_ti.anim_count < 64) {
            int a = ed_ti.anim_count++;
            ed_ti.anims[a].tile = (short)id;
            ed_ti.anims[a].ms = EdXmlInt(frame, "duration", 100);
            for (; frame && ed_ti.anims[a].count < 16; frame = EdXmlFind(frame + 1, end, "frame"))
                ed_ti.anims[a].frames[ed_ti.anims[a].count++] = (short)EdXmlInt(frame, "tileid", 0);
        }
    }
    return true;
}
static bool EdTiTiled(const wchar_t* path, char* text) {
    const char* map = EdXmlFind(text, NULL, "map");
    char v[64];
    if (!map) return EdFail("Tiled: <map> yok.");
    if (EdXmlAttr(map, "orientation", v, sizeof(v)) && strcmp(v, "orthogonal")) return EdFail("Tiled: yalnız ortogonal harita.");
    if (EdXmlInt(map, "infinite", 0))
        return EdFail("Tiled: sonsuz harita desteklenmiyor (Map > Map Properties > Infinite kapalı).");
    ed_ti.columns = EdXmlInt(map, "width", 0);
    ed_ti.rows = EdXmlInt(map, "height", 0);
    ed_ti.tile_w = EdXmlInt(map, "tilewidth", 0);
    ed_ti.tile_h = EdXmlInt(map, "tileheight", 0);
    const char* set = EdXmlFind(map, NULL, "tileset");
    if (!set) return EdFail("Tiled: tileset yok.");
    if (EdXmlFind(set + 1, NULL, "tileset")) return EdFail("Tiled: haritada tek tileset olmalı.");
    int first = EdXmlInt(set, "firstgid", 1);
    char source[512];
    if (EdXmlAttr(set, "source", source, sizeof(source))) { // harici .tsx
        wchar_t tsx[1024];
        char* body = EdTiRelative(path, source, tsx, 1024) ? EdTiReadFile(tsx, NULL) : NULL;
        if (!body) return EdFail("Tiled: harici tileset (.tsx) okunamadı.");
        const char* inner = EdXmlFind(body, NULL, "tileset");
        bool ok = inner && EdTiTiledSet(inner, tsx);
        free(body);
        if (!ok) return ed.error[0] ? false : EdFail("Tiled: .tsx bozuk.");
    } else if (!EdTiTiledSet(set, path))
        return false;
    if (ed_ti.tile_w < 1 || ed_ti.tile_h < 1) return EdFail("Tiled: hücre ölçüsü yok.");
    size_t cells = (size_t)ed_ti.columns * (size_t)ed_ti.rows;
    for (const char* layer = EdXmlFind(map, NULL, "layer"); layer; layer = EdXmlFind(layer + 1, NULL, "layer")) {
        char name[64] = "layer";
        EdXmlAttr(layer, "name", name, sizeof(name));
        if (EdXmlInt(layer, "width", ed_ti.columns) != ed_ti.columns || EdXmlInt(layer, "height", ed_ti.rows) != ed_ti.rows)
            return EdFail("Tiled: katman haritayla aynı boyda olmalı.");
        const char* end = strstr(layer, "</layer>");
        const char* data = EdXmlFind(layer, end, "data");
        if (!end || !data) return EdFail("Tiled: katman verisi yok.");
        bool above = false, hidden = EdXmlAttr(layer, "visible", v, sizeof(v)) && !strcmp(v, "0");
        for (const char* p = EdXmlFind(layer, data, "property"); p; p = EdXmlFind(p + 1, data, "property")) {
            char key[32], value[16];
            if (EdXmlAttr(p, "name", key, sizeof(key)) && EdXmlAttr(p, "value", value, sizeof(value)) && !_stricmp(key, "above"))
                above = !_stricmp(value, "true");
        }
        int parallax = EdXmlAttr(layer, "parallaxx", v, sizeof(v)) ? (int)(atof(v) * 100.0 + 0.5) : 100;
        if (!EdTiLayer(name, above, hidden, parallax)) return false;
        short* out = ed_ti.layers[ed_ti.layer_count - 1].cells;
        char encoding[16] = "", compression[16] = "";
        EdXmlAttr(data, "encoding", encoding, sizeof(encoding));
        EdXmlAttr(data, "compression", compression, sizeof(compression));
        const char* body = strchr(data, '>') + 1;
        const char* stop = strstr(body, "</data>");
        if (!stop) return EdFail("Tiled: </data> yok.");
        unsigned* gids = calloc(cells, sizeof(unsigned));
        if (!gids) return EdFail("Bellek yetmedi.");
        bool ok = true;
        if (!strcmp(encoding, "csv")) {
            size_t k = 0;
            for (const char* p = body; p < stop && k < cells;) {
                while (p < stop && (*p < '0' || *p > '9')) ++p;
                if (p >= stop) break;
                gids[k++] = (unsigned)strtoul(p, (char**)&p, 10);
            }
            ok = k == cells;
        } else if (!strcmp(encoding, "base64")) {
            size_t raw = (size_t)(stop - body);
            unsigned char* bytes = malloc(raw + 4);
            size_t n = bytes ? EdBase64(body, stop, bytes, raw + 4) : 0;
            if (!compression[0])
                ok = bytes && n == cells * 4 && (memcpy(gids, bytes, cells * 4), true);
            else if (!strcmp(compression, "zlib"))
                ok = bytes && AseInflate(bytes, n, (unsigned char*)gids, cells * 4);
            else
                ok = EdFail("Tiled: yalnız zlib sıkıştırma (gzip/zstd değil).");
            free(bytes);
        } else
            ok = EdFail("Tiled: veri csv ya da base64 olmalı.");
        for (size_t k = 0; ok && k < cells; ++k) {
            unsigned gid = gids[k] & 0x1FFFFFFFu; // cevirme bitleri atilir
            if (!gid) continue;
            if (gid < (unsigned)first || gid - (unsigned)first >= 1024) {
                ok = EdFail("Tiled: hücre tileset dışında (en çok 1024 hücre).");
                break;
            }
            out[k] = (short)(gid - (unsigned)first);
        }
        free(gids);
        if (!ok) return ed.error[0] ? false : EdFail("Tiled: katman verisi bozuk.");
    }
    return ed_ti.layer_count > 0 || EdFail("Tiled: haritada katman yok.");
}

// --- LDtk (kucuk JSON okuyucu) -------------------------------------------------------------------------------------------

typedef struct {
    char type; // n null, b bool, d sayi, s metin, a dizi, o nesne
    int first, next, count;
    const char* start;
    double number;
} EdJson;
static EdJson* ed_json;
static int ed_json_count, ed_json_cap;
static const char* ed_json_p;
static int EdJsonNode(char type) {
    if (ed_json_count == ed_json_cap) {
        int cap = ed_json_cap ? ed_json_cap * 2 : 4096;
        EdJson* grown = realloc(ed_json, (size_t)cap * sizeof(EdJson));
        if (!grown) return -1;
        ed_json = grown;
        ed_json_cap = cap;
    }
    EdJson* j = &ed_json[ed_json_count];
    memset(j, 0, sizeof(*j));
    j->type = type;
    j->first = j->next = -1;
    j->start = ed_json_p;
    return ed_json_count++;
}
static void EdJsonSpace(void) {
    while (*ed_json_p == ' ' || *ed_json_p == '\t' || *ed_json_p == '\r' || *ed_json_p == '\n') ++ed_json_p;
}
static int EdJsonValue(int depth);
static int EdJsonString(void) {
    int node = EdJsonNode('s');
    if (node < 0) return -1;
    ++ed_json_p;
    while (*ed_json_p && *ed_json_p != '"') ed_json_p += *ed_json_p == '\\' && ed_json_p[1] ? 2 : 1;
    if (*ed_json_p != '"') return -1;
    ++ed_json_p;
    return node;
}
static int EdJsonValue(int depth) {
    if (depth > 64) return -1;
    EdJsonSpace();
    char c = *ed_json_p;
    if (c == '"') return EdJsonString();
    if (c == '{' || c == '[') {
        int node = EdJsonNode(c == '{' ? 'o' : 'a'), last = -1;
        if (node < 0) return -1;
        ++ed_json_p;
        EdJsonSpace();
        char close = c == '{' ? '}' : ']';
        if (*ed_json_p == close) {
            ++ed_json_p;
            return node;
        }
        for (;;) {
            int item;
            if (c == '{') { // anahtar ve deger art arda: deger anahtarin next'i
                EdJsonSpace();
                if (*ed_json_p != '"') return -1;
                item = EdJsonString();
                EdJsonSpace();
                if (item < 0 || *ed_json_p != ':') return -1;
                ++ed_json_p;
                int value = EdJsonValue(depth + 1);
                if (value < 0) return -1;
                ed_json[item].next = value;
                if (last < 0)
                    ed_json[node].first = item;
                else
                    ed_json[last].next = item;
                last = value;
            } else {
                item = EdJsonValue(depth + 1);
                if (item < 0) return -1;
                if (last < 0)
                    ed_json[node].first = item;
                else
                    ed_json[last].next = item;
                last = item;
            }
            ++ed_json[node].count;
            EdJsonSpace();
            if (*ed_json_p == ',') {
                ++ed_json_p;
                continue;
            }
            if (*ed_json_p == close) {
                ++ed_json_p;
                return node;
            }
            return -1;
        }
    }
    if (!strncmp(ed_json_p, "true", 4) || !strncmp(ed_json_p, "false", 5)) {
        int node = EdJsonNode('b');
        if (node >= 0) ed_json[node].number = *ed_json_p == 't';
        ed_json_p += *ed_json_p == 't' ? 4 : 5;
        return node;
    }
    if (!strncmp(ed_json_p, "null", 4)) {
        int node = EdJsonNode('n');
        ed_json_p += 4;
        return node;
    }
    char* end = NULL;
    double v = strtod(ed_json_p, &end);
    if (end == ed_json_p) return -1;
    int node = EdJsonNode('d');
    if (node >= 0) ed_json[node].number = v;
    ed_json_p = end;
    return node;
}
// Nesnenin anahtari (yoksa -1).
static int EdJsonGet(int object, const char* key) {
    if (object < 0 || ed_json[object].type != 'o') return -1;
    size_t n = strlen(key);
    for (int k = ed_json[object].first; k >= 0; k = ed_json[ed_json[k].next].next) {
        const char* s = ed_json[k].start + 1;
        if (!strncmp(s, key, n) && s[n] == '"') return ed_json[k].next;
        if (ed_json[k].next < 0) break;
    }
    return -1;
}
static int EdJsonAt(int array, int index) {
    if (array < 0 || ed_json[array].type != 'a') return -1;
    int k = ed_json[array].first;
    for (int i = 0; k >= 0 && i < index; ++i) k = ed_json[k].next;
    return k;
}
static double EdJsonNumber(int node, double fallback) {
    return node >= 0 && (ed_json[node].type == 'd' || ed_json[node].type == 'b') ? ed_json[node].number : fallback;
}
static bool EdJsonText(int node, char* out, size_t cap) {
    if (node < 0 || ed_json[node].type != 's') return false;
    size_t n = 0;
    for (const char* p = ed_json[node].start + 1; *p && *p != '"'; ++p) {
        char c = *p;
        if (c == '\\') {
            ++p;
            c = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p == 'u' ? '?' : *p;
            if (*p == 'u') p += 4;
        }
        if (n + 1 >= cap) return false;
        out[n++] = c;
    }
    out[n] = 0;
    return true;
}
static bool EdTiLdtk(const wchar_t* path, char* text) {
    ed_json_count = 0;
    ed_json_p = text;
    int root = EdJsonValue(0);
    if (root < 0 || ed_json[root].type != 'o') return EdFail("LDtk: JSON okunamadı.");
    int level = EdJsonAt(EdJsonGet(root, "levels"), 0);
    int layers = EdJsonGet(level, "layerInstances");
    if (level < 0 || layers < 0) return EdFail("LDtk: seviye ya da katman yok (harici seviye dosyaları desteklenmiyor).");
    // Tileset: tile katmanlarinin ortak tileset'i.
    int set_uid = -1, grid = 0;
    for (int i = 0; i < ed_json[layers].count; ++i) {
        int l = EdJsonAt(layers, i);
        int uid = (int)EdJsonNumber(EdJsonGet(l, "__tilesetDefUid"), -1);
        int g = (int)EdJsonNumber(EdJsonGet(l, "__gridSize"), 0);
        if (grid && g && g != grid) return EdFail("LDtk: katmanların hücre boyu aynı olmalı.");
        if (g) grid = g;
        if (uid >= 0) {
            if (set_uid >= 0 && uid != set_uid) return EdFail("LDtk: tek tileset desteklenir.");
            set_uid = uid;
        }
        if (!ed_ti.columns) {
            ed_ti.columns = (int)EdJsonNumber(EdJsonGet(l, "__cWid"), 0);
            ed_ti.rows = (int)EdJsonNumber(EdJsonGet(l, "__cHei"), 0);
        }
    }
    if (set_uid < 0 || grid < 1) return EdFail("LDtk: tile katmanı ya da tileset yok.");
    int sets = EdJsonGet(EdJsonGet(root, "defs"), "tilesets"), set = -1;
    for (int i = 0; sets >= 0 && i < ed_json[sets].count; ++i)
        if ((int)EdJsonNumber(EdJsonGet(EdJsonAt(sets, i), "uid"), -2) == set_uid) set = EdJsonAt(sets, i);
    char rel[512];
    if (set < 0 || !EdJsonText(EdJsonGet(set, "relPath"), rel, sizeof(rel)) || !EdTiRelative(path, rel, ed_ti.image, 1024))
        return EdFail("LDtk: tileset görseli (relPath) yok.");
    ed_ti.tile_w = ed_ti.tile_h = (int)EdJsonNumber(EdJsonGet(set, "tileGridSize"), grid);
    if ((int)EdJsonNumber(EdJsonGet(set, "padding"), 0) || (int)EdJsonNumber(EdJsonGet(set, "spacing"), 0))
        return EdFail("LDtk: padding/spacing'li tileset desteklenmiyor.");
    int tags = EdJsonGet(set, "enumTags");
    for (int i = 0; tags >= 0 && i < ed_json[tags].count; ++i) {
        int tag = EdJsonAt(tags, i), ids = EdJsonGet(tag, "tileIds");
        char value[32];
        if (!EdJsonText(EdJsonGet(tag, "enumValueId"), value, sizeof(value))) continue;
        for (int k = 0; ids >= 0 && k < ed_json[ids].count; ++k)
            EdTiCellProps((int)EdJsonNumber(EdJsonAt(ids, k), -1), value, "true");
    }
    int custom = EdJsonGet(set, "customData");
    for (int i = 0; custom >= 0 && i < ed_json[custom].count; ++i) {
        int item = EdJsonAt(custom, i), id = (int)EdJsonNumber(EdJsonGet(item, "tileId"), -1);
        char data[256];
        if (!EdJsonText(EdJsonGet(item, "data"), data, sizeof(data))) continue;
        char* context = NULL;
        for (char* line = strtok_s(data, "\n", &context); line; line = strtok_s(NULL, "\n", &context)) {
            char key[24] = "", value[24] = "";
            if (sscanf_s(line, "%23s %23s", key, (unsigned)sizeof(key), value, (unsigned)sizeof(value)) == 2)
                EdTiCellProps(id, key, value);
        }
    }
    // Katmanlar: LDtk ustteki katmani once yazar.
    for (int i = ed_json[layers].count - 1; i >= 0; --i) {
        int l = EdJsonAt(layers, i);
        char type[24] = "", name[64] = "layer";
        EdJsonText(EdJsonGet(l, "__type"), type, sizeof(type));
        EdJsonText(EdJsonGet(l, "__identifier"), name, sizeof(name));
        bool visible = EdJsonNumber(EdJsonGet(l, "visible"), 1) != 0;
        bool above = !_strnicmp(name, "above", 5) || !_strnicmp(name, "front", 5) || !_strnicmp(name, "roof", 4);
        int tiles = EdJsonGet(l, !strcmp(type, "Tiles") ? "gridTiles" : "autoLayerTiles");
        if (!strcmp(type, "Entities")) continue;
        if (tiles >= 0 && ed_json[tiles].count) {
            if (!EdTiLayer(name, above, !visible, 100)) return false;
            short* out = ed_ti.layers[ed_ti.layer_count - 1].cells;
            for (int k = 0; k < ed_json[tiles].count; ++k) {
                int t = EdJsonAt(tiles, k), px = EdJsonGet(t, "px");
                int x = (int)EdJsonNumber(EdJsonAt(px, 0), -1) / grid, y = (int)EdJsonNumber(EdJsonAt(px, 1), -1) / grid,
                    id = (int)EdJsonNumber(EdJsonGet(t, "t"), -1);
                if (x >= 0 && y >= 0 && x < ed_ti.columns && y < ed_ti.rows && id >= 0 && id < 1024)
                    out[y * ed_ti.columns + x] = (short)id;
            }
        }
        int grid_csv = EdJsonGet(l, "intGridCsv");
        if (!strcmp(type, "IntGrid") && grid_csv >= 0) { // carpisma: gizli katman
            char collision[40];
            sprintf_s(collision, sizeof(collision), "%.30s_collision", name);
            if (!EdTiLayer(collision, false, true, 100)) return false;
            short* out = ed_ti.layers[ed_ti.layer_count - 1].cells;
            for (int k = 0; k < ed_json[grid_csv].count && k < ed_ti.columns * ed_ti.rows; ++k)
                if (EdJsonNumber(EdJsonAt(grid_csv, k), 0) > 0) out[k] = ED_TI_COLLISION;
            ed_ti.flags[ED_TI_COLLISION] |= 1;
        }
    }
    return ed_ti.layer_count > 0 || EdFail("LDtk: tile katmanı yok.");
}

// --- Projeye yazma -------------------------------------------------------------------------------------------------------

static void EdTiList(char* out, size_t cap, size_t* at, const char* record, u8 bit, char (*named)[24], const char* name) {
    char line[8192];
    int n = sprintf_s(line, sizeof(line), "%s", record);
    if (name) n += sprintf_s(line + n, sizeof(line) - n, " %s", name);
    int count = 0;
    for (int t = 0; t < 1024 && n < (int)sizeof(line) - 8; ++t) {
        bool hit = named ? !strcmp(named[t], name) : (ed_ti.flags[t] & bit) != 0;
        if (hit) {
            n += sprintf_s(line + n, sizeof(line) - n, " %d", t);
            ++count;
        }
    }
    if (count && *at + (size_t)n + 2 < cap) *at += (size_t)sprintf_s(out + *at, cap - *at, "%s\n", line);
}
// Kaynak harita (.tmx ya da .ldtk) -> image.<ad>, tileset.<ad>, tilemaps/<ad>.mag. Donus: basari; dosya ed_ti_file.
static bool EdImportTilemap(const wchar_t* source, const char* name) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    if (!ed_manifest_path[0]) return EdFail("Önce bir proje aç.");
    if (!EdContentName(name)) return EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
    char ref[96];
    sprintf_s(ref, sizeof(ref), "@tileset.%s", name);
    if (EdFindAsset(ref) >= 0) return EdFail("Bu adla tileset zaten var.");
    EdTiReset();
    char* text = EdTiReadFile(source, NULL);
    if (!text) return EdFail("Harita dosyası okunamadı.");
    const wchar_t* dot = wcsrchr(source, L'.');
    bool ok = dot && !_wcsicmp(dot, L".tmx")    ? EdTiTiled(source, text)
              : dot && !_wcsicmp(dot, L".ldtk") ? EdTiLdtk(source, text)
                                                : EdFail("Yalnız Tiled (.tmx) ve LDtk (.ldtk).");
    free(text);
    if (!ok) {
        EdTiReset();
        return false;
    }
    // Tileset metni.
    static char set[65536];
    size_t at =
        (size_t)sprintf_s(set, sizeof(set), "MAG_TILESET 1\n# İçeri alındı: %s\nimage @image.%s\ncell %d %d\nsize %d %d\n",
                          dot[1] == 't' ? "Tiled" : "LDtk", name, ed_ti.tile_w, ed_ti.tile_h, ed_ti.tile_w, ed_ti.tile_h);
    EdTiList(set, sizeof(set), &at, "solid", 1, NULL, NULL);
    EdTiList(set, sizeof(set), &at, "hide", 2, NULL, NULL);
    EdTiList(set, sizeof(set), &at, "ladder", 4, NULL, NULL);
    char seen[64][24];
    int seen_count = 0;
    for (int kind = 0; kind < 2; ++kind) {
        seen_count = 0;
        for (int t = 0; t < 1024; ++t) {
            const char* n = kind ? ed_ti.trigger[t] : ed_ti.floor[t];
            bool known = !n[0];
            for (int k = 0; !known && k < seen_count; ++k) known = !strcmp(seen[k], n);
            if (known || seen_count == 16) continue;
            strcpy_s(seen[seen_count++], 24, n);
            EdTiList(set, sizeof(set), &at, kind ? "trigger" : "floor", 0, kind ? ed_ti.trigger : ed_ti.floor, n);
        }
    }
    for (int a = 0; a < ed_ti.anim_count && at + 128 < sizeof(set); ++a) {
        at += (size_t)sprintf_s(set + at, sizeof(set) - at, "anim %d %d", ed_ti.anims[a].tile,
                                ed_ti.anims[a].ms < 16 ? 16 : ed_ti.anims[a].ms);
        for (int f = 0; f < ed_ti.anims[a].count; ++f)
            at += (size_t)sprintf_s(set + at, sizeof(set) - at, " %d", ed_ti.anims[a].frames[f]);
        at += (size_t)sprintf_s(set + at, sizeof(set) - at, "\n");
    }
    // Tilemap metni.
    size_t cap = (size_t)ed_ti.layer_count * (size_t)ed_ti.rows * ((size_t)ed_ti.columns * 6 + 16) + 4096;
    char* map = malloc(cap);
    if (!map) {
        EdTiReset();
        return EdFail("Bellek yetmedi.");
    }
    size_t m = (size_t)sprintf_s(map, cap, "MAG_TILEMAP 1\ntileset @tileset.%s\ngrid %d %d\n", name, ed_ti.columns, ed_ti.rows);
    for (int i = 0; i < ed_ti.layer_count; ++i) {
        m += (size_t)sprintf_s(map + m, cap - m, "layer %s%s%s", ed_ti.layers[i].name, ed_ti.layers[i].above ? " above" : "",
                               ed_ti.layers[i].hidden ? " hidden" : "");
        if (ed_ti.layers[i].parallax != 100) m += (size_t)sprintf_s(map + m, cap - m, " parallax %d", ed_ti.layers[i].parallax);
        m += (size_t)sprintf_s(map + m, cap - m, "\n");
        for (int r = 0; r < ed_ti.rows; ++r) {
            bool any = false;
            for (int c = 0; c < ed_ti.columns && !any; ++c) any = ed_ti.layers[i].cells[r * ed_ti.columns + c] >= 0;
            if (!any) continue;
            m += (size_t)sprintf_s(map + m, cap - m, "row %d", r);
            for (int c = 0; c < ed_ti.columns; ++c) {
                int t = ed_ti.layers[i].cells[r * ed_ti.columns + c];
                m += t < 0 ? (size_t)sprintf_s(map + m, cap - m, " .") : (size_t)sprintf_s(map + m, cap - m, " %d", t);
            }
            m += (size_t)sprintf_s(map + m, cap - m, "\n");
        }
    }
    // Projeye: gorsel, tileset, tilemap dosyasi (her biri gunluge girer; tek Geri al adimi).
    char id[96], file[96];
    bool done = EdImportImage(ed_ti.image, name) >= 0;
    sprintf_s(id, sizeof(id), "tileset.%s", name);
    sprintf_s(file, sizeof(file), "tilesets/%s.mag", name);
    done = done && EdRegisterContent(MAG_CONTENT_TILESET, id, file, set, NULL) >= 0;
    wchar_t path[1024];
    sprintf_s(ed_ti_file, sizeof(ed_ti_file), "tilemaps/%s.mag", name);
    if (done) {
        done = MagEditorAssetPath(ed_ti_file, path, 1024);
        if (done) EdMakeDirs(path);
        done = done && EdWriteText(path, map);
        if (!done) EdFail("Tilemap dosyası yazılamadı.");
    }
    free(map);
    EdTiReset();
    ++ed_revision;
    return done;
}
// Odaya "tiles dosya" kaydi: varsa degisir, yoksa eklenir. Acik oda belgesiyse belgeye (Geri al adimi) yazilir ve kaydedilir.
static bool EdAttachTiles(int room, const char* file) {
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM) return EdFail("Bir oda seç.");
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    char line[300];
    sprintf_s(line, sizeof(line), "tiles %s", file);
    if (ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) {
        char extras[ED_EXTRAS_BYTES] = "";
        size_t at = 0;
        for (const char* p = ed.extras; *p;) {
            const char* end = strchr(p, '\n');
            size_t n = end ? (size_t)(end - p) : strlen(p);
            if (!(n >= 6 && !strncmp(p, "tiles ", 6)) && at + n + 2 < sizeof(extras)) {
                memcpy(extras + at, p, n);
                at += n;
                extras[at++] = '\n';
                extras[at] = 0;
            }
            p = end ? end + 1 : p + n;
        }
        if (at + strlen(line) + 2 >= sizeof(extras)) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
        sprintf_s(extras + at, sizeof(extras) - at, "%s\n", line);
        return EdCommitExtras(extras) && EdSave();
    }
    static char text[ED_TEXT_BYTES], next[(ED_TEXT_BYTES + 256)];
    if (!EdRoomRead(room, text, sizeof(text)))
        return EdFail("Oda okunamadı.");
    size_t at = 0;
    next[0] = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (!(n >= 6 && !strncmp(p, "tiles ", 6)) && at + n + 2 < sizeof(next)) {
            memcpy(next + at, p, n);
            at += n;
            next[at++] = '\n';
            next[at] = 0;
        }
        p = end ? end + 1 : p + n;
    }
    sprintf_s(next + at, sizeof(next) - at, "%s\n", line);
    return EdRoomStore(room, next) || EdFail("Oda yazılamadı.");
}
