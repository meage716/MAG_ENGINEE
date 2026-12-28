#include "../src/engine/mag.h"
void Start(void) { Script("language_demo.magc"); }
void Game(void) {
    if (Pressed(KEY_1)) SaveGame("language");
    if (Pressed(KEY_2)) LoadGame("language");
}
