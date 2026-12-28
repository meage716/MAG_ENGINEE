#include "test_runtime.h"
#include "../tools/probe_state.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
#define TEST_NEAR(a,b) (fabsf((a)-(b))<0.01f)
static int box,zone,entries,exits;
static bool talk_on_enter;
void Start(void) {
    Player(100,100); MagWalkSpeed(600); box=Prop(300,300,30,10);
    zone=Area(100,130,40,20); entries=exits=0; MiniGame(0,MINI_LOCK);
}
void Game(void) {
    Walk();
    if(Entered(zone)) { ++entries; if(talk_on_enter) Say("BOLGE"); }
    if(Exited(zone)) ++exits;
}
static void EmptyRoom(void) { Player(100,100); Prop(300,300,30,10); }
static void LayoutRoom(void) { MagRoomLayout("@room.office"); }
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
int main(void) {
    int checks=0; CHECK(Project("project.mag")); CHECK(Engine_Start(1280,720));
    CHECK(Exists(box) && MagVisible(box) && !MagVisible(zone));
    int stale=box,slot=MagObjectIndex(box);
    CHECK(Remove(box) && !Remove(box) && !Exists(stale));
    box=Prop(310,300,30,10); CHECK(MagObjectIndex(box)==slot && box!=stale);
    CHECK(!MagHide(stale) && !MagShow(stale) && !Place(stale,10,10) && !MagPropScale(stale,2));
    CHECK(!MoveTo(stale,500,300) && !MagMoveSpeed(stale,30) && !MagLifetime(stale,1));
    CHECK(!MagCollisionGroup(stale,GROUP_DECOR) && !MagEnemyHealth(stale,10) && !Travel(stale));
    CHECK(!MagFace(stale,FACE_UP) && !Stop(stale) && !Interact(stale));
    CHECK(MagHide(box) && !MagVisible(box) && MagShow(box) && MagVisible(box));
    CHECK(!MagShow(zone) && !MagCollisionGroup(zone,GROUP_WORLD));
    CHECK(MagFace(box,FACE_LEFT) && MagGetFacing(box)==FACE_LEFT && !MagFace(box,(MagDirection)99));
    CHECK(!MagMoveSpeed(box,0) && !MagMoveSpeed(box,NAN) && !MagLifetime(box,INFINITY));
    CHECK(!Place(box,NAN,300) && MagObjectX(box)==310 && !MoveTo(box,2000,300));
    CHECK(Place(box,300,300) && MagMoveSpeed(box,120) && MoveTo(box,420,300));
    for(int i=0;i<60;++i) Engine_Step(NULL);
    CHECK(Arrived(box) && !MagMoving(box) && TEST_NEAR(MagObjectX(box),420) && MagGetFacing(box)==FACE_RIGHT);
    CHECK(Stop(box) && !Arrived(box));
    int wall=Prop(500,280,1,100);
    CHECK(MagMoveSpeed(box,10000) && MoveTo(box,700,300));
    Engine_Step(NULL); CHECK(MagObjectX(box)==470 && MagMoving(box) && !Arrived(box));
    CHECK(MagCollisionGroup(wall,GROUP_1));
    CHECK(CollisionBetween(GROUP_WORLD,GROUP_1,false));
    Engine_Step(NULL); Engine_Step(NULL); CHECK(Arrived(box) && MagObjectX(box)==700);
    CHECK(CollisionBetween(GROUP_1,GROUP_WORLD,true));
    CHECK(!Place(box,490,300) && MagObjectX(box)==700); // Atomic overlap rejection.
    CHECK(!MagPropScale(box,INFINITY)); // Invalid scale is rejected.
    CHECK(Remove(wall));
    // Player, normal props and enemy movement share group filtering.
    CHECK(Player(100,100)); int obstacle=Prop(135,132,30,8);
    GameInput in={0}; in.d.is_down=true;
    Engine_Step(&in); CHECK(MagPlayerX()==105);
    CHECK(MagHide(obstacle)); Engine_Step(&in); CHECK(MagPlayerX()==105); // Hidden stays solid.
    CHECK(MagCollisionGroup(obstacle,GROUP_DECOR)); Engine_Step(&in); CHECK(MagPlayerX()>105);
    CHECK(Remove(obstacle));
    int enemy=Enemy(800,400); CHECK(Exists(enemy)); CHECK(MagEnemySpeed(enemy,0));
    CHECK(MagMoveSpeed(enemy,120) && MoveTo(enemy,920,432));
    for(int i=0;i<60;++i) Engine_Step(NULL);
    CHECK(Arrived(enemy) && MagObjectX(enemy)==920 && MagEnemyLife(enemy)==60);
    CHECK(EnemyAnimation(enemy,"@anim.enemy") && MagFace(enemy,FACE_UP));
    Engine_Step(NULL); CHECK(mag_enemies[MagObjectIndex(enemy)].pose.direction==FACE_UP);
    CHECK(Remove(enemy) && mag_enemy_count==0 && MagEnemyLife(enemy)==0);
    int reused=Prop(920,432,30,8); CHECK(Exists(reused) && !MagBoss(reused) && !MagBoss(enemy));
    CHECK(MagLifetime(reused,0.03f)); Engine_Step(NULL); CHECK(Exists(reused));
    CHECK(Say("DUR")); Engine_Step(NULL); CHECK(Exists(reused));
    in=(GameInput){0}; in.e.pressed=true; Engine_Step(&in); CHECK(Exists(reused));
    Engine_Step(NULL); CHECK(!Exists(reused));
    CHECK(MagLifetime(box,0.03f) && MiniStart(0));
    for(int i=0;i<5;++i) Engine_Step(NULL);
    CHECK(Exists(box)); in=(GameInput){0}; in.p.pressed=true; Engine_Step(&in);
    Engine_Step(NULL); Engine_Step(NULL); CHECK(!Exists(box));
    // Trigger edge is a read-only one-step result, consumed by the next Game.
    CHECK(Engine_Start(1280,720)); Engine_Step(NULL);
    CHECK(Inside(zone) && Entered(zone) && Entered(zone) && entries==0);
    Engine_Step(NULL); CHECK(entries==1 && !Entered(zone));
    CHECK(Player(200,100)); Engine_Step(NULL); CHECK(Exited(zone) && !Inside(zone));
    Engine_Step(NULL); CHECK(exits==1 && !Exited(zone));
    CHECK(MagPlayerScale(2) && Player(70,55)); Engine_Step(NULL); CHECK(Inside(zone));
    // Opening a dialogue from an edge must not fire the edge every paused step.
    talk_on_enter=true; Engine_Step(NULL); int seen=entries;
    for(int i=0;i<8;++i) Engine_Step(NULL);
    CHECK(Talking() && entries==seen); talk_on_enter=false;
    // Debug drawing neither moves objects nor consumes region events.
    MagWorldView(true); uint64_t hash=MagProbeHash();
    CHECK(Engine_Draw(&buffer) && Engine_Draw(&buffer) && hash==MagProbeHash());
    stale=box; CHECK(MagRoomFn(EmptyRoom)); Engine_Step(NULL);
    CHECK(!Exists(stale) && !Inside(zone) && !MoveTo(stale,500,300));
    int old=mag_objects[0].handle; CHECK(Engine_Start(1280,720) && !Exists(old));
    CHECK(MagRoomFn(LayoutRoom)); Engine_Step(NULL); int desk_id=Find("desk");
    CHECK(Exists(desk_id) && Remove(desk_id));
    CHECK(Prop(430,330,180,50)>=0 && Find("desk")==-1); // Reuse cannot steal name.
    // Exhaustion refuses allocation instead of wrapping to a stale identity.
    static unsigned int saved[MAG_PROP_MAX]; memcpy(saved,mag_object_gens,sizeof(saved)); for(int i=0;i<MAG_PROP_MAX;++i) mag_object_gens[i]=(unsigned int)MAG_HANDLE_GEN_MAX; // 27.3: nesil yuva basina
    CHECK(Prop(1000,600,1,1)==-1); memcpy(mag_object_gens,saved,sizeof(saved));
    CHECK(Engine_Start(1280,720));
    for(int i=2;i<MAG_PROP_LIMIT;++i) CHECK(Exists(Prop(900,600,1,1)));
    CHECK(Prop(900,600,1,1)==-1 && Remove(box));
    CHECK(Exists(Prop(900,600,1,1)) && !Exists(box));
    printf("PASS: %d checks; safe handles, movement, groups, regions, lifetimes and pure world view.\n",checks);
    return 0;
}


