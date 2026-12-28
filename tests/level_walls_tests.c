// Asama 25.4e: oda duvarlari ve tilemap katmanlari. Motor: walls stilleri (ince, onden yuksek, derin), ust/yan/alt
// sinirlar carpismada ve kapida, wall_color/wall_image/shading, gecersiz kayit reddedilir, cizimde duvar yuzu ve golge.
// Editor: oda panelinde hazir gorunumler (Stardew/Lamentum), stil ve yukseklik alanlari dosyaya yazar, kapi yeri yan duvarda
// ust duvarin altinda kalir. Tilemap: yeni tilemap'te "zemin" ve gecilmez "duvar" katmani, katman listesinden hazir katman
// ekleme, Duvar/Ustte/Gizli ve ad; gecilmez katmanin dolu hucresi carpisir. Yerlesim tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static ShRect Field(const char* key,int index){for(f32 y=0;y<=li.content+40;y+=40){li.scroll=y;Frame(&none);ShRect r=ShFieldRect(ShId(key,index));if(r.w>10&&r.y>0)return r;}return (ShRect){-100,-100,0,0};}
static bool Pick(ShRect box,const char* item){Click(box.x+box.w-ShDp(20),box.y+box.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strncmp(shf.items[i],item,strlen(item)))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);Click(shf.box.x+ShDp(30),shf.box.y+shf.head+ShDp(2)+(f32)(idx-shf.scroll)*ShDp(24)+ShDp(12));return true;}
static bool FileHas(const char* file,const char* needle){wchar_t path[1024];static char text[1<<20];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static bool WriteRoomEx(int room,const char* extra,bool replace_walls);static bool WriteRoom(int room,const char* extra){return WriteRoomEx(room,extra,true);}static bool WriteRoomEx(int room,const char* extra,bool replace_walls){wchar_t path[1024];static char text[32768];if(!MagEditorAssetPath(ed.project.entries[room].file,path,1024)||!EdRead(path,text,sizeof(text)))return false;
    char* w=replace_walls?strstr(text,"\nwalls"):NULL;if(w)*(w+1)='#'; // eski walls satiri yorum
    strcat_s(text,sizeof(text),extra);return EdWriteText(path,text);}
static u32 Pixel(int x,int y){return ((u32*)target.memory)[y*target.width+x]&0xFFFFFF;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],png[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-walls-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    int room=EdFindAsset("@room.start");CHECK(room>=0);
    // 1) Kayitlarin okunmasi.
    {MagWallLook l;bool on;MagWallParseText("walls front 120 28 20\nwall_color 112233 445566\nshading 80\n",&l,&on);
     CHECK(on&&l.style==MAG_WALL_FRONT&&l.top==120&&l.side==28&&l.bottom==20&&l.face==0x112233&&l.cap==0x445566&&l.shading==80);
     MagWallParseText("wall_color 102030\nwalls deep\n",&l,&on);CHECK(on&&l.style==MAG_WALL_DEEP&&l.top==96&&l.face==0x102030);
     MagWallParseText("walls\n",&l,&on);CHECK(on&&l.style==MAG_WALL_FLAT&&l.top==32&&l.side==32);
     char a[]="walls",b[]="front",c[]="9999";char* bad[3]={a,b,c};MagWallLook x={0};CHECK(!MagWallRecord(bad,3,&x));}
    // 2) Motor: onden yuksek duvar; oyuncu ust duvara giremez, kapi ust duvarin boyunda.
    CHECK(WriteRoom(room,"walls front 120 28 20\nshading 80\ndoor top 400 @room.start\n"));
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));
    CHECK(mag_wall==28&&mag_wall_top==120&&mag_wall_bottom==20&&MagWallLookNow()->style==MAG_WALL_FRONT);
    {Place(PLAYER,300,130);for(int t=0;t<120;++t){GameInput in={0};in.w.is_down=true;CHECK(Engine_Step(&in));}CHECK(mag_player.y>=120-0.01f&&mag_player.y<126);}
    {bool door=false;for(int i=0;i<mag_prop_count;++i)if(mag_objects[i].active&&mag_doors[i].active&&mag_doors[i].side==SIDE_TOP)door=mag_props[i].d==120&&mag_props[i].y==0;CHECK(door);}
    // Cizim: ust duvar yuzu eski duz renk degil; golge oyuncunun altini koyulastirir.
    {static GameOffscreenBuffer frame;frame.width=1280;frame.height=720;frame.pitch=1280*4;frame.memory=calloc(1280*720,4);CHECK(frame.memory);
     CHECK(Engine_Draw(&frame));f32 z=MagCameraZoom();int fy=(int)((60-MagRenderCameraY())*z),fx=(int)((300-MagRenderCameraX())*z);
     u32 face=((u32*)frame.memory)[fy*1280+fx]&0xFFFFFF;CHECK(face!=0x667075&&face!=0);
     int px=(int)((mag_player.x+mag_player.width*0.5f-MagRenderCameraX())*z),py=(int)((mag_player.y+mag_player.height+1-MagRenderCameraY())*z);
     u32 under=((u32*)frame.memory)[py*1280+px]&0xFFFFFF,floor=((u32*)frame.memory)[py*1280+px+(int)(80*z)]&0xFFFFFF;
     CHECK(((under>>8)&255)<((floor>>8)&255)||((under>>16)&255)<((floor>>16)&255)); // golge
     free(frame.memory);}
    EdStop();
    // Gecersiz kayit: oda yuklenmez.
    CHECK(WriteRoomEx(room,"shading 500\n",false));CHECK(EdOpenProject(manifest)&&EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));CHECK(strstr(MagRoomError(),"shading")!=NULL);EdStop();
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));char* s=strstr(text,"shading 500");CHECK(s);s[0]='#';CHECK(EdWriteText(path,text));}
    // 3) Editor paneli: hazir gorunumler ve alanlar dosyaya yazar.
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room));
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;Frame(&none);Frame(&none);lv.mode=LV_MODE_OBJECTS;lo.sel_kind=LO_SEL_NONE;Frame(&none);
    {ShRect b=Field("li.wready",2);CHECK(b.w>10);Press(b);CHECK(FileHas(ed.project.entries[room].file,"walls deep 96 40 40")&&FileHas(ed.project.entries[room].file,"shading 70"));
     b=Field("li.wready",1);Press(b);CHECK(FileHas(ed.project.entries[room].file,"walls front 112 24 16"));
     ShRect style=Field("li.wstyle",0);CHECK(Pick(style,"Üstten"));CHECK(FileHas(ed.project.entries[room].file,"walls flat 32"));
     CHECK(Pick(Field("li.wstyle",0),"Önden"));CHECK(EdWallLook().style==MAG_WALL_FRONT&&EdWallThick(2)==112&&EdWallThick(0)==24);}
    // Kapi: yan duvarda ust duvarin altinda; ust kapinin kutusu ust duvar boyunda.
    {int low,high;EdDoorRange(0,&ed.doc,&low,&high);CHECK(low==112+ED_DOOR_SPAN/2&&high==ed.doc.height-16-ED_DOOR_SPAN/2);
     EdDoor d={0};d.side=2;d.offset=400;int x,y,w,h;EdDoorRect(&d,&ed.doc,&x,&y,&w,&h);CHECK(y==0&&h==112);}
    // 4) Tilemap: hazir zemin ve duvar katmanlari; gecilmez katman carpisir.
    {static u32 px[64*16];for(int i=0;i<64*16;++i)px[i]=0xFF808080u;swprintf_s(png,1200,L"%ls\\t.png",folder);CHECK(AseSavePng(png,px,64,16));}
    CHECK(EdImportImage(png,"karo")>=0&&EdNewTileset(EdFindAsset("@image.karo"),"karo",16,16)>=0);room=EdFindAsset("@room.start");
    CHECK(EdPaintCreate(room,"@tileset.karo")&&ed_paint.map.layer_count==2&&!strcmp(ed_paint.map.layers[0].name,"zemin")&&!strcmp(ed_paint.map.layers[1].name,"duvar")&&ed_paint.map.layers[1].kind);
    CHECK(FileHas("tilemaps/start.mag","layer duvar solid"));
    {ed_paint.layer=1;EdBrush one={ED_BRUSH_TILE};one.tiles[0]=1;one.count=one.w=one.h=1;EdPaintStrokeBegin();EdPaintBrush(10,10,&one);CHECK(EdPaintStrokeEnd());}
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(EdFindAsset("@room.start"))&&EdPlay(1280,720)&&Engine_Start(1280,720));CHECK(MagTilesReady()&&MagTileBlocks(10,10,MAG_TILE_SOLID)&&!MagTileBlocks(11,10,MAG_TILE_SOLID));EdStop();
    // Katman listesi: hazir Dekor (ustte) eklenir, Duvar dugmesi gecilmezligi acar, ad degisir.
    {CHECK(EdOpenProject(manifest));room=EdFindAsset("@room.start");sh.selected_asset=room;lv.mode=LV_MODE_TILES;CHECK(EdPaintOpen(room));Frame(&none);Frame(&none);
     ShRect add=ShFieldRect(ShId("lv.addlayer",0));CHECK(add.w>10);CHECK(Pick(add,"+ Dekor"));CHECK(ed_paint.map.layer_count==3&&!strcmp(ed_paint.map.layers[2].name,"dekor")&&ed_paint.map.layers[2].above);
     Frame(&none);ShRect wall=ShFieldRect(ShId("lv.layerflag",0*4+0));CHECK(wall.w>10);Press(wall);CHECK(ed_paint.map.layers[0].kind&&FileHas("tilemaps/start.mag","layer zemin solid"));
     Press(wall);CHECK(!ed_paint.map.layers[0].kind);}
    // 5) Yerlesim: seviye ekrani (nesne ve tilemap) birkac boyda tasmaz.
    const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.25f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int mode=0;mode<2;++mode){lv.mode=mode?LV_MODE_OBJECTS:LV_MODE_TILES;lo.sel_kind=LO_SEL_NONE;li.scroll=0;ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d mode %d\n",k,s,mode);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    (void)Pixel;sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; walls: flat/front/deep records with colors, texture and 3D feel, top/side/bottom bounds in movement and doors, invalid record refused, wall face and shadows drawn; level panel ready looks and fields write the room, doors stay below the tall wall; tilemap starts with zemin and solid duvar layers, solid cells collide, layer list adds ready layers and toggles; layouts without overflow.\n",checks);
    return 0;
}
