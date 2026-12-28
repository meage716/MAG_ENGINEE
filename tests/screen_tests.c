// Asama 21.3 kabul: UI duzenleyici. Ekran bir veri dosyasidir (ui, MAG_SCREEN 1); oyun kodu yalniz Screen("@ui.pause") der.
// Oyunda: modal ekran oyun girdisini alir; odak (Tab/oklar), Enter, fare; dugme -> hazir eylem (close, event:Ad), ac/kapa ve ayar ->
// GAME degeri, gosterge -> can, liste -> envanter; metinde {GAME.x} ve ceviri. Editor islemleriyle (tasi, boyutla, metin, tema, ekle,
// hizala) gorunum degisir; oyun kodu dosyasi bayt bayt ayni kalir ve ayni girdiler ayni oyun sonucunu verir. Denetim: GAME adi ve
// ekran baglari.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagScreenError(),MagScriptError());return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static i64 Global(const char* name){for(int i=0;i<mag_script_program.global_count;++i)if(!strcmp(mag_script_program.globals[i],name))return mag_script_state.globals[i].n;return -999;}
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Hold(int key,int frames){for(int i=0;i<frames;++i){GameInput in={0};in.keys[key].is_down=true;if(!Engine_Step(&in))return false;}return true;}
static bool Press(f32 x,f32 y){GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=x;in.mouse_y=in.mouse_press_y=y;in.mouse_inside=in.mouse_press_inside=true;return Engine_Step(&in);}
static bool Click(f32 x,f32 y){GameInput up={0};return Press(x,y)&&Engine_Step(&up);}
static uint64_t Hash(void){if(!Engine_Draw(&buffer))return 0;uint64_t h=1469598103934665603ULL;for(int i=0;i<1280*720;++i){h^=pixels[i];h*=1099511628211ULL;}return h;}
static const char* screen=
    "MAG_SCREEN 1\ndesign 1280 720\nmodal true\ntheme panel=20272F accent=BFA77A text=EBE9E3 dim=78818B\n"
    "panel root 0 0 600 420 anchor=center\n"
    "text title 0 20 600 40 parent=root align=center text=\"Duraklatıldı\" size=2\n"
    "button resume 150 80 300 44 parent=root text=\"Devam\" action=close\n"
    "toggle sound 150 134 300 40 parent=root text=\"Ses\" bind=GAME.sound_on\n"
    "slider volume 150 184 300 40 parent=root text=\"Ses düzeyi {GAME.volume}\" bind=GAME.volume\n"
    "gauge hp 150 234 300 24 parent=root text=\"Can\" bind=HEALTH max=100\n"
    "list bag 150 266 300 100 parent=root source=inventory rows=3\n"
    "button quit 150 372 300 40 parent=root text=\"Vedalaş\" action=event:Bye\n";
static const char* script="int byes;\nevent Bye() { byes += 1; ScreenClose(\"\"); }\nvoid Start() { AddItem(ITEM_COIN, 1); Room(ROOM_START); }\n"
    "void Game() { PlayerControl(); if (Pressed(KEY_P) && !ScreenShown(\"@ui.pause\")) { Screen(\"@ui.pause\"); } }\n";
