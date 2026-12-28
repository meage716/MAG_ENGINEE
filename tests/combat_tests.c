#include "test_runtime.h"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static int front,back;
static bool wall;
void Start(void) {
    RoomWalls(); Player(100,200); MagPlayerHealth(100); Bind(INPUT_ATTACK,KEY_F);
    front=Enemy(160,200); back=Enemy(40,200);
    MagEnemySpeed(front,0); MagEnemySpeed(back,0);
    if(wall) Prop(145,225,5,30);
    MiniGame(0,MINI_LOCK);
}
void Game(void) { Walk(); Fight(); }
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static void Reset(void) { input=(GameInput){0}; RestartGame(); Step(); }
static void Attack(void) { input.f.pressed=true; Step(); }
static void Wait(void) { for(int i=0;i<9;++i) Step(); }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step();
    CHECK(MagHealth()==100 && MagEnemyLife(front)==60);
    CHECK(!MagPlayerHealth(0) && !MagAttackPower(0) && !MagAttackDelay(NAN) && !MagAttackDelay(0));
    CHECK(!MagEnemyHealth(-1,5) && !MagEnemyDamage(front,0) && !MagEnemySpeed(front,INFINITY));
    CHECK(Enemy(-1,200)==-1 && Enemy(160,200)==-1 && Enemy(NAN,200)==-1);
    input.d.is_down=true; input.f.pressed=true; Step(); input.d.is_down=false;
    CHECK(MagEnemyLife(front)==35 && MagEnemyLife(back)==60); // New facing applies this frame.
    Attack(); CHECK(MagEnemyLife(front)==35); // Cooldown blocks repeat.
    Wait(); Attack(); CHECK(MagEnemyLife(front)==10);
    Wait(); Attack(); CHECK(MagEnemyLife(front)==0 && MagEnemyPhase(front)==0);
    CHECK(EnemyDefeated(front) && !EnemyDefeated(front));
    CHECK(!MagEnemyHealth(front,100)); // No accidental resurrection with a zero footprint.
    input.d.is_down=true; for(int i=0;i<8;++i) Step(); input.d.is_down=false;
    CHECK(MagPlayerX()>190); // Defeated actor no longer blocks walking.
    wall=true; Reset(); input.d.is_down=true; Step(); input.d.is_down=false;
    Attack(); CHECK(MagEnemyLife(front)==60); // Thin obstacle blocks hit.
    CHECK(Player(100,200)); input.d.is_down=true; input.space.pressed=true; Step();
    for(int i=0;i<4;++i) Step(); input.d.is_down=false;
    CHECK(MagPlayerX()+mag_player.width<=145); // Dodge cannot tunnel through the obstacle.
    wall=false; Reset(); CHECK(Player(130,200)); Step();
    CHECK(mag_enemies[MagObjectIndex(front)].windup>0 && MagHealth()==100);
    input.w.is_down=true; input.space.pressed=true; Step(); input.w.is_down=false;
    CHECK(mag_dodge_time>0 && !MagHurt(50));
    for(int i=0;i<18;++i) Step(); CHECK(MagHealth()==100);
    Reset(); CHECK(Player(130,200)); Step();
    for(int i=0;i<16;++i) Step(); CHECK(MagHealth()==90);
    CHECK(!MagHurt(10)); // Post-hit immunity.
    CHECK(MagHeal(1000000) && MagHealth()==100 && !MagHeal(1));
    Wait(); CHECK(MagHurt(1000000) && MagHealth()==0 && !MagHeal(1));
    f32 x=MagPlayerX(); input.d.is_down=true; input.space.pressed=true; Attack();
    CHECK(MagPlayerX()==x && mag_dodge_time==0);
    Reset(); CHECK(MagBoss(front) && MagEnemyHealth(front,100) && MagEnemyPhase(front)==1);
    input.d.is_down=true; Step(); input.d.is_down=false; Attack(); Wait(); Attack();
    CHECK(MagEnemyLife(front)==50 && MagEnemyPhase(front)==2);
    CHECK(MiniStart(0)); f32 windup=mag_enemies[MagObjectIndex(front)].windup; int health=MagHealth();
    for(int i=0;i<20;++i) Step();
    CHECK(MagHealth()==health && mag_enemies[MagObjectIndex(front)].windup==windup);
    input.p.pressed=true; Step(); CHECK(MagMiniCancelled(0));
    CHECK(Say("PAUSE")); windup=mag_enemies[MagObjectIndex(front)].windup;
    for(int i=0;i<20;++i) Step(); CHECK(mag_enemies[MagObjectIndex(front)].windup==windup);
    Reset();
    CHECK(MagAttackPower(1000)); input.d.is_down=true; Step(); input.d.is_down=false;
    Attack(); Wait(); int distant_enemy=Enemy(250,200); CHECK(distant_enemy>=0 && MagEnemySpeed(distant_enemy,0));
    Attack(); CHECK(MagEnemyLife(distant_enemy)==60);
    CHECK(MagPlayerScale(2)); Wait(); Attack(); CHECK(MagEnemyLife(distant_enemy)==0);
    Reset();
    for(int i=0;i<30;++i) CHECK(Enemy(300+(i%10)*60.0f,100+(i/10)*100.0f)>=0);
    CHECK(Enemy(1000,500)==-1 && mag_enemy_count==32);
    printf("PASS: %d checks; directional combat, cooldown, dodge, obstacles, boss, death and pauses.\n",checks);
    return 0;
}



