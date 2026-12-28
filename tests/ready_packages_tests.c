#include "test_runtime.h"
#include <stdio.h>
static int starts;
static bool duplicate, reverse, click;
void Start(void) {
    ++starts;
    RoomSize(1280, 720); Background(0x123456); Player(100, 560);
    MagWalkSpeed(240); MagRunSpeed(420);
}
void Game(void) {
    if (reverse) { Run(); Walk(); }
    else { Walk(); Run(); }
    if (duplicate) { Walk(); Run(); }
    Rect(10, 10, 4, 4, 0xABCDEF); Rect(20, 10, 4, 4, 0xABCDEF);
    Text(10, 30, 0xABCDEF, "A");
    click = Button(30, 100, 230, 42, "RESET");
}
#define CHECK(e) do { ++checks; if (!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while (0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    static u32 pixels[1280 * 720];
    GameOffscreenBuffer buffer = {pixels,1280,720,1280*4};
    GameInput input = {0};
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(starts == 1);
    CHECK(MagPlayerX() == 100 && MagPlayerY() == 560);
    CHECK(pixels[10*1280+10] == 0xABCDEF && pixels[10*1280+20] == 0xABCDEF);
    CHECK(!MagWalkSpeed(-1) && !MagWalkSpeed(INFINITY));
    CHECK(!MagRunSpeed(NAN) && !MagRunSpeed(10001));
    CHECK(!Player(NAN,0) && !Player(0,INFINITY));
    CHECK(!MagPlayerSize(0,10) && !MagPlayerSize(2000,10));
    // Walk/Run cagri sirasi ve tekrari sonucu degistirmez.
    Engine_SetButton(&input.d,true);
    GameUpdateAndRender(&buffer,&input,0.05f);
    f32 walked = MagPlayerX(); CHECK(walked > 100 && starts == 1);
    Engine_SetButton(&input.shift,true); duplicate = true;
    GameUpdateAndRender(&buffer,&input,0.05f);
    f32 ran = MagPlayerX(); CHECK(ran - walked > walked - 100);
    reverse = true;
    GameUpdateAndRender(&buffer,&input,0.05f);
    CHECK(fabsf((MagPlayerX() - ran) - (ran - walked)) < 0.01f);
    Engine_ReleaseInput(&input);
    f32 still = MagPlayerX();
    GameUpdateAndRender(&buffer,&input,0.05f);
    CHECK(MagPlayerX() == still && !input.shift.is_down);
    CHECK(Hit(MagPlayerX(),MagPlayerY(),5,5) && !Hit(MagPlayerX()+400,MagPlayerY(),5,5));
    CHECK(MagStory(3) && MagStoryTimeTo(1000) && MagStoryStageSet(4));
    CHECK(MagStoryTime()==1000 && MagStoryStage()==4);
    CHECK(!MagStoryTimeTo(999) && !MagStoryStageSet(0) && !MagStory(0));
    CHECK(MagStoryTime()==1000 && MagStoryStage()==4);
    RestartGame();
    CHECK(starts==1);
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(starts==2 && MagPlayerX()==100 && MagStoryTime()==0 && MagStoryStage()==1);
    input.mouse_inside=true; input.mouse_x=40; input.mouse_y=110;
    Engine_SetMouseLeft(&input,true);
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(click);
    Engine_BeginInputFrame(&input);
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(!click);
    printf("PASS: %d checks; ready packages, lifecycle, styling, button and story clock.\n",checks);
    return 0;
}
