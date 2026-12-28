// Asama 22.4b: parcaciklar ve ekran gecisleri. Hazir parcaciklar (ortam, kaynak, patlama) durum tutmaz: ayni adim ayni
// kare, adim ilerleyince degisir; patlama biter ve yeri yeniden kullanilir; 48 yayici siniri; oda degisince silinir ve oda
// kaydi "particles" kurar. Gecis bicimleri (fade, wipe, iris, pixel): ayar, oda kaydi, API; gercek oda gecisinde
// piksellesme. Parcacik ve iris dikdortgen komutlariyla: D3D11 (WARP) ayni kareyi uretir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLookError(),MagRoomError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
static MagFrameCommand saved[MAG_FRAME_LIMIT];static int saved_count;
static double Compare(int* worst){int bad=0;*worst=0;for(int i=0;i<1280*720;++i){u32 a=soft[i]&0xFFFFFF,b=gpu[i]&0xFFFFFF;int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}if(m>*worst)*worst=m;if(m>8)++bad;}return (double)bad/(1280.0*720.0);}
static bool Step(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static int Rects(void){int n=0;for(int i=0;i<mag_frame.count;++i)n+=mag_frame.commands[i].kind==MAG_FRAME_RECT;return n;}
static int Active(void){int n=0;for(int i=0;i<MAG_EMITTERS;++i)n+=mag_fx.emitters[i].active;return n;}
static const MagFrameCommand* LastOf(int kind){for(int i=mag_frame.count-1;i>=0;--i)if(mag_frame.commands[i].kind==kind)return &mag_frame.commands[i];return NULL;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],path[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-fx-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdSetSettingKey("room_transition","iris")&&!EdSetSettingKey("room_transition","spin"));
    {swprintf_s(path,1300,L"%ls\\data\\rooms\\second.mag",folder);FILE* f=NULL;CHECK(!_wfopen_s(&f,path,L"ab")&&f);fputs("\nparticles snow\nparticles embers 300 200 time 30\ntransition wipe\n",f);fclose(f);}
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(start>=0&&second>=0&&EdOpenRoom(start)&&EdPlay(1280,720));
    CHECK(mag_fx.transition==MAG_TRANSITION_IRIS&&mag_fx.transition_base==MAG_TRANSITION_IRIS&&Active()==0);
    // 1) API sinirlari ve ortam parcaciklari.
    CHECK(Particles(99,0,0,0)==-1&&Particles(PARTICLES_RAIN,0,0,-1)==-1&&Particles(PARTICLES_RAIN,0,0,3600001)==-1&&Particles(-1,0,0,0)==-1);
    CHECK(Engine_Draw(&buffer));int plain=Rects();
    int rain=Particles(PARTICLES_RAIN,0,0,0);CHECK(rain>=0&&Engine_Draw(&buffer)&&Rects()>=plain+100);int with_rain=Rects();
    // Ayni adim ayni liste; adim ilerleyince parcaciklar yer degistirir.
    saved_count=mag_frame.count;memcpy(saved,mag_frame.commands,sizeof(MagFrameCommand)*(size_t)saved_count);
    CHECK(Engine_Draw(&buffer)&&mag_frame.count==saved_count&&!memcmp(saved,mag_frame.commands,sizeof(MagFrameCommand)*(size_t)saved_count));
    CHECK(Step(1)&&Engine_Draw(&buffer)&&memcmp(saved,mag_frame.commands,sizeof(MagFrameCommand)*(size_t)saved_count)!=0);
    // 2) Patlama: 24 kivilcim, 0.6 sn sonra biter, yeri yeniden kullanilir.
    int spark=Particles(PARTICLES_SPARKS,400,300,0);CHECK(spark>=0&&spark!=rain&&Engine_Draw(&buffer)&&Rects()>=with_rain+20);
    CHECK(Step(45)&&Engine_Draw(&buffer)&&Rects()<=with_rain+2);
    CHECK(Particles(PARTICLES_SMOKE,500,400,0)==spark);
    // 3) 48 yayici siniri, durdurma.
    CHECK(StopParticles(-1)&&Active()==0);for(int i=0;i<MAG_EMITTERS;++i)CHECK(Particles(PARTICLES_SMOKE,(f32)(100+i*40),300,0)==i);
    CHECK(Particles(PARTICLES_SMOKE,0,0,0)==-1&&strstr(MagLookError(),"48"));CHECK(StopParticles(3)&&!StopParticles(3)&&!StopParticles(99)&&Particles(PARTICLES_EMBERS,200,200,0)==3);
    // Sureli kaynak: sure + omur sonunda parcacik kalmaz.
    CHECK(StopParticles(-1));{int timed=Particles(PARTICLES_EMBERS,600,300,500);CHECK(timed>=0&&Step(20)&&Engine_Draw(&buffer)&&Rects()>plain);CHECK(Step(150)&&Engine_Draw(&buffer)&&Rects()==plain);}
    // 4) Oda: yayicilar silinir, oda kaydi kurar; gecis bicimi o odada.
    CHECK(Particles(PARTICLES_RAIN,0,0,0)>=0&&Room(EdRoomHandle(second))&&Step(3));CHECK(Active()==2&&mag_fx.transition==MAG_TRANSITION_WIPE&&mag_fx.transition_base==MAG_TRANSITION_IRIS);
    CHECK(Room(EdRoomHandle(start))&&Step(3)&&Active()==0&&mag_fx.transition==MAG_TRANSITION_IRIS);
    // 5) Gecis bicimleri (kararma 0.5).
    CHECK(!RoomTransition(9)&&RoomTransition(TRANSITION_FADE));mag_fade_amount=0.5f;
    CHECK(Engine_Draw(&buffer));{const MagFrameCommand* f=LastOf(MAG_FRAME_FADE);CHECK(f&&f->w==0.5f);}
    CHECK(RoomTransition(TRANSITION_WIPE)&&Engine_Draw(&buffer)&&!LastOf(MAG_FRAME_FADE));{const MagFrameCommand* c=&mag_frame.commands[mag_frame.count-1];CHECK(c->kind==MAG_FRAME_RECT&&c->x==0&&c->w==640&&c->h==720);}
    CHECK((soft[360*1280+10]&0xFFFFFF)==0);
    CHECK(RoomTransition(TRANSITION_PIXEL)&&Engine_Draw(&buffer));{const MagFrameCommand* l=LastOf(MAG_FRAME_LOOK);CHECK(l&&l->sx==8&&!LastOf(MAG_FRAME_FADE));}
    CHECK(RoomTransition(TRANSITION_IRIS)&&Engine_Draw(&buffer));CHECK(Rects()>plain+200);
    {int px=(int)((mag_player.x+mag_player.width*0.5f-MagRenderCameraX())*MagCameraZoom()),py=(int)((mag_player.y+mag_player.height*0.5f-MagRenderCameraY())*MagCameraZoom());CHECK(mag_player.active&&px>0&&px<1280&&py>0&&py<720);
     static u32 open_frame[1280*720];mag_fade_amount=0;CHECK(Engine_Draw(&buffer));memcpy(open_frame,soft,sizeof(open_frame));mag_fade_amount=0.5f;CHECK(Engine_Draw(&buffer));CHECK(soft[py*1280+px]==open_frame[py*1280+px]);int fx=px<640?1279:0,fy=py<360?719:0;CHECK((soft[fy*1280+fx]&0xFFFFFF)==0);} // iris ortasi acik
    mag_fade_amount=1;CHECK(Engine_Draw(&buffer));{bool black=true;for(int i=0;i<1280*720;i+=97)black=black&&(soft[i]&0xFFFFFF)==0;CHECK(black);}
    // 6) D3D11 (WARP): parcaciklar + iris ayni kare.
    CHECK(MagGpuInit(NULL,1280,720,true));mag_fade_amount=0.45f;CHECK(Particles(PARTICLES_RAIN,0,0,0)>=0&&Particles(PARTICLES_EMBERS,640,400,0)>=0&&Particles(PARTICLES_SMOKE,300,500,0)>=0&&Step(30));mag_fade_amount=0.45f;
    CHECK(Engine_Draw(&buffer)&&MagGpuReadback(gpu));int worst=0;double diff=Compare(&worst);fprintf(stderr,"particles + iris: %d commands, differing %.4f%%, worst channel %d\n",mag_frame.count,diff*100,worst);CHECK(diff<0.005);
    CHECK(RoomTransition(TRANSITION_PIXEL)&&Engine_Draw(&buffer)&&MagGpuReadback(gpu));diff=Compare(&worst);fprintf(stderr,"pixel transition: differing %.4f%%, worst channel %d\n",diff*100,worst);CHECK(diff<0.005);
    mag_fade_amount=0;
    // 7) Gercek oda gecisi: pikselleserek kararir, yeni oda acilir.
    CHECK(RoomFade(300)&&RoomTransition(TRANSITION_PIXEL)&&Room(EdRoomHandle(second))&&Step(9)&&mag_fade_phase==1&&Engine_Draw(&buffer));{const MagFrameCommand* l=LastOf(MAG_FRAME_LOOK);CHECK(l&&l->sx>2);}
    CHECK(Step(60)&&mag_fade_phase==0&&Active()==2);
    EdStop();MagGpuShutdown();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; particle presets are stateless (same step same frame), bursts end and slots are reused, 48 emitter limit, rooms clear and room records start emitters; fade/wipe/iris/pixel transitions from settings, room record and API, real room change pixelates; D3D11 (WARP) same frame.\n",checks);
    return 0;
}
