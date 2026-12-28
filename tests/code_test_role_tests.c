// Asama 25.8 kabul: Yazilimci ve Test rolleri. Yazilimci: dosya acilir, hatali kod kaydedilince hata satiri gelir ve
// tikla satira gidilir; olukta tik kesme noktasi -> onizleme o satirda durur, satir izi ve betik degiskenleri gorunur,
// Devam; API'de ara ve imlece ekle; hazir olay sablonu; Ctrl+S. Test: bot iscileri (bu test exe'si --bot-worker) projenin
// oyununu oynar; kural ihlali bulgu olur, isi haritasi yazilir; bulgu onizlemede o anda acilir; teste eklenir, hata
// duzeltilince gerileme testi gecer. 25.8+: Nesneler sekmesi (butun odalarin nesneleri; olayi olmayana tek tikla olay
// eklenir ve baglanir, olaya tikla koduna git), Visual Studio'da ac (tercih), disarida kaydedilen dosya yeniden okunur.
// Ekranlar tasmasiz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,cdv.status,ed_bots.status,sh_pv.status);return 1;}}while(0)
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void FrameWith(ShInput in){ShFrame(&t,&in,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>6&&r.y>0&&r.y+r.h<=(f32)t.height;}
static bool PreviewSteps(int n){for(int i=0;i<n;++i)(void)ShPvTick(NULL,1.0/60.0);return sh_pv.running;}
static bool Wait(void){for(int i=0;i<12000&&ed_bots.running;++i){(void)EdBotsPoll();Sleep(50);}return !ed_bots.running;}
static const char* game_script=
    "// test oyunu\n"
    "int sayac = 0;\n"
    "void Start() { Room(ROOM_START); }\n"
    "void Game() {\n"
    "    PlayerControl();\n"
    "    sayac = sayac + 1;\n"
    "    Expect(Here() == ROOM_START, \"OYUNCU ODADAN CIKMAMALI\");\n"
    "}\n";
int main(void){
    {int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argv&&argc>=3&&!wcscmp(argv[1],L"--bot-worker")){int code=EdBotWorker(argv[2]);LocalFree(argv);return code;}if(argv)LocalFree(argv);}
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],project[1200],path[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-coderole-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));ed_open_dry=true;
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"anahtar")>=0);
    swprintf_s(path,1300,L"%ls\\data\\main.magc",project);CHECK(EdWriteText(path,game_script));
    {wchar_t room[1300];swprintf_s(room,1300,L"%ls\\data\\rooms\\start.mag",project);CHECK(EdWriteText(room,"MAG_LAYOUT 1\ntitle BASLANGIC\nposition 0 0\nwalls\nroom 1600 900 222B32 200 420\nprop sandik 700 380 90 50 AA8855\ndoor right 450 @room.second\n"));}
    CHECK(EdOpenRoom(EdFindAsset("@room.start")));
    // 1) Yazilimci ekrani.
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_CODE;sh.preview=SH_PREVIEW_RIGHT;cdv.view=1;Frame();Frame();
    CHECK(Seen("cd.file",0)&&Seen("cd.save",0)&&Seen("cd.check",0)&&Seen("cd.tab",3)&&strstr(cdv.text,"sayac = sayac + 1;"));
    // Hatali kod: kaydedince hata satiri (7) ve Hatalar sekmesi; tikla -> satira git.
    {char* p=strstr(cdv.text,"Expect");CHECK(p);char bad[SH_AREA_BYTES];size_t k=(size_t)(p-cdv.text);snprintf(bad,sizeof(bad),"%.*sBozukFonksiyon();\n    %s",(int)k,cdv.text,p);strcpy_s(cdv.text,sizeof(cdv.text),bad);}
    CHECK(CdSave()&&cdv.error_count==1&&cdv.error_line==7&&cdv.tab==0);Frame();Frame();CHECK(Seen("cd.err",0));
    Press(ShFieldRect(ShId("cd.err",0)));Frame();Frame();CHECK(sha.id==CdId()&&sh_code.caret_line==7);
    // Duzelt (alan odakta: calisma kopyasi), Ctrl+S kaydeder.
    {char* p=strstr(sha.text,"BozukFonksiyon();\n    ");CHECK(p);memmove(p,p+22,strlen(p+22)+1);sha.caret=0;ShInput in=none;in.save=true;FrameWith(in);Frame();}
    CHECK(!CdDirty()&&cdv.error_count==0&&!strstr(cdv.text,"Bozuk"));
    // Kesme noktasi: 6. satirin olugu.
    shu.focus=0;Frame();Frame();
    {ShRect a=ShFieldRect(CdId());CHECK(a.w>100);f32 lh=ShLineHeight(14);ShInput in=none;in.inside=true;in.mx=a.x+ShDp(10);in.my=a.y+ShDp(4)+5.5f*lh;in.pressed=in.down=true;FrameWith(in);in.pressed=in.down=false;FrameWith(in);}
    fprintf(stderr,"breaks %d first %d\n",mag_script_break_count,mag_script_break_count?mag_script_breaks[0]:-1);
    CHECK(mag_script_break_count==1&&mag_script_breaks[0]==6);
    // Onizleme oyunu girisinden calistirir; satir calisinca durur.
    CHECK(sh_pv.running||ShPvStart());int hits=sh_pv.break_hits;PreviewSteps(5);CHECK(sh_pv.break_hits>hits&&sh_pv.paused);
    Frame();Frame();CHECK(cdv.tab==1&&cdv.hit_line==6&&sh_code.hit_line==6&&MagScriptTraceCount()>0&&Seen("cd.cont",0));
    {static char lines[80][96];int n=EdCodeGlobals(lines,80);bool seen=false;for(int i=0;i<n;++i)seen|=strstr(lines[i],"sayac")!=NULL;CHECK(seen);}
    {u32* q=(u32*)t.memory;for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\code-role-debug.png",q,1700,1000);}
    Press(ShFieldRect(ShId("cd.cont",0)));CHECK(!sh_pv.paused);
    CHECK(!ScriptBreak(6)&&mag_script_break_count==0);PreviewSteps(10);CHECK(!sh_pv.paused);
    // API: ara, sec, imlece ekle.
    cdv.tab=2;strcpy_s(cdv.query,sizeof(cdv.query),"itemcount");Frame();Frame();CHECK(Seen("cd.api",0));Press(ShFieldRect(ShId("cd.api",0)));Frame();
    CHECK(cdv.api_sel>=0&&!strcmp(ed_api[cdv.api_sel].name,"ItemCount")&&Seen("cd.add",0));
    {size_t before=strlen(cdv.text);Press(ShFieldRect(ShId("cd.add",0)));Frame();CHECK(strlen(cdv.text)>before&&strstr(cdv.text,"ItemCount("));}
    // API ornegi ust duzeye girdiyse kod denetimi soyler; ornegi geri al ve sablon ekle.
    {char* p=strstr(cdv.text,ed_api[cdv.api_sel].example);if(p){size_t k=strlen(ed_api[cdv.api_sel].example)+1;memmove(p,p+k,strlen(p+k)+1);}}
    cdv.tab=3;Frame();Frame();CHECK(Seen("cd.tpl",0));Press(ShFieldRect(ShId("cd.tpl",0)));Frame();
    CHECK(strstr(cdv.text,"event Al() {")&&strstr(cdv.text,"AddItem(ITEM_ANAHTAR, 1);"));
    CHECK(CdSave()&&cdv.error_count==0);
    // Nesneler: sandiga olay ekle (baglanir, koda eklenir, imlec orada); olaya tikla git; VS ile ac.
    cdv.tab=4;Frame();Frame();
    {int idx=-1;static EdCodeObject objs[64];int n=EdCodeObjects(objs,64);for(int i=0;i<n;++i)if(!strcmp(objs[i].name,"sandik"))idx=i;CHECK(idx>=0&&objs[idx].events==0&&Seen("cd.objadd",idx));
     Press(ShFieldRect(ShId("cd.objadd",idx)));Frame();Frame();
     wchar_t room[1300];static char rt[8192];swprintf_s(room,1300,L"%ls\\data\\rooms\\start.mag",project);CHECK(EdRead(room,rt,sizeof(rt))&&strstr(rt,"on sandik use SandikKullan"));
     CHECK(strstr(cdv.text,"event SandikKullan() {")&&sha.id==CdId());int want=1;for(const char* p=cdv.text;p<strstr(cdv.text,"event SandikKullan");++p)want+=*p=='\n';CHECK(sh_code.caret_line==want);
     n=EdCodeObjects(objs,64);CHECK(objs[idx].events==1&&!strcmp(objs[idx].event[0].function,"SandikKullan"));
     shu.focus=0;sha.id=0;Frame();Frame();CHECK(Seen("cd.obj",idx*8));Press(ShFieldRect(ShId("cd.obj",idx*8)));Frame();Frame();CHECK(sh_code.caret_line==want);
     ed_open_last_line=0;Press(ShFieldRect(ShId("cd.objvs",idx*8)));CHECK(ed_open_last_line==want&&ed_open_last_app==ED_CODE_VS&&wcsstr(ed_open_last,L"main.magc"));}
    CHECK(Seen("cd.open",0));ed_open_last_line=0;Press(ShFieldRect(ShId("cd.open",0)));CHECK(ed_open_last_line>0&&ed_open_last_app==ED_CODE_VS);
    // Disarida (Visual Studio'da) kaydedildi: yeniden okunur.
    {static char ext[SH_AREA_BYTES];strcpy_s(ext,sizeof(ext),cdv.saved);strcat_s(ext,sizeof(ext),"// disarida eklendi\n");FILE* f=NULL;CHECK(!_wfopen_s(&f,cdv.files[cdv.file].path,L"wb")&&f);fputs(ext,f);fclose(f);
     shu.focus=0;sha.id=0;Sleep(800);Frame();Frame();CHECK(strstr(cdv.text,"// disarida eklendi"));}
    {u32* q=(u32*)t.memory;cdv.tab=4;Frame();Frame();for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\code-role-objects.png",q,1700,1000);}
    {u32* q=(u32*)t.memory;cdv.tab=2;Frame();Frame();for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\code-role-api.png",q,1700,1000);}
    // 2) Test ekrani: botlar.
    sh.role=SH_ROLE_TEST;Frame();Frame();CHECK(Seen("ts.start",0));
    test_view.trials=4;test_view.seconds=25;test_view.workers=2;test_view.seed=1;Press(ShFieldRect(ShId("ts.start",0)));CHECK(ed_bots.running);
    CHECK(Wait());fprintf(stderr,"bots: %s\n",ed_bots.status);
    CHECK(ed_bots.done==4&&ed_bots.played>0&&ed_bots.crashes==0);
    {wchar_t png[1300];swprintf_s(png,1300,L"%ls\\build\\bots\\heat_room.start.png",project);CHECK(GetFileAttributesW(png)!=INVALID_FILE_ATTRIBUTES);}
    fprintf(stderr,"findings %d: %s\n",ed_bots.found_count,ed_bots.found_count?ed_bots.found[0].message:"-");
    CHECK(ed_bots.found_count>=1&&!strcmp(ed_bots.found[0].kind,"expect")&&strstr(ed_bots.found[0].message,"ODADAN"));
    Frame();Frame();CHECK(Seen("ts.find",0));Press(ShFieldRect(ShId("ts.find",0)));Frame();CHECK(test_view.sel==0&&Seen("ts.replay",0)&&Seen("ts.addreg",0));
    {u32* q=(u32*)t.memory;for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\test-role.png",q,1700,1000);}
    Press(ShFieldRect(ShId("ts.replay",0)));CHECK(sh_pv.running&&sh_pv.paused&&Here()!=MAG_ROOM_BASE);
    Press(ShFieldRect(ShId("ts.addreg",0)));{EdBotFinding reg[8];CHECK(EdBotRegressionLoad(reg,8)==1&&reg[0].seed==ed_bots.found[0].seed);}
    // 27.6: bulgudan seviye ekranina (iki tik: bulgu + Seviyede goster): o oda acik, en yakin nesne secili, isi acik.
    Frame();CHECK(Seen("ts.level",0));Press(ShFieldRect(ShId("ts.level",0)));Frame();Frame();Frame();
    CHECK(sh.role==SH_ROLE_LEVEL&&!lo.focus_want&&lv.mode==LV_MODE_OBJECTS&&lo.heat&&ed.loaded&&ed.project.entries[sh.selected_asset].type==MAG_CONTENT_ROOM);
    CHECK(ed.doc.count==0||(lo.sel_kind==LO_SEL_PROP&&lo.sel>=0));
    sh.role=SH_ROLE_TEST;Frame();Frame();
    // Hata duzeltilir (kural odadan cikmaya izin verir); gerileme testi gecer.
    {EdCodeFile f=cdv.files[cdv.file];static char fixed[SH_AREA_BYTES];strcpy_s(fixed,sizeof(fixed),cdv.text);char* p=strstr(fixed,"Expect(");CHECK(p);char* e=strchr(p,'\n');memmove(p,e+1,strlen(e+1)+1);CHECK(EdCodeWrite(&f,fixed));}
    CHECK(EdBotRegressionRun());CHECK(Wait());fprintf(stderr,"regression: %s result %d found %d %s done %d\n",ed_bots.status,ed_bots.seed_result[0],ed_bots.found_count,ed_bots.found_count?ed_bots.found[0].message:"-",ed_bots.done);CHECK(ed_bots.seed_count==1&&ed_bots.seed_result[0]==1);
    Frame();Frame();CHECK(Seen("ts.reg",0));
    // Tasma.
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};static const int roles[2]={SH_ROLE_CODE,SH_ROLE_TEST};
     for(int k=0;k<3;++k)for(int m=0;m<2;++m)for(int tab=0;tab<5;++tab){if(m&&tab)continue;GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        sh.role=roles[m];cdv.tab=tab;ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma %d %d %d\n",k,m,tab);CHECK(shu.overflow==0);free(t2.memory);}}
    ShPvStop();sh.screen=SH_START;Frame();free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; programmer role: file, save with compile error line and jump, Ctrl+S, gutter breakpoint stops the live preview on the line with trace and script variables, continue, API search and insert, event template; test role: bot workers play the project's own game, a rule violation is a finding, heat map written, finding replayed in the preview at its moment, added as a regression test that passes after the fix; layouts without overflow.\n",checks);
    return 0;
}
