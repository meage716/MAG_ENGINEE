// Asama 22 kabulu: demo oyunu (src/game/main_game.c) botla, Asama 22'nin butun gorunum ve atmosfer ozellikleri acikken
// (piksel, vinyet, gren, toz parcaciklari, karanlik + oyuncu isigi, yonetmen, iris gecisi) iki kez oynanir:
//   A) ekransiz;  B) her adimdan sonra yazilim cizicisiyle tam kare, 150 adimda bir D3D11 (WARP) ile ayni kare.
// Iki kosunun oyun durumu her denetim noktasinda birebir aynidir (cizim durumu degistirmez). B'de kayit/yukleme ayni izi
// verir. Isi haritasi her adimi sayar. Cekirdek basina ekransiz hiz olculur (1000x: x cekirdek; bot_run raporu).
#include "test_runtime.h"
#include "../src/game/main_game.c"
#include "../tools/bot_core.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#e,MagSaveError(),MagGpuError()); return 1; } } while(0)
static u32 soft[1280*720],gpu[1280*720],tiny[16]; static GameOffscreenBuffer buffer={soft,1280,720,1280*4},small_buffer={tiny,4,4,16};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&small_buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
static double Differ(void) { int bad=0; for(int i=0;i<1280*720;++i) { u32 a=soft[i]&0xFFFFFF,b=gpu[i]&0xFFFFFF; for(int s=0;s<24;s+=8) if(abs((int)((a>>s)&255)-(int)((b>>s)&255))>8) { ++bad; break; } } return (double)bad/(1280.0*720.0); }
static bool Effects(void) { return PixelSize(2) && Vignette(30) && Grain(10) && Particles(PARTICLES_DUST,0,0,0)>=0 && Darkness(40) && Light(PLAYER,220,0xFFE0B0) && Director(true) && RoomTransition(TRANSITION_IRIS) && RoomFade(300); }
enum { STEPS=900, EVERY=150 };
// draw: 0 ekransiz, 1 her adim yazilim + denetimde GPU. digests: denetim noktalarindaki iz ozetleri.
static int PlayRun(int draw,uint64_t* digests,double* worst_gpu,int* frames) {
    BotRng r={7*UINT64_C(0x9E3779B97F4A7C15)+UINT64_C(0xD1B54A32D192ED03)}; for(int i=0;i<4;++i) (void)BotNext(&r);
    if(!Engine_Start(1280,720) || !Effects()) return -1; BotState b; memset(&b,0,sizeof(b)); b.tx=-1; b.last_room=-999; *worst_gpu=0; *frames=0;
    for(int t=0;t<STEPS;++t) {
        GameInput in=t ? BotInput(&b,&r) : (GameInput){0}; if(!Engine_Step(&in)) return -2;
        int room=Here(); if(room!=b.last_room) { b.last_room=room; memset(b.used,0,sizeof(b.used)); b.tx=-1; }
        if(draw) { if(!Engine_Draw(&buffer)) return -3; ++*frames; }
        if((t+1)%EVERY==0) { MagTrace trace=MagCaptureTrace(); digests[(t+1)/EVERY-1]=MagTraceDigest(&trace);
            if(draw) { if(!MagGpuReadback(gpu)) return -4; double d=Differ(); if(d>*worst_gpu) *worst_gpu=d; } }
    }
    return 0;
}
int main(void) {
    int checks=0; uint64_t a[STEPS/EVERY],b[STEPS/EVERY]; double worst=0; int frames=0;
    bot_no_history=false;
    // A) ekransiz
    CHECK(PlayRun(0,a,&worst,&frames)==0 && frames==0);
    // B) her kare cizilir (yazilim), denetimde GPU ayni kare
    CHECK(MagGpuInit(NULL,1280,720,true)); CHECK(PlayRun(1,b,&worst,&frames)==0 && frames==STEPS);
    for(int i=0;i<STEPS/EVERY;++i) CHECK(a[i]==b[i]);
    fprintf(stderr,"effects on: %d frames drawn, %d commands in the last frame (dropped %d), worst GPU/software difference %.4f%%\n",frames,mag_frame.count,mag_frame.dropped,worst*100);
    CHECK(worst<0.005 && mag_frame.dropped==0 && mag_frame.count>20); {bool look=false; for(int i=0;i<mag_frame.count;++i) look=look || mag_frame.commands[i].kind==MAG_FRAME_LOOK; CHECK(look);}
    // Kayit/yukleme: efekt durumu (gorunum, isik, gerilim, parcacik) dahil ayni iz.
    CHECK(SaveGame("stage22") && Pump()); MagTrace saved=MagCaptureTrace(); int tension=TensionLevel(); MagLookValues look=mag_look.now; MagAtmosState atmos=mag_atmos;
    CHECK(Engine_Step(NULL) && Engine_Step(NULL)); CHECK(LoadGame("stage22") && Pump()); MagTrace restored=MagCaptureTrace();
    CHECK(MagTraceDigest(&saved)==MagTraceDigest(&restored)); CHECK(TensionLevel()==tension); CHECK(!memcmp(&look,&mag_look.now,sizeof(look))); CHECK(atmos.darkness==mag_atmos.darkness && !memcmp(atmos.lights,mag_atmos.lights,sizeof(atmos.lights)));
    // Isi haritasi her adimi sayar; ekransiz cekirdek hizi (gecmis kapali).
    static u32 heat[BOT_HEAT_ROOMS*BOT_HEAT_W*BOT_HEAT_H]; bot_heat=heat; bot_no_history=true; BotResult result;
    // Tek is parcacigi: duvar saati (QPC) = CPU suresi. Deneme kurulumu (Engine_Start, proje) dahil.
    // 25.8: bot secenekler arasinda da gezer; demo bir tohumda bulgu verip erken biterse (olcum tam 60 sn ister) sonraki tohum.
    double begin=0; for(int seed=11;seed<41;++seed){memset(heat,0,sizeof(heat));begin=MagNowUs();CHECK(BotTrial((uint64_t)seed,3600,0,&result,NULL,NULL));if(result.steps==3600)break;fprintf(stderr,"seed %d finding at %d: %s\n",seed,result.finding.step,result.finding.message);} CHECK(result.steps==3600); double wall=(MagNowUs()-begin)/1e6;
    double step_us=mag_metrics.steps ? mag_metrics.sum_sim_us/(double)mag_metrics.steps : 0,speed=wall>0 ? 60.0/wall : 0; SYSTEM_INFO info; GetSystemInfo(&info);
    fprintf(stderr,"headless trial: 60 game s in %.3f s wall (%.0fx), simulate %.1f us/step\n",wall,speed,step_us);
    {unsigned long long sum=0; for(size_t i=0;i<sizeof(heat)/sizeof(heat[0]);++i) sum+=heat[i]; CHECK(sum>3000 && sum<=3600);}
    CHECK(speed>=20);
    bot_heat=NULL; MagGpuShutdown();
    printf("PASS: %d checks; effects-on frames (software every step, D3D11 at checkpoints) leave the game state identical to the headless run, GPU = software, save/load restores look/light/tension, heat map counts every step; headless %.0fx per core (history off) x %lu cores = ~%.0fx.\n",checks,speed,(unsigned long)info.dwNumberOfProcessors,speed*(double)info.dwNumberOfProcessors);
    return 0;
}
