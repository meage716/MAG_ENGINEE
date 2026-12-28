// Hazir davranislar (Asama 21.6a): kayit noktasi, kesfedilen oda haritasi, belge okuyucu, esya birlestirme. Kurulum veride:
// oda kaydi "savepoint ad [@item.x]" ve "read ad @item.x", oda kaydi "map X Y" (haritadaki yer), esya "page METIN" ve
// "combine @item.b @item.c", ayar "map @ui.x" (M acar) ve "save_anywhere false". Kod gerekmez; ayni isler API ile de yapilir.
// Durum (gezilen odalar, acik belge, kayit noktasi, birlestirmede ilk esya) mag_kit'te, kayda/geri sarmaya girer.
// 21.6b: gizlenme noktasi ("hide ad"), kovalama ("chase dusman tetik [escape alan] [time N] [done F] [caught F]").
// Mini oyun ortak sozlesmesi minigames.c'de (custom tur, MiniFinish, MiniCurrent; done/fail/cancel olaylari).
static char mag_kit_error[160];
static void MagKitClear(void) {
    memset(&mag_kit, 0, sizeof(mag_kit));
    mag_kit_error[0] = 0;
}
static bool MagKitFail(const char* text) {
    strcpy_s(mag_kit_error, sizeof(mag_kit_error), text);
    return false;
}
static void MagKitNote(const char* text) {
    MagUTF8Copy(mag_kit.note, sizeof(mag_kit.note), text);
}
static const char* MagKitItemName(int item) {
    return MagValidItem(item) ? MagItemText(item, false) : "";
}

// --- Kayit noktasi (sinirli kayit) -----------------------------------------------------------------------------------
bool SavePoint(int object, int cost_item) {
    if (MagObjectIndex(object) < 0) return MagKitFail("SAVEPOINT: OBJECT INVALID");
    if (cost_item != -1 && !MagValidItem(cost_item)) return MagKitFail("SAVEPOINT: COST ITEM INVALID (-1: FREE)");
    return MagBindingAdd(object, ON_USE, 4, cost_item + 1, -1, NULL);
}
bool SaveAllowed(void) {
    return !mag_kit.points_only || mag_kit.at_save;
}
// Kayit istegi (UI save eylemi ya da ekransiz kayit noktasi): kayit noktasinda bedel her kayitta bir adet harcanir.
static bool MagKitSaveGate(void) {
    char text[MAG_TEXT_CUSTOM_BYTES + 32];
    if (!SaveAllowed()) {
        MagKitNote(MagText(MSG_SAVE_POINT_ONLY));
        if (!mag_screen.count) (void)Say(mag_kit.note);
        return false;
    } // ekranda not yeter, Say oyunu bekletir
    if (mag_kit.at_save && mag_kit.save_cost) {
        int cost = mag_kit.save_cost - 1;
        if (ItemCount(cost) <= 0) {
            (void)snprintf(text, sizeof(text), MagText(MSG_SAVE_NEEDS), MagKitItemName(cost));
            MagKitNote(text);
            if (!mag_screen.count) (void)Say(text);
            return false;
        }
        (void)SpendItem(cost, 1);
    }
    MagKitNote(MagText(MSG_SAVED));
    return true;
}
static void MagKitUseSavePoint(int cost) {
    if (cost && ItemCount(cost - 1) <= 0) {
        char text[MAG_TEXT_CUSTOM_BYTES + 32];
        (void)snprintf(text, sizeof(text), MagText(MSG_SAVE_NEEDS), MagKitItemName(cost - 1));
        (void)Say(text);
        return;
    }
    mag_kit.at_save = true;
    mag_kit.save_cost = cost;
    int screen = MagFindContent("ui.saves");
    if (screen >= 0 && mag_project.entries[screen].type == MAG_CONTENT_UI && Screen("@ui.saves")) return; // yuvayi oyuncu secer
    if (MagKitSaveGate() && SaveGame("slot1")) (void)Say(MagText(MSG_SAVED));
    mag_kit.at_save = false;
}

