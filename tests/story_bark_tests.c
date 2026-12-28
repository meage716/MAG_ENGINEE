// Asama 25.6c: ara laflar ve canli degerler. Oda kaydi "bark ad @dialogue.x [yaricap]": oyuncu yakindayken karakter 6 sn'de
// bir 3 sn kendi kendine konusur (baloncuk basinin ustunde, diyalogun satirlari sirayla); uzakta, konusmada ya da ekran
// acikken yok; durum degil (gecmise girmez). Yanlis ad / diyalog oda hatasidir; project_check baglantiyi gorur. Editor:
// nesne panelinde "Ara laf", nesnenin adi degisince kayit da degisir. Senarist alt panelinde Degerler sekmesi: bayrak
// tikla ac/kapat, deger +/-, esya +/- canli onizlemedeki oyunda.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),mag_narrative_error);return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
// Baloncuk: nesnenin ustundeki alanda bubble rengi (FFFDF8) var mi.
static int Bubble(void){if(!Engine_Draw(&buffer))return -1;int n=0;for(int y=0;y<720;++y)for(int x=0;x<1280;++x)n+=(pixels[y*1280+x]&0xFFFFFF)==0xFFFDF8;return n;}
static bool StepUntil(bool shown,int max){for(int i=0;i<max;++i){if((Bubble()>200)==shown)return true;if(!Steps(1))return false;}return false;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-bark-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"teyze")>=0&&EdNewContent(MAG_CONTENT_ITEM,"zil")>=0&&EdAddGameName("uyanik",true)&&EdAddGameName("guven",false));
    int lafi=EdNewDialogue("lafi",EdFindAsset("@character.teyze"));CHECK(lafi>=0);
    CHECK(Write(ed.project.entries[lafi].file,"MAG_DIALOGUE 1\nid|0\nspeaker|@character.teyze\nentry|a\nnode|a|b|Of, dizlerim.\nnode|b|c|Hap içme!\nnode|c|end|Gray geliyor mu?\n"));
    int room=EdFindAsset("@room.start");CHECK(room>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nprop teyze 900 400 60 40 AA6644\nbark teyze @dialogue.lafi 300\n"));
    CHECK(EdReopenProject(NULL));room=EdFindAsset("@room.start");
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"sorun: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    // Oyun: uzakta yok, yakinda 6 sn'de bir 3 sn.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(3));
    CHECK(mag_bark_count==1&&!MagRoomError()[0]);
    CHECK(Place(PLAYER,100,700)&&Steps(1)&&Bubble()<50);                                   // uzak
    {int far_ok=1;for(int i=0;i<400;i+=20){if(Bubble()>200)far_ok=0;CHECK(Steps(20));}CHECK(far_ok);}
    CHECK(Place(PLAYER,880,470)&&StepUntil(true,400));int on=Bubble();fprintf(stderr,"baloncuk %d piksel\n",on);CHECK(on>500);
    CHECK(StepUntil(false,400)&&StepUntil(true,400));                                         // kapanir, yeniden acilir
    {uint64_t t0=Engine_Tick();CHECK(StepUntil(false,400));uint64_t t1=Engine_Tick();fprintf(stderr,"gorunur %llu adim\n",(unsigned long long)(t1-t0));CHECK(t1-t0<=181);}
    // Say acikken yok.
    CHECK(StepUntil(true,400));Say("Merhaba.");CHECK(Steps(1)&&Talking()&&Bubble()<50);
    {GameInput e={0};e.e.is_down=e.e.pressed=true;CHECK(Engine_Step(&e));for(int i=0;i<10&&Talking();++i){GameInput u={0};CHECK(Engine_Step(&u));e.e.pressed=true;CHECK(Engine_Step(&e));}}
    EdStop();
    // Hatali kayit.
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nprop teyze 900 400 60 40 AA6644\nbark yok @dialogue.lafi\n"));
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(2));CHECK(strstr(MagRoomError(),"bark")!=NULL);EdStop();
    // Editor: nesne panelinde Ara laf; ad degisince kayit da.
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nprop teyze 900 400 60 40 AA6644\n"));
    CHECK(EdOpenRoom(room));int p=-1;for(int i=0;i<ed.doc.count;++i)if(!strcmp(ed.doc.props[i].name,"teyze"))p=i;CHECK(p>=0);
    CHECK(EdLvSetObjectRecord("bark","teyze","@dialogue.lafi")&&EdLvSave()&&Has(ed.project.entries[room].file,"bark teyze @dialogue.lafi"));
    CHECK(EdLvRename("teyze","nermin")&&EdLvSave()&&Has(ed.project.entries[room].file,"bark nermin @dialogue.lafi"));
    {GameOffscreenBuffer t={0};t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);ShInput none={0};none.mx=none.my=-1;
     sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;ShFrame(&t,&none,1.0f);ShFrame(&t,&none,1.0f);
     lv.mode=LV_MODE_OBJECTS;lo.panel_tab=0;lo.sel_kind=LO_SEL_PROP;lo.sel=p;ShFrame(&t,&none,1.0f);ShFrame(&t,&none,1.0f);
     {bool found=false;for(f32 y=0;y<=li.content+40&&!found;y+=40){li.scroll=y;ShFrame(&t,&none,1.0f);ShRect r=ShFieldRect(ShId("li.bark",0));found=r.w>10&&r.y>0;}CHECK(found);}
     // Senarist: Degerler sekmesi, onizlemedeki oyunda degistirir.
     sh.role=SH_ROLE_STORY;sh.selected_asset=lafi;for(int i=0;i<40&&(i<3||!mag_started);++i)ShFrame(&t,&none,1.0f);CHECK(mag_started);
     #define PRESS(b) do{ShRect r_=(b);ShInput in=none;in.inside=true;in.mx=r_.x+r_.w*0.5f;in.my=r_.y+r_.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);ShFrame(&t,&none,1.0f);}while(0)
     {ShRect pr=ShFieldRect(ShId("st.ptab",1));fprintf(stderr,"ptab %.0f %.0f %.0f %.0f started %d\n",pr.x,pr.y,pr.w,pr.h,(int)mag_started);}PRESS(ShFieldRect(ShId("st.ptab",1)));CHECK(st.panel_tab==1);
     int flag=MagGameValueId("uyanik"),value=MagGameValueId("guven"),zil=MagContentOrdinal("@item.zil",MAG_CONTENT_ITEM);CHECK(flag>=0&&value>=0&&zil>=0);
     CHECK(ShFieldRect(ShId("st.vflag",0)).w>10);PRESS(ShFieldRect(ShId("st.vflag",0)));CHECK(Get(GAME,flag)==1);
     PRESS(ShFieldRect(ShId("st.vplus",0)));PRESS(ShFieldRect(ShId("st.vplus",0)));CHECK(Get(GAME,value)==2);PRESS(ShFieldRect(ShId("st.vminus",0)));CHECK(Get(GAME,value)==1);
     PRESS(ShFieldRect(ShId("st.iplus",zil)));CHECK(ItemCount(zil)==1);PRESS(ShFieldRect(ShId("st.iminus",zil)));CHECK(ItemCount(zil)==0);
     {u32* q=(u32*)t.memory;for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\story-values.png",q,1700,1000);}
     sh.screen=SH_START;ShFrame(&t,&none,1.0f);free(t.memory);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; barks: speech bubble only near (every 6 s for 3 s), not while talking, bad name is a room error, editor field and rename; live values tab toggles a flag, steps a value and adds/spends an item in the preview game.\n",checks);
    return 0;
}
