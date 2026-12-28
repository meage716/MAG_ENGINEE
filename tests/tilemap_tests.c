// Asama 25.3a: tilemap. Tileset (gorsel, hucre boyu, dunyada hucre boyu = tile olcegi, gecilmez/zemin/tetik/gizlenme
// hucreleri) ve odanin "tiles" kaydiyla bagli tilemap (katmanlar, on plan katmani, tetik olaylari). Tilemap'li oda oynanir:
// duvar hucresi oyuncuyu durdurur, tetik hucresi giris/cikis olayini calistirir, zemin hucresi adim sesinin zeminidir,
// gizlenme hucresinde E saklar. Katman basina tek cizim komutu; yazilim cizici ve D3D11 ayni kareyi uretir. Kayit/yukleme
// ve geri sarma ayni haritayla surer. Bozuk dosyalar oda kurulurken ve project_check'te satiriyla bildirilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,mag_tiles.error,Error(),MagSaveError());return 1;}}while(0)
static u32 soft[1280*720],gpu[1280*720];static GameOffscreenBuffer buffer={soft,1280,720,1280*4};
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Hold(char dir,int n){for(int i=0;i<n;++i){GameInput in={0};if(dir=='d')in.d.is_down=true;else if(dir=='a')in.a.is_down=true;else if(dir=='s')in.s.is_down=true;else in.w.is_down=true;if(!Engine_Step(&in))return false;}return true;}
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
// Asenkron kayit/arama: yuk altinda (paralel testler) zamanla beklenir, en cok 30 sn.
static bool Pump(void){ULONGLONG end=GetTickCount64()+30000;while((SaveBusy()||StoryBusy())&&GetTickCount64()<end){MagServiceSave(&buffer);MagStoryService();if(SaveBusy())Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static u32 At(int x,int y){return soft[y*1280+x]&0xFFFFFF;}
// Tileset gorseli: 4x2 hucre, 16 piksel. 0 zemin, 1 duvar, 2 cim, 3 su, 4 gizlenme, 5 cati.
static const u32 colors[8]={0x404850,0xC03030,0x30A040,0x3050D0,0x804090,0xE0C030,0x000000,0x000000};
static bool WriteWav(const wchar_t* path){unsigned char w[44+64]={0};memcpy(w,"RIFF",4);*(unsigned*)(w+4)=36+64;memcpy(w+8,"WAVEfmt ",8);*(unsigned*)(w+16)=16;*(unsigned short*)(w+20)=1;*(unsigned short*)(w+22)=1;*(unsigned*)(w+24)=44100;*(unsigned*)(w+28)=88200;*(unsigned short*)(w+32)=2;*(unsigned short*)(w+34)=16;memcpy(w+36,"data",4);*(unsigned*)(w+40)=64;FILE* f=NULL;if(_wfopen_s(&f,path,L"wb")||!f)return false;bool ok=fwrite(w,1,sizeof(w),f)==sizeof(w);return fclose(f)==0&&ok;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],png[1200],wav[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-tiles-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    // Gorsel, tileset, ses ve zemin tablosu.
    {static u32 px[64*32];for(int t=0;t<8;++t)for(int y=0;y<16;++y)for(int x=0;x<16;++x)px[(t/4*16+y)*64+(t%4)*16+x]=0xFF000000u|colors[t];
     swprintf_s(png,1200,L"%ls\\tiles.png",folder);CHECK(AseSavePng(png,px,64,32));}
    CHECK(EdImportImage(png,"tiles")>=0);
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET,"tileset.dungeon","tilesets/dungeon.mag","MAG_TILESET 1\nimage @image.tiles\ncell 16 16\nsize 32 32\nsolid 1\nfloor grass 2\ntrigger water 3\nhide 4\n",NULL)>=0);
    swprintf_s(wav,1200,L"%ls\\data\\audio",folder);CreateDirectoryW(wav,NULL);wcscat_s(wav,1200,L"\\step.wav");CHECK(WriteWav(wav));
    {static char text[32768];CHECK(EdRead(manifest,text,sizeof(text)));strcat_s(text,sizeof(text),"sound sound.step audio/step.wav\nitem item.coin items/coin.mag\nfootstep grass @sound.step\n");CHECK(EdWriteText(manifest,text));}
    CHECK(Write("items/coin.mag","MAG_ITEM 1\nname PARA\ngroup key\n"));
    CHECK(EdOpenProject(manifest)&&EdFindAsset("@tileset.dungeon")>=0&&ed.project.entries[EdFindAsset("@tileset.dungeon")].type==MAG_CONTENT_TILESET);
    // Tilemap: 30x20 hucre (32 piksel). Zemin her yerde; sutun 5 gizlenme, 6 cim, 8 su (satir 12..16); sutun 10 duvar; cati on planda.
    {static char map[65536];int at=sprintf_s(map,sizeof(map),"MAG_TILEMAP 1\ntileset @tileset.dungeon\ngrid 30 20\nlayer ground\n");
     for(int r=0;r<20;++r){at+=sprintf_s(map+at,sizeof(map)-at,"row %d",r);for(int c=0;c<30;++c){int t=0;if(r>=12&&r<=16){if(c==5)t=4;if(c==6)t=2;if(c==8)t=3;}if(c==10)t=1;at+=sprintf_s(map+at,sizeof(map)-at," %d",t);}at+=sprintf_s(map+at,sizeof(map)-at,"\n");}
     at+=sprintf_s(map+at,sizeof(map)-at,"layer roof above\nrow 8 . . . . . . . . . . . . 5\nevent water enter Splash exit Dry\n");CHECK(Write("tilemaps/start.mag",map));}
    int room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(room>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle KUYU\nwalls\nroom 1600 900 222B32 200 420\ntiles tilemaps/start.mag\ndoor right 450 @room.second\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { }\nvoid Game() { PlayerControl(); }\nevent Splash() { AddItem(ITEM_COIN, 1); }\nevent Dry() { AddItem(ITEM_COIN, 10); }\n"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Steps(2)&&!Error()[0]);
    int coin=MagContentOrdinal("@item.coin",MAG_CONTENT_ITEM);CHECK(coin>=0);

    // 1) Sorgu: katman ve hucre; harita disi -1.
    CHECK(mag_tiles.active&&mag_tiles.columns==30&&mag_tiles.layer_count==2&&mag_tiles.set.size_w==32);
    CHECK(TileAt("ground",330,100)==1&&TileAt("ground",100,100)==0&&TileAt("ground",6*32+5,13*32)==2&&TileAt("roof",12*32+3,8*32+3)==5);
    CHECK(TileAt("ground",-5,10)==-1&&TileAt("ground",2000,10)==-1&&TileAt("nope",10,10)==-1&&TileAt("roof",10,10)==-1);
    // 2) Zemin: ayak noktasi cimde -> adim sesi zemini "grass".
    CHECK(MagFloorAt(6*32+10,13*32+10)==MagFloorIndex("grass")&&MagFloorAt(2*32,13*32)!=MagFloorIndex("grass"));
    // 3) Tetik ve duvar: saga yuru; su sutununa girince Splash, cikinca Dry; duvar sutunu oyuncuyu durdurur.
    f32 y0=mag_player.y;CHECK(mag_player.y+mag_player.height>12*32&&mag_player.y+mag_player.height<16*32);
    CHECK(Hold('d',90)&&Steps(1));
    CHECK(mag_player.x+mag_player.width<=320.01f&&mag_player.x+mag_player.width>=315);
    CHECK(ItemCount(coin)==11&&mag_player.y==y0);
    // Geri: su sutununa tekrar girer (Splash), cikar (Dry).
    CHECK(Hold('a',60)&&Steps(1)&&ItemCount(coin)==22);
    // 4) Gizlenme hucresi: sutun 5'e yuru, E saklar, E cikar.
    for(int i=0;i<200&&mag_player.x+mag_player.width*0.5f>=6*32;++i)CHECK(Hold('a',1));
    for(int i=0;i<200&&mag_player.x+mag_player.width*0.5f<5*32+4;++i)CHECK(Hold('d',1));
    CHECK(mag_player.x+mag_player.width*0.5f>=5*32&&mag_player.x+mag_player.width*0.5f<6*32&&!Hidden());CHECK(Key(KEY_E)&&Hidden());CHECK(Key(KEY_E)&&!Hidden());
    // 5) Cizim: katman basina tek komut; duvar ve zemin hucreleri; cati on planda (oyuncudan sonra).
    CHECK(Engine_Draw(&buffer));
    {int tiles=0,last=-1,first_tile=-1;for(int i=0;i<mag_frame.count;++i)if(mag_frame.commands[i].kind==MAG_FRAME_TILES){++tiles;if(first_tile<0)first_tile=i;last=i;}
     CHECK(tiles==2&&first_tile<last&&mag_frame.commands[last].image==1);}
    CHECK(At(330,300)==0xC03030&&At(100,600)==0x404850&&At(12*32+5,8*32+5)==0xE0C030&&At(6*32+5,13*32+3)==0x30A040);
    // 6) Iki cizici ayni kare (D3D11, WARP).
    CHECK(MagGpuInit(NULL,1280,720,true)&&MagGpuActive());CHECK(Engine_Draw(&buffer)&&MagGpuReadback(gpu));
    {int bad=0;for(int i=0;i<1280*720;++i)if((soft[i]&0xFFFFFF)!=(gpu[i]&0xFFFFFF))++bad;fprintf(stderr,"tile frame: software vs D3D11 differing pixels %d\n",bad);CHECK(bad<1280*720/200);}
    MagGpuShutdown();
    // 7) Kayit/yukleme ve geri sarma: ayni harita, duvar yine durdurur.
    {wchar_t slot[1024];CHECK(MagArchivePath(slot,"tiles_slot"));DeleteFileW(slot);}
    f32 sx=mag_player.x,sy=mag_player.y;i64 step=ReplayStep();
    CHECK(SaveGame("tiles_slot")&&Pump());CHECK(Hold('d',90)&&mag_player.x+mag_player.width<=320.01f);
    CHECK(LoadGame("tiles_slot")&&Pump()&&mag_player.x==sx&&mag_player.y==sy&&TileAt("ground",330,100)==1);
    CHECK(Hold('d',90)&&mag_player.x+mag_player.width<=320.01f&&mag_player.x+mag_player.width>=315);
    CHECK(ReplaySeek(step)&&Pump()&&ReplayStep()==step&&mag_player.x==sx);
    EdStop();
    // 8) Bozuk tilemap: oda kurulurken satiriyla hata.
    CHECK(Write("tilemaps/start.mag","MAG_TILEMAP 1\ntileset @tileset.dungeon\ngrid 30 20\nlayer ground\nrow 40 1 1\n"));
    CHECK(EdPlay(1280,720)&&Steps(1));CHECK(strstr(Error(),"TILES")&&strstr(Error(),"start.mag:5"));EdStop();
    CHECK(Write("tilemaps/start.mag","MAG_TILEMAP 1\ntileset @tileset.yok\ngrid 30 20\nlayer ground\nrow 0 1\n"));
    ed.links_stale=true;EdRefreshLinks();{bool found=false;for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error&&strstr(ed_problems[i].text,"tileset"))found=true;CHECK(found);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; tileset content (cell, world size, solid/floor/trigger/hide), room tiles record and tilemap file, wall cells stop the player, trigger enter/exit events, floor for footsteps, hide cell, one draw command per layer with a foreground layer, software and D3D11 same frame, save/load and rewind keep the map, broken files reported with their line.\n",checks);
    return 0;
}
