// Yuruyen botlar (Eksikler 14, 28.7 Ghost Runner): seviye tuvalinde son bot denemelerinin izleri (kisilik basina renk), iz
// ustunde ilerleyen botlar, hedefe en hizli varan rota ve oyuncunun ulasamadigi yerler. Izler editor_bots.c EdBotWalk (isciler
// her denemenin sonunda yazar); ulasilabilirlik botlarin kendi yol haritasindan (tools/bot_styles.c BotNavFlood), onizlemede
// bu oda aciksa: kapilar, kilitler, itilen sandik o anki haliyle.
static struct {
    int room, w, h, cell, closed, open, objects; // room: olculen oda (-1 yok); objects: ulasilamayan etkilesim sayisi
    unsigned char shut[BOT_NAV_CELLS]; // yurunur ama ulasilamaz
    ULONGLONG when;
    struct {
        f32 x, y, w, h;
    } lost[32];
} lo_reach = {.room = -1};
static const u32 lo_ghost_colors[BOT_STYLES] = {0xB8C0CA, 0x61AFEF, 0x5FBF77, 0xE5C07B, 0xE0605A, 0xC678DD};
static void LoReachRead(int room) {
    const bool here = mag_started && sh_pv.running && !sh_pv.bot && mag_player.active && Here() == EdRoomHandle(room) && !ed_play_stage;
    if (!here) return; // son olcum durur
    if (lo_reach.room == room && GetTickCount64() - lo_reach.when < 700) return;
    lo_reach.room = room, lo_reach.when = GetTickCount64();
    BotNavFlood();
    lo_reach.w = bot_nav.w, lo_reach.h = bot_nav.h, lo_reach.cell = bot_nav.cell;
    lo_reach.closed = lo_reach.open = lo_reach.objects = 0;
    for (int c = 0; c < bot_nav.w * bot_nav.h; ++c) {
        const bool walk = bot_nav.open[c] == 1, shut = walk && bot_nav.dist[c] < 0;
        lo_reach.shut[c] = shut;
        lo_reach.open += walk, lo_reach.closed += shut;
    }
    const f32 range = mag_use_range * MagBodyScale();
    for (int i = 0; i < mag_prop_count && lo_reach.objects < 32; ++i) { // kullanilacak ama yanina gidilemeyen nesneler
        if (!mag_objects[i].active || mag_objects[i].hidden) continue;
        const bool area = mag_objects[i].trigger;
        if (!mag_doors[i].active && (area || !MagHasUse(mag_objects[i].handle))) continue;
        if (BotNavNear(&mag_props[i], range) >= 0) continue;
        lo_reach.lost[lo_reach.objects].x = mag_props[i].x, lo_reach.lost[lo_reach.objects].y = mag_props[i].y;
        lo_reach.lost[lo_reach.objects].w = mag_props[i].w, lo_reach.lost[lo_reach.objects++].h = mag_props[i].d;
    }
    bot_nav.path_count = bot_nav.path_at = 0;
}
static void LoGhostPath(const BotPoint* p, int count, int ordinal, u32 color, f32 size) { // iki nokta arasi sik noktalar
    for (int i = 1; i < count; ++i) {
        if (p[i].room != ordinal || p[i - 1].room != ordinal) continue;
        const f32 x0 = ((f32)p[i - 1].x - lv.pan_x) * lv.zoom, y0 = ((f32)p[i - 1].y - lv.pan_y) * lv.zoom, x1 = ((f32)p[i].x - lv.pan_x) * lv.zoom,
                  y1 = ((f32)p[i].y - lv.pan_y) * lv.zoom, d = fmaxf(fabsf(x1 - x0), fabsf(y1 - y0));
        if (d > 2000) continue; // isinlanma
        const int n = 1 + (int)(d / (size * 2.5f));
        for (int k = 0; k < n; ++k) {
            const f32 t = (f32)k / (f32)n;
            Rect(x0 + (x1 - x0) * t - size * 0.5f, y0 + (y1 - y0) * t - size * 0.5f, size, size, color);
        }
    }
}
static int LoGhostWalks(int room) { // bu odadan gecen iz sayisi
    const int ordinal = EdBotsRoomOrdinal(ed.project.entries[room].id), n = ed_bots.walks < ED_BOT_WALKS ? ed_bots.walks : ED_BOT_WALKS;
    int out = 0;
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < ed_bots.walk[i].count; ++k)
            if (ed_bots.walk[i].point[k].room == ordinal) {
                ++out;
                break;
            }
    return out;
}
static void LoGhostDraw(int room) {
    (void)EdBotsLoad();
    LoReachRead(room);
    const int ordinal = EdBotsRoomOrdinal(ed.project.entries[room].id);
    if (lo_reach.room == room && lo_reach.closed) { // ulasilamayan yer: kirmizi, satir satir birlesik kutular
        const f32 cell = (f32)lo_reach.cell;
        for (int y = 0; y < lo_reach.h; ++y)
            for (int x = 0; x < lo_reach.w; ++x) {
                int n = 0;
                while (x + n < lo_reach.w && lo_reach.shut[y * lo_reach.w + x + n]) ++n;
                if (!n) continue;
                LoFill((f32)x * cell, (f32)y * cell, (f32)n * cell, 1.5f / lv.zoom, 0xC24A44); // seyrek cizgi: altindaki cizim gorunur
                x += n;
            }
    }
    if (lo_reach.room == room)
        for (int i = 0; i < lo_reach.objects; ++i) LoBox(lo_reach.lost[i].x - 2, lo_reach.lost[i].y - 2, lo_reach.lost[i].w + 4, lo_reach.lost[i].h + 4, 0xFF5A52, 2);
    const int n = ed_bots.walks < ED_BOT_WALKS ? ed_bots.walks : ED_BOT_WALKS;
    for (int i = 0; i < n; ++i) LoGhostPath(ed_bots.walk[i].point, ed_bots.walk[i].count, ordinal, ShMix(0x20252B, lo_ghost_colors[(ed_bots.walk[i].style & 15) % BOT_STYLES], 0.65f), 2);
    if (ed_bots.route.count) LoGhostPath(ed_bots.route.point, ed_bots.route.count, ordinal, 0xF0D080, 4);
    // Botlar: hepsi ayni anda yola cikar, dort kat hizla; iz bitince basa doner.
    bool moving = false;
    for (int i = 0; i < n; ++i) {
        const EdBotWalk* w = &ed_bots.walk[i];
        const f32 steps = (f32)(GetTickCount64() % 3600000u) * 0.06f * 4.0f, span = (f32)(w->count - 1);
        const f32 at = fmodf(steps / (f32)w->every, span);
        const int k = (int)at;
        if (k + 1 >= w->count || w->point[k].room != ordinal) continue;
        moving = true;
        const bool same = w->point[k + 1].room == ordinal;
        const f32 t = same ? at - (f32)k : 0, x = (f32)w->point[k].x + ((f32)w->point[same ? k + 1 : k].x - (f32)w->point[k].x) * t,
                  y = (f32)w->point[k].y + ((f32)w->point[same ? k + 1 : k].y - (f32)w->point[k].y) * t;
        const f32 sx = (x - lv.pan_x) * lv.zoom, sy = (y - lv.pan_y) * lv.zoom;
        const u32 color = lo_ghost_colors[(w->style & 15) % BOT_STYLES];
        Rect(sx - 6, sy - 16, 12, 16, 0x101418);
        Rect(sx - 5, sy - 15, 10, 14, color);
        Rect(sx - 3, sy - 12, 2, 3, 0x101418), Rect(sx + 1, sy - 12, 2, 3, 0x101418); // gozler
        if (w->found) Rect(sx - 2, sy - 22, 4, 4, 0xFF5A52); // denemesi bulguyla bitti
    }
    if (moving) sh_live = sh_live > 1 ? sh_live : 1;
}
// Tuvalin altindaki bir satir: ne goruluyor.
static void LoGhostText(int room, char* out, size_t cap) {
    const int walks = LoGhostWalks(room);
    size_t at = 0;
    if (walks) at = (size_t)snprintf(out, cap, "%d bot bu odadan geçti", walks);
    else at = (size_t)snprintf(out, cap, "%s", ed_bots.walks ? "Hiçbir bot bu odaya gelmedi" : "Bot izi yok: Test ekranında botları başlat");
    if (lo_reach.room == room && lo_reach.open) {
        const int percent = (lo_reach.closed * 100 + lo_reach.open - 1) / lo_reach.open;
        if (lo_reach.closed) at += (size_t)snprintf(out + at, cap - at, " · kırmızı: oyuncu şu an ulaşamıyor (%%%d)", percent);
        else at += (size_t)snprintf(out + at, cap - at, " · odanın her yerine ulaşılıyor");
        if (lo_reach.objects) (void)snprintf(out + at, cap - at, " · yanına gidilemeyen %d nesne", lo_reach.objects);
    } else
        (void)snprintf(out + at, cap - at, " · ulaşılamayan yerler için önizlemede bu odayı aç");
}
