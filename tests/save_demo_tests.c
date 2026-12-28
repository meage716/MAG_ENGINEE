#include "test_runtime.h"
#include "../examples/ready.c"
#include "../tools/probe_state.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
static u32 pixels[1280*720]; static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
int main(void) {
    int checks=0; CHECK(Engine_Start(1280,720)); CHECK(!MagProjectError()[0]);
    CHECK(Engine_Step(NULL)); CHECK(SaveGame("office") && Pump());
    uint64_t office=MagProbeHash(); int desk=Find("desk");
    GameInput move={0}; move.d.is_down=true; for(int i=0;i<20;++i) CHECK(Engine_Step(&move));
    CHECK(LoadGame("office") && Pump()); CHECK(MagProbeHash()==office && Find("desk")==desk && Exists(desk)); // kararli tutamac CHECK(Engine_Draw(&buffer));
    CHECK(RoomFade(400)); CHECK(Room(ROOM_ARENA)); CHECK(Engine_Step(NULL));
    uint64_t transition=MagProbeHash(); CHECK(SaveGame("fade") && Pump());
    for(int i=0;i<50;++i) CHECK(Engine_Step(NULL));
    CHECK(LoadGame("fade") && Pump()); CHECK(MagProbeHash()==transition && MagTransitioning());
    for(int i=0;i<50;++i) CHECK(Engine_Step(NULL)); CHECK((Here()==ROOM_ARENA));
    GameInput hit={0}; hit.mouse_left.pressed=true; hit.mouse_inside=true; hit.mouse_x=700; hit.mouse_y=420;
    CHECK(Engine_Step(&hit)); uint64_t combat=MagProbeHash(); CHECK(SaveGame("combat") && Pump());
    for(int i=0;i<20;++i) CHECK(Engine_Step(NULL));
    CHECK(LoadGame("combat") && Pump()); CHECK(MagProbeHash()==combat && Exists(Find("boss")) && Exists(Find("guard"))); CHECK(Engine_Draw(&buffer));
    CHECK(RoomFade(0)); CHECK(Room(ROOM_HALL)); CHECK(Engine_Step(NULL)); CHECK(MiniStart(MINI_SAFE));
    CHECK(SaveGame("mini-demo") && Pump()); uint64_t mini=MagProbeHash(); MagMiniFinish(3);
    CHECK(LoadGame("mini-demo") && Pump()); CHECK(MagProbeHash()==mini && MiniActive()); CHECK(Engine_Draw(&buffer));
    size_t bytes=0; u8* snapshot=MagMakeSnapshot(&bytes); CHECK(snapshot!=NULL); free(snapshot);
    printf("PASS: %d checks; demo sprites/animation, room fade, combat, mini-game. Snapshot %zu bytes.\n",checks,bytes);
    return 0;
}
