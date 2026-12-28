// Uc durumlar (Eksikler 14, 28.7): bot oyunu her zamanki yerinden degil zor bir yerden baslatir: can 1, bos ya da dolu canta,
// butun bayraklar acik, rastgele degerler, rastgele oda, arada kaydedip yukleme. Oyunun "boyle olmaz" sandigi haller boyle
// bulunur. Uc durum kisiligin koduna yazilir (bot_styles.c: kisilik | uc << 4), bu yuzden bulgu, hata kaydi, gerileme
// testi ve onizleme ayni hali kendiliginden kurar. Tohum ayni kaldikca sonuc aynidir.
typedef struct {
    int room, health, quest[MN_QUESTS], step[MN_QUESTS], item[MAG_ITEM_MAX_KINDS];
    bool flag[MAG_GAME_VALUE_LIMIT];
    i64 value[MAG_GAME_VALUE_LIMIT];
    f32 x, y;
} BotVisible; // oyuncunun gorecegi hal
static BotVisible bot_edge_before, bot_edge_after;
static void BotVisibleRead(BotVisible* v) {
    memset(v, 0, sizeof(*v));
    v->room = Here(), v->health = MagHealth(), v->x = mag_player.x, v->y = mag_player.y;
    for (int i = 0; i < mag_project.flag_count; ++i) v->flag[i] = MagFlag(i);
    for (int i = 0; i < mag_project.value_count; ++i) v->value[i] = MagValue(i);
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i) v->item[i] = mag_items[i].defined ? ItemCount(i) : 0;
    for (int i = 0; i < MN_QUESTS; ++i) v->quest[i] = Quest(i), v->step[i] = QuestStep(i);
}
static bool BotVisibleSame(const BotVisible* a, const BotVisible* b, char* what, size_t cap) {
    what[0] = 0;
    if (a->room != b->room)
        snprintf(what, cap, "room");
    else if (fabsf(a->x - b->x) + fabsf(a->y - b->y) > 1)
        snprintf(what, cap, "position %.0f,%.0f -> %.0f,%.0f", a->x, a->y, b->x, b->y);
    else if (a->health != b->health)
        snprintf(what, cap, "health %d -> %d", a->health, b->health);
    for (int i = 0; i < mag_project.flag_count && !what[0]; ++i)
        if (a->flag[i] != b->flag[i]) snprintf(what, cap, "flag %s", mag_project.flags[i]);
    for (int i = 0; i < mag_project.value_count && !what[0]; ++i)
        if (a->value[i] != b->value[i])
            snprintf(what, cap, "value %s %lld -> %lld", mag_project.values[i], (long long)a->value[i], (long long)b->value[i]);
    for (int i = 0; i < MAG_ITEM_LIMIT && !what[0]; ++i)
        if (a->item[i] != b->item[i])
            snprintf(what, cap, "item %s %d -> %d", BotAssetId(MAG_CONTENT_ITEM, i), a->item[i], b->item[i]);
    for (int i = 0; i < MN_QUESTS && !what[0]; ++i)
        if (a->quest[i] != b->quest[i] || a->step[i] != b->step[i])
            snprintf(what, cap, "quest %s", mag_narrative_def.quests[i].key);
    return !what[0];
}
static bool BotEdgeWait(void) { // kayit ya da yukleme bitene kadar
    static u32 pixels[16];
    static GameOffscreenBuffer small_buffer = {pixels, 4, 4, 16};
    for (int k = 0; k < 30000 && SaveBusy(); ++k) {
        MagServiceSave(&small_buffer);
        if (SaveBusy()) Sleep(1);
    }
    return !SaveBusy();
}
static void BotEdgeForget(void) { // onizlemede de calisir: oyuncunun kayit listesinde iz birakmaz
    wchar_t path[1024];
    if (!MagArchivePath(path, "bot_uc")) return;
    DeleteFileW(path);
    wchar_t* dot = wcsrchr(path, L'.');
    if (!dot) return;
    *dot = 0;
    if (!wcscat_s(path, 1024, L".maginfo")) DeleteFileW(path);
}
static int bot_edge_saves; // denemede yapilan kaydet-yukle sayisi
// Oyun yeni kuruldu: hali zorlastir.
static void BotEdgeBegin(BotRng* r) {
    bot_edge_saves = 0;
    if (bot_edge == BOT_EDGE_WEAK && mag_combat_enabled) (void)Set(PLAYER, HEALTH, 1);
    if (bot_edge == BOT_EDGE_EMPTY || bot_edge == BOT_EDGE_FULL)
        for (int i = 0; i < MAG_ITEM_LIMIT; ++i) {
            if (!mag_items[i].defined) continue;
            const int have = ItemCount(i);
            if (bot_edge == BOT_EDGE_EMPTY && have > 0) (void)SpendItem(i, have);
            if (bot_edge == BOT_EDGE_FULL && have < MAG_ITEM_MAX) (void)AddItem(i, MAG_ITEM_MAX - have);
        }
    if (bot_edge == BOT_EDGE_FLAGS)
        for (int i = 0; i < mag_project.flag_count; ++i) (void)MagSetFlag(i, true);
    if (bot_edge == BOT_EDGE_RANDOM) {
        static const i64 odd[] = {-1, 0, 1, 2, 100, 1000000};
        for (int i = 0; i < mag_project.flag_count; ++i) (void)MagSetFlag(i, BotRange(r, 2) != 0);
        for (int i = 0; i < mag_project.value_count; ++i) (void)MagSetValue(i, odd[BotRange(r, 6)]);
    }
    if (bot_edge == BOT_EDGE_JUMP) {
        int rooms = 0;
        for (int i = 0; i < mag_project.count; ++i) rooms += mag_project.entries[i].type == MAG_CONTENT_ROOM;
        if (rooms > 1) (void)Room(MAG_ROOM_BASE - BotRange(r, rooms));
    }
}
// Kaydet-yukle: ~8 saniyede bir, kayit serbestken. Yuklenen oyun kaydedilenle ayni degilse bulgu. Donus: bulgu var.
static bool BotEdgeStep(int t, char* message, size_t cap) {
    if (bot_edge != BOT_EDGE_SAVE || t % 480 != 240 || SaveBusy() || !SaveAllowed() || MagTransitioning()) return false;
    char what[140], error[160];
    strcpy_s(error, sizeof(error), Error());
    BotVisibleRead(&bot_edge_before);
    if (!SaveGame("bot_uc") || !BotEdgeWait() || MagSaveError()[0]) {
        snprintf(message, cap, "saving failed: %.150s", MagSaveError()[0] ? MagSaveError() : Error());
        return true;
    }
    if (!LoadGame("bot_uc") || !BotEdgeWait() || MagSaveError()[0]) {
        snprintf(message, cap, "loading failed: %.150s", MagSaveError()[0] ? MagSaveError() : Error());
        return true;
    }
    ++bot_edge_saves;
    BotEdgeForget();
    BotVisibleRead(&bot_edge_after);
    if (!error[0]) ClearError();
    if (BotVisibleSame(&bot_edge_before, &bot_edge_after, what, sizeof(what))) return false;
    snprintf(message, cap, "changed after save and load: %.150s", what);
    return true;
}
