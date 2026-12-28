// Asama 25.4b: Seviye Tasarimcisi nesneler ve dunya; kabul: bos projeden yalniz bu ekranla iki odali seviye.
// Ekranin kendi islemleriyle: gorsel + tileset + iki odaya tilemap ve boyama, nesne yerlestirme/tasima/boyutlama/olcek,
// sablondan yaratik ve sablon alanlari formu (tip ve secenek; fark ve kaldirma), isik, parcacik, kamera bolgesi, oda gorunumu,
// dunya (oda yerleri, yeni oda, kapi cifti), "buradan oyna" ve oynanis (kamera bolgesi, isik, parcacik, yaratik farki,
// kapidan diger odaya). Yerlesim birkac boy ve olcekte tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static void Click(f32 wx,f32 wy){ShInput in=none;in.inside=true;in.mx=lv.canvas_rect.x+(wx-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(wy-lv.pan_y)*lv.zoom;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=none;in.inside=true;in.mx=lv.canvas_rect.x+(x0-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(y0-lv.pan_y)*lv.zoom;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;
    for(int k=1;k<=4;++k){in.mx=lv.canvas_rect.x+(x0+(x1-x0)*(f32)k/4-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(y0+(y1-y0)*(f32)k/4-lv.pan_y)*lv.zoom;Frame(&in);}in.down=false;in.released=true;Frame(&in);}
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Read(const char* file,char* text,size_t cap){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,cap);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],png[1200];static char text[65536];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-levelworld-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    target.width=1400;target.height=900;target.pitch=1400*4;target.memory=calloc(1400*900,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");sh.selected_asset=start;

    // 1) Tilemap kipi: gorsel yok -> "Gorsel iceri al" istegi; gorsel (pencere yerine dogrudan), tileset, iki odaya tilemap, boya.
    Frame(&none);CHECK(lv.mode==LV_MODE_OBJECTS); // tilemap'i olmayan oda Nesneler kipinde acilir
    lv.mode=LV_MODE_TILES;Frame(&none);
    {bool asked=false;for(int y=0;y<900&&!asked;y+=6){ShInput in=none;in.inside=true;in.mx=sh.r_center.x+60;in.my=(f32)y;in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);asked=sh.request==SH_REQ_IMPORT_IMAGE;}
     CHECK(asked);sh.request=SH_REQ_NONE;}
    {static u32 px[128*32];for(int t=0;t<16;++t)for(int y=0;y<16;++y)for(int x=0;x<16;++x)px[(t/8*16+y)*128+(t%8)*16+x]=0xFF000000u|((u32)(t*15)<<16)|((u32)(240-t*15)<<8)|0x30u;
     swprintf_s(png,1200,L"%ls\\tiles.png",folder);CHECK(AseSavePng(png,px,128,32)&&EdImportImage(png,"tiles")>=0);}
    CHECK(EdNewTileset(EdFindAsset("@image.tiles"),"zindan",16,32)>=0);
    start=EdFindAsset("@room.start");second=EdFindAsset("@room.second");
    for(int k=0;k<2;++k){int room=k?second:start;CHECK(EdPaintCreate(room,"@tileset.zindan"));EdBrush floor={ED_BRUSH_TILE};floor.count=floor.w=floor.h=1;EdPaintStrokeBegin();EdPaintRect(0,0,49,28,&floor);CHECK(EdPaintStrokeEnd());}

    // 2) Nesneler kipi: yerlestir, tasi (izgaraya yakalama), boyutla, olcek.
    lv.mode=LV_MODE_OBJECTS;sh.selected_asset=start;Frame(&none);Frame(&none);CHECK(ed.loaded&&!strcmp(ed.file,ed.project.entries[start].file)&&lv.canvas_rect.w>100);
    lv.zoom=0.25f;lv.pan_x=lv.pan_y=0;lo.snap=16;
    int props=ed.doc.count;lo.place=LO_PLACE_PROP;Click(600,500);CHECK(ed.doc.count==props+1&&lo.sel_kind==LO_SEL_PROP&&!EdDirty());
    int p=ed.doc.count-1;int px0=ed.doc.props[p].x;Drag(600,500,700,532);CHECK(ed.doc.props[p].x==px0+96&&ed.doc.props[p].x%16==0&&!EdDirty());
    {int w0=ed.doc.props[p].w;f32 hx=(f32)(ed.doc.props[p].x+ed.doc.props[p].w),hy=(f32)(ed.doc.props[p].y+ed.doc.props[p].d);Drag(hx,hy,hx+64,hy+16);CHECK(ed.doc.props[p].w>=w0+48);}
    CHECK(EdLvSetPropScale(ed.doc.props[p].name,1.5f)&&EdLvSave()&&fabsf(EdLvPropScale(ed.doc.props[p].name)-1.5f)<0.01f);
    // Gorseli ayak izinden uzun nesne gorunen resminden tutulup tasinir.
    {MagLayout next=ed.doc;strcpy_s(next.props[p].sprite,sizeof(next.props[p].sprite),"@image.tiles");CHECK(EdCommit(&next)&&EdLvSetPropScale(ed.doc.props[p].name,4.0f)&&EdLvSave());
     const MagLayoutProp* q=&ed.doc.props[p];f32 cx=(f32)q->x+(f32)q->w*0.5f,top=(f32)(q->y+q->d)-32*4.0f;int x0=q->x;CHECK(top+10<(f32)q->y-40);
     lo.sel_kind=LO_SEL_NONE;Drag(cx,top+10,cx+64,top+10);CHECK(lo.sel_kind==LO_SEL_PROP&&lo.sel==p&&ed.doc.props[p].x==x0+64&&!EdDirty());}
    // Sablondan yaratik; alan formu (tip ve secenek): max_health sayi, boss secenek, renk; fark kaldirilir.
    lo.sel_kind=LO_SEL_NONE;
    CHECK(EdAddContent(MAG_CONTENT_TEMPLATE,"bekci","MAG_TEMPLATE 1\nkind enemy\nmax_health 30\ndamage 1\nspeed 120\ncolor E06C75\nguard 160\n")>=0);
    Frame(&none);lo.place=LO_PLACE_SPAWN;lo.place_arg=EdFindAsset("@template.bekci");Click(1100,400);
    {char v[64];CHECK(EdFieldNext("max_health","30",1,v,sizeof(v))&&!strcmp(v,"40")&&EdSpawnOverride(0,"max_health",v)&&EdLvSave());
     CHECK(EdFieldNext("boss","",1,v,sizeof(v))&&EdSpawnOverride(0,"boss",v)&&EdLvSave()&&EdFieldNext("boss",v,1,v,sizeof(v))&&!strcmp(v,"brute"));
     CHECK(EdSpawnOverride(0,"boss","")&&EdLvSave());EdStructureRefresh();CHECK(ed_spawns[0].over==1&&!strcmp(ed_spawns[0].key[0],"max_health"));
     CHECK(EdFieldNext("color","E06C75",1,v,sizeof(v))&&strlen(v)==6&&!EdFieldNext("nope","1",1,v,sizeof(v)));}
    // Isik, parcacik, kamera bolgesi ve oda gorunumu.
    lo.place=LO_PLACE_LIGHT;Click(400,300);lo.place=LO_PLACE_PARTICLES;lo.place_arg=1;Click(800,200);lo.place=LO_PLACE_CAMERA;Click(0,0);
    EdLvRecords();{int lights=0,parts=0,cams=0;for(int i=0;i<ed_lv_record_count;++i){lights+=ed_lv_records[i].kind==ED_REC_LIGHT;parts+=ed_lv_records[i].kind==ED_REC_PARTICLES;cams+=ed_lv_records[i].kind==ED_REC_CAMERA;}CHECK(lights==1&&parts==1&&cams==1);}
    {int cam=-1;for(int i=0;i<ed_lv_record_count;++i)if(ed_lv_records[i].kind==ED_REC_CAMERA)cam=i;EdLvRecord r=ed_lv_records[cam];r.x=0;r.y=0;r.w=1200;r.h=900;CHECK(EdLvSetRecord(cam,&r)&&EdLvSave());}
    CHECK(EdLvSetRoomValue("darkness",40,0)&&EdLvSave()&&EdLvRoomValue("darkness",0)==40);
    CHECK(Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text))&&strstr(text,"light isik1 220 FFD38A")&&strstr(text,"particles rain 800 208")&&
          strstr(text,"camera 0 0 1200 900")&&strstr(text,"darkness 40")&&strstr(text,"spawn bekci")&&strstr(text,"max_health=40"));
    // Silme: kayit (parcacik) Del ile.
    {int part=-1;for(int i=0;i<ed_lv_record_count;++i)if(ed_lv_records[i].kind==ED_REC_PARTICLES)part=i;CHECK(part>=0);lo.sel_kind=LO_SEL_RECORD;lo.sel=part;LoDelete();
     CHECK(Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text))&&!strstr(text,"particles rain"));lo.place=LO_PLACE_PARTICLES;lo.place_arg=1;Click(800,200);}

    // 3) Dunya: odalarin yeri, yeni oda, kapi cifti.
    lv.mode=LV_MODE_WORLD;Frame(&none);EdWorldRefresh();CHECK(ed_world_count==2);
    CHECK(EdWorldMove(EdFindAsset("@room.second"),3,0));EdWorldRefresh();{bool moved=false;for(int i=0;i<ed_world_count;++i)moved|=ed_world[i].asset==EdFindAsset("@room.second")&&ed_world[i].x==3&&ed_world[i].placed;CHECK(moved);}
    int third=EdWorldNewRoom("mahzen",0,1);CHECK(third>=0&&EdFindAsset("@room.mahzen")>=0);
    CHECK(EdWorldConnect(EdFindAsset("@room.start"),EdFindAsset("@room.mahzen")));CHECK(!EdWorldConnect(EdFindAsset("@room.start"),EdFindAsset("@room.mahzen")));
    CHECK(Read(ed.project.entries[EdFindAsset("@room.mahzen")].file,text,sizeof(text))&&strstr(text,"walls")&&strstr(text,"door top")&&strstr(text,"@room.start"));
    CHECK(Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text))&&strstr(text,"door bottom")&&strstr(text,"@room.mahzen"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);

    // 4) Buradan oyna: tuvalde tik onizlemeyi o noktada baslatir; oynanis.
    lv.mode=LV_MODE_OBJECTS;sh.selected_asset=EdFindAsset("@room.start");Frame(&none);Frame(&none);lv.zoom=0.25f;lv.pan_x=lv.pan_y=0;
    lo.play_here=true;Click(1000,500);
    CHECK(sh_pv.running&&!lo.play_here&&Here()==EdRoomHandle(EdFindAsset("@room.start"))&&fabsf(Get(PLAYER,X)-985)<40);
    CHECK(Steps(2));
    // Kamera bolgesi: oyuncu bolgede (x<1200), izleyen kamera bolgenin icinde kalir (sag kenar 1200).
    CHECK(Follow(CAMERA,PLAYER,0)&&Steps(2));CHECK(MagCameraX()+MagViewWorldW()<=1200.5f);
    {int lights=0;for(int i=0;i<MAG_LIGHTS;++i)lights+=mag_atmos.lights[i].active;CHECK(lights>=1);}
    {int emitters=0;for(int i=0;i<MAG_EMITTERS;++i)emitters+=mag_fx.emitters[i].active;CHECK(emitters==1&&fabsf(mag_atmos.darkness-0.4f)<0.01f);}
    CHECK(Get(Find("bekci"),MAX_HEALTH)==40);
    CHECK(TileAt("zemin",100,100)==0);
    // Canli onizlemede tasima: karedeki nesneye bas, surukle, birak -> oda dosyasi yazilir; klavye onizlemeye gecmez.
    {const MagLayoutProp* q=&ed.doc.props[p];int x0=q->x;sh_pv.free_camera=true;CHECK(CameraPan((f32)q->x-200,(f32)q->y-200,0));
     Frame(&none);Frame(&none);CHECK(sh_pv_screen.w>100&&sh_pv.running);f32 k=LoPreviewScale();
     ShInput in=none;in.inside=true;in.mx=sh_pv_screen.x+((f32)q->x+(f32)q->w*0.5f-MagCameraX())/k;in.my=sh_pv_screen.y+((f32)q->y+(f32)q->d*0.5f-MagCameraY())/k;
     CHECK(in.mx<sh_pv_screen.x+sh_pv_screen.w&&in.my<sh_pv_screen.y+sh_pv_screen.h);Frame(&in);
     // Oyun odaktayken (Buradan oyna) tik oyunun (kamci, nisan): nesne tutulmaz. Esc odagi birakinca tasinir.
     CHECK(sh_pv.focus);lo.sel_kind=LO_SEL_NONE;in.pressed=in.down=true;Frame(&in);CHECK(!lo.pv&&sh_pv.focus);
     in.pressed=in.down=false;in.released=true;Frame(&in);in.released=false;Frame(&in);sh_pv.focus=false;
     lo.sel_kind=LO_SEL_NONE;in.pressed=in.down=true;Frame(&in);CHECK(lo.pv&&lo.sel_kind==LO_SEL_PROP&&lo.sel==p&&!sh_pv.focus);in.pressed=false;
     for(int s=1;s<=4;++s){in.mx+=40/k;Frame(&in);}in.down=false;in.released=true;Frame(&in);
     CHECK(!lo.pv&&ed.doc.props[p].x>=x0+144&&ed.doc.props[p].x%16==0&&!EdDirty());
     char want[64];sprintf_s(want,sizeof(want),"prop %s %d ",ed.doc.props[p].name,ed.doc.props[p].x);
     CHECK(Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text))&&strstr(text,want));
     Frame(&none);Frame(&none);CHECK(sh_pv.running);sh_pv.free_camera=false;MagCameraFollow();}
    // Kapidan ikinci odaya (sag kapi, E).
    {int door=EdRoomHandle(EdFindAsset("@room.second"));CHECK(Place(PLAYER,1530,440));GameInput in={0};in.e.pressed=in.e.is_down=true;CHECK(Engine_Step(&in));for(int i=0;i<60&&Here()!=door;++i)CHECK(Steps(1));CHECK(Here()==door&&TileAt("zemin",100,100)==0);}
    ShPvStop();

    // 5) Yerlesim: kipler birkac boy ve olcekte tasmaz.
    const int sizes[3][2]={{1400,900},{1100,650},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.5f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int mode=0;mode<3;++mode)for(int place=0;place<3;++place){lv.mode=mode;sh.preview=place;lo.sel_kind=mode==1?LO_SEL_SPAWN:LO_SEL_NONE;lo.sel=0;ShFrame(&t2,&none,sc);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; level screen alone builds a level from an empty project: image, tileset, tilemaps; objects mode for a room without tilemap, place/move (also by the drawn sprite and by dragging in the live preview)/resize/scale objects with snapping, template spawn with typed field form, light, particles, camera zone, room look, world map move, new room and door pair, play from here; camera zone, lights, particles, spawn override and door travel play; layouts without overflow.\n",checks);
    return 0;
}
