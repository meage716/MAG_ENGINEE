// Seviye tasarimcisi: tilemap boyama (Asama 25.4a). Odanin tilemap dosyasi bellekte bir belge olur (motorun ayni
// ayristiricisi, MagTilemapParse); araclar hucreleri bellekte degistirir, vurus bitince (fare birakilinca) dosya yazilir.
// Yazma gunluge girer: her vurus tek Geri al adimidir ve canli onizleme aninda yenilenir. Dosya disaridan ya da Geri al ile
// degisince belge yeniden okunur (ed_revision).
//
// Araclar: firca (tek hucre, desen/damga ya da rastgele), dikdortgen, doldurma, silgi, damlalik (bolge -> desen).
// Firca degeri: hucre(ler), otomatik doseme grubu ($ad) ya da bos. "Ornekten kural uret": haritada boyanmis bir ornekte
// secili hucrelerin komsu maskelerinden 16 parcalik otomatik doseme kurali cikarilir; gorulmeyen maskeler en yakin
// maskeden doldurulur.

enum { ED_BRUSH_TILE, ED_BRUSH_GROUP, ED_BRUSH_ERASE };
#define ED_BRUSH_MAX 256
typedef struct {
    int kind;
    int group; // ED_BRUSH_GROUP
    short tiles[ED_BRUSH_MAX]; // desen (w*h) ya da rastgele kumesi
    int w, h, count;
    bool random;
} EdBrush;
typedef struct {
    bool open;
    int room; // oda icerigi
    char file[256]; // tilemap dosyasi
    char tileset[96]; // @tileset.x
    MagTileMap map;
    int layer; // secili katman
    unsigned revision; // okundugu/yazildigi andaki ed_revision
    bool stroke, changed; // vurus suruyor; vurusta degisiklik oldu
    unsigned seed; // rastgele boyama
    f32 mirror; // oteki yuz (tiles dosya mirror): odanin eni; 0 olagan. Boyama temel odanin dosyasina, ters cevrilerek yazilir
} EdPaintDoc;
static EdPaintDoc ed_paint;

