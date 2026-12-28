// Gorseller: yukleme ve tablo (MagLoadImage, MagImageAt, MagMakeImage), yazilim cizimi (olcekli, donmus, yumusak ornekleme),
// boyali cizim ayari (mag_art_smooth) ve konusma gorunusu. Gorsel tablosu durum degildir.
#include "images.h"
#include "../mag.h"
#include "../core/content.h"
#include "../core/draw_commands.h"
#include "../core/metrics.h"
#include "../core/capacity.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#define MAG_IMAGE_LIMIT 4096 // 27.3 (25.7d'de 256 / 512 MiB, ondan once 32 / 64 MiB)
#define MAG_IMAGE_BYTES (2047u * 1024u * 1024u)
static struct {
    char name[256];
    MagImage image;
} mag_images[MAG_IMAGE_LIMIT];
static int mag_image_count;
static size_t mag_image_bytes;
static char mag_image_error[320];
static GameOffscreenBuffer* mag_image_target;
static void MagPaletteReset(void);
const char* MagSpriteError(void) {
    return mag_image_error;
}
static void MagFreeImages(void) {
    for (int i = 0; i < mag_image_count; ++i) free(mag_images[i].image.pixels);
    mag_image_count = 0;
    mag_image_bytes = 0;
    MagPaletteReset();
}
int MagLoadImage(const char* name) {
    name = MagContentPath(name, MAG_CONTENT_IMAGE);
    char normalized[256];
    if (!name || !name[0] || strlen(name) >= sizeof(normalized) || name[0] == '/' || name[0] == '\\' || strstr(name, "..") ||
        strchr(name, ':')) {
        strcpy_s(mag_image_error, sizeof(mag_image_error), "INVALID SPRITE PATH");
        return -1;
    }
    strcpy_s(normalized, sizeof(normalized), name);
    for (char* p = normalized; *p; ++p)
        if (*p == '/') *p = '\\';
    for (int i = 0; i < mag_image_count; ++i)
        if (!_stricmp(normalized, mag_images[i].name)) {
            if (mag_images[i].image.pixels) {
                return i;
            }
            sprintf_s(mag_image_error, sizeof(mag_image_error), "PNG LOAD FAILED - %s", name);
            return -1;
        }
    if (mag_image_count == MAG_IMAGE_LIMIT) {
        strcpy_s(mag_image_error, sizeof(mag_image_error), "SPRITE CACHE FULL");
        return -1;
    }
    static bool cleanup_registered;
    if (!cleanup_registered) {
        if (atexit(MagFreeImages)) return -1;
        cleanup_registered = true;
    }
    int id = mag_image_count++;
    strcpy_s(mag_images[id].name, sizeof(mag_images[id].name), normalized);
    MagImage* image = &mag_images[id].image;
    double begin = MagNowUs();
    bool ok = MagDecodePNG(normalized, image);
    mag_metrics.image_ms += (MagNowUs() - begin) / 1000.0;
    ++mag_metrics.images_loaded; // olcum (22.2a)
    size_t bytes = (size_t)image->width * (size_t)image->height * 4;
    if (ok && bytes > MAG_IMAGE_BYTES - mag_image_bytes) {
        free(image->pixels);
        image->pixels = NULL;
        ok = false;
    }
    if (!ok) {
        sprintf_s(mag_image_error, sizeof(mag_image_error), "PNG LOAD FAILED OR LIMIT EXCEEDED - %s", name);
        return -1;
    }
    mag_image_bytes += bytes;
    return id;
}
// Uretilen gorsel (25.4e: golge, duvar dibi kararmasi): ad '#' ile baslar; ilk cagri ayirir ve fill ile doldurur.
static int MagMakeImage(const char* name, int width, int height, void (*fill)(u32* pixels, int width, int height)) {
    for (int i = 0; i < mag_image_count; ++i)
        if (!strcmp(name, mag_images[i].name)) return mag_images[i].image.pixels ? i : -1;
    size_t bytes = (size_t)width * (size_t)height * 4;
    if (mag_image_count == MAG_IMAGE_LIMIT || width <= 0 || height <= 0 || bytes > MAG_IMAGE_BYTES - mag_image_bytes ||
        strlen(name) >= sizeof(mag_images[0].name))
        return -1;
    MagImage* image = &mag_images[mag_image_count].image;
    image->pixels = malloc(bytes);
    if (!image->pixels) return -1;
    image->width = width;
    image->height = height;
    fill(image->pixels, width, height);
    strcpy_s(mag_images[mag_image_count].name, sizeof(mag_images[0].name), name);
    mag_image_bytes += bytes;
    return mag_image_count++;
}
const MagImage* MagImageAt(int image) {
    return image >= 0 && image < mag_image_count && mag_images[image].image.pixels ? &mag_images[image].image : NULL;
}
void MagImageTarget(GameOffscreenBuffer* target) {
    mag_image_target = target;
}
// Iskelet parcalari (Asama 19.4): her hedef pikselin merkezi kaynaga geri donusturulur (en yakin piksel, duz alpha).
// Boyali cizim (25.7, ayar "art painted"): olceklenen ve donen gorsel yumusak ornegi alir; kucultmede alan ortalamasi
// (en cok 16 x 16 ornek), buyutmede iki dogrusal. Renk alfayla agirliklanir (saydam kenarda koyu hale olmaz). Piksel
// sanatinda (varsayilan) en yakin piksel. Oyunun durumu degil (ayar dosyasi; kayda girmez).
static int mag_art_smooth;
// Konusma gorunusu (25.7c, ayar dosyasi): kutu ve isim etiketi gorseli (@image.x, bossa cizilmis panel), buyuk portre
// (gorsel romanlardaki gibi kutunun ustunde durur). Oyunun durumu degil.
static struct {
    char box[64], name[64];
    int big;
} mag_talk_look;
// Editorun anahtar renkli katmani (25.7c, animator): yari saydam kenar anahtar renge karismaz (boyali cizimde mor hale);
// renk oldugu gibi yazilir, kapsama ust baytta (0: tam opak). Oyunda 0 (kapali).
static u32 mag_image_key;
static void MagBlendPixel(u32* pixel, u32 c, u32 a) {
    u32 old = *pixel, result = 0;
    if (mag_image_key && (old & 0xFFFFFF) == mag_image_key) {
        *pixel = (c & 0xFFFFFF) | (a << 24);
        return;
    }
    for (int shift = 0; shift < 24; shift += 8)
        result |= ((((c >> shift) & 255) * a + ((old >> shift) & 255) * (255 - a) + 127) / 255) << shift;
    if (mag_image_key && (old >> 24)) {
        u32 oa = old >> 24, na = oa + (a * (255 - oa) + 127) / 255;
        if (na < 255) result |= na << 24;
    }
    *pixel = result;
}
// Kucuk cizilen piksel sanati (karakter 'scale 65' gibi): en yakin piksel secilince dis cizgi kopar, desen her karede kipirdar;
// kaynak kutusunun ortalamasi alinir. Cizimin sahibi acar (MagDrawPose, kucultulmus nesne), kare komutunda 'area' olarak tasinir;
// yalniz hedefte 1'den kucuk olcekte. Kaynak dosya hep tam boy kalir. D3D11'de ayni hesap 'area' golgelendiricisinde.
static bool mag_image_area;
static bool MagImageShrinks(f32 scale_x, f32 scale_y) {
    return mag_image_area && scale_x < 0.999f && scale_y < 0.999f;
}
static u32 MagSampleSmooth(const MagImage* src, int sx, int sy, int width, int height, f32 u, f32 v, f32 foot_x, f32 foot_y) {
    f32 a = 0, r = 0, g = 0, b = 0, total = 0;
    if (foot_x > 1.01f || foot_y > 1.01f) { // kucultme: hedef pikselin kaynaktaki kutusu
        f32 x0 = u - foot_x * 0.5f, x1 = u + foot_x * 0.5f, y0 = v - foot_y * 0.5f, y1 = v + foot_y * 0.5f;
        int ix0 = (int)floorf(x0), ix1 = (int)ceilf(x1), iy0 = (int)floorf(y0), iy1 = (int)ceilf(y1);
        int step_x = (ix1 - ix0 + 15) / 16, step_y = (iy1 - iy0 + 15) / 16;
        if (step_x < 1) step_x = 1;
        if (step_y < 1) step_y = 1;
        for (int ty = iy0; ty < iy1; ty += step_y)
            for (int tx = ix0; tx < ix1; tx += step_x) {
                int cx = tx < 0 ? 0 : tx >= width ? width - 1 : tx, cy = ty < 0 ? 0 : ty >= height ? height - 1 : ty;
                f32 wx = fminf(x1, (f32)(tx + step_x)) - fmaxf(x0, (f32)tx),
                    wy = fminf(y1, (f32)(ty + step_y)) - fmaxf(y0, (f32)ty);
                if (wx <= 0 || wy <= 0) continue;
                u32 c = src->pixels[(sy + cy) * src->width + sx + cx];
                f32 k = wx * wy, al = (f32)(c >> 24) * k;
                a += al, r += (f32)((c >> 16) & 255) * al, g += (f32)((c >> 8) & 255) * al, b += (f32)(c & 255) * al, total += k;
            }
    } else { // buyutme: iki dogrusal
        f32 fx = u - 0.5f, fy = v - 0.5f;
        int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
        f32 dx = fx - (f32)x0, dy = fy - (f32)y0;
        for (int k = 0; k < 4; ++k) {
            int tx = x0 + (k & 1), ty = y0 + (k >> 1);
            tx = tx < 0 ? 0 : tx >= width ? width - 1 : tx, ty = ty < 0 ? 0 : ty >= height ? height - 1 : ty;
            f32 w = ((k & 1) ? dx : 1 - dx) * ((k >> 1) ? dy : 1 - dy);
            u32 c = src->pixels[(sy + ty) * src->width + sx + tx];
            f32 al = (f32)(c >> 24) * w;
            a += al, r += (f32)((c >> 16) & 255) * al, g += (f32)((c >> 8) & 255) * al, b += (f32)(c & 255) * al, total += w;
        }
    }
    if (a <= 0.5f || total <= 0) return 0;
    u32 A = (u32)fminf(255, a / total + 0.5f), R = (u32)fminf(255, r / a + 0.5f), G = (u32)fminf(255, g / a + 0.5f),
        B = (u32)fminf(255, b / a + 0.5f);
    return A << 24 | R << 16 | G << 8 | B;
}
// Palet degistirme (28.4; project.mag "palette @image.x @image.y"): palet resminin ilk satiri cizimin renkleri, alttaki her
// satir bir palet (saydam piksel: renk ayni kalir). Cizimin sahibi mag_image_palette'i kurar (nesnenin PALETTE ozelligi).
// Cizilen dikdortgen (karakterin karesi) yeni renklerle kucuk bir gorsele kopyalanir ve onbellekte durur: iki cizici de
// degismez, ayni pikseli gosterir; buyuk sayfanin kopyasi cikmaz.
enum { MAG_RECOLOR_CELLS = 512, MAG_RECOLOR_BYTES = 96 << 20, MAG_PALETTE_COLORS = 256 };
static bool MagPaletteFile(const char* image, char* palette, size_t cap); // project.c: gorsel dosyasinin palet dosyasi
static int mag_image_palette; // cizimin paleti (0: cizimin kendi renkleri)
static u32 mag_recolor_frame; // MagFrameBegin artirir: ayni karenin listesindeki hucre bosaltilmaz
static short mag_palette_link[MAG_IMAGE_LIMIT]; // gorselin palet resmi: 0 bakilmadi, -1 yok, gorsel + 1
typedef struct {
    int source, palette, sx, sy, w, h, image;
    u32 used, frame;
} MagRecolorCell;
static MagRecolorCell mag_recolor[MAG_RECOLOR_CELLS];
static int mag_recolor_count;
static u32 mag_recolor_clock;
static size_t mag_recolor_bytes;
// Kabarti (relief.c): cizilen gorselin egim resmi ve kaynak kosesi; palet boyamasindan once bulunur.
static bool MagReliefFile(const char* image, char* relief, size_t cap, int* percent); // project.c
static short mag_relief_link[MAG_IMAGE_LIMIT], mag_relief_power[MAG_IMAGE_LIMIT]; // 0 bakilmadi, -1 yok, gorsel + 1; siddet yuzde
static int mag_image_relief[4]; // gorsel + 1, kaynak x, y, siddet
static int MagReliefOf(int image) { // -1: kabartisi yok
    if (image < 0 || image >= mag_image_count || mag_images[image].name[0] == '#') return -1;
    if (!mag_relief_link[image]) {
        char file[256];
        int percent = 100;
        const int relief = MagReliefFile(mag_images[image].name, file, sizeof(file), &percent) ? MagLoadImage(file) : -1;
        mag_relief_power[image] = (short)percent;
        const MagImage *a = MagImageAt(image), *b = MagImageAt(relief);
        mag_relief_link[image] = (short)(!a || !b || a->width != b->width || a->height != b->height ? -1 : relief + 1);
    }
    return mag_relief_link[image] < 0 ? -1 : mag_relief_link[image] - 1;
}
static void MagReliefMark(int image, int sx, int sy) {
    mag_image_relief[0] = MagReliefOf(image) + 1, mag_image_relief[1] = sx, mag_image_relief[2] = sy;
    mag_image_relief[3] = mag_image_relief[0] ? mag_relief_power[image] : 100;
}
static void MagPaletteReset(void) {
    memset(mag_palette_link, 0, sizeof(mag_palette_link));
    memset(mag_relief_link, 0, sizeof(mag_relief_link));
    mag_recolor_count = 0;
    mag_recolor_bytes = 0;
}
// Editor bir gorselin ya da palet resminin piksellerini degistirdi: hucreler bosa cikar, baglar yeniden okunur.
static void MagPaletteStale(void) {
    memset(mag_palette_link, 0, sizeof(mag_palette_link));
    memset(mag_relief_link, 0, sizeof(mag_relief_link));
    for (int i = 0; i < mag_recolor_count; ++i) mag_recolor[i].source = -1, mag_palette_link[mag_recolor[i].image] = -1;
}
static int MagPaletteOf(int image) { // -1: gorselin paleti yok
    if (image < 0 || image >= mag_image_count) return -1;
    if (!mag_palette_link[image]) {
        char file[256];
        int palette = MagPaletteFile(mag_images[image].name, file, sizeof(file)) ? MagLoadImage(file) : -1;
        mag_palette_link[image] = (short)(palette < 0 ? -1 : palette + 1);
    }
    return mag_palette_link[image] < 0 ? -1 : mag_palette_link[image] - 1;
}
// Palet sayisi (0: palet yok): resmin ilk satirindan sonraki satirlar.
static int MagPaletteCount(int image) {
    const MagImage* p = MagImageAt(MagPaletteOf(image));
    return p ? p->height - 1 : 0;
}
static bool MagRecolorFill(const MagImage* src, const MagImage* palette, int row, int sx, int sy, int w, int h, u32* out) {
    u32 from[1024], to[1024]; // acik adresli tablo: en cok 256 renk
    u8 filled[1024] = {0};
    int colors = palette->width < MAG_PALETTE_COLORS ? palette->width : MAG_PALETTE_COLORS;
    for (int i = 0; i < colors; ++i) {
        u32 a = palette->pixels[i], b = palette->pixels[(size_t)row * palette->width + i];
        if (!(a >> 24) || !(b >> 24)) continue;
        u32 k = ((a & 0xFFFFFF) * 2654435761u) >> 22;
        while (filled[k] && from[k] != (a & 0xFFFFFF)) k = (k + 1) & 1023;
        if (filled[k]) continue; // ayni renk iki kez yazilmis: ilki gecerli
        filled[k] = 1, from[k] = a & 0xFFFFFF, to[k] = b & 0xFFFFFF;
    }
    u32 last = 0, mapped = 0;
    for (int y = 0; y < h; ++y) {
        const u32* line = src->pixels + (size_t)(sy + y) * src->width + sx;
        for (int x = 0; x < w; ++x) {
            u32 c = line[x];
            if (c != last) {
                last = mapped = c;
                if (c >> 24) {
                    u32 k = ((c & 0xFFFFFF) * 2654435761u) >> 22;
                    while (filled[k] && from[k] != (c & 0xFFFFFF)) k = (k + 1) & 1023;
                    if (filled[k]) mapped = (c & 0xFF000000u) | to[k];
                }
            }
            out[(size_t)y * w + x] = mapped;
        }
    }
    return true;
}
// Cizimin kaynagini paletli hucreyle degistirir; palet yoksa ya da yer kalmadiysa cizim kendi renkleriyle kalir.
static void MagRecolor(int* image, int* sx, int* sy, int w, int h) {
    int row = mag_image_palette, palette = row > 0 ? MagPaletteOf(*image) : -1;
    const MagImage *src = MagImageAt(*image), *p = MagImageAt(palette);
    if (!p || !src || row >= p->height || w <= 0 || h <= 0 || *sx < 0 || *sy < 0 || *sx > src->width - w || *sy > src->height - h)
        return;
    MagRecolorCell* cell = NULL;
    ++mag_recolor_clock;
    for (int i = 0; i < mag_recolor_count; ++i) {
        MagRecolorCell* c = &mag_recolor[i];
        if (c->source < 0 && !cell && c->frame != mag_recolor_frame) cell = c; // bosa cikmis hucre
        if (c->source != *image || c->palette != row || c->sx != *sx || c->sy != *sy || c->w != w || c->h != h) continue;
        c->used = mag_recolor_clock, c->frame = mag_recolor_frame;
        *image = c->image, *sx = *sy = 0;
        return;
    }
    size_t bytes = (size_t)w * (size_t)h * 4;
    if (cell) {
        // bosa cikmis hucrenin yeri
    } else if (mag_recolor_count < MAG_RECOLOR_CELLS && mag_image_count < MAG_IMAGE_LIMIT &&
               mag_recolor_bytes + bytes <= MAG_RECOLOR_BYTES && bytes <= MAG_IMAGE_BYTES - mag_image_bytes) {
        cell = &mag_recolor[mag_recolor_count];
        cell->image = -1;
    } else // en uzun suredir cizilmeyen, bu karenin listesinde olmayan hucre
        for (int i = 0; i < mag_recolor_count; ++i)
            if (mag_recolor[i].frame != mag_recolor_frame && (!cell || mag_recolor[i].used < cell->used)) cell = &mag_recolor[i];
    u32* pixels = cell ? malloc(bytes) : NULL;
    if (!pixels) return;
    (void)MagRecolorFill(src, p, row, *sx, *sy, w, h, pixels);
    if (cell->image < 0) {
        cell->image = mag_image_count++;
        ++mag_recolor_count;
        sprintf_s(mag_images[cell->image].name, sizeof(mag_images[0].name), "#palet %d", cell->image);
    } else {
        MagImage* old = &mag_images[cell->image].image;
        size_t was = (size_t)old->width * (size_t)old->height * 4;
        mag_image_bytes -= was, mag_recolor_bytes -= was;
        free(old->pixels); // yeni pikseller once ayrildi: adres farkli, ekran karti dokuyu yeniler
    }
    mag_images[cell->image].image = (MagImage){.width = w, .height = h, .pixels = pixels};
    mag_palette_link[cell->image] = -1;
    mag_image_bytes += bytes, mag_recolor_bytes += bytes;
    cell->source = *image, cell->palette = row, cell->sx = *sx, cell->sy = *sy, cell->w = w, cell->h = h;
    cell->used = mag_recolor_clock, cell->frame = mag_recolor_frame;
    *image = cell->image, *sx = *sy = 0;
}
static void MagDrawImageTransformedRaw(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y,
                                       f32 degrees, f32 scale_x, f32 scale_y, bool flip);
