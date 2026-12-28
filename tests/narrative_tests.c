#include "test_runtime.h"
#include "../tools/narrative_validation.c"
#include <stdio.h>
static int anchor;
static bool init_ok;
void Start(void) { MagRememberVersion(&anchor,sizeof(anchor),1); SaveIdentity("narrative-test"); TimeTools(true); init_ok=Project("project.mag") && Narrative() && Script("@script.narrative"); }
void Game(void) { ScriptStep(); }
static u32 pixels[1000*700]; static GameOffscreenBuffer buffer={pixels,1000,700,4000};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n%s\n%s\n%s\n",__LINE__,#e,MagNarrativeError(),MagScriptError(),MagSaveError()); return 1; } } while(0)
int main(void) {
    int checks=0; CHECK(Engine_Start(1000,700) && init_ok);
    CHECK(Talk(0) && Talking() && !TalkWaiting());
    int pages=0; while(!TalkWaiting() && pages<50) { CHECK(TalkNext()); ++pages; } CHECK(pages>0 && pages<50);
    CHECK(ChoiceCount()==4 && !strcmp(ChoiceAt(0),"accept"));
    CHECK(ChoiceAvailable("accept") && !ChoiceAvailable("secret") && !ChoiceAvailable("deliver") && ChoiceAvailable("leave"));
    size_t bytes=MagSnapshotSize(); u8* before=malloc(bytes); u8* after=malloc(bytes); CHECK(before && after);
    MagSnapshotCopy(before,false); u32 random=mag_random_state;
    CHECK(strstr(ChoiceWhy("secret"),"15 >= 20") && strstr(ChoiceWhy("secret"),"script/Start:14") && ChoiceCauseStep("secret")==0);
    CHECK(ChoiceAvailable("accept") && !ChoiceAvailable("secret")); MagSnapshotCopy(after,false);
    CHECK(!memcmp(before,after,bytes) && random==mag_random_state);
    CHECK(Choose("accept") && Quest(0)==1 && !strcmp(TalkNode(),"accepted"));
    CHECK(TalkNext() && !TalkActive()); CHECK(MagTakeItem(0)); CHECK(Talk(0) && MnUnpage());
    CHECK(ChoiceAvailable("deliver") && Choose("deliver") && MagQuestDone(0) && QuestStep(0)==1 && ItemCount(0)==0 && MagValue(1)==10);
    CHECK(!MagCompleteQuest(0) && MagValue(1)==10 && mag_narrative.quests[0].rewards==1);
    TalkCancel(); CHECK(Talk(0) && !ChoiceAvailable("deliver") && !ChoiceAvailable("accept"));
    // A rejected reward rolls the item, progress and choice usage back together.
    CHECK(Engine_Start(1000,700) && init_ok); CHECK(StartQuest(0) && MagTakeItem(0)); CHECK(MagSetValue(1,INT64_MAX)); CHECK(Talk(0));
    MnState original=mag_narrative; CHECK(!Choose("deliver"));
    CHECK(!memcmp(&original,&mag_narrative,sizeof(original)) && ItemCount(0)==1 && QuestStep(0)==0 && MagValue(1)==INT64_MAX);
    CHECK(MagSetValue(1,0) && Choose("deliver") && MagQuestDone(0));
    // Three valid alternatives from an identical starting state produce distinct results.
    CHECK(Engine_Start(1000,700) && init_ok); MagSetValue(0,20); CHECK(Talk(0) && MnUnpage()); MagSnapshotCopy(before,false);
    CHECK(Choose("accept") && Quest(0)==1); MagTrace a=MagCaptureTrace();
    MagSnapshotCopy(before,true); CHECK(Choose("secret") && MagFlag(0)); MagTrace b=MagCaptureTrace();
    CHECK(a.narrative!=b.narrative && a.flags!=b.flags); CHECK(TalkNext());
    for(int i=0;i<30;++i) CHECK(Engine_Step(NULL)); CHECK(MagFlag(1) && MagValue(0)==25);
    MagSnapshotCopy(before,true); CHECK(Choose("leave") && !TalkActive() && Quest(0)==0 && !MagFlag(0));
    // Existing input cannot silently select a different choice or the same choice on another node.
    MagSnapshotCopy(before,true); GameInput input={0}; input.e.pressed=true; mag_narrative.focus=0;
    MagNarrativeEncodeInput(&input); CHECK(input.story_tagged && input.story_choice);
    CHECK(Choose("secret")); CHECK(Engine_Step(&input) && !strcmp(TalkNode(),"secret") && Quest(0)==0);
    CHECK(strstr(MagNarrativeError(),"Recorded choice"));
    // Semantic payload is validated and retained in disk records.
    MagDiskInput packed=MagPackInput(&input); GameInput unpacked={0}; CHECK(MagUnpackInput(&packed,&unpacked) && unpacked.story_choice==input.story_choice);
    packed.story_tagged=0; CHECK(!MagUnpackInput(&packed,&unpacked));
    // Page and UTF-8 boundaries survive actual save/load.
    CHECK(Engine_Start(1000,700) && init_ok); CHECK(Talk(0) && TalkNext()); int page=mag_narrative.page;
    CHECK(page>0 && !((unsigned char)mag_narrative_def.nodes[mag_narrative.node].text[page]>=0x80 && (unsigned char)mag_narrative_def.nodes[mag_narrative.node].text[page]<0xC0));
    CHECK(SaveGame("narrative-test") && Pump()); TalkCancel(); CHECK(LoadGame("narrative-test") && Pump()); CHECK(TalkActive() && mag_narrative.page==page);
    CHECK(MagNarrativeValidate(&mag_narrative)); MnState corrupt=mag_narrative; corrupt.fingerprint++; CHECK(!MagNarrativeValidate(&corrupt)); corrupt=mag_narrative; corrupt.quests[0].status=2; CHECK(!MagNarrativeValidate(&corrupt));
    corrupt=mag_narrative; corrupt.quests[0].rewards=1; CHECK(!MagNarrativeValidate(&corrupt));
    // Scenarios restore the session; invariants stop at their first violated tick.
    CHECK(Engine_Start(1000,700) && init_ok); char source[32768]; MnScenario scenario;
    CHECK(MagReadDataText("story/golden.mag",source,sizeof(source)) && MnParseScenario(source,&scenario));
    MagSnapshotCopy(before,false); MnResult result=MnRunScenario(&scenario); CHECK(result.status==0); MagSnapshotCopy(after,false); CHECK(!memcmp(before,after,bytes));
    strcpy_s(source,sizeof(source),"MAG_SCENARIO 1\nalways|value|0|le|15\nset|0|20\nset|0|10\n"); CHECK(MnParseScenario(source,&scenario)); result=MnRunScenario(&scenario); CHECK(result.status==1 && result.line==2 && result.tick==0 && MagValue(0)==15);
    strcpy_s(source,sizeof(source),"MAG_SCENARIO 1\ntalk|0\nclose\n"); CHECK(MnParseScenario(source,&scenario)); result=MnRunScenario(&scenario); CHECK(result.status==2 && strstr(result.message,"WAIT"));
    strcpy_s(source,sizeof(source),"MAG_SCENARIO 1\nset|0|20\ntalk|0\nchoose|secret\nclose\nalways|value|0|le|20\nstep|60\n"); CHECK(MnParseScenario(source,&scenario)); result=MnRunScenario(&scenario); CHECK(result.status==1 && result.tick==30 && result.line==6);
    strcpy_s(source,sizeof(source),"MAG_SCENARIO 1\nstep|3601\n"); CHECK(!MnParseScenario(source,&scenario));
    // Headless and drawn stepping have the same narrative trace.
    CHECK(Talk(0) && MnUnpage()); MagSetValue(0,20); MagSnapshotCopy(before,false);
    CHECK(Choose("secret") && TalkNext()); for(int i=0;i<31;++i) CHECK(Engine_Step(NULL)); a=MagCaptureTrace();
    MagSnapshotCopy(before,true); CHECK(Choose("secret") && TalkNext()); for(int i=0;i<31;++i) CHECK(Engine_Step(NULL) && Engine_Draw(&buffer)); b=MagCaptureTrace(); CHECK(MagTraceDigest(&a)==MagTraceDigest(&b));
    // Rehearsal probes every immediate choice without altering live state/history.
    MagSnapshotCopy(before,true); MagSnapshotCopy(before,false); FILE* report=NULL; CHECK(!fopen_s(&report,"build/narrative-rehearsal-test.txt","w") && report);
    CHECK(MnRehearse(report,60)); fclose(report); MagSnapshotCopy(after,false); CHECK(!memcmp(before,after,bytes));
    // Real input replay retains the semantic decision and state hash.
    CHECK(Engine_Start(1000,700) && init_ok); input=(GameInput){0}; input.three.pressed=true; CHECK(Engine_Step(&input));
    // Open through the same Game() code path using a deterministic actor location.
    input=(GameInput){0}; for(int i=0;i<25;++i) { input.d.is_down=true; CHECK(Engine_Step(&input)); }
    input=(GameInput){0}; input.e.pressed=true; CHECK(Engine_Step(&input) && TalkActive());
    while(!TalkWaiting()) { input=(GameInput){0}; input.space.pressed=true; CHECK(Engine_Step(&input)); }
    input=(GameInput){0}; input.e.pressed=true; CHECK(Engine_Step(&input) && Quest(0)==1); uint64_t end=Engine_Tick(); a=MagCaptureTrace();
    CHECK(ReplaySeek(0) && Pump()); CHECK(Quest(0)==0); CHECK(ReplaySeek((i64)end) && Pump()); b=MagCaptureTrace(); CHECK(MagTraceDigest(&a)==MagTraceDigest(&b));
    // A recorded navigation request must not recursively start another seek.
    CHECK(Engine_Start(1000,700) && init_ok); input=(GameInput){0}; input.d.is_down=true;
    for(int i=0;i<25;++i) CHECK(Engine_Step(&input));
    input=(GameInput){0}; input.e.pressed=true; CHECK(Engine_Step(&input) && TalkActive());
    while(!TalkWaiting()) { input=(GameInput){0}; input.space.pressed=true; CHECK(Engine_Step(&input)); }
    input=(GameInput){0}; input.down.pressed=true; CHECK(Engine_Step(&input));
    input=(GameInput){0}; input.f.pressed=true; CHECK(Engine_Step(&input));
    input=(GameInput){0}; input.r.pressed=true; CHECK(Engine_Step(&input)); end=Engine_Tick(); a=MagCaptureTrace();
    CHECK(SaveBusy() && Pump() && Engine_Tick()==0);
    CHECK(ReplaySeek((i64)end) && Pump()); b=MagCaptureTrace(); CHECK(MagTraceDigest(&a)==MagTraceDigest(&b));
    // UTF-8 is drawn as one cell with an accent, not as two replacement cells.
    mag_buffer=&buffer; memset(pixels,0,sizeof(pixels)); Text(20,20,0xFFFFFF,"Ç");
    bool accent=false,second_cell=false;
    for(int y=0;y<60;++y) for(int x=0;x<60;++x) if(pixels[y*1000+x]) { if(y>=34 && x<32) accent=true; if(x>=32) second_cell=true; }
    CHECK(accent && !second_cell); mag_buffer=NULL;
    CHECK(Engine_Start(1000,700) && init_ok && Talk(0)); CHECK(Engine_Draw(&buffer));
    FILE* preview=NULL; CHECK(!fopen_s(&preview,"build/narrative-preview.ppm","wb") && preview);
    fprintf(preview,"P6\n1000 700\n255\n");
    for(int i=0;i<1000*700;++i) { fputc((int)((pixels[i]>>16)&255),preview); fputc((int)((pixels[i]>>8)&255),preview); fputc((int)(pixels[i]&255),preview); }
    CHECK(!fclose(preview));
    free(before); free(after); printf("PASS: %d narrative checks; conditions, transactions, pages, save, replay, semantic inputs, scenarios and rehearsal.\n",checks); return 0;
}
