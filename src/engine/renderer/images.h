#ifndef MAG_IMAGES_H
#define MAG_IMAGES_H
#include "../mag_engine.h"
typedef struct {
    int width, height;
    u32* pixels;
} MagImage;
bool MagDecodePNG(const char* name, MagImage* out);
int MagLoadImage(const char* name);
const MagImage* MagImageAt(int image);
void MagImageTarget(GameOffscreenBuffer* target);
void MagDrawImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, int scale);
void MagDrawImageScaled(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y);
// Kaynak dikdortgenin (pivot_x, pivot_y) noktasi ekranda (x, y)'ye oturur; once olcek, sonra derece cinsinden saat yonune donus.
void MagDrawImageTransformed(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y,
                             f32 degrees, f32 scale_x, f32 scale_y, bool flip);
#endif
