// Asama 25.2b: onizlemenin rol kipleri. Seviye tasarimcisi (secili oda, serbest kamera surukleme), yazilimci/test
// (oyunun kendi ilk odasi), animator (karakter tek basina, zemin izgarasi, durum degistirme, oyuncu yurumez), senarist
// (secili diyalog oyunda baslar), UI/UX (secili ekran, cozunurluk), ses (calan sesler listesi); her rolun paneli tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,sh_pv.status);return 1;}}while(0)
static void Ticks(int n,GameInput* in){for(int i=0;i<n;++i)ShPvTick(in,1.0/60.0);}
static u32 At(int x,int y){return ((const u32*)sh_pv.frame.memory)[y*sh_pv.frame.width+x]&0xFFFFFF;}
static bool Repo(char* out,size_t cap){char dir[MAX_PATH];if(!GetCurrentDirectoryA(MAX_PATH,dir))return false;for(int k=0;k<6;++k){char probe[MAX_PATH+40];sprintf_s(probe,sizeof(probe),"%s\\api\\catalog.inc",dir);if(GetFileAttributesA(probe)!=INVALID_FILE_ATTRIBUTES){strcpy_s(out,cap,dir);return true;}char* s=strrchr(dir,'\\');if(!s)return false;*s=0;}return false;}
int main(void){
    int checks=0;wchar_t base[1024],root[1100],folder[1200],manifest[1300],walker[1300];char repo[MAX_PATH];
    CHECK(GetTempPathW(1024,base)>0&&Repo(repo,sizeof(repo)));swprintf_s(root,1100,L"%lsmag-pvmodes-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root));
    swprintf_s(folder,1200,L"%ls\\oyun",root);swprintf_s(manifest,1300,L"%ls\\data\\project.mag",folder);swprintf_s(walker,1300,L"%hs\\examples\\aseprite\\walker.aseprite",repo);
    CHECK(EdNewProject(folder,false)&&EdOpenProject(manifest));
    int anim=EdImportAseprite(walker,"walker");CHECK(anim>=0);
    int guard=EdNewContent(MAG_CONTENT_CHARACTER,"guard");CHECK(guard>=0);
    int talk=EdNewDialogue("hello",EdFindAsset("@character.guard"));CHECK(talk>=0);
    int screens=EdReadyScreens();CHECK(screens>0);int ui=-1;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_UI){ui=i;break;}CHECK(ui>=0);
    anim=EdFindAsset("@anim.walker");talk=EdFindAsset("@dialogue.hello");CHECK(anim>=0&&talk>=0);
    int start=EdRoomHandle(EdFindAsset("rooms/start.mag")),second=EdRoomHandle(EdFindAsset("rooms/second.mag"));

    // 1) Seviye tasarimcisi: secili oda; serbest kamera oyuncuyu izlemez, surukleyerek gezilir; geri: oyun kamerasi.
    ShPvRole(SH_PV_GAME,-1);CHECK(ShPvStart()&&sh_pv.mode==SH_PV_GAME&&Here()==start);
    CHECK(ShPvSetRoom("rooms/second.mag")&&Here()==second);
    f32 cx=MagCameraX();ShPvModeButton();CHECK(sh_pv.free_camera);CHECK(CameraPan(cx+300,0,0)&&MagCameraX()==cx+300);
    GameInput in={0};Engine_SetButton(&in.keys[KEY_D],true);sh_pv.focus=true;Ticks(30,&in);CHECK(MagCameraX()==cx+300);
    ShPvModeButton();CHECK(!sh_pv.free_camera);Ticks(2,&in);CHECK(MagCameraX()!=cx+300);sh_pv.focus=false;Engine_SetButton(&in.keys[KEY_D],false);
    // 2) Yazilimci/test: oyun girisinden (Start'in kendi odasi), secili oda ne olursa olsun.
    ShPvRole(SH_PV_ENTRY,-1);CHECK(sh_pv.running&&sh_pv.mode==SH_PV_ENTRY&&Here()==start);
    // 3) Animator: secili animasyon tek basina; zemin izgarasi; durum degisir; oyuncu klavyeyle yurumez.
    ShPvRole(SH_PV_STAGE,anim);CHECK(sh_pv.running&&sh_pv.mode==SH_PV_STAGE&&mag_player_pose.enabled&&!strcmp(sh_pv.asset,ed.project.entries[anim].file));
    Ticks(2,NULL);{int grid=0,floor=0;for(int x=0;x<320;++x)grid+=At(x,10)==0x1F262E;for(int y=0;y<180;++y)floor+=At(20,y)==0x3A4552;CHECK(sh_pv.frame.width==320&&grid>=15&&grid<=25&&floor==1);}
    int clip=sh_pv.clip;ShPvModeButton();CHECK(sh_pv.clip!=clip&&mag_anim_sets[mag_player_pose.set].clips[sh_pv.clip].defined);
    {f32 x0=Get(PLAYER,X);sh_pv.focus=true;Engine_SetButton(&in.keys[KEY_D],true);Ticks(20,&in);CHECK(Get(PLAYER,X)==x0);Engine_SetButton(&in.keys[KEY_D],false);sh_pv.focus=false;}
    // Animasyon secilmezse ilk animasyon; animasyon yoksa nedenini yazar (bu projede var).
    ShPvRole(SH_PV_STAGE,-1);CHECK(sh_pv.running&&!strcmp(sh_pv.asset,ed.project.entries[anim].file));
    // 4) Senarist: secili diyalog oyunun icinde baslar; bastan dugmesi yeniden baslatir.
    ShPvRole(SH_PV_DIALOGUE,talk);CHECK(sh_pv.running&&TalkActive()&&!sh_pv.status[0]);
    CHECK(TalkCancel()&&!TalkActive()&&ShPvRestart()&&TalkActive());
    // 5) UI/UX: secili ekran acik; cozunurluk dugmesi motoru o boyda baslatir.
    ShPvRole(SH_PV_SCREEN,ui);char ref[96];sprintf_s(ref,sizeof(ref),"@%s",ed.project.entries[ui].id);
    CHECK(sh_pv.running&&ScreenShown(ref)&&sh_pv.frame.width==960);
    ShPvModeButton();CHECK(sh_pv.running&&sh_pv.frame.width==1280&&sh_pv.frame.height==720&&ScreenShown(ref));
    Ticks(2,NULL);CHECK(sh_pv.running);
    // 6) Ses: odada oyun; calan sesler listelenir (asagida kabuk ciziminde).
    ShPvRole(SH_PV_SOUND,-1);CHECK(sh_pv.running&&sh_pv.mode==SH_PV_SOUND&&sh_pv.frame.width==sh_pv_sizes[sh_pv.size][0]); // cozunurluk her kipte ortak

    // 7) Kabuk: her rolun kipi; panel ve kip dugmesi tasmadan (1x, 2x; sag ve alt); ses listesi; serbest kamera surukleme.
    {static GameOffscreenBuffer target;target.width=1400;target.height=900;target.pitch=1400*4;target.memory=calloc(1400*900,4);CHECK(target.memory);
     ShInput none={0};none.mx=-1;none.my=-1;sh.screen=SH_ROLE;
     strcpy_s(mag_audio.voices[0].file,256,"sounds/very_long_ambience_name_for_testing_the_list.ogg");mag_audio.voices[0].bus=AUDIO_MUSIC;mag_audio.voices[0].gain=800;
     for(int r=0;r<SH_ROLES;++r)for(int place=0;place<3;place+=2)for(int s=1;s<=2;++s){sh.role=r;sh.preview=place;sh.selected_asset=-1;
         ShFrame(&target,&none,(f32)s);CHECK(sh_pv.mode==sh_roles[r].preview&&sh_pv.running&&shu.overflow==0);}
     memset(&mag_audio.voices[0],0,sizeof(mag_audio.voices[0]));
     // Serbest kamera: karede surukle, kamera ters yone kayar.
     sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;ShFrame(&target,&none,1.0f);CHECK(sh_pv.mode==SH_PV_GAME);
     CHECK(ShPvSetRoom("rooms/second.mag"));ShPvModeButton();CHECK(sh_pv.free_camera);CHECK(CameraPan(400,100,0));ShFrame(&target,&none,1.0f);
     f32 x0=MagCameraX(),y0=MagCameraY();ShInput d=none;d.inside=true;d.mx=sh_pv_screen.x+sh_pv_screen.w*0.5f;d.my=sh_pv_screen.y+sh_pv_screen.h*0.5f;d.pressed=d.down=true;
     ShFrame(&target,&d,1.0f);d.pressed=false;d.mx+=40;d.my+=10;ShFrame(&target,&d,1.0f);CHECK(MagCameraX()<x0-10&&MagCameraY()<=y0);
     d.down=false;d.released=true;ShFrame(&target,&d,1.0f);
     sh.screen=SH_START;ShFrame(&target,&none,1.0f);CHECK(!sh_pv.running);free(target.memory);}

    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; preview role modes: level room and free camera drag, programmer/test from the game's entry, animator stage with floor grid and state switch, writer dialogue in game, UI screen at chosen resolution, sound list; every role panel draws without overflow.\n",checks);
    return 0;
}
