// Ders 30: bu tarifler tests/catalog_tests.c tarafindan aynen kullanilir.
static bool CatalogMovementSetup(void) {
    return Set(PLAYER, WALK_SPEED, 180) && Set(PLAYER, RUN_SPEED, 300);
}
static void CatalogMovementStep(void) { PlayerControl(); }
static bool CatalogInventoryRecipe(void) {
    enum { PIL = 0 };
    return AddItem(PIL, 1) && ItemCount(PIL) == 1 && UseItem(PIL) && ItemCount(PIL) == 0;
}
static bool CatalogCounterRecipe(void) {
    enum { PUAN = 512 }; // project.mag: value puan -> GAME sayaci
    return Set(GAME, PUAN, 100) && Add(GAME, PUAN, 50) && Get(GAME, PUAN) == 150;
}
static void CatalogUIRecipe(void) {
    UIText("KATALOG ORNEGI");
    UIHint("P ENVANTER / E ETKILESIM");
    Text(20, 160, 0x90C8C0, "MAG");
}
