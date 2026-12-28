// Tilemap (Asama 25.3a): odanin uzerinde hucre katmanlari.
//
// Tileset (icerik turu "tileset", tilesets/*.mag) bir gorseli esit hucrelere boler ve hucrelere ozellik verir:
//   MAG_TILESET 1
//   image @image.dungeon      gorsel
//   cell 16 16                dokudaki hucre boyu (piksel)
//   size 32 32                dunyadaki hucre boyu (tile olcegi; yoksa cell ile ayni)
//   solid 0 1 2 8-11          gecilmez hucreler (aralik yazilabilir)
//   floor grass 4 5           zemin turu (ayak sesi: project.mag footstep tablosu)
//   trigger water 6 7         tetik: tilemap'teki "event water enter A exit B" calisir
//   hide 9                    gizlenme yeri: ustunde E ile saklanilir
// Hucre numarasi soldan saga, yukaridan asagi: satir * sutun_sayisi + sutun.
//
// Odanin "tiles tilemaps/oda.mag" kaydi tilemap dosyasini baglar:
//   MAG_TILEMAP 1
//   tileset @tileset.dungeon
//   grid 40 24                sutun satir
//   origin 0 0                dunyadaki sol ust (istege bagli)
//   layer ground              katman; "above" yazilirsa nesnelerin ustunde cizilir (on plan)
//   row 0 1 1 1 . . 2         satir numarasi ve hucreler ('.' bos)
//   event water enter Splash exit Dry
//
// Tilemap oda verisinden kurulur; oyun sirasinda SetTile ile degisen hucreler kayit durumudur (mag_tile_state: oda,
// katman, hucre, deger) ve veri haritasinin ustune uygulanir. Kayit, geri sarma ve botlar ayni haritayi gorur. Oda
// degisince, kayit acilinca ya da degisiklik listesi degisince ilk kullanimda yeniden kurulur. Cizim katman basina tek
// komuttur (MAG_FRAME_TILES); yazilim cizici ve D3D11 ayni hucre dortgenlerini (MagTilesNext) ayni hesapla cizer.
//
// 25.3b:
//   tileset: "auto wall [solid] t0 .. t15"  otomatik doseme: hucre komsularina gore (kuzey 1, dogu 2, guney 4, bati 8)
//            16 parcadan biri secilir; "solid" grubun butun hucrelerini gecilmez yapar (kenar kuralindan carpisma).
//            "anim 6 200 6 7 8"  canli hucre: 6 numarali hucre 200 ms'de bir 6, 7, 8 olarak doner (oyun saatiyle).
//            "ladder 12 13"      merdiven: ustunde oyuncu yalniz dikey yurur, yavaslar (Climbing()).
//            "low 5 6" alcak engel (yuruyen durur, atilan ustunden gecer), "pit 7" cukur (dusulur; obstacles.c).
//            "auto" grubunda solid yerine low ya da pit de yazilir.
//   tilemap: hucrede "$wall" otomatik doseme grubu; "layer ad [above] [hidden] [parallax 50]": hidden cizilmez
//            (yalniz carpisma), parallax kameranin yuzdesiyle kayar (arka plan) ve carpismaya katilmaz.

#define MAG_TILE_KINDS 1024
#define MAG_TILE_LAYERS 8
#define MAG_TILE_GRID 512
#define MAG_TILE_NAMES 16
#define MAG_TILE_TEXT (1 << 20)
enum { MAG_TILE_ANIMS = 64 }; // MAG_TILE_SOLID ... MAG_TILE_PIT: obstacles.h

typedef struct {
    char image[96]; // gorsel basvurusu (@image.x ya da yol); cizimde MagLoadImage ile cozulur
    int cell_w, cell_h; // dokudaki hucre
    f32 size_w, size_h; // dunyadaki hucre
    u8 flags[MAG_TILE_KINDS];
    signed char floor[MAG_TILE_KINDS], trigger[MAG_TILE_KINDS];
    char floors[MAG_TILE_NAMES][32], triggers[MAG_TILE_NAMES][32];
    int floor_count, trigger_count;
    struct {
        char name[32];
        u8 kind; // MAG_TILE_SOLID, MAG_TILE_LOW, MAG_TILE_PIT ya da 0
        short tiles[16];
    } autos[MAG_TILE_NAMES]; // otomatik doseme gruplari
    int auto_count;
    struct {
        short frames[16];
        int count, ms;
    } anims[MAG_TILE_ANIMS]; // canli hucreler
    int anim_count;
    short anim_of[MAG_TILE_KINDS]; // hucrenin canlanmasi (-1 yok)
} MagTileset;
typedef struct {
    char name[32];
    bool above, hidden;
    u8 kind; // katmanin dolu hucreleri: MAG_TILE_SOLID (25.4e duvar katmani), MAG_TILE_LOW, MAG_TILE_PIT ya da 0
    int parallax; // yuzde; 100 dunya ile birlikte (yalniz 100 carpismaya katilir)
    short* cells; // sutun*satir; -1 bos (otomatik dosemede cozulmus parca)
    signed char* groups; // otomatik doseme grubu (-1 yok)
    char when[64]; // katman yalniz bu kosul tutarken var (Eksikler 16); bos: her zaman
    bool off; // kosul su an tutmuyor (oda verisinden ve durumdan her adim hesaplanir)
} MagTileLayer;
typedef struct {
    int room; // yuklu oda (INT_MIN: yok); oda verisi okunduysa harita yoksa bile room dolar
    bool active; // odada tilemap var
    MagTileset set;
    int columns, rows;
    f32 x, y;
    int layer_count;
    MagTileLayer layers[MAG_TILE_LAYERS];
    struct {
        char name[32], enter[64], exit[64];
    } events[MAG_TILE_NAMES];
    int event_count;
    u8* mask; // hucrenin butun katmanlardan ozellikleri (carpisma sorgulari hizli olsun; yalniz motorun haritasinda)
    MagTileState applied; // uygulanmis hucre degisiklikleri (mag_tile_state ile ayni degilse yeniden kurulur)
    char error[200];
    bool flip; // hucre resimleri soldan saga ters (dosyada 'flip' ya da odada 'tiles dosya mirror'; Eksikler 16)
} MagTileMap;
static MagTileMap mag_tiles = {INT_MIN};
static void MagKitUseHide(int object); // play_kit.c
static void MagKitFire(const char* name); // play_kit.c

