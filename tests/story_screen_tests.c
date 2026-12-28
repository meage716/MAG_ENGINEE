// Asama 25.6a: Senarist ekrani. Yalniz ekranin girdisiyle: bos projede ilk diyalog (konusan yoksa olusur), bos yere cift
// tik yeni satir ve yazma (Enter yazar), Tab bagli sonraki satir, portu surukleyip dugume birakma, bos yere birakinca
// menuden tur secme (yeni dugum baglanir), ust cubuktan tur ekleme, ozellik panelinde tur, konusan, sonraki hedef,
// secenek metni, kosul ve etki (ad listeden), Koda git'in olayi eklemesi, Delete / Ctrl+C/V/D / oklar, Cerceve ve
// basliktan tasima (icindekilerle), Duzenle, sorun rozeti ve sorunlar panelinden dugume gitme, Ctrl+Z, canli onizleme
// diyalogu oynatir; yerlesim her boyda ve olcekte tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,st.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void DoubleClick(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=in.double_click=true;Frame(&in);in.pressed=in.down=in.double_click=false;in.released=true;Frame(&in);Frame(&none);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=At(x0,y0);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;
    for(int k=1;k<=5;++k){in.mx=x0+(x1-x0)*(f32)k/5;in.my=y0+(y1-y0)*(f32)k/5;Frame(&in);}in.down=false;in.released=true;Frame(&in);Frame(&none);}
