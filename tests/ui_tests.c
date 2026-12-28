#include "test_runtime.h"
#include <stdio.h>
enum TestItem { KEY_CARD=7, LETTER=23 };
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static bool hud=true;
void Start(void) { Item(KEY_CARD); Item(LETTER); UIAccent(0xAABBCC); }
void Game(void) {
    if(hud) { MagUITitle("OFIS"); MagUIStatus("ANAHTARI BUL"); UIHint("E INCELE"); }
}
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0;
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(pixels[24*1280+24]==0xAABBCC);
    CHECK(pixels[665*1280+25]==0x20272F);
    CHECK(Item(KEY_CARD)==7 && Item(LETTER)==23 && mag_item_count==2);
    CHECK(!MagTakeItem(0) && MagTakeItem(KEY_CARD));
    CHECK(ItemName(KEY_CARD,"SAME") && ItemName(LETTER,"SAME"));
    CHECK(ItemCount(KEY_CARD)==1 && ItemCount(LETTER)==0);
    CHECK(!ItemName(KEY_CARD,NULL) && strcmp(mag_items[KEY_CARD].name,"SAME")==0);
    MagUITitle("ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ");
    CHECK(strlen(mag_ui_title)==48);
    MagUIStatus(NULL); CHECK(mag_ui_status[0]==0);
    hud=false; GameUpdateAndRender(&buffer,&input,0);
    CHECK(pixels[24*1280+24]!=0xAABBCC && mag_ui_title[0]==0);
    printf("PASS: %d checks; enum identity, UI layering, copied text and frame reset.\n",checks);
    return 0;
}
