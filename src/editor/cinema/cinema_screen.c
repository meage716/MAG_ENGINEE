// Sinematik rolunun ekrani (Eksikler 8). Ustte sahne secici, oynatma ve zaman; ortada sahnenin o andaki goruntusu (motorun
// kendi cizimi: MagCinemaScene); sagda secilenin ozellikleri; altta zaman cizelgesi: kamera ve katman satirlari (anahtarlar),
// isaret seritleri (alt yazi, ses, hareket, oyun, akis). Tuvalde katmani surukle: ozelligin birden cok anahtari varsa oynatma
// basinda anahtar acilir. Odanin ustunde oynayan sahnede iki gorunus var: Kamera (oyuncunun gorecegi) ve Oda (yuruyus yollari,
// kameranin gezisi). Suruklerken degisiklik bellekte kalir, birakinca dosyaya yazilir (Ctrl+Z). Model: editor_cinema.c.
enum { CV_SEL_SCENE, CV_SEL_LAYER, CV_SEL_CAMERA, CV_SEL_CUE };
enum {
    CV_DRAG_NONE,
    CV_DRAG_MOVE, // tuval: katmanin yeri
    CV_DRAG_SCALE,
    CV_DRAG_ROTATE,
    CV_DRAG_TARGET, // oda gorunusu: yurume hedefi ya da efekt yeri
    CV_DRAG_CAMERA, // oda gorunusu: kamera anahtarinin yeri
    CV_DRAG_HEAD, // zaman cizelgesi: oynatma basi
    CV_DRAG_END, // sahnenin sonu
    CV_DRAG_KEY,
    CV_DRAG_BAR,
    CV_DRAG_BAR_FROM,
    CV_DRAG_BAR_TO,
    CV_DRAG_CUE,
    CV_DRAG_CUE_LEN,
    CV_DRAG_PAN // tuval: secili kamera goruntuyu kaydirir
};
enum { CV_LANE_TEXT, CV_LANE_SOUND, CV_LANE_STAGE, CV_LANE_GAME, CV_LANE_FLOW, CV_LANES };
static const char* const cv_lane_names[CV_LANES] = {"Alt yazı, seçim", "Ses", "Oyuncular, efekt", "Oyun", "Akış"};
static const u32 cv_lane_colors[CV_LANES] = {0xD9A55B, 0x7DBE8A, 0xB48EDB, 0x6FA8DC, 0xD9736B};
enum { CV_INNER_PANEL = 11, CV_INNER_TIMELINE = 12 }; // sh_inner yuvalari (dp)
static struct {
    f32 ms; // oynatma basi
    bool play, frozen; // frozen: testlerde saat donuk
    ULONGLONG clock;
    int from; // oynatma bu kareyle basladi: tam bu andaki sesler de duyulur (-1 yok)
    int sel, layer, key, cue; // key: -1 anahtar secili degil
    bool plan; // oda sahnesi: Oda gorunusu
    ShZoom zoom, plan_zoom;
    GameOffscreenBuffer frame, room;
    ShRect canvas_rect, scene; // scene: sahnenin (ya da odanin) ekrandaki yeri
    f32 k; // ekran pikseli / sahne birimi
    int drag, drag_index, start_ms;
    f32 mx, my, start[4];
    bool moved;
    f32 guide_x, guide_y; // ortaya hizalama cizgisi (-1 yok)
    f32 tl_zoom, tl_scroll, tl_content; // tl_zoom 1: butun sahne sigar
    int t0; // cizelgenin sol kenari (ms)
    ShRect tl_rect, track; // track: izlerin alani
    f32 px; // piksel / ms
    ShPanDrag tl_pan;
    ShRect cue_rect[MAG_CINE_CUES];
    f32 panel_scroll, panel_content;
    char status[240], want_play[96];
    bool want_image, want_preview;
    int preview_from;
    char actor[32]; // oda gorunusunde secili oyuncu/nesne
    int clip; // 0 yok, 1 anahtar, 2 isaret, 3 katman
    MagCineKey clip_key;
    MagCineCue clip_cue;
    char clip_layer[32];
    int menu_ms, menu_index;
    f32 menu_x, menu_y;
    uint64_t area_id;
    char area_key[48]; // yazilmakta olan metnin hedefi ("cue:s1", "layer:yazi")
    char asset_id[64], room_tried[80];
    unsigned room_revision;
    int want_select; // yeni sahne: kabuk listede secer (-1 yok)
} cv = {.key = -1, .cue = -1, .layer = -1, .from = -1, .tl_zoom = 1, .actor = "player", .want_select = -1, .guide_x = -1, .guide_y = -1};

static void CvStatus(const char* text) { strncpy_s(cv.status, sizeof(cv.status), text ? EdExplained(text) : "", _TRUNCATE); }
static bool CvDone(bool ok, const char* text) {
    CvStatus(ok ? text : ed.error[0] ? ed.error : "Olmadı.");
    return ok;
}
static void CvSelect(int sel, int index) {
    cv.sel = sel;
    cv.key = -1;
    if (sel == CV_SEL_LAYER) cv.layer = index;
    if (sel == CV_SEL_CUE) cv.cue = index;
    cv.panel_scroll = 0;
}
static int CvTrack(void) { // secili anahtar izi: katman ya da kamera (-2 yok)
    return cv.sel == CV_SEL_CAMERA ? MAG_CINE_CAMERA : cv.sel == CV_SEL_LAYER ? cv.layer : -2;
}
static void CvClamp(void) { // geri al, dis degisiklik: siralar kaymis olabilir
    const MagCinemaDef* d = &ed_cine.def;
    if (cv.sel == CV_SEL_LAYER && (cv.layer < 0 || cv.layer >= d->layer_count)) cv.sel = CV_SEL_SCENE;
    if (cv.sel == CV_SEL_CUE && (cv.cue < 0 || cv.cue >= d->cue_count)) cv.sel = CV_SEL_SCENE;
    if (cv.key >= 0 && (cv.key >= d->key_count || d->keys[cv.key].layer != CvTrack())) cv.key = -1;
    cv.ms = Clamp(cv.ms, 0, (f32)d->length);
}
static int CvNow(void) { return (int)(cv.ms + 0.5f); }
static void CvGo(int ms) {
    cv.ms = (f32)(ms < 0 ? 0 : ms > ed_cine.def.length ? ed_cine.def.length : ms);
    cv.play = false;
    if (cv.key >= 0 && cv.key < ed_cine.def.key_count && ed_cine.def.keys[cv.key].t != CvNow()) // panel hep oynatma basindaki ani gosterir
        cv.key = EdCineKeyFind(ed_cine.def.keys[cv.key].layer, CvNow());
}
static void CvPlay(bool on) {
    if (on && cv.ms >= (f32)ed_cine.def.length) cv.ms = 0;
    cv.play = on && ed_cine.ok;
    cv.clock = 0;
    cv.from = cv.play ? CvNow() : -1;
}
// Onizleme oyunun icinde bu sahneyi oynatir (preview.c SH_PV_CINEMA).
static void CvWatch(int ms) {
    cv.play = false;
    cv.want_preview = true;
    cv.preview_from = ms;
    CvStatus(ms > 0 ? "Oyunda buradan oynuyor (sağdaki önizleme)." : "Oyunda baştan oynuyor (sağdaki önizleme).");
}
static void CvClock(void) {
    const MagCinemaDef* d = &ed_cine.def;
    ULONGLONG now = GetTickCount64();
    f32 dt = cv.clock && !cv.frozen ? (f32)(now - cv.clock) : 0;
    cv.clock = now;
    if (!cv.play) return;
    if (dt > 100) dt = 100;
    const f32 was = cv.ms;
    cv.ms += dt;
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (c->kind == MAG_CC_SOUND && (f32)c->t <= cv.ms && ((f32)c->t > was || c->t == cv.from)) strcpy_s(cv.want_play, sizeof(cv.want_play), c->ref);
    }
    cv.from = -1;
    if (cv.ms >= (f32)d->length) {
        if (d->loop >= 0) cv.ms = (f32)d->loop + fmodf(cv.ms - (f32)d->length, (f32)(d->length - d->loop));
        else cv.ms = (f32)d->length, cv.play = false;
    }
    sh_live = 2; // kabuk her adimda yeniden cizer
}
static void CvTime(int ms, char* out, size_t cap) { snprintf(out, cap, "%d:%02d.%d", ms / 60000, ms / 1000 % 60, ms / 100 % 10); }
static int CvLane(int kind) {
    switch (kind) {
    case MAG_CC_SAY:
    case MAG_CC_TALK:
    case MAG_CC_WAIT:
    case MAG_CC_CHOICE: return CV_LANE_TEXT;
    case MAG_CC_SOUND:
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE: return CV_LANE_SOUND;
    case MAG_CC_MOVE:
    case MAG_CC_FACE:
    case MAG_CC_ANIM:
    case MAG_CC_SHOW:
    case MAG_CC_HIDE:
    case MAG_CC_EFFECT:
    case MAG_CC_SHAKE: return CV_LANE_STAGE;
    case MAG_CC_ROOM:
    case MAG_CC_MARK:
    case MAG_CC_JUMP: return CV_LANE_FLOW;
    default: return CV_LANE_GAME;
    }
}
static const char* CvRefName(const char* ref) { // "@image.gok" -> "gok"
    const char* dot = strchr(ref, '.');
    return ref[0] == '@' && dot ? dot + 1 : ref;
}
static const char* CvObjectName(const char* name) { return !strcmp(name, "player") ? "Oyuncu" : name; }
static void CvPlain(const char* text, char* out, size_t cap) { // etiketsiz yazi: {mood mutlu} gorunmez
    size_t n = 0;
    for (const char* p = text; *p && n + 1 < cap; ++p) {
        if (*p == '{' && p[1] != '{' && strchr(p, '}')) {
            p = strchr(p, '}');
            continue;
        }
        if (n || *p != ' ') out[n++] = *p;
    }
    out[n] = 0;
}
static void CvCueLabel(const MagCineCue* c, char* out, size_t cap) {
    char text[200], target[40];
    switch (c->kind) {
    case MAG_CC_SAY: CvPlain(c->text, out, cap); break;
    case MAG_CC_CHOICE:
        snprintf(out, cap, "? %s", MagCineChoice(c, 0, text, sizeof(text), target, sizeof(target)) ? text : "");
        break;
    case MAG_CC_SHAKE: snprintf(out, cap, "Sarsıntı %d", c->n); break;
    case MAG_CC_FLAG: snprintf(out, cap, "%s = %d", c->ref, c->n); break;
    case MAG_CC_VALUE: snprintf(out, cap, "%s %s%d", c->ref, !strcmp(c->word, "add") ? (c->n >= 0 ? "+" : "") : "= ", c->n); break;
    case MAG_CC_MOVE: snprintf(out, cap, "%s yürür", CvObjectName(c->ref)); break;
    case MAG_CC_FACE: snprintf(out, cap, "%s döner", CvObjectName(c->ref)); break;
    case MAG_CC_ANIM: snprintf(out, cap, "%s: %s", CvObjectName(c->ref), c->word); break;
    case MAG_CC_SHOW: snprintf(out, cap, "%s görünür", CvObjectName(c->ref)); break;
    case MAG_CC_HIDE: snprintf(out, cap, "%s gizlenir", CvObjectName(c->ref)); break;
    case MAG_CC_WAIT: snprintf(out, cap, "Tuşu bekle"); break;
    case MAG_CC_MARK: snprintf(out, cap, "%s", c->id); break;
    case MAG_CC_JUMP: snprintf(out, cap, "→ %s", !strcmp(c->id, "end") ? "son" : c->id); break;
    case MAG_CC_MUSIC:
    case MAG_CC_AMBIENCE: snprintf(out, cap, "%s: %s", ed_cine_cue_names[c->kind], c->ref[0] == '@' ? CvRefName(c->ref) : "sus"); break;
    case MAG_CC_EVENT: snprintf(out, cap, "%s", c->ref); break;
    default: snprintf(out, cap, "%s", CvRefName(c->ref)); break;
    }
    for (char* p = out; *p; ++p)
        if (*p == '\n') *p = ' ';
}

