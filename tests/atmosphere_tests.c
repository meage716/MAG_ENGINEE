// Asama 22.5a: isik, karanlik ve ses. Karanlik dunyayi karartir, isik (oyuncuya bagli) geri verir; arayuz etkilenmez;
// D3D11 (WARP) ayni kareyi uretir (piksel blogu ile de). Karanlikta gorus yaricapi isikla olceklenir. Noise: bekci duyar
// (Heard), sesin geldigi yere gider; kosan oyuncu ayar run_noise ile ses cikarir, yuruyen cikarmaz. Oda kayitlari
// darkness ve light; oda degisince sifirlanir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLookError(),MagRoomError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720],base_frame[1280*720];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
static double Compare(int* worst){int bad=0;*worst=0;for(int i=0;i<1280*720;++i){u32 a=soft[i]&0xFFFFFF,b=gpu[i]&0xFFFFFF;int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}if(m>*worst)*worst=m;if(m>8)++bad;}return (double)bad/(1280.0*720.0);}
static bool Step(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static double Luma(const u32* p){double s=0;for(int i=0;i<1280*720;++i)s+=((p[i]>>16)&255)+((p[i]>>8)&255)+(p[i]&255);return s;}
static int Diff(u32 a,u32 b){int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}return m;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],path[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-atmos-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdSetSettingKey("run_noise","300")&&!EdSetSettingKey("run_noise","9000"));
    {swprintf_s(path,1300,L"%ls\\data\\rooms\\second.mag",folder);FILE* f=NULL;CHECK(!_wfopen_s(&f,path,L"ab")&&f);fputs("\ndarkness 80\nlight player 200 FFE0B0\n",f);fclose(f);}
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(start>=0&&second>=0&&EdOpenRoom(start)&&EdPlay(1280,720));
    CHECK(mag_atmos.run_noise==300&&mag_atmos.darkness==0&&mag_player.active);
    // 1) API sinirlari.
    CHECK(!Darkness(-1)&&!Darkness(101)&&!Light(123456,100,0)&&!Light(PLAYER,5000,0)&&!Light(PLAYER,100,0x1000000)&&!Noise(PLAYER,0)&&!Noise(PLAYER,5000));
    // 2) Cizim: karanlik dunyayi karartir; oyuncunun isigi kendi yerini geri verir.
    f32 scale=MagBodyScale();int px=(int)((mag_player.x+mag_player.width*0.5f-MagRenderCameraX())*MagCameraZoom()),py=(int)((mag_player.y+mag_player.height*0.5f-MagRenderCameraY())*MagCameraZoom());
    CHECK(Engine_Draw(&buffer));memcpy(base_frame,soft,sizeof(base_frame));double bright=Luma(soft);
    CHECK(Darkness(80)&&Engine_Draw(&buffer));double dark=Luma(soft);fprintf(stderr,"luma dark/bright %.3f\n",dark/bright);CHECK(dark<bright*0.6);
    CHECK(Light(PLAYER,200,0xFFFFFF)&&Engine_Draw(&buffer)&&Luma(soft)>dark&&Diff(soft[py*1280+px],base_frame[py*1280+px])<=2);
    CHECK(Light(PLAYER,150,0xFFE0B0));{int count=0;for(int i=0;i<MAG_LIGHTS;++i)count+=mag_atmos.lights[i].active;CHECK(count==1&&mag_atmos.lights[0].radius==150);} // ayni nesne: isik degisir
    // 3) D3D11 (WARP): karanlik + uc isik, sonra piksel bloklariyla.
    int dir=px<640?1:-1;f32 fx=mag_player.x+mag_player.width*0.5f,fy=mag_player.y+mag_player.height;
    int lamp=Prop(fx+dir*260.0f*scale-8,fy-60,16,16),guard=Prop(fx+dir*150.0f*scale-10,fy-20,20,20);CHECK(lamp>=0&&guard>=0);
    CHECK(Light(lamp,180,0xFF9040)&&Light(guard,90,0x4080FF));
    CHECK(MagGpuInit(NULL,1280,720,true)&&Engine_Draw(&buffer)&&MagGpuReadback(gpu));int worst=0;double diff=Compare(&worst);fprintf(stderr,"darkness + 3 lights: differing %.4f%%, worst channel %d\n",diff*100,worst);CHECK(diff<0.005);
    { // 64 isik: iki cizici ayni; ekran disindaki isik listeye girmez; 65.si reddedilir
        int props[64], made=0, extra; for(int i=0;i<61;++i) { props[i]=Prop(fx-(f32)(i%9)*22.0f,fy-60-(f32)(i/9)*12.0f,8,8); if(props[i]>=0 && Light(props[i],40+(f32)(i%5)*10,0x30201C)) ++made; }
        CHECK(made==61 && (extra=Prop(fx,fy-140,4,4))>=0 && !Light(extra,50,0xFFFFFF) && Remove(extra) && (ClearError(),true));
        MagFrameLight list[MAG_LIGHTS]; CHECK(MagFrameLights(list,1280,720)>=60 && MagFrameLights(list,1,1)<30);
        CHECK(Engine_Draw(&buffer)&&MagGpuReadback(gpu)); diff=Compare(&worst); fprintf(stderr,"64 lights: differing %.4f%%, worst channel %d\n",diff*100,worst); CHECK(diff<0.005);
        for(int i=0;i<61;++i) CHECK(Light(props[i],0,0) && Remove(props[i]));
    }
    CHECK(PixelSize(3)&&Engine_Draw(&buffer)&&MagGpuReadback(gpu));diff=Compare(&worst);fprintf(stderr,"with pixel 3: differing %.4f%%, worst channel %d\n",diff*100,worst);CHECK(diff<0.005);
    CHECK(PixelSize(1)&&Light(lamp,0,0)&&Light(guard,0,0));
    // 4) Gorme: aydinlikta 200 icinde 150 gorulur; tam karanlikta isiksiz %25 (50) gorulmez; oyuncu isiktaysa gorulur.
    f32 r=200.0f/scale;CHECK(Light(PLAYER,0,0)&&Darkness(0)&&Sees(guard,r));CHECK(Darkness(100)&&!Sees(guard,r));CHECK(Light(PLAYER,100,0xFFFFFF)&&Sees(guard,r));
    CHECK(Light(PLAYER,0,0)&&Darkness(0));
    // 5) Ses: bekcinin gorusu kucuk; ses duyulur, oraya gider; kisa ses duyulmaz.
    CHECK(Guard(guard,10));int gi=MagObjectIndex(guard);CHECK(gi>=0);f32 start_x=mag_props[gi].x;
    CHECK(Noise(PLAYER,100)&&Step(1)&&!Heard(guard));
    CHECK(Noise(PLAYER,300)&&Step(1)&&Heard(guard)&&mag_agents[gi].memory>0);CHECK(Step(1)&&!Heard(guard));
    CHECK(Step(30)&&fabsf(mag_props[gi].x-start_x)>5);fprintf(stderr,"guard moved %.1f toward the noise\n",mag_props[gi].x-start_x);
    // 6) Kosan oyuncu duyulur, yuruyen duyulmaz (run_noise 300).
    CHECK(Room(EdRoomHandle(start))&&Step(3));guard=Prop(mag_player.x+mag_player.width*0.5f+dir*150.0f*scale-10,mag_player.y+mag_player.height-20,20,20);CHECK(guard>=0&&Guard(guard,10));
    {GameInput in={0};in.focused=true;Engine_SetButton(&in.keys[dir>0?KEY_A:KEY_D],true);bool heard=false;for(int i=0;i<10;++i){CHECK(Engine_Step(&in));heard=heard||Heard(guard);}CHECK(!heard);
     Engine_SetButton(&in.keys[KEY_SHIFT],true);for(int i=0;i<10;++i){CHECK(Engine_Step(&in));heard=heard||Heard(guard);}CHECK(heard);
     Engine_SetButton(&in.keys[KEY_SHIFT],false);Engine_SetButton(&in.keys[dir>0?KEY_A:KEY_D],false);CHECK(Engine_Step(&in));}
    // 7) Oda kayitlari; oda degisince sifirlanir, run_noise kalir.
    CHECK(Room(EdRoomHandle(second))&&Step(3)&&mag_atmos.darkness==0.8f&&mag_atmos.lights[0].active&&mag_atmos.lights[0].object==PLAYER&&mag_atmos.lights[0].radius==200&&mag_atmos.lights[0].color==0xFFE0B0);
    CHECK(Engine_Draw(&buffer)&&MagGpuReadback(gpu));diff=Compare(&worst);CHECK(diff<0.005);
    CHECK(Room(EdRoomHandle(start))&&Step(3)&&mag_atmos.darkness==0&&!mag_atmos.lights[0].active&&mag_atmos.run_noise==300);
    EdStop();MagGpuShutdown();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; darkness darkens the world and lights give it back, D3D11 (WARP) same frame with and without pixel blocks, sight shrinks in darkness unless the player is lit, guards hear noise and go there, running makes noise and walking does not, room records darkness and light reset with the room.\n",checks);
    return 0;
}
