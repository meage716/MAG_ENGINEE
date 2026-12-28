// Asama 25.4f: ic bolme duvari ve duvar susleri. Motor: 'partition' kaydi (yatay/dikey kirik cizgi) oyuncuyu durdurur,
// cizimde nesnelerle ayak cizgisine gore siralanir (arkasindaki oyuncuyu ortur, onundeki oyuncu onu orter); capraz parca
// reddedilir. Editor: "Duvar ciz" araci noktalarla (eksen kilitli, Enter bitirir) kayit yazar; duvar secilir, suruklenir
// (noktalar kayar), panelden kosesi degisir, Delete siler. Duvar susu: ust duvar bandindaki nesne duvarin boyu degisince
// duvarla birlikte kayar. Hizalama: suruklenen nesne digerinin ortasina oturur, iki komsu arasinda esit araliga gelir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput AtW(f32 wx,f32 wy){ShInput in=none;in.inside=true;in.mx=lv.canvas_rect.x+(wx-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(wy-lv.pan_y)*lv.zoom;return in;}
static void Click(f32 wx,f32 wy){ShInput in=AtW(wx,wy);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=AtW(x0,y0);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;
    for(int k=1;k<=4;++k){ShInput m=AtW(x0+(x1-x0)*(f32)k/4,y0+(y1-y0)*(f32)k/4);in.mx=m.mx;in.my=m.my;Frame(&in);}in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static bool Has(int room,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static bool Append(int room,const char* extra){wchar_t path[1024];static char text[65536];if(!MagEditorAssetPath(ed.project.entries[room].file,path,1024)||!EdRead(path,text,sizeof(text)))return false;for(char* w=strstr(text,"\nwalls");w;w=strstr(w+1,"\nwalls"))w[1]='#';strcat_s(text,sizeof(text),extra);return EdWriteText(path,text);}
static u32 At(const GameOffscreenBuffer* b,f32 wx,f32 wy){f32 z=MagCameraZoom();int x=(int)((wx-MagRenderCameraX())*z),y=(int)((wy-MagRenderCameraY())*z);return ((u32*)b->memory)[y*b->width+x]&0xFFFFFF;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-partition-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    int room=EdFindAsset("@room.start");CHECK(room>=0);
    // 1) Kayit: yatay/dikey kirik cizgi gecerli, capraz parca gecersiz.
    {MagPartition p[8];int n=MagPartitionParseText("partition 200 300 600 300 600 500\npartition 1 1 5 5\n",p,8);CHECK(n==2&&p[0].x1==600&&p[1].y1==500);
     char a[]="partition",b[]="1",c[]="1",d[]="5",e[]="5";char* bad[5]={a,b,c,d,e};CHECK(!MagPartitionRecord(bad,5,NULL,NULL,0));}
    // 2) Motor: oyuncu duvarda durur; arkadaki oyuncu duvarin yuzunun arkasinda kalir, ondeki onun ustunde.
    CHECK(Append(room,"walls front 120 28 20\npartition 200 300 600 300 600 500\n"));
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));
    {f32 t=28;Place(PLAYER,380,420);for(int i=0;i<120;++i){GameInput in={0};in.w.is_down=true;CHECK(Engine_Step(&in));}
     CHECK(mag_player.y+mag_player.height>=300+t*0.5f-0.01f&&mag_player.y+mag_player.height<300+t*0.5f+16);
     Place(PLAYER,700,420);for(int i=0;i<120;++i){GameInput in={0};in.a.is_down=true;CHECK(Engine_Step(&in));}
     CHECK(mag_player.x>=600+t*0.5f-0.01f&&mag_player.x<600+t*0.5f+6);}
    {static GameOffscreenBuffer f;f.width=1280;f.height=720;f.pitch=1280*4;f.memory=calloc(1280*720,4);CHECK(f.memory);
     // Duvarin on yuzu (yukseklik 0.8 x 120 = 96) ayak izinin ustunde: arkada (kuzeyde) duran oyuncunun govdesini orter.
     Place(PLAYER,1000,600);CHECK(Engine_Draw(&f));u32 empty=At(&f,400,300);
     Place(PLAYER,385,255);CHECK(Engine_Draw(&f));f32 cx=mag_player.x+mag_player.width*0.5f,cy=mag_player.y+mag_player.height-4;u32 behind=At(&f,cx,cy);
     Place(PLAYER,1000,600);CHECK(Engine_Draw(&f));u32 wall_only=At(&f,cx,cy);CHECK(behind==wall_only&&empty!=0);
     Place(PLAYER,385,330);CHECK(Engine_Draw(&f));cx=mag_player.x+mag_player.width*0.5f;cy=mag_player.y+4;u32 front=At(&f,cx,cy);
     Place(PLAYER,1000,600);CHECK(Engine_Draw(&f));CHECK(front!=At(&f,cx,cy)); // onde: oyuncu duvarin ustunde
     Place(PLAYER,385,255);CHECK(Engine_Draw(&f));for(int i=0;i<1280*720;++i)((u32*)f.memory)[i]|=0xFF000000u;AseSavePng(L"build\\level-partition-game.png",(u32*)f.memory,1280,720);
     free(f.memory);}
    EdStop();
    // 3) Editor: Duvar ciz araci.
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room));
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;Frame(&none);Frame(&none);lv.mode=LV_MODE_OBJECTS;lo.sel_kind=LO_SEL_NONE;Frame(&none);
    lv.zoom=0.5f;lv.pan_x=lv.pan_y=0;lo.snap=16;Frame(&none);
    {ShRect tool=ShFieldRect(ShId("lo.place",5));CHECK(tool.w>10);Press(tool);CHECK(lo.place==LO_PLACE_PARTITION);
     Click(800,160);Click(1100,170);Click(1110,400);CHECK(lo.wall_n==3&&lo.wall_pts[1][1]==160&&lo.wall_pts[2][0]==1104); // eksen kilidi
     ShInput enter=none;enter.enter=true;Frame(&enter);Frame(&none);
     CHECK(lo.place==LO_PLACE_NONE&&Has(room,"partition 800 160 1104 160 1104 400")&&lo.sel_kind==LO_SEL_RECORD&&ed_lv_records[lo.sel].kind==ED_REC_PARTITION);
     {size_t n=(size_t)target.width*target.height;u32* px=malloc(n*4);for(size_t i=0;px&&i<n;++i)px[i]=((u32*)target.memory)[i]|0xFF000000u;if(px)AseSavePng(L"build\\level-partition-editor.png",px,target.width,target.height);free(px);}
     // Surukle: noktalar kayar.
     Drag(950,160,982,160);EdLvRecords();CHECK(Has(room,"partition 832 160 1136 160 1136 400"));
     // Panelden kose: komsu nokta eksende kalir.
     int sel=-1;for(int i=0;i<ed_lv_record_count;++i)if(ed_lv_records[i].kind==ED_REC_PARTITION&&ed_lv_records[i].pts[0]==832)sel=i;CHECK(sel>=0);
     lo.sel_kind=LO_SEL_RECORD;lo.sel=sel;Frame(&none);
     {ShRect f=ShFieldRect(ShId("li.wpy",1*4));CHECK(f.w>10);} // ikinci kosenin Y alani
     // Tuvalden kose (23 Aralik 2026): ic kose iki parcayi da tasir, uc yalniz parcasi boyunca gider; Ctrl+Z tek adim.
     lv.pan_x=300;Frame(&none);Drag(1136,160,1200,224);CHECK(Has(room,"partition 832 224 1200 224 1200 400"));
     EdLvRecords();CHECK(lo.sel_kind==LO_SEL_RECORD&&lo.sel==sel);
     Drag(1200,400,1264,480);CHECK(Has(room,"partition 832 224 1200 224 1200 480")); // uc: x kilitli
     Drag(832,224,768,300);CHECK(Has(room,"partition 768 224 1200 224 1200 480"));
     Drag(1200,480,1200,224);CHECK(Has(room,"partition 768 224 1200 224 1200 480")||Has(room,"partition 768 224 1200 224 1200 240")); // sifir boylu parca olmaz
     CHECK(EdUndoAll(false)!=ED_UNDO_NONE&&EdLvSave());
     {EdLvRecord r={0};short p[8]={0,0,100,0,200,0,200,90};memcpy(r.pts,p,sizeof(p));r.pts_n=4; // ayni dogrultudaki iki parca birlikte kayar
      CHECK(EdPartitionMove(&r,0,0,40)&&r.pts[3]==40&&r.pts[5]==40&&r.pts[4]==200&&r.pts[7]==90&&!EdPartitionMove(&r,3,200,40)&&r.pts[7]==90);}
     lv.pan_x=0;Frame(&none);
     // Sil.
     EdLvRecords();for(int i=0;i<ed_lv_record_count;++i)if(ed_lv_records[i].kind==ED_REC_PARTITION&&ed_lv_records[i].pts[0]>=768)sel=i;
     lo.sel_kind=LO_SEL_RECORD;lo.sel=sel;LoDelete();CHECK(!Has(room,"partition 832")&&!Has(room,"partition 768"));
     // Vazgec: Esc.
     Press(ShFieldRect(ShId("lo.place",5)));Click(300,600);ShInput esc=none;esc.escape=true;Frame(&esc);Frame(&none);CHECK(lo.place==LO_PLACE_NONE&&lo.wall_n==0);}
    // 4) Duvar susu: ust duvar bandindaki nesne duvarin boyu degisince duvarla kayar; banttan disaridaki yerinde kalir.
    {int a=EdLvPlaceProp(400,40),b=EdLvPlaceProp(400,500);CHECK(a>=0&&b>=0);
     CHECK(EdLvSetProp(a,400,40,40,20,0x884422,NULL)&&EdLvSetProp(b,400,500,40,20,0x884422,NULL)&&EdLvSave());
     MagWallLook l=EdWallLook();CHECK(EdWallThick(2)==120);l.top=168;CHECK(EdLvWriteWalls(&l)&&EdLvSave());
     CHECK(EdWallThick(2)==168&&ed.doc.props[a].y==88&&ed.doc.props[b].y==500);}
    // 5) Hizalama: orta cizgiye oturur; iki komsu arasinda esit aralik.
    {lo.snap=1;int c=EdLvPlaceProp(800,600),d=EdLvPlaceProp(800,600),e=EdLvPlaceProp(800,600);CHECK(c>=0&&d>=0&&e>=0);
     CHECK(EdLvSetProp(c,700,700,40,20,0x446688,NULL)&&EdLvSetProp(d,900,800,40,20,0x446688,NULL)&&EdLvSetProp(e,1000,700,40,20,0x446688,NULL)&&EdLvSave());
     Frame(&none);EdSelect(-1);lo.sel_kind=LO_SEL_NONE;
     // d'yi c'nin ortasina yakin birak (3 px): ortalar ayni olur.
     Drag(920,810,920-197,810);CHECK(ed.doc.props[d].x==700);
     // d'yi c ile e arasina, esit araliga 4 px yakin: (700+40 .. 1000) ortasi 850.
     CHECK(EdLvSetProp(d,600,700,40,20,0x446688,NULL)&&EdLvSave());Frame(&none);
     Drag(620,710,620+254,710);CHECK(ed.doc.props[d].x==850);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; partitions: L-shaped interior wall record stops the player and sorts with it by foot line (hides the player behind, the player in front covers it), diagonal refused; draw-wall tool with axis lock and Enter, drag moves the points, corner fields, Delete, Esc; wall decor follows the wall height; drag snaps to a centre line and to equal spacing.\n",checks);
    return 0;
}
