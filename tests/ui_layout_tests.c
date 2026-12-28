#include "test_runtime.h"
#include <stdio.h>
static struct { int clicked,volume; bool toggle; } game;
static u32 pixels[1000*700];static GameOffscreenBuffer buffer={pixels,1000,700,4000};
void Start(void){Project("project.mag");MagRememberVersion(&game,sizeof(game),1);SaveIdentity("ui-stage10-test");TimeTools(true);game.clicked=0;game.volume=50;game.toggle=false;Player(100,100);}
void Game(void){UIModal(true);UIPanel(UI_CENTER,360,360);MagUIMessage("Çığ, ölçü ve Türkçe");if(UIButton(10,"Başla"))++game.clicked;game.toggle=UIToggle(20,"Müzik",game.toggle);game.volume=UISlider(30,"Ses",game.volume);UIEnabled(false);UIButton(40,"Kilitli");UIEnd();Walk();}
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,MagUIError(),MagSaveError());return 1;}}while(0)
static bool Pump(void){for(int i=0;i<10000 && SaveBusy();++i){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy() && !MagSaveError()[0];}
int main(void){int checks=0;CHECK(Engine_Start(1000,700));CHECK(TextLength("ÇığÖşüİı")==8);CHECK(TextWidth("Ölçü\nİ")==48);CHECK(TextLength("\xF0\x9F\x98\x80")==1);CHECK(TextLength("\xED\xA0\x80")==3);CHECK(TextLength("\xF0")==1);
 char short_text[4];MagUTF8Copy(short_text,sizeof(short_text),"Açğ");CHECK(!strcmp(short_text,"Aç"));CHECK(!UIScale(74)&&!UIScale(201)&&UIScale(125));CHECK(!UIPreview(100,100)&&UIPreview(1280,720)&&UIPreview(0,0));UIScale(100);
 char line[257];CHECK(MagWidgetLine("bir iki üç",256,7,line)==8 && !strcmp(line,"bir iki"));CHECK(MagWidgetLines("bir iki üç",7)==2);
 GameInput in={0};in.enter.pressed=true;CHECK(Engine_Step(&in)&&game.clicked==1);in=(GameInput){0};in.tab.pressed=true;CHECK(Engine_Step(&in)&&mag_widgets.focus==20);in=(GameInput){0};in.enter.pressed=true;CHECK(Engine_Step(&in)&&game.toggle);in=(GameInput){0};in.tab.pressed=true;CHECK(Engine_Step(&in)&&mag_widgets.focus==30);in=(GameInput){0};in.right.pressed=true;in.right.is_down=true;CHECK(Engine_Step(&in)&&game.volume==55&&MagPlayerX()==100);in=(GameInput){0};in.tab.pressed=true;CHECK(Engine_Step(&in)&&mag_widgets.focus==10);
 in=(GameInput){0};in.tab.pressed=true;in.shift.is_down=true;CHECK(Engine_Step(&in)&&mag_widgets.focus==30);
 // Click uses panel scale and anchor; a disabled widget never captures focus.
 f32 x,y,s;MagWidgetGeometry(0,&x,&y,&s);in=(GameInput){0};in.mouse_left.pressed=true;in.mouse_press_inside=true;in.mouse_press_x=x+30;in.mouse_press_y=y+mag_widgets.items[1].y+10;in.mouse_x=in.mouse_press_x;in.mouse_y=in.mouse_press_y;CHECK(Engine_Step(&in)&&game.clicked==2&&mag_widgets.focus==10);
 size_t size=MagSnapshotSize();u8* before=malloc(size),*after=malloc(size);CHECK(before&&after);MagSnapshotCopy(before,false);CHECK(Engine_Draw(&buffer)&&Engine_Draw(&buffer));MagSnapshotCopy(after,false);CHECK(!memcmp(before,after,size));
 CHECK(UIScale(150)&&UIPreview(800,600));MagWidgetGeometry(0,&x,&y,&s);in=(GameInput){0};in.mouse_left.pressed=true;in.mouse_press_inside=true;in.mouse_press_x=x+30*s;in.mouse_press_y=y+(mag_widgets.items[1].y+10)*s;in.mouse_x=999;CHECK(Engine_Step(&in)&&game.clicked==3);UIScale(100);UIPreview(0,0);
 CHECK(MagValidateWidgets(&mag_widgets));MagWidgets bad=mag_widgets;bad.items[0].panel=8;CHECK(!MagValidateWidgets(&bad));
 CHECK(Bind(INPUT_CUSTOM+11,KEY_F)&&BoundKey(INPUT_CUSTOM+11)==KEY_F&&!Bind(INPUT_LEFT+32,KEY_E));UIModal(false);in=(GameInput){0};in.f.pressed=true;mag_input=&in;CHECK(MagActionPressed(INPUT_CUSTOM+11));UIModal(true);CHECK(!MagActionPressed(INPUT_CUSTOM+11));mag_input=NULL;
 GameInput out;in=(GameInput){0};in.tab.pressed=true;in.enter.is_down=true;MagDiskInput packed=MagPackInput(&in);CHECK(MagUnpackInput(&packed,&out)&&out.tab.pressed&&out.enter.is_down);Engine_BeginInputFrame(&out);CHECK(!out.tab.pressed&&out.enter.is_down);Engine_ReleaseInput(&out);CHECK(!out.enter.is_down);
 CHECK(Engine_Start(1000,700));in=(GameInput){0};in.tab.pressed=true;CHECK(Engine_Step(&in));in=(GameInput){0};in.enter.pressed=true;CHECK(Engine_Step(&in));MagTrace expected=MagCaptureTrace();i64 tick=(i64)Engine_Tick();CHECK(ReplaySeek(0)&&Pump());CHECK(ReplaySeek(tick)&&Pump());MagTrace actual=MagCaptureTrace();CHECK(MagTraceDigest(&expected)==MagTraceDigest(&actual));
 CHECK(SaveGame("stage10-ui")&&Pump());CHECK(Engine_Step(NULL));CHECK(LoadGame("stage10-ui")&&Pump());actual=MagCaptureTrace();CHECK(MagTraceDigest(&expected)==MagTraceDigest(&actual));
 // Invalid layout cannot accidentally activate an invisible button.
 MagBeginWidgets();CHECK(UIPanel(UI_TOP_LEFT,120,60));CHECK(!UIButton(1,"Too long for panel"));CHECK(MagUIError()[0]);UIEnd();CHECK(!UIButton(1,"X"));
 // Failed VM event rolls back both settings and UI state.
 MagWidgets saved=mag_widgets;const char* code="void Start() {} void Game() {} void Crash() { UIScale(150); Bind(INPUT_CUSTOM+11,KEY_E); int x=1/0; }";MlHost host=MagScriptHostInfo();CHECK(MlCompile(&mag_script_program,code,&host,&mag_script_error));MlReset(&mag_script_program,&mag_script_state);CHECK(!ScriptEvent("Crash")&&!memcmp(&saved,&mag_widgets,sizeof(saved)));
 // Preferences: checksum validation and disk roundtrip in a unique temporary profile.
 CHECK(Engine_Start(1000,700));char id[49];sprintf_s(id,sizeof(id),"test-ui-%lu",GetCurrentProcessId());CHECK(UserSettings(id));CHECK(UIScale(150)&&Bind(INPUT_CUSTOM+11,KEY_F)&&Volume(AUDIO_MUSIC,35));Engine_StoreUserSettings();wchar_t path[1024];CHECK(MagPreferencesPath(id,path));mag_preferences_count=0;mag_preferences_active=-1;MagResetWidgets();CHECK(UserSettings(id)&&UIScaleLevel()==150&&BoundKey(INPUT_CUSTOM+11)==KEY_F&&mag_audio.target[AUDIO_MUSIC]==350);MagPreferences corrupt=mag_preferences_cache[0].value;corrupt.scale=0;CHECK(!MagPreferencesValid(&corrupt));CHECK(DeleteFileW(path));mag_preferences_active=-1;
 CHECK(Engine_Start(1000,700)&&Script("interface_demo.magc")&&ScriptStep());
 free(before);free(after);printf("PASS: %d UI layout checks; Unicode, focus, scale, capture, persistence, replay, rollback and preferences.\n",checks);return 0;}
