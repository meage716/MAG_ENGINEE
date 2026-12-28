// Aseprite iceri alma (Asama 19.2). .aseprite / .ase dosyasi (RGBA, gri, indeksli; zlib) okunur, gorunur katmanlar
// birlestirilir. Etiketler kliplere donusur: ad durum adidir (idle/walk/... ya da bekle/yuru/...), yon son eki
// _down/_left/_right/_up (asagi/sol/sag/yukari); eksik sol ya da sag, karsi yonun aynasidir; yon eki olmayan etiket
// eksik yonlerin hepsine gider. Slice'lar (pivot, hand/el, foot/ayak) kare noktalarina, kare sureleri fps ve 'time'
// kayitlarina donusur. Sayfa sprites/<ad>.png (her durum sabit dort satir), tanim animations/<ad>.animag.
// Yeniden iceri alma uc yonludur: son iceri almanin urettigi metin (taban, .editor/aseprite/anim.<ad>.txt) ile
// simdiki dosya karsilastirilir; elle degistirilen alan, eklenen ve silinen kayit korunur, gerisi yeni dosyadan gelir.

#include <stdarg.h>
#include <ctype.h>
#define ASE_FRAMES 256
#define ASE_LAYERS 64
#define ASE_CELS 4096
#define ASE_TAGS 64
#define ASE_SLICES 16
#define ASE_KEYS ASE_FRAMES

// ---- zlib (inflate): saklanan, sabit ve dinamik Huffman bloklari; Adler-32 denetlenir ----
typedef struct {
    const unsigned char* in;
    size_t n, pos;
    uint32_t bits;
    int count;
    unsigned char* out;
    size_t cap, at;
} AseZ;
typedef struct {
    short count[16], symbol[320];
} AseHuff;
static int AseBits(AseZ* z, int need) {
    uint32_t v = z->bits;
    while (z->count < need) {
        if (z->pos >= z->n) return -1;
        v |= (uint32_t)z->in[z->pos++] << z->count;
        z->count += 8;
    }
    z->bits = need < 32 ? v >> need : 0;
    z->count -= need;
    return (int)(v & ((1u << need) - 1u));
}
static bool AseBuild(AseHuff* h, const short* length, int n) {
    short offs[16];
    memset(h->count, 0, sizeof(h->count));
    for (int s = 0; s < n; ++s) h->count[length[s]]++;
    if (h->count[0] == n) return true;
    int left = 1;
    for (int len = 1; len < 16; ++len) {
        left <<= 1;
        left -= h->count[len];
        if (left < 0) return false;
    }
    offs[1] = 0;
    for (int len = 1; len < 15; ++len) offs[len + 1] = (short)(offs[len] + h->count[len]);
    for (int s = 0; s < n; ++s)
        if (length[s]) h->symbol[offs[length[s]]++] = (short)s;
    return true;
}
static int AseDecode(AseZ* z, const AseHuff* h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; ++len) {
        int b = AseBits(z, 1);
        if (b < 0) return -1;
        code |= b;
        int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}
