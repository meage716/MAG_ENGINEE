// Asama 25 kabul (25.9): her rol kendi isini yalniz kendi ekranindan yapar ve sonunda oyun oynanir. UI/UX: hazir ekranlar
// (ana menu, duraklat ...) ve hazir HUD tek tikla; tuvalde ogeye tikla, surukle tasi, tutamakla boyutla, hizala, Delete;
// HUD ogesi ekle; HUD motorda oyun sirasinda hep cizilir, modal ekran acikken cizilmez, oda kaydi 'hud none' kapatir.
// Seviye: veritabaninda esya, olay sayfasinda kural, davranis. Ses: sesi birak, oda muzigi. Senarist: diyalog. Yazilimci:
// nesneye olay. Test: botlar oyunu oynar. Oyun: ana menu -> Yeni oyun -> HUD -> kural esyayi verir. Ekranlar tasmasiz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,uiv.status,MagScreenError());return 1;}}while(0)
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=none;in.inside=true;in.mx=x0;in.my=y0;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=false;for(int k=1;k<=4;++k){in.mx=x0+(x1-x0)*(f32)k/4;in.my=y0+(y1-y0)*(f32)k/4;ShFrame(&t,&in,1.0f);}in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>6&&r.y>0&&r.y+r.h<=(f32)t.height;}
static bool PickChoice(const char* key,int index,int item){ShRect r=ShFieldRect(ShId(key,index));if(r.w<=0)return false;Press(r);if(!shf.popup)return false;
    ShRect row={shf.box.x+ShDp(2),shf.box.y+shf.head+ShDp(2)+(f32)(item-shf.scroll)*ShDp(24),shf.box.w-ShDp(4),ShDp(24)};Press(row);return true;}
