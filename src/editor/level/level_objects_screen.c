// Seviye Tasarimcisi ekrani: kipler, nesneler ve dunya (Asama 25.4b).
//
// Ust serit: Tilemap | Nesneler | Dunya kipleri; "Buradan oyna" (sonraki tik canli onizlemeyi o noktada baslatir) ve "Isi"
// (bot isi haritasi bindirmesi). Nesneler kipi: solda tuval (tilemap altta), sagda nesne paleti ve secilenin ozellikleri.
// Paletten bir sey secilip tuvale tiklanir; secili nesne surukleyerek tasinir, sag alt kosesinden boyutlanir (izgaraya
// yakalama acik/kapali). Ozellikler: nesne olcu ve olcek, sablon alanlari (tip ve secenek listesiyle; farki kaldir),
// isik yaricap/renk, parcacik turu, kapi hedefi, oda gorunumu (karanlik, vinyet, gren, piksel). Dunya kipi: odalar
// haritada kutu; surukle-birak yerini yazar ("map X Y"), Bagla ile iki oda arasina kapi cifti, Yeni oda.

enum {
    LO_PLACE_NONE,
    LO_PLACE_PROP,
    LO_PLACE_AREA,
    LO_PLACE_DOOR,
    LO_PLACE_LIGHT,
    LO_PLACE_CAMERA,
    LO_PLACE_PARTICLES,
    LO_PLACE_SPAWN,
    LO_PLACE_IMAGE, // 25.4d: gorselden nesne
    LO_PLACE_PARTITION, // 25.4f: ic bolme duvari (noktalar); lo.wall_low: alcak duvar
    LO_PLACE_PIT, // Eksikler 4: cukur (alan + pit)
    LO_PLACE_MIRROR, LO_PLACE_WATER, // Eksikler 16: ayna, su yansimasi (alan + mirror)
    LO_PLACE_FLEE // Eksikler 4: secili dusmanin kacis yoluna durak (lo.flee_name), Enter/Esc bitirir
};
enum { LO_SEL_NONE, LO_SEL_PROP, LO_SEL_SPAWN, LO_SEL_AREA, LO_SEL_DOOR, LO_SEL_RECORD, LO_SEL_START, LO_SEL_ROOM, LO_SEL_TEMPLATE };
static int li_wall_face; // ozellik panelinde secili duvar kenari (0 hepsi, 1+ MAG_FACE_*; 27.5g)
static bool li_wall_focus; // tuvalde duvara tiklandi: panel duvar bolumune kayar
// lo.resize: kutu kosesi, gorsel kosesi (olcek), dondurme; isik yaricapi, devriyenin ucu, bekcinin yaricapi, bolme
// duvarinin kosesi (lo.corner)
enum { LO_GRIP_NONE, LO_GRIP_BOX, LO_GRIP_SPRITE, LO_GRIP_ROTATE, LO_GRIP_LIGHT, LO_GRIP_PATROL, LO_GRIP_GUARD, LO_GRIP_CORNER,
       LO_GRIP_FLEE, LO_GRIP_FLEE_RADIUS }; // kacis yolunun duragi (lo.corner) ve tetik yaricapi
static struct {
    int place, place_arg;
    int sel_kind, sel;
    bool drag;
    int resize; // LO_GRIP_*
    bool moved, pv; // pv: surukleme canli onizleme karesinde
    f32 grab_x, grab_y, cur_x, cur_y;
    int ox, oy, ow, oh;
    int snap;
    bool play_here, heat, ghost;
    // dunya
    f32 wpan_x, wpan_y, wmx, wmy;
    int world_drag, world_from;
    bool world_connect, world_pan;
    ShRect world_rect;
    // isi haritasi
    int heat_room;
    MagImage heat_image;
    bool heat_ok;
    // bot bulgusundan gelis (27.6): oda acilinca bulgunun yerine en yakin nesne secilir, tuval oraya gider, isi acilir
    bool focus_want;
    int focus_room;
    f32 focus_x, focus_y;
    char focus_line[512]; // Sorunlar ve kullanimlardan gelis: oda dosyasinin satiri; oda acilinca satirin nesnesi secilir
    int focus_line_room;
    // 25.4d kolayliklar
    bool ready, camera_view, rubber, fit_pending;
    int panel_tab, image_scroll, list_scroll, palette_scroll, drag_asset, hover_kind, hover_sel, fit_room;
    char list_query[48], image_query[48]; // image_query: alttaki gorsel tarayicisinda arama
    f32 drag_from_x, drag_from_y, rub_x0, rub_y0, rot_base;
    ShRect image_rects[256];
    f32 guide_x, guide_y; // 25.4f: suruklerken hizalama cizgileri (dunya), esit aralikta komsular
    int gap_a, gap_b;
    int wall_pts[16][2], wall_n; // cizilen bolme duvarinin noktalari
    int img_sel; // 25.7b: Gorseller sekmesinde secili gorsel + 1 (0 yok; kirp, parcalara ayir)
    bool rclick; // 25.11b: sag tik (surukleme degil) -> davranis menusu
    f32 rcx, rcy;
    char menu_object[32];
    int menu_kinds[16], menu_count;
    // 27.5b dunya: yakinlastirma (0 = 1), secili baglanti (iki oda icerigi), sag tik menusu / sag surukleme kaydirma
    f32 wzoom;
    int wfloor; // Dunya'da gorunen kat
    bool wlink, wrclick, wpanning;
    int wlink_a, wlink_b, wmenu_kind, wmenu_room, wmenu_a, wmenu_b, wmenu_act[24];
    f32 wrx, wry, wpx, wpy, wmenu_x, wmenu_y;
    int corner; // LO_GRIP_CORNER: suruklenen nokta; LO_GRIP_FLEE: durak
    bool wall_low; // cizilen bolme duvari alcak engel
    char flee_name[32]; // LO_PLACE_FLEE: yolu cizilen dusman
    bool plain; // sinematik: yalniz oyunda gorunenler (cerceve, alan, isaret yok)
    bool (*hidden)(const char* name); // sinematik: gizlenmis nesne
    char tpl_id[64], tpl_from[32]; // LO_SEL_TEMPLATE: sablonun kimligi (siralar kayar) ve gelinen yaratik ("geri don")
} lo = {0, 0,  0,     -1,    false, false, false, false, 0,  0,  0,     0,     0,   0, 0,
        0, 16, false, false, 0,     0,     0,     0,     -1, -1, false, false, {0}, -1, .focus_line_room = -1};

static bool lo_goto_stats; // seviye paneli: Veritabani -> Statlar
static bool lo_goto_regions; // seviye paneli: Veritabani -> Bolgeler
static int lo_goto_cinema = -1; // odanin ara sahnesini Sinematik'te ac
static int EdRoomCinemaAdd(void); // cinema/editor_cinema.c
static int lo_goto_anim = -1; // oyuncu: animasyonunu Animatorde ac (shell.c rolu degistirir)
static int lo_goto_room = -1; // kapi: goturdugu odayi ac (LvLevelScreen secimi degistirir)
static bool lo_pick_preview; // tik onizleme karesinde: oyuncu yalniz baslangic kutusundan (karakterin ustu oyunun tikidir)
static void LoDelete(void);
static void LoSelectTemplate(int asset, const char* from); // sablon sagda duzenlenir
static void LoCameraView(f32* x, f32* y, f32* w, f32* h); // level_ease.c (25.4d)
static int LoPlaceImage(int asset, f32 wx, f32 wy);

// --- Isi haritasi (bot calismalarindan: <proje>/build/bots/heat_<oda>.png ya da build/bots/...) ------------------------
static bool LoHeat(int room) {
    if (lo.heat_room == room) return lo.heat_ok;
    lo.heat_room = room;
    lo.heat_ok = false;
    wchar_t path[1300];
    const char* id = ed.project.entries[room].id;
    swprintf_s(path, 1300, L"%ls\\..\\build\\bots\\heat_%hs.png", mag_editor_root, id);
    lo.heat_ok = EdLoadPng(path, &lo.heat_image);
    if (!lo.heat_ok) {
        swprintf_s(path, 1300, L"build\\bots\\heat_%hs.png", id);
        lo.heat_ok = EdLoadPng(path, &lo.heat_image);
    }
    return lo.heat_ok;
}

