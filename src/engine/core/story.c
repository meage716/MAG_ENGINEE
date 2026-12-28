// Eski hikaye asamasi sayaci (Engine_InitStory, Engine_SetStoryStage, Engine_AdvanceStoryTo): ilk orneklerin kullandigi kucuk yardimci.
#include "../mag_engine.h"
#include <stddef.h>

bool Engine_InitStory(StoryState* story, u32 initial_stage) {
    // Once girdiyi dogrula; hata halinde hicbir alana yazma.
    if (story == NULL || initial_stage == 0) {
        return false;
    }

    story->time_ms = 0;
    story->stage_id = initial_stage;
    return true;
}

bool Engine_AdvanceStoryTo(StoryState* story, i64 target_ms) {
    // Mutlak hedef atanir; toplama ve geri sarma yapilmaz.
    if (story == NULL || target_ms < 0) {
        return false;
    }
    if (story->stage_id == 0 || story->time_ms < 0 || target_ms < story->time_ms) {
        return false;
    }

    story->time_ms = target_ms;
    return true;
}

bool Engine_SetStoryStage(StoryState* story, u32 stage_id) {
    // Saat ile asama bagimsizdir: bu islem yalniz asamayi yazar.
    if (story == NULL || stage_id == 0) {
        return false;
    }
    if (story->stage_id == 0 || story->time_ms < 0) {
        return false;
    }

    story->stage_id = stage_id;
    return true;
}
