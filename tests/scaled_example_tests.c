#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static bool TestMovePlayerTo(f32 target,bool horizontal) {
    input=(GameInput){0};
    f32 value=horizontal ? MagPlayerX() : MagPlayerY();
    bool positive=target>value;
    if(horizontal) { input.d.is_down=positive; input.a.is_down=!positive; }
    else { input.s.is_down=positive; input.w.is_down=!positive; }
    for(int i=0;i<1000;++i) {
        value=horizontal ? MagPlayerX() : MagPlayerY();
        if(positive ? value>=target : value<=target) { input=(GameInput){0}; return true; }
        Step();
    }
    input=(GameInput){0}; return false;
}
static void PressUse(void) { input.e.pressed=true; Step(); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    const f32 scales[]={0.5f,1,2};
    for(int i=0;i<3;++i) {
        RestartGame(); input=(GameInput){0}; Step();
        CHECK(!mag_inventory_open);
        input.p.pressed=true; input.p.is_down=true; Step();
        CHECK(mag_inventory_open && mag_inventory_visible);
        Step(); CHECK(mag_inventory_open); // Holding does not repeat the toggle.
        input.p.is_down=false; Step(); CHECK(mag_inventory_open);
        input.p.pressed=true; Step(); CHECK(!mag_inventory_open && !mag_inventory_visible);
        CHECK(MagPlayerScale(scales[i]));
        CHECK(TestMovePlayerTo(700,false) && TestMovePlayerTo(880,true));
        CHECK(TestMovePlayerTo(290+25*scales[i]-mag_player.height,false));
        PressUse(); CHECK(MagHasItem(ITEM_OFFICE_KEY) && Talking()); PressUse(); CHECK(!Talking());
        CHECK(TestMovePlayerTo(600-mag_player.height,false));
        CHECK(TestMovePlayerTo(2400-32-mag_player.width-20,true));
        PressUse(); CHECK(MagTransitioning());
        for(int j=0;j<12;++j) Step();
        CHECK((Here()==ROOM_HALL) && !MagTransitioning() && !MagRoomError()[0]);
        CHECK(fabsf(MagPlayerX()-(32+mag_player.height*0.25f))<0.01f);
        CHECK(mag_direction==2 && (Get(GAME,DOOR_OPEN)!=0) && !MagHasItem(ITEM_OFFICE_KEY));
        PressUse(); for(int j=0;j<12;++j) Step();
        CHECK((Here()==ROOM_OFFICE) && (Get(GAME,DOOR_OPEN)!=0) && !MagHasItem(ITEM_OFFICE_KEY) && !MagRoomError()[0] && mag_direction==1);
        CHECK(TestMovePlayerTo(700,false) && TestMovePlayerTo(880,true));
        CHECK(TestMovePlayerTo(290+25*scales[i]-mag_player.height,false));
        PressUse(); CHECK(Talking() && !MagHasItem(ITEM_OFFICE_KEY)); PressUse();
    }
    printf("PASS: %d checks; actual room route at half, normal and double character size.\n",checks);
    return 0;
}