// Ayni girdi dizisi: P ile ac, Tab ses, Enter ac/kapa, Tab ayar, sag x2, Tab liste, Tab vedalas, Enter.
static bool Sequence(void){return Key(KEY_P)&&Key(KEY_TAB)&&Key(KEY_ENTER)&&Key(KEY_TAB)&&Key(KEY_RIGHT)&&Key(KEY_RIGHT)&&Key(KEY_TAB)&&Key(KEY_TAB)&&Key(KEY_ENTER);}
int main(void){
    int checks=0;
    // Ayristirma: hatalar satiriyla; yazici tek bicim (yaz -> oku -> yaz ayni).
    {const char* bad[]={"MAG_SCREEN 2\n","MAG_SCREEN 1\nwidget a 0 0 10 10\n","MAG_SCREEN 1\npanel a 0 0 10 10 colour=1\n","MAG_SCREEN 1\ntext a 0 0 10 10 parent=b\n",
        "MAG_SCREEN 1\npanel a 0 0 10 10\npanel a 0 0 10 10\n","MAG_SCREEN 1\nbutton b 0 0 10 10 action=fly\n","MAG_SCREEN 1\ngauge g 0 0 10 10 bind=SCORE\n","MAG_SCREEN 1\nimage i 0 0 10 10\n","MAG_SCREEN 1\npanel a 0 0 0 10\n"};
     for(int i=0;i<9;++i){static MagScreenDef d;static char text[512];memset(&d,0,sizeof(d));strcpy_s(d.id,sizeof(d.id),"ui.t");strcpy_s(text,sizeof(text),bad[i]);CHECK(!MagScreenParse(text,&d)&&strstr(d.error,"SCREEN ui.t:"));}
     static MagScreenDef d;static char a[4096],b[4096];CHECK(EdScreenParseText(screen,&d,"ui.pause")&&d.count==8&&d.modal&&d.item[1].parent==0&&d.item[2].kind==SC_BUTTON&&!strcmp(d.item[7].action,"event:Bye"));
     CHECK(EdScreenWrite(&d,a,sizeof(a))&&EdScreenParseText(a,&d,"ui.pause")&&EdScreenWrite(&d,b,sizeof(b))&&!strcmp(a,b)&&strstr(a,"text=\"Ses düzeyi {GAME.volume}\""));}
    // Proje.
    wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-screen-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"coin")>=0&&EdAddGameName("sound_on",true)&&EdAddGameName("volume",false));
    int ui=EdNewScreen("pause"),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(ui>=0&&room>=0&&code>=0);
    static char code_before[4096],code_after[4096];
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[ui].file,path,1024)&&EdWriteText(path,screen));CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script)&&EdRead(path,code_before,sizeof(code_before)));}
    // Oyun 1.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));
    CHECK(Key(KEY_P)&&ScreenShown("@ui.pause")&&UIHasFocus()&&mag_screen.count==1&&mag_screen.focus[0]==2);                      // odak: ilk dugme
    {f32 x=mag_player.x;CHECK(Hold(KEY_D,20)&&mag_player.x==x);}                                                               // modal: oyuncu yurumez
    uint64_t look1=Hash();CHECK(look1!=0);
    {const MagScreenDef* d=MagScreenTop();MagScreenRect view=MagScreenView(d,1280,720);MagScreenRect r=MagScreenBox(d,2,view);CHECK(Click(r.x+r.w/2,r.y+r.h/2)&&!ScreenShown("@ui.pause"));}  // fare: Devam -> close
    CHECK(Sequence()&&MagFlag(0)&&MagValue(0)==10&&Global("byes")==1&&!ScreenShown("@ui.pause"));                            // ac/kapa, ayar, event:Bye
    {char text[256];CHECK(Screen("@ui.pause"));const MagScreenDef* d=MagScreenTop();CHECK(!strcmp(MagScreenText(d,&d->item[4],text,sizeof(text)),"Ses düzeyi 10"));
     char rows[32][MAG_SCREEN_ROW];CHECK(MagScreenListRows(&d->item[6],rows,32)==1&&!strcmp(rows[0],"Coin"));
     MagScreenRect view=MagScreenView(d,1280,720);MagScreenRect r=MagScreenBox(d,4,view);CHECK(Press(r.x+r.w*0.75f,r.y+r.h/2)&&MagValue(0)==75&&ScreenButton("volume")&&Hold(KEY_W,1)&&!ScreenButton("volume"));   // fare: ayar %75
     CHECK(Key(KEY_TAB)&&mag_screen.focus[0]==6&&Key(KEY_ENTER)&&ScreenShown("@ui.pause"));}                                   // liste: eylemsiz
    CHECK(ScreenClose("@ui.pause")&&!ScreenClose("")&&!Screen("@ui.yok")&&strstr(MagScreenError(),"unknown ui"));
    EdStop();
    // Editorde gorunum: dugmeyi tasi, boyutla, baslik metni, tema, yeni oge ekle ve ortala. Oyun kodu dosyasi degismez.
    CHECK(ExOpen(ui)&&ex.kind==EX_SCREEN&&ex_screen.ok&&ex_screen.count==8);
    CHECK(ExScreenMove(2,170,90)&&ex_screen.item[2].x==168&&ExScreenResize(2,330,50)&&ex_screen.item[2].w==328&&ExScreenSet(1,"text","Mola")&&ExScreenTheme("accent","66CFE6"));
    {int n=ExScreenAdd(SC_TEXT,0);CHECK(n==8&&ex_screen.item[8].parent==0&&ExScreenAlign(n,1)&&ex_screen.item[8].anchor==1&&ExScreenSet(n,"text","Ayarlar"));}
    CHECK(!ExScreenSet(2,"name","quit")&&!ExScreenSet(2,"anchor","middle")&&!ExScreenTheme("accent","zz"));                    // reddedilenler
    CHECK(ExSave());ex.active=false;
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdRead(path,code_after,sizeof(code_after))&&!strcmp(code_before,code_after));}
    // Oyun 2: ayni girdiler ayni sonuc; gorunum farkli.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720));
    CHECK(Key(KEY_P)&&ScreenShown("@ui.pause"));uint64_t look2=Hash();CHECK(look2!=0&&look2!=look1);
    {char text[256];const MagScreenDef* d=MagScreenTop();CHECK(!strcmp(MagScreenText(d,&d->item[1],text,sizeof(text)),"Mola")&&d->accent==0x66CFE6);}
    CHECK(ScreenClose("")&&Sequence()&&MagFlag(0)&&MagValue(0)==10&&Global("byes")==1);
    // Ceviri: ui.pause/oge kimligi.
    {wchar_t path[1024];CHECK(MagEditorAssetPath("lang/en.tsv",path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,"ui.pause/title\tBreak\n"));
     MagLanguageReset();CHECK(Language("en")&&Screen("@ui.pause"));char text[256];const MagScreenDef* d=MagScreenTop();CHECK(!strcmp(MagScreenText(d,&d->item[1],text,sizeof(text)),"Break"));}
    EdStop();
    // Denetim: bilinmeyen GAME adi ve olmayan ekran baglantisi hata; cevrilmemis ekran metni uyari.
    ed.links_stale=true;EdRefreshLinks();
    {bool missing=false;for(int i=0;i<ed_problem_count;++i)missing=missing||(!ed_problems[i].error&&strstr(ed_problems[i].text,"missing translation for ui.pause/resume"));CHECK(missing&&ed_problem_errors==0);}
    {wchar_t path[1024];static char text[4096];CHECK(MagEditorAssetPath(ed.project.entries[ui].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"toggle music 10 10 100 30 bind=GAME.music\nbutton next 10 50 100 30 action=open:@ui.yok\n");CHECK(EdWriteText(path,text));}
    ed.links_stale=true;EdRefreshLinks();
    {bool game=false,link=false;for(int i=0;i<ed_problem_count;++i){game=game||(ed_problems[i].error&&strstr(ed_problems[i].text,"GAME.music is not"));link=link||(ed_problems[i].error&&strstr(ed_problems[i].text,"@ui.yok"));}CHECK(game&&link);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; UI screens: data-driven modal screen (focus, Enter, mouse, close/event actions, toggle/slider/gauge/list bound to game values, {GAME.x} text, translation); editor moves/resizes/retexts/themes/adds/aligns and the look changes while the game code file and the game result stay the same; project check.\n",checks);
    return 0;
}