// --- Tuval: sahnenin karesi --------------------------------------------------------------------------------------------------------
static void CvLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 color, f32 gap, ShRect clip) { // noktali cizgi (gap 0: duz)
    f32 len = hypotf(x1 - x0, y1 - y0), step = gap > 0 ? gap : 1.5f;
    for (f32 a = 0; a <= len; a += step) {
        f32 u = len > 0 ? a / len : 0;
        ShFillClip((ShRect){x0 + (x1 - x0) * u - 1, y0 + (y1 - y0) * u - 1, 2, 2}, clip, color);
    }
}
static void CvDiamond(f32 cx, f32 cy, int r, u32 color, ShRect clip) {
    for (int dy = -r; dy <= r; ++dy) {
        f32 w = (f32)(r - abs(dy));
        ShFillClip((ShRect){cx - w, cy + (f32)dy, w * 2 + 1, 1}, clip, color);
    }
}
static void CvDot(f32 x, f32 y, u32 color, ShRect clip) {
    f32 s = ShDp(4);
    ShFillClip((ShRect){x - s - 1, y - s - 1, 2 * s + 2, 2 * s + 2}, clip, 0x0A0A0A);
    ShFillClip((ShRect){x - s, y - s, 2 * s, 2 * s}, clip, color);
}
// Sahnenin odasi editorde acilir (planin nesneleri ve duvarlari ordan cizilir).
static bool CvRoomReady(void) {
    int a = ed_cine.room[0] ? EdFindAsset(ed_cine.room) : -1;
    if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_ROOM) return false;
    if (ed.loaded && !strcmp(ed.file, ed.project.entries[a].file)) {
        LvEnsure(a);
        return true;
    }
    if (!strcmp(cv.room_tried, ed_cine.room) && cv.room_revision == ed_revision) return false; // acilamadi: her karede deneme
    strcpy_s(cv.room_tried, sizeof(cv.room_tried), ed_cine.room);
    if (!EdLvRoom(a)) return CvStatus(ed.error), cv.room_revision = ed_revision, false;
    cv.room_revision = ed_revision;
    LvEnsure(a);
    lo.fit_pending = true; // seviye ekranina donunce kendi yakinlastirmasi
    return true;
}
static int cv_room_ms;
static bool CvHidden(const char* name) { return EdCineHidden(name, cv_room_ms); }
// Oda, ms anindaki oyuncularla: seviye tuvalinin cizimi (isaretler olmadan) verilen yakinlastirmayla hedefe.
static void CvRoomInto(GameOffscreenBuffer* target, ShRect r, f32 zoom, f32 pan_x, f32 pan_y, int ms) {
    static MagLayout keep_doc;
    const f32 z = lv.zoom, x = lv.pan_x, y = lv.pan_y;
    const ShRect rect = lv.canvas_rect;
    const int mode = lv.mode, sel_kind = lo.sel_kind, sel = lo.sel, place = lo.place, selected = ed.selected;
    const bool heat = lo.heat, drag = lo.drag;
    const GameOffscreenBuffer buffer = lv.canvas;
    GameOffscreenBuffer* to = shu.target;
    static struct {
        int x, y;
    } keep_spawn[ED_SPAWN_LIMIT];
    keep_doc = ed.doc;
    cv_room_ms = ms;
    for (int i = 0; i < ed_spawn_count; ++i) {
        f32 fx, fy, sx, sy;
        keep_spawn[i].x = ed_spawns[i].x, keep_spawn[i].y = ed_spawns[i].y;
        if (!EdCineMoves(ed_spawns[i].name) || !EdCineFeetAt(ed_spawns[i].name, ms, &fx, &fy) || !EdCineFeetAtStart(ed_spawns[i].name, &sx, &sy)) continue;
        ed_spawns[i].x += (int)(fx - sx), ed_spawns[i].y += (int)(fy - sy);
    }
    for (int i = 0; i < ed.doc.count; ++i) {
        f32 fx, fy;
        MagLayoutProp* p = &ed.doc.props[i];
        if (!EdCineMoves(p->name) || !EdCineFeetAt(p->name, ms, &fx, &fy)) continue;
        p->x = (int)(fx - (f32)p->w * 0.5f), p->y = (int)(fy - (f32)p->d);
    }
    f32 px, py;
    if (EdCineFeetAt("player", ms, &px, &py)) ed.doc.x = (int)px - 15, ed.doc.y = (int)py - 40;
    lv.canvas = cv.room;
    lv.zoom = zoom, lv.pan_x = pan_x, lv.pan_y = pan_y;
    lv.mode = LV_MODE_OBJECTS;
    lo.sel_kind = LO_SEL_NONE, lo.sel = -1, lo.place = 0, lo.heat = lo.drag = false;
    ed.selected = -1;
    lo.plain = lv.plain = true;
    lo.hidden = CvHidden;
    shu.target = target;
    lv.overlay = LoOverlay;
    LvDrawCanvas(r);
    lv.overlay = NULL;
    shu.target = to;
    lo.plain = lv.plain = false;
    lo.hidden = NULL;
    for (int i = 0; i < ed_spawn_count; ++i) ed_spawns[i].x = keep_spawn[i].x, ed_spawns[i].y = keep_spawn[i].y;
    cv.room = lv.canvas;
    lv.canvas = buffer;
    lv.zoom = z, lv.pan_x = x, lv.pan_y = y, lv.canvas_rect = rect, lv.mode = mode;
    lo.sel_kind = sel_kind, lo.sel = sel, lo.place = place, lo.heat = heat, lo.drag = drag;
    ed.selected = selected;
    ed.doc = keep_doc;
}
static int CvSayAt(int ms) { // o anda gorunen alt yazi (-1 yok)
    const MagCinemaDef* d = &ed_cine.def;
    int found = -1;
    for (int i = 0; i < d->cue_count && d->cues[i].t <= ms; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (c->kind == MAG_CC_SAY) found = i;
        if (c->kind == MAG_CC_TALK) found = -1;
    }
    if (found < 0) return -1;
    const MagCineCue* c = &d->cues[found];
    return ms < c->t + (c->ms ? c->ms : 1000) ? found : -1; // suresiz alt yazi tusa kadar: cizelgede 1 sn gorunur
}
static bool CvSceneFrame(void) { // sahnenin karesi cv.frame'e; donus: cizildi
    const MagCinemaDef* d = &ed_cine.def;
    const int w = (int)d->w, h = (int)d->h, ms = CvNow();
    if (!LvBuffer(&cv.frame, w, h)) return false;
    const int keep_w = mag_view_w, keep_h = mag_view_h;
    GameOffscreenBuffer* old = mag_buffer;
    if (!d->cover) {
        if (CvRoomReady()) {
            f32 cx, cy, zoom;
            EdCineCamera(ms, &cx, &cy, &zoom);
            const f32 vw = d->w / zoom, vh = d->h / zoom;
            f32 x = Clamp(cx - vw * 0.5f, 0, fmaxf(0, (f32)ed.doc.width - vw)), y = Clamp(cy - vh * 0.5f, 0, fmaxf(0, (f32)ed.doc.height - vh));
            CvRoomInto(&cv.frame, (ShRect){0, 0, d->w, d->h}, zoom, floorf(x), floorf(y), ms);
        } else
            for (int i = 0; i < w * h; ++i) ((u32*)cv.frame.memory)[i] = 0x161616;
    }
    mag_project = ed.project;
    mag_buffer = &cv.frame;
    MagImageTarget(&cv.frame);
    mag_view_w = w, mag_view_h = h;
    const MagWindowLook keep_look = mag_windows[MAG_WIN_CAPTION];
    UiWindowLookOf(MAG_WIN_CAPTION, &mag_windows[MAG_WIN_CAPTION]);
    const int keep_hits = mag_ui_hit_count;
    MagCinemaScene(d, cv.ms, 0, 0, d->w, d->h, 0, 0);
    f32 floor_y = (f32)h - 18 - (f32)d->bars;
    const int say = CvSayAt(ms);
    if (say >= 0) {
        const MagCineCue* c = &d->cues[say];
        const MnCharacter* who = c->ref[0] == '@' ? MagPresentWho(MagFindContent(c->ref + 1)) : NULL;
        floor_y = MagDrawCaptionView(who, c->text, floor_y, 1, true);
    }
    for (int i = 0; i < d->cue_count; ++i) { // secim: aninda ya da seciliyken gorunur
        const MagCineCue* c = &d->cues[i];
        if (c->kind != MAG_CC_CHOICE || (ms < c->t || ms >= c->t + 600)) continue;
        static char text[MAG_CINE_CHOICES][200];
        const char* rows[MAG_CINE_CHOICES];
        char target[40];
        int n = 0;
        for (; n < c->n && MagCineChoice(c, n, text[n], sizeof(text[n]), target, sizeof(target)); ++n) rows[n] = text[n];
        MagDrawCaptionChoices(rows, n, 0, floor_y);
        break;
    }
    mag_ui_hit_count = keep_hits;
    mag_windows[MAG_WIN_CAPTION] = keep_look;
    mag_view_w = keep_w, mag_view_h = keep_h;
    mag_buffer = old;
    MagImageTarget(old);
    return true;
}
static bool CvSpot(int layer, MagCineSpot* s) { // katmanin ekrandaki yeri; donus: gorunur
    return MagCineSpotAt(&ed_cine.def, layer, cv.ms, cv.scene.x, cv.scene.y, cv.scene.w, cv.scene.h, 0, 0, s);
}
static f32 CvLayerZoom(int layer) { // kameranin yakinlasmasi bu katmanda
    const MagCinemaDef* d = &ed_cine.def;
    const f32 zoom = d->cover ? MagCineAt(d, MAG_CINE_CAMERA, MAG_CP_SCALE, cv.ms, 100) / 100.0f : 1;
    return fmaxf(0.01f, 1 + (zoom - 1) * (f32)d->layers[layer].depth / 100.0f);
}
static bool CvInside(const MagCineSpot* s, int layer, f32 mx, f32 my) { // fare katmanin dolu pikselinde mi
    const MagCineLayer* l = &ed_cine.def.layers[layer];
    f32 dx = mx - s->x, dy = my - s->y;
    if (s->rot) {
        const f32 a = -s->rot * 0.01745329f, c = cosf(a), n = sinf(a), x = dx * c - dy * n;
        dy = dx * n + dy * c, dx = x;
    }
    if (l->tile & 1) dx = fmodf(dx + s->w * 1000.5f, s->w) - s->w * 0.5f;
    if (l->tile & 2) dy = fmodf(dy + s->h * 1000.5f, s->h) - s->h * 0.5f;
    const f32 slack = l->kind == MAG_CL_TEXT ? ShDp(4) : 0;
    if (fabsf(dx) > s->w * 0.5f + slack || fabsf(dy) > s->h * 0.5f + slack) return false;
    const MagImage* im = s->image >= 0 ? MagImageAt(s->image) : NULL;
    if (!im || s->scale <= 0) return true;
    int px = (int)((dx + s->w * 0.5f) / s->scale), py = (int)((dy + s->h * 0.5f) / s->scale);
    if (s->flip) px = s->sw - 1 - px;
    px = s->sx + (px < 0 ? 0 : px >= s->sw ? s->sw - 1 : px), py = s->sy + (py < 0 ? 0 : py >= s->sh ? s->sh - 1 : py);
    if (px >= im->width || py >= im->height) return true;
    return (im->pixels[py * im->width + px] >> 24) >= 32;
}
static int CvPick(f32 mx, f32 my, int below) { // en ustteki katman; below >= 0: onun altindaki ilk katman
    for (int i = (below >= 0 ? below : ed_cine.def.layer_count) - 1; i >= 0; --i) {
        MagCineSpot s;
        if (CvSpot(i, &s) && s.alpha > 0.02f && CvInside(&s, i, mx, my)) return i;
    }
    return -1;
}
static void CvCorners(const MagCineSpot* s, f32 out[5][2]) { // dort kose ve dondurme tutamaci
    const f32 a = s->rot * 0.01745329f, c = cosf(a), n = sinf(a), hw = s->w * 0.5f, hh = s->h * 0.5f;
    const f32 local[5][2] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}, {0, -hh - ShDp(20)}};
    for (int i = 0; i < 5; ++i) out[i][0] = s->x + local[i][0] * c - local[i][1] * n, out[i][1] = s->y + local[i][0] * n + local[i][1] * c;
}
static void CvAskLayer(int layer) { // katman menusu
    static const char* items[] = {"Buraya anahtar koy\tK", "Buradan başlasın", "Burada bitsin", "-", "Öne al", "Arkaya al", "Çoğalt\tCtrl+D", "-", "Sil\tDelete"};
    cv.menu_index = layer;
    cv.menu_ms = CvNow();
    ShFieldMenuOpen(ShId("cv.lmenu", 0), shu.in.mx, shu.in.my, items, 9);
}
static const char* const cv_add_items[] = {"Görsel", "Animasyon", "Renk", "Yazı", "-", "PNG içeri al…"};
static const int cv_cue_menu[] = {MAG_CC_SAY,  MAG_CC_CHOICE, MAG_CC_TALK, MAG_CC_WAIT,  -1,           MAG_CC_SOUND, MAG_CC_MUSIC, MAG_CC_AMBIENCE, -1,
                                  MAG_CC_MOVE, MAG_CC_FACE,   MAG_CC_ANIM, MAG_CC_SHOW,  MAG_CC_HIDE,  MAG_CC_EFFECT, MAG_CC_SHAKE, -1,
                                  MAG_CC_FLAG, MAG_CC_VALUE,  MAG_CC_GIVE, MAG_CC_TAKE,  MAG_CC_QUEST, MAG_CC_EVENT, -1,           MAG_CC_ROOM,  MAG_CC_MARK, MAG_CC_JUMP};
