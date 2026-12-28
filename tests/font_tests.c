// Asama 21.1 kabul: kullanici istedigi fontu ekler. TTF (sistemdeki Arial, projeye kopyalanir) ve resimden font (5x7 harflerden
// uretilen PNG) editorle eklenir; olcum orantili ve kerningli, eksik harf yedekten, en sonda 5x7. Varsayilan font ayar dosyasindan,
// konusma fontu karakter dosyasindan. Kullanicinin fontuyla Say ve konusma cizilir; ekransiz ve cizimli calisma ayni sayfalari ve
// ayni izi verir. Denetim: bozuk tanim dosya:satirla hata, metinde fontun cizemedigi harf ve yazilmamis lisans uyari.
#include "../src/editor/editor_runtime.h"
#include "../tools/visual_check.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagFontError(),mag_narrative_error);return 1;}}while(0)
static u32 pixels[640*480];static GameOffscreenBuffer buffer={pixels,640,480,640*4};
static GameInput Key(bool e){GameInput in={0};in.e.is_down=in.e.pressed=e;return in;}
static int Lit(u32 background,int* soft){int n=0;*soft=0;for(int i=0;i<640*480;++i){u32 p=pixels[i]&0xFFFFFF;if(p==background)continue;++n;u32 r=(p>>16)&255;if(r>0&&r<255)++*soft;}return n;}
static void Fill(u32 c){for(int i=0;i<640*480;++i)pixels[i]=c;}
static const EdProblem* Problem(const char* text){for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,text))return &ed_problems[i];return NULL;}
static const char* long_text="Bu metin bilerek uzun yazildi: kullanicinin fontuyla kelimeden sarilir ve sayfalara bolunur. Her sayfa panelin yuksekligine gore satir alir; E sayfayi tamamlar, sonra ilerler. Hicbir harf kaybolmaz; uzun ceviriler de boyle, sayfa sayfa ve tam.";
// Ayni girdilerle Say sayfalarini sayar; draw: her adimda cizer. Donus: sayfa sayisi; iz digest'e yazilir.
static int Pages(bool draw,uint64_t* digest){
    if(!EdPlay(640,480)||!Engine_Start(640,480)||!ScriptEvent("Long"))return -1;int pages=1;
    for(int t=0;t<40&&Talking();++t){int before=mag_present.say_page;GameInput in=Key((t%2)==0);if(!Engine_Step(&in))return -1;if(draw&&!Engine_Draw(&buffer))return -1;if(Talking()&&mag_present.say_page!=before)++pages;}
    MagTrace trace=MagCaptureTrace();*digest=MagTraceDigest(&trace);EdStop();return Talking()?-1:pages;}
