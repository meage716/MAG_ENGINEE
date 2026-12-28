// Asama 25.4f: seviye tasariminda tilemap kurulumu, palet, katmanlar ve zemin "anlasilir ve az islemle". Kurulum ilk
// gorseli degil secilen gorseli kullanir; hucre boyu gorselden tahmin edilir (24 px), Uygula tileset ve tilemap'i birlikte
// kurar. Palet yakinlasir ve sigar, son kullanilan karolar geri cagrilir. Karo secilince "uzerinde yurunur", malzeme ve
// malzemenin adim sesi ayni panelde degisir (tileset 'solid'/'floor', project.mag 'footstep'), Dinle sesi calmayi ister
// (bellekte gecerli WAV). Katmanlarda goz yalniz duzenlemede gizler (dosya degismez), kilit boyamayi engeller, "Oyunda
// gizli" dosyaya yazilir, uzun liste kayar. Kural araci once amaci sorar: zemin kurali gecilmez degildir; kuralin
// gecilmezligi listeden degisir. Yerlesim tasmaz. Goruntu build/level-setup-*.png.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=At(x0,y0);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;in.mx=x1;in.my=y1;Frame(&in);in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Wheel(f32 x,f32 y,int w){ShInput in=At(x,y);in.wheel=(f32)w;Frame(&in);Frame(&none);}
static bool Pick(ShRect box,const char* item){Click(box.x+box.w-ShDp(20),box.y+box.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strncmp(shf.items[i],item,strlen(item)))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);Click(shf.box.x+ShDp(30),shf.box.y+shf.head+ShDp(2)+(f32)(idx-shf.scroll)*ShDp(24)+ShDp(12));return true;}
static bool FileHas(const char* file,const char* needle){wchar_t path[1024];static char text[1<<20];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static ShRect Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));if(r.w>2)return r;for(int k=0;k<20;++k){Wheel(lv.palette_rect.x+lv.palette_rect.w*0.5f,lv.palette_rect.y+lv.palette_rect.h-ShDp(20),-1);r=ShFieldRect(ShId(key,index));if(r.w>2)return r;}return r;}
static void Shot(const char* name){wchar_t path[300];swprintf_s(path,300,L"build\\level-setup-%hs.png",name);size_t n=(size_t)target.width*target.height;u32* px=malloc(n*4);if(!px)return;for(size_t i=0;i<n;++i)px[i]=((u32*)target.memory)[i]|0xFF000000u;AseSavePng(path,px,target.width,target.height);free(px);}
static f32 CellX(int c){return lv.canvas_rect.x+(ed_paint.map.x+((f32)c+0.5f)*ed_paint.map.set.size_w-lv.pan_x)*lv.zoom;}
static f32 CellY(int r){return lv.canvas_rect.y+(ed_paint.map.y+((f32)r+0.5f)*ed_paint.map.set.size_h-lv.pan_y)*lv.zoom;}
static int Cell(int layer,int c,int r){return ed_paint.map.layers[layer].cells[r*ed_paint.map.columns+c];}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],png[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-lvsetup-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    mag_project=ed.project;
    // Gorseller: once ilgisiz bir gorsel (ilk gorsel kurulumda kullanilmamali), sonra 24 px hucreli tileset (3 x 2 karo).
    static u32 px[96*96];
    for(int i=0;i<64*64;++i)px[i]=0xFF000000u|(u32)(i*2654435761u);
    swprintf_s(png,1200,L"%ls\\aaa.png",folder);CHECK(AseSavePng(png,px,64,64));CHECK(EdImportImage(png,"aaa")>=0);
    static const u32 colors[6]={0x8A6A4A,0x5A7A3A,0x707880,0x9A3A3A,0x3A5A9A,0xC0A060};
    for(int y=0;y<48;++y)for(int x=0;x<72;++x){int t=(y/24)*3+x/24;u32 c=colors[t];if(x%24==0||y%24==0)c=0x202020;else if((x*7+y*3)%11==0)c^=0x101010;px[y*72+x]=0xFF000000u|c;}
    swprintf_s(png,1200,L"%ls\\zemin_set.png",folder);CHECK(AseSavePng(png,px,72,48));int set_image=EdImportImage(png,"zemin_set");CHECK(set_image>=0);
    {MagImage im={0};CHECK(EdLoadPng(png,&im));CHECK(EdTileSizeGuess(&im)==24);free(im.pixels);}
    // Ses (adim): 0.1 s, 44100 Hz, 16 bit mono.
    {static u8 wav[44+8820];u32 data=8820,f[11]={0x46464952u,36+data,0x45564157u,0x20746D66u,16,1u|(1u<<16),44100,88200,2u|(16u<<16),0x61746164u,data};memcpy(wav,f,44);
     for(int i=0;i<4410;++i){short v=(short)(i%100<50?3000:-3000);memcpy(wav+44+i*2,&v,2);}
     wchar_t path[1200];swprintf_s(path,1200,L"%ls\\adim.wav",folder);FILE* fp=NULL;CHECK(!_wfopen_s(&fp,path,L"wb")&&fp);fwrite(wav,1,sizeof(wav),fp);fclose(fp);
     CHECK(EdRegisterContent(MAG_CONTENT_SOUND,"sound.adim","sounds/adim.wav",NULL,path)>=0);mag_project=ed.project;}
    int room=EdFindAsset("@room.start");CHECK(room>=0);CHECK(EdOpenRoom(room));
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;Frame(&none);Frame(&none);lv.mode=LV_MODE_TILES;Frame(&none);
    CHECK(!ed_paint.open);
    // 1) Kurulum: gorsel secilir (ilk gorsel degil), boy tahmini 24, Uygula.
    {ShRect img=ShFieldRect(ShId("lv.setupimage",0));CHECK(img.w>10);CHECK(Pick(img,"image.zemin_set"));Frame(&none);CHECK(lv.setup_image==set_image&&lv.setup_cell==24&&lv.setup_guess==24);
     Shot("1-kurulum");
     ShRect go=ShFieldRect(ShId("lv.tileset",0));CHECK(go.w>10);Press(go);Frame(&none);
     CHECK(ed_paint.open&&ed_paint.map.set.cell_w==24&&!strcmp(ed_paint.map.set.image,"@image.zemin_set")&&ed_paint.map.layer_count==2);}
    // 2) Palet: yakinlastir, sigdir; karo sec, son kullanilanlar.
    {f32 fit=lv.pal_k;ShRect plus=ShFieldRect(ShId("lv.palzoom",1));CHECK(plus.w>4);Press(plus);CHECK(lv.pal_k>fit*1.4f&&!lv.pal_fit);
     Wheel(lv.palette_rect.x+lv.palette_rect.w*0.5f,lv.palette_rect.y+ShDp(60),1);CHECK(lv.pal_k>fit*1.8f);
     Press(ShFieldRect(ShId("lv.palzoom",2)));CHECK(lv.pal_fit&&fabsf(lv.pal_k-fit)<1e-3f);
     f32 cw=24*lv.pal_k;Click(lv.pal_img.x+1.5f*cw,lv.pal_img.y+0.5f*cw);CHECK(lv.brush.kind==ED_BRUSH_TILE&&lv.brush.count==1&&lv.brush.tiles[0]==1&&lv.recent_count==1);
     Click(lv.pal_img.x+2.5f*cw,lv.pal_img.y+1.5f*cw);CHECK(lv.brush.tiles[0]==5&&lv.recent_count==2);
     ShRect old=ShFieldRect(ShId("lv.recent",1));CHECK(old.w>4);Press(old);CHECK(lv.brush.tiles[0]==1&&lv.recent_count==2);}
    // 3) Karonun zemini: yurunur/gecilmez, malzeme, adim sesi, dinle.
    {ShRect pass=Seen("lv.pass",0);CHECK(pass.w>10);bool before=!(ed_paint.map.set.flags[1]&MAG_TILE_SOLID);CHECK(before);
     CHECK(Pick(pass,"Duvar (geçilmez)"));CHECK((ed_paint.map.set.flags[1]&MAG_TILE_SOLID)&&FileHas("tilesets/zemin_set.mag","\nsolid 1\n"));
     CHECK(Pick(Seen("lv.pass",0),"Alçak engel (atılınca geçilir)"));CHECK(ed_paint.map.set.flags[1]==MAG_TILE_LOW&&FileHas("tilesets/zemin_set.mag","\nlow 1\n")&&!FileHas("tilesets/zemin_set.mag","\nsolid 1"));
     CHECK(Pick(Seen("lv.pass",0),"Çukur (düşülür)"));CHECK(ed_paint.map.set.flags[1]==MAG_TILE_PIT&&FileHas("tilesets/zemin_set.mag","\npit 1\n")&&!FileHas("tilesets/zemin_set.mag","\nlow 1"));
     CHECK(Pick(Seen("lv.pass",0),"Yürünür"));CHECK(!ed_paint.map.set.flags[1]&&!FileHas("tilesets/zemin_set.mag","\npit 1"));
     CHECK(Pick(Seen("lv.floor",0),"Ahşap"));CHECK(ed_paint.map.set.floor[1]>=0&&FileHas("tilesets/zemin_set.mag","floor ahsap 1"));
     ShRect step=Seen("lv.footstep",0);CHECK(step.w>10);CHECK(Pick(step,"@sound.adim"));CHECK(FileHas("project.mag","footstep ahsap @sound.adim")&&!strcmp(EdFootstepSound("ahsap"),"@sound.adim"));
     ShRect listen=Seen("lv.listen",0);CHECK(listen.w>10);sh.request=SH_REQ_NONE;Press(listen);CHECK(!strcmp(sh_sound,"@sound.adim")||sh.request==SH_REQ_PLAY_SOUND);
     u8* wav=NULL;size_t bytes=0;CHECK(EdSoundWav("@sound.adim",&wav,&bytes)&&bytes==44+8820&&!memcmp(wav,"RIFF",4)&&!memcmp(wav+8,"WAVE",4));free(wav);
     // Motor: bu karoda adim sesi zemini "ahsap".
     CHECK(ed_paint.map.set.floor[1]>=0&&!strcmp(ed_paint.map.set.floors[(int)ed_paint.map.set.floor[1]],"ahsap"));}
    Shot("2-palet");
    // 4) Katmanlar: goz yalniz duzenlemede, kilit boyamayi engeller, oyunda gizli dosyaya.
    {lv.side_scroll=0;Frame(&none);ed_paint.layer=0;lv.tool=LV_BRUSH;
     ShRect eye=ShFieldRect(ShId("lv.layereye",0));CHECK(eye.w>4);Press(eye);CHECK(lv.eye_off[0]&&!FileHas("tilemaps/start.mag","layer zemin hidden"));Press(ShFieldRect(ShId("lv.layereye",0)));CHECK(!lv.eye_off[0]);
     ShRect lock=ShFieldRect(ShId("lv.layerlock",0));Press(lock);CHECK(lv.lock[0]);
     Click(CellX(2),CellY(2));CHECK(Cell(0,2,2)<0&&strstr(lv.status,"kilitli")!=NULL);
     Press(ShFieldRect(ShId("lv.layerlock",0)));CHECK(!lv.lock[0]);Click(CellX(2),CellY(2));CHECK(Cell(0,2,2)==1);
     ShRect hide=ShFieldRect(ShId("lv.layerflag",0*4+2));CHECK(hide.w>10);Press(hide);CHECK(ed_paint.map.layers[0].hidden&&FileHas("tilemaps/start.mag","layer zemin hidden"));
     Press(ShFieldRect(ShId("lv.layerflag",0*4+2)));CHECK(!ed_paint.map.layers[0].hidden);
     for(int k=0;k<6;++k){char name[16];sprintf_s(name,sizeof(name),"ek%d",k);CHECK(EdPaintAddLayer(name,false));}Frame(&none);CHECK(ed_paint.map.layer_count==8);
     ShRect last=ShFieldRect(ShId("lv.layerrow",7));ShRect first=ShFieldRect(ShId("lv.layerrow",0));CHECK(first.w>10);
     for(int k=0;k<8;++k)Wheel(first.x+first.w*0.5f,first.y+first.h*0.5f,-1);CHECK(lv.layer_scroll>0);
     last=ShFieldRect(ShId("lv.layerrow",7));CHECK(last.w>10);Press(last);CHECK(ed_paint.layer==7);
     for(int k=7;k>=2;--k)CHECK(EdPaintDeleteLayer(k));ed_paint.layer=0;lv.layer_scroll=0;Frame(&none);}
    // 5) Kural: once amac; zemin kurali gecilmez degil; gecilmezlik listeden degisir.
    {EdBrush tile={ED_BRUSH_TILE,-1,{0},1,1,1,false};tile.tiles[0]=0;EdPaintStrokeBegin();EdPaintRect(4,3,7,5,&tile);CHECK(EdPaintStrokeEnd());Frame(&none);
     lv.selection_count=1;lv.selection[0]=0;lv.tool=LV_RULE;Frame(&none);
     ShRect floor=ShFieldRect(ShId("lv.rulekind",0)),wall=ShFieldRect(ShId("lv.rulekind",1));CHECK(floor.w>10&&wall.w>10);Press(floor);CHECK(!lv.rule_wall);
     Drag(CellX(4),CellY(3),CellX(7),CellY(5));CHECK(ed_paint.map.set.auto_count==1&&!ed_paint.map.set.autos[0].kind&&FileHas("tilesets/zemin_set.mag","auto kural1 0"));
     Frame(&none);ShRect solid=Seen("lv.autosolid",0);CHECK(solid.w>10);Press(solid);CHECK(ed_paint.map.set.autos[0].kind==MAG_TILE_SOLID&&FileHas("tilesets/zemin_set.mag","auto kural1 solid "));
     lv.brush.kind=ED_BRUSH_GROUP;lv.brush.group=0;Frame(&none);Shot("3-kural");}
    // 6) Yerlesim: birkac boy ve olcekte tasmaz.
    const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.25f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int place=0;place<3;++place){sh.preview=place;ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d place %d\n",k,s,place);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; level setup: chosen image (not the first) with the cell size guessed from the picture, one Apply builds tileset and tilemap; palette zoom/fit, recent tiles; walkable, material and its footstep sound in one panel, listen makes a valid WAV; eye hides only while editing, lock stops painting, in-game hidden is written, long layer list scrolls; rule tool asks floor or wall, a floor rule does not block and its blocking toggles from the list; layouts without overflow.\n",checks);
    return 0;
}
