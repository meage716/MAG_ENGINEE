#include "../src/engine/mag.h"
#include "../src/engine/mag_advanced.h"
void Start(void) {
    Project("project.mag"); // sesler project.mag'den yuklenir: SOUND_ROOM
    Volume(AUDIO_AMBIENCE, 25);
    UserSettings("mag-interface-demo"); Script("interface_demo.magc");
}
void Game(void) { }