static void EdPaintClose(void) {
    MagTilesFree(&ed_paint.map);
    int room = ed_paint.room;
    memset(&ed_paint, 0, sizeof(ed_paint));
    ed_paint.room = room;
}
// Odanin tilemap'ini acar. Kaydi yoksa false (hata degil: once EdPaintCreate).
static bool EdPaintOpen(int room) {
    EdPaintClose();
    ed_paint.room = room;
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM) return false;
    char file[256];
    if (!MagTilesRecord(ed.project.entries[room].file, file, sizeof(file), &ed_paint.mirror)) return false;
    wchar_t path[1024];
    char* text = malloc(MAG_TILE_TEXT);
    bool ok = text && MagEditorAssetPath(file, path, 1024) && EdRead(path, text, MAG_TILE_TEXT);
    if (ok) {
        const char* set = strstr(text, "\ntileset ");
        if (set) sscanf_s(set + 9, "%95s", ed_paint.tileset, (unsigned)sizeof(ed_paint.tileset));
        char error[200] = "";
        ed_paint.map.room = INT_MIN;
        ok = MagTilemapParse(text, file, &ed_paint.map, error, sizeof(error));
        if (!ok) EdFail(error);
        if (ok && ed_paint.mirror > 0) MagTilesMirror(&ed_paint.map, ed_paint.mirror); // oteki yuz: aynadaki hali
    } else
        EdFail("Tilemap dosyası okunamadı.");
    free(text);
    if (!ok) {
        EdPaintClose();
        return false;
    }
    strcpy_s(ed_paint.file, sizeof(ed_paint.file), file);
    ed_paint.open = true;
    ed_paint.revision = ed_revision;
    if (ed_paint.layer >= ed_paint.map.layer_count) ed_paint.layer = 0;
    return true;
}
// Dosya editor disinda ya da Geri al ile degistiyse yeniden okur (vurus sirasinda degil).
static void EdPaintRefresh(void) {
    if (ed_paint.stroke || ed_paint.revision == ed_revision) return;
    int layer = ed_paint.layer;
    EdPaintOpen(ed_paint.room);
    ed_paint.layer = layer < ed_paint.map.layer_count ? layer : 0;
    ed_paint.revision = ed_revision;
}
// Engel turunun dosyadaki adi (solid, low, pit); space: basinda bosluk.
static const char* EdTileKindWord(int kind, bool space) {
    const char* word = kind & MAG_TILE_SOLID ? " solid" : kind & MAG_TILE_LOW ? " low" : kind & MAG_TILE_PIT ? " pit" : "";
    return word[0] && !space ? word + 1 : word;
}
static bool EdPaintWriteFile(void) {
    const MagTileMap* m = &ed_paint.map;
    size_t cap = (size_t)m->layer_count * (size_t)m->rows * ((size_t)m->columns * 7 + 16) + 8192;
    char* out = malloc(cap);
    if (!out) return EdFail("Bellek yetmedi.");
    size_t at = (size_t)sprintf_s(out, cap, "MAG_TILEMAP 1\ntileset %s\ngrid %d %d\n", ed_paint.tileset, m->columns, m->rows);
    if (m->x || m->y) at += (size_t)sprintf_s(out + at, cap - at, "origin %g %g\n", (double)m->x, (double)m->y);
    if (m->flip) at += (size_t)sprintf_s(out + at, cap - at, "flip\n");
    for (int i = 0; i < m->layer_count; ++i) {
        const MagTileLayer* l = &m->layers[i];
        at += (size_t)sprintf_s(out + at, cap - at, "layer %s%s%s%s", l->name, l->above ? " above" : "",
                                l->hidden ? " hidden" : "", EdTileKindWord(l->kind, true));
        if (l->parallax != 100) at += (size_t)sprintf_s(out + at, cap - at, " parallax %d", l->parallax);
        if (l->when[0]) at += (size_t)sprintf_s(out + at, cap - at, " when %s", l->when);
        at += (size_t)sprintf_s(out + at, cap - at, "\n");
        for (int r = 0; r < m->rows; ++r) {
            bool any = false;
            for (int c = 0; c < m->columns && !any; ++c)
                any = l->cells[r * m->columns + c] >= 0 || l->groups[r * m->columns + c] >= 0;
            if (!any) continue;
            at += (size_t)sprintf_s(out + at, cap - at, "row %d", r);
            for (int c = 0; c < m->columns; ++c) {
                int g = l->groups[r * m->columns + c], t = l->cells[r * m->columns + c];
                if (g >= 0)
                    at += (size_t)sprintf_s(out + at, cap - at, " $%s", m->set.autos[g].name);
                else if (t >= 0)
                    at += (size_t)sprintf_s(out + at, cap - at, " %d", t);
                else
                    at += (size_t)sprintf_s(out + at, cap - at, " .");
            }
            at += (size_t)sprintf_s(out + at, cap - at, "\n");
        }
    }
    for (int e = 0; e < m->event_count; ++e) {
        at += (size_t)sprintf_s(out + at, cap - at, "event %s", m->events[e].name);
        if (m->events[e].enter[0]) at += (size_t)sprintf_s(out + at, cap - at, " enter %s", m->events[e].enter);
        if (m->events[e].exit[0]) at += (size_t)sprintf_s(out + at, cap - at, " exit %s", m->events[e].exit);
        at += (size_t)sprintf_s(out + at, cap - at, "\n");
    }
    wchar_t path[1024];
    bool ok = MagEditorAssetPath(ed_paint.file, path, 1024) && EdWriteText(path, out);
    free(out);
    if (ok) ed_paint.revision = ed_revision;
    return ok || EdFail("Tilemap yazılamadı.");
}
static bool EdPaintWrite(void) {
    if (!ed_paint.open) return false;
    if (ed_paint.mirror > 0) MagTilesMirror(&ed_paint.map, ed_paint.mirror); // oteki yuz: dosya temel odanin yonunde yazilir
    const bool ok = EdPaintWriteFile();
    if (ed_paint.mirror > 0) MagTilesMirror(&ed_paint.map, ed_paint.mirror);
    return ok;
}

