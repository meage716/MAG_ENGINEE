#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int calls,presses,room_builds;
static void TestRoom(void) { ++room_builds; MagRoomLayout("rooms/office.mag"); }
void Start(void) { calls=presses=room_builds=0; TimeTools(true); MagRoomFn(TestRoom); }
void Game(void) { ++calls; Walk(); if(MagKeyPressed(KEY_F)) ++presses; }
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static void FinishSeek(void) {
    GameInput input={0};
    for(int i=0;i<200 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0);
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; GameInput input={0};
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_count==0 && calls==1 && room_builds==1);
    input.s.is_down=true; input.f.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP/2);
    CHECK(mag_time_count==0 && presses==0);
    input.f.pressed=false;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP/2);
    CHECK(mag_time_count==1 && presses==1 && MagPlayerY()>320);
    for(int i=0;i<120;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_count==121 && presses==1);
    f32 original_y=MagPlayerY(); int original_calls=calls;
    input=(GameInput){0}; input.time_pause.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_paused);
    input=(GameInput){0}; input.d.is_down=true; input.f.pressed=true;
    Engine_TimeFrame(&buffer,&input,2);
    CHECK(calls==original_calls && presses==1 && MagPlayerY()==original_y);
    input=(GameInput){0}; input.time_back.pressed=true;
    Engine_TimeFrame(&buffer,&input,0); FinishSeek();
    CHECK(mag_time_cursor==120 && mag_time_count==121 && room_builds==1);
    CHECK(calls==original_calls-1 && MagPlayerY()<original_y);
    input=(GameInput){0}; input.time_next.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_cursor==121 && MagPlayerY()==original_y && calls==original_calls && presses==1);
    // Film seridine tikla: kaydin yarisina git.
    input=(GameInput){0}; input.mouse_left.pressed=true; input.mouse_press_inside=true;
    input.mouse_press_x=640; input.mouse_press_y=708;
    Engine_TimeFrame(&buffer,&input,0); FinishSeek();
    CHECK(mag_time_cursor==61 && mag_time_paused);
    f32 branch_y=MagPlayerY();
    input=(GameInput){0}; input.time_branch.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_count==61 && mag_time_branches==1 && !mag_time_paused);
    input=(GameInput){0}; input.w.is_down=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_count==62 && MagPlayerY()<branch_y);
    // Dallanmis akisin yeniden yurutulmesi ayni konumu uretir.
    f32 changed_y=MagPlayerY();
    MagTimeSeek(&buffer,0); FinishSeek();
    CHECK(mag_time_cursor==0 && MagPlayerY()==320 && presses==0);
    MagTimeSeek(&buffer,62); FinishSeek();
    CHECK(MagPlayerY()==changed_y && presses==1 && room_builds==1);
    // Gecmiste F5 eski girdileri oynatir; F8 olmadan gelecek silinmez.
    MagTimeSeek(&buffer,61); FinishSeek();
    input=(GameInput){0}; input.time_pause.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_cursor==62 && mag_time_count==62 && MagPlayerY()==changed_y);
    input=(GameInput){0}; input.time_reset.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_count==0 && mag_time_branches==0 && MagPlayerY()==320 && presses==0);
    // Dokumandaki duraklat + F7: canli girdilerle tek adim.
    input=(GameInput){0}; input.time_pause.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; input.time_next.pressed=true; input.s.is_down=true;
    Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_cursor==1 && mag_time_paused && MagPlayerY()>320);
    printf("PASS: %d checks; pause, fixed ticks, pending input, rewind, seek, branch and replay.\n",checks);
    return 0;
}
