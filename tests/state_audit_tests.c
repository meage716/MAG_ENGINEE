// Asama 22.1: durum ve kayit sagliligi. (1) Geri sarmaya giren her bolge ya diske yazilir ya gerekcesiyle disk_excluded.inc'te;
// (2) disk semasi kayit durum surumuyle eslesir (bolge degisince surum ve parmak izi guncellenmeli); (3) adim disindan yapilan
// degisiklik kendiliginden capa alir: geri sarma ve ileri oynatma sapmaz, cizim yanlis capa uretmez; (4) ara sahne kilidi ve
// kamera kaydirmasi kayitla doner; (5) baska durum surumundeki kayit acik hatayla reddedilir.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
static int state;
static void RoomA(void) { RoomSize(800,600); Player(100,100); }
void Start(void) { SaveIdentity("audit-test"); MagRememberVersion(&state,sizeof(state),1); state=0; MagSaveFunction(RoomA); TimeTools(true); MagRoomFn(RoomA); }
void Game(void) { Walk(); if(MagKeyPressed(KEY_E)) ++state; }
static u32 pixels[320*240]; static GameOffscreenBuffer buffer={pixels,320,240,1280};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
static uint64_t Digest(void) { MagTrace t=MagCaptureTrace(); return MagTraceDigest(&t); }
#define MAG_VOLATILE(n,r) {#n,r},
static const struct { const char* name; const char* reason; } volatile_regions[]={
#include "../src/engine/core/disk_excluded.inc"
};
#undef MAG_VOLATILE
// Kaydi diskte degistirip (durum surumu) iki saglamayi yeniden hesaplar.
static bool Tamper(const char* name,u32 state_version) {
    wchar_t path[1024]; if(!MagArchivePath(path,name)) return false; FILE* f=NULL; if(_wfopen_s(&f,path,L"rb")) return false;
    _fseeki64(f,0,SEEK_END); size_t size=(size_t)_ftelli64(f); rewind(f); u8* data=malloc(size); if(!data) { fclose(f); return false; }
    bool ok=fread(data,1,size,f)==size; fclose(f); MagArchiveHeader* a=(MagArchiveHeader*)data; size_t header=sizeof(*a);
    MagSnapshotHeader* s=(MagSnapshotHeader*)(data+header); s->state_version=state_version; s->checksum=MagSnapshotHash(data+header,(size_t)a->snapshot_bytes);
    uint64_t hash=UINT64_C(14695981039346656037); MagTraceHash(&hash,data,size-8); memcpy(data+size-8,&hash,8);
    if(ok && !_wfopen_s(&f,path,L"wb")) { ok=fwrite(data,1,size,f)==size; fclose(f); } else ok=false;
    free(data); return ok;
}
int main(void) {
    int checks=0;
    // (1) Bolge denetimi.
    size_t states=sizeof(mag_state_regions)/sizeof(mag_state_regions[0]),volatiles=sizeof(volatile_regions)/sizeof(volatile_regions[0]); int bad=0;
    for(size_t i=0;i<states;++i) { bool disk=false,excluded=false;
        for(size_t k=0;k<MAG_DISK_COUNT;++k) disk=disk || !strcmp(mag_state_regions[i].name,mag_disk_regions[k].name);
        for(size_t k=0;k<volatiles;++k) excluded=excluded || !strcmp(mag_state_regions[i].name,volatile_regions[k].name);
        if(disk==excluded) { fprintf(stderr,"region %s: %s\n",mag_state_regions[i].name,disk ? "both on disk and excluded" : "neither on disk nor in disk_excluded.inc"); ++bad; } }
    for(size_t k=0;k<volatiles;++k) { bool known=false; for(size_t i=0;i<states;++i) known=known || !strcmp(mag_state_regions[i].name,volatile_regions[k].name); if(!known || !volatile_regions[k].reason[0]) { fprintf(stderr,"excluded %s: not a state region or no reason\n",volatile_regions[k].name); ++bad; } }
    for(size_t k=0;k<MAG_DISK_COUNT;++k) { bool known=false; for(size_t i=0;i<states;++i) known=known || !strcmp(mag_state_regions[i].name,mag_disk_regions[k].name); if(!known) { fprintf(stderr,"disk %s: not a rollback state region\n",mag_disk_regions[k].name); ++bad; } }
    CHECK(bad==0);
    // (2) Sema ve kayit durum surumu.
    uint64_t schema=MagDiskSchema();
    if(schema!=mag_state_schemas[MAG_STATE_VERSION-1]) fprintf(stderr,"disk regions changed: set mag_state_schemas[%d] = UINT64_C(0x%016llX) (and raise MAG_STATE_VERSION once real saves exist)\n",MAG_STATE_VERSION-1,(unsigned long long)schema);
    CHECK(schema==mag_state_schemas[MAG_STATE_VERSION-1]);
    // (3) Adim disi degisiklik: capa; geri sarma sapmaz.
    CHECK(Engine_Start(320,240)); GameInput right={0}; right.d.is_down=true;
    for(int i=0;i<100;++i) CHECK(Engine_Step(&right));
    int anchors=MagOutsideAnchors(); CHECK(Place(PLAYER,mag_player.x,mag_player.y+60));                  // adim disi: oyuncu asagi
    uint64_t at150=0,at200=0; f32 y150=0;
    for(int i=0;i<100;++i) { CHECK(Engine_Step(&right)); if(ReplayStep()==150) { at150=Digest(); y150=mag_player.y; } } at200=Digest();
    CHECK(MagOutsideAnchors()==anchors+1);
    CHECK(ReplaySeek(150) && Pump()); CHECK(Digest()==at150 && mag_player.y==y150);
    CHECK(ReplaySeek(40) && Pump()); CHECK(mag_player.y<y150);                                              // capadan once: degisiklik yok
    CHECK(ReplaySeek(200) && Pump()); CHECK(Digest()==at200);
    // Cizim ve bos adimlar yanlis capa uretmez.
    for(int i=0;i<60;++i) { CHECK(Engine_Step(NULL)); CHECK(Engine_Draw(&buffer)); }
    CHECK(MagOutsideAnchors()==anchors+1);
    // (4) Ara sahne kilidi ve kamera kaydirmasi kayitla doner.
    CHECK(Cutscene(true) && CameraPan(400,300,2000) && Engine_Step(NULL)); CHECK(MagOutsideAnchors()==anchors+2);
    CHECK(SaveGame("audit") && Pump()); CHECK(Cutscene(false) && Engine_Step(NULL) && !mag_cutscene);
    CHECK(LoadGame("audit") && Pump()); CHECK(mag_cutscene && mag_camera_pan.active);
    // (5) Baska durum surumundeki kayit: anlik goruntu acilmaz, ilerleme tasinabilir metinden gelir (save_portable.c).
    CHECK(Tamper("audit",MAG_STATE_VERSION+1)); CHECK(LoadGame("audit") && Pump());
    CHECK(strstr(SaveStatus(),"ANOTHER GAME VERSION") && !mag_cutscene && !MagSaveError()[0]);
    { wchar_t path[1024]; if(MagArchivePath(path,"audit")) DeleteFileW(path); }
    printf("PASS: %d checks; %zu rollback regions (%zu on disk, %zu excluded with reasons), state version %d schema %016llX, out-of-step edit anchored (seek before/after exact, draws add none), cutscene/camera pan saved, other state version loads its progress by name.\n",
        checks,states,(size_t)MAG_DISK_COUNT,volatiles,MAG_STATE_VERSION,(unsigned long long)schema);
    return 0;
}
