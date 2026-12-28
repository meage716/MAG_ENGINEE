#include <stdio.h>
#include "../src/engine/core/story.c"
#include "../src/engine/renderer/render_core.c"
// Sabit ders ornegini test et; kullanicinin bos oyun dosyasina baglanma.
#include "../examples/story.c"

#define CHECK(expression) do { \
    ++checks; \
    if (!(expression)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

// Pencere yerine ayni boyutta bir piksel alani: gercek cizim kodu buraya yazar.
static u32 pixels[1280 * 720];

int main(void) {
    int checks = 0;
    GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
    GameInput input = {0};

    GameUpdateAndRender(&buffer, &input, 0.0f);
    CHECK(lesson_ok && lesson_story.time_ms == 0 && lesson_story.stage_id == 1);
    CHECK(pixels[25 * 1280 + 25] == 0x00444444);
    CHECK(pixels[50 * 1280 + 25] == 0x0022CC88);
    CHECK(pixels[50 * 1280 + 60] == 0x00444444);
    CHECK(pixels[210 * 1280 + 210] == 0x0000F0FF);

    // 500 px/s * 0.25 s = 125 px; ilk esige henuz ulasilmadi.
    input.d.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.25f);
    CHECK(lesson_story.time_ms == 0 && lesson_story.stage_id == 1);
    CHECK(pixels[210 * 1280 + 330] == 0x0000F0FF);
    CHECK(pixels[210 * 1280 + 210] == 0x00111111);

    // x = 450: saat ilerler, asama degismez.
    GameUpdateAndRender(&buffer, &input, 0.25f);
    CHECK(lesson_ok && lesson_story.time_ms == 10000 && lesson_story.stage_id == 1);
    CHECK(pixels[25 * 1280 + 25] == 0x0022CC88);
    CHECK(pixels[50 * 1280 + 25] == 0x0022CC88);

    input.d.is_down = false;
    GameUpdateAndRender(&buffer, &input, 1.0f);
    CHECK(lesson_story.time_ms == 10000 && lesson_story.stage_id == 1);

    // x = 825: asama 2, saat halen ayni.
    input.d.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.75f);
    CHECK(lesson_ok && lesson_story.time_ms == 10000 && lesson_story.stage_id == 2);
    CHECK(pixels[50 * 1280 + 25] == 0x00444444);
    CHECK(pixels[50 * 1280 + 60] == 0x0022CC88);

    // Geri yurumek tarihi geri sarmaz; her karede InitStory cagrilmamalidir.
    input.d.is_down = false;
    input.a.is_down = true;
    GameUpdateAndRender(&buffer, &input, 1.25f);
    CHECK(lesson_ok && lesson_story.time_ms == 10000 && lesson_story.stage_id == 2);
    CHECK(pixels[25 * 1280 + 25] == 0x0022CC88);
    CHECK(pixels[210 * 1280 + 210] == 0x0000F0FF);

    // Onceki hareket ozelligi de testte kalir: sol sinirdan cikilmaz.
    GameUpdateAndRender(&buffer, &input, 1.0f);
    CHECK(pixels[210 * 1280 + 5] == 0x0000F0FF);
    CHECK(pixels[210 * 1280 + 60] == 0x00111111);

    printf("PASS: %d checks; preserved story example, movement and pixels.\n", checks);
    return 0;
}
