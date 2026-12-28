#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
typedef struct { int object,job,pulses; i64 extra; } TestState;
static TestState state;
static int starts;
static bool diverge;
static int version=1;
static void Pulse(void) { ++state.pulses; MagAddValue(0,Random(1,3)); }
static void RoomB(void) { RoomSize(800,600); Player(200,200); state.object=Prop(400,300,40,10); state.job=Every(100,Pulse); }
static void RoomA(void) { RoomSize(800,600); Player(100,100); state.object=Prop(300,200,40,10); state.job=Every(100,Pulse); }
static bool Convert(const void* old,int bytes,void* next,int capacity) {
    if(bytes!=sizeof(TestState) || capacity!=sizeof(TestState)) return false;
    memcpy(next,old,sizeof(TestState)); ((TestState*)next)->extra=1234; return true;
}
void Start(void) {
    ++starts; SaveIdentity("snapshot-test"); MagRememberVersion(&state,sizeof(state),version); state=(TestState){0};
    MagSaveObject(&state.object); MagSaveJob(&state.job); MagSaveFunction(RoomA); MagSaveFunction(RoomB); MagSaveFunction(Pulse);
    RandomSeed(42); TimeTools(true); MagRoomFn(RoomA); MiniGame(0,MINI_LOCK);
}
void Game(void) { if(diverge) MagAddValue(5,1); Walk(); if(MagKeyPressed(KEY_E)) MagAddValue(3,1); }
static u32 pixels[320*240]; static GameOffscreenBuffer buffer={pixels,320,240,1280};
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool ReadChild(void) {
    if(!LoadGame("cross") || !Pump()) return false;
    return starts==1 && mag_game_ticks>=4200 && Exists(state.object) && Scheduled(state.job) && state.pulses>=700;
}
int main(int argc,char** argv) {
    int checks=0; CHECK(Engine_Start(320,240));
    if(argc==2 && !strcmp(argv[1],"--child")) { CHECK(ReadChild()); return 0; }
#ifdef NDEBUG
    wchar_t own[1024],other[1024]; CHECK(MagArchivePath(own,"cross"));
    CHECK(MagExePath(other)); wchar_t* slash=wcsrchr(other,L'\\'); *slash=0; slash=wcsrchr(other,L'\\'); slash[1]=0;
    CHECK(!wcscat_s(other,1024,L"debug\\saves\\cross.magsave"));
    CHECK(CopyFileW(other,own,FALSE)); CHECK(ReadChild());
    CHECK(Engine_Start(320,240));
#endif
    bool stepped=true; for(int i=0;i<4200;++i) if(!Engine_Step(NULL)) stepped=false; CHECK(stepped);
    CHECK(Time()==70000 && ReplayLength()==4200 && state.pulses==700);
    int old_object=state.object,old_job=state.job,start_count=starts; i64 saved=MagValue(0);
    CHECK(SaveGame("cross") && Pump());
    for(int i=0;i<30;++i) Engine_Step(NULL);
    CHECK(LoadGame("cross") && Pump());
    CHECK(starts==start_count && Time()==70000 && MagValue(0)==saved && state.pulses==700);
    CHECK(Exists(state.object) && Scheduled(state.job) && state.object==old_object && state.job==old_job); // kararli tutamac
    CHECK(ReplayLength()==4200 && ReplayStep()==4200);
    CHECK(ReplaySeek(4150) && Pump()); CHECK(ReplayStep()==4150 && mag_game_ticks==4150);
    CHECK(ReplayFork()); GameInput key={0}; key.e.pressed=true; CHECK(Engine_Step(&key));
    for(int i=0;i<12;++i) Engine_Step(NULL);
    CHECK(MagValue(3)==1 && ReplayLength()==4163);
    CHECK(ReplaySwap() && Pump()); CHECK(ReplayStep()==4200 && MagValue(3)==0);
    CHECK(ReplaySwap() && Pump()); CHECK(ReplayStep()==4163 && MagValue(3)==1);
    CHECK(BugReport("short-tail") && Pump());
    wchar_t tail_path[1024]; CHECK(MagArchivePath(tail_path,"short-tail")); FILE* tail_file=NULL; MagArchiveHeader tail_header;
    CHECK(!_wfopen_s(&tail_file,tail_path,L"rb")); CHECK(fread(&tail_header,1,sizeof(tail_header),tail_file)==sizeof(tail_header)); fclose(tail_file);
    CHECK(tail_header.cursor>1 && tail_header.cursor<=601);
    CHECK(SaveGame("branches") && Pump());
    CHECK(LoadGame("branches") && Pump()); CHECK(ReplayLength()==4163 && MagValue(3)==1);
    for(int i=0;i<7;++i) CHECK(Engine_Step(NULL));
    CHECK(ReplaySwap() && Pump()); CHECK(ReplayLength()==4200 && MagValue(3)==0);
    int rollback_object=state.object; diverge=true;
    CHECK(ReplaySwap()); CHECK(!Pump()); CHECK(ReplayStep()==4200 && ReplayLength()==4200 && state.object==rollback_object && MagValue(5)==0);
    diverge=false; CHECK(ReplaySwap() && Pump()); CHECK(ReplayStep()==4170);
    CHECK(LoadGame("branches") && Pump()); CHECK(ReplaySwap() && Pump());
    GameInput ui={0}; ui.time_back.pressed=true; Engine_TimeFrame(&buffer,&ui,0); CHECK(Pump()); CHECK(ReplayStep()==4199);
    ui=(GameInput){0}; ui.time_pause.pressed=true; Engine_TimeFrame(&buffer,&ui,1.0f/60);
    CHECK(ReplayStep()==4199 && mag_game_ticks==4199 && mag_time_count==0);
    ui=(GameInput){0}; ui.time_next.pressed=true; Engine_TimeFrame(&buffer,&ui,0); CHECK(Pump()); CHECK(ReplayStep()==4200);
    mag_time_other_valid=true; ui=(GameInput){0}; ui.time_swap.pressed=true; Engine_TimeFrame(&buffer,&ui,0); CHECK(Pump()); CHECK(ReplayStep()==4163);
    CHECK(ReplaySwap() && Pump());
    CHECK(BugReport("bug") && Pump());
    CHECK(LoadGame("bug") && Pump()); CHECK(ReplayLength()<=600 && mag_game_ticks==4200);
    CHECK(Checkpoint()); MagProcessPersistence(&buffer);
    i64 checkpoint_step=ReplayStep(); CHECK(Engine_Step(NULL)); CHECK(RestoreCheckpoint()); MagProcessPersistence(&buffer);
    CHECK(ReplayStep()==checkpoint_step && ReplayLength()==checkpoint_step);
    CHECK(MagHistoryLong()); CHECK(ReplaySeek(0) && Pump()); CHECK(mag_game_ticks==4200);
    CHECK(Say("SAVE DURING DIALOGUE")); CHECK(SaveGame("dialog") && Pump());
    mag_dialog[0]=0; CHECK(LoadGame("dialog") && Pump()); CHECK(Talking() && starts==start_count);
    CHECK(Engine_Step(NULL)); CHECK(ReplaySeek(ReplayLength()) && Pump()); CHECK(Talking());
    mag_dialog[0]=0; CHECK(MiniDifficulty(0,5)); CHECK(MiniStart(0)); mag_mini_position=42;
    CHECK(SaveGame("mini") && Pump()); MagMiniFinish(3);
    CHECK(LoadGame("mini") && Pump()); CHECK(MiniActive() && mag_mini_position==42); MagMiniFinish(3);
    // Damaged files fail without changing the current engine or branch.
    wchar_t damaged[1024]; CHECK(MagArchivePath(damaged,"damaged")); FILE* broken=NULL;
    CHECK(!_wfopen_s(&broken,damaged,L"wb")); fputs("broken",broken); fclose(broken);
    i64 before_time=Time(),before_step=ReplayStep(); int before_handle=state.object;
    CHECK(LoadGame("damaged")); CHECK(!Pump());
    CHECK(Time()==before_time && ReplayStep()==before_step && state.object==before_handle && Exists(before_handle));
    wchar_t cross_path[1024]; CHECK(MagArchivePath(cross_path,"cross"));
    CHECK(CopyFileW(cross_path,damaged,FALSE)); CHECK(!_wfopen_s(&broken,damaged,L"r+b"));
    CHECK(!_fseeki64(broken,sizeof(MagArchiveHeader)+100,SEEK_SET)); int byte=fgetc(broken);
    CHECK(byte!=EOF && !_fseeki64(broken,-1,SEEK_CUR)); CHECK(fputc(byte^1,broken)!=EOF); fclose(broken);
    CHECK(LoadGame("damaged")); CHECK(!Pump()); CHECK(Time()==before_time && state.object==before_handle);
    uint64_t hash_before=1,hash_after=1; CHECK(MagHashFile(cross_path,&hash_before));
    CHECK(SetFileAttributesW(cross_path,FILE_ATTRIBUTE_READONLY)); CHECK(SaveGame("cross")); bool written=Pump();
    CHECK(SetFileAttributesW(cross_path,FILE_ATTRIBUTE_NORMAL)); CHECK(!written);
    CHECK(MagHashFile(cross_path,&hash_after) && hash_before==hash_after);
    // A callback's stable name, not its address, survives save/load and migration.
    version=2; MagRememberVersion(&state,sizeof(state),2); MagSaveObject(&state.object); MagSaveJob(&state.job);
    CHECK(!SaveBusy()); CHECK(LoadGame("cross")); CHECK(!Pump() && strstr(MagSaveError(),"VERSION"));
    CHECK(Migration(1,Convert)); CHECK(LoadGame("cross") && Pump()); CHECK(state.extra==1234 && Exists(state.object) && Scheduled(state.job));
    // Corrupt enum with a valid checksum is rejected before commit.
    size_t bytes=0; u8* raw=MagMakeSnapshot(&bytes); CHECK(raw!=NULL); MagCandidate c={0}; c.bytes=raw; c.size=bytes;
    CHECK(MagParseSnapshot(&c)); int* weapon=MagCandidateField(&c,"mag_weapon"); *weapon=999;
    CHECK(!MagValidateCandidate(&c)); MagFreeCandidate(&c);
    // New process loads directly: Start is called once, not once per replay branch.
    wchar_t exe[1024],command[1100]; CHECK(MagExePath(exe)); swprintf_s(command,1100,L"\"%s\" --child",exe);
    STARTUPINFOW startup={0}; startup.cb=sizeof(startup); PROCESS_INFORMATION process={0};
    CHECK(CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
    CHECK(WaitForSingleObject(process.hProcess,30000)==WAIT_OBJECT_0); DWORD code=1; CHECK(GetExitCodeProcess(process.hProcess,&code) && code==0);
    CloseHandle(process.hProcess); CloseHandle(process.hThread);
    printf("PASS: %d checks; 70 second direct snapshot, async IO, safe links, branches, near-bug replay, migration and new process.\n",checks);
    return 0;
}
