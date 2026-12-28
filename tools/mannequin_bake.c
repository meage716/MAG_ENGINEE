// 3B mankenden 2B kare animasyonu (27.8 hazir kare hatti denemesi).
//
// Iskeletli (skinned) bir glTF ikilisi (.glb) okunur: dugumler, deri, animasyonlar (LINEAR/STEP; donus slerp). Her secilen
// animasyon sabit kare hizinda orneklenir, mankenin pozu sabit olcekte, 4 ya da 8 yonden, istenen bakis acisiyla (ustten
// egik) yazilim ciziciyle cizilir: 4x ust ornekleme, cogunluk kapsami, uc tonlu golgelendirme (tonlar karismaz, piksel net)
// ve 1 piksellik dis cizgi. Cikti motorun sprite sayfasi: <ad>.png ve <ad>.animag (durum klipleri, adli ozel klipler,
// "directions", yurume/kosu ayak olaylari). Olcek butun kliplerde aynidir; ayak taban satirindadir (motorun varsayilan pivotu).
//
//   build\mannequin_bake.exe manken.glb cikti_klasoru ad [--height 48] [--dirs 4|8] [--fps 12] [--pitch 25] [--gray]
//                            [--clip durum=Animasyon[:loop|once]] ...   (--clip verilmezse varsayilan esleme)
//
// Varsayilan esleme Quaternius "Universal Animation Library" (CC0) adlarina gore; baska paket icin --clip ile verilir.
// MQ_NO_MAIN tanimliysa yalniz cekirdek (testler ve editor icerebilir).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef COBJMACROS
#define COBJMACROS
#endif
#include <windows.h>
#include <wincodec.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- Kucuk JSON ayristirici ------------------------------------------------------------------------------------------------
enum { MQ_JNULL, MQ_JBOOL, MQ_JNUM, MQ_JSTR, MQ_JARR, MQ_JOBJ };
typedef struct {
    int type, first, next, count; // first/next: cocuk listesi (dizi ogeleri ya da nesne alanlari)
    double num;
    const char *str, *key;
    int len, key_len;
} MqJson;
typedef struct {
    MqJson* nodes;
    int count, cap;
    const char *p, *end;
    bool bad;
} MqJsonDoc;
static int MqJNew(MqJsonDoc* d, int type) {
    if (d->count == d->cap) {
        int cap = d->cap ? d->cap * 2 : 4096;
        MqJson* grown = realloc(d->nodes, (size_t)cap * sizeof(MqJson));
        if (!grown) {
            d->bad = true;
            return 0;
        }
        d->nodes = grown;
        d->cap = cap;
    }
    MqJson* n = &d->nodes[d->count];
    memset(n, 0, sizeof(*n));
    n->type = type;
    n->first = n->next = -1;
    return d->count++;
}
static void MqJSpace(MqJsonDoc* d) {
    while (d->p < d->end && (*d->p == ' ' || *d->p == '\n' || *d->p == '\r' || *d->p == '\t')) ++d->p;
}
static bool MqJString(MqJsonDoc* d, const char** s, int* len) {
    if (d->p >= d->end || *d->p != '"') return false;
    const char* start = ++d->p;
    while (d->p < d->end && *d->p != '"') d->p += *d->p == '\\' ? 2 : 1;
    if (d->p >= d->end) return false;
    *s = start;
    *len = (int)(d->p - start);
    ++d->p;
    return true;
}
static int MqJValue(MqJsonDoc* d, int depth) {
    MqJSpace(d);
    if (d->p >= d->end || depth > 64 || d->bad) {
        d->bad = true;
        return 0;
    }
    char c = *d->p;
    if (c == '{' || c == '[') {
        bool obj = c == '{';
        int self = MqJNew(d, obj ? MQ_JOBJ : MQ_JARR), last = -1;
        ++d->p;
        MqJSpace(d);
        if (d->p < d->end && *d->p == (obj ? '}' : ']')) {
            ++d->p;
            return self;
        }
        for (;;) {
            const char* key = NULL;
            int key_len = 0;
            if (obj) {
                MqJSpace(d);
                if (!MqJString(d, &key, &key_len)) {
                    d->bad = true;
                    return self;
                }
                MqJSpace(d);
                if (d->p >= d->end || *d->p != ':') {
                    d->bad = true;
                    return self;
                }
                ++d->p;
            }
            int child = MqJValue(d, depth + 1);
            if (d->bad) return self;
            d->nodes[child].key = key;
            d->nodes[child].key_len = key_len;
            if (last < 0)
                d->nodes[self].first = child;
            else
                d->nodes[last].next = child;
            last = child;
            ++d->nodes[self].count;
            MqJSpace(d);
            if (d->p < d->end && *d->p == ',') {
                ++d->p;
                continue;
            }
            if (d->p < d->end && *d->p == (obj ? '}' : ']')) {
                ++d->p;
                return self;
            }
            d->bad = true;
            return self;
        }
    }
    if (c == '"') {
        int self = MqJNew(d, MQ_JSTR);
        const char* s;
        int len;
        if (!MqJString(d, &s, &len)) d->bad = true;
        d->nodes[self].str = s;
        d->nodes[self].len = len;
        return self;
    }
    if (c == 't' || c == 'f' || c == 'n') {
        int self = MqJNew(d, c == 'n' ? MQ_JNULL : MQ_JBOOL);
        d->nodes[self].num = c == 't';
        while (d->p < d->end && *d->p >= 'a' && *d->p <= 'z') ++d->p;
        return self;
    }
    int self = MqJNew(d, MQ_JNUM);
    char* stop = NULL;
    d->nodes[self].num = strtod(d->p, &stop);
    if (stop == d->p) d->bad = true;
    d->p = stop;
    return self;
}
static int MqJGet(const MqJsonDoc* d, int obj, const char* key) {
    if (obj < 0 || d->nodes[obj].type != MQ_JOBJ) return -1;
    int n = (int)strlen(key);
    for (int c = d->nodes[obj].first; c >= 0; c = d->nodes[c].next)
        if (d->nodes[c].key_len == n && !memcmp(d->nodes[c].key, key, (size_t)n)) return c;
    return -1;
}
static int MqJAt(const MqJsonDoc* d, int arr, int index) {
    if (arr < 0 || d->nodes[arr].type != MQ_JARR) return -1;
    int c = d->nodes[arr].first;
    for (int i = 0; c >= 0 && i < index; ++i) c = d->nodes[c].next;
    return c;
}
static double MqJNum(const MqJsonDoc* d, int node, double fallback) {
    return node >= 0 && (d->nodes[node].type == MQ_JNUM || d->nodes[node].type == MQ_JBOOL) ? d->nodes[node].num : fallback;
}
static int MqJCount(const MqJsonDoc* d, int arr) {
    return arr >= 0 && (d->nodes[arr].type == MQ_JARR || d->nodes[arr].type == MQ_JOBJ) ? d->nodes[arr].count : 0;
}
static bool MqJIs(const MqJsonDoc* d, int node, const char* text) {
    return node >= 0 && d->nodes[node].type == MQ_JSTR && d->nodes[node].len == (int)strlen(text) &&
           !memcmp(d->nodes[node].str, text, strlen(text));
}

