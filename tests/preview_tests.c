// Asama 25.2a: canli onizleme. Gecici projede oyunun kendisi onizlemede calisir; duzenleme kilitlenmez; editorde ya da
// disarida degisen dosya ve kaydedilmemis oda belgesi onizlemeye ayni oda ve ayni oyuncu konumuyla yansir; duraklat,
// kare kare, geri sar, bastan; betik hatasinda durur, duzelince kendiliginden doner.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,sh_pv.status);return 1;}}while(0)
static bool WriteText(const wchar_t* path,const char* text){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static void Ticks(int n,GameInput* in){for(int i=0;i<n;++i)ShPvTick(in,1.0/60.0);}
static u32 Bg(void){return ((const u32*)sh_pv.frame.memory)[120*SH_PV_W+480]&0xFFFFFF;} // odanin bos zemini
static void Pump(void){for(int i=0;i<100000&&(SaveBusy()||StoryBusy());++i)ShPvTick(NULL,0);}
int main(void){
    int checks=0;wchar_t base[1024],root[1100],folder[1200],manifest[1300],room[1300],script[1300],image[1300];static char text[32768];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(root,1100,L"%lsmag-preview-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));
    swprintf_s(folder,1200,L"%ls\\oyun",root);swprintf_s(manifest,1300,L"%ls\\data\\project.mag",folder);
    swprintf_s(room,1300,L"%ls\\data\\rooms\\start.mag",folder);swprintf_s(script,1300,L"%ls\\data\\main.magc",folder);swprintf_s(image,1300,L"%ls\\dot.png",root);
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root)); // kabuk ayarlari kullanicinin klasorune yazilmaz
    CHECK(EdNewProject(folder,false)&&EdOpenProject(manifest)&&!ed.loaded);

    // 1) Proje acik, oda belgesi acik degil: onizleme ilk odada, oyunun kodu (script.main) ile baslar.
    CHECK(ShPvStart()&&sh_pv.running&&!ed.playing&&Here()==EdRoomHandle(EdFindAsset("rooms/start.mag")));
    CHECK(Bg()==0x222B32);
    // 2) Klavye yalniz odaktayken oyuna gider; D basili 30 adim: oyuncu saga yurur.
    GameInput in={0};Engine_SetButton(&in.keys[KEY_D],true);
    f32 x0=Get(PLAYER,X);Ticks(30,&in);CHECK(sh_pv.steps==30&&Get(PLAYER,X)==x0);
    sh_pv.focus=true;Ticks(30,&in);CHECK(Get(PLAYER,X)>x0+20);
    CHECK(ShPvSoundOn());sh_pv_mute=true;CHECK(!ShPvSoundOn());sh_pv_mute=false;ShPvPause(true);CHECK(!ShPvSoundOn());ShPvPause(false); // Eksikler 18: oyunun sesi
    sh_pv.speed=50;CHECK(!ShPvSoundOn());sh_pv.speed=0;CHECK(ShPvSoundOn());
    Engine_SetButton(&in.keys[KEY_D],false);Ticks(2,&in);sh_pv.focus=false;CHECK(!ShPvSoundOn());
    // 3) Duraklat: sure gecse de adim yok; kare kare tek adim.
    i64 at=ReplayStep();ShPvPause(true);Ticks(20,NULL);CHECK(ReplayStep()==at);
    ShPvStep();Ticks(1,NULL);CHECK(ReplayStep()==at+1);
    // 4) Geri sar: bir saniye (60 adim) geri; sonra devam edilebilir.
    CHECK(ReplayStep()>=60);i64 before=ReplayStep();CHECK(ShPvRewind(1));Pump();CHECK(ReplayStep()==before-60&&sh_pv.paused);
    // Gecmisteyken kare kare: kayitli gelecekten bir adim; oynat: o andan yeni dal (eski gelecek korunur).
    ShPvStep();Ticks(1,NULL);Pump();CHECK(ReplayStep()==before-59&&ReplayCount()==1);
    ShPvPause(false);Ticks(10,NULL);CHECK(ReplayStep()==before-49&&ReplayCount()==2&&!Error()[0]);

    // 5) Editorde degisen dosya (yeniden boyama): ayni oda, ayni oyuncu konumu, yeni arka plan.
    f32 px=Get(PLAYER,X),py=Get(PLAYER,Y);int restarts=sh_pv.restarts;
    CHECK(EdRead(room,text,sizeof(text)));{char* c=strstr(text,"222B32");CHECK(c);memcpy(c,"336644",6);}
    EdJournalBreak();CHECK(EdWriteText(room,text));Ticks(1,NULL);
    CHECK(sh_pv.restarts==restarts+1&&sh_pv.running&&Here()==EdRoomHandle(EdFindAsset("rooms/start.mag")));
    CHECK(fabsf(Get(PLAYER,X)-px)<1&&fabsf(Get(PLAYER,Y)-py)<1&&Bg()==0x336644);
    // 6) Editor disinda degisen dosya: yarim saniyelik dosya ozeti yakalar.
    CHECK(EdRead(room,text,sizeof(text)));{char* c=strstr(text,"336644");CHECK(c);memcpy(c,"553322",6);}
    Sleep(20);CHECK(WriteText(room,text));sh_pv.last_poll=0;Ticks(1,NULL);CHECK(sh_pv.restarts==restarts+2&&Bg()==0x553322);
    // 7) Kaydedilmemis oda belgesi: dosya degismeden onizleme belgedeki hali gosterir; duzenleme kilitlenmez.
    CHECK(EdOpenRoom(EdFindAsset("rooms/start.mag")));Ticks(1,NULL);
    {MagLayout next=ed.doc;next.background=0x114477;CHECK(EdCommit(&next)&&EdDirty());}
    Ticks(1,NULL);CHECK(sh_pv.running&&Bg()==0x114477&&EdRead(room,text,sizeof(text))&&strstr(text,"553322"));
    CHECK(EdUndo()&&!EdDirty());Ticks(1,NULL);CHECK(Bg()==0x553322);
    // Onizleme calisirken icerik eklenir (klasik Oynat'ta "once durdur" denirdi); onizleme yenilenir.
    {static const unsigned char png[]={0x89,0x50,0x4E,0x47,0x0D,0x0A,0x1A,0x0A,0x00,0x00,0x00,0x0D,0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1F,0x15,0xC4,
        0x89,0x00,0x00,0x00,0x0A,0x49,0x44,0x41,0x54,0x78,0x9C,0x63,0x00,0x01,0x00,0x00,0x05,0x00,0x01,0x0D,0x0A,0x2D,0xB4,0x00,0x00,0x00,0x00,0x49,0x45,0x4E,0x44,0xAE,0x42,0x60,0x82};
     FILE* f=NULL;CHECK(!_wfopen_s(&f,image,L"wb"));fwrite(png,1,sizeof(png),f);fclose(f);}
    EdJournalBreak();CHECK(EdImportImage(image,"dot")>=0);Ticks(1,NULL);CHECK(sh_pv.running&&EdFindAsset("@image.dot")>=0&&!Error()[0]);
    // 8) Oda secimi: onizleme ikinci odanin basindan; bastan: ayni oda.
    CHECK(ShPvSetRoom("rooms/second.mag")&&Here()==EdRoomHandle(EdFindAsset("rooms/second.mag"))&&Bg()==0x2B2632);
    Ticks(5,NULL);CHECK(ShPvRestart()&&Here()==EdRoomHandle(EdFindAsset("rooms/second.mag"))&&ReplayStep()<=2);
    // 9) Betik hatasi: onizleme durur ve nedenini yazar; hata duzelince kendiliginden yeniden baslar.
    static char good[32768];CHECK(EdRead(script,good,sizeof(good)));
    EdJournalBreak();CHECK(EdWriteText(script,"void Start() { Room(ROOM_START) }\n"));Ticks(1,NULL);
    CHECK(!sh_pv.running&&sh_pv.failed&&strstr(sh_pv.status,"Betik"));
    EdJournalBreak();CHECK(EdWriteText(script,good));Ticks(1,NULL);CHECK(sh_pv.running&&!sh_pv.failed);
    // 10) Durdur: motor serbest, klasik Oynat calisabilir.
    ShPvStop();CHECK(!sh_pv.running&&!ed_play_room[0]);CHECK(EdPlay(960,540)&&ed.playing);EdStop();

    // 11) Kabuk cizimi: onizleme paneli denetimleri ve kare tasmadan cizer (sag, alt; 1x ve 2x).
    {static GameOffscreenBuffer target;target.width=1400;target.height=900;target.pitch=1400*4;target.memory=calloc(1400*900,4);CHECK(target.memory);
     ShInput none={0};none.mx=-1;none.my=-1;sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;
     for(int place=0;place<3;++place)for(int s=1;s<=2;++s){sh.preview=place;ShFrame(&target,&none,(f32)s);CHECK(shu.overflow==0&&sh_pv.running);
         CHECK(sh_pv_screen.w>80&&sh_pv_screen.x>=sh.r_preview.x&&sh_pv_screen.x+sh_pv_screen.w<=sh.r_preview.x+sh.r_preview.w+1);}
     // Kareye tiklamak odagi verir, disina tiklamak alir.
     ShInput click=none;click.mx=sh_pv_screen.x+sh_pv_screen.w*0.5f;click.my=sh_pv_screen.y+sh_pv_screen.h*0.5f;click.pressed=click.down=click.inside=true;
     ShFrame(&target,&click,2.0f);CHECK(sh_pv.focus);
     // Fare oyuna gider: konum karenin pikselinde, sol ve sag tik (dovus onizlemede).
     {GameInput g={0};ShPvMouseInput(&g);
      CHECK(g.mouse_inside&&g.mouse_left.pressed&&fabsf(g.mouse_x-sh_pv.frame.width*0.5f)<4&&fabsf(g.mouse_y-sh_pv.frame.height*0.5f)<4);
      ShInput up=click;up.pressed=up.down=false;up.rpressed=up.rdown=true;ShFrame(&target,&up,2.0f);
      Engine_BeginInputFrame(&g);ShPvMouseInput(&g);CHECK(g.keys[KEY_MOUSE_RIGHT].pressed&&!g.mouse_left.is_down&&g.mouse_left.released);
      up.rpressed=up.rdown=false;ShFrame(&target,&up,2.0f);Engine_BeginInputFrame(&g);ShPvMouseInput(&g);CHECK(!g.keys[KEY_MOUSE_RIGHT].is_down);}
     click.mx=5;click.my=200;ShFrame(&target,&click,2.0f);CHECK(!sh_pv.focus);
     // 12) Tam ekran ve ayri pencere dugmeleri (istek win32_shell.c'ye); olcek kipleri; sabit proje cozunurlugu.
     {sh.preview=SH_PREVIEW_RIGHT;ShFrame(&target,&none,1.0f);
      const char* ids[2]={"pv.full","pv.window"};bool* want[2]={&sh_pv_want_full,&sh_pv_want_window};
      for(int b=0;b<2;++b){ShRect br=ShFieldRect(ShId(ids[b],0));CHECK(br.w>0);
       ShInput c=none;c.mx=br.x+br.w*0.5f;c.my=br.y+br.h*0.5f;c.inside=true;ShFrame(&target,&c,1.0f);
       c.pressed=c.down=true;ShFrame(&target,&c,1.0f);c.pressed=c.down=false;c.released=true;ShFrame(&target,&c,1.0f);
       CHECK(*want[b]);*want[b]=false;}
      u32* fm=sh_pv.frame.memory;int FW=sh_pv.frame.width,FH=sh_pv.frame.height;CHECK(FW==960&&FH==540);
      for(int y=0;y<FH;++y)for(int x=0;x<FW;++x)fm[y*FW+x]=(x&1)?0xFFFFFF:0; // tek piksellik cizgiler
      static u32 half[480*270];GameOffscreenBuffer hb={half,480,270,480*4};
      ShBegin(&hb,&none,1.0f);ShRect a=ShPvBlitMode((ShRect){0,0,480,270},SH_PV_FIT);ShEnd();
      CHECK(a.w==480&&a.h==270&&sh_pv_shown_k==0.5f);
      CHECK((half[100*480+33]&255)==127&&(half[100*480+34]&255)==127); // kuculurken ortalama: cizgiler gri kalir (kaybolmaz)
      u32* big=calloc(2000*1200,4);CHECK(big);GameOffscreenBuffer bb={big,2000,1200,2000*4};
      ShBegin(&bb,&none,1.0f);a=ShPvBlitMode((ShRect){0,0,2000,1200},SH_PV_INTEGER);ShEnd();
      CHECK(a.w==1920&&a.h==1080&&sh_pv_shown_k==2); // 2.08 -> 2 (piksel net)
      CHECK((big[(size_t)(int)(a.y+10)*2000+(size_t)(a.x+4)]&0xFFFFFF)==0&&(big[(size_t)(int)(a.y+10)*2000+(size_t)(a.x+5)]&0xFFFFFF)==0&&(big[(size_t)(int)(a.y+10)*2000+(size_t)(a.x+2)]&0xFFFFFF)==0xFFFFFF);
      ShBegin(&bb,&none,1.0f);a=ShPvBlitMode((ShRect){0,0,2000,1200},SH_PV_FIT);ShEnd();CHECK(a.w==2000&&sh_pv_shown_k>2.08f);
      static u32 one[500*300];GameOffscreenBuffer ob={one,500,300,500*4};
      ShBegin(&ob,&none,1.0f);a=ShPvBlitMode((ShRect){0,0,500,300},SH_PV_ONE);ShEnd();
      CHECK(a.w==960&&a.x==-230&&sh_pv_shown_k==1&&(one[10*500+0]&0xFFFFFF)==((230&1)?0xFFFFFFu:0u)&&(one[10*500+1]&0xFFFFFF)==0xFFFFFF); // kirpilir
      free(big);
      sh_pv.scale=SH_PV_INTEGER;ShFrame(&target,&none,1.0f);CHECK(shu.overflow==0&&sh_pv_screen.w==960*floorf(fminf(sh.r_preview.w/960.0f,10))||sh_pv_screen.w<=sh.r_preview.w);
      sh_pv.scale=SH_PV_FIT;
      CHECK(EdSetSettingKey("resolution","640x360"));sh_pv.size=2;CHECK(ShPvStart()&&sh_pv.frame.width==640&&sh_pv.size==0); // sabit: hep oyunun boyu
      CHECK(EdSetSettingKey("resolution",NULL));CHECK(ShPvStart()&&sh_pv.frame.width==960);}
     sh.screen=SH_START;ShFrame(&target,&none,1.0f);CHECK(!sh_pv.running);free(target.memory);}

    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; live preview runs the game in the shell without locking edits, keyboard only when focused, mouse position and both buttons reach the game, pause/step/rewind/restart, editor and outside file changes and the unsaved room reload at the same spot, room choice, script error stops and recovers, shell panel draws without overflow.\n",checks);
    return 0;
}
