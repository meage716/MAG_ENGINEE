// Asama 22.5b: gerilim, muzik katmanlari ve yonetmen. Katman ana muzikle ayni konumdan baslar, esik gecince 1 sn'de
// acilir, altina inince kapanir; ana parca degisince katmanlar biter. Gerilim hedefe akar (yukari 40/sn, asagi 20/sn).
// Yonetmen: bekci goren dusman ve karanlikla birikim -> doruk -> dinlenme -> birikim; ayni girdi ayni gerilim dizisi;
// kayit ve yukleme gerilimi ve katmanlari geri getirir. Ses donanimi gerekmez (niyet katmani).
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#e,MagAudioError(),MagSaveError()); return 1; } } while(0)
static int enemy;
void Start(void) { SaveIdentity("tension-test"); TimeTools(true); MagSaveObject(&enemy); (void)Project("project.mag"); (void)SoundData(0,"@sound.room"); (void)SoundData(1,"@sound.step"); (void)SoundData(2,"@sound.swish"); RoomSize(1200,800); Player(100,400); }
void Game(void) {}
static u32 pixels[320*240]; static GameOffscreenBuffer buffer={pixels,320,240,1280};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
static bool Step(int n) { for(int i=0;i<n;++i) if(!Engine_Step(NULL)) return false; return true; }
static const MagVoice* Layer(int layer) { for(int i=0;i<MAG_VOICE_LIMIT;++i) if(mag_audio.voices[i].file[0] && mag_audio.voices[i].layer==layer) return &mag_audio.voices[i]; return NULL; }
static const MagVoice* Track(void) { for(int i=0;i<MAG_VOICE_LIMIT;++i) if(mag_audio.voices[i].file[0] && mag_audio.voices[i].bus==AUDIO_MUSIC && !mag_audio.voices[i].layer) return &mag_audio.voices[i]; return NULL; }
// Yonetmen senaryosu: bekci gorur (arar), karanlik %50; 20 sn boyunca evre ve gerilim.
static bool Director20(int* levels,bool* peak,bool* relax,bool* rebuild) {
    if(!Engine_Start(800,600)) return false; enemy=Enemy(260,400); if(enemy<0 || !Guard(enemy,600) || !Darkness(50) || !Director(true)) return false;
    *peak=*relax=*rebuild=false; int last=1;
    for(int i=0;i<1200;++i) { if(!Engine_Step(NULL)) return false; int phase=DirectorPhase(); if(phase==2) *peak=true; if(phase==3 && *peak) *relax=true; if(phase==1 && last==3) *rebuild=true; last=phase; levels[i]=TensionLevel(); }
    return true;
}
int main(void) {
    int checks=0;
    CHECK(Engine_Start(800,600));
    // 1) Sinirlar.
    CHECK(!Tension(-1) && !Tension(101) && !MusicLayer(5,50) && !MusicLayer(1,0) && !MusicLayer(1,101) && TensionLevel()==0 && DirectorPhase()==0);
    // 2) Katmanlar ana muzikle ayni konumdan, kapali baslar.
    CHECK(Music(0) && Step(30)); const MagVoice* track=Track(); CHECK(track && track->position>0 && track->gain==1000);
    CHECK(MusicLayer(1,50) && MusicLayer(2,80) && MusicLayer(1,40) && mag_tension.layers==2 && mag_tension.from[0]==40);
    {const MagVoice* l1=Layer(1); int asset=MagFindSound(l1 ? l1->file : ""); CHECK(l1 && asset>=0 && l1->position==track->position%mag_sounds[asset].frames && l1->gain==0 && l1->bus==AUDIO_MUSIC && l1->loop);}
    CHECK(Music(0) && mag_tension.layers==2 && Layer(1) && Layer(2)); // ayni parca: katmanlar surer
    // 3) Gerilim 60: 40'a 1 sn'de varir, katman 1 acilir, katman 2 kapali kalir.
    CHECK(Tension(60) && Step(60) && TensionLevel()==40); CHECK(Step(90) && TensionLevel()==60 && Layer(1)->gain==1000 && Layer(2)->gain==0);
    // Kayit ve yukleme: gerilim ve katmanlar doner.
    CHECK(SaveGame("tension") && Pump()); int saved=TensionLevel(); CHECK(Tension(0) && Step(120) && TensionLevel()<saved);
    CHECK(LoadGame("tension") && Pump() && TensionLevel()==saved && mag_tension.manual==60 && Layer(1) && Layer(1)->gain==1000 && mag_tension.layers==2);
    // 4) Gerilim 0: 20/sn iner, katman kapanir.
    CHECK(Tension(0) && Step(60*3+10) && TensionLevel()==0 && Layer(1)->gain==0);
    // 5) Baska parca ya da durdurma katmanlari bitirir.
    CHECK(Music(1) && mag_tension.layers==0 && !Layer(1) && !Layer(2) && Track());
    CHECK(MusicLayer(2,30) && Layer(1) && StopAudio(AUDIO_MUSIC) && mag_tension.layers==0 && !Layer(1));
    // 6) Yonetmen: birikim -> doruk -> dinlenme -> birikim; ayni girdi ayni dizi.
    static int a[1200],b[1200]; bool peak,relax,rebuild;
    CHECK(Director20(a,&peak,&relax,&rebuild)); fprintf(stderr,"director: peak %d relax %d rebuild %d, tension at 2 s %d, 7 s %d, 12 s %d\n",peak,relax,rebuild,a[119],a[419],a[719]);
    CHECK(peak && relax && rebuild && a[119]>=60);
    {int low=100; for(int i=0;i<1200;++i) if(i>300 && a[i]<low) low=a[i]; CHECK(low<=40);} // dinlenmede gerilim duser
    CHECK(Director20(b,&peak,&relax,&rebuild) && !memcmp(a,b,sizeof(a)));
    CHECK(Director(false) && DirectorPhase()==0 && Tension(0) && Darkness(0) && Remove(enemy) && Step(400) && TensionLevel()==0);
    printf("PASS: %d checks; music layers start with the track and fade by tension, a new track or stop ends them, tension flows 40/s up and 20/s down, save/load restores tension and layers, director builds, peaks, relaxes and rebuilds deterministically.\n",checks);
    return 0;
}
