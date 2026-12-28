#include "../src/engine/mag.h"
#include "../src/game/content.h"
// Ders 07: tek oda, uc nesne ve olaylar. Nesneler kodla kurulur; ne olacagi EVENT ile yazilir.
static int desk, cabinet, exit_door;
static bool key, finished;
EVENT(ReadNote)   { Say("MASADA BIR NOT VAR - ANAHTAR DOLAPTA"); }
EVENT(TakeKey)    { key = true; Say("DOLABI INCELEDIN - ANAHTARI ALDIN"); }
EVENT(TryExit)    { finished = key; Say(key ? "KAPI ACILDI - ODA TAMAMLANDI" : "KAPI KILITLI - ANAHTAR GEREKIYOR"); }
void Start(void) {
    Project("project.mag");
    Set(CAMERA, BACKGROUND, 0x222B32);
    Player(180, 320);
    Set(PLAYER, ANIMATION, ANIM_HERO);
    Set(PLAYER, WALK_SPEED, 180);
    Set(PLAYER, RUN_SPEED, 300);
    desk = Prop(430, 330, 180, 50);
    Set(desk, COLOR, 0x53616B); Set(desk, HEIGHT, 70); Set(desk, SPRITE, IMAGE_DESK);
    cabinet = Prop(840, 250, 90, 40);
    Set(cabinet, COLOR, 0x665448); Set(cabinet, HEIGHT, 110); Set(cabinet, SPRITE, IMAGE_CABINET);
    exit_door = Prop(1080, 180, 70, 20);
    Set(exit_door, COLOR, 0x3B5451); Set(exit_door, HEIGHT, 110);
    On(desk, ON_USE, ReadNote);
    On(cabinet, ON_USE, TakeKey);
    On(exit_door, ON_USE, TryExit);
    key = finished = false;
}
void Game(void) {
    PlayerControl();
    UIText(finished ? "CIKIS ACILDI" : (key ? "ANAHTAR SENDE" : "ODAYI ARASTIR"));
    UIHint("WASD / OKLAR - YURU   SHIFT - KOS   E - INCELE   R - YENIDEN");
    if (Pressed(KEY_R)) RestartGame();
}
