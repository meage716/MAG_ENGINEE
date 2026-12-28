// Asama 25.7d: oyun denemesiyle bulunan eksikler. Gorsel oyun boyuna kucultulur; birbirine firca iziyle degen iki esya
// vadiden bolunur, uzak kirinti parca olmaz; 2048'den buyuk gorsel iceri alinirken kucultulur; UTF-8 BOM'lu veri
// dosyasi okunur; UI ekraninda gorunmez (look=hidden) ve gorselli dugme, tiklaninca olay; buyuk portreli konusmada oda
// basligi cizilmez; animasyon 'scale' yuzdesi; duvar dokusu 'fit'; 32'den cok gorsel; icerik grafigi UI ekranindan
// verilen anahtari gorur; ayar combat_hud false can gostergesini kapatir; editorde boy, gosterge ve oyundaki boy alanlari.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagScriptError(),MagScreenError(),MagRoomError());return 1;}}while(0)
static u32* canvas;static int CW,CH;
static void Canvas(int w,int h){free(canvas);canvas=calloc((size_t)w*h,4);CW=w,CH=h;}
static void Box(int x,int y,int w,int h,u32 c){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)if(i>=0&&j>=0&&i<CW&&j<CH)canvas[j*CW+i]=0xFF000000u|c;}
static bool Save(const wchar_t* folder,const wchar_t* name,wchar_t* out){swprintf_s(out,1200,L"%ls\\%ls",folder,name);return AseSavePng(out,canvas,CW,CH);}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Size(int asset,int* w,int* h){MagImage im;if(!EdImgLoadAsset(asset,&im))return false;*w=im.width,*h=im.height;free(im.pixels);return true;}
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static u32 Px(int x,int y){return pixels[y*1280+x]&0xFFFFFF;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
static void FillRed(u32* p,int w,int h){for(int i=0;i<w*h;++i)p[i]=0xFFFF0000u;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],p1[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-omega-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    mag_project=ed.project;
    // 1) Oyun boyuna kucult: bos kenar kirpilir, cizim 100 px boya iner (oran korunur); kucukse yalniz kirpilir.
    {Canvas(600,900);Box(100,200,200,400,0x8040C0);CHECK(Save(folder,L"uzun.png",p1));int a=EdImportImage(p1,"uzun");CHECK(a>=0);
     int w,h;CHECK(EdImageFit(a,100)&&Size(a,&w,&h)&&h==100&&w==50);CHECK(!EdImageFit(a,100)&&strstr(ed.error,"zaten"));}
    // 2) Iki esya boya iziyle bagli (koprunun boyu esyalarin %30'u): vadiden bolunur; uzaktaki ince cizgi parca olmaz.
    {Canvas(700,400);Box(20,20,240,300,0xC08040);Box(330,20,300,300,0x4060C0);Box(250,110,90,90,0x4060C0);Box(680,330,4,60,0x101010);
     CHECK(Save(folder,L"bagli.png",p1));int a=EdImportImage(p1,"bagli");CHECK(a>=0);int first=-1;CHECK(EdImageSplit(a,&first)==2);
     int w0,h0,w1,h1;CHECK(Size(first,&w0,&h0)&&Size(first+1,&w1,&h1));fprintf(stderr,"parcalar %dx%d %dx%d\n",w0,h0,w1,h1);
     CHECK(w0>=230&&w0<=300&&w1>=290&&w1<=360&&h0>=295&&h1>=295);}
    // 3) 2048'den buyuk (cizim tuvali dolduruyor): oran korunarak 2048'e iner.
    {Canvas(3000,500);Box(0,0,3000,500,0x30A060);CHECK(Save(folder,L"genis.png",p1));int a=EdImportImageTrimmed(p1,"genis");int w,h;CHECK(a>=0&&Size(a,&w,&h)&&w==2048&&h==341);}
    // 4) UTF-8 BOM'lu veri dosyasi okunur.
    {CHECK(Write("items/bom.mag","\xEF\xBB\xBFMAG_ITEM 1\nname BOM\n"));char text[256];CHECK(MagReadDataTextDisk("items/bom.mag",text,sizeof(text))&&!strncmp(text,"MAG_ITEM 1",10));}
    // 5) Animasyon 'scale' (yuzde) ve duvar dokusu 'fit'.
    {static MagAnimSet set;char image[256],text[256];strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.uzun 50 100\nclip idle 0 0 1 8 loop\nscale 300\n");
     CHECK(MagParseAnim(text,&set,image)&&set.scale==300);strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.uzun 50 100\nclip idle 0 0 1 8 loop\nscale 1000\n");CHECK(!MagParseAnim(text,&set,image));
     MagWallLook l;bool on=false;memset(&l,0,sizeof(l));MagWallParseText("walls front 200 20 20\nwall_image @image.uzun fit\n",&l,&on);CHECK(on&&l.image_fit&&!strcmp(l.image,"@image.uzun"));
     char a[]="wall_image",b[]="@image.uzun",c[]="stretch";char* w[3]={a,b,c};MagWallLook m;memset(&m,0,sizeof(m));CHECK(MagWallOption(w,3,&m)==-1);}
    // 6) 32'den cok gorsel ayni oturumda.
    {int ok=0;for(int i=0;i<48;++i){char name[32];sprintf_s(name,sizeof(name),"#omega_test_%d",i);ok+=MagMakeImage(name,4,4,FillRed)>=0;}CHECK(ok==48);}
    // 7) Ayarlar: combat_hud.
    {MagSettings s;char a[]="MAG_SETTINGS 1\ncombat_hud false\n",b[]="MAG_SETTINGS 1\ncombat_hud maybe\n";CHECK(MagParseSettings(a,"x",&s)&&s.combat_hud==2);CHECK(!MagParseSettings(b,"x",&s));}
    // 8) Proje: masa yakin plani gibi UI ekrani gorunmez ve gorselli dugmeyle; anahtar ekrandaki olaydan gelir.
    {Canvas(64,36);Box(0,0,64,36,0x336699);CHECK(Save(folder,L"arka.png",p1)&&EdImportImage(p1,"arka")>=0);
     Canvas(20,20);Box(0,0,20,20,0xE02020);CHECK(Save(folder,L"kirmizi.png",p1)&&EdImportImage(p1,"kirmizi")>=0);}
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"anahtar")>=0&&Write(ed.project.entries[EdFindAsset("@item.anahtar")].file,"MAG_ITEM 1\nname ANAHTAR\ngroup key\n"));
    CHECK(EdAddGameName("basildi",true));
    const char* screen="MAG_SCREEN 1\ndesign 1280 720\nmodal true\ntheme panel=1A1F26 accent=C9A25F text=EBE9E3 dim=78818B\n"
        "image arka 0 0 1280 720 image=@image.arka\n"
        "button gizli 100 100 200 100 look=hidden action=event:Gizli\n"
        "button resim 400 100 200 100 image=@image.kirmizi action=close\n"
        "button kutu 700 100 200 100 text=\"X\" action=close\n";
    CHECK(EdRegisterContent(MAG_CONTENT_UI,"ui.masa","ui/masa.mag",screen,NULL)>=0);
    {static MagScreenDef d;static char copy[2048];strcpy_s(copy,sizeof(copy),screen);CHECK(MagScreenParse(copy,&d)&&d.item[1].look==1&&d.item[2].look==0);
     static char out[4096];CHECK(EdScreenWrite(&d,out,sizeof(out))&&strstr(out,"button gizli 100 100 200 100 action=\"event:Gizli\" look=hidden")!=NULL);
     char bad[]="MAG_SCREEN 1\nbutton a 0 0 10 10 look=glass\n";CHECK(!MagScreenParse(bad,&d));}
    int room=EdFindAsset("@room.start"),second=EdFindAsset("@room.second"),code=EdFindAsset("@script.main");CHECK(room>=0&&second>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle TEST ODASI\nwalls\nroom 1600 900 222B32 200 420\nprop masa 600 300 80 40 AABBCC\non masa use MasaBak\ndoor right 450 @room.second lock @item.anahtar\n"));
    CHECK(Write(ed.project.entries[code].file,"event MasaBak() { Screen(\"@ui.masa\"); }\nevent Gizli() { Set(GAME, BASILDI, 1); AddItem(ITEM_ANAHTAR, 1); ScreenClose(\"\"); }\n"
        "event Konus() { Say(\"Merhaba.\"); }\nvoid Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));
    CHECK(EdSetSettingKey("combat_hud","false"));
    {static MagContentGraph g;mag_project=ed.project;MagDataSession(false);MagBuildContentGraph(&g);bool via=false;int errors=0;
     for(int i=0;i<g.source_count;++i)via=via||strstr(g.sources[i].via,"@ui.masa")!=NULL;for(int i=0;i<g.finding_count;++i)errors+=g.findings[i].error;
     MagGraphFree(&g);CHECK(via&&errors==0);}
    // Oyun
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(3));
    CHECK(mag_combat_hud_off);
    CHECK(Screen("@ui.masa")&&Steps(2)&&Engine_Draw(&buffer));
    fprintf(stderr,"gizli %06X resim %06X kutu %06X\n",Px(200,150),Px(500,150),Px(800,150));
    CHECK(Px(200,150)==0x336699);                      // gorunmez dugmenin ortasi: arkadaki resim
    CHECK(Px(100,150)==0xC9A25F);                      // odakta cerceve (ilk dugme)
    CHECK(Px(500,150)==0xE02020);                      // gorselli dugme: kendi resmi
    CHECK(Px(800,150)!=0x336699&&Px(800,150)!=0xE02020); // kutulu dugme eskisi gibi
    {const MagScreenDef* d=MagScreenTop();CHECK(d!=NULL);MagScreenRect view=MagScreenView(d,1280,720);MagScreenRect r=MagScreenBox(d,1,view);
     GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=r.x+r.w/2;in.mouse_y=in.mouse_press_y=r.y+r.h/2;in.mouse_inside=in.mouse_press_inside=true;
     CHECK(Engine_Step(&in)&&Steps(2));}
    CHECK(Get(GAME,MagGameValueId("basildi"))==1&&ItemCount(MagContentOrdinal("@item.anahtar",MAG_CONTENT_ITEM))==1&&mag_screen.count==0);
    // Buyuk portreli konusmada oda basligi cizilmez (portre basligin yerine biner).
    CHECK(Engine_Draw(&buffer));u32 title_on=Px(300,40);
    mag_talk_look.big=1;CHECK(ScriptEvent("Konus")&&Talking()&&Steps(1)&&Engine_Draw(&buffer));u32 title_off=Px(300,40);
    fprintf(stderr,"baslik %06X -> %06X\n",title_on,title_off);CHECK(title_on==0x20272F&&title_off!=0x20272F);
    mag_talk_look.big=0;CHECK(Engine_Draw(&buffer)&&Px(300,40)==0x20272F);
    EdStop();
    // 9) Editor: Gorseller sekmesinde boy alani + Kucult, oda panelinde gosterge dugmesi.
    {GameOffscreenBuffer t={0};t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);ShInput none={0};none.mx=none.my=-1;
     sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;ShFrame(&t,&none,1.0f);ShFrame(&t,&none,1.0f);
     lv.mode=LV_MODE_OBJECTS;lo.panel_tab=1;lo.img_sel=EdFindAsset("@image.genis")+1;ShFrame(&t,&none,1.0f);ShFrame(&t,&none,1.0f);
     CHECK(ShFieldRect(ShId("lo.imgfit",0)).w>10&&ShFieldRect(ShId("lo.imgfith",0)).w>10);
     ShRect b=ShFieldRect(ShId("lo.imgfit",0));ShInput in=none;in.inside=true;in.mx=b.x+b.w*0.5f;in.my=b.y+b.h*0.5f;ShFrame(&t,&in,1.0f);
     in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);ShFrame(&t,&none,1.0f);
     int w,h;CHECK(Size(EdFindAsset("@image.genis"),&w,&h)&&h==200);
     sh.screen=SH_START;ShFrame(&t,&none,1.0f);free(t.memory);}
    free(canvas);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; oyun denemesi gaps: fit image to game size, split objects joined by a paint stroke (crumbs dropped), oversized import scaled to 2048, BOM data files, anim scale percent, wall texture fit, more than 32 images, combat_hud setting, hidden and image buttons on a UI screen (click runs the event), content graph sees the key from the screen, room title hidden under a big portrait, editor size field and button.\n",checks);
    return 0;
}
