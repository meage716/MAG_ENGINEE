#include "test_runtime.h"
#include <stdio.h>
static int prop;
void Start(void) {
    Background(0x222B32); Player(100,100); MagWalkSpeed(200); MagRunSpeed(400);
    PlayerSprite("sprites/character.png"); FrameSize(16,24); AnimationSpeed(8); Set(PLAYER, SCALE, 1);
    prop=Prop(400,300,180,50); PropSprite(prop,"sprites/desk.png");
}
void Game(void) { Walk(); Run(); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    static u32 pixels[1280*720];
    GameOffscreenBuffer b={pixels,1280,720,5120}; GameInput in={0};
    GameUpdateAndRender(&b,&in,0);
    CHECK(!MagSpriteError()[0] && mag_actor_image>=0);
    int count=mag_image_count;
    CHECK(PlayerSprite("sprites/CHARACTER.PNG") && mag_image_count==count);
    CHECK(PlayerSprite("sprites\\character.png") && mag_image_count==count);
    CHECK(MagImageAt(mag_actor_image)->width==48 && MagImageAt(mag_actor_image)->height==96);
    CHECK(!FrameSize(17,24) && mag_frame_w==16);
    CHECK(!FrameSize(0,24) && !FrameSize(16,513));
    CHECK(FrameSize(16,24));
    CHECK(Set(PLAYER, SCALE, 1.5f)); // PixelScale kaldirildi (23.1): Set(PLAYER, SCALE)
    CHECK(MagPlayerX()==92.5f && MagPlayerY()==80 && mag_player.width==45); // Body scales while its feet stay anchored.
    CHECK(Set(PLAYER, SCALE, 1));
    CHECK(!AnimationSpeed(NAN) && !AnimationSpeed(-1) && !AnimationSpeed(61));
    CHECK(mag_direction==0 && mag_animation_frame==0);
    in.d.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_direction==2 && mag_animation_frame==1);
    GameUpdateAndRender(&b,&in,0.05f);
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_animation_frame==2);
    in=(GameInput){0}; GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_animation_frame==0 && mag_direction==2);
    in.w.is_down=true; GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_direction==3);
    in=(GameInput){0}; in.a.is_down=true; GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_direction==1);
    in=(GameInput){0}; in.s.is_down=true; GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_direction==0);
    in=(GameInput){0}; GameUpdateAndRender(&b,&in,0);
    in.d.is_down=true; in.shift.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f); GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_animation_frame==2); // Running advances faster at same fps setting.
    Say("DUR"); f32 x=MagPlayerX();
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==x && mag_animation_frame==0);
    in.e.pressed=true; GameUpdateAndRender(&b,&in,0); Engine_BeginInputFrame(&in);
    CHECK(Player(370,280)); // Against desk's left edge.
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(MagPlayerX()==370 && mag_animation_frame==0); // No walking through a wall visually.
    CHECK(!PropSprite(-1,"sprites/desk.png"));
    CHECK(!PlayerSprite("sprites/missing.png") && mag_actor_image==-1 && MagSpriteError()[0]);
    count=mag_image_count;
    CHECK(!PlayerSprite("sprites/missing.png") && mag_image_count==count); // Failed loads also cached.
    CHECK(!PlayerSprite("../secret.png") && !PlayerSprite(NULL));
    CHECK(!PlayerSprite("sprites/broken.png"));
    CHECK(PlayerSprite("sprites/character.png"));
    RestartGame(); in=(GameInput){0}; GameUpdateAndRender(&b,&in,0);
    CHECK(!MagSpriteError()[0] && mag_direction==0 && mag_animation_frame==0);
    CHECK(mag_image_count==count+1); // Restart reuses images; only broken.png added.
    Player(420,210); GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[243*1280+429]==0x63817E);
    Player(420,318); GameUpdateAndRender(&b,&in,0);
    CHECK(pixels[341*1280+429]==0x6D9195);
    CHECK(AnimationSpeed(0)); in.d.is_down=true;
    GameUpdateAndRender(&b,&in,0.05f);
    CHECK(mag_animation_frame==0 && MagPlayerX()>420);
    int alpha=MagLoadImage("sprites/alpha.png");
    CHECK(alpha>=0);
    u32 guarded[6]={0xABCDEF,0xFFFFFF,0xFFFFFF,0xFFFFFF,0xFFFFFF,0x123456};
    GameOffscreenBuffer tiny={guarded+1,2,2,8};
    MagImageTarget(&tiny);
    MagDrawImage(alpha,0,0,2,2,0,0,1);
    CHECK(guarded[1]==0xFF0000 && guarded[2]==0xFFFFFF);
    CHECK(guarded[3]==0x7F7FFF && guarded[4]==0x00FF00);
    CHECK(guarded[0]==0xABCDEF && guarded[5]==0x123456);
    guarded[1]=guarded[2]=guarded[3]=guarded[4]=0;
    MagDrawImage(alpha,0,0,2,2,-1,-1,2);
    CHECK(guarded[1]==0xFF0000 && guarded[2]==0 && guarded[4]==0x00FF00);
    CHECK(guarded[0]==0xABCDEF && guarded[5]==0x123456);
    MagDrawImage(alpha,0,0,2,2,1e30f,0,8);
    CHECK(guarded[0]==0xABCDEF && guarded[5]==0x123456);
    MagImageTarget(NULL);
    printf("PASS: %d checks; PNG cache, paths, alpha, clipping, animation, direction and restart.\n",checks);
    return 0;
}




