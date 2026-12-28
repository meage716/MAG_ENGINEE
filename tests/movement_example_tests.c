#include "test_runtime.h"
#include <stdio.h>
#include "../examples/movement.c"

#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)
static u32 pixels[1280 * 720];

int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
    GameInput input = {0};
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(pixels[200 * 1280 + 200] == 0x0000F0FF);
    input.d.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.5f);
    CHECK(pixels[200 * 1280 + 350] == 0x0000F0FF);
    CHECK(pixels[200 * 1280 + 200] == 0x00111111);
    input.a.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.5f);
    CHECK(x == 350 && y == 200);
    input.w.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.25f);
    CHECK(pixels[125 * 1280 + 350] == 0x0000F0FF);
    input.s.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.5f);
    CHECK(x == 350 && y == 125);
    printf("PASS: %d checks; short movement example.\n", checks);
    return 0;
}

