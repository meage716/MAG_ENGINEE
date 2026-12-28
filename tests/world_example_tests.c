#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    int checks=0; CHECK(Engine_Start(1280,720) && (Here()==ROOM_OFFICE));
    CHECK(Exists(Find("cart")) && Exists(Find("service_zone")));
    CHECK(Player(400,800)); Engine_Step(NULL); CHECK(Entered(Find("service_zone")));
    Engine_Step(NULL); CHECK(MagMoving(Find("cart")));
    for(int i=0;i<160;++i) Engine_Step(NULL);
    CHECK(Arrived(Find("cart")) && MagObjectX(Find("cart"))==1100);
    CHECK(Player(300,700)); Engine_Step(NULL); Engine_Step(NULL);
    for(int i=0;i<160;++i) Engine_Step(NULL);
    CHECK(Arrived(Find("cart")) && MagObjectX(Find("cart"))==650);
    DebugView(VIEW_WORLD); Engine_Step(NULL); CHECK(mag_world_view);
    DebugView(VIEW_NONE); Engine_Step(NULL); CHECK(!mag_world_view);
    int old=Find("cart"); RoomFade(0); CHECK(Room(ROOM_HALL)); Engine_Step(NULL);
    CHECK(!Exists(old) && !MoveTo(old,100,100));
    printf("PASS: %d checks; data area events, cart return and world debug view.\n",checks);
    return 0;
}