// --- glTF modeli --------------------------------------------------------------------------------------------------------
typedef float MqMat[16]; // sutun oncelikli (glTF)
typedef struct {
    float t[3], r[4], s[3];
    bool matrix;
    MqMat m;
    int parent, children[64], child_count;
    char name[64];
} MqNode;
typedef struct {
    int node, path; // path: 0 t, 1 r, 2 s
    int count, comps;
    bool step;
    float *times, *values;
} MqChannel;
typedef struct {
    char name[64];
    float duration;
    MqChannel* channels;
    int channel_count;
} MqAnim;
typedef struct {
    int count, index_count, material;
    float *pos, *nrm, *wgt;
    unsigned short* jnt;
    unsigned* idx;
    float* uv; // TEXCOORD_0 (yoksa NULL)
} MqPrim;
enum { MQ_PRIMS = 64, MQ_MATERIALS = 16, MQ_TEXTURES = 8 };
typedef struct {
    unsigned* pixels; // BGRA
    int w, h;
} MqTexture;
typedef struct {
    MqNode* nodes;
    int node_count;
    int roots[64], root_count;
    int joints[256], joint_count;
    MqMat inverse_bind[256];
    MqPrim prims[MQ_PRIMS];
    int prim_count;
    MqAnim* anims;
    int anim_count;
    unsigned colors[MQ_MATERIALS]; // temel renk carpani (sRGB)
    int color_count;
    int material_texture[MQ_MATERIALS]; // temel renk dokusu (-1 yok)
    MqTexture textures[MQ_TEXTURES];
    int texture_count;
    char error[200];
} MqModel;

static void MqMatIdentity(float* m) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1;
}
static void MqMatMul(const float* a, const float* b, float* out) {
    MqMat r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = s;
        }
    memcpy(out, r, sizeof(r));
}
static void MqMatTRS(const float* t, const float* q, const float* s, float* m) {
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float xx = x * x, yy = y * y, zz = z * z, xy = x * y, xz = x * z, yz = y * z, wx = w * x, wy = w * y, wz = w * z;
    m[0] = (1 - 2 * (yy + zz)) * s[0];
    m[1] = (2 * (xy + wz)) * s[0];
    m[2] = (2 * (xz - wy)) * s[0];
    m[3] = 0;
    m[4] = (2 * (xy - wz)) * s[1];
    m[5] = (1 - 2 * (xx + zz)) * s[1];
    m[6] = (2 * (yz + wx)) * s[1];
    m[7] = 0;
    m[8] = (2 * (xz + wy)) * s[2];
    m[9] = (2 * (yz - wx)) * s[2];
    m[10] = (1 - 2 * (xx + yy)) * s[2];
    m[11] = 0;
    m[12] = t[0];
    m[13] = t[1];
    m[14] = t[2];
    m[15] = 1;
}

