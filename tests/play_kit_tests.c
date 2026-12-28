// Asama 21.6a: hazir davranislar, kod yazmadan ve gercek girdiyle. Masadaki belge E ile okunur (sayfa ileri/geri, oyun
// durur) ve envantere girer; save_anywhere false iken menuden kayit reddedilir; envanterde iki esya birlestirilir; esya
// ekranindan belge okunur; kayit noktasi bedel esyasini harcayarak kaydeder, bedel bitince reddeder; kapidan gecilen oda
// haritada gorunur (M), kapiyla bilinen oda "?"; yuklenen kayit gezilen odalari geri alir; ceviri sayfayi degistirir;
// project_check bozuk tarifi bildirir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagScreenError(),MagSaveError(),mag_kit_error);return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Hold(char dir,int steps){for(int i=0;i<steps;++i){GameInput in={0};if(dir=='d')in.d.is_down=true;else in.w.is_down=true;if(!Engine_Step(&in))return false;}GameInput up={0};return Engine_Step(&up);} // yurume: in.d / in.w
static bool Press(const char* name,bool release){const MagScreenDef* d=MagScreenTop();if(!d)return false;MagScreenRect view=MagScreenView(d,1280,720);for(int i=0;i<d->count;++i)if(!strcmp(d->item[i].name,name)){MagScreenRect r=MagScreenBox(d,i,view);
    GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=r.x+r.w/2;in.mouse_y=in.mouse_press_y=r.y+r.h/2;in.mouse_inside=in.mouse_press_inside=true;if(!Engine_Step(&in))return false;if(!release)return true;GameInput up={0};return Engine_Step(&up);}return false;}