// --- Tuval ustu: nesneler ------------------------------------------------------------------------------------------------
static f32 LoWorldX(f32 mx) {
    return (mx - lv.canvas_rect.x) / lv.zoom + lv.pan_x;
}
static f32 LoWorldY(f32 my) {
    return (my - lv.canvas_rect.y) / lv.zoom + lv.pan_y;
}
static void LoBox(f32 x, f32 y, f32 w, f32 h, u32 color, int thick) { // dunya dikdortgeni, tuvalde cerceve
    f32 z = lv.zoom, sx = (x - lv.pan_x) * z, sy = (y - lv.pan_y) * z, sw = w * z, sh = h * z, t = (f32)thick;
    Rect(sx, sy, sw, t, color);
    Rect(sx, sy + sh - t, sw, t, color);
    Rect(sx, sy, t, sh, color);
    Rect(sx + sw - t, sy, t, sh, color);
}
static void LoFill(f32 x, f32 y, f32 w, f32 h, u32 color) {
    Rect((x - lv.pan_x) * lv.zoom, (y - lv.pan_y) * lv.zoom, w * lv.zoom, h * lv.zoom, color);
}
static void LoRing(f32 cx, f32 cy, f32 radius, u32 color) {
    for (int k = 0; k < 48; ++k) {
        f32 a = (f32)k * 6.2831853f / 48.0f;
        LoFill(cx + cosf(a) * radius - 2, cy + sinf(a) * radius - 2, 4 / lv.zoom, 4 / lv.zoom, color);
    }
}
// Oyuncunun boy tutamaci: cizimde ayak sabit, sag ust kose; animasyonsuz kutuda sol ust sabit, sag alt kose. %1 adim
// (Shift %5). Donus: yeni yuzde.
static void LoPlayerGrip(f32 sx, f32 sy, f32 sw, f32 sh, f32* gx, f32* gy) {
    *gx = sx + sw, *gy = EdPlayerView()->drawn ? sy : sy + sh;
}
static int LoPlayerPercent(void) {
    int now = EdPlayerSize();
    if (!(lo.drag && lo.moved && lo.resize == LO_GRIP_SPRITE && lo.sel_kind == LO_SEL_START)) return now;
    f32 sx, sy, sw, sh, feet = (f32)ed.doc.y + 40 * EdPlayerView()->body;
    EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &sx, &sy, &sw, &sh);
    if (feet - sy < 1) return now;
    f32 k = EdPlayerView()->drawn ? (feet - lo.cur_y) / (feet - sy) : fmaxf((lo.cur_x - sx) / sw, (lo.cur_y - sy) / sh);
    int step = shu.in.shift ? 5 : 1, v = (int)floorf((f32)now * k / (f32)step + 0.5f) * step;
    return v < 25 ? 25 : v > 800 ? 800 : v;
}
// Yaratigin boyu (koseden surukleniyorsa yeni boyu): ayak sabit, ust kenar fareyle; %1 adim, Shift %5.
static int LoSpawnPercent(void) {
    const EdCreature* c = lo.sel_kind == LO_SEL_SPAWN ? EdCreatureOf(lo.sel) : NULL;
    if (!c) return 100;
    int now = EdCreaturePercent(c);
    if (!(lo.drag && lo.moved && lo.resize == LO_GRIP_SPRITE)) return now;
    f32 bx, by, bw, bd, rx, ry, rw, rh;
    EdCreatureBox(c, c->scale, (f32)ed_spawns[lo.sel].x, (f32)ed_spawns[lo.sel].y, &bx, &by, &bw, &bd);
    EdCreatureRect(c, c->scale, (f32)ed_spawns[lo.sel].x, (f32)ed_spawns[lo.sel].y, &rx, &ry, &rw, &rh);
    f32 feet = by + bd;
    if (feet - ry < 1) return now;
    int step = shu.in.shift ? 5 : 1, v = (int)floorf((f32)now * (feet - ry - (lo.cur_y - lo.grab_y)) / (feet - ry) / (f32)step + 0.5f) * step;
    return v < 25 ? 25 : v > 800 ? 800 : v;
}
// Gorsel tutamaciyla olcek carpani (gorselin alti sabit; ust kenar fareyle).
static f32 LoSpriteFactor(void) {
    f32 sx, sy, sw, sh;
    if (lo.sel_kind == LO_SEL_START) return (f32)LoPlayerPercent() / (f32)EdPlayerSize();
    if (!(lo.drag && lo.moved && lo.resize == LO_GRIP_SPRITE && lo.sel_kind == LO_SEL_PROP) ||
        !EdLvSpriteRect(lo.sel, &sx, &sy, &sw, &sh) || sh < 1)
        return 1;
    f32 k = (sy + sh - lo.cur_y) / sh, s = EdLvPropScale(ed.doc.props[lo.sel].name);
    if (s * k < 0.25f) k = 0.25f / s;
    if (s * k > 8) k = 8 / s;
    return k;
}
// Dondurme tutamaciyla aci: donme noktasi (kutunun alt ortasi) etrafinda fare; 15 derece adim (Shift ile serbest).
static f32 LoRotateNow(void) {
    if (lo.sel_kind != LO_SEL_PROP || lo.sel >= ed.doc.count) return 0;
    f32 bx, by, bw, bd;
    EdLvPropBox(lo.sel, &bx, &by, &bw, &bd);
    f32 px = bx + bw * 0.5f, py = by + bd;
    f32 a0 = atan2f(lo.grab_y - py, lo.grab_x - px), a1 = atan2f(lo.cur_y - py, lo.cur_x - px);
    f32 a = lo.rot_base + atan2f(sinf(a1 - a0), cosf(a1 - a0)) / 0.0174532925f;
    if (!shu.in.shift) a = floorf(a / 15.0f + 0.5f) * 15.0f;
    while (a > 180) a -= 360;
    while (a <= -180) a += 360;
    return a;
}
// Suruklenen nesne digerleriyle hizalanir (25.4f): dikey orta cizgi, ust ya da alt kenar; ayni sirada iki komsu
// arasinda esit aralik (duvara tablo dizerken). Yakinlik ekranda 6 piksel; Alt basiliyken kapali. Cizgiler LoOverlay'de.
static void LoAlign(int* x, int* y, int w, int h) {
    lo.guide_x = lo.guide_y = -1e9f, lo.gap_a = lo.gap_b = -1;
    f32 near_d = 6 / lv.zoom, best_x = near_d, best_y = near_d;
    int nx = *x, ny = *y, left = -1, right = -1;
    f32 lx = -1e9f, rx = 1e9f;
    for (int j = 0; j < ed.doc.count; ++j) {
        if (j == lo.sel) continue;
        f32 bx, by, bw, bd;
        EdLvPropBox(j, &bx, &by, &bw, &bd);
        f32 dc = (bx + bw * 0.5f) - ((f32)*x + (f32)w * 0.5f), dt = by - (f32)*y, db = (by + bd) - ((f32)*y + (f32)h);
        if (fabsf(dc) < best_x) best_x = fabsf(dc), nx = (int)floorf((f32)*x + dc + 0.5f), lo.guide_x = bx + bw * 0.5f;
        if (fabsf(dt) < best_y) best_y = fabsf(dt), ny = (int)floorf((f32)*y + dt + 0.5f), lo.guide_y = by;
        if (fabsf(db) < best_y) best_y = fabsf(db), ny = (int)floorf((f32)*y + db + 0.5f), lo.guide_y = by + bd;
        if (by < (f32)(*y + h) && by + bd > (f32)*y) { // ayni sira: en yakin sol ve sag komsu
            if (bx + bw <= (f32)*x + 0.5f && bx + bw > lx) lx = bx + bw, left = j;
            if (bx >= (f32)(*x + w) - 0.5f && bx < rx) rx = bx, right = j;
        }
    }
    if (left >= 0 && right >= 0) { // esit aralik: iki bosluk esit
        f32 mid = (lx + rx - (f32)w) * 0.5f;
        if (fabsf(mid - (f32)*x) < near_d) nx = (int)floorf(mid + 0.5f), lo.gap_a = left, lo.gap_b = right, lo.guide_x = -1e9f;
    }
    *x = nx, *y = ny;
}
// Secilenin dunya dikdortgeni (suruklenirken yeni yeri). Nesnede olcekli kutu.
static bool LoSelRect(int* x, int* y, int* w, int* h) {
    if (lo.sel_kind == LO_SEL_PROP && lo.sel < ed.doc.count) {
        f32 bx, by, bw, bd;
        EdLvPropBox(lo.sel, &bx, &by, &bw, &bd);
        *x = (int)floorf(bx + 0.5f), *y = (int)floorf(by + 0.5f), *w = (int)floorf(bw + 0.5f), *h = (int)floorf(bd + 0.5f);
    } else if (lo.sel_kind == LO_SEL_SPAWN && lo.sel < ed_spawn_count) {
        const EdSpawn* s = &ed_spawns[lo.sel];
        const EdCreature* c = EdCreatureOf(lo.sel);
        *w = s->w > 0 ? s->w : 30, *h = s->d > 0 ? s->d : 12;
        *x = s->x, *y = s->y;
        if (c->kind != 1) { // nesne ve alan sablonu: olcekli kutu (tutamaci var)
            f32 bx, by, bw, bd;
            EdCreatureBox(c, c->scale, (f32)s->x, (f32)s->y, &bx, &by, &bw, &bd);
            *x = (int)floorf(bx + 0.5f), *y = (int)floorf(by + 0.5f), *w = (int)floorf(bw + 0.5f), *h = (int)floorf(bd + 0.5f);
        }
    } else if (lo.sel_kind == LO_SEL_AREA && lo.sel < ed_area_count) {
        const EdArea* a = &ed_areas[lo.sel];
        *x = a->x, *y = a->y, *w = a->w, *h = a->d;
    } else if (lo.sel_kind == LO_SEL_DOOR && lo.sel < ed_door_count)
        EdDoorRect(&ed_doors[lo.sel], &ed.doc, x, y, w, h);
    else if (lo.sel_kind == LO_SEL_RECORD && lo.sel < ed_lv_record_count) {
        const EdLvRecord* r = &ed_lv_records[lo.sel];
        if (r->kind == ED_REC_CAMERA || r->kind == ED_REC_PARTITION)
            *x = r->x, *y = r->y, *w = r->w, *h = r->h;
        else
            *x = r->x - 12, *y = r->y - 12, *w = 24, *h = 24;
    } else if (lo.sel_kind == LO_SEL_START)
        *x = ed.doc.x, *y = ed.doc.y, *w = (int)(30 * EdPlayerView()->body + 0.5f), *h = (int)(40 * EdPlayerView()->body + 0.5f); // oyuncunun kutusu
    else if (lo.sel_kind == LO_SEL_ROOM)
        *x = 0, *y = 0, *w = ed.doc.width, *h = ed.doc.height;
    else
        return false;
    if (lo.drag && lo.moved) {
        if (lo.resize >= LO_GRIP_ROTATE) { // aci ve yaricaplar: yer degismez
        } else if (lo.resize == LO_GRIP_BOX) {
            *w = lo.ow + (int)(lo.cur_x - lo.grab_x);
            *h = lo.oh + (int)(lo.cur_y - lo.grab_y);
            if (lo.snap > 1) *w = EdLvSnap(*x + *w, lo.snap) - *x, *h = EdLvSnap(*y + *h, lo.snap) - *y;
            int low_w = lo.sel_kind == LO_SEL_ROOM ? 64 : 8, low_h = lo.sel_kind == LO_SEL_ROOM ? 64 : 4;
            if (*w < low_w) *w = low_w;
            if (*h < low_h) *h = low_h;
        } else if (lo.resize == LO_GRIP_SPRITE && (lo.sel_kind == LO_SEL_START || lo.sel_kind == LO_SEL_SPAWN)) { // LoPlayerRect, LoCreatureNow
        } else if (lo.resize == LO_GRIP_SPRITE) {
            f32 k = LoSpriteFactor(), nw = (f32)lo.ow * k, nh = (f32)lo.oh * k;
            *x = (int)((f32)lo.ox + ((f32)lo.ow - nw) * 0.5f), *y = (int)((f32)lo.oy + (f32)lo.oh - nh);
            *w = (int)nw, *h = (int)nh;
        } else if (lo.sel_kind != LO_SEL_ROOM) {
            *x = EdLvSnap(lo.ox + (int)(lo.cur_x - lo.grab_x), lo.snap);
            *y = EdLvSnap(lo.oy + (int)(lo.cur_y - lo.grab_y), lo.snap);
            if (lo.sel_kind == LO_SEL_PROP && EdMarkCount() <= 1 && !shu.in.alt) LoAlign(x, y, *w, *h);
            if (lo.sel_kind == LO_SEL_SPAWN && ed_spawns[lo.sel].resolved) { // duvarin icine girmez
                EdSpawn s = ed_spawns[lo.sel];
                s.x += *x - lo.ox, s.y += *y - lo.oy;
                EdSpawnInside(&s);
                *x = lo.ox + s.x - ed_spawns[lo.sel].x, *y = lo.oy + s.y - ed_spawns[lo.sel].y;
            }
            if (lo.sel_kind == LO_SEL_RECORD && ed_lv_records[lo.sel].kind == ED_REC_PARTITION) // duvar: kayma izgaraya (noktalar izgarada kalir)
                *x = lo.ox + EdLvSnap((int)(lo.cur_x - lo.grab_x), lo.snap), *y = lo.oy + EdLvSnap((int)(lo.cur_y - lo.grab_y), lo.snap);
        }
    }
    return true;
}
// Tasima surerken secilenin kaymasi (cizim fareyle birlikte gider; birakinca yazilir).
static bool LoDragShift(int kind, f32* dx, f32* dy) {
    int x, y, w, h;
    *dx = *dy = 0;
    if (!(lo.drag && lo.moved && !lo.rubber && lo.resize == LO_GRIP_NONE && lo.sel_kind == kind) || !LoSelRect(&x, &y, &w, &h)) return false;
    *dx = (f32)(x - lo.ox), *dy = (f32)(y - lo.oy);
    return true;
}
#include "level_canvas_draw.c" // tuvalin cizimi (LoOrder, LoOverlay)
// Secilenin tutamaci: gorsel kosesi (olcek; kutu da buyur) ya da kutu kosesi (yalniz carpisma kutusu).
static int LoHandleAt(f32 wx, f32 wy) {
    int x, y, w, h;
    f32 grip = 8 / lv.zoom, sx, sy, sw, sh;
    if (!LoSelRect(&x, &y, &w, &h)) return LO_GRIP_NONE;
    if (lo.sel_kind == LO_SEL_START) {
        EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &sx, &sy, &sw, &sh);
        f32 gx, gy;
        LoPlayerGrip(sx, sy, sw, sh, &gx, &gy);
        return fabsf(wx - gx) <= grip && fabsf(wy - gy) <= grip ? LO_GRIP_SPRITE : LO_GRIP_NONE;
    }
    if (lo.sel_kind == LO_SEL_SPAWN) {
        const EdCreature* c = EdCreatureOf(lo.sel);
        f32 px, py;
        int dx, dy, radius;
        LoCreatureRect(lo.sel, &sx, &sy, &sw, &sh);
        if ((c->kind == 1 || c->drawn) && fabsf(wx - (sx + sw)) <= grip && fabsf(wy - sy) <= grip) return LO_GRIP_SPRITE;
        if (LoPatrolNow(&px, &py, &dx, &dy) && fabsf(wx - px - (f32)dx) <= grip && fabsf(wy - py - (f32)dy) <= grip) return LO_GRIP_PATROL;
        if (LoGuardNow(&px, &py, &radius) && fabsf(wx - px + (f32)radius) <= grip && fabsf(wy - py) <= grip) return LO_GRIP_GUARD;
        EdFlee flee;
        f32 hw, hd;
        if (LoFleeNow(&flee, &hw, &hd)) {
            for (int i = flee.count - 1; i >= 0; --i)
                if (fabsf(wx - (f32)flee.x[i] - hw) <= grip && fabsf(wy - (f32)flee.y[i] - hd) <= grip) {
                    lo.corner = i;
                    return LO_GRIP_FLEE;
                }
            LoCreatureBox(lo.sel, &sx, &sy, &sw, &sh);
            if (fabsf(wx - sx - hw - (f32)flee.radius) <= grip && fabsf(wy - sy - hd) <= grip) return LO_GRIP_FLEE_RADIUS;
        }
    }
    if (lo.sel_kind == LO_SEL_RECORD && ed_lv_records[lo.sel].kind == ED_REC_PARTITION) {
        const EdLvRecord* r = &ed_lv_records[lo.sel];
        for (int k = 0; k < r->pts_n; ++k)
            if (fabsf(wx - r->pts[k * 2]) <= grip && fabsf(wy - r->pts[k * 2 + 1]) <= grip) {
                lo.corner = k;
                return LO_GRIP_CORNER;
            }
        return LO_GRIP_NONE;
    }
    int light = EdMarkCount() <= 1 ? LoLightRow() : -1;
    if (light >= 0) {
        f32 lx, ly;
        int radius;
        LoLightNow(light, &lx, &ly, &radius);
        if (fabsf(wx - lx - (f32)radius) <= grip && fabsf(wy - ly) <= grip) return LO_GRIP_LIGHT;
    }
    if (lo.sel_kind == LO_SEL_PROP && EdMarkCount() <= 1 && EdLvSpriteRect(lo.sel, &sx, &sy, &sw, &sh)) {
        if (fabsf(wx - (sx + sw * 0.5f)) <= grip && fabsf(wy - (sy - 22 / lv.zoom)) <= grip)
            return LO_GRIP_ROTATE; // ustteki daire
        if (fabsf(wx - (sx + sw)) <= grip && fabsf(wy - sy) <= grip) return LO_GRIP_SPRITE;
    }
    if (!(lo.sel_kind == LO_SEL_PROP || lo.sel_kind == LO_SEL_AREA || (lo.sel_kind == LO_SEL_SPAWN && EdCreatureOf(lo.sel)->kind != 1) ||
          (lo.sel_kind == LO_SEL_RECORD && ed_lv_records[lo.sel].kind == ED_REC_CAMERA)))
        return LO_GRIP_NONE;
    return fabsf(wx - (f32)(x + w)) <= grip && fabsf(wy - (f32)(y + h)) <= grip ? LO_GRIP_BOX : LO_GRIP_NONE;
}
static void LoPickInto(f32 wx, f32 wy);
// Nesne o noktada yaratigi orter mi: gorselin dolu pikseli; gorselsiz nesnede kutusu.
static bool LoPropCovers(int i, f32 wx, f32 wy) {
    f32 x, y, w, h;
    if (!EdLayerPickable(ed.doc.props[i].name)) return false;
    const MagImage* im = ed.doc.props[i].sprite[0] ? MagImageAt(MagLoadImage(ed.doc.props[i].sprite)) : NULL;
    if (!im || !EdLvSpriteRect(i, &x, &y, &w, &h) || w <= 0 || h <= 0) {
        EdLvPropBox(i, &x, &y, &w, &h);
        return wx >= x && wy >= y && wx < x + w && wy < y + h;
    }
    int u = (int)floorf((wx - x) * (f32)im->width / w), v = (int)floorf((wy - y) * (f32)im->height / h);
    return u >= 0 && v >= 0 && u < im->width && v < im->height && (im->pixels[(size_t)v * (size_t)im->width + (size_t)u] >> 24) >= 40;
}
// Noktada gorunen yaratik (onunde baska bir sey yoksa) ya da -1.
static int LoCreatureAt(f32 wx, f32 wy) {
    f32 feet = (f32)ed.doc.y + 40 * EdPlayerView()->body;
    for (int k = LoOrder() - 1; k >= 0; --k) {
        int code = lo_order[k];
        if (code < LO_CREATURE) {
            if (LoPropCovers(code, wx, wy)) return -1;
            continue;
        }
        int i = code - LO_CREATURE;
        if (EdHeld(ed_spawns[i].name)) continue; // kilitli ya da gizli
        if (!EdCreatureAt(EdCreatureOf(i), (f32)ed_spawns[i].x, (f32)ed_spawns[i].y, wx, wy)) continue;
        if (!lo_pick_preview && !LoBeforePlayer(code, feet) && EdPlayerAt((f32)ed.doc.x, (f32)ed.doc.y, wx, wy)) return -1;
        return i;
    }
    return -1;
}
// Noktadaki sey (secimi degistirmez): kayit, baslangic, yaratik, kapi, nesne, alan sirasiyla.
static void LoHitTest(f32 wx, f32 wy, int* kind, int* index) {
    int saved_kind = lo.sel_kind, saved = lo.sel;
    lo.sel_kind = LO_SEL_NONE;
    lo.sel = -1;
    LoPickInto(wx, wy);
    *kind = lo.sel_kind, *index = lo.sel;
    lo.sel_kind = saved_kind, lo.sel = saved;
}
static void LoPickInto(f32 wx, f32 wy) {
    for (int i = ed_lv_record_count - 1; i >= 0; --i) {
        const EdLvRecord* r = &ed_lv_records[i];
        bool hit = r->kind == ED_REC_CAMERA
                       ? wx >= r->x && wy >= r->y && wx < r->x + r->w && wy < r->y + r->h &&
                             (wx < r->x + 16 || wy < r->y + 16 || wx > r->x + r->w - 16 || wy > r->y + r->h - 16)
                       : r->kind != ED_REC_SET_SCALE && r->kind != ED_REC_PARTITION && (r->kind != ED_REC_LIGHT || r->carried) && fabsf(wx - (f32)r->x) <= 12 && fabsf(wy - (f32)r->y) <= 12;
        for (int k = 0; r->kind == ED_REC_PARTITION && k + 1 < r->pts_n && !hit; ++k) { // ayak izi ya da ustundeki yuz/kapak
            MagPartition p = {r->pts[k * 2], r->pts[k * 2 + 1], r->pts[k * 2 + 2], r->pts[k * 2 + 3]};
            f32 bx, by, bw, bh;
            MagPartitionBox(&p, (f32)r->thick, &bx, &by, &bw, &bh);
            hit = wx >= bx && wx < bx + bw && wy >= by - (f32)r->height && wy < by + bh;
        }
        if (hit) {
            lo.sel_kind = LO_SEL_RECORD;
            lo.sel = i;
            return;
        }
    }
    f32 body = EdPlayerView()->body;
    if (wx >= (f32)ed.doc.x && wy >= (f32)ed.doc.y && wx < (f32)ed.doc.x + 30 * body && wy < (f32)ed.doc.y + 40 * body) {
        lo.sel_kind = LO_SEL_START; // oyuncunun baslangici
        lo.sel = 0;
        return;
    }
    int s = LoCreatureAt(wx, wy);
    if (s >= 0) {
        lo.sel_kind = LO_SEL_SPAWN;
        lo.sel = s;
        return;
    }
    int d = EdHitDoor(wx, wy);
    if (d >= 0) {
        lo.sel_kind = LO_SEL_DOOR;
        lo.sel = d;
        return;
    }
    int p = -1, n = LoOrder(); // ustte cizilen once
    for (int k = n - 1; k >= 0 && p < 0; --k) { // olcekli kutu; sonra gorunen gorsel
        int i = lo_order[k];
        if (i >= LO_CREATURE || !EdLayerPickable(ed.doc.props[i].name)) continue;
        f32 bx, by, bw, bd;
        EdLvPropBox(i, &bx, &by, &bw, &bd);
        if (wx >= bx && wx < bx + bw && wy >= by - 8 && wy < by + bd) p = i;
    }
    for (int k = n - 1; k >= 0 && p < 0; --k) {
        f32 sx, sy, sw, sh;
        int i = lo_order[k];
        if (i < LO_CREATURE && EdLayerPickable(ed.doc.props[i].name) && EdLayerOf(ed.extras, ed.doc.props[i].name) >= 0 && // arka katman (zemin) gorselinden degil
            EdLvSpriteRect(i, &sx, &sy, &sw, &sh) && wx >= sx && wx < sx + sw &&
            wy >= sy && wy < sy + sh)
            p = i;
    }
    // Oyuncunun cizimi (saydam yerleri degil): onunde duran nesne yoksa oyuncu.
    if (!lo_pick_preview && !(p >= 0 && LoBeforePlayer(p, (f32)ed.doc.y + 40 * body)) &&
        EdPlayerAt((f32)ed.doc.x, (f32)ed.doc.y, wx, wy)) {
        lo.sel_kind = LO_SEL_START;
        lo.sel = 0;
        return;
    }
    if (p >= 0) {
        lo.sel_kind = LO_SEL_PROP;
        lo.sel = p;
        return;
    }
    for (int i = ed_spawn_count - 1; i >= 0; --i) { // alan sablonundan yaratik
        const EdCreature* c = EdCreatureOf(i);
        if (c->kind != 2 || !EdCreatureAt(c, (f32)ed_spawns[i].x, (f32)ed_spawns[i].y, wx, wy)) continue;
        lo.sel_kind = LO_SEL_SPAWN;
        lo.sel = i;
        return;
    }
    int a = EdHitArea(wx, wy);
    if (a >= 0) {
        lo.sel_kind = LO_SEL_AREA;
        lo.sel = a;
        return;
    }
    if (EdWallsOn()) { // duvar bandi: panelde o kenar acilir (27.5g)
        MagWallLook l = EdWallLook();
        f32 W = (f32)ed.doc.width, H = (f32)ed.doc.height, front = MagFaceHeight(&l, MAG_FACE_FRONT, 0);
        int face = wy < l.top ? MAG_FACE_BACK + 1 : wy > H - l.bottom - front ? MAG_FACE_FRONT + 1 : wx < l.side ? MAG_FACE_LEFT + 1
                   : wx > W - l.side ? MAG_FACE_RIGHT + 1 : 0;
        if (face && wx >= 0 && wy >= -8 && wx < W && wy < H) li_wall_face = face, li_wall_focus = true;
    }
}
// Tikla: secim (nesnede tek secim; Shift ile gruba ekle/cikar).
static void LoPick(f32 wx, f32 wy) {
    lo.sel_kind = LO_SEL_NONE;
    lo.sel = -1;
    LoPickInto(wx, wy);
    if (lo.sel_kind == LO_SEL_PROP && !EdMarked(lo.sel)) EdSelect(lo.sel); // gruptaki nesneye tiklamak grubu korur
    if (lo.sel_kind != LO_SEL_PROP) EdSelect(-1);
}
// Oyuncunun boyu (tutamac, +/-, panel, sag tik menusu): yazar ve sonucu soyler.
static void LoSetPlayerSize(int percent) {
    percent = percent < 25 ? 25 : percent > 800 ? 800 : percent;
    if (percent == EdPlayerSize()) return;
    if (!EdSetPlayerSize(percent) || !EdLvSave()) {
        LvSetStatus(ed.error);
        return;
    }
    f32 x, y, w, h;
    char text[400];
    EdPlayerRect(0, 0, &x, &y, &w, &h);
    const char* problem = EdPlayerStartProblem();
    if (ed_player_carried[0])
        snprintf(text, sizeof(text), "Oyuncunun boyu %%%d (%d px); birlikte: %s. Ctrl+Z hepsini geri alır.", percent, (int)(h + 0.5f), ed_player_carried);
    else
        snprintf(text, sizeof(text), "Oyuncunun boyu %%%d (%d px): bütün odalarda geçerli. Ctrl+Z geri alır.", percent, (int)(h + 0.5f));
    LvSetStatus(problem ? problem : text);
}
// Yaratigin boyu (tutamac, +/-, panel, sag tik menusu) ve sablonun boyu (sablondan gelen butun yaratiklar).
static void LoSetSpawnSize(int percent) {
    percent = percent < 25 ? 25 : percent > 800 ? 800 : percent;
    if (lo.sel_kind != LO_SEL_SPAWN || percent == EdCreaturePercent(EdCreatureOf(lo.sel))) return;
    if (!EdSetSpawnSize(lo.sel, percent) || !EdLvSave()) {
        LvSetStatus(ed.error);
        return;
    }
    f32 x, y, w, h;
    char text[200];
    const EdCreature* c = EdCreatureOf(lo.sel);
    EdCreatureRect(c, c->scale, 0, 0, &x, &y, &w, &h); // LoCreatureRect degil: surukleme henuz surer, boyu iki kez sayardi
    snprintf(text, sizeof(text), "%s: boyu %%%d (%d px), çarpışma kutusu da büyür. Yalnız bu yaratık; Ctrl+Z geri alır.", ed_spawns[lo.sel].name,
             percent, (int)(h + 0.5f));
    LvSetStatus(text);
}
static void LoSetTemplateSize(int asset, int percent) {
    percent = percent < 25 ? 25 : percent > 800 ? 800 : percent;
    if (percent == EdCreaturePercent(EdTemplateCreature(asset))) return;
    if (!EdSetTemplateSize(asset, percent)) {
        LvSetStatus(ed.error);
        return;
    }
    int rooms = 0, users = EdTemplateUsers(asset, &rooms);
    char text[200];
    snprintf(text, sizeof(text), "Şablonun boyu %%%d: ondan gelen %d yaratık (%d oda) değişti. Ctrl+Z geri alır.", percent, users, rooms);
    LvSetStatus(text);
}
// Sablon secilir: sagda kendi paneli acilir (from: gelinen yaratik, panelde "geri don").
static void LoSelectTemplate(int asset, const char* from) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_TEMPLATE) return;
    lo.sel_kind = LO_SEL_TEMPLATE, lo.sel = asset;
    strcpy_s(lo.tpl_id, sizeof(lo.tpl_id), ed.project.entries[asset].id);
    strcpy_s(lo.tpl_from, sizeof(lo.tpl_from), from ? from : "");
    EdSelect(-1);
    if (lv.mode != LV_MODE_DATA) lv.mode = LV_MODE_OBJECTS;
}
// Surukleme bitti: yeni yer/olcu tek adimda yazilir, belge kaydedilir.
static void LoCommitDrag(void) {
    int x, y, w, h;
    if (!lo.moved || !LoSelRect(&x, &y, &w, &h)) return;
    bool ok = true;
    if (lo.resize == LO_GRIP_LIGHT) {
        int row = LoLightRow(), radius;
        f32 lx, ly;
        if (row < 0) return;
        LoLightNow(row, &lx, &ly, &radius);
        char name[32], line[64];
        strcpy_s(name, sizeof(name), ed_lv_records[row].name);
        sprintf_s(line, sizeof(line), "%d %06X", radius, ed_lv_records[row].color & 0xFFFFFF);
        ok = EdLvSetObjectRecord("light", name, line);
    } else if (lo.resize == LO_GRIP_CORNER) {
        EdLvRecord r = LoPartitionNow(lo.sel);
        if (!memcmp(r.pts, ed_lv_records[lo.sel].pts, sizeof(r.pts))) return;
        ok = EdLvSetRecord(lo.sel, &r);
    } else if (lo.resize == LO_GRIP_FLEE || lo.resize == LO_GRIP_FLEE_RADIUS) {
        EdFlee f;
        f32 hw, hd;
        if (!LoFleeNow(&f, &hw, &hd)) return;
        char name[32];
        strcpy_s(name, sizeof(name), ed_spawns[lo.sel].name);
        ok = EdLvSetFlee(name, &f);
    } else if (lo.resize == LO_GRIP_PATROL || lo.resize == LO_GRIP_GUARD) {
        f32 px, py;
        int dx = 0, dy = 0;
        char value[32];
        bool patrol = lo.resize == LO_GRIP_PATROL;
        if (!(patrol ? LoPatrolNow(&px, &py, &dx, &dy) : LoGuardNow(&px, &py, &dx))) return;
        if (patrol)
            sprintf_s(value, sizeof(value), "%d %d", dx, dy);
        else
            sprintf_s(value, sizeof(value), "%d", dx);
        ok = EdSpawnSet(lo.sel, patrol ? "patrol" : "guard", value);
    } else if (lo.sel_kind == LO_SEL_PROP) {
        const MagLayoutProp* p = &ed.doc.props[lo.sel];
        f32 s = EdLvPropScale(p->name);
        if (lo.resize == LO_GRIP_ROTATE) // dondurme
            ok = EdLvSetPropValue(p->name, "rotation", LoRotateNow(), 0);
        else if (lo.resize == LO_GRIP_SPRITE) // olcek: gorsel ve kutu birlikte
            ok = EdLvSetPropScale(p->name, s * LoSpriteFactor());
        else if (lo.resize == LO_GRIP_BOX) { // yalniz kutu: sol ust sabit, taban olcuye cevrilir
            int bw = (int)floorf((f32)w / s + 0.5f), bd = (int)floorf((f32)h / s + 0.5f);
            if (bw < 2) bw = 2;
            if (bd < 2) bd = 2;
            int bx = (int)floorf((f32)x - (f32)bw * (1 - s) * 0.5f + 0.5f), by = (int)floorf((f32)(y + h) - (f32)bd + 0.5f);
            ok = EdLvSetProp(lo.sel, bx, by, bw, bd, p->color, NULL);
        } else if (EdMarkCount() > 1) // grup birlikte
            ok = EdMoveGroup(x - lo.ox, y - lo.oy);
        else
            ok = EdMove(lo.sel, p->x + (x - lo.ox), p->y + (y - lo.oy));
    } else if (lo.sel_kind == LO_SEL_START && lo.resize == LO_GRIP_SPRITE) {
        LoSetPlayerSize(LoPlayerPercent());
        return;
    } else if (lo.sel_kind == LO_SEL_SPAWN && lo.resize == LO_GRIP_SPRITE) {
        LoSetSpawnSize(LoSpawnPercent());
        return;
    } else if (lo.sel_kind == LO_SEL_START)
        ok = EdLvSetRoomShape(ed.doc.width, ed.doc.height, ed.doc.background, x, y);
    else if (lo.sel_kind == LO_SEL_ROOM)
        ok = EdLvSetRoomShape(w, h, ed.doc.background, ed.doc.x, ed.doc.y);
    else if (lo.sel_kind == LO_SEL_SPAWN) {
        EdSpawn s = ed_spawns[lo.sel];
        if (lo.resize == LO_GRIP_BOX) { // nesne/alan sablonu: olcu farki; sol ust sabit
            f32 k = EdCreatureOf(lo.sel)->scale, bw = fmaxf(2, floorf((f32)w / k + 0.5f)), bd = fmaxf(2, floorf((f32)h / k + 0.5f));
            char value[32];
            sprintf_s(value, sizeof(value), "%d %d", (int)bw, (int)bd);
            s.x = (int)floorf((f32)x - bw * (1 - k) * 0.5f + 0.5f), s.y = (int)floorf((f32)(y + h) - bd + 0.5f);
            ok = EdSpawnChange(&s, "size", value) && EdSetSpawn(lo.sel, &s);
        } else {
            s.x += x - lo.ox;
            s.y += y - lo.oy;
            ok = EdSetSpawn(lo.sel, &s);
        }
    } else if (lo.sel_kind == LO_SEL_AREA) {
        EdArea a = ed_areas[lo.sel];
        a.x = x, a.y = y, a.w = w, a.d = h;
        ok = EdSetArea(lo.sel, &a);
    } else if (lo.sel_kind == LO_SEL_DOOR) {
        EdDoor d = EdDoorAt(&ed_doors[lo.sel], lo.cur_x, lo.cur_y, lo.snap);
        ok = EdSetDoor(lo.sel, &d);
    } else if (lo.sel_kind == LO_SEL_RECORD) {
        EdLvRecord r = ed_lv_records[lo.sel];
        if (r.kind == ED_REC_LIGHT) { // isigin tasiyicisi alan
            int a = -1;
            for (int i = 0; i < ed_area_count; ++i)
                if (!strcmp(ed_areas[i].name, r.name)) a = i;
            if (a >= 0) {
                EdArea area = ed_areas[a];
                area.x = x + 12 - area.w / 2;
                area.y = y + 12 - area.d / 2;
                ok = EdSetArea(a, &area);
            } else
                LvSetStatus("Bu ışık taşıyıcısıyla (nesne ya da yaratık) birlikte taşınır.");
        } else {
            if (r.kind == ED_REC_CAMERA || r.kind == ED_REC_PARTITION)
                r.x = x, r.y = y, r.w = w, r.h = h;
            else
                r.x = x + 12, r.y = y + 12, r.has_pos = true;
            ok = EdLvSetRecord(lo.sel, &r);
        }
    }
    if (!ok || !EdLvSave()) LvSetStatus(ed.error);
}
// Cizilen bolme duvarini yazar (25.4f): kayit, kose, yuz ve carpisma birlikte (motor tek kayittan uretir).
static void LoFinishPartition(void) {
    bool ok = lo.wall_n >= 2 && EdLvAddPartition((const int (*)[2])lo.wall_pts, lo.wall_n, lo.wall_low) && EdLvSave();
    if (lo.wall_n >= 2)
        LvSetStatus(!ok          ? ed.error
                    : lo.wall_low ? "Alçak duvar eklendi: yürüyen durur, atılan (Boşluk) üstünden geçer."
                                  : "Duvar eklendi: köşeler, yüz ve çarpışma oluştu.");
    lo.place = LO_PLACE_NONE, lo.wall_n = 0;
    if (ok) {
        EdLvRecords();
        lo.sel_kind = LO_SEL_RECORD, lo.sel = ed_lv_record_count - 1;
    }
}
static void LoPlace(f32 wx, f32 wy) {
    int x = EdLvSnap((int)wx, lo.snap), y = EdLvSnap((int)wy, lo.snap);
    bool ok = true;
    switch (lo.place) {
    case LO_PLACE_PROP: {
        int i = EdLvPlaceProp(x, y);
        ok = i >= 0;
        if (ok) lo.sel_kind = LO_SEL_PROP, lo.sel = i;
    } break;
    case LO_PLACE_AREA: {
        int a = EdLvPlaceArea(x, y, 128, 96);
        ok = a >= 0;
        if (ok) lo.sel_kind = LO_SEL_AREA, lo.sel = a;
    } break;
    case LO_PLACE_PIT: {
        int a = EdLvPlacePit(x, y, 128, 96);
        ok = a >= 0;
        if (ok) lo.sel_kind = LO_SEL_AREA, lo.sel = a, LvSetStatus("Çukur eklendi: köşesinden boyutlandır, sağda hasarı ve olayı.");
    } break;
    case LO_PLACE_MIRROR:
    case LO_PLACE_WATER: {
        const bool water = lo.place == LO_PLACE_WATER;
        int a = EdLvPlaceMirror(x, y, water);
        ok = a >= 0;
        if (ok) lo.sel_kind = LO_SEL_AREA, lo.sel = a, LvSetStatus(water ? "Su eklendi: köşesinden boyutlandır; üstünde duranlar baş aşağı yansır." : "Ayna eklendi: duvardaki camın yerine sürükle, köşesinden boyutlandır.");
    } break;
    case LO_PLACE_FLEE: { // durak ekle: yol acik kalir
        int s = -1;
        for (int i = 0; i < ed_spawn_count; ++i)
            if (!strcmp(ed_spawns[i].name, lo.flee_name)) s = i;
        if (s < 0) {
            lo.place = LO_PLACE_NONE;
            return;
        }
        EdFlee f = EdLvFlee(lo.flee_name);
        if (f.count == MAG_FLEE_POINTS) {
            LvSetStatus("Bir kaçış yolunda en çok 16 durak olur.");
            lo.place = LO_PLACE_NONE;
            return;
        }
        f32 bx, by, bw, bd;
        LoCreatureBox(s, &bx, &by, &bw, &bd);
        x -= (int)(bw * 0.5f), y -= (int)(bd * 0.5f);
        LoFleeClamp(s, &x, &y);
        f.on = true;
        f.x[f.count] = x, f.y[f.count++] = y;
        if (!EdLvSetFlee(lo.flee_name, &f) || !EdLvSave()) {
            LvSetStatus(ed.error);
            return;
        }
        EdStructureRefresh();
        lo.sel_kind = LO_SEL_SPAWN, lo.sel = s, lo.corner = f.count - 1;
        LvSetStatus("Durak eklendi: sonraki durağa tıkla. Enter ya da Esc bitirir.");
        return;
    }
    case LO_PLACE_DOOR: {
        int d = EdAddDoor();
        ok = d >= 0;
        if (ok) {
            EdDoor door = EdDoorAt(&ed_doors[d], wx, wy, lo.snap);
            ok = EdSetDoor(d, &door);
            lo.sel_kind = LO_SEL_DOOR, lo.sel = d;
        }
    } break;
    case LO_PLACE_LIGHT: ok = EdLvPlaceLight(x, y, 220, 0xFFD38A); break;
    case LO_PLACE_CAMERA: ok = EdLvPlaceCamera(x, y, 960, 540); break;
    case LO_PLACE_PARTICLES: ok = EdLvPlaceParticles(ed_lv_presets[lo.place_arg % MAG_PARTICLE_PRESETS], x, y); break;
    case LO_PLACE_IMAGE:
        LoPlaceImage(lo.place_arg, wx, wy);
        lo.place = LO_PLACE_NONE;
        return;
    case LO_PLACE_PARTITION: { // nokta: oncekine gore yatay ya da dikey; ayni nokta ya da cift tik bitirir
        if (lo.wall_n > 0) {
            int px = lo.wall_pts[lo.wall_n - 1][0], py = lo.wall_pts[lo.wall_n - 1][1];
            if (abs(x - px) >= abs(y - py))
                y = py;
            else
                x = px;
            if ((x == px && y == py) || shu.in.double_click || lo.wall_n == 16) {
                LoFinishPartition();
                return;
            }
        }
        lo.wall_pts[lo.wall_n][0] = x, lo.wall_pts[lo.wall_n][1] = y, ++lo.wall_n;
        LvSetStatus(lo.wall_n < 2 ? "Duvar: sonraki köşeye tıkla (yatay/dikey). Bitirmek için Enter ya da çift tık, vazgeç Esc."
                                  : "Duvar: köşe eklendi. Enter ya da çift tık bitirir.");
        return;
    }
    case LO_PLACE_SPAWN: {
        int s = EdPlaceSpawn(lo.place_arg, x, y);
        ok = s >= 0;
        if (ok) lo.sel_kind = LO_SEL_SPAWN, lo.sel = s;
    } break;
    default: return;
    }
    if (ok && (lo.place == LO_PLACE_LIGHT || lo.place == LO_PLACE_CAMERA || lo.place == LO_PLACE_PARTICLES)) {
        EdLvRecords();
        lo.sel_kind = LO_SEL_RECORD;
        lo.sel = ed_lv_record_count - 1;
    }
    lo.place = LO_PLACE_NONE;
    if (!ok || !EdLvSave()) LvSetStatus(ed.error);
}
static void LoContextMenu(f32 sx, f32 sy); // level_menus.c (27.5c)
static void LoContextPicked(void);
static void LoCanvasInput(ShRect r) {
    const ShInput* in = &shu.in;
    bool hover = ShHover(r);
    f32 wx = LoWorldX(in->mx), wy = LoWorldY(in->my);
    if (lo.place == LO_PLACE_PARTITION && hover) lo.cur_x = wx, lo.cur_y = wy; // imlece kadar onizleme
    if (lo.place == LO_PLACE_PARTITION && !shu.focus) { // duvar cizimi: Enter bitirir, Esc vazgecer
        if (in->enter) LoFinishPartition();
        if (in->escape) lo.place = LO_PLACE_NONE, lo.wall_n = 0, LvSetStatus("Duvar çizimi bırakıldı.");
    }
    if (lo.place == LO_PLACE_FLEE && !shu.focus && (in->enter || in->escape)) lo.place = LO_PLACE_NONE, LvSetStatus("Kaçış yolu hazır.");
    if (hover && in->wheel) {
        lv.zoom = fminf(8, fmaxf(0.125f, lv.zoom * (in->wheel > 0 ? 1.25f : 0.8f)));
        lv.pan_x = wx - (in->mx - r.x) / lv.zoom;
        lv.pan_y = wy - (in->my - r.y) / lv.zoom;
    }
    if (hover && in->rpressed) {
        lv.pan = true;
        lv.pan_mx = in->mx;
        lv.pan_my = in->my;
        lo.rclick = true, lo.rcx = in->mx, lo.rcy = in->my;
    }
    if (lv.pan) {
        lv.pan_x -= (in->mx - lv.pan_mx) / lv.zoom;
        lv.pan_y -= (in->my - lv.pan_my) / lv.zoom;
        lv.pan_mx = in->mx;
        lv.pan_my = in->my;
        if (fabsf(in->mx - lo.rcx) + fabsf(in->my - lo.rcy) > ShDp(4)) lo.rclick = false; // kaydirma
        if (!in->rdown) lv.pan = false;
    }
    if (lo.rclick && !in->rdown) { // 27.5c: sag tik (surukleme degil) -> tikin altindakine gore menu (level_menus.c)
        lo.rclick = false;
        LoContextMenu(lo.rcx, lo.rcy);
    }
    LoContextPicked();
    {
        int picked = -1;
        if (ShFieldMenuPicked(ShId("lo.menu", 0), &picked) && picked >= 0 && picked < lo.menu_count) {
            bool ok = EdAddBehavior(lo.menu_object, lo.menu_kinds[picked]);
            if (ok && (lo.menu_kinds[picked] == ED_BEH_RULE || lo.menu_kinds[picked] == ED_BEH_INSPECT)) lv.mode = LV_MODE_RULES, ed_rule_focus = ed_rule_count - 1;
            LvSetStatus(ok ? "Davranış eklendi: ayarları sağ panelde." : ed.error);
        }
    }
    uint64_t id = ShId("lo.canvas", 0);
    if (lo.pv) return; // onizlemede surukleniyor (LoPreviewEdit)
    if (hover && in->pressed) {
        shu.active = id;
        if (lo.place != LO_PLACE_NONE) {
            LoPlace(wx, wy);
            return;
        }
        EdStructureRefresh();
        EdLvRecords();
        shu.focus = 0; // kisayollar tuvale
        lo.resize = LoHandleAt(wx, wy);
        if (lo.resize == LO_GRIP_ROTATE) lo.rot_base = EdLvPropValue(ed.doc.props[lo.sel].name, "rotation", 0);
        f32 grip = 8 / lv.zoom;
        if (!lo.resize && fabsf(wx - (f32)ed.doc.width) <= grip && fabsf(wy - (f32)ed.doc.height) <= grip) {
            lo.sel_kind = LO_SEL_ROOM; // oda kosesi: olcu
            lo.sel = 0;
            lo.resize = LO_GRIP_BOX;
        }
        if (!lo.resize && in->shift) { // Shift: nesneyi gruba ekle/cikar
            int kind, hit;
            LoHitTest(wx, wy, &kind, &hit);
            if (kind == LO_SEL_PROP) {
                if (lo.sel_kind != LO_SEL_PROP) EdSelect(-1);
                EdToggleMark(hit);
                lo.sel_kind = ed.selected >= 0 ? LO_SEL_PROP : LO_SEL_NONE;
                lo.sel = ed.selected;
                lo.drag = false;
                return;
            }
        }
        if (!lo.resize) LoPick(wx, wy);
        if (in->double_click && lo.sel_kind == LO_SEL_START && EdPlayerView()->anim >= 0) { // cift tik: animasyonu Animatorde
            lo_goto_anim = EdPlayerView()->anim;
            lo.resize = LO_GRIP_NONE;
            return;
        }
        if (in->double_click && !lo.resize && lo.sel_kind == LO_SEL_SPAWN) { // cift tik: yaratigin sablonu
            LoSelectTemplate(EdFindAsset(ed_spawns[lo.sel].ref), ed_spawns[lo.sel].name);
            return;
        }
        if (in->double_click && lo.sel_kind == LO_SEL_DOOR && EdFindAsset(ed_doors[lo.sel].target) >= 0) { // cift tik: goturdugu oda
            lo_goto_room = EdFindAsset(ed_doors[lo.sel].target);
            return;
        }
        lo.rubber = !lo.resize && lo.sel_kind == LO_SEL_NONE; // bos yer: bant secimi
        if (lo.rubber) {
            lo.drag = true;
            lo.moved = false;
            lo.rub_x0 = lo.grab_x = lo.cur_x = wx;
            lo.rub_y0 = lo.grab_y = lo.cur_y = wy;
            return;
        }
        int x, y, w, h;
        if (LoSelRect(&x, &y, &w, &h)) {
            lo.drag = true;
            lo.moved = false;
            lo.grab_x = lo.cur_x = wx;
            lo.grab_y = lo.cur_y = wy;
            lo.ox = x, lo.oy = y, lo.ow = w, lo.oh = h;
        }
    } else if (lo.drag && in->down) {
        lo.cur_x = wx;
        lo.cur_y = wy;
        if (fabsf(wx - lo.grab_x) + fabsf(wy - lo.grab_y) > 2 / lv.zoom) lo.moved = true;
    }
    if (lo.drag && lo.rubber && (in->released || !in->down)) { // bant: icindeki nesneler grup
        lo.drag = lo.rubber = false;
        if (lo.moved && EdMarkRect(lo.rub_x0, lo.rub_y0, wx, wy, in->shift) > 0) {
            lo.sel_kind = LO_SEL_PROP;
            lo.sel = ed.selected;
        }
        lo.moved = false;
        if (shu.active == id) shu.active = 0;
        return;
    }
    if (lo.drag && (in->released || !in->down)) {
        lo.cur_x = wx;
        lo.cur_y = wy;
        LoCommitDrag();
        lo.drag = lo.moved = false;
        lo.resize = LO_GRIP_NONE;
        if (shu.active == id) shu.active = 0;
    }
    // Uzerine gelinen (vurgu ve ad etiketi).
    lo.hover_kind = LO_SEL_NONE, lo.hover_sel = -1;
    if (hover && !lo.drag && ed.loaded) {
        EdStructureRefresh();
        EdLvRecords();
        LoHitTest(wx, wy, &lo.hover_kind, &lo.hover_sel);
    }
}

