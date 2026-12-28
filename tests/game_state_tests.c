#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
enum Flags { REWARD };
enum Values { SCORE };
static void First(void) { RoomSize(1000,1000); Player(100,100); }
static void Second(void) { RoomSize(1000,1000); Player(200,200); }
void Start(void) { TimeTools(true); MagSetValue(SCORE,10); MagRoomFn(First); }
void Game(void) {
    if(MagKeyDown(KEY_F) && Once(REWARD)) MagAddValue(SCORE,5);
    if(MagKeyPressed(KEY_E)) MagAddValue(SCORE,-3);
    if(MagKeyPressed(KEY_P)) MagRoomFn(Second);
}
static u32 pixels[320*240];
static GameOffscreenBuffer buffer={pixels,320,240,1280};
static void Frame(GameInput input) { Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP); }
static void Finish(void) {
    GameInput quiet={0};
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&quiet,0);
}
static void Seek(int tick) { MagTimeSeek(&buffer,tick); Finish(); }
static void Swap(void) { GameInput input={0}; input.time_swap.pressed=true; Frame(input); Finish(); }
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; MagResetPackages(320,240);
    CHECK(!MagFlag(0) && MagValue(0)==0 && !MagFlag(63) && MagValue(63)==0);
    CHECK(MagSetFlag(63,true) && MagFlag(63) && MagValue(63)==0);
    CHECK(!Once(63) && MagSetFlag(63,false) && Once(63) && MagFlag(63));
    CHECK(!MagFlag(-1) && !MagFlag(MAG_STATE_LIMIT) && !Once(-1) && !Once(2*MAG_STATE_LIMIT));
    CHECK(!MagSetFlag(-1,true) && !MagSetFlag(MAG_STATE_LIMIT,true));
    CHECK(MagValue(-1)==0 && MagValue(MAG_STATE_LIMIT)==0 && !MagSetValue(MAG_STATE_LIMIT,10) && !MagAddValue(-1,2));
    CHECK(MagSetValue(63,INT64_MAX) && MagValue(63)==INT64_MAX);
    CHECK(!MagAddValue(63,1) && MagValue(63)==INT64_MAX);
    CHECK(MagAddValue(63,INT64_MIN) && MagValue(63)==-1);
    CHECK(MagSetValue(63,INT64_MIN) && !MagAddValue(63,-1) && MagValue(63)==INT64_MIN);
    CHECK(MagAddValue(63,INT64_MAX) && MagValue(63)==-1);
    CHECK(MagSetValue(63,0) && MagAddValue(63,INT64_MIN) && MagValue(63)==INT64_MIN);
    CHECK(MagAddValue(63,0) && MagValue(63)==INT64_MIN);
    CHECK(MagSetValue(63,0) && MagAddValue(63,INT64_MAX) && MagValue(63)==INT64_MAX);
    MagResetPackages(320,240); CHECK(!MagFlag(63) && MagValue(63)==0);
    GameInput key={0}; Engine_TimeFrame(&buffer,&key,0);
    CHECK(MagValue(SCORE)==10 && !MagFlag(REWARD));
    key.f.is_down=true; Frame(key); Frame(key);
    CHECK(MagValue(SCORE)==15 && MagFlag(REWARD));
    CHECK(mag_time_events[0]==MAG_EVENT_STATE && mag_time_events[1]==0);
    key=(GameInput){0}; key.e.pressed=true; Frame(key);
    CHECK(MagValue(SCORE)==12 && mag_time_events[2]==MAG_EVENT_STATE);
    key=(GameInput){0}; key.p.pressed=true; Frame(key); Frame((GameInput){0});
    CHECK(MagInRoomFn(Second) && MagValue(SCORE)==12 && MagFlag(REWARD));
    Seek(0); CHECK(!MagFlag(REWARD) && MagValue(SCORE)==10 && MagInRoomFn(First));
    key=(GameInput){0}; key.time_next_event.pressed=true; Frame(key); Finish();
    CHECK(mag_time_cursor==1 && MagFlag(REWARD) && MagValue(SCORE)==15);
    Seek(5); CHECK(MagValue(SCORE)==12 && MagFlag(REWARD) && MagInRoomFn(Second));
    Seek(0); key=(GameInput){0}; key.time_branch.pressed=true; Engine_TimeFrame(&buffer,&key,0);
    key=(GameInput){0}; key.e.pressed=true; Frame(key);
    CHECK(MagValue(SCORE)==7 && !MagFlag(REWARD));
    Swap(); CHECK(MagValue(SCORE)==12 && MagFlag(REWARD) && MagInRoomFn(Second));
    Swap(); CHECK(MagValue(SCORE)==7 && !MagFlag(REWARD) && MagInRoomFn(First));
    key=(GameInput){0}; key.time_reset.pressed=true; Frame(key);
    CHECK(MagValue(SCORE)==10 && !MagFlag(REWARD) && !mag_time_other_valid);
    printf("PASS: %d checks; flags, once, int64 overflow, room persistence and A/B replay.\n",checks);
    return 0;
}
