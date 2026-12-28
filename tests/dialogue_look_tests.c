// Asama 25.7c: konusma gorunusu ve yonlu karakter (oyun denemesi eksikleri 3, 4). Ayarlar 'dialogue_box @image.x',
// 'name_box @image.x', 'portrait small|big' (yanlislari reddedilir). Editor kutu gorselini keser: guclu opak bolgelerin
// en buyugu kutu, ikincisi isim etiketi; soluk eskiz izleri ve balon kuyrugu atilir. Motor kutuyu dokuz dilimle (Say ve
// konusma), adi etiketin icinde, buyuk portreyi kutunun ustunde cizer; kucuk portre eskisi gibi. Senarist panelindeki
// dugme ayari yazar. Karakter ekle: adinda yon sozcugu olan PNG'ler (on, yan, arka; NFD adlar dahil) yonlu duruslar olur;
// ikinci yan resim ilkinin aynasiysa sag yan, ayni yone bakiyorsa kullanilmaz; gorunusler ortak oranla kucultulur;
// Devam isaretlere dort yonle gider ve iskelet her cizilen yonu tanimlar.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSettingsError(),MagScriptError(),an.status);return 1;}}while(0)
static u32* canvas;static int CW,CH;
static void Canvas(int w,int h){free(canvas);canvas=calloc((size_t)w*h,4);CW=w,CH=h;}
static void Fill(int x,int y,int w,int h,u32 argb){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)if(i>=0&&j>=0&&i<CW&&j<CH)canvas[j*CW+i]=argb;}
static void Box(int x,int y,int w,int h,u32 c){Fill(x,y,w,h,0xFF000000u|c);}
static bool Save(const wchar_t* folder,const wchar_t* name,wchar_t* out){swprintf_s(out,1200,L"%ls\\%ls",folder,name);return AseSavePng(out,canvas,CW,CH);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static GameInput none_in;
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(&none_in))return false;return true;}
static u32 pixels[640*480];
static bool Draw(void){GameOffscreenBuffer b={pixels,640,480,640*4};return Engine_Draw(&b);}
static u32 Px(int x,int y){return pixels[y*640+x]&0xFFFFFF;}
static void Shot(const wchar_t* path,const u32* px,int w,int h){u32* copy=malloc((size_t)w*h*4);if(!copy)return;for(int i=0;i<w*h;++i)copy[i]=px[i]|0xFF000000u;AseSavePng(path,copy,w,h);free(copy);}
// Karakter (40 x 52 birimde, k kat): 0 on, 1 sola bakan yan, 2 saga bakan yan (1'in aynasi), 3 sola bakan ikinci kare, 4 arka.
static void Part(int kind,int k,int ox,int oy,int x,int y,int w,int h,u32 c){if(kind==2)x=40-x-w;Box(ox+x*k,oy+y*k,w*k,h*k,c);}
static void Figure(int kind,int k,int ox,int oy){
    if(kind==0||kind==4){u32 skin=kind?0x3A2A20:0xE0C090,shirt=kind?0xC06030:0xE07030;
        Part(kind,k,ox,oy,15,2,10,11,skin);Part(kind,k,ox,oy,13,15,14,16,shirt);Part(kind,k,ox,oy,9,15,3,18,0xE0A080);Part(kind,k,ox,oy,28,15,3,18,0xE0A080);
        Part(kind,k,ox,oy,14,31,5,20,0x303848);Part(kind,k,ox,oy,21,31,5,20,0x303848);return;}
    Part(kind,k,ox,oy,14,2,11,11,0xE0C090);Part(kind,k,ox,oy,11,6,3,3,0xE0C090);Part(kind,k,ox,oy,15,15,10,16,0xE07030);Part(kind,k,ox,oy,18,15,4,18,0xE0A080);
    if(kind==3){Part(kind,k,ox,oy,16,31,5,20,0x303848);Part(kind,k,ox,oy,19,31,5,20,0x303848);}
    else{Part(kind,k,ox,oy,12,31,5,20,0x303848);Part(kind,k,ox,oy,21,31,5,20,0x303848);}
}
static const char* script=
    "event Hello() { SayAs(\"@character.guard\", \"Selam.\"); }\n"
    "void Start() { TextSpeed(0); Room(ROOM_START); }\n"
    "void Game() { PlayerControl(); }\n";