// --- Canli onizlemede tasima ---------------------------------------------------------------------------------------------
// Seviye rolunde onizleme karesindeki nesneye (nesne, yaratik, alan, kapi, isik) basilip suruklenir; birakinca oda dosyasi
// yazilir ve onizleme kendiliginden yenilenir. Bos yere basmak eskisi gibi kamerayi kaydirir ya da klavyeyi verir.
// Onizlemenin odasi seviye ekranindaki acik oda olmalidir (kapidan gecilmis odada yalniz bakilir).
static f32 LoPreviewScale(void) {
    return (f32)sh_pv.frame.width / sh_pv_screen.w / MagCameraZoom(); // ekran pikseli basina dunya birimi
}
static void LoPreviewEdit(void) {
    if (sh_pv_screen.w < 1 || sh_pv.frame.width < 1) return;
    uint64_t id = ShId("lo.preview", 0);
    f32 k = LoPreviewScale();
    f32 wx = MagCameraX() + (shu.in.mx - sh_pv_screen.x) * k, wy = MagCameraY() + (shu.in.my - sh_pv_screen.y) * k;
    // Oyun odaktayken ve akarken tik oyunun (saldiri, nisan); duraklatinca ya da odak disindayken nesne tasinir.
    if (shu.in.pressed && ShHover(sh_pv_seen) && ed.loaded && !lo.drag && lo.place == LO_PLACE_NONE && (!sh_pv.focus || sh_pv.paused)) {
        const char* file = MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id);
        if (!file || _stricmp(file, ed.file)) return;
        int kind = lo.sel_kind, sel = lo.sel;
        EdStructureRefresh();
        EdLvRecords();
        lo_pick_preview = true;
        LoPick(wx, wy);
        lo_pick_preview = false;
        int x, y, w, h;
        if (!LoSelRect(&x, &y, &w, &h)) { // bos yer: secim kalir, girdi onizlemenin
            lo.sel_kind = kind;
            lo.sel = sel;
            return;
        }
        shu.active = id;
        shu.in.pressed = false;
        sh_pv.focus = false; // klavye duzenleyicide kalir
        lo.drag = lo.pv = true;
        lo.resize = lo.moved = false;
        lo.grab_x = lo.cur_x = wx;
        lo.grab_y = lo.cur_y = wy;
        lo.ox = x, lo.oy = y, lo.ow = w, lo.oh = h;
        return;
    }
    if (!lo.pv) return;
    lo.cur_x = wx;
    lo.cur_y = wy;
    if (fabsf(wx - lo.grab_x) + fabsf(wy - lo.grab_y) > 2 * k) lo.moved = true;
    int x, y, w, h;
    if (LoSelRect(&x, &y, &w, &h)) { // yeni yerin cercevesi karede (kareye kirpilir)
        ShRect s = sh_pv_screen;
        f32 x0 = fmaxf(s.x, s.x + ((f32)x - MagCameraX()) / k), y0 = fmaxf(s.y, s.y + ((f32)y - MagCameraY()) / k);
        f32 x1 = fminf(s.x + s.w, s.x + ((f32)(x + w) - MagCameraX()) / k),
            y1 = fminf(s.y + s.h, s.y + ((f32)(y + h) - MagCameraY()) / k);
        if (lo.sel_kind == LO_SEL_SPAWN) { // yaratik: gorunen cizimin cercevesi
            f32 rx, ry, rw, rh;
            LoCreatureRect(lo.sel, &rx, &ry, &rw, &rh);
            x0 = fmaxf(s.x, s.x + (rx - MagCameraX()) / k), y0 = fmaxf(s.y, s.y + (ry - MagCameraY()) / k);
            x1 = fminf(s.x + s.w, s.x + (rx + rw - MagCameraX()) / k), y1 = fminf(s.y + s.h, s.y + (ry + rh - MagCameraY()) / k);
        }
        if (x1 - x0 > 2 && y1 - y0 > 2) ShOutline((ShRect){x0, y0, x1 - x0, y1 - y0}, 0xC9A25F);
    }
    if (!shu.in.down || shu.in.released) {
        LoCommitDrag();
        lo.drag = lo.pv = lo.moved = false;
        if (shu.active == id) shu.active = 0;
    }
}

