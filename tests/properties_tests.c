// Ozellik modeli: Get/Set/Add, Damage, Follow, Place/Stop tutamaclari ve oyun dili sabitleri.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int prop,enemy;
void Start(void) {
    RoomSize(2000,1200); RoomWalls(); Player(100,100);
    prop=Prop(400,400,60,30); enemy=Enemy(800,400);
}
void Game(void) {}
int main(void) {
    int checks=0; CHECK(Engine_Start(320,240)); CHECK(prop>=0 && enemy>=0);

    // Oyuncu
    CHECK(Get(PLAYER,X)==100 && Get(PLAYER,Y)==100);
    CHECK(Set(PLAYER,X,150) && Get(PLAYER,X)==150 && Get(PLAYER,Y)==100);
    CHECK(Place(PLAYER,120,110) && Get(PLAYER,X)==120 && Get(PLAYER,Y)==110);
    CHECK(Set(PLAYER,WALK_SPEED,240) && Get(PLAYER,WALK_SPEED)==240);
    CHECK(!Set(PLAYER,WALK_SPEED,-1) && Get(PLAYER,WALK_SPEED)==240);
    CHECK(!Set(PLAYER,WALK_SPEED,NAN) && Get(PLAYER,WALK_SPEED)==240);
    CHECK(Set(PLAYER,SCALE,2) && Get(PLAYER,HEIGHT)==80 && Get(PLAYER,SCALE)==2);
    CHECK(Set(PLAYER,SCALE,1) && Get(PLAYER,HEIGHT)==40);
    CHECK(Set(PLAYER,COLOR,0x123456) && Get(PLAYER,COLOR)==0x123456);
    CHECK(!Set(PLAYER,COLOR,0x1000000));
    CHECK(Set(PLAYER,FACING,FACE_RIGHT) && Get(PLAYER,FACING)==FACE_RIGHT);
    CHECK(Set(PLAYER,MAX_HEALTH,120) && Get(PLAYER,HEALTH)==120 && Get(PLAYER,MAX_HEALTH)==120);
    CHECK(Add(PLAYER,HEALTH,-20) && Get(PLAYER,HEALTH)==100);
    CHECK(Add(PLAYER,HEALTH,50) && Get(PLAYER,HEALTH)==120);      // ust sinir
    CHECK(Damage(PLAYER,10) && Get(PLAYER,HEALTH)==110);
    CHECK(!Damage(PLAYER,10) && Get(PLAYER,HEALTH)==110);         // dokunulmazlik
    CHECK(!Damage(PLAYER,0));
    CHECK(Set(PLAYER,MAX_STAMINA,50) && Get(PLAYER,STAMINA)==50);
    CHECK(Add(PLAYER,STAMINA,-20) && Get(PLAYER,STAMINA)==30);
    CHECK(Set(PLAYER,WEAPON,WEAPON_SWORD) && Get(PLAYER,WEAPON)==WEAPON_SWORD);
    CHECK(!Set(PLAYER,WEAPON,99) && Get(PLAYER,WEAPON)==WEAPON_SWORD);
    CHECK(Set(PLAYER,DAMAGE,33) && Get(PLAYER,DAMAGE)==33);
    CHECK(Set(PLAYER,USE_RANGE,90) && Get(PLAYER,USE_RANGE)==90);
    CHECK(!Set(PLAYER,MOVING,1) && !Set(PLAYER,ZOOM,2));

    // Kamera
    CHECK(Place(CAMERA,300,200) && Get(CAMERA,X)==300 && Get(CAMERA,Y)==200);
    CHECK(Set(CAMERA,X,310) && Get(CAMERA,X)==310 && Get(CAMERA,Y)==200);
    CHECK(Get(CAMERA,ZOOM)>0 && !Set(CAMERA,ZOOM,0) && !Set(CAMERA,ZOOM,9) && Set(CAMERA,ZOOM,2) && mag_camera_scale==2 && Set(CAMERA,ZOOM,1));
    CHECK(Follow(CAMERA,PLAYER,0) && Stop(CAMERA));
    CHECK(!Follow(CAMERA,prop,0));

    // Nesne
    CHECK(Set(prop,COLOR,0xABCDEF) && Get(prop,COLOR)==0xABCDEF);
    CHECK(Set(prop,HEIGHT,70) && Get(prop,HEIGHT)==70);
    CHECK(Set(prop,VISIBLE,0) && Get(prop,VISIBLE)==0);
    CHECK(Set(prop,VISIBLE,1) && Get(prop,VISIBLE)==1);
    CHECK(Set(prop,X,420) && Get(prop,X)==420);
    CHECK(Set(prop,SPEED,180) && Get(prop,SPEED)==180);
    CHECK(Set(prop,GROUP,GROUP_DECOR) && Get(prop,GROUP)==GROUP_DECOR);
    CHECK(Set(prop,LIFETIME,5) && Get(prop,LIFETIME)==5);
    CHECK(Set(prop,FACING,FACE_UP) && Get(prop,FACING)==FACE_UP);
    CHECK(Get(prop,MOVING)==0 && !Set(prop,MOVING,1));
    CHECK(Get(prop,HEALTH)==0 && !Set(prop,HEALTH,10) && !Damage(prop,5));

    // Dusman
    CHECK(Set(enemy,MAX_HEALTH,200) && Get(enemy,HEALTH)==200 && Get(enemy,MAX_HEALTH)==200);
    CHECK(Add(enemy,HEALTH,-50) && Get(enemy,HEALTH)==150);
    CHECK(Damage(enemy,30) && Get(enemy,HEALTH)==120);
    CHECK(Set(enemy,DAMAGE,18) && Get(enemy,DAMAGE)==18);
    CHECK(Set(enemy,SPEED,90) && Get(enemy,SPEED)==90);
    CHECK(Set(enemy,BOSS,1) && Get(enemy,BOSS)==1 && Set(enemy,PHASE_AT,40) && Get(enemy,PHASE_AT)==40);
    CHECK(Get(enemy,PHASE)==1);
    CHECK(Set(enemy,HEALTH,0) && Get(enemy,HEALTH)==0 && !Damage(enemy,1) && !Set(enemy,HEALTH,10));

    // Gecersiz tutamac
    CHECK(Get(99999,X)==0 && !Set(99999,X,1) && !Add(99999,X,1) && !Place(99999,1,1));
    CHECK(Get(PLAYER,PROPERTY_COUNT)==0 && !Set(PLAYER,PROPERTY_COUNT,1));

    // Oyun dili: PLAYER/CAMERA nesne sabitleri ve ozellik adlari
    const char* code="void Start() {} void Game() {} void T() { Set(PLAYER,WALK_SPEED,300); Follow(CAMERA,PLAYER,0); if(Get(PLAYER,WALK_SPEED)>299) { Add(PLAYER,RUN_SPEED,1); } }";
    MlHost host=MagScriptHostInfo();
    CHECK(MlCompile(&mag_script_program,code,&host,&mag_script_error));
    MlReset(&mag_script_program,&mag_script_state);
    f32 run=Get(PLAYER,RUN_SPEED);
    CHECK(ScriptEvent("T") && Get(PLAYER,WALK_SPEED)==300 && Get(PLAYER,RUN_SPEED)==run+1);

    printf("PASS: %d checks; Get/Set/Add on PLAYER, CAMERA, props and enemies; Damage, Follow, Place, Stop; script handles.\n",checks);
    return 0;
}
