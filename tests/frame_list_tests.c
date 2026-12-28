// Asama 22.2a: cizim tamamen kare komut listesinden. Engine_Draw once listeyi kurar, sonra isler; ayni liste bos bir tampona
// yeniden islenince birebir ayni resim cikar (listede olmayan piksel yazimi yok). Ekransiz adimlar listeyi kurmaz. Liste
// dolunca acik hata. Olcum: adim, kare, VM, yukleme, bellek; rapor build/metrics_report.txt.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int state;
static int font;
static void RoomA(void) { RoomSize(800,600); Player(100,100); (void)Prop(300,300,60,40); }
void Start(void) { MagRememberVersion(&state,sizeof(state),1); MagRoomFn(RoomA); }
void Game(void) { Walk(); Rect(20,20,40,40,0x3366CC); Text(30,80,0xFFFFFF,"Liste"); UIHint("ipucu"); if(state<3) ++state; }
static u32 a[800*600],b[800*600]; static GameOffscreenBuffer first={a,800,600,800*4},second={b,800,600,800*4};
int main(void) {
    int checks=0; (void)font;
    CHECK(Engine_Start(800,600)); GameInput right={0}; right.d.is_down=true;
    // Ekransiz: adimlar listeyi kurmaz.
    unsigned long long frames=mag_metrics.frames; mag_frame.count=0;
    for(int i=0;i<30;++i) CHECK(Engine_Step(&right)); CHECK(mag_frame.count==0 && mag_metrics.frames==frames && mag_metrics.steps>=30);
    // Kare: liste kurulur ve islenir; ayni liste ikinci tampona ayni resmi verir.
    CHECK(Engine_Draw(&first)); CHECK(mag_frame.count>5 && mag_metrics.frames==frames+1 && !mag_frame.dropped);
    bool rect=false,text=false; for(int i=0;i<mag_frame.count;++i) { rect=rect || mag_frame.commands[i].kind==MAG_FRAME_RECT; text=text || mag_frame.commands[i].kind==MAG_FRAME_TEXT; } CHECK(rect && text);
    for(int i=0;i<800*600;++i) b[i]=0xABCDEF;
    MagFrameRaster(&second); CHECK(!memcmp(a,b,sizeof(a)));
    // Kararma da listede (FADE komutu): oda gecisi sirasinda cizim.
    CHECK(RoomFade(500)); mag_fade_amount=0.5f; CHECK(Engine_Draw(&first)); bool fade=false; for(int i=0;i<mag_frame.count;++i) fade=fade || mag_frame.commands[i].kind==MAG_FRAME_FADE; CHECK(fade);
    for(int i=0;i<800*600;++i) b[i]=0; MagFrameRaster(&second); CHECK(!memcmp(a,b,sizeof(a))); mag_fade_amount=0;
    // Dolunca acik hata: komutlar atilir, sayilir, ekranda yazar.
    MagFrameBegin(); for(int i=0;i<MAG_FRAME_LIMIT+10;++i) (void)MagFrameRect(0,0,1,1,0); CHECK(mag_frame.count==MAG_FRAME_LIMIT && mag_frame.dropped==10); mag_frame.recording=false;
    // Olcum raporu.
    for(int i=0;i<60;++i) { CHECK(Engine_Step(&right)); CHECK(Engine_Draw(&first)); }
    CHECK(mag_metrics.step_us>0 && mag_metrics.step_avg_us>0 && mag_metrics.build_us>0 && mag_metrics.raster_us>0 && mag_metrics.commands>5 && mag_metrics.peak_commands>=mag_metrics.commands);
    char report[1024]; MagMetricsReport(report,sizeof(report)); CHECK(strstr(report,"ADIM (CPU)") && strstr(report,"KARE") && strstr(report,"VM") && strstr(report,"YÜKLEME") && strstr(report,"BELLEK"));
    FILE* f=NULL; if(!fopen_s(&f,"build/metrics_report.txt","w") && f) { fputs(report,f); fclose(f); }
    printf("PASS: %d checks; frame list: headless steps build none, list re-rasterized gives the identical image (fade included), overflow counted; metrics report:\n%s",checks,report);
    return 0;
}