static bool Top(const char* id){const MagScreenDef* d=MagScreenTop();return d&&!strcmp(d->id,id);}
static int Pump(void){int n=0;for(;n<30000&&SaveBusy();++n){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static uint64_t Hash(void){if(!Engine_Draw(&buffer))return 0;uint64_t h=1469598103934665603ULL;for(int i=0;i<1280*720;++i){h^=pixels[i];h*=1099511628211ULL;}return h;}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-kit-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    const char* names[5]={"note","battery","flashlight","lamp","ribbon"};for(int i=0;i<5;++i)CHECK(EdNewContent(MAG_CONTENT_ITEM,names[i])>=0);
    CHECK(EdNewContent(MAG_CONTENT_ROOM,"cellar")>=0);
    int room=EdFindAsset("@room.start"),second=EdFindAsset("@room.second"),code=EdFindAsset("@script.main");CHECK(room>=0&&second>=0&&code>=0);
    CHECK(Write(ed.project.entries[EdFindAsset("@item.note")].file,"MAG_ITEM 1\nname NOT\ngroup quest\ndescription OKUNACAK NOT\npage Anahtar dolapta.\\nDolap koridorda.\npage Ikinci sayfa.\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.battery")].file,"MAG_ITEM 1\nname PIL\ngroup general\ndescription YEDEK PIL\ncombine @item.flashlight @item.lamp\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.flashlight")].file,"MAG_ITEM 1\nname FENER\ngroup general\ndescription BOS FENER\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.lamp")].file,"MAG_ITEM 1\nname YANAN FENER\ngroup general\ndescription CALISAN FENER\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.ribbon")].file,"MAG_ITEM 1\nname SERIT\ngroup consumable\ndescription KAYIT SERIDI\n"));
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle BASLANGIC\nwalls\nroom 1600 900 222B32 200 420\nprop desk 180 380 40 24 AABBCC\nprop altar 520 380 40 24 CCAA88\ndoor top 540 @room.second\nread desk @item.note\nsavepoint altar @item.ribbon\n"));
    CHECK(Write(ed.project.entries[second].file,"MAG_LAYOUT 1\ntitle KORIDOR\nwalls\nroom 1600 900 2B2632 200 420\ndoor bottom 540 @room.start\ndoor right 450 @room.cellar\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@room.cellar")].file,"MAG_LAYOUT 1\ntitle MAHZEN\nwalls\nroom 1600 900 202020 200 420\ndoor left 450 @room.second\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { AddItem(ITEM_BATTERY, 1); AddItem(ITEM_FLASHLIGHT, 1); AddItem(ITEM_RIBBON, 1); Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));
    CHECK(EdReadyScreens()==ED_READY_SCREENS&&EdSetSettingKey("save_anywhere","false"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    wchar_t slot_path[1024];
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720));CHECK(MagArchivePath(slot_path,"slot1"));DeleteFileW(slot_path);
    int note=MagContentOrdinal("@item.note",MAG_CONTENT_ITEM),battery=MagContentOrdinal("@item.battery",MAG_CONTENT_ITEM),flashlight=MagContentOrdinal("@item.flashlight",MAG_CONTENT_ITEM),lamp=MagContentOrdinal("@item.lamp",MAG_CONTENT_ITEM),ribbon=MagContentOrdinal("@item.ribbon",MAG_CONTENT_ITEM);
    int start_room=Here(),hall=start_room-1,cellar=start_room-2;
    CHECK(Top("ui.main_menu")&&Key(KEY_ENTER)&&mag_screen.count==0);
    CHECK(RoomVisited(start_room)&&!RoomVisited(hall)&&!RoomVisited(cellar)&&!SaveAllowed());
    // Belge: masada E; sayfa ileri/geri; okurken oyun durur; P kapatir; belge envantere girdi.
    CHECK(Key(KEY_E)&&MagKitReading()&&mag_kit.page==0&&ItemCount(note)==1&&UIHasFocus());
    {f32 x=mag_player.x;CHECK(Hold('d',10)&&mag_player.x==x);}
    uint64_t reading=Hash();CHECK(reading!=0);
    CHECK(Key(KEY_E)&&mag_kit.page==1&&Key(KEY_LEFT)&&mag_kit.page==0&&Key(KEY_P)&&!MagKitReading()&&mag_screen.count==0);
    // Menuden kayit: save_anywhere false -> reddedilir, dosya olusmaz.
    CHECK(Key(KEY_P)&&Top("ui.pause")&&Press("saves",true)&&Top("ui.saves")&&Press("save",true)&&!SaveBusy()&&GetFileAttributesW(slot_path)==INVALID_FILE_ATTRIBUTES);
    CHECK(!strcmp(mag_kit.note,MagText(MSG_SAVE_POINT_ONLY))&&Key(KEY_P)&&Top("ui.pause"));
    // Birlestirme: envanterde pil (asagi), Birlestir, listeye don, fener (asagi), Birlestir.
    CHECK(Press("inventory",true)&&Top("ui.inventory")&&mag_screen.item==note&&Key(KEY_DOWN)&&mag_screen.item==battery&&Press("combine",true)&&mag_kit.combine==battery+1&&strstr(mag_kit.note,"+ ?"));
    CHECK(Key(KEY_UP)&&Key(KEY_DOWN)&&mag_screen.item==flashlight&&Press("combine",true));
    CHECK(ItemCount(lamp)==1&&ItemCount(battery)==0&&ItemCount(flashlight)==0&&strstr(mag_kit.note,"YANAN FENER")&&Combine(note,lamp)==-1&&ItemCount(note)==1&&ItemCount(lamp)==1);
    // Esya ekranindan okuma: listede not (yukari), Enter -> esya ekrani, Oku.
    CHECK(Key(KEY_UP)&&Key(KEY_UP)&&Key(KEY_UP)&&mag_screen.item==note&&Key(KEY_ENTER)&&Top("ui.item")&&Press("read",true)&&MagKitReading());
    CHECK(Key(KEY_P)&&!MagKitReading()&&Top("ui.item")&&Key(KEY_P)&&Key(KEY_P)&&Key(KEY_P)&&mag_screen.count==0);
    // Kayit noktasi: sunaga yuru, E -> yuvalar; kaydet bedeli harcar; bedel bitince reddedilir.
    for(int i=0;i<200&&mag_player.x<480;++i)CHECK(Hold('d',1));CHECK(mag_player.x>=480);
    CHECK(Key(KEY_E)&&Top("ui.saves")&&SaveAllowed()&&Press("save",false)&&Pump()&&GetFileAttributesW(slot_path)!=INVALID_FILE_ATTRIBUTES&&ItemCount(ribbon)==0);
    {GameInput up={0};CHECK(Engine_Step(&up));}
    CHECK(Press("save",true)&&!SaveBusy()&&strstr(mag_kit.note,"SERIT"));
    CHECK(Key(KEY_P)&&mag_screen.count==0&&Engine_Step(NULL)&&!SaveAllowed());
    // Harita: kapidan koridora; koridor gezildi, mahzen kapiyla biliniyor; M acar/kapatir.
    for(int i=0;i<300&&mag_player.y>60;++i)CHECK(Hold('w',1));
    CHECK(Key(KEY_E));for(int i=0;i<300&&Here()!=hall;++i)CHECK(Engine_Step(NULL));
    CHECK(Here()==hall&&RoomVisited(hall)&&!RoomVisited(cellar));
    {const MagKitMap* m=MagKitMapLayout();int s=MAG_ROOM_BASE-start_room,h=MAG_ROOM_BASE-hall,c=MAG_ROOM_BASE-cellar;CHECK(m->count==3&&m->x[s]==0&&m->y[s]==0&&m->x[h]==0&&m->y[h]==-1&&m->x[c]==1&&m->y[c]==-1&&!strcmp(m->title[h],"KORIDOR"));}
    CHECK(Key(KEY_M)&&Top("ui.map"));uint64_t map=Hash();CHECK(map!=0&&map!=reading&&Key(KEY_M)&&mag_screen.count==0);
    // Yukle: kayit sunaktaydi -> koridor gezilmemis, fener birlesmis.
    CHECK(LoadGame("slot1")&&Pump());CHECK(Here()==start_room&&!RoomVisited(hall)&&ItemCount(lamp)==1);
    // Ceviri: belge sayfasi dil tablosundan.
    CHECK(Write("lang/en.tsv","item.note/page1\tThe key is in the cabinet.\n")&&Language("en")&&!strcmp(MagKitPage(note,0),"The key is in the cabinet.")&&Language("tr")&&!strcmp(MagKitPage(note,1),"Ikinci sayfa."));
    EdStop();DeleteFileW(slot_path);
    // project_check: bilinmeyen esyaya tarif ve okuma kaydi hata.
    CHECK(Write(ed.project.entries[EdFindAsset("@item.flashlight")].file,"MAG_ITEM 1\nname FENER\ngroup general\ndescription BOS FENER\ncombine @item.missing @item.lamp\n"));
    ed.links_stale=true;EdRefreshLinks();{bool found=false;for(int i=0;i<ed_problem_count;++i)found=found||(ed_problems[i].error&&strstr(ed_problems[i].text,"combine"));CHECK(found);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; without game code: document read with E (pages, game paused, collected), save_anywhere false rejects menu save, inventory combine, read from item screen, save point spends its cost and refuses without it, map shows visited and door-known rooms (M), load restores visited rooms, translated pages, bad recipe reported.\n",checks);
    return 0;
}