enum { CV_CUE_MENU = sizeof(cv_cue_menu) / sizeof(cv_cue_menu[0]) };
static void CvAskCue(int ms, f32 x, f32 y) { // yeni isaret listesi
    static const char* items[CV_CUE_MENU];
    for (int i = 0; i < CV_CUE_MENU; ++i) items[i] = cv_cue_menu[i] < 0 ? "-" : ed_cine_cue_names[cv_cue_menu[i]];
    cv.menu_ms = ms;
    ShFieldMenuOpen(ShId("cv.addcue", 0), x, y, items, CV_CUE_MENU);
}
static void CvAddCue(int kind, int ms) {
    int at = EdCineCueAdd(kind, ms, cv.actor);
    if (CvDone(at >= 0, "İşaret eklendi: ayrıntısı sağda.")) CvSelect(CV_SEL_CUE, at), CvGo(ms);
}
static void CvAddLayer(int kind, int asset, const char* text) {
    int at = EdCineLayerAdd(kind, asset, text, 0);
    if (CvDone(at >= 0, "Katman eklendi: tuvalde sürükle, köşeden büyüt.")) CvSelect(CV_SEL_LAYER, at);
}
static void CvDelete(void) {
    if (cv.key >= 0) CvDone(EdCineKeyDelete(cv.key), "Anahtar silindi."), cv.key = -1;
    else if (cv.sel == CV_SEL_CUE) {
        if (CvDone(EdCineCueDelete(cv.cue), "İşaret silindi.")) CvSelect(CV_SEL_SCENE, 0);
    } else if (cv.sel == CV_SEL_LAYER) {
        if (CvDone(EdCineLayerDelete(cv.layer), "Katman silindi (Ctrl+Z geri alır).")) CvSelect(CV_SEL_SCENE, 0);
    }
}
static void CvDuplicate(void) {
    if (cv.sel == CV_SEL_CUE) {
        int at = EdCineCueCopy(cv.cue, CvNow() > ed_cine.def.cues[cv.cue].t ? CvNow() : ed_cine.def.cues[cv.cue].t + 500);
        if (CvDone(at >= 0, "İşaret çoğaltıldı.")) CvSelect(CV_SEL_CUE, at);
    } else if (cv.sel == CV_SEL_LAYER) {
        int at = EdCineLayerCopy(cv.layer);
        if (CvDone(at >= 0, "Katman anahtarlarıyla çoğaltıldı.")) CvSelect(CV_SEL_LAYER, at);
    }
}
static void CvAddKey(int track, int ms) {
    if (track < -1) { CvStatus("Önce bir katman ya da kamerayı seç."); return; }
    int at = EdCineKeyAdd(track, ms);
    if (CvDone(at >= 0, "Anahtar kondu: buradaki yeri ve boyu değiştir; aradaki hareketi motor oynatır.")) cv.key = at;
}
// Tuvalde birakilan ya da listeden eklenen icerik.
static bool CvDropAsset(int asset, f32 mx, f32 my) {
    if (!ed_cine.ok || asset < 0 || asset >= ed.project.count) return false;
    const int type = ed.project.entries[asset].type;
    const bool timeline = mx >= cv.track.x && my >= cv.tl_rect.y && mx < cv.track.x + cv.track.w && my < cv.tl_rect.y + cv.tl_rect.h;
    const int ms = timeline && cv.px > 0 ? cv.t0 + (int)((mx - cv.track.x) / cv.px) : CvNow();
    if (type == MAG_CONTENT_SOUND) {
        int at = EdCineCueAdd(MAG_CC_SOUND, ms, "");
        if (at < 0) return CvDone(false, "");
        snprintf(ed_cine.def.cues[at].ref, sizeof(ed_cine.def.cues[at].ref), "@%s", ed.project.entries[asset].id);
        if (CvDone(EdCineStore(), "Ses işareti kondu.")) CvSelect(CV_SEL_CUE, at);
        return true;
    }
    if (type != MAG_CONTENT_IMAGE && type != MAG_CONTENT_ANIMATION) return false;
    int at = EdCineLayerAdd(type == MAG_CONTENT_IMAGE ? MAG_CL_IMAGE : MAG_CL_ANIM, asset, NULL, timeline ? ms : 0);
    if (!CvDone(at >= 0, "Katman eklendi: tuvalde sürükle, köşeden büyüt.")) return false;
    CvSelect(CV_SEL_LAYER, at);
    const bool on = mx >= cv.canvas_rect.x && my >= cv.canvas_rect.y && mx < cv.canvas_rect.x + cv.canvas_rect.w && my < cv.canvas_rect.y + cv.canvas_rect.h;
    if (on && cv.k > 0 && !cv.plan && !(ed_cine.def.keys[EdCineKeyFind(at, 0)].mask >> MAG_CP_SCALE & 1)) { // birakilan yere (ortuyorsa ortada)
        (void)EdCinePut(at, MAG_CP_X, 0, floorf((mx - cv.scene.x) / cv.k), false);
        (void)EdCinePut(at, MAG_CP_Y, 0, floorf((my - cv.scene.y) / cv.k), false);
        (void)EdCineStore();
    }
    return true;
}
static bool CvDropFile(const wchar_t* path) { // Explorer'dan: PNG katman, WAV/OGG ses isareti
    if (!ed_cine.ok) return CvStatus("Önce bir sahne aç ya da ekle."), false;
    const wchar_t* dot = wcsrchr(path, L'.');
    char name[64];
    EdImageName(path, name, 64);
    int asset = -1;
    if (!EdLvSave()) return CvDone(false, "");
    if (dot && !_wcsicmp(dot, L".png")) asset = EdImportImage(path, name);
    else if (dot && (!_wcsicmp(dot, L".wav") || !_wcsicmp(dot, L".ogg"))) asset = EdImportSound(path, name);
    else return CvStatus("Bu ekrana PNG (katman) ya da WAV/OGG (ses) bırakılır."), false;
    if (asset < 0) return CvDone(false, "");
    (void)EdCineOpen(ed_cine.asset);
    return CvDropAsset(asset, -1, -1);
}