static ShInput Over(void){return At(st.canvas.x+ShDp(30),st.canvas.y+ShDp(30));}
static void Send(ShInput in){Frame(&in);Frame(&none);}
static void Type(const char* text){ShInput in=Over();in.mx=-5;in.inside=true;in.char_count=0;for(const char* c=text;*c;++c)in.chars[in.char_count++]=(u32)(unsigned char)*c;Frame(&in);in.char_count=0;in.enter=true;Frame(&in);Frame(&none);}
static ShRect Field(const char* key,int index){for(f32 y=0;y<=st.ins_content+40;y+=40){st.ins_scroll=y;Frame(&none);ShRect r=ShFieldRect(ShId(key,index));if(r.w>10&&r.y>0)return r;}return (ShRect){-100,-100,0,0};}
static bool Shown(ShRect r){return r.w>10&&r.y>0;}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static bool Pick(ShRect r,const char* item){Click(r.x+r.w-ShDp(30),r.y+r.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strncmp(shf.items[i],item,strlen(item)))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);ShRect k=ShFieldRect(ShId("sh.menu",idx));if(k.w<10)return false;Click(k.x+ShDp(30),k.y+k.h*0.5f);return true;}
static bool PickIn(ShRect box,const char* item){Click(box.x+box.w*0.5f,box.y+box.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strncmp(shf.items[i],item,strlen(item)))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);ShRect k=ShFieldRect(ShId("sh.menu",idx));if(k.w<10)return false;Click(k.x+ShDp(30),k.y+k.h*0.5f);return true;}
static int Node(const char* key){return EdDlgNodeAt(&ed_story,key);}
static ShRect Box(int i){return st.views[i].box;}
static const StPort* PortOf(int node,int choice){for(int p=0;p<st.port_count;++p)if(st.ports[p].node==node&&st.ports[p].choice==choice)return &st.ports[p];return NULL;}
static bool Read(int asset,char* text,size_t cap){wchar_t path[1024];return asset>=0&&MagEditorAssetPath(ed.project.entries[asset].file,path,1024)&&EdRead(path,text,cap);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300];static char text[65536];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-storyscreen-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("guven",false)&&EdAddGameName("kapi",true));
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_STORY;sh.preview=SH_PREVIEW_RIGHT;Frame(&none);Frame(&none);

    // 1) Bos proje: ilk diyalog bir tikla (konusan yoksa "anlatici" olusur).
    {ShRect b=ShFieldRect(ShId("st.first",0));CHECK(Shown(b));Press(b);Frame(&none);CHECK(EdFindAsset("@dialogue.diyalog1")>=0&&EdFindAsset("@character.anlatici")>=0&&st.asset==EdFindAsset("@dialogue.diyalog1"));}
    int dlg=st.asset;CHECK(ed_story_asset==dlg&&ed_story.nodes==1);
    Frame(&none);CHECK(sh_pv.mode==SH_PV_DIALOGUE&&!strcmp(sh_pv.asset,ed.project.entries[dlg].file)); // canli onizleme bu diyalogu oynatir

    // 2) Bos yere cift tik: yeni konusma, metin hazir (hepsi secili), yaz ve Enter.
    {ShRect n1=Box(0);f32 x=n1.x+n1.w+ShDp(120),y=n1.y+ShDp(40);DoubleClick(x,y);CHECK(ed_story.nodes==2&&st.node==1&&EdNodeType(&ed_story,1)==ED_NODE_SAY);
     Frame(&none);CHECK(shu.focus==ShId("st.text",1)&&sha.anchor==0&&sha.caret>0);Type("Selam yolcu.");CHECK(!strcmp(ed_story.node[1].text,"Selam yolcu.")&&shu.focus==0);}
    // 3) Tab: secili satirin arkasina bagli yeni satir.
    {Send(Over());ShInput in=Over();in.tab=true;Send(in);CHECK(ed_story.nodes==3&&!strcmp(ed_story.node[1].next,ed_story.node[2].key)&&st.node==2);Type("Nereye?");CHECK(!strcmp(ed_story.node[2].text,"Nereye?"));}
    // 4) Port surukle: n1'in devami n2'ye.
    {ShInput f=Over();f.chars[0]='f';f.char_count=1;Send(f);CHECK(Box(0).x>=st.canvas.x&&Box(2).x+Box(2).w<=st.canvas.x+st.canvas.w); // F: hepsi gorunur
     const StPort* p=PortOf(0,-1);CHECK(p);ShRect to=Box(1);Drag(p->x,p->y,to.x+to.w*0.5f,to.y+ShDp(10));CHECK(!strcmp(ed_story.node[0].next,ed_story.node[1].key));}
    // 5) Bos yere birak: menu; Kosul secilir, yeni dugum baglanir. (Tab'in ekledigi dugum gorunur.)
    {Frame(&none);const StPort* p=PortOf(2,-1);CHECK(p);f32 x=-1,y=-1;bool corner;
     for(f32 yy=st.canvas.y+st.canvas.h-ShDp(150);yy>st.canvas.y+ShDp(20)&&x<0;yy-=ShDp(20))for(f32 xx=st.canvas.x+ShDp(20);xx<st.canvas.x+st.canvas.w-ShDp(200)&&x<0;xx+=ShDp(20))
         if(StNodeAt(xx,yy)<0&&!StPortAt(xx,yy)&&StGroupAt(xx,yy,&corner)<0)x=xx,y=yy;
     CHECK(x>0&&ShHover(st.canvas)==false&&p->x<st.canvas.x+st.canvas.w);Drag(p->x,p->y,x,y);CHECK(st.menu);
     Click(st.menu_box.x+ShDp(40),st.menu_box.y+ShDp(4)+ShDp(24)*(f32)ED_NODE_BRANCH+ShDp(12));CHECK(!st.menu&&ed_story.nodes==4&&EdNodeType(&ed_story,3)==ED_NODE_BRANCH&&!strcmp(ed_story.node[2].next,ed_story.node[3].key));}
    // 6) Ust cubuk: + Secim secili dugumun arkasina (bos daliyla baglanir).
    {int before=ed_story.nodes;ShRect b=ShFieldRect(ShId("st.add",ED_NODE_CHOICE));CHECK(Shown(b));Press(b);CHECK(ed_story.nodes==before+1&&EdNodeType(&ed_story,before)==ED_NODE_CHOICE&&EdStoryChoiceCount(&ed_story,before)==2);
     int c=-1;for(int j=0;j<ed_story.choices;++j)if(!strcmp(ed_story.choice[j].node,ed_story.node[3].key))c=j;CHECK(c>=0&&!strcmp(ed_story.choice[c].next,ed_story.node[before].key));}
    int choice_node=ed_story.nodes-1;
    // 7) Ozellik paneli: secenek metni, kosul, etki (ad listeden), olay ve Koda git (kodda yoksa eklenir).
    {int j=-1;for(int k=0;k<ed_story.choices;++k)if(!strcmp(ed_story.choice[k].node,ed_story.node[choice_node].key)&&j<0)j=k;CHECK(j>=0);
     ShRect t=Field("st.ctext",j);CHECK(Shown(t));Press(t);Frame(&none);ShInput in=Over();in.mx=-5;in.select_all=true;Frame(&in);Type("Kapiyi ac.");CHECK(!strcmp(ed_story.choice[j].text,"Kapiyi ac."));
     CHECK(ShFieldRect(ShId("st.radd",j)).w<10||!Shown(Field("st.radd",j))); // sade: kosul ve etki kapali
     Press(Field("st.copen",j));CHECK(st.open[j]);
     ShRect r=Field("st.radd",j);CHECK(Shown(r));Press(r);CHECK(ed_story.choice[j].rules==1&&!strcmp(ed_story.choice[j].rule[0].id,"guven"));
     ShRect e=Field("st.eadd",50000+j);CHECK(Shown(e));Press(e);CHECK(ed_story.choice[j].effects==1&&!strcmp(ed_story.choice[j].effect[0].op,"add"));
     ShRect op=Field("st.eop",50000+j*8);CHECK(Shown(op));CHECK(PickIn(op,"Olay"));CHECK(!strcmp(ed_story.choice[j].effect[0].op,"after")&&ed_story.script[0]);
     char event[64];strcpy_s(event,sizeof(event),ed_story.choice[j].effect[0].target);EdScanEvents();CHECK(EdEventIndex(event)>=0); // betikte olay tanimi var
     int script=EdFindAsset("@script.main");CHECK(Read(script,text,sizeof(text))&&strstr(text,event));}
    // Konusan ve sonraki hedef.
    {StSelect(1);Frame(&none);ShRect w=Field("st.who",0);CHECK(Shown(w));CHECK(Pick(w,"anlatici")||Pick(w,"Anlatici")||Pick(w,"ANLATICI"));
     ShRect n=Field("st.next",0);CHECK(Shown(n));CHECK(Pick(n,"Son"));CHECK(!strcmp(ed_story.node[1].next,"end"));}
    // Tur degistir (Deger: metin kalkar, giris etkisi), sonra geri al.
    {StSelect(2);Frame(&none);if(!st.more)Press(Field("st.more",0));CHECK(st.more);ShRect t=Field("st.type",0);CHECK(Shown(t));EdJournalBreak();CHECK(Pick(t,"Değer"));EdJournalBreak(); // her ileti bir adim (pencerede ileti dongusu yapar)
     CHECK(EdNodeType(&ed_story,2)==ED_NODE_VALUE&&!ed_story.node[2].text[0]);
     ShInput in=Over();in.undo=true;Send(in);Frame(&none);CHECK(EdStoryOpen(dlg)&&!strcmp(ed_story.node[2].text,"Nereye?"));}
    // Buradan oynat: canli onizleme diyalogu secili satirdan baslatir.
    {StSelect(2);Frame(&none);ShRect p=Field("st.play",0);CHECK(Shown(p));Press(p);CHECK(!strcmp(sh_pv.talk_from,ed_story.node[2].key)&&sh_pv.running&&TalkActive()&&!strcmp(TalkNode(),ed_story.node[2].key));
     sh_pv.talk_from[0]=0;}
    // 8) Kisayollar: Ctrl+C/V, Ctrl+D, oklar, Delete.
    {StSelect(1);StClearMarks();Frame(&none);int before=ed_story.nodes;ShInput in=Over();in.copy=true;Send(in);in=Over();in.paste=true;Send(in);CHECK(ed_story.nodes==before+1);
     in=Over();in.duplicate=true;Send(in);CHECK(ed_story.nodes==before+2);int moved=st.node,x0=ed_story.node[moved].x;in=Over();in.right=true;Send(in);CHECK(ed_story.node[moved].x==x0+10);
     in=Over();in.del=true;Send(in);CHECK(ed_story.nodes==before+1);in=Over();in.del=true;StSelect(before);Send(in);CHECK(ed_story.nodes==before);}
    // 9) Cerceve: secili dugumleri sarar; basliktan surukleyince icindekiler de tasinir.
    {StClearMarks();st.marked[0]=st.marked[1]=true;StSelect(0);ShRect b=ShFieldRect(ShId("st.tool",0));CHECK(Shown(b));Press(b);CHECK(ed_story.groups==1&&st.group==0);
     Frame(&none);int x0=ed_story.node[0].x,g0=ed_story.group[0].x,dx=(int)StSnap(ShDp(60)/StZ());f32 gx=StSX((f32)g0)+ShDp(20),gy=StSY((f32)ed_story.group[0].y)+ShDp(6);
     Drag(gx,gy,gx+ShDp(60),gy);CHECK(dx>0&&ed_story.node[0].x==x0+dx&&ed_story.group[0].x==g0+dx);}
    // 10) Duzenle: girisinden saga sutunlar.
    {ShRect b=ShFieldRect(ShId("st.tool",5));CHECK(Shown(b));Press(b);int e=Node(ed_story.entry),n2=EdDlgNodeAt(&ed_story,ed_story.node[e].next);CHECK(e>=0&&n2>=0&&ed_story.node[n2].x>ed_story.node[e].x);}
    // 11) Sorun rozeti: kimsenin yazmadigi bayrak kosulu "hic secilemez"; sorunlar panelinden dugume gidilir.
    {int branch=-1;for(int i=0;i<ed_story.nodes;++i)if(EdNodeType(&ed_story,i)==ED_NODE_BRANCH)branch=i;CHECK(branch>=0);int j=-1;for(int k=0;k<ed_story.choices;++k)if(!strcmp(ed_story.choice[k].node,ed_story.node[branch].key))j=k;CHECK(j>=0);
     CHECK(EdStorySetRule(j,0,"flag","kapi","eq","1"));bool error;CHECK(EdStoryNodeProblems(branch,&error)>0&&error);
     int row_index=-1,shown=0;for(int i=0;i<ed_problem_count;++i){int a=EdProblemAsset(&ed_problems[i]);MagContentType ty=a>=0&&a<ed.project.count?ed.project.entries[a].type:MAG_CONTENT_TYPES;
         if(ty!=MAG_CONTENT_DIALOGUE&&ty!=MAG_CONTENT_QUEST&&ty!=MAG_CONTENT_CHARACTER&&ty!=MAG_CONTENT_LORE&&ty!=MAG_CONTENT_SCENARIO)continue;if(row_index<0&&EdStoryProblemNode(&ed_problems[i])==branch)row_index=shown;++shown;}
     CHECK(row_index>=0);StSelect(-1);Frame(&none);ShRect row=ShFieldRect(ShId("st.problem",row_index));CHECK(Shown(row));Press(row);Frame(&none);CHECK(st.node==branch);}
    // 12) Yerlesim: secimsiz, konusma, secim, kosul, cerceve; birkac boy ve olcek; tasma yok.
    const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.5f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int sel=0;sel<5;++sel)for(int place=0;place<3;++place){st.ins_scroll=0;sh.preview=place;st.group=-1;
                if(sel==0)StSelect(-1);if(sel==1)StSelect(1);if(sel==2)StSelect(choice_node);if(sel==3){for(int i=0;i<ed_story.nodes;++i)if(EdNodeType(&ed_story,i)==ED_NODE_BRANCH)StSelect(i);}if(sel==4){StSelect(-1);st.group=0;}
                ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d sel %d place %d\n",k,s,sel,place);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; writer screen: first dialogue in one click, double-click writes a new line, Tab adds the next linked line, ports drag onto nodes, dropping on empty space offers node types, toolbar adds after the selection, inspector edits choice text, conditions, effects and events (code stub added), speaker and target, type change undone with Ctrl+Z, copy/paste/duplicate/arrows/delete, frames carry their nodes, auto layout, problem badges and the problems panel jump to the node, live preview plays the dialogue; layouts without overflow.\n",checks);
    return 0;
}
