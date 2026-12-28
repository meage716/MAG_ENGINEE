#include "test_runtime.h"
#include "../tools/probe_state.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int calls,sequence,repeat,second;
static bool recording;
static void Count(void) { ++calls; }
static void One(void) { sequence=sequence*10+1; }
static void Two(void) { sequence=sequence*10+2; }
static void CancelNext(void) { One(); Cancel(second); }
static void SelfCancel(void) { ++calls; Cancel(repeat); }
static void Chain(void) { ++calls; After(1,Count); }
static void Speak(void) { ++calls; Say("WAIT"); }
static void NewRoom(void) { Player(100,100); }
static void TravelNow(void) { MagRoomFn(NewRoom); }
void Start(void) { MagForgetState(); TimeTools(recording); RandomSeed(42); Player(100,100); calls=sequence=0; MiniGame(0,MINI_LOCK); }
void Game(void) { if(MagKeyPressed(KEY_E) && !Talking()) MagAddValue(0,1); }
static void Steps(int n) { for(int i=0;i<n;++i) Engine_Step(NULL); }
static u32 pixels[320*240];
static GameOffscreenBuffer buffer={pixels,320,240,1280};
int main(void) {
    int checks=0; CHECK(Engine_Start(320,240));
    CHECK(Time()==0 && VisualTime()==0 && MagStoryTime()==0);
    Steps(60); CHECK(Time()==1000 && VisualTime()==1000 && MagStoryTime()==0);
    CHECK(MagStoryTimeTo(750) && MagStoryStageSet(2) && MagStoryTime()==750 && MagStoryStage()==2);
    CHECK(Say("WAIT")); Steps(60); CHECK(Time()==1000 && VisualTime()==2000);
    GameInput in={0}; in.e.pressed=true; Engine_Step(&in); CHECK(Time()==1000 && !Talking());
    Steps(1); CHECK(Time()==1016);
    CHECK(MiniStart(0)); i64 game=Time(),visual=VisualTime(); Steps(5);
    CHECK(Time()==game && VisualTime()>visual); in=(GameInput){0}; in.p.pressed=true; Engine_Step(&in);
    uint64_t hash=MagProbeHash(); CHECK(Engine_Draw(&buffer) && Engine_Draw(&buffer) && hash==MagProbeHash());
    CHECK(Engine_Start(320,240));
    mag_hit_stop=0.05f; Steps(1); CHECK(Time()==0 && VisualTime()==16);
    CHECK(Engine_Start(320,240));
    int a=After(1000,One); second=After(1000,Two); CHECK(a>=0 && second>=0);
    Steps(59); CHECK(sequence==0 && Scheduled(a)); Steps(1); CHECK(sequence==12 && !Scheduled(a));
    CHECK(Engine_Start(320,240));
    CHECK(After(1,CancelNext)>=0); second=After(1,Two); Steps(1); CHECK(sequence==1 && !Scheduled(second));
    repeat=Every(17,SelfCancel); CHECK(repeat>=0); Steps(1); CHECK(calls==0); Steps(1); CHECK(calls==1 && !Scheduled(repeat));
    CHECK(After(1,Chain)>=0); Steps(1); CHECK(calls==2); Steps(1); CHECK(calls==3);
    CHECK(After(1,Speak)>=0 && After(1,Count)>=0); Steps(1); CHECK(calls==4 && Talking());
    Steps(3); CHECK(calls==4); in=(GameInput){0}; in.e.pressed=true; Engine_Step(&in); Steps(1); CHECK(calls==5);
    int stale=After(1000,Count); CHECK(Cancel(stale)); int fresh=After(1000,Count);
    CHECK(fresh!=stale && !Cancel(stale) && Scheduled(fresh));
    CHECK(After(1,TravelNow)>=0 && After(1,Count)>=0); Steps(1); CHECK(calls==5);
    Steps(1); CHECK(!Scheduled(fresh)); Steps(100); CHECK(calls==5);
    CHECK(!Scheduled(stale) && After(0,Count)==-1 && Every(-1,Count)==-1 && After(1,NULL)==-1);
    CHECK(MagTimingError()[0]); MagClearTimingError(); CHECK(!MagTimingError()[0]);
    CHECK(Engine_Start(320,240)); repeat=Every(100,Count); Steps(600); CHECK(calls==100); // exact 10 seconds
    CHECK(Cancel(repeat));
    for(int i=0;i<64;++i) CHECK(After(1000,Count)>=0);
    CHECK(After(1000,Count)==-1); Steps(60); CHECK(calls==164); // bounded, stable dispatch
    CHECK(Engine_Start(320,240));
    int expected[128]; RandomSeed(0); for(int i=0;i<128;++i) expected[i]=Random(-17,29);
    RandomSeed(0); for(int i=0;i<128;++i) CHECK(Random(-17,29)==expected[i]);
    u32 before=mag_random_state; CHECK(Random(9,3)==9 && mag_random_state==before);
    CHECK(Random(INT_MIN,INT_MAX)>=INT_MIN); CHECK(Random(7,7)==7);
    i64 result=77;
    CHECK(!CheckedAdd(INT64_MAX,1,&result) && result==77);
    CHECK(!CheckedAdd(INT64_MIN,-1,&result) && result==77);
    CHECK(CheckedAdd(INT64_MIN,INT64_MAX,&result) && result==-1);
    CHECK(!CheckedMul(INT64_MIN,-1,&result) && result==-1);
    CHECK(!CheckedMul(-1,INT64_MIN,&result)); CHECK(!CheckedMul(INT64_MAX,2,&result));
    CHECK(CheckedMul(INT64_MIN,1,&result) && result==INT64_MIN);
    CHECK(CheckedMul(INT64_MIN,0,&result) && result==0);
    CHECK(CheckedMul(-3,-7,&result) && result==21);
    CHECK(!CheckedDiv(10,0,&result) && result==21);
    CHECK(!CheckedDiv(INT64_MIN,-1,&result) && result==21);
    CHECK(CheckedDiv(-7,2,&result) && result==-3);
    CHECK(!CheckedAdd(0,0,NULL) && !CheckedMul(1,1,NULL) && !CheckedDiv(1,1,NULL));
    CHECK(MagSetValue(4,100) && ScaleValue(516,3,2) && MagValue(4)==150);
    CHECK(!ScaleValue(516,INT64_MAX,2) && MagValue(4)==150 && !ScaleValue(516,1,0));
    // Real recorded A/B: first difference, values, branch swap, shorter common prefix.
    recording=true; MagResetFrameClock(); in=(GameInput){0}; Engine_TimeFrame(&buffer,&in,0);
    CHECK(MagTimeDifference()==-1);
    for(int i=0;i<5;++i) { in=(GameInput){0}; if(i==2) in.e.pressed=true; Engine_TimeFrame(&buffer,&in,MAG_FIXED_STEP); }
    MagTimeSeek(&buffer,1); Engine_TimeFrame(&buffer,&(GameInput){0},0);
    in=(GameInput){0}; in.time_branch.pressed=true; Engine_TimeFrame(&buffer,&in,0);
    CHECK(MagTimeDifference()==0);
    in=(GameInput){0}; for(int i=0;i<4;++i) Engine_TimeFrame(&buffer,&in,MAG_FIXED_STEP);
    CHECK(MagTimeDifference()==3 && strstr(MagTimeDifferenceText(),"VALUE 0 / A 1 B 0"));
    in.time_swap.pressed=true; Engine_TimeFrame(&buffer,&in,0);
    while(mag_time_seeking) Engine_TimeFrame(&buffer,&(GameInput){0},0);
    CHECK(MagTimeDifference()==3 && strstr(MagTimeDifferenceText(),"A 1 B 0"));
    // Emit integer reference for Debug/Release comparison, independent of pixels.
    const int reference[]={-346,918,-378,-321,-681,871,284,289};
    RandomSeed(42); printf("REFERENCE RNG");
    for(int i=0;i<8;++i) { int value=Random(-1000,1000); CHECK(value==reference[i]); printf(" %d",value); }
    printf("\nTRACE_BYTES %llu",(unsigned long long)(sizeof(mag_time_trace)+sizeof(mag_time_other_trace)));
    printf("\nPASS: %d checks; clocks, stable jobs, integer math, seeded RNG and A/B difference.\n",checks);
    return 0;
}