// --- Kesfedilen odalar ve harita ---------------------------------------------------------------------------------------
static void MagKitVisit(int ordinal) {
    if (ordinal >= 0 && ordinal < MAG_KIT_ROOMS) mag_kit.visited[ordinal] = true;
}
bool RoomVisited(int room) {
    int ordinal = MAG_ROOM_BASE - room;
    return ordinal >= 0 && ordinal < MAG_KIT_ROOMS && mag_kit.visited[ordinal];
}
// Yerlesim oda dosyalarindan turetilir (durum degil): kapi yonu komsuyu koyar (right: x+1, bottom: y+1), "map X Y" sabitler.
enum { MAG_KIT_LINKS = 1024, MAG_KIT_MARKS = 128 };
typedef struct {
    bool valid;
    int count, x[MAG_KIT_ROOMS], y[MAG_KIT_ROOMS], link_count;
    int links[MAG_KIT_LINKS][2];
    char title[MAG_KIT_ROOMS][32];
    int floor[MAG_KIT_ROOMS], mark_count; // Eksikler 9: map X Y KAT; oda kaydi mark @image.x X% Y% [bayrak|!bayrak]
    struct {
        int room, x, y;
        char image[64], flag[48];
    } marks[MAG_KIT_MARKS];
} MagKitMap;
static MagKitMap mag_kit_map;
static void MagKitMapReset(void) {
    mag_kit_map.valid = false;
}
static const MagKitMap* MagKitMapLayout(void) {
    MagKitMap* m = &mag_kit_map;
    if (m->valid) return m;
    memset(m, 0, sizeof(*m));
    bool placed[MAG_KIT_ROOMS] = {0}, fixed[MAG_KIT_ROOMS] = {0};
    static int edge[MAG_KIT_LINKS][3]; // from, to, side
    int edges = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ROOM && m->count < MAG_KIT_ROOMS) {
            int r = m->count++;
            const char* id = mag_project.entries[i].id;
            const char* dot = strchr(id, '.');
            MagUTF8Copy(m->title[r], 32, dot ? dot + 1 : id);
            static char text[MAG_ROOM_TEXT_BYTES];
            if (!MagReadRoomText(mag_project.entries[i].file, text, sizeof(text))) continue;
            for (char* p = text; *p;) {
                char* end = strchr(p, '\n');
                size_t len = end ? (size_t)(end - p) : strlen(p);
                char line[256];
                if (len >= sizeof(line)) len = sizeof(line) - 1;
                memcpy(line, p, len);
                line[len] = 0;
                p = end ? end + 1 : p + len;
                char* hash = strchr(line, '#');
                if (hash) *hash = 0;
                char a[16] = "", b[80] = "", c[80] = "", d[80] = "", e[80] = "";
                int n = sscanf_s(line, "%15s %79s %79s %79s %79s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c,
                                 (unsigned)sizeof(c), d, (unsigned)sizeof(d), e, (unsigned)sizeof(e));
                if (n >= 2 && !strcmp(a, "title")) {
                    const char* t = strstr(line, "title") + 5;
                    while (*t == ' ') ++t;
                    size_t tl = strlen(t);
                    while (tl && (t[tl - 1] == '\r' || t[tl - 1] == ' ')) --tl;
                    char title[64];
                    if (tl >= sizeof(title)) tl = sizeof(title) - 1;
                    memcpy(title, t, tl);
                    title[tl] = 0;
                    MagUTF8Copy(m->title[r], 32, title);
                } else if ((n == 3 || n == 4) && !strcmp(a, "map")) {
                    m->x[r] = atoi(b);
                    m->y[r] = atoi(c);
                    m->floor[r] = n == 4 ? atoi(d) : 0;
                    fixed[r] = placed[r] = true;
                } else if (n >= 4 && !strcmp(a, "mark") && m->mark_count < MAG_KIT_MARKS) {
                    const int k = m->mark_count++;
                    m->marks[k].room = r;
                    m->marks[k].x = atoi(c);
                    m->marks[k].y = atoi(d);
                    strncpy_s(m->marks[k].image, sizeof(m->marks[k].image), b, _TRUNCATE);
                    strncpy_s(m->marks[k].flag, sizeof(m->marks[k].flag), e, _TRUNCATE);
                } else if (n >= 4 && !strcmp(a, "door") && edges < MAG_KIT_LINKS) {
                    static const char* sides[4] = {"left", "right", "top", "bottom"};
                    int side = -1;
                    for (int s = 0; s < 4; ++s)
                        if (!strcmp(b, sides[s])) side = s;
                    int to = MagContentOrdinal(d, MAG_CONTENT_ROOM);
                    if (side >= 0 && to >= 0 && to < MAG_KIT_ROOMS) {
                        edge[edges][0] = r;
                        edge[edges][1] = to;
                        edge[edges][2] = side;
                        ++edges;
                    }
                }
            }
        }
    // Baglantilar (cift yonlu tekrar sayilmaz) ve yerlesim: sabitlenenlerden, yoksa ilk odadan; komsu bos hucreye.
    for (int e = 0; e < edges; ++e) {
        int a = edge[e][0], b = edge[e][1];
        bool seen = false;
        for (int k = 0; k < m->link_count; ++k)
            seen = seen || (m->links[k][0] == b && m->links[k][1] == a) || (m->links[k][0] == a && m->links[k][1] == b);
        if (!seen && m->link_count < MAG_KIT_LINKS) {
            m->links[m->link_count][0] = a;
            m->links[m->link_count][1] = b;
            ++m->link_count;
        }
    }
    static const int dx[4] = {-1, 1, 0, 0}, dy[4] = {0, 0, -1, 1};
    for (int pass = 0; pass < m->count; ++pass) {
        bool any = false;
        for (int r = 0; r < m->count; ++r) any = any || placed[r];
        if (!any && m->count) placed[0] = true; // sabit yoksa ilk oda (0,0): yerlesim simdiki odaya bagli degil
        bool grew = true;
        while (grew) {
            grew = false;
            for (int e = 0; e < edges; ++e) {
                int a = edge[e][0], b = edge[e][1], s = edge[e][2];
                int from = placed[a] && !placed[b] ? a : placed[b] && !placed[a] ? b : -1;
                if (from < 0) continue;
                int to = from == a ? b : a;
                int dir = from == a ? s : (s ^ 1);
                int x = m->x[from] + dx[dir], y = m->y[from] + dy[dir];
                for (int ring = 0; ring < 8; ++ring) {
                    bool used = false;
                    for (int k = 0; k < m->count; ++k) used = used || (placed[k] && m->x[k] == x && m->y[k] == y);
                    if (!used) break;
                    if (dir < 2)
                        y += (ring % 2 ? -(ring + 1) : ring + 1);
                    else
                        x += (ring % 2 ? -(ring + 1) : ring + 1);
                }
                m->x[to] = x;
                m->y[to] = y;
                placed[to] = true;
                grew = true;
            }
        }
        int lone = -1;
        for (int r = 0; r < m->count && lone < 0; ++r)
            if (!placed[r]) lone = r;
        if (lone < 0) break;
        int maxy = 0;
        for (int r = 0; r < m->count; ++r)
            if (placed[r] && m->y[r] > maxy) maxy = m->y[r];
        m->x[lone] = 0;
        m->y[lone] = maxy + 2;
        placed[lone] = true; // bagsiz oda: altta
    }
    (void)fixed;
    m->valid = true;
    return m;
}
// Katlar (Eksikler 9): bakilan kat = simdiki odanin kati + kayma; yalniz odasi olan (bilinen) katlarda gezilir.
static int MagKitFloorNow(void) {
    const MagKitMap* m = MagKitMapLayout();
    const int here = MAG_ROOM_BASE - mag_room_id;
    return here >= 0 && here < m->count ? m->floor[here] : 0;
}
static int MagKitFloor(int offset) {
    return MagKitFloorNow() + offset;
}
static int MagKitFloorMove(int offset, int step) { // o yonde gezilmis odasi olan en yakin kat; yoksa yerinde kalir
    const MagKitMap* m = MagKitMapLayout();
    const int now = MagKitFloor(offset);
    int best = now;
    for (int r = 0; r < m->count; ++r)
        if (mag_kit.visited[r] && (step > 0 ? m->floor[r] > now && (best == now || m->floor[r] < best)
                                            : m->floor[r] < now && (best == now || m->floor[r] > best)))
            best = m->floor[r];
    return best - MagKitFloorNow();
}
static const char* MagKitFloorName(const char* floors, int offset, char* out,
                                   size_t cap) { // floors="bodrum|zemin|ust": en alttan
    const MagKitMap* m = MagKitMapLayout();
    int low = m->count ? m->floor[0] : 0;
    for (int r = 1; r < m->count; ++r)
        if (m->floor[r] < low) low = m->floor[r];
    int at = MagKitFloor(offset) - low;
    const char* p = floors;
    while (at > 0 && p) {
        p = strchr(p, '|');
        if (p) ++p;
        --at;
    }
    out[0] = 0;
    if (!p || !p[0]) {
        sprintf_s(out, cap, "%d", MagKitFloor(offset));
        return out;
    }
    char one[160];
    const size_t n = strcspn(p, "|");
    memcpy(one, p, n < sizeof(one) ? n : sizeof(one) - 1);
    one[n < sizeof(one) ? n : sizeof(one) - 1] = 0;
    MagUTF8Copy(out, cap, one);
    return out;
}
// Harita ogesi (ekranlarda "map"): gezilen odalar adlariyla, simdiki oda vurgulu; gezilmis odadan kapiyla bilinen oda "?".
static u32 MagMapShade(u32 c, f32 k) {
    u32 r = (u32)((f32)((c >> 16) & 255) * k), g = (u32)((f32)((c >> 8) & 255) * k), b = (u32)((f32)(c & 255) * k);
    return (r << 16) | (g << 8) | b;
}
static void MagKitDrawMap(f32 x, f32 y, f32 w, f32 h, f32 s, const MagMapStyle* st) {
    u32 text_color = st->text, dim = st->dim;
    const MagKitMap* m = MagKitMapLayout();
    if (!m->count) return;
    bool known[MAG_KIT_ROOMS] = {0}, visited[MAG_KIT_ROOMS] = {0}, sample = mag_screen_sample;
    for (int r = 0; r < m->count; ++r) visited[r] = mag_kit.visited[r], sample = sample && !visited[r];
    if (sample) // editorun tuvali, oyun hic oynanmamis: sonuncu disinda hepsi gezilmis gorunur
        for (int r = 0; r < m->count; ++r) visited[r] = r == 0 || r + 1 < m->count;
    for (int r = 0; r < m->count; ++r) known[r] = visited[r];
    for (int k = 0; k < m->link_count; ++k) {
        int a = m->links[k][0], b = m->links[k][1];
        if (a < m->count && b < m->count) {
            if (visited[a]) known[b] = true;
            if (visited[b]) known[a] = true;
        }
    }
    const int floor = sample ? m->floor[0] : MagKitFloor(st->floor);
    for (int r = 0; r < m->count; ++r) known[r] = known[r] && m->floor[r] == floor; // yalniz bakilan kat
    int minx = 0, maxx = 0, miny = 0, maxy = 0;
    bool first = true;
    for (int r = 0; r < m->count; ++r)
        if (known[r]) {
            if (first || m->x[r] < minx) minx = m->x[r];
            if (first || m->x[r] > maxx) maxx = m->x[r];
            if (first || m->y[r] < miny) miny = m->y[r];
            if (first || m->y[r] > maxy) maxy = m->y[r];
            first = false;
        }
    if (first) return;
    f32 cols = (f32)(maxx - minx + 1), rows = (f32)(maxy - miny + 1), cell = fminf(w / cols, h / rows);
    if (cell > 160 * s) cell = 160 * s;
    f32 ox = x + (w - cell * cols) * 0.5f, oy = y + (h - cell * rows) * 0.5f,
        box = cell * (st->box ? (f32)st->box / 100.0f : 0.72f), pad = (cell - box) * 0.5f;
    int here = sample ? 0 : MAG_ROOM_BASE - mag_room_id;
    for (int k = 0; k < m->link_count; ++k) {
        int a = m->links[k][0], b = m->links[k][1];
        if (a >= m->count || b >= m->count || !known[a] || !known[b] || (!visited[a] && !visited[b])) continue;
        f32 ax = ox + ((f32)(m->x[a] - minx) + 0.5f) * cell, ay = oy + ((f32)(m->y[a] - miny) + 0.5f) * cell,
            bx = ox + ((f32)(m->x[b] - minx) + 0.5f) * cell, by = oy + ((f32)(m->y[b] - miny) + 0.5f) * cell, t = fmaxf(2, 3 * s);
        u32 line = st->line ? st->line & 0xFFFFFF : dim;
        Rect(fminf(ax, bx) - t * 0.5f, ay - t * 0.5f, fabsf(bx - ax) + t, t, line);
        Rect(bx - t * 0.5f, fminf(ay, by) - t * 0.5f, t, fabsf(by - ay) + t, line);
    }
    int font = MagFontCurrent();
    f32 scale = fmaxf(0.5f, s);
    for (int r = 0; r < m->count; ++r) {
        if (!known[r]) continue;
        f32 bx = ox + (f32)(m->x[r] - minx) * cell + pad, by = oy + (f32)(m->y[r] - miny) * cell + pad;
        bool seen = visited[r];
        // Varsayilanlar eski cizimle ayni; verilen renkte ic kenarin %75'i.
        u32 edge = r == here ? (st->here ? st->here & 0xFFFFFF : st->accent)
                   : seen    ? (st->room ? st->room & 0xFFFFFF : 0x46525E)
                             : (st->unknown ? st->unknown & 0xFFFFFF : 0x2A333C);
        u32 inner = r == here ? (st->here ? MagMapShade(edge, 0.62f) : 0x716044)
                    : seen    ? (st->room ? MagMapShade(edge, 0.75f) : 0x34404B)
                              : (st->unknown ? MagMapShade(edge, 0.75f) : 0x20272F);
        Rect(bx, by, box, box, edge);
        Rect(bx + 2 * s, by + 2 * s, box - 4 * s, box - 4 * s, inner);
        const char* label = seen ? m->title[r] : st->mark && st->mark[0] ? st->mark : "?";
        char clip[32];
        MagUTF8Copy(clip, sizeof(clip), label);
        while (clip[0] && (f32)TextMeasure(font, clip) * scale > box - 8 * s) {
            size_t n = strlen(clip);
            do {
                clip[--n] = 0;
            } while (n && (clip[n - 1] & 0xC0) == 0x80);
        }
        MagFontText(font, bx + (box - (f32)TextMeasure(font, clip) * scale) * 0.5f,
                    by + (box - (f32)MagFontLine(font) * scale) * 0.5f, seen ? text_color : dim, clip, scale);
    }
    // Isaretler: gezilmis odada, kosulu tutuyorsa. Resim kutunun ucte biri; yeri oda kutusunun yuzdesi.
    const f32 size = box * 0.34f;
    for (int k = 0; k < m->mark_count; ++k) {
        const int r = m->marks[k].room;
        const char* flag = m->marks[k].flag;
        const bool flip = flag[0] == '!';
        if (!known[r] || !visited[r]) continue;
        if (flag[0] && !sample) {
            const int id = MagGameValueId(flag + (flip ? 1 : 0));
            if (id < 0 || (id < MAG_STATE_LIMIT ? MagFlag(id) : MagValue(id - MAG_STATE_LIMIT) != 0) == flip) continue;
        }
        const int image = MagLoadImage(m->marks[k].image);
        const MagImage* im = MagImageAt(image);
        if (!im) continue;
        const f32 bx = ox + (f32)(m->x[r] - minx) * cell + pad, by = oy + (f32)(m->y[r] - miny) * cell + pad,
                  z = fminf(size / (f32)im->width, size / (f32)im->height);
        MagDrawImageScaled(image, 0, 0, im->width, im->height, bx + box * (f32)m->marks[k].x / 100.0f - (f32)im->width * z * 0.5f,
                           by + box * (f32)m->marks[k].y / 100.0f - (f32)im->height * z * 0.5f, z, z);
    }
    if (st->here_image && st->here_image[0] && here >= 0 && here < m->count && known[here]) { // oyuncunun isareti
        const int image = MagLoadImage(st->here_image);
        const MagImage* im = MagImageAt(image);
        if (im) {
            const f32 z = fminf(size / (f32)im->width, size / (f32)im->height);
            MagDrawImageScaled(image, 0, 0, im->width, im->height,
                               ox + ((f32)(m->x[here] - minx) + 0.5f) * cell - (f32)im->width * z * 0.5f,
                               oy + (f32)(m->y[here] - miny) * cell + pad + 2 * s, z, z);
        }
    }
}

