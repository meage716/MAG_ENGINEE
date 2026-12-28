#include "test_runtime.h"
#include <stdio.h>
static int object;
static bool duplicate, reverse, activated;
void Start(void) {
    Player(100,100); MagWalkSpeed(200); MagRunSpeed(400);
    MagColor(0x556677); MagPropHeight(60); object=Prop(400,300,100,30);
}
void Game(void) {
    if(reverse) { Run(); Walk(); } else { Walk(); Run(); }
    if(duplicate) Walk();
    activated=Interact(object);
    if(activated) Say("TEST MESAJI");
}
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
#define TEST_NEAR(a,b) (fabsf((a)-(b))<0.02f)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    static u32 pixels[1280*720];
    GameOffscreenBuffer b={pixels,1280,720,5120};
    GameInput in={0};
    GameUpdateAndRender(&b,&in,0);
    CHECK(MagPlayerY()==100); // No falling or ground snap in default mode.
    in.d.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(TEST_NEAR(MagPlayerX(),110));
    in.s.is_down=true;
    f32 x=MagPlayerX(),y=MagPlayerY();
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(TEST_NEAR(hypotf(MagPlayerX()-x,MagPlayerY()-y),10));
    in.shift.is_down=true;
    duplicate=reverse=true;
    x=MagPlayerX(); y=MagPlayerY();
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(TEST_NEAR(hypotf(MagPlayerX()-x,MagPlayerY()-y),20));
    in.a.is_down=in.w.is_down=true;
    x=MagPlayerX(); y=MagPlayerY();
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==x && MagPlayerY()==y);
    in=(GameInput){0};
    CHECK(Player(380,200));
    in.s.is_down=true;
    for(int i=0;i<30;++i) GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerY()==260); // Feet stop at top edge of desk.
    CHECK(Player(350,280));
    in=(GameInput){0}; in.d.is_down=true;
    MagRunSpeed(10000); in.shift.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==370); // Swept collision, no thin-obstacle tunnelling.
    CHECK(Player(420,340));
    in=(GameInput){0}; in.w.is_down=true;
    for(int i=0;i<20;++i) GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerY()==298); // Foot top rests at bottom of desk.
    // Same screen pixel: object hides actor behind, actor covers object in front.
    in=(GameInput){0}; Player(420,235);
    GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[270*1280+425]==0x556677);
    Player(420,298);
    GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[320*1280+425]==0x6AE4DE);
    CHECK(!Interact(-1) && !Interact(128));
    CHECK(!MagPropHeight(NAN) && !MagPropHeight(-1) && !MagUseRange(INFINITY));
    CHECK(Prop(NAN,0,1,1)==-1 && Prop(0,0,-1,1)==-1);
    in.e.pressed=true;
    GameUpdateAndRender(&b,&in,0);
    CHECK(activated && Talking());
    Engine_BeginInputFrame(&in);
    in.d.is_down=true;
    x=MagPlayerX();
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==x && !activated && Talking());
    in.e.pressed=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(!Talking() && !activated && MagPlayerX()==x); // Close doesn't reopen or move.
    Engine_BeginInputFrame(&in);
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()>x);
    CHECK(!Say(NULL) && !Say(""));
    char long_text[sizeof(mag_dialog)+1]; memset(long_text,'A',sizeof(mag_dialog)); long_text[sizeof(mag_dialog)]=0;
    CHECK(!Say(long_text));
    CHECK(Say("KOPYA"));
    CHECK(!Say("YENI"));
    RestartGame();
    GameUpdateAndRender(&b,&in,0);
    CHECK(!Talking() && MagPlayerX()==100 && MagObjectIndex(object)==0);
    in=(GameInput){0}; in.e.pressed=true;
    GameUpdateAndRender(&b,&in,0);
    CHECK(!activated); // Far away.
    for(int i=1;i<128;++i) CHECK(MagObjectIndex(Prop(900,600,1,1))==i);
    CHECK(Prop(900,600,1,1)==-1);
    Engine_SetButton(&in.e,true); Engine_ReleaseInput(&in);
    CHECK(!in.e.is_down && !in.e.pressed);
    printf("PASS: %d checks; 2.5D movement, sweep collision, depth, dialog and bounds.\n",checks);
    return 0;
}

