// Oda metni (Eksikler 16): motor oda dosyasini yalniz buradan okur (kayitlar, duvarlar, zemin, karolar, harita, botlar).
//
// Oteki yuz: oda baska bir odanin aynadaki hali olabilir. Dosyada yalniz farklar yazar:
//   MAG_LAYOUT 1
//   mirror_of @room.salon [scene]    temel oda soldan saga ters cevrilir; scene: yalniz gorunus (nesneler, duvarlar, karolar,
//                                    isiklar, kapilar); yaratiklar, konusmalar, olaylar, sesler gelmez
//   without KELIMELER...             temelden (aynalanmis hali) bu kelimelerle baslayan satirlar gelmez; tek ad: o adin hepsi
//   (kendi satirlari)                ayni kayit (oda, isik ad, set ad ozellik ...) temeldekinin yerine gecer, gerisi eklenir
// Kapilar: temelin kapisinin gittigi odanin da oteki yuzu varsa kapi oraya gider. Karolar 'tiles dosya mirror' olur (tilemap.c).
// Okuyan herkes acilmis metni gorur; temel oda degisince oteki yuz de degisir. Oyuncu ve hareketleri ters cevrilmez.

static bool MagNumber(const char* word, f32* out); // v2.c
static int MagFindContent(const char* id); // project.c
enum { MAG_FLIP_WORDS = 56, MAG_FLIP_NAMES = 640, MAG_FLIP_OWN = 4096 };
static bool MagSpawnFlipFields(char** w, int n, f32* width, char* extra, size_t cap); // v2.c: yaratigin eni ve yonlu alanlari

static int MagRoomWords(char* line, char** w, int cap) {
    char* hash = strchr(line, '#');
    if (hash) *hash = 0;
    int n = 0;
    char* context = NULL;
    for (char* t = strtok_s(line, " \t\r", &context); t && n < cap; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
    return n;
}
// Satiri tek bosluklu yazar.
static void MagRoomJoin(char** w, int n, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < n; ++i) {
        const size_t len = strlen(w[i]);
        if (at + len + 2 > cap) return;
        if (i) out[at++] = ' ';
        memcpy(out + at, w[i], len + 1);
        at += len;
    }
}
// Bir sonraki satiri kopyalar (cap'ten uzunu kirpilir); metnin sonunda NULL doner.
static const char* MagRoomLine(const char* p, char* line, size_t cap) {
    if (!*p) return NULL;
    const char* end = strchr(p, '\n');
    const size_t len = end ? (size_t)(end - p) : strlen(p), keep = len < cap ? len : cap - 1;
    memcpy(line, p, keep);
    line[keep] = 0;
    return p + len + (end ? 1 : 0);
}
// Metindeki 'mirror_of @room.x [scene]' satiri: temel odanin kimligi (@'siz). Yoksa false.
static bool MagRoomMirrorOf(const char* text, char* id, size_t cap, bool* scene) {
    char line[256], *w[4];
    int seen = 0;
    for (const char* p = text; p && *p && seen < 4;) { // basta olmali: baslik ve bir iki satir
        p = MagRoomLine(p, line, sizeof(line));
        const int n = MagRoomWords(line, w, 4);
        if (!n) continue;
        ++seen;
        if (strcmp(w[0], "mirror_of")) continue;
        if (n < 2 || n > 3 || strncmp(w[1], "@room.", 6) || strlen(w[1]) > cap || (n == 3 && strcmp(w[2], "scene"))) return false;
        strcpy_s(id, cap, w[1] + 1);
        if (scene) *scene = n == 3;
        return true;
    }
    return false;
}
static u32 mag_room_disk; // editor: 0 degilse dosyalar onbellekten degil diskten okunur (deger surum: tablo surum basina bir kez)
static bool MagRoomSource(const char* file, char* text, size_t cap) {
    return mag_room_disk ? MagReadDataTextDisk(file, text, cap) : MagReadDataText(file, text, cap);
}
// Oteki yuz tablosu: temel oda -> oteki yuzu. Oyunda dosyalar oturum boyunca sabit (bir kez kurulur), editorde her seferinde.
static struct {
    u32 serial;
    int count, base[MAG_CONTENT_LIMIT], twin[MAG_CONTENT_LIMIT];
} mag_twins;
static void MagTwinsLoad(void) {
    static char text[MAG_ROOM_TEXT_BYTES];
    const u32 serial = mag_room_disk ? mag_room_disk | 0x80000000u : MagDataSerial() & 0x7FFFFFFFu;
    if (serial && mag_twins.serial == serial) return;
    mag_twins.serial = serial;
    mag_twins.count = 0;
    for (int i = 0; i < mag_project.count; ++i) {
        char id[128];
        if (mag_project.entries[i].type != MAG_CONTENT_ROOM || !MagRoomSource(mag_project.entries[i].file, text, sizeof(text)) ||
            !MagRoomMirrorOf(text, id, sizeof(id), NULL))
            continue;
        const int base = MagFindContent(id);
        if (base >= 0) mag_twins.base[mag_twins.count] = base, mag_twins.twin[mag_twins.count++] = i;
    }
}
static int MagRoomTwin(int base) { // temel odanin oteki yuzu (yoksa -1)
    MagTwinsLoad();
    for (int i = 0; i < mag_twins.count; ++i)
        if (mag_twins.base[i] == base) return mag_twins.twin[i];
    return -1;
}