void MagDrawImageTransformed(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y,
                             f32 degrees, f32 scale_x, f32 scale_y, bool flip) {
    MagReliefMark(image, sx, sy);
    if (mag_image_palette > 0) MagRecolor(&image, &sx, &sy, width, height);
    if (MagFrameImageX(image, sx, sy, width, height, pivot_x, pivot_y, x, y, degrees, scale_x, scale_y, flip))
        return; // kare listesi (22.2a)
    MagDrawImageTransformedRaw(image, sx, sy, width, height, pivot_x, pivot_y, x, y, degrees, scale_x, scale_y, flip);
}
static void MagDrawImageTransformedRaw(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y,
                                       f32 degrees, f32 scale_x, f32 scale_y, bool flip) {
    const MagImage* src = MagImageAt(image);
    GameOffscreenBuffer* dst = mag_image_target;
    if (!src || !dst || width <= 0 || height <= 0 || sx < 0 || sy < 0 || sx > src->width - width || sy > src->height - height ||
        !isfinite(x) || !isfinite(y) || !isfinite(degrees) || !isfinite(scale_x) || !isfinite(scale_y) || scale_x <= 0 ||
        scale_y <= 0 || scale_x > 64 || scale_y > 64)
        return;
    f32 radians = degrees * 0.0174532925f, c = cosf(radians), s = sinf(radians);
    bool smooth = mag_art_smooth || MagImageShrinks(scale_x, scale_y);
    // Dort kosenin hedefteki sinirlari.
    f32 left = x, right = x, top = y, bottom = y;
    for (int k = 0; k < 4; ++k) {
        f32 u = ((k & 1) ? (f32)width : 0) - pivot_x, v = ((k & 2) ? (f32)height : 0) - pivot_y;
        if (flip) u = -u;
        f32 px = x + (u * c - v * s) * scale_x, py = y + (u * s + v * c) * scale_y;
        left = fminf(left, px);
        right = fmaxf(right, px);
        top = fminf(top, py);
        bottom = fmaxf(bottom, py);
    }
    int x0 = (int)fmaxf(0, floorf(left)), y0 = (int)fmaxf(0, floorf(top)), x1 = (int)fminf((f32)dst->width, ceilf(right)),
        y1 = (int)fminf((f32)dst->height, ceilf(bottom));
    for (int py = y0; py < y1; ++py)
        for (int px = x0; px < x1; ++px) {
            f32 dx = ((f32)px + 0.5f - x) / scale_x, dy = ((f32)py + 0.5f - y) / scale_y, u = dx * c + dy * s,
                v = -dx * s + dy * c;
            if (flip) u = -u;
            f32 fx = pivot_x + u, fy = pivot_y + v;
            if (fx < 0 || fy < 0 || fx >= (f32)width || fy >= (f32)height) continue;
            u32 color = smooth ? MagSampleSmooth(src, sx, sy, width, height, fx, fy, 1 / scale_x, 1 / scale_y)
                               : src->pixels[(sy + (int)fy) * src->width + sx + (int)fx],
                a = color >> 24;
            if (!a) continue;
            u32* pixel = &((u32*)dst->memory)[py * dst->width + px];
            if (a == 255) {
                *pixel = color & 0xFFFFFF;
                continue;
            }
            MagBlendPixel(pixel, color, a);
        }
}
static void MagDrawImageScaledRaw(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y);
void MagDrawImageScaled(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y) {
    if (MagRecordImage(image, sx, sy, width, height, x, y, scale_x, scale_y)) return;
    MagReliefMark(image, sx, sy);
    if (mag_image_palette > 0) MagRecolor(&image, &sx, &sy, width, height);
    if (MagFrameImage(image, sx, sy, width, height, x, y, scale_x, scale_y)) return; // kare listesi (22.2a)
    MagDrawImageScaledRaw(image, sx, sy, width, height, x, y, scale_x, scale_y);
}
// Kucultmenin eksendeki yarisi: hedef piksel i'nin kaynaktaki araligi ve agirliklari (MagSampleSmooth ile ayni kutu).
typedef struct {
    int first, count;
    f32 weight[17];
} MagShrinkSpan;
static void MagShrinkSpanAt(MagShrinkSpan* s, int pixel, f32 origin, f32 scale, int length) {
    f32 center = ((f32)pixel + 0.5f - origin) / scale, half = 0.5f / scale, a = center - half, b = center + half;
    int first = (int)floorf(a), last = (int)ceilf(b);
    s->first = first < 0 ? 0 : first >= length ? length - 1 : first;
    s->count = 0;
    for (int t = first; t < last; ++t) { // resmin disina tasan kisim kenar pikseline (kenar saydamlasmasin)
        f32 w = fminf(b, (f32)(t + 1)) - fmaxf(a, (f32)t);
        int at = (t < 0 ? 0 : t >= length ? length - 1 : t) - s->first;
        if (w <= 0 || at > 16) continue;
        while (s->count <= at) s->weight[s->count++] = 0;
        s->weight[at] += w;
    }
}
// Kucultulen resim (en cok 16 kat), satir satir: agirliklar bir kez hesaplanir, bos kutular hemen gecilir. Karakter karesinin
// cogu saydamdir; piksel basina MagSampleSmooth cagirmak 48 bin piksellik bir karakterde kareye 2 ms ekliyordu.
static bool MagDrawImageShrunk(const MagImage* src, GameOffscreenBuffer* dst, int sx, int sy, int width, int height, f32 x, f32 y,
                               f32 scale_x, f32 scale_y, int left, int top, int right, int bottom) {
    static MagShrinkSpan columns[4096];
    if (scale_x > 0.99f || scale_y > 0.99f || scale_x < 1.0f / 16 || scale_y < 1.0f / 16 || right - left > 4096) return false;
    for (int px = left; px < right; ++px) MagShrinkSpanAt(&columns[px - left], px, x, scale_x, width);
    f32 area = scale_x * scale_y; // kutunun alaninin tersi
    for (int py = top; py < bottom; ++py) {
        MagShrinkSpan row;
        MagShrinkSpanAt(&row, py, y, scale_y, height);
        const u32* lines = src->pixels + (size_t)(sy + row.first) * (size_t)src->width + sx;
        u32* out = (u32*)dst->memory + (size_t)py * (size_t)dst->width;
        for (int px = left; px < right; ++px) {
            const MagShrinkSpan* column = &columns[px - left];
            const u32* texel = lines + column->first;
            u32 any = 0;
            for (int j = 0; j < row.count; ++j)
                for (int i = 0; i < column->count; ++i) any |= texel[(size_t)j * (size_t)src->width + (size_t)i];
            if (!(any >> 24)) continue;
            f32 a = 0, r = 0, g = 0, b = 0;
            for (int j = 0; j < row.count; ++j)
                for (int i = 0; i < column->count; ++i) {
                    u32 c = texel[(size_t)j * (size_t)src->width + (size_t)i];
                    f32 al = (f32)(c >> 24) * row.weight[j] * column->weight[i];
                    a += al, r += (f32)((c >> 16) & 255) * al, g += (f32)((c >> 8) & 255) * al, b += (f32)(c & 255) * al;
                }
            if (a <= 0.5f) continue;
            f32 one = 1 / a;
            int alpha = (int)(a * area + 0.5f), red = (int)(r * one + 0.5f), green = (int)(g * one + 0.5f),
                blue = (int)(b * one + 0.5f);
            alpha = alpha > 255 ? 255 : alpha, red = red > 255 ? 255 : red, green = green > 255 ? 255 : green,
            blue = blue > 255 ? 255 : blue;
            if (alpha == 255)
                out[px] = (u32)red << 16 | (u32)green << 8 | (u32)blue;
            else if (alpha)
                MagBlendPixel(&out[px], (u32)alpha << 24 | (u32)red << 16 | (u32)green << 8 | (u32)blue, (u32)alpha);
        }
    }
    return true;
}
#define MAG_SCALE_MAX \
    4096 // duvar golgesi 2 piksellik resmi butun duvara yayar; eskiden 64: onizlemede ve yazilim cizicide golge cikmazdi