static bool AseCodes(AseZ* z, const AseHuff* lens, const AseHuff* dists) {
    static const short lbase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                    31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const short lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const short dbase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const short dext[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                   6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
    for (;;) {
        int sym = AseDecode(z, lens);
        if (sym < 0) return false;
        if (sym < 256) {
            if (z->at >= z->cap) return false;
            z->out[z->at++] = (unsigned char)sym;
            continue;
        }
        if (sym == 256) return true;
        sym -= 257;
        if (sym >= 29) return false;
        int extra = AseBits(z, lext[sym]);
        if (extra < 0) return false;
        size_t len = (size_t)(lbase[sym] + extra);
        int d = AseDecode(z, dists);
        if (d < 0 || d >= 30) return false;
        extra = AseBits(z, dext[d]);
        if (extra < 0) return false;
        size_t dist = (size_t)(dbase[d] + extra);
        if (dist > z->at || z->at + len > z->cap) return false;
        for (size_t i = 0; i < len; ++i, ++z->at) z->out[z->at] = z->out[z->at - dist];
    }
}
static bool AseStored(AseZ* z) {
    z->bits = 0;
    z->count = 0;
    if (z->pos + 4 > z->n) return false;
    unsigned len = (unsigned)z->in[z->pos] | (unsigned)z->in[z->pos + 1] << 8,
             nlen = (unsigned)z->in[z->pos + 2] | (unsigned)z->in[z->pos + 3] << 8;
    z->pos += 4;
    if (len != (~nlen & 0xFFFFu) || z->pos + len > z->n || z->at + len > z->cap) return false;
    memcpy(z->out + z->at, z->in + z->pos, len);
    z->pos += len;
    z->at += len;
    return true;
}
static bool AseFixed(AseZ* z) {
    static AseHuff lens, dists;
    static bool built;
    if (!built) {
        short l[288];
        int s = 0;
        for (; s < 144; ++s) l[s] = 8;
        for (; s < 256; ++s) l[s] = 9;
        for (; s < 280; ++s) l[s] = 7;
        for (; s < 288; ++s) l[s] = 8;
        AseBuild(&lens, l, 288);
        for (s = 0; s < 30; ++s) l[s] = 5;
        AseBuild(&dists, l, 30);
        built = true;
    }
    return AseCodes(z, &lens, &dists);
}
static bool AseDynamic(AseZ* z) {
    static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    short l[320];
    AseHuff lens, dists;
    int nlen = AseBits(z, 5), ndist = AseBits(z, 5), ncode = AseBits(z, 4);
    if (nlen < 0 || ndist < 0 || ncode < 0) return false;
    nlen += 257;
    ndist += 1;
    ncode += 4;
    if (nlen > 286 || ndist > 30) return false;
    int i = 0;
    for (; i < ncode; ++i) {
        int b = AseBits(z, 3);
        if (b < 0) return false;
        l[order[i]] = (short)b;
    }
    for (; i < 19; ++i) l[order[i]] = 0;
    if (!AseBuild(&lens, l, 19)) return false;
    for (i = 0; i < nlen + ndist;) {
        int sym = AseDecode(z, &lens);
        if (sym < 0) return false;
        if (sym < 16) {
            l[i++] = (short)sym;
            continue;
        }
        short value = 0;
        int repeat;
        if (sym == 16) {
            if (!i) return false;
            value = l[i - 1];
            repeat = AseBits(z, 2);
            if (repeat < 0) return false;
            repeat += 3;
        } else if (sym == 17) {
            repeat = AseBits(z, 3);
            if (repeat < 0) return false;
            repeat += 3;
        } else {
            repeat = AseBits(z, 7);
            if (repeat < 0) return false;
            repeat += 11;
        }
        if (i + repeat > nlen + ndist) return false;
        while (repeat--) l[i++] = value;
    }
    if (!l[256] || !AseBuild(&lens, l, nlen) || !AseBuild(&dists, l + nlen, ndist)) return false;
    return AseCodes(z, &lens, &dists);
}
// zlib akisini tam olarak 'size' bayta acar.
static bool AseInflate(const unsigned char* in, size_t n, unsigned char* out, size_t size) {
    if (n < 6 || (in[0] & 15) != 8 || (((unsigned)in[0] << 8) | in[1]) % 31 || (in[1] & 32)) return false;
    AseZ z = {in, n, 2, 0, 0, out, size, 0};
    int last;
    do {
        last = AseBits(&z, 1);
        int type = AseBits(&z, 2);
        if (last < 0 || type < 0) return false;
        bool ok = type == 0 ? AseStored(&z) : type == 1 ? AseFixed(&z) : type == 2 ? AseDynamic(&z) : false;
        if (!ok) return false;
    } while (!last);
    if (z.at != size || z.pos + 4 > n) return false;
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < size; ++i) {
        a = (a + out[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    uint32_t want = (uint32_t)in[z.pos] << 24 | (uint32_t)in[z.pos + 1] << 16 | (uint32_t)in[z.pos + 2] << 8 | in[z.pos + 3];
    return want == (b << 16 | a);
}

// ---- dosya ----
typedef struct {
    const unsigned char* p;
    size_t n, at;
    bool bad;
} AseRead;
static uint32_t AseU(AseRead* r, int bytes) {
    if (r->at + (size_t)bytes > r->n) {
        r->bad = true;
        r->at = r->n;
        return 0;
    }
    uint32_t v = 0;
    for (int i = 0; i < bytes; ++i) v |= (uint32_t)r->p[r->at + i] << (8 * i);
    r->at += (size_t)bytes;
    return v;
}
static int AseS16(AseRead* r) {
    return (int)(int16_t)AseU(r, 2);
}
static int AseS32(AseRead* r) {
    return (int)(int32_t)AseU(r, 4);
}
static void AseSkip(AseRead* r, size_t n) {
    if (r->at + n > r->n) {
        r->bad = true;
        r->at = r->n;
    } else
        r->at += n;
}
static void AseString(AseRead* r, char* out, size_t cap) {
    size_t len = AseU(r, 2);
    if (r->at + len > r->n) {
        r->bad = true;
        r->at = r->n;
        out[0] = 0;
        return;
    }
    size_t k = len < cap - 1 ? len : cap - 1;
    memcpy(out, r->p + r->at, k);
    out[k] = 0;
    r->at += len;
}
typedef struct {
    int type, level, opacity, blend;
    bool visible, background;
    char name[64];
} AseLayer;
typedef struct {
    int frame, layer, x, y, opacity, z, w, h;
    u32* pixels;
    bool own;
} AseCel;
typedef struct {
    int from, to, direction, repeat;
    char name[64];
} AseTag;
typedef struct {
    int frame, x, y, w, h, px, py;
} AseKey;
typedef struct {
    char name[64];
    bool pivot;
    int keys;
    AseKey key[ASE_KEYS];
} AseSlice;
typedef struct {
    int width, height, depth, frames, flags, transparent, layer_count, cel_count, tag_count, slice_count;
    bool has_palette;
    int duration[ASE_FRAMES];
    u32 palette[256];
    AseLayer layers[ASE_LAYERS];
    AseCel cels[ASE_CELS];
    AseTag tags[ASE_TAGS];
    AseSlice slices[ASE_SLICES];
    u32* frame_pixels;
    char warning[512];
} AseFile;
static AseFile ase;
static void AseFree(void) {
    for (int i = 0; i < ase.cel_count; ++i)
        if (ase.cels[i].own) free(ase.cels[i].pixels);
    free(ase.frame_pixels);
    memset(&ase, 0, sizeof(ase));
}
static void AseWarn(const char* text) {
    if (strstr(ase.warning, text)) return;
    if (ase.warning[0]) strncat_s(ase.warning, sizeof(ase.warning), "; ", _TRUNCATE);
    strncat_s(ase.warning, sizeof(ase.warning), text, _TRUNCATE);
}
static void AsePixels(const unsigned char* src, int count, u32* out, bool background) {
    for (int i = 0; i < count; ++i) {
        if (ase.depth == 32) {
            const unsigned char* p = src + i * 4;
            out[i] = (u32)p[3] << 24 | (u32)p[0] << 16 | (u32)p[1] << 8 | p[2];
        } else if (ase.depth == 16) {
            const unsigned char* p = src + i * 2;
            out[i] = (u32)p[1] << 24 | (u32)p[0] << 16 | (u32)p[0] << 8 | p[0];
        } else {
            int k = src[i];
            out[i] = k == ase.transparent && !background ? 0 : ase.palette[k];
        }
    }
}
static bool AseChunk(AseRead* q, int frame, int type) {
    if (type == 0x2004) {
        if (ase.layer_count == ASE_LAYERS) return EdFail("Aseprite: en fazla 64 katman.");
        AseLayer* l = &ase.layers[ase.layer_count++];
        int flags = (int)AseU(q, 2);
        l->type = (int)AseU(q, 2);
        l->level = (int)AseU(q, 2);
        AseSkip(q, 4);
        l->blend = (int)AseU(q, 2);
        int opacity = (int)AseU(q, 1);
        AseSkip(q, 3);
        AseString(q, l->name, sizeof(l->name));
        l->visible = (flags & 1) != 0;
        l->background = (flags & 8) != 0;
        l->opacity = (ase.flags & 1) ? opacity : 255;
        if (l->blend && l->visible) AseWarn("yalnız normal karışım modu desteklenir");
        if (l->type == 2) AseWarn("tilemap katmanı atlandı");
        return true;
    }
    if (type == 0x2005) {
        if (ase.cel_count == ASE_CELS) return EdFail("Aseprite: çok fazla cel.");
        AseCel* c = &ase.cels[ase.cel_count];
        memset(c, 0, sizeof(*c));
        c->frame = frame;
        c->layer = (int)AseU(q, 2);
        c->x = AseS16(q);
        c->y = AseS16(q);
        c->opacity = (int)AseU(q, 1);
        int kind = (int)AseU(q, 2);
        c->z = AseS16(q);
        AseSkip(q, 5);
        if (q->bad || c->layer >= ase.layer_count) return EdFail("Aseprite: cel geçersiz katmana bağlı.");
        if (kind == 1) {
            int link = (int)AseU(q, 2);
            for (int i = 0; i < ase.cel_count; ++i)
                if (ase.cels[i].frame == link && ase.cels[i].layer == c->layer) {
                    AseCel* from = &ase.cels[i];
                    c->x = from->x;
                    c->y = from->y;
                    c->w = from->w;
                    c->h = from->h;
                    c->opacity = from->opacity;
                    c->pixels = from->pixels;
                    c->own = false;
                    ++ase.cel_count;
                    return true;
                }
            return EdFail("Aseprite: bağlı cel bulunamadı.");
        }
        if (kind == 3) {
            AseWarn("tilemap cel atlandı");
            return true;
        }
        if (kind != 0 && kind != 2) return EdFail("Aseprite: bilinmeyen cel türü.");
        c->w = (int)AseU(q, 2);
        c->h = (int)AseU(q, 2);
        if (q->bad || c->w < 1 || c->h < 1 || c->w > 4096 || c->h > 4096) return EdFail("Aseprite: geçersiz cel ölçüsü.");
        size_t count = (size_t)c->w * c->h, raw = count * (size_t)(ase.depth / 8);
        unsigned char* buffer = malloc(raw);
        u32* pixels = malloc(count * 4);
        bool ok = buffer && pixels;
        if (ok) {
            if (kind == 0) {
                ok = q->at + raw <= q->n;
                if (ok) memcpy(buffer, q->p + q->at, raw);
            } else
                ok = AseInflate(q->p + q->at, q->n - q->at, buffer, raw);
        }
        if (ok) AsePixels(buffer, (int)count, pixels, ase.layers[c->layer].background);
        free(buffer);
        if (!ok) {
            free(pixels);
            return EdFail("Aseprite: cel verisi açılamadı (zlib).");
        }
        c->pixels = pixels;
        c->own = true;
        ++ase.cel_count;
        q->at = q->n;
        return true;
    }
    if (type == 0x2018) {
        int n = (int)AseU(q, 2);
        AseSkip(q, 8);
        for (int i = 0; i < n && !q->bad; ++i) {
            if (ase.tag_count == ASE_TAGS) return EdFail("Aseprite: en fazla 64 etiket.");
            AseTag* t = &ase.tags[ase.tag_count++];
            t->from = (int)AseU(q, 2);
            t->to = (int)AseU(q, 2);
            t->direction = (int)AseU(q, 1);
            t->repeat = (int)AseU(q, 2);
            AseSkip(q, 10);
            AseString(q, t->name, sizeof(t->name));
            if (!q->bad && (t->from > t->to || t->to >= ase.frames)) return EdFail("Aseprite: etiket kare aralığı geçersiz.");
        }
        return true;
    }
    if (type == 0x2019) {
        AseU(q, 4);
        int first = (int)AseU(q, 4), last = (int)AseU(q, 4);
        AseSkip(q, 8);
        if (q->bad || first > last || last > 255) return EdFail("Aseprite: palet geçersiz (en fazla 256 renk).");
        for (int i = first; i <= last && !q->bad; ++i) {
            int flags = (int)AseU(q, 2);
            u32 r = AseU(q, 1), g = AseU(q, 1), b = AseU(q, 1), a = AseU(q, 1);
            ase.palette[i] = a << 24 | r << 16 | g << 8 | b;
            if (flags & 1) {
                char name[64];
                AseString(q, name, sizeof(name));
            }
        }
        ase.has_palette = true;
        return true;
    }
    if (type == 0x0004 || type == 0x0011) {
        int packets = (int)AseU(q, 2), index = 0;
        for (int p = 0; p < packets && !q->bad; ++p) {
            index += (int)AseU(q, 1);
            int count = (int)AseU(q, 1);
            if (!count) count = 256;
            for (int i = 0; i < count && !q->bad; ++i, ++index) {
                u32 r = AseU(q, 1), g = AseU(q, 1), b = AseU(q, 1);
                if (type == 0x0011) {
                    r = r * 255 / 63;
                    g = g * 255 / 63;
                    b = b * 255 / 63;
                }
                if (index < 256 && !ase.has_palette) ase.palette[index] = 0xFF000000u | r << 16 | g << 8 | b;
            }
        }
        return true;
    }
    if (type == 0x2022) {
        if (ase.slice_count == ASE_SLICES) {
            AseWarn("en fazla 16 slice okunur");
            return true;
        }
        AseSlice* s = &ase.slices[ase.slice_count];
        memset(s, 0, sizeof(*s));
        int keys = (int)AseU(q, 4), flags = (int)AseU(q, 4);
        AseSkip(q, 4);
        AseString(q, s->name, sizeof(s->name));
        s->pivot = (flags & 2) != 0;
        if (keys > ASE_KEYS) return EdFail("Aseprite: slice anahtarı çok fazla.");
        for (int k = 0; k < keys && !q->bad; ++k) {
            AseKey* key = &s->key[k];
            key->frame = (int)AseU(q, 4);
            key->x = AseS32(q);
            key->y = AseS32(q);
            key->w = (int)AseU(q, 4);
            key->h = (int)AseU(q, 4);
            if (flags & 1) AseSkip(q, 16);
            if (flags & 2) {
                key->px = AseS32(q);
                key->py = AseS32(q);
            }
        }
        s->keys = keys;
        ++ase.slice_count;
        return true;
    }
    return true; // renk profili, kullanici verisi, dis dosyalar, tileset: gerekmez
}
static bool EdNameFromText(const char* text, char* out, size_t cap); // common/editor_manage.c
static bool EdAnimText(int anim, char* text, size_t cap); // editor_anim_files.c
static bool EdAnimRecord(int anim, const char* key, const char* line);
static void EdAnimCachesReset(void);
static void AseBlend(u32* dst, u32 src, int opacity) {
    u32 sa = ((src >> 24) * (u32)opacity + 127) / 255;
    if (!sa) return;
    u32 d = *dst, da = d >> 24, oa = sa + (da * (255 - sa) + 127) / 255;
    u32 out = oa << 24;
    for (int s = 0; s < 24; s += 8) {
        u32 sc = (src >> s) & 255, dc = (d >> s) & 255, c = (sc * sa * 255 + dc * da * (255 - sa) + oa * 255 / 2) / (oa * 255);
        out |= (c > 255 ? 255 : c) << s;
    }
    *dst = out;
}
// Gorunur katmanlar (gorunmeyen grubun alti gizli) alttan uste, cel z sirasiyla birlestirilir.
// Takili parca katmanlari (28.4): adi '+' ile baslayan katman ya da grup sayfaya girmez; kendi sayfasina cizilir (AseWearSheets).
static char ase_layer_only[32]; // dolu: yalniz bu parca cizilir
static char ase_wears[MAG_WEAR_MAX][32]; // dosyalarda bulunan parcalar ('+' haric ad)
static int ase_wear_count;
static int AseWearOf(const char* name) { // katman adi "+Kolye": parca sirasi (yoksa eklenir), -1 yer yok
    char clean[32] = "";
    if (!EdNameFromText(name + 1, clean, sizeof(clean))) return -1;
    for (int i = 0; i < ase_wear_count; ++i)
        if (!strcmp(ase_wears[i], clean)) return i;
    if (ase_wear_count == MAG_WEAR_MAX) return -1;
    strcpy_s(ase_wears[ase_wear_count], sizeof(ase_wears[0]), clean);
    return ase_wear_count++;
}
static bool AseCompose(void) {
    size_t area = (size_t)ase.width * ase.height;
    ase.frame_pixels = calloc(area * (size_t)ase.frames, 4);
    if (!ase.frame_pixels) return EdFail("Bellek yetmedi.");
    bool shown[ASE_LAYERS], group[17];
    int part[17]; // -1 ana cizim, >= 0 takili parca (gruptan alt katmanlara gecer), -2 adi okunamayan parca
    for (int i = 0; i < 17; ++i) group[i] = true, part[i] = -1;
    for (int i = 0; i < ase.layer_count; ++i) {
        int level = ase.layers[i].level > 15 ? 15 : ase.layers[i].level, mine = part[level];
        bool top = mine == -1 && ase.layers[i].name[0] == '+';
        if (top && (mine = AseWearOf(ase.layers[i].name)) < 0) {
            mine = -2;
            AseWarn("'+' ile başlayan katmanın adı harfle başlamalı (en çok 16 parça)");
        }
        shown[i] = (ase.layers[i].visible || top) && group[level]; // parca katmani Aseprite'ta kapali olsa da alinir
        if (ase.layers[i].type == 1) group[level + 1] = shown[i], part[level + 1] = mine;
        shown[i] = shown[i] && (ase_layer_only[0] ? mine >= 0 && !strcmp(ase_wears[mine], ase_layer_only) : mine == -1);
    }
    static int order[ASE_CELS];
    for (int f = 0; f < ase.frames; ++f) {
        int n = 0;
        for (int i = 0; i < ase.cel_count; ++i)
            if (ase.cels[i].frame == f) order[n++] = i;
        for (int i = 1; i < n; ++i) {
            int k = order[i], j = i;
            const AseCel* c = &ase.cels[k];
            while (j > 0) {
                const AseCel* p = &ase.cels[order[j - 1]];
                int a = p->layer + p->z, b = c->layer + c->z;
                if (a < b || (a == b && p->z <= c->z)) break;
                order[j] = order[j - 1];
                --j;
            }
            order[j] = k;
        }
        u32* canvas = ase.frame_pixels + area * (size_t)f;
        for (int i = 0; i < n; ++i) {
            const AseCel* c = &ase.cels[order[i]];
            const AseLayer* l = &ase.layers[c->layer];
            if (!shown[c->layer] || l->type != 0 || !c->pixels) continue;
            int opacity = c->opacity * l->opacity / 255;
            for (int y = 0; y < c->h; ++y) {
                int ty = c->y + y;
                if (ty < 0 || ty >= ase.height) continue;
                for (int x = 0; x < c->w; ++x) {
                    int tx = c->x + x;
                    if (tx < 0 || tx >= ase.width) continue;
                    AseBlend(&canvas[(size_t)ty * ase.width + tx], c->pixels[y * c->w + x], opacity);
                }
            }
        }
    }
    return true;
}
static bool AseParse(const unsigned char* data, size_t size) {
    AseFree();
    AseRead r = {data, size, 0, false};
    AseU(&r, 4);
    if (AseU(&r, 2) != 0xA5E0) return EdFail("Aseprite dosyası değil.");
    ase.frames = (int)AseU(&r, 2);
    ase.width = (int)AseU(&r, 2);
    ase.height = (int)AseU(&r, 2);
    ase.depth = (int)AseU(&r, 2);
    ase.flags = (int)AseU(&r, 4);
    AseSkip(&r, 10);
    ase.transparent = (int)AseU(&r, 1);
    AseSkip(&r, 128 - r.at);
    if (r.bad || ase.frames < 1 || ase.frames > ASE_FRAMES || ase.width < 1 || ase.height < 1 || ase.width > 1024 ||
        ase.height > 1024 || (ase.depth != 32 && ase.depth != 16 && ase.depth != 8))
        return EdFail("Desteklenmeyen Aseprite dosyası: 1-256 kare, en fazla 1024x1024, 8/16/32 bit renk.");
    for (int f = 0; f < ase.frames; ++f) {
        size_t start = r.at;
        uint32_t bytes = AseU(&r, 4);
        if (AseU(&r, 2) != 0xF1FA || bytes < 16 || start + bytes > size) return EdFail("Aseprite: bozuk kare.");
        uint32_t old = AseU(&r, 2);
        ase.duration[f] = (int)AseU(&r, 2);
        AseSkip(&r, 2);
        uint32_t count = AseU(&r, 4);
        if (!count) count = old;
        for (uint32_t c = 0; c < count; ++c) {
            size_t at = r.at;
            uint32_t csize = AseU(&r, 4);
            int type = (int)AseU(&r, 2);
            if (r.bad || csize < 6 || at + csize > start + bytes) return EdFail("Aseprite: bozuk parça.");
            AseRead q = {data, at + csize, r.at, false};
            if (!AseChunk(&q, f, type)) return false;
            if (q.bad) return EdFail("Aseprite: bozuk parça.");
            r.at = at + csize;
        }
        r.at = start + bytes;
    }
    return AseCompose();
}
static bool AseLoad(const wchar_t* source) {
    HANDLE h = CreateFileW(source, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return EdFail("Aseprite dosyası açılamadı.");
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart >= 128 && size.QuadPart <= 32 * 1024 * 1024;
    unsigned char* data = ok ? malloc((size_t)size.QuadPart) : NULL;
    DWORD read = 0;
    ok = data && ReadFile(h, data, (DWORD)size.QuadPart, &read, NULL) && read == (DWORD)size.QuadPart;
    CloseHandle(h);
    if (!ok) {
        free(data);
        return EdFail("Aseprite dosyası okunamadı (en fazla 32 MiB).");
    }
    ok = AseParse(data, (size_t)size.QuadPart);
    free(data);
    return ok;
}

// ---- etiketler -> klipler, sayfa ve .animag metni ----
typedef struct {
    bool defined, loop;
    int count, fps, ms[64], frames[8][64];
    bool flip[8];
} AseClip;
// Durumlar ve adli ozel klipler (27.8a): bilinen durum adi olmayan etiket (otur, seans ...) ozel klip olur; sayfada
// durumlarin arkasinda. Capraz yon son ekleri (asagisol, downleft ...) varsa sayfa 'directions 8' olur (27.8b).
enum { ASE_SLOTS = MAG_ANIM_COUNT + MAG_ANIM_CUSTOM };
static AseClip ase_clips[ASE_SLOTS];
static char ase_custom_names[MAG_ANIM_CUSTOM][24];
static int ase_custom_count;
static bool ase_eight; // capraz yon etiketi var: klip basina sekiz satir
static bool ase_idle_auto; // dosyada bekleme etiketi yok: ilk klibin ilk karesinden uretildi (cok dosyada atlanir)
static const char* AseSlotName(int s) {
    return s < MAG_ANIM_COUNT ? mag_anim_names[s] : ase_custom_names[s - MAG_ANIM_COUNT];
}
static u32* ase_sheet;
static int ase_sheet_w, ase_sheet_h;
static int AseTagState(const char* name, int* direction) {
    static const char* states[MAG_ANIM_COUNT][2] = {
        {"idle", "bekle"}, {"walk", "yuru"},   {"run", "kos"},   {"attack", "saldiri"}, {"hurt", "hasar"},
        {"death", "olum"}, {"dodge", "kacin"}, {"pickup", "al"}, {"open", "ac"},        {"talk", "konus"},
        {"fall", "dus"},   {"climb", "tirman"}};
    static const char* dirs[4][2] = {{"down", "asagi"}, {"left", "sol"}, {"right", "sag"}, {"up", "yukari"}};
    char low[64];
    size_t n = 0;
    for (; name[n] && n < 63; ++n) low[n] = (char)tolower((unsigned char)name[n]);
    low[n] = 0;
    *direction = -1;
    char* cut = NULL;
    for (char* c = low; *c; ++c)
        if (*c == '_' || *c == '-' || *c == ' ' || *c == '.') cut = c;
    if (cut)
        for (int d = 0; d < 4; ++d)
            if (!strcmp(cut + 1, dirs[d][0]) || !strcmp(cut + 1, dirs[d][1])) {
                *direction = d;
                *cut = 0;
                break;
            }
    for (int s = 0; s < MAG_ANIM_COUNT; ++s)
        if (!strcmp(low, states[s][0]) || !strcmp(low, states[s][1])) return s;
    return -1;
}
// Etiket yonune gore kare sirasi: ileri, geri, git-gel, ters git-gel (en fazla 64).
static int AseTagFrames(const AseTag* t, int* out) {
    int a = t->from, b = t->to, n = 0;
    if (t->direction == 1 || t->direction == 3) {
        int k = a;
        a = b;
        b = k;
    }
    int step = a <= b ? 1 : -1;
    for (int f = a;; f += step) {
        if (n < 64) out[n++] = f;
        if (f == b) break;
    }
    if (t->direction >= 2 && a != b)
        for (int f = b - step; f != a; f -= step)
            if (n < 64) out[n++] = f;
    return n;
}
// Etiketin ozel klip adi: kucuk harf, yon son eki ayrilir; capraz yon -2.
static int AseTagCustom(const char* name, int* direction) {
    static const char* dirs[4][2] = {{"down", "asagi"}, {"left", "sol"}, {"right", "sag"}, {"up", "yukari"}};
    static const char* diagonal[] = {"asagisol", "asagisag", "yukarisol", "yukarisag", "downleft", "downright", "upleft", "upright"};
    char low[64];
    size_t n = 0;
    for (; name[n] && n < 63; ++n) low[n] = (char)tolower((unsigned char)name[n]);
    low[n] = 0;
    *direction = -1;
    char* cut = NULL;
    for (char* c = low; *c; ++c)
        if (*c == '_' || *c == '-' || *c == ' ' || *c == '.') cut = c;
    if (cut) {
        for (int k = 0; k < 8; ++k)
            if (!strcmp(cut + 1, diagonal[k])) {
                *direction = 4 + (k & 3); // sol-asagi, sag-asagi, sol-yukari, sag-yukari
                *cut = 0;
                int d4, s = AseTagState(low, &d4);
                if (s >= 0) return s;
                cut = NULL;
                break;
            }
    }
    if (cut) {
        for (int d = 0; d < 4; ++d)
            if (!strcmp(cut + 1, dirs[d][0]) || !strcmp(cut + 1, dirs[d][1])) {
                *direction = d;
                *cut = 0;
                break;
            }
    }
    if (!low[0] || strlen(low) >= 24) return -1;
    for (int k = 0; k < ase_custom_count; ++k)
        if (!strcmp(ase_custom_names[k], low)) return MAG_ANIM_COUNT + k;
    if (ase_custom_count == MAG_ANIM_CUSTOM) return -1;
    strcpy_s(ase_custom_names[ase_custom_count], 24, low);
    return MAG_ANIM_COUNT + ase_custom_count++;
}
static bool AseClips(void) {
    memset(ase_clips, 0, sizeof(ase_clips));
    ase_custom_count = 0;
    ase_idle_auto = false;
    int base[ASE_SLOTS], dirs[ASE_SLOTS][8];
    bool any = false;
    ase_eight = false;
    for (int s = 0; s < ASE_SLOTS; ++s) {
        base[s] = -1;
        for (int d = 0; d < 8; ++d) dirs[s][d] = -1;
    }
    for (int i = 0; i < ase.tag_count; ++i) {
        int d, s = AseTagState(ase.tags[i].name, &d);
        if (s < 0) s = AseTagCustom(ase.tags[i].name, &d); // 27.8a: ozel klip
        if (s < 0) {
            char w[96];
            snprintf(w, sizeof(w), "etiket alınmadı '%.40s' (ad 23 harf, en çok 48 özel klip)", ase.tags[i].name);
            AseWarn(w);
            continue;
        }
        if (d < 0)
            base[s] = i;
        else
            dirs[s][d] = i;
        if (d >= 4) ase_eight = true;
        any = true;
    }
    static AseTag whole;
    if (!any) {
        whole = (AseTag){0, ase.frames - 1, 0, 0, "idle"};
    }
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s) {
        bool has = base[s] >= 0;
        for (int d = 0; d < 8; ++d) has = has || dirs[s][d] >= 0;
        if (!has && !(s == MAG_ANIM_IDLE && !any)) continue;
        AseClip* c = &ase_clips[s];
        int lengths[8], primary = -1, ways = ase_eight ? 8 : 4;
        for (int d = 0; d < ways; ++d) {
            int src = dirs[s][d];
            bool flip = false;
            if (src < 0 && d >= 4 && dirs[s][d ^ 1] >= 0) { // eksik capraz: karsi capraz aynalanir
                src = dirs[s][d ^ 1];
                flip = true;
            }
            if (src < 0 && d >= 4) { // capraz yok: yan gorunus
                int side = d == 4 || d == 6 ? 1 : 2;
                src = dirs[s][side];
                if (src < 0 && dirs[s][3 - side] >= 0) {
                    src = dirs[s][3 - side];
                    flip = true;
                }
            }
            if (src < 0) src = base[s];
            if (src < 0 && d == 1 && dirs[s][2] >= 0) {
                src = dirs[s][2];
                flip = true;
            }
            if (src < 0 && d == 2 && dirs[s][1] >= 0) {
                src = dirs[s][1];
                flip = true;
            }
            for (int k = 0; src < 0 && k < 4; ++k) src = dirs[s][k];
            const AseTag* t = src >= 0 ? &ase.tags[src] : &whole;
            if (primary < 0) primary = src;
            lengths[d] = AseTagFrames(t, c->frames[d]);
            c->flip[d] = flip;
            if (lengths[d] > c->count) c->count = lengths[d];
        }
        for (int d = 0; d < ways; ++d) {
            if (lengths[d] != c->count) {
                char w[96];
                snprintf(w, sizeof(w), "%s: yönlerin kare sayısı farklı, kısa yön son kareyle uzatıldı", AseSlotName(s));
                AseWarn(w);
            }
            for (int i = lengths[d]; i < c->count; ++i) c->frames[d][i] = c->frames[d][lengths[d] - 1];
        }
        int best = 0, best_count = 0;
        for (int i = 0; i < c->count; ++i) {
            int ms = ase.duration[c->frames[0][i]];
            c->ms[i] = ms < 1 ? 100 : ms > 10000 ? 10000 : ms;
        }
        for (int i = 0; i < c->count; ++i) {
            int same = 0;
            for (int k = 0; k < c->count; ++k) same += c->ms[k] == c->ms[i];
            if (same > best_count) {
                best_count = same;
                best = c->ms[i];
            }
        }
        c->fps = (int)(1000.0 / best + 0.5);
        if (c->fps < 1) c->fps = 1;
        if (c->fps > 60) c->fps = 60;
        c->loop = s <= MAG_ANIM_RUN || s >= MAG_ANIM_COUNT; // ozel klip: etiketin tekrari 1 degilse doner
        if (primary >= 0 && ase.tags[primary].repeat == 1) c->loop = false;
        c->defined = true;
    }
    if (!ase_clips[MAG_ANIM_IDLE].defined) {
        int first = -1;
        for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count && first < 0; ++s) // durumlar, yoksa ozel klipler
            if (ase_clips[s].defined) first = s;
        if (first < 0) return EdFail("Aseprite: klip oluşturulamadı.");
        AseClip* idle = &ase_clips[MAG_ANIM_IDLE];
        *idle = ase_clips[first];
        idle->count = 1;
        idle->fps = 4;
        idle->loop = true;
        idle->ms[0] = 250;
        ase_idle_auto = true;
        AseWarn("bekleme (idle) etiketi yok: ilk klibin ilk karesi kullanildi");
    }
    return true;
}
// Her durum sabit dort satirda (durum*4): etiket eklense de diger kliplerin yeri degismez.
static bool AseSheet(void) {
    int columns = 1;
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s)
        if (ase_clips[s].defined && ase_clips[s].count > columns) columns = ase_clips[s].count;
    // Ek durumlar (al/ac/konus) yoksa sayfa ilk 7 durumun 28 satiridir (eski dosyalar ayni kalir).
    int slots = MAG_ANIM_CORE;
    for (int s = MAG_ANIM_CORE; s < MAG_ANIM_COUNT; ++s)
        if (ase_clips[s].defined) slots = MAG_ANIM_COUNT;
    if (ase_custom_count) slots = MAG_ANIM_COUNT + ase_custom_count; // ozel klipler durumlarin arkasinda
    int rows = ase_eight ? 8 : 4;
    ase_sheet_w = columns * ase.width;
    ase_sheet_h = slots * rows * ase.height;
    if (ase_sheet_w > 8192 || ase_sheet_h > 8192) return EdFail("Aseprite: sayfa 8192 pikseli aşar (kare büyük ya da çok kare).");
    free(ase_sheet);
    ase_sheet = calloc((size_t)ase_sheet_w * ase_sheet_h, 4);
    if (!ase_sheet) return EdFail("Bellek yetmedi.");
    size_t area = (size_t)ase.width * ase.height;
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s)
        if (ase_clips[s].defined)
            for (int d = 0; d < rows; ++d)
                for (int i = 0; i < ase_clips[s].count; ++i) {
                    const u32* src = ase.frame_pixels + area * (size_t)ase_clips[s].frames[d][i];
                    int ox = i * ase.width, oy = (s * rows + d) * ase.height;
                    for (int y = 0; y < ase.height; ++y)
                        for (int x = 0; x < ase.width; ++x)
                            ase_sheet[(size_t)(oy + y) * ase_sheet_w + ox + x] =
                                src[y * ase.width + (ase_clips[s].flip[d] ? ase.width - 1 - x : x)];
                }
    return true;
}
static bool AseAppend(char* out, size_t cap, size_t* at, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int n = vsnprintf(out + *at, cap - *at, format, args);
    va_end(args);
    if (n < 0 || *at + (size_t)n >= cap) return false;
    *at += (size_t)n;
    return true;
}
static int AsePointKind(const char* name) {
    char low[64];
    size_t n = 0;
    for (; name[n] && n < 63; ++n) low[n] = (char)tolower((unsigned char)name[n]);
    low[n] = 0;
    if (!strcmp(low, "pivot") || !strcmp(low, "origin")) return MAG_POINT_PIVOT;
    if (!strcmp(low, "hand") || !strcmp(low, "el")) return MAG_POINT_HAND;
    if (!strcmp(low, "foot") || !strcmp(low, "ayak")) return MAG_POINT_FOOT;
    return -1;
}
// Slice'in o karedeki noktasi: anahtar, kendi karesinden sonraki anahtara kadar gecerlidir. Pivotlu slice'ta pivot, yoksa orta.
static bool AseSlicePoint(const AseSlice* s, int frame, int* x, int* y) {
    const AseKey* key = NULL;
    for (int k = 0; k < s->keys; ++k)
        if (s->key[k].frame <= frame && (!key || s->key[k].frame >= key->frame)) key = &s->key[k];
    if (!key || (!key->w && !key->h && !s->pivot)) return false;
    *x = key->x + (s->pivot ? key->px : key->w / 2);
    *y = key->y + (s->pivot ? key->py : key->h / 2);
    return true;
}
static bool AseText(const char* source_name, const char* sheet, char* out, size_t cap) {
    size_t at = 0;
    if (!AseAppend(
            out, cap, &at,
            "MAG_ANIM 1\n# Aseprite'tan üretildi (%s). Yeniden içeri almada elle yapılan değişiklikler korunur.\nsheet %s %d %d\nnative\n",
            source_name, sheet, ase.width, ase.height))
        return false;
    if (ase_eight && !AseAppend(out, cap, &at, "directions 8\n")) return false;
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s) {
        const AseClip* c = &ase_clips[s];
        if (c->defined && !AseAppend(out, cap, &at, "clip %s %d 0 %d %d %s\n", AseSlotName(s), s * (ase_eight ? 8 : 4), c->count, c->fps,
                                     c->loop ? "loop" : "once"))
            return false;
    }
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        const AseClip* c = &ase_clips[s];
        if (!c->defined) continue;
        int same = (int)(1000.0f / (f32)c->fps + 0.5f);
        for (int i = 0; i < c->count; ++i)
            if (c->ms[i] != same && !AseAppend(out, cap, &at, "time %s %d %d\n", mag_anim_names[s], i, c->ms[i])) return false;
    }
    bool used[MAG_POINT_COUNT] = {0};
    for (int k = 0; k < ase.slice_count; ++k) {
        const AseSlice* sl = &ase.slices[k];
        int kind = AsePointKind(sl->name);
        if (kind < 0 || used[kind]) {
            char w[96];
            snprintf(w, sizeof(w),
                     kind < 0 ? "slice '%.40s' nokta değil (pivot/hand/foot)" : "slice '%.40s' iki kez; ilki kullanildi",
                     sl->name);
            AseWarn(w);
            continue;
        }
        used[kind] = true;
        for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
            const AseClip* c = &ase_clips[s];
            if (!c->defined) continue;
            for (int d = 0; d < 4; ++d) {
                int fx = 0, fy = 0;
                bool first = false;
                for (int i = 0; i < c->count; ++i) {
                    int x, y;
                    if (!AseSlicePoint(sl, c->frames[d][i], &x, &y)) continue;
                    if (c->flip[d]) x = ase.width - x;
                    x = x < 0 ? 0 : x > ase.width ? ase.width : x;
                    y = y < 0 ? 0 : y > ase.height ? ase.height : y;
                    if (i > 0 && first && x == fx && y == fy) continue;
                    if (i == 0) {
                        first = true;
                        fx = x;
                        fy = y;
                    }
                    if (!AseAppend(out, cap, &at, "point %s %s %s %d %d %d\n", mag_point_names[kind], mag_anim_names[s],
                                   mag_direction_names[d], i, x, y))
                        return false;
                }
            }
        }
    }
    return true;
}

