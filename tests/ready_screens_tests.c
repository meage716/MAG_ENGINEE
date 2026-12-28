// Asama 21.4 kabul: hazir ekranlar. Editor yedi bagli ekrani ve ayar dosyasindaki menu/pause anahtarlarini olusturur; oyun kodu
// yazilmadan: Start'ta ana menu, P duraklatir (P geri), ayarlar (ses, yazi hizi, dil), envanter -> esya inceleme (secili esya),
// gorev gunlugu (secili gorev), kayit/yukle (yuva listesi, kaydet, yukle), bastan basla ve cikis. Onizleme: uzun metin ve ceviri
// tasmasi; project_check tasmayi dil ve olculeriyle uyarir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagScreenError(),MagSaveError());return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Keys(int key,int n){for(int i=0;i<n;++i)if(!Key(key))return false;return true;}
static bool ClickItem(const char* name){const MagScreenDef* d=MagScreenTop();if(!d)return false;MagScreenRect view=MagScreenView(d,1280,720);for(int i=0;i<d->count;++i)if(!strcmp(d->item[i].name,name)){MagScreenRect r=MagScreenBox(d,i,view);
    GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=r.x+r.w/2;in.mouse_y=in.mouse_press_y=r.y+r.h/2;in.mouse_inside=in.mouse_press_inside=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}return false;}
