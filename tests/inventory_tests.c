#include "test_runtime.h"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer = {pixels,1280,720,5120};
static GameInput input;
static int key;
static void Other(void) { Player(100,100); }
void Start(void) { key = Item(0); Player(100,100); }
void Game(void) { if (MagKeyDown(KEY_P)) MagInventory(); }
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); }
#define CHECK(e) do { ++checks; if (!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while (0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks = 0;
    Step();
    CHECK(key == 0 && !MagHasItem(key) && ItemCount(key) == 0);
    CHECK(Item(0) == key && mag_item_count == 1);
    CHECK(Item(-1) == -1 && Item(32) == -1 && !ItemName(key,"   "));
    CHECK(!ItemName(key,"0123456789012345678901234567890123456789012345678901234567890123") && !ItemName(key,"BAD\nNAME") && !ItemName(key,"\xFF"));
    CHECK(!MagTakeItem(-1) && !MagUseItem(32) && !MagHasItem(99) && ItemCount(-1) == 0);
    CHECK(!MagUseItem(key));
    CHECK(MagTakeItem(key) && MagTakeItem(key) && ItemCount(key) == 2);
    CHECK(MagUseItem(key) && ItemCount(key) == 1);
    CHECK(MagRoomFn(Other)); Step();
    CHECK(MagInRoomFn(Other) && ItemCount(key) == 1);
    CHECK(MagUseItem(key) && !MagHasItem(key) && !MagUseItem(key));
    for (int i = 0; i < 999; ++i) { if (!MagTakeItem(key)) return 1; }
    CHECK(ItemCount(key) == 999 && !MagTakeItem(key) && ItemCount(key) == 999);
    for (int i = 1; i < 32; ++i) {
        char name[25]; (void)snprintf(name,sizeof(name),"ITEM %d",i);
        CHECK(Item(i) == i && ItemName(i,name) && MagTakeItem(i));
    }
    CHECK(Item(32) == -1 && Item(0) == key);
    input.p.is_down = true; Step();
    CHECK(pixels[130*1280+140] == 0x47505A);
    CHECK(pixels[580*1280+1100] == 0x20272F);
    input.mouse_press_inside=true; input.mouse_left.pressed=true;
    input.mouse_press_x=700; input.mouse_press_y=550; Step();
    CHECK(mag_inventory_page==1 && mag_inventory_selected==8);
    input.mouse_press_x=330; input.mouse_press_y=240; Step();
    CHECK(mag_inventory_selected==9);
    input.mouse_left.pressed=false;
    CHECK(ItemName(9,"UPDATED") && ItemCount(9)==1);
    CHECK(ItemGroup(9,ITEM_QUEST) && !ItemGroup(9,(MagItemGroup)99));
    CHECK(ItemIcon(9,"icons/key.png"));
    int icon=mag_items[9].image;
    CHECK(!ItemIcon(9,"sprites/broken.png") && mag_items[9].image==icon);
    CHECK(!ItemIcon(-1,"icons/key.png") && !ItemName(33,"BAD"));
    CHECK(Item(31)==31 && ItemCount(31)==1);
    input.p.is_down = false; Step();
    CHECK(pixels[130*1280+140] != 0x47505A);
    RestartGame(); Step();
    CHECK(mag_item_count == 1 && !MagHasItem(key));
    CHECK(Item(20)==20 && !MagTakeItem(19) && MagTakeItem(20));
    printf("PASS: %d checks; inventory limits, consumption, rooms, reset and overlay.\n",checks);
    return 0;
}

