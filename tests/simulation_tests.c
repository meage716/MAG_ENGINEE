#include "test_runtime.h"
#include "../tools/probe_state.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static bool recording,inventory,overflow;
static int calls,buttons;
void Start(void) {
    calls=buttons=0; inventory=false; TimeTools(recording);
    RoomSize(2000,1200); Player(100,100); MagWalkSpeed(180);
    for(int i=0;i<9;++i) { Item(i); MagTakeItem(i); }
    MiniGame(0,MINI_LOCK);
}
void Game(void) {
    ++calls; Walk();
    if(MagKeyPressed(KEY_E)) MagAddValue(0,1);
    if(MagKeyPressed(KEY_P)) inventory=!inventory;
    if(inventory) MagInventory();
    Rect(4,4,4,4,0xABCDEF);
    char text[32]; sprintf_s(text,sizeof(text),"CALL %d",calls); Text(20,20,0xD9E2EF,text);
    if(Button(1040,640,230,42,"TEST")) ++buttons;
    if(MagKeyPressed(KEY_F)) MiniStart(0);
    if(overflow) for(int i=0;i<513;++i) Rect(0,0,1,1,0xABCDEF);
}
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static u32 Picture(void) {
    u32 hash=2166136261u; for(int i=0;i<1280*720;++i) hash=(hash^pixels[i])*16777619u; return hash;
}
int main(void) {
    int checks=0;
    CHECK(!Engine_Start(0,720) && !Engine_Start(INT_MAX,720));
    CHECK(!Engine_Step(NULL) && !Engine_Draw(&buffer));
    CHECK(Engine_Start(1280,720) && Engine_Tick()==0 && calls==1);
    CHECK(Engine_Draw(&buffer)); u32 picture=Picture(); uint64_t before=MagProbeHash(); int previous=calls;
    memset(pixels,0,sizeof(pixels));
    CHECK(Engine_Draw(&buffer) && Picture()==picture && calls==previous && MagProbeHash()==before);
    CHECK(pixels[4*1280+4]==0xABCDEF);
    GameOffscreenBuffer invalid=buffer; invalid.width=640; invalid.pitch=2560;
    CHECK(!Engine_Draw(&invalid) && Engine_Tick()==0);
    GameInput key={0}; key.d.is_down=true; key.e.pressed=true;
    CHECK(Engine_Step(&key) && Engine_Tick()==1 && MagPlayerX()==103 && MagValue(0)==1);
    CHECK(Picture()==picture); // Step tek bir piksel yazmadi.
    before=MagProbeHash(); previous=calls;
    CHECK(Engine_Draw(&buffer) && Engine_Draw(&buffer) && MagProbeHash()==before && calls==previous);
    key=(GameInput){0}; key.mouse_left.pressed=true; key.mouse_press_inside=true; key.mouse_press_x=1100; key.mouse_press_y=650;
    CHECK(Engine_Step(&key) && buttons==1);
    CHECK(Engine_Draw(&buffer) && Engine_Draw(&buffer) && buttons==1);
    key=(GameInput){0}; key.p.pressed=true; Engine_Step(&key);
    CHECK(mag_inventory_visible && mag_inventory_selected==0);
    key=(GameInput){0}; key.mouse_left.pressed=true; key.mouse_press_inside=true; key.mouse_press_x=350; key.mouse_press_y=250;
    Engine_Step(&key); CHECK(mag_inventory_selected==1);
    before=MagProbeHash(); Engine_Draw(&buffer); Engine_Draw(&buffer); CHECK(MagProbeHash()==before);
    key=(GameInput){0}; key.f.pressed=true; Engine_Step(&key); previous=calls;
    CHECK(MiniActive()); before=MagProbeHash();
    Engine_Draw(&buffer); picture=Picture(); memset(pixels,0,sizeof(pixels)); Engine_Draw(&buffer);
    CHECK(Picture()==picture && MagProbeHash()==before && calls==previous);
    Engine_Step(NULL); CHECK(calls==previous && MiniActive());
    key=(GameInput){0}; key.p.pressed=true; Engine_Step(&key); CHECK(!MiniActive() && MagMiniCancelled(0));
    // Kayit kapali/acik: ayni birikici, gecikmis kenar bir kez teslim edilir.
    for(int mode=0;mode<2;++mode) {
        recording=mode!=0; MagResetFrameClock();
        key=(GameInput){0}; Engine_TimeFrame(&buffer,&key,0);
        key.d.is_down=true; key.e.pressed=true;
        Engine_TimeFrame(&buffer,&key,MAG_FIXED_STEP*0.5f);
        CHECK(Engine_Tick()==0 && MagValue(0)==0);
        key.e.pressed=false; Engine_TimeFrame(&buffer,&key,MAG_FIXED_STEP*1.5f);
        CHECK(Engine_Tick()==2 && MagValue(0)==1 && MagPlayerX()==106);
        uint64_t tick=Engine_Tick(); Engine_TimeFrame(&buffer,&key,NAN); CHECK(Engine_Tick()==tick);
    }
    key=(GameInput){0}; key.time_pause.pressed=true; Engine_TimeFrame(&buffer,&key,0);
    before=MagProbeHash(); previous=calls; picture=Picture(); memset(pixels,0,sizeof(pixels));
    key=(GameInput){0}; Engine_TimeFrame(&buffer,&key,1);
    CHECK(MagProbeHash()==before && calls==previous && Picture()==picture);
    // Fazla cizim komutu oyunu bozmaz; hata acik ve sonraki adimda temizlenir.
    overflow=true; Engine_Step(NULL); CHECK(MagDrawError()[0] && mag_draw_count==512);
    overflow=false; Engine_Step(NULL); CHECK(!MagDrawError()[0]);
    recording=false;
    for(int rate=0;rate<2;++rate) {
        MagResetFrameClock(); key=(GameInput){0}; Engine_TimeFrame(&buffer,&key,0);
        key.d.is_down=true; key.e.pressed=true;
        int frames=rate==0 ? 30 : 120;
        f32 dt=rate==0 ? MAG_FIXED_STEP*2 : MAG_FIXED_STEP*0.5f;
        for(int i=0;i<frames;++i) { Engine_TimeFrame(&buffer,&key,dt); key.e.pressed=false; }
        CHECK(Engine_Tick()==60 && MagPlayerX()==280 && MagValue(0)==1);
    }
    printf("PASS: %d checks; pure redraw, headless steps, UI input, mini freeze and common fixed clock.\n",checks);
    return 0;
}