// Yeni tileset: gorselden, dokudaki ve dunyadaki hucre boyuyla.
static int EdNewTileset(int image, const char* name, int cell, int size) {
    if (image < 0 || image >= ed.project.count || ed.project.entries[image].type != MAG_CONTENT_IMAGE) {
        EdFail("Önce bir görsel seçin.");
        return -1;
    }
    if (!EdContentName(name) || cell < 1 || cell > 1024 || size < 1 || size > 1024) {
        EdFail("Ad ve hücre boyu (1..1024) gerekli.");
        return -1;
    }
    char id[96], file[96], body[512];
    sprintf_s(id, sizeof(id), "tileset.%s", name);
    sprintf_s(file, sizeof(file), "tilesets/%s.mag", name);
    sprintf_s(
        body, sizeof(body),
        "MAG_TILESET 1\nimage @%s\ncell %d %d\nsize %d %d\n# solid 1 2   floor ad 3   trigger ad 4   hide 5   ladder 6   auto ad [solid] 16 hücre   anim hücre ms kareler\n",
        ed.project.entries[image].id, cell, cell, size, size);
    return EdRegisterContent(MAG_CONTENT_TILESET, id, file, body, NULL);
}
// Odaya bos tilemap: oda olcusunu kaplayan izgara, hazir "zemin" ve gecilmez "duvar" katmanlari (25.4e). Dosya tilemaps/<oda>.mag; oda kaydi eklenir.
static bool EdPaintCreate(int room, const char* tileset_ref) {
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM) return EdFail("Bir oda seç.");
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    int set = tileset_ref && tileset_ref[0] == '@' ? EdFindAsset(tileset_ref) : -1;
    if (set < 0 || ed.project.entries[set].type != MAG_CONTENT_TILESET) return EdFail("Tileset seçin.");
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES];
    MagTileset s;
    char error[200] = "";
    if (!MagEditorAssetPath(ed.project.entries[set].file, path, 1024) || !EdRead(path, text, sizeof(text)) ||
        !MagTilesetParse(text, ed.project.entries[set].file, &s, error, sizeof(error)))
        return EdFail(error[0] ? error : "Tileset okunamadı.");
    if (!EdRoomRead(room, text, sizeof(text))) return EdFail("Oda okunamadı.");
    MagLayout layout;
    if (!MagParseLayout(text, &layout)) return EdFail(MagLayoutError());
    int columns = (int)ceilf((f32)layout.width / s.size_w), rows = (int)ceilf((f32)layout.height / s.size_h);
    if (columns > MAG_TILE_GRID) columns = MAG_TILE_GRID;
    if (rows > MAG_TILE_GRID) rows = MAG_TILE_GRID;
    const char* id = ed.project.entries[room].id;
    const char* dot = strchr(id, '.');
    char file[256], body[256];
    sprintf_s(file, sizeof(file), "tilemaps/%s.mag", dot ? dot + 1 : id);
    sprintf_s(body, sizeof(body), "MAG_TILEMAP 1\ntileset @%s\ngrid %d %d\nlayer zemin\nlayer duvar solid\n",
              ed.project.entries[set].id, columns < 1 ? 1 : columns, rows < 1 ? 1 : rows);
    if (!MagEditorAssetPath(file, path, 1024)) return EdFail("Geçersiz içerik yolu.");
    if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) return EdFail("Bu oda için tilemap dosyası zaten var.");
    EdMakeDirs(path);
    if (!EdWriteText(path, body) || !EdAttachTiles(room, file)) return EdFail(ed.error[0] ? ed.error : "Tilemap oluşturulamadı.");
    return EdPaintOpen(room);
}
// Katmanin ayarlari: ad, engel turu (0, MAG_TILE_SOLID, MAG_TILE_LOW, MAG_TILE_PIT), ustte, gizli (25.4e).
static bool EdPaintSetLayer(int index, const char* name, int kind, bool above, bool hidden) {
    if (!ed_paint.open || index < 0 || index >= ed_paint.map.layer_count) return false;
    MagTileMap* m = &ed_paint.map;
    if (name && strcmp(name, m->layers[index].name)) {
        if (!EdContentName(name) || strlen(name) >= 32) return EdFail("Katman adı: küçük harf, rakam ve _.");
        for (int i = 0; i < m->layer_count; ++i)
            if (i != index && !strcmp(m->layers[i].name, name)) return EdFail("Bu adla katman var.");
        strcpy_s(m->layers[index].name, 32, name);
    }
    m->layers[index].kind = (u8)kind, m->layers[index].above = above, m->layers[index].hidden = hidden;
    return EdPaintWrite();
}
// Katman yalniz bu kosul tutarken var (bos: her zaman; Eksikler 16).
static bool EdPaintLayerWhen(int index, const char* cond) {
    if (!ed_paint.open || index < 0 || index >= ed_paint.map.layer_count) return false;
    if (strlen(cond) >= sizeof(ed_paint.map.layers[index].when) || (cond[0] && !MagScreenCond(cond, NULL))) return EdFail("Koşul okunamadı.");
    strcpy_s(ed_paint.map.layers[index].when, sizeof(ed_paint.map.layers[index].when), cond);
    return EdPaintWrite();
}
static bool EdPaintDeleteLayer(int index) {
    if (!ed_paint.open || index < 0 || index >= ed_paint.map.layer_count) return false;
    if (ed_paint.map.layer_count == 1) return EdFail("Son katman silinemez.");
    MagTileMap* m = &ed_paint.map;
    free(m->layers[index].cells);
    free(m->layers[index].groups);
    memmove(&m->layers[index], &m->layers[index + 1], (size_t)(m->layer_count - index - 1) * sizeof(MagTileLayer));
    --m->layer_count;
    if (ed_paint.layer >= m->layer_count) ed_paint.layer = m->layer_count - 1;
    return EdPaintWrite();
}
static bool EdPaintAddLayer(const char* name, bool above) {
    if (!ed_paint.open || ed_paint.map.layer_count == MAG_TILE_LAYERS) return EdFail("En çok 8 katman.");
    MagTileMap* m = &ed_paint.map;
    for (int i = 0; i < m->layer_count; ++i)
        if (!strcmp(m->layers[i].name, name)) return EdFail("Bu adla katman var.");
    if (!EdContentName(name) || strlen(name) >= 32) return EdFail("Katman adı: küçük harf, rakam ve _.");
    MagTileLayer* l = &m->layers[m->layer_count];
    memset(l, 0, sizeof(*l));
    size_t n = (size_t)m->columns * (size_t)m->rows;
    l->cells = malloc(n * sizeof(short));
    l->groups = malloc(n);
    if (!l->cells || !l->groups) {
        free(l->cells);
        free(l->groups);
        return EdFail("Bellek yetmedi.");
    }
    for (size_t i = 0; i < n; ++i) l->cells[i] = -1;
    memset(l->groups, -1, n);
    strcpy_s(l->name, 32, name);
    l->above = above;
    l->parallax = 100;
    ed_paint.layer = m->layer_count++;
    return EdPaintWrite();
}