int main(void){
    int checks=0;
    // Tanim dosyasi: hatalar satiriyla.
    {const char* bad[]={"MAG_FONT 2\n","MAG_FONT 1\nfile a.ttf\n","MAG_FONT 1\nfile a.ttf\nsize 12\nimage @image.x\n","MAG_FONT 1\nimage @image.x\ncell 8 8\n","MAG_FONT 1\nfile a.ttf\nsize 999\n","MAG_FONT 1\nfile a.ttf\nsize 12\ncolour red\n","MAG_FONT 1\nfile a.woff\nsize 12\n"};
     for(int i=0;i<7;++i){static char text[256];static MagFont f;memset(&f,0,sizeof(f));strcpy_s(text,sizeof(text),bad[i]);CHECK(!MagFontParse(text,"fonts/x.mag",&f)&&strstr(MagFontError(),"FONT fonts/x.mag:"));}
     static char ok[]="MAG_FONT 1\nfile fonts/a.ttf\nsize 18\nline 24\nfallback pixel\nlicense OFL-1.1\n";static MagFont f;memset(&f,0,sizeof(f));CHECK(MagFontParse(ok,"fonts/x.mag",&f)&&f.ttf&&f.size==18&&f.line==24&&!strcmp(f.license,"OFL-1.1"));}
    // Proje: Arial (sistem fontu, projeye kopyalanir) ve 5x7 harflerden uretilen resimden font.
    wchar_t base[1024],folder[1100],manifest[1200],ttf[1024],png[1200];CHECK(GetTempPathW(1024,base)>0&&GetEnvironmentVariableW(L"WINDIR",ttf,1024)>0);wcscat_s(ttf,1024,L"\\Fonts\\arial.ttf");CHECK(GetFileAttributesW(ttf)!=INVALID_FILE_ATTRIBUTES);
    swprintf_s(folder,1100,L"%lsmag-font-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {static u32 sheet[192*120];for(int i=0;i<192*120;++i)sheet[i]=0;GameOffscreenBuffer b={sheet,192,120,192*4};GameOffscreenBuffer* old=mag_buffer;mag_buffer=&b;
     for(int c=32;c<127;++c){char s[2]={(char)c,0};int k=c-32;MagFontText(0,(f32)((k%16)*12),(f32)((k/16)*20+4),0xFFFFFF,s,1.0f);}mag_buffer=old;
     swprintf_s(png,1200,L"%ls\\piksel_kaynak.png",folder);CHECK(VisualSavePng(png,sheet,192,120));}
    int govde=EdImportFont(ttf,"govde",28),piksel=EdImportFont(png,"piksel",0);CHECK(govde>=0&&piksel>=0&&EdFindAsset("@image.piksel_font")>=0);
    CHECK(EdImportFont(ttf,"govde",20)<0&&EdImportFont(ttf,"Bad",20)<0&&EdImportFont(ttf,"boyut",999)<0);                 // ayni ad, gecersiz ad ve boyut
    {wchar_t path[1024];static char text[4096];CHECK(MagEditorAssetPath(ed.project.entries[govde].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"file fonts/govde.ttf")&&strstr(text,"size 28"));
     CHECK(MagEditorAssetPath(ed.project.entries[piksel].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"cell 12 20")&&strstr(text,"image @image.piksel_font"));}
    // Karakter ve konusma: konusma fontu resimden font; dugum metninde fontlarin cizemedigi bir harf (U+E000).
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0);int guard=EdFindAsset("@character.guard");CHECK(EdSetCharacterFont(guard,"@font.piksel")&&!EdSetCharacterFont(guard,"@font.yok"));
    {static MnCharacter c;CHECK(EdCharacterLoad(guard,&c)&&!strcmp(c.font,"@font.piksel"));}
    int dialogue=EdNewDialogue("guard",guard),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(dialogue>=0&&room>=0&&code>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file,path,1024)&&EdWriteText(path,"MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\nnode|n1|end|Agir kapi \xEE\x80\x80 kilitli.\n"));
     char script[1024];sprintf_s(script,sizeof(script),"event Long() { Say(\"%s\"); }\nvoid Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n",long_text);CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop post 1400 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text)&&EdBindTalk(room,"post",dialogue));}
    // Olcum: 5x7 esit genislikli; TTF orantili ve kerningli; resimden font hucre genisliginde; eksik harf.
    CHECK(EdOpenRoom(room)&&EdPlay(640,480)&&Engine_Start(640,480));
    int g=Font("@font.govde"),p=Font("@font.piksel");CHECK(g>0&&p>0&&g!=p&&Font("pixel")==0&&Font("@font.govde")==g);CHECK(Font("@font.yok")==-1&&strstr(MagFontError(),"unknown font"));
    CHECK(TextMeasure(0,"iiii")==48&&TextMeasure(0,"WWWW")==48&&TextMeasure(g,"iiii")<TextMeasure(g,"WWWW")&&TextMeasure(g,"AV")<=TextMeasure(g,"A")+TextMeasure(g,"V"));
    CHECK(TextMeasure(p,"AB")==24&&TextMeasure(g,"a\nbbbb")==TextMeasure(g,"bbbb"));
    CHECK(FontMissing(g,"Ağır İş Çok Güzel")==0&&FontMissing(g,"x\xEE\x80\x80")==0xE000&&FontMissing(0,"Ж")==0x416&&FontMissing(g,"Ж")==0&&FontMissing(p,"ğ")==0);  // p'nin yedegi 5x7: Turkce var
    CHECK(MagFontLine(g)>=20&&MagFontLine(p)==22&&MagFontLine(0)==20);
    // Cizim: TTF yumusak kenarli; resimden font 5x7 ile birebir ayni pikseller (ayni harflerden uretildi).
    {GameOffscreenBuffer* old=mag_buffer;mag_buffer=&buffer;int soft;Fill(0);MagFontText(g,20,20,0xFFFFFF,"Merhaba Dünya",1.0f);int lit=Lit(0,&soft);CHECK(lit>200&&soft>20);
     Fill(0);MagFontText(0,100,100,0xFFFFFF,"ABC123",1.0f);static u32 a[640*480];memcpy(a,pixels,sizeof(a));Fill(0);MagFontText(p,100,100-4,0xFFFFFF,"ABC123",1.0f);CHECK(!memcmp(a,pixels,sizeof(a)));
     Fill(0);MagFontText(p,100,100,0xFFFFFF,"\xEE\x80\x80",1.0f);CHECK(Lit(0,&soft)>0);mag_buffer=old;}                        // eksik harf: 5x7 kutu
    // Duzen: orantili font satir genisligini asmaz; x 12'nin kati olmak zorunda degil.
    {static MnLayout l;CHECK(MnLayoutTextPx(long_text,NULL,g,200,0,&l)&&l.lines>2);bool odd=false;
     for(int i=0;i<l.count;++i){const MnGlyph* q=&l.glyph[i];if(q->hidden)continue;size_t u;u32 c=MagUTF8(long_text+q->byte,q->len,&u);CHECK(q->x+MagFontAdvance(g,0,c)<=200+2);odd=odd||(q->x%12)!=0;}CHECK(odd);}
    // Varsayilan font: TextWidth onu kullanir; kayda girer.
    CHECK(FontDefault("@font.govde")&&!strcmp(mag_font_default,"@font.govde")&&TextWidth("iiii")==TextMeasure(g,"iiii")&&FontDefault("pixel")&&!mag_font_default[0]&&!FontDefault("@font.yok"));
    // Konusma: konusanin fontu (resimden font) duzeni belirler.
    CHECK(Talk(0)&&TalkActive()&&MagTalkFont(MAG_WIN_TALK,MnSpeaker())==p);
    {MagPresentSource s;CHECK(MagPresentCurrent(&s)&&s.font==p&&s.line==22&&s.lines==2);}
    CHECK(TalkCancel());EdStop();
    // Ayar dosyasi: varsayilan font; Say o fontla sayfalanir. Ekransiz ve cizimli ayni sayfa sayisi ve ayni iz.
    CHECK(EdSetDefaultFont("@font.govde"));{int s=EdFindAsset("@settings.game");wchar_t path[1024];static char text[4096];CHECK(s>=0&&MagEditorAssetPath(ed.project.entries[s].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,"font @font.govde"));}
    uint64_t d1=0,d2=0;int headless=Pages(false,&d1),drawn=Pages(true,&d2);CHECK(headless>=2&&headless==drawn&&d1==d2);
    CHECK(EdPlay(640,480)&&Engine_Start(640,480)&&!strcmp(mag_font_default,"@font.govde"));
    {MagPresentSource s;CHECK(ScriptEvent("Long")&&MagPresentCurrent(&s)&&s.font==g&&s.width==552);}EdStop();
    {uint64_t d3=0;CHECK(EdSetDefaultFont("pixel"));int pixel_pages=Pages(false,&d3);CHECK(pixel_pages>=2&&mag_font_default[0]==0);}          // ayar pixel: 5x7 ile de sayfalanir
    // Denetim: metinde cizilemeyen harf (uyari, dosya:satir), lisans yazilmamis (uyari); bozuk tanim (hata).
    ed.links_stale=true;EdRefreshLinks();
    {const EdProblem* q=Problem("font @font.piksel cannot draw");CHECK(q&&!q->error&&!strcmp(q->file,"story/guard_talk.mag")&&q->line==5);}
    CHECK(Problem("font license not recorded")&&ed_problem_errors==0);
    {wchar_t path[1024];static char text[4096],broken[4096];CHECK(MagEditorAssetPath(ed.project.entries[govde].file,path,1024)&&EdRead(path,text,sizeof(text)));char* at=strstr(text,"size 28\n");CHECK(at);
     *at=0;sprintf_s(broken,sizeof(broken),"%ssize 999\n%s",text,at+8);CHECK(EdWriteText(path,broken));}                                // size 999
    ed.links_stale=true;EdRefreshLinks();{const EdProblem* q=Problem("size: 4..200 px");CHECK(q&&q->error);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; fonts: user TTF and bitmap font added in the editor, proportional + kerning metrics, fallback to 5x7, default and speaker fonts drive Say/dialogue layout, headless == drawn, coverage and license warnings, broken font file reported.\n",checks);
    return 0;
}
