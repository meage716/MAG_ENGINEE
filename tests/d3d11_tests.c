// Asama 22.3: D3D11 cizici yazilim cizicisiyle ayni kare komut listesini isler; iki cizici ayni kareyi uretir (tolerans
// icinde). Sahne: kendi TTF fontuyla hazir ana menu (panel, dugme, metin), oda ve nesneler; elle kurulan liste: olcekli ve
// donen resim, 5x7 ve TTF metin, kararma. Cihaz kaybi: cihaz yeniden kurulur, kare yine ayni; cihaz yoksa yazilim yolu.
// Testler WARP (yazilimsal D3D11) kullanir: CI'da da ayni. Sureler: yazilim ve GPU cizimi.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagGpuError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
// Fark: kanal farki 8'i asan piksel orani ve en buyuk fark.
static void ShrinkArt(u32* px,int w,int h){for(int i=0;i<w*h;++i){int x=i%w,y=i/w;px[i]=x>=32?0xFFFF0000u:x==y||x+y==31?0xFF101020u:(x>8&&x<20&&y>8&&y<20)?0xFFE0B090u:0;}}
static double Compare(int* worst){int bad=0;*worst=0;for(int i=0;i<1280*720;++i){u32 a=soft[i]&0xFFFFFF,b=gpu[i]&0xFFFFFF;int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}if(m>*worst)*worst=m;if(m>8)++bad;}return (double)bad/(1280.0*720.0);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],ttf[1024];
    CHECK(GetTempPathW(1024,base)>0&&GetEnvironmentVariableW(L"WINDIR",ttf,1024)>0);wcscat_s(ttf,1024,L"\\Fonts\\arial.ttf");
    swprintf_s(folder,1100,L"%lsmag-d3d11-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdImportFont(ttf,"govde",20)>=0&&EdSetDefaultFont("@font.govde")&&EdReadyScreens()==ED_READY_SCREENS);
    int room=EdFindAsset("@room.start");CHECK(room>=0&&EdOpenRoom(room)&&EdPlay(1280,720));
    // Cihaz: WARP, ekransiz hedef.
    CHECK(MagGpuInit(NULL,1280,720,true)&&MagGpuActive()&&mag_gpu.warp);
    // 1) Oyun karesi: ana menu (TTF metin, panel, dugme) + oda.
    double t0=MagNowUs();CHECK(Engine_Draw(&buffer));double soft_us=MagNowUs()-t0;CHECK(mag_frame.count>10);
    t0=MagNowUs();CHECK(MagGpuReadback(gpu));double gpu_us=MagNowUs()-t0;
    int worst=0;double diff=Compare(&worst);fprintf(stderr,"menu frame: %d commands, differing %.4f%%, worst channel %d\n",mag_frame.count,diff*100,worst);
    CHECK(diff<0.005);
    // 2) Elle liste: olcekli/donen resim, iki font, kararma.
    {wchar_t png[1024],dir[1200],copy[1300];CHECK(GetFullPathNameW(L"data\\sprites\\desk.png",1024,png,NULL)>0);swprintf_s(dir,1200,L"%ls\\data\\sprites",folder);CreateDirectoryW(dir,NULL);swprintf_s(copy,1300,L"%ls\\desk.png",dir);CHECK(CopyFileW(png,copy,FALSE));}
    int image=MagLoadImage("sprites/desk.png");CHECK(image>=0);
    {const MagImage* im=MagImageAt(image);
     MagFrameBegin();(void)MagFrameClear(0x203040);(void)MagFrameRect(10.6f,20.2f,300.5f,80.7f,0x3366CC);(void)MagFrameRect(-50,-50,100,100,0xCC3333);
     if(im){(void)MagFrameImage(image,0,0,im->width,im->height,400.3f,40.8f,2,2);(void)MagFrameImage(image,0,0,im->width,im->height,700,60,1,1);(void)MagFrameImageX(image,0,0,im->width,im->height,(f32)im->width*0.5f,(f32)im->height*0.5f,900,300,30,1.5f,1.5f,false);}
     (void)MagFrameText(0,40,200,0xFFEEAA,"PIXEL 5x7 metin: Çğış",2);(void)MagFrameText(MagFontFind("@font.govde"),40,260,0xAAFFCC,"TTF metin: Günaydın, kapı kilitli!",1);
     (void)MagFrameRect(600,500,200,100,0x88CC88);(void)MagFrameFade(0.35f);mag_frame.recording=false;}
    for(int i=0;i<1280*720;++i)soft[i]=0x123456;MagFrameRaster(&buffer);CHECK(MagGpuReadback(gpu));
    diff=Compare(&worst);fprintf(stderr,"manual list (scaled + rotated image): %d commands, differing %.4f%%, worst channel %d\n",mag_frame.count,diff*100,worst);CHECK(diff<0.005);
    // 2b) Kucultulen piksel sanati ('native' karakter %65): iki cizicide ayni alan ortalamasi; ince cizgi kopmaz, komsu kare
    // sizmaz, bayrak yokken en yakin ornek (eski gorunum).
    {int art=MagMakeImage("kucult",64,64,ShrinkArt);CHECK(art>=0);
     for(int pass=0;pass<2;++pass){MagFrameBegin();(void)MagFrameClear(0x203040);mag_image_area=pass==0;
      (void)MagFrameImage(art,0,0,32,64,100,100,0.65f,0.65f);(void)MagFrameImage(art,0,0,32,64,200,100,0.33f,0.33f);(void)MagFrameImage(art,0,0,32,64,300,100,2,2);
      (void)MagFrameImageX(art,0,0,32,64,0,0,460,100,0,0.65f,0.65f,true);mag_image_area=false;(void)MagFrameImage(art,0,0,32,64,500,100,0.5f,0.5f);mag_frame.recording=false;
      MagFrameRaster(&buffer);CHECK(!mag_image_area&&MagGpuReadback(gpu));int changed=0,red=0,dark=0;
      for(int y=100;y<142;++y)for(int x=100;x<121;++x){u32 a=soft[y*1280+x],b=gpu[y*1280+x];int m=0;for(int s=0;s<24;s+=8){int d=abs((int)((a>>s)&255)-(int)((b>>s)&255));if(d>m)m=d;}if(m>8)++changed;if((a>>16&255)>0xE8)++red;}
      for(int y=100;y<120;++y){bool line=false;for(int x=100;x<120;++x)if(((soft[y*1280+x]>>16)&255)<0x1E)line=true;if(line)++dark;}
      diff=Compare(&worst);fprintf(stderr,"shrunk pixel art pass %d: differing %.4f%%, worst %d, in sprite %d, neighbour %d, rows with the line %d\n",pass,diff*100,worst,changed,red,dark);
      CHECK(diff<0.005&&red==0);if(pass==0){CHECK(changed==0);CHECK(dark>=15);}}}
    // 3) Cihaz kaybi: yeniden kurulur, kare yine ayni.
    int recreated=mag_gpu.recreated;mag_gpu.lost_test=true;CHECK(MagGpuReadback(gpu)&&mag_gpu.recreated==recreated+1&&MagGpuActive());
    diff=Compare(&worst);CHECK(diff<0.005);
    // 4) Cihaz yok: kurulum basarisiz, yazilim yolu.
    mag_gpu.no_device_test=true;CHECK(!MagGpuInit(NULL,1280,720,true)&&!MagGpuActive()&&strstr(MagGpuError(),"UNAVAILABLE"));mag_gpu.no_device_test=false;
    CHECK(Engine_Draw(&buffer));                                                                                            // yazilim cizici calismaya devam
    EdStop();MagGpuShutdown();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; D3D11 (WARP) and software renderers produce the same frame from one command list (menu with TTF, rooms, scaled/rotated images, pixel and TTF text, fade); device loss recreates, no device keeps software. Software %.0f us, GPU+readback %.0f us.\n",checks,soft_us,gpu_us);
    return 0;
}
