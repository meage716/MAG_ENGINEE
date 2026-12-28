#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    int checks=0; CHECK(Engine_Start(1280,720));
    for(int i=0;i<119;++i) Engine_Step(NULL);
    CHECK(Get(GAME,SERVICE_PULSES)==0); Engine_Step(NULL);
    CHECK(Get(GAME,SERVICE_PULSES)==1 && Get(GAME,SERVICE_CODE)>=1 && Get(GAME,SERVICE_CODE)<=3);
    f32 code=Get(GAME,SERVICE_CODE); CHECK(Engine_Start(1280,720));
    for(int i=0;i<120;++i) Engine_Step(NULL);
    CHECK(Get(GAME,SERVICE_CODE)==code && Get(GAME,SERVICE_PULSES)==1);
    RoomFade(0); CHECK(Room(ROOM_HALL)); Engine_Step(NULL);
    for(int i=0;i<240;++i) Engine_Step(NULL);
    CHECK(Get(GAME,SERVICE_PULSES)==1);
    printf("PASS: %d checks; lesson Every, seeded service signal and room cleanup.\n",checks);
    return 0;
}