static bool EdLvSetRoomText(const char* word, const char* value); // editor_inspect.c
static bool EdLvSave(void); // editor_objects.c
// Oteki yuzun kendi karolari: ortak haritanin aynadaki hali kendi dosyasina kopyalanir, sonra ayri boyanir.
static bool EdPaintDetach(void) {
    if (!ed_paint.open || ed_paint.mirror <= 0) return EdFail("Bu odanın karoları zaten kendisine ait.");
    if (EdDirty() && !EdSave()) return false;
    const int room = ed_paint.room;
    const char* dot = strchr(ed.project.entries[room].id, '.');
    char file[256];
    wchar_t path[1024];
    for (int k = 1; k < 100; ++k) {
        sprintf_s(file, sizeof(file), k > 1 ? "tilemaps/%s_%d.mag" : "tilemaps/%s.mag", dot ? dot + 1 : "oda", k);
        if (!MagEditorAssetPath(file, path, 1024)) return EdFail("Karo dosyasının yolu geçersiz.");
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) break;
    }
    EdMakeDirs(path);
    strcpy_s(ed_paint.file, sizeof(ed_paint.file), file);
    ed_paint.mirror = 0; // bellekteki harita aynadaki halidir: oldugu gibi yazilir (flip ile)
    if (!EdPaintWriteFile()) return false;
    const bool ok = ed.loaded && ed.asset == room ? EdLvSetRoomText("tiles", file) && EdLvSave() : EdAttachTiles(room, file);
    return EdPaintOpen(room) && ok;
}

