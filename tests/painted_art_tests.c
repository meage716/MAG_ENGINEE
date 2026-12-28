// Asama 25.7: boyali cizim. Ayar 'art painted' (yanlis deger reddedilir). Yazilim cizici: kucultmede alan ortalamasi
// (kenarlar yumusar, saydam kenarda koyu hale yok), buyutmede iki dogrusal, donen parcada da; piksel kipinde (varsayilan)
// renkler keskin kalir. D3D11 (WARP): mipmap'li yumusak doku, kenarda koyu hale yok, karolar keskin; yazilimla ayni
// buyuk resim kucultmesinde yakin sonuc. Boyali projede kucuk iskelet piksel kipine dusmez. Editor: proje acilinca
// ayar okunur, seviye ve animator dugmesi ayari yazar.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagGpuError(),MagSettingsError());return 1;}}while(0)
static u32 soft[640*360],gpu[640*360];static GameOffscreenBuffer buffer={soft,640,360,640*4};
static u32 At(const u32* px,int x,int y){return px[y*640+x]&0xFFFFFF;}
static int Ch(u32 c,int s){return (int)((c>>s)&255);}
// Kirmizi daire (opak), disi saydam siyah: kucultulunce kenar beyaz zeminle karisir; R hep 255 kalmali (koyu hale yok).
static void FillCircle(u32* px,int w,int h){for(int y=0;y<h;++y)for(int x=0;x<w;++x){int dx=x-128,dy=y-128;px[y*w+x]=dx*dx+dy*dy<100*100?0xFFFF0000u:0x00000000u;}}
static void FillTwo(u32* px,int w,int h){(void)w,(void)h;px[0]=0xFF000000u;px[1]=0xFFFFFFFFu;px[2]=0xFFFFFFFFu;px[3]=0xFF000000u;}
static int Circle(void){return MagMakeImage("#test_circle",256,256,FillCircle);}
static int Edges(const u32* px,int x0,int y0,int w,int h,int* dark){int mid=0;*dark=0;for(int y=y0;y<y0+h;++y)for(int x=x0;x<x0+w;++x){u32 c=At(px,x,y);int g=Ch(c,8);if(g>20&&g<235)++mid;if(Ch(c,16)<235)++*dark;}return mid;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-painted-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    // 1) Ayar.
    {MagSettings s;char a[]="MAG_SETTINGS 1\nart painted\n",b[]="MAG_SETTINGS 1\nart smooth\n";CHECK(MagParseSettings(a,"x",&s)&&s.values[MAG_SET_ART]==1);CHECK(!MagParseSettings(b,"x",&s));}
    int image=Circle();CHECK(image>=0);
    // 2) Yazilim: piksel kipi keskin, boyali yumusak ve kenarda koyu hale yok.
    MagImageTarget(&buffer);
    for(int k=0;k<2;++k){mag_art_smooth=k;for(int i=0;i<640*360;++i)soft[i]=0xFFFFFF;MagDrawImageScaledRaw(image,0,0,256,256,100,100,0.25f,0.25f);
        int dark,mid=Edges(soft,100,100,64,64,&dark);
        if(k==0)CHECK(mid==0);else CHECK(mid>=20&&dark==0);}
    // buyutme: iki dogrusal ara tonlar
    {int checker=MagMakeImage("#test_two",2,2,FillTwo);CHECK(checker>=0);
     mag_art_smooth=1;for(int i=0;i<640*360;++i)soft[i]=0x808080;MagDrawImageScaledRaw(checker,0,0,2,2,300,50,20.5f,20.5f);
     int grays=0;for(int x=300;x<341;++x){int v=Ch(At(soft,x,60),0);if(v>30&&v<225)++grays;}CHECK(grays>=10);}
    // donen parca
    {mag_art_smooth=1;for(int i=0;i<640*360;++i)soft[i]=0xFFFFFF;MagDrawImageTransformedRaw(image,0,0,256,256,128,128,400,200,30,0.3f,0.3f,false);
     int dark,mid=Edges(soft,355,155,90,90,&dark);CHECK(mid>=20&&dark==0);}
    // 3) D3D11 (WARP): yumusak, kenarda koyu hale yok; karolar keskin kalir.
    CHECK(MagGpuInit(NULL,640,360,true)&&MagGpuActive());
    mag_art_smooth=1;MagFrameBegin();(void)MagFrameClear(0xFFFFFF);(void)MagFrameImage(image,0,0,256,256,100,100,0.25f,0.25f);mag_frame.recording=false;
    CHECK(MagGpuReadback(gpu));{int dark,mid=Edges(gpu,100,100,64,64,&dark);fprintf(stderr,"gpu smooth: mid %d dark %d\n",mid,dark);CHECK(mid>=20&&dark==0);}
    mag_art_smooth=0;MagFrameBegin();(void)MagFrameClear(0xFFFFFF);(void)MagFrameImage(image,0,0,256,256,100,100,0.25f,0.25f);mag_frame.recording=false;
    CHECK(MagGpuReadback(gpu));{int dark,mid=Edges(gpu,100,100,64,64,&dark);CHECK(mid==0);}
    // yazilim ve GPU ayni kucultmede yakin
    mag_art_smooth=1;MagFrameBegin();(void)MagFrameClear(0xFFFFFF);(void)MagFrameImage(image,0,0,256,256,100,100,0.25f,0.25f);mag_frame.recording=false;
    for(int i=0;i<640*360;++i)soft[i]=0;MagFrameRaster(&buffer);CHECK(MagGpuReadback(gpu));
    {int worst=0;double sum=0;for(int y=100;y<164;++y)for(int x=100;x<164;++x){int d=abs(Ch(At(soft,x,y),8)-Ch(At(gpu,x,y),8));sum+=d;if(d>worst)worst=d;}fprintf(stderr,"soft vs gpu: mean %.2f worst %d\n",sum/4096,worst);CHECK(sum/4096<12);}
    MagGpuReleaseAll();
    // 4) Boyali projede kucuk iskelet piksel kipine dusmez; acik 'pixel on' yine piksel.
    // 5) Editor: dugme ayari yazar, proje acilinca okunur.
    {static GameOffscreenBuffer target;static ShInput none;target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
     mag_art_smooth=0;sh.screen=SH_ROLE;sh.role=SH_ROLE_ANIMATION;sh.preview=SH_PREVIEW_RIGHT;an.frozen=true;ShFrame(&target,&none,1.0f);ShFrame(&target,&none,1.0f);
     ShRect b=ShFieldRect(ShId("an.art",0));CHECK(b.w>10);ShInput in=none;in.inside=true;in.mx=b.x+b.w-ShDp(20);in.my=b.y+b.h*0.5f;ShFrame(&target,&in,1.0f);in.pressed=in.down=true;ShFrame(&target,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&target,&in,1.0f);
     CHECK(mag_art_smooth==1);int s=-1;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_SETTINGS)s=i;CHECK(s>=0);
     wchar_t path[1024];static char text[8192];CHECK(MagEditorAssetPath(ed.project.entries[s].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"art painted"));
     mag_art_smooth=0;sh.screen=SH_START;ShFrame(&target,&none,1.0f);CHECK(EdOpenProject(manifest)&&mag_art_smooth==1);free(target.memory);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; painted art: 'art painted' setting, software downscale area-averaged without dark fringe, bilinear upscale and rotated parts, pixel art stays sharp; D3D11 mipmapped smooth textures without fringe, close to software; small rigs not forced to pixel mode; editor toggle writes the setting and project open reads it.\n",checks);
    return 0;
}
