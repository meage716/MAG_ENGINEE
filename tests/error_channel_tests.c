// Tek hata kanali: Error() en son hatayi paket adiyla verir, ClearError() okundu sayar,
// eski ...Error() sorgulari degismez, Debug gostergesi ekrana yazar.
#include "test_runtime.h"
#include <stdio.h>
#include <string.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
void Start(void) { Player(100,100); }
void Game(void) {}
static u32 pixels[320*240];
static u32 before[320*240];
static GameOffscreenBuffer buffer={pixels,320,240,1280};
int main(void) {
    int checks=0; CHECK(Engine_Start(320,240));
    MagClearTimingError(); ClearError(); CHECK(!Error()[0]);

    // Ilk hata: paket adi on ekiyle gelir.
    CHECK(Random(5,1)==5);
    CHECK(!strncmp(Error(),"ZAMAN: ",7) && strstr(Error(),"RANDOM RANGE INVALID"));

    // Ikinci paket: en yeni hata one gecer.
    CHECK(!Settings("settings/game.mag") && MagSettingsError()[0]);
    CHECK(!strncmp(Error(),"AYAR: ",6));

    // ClearError yalniz okundu sayar; eski sorgular ayni kalir.
    ClearError(); CHECK(!Error()[0]);
    CHECK(MagTimingError()[0] && MagSettingsError()[0]);
    CHECK(Engine_Step(NULL)); CHECK(!Error()[0]);

    // Paket hatasini temizleyip ayni hatayi yeniden uretirse tekrar gorunur.
    MagClearTimingError(); CHECK(Engine_Step(NULL)); CHECK(!Error()[0]);
    CHECK(Random(9,2)==9); CHECK(!strncmp(Error(),"ZAMAN: ",7));

    // Gozlem adim sonunda da yapilir: Error() cagrilmadan olusan hatalar sirasini korur.
    ClearError(); MagClearTimingError(); CHECK(Engine_Step(NULL));
    CHECK(Random(4,1)==4); CHECK(Engine_Step(NULL));
    CHECK(!Settings("settings/calm.mag")); CHECK(Engine_Step(NULL)); // farkli metin: yeni hata
    CHECK(!strncmp(Error(),"AYAR: ",6) && strstr(Error(),"calm.mag"));

    // Gosterge kapaliyken cizime dokunmaz, acikken yazar.
    CHECK(Engine_Draw(&buffer)); memcpy(before,pixels,sizeof(pixels));
    Engine_ErrorOverlay(false); MagErrorsDraw(&buffer); CHECK(!memcmp(before,pixels,sizeof(pixels)));
    Engine_ErrorOverlay(true); MagErrorsDraw(&buffer); CHECK(memcmp(before,pixels,sizeof(pixels))!=0);
    Engine_ErrorOverlay(false);

    // Hata yokken gosterge acik olsa da hicbir sey cizilmez.
    ClearError(); CHECK(Engine_Draw(&buffer)); memcpy(before,pixels,sizeof(pixels));
    Engine_ErrorOverlay(true); MagErrorsDraw(&buffer); CHECK(!memcmp(before,pixels,sizeof(pixels)));
    Engine_ErrorOverlay(false);

    printf("PASS: %d checks; single error channel, newest-first order, clear, overlay.\n",checks);
    return 0;
}
