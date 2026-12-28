// Asama 25.6a: diyalog dugum turleri motorda. Dugumun konusani (who), girince etkileri (do), metinsiz dugumun
// kendiliginden ilerlemesi (kosul dali: ilk uyan secenek, yoksa next), baska diyaloga atlama (@dialogue.x), etki
// basarisizsa her seyin geri alinmasi, metinsiz dongunun hata olmasi (calisirken ve analizde), oyuncu secenegi metinsiz
// olamaz, atlamadan sonra durum gecerli; editor modeli kayitlari okur/yazar ve dugum turunu icerikten bulur.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagNarrativeError());return 1;}}while(0)
static bool Write(int asset,const char* text){wchar_t path[1024];return asset>=0&&MagEditorAssetPath(ed.project.entries[asset].file,path,1024)&&EdWriteText(path,text);}
static const char* Speaker(void){const MnCharacter* who=MnSpeaker();return who?who->key:"";}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-storyengine-%lu",base,GetCurrentProcessId());
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"hasan")>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"ayse")>=0&&EdNewContent(MAG_CONTENT_ITEM,"anahtar")>=0);
    CHECK(EdAddGameName("guven",false)&&EdAddGameName("kapi",true));
    int a=EdRegisterContent(MAG_CONTENT_DIALOGUE,"dialogue.a","story/a.mag",
        "MAG_DIALOGUE 1\nid|0\nspeaker|@character.hasan\nentry|n1\n"
        "node|n1|n2|Merhaba.\nwho|n1|@character.ayse\n"
        "node|n2|n3|\ndo|n2|add|guven|2\n"
        "node|n3|end|\n"
        "choice|n3|c1||n4|repeat|show|all|required\ncondition|c1|value|guven|ge|5\n"
        "choice|n3|c2||n5|repeat|show|all|required\ncondition|c2|value|guven|ge|2\n"
        "node|n4|end|Cok guveniyorum.\nnode|n5|n6|Biraz guveniyorum.\nnode|n6|@dialogue.b|\n"
        "#@pos|n2|300|40|value\n#@group|Sahne 1|0|0|600|300\n",NULL);
    int b=EdRegisterContent(MAG_CONTENT_DIALOGUE,"dialogue.b","story/b.mag","MAG_DIALOGUE 1\nid|1\nspeaker|@character.ayse\nentry|m1\nnode|m1|end|Burasi B.\n",NULL);
    int c=EdRegisterContent(MAG_CONTENT_DIALOGUE,"dialogue.c","story/c.mag",
        "MAG_DIALOGUE 1\nid|2\nspeaker|@character.hasan\nentry|k1\nnode|k1|k2|Ver bakalim.\nnode|k2|end|\ndo|k2|add|guven|100\ndo|k2|take|item.anahtar|1\n",NULL);
    int d=EdRegisterContent(MAG_CONTENT_DIALOGUE,"dialogue.d","story/d.mag","MAG_DIALOGUE 1\nid|3\nspeaker|@character.hasan\nentry|l1\nnode|l1|l2|\nnode|l2|l1|\n",NULL);
    CHECK(a>=0&&b>=0&&c>=0&&d>=0);
    // Editor modeli: kayitlar okunur, tur icerikten ya da #@pos'tan, yazinca ayni.
    {static EdDialogue m,back;static char text[EX_BYTES],again[EX_BYTES];wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[a].file,path,1024)&&EdRead(path,text,sizeof(text))&&EdDlgParse(text,&m));
     CHECK(m.nodes==6&&!strcmp(m.node[0].who,"@character.ayse")&&m.node[1].effects==1&&!strcmp(m.node[1].effect[0].op,"add")&&m.groups==1&&!strcmp(m.group[0].title,"Sahne 1"));
     CHECK(EdNodeType(&m,0)==ED_NODE_SAY&&EdNodeType(&m,1)==ED_NODE_VALUE&&EdNodeType(&m,2)==ED_NODE_BRANCH&&EdNodeType(&m,5)==ED_NODE_JUMP);
     CHECK(EdDlgCheck(&m)&&EdDlgWrite(&m,again,sizeof(again))&&EdDlgParse(again,&back)&&back.nodes==6&&back.choices==2&&back.node[1].effects==1&&!strcmp(back.node[1].type,"value")&&back.groups==1);
     CHECK(strstr(again,"who|n1|@character.ayse")&&strstr(again,"do|n2|add|guven|2")&&strstr(again,"node|n6|@dialogue.b|"));}
    int room=EdFindAsset("@room.start");CHECK(room>=0);
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(room)&&EdPlay(1280,720));ed_play_narrative=true; // onizlemedeki gibi: Start'ta Narrative()
    CHECK(Engine_Start(1280,720)&&mag_narrative.enabled);
    int guven=MagGameValueId("guven");CHECK(guven>=0);
    // 1) Konusan dugumden; metinsiz dugum etkisini uygular, kosul dali ilk uyani secer; atlama baska diyaloga.
    CHECK(Talk(0)&&!strcmp(TalkNode(),"n1")&&!strcmp(Speaker(),"character.ayse"));
    CHECK(TalkNext()&&!strcmp(TalkNode(),"n5")&&Get(GAME,guven)==2&&!strcmp(Speaker(),"character.hasan"));
    CHECK(TalkNext()&&mag_narrative.dialogue==1&&!strcmp(TalkNode(),"m1")&&!strcmp(Speaker(),"character.ayse"));
    CHECK(MagNarrativeValidate(&mag_narrative));
    CHECK(TalkNext()&&!TalkActive());
    CHECK(Talk(0)&&TalkNext()&&!strcmp(TalkNode(),"n5")&&Get(GAME,guven)==4);TalkCancel();   // 4: hala ikinci dal
    CHECK(Talk(0)&&TalkNext()&&!strcmp(TalkNode(),"n4")&&Get(GAME,guven)==6);TalkCancel();   // 6: ilk dal kazanir
    // 2) Etki basarisiz: hepsi geri alinir, konusma yerinde kalir.
    CHECK(Talk(2)&&!strcmp(TalkNode(),"k1"));
    CHECK(!TalkNext()&&TalkActive()&&!strcmp(TalkNode(),"k1")&&Get(GAME,guven)==6&&MagNarrativeError()[0]);TalkCancel();
    // 3) Metinsiz dongu: konusma baslamaz.
    CHECK(!Talk(3)&&!TalkActive()&&strstr(MagNarrativeError(),"loops"));
    EdStop();
    // 4) Analiz: dongu bulunur; dugum etkisinin yazdigi deger kosulu "hic secilemez" yapmaz.
    {ed.links_stale=true;EdRefreshLinks();bool loop=false,dead=false;
     for(int i=0;i<ed_problem_count;++i){if(strstr(ed_problems[i].text,"loop forever")&&EdProblemAsset(&ed_problems[i])==d)loop=true;if(strstr(ed_problems[i].text,"can never be chosen"))dead=true;}
     if(!loop||dead)for(int i=0;i<ed_problem_count;++i)fprintf(stderr,"problem asset %d line %d: %s\n",ed_problems[i].asset,ed_problems[i].line,ed_problems[i].text);
     CHECK(loop&&!dead);}
    // 5) Oyuncu secenegi metinsiz olamaz (metinli dugumde).
    {static MnDefinitions defs;CHECK(Write(b,"MAG_DIALOGUE 1\nid|1\nspeaker|@character.ayse\nentry|m1\nnode|m1|end|Soru?\nchoice|m1|x1||end|repeat|show|all|required\n"));
     mag_project=ed.project;CHECK(!MnLoadDefinitions(&defs)&&strstr(MagNarrativeError(),"Choice text is required"));
     CHECK(Write(b,"MAG_DIALOGUE 1\nid|1\nspeaker|@character.ayse\nentry|m1\nnode|m1|@dialogue.yok|Git.\n"));CHECK(!MnLoadDefinitions(&defs)&&strstr(MagNarrativeError(),"next target"));
     CHECK(Write(b,"MAG_DIALOGUE 1\nid|1\nspeaker|@character.ayse\nentry|m1\nnode|m1|end|Burasi B.\nwho|m1|@character.yok\n"));CHECK(!MnLoadDefinitions(&defs));
     CHECK(Write(b,"MAG_DIALOGUE 1\nid|1\nspeaker|@character.ayse\nentry|m1\nnode|m1|end|Burasi B.\n"));CHECK(Write(d,"MAG_DIALOGUE 1\nid|3\nspeaker|@character.hasan\nentry|l1\nnode|l1|end|Tamam.\n"));
     CHECK(MnLoadDefinitions(&defs));}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; dialogue node types in the engine: node speaker, entry effects, silent branch picks the first matching choice (else next), jump to another dialogue, failed effect rolls everything back, loop of text-less nodes is an error at run time and in analysis, player choices need text, state valid after a jump; editor model reads/writes the records and infers node types.\n",checks);
    return 0;
}
