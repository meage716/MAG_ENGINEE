#include "../engine/mag.h"
#include "content.h" // data/project.mag'den uretilir: ROOM_*, ITEM_*, TEMPLATE_*, GOT_KEY ...
// Odalar, kapilar, alanlar, dusmanlar ve mini oyunlar data/rooms/*.mag icinde.
// Bu dosyada yalniz oyunun kurallari var: "ne olunca ne olur".

EVENT(ReadDesk)    { Say("ANAHTAR DOLAPTA - CIKIS SAG DUVARDA"); }
EVENT(OpenCabinet) {
    if (Once(GOT_KEY)) { AddItem(ITEM_OFFICE_KEY, 1); Say("ANAHTARI ALDIN"); }
    else Say("DOLAP BOS");
}
EVENT(ExitDoor) {
    if (Get(GAME, DOOR_OPEN) || SpendItem(ITEM_OFFICE_KEY, 1)) { Set(GAME, DOOR_OPEN, 1); Go(Self()); }
    else Say("KAPI KILITLI - ANAHTAR GEREKIYOR");
}
EVENT(CartGo)        { MoveTo(Find("cart"), 1100, 850); }
EVENT(CartBack)      { MoveTo(Find("cart"), 650, 850); }
EVENT(ServiceSignal) { Set(GAME, SERVICE_CODE, (f32)Random(1, 3)); Add(GAME, SERVICE_PULSES, 1); }
EVENT(MiniReward)    { AddItem(ITEM_BATTERY, 1); Say("TAMAMLANDI - BIR PIL KAZANDIN"); }
EVENT(BossDown)      { if (Once(BOSS_DONE)) AddItem(ITEM_BATTERY, 1); }

ROOM(OFFICE) { Every(2000, ServiceSignal); } // oda degisince is kendiliginden biter
ROOM(ARENA)  { if (Get(GAME, BOSS_DONE)) Remove(Find("boss")); }

void Start(void) {
    if (!Project("project.mag")) return; // hata Debug derlemede ekranda gorunur
    Settings("@settings.game");
    RandomSeed(42);
    Set(PLAYER, ANIMATION, ANIM_HERO);
    Set(PLAYER, MAX_HEALTH, 100); Set(PLAYER, MAX_STAMINA, 100);
    Set(PLAYER, WEAPON, WEAPON_LONGSWORD);
    Bind(INPUT_ATTACK, KEY_MOUSE_LEFT);
    Follow(CAMERA, PLAYER, 0);
    AddItem(ITEM_BATTERY, 2); AddItem(ITEM_NOTE, 1);
    Room(ROOM_OFFICE);
}

void Game(void) {
    PlayerControl(); // yuru, kos, saldir, kacin
    Inventory();     // P ile acilir/kapanir
    bool arena = Here() == ROOM_ARENA;
    if (arena) for (int i = 0; i < 4; ++i) if (Pressed(KEY_1 + i)) Set(PLAYER, WEAPON, (f32)(WEAPON_KNIFE + i));
    if (Here() == ROOM_OFFICE && Inside(Find("service_zone")))
        UIText(Get(GAME, SERVICE_CODE) == 1 ? "SERVIS / EVRAK HATTI" : "SERVIS / TEKNIK HAT");
    UIHint(arena ? "SOL TIK SALDIR / SPACE KACIN / 1-4 SILAH / E KAPI / R YENIDEN"
                 : "WASD YURU / SHIFT KOS / E INCELE / P ENVANTER / R YENIDEN");
    Expect(ItemCount(ITEM_OFFICE_KEY) <= 1, "ANAHTAR EN FAZLA BIR KEZ ALINIR");
    if (Pressed(KEY_R)) RestartGame();
}
