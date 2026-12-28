// Asama 20.3 kabul: sunum. Konusma ve Say ayni yoldan cizilir: portre ve duygu ({mood}), daktilo (TextSpeed; E once
// sayfayi tamamlar, sonra ilerler), metin efektleri ({shake}, {wave}, {color}) ve {pause}. Duzen olculen genislikle sarar
// ve sayfalar: ceviri uzarsa sayfa artar, hicbir harf kaybolmaz. Daktilo durumu geri sarmaya girer. Editor: portre
// karakter dosyasina yazilir, gecersiz duygu dugumde reddedilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagScriptError(),mag_narrative_error);return 1;}}while(0)
static i64 Global(const char* name){for(int i=0;i<mag_script_program.global_count;++i)if(!strcmp(mag_script_program.globals[i],name))return mag_script_state.globals[i].n;return -999;}
static GameInput Key(bool e){GameInput in={0};in.e.is_down=in.e.pressed=e;return in;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in=Key(false);if(!Engine_Step(&in))return false;}return true;}
static bool Press(void){GameInput in=Key(true);if(!Engine_Step(&in))return false;in=Key(false);return Engine_Step(&in);}
static u32 pixels[640*480];
static bool Pump(void){GameOffscreenBuffer b={pixels,640,480,640*4};for(int i=0;i<10000&&SaveBusy();++i){MagServiceSave(&b);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static uint64_t Region(int x0,int y0,int x1,int y1){GameOffscreenBuffer b={pixels,640,480,640*4};if(!Engine_Draw(&b))return 0;uint64_t h=1469598103934665603ULL;
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){h^=pixels[y*640+x];h*=1099511628211ULL;}return h;}
static int Visible(const MnLayout* l,const char* text){int n=0;for(int i=0;i<l->count;++i)if(!l->glyph[i].hidden&&text[l->glyph[i].byte]!=' ')++n;return n;}
static int Letters(const char* text){int n=0;for(const unsigned char* p=(const unsigned char*)text;*p;++p){if(*p=='{'&&p[1]!='{'){while(*p&&*p!='}')++p;continue;}if(*p=='{')++p;if(*p!=' '&&*p!='\n'&&(*p&0xC0)!=0x80)++n;}return n;}
static const char* script=
    "int bad;\n"
    "event Hello() { SayAs(\"@character.guard\", \"Selam. {pause 200}{mood angry}{shake}DUR!{/shake} {wave}Kimlik{/wave} {color FF6060}lutfen{/color}.\"); }\n"
    "event Plain() { Say(\"Duz bir cumle.\"); }\n"
    "event Long() { Say(\"Bu metin bilerek uzun yazildi: ceviri Turkceden uzun olabilir ve panel bunu kesmeden sayfalara bolmelidir. Her sayfa dort satirdir; E once sayfayi tamamlar, sonra sonraki sayfaya gecer, en sonunda paneli kapatir. Hicbir harf kaybolmamalidir.\"); }\n"
    "event Bad() { if (Say(\"{mood angry}x\")) { bad = 1; } if (SayAs(\"@character.guard\", \"{mood happy}x\")) { bad = 2; } if (Say(\"{shake}acik\")) { bad = 3; } }\n"
    "void Start() { TextSpeed(20); Room(ROOM_START); After(50, Hello); }\n"
    "void Game() { PlayerControl(); }\n";
static const char* dialogue_text=
    "MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\n"
    "node|n1|end|Kapı kapalı. {mood angry}{wave}Geri dön!{/wave}\n"
    "choice|n1|ok|{color FFD070}Peki.{/color}|end|repeat|show|all|required\n";
int main(void){
    int checks=0;
    // Duzen: isaretler gorunmez, kelimeyle sarar, uzun kelimeyi boler, hatalari yerinde soyler.
    {static MnLayout l;MnCharacter who={0};strcpy_s(who.portrait[0].mood,24,"normal");strcpy_s(who.portrait[1].mood,24,"angry");who.portraits=2;
     CHECK(MnLayoutText("Merhaba {shake}dünya{/shake} {{ok}",&who,12,0,&l)&&l.count==18&&l.lines==2&&l.glyph[8].fx==MN_FX_SHAKE&&l.glyph[13].fx==0&&l.glyph[14].byte==30);
     CHECK(l.glyph[8].line==1&&l.glyph[8].col==0&&l.glyph[7].hidden);                                                     // "dünya" alt satira, bosluk gizli
     CHECK(MnLayoutText("{mood angry}A{mood normal}B",&who,0,0,&l)&&l.glyph[0].mood==1&&l.glyph[1].mood==0);
     CHECK(MnLayoutText("Çekoslovakyalılaştıramadıklarımızdan",NULL,12,0,&l)&&l.lines==3&&l.glyph[12].line==1&&l.glyph[12].col==0);
     CHECK(MnLayoutText("ab{pause 300}cd",NULL,0,10,&l)&&l.glyph[1].time==100&&l.glyph[2].time==500);                    // 10 harf/sn + 300 ms
     const char* bad[]={"{bogus}","{shake}acik","{/wave}x","{color 12}x{/color}","{mood happy}x","{x","{pause 99999}"};
     for(int i=0;i<7;++i)CHECK(!MnLayoutText(bad[i],&who,12,0,&l)&&strstr(l.error,"Markup at byte"));
     CHECK(!MnLayoutText("{mood angry}x",NULL,12,0,&l)&&strstr(l.error,"speaking character"));
     // Yerellestirme: iki kat uzun ceviri daha cok satir alir, hicbir harf kaybolmaz; portre sutunu daraltir.
     const char* tr="Kapı kapalı. Anahtarı bulmadan geçemezsin; bekçi seni izliyor.";
     const char* en="The door is closed. You cannot pass without finding the key first; the night guard is watching every move you make here.";
     int tr_lines;CHECK(MnLayoutText(tr,&who,40,0,&l)&&Visible(&l,tr)==Letters(tr));tr_lines=l.lines;
     CHECK(MnLayoutText(en,&who,40,0,&l)&&Visible(&l,en)==Letters(en)&&l.lines>tr_lines);int wide=l.lines;
     CHECK(MnLayoutText(en,&who,28,0,&l)&&Visible(&l,en)==Letters(en)&&l.lines>wide);
     for(int i=0;i<l.count;++i)CHECK(l.glyph[i].hidden||l.glyph[i].col<28);}
    {char text[]="MAG_SETTINGS 1\ntext_speed 25\n";MagSettings s;CHECK(MagParseSettings(text,"t",&s)&&s.values[MAG_SET_TEXT]==25);char over[]="MAG_SETTINGS 1\ntext_speed 2000\n";CHECK(!MagParseSettings(over,"t",&s));}
    // Proje: iki portreli bekci, konusma ve betik.
    wchar_t base[1024],folder[1100],manifest[1200],png[2][1024];CHECK(GetTempPathW(1024,base)>0&&GetFullPathNameW(L"data\\sprites\\desk.png",1024,png[0],NULL)&&GetFullPathNameW(L"data\\sprites\\cabinet.png",1024,png[1],NULL));
    swprintf_s(folder,1100,L"%lsmag-present-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {wchar_t dir[1200],path[1300];swprintf_s(dir,1200,L"%ls\\data\\portraits",folder);CHECK(CreateDirectoryW(dir,NULL));
     swprintf_s(path,1300,L"%ls\\normal.png",dir);CHECK(CopyFileW(png[0],path,FALSE));swprintf_s(path,1300,L"%ls\\angry.png",dir);CHECK(CopyFileW(png[1],path,FALSE));}
    CHECK(EdProjectAppend("image image.guard_normal portraits/normal.png")&&EdProjectAppend("image image.guard_angry portraits/angry.png")&&EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0);
    int who=EdFindAsset("@character.guard"),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(who>=0&&room>=0&&code>=0);
    // Editor: portreler karakter dosyasina; gecersiz ad ve gorsel olmayan icerik reddedilir; ayni duygu degistirilir.
    CHECK(EdSetPortrait(who,"normal",EdFindAsset("@image.guard_angry"))&&EdSetPortrait(who,"angry",EdFindAsset("@image.guard_angry"))&&EdSetPortrait(who,"normal",EdFindAsset("@image.guard_normal")));
    CHECK(!EdSetPortrait(who,"Bad Mood",EdFindAsset("@image.guard_normal"))&&!EdSetPortrait(who,"sad",room)&&!EdSetPortrait(who,"sad",-1));
    {static MnCharacter c;CHECK(EdCharacterLoad(who,&c)&&c.portraits==2&&!strcmp(c.portrait[1].mood,"normal")&&!strcmp(c.portrait[1].image,"@image.guard_normal")&&!strcmp(c.name,"GUARD"));
     CHECK(EdSetPortrait(who,"sad",EdFindAsset("@image.guard_normal"))&&EdSetPortrait(who,"sad",-1)&&EdCharacterLoad(who,&c)&&c.portraits==2);}
    int dialogue=EdNewDialogue("guard",who);CHECK(dialogue>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script));
     CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdWriteText(path,dialogue_text));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop guard 236 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text));}
    CHECK(EdBindTalk(room,"guard",dialogue));
    // Editor: dugumde bilinmeyen duygu reddedilir; onizleme oyundaki sayfa sayisini verir.
    CHECK(ExOpen(dialogue)&&ex.kind==EX_DIALOGUE&&!ExDlgSetNode(0,"{mood happy}Selam.")&&strstr(ed.error,"unknown mood")&&!strcmp(ex_dlg.node[0].text,"Kapı kapalı. {mood angry}{wave}Geri dön!{/wave}"));
    {char line[256];CHECK(EdPresentPages("@character.guard","Kısa.",1280,line,sizeof(line))==1&&strstr(line,"portre"));
     static char longer[2048];longer[0]=0;for(int i=0;i<30;++i)strcat_s(longer,sizeof(longer),"Uzun bir ceviri cumlesi. ");
     int narrow=EdPresentPages("@character.guard",longer,640,line,sizeof(line)),wide=EdPresentPages("",longer,640,line,sizeof(line));CHECK(narrow>wide&&wide>1);
     CHECK(EdPresentPages("@character.guard","{wave}acik",1280,line,sizeof(line))==-1&&strstr(line,"not closed"));}
    ex.active=false;
    // Oyun.
    CHECK(EdOpenRoom(room)&&EdPlay(640,480));CHECK(Engine_Start(640,480)&&mag_narrative.enabled);
    CHECK(!TextSpeed(5000)&&!TextSpeed(-1)&&mag_present.cps==20);                                                         // ayar Start'ta (kayda girer)
    // SayAs: konusanin adi ve portresi; once normal yuz, {mood angry}'ye gelince ofkeli yuz.
    for(int t=0;t<20&&!Talking();++t)CHECK(Steps(1));CHECK(Talking()&&TextTyping()&&mag_present.say_speaker==who);
    CHECK(Steps(2));i64 t0=(i64)Engine_Tick();uint64_t face_normal=Region(34,347,130,443),text_early=Region(152,346,620,420);
    CHECK(Steps(40)&&TextTyping());uint64_t face_angry=Region(34,347,130,443),text_later=Region(152,346,620,420);
    CHECK(face_normal!=face_angry&&text_early!=text_later&&face_normal!=0);
    i64 elapsed_mid=mag_present.elapsed_us;
    CHECK(Press()&&Talking()&&!TextTyping());                                                                              // E: sayfa tamam, panel acik
    uint64_t fx_a=Region(152,346,620,420);CHECK(Steps(3));uint64_t fx_b=Region(152,346,620,420);CHECK(fx_a!=fx_b);       // titreme ve dalga hareket eder
    // Geri sarma: daktilo durumu kayitta; o ana donunce yine yaziyor.
    CHECK(ReplaySeek(t0+40)&&Pump()&&(i64)Engine_Tick()==t0+40&&Talking()&&TextTyping()&&mag_present.elapsed_us==elapsed_mid);
    CHECK(ReplaySeek(ReplayLength())&&Pump()&&!TextTyping()&&Talking());                                                  // sona don: tamamlanmis sayfa
    CHECK(Press()&&!Talking());                                                                    // E tamamla, E kapat
    // Efektsiz metin durgundur; hiz 0 aninda.
    CHECK(TextSpeed(0)&&ScriptEvent("Plain")&&Talking()&&!TextTyping());uint64_t still_a=Region(40,346,620,420);CHECK(Steps(3));CHECK(still_a==Region(40,346,620,420));
    CHECK(Press()&&!Talking());
    // Uzun Say sayfalara bolunur (640 px: 46 harf x 4 satir), kesilmez.
    CHECK(ScriptEvent("Long")&&Talking()&&mag_present.say_page==0);CHECK(Press()&&Talking()&&mag_present.say_page>0);CHECK(Press()&&!Talking());
    // Gecersiz isaretli Say reddedilir.
    CHECK(ScriptEvent("Bad")&&Global("bad")==0&&!Talking());
    // Konusma: portre, daktilo; E once tamamlar (secim yapmaz), sonra secer.
    CHECK(TextSpeed(30)&&Talk(0)&&TalkActive()&&TextTyping()&&TalkWaiting());
    CHECK(Steps(2)&&Region(24+2,480-242+36,24+98,480-242+132)!=0);
    CHECK(Press()&&TalkActive()&&!strcmp(TalkNode(),"n1")&&!TextTyping());
    CHECK(Press()&&!TalkActive());
    EdStop();
    // Proje denetimi: bilinmeyen duygu konusma tanimini yuklemez (project_check ayni kodu kullanir).
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024));static char broken[1024];strcpy_s(broken,sizeof(broken),dialogue_text);char* at=strstr(broken,"{mood angry}");CHECK(at);memcpy(at,"{mood happy}",12);CHECK(EdWriteText(path,broken));
     CHECK(EdOpenRoom(room)&&EdPlay(640,480));(void)Engine_Start(640,480);static MnDefinitions defs;CHECK(!MnLoadDefinitions(&defs)&&strstr(mag_narrative_error,"unknown mood"));EdStop();}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; presentation: portrait + mood, typewriter (E completes first, rewind keeps it), shake/wave/color/pause, measured wrap and paging (translations never cut), editor portraits and markup check.\n",checks);
    return 0;
}