// --- Tuval girdisi ------------------------------------------------------------------------------------------------------------------
static void CvEndDrag(void) { // birakildi: dosyaya
    if (cv.moved) (void)CvDone(EdCineStore(), "Kaydedildi (Ctrl+Z geri alır).");
    cv.drag = CV_DRAG_NONE;
    cv.moved = false;
    cv.guide_x = cv.guide_y = -1;
}
static bool CvDragging(void) { // ortak: esik, Esc
    if (shu.in.escape) {
        (void)EdCineOpen(ed_cine.asset);
        cv.drag = CV_DRAG_NONE, cv.moved = false, cv.guide_x = cv.guide_y = -1;
        return false;
    }
    if (!cv.moved && fabsf(shu.in.mx - cv.mx) + fabsf(shu.in.my - cv.my) > ShDp(3)) cv.moved = true;
    return cv.moved;
}
static void CvSceneInput(ShRect canvas) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShInput* in = &shu.in;
    const int ms = CvNow();
    if (cv.drag == CV_DRAG_MOVE || cv.drag == CV_DRAG_SCALE || cv.drag == CV_DRAG_ROTATE) {
        const int l = cv.layer;
        if (l < 0 || l >= d->layer_count) cv.drag = CV_DRAG_NONE;
        else if (!in->down) {
            const bool click = !cv.moved;
            const int kind = cv.drag, at = cv.layer;
            CvEndDrag();
            if (click && kind == CV_DRAG_MOVE && cv.drag_index == at) { // seciliye yeniden tik: alttaki katman
                int next = CvPick(in->mx, in->my, at);
                if (next < 0) next = CvPick(in->mx, in->my, -1);
                if (next >= 0 && next != at) CvSelect(CV_SEL_LAYER, next);
            }
        } else if (CvDragging()) {
            const f32 z = CvLayerZoom(l) * cv.k;
            MagCineSpot s;
            (void)CvSpot(l, &s);
            if (cv.drag == CV_DRAG_MOVE) {
                f32 x = floorf(cv.start[0] + (in->mx - cv.mx) / z + 0.5f), y = floorf(cv.start[1] + (in->my - cv.my) / z + 0.5f);
                cv.guide_x = cv.guide_y = -1;
                if (!in->alt) { // ortaya yapisir
                    const f32 near_ = ShDp(6) / z;
                    if (fabsf(x - floorf(d->w * 0.5f)) < near_) x = floorf(d->w * 0.5f), cv.guide_x = d->w * 0.5f;
                    if (fabsf(y - floorf(d->h * 0.5f)) < near_) y = floorf(d->h * 0.5f), cv.guide_y = d->h * 0.5f;
                }
                (void)EdCinePut(l, MAG_CP_X, ms, x, in->shift);
                cv.key = EdCinePut(l, MAG_CP_Y, ms, y, in->shift);
            } else if (cv.drag == CV_DRAG_SCALE) {
                const f32 was = hypotf(cv.mx - s.x, cv.my - s.y), now = hypotf(in->mx - s.x, in->my - s.y), f = was > 1 ? now / was : 1;
                if (d->layers[l].kind == MAG_CL_COLOR) { // renk kutusu: en ve boy ayri
                    const f32 q = z * fmaxf(0.01f, EdCineValue(l, MAG_CP_SCALE, ms) / 100.0f);
                    (void)EdCinePut(l, MAG_CP_W, ms, fmaxf(1, floorf(fabsf(in->mx - s.x) * 2 / q + 0.5f)), false);
                    cv.key = EdCinePut(l, MAG_CP_H, ms, fmaxf(1, floorf(fabsf(in->my - s.y) * 2 / q + 0.5f)), false);
                } else {
                    f32 v = Clamp(floorf(cv.start[2] * f + 0.5f), 1, 6400);
                    if (!in->alt && fabsf(v - floorf(v / 100 + 0.5f) * 100) < 4 && v > 50) v = floorf(v / 100 + 0.5f) * 100; // tam kat: piksel net
                    cv.key = EdCinePut(l, MAG_CP_SCALE, ms, v, false);
                }
            } else {
                f32 a = atan2f(in->mx - s.x, -(in->my - s.y)) * 57.29578f;
                if (!in->alt) a = floorf(a / 5 + 0.5f) * 5;
                cv.key = EdCinePut(l, MAG_CP_ROT, ms, floorf(a + 0.5f), false);
            }
        }
        return;
    }
    if (cv.drag == CV_DRAG_PAN) { // kamera secili: goruntu fareyle gider, kameranin bu andaki duragi degisir
        if (!in->down) {
            const bool click = !cv.moved;
            CvEndDrag();
            const int hit = click ? CvPick(in->mx, in->my, -1) : -1;
            if (hit >= 0) CvSelect(CV_SEL_LAYER, hit);
            else if (click) CvSelect(CV_SEL_SCENE, 0);
        } else if (CvDragging()) {
            const f32 z = cv.k * fmaxf(0.1f, cv.start[2] / 100.0f);
            if (!d->cover) { // oda sahnesi: bu ana durak; artik birine degil bir yere bakar
                const int at = EdCineKeyAdd(MAG_CINE_CAMERA, ms);
                if (at < 0) return;
                ed_cine.def.keys[at].on[0] = 0, ed_cine.def.keys[at].mask |= 3;
            }
            (void)EdCinePut(MAG_CINE_CAMERA, MAG_CP_X, ms, floorf(cv.start[0] - (in->mx - cv.mx) / z + 0.5f), in->shift && d->cover);
            cv.key = EdCinePut(MAG_CINE_CAMERA, MAG_CP_Y, ms, floorf(cv.start[1] - (in->my - cv.my) / z + 0.5f), in->shift && d->cover);
        }
        return;
    }
    if (!ShHover(canvas) || ShZoomOnBadge(&cv.zoom, canvas)) return;
    if (in->pressed) {
        cv.mx = in->mx, cv.my = in->my, cv.moved = false;
        shu.focus = 0;
        MagCineSpot s;
        if (cv.sel == CV_SEL_CAMERA) {
            cv.drag = CV_DRAG_PAN, cv.play = false;
            for (int i = 0; i < 3; ++i) cv.start[i] = EdCineValue(MAG_CINE_CAMERA, i, ms);
            return;
        }
        if (cv.sel == CV_SEL_LAYER && CvSpot(cv.layer, &s)) { // tutamaclar
            f32 p[5][2];
            CvCorners(&s, p);
            for (int i = 0; i < 5; ++i)
                if (fabsf(in->mx - p[i][0]) < ShDp(8) && fabsf(in->my - p[i][1]) < ShDp(8)) {
                    if (i == 4 && d->layers[cv.layer].kind != MAG_CL_IMAGE && d->layers[cv.layer].kind != MAG_CL_ANIM) continue;
                    cv.drag = i == 4 ? CV_DRAG_ROTATE : CV_DRAG_SCALE;
                    cv.start[2] = EdCineValue(cv.layer, MAG_CP_SCALE, ms);
                    cv.play = false;
                    return;
                }
        }
        const bool own = cv.sel == CV_SEL_LAYER && CvSpot(cv.layer, &s) && CvInside(&s, cv.layer, in->mx, in->my);
        const int hit = own ? cv.layer : CvPick(in->mx, in->my, -1);
        if (hit < 0) {
            CvSelect(CV_SEL_SCENE, 0);
            return;
        }
        cv.drag_index = own ? hit : -1; // yeniden tik alttakine gecer
        if (!own) CvSelect(CV_SEL_LAYER, hit);
        cv.drag = CV_DRAG_MOVE;
        cv.play = false;
        cv.start[0] = EdCineValue(hit, MAG_CP_X, ms), cv.start[1] = EdCineValue(hit, MAG_CP_Y, ms);
    } else if (in->rpressed) {
        shu.in.rpressed = false;
        const int hit = CvPick(in->mx, in->my, -1);
        if (hit >= 0) {
            CvSelect(CV_SEL_LAYER, hit);
            CvAskLayer(hit);
        } else {
            cv.menu_x = in->mx, cv.menu_y = in->my;
            ShFieldMenuOpen(ShId("cv.addlayer", 0), in->mx, in->my, cv_add_items, 6);
        }
    }
}
// Oda gorunusu: yurume yollari, efektler, kameranin duraklari.
static void CvPlanPoint(f32 wx, f32 wy, f32* x, f32* y) { *x = cv.scene.x + wx * cv.k, *y = cv.scene.y + wy * cv.k; }
static void CvPlanInput(ShRect canvas) {
    MagCinemaDef* d = &ed_cine.def;
    const ShInput* in = &shu.in;
    const f32 wx = (in->mx - cv.scene.x) / cv.k, wy = (in->my - cv.scene.y) / cv.k;
    if (cv.drag == CV_DRAG_TARGET || cv.drag == CV_DRAG_CAMERA) {
        if (!in->down) CvEndDrag();
        else if (CvDragging()) {
            if (cv.drag == CV_DRAG_TARGET && cv.drag_index < d->cue_count)
                d->cues[cv.drag_index].x = floorf(Clamp(wx, 0, (f32)ed.doc.width)), d->cues[cv.drag_index].y = floorf(Clamp(wy, 0, (f32)ed.doc.height));
            if (cv.drag == CV_DRAG_CAMERA && cv.drag_index < d->key_count) {
                MagCineKey* k = &d->keys[cv.drag_index];
                k->on[0] = 0, k->mask |= 3;
                k->v[0] = floorf(Clamp(wx, 0, (f32)ed.doc.width)), k->v[1] = floorf(Clamp(wy, 0, (f32)ed.doc.height));
            }
        }
        return;
    }
    if (!ShHover(canvas) || ShZoomOnBadge(&cv.plan_zoom, canvas)) return;
    if (!in->pressed && !in->rpressed) return;
    int cue = -1, key = -1;
    f32 best = ShDp(9);
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (c->kind != MAG_CC_MOVE && c->kind != MAG_CC_EFFECT) continue;
        f32 x, y;
        CvPlanPoint(c->x, c->y, &x, &y);
        const f32 far_ = hypotf(in->mx - x, in->my - y);
        if (far_ < best) best = far_, cue = i;
    }
    for (int i = 0; i < d->key_count && d->keys[i].layer == MAG_CINE_CAMERA; ++i) {
        f32 cx, cy, x, y;
        if (!EdCineCameraKey(i, &cx, &cy)) continue;
        CvPlanPoint(cx, cy, &x, &y);
        const f32 far_ = hypotf(in->mx - x, in->my - y);
        if (far_ < best) best = far_, key = i, cue = -1;
    }
    char object[32] = "";
    if (cue < 0 && key < 0) { // nesne: tiklanan yere en yakin ayak noktasi (govde alani)
        f32 fx, fy, near_ = 1e9f;
        if (EdCineFeetAt("player", CvNow(), &fx, &fy) && fabsf(wx - fx) < 20 && wy > fy - 70 && wy < fy + 8) near_ = fabsf(wy - fy + 30), strcpy_s(object, 32, "player");
        for (int i = 0; i < ed.doc.count; ++i) {
            const MagLayoutProp* p = &ed.doc.props[i];
            if (!EdCineFeetAt(p->name, CvNow(), &fx, &fy)) continue;
            const f32 half = fmaxf(12, (f32)p->w * 0.5f);
            if (fabsf(wx - fx) > half || wy > fy + 6 || wy < fy - fmaxf(30, (f32)p->d)) continue;
            const f32 q = fabsf(wy - fy + 15) + fabsf(wx - fx);
            if (q < near_) near_ = q, strcpy_s(object, 32, p->name);
        }
        for (int i = 0; i < ed_spawn_count; ++i) { // yaratiklar
            if (!EdCineFeetAt(ed_spawns[i].name, CvNow(), &fx, &fy) || fabsf(wx - fx) > 24 || wy > fy + 6 || wy < fy - 80) continue;
            const f32 q = fabsf(wy - fy + 15) + fabsf(wx - fx);
            if (q < near_) near_ = q, strcpy_s(object, 32, ed_spawns[i].name);
        }
    }
    if (in->pressed) {
        cv.mx = in->mx, cv.my = in->my, cv.moved = false;
        shu.focus = 0;
        cv.play = false;
        if (cue >= 0) CvSelect(CV_SEL_CUE, cue), cv.drag = CV_DRAG_TARGET, cv.drag_index = cue;
        else if (key >= 0) CvSelect(CV_SEL_CAMERA, 0), cv.key = key, cv.drag = CV_DRAG_CAMERA, cv.drag_index = key;
        else if (object[0]) {
            char m[120];
            strcpy_s(cv.actor, sizeof(cv.actor), object);
            snprintf(m, sizeof(m), "%s seçili: sağ tıkla, yürüyeceği yeri göster.", CvObjectName(object));
            CvStatus(m);
        } else CvSelect(CV_SEL_SCENE, 0);
        return;
    }
    shu.in.rpressed = false;
    if (object[0]) strcpy_s(cv.actor, sizeof(cv.actor), object);
    cv.menu_x = floorf(wx), cv.menu_y = floorf(wy), cv.menu_ms = CvNow();
    static char walk[64], run[64];
    snprintf(walk, sizeof(walk), "%.30s buraya yürüsün", CvObjectName(cv.actor));
    snprintf(run, sizeof(run), "%.30s buraya koşsun", CvObjectName(cv.actor));
    static const char* items[6];
    items[0] = walk, items[1] = run, items[2] = "Kamera buraya baksın", items[3] = "Efekt burada", items[4] = "-", items[5] = "Başka işaret…";
    ShFieldMenuOpen(ShId("cv.planmenu", 0), in->mx, in->my, items, 6);
}
static void CvPlanMenu(void) {
    int picked = -1;
    if (!ShFieldMenuPicked(ShId("cv.planmenu", 0), &picked)) return;
    MagCinemaDef* d = &ed_cine.def;
    if (picked <= 1 || picked == 3) {
        int at = EdCineCueAdd(picked == 3 ? MAG_CC_EFFECT : MAG_CC_MOVE, cv.menu_ms, cv.actor);
        if (at < 0) { (void)CvDone(false, ""); return; }
        MagCineCue* c = &d->cues[at];
        if (picked <= 1) { // sure yoldan: yurume 120, kosu 240 piksel/sn
            f32 fx = cv.menu_x, fy = cv.menu_y;
            (void)EdCineFeetAt(cv.actor, cv.menu_ms, &fx, &fy);
            const f32 path = hypotf(cv.menu_x - fx, cv.menu_y - fy);
            c->ms = (int)(path / (picked ? 0.24f : 0.12f) / 50 + 1) * 50;
            strcpy_s(c->word, sizeof(c->word), picked ? "run" : "walk");
        }
        c->x = cv.menu_x, c->y = cv.menu_y;
        if (c->t + c->ms > d->length) d->length = c->t + c->ms + 500; // sahne yurumenin sonuna kadar surer
        if (CvDone(EdCineStore(), picked == 3 ? "Efekt kondu: hangisi olduğunu sağda seç." : "Yürüyüş eklendi: hedefi sürükle, süresini çizelgede uzat."))
            CvSelect(CV_SEL_CUE, at);
    } else if (picked == 2) {
        int at = EdCineKeyAdd(MAG_CINE_CAMERA, cv.menu_ms);
        if (at < 0) { (void)CvDone(false, ""); return; }
        d->keys[at].on[0] = 0, d->keys[at].mask |= 3, d->keys[at].v[0] = cv.menu_x, d->keys[at].v[1] = cv.menu_y;
        if (CvDone(EdCineStore(), "Kamera bu anda buraya bakar.")) CvSelect(CV_SEL_CAMERA, 0), cv.key = EdCineKeyFind(MAG_CINE_CAMERA, cv.menu_ms);
    } else if (picked == 5) CvAskCue(cv.menu_ms, shu.in.mx, shu.in.my);
}
static void CvPlanDraw(ShRect canvas) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShTheme* t = &shu.theme;
    const int ms = CvNow();
    f32 x, y, x2, y2;
    for (int i = 0; i < d->cue_count; ++i) { // yurume yollari
        const MagCineCue* c = &d->cues[i];
        const bool on = cv.sel == CV_SEL_CUE && cv.cue == i;
        if (c->kind == MAG_CC_MOVE) {
            f32 fx, fy;
            if (!EdCineFeetAt(c->ref, c->t - 1, &fx, &fy)) continue;
            CvPlanPoint(fx, fy, &x, &y), CvPlanPoint(c->x, c->y, &x2, &y2);
            CvLine(x, y, x2, y2, on ? t->accent : 0xB48EDB, ShDp(5), canvas);
            CvDot(x2, y2, on ? t->accent : 0xB48EDB, canvas);
        } else if (c->kind == MAG_CC_EFFECT) {
            CvPlanPoint(c->x, c->y, &x, &y);
            CvDot(x, y, on ? t->accent : 0xE5C07B, canvas);
        }
    }
    f32 px = 0, py = 0;
    bool had = false;
    for (int i = 0; i < d->key_count && d->keys[i].layer == MAG_CINE_CAMERA; ++i) { // kameranin gezisi
        f32 cx, cy;
        if (!EdCineCameraKey(i, &cx, &cy)) continue;
        CvPlanPoint(cx, cy, &x, &y);
        if (had) CvLine(px, py, x, y, 0x56B6C2, ShDp(7), canvas);
        CvDot(x, y, cv.sel == CV_SEL_CAMERA && cv.key == i ? t->accent : 0x56B6C2, canvas);
        px = x, py = y, had = true;
    }
    f32 cx, cy, zoom; // o anda gorunen alan
    EdCineCamera(ms, &cx, &cy, &zoom);
    const f32 vw = d->w / zoom, vh = d->h / zoom;
    const f32 vx = Clamp(cx - vw * 0.5f, 0, fmaxf(0, (f32)ed.doc.width - vw)), vy = Clamp(cy - vh * 0.5f, 0, fmaxf(0, (f32)ed.doc.height - vh));
    CvPlanPoint(vx, vy, &x, &y), CvPlanPoint(vx + vw, vy + vh, &x2, &y2);
    CvLine(x, y, x2, y, 0x56B6C2, 0, canvas), CvLine(x, y2, x2, y2, 0x56B6C2, 0, canvas);
    CvLine(x, y, x, y2, 0x56B6C2, 0, canvas), CvLine(x2, y, x2, y2, 0x56B6C2, 0, canvas);
}
static void CvCanvas(ShRect r) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShTheme* t = &shu.theme;
    cv.canvas_rect = r;
    ShFillRound(r, 4, 0x0E0E0E);
    ShFieldSeen(ShId("cv.canvas", 0), r);
    const bool plan = cv.plan && !d->cover;
    if (!d->cover && !CvRoomReady()) {
        ShTextWrap(SH_FONT_BODY, ShInset(r, 24), 14, t->dim, "Bu sahne bir odanın üstünde oynar. Sağdaki panelden odasını seç; oyuncular ve kamera burada görünür.", 4);
        return;
    }
    if (plan) {
        cv.scene = ShZoomView(&cv.plan_zoom, r, (f32)ed.doc.width, (f32)ed.doc.height, 8, &cv.k);
        CvPlanInput(r);
        CvRoomInto(shu.target, r, cv.k, (r.x - cv.scene.x) / cv.k, (r.y - cv.scene.y) / cv.k, CvNow());
        CvPlanDraw(r);
        ShZoomBadge(&cv.plan_zoom, r, "cv.planfit");
        return;
    }
    cv.scene = ShZoomView(&cv.zoom, r, d->w, d->h, 6, &cv.k);
    CvSceneInput(r);
    if (!CvSceneFrame()) return;
    ShBlitClip(&cv.frame, cv.scene, r);
    ShOutlineClip((ShRect){cv.scene.x - 1, cv.scene.y - 1, cv.scene.w + 2, cv.scene.h + 2}, r, t->border);
    if (cv.guide_x >= 0) ShFillClip((ShRect){cv.scene.x + cv.guide_x * cv.k, cv.scene.y, 1, cv.scene.h}, r, 0xE06CB0);
    if (cv.guide_y >= 0) ShFillClip((ShRect){cv.scene.x, cv.scene.y + cv.guide_y * cv.k, cv.scene.w, 1}, r, 0xE06CB0);
    MagCineSpot s;
    if (cv.sel == CV_SEL_LAYER && !cv.play && (CvSpot(cv.layer, &s) || s.w > 0)) { // secili katmanin cercevesi ve tutamaclari
        const bool shown = cv.ms >= (f32)d->layers[cv.layer].from && (!d->layers[cv.layer].to || cv.ms < (f32)d->layers[cv.layer].to);
        const u32 color = shown ? t->accent : t->dim;
        f32 p[5][2];
        CvCorners(&s, p);
        for (int i = 0; i < 4; ++i) CvLine(p[i][0], p[i][1], p[(i + 1) % 4][0], p[(i + 1) % 4][1], color, shown ? 0 : ShDp(5), r);
        if (shown) {
            for (int i = 0; i < 4; ++i) CvDot(p[i][0], p[i][1], 0xE5C07B, r);
            if (d->layers[cv.layer].kind == MAG_CL_IMAGE || d->layers[cv.layer].kind == MAG_CL_ANIM) {
                CvLine((p[0][0] + p[1][0]) * 0.5f, (p[0][1] + p[1][1]) * 0.5f, p[4][0], p[4][1], color, 0, r);
                CvDot(p[4][0], p[4][1], 0x56B6C2, r);
            }
        }
    }
    ShZoomBadge(&cv.zoom, r, "cv.fit");
}

