#include "test_runtime.h"
#include "../examples/save_lesson.c"
#include <stdio.h>
static u32 pixels[800*600];
static GameOffscreenBuffer buffer={pixels,800,600,3200};
static bool Pump(void) {
    for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); }
    return !SaveBusy() && !MagSaveError()[0];
}
int main(void) {
    if(!Engine_Start(800,600)) return 1;
    GameInput input={0}; input.p.pressed=true; input.one.pressed=true;
    if(!Engine_Step(&input) || !Pump()) return 2;
    int old=game.masa; game.envanter_acik=false; game.masa=-1;
    input=(GameInput){0}; input.two.pressed=true;
    if(!Engine_Step(&input) || !Pump() || !game.envanter_acik || game.masa!=old || !Exists(game.masa)) return 3;
    puts("PASS: lesson 28 exact example; State, save/load hotkeys and stable object handles."); return 0;
}
