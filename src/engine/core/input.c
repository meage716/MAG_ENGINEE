// Girdi: platformun bildirdigi tus ve fare olaylari (Engine_SetButton, Engine_SetMouseLeft), kare basi hazirlik,
// pencere noktasini oyun tamponuna cevirme (Engine_ViewRect, Engine_MapPointer). Platform katmani ve testler cagirir.
#include "../mag_engine.h"
#include <stddef.h>
#include <math.h>

void Engine_SetButton(ButtonState* button, bool down) {
    if (button == NULL || button->is_down == down) return;
    button->is_down = down;
    if (down)
        button->pressed = true;
    else
        button->released = true;
}

static void MagPrepareButtons(GameInput* input, bool release) {
    ButtonState* buttons[MAG_KEY_SLOTS + 9];
    unsigned int count = 0;
    for (int k = 0; k < MAG_KEY_SLOTS; ++k) buttons[count++] = &input->keys[k];
    ButtonState* tools[] = {&input->time_pause,  &input->time_back,           &input->time_next,
                            &input->time_branch, &input->time_reset,          &input->combat_view,
                            &input->time_swap,   &input->time_previous_event, &input->time_next_event};
    for (unsigned int k = 0; k < sizeof(tools) / sizeof(tools[0]); ++k) buttons[count++] = tools[k];
    for (unsigned int i = 0; i < count; ++i) {
        ButtonState* b = buttons[i];
        if (release) {
            Engine_SetButton(b, false);
            b->pressed = false; // Odak kaybindan onceki eylemi de iptal et.
        } else {
            b->was_down = b->is_down;
            b->pressed = b->released = false;
        }
    }
}

void Engine_BeginInputFrame(GameInput* input) {
    if (input == NULL) return;
    input->story_choice = 0;
    input->story_tagged = 0;
    MagPrepareButtons(input, false);
    input->mouse_press_inside = false;
}

void Engine_ReleaseInput(GameInput* input) {
    if (input == NULL) return;
    MagPrepareButtons(input, true);
    input->mouse_inside = input->mouse_press_inside = false;
    input->focused = false;
    input->move_percent = input->move_angle = 0;
}

// Pencerede oyun alani (22.4a): oran korunur, kalan kenar siyah. Ayar "upscale integer" ise olcek 1 ve ustunde tam sayi kat
// (piksel sanati keskin kalir). Cizim (yazilim ve D3D11) ve fare ayni dikdortgeni kullanir.
static int mag_view_upscale; // 0 fit, 1 integer (ayar dosyasi; oyuncu tercihi gibi, kayda girmez)
void Engine_ViewRect(int client_w, int client_h, int game_w, int game_h, int rect[4]) {
    rect[0] = rect[1] = 0;
    rect[2] = client_w;
    rect[3] = client_h;
    if (client_w <= 0 || client_h <= 0 || game_w <= 0 || game_h <= 0) return;
    double sx = (double)client_w / game_w, sy = (double)client_h / game_h, s = sx < sy ? sx : sy;
    if (mag_view_upscale && s >= 1) s = floor(s);
    rect[2] = (int)(game_w * s + 0.5);
    rect[3] = (int)(game_h * s + 0.5);
    if (rect[2] > client_w) rect[2] = client_w;
    if (rect[3] > client_h) rect[3] = client_h;
    rect[0] = (client_w - rect[2]) / 2;
    rect[1] = (client_h - rect[3]) / 2;
}
void Engine_MapPointer(GameInput* input, int x, int y, int client_w, int client_h, int game_w, int game_h) {
    if (input == NULL) return;
    input->mouse_inside = false;
    input->mouse_x = input->mouse_y = 0;
    if (client_w <= 0 || client_h <= 0 || game_w <= 0 || game_h <= 0) return;
    int view[4];
    Engine_ViewRect(client_w, client_h, game_w, game_h, view);
    input->mouse_x = (f32)((double)(x - view[0]) * game_w / view[2]);
    input->mouse_y = (f32)((double)(y - view[1]) * game_h / view[3]);
    input->mouse_inside = x >= view[0] && y >= view[1] && x < view[0] + view[2] && y < view[1] + view[3];
}

void Engine_SetMouseLeft(GameInput* input, bool down) {
    if (input == NULL) return;
    if (down && !input->mouse_left.is_down && !input->mouse_left.pressed) {
        input->mouse_press_x = input->mouse_x;
        input->mouse_press_y = input->mouse_y;
        input->mouse_press_inside = input->mouse_inside;
    }
    Engine_SetButton(&input->mouse_left, down);
}
