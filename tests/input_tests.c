void Start(void) {}
#include "test_runtime.h"
#include <stdio.h>

static bool down, pressed, released, first_click, second_click;
static bool mouse_down, mouse_pressed, mouse_released, mouse_inside;
static f32 mouse_x, mouse_y;
void Game(void) {
    down = MagKeyDown(KEY_SPACE); pressed = MagKeyPressed(KEY_SPACE); released = MagKeyReleased(KEY_SPACE);
    mouse_down = MagMouseDown(); mouse_pressed = MagMousePressed(); mouse_released = MagMouseReleased();
    mouse_inside = MagMouseInside(); mouse_x = MouseX(); mouse_y = MouseY();
    first_click = Button(20, 20, 160, 40, "BASLA");
    second_click = Button(20, 20, 160, 40, "BASLA");
}
#define CHECK(e) do { ++checks; if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return 1; } } while (0)
static u32 pixels[200 * 100];

int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    GameInput input = {0};
    GameOffscreenBuffer buffer = {pixels, 200, 100, 200 * 4};
    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.space, true);
    Engine_SetButton(&input.space, false);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(pressed && released && !down); // Kisa dokunus kaybolmaz.
    CHECK(!input.space.was_down);
    Engine_BeginInputFrame(&input);
    CHECK(!input.space.pressed && !input.space.released);
    Engine_SetButton(&input.space, true);
    Engine_SetButton(&input.space, true);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(pressed && down && !released);
    Engine_BeginInputFrame(&input);
    Engine_SetButton(&input.space, true);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(!pressed && down && !released && input.space.was_down);
    Engine_SetButton(&input.space, false);
    Engine_SetButton(&input.space, true);
    CHECK(input.space.pressed && input.space.released && input.space.is_down);

    ButtonState* keys[] = {&input.w, &input.a, &input.s, &input.d, &input.r, &input.p,
        &input.up, &input.down, &input.left, &input.right, &input.escape, &input.mouse_left};
    for (unsigned int i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) Engine_SetButton(keys[i], true);
    input.focused = true;
    Engine_ReleaseInput(&input);
    CHECK(!input.focused && !input.mouse_inside && !input.mouse_press_inside);
    CHECK(!input.space.is_down && input.space.released && !input.space.pressed);
    for (unsigned int i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
        CHECK(!keys[i]->is_down && keys[i]->released && !keys[i]->pressed);
    Engine_BeginInputFrame(&input);
    CHECK(!input.space.released && !input.space.was_down);

    Engine_MapPointer(&input, 320, 180, 640, 360, 1280, 720);
    CHECK(input.mouse_x == 640 && input.mouse_y == 360 && input.mouse_inside);
    Engine_MapPointer(&input, -1, 0, 640, 360, 1280, 720);
    CHECK(input.mouse_x == -2 && !input.mouse_inside);
    Engine_MapPointer(&input, 640, 360, 640, 360, 1280, 720);
    CHECK(!input.mouse_inside);
    Engine_MapPointer(&input, 50, 50, 0, 0, 1280, 720);
    CHECK(!input.mouse_inside && input.mouse_x == 0 && input.mouse_y == 0);

    Engine_MapPointer(&input, 30, 30, 200, 100, 200, 100);
    Engine_SetMouseLeft(&input, true);
    Engine_SetMouseLeft(&input, false);
    Engine_MapPointer(&input, 195, 90, 200, 100, 200, 100);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(first_click && !second_click); // Ilk basma konumu; tek tik tek dugme.
    CHECK(!mouse_down && mouse_pressed && mouse_released);
    CHECK(mouse_inside && mouse_x == 195 && mouse_y == 90);
    Engine_BeginInputFrame(&input);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(!first_click && !second_click && !mouse_pressed && !mouse_released);

    // Disarida basip iceri suruklemek dugmeyi tetiklemez.
    Engine_MapPointer(&input, -10, 30, 200, 100, 200, 100);
    Engine_SetMouseLeft(&input, true);
    Engine_MapPointer(&input, 30, 30, 200, 100, 200, 100);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(!first_click && mouse_down && mouse_inside);
    Engine_ReleaseInput(&input);
    GameUpdateAndRender(&buffer, &input, 0);
    CHECK(!first_click && !mouse_down && !mouse_pressed && mouse_released);
    CHECK(!MagKeyDown(KEY_SPACE) && !MagKeyPressed(KEY_SPACE) && !MagKeyReleased(KEY_SPACE));
    CHECK(!MagMouseDown() && !MagMousePressed() && !MagMouseReleased() && !MagMouseInside());
    CHECK(MouseX() == 0 && MouseY() == 0);
    CHECK(!Button(0, 0, 20, 20, "DISARIDA"));
    printf("PASS: %d checks; input edges, focus release, pointer scale and buttons.\n", checks);
    return 0;
}

