#include <stdarg.h>
// Oda yapisi sahnede: kapi (door), alan (area), duvar (walls) ve baslik (title) oda kayitlarinda (ed.extras) durur.
// Editor bu satirlari ayristirir ve degistirir; diger kayitlar, sira ve yorumlar korunur. Her degisiklik tek geri alma adimidir.
// Olcuyu motor belirler (exploration.c MagDoorFn): duvar 32 px, kapi kenar boyunca 120 px; kapi icin duvar sart.
typedef struct {
    int row, side, offset;
    char target[64], use[64], lock[64], image[64], when[64];
} EdDoor; // when: kosul tutmuyorsa kapi kapali (Eksikler 16); lock: anahtar esyasi (@item.x), bos: kilitsiz; image: kapinin gorseli (25.7b), bos: motorun kutusu
typedef struct {
    int row, x, y, w, d;
    char name[32], enter[64], exit[64], floor[32];
} EdArea; // floor: adim sesi zemini (19.3)
enum { ED_PICK_NONE, ED_PICK_DOOR, ED_PICK_AREA, ED_PICK_SPAWN };
enum { ED_WALL = 32, ED_DOOR_SPAN = 120 };
static const char* ed_sides[] = {"left", "right", "top", "bottom"}; // MagSide sirasi
static EdDoor ed_doors[ED_DOOR_LIMIT];
static EdArea ed_areas[ED_AREA_LIMIT];
static int ed_door_count, ed_area_count;
// Sablondan yerlestirme (Asama 21.5): "spawn ad x y @template.ad [alan=deger ...]". Farklar nesneye ozeldir: sablon degisince
// farki olmayan alanlar yeni degeri alir, farklar korunur. Tur, olcu ve renk cizim icin sablondan cozulur (resolved).
enum { ED_WORDS = 40, ED_SPAWN_OVER = 11 }; // motor: oda kaydi en cok 16 kelime = spawn + 4 + 11 fark; flee 40 (16 durak)
typedef struct {
    int row, x, y, over, kind, w, d;
    u32 color;
    bool resolved;
    char name[32], ref[64], key[ED_SPAWN_OVER][24], value[ED_SPAWN_OVER][48];
} EdSpawn;
static EdSpawn ed_spawns[ED_SPAWN_LIMIT];
static int ed_spawn_count;
static const char ed_spawn_full[] = "Bu yaratıkta en çok 11 fark olabilir: şablonu düzenle ya da varyant yap.";
static int EdSpawnFieldRows(int index, char rows[][160], int cap); // editor_templates.c
static const char* EdTplSlot(const char* key); // editor_templates.c (patrol/guard/follow tek alan)
// Satiri kelimelere boler (yorum atilir). Donus: kelime sayisi.
static int EdWords(const char* line, char* copy, size_t cap, char* w[ED_WORDS]) {
    strcpy_s(copy, cap, line);
    char* hash = strchr(copy, '#');
    if (hash) *hash = 0;
    int n = 0;
    char* context = NULL;
    for (char* t = strtok_s(copy, " \t\r", &context); t && n < ED_WORDS; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
    return n;
}
// Ikinci kelimesi odadaki bir ad olan kayitlar (ad degisince, silinince ve kopyalaninca birlikte gider).
static bool EdNameRecord(const char* word) {
    static const char* const words[] = {"on",        "set",  "mini", "layer", "talk",  "bark", "anim", "body", "force",
                                        "savepoint", "read", "hide", "chase", "light", "pit",  "flee", "break", "when", "arena", "mirror"};
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
        if (!strcmp(word, words[i])) return true;
    return false;
}
// Kaydin k. kelimesi odadaki bir ad mi (ikinci kelimeden baska: kovalamanin tetigi ve kacisi, arenanin alani).
static bool EdNameSlot(char* const* w, int k) {
    if (k == 1) return true;
    if (!strcmp(w[0], "chase")) return k == 2 || (k > 2 && !strcmp(w[k - 1], "escape"));
    return !strcmp(w[0], "arena") && k > 2 && !strcmp(w[k - 1], "area");
}
static int EdSideIndex(const char* name) {
    for (int i = 0; i < 4; ++i)
        if (!strcmp(name, ed_sides[i])) return i;
    return -1;
}
static bool EdWholeNumber(const char* text, int* out) {
    char* end = NULL;
    long v = strtol(text, &end, 10);
    if (!end || end == text || *end || v < -1000000 || v > 1000000) return false;
    *out = (int)v;
    return true;
}
// Kayit metninden kapi/alan listesi ve duvar bilgisi. Bozuk kapi/alan satiri false dondurur (row: satir).
static bool EdParseStructure(const char* extras, EdDoor* doors, int* door_count, EdArea* areas, int* area_count, bool* walls,
                             int* bad_row) {
    int dn = 0, an = 0, row = 0;
    bool wall = false, ok = true;
    const char* p = extras;
    *bad_row = -1;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512], copy[512];
        size_t len = (size_t)(end - p);
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            char* w[ED_WORDS];
            int n = EdWords(line, copy, sizeof(copy), w);
            if (n >= 1 && !strcmp(w[0], "walls")) // 25.4e: walls [stil ust yan alt]
                wall = true;
            else if (n && !strcmp(w[0], "door")) {
                EdDoor d = {row, -1, 0, "", "", "", "", ""};
                bool good = n >= 4 && n % 2 == 0 && (d.side = EdSideIndex(w[1])) >= 0 && EdWholeNumber(w[2], &d.offset) &&
                            strlen(w[3]) < 64;
                for (int k = 4; good && k + 1 < n; k += 2) {
                    if (strlen(w[k + 1]) >= 64)
                        good = false;
                    else if (!strcmp(w[k], "use") && !d.use[0])
                        strcpy_s(d.use, 64, w[k + 1]);
                    else if (!strcmp(w[k], "lock") && !d.lock[0])
                        strcpy_s(d.lock, 64, w[k + 1]);
                    else if (!strcmp(w[k], "image") && !d.image[0])
                        strcpy_s(d.image, 64, w[k + 1]);
                    else if (!strcmp(w[k], "when") && !d.when[0])
                        strcpy_s(d.when, 64, w[k + 1]);
                    else
                        good = false;
                }
                if (!good) {
                    if (ok) *bad_row = row;
                    ok = false;
                } else {
                    strcpy_s(d.target, 64, w[3]);
                    if (dn < ED_DOOR_LIMIT) doors[dn++] = d;
                }
            } else if (n && !strcmp(w[0], "area")) {
                EdArea a = {row, 0, 0, 0, 0, "", "", ""};
                bool good = n >= 6 && !((n - 6) % 2) && strlen(w[1]) < 32 && EdWholeNumber(w[2], &a.x) &&
                            EdWholeNumber(w[3], &a.y) && EdWholeNumber(w[4], &a.w) && EdWholeNumber(w[5], &a.d);
                if (good) {
                    strcpy_s(a.name, 32, w[1]);
                    for (int k = 6; k + 1 < n && good; k += 2) {
                        if (strlen(w[k + 1]) >= 64)
                            good = false;
                        else if (!strcmp(w[k], "enter"))
                            strcpy_s(a.enter, 64, w[k + 1]);
                        else if (!strcmp(w[k], "exit"))
                            strcpy_s(a.exit, 64, w[k + 1]);
                        else if (!strcmp(w[k], "floor") && strlen(w[k + 1]) < 32)
                            strcpy_s(a.floor, 32, w[k + 1]);
                        else
                            good = false;
                    }
                }
                if (!good) {
                    if (ok) *bad_row = row;
                    ok = false;
                } else if (an < ED_AREA_LIMIT)
                    areas[an++] = a;
            }
        }
        p = *end ? end + 1 : end;
        ++row;
    }
    *door_count = dn;
    *area_count = an;
    *walls = wall;
    return ok;
}
// Spawn satiri: degerler dosyada virgulle (patrol=80,0), modelde bosluklu (sablon dosyasindaki gibi).
static bool EdSpawnParse(char** w, int n, int row, EdSpawn* s) {
    *s = (EdSpawn){0};
    s->row = row;
    if (n < 5 || n - 5 > ED_SPAWN_OVER || strlen(w[1]) >= 32 || strlen(w[4]) >= 64 || !EdWholeNumber(w[2], &s->x) ||
        !EdWholeNumber(w[3], &s->y))
        return false;
    strcpy_s(s->name, 32, w[1]);
    strcpy_s(s->ref, 64, w[4]);
    for (int k = 5; k < n; ++k) {
        const char* eq = strchr(w[k], '=');
        if (!eq || eq == w[k] || !eq[1] || (size_t)(eq - w[k]) >= 24 || strlen(eq + 1) >= 48) return false;
        memcpy(s->key[s->over], w[k], (size_t)(eq - w[k]));
        s->key[s->over][eq - w[k]] = 0;
        strcpy_s(s->value[s->over], 48, eq + 1);
        for (char* c = s->value[s->over]; *c; ++c)
            if (*c == ',') *c = ' ';
        ++s->over;
    }
    return true;
}
static int EdParseSpawns(const char* extras, EdSpawn* out, int cap, int* bad_row) {
    int count = 0, row = 0;
    *bad_row = -1;
    for (const char* p = extras; *p; ++row) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512], copy[512];
        size_t len = (size_t)(end - p);
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            char* w[ED_WORDS];
            int n = EdWords(line, copy, sizeof(copy), w);
            if (n && !strcmp(w[0], "spawn")) {
                EdSpawn s;
                if (!EdSpawnParse(w, n, row, &s)) {
                    if (*bad_row < 0) *bad_row = row;
                } else if (count < cap)
                    out[count++] = s;
            }
        }
        p = *end ? end + 1 : end;
    }
    return count;
}
// Motorun proje/veri gorunumu editorun projesiyle ayni olmali (oyun calisirken dokunulmaz).
static void EdEngineData(void) {
    if (!ed.playing) {
        mag_project = ed.project;
        MagDataSession(false);
    }
}
// Sablon + farklar motorun yoluyla cozulur (MagSpawnResolve); hata metni mag_event_error'da.
static bool EdSpawnTemplateOf(const EdSpawn* s, MagTemplate* t) {
    char words[ED_SPAWN_OVER][80];
    char* over[ED_SPAWN_OVER];
    for (int k = 0; k < s->over; ++k) {
        sprintf_s(words[k], 80, "%s=%s", s->key[k], s->value[k]);
        for (char* c = strchr(words[k], '='); *c; ++c)
            if (*c == ' ') *c = ',';
        over[k] = words[k];
    }
    EdEngineData();
    int ordinal = MagContentOrdinal(s->ref, MAG_CONTENT_TEMPLATE);
    if (ordinal < 0) return MagEventFail("unknown template (@template.id)");
    return MagSpawnResolve(ordinal, over, s->over, t);
}
static bool EdSpawnResolve(EdSpawn* s) {
    MagTemplate t;
    s->resolved = false;
    s->kind = 0;
    s->w = 40;
    s->d = 30;
    s->color = 0xC8A050;
    if (!EdSpawnTemplateOf(s, &t)) return false;
    s->resolved = true;
    s->kind = t.kind;
    s->w = t.kind == 1 ? 30 : (int)t.w;
    s->d = t.kind == 1 ? 40 : (int)t.d;
    if (t.set[COLOR])
        s->color = (u32)t.value[COLOR];
    else if (t.kind == 1)
        s->color = MagEnemyColor(MAG_ENEMY_COLOR, t.set[BOSS] || t.set[BOSS_STYLE]); // oyunun varsayilani
    return true;
}
static void EdStructureRefresh(void) {
    bool walls;
    int bad;
    ed_door_count = ed_area_count = ed_spawn_count = 0;
    if (ed.loaded) {
        EdParseStructure(ed.extras, ed_doors, &ed_door_count, ed_areas, &ed_area_count, &walls, &bad);
        ed_spawn_count = EdParseSpawns(ed.extras, ed_spawns, ED_SPAWN_LIMIT, &bad);
        for (int i = 0; i < ed_spawn_count; ++i) EdSpawnResolve(&ed_spawns[i]);
    }
    if ((ed.pick_kind == ED_PICK_DOOR && ed.pick >= ed_door_count) ||
        (ed.pick_kind == ED_PICK_AREA && ed.pick >= ed_area_count) ||
        (ed.pick_kind == ED_PICK_SPAWN && ed.pick >= ed_spawn_count) || ed.pick < 0)
        ed.pick_kind = ED_PICK_NONE;
}
static bool EdWallsOn(void) {
    static EdDoor d[ED_DOOR_LIMIT];
    static EdArea a[ED_AREA_LIMIT];
    int dn, an, bad;
    bool walls = false;
    EdParseStructure(ed.extras, d, &dn, a, &an, &walls, &bad);
    return walls;
}
// Duvar gorunumu ve kalinliklari (25.4e): oda kayitlarindan, motorun okumasiyla ayni. Duvar yoksa kalinlik 0.
static MagWallLook EdWallLook(void) {
    MagWallLook l;
    bool on;
    MagWallParseText(ed.extras, &l, &on);
    if (!on) {
        MagWallDefaults(MAG_WALL_FLAT, &l);
        l.top = l.side = l.bottom = 0;
    }
    return l;
}
static int EdWallThick(int side) { // 0 sol, 1 sag, 2 ust, 3 alt
    MagWallLook l = EdWallLook();
    return (int)(side < 2 ? l.side : side == 2 ? l.top : l.bottom);
}
// Dusman duvarin icinde dogamaz (oyun odayi acmaz): 30x40 govdesi duvarlarin icinde kalir. Nesne ve alan odada kalir.
static void EdSpawnInside(EdSpawn* s) {
    MagWallLook l = EdWallLook();
    bool enemy = s->kind == 1;
    int w = enemy ? 30 : s->w > 0 ? s->w : 1, d = enemy ? 40 : s->d > 0 ? s->d : 1;
    int x0 = enemy ? (int)ceilf(l.side) : 0, y0 = enemy ? (int)ceilf(l.top) : 0;
    int x1 = ed.doc.width - w - x0, y1 = ed.doc.height - d - (enemy ? (int)ceilf(l.bottom) : 0);
    s->x = s->x > x1 ? x1 : s->x, s->y = s->y > y1 ? y1 : s->y;
    s->x = s->x < x0 ? x0 : s->x, s->y = s->y < y0 ? y0 : s->y;
}
// Kapinin kenar boyunca alabilecegi yer: yan duvardaki kapi ust ve alt duvarin arasinda.
static void EdDoorRange(int side, const MagLayout* doc, int* low, int* high) {
    MagWallLook l = EdWallLook();
    int edge = side < 2 ? doc->height : doc->width, a = (int)(side < 2 ? l.top : l.side), b = (int)(side < 2 ? l.bottom : l.side);
    if (a < ED_WALL && side >= 2) a = ED_WALL;
    *low = a + ED_DOOR_SPAN / 2;
    *high = edge - b - ED_DOOR_SPAN / 2;
}
static bool EdAreaNamed(const char* extras, const char* name) {
    static EdDoor d[ED_DOOR_LIMIT];
    static EdArea a[ED_AREA_LIMIT];
    int dn, an, bad;
    bool walls;
    EdParseStructure(extras, d, &dn, a, &an, &walls, &bad);
    for (int i = 0; i < an; ++i)
        if (!strcmp(a[i].name, name)) return true;
    return false;
}
static int EdDoorEdge(int side, const MagLayout* doc) {
    return side < 2 ? doc->height : doc->width;
}
static void EdDoorRect(const EdDoor* door, const MagLayout* doc, int* x, int* y, int* w, int* h) {
    int half = ED_DOOR_SPAN / 2;
    int thick = EdWallThick(door->side);
    if (thick <= 0) thick = ED_WALL;
    if (door->side < 2) {
        *x = door->side == 0 ? 0 : doc->width - thick;
        *y = door->offset - half;
        *w = thick;
        *h = ED_DOOR_SPAN;
    } else {
        *x = door->offset - half;
        *y = door->side == 2 ? 0 : doc->height - thick;
        *w = ED_DOOR_SPAN;
        *h = thick;
    }
}
static bool EdDoorCheck(const EdDoor* door, const MagLayout* doc, bool walls) {
    char text[160];
    if (!walls) return EdFail("Kapı için duvar gerekir: Duvarlar'ı aç.");
    if (door->side < 0 || door->side > 3) return EdFail("Kapının duvarı: left, right, top ya da bottom.");
    int low, high;
    EdDoorRange(door->side, doc, &low, &high);
    if (door->offset < low || door->offset > high) {
        sprintf_s(text, sizeof(text), "Kapının yeri bu duvarda %d ile %d arasında olmalı (%s).", low, high, ed_sides[door->side]);
        return EdFail(text);
    }
    int room = EdFindAsset(door->target);
    if (room < 0 || ed.project.entries[room].type != MAG_CONTENT_ROOM || door->target[0] != '@')
        return EdFail("Kapının hedefi projedeki bir oda olmalı (@room.ad).");
    if (door->lock[0]) {
        int key = EdFindAsset(door->lock);
        if (door->lock[0] != '@' || key < 0 || ed.project.entries[key].type != MAG_CONTENT_ITEM)
            return EdFail("Kapının kilidi projedeki bir eşya olmalı (@item.ad).");
    }
    if (door->use[0] && !EdIdentifier(door->use)) return EdFail("Olay adı: harf, rakam ve _.");
    if (door->image[0]) {
        int image = EdFindAsset(door->image);
        if (door->image[0] != '@' || image < 0 || ed.project.entries[image].type != MAG_CONTENT_IMAGE)
            return EdFail("Kapı görseli projenin görseli olmalı (@image.x).");
    }
    return true;
}
static bool EdAreaCheck(const EdArea* a, const MagLayout* doc, const EdArea* areas, int count, int self) {
    if (!MagLayoutName(a->name)) return EdFail("Alan adı: harf, rakam, _ ya da - (en fazla 31).");
    for (int i = 0; i < doc->count; ++i)
        if (!strcmp(doc->props[i].name, a->name)) return EdFail("Bu ad odadaki bir nesnede kullanılıyor.");
    for (int i = 0; i < count; ++i)
        if (i != self && !strcmp(areas[i].name, a->name)) return EdFail("Bu adda bir alan var: ad odada tek olmalı.");
    if (a->w < 1 || a->d < 1 || a->x < 0 || a->y < 0 || a->x + a->w > doc->width || a->y + a->d > doc->height)
        return EdFail("Alan odanın içinde olmalı.");
    if ((a->enter[0] && !EdIdentifier(a->enter)) || (a->exit[0] && !EdIdentifier(a->exit)))
        return EdFail("Olay adı: harf, rakam ve _.");
    return true;
}
// Oda kayitlarinda ilk sozcugu word olan satirlar.
static int EdRowsOf(const char* extras, const char* word) {
    int n = 0;
    size_t len = strlen(word);
    for (const char* p = extras; *p;) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!strncmp(p, word, len) && (p[len] == ' ' || p[len] == '\t')) ++n;
        const char* end = strchr(p, '\n');
        p = end ? end + 1 : p + strlen(p);
    }
    return n;
}
static int EdRoomNames(const MagLayout* d, const char* extras) {
    return d->count + EdRowsOf(extras, "area") + EdRowsOf(extras, "spawn");
}
static bool EdRoomFull(void) {
    char text[120];
    sprintf_s(text, sizeof(text), "Oda dolu: nesne, alan ve yaratık birlikte en çok %d olabilir.", MAG_LAYOUT_LIMIT);
    return EdFail(text);
}
// Butun kapi ve alanlar (yeni oda olcusuyle) ve ada bagli kayitlar (on/set/mini/layer). Motorun oda yuklerken
// reddedecegi durumlar kaydedilmeden yakalanir.
static bool EdStructureCheck(const MagLayout* doc, const char* extras) {
    static EdDoor d[ED_DOOR_LIMIT];
    static EdArea a[ED_AREA_LIMIT];
    static EdSpawn s[ED_SPAWN_LIMIT];
    int names = EdRoomNames(doc, extras), doors = EdRowsOf(extras, "door");
    if (names > MAG_LAYOUT_LIMIT && names > EdRoomNames(&ed.doc, ed.extras)) return EdRoomFull(); // silmek serbest
    if (doors > ED_DOOR_LIMIT && doors > EdRowsOf(ed.extras, "door")) return EdFail("Oda dolu: en çok 64 kapı.");
    int dn, an, bad;
    bool walls;
    if (!EdParseStructure(extras, d, &dn, a, &an, &walls, &bad)) {
        char text[80];
        sprintf_s(text, sizeof(text), "Oda kaydı %d: kapı ya da alan satırı bozuk.", bad + 1);
        return EdFail(text);
    }
    for (int i = 0; i < dn; ++i)
        if (!EdDoorCheck(&d[i], doc, walls)) return false;
    for (int i = 0; i < an; ++i)
        if (!EdAreaCheck(&a[i], doc, a, an, i)) return false;
    int scount;
    {
        int sbad;
        scount = EdParseSpawns(extras, s, ED_SPAWN_LIMIT, &sbad);
        char text[200];
        if (sbad >= 0) {
            sprintf_s(text, sizeof(text), "Oda kaydı %d: yaratık satırı \"spawn ad x y @template.id [alan=değer ...]\" olmalı (en çok %d fark).", sbad + 1,
                      ED_SPAWN_OVER);
            return EdFail(text);
        }
        for (int i = 0; i < scount; ++i) {
            if (!MagLayoutName(s[i].name)) return EdFail("Yaratık adı: harf, rakam, _ ya da - (en fazla 31).");
            for (int k = 0; k < doc->count; ++k)
                if (!strcmp(doc->props[k].name, s[i].name)) return EdFail("Bu ad odadaki bir nesnede kullanılıyor.");
            for (int k = 0; k < an; ++k)
                if (!strcmp(a[k].name, s[i].name)) return EdFail("Bu ad odadaki bir alanda kullanılıyor.");
            for (int k = 0; k < i; ++k)
                if (!strcmp(s[k].name, s[i].name)) return EdFail("Bu adda bir yaratık var: ad odada tek olmalı.");
            if (s[i].x < 0 || s[i].y < 0 || s[i].x >= doc->width || s[i].y >= doc->height)
                return EdFail("Yaratık odanın içinde olmalı.");
            if (!EdSpawnResolve(&s[i])) {
                sprintf_s(text, sizeof(text), "spawn %s: %.150s", s[i].name, MagEventError());
                return EdFail(text);
            }
        }
    }
    // Ad kayitlari: hedef bu odadaki nesne, alan ya da spawn adi olmali; layer degeri back|normal|front.
    int row = 0;
    for (const char* p = extras; *p; ++row) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512], copy[512];
        size_t len = (size_t)(end - p);
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            char* w[ED_WORDS];
            int n = EdWords(line, copy, sizeof(copy), w);
            if (n >= 2 && strcmp(w[0], "light") && EdNameRecord(w[0])) { // isik: oyuncuya da baglanir
                bool known = false;
                char text[160];
                for (int i = 0; i < doc->count && !known; ++i) known = !strcmp(doc->props[i].name, w[1]);
                for (int i = 0; i < an && !known; ++i) known = !strcmp(a[i].name, w[1]);
                for (int i = 0; i < scount && !known; ++i) known = !strcmp(s[i].name, w[1]);
                if (!known) {
                    sprintf_s(text, sizeof(text), "Oda kaydı %d (%.12s): %.40s bu odada yok.", row + 1,
                              w[0], w[1]);
                    return EdFail(text);
                }
                for (int k = 3; k + 1 < n && !strcmp(w[0], "flee") && strcmp(w[k], "done"); k += 2)
                    if (atoi(w[k]) < 0 || atoi(w[k + 1]) < 0 || atoi(w[k]) >= doc->width || atoi(w[k + 1]) >= doc->height) {
                        sprintf_s(text, sizeof(text), "%.40s: kaçış durağı odanın dışında kalıyor.", w[1]);
                        return EdFail(text);
                    }
                if (!strcmp(w[0], "layer") &&
                    (n != 3 || (strcmp(w[2], "back") && strcmp(w[2], "normal") && strcmp(w[2], "front")))) {
                    sprintf_s(text, sizeof(text), "Oda kaydı %d: \"layer ad back|normal|front\" olmalı.", row + 1);
                    return EdFail(text);
                }
            }
        }
        p = *end ? end + 1 : end;
    }
    return true;
}
// Secili nesnelerin (grubun) cizim katmani: -1 arka, 0 normal (kayit silinir), 1 on. Tek geri alma adimi.
static bool EdSetLayer(int layer) {
    if (!ed.loaded || ed.playing) return EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
    if (ed.selected < 0) return EdFail("Önce bir nesne seç.");
    if (layer < -1 || layer > 1) return false;
    char extras[ED_EXTRAS_BYTES], next[ED_EXTRAS_BYTES];
    strcpy_s(extras, sizeof(extras), ed.extras);
    for (int i = 0; i < ed.doc.count; ++i)
        if (EdMarked(i)) {
            const char* name = ed.doc.props[i].name;
            size_t at = 0;
            next[0] = 0;
            for (const char* p = extras; *p;) {
                const char* end = strchr(p, '\n');
                if (!end) end = p + strlen(p);
                size_t len = (size_t)(end - p);
                char line[512], copy[512];
                if (len >= sizeof(line)) return EdFail("Oda kaydı çok uzun.");
                memcpy(line, p, len);
                line[len] = 0;
                char* w[ED_WORDS];
                int n = EdWords(line, copy, sizeof(copy), w);
                if (!(n >= 2 && !strcmp(w[0], "layer") && !strcmp(w[1], name))) {
                    if (at + len + 2 >= sizeof(next)) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
                    memcpy(next + at, line, len);
                    at += len;
                    next[at++] = '\n';
                    next[at] = 0;
                }
                p = *end ? end + 1 : end;
            }
            if (layer && sprintf_s(next + at, sizeof(next) - at, "layer %s %s\n", name, layer < 0 ? "back" : "front") < 0)
                return EdFail("Oda kayıtları 64 KB sınırını aştı.");
            strcpy_s(extras, sizeof(extras), next);
        }
    return EdCommitExtras(extras);
}
static void EdDoorLine(const EdDoor* d, char* out, size_t cap) {
    int n = sprintf_s(out, cap, "door %s %d %s", ed_sides[d->side], d->offset, d->target);
    if (n > 0 && d->lock[0]) n += sprintf_s(out + n, cap - (size_t)n, " lock %s", d->lock);
    if (n > 0 && d->use[0]) n += sprintf_s(out + n, cap - (size_t)n, " use %s", d->use);
    if (n > 0 && d->image[0]) n += sprintf_s(out + n, cap - (size_t)n, " image %s", d->image);
    if (n > 0 && d->when[0]) sprintf_s(out + n, cap - (size_t)n, " when %s", d->when);
}
static void EdAreaLine(const EdArea* a, char* out, size_t cap) {
    int n = sprintf_s(out, cap, "area %s %d %d %d %d", a->name, a->x, a->y, a->w, a->d);
    if (n > 0 && a->enter[0]) n += sprintf_s(out + n, cap - (size_t)n, " enter %s", a->enter);
    if (n > 0 && a->exit[0]) n += sprintf_s(out + n, cap - (size_t)n, " exit %s", a->exit);
    if (n > 0 && a->floor[0]) sprintf_s(out + n, cap - (size_t)n, " floor %s", a->floor);
}
// Kayit metnini yeniden kurar: row satiri line olur (NULL: silinir); rename_from/to verilirse on/set/mini satirlarindaki
// nesne adi da degisir; drop_name verilirse o ada bagli on/set/mini satirlari silinir; append sona eklenir.
static bool EdRewrite(const char* extras, int row, const char* line, const char* rename_from, const char* rename_to,
                      const char* drop_name, const char* append, char* out, size_t cap) {
    size_t at = 0;
    int r = 0;
    out[0] = 0;
    const char* p = extras;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        size_t len = (size_t)(end - p);
        char text[512], copy[512];
        if (len >= sizeof(text)) return EdFail("Oda kaydı çok uzun.");
        memcpy(text, p, len);
        text[len] = 0;
        char* w[ED_WORDS];
        int n = EdWords(text, copy, sizeof(copy), w);
        bool ref = n >= 2 && EdNameRecord(w[0]);
        const char* put = text;
        char renamed[512];
        if (r == row)
            put = line;
        else if (ref && drop_name && (!strcmp(w[1], drop_name) || (n >= 3 && !strcmp(w[0], "chase") && !strcmp(w[2], drop_name)))) // tetik alani silinince kovalama da
            put = NULL;
        else if (ref && drop_name && n >= 4 && (!strcmp(w[0], "chase") || !strcmp(w[0], "arena"))) { // kacis / arena alani silindi: yalniz o cift gider
            size_t m = 0;
            bool cut = false;
            renamed[0] = 0;
            for (int k = 0; k < n; ++k) {
                if (k + 1 < n && k >= 2 && EdNameSlot(w, k + 1) && !strcmp(w[k + 1], drop_name)) {
                    ++k, cut = true;
                    continue;
                }
                int c = sprintf_s(renamed + m, sizeof(renamed) - m, "%s%s", k ? " " : "", w[k]);
                if (c < 0) return EdFail("Oda kaydı çok uzun.");
                m += (size_t)c;
            }
            if (cut) put = renamed;
        } else if (ref && rename_from && !strcmp(w[1], rename_from)) {
            size_t m = 0;
            renamed[0] = 0;
            for (int k = 0; k < n; ++k) {
                int c = sprintf_s(renamed + m, sizeof(renamed) - m, "%s%s", k ? " " : "", k == 1 ? rename_to : w[k]);
                if (c < 0) return EdFail("Oda kaydı çok uzun.");
                m += (size_t)c;
            }
            const char* comment = strchr(text, '#');
            if (comment && sprintf_s(renamed + m, sizeof(renamed) - m, " %s", comment) < 0) return EdFail("Oda kaydı çok uzun.");
            put = renamed;
        }
        if (put) {
            size_t l = strlen(put);
            if (at + l + 2 >= cap) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
            memcpy(out + at, put, l);
            at += l;
            out[at++] = '\n';
            out[at] = 0;
        }
        p = *end ? end + 1 : end;
        ++r;
    }
    if (append) {
        size_t l = strlen(append);
        if (at + l + 2 >= cap) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
        memcpy(out + at, append, l);
        at += l;
        out[at++] = '\n';
        out[at] = 0;
    }
    return true;
}
static void EdPick(int kind, int index) {
    EdSelect(-1);
    ed.pick_kind = kind;
    ed.pick = index;
}
static bool EdSetWalls(bool on) {
    char next[ED_EXTRAS_BYTES];
    if (EdWallsOn() == on) return true;
    if (on) return EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, "walls", next, sizeof(next)) && EdCommitExtras(next);
    int row = -1, r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char text[512], copy[512];
        size_t len = (size_t)(end - p);
        if (len < sizeof(text)) {
            memcpy(text, p, len);
            text[len] = 0;
            char* w[ED_WORDS];
            if (EdWords(text, copy, sizeof(copy), w) == 1 && !strcmp(w[0], "walls")) row = r;
        }
        p = *end ? end + 1 : end;
    }
    return EdRewrite(ed.extras, row, NULL, NULL, NULL, NULL, NULL, next, sizeof(next)) && EdCommitExtras(next);
}
// Baslik: oda girisinde gorunen ad. Bos metin kaydi siler.
static bool EdTitleText(const char* title, char* out, size_t cap) {
    if (strlen(title) > 48 || strchr(title, '#') || strchr(title, '\n') || strchr(title, '\r'))
        return EdFail("Başlık: en fazla 48 bayt, # ve satır sonu olmadan.");
    int row = -1, r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        if (!strncmp(p, "title ", 6) || ((size_t)(end - p) == 5 && !strncmp(p, "title", 5))) row = r;
        p = *end ? end + 1 : end;
    }
    char line[64];
    sprintf_s(line, sizeof(line), "title %s", title);
    if (row >= 0) return EdRewrite(ed.extras, row, title[0] ? line : NULL, NULL, NULL, NULL, NULL, out, cap);
    return EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, title[0] ? line : NULL, out, cap);
}
static void EdTitle(char* out, size_t cap) {
    out[0] = 0;
    for (const char* p = ed.extras; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        if (!strncmp(p, "title ", 6)) {
            size_t n = (size_t)(end - p) - 6;
            if (n >= cap) n = cap - 1;
            memcpy(out, p + 6, n);
            out[n] = 0;
        }
        p = *end ? end + 1 : end;
    }
}
// Yeni kapi: duvar yoksa ayni adimda acilir. Varsayilan sag kenar, ortada; hedef ilk diger oda.
static int EdAddDoor(void) {
    if (!ed.loaded || ed.playing) {
        EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
        return -1;
    }
    EdDoor d = {-1, 1, ed.doc.height / 2, "", "", "", ""};
    for (int i = 0; i < ed.project.count && !d.target[0]; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && i != ed.asset)
            sprintf_s(d.target, 64, "@%s", ed.project.entries[i].id);
    if (!d.target[0] && ed.asset >= 0) sprintf_s(d.target, 64, "@%s", ed.project.entries[ed.asset].id);
    EdStructureRefresh();
    for (int side = 1, tries = 0; tries < 4; ++tries, side = (side + 1) % 4) {
        bool used = false;
        d.side = side;
        d.offset = EdDoorEdge(side, &ed.doc) / 2;
        for (int i = 0; i < ed_door_count; ++i)
            if (ed_doors[i].side == side && abs(ed_doors[i].offset - d.offset) < ED_DOOR_SPAN) used = true;
        if (!used) break;
    }
    char line[256], with_walls[ED_EXTRAS_BYTES], next[ED_EXTRAS_BYTES];
    EdDoorLine(&d, line, sizeof(line));
    const char* base = ed.extras;
    if (!EdWallsOn()) {
        if (!EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, "walls", with_walls, sizeof(with_walls))) return -1;
        base = with_walls;
    }
    if (!EdRewrite(base, -1, NULL, NULL, NULL, NULL, line, next, sizeof(next)) || !EdCommitExtras(next)) return -1;
    EdStructureRefresh();
    EdPick(ED_PICK_DOOR, ed_door_count - 1);
    return ed_door_count - 1;
}
static int EdAddArea(const char* name) {
    if (!ed.loaded || ed.playing) {
        EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
        return -1;
    }
    EdArea a = {-1, 0, 0, 160, 120, "", "", ""};
    if (strlen(name) >= 32) {
        EdFail("Alan adı: harf, rakam, _ ya da - (en fazla 31).");
        return -1;
    }
    strcpy_s(a.name, 32, name);
    if (a.w > ed.doc.width) a.w = ed.doc.width;
    if (a.d > ed.doc.height) a.d = ed.doc.height;
    a.x = (ed.doc.width - a.w) / 2;
    a.y = (ed.doc.height - a.d) / 2;
    char line[256], next[ED_EXTRAS_BYTES];
    EdAreaLine(&a, line, sizeof(line));
    if (!EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, line, next, sizeof(next)) || !EdCommitExtras(next)) return -1;
    EdStructureRefresh();
    EdPick(ED_PICK_AREA, ed_area_count - 1);
    return ed_area_count - 1;
}
static bool EdSetDoor(int index, const EdDoor* door) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_door_count) return EdFail("Bir kapı seç.");
    char line[256], next[ED_EXTRAS_BYTES];
    EdDoorLine(door, line, sizeof(line));
    if (!EdDoorCheck(door, &ed.doc, EdWallsOn()) ||
        !EdRewrite(ed.extras, ed_doors[index].row, line, NULL, NULL, NULL, NULL, next, sizeof(next)) || !EdCommitExtras(next))
        return false;
    EdStructureRefresh();
    ed.pick_kind = ED_PICK_DOOR;
    ed.pick = index;
    return true;
}
// Alan adi degisirse on/set/mini kayitlari da yeni ada gecer (ayni adim).
static bool EdSetArea(int index, const EdArea* area) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_area_count) return EdFail("Bir alan seç.");
    char line[256], next[ED_EXTRAS_BYTES], old[32];
    EdAreaLine(area, line, sizeof(line));
    strcpy_s(old, 32, ed_areas[index].name);
    if (!EdAreaCheck(area, &ed.doc, ed_areas, ed_area_count, index) ||
        !EdRewrite(ed.extras, ed_areas[index].row, line, strcmp(old, area->name) ? old : NULL, area->name, NULL, NULL, next,
                   sizeof(next)) ||
        !EdCommitExtras(next))
        return false;
    EdStructureRefresh();
    ed.pick_kind = ED_PICK_AREA;
    ed.pick = index;
    return true;
}
static bool EdSpawnLine(const EdSpawn* s, char* out, size_t cap) { // false: satir sigmadi
    int n = snprintf(out, cap, "spawn %s %d %d %s", s->name, s->x, s->y, s->ref);
    for (int k = 0; k < s->over && n > 0 && (size_t)n < cap; ++k) {
        char value[48];
        strcpy_s(value, 48, s->value[k]);
        for (char* c = value; *c; ++c)
            if (*c == ' ') *c = ',';
        n += snprintf(out + n, cap - (size_t)n, " %s=%s", s->key[k], value);
    }
    return n > 0 && (size_t)n < cap;
}
static bool EdNameTaken(const char* name, int spawn_self) {
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, name)) return true;
    for (int i = 0; i < ed_area_count; ++i)
        if (!strcmp(ed_areas[i].name, name)) return true;
    for (int i = 0; i < ed_spawn_count; ++i)
        if (i != spawn_self && !strcmp(ed_spawns[i].name, name)) return true;
    return false;
}
// Sahnede sablondan yerlestir: ad sablonun adindan (guard, guard2 ...); x/y oda icine kirpilir. Tek geri alma adimi.
static int EdPlaceSpawn(int template_asset, int x, int y) {
    if (!ed.loaded || ed.playing) {
        EdFail("Düzenlemek için bir oda aç ve önizlemeyi durdur.");
        return -1;
    }
    if (template_asset < 0 || template_asset >= ed.project.count ||
        ed.project.entries[template_asset].type != MAG_CONTENT_TEMPLATE) {
        EdFail("Bir şablon seç (@template.ad).");
        return -1;
    }
    EdStructureRefresh();
    EdSpawn s = {0};
    const char* id = ed.project.entries[template_asset].id;
    const char* tail = strrchr(id, '.');
    tail = tail ? tail + 1 : id;
    sprintf_s(s.ref, 64, "@%s", id);
    for (int k = 1; k < 1000; ++k) {
        if (k == 1)
            sprintf_s(s.name, 32, "%.28s", tail);
        else
            sprintf_s(s.name, 32, "%.26s%d", tail, k);
        if (!EdNameTaken(s.name, -1)) break;
    }
    s.x = x < 0 ? 0 : x >= ed.doc.width ? ed.doc.width - 1 : x;
    s.y = y < 0 ? 0 : y >= ed.doc.height ? ed.doc.height - 1 : y;
    if (EdSpawnResolve(&s)) EdSpawnInside(&s);
    char line[512], next[ED_EXTRAS_BYTES];
    EdSpawnLine(&s, line, sizeof(line));
    if (!EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, line, next, sizeof(next)) || !EdCommitExtras(next)) return -1;
    EdStructureRefresh();
    EdPick(ED_PICK_SPAWN, ed_spawn_count - 1);
    return ed_spawn_count - 1;
}
// Ad degisirse on/set/mini/layer/talk kayitlari da yeni ada gecer (ayni adim).
static bool EdSetSpawn(int index, const EdSpawn* spawn) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Bir yaratık seç.");
    char line[512], next[ED_EXTRAS_BYTES], old[32];
    if (!EdSpawnLine(spawn, line, sizeof(line))) return EdFail(ed_spawn_full);
    strcpy_s(old, 32, ed_spawns[index].name);
    if (strcmp(old, spawn->name) && EdNameTaken(spawn->name, index)) return EdFail("Yaratığın adı odada tek olmalı.");
    if (!EdRewrite(ed.extras, ed_spawns[index].row, line, strcmp(old, spawn->name) ? old : NULL, spawn->name, NULL, NULL, next,
                   sizeof(next)) ||
        !EdCommitExtras(next))
        return false;
    EdStructureRefresh();
    ed.pick_kind = ED_PICK_SPAWN;
    ed.pick = index;
    return true;
}
// Nesneye ozel fark: bos deger farki kaldirir (alan yeniden sablondan gelir).
static bool EdSpawnPut(EdSpawn* spawn, const char* key, const char* value) { // yalniz modelde (EdSetSpawn yazar)
    if (!key[0] || strlen(key) >= 24 || strchr(key, '=') || strchr(key, ' '))
        return EdFail("Alan adı tek sözcük olmalı (max_health, damage, patrol ...).");
    if (strlen(value) >= 48 || strchr(value, '=') || strchr(value, ','))
        return EdFail("Değer: boşlukla ayrılmış sayılar ya da @başvurular (en fazla 47 harf).");
    EdSpawn s = *spawn;
    int at = -1;
    for (int k = 0; k < s.over; ++k) // hareket davranisi tek alan: devriye yazilinca eski bekci farki gider
        if (value[0] ? !strcmp(EdTplSlot(s.key[k]), EdTplSlot(key)) : !strcmp(s.key[k], key)) at = k;
    if (!value[0]) {
        if (at < 0) return true;
        for (int k = at; k + 1 < s.over; ++k) { // fark kalkar
            strcpy_s(s.key[k], 24, s.key[k + 1]);
            strcpy_s(s.value[k], 48, s.value[k + 1]);
        }
        --s.over;
    } else {
        if (at < 0) {
            if (s.over == ED_SPAWN_OVER) return EdFail(ed_spawn_full);
            at = s.over++;
        }
        strcpy_s(s.key[at], 24, key);
        char trimmed[48];
        strcpy_s(trimmed, 48, value);
        char* t = trimmed;
        while (*t == ' ') ++t;
        size_t l = strlen(t);
        while (l && t[l - 1] == ' ') t[--l] = 0;
        strcpy_s(s.value[at], 48, t);
    }
    if (!EdSpawnResolve(&s)) {
        char text[200];
        sprintf_s(text, sizeof(text), "spawn %s: %.150s", s.name, MagEventError());
        return EdFail(text);
    }
    *spawn = s;
    return true;
}
static bool EdSpawnOverride(int index, const char* key, const char* value) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Bir yaratık seç.");
    EdSpawn s = ed_spawns[index];
    return EdSpawnPut(&s, key, value) && EdSetSpawn(index, &s);
}
// Butun farklar tek metinden: "max_health=80 patrol=40,0" (sag paneldeki alan). Metin <-> model.
static bool EdSpawnParseOverrides(EdSpawn* s, const char* text) {
    s->over = 0;
    char copy[512];
    if (strlen(text) >= sizeof(copy)) return EdFail("Farklar çok uzun.");
    strcpy_s(copy, sizeof(copy), text);
    char* context = NULL;
    for (char* w = strtok_s(copy, " \t\r\n", &context); w; w = strtok_s(NULL, " \t\r\n", &context)) {
        const char* eq = strchr(w, '=');
        if (!eq || eq == w || !eq[1] || (size_t)(eq - w) >= 24 || strlen(eq + 1) >= 48)
            return EdFail("Farklar: boşlukla ayrılmış alan=değer (patrol=40,0).");
        if (s->over == ED_SPAWN_OVER) return EdFail(ed_spawn_full);
        memcpy(s->key[s->over], w, (size_t)(eq - w));
        s->key[s->over][eq - w] = 0;
        strcpy_s(s->value[s->over], 48, eq + 1);
        for (char* c = s->value[s->over]; *c; ++c)
            if (*c == ',') *c = ' ';
        for (int k = 0; k < s->over; ++k)
            if (!strcmp(s->key[k], s->key[s->over])) return EdFail("Her alan bir kez yazılır.");
        ++s->over;
    }
    return true;
}
static void EdSpawnOverridesLine(const EdSpawn* s, char* out, size_t cap) {
    out[0] = 0;
    for (int k = 0; k < s->over; ++k) {
        char value[48];
        strcpy_s(value, 48, s->value[k]);
        for (char* c = value; *c; ++c)
            if (*c == ' ') *c = ',';
        size_t n = strlen(out);
        if (sprintf_s(out + n, cap - n, "%s%s=%s", k ? " " : "", s->key[k], value) < 0) break;
    }
}
static bool EdSpawnOverridesText(int index, const char* text) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Bir yaratık seç.");
    EdSpawn s = ed_spawns[index];
    if (!EdSpawnParseOverrides(&s, text)) return false;
    if (!EdSpawnResolve(&s)) {
        char message[200];
        sprintf_s(message, sizeof(message), "spawn %s: %.150s", s.name, MagEventError());
        return EdFail(message);
    }
    return EdSetSpawn(index, &s);
}
// Secili kapi/alan/spawn silinir; ada bagli on/set/mini kayitlari da gider (motor adsiz kaydi reddeder).
static bool EdDeleteStructure(void) {
    EdStructureRefresh();
    char next[ED_EXTRAS_BYTES];
    if (ed.pick_kind == ED_PICK_DOOR) {
        if (!EdRewrite(ed.extras, ed_doors[ed.pick].row, NULL, NULL, NULL, NULL, NULL, next, sizeof(next))) return false;
    } else if (ed.pick_kind == ED_PICK_AREA) {
        if (!EdRewrite(ed.extras, ed_areas[ed.pick].row, NULL, NULL, NULL, ed_areas[ed.pick].name, NULL, next, sizeof(next)))
            return false;
    } else if (ed.pick_kind == ED_PICK_SPAWN) {
        if (!EdRewrite(ed.extras, ed_spawns[ed.pick].row, NULL, NULL, NULL, ed_spawns[ed.pick].name, NULL, next, sizeof(next)))
            return false;
    } else
        return EdFail("Bir kapı, alan ya da yaratık seç.");
    if (!EdCommitExtras(next)) return false;
    ed.pick_kind = ED_PICK_NONE;
    EdStructureRefresh();
    return true;
}
// Baglanti paneli icin: kapinin use, alanin enter/exit olayi. Bos fonksiyon baglantiyi kaldirir.
static bool EdStructureEvent(int row, const char* kind, const char* function) {
    EdStructureRefresh();
    if (function[0] && !EdIdentifier(function)) return EdFail("Olay adı: harf, rakam ve _.");
    for (int i = 0; i < ed_door_count; ++i)
        if (ed_doors[i].row == row) {
            if (strcmp(kind, "use")) return EdFail("Kapıların yalnız \"use\" olayı var.");
            EdDoor d = ed_doors[i];
            strcpy_s(d.use, 64, function);
            return EdSetDoor(i, &d);
        }
    for (int i = 0; i < ed_area_count; ++i)
        if (ed_areas[i].row == row) {
            EdArea a = ed_areas[i];
            if (!strcmp(kind, "enter"))
                strcpy_s(a.enter, 64, function);
            else if (!strcmp(kind, "exit"))
                strcpy_s(a.exit, 64, function);
            else
                return EdFail("Alanların \"enter\" ve \"exit\" olayları var.");
            return EdSetArea(i, &a);
        }
    return EdFail("Bir kapı ya da alan seç.");
}
// Sahnede tiklama: once kapilar (kenarda), sonra en kucuk alan. Nesneler cagiran tarafta onceliklidir.
static int EdHitDoor(f32 x, f32 y) {
    EdStructureRefresh();
    for (int i = ed_door_count - 1; i >= 0; --i) {
        int rx, ry, rw, rh;
        EdDoorRect(&ed_doors[i], &ed.doc, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) return i;
    }
    return -1;
}
static int EdHitSpawn(f32 x, f32 y) {
    EdStructureRefresh();
    for (int i = ed_spawn_count - 1; i >= 0; --i) {
        const EdSpawn* s = &ed_spawns[i];
        if (x >= s->x && x < s->x + s->w && y >= s->y && y < s->y + s->d) return i;
    }
    return -1;
}
static EdSpawn EdSpawnAt(const EdSpawn* spawn, f32 x, f32 y, int grid) {
    EdSpawn s = *spawn;
    s.x = (int)(floorf(x / grid + 0.5f) * grid);
    s.y = (int)(floorf(y / grid + 0.5f) * grid);
    if (s.x > ed.doc.width - 1) s.x = ed.doc.width - 1;
    if (s.y > ed.doc.height - 1) s.y = ed.doc.height - 1;
    if (s.x < 0) s.x = 0;
    if (s.y < 0) s.y = 0;
    if (s.resolved) EdSpawnInside(&s);
    return s;
}
static int EdHitArea(f32 x, f32 y) {
    EdStructureRefresh();
    int best = -1;
    for (int i = 0; i < ed_area_count; ++i) {
        const EdArea* a = &ed_areas[i];
        if (x >= a->x && x < a->x + a->w && y >= a->y && y < a->y + a->d &&
            (best < 0 || a->w * a->d < ed_areas[best].w * ed_areas[best].d))
            best = i;
    }
    return best;
}
// Kapi surukleme: en yakin kenara gecer, kenar boyunca izgaraya oturur ve sinirda kalir.
static EdDoor EdDoorAt(const EdDoor* door, f32 x, f32 y, int grid) {
    EdDoor d = *door;
    f32 dist[4] = {x, (f32)ed.doc.width - x, y, (f32)ed.doc.height - y};
    d.side = 0;
    for (int i = 1; i < 4; ++i)
        if (dist[i] < dist[d.side]) d.side = i;
    int low, high;
    EdDoorRange(d.side, &ed.doc, &low, &high);
    f32 along = d.side < 2 ? y : x;
    d.offset = grid > 1 ? (int)(floorf(along / (f32)grid + 0.5f) * (f32)grid) : (int)along; // izgara kapali: oldugu yer
    if (d.offset < low) d.offset = low;
    if (d.offset > high) d.offset = high;
    return d;
}
static EdArea EdAreaAt(const EdArea* area, f32 x, f32 y, int grid) {
    EdArea a = *area;
    a.x = (int)(floorf(x / grid + 0.5f) * grid);
    a.y = (int)(floorf(y / grid + 0.5f) * grid);
    if (a.x > ed.doc.width - a.w) a.x = ed.doc.width - a.w;
    if (a.y > ed.doc.height - a.d) a.y = ed.doc.height - a.d;
    if (a.x < 0) a.x = 0;
    if (a.y < 0) a.y = 0;
    return a;
}

