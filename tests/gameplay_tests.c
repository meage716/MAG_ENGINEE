#include "test_runtime.h"
#include <stdio.h>
static struct { int actor,wall; } game;
static bool route_start;
static u32 pixels[800*600];static GameOffscreenBuffer buffer={pixels,800,600,3200};
void Start(void){MagRememberVersion(&game,sizeof(game),1);SaveIdentity("stage11");MagSaveObject(&game.actor);MagSaveObject(&game.wall);TimeTools(true);Project("project.mag");RoomSize(800,600);Player(700,450);game.actor=Enemy(100,100);MagEnemySpeed(game.actor,180);game.wall=Prop(300,0,40,350);Item(0);Item(1);MiniGame(0,MINI_LOCK);if(route_start)Navigate(game.actor,600,150);}
void Game(void){}
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,MagSaveError());return 1;}}while(0)
static bool Pump(void){for(int i=0;i<10000&&SaveBusy();++i){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
int main(void){int checks=0;CHECK(Engine_Start(800,600));CHECK(AddItem(0,5)&&ItemCount(0)==5);CHECK(!SpendItem(0,6)&&ItemCount(0)==5);CHECK(TradeItem(0,1,3)&&ItemCount(0)==2&&ItemCount(1)==3);CHECK(!TradeItem(0,0,1)&&!AddItem(1,999));CHECK(!MagUseHealingItem(0,25)&&ItemCount(0)==2);CHECK(MagHurt(30)&&MagUseHealingItem(0,25)&&MagHealth()==95&&ItemCount(0)==1);CHECK(MagEquipItem(1,WEAPON_SWORD)&&ItemCount(1)==3);
 CHECK(MiniStatus(0)==MINI_NONE&&MiniStart(0)&&MiniStatus(0)==MINI_RUNNING);CHECK(MiniCancel()&&!MiniStart(0)&&MiniStatus(0)==MINI_CANCELLED&&MiniResult(0)==MINI_CANCELLED&&MiniResult(0)==MINI_NONE);CHECK(!MiniCancel()&&MiniStatus(16)==-1);
 CHECK(MagSetBossStyle(game.actor,BOSS_DUELIST)&&MagEnemyLife(game.actor)==220&&MagBossPhaseAt(game.actor,40));int index=MagObjectIndex(game.actor);mag_enemies[index].life=88;CHECK(MagEnemyPhase(game.actor)==2&&!MagSetBossStyle(game.actor,BOSS_BRUTE));mag_enemies[index].life=220;
 CHECK(!Sees(game.actor,1000));CHECK(Navigate(game.actor,600,150));
 for(int i=0;i<450;++i)CHECK(Engine_Step(NULL));CHECK(fabsf(MagObjectX(game.actor)-600)<1&&fabsf(MagObjectY(game.actor)-150)<1&&MagBehaviorState(game.actor)==BEHAVIOR_IDLE);
 CHECK(Guard(game.actor,400));CHECK(Engine_Step(NULL));CHECK(MagBehaviorState(game.actor)==BEHAVIOR_CHASE);
 // Save/replay starts from registered behavior and object references.
 CHECK(SaveGame("gameplay")&&Pump());MagTrace saved=MagCaptureTrace();CHECK(Engine_Step(NULL));CHECK(LoadGame("gameplay")&&Pump());MagTrace restored=MagCaptureTrace();CHECK(MagTraceDigest(&saved)==MagTraceDigest(&restored));
 size_t size=MagSnapshotSize();u8* a=malloc(size),*b=malloc(size);CHECK(a&&b);MagBehaviorView(true);MagSnapshotCopy(a,false);CHECK(Engine_Draw(&buffer)&&Engine_Draw(&buffer));MagSnapshotCopy(b,false);CHECK(!memcmp(a,b,size));
 CHECK(MagStopBehavior(game.actor)&&Patrol(game.actor,500,150)&&Guard(game.actor,100));CHECK(MagFollowPlayer(game.actor,100));CHECK(!Guard(game.actor,200));int old=game.actor;CHECK(Remove(old));CHECK(!Navigate(old,100,100)&&MagBehaviorState(old)==-1);int fresh=Enemy(100,100);CHECK(fresh!=old&&MagBehaviorState(fresh)==BEHAVIOR_NONE);
 // Enclosed goal reports blocked instead of crossing the wall.
 CHECK(Engine_Start(800,600));CHECK(Remove(game.wall));game.wall=Prop(300,0,40,600);CHECK(Navigate(game.actor,600,150));CHECK(Engine_Step(NULL));CHECK(MagBehaviorState(game.actor)==BEHAVIOR_BLOCKED&&MagObjectX(game.actor)==100);
 CHECK(Engine_Start(800,600)&&MagFollowPlayer(game.actor,100)&&Player(100,100));int life=MagEnemyLife(game.actor);CHECK(MagActionStrike(25)&&MagEnemyLife(game.actor)==life);CHECK(MagStopBehavior(game.actor)&&MagActionStrike(25)&&MagEnemyLife(game.actor)==life-25);
 // UI input bindings reach the ready combat package.
 CHECK(Bind(INPUT_ATTACK,KEY_F));PlayerControl();CHECK(mag_attack_button==KEY_F);CHECK(Bind(INPUT_ATTACK,KEY_E)&&BoundKey(INPUT_ATTACK)==KEY_E);
 CHECK(MagValidateAgents(mag_agents));MagBehaviorAgent invalid[128];memcpy(invalid,mag_agents,sizeof(invalid));invalid[0].waypoint=3;CHECK(!MagValidateAgents(invalid));
 // Registered start gives a real input-history replay of route state.
 route_start=true;CHECK(Engine_Start(800,600));for(int i=0;i<90;++i)CHECK(Engine_Step(NULL));saved=MagCaptureTrace();CHECK(ReplaySeek(0)&&Pump());CHECK(ReplaySeek(90)&&Pump());restored=MagCaptureTrace();CHECK(MagTraceDigest(&saved)==MagTraceDigest(&restored));route_start=false;
 CHECK(Engine_Start(800,600)&&Remove(game.wall)&&Player(220,100)&&Guard(game.actor,200));CHECK(Engine_Step(NULL)&&MagBehaviorState(game.actor)==BEHAVIOR_CHASE);CHECK(Player(700,450));for(int i=0;i<240;++i)CHECK(Engine_Step(NULL));CHECK(MagBehaviorState(game.actor)==BEHAVIOR_IDLE&&fabsf(MagObjectX(game.actor)-100)<1);
 CHECK(Patrol(game.actor,220,132));bool went=false,returned=false;for(int i=0;i<100;++i){CHECK(Engine_Step(NULL));if(MagObjectX(game.actor)>215)went=true;if(went&&MagObjectX(game.actor)<105)returned=true;}CHECK(went&&returned);
 CHECK(Navigate(game.actor,300,200)&&MoveTo(game.actor,200,132)&&MagBehaviorState(game.actor)==BEHAVIOR_NONE);CHECK(Stop(game.actor));
 // Failed script transactions leave item counts and behavior definitions unchanged.
 MagBehaviorAgent agents[128];memcpy(agents,mag_agents,sizeof(agents));int amount=ItemCount(0);MlHost host=MagScriptHostInfo();CHECK(MlCompile(&mag_script_program,"void Crash(){AddItem(0,2); object npc=Enemy(550,400); Patrol(npc,650,400); Guard(npc,200); int zero=0; zero=1/zero;}",&host,&mag_script_error));MlReset(&mag_script_program,&mag_script_state);CHECK(!ScriptEvent("Crash")&&ItemCount(0)==amount&&!memcmp(agents,mag_agents,sizeof(agents)));
 CHECK(Engine_Start(800,600)&&Script("gameplay_demo.magc")&&ScriptStep());
 free(a);free(b);printf("PASS: %d gameplay checks; inventory, healing, mini results, boss, navigation, state, persistence and draw purity.\n",checks);return 0;}
