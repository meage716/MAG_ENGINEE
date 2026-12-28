#include "test_runtime.h"
#include "../examples/room_basics.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static u32 pixels[1280*720];
static GameOffscreenBuffer b={pixels,1280,720,5120};
static GameInput in;
static void Frames(int count) {
    for(int i=0;i<count;++i) { GameUpdateAndRender(&b,&in,0.05f); Engine_BeginInputFrame(&in); }
}
static void Use(void) { in.e.pressed=true; Frames(1); }
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    Frames(1);
    CHECK(!key && !finished);
    // Public keyboard route: pass below desk, approach cabinet from below.
    in.d.is_down=true; Frames(30); in.d.is_down=false;
    CHECK(MagPlayerX()==400); // Feet hit the desk at x=430; actor width is 30.
    in.s.is_down=true; Frames(8); in.s.is_down=false;
    in.d.is_down=true; Frames(54); in.d.is_down=false;
    in.w.is_down=true; Frames(14); in.w.is_down=false;
    Use();
    CHECK(key && Talking());
    Use(); CHECK(!Talking());
    in.d.is_down=true; Frames(27); in.d.is_down=false;
    in.w.is_down=true; Frames(10); in.w.is_down=false;
    Use(); CHECK(finished && Talking());
    in.r.pressed=true; Frames(2);
    CHECK(!key && !finished && !Talking() && MagPlayerX()==180);
    printf("PASS: %d checks; room lesson, keyboard exploration, key and exit.\n",checks);
    return 0;
}