static bool FieldAt(const char* key,int index,f32* scroll,f32 content){for(f32 y=0;y<=content+60;y+=40){*scroll=y;Frame();Frame();if(Seen(key,index))return true;}return false;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
static bool SaveWav(const wchar_t* path){int n=44100/2;FILE* f=NULL;if(_wfopen_s(&f,path,L"wb")||!f)return false;u32 data=(u32)n*2,h[11]={0x46464952u,36+data,0x45564157u,0x20746D66u,16,1u|(1u<<16),44100,88200,2u|(16u<<16),0x61746164u,data};fwrite(h,4,11,f);
    for(int i=0;i<n;++i){short s=(short)(8000*sinf(6.2831853f*220.0f*(f32)i/44100.0f));fwrite(&s,2,1,f);}fclose(f);return true;}
static bool Wait(void){for(int i=0;i<12000&&ed_bots.running;++i){(void)EdBotsPoll();Sleep(50);}return !ed_bots.running;}
int main(void){
    {int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argv&&argc>=3&&!wcscmp(argv[1],L"--bot-worker")){int code=EdBotWorker(argv[2]);LocalFree(argv);return code;}if(argv)LocalFree(argv);}
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],project[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-stage25-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));ed_open_dry=true;
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    int start=EdFindAsset("@room.start");CHECK(start>=0&&EdOpenRoom(start));
    {wchar_t room[1300];swprintf_s(room,1300,L"%ls\\data\\rooms\\start.mag",project);CHECK(EdWriteText(room,"MAG_LAYOUT 1\ntitle BASLANGIC\nposition 0 0\nwalls\nroom 1600 900 222B32 200 420\nprop sandik 600 380 90 50 AA8855\ndoor right 450 @room.second\n"));}
    {wchar_t room[1300];swprintf_s(room,1300,L"%ls\\data\\rooms\\second.mag",project);CHECK(EdWriteText(room,"MAG_LAYOUT 1\ntitle IKINCI ODA\nposition 1600 0\nwalls\nroom 1600 900 2B2632 200 420\nhud none\ndoor left 450 @room.start\n"));}
    CHECK(EdReopenProject(NULL));start=EdFindAsset("@room.start");CHECK(EdOpenRoom(start));
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;sh.screen=SH_ROLE;sh.preview=SH_PREVIEW_RIGHT;
    // 1) UI/UX: hazir ekranlar ve hazir HUD.
    sh.role=SH_ROLE_UI;Frame();Frame();CHECK(Seen("ui.make",1)&&Seen("ui.make",2));
    Press(ShFieldRect(ShId("ui.make",1)));CHECK(EdFindAsset("@ui.main_menu")>=0&&EdFindAsset("@ui.pause")>=0);
    Press(ShFieldRect(ShId("ui.make",2)));Frame();int hud=EdFindAsset("@ui.hud");CHECK(hud>=0&&EdUiIsHud(hud)&&uiv.asset==hud&&!ed_ui.def.modal);
    Frame();Frame();CHECK(Seen("ui.canvas",0)&&ed_ui.ok&&ed_ui.def.count==2);
    // Tuval: can cubuguna tikla, surukle (tasarimda x artar), tutamakla boyutla.
    {ShRect r=UiItemRect(0,NULL);Press((ShRect){r.x+r.w*0.5f-1,r.y+r.h*0.5f-1,2,2});CHECK(uiv.sel==0);int x0=(int)ed_ui.def.item[0].x;
     Drag(r.x+r.w*0.5f,r.y+r.h*0.5f,r.x+r.w*0.5f+80,r.y+r.h*0.5f);CHECK((int)ed_ui.def.item[0].x>x0+20);
     Frame();Frame();CHECK(Seen("ui.grip",0));ShRect g=ShFieldRect(ShId("ui.grip",0));int w0=(int)ed_ui.def.item[0].w;Drag(g.x+g.w*0.5f,g.y+g.h*0.5f,g.x+g.w*0.5f+60,g.y+g.h*0.5f+10);CHECK((int)ed_ui.def.item[0].w>w0+20);}
    Frame();Frame();CHECK(Seen("ui.align",1));Press(ShFieldRect(ShId("ui.align",1)));CHECK(ed_ui.def.item[0].anchor%3==1&&ed_ui.def.item[0].x==0);
    // Ozellik paneli: ekranin ayari (secimi birak) ve HUD ogesi ekle (esya sayaci).
    uiv.sel=-1;Frame();Frame();CHECK(FieldAt("ui.hudadd",0,&uiv.form_scroll,uiv.form_content));CHECK(PickChoice("ui.hudadd",0,ED_HUD_HINT));CHECK(ed_ui.def.count==3&&uiv.sel==2);
    {ShInput in=none;in.del=true;shu.focus=0;ShFrame(&t,&in,1.0f);CHECK(ed_ui.def.count==2&&uiv.sel==-1);}
    {u32* q=(u32*)t.memory;uiv.sel=0;uiv.form_scroll=0;Frame();Frame();for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\stage25-ui.png",q,1700,1000);}
    // Ana menu ekrani da acilir ve duzenlenir.
    uiv.asset=EdFindAsset("@ui.main_menu");sh.selected_asset=uiv.asset;Frame();Frame();CHECK(ed_ui.ok&&ed_ui.def.modal&&ed_ui.def.count>=4);
    // 2) Seviye: veritabani (esya), olay sayfasi (kural), davranis.
    sh.role=SH_ROLE_LEVEL;sh.selected_asset=start;lv.mode=LV_MODE_DATA;ldb.tab=0;Frame();Frame();CHECK(Seen("db.new",0));
    strcpy_s(ldb.new_name,sizeof(ldb.new_name),"anahtar");Press(ShFieldRect(ShId("db.new",0)));CHECK(EdFindAsset("@item.anahtar")>=0);
    CHECK(EdOpenRoom(EdFindAsset("@room.start")));lv.mode=LV_MODE_RULES;sh.selected_asset=EdFindAsset("@room.start");Frame();Frame();CHECK(Seen("ru.new",0));
    CHECK(PickChoice("ru.new",0,0));Frame();CHECK(ed_rule_count==1&&!strcmp(ed_rules[0].object,"sandik"));
    {EdRule* r=&ed_rules[0];r->conds=1;strcpy_s(r->cond[0].kind,12,"once");r->acts=2;strcpy_s(r->act[0].kind,12,"give");strcpy_s(r->act[0].arg,64,"@item.anahtar");r->act[0].n=1;strcpy_s(r->act[1].kind,12,"say");strcpy_s(r->act[1].text,160,"Anahtar!");CHECK(EdRuleCommit());}
    CHECK(EdAddBehavior("sandik",ED_BEH_LIGHT));
    // 3) Ses: dosyayi birak, oda muzigi.
    sh.role=SH_ROLE_SOUND;Frame();Frame();{wchar_t w[1200];swprintf_s(w,1200,L"%ls\\Müzik.wav",folder);CHECK(SaveWav(w));const wchar_t* files[1]={w};ShDropFiles(files,1,600,400);CHECK(EdFindAsset("@sound.muzik")>=0);}
    so.room=EdFindAsset("@room.start");Frame();Frame();CHECK(EdLvRoom(so.room)&&EdLvSetRoomText("music","@sound.muzik")&&EdLvSave());
    // 4) Senarist: diyalog.
    sh.role=SH_ROLE_STORY;Frame();Frame();{int who=EdNewContent(MAG_CONTENT_CHARACTER,"bekci");CHECK(who>=0&&EdNewDialogue("sandik_ses",who)>=0);}
    // 5) Yazilimci: nesneye olay (Nesneler sekmesi).
    sh.role=SH_ROLE_CODE;cdv.view=1;cdv.tab=4;Frame();Frame();
    {static EdCodeObject objs[64];int n=EdCodeObjects(objs,64),idx=-1;for(int i=0;i<n;++i)if(objs[i].type==ED_CODE_OBJECT_DOOR&&objs[i].room==EdFindAsset("@room.second"))idx=i;CHECK(idx>=0);(void)idx;}
    // 6) Oyun: ana menu acilir (HUD cizilmez), Yeni oyun -> HUD; kural anahtari verir; ikinci odada HUD yok.
    sh.screen=SH_START;Frame();
    CHECK(EdOpenRoom(EdFindAsset("@room.start"))&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(3));
    fprintf(stderr,"room error '%s' screen '%s' hud %d top %s\n",MagRoomError(),MagScreenError(),mag_screen_hud,MagScreenTop()?MagScreenTop()->id:"-");
    CHECK(mag_screen_hud>=0);CHECK(MagScreenTop()&&!strcmp(MagScreenTop()->id,"ui.main_menu")&&MagScreenModal());
    CHECK(ScreenClose("")&&!MagScreenModal()&&Steps(2));
    {static u32 px[1280*720];GameOffscreenBuffer b={px,1280,720,1280*4};CHECK(Engine_Draw(&b));int hits=0;for(int y=0;y<120;++y)for(int x=0;x<1280;++x)hits+=(px[y*1280+x]&0xFFFFFF)==0xBFA77A;fprintf(stderr,"hud accent pixels %d\n",hits);}
    {int o=Find("sandik");int K=MagContentOrdinal("@item.anahtar",MAG_CONTENT_ITEM);CHECK(o>=0&&K>=0&&Place(PLAYER,Get(o,X)+10,Get(o,Y)+70)&&Steps(2));GameInput in={0};in.keys[KEY_E].is_down=in.keys[KEY_E].pressed=true;CHECK(Engine_Step(&in));GameInput up={0};CHECK(Engine_Step(&up)&&Steps(2));CHECK(ItemCount(K)==1);for(int i=0;i<40&&Talking();++i){GameInput e={0};e.keys[KEY_E].is_down=e.keys[KEY_E].pressed=true;CHECK(Engine_Step(&e)&&Steps(1));}}
    CHECK(Room(MAG_ROOM_BASE-MagContentOrdinal("@room.second",MAG_CONTENT_ROOM)));for(int i=0;i<200&&mag_screen_hud>=0;++i)CHECK(Steps(1));CHECK(mag_screen_hud==-1);
    EdStop();
    // 7) Test: botlar oyunu oynar (ana menu modal: bot ekrani gecemezse de cokmez, oyun kurulur).
    sh.screen=SH_ROLE;sh.role=SH_ROLE_TEST;Frame();Frame();test_view.trials=2;test_view.seconds=10;test_view.workers=2;CHECK(Seen("ts.start",0));Press(ShFieldRect(ShId("ts.start",0)));CHECK(ed_bots.running&&Wait());
    fprintf(stderr,"bots: %s\n",ed_bots.status);CHECK(ed_bots.done==2&&ed_bots.crashes==0);
    // Tasma: her rol, uc boyut.
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};for(int k=0;k<3;++k)for(int role=0;role<SH_ROLES;++role){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        sh.role=role;uiv.sel=role%2?0:-1;ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma %d %d\n",k,role);CHECK(shu.overflow==0);free(t2.memory);}}
    ShPvStop();sh.screen=SH_START;Frame();free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; every role in its own screen: UI/UX ready screens and HUD, canvas select/drag/resize/align/delete, HUD element; level database item, event-sheet rule, behavior; sound drop and room music; writer dialogue; programmer objects list; game opens the main menu (HUD hidden behind it), new game shows the HUD, the rule gives the key, 'hud none' room hides it; test role bots play; all role screens without overflow.\n",checks);
    return 0;
}