// --- Belge okuyucu --------------------------------------------------------------------------------------------------
bool ReadDocument(int item) {
    if (!MagValidItem(item) || !mag_items[item].defined) return MagKitFail("READDOCUMENT: ITEM INVALID");
    if (!mag_item_extra[item].pages) return MagKitFail("READDOCUMENT: ITEM HAS NO page LINES");
    mag_kit.reading = item + 1;
    mag_kit.page = 0;
    return true;
}
static bool MagKitReading(void) {
    return mag_kit.reading > 0;
}
static const char* MagKitPage(int item, int page) {
    int k = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ITEM) {
            if (k == item) {
                char id[96];
                sprintf_s(id, sizeof(id), "%s/page%d", mag_project.entries[i].id, page + 1);
                return MagExpandPlain(MagTr(id, mag_item_extra[item].page[page]));
            }
            ++k;
        }
    return MagExpandPlain(mag_item_extra[item].page[page]);
}
static void MagKitUseRead(int item) {
    if (ItemCount(item) <= 0) (void)AddItem(item, 1); // belge toplanir: envanterden yeniden okunur
    if (!ReadDocument(item)) (void)Say(MagText(MSG_DOC_EMPTY));
}
// Okuyucu acikken girdi onundadir: E/Enter/Bosluk/Sag sonraki (son sayfada kapatir), Sol onceki, P kapatir, tiklama sonraki.
static bool MagKitInput(void) {
    if (mag_kit.at_save && !mag_screen.count) mag_kit.at_save = false;
    if (mag_kit.hidden && !mag_kit.reading && mag_input && !mag_screen.count && MagKeyPressed(KEY_E)) {
        mag_kit.hidden = false;
        return true;
    } // E: saklanmadan cik
    if (!mag_kit.reading || !mag_input) return false;
    int item = mag_kit.reading - 1, pages = mag_item_extra[item].pages;
    if (MagBackPressed())
        mag_kit.reading = 0;
    else if (MagKeyPressed(KEY_LEFT)) {
        if (mag_kit.page > 0) --mag_kit.page;
    } else if (MagKeyPressed(KEY_E) || MagKeyPressed(KEY_ENTER) || MagKeyPressed(KEY_SPACE) || MagKeyPressed(KEY_RIGHT) ||
               MagUIConsumeClick(0, 0, (f32)mag_view_w, (f32)mag_view_h)) {
        if (++mag_kit.page >= pages) mag_kit.reading = 0;
    }
    return true;
}
static void MagKitDrawStatus(void);
// Sozcuk kaydirma: verilen genislige sigan satirlar; '\n' ve "\\n" yeni satir. Uzun sozcuk harften bolunur. Donus: satir sayisi.
static int MagWrapText(int font, const char* p, f32 max_w, char rows[][MAG_WRAP_ROW], int cap) {
    int n = 0;
    char row[MAG_WRAP_ROW] = "";
    bool open = false, glue = false; // satirda yazi ya da bilerek bos satir var; glue: bosluksuz dilde onceki harfe bitisik
    while (*p && n < cap) {
        const bool escaped = p[0] == '\\' && p[1] == 'n';
        if (*p == '\n' || escaped) {
            strcpy_s(rows[n++], MAG_WRAP_ROW, row);
            row[0] = 0;
            open = false;
            p += escaped ? 2 : 1;
            continue;
        }
        if (*p == ' ') {
            ++p, glue = false;
            continue;
        }
        const char* word = p;
        bool cut = false;
        for (u32 before = 0; *p && *p != ' ' && *p != '\n' && !(p[0] == '\\' && p[1] == 'n');) { // Cince, Japonca: harf arasi
            size_t bytes = 0;
            const u32 c = MagUTF8(p, strnlen(p, 4), &bytes);
            if (MagCanBreak(before, c)) {
                cut = true;
                break;
            }
            before = c, p += bytes ? bytes : 1;
        }
        while (word < p && n < cap) {
            char trial[MAG_WRAP_ROW * 2];
            size_t len = (size_t)(p - word), used = strlen(row);
            if (len > MAG_WRAP_ROW - 2) len = MAG_WRAP_ROW - 2;
            snprintf(trial, sizeof(trial), "%s%s%.*s", row, used && !glue ? " " : "", (int)len, word);
            if (strlen(trial) < MAG_WRAP_ROW && (f32)TextMeasure(font, trial) <= max_w) {
                strcpy_s(row, sizeof(row), trial);
                open = true;
                word += len;
                continue;
            }
            if (used) { // sozcuk sonraki satira
                strcpy_s(rows[n++], MAG_WRAP_ROW, row);
                row[0] = 0;
                open = false;
                continue;
            }
            while (len > 1) { // satirdan uzun sozcuk: sigan kadari
                do --len;
                while (len > 1 && ((unsigned char)word[len] & 0xC0) == 0x80);
                snprintf(trial, sizeof(trial), "%.*s", (int)len, word);
                if ((f32)TextMeasure(font, trial) <= max_w) break;
            }
            while (((unsigned char)word[len] & 0xC0) == 0x80) ++len;
            snprintf(row, sizeof(row), "%.*s", (int)len, word);
            open = true;
            word += len;
        }
        glue = cut;
    }
    if (open && n < cap) strcpy_s(rows[n++], MAG_WRAP_ROW, row);
    return n;
}
// Belge okuyucunun penceresi (window_reader): oyunda secili belge, editorun UI rolunde ornek belge. picture: sayfanin resmi
// (bos olabilir) yazinin ustunde, yazidan kalan yere sigar.
static void MagDrawReaderView(const char* title, const char* p, const char* picture, int page, int pages) {
    const int id = MAG_WIN_READER;
    f32 vw = (f32)mag_view_w, vh = (f32)mag_view_h, w = fminf(760, vw - 60), h = fminf(500, vh - 60), x = (vw - w) * 0.5f,
        y = (vh - h) * 0.5f;
    MagWindowRect(id, &x, &y, &w, &h); // pencere gorunumu (27.5g)
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
    int font = MagWindowFont(id);
    f32 line = (f32)MagFontLine(font) + 6;
    Rect(0, 0, vw, vh, MagWindowPart(id, MAG_INK_SHADE, 0x0C0F12));
    Rect(x + 6, y + 8, w, h, 0x050607);
    if (!mag_windows[id].image[0] || !MagPresentSkin(mag_windows[id].image, x, y, w, h)) {
        Rect(x, y, w, h, mag_windows[id].color ? mag_windows[id].color : 0xE9E1CC);
        Rect(x, y, w, 4, MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent));
    }
    MagFontText(font, x + 28, y + 22, MagWindowInk(id, 0x4A3B28), title, 1.5f);
    static char rows[64][MAG_WRAP_ROW];
    const u32 ink = MagWindowInk(id, 0x2B2219);
    const f32 top = y + 70, bottom = y + h - 44;
    int most = (int)((bottom - top) / line), n = MagWrapText(font, p, w - 56, rows, most < 1 ? 1 : most > 64 ? 64 : most);
    f32 ty = top;
    const int image = picture && picture[0] ? MagLoadImage(picture) : -1;
    const MagImage* im = MagImageAt(image);
    if (im && im->width > 0 && im->height > 0) {
        const f32 room = bottom - top - (f32)n * line - (n ? 10.0f : 0);
        f32 s = fminf((w - 56) / (f32)im->width, room / (f32)im->height);
        if (!mag_art_smooth && s > 1) s = floorf(s);
        if (s > 0.02f) {
            const f32 ih = (f32)im->height * s;
            MagDrawImageScaled(image, 0, 0, im->width, im->height, x + (w - (f32)im->width * s) * 0.5f,
                               n ? top : top + (room - ih) * 0.5f, s, s);
            ty = top + ih + 10;
        }
    }
    for (int i = 0; i < n; ++i, ty += line) MagFontText(font, x + 28, ty, ink, rows[i], 1.0f);
    char hint[MAG_TEXT_CUSTOM_BYTES + 32];
    (void)snprintf(hint, sizeof(hint), MagText(MSG_DOC_HINT), page + 1, pages);
    MagWindowText(id, MSG_DOC_HINT, x + 28, y + h - 36, MagWindowPart(id, MAG_INK_DIM, 0x6B5A44), hint);
}
static void MagKitDraw(void) {
    MagKitDrawStatus();
    if (!mag_kit.reading) return;
    int item = mag_kit.reading - 1, pages = mag_item_extra[item].pages;
    if (mag_kit.page < pages)
        MagDrawReaderView(MagKitItemName(item), MagKitPage(item, mag_kit.page), mag_item_extra[item].picture[mag_kit.page],
                          mag_kit.page, pages);
}

