// Yazi tipleri (Asama 21.1): kullanici istedigi fontu ekler. Icerik turu 'font' (project.mag: font font.ad fonts/ad.mag).
// Tanim dosyasi (MAG_FONT 1): TTF/OTF ('file' + 'size'; third_party/stb_truetype.h v1.26, kamu mali) ya da resimden font
// ('image' + 'cell' + 'chars'). Yedek zinciri ('fallback'): eksik harf yedekten, en sonda yerlesik 5x7 'pixel' font (indeks 0).
// Olcum (ilerleme, kerning, satir yuksekligi) yalniz font verisinden gelir: ekransiz ve cizimli calisma ayni duzeni verir.
#pragma warning(push, 0)
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../../third_party/stb_truetype.h"
#pragma warning(pop)
enum { MAG_FONT_LIMIT = 16, MAG_FONT_CACHE = 2048, MAG_FONT_CHARS = 512, MAG_FONT_BYTES = 32 * 1024 * 1024 };
typedef struct {
    u32 code;
    int px, w, h, xoff, yoff;
    u8* alpha;
} MagFontGlyph;
typedef struct {
    bool ttf, ok, loading, luma;
    char name[64], path[256], image_ref[64], fallback_ref[64], license[96];
    int size, line, ascent, fallback, image, cell_w, cell_h, advance, chars;
    f32 scale;
    u8* data;
    stbtt_fontinfo info;
    u32 map[MAG_FONT_CHARS];
    MagFontGlyph cache[MAG_FONT_CACHE]; // acik adresli tablo (code 0 bos); dolunca bosaltilir (binlerce harfli diller)
    int cached;
} MagFont;
static MagFont mag_fonts[MAG_FONT_LIMIT];
static int mag_font_count = 1; // 0: yerlesik 5x7 'pixel'
static char mag_font_error[256];
static const char* MagFontError(void) {
    return mag_font_error;
}
static bool MagFontFail(const char* file, int line, const char* reason) {
    sprintf_s(mag_font_error, sizeof(mag_font_error), "FONT %.100s:%d / %.120s", file ? file : "", line, reason);
    return false;
}
static void MagFontForget(MagFont* f) {
    for (int g = 0; g < MAG_FONT_CACHE && f->cached; ++g)
        if (f->cache[g].code) STBTT_free(f->cache[g].alpha, NULL);
    memset(f->cache, 0, sizeof(f->cache));
    f->cached = 0;
}
static void MagFontFree(void) {
    for (int i = 1; i < mag_font_count; ++i) {
        free(mag_fonts[i].data);
        MagFontForget(&mag_fonts[i]);
    }
    mag_font_count = 1;
}
// Proje degisince (Project) fontlar yeniden yuklenir; tablo yalniz eklenir, indeksler oturum icinde sabit.
static void MagFontsReset(void) {
    MagFontFree();
    memset(&mag_fonts, 0, sizeof(mag_fonts));
    mag_font_error[0] = 0;
}
static bool MagFontReadFile(const char* file, u8** data, size_t* size) {
    wchar_t path[1024], relative[256];
    *data = NULL;
    *size = 0;
    if (!file || !file[0] || strlen(file) >= 256 || strstr(file, "..") || strchr(file, ':') ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, file, -1, relative, 256))
        return false;
    DWORD n = MagExeFile(path, 1024);
    if (!n || n >= 1024) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"data\\") || wcscat_s(path, 1024, relative)) return false;
#ifdef MAG_EDITOR
    if (!MagEditorAssetPath(file, path, 1024)) return false;
