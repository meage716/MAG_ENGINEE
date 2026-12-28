// Asama 25.3b: Tiled (.tmx) ve LDtk (.ldtk) iceri alma. examples/tilemaps (tools/make_tilemap_samples.py): Tiled haritasi
// harici .tsx tileset'i, csv / base64 / base64+zlib katmanlari, tile ozellikleri (solid, floor, trigger, hide, ladder) ve
// animasyonla; LDtk projesi enum etiketleri, ozel veri, Tiles ve IntGrid (gizli carpisma) katmanlariyla. Iceri alinan harita
// odaya baglanir ve oynanir; tek Geri al adimi her seyi geri alir; bozuk dosya acik hata verir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,mag_tiles.error,Error());return 1;}}while(0)
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Repo(wchar_t* out,size_t cap){if(!GetCurrentDirectoryW((DWORD)cap,out))return false;for(int k=0;k<8;++k){wchar_t probe[1200];swprintf_s(probe,1200,L"%ls\\api\\catalog.inc",out);if(GetFileAttributesW(probe)!=INVALID_FILE_ATTRIBUTES)return true;wchar_t* s=wcsrchr(out,L'\\');if(!s)return false;*s=0;}return false;}
static bool Read(const char* file,char* text,size_t cap){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,cap);}
static int Cell(const char* layer,int c,int r){return TileAt(layer,(f32)(c*16+8),(f32)(r*16+8));}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],repo[1024],tmx[1200],ldtk[1200],bad[1200];static char text[65536];
    CHECK(GetTempPathW(1024,base)>0&&Repo(repo,1024));swprintf_s(folder,1100,L"%lsmag-tileimport-%lu",base,GetCurrentProcessId());
    swprintf_s(tmx,1200,L"%ls\\examples\\tilemaps\\dungeon.tmx",repo);swprintf_s(ldtk,1200,L"%ls\\examples\\tilemaps\\dungeon.ldtk",repo);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(start>=0&&second>=0);

    // 1) Tiled: gorsel, tileset (ozellikler ve animasyon), tilemap (3 katman: paralaks arka plan, zemin, on plan cati).
    EdJournalBreak();int groups=ed_journal.undo_count;
    CHECK(EdImportTilemap(tmx,"dungeon")&&!strcmp(ed_ti_file,"tilemaps/dungeon.mag"));
    CHECK(EdFindAsset("@image.dungeon")>=0&&EdFindAsset("@tileset.dungeon")>=0&&ed_journal.undo_count==groups+1);
    CHECK(Read("tilesets/dungeon.mag",text,sizeof(text))&&strstr(text,"cell 16 16")&&strstr(text,"solid 1\n")&&strstr(text,"hide 4\n")&&strstr(text,"ladder 6\n")&&
          strstr(text,"floor grass 2\n")&&strstr(text,"trigger water 3\n")&&strstr(text,"anim 3 200 3 5\n"));
    CHECK(Read("tilemaps/dungeon.mag",text,sizeof(text))&&strstr(text,"grid 20 12")&&strstr(text,"layer Far_Back parallax 50\n")&&strstr(text,"layer Ground\n")&&strstr(text,"layer Roof above\n"));
    // Tek Geri al: uc icerik birden geri gider; Yinele geri getirir.
    CHECK(EdUndoAll(false)==ED_UNDO_FILES&&EdFindAsset("@tileset.dungeon")<0&&EdFindAsset("@image.dungeon")<0&&!Read("tilemaps/dungeon.mag",text,sizeof(text)));
    CHECK(EdUndoAll(true)==ED_UNDO_FILES&&EdFindAsset("@tileset.dungeon")>=0&&Read("tilemaps/dungeon.mag",text,sizeof(text)));
    // Odaya bagla ve oyna: hucreler, ozellikler, katmanlar.
    EdJournalBreak();CHECK(EdAttachTiles(EdFindAsset("@room.start"),ed_ti_file));CHECK(Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text))&&strstr(text,"tiles tilemaps/dungeon.mag\n"));
    CHECK(EdAttachTiles(EdFindAsset("@room.start"),ed_ti_file)&&Read(ed.project.entries[EdFindAsset("@room.start")].file,text,sizeof(text)));
    {int n=0;for(const char* p=text;(p=strstr(p,"\ntiles "))!=NULL;++p)++n;CHECK(n==1);}                       // ikinci baglama kaydi degistirir, cogaltmaz
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(EdFindAsset("@room.start"))&&EdPlay(1280,720)&&Steps(2)&&!Error()[0]);
    CHECK(mag_tiles.active&&mag_tiles.layer_count==3&&mag_tiles.layers[0].parallax==50&&mag_tiles.layers[2].above);
    CHECK(Cell("Ground",10,4)==1&&Cell("Ground",6,7)==2&&Cell("Ground",8,7)==3&&Cell("Ground",5,7)==4&&Cell("Ground",3,5)==6&&Cell("Ground",0,0)==0);
    CHECK(Cell("Roof",12,2)==7&&Cell("Roof",11,2)==-1&&Cell("Far_Back",1,1)==8);
    CHECK(MagTilesRect(10*16+2,4*16+2,4,4,MAG_BLOCK_WALK)&&!MagTilesRect(2*16+2,4*16+2,4,4,MAG_BLOCK_WALK)&&MagTilesLadder(3*16+8,5*16+8));
    CHECK(mag_tiles.set.anim_count==1&&mag_tiles.set.anims[0].ms==200&&mag_tiles.set.anims[0].count==2);
    EdStop();

    // 2) LDtk: enum etiketleri ve ozel veri; Tiles katmanlari ve IntGrid -> gizli carpisma katmani; ustteki katman sona.
    CHECK(EdImportTilemap(ldtk,"cave")&&EdAttachTiles(EdFindAsset("@room.second"),ed_ti_file));
    CHECK(Read("tilesets/cave.mag",text,sizeof(text))&&strstr(text,"solid 1 1023\n")&&strstr(text,"hide 4\n")&&strstr(text,"ladder 6\n")&&strstr(text,"floor grass 2\n")&&strstr(text,"trigger water 3\n"));
    CHECK(Read("tilemaps/cave.mag",text,sizeof(text))&&strstr(text,"layer Ground\n")&&strstr(text,"layer Collision_collision hidden\n")&&strstr(text,"layer Roof above\n")&&
          strstr(text,"layer Ground\n")<strstr(text,"layer Roof above\n"));
    ed.links_stale=true;EdRefreshLinks();CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(EdFindAsset("@room.second"))&&EdPlay(1280,720)&&Steps(2)&&!Error()[0]);
    {int want=EdRoomHandle(EdFindAsset("@room.second"));CHECK(Room(want));for(int i=0;i<200&&Here()!=want;++i)CHECK(Steps(1));CHECK(Here()==want);} // oyunun Start'i ilk odaya gider
    CHECK(mag_tiles.active&&Cell("Ground",10,4)==1&&Cell("Roof",12,2)==7&&Cell("Collision_collision",15,3)==1023&&MagTilesRect(15*16+2,3*16+2,4,4,MAG_BLOCK_WALK));
    EdStop();

    // 3) Hatalar: sonsuz Tiled haritasi, tek tileset olmayan, bozuk JSON; ayni ad ikinci kez.
    swprintf_s(bad,1200,L"%ls\\bad.tmx",folder);
    {FILE* f=NULL;CHECK(!_wfopen_s(&f,bad,L"wb"));fputs("<map orientation=\"orthogonal\" width=\"4\" height=\"4\" tilewidth=\"16\" tileheight=\"16\" infinite=\"1\"></map>",f);fclose(f);}
    CHECK(!EdImportTilemap(bad,"bad1")&&strstr(ed.error,"sonsuz"));
    {FILE* f=NULL;CHECK(!_wfopen_s(&f,bad,L"wb"));fputs("<map orientation=\"orthogonal\" width=\"4\" height=\"4\" tilewidth=\"16\" tileheight=\"16\"><tileset firstgid=\"1\"/><tileset firstgid=\"9\"/></map>",f);fclose(f);}
    CHECK(!EdImportTilemap(bad,"bad2")&&strstr(ed.error,"tek tileset"));
    swprintf_s(bad,1200,L"%ls\\bad.ldtk",folder);{FILE* f=NULL;CHECK(!_wfopen_s(&f,bad,L"wb"));fputs("{\"levels\": [ {",f);fclose(f);}
    CHECK(!EdImportTilemap(bad,"bad3")&&strstr(ed.error,"JSON"));
    CHECK(!EdImportTilemap(tmx,"dungeon")&&strstr(ed.error,"zaten"));
    CHECK(EdFindAsset("@tileset.bad1")<0&&EdFindAsset("@image.bad3")<0);

    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; Tiled (external .tsx, csv/base64/zlib layers, tile properties, animation, parallax, above) and LDtk (enum tags, custom data, Tiles and IntGrid collision) import into image, tileset and tilemap, attach to a room and play; one undo step; broken files rejected.\n",checks);
    return 0;
}
