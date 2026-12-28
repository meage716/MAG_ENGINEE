// Asama 25.11 kabul: kodsuz araclar. Kod yazmadan, olay sayfasi ve davranislarla kilitli kapili bir bulmaca kurulur ve
// oynanir: kol cekilince bayrak, sandik bayrak varsa (bir kez) anahtar verir, yoksa "Kilitli" der; kapi anahtarla acilir.
// Kurallar oyunun koduna okunur olay olarak yazilir (derlenir) ve odaya baglanir; elle yazilmis olay korunur ve son kural
// silinince geri baglanir; sira ve silme. Davranis ekle: devriye/bekci/takip (tek), kovalama (tetik alani acilir), saklanma,
// isik; sag tik menusu. Veritabani: hucre yaz (yanlis deger reddedilir), toplu duzenleme, yeni satir. Paket: bagimliliklarla
// disa aktar, baska projeye ice aktar, ayni icerik atlanir, farkli icerik yeni adla. Ekranlar tasmasiz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,lru.status,ldb.status,MagScriptError());return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Has(const wchar_t* path,const char* needle){static char text[262144];return EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static bool HasFile(const char* file,const char* needle){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&Has(path,needle);}
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>6&&r.y>0&&r.y+r.h<=(f32)t.height;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Close(void){for(int i=0;i<40&&Talking();++i)if(!Key(KEY_E))return false;return !Talking();}
static bool Use(const char* name){int o=Find(name);return o>=0&&Place(PLAYER,Get(o,X)+10,Get(o,Y)+70)&&Steps(2)&&Key(KEY_E)&&Steps(2);}
static int RuleOf(const char* object,const char* trigger,int nth){for(int i=0;i<ed_rule_count;++i)if(!strcmp(ed_rules[i].object,object)&&!strcmp(ed_rules[i].trigger,trigger)&&nth--==0)return i;return -1;}
static bool PickChoice(const char* key,int index,int item){ShRect r=ShFieldRect(ShId(key,index));if(r.w<=0)return false;Press(r);if(!shf.popup)return false;
    ShRect row={shf.box.x+ShDp(2),shf.box.y+shf.head+ShDp(2)+(f32)(item-shf.scroll)*ShDp(24),shf.box.w-ShDp(4),ShDp(24)};Press(row);return true;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],script[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-nocode-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));ed_open_dry=true;
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    swprintf_s(script,1200,L"%ls\\data\\main.magc",project);
    // 1) Veritabani: anahtar esyasi ve sablon (kodsuz).
    int key=EdDbNew(ED_DB_ITEMS,"anahtar");CHECK(key>=0&&EdDbSet(key,"name","ANAHTAR")&&EdDbSet(key,"group","key"));
    {char v[64];CHECK(EdDbGet(key,"group",v,sizeof(v))&&!strcmp(v,"key"));CHECK(!EdDbSet(key,"group","yok")&&EdDbGet(key,"group",v,sizeof(v))&&!strcmp(v,"key"));}
    int lamp=EdDbNew(ED_DB_ITEMS,"fener");CHECK(lamp>=0);key=EdFindAsset("@item.anahtar");
    {int both[2]={key,lamp};CHECK(EdDbSetMany(both,2,"description","PARLAK")==2);char v[64];CHECK(EdDbGet(lamp,"description",v,sizeof(v))&&!strcmp(v,"PARLAK"));
     CHECK(EdDbSet(lamp,"description","")&&EdDbGet(lamp,"description",v,sizeof(v))&&!v[0]);}
    int tpl=EdDbNew(ED_DB_TEMPLATES,"bekci");CHECK(tpl>=0&&EdDbSet(tpl,"speed","90")&&!EdDbSet(tpl,"kind","uzayli"));
    int person=EdDbNew(ED_DB_CHARACTERS,"yasli");CHECK(person>=0&&EdDbSet(person,"name","Nermin"));{char v[64];CHECK(EdDbGet(person,"name",v,sizeof(v))&&!strcmp(v,"Nermin"));}
    // 2) Oda: kol, sandik, anahtarli kapi; elle yazilmis bir olay (korunacak).
    int start=EdFindAsset("@room.start");CHECK(start>=0);
    CHECK(Write(ed.project.entries[start].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 450\nprop kol 300 380 60 40 8899AA\nprop sandik 700 380 90 50 AA8855\nprop dolap 1000 380 90 50 557799\n"
                                               "door right 450 @room.second lock @item.anahtar\narea esik 1200 300 200 300\n"));
    CHECK(EdReopenProject(NULL));start=EdFindAsset("@room.start");CHECK(EdOpenRoom(start)&&EdLvRoom(start));
    CHECK(EdSetLink("kol","arrive","KolVar")&&EdLvSave()&&EdGoToEvent("KolVar"));
    // 3) Olay sayfasi.
    CHECK(EdRulesLoad()&&ed_rule_count==0);
    int r1=EdRuleNew("kol","use");CHECK(r1>=0);
    {EdRule* r=&ed_rules[r1];r->acts=2;strcpy_s(r->act[0].text,160,"Bir şey tıkladı.");strcpy_s(r->act[1].kind,12,"set");strcpy_s(r->act[1].arg,64,"kol_cekildi");r->act[1].n=1;CHECK(EdRuleCommit());}
    int r2=EdRuleNew("sandik","use");CHECK(r2>=0);
    {EdRule* r=&ed_rules[r2];r->conds=2;strcpy_s(r->cond[0].kind,12,"flag");strcpy_s(r->cond[0].arg,64,"kol_cekildi");strcpy_s(r->cond[1].kind,12,"once");
     r->acts=2;strcpy_s(r->act[0].kind,12,"give");strcpy_s(r->act[0].arg,64,"@item.anahtar");r->act[0].n=1;strcpy_s(r->act[1].kind,12,"say");strcpy_s(r->act[1].text,160,"İçinde bir \"anahtar\" var; al.");CHECK(EdRuleCommit());}
    int r3=EdRuleNew("sandik","use");CHECK(r3>=0);
    {EdRule* r=&ed_rules[r3];r->conds=1;strcpy_s(r->cond[0].kind,12,"noflag");strcpy_s(r->cond[0].arg,64,"kol_cekildi");strcpy_s(r->act[0].text,160,"Kilitli.");CHECK(EdRuleCommit());}
    // Yanlis basvuru reddedilir, kod degismez.
    {EdRule keep=ed_rules[r2];strcpy_s(ed_rules[r2].act[0].arg,64,"@item.yok");CHECK(!EdRuleCommit()&&!strcmp(ed_rules[r2].act[0].arg,"@item.anahtar"));(void)keep;}
    CHECK(Has(script,"event Kural_start_sandik_use() {")&&Has(script,"if (Get(GAME, KOL_CEKILDI) != 0) {")&&Has(script,"AddItem(ITEM_ANAHTAR, 1);")&&Has(script,"// @rule"));
    CHECK(Has(script,"Say(\"İçinde bir 'anahtar' var"));
    CHECK(HasFile(ed.project.entries[start].file,"on sandik use Kural_start_sandik_use")&&HasFile(ed.project.entries[start].file,"on kol use Kural_start_kol_use"));
    {bool flag=false,once=false;for(int i=0;i<ed.project.flag_count;++i){flag|=!strcmp(ed.project.flags[i],"kol_cekildi");once|=!strncmp(ed.project.flags[i],"kural_",6);}CHECK(flag&&once);}
    // Elle yazilmis olay korunur: kol varinca kurali once KolVar'i cagirir; son kural silinince baglanti KolVar'a doner.
    int r4=EdRuleNew("kol","arrive");CHECK(r4>=0&&ed_rule_count==5);
    {int keep=RuleOf("kol","arrive",0);CHECK(keep>=0&&!strcmp(ed_rules[keep].act[0].kind,"call")&&!strcmp(ed_rules[keep].act[0].arg,"KolVar"));}
    CHECK(Has(script,"KolVar();")&&HasFile(ed.project.entries[start].file,"on kol arrive Kural_start_kol_arrive"));
    CHECK(EdRuleDelete(RuleOf("kol","arrive",1))&&ed_rule_count==3&&HasFile(ed.project.entries[start].file,"on kol arrive KolVar")&&!Has(script,"Kural_start_kol_arrive"));
    // Sira: sandiktaki iki kural yer degistirir, kod sirasi da.
    {int a=RuleOf("sandik","use",0),b=RuleOf("sandik","use",1);int id_a=ed_rules[a].id;CHECK(EdRuleMove(a,1)==b&&ed_rules[b].id==id_a);CHECK(EdRuleMove(b,-1)==a&&ed_rules[a].id==id_a);}
    // Alan tetigi: esige girince.
    int r5=EdRuleNew("esik","enter");CHECK(r5>=0);{EdRule* r=&ed_rules[r5];strcpy_s(r->act[0].text,160,"Kapı burada.");CHECK(EdRuleCommit());}
    CHECK(HasFile(ed.project.entries[start].file,"enter Kural_start_esik_enter"));
    CHECK(EdRulesLoad()&&ed_rule_count==4);
    {char code[4096];CHECK(EdRuleCode(RuleOf("sandik","use",0),code,sizeof(code))&&strstr(code,"if (Once(KURAL_")&&strstr(code,"Say(\"Kilitli.\");"));}
    // 4) Davranis ekle.
    CHECK(EdPlaceSpawn(EdFindAsset("@template.bekci"),150,150)>=0&&EdLvSave());
    EdStructureRefresh();CHECK(ed_spawn_count==1);char guard[32];strcpy_s(guard,sizeof(guard),ed_spawns[0].name);
    {int kinds[16];int n=EdBehaviors(guard,kinds);bool patrol=false,hide=false;for(int i=0;i<n;++i){patrol|=kinds[i]==ED_BEH_PATROL;hide|=kinds[i]==ED_BEH_HIDE;}CHECK(patrol&&!hide);
     n=EdBehaviors("dolap",kinds);patrol=hide=false;for(int i=0;i<n;++i){patrol|=kinds[i]==ED_BEH_PATROL;hide|=kinds[i]==ED_BEH_HIDE;}CHECK(hide&&!patrol);}
    CHECK(EdAddBehavior(guard,ED_BEH_PATROL)&&HasFile(ed.project.entries[start].file,"patrol=160,0"));
    CHECK(EdAddBehavior(guard,ED_BEH_GUARD)&&HasFile(ed.project.entries[start].file,"guard=300")&&!HasFile(ed.project.entries[start].file,"patrol="));
    CHECK(EdAddBehavior(guard,ED_BEH_CHASE)&&HasFile(ed.project.entries[start].file,"area bekci_tetik")&&HasFile(ed.project.entries[start].file,"chase bekci bekci_tetik"));
    CHECK(EdAddBehavior("dolap",ED_BEH_HIDE)&&HasFile(ed.project.entries[start].file,"hide dolap"));
    CHECK(EdAddBehavior("dolap",ED_BEH_LIGHT)&&HasFile(ed.project.entries[start].file,"light dolap 220 FFD38A"));
    CHECK(!EdAddBehavior("dolap",ED_BEH_SOUND)&&!EdAddBehavior("yok",ED_BEH_HIDE)&&!EdAddBehavior("dolap",ED_BEH_PATROL));
    // 5) Oyna: kodsuz bulmaca.
    CHECK(EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(2));
    fprintf(stderr,"room error '%s' script '%s'\n",MagRoomError(),MagScriptError());CHECK(!MagRoomError()[0]);
    int K=MagContentOrdinal("@item.anahtar",MAG_CONTENT_ITEM);CHECK(K>=0);
    CHECK(Use("sandik")&&Talking()&&!strcmp(mag_dialog,"Kilitli.")&&Close()&&ItemCount(K)==0);
    CHECK(Use("kol")&&!strcmp(mag_dialog,"Bir şey tıkladı.")&&Close()&&Get(GAME,MagGameValueId("kol_cekildi"))==1);
    CHECK(Use("sandik")&&ItemCount(K)==1&&strstr(mag_dialog,"anahtar")&&Close());
    CHECK(Use("sandik")&&ItemCount(K)==1&&!Talking()); // bir kez
    {int here=Here();CHECK(Place(PLAYER,1500,470)&&Steps(4)&&Close());
     for(int i=0;i<60&&Here()==here;++i){GameInput in={0};in.d.is_down=true;if(i%10==9)in.keys[KEY_E].is_down=in.keys[KEY_E].pressed=true;CHECK(Engine_Step(&in));if(Talking())CHECK(Close());}
     for(int i=0;i<200&&Here()==here;++i)CHECK(Steps(1));fprintf(stderr,"door: room %d -> %d\n",here,Here());CHECK(Here()!=here);}
    EdStop();
    // 6) Ekranlar: olaylar, veritabani, sag tik menusu.
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;Frame();sh.selected_asset=start;lv.mode=LV_MODE_RULES;Frame();Frame();
    CHECK(Seen("ru.new",0)&&Seen("ru.card",RuleOf("sandik","use",0)));
    Press(ShFieldRect(ShId("ru.card",RuleOf("kol","use",0))));Frame();CHECK(lru.sel==RuleOf("kol","use",0)&&Seen("ru.when",0)&&Seen("ru.cadd",0)&&Seen("ru.aadd",0));
    Press(ShFieldRect(ShId("ru.cadd",0)));Frame();CHECK(ed_rules[lru.sel].conds==1&&!strcmp(ed_rules[lru.sel].cond[0].kind,"once"));
    CHECK(Seen("ru.c.x",0));Press(ShFieldRect(ShId("ru.c.x",0)));Frame();CHECK(ed_rules[lru.sel].conds==0);
    {int before=ed_rule_count;CHECK(PickChoice("ru.new",0,4));Frame();CHECK(ed_rule_count==before+1&&lru.sel==ed_rule_count-1&&!strcmp(ed_rules[lru.sel].object,"dolap"));} // dolap kullanilinca
    CHECK(Seen("ru.op",2));Press(ShFieldRect(ShId("ru.op",2)));Frame();CHECK(ed_rule_count==4&&lru.sel==-1);
    {u32* q=(u32*)t.memory;lru.sel=RuleOf("sandik","use",0);Frame();Frame();for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\no-code-rules.png",q,1700,1000);}
    lv.mode=LV_MODE_DATA;ldb.tab=0;Frame();Frame();CHECK(Seen("db.tab",3)&&Seen("db.pick",0)&&Seen("db.pick",1)&&Seen("db.bapply",0));
    Press(ShFieldRect(ShId("db.pick",0)));Press(ShFieldRect(ShId("db.pick",1)));Frame();
    {int sel[8];CHECK(LdbSelection(sel,8,ED_DB_ITEMS)==2);}
    ldb.bulk_col=3;strcpy_s(ldb.bulk_value,sizeof(ldb.bulk_value),"TOPLU");Press(ShFieldRect(ShId("db.bapply",0)));Frame();
    {char v[64];CHECK(EdDbGet(EdFindAsset("@item.fener"),"description",v,sizeof(v))&&!strcmp(v,"TOPLU"));}
    ldb.tab=1;Frame();Frame();CHECK(Seen("db.pick",0));
    {u32* q=(u32*)t.memory;for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\no-code-data.png",q,1700,1000);}
    // Sag tik: dolaba "Isik" yerine "Kayit noktasi" (menu sirasiyla).
    lv.mode=LV_MODE_OBJECTS;Frame();Frame();
    {int d=EdPropIndex("dolap");CHECK(d>=0);f32 wx=(f32)ed.doc.props[d].x+(f32)ed.doc.props[d].w*0.5f,wy=(f32)ed.doc.props[d].y+(f32)ed.doc.props[d].d*0.5f;
     ShInput in=none;in.inside=true;in.mx=lv.canvas_rect.x+(wx-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(wy-lv.pan_y)*lv.zoom;in.rpressed=in.rdown=true;ShFrame(&t,&in,1.0f);
     in.rpressed=in.rdown=false;ShFrame(&t,&in,1.0f);CHECK(shf.popup==ShId("lo.cmenu",0)); // 27.5c: ana menu -> Davranis ekle
     int b=-1;for(int i=0;i<lm.count;++i)if(lm.act[i]==LM_BEHAVIOR)b=i;CHECK(b>=0);Frame();Press(ShFieldRect(ShId("sh.menu",b)));Frame();
     CHECK(shf.popup==ShId("lo.menu",0)&&lo.menu_count>3);
     int k=-1;for(int i=0;i<lo.menu_count;++i)if(lo.menu_kinds[i]==ED_BEH_SAVE)k=i;CHECK(k>=0);
     Frame();Press(ShFieldRect(ShId("sh.menu",k)));Frame();
     CHECK(HasFile(ed.project.entries[start].file,"savepoint dolap"));}
    // Ozellikler panelinde "+ Davranis ekle".
    {lo.sel_kind=LO_SEL_PROP;lo.sel=EdPropIndex("kol");EdSelect(lo.sel);Frame();Frame();bool seen=false;for(f32 y=0;y<2000&&!seen;y+=60){li.scroll=y;Frame();Frame();seen=Seen("li.addbeh",0);}CHECK(seen);}
    // Tasma.
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};static const int modes[2]={LV_MODE_RULES,LV_MODE_DATA};
     for(int k=0;k<3;++k)for(int m=0;m<2;++m)for(int tab=0;tab<4;++tab){if(m==0&&tab)continue;GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        lv.mode=modes[m];ldb.tab=tab;lru.sel=RuleOf("sandik","use",0);ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma %d %d %d\n",k,m,tab);CHECK(shu.overflow==0);free(t2.memory);}}
    // 7) Paket: sablon + gorseli disa aktar, yeni projeye ice aktar.
    lv.mode=LV_MODE_DATA;ldb.tab=3;Frame();
    {wchar_t png[1200];static u32 px[16*16];for(int i=0;i<256;++i)px[i]=0xFF00FF00u;swprintf_s(png,1200,L"%ls\\kare.png",folder);CHECK(AseSavePng(png,px,16,16));
     CHECK(EdImportImage(png,"kare")>=0&&EdDbSet(EdFindAsset("@template.bekci"),"sprite","@image.kare"));}
    wchar_t pack[1200];swprintf_s(pack,1200,L"%ls\\bekci.magpaket",folder);
    {int one=EdFindAsset("@template.bekci");int all[16];CHECK(EdPackDeps(&one,1,all,16)==2);
     memset(ldb.pick,0,sizeof(ldb.pick));ldb.pick[one]=true;Frame();Frame();CHECK(Seen("pk.export",0));sh.request=SH_REQ_NONE;Press(ShFieldRect(ShId("pk.export",0)));CHECK(sh.request==SH_REQ_EXPORT_PACKAGE);sh.request=SH_REQ_NONE;
     CHECK(LdbExportFile(pack)&&strstr(ldb.status,"2"));}
    sh.screen=SH_START;Frame();
    wchar_t other[1200],manifest2[1200];swprintf_s(other,1200,L"%ls\\diger",folder);CHECK(EdNewProject(other,false));swprintf_s(manifest2,1200,L"%ls\\data\\project.mag",other);CHECK(EdOpenProject(manifest2));
    {char report[200];CHECK(EdPackImport(pack,report,sizeof(report))==2);int a=EdFindAsset("@template.bekci");CHECK(a>=0&&EdFindAsset("@image.kare")>=0&&HasFile(ed.project.entries[a].file,"sprite @image.kare"));
     {int k=EdPackImport(pack,report,sizeof(report));fprintf(stderr,"again %d: %s / %s\n",k,report,ed.error);CHECK(k==0&&strstr(report,"2 zaten"));}
     CHECK(EdDbSet(a,"speed","999")&&EdPackImport(pack,report,sizeof(report))==1&&EdFindAsset("@template.bekci_2")>=0&&strstr(report,"1 yeni adla"));
     fprintf(stderr,"package: %s\n",report);}
    {FILE* f=NULL;wchar_t bad[1200];swprintf_s(bad,1200,L"%ls\\bozuk.magpaket",folder);CHECK(!_wfopen_s(&f,bad,L"wb")&&f);fputs("MAGPACK 1\nentry room room.x rooms/x.mag 3\nabc\nend\n",f);fclose(f);char report[200];CHECK(EdPackImport(bad,report,sizeof(report))<0);}
    free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; no-code puzzle: event sheet rules (lever flag, chest gives the key once, otherwise locked) written as readable code, bound to the room and played to the locked door; hand-written event kept and restored; order, delete, area trigger; add behavior (patrol/guard exclusive, chase with trigger area, hide, light, right-click menu, panel row); database cells, validation, bulk edit, new rows; package export with dependencies, import into another project, same content skipped, changed content renamed, bad package refused; screens without overflow.\n",checks);
    return 0;
}
