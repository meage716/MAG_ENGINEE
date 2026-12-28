#include "../src/engine/mag_engine.h"

// Dosya kapsamindaki static veriler kareler arasinda yasamaya devam eder.
static f32 player_x = 200.0f;
static f32 player_y = 200.0f;
static StoryState lesson_story = {0};
static bool lesson_initialized = false;
static bool lesson_ok = true;

void GameUpdateAndRender(GameOffscreenBuffer* buffer, GameInput* input, f32 delta_time) {
    // Baslatma her karede yapilirsa saat ve asama surekli sifirlanir.
    if (!lesson_initialized) {
        lesson_ok = Engine_InitStory(&lesson_story, 1);
        lesson_initialized = true;
    }

    // Piksel/saniye * saniye = bu karede gidilecek piksel miktari.
    f32 speed = 500.0f * delta_time; 
    if (input->w.is_down) player_y -= speed;
    if (input->s.is_down) player_y += speed;
    if (input->a.is_down) player_x -= speed;
    if (input->d.is_down) player_x += speed;
    if (player_x < 0) player_x = 0;
    if (player_y < 0) player_y = 0;
    if (player_x + 50 > buffer->width) player_x = buffer->width - 50.0f;
    if (player_y + 50 > buffer->height) player_y = buffer->height - 50.0f;

    // Ornek oyun kurali: ilk cizgi saati, ikinci cizgi asamayi degistirir.
    // Bunlar ders icin acik esiklerdir; otomatik akan saat veya fizik degildir.
    if (lesson_ok && player_x >= 400.0f && lesson_story.time_ms < 10000) {
        lesson_ok = Engine_AdvanceStoryTo(&lesson_story, 10000);
    }
    if (lesson_ok && player_x >= 800.0f && lesson_story.stage_id == 1) {
        lesson_ok = Engine_SetStoryStage(&lesson_story, 2);
    }

    Engine_ClearBackground(buffer, 0x00111111); 

    // Isaret cizgileri ve oyuncu: arkadan one dogru cizilir.
    Engine_DrawRectangle(buffer, 400.0f, 100.0f, 404.0f, 680.0f, 0x00444444);
    Engine_DrawRectangle(buffer, 800.0f, 100.0f, 804.0f, 680.0f, 0x00444444);
    Engine_DrawRectangle(buffer, player_x, player_y, player_x + 50.0f, player_y + 50.0f, 0x0000F0FF); 

    // Ust cubuk: bos = 0 ms; dolu = 10000 ms. Alttaki iki kutu: asama 1/2.
    Engine_DrawRectangle(buffer, 20.0f, 20.0f, 220.0f, 32.0f, 0x00444444);
    if (lesson_story.time_ms == 10000) {
        Engine_DrawRectangle(buffer, 20.0f, 20.0f, 220.0f, 32.0f, 0x0022CC88);
    }
    u32 stage_one_color = lesson_story.stage_id == 1 ? 0x0022CC88 : 0x00444444;
    u32 stage_two_color = lesson_story.stage_id == 2 ? 0x0022CC88 : 0x00444444;
    Engine_DrawRectangle(buffer, 20.0f, 44.0f, 44.0f, 68.0f, stage_one_color);
    Engine_DrawRectangle(buffer, 56.0f, 44.0f, 80.0f, 68.0f, stage_two_color);

    // Bir motor cagrisi reddedilirse sonucu gizlemek yerine kirmizi goster.
    if (!lesson_ok) {
        Engine_DrawRectangle(buffer, 20.0f, 20.0f, 220.0f, 32.0f, 0x00DD3344);
    }
}
