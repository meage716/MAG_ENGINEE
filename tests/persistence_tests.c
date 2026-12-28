#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
typedef struct { int object,job,calls; bool menu; } TestState;
static TestState state;
static bool diverge;
static void Pulse(void) { ++state.calls; MagAddValue(1,Random(1,3)); }
void Start(void) {
    MagRemember(&state,sizeof(state)); state=(TestState){0}; TimeTools(true); RandomSeed(42);
    Player(100,100); state.object=Prop(220,200,20,10); state.job=Every(100,Pulse);
    if(diverge) MagSetValue(0,999);
}
void Game(void) {
    Walk(); if(MagKeyPressed(KEY_E)) MagAddValue(0,1);
    if(MagKeyPressed(KEY_P)) state.menu=!state.menu;
    if(MagKeyPressed(KEY_1)) MagExportReplayV1("fixture");
}
static u32 pixels[320*240];
static GameOffscreenBuffer buffer={pixels,320,240,1280};
static void Frame(GameInput in,f32 dt) { Engine_TimeFrame(&buffer,&in,dt); }
static void Steps(int count) { for(int i=0;i<count;++i) Frame((GameInput){0},MAG_FIXED_STEP); }
static void Finish(void) { while(mag_time_seeking) Frame((GameInput){0},0); }
static bool ChangeFile(int kind) {
    wchar_t path[1024]; if(!MagSavePath(path,"fixture")) return false;
    FILE* f=NULL; if(_wfopen_s(&f,path,L"r+b") || !f) return false;
    MagSaveHeader h; if(fread(&h,1,sizeof(h),f)!=sizeof(h)) { fclose(f); return false; }
    size_t n=(size_t)h.count+h.other_count; MagDiskInput* d=calloc(n ? n : 1,sizeof(*d));
    if(!d) { fclose(f); return false; }
    bool ok=fread(d,sizeof(*d),n,f)==n;
    if(kind==0) ++h.exe;
    if(kind==1 && n) d[0].flags=128;
    if(kind==2) ++h.end_hash;
    if(kind==3) ++h.version;
    h.checksum=MagPayloadHash(h,d);
    if(kind==4) h.checksum^=1;
    if(kind==5) h.count=MAG_TIME_LIMIT+1;
    rewind(f);
    ok=ok && fwrite(&h,1,sizeof(h),f)==sizeof(h) && fwrite(d,sizeof(*d),n,f)==n;
    free(d); fclose(f); return ok;
}
int main(int argc,char** argv) {
    int checks=0; Frame((GameInput){0},0); CHECK(MagRemember(&state,sizeof(state)));
    if(argc==2 && !strcmp(argv[1],"--reload")) {
        CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0);
        CHECK(!MagSaveError()[0] && MagValue(0)==1 && mag_time_is_b && MagTimeDifference()==11 && Exists(state.object) && Scheduled(state.job));
        return 0;
    }
    Steps(30); GameInput key={0}; key.e.pressed=true; Frame(key,MAG_FIXED_STEP);
    key=(GameInput){0}; key.p.pressed=true; Frame(key,MAG_FIXED_STEP);
    CHECK(MagValue(0)==1 && state.menu && state.calls==5);
    CHECK(Checkpoint()); Frame((GameInput){0},0);
    int old_object=state.object; i64 value=MagValue(1); uint64_t ticks=mag_game_ticks;
    Remove(state.object); state.object=Prop(220,200,20,10); Steps(20); state.menu=false;
    CHECK(RestoreCheckpoint()); Frame((GameInput){0},0);
    CHECK(Exists(old_object) && state.object==old_object && state.menu && MagValue(1)==value && mag_game_ticks==ticks && Scheduled(state.job));
    CHECK(MagExportReplayV1("fixture")); Frame((GameInput){0},0); CHECK(!MagSaveError()[0]);
    CHECK(strstr(SaveStatus(),"SAVED"));
    MagSetValue(0,50); state.menu=false;
    CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0);
    CHECK(!MagSaveError()[0] && MagValue(0)==1 && state.menu && state.calls==5 && mag_time_paused);
    CHECK(Exists(state.object) && Scheduled(state.job));
    // Save selected cursor while retaining an existing future and both branches.
    MagTimeSeek(&buffer,10); Finish(); key=(GameInput){0}; key.time_branch.pressed=true; Frame(key,0);
    key=(GameInput){0}; key.e.pressed=true; Frame(key,MAG_FIXED_STEP); Steps(5);
    CHECK(MagTimeDifference()==11); int cursor=mag_time_cursor,other=mag_time_other_count;
    CHECK(MagExportReplayV1("fixture")); Frame((GameInput){0},0); CHECK(!MagSaveError()[0]);
    Steps(10); CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0);
    CHECK(!MagSaveError()[0] && mag_time_cursor==cursor && mag_time_other_count==other && MagTimeDifference()==11 && mag_time_is_b);
    // Bad build/version/input/checksum never mutates running engine or registered game state.
    for(int kind=0;kind<6;++kind) {
        CHECK(MagExportReplayV1("fixture")); Frame((GameInput){0},0); CHECK(!MagSaveError()[0]); CHECK(ChangeFile(kind));
        MagTrace before=MagCaptureTrace(); TestState saved=state; int old_cursor=mag_time_cursor;
        CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0);
        MagTrace after=MagCaptureTrace();
        CHECK(MagSaveError()[0] && MagTraceDigest(&before)==MagTraceDigest(&after));
        CHECK(!memcmp(&saved,&state,sizeof(state)) && old_cursor==mag_time_cursor);
    }
    CHECK(MagExportReplayV1("fixture")); Frame((GameInput){0},0); CHECK(!MagSaveError()[0]);
    diverge=true; TestState saved=state; i64 old_value=MagValue(0);
    CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0);
    CHECK(strstr(MagSaveError(),"DIVERGED") && MagValue(0)==old_value && !memcmp(&saved,&state,sizeof(state))); diverge=false;
    CHECK(!MagExportReplayV1("../bad") && !MagExportReplayV1("a/b"));
    mag_time_unrecorded=1; CHECK(!MagExportReplayV1("fixture")); mag_time_unrecorded=0;
    // A valid file is still usable after failed load attempts.
    CHECK(MagImportReplayV1("fixture")); Frame((GameInput){0},0); CHECK(!MagSaveError()[0]);
    wchar_t saved_path[1024]; CHECK(MagSavePath(saved_path,"fixture"));
    uint64_t old_hash=1,new_hash=1; CHECK(MagHashFile(saved_path,&old_hash));
    CHECK(SetFileAttributesW(saved_path,FILE_ATTRIBUTE_READONLY));
    CHECK(MagExportReplayV1("fixture")); Frame((GameInput){0},0);
    bool failed=MagSaveError()[0]!=0;
    CHECK(SetFileAttributesW(saved_path,FILE_ATTRIBUTE_NORMAL));
    CHECK(failed && MagHashFile(saved_path,&new_hash) && old_hash==new_hash);
    // Pointer-free format and both packed mouse/key edges round-trip.
    GameInput input={0},decoded; input.mouse_left.pressed=true; input.mouse_press_x=20; input.mouse_press_y=30; input.mouse_press_inside=true;
    MagDiskInput packed=MagPackInput(&input); CHECK(MagUnpackInput(&packed,&decoded));
    CHECK(decoded.mouse_left.pressed && decoded.mouse_press_x==20 && decoded.mouse_press_inside);
    packed.x=NAN; CHECK(!MagUnpackInput(&packed,&decoded));
    // A save key in the replay must not rewrite the source file during load.
    mag_time_paused=false; key=(GameInput){0}; key.one.pressed=true; Frame(key,MAG_FIXED_STEP);
    CHECK(!MagSaveError()[0] && strstr(SaveStatus(),"SAVED"));
    old_hash=1; CHECK(MagHashFile(saved_path,&old_hash));
    wchar_t exe[1024],command[1100]; CHECK(MagExePath(exe));
    swprintf_s(command,1100,L"\"%s\" --reload",exe);
    STARTUPINFOW startup={0}; startup.cb=sizeof(startup); PROCESS_INFORMATION process={0};
    CHECK(CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process)!=0);
    CHECK(WaitForSingleObject(process.hProcess,30000)==WAIT_OBJECT_0);
    DWORD code=1; CHECK(GetExitCodeProcess(process.hProcess,&code) && code==0);
    CloseHandle(process.hProcess); CloseHandle(process.hThread);
    new_hash=1; CHECK(MagHashFile(saved_path,&new_hash) && old_hash==new_hash);
    printf("SNAPSHOT BYTES %llu / REPLAY HEADER %llu\n",(unsigned long long)MagSnapshotSize(),(unsigned long long)sizeof(MagSaveHeader));
    printf("PASS: %d checks; checkpoint, disk A/B, callbacks, corruption, compatibility and rollback.\n",checks);
    return 0;
}
