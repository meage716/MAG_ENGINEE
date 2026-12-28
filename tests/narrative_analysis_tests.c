// Asama 18.2: anlati analizi (tools/narrative_analysis.c) ve editorde Sorunlar paneli. Bilerek bozulmus diyalog
// orneklerindeki hatalar oyun calistirilmadan, dogru dosya ve satirla bulunur; temiz diyalog bulgu uretmez.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static wchar_t root[1100],data[1200];
static bool Put(const char* file,const char* text){
    wchar_t path[1400];if(swprintf_s(path,1400,L"%ls\\%hs",data,file)<0)return false;for(wchar_t* c=path;*c;++c)if(*c==L'/')*c=L'\\';
    wchar_t dir[1400];wcscpy_s(dir,1400,path);wchar_t* slash=wcsrchr(dir,L'\\');if(slash){*slash=0;CreateDirectoryW(dir,NULL);}
    FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;
}
static MagContentGraph graph;static MnDefinitions defs;
static const MagGraphFinding* Found(const char* text){for(int i=0;i<graph.finding_count;++i)if(strstr(graph.findings[i].text,text))return &graph.findings[i];return NULL;}
static const EdProblem* Problem(const char* text){for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,text))return &ed_problems[i];return NULL;}
static void Analyze(void){MagGraphFree(&graph);MagDataSession(false);mag_project=ed.project;memset(&defs,0,sizeof(defs));if(MnLoadDefinitions(&defs)){MagBuildContentGraph(&graph);MagAnalyzeNarrative(&graph,&defs);}}
int main(void){
    int checks=0;wchar_t base[1024],manifest[1300];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1100,L"%lsmag-narrative-%lu",base,GetCurrentProcessId());swprintf_s(data,1200,L"%ls\\data",root);CHECK(CreateDirectoryW(root,NULL)&&CreateDirectoryW(data,NULL));
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.a rooms/a.mag\nitem item.coin items/coin.mag\ncharacter character.guard story/guard.mag\n"
                           "quest quest.find story/find.mag\nquest quest.lost story/lost.mag\ndialogue dialogue.good story/good.mag\nscript script.main main.magc\n"
                           "value trust\nvalue secret\nflag met\n"));
    CHECK(Put("rooms/a.mag","MAG_LAYOUT 1\nroom 800 600 223344 100 300\n"));
    CHECK(Put("items/coin.mag","MAG_ITEM 1\nname PARA\ngroup general\ndescription PARLAK\n"));
    CHECK(Put("story/guard.mag","MAG_CHARACTER 1\nname|Bekci\n"));
    CHECK(Put("story/find.mag","MAG_QUEST 1\nid|0\ntitle|Bul\nsteps|1\nreward|give|@item.coin|1\n"));
    CHECK(Put("story/lost.mag","MAG_QUEST 1\nid|1\ntitle|Kayip\nsteps|2\n"));
    CHECK(Put("story/good.mag","MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|start\nnode|start|end|Merhaba.\nnode|done|end|Tesekkurler.\n"
                              "choice|start|take|Gorevi al.|end|once|show|all|required\ncondition|take|quest|0|eq|0\neffect|take|start|0|1\n"
                              "choice|start|finish|Bitir.|done|once|show|all|required\ncondition|finish|quest|0|eq|1\ncondition|finish|value|trust|ge|5\neffect|finish|advance|0|1\n"
                              "choice|start|leave|Ayril.|end|repeat|show|all|required\n"));
    CHECK(Put("main.magc","event Hi() { Add(GAME, TRUST, 5); }\nvoid Start() { Room(ROOM_A); }\nvoid Game() { if (Get(GAME, SECRET) > 9) { Say(\"X\"); } }\n"));
    swprintf_s(manifest,1300,L"%ls\\project.mag",data);CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));
    // 1. Temiz: gorev baslar ve ilerler, guven koddan artar, odul bir kez.
    Analyze();if(defs.choices_count!=3||graph.errors){fprintf(stderr,"choices %d errors %d narrative '%s'\n",defs.choices_count,graph.errors,MagNarrativeError());for(int i=0;i<graph.finding_count;++i)fprintf(stderr,"  %s:%d %s\n",graph.findings[i].file,graph.findings[i].line,graph.findings[i].text);}
    CHECK(defs.choices_count==3&&graph.errors==0);
    // Kodda okunan ama hic set edilmeyen deger: uyari.
    CHECK(graph.warnings==1&&Found("GAME SECRET is read in code but never set"));
    // 2. Bozuk diyalog: hic secilemeyen secenek, ulasilamayan dugum, iki kez verilen odul, tamamlanamayan gorev.
    CHECK(Put("story/bad.mag","MAG_DIALOGUE 1\nid|1\nspeaker|@character.guard\nentry|start\nnode|start|end|Selam.\nnode|secret|end|Gizli oda.\n"
                             "choice|start|ask|Gizli odayi sor.|secret|once|show|all|required\ncondition|ask|value|secret|ge|1\n"
                             "choice|start|coin|Para ver.|end|repeat|show|all|required\neffect|coin|give|@item.coin|1\n"
                             "choice|start|lost|Kayip isi al.|end|once|show|all|required\neffect|lost|start|1|1\n"));
    {wchar_t path[1400];swprintf_s(path,1400,L"%ls\\project.mag",data);char text[4096];CHECK(EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"dialogue dialogue.bad story/bad.mag\n");CHECK(Put("project.mag",text));}
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));Analyze();CHECK(graph.errors==4);
    {const MagGraphFinding* f=Found("choice 'ask' can never be chosen: value secret never becomes >= 1");CHECK(f&&f->error&&!strcmp(f->file,"story/bad.mag")&&f->line==8&&wcsstr(f->path,L"bad.mag"));}
    {const MagGraphFinding* f=Found("node 'secret' is never reached from entry 'start'");CHECK(f&&f->line==6);}
    {const MagGraphFinding* f=Found("reward can be given twice: choice 'coin'");CHECK(f&&f->line==9);}
    {const MagGraphFinding* f=Found("quest @quest.lost never completes");CHECK(f&&f->line==12&&!strcmp(f->file,"story/bad.mag"));}
    CHECK(!Found("choice 'take'")&&!Found("'leave'")&&!Found("quest.find"));
    // Odul korumali: kendi kosulunu kapatan tekrarlanabilir secenek hata degil.
    CHECK(Put("story/bad.mag","MAG_DIALOGUE 1\nid|1\nspeaker|@character.guard\nentry|start\nnode|start|end|Selam.\n"
                             "choice|start|coin|Para ver.|end|repeat|show|all|required\ncondition|coin|flag|met|eq|0\neffect|coin|flag|met|1\neffect|coin|give|@item.coin|1\n"));
    Analyze();CHECK(graph.errors==0&&!Found("reward can be given twice"));
    // 3. Editor: Sorunlar paneli project_check ile ayni bulgulari dosya:satir ile toplar.
    CHECK(Put("story/bad.mag","MAG_DIALOGUE 1\nid|1\nspeaker|@character.guard\nentry|start\nnode|start|end|Selam.\nnode|secret|end|Gizli oda.\n"
                             "choice|start|ask|Gizli odayi sor.|secret|once|show|all|required\ncondition|ask|value|secret|ge|1\n"));
    ed.links_stale=true;EdRefreshLinks();
    {const EdProblem* p=Problem("choice 'ask' can never be chosen");CHECK(p&&p->error&&!strcmp(p->file,"story/bad.mag")&&p->line==8&&wcsstr(p->path,L"bad.mag")&&p->asset>=0);}
    {const EdProblem* p=Problem("node 'secret' is never reached");CHECK(p&&p->line==6);}
    {const EdProblem* p=Problem("GAME SECRET is read in code");CHECK(p&&!p->error);}
    CHECK(ed_problem_errors==2&&ed.report.errors==2);
    MagGraphFree(&graph);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;CHECK(!SHFileOperationW(&op));}
    printf("PASS: %d checks; narrative analysis: never-available choice, unreachable node, double reward, unfinishable quest, unset value; problems panel lines.\n",checks);return 0;
}
