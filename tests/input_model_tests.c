// Tek girdi modeli: Pressed/Held/Released tus ve eylem alir; Bind/BoundKey eslemeyi yonetir.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static bool p_key,h_key,r_key,p_use,h_use,r_use,h_run,p_custom,modal,p_letter,p_function,h_ctrl,p_right;
static f32 axis;
void Start(void) { Player(100,100); }
void Game(void) {
    UIModal(modal);
    p_key=Pressed(KEY_E); h_key=Held(KEY_E); r_key=Released(KEY_E);
    p_use=Pressed(INPUT_USE); h_use=Held(INPUT_USE); r_use=Released(INPUT_USE);
    h_run=Held(INPUT_RUN); p_custom=Pressed(INPUT_CUSTOM);
    axis=Axis(INPUT_LEFT,INPUT_RIGHT);
    p_letter=Pressed(KEY_I); p_function=Pressed(KEY_F12); h_ctrl=Held(KEY_CTRL); p_right=Pressed(KEY_MOUSE_RIGHT);
}
static GameInput in;
static void Step(void) { Engine_Step(&in); Engine_BeginInputFrame(&in); }
int main(void) {
    int checks=0; CHECK(Engine_Start(320,240));
    // Varsayilan esleme: Kullan = E, Kos = Shift.
    CHECK(BoundKey(INPUT_USE)==KEY_E && BoundKey(INPUT_RUN)==KEY_SHIFT);

    // Tam klavye: harfler, rakamlar, F1-F12, Ctrl/Alt, sag fare; eylem baglanabilir.
    Engine_SetButton(&in.keys[KEY_I],true); Engine_SetButton(&in.keys[KEY_F12],true); Engine_SetButton(&in.keys[KEY_CTRL],true); Engine_SetButton(&in.keys[KEY_MOUSE_RIGHT],true); Step();
    CHECK(p_letter && p_function && h_ctrl && p_right);
    Engine_SetButton(&in.keys[KEY_I],false); Engine_SetButton(&in.keys[KEY_F12],false); Engine_SetButton(&in.keys[KEY_CTRL],false); Engine_SetButton(&in.keys[KEY_MOUSE_RIGHT],false); Step();
    CHECK(!p_letter && !h_ctrl);
    CHECK(Bind(INPUT_CUSTOM,KEY_Z) && BoundKey(INPUT_CUSTOM)==KEY_Z && !Bind(INPUT_CUSTOM,KEY_COUNT));
    Engine_SetButton(&in.keys[KEY_Z],true); Step(); CHECK(p_custom); Engine_SetButton(&in.keys[KEY_Z],false); Step();
    CHECK(Bind(INPUT_CUSTOM,KEY_E)==true);

    // Ayni tus hem ham hem eylem olarak okunur; kenarlar bir adim surer.
    Engine_SetButton(&in.e,true); Step();
    CHECK(p_key && h_key && !r_key && p_use && h_use && !r_use);
    Step(); CHECK(!p_key && h_key && !p_use && h_use);
    Engine_SetButton(&in.e,false); Step();
    CHECK(!h_key && r_key && !h_use && r_use);
    Step(); CHECK(!r_key && !r_use);

    // Eylem esleme degisince eylem yeni tusu izler, ham tus ayni kalir.
    CHECK(Bind(INPUT_USE,KEY_F) && BoundKey(INPUT_USE)==KEY_F);
    Engine_SetButton(&in.f,true); Step(); CHECK(p_use && !p_key);
    Engine_SetButton(&in.f,false); Step();
    Engine_SetButton(&in.e,true); Step(); CHECK(p_key && !p_use);
    Engine_SetButton(&in.e,false); Step();
    CHECK(Bind(INPUT_USE,KEY_E));

    // Eksen eylemlerle calisir.
    Engine_SetButton(&in.d,true); Step(); CHECK(axis==1);
    Engine_SetButton(&in.a,true); Step(); CHECK(axis==0);
    Engine_SetButton(&in.d,false); Step(); CHECK(axis==-1);
    Engine_SetButton(&in.a,false); Step(); CHECK(axis==0);
    Engine_SetButton(&in.shift,true); Step(); CHECK(h_run);
    Engine_SetButton(&in.shift,false); Step(); CHECK(!h_run);

    // UI odagi eylemleri durdurur, ham tuslari durdurmaz.
    modal=true; Step();
    Engine_SetButton(&in.e,true); Step(); CHECK(p_key && !p_use);
    Engine_SetButton(&in.e,false); modal=false; Step(); Step();

    // Oyunun kendi eylemi.
    CHECK(Bind(INPUT_CUSTOM,KEY_R));
    Engine_SetButton(&in.r,true); Step(); CHECK(p_custom);
    Engine_SetButton(&in.r,false); Step(); CHECK(!p_custom);

    // Gecersiz istekler eslemeyi degistirmez.
    int attack=BoundKey(INPUT_ATTACK),dodge=BoundKey(INPUT_DODGE);
    CHECK(!Bind(INPUT_ATTACK,KEY_ESCAPE) && !Bind(INPUT_ATTACK,dodge) && !Bind(INPUT_DODGE,attack));
    CHECK(BoundKey(INPUT_ATTACK)==attack && BoundKey(INPUT_DODGE)==dodge);
    CHECK(!Bind(INPUT_USE,KEY_COUNT) && !Bind(INPUT_USE,-1) && !Bind(KEY_E,KEY_F) && !Bind(INPUT_LEFT+32,KEY_E));
    CHECK(BoundKey(KEY_E)==-1 && BoundKey(INPUT_LEFT+32)==-1);
    CHECK(!Pressed(-1) && !Held(9999) && !Released(INPUT_LEFT+40));
    CHECK(Bind(INPUT_ATTACK,KEY_F) && BoundKey(INPUT_ATTACK)==KEY_F);

    printf("PASS: %d checks; keys and actions share Pressed/Held/Released, Bind rules, UI focus, custom actions.\n",checks);
    return 0;
}
