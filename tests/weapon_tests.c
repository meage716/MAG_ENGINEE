#include "test_runtime.h"
#include <stdio.h>
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static int target;
static bool ui_button,inventory;
static f32 origin=100;
void Start(void) {
    RoomSize(2400,1200); Player(origin,200); MagPlayerHealth(100);
    target=Enemy(origin+120,200); MagEnemySpeed(target,0); MagEnemyHealth(target,200);
    MagSetWeapon(WEAPON_LONGSWORD);
}
void Game(void) {
    Fight();
    if(ui_button) Button(0,0,230,42,"UI");
    if(inventory) MagInventory();
}
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static void Frames(int n) { for(int i=0;i<n;++i) Step(); }
static void Reset(void) { input=(GameInput){0}; ui_button=inventory=false; origin=100; RestartGame(); Step(); }
static void Click(f32 x,f32 y) {
    input.mouse_x=input.mouse_press_x=(x-MagCameraX())*MagCameraZoom();
    input.mouse_y=input.mouse_press_y=(y-MagCameraY())*MagCameraZoom();
    input.mouse_inside=input.mouse_press_inside=true; input.mouse_left.pressed=true; Step();
}
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step();
    CHECK(MagEquippedWeapon()==WEAPON_LONGSWORD && mag_attack_button==KEY_MOUSE_LEFT);
    CHECK(!MagSetWeapon((MagWeapon)99) && !Bind(INPUT_ATTACK,KEY_ESCAPE) && !Bind(INPUT_ATTACK,KEY_SPACE));
    CHECK(!Bind(INPUT_DODGE,KEY_MOUSE_LEFT) && !Bind(INPUT_ATTACK,(MagKey)-1));
    CHECK(MagPlayerStamina(100) && !MagPlayerStamina(-1));
    Click(235,240); CHECK(MagEnemyLife(target)==200 && mag_swing_pending && MagStamina()==62);
    CHECK(!MagSetWeapon(WEAPON_KNIFE));
    input.mouse_x=0; input.mouse_y=0; Frames(7);
    CHECK(MagEnemyLife(target)==145 && !mag_swing_pending); // Locked aim, exactly one impact.
    Frames(4); CHECK(MagEnemyLife(target)==145);
    input.mouse_left.is_down=true; Frames(24); CHECK(MagEnemyLife(target)==145 && MagStamina()>62);
    CHECK(MagSetWeapon(WEAPON_KNIFE)); Click(235,240); Frames(3); CHECK(MagEnemyLife(target)==145);
    Frames(8); CHECK(MagSetWeapon(WEAPON_SPEAR)); Click(235,240); Frames(5); CHECK(MagEnemyLife(target)==117);
    Reset(); CHECK(MagPlayerStamina(10)); Click(235,240); CHECK(!mag_swing_pending && MagStamina()==10);
    CHECK(MagPlayerStamina(0)); Click(235,240); Frames(7); CHECK(MagEnemyLife(target)==145);
    Reset(); CHECK(Bind(INPUT_ATTACK,KEY_F)); Click(235,240); Frames(8); CHECK(MagEnemyLife(target)==200);
    input.f.pressed=true; Step(); Frames(7); CHECK(MagEnemyLife(target)==145);
    Reset(); input.mouse_left.pressed=true; Step(); Frames(8); CHECK(MagEnemyLife(target)==200);
    Reset(); inventory=true; Click(235,240); Frames(8); CHECK(MagEnemyLife(target)==200);
    Reset(); ui_button=true; Click(20,20); CHECK(!mag_swing_pending); // UI processed after Fight.
    Reset(); Click(235,240); CHECK(MagHurt(1)); Frames(8); CHECK(MagEnemyLife(target)==200);
    Reset(); Click(235,240); input.space.pressed=true; Step(); CHECK(!mag_swing_pending && mag_dodge_time>0);
    Reset(); origin=700; RestartGame(); Step(); CHECK(MagCameraAt(500,100));
    Click(835,240); Frames(7); CHECK(MagEnemyLife(target)==145);
    Reset(); CHECK(MagPlayerScale(2)); Click(235,240); Frames(7); CHECK(MagEnemyLife(target)==145);
    Reset(); int side=Enemy(180,280); CHECK(side>=0 && MagEnemySpeed(side,0) && MagEnemyHealth(side,200));
    Click(235,240); Frames(7); CHECK(MagEnemyLife(side)==145); // Wide sword cone.
    Reset(); side=Enemy(180,280); MagEnemySpeed(side,0); MagEnemyHealth(side,200);
    CHECK(MagSetWeapon(WEAPON_SPEAR)); Click(235,240); Frames(5);
    CHECK(MagEnemyLife(side)==200 && MagEnemyLife(target)==172); // Narrow thrust.
    Reset(); CHECK(Bind(INPUT_DODGE,KEY_F) && Bind(INPUT_ATTACK,KEY_SPACE));
    input.f.pressed=true; Step(); CHECK(mag_dodge_time>0 && !mag_swing_pending);
    input.one.is_down=input.one.pressed=true; input.mouse_left.is_down=true;
    Engine_ReleaseInput(&input); CHECK(!input.one.is_down && !input.one.pressed && !input.mouse_left.is_down);
    printf("PASS: %d checks; weapon timing, reach, stamina, remapping, camera aim and UI isolation.\n",checks);
    return 0;
}
