// Asama 18.5: gorsel regresyon. Arayuz ornegi (examples/interface.c) dort onizleme olcusunde gercek ciziciyle cizilir ve
// tests/golden/ui-*.png ile karsilastirilir; bilerek degistirilen bir piksel ve renk farki yakalanir.
#include "test_runtime.h"
#include "../examples/interface.c"
#include "../tools/visual_check.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static u32 pixels[1000*700];
int main(void){
    int checks=0;GameOffscreenBuffer buffer={pixels,1000,700,4000};char message[300];
    // Kullanici tercihleri (%LOCALAPPDATA%\MAGEngine) goruntuyu degistirmesin: bos gecici klasor, varsayilan ayarlar.
    {wchar_t base[1024],folder[1100];GetTempPathW(1024,base);swprintf_s(folder,1100,L"%lsmag-visual-%lu",base,GetCurrentProcessId());CreateDirectoryW(folder,NULL);CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));}
    CHECK(Engine_Start(1000,700)&&!MagScriptError()[0]);UIScale(100);
    const int widths[]={0,800,1280,1920},heights[]={0,600,720,1080};
    for(int k=0;k<4;++k){
        CHECK(UIPreview(widths[k],heights[k])&&Engine_Step(NULL)&&Engine_Draw(&buffer)&&!MagUIError()[0]);
        char name[32];sprintf_s(name,sizeof(name),"ui-%d",k);bool same=VisualCheck(name,pixels,1000,700,message,sizeof(message));puts(message);CHECK(same);
    }
    // Karsilastirma kendisi: ayni goruntu esit; renk degisimi ve kucuk bir alan farki yakalanir.
    static u32 copy[1000*700];memcpy(copy,pixels,sizeof(pixels));
    {VisualDiff r=VisualCompare(pixels,copy,1000*700,2,NULL);CHECK(r.differing==0&&r.max_delta==0);}
    for(int y=100;y<130;++y)for(int x=200;x<240;++x)copy[y*1000+x]^=0x00FFFFFF;
    {VisualDiff r=VisualCompare(pixels,copy,1000*700,2,NULL);CHECK(r.differing==1200&&r.max_delta>200);}
    memcpy(copy,pixels,sizeof(pixels));copy[5]=(copy[5]&0xFFFFFF00u)|((copy[5]&255)>2?(copy[5]&255)-2:(copy[5]&255)+2);
    {VisualDiff r=VisualCompare(pixels,copy,1000*700,2,NULL);CHECK(r.differing==0&&r.max_delta==2);} // tolerans icinde
    printf("PASS: %d checks; visual regression: 4 UI previews equal to golden images, diff detection and tolerance.\n",checks);
    return 0;
}