// --- Satiri ters cevirme ------------------------------------------------------------------------------------------------
typedef struct {
    f32 width; // odanin eni
    bool scene;
    int count;
    struct {
        char name[48];
        f32 w; // nesnenin eni (yaratikta gorusteki taban eni)
        u8 kind; // 1 nesne, 2 alan, 3 yaratik
        bool sprite, flip; // resmi var; 'set ad flip' satiri var
    } names[MAG_FLIP_NAMES];
} MagRoomFlip;
static int MagFlipName(const MagRoomFlip* f, const char* name) {
    for (int i = 0; i < f->count; ++i)
        if (!strcmp(f->names[i].name, name)) return i;
    return -1;
}
static void MagFlipAdd(MagRoomFlip* f, const char* name, f32 w, int kind) {
    if (f->count == MAG_FLIP_NAMES || strlen(name) >= sizeof(f->names[0].name)) return;
    memset(&f->names[f->count], 0, sizeof(f->names[0]));
    strcpy_s(f->names[f->count].name, sizeof(f->names[0].name), name);
    f->names[f->count].w = w;
    f->names[f->count++].kind = (u8)kind;
}
static bool MagFlipWord(const char* word, const char* list) { // list: " a b c "
    char key[40];
    if (strlen(word) > 36) return false;
    sprintf_s(key, sizeof(key), " %s ", word);
    return strstr(list, key) != NULL;
}
// Bir kaydi ters cevirir; false: kayit oteki yuze gelmez. out tek satir (satir sonu yok).
static bool MagFlipRecord(const MagRoomFlip* f, char** w, int n, char* out, size_t cap) {
    static char number[MAG_FLIP_WORDS][24], extra[256];
    const f32 W = f->width;
    f32 a = 0, b = 0;
    const char* key = w[0];
#define MAG_FLIP_PUT(at, value) (sprintf_s(number[at], sizeof(number[at]), "%.10g", (double)(value)), w[at] = number[at])
#define MAG_FLIP_SIDE(at) (w[at] = !strcmp(w[at], "left") ? "right" : !strcmp(w[at], "right") ? "left" : w[at])
    extra[0] = 0;
    if (MagFlipWord(key, " MAG_LAYOUT mirror_of map ")) return false; // haritadaki yer her odanin kendisinin
    if (f->scene &&
        !MagFlipWord(key, " title room walls wall_color wall_image wall_face shading partition tiles prop sprite layer set "
                          "area light sun floor door camera camera_zoom particles fade transition position hide body mirror "))
        return false;
    if (f->scene && n >= 2 && MagFlipWord(key, " set light layer hide body ") && strcmp(w[1], "player")) {
        const int at = MagFlipName(f, w[1]);
        if (at < 0 || f->names[at].kind == 3) return false; // yaratik gelmedi
    }
    if (!strcmp(key, "room") && n == 6 && MagNumber(w[4], &a))
        MAG_FLIP_PUT(4, W - a - 30);
    else if ((!strcmp(key, "prop") || !strcmp(key, "area")) && n >= 6 && MagNumber(w[2], &a) && MagNumber(w[4], &b)) {
        MAG_FLIP_PUT(2, W - a - b);
        if (f->scene && key[0] == 'a') n = 6; // olaylari ve zemini gelmez
    } else if (!strcmp(key, "partition"))
        for (int k = 1; k + 1 < n; k += 2) {
            if (MagNumber(w[k], &a)) MAG_FLIP_PUT(k, W - a);
        }
    else if (!strcmp(key, "door") && n >= 4) {
        if (MagFlipWord(w[1], " left right "))
            MAG_FLIP_SIDE(1);
        else if (MagNumber(w[2], &a))
            MAG_FLIP_PUT(2, W - a);
        const int target = w[3][0] == '@' ? MagFindContent(w[3] + 1) : -1, twin = target >= 0 ? MagRoomTwin(target) : -1;
        static char room[160];
        if (twin >= 0 && strlen(mag_project.entries[twin].id) < 150) {
            sprintf_s(room, sizeof(room), "@%s", mag_project.entries[twin].id);
            w[3] = room;
        }
        if (f->scene) { // kilidi, olayi, kosulu gelmez; resmi gelir
            int keep = 4;
            for (int k = 4; k + 1 < n; k += 2)
                if (!strcmp(w[k], "image")) w[4] = w[k], w[5] = w[k + 1], keep = 6;
            n = keep;
        }
    } else if (!strcmp(key, "spawn") && n >= 5 && MagNumber(w[2], &a)) {
        b = 30;
        (void)MagSpawnFlipFields(w, n, &b, extra, sizeof(extra));
        MAG_FLIP_PUT(2, W - a - b);
    } else if (!strcmp(key, "flee"))
        for (int k = 3; k + 1 < n && strcmp(w[k], "done"); k += 2) {
            if (MagNumber(w[k], &a)) MAG_FLIP_PUT(k, W - a);
        }
    else if (!strcmp(key, "particles") && n >= 4 && MagNumber(w[2], &a) && MagNumber(w[3], &b))
        MAG_FLIP_PUT(2, W - a);
    else if (!strcmp(key, "camera") && n >= 5 && MagNumber(w[1], &a) && MagNumber(w[3], &b))
        MAG_FLIP_PUT(1, W - a - b);
    else if (!strcmp(key, "emitter") && n >= 4 && MagNumber(w[2], &a))
        MAG_FLIP_PUT(2, W - a);
    else if (!strcmp(key, "sun") && n >= 3 && MagNumber(w[1], &a)) // golge oteki yana duser
        MAG_FLIP_PUT(1, a <= 180 ? 180 - a : 540 - a);
    else if (!strcmp(key, "force") && n >= 4 && MagNumber(w[2], &a))
        MAG_FLIP_PUT(2, a ? -a : 0);
    else if (!strcmp(key, "position") && n == 3 && MagNumber(w[1], &a))
        MAG_FLIP_PUT(1, a || W ? -a - W : 0);
    else if (!strcmp(key, "anim") && n == 4)
        MAG_FLIP_SIDE(3);
    else if (!strcmp(key, "wall_face") && n >= 2)
        MAG_FLIP_SIDE(1);
    else if (!strcmp(key, "tiles") && (n == 2 || (n == 3 && !strcmp(w[2], "mirror")))) {
        if (n == 3)
            n = 2;
        else
            strcpy_s(extra, sizeof(extra), " mirror");
    } else if (!strcmp(key, "set") && n == 4 && MagNumber(w[3], &a)) {
        const int at = MagFlipName(f, w[1]);
        if (!strcmp(w[2], "flip"))
            w[3] = a != 0 ? "0" : "1";
        else if (!strcmp(w[2], "rotation"))
            MAG_FLIP_PUT(3, a ? -a : 0);
        else if (!strcmp(w[2], "facing"))
            w[3] = a == 1 ? "2" : a == 2 ? "1" : w[3];
        else if (!strcmp(w[2], "x") && at >= 0)
            MAG_FLIP_PUT(3, W - a - f->names[at].w);
    }
#undef MAG_FLIP_PUT
#undef MAG_FLIP_SIDE
    MagRoomJoin(w, n, out, cap);
    if (extra[0]) strcat_s(out, cap, extra);
    return true;
}
static u32 MagTextHash(const char* text) {
    u32 h = 2166136261u;
    for (; *text; ++text) h = (h ^ (u8)*text) * 16777619u;
    return h;
}
// Kaydin kimligi: ayni kimlikli kendi satiri temeldekinin yerine gecer. Kimligi olmayan (kapi, bolme, parcacik ...) tam satiridir.
static void MagRoomKey(const char* text, char* out, size_t cap) {
    char line[1024], *w[MAG_FLIP_WORDS];
    strncpy_s(line, sizeof(line), text, _TRUNCATE);
    const int n = MagRoomWords(line, w, MAG_FLIP_WORDS);
    out[0] = 0;
    if (!n) return;
    int keep = n;
    if (MagFlipWord(
            w[0], " title room walls wall_color wall_image shading sun position fade darkness transition floor camera_zoom tiles "
                  "music ambience region hud map cinema "))
        keep = 1;
    else if (MagFlipWord(w[0],
                         " look wall_face prop sprite area light talk anim body force pit break flee when arena mirror bark read "
                         "hide savepoint layer spawn mini "))
        keep = 2;
    else if (MagFlipWord(w[0], " on set "))
        keep = 3;
    MagRoomJoin(w, keep < n ? keep : n, out, cap);
}
static bool MagRoomDropped(const char* line, const char* drop) { // 'without' kelimeleri satirin basi mi (tek ad: ikinci kelime)
    const size_t len = strlen(drop);
    if (!len) return false;
    if (!strncmp(line, drop, len) && (!line[len] || line[len] == ' ')) return true;
    if (strchr(drop, ' ')) return false;
    const char* second = strchr(line, ' ');
    return second && !strncmp(second + 1, drop, len) && (!second[1 + len] || second[1 + len] == ' ') &&
           !MagFlipWord(line, " title ");
}
// Temel oda + farklar -> acilmis metin (out). base: temelin ham metni.
static bool MagRoomExpand(const char* base, const char* own, bool scene, char* out, size_t cap) {
    static struct {
        const char* at;
        u32 hash;
        bool used, drop;
    } mine[MAG_FLIP_OWN];
    static MagRoomFlip f;
    static char line[2048], flat[2048], key[512], word[2048];
    char* w[MAG_FLIP_WORDS];
    int count = 0;
    size_t at = 0;
    memset(&f, 0, sizeof(f));
    f.scene = scene;
#define MAG_ROOM_PUT(text) \
    do { \
        const size_t put_len = strlen(text); \
        if (at + put_len + 2 > cap) return false; \
        memcpy(out + at, text, put_len), at += put_len, out[at++] = '\n', out[at] = 0; \
    } while (0)
    for (const char *p = own, *next; *p; p = next) { // kendi satirlari
        next = MagRoomLine(p, line, sizeof(line));
        strcpy_s(word, sizeof(word), line);
        const int n = MagRoomWords(word, w, MAG_FLIP_WORDS);
        if (!n || !strcmp(w[0], "MAG_LAYOUT") || !strcmp(w[0], "mirror_of")) continue;
        if (count == MAG_FLIP_OWN) return false;
        MagRoomKey(line, key, sizeof(key));
        mine[count].at = p;
        mine[count].hash = MagTextHash(key);
        mine[count].used = false;
        mine[count++].drop = !strcmp(w[0], "without");
    }
    for (const char *p = base, *next; *p; p = next) { // olculer ve adlar
        next = MagRoomLine(p, line, sizeof(line));
        const int n = MagRoomWords(line, w, MAG_FLIP_WORDS);
        f32 v = 0;
        if (n >= 2 && !strcmp(w[0], "room") && MagNumber(w[1], &v))
            f.width = v;
        else if (n >= 6 && (!strcmp(w[0], "prop") || !strcmp(w[0], "area")) && MagNumber(w[4], &v))
            MagFlipAdd(&f, w[1], v, w[0][0] == 'p' ? 1 : 2);
        else if (n >= 5 && !strcmp(w[0], "spawn")) {
            v = 30;
            (void)MagSpawnFlipFields(w, n, &v, NULL, 0);
            MagFlipAdd(&f, w[1], v, 3);
        } else if (n == 4 && !strcmp(w[0], "set") && !strcmp(w[2], "flip")) {
            const int i = MagFlipName(&f, w[1]);
            if (i >= 0) f.names[i].flip = true;
        }
    }
    if (f.width <= 0) return false;
    MAG_ROOM_PUT("MAG_LAYOUT 1");
    for (const char *p = base, *next; *p; p = next) {
        next = MagRoomLine(p, line, sizeof(line));
        char title[256] = "";
        if (!strncmp(line, "title ", 6)) strncpy_s(title, sizeof(title), line, _TRUNCATE); // baslik bosluklariyla kalir
        const int n = MagRoomWords(line, w, MAG_FLIP_WORDS);
        if (!n || !MagFlipRecord(&f, w, n, flat, sizeof(flat))) continue;
        if (title[0]) {
            for (size_t k = strlen(title); k && (title[k - 1] == '\r' || title[k - 1] == ' '); --k) title[k - 1] = 0;
            strcpy_s(flat, sizeof(flat), title);
        }
        char follow[96] = "";
        if (n >= 3 && !strcmp(w[0], "sprite")) { // resim de ters: 'set ad flip' satiri yoksa eklenir
            const int i = MagFlipName(&f, w[1]);
            if (i >= 0 && !f.names[i].flip) sprintf_s(follow, sizeof(follow), "set %s flip 1", w[1]);
        }
        for (int pass = 0; pass < 2; ++pass) {
            const char* text = pass ? follow : flat;
            if (!text[0]) continue;
            bool dropped = false;
            int mine_at = -1;
            MagRoomKey(text, key, sizeof(key));
            const u32 hash = MagTextHash(key);
            for (int i = 0; i < count && !dropped; ++i) {
                if (mine[i].drop) {
                    (void)MagRoomLine(mine[i].at, word, sizeof(word));
                    const int k = MagRoomWords(word, w, MAG_FLIP_WORDS);
                    char drop[1024];
                    MagRoomJoin(w + 1, k - 1, drop, sizeof(drop));
                    dropped = MagRoomDropped(text, drop);
                } else if (!mine[i].used && mine_at < 0 && mine[i].hash == hash) {
                    char other[512];
                    (void)MagRoomLine(mine[i].at, word, sizeof(word));
                    MagRoomKey(word, other, sizeof(other));
                    if (!strcmp(other, key)) mine_at = i;
                }
            }
            if (mine_at >= 0) {
                (void)MagRoomLine(mine[mine_at].at, word, sizeof(word));
                word[strcspn(word, "\r")] = 0;
                mine[mine_at].used = true;
                MAG_ROOM_PUT(word);
            } else if (!dropped)
                MAG_ROOM_PUT(text);
        }
    }
    for (int i = 0; i < count; ++i) {
        if (mine[i].used || mine[i].drop) continue;
        (void)MagRoomLine(mine[i].at, word, sizeof(word));
        word[strcspn(word, "\r")] = 0;
        MAG_ROOM_PUT(word);
    }
#undef MAG_ROOM_PUT
    return true;
}
// Ham oda metnini yerinde acar; oteki yuz degilse dokunmaz. Acilamazsa 'mirror_of' satiri kalir (oda yuklenirken hata soyler).
static bool MagRoomUnfold(char* text, size_t cap) {
    static char base[MAG_ROOM_TEXT_BYTES], out[MAG_ROOM_TEXT_BYTES];
    char id[128], other[128];
    bool scene = false;
    if (!MagRoomMirrorOf(text, id, sizeof(id), &scene)) return true;
    const int asset = MagFindContent(id);
    if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_ROOM ||
        !MagRoomSource(mag_project.entries[asset].file, base, sizeof(base)) ||
        MagRoomMirrorOf(base, other, sizeof(other), NULL) || !MagRoomExpand(base, text, scene, out, sizeof(out)) ||
        strlen(out) >= cap)
        return true;
    strcpy_s(text, cap, out);
    return true;
}
static bool MagReadRoomText(const char* file, char* text, size_t cap) {
    return MagReadDataText(file, text, cap) && MagRoomUnfold(text, cap);
}
