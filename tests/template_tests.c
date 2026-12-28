// Asama 21.5 kabul: sablonlar editorde, kod kopyalamadan yeni varyant. Varyant "extends" ile tabandan alan devralir, yalniz
// farkini yazar; sahnede sablondan yerlestirilen nesneye ozel fark (alan=deger) eklenir. Taban degisince farki olmayan alanlar
// yeni degeri alir, varyantin ve nesnenin farklari korunur. Farki kaldirmak alani yeniden tabana baglar. Dongu, bilinmeyen alan
// ve kind farki reddedilir; project_check bozuk farki bildirir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagEventError());return 1;}}while(0)
static const EdTplField* Field(const EdTplView* v,const char* key){for(int i=0;i<v->count;++i)if(!strcmp(v->f[i].key,key))return &v->f[i];return NULL;}
static bool Has(const EdTplView* v,const char* key,const char* value,int origin,const char* from){const EdTplField* f=Field(v,key);return f&&!strcmp(f->value,value)&&f->origin==origin&&(!from||!strcmp(f->from,from));}
static bool Stats(const char* name,f32 health,f32 damage){int o=Find(name);return o>=0&&Get(o,MAX_HEALTH)==health&&Get(o,DAMAGE)==damage;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-template-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    int room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(room>=0&&code>=0);
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,"void Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));}
    // Taban ve varyant: varyant yalniz extends ile baslar, butun alanlar tabandan; bir alan varyantta degisir.
    int guard=EdAddContent(MAG_CONTENT_TEMPLATE,"guard","MAG_TEMPLATE 1\nkind enemy\nmax_health 60\ndamage 10\nguard 120\n");CHECK(guard>=0);
    int captain=EdNewVariant(guard,"captain");CHECK(captain>=0);
    static EdTplView v;CHECK(EdTemplateView("@template.captain",NULL,&v)&&v.count==4&&!strcmp(v.base,"@template.guard"));
    CHECK(Has(&v,"max_health","60",1,"@template.guard")&&Has(&v,"guard","120",1,"@template.guard"));
    CHECK(EdTemplateSet(captain,"max_health","150"));CHECK(EdTemplateView("@template.captain",NULL,&v)&&Has(&v,"max_health","150",0,NULL)&&Has(&v,"damage","10",1,"@template.guard"));
    {wchar_t path[1024];static char text[4096];CHECK(MagEditorAssetPath(ed.project.entries[captain].file,path,1024)&&EdRead(path,text,sizeof(text)));CHECK(strstr(text,"extends @template.guard")&&strstr(text,"max_health 150")&&!strstr(text,"damage")&&!strstr(text,"kind"));} // kod kopyalanmadi
    // Davranis tek alan: patrol, guard satirinin yerine gecer.
    {char out[256];CHECK(EdTplSetText("MAG_TEMPLATE 1\nguard 120\n# not\n","patrol","40 0",out,sizeof(out))&&!strcmp(out,"MAG_TEMPLATE 1\npatrol 40 0\n# not\n"));}
    // Reddedilenler: dongu, kendi kendini genisletme, bilinmeyen alan, bozuk deger.
    CHECK(!EdTemplateSet(guard,"extends","@template.captain")&&strstr(ed.error,"loop"));
    CHECK(!EdTemplateSet(guard,"extends","@template.guard"));
    CHECK(!EdTemplateSet(captain,"speeed","3")&&!EdTemplateSet(captain,"damage","cok"));
    CHECK(EdTemplateView("@template.guard",NULL,&v)&&!v.base[0]);                                                          // dosya bozulmadi
    // Sahne: sablondan yerlestir (ad sablondan), nesneye ozel fark.
    CHECK(EdOpenRoom(room));
    int a=EdPlaceSpawn(guard,400,300),b=EdPlaceSpawn(captain,800,300),c=EdPlaceSpawn(guard,1200,300);CHECK(a==0&&b==1&&c==2);
    CHECK(!strcmp(ed_spawns[0].name,"guard")&&!strcmp(ed_spawns[1].name,"captain")&&!strcmp(ed_spawns[2].name,"guard2")&&ed_spawns[2].resolved&&ed_spawns[2].kind==1);
    CHECK(EdSpawnOverride(c,"max_health","80")&&EdSpawnOverride(c,"patrol","40 0"));
    CHECK(!EdSpawnOverride(c,"kind","area")&&!EdSpawnOverride(c,"max_health","abc")&&!EdSpawnOverride(c,"extends","@template.captain"));
    CHECK(strstr(ed.extras,"spawn guard2 1200 300 @template.guard max_health=80 patrol=40,0"));
    CHECK(EdSpawnView(c,&v)&&Has(&v,"max_health","80",2,"guard2")&&Has(&v,"patrol","40 0",2,"guard2")&&Field(&v,"guard")==NULL&&Has(&v,"damage","10",1,"@template.guard"));
    {static char rows[48][160];int n=EdSpawnFieldRows(c,rows,48);bool own=false;for(int i=0;i<n;++i)own=own||(strstr(rows[i],"max_health = 80")&&strstr(rows[i],"bu nesne"));CHECK(own);}
    // Ada bagli kayitlar: olay baglanir, ad degisince kayit da tasinir; geri al eski hali getirir; silme kaydi da goturur.
    CHECK(EdSetLink("guard2","death","GuardDown")&&strstr(ed.extras,"on guard2 death GuardDown"));
    {EdSpawn s=ed_spawns[c];strcpy_s(s.name,32,"sentry");CHECK(EdSetSpawn(c,&s)&&strstr(ed.extras,"on sentry death GuardDown")&&!strstr(ed.extras,"guard2"));}
    CHECK(EdUndo()&&strstr(ed.extras,"on guard2 death GuardDown"));EdStructureRefresh();
    {EdSpawn s=ed_spawns[c];strcpy_s(s.name,32,"captain");CHECK(!EdSetSpawn(c,&s));}                                    // ad tekil
    CHECK(EdPlaceSpawn(guard,10,10)==3);EdPick(ED_PICK_SPAWN,3);CHECK(EdDeleteStructure()&&ed_spawn_count==3);
    EdPick(ED_PICK_SPAWN,0);{EdSpawn moved=EdSpawnAt(&ed_spawns[0],500.4f,317.0f,16);CHECK(moved.x==496&&moved.y==320&&EdSetSpawn(0,&moved));}
    CHECK(EdSave());
    // Taban degisir: hasar ve can; farki olmayan alanlar yeni degeri alir, farklar korunur.
    CHECK(EdTemplateSet(guard,"damage","12")&&EdTemplateSet(guard,"max_health","70"));
    CHECK(EdPlay(1280,720));CHECK(Stats("guard",70,12)&&Stats("captain",150,12)&&Stats("guard2",80,12));EdStop();
    // Farki kaldir: alan yeniden tabandan gelir.
    CHECK(EdTemplateSet(captain,"max_health","")&&EdSpawnOverride(c,"max_health","")&&EdSave());
    CHECK(EdTemplateView("@template.captain",NULL,&v)&&Has(&v,"max_health","70",1,"@template.guard"));
    CHECK(EdPlay(1280,720));CHECK(Stats("captain",70,12)&&Stats("guard2",70,12));EdStop();
    // project_check: bozuk nesne farki hata olarak bildirilir.
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"spawn broken 300 600 @template.guard damage=cok\n");CHECK(EdWriteText(path,text));}
    ed.links_stale=true;EdRefreshLinks();{bool found=false;for(int i=0;i<ed_problem_count;++i)found=found||(ed_problems[i].error&&strstr(ed_problems[i].text,"spawn broken"));CHECK(found);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; variant without copying code (extends + own field), placement from template with per-object differences, base change keeps variant and object differences, reset re-inherits, loops and bad fields rejected.\n",checks);
    return 0;
}
