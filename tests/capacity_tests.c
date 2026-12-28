// Asama 22.2b: kapasiteler project.mag'den, bellek arenadan, asim acik hata. Varsayilan proje 128 nesnede dolar ve hata kanalina
// KAPASITE yazar; "capacity props 300" ile diziler arenadan buyur, 290 nesne ve 100 dusman sigar, 40 esya yuklenir; ozel
// kapasiteyle kayit ve yukleme calisir (tutamaclar gecerli); gecersiz kapasite satiri reddedilir; varsayilana donunce statik
// diziler geri gelir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSaveError(),mag_capacity_error,MagProjectError());return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static int Pump(void){int n=0;for(;n<30000&&SaveBusy();++n){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static int Props(int n){int made=0;for(int i=0;i<n;++i){f32 x=(f32)(600+(i%40)*24),y=(f32)(60+(i/40)*24);if(Prop(x,y,10,10)>=0)++made;else break;}return made;}
static bool Folder(const wchar_t* name,wchar_t* folder,wchar_t* manifest){wchar_t base[1024];if(!GetTempPathW(1024,base))return false;swprintf_s(folder,1100,L"%ls%ls-%lu",base,name,GetCurrentProcessId());
    wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);
    if(!EdNewProject(folder,false))return false;swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);return EdOpenProject(manifest);}
static void RemoveFolder(const wchar_t* folder){wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
int main(void){
    int checks=0;wchar_t folder[1100],manifest[1200],big[1100],big_manifest[1200];
    // Varsayilan: 128 nesne; 129. acik hata.
    CHECK(Folder(L"mag-cap-default",folder,manifest));int room=EdFindAsset("@room.start");CHECK(room>=0&&EdOpenRoom(room)&&EdPlay(1280,720));
    CHECK(mag_cap.props==MAG_PROP_DEFAULT&&mag_props==mag_props_fixed);
    int base=mag_prop_count;CHECK(Props(400)==MAG_PROP_DEFAULT-base&&mag_prop_count==MAG_PROP_DEFAULT);
    CHECK(strstr(mag_capacity_error,"CAPACITY props 128 FULL")&&strstr(mag_capacity_error,"capacity props N"));
    CHECK(Engine_Step(NULL));CHECK(strstr(Error(),"KAPASITE")!=NULL);
    EdStop();
    // Ozel kapasite: project.mag satirlari; 40 esya.
    CHECK(Folder(L"mag-cap-big",big,big_manifest));
    CHECK(EdProjectAppend("capacity props 300")&&EdProjectAppend("capacity enemies 100")&&EdProjectAppend("capacity items 40")&&EdProjectAppend("capacity sounds 40")&&EdProjectAppend("capacity actions 20"));
    for(int i=0;i<40;++i){char name[16];sprintf_s(name,sizeof(name),"thing%d",i);CHECK(EdNewContent(MAG_CONTENT_ITEM,name)>=0);}
    {wchar_t path[1024];int code=EdFindAsset("@script.main");CHECK(code>=0&&MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,"void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); }\n"));}
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    room=EdFindAsset("@room.start");CHECK(room>=0&&EdOpenRoom(room)&&EdPlay(1280,720));
    CHECK(mag_cap.props==300&&mag_cap.enemies==100&&mag_cap.items==40&&mag_cap.sounds==40&&mag_cap.actions==20&&mag_props!=mag_props_fixed&&mag_items!=mag_items_fixed);
    CHECK(mag_item_count==40&&AddItem(39,3)&&ItemCount(39)==3&&!AddItem(40,1));
    int enemies=0;for(int i=0;i<40;++i){f32 x=(f32)(80+(i%10)*40),y=(f32)(560+(i/10)*30);if(Enemy(x,y)>=0)++enemies;}CHECK(enemies>MAG_ENEMY_DEFAULT&&mag_enemy_count==enemies);
    base=mag_prop_count;CHECK(Props(200)==200&&mag_prop_count==base+200&&!mag_capacity_error[0]);
    int last=-1;for(int i=mag_prop_count-1;i>=0&&last<0;--i)if(mag_objects[i].active)last=mag_objects[i].handle;CHECK(last>=0&&Exists(last));
    // Ozel kapasiteyle kayit ve yukleme.
    wchar_t slot[1024];CHECK(MagArchivePath(slot,"cap"));DeleteFileW(slot);
    CHECK(Engine_Step(NULL)&&SaveGame("cap")&&Pump());int saved_count=mag_prop_count;
    CHECK(Remove(last)&&Engine_Step(NULL)&&!Exists(last)&&AddItem(39,1)&&ItemCount(39)==4);
    CHECK(LoadGame("cap")&&Pump());CHECK(mag_prop_count==saved_count&&Exists(last)&&ItemCount(39)==3&&mag_cap.props==300);
    EdStop();DeleteFileW(slot);
    // Gecersiz kapasite satirlari: project_check ve Project reddeder.
    {static MagProject p;char text[256];strcpy_s(text,sizeof(text),"MAG_PROJECT 1\ncapacity props 20000\nroom room.a rooms/a.mag\n");CHECK(!MagParseProject(text,&p)&&strstr(MagProjectError(),"capacity props must be 16..16384"));
     strcpy_s(text,sizeof(text),"MAG_PROJECT 1\ncapacity props 100\ncapacity enemies 200\nroom room.a rooms/a.mag\n");CHECK(!MagParseProject(text,&p)&&strstr(MagProjectError(),"enemies cannot exceed"));
     strcpy_s(text,sizeof(text),"MAG_PROJECT 1\ncapacity rooms 10\nroom room.a rooms/a.mag\n");CHECK(!MagParseProject(text,&p)&&strstr(MagProjectError(),"capacity props|enemies|items|sounds|actions N"));}
    // Varsayilana donus: statik diziler.
    CHECK(EdOpenProject(manifest));room=EdFindAsset("@room.start");CHECK(room>=0&&EdOpenRoom(room)&&EdPlay(1280,720));
    CHECK(mag_cap.props==MAG_PROP_DEFAULT&&mag_cap.items==MAG_ITEM_DEFAULT&&mag_props==mag_props_fixed&&mag_items==mag_items_fixed&&mag_state_regions[0].address!=NULL);
    EdStop();RemoveFolder(folder);RemoveFolder(big);
    printf("PASS: %d checks; default 128 objects then an explicit CAPACITY error, project capacity 300 props / 100 enemies / 40 items from the arena, save and load with that capacity, invalid capacity lines rejected, back to the static default arrays.\n",checks);
    return 0;
}
