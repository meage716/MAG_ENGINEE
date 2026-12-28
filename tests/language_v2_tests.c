// Oyun dili v2: sabit diziler, struct, foreach, room, wait / wait until (kayitla birlikte),
// anında yeniden yukleme ve tum demonun .magc ile oynanmasi (data/main.magc).
#include "test_runtime.h"
#include "../src/game/content.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n%s\n",__LINE__,#e,mag_script_error.text); return 1; } } while(0)
static int anchor; static int mode;
void Start(void) {
    MagRememberVersion(&anchor,sizeof(anchor),1); SaveIdentity("language-v2-test"); TimeTools(true);
    if(mode==1) Script("story/cutscene.magc");
    if(mode==2) { if(!Project("project.mag")) return; Settings("@settings.game"); RandomSeed(42); Script("@script.main"); }
}
void Game(void) {}
static bool Compile(const char* source) {
    MlHost host=MagScriptHostInfo(); bool ok=MlCompile(&mag_script_program,source,&host,&mag_script_error);
    if(ok) { MlReset(&mag_script_program,&mag_script_state); strcpy_s(mag_script_source,sizeof(mag_script_source),source); } return ok;
}
static int64_t Global(int index) { return mag_script_state.globals[index].n; }
static int Slot(const char* name) { for(int i=0;i<mag_script_program.global_count;++i) if(!strcmp(mag_script_program.globals[i],name)) return i; return -1; }
static bool Tick(int n) { mag_delta_time=MAG_FIXED_STEP; bool ok=true; for(int i=0;i<n && ok;++i) { ++mag_game_ticks; ok=ScriptStep(); } mag_delta_time=0; return ok; }
static int Waiting(void) { int n=0; for(int i=0;i<ML_FIBERS;++i) n+=mag_script_state.fibers[i].function>=0; return n; }
static u32 pixels[1280*720]; static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static bool Steps(int n) { for(int i=0;i<n;++i) if(!Engine_Step(NULL)) return false; return true; }
static bool Use(void) { GameInput in={0}; in.e.pressed=true; return Engine_Step(&in); }
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
int main(void) {
    int checks=0; CHECK(Engine_Start(1280,720));
    // Sabit diziler ve foreach.
    CHECK(Compile("int a[4]; int total; void Test(){ for(int i=0;i<4;i++){a[i]=i*10;} a[2]+=5; a[3]++; foreach (k in a) { total+=a[k]; } }"));
    CHECK(ScriptEvent("Test") && Global(Slot("total"))==66 && Global(Slot("a[2]"))==25 && mag_script_program.global_count==5);
    // struct: alanlar adli global yuvalara acilir; object varsayilani -1.
    CHECK(Compile("struct Foe { int hp; number speed; object body; }; Foe boss; Foe list[3]; int sum;"
                  "void Test(){ boss.hp=50; boss.speed=1.5; list[1].hp=7; list[2].hp=boss.hp; list[0].hp-=1; foreach (i in list) { sum+=list[i].hp; } }"));
    CHECK(ScriptEvent("Test") && Global(Slot("sum"))==56 && Global(Slot("boss.speed"))==1500 && Global(Slot("list[1].body"))==-1 && Slot("list[2].speed")>=0);
    CHECK(Compile("int a[2]; void Test(){ int i=2; a[i]=1; }")); CHECK(!ScriptEvent("Test") && strstr(MagScriptError(),"outside 0..1"));
    // Asama 20.2: yerel struct ve dizi (yerel yuvalar), yerel dizide foreach; ilk deger verilemez.
    CHECK(Compile("struct S { int x; string name; object o; }; int out; int out2; object who; void Test(){ S local; local.x=3; S many[2]; many[1].x=local.x+4; int v[3]; v[0]=1; v[2]=5; foreach (k in v) { out+=v[k]; } out2=many[1].x+many[0].x; who=many[0].o; }"));
    CHECK(ScriptEvent("Test") && Global(Slot("out"))==6 && Global(Slot("out2"))==7 && Global(Slot("who"))==-1);
    CHECK(Compile("int r; void Test(){ int a[2]; int i=2; a[i]=1; }")); CHECK(!ScriptEvent("Test") && strstr(MagScriptError(),"outside 0..1"));
    CHECK(!Compile("struct S { int x; }; void Test(){ S local = 1; }"));
    CHECK(!Compile("void Test(){ int a[2]; a = 3; }"));
    CHECK(!Compile("void Test(){ int a[65]; }"));
    CHECK(Compile("int seen; event Scene(){ int a[3]; a[1]=9; wait 50; seen=a[1]; } void Game(){}")); // bekleyen olay yerel diziyi korur
    CHECK(ScriptEvent("Scene") && Global(0)==0 && Tick(4) && Global(0)==9);
    CHECK(!Compile("struct S { int x; }; S s; void Test(){ s=1; }"));
    CHECK(!Compile("int a[0];"));
    CHECK(!Compile("int a[3]; void Test(){ a.x=1; }"));
    CHECK(!Compile("int n; void Test(){ foreach (i in n) {} }"));
    CHECK(!Compile("void Test(){ wait 10; }"));
    CHECK(!Compile("event Scene(){ wait until 5; }"));
    CHECK(!Compile("room NOWHERE { }"));
    // wait / wait until: olay durur, sonraki adimlarda ayni yerel degerlerle devam eder.
    CHECK(Compile("int step; int seen; event Scene(){ int local=7; step=1; wait 100; step=2; wait until step==3; seen=local; step=4; } void Game(){}"));
    CHECK(ScriptEvent("Scene") && Global(0)==1 && Waiting()==1);
    CHECK(Tick(5) && Global(0)==1); CHECK(Tick(1) && Global(0)==2); CHECK(Tick(3) && Global(0)==2 && Waiting()==1);
    mag_script_state.globals[0].n=3; CHECK(Tick(1) && Global(0)==4 && Global(1)==7 && Waiting()==0);
    CHECK(Compile("event Inner(){ wait 10; } event Outer(){ Inner(); }")); CHECK(!ScriptEvent("Outer") && strstr(MagScriptError(),"wait only runs directly"));
    CHECK(Compile("object who; event Struck(){ wait 50; who=Self(); }")); mag_event_self=123; CHECK(ScriptEvent("Struck")); mag_event_self=-1;
    CHECK(Tick(3) && Global(0)==123);
    // Durma noktasi: satira gelinince yerel degerler yazilir.
    CHECK(Compile("int n; number half;\nvoid Test(){ int k=4; number h=-0.5;\n n=k*2; half=h; }")); CHECK(ScriptBreak(3) && !ScriptBreak(0));
    CHECK(ScriptEvent("Test") && Global(0)==8 && mag_script_break_hit && strstr(mag_script_break_text,":3 Test k=4 h=-0.500")); mag_script_break_hit=false; MagScriptTraceStop();
    CHECK(!ScriptBreak(3) && !mag_script_break_text[0]);
    // Satir satir (18.4): durma noktasindan sonra ayni karede calisan satirlar yerel degerleriyle kaydedilir.
    CHECK(Compile("int n;\nvoid Test(){ int k=4;\n n=k*2;\n k=k+1;\n n=n+k; }")); CHECK(ScriptBreak(3));
    CHECK(ScriptEvent("Test"));
    CHECK(Global(0)==13 && mag_script_break_hit && MagScriptTraceCount()==3); mag_script_break_hit=false;
    CHECK(strstr(MagScriptTraceText(-1),"1/3") && strstr(MagScriptTraceText(0),":3 Test k=4") && strstr(MagScriptTraceText(2),":5 Test k=5"));
    CHECK(MagScriptTraceMove(1)==1 && strstr(MagScriptTraceText(-1),"2/3") && strstr(MagScriptTraceText(-1),":4 Test k=4") && MagScriptTraceMove(9)==2 && MagScriptTraceMove(-9)==0);
    MagScriptTraceClear(); CHECK(!MagScriptTraceCount() && !ScriptBreak(3));
    // Anında yeniden yukleme: globaller adla eslesir, zamanlayici yeni fonksiyona baglanir.
    CHECK(Compile("int score=5; number speed=1.5; string name=\"ada\"; event Pulse(){score+=1;} void Start(){Every(1000,Pulse);}"));
    CHECK(ScriptEvent("Start")); mag_script_state.globals[0].n=42;
    CHECK(MagScriptSwap("int extra=7; string name; int score; event Pulse(){score+=10;} void Start(){}"));
    CHECK(Global(Slot("score"))==42 && Global(Slot("extra"))==7 && !strcmp(mag_script_program.strings[Global(Slot("name"))],"ada") && Slot("speed")<0);
    CHECK(Tick(60) && Global(Slot("score"))==52);
    CHECK(!MagScriptSwap("number score; event Pulse(){} void Start(){}") && strstr(MagScriptError(),"changed type") && Slot("extra")>=0 && mag_script_state.active==1);
    CHECK(!MagScriptSwap("int score; void Start(){ missing(); }") && Slot("extra")>=0);
    // Kayitla ara sahne: bekleyen wait kayda girer ve yuklenince kaldigi yerden surer.
    mode=1; ClearError(); CHECK(Engine_Start(1280,720) && !MagScriptError()[0]);
    CHECK(Steps(8) && Global(0)==1 && Talking() && Waiting()==1);
    CHECK(SaveGame("wait-scene") && Pump());
    CHECK(Use() && !Talking() && Steps(2) && Global(0)==2); CHECK(Steps(61) && Global(0)==3);
    CHECK(LoadGame("wait-scene") && Pump()); CHECK(Global(0)==1 && Talking() && Waiting()==1);
    CHECK(Use() && Steps(2) && Global(0)==2 && Get((int)Global(1),MOVING)==1); CHECK(Steps(61) && Global(0)==3 && Talking() && Waiting()==0);
    CHECK(ScriptReload() && Global(0)==3); // kaynak degismedi: durum aynen kalir
    // Tum demo oyun dilinde (data/main.magc): veri odalari betik olaylarina baglanir.
    mode=2; ClearError(); RoomFade(0); CHECK(Engine_Start(1280,720) && !MagScriptError()[0]); CHECK(Steps(1));
    CHECK(Here()==ROOM_OFFICE && !strcmp(mag_room_title,"MAG / OFIS") && ItemCount(ITEM_BATTERY)==2);
    CHECK(Place(PLAYER,855,255)); CHECK(Use()); CHECK(ItemCount(ITEM_OFFICE_KEY)==1 && Get(GAME,GOT_KEY)==1 && Talking());
    CHECK(Use() && !Talking()); CHECK(Use()); CHECK(ItemCount(ITEM_OFFICE_KEY)==1 && Talking()); CHECK(Use() && !Talking());
    int cart=Find("cart"); CHECK(Place(PLAYER,420,860)); CHECK(Steps(2)); CHECK(Get(cart,MOVING)==1);
    CHECK(Steps(200)); CHECK(Get(cart,X)==1100); CHECK(Place(PLAYER,180,320)); CHECK(Steps(200)); CHECK(Get(cart,X)==650);
    CHECK(Get(GAME,SERVICE_PULSES)>=2 && Get(GAME,SERVICE_CODE)>=1 && Get(GAME,SERVICE_CODE)<=3);
    CHECK(SaveGame("v2-script") && Pump()); CHECK(LoadGame("v2-script") && Pump()); CHECK(Find("cart")==cart && Here()==ROOM_OFFICE);
    CHECK(Place(PLAYER,2330,580)); CHECK(Use()); CHECK(Steps(30));
    CHECK(Here()==ROOM_HALL && ItemCount(ITEM_OFFICE_KEY)==0 && Get(GAME,DOOR_OPEN)==1 && !MagExpectError()[0]);
    printf("PASS: %d checks; arrays, struct, foreach, room, wait/until with save, hot reload and the demo in .magc.\n",checks); return 0;
}