// --- Esya birlestirme -----------------------------------------------------------------------------------------------
static int MagKitRecipe(int a, int b) {
    for (int k = 0; k < mag_item_extra[a].combos; ++k)
        if (mag_item_extra[a].with[k] == b) return mag_item_extra[a].result[k];
    for (int k = 0; k < mag_item_extra[b].combos; ++k)
        if (mag_item_extra[b].with[k] == a) return mag_item_extra[b].result[k];
    return -1;
}
int Combine(int a, int b) {
    if (!MagValidItem(a) || !MagValidItem(b) || a == b) {
        MagKitFail("COMBINE: TWO DIFFERENT ITEMS");
        return -1;
    }
    if (ItemCount(a) <= 0 || ItemCount(b) <= 0) {
        MagKitFail("COMBINE: BOTH ITEMS MUST BE IN THE INVENTORY");
        return -1;
    }
    int result = MagKitRecipe(a, b);
    if (result < 0) {
        MagKitFail("COMBINE: NO RECIPE (combine @item.b @item.c IN THE ITEM FILE)");
        return -1;
    }
    if (ItemCount(result) >= MAG_ITEM_MAX) {
        MagKitFail("COMBINE: RESULT IS FULL");
        return -1;
    }
    (void)SpendItem(a, 1);
    (void)SpendItem(b, 1);
    (void)AddItem(result, 1);
    return result;
}
// Ekran eylemi combine:selected: ilk basista secili esya beklenir, ikincide birlestirilir; sonuc {KIT.note}'ta.
static void MagKitCombineSelected(int item) {
    char text[128];
    if (!MagValidItem(item) || ItemCount(item) <= 0) return;
    if (!mag_kit.combine || mag_kit.combine - 1 == item) {
        mag_kit.combine = item + 1;
        (void)snprintf(text, sizeof(text), MagText(MSG_COMBINE_PICK), MagKitItemName(item));
        MagKitNote(text);
        return;
    }
    int first = mag_kit.combine - 1;
    mag_kit.combine = 0;
    int result = Combine(first, item);
    if (result < 0)
        MagKitNote(MagText(MSG_COMBINE_NONE));
    else {
        (void)snprintf(text, sizeof(text), MagText(MSG_COMBINED), MagKitItemName(result));
        MagKitNote(text);
        mag_screen.item = result;
    }
}
static bool MagKitWord(const char* bind, char* out, size_t cap) {
    if (!strcmp(bind, "KIT.note")) {
        strcpy_s(out, cap, mag_kit.note);
        return true;
    }
    if (!strcmp(bind, "COMBINE.first")) {
        MagTextCut(out, cap, mag_kit.combine ? MagKitItemName(mag_kit.combine - 1) : "");
        return true;
    }
    return false;
}