// Erisimci: i. ogenin bilesenleri float olarak (normalized tamsayilar 0..1).
typedef struct {
    const unsigned char* base;
    int count, comps, ctype, stride;
    bool normalized;
} MqAccessor;
static bool MqAccess(const MqJsonDoc* d, int root, const unsigned char* bin, size_t bin_size, int index, MqAccessor* a) {
    int acc = MqJAt(d, MqJGet(d, root, "accessors"), index);
    if (acc < 0) return false;
    int view = MqJAt(d, MqJGet(d, root, "bufferViews"), (int)MqJNum(d, MqJGet(d, acc, "bufferView"), -1));
    if (view < 0) return false;
    int type = MqJGet(d, acc, "type");
    a->comps = MqJIs(d, type, "SCALAR") ? 1
               : MqJIs(d, type, "VEC2") ? 2
               : MqJIs(d, type, "VEC3") ? 3
               : MqJIs(d, type, "VEC4") ? 4
               : MqJIs(d, type, "MAT4") ? 16
                                        : 0;
    a->ctype = (int)MqJNum(d, MqJGet(d, acc, "componentType"), 0);
    a->count = (int)MqJNum(d, MqJGet(d, acc, "count"), 0);
    a->normalized = MqJNum(d, MqJGet(d, acc, "normalized"), 0) != 0;
    int size = a->ctype == 5126 || a->ctype == 5125 ? 4 : a->ctype == 5123 || a->ctype == 5122 ? 2 : 1;
    size_t offset = (size_t)MqJNum(d, MqJGet(d, view, "byteOffset"), 0) + (size_t)MqJNum(d, MqJGet(d, acc, "byteOffset"), 0);
    a->stride = (int)MqJNum(d, MqJGet(d, view, "byteStride"), 0);
    if (!a->stride) a->stride = size * a->comps;
    if (!a->comps || offset + (size_t)a->stride * (a->count ? a->count - 1 : 0) + (size_t)size * a->comps > bin_size)
        return false;
    a->base = bin + offset;
    return true;
}
static float MqAccessorFloat(const MqAccessor* a, int i, int c) {
    const unsigned char* p = a->base + (size_t)a->stride * i;
    switch (a->ctype) {
    case 5126: {
        float v;
        memcpy(&v, p + 4 * c, 4);
        return v;
    }
    case 5125: {
        unsigned v;
        memcpy(&v, p + 4 * c, 4);
        return (float)v;
    }
    case 5123: {
        unsigned short v;
        memcpy(&v, p + 2 * c, 2);
        return a->normalized ? v / 65535.0f : (float)v;
    }
    case 5122: {
        short v;
        memcpy(&v, p + 2 * c, 2);
        return a->normalized ? fmaxf(v / 32767.0f, -1) : (float)v;
    }
    case 5121: return a->normalized ? p[c] / 255.0f : (float)p[c];
    case 5120: return a->normalized ? fmaxf((signed char)p[c] / 127.0f, -1) : (float)(signed char)p[c];
    default: return 0;
    }
}
static float* MqAccessorAll(const MqAccessor* a) {
    float* out = malloc((size_t)a->count * a->comps * sizeof(float));
    if (out)
        for (int i = 0; i < a->count; ++i)
            for (int c = 0; c < a->comps; ++c) out[i * a->comps + c] = MqAccessorFloat(a, i, c);
    return out;
}
// Gomulu resmi (PNG/JPEG) WIC ile BGRA'ya cozer.
static unsigned* MqDecodeImage(const unsigned char* bytes, size_t size, int* w, int* h) {
    IWICImagingFactory* f = NULL;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (size > 0xFFFFFFFFu ||
        FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&f)))
        return NULL;
    IWICStream* stream = NULL;
    IWICBitmapDecoder* decoder = NULL;
    IWICBitmapFrameDecode* frame = NULL;
    IWICFormatConverter* conv = NULL;
    unsigned* out = NULL;
    UINT uw = 0, uh = 0;
    if (SUCCEEDED(IWICImagingFactory_CreateStream(f, &stream)) &&
        SUCCEEDED(IWICStream_InitializeFromMemory(stream, (BYTE*)bytes, (DWORD)size)) &&
        SUCCEEDED(
            IWICImagingFactory_CreateDecoderFromStream(f, (IStream*)stream, NULL, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame)) &&
        SUCCEEDED(IWICImagingFactory_CreateFormatConverter(f, &conv)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(conv, (IWICBitmapSource*)frame, &GUID_WICPixelFormat32bppBGRA,
                                                 WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICBitmapFrameDecode_GetSize(frame, &uw, &uh)) && uw && uh && uw <= 8192 && uh <= 8192) {
        out = malloc((size_t)uw * uh * 4);
        if (out && FAILED(IWICFormatConverter_CopyPixels(conv, NULL, uw * 4, uw * 4 * uh, (BYTE*)out))) free(out), out = NULL;
    }
    if (conv) IWICFormatConverter_Release(conv);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (stream) IWICStream_Release(stream);
    IWICImagingFactory_Release(f);
    *w = (int)uw;
    *h = (int)uh;
    return out;
}
static bool MqFail(MqModel* m, const char* text) {
    strcpy_s(m->error, sizeof(m->error), text);
    return false;
}
// .glb'yi bellekten okur (yalniz ilk deri ve onu kullanan agin primitifleri).
static bool MqLoadGlb(const unsigned char* data, size_t size, MqModel* m) {
    memset(m, 0, sizeof(*m));
    uint32_t magic, version, json_len, json_type;
    if (size < 28) return MqFail(m, "dosya cok kisa");
    memcpy(&magic, data, 4);
    memcpy(&version, data + 4, 4);
    memcpy(&json_len, data + 12, 4);
    memcpy(&json_type, data + 16, 4);
    if (magic != 0x46546C67 || version != 2 || json_type != 0x4E4F534A || 20 + (size_t)json_len + 8 > size)
        return MqFail(m, "glTF 2 ikilisi (.glb) degil");
    const unsigned char* bin = data + 20 + json_len + 8;
    uint32_t bin_len;
    memcpy(&bin_len, data + 20 + json_len, 4);
    if ((size_t)(bin - data) + bin_len > size) return MqFail(m, "BIN parcasi bozuk");
    MqJsonDoc d = {0};
    d.p = (const char*)data + 20;
    d.end = d.p + json_len;
    int root = MqJValue(&d, 0);
    if (d.bad) {
        free(d.nodes);
        return MqFail(m, "JSON bozuk");
    }
    // Dugumler.
    int nodes = MqJGet(&d, root, "nodes");
    m->node_count = MqJCount(&d, nodes);
    m->nodes = calloc((size_t)m->node_count + 1, sizeof(MqNode));
    if (!m->nodes) return MqFail(m, "bellek");
    for (int i = 0; i < m->node_count; ++i) {
        MqNode* n = &m->nodes[i];
        int j = MqJAt(&d, nodes, i);
        n->parent = -1;
        n->r[3] = n->s[0] = n->s[1] = n->s[2] = 1;
        int name = MqJGet(&d, j, "name");
        if (name >= 0)
            sprintf_s(n->name, sizeof(n->name), "%.*s", d.nodes[name].len < 63 ? d.nodes[name].len : 63, d.nodes[name].str);
        int t = MqJGet(&d, j, "translation"), r = MqJGet(&d, j, "rotation"), s = MqJGet(&d, j, "scale"),
            mat = MqJGet(&d, j, "matrix");
        for (int k = 0; k < 3; ++k) {
            if (t >= 0) n->t[k] = (float)MqJNum(&d, MqJAt(&d, t, k), 0);
            if (s >= 0) n->s[k] = (float)MqJNum(&d, MqJAt(&d, s, k), 1);
        }
        for (int k = 0; k < 4 && r >= 0; ++k) n->r[k] = (float)MqJNum(&d, MqJAt(&d, r, k), k == 3);
        if (mat >= 0) {
            n->matrix = true;
            for (int k = 0; k < 16; ++k) n->m[k] = (float)MqJNum(&d, MqJAt(&d, mat, k), 0);
        }
    }
    for (int i = 0; i < m->node_count; ++i) {
        int kids = MqJGet(&d, MqJAt(&d, nodes, i), "children");
        for (int k = 0; k < MqJCount(&d, kids) && m->nodes[i].child_count < 64; ++k) {
            int c = (int)MqJNum(&d, MqJAt(&d, kids, k), -1);
            if (c >= 0 && c < m->node_count) {
                m->nodes[i].children[m->nodes[i].child_count++] = c;
                m->nodes[c].parent = i;
            }
        }
    }
    for (int i = 0; i < m->node_count && m->root_count < 64; ++i)
        if (m->nodes[i].parent < 0) m->roots[m->root_count++] = i;
    // Deri.
    int skin = MqJAt(&d, MqJGet(&d, root, "skins"), 0);
    if (skin < 0) {
        free(d.nodes);
        return MqFail(m, "iskelet (skin) yok");
    }
    int joints = MqJGet(&d, skin, "joints");
    m->joint_count = MqJCount(&d, joints) < 256 ? MqJCount(&d, joints) : 256;
    for (int k = 0; k < m->joint_count; ++k) m->joints[k] = (int)MqJNum(&d, MqJAt(&d, joints, k), 0);
    MqAccessor a;
    int ibm = (int)MqJNum(&d, MqJGet(&d, skin, "inverseBindMatrices"), -1);
    for (int k = 0; k < m->joint_count; ++k) MqMatIdentity(m->inverse_bind[k]);
    if (ibm >= 0 && MqAccess(&d, root, bin, bin_len, ibm, &a))
        for (int k = 0; k < m->joint_count && k < a.count; ++k)
            for (int c = 0; c < 16; ++c) m->inverse_bind[k][c] = MqAccessorFloat(&a, k, c);
    // Malzeme renkleri (temel renk, dogrusal -> sRGB).
    // Doku varsa renk ondan (en yakin teksel) x carpan; gomulu resimler (bufferView) okunur, dis dosya okunmaz.
    int materials = MqJGet(&d, root, "materials");
    int texture_of_image[64];
    for (int i = 0; i < 64; ++i) texture_of_image[i] = -2; // -2 denenmedi, -1 okunamadi
    for (int i = 0; i < MqJCount(&d, materials) && i < MQ_MATERIALS; ++i) {
        int pbr = MqJGet(&d, MqJAt(&d, materials, i), "pbrMetallicRoughness");
        int f = MqJGet(&d, pbr, "baseColorFactor");
        unsigned color = 0;
        bool textured = MqJGet(&d, pbr, "baseColorTexture") >= 0;
        for (int k = 0; k < 3; ++k) {
            double v = f >= 0 ? MqJNum(&d, MqJAt(&d, f, k), 0.8) : textured ? 1.0 : 0.8;
            int c = (int)(pow(v < 0 ? 0 : v > 1 ? 1 : v, 1 / 2.2) * 255 + 0.5);
            color |= (unsigned)c << (16 - 8 * k);
        }
        m->material_texture[i] = -1;
        int tex = (int)MqJNum(&d, MqJGet(&d, MqJGet(&d, pbr, "baseColorTexture"), "index"), -1);
        int image = (int)MqJNum(&d, MqJGet(&d, MqJAt(&d, MqJGet(&d, root, "textures"), tex), "source"), -1);
        if (tex >= 0 && image >= 0 && image < 64) {
            if (texture_of_image[image] == -2) {
                texture_of_image[image] = -1;
                int view = MqJAt(&d, MqJGet(&d, root, "bufferViews"),
                                 (int)MqJNum(&d, MqJGet(&d, MqJAt(&d, MqJGet(&d, root, "images"), image), "bufferView"), -1));
                size_t offset = (size_t)MqJNum(&d, MqJGet(&d, view, "byteOffset"), 0);
                size_t length = (size_t)MqJNum(&d, MqJGet(&d, view, "byteLength"), 0);
                MqTexture* t = &m->textures[m->texture_count];
                if (view >= 0 && length && offset + length <= bin_len && m->texture_count < MQ_TEXTURES &&
                    (t->pixels = MqDecodeImage(bin + offset, length, &t->w, &t->h)) != NULL)
                    texture_of_image[image] = m->texture_count++;
            }
            m->material_texture[i] = texture_of_image[image];
        }
        m->colors[m->color_count++] = color;
    }
    // Derili agin primitifleri.
    int meshes = MqJGet(&d, root, "meshes");
    for (int i = 0; i < m->node_count; ++i) {
        int j = MqJAt(&d, nodes, i);
        if (MqJGet(&d, j, "skin") < 0 || MqJGet(&d, j, "mesh") < 0) continue;
        int prims = MqJGet(&d, MqJAt(&d, meshes, (int)MqJNum(&d, MqJGet(&d, j, "mesh"), 0)), "primitives");
        for (int p = 0; p < MqJCount(&d, prims) && m->prim_count < MQ_PRIMS; ++p) {
            int pj = MqJAt(&d, prims, p), attrs = MqJGet(&d, pj, "attributes");
            MqPrim* pr = &m->prims[m->prim_count];
            MqAccessor pos, nrm, jnt, wgt, idx, uv;
            if (!MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, attrs, "POSITION"), -1), &pos) ||
                !MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, attrs, "JOINTS_0"), -1), &jnt) ||
                !MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, attrs, "WEIGHTS_0"), -1), &wgt) ||
                !MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, pj, "indices"), -1), &idx))
                continue;
            bool has_normal = MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, attrs, "NORMAL"), -1), &nrm);
            pr->count = pos.count;
            pr->index_count = idx.count;
            pr->material = (int)MqJNum(&d, MqJGet(&d, pj, "material"), 0);
            pr->pos = MqAccessorAll(&pos);
            pr->nrm = has_normal ? MqAccessorAll(&nrm) : calloc((size_t)pos.count * 3, sizeof(float));
            pr->wgt = MqAccessorAll(&wgt);
            if (MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, attrs, "TEXCOORD_0"), -1), &uv) && uv.comps == 2 &&
                uv.count == pos.count)
                pr->uv = MqAccessorAll(&uv);
            pr->jnt = malloc((size_t)pos.count * 4 * sizeof(unsigned short));
            pr->idx = malloc((size_t)idx.count * sizeof(unsigned));
            if (!pr->pos || !pr->nrm || !pr->wgt || !pr->jnt || !pr->idx) continue;
            for (int v = 0; v < pos.count; ++v)
                for (int c = 0; c < 4; ++c) pr->jnt[v * 4 + c] = (unsigned short)MqAccessorFloat(&jnt, v, c);
            for (int v = 0; v < idx.count; ++v) pr->idx[v] = (unsigned)MqAccessorFloat(&idx, v, 0);
            ++m->prim_count;
        }
    }
    // Animasyonlar.
    int anims = MqJGet(&d, root, "animations");
    m->anim_count = MqJCount(&d, anims);
    m->anims = calloc((size_t)m->anim_count + 1, sizeof(MqAnim));
    for (int i = 0; m->anims && i < m->anim_count; ++i) {
        MqAnim* an = &m->anims[i];
        int aj = MqJAt(&d, anims, i), name = MqJGet(&d, aj, "name");
        if (name >= 0)
            sprintf_s(an->name, sizeof(an->name), "%.*s", d.nodes[name].len < 63 ? d.nodes[name].len : 63, d.nodes[name].str);
        int channels = MqJGet(&d, aj, "channels"), samplers = MqJGet(&d, aj, "samplers");
        an->channels = calloc((size_t)MqJCount(&d, channels) + 1, sizeof(MqChannel));
        for (int c = 0; an->channels && c < MqJCount(&d, channels); ++c) {
            int cj = MqJAt(&d, channels, c), target = MqJGet(&d, cj, "target"), path = MqJGet(&d, target, "path");
            int sj = MqJAt(&d, samplers, (int)MqJNum(&d, MqJGet(&d, cj, "sampler"), -1));
            MqChannel* ch = &an->channels[an->channel_count];
            ch->node = (int)MqJNum(&d, MqJGet(&d, target, "node"), -1);
            ch->path = MqJIs(&d, path, "translation") ? 0 : MqJIs(&d, path, "rotation") ? 1 : MqJIs(&d, path, "scale") ? 2 : -1;
            MqAccessor in, out;
            if (ch->node < 0 || ch->node >= m->node_count || ch->path < 0 || sj < 0 ||
                !MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, sj, "input"), -1), &in) ||
                !MqAccess(&d, root, bin, bin_len, (int)MqJNum(&d, MqJGet(&d, sj, "output"), -1), &out))
                continue;
            bool cubic = MqJIs(&d, MqJGet(&d, sj, "interpolation"), "CUBICSPLINE");
            ch->step = MqJIs(&d, MqJGet(&d, sj, "interpolation"), "STEP");
            ch->count = in.count;
            ch->comps = ch->path == 1 ? 4 : 3;
            ch->times = MqAccessorAll(&in);
            ch->values = malloc((size_t)in.count * ch->comps * sizeof(float));
            if (!ch->times || !ch->values) continue;
            for (int k = 0; k < in.count; ++k) // kubik egride yalniz deger (teget atlanir)
                for (int q = 0; q < ch->comps; ++q)
                    ch->values[k * ch->comps + q] = MqAccessorFloat(&out, cubic ? k * 3 + 1 : k, q);
            if (in.count && ch->times[in.count - 1] > an->duration) an->duration = ch->times[in.count - 1];
            ++an->channel_count;
        }
    }
    free(d.nodes);
    if (!m->prim_count) return MqFail(m, "derili ag yok");
    return true;
}
static int MqFindAnim(const MqModel* m, const char* name) {
    for (int i = 0; i < m->anim_count; ++i)
        if (!_stricmp(m->anims[i].name, name)) return i;
    return -1;
}
static int MqFindJoint(const MqModel* m, const char* name) {
    size_t n = strlen(name);
    for (int k = 0; k < m->joint_count; ++k) // buyuk/kucuk harf farksiz (foot.L, Foot.L)
        for (const char* s = m->nodes[m->joints[k]].name; *s; ++s)
            if (!_strnicmp(s, name, n)) return k;
    return -1;
}

