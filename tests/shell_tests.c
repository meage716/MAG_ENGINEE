// Asama 25.1a: yeni editor kabugu. Baslangic ekrani ve rol ekranlari pencere acmadan cizilir:
//   - rol karti tiklaninca rol ekrani acilir; "Roller" baslangica doner; "Klasik gorunum" istegi rolun eski karsiligini tasir;
//   - yerlesim alti pencere boyu ve dort DPI olceginde, dort onizleme yerinde bozulmaz (paneller pencerede, ust uste binmez,
//     calisma alani yeterli genislikte) ve metin kutularina sigar;
//   - ayirici surukleyince panel buyur, olcu ayar dosyasina yazilir ve yeniden yuklenir; onizleme yeri degisir;
//   - Ctrl+P paleti icerik ve komut bulur, Enter istegi uretir;
//   - altin goruntuler (yazisiz cizim; yazi tipi surumunden bagimsiz) baslangic ve rol ekranini korur.
#include "../src/editor/editor_runtime.h"
#include "../tools/visual_check.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static u32 pixels[3840*2160];
static GameOffscreenBuffer Buffer(int w,int h){GameOffscreenBuffer b={pixels,w,h,w*4};return b;}
static ShInput Mouse(f32 x,f32 y){ShInput in;memset(&in,0,sizeof(in));in.mx=x;in.my=y;in.inside=true;return in;}
static void Frame(int w,int h,f32 scale,ShInput in){GameOffscreenBuffer b=Buffer(w,h);ShFrame(&b,&in,scale);}
// Tiklama: fare uzerine gelir, basar, birakir (uc kare).
static void Click(int w,int h,f32 scale,f32 x,f32 y){ShInput in=Mouse(x,y);Frame(w,h,scale,in);in.pressed=in.down=true;Frame(w,h,scale,in);in.pressed=false;in.down=false;in.released=true;Frame(w,h,scale,in);}
static bool Within(ShRect r,int w,int h){return r.x>=0&&r.y>=0&&r.x+r.w<=(f32)w+0.5f&&r.y+r.h<=(f32)h+0.5f&&r.w>0&&r.h>0;}
static bool Apart(ShRect a,ShRect b){return a.x+a.w<=b.x+0.5f||b.x+b.w<=a.x+0.5f||a.y+a.h<=b.y+0.5f||b.y+b.h<=a.y+0.5f;}
static f32 Mid(ShRect r,bool y){return y?r.y+r.h*0.5f:r.x+r.w*0.5f;}
static void ClickRect(ShRect r){Click(1280,720,1.0f,Mid(r,false),Mid(r,true));}
// Denetime kimligiyle tiklama: once bir kare cizilir (yerler o karenin kaydindan; rol ekrani yeni acildiysa da).
static void ClickId(const char* key,int i){ShInput none;memset(&none,0,sizeof(none));none.mx=-1;none.my=-1;Frame(1280,720,1.0f,none);ClickRect(ShFieldRect(ShId(key,i)));}
// "Daha fazla" menusunden oge: menu acilir, oge tiklanir (yerleri son karenin kayitlarindan).
static void MoreMenu(int item){ClickId("top.more",0);ClickId("sh.menu",item);}
int main(void){
    int checks=0;
    {wchar_t temp[MAX_PATH],folder[MAX_PATH];GetTempPathW(MAX_PATH,temp);swprintf_s(folder,MAX_PATH,L"%lsmag-shell-%lu",temp,GetCurrentProcessId());CreateDirectoryW(folder,NULL);SetEnvironmentVariableW(L"LOCALAPPDATA",folder);} // kullanicinin ayarlarina dokunma
    {wchar_t path[MAX_PATH];if(ShSettingsPath(path,MAX_PATH))DeleteFileW(path);}
    CHECK(ShFontsLoad()&&shu.fonts[SH_FONT_BODY].ok&&shu.fonts[SH_FONT_BOLD].ok);
    // 1) Altin goruntuler: proje acik degilken, yazisiz (yalniz yerlesim ve sekiller).
    char message[256];shu.no_text=true;
    Frame(1280,720,1.0f,Mouse(-1,-1));CHECK(sh.screen==SH_START);
    {bool ok=VisualCheck("shell-start",pixels,1280,720,message,sizeof(message));fprintf(stderr,"%s\n",message);CHECK(ok);}
    ShOpenRole(SH_ROLE_LEVEL);Frame(1280,720,1.0f,Mouse(-1,-1));
    {bool ok=VisualCheck("shell-role",pixels,1280,720,message,sizeof(message));fprintf(stderr,"%s\n",message);CHECK(ok);}
    shu.no_text=false;sh.screen=SH_START;
    // 2) Proje acilir; rol karti rol ekranini acar, Roller geri doner, Klasik istek uretir.
    wchar_t manifest[MAX_PATH];CHECK(GetFullPathNameW(L"data\\project.mag",MAX_PATH,manifest,NULL)>0&&EdOpenProject(manifest));
    Frame(1280,720,1.0f,Mouse(-1,-1));if(shu.overflow){CreateDirectoryW(L"build",NULL);VisualSavePng(L"build\\shell-start-text.png",pixels,1280,720);fprintf(stderr,"overflow %d\n",shu.overflow);}CHECK(sh.project_name[0]&&shu.overflow==0);
    Click(1280,720,1.0f,Mid(sh.r_cards[SH_ROLE_ANIMATION],false),Mid(sh.r_cards[SH_ROLE_ANIMATION],true));CHECK(sh.screen==SH_ROLE&&sh.role==SH_ROLE_ANIMATION);
    ClickId("top.home",0);CHECK(sh.screen==SH_START);
    Click(1280,720,1.0f,Mid(sh.r_cards[SH_ROLE_STORY],false),Mid(sh.r_cards[SH_ROLE_STORY],true));CHECK(sh.screen==SH_ROLE&&sh.role==SH_ROLE_STORY);
    MoreMenu(SH_MORE_CLASSIC);CHECK(sh.request==SH_REQ_CLASSIC&&sh.request_arg==sh_roles[SH_ROLE_STORY].classic);sh.request=0;
    // 3) Yerlesim: alti boy, dort olcek, dort onizleme yeri, yedi rol.
    static const int sizes[][2]={{1280,720},{1920,1080},{1024,640},{2560,1440},{3840,2160},{800,600}};static const f32 scales[]={1.0f,1.25f,1.5f,2.0f};
    int layouts=0,overflow=0;
    for(int s=0;s<6;++s)for(int k=0;k<4;++k)for(int place=0;place<SH_PREVIEW_PLACES;++place)for(int role=0;role<SH_ROLES;++role){
        int w=sizes[s][0],h=sizes[s][1];f32 scale=scales[k];if((f32)w/scale<1000||(f32)h/scale<600)continue; // en kucuk mantiksal boy 1000x600 dp
        sh.preview=place;ShOpenRole(role);Frame(w,h,scale,Mouse(-1,-1));++layouts;overflow+=shu.overflow;if(shu.overflow)fprintf(stderr,"tasan: %s (rol %d, %dx%d x%.2f, yer %d)\n",shu.overflow_text,role,w,h,scale,place);
        CHECK(Within(sh.r_top,w,h)&&Within(sh.r_side,w,h)&&Within(sh.r_center,w,h)&&Within(sh.r_bottom,w,h));
        CHECK(Apart(sh.r_side,sh.r_center)&&Apart(sh.r_side,sh.r_bottom)&&Apart(sh.r_center,sh.r_bottom)&&Apart(sh.r_top,sh.r_side)&&Apart(sh.r_top,sh.r_center));
        if(place!=SH_PREVIEW_WINDOW){CHECK(Within(sh.r_preview,w,h)&&Apart(sh.r_preview,sh.r_side)&&Apart(sh.r_preview,sh.r_center)&&Apart(sh.r_preview,sh.r_bottom)&&Apart(sh.r_preview,sh.r_top));}
        CHECK(sh.r_center.w>=ShDp(200)&&sh.r_center.h>=ShDp(150));
        sh.screen=SH_START;Frame(w,h,scale,Mouse(-1,-1));overflow+=shu.overflow;for(int i=0;i<SH_ROLES;++i)CHECK(Within(sh.r_cards[i],w,h));
    }
    fprintf(stderr,"layouts checked: %d, text overflow: %d\n",layouts,overflow);CHECK(layouts>=100&&overflow==0);
    // Kucuk pencere (800x600, 1.0): yerlesim yine pencerede ve ust uste degil.
    sh.preview=SH_PREVIEW_RIGHT;ShOpenRole(SH_ROLE_CODE);Frame(800,600,1.0f,Mouse(-1,-1));CHECK(Within(sh.r_center,800,600)&&Apart(sh.r_side,sh.r_center)&&Apart(sh.r_center,sh.r_preview));
    // 4) Ayirici: yan panel 100 piksel buyur, kaydedilir ve yeniden yuklenir.
    ShOpenRole(SH_ROLE_LEVEL);sh.preview=SH_PREVIEW_RIGHT;Frame(1280,720,1.0f,Mouse(-1,-1));f32 before=sh.panels[SH_ROLE_LEVEL].side;
    {f32 bx=sh.r_side.x+sh.r_side.w+ShDp(3),by=Mid(sh.r_side,true);ShInput in=Mouse(bx,by);Frame(1280,720,1.0f,in);in.pressed=in.down=true;Frame(1280,720,1.0f,in);in.pressed=false;in.mx=bx+100;Frame(1280,720,1.0f,in);in.down=false;in.released=true;Frame(1280,720,1.0f,in);}
    CHECK(fabsf(sh.panels[SH_ROLE_LEVEL].side-(before+100))<0.5f);
    sh.loaded_settings=false;sh.panels[SH_ROLE_LEVEL].side=0;Frame(1280,720,1.0f,Mouse(-1,-1));CHECK(fabsf(sh.panels[SH_ROLE_LEVEL].side-(before+100))<0.5f);
    // Onizleme yeri: dugme sagdan sola alir; onizleme yan panelin solunda.
    MoreMenu(SH_MORE_PLACE+SH_PREVIEW_LEFT);CHECK(sh.preview==SH_PREVIEW_LEFT);Frame(1280,720,1.0f,Mouse(-1,-1));CHECK(sh.r_preview.x<sh.r_side.x);
    sh.loaded_settings=false;Frame(1280,720,1.0f,Mouse(-1,-1));CHECK(sh.preview==SH_PREVIEW_LEFT);sh.preview=SH_PREVIEW_RIGHT;
    // 5) Ctrl+P: "office" yaz, oda bulunur, Enter odayi kendi rolunde acar.
    {ShInput in=Mouse(-1,-1);in.ctrl_p=true;Frame(1280,720,1.0f,in);CHECK(sh.palette);in=Mouse(-1,-1);const char* q="office";for(int i=0;q[i];++i)in.chars[in.char_count++]=(u32)q[i];Frame(1280,720,1.0f,in);
     ShResult results[SH_RESULTS];int n=ShResults(results,SH_RESULTS);int office=-1;for(int i=0;i<n;++i)if(results[i].kind==1&&!strcmp(results[i].text,"room.office"))office=i;CHECK(office>=0);
     sh.palette_select=office;in=Mouse(-1,-1);in.enter=true;Frame(1280,720,1.0f,in);CHECK(!sh.palette&&sh.request==0&&sh.screen==SH_ROLE&&sh.role==SH_ROLE_LEVEL&&sh.selected_asset>=0&&!strcmp(ed.project.entries[sh.selected_asset].id,"room.office"));}
    {ShInput in=Mouse(-1,-1);in.ctrl_p=true;Frame(1280,720,1.0f,in);in=Mouse(-1,-1);const char* q="senarist";for(int i=0;q[i];++i)in.chars[in.char_count++]=(u32)q[i];Frame(1280,720,1.0f,in);in=Mouse(-1,-1);in.enter=true;Frame(1280,720,1.0f,in);CHECK(sh.screen==SH_ROLE&&sh.role==SH_ROLE_STORY);}
    // Esc paleti kapatir, istek uretmez.
    {ShInput in=Mouse(-1,-1);in.ctrl_p=true;Frame(1280,720,1.0f,in);in=Mouse(-1,-1);in.escape=true;Frame(1280,720,1.0f,in);CHECK(!sh.palette&&sh.request==0);}
    // 6) Son projeler: acilan proje listeye girer ve kaydedilir.
    ShRecentAdd(manifest);sh.loaded_settings=false;sh.recent_count=0;Frame(1280,720,1.0f,Mouse(-1,-1));CHECK(sh.recent_count==1);
    {wchar_t path[MAX_PATH];if(ShSettingsPath(path,MAX_PATH))DeleteFileW(path);}
    printf("PASS: %d checks; start screen and role cards, Roles/Classic, %d layouts at six sizes, four DPI scales and four preview places (no overlap, no text overflow), splitter persisted, preview place, Ctrl+P search and commands, recent projects, golden layout images.\n",checks,layouts);
    return 0;
}
