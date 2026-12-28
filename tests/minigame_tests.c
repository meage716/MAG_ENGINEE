#include "test_runtime.h"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput in;
static int game_calls;
static bool launch;
enum { LOCK, DOCS, ALIGN };
void Start(void) {
    Player(100,100); MiniGame(LOCK,MINI_LOCK); MiniDifficulty(LOCK,2);
    MiniGame(DOCS,MINI_DOCUMENTS); MiniDocuments(DOCS,"A\nB\nC\nD","A\nX\nC\nY");
    MiniGame(ALIGN,MINI_ALIGN);
}
void Game(void) {
    ++game_calls; Walk(); Rect(4,4,4,4,0xABCDEF);
    if(launch) { launch=false; MiniStart(LOCK); }
}
static void Step(void) { GameUpdateAndRender(&buffer,&in,0.05f); Engine_BeginInputFrame(&in); }
static void E(void) { in.e.pressed=true; Step(); }
static void P(void) { in.p.pressed=true; Step(); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step();
    launch=true; Step(); CHECK(MiniActive());
    Step(); CHECK(pixels[4*1280+4]==0xABCDEF);
    P(); CHECK(MagMiniCancelled(LOCK));
    CHECK(!MiniGame(-1,MINI_LOCK) && !MiniGame(MAG_MINI_LIMIT,MINI_LOCK) && !MiniGame(4,(MagMiniType)9));
    CHECK(!MiniDifficulty(LOCK,0) && !MiniDifficulty(LOCK,6));
    CHECK(!MiniTime(LOCK,-5) && !MiniTime(LOCK,-1) && !MiniTime(LOCK,3600001));
    CHECK(!MiniStart(12) && !MagMiniWon(-1) && !MagMiniFailed(16));
    CHECK(MiniGame(LOCK,MINI_LOCK) && !MiniGame(LOCK,MINI_ALIGN));
    CHECK(!MiniDocuments(DOCS,"A\nB","A") && mag_minis[DOCS].rows==4);
    CHECK(!MiniDocuments(DOCS,NULL,"A") && !MiniDocuments(DOCS,"A\n","A\n"));
    CHECK(!MiniDocuments(DOCS,"123456789012345678901234567890123","A"));
    CHECK(!MiniDocuments(DOCS,"A\nB\nC\nD\nE","A\nB\nC\nD\nE"));
    CHECK(MiniStart(LOCK));
    CHECK(!MiniStart(DOCS) && !MiniDifficulty(LOCK,3) && !MiniTime(DOCS,1000));
    int before=game_calls; f32 x=MagPlayerX();
    in.d.is_down=true;
    for(int i=0;i<28;++i) Step();
    CHECK(game_calls==before && MagPlayerX()==x && MiniActive());
    in.d.is_down=false; E();
    CHECK(!MiniActive() && MagMiniWon(LOCK) && !MagMiniWon(LOCK));
    CHECK(game_calls==before); Step(); CHECK(game_calls==before+1);
    CHECK(MiniStart(DOCS));
    in.s.pressed=true; Step(); in.space.pressed=true; Step();
    in.s.pressed=true; Step(); in.s.pressed=true; Step(); in.space.pressed=true; Step(); E();
    CHECK(MagMiniWon(DOCS) && !MagMiniWon(DOCS));
    CHECK(MiniStart(ALIGN));
    for(int wheel=0;wheel<3;++wheel) {
        for(int n=0;n<1+wheel*2;++n) { in.w.pressed=true; Step(); }
        if(wheel<2) { in.d.pressed=true; Step(); }
    }
    E(); CHECK(MagMiniWon(ALIGN));
    CHECK(MiniStart(LOCK));
    for(int i=0;i<4;++i) E();
    CHECK(!MiniActive() && MagMiniFailed(LOCK) && !MagMiniFailed(LOCK));
    CHECK(MiniTime(ALIGN,1000) && MiniStart(ALIGN));
    GameUpdateAndRender(&buffer,&in,1.1f);
    CHECK(MagMiniFailed(ALIGN) && !MagMiniWon(ALIGN));
    CHECK(MiniStart(DOCS)); P();
    CHECK(MagMiniCancelled(DOCS) && !MagMiniCancelled(DOCS) && !MagMiniFailed(DOCS));
    CHECK(MiniDocuments(DOCS,"SAME","same") && MiniStart(DOCS)); E(); CHECK(MagMiniWon(DOCS));
    CHECK(MiniStart(LOCK)); RestartGame(); Step(); CHECK(!MiniActive() && !MagMiniWon(LOCK));
    CHECK(Say("DIALOG") && !MiniStart(LOCK));
    printf("PASS: %d checks; mini game solutions, failure, cancel, timeout, input isolation and validation.\n",checks);
    return 0;
}
