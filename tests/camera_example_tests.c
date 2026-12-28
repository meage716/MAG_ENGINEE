#include "test_runtime.h"
#include "../examples/camera_basics.c"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer b={pixels,1280,720,5120};
static GameInput in;
static void Frames(int count) { for(int i=0;i<count;++i) { GameUpdateAndRender(&b,&in,0.05f); Engine_BeginInputFrame(&in); } }
static void Use(void) { in.e.pressed=true; Frames(1); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    Frames(1); CHECK(Here()==ROOM_OFFICE && !Get(GAME,GOT_KEY) && Get(CAMERA,X)==0);
    // Klavye: masanin altindan gecip dolaba asagidan yaklas.
    in.d.is_down=true; Frames(30); in.d.is_down=false;
    in.s.is_down=true; Frames(8); in.s.is_down=false;
    in.d.is_down=true; Frames(54); in.d.is_down=false;
    in.w.is_down=true; Frames(14); in.w.is_down=false;
    Use(); CHECK(Get(GAME,GOT_KEY)==1 && Talking());
    Use(); CHECK(!Talking());
    // Kamera oyuncuyu izler ve oda kenarinda durur.
    CHECK(Place(PLAYER,2300,1100)); Frames(1);
    CHECK(Get(CAMERA,X)==2400-1280 && Get(CAMERA,Y)==1200-720);
    // Sag duvardaki kapi: ExitDoor anahtar varsa Go(Self()) ile koridora gecer.
    CHECK(Place(PLAYER,2330,580)); Use(); CHECK(Here()==ROOM_OFFICE); // gecis sonraki karede
    Frames(12); CHECK(Here()==ROOM_HALL && Get(PLAYER,X)<120 && Get(CAMERA,X)==0);
    // Koridorun sol kapisi kullanim olayi olmadan kendiliginden geri goturur.
    Use(); Frames(12);
    CHECK(Here()==ROOM_OFFICE && Get(GAME,GOT_KEY)==1 && Get(PLAYER,X)>2200);
    in.r.pressed=true; Frames(2);
    CHECK(Here()==ROOM_OFFICE && !Get(GAME,GOT_KEY) && Get(PLAYER,X)==180);
    printf("PASS: %d checks; keyboard route, camera edges, data doors both ways and restart.\n",checks);
    return 0;
}