static bool PressItem(const char* name){const MagScreenDef* d=MagScreenTop();if(!d)return false;MagScreenRect view=MagScreenView(d,1280,720);for(int i=0;i<d->count;++i)if(!strcmp(d->item[i].name,name)){MagScreenRect r=MagScreenBox(d,i,view);GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=r.x+r.w/2;in.mouse_y=in.mouse_press_y=r.y+r.h/2;in.mouse_inside=in.mouse_press_inside=true;return Engine_Step(&in);}return false;} // kayit/yukle: islem surerken adim bekler
static bool Top(const char* id){const MagScreenDef* d=MagScreenTop();return d&&!strcmp(d->id,id);}
static const char* Shown(int index,char* out,size_t cap){const MagScreenDef* d=MagScreenTop();return MagScreenText(d,&d->item[index],out,cap);}
static int Pump(void){int n=0;for(;n<30000&&SaveBusy();++n){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static int Index(const char* name){const MagScreenDef* d=MagScreenTop();for(int i=0;d&&i<d->count;++i)if(!strcmp(d->item[i].name,name))return i;return -1;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-ready-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"coin")>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdNewQuest("key","Anahtarı bul",2)>=0);
    int coin=EdFindAsset("@item.coin"),dialogue=EdNewDialogue("guard",EdFindAsset("@character.guard")),room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(coin>=0&&dialogue>=0&&room>=0&&code>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[coin].file,path,1024)&&EdWriteText(path,"MAG_ITEM 1\nname PARA\ngroup general\ndescription PARLAK BIR PARA\n"));
     CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,"void Start() { AddItem(ITEM_COIN, 1); Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"prop post 1400 410 30 24 AABBCC\n");CHECK(EdWriteText(path,text)&&EdBindTalk(room,"post",dialogue));}
    // Hazir ekranlar: yedi ekran + menu/pause; ikinci kez eklenmez; denetim temiz.
    CHECK(EdReadyScreens()==ED_READY_SCREENS&&EdReadyScreens()==0);for(int i=0;i<ED_READY_SCREENS;++i){char ref[80];snprintf(ref,sizeof(ref),"@ui.%s",ed_ready_screens[i].name);CHECK(EdFindAsset(ref)>=0);}
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    // Oyun: Start'ta ana menu (kodsuz), Yeni oyun kapatir.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&StartQuest(0));
    CHECK(Top("ui.main_menu")&&UIHasFocus()&&Key(KEY_ENTER)&&mag_screen.count==0);
    CHECK(Key(KEY_P)&&Top("ui.pause")&&Key(KEY_P)&&mag_screen.count==0);                                                      // P duraklatir, P geri
    // Ayarlar: muzik -5, yazi hizi +5, dil.
    CHECK(Key(KEY_P)&&Keys(KEY_DOWN,4)&&Key(KEY_ENTER)&&Top("ui.settings")&&mag_screen.count==2);
    {int before=AudioLevel(AUDIO_MUSIC);CHECK(Key(KEY_LEFT)&&AudioLevel(AUDIO_MUSIC)==before-5);}
    CHECK(Keys(KEY_DOWN,4)&&Key(KEY_RIGHT)&&mag_present.cps==5);
    CHECK(ClickItem("english")&&!strcmp(LanguageCurrent(),"en")&&!strcmp(MagText(MSG_SLOT_EMPTY),"empty")&&ClickItem("turkish")&&!LanguageCurrent()[0]);
    CHECK(Key(KEY_P)&&Top("ui.pause"));
    // Envanter -> esya: secili esyanin adi, aciklamasi, adedi.
    {char t[256];CHECK(ClickItem("inventory")&&Top("ui.inventory")&&mag_screen.item==0&&Key(KEY_ENTER)&&Top("ui.item"));
     CHECK(!strcmp(Shown(Index("name"),t,sizeof(t)),"PARA")&&!strcmp(Shown(Index("description"),t,sizeof(t)),"PARLAK BIR PARA")&&!strcmp(Shown(Index("count"),t,sizeof(t)),"Adet: 1"));
     uint64_t h=0;CHECK(Engine_Draw(&buffer));for(int i=0;i<1280*720;++i){h^=pixels[i];h*=1099511628211ULL;}CHECK(h!=0);
     CHECK(Key(KEY_P)&&Top("ui.inventory")&&Key(KEY_P)&&Top("ui.pause"));}
    // Gorev gunlugu: secili gorev basligi, durumu, adimi.
    {char t[256],rows[32][MAG_SCREEN_ROW];CHECK(ClickItem("quests")&&Top("ui.quests")&&mag_screen.quest==0);const MagScreenDef* d=MagScreenTop();CHECK(MagScreenListRows(&d->item[Index("log")],rows,32)==1&&!strcmp(rows[0],"Anahtarı bul - sürüyor"));
     CHECK(!strcmp(Shown(Index("quest"),t,sizeof(t)),"Anahtarı bul")&&!strcmp(Shown(Index("status"),t,sizeof(t)),"Durum: sürüyor  0 / 2")&&Key(KEY_P));}
    // Kayit/yukle: 2. yuva sec, kaydet; durumu degistir; yukle -> geri gelir.
    wchar_t slot_path[1024];CHECK(MagArchivePath(slot_path,"slot2"));DeleteFileW(slot_path);
    {char rows[32][MAG_SCREEN_ROW];CHECK(ClickItem("saves")&&Top("ui.saves")&&mag_screen.slot==1);const MagScreenDef* d=MagScreenTop();CHECK(MagScreenListRows(&d->item[Index("slots")],rows,32)==6&&strstr(rows[1],"Kayıt 2 - boş"));
     CHECK(Key(KEY_DOWN)&&mag_screen.slot==2&&PressItem("save")&&Pump()&&GetFileAttributesW(slot_path)!=INVALID_FILE_ATTRIBUTES);
     CHECK(MagScreenListRows(&d->item[Index("slots")],rows,32)==6&&!strstr(rows[1],"boş"));
     CHECK(AddItem(0,2)&&ItemCount(0)==3&&PressItem("load")&&Pump()&&ItemCount(0)==1);}
    // Bastan basla: ana menu yeniden; Cikis: cikis istegi.
    CHECK(ScreenClose("")||true);while(mag_screen.count)CHECK(ScreenClose(""));
    CHECK(Key(KEY_P)&&ClickItem("restart")&&Engine_Step(NULL)&&Top("ui.main_menu")&&!Engine_QuitRequested());
    CHECK(ClickItem("quit")&&Engine_QuitRequested());
    EdStop();DeleteFileW(slot_path);
    // Uzun proje adi (28 bayt): ana menunun basligi kutusundan tasmaz.
    {static MagScreenDef d;static char body[4096];wchar_t keep[1024];char list[400];wcscpy_s(keep,1024,mag_editor_root);
     snprintf(body,sizeof(body),ed_ready_screens[0].body,"true");wcscpy_s(mag_editor_root,1024,L"C:\\oyun\\Terk Edilmis Kosk 1878 Kis\\data");EdReadyTitle(body,sizeof(body));wcscpy_s(mag_editor_root,1024,keep);
     CHECK(strstr(body,"Terk Edilmis Kosk 1878 Kis")&&EdScreenParseText(body,&d,"ui.main_menu")&&EdScreenOverflowReport(&d,1280,720,"",0,list,sizeof(list))==0);}
    // Onizleme ve denetim: uzun metinde ana menu tasar; ceviride uzun dugme metni dil ve olculeriyle uyarilir.
    {static MagScreenDef d;wchar_t path[1024];static char text[8192];int menu=EdFindAsset("@ui.main_menu");CHECK(MagEditorAssetPath(ed.project.entries[menu].file,path,1024)&&EdRead(path,text,sizeof(text))&&EdScreenParseText(text,&d,"ui.main_menu"));
     char list[400];CHECK(EdScreenOverflowReport(&d,1280,720,"",0,list,sizeof(list))==0&&EdScreenOverflowReport(&d,800,600,"",100,list,sizeof(list))>=1&&strstr(list,"continue"));
     CHECK(MagEditorAssetPath("lang/en.tsv",path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,"ui.pause/resume\tContinue the adventure from where you stopped\n"));}
    ed.links_stale=true;EdRefreshLinks();
    {bool warned=false;for(int i=0;i<ed_problem_count;++i)warned=warned||(!ed_problems[i].error&&strstr(ed_problems[i].text,"screen element 'resume' text overflows (en:"));CHECK(warned&&ed_problem_errors==0);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; ready screens: main menu at start and P pause without game code, settings (volume, text speed, language), inventory -> item, quest log, save/load slots, restart and quit; long-text and translation overflow reported.\n",checks);
    return 0;
}
