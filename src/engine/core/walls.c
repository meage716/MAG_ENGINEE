// Oda duvarlari (Asama 25.4e): uc stil, renk, doku ve 3B hissi. Oda kayitlari:
//   walls                              ustten ince: her yan 32 px (eski)
//   walls flat [kalinlik]              ustten ince, kalinlik
//   walls front [ust [yan [alt]]]      onden yuksek (Stardew): ust duvarin yuzu gorunur, tablolarla suslenir (112 24 16)
//   walls deep [ust [yan [alt]]]       derin (Lamentum): yuksek ve koyu ust duvar, kalin yanlar (96 40 40)
//   wall_color RRGGBB [RRGGBB]         duvar yuzu ve ust kenar rengi
//   wall_image @image.x [fit]          duvar yuzunun dokusu (yan yana dosenir; fit: yuzun boyuna oturur, supurgelik altta)
//   shading 0..100                     3B hissi: nesne ve oyuncu golgesi, duvar dibi kararmasi, yuzde isik gecisi
//   wall_face back|left|right|front|inner [@image.x|none] [fit] [RRGGBB] [height N]   (27.5g) kenar basina gorunum:
//       doku (yoksa wall_image; none: dokusuz), renk (yoksa wall_color), uzatma (3B): arka yuzun boyu, yan duvarin ic
//       yuzu (en cok yan kalinligi), on duvarin yuksekligi (nesnelerin onunde cizilir; oyuncu arkasina girince alcalir),
//       ic bolme duvarinin yuzu. Carpisma degismez (kalinliklar walls kaydindan).
// Carpisma sinirlari durumdadir (mag_wall yanlar, mag_wall_top, mag_wall_bottom); gorunum oda verisinden okunur
// (durum degil: kayittan donunce ayni oda dosyasindan yeniden kurulur). Motor ve editor ayni cizimi kullanir.
enum { MAG_WALL_FLAT, MAG_WALL_FRONT, MAG_WALL_DEEP, MAG_WALL_STYLES };
static const char* mag_wall_styles[MAG_WALL_STYLES] = {"flat", "front", "deep"};
enum { MAG_FACE_BACK, MAG_FACE_LEFT, MAG_FACE_RIGHT, MAG_FACE_FRONT, MAG_FACE_INNER, MAG_FACES };
static const char* mag_wall_faces[MAG_FACES] = {"back", "left", "right", "front", "inner"};
typedef struct {
    char image[96];
    int image_mode; // 0 genel doku, 1 kendi dokusu, 2 dokusuz
    bool fit, has_height;
    u32 color; // 0: genel renk
    f32 height;
} MagWallFace;
typedef struct {
    int style, shading;
    f32 top, side, bottom;
    u32 face, cap;
    char image[96];
    bool image_fit; // 25.7d
    MagWallFace faces[MAG_FACES]; // 27.5g
} MagWallLook;
typedef struct {
    f32 ox, oy, z; // dunya -> ekran: ox + x * z
} MagWallView;
static void MagWallDefaults(int style, MagWallLook* l) {
    memset(l, 0, sizeof(*l));
    l->style = style;
    if (style == MAG_WALL_FRONT)
        l->top = 112, l->side = 24, l->bottom = 16, l->face = 0x8A7A66, l->cap = 0x3B3530, l->shading = 50;
    else if (style == MAG_WALL_DEEP)
        l->top = 96, l->side = 40, l->bottom = 40, l->face = 0x4A5058, l->cap = 0x22262B, l->shading = 70;
    else
        l->top = l->side = l->bottom = 32, l->face = 0x667075, l->cap = 0x404C54;
}
static bool MagWallNumber(const char* text, f32 low, f32 high, f32* out) {
    char* end = NULL;
    double v = strtod(text, &end);
    if (!end || *end || !isfinite(v) || v < low || v > high) return false;
    *out = (f32)floorf((f32)v + 0.5f);
    return true;
}
// walls [stil [ust [yan [alt]]]] (flat: [kalinlik]).
static bool MagWallRecord(char** w, int n, MagWallLook* l) {
    int style = MAG_WALL_FLAT;
    if (n >= 2) {
        style = -1;
        for (int s = 0; s < MAG_WALL_STYLES; ++s)
            if (!strcmp(w[1], mag_wall_styles[s])) style = s;
        if (style < 0) return false;
    }
    MagWallLook old = *l;
    bool keep = l->face != 0; // renk, doku ve kenar kayitlari once gelmis olabilir
    MagWallDefaults(style, l);
    if (keep) {
        l->face = old.face, l->cap = old.cap, l->shading = old.shading, l->image_fit = old.image_fit;
        strcpy_s(l->image, sizeof(l->image), old.image);
        memcpy(l->faces, old.faces, sizeof(l->faces));
    }
    if (style == MAG_WALL_FLAT) {
        if (n > 3) return false;
        if (n == 3 && !MagWallNumber(w[2], 8, 200, &l->top)) return false;
        l->side = l->bottom = l->top;
        return true;
    }
    if (n > 5 || (n >= 3 && !MagWallNumber(w[2], 16, 400, &l->top)) || (n >= 4 && !MagWallNumber(w[3], 8, 200, &l->side)) ||
        (n >= 5 && !MagWallNumber(w[4], 8, 200, &l->bottom)))
        return false;
    return true;
}
static bool MagWallColor(const char* text, u32* out) {
    if (strlen(text) != 6) return false;
    u32 v = 0;
    for (int i = 0; i < 6; ++i) {
        char h = text[i];
        int d = h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1;
        if (d < 0) return false;
        v = v * 16 + (u32)d;
    }
    *out = v;
    return true;
}
// wall_color / wall_image / shading. Donus: 1 islendi, 0 baska kayit, -1 gecersiz.
static int MagWallOption(char** w, int n, MagWallLook* l) {
    if (!strcmp(w[0], "wall_color")) {
        if (l->face == 0) MagWallDefaults(MAG_WALL_FLAT, l);
        if ((n != 2 && n != 3) || !MagWallColor(w[1], &l->face) || (n == 3 && !MagWallColor(w[2], &l->cap))) return -1;
        if (!l->face) l->face = 1; // siyah: 0 "yazilmadi" sayilmasin
        return 1;
    }
    if (!strcmp(w[0], "wall_image")) {
        if (l->face == 0) MagWallDefaults(MAG_WALL_FLAT, l);
        if ((n != 2 && (n != 3 || strcmp(w[2], "fit"))) || w[1][0] != '@' || strlen(w[1]) >= sizeof(l->image)) return -1;
        strcpy_s(l->image, sizeof(l->image), w[1]);
        l->image_fit = n == 3;
        return 1;
    }
    if (!strcmp(w[0], "shading")) {
        f32 v;
        if (l->face == 0) MagWallDefaults(MAG_WALL_FLAT, l);
        if (n != 2 || !MagWallNumber(w[1], 0, 100, &v)) return -1;
        l->shading = (int)v;
        return 1;
    }
    if (!strcmp(w[0], "wall_face")) { // 27.5g
        if (l->face == 0) MagWallDefaults(MAG_WALL_FLAT, l);
        int side = -1;
        for (int s = 0; n >= 2 && s < MAG_FACES; ++s)
            if (!strcmp(w[1], mag_wall_faces[s])) side = s;
        if (side < 0 || n < 3) return -1;
        MagWallFace f = {0};
        for (int k = 2; k < n; ++k) {
            if (w[k][0] == '@' && !f.image_mode && strlen(w[k]) < sizeof(f.image))
                strcpy_s(f.image, sizeof(f.image), w[k]), f.image_mode = 1;
            else if (!strcmp(w[k], "none") && !f.image_mode)
                f.image_mode = 2;
            else if (!strcmp(w[k], "fit"))
                f.fit = true;
            else if (!strcmp(w[k], "height") && k + 1 < n && MagWallNumber(w[k + 1], 0, 400, &f.height))
                f.has_height = true, ++k;
            else if (!f.color && MagWallColor(w[k], &f.color)) {
                if (!f.color) f.color = 1;
            } else
                return -1;
        }
        l->faces[side] = f;
        return 1;
    }
    return 0;
}
// Kenarin dokusu (yoksa NULL), rengi ve uzatmasi (verilmediyse varsayilan).
static const char* MagFaceImage(const MagWallLook* l, int side, bool* fit) {
    const MagWallFace* f = &l->faces[side];
    if (f->image_mode == 2) return NULL;
    if (f->image_mode == 1) return *fit = f->fit, f->image;
    *fit = l->image_fit;
    return l->image[0] ? l->image : NULL;
}
static u32 MagFaceColor(const MagWallLook* l, int side, u32 fallback) {
    return l->faces[side].color ? l->faces[side].color : fallback;
}
static f32 MagFaceHeight(const MagWallLook* l, int side, f32 fallback) {
    return l->faces[side].has_height ? l->faces[side].height : fallback;
}
// Oda metninden gorunum (editor de kullanir). on: walls kaydi var.
static void MagWallParseText(const char* text, MagWallLook* l, bool* on) {
    memset(l, 0, sizeof(*l));
    *on = false;
    MagWallLook options = {0};
    char row[512];
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len < sizeof(row)) {
            memcpy(row, p, len);
            row[len] = 0;
            char* hash = strchr(row, '#');
            if (hash) *hash = 0;
            char* w[8];
            int n = 0;
            char* context = NULL;
            for (char* word = strtok_s(row, " \t\r", &context); word && n < 8; word = strtok_s(NULL, " \t\r", &context))
                w[n++] = word;
            if (n && !strcmp(w[0], "walls")) {
                MagWallLook look = options;
                if (MagWallRecord(w, n, &look)) *l = look, *on = true;
            } else if (n)
                (void)MagWallOption(w, n, *on ? l : &options);
        }
        p += len + (end ? 1 : 0);
    }
    if (!*on) *l = options; // renk ve doku kayitlari walls'tan once de sonra da gelebilir
}
#define MAG_PARTITIONS 48
typedef struct {
    f32 x0, y0, x1, y1;
    bool low; // alcak duvar (Eksikler 4): atilinca ustunden gecilir, gorusu kesmez
} MagPartition; // ic bolme duvari parcasi (25.4f, asagida)
static int MagPartitionParseText(const char* text, MagPartition* out, int cap);
typedef struct {
    int angle, length, strength; // strength 0: kayit yok
} MagSun; // oda kaydi `sun` (cast_shadows.c)
static bool MagSunRecord(char** w, int n, MagSun* s);
static void MagSunParseText(const char* text, MagSun* s);
static struct {
    int room;
    bool on;
    MagWallLook look;
    MagPartition parts[MAG_PARTITIONS]; // ic bolme duvarlari (25.4f)
    int part_count;
    MagSun sun; // gunes ya da ay golgesi (Eksikler 19)
} mag_wall_cache = {INT_MIN};
static const MagWallLook* MagWallLookNow(void) {
    if (mag_wall_cache.room != mag_room_id) {
        mag_wall_cache.room = mag_room_id;
        const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
        static char text[MAG_ROOM_TEXT_BYTES];
        mag_wall_cache.on = false;
        mag_wall_cache.part_count = 0;
        memset(&mag_wall_cache.sun, 0, sizeof(mag_wall_cache.sun));
        if (file && MagReadRoomText(file, text, sizeof(text))) {
            MagWallParseText(text, &mag_wall_cache.look, &mag_wall_cache.on);
            mag_wall_cache.part_count = MagPartitionParseText(text, mag_wall_cache.parts, MAG_PARTITIONS);
            MagSunParseText(text, &mag_wall_cache.sun);
        }
        if (!mag_wall_cache.on) MagWallDefaults(MAG_WALL_FLAT, &mag_wall_cache.look); // kodla kurulan oda: RoomWalls
    }
    MagWallLook* l = &mag_wall_cache.look; // carpisma sinirlari durumdan (kod RoomWalls ile de kurar)
    l->side = mag_wall, l->top = mag_wall_top, l->bottom = mag_wall_bottom;
    return l;
}
static u32 MagShade(u32 c, f32 k) {
    u32 out = 0;
    for (int s = 0; s < 24; s += 8) {
        f32 v = (f32)((c >> s) & 255) * k;
        out |= (u32)(v < 0 ? 0 : v > 255 ? 255 : v + 0.5f) << s;
    }
    return out;
}
static void MagWallRect(const MagWallView* v, f32 x, f32 y, f32 w, f32 h, u32 color) {
    if (w <= 0 || h <= 0) return;
    Rect(v->ox + x * v->z, v->oy + y * v->z, w * v->z, h * v->z, color);
}
// Dikey gecis: ust renkten alt renge (bantlarla).
static void MagWallGradient(const MagWallView* v, f32 x, f32 y, f32 w, f32 h, u32 top, u32 bottom) {
    int bands = (int)(h * v->z / 3) + 1;
    if (bands > 48) bands = 48;
    for (int b = 0; b < bands; ++b) {
        f32 t = bands > 1 ? (f32)b / (f32)(bands - 1) : 0, y0 = y + h * (f32)b / (f32)bands,
            y1 = y + h * (f32)(b + 1) / (f32)bands;
        u32 c = 0;
        for (int s = 0; s < 24; s += 8)
            c |= (u32)((f32)((top >> s) & 255) * (1 - t) + (f32)((bottom >> s) & 255) * t + 0.5f) << s;
        MagWallRect(v, x, y0, w, y1 - y0 + 0.01f, c);
    }
}
// Uretilen yari saydam gorseller: yumusak elips golge ve duvar dibi kararmasi (yukaridan asagi azalir).
static void MagFillShadow(u32* px, int w, int h) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            f32 dx = ((f32)x + 0.5f) / (f32)w * 2 - 1, dy = ((f32)y + 0.5f) / (f32)h * 2 - 1, d = dx * dx + dy * dy;
            f32 a = d >= 1 ? 0 : (1 - d) * (1 - d);
            px[y * w + x] = (u32)(a * 150.0f) << 24;
        }
}
static void MagFillFadeDown(u32* px, int w, int h) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            f32 t = 1 - ((f32)y + 0.5f) / (f32)h;
            px[y * w + x] = (u32)(t * t * 170.0f) << 24;
        }
}
static void MagFillFadeRight(u32* px, int w, int h) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            f32 t = 1 - ((f32)x + 0.5f) / (f32)w;
            px[y * w + x] = (u32)(t * t * 120.0f) << 24;
        }
}
static void MagFillFadeLeft(u32* px, int w, int h) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            f32 t = ((f32)x + 0.5f) / (f32)w;
            px[y * w + x] = (u32)(t * t * 120.0f) << 24;
        }
}
// --- Ic bolme duvarlari (25.4f) ---------------------------------------------------------------------------------------
// Oda kaydi 'partition x0 y0 x1 y1 [x2 y2 ...]' (2..7 nokta): yatay ya da dikey parcalardan kirik cizgi (L, U bicimli
// koridor). Duvar odanin duvar gorunumunu kullanir: kalinlik yan duvarinki (8..64; duvarsiz odada 24); yuksek stillerde
// (front/deep) on yuzun boyu ust duvarin %80'i, dokusu ve rengi ust duvarinki; ustten (flat) bakista yalniz kapak.
// Carpisma: parcanin ayak izi (cizgi ortada, kalinlik kadar; koseler ortusur). Cizim nesnelerle ayak cizgisine gore
// siralanir (oyuncu duvarin arkasinda kalabilir); dikey parca dilimlere bolunur, on yuz yalniz alt ucta.
static bool MagPartitionRecord(char** w, int n, MagPartition* out, int* count, int cap) {
    bool low = n > 5 && !strcmp(w[n - 1], "low");
    if (low) --n;
    if (n < 5 || n > 15 || !(n & 1) || strcmp(w[0], "partition")) return false;
    f32 px = 0, py = 0;
    for (int k = 1; k + 1 < n; k += 2) {
        f32 x, y;
        if (!MagWallNumber(w[k], -4096, 65536, &x) || !MagWallNumber(w[k + 1], -4096, 65536, &y)) return false;
        if (k > 1) {
            if ((x != px && y != py) || (x == px && y == py)) return false; // yalniz yatay ya da dikey
            if (out && *count < cap) out[(*count)++] = (MagPartition){px, py, x, y, low};
        }
        px = x, py = y;
    }
    return true;
}
static int MagPartitionParseText(const char* text, MagPartition* out, int cap) {
    int count = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], *w[16];
        int n = 0;
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            char* hash = strchr(line, '#');
            if (hash) *hash = 0;
            char* context = NULL;
            for (char* t = strtok_s(line, " \t\r", &context); t && n < 16; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
            if (n && !strcmp(w[0], "partition")) (void)MagPartitionRecord(w, n, out, &count, cap);
        }
        p += len + (end ? 1 : 0);
    }
    return count;
}
static f32 MagPartitionThick(const MagWallLook* l, bool walls) {
    return walls ? fminf(fmaxf(l->side, 8), 64) : 24;
}
static f32 MagPartitionHeight(const MagWallLook* l) {
    return MagFaceHeight(l, MAG_FACE_INNER, l->style == MAG_WALL_FLAT ? 0 : l->top * 0.8f);
}
static void MagWallTexture(const MagWallView* v, int image, bool fit, f32 x0, f32 y0, f32 w, f32 h);
static void MagPartitionBox(const MagPartition* p, f32 t, f32* x, f32* y, f32* w, f32* h) {
    *x = fminf(p->x0, p->x1) - t * 0.5f, *y = fminf(p->y0, p->y1) - t * 0.5f;
    *w = fabsf(p->x1 - p->x0) + t, *h = fabsf(p->y1 - p->y0) + t;
}
// Bir dilim: kapak (ayak izinin yuz boyu kadar yukarisinda), istenirse on yuz (dilimin altinda, doku ya da renk).
static f32 MagPartitionLowHeight(f32 height) { // alcak duvar: atlanabilecegi boyundan belli
    return fminf(height * 0.35f, 18);
}
static void MagDrawPartitionPiece(const MagWallLook* l, const MagWallView* v, f32 x, f32 y, f32 w, f32 h, bool face,
                                  bool top_edge, bool low) {
    f32 H = MagPartitionHeight(l), s = (f32)l->shading / 100.0f;
    if (low) H = MagPartitionLowHeight(H);
    bool own = l->face != 0x667075 && l->face, fit = false;
    u32 color = MagFaceColor(l, MAG_FACE_INNER, l->face);
    u32 cap = l->style == MAG_WALL_FLAT ? (own || l->faces[MAG_FACE_INNER].color ? MagShade(color, 0.7f) : 0x404C54) : l->cap;
    const char* name = MagFaceImage(l, MAG_FACE_INNER, &fit);
    int image = name ? MagLoadImage(name) : -1;
    if (low) cap = MagShade(cap, 1.3f);
    MagWallRect(v, x, y - H, w, h, cap);
    if (H <= 0 && image >= 0) MagWallTexture(v, image, fit, x, y, w, h); // ustten bakista doku kapakta
    if (top_edge)
        MagWallRect(v, x, y - H, w, 1, MagShade(cap, 1.5f)); // ust kenar isigi yalniz parcanin basinda (dilim cizgisi olmaz)
    if (!face || H <= 0) return;
    f32 top = y + h - H, base = fminf(6, H * 0.06f);
    if (image >= 0 && MagImageAt(image) && MagImageAt(image)->width > 0)
        MagWallTexture(v, image, fit, x, top, w, H - base);
    else
        MagWallGradient(v, x, top, w, H - base, MagShade(color, 1 - 0.3f * s), color);
    MagWallRect(v, x, y + h - base, w, base, MagShade(color, 0.55f));
}
// Bolme duvarlarinin dilimleri (ayak cizgisine gore sirali).
typedef struct {
    f32 x, y, w, h;
    bool face, top, low;
} MagPartitionSlice;
static int MagPartitionSlices(const MagPartition* parts, int count, f32 t, MagPartitionSlice* out, int cap) {
    int n = 0;
    for (int i = 0; i < count; ++i) {
        f32 x, y, w, h;
        MagPartitionBox(&parts[i], t, &x, &y, &w, &h);
        if (parts[i].y0 == parts[i].y1) { // yatay: tek dilim
            if (n < cap) out[n++] = (MagPartitionSlice){x, y, w, h, true, true, parts[i].low};
            continue;
        }
        int k = (int)ceilf(h / t);
        if (k > 32) k = 32;
        f32 step = h / (f32)k;
        for (int j = 0; j < k && n < cap; ++j)
            out[n++] = (MagPartitionSlice){x, y + (f32)j * step, w, step, j == k - 1, j == 0, parts[i].low};
    }
    for (int i = 1; i < n; ++i) { // ayak cizgisine gore (esitlikte eklenis sirasi)
        MagPartitionSlice s = out[i];
        int j = i;
        while (j > 0 && out[j - 1].y + out[j - 1].h > s.y + s.h) out[j] = out[j - 1], --j;
        out[j] = s;
    }
    return n;
}
// Editor: hepsini birden (siralama gerekmez).
static void MagDrawPartitionsAt(const MagWallLook* l, bool walls, const MagPartition* parts, int count, const MagWallView* v) {
    static MagPartitionSlice slices[MAG_PARTITIONS * 33];
    int n = MagPartitionSlices(parts, count, MagPartitionThick(l, walls), slices, MAG_PARTITIONS * 33);
    for (int i = 0; i < n; ++i)
        MagDrawPartitionPiece(l, v, slices[i].x, slices[i].y, slices[i].w, slices[i].h, slices[i].face, slices[i].top,
                              slices[i].low);
}
// Duvar dokusu bir dikdortgene doser (fit: doku yuksekligi h'ye olceklenir).
static void MagWallTexture(const MagWallView* v, int image, bool fit, f32 x0, f32 y0, f32 w, f32 h) {
    const MagImage* im = MagImageAt(image);
    if (!im || im->width <= 0 || im->height <= 0 || w <= 0 || h <= 0) return;
    f32 k = fit ? h / (f32)im->height : (f32)mag_pixel_scale, tw = (f32)im->width * k, th = (f32)im->height * k;
    for (f32 y = y0; y < y0 + h - 0.5f; y += th)
        for (f32 x = x0; x < x0 + w - 0.5f; x += tw) {
            int sw = (int)fminf((f32)im->width, (x0 + w - x) / k + 0.5f),
                sh = (int)fminf((f32)im->height, (y0 + h - y) / k + 0.5f);
            if (sw > 0 && sh > 0) MagDrawImageScaled(image, 0, 0, sw, sh, v->ox + x * v->z, v->oy + y * v->z, k * v->z, k * v->z);
        }
}
// Kenarin yuklu dokusu (yoksa -1).
static int MagFaceLoad(const MagWallLook* l, int side, bool* fit) {
    const char* name = MagFaceImage(l, side, fit);
    int image = name ? MagLoadImage(name) : -1;
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    return im && im->width > 0 && im->height > 0 ? image : -1;
}
static void MagDrawWallsAt(const MagWallLook* l, f32 W, f32 H, const MagWallView* v) {
    f32 s = (f32)l->shading / 100.0f;
    bool fit = false;
    if (l->style == MAG_WALL_FLAT) { // ustten ince: dort bant (renk ve doku kenar kenar), 3B hissi zemin kararmasi
        bool own = l->face != 0x667075 && l->face;
        if (s > 0) {
            int down = MagMakeImage("#mag_fade_down", 2, 32, MagFillFadeDown),
                right = MagMakeImage("#mag_fade_right", 32, 2, MagFillFadeRight),
                left = MagMakeImage("#mag_fade_left", 32, 2, MagFillFadeLeft);
            f32 band = l->top * 1.2f * s, side_band = l->side * 1.2f * s, inner = H - l->top - l->bottom;
            if (down >= 0 && band > 1)
                MagDrawImageScaled(down, 0, 0, 2, 32, v->ox + l->side * v->z, v->oy + l->top * v->z, (W - 2 * l->side) * v->z / 2,
                                   band * v->z / 32);
            if (right >= 0 && side_band > 1)
                MagDrawImageScaled(right, 0, 0, 32, 2, v->ox + l->side * v->z, v->oy + l->top * v->z, side_band * v->z / 32,
                                   inner * v->z / 2);
            if (left >= 0 && side_band > 1)
                MagDrawImageScaled(left, 0, 0, 32, 2, v->ox + (W - l->side - side_band) * v->z, v->oy + l->top * v->z,
                                   side_band * v->z / 32, inner * v->z / 2);
        }
        MagWallRect(v, 0, 0, W, l->top, MagFaceColor(l, MAG_FACE_BACK, own ? l->face : 0x667075));
        int image = MagFaceLoad(l, MAG_FACE_BACK, &fit);
        if (image >= 0) MagWallTexture(v, image, fit, 0, 0, W, l->top);
        for (int k = 0; k < 2; ++k) {
            int side = k ? MAG_FACE_RIGHT : MAG_FACE_LEFT;
            f32 x = k ? W - l->side : 0;
            u32 c = l->faces[side].color ? MagShade(l->faces[side].color, 0.7f) : own ? MagShade(l->face, 0.7f) : 0x404C54;
            MagWallRect(v, x, 0, l->side, H, c);
            image = MagFaceLoad(l, side, &fit);
            if (image >= 0) MagWallTexture(v, image, fit, x, 0, l->side, H);
        }
        u32 c = l->faces[MAG_FACE_FRONT].color ? MagShade(l->faces[MAG_FACE_FRONT].color, 0.55f)
                : own                          ? MagShade(l->face, 0.55f)
                                               : 0x303A43;
        MagWallRect(v, 0, H - l->bottom, W, l->bottom, c);
        image = MagFaceLoad(l, MAG_FACE_FRONT, &fit);
        if (image >= 0) MagWallTexture(v, image, fit, 0, H - l->bottom, W, l->bottom);
        return;
    }
    f32 cap = fminf(l->top * 0.18f, 18), base = fminf(6, l->top * 0.06f);
    bool deep = l->style == MAG_WALL_DEEP;
    // Zemin kararmasi (duvarlarin dibi): once, duvarlar ustune cizilir.
    if (s > 0) {
        int down = MagMakeImage("#mag_fade_down", 2, 32, MagFillFadeDown),
            right = MagMakeImage("#mag_fade_right", 32, 2, MagFillFadeRight),
            left = MagMakeImage("#mag_fade_left", 32, 2, MagFillFadeLeft);
        f32 band = (deep ? 0.55f : 0.35f) * l->top * s, side_band = (deep ? 1.2f : 0.8f) * l->side * s;
        if (down >= 0 && band > 1)
            MagDrawImageScaled(down, 0, 0, 2, 32, v->ox + l->side * v->z, v->oy + l->top * v->z, (W - 2 * l->side) * v->z / 2,
                               band * v->z / 32);
        if (right >= 0 && side_band > 1)
            MagDrawImageScaled(right, 0, 0, 32, 2, v->ox + l->side * v->z, v->oy + l->top * v->z, side_band * v->z / 32,
                               (H - l->top - l->bottom) * v->z / 2);
        if (left >= 0 && side_band > 1)
            MagDrawImageScaled(left, 0, 0, 32, 2, v->ox + (W - l->side - side_band) * v->z, v->oy + l->top * v->z,
                               side_band * v->z / 32, (H - l->top - l->bottom) * v->z / 2);
    }
    // Arka (ust) duvar: yuzun boyu (uzatma) kadar yuz; ustunde kenar, daha ustu karanlik bosluk; supurgelik.
    f32 fh = fminf(fmaxf(MagFaceHeight(l, MAG_FACE_BACK, l->top - cap - base), 0), fmaxf(l->top - base - 1, 0));
    f32 cy = fmaxf(l->top - base - fh - cap, 0), caph = fminf(cap, l->top - base - fh);
    if (cy > 0) MagWallRect(v, 0, 0, W, cy, MagShade(l->cap, 0.6f));
    MagWallRect(v, 0, cy, W, caph, l->cap);
    MagWallRect(v, 0, cy + caph - 1, W, 1, MagShade(l->cap, 1.5f));
    u32 back = MagFaceColor(l, MAG_FACE_BACK, l->face);
    int image = MagFaceLoad(l, MAG_FACE_BACK, &fit);
    f32 face_top = cy + caph, face_h = l->top - base - face_top;
    if (image >= 0) {
        MagWallTexture(v, image, fit, 0, face_top, W, face_h);
        if (s > 0) { // yuzun ustu golgede
            int down = MagMakeImage("#mag_fade_down", 2, 32, MagFillFadeDown);
            if (down >= 0)
                MagDrawImageScaled(down, 0, 0, 2, 32, v->ox, v->oy + face_top * v->z, W * v->z / 2,
                                   face_h * 0.6f * s * v->z / 32);
        }
    } else
        MagWallGradient(v, 0, face_top, W, face_h, MagShade(back, 1 - (deep ? 0.55f : 0.3f) * s), back);
    MagWallRect(v, 0, l->top - base, W, base, MagShade(back, 0.55f));
    // Yanlar: ustten gorulen duvar kapagi (kendi dokusu verildiyse dokulu); ic kenari aydinlik; ic yuz (uzatma) serit.
    u32 side = MagShade(l->cap, deep ? 1.0f : 1.15f);
    for (int k = 0; k < 2; ++k) {
        int f = k ? MAG_FACE_RIGHT : MAG_FACE_LEFT;
        f32 x = k ? W - l->side : 0;
        MagWallRect(v, x, cap, l->side, H - cap, side);
        int own = l->faces[f].image_mode == 1 ? MagFaceLoad(l, f, &fit) : -1;
        if (own >= 0) MagWallTexture(v, own, fit, x, cap, l->side, H - cap);
    }
    MagWallRect(v, l->side - 2, l->top, 2, H - l->top - l->bottom, MagShade(side, 1.6f));
    MagWallRect(v, W - l->side, l->top, 2, H - l->top - l->bottom, MagShade(side, 1.6f));
    for (int k = 0; k < 2; ++k) {
        int f = k ? MAG_FACE_RIGHT : MAG_FACE_LEFT;
        f32 strip = fminf(fmaxf(MagFaceHeight(l, f, deep ? fminf(l->side * 0.35f, 14) : 0), 0), l->side),
            x = k ? W - l->side : l->side - strip, h = H - l->top - l->bottom;
        if (strip <= 0 || h <= 0) continue;
        u32 c = MagFaceColor(l, f, l->face);
        int strip_image = MagFaceLoad(l, f, &fit);
        if (strip_image >= 0) {
            MagWallTexture(v, strip_image, fit, x, l->top, strip, h);
            int fade = MagMakeImage(k ? "#mag_fade_left" : "#mag_fade_right", 32, 2, k ? MagFillFadeLeft : MagFillFadeRight);
            if (fade >= 0) // ic yuz koseye dogru kararir
                MagDrawImageScaled(fade, 0, 0, 32, 2, v->ox + x * v->z, v->oy + l->top * v->z, strip * v->z / 32, h * v->z / 2);
        } else
            MagWallGradient(v, x, l->top, strip, h, MagShade(c, 0.55f), MagShade(c, 0.8f));
    }
    MagWallRect(v, 0, H - l->bottom, W, l->bottom, MagShade(l->cap, 0.85f));
    int front = l->faces[MAG_FACE_FRONT].image_mode == 1 ? MagFaceLoad(l, MAG_FACE_FRONT, &fit) : -1;
    if (front >= 0) MagWallTexture(v, front, fit, 0, H - l->bottom, W, l->bottom);
    MagWallRect(v, l->side, H - l->bottom, W - 2 * l->side, 2, MagShade(l->cap, 1.6f));
}
// On duvar yuksekligi (27.5g): nesnelerin onunde, alt duvarin kapagi yukseltilmis ve altinda dis yuzu. cut: oyuncu
// arkasindayken alcak cizilir (duvar kesilir, oyuncu gorunur).
static void MagDrawWallsFrontAt(const MagWallLook* l, f32 W, f32 H, const MagWallView* v, bool cut) {
    f32 fh = MagFaceHeight(l, MAG_FACE_FRONT, 0), s = (f32)l->shading / 100.0f;
    if (fh <= 0 || l->bottom <= 0) return;
    if (cut) fh = fminf(fh, 6);
    bool own = l->face != 0x667075 && l->face, fit = false;
    u32 cap = l->style == MAG_WALL_FLAT ? (own ? MagShade(l->face, 0.55f) : 0x303A43) : MagShade(l->cap, 0.85f);
    f32 y0 = H - l->bottom - fh;
    MagWallRect(v, 0, y0, W, l->bottom, cap);
    MagWallRect(v, 0, y0, W, 1, MagShade(cap, 1.6f));
    u32 c = MagFaceColor(l, MAG_FACE_FRONT, l->face);
    int image = MagFaceLoad(l, MAG_FACE_FRONT, &fit);
    if (image >= 0)
        MagWallTexture(v, image, fit, 0, H - fh, W, fh);
    else
        MagWallGradient(v, 0, H - fh, W, fh, MagShade(c, 1 - 0.2f * s), MagShade(c, 0.7f));
    MagWallRect(v, 0, H - fh, W, 1, MagShade(cap, 0.6f)); // kapagin golgesi
}
// Oyunda bolme duvarlari: kare basinda dilimler siralanir, nesne ve oyuncu cizilirken ayak cizgisine kadar olanlar cizilir.
static MagPartitionSlice mag_part_slices[MAG_PARTITIONS * 33];
static int mag_part_slice_count, mag_part_slice_next;
static void MagPartitionsBegin(void) {
    const MagWallLook* l = MagWallLookNow();
    mag_part_slice_count = MagPartitionSlices(mag_wall_cache.parts, mag_wall_cache.part_count, MagPartitionThick(l, mag_wall > 0),
                                              mag_part_slices, MAG_PARTITIONS * 33);
    mag_part_slice_next = 0;
}
static void MagPartitionsUntil(f32 foot) {
    if (mag_part_slice_next >= mag_part_slice_count) return;
    const MagWallLook* l = MagWallLookNow();
    f32 zoom = MagCameraZoom();
    MagWallView v = {-MagRenderCameraX() * zoom, -MagRenderCameraY() * zoom, zoom};
    while (mag_part_slice_next < mag_part_slice_count) {
        const MagPartitionSlice* s = &mag_part_slices[mag_part_slice_next];
        if (s->y + s->h > foot) break;
        MagDrawPartitionPiece(l, &v, s->x, s->y, s->w, s->h, s->face, s->top, s->low);
        ++mag_part_slice_next;
    }
}
// Carpisma: ayak kutusu bolme duvarinin ayak izine girmez (tilemap ile ayni kurallar; baslangicta degilen engel sayilmaz).
// block: MAG_BLOCK_* (obstacles.h); atilan oyuncu alcak duvarin ustunden gecer.
static bool MagPartitionStops(const MagPartition* p, int block) {
    return ((p->low ? MAG_TILE_LOW : MAG_TILE_SOLID) & block) != 0;
}
static bool MagPartitionRect(f32 x, f32 y, f32 w, f32 d, int block) {
    const MagWallLook* l = MagWallLookNow();
    f32 t = MagPartitionThick(l, mag_wall > 0);
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        if (!MagPartitionStops(&mag_wall_cache.parts[i], block)) continue;
        f32 bx, by, bw, bh;
        MagPartitionBox(&mag_wall_cache.parts[i], t, &bx, &by, &bw, &bh);
        if (x < bx + bw && x + w > bx && y < by + bh && y + d > by) return true;
    }
    return false;
}
static f32 MagPartitionSweepX(f32 x, f32 next, f32 width, f32 top, f32 bottom, int block) {
    if (next == x) return next;
    const MagWallLook* l = MagWallLookNow();
    f32 t = MagPartitionThick(l, mag_wall > 0);
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        if (!MagPartitionStops(&mag_wall_cache.parts[i], block)) continue;
        f32 bx, by, bw, bh;
        MagPartitionBox(&mag_wall_cache.parts[i], t, &bx, &by, &bw, &bh);
        if (by >= bottom || by + bh <= top) continue;
        if (next > x && bx >= x + width - 0.001f && bx < next + width) next = bx - width;
        if (next < x && bx + bw <= x + 0.001f && bx + bw > next) next = bx + bw;
    }
    return next;
}
static f32 MagPartitionSweepY(f32 y, f32 next, f32 height, f32 foot, f32 left, f32 right, int block) {
    if (next == y) return next;
    const MagWallLook* l = MagWallLookNow();
    f32 t = MagPartitionThick(l, mag_wall > 0);
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        if (!MagPartitionStops(&mag_wall_cache.parts[i], block)) continue;
        f32 bx, by, bw, bh;
        MagPartitionBox(&mag_wall_cache.parts[i], t, &bx, &by, &bw, &bh);
        if (bx >= right || bx + bw <= left) continue;
        if (next > y && by >= y + height - 0.001f && by < next + height) next = by - height;
        if (next < y && by + bh <= y + height - foot + 0.001f && by + bh > next + height - foot) next = by + bh - height + foot;
    }
    return next;
}
// Kapi gorseli (25.7b): ust/alt duvarda kutuya sigar, yan duvarda kapinin boyunu doldurur; tabana ve ortaya oturur.
static void MagDoorImageRect(bool vertical, f32 x, f32 y, f32 w, f32 d, int iw, int ih, f32* ox, f32* oy, f32* s) {
    *s = vertical ? d / (f32)ih : fminf(w / (f32)iw, d / (f32)ih);
    *ox = x + (w - (f32)iw * *s) * 0.5f, *oy = y + d - (f32)ih * *s;
}
// Oyunda: odanin duvarlari (kameranin gorunumunde).
static void MagDrawWalls(void) {
    if (mag_wall <= 0) return;
    f32 zoom = MagCameraZoom();
    MagWallView v = {-MagRenderCameraX() * zoom, -MagRenderCameraY() * zoom, zoom};
    MagDrawWallsAt(MagWallLookNow(), (f32)mag_world_w, (f32)mag_world_h, &v);
}
// Oyunda on duvar (nesne ve oyuncudan sonra): oyuncunun ayagi duvarin ortdugu bantta ise alcalir.
static void MagDrawWallsFront(void) {
    if (mag_wall <= 0) return;
    const MagWallLook* l = MagWallLookNow();
    f32 fh = MagFaceHeight(l, MAG_FACE_FRONT, 0), H = (f32)mag_world_h;
    if (fh <= 0) return;
    f32 foot = mag_player.y + mag_player.height;
    bool cut = mag_player.active && foot > H - l->bottom - fh - 4;
    f32 zoom = MagCameraZoom();
    MagWallView v = {-MagRenderCameraX() * zoom, -MagRenderCameraY() * zoom, zoom};
    MagDrawWallsFrontAt(l, (f32)mag_world_w, H, &v, cut);
}
// Nesne ve oyuncunun golgesi (3B hissi acikken): ayak cizgisinde yumusak elips.
static void MagDrawShadowOf(f32 center_x, f32 bottom, f32 width, int shading) {
    if (shading <= 0 || width <= 0) return;
    int shadow = MagMakeImage("#mag_shadow", 32, 12, MagFillShadow);
    if (shadow < 0) return;
    f32 zoom = MagCameraZoom(), w = width * (0.8f + 0.4f * (f32)shading / 100.0f), h = fmaxf(4, w * 0.3f);
    MagDrawImageScaled(shadow, 0, 0, 32, 12, (center_x - w * 0.5f - MagRenderCameraX()) * zoom,
                       (bottom - h * 0.55f - MagRenderCameraY()) * zoom, w * zoom / 32, h * zoom / 12);
}
static void MagDrawShadow(f32 center_x, f32 bottom, f32 width) {
    if (mag_wall > 0) MagDrawShadowOf(center_x, bottom, width, MagWallLookNow()->shading);
}
// Kendi piksel boyuyla cizilen ('native') karakterin golgesi: genisligi ayaklarindan, boyuyla birlikte; duvar golgesi kapali
// odada da yumusak elips (eski 36 piksellik sert cubuk hicbir boya uymuyordu). false: karakter native degil, eski yol.
static bool MagDrawPoseShadow(const MagAnimPose* pose, f32 center_x, f32 bottom, f32 scale) {
    if (!pose->enabled) return false;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    if (!set->native || !set->foot) return false;
    int shading = mag_wall > 0 ? MagWallLookNow()->shading : 0;
    f32 sx, sy;
    MagPoseScale(set, 30, 40, &sx, &sy);
    MagDrawShadowOf(center_x, bottom, (f32)set->foot * sx * scale * 1.35f, shading > 0 ? shading : 50);
    return true;
}
