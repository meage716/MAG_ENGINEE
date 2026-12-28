// API v2 uctan uca: veri odalari, On/EVENT/ROOM, GAME degerleri, Spawn, mini oyun baglama,
// esya etkileri, Expect/Watch, kararli tutamaclar ve kayit. Oyun: src/game/main_game.c.
#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,Error()); return 1; } } while(0)
static u32 pixels[1280*720]; static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static bool Steps(int n) { for(int i=0;i<n;++i) if(!Engine_Step(NULL)) return false; return true; }
static bool Use(void) { GameInput in={0}; in.e.pressed=true; return Engine_Step(&in); }
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
int main(void) {
    int checks=0;
    CHECK(Engine_Start(1280,720)); CHECK(Steps(1));
    // Oda verisi: baslik, adli nesneler, alan ve kapi.
    CHECK(Here()==ROOM_OFFICE && !strcmp(mag_room_title,"MAG / OFIS"));
    int desk=Find("desk"),cabinet=Find("cabinet"),cart=Find("cart"),zone=Find("service_zone");
    CHECK(desk>=0 && cabinet>=0 && cart>=0 && zone>=0 && Get(cart,SPEED)==180);
    CHECK(Self()==-1 && ItemCount(ITEM_BATTERY)==2 && ItemCount(ITEM_NOTE)==1);
    // Dolap: OpenCabinet -> anahtar, GOT_KEY bayragi; ikinci kez bos.
    CHECK(Place(PLAYER,855,255)); CHECK(Use());
    CHECK(ItemCount(ITEM_OFFICE_KEY)==1 && Get(GAME,GOT_KEY)==1 && Talking());
    CHECK(Use() && !Talking()); CHECK(Use()); CHECK(ItemCount(ITEM_OFFICE_KEY)==1 && Talking()); CHECK(Use() && !Talking());
    CHECK(!MagExpectError()[0]);
    // Alan: girince araba yola cikar, cikinca doner.
    CHECK(Place(PLAYER,420,860)); CHECK(Steps(2)); CHECK(Get(cart,MOVING)==1);
    CHECK(Steps(200)); CHECK(Arrived(cart) && Get(cart,X)==1100);
    CHECK(Place(PLAYER,180,320)); CHECK(Steps(200)); CHECK(Get(cart,X)==650);
    // ROOM(OFFICE): 2 saniyede bir servis sinyali.
    CHECK(Get(GAME,SERVICE_PULSES)>=2 && Get(GAME,SERVICE_CODE)>=1 && Get(GAME,SERVICE_CODE)<=3);
    // Kayit: tutamaclar ve olay baglantilari aynen doner.
    CHECK(SaveGame("v2-office") && Pump()); int saved_desk=desk;
    CHECK(Place(PLAYER,855,255) && Use() && Use()); CHECK(LoadGame("v2-office") && Pump());
    CHECK(Find("desk")==saved_desk && Exists(desk) && Here()==ROOM_OFFICE);
    CHECK(Place(PLAYER,500,395)); CHECK(Use()); CHECK(Talking() && !strncmp(mag_dialog,"ANAHTAR DOLAPTA",15)); CHECK(Use());
    // Kapi: ExitDoor anahtari harcar, kapiyi acar ve Go(Self()) ile koridora gecer.
    CHECK(Place(PLAYER,2330,580)); CHECK(Use()); CHECK(Steps(30));
    CHECK(Here()==ROOM_HALL && ItemCount(ITEM_OFFICE_KEY)==0 && Get(GAME,DOOR_OPEN)==1);
    CHECK(Get(PLAYER,X)<120 && !strcmp(mag_room_title,"MAG / KORIDOR"));
    // Mini oyun oda verisinden bagli: kullanilinca baslar, kazanilinca odul ve kilit.
    CHECK(Place(PLAYER,715,445)); CHECK(Use()); CHECK(MiniActive() && mag_mini==MINI_SAFE);
    MagMiniFinish(1); CHECK(Steps(1)); CHECK(ItemCount(ITEM_BATTERY)==3 && Talking() && MiniStatus(MINI_SAFE)==MINI_NONE);
    CHECK(Use() && !Talking()); CHECK(Use()); CHECK(!MiniActive() && ItemCount(ITEM_BATTERY)==3);
    // Kaybedilen mini oyun yeniden denenebilir.
    CHECK(Place(PLAYER,1215,445)); CHECK(Use()); CHECK(MiniActive() && mag_mini==MINI_MECHANISM);
    MagMiniFinish(2); CHECK(Steps(1)); CHECK(Talking() && ItemCount(ITEM_BATTERY)==3); CHECK(Use() && !Talking());
    CHECK(Use()); CHECK(MiniActive() && mag_mini==MINI_MECHANISM); MagMiniFinish(3); CHECK(Steps(1)); CHECK(!MiniActive());
    // Arena: sablonlardan dusmanlar; boss olunce BossDown bir kez odul verir.
    RoomFade(0); CHECK(Room(ROOM_ARENA) && Steps(2) && Here()==ROOM_ARENA);
    int boss=Find("boss"),guard=Find("guard");
    CHECK(boss>=0 && guard>=0 && Get(boss,BOSS)==1 && Get(boss,MAX_HEALTH)==200 && Get(boss,DAMAGE)==18 && Get(guard,MAX_HEALTH)==60);
    CHECK(Damage(boss,200)); CHECK(Steps(30)); CHECK(Get(GAME,BOSS_DONE)==1 && ItemCount(ITEM_BATTERY)==4);
    CHECK(Room(ROOM_HALL) && Steps(2) && Room(ROOM_ARENA) && Steps(2)); CHECK(Here()==ROOM_ARENA);
    ClearError(); CHECK(Find("boss")<0 && Find("guard")>=0); mag_layout_error[0]=0;
    // Spawn API.
    int extra=Spawn(300,300,TEMPLATE_GUARD); CHECK(extra>=0 && Get(extra,HEALTH)==60);
    CHECK(Spawn(300,300,99)<0 && MagEventError()[0]);
    // Esya etkisi: pil 25 iyilestirir, can doluysa harcanmaz.
    CHECK(Set(PLAYER,HEALTH,50) && UseItem(ITEM_BATTERY) && Get(PLAYER,HEALTH)==75 && ItemCount(ITEM_BATTERY)==3);
    CHECK(Set(PLAYER,HEALTH,100) && !UseItem(ITEM_BATTERY) && ItemCount(ITEM_BATTERY)==3);
    // Envanter MENU ile acilir/kapanir.
    GameInput menu={0}; menu.p.pressed=true; CHECK(Engine_Step(&menu) && mag_inventory_open && mag_inventory_visible);
    CHECK(Engine_Step(&menu) && !mag_inventory_open);
    // Expect: ilk ihlal hata kanalina bir kez yazilir. Watch degeri gosterir.
    CHECK(!Expect(false,"TEST KURALI") && strstr(MagExpectError(),"TEST KURALI")); CHECK(Expect(true,"X"));
    Watch("CAN",Get(PLAYER,HEALTH)); CHECK(mag_watch_count==1 && mag_watches[0].value==100);
    // GAME: bayrak ve sayac.
    CHECK(Set(GAME,SERVICE_CODE,7) && Get(GAME,SERVICE_CODE)==7 && Add(GAME,SERVICE_CODE,3) && Get(GAME,SERVICE_CODE)==10);
    CHECK(!Set(GAME,2000,1) && Get(GAME,-5)==0 && !Once(GOT_KEY));
    // Play / Playing.
    CHECK(Play(PLAYER,CLIP_HURT) && Playing(PLAYER));
    // Betikte On ve icerik sabitleri: alan girisi betik olayini calistirir.
    MlHost host=MagScriptHostInfo();
    bool compiled=MlCompile(&mag_script_program,"object a; int n; event Touch(){ n=n+1; } void Arm(){ a=Area(700,700,100,100); On(a,ON_ENTER,Touch); if(Here()==ROOM_ARENA && ITEM_BATTERY==1){ n=10; } }",&host,&mag_script_error);
    if(!compiled) fprintf(stderr,"SCRIPT %s\n",mag_script_error.text); CHECK(compiled);
    MlReset(&mag_script_program,&mag_script_state); CHECK(ScriptEvent("Arm") && mag_script_state.globals[1].n==10);
    CHECK(Place(PLAYER,720,700) && Steps(3)); CHECK(mag_script_state.globals[1].n==11);
    mag_script_state.active=0;
    CHECK(Engine_Draw(&buffer));
    // Yeniden baslat: oyun durumu sifirlanir, ofise donulur.
    RestartGame(); CHECK(Steps(2)); CHECK(Here()==ROOM_OFFICE && Get(GAME,GOT_KEY)==0 && ItemCount(ITEM_BATTERY)==2);
    printf("PASS: %d checks; data rooms, events, GAME values, templates, minis, items, Expect/Watch and stable save.\n",checks);
    return 0;
}