// Nesne karti (eski 14'un ekstrasi): secili nesnenin, kapinin ya da alanin butun baglari tek listede. Olay satiri
// tanimina, kod satiri kaynagina gider (cift tik). Kodda adla kullanim: "ad" metni src/game ve .magc dosyalarinda.
typedef struct {
    char text[200], function[64];
    wchar_t path[512];
    int line;
} EdCardRow;
static EdCardRow ed_card[64];
static int ed_card_count;
static void EdCardAdd(const char* function, const wchar_t* path, int line, const char* format, ...) {
    if (ed_card_count == 64) return;
    EdCardRow* r = &ed_card[ed_card_count++];
    *r = (EdCardRow){0};
    va_list args;
    va_start(args, format);
    vsprintf_s(r->text, sizeof(r->text), format, args);
    va_end(args);
    if (function) strcpy_s(r->function, 64, function);
    if (path) wcscpy_s(r->path, 512, path);
    r->line = line;
}
static void EdCardCode(const wchar_t* path, const char* label, const char* text, const char* needle) {
    int line = 1;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        const char* hit = strstr(p, needle);
        if (hit && hit < end) EdCardAdd(NULL, path, line, "Kodda: %s:%d  %.60s", label, line, hit);
        p = *end ? end + 1 : end;
        ++line;
    }
}
static int EdObjectCard(void) {
    ed_card_count = 0;
    if (!ed.loaded) return 0;
    EdStructureRefresh();
    EdScanEvents();
    EdLinksRefresh();
    char name[64] = "", target[64] = "";
    if (ed.selected >= 0) {
        const MagLayoutProp* p = &ed.doc.props[ed.selected];
        int layer = EdLayerOf(ed.extras, p->name);
        strcpy_s(name, 64, p->name);
        strcpy_s(target, 64, p->name);
        EdCardAdd(NULL, NULL, 0, "%s: nesne %d,%d  %d×%d%s", p->name, p->x, p->y, p->w, p->d,
                  layer < 0   ? "  · arka katman"
                  : layer > 0 ? "  · ön katman"
                              : "");
        if (p->sprite[0]) {
            int image = EdFindAsset(p->sprite);
            EdCardAdd(NULL, NULL, 0, "Görsel: %s%s%s", p->sprite, image >= 0 ? " → " : "  (kayıtlı değil)",
                      image >= 0 ? ed.project.entries[image].file : "");
        }
    } else if (ed.pick_kind == ED_PICK_DOOR) {
        const EdDoor* d = &ed_doors[ed.pick];
        int room = EdFindAsset(d->target);
        sprintf_s(target, 64, "door %s %d", ed_sides[d->side], d->offset);
        EdCardAdd(NULL, NULL, 0, "Kapı: %s kenarı, %d → %s%s%s", ed_sides[d->side], d->offset, d->target,
                  room >= 0 ? "  " : "  (oda yok)", room >= 0 ? ed.project.entries[room].file : "");
        if (d->lock[0]) EdCardAdd(NULL, NULL, 0, "Kilit: %s (anahtar yoksa geçilmez, harcanmaz)", d->lock);
        if (!d->use[0])
            EdCardAdd(NULL, NULL, 0,
                      d->lock[0] ? "Kullan olayı yok: anahtarla E ile geçer" : "Kullan olayı yok: E ile doğrudan geçer");
    } else if (ed.pick_kind == ED_PICK_AREA) {
        const EdArea* a = &ed_areas[ed.pick];
        strcpy_s(name, 64, a->name);
        strcpy_s(target, 64, a->name);
        EdCardAdd(NULL, NULL, 0, "%s: alan %d,%d  %d×%d", a->name, a->x, a->y, a->w, a->d);
    } else if (ed.pick_kind == ED_PICK_SPAWN) {
        const EdSpawn* s = &ed_spawns[ed.pick];
        strcpy_s(name, 64, s->name);
        strcpy_s(target, 64, s->name);
        EdCardAdd(NULL, NULL, 0, "%s: şablondan %s, %d,%d%s", s->name, s->ref, s->x, s->y, s->resolved ? "" : "  ⚠ çözülemedi");
        static char rows[48][160];
        int n = EdSpawnFieldRows(ed.pick, rows, 48);
        for (int k = 0; k < n; ++k) EdCardAdd(NULL, NULL, 0, "%s", rows[k]);
    } else
        return 0;
    for (int i = 0; i < ed_link_count; ++i)
        if (!strcmp(ed_links[i].target, target)) {
            const EdLink* l = &ed_links[i];
            int e = EdEventIndex(l->function);
            if (e < 0)
                EdCardAdd(NULL, NULL, 0, "⚠ %s → %s  (tanım yok)", l->kind, l->function);
            else {
                const wchar_t* file = wcsrchr(ed_events[e].path, L'\\');
                EdCardAdd(l->function, ed_events[e].path, ed_events[e].line, "Olay: %s → %s  (%ls:%d)", l->kind, l->function,
                          file ? file + 1 : ed_events[e].path, ed_events[e].line);
            }
        }
    if (name[0]) {
        for (const char* p = ed.extras; *p;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            char line[512], copy[512];
            size_t len = (size_t)(end - p);
            if (len < sizeof(line)) {
                memcpy(line, p, len);
                line[len] = 0;
                char* w[ED_WORDS];
                int n = EdWords(line, copy, sizeof(copy), w);
                if (n >= 3 && (!strcmp(w[0], "set") || !strcmp(w[0], "mini")) && !strcmp(w[1], name))
                    EdCardAdd(NULL, NULL, 0, "Kayıt: %s", line);
            }
            p = *end ? end + 1 : end;
        }
        char needle[72];
        sprintf_s(needle, sizeof(needle), "\"%s\"", name);
        char* text = malloc(262144);
        if (text) {
            wchar_t dir[1100], pattern[1200];
            swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
            swprintf_s(pattern, 1200, L"%ls\\*.c", dir);
            WIN32_FIND_DATAW f;
            HANDLE h = FindFirstFileW(pattern, &f);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    wchar_t path[1300], full[1300];
                    char label[300];
                    swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
                    if (!GetFullPathNameW(path, 1300, full, NULL)) continue;
                    sprintf_s(label, sizeof(label), "%ls", f.cFileName);
                    if (EdRead(full, text, 262144)) EdCardCode(full, label, text, needle);
                } while (FindNextFileW(h, &f));
                FindClose(h);
            }
            for (int i = 0, extra = EdExtraScripts(); i < ed.project.count + extra; ++i)
                if (i >= ed.project.count || ed.project.entries[i].type == MAG_CONTENT_SCRIPT) {
                    wchar_t path[1024], full[1300];
                    const char* file = i < ed.project.count ? ed.project.entries[i].file : ed_extra_scripts[i - ed.project.count];
                    if (MagEditorAssetPath(file, path, 1024) && GetFullPathNameW(path, 1300, full, NULL) && EdRead(full, text, 262144))
                        EdCardCode(full, file, text, needle);
                }
            free(text);
        }
    }
    return ed_card_count;
}
// Kilit ve takilma analizi (tools/content_graph.c, project_check ile ayni): bulgular kart listesinde, cift tik satira gider.
// Diskteki (kaydedilmis) icerik okunur.
static int EdGraphReport(void) {
    ed_card_count = 0;
    MagContentGraph* g = malloc(sizeof(*g));
    if (!g) return -1;
    mag_project = ed.project;
    MagDataSession(false);
    MagBuildContentGraph(g);
    EdCardAdd(NULL, NULL, 0, "Analiz: %d oda, %d kapı, %d eşya kaynağı; başlangıç @%s — %d hata, %d uyarı", g->room_count,
              g->door_count, g->source_count, g->start >= 0 ? MagGraphRoomId(g, g->start) : "-", g->errors, g->warnings);
    for (int i = 0; i < g->finding_count; ++i) {
        const MagGraphFinding* f = &g->findings[i];
        EdCardAdd(NULL, f->path, f->line, "%s %s:%d  %s", f->error ? "⚠ HATA" : "Uyarı", f->file, f->line, f->text);
    }
    if (!g->finding_count) EdCardAdd(NULL, NULL, 0, "Takılma bulunmadı: bütün kilitlerin anahtarı kilidin önünde.");
    int errors = g->errors;
    MagGraphFree(g);
    free(g);
    return errors;
}
