// Asama 18.3: rastgele oynayan botlar (tools/bot_core.c). Bilerek bozulmus kucuk oyunlarda bot hatayi bulur, ayni tohum
// ayni bulguyu ayni adimda verir (yeniden oynatma) ve bulgu aninda hata paketi yazilir.
#include "test_runtime.h"
#include "../tools/bot_core.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int scenario;
// 0: sandik her kullanimda para verir (kural: en fazla bir kez). 1: oyuncu dort engelin arasinda sikisik baslar. 2: temiz oda.
EVENT(TakeCoin) { MagAddValue(0,1); }
static void RoomCoin(void) { RoomSize(800,600); RoomWalls(); Player(100,300); int box=Prop(400,300,40,24); On(box,ON_USE,TakeCoin); }
static void RoomTrap(void) { RoomSize(800,600); Player(400,300); Prop(392,324,46,6); Prop(392,342,46,6); Prop(392,330,6,12); Prop(432,330,6,12); }
static void RoomClean(void) { RoomSize(800,600); RoomWalls(); Player(100,300); Prop(400,300,40,24); }
void Start(void) { MagSaveFunction(RoomCoin); MagSaveFunction(RoomTrap); MagSaveFunction(RoomClean); MagRoomFn(scenario==0 ? RoomCoin : scenario==1 ? RoomTrap : RoomClean); }
void Game(void) { PlayerControl(); Expect(MagValue(0)<=1,"COIN AT MOST ONCE"); }
static u32 pixels[16]; static GameOffscreenBuffer buffer={pixels,4,4,16};
static int Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
int main(void) {
    int checks=0; BotResult r={0},again={0};
    // 1. Kural ihlali: bir tohum sandigi iki kez kullanir; Expect bulgusu.
    scenario=0; uint64_t found=0;
    for(uint64_t seed=1;seed<=20 && !found;++seed) { CHECK(BotTrial(seed,3600,0,&r,NULL,NULL)); if(r.findings) { CHECK(!strcmp(r.finding.kind,"expect") && strstr(r.finding.message,"COIN AT MOST ONCE")); found=seed; } }
    CHECK(found);
    // Yeniden oynatma: ayni tohum ayni adimda ayni bulgu (aradaki baska denemelerden bagimsiz).
    CHECK(BotTrial(found+100,600,0,&again,NULL,NULL));
    int step=r.finding.step; CHECK(BotTrial(found,3600,0,&again,NULL,NULL)); CHECK(again.findings && again.finding.step==step && !strcmp(again.finding.message,r.finding.message));
    // Bulgudan once durdurulan oynatma bulgu vermez.
    CHECK(BotTrial(found,3600,step,&again,NULL,NULL) && !again.findings && again.steps==step);
    // 2. Sikisma: 10 sn boyunca hicbir yone ilerlenemiyor.
    scenario=1; CHECK(BotTrial(7,3600,0,&r,NULL,NULL));
    if(!r.findings||strcmp(r.finding.kind,"stuck"))fprintf(stderr,"trap: findings %d kind %s step %d props %d player %.1f %.1f %.1fx%.1f\n",r.findings,r.finding.kind,r.finding.step,mag_prop_count,mag_player.x,mag_player.y,mag_player.width,mag_player.height);
    CHECK(r.findings && !strcmp(r.finding.kind,"stuck") && r.finding.step>=600 && r.finding.step<900);
    // 3. Temiz oda: 5 tohum, bulgu yok; engel etrafindan dolasilir (yanlis sikisma yok).
    scenario=2; for(uint64_t seed=1;seed<=5;++seed) { CHECK(BotTrial(seed,3600,0,&r,NULL,NULL)); CHECK(!r.findings && r.uses>0); }
    // 4. Hata paketi: bulgu aninda saves/bot-test.magsave (yakin gecmisle) yazilir.
    scenario=0; CHECK(BotTrial(found,3600,0,&r,"bot-test",Pump) && r.findings);
    wchar_t path[1024]; DWORD n=GetModuleFileNameW(NULL,path,1024); CHECK(n && n<1024); wchar_t* slash=wcsrchr(path,L'\\'); CHECK(slash); slash[1]=0; CHECK(!wcscat_s(path,1024,L"saves\\bot-test.magsave"));
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)fprintf(stderr,"package: %s / %s\n",MagSaveError(),mag_save_status);
    CHECK(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES); CHECK(DeleteFileW(path));
    printf("PASS: %d checks; bots: expect violation found by seed %llu at step %d, deterministic replay, stuck player, clean room, bug package.\n",checks,(unsigned long long)found,step);
    return 0;
}
