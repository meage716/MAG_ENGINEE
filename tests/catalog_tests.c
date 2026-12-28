#include "test_runtime.h"
#include "../src/game/content.h"
#include "../examples/catalog_recipes.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"CATALOG FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
static struct { int object,job; } catalog_data;
static int catalog_object,catalog_enemy,catalog_trigger,catalog_door,catalog_job,catalog_branch;
static int calls;
static void CatalogAction(void) { ++calls; }
EVENT(CatalogEvent) { ++calls; }
static void CatalogRoom(void) { RoomSize(800,600); Player(100,100); catalog_data.object=Prop(300,200,40,16); }
static bool CatalogConvert(const void* old,int bytes,void* next,int size) {
    if(bytes!=sizeof(catalog_data) || size!=sizeof(catalog_data)) return false;
    memcpy(next,old,sizeof(catalog_data)); return true;
}
void Start(void) {
    SaveIdentity("catalog-test"); State(&catalog_data,sizeof(catalog_data),1);
    MagSaveFunction(CatalogRoom); MagSaveFunction(CatalogAction);
    catalog_data.object=-1; catalog_data.job=-1; calls=0;
    Project("project.mag"); MagRoomFn(CatalogRoom);
    CatalogMovementSetup();
}
void Game(void) { CatalogMovementStep(); CatalogUIRecipe(); }
#include "generated/catalog_examples.inc"
// Taking typed function addresses catches ABI/signature drift for every catalog function.
#define MAG_API(scope,ret,name,args,...) static ret (*volatile contract_##name) args = name;
#define MAG_MACRO(...)
#include "../api/catalog.inc"
#undef MAG_API
#undef MAG_MACRO
static u32 pixels[800*600]; static GameOffscreenBuffer buffer={pixels,800,600,3200};
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
int main(void) {
    int checks=0;
#define MAG_API(scope,ret,name,args,...) CHECK(contract_##name!=NULL);
#define MAG_MACRO(...)
#include "../api/catalog.inc"
#undef MAG_API
#undef MAG_MACRO
    _Static_assert(sizeof(catalog_examples)/sizeof(catalog_examples[0])>200,"catalog completeness baseline");
    CHECK(Engine_Start(800,600)); CHECK(CatalogMovementSetup());
    f32 x=MagPlayerX(); GameInput input={0}; input.d.is_down=true;
    CHECK(Engine_Step(&input)); CHECK(fabsf(MagPlayerX()-x-3)<0.001f);
    x=MagPlayerX(); input.shift.is_down=true; CHECK(Engine_Step(&input)); CHECK(fabsf(MagPlayerX()-x-5)<0.001f);
    CHECK(CatalogInventoryRecipe()); CHECK(!UseItem(0));
    CHECK(CatalogCounterRecipe()); CHECK(Once(3) && !Once(3));
    CHECK(ScaleValue(512,3,2) && Get(GAME,512)==225);
    i64 result=99; CHECK(!CheckedAdd(INT64_MAX,1,&result) && result==99); MagClearTimingError();
    catalog_data.job=After(17,CatalogAction); CHECK(catalog_data.job>=0);
    CHECK(Engine_Step(NULL)); CHECK(calls==0 && Scheduled(catalog_data.job));
    CHECK(Engine_Step(NULL)); CHECK(calls==1 && !Scheduled(catalog_data.job));
    int object=Prop(400,400,20,10); CHECK(object>=0 && Set(object,SPEED,60) && MoveTo(object,410,400));
    for(int i=0;i<10;++i) CHECK(Engine_Step(NULL));
    CHECK(Arrived(object) && Arrived(object)); CHECK(Remove(object) && !Exists(object));
    CHECK(MiniGame(1,MINI_DOCUMENTS) && MiniDocuments(1,"AD ALI\nKOD 42","AD ALI\nKOD 42") && MiniStart(1));
    CHECK(MiniActive()); input=(GameInput){0}; input.e.pressed=true;
    CHECK(Engine_Step(&input)); CHECK(MiniStatus(1)==MINI_WON && MiniResult(1)==MINI_WON && MiniStatus(1)==MINI_NONE);
    CHECK(Set(PLAYER,ANIMATION,ANIM_HERO)); CHECK(!MagAnimationError()[0]);
    CHECK(Engine_Draw(&buffer)); bool painted=false; for(size_t i=0;i<800*600;++i) if(pixels[i]==0x90C8C0) { painted=true; break; } CHECK(painted);
    CHECK(ReplayRename("Referans") && ReplayProtect(true)); int original=ReplayCurrent();
    CHECK(Engine_Step(NULL)); CHECK(ReplayCurrent()!=original && ReplayCount()==2);
    MagBranchInfo info; CHECK(ReplayInfo(original,&info) && info.protected_branch);
    CHECK(SaveGame("catalog") && Pump()); int old=catalog_data.object; CHECK(Set(GAME,512,9));
    CHECK(LoadGame("catalog") && Pump()); CHECK(Get(GAME,512)==225 && Exists(catalog_data.object) && catalog_data.object==old);
    printf("PASS: %d checks; all API signatures link, %zu usage fragments compile; recipes verify movement, counters, inventory, timers, objects, mini-game, animation, UI, branches and save.\n",checks,sizeof(catalog_examples)/sizeof(catalog_examples[0]));
    return 0;
}
