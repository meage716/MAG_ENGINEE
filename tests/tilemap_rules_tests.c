// Asama 25.3b: tilemap kurallari. Otomatik doseme (komsu maskesiyle 16 parca) ve "solid" grubundan kenar kuralina gore
// carpisma; canli hucre oyun saatiyle doner (yazilim ve D3D11 ayni kare); paralaks katmani kameranin yuzdesiyle kayar ve
// carpismaya katilmaz; gizli katman cizilmez ama carpisir; merdivende yalniz dikey ve yavas yurunur (Climbing); SetTile
// oyun sirasinda hucre degistirir, otomatik doseme komsulari yeniden cozulur; degisiklik kayitla gelir, geri sarmada geri doner.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,mag_tiles.error,Error(),MagSaveError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Hold(char dir,int n){for(int i=0;i<n;++i){GameInput in={0};if(dir=='d')in.d.is_down=true;else if(dir=='a')in.a.is_down=true;else if(dir=='s')in.s.is_down=true;else in.w.is_down=true;if(!Engine_Step(&in))return false;}return true;}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
// Asenkron kayit/arama: yuk altinda (paralel testler) zamanla beklenir, en cok 30 sn.
static bool Pump(void){ULONGLONG end=GetTickCount64()+30000;while((SaveBusy()||StoryBusy())&&GetTickCount64()<end){MagServiceSave(&buffer);MagStoryService();if(SaveBusy())Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static u32 At(int x,int y){return soft[y*1280+x]&0xFFFFFF;}
static int Cell(const char* layer,int c,int r){return TileAt(layer,(f32)(c*32+16),(f32)(r*32+16));}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],png[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-tilerules-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    // Gorsel 8x4 hucre (16 px): her hucre kendi rengi (r=t*8, g=255-t*8, b=t*4).
    {static u32 px[128*64];for(int t=0;t<32;++t)for(int y=0;y<16;++y)for(int x=0;x<16;++x)px[(t/8*16+y)*128+(t%8)*16+x]=0xFF000000u|((u32)(t*8)<<16)|((u32)(255-t*8)<<8)|(u32)(t*4);
     swprintf_s(png,1200,L"%ls\\tiles.png",folder);CHECK(AseSavePng(png,px,128,64));}
    CHECK(EdImportImage(png,"tiles")>=0);
    // Duvar grubu: maske m -> hucre 16+m (kenar kuralindan carpisma). Su 4 hucresi 100 ms'de bir 4,5,6. Merdiven 7.
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET,"tileset.rules","tilesets/rules.mag",
        "MAG_TILESET 1\nimage @image.tiles\ncell 16 16\nsize 32 32\nauto wall solid 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31\nanim 4 100 4 5 6\nladder 7\n",NULL)>=0);
    // 30x20 harita: zemin 0; duvar grubu: satir 5'te sutun 8..12 yatay cizgi, sutun 14 satir 3..7 dikey; su (4) sutun 3 satir 13;
    // merdiven sutun 6 satir 8..16. Paralaks arka plan (50%) her yerde 1; gizli katman sutun 20 her satirda 2.
    {static char map[131072];int at=sprintf_s(map,sizeof(map),"MAG_TILEMAP 1\ntileset @tileset.rules\ngrid 30 20\nlayer sky parallax 50\n");
     for(int r=0;r<20;++r){at+=sprintf_s(map+at,sizeof(map)-at,"row %d",r);for(int c=0;c<30;++c)at+=sprintf_s(map+at,sizeof(map)-at," 1");at+=sprintf_s(map+at,sizeof(map)-at,"\n");}
     at+=sprintf_s(map+at,sizeof(map)-at,"layer ground\n");
     for(int r=0;r<20;++r){at+=sprintf_s(map+at,sizeof(map)-at,"row %d",r);for(int c=0;c<30;++c){const char* t="0";char n[8];
         if((r==5&&c>=8&&c<=12)||(c==14&&r>=3&&r<=7))t="$wall";else if(c==3&&r==13)t="4";else if(c==6&&r>=8&&r<=16)t="7";else{sprintf_s(n,sizeof(n),"%d",0);t=n;}
         at+=sprintf_s(map+at,sizeof(map)-at," %s",t);}at+=sprintf_s(map+at,sizeof(map)-at,"\n");}
     at+=sprintf_s(map+at,sizeof(map)-at,"layer blocker hidden\n");
     for(int r=0;r<20;++r){at+=sprintf_s(map+at,sizeof(map)-at,"row %d . . . . . . . . . . . . . . . . . . . . 2\n",r);}
     CHECK(Write("tilemaps/start.mag",map));}
    // Tileset'e gizli katmanin hucresi icin "solid 2" eklenir.
    {wchar_t path[1024];static char text[4096];CHECK(MagEditorAssetPath("tilesets/rules.mag",path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"solid 2\n");CHECK(EdWriteText(path,text));}
    int room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(room>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle KURALLAR\nroom 1600 900 222B32 200 420\ntiles tilemaps/start.mag\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { }\nvoid Game() { PlayerControl(); }\n"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Steps(2)&&!Error()[0]);

    // 1) Otomatik doseme: yatay cizgi uclari ve ortasi, dikey cizgi, kose yok. Maske: kuzey 1, dogu 2, guney 4, bati 8.
    CHECK(Cell("ground",8,5)==16+2&&Cell("ground",10,5)==16+(2|8)&&Cell("ground",12,5)==16+8);
    CHECK(Cell("ground",14,3)==16+4&&Cell("ground",14,5)==16+(1|4)&&Cell("ground",14,7)==16+1);
    // Kenar kuralindan carpisma: duvar grubu gecilmez; zemin gecilir; paralaks katmani (1) carpismaya katilmaz; gizli katman carpisir.
    CHECK(MagTilesRect(10*32+4,5*32+4,8,8,MAG_BLOCK_WALK)&&!MagTilesRect(10*32+4,6*32+4,8,8,MAG_BLOCK_WALK)&&MagTilesRect(20*32+4,10*32+4,8,8,MAG_BLOCK_WALK));
    // 2) Merdiven: ustunde yalniz dikey ve yavas.
    CHECK(Place(PLAYER,6*32+16-mag_player.width*0.5f,12*32)&&Steps(1)&&Climbing());
    {f32 x=mag_player.x,y=mag_player.y;CHECK(Hold('d',10)&&mag_player.x==x);CHECK(Hold('s',10));f32 ladder=mag_player.y-y;
     CHECK(Place(PLAYER,10*32,12*32)&&Steps(1)&&!Climbing());y=mag_player.y;CHECK(Hold('s',10));f32 floor=mag_player.y-y;
     CHECK(ladder>0&&floor>0&&ladder<floor*0.7f);}
    // 3) Cizim: canli hucre zamanla doner; paralaks katmani kamerayla yarim kayar; gizli katman cizilmez; iki cizici ayni.
    CHECK(Place(PLAYER,10*32,9*32)&&Steps(1));
    u32 water[3];for(int k=0;k<3;++k){CHECK(Engine_Draw(&buffer));water[k]=At(3*32+8-(int)MagRenderCameraX(),13*32+8-(int)MagRenderCameraY());CHECK(Steps(6));}
    {u32 frames[3];for(int k=0;k<3;++k)frames[k]=((u32)((4+k)*8)<<16)|((u32)(255-(4+k)*8)<<8)|(u32)((4+k)*4);int hit=0;for(int k=0;k<3;++k)for(int f=0;f<3;++f)hit+=water[k]==frames[f];
     CHECK(hit==3&&water[0]!=water[1]&&water[1]!=water[2]);}
    CHECK(CameraPan(300,100,0)&&MagRenderCameraX()>0);CHECK(Engine_Draw(&buffer));
    // Kamera x=300: zemin katmani ekranda 660'ta biter; paralaks (yari hiz) gokyuzu 810'a kadar uzanir.
    {u32 sky=0x08F704;CHECK(At(600,300)!=sky&&At(700,300)==sky&&At(850,300)!=sky);}
    {int tiles=0;for(int i=0;i<mag_frame.count;++i)tiles+=mag_frame.commands[i].kind==MAG_FRAME_TILES;CHECK(tiles==2);} // gizli katman komut uretmez
    {MagFrameCommand c=mag_frame.commands[0];for(int i=0;i<mag_frame.count;++i)if(mag_frame.commands[i].kind==MAG_FRAME_TILES){c=mag_frame.commands[i];break;}
     int cursor=0;MagTileQuad q;CHECK(MagTilesNext(&c,&cursor,&q));f32 px=c.x*0.5f,expect=floorf(((f32)((int)(px/32))*32-px)*c.w);CHECK(c.x>0&&q.x==expect);}
    CHECK(MagGpuInit(NULL,1280,720,true)&&MagGpuActive());CHECK(Engine_Draw(&buffer)&&MagGpuReadback(gpu));
    {int bad=0;for(int i=0;i<1280*720;++i)if((soft[i]&0xFFFFFF)!=(gpu[i]&0xFFFFFF))++bad;fprintf(stderr,"rules frame: software vs D3D11 differing pixels %d\n",bad);CHECK(bad<1280*720/200);}
    MagGpuShutdown();
    // 4) SetTile: duvar ortasini kir; komsular yeniden cozulur, hucre gecilir. Kayitla gelir, geri sarmada geri doner.
    i64 before=ReplayStep();{wchar_t slot[1024];CHECK(MagArchivePath(slot,"rules_slot"));DeleteFileW(slot);}
    CHECK(Steps(3));CHECK(SetTile("ground",10*32+16,5*32+16,0)&&Cell("ground",10,5)==0&&Cell("ground",9,5)==16+8&&Cell("ground",11,5)==16+2);
    CHECK(!MagTilesRect(10*32+4,5*32+4,8,8,MAG_BLOCK_WALK)&&mag_tile_state.count==1);
    CHECK(!SetTile("nope",10,10,1)&&!SetTile("ground",-50,10,1)&&!SetTile("ground",10,10,2000));
    CHECK(SaveGame("rules_slot")&&Pump()&&Steps(2));
    CHECK(SetTile("ground",10*32+16,5*32+16,-1)&&Cell("ground",10,5)==-1);
    CHECK(LoadGame("rules_slot")&&Pump()&&Cell("ground",10,5)==0&&Cell("ground",9,5)==16+8);
    CHECK(ReplaySeek(before)&&Pump()&&mag_tile_state.count==0&&Cell("ground",10,5)==16+(2|8)&&MagTilesRect(10*32+4,5*32+4,8,8,MAG_BLOCK_WALK));
    // Oda degisip donunce degisiklik korunur (oda sirasina bagli).
    EdStop();CHECK(EdPlay(1280,720)&&Steps(2)&&SetTile("ground",3*32+16,13*32+16,7)&&Cell("ground",3,13)==7);
    CHECK(Room(EdRoomHandle(EdFindAsset("@room.second"))));for(int i=0;i<200&&Here()!=EdRoomHandle(EdFindAsset("@room.second"));++i)CHECK(Steps(1));
    CHECK(TileAt("ground",10,10)==-1&&Room(EdRoomHandle(room)));for(int i=0;i<200&&Here()!=EdRoomHandle(room);++i)CHECK(Steps(1));CHECK(Cell("ground",3,13)==7);
    EdStop();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; autotile 16-piece neighbour rule and solid group collision, animated cells on the game clock, parallax layer (no collision), hidden collision layer, ladder (vertical and slow, Climbing), SetTile re-resolves neighbours and is saved, loaded and rewound, kept per room; software and D3D11 same frame.\n",checks);
    return 0;
}