// ---- uc yonlu birlestirme ----
#define ASE_LINES 2048
typedef struct {
    const char* line;
    int len;
    char key[96];
} AseRec;
#define ASE_WORDS 20 // animag satirinin en cok kelimesi (yone gore menzilli combo 17)
static int AseTokens(const char* line, int len, char words[ASE_WORDS][48]) {
    char row[512];
    int n = len < 511 ? len : 511;
    memcpy(row, line, (size_t)n);
    row[n] = 0;
    char* hash = strchr(row, '#');
    if (hash) *hash = 0;
    int count = 0;
    char* context = NULL;
    for (char* w = strtok_s(row, " \t\r", &context); w && count < ASE_WORDS; w = strtok_s(NULL, " \t\r", &context))
        strncpy_s(words[count++], 48, w, _TRUNCATE);
    return count;
}
static int AseKeyWords(const char* type) {
    if (!strcmp(type, "clip")) return 2;
    if (!strcmp(type, "time") || !strcmp(type, "grip")) return 3;
    if (!strcmp(type, "point")) return 5;
    if (!strcmp(type, "event") || !strcmp(type, "fx")) return 4;
    if (!strcmp(type, "combo")) return 2;
    if (!strcmp(type, "sheet") || !strcmp(type, "attack_frames") || !strcmp(type, "MAG_ANIM") || !strcmp(type, "fx_sheet") ||
        !strcmp(type, "dash"))
        return 1;
    return 0;
}
static int AseRecords(const char* text, AseRec* out) {
    int n = 0;
    for (const char* p = text; *p && n < ASE_LINES;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        AseRec* r = &out[n++];
        r->line = p;
        r->len = (int)(end - p);
        r->key[0] = 0;
        char words[ASE_WORDS][48];
        int count = AseTokens(p, r->len, words), keys = count ? AseKeyWords(words[0]) : 0;
        if (keys && count >= keys) {
            size_t at = 0;
            for (int i = 0; i < keys; ++i) {
                int k = snprintf(r->key + at, sizeof(r->key) - at, "%s%s", i ? " " : "", words[i]);
                if (k < 0) break;
                at += (size_t)k;
            }
        }
        p = *end ? end + 1 : end;
    }
    return n;
}
static const AseRec* AseFind(const AseRec* recs, int n, const char* key) {
    for (int i = 0; i < n; ++i)
        if (recs[i].key[0] && !strcmp(recs[i].key, key)) return &recs[i];
    return NULL;
}
static bool AseSame(const AseRec* a, const AseRec* b) {
    char x[ASE_WORDS][48], y[ASE_WORDS][48];
    int n = AseTokens(a->line, a->len, x), m = AseTokens(b->line, b->len, y);
    if (n != m) return false;
    for (int i = 0; i < n; ++i)
        if (strcmp(x[i], y[i])) return false;
    return true;
}
static bool AseMerge(const char* base, const char* current, const char* next, char* out, size_t cap) {
    static AseRec b[ASE_LINES], c[ASE_LINES], n[ASE_LINES];
    int nb = AseRecords(base, b), nc = AseRecords(current, c), nn = AseRecords(next, n);
    size_t at = 0;
    for (int i = 0; i < nc; ++i) {
        const AseRec* cur = &c[i];
        if (!cur->key[0]) {
            if (!AseAppend(out, cap, &at, "%.*s\n", cur->len, cur->line)) return false;
            continue;
        }
        const AseRec* old = AseFind(b, nb, cur->key);
        const AseRec* fresh = AseFind(n, nn, cur->key);
        if (old && !fresh) {
            if (!AseSame(cur, old) && !AseAppend(out, cap, &at, "%.*s\n", cur->len, cur->line)) return false;
            continue;
        } // kaynaktan kalkti; elle degistiyse kalir
        if (!old || !fresh) {
            if (!AseAppend(out, cap, &at, "%.*s\n", cur->len, cur->line)) return false;
            continue;
        } // elle eklenen kayit
        char cw[ASE_WORDS][48], bw[ASE_WORDS][48], nw[ASE_WORDS][48];
        int kc = AseTokens(cur->line, cur->len, cw), kb = AseTokens(old->line, old->len, bw),
            kn = AseTokens(fresh->line, fresh->len, nw);
        if (kc != kb || kb != kn) {
            const AseRec* pick = AseSame(cur, old) ? fresh : cur;
            if (!AseAppend(out, cap, &at, "%.*s\n", pick->len, pick->line)) return false;
            continue;
        }
        bool changed = false;
        for (int k = 0; k < kc; ++k)
            if (!strcmp(cw[k], bw[k]) && strcmp(cw[k], nw[k])) {
                strcpy_s(cw[k], 48, nw[k]);
                changed = true;
            } // elle degismeyen alan yeni degeri alir
        if (!changed) {
            if (!AseAppend(out, cap, &at, "%.*s\n", cur->len, cur->line)) return false;
            continue;
        }
        for (int k = 0; k < kc; ++k)
            if (!AseAppend(out, cap, &at, "%s%s", k ? " " : "", cw[k])) return false;
        if (!AseAppend(out, cap, &at, "\n")) return false;
    }
    for (int i = 0; i < nn; ++i)
        if (n[i].key[0] && !AseFind(c, nc, n[i].key) && !AseFind(b, nb, n[i].key) &&
            !AseAppend(out, cap, &at, "%.*s\n", n[i].len, n[i].line))
            return false; // yeni kayit; elle silinen geri gelmez
    return true;
}
// Birlesmeden sonra klibin ya da karenin disinda kalan kayitlar atilir.
typedef struct {
    int count[MAG_ANIM_COUNT], width, height, prepare, active;
    char custom[MAG_ANIM_CUSTOM][24]; // ozel kliplerin adlari ve kare sayilari
    int custom_count[MAG_ANIM_CUSTOM], customs;
} AseLimits;
static int AseClipIndex(const char* name) {
    for (int s = 0; s < MAG_ANIM_COUNT; ++s)
        if (!strcmp(name, mag_anim_names[s])) return s;
    return -1;
}
// Klibin kare sayisi (durum ya da ozel klip); bilinmeyen ad -1.
static int AseLimitCount(const AseLimits* l, const char* name) {
    int s = AseClipIndex(name);
    if (s >= 0) return l->count[s];
    for (int k = 0; k < l->customs; ++k)
        if (!strcmp(l->custom[k], name)) return l->custom_count[k];
    return -1;
}
static bool AseDropInvalid(char** w, int n, const void* context) {
    const AseLimits* l = context;
    if ((!strcmp(w[0], "time") || !strcmp(w[0], "event")) && n >= 3) {
        int count = AseLimitCount(l, w[1]);
        return count < 0 || atoi(w[2]) >= count;
    }
    if (!strcmp(w[0], "point") && n >= 7) {
        int count = AseLimitCount(l, w[2]);
        return count < 0 || atoi(w[4]) >= count || atoi(w[5]) > l->width || atoi(w[6]) > l->height;
    }
    if (!strcmp(w[0], "grip") && n >= 5)
        return atoi(w[2]) >= l->count[MAG_ANIM_ATTACK] || atoi(w[3]) >= l->width || atoi(w[4]) >= l->height;
    if (!strcmp(w[0], "attack_frames") && n >= 3) return atoi(w[1]) + atoi(w[2]) >= l->count[MAG_ANIM_ATTACK];
    if (!strcmp(w[0], "cue") && n >= 3) { // kareye bagli ses/efekt (Eksikler 5)
        int count = AseLimitCount(l, w[1]);
        return count < 0 || atoi(w[2]) >= count;
    }
    if (!strcmp(w[0], "stretch") && n >= 3) { // uzayan silah
        int count = AseLimitCount(l, w[1]);
        for (int i = 3; i + 1 < n; i += 2)
            if ((!strcmp(w[i], "from") || !strcmp(w[i], "to")) && atoi(w[i + 1]) >= count) return true;
        return count < 0;
    }
    if (!strcmp(w[0], "fx") && n >= 4) { // efekt: klip ve kare
        int count = AseLimitCount(l, w[1]);
        return count < 0 || atoi(w[3]) >= count;
    }
    if ((!strcmp(w[0], "combo") || (!strcmp(w[0], "dash") && strcmp(w[1], "none"))) && n >= 2) {
        int count = AseLimitCount(l, w[1]); // dizi/atilma: klip kalktiysa kayit da kalkar; vurus karesi klipte
        if (count < 0) return true;
        for (int i = 2; i < n; ++i)
            if (!strncmp(w[i], "hit=", 4) && atoi(w[i] + 4) >= count) return true;
    }
    return false;
}
static bool AsePrune(const char* text, char* out) {
    AseLimits l = {0};
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char w[ASE_WORDS][48];
        int n = AseTokens(p, (int)(end - p), w);
        if (n >= 5 && !strcmp(w[0], "clip")) {
            int s = AseClipIndex(w[1]);
            if (s >= 0) l.count[s] = atoi(w[4]);
            else if (l.customs < MAG_ANIM_CUSTOM && strlen(w[1]) < 24) {
                strcpy_s(l.custom[l.customs], 24, w[1]);
                l.custom_count[l.customs++] = atoi(w[4]);
            }
        }
        if (n >= 4 && !strcmp(w[0], "sheet")) {
            l.width = atoi(w[2]);
            l.height = atoi(w[3]);
        }
        p = *end ? end + 1 : end;
    }
    return ExFilter(text, AseDropInvalid, &l, out);
}
// vurus efektleri ve dizi (editor_ase_fx.c; <kaynak>_baglari.json).
typedef struct {
    char clip[24];
    int dir, frame, w, h, ox, oy, sx, sy;
    bool behind;
    u32* px;
} AseFx;
typedef struct {
    char clip[24];
    int hit;
} AseHit;
enum { ASE_FX_LIMIT = MAG_ANIM_FX, ASE_HITS = 16 };
static AseFx ase_fx[ASE_FX_LIMIT];
static int ase_fx_count, ase_fx_w, ase_fx_h, ase_hit_count;
static AseHit ase_hits[ASE_HITS];
static u32* ase_fx_sheet;
static bool AseFxBindings(const wchar_t* source);
static bool AseFxSheet(void);
static bool AseFxText(const char* sheet, char* out, size_t cap, size_t* at);
static bool AseHasBindings(const wchar_t* source);
static bool AseValidate(const char* text) {
    static char copy[EX_BYTES];
    char sheet[256];
    static MagAnimSet set;
    if (strlen(text) >= sizeof(copy) || strlen(text) >= MAG_ANIM_TEXT_BYTES) return EdFail("Animasyon metni 128 KiB'i aşıyor.");
    strcpy_s(copy, sizeof(copy), text);
    if (!MagParseAnim(copy, &set, sheet)) return EdFail(MagAnimationError());
    MagImage image = {ase_sheet_w, ase_sheet_h, ase_sheet};
    if (!MagCheckAnimImage(&set, &image)) return EdFail(MagAnimationError());
    for (int i = 0; i < set.fx_count && ase_fx_sheet; ++i) { // uretilen efekt sayfasinin icinde
        const MagAnimFx* f = &set.fx[i];
        if (f->sx + f->w > ase_fx_w || f->sy + f->h > ase_fx_h) return EdFail("Efekt karesi efekt sayfasının dışında.");
    }
    return true;
}