static void MagTilesFree(MagTileMap* m) {
    for (int i = 0; i < m->layer_count; ++i) {
        free(m->layers[i].cells);
        free(m->layers[i].groups);
    }
    free(m->mask);
    int room = m->room;
    memset(m, 0, sizeof(*m));
    m->room = room;
}
const char* MagTilesError(void) {
    return mag_tiles.error;
}
static bool MagTilesFailAt(char* error, size_t cap, const char* file, int line, const char* why) {
    sprintf_s(error, cap, "TILES %.80s:%d %s", file ? file : "", line, why);
    return false;
}
// Engel turunun adi: solid | low | pit (0: degil).
static int MagTileKind(const char* word) {
    return !strcmp(word, "solid") ? MAG_TILE_SOLID
           : !strcmp(word, "low") ? MAG_TILE_LOW
           : !strcmp(word, "pit") ? MAG_TILE_PIT
                                  : 0;
}
// "3", "8-11" ya da "." : hucre numaralari. Donus: aralik gecerli mi.
static bool MagTileRange(const char* word, int* from, int* to) {
    char* end = NULL;
    long a = strtol(word, &end, 10);
    if (end == word || a < 0 || a >= MAG_TILE_KINDS) return false;
    long b = a;
    if (*end == '-') {
        const char* rest = end + 1;
        b = strtol(rest, &end, 10);
        if (end == rest || b < a || b >= MAG_TILE_KINDS) return false;
    }
    if (*end) return false;
    *from = (int)a;
    *to = (int)b;
    return true;
}
static int MagTileName(char names[][32], int* count, const char* name) {
    for (int i = 0; i < *count; ++i)
        if (!strcmp(names[i], name)) return i;
    if (*count == MAG_TILE_NAMES || strlen(name) >= 32) return -1;
    strcpy_s(names[*count], 32, name);
    return (*count)++;
}
// Satirlara bolup kelimeler: '#' sonrasi yorum. Donus: kelime sayisi.
static int MagTileWords(char** cursor, char** w, int cap, int* line) {
    for (;;) {
        if (!**cursor) return -1;
        ++*line;
        char* row = *cursor;
        while (**cursor && **cursor != '\n') ++*cursor;
        if (**cursor) *(*cursor)++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word && n < cap; word = strtok_s(NULL, " \t\r", &context))
            w[n++] = word;
        if (n) return n;
    }
}
static bool MagTilesetParse(char* text, const char* file, MagTileset* s, char* error, size_t cap) {
    memset(s, 0, sizeof(*s));
    memset(s->floor, -1, sizeof(s->floor));
    memset(s->trigger, -1, sizeof(s->trigger));
    memset(s->anim_of, -1, sizeof(s->anim_of));
    char* cursor = text;
    char* w[64];
    int line = 0, n;
    bool header = false;
    while ((n = MagTileWords(&cursor, w, 64, &line)) > 0) {
        if (!header) {
            if (n != 2 || strcmp(w[0], "MAG_TILESET") || strcmp(w[1], "1"))
                return MagTilesFailAt(error, cap, file, line, "MAG_TILESET 1 expected");
            header = true;
            continue;
        }
        if (!strcmp(w[0], "image")) {
            if (n != 2 || strlen(w[1]) >= sizeof(s->image)) return MagTilesFailAt(error, cap, file, line, "image @image.id");
            strcpy_s(s->image, sizeof(s->image), w[1]);
        } else if (!strcmp(w[0], "cell") || !strcmp(w[0], "size")) {
            int a = n == 3 ? atoi(w[1]) : 0, b = n == 3 ? atoi(w[2]) : 0;
            if (a < 1 || b < 1 || a > 1024 || b > 1024)
                return MagTilesFailAt(error, cap, file, line, "cell|size width height (1..1024)");
            if (w[0][0] == 'c') {
                s->cell_w = a;
                s->cell_h = b;
            } else {
                s->size_w = (f32)a;
                s->size_h = (f32)b;
            }
        } else if (!strcmp(w[0], "auto")) {
            int kind = n >= 3 ? MagTileKind(w[2]) : 0, first = kind ? 3 : 2;
            if (n != first + 16 || strlen(w[1]) >= 32 || s->auto_count == MAG_TILE_NAMES)
                return MagTilesFailAt(
                    error, cap, file, line,
                    "auto name [solid|low|pit] then 16 tiles (neighbour mask 0..15: north 1, east 2, south 4, west 8)");
            for (int a = 0; a < s->auto_count; ++a)
                if (!strcmp(s->autos[a].name, w[1])) return MagTilesFailAt(error, cap, file, line, "duplicate auto group");
            int g = s->auto_count++;
            strcpy_s(s->autos[g].name, 32, w[1]);
            s->autos[g].kind = (u8)kind;
            for (int k = 0; k < 16; ++k) {
                int a, b;
                if (!MagTileRange(w[first + k], &a, &b) || a != b)
                    return MagTilesFailAt(error, cap, file, line, "auto: tile number 0..1023");
                s->autos[g].tiles[k] = (short)a;
            }
        } else if (!strcmp(w[0], "anim")) {
            int t, b, ms = n >= 4 ? atoi(w[2]) : 0;
            if (n < 4 || n > 19 || !MagTileRange(w[1], &t, &b) || t != b || ms < 16 || ms > 60000 ||
                s->anim_count == MAG_TILE_ANIMS)
                return MagTilesFailAt(error, cap, file, line, "anim tile milliseconds(16..60000) frame1 .. frame16");
            int a = s->anim_count++;
            s->anims[a].ms = ms;
            s->anims[a].count = n - 3;
            for (int k = 3; k < n; ++k) {
                int f, g;
                if (!MagTileRange(w[k], &f, &g) || f != g)
                    return MagTilesFailAt(error, cap, file, line, "anim: frame tile 0..1023");
                s->anims[a].frames[k - 3] = (short)f;
            }
            s->anim_of[t] = (short)a;
        } else if (!strcmp(w[0], "solid") || !strcmp(w[0], "hide") || !strcmp(w[0], "ladder") || !strcmp(w[0], "floor") ||
                   !strcmp(w[0], "trigger") || !strcmp(w[0], "low") || !strcmp(w[0], "pit")) {
            bool named = w[0][0] == 'f' || w[0][0] == 't';
            int first = named ? 2 : 1, name = -1;
            if (n <= first)
                return MagTilesFailAt(error, cap, file, line,
                                      named ? "floor|trigger name tiles..." : "solid|low|pit|hide|ladder tiles...");
            if (named) {
                name = w[0][0] == 'f' ? MagTileName(s->floors, &s->floor_count, w[1])
                                      : MagTileName(s->triggers, &s->trigger_count, w[1]);
                if (name < 0) return MagTilesFailAt(error, cap, file, line, "at most 16 names of 31 characters");
            }
            for (int k = first; k < n; ++k) {
                int a, b;
                if (!MagTileRange(w[k], &a, &b))
                    return MagTilesFailAt(error, cap, file, line, "tile number 0..1023 or range a-b");
                for (int t = a; t <= b; ++t) {
                    if (MagTileKind(w[0]))
                        s->flags[t] |= (u8)MagTileKind(w[0]);
                    else if (w[0][0] == 'h')
                        s->flags[t] |= MAG_TILE_HIDE;
                    else if (w[0][0] == 'l')
                        s->flags[t] |= MAG_TILE_LADDER;
                    else if (w[0][0] == 'f')
                        s->floor[t] = (signed char)name;
                    else
                        s->trigger[t] = (signed char)name;
                }
            }
        } else
            return MagTilesFailAt(
                error, cap, file, line,
                "unknown record (image, cell, size, solid, low, pit, floor, trigger, hide, ladder, auto, anim)");
    }
    if (!header) return MagTilesFailAt(error, cap, file, 0, "empty tileset");
    if (!s->image[0] || !s->cell_w) return MagTilesFailAt(error, cap, file, 0, "image and cell required");
    if (s->size_w <= 0) {
        s->size_w = (f32)s->cell_w;
        s->size_h = (f32)s->cell_h;
    }
    return true;
}
// Otomatik doseme: gruptaki her hucre komsularina gore (ayni katmanda ayni grup ya da harita disi baglidir) 16 parcadan
// birini alir. Degisiklikten sonra butun harita yeniden cozulur (en cok 512x512).
static void MagTilesResolve(MagTileMap* m) {
    for (int i = 0; i < m->layer_count; ++i) {
        MagTileLayer* l = &m->layers[i];
        for (int r = 0; r < m->rows; ++r)
            for (int c = 0; c < m->columns; ++c) {
                int g = l->groups[r * m->columns + c];
                if (g < 0) continue;
#define MAG_SAME(cc, rr) \
    ((cc) < 0 || (rr) < 0 || (cc) >= m->columns || (rr) >= m->rows || l->groups[(rr) * m->columns + (cc)] == g)
                int mask = (MAG_SAME(c, r - 1) ? 1 : 0) | (MAG_SAME(c + 1, r) ? (m->flip ? 8 : 2) : 0) |
                           (MAG_SAME(c, r + 1) ? 4 : 0) |
                           (MAG_SAME(c - 1, r) ? (m->flip ? 2 : 8) : 0); // ters resim: dogu ve bati yer degisir
#undef MAG_SAME
                l->cells[r * m->columns + c] = m->set.autos[g].tiles[mask];
            }
    }
}
// Haritayi soldan saga ters cevirir (oteki yuz): hucreler yer degistirir, resimleri ters cizilir; world_w odanin eni.
static void MagTilesMirror(MagTileMap* m, f32 world_w) {
    for (int i = 0; i < m->layer_count; ++i)
        for (int r = 0; r < m->rows; ++r) {
            short* cells = m->layers[i].cells + r * m->columns;
            signed char* groups = m->layers[i].groups + r * m->columns;
            for (int a = 0, b = m->columns - 1; a < b; ++a, --b) {
                const short cell = cells[a];
                const signed char group = groups[a];
                cells[a] = cells[b], cells[b] = cell;
                groups[a] = groups[b], groups[b] = group;
            }
        }
    m->x = world_w - m->x - (f32)m->columns * m->set.size_w;
    m->flip = !m->flip;
    MagTilesResolve(m);
}
// Haritanin resmi: ters haritada her hucresi kendi icinde ters cevrilmis kopya (bir kez uretilir).
static const MagImage* mag_flip_from;
static int mag_flip_w;
static void MagFillFlipped(u32* pixels, int width, int height) {
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const int left = x / mag_flip_w * mag_flip_w, from = left + mag_flip_w - 1 - (x - left);
            pixels[y * width + x] = from < width ? mag_flip_from->pixels[y * width + from] : 0;
        }
}
static int MagTilesSheet(const MagTileMap* m) {
    static struct {
        int image;
        const u32* from;
    } made[32];
    const int image = MagLoadImage(m->set.image);
    const MagImage* im = MagImageAt(image);
    if (!m->flip || !im || m->set.cell_w < 1) return image;
    char name[256];
    sprintf_s(name, sizeof(name), "#flip %d %s", m->set.cell_w, m->set.image);
    mag_flip_from = im;
    mag_flip_w = m->set.cell_w;
    const int flipped = MagMakeImage(name, im->width, im->height, MagFillFlipped);
    const MagImage* out = MagImageAt(flipped);
    if (!out) return image;
    im = MagImageAt(image);
    for (int i = 0; i < 32; ++i)
        if (made[i].image == flipped + 1 || !made[i].image) {
            if (made[i].from != im->pixels && out->width == im->width && out->height == im->height)
                MagFillFlipped(out->pixels, out->width, out->height); // kaynak resim yeniden yuklendi (editor)
            made[i].image = flipped + 1, made[i].from = im->pixels;
            break;
        }
    return flipped;
}
static bool MagTilemapParse(char* text, const char* file, MagTileMap* m, char* error, size_t cap) {
    MagTilesFree(m);
    m->room = INT_MIN;
    char* cursor = text;
    static char* w[MAG_TILE_GRID + 8];
    int line = 0, n;
    bool header = false;
    MagTileLayer* layer = NULL;
    char set_ref[96] = "";
    while ((n = MagTileWords(&cursor, w, MAG_TILE_GRID + 8, &line)) > 0) {
        if (!header) {
            if (n != 2 || strcmp(w[0], "MAG_TILEMAP") || strcmp(w[1], "1"))
                return MagTilesFailAt(error, cap, file, line, "MAG_TILEMAP 1 expected");
            header = true;
            continue;
        }
        if (!strcmp(w[0], "tileset")) {
            if (n != 2 || strlen(w[1]) >= sizeof(set_ref) || set_ref[0])
                return MagTilesFailAt(error, cap, file, line, "tileset @tileset.id (once, before layers)");
            strcpy_s(set_ref, sizeof(set_ref), w[1]);
            const char* set_file = MagContentPath(set_ref, MAG_CONTENT_TILESET);
            if (!set_file)
                return MagTilesFailAt(error, cap, file, line, "unknown tileset (project.mag: tileset tileset.id tilesets/x.mag)");
            static char set_text[1 << 17]; // editorun yazdigi en buyuk karo seti (64 KB) de sigar
            if (!MagReadDataText(set_file, set_text, sizeof(set_text)))
                return MagTilesFailAt(error, cap, set_file, 0, "cannot read tileset");
            if (!MagTilesetParse(set_text, set_file, &m->set, error, cap)) return false;
        } else if (!strcmp(w[0], "grid")) {
            int c = n == 3 ? atoi(w[1]) : 0, r = n == 3 ? atoi(w[2]) : 0;
            if (m->columns || c < 1 || r < 1 || c > MAG_TILE_GRID || r > MAG_TILE_GRID)
                return MagTilesFailAt(error, cap, file, line, "grid columns rows (1..512, once, before layers)");
            m->columns = c;
            m->rows = r;
        } else if (!strcmp(w[0], "flip")) {
            if (n != 1)
                return MagTilesFailAt(error, cap, file, line, "flip (no value: tile pictures are drawn left to right reversed)");
            m->flip = true;
        } else if (!strcmp(w[0], "origin")) {
            if (n != 3) return MagTilesFailAt(error, cap, file, line, "origin x y");
            m->x = (f32)atof(w[1]);
            m->y = (f32)atof(w[2]);
        } else if (!strcmp(w[0], "layer")) {
            if (!m->columns) return MagTilesFailAt(error, cap, file, line, "grid before layer");
            bool above = false, hidden = false;
            int parallax = 100, options = 2, kind = 0;
            const char* when = "";
            for (; options < n; ++options) {
                if (!strcmp(w[options], "above"))
                    above = true;
                else if (!strcmp(w[options], "hidden"))
                    hidden = true;
                else if (MagTileKind(w[options]))
                    kind = MagTileKind(w[options]);
                else if (!strcmp(w[options], "parallax") && options + 1 < n) {
                    parallax = atoi(w[++options]);
                    if (parallax < 0 || parallax > 200) break;
                } else if (!strcmp(w[options], "when") && options + 1 < n) {
                    when = w[++options];
                    if (strlen(when) >= 64 || !MagScreenCond(when, NULL)) break;
                } else
                    break;
            }
            if (n < 2 || options != n || strlen(w[1]) >= 32)
                return MagTilesFailAt(error, cap, file, line,
                                      "layer name [above] [hidden] [solid|low|pit] [parallax 0..200] [when CONDITION]");
            if (m->layer_count == MAG_TILE_LAYERS) return MagTilesFailAt(error, cap, file, line, "at most 8 layers");
            for (int i = 0; i < m->layer_count; ++i)
                if (!strcmp(m->layers[i].name, w[1])) return MagTilesFailAt(error, cap, file, line, "duplicate layer name");
            layer = &m->layers[m->layer_count];
            memset(layer, 0, sizeof(*layer));
            layer->cells = malloc((size_t)m->columns * (size_t)m->rows * sizeof(short));
            layer->groups = malloc((size_t)m->columns * (size_t)m->rows);
            ++m->layer_count;
            if (!layer->cells || !layer->groups) return MagTilesFailAt(error, cap, file, line, "out of memory");
            for (int i = 0; i < m->columns * m->rows; ++i) layer->cells[i] = -1;
            memset(layer->groups, -1, (size_t)m->columns * (size_t)m->rows);
            strcpy_s(layer->name, 32, w[1]);
            layer->above = above;
            layer->hidden = hidden;
            layer->kind = (u8)kind;
            layer->parallax = parallax;
            strcpy_s(layer->when, sizeof(layer->when), when);
        } else if (!strcmp(w[0], "row")) {
            if (!layer) return MagTilesFailAt(error, cap, file, line, "layer before row");
            char* end = NULL;
            long r = n >= 2 ? strtol(w[1], &end, 10) : -1;
            if (n < 2 || !end || *end || r < 0 || r >= m->rows)
                return MagTilesFailAt(error, cap, file, line, "row index 0..rows-1");
            if (n - 2 > m->columns) return MagTilesFailAt(error, cap, file, line, "more cells than grid columns");
            for (int k = 2; k < n; ++k) {
                if (!strcmp(w[k], ".")) continue;
                if (w[k][0] == '$') {
                    int g = 0;
                    for (; g < m->set.auto_count; ++g)
                        if (!strcmp(m->set.autos[g].name, w[k] + 1)) break;
                    if (!set_ref[0] || g == m->set.auto_count)
                        return MagTilesFailAt(error, cap, file, line,
                                              "cell $name: auto group of the tileset (tileset record first)");
                    layer->groups[r * m->columns + (k - 2)] = (signed char)g;
                    continue;
                }
                long t = strtol(w[k], &end, 10);
                if (*end || t < 0 || t >= MAG_TILE_KINDS)
                    return MagTilesFailAt(error, cap, file, line, "cell: tile 0..1023 or '.'");
                layer->cells[r * m->columns + (k - 2)] = (short)t;
            }
        } else if (!strcmp(w[0], "event")) {
            if (m->event_count == MAG_TILE_NAMES || n < 4 || n % 2 || strlen(w[1]) >= 32)
                return MagTilesFailAt(error, cap, file, line, "event trigger enter Event [exit Event]");
            int e = m->event_count++;
            strcpy_s(m->events[e].name, 32, w[1]);
            for (int k = 2; k + 1 < n; k += 2) {
                if (strlen(w[k + 1]) >= 64) return MagTilesFailAt(error, cap, file, line, "event name too long");
                if (!strcmp(w[k], "enter"))
                    strcpy_s(m->events[e].enter, 64, w[k + 1]);
                else if (!strcmp(w[k], "exit"))
                    strcpy_s(m->events[e].exit, 64, w[k + 1]);
                else
                    return MagTilesFailAt(error, cap, file, line, "event trigger enter Event [exit Event]");
            }
        } else
            return MagTilesFailAt(error, cap, file, line, "unknown record (tileset, grid, origin, flip, layer, row, event)");
    }
    if (!header) return MagTilesFailAt(error, cap, file, 0, "empty tilemap");
    if (!set_ref[0] || !m->columns || !m->layer_count)
        return MagTilesFailAt(error, cap, file, 0, "tileset, grid and a layer required");
    for (int e = 0; e < m->event_count; ++e) {
        bool known = false;
        for (int t = 0; t < m->set.trigger_count; ++t) known |= !strcmp(m->set.triggers[t], m->events[e].name);
        if (!known) return MagTilesFailAt(error, cap, file, 0, "event names a trigger the tileset does not define");
    }
    m->active = true;
    MagTilesResolve(m);
    return true;
}
// Odanin "tiles" kaydindaki dosya (yoksa NULL).
static const char* MagTilesRecord(const char* room_file, char* out, size_t cap,
                                  f32* mirror) { // mirror: ters ise odanin eni, degilse 0
    static char text[MAG_ROOM_TEXT_BYTES];
    f32 width = 0;
    if (mirror) *mirror = 0;
    if (!room_file || !MagReadRoomText(room_file, text, sizeof(text))) return NULL;
    for (char* cursor = text; *cursor;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* w[4];
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word && n < 4; word = strtok_s(NULL, " \t\r", &context))
            w[n++] = word;
        if (n >= 2 && !strcmp(w[0], "room")) width = (f32)atof(w[1]);
        if ((n == 2 || (n == 3 && !strcmp(w[2], "mirror"))) && !strcmp(w[0], "tiles")) {
            strcpy_s(out, cap, w[1]);
            if (mirror && n == 3) *mirror = width;
            return out;
        }
    }
    return NULL;
}
// Harita yuklu mu (ilk kullanimda odanin verisinden okunur). Hata mag_tiles.error'da; oda kurulurken v2.c bildirir.
// Oyun sirasindaki hucre degisiklikleri (mag_tile_state) bu odaya uygulanir.
static void MagTilesApply(MagTileMap* m) {
    int room = MAG_ROOM_BASE - mag_room_id;
    for (int i = 0; i < mag_tile_state.count; ++i) {
        const MagTileEdit* e = &mag_tile_state.edits[i];
        if (e->room != room || e->layer < 0 || e->layer >= m->layer_count || e->column < 0 || e->row < 0 ||
            e->column >= m->columns || e->row >= m->rows)
            continue;
        int at = e->row * m->columns + e->column;
        m->layers[e->layer].cells[at] = e->tile;
        m->layers[e->layer].groups[at] = -1;
    }
    if (mag_tile_state.count) MagTilesResolve(m);
    m->applied = mag_tile_state;
}
static void MagTilesMask(void);
static bool MagTilesSameEdits(void) {
    return mag_tiles.applied.count == mag_tile_state.count &&
           !memcmp(mag_tiles.applied.edits, mag_tile_state.edits, sizeof(MagTileEdit) * (size_t)mag_tile_state.count);
}
static bool MagTilesReady(void) {
    if (mag_tiles.room == mag_room_id && MagTilesSameEdits()) return mag_tiles.active;
    MagTilesFree(&mag_tiles);
    mag_tiles.room = mag_room_id;
    mag_tiles.error[0] = 0;
    const char* room_file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
    char file[256];
    f32 mirror = 0;
    if (!MagTilesRecord(room_file, file, sizeof(file), &mirror)) {
        mag_tiles.applied = mag_tile_state;
        return false;
    }
    char* text = malloc(MAG_TILE_TEXT);
    if (!text) {
        strcpy_s(mag_tiles.error, sizeof(mag_tiles.error), "TILES: out of memory");
        return false;
    }
    bool ok = MagReadDataTextDisk(file, text, MAG_TILE_TEXT);
    if (!ok)
        MagTilesFailAt(mag_tiles.error, sizeof(mag_tiles.error), file, 0, "cannot read tilemap (data/... .mag, at most 1 MiB)");
    else {
        char error[200] = "";
        ok = MagTilemapParse(text, file, &mag_tiles, error, sizeof(error));
        mag_tiles.room = mag_room_id;
        if (ok && mirror > 0) MagTilesMirror(&mag_tiles, mirror);
        if (!ok) {
            MagTilesFree(&mag_tiles);
            strcpy_s(mag_tiles.error, sizeof(mag_tiles.error), error);
        }
    }
    free(text);
    if (mag_tiles.active) {
        MagTilesApply(&mag_tiles);
        for (int i = 0; i < mag_tiles.layer_count; ++i) mag_tiles.layers[i].off = !MagWhenHolds(mag_tiles.layers[i].when);
        MagTilesMask();
    } else
        mag_tiles.applied = mag_tile_state;
    return mag_tiles.active;
}
// Kamera bolgeleri (Asama 25.4b): oda kaydi "camera x y w h". Oyuncu bolgedeyken izleyen kamera bolgenin icinde kalir
// (bolge gorusten kucukse ortalanir). Oda verisinden okunur (durum degil); oda kurulunca yeniden okunur.
static struct {
    int room, count;
    f32 r[16][4], zoom[16], room_zoom;
} mag_camera_zones = {INT_MIN}; // zoom: bolgenin olcegi (1 = odanin)
static void MagCameraZonesLoad(void) {
    mag_camera_zones.room = mag_room_id;
    mag_camera_zones.count = 0;
    mag_camera_zones.room_zoom = 1;
    const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
    static char text[MAG_ROOM_TEXT_BYTES];
    if (!file || !MagReadRoomText(file, text, sizeof(text))) return;
    for (char* cursor = text; *cursor;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0; // yorum (v2 ile ayni)
        float x, y, w, h, zoom = 0;
        char extra;
        if (sscanf_s(row, "camera_zoom %f %c", &zoom, &extra, (unsigned)1) == 1 && zoom >= 25 && zoom <= 400)
            mag_camera_zones.room_zoom = zoom / 100.0f;
        int got = sscanf_s(row, "camera %f %f %f %f zoom %f %c", &x, &y, &w, &h, &zoom, &extra, (unsigned)1);
        if (mag_camera_zones.count < 16 && (got == 4 || got == 5) && w > 0 && h > 0) {
            f32* z = mag_camera_zones.r[mag_camera_zones.count];
            z[0] = x;
            z[1] = y;
            z[2] = w;
            z[3] = h;
            mag_camera_zones.zoom[mag_camera_zones.count++] = got == 5 && zoom >= 25 && zoom <= 400 ? zoom / 100.0f : 0;
        }
    }
}
static void MagCameraZoneClamp(f32* x, f32* y) {
    if (mag_camera_zones.room != mag_room_id) MagCameraZonesLoad();
    f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height, vw = MagViewWorldW(),
        vh = MagViewWorldH();
    for (int i = 0; i < mag_camera_zones.count; ++i) {
        const f32* z = mag_camera_zones.r[i];
        if (px < z[0] || py < z[1] || px >= z[0] + z[2] || py >= z[1] + z[3]) continue;
        *x = z[2] <= vw ? z[0] + (z[2] - vw) * 0.5f : Clamp(*x, z[0], z[0] + z[2] - vw);
        *y = z[3] <= vh ? z[1] + (z[3] - vh) * 0.5f : Clamp(*y, z[1], z[1] + z[3] - vh);
        return;
    }
}
// Kamera olcegi hedefi: oyuncunun icinde oldugu olcekli bolge, yoksa odanin olcegi; kodla verilen olcekle carpilir.
static f32 MagCameraZoomTarget(void) {
    if (mag_camera_zones.room != mag_room_id) MagCameraZonesLoad();
    f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height, zoom = mag_camera_zones.room_zoom;
    for (int i = 0; i < mag_camera_zones.count; ++i) {
        const f32* z = mag_camera_zones.r[i];
        if (mag_camera_zones.zoom[i] > 0 && px >= z[0] && py >= z[1] && px < z[0] + z[2] && py < z[1] + z[3]) {
            zoom = mag_camera_zones.zoom[i];
            break;
        }
    }
    return zoom * mag_camera_scale;
}
// Adimda: gorunen olcek hedefe yumusakca gider (oda degisince hemen).
static void MagCameraZoomTick(f32 dt) {
    f32 target = MagCameraZoomTarget();
    if (mag_camera_zoom_room != mag_room_id) {
        mag_camera_zoom_room = mag_room_id;
        mag_camera_zoom_now = target;
    } else
        mag_camera_zoom_now += (target - mag_camera_zoom_now) * fminf(1, dt * 6);
    if (fabsf(target - mag_camera_zoom_now) < 0.002f) mag_camera_zoom_now = target;
    MagUpdateCamera();
}
static void MagTilesInvalidate(void) {
    MagTilesFree(&mag_tiles);
    mag_tiles.room = INT_MIN;
    mag_camera_zones.room = INT_MIN;
}

