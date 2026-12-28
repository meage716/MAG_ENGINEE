// Asama 20.1 kabul: diyalog kodsuz kurulur ve oynar. Bos projede (betik girisi, sablon kodu degismez) karakter, adli
// degerler, gorev ve diyalog editor islemleriyle kurulur: dugum, secenek, baglanti, kosul ve etki adlari listeden
// secilir; konusma oda verisindeki 'talk' kaydiyla nesneye baglanir; oyunda E ile konusulur, secim etkileri uygulanir.
// Metin kimlikleri kararlidir; lore kitabi oyunu (anlati parmak izini) degistirmez.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagNarrativeError(),Error());return 1;}}while(0)
static GameInput Key(bool e,bool d){GameInput in={0};in.e.is_down=in.e.pressed=e;in.d.is_down=d;return in;}
static int Named(int kind,const char* name){static char names[64][64],labels[64][128];int n=EdDlgChoices(kind,names,labels,64);for(int i=0;i<n;++i)if(!strcmp(names[i],name)||!strcmp(labels[i],name))return i;return -1;}
static char names[64][64],labels[64][128];
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-dialogue-%lu",base,GetCurrentProcessId());
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    // Karakter, adli degerler, gorev.
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdAddGameName("trust",false)&&EdAddGameName("door_open",true));
    CHECK(!EdAddGameName("Bad Name",false)&&!EdAddGameName("trust",true));                                             // gecersiz ad, tekrar
    int quest=EdNewQuest("delivery","Teslimat",1);CHECK(quest>=0);
    {EdQuestReward reward[1]={{"add","trust","10"}};CHECK(EdQuestSave(quest,"Teslimat",1,reward,1));EdQuestReward bad[1]={{"add","nope","1"}};CHECK(!EdQuestSave(quest,"Teslimat",1,bad,1));}
    // Adli listeler: kosul/etki adlari buradan secilir.
    CHECK(EdDlgChoices(1,names,labels,64)==1&&!strcmp(names[0],"trust")&&EdDlgChoices(0,names,labels,64)==1&&!strcmp(names[0],"door_open"));
    CHECK(EdDlgChoices(3,names,labels,64)==1&&!strcmp(names[0],"0")&&!strcmp(labels[0],"Teslimat"));
    // Diyalog: grafik islemleri.
    int dialogue=EdNewDialogue("guard",EdFindAsset("@character.guard"));CHECK(dialogue>=0&&ExOpen(dialogue)&&ex.kind==EX_DIALOGUE&&ex_dlg.nodes==1);
    CHECK(ExDlgSetNode(0,"Kapiyi acmami ister misin?"));int n2=ExDlgAddNode(300,40),n3=ExDlgAddNode(300,240);CHECK(n2==1&&n3==2&&!strcmp(ex_dlg.node[1].key,"n2"));
    CHECK(ExDlgSetNode(n2,"Kapi acik. Iyi yolculuklar.")&&ExDlgSetNode(n3,"Once guvenimi kazan."));
    int c1=ExDlgAddChoice(0),c2=ExDlgAddChoice(0),c3=ExDlgAddChoice(0);CHECK(c1==0&&c2==1&&c3==2);
    CHECK(ExDlgSetChoice(c1,"Lutfen ac.",true,false,false)&&ExDlgLinkChoice(c1,"n2"));
    {char v[64],f[64],q[64];strcpy_s(v,64,"trust");strcpy_s(f,64,"door_open");EdDlgChoices(3,names,labels,64);strcpy_s(q,64,names[Named(3,"Teslimat")]);
     CHECK(ExDlgAddRule(c1,"value",v,"ge","0")&&ExDlgAddEffect(c1,"flag",f,"1")&&ExDlgAddEffect(c1,"add",v,"5")&&ExDlgAddEffect(c1,"start",q,"1"));
     CHECK(!ExDlgAddRule(c1,"value","unknown","ge","0")&&ex_dlg.choice[c1].rules==1);                                    // bilinmeyen ad reddedilir
     CHECK(ExDlgSetChoice(c3,"Gizli yol",false,true,false)&&ExDlgAddRule(c3,"value",v,"ge","50")&&ExDlgLinkChoice(c3,"n3"));
     int c4=ExDlgAddChoice(n2);CHECK(c4==3&&ExDlgSetChoice(c4,"Teslim ettim.",true,true,false)&&ExDlgAddRule(c4,"quest",q,"eq","1")&&ExDlgAddEffect(c4,"advance",q,"1"));}
    CHECK(ExDlgSetChoice(c2,"Sonra.",false,false,false)&&ExDlgLinkNode(n2,"end")&&ExDlgMove(0,60,80));
    CHECK(!ExDlgLinkChoice(c2,"nope"));
    // Kararli metin kimlikleri: metin ve konum degisse de anahtarlar ayni.
    static char before[16384],after[16384];CHECK(ExSave());CHECK(EdTextTable(before,sizeof(before))==9&&strstr(before,"dialogue.guard/c1\tLutfen ac."));
    CHECK(ExDlgSetNode(n2,"Kapi acildi. Iyi yolculuklar.")&&ExDlgMove(n2,320,60)&&ExSave()&&EdTextTable(after,sizeof(after))==9&&strstr(after,"dialogue.guard/n2\tKapi acildi."));
    // Silme: dugum silinince ona giden baglar 'end' olur; geri al geri getirir.
    CHECK(ExDlgDeleteNode(n3)&&ex_dlg.nodes==2&&!strcmp(ex_dlg.choice[c3].next,"end")&&ExHistory(false)&&ex_dlg.nodes==3&&!strcmp(ex_dlg.choice[c3].next,"n3"));
    {static char text[EX_BYTES];strcpy_s(text,sizeof(text),ex.text);CHECK(strstr(text,"condition|c1|value|trust|ge|0")&&strstr(text,"effect|c1|flag|door_open|1")&&strstr(text,"effect|c1|start|0|1")&&strstr(text,"#@pos|n2|320|60"));}
    CHECK(ExSave());ex.active=false;
    // Odaya nesne ve konusma baglantisi (veri).
    int room=EdFindAsset("@room.start");CHECK(room>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop guard 236 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text));}
    CHECK(EdBindTalk(room,"guard",dialogue)&&!EdBindTalk(room,"ghost",dialogue));
    // Lore: oyunu degistirmez.
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room)&&EdPlay(1280,720));CHECK(Engine_Start(1280,720)&&mag_narrative.enabled);
    static MnDefinitions defs;CHECK(MnLoadDefinitions(&defs));uint64_t print=defs.fingerprint;EdStop();
    CHECK(EdLoreSet("character","@character.guard",NULL,"Kirk yildir nobette.")&&EdLoreSet("entry","sehir","Sehir","Sisli bir liman.")&&EdLoreLoad()&&ed_lore_count==2);
    CHECK(EdLoreSet("entry","sehir","Sehir","Sisli, ruzgarli bir liman.")&&EdLoreLoad()&&ed_lore_count==2&&EdFindAsset("@lore.book")>=0);
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));CHECK(MnLoadDefinitions(&defs)&&defs.fingerprint==print);
    // Oyna: bekciye yuru, E ile konus, secimi uygula.
    for(int t=0;t<12;++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));}
    for(int t=0;t<6&&!TalkActive();++t){GameInput in=Key((t%2)==0,false);CHECK(Engine_Step(&in));}
    CHECK(TalkActive()&&!strcmp(TalkNode(),"n1"));
    for(int t=0;t<40&&!TalkWaiting();++t){GameInput in=Key((t%2)==0,false);CHECK(Engine_Step(&in));}
    CHECK(TalkWaiting()&&ChoiceCount()==2&&!strcmp(ChoiceAt(0),"c1")&&!strcmp(ChoiceAt(1),"c2"));                            // gizli secenek gorunmez
    {GameInput in=Key(true,false);CHECK(Engine_Step(&in));}
    CHECK(Get(GAME,MagGameValueId("trust"))==5&&Get(GAME,MagGameValueId("door_open"))==1&&Quest(0)==1&&!strcmp(TalkNode(),"n2"));
    for(int t=0;t<40&&TalkActive();++t){GameInput in=Key((t%2)==1,false);CHECK(Engine_Step(&in));}
    CHECK(!TalkActive()&&Quest(0)==2&&Get(GAME,MagGameValueId("trust"))==15);EdStop(); // teslim: gorev biter, odul +10
    // Metin tablosu ve proje denetimi.
    CHECK(EdExportTexts());{wchar_t path[1024];static char text[16384];CHECK(MagEditorAssetPath("lang/tum_metinler.tsv",path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"quest.delivery/title\tTeslimat")&&strstr(text,"character.guard/name\tGUARD"));}
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s:%d %s\n",ed_problems[i].file,ed_problems[i].line,ed_problems[i].text);CHECK(ed_problem_errors==0);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; dialogue editor: codeless dialogue (nodes, choices, named conditions and effects, quest, talk record) plays; stable text ids; lore does not change the game.\n",checks);
    return 0;
}