// ---- PNG ve taban dosyasi ----
static bool AseSavePng(const wchar_t* path, const u32* pixels, int width, int height) {
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IWICImagingFactory* f = NULL;
    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&f)))
        return false;
    IWICStream* stream = NULL;
    IWICBitmapEncoder* encoder = NULL;
    IWICBitmapFrameEncode* frame = NULL;
    bool ok = false;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    if (SUCCEEDED(IWICImagingFactory_CreateStream(f, &stream)) &&
        SUCCEEDED(IWICStream_InitializeFromFilename(stream, path, GENERIC_WRITE)) &&
        SUCCEEDED(IWICImagingFactory_CreateEncoder(f, &GUID_ContainerFormatPng, NULL, &encoder)) &&
        SUCCEEDED(IWICBitmapEncoder_Initialize(encoder, (IStream*)stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(encoder, &frame, NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame, NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetSize(frame, (UINT)width, (UINT)height)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(frame, &format)) && IsEqualGUID(&format, &GUID_WICPixelFormat32bppBGRA) &&
        SUCCEEDED(IWICBitmapFrameEncode_WritePixels(frame, (UINT)height, (UINT)width * 4, (UINT)width * 4 * (UINT)height,
                                                    (BYTE*)pixels)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(encoder)))
        ok = true;
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (encoder) IWICBitmapEncoder_Release(encoder);
    if (stream) IWICStream_Release(stream);
    IWICImagingFactory_Release(f);
    return ok;
}
static bool AseBasePath(const char* anim_id, wchar_t* path, bool create) {
    char relative[160];
    snprintf(relative, sizeof(relative), ".editor/aseprite/%s.txt", anim_id);
    if (create) {
        wchar_t folder[1024];
        if (MagEditorAssetPath(".editor", folder, 1024)) CreateDirectoryW(folder, NULL);
        if (MagEditorAssetPath(".editor/aseprite", folder, 1024)) CreateDirectoryW(folder, NULL);
    }
    return MagEditorAssetPath(relative, path, 1024);
}
static bool AseWriteBase(const char* anim_id, const wchar_t* source, const char* text) {
    wchar_t path[1024];
    static char utf8[12300];
    static char body[EX_BYTES + 12400];
    if (!AseBasePath(anim_id, path, true) || !WideCharToMultiByte(CP_UTF8, 0, source, -1, utf8, sizeof(utf8), NULL, NULL))
        return false;
    snprintf(body, sizeof(body), "MAG_ASEPRITE_BASE 1\nsource %s\n---\n%s", utf8, text);
    return EdWriteText(path, body);
}
static bool AseReadBase(const char* anim_id, wchar_t* source, char* base, size_t cap) {
    wchar_t path[1024];
    static char body[EX_BYTES + 12400];
    if (!AseBasePath(anim_id, path, false) || !EdRead(path, body, sizeof(body))) return false;
    if (strncmp(body, "MAG_ASEPRITE_BASE 1\nsource ", 27)) return false;
    char* line = body + 27;
    char* end = strchr(line, '\n');
    if (!end || strncmp(end, "\n---\n", 5)) return false;
    *end = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, line, -1, source, 4096)) return false; // '|' ile birden cok dosya
    strcpy_s(base, cap, end + 5);
    return true;
}
static bool AseHasBase(int asset) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_ANIMATION) return false;
    wchar_t path[1024];
    return AseBasePath(ed.project.entries[asset].id, path, false) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
