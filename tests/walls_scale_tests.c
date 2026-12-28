#include "test_runtime.h"
#include <stdio.h>
static int mark,door;
static bool activated;
static void B(void);
static void A(void) {
    RoomSize(2400,1200); RoomPosition(0,0); RoomWalls(); Background(0x223344);
    Player(600,500); mark=Prop(1000,400,60,40); door=MagDoorFn(SIDE_RIGHT,600,B);
}
static void B(void) {
    RoomSize(1800,1200); RoomPosition(2400,0); RoomWalls(); Background(0x445566);
    Player(220,560); door=MagDoorFn(SIDE_LEFT,600,A);
}
void Start(void) { MagCameraFollow(); RoomFade(200); MagRoomFn(A); }
void Game(void) { Walk(); Run(); activated=MagInRoomFn(A) && Interact(mark); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput in;
static void Step(void) { GameUpdateAndRender(&buffer,&in,0.05f); Engine_BeginInputFrame(&in); }
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    Step();
    CHECK(MagInRoomFn(A) && !MagTransitioning() && mag_wall==32);
    CHECK(!MagRoomError()[0] && door>=0);
    CHECK(!RoomFade(-1) && !RoomFade(2001) && !RoomPosition(INFINITY,0));
    CHECK(MagDoorFn(SIDE_LEFT,0,B)==-1 && MagDoorFn((MagSide)9,400,B)==-1);
    CHECK(!Travel(-1) && !Travel(door)); // Not near the door.
    CHECK(Player(865,380)); in.e.pressed=true;
    GameUpdateAndRender(&buffer,&in,0);
    CHECK(!activated); // 120 units from target; baseline reach is 70.
    CHECK(MagPlayerScale(2) && MagCameraZoom()==0.5f);
    CHECK(MagPlayerX()==850 && MagPlayerY()==340); // Feet/center preserved.
    GameUpdateAndRender(&buffer,&in,0);
    CHECK(activated); // Reach is now 140, no UseRange retuning.
    CHECK(MagPropScale(mark,2));
    CHECK(mag_props[MagObjectIndex(mark)].x==970 && mag_props[MagObjectIndex(mark)].y==360 && mag_props[MagObjectIndex(mark)].w==120);
    CHECK(MagPropScale(mark,2) && mag_props[MagObjectIndex(mark)].w==120); // Absolute, not compounded.
    CHECK(!MagPropScale(door,2) && !MagPropScale(mark,NAN));
    CHECK(!MagPlayerScale(0) && !MagPlayerScale(9));
    in=(GameInput){0}; in.d.is_down=true; f32 old_x=MagPlayerX(); Step();
    CHECK(fabsf((MagPlayerX()-old_x)*MagCameraZoom()-12)<0.01f); // Constant screen pace.
    in=(GameInput){0};
    CHECK(Player(32,100)); CHECK(!MagPlayerScale(4)); // Would expand through left wall.
    CHECK(MagPlayerScale(1));
    CHECK(Player(1,1)); Step();
    CHECK(MagPlayerX()==32 && MagPlayerY()==32); // Walls clamp interior.
    CHECK(Player(2340,560));
    in.d.is_down=true; for(int i=0;i<5;++i) Step();
    CHECK(MagPlayerX()==2338); // 2400 - wall32 - body30; no walking through wall.
    in=(GameInput){0};
    CHECK(Travel(door) && MagTransitioning() && !MagRoomFn(A));
    CHECK(!RoomFade(0));
    f32 source_x=MagPlayerX(); in.d.is_down=true; in.e.pressed=true;
    Step(); CHECK(MagInRoomFn(A) && MagPlayerX()==source_x && mag_fade_amount>0 && mag_fade_amount<1);
    CHECK(pixels[300*1280+300]!=0 && pixels[300*1280+300]!=0x223344);
    Step(); Step(); Step();
    CHECK(MagInRoomFn(B) && mag_fade_amount==1 && mag_room_x==2400);
    CHECK(MagPlayerX()==42 && MagPlayerY()==560 && !MagRoomError()[0]);
    bool black=true; for(int i=0;i<1280*720;++i) if(pixels[i]) black=false;
    CHECK(black); // Destination is first rendered completely black, never mixed with source.
    Step(); CHECK(MagPlayerX()==42 && mag_fade_amount<1 && mag_fade_amount>0);
    in=(GameInput){0}; for(int i=0;i<5;++i) Step();
    CHECK(!MagTransitioning() && MagPlayerX()==42 && mag_prop_count==1);
    CHECK(Travel(door)); for(int i=0;i<9;++i) Step();
    CHECK(MagInRoomFn(A) && MagPlayerX()==2328 && MagPlayerY()==560 && !MagRoomError()[0]);
    CHECK(Travel(door)); Step(); RestartGame(); Step();
    CHECK(MagInRoomFn(A) && !MagTransitioning() && mag_fade_amount==0 && MagPlayerX()==600);
    printf("PASS: %d checks; walls, adjacent portals, fades and body-relative interaction/camera.\n",checks);
    return 0;
}