// --- Zaman cizelgesi ------------------------------------------------------------------------------------------------------------------
static f32 CvX(int ms) { return cv.track.x + (f32)(ms - cv.t0) * cv.px; }
static int CvMs(f32 x, bool snap) { // ekrandan zamana; yapisma: 50 ms, oynatma basi
    int ms = cv.t0 + (int)floorf((x - cv.track.x) / cv.px + 0.5f);
    if (snap && !shu.in.alt) {
        if (fabsf(CvX(CvNow()) - x) < ShDp(5) && cv.drag != CV_DRAG_HEAD) ms = CvNow();
        else ms = (ms + 25) / 50 * 50;
    }
    return ms < 0 ? 0 : ms > MAG_CINE_MAX_MS ? MAG_CINE_MAX_MS : ms;
}
static void CvRuler(ShRect r) {
    const ShTheme* t = &shu.theme;
    const MagCinemaDef* d = &ed_cine.def;
    static const int steps[] = {100, 200, 500, 1000, 2000, 5000, 10000, 15000, 30000, 60000, 120000, 300000};
    int step = steps[11];
    for (int i = 11; i >= 0; --i)
        if ((f32)steps[i] * cv.px >= ShDp(58)) step = steps[i];
    ShFillClip(r, r, t->panel);
    const f32 end = CvX(d->length);
    ShFillClip((ShRect){CvX(0), r.y, end - CvX(0), r.h}, r, ShMix(t->panel, t->accent, 0.10f));
    for (int ms = cv.t0 / step * step; CvX(ms) < r.x + r.w; ms += step) {
        const f32 x = CvX(ms);
        for (int q = 1; q < 5; ++q) ShFillClip((ShRect){CvX(ms + step * q / 5), r.y + r.h - ShDp(4), 1, ShDp(4)}, r, t->border);
        ShFillClip((ShRect){x, r.y + r.h - ShDp(9), 1, ShDp(9)}, r, t->dim);
        char label[24];
        if (step < 1000) CvTime(ms, label, sizeof(label));
        else snprintf(label, sizeof(label), "%d:%02d", ms / 60000, ms / 1000 % 60);
        if (x + 3 >= r.x && x + ShDp(46) < r.x + r.w) ShPvLine((ShRect){x + 3, r.y, ShDp(44), r.h - ShDp(6)}, 11, t->dim, label);
    }
    if (d->loop >= 0) ShFillClip((ShRect){CvX(d->loop), r.y, 2, r.h}, r, 0x56B6C2);
    ShFillClip((ShRect){end - 2, r.y, 4, r.h}, r, 0xE06C75);
    ShFieldSeen(ShId("cv.ruler", 0), r);
}
static void CvTimelineHeader(ShRect r) { // sol ust: + Katman, + Isaret
    const f32 w = (r.w - ShDp(4)) * 0.5f;
    ShRect a = {r.x, r.y, w, r.h}, b = {r.x + w + ShDp(4), r.y, w, r.h};
    ShFieldSeen(ShId("cv.addlayer", 0), a);
    ShFieldSeen(ShId("cv.addcue", 0), b);
    if (LoRowButton(ShId("cv.addlayerb", 0), a, "+ Katman", false)) ShFieldMenuOpen(ShId("cv.addlayer", 0), a.x, a.y + a.h, cv_add_items, 6);
    if (LoRowButton(ShId("cv.addcueb", 0), b, "+ İşaret", false)) CvAskCue(CvNow(), b.x, b.y + b.h);
}
static void CvTimelineDrag(void) {
    MagCinemaDef* d = &ed_cine.def;
    if (cv.drag < CV_DRAG_HEAD) return;
    const ShInput* in = &shu.in;
    if (cv.drag == CV_DRAG_HEAD) {
        cv.ms = Clamp((f32)CvMs(in->mx, false), 0, (f32)d->length);
        if (!in->down) cv.drag = CV_DRAG_NONE;
        return;
    }
    const bool released = !in->down;
    if (!released && !CvDragging()) return;
    if (released && !cv.moved) {
        cv.drag = CV_DRAG_NONE;
        return;
    }
    const int i = cv.drag_index, delta = CvMs(cv.track.x + (f32)(cv.start_ms - cv.t0) * cv.px + in->mx - cv.mx, true) - cv.start_ms;
    const int to = cv.start_ms + delta;
    switch (cv.drag) {
    case CV_DRAG_END: d->length = to < 100 ? 100 : to; break;
    case CV_DRAG_KEY:
        if (released) { // sirali yazilir; ayni ana gelen anahtarla birlesir
            const int target = d->keys[i].t;
            d->keys[i].t = cv.start_ms;
            const int at = EdCineKeyMove(i, target);
            cv.drag = CV_DRAG_NONE, cv.moved = false;
            CvDone(at >= 0, "Anahtar taşındı.");
            cv.key = at;
            cv.ms = Clamp((f32)target, 0, (f32)d->length);
            return;
        }
        if (i < d->key_count) d->keys[i].t = to < 0 ? 0 : to;
        break;
    case CV_DRAG_BAR: {
        EdCineLayerShift(i, delta - (int)cv.start[3]);
        cv.start[3] = (f32)delta;
    } break;
    case CV_DRAG_BAR_FROM: d->layers[i].from = to < 0 ? 0 : d->layers[i].to && to >= d->layers[i].to ? d->layers[i].to - 50 : to; break;
    case CV_DRAG_BAR_TO: d->layers[i].to = to >= d->length ? 0 : to <= d->layers[i].from ? d->layers[i].from + 50 : to; break;
    case CV_DRAG_CUE:
        if (released) {
            const int target = d->cues[i].t;
            d->cues[i].t = cv.start_ms;
            const int at = EdCineCueMove(i, target);
            cv.drag = CV_DRAG_NONE, cv.moved = false;
            if (CvDone(at >= 0, "İşaret taşındı.")) cv.cue = at;
            return;
        }
        if (i < d->cue_count) d->cues[i].t = to < 0 ? 0 : to;
        break;
    case CV_DRAG_CUE_LEN: {
        const int ms = to - d->cues[i].t;
        d->cues[i].ms = ms < 50 ? 50 : ms;
    } break;
    default: break;
    }
    if (released) CvEndDrag();
}
static void CvStartDrag(int kind, int index, int ms) {
    cv.drag = kind, cv.drag_index = index, cv.start_ms = ms;
    cv.mx = shu.in.mx, cv.my = shu.in.my, cv.moved = false, cv.start[3] = 0;
    cv.play = false;
    shu.focus = 0;
}
// Bir anahtar izi (kamera ya da katman): serit, anahtarlar.
static void CvKeyRow(int layer, ShRect head, ShRect row, ShRect clip) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShTheme* t = &shu.theme;
    ShInput* in = &shu.in;
    const bool camera = layer == MAG_CINE_CAMERA, on = CvTrack() == layer;
    const MagCineLayer* l = camera ? NULL : &d->layers[layer];
    static const u32 colors[MAG_CL_KINDS] = {0x6FA8DC, 0xB48EDB, 0x8A93A0, 0xD9A55B};
    const u32 color = camera ? 0x56B6C2 : colors[l->kind];
    const bool visible = row.y >= clip.y - 0.5f && row.y + row.h <= clip.y + clip.h + 0.5f, hover = in->my >= clip.y && in->my < clip.y + clip.h && ShHover((ShRect){head.x, row.y, row.x + row.w - head.x, row.h});
    if (on || hover) ShFillClip((ShRect){head.x, row.y, row.x + row.w - head.x, row.h}, (ShRect){head.x, clip.y, clip.x + clip.w - head.x, clip.h}, on ? t->accent_soft : t->hover);
    if (visible) {
        static const u32 icons[MAG_CL_KINDS] = {SHI_PICTURE, SHI_WALK, SHI_PALETTE, SHI_FONT};
        ShIcon((ShRect){head.x + ShDp(4), head.y, ShDp(18), head.h}, camera ? SHI_VIDEO : icons[l->kind], 12, color);
        ShPvLine((ShRect){head.x + ShDp(26), head.y, head.w - ShDp(30), head.h}, 12, on ? t->text : t->dim, camera ? "Kamera" : l->name);
        ShFieldSeen(ShId("cv.track", layer + 1), head);
    }
    const f32 x0 = camera ? CvX(0) : CvX(l->from), x1 = camera ? CvX(d->length) : CvX(l->to ? l->to : d->length);
    const ShRect bar = {x0, row.y + ShDp(5), x1 - x0, row.h - ShDp(10)};
    if (!camera) ShFillClip(bar, clip, ShMix(t->panel_alt, color, on ? 0.45f : 0.28f));
    else ShFillClip((ShRect){x0, row.y + row.h * 0.5f, x1 - x0, 1}, clip, t->border);
    for (int i = 0, last = -1; i < d->key_count; ++i) {
        if (d->keys[i].layer != layer) continue;
        const f32 x = CvX(d->keys[i].t), y = row.y + row.h * 0.5f;
        if (last >= 0 && d->keys[i].ease != MAG_CE_HOLD) ShFillClip((ShRect){CvX(d->keys[last].t), y, x - CvX(d->keys[last].t), 2}, clip, ShMix(t->panel_alt, color, 0.8f));
        last = i;
    }
    int hit = -1;
    for (int i = 0; i < d->key_count; ++i) {
        if (d->keys[i].layer != layer) continue;
        const f32 x = CvX(d->keys[i].t), y = row.y + row.h * 0.5f;
        const int r = (int)ShDp(5);
        CvDiamond(x, y, r + 1, 0x0A0A0A, clip);
        CvDiamond(x, y, r, on && cv.key == i ? t->accent : ShMix(color, 0xFFFFFF, 0.35f), clip);
        if (visible && x >= clip.x) ShFieldSeen(ShId("cv.key", i), (ShRect){x - ShDp(5), y - ShDp(5), ShDp(10), ShDp(10)});
        if (hover && fabsf(in->mx - x) <= ShDp(6) && in->mx >= clip.x - ShDp(6)) hit = i;
    }
    if (!hover || cv.drag) return;
    if (in->pressed) {
        const int ms = CvMs(in->mx, true);
        if (hit >= 0) {
            CvSelect(camera ? CV_SEL_CAMERA : CV_SEL_LAYER, layer);
            cv.key = hit;
            cv.ms = Clamp((f32)d->keys[hit].t, 0, (f32)d->length);
            CvStartDrag(CV_DRAG_KEY, hit, d->keys[hit].t);
            return;
        }
        const bool same = CvTrack() == layer;
        CvSelect(camera ? CV_SEL_CAMERA : CV_SEL_LAYER, layer);
        shu.focus = 0;
        if (in->mx < row.x) return; // ad
        if (in->double_click && same) { CvAddKey(layer, ms), CvGo(ms); return; }
        if (camera) return;
        if (fabsf(in->mx - x0) <= ShDp(5)) CvStartDrag(CV_DRAG_BAR_FROM, layer, l->from);
        else if (fabsf(in->mx - x1) <= ShDp(5)) CvStartDrag(CV_DRAG_BAR_TO, layer, l->to ? l->to : d->length);
        else if (in->mx > x0 && in->mx < x1) CvStartDrag(CV_DRAG_BAR, layer, l->from);
    } else if (in->rpressed) {
        in->rpressed = false;
        CvSelect(camera ? CV_SEL_CAMERA : CV_SEL_LAYER, layer);
        if (hit >= 0) {
            static const char* items[MAG_CE_COUNT + 4];
            for (int e = 0; e < MAG_CE_COUNT; ++e) items[e] = ed_cine_ease_names[e];
            items[MAG_CE_COUNT] = "-", items[MAG_CE_COUNT + 1] = "Kopyala\tCtrl+C", items[MAG_CE_COUNT + 2] = "Oyunda buradan izle", items[MAG_CE_COUNT + 3] = "Sil\tDelete";
            cv.key = cv.menu_index = hit;
            cv.menu_ms = d->keys[hit].t;
            ShFieldMenuOpen(ShId("cv.kmenu", 0), in->mx, in->my, items, MAG_CE_COUNT + 4);
        } else if (camera) {
            static const char* items[] = {"Buraya anahtar koy\tK", "Oyunda buradan izle"};
            cv.menu_ms = in->mx < row.x ? CvNow() : CvMs(in->mx, true);
            ShFieldMenuOpen(ShId("cv.cmenu", 0), in->mx, in->my, items, 2);
        } else {
            CvAskLayer(layer);
            if (in->mx >= row.x) cv.menu_ms = CvMs(in->mx, true);
        }
    }
}
static void CvCueRow(int lane, f32 y, f32 rh, ShRect clip) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShTheme* t = &shu.theme;
    ShInput* in = &shu.in;
    const u32 color = cv_lane_colors[lane];
    int hit = -1;
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        if (CvLane(c->kind) != lane) continue;
        ShRect b = cv.cue_rect[i];
        b.y += y;
        const bool on = cv.sel == CV_SEL_CUE && cv.cue == i;
        const ShRect lim = ShClipRect(b, clip);
        if (lim.w < 1 || lim.h < 1) continue;
        ShFillClip(b, clip, on ? ShMix(t->panel_alt, color, 0.85f) : ShMix(t->panel_alt, color, 0.38f));
        ShFillClip((ShRect){b.x, b.y, 2, b.h}, clip, color);
        if (on) ShOutlineClip(b, clip, t->text);
        if (lim.h >= b.h - 0.5f && lim.w > ShDp(14)) {
            char text[120];
            CvCueLabel(c, text, sizeof(text));
            ShPvLine((ShRect){lim.x + ShDp(5), b.y, lim.w - ShDp(6), b.h}, 11, on ? 0x101010 : t->text, text);
        }
        if (lim.h >= b.h - 0.5f) ShFieldSeen(ShId("cv.cue", i), lim);
        if (ShHover(clip) && ShHover(lim)) hit = i;
    }
    if (cv.drag || !ShHover(clip) || in->my < y || in->my >= y + rh) return;
    if (in->pressed) {
        if (hit < 0) return;
        CvSelect(CV_SEL_CUE, hit);
        const MagCineCue* c = &d->cues[hit];
        const ShRect b = cv.cue_rect[hit];
        const bool lasts = (c->kind == MAG_CC_SAY && c->ms) || c->kind == MAG_CC_MOVE || c->kind == MAG_CC_SHAKE;
        if (c->kind == MAG_CC_SAY && c->ms && (CvNow() < c->t || CvNow() > c->t + c->ms)) CvGo(c->t + c->ms / 2); // yazi gorunur
        if (in->double_click) CvGo(c->t);
        else if (lasts && in->mx > b.x + b.w - ShDp(6)) CvStartDrag(CV_DRAG_CUE_LEN, hit, c->t + c->ms);
        else CvStartDrag(CV_DRAG_CUE, hit, c->t);
    } else if (in->rpressed) {
        in->rpressed = false;
        cv.menu_ms = CvMs(in->mx, true);
        if (hit >= 0) {
            static const char* items[] = {"Oyunda buradan izle", "Oynatma başını buraya al", "Çoğalt\tCtrl+D", "Kopyala\tCtrl+C", "-", "Sil\tDelete"};
            CvSelect(CV_SEL_CUE, hit);
            cv.menu_index = hit;
            ShFieldMenuOpen(ShId("cv.qmenu", 0), in->mx, in->my, items, 6);
        } else CvAskCue(cv.menu_ms, in->mx, in->my);
    }
}
static void CvTimeline(ShRect r) {
    const MagCinemaDef* d = &ed_cine.def;
    const ShTheme* t = &shu.theme;
    ShInput* in = &shu.in;
    ShFillRound(r, 6, t->panel_alt);
    r = ShInset(r, 6);
    cv.tl_rect = r;
    const f32 head_w = fminf(ShDp(170), r.w * 0.3f), ruler_h = ShDp(24), row_h = ShDp(24), cue_h = ShDp(20);
    cv.track = (ShRect){r.x + head_w + ShDp(12), r.y + ruler_h, r.w - head_w - ShDp(12), r.h - ruler_h - ShDp(8)};
    if (cv.track.w < 40 || cv.track.h < 20) return;
    if (cv.tl_zoom < 1) cv.tl_zoom = 1;
    const int whole = cv.drag == CV_DRAG_END ? cv.start_ms : d->length; // son suruklenirken olcek sabit
    const f32 fit = (cv.track.w - ShDp(24)) / (f32)whole;
    cv.px = fit * cv.tl_zoom;
    const ShRect over = {cv.track.x - ShDp(8), r.y, cv.track.w + ShDp(8), r.h};
    if (ShHover(over) && in->wheel && (in->ctrl || in->my < cv.track.y)) { // cetvelde ya da Ctrl ile: yakinlastir
        const int at = CvMs(in->mx, false);
        cv.tl_zoom = Clamp(cv.tl_zoom * (in->wheel > 0 ? 1.25f : 0.8f), 1, 200);
        cv.px = fit * cv.tl_zoom;
        cv.t0 = at - (int)((in->mx - cv.track.x) / cv.px);
        in->wheel = 0;
    } else if (ShHover(r) && in->wheel && in->shift) cv.t0 -= (int)(in->wheel * ShDp(80) / cv.px), in->wheel = 0;
    else if (ShHover(r) && in->wheel) cv.tl_scroll -= in->wheel * ShDp(48), in->wheel = 0;
    f32 dx, dy;
    if (ShDragPan(over, &cv.tl_pan, &dx, &dy)) cv.t0 -= (int)(dx / cv.px), cv.tl_scroll -= dy;
    if (cv.play) { // oynatma basi gorunur kalir
        if (CvX(CvNow()) > cv.track.x + cv.track.w - ShDp(10)) cv.t0 = CvNow() - (int)(cv.track.w * 0.1f / cv.px);
        if (CvNow() < cv.t0) cv.t0 = CvNow();
    }
    const int span = (int)(cv.track.w / cv.px), most = whole + (int)(ShDp(24) / cv.px) - span;
    if (cv.t0 > most) cv.t0 = most;
    if (cv.t0 < 0) cv.t0 = 0;
    CvTimelineDrag();
    // Isaretlerin yerlesimi: ayni seritte cakisanlar alt alta.
    int lanes[CV_LANES] = {0};
    f32 ends[CV_LANES][12];
    for (int i = 0; i < d->cue_count; ++i) {
        const MagCineCue* c = &d->cues[i];
        const int lane = CvLane(c->kind);
        const f32 x = CvX(c->t);
        const int lasts = c->kind == MAG_CC_SAY || c->kind == MAG_CC_MOVE || c->kind == MAG_CC_SHAKE ? c->ms : 0;
        char text[120];
        CvCueLabel(c, text, sizeof(text));
        const f32 natural = fminf(ShDp(110), ShTextWidth(SH_FONT_BODY, text, 11) + ShDp(12)), w = lasts ? fmaxf(ShDp(16), (f32)lasts * cv.px) : fmaxf(ShDp(16), natural);
        int k = 0;
        while (k < lanes[lane] && k < 11 && ends[lane][k] > x) ++k;
        if (k == lanes[lane]) ++lanes[lane];
        ends[lane][k] = x + w + 2;
        cv.cue_rect[i] = (ShRect){x, (f32)k * cue_h + 1, w, cue_h - 3};
    }
    const f32 pad = ShDp(8); // sifir anindaki anahtar yarim gorunmesin
    const ShRect clip = {cv.track.x - pad, cv.track.y, cv.track.w + pad, cv.track.h}, heads = {r.x, cv.track.y, head_w, cv.track.h};
    f32 y = clip.y - cv.tl_scroll;
    CvKeyRow(MAG_CINE_CAMERA, (ShRect){heads.x, y, head_w, row_h}, (ShRect){clip.x, y, clip.w, row_h}, clip);
    y += row_h;
    for (int i = d->layer_count - 1; i >= 0; --i, y += row_h) { // onde olan ustte
        if (i >= d->layer_count) continue;
        CvKeyRow(i, (ShRect){heads.x, y, head_w, row_h}, (ShRect){clip.x, y, clip.w, row_h}, clip);
    }
    for (int lane = 0; lane < CV_LANES; ++lane) {
        const f32 rh = (f32)(lanes[lane] ? lanes[lane] : 1) * cue_h + ShDp(4);
        ShFillClip((ShRect){heads.x, y, clip.x + clip.w - heads.x, 1}, (ShRect){heads.x, clip.y, clip.x + clip.w - heads.x, clip.h}, t->border);
        if (y >= clip.y - 0.5f && y + cue_h <= clip.y + clip.h) {
            ShFillClip((ShRect){heads.x + ShDp(8), y + cue_h * 0.5f - 2, 6, 6}, heads, cv_lane_colors[lane]);
            ShPvLine((ShRect){heads.x + ShDp(26), y + 1, head_w - ShDp(30), cue_h}, 12, t->dim, cv_lane_names[lane]);
            ShFieldSeen(ShId("cv.lane", lane), (ShRect){clip.x, y, clip.w, rh});
        }
        CvCueRow(lane, y + 2, rh, clip);
        y += rh;
    }
    cv.tl_content = y + cv.tl_scroll - clip.y;
    if (cv.tl_scroll > cv.tl_content - clip.h) cv.tl_scroll = cv.tl_content - clip.h;
    if (cv.tl_scroll < 0) cv.tl_scroll = 0;
    CvTimelineHeader((ShRect){r.x, r.y, head_w, ruler_h - ShDp(2)});
    const ShRect ruler = {clip.x, r.y, clip.w, ruler_h - ShDp(2)};
    CvRuler(ruler);
    if (!cv.drag && ShHover(ruler) && in->pressed) {
        if (fabsf(in->mx - CvX(d->length)) <= ShDp(6)) CvStartDrag(CV_DRAG_END, 0, d->length);
        else CvStartDrag(CV_DRAG_HEAD, 0, 0), cv.ms = Clamp((f32)CvMs(in->mx, true), 0, (f32)d->length);
    } else if (!cv.drag && ShHover(ruler) && in->rpressed) {
        static const char* items[] = {"Oyunda buradan izle", "Yer imi koy", "Sahne burada bitsin", "Sona gelince buraya dönsün", "Dönmesin, bitsin", "-", "Hepsini sığdır"};
        in->rpressed = false;
        cv.menu_ms = CvMs(in->mx, true);
        ShFieldMenuOpen(ShId("cv.rmenu", 0), in->mx, in->my, items, 7);
    }
    const f32 hx = CvX(CvNow()); // oynatma basi
    ShFillClip((ShRect){hx, r.y, 2, r.h - ShDp(8)}, over, 0xF1EFE8);
    CvDiamond(hx + 1, r.y + ruler_h - ShDp(6), (int)ShDp(5), 0xF1EFE8, over);
    if (cv.tl_zoom > 1.01f) { // yatay kaydirma cubugu
        const f32 total = (f32)d->length + ShDp(24) / cv.px, bw = fmaxf(ShDp(24), clip.w * (f32)span / total);
        const ShRect bar = {clip.x + (clip.w - bw) * (f32)cv.t0 / fmaxf(1, total - (f32)span), r.y + r.h - ShDp(5), bw, ShDp(4)};
        ShFillRound(bar, 2, t->border);
    }
}

