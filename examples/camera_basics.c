#include "../src/engine/mag.h"
#include "../src/game/content.h"
// Ders 09: kamera oyuncuyu izler; odalar data/rooms/*.mag icinde, kapilar oda verisinde.
// Oda verisindeki "on desk use ReadDesk" satirlari asagidaki EVENT'leri adiyla bulur.
EVENT(ReadDesk)    { Say("ANAHTAR DOLAPTA - CIKIS SAG DUVARDA"); }
EVENT(OpenCabinet) { if (Once(GOT_KEY)) Say("ANAHTARI ALDIN"); else Say("DOLAP BOS"); }
EVENT(ExitDoor)    { if (Get(GAME, GOT_KEY)) Go(Self()); else Say("KAPI KILITLI - ANAHTAR GEREKIYOR"); }
void Start(void) {
    Project("project.mag");
    Set(PLAYER, ANIMATION, ANIM_HERO);
    Set(PLAYER, WALK_SPEED, 180); Set(PLAYER, RUN_SPEED, 300);
    Follow(CAMERA, PLAYER, 0);
    Room(ROOM_OFFICE);
}
void Game(void) {
    PlayerControl();
    UIText(Get(GAME, GOT_KEY) ? "ANAHTAR SENDE" : "DOLABI BUL");
    UIHint("WASD / OKLAR - YURU   SHIFT - KOS   E - INCELE   R - YENIDEN");
    if (Pressed(KEY_R)) RestartGame();
}
