#include "test_runtime.h"
#include "../examples/editor.c"
#include <stdio.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d %s / %s %s\n",__LINE__,#x,MagScriptError(),MagUIError());return 1;}}while(0)
int main(void){int checks=0;CHECK(Engine_Start(1280,720));CHECK(mag_player_pose.enabled&&mag_layout_count>0);GameInput input={0};input.d.is_down=true;f32 x=mag_player.x;for(int i=0;i<30;++i)CHECK(Engine_Step(&input));CHECK(mag_player.x>x);CHECK(!MagScriptError()[0]&&!MagUIError()[0]&&mag_widgets.panels_count==1&&mag_widgets.count==3);static u32 pixels[1280*720];GameOffscreenBuffer b={pixels,1280,720,5120};CHECK(Engine_Draw(&b));printf("PASS: %d editor example checks; real room, character animation, generated UI and movement.\n",checks);return 0;}