// --- Sag panel: palet ve ozellikler --------------------------------------------------------------------------------------
// Satir dugmesi (liste satiri, ac/kapa, "+ Yeni ..."): hafif dolgulu; secili: secim dolgusu + pirinc yazi. "+ " ve "▶ "
// onekleri simgeye doner (5 Kasim 2026).
static bool LoRowButton(uint64_t id, ShRect r, const char* label, bool on) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 4, shu.active == id ? t->pressed : on ? t->accent_soft : ShHover(r) ? t->hover : t->panel_alt);
    u32 color = on ? t->accent : t->text, icon = 0;
    int prefix = !strncmp(label, "+ ", 2) ? 2 : !strncmp(label, "▶ ", 4) ? 4 : 0;
    if (prefix) icon = prefix == 2 ? SHI_ADD : SHI_PLAY;
    f32 x = r.x + ShDp(8);
    if (icon && ShIconReady()) { // simge onekin yerinde (dugme genisligi degismez)
        char head[8] = {0};
        memcpy(head, label, (size_t)prefix);
        f32 slot = ShTextWidth(SH_FONT_BODY, head, 13);
        x += slot; // yazi eski yerinde; simge onun 3 dp solunda
        ShIcon((ShRect){x - ShDp(14), r.y, ShDp(11), r.h}, icon, 10, on ? t->accent : t->dim);
        label += prefix;
    }
    ShPvLine((ShRect){x, r.y, r.x + r.w - x - ShDp(8), r.h}, 13, color, label);
    return clicked;
}
// Kucuk dugme: ic bosluk yok (tek karakter). "-" ve "+" simgeye doner.
static bool LoSmallButton(uint64_t id, ShRect r, const char* label) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 4, shu.active == id ? t->pressed : ShHover(r) ? t->hover : t->panel_alt);
    if (ShIconReady() && (!strcmp(label, "+") || !strcmp(label, "-") || !strcmp(label, "−")))
        ShIcon(r, label[0] == '+' ? SHI_ADD : 0xE738 /* Remove */, 10, t->text);
    else
        ShTextIn(SH_FONT_BODY, r, 13, t->text, label, SH_ALIGN_CENTER);
    return clicked;
}
// Etiket ve iki kucuk dugme (- +); donus -1, 0, +1.
static int LoStepper(uint64_t id, ShRect r, const char* label) {
    const ShTheme* t = &shu.theme;
    f32 b = ShDp(24);
    ShPvLine((ShRect){r.x, r.y, r.w - 2 * b - ShDp(8), r.h}, 12, t->text, label);
    int result = 0;
    if (LoSmallButton(id, (ShRect){r.x + r.w - 2 * b - ShDp(4), r.y + (r.h - b) * 0.5f, b, b}, "-")) result = -1;
    if (LoSmallButton(id + 1, (ShRect){r.x + r.w - b, r.y + (r.h - b) * 0.5f, b, b}, "+")) result = 1;
    return result;
}
static void LoDelete(void) {
    bool ok = true;
    if (lo.sel_kind == LO_SEL_PROP) {
        ed.selected = lo.sel;
        ok = EdDelete();
    } else if (lo.sel_kind == LO_SEL_SPAWN || lo.sel_kind == LO_SEL_AREA || lo.sel_kind == LO_SEL_DOOR) {
        EdPick(lo.sel_kind == LO_SEL_SPAWN ? ED_PICK_SPAWN : lo.sel_kind == LO_SEL_AREA ? ED_PICK_AREA : ED_PICK_DOOR, lo.sel);
        ok = EdDeleteStructure();
    } else if (lo.sel_kind == LO_SEL_RECORD)
        ok = EdLvRemoveRow(ed_lv_records[lo.sel].row);
    else if (lo.sel_kind == LO_SEL_TEMPLATE) { // proje icerigi: kullanimlariyla sorulur
        ShAskDelete(lo.sel);
        return;
    } else
        return;
    lo.sel_kind = LO_SEL_NONE;
    lo.sel = -1;
    if (!ok || !EdLvSave()) LvSetStatus(ed.error);
}
// Ekle sekmesi: yerlestirilecek turler, dusman sablonlari (+ Dusman sablonu), parcaciklar. Panel kisa kalirsa tekerlekle
// kayar (dusman sablonu dugmesi alta dusup gorunmez oluyordu).
static void LoTemplateMenu(int asset); // level_menus.c
static void LoPalette(ShRect r) {
    f32 h = ShDp(24), gap = ShDp(3);
    static const char* labels[] = {"Nesne", "Alan", "Kapı", "Işık", "Kamera bölgesi", "Duvar çiz (iç bölme)", "Alçak duvar çiz (atlanır)", "Çukur", "Ayna (duvarda)", "Su yansıması"};
    static const int kinds[] = {LO_PLACE_PROP, LO_PLACE_AREA, LO_PLACE_DOOR, LO_PLACE_LIGHT, LO_PLACE_CAMERA, LO_PLACE_PARTITION, LO_PLACE_PARTITION, LO_PLACE_PIT, LO_PLACE_MIRROR, LO_PLACE_WATER};
    static const char* parts[] = {"Toz", "Yağmur", "Kar", "Köz", "Duman", "Kıvılcım", "Moloz", "Sis"};
    enum { BASE = 10, LOW_WALL = 6, PARTS = MAG_PARTICLE_PRESETS };
    int tpl[256], tpls = 0;
    for (int i = 0; i < ed.project.count && tpls < 256; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_TEMPLATE) tpl[tpls++] = i;
    int total = BASE + tpls + 1 + PARTS, fit = (int)((r.h + gap) / (h + gap));
    if (fit < 1) fit = 1;
    if (ShHover(r) && shu.in.wheel) lo.palette_scroll -= shu.in.wheel > 0 ? 2 : -2;
    if (lo.palette_scroll > total - fit) lo.palette_scroll = total - fit;
    if (lo.palette_scroll < 0) lo.palette_scroll = 0;
    f32 w = total > fit ? r.w - ShDp(8) : r.w, y = r.y;
    for (int row = lo.palette_scroll; row < total && y + h <= r.y + r.h; ++row, y += h + gap) {
        ShRect b = {r.x, y, w, h};
        if (row < BASE) {
            int i = row;
            bool active = lo.place == kinds[i] && (kinds[i] != LO_PLACE_PARTITION || lo.wall_low == (i == LOW_WALL));
            ShFieldSeen(ShId("lo.place", i), b);
            if (LoRowButton(ShId("lo.place", i), b, labels[i], active)) {
                lo.place = active ? LO_PLACE_NONE : kinds[i];
                lo.wall_n = 0, lo.wall_low = i == LOW_WALL;
                if (lo.place == LO_PLACE_PARTITION) LvSetStatus("Duvar çiz: köşelere sırayla tıkla; köşe, yüz ve çarpışma birlikte oluşur.");
            }
        } else if (row < BASE + tpls) {
            int i = tpl[row - BASE];
            bool on = lo.place == LO_PLACE_SPAWN && lo.place_arg == i;
            ShFieldSeen(ShId("lo.tpl", i), b);
            if (ShHover(b) && shu.in.rpressed) { // sag tik: sablonun islemleri
                LoTemplateMenu(i);
                shu.in.rpressed = false;
            }
            if (LoRowButton(ShId("lo.tpl", i), b, ed.project.entries[i].id, on || (lo.sel_kind == LO_SEL_TEMPLATE && lo.sel == i))) {
                lo.place = on ? LO_PLACE_NONE : LO_PLACE_SPAWN;
                lo.place_arg = i;
                LoSelectTemplate(i, "");
                LvSetStatus(on ? "Yerleştirme bırakıldı; şablon aşağıda açık."
                               : "Tuvale tıkla: yerleştir (Esc vazgeçer). Aşağıdaki panel şablonun kendisini düzenler.");
            }
        } else if (row == BASE + tpls) {
            if (LoRowButton(ShId("lo.newtpl", 0), b, "+ Düşman şablonu", false)) {
                char name[32];
                int k = 1;
                for (; k < 100; ++k) {
                    char ref[64];
                    sprintf_s(name, sizeof(name), "dusman%d", k);
                    sprintf_s(ref, sizeof(ref), "@template.%s", name);
                    if (EdFindAsset(ref) < 0) break;
                }
                int made = -1;
                if (!EdDirty() || EdSave())
                    made = EdAddContent(MAG_CONTENT_TEMPLATE, name,
                                        "MAG_TEMPLATE 1\nkind enemy\nmax_health 30\ndamage 1\nspeed 120\ncolor E06C75\nguard 160\n");
                if (made < 0)
                    LvSetStatus(ed.error);
                else {
                    LoSelectTemplate(made, "");
                    LvSetStatus("Şablon eklendi: aşağıda düzenle, “Odaya yerleştir” ile koy.");
                }
            }
        } else {
            int i = row - BASE - 1 - tpls;
            char label[48];
            sprintf_s(label, sizeof(label), "Parçacık: %s", parts[i]);
            bool on = lo.place == LO_PLACE_PARTICLES && lo.place_arg == i;
            if (LoRowButton(ShId("lo.part", i), b, label, on)) {
                lo.place = on ? LO_PLACE_NONE : LO_PLACE_PARTICLES;
                lo.place_arg = i;
            }
        }
    }
    if (total > fit) { // kaydirma cubugu
        f32 track = r.h, bar = fmaxf(ShDp(16), track * fit / total);
        f32 by = r.y + (track - bar) * lo.palette_scroll / (f32)(total - fit);
        ShFillRound((ShRect){r.x + r.w - ShDp(4), r.y, ShDp(4), track}, 2, 0x2A2A2A);
        ShFillRound((ShRect){r.x + r.w - ShDp(4), by, ShDp(4), bar}, 2, 0x8A8A8A);
    }
}
static void LoInspector(ShRect r); // level_inspector.c (25.4c)
static void LoToolbar(ShRect r); // level_ease.c (25.4d)
static void LoPanelTabs(ShRect r);
static void LoImages(ShRect r);
static void LoList(ShRect r);
static void LoImageDrag(void);
static void LoKeys(bool inside);
static void LoFit(void);
// Tuvalde etiket: dunya noktasinin ekran yerine kucuk kutu.
static void LoLabel(f32 wx, f32 wy, const char* text) {
    f32 sx = lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom, sy = lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom;
    f32 w = ShTextWidth(SH_FONT_BODY, text, 11) + ShDp(12), h = ShDp(18);
    ShRect c = lv.canvas_rect;
    if (sx + w > c.x + c.w) sx = c.x + c.w - w;
    if (sy - h < c.y) sy = c.y + h;
    if (sx < c.x || w > c.w) return;
    ShRect box = {sx, sy - h - ShDp(4), w, h};
    ShFillRound(box, 4, 0x131313);
    ShPvLine((ShRect){box.x + ShDp(6), box.y, box.w - ShDp(8), box.h}, 11, 0xE6EDF3, text);
}
static void LoLabels(void) {
    char text[96];
    int x, y, w, h;
    if (lo.drag && lo.moved && !lo.rubber && LoSelRect(&x, &y, &w, &h)) { // surukleme sirasinda olcu/aci/yer
        if (lo.resize == LO_GRIP_ROTATE)
            sprintf_s(text, sizeof(text), "%d°", (int)LoRotateNow());
        else if (lo.resize == LO_GRIP_SPRITE && lo.sel_kind == LO_SEL_START) {
            f32 px, py, rx, ry, rw, rh;
            LoPlayerRect(&px, &py, &rx, &ry, &rw, &rh);
            sprintf_s(text, sizeof(text), "%%%d · %d px", LoPlayerPercent(), (int)(rh + 0.5f));
        } else if (lo.resize == LO_GRIP_SPRITE && lo.sel_kind == LO_SEL_SPAWN) {
            f32 rx, ry, rw, rh;
            LoCreatureRect(lo.sel, &rx, &ry, &rw, &rh);
            sprintf_s(text, sizeof(text), "%%%d · %d px", LoSpawnPercent(), (int)(rh + 0.5f));
        } else if (lo.resize == LO_GRIP_LIGHT || lo.resize == LO_GRIP_GUARD) {
            f32 px, py;
            int radius = 0;
            if (lo.resize == LO_GRIP_LIGHT)
                LoLightNow(LoLightRow(), &px, &py, &radius);
            else
                LoGuardNow(&px, &py, &radius);
            sprintf_s(text, sizeof(text), "yarıçap %d", radius);
        } else if (lo.resize == LO_GRIP_CORNER) {
            EdLvRecord r = LoPartitionNow(lo.sel);
            sprintf_s(text, sizeof(text), "köşe %d, %d", r.pts[lo.corner * 2], r.pts[lo.corner * 2 + 1]);
        } else if (lo.resize == LO_GRIP_PATROL) {
            f32 px, py;
            int dx = 0, dy = 0;
            LoPatrolNow(&px, &py, &dx, &dy);
            sprintf_s(text, sizeof(text), "devriye %d, %d", dx, dy);
        } else if (lo.resize == LO_GRIP_FLEE || lo.resize == LO_GRIP_FLEE_RADIUS) {
            EdFlee f;
            f32 hw, hd;
            if (!LoFleeNow(&f, &hw, &hd)) return;
            if (lo.resize == LO_GRIP_FLEE)
                sprintf_s(text, sizeof(text), "%d. durak", lo.corner + 1);
            else
                sprintf_s(text, sizeof(text), "kaçma yarıçapı %d", f.radius);
        } else if (lo.resize == LO_GRIP_SPRITE)
            sprintf_s(text, sizeof(text), "%%%d",
                      (int)(EdLvPropScale(ed.doc.props[lo.sel].name) * LoSpriteFactor() * 100.0f + 0.5f));
        else if (lo.resize == LO_GRIP_BOX)
            sprintf_s(text, sizeof(text), "%d × %d", w, h);
        else
            sprintf_s(text, sizeof(text), "%d, %d", x, y);
        LoLabel(lo.cur_x, lo.cur_y, text);
        return;
    }
    if (lo.hover_kind == LO_SEL_NONE || lo.drag) return;
    int keep_kind = lo.sel_kind, keep = lo.sel;
    lo.sel_kind = lo.hover_kind, lo.sel = lo.hover_sel;
    bool ok = LoSelRect(&x, &y, &w, &h);
    lo.sel_kind = keep_kind, lo.sel = keep;
    if (!ok) return;
    const char* name = lo.hover_kind == LO_SEL_PROP    ? ed.doc.props[lo.hover_sel].name
                       : lo.hover_kind == LO_SEL_SPAWN ? ed_spawns[lo.hover_sel].name
                       : lo.hover_kind == LO_SEL_AREA  ? ed_areas[lo.hover_sel].name
                       : lo.hover_kind == LO_SEL_DOOR  ? ed_doors[lo.hover_sel].target
                       : lo.hover_kind == LO_SEL_START ? "oyuncu"
                       : lo.hover_kind == LO_SEL_RECORD && ed_lv_records[lo.hover_sel].kind == ED_REC_LIGHT
                           ? ed_lv_records[lo.hover_sel].name
                           : "kayıt";
    f32 lx = (f32)x, ly = (f32)y, lw, lh;
    if (lo.hover_kind == LO_SEL_START) EdPlayerRect((f32)ed.doc.x, (f32)ed.doc.y, &lx, &ly, &lw, &lh);
    if (lo.hover_kind == LO_SEL_SPAWN) LoCreatureRect(lo.hover_sel, &lx, &ly, &lw, &lh);
    LoLabel(lx, ly, name);
}
static void LoObjects(ShRect r, int room) {
    const ShTheme* t = &shu.theme;
    if (!EdLvRoom(room)) {
        ShBroken(r, room, ed.error);
        return;
    }
    if (!lo.ready) {
        lo.ready = true;
        lo.drag_asset = -1;
        lo.hover_kind = LO_SEL_NONE;
        lo.fit_room = -1;
    }
    if (lo.fit_room != room) { // oda ilk acilinca tuvale sigar
        lo.fit_room = room;
        lo.fit_pending = true;
    }
    if (lv.room != room) {
        lv.room = room;
        lv.pan_x = lv.pan_y = 0;
        if (lo.sel_kind != LO_SEL_TEMPLATE) lo.sel_kind = LO_SEL_NONE; // sablon projenindir: secili kalir
        lo.fit_pending = true; // oda acilinca tuvale sigar
        EdSelect(-1);
    }
    LvEnsure(room); // tilemap altta gorunur
    // Arac cubugu: izgara, yakinlastirma, sigdir, kamera gorusu.
    LoToolbar((ShRect){r.x, r.y, r.w, ShDp(28)});
    f32 body_y = r.y + ShDp(34), body_h = r.h - ShDp(34) - ShDp(24);
    f32 side = fminf(fmaxf(r.w * 0.42f, ShDp(140)), ShDp(560)); // panel genis: gorseller ve ozellikler rahat okunur
    if (r.w - side - ShDp(6) < ShDp(80)) side = fmaxf(ShDp(60), r.w - ShDp(86));
    side = ShInnerSplit(0, (ShRect){r.x, body_y, r.w, body_h}, side, ShDp(6), true); // kenardan surukle
    ShRect canvas = {r.x, body_y, r.w - side - ShDp(6), body_h}, panel = {r.x + r.w - side, body_y, side, body_h};
    if (canvas.w > 8 && canvas.h > 8) {
        lv.canvas_rect = canvas;
        if (lo.fit_pending) {
            lo.fit_pending = false;
            LoFit();
        } else
            LoRefit();
        LoKeys(ShHover(r));
        LoCanvasInput(canvas);
        lv.overlay = LoOverlay;
        LvDrawCanvas(canvas);
        lv.overlay = NULL;
        LoLabels();
    }
    if (panel.h > ShDp(60)) {
        f32 split = panel.h * 0.5f, tab_h = ShDp(30);
        LoPanelTabs((ShRect){panel.x, panel.y, panel.w, tab_h});
        ShRect top = {panel.x, panel.y + tab_h + ShDp(4), panel.w, split - tab_h - ShDp(8)};
        if (lo.panel_tab == 2) // gorseller alttaki tarayicida (LoImages, shell.c)
            LoList(top);
        else
            LoPalette(top);
        LoInspector((ShRect){panel.x, panel.y + split, panel.w, panel.h - split});
    }
    LoImageDrag(); // gorsel surukle-birak (hayalet en ustte)
    char hint[160];
    if (lo.place != LO_PLACE_NONE)
        strcpy_s(hint, sizeof(hint), "Yerleştirmek için tuvale tıkla (Esc vazgeçer).");
    else if (ShHover(canvas))
        sprintf_s(hint, sizeof(hint),
                  lo.sel_kind == LO_SEL_START ? "%d, %d · Oyuncu: sürükle taşı, sarı köşe ya da +/- boy, oklar kaydır, çift tık Animatörde aç"
                  : lo.sel_kind == LO_SEL_SPAWN
                      ? "%d, %d · Yaratık: sürükle taşı, sarı köşe ya da +/- boy, çift tık şablonu, sağ tık menü, Ctrl+D çoğalt, Del sil"
                  : "%d, %d · Sürükle; Shift+tık grup; boşta sürükle bant; R döndür, F ayna, +/- ölçek, Ctrl+D çoğalt, Del sil",
                  (int)LoWorldX(shu.in.mx), (int)LoWorldY(shu.in.my));
    else
        strcpy_s(hint, sizeof(hint), "Seç ve sürükle (önizlemede de); köşeler ölçek ve kutu, üstteki daire döndürür.");
    ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - ShDp(22), r.w - ShDp(8), ShDp(22)}, 12, lv.status[0] ? 0xE5C07B : t->dim,
             lv.status[0] ? lv.status : hint);
}

