// Asama 18.4: zaman seridi. Expect ihlali seritte olay olarak isaretlenir ve olaylar arasi atlamayla (F2/F3) ilk ihlal
// anina gidilir; Watch degerleri adim adim kaydedilir ve A/B dallari karsilastirilir.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int calls;
static void Plain(void) { RoomSize(2000,600); Player(900,300); }
void Start(void) { calls=0; TimeTools(true); MagRoomFn(Plain); }
void Game(void) { ++calls; Walk(); Watch("x",MagPlayerX()); Watch("calls",(f32)calls); Expect(calls<90,"CALLS UNDER 90"); }
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static void FinishSeek(void) { GameInput input={0}; for(int i=0;i<400 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0); }
int main(void) {
    int checks=0; GameInput input={0};
    Engine_TimeFrame(&buffer,&input,0);
    input.d.is_down=true; for(int i=0;i<120;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_count==120);
    // Expect: ilk ihlal adimi seritte isaretli, oncesinde yok.
    int expect_at=-1; for(int i=0;i<mag_time_count;++i) if(mag_time_events[i]&MAG_EVENT_EXPECT) { CHECK(expect_at<0); expect_at=i; }
    CHECK(expect_at>=80 && expect_at<=95 && strstr(mag_expect_error,"CALLS UNDER 90"));
    // Watch: adlar ve degerler adim adim.
    CHECK(!strcmp(mag_time_watch_names[0],"x") && !strcmp(mag_time_watch_names[1],"calls") && !mag_time_watch_names[2][0]);
    CHECK(mag_time_watch[100][0]>mag_time_watch[10][0] && mag_time_watch[100][1]>mag_time_watch[10][1]);
    // Olaylar arasi atlama: sondan geriye ilk olay Expect ihlali; durum satirinda ihlal metni.
    input=(GameInput){0}; input.time_pause.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; input.time_previous_event.pressed=true; Engine_TimeFrame(&buffer,&input,0); FinishSeek();
    CHECK(mag_time_cursor==expect_at+1 && (mag_time_events[mag_time_cursor-1]&MAG_EVENT_EXPECT));
    input=(GameInput){0}; Engine_TimeFrame(&buffer,&input,0); CHECK(strstr(mag_time_notice,"CALLS UNDER 90")!=NULL);
    // A/B: 60. adimdan sola giden yeni dal; eski dalin Watch degerleri karsilastirma icin saklanir.
    MagTimeSeek(&buffer,60); FinishSeek(); CHECK(mag_time_cursor==60);
    input=(GameInput){0}; input.time_branch.pressed=true; Engine_TimeFrame(&buffer,&input,0);
    CHECK(mag_time_other_valid && mag_time_other_count==120 && mag_time_count==60);
    input=(GameInput){0}; input.a.is_down=true; for(int i=0;i<60;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_time_count==120 && mag_time_watch[110][0]<mag_time_watch[59][0] && mag_time_other_watch[110][0]>mag_time_other_watch[59][0]);
    CHECK(mag_time_watch[30][0]==mag_time_other_watch[30][0]); // ortak gecmis ayni
    // Degistir (A<->B): diziler yer degistirir.
    f32 mine=mag_time_watch[110][0],other=mag_time_other_watch[110][0];
    input=(GameInput){0}; input.time_swap.pressed=true; Engine_TimeFrame(&buffer,&input,0); FinishSeek();
    CHECK(mag_time_watch[110][0]==other && mag_time_other_watch[110][0]==mine);
    // Gorsel kontrol icin seridin goruntusu: build/timeline.bmp.
    {input=(GameInput){0};Engine_TimeFrame(&buffer,&input,0);FILE* f=NULL;if(!fopen_s(&f,"build/timeline.bmp","wb")&&f){BITMAPFILEHEADER h={0};BITMAPINFOHEADER b={0};b.biSize=sizeof(b);b.biWidth=1280;b.biHeight=-720;b.biPlanes=1;b.biBitCount=32;
        h.bfType=0x4D42;h.bfOffBits=sizeof(h)+sizeof(b);h.bfSize=h.bfOffBits+(DWORD)sizeof(pixels);fwrite(&h,sizeof(h),1,f);fwrite(&b,sizeof(b),1,f);fwrite(pixels,sizeof(pixels),1,f);fclose(f);}}
    printf("PASS: %d checks; timeline: expect marker at step %d, event seek, watch samples, A/B watch comparison.\n",checks,expect_at+1);
    return 0;
}
