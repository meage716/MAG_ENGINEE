#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n%s\n",__LINE__,#e,mag_script_error.text); return 1; } } while(0)
static int anchor;
static bool demo;
void Start(void) { MagRememberVersion(&anchor,sizeof(anchor),1); SaveIdentity("language-test"); TimeTools(true); if(demo) Script("language_demo.magc"); }
void Game(void) { if(demo) ScriptStep(); }
static bool Compile(const char* source) {
    MlHost host=MagScriptHostInfo(); bool ok=MlCompile(&mag_script_program,source,&host,&mag_script_error);
    if(ok) MlReset(&mag_script_program,&mag_script_state); return ok;
}
static bool RunEntry(const char* entry) { return ScriptEvent(entry); }
static int64_t Global(int index) { return mag_script_state.globals[index].n; }
static u32 pixels[800*600]; static GameOffscreenBuffer buffer={pixels,800,600,3200};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
int main(void) {
    int checks=0; CHECK(Engine_Start(800,600));
    CHECK(Compile("void Start(){Say(\"{\");} void Game(){}"));
    CHECK(Compile("void Start(){Say(\")\"); Say(\"}\"); Say(\"if\"); Say(\"true\"); Say(\"+\"); Say(\"return\");}"));
    CHECK(!Compile("int Game(){return 5;}"));
    CHECK(!Compile("void Game(int x){}"));
    CHECK(!Compile("bool Start(){return true;}"));
    CHECK(!Compile("void Start(string x){}"));
    CHECK(Compile("int total; int Twice(int x) { return x*2; } void Test(){ int i=0; while(i<6){ i=i+1; if(i==2){continue;} if(i==5){break;} total=total+Twice(i); } }"));
    CHECK(RunEntry("Test") && Global(0)==16);
    CHECK(Compile("number result; int whole; void Test(){ result=1.125*2+0.25; whole=int(result); }"));
    CHECK(RunEntry("Test") && Global(0)==2500 && Global(1)==2);
    CHECK(Compile("bool result; string text=\"hello\"; void Test(){ result=(text==\"hello\") && (false || true); if(false && (1/0==0)){text=\"bad\";} }")); CHECK(RunEntry("Test") && Global(0)==1);
    CHECK(Compile("int total; int a[3]; void Test(){ for(int i=0;i<3;++i){ ++a[i]; total+=i; } ++total; --a[1]; total+=0xFF; if(0xffD38A!=16765834){ total=0; } }")); CHECK(RunEntry("Test") && Global(0)==259 && Global(1)==1 && Global(2)==0);
    CHECK(!Compile("int x; void Test(){ x=0x; }") && !Compile("int x; void Test(){ x=0x1234567890ABCDEF; }") && !Compile("int x; void Test(){ x=++x; }"));
    CHECK(Compile("enum Mode { IDLE=4, RUNNING }; Mode mode=IDLE; void Test(){mode=RUNNING;}")); CHECK(RunEntry("Test") && Global(0)==5);
    CHECK(!Compile("int x; void Test(){x=true;}"));
    CHECK(!Compile("int Test(){if(true){return 1;}}"));
    CHECK(!Compile("void Test(){NoSuchFunction();}"));
    CHECK(!Compile("void Test(){Walk(5);}"));
    CHECK(!Compile("void Test(){int n=0.1234;}"));
    CHECK(!Compile("void Test(){int n=9223372036854775808;}"));
    CHECK(!Compile("void Test(){string s=\"unfinished;}"));
    CHECK(!Compile("void Test(){ /* unfinished"));
    CHECK(Compile("int n=-9223372036854775808; void Test(){ n=n+1; }")); CHECK(RunEntry("Test") && Global(0)==INT64_MIN+1);
    CHECK(Compile("int n=7; void Crash(){int divisor=0; n=99; Set(GAME,513,42); n=10/divisor;} void Test(){Crash();}"));
    MagSetValue(1,3); CHECK(!RunEntry("Test") && Global(0)==7 && MagValue(1)==3 && mag_script_state.active==-1);
    CHECK(strstr(MagScriptError(),"divisor=0") && strstr(MagScriptError(),"Crash") && strstr(MagScriptError(),"Test") && MagScriptLine()==1);
    CHECK(Compile("int n=9223372036854775807; void Test(){n=n+1;}")); CHECK(!RunEntry("Test") && Global(0)==INT64_MAX);
    CHECK(Compile("int n; void Test(){while(true){n=n+1;}}")); CHECK(!RunEntry("Test") && Global(0)==0 && strstr(MagScriptError(),"budget"));
    CHECK(Compile("void Test(){Test();}")); CHECK(!RunEntry("Test") && strstr(MagScriptError(),"depth"));
    CHECK(Compile("void Test(){Random(1,6); Damage(PLAYER,99999999999);}")); u32 rng=mag_random_state; CHECK(!RunEntry("Test") && rng==mag_random_state);
    CHECK(!Compile("object desk; void Test(){desk=1;}"));
    CHECK(Compile("object desk; void Test(){desk=Prop(100,100,40,20); Place(desk,120,120);}")); CHECK(RunEntry("Test") && Exists((int)Global(0)) && MagObjectX((int)Global(0))==120);
    CHECK(Compile("int total; event One(){total=total*10+1;} event Two(){total=total*10+2;} void Start(){After(17,One);After(17,Two);}"));
    CHECK(RunEntry("Start")); uint64_t ticks=mag_game_ticks; mag_delta_time=MAG_FIXED_STEP; mag_game_ticks=ticks+1; CHECK(ScriptStep() && Global(0)==0); mag_game_ticks=ticks+2; CHECK(ScriptStep() && Global(0)==12); mag_delta_time=0;
    CHECK(Compile("int count; int job; event Pulse(){count=count+1;Cancel(job);} void Start(){job=Every(1,Pulse);}"));
    CHECK(RunEntry("Start")); mag_delta_time=MAG_FIXED_STEP; ++mag_game_ticks; CHECK(ScriptStep() && Global(0)==1); ++mag_game_ticks; CHECK(ScriptStep() && Global(0)==1); mag_delta_time=0;
    CHECK(Compile("int sum; void Test(){for(int i=0;i<6;i++){if(i==2){continue;}sum+=i;} for(int j=3;j>0;j--){sum-=1;} }"));
    CHECK(RunEntry("Test") && Global(0)==10);
    CHECK(!Compile("void Test(){if(false) int missing=2; Random(missing,missing);}"));
    CHECK(Compile("void Test(){for(;;){break;}}")); CHECK(RunEntry("Test"));
    CHECK(Compile("void Test(){Prop(10,10,5,5);int n=0; n=1/n;}"));
    unsigned int serial=mag_object_serial; int props=mag_prop_count; CHECK(!RunEntry("Test") && mag_object_serial==serial && mag_prop_count==props);
    CHECK(!Compile("void Test(){for(int i=0;i<1;int x=2){Random(x,x);i++;}}"));
    CHECK(Compile("\xEF\xBB\xBFvoid Test(){}")); CHECK(RunEntry("Test"));
    CHECK(Compile("int result; void Test(){if(!Set(PLAYER, WALK_SPEED, -1)){result=7;}}")); CHECK(RunEntry("Test") && Global(0)==7);
    demo=true; CHECK(Engine_Start(800,600) && !MagScriptError()[0]); CHECK(Exists((int)Global(1)));
    GameInput input={0}; input.d.is_down=true; f32 x=MagPlayerX(); CHECK(Engine_Step(&input) && fabsf(MagPlayerX()-x-3)<0.001f);
    for(int i=0;i<179;++i) CHECK(Engine_Step(NULL)); CHECK(Global(0)==3 && MagValue(0)==18);
    size_t size=MagSnapshotSize(); u8* snapshot=malloc(size); CHECK(snapshot!=NULL); MagSnapshotCopy(snapshot,false);
    CHECK(Engine_Step(NULL)); int64_t expected=Global(0); MagSnapshotCopy(snapshot,true); CHECK(Engine_Step(NULL) && Global(0)==expected); free(snapshot);
    CHECK(Engine_Draw(&buffer)); CHECK(SaveGame("language-test")); CHECK(Pump());
    int old=(int)Global(1); for(int i=0;i<60;++i) CHECK(Engine_Step(NULL)); CHECK(Global(0)==4);
    CHECK(LoadGame("language-test")); CHECK(Pump()); CHECK(Global(0)==3 && Exists((int)Global(1)) && (int)Global(1)==old); // kararli tutamac
    CHECK(Engine_Step(NULL) && !MagScriptError()[0]);
    CHECK(ReplaySeek(60) && Pump()); CHECK(Global(0)==1 && MagValue(0)==6);
    CHECK(ReplaySeek(180) && Pump()); CHECK(Global(0)==3 && MagValue(0)==18);
    int original=ReplayCurrent(); int branch=ReplayBranch("language-alternative"); CHECK(branch>=0 && Pump());
    input=(GameInput){0}; input.keys[KEY_H].pressed=true; CHECK(Engine_Step(&input)); CHECK(ReplayCount()>=2 && Global(3)==1);
    CHECK(ReplaySelect(original) && Pump()); CHECK(Global(3)==0);
    CHECK(ReplaySelect(branch) && Pump()); CHECK(Global(3)==1);
    MlState bad=mag_script_state; bad.globals[3].n=2; CHECK(!MagScriptValidate(&bad,&mag_script_error));
    bad=mag_script_state; bad.fingerprint++; CHECK(!MagScriptValidate(&bad,&mag_script_error));
    printf("PASS: %d checks; compiler, typed VM, fixed math, budgets, rollback, events, demo and snapshot links.\n",checks); return 0;
}

