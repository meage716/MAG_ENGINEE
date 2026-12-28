// Asama 25.4a: Seviye Tasarimcisi ekraninda tilemap boyama. Model: gorselden tileset, odaya tilemap kurma, firca (tek,
// desen, rastgele), dikdortgen, doldurma, silgi, damlalik, katman ekleme, ornekten kural uretme ve grupla boyama; her vurus
// tek Geri al adimi; dosya disaridan degisince belge yenilenir; motor boyanani oynatir. Arayuz: rol ekraninda paletten
// hucre secip tuvale tiklamak boyar, Ctrl+Z geri alir; yerlesim birkac boy ve olcekte tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static int At(int c,int r){return ed_paint.map.layers[ed_paint.layer].cells[r*ed_paint.map.columns+c];}
static int Group(int c,int r){return ed_paint.map.layers[ed_paint.layer].groups[r*ed_paint.map.columns+c];}
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool FileHas(const char* file,const char* needle){wchar_t path[1024];static char text[1<<20];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],png[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-levelpaint-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL)||GetLastError()==ERROR_ALREADY_EXISTS);CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    {static u32 px[128*32];for(int t=0;t<16;++t)for(int y=0;y<16;++y)for(int x=0;x<16;++x)px[(t/8*16+y)*128+(t%8)*16+x]=0xFF000000u|((u32)(t*15)<<16)|((u32)(240-t*15)<<8)|(u32)(t*8);
     swprintf_s(png,1200,L"%ls\\tiles.png",folder);CHECK(AseSavePng(png,px,128,32));}
    int image=EdImportImage(png,"tiles");CHECK(image>=0);
    int room=EdFindAsset("@room.start");CHECK(room>=0);

    // 1) Tilemap yok -> gorselden tileset -> odaya tilemap (oda olcusu / dunya hucresi).
    CHECK(!EdPaintOpen(room)&&!ed_paint.open);
    CHECK(EdNewTileset(EdFindAsset("@image.tiles"),"dungeon",16,32)>=0);room=EdFindAsset("@room.start");
    CHECK(EdPaintCreate(room,"@tileset.dungeon")&&ed_paint.open&&ed_paint.map.columns==50&&ed_paint.map.rows==29&&ed_paint.map.layer_count==2&&ed_paint.layer==0); // 25.4e: hazir zemin ve duvar
    CHECK(FileHas(ed.project.entries[EdFindAsset("@room.start")].file,"tiles tilemaps/start.mag")&&FileHas("tilemaps/start.mag","layer zemin")&&FileHas("tilemaps/start.mag","layer duvar solid"));
    // 2) Firca: tek hucre; vurus = tek Geri al adimi; belge Geri al'dan sonra dosyadan yenilenir.
    EdBrush one={ED_BRUSH_TILE};one.tiles[0]=1;one.count=one.w=one.h=1;
    EdJournalBreak();int groups=ed_journal.undo_count;EdPaintStrokeBegin();EdPaintBrush(3,4,&one);EdPaintBrush(4,4,&one);CHECK(EdPaintStrokeEnd());
    CHECK(At(3,4)==1&&At(4,4)==1&&ed_journal.undo_count==groups+1&&FileHas("tilemaps/start.mag","row 4 . . . 1 1 ."));
    CHECK(EdUndoAll(false)==ED_UNDO_FILES);EdPaintRefresh();CHECK(At(3,4)==-1);
    CHECK(EdUndoAll(true)==ED_UNDO_FILES);EdPaintRefresh();CHECK(At(3,4)==1);
    // 3) Dikdortgen desenle doser; doldurma bos bolgeyi doldurur; silgi.
    EdBrush pattern={ED_BRUSH_TILE};pattern.tiles[0]=2;pattern.tiles[1]=3;pattern.w=2;pattern.h=1;pattern.count=2;
    EdJournalBreak();EdPaintStrokeBegin();EdPaintRect(0,0,3,0,&pattern);CHECK(EdPaintStrokeEnd()&&At(0,0)==2&&At(1,0)==3&&At(2,0)==2&&At(3,0)==3);
    EdBrush floor={ED_BRUSH_TILE};floor.tiles[0]=0;floor.count=floor.w=floor.h=1;
    EdJournalBreak();EdPaintStrokeBegin();EdPaintFill(10,10,&floor);CHECK(EdPaintStrokeEnd());
    {int empty=0,zero=0;for(int r=0;r<29;++r)for(int c=0;c<50;++c){empty+=At(c,r)<0;zero+=At(c,r)==0;}CHECK(empty==0&&zero==50*29-6&&At(3,4)==1);}
    EdBrush erase={ED_BRUSH_ERASE};EdJournalBreak();EdPaintStrokeBegin();EdPaintBrush(5,5,&erase);CHECK(EdPaintStrokeEnd()&&At(5,5)==-1);
    // 4) Damlalik: bolge desen fircasi olur; damga baska yere basar.
    EdBrush picked;EdPaintPick(0,0,3,0,&picked);CHECK(picked.kind==ED_BRUSH_TILE&&picked.w==4&&picked.h==1&&picked.tiles[1]==3);
    EdJournalBreak();EdPaintStrokeBegin();EdPaintBrush(20,2,&picked);CHECK(EdPaintStrokeEnd()&&At(20,2)==2&&At(23,2)==3);
    // 5) Rastgele: kumeden secer, ikisi de gorulur.
    EdBrush random={ED_BRUSH_TILE};random.tiles[0]=4;random.tiles[1]=5;random.count=2;random.random=true;
    EdJournalBreak();EdPaintStrokeBegin();EdPaintRect(30,10,39,19,&random);CHECK(EdPaintStrokeEnd());
    {int a=0,b=0,other=0;for(int r=10;r<=19;++r)for(int c=30;c<=39;++c){a+=At(c,r)==4;b+=At(c,r)==5;other+=At(c,r)!=4&&At(c,r)!=5;}CHECK(a>10&&b>10&&!other);}
    // 6) Ornekten kural: yatay cubuk (8 9 9 9 10), dikey cubuk (11 12 12 12 13), tek (14).
    EdJournalBreak();EdPaintStrokeBegin();
    {int bar[5]={8,9,9,9,10},col[5]={11,12,12,12,13};for(int i=0;i<5;++i){EdBrush b={ED_BRUSH_TILE};b.tiles[0]=(short)bar[i];b.count=b.w=b.h=1;EdPaintBrush(20+i,20,&b);b.tiles[0]=(short)col[i];EdPaintBrush(30,22+i,&b);}
     EdBrush s={ED_BRUSH_TILE};s.tiles[0]=14;s.count=s.w=s.h=1;EdPaintBrush(35,22,&s);}
    CHECK(EdPaintStrokeEnd());
    {short set[7]={8,9,10,11,12,13,14};EdJournalBreak();CHECK(EdPaintRuleFromSample(18,19,37,27,set,7,"wall",true)==7);}
    CHECK(FileHas("tilesets/dungeon.mag","auto wall solid ")&&ed_paint.map.set.auto_count==1);
    CHECK(Group(22,20)==0&&At(20,20)==8&&At(22,20)==9&&At(24,20)==10&&At(30,22)==11&&At(30,24)==12&&At(30,26)==13&&At(35,22)==14&&FileHas("tilemaps/start.mag","$wall"));
    // Grupla boya: yeni yatay cizgi kendiliginden uc-orta-uc.
    EdBrush wall={ED_BRUSH_GROUP};wall.group=0;EdJournalBreak();EdPaintStrokeBegin();EdPaintRect(5,15,8,15,&wall);CHECK(EdPaintStrokeEnd()&&At(5,15)==8&&At(6,15)==9&&At(8,15)==10);
    // 7) Katman ekle (on plan).
    CHECK(EdPaintAddLayer("roof",true)&&ed_paint.map.layer_count==3&&ed_paint.layer==2&&FileHas("tilemaps/start.mag","layer roof above"));
    ed_paint.layer=0;
    // 8) Motor boyanani oynatir: hucreler ve kuraldan carpisma.
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(EdFindAsset("@room.start"))&&EdPlay(1280,720)&&Steps(2));
    CHECK(TileAt("zemin",3*32+5,4*32+5)==1&&TileAt("zemin",6*32+5,15*32+5)==9&&MagTilesRect(6*32+4,15*32+4,8,8,MAG_BLOCK_WALK)&&!MagTilesRect(12*32+4,12*32+4,8,8,MAG_BLOCK_WALK));
    EdStop();

    // 9) Arayuz: Seviye Tasarimcisi ekrani; paletten hucre 6, tuvalde (12,12)'ye tikla -> boyanir; Ctrl+Z geri alir.
    {static GameOffscreenBuffer target;target.width=1400;target.height=900;target.pitch=1400*4;target.memory=calloc(1400*900,4);CHECK(target.memory);
     ShInput none={0};none.mx=-1;none.my=-1;sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=EdFindAsset("@room.start");
     ShFrame(&target,&none,1.0f);CHECK(ed_paint.open&&lv.pal_k>0&&shu.overflow==0);
     ShInput in=none;in.inside=true;in.mx=lv.pal_img.x+(6.5f*16)*lv.pal_k;in.my=lv.pal_img.y+8*lv.pal_k;in.pressed=in.down=true;ShFrame(&target,&in,1.0f);
     in.pressed=false;in.down=false;in.released=true;ShFrame(&target,&in,1.0f);CHECK(lv.brush.kind==ED_BRUSH_TILE&&lv.brush.tiles[0]==6&&lv.brush.count==1);
     lv.tool=LV_BRUSH;lv.zoom=1;lv.pan_x=lv.pan_y=0;
     in=none;in.inside=true;in.mx=lv.canvas_rect.x+12*32+16;in.my=lv.canvas_rect.y+12*32+16;ShFrame(&target,&in,1.0f);
     in.pressed=in.down=true;ShFrame(&target,&in,1.0f);in.pressed=false;in.down=false;in.released=true;ShFrame(&target,&in,1.0f);
     CHECK(At(12,12)==6&&FileHas("tilemaps/start.mag","row 12"));
     in=none;in.undo=true;ShFrame(&target,&in,1.0f);ShFrame(&target,&none,1.0f);CHECK(At(12,12)==0);
     // Tuslar ve yerlesim: farkli boy ve olcekte tasma yok.
     in=none;in.inside=true;in.mx=lv.canvas_rect.x+40;in.my=lv.canvas_rect.y+40;in.chars[0]='r';in.char_count=1;ShFrame(&target,&in,1.0f);CHECK(lv.tool==LV_RECT);
     const int sizes[3][2]={{1400,900},{1100,650},{1920,1080}};
     for(int k=0;k<3;++k){static GameOffscreenBuffer t2;t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
         for(int s=0;s<3;++s){f32 sc=1.0f+0.5f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;for(int place=0;place<3;++place){sh.preview=place;ShFrame(&t2,&none,sc);CHECK(shu.overflow==0&&lv.canvas_rect.w>0);}}
         free(t2.memory);}
     sh.screen=SH_START;ShFrame(&target,&none,1.0f);free(target.memory);}

    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; tileset from image, tilemap for a room, brush (single, stamp, random), rectangle, fill, eraser, picker, layer, rule from sample and group painting, one undo step per stroke, engine plays the painted map; level screen palette pick, canvas paint, Ctrl+Z and layouts without overflow.\n",checks);
    return 0;
}
