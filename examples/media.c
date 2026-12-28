#include "../src/engine/mag.h"
void Start(void) {
    Project("project.mag"); // sesler ve eylemler kendiliginden yuklenir: SOUND_*, ACTION_SWING
    Script("media_demo.magc");
}
void Game(void) {
    if (Pressed(KEY_1)) SaveGame("media");
    if (Pressed(KEY_2)) LoadGame("media");
}
