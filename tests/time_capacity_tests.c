#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int ticks,actions;
// Bellek ici 60 saniyelik pencereyi dener: disk gecmisi (State) kapali.
void Start(void) { MagForgetState(); TimeTools(true); ticks=actions=0; }
void Game(void) { ++ticks; if(MagKeyPressed(KEY_F)) ++actions; }
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    static u32 pixels[64*80]; GameOffscreenBuffer buffer={pixels,64,80,256};
    GameInput input={0}; Engine_TimeFrame(&buffer,&input,0);
    for(int i=0;i<3600;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_count==3600 && ticks==3601 && !mag_time_paused);
    input.f.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(ticks==3602 && actions==1 && !mag_time_paused && mag_time_unrecorded==1);
    input=(GameInput){0};
    for(int i=0;i<60;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(ticks==3662 && mag_time_count==3600 && mag_time_unrecorded==61);
    input.time_pause.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; Engine_TimeFrame(&buffer,&input,1);
    CHECK(mag_time_paused && ticks==3662);
    input.time_next.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    CHECK(ticks==3663 && mag_time_paused && mag_time_unrecorded==62);
    input=(GameInput){0}; input.time_pause.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(!mag_time_paused && ticks==3664);
    // Tam 60. saniyeye gitmek de bastan kurmali; kayitsiz durum orada birakilmaz.
    input=(GameInput){0}; input.time_back.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0};
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0);
    CHECK(!mag_time_seeking && ticks==3601 && actions==0 && mag_time_unrecorded==0);
    CHECK(mag_time_count==3600 && mag_time_cursor==3600 && mag_time_paused);
    MagTimeSeek(&buffer,30);
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0);
    input.time_branch.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; input.f.pressed=true; Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(ticks==32 && actions==1 && mag_time_count==31 && mag_time_unrecorded==0);
    input=(GameInput){0}; input.time_reset.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    CHECK(ticks==1 && actions==0 && mag_time_count==0 && mag_time_unrecorded==0);
    printf("PASS: %d checks; full 60 second recording, live overflow, pause, seek, branch and reset.\n",checks);
    return 0;
}
