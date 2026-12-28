// Ders 28: bu dosyanin govdesi tests/save_lesson_tests.c tarafindan calistirilir.
#include "../src/engine/mag.h"
typedef struct { int masa; bool envanter_acik; } GameData;
static GameData game;
void Start(void) {
    State(&game, sizeof(game), 1); // tutamaclar kayittan aynen doner
    game = (GameData){0};
    Player(100, 100);
    game.masa = Prop(300, 200, 40, 10);
}
void Game(void) {
    PlayerControl();
    if (Pressed(KEY_P)) game.envanter_acik = !game.envanter_acik;
    if (Pressed(KEY_1)) SaveGame("quick");
    if (Pressed(KEY_2)) LoadGame("quick");
}
