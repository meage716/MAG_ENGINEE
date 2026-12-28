// Asama 21.6b: gizlenme noktasi, kovalama, mini oyun ortak sozlesmesi; veriyle ve gercek girdiyle. Kovalama tetik alaninda
// baslar, kacis alanina yurununce kacilir (done olayi); dolapta saklanan oyuncuyu dusman gormez/izlemez, oyuncu yurumez, 3 sn
// sonra kacilir; yetisen dusman yakalar; gozu onunde saklanmak yakalanmaktir; sure dolunca ve odadan cikinca kacilir. Ozel
// mini oyun (type custom + event) her karede kendi fonksiyonunu calistirir: surerken alinan kayit onu geri getirir, F kaybettirir (fail), P vazgecer
// (cancel), E kazandirir (done) ve kazanilan mini oyun kilitlenir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagEventError(),MagSaveError(),mag_kit_error);return 1;}}while(0)
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Walk1(char dir){GameInput in={0};if(dir=='d')in.d.is_down=true;else in.a.is_down=true;return Engine_Step(&in);}
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-chase-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"coin")>=0);
    CHECK(EdAddContent(MAG_CONTENT_TEMPLATE,"stalker","MAG_TEMPLATE 1\nkind enemy\nmax_health 50\ndamage 1\nspeed 160\n")>=0);
    {int mini=EdRegisterContent(MAG_CONTENT_MINI,"mini.puzzle","minis/puzzle.mag","MAG_MINI 1\ntype custom\nevent PuzzleStep\n",NULL);CHECK(mini>=0);}
    int room=EdFindAsset("@room.start"),second=EdFindAsset("@room.second"),code=EdFindAsset("@script.main");CHECK(room>=0&&second>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle KORIDOR\nwalls\nroom 1600 900 222B32 200 420\nprop wardrobe 180 380 40 24 6B5A44\ndoor right 450 @room.second\n"
        "area start_zone 150 400 140 100\narea exit_zone 330 400 100 100\nspawn stalker 1380 420 @template.stalker\nhide wardrobe\nchase stalker start_zone escape exit_zone done Escaped\n"));
    CHECK(Write(ed.project.entries[second].file,"MAG_LAYOUT 1\ntitle ODA\nwalls\nroom 1600 900 2B2632 200 420\nprop terminal 180 380 40 24 4FB3C8\ndoor left 450 @room.start\nmini terminal @mini.puzzle done Won fail Lost cancel Gave\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { Set(PLAYER, MAX_HEALTH, 1000); }\nvoid Game() { PlayerControl(); }\n"
        "void Escaped() { AddItem(ITEM_COIN, 1); }\nvoid Won() { AddItem(ITEM_COIN, 10); }\nvoid Lost() { AddItem(ITEM_COIN, 100); }\nvoid Gave() { AddItem(ITEM_COIN, 300); }\n"
        "void PuzzleStep() { Text(100, 100, 16777215, \"BULMACA\"); if(Pressed(KEY_E)) { MiniFinish(MiniCurrent(), true); } if(Pressed(KEY_F)) { MiniFinish(MiniCurrent(), false); } }\n"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720));CHECK(Steps(2));
    int coin=MagContentOrdinal("@item.coin",MAG_CONTENT_ITEM),stalker=Find("stalker"),start_room=Here();CHECK(coin>=0&&stalker>=0);
    // Kayitli kovalama: tetik alaninda basladi; kacis alanina yuru -> kacildi, done olayi.
    CHECK(ChaseStatus()==1&&!Hidden());
    for(int i=0;i<120&&ChaseStatus()==1;++i)CHECK(Walk1('d'));CHECK(ChaseStatus()==2&&Steps(1)&&ItemCount(coin)==1);
    // Saklanma: dolaba geri yuru, E; dusman gormez, oyuncu yurumez, 3 sn sonra kacildi; E cikar.
    for(int i=0;i<120&&mag_player.x>200;++i)CHECK(Walk1('a'));
    CHECK(Place(stalker,1300,420)&&Chase(stalker,0)&&ChaseStatus()==1);
    CHECK(Key(KEY_E)&&Hidden()&&!Sees(stalker,10000));
    {f32 x=mag_player.x;CHECK(Walk1('d')&&Walk1('d')&&mag_player.x==x);}
    CHECK(Steps(200)&&ChaseStatus()==2&&Hidden()&&ItemCount(coin)==1);                     // API kovalamasinda olay yok
    CHECK(Key(KEY_E)&&!Hidden());
    // Yakalanma: yetisen dusman.
    CHECK(Place(stalker,500,420)&&Chase(stalker,0));for(int i=0;i<400&&ChaseStatus()==1;++i)CHECK(Steps(1));CHECK(ChaseStatus()==3);
    // Gozu onunde saklanmak: yakalandi, saklanma biter.
    CHECK(Place(stalker,mag_player.x+120,420)&&Chase(stalker,0)&&Key(KEY_E)&&ChaseStatus()==3&&!Hidden());
    // Sure dolunca kacilir.
    CHECK(Place(stalker,1300,420)&&Chase(stalker,1000));for(int i=0;i<90&&ChaseStatus()==1;++i)CHECK(Steps(1));CHECK(ChaseStatus()==2);
    // Odadan cikinca kacilir.
    CHECK(Place(stalker,1300,420)&&Chase(stalker,0)&&Room(start_room-1));for(int i=0;i<300&&Here()==start_room;++i)CHECK(Steps(1));CHECK(Here()==start_room-1&&ChaseStatus()==2&&!Hidden());
    // Mini oyun sozlesmesi: terminalde E -> ozel mini oyun; kendi fonksiyonu her karede cizer.
    CHECK(Steps(30));CHECK(Key(KEY_E)&&MiniActive()&&MiniCurrent()==0&&mag_minis[0].type==MINI_CUSTOM);
    CHECK(Steps(1)&&mag_draw_count>0&&MiniActive());
    int before=ItemCount(coin);
    CHECK(Key(KEY_F)&&!MiniActive()&&Steps(1)&&ItemCount(coin)==before+100&&!Talking());           // fail: kendi olayi, ileti yok
    CHECK(Key(KEY_E)&&MiniActive()&&Key(KEY_P)&&!MiniActive()&&Steps(1)&&ItemCount(coin)==before+400); // cancel
    CHECK(Key(KEY_E)&&MiniActive()&&Key(KEY_E)&&!MiniActive()&&Steps(1)&&ItemCount(coin)==before+410); // done
    CHECK(Key(KEY_E)&&!MiniActive()&&MiniStatus(0)==MINI_NONE);                                      // kazanilan kilitli
    CHECK(!MiniFinish(0,true)&&MiniCurrent()==-1);
    EdStop();
    // Kayit: mini oyun surerken alinan kayit yuklenince mini oyun ayni yerden surer (yeni oyunda).
    CHECK(EdOpenRoom(second)&&EdPlay(1280,720)&&Steps(30)&&Here()==start_room-1&&Key(KEY_E)&&MiniActive()); // editor acik odadan baslatir
    {wchar_t slot[1024];CHECK(MagArchivePath(slot,"mini_slot"));DeleteFileW(slot);int b2=ItemCount(coin);CHECK(SaveGame("mini_slot"));for(int n=0;n<30000&&SaveBusy();++n){static u32 px[64*64];static GameOffscreenBuffer buf={px,64,64,64*4};MagServiceSave(&buf);Sleep(1);}
     CHECK(!SaveBusy()&&!MagSaveError()[0]&&Key(KEY_F)&&!MiniActive()&&Steps(1)&&ItemCount(coin)==b2+100);
     CHECK(LoadGame("mini_slot"));for(int n=0;n<30000&&SaveBusy();++n){static u32 px[64*64];static GameOffscreenBuffer buf={px,64,64,64*4};MagServiceSave(&buf);Sleep(1);}
     CHECK(!MagSaveError()[0]&&MiniActive()&&MiniCurrent()==0&&ItemCount(coin)==b2&&Key(KEY_E)&&!MiniActive());DeleteFileW(slot);}
    EdStop();
    // project_check: bilinmeyen olay turu ve custom'siz event hata.
    {wchar_t path[1024];CHECK(MagEditorAssetPath("minis/puzzle.mag",path,1024)&&EdWriteText(path,"MAG_MINI 1\ntype lock\nevent PuzzleStep\n"));}
    ed.links_stale=true;EdRefreshLinks();{bool found=false;for(int i=0;i<ed_problem_count;++i)found=found||(ed_problems[i].error&&strstr(ed_problems[i].text,"event IS ONLY"));CHECK(found);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; chase from data (trigger, escape area, done event), hiding blinds and freezes, escape after 3 s hidden, caught by reach and when hiding in sight, timeout and room change escape; custom mini game runs its own function, fail/cancel/done events, won game locked, save during it loads back into it.\n",checks);
    return 0;
}
