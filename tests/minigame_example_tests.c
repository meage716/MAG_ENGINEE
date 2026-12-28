#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
static bool MiniWonAt(const char* name) { int o=Find(name); for(int i=0;i<mag_binding_count;++i) if(mag_bindings[i].active && mag_bindings[i].builtin==1 && mag_bindings[i].object==o) return mag_bindings[i].last!=0; return false; }
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput in;
static void Step(void) { GameUpdateAndRender(&buffer,&in,0.05f); Engine_BeginInputFrame(&in); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step(); CHECK(Room(ROOM_HALL)); for(int i=0;i<12;++i) Step();
    CHECK((Here()==ROOM_HALL)); CHECK(Player(710,450));
    in.e.pressed=true; Step(); CHECK(MiniActive() && mag_mini==MINI_SAFE);
    CHECK(mag_mini_tries==4); // Opening E did not submit an attempt.
    in.d.is_down=true; for(int i=0;i<28;++i) Step(); in.d.is_down=false;
    in.e.pressed=true; Step(); CHECK(!MiniActive());
    Step(); CHECK(MiniWonAt("safe") && ItemCount(ITEM_BATTERY)==3 && Talking());
    in.e.pressed=true; Step(); Step();
    in.e.pressed=true; Step(); CHECK(!MiniActive() && ItemCount(ITEM_BATTERY)==3);
    RestartGame(); Step(); CHECK(!MiniWonAt("safe") && ItemCount(ITEM_BATTERY)==2);
    printf("PASS: %d checks; room interaction, opening input, one reward and restart.\n",checks);
    return 0;
}
