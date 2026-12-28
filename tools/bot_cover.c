// Kapsama (Eksikler 13): botlar oyunun neresini gordu. Anahtar adlarla tutulur (oda, dugum, secenek, bayrak, esya, gorev, olay,
// ara sahne, ekran, kural); trials: kac denemede goruldu, total: kac kez. bot_seen NULL ise hicbir sey yazilmaz.
// Sureler (perf): oda basina ortalama ve en yavas adim; bot_draw_every verilirse arada bir kare de cizilir (cizim hatasi da
// bulunur; yazilim cizicisinin suresi, ekran karti daha hizlidir). Cizim oyunun durumunu degistirmez.
enum {
    BOT_SEE_ROOM,
    BOT_SEE_NODE,
    BOT_SEE_CHOICE,
    BOT_SEE_ALT,
    BOT_SEE_FLAG,
    BOT_SEE_ITEM,
    BOT_SEE_QUEST,
    BOT_SEE_QUEST_DONE,
    BOT_SEE_QUEST_FAIL,
    BOT_SEE_EVENT,
    BOT_SEE_CINEMA,
    BOT_SEE_SCREEN,
    BOT_SEE_RULE,
    BOT_SEE_KINDS
};
static const char* const bot_see_words[BOT_SEE_KINDS] = {"room", "node", "choice", "alt",    "flag",   "item", "quest",
                                                         "done", "fail", "event",  "cinema", "screen", "rule"};
