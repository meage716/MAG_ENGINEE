// Asama 21.2 kabul: metin ve dil. Motorun oyuncu metinleri api/messages.inc katalogunda (Turkce/Ingilizce, projede
// engine/KIMLIK ile baska dile). Ayni oyun iki dilde oynar: lang/en.tsv kalici kimliklerle diyalog, secenek, karakter, esya ve
// betik (Tr) metinlerini cevirir; oyun sonucu ayni, metinler farkli; ceviri uzunsa sayfa artar. Eksik ceviri kaynak dosya:satirla,
// bilinmeyen kimlik ve bozuk isaret tsv:satirla raporlanir. Editor ceviri tablosunu olusturur ve eksikleri ekler.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLanguageError(),mag_narrative_error);return 1;}}while(0)
static GameInput Key(bool e){GameInput in={0};in.e.is_down=in.e.pressed=e;return in;}
static const EdProblem* Problem(const char* text){for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,text))return &ed_problems[i];return NULL;}
static const char* dialogue_text="MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\nnode|n1|end|Kapı kilitli. Ne istiyorsun?\n"
    "choice|n1|ask|Anahtarı sor.|end|once|show|all|required\neffect|ask|flag|door_open|1\nchoice|n1|vip|Gizli geçit.|end|repeat|show|all|required\ncondition|vip|flag|door_open|eq|1\n";
static const char* english="# test\ncharacter.guard/name\tGuard\ndialogue.guard/n1\tThe door is locked. {wave}What do you want?{/wave}\ndialogue.guard/ask\tAsk for the key.\n"
    "dialogue.guard/vip\tSecret passage.\nitem.coin/name\tCOIN\nitem.coin/description\tA SHINY COIN\\nFROM THE OLD CITY\nui/greet\tHello world.\nengine/INV_TITLE\tBAG\n";
// Konus, ilk secenegi sec; sonuc: bayrak. text: gosterilen ilk sayfa metni.
static bool PlayIn(const char* lang,char* text,size_t cap,char* name,size_t name_cap,char* choice,size_t choice_cap){
    if(!EdPlay(640,480)||!Engine_Start(640,480)||strcmp(LanguageCurrent(),lang))return false;
    if(!Talk(0))return false;MagPresentSource s;if(!MagPresentCurrent(&s))return false;strcpy_s(text,cap,s.text);strcpy_s(name,name_cap,MnCharacterName(s.who));
    for(int t=0;t<6&&!TalkWaiting();++t){GameInput in=Key((t%2)==0);if(!Engine_Step(&in))return false;}
    int c=MnCurrentChoice(ChoiceAt(0));if(c<0)return false;strcpy_s(choice,choice_cap,MnChoiceText(c));
    for(int t=0;t<6&&TalkActive();++t){GameInput in=Key((t%2)==0);if(!Engine_Step(&in))return false;}
    bool ok=!TalkActive()&&MagFlag(0);EdStop();return ok;}
