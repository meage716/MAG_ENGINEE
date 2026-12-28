// Asama 17: editorde gercek Oynat (script.main), duraklat-tasi-kaynaga yaz, nesne-kod baglantilari,
// koda git tablosu, koddan nesneye, kopuk baglanti ve yeniden adlandirma; C girisi (DLL) adres tasima,
// coklu secim, hizalama, nesneden sablon ve yeni karakter.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteFixture(const wchar_t* path,const char* text){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
// Anlik yeniden yuklemede eski ve yeni DLL fonksiyonlarini temsil eder.
static void OldTick(void){}
static void NewTick(void){}
static wchar_t root[1024],data[1100],src[1100],game[1100],manifest[1200],room_a[1200],room_b[1200],script[1200],code[1200];
int main(void){
    int checks=0;wchar_t base[1024];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1024,L"%lsmag-links-%lu",base,GetCurrentProcessId());swprintf_s(data,1100,L"%ls\\data",root);swprintf_s(src,1100,L"%ls\\src",root);swprintf_s(game,1100,L"%ls\\src\\game",root);
    CHECK(CreateDirectoryW(root,NULL)&&CreateDirectoryW(data,NULL)&&CreateDirectoryW(src,NULL)&&CreateDirectoryW(game,NULL));
    swprintf_s(manifest,1200,L"%ls\\project.mag",data);swprintf_s(room_a,1200,L"%ls\\a.mag",data);swprintf_s(room_b,1200,L"%ls\\b.mag",data);swprintf_s(script,1200,L"%ls\\main.magc",data);swprintf_s(code,1200,L"%ls\\main_game.c",game);
    CHECK(WriteFixture(manifest,"MAG_PROJECT 1\nroom room.a a.mag\nroom room.b b.mag\nscript script.main main.magc\n"));
    CHECK(WriteFixture(room_a,"MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop desk 300 300 80 24 AABBCC\ndoor right 300 @room.b use ExitDoor\non desk use ReadDesk # masa\n"));
    CHECK(WriteFixture(room_b,"MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\nprop crate 400 300 40 24 AABBCC\non crate use ReadDesk\n"));
    CHECK(WriteFixture(script,"int opened;\nevent ReadDesk() { Say(\"DESK\"); }\nevent ExitDoor() { opened = opened + 1; Go(Self()); }\nvoid Start() { Room(ROOM_A); }\n"));
    CHECK(WriteFixture(code,"#include \"../engine/mag.h\"\nEVENT(CodeOnly) { }\nROOM(A) { }\n"));
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));
    // Koda git tablosu: C ve .magc tanimlari dosya ve satiriyla.
    EdScanEvents();int read=EdEventIndex("ReadDesk");
    CHECK(read>=0&&ed_events[read].line==2&&wcsstr(ed_events[read].path,L"main.magc")&&EdEventIndex("ExitDoor")>=0);
    CHECK(EdEventIndex("CodeOnly")>=0&&ed_events[EdEventIndex("CodeOnly")].line==2&&EdEventIndex("ROOM_A")>=0&&EdEventIndex("Missing")<0);
    // Nesne paneli baglantilari oda verisinden.
    EdLinksRefresh();CHECK(ed_link_count==2&&EdBrokenLinks()==0&&!strcmp(ed_links[1].target,"desk")&&ed_links[1].editable&&!ed_links[0].editable);
    CHECK(EdSetLink("desk","use","CodeOnly")&&EdDirty()&&ed_link_count==2&&!strcmp(ed_links[1].function,"CodeOnly"));
    CHECK(EdUndo()&&strstr(ed.extras,"on desk use ReadDesk")&&!EdDirty());CHECK(EdRedo()&&strstr(ed.extras,"on desk use CodeOnly"));
    CHECK(EdSetLink("desk","hurt","ReadDesk"));EdLinksRefresh();CHECK(ed_link_count==3);CHECK(EdSetLink("desk","hurt","")&&ed_link_count==2);
    CHECK(!EdSetLink("ghost","use","ReadDesk")&&!EdSetLink("desk","fly","ReadDesk")&&!EdSetLink("desk","use","bad name"));
    CHECK(EdSave()&&!EdDirty());char text[32768];CHECK(EdRead(room_a,text,sizeof(text))&&strstr(text,"on desk use CodeOnly")&&strstr(text,"door right 300 @room.b use ExitDoor"));
    // Koddan nesneye.
    char uses[1024];CHECK(EdEventUses("ReadDesk",uses,sizeof(uses))==1&&strstr(uses,"room.b: crate use"));CHECK(EdEventUses("ExitDoor",uses,sizeof(uses))==1&&strstr(uses,"door right 300"));
    // Kodda ad degisti: baglanti kopuk gorunur, "adi tasi" butun odalari gunceller.
    CHECK(WriteFixture(script,"int opened;\nevent ReadTable() { Say(\"DESK\"); }\nevent ExitDoor() { opened = opened + 1; Go(Self()); }\nvoid Start() { Room(ROOM_A); }\n"));
    EdScanEvents();CHECK(EdOpenRoom(1));EdLinksRefresh();CHECK(EdBrokenLinks()==1);
    CHECK(EdRenameLinks("ReadDesk","ReadTable")==1&&EdBrokenLinks()==0&&ed.asset==1);CHECK(EdRead(room_b,text,sizeof(text))&&strstr(text,"on crate use ReadTable"));
    // Oynat: gercek giris (script.main), duzenlenen odadan, kaydedilmemis belgeyle; dosya degismez.
    CHECK(EdOpenRoom(0)&&EdMove(0,320,300));CHECK(EdPlay(800,600)&&ed.play_entry>=0);
    CHECK(Here()==EdRoomHandle(0));int desk=Find("desk");CHECK(desk>=0&&Get(desk,X)==320);CHECK(EdRead(room_a,text,sizeof(text))&&strstr(text,"prop desk 300 300"));
    // Duraklat, canli tasi, kaynaga yaz (ayri eylem).
    ed.paused=true;CHECK(EdLiveMove(0,360,300)&&Get(desk,X)==360);CHECK(EdLiveHit(370,310)==0&&EdLiveHit(10,10)<0);
    CHECK(EdWriteBack()==1&&ed.doc.props[0].x==360&&ed.playing);CHECK(EdWriteBack()==0);
    // C girisi: eski DLL araligindaki canli adresler ayni adli yeni olaya tasinir; ad yoksa hicbiri degismez.
    {int job=After(1000,OldTick),slot=-1;CHECK(job>=0);for(int i=0;i<MAG_JOB_LIMIT;++i)if(mag_jobs[i].active&&mag_jobs[i].handle==job)slot=i;CHECK(slot>=0);
     MagEventDef old[1]={{"Tick",OldTick}};uintptr_t old_base=(uintptr_t)OldTick;
     CHECK(!EdDllRemap(old_base,1,old,1)&&strstr(ed.error,"Tick")&&mag_jobs[slot].action==OldTick);
     MagRegisterEvent("Tick",NewTick);CHECK(EdDllRemap(old_base,1,old,1)&&mag_jobs[slot].action==NewTick);
     CHECK(EdDllForget((uintptr_t)NewTick,1,NULL,0)==1&&!MagEventByName("Tick")&&Cancel(job));}
    CHECK(!EdDllAvailable()&&!EdDllBuild(true)&&!ed_dll.building);
    // Betik olayi oda verisinden: kapida E -> ExitDoor -> oda B.
    ed.paused=false;CHECK(Place(PLAYER,700,290));GameInput input={0};input.e.pressed=true;CHECK(Engine_Step(&input));
    for(int i=0;i<40;++i)CHECK(Engine_Step(NULL));CHECK(Here()==EdRoomHandle(1)&&mag_script_state.globals[0].n==1);
    EdStop();CHECK(!ed.playing&&!mag_editor_override_name[0]&&ed.doc.props[0].x==360&&EdDirty());
    // Giris betigi hataliysa Oynat acik hata verir.
    CHECK(WriteFixture(script,"void Start() { Unknown(); }\n"));CHECK(!EdPlay(800,600)&&strstr(ed.error,"Script")&&!ed.playing);
    // Giris secimi: C DLL'i yuklu degilse acik hata; yalniz oda onizlemesi betigi calistirmaz.
    ed.entry=ED_ENTRY_C;CHECK(!EdPlay(800,600)&&strstr(ed.error,"DLL")&&!ed.playing);
    ed.entry=ED_ENTRY_PREVIEW;CHECK(EdPlay(800,600)&&ed.play_entry<0&&!ed.play_c);EdStop();ed.entry=ED_ENTRY_SCRIPT;
    // Yeni oda ve esya: dosya olusur, project.mag sonuna eklenir, acik oda korunur.
    ed.doc=ed.saved;strcpy_s(ed.extras,sizeof(ed.extras),ed.saved_extras);CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));
    int cellar=EdNewContent(MAG_CONTENT_ROOM,"cellar");CHECK(cellar==3&&ed.loaded&&!strcmp(ed.file,"a.mag")&&!strcmp(ed.project.entries[cellar].file,"rooms/cellar.mag"));
    CHECK(EdRead(manifest,text,sizeof(text))&&strstr(text,"script script.main main.magc\nroom room.cellar rooms/cellar.mag\n"));
    CHECK(EdOpenRoom(cellar)&&strstr(ed.extras,"title CELLAR")&&ed.doc.width==1600);
    CHECK(EdNewContent(MAG_CONTENT_ROOM,"cellar")<0&&EdNewContent(MAG_CONTENT_ROOM,"Bad Name")<0&&EdNewContent(MAG_CONTENT_SCRIPT,"x")<0);
    int lamp=EdNewContent(MAG_CONTENT_ITEM,"oil_lamp");CHECK(lamp==4&&!strcmp(ed.file,"rooms/cellar.mag"));
    {wchar_t item[1200];swprintf_s(item,1200,L"%ls\\items\\oil_lamp.mag",data);CHECK(EdRead(item,text,sizeof(text)));MagItemData parsed;CHECK(MagParseItem(text,"items/oil_lamp.mag",&parsed)&&!strcmp(parsed.item.name,"Oil lamp"));CHECK(DeleteFileW(item));}
    // Coklu secim, grup tasima/cogaltma/silme ve hizalama; her islem geri al zincirinde tek adim.
    CHECK(EdOpenRoom(cellar)&&EdAdd(false)&&EdAdd(false)&&EdAdd(false)&&ed.doc.count==3);
    CHECK(EdMove(0,100,100)&&EdMove(1,400,200)&&EdMove(2,1000,500));
    EdSelect(0);EdToggleMark(1);EdToggleMark(2);CHECK(EdMarkCount()==3&&ed.selected==2);
    CHECK(EdAlign(0)&&ed.doc.props[1].x==100&&ed.doc.props[2].x==100);CHECK(EdUndo()&&ed.doc.props[2].x==1000&&EdMarkCount()==0);
    CHECK(EdMarkRect(1600,900,0,0,false)==3);CHECK(EdAlign(6)&&ed.doc.props[0].x==100&&ed.doc.props[1].x==550&&ed.doc.props[2].x==1000);
    CHECK(EdAlign(3)&&ed.doc.props[0].y==500&&ed.doc.props[1].y==500);CHECK(EdAlign(4)&&ed.doc.props[0].x==550&&ed.doc.props[2].x==550);
    CHECK(EdMoveGroup(16,-16)&&ed.doc.props[0].x==566&&ed.doc.props[2].y==484);
    CHECK(EdAdd(true)&&ed.doc.count==6&&EdMarkCount()==3&&ed.selected==5&&EdMarked(3)&&!EdMarked(0)&&ed.doc.props[5].x==582);
    CHECK(EdDelete()&&ed.doc.count==3&&ed.selected<0);EdSelect(0);EdToggleMark(0);CHECK(ed.selected<0&&EdMarkCount()==0);
    EdSelect(1);CHECK(!EdAlign(0)&&strstr(ed.error,"Hizala"));EdToggleMark(2);CHECK(!EdAlign(6)&&strstr(ed.error,"Dağıt"));
    // Nesneden sablon ve yeni karakter: dosya + project.mag sonu; motor sablonu ayni olcu ve renkle okur.
    CHECK(EdTemplateFromObject("crate")<0&&strstr(ed.error,"kaydet"));CHECK(EdSave());EdSelect(0);
    int crate=EdTemplateFromObject("crate");CHECK(crate>=0&&ed.project.entries[crate].type==MAG_CONTENT_TEMPLATE&&!strcmp(ed.file,"rooms/cellar.mag"));
    {MagTemplate t={0};CHECK(MagParseTemplate("templates/crate.mag",&t,0)&&t.kind==0&&t.w==64&&t.d==24&&t.set[COLOR]&&t.value[COLOR]==(f32)0xBFA77A);}
    int guard=EdNewContent(MAG_CONTENT_CHARACTER,"guard");CHECK(guard>=0&&!strcmp(ed.project.entries[guard].file,"story/guard.mag"));
    CHECK(EdRead(manifest,text,sizeof(text))&&strstr(text,"template template.crate templates/crate.mag\ncharacter character.guard story/guard.mag\n"));
    {wchar_t f[1200];swprintf_s(f,1200,L"%ls\\story\\guard.mag",data);CHECK(EdRead(f,text,sizeof(text))&&!strcmp(text,"MAG_CHARACTER 1\nname|GUARD\n"));CHECK(DeleteFileW(f));
     swprintf_s(f,1200,L"%ls\\templates\\crate.mag",data);CHECK(DeleteFileW(f));swprintf_s(f,1200,L"%ls\\templates",data);CHECK(RemoveDirectoryW(f));swprintf_s(f,1200,L"%ls\\story",data);CHECK(RemoveDirectoryW(f));}
    {wchar_t f[1200];swprintf_s(f,1200,L"%ls\\rooms\\cellar.mag",data);CHECK(DeleteFileW(f));swprintf_s(f,1200,L"%ls\\rooms",data);CHECK(RemoveDirectoryW(f));swprintf_s(f,1200,L"%ls\\items",data);CHECK(RemoveDirectoryW(f));}
    CHECK(DeleteFileW(room_a)&&DeleteFileW(room_b)&&DeleteFileW(script)&&DeleteFileW(manifest)&&DeleteFileW(code));
    CHECK(RemoveDirectoryW(game)&&RemoveDirectoryW(src)&&RemoveDirectoryW(data)&&RemoveDirectoryW(root));
    printf("PASS: %d checks; real Play from script.main, entry choice, DLL reload remap, pause/move/write back, links, go to code, uses, broken links, rename, multi-select, align, template and character.\n",checks);return 0;
}