// --- Poz ve deri ------------------------------------------------------------------------------------------------------------
typedef struct {
    float t[3], r[4], s[3];
} MqLocal;
static void MqSample(const MqChannel* ch, float time, float* out) {
    int n = ch->count, c = ch->comps;
    if (time <= ch->times[0] || n == 1) {
        memcpy(out, ch->values, (size_t)c * sizeof(float));
        return;
    }
    if (time >= ch->times[n - 1]) {
        memcpy(out, ch->values + (size_t)(n - 1) * c, (size_t)c * sizeof(float));
        return;
    }
    int k = 0;
    while (k + 1 < n && ch->times[k + 1] < time) ++k;
    const float *a = ch->values + (size_t)k * c, *b = ch->values + (size_t)(k + 1) * c;
    float span = ch->times[k + 1] - ch->times[k], u = span > 0 ? (time - ch->times[k]) / span : 0;
    if (ch->step) u = 0;
    if (c == 4) { // slerp (en kisa yol)
        float dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3], sign = dot < 0 ? -1.0f : 1.0f;
        dot *= sign;
        float wa = 1 - u, wb = u;
        if (dot < 0.9995f) {
            float th = acosf(dot), sn = sinf(th);
            wa = sinf((1 - u) * th) / sn;
            wb = sinf(u * th) / sn;
        }
        float len = 0;
        for (int q = 0; q < 4; ++q) out[q] = a[q] * wa + b[q] * wb * sign, len += out[q] * out[q];
        len = sqrtf(len);
        for (int q = 0; q < 4 && len > 0; ++q) out[q] /= len;
    } else
        for (int q = 0; q < c; ++q) out[q] = a[q] + (b[q] - a[q]) * u;
}
static void MqGlobal(const MqModel* m, const MqLocal* local, int node, const float* parent, float* globals) {
    MqMat l;
    const MqNode* n = &m->nodes[node];
    if (n->matrix)
        memcpy(l, n->m, sizeof(l));
    else
        MqMatTRS(local[node].t, local[node].r, local[node].s, l);
    MqMatMul(parent, l, globals + (size_t)node * 16);
    for (int k = 0; k < n->child_count; ++k) MqGlobal(m, local, n->children[k], globals + (size_t)node * 16, globals);
}
// Animasyonun time anindaki eklem matrisleri (joint_mats: joint_count x 16) ve dugumlerin dunya matrisleri.
static void MqPose(const MqModel* m, int anim, float time, float* joint_mats, float* globals) {
    MqLocal* local = malloc((size_t)m->node_count * sizeof(MqLocal));
    if (!local) return;
    for (int i = 0; i < m->node_count; ++i) {
        memcpy(local[i].t, m->nodes[i].t, sizeof(local[i].t));
        memcpy(local[i].r, m->nodes[i].r, sizeof(local[i].r));
        memcpy(local[i].s, m->nodes[i].s, sizeof(local[i].s));
    }
    if (anim >= 0)
        for (int c = 0; c < m->anims[anim].channel_count; ++c) {
            const MqChannel* ch = &m->anims[anim].channels[c];
            float v[4];
            if (!ch->count) continue;
            MqSample(ch, time, v);
            memcpy(ch->path == 0   ? local[ch->node].t
                   : ch->path == 1 ? local[ch->node].r
                                   : local[ch->node].s,
                   v, (size_t)ch->comps * sizeof(float));
        }
    MqMat id;
    MqMatIdentity(id);
    for (int r = 0; r < m->root_count; ++r) MqGlobal(m, local, m->roots[r], id, globals);
    for (int k = 0; k < m->joint_count; ++k)
        MqMatMul(globals + (size_t)m->joints[k] * 16, m->inverse_bind[k], joint_mats + k * 16);
    free(local);
}
// Derili konum ve normal (dunya).
static void MqSkin(const MqPrim* p, const float* joint_mats, int joint_count, float* pos, float* nrm) {
    for (int v = 0; v < p->count; ++v) {
        float x = p->pos[v * 3], y = p->pos[v * 3 + 1], z = p->pos[v * 3 + 2];
        float nx = p->nrm[v * 3], ny = p->nrm[v * 3 + 1], nz = p->nrm[v * 3 + 2];
        float o[3] = {0}, n[3] = {0};
        for (int c = 0; c < 4; ++c) {
            float w = p->wgt[v * 4 + c];
            int j = p->jnt[v * 4 + c];
            if (w <= 0 || j >= joint_count) continue;
            const float* M = joint_mats + j * 16;
            o[0] += w * (M[0] * x + M[4] * y + M[8] * z + M[12]);
            o[1] += w * (M[1] * x + M[5] * y + M[9] * z + M[13]);
            o[2] += w * (M[2] * x + M[6] * y + M[10] * z + M[14]);
            n[0] += w * (M[0] * nx + M[4] * ny + M[8] * nz);
            n[1] += w * (M[1] * nx + M[5] * ny + M[9] * nz);
            n[2] += w * (M[2] * nx + M[6] * ny + M[10] * nz);
        }
        float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (len > 0) n[0] /= len, n[1] /= len, n[2] /= len;
        memcpy(pos + v * 3, o, sizeof(o));
        memcpy(nrm + v * 3, n, sizeof(n));
    }
}

