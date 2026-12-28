#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static void First(void) { RoomSize(1000,1000); Player(100,100); }
static void Second(void) { RoomSize(1000,1000); Player(200,200); }
void Start(void) { TimeTools(true); MagPlayerHealth(100); Item(0); MagRoomFn(First); }
void Game(void) {
    Walk();
    if(MagKeyPressed(KEY_F)) MagTakeItem(0);
    if(MagKeyPressed(KEY_E)) MagHurt(1);
    if(MagKeyPressed(KEY_P)) MagRoomFn(Second);
}
static u32 pixels[320*240];
static GameOffscreenBuffer buffer={pixels,320,240,1280};
static void Frame(GameInput input) { Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP); }
static void Finish(void) {
    GameInput quiet={0};
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&quiet,0);
}
static void Swap(void) { GameInput key={0}; key.time_swap.pressed=true; Frame(key); Finish(); }
static void Fork(void) { GameInput key={0}; key.time_branch.pressed=true; Engine_TimeFrame(&buffer,&key,0); }
static void Seek(int tick) { MagTimeSeek(&buffer,tick); Finish(); }
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; GameInput key={0}; Engine_TimeFrame(&buffer,&key,0);
    Swap(); CHECK(!mag_time_other_valid && mag_time_cursor==0 && mag_time_notice[0]);
    Frame((GameInput){0});
    key.f.pressed=true; Frame(key);
    key=(GameInput){0}; key.e.pressed=true; Frame(key);
    key=(GameInput){0}; key.p.pressed=true; Frame(key);
    Frame((GameInput){0});
    CHECK(mag_time_count==5 && MagInRoomFn(Second) && MagHealth()==99 && ItemCount(0)==1);
    CHECK(mag_time_events[1]==MAG_EVENT_ITEM && mag_time_events[2]==MAG_EVENT_HIT && mag_time_events[4]==MAG_EVENT_ROOM);
    Seek(1); Fork();
    CHECK(mag_time_other_valid && mag_time_is_b && mag_time_count==1 && mag_time_other_count==5);
    key=(GameInput){0}; key.f.pressed=true; Frame(key); Frame(key);
    CHECK(ItemCount(0)==2 && MagHealth()==100 && MagInRoomFn(First) && mag_time_count==3);
    Swap(); CHECK(!mag_time_is_b && mag_time_cursor==5 && ItemCount(0)==1 && MagHealth()==99 && MagInRoomFn(Second));
    Swap(); CHECK(mag_time_is_b && mag_time_cursor==3 && ItemCount(0)==2 && MagHealth()==100 && MagInRoomFn(First));
    // B'yi yeniden catallamak A'yi ezmez; eski ITEM isareti yeni HIT ile degisir.
    Seek(1); Fork(); key=(GameInput){0}; key.e.pressed=true; Frame(key);
    CHECK(mag_time_count==2 && mag_time_events[1]==MAG_EVENT_HIT && ItemCount(0)==0);
    Swap(); CHECK(mag_time_count==5 && ItemCount(0)==1 && MagInRoomFn(Second));
    Seek(0); key=(GameInput){0}; key.time_next_event.pressed=true; Frame(key); Finish();
    CHECK(mag_time_cursor==2 && ItemCount(0)==1);
    Frame(key); Finish(); CHECK(mag_time_cursor==3 && MagHealth()==99);
    Frame(key); Finish(); CHECK(mag_time_cursor==5 && MagInRoomFn(Second));
    Frame(key); CHECK(mag_time_cursor==5 && mag_time_notice[0]);
    key=(GameInput){0}; key.time_previous_event.pressed=true; Frame(key); Finish();
    CHECK(mag_time_cursor==3);
    // Kayitsiz canli durumu F10 ile sessizce kaybetme.
    mag_time_unrecorded=1; int count=mag_time_count;
    Swap(); CHECK(mag_time_unrecorded==1 && mag_time_count==count && mag_time_notice[0]);
    mag_time_unrecorded=0;
    key=(GameInput){0}; key.time_reset.pressed=true; Frame(key);
    CHECK(!mag_time_other_valid && !mag_time_is_b && mag_time_count==0 && ItemCount(0)==0);
    // Yeni kisayollar odak kaybinda takili kalmaz ve oyun gunlugune sizmaz.
    key=(GameInput){0}; key.time_swap.is_down=key.time_swap.pressed=true;
    key.time_next_event.is_down=key.time_next_event.pressed=true;
    Engine_ReleaseInput(&key); CHECK(!key.time_swap.is_down && !key.time_next_event.pressed);
    key.time_swap.pressed=true; GameInput merged={0}; MagTimeMerge(&merged,&key);
    CHECK(!merged.time_swap.pressed);
    printf("PASS: %d checks; preserved A/B branches, markers, event navigation and reset.\n",checks);
    return 0;
}
