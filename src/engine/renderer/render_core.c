// Dosya: src/engine/renderer/render_core.c
#include "../mag_engine.h"

// Arka plan temizleme motor aracı
void Engine_ClearBackground(GameOffscreenBuffer* buffer, u32 color) {
    u32* pixel = (u32*)buffer->memory;
    int total_pixels = buffer->width * buffer->height;
    for (int i = 0; i < total_pixels; ++i) {
        *pixel++ = color;
    }
}

// Dikdörtgen çizme motor aracı
void Engine_DrawRectangle(GameOffscreenBuffer* buffer, f32 f_min_x, f32 f_min_y, f32 f_max_x, f32 f_max_y, u32 color) {
    int min_x = (int)f_min_x;
    int min_y = (int)f_min_y;
    int max_x = (int)f_max_x;
    int max_y = (int)f_max_y;

    // Sınır koruması (Pencere dışına çizimi engelle)
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x > buffer->width) max_x = buffer->width;
    if (max_y > buffer->height) max_y = buffer->height;

    u8* row = (u8*)buffer->memory + min_x * 4 + min_y * buffer->pitch;
    for (int y = min_y; y < max_y; ++y) {
        u32* pixel = (u32*)row;
        for (int x = min_x; x < max_x; ++x) {
            *pixel++ = color;
        }
        row += buffer->pitch;
    }
}