// --- Cizim --------------------------------------------------------------------------------------------------------------
typedef struct {
    int height; // karakter boyu (piksel)
    int dirs; // 4 ya da 8
    int fps;
    float pitch; // derece: ustten bakis
    bool gray; // malzeme rengi yerine gri tonlar
} MqStyle;
enum { MQ_SS = 4 }; // ust ornekleme
// Yon acilari (derece): motorun satir sirasi asagi, sol, sag, yukari, sol-asagi, sag-asagi, sol-yukari, sag-yukari.
static const float mq_yaw[8] = {0, -90, 90, 180, -45, 45, -135, 135};
typedef struct {
    float x, y, z, nx, ny, nz; // ekran: x saga, y yukari (birim: metre), z kameraya dogru
} MqView;
static void MqProject(const float* p, const float* n, float yaw, float pitch, MqView* v) {
    float a = yaw * 3.14159265f / 180, b = pitch * 3.14159265f / 180, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
    float x = p[0] * ca + p[2] * sa, z = -p[0] * sa + p[2] * ca, y = p[1];
    float nx = n[0] * ca + n[2] * sa, nz = -n[0] * sa + n[2] * ca, ny = n[1];
    v->x = x;
    v->y = y * cb - z * sb;
    v->z = y * sb + z * cb;
    v->nx = nx;
    v->ny = ny * cb - nz * sb;
    v->nz = ny * sb + nz * cb;
}
// Ekrandaki sinirlar (metre): butun karelerin en genis yeri hucre olcusunu belirler.
typedef struct {
    float left, right, top, bottom;
} MqBounds;
static void MqGrow(MqBounds* b, const MqView* v) {
    if (v->x < b->left) b->left = v->x;
    if (v->x > b->right) b->right = v->x;
    if (v->y > b->top) b->top = v->y;
    if (v->y < b->bottom) b->bottom = v->y;
}
// Bir kareyi cizer: cell (w x h, BGRA), ayak (0,0) -> (ox, oy). ppm: metre basina piksel.
static void MqRender(const MqModel* m, float* const* pos, float* const* nrm, float yaw, const MqStyle* st, float ppm, int ox,
                     int oy, unsigned* cell, int w, int h, int stride) {
    int W = w * MQ_SS, H = h * MQ_SS;
    float* depth = malloc((size_t)W * H * sizeof(float));
    unsigned* col = calloc((size_t)W * H, 4); // alt ornek rengi (ust bayt 0: bos)
    if (!depth || !col) {
        free(depth);
        free(col);
        return;
    }
    for (int i = 0; i < W * H; ++i) depth[i] = -1e30f;
    const float L[3] = {-0.45f, 0.72f, 0.53f}; // isik: sol-ust-on
    static const float shade[3] = {1.0f, 0.78f, 0.56f};
    for (int p = 0; p < m->prim_count; ++p) {
        const MqPrim* pr = &m->prims[p];
        MqView* v = malloc((size_t)pr->count * sizeof(MqView));
        if (!v) continue;
        for (int k = 0; k < pr->count; ++k) MqProject(pos[p] + k * 3, nrm[p] + k * 3, yaw, st->pitch, &v[k]);
        int mat = pr->material < 0 || pr->material >= MQ_MATERIALS ? 0 : pr->material;
        unsigned factor = st->gray ? (mat ? 0x6E7380u : 0xC9CDD4u) : mat < m->color_count ? m->colors[mat] : 0xBBBBBBu;
        const MqTexture* tex =
            !st->gray && pr->uv && m->material_texture[mat] >= 0 ? &m->textures[m->material_texture[mat]] : NULL;
        for (int t = 0; t + 2 < pr->index_count; t += 3) {
            const MqView *a = &v[pr->idx[t]], *b = &v[pr->idx[t + 1]], *c = &v[pr->idx[t + 2]];
            float ax = (ox + a->x * ppm) * MQ_SS, ay = (oy - a->y * ppm) * MQ_SS, bx = (ox + b->x * ppm) * MQ_SS,
                  by = (oy - b->y * ppm) * MQ_SS, cx = (ox + c->x * ppm) * MQ_SS, cy = (oy - c->y * ppm) * MQ_SS;
            float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            if (fabsf(area) < 1e-6f) continue; // iki yuzlu: iki yon de cizilir
            int x0 = (int)floorf(fminf(ax, fminf(bx, cx))), x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
            int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            if (x1 > W - 1) x1 = W - 1;
            if (y1 > H - 1) y1 = H - 1;
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    float px = (float)x + 0.5f, py = (float)y + 0.5f;
                    float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                    float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                    float w2 = 1 - w0 - w1;
                    if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                    float z = a->z * w0 + b->z * w1 + c->z * w2;
                    int at = y * W + x;
                    if (z <= depth[at]) continue;
                    depth[at] = z;
                    float nx = a->nx * w0 + b->nx * w1 + c->nx * w2, ny = a->ny * w0 + b->ny * w1 + c->ny * w2,
                          nz = a->nz * w0 + b->nz * w1 + c->nz * w2;
                    float len = sqrtf(nx * nx + ny * ny + nz * nz);
                    if (len > 0) nx /= len, ny /= len, nz /= len;
                    if (nz < 0) nx = -nx, ny = -ny, nz = -nz; // arka yuz: kameraya cevir
                    float l = nx * L[0] + ny * L[1] + nz * L[2];
                    int band = l > 0.55f ? 0 : l > 0.12f ? 1 : 2;
                    unsigned base = factor;
                    if (tex) { // en yakin teksel (glTF: v asagi), sarmal
                        const float *ua = pr->uv + pr->idx[t] * 2, *ub = pr->uv + pr->idx[t + 1] * 2,
                                    *uc = pr->uv + pr->idx[t + 2] * 2;
                        float u = ua[0] * w0 + ub[0] * w1 + uc[0] * w2, vv = ua[1] * w0 + ub[1] * w1 + uc[1] * w2;
                        int tx = (int)floorf((u - floorf(u)) * (float)tex->w),
                            ty = (int)floorf((vv - floorf(vv)) * (float)tex->h);
                        if (tx >= tex->w) tx = tex->w - 1;
                        if (ty >= tex->h) ty = tex->h - 1;
                        unsigned texel = tex->pixels[(size_t)ty * tex->w + tx];
                        base = 0;
                        for (int q = 0; q < 3; ++q)
                            base |= ((((texel >> (8 * q)) & 255) * ((factor >> (8 * q)) & 255) + 127) / 255) << (8 * q);
                    }
                    unsigned shaded = 0;
                    for (int q = 0; q < 3; ++q) {
                        float lit = (float)((base >> (8 * q)) & 255) * shade[band];
                        shaded |= (unsigned)(lit > 255 ? 255 : lit) << (8 * q);
                    }
                    col[at] = shaded | 0xFF000000u;
                }
        }
        free(v);
    }
    // Asagi ornekleme: kapsam yariyi gecerse dolu; renk alt orneklerde en cok gecen renk (tonlar karismaz, piksel net).
    unsigned char* solid = calloc((size_t)w * h, 1);
    for (int y = 0; solid && y < h; ++y)
        for (int x = 0; x < w; ++x) {
            unsigned seen[MQ_SS * MQ_SS];
            int votes[MQ_SS * MQ_SS] = {0}, kinds = 0, covered = 0;
            for (int sy = 0; sy < MQ_SS; ++sy)
                for (int sx = 0; sx < MQ_SS; ++sx) {
                    unsigned c = col[(y * MQ_SS + sy) * W + x * MQ_SS + sx];
                    if (!c) continue;
                    ++covered;
                    int k = 0;
                    while (k < kinds && seen[k] != c) ++k;
                    if (k == kinds) seen[kinds++] = c;
                    ++votes[k];
                }
            if (covered * 2 < MQ_SS * MQ_SS) continue;
            int best = 0;
            for (int k = 1; k < kinds; ++k)
                if (votes[k] > votes[best]) best = k;
            cell[y * stride + x] = seen[best];
            solid[y * w + x] = 1;
        }
    // Dis cizgi: dolu komsusu olan bos piksel.
    for (int y = 0; solid && y < h; ++y)
        for (int x = 0; x < w; ++x) {
            if (solid[y * w + x]) continue;
            bool edge = (x > 0 && solid[y * w + x - 1]) || (x + 1 < w && solid[y * w + x + 1]) ||
                        (y > 0 && solid[(y - 1) * w + x]) || (y + 1 < h && solid[(y + 1) * w + x]);
            if (edge) cell[y * stride + x] = 0xFF1B1D24u;
        }
    free(solid);
    free(depth);
    free(col);
}

