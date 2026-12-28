#include "test_runtime.h"
#include <stdio.h>
#include "../examples/replay_branch_demo.h"
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
static int state;
static void RoomA(void) { RoomSize(800,600); Player(100,100); }
void Start(void) { SaveIdentity("tree-test"); MagRememberVersion(&state,sizeof(state),1); state=0; MagSaveFunction(RoomA); TimeTools(true); MagRoomFn(RoomA); }
void Game(void) { if(MagKeyPressed(KEY_E)) { ++state; MagAddValue(0,1); } }
static u32 pixels[320*240]; static GameOffscreenBuffer buffer={pixels,320,240,1280};
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Rewrite(const char* source,const char* dest,bool v2) {
    wchar_t a[1024],b[1024]; if(!MagArchivePath(a,source) || !MagArchivePath(b,dest)) return false;
    FILE* f=NULL; if(_wfopen_s(&f,a,L"rb")) return false;
    _fseeki64(f,0,SEEK_END); size_t size=(size_t)_ftelli64(f); rewind(f);
    u8* data=malloc(size); if(!data) { fclose(f); return false; }
    bool ok=fread(data,1,size,f)==size; fclose(f);
    MagArchiveHeader* h=(MagArchiveHeader*)data; size_t header=sizeof(*h);
    if(v2) size-=(size_t)h->portable_bytes; // v2'de tasinabilir metin yok (gecmisten sonra gelir)
    if(v2) { h->version=2; header=sizeof(MagArchiveV2); }
    else h->branches[2].parent=3; // Self-parent; checksum remains valid.
    size_t body=size-sizeof(*h)-8; uint64_t hash=UINT64_C(14695981039346656037);
    MagTraceHash(&hash,data,header); MagTraceHash(&hash,data+sizeof(*h),body);
    if(ok && !_wfopen_s(&f,b,L"wb")) { ok=fwrite(data,1,header,f)==header && fwrite(data+sizeof(*h),1,body,f)==body && fwrite(&hash,1,8,f)==8; fclose(f); }
    else ok=false;
    free(data); return ok;
}
int main(int argc,char** argv) {
    int checks=0; CHECK(Engine_Start(320,240)); MagBranchInfo info;
    if(argc==2 && !strcmp(argv[1],"--child")) {
        CHECK(LoadGame("tree") && Pump()); CHECK(ReplayCount()==5 && ReplayCurrent()==6);
        CHECK(!ReplayInfo(4,&info)); CHECK(ReplayInfo(2,&info) && info.parent==1 && info.fork_step==5 && info.protected_branch);
        CHECK(!strcmp(info.name,"Mektubu ver") && !strcmp(info.reason,"Mektup teslim edildi")); return 0;
    }
    CHECK(ReplayCount()==1 && ReplayCurrent()==1); CHECK(ReplayRename("Ana akis"));
    for(int i=0;i<20;++i) CHECK(Engine_Step(NULL));
    CHECK(ReplaySeek(5) && Pump()); uint64_t prefix=mag_history.index[mag_history.cursor-1].parent;
    int deliver=ReplayBranch("Mektubu ver"); CHECK(deliver==2); CHECK(ReplayReason("Mektup teslim edildi"));
    CHECK(mag_history.index[mag_history.cursor-1].parent==prefix); // Shared nodes, not copied input history.
    GameInput key={0}; key.e.pressed=true; CHECK(Engine_Step(&key)); CHECK(Engine_Step(&key)); CHECK(state==2);
    CHECK(ReplayProtect(true)); CHECK(ReplaySelect(1) && Pump()); CHECK(state==0 && ReplayLength()==20);
    CHECK(ReplaySeek(10) && Pump()); int hide=ReplayBranch("Mektubu sakla"); CHECK(hide==3);
    CHECK(Engine_Step(&key)); for(int i=0;i<3;++i) CHECK(Engine_Step(NULL));
    CHECK(ReplayProtect(true)); uint64_t reference=mag_history.branches[2].head;
    CHECK(Engine_Step(&key)); CHECK(ReplayCurrent()==4 && state==2 && mag_history.branches[2].head==reference);
    CHECK(ReplayInfo(4,&info) && info.parent==3 && info.fork_step==14 && !info.protected_branch);
    CHECK(ReplaySelect(3) && Pump()); CHECK(state==1 && ReplayLength()==14);
    CHECK(ReplayDelete(4)); // Inactive leaf can be removed; active reference remains.
    CHECK(ReplaySelect(1) && Pump()); CHECK(!ReplayDelete(2)); // Protected.
    CHECK(!ReplayDelete(1)); CHECK(!ReplayRename("Mektubu ver"));
    CHECK(ReplayBranch("Ucuncu secim")==5); CHECK(ReplayInfo(5,&info) && info.parent==1);
    CHECK(ReplaySelect(1) && Pump()); CHECK(ReplayProtect(true)); CHECK(ReplayLimit(5));
    uint64_t tick=Engine_Tick(); CHECK(!Engine_Step(&key)); CHECK(ReplayCount()==4 && ReplayCurrent()==1 && Engine_Tick()==tick);
    CHECK(ReplayLimit(6)); CHECK(Engine_Step(&key)); CHECK(ReplayCurrent()==6 && ReplayCount()==5);
    CHECK(ReplayProtect(true)); CHECK(SaveGame("tree") && Pump());
    CHECK(LoadGame("tree") && Pump()); CHECK(ReplayCurrent()==6 && ReplayCount()==5);
    CHECK(!ReplayInfo(4,&info)); CHECK(ReplayBranchAt(3)==5 && ReplayBranchAt(5)==-1);
    CHECK(Rewrite("tree","bad-tree",false)); CHECK(LoadGame("bad-tree")); CHECK(!Pump());
    CHECK(ReplayCurrent()==6 && ReplayCount()==5 && state==1);
    CHECK(ReplaySelect(1) && Pump()); CHECK(!ReplayDelete(3)); // Protected; child/parent checks below.
    CHECK(ReplayProtect(false)); CHECK(Checkpoint()); MagProcessPersistence(&buffer);
    CHECK(ReplayRename("Referans")); CHECK(RestoreCheckpoint()); MagProcessPersistence(&buffer); CHECK(MagSaveError()[0]);
    CHECK(SaveGame("legacy-source") && Pump()); CHECK(Rewrite("legacy-source","v2-tree",true));
    CHECK(LoadGame("v2-tree") && Pump()); CHECK(ReplayCount()==2 && ReplayCurrent()==1);
    CHECK(ReplaySelect(2) && Pump()); CHECK(state==2 && ReplayLength()==7);
    CHECK(LoadGame("tree") && Pump()); CHECK(ReplaySelect(3) && Pump()); CHECK(ReplayProtect(false));
    CHECK(ReplayLimit(10)); CHECK(ReplayBranch("Alt dal")==7); CHECK(ReplaySelect(1) && Pump()); CHECK(!ReplayDelete(3));
    CHECK(ReplayDelete(7)); CHECK(ReplayDelete(3)); CHECK(!ReplayInfo(3,&info));
    // Normal controls: F8 forks, Shift+F8 protects, F10 / Shift+F10 cycle live branches.
    key=(GameInput){0}; key.time_branch.pressed=true; Engine_TimeFrame(&buffer,&key,0); CHECK(ReplayCurrent()==8);
    key.shift.is_down=true; Engine_TimeFrame(&buffer,&key,0); CHECK(ReplayInfo(8,&info) && info.protected_branch);
    key=(GameInput){0}; key.time_swap.pressed=true; Engine_TimeFrame(&buffer,&key,0); CHECK(Pump()); CHECK(ReplayCurrent()==1);
    key.shift.is_down=true; Engine_TimeFrame(&buffer,&key,0); CHECK(Pump()); CHECK(ReplayCurrent()==8);
    CHECK(ReplayLesson()); CHECK(ReplayInfo(9,&info) && info.parent==8 && !info.protected_branch);
    CHECK(ReplayInfo(8,&info) && info.protected_branch && !strcmp(info.name,"Referans"));
    wchar_t exe[1024],command[1100]; CHECK(MagExePath(exe)); swprintf_s(command,1100,L"\"%s\" --child",exe);
    STARTUPINFOW startup={0}; startup.cb=sizeof(startup); PROCESS_INFORMATION process={0};
    CHECK(CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
    CHECK(WaitForSingleObject(process.hProcess,30000)==WAIT_OBJECT_0); DWORD code=1; CHECK(GetExitCodeProcess(process.hProcess,&code) && code==0);
    CloseHandle(process.hProcess); CloseHandle(process.hThread);
    printf("PASS: %d checks; multi-branch tree, protection, budget, delete, v2 migration, corrupt metadata, controls and new process.\n",checks); return 0;
}
