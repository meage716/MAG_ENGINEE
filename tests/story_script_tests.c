// Asama 25.6b: senaryo gorunumu ve dugum notlari. Diyalog duz metne doner (giris once, konusanin adi, secenekler, kosul
// bilgisi, SON); degistirmeden uygulamak hicbir seyi bozmaz (kosul ve etkiler yerinde). Metinde: metin degisir, yeni
// dugum (konusan karakter adindan, durum ve not), yeni secenek, silinen dugum diyalogdan cikar; hatali satir (ok yok,
// olmayan hedef) uygulanmaz ve satiri soylenir. Not ve durum dosyaya editor satiri olarak yazilir, motor okur. Arayuz:
// Tuval/Senaryo dugmesi, yazi alani ve Uygula; uygulanan dugum tuvalde.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,st.status);return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static const char* dialogue_text=
    "MAG_DIALOGUE 1\nid|0\nspeaker|@character.teyze\nentry|selam\n"
    "node|selam|soru|Uyandın demek evladım.\n"
    "node|soru|end|Sor bakalım.\n"
    "node|nere|soru|Burası oyun denemesi.\n"
    "choice|soru|c_nere|Burası neresi?|nere|repeat|show|all|required\n"
    "choice|soru|c_zil|Zili buldum.|end|once|hide|all|required\n"
    "condition|c_zil|item|@item.zil|ge|1\n"
    "effect|c_zil|take|@item.zil|1\n"
    "choice|soru|c_son|Sonra konuşuruz.|end|repeat|show|all|required\n";
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-script-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"teyze")>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"elif")>=0&&EdNewContent(MAG_CONTENT_ITEM,"zil")>=0);
    CHECK(Write(ed.project.entries[EdFindAsset("@character.teyze")].file,"MAG_CHARACTER 1\nname|Nermin Teyze\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@character.elif")].file,"MAG_CHARACTER 1\nname|Elif\n"));
    int dlg=EdNewDialogue("teyze",EdFindAsset("@character.teyze"));CHECK(dlg>=0&&Write(ed.project.entries[dlg].file,dialogue_text));
    CHECK(Write(ed.project.entries[EdFindAsset("@script.main")].file,"void Start() { AddItem(ITEM_ZIL, 1); Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));CHECK(EdReopenProject(NULL));dlg=EdFindAsset("@dialogue.teyze");CHECK(dlg>=0&&EdStoryOpen(dlg));
    // 1) Metne cevir.
    static char text[65536];CHECK(EdStoryScriptText(&ed_story,text,sizeof(text)));fprintf(stderr,"%s---\n",text);
    CHECK(!strncmp(text,"== selam\nNermin Teyze: Uyandın demek evladım.\n-> soru\n",strlen("== selam\nNermin Teyze: Uyandın demek evladım.\n-> soru\n")));
    CHECK(strstr(text,"* Burası neresi? -> nere\n")&&strstr(text,"* Zili buldum. -> SON   # ")&&strstr(text,"* Sonra konuşuruz. -> SON\n"));
    // 2) Degistirmeden uygula: kosul ve etki yerinde.
    CHECK(EdStoryApplyScript(text,NULL));CHECK(ed_story.nodes==3&&ed_story.choices==3);
    {int j=EdDlgChoiceAt(&ed_story,"c_zil");CHECK(j>=0&&ed_story.choice[j].rules==1&&ed_story.choice[j].effects==1&&ed_story.choice[j].once&&ed_story.choice[j].hidden);}
    // 3) Metinde yaz: metin degisir, yeni dugum (Elif konusur, taslak, not), yeni secenek.
    static char edit[65536];
    snprintf(edit,sizeof(edit),
        "== selam (tamam)\nNermin Teyze: Uyandın demek, evladım.\nÜç gündür uyuyordun.\n-> soru\n\n"
        "== soru\nSor bakalım.\n* Burası neresi? -> nere\n* Zili buldum. -> SON   # bilgi\n* Kız kim? -> kiz\n* Sonra konuşuruz. -> SON\n\n"
        "== nere\nBurası oyun denemesi.\n-> soru\n\n"
        "== kiz (taslak)\n// Elif ilk kez burada konuşur\nElif: Ben Elif. Zilimi gördün mü?\n-> SON\n");
    int line=-1;CHECK(EdStoryApplyScript(edit,&line)&&line==0);
    CHECK(ed_story.nodes==4&&ed_story.choices==4);
    {int s=EdDlgNodeAt(&ed_story,"selam");CHECK(s>=0&&!strcmp(ed_story.node[s].text,"Uyandın demek, evladım. Üç gündür uyuyordun.")&&!ed_story.node[s].who[0]&&ed_story.node[s].status==3);
     int k=EdDlgNodeAt(&ed_story,"kiz");CHECK(k>=0&&!strcmp(ed_story.node[k].who,"@character.elif")&&ed_story.node[k].status==1&&!strcmp(ed_story.node[k].note,"Elif ilk kez burada konuşur")&&!strcmp(ed_story.node[k].next,"end"));
     int sq=EdDlgNodeAt(&ed_story,"soru");CHECK(ed_story.node[k].x==ed_story.node[EdDlgNodeAt(&ed_story,"nere")].x+280||ed_story.node[k].x>0);(void)sq;
     int j=EdDlgChoiceAt(&ed_story,"c_zil");CHECK(j>=0&&ed_story.choice[j].rules==1&&ed_story.choice[j].effects==1);}
    const char* file=ed.project.entries[dlg].file;
    CHECK(Has(file,"#@status|kiz|1")&&Has(file,"#@note|kiz|Elif ilk kez burada konuşur")&&Has(file,"who|kiz|@character.elif")&&Has(file,"#@status|selam|3"));
    // Motor dosyayi okur (notlar yorum satiri), sorun yok.
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"sorun: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    // 4) Hatalar uygulanmaz: ok yok (satiri), olmayan hedef, iki kez ayni ad.
    {static char bad[512];strcpy_s(bad,sizeof(bad),"== selam\nMerhaba.\n* bozuk secenek\n");int before=ed_story.nodes;
     CHECK(!EdStoryApplyScript(bad,&line)&&line==3&&strstr(ed.error,"satır 3")&&ed_story.nodes==before);
     strcpy_s(bad,sizeof(bad),"== selam\nMerhaba.\n-> yokyer\n");CHECK(!EdStoryApplyScript(bad,&line)&&strstr(ed.error,"yokyer")&&ed_story.nodes==before);
     strcpy_s(bad,sizeof(bad),"== selam\nA.\n-> SON\n== selam\nB.\n-> SON\n");CHECK(!EdStoryApplyScript(bad,&line)&&line==4);}
    // 5) Dugum silmek: 'nere' metinden cikar (ona giden secenek de duzeltilir).
    snprintf(edit,sizeof(edit),"== selam\nNermin Teyze: Merhaba.\n-> soru\n== soru\nSor.\n* Sonra konuşuruz. -> SON\n");
    EdJournalBreak();CHECK(EdStoryApplyScript(edit,&line));EdJournalBreak();CHECK(ed_story.nodes==2&&EdDlgNodeAt(&ed_story,"nere")<0&&EdDlgNodeAt(&ed_story,"kiz")<0&&ed_story.choices==1);
    CHECK(EdUndoAll(false)>=0&&EdStoryOpen(dlg)&&ed_story.nodes==4); // Ctrl+Z
    // 6) Arayuz: Senaryo dugmesi, yazi alani, Uygula.
    GameOffscreenBuffer t={0};t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);ShInput none={0};none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_STORY;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=dlg;ShFrame(&t,&none,1.0f);ShFrame(&t,&none,1.0f);
    #define PRESS(b) do{ShRect r_=(b);ShInput in=none;in.inside=true;in.mx=r_.x+r_.w*0.5f;in.my=r_.y+r_.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);ShFrame(&t,&none,1.0f);}while(0)
    PRESS(ShFieldRect(ShId("st.view",1)));CHECK(st.script_view&&strstr(st.script,"== selam")&&strstr(st.script,"== kiz (taslak)"));
    CHECK(ShFieldRect(ShId("st.scriptapply",0)).w>10);
    {u32* p=(u32*)t.memory;for(int i=0;i<1700*1000;++i)p[i]|=0xFF000000u;AseSavePng(L"build\\story-script-view.png",p,1700,1000);}
    shu.focus=ShId("st.script",0);ShFrame(&t,&none,1.0f);CHECK(sha.id==ShId("st.script",0));
    strcpy_s(sha.text,sizeof(sha.text),st.script);char* at=strstr(sha.text,"Ben Elif.");CHECK(at!=NULL);memcpy(at,"Ben ELIF",8);
    PRESS(ShFieldRect(ShId("st.scriptapply",0)));CHECK(!st.script_held);
    {int k=EdDlgNodeAt(&ed_story,"kiz");CHECK(k>=0&&!strncmp(ed_story.node[k].text,"Ben ELIF. Zilimi",16));}
    PRESS(ShFieldRect(ShId("st.view",0)));CHECK(!st.script_view);
    sh.screen=SH_START;ShFrame(&t,&none,1.0f);free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; screenplay view: dialogue as text (entry first, speaker names, choices with condition info, SON), unchanged apply keeps conditions and effects, edits/new node with speaker, status and note/new choice/removed node apply, bad lines refused with the line, notes and status in the file, engine reads it, undo, Canvas/Screenplay buttons and Apply.\n",checks);
    return 0;
}