int main(void){
    int checks=0;
    // Katalog: Turkce varsayilan, Ingilizce yerlesik, baska dilde engine/ ile ya da Turkceye duser.
    CHECK(!strcmp(MagText(MSG_INV_TITLE),"ENVANTER")&&!strcmp(MagText(MSG_INV_EMPTY),"ÇANTAN BOŞ")&&!strcmp(MagText(MSG_GROUP_CONSUMABLE),"TÜKETİLEBİLİR"));
    {int count=MSG_COUNT;CHECK(count>=40);}for(int m=0;m<MSG_COUNT;++m)CHECK(mag_message_text[m][0][0]&&mag_message_text[m][1][0]);
    {char bad[]="dialogue.x/n1 metin\n";MagTrTable t={0};char err[200];CHECK(!MagTrParse(bad,&t,err,sizeof(err))&&strstr(err,"line 1"));
     char dup[]="a\tb\n# yorum\na\tc\n";CHECK(!MagTrParse(dup,&t,err,sizeof(err))&&strstr(err,"line 3: duplicate"));
     char good[]="a\tbir\\niki\nb\t\n\n# x\nc\tuc\n";CHECK(MagTrParse(good,&t,err,sizeof(err))&&t.count==2&&!strcmp(t.entries[0].text,"bir\niki")&&t.entries[1].line==5&&MagTrFind(&t,"c")==1&&MagTrFind(&t,"b")<0);  // bos ceviri sayilmaz
     // Satir siniri yok: 60 bin satir (eskiden 8192) ayristirilir ve kimlikle bulunur; ayni kimlik yine hatadir.
     {const int lines=60000;char* big=malloc((size_t)lines*48+64);CHECK(big);size_t at=0;for(int i=0;i<lines;++i)at+=(size_t)sprintf_s(big+at,48,"dialogue.x/n%d\tmetin %d\n",i,i);
      char* again=_strdup(big);CHECK(again&&MagTrParse(big,&t,err,sizeof(err))&&t.count==lines&&MagTrFind(&t,"dialogue.x/n59999")==lines-1&&!strcmp(t.entries[MagTrFind(&t,"dialogue.x/n12345")].text,"metin 12345")&&MagTrFind(&t,"dialogue.x/n60000")<0);
      memcpy(big,again,at+1);strcpy_s(big+at,64,"dialogue.x/n7\tyine\n");CHECK(!MagTrParse(big,&t,err,sizeof(err))&&strstr(err,"line 60001: duplicate id dialogue.x/n7"));free(big);free(again);}
     MagTrFree(&t);}
    // Proje: konusma, esya, betik; editor ceviri tablosunu olusturur.
    wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-translation-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdNewContent(MAG_CONTENT_ITEM,"coin")>=0&&EdAddGameName("door_open",true));
    int guard=EdFindAsset("@character.guard"),coin=EdFindAsset("@item.coin"),dialogue=EdNewDialogue("guard",guard),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(dialogue>=0&&coin>=0&&room>=0&&code>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdWriteText(path,dialogue_text));
     CHECK(MagEditorAssetPath(ed.project.entries[coin].file,path,1024)&&EdWriteText(path,"MAG_ITEM 1\nname PARA\ngroup general\ndescription PARLAK BIR PARA\n"));
     CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,"event Hi() { Say(Tr(\"ui/greet\", \"Merhaba dünya.\")); }\nvoid Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop post 1400 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text)&&EdBindTalk(room,"post",dialogue));}
    {int added=EdNewLanguage("en");CHECK(added==6);wchar_t path[1024];static char text[8192];CHECK(MagEditorAssetPath("lang/en.tsv",path,1024)&&EdRead(path,text,sizeof(text)));
     CHECK(strstr(text,"# Kapı kilitli. Ne istiyorsun?\ndialogue.guard/n1\t\n")&&strstr(text,"item.coin/description\t\n")&&strstr(text,"character.guard/name\t\n"));
     CHECK(EdNewLanguage("en")==0&&EdNewLanguage("EN")<0);                                                                       // ikinci kez: eksik yok
     ed.links_stale=true;EdRefreshLinks();{const EdProblem* q=Problem("lang/en.tsv: missing translation for dialogue.guard/n1");CHECK(q&&!q->error&&!strcmp(q->file,"story/guard_talk.mag")&&q->line==5);}
     CHECK(EdWriteText(path,english));ed.links_stale=true;EdRefreshLinks();CHECK(!Problem("lang/en.tsv")&&ed_problem_errors==0);}
    // Kaynak dil (Turkce).
    char text[2100],name[96],choice[200];CHECK(EdOpenRoom(room)&&PlayIn("",text,sizeof(text),name,sizeof(name),choice,sizeof(choice)));
    CHECK(!strcmp(text,"Kapı kilitli. Ne istiyorsun?")&&!strcmp(name,"GUARD")&&!strcmp(choice,"Anahtarı sor."));
    // Ingilizce: ayar dosyasinda 'language en'. Ayni girdiler ayni sonuc (bayrak), farkli metinler.
    CHECK(EdRegisterContent(MAG_CONTENT_SETTINGS,"settings.game","settings/game.mag","MAG_SETTINGS 1\nlanguage en\n",NULL)>=0);
    CHECK(PlayIn("en",text,sizeof(text),name,sizeof(name),choice,sizeof(choice)));
    CHECK(!strcmp(text,"The door is locked. {wave}What do you want?{/wave}")&&!strcmp(name,"Guard")&&!strcmp(choice,"Ask for the key."));
    CHECK(EdPlay(640,480)&&Engine_Start(640,480)&&!strcmp(LanguageCurrent(),"en"));
    CHECK(!strcmp(MagText(MSG_TALK_CONTINUE),"E / SPACE: continue  P: close")&&!strcmp(MagText(MSG_INV_TITLE),"BAG")&&!strcmp(MagText(MSG_INV_EMPTY),"YOUR BAG IS EMPTY"));
    CHECK(!strcmp(MagItemText(0,false),"COIN")&&!strcmp(MagItemText(0,true),"A SHINY COIN\nFROM THE OLD CITY"));
    CHECK(ScriptEvent("Hi")&&!strcmp(mag_dialog,"Hello world.")&&!strcmp(Tr("ui/none","yedek"),"yedek"));
    for(int t=0;t<4&&Talking();++t){GameInput in=Key((t%2)==0);CHECK(Engine_Step(&in));}
    CHECK(Talk(0)&&strstr(ChoiceWhy("vip"),"Conditions not met")&&strstr(ChoiceWhy("vip"),"flag")&&!Language("tr")&&strstr(MagLanguageError(),"dialogue is open"));  // konusma acikken dil degismez
    CHECK(TalkCancel()&&Language("")&&!LanguageCurrent()[0]&&!strcmp(MagText(MSG_INV_TITLE),"ENVANTER")&&!strcmp(MagItemText(0,false),"PARA")&&!strcmp(MagItemText(0,true),"PARLAK BIR PARA"));
    CHECK(!Language("de")&&strstr(MagLanguageError(),"lang/de.tsv not found")&&!Language("Bad!")&&Language("en"));
    // Baska dil: engine/ cevirisi yoksa Turkce yerlesik metin.
    {wchar_t path[1024];CHECK(MagEditorAssetPath("lang/de.tsv",path,1024)&&EdWriteText(path,"engine/INV_TITLE\tINVENTAR\ncharacter.guard/name\tWache\n"));
     MagLanguageReset();CHECK(Language("de")&&!strcmp(MagText(MSG_INV_TITLE),"INVENTAR")&&!strcmp(MagText(MSG_INV_EMPTY),"ÇANTAN BOŞ"));CHECK(DeleteFileW(path));}
    // Uzun ceviri daha cok sayfa: konusma sayfasi fontla olculur.
    {CHECK(Language("en")&&Talk(0));int src=(int)strlen(mag_narrative_def.nodes[mag_narrative.node].text);const char* shown=MnNodeText(mag_narrative.node);CHECK(strlen(shown)>(size_t)src&&!strcmp(TalkNode(),"n1"));CHECK(TalkCancel());}
    EdStop();
    // Denetim: eksik (kaynak dosya:satir), bilinmeyen kimlik ve bozuk isaret (tsv:satir).
    {wchar_t path[1024];CHECK(MagEditorAssetPath("lang/en.tsv",path,1024));
     CHECK(EdWriteText(path,"character.guard/name\tGuard\ndialogue.guard/n1\tThe door is locked.\ndialogue.guard/ask\t{wave}Ask\ndialogue.guard/zz\tX\nitem.coin/name\tCOIN\nitem.coin/description\tA COIN\nengine/NOPE\tx\nui/greet\tHello.\n"));}
    ed.links_stale=true;EdRefreshLinks();
    {const EdProblem* q=Problem("lang/en.tsv: missing translation for dialogue.guard/vip");CHECK(q&&!q->error&&!strcmp(q->file,"story/guard_talk.mag")&&q->line==8);}
    {const EdProblem* q=Problem("unknown id dialogue.guard/zz");CHECK(q&&!q->error&&!strcmp(q->file,"lang/en.tsv")&&q->line==4);}
    {const EdProblem* q=Problem("unknown id engine/NOPE");CHECK(q&&q->line==7);}
    {const EdProblem* q=Problem("translation of dialogue.guard/ask");CHECK(q&&q->error&&!strcmp(q->file,"lang/en.tsv")&&q->line==3&&strstr(q->text,"not closed"));}
    CHECK(!Problem("unknown id ui/greet"));                                                                                   // betik kimlikleri serbest
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; language: engine message catalog (tr/en, engine/ overrides), same game in two languages (dialogue, choices, names, items, Tr) with the same outcome, language locked during talk, missing/unknown/broken translations reported with file:line, editor creates the table.\n",checks);
    return 0;
}
