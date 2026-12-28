#include "../src/engine/mag.h"
#include "../src/game/content.h"
// The editor writes data; this small game connects that data to engine packages.
void Start(void) {
    Project("project.mag");
    Set(PLAYER, ANIMATION, ANIM_HERO);
    Follow(CAMERA, PLAYER, 0);
    Room(ROOM_OFFICE);
    Script("@ui.editor_panel");
}
void Game(void) {
    PlayerControl();
    UIHint("WASD / Shift - editor scene, animation and panel");
}