// --- Menulerin secimleri ----------------------------------------------------------------------------------------------------------------
static void CvMenus(void) {
    MagCinemaDef* d = &ed_cine.def;
    int p = -1;
    if (ShFieldMenuPicked(ShId("cv.addlayer", 0), &p)) {
        if (p >= 0 && p < 4) CvAddLayer(p == 0 ? MAG_CL_IMAGE : p == 1 ? MAG_CL_ANIM : p == 2 ? MAG_CL_COLOR : MAG_CL_TEXT, -1, NULL);
        if (p == 5) cv.want_image = true;
    }
    if (ShFieldMenuPicked(ShId("cv.addcue", 0), &p) && p >= 0 && p < CV_CUE_MENU && cv_cue_menu[p] >= 0) CvAddCue(cv_cue_menu[p], cv.menu_ms);
    if (ShFieldMenuPicked(ShId("cv.lmenu", 0), &p) && cv.menu_index >= 0 && cv.menu_index < d->layer_count) {
        const int i = cv.menu_index;
        MagCineLayer* l = &d->layers[i];
        if (p == 0) CvAddKey(i, cv.menu_ms), CvGo(cv.menu_ms);
        if (p == 1) l->from = l->to && cv.menu_ms >= l->to ? l->from : cv.menu_ms, CvDone(EdCineStore(), "Katman buradan başlıyor.");
        if (p == 2) {
            if (cv.menu_ms <= l->from) CvStatus("Bitiş, başlangıçtan sonra olmalı.");
            else l->to = cv.menu_ms >= d->length ? 0 : cv.menu_ms, CvDone(EdCineStore(), "Katman burada bitiyor.");
        }
        if (p == 4 || p == 5) {
            const int at = EdCineLayerMove(i, p == 4 ? i + 1 : i - 1);
            if (CvDone(at >= 0, p == 4 ? "Bir öne alındı." : "Bir arkaya alındı.")) CvSelect(CV_SEL_LAYER, at);
        }
        if (p == 6) CvDuplicate();
        if (p == 8) CvDelete();
    }
    if (ShFieldMenuPicked(ShId("cv.cmenu", 0), &p)) {
        if (p == 0) CvAddKey(MAG_CINE_CAMERA, cv.menu_ms), CvGo(cv.menu_ms);
        if (p == 1) CvWatch(cv.menu_ms);
    }
    if (ShFieldMenuPicked(ShId("cv.kmenu", 0), &p) && cv.menu_index >= 0 && cv.menu_index < d->key_count) {
        if (p >= 0 && p < MAG_CE_COUNT) d->keys[cv.menu_index].ease = p, CvDone(EdCineStore(), "Geçiş değişti.");
        if (p == MAG_CE_COUNT + 1) cv.clip = 1, cv.clip_key = d->keys[cv.menu_index], CvStatus("Anahtar kopyalandı: oynatma başını taşı, Ctrl+V.");
        if (p == MAG_CE_COUNT + 2) CvWatch(cv.menu_ms);
        if (p == MAG_CE_COUNT + 3) cv.key = cv.menu_index, CvDelete();
    }
    if (ShFieldMenuPicked(ShId("cv.qmenu", 0), &p) && cv.menu_index >= 0 && cv.menu_index < d->cue_count) {
        const int t = d->cues[cv.menu_index].t;
        if (p == 0) CvWatch(t);
        if (p == 1) CvGo(t);
        if (p == 2) CvDuplicate();
        if (p == 3) cv.clip = 2, cv.clip_cue = d->cues[cv.menu_index], CvStatus("İşaret kopyalandı: oynatma başını taşı, Ctrl+V.");
        if (p == 5) CvDelete();
    }
    if (ShFieldMenuPicked(ShId("cv.rmenu", 0), &p)) {
        if (p == 0) CvWatch(cv.menu_ms);
        if (p == 1) CvAddCue(MAG_CC_MARK, cv.menu_ms);
        if (p == 2) d->length = cv.menu_ms < 100 ? 100 : cv.menu_ms, d->loop = d->loop >= d->length ? -1 : d->loop, CvDone(EdCineStore(), "Sahnenin sonu burası.");
        if (p == 3) d->loop = cv.menu_ms >= d->length ? 0 : cv.menu_ms, CvDone(EdCineStore(), "Sahne sona gelince buraya döner (atlanmadıkça bitmez).");
        if (p == 4) d->loop = -1, CvDone(EdCineStore(), "Sahne sonunda biter.");
        if (p == 6) cv.tl_zoom = 1, cv.t0 = 0;
    }
    CvPlanMenu();
}

