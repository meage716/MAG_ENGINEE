// Asama 17.3-17.5: oda yapisi sahnede ve katmanlar. Kapi, alan, duvar ve baslik editor modelinden kurulur, denetlenir,
// tek geri alma adimiyla yazilir, kaydedilip yeniden acilir ve gercek Oynat'ta motor ayni odayi kurar.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteFixture(const wchar_t* path,const char* text){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static wchar_t root[1024],data[1100],manifest[1200],room_a[1200],room_b[1200],script[1200];
int main(void){
    int checks=0;wchar_t base[1024];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1024,L"%lsmag-structure-%lu",base,GetCurrentProcessId());swprintf_s(data,1100,L"%ls\\data",root);CHECK(CreateDirectoryW(root,NULL)&&CreateDirectoryW(data,NULL));
    swprintf_s(manifest,1200,L"%ls\\project.mag",data);swprintf_s(room_a,1200,L"%ls\\a.mag",data);swprintf_s(room_b,1200,L"%ls\\b.mag",data);swprintf_s(script,1200,L"%ls\\main.magc",data);
    CHECK(WriteFixture(manifest,"MAG_PROJECT 1\nroom room.a a.mag\nroom room.b b.mag\nscript script.main main.magc\n"));
    CHECK(WriteFixture(room_a,"MAG_LAYOUT 1\nroom 800 600 223344 100 300\nprop desk 300 300 80 24 AABBCC\n"));
    CHECK(WriteFixture(room_b,"MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\n"));
    CHECK(WriteFixture(script,"event Hello() { Say(\"HI\"); }\nvoid Start() { Room(ROOM_A); }\n"));
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(0)&&!EdWallsOn());
    // Kapi ekle: duvar ayni adimda acilir; varsayilan sag kenar ortasi, hedef diger oda.
    CHECK(EdAddDoor()==0&&EdWallsOn()&&ed.pick_kind==ED_PICK_DOOR&&ed.selected<0);
    CHECK(ed_doors[0].side==1&&ed_doors[0].offset==300&&!strcmp(ed_doors[0].target,"@room.b")&&strstr(ed.extras,"walls\ndoor right 300 @room.b\n"));
    CHECK(EdUndo()&&!EdWallsOn()&&!strstr(ed.extras,"door"));CHECK(EdRedo()&&EdWallsOn());EdStructureRefresh();CHECK(ed_door_count==1);
    // Kapi alanlari: konum kenar sinirinda, hedef proje odasi, olay adi.
    EdDoor door=ed_doors[0];door.offset=50;CHECK(!EdSetDoor(0,&door)&&strstr(ed.error,"Kapının yeri"));
    door.side=3;door.offset=400;strcpy_s(door.use,64,"OpenDoor");CHECK(EdSetDoor(0,&door)&&strstr(ed.extras,"door bottom 400 @room.b use OpenDoor"));
    strcpy_s(door.target,64,"@room.zzz");CHECK(!EdSetDoor(0,&door)&&strstr(ed.error,"hedefi"));
    CHECK(!EdSetWalls(false)&&strstr(ed.error,"duvar")&&EdWallsOn());
    {MagLayout next=ed.doc;next.width=480;CHECK(!EdCommit(&next)&&strstr(ed.error,"Kapının yeri")&&ed.doc.width==800);}
    // Alan: ad benzersiz (nesnelerle de), oda icinde; ad degisince on/set kayitlari da tasinir.
    CHECK(EdAddArea("desk")<0&&strstr(ed.error,"nesne"));CHECK(EdAddArea("zone")==0&&strstr(ed.extras,"area zone 320 240 160 120")&&EdAddArea("zone")<0);
    EdArea zone=ed_areas[0];zone.x=700;CHECK(!EdSetArea(0,&zone)&&strstr(ed.error,"içinde"));
    zone.x=100;zone.y=100;strcpy_s(zone.enter,64,"Hello");CHECK(EdSetArea(0,&zone)&&strstr(ed.extras,"area zone 100 100 160 120 enter Hello"));
    {char next[4096];sprintf_s(next,sizeof(next),"%son zone exit Hello\n",ed.extras);CHECK(EdCommitExtras(next));}
    strcpy_s(zone.name,32,"hall_zone");CHECK(EdSetArea(0,&zone)&&strstr(ed.extras,"on hall_zone exit Hello")&&!strstr(ed.extras,"on zone "));
    CHECK(!EdStructureEvent(ed_areas[0].row,"use","Hello")&&EdStructureEvent(ed_areas[0].row,"exit","Hello")&&strstr(ed.extras,"enter Hello exit Hello"));
    CHECK(EdStructureEvent(ed_doors[0].row,"use","")&&strstr(ed.extras,"door bottom 400 @room.b\n"));
    // Baslik ayni kayit metninde; en fazla 48 bayt.
    {char next[4096];CHECK(EdTitleText("ODA A",next,sizeof(next))&&EdCommitExtras(next));char title[64];EdTitle(title,sizeof(title));CHECK(!strcmp(title,"ODA A"));
     CHECK(!EdTitleText("0123456789012345678901234567890123456789012345678",next,sizeof(next)));}
    // Yeni nesne adi alan adlariyla da cakismaz.
    CHECK(EdAddArea("object_1")==1);CHECK(EdAdd(false)&&!strcmp(ed.doc.props[ed.doc.count-1].name,"object_2"));
    // Sahnede tiklama ve surukleme hesaplari.
    CHECK(EdHitDoor(400,590)==0&&EdHitDoor(10,10)<0&&EdHitArea(110,110)==0&&EdHitArea(330,250)==1);
    {EdDoor d=EdDoorAt(&ed_doors[0],790,300,16);CHECK(d.side==1&&d.offset==304);d=EdDoorAt(&ed_doors[0],3,5,16);CHECK(d.side==0&&d.offset==92);
     EdArea a=EdAreaAt(&ed_areas[0],790,590,16);CHECK(a.x==640&&a.y==480);}
    // Katmanlar (17.5): secili grup arka/on; kayit "layer ad back|front", normal kaydi siler; tek geri alma adimi.
    EdSelect(0);CHECK(EdSetLayer(-1)&&strstr(ed.extras,"layer desk back\n")&&EdLayerOf(ed.extras,"desk")==-1);
    CHECK(EdUndo()&&EdLayerOf(ed.extras,"desk")==0);CHECK(EdRedo()&&EdLayerOf(ed.extras,"desk")==-1);
    EdSelect(0);CHECK(EdSetLayer(1)&&strstr(ed.extras,"layer desk front\n")&&!strstr(ed.extras,"layer desk back"));
    EdSelect(0);CHECK(EdSetLayer(0)&&!strstr(ed.extras,"layer desk"));EdSelect(0);CHECK(EdSetLayer(-1));
    {char next[4096];sprintf_s(next,sizeof(next),"%slayer ghost back\n",ed.extras);CHECK(!EdCommitExtras(next)&&strstr(ed.error,"ghost"));
     sprintf_s(next,sizeof(next),"%slayer object_2 up\n",ed.extras);CHECK(!EdCommitExtras(next)&&strstr(ed.error,"back|normal|front"));}
    // Gizli ya da kilitli katman sahnede secilmez (editor gorunumu, belge degismez).
    CHECK(EdHit(310,310)==0);ed_layer_lock[0]=true;CHECK(EdHit(310,310)<0&&EdMarkRect(0,0,800,600,false)==1);ed_layer_lock[0]=false;
    ed_layer_hide[0]=true;CHECK(EdHit(310,310)<0);ed_layer_hide[0]=false;CHECK(EdHit(310,310)==0);
    // Kopya katmani tasir; silinen nesnenin on/layer kayitlari da gider.
    EdSelect(0);CHECK(EdAdd(true)&&EdLayerOf(ed.extras,ed.doc.props[ed.doc.count-1].name)==-1);
    {char copy_name[32],next[4096];strcpy_s(copy_name,32,ed.doc.props[ed.doc.count-1].name);sprintf_s(next,sizeof(next),"%son %s use Hello\n",ed.extras,copy_name);CHECK(EdCommitExtras(next));
     EdSelect(ed.doc.count-1);CHECK(EdDelete()&&!strstr(ed.extras,copy_name)&&strstr(ed.extras,"layer desk back"));}
    {char next[4096];sprintf_s(next,sizeof(next),"%son ghost use Hello\n",ed.extras);CHECK(!EdCommitExtras(next)&&strstr(ed.error,"bu odada yok"));}
    // Alan silinince ona bagli on kaydi da gider.
    EdPick(ED_PICK_AREA,0);CHECK(EdDeleteStructure()&&!strstr(ed.extras,"hall_zone")&&ed.pick_kind==ED_PICK_NONE);EdStructureRefresh();CHECK(ed_area_count==1);
    // Kaydet -> yeniden ac: yapi ayni; Oynat'ta motor kapiyi ve alani kurar.
    CHECK(EdSave());CHECK(EdOpenRoom(0));EdStructureRefresh();CHECK(ed_door_count==1&&ed_doors[0].side==3&&ed_area_count==1&&!strcmp(ed_areas[0].name,"object_1"));
    {char title[64];EdTitle(title,sizeof(title));CHECK(!strcmp(title,"ODA A"));}
    CHECK(EdPlay(800,600));CHECK(Here()==EdRoomHandle(0)&&Find("object_1")>=0&&!Error()[0]);
    {int doors=0;for(int i=0;i<MAG_PROP_LIMIT;++i)doors+=mag_doors[i].active;CHECK(doors==1);}
    // Motor: layer kaydi LAYER ozelligi olur; cizim sirasi once katman, sonra ayak cizgisi.
    {int desk=Find("desk"),order[MAG_PROP_MAX];CHECK(desk>=0&&Get(desk,LAYER)==-1);MagPropDrawOrder(order);CHECK(order[0]==MagObjectIndex(desk));
     CHECK(!Set(desk,LAYER,2)&&Set(desk,LAYER,1)&&Get(desk,LAYER)==1);MagPropDrawOrder(order);CHECK(order[mag_prop_count-1]==MagObjectIndex(desk));}
    EdStop();
    // Kodsuz oda onizlemesi de katmani uygular.
    ed.entry=ED_ENTRY_PREVIEW;CHECK(EdPlay(800,600)&&Get(Find("desk"),LAYER)==-1);EdStop();ed.entry=ED_ENTRY_SCRIPT;
    // Depodaki b??t??n odalar yeni denetimden gecer (eski veriler reddedilmez).
    CHECK(DeleteFileW(room_a)&&DeleteFileW(room_b)&&DeleteFileW(script)&&DeleteFileW(manifest)&&RemoveDirectoryW(data)&&RemoveDirectoryW(root));
    CHECK(EdOpenProject(L"data/project.mag"));for(int i=0;i<ed.project.count;++i)if(ed.project.entries[i].type==MAG_CONTENT_ROOM){CHECK(EdOpenRoom(i));CHECK(EdStructureCheck(&ed.doc,ed.extras));}
    printf("PASS: %d checks; doors, areas, walls and title in the editor: validation, undo, rename, delete, hit/drag, save/reopen, Play and layers.\n",checks);return 0;
}