// --- Sorgular ----------------------------------------------------------------------------------------------------------
static bool MagTileCell(f32 x, f32 y, int* c, int* r) {
    f32 fc = floorf((x - mag_tiles.x) / mag_tiles.set.size_w), fr = floorf((y - mag_tiles.y) / mag_tiles.set.size_h);
    if (fc < 0 || fr < 0 || fc >= (f32)mag_tiles.columns || fr >= (f32)mag_tiles.rows) return false;
    *c = (int)fc;
    *r = (int)fr;
    return true;
}
// Hucrenin butun katmanlardaki ozellikleri (bayraklar birlesir; zemin ve tetik ustteki katmandan).
static u8 MagTileFlags(int c, int r, int* floor, int* trigger) {
    u8 flags = 0;
    if (floor) *floor = -1;
    if (trigger) *trigger = -1;
    for (int i = 0; i < mag_tiles.layer_count; ++i) {
        if (mag_tiles.layers[i].parallax != 100 || mag_tiles.layers[i].off) continue; // arka plan katmani dunyada degil
        int g = mag_tiles.layers[i].groups[r * mag_tiles.columns + c];
        if (g >= 0) flags |= mag_tiles.set.autos[g].kind; // kenar kuralindan carpisma
        int t = mag_tiles.layers[i].cells[r * mag_tiles.columns + c];
        if (t < 0) continue;
        flags |= mag_tiles.set.flags[t];
        flags |= mag_tiles.layers[i].kind; // duvar katmani (25.4e), alcak engel ve cukur katmani
        if (floor && mag_tiles.set.floor[t] >= 0) *floor = mag_tiles.set.floor[t];
        if (trigger && mag_tiles.set.trigger[t] >= 0) *trigger = mag_tiles.set.trigger[t];
    }
    return flags;
}
// Harita kurulunca ve SetTile'dan sonra: butun hucrelerin ozellikleri tek dizide.
static void MagTilesMask(void) {
    size_t cells = (size_t)mag_tiles.columns * (size_t)mag_tiles.rows;
    if (!mag_tiles.mask) mag_tiles.mask = malloc(cells ? cells : 1);
    if (!mag_tiles.mask) return;
    for (int r = 0; r < mag_tiles.rows; ++r)
        for (int c = 0; c < mag_tiles.columns; ++c) mag_tiles.mask[r * mag_tiles.columns + c] = MagTileFlags(c, r, NULL, NULL);
}
// Katman oyuncunun ayaginin altinda gecilmez hucre getirir mi (kosulu yeni tutan katman oyuncu cekilene kadar bekler).
static bool MagTilesOnPlayer(const MagTileLayer* l) {
    if (!mag_player.active || l->parallax != 100) return false;
    const f32 y = mag_player.y + mag_player.height * 0.8f;
    int c0, r0, c1, r1;
    if (!MagTileCell(mag_player.x, y, &c0, &r0) ||
        !MagTileCell(mag_player.x + mag_player.width - 0.01f, mag_player.y + mag_player.height - 0.01f, &c1, &r1))
        return false;
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            const int at = r * mag_tiles.columns + c, g = l->groups[at], t = l->cells[at];
            u8 kind = g >= 0 ? mag_tiles.set.autos[g].kind : 0;
            if (t >= 0) kind |= mag_tiles.set.flags[t] | l->kind;
            if (kind & (MAG_TILE_SOLID | MAG_TILE_LOW | MAG_TILE_PIT)) return true;
        }
    return false;
}
// Kosullu katmanlar (layer ... when GAME.gece): adim ve kare basinda, durumdan hesaplanir.
static void MagTilesConditions(void) {
    if (!MagTilesReady()) return;
    bool changed = false;
    for (int i = 0; i < mag_tiles.layer_count; ++i) {
        MagTileLayer* l = &mag_tiles.layers[i];
        const bool off = l->when[0] && !MagWhenHolds(l->when);
        if (off == l->off || (!off && MagTilesOnPlayer(l))) continue;
        l->off = off;
        changed = true;
    }
    if (changed) MagTilesMask();
}
static bool MagTileBlocks(int c, int r, int block) {
    if (c < 0 || r < 0 || c >= mag_tiles.columns || r >= mag_tiles.rows) return false;
    return ((mag_tiles.mask ? mag_tiles.mask[r * mag_tiles.columns + c] : MagTileFlags(c, r, NULL, NULL)) & block) != 0;
}
int TileAt(const char* layer, f32 x, f32 y) {
    if (!layer || !isfinite(x) || !isfinite(y)) return -1;
    if (!MagTilesReady()) return -1;
    int c, r;
    if (!MagTileCell(x, y, &c, &r)) return -1;
    for (int i = 0; i < mag_tiles.layer_count; ++i)
        if (!strcmp(mag_tiles.layers[i].name, layer)) return mag_tiles.layers[i].cells[r * mag_tiles.columns + c];
    return -1;
}
// Oyun sirasinda hucre degistirir (kapi acmak, duvar yikmak). Degisiklik kayit durumudur: kayitla gelir, geri sarmada geri
// doner. tile -1 hucreyi bosaltir. Otomatik doseme komsulari yeniden cozulur.
static bool MagTileFail(const char* text) {
    strcpy_s(mag_tiles.error, sizeof(mag_tiles.error), text);
    return false;
}
bool SetTile(const char* layer, f32 x, f32 y, int tile) {
    if (!layer || !isfinite(x) || !isfinite(y) || tile < -1 || tile >= MAG_TILE_KINDS)
        return MagTileFail("SETTILE: LAYER, POINT AND TILE -1..1023 REQUIRED");
    if (!MagTilesReady()) return MagTileFail("SETTILE: ROOM HAS NO TILEMAP");
    int c, r, index = -1;
    if (!MagTileCell(x, y, &c, &r)) return MagTileFail("SETTILE: POINT OUTSIDE THE MAP");
    for (int i = 0; i < mag_tiles.layer_count; ++i)
        if (!strcmp(mag_tiles.layers[i].name, layer)) index = i;
    if (index < 0) return MagTileFail("SETTILE: UNKNOWN LAYER");
    MagTileEdit edit = {(short)(MAG_ROOM_BASE - mag_room_id), (short)index, (short)c, (short)r, (short)tile};
    int slot = -1;
    for (int i = 0; i < mag_tile_state.count; ++i) {
        const MagTileEdit* e = &mag_tile_state.edits[i];
        if (e->room == edit.room && e->layer == edit.layer && e->column == c && e->row == r) slot = i;
    }
    if (slot < 0) {
        if (mag_tile_state.count == MAG_TILE_EDITS) return MagTileFail("SETTILE: AT MOST 256 CHANGED CELLS PER GAME");
        slot = mag_tile_state.count++;
    }
    mag_tile_state.edits[slot] = edit;
    int at = r * mag_tiles.columns + c;
    mag_tiles.layers[index].cells[at] = (short)tile;
    mag_tiles.layers[index].groups[at] = -1;
    MagTilesResolve(&mag_tiles);
    MagTilesMask();
    mag_tiles.applied = mag_tile_state;
    return true;
}
static bool MagTilesLadder(f32 x, f32 y) {
    int c, r;
    return MagTilesReady() && MagTileCell(x, y, &c, &r) && (MagTileFlags(c, r, NULL, NULL) & MAG_TILE_LADDER);
}
bool Climbing(void) {
    return mag_player.active && MagTilesLadder(mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height - 1);
}
// Ayak noktasinin zemin adi (yoksa NULL); v2.c MagFloorAt oda zemininin ustune, alanin altina koyar.
static const char* MagTileFloorName(f32 x, f32 y) {
    int c, r, floor;
    if (!MagTilesReady() || !MagTileCell(x, y, &c, &r)) return NULL;
    MagTileFlags(c, r, &floor, NULL);
    return floor >= 0 ? mag_tiles.set.floors[floor] : NULL;
}
// Dikdortgen gecilmez bir hucreye degiyor mu (nesne yerlestirme ve aktor hareketi).
static bool MagTilesHit(f32 x, f32 y, f32 w, f32 d, int block) {
    int c0 = (int)floorf((x - mag_tiles.x) / mag_tiles.set.size_w),
        c1 = (int)floorf((x + w - 0.001f - mag_tiles.x) / mag_tiles.set.size_w);
    int r0 = (int)floorf((y - mag_tiles.y) / mag_tiles.set.size_h),
        r1 = (int)floorf((y + d - 0.001f - mag_tiles.y) / mag_tiles.set.size_h);
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c)
            if (MagTileBlocks(c, r, block)) return true;
    return false;
}
static bool MagTilesRect(f32 x, f32 y, f32 w, f32 d, int block) {
    return w > 0 && d > 0 && MagTilesReady() && MagTilesHit(x, y, w, d, block);
}
// w x d kutusu a'dan b'ye duz giderken engele degiyor mu (dusmanin yol aramasi). Yarim hucre adimli ornekleme; baslangic
// kutusu sayilmaz (icinde dogan cikabilir).
static bool MagTilesPath(f32 ax, f32 ay, f32 bx, f32 by, f32 w, f32 d, int block) {
    if (!MagTilesReady()) return false;
    f32 dx = bx - ax, dy = by - ay, step = fminf(mag_tiles.set.size_w, mag_tiles.set.size_h) * 0.5f;
    int n = (int)ceilf(sqrtf(dx * dx + dy * dy) / step);
    if (n < 1) return MagTilesHit(bx + 0.01f, by + 0.01f, w - 0.02f, d - 0.02f, block);
    for (int i = 1; i <= n; ++i) {
        f32 t = (f32)i / (f32)n;
        if (MagTilesHit(ax + dx * t + 0.01f, ay + dy * t + 0.01f, w - 0.02f, d - 0.02f, block)) return true;
    }
    return false;
}
// Gorus ve vurus cizgisi: gecilmez hucre keser (alcak engel ve cukur kesmez). Uclarin kendi hucreleri sayilmaz: duvara
// yaslanan karakter duvarin icinden bakiyormus gibi olmasin.
static bool MagTilesSight(f32 ax, f32 ay, f32 bx, f32 by) {
    if (!MagTilesReady()) return false;
    f32 dx = bx - ax, dy = by - ay, sw = mag_tiles.set.size_w, sh = mag_tiles.set.size_h;
    int n = (int)ceilf(sqrtf(dx * dx + dy * dy) / (fminf(sw, sh) * 0.25f));
    int ac = (int)floorf((ax - mag_tiles.x) / sw), ar = (int)floorf((ay - mag_tiles.y) / sh);
    int bc = (int)floorf((bx - mag_tiles.x) / sw), br = (int)floorf((by - mag_tiles.y) / sh);
    for (int i = 1; i < n; ++i) {
        f32 t = (f32)i / (f32)n;
        int c = (int)floorf((ax + dx * t - mag_tiles.x) / sw), r = (int)floorf((ay + dy * t - mag_tiles.y) / sh);
        if ((c == ac && r == ar) || (c == bc && r == br)) continue;
        if (MagTileBlocks(c, r, MAG_TILE_SOLID)) return true;
    }
    return false;
}
// Oyuncu ayak kutusunun eksen taramasi (exploration.c MagMoveFeet): onundeki ilk gecilmez hucrenin kenarinda durur.
// Baslangicta zaten degilen hucreler engel sayilmaz (icine dogan oyuncu cikabilir).
static f32 MagTilesSweepX(f32 x, f32 next, f32 width, f32 top, f32 bottom, int block) {
    if (next == x || !MagTilesReady()) return next;
    f32 sw = mag_tiles.set.size_w, sh = mag_tiles.set.size_h;
    int r0 = (int)floorf((top - mag_tiles.y) / sh), r1 = (int)floorf((bottom - 0.001f - mag_tiles.y) / sh);
    if (next > x) {
        int c0 = (int)floorf((x + width - mag_tiles.x) / sw), c1 = (int)floorf((next + width - 0.001f - mag_tiles.x) / sw);
        for (int c = c0; c <= c1; ++c) {
            f32 edge = mag_tiles.x + (f32)c * sw;
            if (edge < x + width) continue;
            for (int r = r0; r <= r1; ++r)
                if (MagTileBlocks(c, r, block)) return edge - width;
        }
    } else {
        int c0 = (int)floorf((x - 0.001f - mag_tiles.x) / sw), c1 = (int)floorf((next - mag_tiles.x) / sw);
        for (int c = c0; c >= c1; --c) {
            f32 edge = mag_tiles.x + (f32)(c + 1) * sw;
            if (edge > x) continue;
            for (int r = r0; r <= r1; ++r)
                if (MagTileBlocks(c, r, block)) return edge;
        }
    }
    return next;
}
// y: oyuncunun ust kenari, height: boyu, foot: ayak kutusunun derinligi; [left,right) yatay aralik.
static f32 MagTilesSweepY(f32 y, f32 next, f32 height, f32 foot, f32 left, f32 right, int block) {
    if (next == y || !MagTilesReady()) return next;
    f32 sw = mag_tiles.set.size_w, sh = mag_tiles.set.size_h;
    int c0 = (int)floorf((left - mag_tiles.x) / sw), c1 = (int)floorf((right - 0.001f - mag_tiles.x) / sw);
    if (next > y) {
        f32 bottom = y + height;
        int r0 = (int)floorf((bottom - mag_tiles.y) / sh), r1 = (int)floorf((next + height - 0.001f - mag_tiles.y) / sh);
        for (int r = r0; r <= r1; ++r) {
            f32 edge = mag_tiles.y + (f32)r * sh;
            if (edge < bottom) continue;
            for (int c = c0; c <= c1; ++c)
                if (MagTileBlocks(c, r, block)) return edge - height;
        }
    } else {
        f32 top = y + height - foot;
        int r0 = (int)floorf((top - 0.001f - mag_tiles.y) / sh), r1 = (int)floorf((next + height - foot - mag_tiles.y) / sh);
        for (int r = r0; r >= r1; --r) {
            f32 edge = mag_tiles.y + (f32)(r + 1) * sh;
            if (edge > top) continue;
            for (int c = c0; c <= c1; ++c)
                if (MagTileBlocks(c, r, block)) return edge - height + foot;
        }
    }
    return next;
}
// Adim sonu (exploration.c): ayak noktasi tetik degistirdiyse cikis/giris olayi; gizlenme hucresinde E saklar.
// Durum tutmaz: onceki konum adimin basindaki oyuncu konumudur (kayit ve geri sarmada ayni sonuc).
static int MagTileTriggerAt(f32 x, f32 y) {
    int c, r, t;
    if (!MagTileCell(x, y, &c, &r)) return -1;
    MagTileFlags(c, r, NULL, &t);
    return t;
}
static void MagTilesStep(f32 before_x, f32 before_y) {
    if (!mag_player.active || !MagTilesReady()) return;
    f32 fx = mag_player.width * 0.5f, fy = mag_player.height - 1;
    int was = MagTileTriggerAt(before_x + fx, before_y + fy), now = MagTileTriggerAt(mag_player.x + fx, mag_player.y + fy);
    if (was != now)
        for (int e = 0; e < mag_tiles.event_count; ++e) {
            if (was >= 0 && !strcmp(mag_tiles.events[e].name, mag_tiles.set.triggers[was])) MagKitFire(mag_tiles.events[e].exit);
            if (now >= 0 && !strcmp(mag_tiles.events[e].name, mag_tiles.set.triggers[now])) MagKitFire(mag_tiles.events[e].enter);
        }
    int c, r;
    if (!mag_kit.hidden && !mag_use_consumed && !mag_modal_frame && MagActionPressed(INPUT_USE) &&
        MagTileCell(mag_player.x + fx, mag_player.y + fy, &c, &r) && (MagTileFlags(c, r, NULL, NULL) & MAG_TILE_HIDE)) {
        MagKitUseHide(0);
        mag_use_consumed = true;
    }
}