// --- Gizlenme noktasi (21.6b) ---------------------------------------------------------------------------------------
// Saklanan oyuncuyu dusmanlar gormez (Sees), izlemez, saldirmaz; oyuncu yurumez ve cizilmez. E saklanmadan cikar.
bool HideSpot(int object) {
    if (MagObjectIndex(object) < 0) return MagKitFail("HIDESPOT: OBJECT INVALID");
    return MagBindingAdd(object, ON_USE, 6, 0, -1, NULL);
}
bool Hidden(void) {
    return mag_kit.hidden;
}
static void MagKitUseHide(int object) {
    (void)object;
    if (!mag_player.active || mag_kit.hidden) return;
    mag_kit.hidden = true;
    // Kovalamada dusman yakindayken saklanmak ise yaramaz: goruldun.
    if (mag_kit.chase_status == 1) {
        int i = MagObjectIndex(mag_kit.chase_enemy);
        if (i >= 0) {
            MagProp* p = &mag_props[i];
            f32 dx = p->x + p->w * 0.5f - (mag_player.x + mag_player.width * 0.5f),
                dy = p->y + p->d - (mag_player.y + mag_player.height);
            if (dx * dx + dy * dy < 140.0f * 140.0f * MagBodyScale() * MagBodyScale()) mag_kit.chase_seen = true;
        }
    }
}

