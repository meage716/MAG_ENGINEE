// Bot kisilikleri (Eksikler 13, 28.5): bot_core.c'nin karisik botu (BOT_MIXED) duvara takila takila gezer; buradakiler oyunun
// engellerini bilir, hedefe yol bularak gider, atilmayla alcak engeli ve cukuru gecer, dusmana nisan alir, yetenek kullanir.
//   kesifci (explorer)     girilmemis odalara ve gorulmemis yerlere gider        hizli (runner)   hep kosar, hedefin yolundan gider,
//   tamamlayici (completer) odadaki her seyi bir kez kullanir, secilmemis cevabi                  konusmalari gecer
//                          secer                                                 dovuscu (fighter) dusman arar
//   kaotik (chaos)         rastgele tus, tik ve yon: menuler, art arda basma, ters sira
// Kurallar: ayni tohum + ayni kisilik ayni girdiyi uretir (yalniz oyunun durumuna ve tohuma bakilir, saate bakilmaz).
// Yol bulma 8 piksellik kafeste enine arama (oda buyurse hucre iki katina cikar); atlanan araliklar atilma mesafesiyle sinirli.
enum { BOT_MIXED, BOT_EXPLORER, BOT_COMPLETER, BOT_RUNNER, BOT_FIGHTER, BOT_CHAOS, BOT_STYLES };
static const char* const bot_style_names[BOT_STYLES] = {"mixed", "explorer", "completer", "runner", "fighter", "chaos"};
static int bot_style; // denemenin kisiligi
// Uc durum (bot_edges.c): denemenin kodu = kisilik | uc << 4; dosyada "explorer" ya da "explorer+weak".
enum {
    BOT_EDGE_NONE,
    BOT_EDGE_WEAK,
    BOT_EDGE_EMPTY,
    BOT_EDGE_FULL,
    BOT_EDGE_FLAGS,
    BOT_EDGE_RANDOM,
    BOT_EDGE_JUMP,
    BOT_EDGE_SAVE,
    BOT_EDGES
};
static const char* const bot_edge_names[BOT_EDGES] = {"", "weak", "empty", "full", "flags", "random", "jump", "save"};
static int bot_edge;
// Oyuncunun kendi basina varabilecegi hal mi? Dolu canta, acik bayraklar, rastgele deger ve oda degildir: kapsama ve rota sayilmaz.
static bool BotEdgeNatural(void) {
    return bot_edge == BOT_EDGE_NONE || bot_edge == BOT_EDGE_WEAK || bot_edge == BOT_EDGE_EMPTY || bot_edge == BOT_EDGE_SAVE;
}
static bool BotCodeOk(int code) {
    return code >= 0 && (code & 15) < BOT_STYLES && (code >> 4) < BOT_EDGES;
}
static void BotStyleSet(int code) {
    bot_style = BotCodeOk(code) ? code & 15 : BOT_MIXED;
    bot_edge = BotCodeOk(code) ? code >> 4 : BOT_EDGE_NONE;
}
static int BotStyleCode(void) {
    return bot_style | bot_edge << 4;
}
static const char* BotStyleWord(int code) { // kisa omurlu
    static char out[4][24];
    static int turn;
    char* s = out[turn++ & 3];
    if (!BotCodeOk(code)) return bot_style_names[BOT_MIXED];
    snprintf(s, 24, "%s%s%s", bot_style_names[code & 15], code >> 4 ? "+" : "", bot_edge_names[code >> 4]);
    return s;
}
static int BotStyleByName(const char* name) { // kod; bilinmiyorsa -1
    const char* plus = strchr(name, '+');
    const size_t n = plus ? (size_t)(plus - name) : strlen(name);
    int edge = plus ? -1 : 0;
    for (int i = 1; plus && i < BOT_EDGES; ++i)
        if (!strcmp(plus + 1, bot_edge_names[i])) edge = i;
    for (int i = 0; i < BOT_STYLES && edge >= 0; ++i)
        if (strlen(bot_style_names[i]) == n && !strncmp(name, bot_style_names[i], n)) return i | edge << 4;
    return -1;
}
// --- Yol bulma ---------------------------------------------------------------------------------------------------------
enum { BOT_NAV_W = 160, BOT_NAV_H = 120, BOT_NAV_CELLS = BOT_NAV_W * BOT_NAV_H };
static struct {
    int cell, w, h, start, reached, path_count, path_at;
    unsigned char open[BOT_NAV_CELLS], hop[BOT_NAV_CELLS]; // open: 0 dolu, 1 yurunur, 2 yalniz atilmayla; hop: atilarak gelindi
    int from[BOT_NAV_CELLS], dist[BOT_NAV_CELLS], queue[BOT_NAV_CELLS], path[BOT_NAV_CELLS];
} bot_nav;
static f32 BotCellX(int c) {
    return ((f32)(c % bot_nav.w) + 0.5f) * (f32)bot_nav.cell;
}
static f32 BotCellY(int c) {
    return ((f32)(c / bot_nav.w) + 0.5f) * (f32)bot_nav.cell;
}
static f32 BotFeetX(void) {
    return mag_player.x + mag_player.width * 0.5f;
}
static f32 BotFeetY(void) {
    return mag_player.y + mag_player.height;
}
static int BotCellAt(f32 x, f32 y) {
    int cx = (int)(x / (f32)bot_nav.cell), cy = (int)(y / (f32)bot_nav.cell);
    cx = cx < 0 ? 0 : cx >= bot_nav.w ? bot_nav.w - 1 : cx;
    cy = cy < 0 ? 0 : cy >= bot_nav.h ? bot_nav.h - 1 : cy;
    return cy * bot_nav.w + cx;
}
// Ayaklarinin ortasi hucre ortasinda duran oyuncunun ayak kutusuyla cakisan alan: kutunun icine dusen hucreler.
static void BotNavMark(f32 x, f32 y, f32 w, f32 d, int value) {
    const f32 half = mag_player.width * 0.5f - 0.25f, foot = mag_player.height * 0.2f - 0.25f, cell = (f32)bot_nav.cell;
    int x0 = (int)ceilf((x - half) / cell - 0.5f), x1 = (int)floorf((x + w + half) / cell - 0.5f),
        y0 = (int)ceilf(y / cell - 0.5f), y1 = (int)floorf((y + d + foot) / cell - 0.5f);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    for (int cy = y0; cy <= y1 && cy < bot_nav.h; ++cy)
        for (int cx = x0; cx <= x1 && cx < bot_nav.w; ++cx) {
            unsigned char* o = &bot_nav.open[cy * bot_nav.w + cx];
            if (value < *o || (value == 2 && *o == 1)) *o = (unsigned char)value;
        }
}
static int BotDashCells(void) { // atilmanin gecebilecegi aralik (hucre); atilma yoksa 0
    if (!mag_combat_enabled || mag_health <= 0 || mag_melee.dash_locked) return 0;
    const MagAnimSet* set = MagMeleeSet();
    const f32 reach = set && set->dash.defined ? (f32)set->dash.distance : 600.0f * 0.18f;
    return (int)(reach * MagBodyScale() * 0.9f / (f32)bot_nav.cell) - 1;
}
static void BotNavBuild(void) {
    int cell = 8;
    while (mag_world_w > cell * BOT_NAV_W || mag_world_h > cell * BOT_NAV_H) cell *= 2;
    bot_nav.cell = cell;
    bot_nav.w = (mag_world_w + cell - 1) / cell, bot_nav.h = (mag_world_h + cell - 1) / cell;
    if (bot_nav.w < 1) bot_nav.w = 1;
    if (bot_nav.h < 1) bot_nav.h = 1;
    bot_nav.path_count = bot_nav.path_at = 0;
    const int n = bot_nav.w * bot_nav.h;
    const f32 pw = mag_player.width, foot = mag_player.height * 0.2f;
    for (int c = 0; c < n; ++c) {
        const f32 x = BotCellX(c) - pw * 0.5f + 0.25f, y = BotCellY(c) - foot + 0.25f, w = pw - 0.5f, d = foot - 0.5f;
        bot_nav.from[c] = -1, bot_nav.dist[c] = -1, bot_nav.hop[c] = 0;
        if (x < mag_wall || x + w > (f32)mag_world_w - mag_wall || BotCellY(c) - mag_player.height < mag_wall_top ||
            BotCellY(c) > (f32)mag_world_h - mag_wall_bottom || MagTilesRect(x, y, w, d, MAG_BLOCK_AIR) ||
            MagPartitionRect(x, y, w, d, MAG_BLOCK_AIR))
            bot_nav.open[c] = 0;
        else
            bot_nav.open[c] =
                MagTilesRect(x, y, w, d, MAG_TILE_LOW | MAG_TILE_PIT) || MagPartitionRect(x, y, w, d, MAG_TILE_LOW) ? 2 : 1;
    }
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagProp* p = &mag_props[i];
        if (!MagBlocksGroup(i, GROUP_ACTOR) || p->w <= 0 || p->d <= 0) continue;
        const int body = MagBodyIndex(mag_objects[i].handle);
        if (body >= 0 && !mag_bodies[body].fixed) continue; // itilir
        BotNavMark(p->x, p->y, p->w, p->d, mag_objects[i].low ? 2 : 0);
    }
    for (int i = 0; i < mag_pit_count; ++i) {
        const int id = MagObjectIndex(mag_pits[i].object);
        if (id >= 0) BotNavMark(mag_props[id].x, mag_props[id].y, mag_props[id].w, mag_props[id].d, 2);
    }
}
// Oyuncunun yerinden her ulasilabilir hucreye uzaklik. queue: ulasma sirasi (rastgele ulasilabilir nokta buradan secilir).
static void BotNavFlood(void) {
    static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    BotNavBuild();
    const int hop = BotDashCells();
    int head = 0, tail = 0;
    bot_nav.start = BotCellAt(BotFeetX(), BotFeetY());
    bot_nav.dist[bot_nav.start] = 0;
    bot_nav.queue[tail++] = bot_nav.start;
    if (bot_nav.open[bot_nav.start] != 1) // hucre ortasi engelde kaldi: en yakin acik komsular da baslangic
        for (int ry = -2; ry <= 2; ++ry)
            for (int rx = -2; rx <= 2; ++rx) {
                const int cx = bot_nav.start % bot_nav.w + rx, cy = bot_nav.start / bot_nav.w + ry;
                if (cx < 0 || cy < 0 || cx >= bot_nav.w || cy >= bot_nav.h) continue;
                const int c = cy * bot_nav.w + cx;
                if (bot_nav.open[c] == 1 && bot_nav.dist[c] < 0)
                    bot_nav.dist[c] = 1, bot_nav.from[c] = bot_nav.start, bot_nav.queue[tail++] = c;
            }
    while (head < tail) {
        const int c = bot_nav.queue[head++], cx = c % bot_nav.w, cy = c / bot_nav.w;
        for (int k = 0; k < 8; ++k) {
            int x = cx + dx[k], y = cy + dy[k];
            if (x < 0 || y < 0 || x >= bot_nav.w || y >= bot_nav.h) continue;
            int next = y * bot_nav.w + x;
            if (k >= 4 && (bot_nav.open[cy * bot_nav.w + x] != 1 || bot_nav.open[y * bot_nav.w + cx] != 1))
                continue; // kose kesmez
            bool jump = false;
            if (k < 4 && bot_nav.open[next] == 2 && hop > 0) { // alcak engel ya da cukur: arkasindaki acik hucreye atil
                int run = 1;
                while (run <= hop && x >= 0 && y >= 0 && x < bot_nav.w && y < bot_nav.h && bot_nav.open[y * bot_nav.w + x] == 2)
                    x += dx[k], y += dy[k], ++run;
                if (run > hop || x < 0 || y < 0 || x >= bot_nav.w || y >= bot_nav.h) continue;
                next = y * bot_nav.w + x;
                jump = true;
            }
            if (bot_nav.open[next] != 1 || bot_nav.dist[next] >= 0) continue;
            bot_nav.dist[next] = bot_nav.dist[c] + 1;
            bot_nav.from[next] = c;
            bot_nav.hop[next] = jump;
            bot_nav.queue[tail++] = next;
        }
    }
    bot_nav.reached = tail;
}
static bool BotNavPath(int goal) { // akis haritasindan yol: path[0] baslangictan sonraki ilk hucre
    if (goal < 0 || bot_nav.dist[goal] < 0) return false;
    int n = 0;
    for (int c = goal; c != bot_nav.start && c >= 0 && n < BOT_NAV_CELLS; c = bot_nav.from[c]) bot_nav.path[n++] = c;
    for (int i = 0; i < n / 2; ++i) {
        const int t = bot_nav.path[i];
        bot_nav.path[i] = bot_nav.path[n - 1 - i], bot_nav.path[n - 1 - i] = t;
    }
    bot_nav.path_count = n;
    bot_nav.path_at = 0;
    return true;
}
// Kutunun range yakinindaki (range 0: icindeki) en yakin ulasilir hucre. Donus -1: ulasilamiyor.
static int BotNavNear(const MagProp* p, f32 range) {
    int best = -1;
    const f32 cell = (f32)bot_nav.cell;
    int x0 = (int)((p->x - range) / cell), x1 = (int)((p->x + p->w + range) / cell), y0 = (int)((p->y - range) / cell),
        y1 = (int)((p->y + p->d + range) / cell);
    for (int cy = y0 < 0 ? 0 : y0; cy <= y1 && cy < bot_nav.h; ++cy)
        for (int cx = x0 < 0 ? 0 : x0; cx <= x1 && cx < bot_nav.w; ++cx) {
            const int c = cy * bot_nav.w + cx;
            if (bot_nav.dist[c] < 0 || (best >= 0 && bot_nav.dist[c] >= bot_nav.dist[best])) continue;
            const f32 x = BotCellX(c), y = BotCellY(c), gx = x - Clamp(x, p->x, p->x + p->w),
                      gy = y - Clamp(y, p->y, p->y + p->d);
            if (gx * gx + gy * gy <= range * range + 0.01f) best = c;
        }
    return best;
}
// --- Hedef -------------------------------------------------------------------------------------------------------------
// bot_goal: screens.c kosulu ("ROOM.room.cati", "GAME.son&ITEM.item.mum>=2"); tutunca deneme biter (BotResult.goal_step).
static char bot_goal[64];
static int bot_goal_room = -1; // kosuldaki oda: hizli ve kesifci bot kapilari oraya gore secer
static int bot_goal_far[MAG_CONTENT_LIMIT]; // odadan hedef odaya kapi sayisi (-1: yol yok)
static bool BotGoalSet(const char* goal) {
    bot_goal[0] = 0;
    bot_goal_room = -1;
    if (!goal || !goal[0]) return true;
    if (strlen(goal) >= sizeof(bot_goal) || !MagScreenCond(goal, NULL)) return false;
    strcpy_s(bot_goal, sizeof(bot_goal), goal);
    for (const char* p = goal; p && bot_goal_room < 0; p = strchr(p, '&') ? strchr(p, '&') + 1 : NULL)
        if (!strncmp(p, "ROOM.", 5) || !strncmp(p, "VISITED.", 8)) {
            char id[64];
            const char* name = strchr(p, '.') + 1;
            strncpy_s(id, sizeof(id), name, strcspn(name, "&=!<>"));
            bot_goal_room = MagContentOrdinal(id, MAG_CONTENT_ROOM);
        }
    static char text[MAG_ROOM_TEXT_BYTES];
    static short door_from[4096], door_to[4096];
    int doors = 0, rooms = 0;
    for (int a = 0; a < mag_project.count && bot_goal_room >= 0; ++a) { // odalarin kapilari oda dosyalarindan
        if (mag_project.entries[a].type != MAG_CONTENT_ROOM) continue;
        const int from = rooms++;
        if (!MagReadRoomText(mag_project.entries[a].file, text, sizeof(text))) continue;
        for (const char* p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
            char side[16], offset[24], room[72];
            if (sscanf_s(p, "door %15s %23s %71s", side, (unsigned)sizeof(side), offset, (unsigned)sizeof(offset), room,
                         (unsigned)sizeof(room)) != 3 ||
                room[0] != '@' || doors == 4096)
                continue;
            const int to = MagContentOrdinal(room + 1, MAG_CONTENT_ROOM);
            if (to >= 0) door_from[doors] = (short)from, door_to[doors++] = (short)to;
        }
    }
    for (int i = 0; i < MAG_CONTENT_LIMIT; ++i) bot_goal_far[i] = -1;
    if (bot_goal_room >= 0) bot_goal_far[bot_goal_room] = 0;
    for (bool more = bot_goal_room >= 0; more;) {
        more = false;
        for (int i = 0; i < doors; ++i) {
            const int there = bot_goal_far[door_to[i]];
            if (there >= 0 && (bot_goal_far[door_from[i]] < 0 || bot_goal_far[door_from[i]] > there + 1))
                bot_goal_far[door_from[i]] = there + 1, more = true;
        }
    }
    return true;
}
static bool BotGoalMet(void) {
    bool value = false;
    return bot_goal[0] && MagScreenCond(bot_goal, &value) && value;
}
// --- Karar -------------------------------------------------------------------------------------------------------------
enum { BOT_MEMORY = 1024 };
typedef struct {
    u32 key[BOT_MEMORY]; // oda + nesne ya da ekran + dugme: deneme boyunca kac kez kullanildi
    unsigned char hits[BOT_MEMORY];
    bool rooms[MAG_CONTENT_LIMIT];
    int target, handle, goal_cell, wait, hold, replan, still, fails, wander, pick, pick_node, aim, dir, dash_try, hurry;
    bool use, run;
    f32 last_x, last_y;
} BotMind;
static BotMind bot_mind;
static unsigned char* BotMemory(u32 a, u32 b) {
    u32 h = (2166136261u ^ a) * 16777619u;
    h = (h ^ b) * 16777619u;
    h ^= h >> 15;
    if (!h) h = 1;
    for (int i = 0; i < BOT_MEMORY; ++i) {
        const int k = (int)((h + (u32)i) % BOT_MEMORY);
        if (!bot_mind.key[k]) bot_mind.key[k] = h;
        if (bot_mind.key[k] == h) return &bot_mind.hits[k];
    }
    static unsigned char full;
    full = 9;
    return &full;
}
static int BotOrdinal(int room) {
    const int k = MAG_ROOM_BASE - room;
    return k >= 0 && k < MAG_CONTENT_LIMIT ? k : -1;
}
static unsigned char* BotUsedAt(int prop) {
    return BotMemory((u32)(BotOrdinal(Here()) + 7), (u32)prop + 1000u);
}
static void BotHold(GameInput* in, int key) {
    if (key == KEY_MOUSE_LEFT) in->mouse_left.is_down = true;
    if (key >= 0 && key < KEY_COUNT) in->keys[key].is_down = true;
}
static void BotPress(GameInput* in, int key) {
    BotHold(in, key);
    if (key == KEY_MOUSE_LEFT) in->mouse_left.pressed = true;
    if (key >= 0 && key < KEY_COUNT) in->keys[key].pressed = true;
}
static int BotKey(int action) {
    return BoundKey(action);
} // oyunun eslemesi (oyuncu tuslari degistirmis olabilir)
static void BotMouse(GameInput* in, f32 x, f32 y) { // ekran pikseli
    in->mouse_inside = in->mouse_press_inside = true;
    in->mouse_x = in->mouse_press_x = Clamp(x, 0, (f32)bot_view_w - 1);
    in->mouse_y = in->mouse_press_y = Clamp(y, 0, (f32)bot_view_h - 1);
}
static void BotSteer(GameInput* in, f32 dx, f32 dy, f32 dead) {
    if (dx > dead)
        BotHold(in, BotKey(INPUT_RIGHT));
    else if (dx < -dead)
        BotHold(in, BotKey(INPUT_LEFT));
    if (dy > dead)
        BotHold(in, BotKey(INPUT_DOWN));
    else if (dy < -dead)
        BotHold(in, BotKey(INPUT_UP));
}
static bool BotRoll(BotRng* r, int n) {
    return BotRange(r, n) == 0;
}
// Odadaki secenekler agirlikli secilir: kisiligin sevdigi tur, kullanilmamis olan ve yakin olan one gecer.
static void BotDecide(BotRng* r) {
    BotMind* m = &bot_mind;
    BotNavFlood();
    m->target = -1, m->handle = 0, m->use = false, m->goal_cell = -1;
    m->replan = 240, m->still = 0;
    static int index[MAG_PROP_MAX + 1], cell[MAG_PROP_MAX + 1], weight[MAG_PROP_MAX + 1];
    int n = 0, total = 0;
    const int here = BotOrdinal(Here()), style = bot_style;
    const f32 range = mag_use_range * MagBodyScale() * 0.85f;
    for (int i = 0; i < mag_prop_count && n < MAG_PROP_MAX; ++i) {
        if (!mag_objects[i].active || mag_objects[i].hidden) continue;
        const bool door = mag_doors[i].active, area = mag_objects[i].trigger, use = !area && MagHasUse(mag_objects[i].handle);
        if (!door && !use && !area) continue;
        const int near_cell = BotNavNear(&mag_props[i], area ? 0 : range);
        if (near_cell < 0) continue; // ulasilamiyor
        const int used = *BotUsedAt(i), to = door && mag_doors[i].room ? BotOrdinal(mag_doors[i].room) : -1;
        f32 w;
        if (door) {
            const bool fresh = to >= 0 && !m->rooms[to], locked = MagDoorShut(i, false);
            w = style == BOT_EXPLORER    ? (fresh ? 40.0f : 5.0f)
                : style == BOT_COMPLETER ? (fresh ? 8.0f : 3.0f)
                : style == BOT_RUNNER    ? (fresh ? 14.0f : 2.0f)
                                         : (fresh ? 16.0f : 6.0f);
            if (bot_goal_room >= 0 && to >= 0 && here >= 0 && bot_goal_far[to] >= 0 &&
                (bot_goal_far[here] < 0 || bot_goal_far[to] < bot_goal_far[here]))
                w *= style == BOT_RUNNER ? 12.0f : 3.0f; // hedefe yaklastiran kapi
            if (locked) w = used ? 0.5f : 4.0f; // bir kez dener, sonra anahtar arar
        } else
            w = (style == BOT_COMPLETER ? 60.0f
                 : style == BOT_RUNNER  ? 14.0f
                                        : 12.0f) *
                (area ? 0.5f : 1.0f) / (f32)(1 + (style == BOT_COMPLETER ? 12 : 4) * used);
        w *= 1.0f + (style == BOT_RUNNER ? 6.0f : 2.0f) * 12.0f / (12.0f + (f32)bot_nav.dist[near_cell]);
        index[n] = i, cell[n] = near_cell, weight[n] = (int)(w * 16.0f) + 1;
        total += weight[n++];
    }
    { // rastgele ulasilabilir nokta: gizli tetikler, bos koseler
        const int w = style == BOT_EXPLORER ? 160 : style == BOT_RUNNER || style == BOT_COMPLETER ? 8 : 64;
        index[n] = -1, cell[n] = bot_nav.queue[BotRange(r, bot_nav.reached)], weight[n] = w;
        total += weight[n++];
    }
    int pick = BotRange(r, total), k = 0;
    while (k < n - 1 && pick >= weight[k]) pick -= weight[k++];
    m->target = index[k];
    m->handle = index[k] >= 0 ? mag_objects[index[k]].handle : 0;
    m->use = index[k] >= 0 && !mag_objects[index[k]].trigger;
    m->goal_cell = cell[k];
    m->run = style == BOT_RUNNER || BotRoll(r, 3);
    if (!BotNavPath(m->goal_cell)) m->goal_cell = -1;
    m->replan = 120 + bot_nav.path_count * 6;
}
// Yolda ilerler. Donus: vardi.
static bool BotFollow(GameInput* in) {
    BotMind* m = &bot_mind;
    const f32 x = BotFeetX(), y = BotFeetY(), cell = (f32)bot_nav.cell;
    while (bot_nav.path_at < bot_nav.path_count) {
        const int c = bot_nav.path[bot_nav.path_at];
        const f32 dx = BotCellX(c) - x, dy = BotCellY(c) - y;
        if (fabsf(dx) <= cell * 0.6f && fabsf(dy) <= cell * 0.6f) {
            ++bot_nav.path_at;
            m->dash_try = 0;
            continue;
        }
        if (bot_nav.hop[c] && mag_dodge_time <= 0) { // atilma: yone bas ve atil
            if (fabsf(dx) >= fabsf(dy))
                BotSteer(in, dx, 0, 1);
            else
                BotSteer(in, 0, dy, 1);
            if (mag_melee.dash_cool <= 0 && mag_dodge_cooldown <= 0) {
                BotPress(in, (int)mag_dodge_button);
                if (++m->dash_try > 4) bot_nav.path_count = 0, m->fails += 2; // gecemiyor: baska hedef
            }
            return false;
        }
        BotSteer(in, dx, dy, cell * 0.3f);
        return false;
    }
    return true;
}
static void BotChaosInput(BotRng* r, GameInput* in) {
    BotMind* m = &bot_mind;
    static const int keys[] = {KEY_E,    KEY_SPACE, KEY_ESCAPE, KEY_TAB,   KEY_ENTER, KEY_I, KEY_M, KEY_Q, KEY_1, KEY_2,
                               KEY_3,    KEY_4,     KEY_5,      KEY_E,     KEY_P,     KEY_J, KEY_L, KEY_C, KEY_B, KEY_UP,
                               KEY_DOWN, KEY_LEFT,  KEY_RIGHT,  KEY_SPACE, KEY_E,     KEY_H, KEY_X, KEY_Z};
    if (--m->hold <= 0) m->hold = 4 + BotRange(r, 50), m->dir = BotRange(r, 9), m->run = BotRoll(r, 2);
    if (m->dir < 8) BotSteer(in, (f32)(m->dir % 3 - 1), (f32)(m->dir / 3 - 1), 0.5f);
    if (m->run) BotHold(in, BotKey(INPUT_RUN));
    if (BotRoll(r, 7)) BotPress(in, keys[BotRange(r, (int)(sizeof(keys) / sizeof(keys[0])))]);
    if (BotRoll(r, 40)) // iki tus birden
        BotPress(in, keys[BotRange(r, (int)(sizeof(keys) / sizeof(keys[0])))]);
    if (BotRoll(r, 14)) {
        BotPress(in, KEY_MOUSE_LEFT);
        BotMouse(in, (f32)BotRange(r, bot_view_w), (f32)BotRange(r, bot_view_h));
    }
}
static void BotTalkInput(BotRng* r, GameInput* in) {
    BotMind* m = &bot_mind;
    const int pace = bot_style == BOT_RUNNER ? 3 : bot_style == BOT_FIGHTER ? 6 : 10;
    if (MiniActive() && !Talking()) {
        ButtonState* keys[] = {&in->up, &in->down, &in->left, &in->right, &in->w, &in->a, &in->s, &in->d};
        ButtonState* k = keys[BotRange(r, 8)];
        k->is_down = true;
        if (BotRoll(r, 5)) k->pressed = true;
        if (BotRoll(r, 10))
            BotPress(in, KEY_E);
        else if (BotRoll(r, 10))
            BotPress(in, KEY_SPACE);
        if (BotRoll(r, 12)) BotPress(in, KEY_1 + BotRange(r, 4));
        return;
    }
    const int n = TalkWaiting() ? ChoiceCount() : 0;
    if (n > 0 && MagPresentDone()) {
        if (m->pick_node != mag_narrative.node || m->pick < 0 || m->pick >= n) { // hangi cevap: once hic secilmemis
            int list[16], count = 0;
            m->pick_node = mag_narrative.node;
            for (int pass = bot_style == BOT_COMPLETER ? 0 : 1; pass < 2 && !count; ++pass)
                for (int i = 0; i < n && count < 16; ++i) {
                    const char* key = ChoiceAt(i);
                    const int c = MnCurrentChoice(key);
                    if (c >= 0 && ChoiceAvailable(key) && (pass || !mag_narrative.used[c])) list[count++] = i;
                }
            m->pick = count ? list[BotRange(r, count)] : 0;
        }
        if (!BotRoll(r, pace)) return;
        if (mag_narrative.focus != m->pick)
            BotPress(in, KEY_DOWN);
        else
            BotPress(in, KEY_E), m->pick = -1;
        return;
    }
    if (BotRoll(r, pace)) BotPress(in, KEY_E);
}
static void BotModalInput(BotRng* r, GameInput* in) {
    const MagScreenDef* d = MagScreenTop();
    const int pace = bot_style == BOT_RUNNER ? 8 : 16;
    if (!BotRoll(r, pace)) return;
    if (mag_screen.confirm) {
        BotPress(in, BotRoll(r, 3) ? KEY_ENTER : KEY_LEFT); // Enter: seciliyi onaylar
        return;
    }
    int item[64], weight[64], n = 0, total = 0;
    mag_screen_level = mag_screen.count - 1;
    for (int i = 0; d && i < d->count && n < 64; ++i) {
        if ((d->item[i].kind != SC_BUTTON && d->item[i].kind != SC_CHOICE) || !MagScreenSeen(d, i, MagScreenPage()) ||
            !MagScreenLive(d, i))
            continue;
        const char* action = d->item[i].action;
        const bool leave = !strcmp(action, "quit") || !strcmp(action, "restart");
        item[n] = i;
        weight[n] = leave ? 1 : 1 + 40 / (1 + 3 * *BotMemory((u32)mag_screen.asset[mag_screen.count - 1] + 50000u, (u32)i));
        total += weight[n++];
    }
    mag_screen_level = -1;
    if (!n || BotRoll(r, 6)) { // okuyucu, dugmesiz ekran ya da ara sira geri
        BotPress(in, BotRoll(r, 3) ? KEY_ESCAPE : KEY_E);
        return;
    }
    int pick = BotRange(r, total), k = 0;
    while (k < n - 1 && pick >= weight[k]) pick -= weight[k++];
    unsigned char* hits = BotMemory((u32)mag_screen.asset[mag_screen.count - 1] + 50000u, (u32)item[k]);
    if (*hits < 200) ++*hits;
    const MagScreenRect box = MagScreenBox(d, item[k], MagScreenView(d, (f32)bot_view_w, (f32)bot_view_h));
    BotPress(in, KEY_MOUSE_LEFT);
    BotMouse(in, box.x + box.w * 0.5f, box.y + box.h * 0.5f);
}
static f32 BotReach(void) { // oyuncunun vurus menzili (ayaktan)
    const MagAnimSet* set = MagMeleeSet();
    if (set && set->combo_count)
        return MagComboReach(set, &set->combo[0], mag_player_pose.direction, MagBodyScale()) * MagReachFactor(PLAYER);
    return mag_weapon_specs[mag_weapon].reach * MagBodyScale() * MagReachFactor(PLAYER);
}
static void BotAbilities(BotRng* r, GameInput* in, int rate) {
    if (!mag_project.ability_count || !BotRoll(r, rate)) return;
    const int first = BotRange(r, mag_project.ability_count);
    for (int k = 0; k < mag_project.ability_count; ++k) {
        const int a = (first + k) % mag_project.ability_count;
        const int bound = mag_widgets.bindings[MAG_ABILITY_SLOT + a], key = bound >= 0 ? bound : mag_project.abilities[a].key;
        if (key < 0 || AbilityCharges(a) < 1) continue;
        BotPress(in, key);
        return;
    }
}
// Dusman yakinsa savasir. Donus: hareketi de belirledi.
static bool BotFight(BotRng* r, GameInput* in) {
    BotMind* m = &bot_mind;
    if (!mag_combat_enabled || mag_health <= 0) return false;
    const f32 x = BotFeetX(), y = BotFeetY(), reach = BotReach();
    int enemy = -1;
    f32 best = bot_style == BOT_FIGHTER ? 2000.0f : fmaxf(reach * 1.5f, 160.0f);
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagEnemy* e = &mag_enemies[i];
        if (!mag_objects[i].active || mag_objects[i].hidden || !e->defined || e->life <= 0 || e->surrendered) continue;
        const f32 to_x = mag_props[i].x + mag_props[i].w * 0.5f - x, to_y = mag_props[i].y + mag_props[i].d * 0.5f - y,
                  d = sqrtf(to_x * to_x + to_y * to_y);
        if (d < best) best = d, enemy = i;
    }
    if (enemy < 0) return false;
    const MagProp* p = &mag_props[enemy];
    const f32 to_x = p->x + p->w * 0.5f, to_y = p->y + p->d * 0.5f, dx = to_x - x, dy = to_y - y, zoom = MagCameraZoom();
    BotMouse(in, (to_x - MagRenderCameraX()) * zoom, (to_y - p->height * 0.4f - MagRenderCameraY()) * zoom); // hep dusmana bakar
    const f32 danger = MagEnemyReach(enemy) + 24;
    if (mag_enemies[enemy].windup > 0 && best < danger && mag_dodge_time <= 0 && BotRoll(r, 4)) { // vurus geliyor: uzaga atil
        BotSteer(in, -dx, -dy, 4);
        BotPress(in, (int)mag_dodge_button);
        return true;
    }
    BotAbilities(r, in, bot_style == BOT_FIGHTER ? 30 : 90);
    if (best < reach + p->w * 0.4f) {
        if (BotRoll(r, 6)) BotPress(in, (int)mag_attack_button);
        if (bot_style == BOT_FIGHTER) return true;
        return false;
    }
    if (bot_style != BOT_FIGHTER) return false;
    if (--m->aim <= 0 || bot_nav.path_at >= bot_nav.path_count) { // dusmana yol; arada yenilenir
        m->aim = 30, m->target = -1, m->goal_cell = -1;
        BotNavFlood();
        const int c = BotNavNear(p, reach * 0.8f);
        if (c < 0 || !BotNavPath(c)) return false; // ulasilamiyor: gezmeye devam
    }
    (void)BotFollow(in);
    if (m->hurry) BotHold(in, BotKey(INPUT_RUN));
    return true;
}
static void BotMindReset(void) {
    memset(&bot_mind, 0, sizeof(bot_mind));
    bot_mind.target = -1, bot_mind.goal_cell = -1, bot_mind.pick = -1, bot_mind.pick_node = -1;
    bot_nav.path_count = bot_nav.path_at = 0;
}
static GameInput BotStyleInput(BotRng* r) {
    GameInput in = {0};
    BotMind* m = &bot_mind;
    const int here = BotOrdinal(Here());
    if (here >= 0 && !m->rooms[here]) m->rooms[here] = true;
    if (bot_style == BOT_CHAOS) {
        BotChaosInput(r, &in);
        return in;
    }
    if (Talking() || MiniActive()) {
        BotTalkInput(r, &in);
        m->wait = 0;
        return in;
    }
    if (UIHasFocus()) {
        BotModalInput(r, &in);
        return in;
    }
    if (mag_dialog[0] && BotRoll(r, bot_style == BOT_RUNNER ? 4 : 14)) BotPress(&in, KEY_E); // Say kutusunu gec
    if (mag_cinema.asset && bot_style == BOT_RUNNER && BotRoll(r, 30)) BotPress(&in, KEY_ESCAPE); // ara sahneyi atla
    if (MagTransitioning() || !mag_player.active || mag_cinema.asset || mag_cutscene || (mag_combat_enabled && mag_health <= 0)) {
        m->target = m->goal_cell = -1; // yurunemez: bekle (olum ekrani, gecis, ara sahne)
        if (BotRoll(r, 40)) BotPress(&in, BotRoll(r, 2) ? KEY_E : KEY_ENTER);
        return in;
    }
    // Ilerleyemiyor: hedefi birak; ust uste olursa kisa sure rastgele yon.
    const bool moved = fabsf(mag_player.x - m->last_x) + fabsf(mag_player.y - m->last_y) > 0.5f;
    m->last_x = mag_player.x, m->last_y = mag_player.y;
    m->still = moved ? 0 : m->still + 1;
    if (m->wander > 0) {
        --m->wander;
        BotSteer(&in, (f32)(m->dir % 3 - 1), (f32)(m->dir / 3 - 1), 0.5f);
        return in;
    }
    if (m->still > 24 && m->wait <= 0) {
        m->still = 0, m->goal_cell = -1;
        if (++m->fails >= 2) m->fails = 0, m->wander = 20 + BotRange(r, 40), m->dir = BotRange(r, 9);
        return in;
    }
    if (moved) m->fails = 0;
    m->hurry = bot_style == BOT_RUNNER || m->run;
    if (BotFight(r, &in)) return in;
    BotAbilities(r, &in, 600);
    if (m->wait > 0) { // kullandiktan sonra kisa bekleme (animasyon, olay)
        --m->wait;
        return in;
    }
    if (m->goal_cell < 0 || --m->replan <= 0 ||
        (m->target >= 0 &&
         (m->target >= mag_prop_count || mag_objects[m->target].handle != m->handle || mag_objects[m->target].hidden)))
        BotDecide(r);
    if (m->goal_cell < 0) return in;
    if (BotFollow(&in)) {
        if (m->target >= 0) {
            unsigned char* used = BotUsedAt(m->target);
            if (*used < 200) ++*used;
            if (m->use) {
                memset(&in, 0, sizeof(in));
                BotPress(&in, BotKey(INPUT_USE));
                m->wait = bot_style == BOT_RUNNER ? 4 : 16;
            }
        }
        m->goal_cell = -1;
    } else if (m->hurry)
        BotHold(&in, BotKey(INPUT_RUN));
    return in;
}
