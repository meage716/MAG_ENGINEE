#include "test_runtime.h"
#include <stdio.h>
static int door, builds;
static bool recursive_result;
static void Small(void) { ++builds; RoomSize(500,400); Player(100,100); Background(0x223344); }
static void Large(void) {
    ++builds; RoomSize(2400,1200); Player(1500,800);
    MagColor(0x778899); door=Prop(1600,800,50,20);
    recursive_result=MagRoomFn(Small);
}
void Start(void) { MagCameraFollow(); MagWalkSpeed(200); MagStory(3); MagRoomFn(Large); }
void Game(void) { Walk(); Run(); Rect(1,1,3,3,0xABCDEF); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    static u32 pixels[1280*720];
    GameOffscreenBuffer b={pixels,1280,720,5120}; GameInput in={0};
    in.d.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagInRoomFn(Large) && builds==1 && !recursive_result);
    CHECK(MagPlayerX()==1500); // Entry frame suppresses held input.
    CHECK(MagCameraX()==875 && MagCameraY()==460);
    CHECK(pixels[1*1280+1]==0xABCDEF); // UI coordinates stay on screen.
    CHECK(pixels[350*1280+730]==0x778899); // World rectangle translated.
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==1510 && MagCameraX()==885);
    CHECK(!MagRoomFn(NULL) && !MagInRoomFn(NULL));
    CHECK(!RoomSize(10,10) && !RoomSize(100001,1200));
    CHECK(!RoomSize(1550,1200)); // Existing prop would be outside.
    CHECK(!MagCameraAt(NAN,0));
    CHECK(MagCameraAt(99999,99999) && MagCameraX()==1120 && MagCameraY()==480);
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagCameraX()==1120); // Manual camera stays fixed.
    CHECK(MagCameraAt(-4,-4) && MagCameraX()==0 && MagCameraY()==0);
    MagCameraFollow();
    CHECK(MagCameraX()>0);
    CHECK(PropSprite(door,"sprites/desk.png"));
    CHECK(MagCameraAt(1000,480)); in=(GameInput){0};
    GameUpdateAndRender(&b,&in,0);
    // Object image anchors at world (1535,700), therefore screen (535,220).
    CHECK(pixels[225*1280+540]==0xAD9876);
    CHECK(PlayerSprite("sprites/character.png"));
    CHECK(FrameSize(16,24));
    GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[315*1280+528]==0x342D34); // Actor's hair follows camera too.
    MagCameraFollow();
    MagStoryTimeTo(1234); Say("ESKI ODA");
    GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[571*1280+21]==mag_ui_accent); // Dialog anchored to viewport, not room height.
    CHECK(MagRoomFn(Small) && !MagRoomFn(Large)); // First pending request wins.
    CHECK(MagInRoomFn(Large) && Talking()); // Transition deferred.
    in.e.pressed=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagInRoomFn(Small) && builds==2 && !Talking());
    CHECK(MagPlayerX()==100 && MagCameraX()==0 && MagCameraY()==0);
    CHECK(mag_prop_count==0 && !Interact(door));
    CHECK(MagStoryTime()==1234 && MagStoryStage()==3 && mag_player.walk_speed==200);
    CHECK(mag_view_w==1280 && mag_world_w==500);
    CHECK(!RoomSize(110,400)); // Active player wouldn't fit.
    CHECK(MagRoomFn(Large)); in=(GameInput){0}; GameUpdateAndRender(&b,&in,0);
    CHECK(builds==3 && mag_prop_count==1 && MagPlayerX()==1500);
    CHECK(MagRoomFn(Small)); RestartGame(); GameUpdateAndRender(&b,&in,0);
    CHECK(MagInRoomFn(Large) && MagStoryTime()==0 && MagStoryStage()==3); // Restart cancels pending room.
    printf("PASS: %d checks; camera clamp, world/UI, room lifecycle and preserved state.\n",checks);
    return 0;
}


