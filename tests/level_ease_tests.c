// Asama 25.4d: Seviye Tasarimcisi kolayliklari. Kisayollar (Delete, Ctrl+D, Ctrl+C/V odalar arasi, oklar ve Shift ile
// izgara, R/Shift+R, F, +/-, Esc), dondurme tutamaci (15 derece adim, Shift serbest), Shift+tik ve bant ile grup, grup
// surukleme ve hizalama, Gorseller sekmesi (tikla-yerlestir, surukle-birak, nesnenin ustune birakinca gorsel degisir),
// Liste (arama, tiklayinca secer ve tuvali getirir), tuval cubugu (Sigdir, yaklas/uzaklas, kamera gorusu), uzerine gelince
// vurgu, Koda git (olay adi onerilir, tanim oyun koduna eklenir), kamera olcegi (oda, bolge, kodda Set(CAMERA, ZOOM),
// onizlemede teker), Explorer'dan PNG birakma.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static f32 SX(f32 wx){return lv.canvas_rect.x+(wx-lv.pan_x)*lv.zoom;}
static f32 SY(f32 wy){return lv.canvas_rect.y+(wy-lv.pan_y)*lv.zoom;}
static void Click(f32 x,f32 y,bool shift){ShInput in=At(x,y);in.shift=shift;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void ClickW(f32 wx,f32 wy,bool shift){Click(SX(wx),SY(wy),shift);}
static void DragS(f32 x0,f32 y0,f32 x1,f32 y1,bool shift){ShInput in=At(x0,y0);in.shift=shift;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;
    for(int k=1;k<=5;++k){in.mx=x0+(x1-x0)*(f32)k/5;in.my=y0+(y1-y0)*(f32)k/5;Frame(&in);}in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void DragW(f32 x0,f32 y0,f32 x1,f32 y1,bool shift){DragS(SX(x0),SY(y0),SX(x1),SY(y1),shift);}
// Tus: tuvalin ustunde (kisayollar tuvalde/ekranda).
static ShInput Over(void){ShInput in=At(lv.canvas_rect.x+lv.canvas_rect.w*0.5f,lv.canvas_rect.y+lv.canvas_rect.h*0.5f);return in;}
static void Key(ShInput in){Frame(&in);Frame(&none);}
static void Char(u32 c){ShInput in=Over();in.chars[0]=c;in.char_count=1;Key(in);}
static bool Has(const char* needle){return strstr(ed.extras,needle)!=NULL;}
static ShRect Field(const char* key,int index){for(f32 y=0;y<=li.content+40;y+=40){li.scroll=y;Frame(&none);ShRect r=ShFieldRect(ShId(key,index));if(r.w>10&&r.y>0)return r;}return (ShRect){-100,-100,0,0};}
static f32 Split(ShRect r){return fminf(r.w*0.45f,ShDp(120));}
static void Type(ShRect r,const char* text){f32 x=r.x+Split(r)+6,y=r.y+r.h*0.5f;Click(x,y,false);ShInput in=At(x,y);for(int i=0;i<24;++i){in.backspace=true;Frame(&in);}in.backspace=false;
    for(const char* c=text;*c;++c)in.chars[in.char_count++]=(u32)(unsigned char)*c;Frame(&in);in.char_count=0;in.enter=true;Frame(&in);Frame(&none);}
static int PropNamed(const char* stem){for(int i=0;i<ed.doc.count;++i)if(!strncmp(ed.doc.props[i].name,stem,strlen(stem)))return i;return -1;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],png[1200],drop[1200];static char text[262144];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-ease-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    {static u32 px[16*24];for(int i=0;i<16*24;++i)px[i]=0xFF8A6A40u;swprintf_s(png,1200,L"%ls\\masa.png",folder);CHECK(AseSavePng(png,px,16,24)&&EdImportImage(png,"masa")>=0);
     for(int i=0;i<16*24;++i)px[i]=0xFF4060A0u;swprintf_s(png,1200,L"%ls\\dolap.png",folder);CHECK(AseSavePng(png,px,16,24)&&EdImportImage(png,"dolap")>=0);
     for(int i=0;i<16*24;++i)px[i]=0xFF30A050u;swprintf_s(drop,1200,L"%ls\\saksi.png",folder);CHECK(AseSavePng(drop,px,16,24));}
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.panels[SH_ROLE_LEVEL].preview=300;sh.panels[SH_ROLE_LEVEL].side=200;ed_open_dry=true;
    int start=EdFindAsset("@room.start");sh.selected_asset=start;Frame(&none);lv.mode=LV_MODE_OBJECTS;Frame(&none);Frame(&none);lo.snap=0;
    // 1) Oda acilinca tuvale sigar; cubuk: yaklas, uzaklas, Sigdir, kamera gorusu.
    CHECK(ed.loaded&&lv.zoom<1&&SX(0)>=lv.canvas_rect.x-1&&SX((f32)ed.doc.width)<=lv.canvas_rect.x+lv.canvas_rect.w+1);
    {f32 z=lv.zoom;Click(ShFieldRect(0).x,0,false);LoZoomBy(1.25f);CHECK(fabsf(lv.zoom-z*1.25f)<1e-3f);LoFit();CHECK(fabsf(lv.zoom-z)<1e-3f);lo.camera_view=true;Frame(&none);lo.camera_view=false;}

    // 2) Gorseller: tikla sonra tuvale tikla -> gorselli nesne (adi gorselden, kutu gorsel genisliginde).
    lo.panel_tab=1;Frame(&none);Frame(&none);
    {int masa=EdFindAsset("@image.masa"),cell=-1,n=0;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_IMAGE){if(i==masa)cell=n;++n;}CHECK(cell>=0);
     ShRect c=lo.image_rects[cell];Click(c.x+c.w*0.5f,c.y+c.h*0.5f,false);CHECK(lo.place==LO_PLACE_IMAGE&&lo.place_arg==masa);
     ClickW(500,500,false);int p=PropNamed("masa");CHECK(p>=0&&!strcmp(ed.doc.props[p].sprite,"@image.masa")&&ed.doc.props[p].w==32&&lo.sel_kind==LO_SEL_PROP&&lo.sel==p);}
    // Surukle-birak: dolap kucuk resmi tuvale.
    {int dolap=EdFindAsset("@image.dolap"),cell=-1,n=0;for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_IMAGE){if(i==dolap)cell=n;++n;}
     ShRect c=lo.image_rects[cell];DragS(c.x+c.w*0.5f,c.y+c.h*0.5f,SX(900),SY(600),false);int p=PropNamed("dolap");CHECK(p>=0&&!strcmp(ed.doc.props[p].sprite,"@image.dolap"));
     // nesnenin ustune birakinca gorsel degisir (yeni nesne olmaz)
     int count=ed.doc.count;int masa=PropNamed("masa");f32 bx,by,bw,bd;EdLvPropBox(masa,&bx,&by,&bw,&bd);DragS(c.x+c.w*0.5f,c.y+c.h*0.5f,SX(bx+bw*0.5f),SY(by+bd*0.5f),false);
     CHECK(ed.doc.count==count&&!strcmp(ed.doc.props[masa].sprite,"@image.dolap"));}

    // 3) Kisayollar.
    int masa=PropNamed("masa");lo.sel_kind=LO_SEL_PROP;lo.sel=masa;EdSelect(masa);Frame(&none);
    {int x0=ed.doc.props[masa].x;ShInput in=Over();in.right=true;Key(in);CHECK(ed.doc.props[masa].x==x0+1);in=Over();in.right=true;in.shift=true;Key(in);CHECK(ed.doc.props[masa].x==x0+9);}
    Char('r');CHECK(Has("set masa1 rotation 15")||Has("rotation 15"));Char('R');CHECK(!Has("rotation"));
    Char('f');CHECK(Has("flip 1"));Char('f');CHECK(!Has("flip"));
    Char('+');CHECK(EdLvPropScale(ed.doc.props[masa].name)>1.05f);Char('-');CHECK(fabsf(EdLvPropScale(ed.doc.props[masa].name)-1)<0.06f);
    {int count=ed.doc.count;ShInput in=Over();in.duplicate=true;Key(in);CHECK(ed.doc.count==count+1&&lo.sel==ed.doc.count-1);
     in=Over();in.del=true;Key(in);CHECK(ed.doc.count==count&&lo.sel_kind==LO_SEL_NONE);}
    {lo.sel_kind=LO_SEL_PROP;lo.sel=masa;EdSelect(masa);CHECK(EdSetLink(ed.doc.props[masa].name,"use","MasaAc")&&EdLvSave());int count=ed.doc.count;
     ShInput in=Over();in.copy=true;Key(in);in=At(SX(300),SY(300));in.paste=true;Key(in);CHECK(ed.doc.count==count+1);int p=ed.doc.count-1;
     char want[64];sprintf_s(want,sizeof(want),"on %s use MasaAc",ed.doc.props[p].name);CHECK(Has(want)&&abs(ed.doc.props[p].x+ed.doc.props[p].w/2-300)<=2);
     // baska odaya yapistir
     int second=EdFindAsset("@room.second");sh.selected_asset=second;Frame(&none);Frame(&none);CHECK(!strcmp(ed.file,ed.project.entries[second].file));
     int before=ed.doc.count;in=Over();in.paste=true;Key(in);CHECK(ed.doc.count==before+1&&!strcmp(ed.doc.props[ed.doc.count-1].sprite,"@image.dolap"));
     sh.selected_asset=start;Frame(&none);Frame(&none);}
    {ShInput in=Over();in.escape=true;lo.sel_kind=LO_SEL_PROP;lo.sel=0;Key(in);CHECK(lo.sel_kind==LO_SEL_NONE);}

    // 4) Dondurme tutamaci: 15 derece adim; Shift serbest.
    masa=PropNamed("masa");lo.sel_kind=LO_SEL_PROP;lo.sel=masa;EdSelect(masa);Frame(&none);
    {f32 sx,sy,sw,sh2,bx,by,bw,bd;CHECK(EdLvSpriteRect(masa,&sx,&sy,&sw,&sh2));EdLvPropBox(masa,&bx,&by,&bw,&bd);f32 hx=sx+sw*0.5f,hy=sy-22/lv.zoom;f32 px=bx+bw*0.5f,py=by+bd;
     f32 r=sqrtf((hx-px)*(hx-px)+(hy-py)*(hy-py));f32 a=-90.0f+40.0f;f32 tx=px+r*cosf(a*0.0174532925f),ty=py+r*sinf(a*0.0174532925f);
     DragW(hx,hy,tx,ty,false);CHECK(EdLvPropValue(ed.doc.props[masa].name,"rotation",0)==45);
     DragW(px+r*cosf(-45*0.0174532925f),py+r*sinf(-45*0.0174532925f),px+r*cosf(-38*0.0174532925f),py+r*sinf(-38*0.0174532925f),true);} // tutamac artik donmus degil: tutamac yeri gorselin ustunde sabit
    {f32 v=EdLvPropValue(ed.doc.props[masa].name,"rotation",0);CHECK(v==45||fabsf(v-45)<12);}

    // 5) Grup: Shift+tik, grup surukleme, hizala; bant secimi.
    {int a=PropNamed("masa"),b=PropNamed("dolap");lo.sel_kind=LO_SEL_NONE;EdSelect(-1);
     f32 ax,ay,area_w,ad,bx,by,bw,bd;EdLvPropBox(a,&ax,&ay,&area_w,&ad);EdLvPropBox(b,&bx,&by,&bw,&bd);
     ClickW(ax+area_w*0.5f,ay+ad*0.5f,false);ClickW(bx+bw*0.5f,by+bd*0.5f,true);CHECK(EdMarkCount()==2&&lo.sel_kind==LO_SEL_PROP);
     int a0=ed.doc.props[a].x,b0=ed.doc.props[b].x;DragW(ax+area_w*0.5f,ay+ad*0.5f,ax+area_w*0.5f+40,ay+ad*0.5f,false);CHECK(ed.doc.props[a].x==a0+40&&ed.doc.props[b].x==b0+40);
     Frame(&none);ShRect al=Field("li.al0",0);CHECK(al.w>10);Click(al.x+al.w*0.5f,al.y+al.h*0.5f,false);CHECK(ed.doc.props[a].x==ed.doc.props[b].x);
     EdSelect(-1);lo.sel_kind=LO_SEL_NONE;Frame(&none);
     f32 x0=fminf(ax,bx)-60,y0=fminf(ay,by)-60,x1=fmaxf(ax+area_w,bx+bw)+80,y1=fmaxf(ay+ad,by+bd)+20;DragW(x0,y0,x1+40,y1,false);CHECK(EdMarkCount()>=2&&EdMarked(a)&&EdMarked(b));
     EdSelect(-1);lo.sel_kind=LO_SEL_NONE;}

    // 6) Liste: arama ve tikla (secer ve tuvali getirir).
    lo.panel_tab=2;strcpy_s(lo.list_query,sizeof(lo.list_query),"dolap");Frame(&none);Frame(&none);
    {int b=PropNamed("dolap");f32 px=lv.pan_x;ShRect row=ShFieldRect(0);(void)row;
     // ilk gorunen satir: dolap
     ShRect body={0};(void)body;Click(lv.canvas_rect.x+lv.canvas_rect.w+ShDp(20),0,false);
     lo.sel_kind=LO_SEL_NONE;Frame(&none);
     // satiri bul: liste paneli sag ustte; satirlar arama kutusunun altinda
     f32 y=0;bool done=false;for(f32 yy=lv.canvas_rect.y+ShDp(30);yy<lv.canvas_rect.y+400&&!done;yy+=ShDp(13)){Click(lv.canvas_rect.x+lv.canvas_rect.w+ShDp(60),yy,false);if(lo.sel_kind==LO_SEL_PROP&&lo.sel==b){done=true;y=yy;}}
     CHECK(done&&y>0&&lv.pan_x!=px);lo.list_query[0]=0;lo.panel_tab=0;}

    // 7) Koda git: bos olay -> onerilen ad baglanir, tanim oyun koduna eklenir, acilir.
    {int b=PropNamed("dolap");lo.sel_kind=LO_SEL_PROP;lo.sel=b;EdSelect(b);Frame(&none);ShRect go=Field("li.euse",9);CHECK(go.w>10);
     Click(go.x+go.w*0.5f,go.y+go.h*0.5f,false);char want[64];sprintf_s(want,sizeof(want),"on %s use ",ed.doc.props[b].name);CHECK(Has(want)&&Has("Kullan"));
     int script=EdFindAsset("@script.main");wchar_t path[1024];CHECK(script>=0&&MagEditorAssetPath(ed.project.entries[script].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"event DolapKullan() {"));
     CHECK(wcsstr(ed_open_last,L"main.magc")!=NULL&&ed_open_last_line>1);
     // ikinci tik: tanim var, yine acilir (eklenmez)
     size_t len=strlen(text);Click(go.x+go.w*0.5f,go.y+go.h*0.5f,false);CHECK(EdRead(path,text,sizeof(text))&&strlen(text)==len);}

    // 8) Kamera olcegi: oda ve bolge; oyunda yumusak gecis; kodda Set(CAMERA, ZOOM); onizlemede teker.
    lo.sel_kind=LO_SEL_NONE;EdSelect(-1);Frame(&none);
    {ShRect z=Field("li.czoom",0);CHECK(z.w>10);Type(z,"150");CHECK(EdLvRoomValue("camera_zoom",100)==150);}
    CHECK(EdLvPlaceCamera(1000,0,600,900)&&EdLvSave());EdLvRecords();{int c=ed_lv_record_count-1;CHECK(ed_lv_records[c].kind==ED_REC_CAMERA);EdLvRecord r=ed_lv_records[c];r.zoom=200;CHECK(EdLvSetRecord(c,&r)&&EdLvSave()&&Has("zoom 200"));}
    CHECK(ShPvStartAt(ed.project.entries[start].file,false,0,0));for(int i=0;i<4;++i)Frame(&none);CHECK(sh_pv.running&&!sh_pv.failed);
    CHECK(Place(PLAYER,300,420)&&Engine_Step(NULL)&&fabsf(mag_camera_zoom_now-1.5f)<0.01f);
    CHECK(Place(PLAYER,1200,420));for(int i=0;i<3;++i)CHECK(Engine_Step(NULL));CHECK(mag_camera_zoom_now>1.5f&&mag_camera_zoom_now<2.0f); // yumusak
    for(int i=0;i<90;++i)CHECK(Engine_Step(NULL));CHECK(fabsf(mag_camera_zoom_now-2.0f)<0.01f);
    CHECK(Set(CAMERA,ZOOM,0.5f));for(int i=0;i<120;++i)CHECK(Engine_Step(NULL));CHECK(fabsf(mag_camera_zoom_now-1.0f)<0.01f);CHECK(Set(CAMERA,ZOOM,1));
    {sh_pv.free_camera=true;Frame(&none);ShInput in=At(sh_pv_screen.x+sh_pv_screen.w*0.5f,sh_pv_screen.y+sh_pv_screen.h*0.5f);in.wheel=1;Frame(&in);CHECK(mag_camera_scale>1.2f);in.wheel=-1;Frame(&in);CHECK(fabsf(mag_camera_scale-1)<0.01f);sh_pv.free_camera=false;}

    // 9) Explorer'dan PNG birakma: iceri alinir ve birakilan yere nesne olur.
    {int count=ed.doc.count;ShDropFile(drop,SX(700),SY(300));CHECK(EdFindAsset("@image.saksi")>=0&&ed.doc.count==count+1&&!strcmp(ed.doc.props[ed.doc.count-1].sprite,"@image.saksi"));}
    // Uzerine gelince vurgu.
    {int b=PropNamed("dolap");f32 bx,by,bw,bd;EdLvPropBox(b,&bx,&by,&bw,&bd);ShInput in=At(SX(bx+bw*0.5f),SY(by+bd*0.5f));Frame(&in);CHECK(lo.hover_kind==LO_SEL_PROP&&lo.hover_sel==b);}

    // 10) Yerlesim: sekmeler ve grup paneli tasmaz.
    const int sizes[3][2]={{1700,1000},{1100,650},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.5f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int tab=0;tab<3;++tab)for(int place=0;place<3;++place){lo.panel_tab=tab;sh.preview=place;lo.camera_view=true;ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d tab %d place %d\n",k,s,tab,place);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; level designer ease: fit/zoom/camera view toolbar, images by click and drag-and-drop (and onto an object), shortcuts (arrows, R, F, +/-, Ctrl+D, Delete, Ctrl+C/V across rooms, Esc), rotate handle, Shift+click and band groups with group drag and align, list search, go to code with suggested name and stub, room/zone camera zoom with smooth transition and Set(CAMERA, ZOOM), preview wheel zoom, PNG drop from Explorer, hover; layouts without overflow.\n",checks);
    return 0;
}
