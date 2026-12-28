// Rastgele oynayan botlar (Asama 18.3): tohumlu, ekransiz, oyunun gercek koduyla. Bot oyun durumunu okuyarak hedef secer
// (kapilar, kullanilabilir nesneler, alanlar ya da rastgele nokta), yuruyerek gider, yakininda E'ye basar; konusmada ve
// mini oyunda ilerler, ara sira saldirir/kacar/kosar. Ayni tohum ayni girdileri uretir: deneme birebir yeniden oynanir.
// Bulgu (denemenin ilk bulgusu deneme sonu):
//   expect - Expect ihlali (oyun kurali bozuldu)       error - hata kanalina (Error) yeni hata dustu
//   stuck  - oyuncu 10 sn boyunca hicbir yone ilerleyemedi (sikisti); arayuz oyununda 60 sn tiklanacak alan yok
//   modal  - konusma/mini oyun/ekran 60 sn kapanmadi
// Arayuz oyunlari (kart/parti oyunu, 25 Ekim): oyun ClickArea, Button ya da UI dugmeleriyle tiklanabilir alan bildirdiyse
// bot bunlardan birine tiklar; az tiklanan alan agirlikli (yeni dugmeler once denenir, ekranlar arasinda ilerler).
// Cokme bot_run tarafinda isci sureci uzerinden yakalanir.
// Gecmissiz kosu (22.6): bot_no_history ise geri sarma gecmisi kapatilir (deneme tohumdan zaten birebir yeniden oynanir).
// Eksikler 13: kisilikler ve hedef (bot_styles.c), test kurallari (bot_rules.c: rule bulgusu), kapsama, sure ve rota (bot_cover.c).
// Buradaki bot karisik kisiliktir (BOT_MIXED); golden/determinism.txt ona baglidir, girdisi degismez.
#ifndef MAG_BOT_CORE
#define MAG_BOT_CORE // editor (25.8 Test rolu) ve testler birlikte icerebilir
static bool bot_no_history;
static int bot_view_w = 1280, bot_view_h = 720; // oyun cozunurlugu (editor onizlemede kendi karesi)
static bool bot_view_project = true; // her denemede projenin cozunurlugu (resolution ayari) varsa o; onizleme kapatir
// Isi haritasi (22.6): bot_heat verilirse oyuncunun ayak noktasi her adimda oda basina hucreye sayilir (16 piksel; oda
// 128x96 hucreye sigmazsa hucre iki katina cikar).
enum { BOT_HEAT_ROOMS = 32, BOT_HEAT_W = 128, BOT_HEAT_H = 96, BOT_HEAT_CELL = 16 };
static u32* bot_heat;
static int bot_heat_w[BOT_HEAT_ROOMS], bot_heat_h[BOT_HEAT_ROOMS];
static void BotHeatStep(void) {
    if (!bot_heat || !mag_player.active) return;
    int room = MAG_ROOM_BASE - Here();
    if (room < 0 || room >= BOT_HEAT_ROOMS) return;
    int cell = BOT_HEAT_CELL;
    while (mag_world_w > cell * BOT_HEAT_W || mag_world_h > cell * BOT_HEAT_H) cell *= 2; // buyuk oda: hucre iki katina
    int w = (mag_world_w + cell - 1) / cell, h = (mag_world_h + cell - 1) / cell;
    if (w < 1 || h < 1) return;
    if (bot_heat_w[room] != w || bot_heat_h[room] != h) {
        bot_heat_w[room] = w;
        bot_heat_h[room] = h;
        memset(&bot_heat[room * BOT_HEAT_W * BOT_HEAT_H], 0, sizeof(u32) * BOT_HEAT_W * BOT_HEAT_H);
    }
    int x = (int)((mag_player.x + mag_player.width * 0.5f) / (f32)cell),
        y = (int)((mag_player.y + mag_player.height) / (f32)cell);
    x = x < 0 ? 0 : x >= w ? w - 1 : x;
    y = y < 0 ? 0 : y >= h ? h - 1 : y;
    ++bot_heat[room * BOT_HEAT_W * BOT_HEAT_H + y * w + x];
}
typedef struct {
    uint64_t s;
} BotRng;
static uint64_t BotNext(BotRng* r) {
    r->s ^= r->s >> 12;
    r->s ^= r->s << 25;
    r->s ^= r->s >> 27;
    return r->s * UINT64_C(2685821657736338717);
}
static int BotRange(BotRng* r, int n) {
    return n > 0 ? (int)(BotNext(r) % (uint64_t)n) : 0;
}
typedef struct {
    int step;
    char kind[16], message[200];
} BotFinding;
typedef struct {
    int steps, rooms, uses, findings;
    bool visited[MAG_CONTENT_LIMIT];
    BotFinding finding;
    BotFinding warning[4]; // uyari kurallari: denemeyi bitirmez
    int warnings, goal; // goal: hedef tutulan adim + 1 (0: ulasilmadi)
} BotResult;
enum { BOT_AREA_KEYS = 256 };
typedef struct {
    f32 tx, ty;
    int target, hold, use_cooldown, stuck, blocked, modal, last_room, no_area, area_keys, screen;
    bool run, use_target, detour, had_area;
    f32 last_x, last_y, anchor_x, anchor_y;
    char last_error[200];
    unsigned char used[MAG_PROP_MAX];
    u32 area_key[BOT_AREA_KEYS];
    unsigned char area_hits[BOT_AREA_KEYS];
} BotState;
// Tiklama alani (game_api.c mag_click_areas): yeri ve boyu 4 piksellik kafeste anahtar olur; ayni dugme her karede ayni.
static u32 BotAreaKey(int i) {
    u32 h = 2166136261u;
    int v[4] = {(int)mag_click_areas[i].x >> 2, (int)mag_click_areas[i].y >> 2, (int)mag_click_areas[i].w >> 2,
                (int)mag_click_areas[i].h >> 2};
    for (int k = 0; k < 4; ++k) {
        h ^= (u32)v[k];
        h *= 16777619u;
    }
    return h;
}
static int BotAreaSlot(BotState* b, u32 key, bool add) {
    for (int k = 0; k < b->area_keys; ++k)
        if (b->area_key[k] == key) return k;
    if (!add || b->area_keys >= BOT_AREA_KEYS) return -1;
    b->area_key[b->area_keys] = key;
    b->area_hits[b->area_keys] = 0;
    return b->area_keys++;
}
static void BotClickArea(BotState* b, BotRng* r, GameInput* in) {
    int n = mag_click_area_count, weights[MAG_CLICK_AREA_LIMIT], total = 0;
    if (n <= 0) return;
    for (int i = 0; i < n; ++i) {
        int k = BotAreaSlot(b, BotAreaKey(i), false), w = 12 / (1 + (k >= 0 ? b->area_hits[k] : 0));
        weights[i] = w < 1 ? 1 : w;
        total += weights[i];
    }
    int pick = BotRange(r, total), i = 0;
    while (i < n - 1 && pick >= weights[i]) pick -= weights[i++];
    int k = BotAreaSlot(b, BotAreaKey(i), true);
    if (k >= 0 && b->area_hits[k] < 250) ++b->area_hits[k];
    in->mouse_left.pressed = in->mouse_left.is_down = true;
    in->mouse_inside = in->mouse_press_inside = true;
    in->mouse_x = in->mouse_press_x = mag_click_areas[i].x + mag_click_areas[i].w * 0.5f;
    in->mouse_y = in->mouse_press_y = mag_click_areas[i].y + mag_click_areas[i].h * 0.5f;
}
// Hedef secimi (kesif): odada henuz kullanilmamis nesneler ve kapilar agirlikli (kullandikca agirlik duser), alanlar ve
// rastgele noktalar daha seyrek. Sure hedefin uzakligina gore (yurume ~150 px/sn), en fazla 15 sn.
static void BotChoose(BotState* b, BotRng* r) {
    int candidates[MAG_PROP_MAX], weights[MAG_PROP_MAX], n = 0, total = 0;
    for (int i = 0; i < mag_prop_count && n < MAG_PROP_LIMIT; ++i) {
        if (!mag_objects[i].active || mag_objects[i].hidden) continue;
        int handle = mag_objects[i].handle;
        bool door = mag_doors[i].active, use = MagHasUse(handle), area = mag_objects[i].trigger;
        if (!door && !use && !area) continue;
        int weight = (door ? 6 : use ? 8 : 3) / (1 + b->used[i]);
        if (weight < 1) weight = 1;
        candidates[n] = i;
        weights[n++] = weight;
        total += weight;
    }
    b->run = BotRange(r, 3) == 0;
    b->target = -1;
    b->use_target = false;
    // Engelde takilinca (0,5 sn ilerleyemedi) rastgele bir noktaya sapar: bot yol bulmaz, boylece etrafindan dolasir.
    if (n && !b->detour && BotRange(r, 100) < 80) {
        int pick = BotRange(r, total), k = 0;
        while (k < n - 1 && pick >= weights[k]) pick -= weights[k++];
        int i = candidates[k];
        const MagProp* p = &mag_props[i];
        b->target = i;
        b->use_target = !mag_objects[i].trigger;
        b->tx = p->x + p->w * 0.5f;
        b->ty = p->y + p->d * 0.5f;
    } else {
        b->tx = (f32)BotRange(r, mag_world_w > 0 ? mag_world_w : 800);
        b->ty = (f32)BotRange(r, mag_world_h > 0 ? mag_world_h : 600);
    }
    f32 dx = b->tx - (mag_player.x + mag_player.width * 0.5f), dy = b->ty - (mag_player.y + mag_player.height);
    int travel = (int)(sqrtf(dx * dx + dy * dy) / 150.0f * 60.0f);
    b->hold = 90 + travel + BotRange(r, 60);
    if (b->hold > 900) b->hold = 900;
    if (b->detour) {
        b->hold = 60 + BotRange(r, 90);
        b->detour = false;
    }
}
// Bir adimin girdisi: hedefe yuru, yakinsa E; konusma/mini oyunda ilerle; ara sira saldiri/kacis.
static GameInput BotInput(BotState* b, BotRng* r) {
    GameInput in = {0};
    // Arayuz: oyuncusu olmayan oyunda sik (her ~6 adimda), kesifte seyrek (HUD dugmeleri).
    if (mag_click_area_count > 0 && !Talking() && !MiniActive() && BotRange(r, mag_player.active ? 90 : 6) == 0) {
        BotClickArea(b, r, &in);
        return in;
    }
    if (Talking() || MiniActive()) {
        // Konusmada sayfa ilerlet ya da secenek sec; mini oyunda rastgele tuslar.
        if (TalkWaiting() && BotRange(r, 9) == 0)
            in.keys[KEY_DOWN].pressed = true; // 25.8: secenekler arasinda gez (4. ve sonraki secenek de secilir)
        if (BotRange(r, 12) == 0)
            in.e.pressed = true;
        else if (BotRange(r, 10) == 0)
            in.space.pressed = true;
        if (BotRange(r, 15) == 0) in.keys[KEY_1 + BotRange(r, 3)].pressed = true;
        if (MiniActive()) {
            ButtonState* keys[] = {&in.up, &in.down, &in.left, &in.right, &in.w, &in.a, &in.s, &in.d};
            ButtonState* k = keys[BotRange(r, 8)];
            k->is_down = true;
            if (BotRange(r, 6) == 0) k->pressed = true;
        }
        return in;
    }
    if (UIHasFocus()) { // modal ekran ya da belge okuyucu (oyun denemesi v2): dugmelerinden birine tikla, okuyucuyu ilerlet/kapat
        const MagScreenDef* d = MagScreenTop();
        int buttons[64], n = 0;
        mag_screen_level = mag_screen.count - 1; // yalniz bu sayfada gorunen ve basilabilen dugmeler
        if (d)
            for (int i = 0; i < d->count && n < 64; ++i)
                if ((d->item[i].kind == SC_BUTTON || d->item[i].kind == SC_CHOICE) && MagScreenSeen(d, i, MagScreenPage()) &&
                    MagScreenLive(d, i))
                    buttons[n++] = i;
        mag_screen_level = -1;
        if (mag_screen.confirm && BotRange(r, 20) == 0) { // onay kutusu: yarisi evet
            in.left.pressed = BotRange(r, 2) == 0;
            in.enter.pressed = !in.left.pressed;
        } else if (n && !mag_screen.confirm && BotRange(r, 20) == 0) {
            MagScreenRect box = MagScreenBox(d, buttons[BotRange(r, n)], MagScreenView(d, (f32)bot_view_w, (f32)bot_view_h));
            in.mouse_left.pressed = in.mouse_left.is_down = true;
            in.mouse_inside = in.mouse_press_inside = true;
            in.mouse_x = in.mouse_press_x = box.x + box.w * 0.5f;
            in.mouse_y = in.mouse_press_y = box.y + box.h * 0.5f;
        } else if (BotRange(r, 30) == 0)
            in.e.pressed = true;
        else if (BotRange(r, 40) == 0)
            in.keys[KEY_P].pressed = true;
        return in;
    }
    if (b->blocked >= 30) {
        b->blocked = 0;
        b->detour = true;
        b->hold = 0;
    }
    if (--b->hold <= 0 || b->tx < 0) BotChoose(b, r);
    f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height, dx = b->tx - x, dy = b->ty - y;
    bool reached = false;
    if (b->target >= 0 && b->target < mag_prop_count && mag_objects[b->target].active) {
        const MagProp* p = &mag_props[b->target];
        f32 gx = x - Clamp(x, p->x, p->x + p->w), gy = y - Clamp(y, p->y, p->y + p->d);
        reached = gx * gx + gy * gy < 50.0f * 50.0f;
    } else
        reached = dx * dx + dy * dy < 24.0f * 24.0f;
    if (reached) {
        if (b->use_target && b->use_cooldown <= 0) {
            in.e.pressed = true;
            b->use_cooldown = 30;
            if (b->target >= 0 && b->used[b->target] < 200) ++b->used[b->target];
        }
        b->hold = b->hold > 20 ? 20 : b->hold;
    } else {
        if (dx > 8)
            in.d.is_down = true;
        else if (dx < -8)
            in.a.is_down = true;
        if (dy > 8)
            in.s.is_down = true;
        else if (dy < -8)
            in.w.is_down = true;
        in.shift.is_down = b->run;
    }
    if (b->use_cooldown > 0) --b->use_cooldown;
    int roll = BotRange(r, 400);
    if (roll == 0)
        in.space.pressed = true; // kacis
    else if (roll == 1) {
        in.mouse_left.pressed = in.mouse_left.is_down = true;
        in.mouse_inside = in.mouse_press_inside = true;
        in.mouse_x = in.mouse_press_x = 640;
        in.mouse_y = in.mouse_press_y = 360;
    } else if (roll == 2)
        in.keys[KEY_1 + BotRange(r, 4)].pressed = true;
    else if (roll == 3)
        in.e.pressed = true;
    return in;
}
#include "bot_styles.c"
#include "bot_rules.c"
#include "bot_cover.c"
#include "bot_edges.c"
static void (*bot_beat)(int step); // yasam isareti: saniyede bir (donma denetimi, editor_bots.c)
static void BotDrawFrame(int room) { // arada bir kare: cizim hatasi da bulunur; botun gordugu tiklama alanlarini degistirmez
    if (!bot_draw_buffer.memory || bot_draw_buffer.width != bot_view_w || bot_draw_buffer.height != bot_view_h) {
        free(bot_draw_buffer.memory);
        bot_draw_buffer =
            (GameOffscreenBuffer){calloc((size_t)bot_view_w * (size_t)bot_view_h, 4), bot_view_w, bot_view_h, bot_view_w * 4};
        if (!bot_draw_buffer.memory) return;
    }
    const int areas = mag_click_area_count;
    const double begin = MagNowUs();
    (void)Engine_Draw(&bot_draw_buffer);
    const double used = MagNowUs() - begin;
    mag_click_area_count = areas;
    if (!bot_perf || room < 0 || room >= BOT_HEAT_ROOMS) return;
    bot_perf[room].draw_us += used, ++bot_perf[room].draws;
    if (used > bot_perf[room].draw_max) bot_perf[room].draw_max = used;
}
static bool BotTrialRun(uint64_t seed, int steps, int stop_at, BotResult* out, const char* package, int (*pump)(void));
static bool BotTrial(uint64_t seed, int steps, int stop_at, BotResult* out, const char* package, int (*pump)(void)) {
    const bool controls = mag_time_controls;
    if (bot_style != BOT_MIXED) mag_time_controls = false; // oyuncunun gordugu oyun: geri sarma tuslari yok
    if (bot_seen) mag_talk_hook = BotTalkSeen, mag_event_hook = BotEventSeen;
    bot_route_count = 0;
    const bool ok = BotTrialRun(seed, steps, stop_at, out, package, pump);
    if (bot_seen) {
        mag_talk_hook = NULL, mag_event_hook = NULL;
        for (int i = 0; i < bot_rule_count; ++i)
            if (bot_rule_run.at[i]) BotSee(BOT_SEE_RULE, bot_rules[i].id);
    }
    mag_time_controls = controls;
    return ok;
}
// Oynanis (Eksikler 13): deneme ve editorun onizlemesinde canli izlenen bot ayni uc parcayi kullanir.
static struct {
    BotRng r;
    BotState b;
    int t; // siradaki adim
} bot_run;
static void BotRunBegin(uint64_t seed) { // oyun yeni kuruldu (Engine_Start)
    memset(&bot_run, 0, sizeof(bot_run));
    bot_run.r.s = seed * UINT64_C(0x9E3779B97F4A7C15) + UINT64_C(0xD1B54A32D192ED03);
    for (int i = 0; i < 4; ++i) (void)BotNext(&bot_run.r);
    bot_run.b.tx = -1;
    bot_run.b.last_room = -999;
    BotMindReset();
    BotRulesStart();
    BotCoverStart();
    BotEdgeBegin(&bot_run.r);
}
static GameInput BotRunInput(void) {
    if (!bot_run.t) return (GameInput){0};
    if (bot_style == BOT_MIXED) return BotInput(&bot_run.b, &bot_run.r);
    if (mag_click_area_count > 0 && !Talking() && !MiniActive() && BotRange(&bot_run.r, mag_player.active ? 90 : 6) == 0) {
        GameInput in = {0}; // kodla cizilen dugmeler (ClickArea, Button): her kisilik dener, az tiklanan agirlikli
        BotClickArea(&bot_run.b, &bot_run.r, &in);
        return in;
    }
    return BotStyleInput(&bot_run.r);
}
// Adimdan sonra: botun izledikleri ve bulgu. Donus: bulgunun turu ya da NULL.
static const char* BotRunAfter(const GameInput* in, BotResult* out, char* message, size_t cap) {
    BotState* b = &bot_run.b;
    const int t = bot_run.t++;
    ++out->steps;
    BotCoverStep(t);
    BotRouteStep(t);
    if (t == 0) {
        strcpy_s(b->last_error, sizeof(b->last_error), Engine_RealError());
        b->last_x = mag_player.x;
        b->last_y = mag_player.y;
    }
    int room = Here();
    if (room != b->last_room) {
        b->last_room = room;
        int ordinal = MAG_ROOM_BASE - room;
        if (ordinal >= 0 && ordinal < MAG_CONTENT_LIMIT && !out->visited[ordinal]) {
            out->visited[ordinal] = true;
            ++out->rooms;
        }
        memset(b->used, 0, sizeof(b->used));
        b->tx = -1;
    }
    out->uses += in->e.pressed || in->mouse_left.pressed;
    BotHeatStep();
    // Bulgular.
    const char* kind = NULL;
    message[0] = 0;
    if (mag_expect_error[0]) {
        kind = "expect";
        strcpy_s(message, cap, mag_expect_error);
    } else if (Engine_RealError()[0] && strcmp(Engine_RealError(), b->last_error)) {
        kind = "error";
        strcpy_s(message, cap, Engine_RealError());
    }
    const int rule = bot_rule_count ? BotRulesStep() : -1;
    if (rule >= 0) {
        const BotRule* broken = &bot_rules[rule];
        const char* title = broken->title[0] ? broken->title : broken->id;
        if (broken->warning) {
            if (out->warnings < 4) {
                BotFinding* w = &out->warning[out->warnings++];
                w->step = t;
                strcpy_s(w->kind, sizeof(w->kind), "warning");
                snprintf(w->message, sizeof(w->message), "%s [%s]", title, broken->id);
            }
        } else if (!kind) {
            kind = "rule";
            snprintf(message, cap, "%s [%s]", title, broken->id);
        }
    }
    if (!kind && BotEdgeStep(t, message, cap)) kind = "save";
    const bool cinema = mag_cinema.asset || mag_cutscene; // sahne oynarken oyuncu bekler
    const bool open = Talking() || MiniActive() || UIHasFocus(), modal = open || cinema;
    const int screen = mag_screen.count ? mag_screen.count * 65536 + mag_screen.asset[mag_screen.count - 1] : 0;
    b->modal = open && screen == b->screen ? b->modal + !cinema : 0; // ayni ekran acik kaldikca; menulerde gezinmek sayilmaz
    b->screen = screen;
    bool trying = in->w.is_down || in->a.is_down || in->s.is_down || in->d.is_down,
         moved = fabsf(mag_player.x - b->last_x) + fabsf(mag_player.y - b->last_y) > 0.5f;
    // Sikisma capasi: oyuncu bu noktadan 8 pikselden fazla uzaklasirsa sayac sifirlanir (yerinde kipirdama sayilmaz).
    bool escaped = fabsf(mag_player.x - b->anchor_x) + fabsf(mag_player.y - b->anchor_y) > 8.0f;
    // Sikisma: 10 sn boyunca hareket denendi (her 0,5 sn baska yone sapilarak) ama oyuncu hic ilerlemedi.
    bool blocked = !modal && trying && !moved && mag_player.active;
    b->blocked = blocked ? b->blocked + 1 : 0;
    if (escaped || modal || !b->stuck) {
        b->anchor_x = mag_player.x;
        b->anchor_y = mag_player.y;
    }
    b->stuck = modal || escaped ? 0 : trying && mag_player.active ? b->stuck + 1 : b->stuck;
    b->last_x = mag_player.x;
    b->last_y = mag_player.y;
    if (!kind && b->stuck >= 600) {
        kind = "stuck";
        sprintf_s(message, cap, "player cannot move in any direction for 10 s at %.0f,%.0f (room %d)", mag_player.x, mag_player.y,
                  MAG_ROOM_BASE - room);
    }
    // Arayuz oyunu: daha once tiklanacak alan vardi, 60 sn boyunca hic yok (cikmaz ekran).
    if (mag_click_area_count) {
        b->had_area = true;
        b->no_area = 0;
    } else if (b->had_area && !mag_player.active && !modal)
        ++b->no_area;
    if (!kind && b->no_area >= 3600) {
        kind = "stuck";
        strcpy_s(message, cap, "no clickable area for 60 s (UI dead end)");
    }
    if (!kind && b->modal >= 3600) {
        kind = "modal";
        const MagScreenDef* top = MagScreenTop();
        snprintf(message, cap, "%s did not %s for 60 s%s%s",
                 Talking()      ? "dialogue"
                 : MiniActive() ? "mini game"
                                : "screen",
                 !Talking() && MiniActive() ? "end" : "close", !Talking() && !MiniActive() && top ? ": " : "",
                 !Talking() && !MiniActive() && top ? top->id : "");
    }
    if (!out->goal && bot_goal[0] && BotEdgeNatural() && BotGoalMet()) {
        out->goal = t + 1;
        BotCoverStep(0); // deneme burada biter: hedefi kapatan gorev ve bayrak da gorulmus sayilir
    }
    return kind;
}
// Bir deneme. stop_at>0: o adimda dur (yeniden oynatma). package: bulguda hata paketi yaz (saves/<package>.magsave).
static bool BotTrialRun(uint64_t seed, int steps, int stop_at, BotResult* out, const char* package, int (*pump)(void)) {
    memset(out, 0, sizeof(*out));
    if (bot_view_project) (void)Engine_ProjectResolution(&bot_view_w, &bot_view_h);
    if (!Engine_Start(bot_view_w, bot_view_h)) return false;
    if (bot_no_history) MagHistoryClose(&mag_history);
    BotRunBegin(seed);
    ULONGLONG beat = GetTickCount64();
    ClearError();
    for (int t = 0; t < steps && (!stop_at || t < stop_at); ++t) {
        GameInput in = BotRunInput();
        const double step_begin = bot_perf ? MagNowUs() : 0;
        if (!Engine_Step(&in)) { // 25.9: menuden kayit/yukleme (orn. "Devam et"): arka plan isi bitene kadar bekle
            static u32 bot_save_pixels[16];
            static GameOffscreenBuffer bot_save_buffer = {bot_save_pixels, 4, 4, 16};
            for (int k = 0; k < 30000 && SaveBusy(); ++k) {
                MagServiceSave(&bot_save_buffer);
                Sleep(1);
            }
            if (SaveBusy() || !Engine_Step(&in)) return false;
        }
        if (bot_perf) {
            const double used = MagNowUs() - step_begin;
            const int at = MAG_ROOM_BASE - Here();
            if (at >= 0 && at < BOT_HEAT_ROOMS) {
                bot_perf[at].step_us += used, ++bot_perf[at].steps;
                if (used > bot_perf[at].step_max) bot_perf[at].step_max = used;
            }
        }
        if (bot_draw_every && t % bot_draw_every == bot_draw_every - 1) BotDrawFrame(MAG_ROOM_BASE - Here());
        if (bot_beat && !(t & 63) && GetTickCount64() - beat >= 1000) beat = GetTickCount64(), bot_beat(t);
        char message[200];
        const char* kind = BotRunAfter(&in, out, message, sizeof(message));
        if (kind) {
            out->findings = 1;
            out->finding.step = t;
            strcpy_s(out->finding.kind, sizeof(out->finding.kind), kind);
            strcpy_s(out->finding.message, sizeof(out->finding.message), message);
            if (package && BugReport(package) && pump) (void)pump();
            return true;
        }
        if (out->goal) return true; // hedef: deneme biter
    }
    return true;
}
#endif
