// Asama 20 kabul (eski 16): boş projeden yalniz Asama 20 araclariyla kurulan bolum.
// Kapi olayi -> ara sahne (bekleme) -> kosullu konusma (cepte para varsa) -> en az uc sonuclu secim; uc sonuc film seridiyle
// uc dalda (secim degistirilir, dallar karsilastirilir). Cift odul: statik analiz dosya:satirla, senaryo ilk ihlalde
// (komut satiri ve adim); duzeltilince ikisi de temiz. Yalniz lore degisikligi oyunu degistirmez: ayni girdiler ayni iz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSaveError(),StoryText(),mag_narrative_error);return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static GameInput tape[8192];static int tape_n;
static bool TStep(bool e,bool left,bool right){GameInput in={0};in.e.is_down=in.e.pressed=e;in.a.is_down=left;in.d.is_down=right;if(tape_n<8192)tape[tape_n++]=in;return Engine_Step(&in);}
static bool TWalk(bool left,int frames){for(int i=0;i<frames;++i)if(!TStep(false,left,!left))return false;return true;}
static bool TWait(int frames){for(int i=0;i<frames;++i)if(!TStep(false,false,false))return false;return true;}
static bool TTap(void){return TStep(true,false,false)&&TStep(false,false,false);}
static int Pump(void){int frames=0;for(;frames<100000&&(SaveBusy()||StoryBusy());++frames){MagServiceSave(&buffer);MagStoryService();}return SaveBusy()||StoryBusy()||MagSaveError()[0]?-1:frames;}
static uint64_t Digest(void){MagTrace t=MagCaptureTrace();return MagTraceDigest(&t);}
static const EdProblem* Problem(const char* text){for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,text))return &ed_problems[i];return NULL;}
static const char* script=
    "event GiveCoin() { AddItem(ITEM_COIN, 1); }\n"
    "void Start() { TextSpeed(40); Room(ROOM_START); }\n"
    "void Game() { PlayerControl(); }\n"
    "\n"
    "// @cutscene Kapi\n"
    "event Knock() {\n"
    "    Cutscene(true);\n"
    "    SayAs(\"@character.guard\", \"{mood normal}Tak tak...\");\n"
    "    wait until !Talking();\n"
    "    wait 500;\n"
    "    Cutscene(false);\n"
    "    if (ItemCount(ITEM_COIN) > 0) { Talk(0); } else { Say(\"Kimse açmadı.\"); }\n"
    "}\n";
