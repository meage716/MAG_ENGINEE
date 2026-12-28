// Asama 27.5b "insan gibi kullanim": yeni arayuzde silme, yeniden adlandirma, cogaltma, yeni icerik ve dunya baglantisi.
// Hepsi kabugun kendi tiklamalariyla: Dunya'da baglantiya tikla + Delete, sag tik menusu (baglanti, oda, bos yer), sag
// surukleme kaydirma, tekerlek yakinlastirma; varlik listesinde sag tik menusu, F2, Ctrl+D, Delete ve + menusu; onay penceresi
// (Turkce ad -> kimlik, kullanimlariyla silme, betik kullanimi silmeyi engeller); ust cubuktaki Geri al; Ctrl+Z hepsini geri getirir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,lv.status,shd.error);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){EdJournalBreak();ShFrame(&target,in,1.0f);}
static void Click(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);}
static void ClickRect(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static void RClick(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;Frame(&in);in.rpressed=in.rdown=true;Frame(&in);in.rpressed=in.rdown=false;Frame(&in);}
typedef enum{K_DEL,K_F2,K_DUP,K_ENTER,K_ESC}KeyKind;
static void Key(f32 x,f32 y,KeyKind k){ShInput in=none;in.inside=true;in.mx=x;in.my=y;in.del=k==K_DEL;in.f2=k==K_F2;in.duplicate=in.ctrl=k==K_DUP;in.enter=k==K_ENTER;in.escape=k==K_ESC;Frame(&in);Frame(&none);}
static bool Read(const char* ref,char* text,size_t cap){int a=EdFindAsset(ref);wchar_t path[1024];return a>=0&&MagEditorAssetPath(ed.project.entries[a].file,path,1024)&&EdRead(path,text,cap);}
static bool ReadData(const char* file,char* text,size_t cap){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,cap);}
static ShRect WorldBox(const char* ref){EdWorldRefresh();int a=EdFindAsset(ref);for(int i=0;i<ed_world_count;++i)if(ed_world[i].asset==a)return LoWorldBox(&ed_world[i]);return (ShRect){-100,-100,0,0};}
static ShRect Row(const char* ref){return ShFieldRect(ShId("assets.row",EdFindAsset(ref)));}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300];static char text[65536];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-manage-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    target.width=1400;target.height=900;target.pitch=1400*4;target.memory=calloc(1400*900,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=EdFindAsset("@room.start");
    Frame(&none);lv.mode=LV_MODE_WORLD;Frame(&none);Frame(&none);

    // 1) Dunya: baglantiya tikla -> secilir; Delete -> iki odadaki kapi silinir; ust cubuktaki Geri al geri getirir.
    ShRect a=WorldBox("@room.start"),b=WorldBox("@room.second");CHECK(a.w>50&&b.w>50);
    f32 mx=(a.x+a.w*0.5f+b.x+b.w*0.5f)*0.5f,my=(a.y+a.h*0.5f+b.y+b.h*0.5f)*0.5f;
    Click(mx,my);CHECK(lo.wlink);
    Key(mx,my,K_DEL);CHECK(!lo.wlink);
    CHECK(Read("@room.start",text,sizeof(text))&&!strstr(text,"door "));CHECK(Read("@room.second",text,sizeof(text))&&!strstr(text,"door "));
    {ShRect u=ShFieldRect(ShId("top.undo",0));CHECK(u.w>0);ClickRect(u);}
    CHECK(Read("@room.start",text,sizeof(text))&&strstr(text,"door right 450 @room.second"));CHECK(Read("@room.second",text,sizeof(text))&&strstr(text,"@room.start"));
    // Sag tik baglantida: menu -> Baglantiyi kaldir; Ctrl+Z.
    Frame(&none);RClick(mx,my);CHECK(shf.popup!=0);ClickRect(ShFieldRect(ShId("sh.menu",0)));
    CHECK(Read("@room.start",text,sizeof(text))&&!strstr(text,"door "));
    EdJournalBreak();CHECK(EdUndoAll(false)!=ED_UNDO_NONE);CHECK(Read("@room.start",text,sizeof(text))&&strstr(text,"@room.second"));
    // Sag surukleme kaydirir, tekerlek yakinlastirir.
    {f32 px=lo.wpan_x;ShInput in=none;in.inside=true;in.mx=mx;in.my=my+120;Frame(&in);in.rpressed=in.rdown=true;Frame(&in);in.rpressed=false;in.mx-=150;Frame(&in);in.rdown=false;Frame(&in);
     CHECK(lo.wpan_x>px+0.5f&&!shf.popup);lo.wpan_x=lo.wpan_y=0;
     in=none;in.inside=true;in.mx=mx;in.my=my;in.wheel=1;Frame(&in);CHECK(lo.wzoom>1.05f);lo.wzoom=0;lo.wpan_x=lo.wpan_y=0;Frame(&none);}
    // Bos yere sag tik: Buraya yeni oda (hucre 3,0).
    {ShRect w=lo.world_rect;f32 cell=LoWorldCell();RClick(w.x+ShDp(16)+3*cell+20,w.y+ShDp(16)+20);CHECK(shf.popup!=0);ClickRect(ShFieldRect(ShId("sh.menu",0)));}
    CHECK(EdFindAsset("@room.oda1")>=0);EdWorldRefresh();{bool at=false;for(int i=0;i<ed_world_count;++i)at|=ed_world[i].asset==EdFindAsset("@room.oda1")&&ed_world[i].x==3&&ed_world[i].y==0;CHECK(at);}

    // 2) Varlik listesi: sag tik -> Yeniden adlandir; Turkce ad kimlige cevrilir, dosya ve kapi basvurulari tasinir.
    EdJournalBreak();CHECK(EdWorldConnect(EdFindAsset("@room.start"),EdFindAsset("@room.oda1")));Frame(&none);
    {ShRect r=Row("@room.oda1");CHECK(r.w>0);RClick(r.x+r.w*0.5f,r.y+r.h*0.5f);CHECK(shf.popup!=0);ClickRect(ShFieldRect(ShId("sh.menu",1)));}
    CHECK(shd.kind==SH_ASK_RENAME&&!strcmp(shd.text,"oda1"));
    strcpy_s(shd.text,sizeof(shd.text),"Mutfak Odası");Frame(&none);CHECK(shu.overflow==0);Key(-1,-1,K_ENTER);
    CHECK(shd.kind==SH_ASK_NONE&&EdFindAsset("@room.oda1")<0&&EdFindAsset("@room.mutfak_odasi")>=0);
    CHECK(!strcmp(ed.project.entries[EdFindAsset("@room.mutfak_odasi")].file,"rooms/mutfak_odasi.mag"));
    CHECK(Read("@room.start",text,sizeof(text))&&strstr(text,"@room.mutfak_odasi")&&!strstr(text,"@room.oda1"));
    // F2: betikteki sabit de degisir (ROOM_SECOND -> ROOM_BAHCE).
    {wchar_t path[1024];CHECK(MagEditorAssetPath("main.magc",path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"// gecis: ROOM_SECOND\n");EdJournalBreak();CHECK(EdWriteText(path,text));}
    Frame(&none);{ShRect r=Row("@room.second");ClickRect(r);Key(r.x+r.w*0.5f,r.y+r.h*0.5f,K_F2);}
    CHECK(shd.kind==SH_ASK_RENAME);strcpy_s(shd.text,sizeof(shd.text),"Bahçe");Key(-1,-1,K_ENTER);
    CHECK(EdFindAsset("@room.bahce")>=0&&ReadData("main.magc",text,sizeof(text))&&strstr(text,"ROOM_BAHCE")&&!strstr(text,"ROOM_SECOND"));
    CHECK(Read("@room.start",text,sizeof(text))&&strstr(text,"@room.bahce"));
    ed.links_stale=true;EdRefreshLinks();CHECK(ed_problem_errors==0);

    // 3) Delete (listede): kapi baglantisi kendiliginden silinir; Ctrl+Z oda dosyasini ve kapiyi geri getirir.
    Frame(&none);{ShRect r=Row("@room.mutfak_odasi");ClickRect(r);Key(r.x+r.w*0.5f,r.y+r.h*0.5f,K_DEL);}
    CHECK(shd.kind==SH_ASK_DELETE&&ed_use_blocking==0&&ed_use_removable>=1);Frame(&none);CHECK(shu.overflow==0);
    ClickRect(ShFieldRect(ShId("ask.ok",0)));
    CHECK(shd.kind==SH_ASK_NONE&&EdFindAsset("@room.mutfak_odasi")<0&&sh.selected_asset==-1);
    CHECK(Read("@room.start",text,sizeof(text))&&!strstr(text,"mutfak_odasi"));
    EdJournalBreak();CHECK(EdUndoAll(false)!=ED_UNDO_NONE);
    CHECK(EdFindAsset("@room.mutfak_odasi")>=0&&Read("@room.mutfak_odasi",text,sizeof(text))&&strstr(text,"MAG_LAYOUT"));
    CHECK(Read("@room.start",text,sizeof(text))&&strstr(text,"@room.mutfak_odasi"));
    // Betikte kullanilan oda silinemez: pencere nedenini gosterir, Sil soluk; Esc kapatir.
    Frame(&none);{ShRect r=Row("@room.start");RClick(r.x+r.w*0.5f,r.y+r.h*0.5f);int at=0;while(at<shf.count&&strncmp(shf.items[at],"Sil",3))++at;ClickRect(ShFieldRect(ShId("sh.menu",at)));}
    CHECK(shd.kind==SH_ASK_DELETE&&ed_use_blocking>=1);ClickRect(ShFieldRect(ShId("ask.ok",0)));CHECK(shd.kind==SH_ASK_DELETE&&EdFindAsset("@room.start")>=0);
    Key(-1,-1,K_ESC);CHECK(shd.kind==SH_ASK_NONE);

    // 4) Ctrl+D cogaltir; + menusu yeni icerik ekler; Dunya'da secili odayi Odayi sil dugmesi.
    Frame(&none);{ShRect r=Row("@room.bahce");ClickRect(r);Key(r.x+r.w*0.5f,r.y+r.h*0.5f,K_DUP);}
    CHECK(shd.kind==SH_ASK_DUPLICATE&&!strcmp(shd.text,"bahce_2"));Key(-1,-1,K_ENTER);CHECK(EdFindAsset("@room.bahce_2")>=0&&sh.selected_asset==EdFindAsset("@room.bahce_2"));
    {int before=ed.project.count;ClickRect(ShFieldRect(ShId("assets.add",0)));CHECK(shf.popup!=0);ClickRect(ShFieldRect(ShId("sh.menu",0)));CHECK(shd.kind==SH_ASK_NEW);
     Key(-1,-1,K_ENTER);CHECK(ed.project.count==before+1);}
    sh.selected_asset=EdFindAsset("@room.bahce_2");lv.mode=LV_MODE_WORLD;Frame(&none);Frame(&none);
    {ShRect d=ShFieldRect(ShId("lo.wdel",0));CHECK(d.w>0);ClickRect(d);CHECK(shd.kind==SH_ASK_DELETE);Frame(&none);ClickRect(ShFieldRect(ShId("ask.ok",0)));CHECK(EdFindAsset("@room.bahce_2")<0);}
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);

    // 5) Yerlesim: dunya kipi ve onay penceresi birkac boyda tasmaz.
    {int sizes[2][2]={{1100,650},{1920,1080}};for(int k=0;k<2;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        ShAskDelete(EdFindAsset("@room.bahce"));ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);CHECK(shu.overflow==0);shd.kind=SH_ASK_NONE;ShFrame(&t2,&none,1.0f);CHECK(shu.overflow==0);free(t2.memory);}}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; world: click a link + Delete removes both doors, top-bar Undo restores, right-click menus on link / empty cell (new room there), right-drag pans, wheel zooms; asset list: right-click rename (Turkish name -> id, file and door references move), F2 rename updates script constants, Delete removes the asset with its door links (Ctrl+Z brings both back), script use blocks deletion with the reason, Ctrl+D duplicate, + menu new content, world Delete-room button; layouts without overflow.\n",checks);
    return 0;
}