// --- Araclar (bellekte; vurus bitince EdPaintStrokeEnd yazar) ----------------------------------------------------------
static bool EdPaintInside(int c, int r) {
    return ed_paint.open && c >= 0 && r >= 0 && c < ed_paint.map.columns && r < ed_paint.map.rows;
}
static void EdPaintCell(int c, int r, int tile, int group) {
    if (!EdPaintInside(c, r)) return;
    MagTileLayer* l = &ed_paint.map.layers[ed_paint.layer];
    int at = r * ed_paint.map.columns + c;
    if (l->cells[at] == tile && l->groups[at] == group) return;
    l->cells[at] = (short)tile;
    l->groups[at] = (signed char)group;
    ed_paint.changed = true;
}
// Firca degeri: (i, j) desen icindeki konum.
static void EdBrushAt(const EdBrush* b, int i, int j, int* tile, int* group) {
    *tile = -1;
    *group = -1;
    if (b->kind == ED_BRUSH_GROUP) {
        *group = b->group;
        return;
    }
    if (b->kind == ED_BRUSH_ERASE || b->count < 1) return;
    if (b->random) {
        ed_paint.seed = ed_paint.seed * 1103515245u + 12345u;
        *tile = b->tiles[(ed_paint.seed >> 16) % (unsigned)b->count];
    } else if (b->w > 0 && b->h > 0) {
        int x = ((i % b->w) + b->w) % b->w, y = ((j % b->h) + b->h) % b->h;
        *tile = b->tiles[y * b->w + x];
    } else
        *tile = b->tiles[0];
}
static void EdPaintStrokeBegin(void) {
    ed_paint.stroke = true;
    ed_paint.changed = false;
}
static bool EdPaintStrokeEnd(void) {
    bool changed = ed_paint.changed;
    ed_paint.stroke = ed_paint.changed = false;
    if (!changed) return true;
    MagTilesResolve(&ed_paint.map);
    return EdPaintWrite();
}
// Firca: desen sol ust (c, r)'de baslar; rastgele/tek hucre yalniz (c, r).
static void EdPaintBrush(int c, int r, const EdBrush* b) {
    int w = !b->random && b->kind == ED_BRUSH_TILE && b->w > 1 ? b->w : 1,
        h = !b->random && b->kind == ED_BRUSH_TILE && b->h > 1 ? b->h : 1;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int tile, group;
            EdBrushAt(b, i, j, &tile, &group);
            EdPaintCell(c + i, r + j, tile, group);
        }
    MagTilesResolve(&ed_paint.map);
}
// Dikdortgen: desen bolgeye doseme gibi tekrarlanir.
static void EdPaintRect(int c0, int r0, int c1, int r1, const EdBrush* b) {
    if (c1 < c0) {
        int t = c0;
        c0 = c1;
        c1 = t;
    }
    if (r1 < r0) {
        int t = r0;
        r0 = r1;
        r1 = t;
    }
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            int tile, group;
            EdBrushAt(b, c - c0, r - r0, &tile, &group);
            EdPaintCell(c, r, tile, group);
        }
    MagTilesResolve(&ed_paint.map);
}
// Doldurma: ayni degerdeki (hucre ve grup) 4 komsulu bolge.
static void EdPaintFill(int c, int r, const EdBrush* b) {
    if (!EdPaintInside(c, r)) return;
    MagTileMap* m = &ed_paint.map;
    MagTileLayer* l = &m->layers[ed_paint.layer];
    int at = r * m->columns + c, tile0 = l->cells[at], group0 = l->groups[at];
    size_t n = (size_t)m->columns * (size_t)m->rows;
    int* stack = malloc(n * sizeof(int));
    u8* seen = calloc(n, 1);
    if (!stack || !seen) {
        free(stack);
        free(seen);
        return;
    }
    int top = 0;
    stack[top++] = at;
    seen[at] = 1;
    while (top) {
        int k = stack[--top], x = k % m->columns, y = k / m->columns, tile, group;
        EdBrushAt(b, x - c, y - r, &tile, &group);
        EdPaintCell(x, y, tile, group);
        const int nx[4] = {x + 1, x - 1, x, x}, ny[4] = {y, y, y + 1, y - 1};
        for (int d = 0; d < 4; ++d) {
            if (nx[d] < 0 || ny[d] < 0 || nx[d] >= m->columns || ny[d] >= m->rows) continue;
            int q = ny[d] * m->columns + nx[d];
            if (seen[q] || (tile0 >= 0    ? l->cells[q] != tile0 || l->groups[q] >= 0
                            : group0 >= 0 ? l->groups[q] != group0
                                          : l->cells[q] >= 0 || l->groups[q] >= 0))
                continue;
            seen[q] = 1;
            stack[top++] = q;
        }
    }
    free(stack);
    free(seen);
    MagTilesResolve(&ed_paint.map);
}
// Damlalik: bolgedeki hucreler desen fircasi olur (bos hucre -1). Tek hucrede o hucre ya da grup.
static void EdPaintPick(int c0, int r0, int c1, int r1, EdBrush* b) {
    if (c1 < c0) {
        int t = c0;
        c0 = c1;
        c1 = t;
    }
    if (r1 < r0) {
        int t = r0;
        r0 = r1;
        r1 = t;
    }
    if (!EdPaintInside(c0, r0)) return;
    if (c1 >= ed_paint.map.columns) c1 = ed_paint.map.columns - 1;
    if (r1 >= ed_paint.map.rows) r1 = ed_paint.map.rows - 1;
    const MagTileLayer* l = &ed_paint.map.layers[ed_paint.layer];
    if (c0 == c1 && r0 == r1 && l->groups[r0 * ed_paint.map.columns + c0] >= 0) {
        memset(b, 0, sizeof(*b));
        b->kind = ED_BRUSH_GROUP;
        b->group = l->groups[r0 * ed_paint.map.columns + c0];
        return;
    }
    int w = c1 - c0 + 1, h = r1 - r0 + 1;
    while (w * h > ED_BRUSH_MAX) {
        if (w > h)
            --w;
        else
            --h;
    }
    memset(b, 0, sizeof(*b));
    b->kind = ED_BRUSH_TILE;
    b->w = w;
    b->h = h;
    b->count = w * h;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) b->tiles[j * w + i] = l->cells[(r0 + j) * ed_paint.map.columns + c0 + i];
}

