#include "test_runtime.h"
#include <stdio.h>
#include "../examples/collector.c"

#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)
static u32 pixels[1280 * 720];

// Gercek hareketle hedefe git; teleport sadece yukaridaki birim senaryolarinda.
static bool WalkTo(GameOffscreenBuffer* buffer, f32 target_x, f32 target_y) {
    for (int frame = 0; frame < 1000; ++frame) {
        if (status == 2) return false;
        if (status == 1 || (fabsf(player_x - target_x) < 4 && fabsf(player_y - target_y) < 4)) return true;
        GameInput input = {0};
        input.a.is_down = player_x > target_x + 2;
        input.d.is_down = player_x < target_x - 2;
        input.w.is_down = player_y > target_y + 2;
        input.s.is_down = player_y < target_y - 2;
        GameUpdateAndRender(buffer, &input, 1.0f / 60);
    }
    return false;
}

int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
    GameInput input = {0};
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(score == 0 && status == 0);
    CHECK(pixels[360 * 1280 + 90] == 0x006AE4DE);
    input.d.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(player_x == 92);
    input.d.is_down = false;

    // Acik yapay baslangiclar: parca, engel, final ve sinir kurallari.
    player_x = coin_x[0]; player_y = coin_y[0];
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(score == 1 && collected[0]);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(score == 1);
    lives = 1; // Son canla carpisma yenilgi uretmeli.
    player_x = 530; player_y = patrol_y;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(status == 2);
    f32 before = player_x;
    input.d.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(player_x == before && score == 1);
    input.d.is_down = false;
    input.r.is_down = true;
    input.r.pressed = true;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(status == 0 && score == 0 && player_x == 80 && player_y == 350);
    CHECK(!collected[0]);
    input.r.is_down = false;
    input.r.pressed = false;

    for (int i = 0; i < 5; ++i) {
        player_x = coin_x[i]; player_y = coin_y[i];
        GameUpdateAndRender(&buffer, &input, 0);
    }
    CHECK(score == 5 && status == 1);
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(status == 1 && score == 5);
    input.r.is_down = true;
    input.r.pressed = true;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(status == 0 && score == 0);
    input.r.is_down = false;
    input.r.pressed = false;
    player_x = 52; player_y = 132;
    input.a.is_down = input.w.is_down = true;
    GameUpdateAndRender(&buffer, &input, 10);
    CHECK(player_x == 52 && player_y == 132);
    CHECK(patrol_y <= 159.01f); // Kare suresi 0.05 saniye ile sinirli.
    input.a.is_down = input.w.is_down = false;
    patrol_y = 529; patrol_dir = 1;
    GameUpdateAndRender(&buffer, &input, 0.05f);
    CHECK(patrol_y == 530 && patrol_dir == -1);

    // Bastan sona 60 Hz girdilerle oynanabilir rota. Engelleri uygun anda gec.
    Restart();
    input = (GameInput){0};
    CHECK(WalkTo(&buffer, 210, 220));
    CHECK(WalkTo(&buffer, 430, 510));
    CHECK(WalkTo(&buffer, 430, 132));
    for (int i = 0; i < 400 && !(patrol_dir > 0 && patrol_y > 200); ++i)
        GameUpdateAndRender(&buffer, &input, 1.0f / 60);
    CHECK(WalkTo(&buffer, 650, 132));
    CHECK(WalkTo(&buffer, 650, 220));
    CHECK(WalkTo(&buffer, 860, 510));
    CHECK(WalkTo(&buffer, 860, 132));
    for (int i = 0; i < 400 && !(patrol_dir < 0 && 670 - patrol_y > 200); ++i)
        GameUpdateAndRender(&buffer, &input, 1.0f / 60);
    CHECK(WalkTo(&buffer, 1160, 132));
    CHECK(WalkTo(&buffer, 1160, 350));
    CHECK(status == 1 && score == 5);

    printf("PASS: %d checks; collector pickup, loss, win, restart and boundaries.\n", checks);
    return 0;
}

