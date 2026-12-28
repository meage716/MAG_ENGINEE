#include <stddef.h>
#include <stdio.h>
#include "../src/engine/mag_engine.h"
/* Same unity-build convention as MAG Engine. */
#include "../src/engine/core/story.c"

#define CHECK(expression) do { \
    ++checks; \
    if (!(expression)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

static bool StoryEqual(StoryState a, StoryState b) {
    return a.time_ms == b.time_ms && a.stage_id == b.stage_id;
}

int main(void) {
    int checks = 0;
    StoryState story = {0};
    StoryState before;

    /* This is also the exact three-call example in the lesson. */
    CHECK(Engine_InitStory(&story, 1));
    CHECK(story.time_ms == 0 && story.stage_id == 1);
    CHECK(Engine_AdvanceStoryTo(&story, 10000));
    CHECK(story.time_ms == 10000 && story.stage_id == 1);
    CHECK(Engine_SetStoryStage(&story, 2));
    CHECK(story.time_ms == 10000 && story.stage_id == 2);

    before = story;
    CHECK(Engine_AdvanceStoryTo(&story, 10000));
    CHECK(StoryEqual(story, before));
    CHECK(!Engine_AdvanceStoryTo(&story, 9999));
    CHECK(StoryEqual(story, before));
    CHECK(!Engine_AdvanceStoryTo(&story, -1));
    CHECK(StoryEqual(story, before));
    CHECK(!Engine_SetStoryStage(&story, 0));
    CHECK(StoryEqual(story, before));
    CHECK(!Engine_InitStory(&story, 0));
    CHECK(StoryEqual(story, before));

    CHECK(!Engine_InitStory(NULL, 1));
    CHECK(!Engine_AdvanceStoryTo(NULL, 10000));
    CHECK(!Engine_SetStoryStage(NULL, 1));

    CHECK(Engine_AdvanceStoryTo(&story, INT64_MAX));
    CHECK(story.time_ms == INT64_MAX && story.stage_id == 2);
    CHECK(Engine_AdvanceStoryTo(&story, INT64_MAX));
    CHECK(Engine_SetStoryStage(&story, UINT32_MAX));
    CHECK(story.time_ms == INT64_MAX && story.stage_id == UINT32_MAX);
    CHECK(Engine_SetStoryStage(&story, 1));
    CHECK(story.time_ms == INT64_MAX && story.stage_id == 1);

    story.time_ms = -1;
    before = story;
    CHECK(!Engine_AdvanceStoryTo(&story, 10000));
    CHECK(!Engine_SetStoryStage(&story, 2));
    CHECK(StoryEqual(story, before));
    story.time_ms = 0;
    story.stage_id = 0;
    before = story;
    CHECK(!Engine_AdvanceStoryTo(&story, 10000));
    CHECK(!Engine_SetStoryStage(&story, 2));
    CHECK(StoryEqual(story, before));

    CHECK(Engine_InitStory(&story, 1));
    CHECK(story.time_ms == 0 && story.stage_id == 1);
    printf("PASS: %d checks; clock and stage are independent.\n", checks);
    return 0;
}