enum { BOT_SEEN_LIMIT = 16384 };
typedef struct {
    char key[116]; // "dialogue.x/dugum/secenek", "room.x/nesne/use"
    int kind, trials, total, last; // last: son gorulen deneme (trials bir denemede bir artar)
} BotSeen;
static BotSeen* bot_seen; // [BOT_SEEN_LIMIT], acik adresleme
static int bot_seen_trial;
static BotSeen* BotSeenAt(BotSeen* table, int kind, const char* key, bool add) {
    u32 h = 2166136261u ^ (u32)kind;
    for (const char* p = key; *p; ++p) h = (h ^ (u8)*p) * 16777619u;
    for (int i = 0; i < BOT_SEEN_LIMIT / 2; ++i) {
        BotSeen* s = &table[(h + (u32)i) % BOT_SEEN_LIMIT];
        if (!s->key[0]) {
            if (!add) return NULL;
            strncpy_s(s->key, sizeof(s->key), key, _TRUNCATE);
            s->kind = kind, s->last = -1;
            return s;
        }
        if (s->kind == kind && !strcmp(s->key, key)) return s;
    }
    return NULL;
}
static void BotSee(int kind, const char* key) {
    if (!bot_seen || !key[0] || !BotEdgeNatural()) return;
    BotSeen* s = BotSeenAt(bot_seen, kind, key, true);
    if (!s) return;
    ++s->total;
    if (s->last != bot_seen_trial) s->last = bot_seen_trial, ++s->trials;
}
static const char* BotRoomId(int ordinal) {
    for (int a = 0, k = 0; a < mag_project.count; ++a)
        if (mag_project.entries[a].type == MAG_CONTENT_ROOM && k++ == ordinal) return mag_project.entries[a].id;
    return "";
}
static const char* BotAssetId(MagContentType type, int ordinal) {
    for (int a = 0, k = 0; a < mag_project.count; ++a)
        if (mag_project.entries[a].type == type && k++ == ordinal) return mag_project.entries[a].id;
    return "";
}
static void BotTalkSeen(int kind, int index) { // narrative.c mag_talk_hook: 0 dugum, 1 secim, 2 akilli cevap, 3 kosul dali
    char key[116];
    const MnNode* n = &mag_narrative_def.nodes[kind ? mag_narrative_def.choices[index].node : index];
    const char* talk = mag_narrative_def.dialogues[n->dialogue].key;
    if (!kind)
        snprintf(key, sizeof(key), "%s/%s", talk, n->key);
    else
        snprintf(key, sizeof(key), "%s/%s/%s", talk, n->key, mag_narrative_def.choices[index].key);
    BotSee(!kind ? BOT_SEE_NODE : kind == 2 ? BOT_SEE_ALT : BOT_SEE_CHOICE, key);
}
static void BotEventSeen(int object, int kind) { // v2.c mag_event_hook
    static const char* const kinds[] = {"use",      "enter", "exit",   "arrive", "hurt",      "death", "done",
                                        "footstep", "fail",  "cancel", "hit",    "surrender", "phase"};
    const char* name = object == PLAYER ? "player" : object == GAME ? "game" : "";
    for (int i = 0; i < MAG_LAYOUT_LIMIT && object >= 0; ++i)
        if (mag_layout_handles[i] == object && mag_layout_names[i][0]) name = mag_layout_names[i];
    const int here = MAG_ROOM_BASE - Here();
    char key[116], word[16];
    if (kind >= 0 && kind < (int)(sizeof(kinds) / sizeof(kinds[0])))
        strcpy_s(word, sizeof(word), kinds[kind]);
    else
        snprintf(word, sizeof(word), "%d", kind);
    if (object <= MAG_ROOM_BASE) name = "room";
    if (!name[0]) return;
    snprintf(key, sizeof(key), "%s/%s/%s", object == PLAYER || object == GAME ? "" : BotRoomId(here), name, word);
    BotSee(BOT_SEE_EVENT, key);
}
typedef struct {
    double step_us, step_max, draw_us, draw_max;
    int steps, draws;
} BotPerf;
static BotPerf* bot_perf; // [BOT_HEAT_ROOMS]
static int bot_draw_every; // 0: cizmez
static GameOffscreenBuffer bot_draw_buffer;
// Denemenin gorduklerini her adimda izler; sayilar on bes adimda bir okunur (bayrak, esya, gorev).
static struct {
    int room, cinema, screen;
    bool flag[MAG_GAME_VALUE_LIMIT], item[MAG_ITEM_MAX_KINDS];
    int quest[MN_QUESTS];
} bot_look;
static void BotCoverStart(void) {
    memset(&bot_look, 0, sizeof(bot_look));
    bot_look.room = -999;
    ++bot_seen_trial;
}
static void BotCoverStep(int step) {
    if (!bot_seen) return;
    const int room = MAG_ROOM_BASE - Here();
    if (room != bot_look.room) bot_look.room = room, BotSee(BOT_SEE_ROOM, BotRoomId(room));
    if (mag_cinema.asset && mag_cinema.asset != bot_look.cinema)
        BotSee(BOT_SEE_CINEMA, mag_project.entries[mag_cinema.asset - 1].id);
    bot_look.cinema = mag_cinema.asset;
    const int top = mag_screen.count ? mag_screen.asset[mag_screen.count - 1] + 1 : 0; // icerik sirasi + 1
    if (top && top != bot_look.screen) BotSee(BOT_SEE_SCREEN, mag_project.entries[top - 1].id);
    bot_look.screen = top;
    if (step % 15) return;
    for (int i = 0; i < mag_project.flag_count; ++i)
        if (!bot_look.flag[i] && MagFlag(i)) bot_look.flag[i] = true, BotSee(BOT_SEE_FLAG, mag_project.flags[i]);
    for (int i = 0, n = mag_item_count; i < n && i < MAG_ITEM_MAX_KINDS; ++i)
        if (!bot_look.item[i] && ItemCount(i) > 0) bot_look.item[i] = true, BotSee(BOT_SEE_ITEM, BotAssetId(MAG_CONTENT_ITEM, i));
    for (int i = 0; i < MN_QUESTS; ++i) {
        if (!mag_narrative_def.quests[i].defined) continue;
        const int now = Quest(i);
        if (now == bot_look.quest[i]) continue;
        bot_look.quest[i] = now;
        if (now >= 1 && now <= 3) BotSee(BOT_SEE_QUEST + now - 1, mag_narrative_def.quests[i].key);
    }
}
// En iyi rota: oyuncunun yolu (15 adimda bir nokta).
enum { BOT_ROUTE_LIMIT = 8192 };
typedef struct {
    short room, x, y;
} BotPoint;
static BotPoint bot_route[BOT_ROUTE_LIMIT];
static int bot_route_count;
static void BotRouteStep(int step) {
    if (step % 15 || bot_route_count == BOT_ROUTE_LIMIT || !mag_player.active) return;
    bot_route[bot_route_count++] = (BotPoint){(short)(MAG_ROOM_BASE - Here()), (short)(mag_player.x + mag_player.width * 0.5f),
                                              (short)(mag_player.y + mag_player.height)};
}
