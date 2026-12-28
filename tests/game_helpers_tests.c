void Start(void) {}
#include "test_runtime.h"
#include <stdio.h>
#include <math.h>

static f32 seen_axis;
static bool seen_restart;
void Game(void) {
    seen_axis = Axis(KEY_A, KEY_D);
    seen_restart = MagKeyDown(KEY_R);
    Text(0, 0, 0x00ABCDEF, "A");
    Text(-200, -200, 1, "OFFSCREEN");
    Text(0, 0, 1, NULL);
}
#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    CHECK(Clamp(-1, 0, 10) == 0);
    CHECK(Clamp(20, 0, 10) == 10);
    CHECK(Clamp(5, 0, 10) == 5);
    CHECK(isnan(Clamp(5, 10, 0)));
    CHECK(isnan(Clamp(NAN, 0, 10)));
    CHECK(Overlap(0, 0, 10, 10, 9, 9, 5, 5));
    CHECK(!Overlap(0, 0, 10, 10, 10, 0, 5, 5));
    CHECK(!Overlap(0, 0, 0, 10, 0, 0, 5, 5));
    CHECK(!Overlap(NAN, 0, 10, 10, 0, 0, 5, 5));
    CHECK(Overlap(-10, -10, 20, 20, -5, -5, 1, 1));
    u32 guarded[258] = {0};
    guarded[0] = guarded[257] = 0x123456;
    GameOffscreenBuffer buffer = {guarded + 1, 16, 16, 64};
    GameInput input = {0};
    CHECK(Axis(KEY_A, KEY_D) == 0);
    input.d.is_down = input.r.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(seen_axis == 1 && seen_restart);
    CHECK(guarded[1 + 2] == 0x00ABCDEF); // A'nin ust cizgisi.
    CHECK(guarded[1] == 0x00111111); // A'nin sol ust boslugu.
    CHECK(guarded[0] == 0x123456 && guarded[257] == 0x123456);
    input.a.is_down = true;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(seen_axis == 0);
    input.d.is_down = false;
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(seen_axis == -1);
    printf("PASS: %d checks; axis, clamp, overlap and bitmap text.\n", checks);
    return 0;
}