#endif
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    bool ok = fseek(f, 0, SEEK_END) == 0;
    long length = ok ? ftell(f) : -1;
    if (length < 12 || length > MAG_FONT_BYTES) {
        fclose(f);
        return false;
    }
    rewind(f);
    *data = malloc((size_t)length);
    ok = *data && fread(*data, 1, (size_t)length, f) == (size_t)length;
    fclose(f);
    if (!ok) {
        free(*data);
        *data = NULL;
        return false;
    }
    *size = (size_t)length;
    return true;
}
static bool MagFontNumber(const char* text, int min, int max, int* out) {
    char* end = NULL;
    long v = strtol(text, &end, 10);
    if (!text[0] || !end || *end || v < min || v > max) return false;
    *out = (int)v;
    return true;
}
// Tanim dosyasini ayristirir (dosya yuklenmez). Anahtarlar: file, image, size, line, cell, chars, advance, fallback, license.
static bool MagFontParse(char* text, const char* file, MagFont* f) {
    bool header = false, has_file = false, has_image = false, has_cell = false;
    int line = 0;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(row);
        while (n && (row[n - 1] == '\r')) row[--n] = 0;
        if (!n || row[0] == '#') continue;
        if (!header) {
            if (strcmp(row, "MAG_FONT 1")) return MagFontFail(file, line, "expected MAG_FONT 1");
            header = true;
            continue;
        }
        char* value = strchr(row, ' ');
        if (!value) return MagFontFail(file, line, "expected key and value");
        *value++ = 0;
        if (!strcmp(row, "file")) {
            const char* e = strrchr(value, '.');
            if (has_file || !e || (_stricmp(e, ".ttf") && _stricmp(e, ".otf")) || strlen(value) >= sizeof(f->path))
                return MagFontFail(file, line, "file: one .ttf/.otf path under data");
            strcpy_s(f->path, sizeof(f->path), value);
            has_file = f->ttf = true;
        } else if (!strcmp(row, "image")) {
            if (has_image || value[0] != '@' || strlen(value) >= sizeof(f->image_ref))
                return MagFontFail(file, line, "image: @image.x");
            strcpy_s(f->image_ref, sizeof(f->image_ref), value);
            has_image = true;
        } else if (!strcmp(row, "size")) {
            if (!MagFontNumber(value, 4, 200, &f->size)) return MagFontFail(file, line, "size: 4..200 px");
        } else if (!strcmp(row, "line")) {
            if (!MagFontNumber(value, 4, 400, &f->line)) return MagFontFail(file, line, "line: 4..400 px");
        } else if (!strcmp(row, "advance")) {
            if (!MagFontNumber(value, 1, 256, &f->advance)) return MagFontFail(file, line, "advance: 1..256 px");
        } else if (!strcmp(row, "cell")) {
            char* h = strchr(value, ' ');
            if (!h) return MagFontFail(file, line, "cell: width height");
            *h++ = 0;
            if (!MagFontNumber(value, 2, 256, &f->cell_w) || !MagFontNumber(h, 2, 256, &f->cell_h))
                return MagFontFail(file, line, "cell: 2..256 px");
            has_cell = true;
        } else if (!strcmp(row, "chars")) {
            for (size_t at = 0; value[at];) {
                size_t used;
                u32 c = MagUTF8(value + at, strlen(value + at), &used);
                if (!used) break;
                if (c == 0xFFFD) return MagFontFail(file, line, "chars: invalid UTF-8");
                if (f->chars == MAG_FONT_CHARS) return MagFontFail(file, line, "chars: at most 512");
                f->map[f->chars++] = c;
                at += used;
            }
        } else if (!strcmp(row, "fallback")) {
            if (strcmp(value, "pixel") && (value[0] != '@' || strlen(value) >= sizeof(f->fallback_ref)))
                return MagFontFail(file, line, "fallback: @font.x or pixel");
            strcpy_s(f->fallback_ref, sizeof(f->fallback_ref), value);
        } else if (!strcmp(row, "license")) {
            if (strlen(value) >= sizeof(f->license)) return MagFontFail(file, line, "license: too long");
            strcpy_s(f->license, sizeof(f->license), value);
        } else
            return MagFontFail(file, line, "unknown key (file, image, size, line, cell, chars, advance, fallback, license)");
    }
    if (!header) return MagFontFail(file, line, "expected MAG_FONT 1");
    if (has_file == has_image) return MagFontFail(file, line, "exactly one of file (TTF/OTF) or image (bitmap)");
    if (has_file && !f->size) return MagFontFail(file, line, "TTF/OTF needs size");
    if (has_image && (!has_cell || !f->chars)) return MagFontFail(file, line, "bitmap font needs cell and chars");
    return true;
}
static int MagFontFind(const char* ref);
static bool MagFontLoad(MagFont* f, const char* file) {
    if (f->ttf) {
        size_t size;
        if (!MagFontReadFile(f->path, &f->data, &size)) return MagFontFail(file, 0, "cannot read TTF/OTF (max 32 MiB)");
        int offset = stbtt_GetFontOffsetForIndex(f->data, 0);
        if (offset < 0 || !stbtt_InitFont(&f->info, f->data, offset)) return MagFontFail(file, 0, "not a TrueType/OpenType font");
        f->scale = stbtt_ScaleForPixelHeight(&f->info, (float)f->size);
        int ascent, descent, gap;
        stbtt_GetFontVMetrics(&f->info, &ascent, &descent, &gap);
        f->ascent = (int)lroundf((f32)ascent * f->scale);
        if (!f->line) f->line = (int)lroundf((f32)(ascent - descent + gap) * f->scale);
        if (f->line < 4) f->line = 4;
    } else {
        f->image = MagLoadImage(f->image_ref);
        const MagImage* im = MagImageAt(f->image);
        if (!im) return MagFontFail(file, 0, "bitmap font image cannot be loaded");
        int columns = im->width / f->cell_w, rows = im->height / f->cell_h;
        if (columns < 1 || columns * rows < f->chars) return MagFontFail(file, 0, "image grid smaller than chars");
        f->size = f->cell_h;
        if (!f->advance) f->advance = f->cell_w;
        if (!f->line) f->line = f->cell_h + 2;
        f->luma = true;
        for (int i = 0; i < im->width * im->height && f->luma; ++i)
            if ((im->pixels[i] >> 24) != 255) f->luma = false; // saydamlik yoksa (siyah zemin) parlaklik ortudur
    }
    return true;
}
// "@font.x" ya da "font.x" -> indeks (0 pixel); basarisizsa -1 ve hata metni. Basarisiz yukleme de onbellekte kalir.
static int MagFontFind(const char* ref) {
    if (!ref || !ref[0] || !strcmp(ref, "pixel")) return 0;
    const char* id = ref[0] == '@' ? ref + 1 : ref;
    for (int i = 1; i < mag_font_count; ++i)
        if (!strcmp(mag_fonts[i].name, id)) {
            if (mag_fonts[i].loading) {
                MagFontFail(id, 0, "fallback cycle");
                return -1;
            }
            return mag_fonts[i].ok ? i : -1;
        }
    if (mag_font_count == MAG_FONT_LIMIT) {
        MagFontFail(id, 0, "at most 15 fonts");
        return -1;
    }
    int asset = MagFindContent(id);
    if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_FONT) {
        MagFontFail(id, 0, "unknown font content (font font.x fonts/x.mag)");
        return -1;
    }
    int index = mag_font_count++;
    MagFont* f = &mag_fonts[index];
    memset(f, 0, sizeof(*f));
    strcpy_s(f->name, sizeof(f->name), id);
    f->loading = true;
    const char* file = mag_project.entries[asset].file;
    const char* e = strrchr(file, '.');
    bool ok;
    if (e && !_stricmp(e, ".mag")) {
        static char text[8192];
        ok = MagReadDataText(file, text, sizeof(text)) ? MagFontParse(text, file, f)
                                                       : MagFontFail(file, 0, "cannot read font file");
    } else {
        strcpy_s(f->path, sizeof(f->path), file);
        f->ttf = true;
        f->size = 16;
        ok = true;
    } // dogrudan .ttf/.otf: 16 px
    ok = ok && MagFontLoad(f, file);
    if (ok && f->fallback_ref[0]) {
        int fb = MagFontFind(f->fallback_ref);
        if (fb < 0)
            ok = false;
        else
            f->fallback = fb;
    }
    f->loading = false;
    f->ok = ok;
    return ok ? index : -1;
}
static bool MagPixelHas(u32 c) { // cizim (MagPixelGlyph) ile ayni liste
    if (c == ' ' || c == '\n' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) return true;
    static const u32 extra[] = {0xE2,   0xC2,   0xEE, 0xCE,  0xFB,  0xDB, 0xC7, 0xE7,   0x11E,  0x11F,  0x130,
                                0x131,  0xD6,   0xF6, 0x15E, 0x15F, 0xDC, 0xFC, 0x2018, 0x2019, 0x201C, 0x201D,
                                0x2013, 0x2014, '-',  '/',   '.',   ':',  ',',  ';',    '!',    '?',    '\'',
                                '"',    '=',    '+',  '(',   ')',   '[',  ']',  '<',    '>'};
    for (size_t i = 0; i < sizeof(extra) / sizeof(extra[0]); ++i)
        if (extra[i] == c) return true;
    for (size_t i = 0; i < sizeof(mag_glyph_signs) / sizeof(mag_glyph_signs[0]); ++i)
        if (mag_glyph_signs[i].code == c) return true;
    return MagPixelAccent(&c) != 0;
}
static bool MagFontHas(int font, u32 c) {
    if (font <= 0) return MagPixelHas(c);
    const MagFont* f = &mag_fonts[font];
    if (!f->ok) return false;
    if (c == ' ' || c == '\n') return true;
    if (f->ttf) return stbtt_FindGlyphIndex(&f->info, (int)c) != 0;
    for (int i = 0; i < f->chars; ++i)
        if (f->map[i] == c) return true;
    return false;
}
// Harfi cizecek font: kendisi, yedekleri, en sonda pixel.
static int MagFontResolve(int font, u32 c) {
    for (int depth = 0; depth < MAG_FONT_LIMIT && font > 0; ++depth) {
        if (MagFontHas(font, c)) return font;
        font = mag_fonts[font].ok ? mag_fonts[font].fallback : 0;
    }
    return 0;
}
static int MagFontLine(int font) {
    return font > 0 && font < mag_font_count && mag_fonts[font].ok ? mag_fonts[font].line : 20;
}
// Ilerleme (kerning dahil, ayni fontta): olcum ve cizim ayni degeri kullanir.
static int MagFontAdvance(int font, u32 prev, u32 c) {
    int r = MagFontResolve(font, c);
    if (r == 0) return 12;
    const MagFont* f = &mag_fonts[r];
    if (!f->ttf) return f->advance;
    int advance, lsb;
    stbtt_GetCodepointHMetrics(&f->info, (int)c, &advance, &lsb);
    f32 a = (f32)advance;
    if (prev && prev != '\n' && MagFontResolve(font, prev) == r)
        a += (f32)stbtt_GetCodepointKernAdvance(&f->info, (int)prev, (int)c);
    return (int)lroundf(a * f->scale);
}
static void MagPixelGlyph(u32 c, f32 x, f32 y, u32 color, f32 scale); // game_api.c: 5x7 harf
static void MagFontBlend(int x, int y, int w, int h, const u8* alpha, int stride, u32 color) {
    if (mag_text_mask.data && alpha) {
        for (int j = 0; j < h; ++j) {
            int py = y + j - mag_text_mask.y;
            if (py < 0 || py >= mag_text_mask.h) continue;
            for (int i = 0; i < w; ++i) {
                int px = x + i - mag_text_mask.x;
                if (px < 0 || px >= mag_text_mask.w) continue;
                unsigned char a = alpha[j * stride + i], *m = &mag_text_mask.data[py * mag_text_mask.w + px];
                if (a > *m) *m = a;
            }
        }
        return;
    } // GPU metin maskesi (22.3)
    GameOffscreenBuffer* b = mag_buffer;
    if (!b || !alpha) return;
    for (int j = 0; j < h; ++j) {
        int py = y + j;
        if (py < 0 || py >= b->height) continue;
        for (int i = 0; i < w; ++i) {
            int px = x + i;
            if (px < 0 || px >= b->width) continue;
            u32 a = alpha[j * stride + i];
            if (!a) continue;
            u32* pixel = &((u32*)b->memory)[py * b->width + px];
            if (a == 255) {
                *pixel = color & 0xFFFFFF;
                continue;
            }
            u32 old = *pixel, result = 0;
            for (int shift = 0; shift < 24; shift += 8) {
                u32 v = (((color >> shift) & 255) * a + ((old >> shift) & 255) * (255 - a) + 127) / 255;
                result |= v << shift;
            }
            *pixel = result;
        }
    }
}
// Bosluksuz yazilan diller (Cince, Japonca; Eksikler 19): satir iki harf arasindan bolunur. Satir basina gelemeyenler
// (kapanis isaretleri, nokta, kucuk kana, uzatma) ve satir sonunda kalamayanlar (acilis isaretleri) komsusundan ayrilmaz.
static bool MagWideLetter(u32 c) {
    return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFE30 && c <= 0xFE4F) ||
           (c >= 0xFF01 && c <= 0xFFEF) || (c >= 0x20000 && c <= 0x3FFFF);
}
static bool MagCanBreak(u32 a, u32 b) { // a ile b arasindan satir bolunur mu (bosluk ayrica bolunur)
    static const u32 no_start[] = {0x3001, 0x3002, 0x3009, 0x300B, 0x300D, 0x300F, 0x3011, 0x3015, 0x3017, 0x3019, 0x301C, 0x301F,
                                   0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087, 0x308E, 0x309D, 0x309E,
                                   0x30A1, 0x30A3, 0x30A5, 0x30A7, 0x30A9, 0x30C3, 0x30E3, 0x30E5, 0x30E7, 0x30EE, 0x30FB, 0x30FC,
                                   0x30FD, 0x30FE, 0x3005, 0x303B, 0xFF01, 0xFF05, 0xFF09, 0xFF0C, 0xFF0E, 0xFF1A, 0xFF1B, 0xFF1F,
                                   0xFF3D, 0xFF5D, 0xFF5E, 0x2019, 0x201D, 0x2026, 0x2025, 0x2014, '!',    ')',    ',',    '.',
                                   ':',    ';',    '?',    ']',    '}',    '%',    '"',    '\''};
    static const u32 no_end[] = {0x3008, 0x300A, 0x300C, 0x300E, 0x3010, 0x3014, 0x3016, 0x3018, 0x301D, 0xFF08,
                                 0xFF3B, 0xFF5B, 0x2018, 0x201C, '(',    '[',    '{',    '$',    0xFFE5, 0xFF04};
    if (!a || a == ' ' || b == ' ' || a == '\n' || b == '\n' || (!MagWideLetter(a) && !MagWideLetter(b))) return false;
    for (int i = 0; i < (int)(sizeof(no_start) / sizeof(*no_start)); ++i)
        if (no_start[i] == b) return false;
    for (int i = 0; i < (int)(sizeof(no_end) / sizeof(*no_end)); ++i)
        if (no_end[i] == a) return false;
    return !(a == b && (a == 0x2026 || a == 0x2014)); // …… ve —— bolunmez
}
static const MagFontGlyph* MagFontGlyphOf(MagFont* f, u32 c, int px) {
    if (f->cached >= MAG_FONT_CACHE * 3 / 4) MagFontForget(f);
    u32 at = (c * 2654435761u ^ (u32)px * 40503u) >> 7;
    MagFontGlyph* g = &f->cache[at % MAG_FONT_CACHE];
    for (; g->code; g = &f->cache[++at % MAG_FONT_CACHE])
        if (g->code == c && g->px == px) return g;
    ++f->cached;
    g->code = c;
    g->px = px;
    g->alpha = stbtt_GetCodepointBitmap(&f->info, 0, stbtt_ScaleForPixelHeight(&f->info, (float)px), (int)c, &g->w, &g->h,
                                        &g->xoff, &g->yoff);
    return g;
}
static void MagFontGlyphDraw(int font, u32 c, f32 x, f32 y, u32 color, f32 scale) {
    if (c == ' ' || c == '\n') return;
    int r = MagFontResolve(font, c);
    if (r == 0) {
        MagPixelGlyph(c, x, y, color, scale);
        return;
    }
    MagFont* f = &mag_fonts[r];
    if (f->ttf) {
        int px = (int)lroundf((f32)f->size * scale);
        if (px < 2) return;
        const MagFontGlyph* g = MagFontGlyphOf(f, c, px);
        int baseline = (int)lroundf((f32)f->ascent * scale);
        MagFontBlend((int)floorf(x) + g->xoff, (int)floorf(y) + baseline + g->yoff, g->w, g->h, g->alpha, g->w, color);
        return;
    }
    const MagImage* im = MagImageAt(f->image);
    if (!im) return;
    int index = 0;
    while (index < f->chars && f->map[index] != c) ++index;
    int columns = im->width / f->cell_w, sx = (index % columns) * f->cell_w, sy = (index / columns) * f->cell_h,
        w = (int)lroundf((f32)f->cell_w * scale), h = (int)lroundf((f32)f->cell_h * scale);
    static u8 alpha[256 * 256 * 4];
    if (w < 1 || h < 1 || w * h > (int)sizeof(alpha)) return;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int tx = sx + (int)((f32)i / scale), ty = sy + (int)((f32)j / scale);
            u32 px = im->pixels[ty * im->width + tx], cr = (px >> 16) & 255, cg = (px >> 8) & 255, cb = px & 255;
            alpha[j * w + i] = (u8)(f->luma ? (cr > cg ? (cr > cb ? cr : cb) : (cg > cb ? cg : cb)) : px >> 24);
        }
    MagFontBlend((int)floorf(x), (int)floorf(y), w, h, alpha, w, color);
}
// Metni fontla cizer (\n yeni satir); en fazla 1024 bayt. Kare kaydedilirken listeye girer (22.2a), pikseli MagFontTextRaw yazar.
static void MagFontTextRaw(int font, f32 x, f32 y, u32 color, const char* text, f32 scale);
static void MagFontText(int font, f32 x, f32 y, u32 color, const char* text, f32 scale) {
    if (MagFrameText(font, x, y, color, text, scale)) return;
    MagFontTextRaw(font, x, y, color, text, scale);
}
static void MagFontTextRaw(int font, f32 x, f32 y, u32 color, const char* text, f32 scale) {
    if (!text || !isfinite(x) || !isfinite(y) || !isfinite(scale) || scale < 0.05f || scale > 4.0f) return;
    if (font < 0 || font >= mag_font_count || (font > 0 && !mag_fonts[font].ok)) font = 0;
    f32 start = x;
    u32 prev = 0;
    size_t n = strlen(text);
    if (n > 1024) n = 1024;
    for (size_t i = 0; i < n;) {
        size_t used;
        u32 c = MagUTF8(text + i, n - i, &used);
        if (!used) break;
        i += used;
        if (c == '\n') {
            x = start;
            y += (f32)MagFontLine(font) * scale;
            prev = 0;
            continue;
        }
        if (font == 0) {
            MagPixelGlyph(c, x, y, color, scale);
            x += 12 * scale;
            continue;
        }
        x += (f32)(MagFontAdvance(font, prev, c) - MagFontAdvance(font, 0, c)) * scale;
        MagFontGlyphDraw(font, c, x, y, color, scale);
        x += (f32)MagFontAdvance(font, 0, c) * scale;
        prev = c;
    }
}
static int MagFontCurrent(void) {
    if (!mag_font_default[0]) return 0;
    int f = MagFontFind(mag_font_default);
    return f < 0 ? 0 : f;
}
int TextMeasure(int font, const char* text) {
    if (!text) return 0;
    if (font < 0 || font >= mag_font_count || (font > 0 && !mag_fonts[font].ok)) font = 0;
    int width = 0, line = 0;
    u32 prev = 0;
    size_t n = strlen(text);
    if (n > 1024) n = 1024;
    for (size_t i = 0; i < n;) {
        size_t used;
        u32 c = MagUTF8(text + i, n - i, &used);
        if (!used) break;
        i += used;
        if (c == '\n') {
            line = 0;
            prev = 0;
            continue;
        }
        line += MagFontAdvance(font, prev, c);
        prev = c;
        if (line > width) width = line;
    }
    return width;
}
int TextWidth(const char* text) {
    return TextMeasure(MagFontCurrent(), text);
}
int Font(const char* name) {
    return MagFontFind(name);
}
bool FontDefault(const char* name) {
    int f = MagFontFind(name);
    if (f < 0) return false;
    if (f == 0)
        mag_font_default[0] = 0;
    else
        sprintf_s(mag_font_default, sizeof(mag_font_default), "@%s", mag_fonts[f].name);
    return true;
}
int FontMissing(int font, const char* text) {
    if (!text) return 0;
    if (font < 0 || font >= mag_font_count) font = 0;
    size_t n = strlen(text);
    for (size_t i = 0; i < n;) {
        size_t used;
        u32 c = MagUTF8(text + i, n - i, &used);
        if (!used) break;
        i += used;
        if (c != '\n' && c != ' ' && !MagFontHas(MagFontResolve(font, c), c)) return (int)c;
    }
    return 0;
}
void TextFont(int font, f32 x, f32 y, u32 color, const char* text) {
    if (font < 0 || font >= mag_font_count || (font > 0 && !mag_fonts[font].ok)) font = 0;
    if (mag_record_draw) {
        if (!text) return;
        MagDrawCommand* c = MagDrawPush(MAG_DRAW_TEXT);
        if (c) {
            c->x = x;
            c->y = y;
            c->color = color;
            c->w = 1;
            c->image = font;
            MagUTF8Copy(c->text, sizeof(c->text), text);
        }
        return;
    }
    if (mag_buffer) MagFontText(font, x, y, color, text, 1.0f);
}
