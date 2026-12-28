#include "test_runtime.h"
#include "../examples/ready.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static void Seek(int tick) {
    MagTimeSeek(&buffer,tick); GameInput quiet={0};
    for(int i=0;i<150 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&quiet,0);
}
static u32 PictureHash(void) {
    u32 hash=2166136261u;
    for(int i=0;i<1280*660;++i) hash=(hash^pixels[i])*16777619u;
    return hash;
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; GameInput input={0};
    Engine_TimeFrame(&buffer,&input,0);
    CHECK((Here()==ROOM_OFFICE) && MagHealth()==100 && !(Get(GAME,GOT_KEY)!=0) && mag_props[MagObjectIndex(Find("desk"))].image>=0);
    input.d.is_down=true;
    for(int i=0;i<45;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.p.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(mag_inventory_open);
    f32 x=MagPlayerX(); u32 picture=PictureHash();
    Seek(0);
    CHECK(MagPlayerX()==180 && !mag_inventory_open && ItemCount(ITEM_BATTERY)==2);
    Seek(46);
    CHECK(MagPlayerX()==x && mag_inventory_open && ItemCount(ITEM_BATTERY)==2);
    CHECK(PictureHash()==picture);
    Seek(20);
    input=(GameInput){0}; input.time_branch.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; input.s.is_down=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK(!mag_inventory_open && mag_time_count==21 && MagPlayerY()>320);
    input=(GameInput){0}; input.time_reset.pressed=true;
    Engine_TimeFrame(&buffer,&input,0);
    input=(GameInput){0}; input.w.is_down=true;
    for(int i=0;i<30;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.d.is_down=true;
    for(int i=0;i<200;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.e.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK((Get(GAME,GOT_KEY)!=0) && MagHasItem(ITEM_OFFICE_KEY) && Talking());
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP); // konusmayi kapat
    input=(GameInput){0}; input.s.is_down=true;
    for(int i=0;i<110;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.d.is_down=true;
    for(int i=0;i<523;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.e.pressed=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0};
    for(int i=0;i<30;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    CHECK((Here()==ROOM_HALL) && (Get(GAME,DOOR_OPEN)!=0) && !MagHasItem(ITEM_OFFICE_KEY) && !MagTransitioning());
    int end=mag_time_count; picture=PictureHash();
    Seek(0);
    CHECK((Here()==ROOM_OFFICE) && !(Get(GAME,GOT_KEY)!=0) && !(Get(GAME,DOOR_OPEN)!=0) && !MagHasItem(ITEM_OFFICE_KEY));
    Seek(end);
    CHECK((Here()==ROOM_HALL) && (Get(GAME,GOT_KEY)!=0) && (Get(GAME,DOOR_OPEN)!=0) && !MagHasItem(ITEM_OFFICE_KEY));
    CHECK(PictureHash()==picture);
    // Renderli kanit: arac cubugu dahil gercek piksel cikisini PPM olarak yaz.
    FILE* image=NULL;
    if(!fopen_s(&image,"build/time_preview.ppm","wb") && image) {
        fprintf(image,"P6\n1280 720\n255\n");
        for(int i=0;i<1280*720;++i) {
            unsigned char rgb[3]={(unsigned char)(pixels[i]>>16),(unsigned char)(pixels[i]>>8),(unsigned char)pixels[i]};
            fwrite(rgb,1,3,image);
        }
        fclose(image);
    }
    printf("PASS: %d checks; real game rewind, inventory, branch and render equality.\n",checks);
    return 0;
}