#include "level_world_screen.c" // Dunya kipi
// --- Ust serit ve kip secimi ---------------------------------------------------------------------------------------------
static void LoRules(ShRect r, int room);             // level_rules_screen.c (25.11a)
static void LoDatabase(ShRect r, int* selected);     // level_database_screen.c (25.11c)
// Oda dosyasinin bir satiri (Sorunlar, kullanimlar): satirin anlattigi nesne, alan, yaratik ya da kapi secilir, tuval oraya
// gider. Nesnesi olmayan satirda (muzik, isik ayari ...) odanin kendisi secilir: ayar sag paneldedir.
static void LoSelectLine(const char* line) {
    char copy[512];
    char* w[ED_WORDS];
    const int n = EdWords(line, copy, sizeof(copy), w);
    int kind = LO_SEL_ROOM, index = 0;
    f32 x = -1, y = -1;
    if (n >= 3 && !strcmp(w[0], "door")) {
        const int side = EdSideIndex(w[1]), offset = atoi(w[2]);
        for (int i = 0; i < ed_door_count; ++i)
            if (ed_doors[i].side == side && ed_doors[i].offset == offset) {
                kind = LO_SEL_DOOR, index = i;
                x = side == 0 ? 0 : side == 1 ? (f32)ed.doc.width : (f32)offset;
                y = side == 2 ? 0 : side == 3 ? (f32)ed.doc.height : (f32)offset;
            }
    }
    for (int k = 1; k < n && kind == LO_SEL_ROOM; ++k) { // ad cogunlukla ikinci sozcuk; "chase ... enemy ad" gibi satirlarda sonra
        for (int i = 0; i < ed.doc.count; ++i)
            if (!strcmp(ed.doc.props[i].name, w[k])) {
                f32 bw, bd;
                kind = LO_SEL_PROP, index = i;
                EdLvPropBox(i, &x, &y, &bw, &bd);
                x += bw * 0.5f, y += bd * 0.5f;
            }
        for (int i = 0; i < ed_spawn_count && kind == LO_SEL_ROOM; ++i)
            if (!strcmp(ed_spawns[i].name, w[k])) kind = LO_SEL_SPAWN, index = i, x = (f32)ed_spawns[i].x, y = (f32)ed_spawns[i].y;
        for (int i = 0; i < ed_area_count && kind == LO_SEL_ROOM; ++i)
            if (!strcmp(ed_areas[i].name, w[k]))
                kind = LO_SEL_AREA, index = i, x = (f32)ed_areas[i].x + (f32)ed_areas[i].w * 0.5f, y = (f32)ed_areas[i].y + (f32)ed_areas[i].d * 0.5f;
    }
    lv.mode = LV_MODE_OBJECTS;
    lo.sel_kind = kind, lo.sel = index;
    if (kind == LO_SEL_PROP) EdSelect(index);
    if (x >= 0) LoCenterOn(x, y);
    char text[160];
    snprintf(text, sizeof(text), kind == LO_SEL_ROOM ? "Odanın ayarı: %.100s" : "Buraya gelindi: %.100s", line);
    LvSetStatus(text);
}
static void LvLevelScreen(ShRect r, int* selected) {
    static const char* tabs[5] = {"Tilemap", "Nesneler", "Dünya", "Olaylar", "Veritabanı"};
    static int shown = -1; // soldaki listede sablona tiklamak panelini acar
    static int entries = -1; // icerik sayisi: ayni kaldiysa sablonun adi degismistir, azaldiysa silinmistir
    if (lo_goto_room >= 0) { // kapidan goturdugu odaya
        if (lo_goto_room < ed.project.count) *selected = lo_goto_room, ShPvSetRoom(ed.project.entries[lo_goto_room].file); // onizleme de o odada
        lo_goto_room = -1;
        lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
        LvSetStatus("Kapının götürdüğü oda açıldı.");
    }
    if (*selected != shown) {
        shown = *selected;
        if (shown >= 0 && shown < ed.project.count && ed.project.entries[shown].type == MAG_CONTENT_TEMPLATE &&
            !(lo.sel_kind == LO_SEL_TEMPLATE && lo.sel == shown))
            LoSelectTemplate(shown, "");
    }
    if (lo.sel_kind == LO_SEL_TEMPLATE) { // siralar kayar (yeni icerik, silme, geri al): kimlikten bulunur
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", lo.tpl_id);
        int at = EdFindAsset(ref);
        if (at < 0 && entries == ed.project.count && lo.sel >= 0 && lo.sel < ed.project.count &&
            ed.project.entries[lo.sel].type == MAG_CONTENT_TEMPLATE)
            LoSelectTemplate(at = lo.sel, ""); // adi degisti (silinende yerine kayan baska sablon acilmaz)
        if (at < 0)
            lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
        else
            lo.sel = at;
    }
    entries = ed.project.count;
    f32 x = r.x, h = ShDp(30);
    ShFill((ShRect){r.x, r.y + h - 1, r.w, 1}, shu.theme.border); // sekme cizgisi
    for (int i = 0; i < 5; ++i) {
        f32 w = ShTabWidth(tabs[i]);
        if (ShTab(ShId("lv.tab", i), (ShRect){x, r.y, w, h}, tabs[i], lv.mode == i)) {
            lv.mode = i;
            lv.status[0] = 0;
        }
        x += w + ShDp(2);
    }
    // Buradan oyna ve isi haritasi (yer varsa).
    f32 rest = r.x + r.w - x - ShDp(8);
    f32 play_w = ShButtonIconWidth("Buradan oyna"), heat_w = ShButtonIconWidth("Isı"), ghost_w = ShButtonIconWidth("Botlar");
    int room = LvRoom(*selected);
    // Oda ilk gorundugunde tilemap'i yoksa Nesneler kipi (Tilemap kipi orada yalniz "tilemap kur" panelidir).
    static int mode_room = -1;
    if (room != mode_room) {
        mode_room = room;
        if (room >= 0 && lv.mode == LV_MODE_TILES) {
            LvEnsure(room);
            if (!ed_paint.open) lv.mode = LV_MODE_OBJECTS;
        }
    }
    if (rest >= play_w + heat_w + ShDp(4) && (lv.mode == LV_MODE_TILES || lv.mode == LV_MODE_OBJECTS)) {
        if (ShButtonIcon(ShId("lv.here", 0), (ShRect){r.x + r.w - play_w - heat_w - ShDp(4), r.y + ShDp(2), play_w, h - ShDp(6)},
                         SHI_PLAY, "Buradan oyna", SH_BUTTON_QUIET, lo.play_here))
            lo.play_here = !lo.play_here;
        if (ShButtonIcon(ShId("lv.heat", 0), (ShRect){r.x + r.w - heat_w, r.y + ShDp(2), heat_w, h - ShDp(6)}, SHI_FIRE, "Isı",
                         SH_BUTTON_QUIET, lo.heat)) {
            lo.heat = !lo.heat;
            lo.heat_room = -1;
            EdPlaytestLoad(false);
            if (lo.heat && room >= 0 && !LoHeat(room) && !EdPlaytestIn(room))
                LvSetStatus("Bu oda için ısı haritası yok: botları çalıştır ya da oyuncu kaydı (.magtest) bırak.");
        }
    }
    if (rest >= play_w + heat_w + ghost_w + ShDp(8) && (lv.mode == LV_MODE_TILES || lv.mode == LV_MODE_OBJECTS)) {
        ShRect b = {r.x + r.w - play_w - heat_w - ghost_w - ShDp(8), r.y + ShDp(2), ghost_w, h - ShDp(6)};
        ShFieldSeen(ShId("lv.ghost", 0), b);
        if (ShButtonIcon(ShId("lv.ghost", 0), b, SHI_WALK, "Botlar", SH_BUTTON_QUIET, lo.ghost)) lo.ghost = !lo.ghost;
        ShHint(b, "Son bot denemelerinin yürüdüğü yollar ve oyuncunun ulaşamadığı yerler");
    }
    if (lo.ghost && room >= 0 && (lv.mode == LV_MODE_TILES || lv.mode == LV_MODE_OBJECTS)) {
        static char text[220], last[220];
        LoGhostText(room, text, sizeof(text));
        if (strcmp(text, last) || !lv.status[0]) LvSetStatus(text), strcpy_s(last, sizeof(last), text); // oteki iletilerin ustune yazmaz
    }
    if (lo.heat && room >= 0) LoHeat(room);
    ShRect body = {r.x, r.y + h + ShDp(8), r.w, r.h - h - ShDp(8)};
    // Buradan oyna: tuvale tik onizlemeyi o noktada baslatir (girdi tuvale gitmez).
    if (lo.play_here && shu.in.pressed && ShHover(lv.canvas_rect) && room >= 0 && (lv.mode == LV_MODE_TILES || lv.mode == LV_MODE_OBJECTS)) {
        f32 wx = (shu.in.mx - lv.canvas_rect.x) / lv.zoom + lv.pan_x, wy = (shu.in.my - lv.canvas_rect.y) / lv.zoom + lv.pan_y;
        if (EdDirty()) EdLvSave();
        bool ok = ShPvStartAt(ed.project.entries[room].file, true, wx - 15, wy - 40);
        if (ok) sh_pv.focus = true;
        LvSetStatus(ok ? "Önizleme bu noktadan başladı (klavye önizlemede; Esc bırakır)." : sh_pv.status);
        lo.play_here = false;
        shu.in.pressed = false;
    }
    if (lo.focus_want && room == lo.focus_room && ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) {
        lo.focus_want = false;
        lv.mode = LV_MODE_OBJECTS;
        int best = -1;
        f32 best_d = 1e30f;
        for (int i = 0; i < ed.doc.count; ++i) {
            f32 bx, by, bw, bd;
            EdLvPropBox(i, &bx, &by, &bw, &bd);
            f32 dx = bx + bw * 0.5f - lo.focus_x, dy = by + bd * 0.5f - lo.focus_y, d = dx * dx + dy * dy;
            if (d < best_d) best_d = d, best = i;
        }
        if (best >= 0) {
            lo.sel_kind = LO_SEL_PROP;
            lo.sel = best;
            EdSelect(best);
        }
        LoCenterOn(lo.focus_x, lo.focus_y);
        lo.heat = true;
        lo.heat_room = -1;
        LvSetStatus(best >= 0 ? "Bulgunun yeri: en yakın nesne seçili, ısı haritası açık." : "Bulgunun yeri (odada nesne yok).");
    }
    if (lo.focus_line_room >= 0 && room == lo.focus_line_room && ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) {
        lo.focus_line_room = -1;
        LoSelectLine(lo.focus_line);
    }
    if (lo_goto_stats || lo_goto_regions) lv.mode = LV_MODE_DATA;
    if (lv.mode == LV_MODE_TILES) {
        lv.overlay = lo.heat || lo.ghost ? LoOverlay : NULL;
        LvScreen(body, *selected);
        lv.overlay = NULL;
    } else if (lv.mode == LV_MODE_OBJECTS) {
        if (room < 0)
            LvNoRoom(body, *selected);
        else
            LoObjects(body, room);
    } else if (lv.mode == LV_MODE_RULES)
        LoRules(body, room);
    else if (lv.mode == LV_MODE_DATA)
        LoDatabase(body, selected);
    else
        LoWorld(body, selected);
}
