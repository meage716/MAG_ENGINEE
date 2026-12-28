#include "test_runtime.h"
#include <stdio.h>
#include "../examples/collector.c"

#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)
static u32 pixels[1280 * 720];

int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
    GameInput input = {0};
    Restart();
    Engine_SetButton(&input.right, true);
    Engine_SetButton(&input.space, true);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(fabsf(player_x - 116) < 0.001f && dash_cooldown > 1);
    CHECK(fabsf(dash_left - 0.11f) < 0.001f);
    for (int i = 0; i < 3; ++i) {
        Engine_BeginInputFrame(&input);
        GameUpdateAndRender(&buffer, &input, 0.05f);
    }
    CHECK(fabsf(player_x - 204.8f) < 0.01f && dash_left == 0);
    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.right, false);
    Engine_SetButton(&input.space, false);
    GameUpdateAndRender(&buffer, &input, 0);
    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.space, true);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(dash_left == 0); // Bekleme dolmadan yeniden basma.
    for (int i = 0; i < 30; ++i) {
        Engine_BeginInputFrame(&input);
        GameUpdateAndRender(&buffer, &input, 0.05f);
    }
    CHECK(dash_cooldown == 0 && dash_left == 0); // Basili tutmak yeni atilma yapmaz.
    Engine_SetButton(&input.space, false);
    Engine_SetButton(&input.space, true);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(dash_left > 0);

    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.p, true);
    f32 before_x = player_x, before_patrol = patrol_y, before_cooldown = dash_cooldown;
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(paused && player_x == before_x && patrol_y == before_patrol && dash_cooldown == before_cooldown);
    Engine_BeginInputFrame(&input);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(paused); // P basili tutulunca ac-kapa yapmaz.
    Engine_MapPointer(&input, 210, 185, 640, 360, 1280, 720);
    Engine_SetMouseLeft(&input, true);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(!paused); // Kucultulmus pencere koordinatindan devam dugmesi.

    Restart(); input = (GameInput){0};
    player_x = 530; player_y = patrol_y;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(lives == 2 && protection == 1 && status == 0);
    for (int i = 0; i < 10; ++i) GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(lives == 2 && protection > 0);
    protection = 0; player_y = patrol_y;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(lives == 1 && status == 0);
    protection = 0;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(lives == 0 && status == 2);
    Engine_MapPointer(&input, 540, 380, 1280, 720, 1280, 720);
    Engine_SetMouseLeft(&input, true);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(lives == 3 && status == 0 && score == 0 && protection == 0);

    input = (GameInput){0};
    Engine_SetButton(&input.d, true);
    Engine_SetButton(&input.right, true);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(player_x == 92); // Ayni yonun iki tusu hizi ikiye katlamaz.
    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.r, true);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(player_x == 80 && lives == 3 && !paused && dash_left == 0);
    Engine_BeginInputFrame(&input);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(player_x == 92); // R basili kalinca her kare sifirlanmaz.
    printf("PASS: %d checks; dash, cooldown, pause, lives and mouse restart.\n", checks);
    return 0;
}

