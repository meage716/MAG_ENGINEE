#include "../src/engine/mag_advanced.h"

static f32 x = 200, y = 200;

void Game(void) {
    f32 step = 300 * DeltaTime();
    x += (Held(KEY_D) - Held(KEY_A)) * step;
    y += (Held(KEY_S) - Held(KEY_W)) * step;
    Rect(x, y, 50, 50, 0x0000F0FF);
}

void Start(void) {}

