void Start(void) {}
#include "test_runtime.h"
#include <stdio.h>
#include <math.h>

static int scene;
static int calls;
static bool keys_ok;
static f32 seen_dt;

// Motor API sozlesmesini kullanan sabit test oyunu.
void Game(void) {
    ++calls;
    seen_dt = DeltaTime();
    keys_ok = MagKeyDown(KEY_D) && !MagKeyDown(KEY_A) &&
              MagKeyDown(KEY_W) && !MagKeyDown(KEY_S) && !MagKeyDown((MagKey)99);
    if (scene == 1) {
        Clear(0x00123456);
        Rect(-2, -2, 4, 4, 0x00ABCDEF);
        Rect(6, 4, 50, 50, 0x0000FF00);
    }
    if (scene == 2) {
        Rect(-100, -100, 5, 5, 1);
        Rect(8, 6, 1, 1, 1);
        Rect(0, 0, -1, 5, 1);
        Rect(0, 0, 5, 0, 1);
        Rect(NAN, 0, 5, 5, 1);
        Rect(0, 0, INFINITY, 5, 1);
    }
}

#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)

int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    u32 guarded[50] = {0};
    guarded[0] = guarded[49] = 0x00FEDCBA;
    GameOffscreenBuffer buffer = {guarded + 1, 8, 6, 32};
    GameInput input = {0};
    input.d.is_down = input.w.is_down = true;
    CHECK(DeltaTime() == 0 && !MagKeyDown(KEY_D));
    Clear(1);
    Rect(0, 0, 100, 100, 1);
    CHECK(guarded[1] == 0);
    GameUpdateAndRender(&buffer, &input, 0.25f);
    CHECK(calls == 1 && keys_ok && seen_dt == 0.25f);
    CHECK(guarded[1] == 0x00111111 && guarded[48] == 0x00111111);
    CHECK(DeltaTime() == 0 && !MagKeyDown(KEY_D));
    scene = 1;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(guarded[1] == 0x00ABCDEF && guarded[10] == 0x00ABCDEF);
    CHECK(guarded[3] == 0x00123456 && guarded[17] == 0x00123456);
    CHECK(guarded[39] == 0x0000FF00 && guarded[48] == 0x0000FF00);
    CHECK(guarded[0] == 0x00FEDCBA && guarded[49] == 0x00FEDCBA);
    scene = 2;
    GameUpdateAndRender(&buffer, NULL, -1);
    CHECK(seen_dt == 0 && !keys_ok);
    for (int i = 1; i <= 48; ++i) CHECK(guarded[i] == 0x00111111);
    CHECK(guarded[0] == 0x00FEDCBA && guarded[49] == 0x00FEDCBA);
    GameUpdateAndRender(&buffer, NULL, NAN);
    CHECK(seen_dt == 0);
    int previous_calls = calls;
    GameUpdateAndRender(NULL, &input, 0);
    buffer.pitch = 1;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(calls == previous_calls);
    printf("PASS: %d checks; short API, clipping, context and invalid input.\n", checks);
    return 0;
}