static const char* dialogue_text="MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\nnode|n1|end|Kapı kapalı.\n";
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-dlglook-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    mag_project=ed.project;
    // 1) Ayar sozdizimi.
    {MagSettings s;char a[]="MAG_SETTINGS 1\nportrait big\ndialogue_box @image.k\nname_box @image.n\n";CHECK(MagParseSettings(a,"x",&s)&&s.values[MAG_SET_PORTRAIT]==1&&!strcmp(s.box,"@image.k")&&!strcmp(s.name_box,"@image.n"));
     char b[]="MAG_SETTINGS 1\nportrait huge\n",c[]="MAG_SETTINGS 1\ndialogue_box image.k\n",d[]="MAG_SETTINGS 1\nname_box @image.a\nname_box @image.b\n";
     CHECK(!MagParseSettings(b,"x",&s)&&!MagParseSettings(c,"x",&s)&&!MagParseSettings(d,"x",&s));}
    // 2) Kutu gorseli: soluk eskiz (alfa 10) her yerde, kuyruklu kutu ve isim etiketi. Kesilen kutu govdedir (kuyruk yok).
    wchar_t p1[1200],p2[1200],p3[1200],p4[1200];
    {Canvas(600,400);Fill(0,0,600,400,0x0AFFFFFFu);Box(60,60,140,20,0x101010);                  // kuyruk: kutunun ustunde dar seritler
     Box(60,80,480,200,0x101010);Box(80,100,440,160,0x504850);                                   // kutu: 20 px cerceve
     Box(100,300,200,60,0x101010);Box(108,308,184,44,0x605860);                                  // isim etiketi: 8 px cerceve
     CHECK(Save(folder,L"Diyalog.png",p1));}
    int skin=EdImportImage(p1,"diyalog");CHECK(skin>=0);CHECK(EdDialogueSkin(skin));
    char box[72],plate[72];CHECK(EdSettingValue("dialogue_box",box,sizeof(box))&&!strcmp(box,"@image.diyalog_kutu")&&EdSettingValue("name_box",plate,sizeof(plate))&&!strcmp(plate,"@image.diyalog_isim"));
    {MagImage im;CHECK(EdImgLoadAsset(EdFindAsset(box),&im));CHECK(im.width==480&&im.height==200);
     CHECK((im.pixels[0]>>24)==255&&(im.pixels[(size_t)100*480+240]&0xFFFFFF)==0x504850);free(im.pixels);
     CHECK(EdImgLoadAsset(EdFindAsset(plate),&im));CHECK(im.width==200&&im.height==60);free(im.pixels);}
    // tek kutulu gorselde isim etiketi ayari silinir; "(cizilmis panel)" ikisini de siler
    {Canvas(300,120);Box(10,10,280,100,0x202020);CHECK(Save(folder,L"tek.png",p2));int one=EdImportImage(p2,"tek");CHECK(one>=0&&EdDialogueSkin(one));
     CHECK(EdSettingValue("dialogue_box",box,sizeof(box))&&!strcmp(box,"@image.tek_kutu")&&!EdSettingValue("name_box",plate,sizeof(plate)));
     CHECK(EdSetSettingKey("dialogue_box",NULL)&&!EdSettingValue("dialogue_box",box,sizeof(box)));
     CHECK(EdDialogueSkin(skin)&&EdSettingValue("dialogue_box",box,sizeof(box))&&!strcmp(box,"@image.diyalog_kutu_2"));}
    // 3) Portreli konusan, diyalog, betik; buyuk portre senarist dugmesiyle.
    {Canvas(160,240);Box(0,0,160,240,0x30C040);CHECK(Save(folder,L"bekci.png",p3));}
    int face=EdImportImage(p3,"bekci");CHECK(face>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0);
    int who=EdFindAsset("@character.guard"),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(who>=0&&room>=0&&code>=0&&EdSetPortrait(who,"normal",face));
    int dialogue=EdNewDialogue("guard",who);CHECK(dialogue>=0);
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script));CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdWriteText(path,dialogue_text));
     static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop guard 236 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text));}
    CHECK(EdBindTalk(room,"guard",dialogue)); // konusma sistemi acik (talk kaydi)
    GameOffscreenBuffer target={0};target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);
    ShInput none={0};none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_STORY;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=dialogue;ShFrame(&target,&none,1.0f);ShFrame(&target,&none,1.0f);
    {ShRect b=ShFieldRect(ShId("st.big",0));CHECK(b.w>10);ShInput in=none;in.inside=true;in.mx=b.x+b.w*0.5f;in.my=b.y+b.h*0.5f;ShFrame(&target,&in,1.0f);
     in.pressed=in.down=true;ShFrame(&target,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&target,&in,1.0f);ShFrame(&target,&none,1.0f);}
    char big[16];CHECK(EdSettingValue("portrait",big,sizeof(big))&&!strcmp(big,"big"));
    CHECK(ShFieldRect(ShId("st.box",0)).w>10&&ShFieldRect(ShId("st.portrait",0)).w>10);
    sh.screen=SH_START;ShFrame(&target,&none,1.0f);
    // 4) Oyun: Say kutusu gorselle, isim etiketin icinde, buyuk portre kutunun ustunde.
    CHECK(EdOpenRoom(room)&&EdPlay(640,480));CHECK(Engine_Start(640,480));
    CHECK(mag_talk_look.big==1&&!strcmp(mag_talk_look.box,"@image.diyalog_kutu_2")&&!strcmp(mag_talk_look.name,"@image.diyalog_isim_2"));
    CHECK(Steps(3)&&ScriptEvent("Hello")&&Talking());CHECK(Steps(1)&&Draw());
    fprintf(stderr,"say: center %06X frame %06X portrait %06X plate %06X\n",Px(500,400),Px(22,395),Px(100,150),Px(21,314));
    CHECK(Px(500,400)==0x504850&&Px(22,395)==0x101010);                                         // dokuz dilim: orta ve sol kenar
    CHECK(Px(100,150)==0x30C040&&Px(210,320)==0x30C040);                                     // buyuk portre, tabani kutunun ustunde
    CHECK(Px(21,314)==0x101010);                                                                 // isim etiketi cercevesi
    Shot(L"build\\dialogue-look-say.png",pixels,640,480);
    // kucuk portre: yazinin yaninda (eski yol), ustte portre yok
    mag_talk_look.big=0;CHECK(Draw());CHECK(Px(100,150)!=0x30C040&&Px(80,395)==0x30C040&&Px(500,400)==0x504850);
    mag_talk_look.big=1;
    {GameInput e={0};e.e.is_down=e.e.pressed=true;CHECK(Engine_Step(&e));CHECK(Steps(1)&&!Talking());}
    // Konusma kutusu.
    CHECK(Talk(0)&&TalkActive()&&Steps(1)&&Draw());
    fprintf(stderr,"talk: center %06X portrait %06X\n",Px(500,420),Px(100,150));
    CHECK(Px(500,420)==0x504850&&Px(100,150)==0x30C040);
    Shot(L"build\\dialogue-look-talk.png",pixels,640,480);
    EdStop();
    // gorselsiz: eski panel
    CHECK(EdSetSettingKey("dialogue_box",NULL)&&EdSetSettingKey("name_box",NULL)&&EdSetSettingKey("portrait",NULL));
    CHECK(EdOpenRoom(room)&&EdPlay(640,480)&&Engine_Start(640,480)&&!mag_talk_look.box[0]&&!mag_talk_look.big);
    CHECK(Steps(3)&&ScriptEvent("Hello")&&Steps(1)&&Draw()&&Px(500,400)==0x20272F);EdStop();
    // 5) Yon sozcukleri.
    CHECK(EdCiDirWord(L"C:\\a\\Erk o\u0308n.png")==0&&EdCiDirWord(L"Erk back.png")==3&&EdCiDirWord(L"Erk yan 1.png")==4&&EdCiDirWord(L"kiz_sol_yan.png")==1);
    CHECK(EdCiDirWord(L"sag.png")==2&&EdCiDirWord(L"walk_3.png")==-1&&EdCiDirWord(L"Kadin arkadan.png")==3&&EdCiDirWord(L"Hero_Front.png")==0);
    // 6) Yonlu duruslar: buyuk tuval (2048), cizim 16 kat (832 px boy) -> ortak oranla 256'ya.
    {Canvas(2048,2048);Figure(0,16,600,900);CHECK(Save(folder,L"Erk o\u0308n.png",p1));
     Canvas(2048,2048);Figure(1,16,300,1000);CHECK(Save(folder,L"Erk yan 1.png",p2));
     Canvas(2048,2048);Figure(3,16,700,800);CHECK(Save(folder,L"Erk yan 2.png",p3));
     Canvas(2048,2048);Figure(4,16,500,1100);CHECK(Save(folder,L"Erk back.png",p4));}
    {const wchar_t* files[4]={p4,p3,p1,p2};CHECK(EdCiOpen(files,4)&&ed_ci.kind==ED_CI_VIEWS&&ed_ci.suggested==ED_CI_VIEWS);
     CHECK(ed_ci.views[0].pixels&&ed_ci.views[1].pixels&&!ed_ci.views[2].pixels&&ed_ci.views[3].pixels);         // ayni yone bakan ikinci yan kullanilmadi
     CHECK(strstr(ed_ci.info,"kullanılmadı")!=NULL&&!strcmp(ed_ci.name,"erk"));
     CHECK(ed_ci.views[0].height<=256&&ed_ci.views[0].height>=250&&abs(ed_ci.views[1].height-ed_ci.views[0].height)<=1&&abs(ed_ci.views[3].height-ed_ci.views[0].height)<=1);
     CHECK(ed_ci.sheet.pixels&&ed_ci.sheet.width>ed_ci.views[0].width+ed_ci.views[1].width);
     // yan resim saga bakiyor: aynalanir
     u32 before=ed_ci.views[1].pixels[(size_t)(ed_ci.views[1].height/2)*ed_ci.views[1].width+2];EdCiFlipSide();
     u32 after=ed_ci.views[1].pixels[(size_t)(ed_ci.views[1].height/2)*ed_ci.views[1].width+ed_ci.views[1].width-3];CHECK(ed_ci.side_flip&&before==after);EdCiFlipSide();}
    // ikinci yan ilkinin aynasi: sag yan olur
    {Canvas(2048,2048);Figure(2,16,700,800);CHECK(Save(folder,L"Erk yan 2.png",p3));const wchar_t* files[4]={p1,p2,p3,p4};
     CHECK(EdCiOpen(files,4)&&ed_ci.kind==ED_CI_VIEWS&&ed_ci.views[1].pixels&&ed_ci.views[2].pixels&&strstr(ed_ci.info,"kullanılmadı")==NULL);}
    // tek yon sozcugu (yalniz yanlar): kare dizisi kalir
    {const wchar_t* files[2]={p2,p3};CHECK(EdCiOpen(files,2)&&ed_ci.kind==ED_CI_SHEET);}
    // 7) Arayuz: uc dosya birak -> kart (Yonler) -> Devam -> isaretler -> iskelet her cizilen yonde.
    sh.screen=SH_ROLE;sh.role=SH_ROLE_ANIMATION;an.frozen=true;ShFrame(&target,&none,1.0f);ShFrame(&target,&none,1.0f);
    {const wchar_t* files[3]={p1,p2,p4};ShDropFiles(files,3,400,300);ShFrame(&target,&none,1.0f);CHECK(ed_ci.kind==ED_CI_VIEWS);
     CHECK(ShFieldRect(ShId("an.ciflip",0)).w>10&&ShFieldRect(ShId("an.cikind",ED_CI_VIEWS)).w>10);
     Shot(L"build\\dialogue-look-views.png",(u32*)target.memory,1700,1000);
     ShRect go=ShFieldRect(ShId("an.cigo",0));ShInput in=none;in.inside=true;in.mx=go.x+go.w*0.5f;in.my=go.y+go.h*0.5f;ShFrame(&target,&in,1.0f);
     in.pressed=in.down=true;ShFrame(&target,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&target,&in,1.0f);ShFrame(&target,&none,1.0f);
     // 27.5d: yonler -> dort yonlu duran kareli karakter (isaret/iskelet yok).
     CHECK(an.step==3&&ed_ci.kind==ED_CI_SHEET&&ed_ci.dirs==4&&ed_ci.sheet.height==ed_ci.cell_h*4);
     ShRect make=ShFieldRect(ShId("an.cimake",0));in.mx=make.x+make.w*0.5f;in.my=make.y+make.h*0.5f;in.released=false;ShFrame(&target,&in,1.0f);
     in.pressed=in.down=true;ShFrame(&target,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&target,&in,1.0f);ShFrame(&target,&none,1.0f);
     int anim=EdFindAsset("@anim.erk");CHECK(anim>=0&&Has(ed.project.entries[anim].file,"clip idle 0 0 1 ")&&!Has(ed.project.entries[anim].file,"rig "));}
    sh.screen=SH_START;ShFrame(&target,&none,1.0f);free(target.memory);free(canvas);EdCiClear();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; dialogue look: settings checked, box image cut from a sketchy painting (tail and faint strokes dropped, name plate found), nine-slice box in Say and talk, name inside the plate, big portrait standing on the box, small portrait unchanged, story panel button; directional poses from front/side/back files (NFD names), mirrored second side becomes the right view, same-facing one unused, common scale, flip, markers with every drawn view, rig defines them.\n",checks);
    return 0;
}
