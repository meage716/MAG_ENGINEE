#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static void Fade(void) { for(int i=0;i<12;++i) Step(); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step(); CHECK(Room(ROOM_HALL)); Fade();
    CHECK(Player(885,1100)); input.e.pressed=true; Step(); Fade();
    CHECK((Here()==ROOM_ARENA) && !MagRoomError()[0] && MagEnemyLife(Find("boss"))==200 && MagEnemyLife(Find("guard"))==60);
    CHECK(Player(1060,650) && MagAttackPower(1000));
    input.d.is_down=true; Step(); input.d.is_down=false;
    input.mouse_inside=input.mouse_press_inside=true;
    input.mouse_x=input.mouse_press_x=(1135-MagCameraX())*MagCameraZoom();
    input.mouse_y=input.mouse_press_y=(690-MagCameraY())*MagCameraZoom();
    input.mouse_left.pressed=true; Step(); for(int i=0;i<30 && !(Get(GAME,BOSS_DONE)!=0);++i) Step();
    CHECK((Get(GAME,BOSS_DONE)!=0) && ItemCount(ITEM_BATTERY)==3); Step(); CHECK(ItemCount(ITEM_BATTERY)==3);
    CHECK(mag_enemies[MagObjectIndex(Find("boss"))].pose.enabled && mag_enemies[MagObjectIndex(Find("boss"))].pose.state==MAG_ANIM_DEATH);
    CHECK(mag_props[MagObjectIndex(Find("boss"))].w==0 && mag_props[MagObjectIndex(Find("boss"))].d==0); // olum klibi carpismayi geri getirmez
    for(int i=0;i<12;++i) Step();
    CHECK(mag_enemies[MagObjectIndex(Find("boss"))].pose.frame==3);
    CHECK(MagHurt(7)); int health=MagHealth();
    CHECK(Room(ROOM_HALL)); Fade(); CHECK(MagHealth()==health && mag_enemy_count==0);
    CHECK(Room(ROOM_ARENA)); Fade(); CHECK(Find("boss")<0 && MagEnemyLife(Find("guard"))==60);
    RestartGame(); Step(); CHECK(!(Get(GAME,BOSS_DONE)!=0) && MagHealth()==100 && ItemCount(ITEM_BATTERY)==2);
    printf("PASS: %d checks; arena portal, boss reward, room persistence and restart.\n",checks);
    return 0;
}