// --- Sayfa ------------------------------------------------------------------------------------------------------------------
typedef struct {
    char state[24]; // motor durumu ya da ozel klip adi
    char anim[64];
    bool loop;
} MqClip;
static const MqClip mq_default_clips[] = {
    {"idle", "Idle_Loop", true},
    {"walk", "Walk_Loop", true},
    {"run", "Jog_Fwd_Loop", true},
    {"attack", "Punch_Jab", false},
    {"hurt", "Hit_Chest", false},
    {"death", "Death01", false},
    {"dodge", "Roll", false},
    {"pickup", "PickUp_Table", false},
    {"open", "Interact", false},
    {"talk", "Idle_Talking_Loop", true},
    {"fall", "Jump_Loop", true},
    {"otur", "Sitting_Idle_Loop", true},
    {"comel", "Crouch_Idle_Loop", true},
    {"comel_yuru", "Crouch_Fwd_Loop", true},
    {"it", "Push_Loop", true},
    {"kilic", "Sword_Attack", false},
};
typedef struct {
    unsigned* pixels;
    int width, height, cell_w, cell_h, columns;
    int frames[64], fps[64];
    char text[16384]; // .animag
} MqSheet;
// Kliplerin kare sayisi: loop klibinde son kare ilkine esit oldugu icin atlanir; en cok 64 kare (gerekirse fps duser).
static int MqFrames(const MqAnim* a, int fps, bool loop, int* used_fps) {
    int f = fps;
    for (;;) {
        int n = (int)floorf(a->duration * (float)f + (loop ? 0.0f : 1.0f) + 0.5f);
        if (n < 1) n = 1;
        if (n <= 64 || f <= 2) {
            *used_fps = f;
            return n > 64 ? 64 : n;
        }
        --f;
    }
}
static bool MqBake(const MqModel* m, const MqClip* clips, int clip_count, const MqStyle* st, const char* image_ref,
                   MqSheet* out) {
    memset(out, 0, sizeof(*out));
    int anims[64];
    for (int c = 0; c < clip_count; ++c) {
        anims[c] = MqFindAnim(m, clips[c].anim);
        if (anims[c] < 0) {
            sprintf_s(out->text, sizeof(out->text), "animasyon yok: %s", clips[c].anim);
            return false;
        }
        out->frames[c] = MqFrames(&m->anims[anims[c]], st->fps, clips[c].loop, &out->fps[c]);
    }
    float* joints = malloc((size_t)m->joint_count * 16 * sizeof(float));
    float* globals = malloc((size_t)m->node_count * 16 * sizeof(float));
    float *pos[MQ_PRIMS] = {0}, *nrm[MQ_PRIMS] = {0};
    bool ok = joints && globals;
    for (int p = 0; ok && p < m->prim_count; ++p) {
        pos[p] = malloc((size_t)m->prims[p].count * 3 * sizeof(float));
        nrm[p] = malloc((size_t)m->prims[p].count * 3 * sizeof(float));
        ok = pos[p] && nrm[p];
    }
    // Olcek: bekleme klibinin ilk karesindeki boy (ya da dinlenme pozu) = st->height piksel.
    int idle = MqFindAnim(m, clips[0].anim);
    float top = 0;
    if (ok) {
        MqPose(m, idle, 0, joints, globals);
        for (int p = 0; p < m->prim_count; ++p) {
            MqSkin(&m->prims[p], joints, m->joint_count, pos[p], nrm[p]);
            for (int k = 0; k < m->prims[p].count; ++k) top = fmaxf(top, pos[p][k * 3 + 1]);
        }
    }
    float ppm = top > 0 ? (float)st->height / (top * cosf(st->pitch * 3.14159265f / 180)) : 1;
    // Hucre: butun karelerin ve yonlerin siniri.
    MqBounds b = {0, 0, 0, 0};
    for (int c = 0; ok && c < clip_count; ++c)
        for (int f = 0; f < out->frames[c]; ++f) {
            MqPose(m, anims[c], (float)f / (float)out->fps[c], joints, globals);
            for (int p = 0; p < m->prim_count; ++p) {
                MqSkin(&m->prims[p], joints, m->joint_count, pos[p], nrm[p]);
                for (int k = 0; k < m->prims[p].count; ++k)
                    for (int d = 0; d < st->dirs; ++d) {
                        MqView v;
                        MqProject(pos[p] + k * 3, nrm[p] + k * 3, mq_yaw[d], st->pitch, &v);
                        MqGrow(&b, &v);
                    }
            }
        }
    float half = fmaxf(-b.left, b.right);
    out->cell_w = 2 * (int)ceilf(half * ppm) + 4;
    int above = (int)ceilf(b.top * ppm) + 2, below = (int)ceilf(fmaxf(0, -b.bottom) * ppm) + 1;
    out->cell_h = above + below;
    out->columns = 1;
    for (int c = 0; c < clip_count; ++c)
        if (out->frames[c] > out->columns) out->columns = out->frames[c];
    out->width = out->cell_w * out->columns;
    out->height = out->cell_h * st->dirs * clip_count;
    if (ok && (out->width > 8192 || out->height > 8192 || out->cell_w > 2048 || out->cell_h > 2048)) {
        sprintf_s(out->text, sizeof(out->text), "sayfa cok buyuk (%dx%d): boyu ya da klip sayisini azalt", out->width,
                  out->height);
        ok = false;
    }
    if (ok) out->pixels = calloc((size_t)out->width * out->height, 4);
    ok = ok && out->pixels;
    // .animag
    size_t at = 0;
    if (ok)
        at += (size_t)sprintf_s(
            out->text, sizeof(out->text),
            "MAG_ANIM 1\n# 3B mankenden pisirildi (tools/mannequin_bake.c): boy %d px, %d yon, ustten %.0f derece.\n"
            "# Satirlar: her klip %d satir (asagi, sol, sag, yukari%s).\nsheet %s %d %d\ndirections %d\n",
            st->height, st->dirs, st->pitch, st->dirs, st->dirs == 8 ? ", sol-asagi, sag-asagi, sol-yukari, sag-yukari" : "",
            image_ref, out->cell_w, out->cell_h, st->dirs);
    int foot_l = MqFindJoint(m, "foot.L"), foot_r = MqFindJoint(m, "foot.R");
    for (int c = 0; ok && c < clip_count; ++c) {
        float low[64][2] = {{0}};
        for (int f = 0; f < out->frames[c]; ++f) {
            MqPose(m, anims[c], (float)f / (float)out->fps[c], joints, globals);
            for (int p = 0; p < m->prim_count; ++p) MqSkin(&m->prims[p], joints, m->joint_count, pos[p], nrm[p]);
            for (int k = 0; k < 2; ++k) {
                int j = k ? foot_r : foot_l;
                low[f][k] = j >= 0 ? globals[(size_t)m->joints[j] * 16 + 13] : 0;
            }
            for (int d = 0; d < st->dirs; ++d) {
                int row = c * st->dirs + d;
                unsigned* cell = out->pixels + (size_t)row * out->cell_h * out->width + (size_t)f * out->cell_w;
                MqRender(m, pos, nrm, mq_yaw[d], st, ppm, out->cell_w / 2, above, cell, out->cell_w, out->cell_h, out->width);
            }
        }
        at += (size_t)sprintf_s(out->text + at, sizeof(out->text) - at, "clip %s %d 0 %d %d %s\n", clips[c].state, c * st->dirs,
                                out->frames[c], out->fps[c], clips[c].loop ? "loop" : "once");
        // Ayak olaylari (yurume/kosu): ayagin en alcak oldugu kare (0 sol, 1 sag).
        if ((!strcmp(clips[c].state, "walk") || !strcmp(clips[c].state, "run")) && foot_l >= 0 && foot_r >= 0 &&
            out->frames[c] >= 4)
            for (int k = 0; k < 2; ++k) {
                int best = 0;
                for (int f = 1; f < out->frames[c]; ++f)
                    if (low[f][k] < low[best][k]) best = f;
                at += (size_t)sprintf_s(out->text + at, sizeof(out->text) - at, "event %s %d %d\n", clips[c].state, best, k);
            }
    }
    free(joints);
    free(globals);
    for (int p = 0; p < MQ_PRIMS; ++p) free(pos[p]), free(nrm[p]);
    return ok;
}

