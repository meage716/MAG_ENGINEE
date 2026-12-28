#ifndef MAG_DRAW_COMMANDS_H
#define MAG_DRAW_COMMANDS_H
#include "../mag_types.h"
bool MagRecordImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y);
// Kare komut listesi (22.2a): Engine_Draw kaydederken gorseller listeye girer (true: kaydedildi, cizme).
bool MagFrameImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y);
bool MagFrameImageX(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y, f32 degrees,
                    f32 scale_x, f32 scale_y, bool flip);
#endif