// --- Cizim -------------------------------------------------------------------------------------------------------------
// Bir hucrenin ekrandaki dortgeni (MAG_FRAME_IMAGE ile ayni anlam). Komut: image katman, x/y kamera, w yakinlastirma,
// width/height gorus boyu. cursor 0'dan baslar; gorunen dolu hucreleri sirayla verir.
typedef struct {
    int image, sx, sy, width, height;
    f32 x, y, kx, ky;
} MagTileQuad;
static bool MagTilesNext(const MagFrameCommand* cmd, int* cursor, MagTileQuad* q) {
    if (!mag_tiles.active || cmd->image < 0 || cmd->image >= mag_tiles.layer_count || cmd->w <= 0) return false;
    const MagTileset* s = &mag_tiles.set;
    const MagTileLayer* layer = &mag_tiles.layers[cmd->image];
    if (layer->hidden || layer->off) return false;
    int image = MagTilesSheet(&mag_tiles);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (!im || im->width < s->cell_w) return false;
    int per_row = im->width / s->cell_w;
    f32 zoom = cmd->w, cx = cmd->x * (f32)layer->parallax / 100.0f,
        cy = cmd->y * (f32)layer->parallax / 100.0f; // paralaks: kameranin yuzdesi
    uint64_t ms = (uint64_t)cmd->sx * 1000u / 60u; // canli hucre saati: komuttaki oyun adimi
    int c0 = (int)floorf((cx - mag_tiles.x) / s->size_w),
        c1 = (int)floorf((cx + (f32)cmd->width / zoom - mag_tiles.x) / s->size_w);
    int r0 = (int)floorf((cy - mag_tiles.y) / s->size_h),
        r1 = (int)floorf((cy + (f32)cmd->height / zoom - mag_tiles.y) / s->size_h);
    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= mag_tiles.columns) c1 = mag_tiles.columns - 1;
    if (r1 >= mag_tiles.rows) r1 = mag_tiles.rows - 1;
    int span = c1 - c0 + 1;
    if (span <= 0 || r1 < r0) return false;
    for (;;) {
        int k = (*cursor)++, r = r0 + k / span, c = c0 + k % span;
        if (r > r1) return false;
        int t = layer->cells[r * mag_tiles.columns + c];
        if (t < 0) continue;
        int a = s->anim_of[t];
        if (a >= 0) t = s->anims[a].frames[(ms / (uint64_t)s->anims[a].ms) % (uint64_t)s->anims[a].count];
        int tx = t % per_row, ty = t / per_row;
        if ((ty + 1) * s->cell_h > im->height) continue;
        // Komsu hucreler ortak tam sayi kenari paylasir: dikis boslugu olmaz.
        f32 left = floorf((mag_tiles.x + (f32)c * s->size_w - cx) * zoom),
            right = floorf((mag_tiles.x + (f32)(c + 1) * s->size_w - cx) * zoom);
        f32 top = floorf((mag_tiles.y + (f32)r * s->size_h - cy) * zoom),
            bottom = floorf((mag_tiles.y + (f32)(r + 1) * s->size_h - cy) * zoom);
        if (right <= left || bottom <= top) continue;
        q->image = image;
        q->sx = tx * s->cell_w;
        q->sy = ty * s->cell_h;
        q->width = s->cell_w;
        q->height = s->cell_h;
        q->x = left;
        q->y = top;
        q->kx = (right - left + 0.01f) / (f32)s->cell_w;
        q->ky = (bottom - top + 0.01f) / (f32)s->cell_h;
        return true;
    }
}
static bool MagFrameTiles(int layer) {
    if (!mag_frame.recording) return false;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_TILES);
    if (c) {
        c->image = layer;
        c->x = MagRenderCameraX();
        c->y = MagRenderCameraY();
        c->w = MagCameraZoom();
        c->width = mag_view_w;
        c->height = mag_view_h;
        c->sx = (int)(mag_sim_tick & 0x7FFFFFFF);
    }
    return true;
}
static void MagTilesRaster(const MagFrameCommand* c) {
    int cursor = 0;
    MagTileQuad q;
    while (MagTilesNext(c, &cursor, &q)) MagDrawImageScaledRaw(q.image, q.sx, q.sy, q.width, q.height, q.x, q.y, q.kx, q.ky);
}
// Oda cizimi (exploration.c): once alttaki katmanlar, nesnelerden sonra "above" katmanlar. Katman basina tek komut.
static void MagDrawTiles(bool above) {
    if (!MagTilesReady()) return;
    for (int i = 0; i < mag_tiles.layer_count; ++i) {
        if (mag_tiles.layers[i].above != above || mag_tiles.layers[i].hidden || mag_tiles.layers[i].off) continue;
        if (MagFrameTiles(i)) continue;
        MagFrameCommand c = {0};
        c.image = i;
        c.x = MagRenderCameraX();
        c.y = MagRenderCameraY();
        c.w = MagCameraZoom();
        c.width = mag_view_w;
        c.height = mag_view_h;
        c.sx = (int)(mag_sim_tick & 0x7FFFFFFF);
        MagTilesRaster(&c); // kare listesi disinda (eski tek adim arayuzu): hemen ciz
    }
}