// PNG (WIC, alfa korunur).
static bool MqSavePng(const wchar_t* path, const unsigned* pixels, int width, int height) {
    IWICImagingFactory* f = NULL;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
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

#ifndef MQ_NO_MAIN
static unsigned char* MqReadAll(const char* path, size_t* size) {
    FILE* f = NULL;
    if (fopen_s(&f, path, "rb") || !f) return NULL;
    _fseeki64(f, 0, SEEK_END);
    long long n = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    unsigned char* data = n > 0 && n < (1ll << 30) ? malloc((size_t)n) : NULL;
    if (data && fread(data, 1, (size_t)n, f) != (size_t)n) free(data), data = NULL;
    fclose(f);
    *size = (size_t)n;
    return data;
}
int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(
            stderr,
            "kullanim: mannequin_bake manken.glb cikti_klasoru ad [--height 48] [--dirs 4|8] [--fps 12] [--pitch 25] [--gray] "
            "[--clip durum=Animasyon[:loop|once]] ... [--list]\n");
        return 2;
    }
    MqStyle st = {48, 4, 12, 25, false};
    static MqClip clips[64];
    int clip_count = 0;
    bool list = false;
    static char preview_clips[256];
    int preview_cols = 12, preview_scale = 3;
    for (int i = 4; i < argc; ++i) {
        if (!strcmp(argv[i], "--height") && i + 1 < argc)
            st.height = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dirs") && i + 1 < argc)
            st.dirs = atoi(argv[++i]) == 8 ? 8 : 4;
        else if (!strcmp(argv[i], "--fps") && i + 1 < argc)
            st.fps = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--pitch") && i + 1 < argc)
            st.pitch = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--gray"))
            st.gray = true;
        else if (!strcmp(argv[i], "--list"))
            list = true;
        else if (!strcmp(argv[i], "--preview") && i + 1 < argc)
            strcpy_s(preview_clips, sizeof(preview_clips), argv[++i]);
        else if (!strcmp(argv[i], "--preview-cols") && i + 1 < argc)
            preview_cols = atoi(argv[++i]) < 1 ? 1 : atoi(argv[i]) > 64 ? 64 : atoi(argv[i]);
        else if (!strcmp(argv[i], "--preview-scale") && i + 1 < argc)
            preview_scale = atoi(argv[++i]) < 1 ? 1 : atoi(argv[i]) > 8 ? 8 : atoi(argv[i]);
        else if (!strcmp(argv[i], "--clip") && i + 1 < argc && clip_count < 64) {
            MqClip* c = &clips[clip_count];
            char spec[160];
            strcpy_s(spec, sizeof(spec), argv[++i]);
            char* eq = strchr(spec, '=');
            if (!eq) continue;
            *eq = 0;
            char* colon = strchr(eq + 1, ':');
            c->loop = true;
            if (colon) *colon = 0, c->loop = strcmp(colon + 1, "once") != 0;
            strcpy_s(c->state, sizeof(c->state), spec);
            strcpy_s(c->anim, sizeof(c->anim), eq + 1);
            ++clip_count;
        }
    }
    if (st.height < 8 || st.height > 512 || st.fps < 1 || st.fps > 60) {
        fprintf(stderr, "boy 8..512, fps 1..60\n");
        return 2;
    }
    size_t size = 0;
    unsigned char* data = MqReadAll(argv[1], &size);
    static MqModel model;
    if (!data || !MqLoadGlb(data, size, &model)) {
        fprintf(stderr, "okunamadi: %s (%s)\n", argv[1], model.error);
        return 1;
    }
    if (list) {
        for (int i = 0; i < model.anim_count; ++i) printf("%-32s %.2f sn\n", model.anims[i].name, model.anims[i].duration);
        return 0;
    }
    if (!clip_count)
        for (size_t i = 0; i < sizeof(mq_default_clips) / sizeof(mq_default_clips[0]); ++i)
            if (MqFindAnim(&model, mq_default_clips[i].anim) >= 0) clips[clip_count++] = mq_default_clips[i];
    char ref[96];
    sprintf_s(ref, sizeof(ref), "@image.%s", argv[3]);
    static MqSheet sheet;
    if (!MqBake(&model, clips, clip_count, &st, ref, &sheet)) {
        fprintf(stderr, "pisirilemedi: %s\n", sheet.text);
        return 1;
    }
    wchar_t png[1024];
    char animag[1024];
    swprintf_s(png, 1024, L"%hs\\%hs.png", argv[2], argv[3]);
    sprintf_s(animag, sizeof(animag), "%s\\%s.animag", argv[2], argv[3]);
    FILE* f = NULL;
    if (!MqSavePng(png, sheet.pixels, sheet.width, sheet.height) || fopen_s(&f, animag, "wb") || !f) {
        fprintf(stderr, "yazilamadi: %s\n", argv[2]);
        return 1;
    }
    fputs(sheet.text, f);
    fclose(f);
    if (preview_clips[0]) { // gozle bakmak icin: secili kliplerin yonleri, her kare k kat, gri zemin
        int k = preview_scale, rows = 0, pick[16], n = 0, cols = preview_cols;
        char copy[256];
        strcpy_s(copy, sizeof(copy), preview_clips);
        char* ctx = NULL;
        for (char* t = strtok_s(copy, ",", &ctx); t && n < 16; t = strtok_s(NULL, ",", &ctx))
            for (int c = 0; c < clip_count; ++c)
                if (!strcmp(clips[c].state, t)) pick[n++] = c;
        rows = n * st.dirs;
        int pw = sheet.cell_w * cols * k, ph = sheet.cell_h * rows * k;
        unsigned* pv = malloc((size_t)pw * ph * 4);
        if (pv && rows) {
            for (int i = 0; i < pw * ph; ++i) pv[i] = ((i % pw / (8 * k) + i / pw / (8 * k)) & 1) ? 0xFF3A3F47u : 0xFF353A41u;
            for (int r = 0; r < rows; ++r)
                for (int fcol = 0; fcol < cols; ++fcol) {
                    int c = pick[r / st.dirs], d = r % st.dirs, frame = fcol * sheet.frames[c] / cols;
                    const unsigned* src =
                        sheet.pixels + (size_t)((c * st.dirs + d) * sheet.cell_h) * sheet.width + (size_t)frame * sheet.cell_w;
                    for (int y = 0; y < sheet.cell_h * k; ++y)
                        for (int x = 0; x < sheet.cell_w * k; ++x) {
                            unsigned p = src[(y / k) * sheet.width + x / k];
                            if (p >> 24) pv[(size_t)(r * sheet.cell_h * k + y) * pw + fcol * sheet.cell_w * k + x] = p;
                        }
                }
            wchar_t ppath[1024];
            swprintf_s(ppath, 1024, L"%hs\\%hs_onizleme.png", argv[2], argv[3]);
            MqSavePng(ppath, pv, pw, ph);
        }
        free(pv);
    }
    printf("%d klip, hucre %dx%d, sayfa %dx%d -> %ls, %s\n", clip_count, sheet.cell_w, sheet.cell_h, sheet.width, sheet.height,
           png, animag);
    return 0;
}
#endif
