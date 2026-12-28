// Asama 20.4 kabul: film seridi. Kayitli oyunda secimler an olarak listelenir; bir ana gidilir (snapshot + arka planda
// yeniden yurutme) ve secenekler kural calistiricisiyla aciklanir. Secim degistirilir: adli yeni dal, eski gelecegin girdileri
// arka planda yeniden yurur; eski gelecekteki secim artik kilitliyse orada durur ve nedeni (ChoiceWhy) yazilir. Dallar
// karsilastirilir: ilk farkli girdi/durum ve iki secimin etkileri. Her aciklamanin kaynagi (diyalog, secim, satir) verilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSaveError(),StoryText());return 1;}}while(0)
static GameInput Key(bool e,bool d){GameInput in={0};in.e.is_down=in.e.pressed=e;in.d.is_down=d;return in;}
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static int Pump(void){int frames=0;for(;frames<100000&&(SaveBusy()||StoryBusy());++frames){MagServiceSave(&buffer);MagStoryService();}return SaveBusy()||StoryBusy()||MagSaveError()[0]?-1:frames;}
static bool Press(void){GameInput in=Key(true,false);if(!Engine_Step(&in))return false;in=Key(false,false);return Engine_Step(&in);}
static const char* dialogue_text=
    "MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\n"
    "node|n1|end|Kapı kilitli. Ne yaparsın?\n"
    "choice|n1|help|Yardım et.|n2|once|show|all|required\neffect|help|add|trust|10\n"
    "choice|n1|rude|Kabalık et.|n2|repeat|show|all|required\n"
    "choice|n1|vip|Geçidi biliyorum.|end|repeat|show|all|required\ncondition|vip|flag|door_open|eq|1\n"
    "node|n2|end|Peki. Bir şey daha?\n"
    "choice|n2|secret|Gizli geçidi sor.|end|once|show|all|required\ncondition|secret|value|trust|ge|10\neffect|secret|flag|door_open|1\n"
    "choice|n2|bye|Hoşça kal.|end|repeat|show|all|required\n";
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(folder,1100,L"%lsmag-storyboard-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdAddGameName("trust",false)&&EdAddGameName("door_open",true));
    int dialogue=EdNewDialogue("guard",EdFindAsset("@character.guard")),room=EdFindAsset("@room.start");CHECK(dialogue>=0&&room>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdWriteText(path,dialogue_text));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop guard 236 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text));}
    CHECK(EdBindTalk(room,"guard",dialogue));
    // Oyna: bekciye yuru, konus; yardim et (guven 10), sonra gizli gecidi sor. Sonra bir sure dolas.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&mag_narrative.enabled);
    for(int t=0;t<12;++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));}
    for(int t=0;t<6&&!TalkActive();++t){GameInput in=Key((t%2)==0,false);CHECK(Engine_Step(&in));}
    CHECK(TalkActive()&&TalkWaiting()&&!strcmp(ChoiceAt(0),"help"));CHECK(Press()&&!strcmp(TalkNode(),"n2")&&MagValue(0)==10);
    CHECK(TalkWaiting()&&!strcmp(ChoiceAt(0),"secret")&&Press()&&!TalkActive()&&MagFlag(0));
    for(int t=0;t<150;++t){GameInput in=Key(false,(t/30)%2==0);CHECK(Engine_Step(&in));}
    i64 length=ReplayLength();CHECK(length>150&&ReplayCount()==1);
    // Film seridi: iki an, kaynak satirlariyla.
    MagStoryMoment m0,m1;CHECK(StoryMoments(0)==2&&StoryMomentAt(0,&m0)&&StoryMomentAt(1,&m1)&&!StoryMomentAt(2,&m1)&&StoryMomentAt(1,&m1));
    CHECK(!strcmp(m0.choice,"help")&&!strcmp(m0.node,"n1")&&!strcmp(m0.dialogue,"dialogue.guard")&&m0.line==6&&strstr(m0.file,"guard")&&!strcmp(m1.choice,"secret")&&m1.step>m0.step);
    // Ana git: seçimden hemen önce; seçenekler gerçek değerlendiriciyle.
    CHECK(StorySeek(0)&&StoryBusy()&&Pump()>=0&&ReplayStep()==m0.step-1&&TalkActive()&&!strcmp(TalkNode(),"n1"));
    CHECK(strstr(StoryText(),"- help: seçilebilir")&&strstr(StoryText(),"- vip: kilitli")&&strstr(StoryText(),"bayrak"));
    {MagStoryMoment s;CHECK(StorySource(&s)&&!strcmp(s.choice,"help")&&s.line==6);}
    CHECK(ReplaySeek(length)&&Pump()>=0&&ReplayStep()==length);
    // Kilitli secenekle dal acilmaz; neden yazilir.
    CHECK(StoryMoments(0)==2&&StoryRetake(0,"vip","Bilgic")&&Pump()>=0&&ReplayCount()==1&&strstr(StoryText(),"seçilemez")&&strstr(StoryText(),"bayrak"));
    CHECK(ReplaySeek(length)&&Pump()>=0);
    CHECK(StoryMoments(0)==2&&!StoryRetake(0,"help","Ayni")&&!StoryRetake(0,"nope","Yok")&&!StoryRetake(0,"rude","Ana akis"));
    // Secimi degistir: kabalik. Eski gelecek arka planda yurur; 'secret' artik kilitli: orada durur, neden kural calistiricisindan.
    CHECK(StoryMoments(0)==2&&StoryRetake(0,"rude","Kaba"));
    {int frames=0;for(;frames<2000&&mag_story_op.phase<3;++frames){MagServiceSave(&buffer);MagStoryService();}CHECK(mag_story_op.phase>=0);}
    CHECK(Pump()>=0&&ReplayCount()==2&&ReplayCurrent()==2);
    CHECK(strstr(StoryText(),"'help' yerine 'rude'")&&strstr(StoryText(),"ayrıldı")&&strstr(StoryText(),"'secret'")&&strstr(StoryText(),"Koşullar sağlanmadı"));
    {MagStoryMoment s;CHECK(StorySource(&s)&&!strcmp(s.choice,"secret")&&s.line>m0.line);}
    CHECK(MagValue(0)==0&&TalkActive()&&!strcmp(TalkNode(),"n2")&&!ChoiceAvailable("secret"));
    {MagBranchInfo info;CHECK(ReplayInfo(2,&info)&&!strcmp(info.name,"Kaba")&&strstr(info.reason,"help yerine rude")&&info.fork_step==m0.step-1);}
    // Dallar: ilk ayrisma secim adiminda; secimler ve etkileri.
    CHECK(StoryCompare(1,2)==(int)m0.step&&strstr(StoryText(),"A 'help'")&&strstr(StoryText(),"B 'rude'")&&strstr(StoryText(),"add")&&strstr(StoryText(),"etki yok"));
    {MagStoryMoment s;CHECK(StorySource(&s)&&!strcmp(s.choice,"rude"));}
    CHECK(StoryCompare(1,1)==-1&&StoryCompare(1,9)==-2);
    CHECK(StoryMoments(2)==1&&StoryMomentAt(0,&m0)&&!strcmp(m0.choice,"rude")&&StoryMoments(1)==2);
    // Ikinci yeniden cekim: eski gelecegin tamami yurur (yardim, sonra vedalas) ve arka planda birden cok karede.
    CHECK(ReplaySelect(1)&&Pump()>=0&&ReplayCurrent()==1&&ReplayStep()==length&&StoryMoments(0)==2);
    CHECK(StoryRetake(1,"bye","Veda"));
    {int frames=0;bool blocked=false;while(frames<100000&&(SaveBusy()||StoryBusy())){MagServiceSave(&buffer);MagStoryService();++frames;if(mag_story_op.phase==3){GameInput in={0};blocked=blocked||!Engine_Step(&in);}}
     CHECK(!StoryBusy()&&blocked&&frames>=3);}                                                                              // 150+ adim, karede 60: arka planda; dis adim bekler
    CHECK(ReplayCount()==3&&ReplayLength()==length&&strstr(StoryText(),"yeniden yürütüldü")&&!MagFlag(0)&&MagValue(0)==10);
    CHECK(StoryCompare(1,3)==(int)m1.step&&strstr(StoryText(),"A 'secret'")&&strstr(StoryText(),"B 'bye'")&&strstr(StoryText(),"flag 0 1"));
    CHECK(Engine_Step(NULL));                                                                                                 // yeni dalda oyun surer
    EdStop();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; storyboard: moments from recorded choices, seek with rule explanations, retake into named branch with background replay of the old future (stops with ChoiceWhy), branch compare and source.\n",checks);
    return 0;
}