static void MagDrawImageScaledRaw(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y) {
    const MagImage* src = MagImageAt(image);
    GameOffscreenBuffer* dst = mag_image_target;
    if (!src || !dst || !isfinite(scale_x) || !isfinite(scale_y) || scale_x <= 0 || scale_y <= 0 || scale_x > MAG_SCALE_MAX ||
        scale_y > MAG_SCALE_MAX || width <= 0 || height <= 0 || sx < 0 || sy < 0 || sx > src->width - width ||
        sy > src->height - height || !isfinite(x) || !isfinite(y))
        return;
    x = floorf(x);
    y = floorf(y);
    if (x >= dst->width || y >= dst->height || x + width * scale_x <= 0 || y + height * scale_y <= 0) return;
    int left = (int)fmaxf(0, x), top = (int)fmaxf(0, y);
    int right = (int)fminf((f32)dst->width, x + width * scale_x), bottom = (int)fminf((f32)dst->height, y + height * scale_y);
    bool smooth =
        MagImageShrinks(scale_x, scale_y) ||
        (mag_art_smooth && (scale_x != floorf(scale_x) || scale_y != floorf(scale_y))); // boyali: tam sayi olmayan olcekte
    if (smooth && MagDrawImageShrunk(src, dst, sx, sy, width, height, x, y, scale_x, scale_y, left, top, right, bottom)) return;
    for (int py = top; py < bottom; ++py)
        for (int px = left; px < right; ++px) {
            int tx = sx + (int)((px - x) / scale_x), ty = sy + (int)((py - y) / scale_y);
            u32 c = smooth ? MagSampleSmooth(src, sx, sy, width, height, ((f32)px + 0.5f - x) / scale_x,
                                             ((f32)py + 0.5f - y) / scale_y, 1 / scale_x, 1 / scale_y)
                           : src->pixels[ty * src->width + tx],
                a = c >> 24;
            if (!a) continue;
            u32* pixel = &((u32*)dst->memory)[py * dst->width + px];
            if (a == 255) {
                *pixel = c & 0xFFFFFF;
                continue;
            }
            MagBlendPixel(pixel, c, a);
        }
}

void MagDrawImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, int scale) {
    if (scale < 1 || scale > 8) return;
    MagDrawImageScaled(image, sx, sy, width, height, x, y, (f32)scale, (f32)scale);
}