static void AseSourceName(const wchar_t* source, char* out, size_t cap) {
    const wchar_t* name = wcsrchr(source, L'\\');
    const wchar_t* slash = wcsrchr(source, L'/');
    if (slash && (!name || slash > name)) name = slash;
    name = name ? name + 1 : source;
    if (!WideCharToMultiByte(CP_UTF8, 0, name, -1, out, (int)cap, NULL, NULL)) strcpy_s(out, cap, "aseprite");
    for (char* c = out; *c; ++c)
        if (*c == '\n' || *c == '#') *c = '_';
}
// Denetim (27.8c): bırakılan kare animasyonunun sık hataları; içeri alma raporuna eklenir, tam liste ase_check'te.
// - yarı saydam piksel (piksel sanatında ikili alfa; ayar 'art painted' ise bakılmaz),
// - taban kayması: bekleme/yürüme/koşmada bir yönün karelerinde en alttaki dolu satır 1 pikselden çok oynuyor,
// - kopuk parça: karede ana gövdeden ayrı 3+ piksellik parça (8 komşuluk; özel kliplerde efekt olabilir, bakılmaz),
// - palet dışı renk: ayar 'anim_palette @image.x' verilmişse o görseldeki renkler dışında renk.
static bool EdSettingValue(const char* key, char* out, size_t cap); // ui/editor_fonts.c
static char ase_check[4096];
static int ase_check_count;
static void AseCheckNote(const char* text) {
    ++ase_check_count;
    size_t n = strlen(ase_check);
    if (n + strlen(text) + 3 < sizeof(ase_check)) snprintf(ase_check + n, sizeof(ase_check) - n, "%s%s", n ? "; " : "", text);
}
static int AseComponents(const u32* px, int w, int h, int* largest) {
    static int label[1024 * 1024];
    static int stack[1024 * 1024];
    if (w * h > 1024 * 1024) return 0;
    memset(label, 0, sizeof(int) * (size_t)(w * h));
    int count = 0, big = 0, pieces = 0;
    for (int i = 0; i < w * h; ++i) {
        if (label[i] || (px[i] >> 24) < 128) continue;
        int top = 0, size = 0;
        stack[top++] = i;
        label[i] = ++count;
        while (top) {
            int c = stack[--top], cx = c % w, cy = c / w;
            ++size;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    int nx = cx + dx, ny = cy + dy;
                    if ((!dx && !dy) || nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                    int k = ny * w + nx;
                    if (!label[k] && (px[k] >> 24) >= 128) {
                        label[k] = count;
                        stack[top++] = k;
                    }
                }
        }
        if (size > big) big = size;
        if (size >= 3) ++pieces;
    }
    *largest = big;
    return pieces;
}
static void AseCheck(void) {
    ase_check[0] = 0;
    ase_check_count = 0;
    size_t area = (size_t)ase.width * ase.height;
    char art[16] = "", palette_ref[96] = "";
    bool painted = EdSettingValue("art", art, sizeof(art)) && !strcmp(art, "painted");
    static u32 palette[256];
    int colors = 0;
    if (EdSettingValue("anim_palette", palette_ref, sizeof(palette_ref))) {
        int image = MagLoadImage(palette_ref);
        const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
        for (int i = 0; im && i < im->width * im->height && colors < 256; ++i) {
            u32 c = im->pixels[i];
            if ((c >> 24) < 128) continue;
            bool seen = false;
            for (int k = 0; k < colors && !seen; ++k) seen = palette[k] == (c & 0xFFFFFF);
            if (!seen) palette[colors++] = c & 0xFFFFFF;
        }
    }
    int soft = 0, foreign = 0;
    for (int f = 0; f < ase.frames; ++f) {
        const u32* px = ase.frame_pixels + area * (size_t)f;
        bool frame_soft = false, frame_foreign = false;
        for (size_t i = 0; i < area; ++i) {
            u32 a = px[i] >> 24;
            if (a && a < 255) frame_soft = true;
            if (colors && a >= 128) {
                bool in = false;
                for (int k = 0; k < colors && !in; ++k) in = palette[k] == (px[i] & 0xFFFFFF);
                if (!in) frame_foreign = true;
            }
        }
        soft += frame_soft;
        foreign += frame_foreign;
    }
    char text[160];
    if (soft && !painted) {
        snprintf(text, sizeof(text), "%d karede yari saydam piksel", soft);
        AseCheckNote(text);
    }
    if (foreign) {
        snprintf(text, sizeof(text), "%d karede palet dışı renk", foreign);
        AseCheckNote(text);
    }
    static const char* dirs[8] = {"aşağı", "sol", "sağ", "yukarı", "sol-aşağı", "sağ-aşağı", "sol-yukarı", "sağ-yukarı"};
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        const AseClip* c = &ase_clips[s];
        if (!c->defined) continue;
        for (int d = 0; d < (ase_eight ? 8 : 4); ++d) {
            int low_min = 1 << 30, low_max = -1, broken = -1;
            for (int i = 0; i < c->count; ++i) {
                const u32* px = ase.frame_pixels + area * (size_t)c->frames[d][i];
                int low = -1;
                for (int y = ase.height - 1; y >= 0 && low < 0; --y)
                    for (int x = 0; x < ase.width; ++x)
                        if ((px[y * ase.width + x] >> 24) >= 128) {
                            low = y;
                            break;
                        }
                if (low >= 0) {
                    if (low < low_min) low_min = low;
                    if (low > low_max) low_max = low;
                }
                int largest = 0;
                if (broken < 0 && AseComponents(px, ase.width, ase.height, &largest) > 1) broken = i;
            }
            if ((s == MAG_ANIM_IDLE || s == MAG_ANIM_WALK || s == MAG_ANIM_RUN) && low_max - low_min > 1) {
                snprintf(text, sizeof(text), "%s %s: taban %d piksel oynuyor", mag_anim_names[s], dirs[d], low_max - low_min);
                AseCheckNote(text);
            }
            if (broken >= 0) {
                snprintf(text, sizeof(text), "%s %s %d. kare: kopuk parça", mag_anim_names[s], dirs[d], broken + 1);
                AseCheckNote(text);
            }
        }
    }
}