static const char* Scenario(bool fixed){return fixed?"MAG_SCENARIO 1\nalways|item|0|le|1\ntalk|0\nchoose|c4\nclose\ntalk|0\nblocked|c4\nchoose|c3\nclose\n"
                                                     :"MAG_SCENARIO 1\nalways|item|0|le|1\ntalk|0\nchoose|c4\nclose\ntalk|0\nchoose|c4\nclose\n";}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],png[2][1024];
    CHECK(GetTempPathW(1024,base)>0&&GetFullPathNameW(L"data\\sprites\\desk.png",1024,png[0],NULL)&&GetFullPathNameW(L"data\\sprites\\cabinet.png",1024,png[1],NULL));
    swprintf_s(folder,1100,L"%lsmag-stage20-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    // --- Kurulum: yalniz editor islemleri ---
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {wchar_t dir[1200],path[1300];swprintf_s(dir,1200,L"%ls\\data\\portraits",folder);CHECK(CreateDirectoryW(dir,NULL));
     swprintf_s(path,1300,L"%ls\\normal.png",dir);CHECK(CopyFileW(png[0],path,FALSE));swprintf_s(path,1300,L"%ls\\angry.png",dir);CHECK(CopyFileW(png[1],path,FALSE));}
    CHECK(EdProjectAppend("image image.guard_normal portraits/normal.png")&&EdProjectAppend("image image.guard_angry portraits/angry.png"));
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"coin")>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdAddGameName("trust",false)&&EdAddGameName("gate_open",true));
    int guard=EdFindAsset("@character.guard"),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(guard>=0&&room>=0&&code>=0);
    CHECK(EdSetPortrait(guard,"normal",EdFindAsset("@image.guard_normal"))&&EdSetPortrait(guard,"angry",EdFindAsset("@image.guard_angry")));          // 20.3
    // Diyalog grafigi (20.1): dort secenek; ucu ayri sonuca gider, dorduncusu bilerek hatali (tekrarlanabilir odul).
    int dialogue=EdNewDialogue("guard",guard);CHECK(dialogue>=0&&ExOpen(dialogue)&&ex.kind==EX_DIALOGUE);
    static char names[64][64],labels[64][128];CHECK(EdDlgChoices(2,names,labels,64)==1);char coin[64];strcpy_s(coin,64,names[0]);
    CHECK(ExDlgSetNode(0,"{mood angry}Kim o? {pause 200}{shake}Geç saat!{/shake}"));
    int n2=ExDlgAddNode(320,40),n3=ExDlgAddNode(320,200),n4=ExDlgAddNode(320,360);CHECK(n2==1&&n3==2&&n4==3);
    CHECK(ExDlgSetNode(n2,"{mood normal}Geç bakalım.")&&ExDlgSetNode(n3,"Belki yarın.")&&ExDlgSetNode(n4,"{wave}Defol!{/wave}"));
    int c1=ExDlgAddChoice(0),c2=ExDlgAddChoice(0),c3=ExDlgAddChoice(0),c4=ExDlgAddChoice(0);CHECK(c1==0&&c4==3);
    CHECK(ExDlgSetChoice(c1,"Rüşvet ver.",false,false,false)&&ExDlgAddRule(c1,"item",coin,"ge","1")&&ExDlgAddEffect(c1,"take",coin,"1")&&ExDlgAddEffect(c1,"flag","gate_open","1")&&ExDlgLinkChoice(c1,"n2"));
    CHECK(ExDlgSetChoice(c2,"Yalvar.",true,false,false)&&ExDlgAddEffect(c2,"add","trust","1")&&ExDlgLinkChoice(c2,"n3"));
    CHECK(ExDlgSetChoice(c3,"Kapıyı tekmele.",false,false,false)&&ExDlgLinkChoice(c3,"n4"));
    CHECK(ExDlgSetChoice(c4,"Bahşiş iste.",false,false,false)&&ExDlgAddEffect(c4,"give",coin,"1"));                                 // hata: her seferinde para
    CHECK(!ExDlgSetNode(n4,"{mood happy}Defol!"));CHECK(ExSave());ex.active=false;                                                 // bilinmeyen duygu reddedilir
    // Kapi olayi, sandik ve ara sahne (20.2): sahne gorunumunde bekleme 500 -> 400; taninmayan satirlar korunur.
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));char* door=strstr(text,"door right 450 @room.second");CHECK(door);
     static char out[32768];size_t at=(size_t)(door-text);memcpy(out,text,at);out[at]=0;strcat_s(out,sizeof(out),"door left 450 @room.second use Knock");strcat_s(out,sizeof(out),door+strlen("door right 450 @room.second"));
     strcat_s(out,sizeof(out),"prop chest 330 410 40 24 AABBCC\non chest use GiveCoin\nprop post 1400 410 30 24 AABBCC\n");CHECK(EdWriteText(path,out));}
    CHECK(EdBindTalk(room,"post",dialogue));                                                                          // anlati yuklenir; oyuncu kapidan konusur
    {static EdSceneInfo scenes[4];static EdSceneStep steps[32];CHECK(ExOpen(code)&&EdSceneList(ex.text,scenes,4)==1&&!strcmp(scenes[0].name,"Knock"));
     int n=EdSceneSteps(ex.text,&scenes[0],steps,32),wait=-1;CHECK(n==6&&steps[0].kind==SCN_LOCK&&steps[1].kind==SCN_CODE&&steps[2].kind==SCN_WAIT_UNTIL&&steps[4].kind==SCN_UNLOCK&&steps[5].kind==SCN_CODE);
     for(int i=0;i<n;++i)if(steps[i].kind==SCN_WAIT)wait=i;CHECK(wait==3);strcpy_s(steps[wait].a,sizeof(steps[wait].a),"400");CHECK(ExSceneSet(0,steps,n)&&strstr(ex.text,"    wait 400;\n")&&strstr(ex.text,"SayAs(\"@character.guard\"")&&ExSave());ex.active=false;}
    // --- Oyun: kapi -> ara sahne -> kosullu konusma ---
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&mag_narrative.enabled);
    tape_n=0;CHECK(TWalk(true,70));CHECK(TTap()&&mag_cutscene&&Talking()&&TextTyping()&&mag_present.say_speaker==guard);           // kapi olayi: kilit, portreli konusma
    for(int i=0;i<8&&mag_cutscene;++i)CHECK(TTap());CHECK(TWait(40)&&!mag_cutscene&&Talking()&&!TalkActive()&&strstr(mag_dialog,"Kimse"));   // parasiz: konusma yok
    for(int i=0;i<6&&Talking();++i)CHECK(TTap());CHECK(!Talking());
    for(int i=0;i<120&&MagPlayerX()<262;++i)CHECK(TWalk(false,1));CHECK(TTap()&&ItemCount(0)==1);                                  // sandik: para
    CHECK(TWalk(true,90)&&TTap()&&mag_cutscene);for(int i=0;i<8&&mag_cutscene;++i)CHECK(TTap());
    for(int i=0;i<60&&!TalkActive();++i)CHECK(TWait(1));CHECK(TalkActive()&&TextTyping()&&!strcmp(TalkNode(),"n1"));               // bekleme sonra kosullu konusma
    CHECK(TTap()&&!TextTyping()&&TalkWaiting()&&ChoiceCount()==4&&!strcmp(ChoiceAt(0),"c1")&&ChoiceAvailable("c1"));
    CHECK(TTap()&&!strcmp(TalkNode(),"n2"));for(int i=0;i<6&&TalkActive();++i)CHECK(TTap());CHECK(!TalkActive()&&TWait(60));
    CHECK(MagFlag(0)&&MagValue(0)==0&&ItemCount(0)==0);                                                                           // sonuc A: kapi acik
    uint64_t digest=Digest();int recorded=tape_n;
    // --- Uc sonuc: film seridi (20.4), ayni anda farkli secim, uc dal ---
    MagStoryMoment m;CHECK(StoryMoments(0)==1&&StoryMomentAt(0,&m)&&!strcmp(m.choice,"c1"));
    CHECK(StoryRetake(0,"c2","Yalvar")&&Pump()>=0&&strstr(StoryText(),"yeniden yürütüldü")&&!MagFlag(0)&&MagValue(0)==1&&ItemCount(0)==1);   // sonuc B
    CHECK(ReplaySelect(1)&&Pump()>=0&&StoryMoments(0)==1&&StoryRetake(0,"c3","Tekme")&&Pump()>=0&&!MagFlag(0)&&MagValue(0)==0&&ItemCount(0)==1);  // sonuc C
    CHECK(ReplayCount()==3&&StoryCompare(2,3)==(int)m.step&&strstr(StoryText(),"A 'c2'")&&strstr(StoryText(),"B 'c3'")&&strstr(StoryText(),"add"));
    CHECK(StoryCompare(1,2)==(int)m.step&&strstr(StoryText(),"take")&&strstr(StoryText(),"flag"));
    EdStop();
    // --- Yalniz lore: ayni girdiler ayni iz; diyalog metni degisince parmak izi degisir ---
    static MnDefinitions defs;CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&MnLoadDefinitions(&defs));uint64_t print=defs.fingerprint;EdStop();
    CHECK(EdLoreSet("character","@character.guard",NULL,"Kırk yıldır aynı kapıda.")&&EdLoreSet("entry","kapi","Kapı","Eski şehrin kuzey kapısı."));
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&MnLoadDefinitions(&defs)&&defs.fingerprint==print);
    for(int i=0;i<recorded;++i)CHECK(Engine_Step(&tape[i]));CHECK(Digest()==digest&&MagFlag(0));EdStop();
    CHECK(ExOpen(dialogue)&&ExDlgSetNode(n3,"Belki öbür gün.")&&ExSave());ex.active=false;
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&MnLoadDefinitions(&defs)&&defs.fingerprint!=print);EdStop();
    // --- Cift odul: statik analiz (dosya:satir) ve senaryo ilk ihlalde ---
    int c4_line=0;{wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdRead(path,text,sizeof(text)));
     int line=1;for(char* p=text;*p;++p){if(!strncmp(p,"choice|n1|c4|",13)){c4_line=line;break;}if(*p=='\n')++line;}CHECK(c4_line>0);}
    ed.links_stale=true;EdRefreshLinks();{const EdProblem* p=Problem("reward can be given twice: choice 'c4'");CHECK(p&&p->error&&!strcmp(p->file,"story/guard_talk.mag")&&p->line==c4_line);}
    {static MnScenario s;static char text[512];strcpy_s(text,sizeof(text),Scenario(false));CHECK(MnParseScenario(text,&s));
     CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));MnResult r=MnRunScenario(&s);
     CHECK(r.status==1&&r.line==2&&r.command==7&&strstr(r.message,"actual 2")&&strstr(r.message,"command line 7"));              // degismez satir 2; ilk bozan ikinci 'choose c4' (satir 7)
     CHECK(ItemCount(0)==0&&!TalkActive());EdStop();}                                                                             // senaryo oyunu geri birakir
    CHECK(ExOpen(dialogue)&&ExDlgSetChoice(c4,"Bahşiş iste.",true,false,false)&&ExSave());ex.active=false;                         // duzeltme: bir kez
    ed.links_stale=true;EdRefreshLinks();CHECK(!Problem("reward can be given twice"));
    {static MnScenario s;static char text[512];strcpy_s(text,sizeof(text),Scenario(true));CHECK(MnParseScenario(text,&s));
     CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));MnResult r=MnRunScenario(&s);CHECK(r.status==0&&strstr(r.message,"PASS"));EdStop();}
    for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; stage 20 acceptance: door event -> cutscene wait -> conditional talk -> three outcomes as three storyboard branches (compared), double reward caught statically and at its first violation, lore-only change keeps the game identical.\n",checks);
    return 0;
}
