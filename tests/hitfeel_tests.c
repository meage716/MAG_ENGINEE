#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static int target,calls,buffered;
void Start(void) {
    calls=buffered=0;
    RoomSize(2000,1200); Player(100,200); MagPlayerHealth(100); MagSetWeapon(WEAPON_SWORD);
    PlayerAnimation("animations/hero.animag");
    target=Enemy(190,200); MagEnemySpeed(target,0); MagEnemyHealth(target,500);
    EnemyAnimation(target,"animations/enemy.animag");
    HitFeel(HIT_BALANCED); TimeTools(true);
}
void Game(void) { ++calls; if(MagKeyPressed(KEY_F)) ++buffered; Fight(); }
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static void Reset(void) { input=(GameInput){0}; RestartGame(); Step(); }
static void Click(void) {
    input.mouse_inside=input.mouse_press_inside=true;
    input.mouse_x=input.mouse_press_x=205; input.mouse_y=input.mouse_press_y=240;
    input.mouse_left.pressed=true; Step();
}
static void ToImpact(void) { for(int i=0;i<20 && MagEnemyLife(target)==500;++i) Step(); }
static u32 Hash(void) {
    u32 h=2166136261u; for(int i=0;i<1280*660;++i) h=(h^pixels[i])*16777619u; return h;
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step();
    CHECK(!HitFeel((MagHitFeel)99) && mag_hit_feel==HIT_BALANCED);
    Click(); CHECK(mag_swing_pending && mag_player_pose.frame==0);
    ToImpact();
    CHECK(MagEnemyLife(target)==470 && mag_swing_hit_count==1 && mag_hit_stop>0);
    CHECK(mag_props[MagObjectIndex(target)].x>190 && mag_player_pose.frame>=1 && mag_player_pose.frame<=2);
    int before=calls; f32 enemy_x=mag_props[MagObjectIndex(target)].x,pose_time=mag_player_pose.time;
    f32 camera=MagCameraX(); input.f.pressed=true; Step();
    CHECK(calls==before && buffered==0 && mag_props[MagObjectIndex(target)].x==enemy_x && mag_player_pose.time==pose_time);
    CHECK(MagCameraX()==camera && (mag_camera_impact_x!=0 || mag_camera_impact_y!=0));
    Step(); CHECK(calls==before+1 && buffered==1);
    for(int i=0;i<3;++i) Step();
    CHECK(buffered==1 && MagEnemyLife(target)==470); // ayni pencerede ikinci hasar yok
    CHECK(mag_swing_running && mag_player_pose.frame==3);
    HitCamera(false); CHECK(mag_camera_impact_x==0 && mag_camera_impact_y==0 && mag_hit_feel==HIT_BALANCED);
    // Carpisma: geri itme duvar/prop icinden gecemez.
    Reset(); CHECK(Prop(225,232,20,8)>=0); Click(); ToImpact();
    CHECK(MagEnemyLife(target)==470 && mag_props[MagObjectIndex(target)].x+30<=225);
    Reset(); CHECK(MagBoss(target)); Click(); ToImpact();
    CHECK(mag_props[MagObjectIndex(target)].x>190 && mag_props[MagObjectIndex(target)].x<200); // boss direnci
    Reset(); CHECK(HitFeel(HIT_NONE)); Click(); ToImpact();
    CHECK(MagEnemyLife(target)==470 && mag_hit_stop==0 && mag_props[MagObjectIndex(target)].x==190);
    // Hazirlikta menzil disinda; etkin pencereye sonradan giren hedef bir kez vurulur.
    Reset(); HitFeel(HIT_NONE); mag_props[MagObjectIndex(target)].x=400;
    Click(); for(int i=0;i<4;++i) Step();
    CHECK(mag_attack_flash>0 && MagEnemyLife(target)==500);
    mag_props[MagObjectIndex(target)].x=190; Step();
    CHECK(MagEnemyLife(target)==470 && mag_swing_hit_count==1);
    Step(); CHECK(MagEnemyLife(target)==470);
    Reset(); HitFeel(HIT_NONE); Click(); ToImpact();
    CHECK(MagHurt(1)); CHECK(mag_attack_flash==0 && !mag_swing_running);
    // Kamera ve inceleme gorunumu oyun sonucunu degistirmeden anahtarlanir.
    Reset(); input.combat_view.pressed=true; Step(); CHECK(mag_combat_view);
    Step(); CHECK(mag_combat_view);
    input.combat_view.pressed=true; Step(); CHECK(!mag_combat_view);
    // Faz haritasi ve el ankraji dosyadan gelir.
    MagAnimSet* set=&mag_anim_sets[mag_player_pose.set];
    CHECK(set->attack_phases && set->prepare_frames==1 && set->active_frames==2);
    mag_player_pose.state=MAG_ANIM_ATTACK; mag_player_pose.direction=2; mag_player_pose.frame=1;
    f32 gx=0,gy=0; CHECK(MagPlayerGrip(&gx,&gy) && gx>MagPlayerX() && gy<MagPlayerY()+40);
    MagPhasePose(&mag_player_pose,0,0.9f); CHECK(mag_player_pose.frame==0);
    MagPhasePose(&mag_player_pose,1,0.75f); CHECK(mag_player_pose.frame==2);
    MagPhasePose(&mag_player_pose,2,1); CHECK(mag_player_pose.frame==3);
    // Vurus duraklamasi, itme ve kamera tepkisi yeniden yurutmede eslesir.
    input=(GameInput){0}; Engine_TimeFrame(&buffer,&input,0);
    input.mouse_left.pressed=true; input.mouse_press_inside=true;
    input.mouse_press_x=205; input.mouse_press_y=240;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP); input=(GameInput){0};
    for(int i=0;i<12;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    int end=mag_time_count,life=MagEnemyLife(target); f32 x=mag_props[MagObjectIndex(target)].x;
    u32 image=Hash();
    MagTimeSeek(&buffer,0); MagTimeSeek(&buffer,end);
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0);
    CHECK(MagEnemyLife(target)==life && mag_props[MagObjectIndex(target)].x==x && Hash()==image);
    MagCombatView(true); GameUpdateAndRender(&buffer,&input,0);
    FILE* preview=NULL;
    if(!fopen_s(&preview,"build/hitfeel_preview.ppm","wb") && preview) {
        fprintf(preview,"P6\n1280 720\n255\n");
        for(int i=0;i<1280*720;++i) {
            unsigned char rgb[3]={(unsigned char)(pixels[i]>>16),(unsigned char)(pixels[i]>>8),(unsigned char)pixels[i]};
            fwrite(rgb,1,3,preview);
        }
        fclose(preview);
    }
    printf("PASS: %d checks; attack phases, single hits, feedback, collision push, input buffer and replay.\n",checks);
    return 0;
}
