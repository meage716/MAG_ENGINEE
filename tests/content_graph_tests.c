// Asama 18.1: icerik grafigi ve anahtar-kilit / takilma analizi (tools/content_graph.c), kapida "lock @item.x".
// Bilerek bozulmus ornekler otomatik bulunur ve her bulgu kaynak satirini gosterir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteText(const wchar_t* path,const char* text){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static wchar_t root[1100],data[1200],rooms[1300],items[1300];
static bool WriteRoom(const char* name,const char* text){wchar_t path[1400];swprintf_s(path,1400,L"%ls\\%hs.mag",rooms,name);return WriteText(path,text);}
static MagContentGraph graph;
static int Analyze(void){MagGraphFree(&graph);MagDataSession(false);mag_project=ed.project;return MagBuildContentGraph(&graph);}
static const MagGraphFinding* Found(const char* text){for(int i=0;i<graph.finding_count;++i)if(strstr(graph.findings[i].text,text))return &graph.findings[i];return NULL;}
int main(void){
    int checks=0;wchar_t base[1024],path[1400];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1100,L"%lsmag-graph-%lu",base,GetCurrentProcessId());swprintf_s(data,1200,L"%ls\\data",root);swprintf_s(rooms,1300,L"%ls\\rooms",data);swprintf_s(items,1300,L"%ls\\items",data);
    CHECK(CreateDirectoryW(root,NULL)&&CreateDirectoryW(data,NULL)&&CreateDirectoryW(rooms,NULL)&&CreateDirectoryW(items,NULL));
    swprintf_s(path,1400,L"%ls\\project.mag",data);
    CHECK(WriteText(path,"MAG_PROJECT 1\nroom room.a rooms/a.mag\nroom room.b rooms/b.mag\nroom room.c rooms/c.mag\nitem item.brass items/brass.mag\nitem item.gem items/gem.mag\nscript script.main main.magc\ndialogue dialogue.npc npc.mag\n"));
    swprintf_s(path,1400,L"%ls\\brass.mag",items);CHECK(WriteText(path,"MAG_ITEM 1\nname PIRINC ANAHTAR\ngroup key\ndescription KAPIYI ACAR\n"));
    swprintf_s(path,1400,L"%ls\\gem.mag",items);CHECK(WriteText(path,"MAG_ITEM 1\nname TAS\ngroup quest\ndescription PARLAK\n"));
    swprintf_s(path,1400,L"%ls\\npc.mag",data);CHECK(WriteText(path,"MAG_DIALOGUE 1\nid|0\nentry|a\nnode|a|end|Al.\ndo|a|give|@item.brass|1\n"));
    swprintf_s(path,1400,L"%ls\\main.magc",data);
    CHECK(WriteText(path,"event GiveKey() { AddItem(ITEM_BRASS, 1); }\nevent GiveGem() { AddItem(ITEM_GEM, 1); }\nevent OpenVault() { if (SpendItem(ITEM_GEM, 1)) { Go(Self()); } }\n"
                         "event Stuck() { Say(\"HAYIR\"); }\nvoid Start() { Room(ROOM_A); }\nvoid Game() { PlayerControl(); }\n"));
    // 1. Dogru kurulum: anahtar kilidin onunde (a), kapi lock ile; c'ye kapi yok (uyari, hata degil).
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop chest 300 300 60 24 AABBCC\non chest use GiveKey\ndoor right 300 @room.b lock @item.brass\n"));
    CHECK(WriteRoom("b","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\ndoor left 300 @room.a\n"));
    CHECK(WriteRoom("c","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\n"));
    swprintf_s(path,1400,L"%ls\\project.mag",data);CHECK(EdOpenProject(path)&&EdOpenRoom(0));
    CHECK(Analyze()==0&&graph.room_count==3&&graph.door_count==2&&graph.start==0&&graph.reached[1]&&graph.warnings==1&&Found("room @room.c is not reachable"));
    CHECK(graph.source_count==1&&graph.sources[0].room==0&&!strcmp(graph.events[0].name,"GiveKey"));
    // 2. Takilma: anahtar yalniz kilitli odada (b). Bulgu kapinin satirini ve anahtarin yerini gosterir.
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\ndoor right 300 @room.b lock @item.brass\n"));
    CHECK(WriteRoom("b","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop chest 300 300 60 24 AABBCC\non chest use GiveKey\ndoor left 300 @room.a\n"));
    CHECK(Analyze()==1);{const MagGraphFinding* f=Found("softlock: key @item.brass");CHECK(f&&f->error&&f->line==4&&!strcmp(f->file,"rooms/a.mag")&&strstr(f->text,"only in @room.b (rooms/b.mag:5 chest use -> GiveKey)")&&wcsstr(f->path,L"a.mag"));}
    // 3. Kod kilidi: kapinin use olayi tas ister (SpendItem), tas hicbir yerde verilmiyor (GiveGem bagli degil).
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop chest 300 300 60 24 AABBCC\non chest use GiveKey\ndoor right 300 @room.b lock @item.brass\ndoor bottom 400 @room.c use OpenVault\n"));
    CHECK(Analyze()==1&&Found("door to @room.c needs @item.gem, but no event gives it")&&!Found("softlock"));
    // Tas c'nin icinde: yine takilma; bagli olay kapi olayiyla da verilebilir (on, area, mini, door use).
    CHECK(WriteRoom("c","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\narea vault 100 100 100 100 enter GiveGem\n"));
    CHECK(Analyze()==1&&Found("softlock: key @item.gem for the door to @room.c is only in @room.c"));
    // Tas b'de: b anahtarla acilir, oradan tas -> c acilir. Hata yok.
    CHECK(WriteRoom("b","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\narea shelf 100 100 100 100 enter GiveGem\ndoor left 300 @room.a\n"));
    CHECK(Analyze()==0&&graph.reached[2]&&graph.warnings==0);
    // 4. Go cagirmayan kapi olayi: kapi hic acilmaz (uyari).
    CHECK(WriteRoom("b","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\ndoor left 300 @room.a\n"));
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop chest 300 300 60 24 AABBCC\non chest use GiveKey\ndoor right 300 @room.b use Stuck\n"));
    CHECK(Analyze()==0&&Found("event Stuck never calls Go"));
    // 4b. Konusma verir: odadaki talk kaydinin diyalogu anahtari dugum etkisiyle (do|..|give) verir; takilma yok.
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop npc 300 300 60 24 AABBCC\ntalk npc @dialogue.npc\ndoor right 300 @room.b lock @item.brass\n"));
    CHECK(Analyze()==0&&!Found("softlock")&&!Found("no event gives"));
    {bool seen=false;for(int i=0;i<graph.source_count;++i)seen|=graph.sources[i].room==0&&strstr(graph.sources[i].via,"talk npc -> dialogue.npc")!=NULL;CHECK(seen);}
    // 5. Motor: lock'lu kapi anahtarsiz gecilmez ("KILITLI"), anahtarla gecer; anahtar harcanmaz.
    CHECK(WriteRoom("a","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop chest 300 300 60 24 AABBCC\non chest use GiveKey\ndoor right 300 @room.b lock @item.brass\n"));
    CHECK(EdOpenRoom(0));EdStructureRefresh();CHECK(ed_door_count==1&&!strcmp(ed_doors[0].lock,"@item.brass"));
    {EdDoor d=ed_doors[0];strcpy_s(d.lock,64,"@room.b");CHECK(!EdSetDoor(0,&d)&&strstr(ed.error,"kilidi"));strcpy_s(d.lock,64,"@item.gem");CHECK(EdSetDoor(0,&d)&&strstr(ed.extras,"lock @item.gem"));CHECK(EdUndo());}
    CHECK(EdPlay(800,600)&&Here()==EdRoomHandle(0)&&!Error()[0]);
    {GameInput input={0};CHECK(Place(PLAYER,730,280));input.e.pressed=true;CHECK(Engine_Step(&input));for(int i=0;i<20;++i)CHECK(Engine_Step(NULL));CHECK(Here()==EdRoomHandle(0)&&Talking());
     CHECK(Engine_Step(&input));CHECK(!Talking()&&AddItem(0,1));CHECK(Engine_Step(&input));for(int i=0;i<40;++i)CHECK(Engine_Step(NULL));CHECK(Here()==EdRoomHandle(1)&&ItemCount(0)==1);}
    EdStop();MagGraphFree(&graph);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;CHECK(!SHFileOperationW(&op));}
    printf("PASS: %d checks; content graph: reachability, softlock key behind its own lock, missing key, door event without Go, key from a dialogue, unreachable room, door lock in the engine.\n",checks);return 0;
}