// ---- bir karakterin birden cok Aseprite dosyasi ve sigdirilmis sayfa ----
// Kaynak "a.aseprite|b.aseprite|..." (genis karakter, '|' ile): her dosyanin klipleri tek animasyonda toplanir (ayni adli
// klip ikinci kez gelirse ilki alinir, uyari). Tek dosya eski yerlesime (klip basina sabit 4/8 satir) sigmazsa da bu yol.
// Yerlesim: klip bir blok (satir = yon, sutun = kare); her yonde ayni kareler varsa 1 satir (rows=1), 8 yonlu sayfada
// caprazlar yanin aynisiysa 4 satir (rows=4). Bloklar satir sayisina gore raflara dizilir; genislik, uzun kenari en kisa
// sayfayi verecek sekilde secilir (8192 sinirinda). Noktalar (pivot/hand/foot) ozel kliplerde ve caprazlarda da yazilir.
typedef struct {
    char name[24];
    int slot, rows, count, fps, x, y; // slot: durum (0..11) ya da -1 ozel klip
    bool loop;
    int ms[64];
    u32* pixels; // rows * count kare: yon yon, kare kare
} AsePack;
enum { ASE_PACK_LIMIT = MAG_ANIM_COUNT + MAG_ANIM_CUSTOM, ASE_PACK_FILES = 16 };
static AsePack ase_pack[ASE_PACK_LIMIT], ase_pack_idle;
static int ase_pack_count, ase_pack_w, ase_pack_h, ase_pack_frames, ase_pack_files;
static int ase_pack_ox, ase_pack_oy; // islenen dosyanin hucredeki yeri (dar tuval ortalanir, taban hizali)
static bool ase_pack_eight, ase_packed; // ase_packed: son uretim bu yoldan (rapor icin)
static char ase_pack_points[1 << 17], ase_pack_warning[600], ase_pack_check[2048], ase_pack_names[400];
static size_t ase_pack_points_at;
static void AsePackFree(void) {
    for (int i = 0; i < ase_fx_count; ++i) free(ase_fx[i].px);
    ase_fx_count = ase_hit_count = ase_fx_w = ase_fx_h = 0;
    free(ase_fx_sheet);
    ase_fx_sheet = NULL;
    for (int i = 0; i < ase_pack_count; ++i) free(ase_pack[i].pixels);
    free(ase_pack_idle.pixels);
    memset(ase_pack, 0, sizeof(ase_pack));
    memset(&ase_pack_idle, 0, sizeof(ase_pack_idle));
    ase_pack_count = ase_pack_w = ase_pack_h = ase_pack_frames = ase_pack_files = ase_pack_ox = ase_pack_oy = 0;
    ase_pack_eight = false;
    ase_pack_points_at = 0;
    ase_pack_points[0] = ase_pack_warning[0] = ase_pack_check[0] = ase_pack_names[0] = 0;
}
static void AsePackWarn(const char* text) {
    if (strstr(ase_pack_warning, text)) return;
    if (ase_pack_warning[0]) strncat_s(ase_pack_warning, sizeof(ase_pack_warning), "; ", _TRUNCATE);
    strncat_s(ase_pack_warning, sizeof(ase_pack_warning), text, _TRUNCATE);
}
static int AsePackFind(const char* name) {
    for (int i = 0; i < ase_pack_count; ++i)
        if (!strcmp(ase_pack[i].name, name)) return i;
    return -1;
}
// Klibin satir sayisi: butun yonler ayni (ayni kareler, ayni aynalama) 1; caprazlar yanin aynisi 4; yoksa 8.
static int AseClipRows(const AseClip* c) {
    int ways = ase_eight ? 8 : 4;
    bool same = true;
    for (int d = 1; d < ways && same; ++d)
        same = c->flip[d] == c->flip[0] && !memcmp(c->frames[d], c->frames[0], sizeof(int) * (size_t)c->count);
    if (same) return 1;
    if (!ase_eight) return 4;
    for (int d = 4; d < 8; ++d) {
        int side = d == 4 || d == 6 ? 1 : 2;
        if (c->flip[d] != c->flip[side] || memcmp(c->frames[d], c->frames[side], sizeof(int) * (size_t)c->count)) return 8;
    }
    return 4;
}
// Kliplerin noktalari: dort ana yon her zaman (tek satirli klipte ayni deger), caprazlar yalniz 8 satirli klipte.
static bool AsePackPoints(const char* name, const AseClip* c, int rows) {
    bool used[MAG_POINT_COUNT] = {0};
    int dirs = rows == 8 ? 8 : 4;
    for (int k = 0; k < ase.slice_count; ++k) {
        const AseSlice* sl = &ase.slices[k];
        int kind = AsePointKind(sl->name);
        if (kind < 0 || used[kind]) continue;
        used[kind] = true;
        for (int d = 0; d < dirs; ++d) {
            int fx = 0, fy = 0;
            bool first = false;
            for (int i = 0; i < c->count; ++i) {
                int x, y;
                if (!AseSlicePoint(sl, c->frames[d][i], &x, &y)) continue;
                if (c->flip[d]) x = ase.width - x;
                x = (x < 0 ? 0 : x > ase.width ? ase.width : x) + ase_pack_ox;
                y = (y < 0 ? 0 : y > ase.height ? ase.height : y) + ase_pack_oy;
                if (i > 0 && first && x == fx && y == fy) continue; // motor eksik kareyi ilk kareden alir
                if (i == 0) first = true, fx = x, fy = y;
                if (!AseAppend(ase_pack_points, sizeof(ase_pack_points), &ase_pack_points_at, "point %s %s %s %d %d %d\n",
                               mag_point_names[kind], name, mag_direction8_names[d], i, x, y))
                    return EdFail("Aseprite: noktalar çok (128 KiB).");
            }
        }
    }
    return true;
}
// Kareler hucre boyunda (ase_pack_w x ase_pack_h) saklanir; dosyanin tuvali (ase_pack_ox, ase_pack_oy)'ye konur.
static bool AsePackAdd(AsePack* p, const char* name, int slot, const AseClip* c, int rows) {
    size_t area = (size_t)ase.width * ase.height, cell = (size_t)ase_pack_w * ase_pack_h;
    memset(p, 0, sizeof(*p));
    strcpy_s(p->name, sizeof(p->name), name);
    p->slot = slot, p->rows = rows, p->count = c->count, p->fps = c->fps, p->loop = c->loop;
    memcpy(p->ms, c->ms, sizeof(p->ms));
    p->pixels = calloc(cell * (size_t)rows * (size_t)c->count, 4);
    if (!p->pixels) return EdFail("Bellek yetmedi.");
    for (int d = 0; d < rows; ++d)
        for (int i = 0; i < c->count; ++i) {
            const u32* src = ase.frame_pixels + area * (size_t)c->frames[d][i];
            u32* dst = p->pixels + cell * (size_t)(d * c->count + i) + (size_t)ase_pack_oy * ase_pack_w + ase_pack_ox;
            for (int y = 0; y < ase.height; ++y)
                for (int x = 0; x < ase.width; ++x)
                    dst[(size_t)y * ase_pack_w + x] = src[y * ase.width + (c->flip[d] ? ase.width - 1 - x : x)];
        }
    return true;
}
// Dosyanin tuval boyu (baslik). Cok dosyada hucre en genis tuvaldir; yukseklikler ayni olmali.
static bool AseCanvasSize(const wchar_t* path, int* w, int* h) {
    unsigned char head[12];
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    bool ok = fread(head, 1, sizeof(head), f) == sizeof(head) && head[4] == 0xE0 && head[5] == 0xA5;
    fclose(f);
    if (ok) *w = head[8] | head[9] << 8, *h = head[10] | head[11] << 8;
    return ok;
}
static bool AsePackFile(const wchar_t* source) {
    char fname[260], w[160];
    AseSourceName(source, fname, sizeof(fname));
    if (!AseLoad(source) || !AseClips()) return false;
    if (ase.width > ase_pack_w || ase.height != ase_pack_h) { // AseGenerateMany basliklardan denetler; dosya degistiyse
        snprintf(w, sizeof(w), "Aseprite: %s tuvali %dx%d, hücre %dx%d.", fname, ase.width, ase.height, ase_pack_w, ase_pack_h);
        return EdFail(w);
    }
    ase_pack_ox = (ase_pack_w - ase.width) / 2;
    ase_pack_oy = ase_pack_h - ase.height;
    if (ase_pack_ox) {
        snprintf(w, sizeof(w), "%.40s tuvali %dx%d: %dx%d hücrenin ortasına kondu", fname, ase.width, ase.height, ase_pack_w, ase_pack_h);
        AsePackWarn(w);
    }
    ++ase_pack_files;
    ase_pack_frames += ase.frames;
    ase_pack_eight = ase_pack_eight || ase_eight;
    if (ase_pack_names[0]) strncat_s(ase_pack_names, sizeof(ase_pack_names), ", ", _TRUNCATE);
    strncat_s(ase_pack_names, sizeof(ase_pack_names), fname, _TRUNCATE);
    AseCheck();
    if (ase_check_count) {
        snprintf(w, sizeof(w), "%.40s: ", fname);
        strncat_s(ase_pack_check, sizeof(ase_pack_check), w, _TRUNCATE);
        strncat_s(ase_pack_check, sizeof(ase_pack_check), ase_check, _TRUNCATE);
        strncat_s(ase_pack_check, sizeof(ase_pack_check), " ", _TRUNCATE);
    }
    for (int k = 0; k < ase.slice_count; ++k)
        if (AsePointKind(ase.slices[k].name) < 0) {
            snprintf(w, sizeof(w), "slice '%.40s' nokta değil (pivot/hand/foot)", ase.slices[k].name);
            AseWarn(w);
        }
    if (ase.warning[0] && !strstr(ase.warning, "bekleme (idle) etiketi yok")) {
        snprintf(w, sizeof(w), "%.40s: %.100s", fname, ase.warning);
        AsePackWarn(w);
    }
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s) {
        const AseClip* c = &ase_clips[s];
        if (!c->defined) continue;
        int rows = AseClipRows(c);
        if (s == MAG_ANIM_IDLE && ase_idle_auto) { // dosyada bekleme yok: yedek (hicbir dosyada yoksa kullanilir)
            if (!ase_pack_idle.pixels && !AsePackAdd(&ase_pack_idle, "idle", MAG_ANIM_IDLE, c, rows)) return false;
            continue;
        }
        const char* name = AseSlotName(s);
        if (AsePackFind(name) >= 0) {
            snprintf(w, sizeof(w), "'%s' iki dosyada: ilki alındı (%.40s atlandı)", name, fname);
            AsePackWarn(w);
            continue;
        }
        int customs = 0;
        for (int i = 0; i < ase_pack_count; ++i) customs += ase_pack[i].slot < 0;
        if (ase_pack_count == ASE_PACK_LIMIT || (s >= MAG_ANIM_COUNT && customs == MAG_ANIM_CUSTOM))
            return EdFail("Aseprite: bir animasyonda en çok 48 özel klip.");
        if (!AsePackAdd(&ase_pack[ase_pack_count], name, s < MAG_ANIM_COUNT ? s : -1, c, rows)) return false;
        ++ase_pack_count;
        if (!AsePackPoints(name, c, rows)) return false;
    }
    return AseFxBindings(source); // yanindaki _baglari.json: efektler ve vurus kareleri ('ase' burada degisir)
}
// Raflar: once 8, sonra 4, sonra 1 satirli bloklar; her sinifta genis bloklar once, satir dolunca yeni raf. Donus: satir sayisi.
static int AsePackShelves(int width, bool place, int* used_w) {
    int order[ASE_PACK_LIMIT], n = 0, y = 0, widest = 0;
    for (int i = 0; i < ase_pack_count; ++i) order[n++] = i;
    for (int i = 1; i < n; ++i) // satir sayisi, sonra kare sayisi buyukten kucuge (kararli)
        for (int k = i; k > 0; --k) {
            const AsePack *a = &ase_pack[order[k - 1]], *b = &ase_pack[order[k]];
            if (a->rows > b->rows || (a->rows == b->rows && a->count >= b->count)) break;
            int t = order[k];
            order[k] = order[k - 1];
            order[k - 1] = t;
        }
    static const int classes[3] = {8, 4, 1};
    for (int c = 0; c < 3; ++c) {
        int x = 0;
        bool any = false;
        for (int i = 0; i < n; ++i) {
            AsePack* p = &ase_pack[order[i]];
            if (p->rows != classes[c]) continue;
            if (x + p->count > width) y += classes[c], x = 0;
            if (place) p->x = x, p->y = y;
            x += p->count;
            if (x > widest) widest = x;
            any = true;
        }
        if (any) y += classes[c];
    }
    if (used_w) *used_w = widest;
    return y;
}
static bool AsePackSheet(void) {
    if (!ase_pack_count && !ase_pack_idle.pixels) return EdFail("Aseprite: klip oluşturulamadı.");
    if (AsePackFind("idle") < 0) { // hicbir dosyada bekleme yok: ilk dosyanin yedegi (ilk klibin ilk karesi)
        if (!ase_pack_idle.pixels || ase_pack_count == ASE_PACK_LIMIT) return EdFail("Aseprite: bekleme klibi yok.");
        AsePack* p = &ase_pack[ase_pack_count++];
        *p = ase_pack_idle;
        memset(&ase_pack_idle, 0, sizeof(ase_pack_idle));
        AsePackWarn("bekleme (idle) etiketi yok: ilk klibin ilk karesi kullanildi");
    }
    int widest = 1, limit_c = 8192 / ase_pack_w, limit_r = 8192 / ase_pack_h, best_w = -1;
    for (int i = 0; i < ase_pack_count; ++i)
        if (ase_pack[i].count > widest) widest = ase_pack[i].count;
    long long best_side = 0, best_area = 0;
    for (int w = widest; w <= limit_c; ++w) {
        int used = 0, h = AsePackShelves(w, false, &used);
        if (h > limit_r) continue;
        long long side = (long long)used * ase_pack_w > (long long)h * ase_pack_h ? (long long)used * ase_pack_w : (long long)h * ase_pack_h;
        long long area = (long long)used * ase_pack_w * h * ase_pack_h;
        if (best_w < 0 || side < best_side || (side == best_side && area < best_area)) best_w = w, best_side = side, best_area = area;
    }
    if (best_w < 0) return EdFail("Aseprite: kareler 8192x8192 sayfaya sığmıyor (kare büyük ya da çok kare).");
    int used = 0, rows = AsePackShelves(best_w, true, &used);
    ase_sheet_w = used * ase_pack_w;
    ase_sheet_h = rows * ase_pack_h;
    free(ase_sheet);
    ase_sheet = calloc((size_t)ase_sheet_w * ase_sheet_h, 4);
    if (!ase_sheet) return EdFail("Bellek yetmedi.");
    size_t area = (size_t)ase_pack_w * ase_pack_h;
    for (int k = 0; k < ase_pack_count; ++k) {
        const AsePack* p = &ase_pack[k];
        for (int d = 0; d < p->rows; ++d)
            for (int i = 0; i < p->count; ++i) {
                const u32* src = p->pixels + area * (size_t)(d * p->count + i);
                int ox = (p->x + i) * ase_pack_w, oy = (p->y + d) * ase_pack_h;
                for (int y = 0; y < ase_pack_h; ++y)
                    memcpy(ase_sheet + (size_t)(oy + y) * ase_sheet_w + ox, src + (size_t)y * ase_pack_w, (size_t)ase_pack_w * 4);
            }
    }
    return true;
}
static bool AsePackText(const char* sheet, char* out, size_t cap) {
    size_t at = 0;
    int base_rows = ase_pack_eight ? 8 : 4;
    if (!AseAppend(out, cap, &at,
                   "MAG_ANIM 1\n# Aseprite'tan üretildi (%s). Yeniden içeri almada elle yapılan değişiklikler korunur.\nsheet %s %d %d\nnative\n",
                   ase_pack_names, sheet, ase_pack_w, ase_pack_h))
        return false;
    if (ase_pack_eight && !AseAppend(out, cap, &at, "directions 8\n")) return false;
    for (int pass = 0; pass < 2; ++pass) // durumlar once, ozel klipler sonra (motor ozel klibin adini once gormeli)
        for (int k = 0; k < ase_pack_count; ++k) {
            const AsePack* p = &ase_pack[k];
            if ((pass == 0) != (p->slot >= 0)) continue;
            char extra[12] = "";
            if (p->rows != base_rows) snprintf(extra, sizeof(extra), " rows=%d", p->rows);
            if (!AseAppend(out, cap, &at, "clip %s %d %d %d %d %s%s\n", p->name, p->y, p->x, p->count, p->fps,
                           p->loop ? "loop" : "once", extra))
                return false;
        }
    for (int k = 0; k < ase_pack_count; ++k) {
        const AsePack* p = &ase_pack[k];
        int same = (int)(1000.0f / (f32)p->fps + 0.5f);
        for (int i = 0; i < p->count; ++i)
            if (p->ms[i] != same && !AseAppend(out, cap, &at, "time %s %d %d\n", p->name, i, p->ms[i])) return false;
    }
    return AseAppend(out, cap, &at, "%s", ase_pack_points) && AseFxText(sheet, out, cap, &at);
}
static bool AseGenerateMany(const wchar_t* sources, const char* sheet, char* text, size_t cap) {
    AsePackFree();
    ase_packed = true;
    wchar_t list[4096];
    if (wcslen(sources) >= 4096) return EdFail("Aseprite: kaynak listesi çok uzun.");
    wcscpy_s(list, 4096, sources);
    wchar_t* context = NULL;
    int files = 0;
    // Hucre: en genis tuval; yukseklikler ayni olmali (karakterin olcegi ayni; silahli kliplerin tuvali daha genis olabilir).
    wchar_t first[4096];
    wcscpy_s(first, 4096, list);
    for (wchar_t* one = wcstok_s(first, L"|", &context); one; one = wcstok_s(NULL, L"|", &context)) {
        int w = 0, h = 0;
        char fname[260], text_w[200];
        AseSourceName(one, fname, sizeof(fname));
        if (!AseCanvasSize(one, &w, &h)) {
            snprintf(text_w, sizeof(text_w), "Aseprite dosyası okunamadı: %s", fname);
            return EdFail(text_w);
        }
        if (ase_pack_h && h != ase_pack_h) {
            snprintf(text_w, sizeof(text_w), "Aseprite: dosyaların tuvali aynı yükseklikte olmalı (%s %dx%d, ilk dosya yüksekliği %d).",
                     fname, w, h, ase_pack_h);
            return EdFail(text_w);
        }
        ase_pack_h = h;
        if (w > ase_pack_w) ase_pack_w = w;
    }
    context = NULL;
    for (wchar_t* one = wcstok_s(list, L"|", &context); one; one = wcstok_s(NULL, L"|", &context)) {
        if (++files > ASE_PACK_FILES) return EdFail("Aseprite: bir animasyonda en çok 16 dosya.");
        if (!AsePackFile(one)) return false;
    }
    if (!files) return EdFail("Aseprite: kaynak yok.");
    if (!AsePackSheet() || !AseFxSheet()) return false;
    if (!AsePackText(sheet, text, cap)) return EdFail("Animasyon metni çok büyük.");
    return true;
}
static char ase_report[600];
static void AseReport(const char* action) {
    if (ase_packed) { // cok dosya ya da sigdirilmis sayfa: denetim dosya dosya yapildi
        snprintf(ase_report, sizeof(ase_report), "%s: %d dosya, %d klip, %d kare, %dx%d, sayfa %dx%d%s%.160s%s%.200s", action,
                 ase_pack_files, ase_pack_count, ase_pack_frames, ase_pack_w, ase_pack_h, ase_sheet_w, ase_sheet_h,
                 ase_pack_warning[0] ? ". Uyarı: " : "", ase_pack_warning, ase_pack_check[0] ? ". Denetim: " : ". Denetim temiz",
                 ase_pack_check);
        if (ase_fx_count || ase_hit_count) {
            char fx[80];
            snprintf(fx, sizeof(fx), ". Dövüş: %d efekt karesi, %d vuruşluk dizi", ase_fx_count, ase_hit_count < MAG_COMBO_MAX ? ase_hit_count : MAG_COMBO_MAX);
            size_t at = strlen(ase_report);
            if (at + strlen(fx) >= sizeof(ase_report)) at = sizeof(ase_report) - strlen(fx) - 1;
            strcpy_s(ase_report + at, sizeof(ase_report) - at, fx);
        }
        return;
    }
    int clips = 0;
    for (int s = 0; s < MAG_ANIM_COUNT + ase_custom_count; ++s) clips += ase_clips[s].defined;
    AseCheck();
    snprintf(ase_report, sizeof(ase_report), "%s: %d klip, %d kare, %dx%d%s%s%s%.240s", action, clips, ase.frames, ase.width, ase.height,
             ase.warning[0] ? ". Uyarı: " : "", ase.warning, ase_check_count ? ". Denetim: " : ". Denetim temiz", ase_check);
}
// Dosyayi okur, klipleri, sayfayi ve metni uretir.
// Kaynakta '|' varsa birden cok dosya (tek animasyon); tek dosya eski yerlesime sigmazsa sigdirilmis sayfa.
static bool AseGenerate(const wchar_t* source, const char* sheet, char* text, size_t cap) {
    char name[260];
    if (!ase_layer_only[0]) ase_wear_count = 0;
    ase_packed = false;
    if (wcschr(source, L'|') || AseHasBindings(source)) return AseGenerateMany(source, sheet, text, cap);
    AseSourceName(source, name, sizeof(name));
    if (!AseLoad(source) || !AseClips()) return false;
    if (!AseSheet()) {
        ed.error[0] = 0;
        return AseGenerateMany(source, sheet, text, cap);
    }
    return AseText(name, sheet, text, cap) || EdFail("Animasyon metni çok büyük.");
}
static int EdScanUses(int asset); // common/editor_manage.c
// 28.4: editorde degisen kare sirasi (cogaltma, silme ...) ve katman pozlari yeni cizime yeniden uygulanir.
static bool EdFramesDetach(int anim, const char* base, char* current, size_t cap); // editor_anim_frames.c
static bool EdFramesAttach(int anim);
static bool EdPosesBakeAll(int anim); // editor_poses.c
// Efekt sayfasi: <sayfa>_fx gorseli; kayitliysa PNG'nin uzerine yazilir, yoksa sprites/<ad>_fx.png kaydedilir.
static bool AseSaveFxSheet(const char* sheet_ref) {
    if (!ase_fx_count || !ase_fx_sheet) return true;
    char ref[96], file[128];
    if (sheet_ref[0] != '@' || snprintf(ref, sizeof(ref), "%s_fx", sheet_ref) >= (int)sizeof(ref)) return EdFail("Efekt sayfasının adı geçersiz.");
    wchar_t png[1024], temp[1100], folder[1024];
    int image = EdFindAsset(ref);
    if (image >= 0) {
        if (ed.project.entries[image].type != MAG_CONTENT_IMAGE || !MagEditorAssetPath(ed.project.entries[image].file, png, 1024))
            return EdFail("Efekt sayfası bir proje görseli olmalı.");
        swprintf_s(temp, 1100, L"%ls.aseprite-%lu.tmp", png, GetCurrentProcessId());
        EdJournalTouch(png);
        if (!AseSavePng(temp, ase_fx_sheet, ase_fx_w, ase_fx_h) || !MoveFileExW(temp, png, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            DeleteFileW(temp);
            return EdFail("Efekt sayfası PNG yazılamadı.");
        }
        return true;
    }
    const char* id = ref + 1;
    snprintf(file, sizeof(file), "sprites/%s.png", !strncmp(id, "image.", 6) ? id + 6 : id);
    GetTempPathW(1024, folder);
    swprintf_s(temp, 1100, L"%lsmag-aseprite-fx-%lu.png", folder, GetCurrentProcessId());
    bool ok = AseSavePng(temp, ase_fx_sheet, ase_fx_w, ase_fx_h) && EdRegisterContent(MAG_CONTENT_IMAGE, id, file, NULL, temp) >= 0;
    DeleteFileW(temp);
    return ok || (ed.error[0] ? false : EdFail("Efekt sayfası kaydedilemedi."));
}
static int AseWearSheets(int anim, const wchar_t* source, const char* sheet_ref);
static void AseWearReport(int parts);
// Iceri al: sprites/<ad>.png (image.<ad>) ve animations/<ad>.animag (anim.<ad>). Donus: animasyonun sirasi.
static int EdImportAseprite(const wchar_t* source, const char* name) {
    if (ed.playing || EdDirty()) {
        EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    char image_id[64], anim_id[64], image_file[96], anim_file[96], ref[72], anim_ref[72];
    snprintf(image_id, sizeof(image_id), "image.%s", name);
    snprintf(anim_id, sizeof(anim_id), "anim.%s", name);
    snprintf(image_file, sizeof(image_file), "sprites/%s.png", name);
    snprintf(anim_file, sizeof(anim_file), "animations/%s.animag", name);
    snprintf(ref, sizeof(ref), "@%s", image_id);
    snprintf(anim_ref, sizeof(anim_ref), "@%s", anim_id);
    int old_image = EdFindAsset(ref);
    if (EdFindAsset(anim_ref) >= 0 || (old_image >= 0 && EdScanUses(old_image) > 0)) {
        EdFail("Bu ad projede kullanılıyor; başka ad seçin.");
        return -1;
    }
    // Silinmis animasyondan kalan, hicbir yerde kullanilmayan sayfa gorseli: yenisi yerine yazilir.
    if (old_image >= 0 && !EdDeleteContent(old_image, true, true)) return -1;
    static char text[EX_BYTES];
    if (!AseGenerate(source, ref, text, sizeof(text)) || !AseValidate(text)) return -1;
    wchar_t temp[1024], folder[1024];
    GetTempPathW(1024, folder);
    swprintf_s(temp, 1024, L"%lsmag-aseprite-%lu.png", folder, GetCurrentProcessId());
    if (!AseSavePng(temp, ase_sheet, ase_sheet_w, ase_sheet_h)) {
        DeleteFileW(temp);
        EdFail("Sayfa PNG olarak yazılamadı.");
        return -1;
    }
    int image = EdRegisterContent(MAG_CONTENT_IMAGE, image_id, image_file, NULL, temp);
    DeleteFileW(temp);
    if (image < 0 || !AseSaveFxSheet(ref)) return -1;
    int anim = EdRegisterContent(MAG_CONTENT_ANIMATION, anim_id, anim_file, text, NULL);
    if (anim < 0) return -1;
    if (!AseWriteBase(anim_id, source, text)) {
        EdFail("Taban dosyası (.editor/aseprite) yazılamadı; yeniden içeri alma elle değişiklikleri koruyamaz.");
        return anim;
    }
    AseReport("Aseprite içeri alındı");
    AseWearReport(AseWearSheets(anim, source, ref));
    return anim;
}
// Takili parcalarin sayfalari (28.4): ayni dosyalar her parca icin bir kez daha, yalniz o katmanla uretilir (yerlesim ayni);
// image.<sayfa>_<parca>. Animasyonda o gorselin wear satiri yoksa eklenir (kosulu animatorden secilir). Donus: parca, -1 hata.
static int AseWearSheets(int anim, const wchar_t* source, const char* sheet_ref) {
    static char names[MAG_WEAR_MAX][32], text[EX_BYTES];
    const int n = ase_wear_count, w = ase_sheet_w, h = ase_sheet_h;
    if (!n || sheet_ref[0] != '@') return 0;
    memcpy(names, ase_wears, sizeof(names));
    for (int i = 0; i < n; ++i) {
        strcpy_s(ase_layer_only, sizeof(ase_layer_only), names[i]);
        bool ok = AseGenerate(source, sheet_ref, text, sizeof(text));
        ase_layer_only[0] = 0;
        if (!ok) return -1;
        if (ase_sheet_w != w || ase_sheet_h != h) return EdFail("Takılı parçanın sayfası ana sayfayla aynı yerleşimde çıkmadı."), -1;
        char ref[96], file[128], key[128], line[140];
        wchar_t png[1024], temp[1100], folder[1024];
        if (snprintf(ref, sizeof(ref), "%s_%s", sheet_ref, names[i]) >= 64) return EdFail("Takılı parçanın adı çok uzun."), -1;
        int image = EdFindAsset(ref);
        if (image >= 0) {
            if (ed.project.entries[image].type != MAG_CONTENT_IMAGE || !MagEditorAssetPath(ed.project.entries[image].file, png, 1024))
                return EdFail("Takılı parçanın sayfası bir proje görseli olmalı."), -1;
            swprintf_s(temp, 1100, L"%ls.aseprite-%lu.tmp", png, GetCurrentProcessId());
            EdJournalTouch(png);
            if (!AseSavePng(temp, ase_sheet, w, h) || !MoveFileExW(temp, png, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                DeleteFileW(temp);
                return EdFail("Takılı parçanın PNG'si yazılamadı."), -1;
            }
        } else {
            const char* id = ref + 1;
            snprintf(file, sizeof(file), "sprites/%s.png", !strncmp(id, "image.", 6) ? id + 6 : id);
            GetTempPathW(1024, folder);
            swprintf_s(temp, 1100, L"%lsmag-aseprite-parca-%lu.png", folder, GetCurrentProcessId());
            ok = AseSavePng(temp, ase_sheet, w, h) && EdRegisterContent(MAG_CONTENT_IMAGE, id, file, NULL, temp) >= 0;
            DeleteFileW(temp);
            if (!ok) return ed.error[0] ? -1 : (EdFail("Takılı parça kaydedilemedi."), -1);
        }
        snprintf(key, sizeof(key), "wear %s", ref);
        snprintf(line, sizeof(line), "%s sheet", key);
        if (!EdAnimText(anim, text, sizeof(text))) return -1;
        const char* has = strstr(text, key);
        if (!(has && (has[strlen(key)] == ' ' || has[strlen(key)] == '\n' || has[strlen(key)] == '\r')) && !EdAnimRecord(anim, key, line)) return -1;
    }
    MagFreeImages();
    EdAnimCachesReset();
    return n;
}
static void AseWearReport(int parts) {
    char more[200] = "";
    if (parts > 0) snprintf(more, sizeof(more), ". %d takılı parça ('+' katmanları)", parts);
    if (parts < 0) snprintf(more, sizeof(more), ". Takılı parçalar alınamadı: %.120s", ed.error), ed.error[0] = 0;
    strncat_s(ase_report, sizeof(ase_report), more, _TRUNCATE);
}
static int EdFindAnim(const char* id) {
    char ref[72];
    snprintf(ref, sizeof(ref), "@%s", id);
    return EdFindAsset(ref);
}
// Yeniden iceri al: source NULL ise son kaynak. Sayfa uzerine yazilir; tanim uc yonlu birlestirilir.
static bool EdReimportAseprite(int anim, const wchar_t* source) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (anim < 0 || anim >= ed.project.count || ed.project.entries[anim].type != MAG_CONTENT_ANIMATION)
        return EdFail("Bir animasyon seçin.");
    bool open = ex.active && ex.asset == anim;
    if (open && ExDirty()) return EdFail("Animasyonda kaydedilmemiş değişiklik var; önce kaydedin.");
    static char base[EX_BYTES], current[EX_BYTES], next[EX_BYTES], merged[EX_BYTES], pruned[EX_BYTES];
    static wchar_t stored[4096];
    wchar_t path[1024];
    stored[0] = 0;
    char anim_id[64];
    strcpy_s(anim_id, sizeof(anim_id), ed.project.entries[anim].id);
    if (!AseReadBase(anim_id, stored, base, sizeof(base))) base[0] = 0;
    if (!source) {
        if (!stored[0]) return EdFail("Kaynak .aseprite bilinmiyor; dosyayı seçin.");
        source = stored;
    }
    if (!MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) || !EdRead(path, current, sizeof(current)))
        return EdFail("Animasyon dosyası okunamadı.");
    // Sayfa: animasyonun bagli oldugu proje gorseli.
    char sheet[256] = "";
    {
        char w[ASE_WORDS][48];
        for (const char* p = current; *p;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            if (AseTokens(p, (int)(end - p), w) >= 2 && !strcmp(w[0], "sheet")) {
                strcpy_s(sheet, sizeof(sheet), w[1]);
                break;
            }
            p = *end ? end + 1 : end;
        }
    }
    int image = EdFindAsset(sheet);
    if (image < 0 || ed.project.entries[image].type != MAG_CONTENT_IMAGE)
        return EdFail("Animasyonun sayfası bir proje görseli olmalı.");
    if (!EdFramesDetach(anim, base, current, sizeof(current))) return false;
    if (!AseGenerate(source, sheet, next, sizeof(next)) || !AseMerge(base, current, next, merged, sizeof(merged)) ||
        !AsePrune(merged, pruned))
        return ed.error[0] ? false : EdFail("Birleştirilen metin 32 KiB'i aşıyor.");
    if (!AseValidate(pruned)) return false;
    wchar_t png[1024], temp[1100];
    if (!MagEditorAssetPath(ed.project.entries[image].file, png, 1024)) return EdFail("Geçersiz içerik yolu.");
    swprintf_s(temp, 1100, L"%ls.aseprite-%lu.tmp", png, GetCurrentProcessId());
    EdJournalTouch(png);
    if (!AseSavePng(temp, ase_sheet, ase_sheet_w, ase_sheet_h) ||
        !MoveFileExW(temp, png, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp);
        return EdFail("Sayfa PNG yazılamadı.");
    }
    if (!AseSaveFxSheet(sheet)) return false;
    if (!EdWriteText(path, pruned)) return EdFail("Animasyon dosyası yazılamadı.");
    AseWriteBase(anim_id, source, next);
    MagFreeImages();
    MagDataSession(false);
    if (!EdReopenProject(ed.loaded ? ed.file : NULL)) return false;
    if (open) {
        ex.active = false;
        ExOpen(anim);
    }
    AseReport("Aseprite yeniden içeri alındı (elle değişiklikler korundu)");
    anim = EdFindAnim(anim_id);
    ed.error[0] = 0;
    if (anim >= 0) AseWearReport(AseWearSheets(anim, source, sheet));
    if (EdFindAsset(sheet) >= 0) (void)EdReliefFollow(EdFindAsset(sheet)); // uretilmis kabarti yeni sayfadan
    if (anim >= 0 && (!EdFramesAttach(anim) || !EdPosesBakeAll(anim))) { // cizim yeni; yalniz kare sirasi uygulanamadi
        strncat_s(ase_report, sizeof(ase_report), " Kare sırası uygulanamadı: ", _TRUNCATE);
        strncat_s(ase_report, sizeof(ase_report), ed.error, _TRUNCATE);
    }
    return true;
}
