// Seviye tuvalinin cizimi: nesneler, yaratiklar ve oyuncu oyunun derinlik sirasiyla; duvar, alan, isik, kapi, kayit ve secim
// isaretleri (LoOverlay). level_objects_screen.c icinden eklenir; tiklama ve surukleme orada.
// Oyuncunun ekrandaki yeri: kutusunun sol ustu (tasinirken yeni yeri) ve gorunen dikdortgeni (boyutlanirken yeni boyu).
static void LoPlayerRect(f32* x, f32* y, f32* sx, f32* sy, f32* sw, f32* sh) {
    f32 dx, dy, body = EdPlayerView()->body, k = LoSpriteFactor();
    LoDragShift(LO_SEL_START, &dx, &dy);
    if (lo.sel_kind != LO_SEL_START) k = 1;
    *x = (f32)ed.doc.x + dx, *y = (f32)ed.doc.y + dy;
    EdPlayerRect(*x, *y, sx, sy, sw, sh);
    bool drawn = EdPlayerView()->drawn;
    f32 cx = drawn ? *x + 15 * body : *x, feet = drawn ? *y + 40 * body : *y; // sabit kalan nokta
    *sx = cx + (*sx - cx) * k, *sy = feet + (*sy - feet) * k, *sw *= k, *sh *= k;
}
// Oyuncu, oyundaki boyu ve bekleme karesiyle; animasyonu yoksa renkli kutu. Ince mavi kutu: carpisma kutusu.
static void LoDrawPlayer(void) {
    const EdPlayer* p = EdPlayerView();
    f32 x, y, sx, sy, sw, sh, kx, ky, z = lv.zoom, k = lo.sel_kind == LO_SEL_START ? LoSpriteFactor() : 1;
    LoPlayerRect(&x, &y, &sx, &sy, &sw, &sh);
    if (p->drawn) {
        EdPlayerPixel(&kx, &ky);
        kx *= k, ky *= k;
        const EdStand* s = &p->stand;
        mag_image_area = ed_player_set.native; // oyundaki gibi (images.c)
        mag_image_palette = p->palette;
        const f32 left = (x + 15 * p->body - s->px * kx - lv.pan_x) * z, top = (y + 40 * p->body - s->py * ky - lv.pan_y) * z;
        const int look = ed_player_set.directions == 1 ? (ed_player_set.facing ? ed_player_set.facing : 2) : 0;
        bool wears[MAG_WEAR_MAX]; // hep takili olanlar; kosullular oyunda (28.4)
        for (int i = 0; i < MAG_WEAR_MAX; ++i) wears[i] = !ed_player_set.wear[i].when[0];
        MagDrawWears(&ed_player_set, MAG_ANIM_IDLE, look, look, 0, s->sx, s->sy, left, top, kx * z, ky * z, false, true, wears);
        MagDrawImageScaled(s->image, s->sx, s->sy, s->fw, s->fh, left, top, kx * z, ky * z);
        MagDrawWears(&ed_player_set, MAG_ANIM_IDLE, look, look, 0, s->sx, s->sy, left, top, kx * z, ky * z, false, false, wears);
        mag_image_palette = 0;
        mag_image_area = false;
        if (!lo.plain) LoBox(x, y, 30 * p->body, 40 * p->body, 0x61AFEF, 1);
    } else {
        LoFill(sx, sy, sw, sh, p->color);
        LoFill(sx + sw * 0.13f, sy + sh * 0.1f, sw * 0.74f, sh * 0.2f, 0xE3C9AA);
        if (!lo.plain) LoBox(sx, sy, sw, sh, 0x61AFEF, 2);
    }
}
// Yaratigin su anki yeri ve boyu (tasinirken ve boyutlanirken yenisi).
static void LoCreatureNow(int i, f32* x, f32* y, f32* scale) {
    *x = (f32)ed_spawns[i].x, *y = (f32)ed_spawns[i].y, *scale = EdCreatureOf(i)->scale;
    if (lo.sel_kind != LO_SEL_SPAWN || lo.sel != i) return;
    f32 dx, dy;
    LoDragShift(LO_SEL_SPAWN, &dx, &dy);
    *x += dx, *y += dy;
    if (lo.drag && lo.moved && lo.resize == LO_GRIP_SPRITE) *scale = (f32)LoSpawnPercent() / 100.0f;
}
static void LoCreatureRect(int i, f32* rx, f32* ry, f32* rw, f32* rh) { // gorunen dikdortgen
    f32 x, y, s;
    const EdCreature* c = EdCreatureOf(i);
    LoCreatureNow(i, &x, &y, &s);
    EdCreatureRect(c, s, x, y, rx, ry, rw, rh);
    int bx, by, bw, bh;
    if (lo.sel_kind == LO_SEL_SPAWN && lo.sel == i && lo.drag && lo.moved && lo.resize == LO_GRIP_BOX && !c->drawn && LoSelRect(&bx, &by, &bw, &bh))
        *rx = (f32)bx, *ry = (f32)by, *rw = (f32)bw, *rh = (f32)bh;
}
static void LoCreatureBox(int i, f32* bx, f32* by, f32* bw, f32* bd) { // ayak kutusu
    f32 x, y, s;
    LoCreatureNow(i, &x, &y, &s);
    EdCreatureBox(EdCreatureOf(i), s, x, y, bx, by, bw, bd);
    int rx, ry, rw, rh;
    if (lo.sel_kind == LO_SEL_SPAWN && lo.sel == i && lo.drag && lo.moved && lo.resize == LO_GRIP_BOX && LoSelRect(&rx, &ry, &rw, &rh))
        *bx = (f32)rx, *by = (f32)ry, *bw = (f32)rw, *bd = (f32)rh;
}
// Yaratik oyundaki gibi: bekleme karesi, tek resim ya da renkli govde; ince kutu carpisma, kirmizi cerceve sorun.
static void LoDrawCreature(int i) {
    const EdCreature* c = EdCreatureOf(i);
    f32 x, y, s, bx, by, bw, bd, rx, ry, rw, rh, z = lv.zoom;
    LoCreatureNow(i, &x, &y, &s);
    LoCreatureBox(i, &bx, &by, &bw, &bd);
    LoCreatureRect(i, &rx, &ry, &rw, &rh);
    if (c->kind == 2)
        LoBox(bx, by, bw, bd, 0x56B6C2, 1); // alan sablonu: oyunda gorunmez
    else if (c->drawn) {
        const EdStand* st = &c->st;
        f32 cx = (bx + bw * 0.5f - lv.pan_x) * z, feet = (by + bd - lv.pan_y) * z, kx = c->kx * s * z, ky = c->ky * s * z;
        mag_image_area = c->kx * s < 0.999f;
        mag_image_palette = c->palette;
        if (c->rotation != 0 || c->flip)
            MagDrawImageTransformed(st->image, st->sx, st->sy, st->fw, st->fh, st->px, st->py, cx, feet, c->rotation, kx, ky, c->flip);
        else
            MagDrawImageScaled(st->image, st->sx, st->sy, st->fw, st->fh, cx - st->px * kx, feet - st->py * ky, kx, ky);
        mag_image_area = false;
        mag_image_palette = 0;
        if (!lo.plain) LoBox(bx, by, bw, bd, 0xBFA77A, 1);
    } else {
        LoFill(rx, ry, rw, rh, c->color);
        if (c->kind == 1) LoFill(rx + 5 * s, ry + 6 * s, rw - 10 * s, 7 * s, 0x20272F); // motorun yuz seridi
        if (!lo.plain) LoBox(bx, by, bw, bd, 0xBFA77A, 1);
    }
    if (lo.plain) return;
    if (EdSpawnProblem(i)) LoBox(rx - 2, ry - 2, rw + 4, rh + 4, 0xE5534B, 2);
    if (lo.sel_kind == LO_SEL_TEMPLATE && EdFindAsset(ed_spawns[i].ref) == lo.sel) LoBox(rx - 2, ry - 2, rw + 4, rh + 4, 0xC9A25F, 1); // secili sablondan
}
// Cizim ve secim sirasi oyunla ayni (MagPropDrawOrder): once katman, sonra ayak cizgisi. Nesne: sirasi, yaratik:
// LO_CREATURE + sirasi. Katmanlar belge degisince okunur.
enum { LO_CREATURE = MAG_LAYOUT_LIMIT };
static int lo_order[LO_CREATURE + ED_SPAWN_LIMIT];
static signed char lo_layer[LO_CREATURE + ED_SPAWN_LIMIT];
static f32 lo_foot[LO_CREATURE + ED_SPAWN_LIMIT];
static int LoOrder(void) {
    static unsigned revision = 0xFFFFFFFFu;
    static int asset = -1, count = -1;
    int n = 0;
    if (revision != ed_revision || asset != ed.asset || count != ed.doc.count) {
        revision = ed_revision, asset = ed.asset, count = ed.doc.count;
        for (int i = 0; i < ed.doc.count; ++i) lo_layer[i] = (signed char)EdLayerOf(ed.extras, ed.doc.props[i].name);
    }
    for (int k = 0; k < ed.doc.count + ed_spawn_count; ++k) {
        int code = k < ed.doc.count ? k : LO_CREATURE + k - ed.doc.count, j = n;
        if (k < ed.doc.count)
            lo_foot[code] = (f32)(ed.doc.props[k].y + ed.doc.props[k].d);
        else {
            const EdCreature* c = EdCreatureOf(k - ed.doc.count);
            const EdSpawn* s = &ed_spawns[k - ed.doc.count];
            if (c->kind == 2) continue; // alan
            lo_layer[code] = (signed char)c->layer;
            lo_foot[code] = (f32)s->y + (c->kind == 1 ? 40.0f : c->d);
        }
        for (; j > 0; --j) {
            int q = lo_order[j - 1];
            if (!(lo_layer[q] > lo_layer[code] || (lo_layer[q] == lo_layer[code] && lo_foot[q] > lo_foot[code]))) break;
            lo_order[j] = q;
        }
        lo_order[j] = code;
        ++n;
    }
    return n;
}
// Nesne ya da yaratik oyuncunun onunde mi cizilir (feet: oyuncunun ayak cizgisi)?
static bool LoBeforePlayer(int code, f32 feet) {
    return lo_layer[code] > 0 || (lo_layer[code] == 0 && feet < lo_foot[code]);
}
// Secilenin isigi: secili isik kaydi ya da secili nesnenin/yaratigin/alanin tasidigi isik (ed_lv_records sirasi, -1 yok).
static int LoLightRow(void) {
    if (lo.sel_kind == LO_SEL_RECORD) return lo.sel < ed_lv_record_count && ed_lv_records[lo.sel].kind == ED_REC_LIGHT ? lo.sel : -1;
    const char* name = lo.sel_kind == LO_SEL_PROP && lo.sel < ed.doc.count      ? ed.doc.props[lo.sel].name
                       : lo.sel_kind == LO_SEL_SPAWN && lo.sel < ed_spawn_count ? ed_spawns[lo.sel].name
                       : lo.sel_kind == LO_SEL_AREA && lo.sel < ed_area_count   ? ed_areas[lo.sel].name
                                                                                : NULL;
    for (int i = 0; name && i < ed_lv_record_count; ++i)
        if (ed_lv_records[i].kind == ED_REC_LIGHT && !strcmp(ed_lv_records[i].name, name)) return i;
    return -1;
}
static int LoSnapRadius(f32 radius, int low, int high) { // 5'er piksel (Shift: 1)
    int step = shu.in.shift ? 1 : 5, v = (int)floorf(radius / (f32)step + 0.5f) * step;
    return v < low ? low : v > high ? high : v;
}
// Isigin merkezi ve yaricapi (tasinirken ve yaricapi suruklenirken yenisi).
static void LoLightNow(int row, f32* x, f32* y, int* radius) {
    const EdLvRecord* r = &ed_lv_records[row];
    f32 dx = 0, dy = 0;
    *x = (f32)r->x, *y = (f32)r->y, *radius = r->radius;
    if (!lo.drag || !lo.moved || row != LoLightRow()) return;
    if (LoDragShift(lo.sel_kind, &dx, &dy)) *x += dx, *y += dy;
    if (lo.resize == LO_GRIP_LIGHT) *radius = LoSnapRadius(hypotf(lo.cur_x - *x, lo.cur_y - *y), 10, 4000);
}
// Secili yaratigin devriyesi (ayak ortasindan ucuna) ya da bekci yaricapi.
static bool LoPatrolNow(f32* x, f32* y, int* dx, int* dy) {
    const EdCreature* c = lo.sel_kind == LO_SEL_SPAWN ? EdCreatureOf(lo.sel) : NULL;
    if (!c || c->behavior != 1) return false;
    f32 bx, by, bw, bd;
    LoCreatureBox(lo.sel, &bx, &by, &bw, &bd);
    *x = bx + bw * 0.5f, *y = by + bd * 0.5f;
    *dx = (int)c->bx, *dy = (int)c->by;
    if (lo.drag && lo.moved && lo.resize == LO_GRIP_PATROL)
        *dx = EdLvSnap((int)floorf(lo.cur_x - *x + 0.5f), lo.snap), *dy = EdLvSnap((int)floorf(lo.cur_y - *y + 0.5f), lo.snap);
    return true;
}
// Bolme duvarinin noktalari (tasinirken ve kosesi suruklenirken yenisi). Uc nokta parcasi boyunca gider (uzar, kisalir).
static EdLvRecord LoPartitionNow(int row) {
    EdLvRecord r = ed_lv_records[row];
    f32 dx, dy;
    if (lo.sel_kind != LO_SEL_RECORD || lo.sel != row || !lo.drag || !lo.moved) return r;
    if (LoDragShift(LO_SEL_RECORD, &dx, &dy))
        for (int k = 0; k < r.pts_n; ++k) r.pts[k * 2] = (short)(r.pts[k * 2] + (int)dx), r.pts[k * 2 + 1] = (short)(r.pts[k * 2 + 1] + (int)dy);
    else if (lo.resize == LO_GRIP_CORNER && lo.corner < r.pts_n) {
        int k = lo.corner, x = EdLvSnap((int)floorf(lo.cur_x + 0.5f), lo.snap), y = EdLvSnap((int)floorf(lo.cur_y + 0.5f), lo.snap);
        x = x < 0 ? 0 : x > ed.doc.width ? ed.doc.width : x, y = y < 0 ? 0 : y > ed.doc.height ? ed.doc.height : y;
        if (k == 0 || k == r.pts_n - 1) {
            int j = k ? k - 1 : 1;
            if (r.pts[k * 2] == r.pts[j * 2])
                x = r.pts[k * 2];
            else
                y = r.pts[k * 2 + 1];
        }
        (void)EdPartitionMove(&r, k, x, y);
    }
    return r;
}
static bool LoGuardNow(f32* x, f32* y, int* radius) {
    const EdCreature* c = lo.sel_kind == LO_SEL_SPAWN ? EdCreatureOf(lo.sel) : NULL;
    if (!c || c->behavior != 2) return false;
    f32 bx, by, bw, bd;
    LoCreatureBox(lo.sel, &bx, &by, &bw, &bd);
    *x = bx + bw * 0.5f, *y = by + bd, *radius = (int)c->bx;
    if (lo.drag && lo.moved && lo.resize == LO_GRIP_GUARD) *radius = LoSnapRadius(hypotf(lo.cur_x - *x, lo.cur_y - *y), 10, 10000);
    return true;
}
// Secili yaratigin kacis yolu (Eksikler 4). Duraklar ayak kutusunun sol ustu; ekranda ayak ortasi.
static void LoFleeClamp(int spawn, int* x, int* y) { // motor: ayak kutusu ve govdesi odanin icinde
    const EdCreature* c = EdCreatureOf(spawn);
    MagWallLook l = EdWallLook();
    f32 bx, by, bw, bd, top = l.top + (c->kind == 1 ? c->height * c->scale : 0);
    LoCreatureBox(spawn, &bx, &by, &bw, &bd);
    int x1 = (int)floorf((f32)ed.doc.width - l.side - bw), y1 = (int)floorf((f32)ed.doc.height - l.bottom - bd);
    *x = *x > x1 ? x1 : *x, *y = *y > y1 ? y1 : *y;
    *x = *x < (int)ceilf(l.side) ? (int)ceilf(l.side) : *x, *y = *y < (int)ceilf(top) ? (int)ceilf(top) : *y;
}
static bool LoFleeNow(EdFlee* f, f32* half_w, f32* half_d) {
    if (lo.sel_kind != LO_SEL_SPAWN || lo.sel >= ed_spawn_count) return false;
    *f = EdLvFlee(ed_spawns[lo.sel].name);
    if (!f->on) return false;
    f32 bx, by, bw, bd;
    LoCreatureBox(lo.sel, &bx, &by, &bw, &bd);
    *half_w = bw * 0.5f, *half_d = bd * 0.5f;
    if (lo.drag && lo.moved && lo.resize == LO_GRIP_FLEE && lo.corner < f->count) {
        int x = EdLvSnap((int)floorf(lo.cur_x + 0.5f), lo.snap) - (int)*half_w, y = EdLvSnap((int)floorf(lo.cur_y + 0.5f), lo.snap) - (int)*half_d;
        LoFleeClamp(lo.sel, &x, &y);
        f->x[lo.corner] = x, f->y[lo.corner] = y;
    }
    if (lo.drag && lo.moved && lo.resize == LO_GRIP_FLEE_RADIUS)
        f->radius = LoSnapRadius(hypotf(lo.cur_x - bx - *half_w, lo.cur_y - by - *half_d), 10, 10000);
    return true;
}
static void LoGripDot(f32 x, f32 y, u32 color) {
    LoRing(x, y, 6 / lv.zoom, color);
    Rect((x - lv.pan_x) * lv.zoom - 4, (y - lv.pan_y) * lv.zoom - 4, 8, 8, color);
}
// Odada "kayit ad ..." satiri var mi (tuval her karede sorar: adlar yalniz oda metni degisince okunur).
static bool LoRecordOn(const char* kind, const char* name) {
    static char text[ED_EXTRAS_BYTES], names[MAG_PIT_LIMIT + MAG_BREAK_LIMIT][40];
    static int count = -1;
    if (count < 0 || strcmp(text, ed.extras)) {
        strcpy_s(text, sizeof(text), ed.extras);
        count = 0;
        for (const char* p = text; *p;) {
            const char* end = strchr(p, '\n');
            char k[8] = "", n[32] = "";
            if ((!strncmp(p, "pit ", 4) || !strncmp(p, "break ", 6)) && count < (int)(sizeof(names) / sizeof(names[0])) &&
                sscanf_s(p, "%7s %31s", k, (unsigned)sizeof(k), n, (unsigned)sizeof(n)) == 2)
                sprintf_s(names[count++], sizeof(names[0]), "%s %s", k, n);
            if (!end) break;
            p = end + 1;
        }
    }
    char want[80];
    sprintf_s(want, sizeof(want), "%s %s", kind, name);
    for (int i = 0; i < count; ++i)
        if (!strcmp(names[i], want)) return true;
    return false;
}
static void LoGhostDraw(int room); // level_ghost.c (28.7)
static void LoGhostText(int room, char* out, size_t cap);
static void LoOverlay(void) {
    if (!ed.loaded) return;
    // Isi haritasi: odanin uzerine yari saydam.
    if (lo.heat && lo.heat_ok && lo.heat_image.pixels) {
        GameOffscreenBuffer* b = &lv.canvas;
        f32 z = lv.zoom;
        for (int y = 0; y < b->height; ++y) {
            f32 wy = (f32)y / z + lv.pan_y;
            if (wy < 0 || wy >= (f32)ed.doc.height) continue;
            int iy = (int)(wy / (f32)ed.doc.height * (f32)lo.heat_image.height);
            u32* row = (u32*)b->memory + (size_t)y * (size_t)b->width;
            for (int x = 0; x < b->width; ++x) {
                f32 wx = (f32)x / z + lv.pan_x;
                if (wx < 0 || wx >= (f32)ed.doc.width) continue;
                u32 h = lo.heat_image.pixels[(size_t)iy * (size_t)lo.heat_image.width +
                                             (size_t)(wx / (f32)ed.doc.width * (f32)lo.heat_image.width)];
                u32 c = row[x];
                row[x] = ((((c >> 16) & 255) + ((h >> 16) & 255)) / 2) << 16 | ((((c >> 8) & 255) + ((h >> 8) & 255)) / 2) << 8 |
                         (((c & 255) + (h & 255)) / 2);
            }
        }
    }
    if (lo.heat && ed.asset >= 0) { // 23.3b: oyuncu test kayitlari (konum soluk nokta, olum kirmizi x, takilma sari, birakma mavi, cokme mor x)
        EdPlaytestLoad(false);
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < ed_pt_count; ++i) {
                const EdPlayPoint* p = &ed_pt[i];
                if (p->room != ed.asset || (pass == 0) != (p->kind == ED_PT_POS)) continue;
                f32 sx = ((f32)p->x - lv.pan_x) * lv.zoom, sy = ((f32)p->y - lv.pan_y) * lv.zoom;
                if (p->kind == ED_PT_POS) {
                    Rect(sx - 1, sy - 1, 3, 3, 0x61AFEF);
                    continue;
                }
                u32 c = p->kind == ED_PT_DEATH ? 0xE5534B : p->kind == ED_PT_STUCK ? 0xE5C07B : p->kind == ED_PT_CRASH ? 0xC678DD : 0x8AB4FF;
                for (int k = -5; k <= 5; ++k) { // x: olum; kare: takilma/birakma
                    if (p->kind == ED_PT_DEATH || p->kind == ED_PT_CRASH)
                        Rect(sx + (f32)k - 1, sy + (f32)k - 1, 3, 3, c), Rect(sx + (f32)k - 1, sy - (f32)k - 1, 3, 3, c);
                    else
                        Rect(sx - 6, sy + (f32)k, 2, 1, c), Rect(sx + 5, sy + (f32)k, 2, 1, c), Rect(sx + (f32)k, sy - 6, 1, 2, c),
                            Rect(sx + (f32)k, sy + 5, 1, 2, c);
                }
            }
    }
    if (lo.ghost && ed.asset >= 0) LoGhostDraw(ed.asset);
    if (EdWallsOn()) { // duvarlar oyundaki gibi (stil, doku, kararma; 25.4e)
        MagWallLook wl = EdWallLook();
        MagWallView view = {-lv.pan_x * lv.zoom, -lv.pan_y * lv.zoom, lv.zoom};
        MagDrawWallsAt(&wl, (f32)ed.doc.width, (f32)ed.doc.height, &view);
        MagDrawWallsFrontAt(&wl, (f32)ed.doc.width, (f32)ed.doc.height, &view, false); // on duvar (nesneler ustunde kalir)
    }
    { // ic bolme duvarlari oyundaki gibi (25.4f) ve cizilmekte olan duvar
        static MagPartition parts[MAG_PARTITIONS];
        MagWallLook wl = EdWallLook();
        MagWallView view = {-lv.pan_x * lv.zoom, -lv.pan_y * lv.zoom, lv.zoom};
        int n = MagPartitionParseText(ed.extras, parts, MAG_PARTITIONS);
        for (int i = 0, at = 0; i < ed_lv_record_count; ++i) { // suruklenen duvar fareyle birlikte gider
            if (ed_lv_records[i].kind != ED_REC_PARTITION) continue;
            EdLvRecord r = LoPartitionNow(i);
            for (int k = 0; k + 1 < r.pts_n && at < n; ++k, ++at)
                parts[at] = (MagPartition){r.pts[k * 2], r.pts[k * 2 + 1], r.pts[k * 2 + 2], r.pts[k * 2 + 3], r.low};
        }
        if (n) MagDrawPartitionsAt(&wl, EdWallsOn(), parts, n, &view);
        if (lo.place == LO_PLACE_PARTITION && lo.wall_n > 0) {
            f32 t = MagPartitionThick(&wl, EdWallsOn()), k = 2 / lv.zoom;
            for (int i = 0; i < lo.wall_n; ++i) {
                f32 x0 = (f32)lo.wall_pts[i][0], y0 = (f32)lo.wall_pts[i][1], x1, y1;
                if (i + 1 < lo.wall_n)
                    x1 = (f32)lo.wall_pts[i + 1][0], y1 = (f32)lo.wall_pts[i + 1][1];
                else { // imlece kadar (eksen kilitli)
                    x1 = (f32)EdLvSnap((int)lo.cur_x, lo.snap), y1 = (f32)EdLvSnap((int)lo.cur_y, lo.snap);
                    if (fabsf(x1 - x0) >= fabsf(y1 - y0)) y1 = y0; else x1 = x0;
                }
                MagPartition p = {x0, y0, x1, y1};
                f32 bx, by, bw, bh;
                MagPartitionBox(&p, t, &bx, &by, &bw, &bh);
                LoBox(bx, by, bw, bh, 0xE5C07B, 2);
                LoFill(x0 - 3 * k, y0 - 3 * k, 6 * k, 6 * k, 0xE5C07B);
            }
        }
    }
    if (!lo.plain) LoBox(0, 0, (f32)ed.doc.width, (f32)ed.doc.height, 0x3A3A3A, 1);
    EdStructureRefresh();
    EdLvRecords();
    // Oda kosesi (boyut tutamaci); nesneler ve oyuncu oyundaki sirayla.
    if (!lo.plain) Rect(((f32)ed.doc.width - lv.pan_x) * lv.zoom - 6, ((f32)ed.doc.height - lv.pan_y) * lv.zoom - 6, 12, 12, 0x3A3A3A);
    f32 move_x, move_y, foot, unused[5];
    bool player_drawn = false;
    LoPlayerRect(&unused[0], &foot, &unused[1], &unused[2], &unused[3], &unused[4]);
    foot += 40 * EdPlayerView()->body;
    LoDragShift(LO_SEL_PROP, &move_x, &move_y);
    for (int n = LoOrder(), at = 0; at < n; ++at) {
        int i = lo_order[at];
        if (!player_drawn && LoBeforePlayer(i, foot)) {
            if (!lo.hidden || !lo.hidden("player")) LoDrawPlayer();
            player_drawn = true;
        }
        if (lo.hidden && lo.hidden(i >= LO_CREATURE ? ed_spawns[i - LO_CREATURE].name : ed.doc.props[i].name)) continue;
        if (EdHeld(i >= LO_CREATURE ? ed_spawns[i - LO_CREATURE].name : ed.doc.props[i].name) & ED_HELD_HIDE) continue; // editorde gizli
        if (i >= LO_CREATURE) {
            LoDrawCreature(i - LO_CREATURE);
            continue;
        }
        const MagLayoutProp* p = &ed.doc.props[i];
        // Motorla ayni: gorsel piksel olcegi x olcek, kutunun alt ortasina oturur; doner ve aynalanir.
        f32 k = lo.sel_kind == LO_SEL_PROP && lo.sel == i ? LoSpriteFactor() : 1;
        f32 bx, by, bw, bd, sx, sy, sw, sh;
        EdLvPropBox(i, &bx, &by, &bw, &bd);
        if (EdMarkCount() > 1 ? EdMarked(i) : lo.sel == i) bx += move_x, by += move_y; // surukleniyor
        f32 cx = bx + bw * 0.5f, bottom = by + bd;
        bw *= k, bd *= k;
        bx = cx - bw * 0.5f, by = bottom - bd;
        int image = p->sprite[0] ? MagLoadImage(p->sprite) : -1;
        const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
        if (im && EdLvSpriteRect(i, &sx, &sy, &sw, &sh)) {
            f32 s = mag_pixel_scale * EdLvPropScale(p->name) * k, angle = EdLvPropValue(p->name, "rotation", 0);
            if (lo.drag && lo.moved && lo.resize == LO_GRIP_ROTATE && lo.sel_kind == LO_SEL_PROP && lo.sel == i)
                angle = LoRotateNow();
            bool flip = EdLvPropValue(p->name, "flip", 0) != 0;
            mag_image_area = s < 0.999f; // kucultulmus nesne: oyundaki gibi
            mag_image_palette = (int)EdLvPropValue(p->name, "palette", 0);
            if (angle != 0 || flip)
                MagDrawImageTransformed(image, 0, 0, im->width, im->height, (f32)im->width * 0.5f, (f32)im->height,
                                        (cx - lv.pan_x) * lv.zoom, (bottom - lv.pan_y) * lv.zoom, angle, s * lv.zoom, s * lv.zoom,
                                        flip);
            else
                MagDrawImageScaled(image, 0, 0, im->width, im->height, (cx - (f32)im->width * s * 0.5f - lv.pan_x) * lv.zoom,
                                   (bottom - (f32)im->height * s - lv.pan_y) * lv.zoom, s * lv.zoom, s * lv.zoom);
            mag_image_area = false;
            mag_image_palette = 0;
        } else
            LoFill(bx, by, bw, bd, p->color);
        if (lo.plain) continue;
        LoBox(bx, by, bw, bd, 0xBFA77A, 1);
        if (EdLvPropValue(p->name, "low", 0) != 0) // alcak engel: kutunun ustunde ince cizgi
            for (f32 q = 0; q < bw; q += 8) LoFill(bx + q, by + bd * 0.5f, 4, 2 / lv.zoom, 0x98C379);
        if (LoRecordOn("break", p->name)) { // kirilabilir: kutuda catlak
            LoFill(bx + bw * 0.5f - 1, by + 2, 2 / lv.zoom, bd * 0.4f, 0xE5C07B);
            LoFill(bx + bw * 0.5f - 1 + 3, by + bd * 0.4f, 2 / lv.zoom, bd * 0.5f, 0xE5C07B);
        }
        if (EdMarked(i) && EdMarkCount() > 1) LoBox(bx - 3, by - 3, bw + 6, bd + 6, 0xC9A25F, 2); // grup
    }
    if (!player_drawn && (!lo.hidden || !lo.hidden("player"))) LoDrawPlayer();
    for (int i = 0; i < ed_area_count && !lo.plain; ++i) {
        const EdArea* a = &ed_areas[i];
        bool pit = LoRecordOn("pit", a->name);
        for (f32 k = 0; pit && k < (f32)(a->w + a->d); k += 12) { // cukur: egik tarama
            f32 x0 = fminf(k, (f32)a->w), y0 = k - x0, n = fminf(x0, (f32)a->d - y0);
            for (f32 s = 0; s < n; s += 4) LoFill((f32)a->x + x0 - s - 2, (f32)a->y + y0 + s, 2, 2, 0xE06C75);
        }
        LoBox((f32)a->x, (f32)a->y, (f32)a->w, (f32)a->d, pit ? 0xE06C75 : 0x56B6C2, 1);
    }
    for (int i = 0; i < ed_door_count; ++i) {
        int x, y, w, h;
        EdDoorRect(&ed_doors[i], &ed.doc, &x, &y, &w, &h);
        int image = ed_doors[i].image[0] ? MagLoadImage(ed_doors[i].image) : -1;
        const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
        if (im && im->width > 0 && im->height > 0) { // kapinin gorseli oyundaki gibi (25.7b)
            f32 ox, oy, s;
            MagDoorImageRect(ed_doors[i].side == 0 || ed_doors[i].side == 1, (f32)x, (f32)y, (f32)w, (f32)h, im->width, im->height, &ox, &oy, &s);
            MagDrawImageScaled(image, 0, 0, im->width, im->height, (ox - lv.pan_x) * lv.zoom, (oy - lv.pan_y) * lv.zoom, s * lv.zoom, s * lv.zoom);
        } else
            LoFill((f32)x, (f32)y, (f32)w, (f32)h, 0x866C4F);
    }
    if (lo.plain) return;
    for (int i = 0; i < ed_spawn_count; ++i)
        if (EdCreatureOf(i)->kind == 2) LoDrawCreature(i);
    for (int i = 0; i < ed_lv_record_count; ++i) {
        const EdLvRecord* r = &ed_lv_records[i];
        if (r->kind == ED_REC_LIGHT) {
            f32 lx, ly;
            int radius;
            LoLightNow(i, &lx, &ly, &radius);
            LoRing(lx, ly, (f32)radius, r->color);
            if (r->carried) LoFill(lx - 6, ly - 6, 12, 12, r->color); // nesnenin/yaratigin isigi: yalniz halka
        } else if (r->kind == ED_REC_PARTICLES) {
            for (int k = 0; k < 3; ++k) LoFill((f32)r->x - 9 + (f32)k * 7, (f32)r->y - 2 - (f32)(k % 2) * 6, 4, 4, 0xABB2BF);
        } else if (r->kind == ED_REC_CAMERA) {
            for (int k = 0; k * 24 < r->w; ++k) {
                LoFill((f32)(r->x + k * 24), (f32)r->y, 12, 2 / lv.zoom, 0xE5C07B);
                LoFill((f32)(r->x + k * 24), (f32)(r->y + r->h) - 2 / lv.zoom, 12, 2 / lv.zoom, 0xE5C07B);
            }
            for (int k = 0; k * 24 < r->h; ++k) {
                LoFill((f32)r->x, (f32)(r->y + k * 24), 2 / lv.zoom, 12, 0xE5C07B);
                LoFill((f32)(r->x + r->w) - 2 / lv.zoom, (f32)(r->y + k * 24), 2 / lv.zoom, 12, 0xE5C07B);
            }
        }
    }
    int x, y, w, h;
    if (LoSelRect(&x, &y, &w, &h)) {
        if (lo.drag && lo.moved && lo.sel_kind == LO_SEL_PROP && lo.resize == LO_GRIP_NONE && EdMarkCount() <= 1 && !shu.in.alt) { // hizalama
            if (lo.guide_x > -1e8f) LoFill(lo.guide_x - 0.5f / lv.zoom, 0, 1 / lv.zoom, (f32)ed.doc.height, 0xE06CB0);
            if (lo.guide_y > -1e8f) LoFill(0, lo.guide_y - 0.5f / lv.zoom, (f32)ed.doc.width, 1 / lv.zoom, 0xE06CB0);
            if (lo.gap_a >= 0 && lo.gap_b >= 0) { // esit aralik: iki boslukta isaret
                f32 ax, ay, aw, ad, bx2, by2, bw2, bd2, my = (f32)y + (f32)h * 0.5f;
                EdLvPropBox(lo.gap_a, &ax, &ay, &aw, &ad);
                EdLvPropBox(lo.gap_b, &bx2, &by2, &bw2, &bd2);
                LoFill(ax + aw, my, (f32)x - ax - aw, 2 / lv.zoom, 0xE06CB0);
                LoFill((f32)(x + w), my, bx2 - (f32)(x + w), 2 / lv.zoom, 0xE06CB0);
            }
        }
        if (lo.sel_kind == LO_SEL_START) { // oyuncu: gorunen cizimin cercevesi ve boy tutamaci
            f32 px, py, rx, ry, rw, rh;
            LoPlayerRect(&px, &py, &rx, &ry, &rw, &rh);
            LoBox(rx - 2, ry - 2, rw + 4, rh + 4, 0xC9A25F, 2);
            LoPlayerGrip(rx, ry, rw, rh, &px, &py);
            LoGripDot(px, py, 0xE5C07B);
        } else if (lo.sel_kind == LO_SEL_SPAWN) { // yaratik: gorunen cizimin cercevesi, boy kosesi, devriye, bekci
            const EdCreature* c = EdCreatureOf(lo.sel);
            f32 rx, ry, rw, rh, px, py;
            int dx, dy, radius;
            LoCreatureRect(lo.sel, &rx, &ry, &rw, &rh);
            if (LoGuardNow(&px, &py, &radius)) {
                LoRing(px, py, (f32)radius, 0xE06C75);
                LoGripDot(px - (f32)radius, py, 0xE06C75);
            }
            if (LoPatrolNow(&px, &py, &dx, &dy)) {
                f32 len = hypotf((f32)dx, (f32)dy);
                for (f32 k = 0; k < len; k += 12 / lv.zoom)
                    LoFill(px + (f32)dx * k / len - 1 / lv.zoom, py + (f32)dy * k / len - 1 / lv.zoom, 3 / lv.zoom, 3 / lv.zoom, 0x56B6C2);
                LoGripDot(px + (f32)dx, py + (f32)dy, 0x56B6C2);
            }
            EdFlee flee;
            f32 hw, hd;
            if (LoFleeNow(&flee, &hw, &hd)) { // kacis yolu: yaratiktan duraklara noktali cizgi, tetik halkasi
                f32 bx, by, bw, bd;
                LoCreatureBox(lo.sel, &bx, &by, &bw, &bd);
                f32 fx = bx + hw, fy = by + hd;
                LoRing(fx, fy, (f32)flee.radius, 0xC678DD);
                LoGripDot(fx + (f32)flee.radius, fy, 0xC678DD);
                for (int i = 0; i < flee.count; ++i) {
                    f32 tx = (f32)flee.x[i] + hw, ty = (f32)flee.y[i] + hd, len = hypotf(tx - fx, ty - fy);
                    for (f32 k = 0; k < len; k += 12 / lv.zoom)
                        LoFill(fx + (tx - fx) * k / len - 1 / lv.zoom, fy + (ty - fy) * k / len - 1 / lv.zoom, 3 / lv.zoom, 3 / lv.zoom, 0xC678DD);
                    LoGripDot(tx, ty, i == lo.corner ? 0xE5C07B : 0xC678DD);
                    fx = tx, fy = ty;
                }
            }
            LoBox(rx - 2, ry - 2, rw + 4, rh + 4, 0xC9A25F, 2);
            if (c->kind == 1 || c->drawn) LoGripDot(rx + rw, ry, 0xE5C07B);
        } else if (lo.sel_kind == LO_SEL_RECORD && ed_lv_records[lo.sel].kind == ED_REC_PARTITION) { // duvar: koseler
            EdLvRecord r = LoPartitionNow(lo.sel);
            for (int k = 0; k + 1 < r.pts_n; ++k) {
                MagPartition p = {r.pts[k * 2], r.pts[k * 2 + 1], r.pts[k * 2 + 2], r.pts[k * 2 + 3]};
                f32 bx, by, bw, bh;
                MagPartitionBox(&p, (f32)r.thick, &bx, &by, &bw, &bh);
                LoBox(bx, by, bw, bh, 0xC9A25F, 2);
            }
            for (int k = 0; k < r.pts_n; ++k) LoGripDot(r.pts[k * 2], r.pts[k * 2 + 1], 0xE5C07B);
        } else
            LoBox((f32)x - 2, (f32)y - 2, (f32)w + 4, (f32)h + 4, 0xC9A25F, 2);
        int light = LoLightRow(), radius;
        if (light >= 0) { // isigin yaricapi: halkanin sag kenari
            f32 lx, ly;
            LoLightNow(light, &lx, &ly, &radius);
            LoGripDot(lx + (f32)radius, ly, ed_lv_records[light].color);
        }
        if (lo.sel_kind == LO_SEL_PROP || lo.sel_kind == LO_SEL_AREA || lo.sel_kind == LO_SEL_ROOM ||
            (lo.sel_kind == LO_SEL_SPAWN && EdCreatureOf(lo.sel)->kind != 1) ||
            (lo.sel_kind == LO_SEL_RECORD && ed_lv_records[lo.sel].kind == ED_REC_CAMERA))
            Rect(((f32)(x + w) - lv.pan_x) * lv.zoom - 5, ((f32)(y + h) - lv.pan_y) * lv.zoom - 5, 10, 10,
                 0xC9A25F); // kutu tutamaci
        f32 sx, sy, sw, sh;
        if (lo.sel_kind == LO_SEL_PROP && EdLvSpriteRect(lo.sel, &sx, &sy, &sw, &sh)) { // gorsel cercevesi + olcek tutamaci
            f32 k = LoSpriteFactor(), cx = sx + sw * 0.5f, bottom = sy + sh;
            sw *= k, sh *= k;
            sx = cx - sw * 0.5f + move_x, sy = bottom - sh + move_y;
            LoBox(sx, sy, sw, sh, 0x8A7550, 1);
            LoGripDot(sx + sw, sy, 0xE5C07B);
            if (EdMarkCount() <= 1) { // dondurme tutamaci: gorselin ustunde daire, sapla bagli
                f32 hx = (sx + sw * 0.5f - lv.pan_x) * lv.zoom, hy = (sy - lv.pan_y) * lv.zoom - 22;
                Rect(hx, hy + 6, 1, 16, 0xE5C07B);
                for (int k2 = 0; k2 < 24; ++k2) {
                    f32 a = (f32)k2 * 6.2831853f / 24.0f;
                    Rect(hx + cosf(a) * 6 - 1, hy + sinf(a) * 6 - 1, 2, 2, 0xE5C07B);
                }
            }
        }
    }
    // Uzerine gelinen (ince cerceve), bant secimi, kamera gorusu.
    if (lo.hover_kind != LO_SEL_NONE && !(lo.hover_kind == lo.sel_kind && lo.hover_sel == lo.sel) && !lo.drag) {
        int keep_kind = lo.sel_kind, keep = lo.sel;
        lo.sel_kind = lo.hover_kind, lo.sel = lo.hover_sel;
        if (LoSelRect(&x, &y, &w, &h)) {
            f32 rx = (f32)x, ry = (f32)y, rw = (f32)w, rh = (f32)h;
            if (lo.sel_kind == LO_SEL_START) EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &rx, &ry, &rw, &rh);
            if (lo.sel_kind == LO_SEL_SPAWN) LoCreatureRect(lo.sel, &rx, &ry, &rw, &rh);
            LoBox(rx - 1, ry - 1, rw + 2, rh + 2, 0x8FA3B8, 1);
        }
        lo.sel_kind = keep_kind, lo.sel = keep;
    }
    if (lo.rubber && lo.drag) {
        f32 x0 = fminf(lo.rub_x0, lo.cur_x), y0 = fminf(lo.rub_y0, lo.cur_y);
        LoBox(x0, y0, fabsf(lo.cur_x - lo.rub_x0), fabsf(lo.cur_y - lo.rub_y0), 0x61AFEF, 1);
    }
    if (lo.camera_view) {
        f32 cx, cy, cw, ch;
        LoCameraView(&cx, &cy, &cw, &ch);
        for (f32 k2 = 0; k2 < cw; k2 += 24 / lv.zoom)
            LoFill(cx + k2, cy, 12 / lv.zoom, 2 / lv.zoom, 0x61AFEF),
                LoFill(cx + k2, cy + ch - 2 / lv.zoom, 12 / lv.zoom, 2 / lv.zoom, 0x61AFEF);
        for (f32 k2 = 0; k2 < ch; k2 += 24 / lv.zoom)
            LoFill(cx, cy + k2, 2 / lv.zoom, 12 / lv.zoom, 0x61AFEF),
                LoFill(cx + cw - 2 / lv.zoom, cy + k2, 2 / lv.zoom, 12 / lv.zoom, 0x61AFEF);
    }
}