// --- Kovalama sekansi (21.6b) ---------------------------------------------------------------------------------------
// Dusman oyuncuyu nerede olursa olsun izler. Kacis: kacis alanina girmek, sure dolmasi, gorulmeden 3 sn saklanmak ya da
// odadan cikmak. Yakalanma: dusman oyuncuya yetisir ya da gozu onunde saklanilir. Sonuc ChaseStatus; done/caught olaylari.
static void MagKitFire(const char* name) {
    if (!name || !name[0]) return;
    void (*fn)(void) = MagEventByName(name);
    if (fn)
        fn();
    else
        (void)ScriptEvent(name);
}
bool Chase(int enemy, int milliseconds) {
    int i = MagObjectIndex(enemy);
    if (i < 0 || !MagEnemyValid(i) || mag_enemies[i].life <= 0) return MagKitFail("CHASE: LIVING ENEMY REQUIRED");
    if (milliseconds < 0 || milliseconds > 3600000) return MagKitFail("CHASE: MILLISECONDS 0..3600000 (0: NO LIMIT)");
    f32 seconds = (f32)milliseconds / 1000.0f;
    mag_kit.chase_enemy = enemy;
    mag_kit.chase_status = 1;
    mag_kit.chase_left = seconds;
    mag_kit.chase_timed = seconds > 0;
    mag_kit.chase_hid = 0;
    mag_kit.chase_seen = false;
    mag_kit.chase_armed = false;
    mag_kit.chase_done[0] = mag_kit.chase_caught[0] = 0;
    return true;
}
int ChaseStatus(void) {
    return mag_kit.chase_status;
}
static void MagKitChaseEnd(int status) {
    mag_kit.chase_status = status;
    int i = MagObjectIndex(mag_kit.chase_enemy);
    if (i >= 0) mag_agents[i].memory = 0;
    MagKitFire(status == 3 ? mag_kit.chase_caught : mag_kit.chase_done);
}
// Oda kaydi: tetik alanina girilince bir kez baslar.
static bool MagKitChaseRecord(int enemy, int trigger, int escape, f32 seconds, const char* done, const char* caught) {
    int i = MagObjectIndex(enemy);
    if (i < 0 || !MagEnemyValid(i)) return MagKitFail("CHASE: ENEMY NAME REQUIRED");
    mag_kit.chase_armed = true;
    mag_kit.chase_enemy = enemy;
    mag_kit.chase_trigger = trigger;
    mag_kit.chase_escape = escape;
    mag_kit.chase_has_escape = escape != 0;
    mag_kit.chase_seconds = seconds;
    MagUTF8Copy(mag_kit.chase_done, sizeof(mag_kit.chase_done), done);
    MagUTF8Copy(mag_kit.chase_caught, sizeof(mag_kit.chase_caught), caught);
    return true;
}
// Oda degisti: saklanma biter; suren kovalama kacisla biter (olay calismaz, eski odanin kaydidir).
static void MagKitEnterRoom(int ordinal) {
    MagKitVisit(ordinal);
    mag_kit.hidden = false;
    mag_kit.chase_armed = false;
    if (mag_kit.chase_status == 1) mag_kit.chase_status = 2;
    mag_kit.chase_done[0] = mag_kit.chase_caught[0] = 0;
}
static void MagKitTick(f32 dt) {
    if (mag_kit.chase_armed && mag_kit.chase_status != 1 && Inside(mag_kit.chase_trigger)) {
        mag_kit.chase_armed = false;
        char done[48], caught[48];
        strcpy_s(done, sizeof(done), mag_kit.chase_done);
        strcpy_s(caught, sizeof(caught), mag_kit.chase_caught);
        if (Chase(mag_kit.chase_enemy, (int)(mag_kit.chase_seconds * 1000.0f + 0.5f))) {
            strcpy_s(mag_kit.chase_done, sizeof(done), done);
            strcpy_s(mag_kit.chase_caught, sizeof(caught), caught);
        }
    }
    if (mag_kit.chase_status != 1 || Talking() || MiniActive() || MagTransitioning()) return;
    int i = MagObjectIndex(mag_kit.chase_enemy);
    if (i < 0 || !MagEnemyValid(i) || mag_enemies[i].life <= 0 || mag_enemies[i].surrendered) {
        MagKitChaseEnd(2);
        return;
    } // dusman yok: kacis
    if (mag_kit.hidden) {
        if (mag_kit.chase_seen) {
            mag_kit.hidden = false;
            MagKitChaseEnd(3);
            return;
        }
        mag_kit.chase_hid += dt;
        if (mag_kit.chase_hid >= 3) {
            MagKitChaseEnd(2);
            return;
        }
    } else {
        mag_kit.chase_hid = 0;
        MagBehaviorAgent* a = &mag_agents[i];
        MagProp* p = &mag_props[i];
        if (!a->mode) {
            int phase = a->phase;
            MAG_CLEAR(*a);
            a->phase = phase;
            a->mode = a->state = BEHAVIOR_IDLE;
            a->home_x = p->x;
            a->home_y = p->y;
        }
        a->memory = 120;
        a->goal_x = mag_player.x;
        a->goal_y = mag_player.y + mag_player.height - p->d;
        f32 dx = p->x + p->w * 0.5f - (mag_player.x + mag_player.width * 0.5f),
            dy = p->y + p->d - (mag_player.y + mag_player.height), reach = 38 + mag_player.width * 0.5f;
        if (dx * dx + dy * dy <= reach * reach) {
            MagKitChaseEnd(3);
            return;
        }
    }
    if (mag_kit.chase_has_escape && Inside(mag_kit.chase_escape)) {
        MagKitChaseEnd(2);
        return;
    }
    if (mag_kit.chase_timed) {
        mag_kit.chase_left -= dt;
        if (mag_kit.chase_left <= 0) {
            mag_kit.chase_left = 0;
            MagKitChaseEnd(2);
        }
    }
}
// Kisa bildirim (window_hidden, window_chase, window_save): boyu yazidan; yazi kati size=, yeri, rengi ve resmi ayardan.
static void MagKitNotice(int id, int msg, const char* text) {
    const MagWindowLook* l = &mag_windows[id];
    const int font = MagFontCurrent(), base = id == MAG_WIN_CHASE ? 2 : 1;
    const f32 k = (f32)(l->size ? l->size : base), tw = (f32)TextMeasure(font, text) * k, th = (f32)MagFontLine(font) * k;
    f32 w = tw + 32, h = id == MAG_WIN_CHASE ? 44.0f : 36.0f;
    if (l->size && l->size != base) h = th + 20;
    f32 x = ((f32)mag_view_w - w) * 0.5f, y = id == MAG_WIN_CHASE ? 20 : (f32)mag_view_h - 28 - h;
    if (id == MAG_WIN_SAVE) { // sol alt; ipucu satiri aciksa onun ustunde
        f32 hx = 24, hy = (f32)mag_view_h - 56, hw = 1, hh = 36;
        const bool hint = mag_ui_hint[0] && !Talking() && MagWindowRect(MAG_WIN_HINT, &hx, &hy, &hw, &hh);
        x = 20, y = (f32)mag_view_h - 20 - h;
        if (hint && hy < y + h && hy + hh > y) y = hy - h - 8;
    }
    const f32 plain = h;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return;
    MagWindowPlate(id, x, y, w, h, id == MAG_WIN_CHASE ? 0x3A1416 : 0x101419);
    const f32 tx = x + (w - tw) * 0.5f, ty = y + (l->size && l->size != base ? 10 : 8) + (h - plain) * 0.5f;
    MagFontText(font, tx, ty, MagWindowInk(id, id == MAG_WIN_CHASE ? 0xF26B7A : 0xEBE9E3), text, k);
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
    MagUiHitAdd(4, msg, id, 0, tx, ty, tw, th);
}
// Kayit bildirimi: kayit ya da yukleme surerken ve bitince kisa sure. Ayni yazi baska yerde duruyorsa (Say) tekrarlanmaz.
static void MagSaveNoteDraw(void) {
    int msg = -1;
    if (SaveBusy() && (mag_save_op.mode == 1 || mag_save_op.mode == 2))
        msg = mag_save_op.mode == 1 ? MSG_SAVING : MSG_LOADING;
    else if (GetTickCount64() < mag_save_note.until)
        msg = mag_save_note.msg;
    if (msg < 0 || (msg == MSG_SAVED && !strcmp(mag_dialog, MagText(MSG_SAVED)))) return;
    MagKitNotice(MAG_WIN_SAVE, msg, MagText((MagMessage)msg));
}
static void MagKitDrawStatus(void) {
    MagSaveNoteDraw();
    if (mag_kit.hidden && !mag_kit.reading) MagKitNotice(MAG_WIN_HIDDEN, MSG_HIDDEN, MagText(MSG_HIDDEN));
    if (mag_kit.chase_status == 1) {
        char t[MAG_TEXT_CUSTOM_BYTES + 16];
        if (mag_kit.chase_timed)
            (void)snprintf(t, sizeof(t), MagText(MSG_CHASE_TIMED), (int)ceilf(mag_kit.chase_left));
        else
            strncpy_s(t, sizeof(t), MagText(MSG_CHASE), _TRUNCATE);
        MagKitNotice(MAG_WIN_CHASE, mag_kit.chase_timed ? MSG_CHASE_TIMED : MSG_CHASE, t);
    }
}