// --- Sag panel ----------------------------------------------------------------------------------------------------------------------------
static bool CvContentPick(AnRows* L, const char* key, const char* label, int type, char* ref, size_t cap, const char* none) { // none: "(yok)" yerine yazilan deger
    static const char* items[ED_NAME_LIST];
    static char refs[ED_NAME_LIST][72];
    const int n = LiContent(type, none != NULL, items, refs, ED_NAME_LIST);
    int picked = -1;
    if (!AnPick(L, key, 0, label, ref[0] == '@' ? CvRefName(ref) : none ? "(yok)" : "Seç…", items, n, &picked) || picked < 0 || picked >= n) return false;
    strcpy_s(ref, cap, none && picked == 0 ? none : refs[picked]);
    return true;
}
static int CvObjects(const char** items, int cap, const char* first) {
    int n = 0;
    if (first) items[n++] = first;
    items[n++] = "player";
    const MagLayout* room = EdCineRoom();
    for (int i = 0; room && i < room->count && n < cap; ++i) items[n++] = room->props[i].name;
    return n;
}
static bool CvObjectPick(AnRows* L, const char* key, const char* label, char* name, size_t cap, const char* none) {
    static const char* items[MAG_LAYOUT_LIMIT + 2];
    const char* shown[MAG_LAYOUT_LIMIT + 2];
    const int n = CvObjects(items, MAG_LAYOUT_LIMIT + 2, none);
    for (int i = 0; i < n; ++i) shown[i] = CvObjectName(items[i]);
    int picked = -1;
    if (!AnPick(L, key, 0, label, name[0] ? CvObjectName(name) : none ? none : "Seç…", shown, n, &picked) || picked < 0 || picked >= n) return false;
    strcpy_s(name, cap, none && picked == 0 ? "" : items[picked]);
    return true;
}
#include "cinema_panel.c" // sag panel: secilenin ozellikleri
// --- Ust serit, tuslar, ekran -----------------------------------------------------------------------------------------------------------------
static void CvNewMenu(ShRect r) {
    static const char* items[ED_CINE_TEMPLATES];
    for (int i = 0; i < ED_CINE_TEMPLATES; ++i) items[i] = ed_cine_templates[i][0];
    ShFieldMenuOpen(ShId("cv.newmenu", 0), r.x, r.y + r.h, items, ED_CINE_TEMPLATES);
}
static void CvCreate(int kind) {
    static const char* const names[ED_CINE_TEMPLATES] = {"sahne", "acilis", "oda_sahnesi", "son", "menu_arkasi"};
    char name[48];
    if (!EdLvSave()) { (void)CvDone(false, ""); return; }
    for (int k = 1; k < 1000; ++k) {
        char ref[80];
        if (k == 1) strcpy_s(name, sizeof(name), names[kind]);
        else snprintf(name, sizeof(name), "%s_%d", names[kind], k);
        snprintf(ref, sizeof(ref), "@cinema.%s", name);
        if (EdFindAsset(ref) < 0) break;
    }
    const int a = EdNewCinema(name, kind);
    if (!CvDone(a >= 0, "Sahne eklendi. Adını soldaki listede F2 ile değiştir.")) return;
    cv.want_select = a;
    (void)EdCineOpen(a);
    strcpy_s(cv.asset_id, sizeof(cv.asset_id), ed.project.entries[a].id);
    CvSelect(CV_SEL_SCENE, 0);
    cv.ms = 0, cv.t0 = 0, cv.tl_zoom = 1, cv.plan = false, cv.play = false;
}
static void CvTopBar(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    const MagCinemaDef* d = &ed_cine.def;
    f32 x = r.x;
    const f32 g = ShDp(4), end = r.x + r.w;
    static const char* items[ED_NAME_LIST];
    static char refs[ED_NAME_LIST][72];
    const int n = LiContent(MAG_CONTENT_CINEMA, false, items, refs, ED_NAME_LIST);
    int picked = -1;
    f32 w = fminf(ShDp(190), r.w * 0.3f);
    if (ShFieldChoice(ShId("cv.scene", 0), (ShRect){x, r.y, w, r.h}, NULL, ed_cine.asset >= 0 && ed_cine.asset < ed.project.count ? EdAssetName(ed_cine.asset) : "Sahne yok", items, n, &picked) &&
        picked >= 0)
        *selected = EdFindAsset(refs[picked]);
    x += w + g;
    w = ShButtonIconWidth("Yeni sahne");
    ShRect b = {x, r.y, w, r.h};
    ShFieldSeen(ShId("cv.new", 0), b);
    if (ShButtonIcon(ShId("cv.new", 0), b, SHI_ADD, "Yeni sahne", SH_BUTTON_NORMAL, false)) CvNewMenu(b);
    x += w + ShDp(10);
    if (ed_cine.asset < 0 || !ed_cine.ok) return;
    const f32 icon = ShButtonIconWidth(NULL);
    static const struct {
        const char* key;
        u32 icon;
        const char* hint;
    } moves[3] = {{"cv.home", SHI_PREVIOUS, "Başa dön (Home)"}, {"cv.play", SHI_PLAY, "Oynat ya da durdur (Boşluk)"}, {"cv.endb", SHI_NEXT, "Sona git (End)"}};
    for (int i = 0; i < 3 && x + icon < end; ++i, x += icon + 1) {
        b = (ShRect){x, r.y, icon, r.h};
        ShFieldSeen(ShId(moves[i].key, 0), b);
        if (ShButtonIcon(ShId(moves[i].key, 0), b, i == 1 && cv.play ? SHI_PAUSE : moves[i].icon, NULL, i == 1 ? SH_BUTTON_PRIMARY : SH_BUTTON_QUIET, false)) {
            if (i == 1) CvPlay(!cv.play);
            else CvGo(i ? d->length : 0);
        }
        ShHint(b, moves[i].hint);
    }
    x += g;
    char now[24], total[24], label[56];
    CvTime(CvNow(), now, sizeof(now)), CvTime(d->length, total, sizeof(total));
    snprintf(label, sizeof(label), "%s / %s", now, total);
    w = ShTextWidth(SH_FONT_BODY, "00:00.0 / 00:00.0", 13) + ShDp(8);
    if (x + w < end) ShPvLine((ShRect){x, r.y, w, r.h}, 13, t->text, label);
    x += w + g;
    w = ShButtonIconWidth("Oyunda izle");
    if (x + w < end) {
        b = (ShRect){x, r.y, w, r.h};
        ShFieldSeen(ShId("cv.game", 0), b);
        if (ShButtonIcon(ShId("cv.game", 0), b, SHI_GAME, "Oyunda izle", SH_BUTTON_NORMAL, false)) CvWatch(CvNow() >= d->length ? 0 : CvNow());
        ShHint(b, "Sahneyi oyunun içinde, oynatma başından oynatır: sesler, konuşmalar ve seçimlerle.");
        x += w + ShDp(10);
    }
    if (!d->cover)
        for (int i = 0; i < 2; ++i) {
            const char* name = i ? "Oda" : "Kamera";
            w = ShTabWidth(name);
            if (x + w > end) break;
            b = (ShRect){x, r.y, w, r.h};
            ShFieldSeen(ShId("cv.view_", i), b);
            if (ShTab(ShId("cv.view_", i), b, name, cv.plan == (i == 1))) cv.plan = i == 1;
            x += w + 2;
        }
}
static void CvPaste(void) {
    MagCinemaDef* d = &ed_cine.def;
    const int ms = CvNow();
    if (cv.clip == 2) {
        if (d->cue_count == MAG_CINE_CUES) { CvStatus("En çok 512 işaret."); return; }
        MagCineCue* c = &d->cues[d->cue_count];
        *c = cv.clip_cue;
        c->t = ms;
        if (c->kind == MAG_CC_SAY || c->kind == MAG_CC_CHOICE || c->kind == MAG_CC_MARK) EdCineName(c->kind == MAG_CC_SAY ? "s" : c->kind == MAG_CC_CHOICE ? "c" : "yer", true, c->id);
        ++d->cue_count;
        const int at = EdCineCueSort(d->cue_count - 1);
        if (CvDone(EdCineStore(), "İşaret yapıştırıldı.")) CvSelect(CV_SEL_CUE, at);
    } else if (cv.clip == 1) {
        const int track = CvTrack();
        if (track < -1) { CvStatus("Anahtarın yapışacağı katmanı seç."); return; }
        const int at = EdCineKeyAdd(track, ms);
        if (at < 0) { (void)CvDone(false, ""); return; }
        const int t = d->keys[at].t;
        d->keys[at] = cv.clip_key;
        d->keys[at].t = t, d->keys[at].layer = track;
        if (track != MAG_CINE_CAMERA) d->keys[at].on[0] = 0;
        if (CvDone(EdCineStore(), "Anahtar yapıştırıldı.")) cv.key = EdCineKeyFind(track, t);
    } else if (cv.clip == 3) {
        const int l = MagCineLayerOf(d, cv.clip_layer);
        if (l >= 0) CvSelect(CV_SEL_LAYER, l), CvDuplicate();
    }
}
static void CvKeys(bool hover) { // kisayollar: yazi alani odakta degilken
    if (shu.focus || !hover || sh_pv.focus || cv.drag) return;
    ShInput* in = &shu.in;
    for (int i = 0; i < in->char_count; ++i) {
        if (in->chars[i] == ' ') CvPlay(!cv.play);
        if ((in->chars[i] | 32) == 'k' && !in->ctrl) CvAddKey(CvTrack(), CvNow());
    }
    if (in->del) CvDelete();
    if (in->duplicate) CvDuplicate();
    if (in->copy) {
        if (cv.key >= 0) cv.clip = 1, cv.clip_key = ed_cine.def.keys[cv.key], CvStatus("Anahtar kopyalandı.");
        else if (cv.sel == CV_SEL_CUE) cv.clip = 2, cv.clip_cue = ed_cine.def.cues[cv.cue], CvStatus("İşaret kopyalandı.");
        else if (cv.sel == CV_SEL_LAYER) cv.clip = 3, strcpy_s(cv.clip_layer, sizeof(cv.clip_layer), ed_cine.def.layers[cv.layer].name), CvStatus("Katman kopyalandı.");
    }
    if (in->paste) CvPaste();
    if (in->home) CvGo(0);
    if (in->end) CvGo(ed_cine.def.length);
    const int dx = (in->right ? 1 : 0) - (in->left ? 1 : 0), dy = (in->down_key ? 1 : 0) - (in->up ? 1 : 0);
    if (!dx && !dy) return;
    if (cv.sel == CV_SEL_LAYER && ShHover(cv.canvas_rect) && !cv.plan) { // tuvalde oklar katmani iter
        const f32 step = in->shift ? 10.0f : 1.0f;
        if (dx) cv.key = EdCinePut(cv.layer, MAG_CP_X, CvNow(), floorf(EdCineValue(cv.layer, MAG_CP_X, CvNow()) + 0.5f) + (f32)dx * step, false);
        if (dy) cv.key = EdCinePut(cv.layer, MAG_CP_Y, CvNow(), floorf(EdCineValue(cv.layer, MAG_CP_Y, CvNow()) + 0.5f) + (f32)dy * step, false);
        CvDone(EdCineStore(), "Katman itildi.");
    } else if (dx) CvGo((CvNow() + dx * (in->shift ? 1000 : 100)));
}
// Sahnesi olmayan proje: sablon kartlari.
static void CvEmpty(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 y = r.y + ShDp(8);
    ShTextIn(SH_FONT_BOLD, (ShRect){r.x + ShDp(8), y, r.w - ShDp(16), ShDp(26)}, 18, t->text, "İlk ara sahneni kur", SH_ALIGN_LEFT);
    y += ShDp(30);
    y += ShTextWrap(SH_FONT_BODY, (ShRect){r.x + ShDp(8), y, r.w - ShDp(16), ShDp(44)}, 13, t->dim, "Bir başlangıç seç; katmanları, kamerayı ve alt yazıları sonra değiştirirsin.", 2) + ShDp(10);
    const f32 h = ShDp(58);
    for (int i = 0; i < ED_CINE_TEMPLATES && y + h <= r.y + r.h; ++i, y += h + ShDp(6)) {
        const ShRect c = {r.x + ShDp(8), y, fminf(r.w - ShDp(16), ShDp(560)), h};
        const uint64_t id = ShId("cv.template", i);
        ShFieldSeen(id, c);
        const bool clicked = ShClick(id, c);
        ShFillRound(c, 6, ShHover(c) ? t->hover : t->panel_alt);
        ShTextIn(SH_FONT_BOLD, (ShRect){c.x + ShDp(12), c.y + ShDp(6), c.w - ShDp(24), ShDp(20)}, 14, t->text, ed_cine_templates[i][0], SH_ALIGN_LEFT);
        ShPvLine((ShRect){c.x + ShDp(12), c.y + ShDp(28), c.w - ShDp(24), ShDp(20)}, 12, t->dim, ed_cine_templates[i][1]);
        if (clicked) { CvCreate(i); return; }
    }
}
static void CvScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    uint64_t area;
    static char pending[600];
    if (ShAreaPending(&area, pending, sizeof(pending)) && area == cv.area_id) CvStoreText(cv.area_key, pending); // secim degisti: yazilan kaybolmaz
    // Hangi sahne: listede secilen; baska tur seciliyse acik olan kalir; yoksa ilk sahne.
    int want = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_CINEMA ? *selected : -1;
    if (want < 0 && cv.asset_id[0]) {
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", cv.asset_id);
        want = EdFindAsset(ref);
    }
    if (want < 0) want = EdCineOfType(MAG_CONTENT_CINEMA);
    if (want != ed_cine.asset || (want >= 0 && strcmp(cv.asset_id, ed.project.entries[want].id))) {
        const bool same = want >= 0 && !strcmp(cv.asset_id, ed.project.entries[want].id); // siralar kaydi
        (void)EdCineOpen(want);
        if (want >= 0) strcpy_s(cv.asset_id, sizeof(cv.asset_id), ed.project.entries[want].id);
        else cv.asset_id[0] = 0;
        if (!same) {
            CvSelect(CV_SEL_SCENE, 0);
            cv.ms = 0, cv.t0 = 0, cv.tl_zoom = 1, cv.play = false, cv.drag = CV_DRAG_NONE, cv.status[0] = 0;
            ShZoomReset(&cv.zoom), ShZoomReset(&cv.plan_zoom);
            cv.plan = false;
        }
    }
    if (!cv.drag) (void)EdCineRefresh();
    const f32 bar = ShDp(30), status_h = ShDp(20), gap = ShDp(6);
    int picked = -1;
    if (ShFieldMenuPicked(ShId("cv.newmenu", 0), &picked) && picked >= 0 && picked < ED_CINE_TEMPLATES) CvCreate(picked);
    CvTopBar((ShRect){r.x, r.y, r.w, bar}, selected);
    ShRect body = {r.x, r.y + bar + gap, r.w, r.h - bar - gap - status_h - ShDp(2)};
    if (cv.status[0]) ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - status_h, r.w - ShDp(8), status_h}, 12, t->dim, cv.status);
    if (ed_cine.asset < 0) { CvEmpty(body); return; }
    if (!ed_cine.ok) {
        ShBroken(body, ed_cine.asset, ed_cine.def.error);
        return;
    }
    CvClamp();
    CvClock();
    CvMenus();
    CvClamp();
    // Alt: zaman cizelgesi (yukseklik ayiriciyla), ust: tuval ve panel.
    f32 tl = fminf(fmaxf(ShDp(220), cv.tl_content + ShDp(46)), body.h * 0.46f); // satirlarin hepsi gorunsun
    if (sh_inner[CV_INNER_TIMELINE] > 0) tl = fminf(ShDp(sh_inner[CV_INNER_TIMELINE]), body.h * 0.7f);
    {
        f32 value = tl / shu.scale;
        const uint64_t id = ShId("cv.split", 0);
        const bool was = shu.active == id;
        if (ShSplitter(id, (ShRect){body.x, body.y + body.h - tl - gap, body.w, gap}, false, &value, 110, 700, -1.0f)) sh_inner[CV_INNER_TIMELINE] = value;
        if (was && shu.active != id) sh_inner_dirty = true;
    }
    const ShRect top = {body.x, body.y, body.w, body.h - tl - gap};
    f32 side = fminf(fmaxf(top.w * 0.30f, ShDp(250)), ShDp(330));
    if (top.w - side - gap < ShDp(120)) side = fmaxf(ShDp(60), top.w - gap - ShDp(120));
    side = ShInnerSplit(CV_INNER_PANEL, top, side, gap, true);
    CvKeys(ShHover(r));
    CvClamp();
    const ShRect canvas = {top.x, top.y, top.w - side - gap, top.h};
    if (canvas.w > 40 && canvas.h > 40) CvCanvas(canvas);
    CvClamp();
    CvTimeline((ShRect){body.x, body.y + body.h - tl, body.w, tl});
    CvClamp();
    if (top.h > ShDp(40)) CvPanel((ShRect){top.x + top.w - side, top.y, side, top.h});
}
