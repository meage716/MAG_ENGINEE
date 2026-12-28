#include "../src/engine/mag.h"
#include "../src/engine/mag_advanced.h"
void Start(void) { Project("project.mag"); Narrative(); Script("@script.narrative"); }
void Game(void) {
    if (!Talking() && Pressed(KEY_1)) SaveGame("narrative");
    if (!Talking() && Pressed(KEY_2)) LoadGame("narrative");
}
