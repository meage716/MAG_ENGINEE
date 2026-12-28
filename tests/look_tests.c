// Asama 22.4a: gorunum. Ayar dosyasi (pixel, vignette, grain, grade, upscale), oda kaydi "look" (yalniz o oda; cikinca
// taban), API sinirlari; yazilim hesabi (piksel bloklari, birim LUT, vinyet, deterministik gren); LOOK komutu dunya ile
// arayuz arasinda; D3D11 (WARP) ayni kareyi uretir; pencere dikdortgeni (oran, tam sayi kat) ve fare eslemesi.
#include "../src/editor/editor_runtime.h"
#include "../tools/visual_check.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLookError(),MagGpuError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720],work[64*48];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
static double Compare(int* worst){int bad=0;*worst=0;for(int i=0;i<1280*720;++i){u32 a=soft[i]&0xFFFFFF,b=gpu[i]&0xFFFFFF;int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}if(m>*worst)*worst=m;if(m>8)++bad;}return (double)bad/(1280.0*720.0);}
static void Gradient(void){for(int y=0;y<48;++y)for(int x=0;x<64;++x)work[y*64+x]=((u32)(x*4)<<16)|((u32)(y*5)<<8)|(u32)((x*3+y*2)&255);}
static int Channel(u32 c,int k){return (int)((c>>(16-8*k))&255);}
static bool Step(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],path[1300];
    // 1) Pencere dikdortgeni ve fare.
    int v[4];mag_view_upscale=0;Engine_ViewRect(1920,1080,1280,720,v);CHECK(v[0]==0&&v[1]==0&&v[2]==1920&&v[3]==1080);
    Engine_ViewRect(1000,1000,1280,720,v);CHECK(v[0]==0&&v[1]==218&&v[2]==1000&&v[3]==563);
    mag_view_upscale=1;Engine_ViewRect(1920,1080,1280,720,v);CHECK(v[0]==320&&v[1]==180&&v[2]==1280&&v[3]==720);
    Engine_ViewRect(2600,1500,1280,720,v);CHECK(v[0]==20&&v[1]==30&&v[2]==2560&&v[3]==1440);
    Engine_ViewRect(640,360,1280,720,v);CHECK(v[2]==640&&v[3]==360);                                  // kucuk pencere: oranla kucult
    {GameInput in={0};Engine_MapPointer(&in,320+640,180+360,1920,1080,1280,720);CHECK(in.mouse_inside&&in.mouse_x==640&&in.mouse_y==360);
     Engine_MapPointer(&in,100,100,1920,1080,1280,720);CHECK(!in.mouse_inside);}
    mag_view_upscale=0;
    // 2) Yazilim hesabi, sentetik tampon.
    {GameOffscreenBuffer b={work,64,48,64*4};Gradient();MagLookPixels(&b,4,0,0,0,0,0,0,NULL,NULL,0,NULL);bool blocks=true;
     for(int y=0;y<48;++y)for(int x=0;x<64;++x)blocks=blocks&&work[y*64+x]==(((u32)((x/4*4+2)*4)<<16)|((u32)((y/4*4+2)*5)<<8)|(u32)(((x/4*4+2)*3+(y/4*4+2)*2)&255));
     CHECK(blocks);Gradient();MagLookPixels(&b,1,0,0,0.6f,0,0,0,NULL,NULL,0,NULL);CHECK(Channel(work[24*64+32],0)>=Channel(((u32)(32*4)<<16),0)-1&&Channel(work[0],1)==0&&Channel(work[47*64+63],0)<=(int)(63*4*0.42f)+1);
     static u32 g1[64*48];Gradient();MagLookPixels(&b,2,0,0,0,0.5f,7,0,NULL,NULL,0,NULL);memcpy(g1,work,sizeof(g1));Gradient();MagLookPixels(&b,2,0,0,0,0.5f,7,0,NULL,NULL,0,NULL);CHECK(!memcmp(g1,work,sizeof(g1)));
     Gradient();MagLookPixels(&b,2,0,0,0,0.5f,8,0,NULL,NULL,0,NULL);CHECK(memcmp(g1,work,sizeof(g1))!=0);CHECK(g1[0]==g1[1]&&g1[0]==g1[64]);}   // gren mantiksal piksel basina
    // 3) Proje: LUT gorselleri (birim ve sicak), ayarlar, ikinci odada look kayitlari.
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-look-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {static u32 lut[64*8];const int S=8;for(int g=0;g<S;++g)for(int b=0;b<S;++b)for(int r=0;r<S;++r){int R=r*255/(S-1),G=g*255/(S-1),B=b*255/(S-1);lut[g*64+b*S+r]=((u32)R<<16)|((u32)G<<8)|(u32)B;}
     swprintf_s(path,1300,L"%ls\\identity.png",folder);CHECK(VisualSavePng(path,lut,64,8)&&EdImportImage(path,"lut_identity")>=0);
     for(int g=0;g<S;++g)for(int b=0;b<S;++b)for(int r=0;r<S;++r){int R=r*255/(S-1),G=g*255/(S-1),B=b*255/(S-1);R=R+40>255?255:R+40;B=B*3/4;lut[g*64+b*S+r]=((u32)R<<16)|((u32)G<<8)|(u32)B;}
     swprintf_s(path,1300,L"%ls\\warm.png",folder);CHECK(VisualSavePng(path,lut,64,8)&&EdImportImage(path,"lut_warm")>=0);
     u32 flat[16*16];for(int i=0;i<256;++i)flat[i]=0x808080;swprintf_s(path,1300,L"%ls\\flat.png",folder);CHECK(VisualSavePng(path,flat,16,16)&&EdImportImage(path,"flat")>=0);}
    CHECK(EdSetSettingKey("pixel","4")&&EdSetSettingKey("vignette","50")&&EdSetSettingKey("grain","25")&&EdSetSettingKey("grade","@image.lut_warm")&&EdSetSettingKey("upscale","integer"));
    CHECK(!EdSetSettingKey("pixel","2.5")&&!EdSetSettingKey("vignette","150")&&!EdSetSettingKey("upscale","huge"));
    {swprintf_s(path,1300,L"%ls\\data\\rooms\\second.mag",folder);FILE* f=NULL;CHECK(!_wfopen_s(&f,path,L"ab")&&f);fputs("\nlook pixel 2\nlook vignette 90\nlook grade @image.lut_identity 50\n",f);fclose(f);}
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(start>=0&&second>=0&&EdOpenRoom(start)&&EdPlay(1280,720));
    CHECK(mag_look.base.pixel==4&&mag_look.base.vignette==0.5f&&mag_look.base.grain==0.25f&&mag_look.base.grade>0&&mag_look.base.amount==1&&mag_view_upscale==1);
    CHECK(mag_look.now.pixel==4);
    // Oda kaydi: yalniz o oda; geri donunce taban.
    CHECK(Room(EdRoomHandle(second))&&Step(3)&&mag_look.now.pixel==2&&mag_look.now.vignette==0.9f&&mag_look.now.amount==0.5f&&mag_look.base.pixel==4);
    CHECK(Room(EdRoomHandle(start))&&Step(3)&&mag_look.now.pixel==4&&mag_look.now.vignette==0.5f&&mag_look.now.amount==1);
    // API sinirlari.
    CHECK(!PixelSize(0)&&!PixelSize(9)&&!Vignette(150)&&!Grain(-1)&&!ColorGrade(0,200));
    {int flat=-1,ordinal=0;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_IMAGE){if(!strcmp(ed.project.entries[i].id,"image.flat"))flat=ordinal;++ordinal;}CHECK(flat>=0&&!ColorGrade(flat,1)&&strstr(MagLookError(),"S*S"));}
    CHECK(mag_look.base.pixel==4);
    // 4) LOOK komutu dunyadan sonra, arayuzden once (UIHint metni sonra gelir).
    CHECK(Engine_Draw(&buffer));{int look=-1,text_after=0;for(int i=0;i<mag_frame.count;++i){if(mag_frame.commands[i].kind==MAG_FRAME_LOOK)look=i;else if(look>=0&&mag_frame.commands[i].kind==MAG_FRAME_TEXT)++text_after;}CHECK(look>0&&text_after>0);}
    // 5) D3D11 (WARP): butun etkilerle ayni kare.
    CHECK(MagGpuInit(NULL,1280,720,true));
    double t0=MagNowUs();CHECK(Engine_Draw(&buffer));double soft_us=MagNowUs()-t0;t0=MagNowUs();CHECK(MagGpuReadback(gpu));double gpu_us=MagNowUs()-t0;
    int worst=0;double diff=Compare(&worst);fprintf(stderr,"look frame (pixel 4, warm LUT, vignette, grain): differing %.4f%%, worst channel %d\n",diff*100,worst);CHECK(diff<0.005);
    CHECK(Room(EdRoomHandle(second))&&Step(3)&&Engine_Draw(&buffer)&&MagGpuReadback(gpu));diff=Compare(&worst);fprintf(stderr,"room look (pixel 2, identity LUT 0.5): differing %.4f%%, worst channel %d\n",diff*100,worst);CHECK(diff<0.005);
    // Birim LUT tam karisimla rengi degistirmez (yazilim ve GPU).
    {int identity=-1,ordinal=0;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_IMAGE){if(!strcmp(ed.project.entries[i].id,"image.lut_identity"))identity=ordinal;++ordinal;}
     CHECK(PixelSize(1)&&Vignette(0)&&Grain(0)&&ColorGrade(-1,0));mag_look.now=mag_look.base;CHECK(Engine_Draw(&buffer));static u32 plain[1280*720];memcpy(plain,soft,sizeof(plain));
     CHECK(ColorGrade(identity,100));CHECK(Engine_Draw(&buffer));int most=0;for(int i=0;i<1280*720;++i)for(int k=0;k<3;++k){int d=abs(Channel(plain[i],k)-Channel(soft[i],k));if(d>most)most=d;}CHECK(most<=1);
     CHECK(MagGpuReadback(gpu));diff=Compare(&worst);CHECK(diff<0.005);}
    // Kapali gorunum: komut yok.
    CHECK(ColorGrade(-1,0)&&Engine_Draw(&buffer));{bool none=true;for(int i=0;i<mag_frame.count;++i)none=none&&mag_frame.commands[i].kind!=MAG_FRAME_LOOK;CHECK(none);}
    EdStop();MagGpuShutdown();mag_view_upscale=0;
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; look settings, room look records, API limits, pixel blocks, identity LUT, vignette, deterministic grain, LOOK between world and UI, D3D11 (WARP) same frame, window rect and pointer. Software %.0f us, GPU+readback %.0f us.\n",checks,soft_us,gpu_us);
    return 0;
}