static bool EdPaintMember(int tile, const short* tiles, int n) {
    if (tile < 0) return false;
    for (int i = 0; i < n; ++i)
        if (tiles[i] == tile) return true;
    return false;
}
static int EdBits(unsigned v) {
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}
// Ornekten kural uret: bolgedeki hucrelerden, kumedeki (tiles) hucreler "grupta" sayilir; her grup hucresinin komsu maskesi
// o hucrenin parcasini verir. Gorulmeyen maskeler bit farki en az olan gorulmus maskeden alinir. Tileset'e "auto ad" yazilir
// ve ornekteki hucreler gruba ($ad) cevrilir. Donus: gorulen farkli maske sayisi (0: hata).
static int EdPaintRuleFromSample(int c0, int r0, int c1, int r1, const short* tiles, int n, const char* name, bool solid) {
    if (!ed_paint.open || n < 1) {
        EdFail("Önce paletten kuralın hücrelerini seçin, sonra haritada örnek bölgeyi işaretleyin.");
        return 0;
    }
    if (!EdContentName(name) || strlen(name) >= 32) {
        EdFail("Kural adı: küçük harf, rakam ve _.");
        return 0;
    }
    for (int a = 0; a < ed_paint.map.set.auto_count; ++a)
        if (!strcmp(ed_paint.map.set.autos[a].name, name)) {
            EdFail("Bu adla kural var.");
            return 0;
        }
    if (c1 < c0) {
        int t = c0;
        c0 = c1;
        c1 = t;
    }
    if (r1 < r0) {
        int t = r0;
        r0 = r1;
        r1 = t;
    }
    MagTileMap* m = &ed_paint.map;
    const MagTileLayer* l = &m->layers[ed_paint.layer];
#define ED_IN(cc, rr) \
    ((cc) >= c0 && (cc) <= c1 && (rr) >= r0 && (rr) <= r1 && (cc) < m->columns && (rr) < m->rows && \
     EdPaintMember(l->cells[(rr) * m->columns + (cc)], tiles, n))
    int seen[16], count = 0;
    for (int k = 0; k < 16; ++k) seen[k] = -1;
    for (int r = r0; r <= r1 && r < m->rows; ++r)
        for (int c = c0; c <= c1 && c < m->columns; ++c) {
            if (!ED_IN(c, r)) continue;
            int mask =
                (ED_IN(c, r - 1) ? 1 : 0) | (ED_IN(c + 1, r) ? 2 : 0) | (ED_IN(c, r + 1) ? 4 : 0) | (ED_IN(c - 1, r) ? 8 : 0);
            if (seen[mask] < 0) ++count;
            seen[mask] = l->cells[r * m->columns + c];
        }
#undef ED_IN
    if (!count) {
        EdFail("Örnek bölgede seçili hücre yok.");
        return 0;
    }
    int rule[16];
    for (int k = 0; k < 16; ++k) {
        rule[k] = seen[k];
        if (rule[k] >= 0) continue;
        int best = 99;
        for (int s = 0; s < 16; ++s) {
            if (seen[s] < 0) continue;
            int d = EdBits((unsigned)(s ^ k));
            if (d < best) {
                best = d;
                rule[k] = seen[s];
            }
        }
    }
    // Tileset'e kural satiri.
    int set = EdFindAsset(ed_paint.tileset);
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES];
    if (set < 0 || !MagEditorAssetPath(ed.project.entries[set].file, path, 1024) || !EdRead(path, text, sizeof(text))) {
        EdFail("Tileset okunamadı.");
        return 0;
    }
    size_t at = strlen(text);
    if (at && text[at - 1] != '\n' && at + 1 < sizeof(text)) text[at++] = '\n', text[at] = 0;
    at += (size_t)sprintf_s(text + at, sizeof(text) - at, "auto %s%s", name, solid ? " solid" : "");
    for (int k = 0; k < 16; ++k) at += (size_t)sprintf_s(text + at, sizeof(text) - at, " %d", rule[k]);
    sprintf_s(text + at, sizeof(text) - at, "\n");
    if (!EdWriteText(path, text)) {
        EdFail("Tileset yazılamadı.");
        return 0;
    }
    // Belgeyi yeni kuralla yeniden oku, ornegi gruba cevir, yaz.
    int layer = ed_paint.layer;
    short* copy = malloc((size_t)m->columns * (size_t)m->rows * sizeof(short));
    if (copy) memcpy(copy, l->cells, (size_t)m->columns * (size_t)m->rows * sizeof(short));
    int columns = m->columns, rows = m->rows;
    if (!EdPaintOpen(ed_paint.room)) {
        free(copy);
        return 0;
    }
    ed_paint.layer = layer;
    int group = ed_paint.map.set.auto_count - 1;
    MagTileLayer* target = &ed_paint.map.layers[layer];
    for (int r = r0; copy && r <= r1 && r < rows; ++r)
        for (int c = c0; c <= c1 && c < columns; ++c)
            if (EdPaintMember(copy[r * columns + c], tiles, n)) target->groups[r * columns + c] = (signed char)group;
    free(copy);
    MagTilesResolve(&ed_paint.map);
    return EdPaintWrite() ? count : 0;
}
