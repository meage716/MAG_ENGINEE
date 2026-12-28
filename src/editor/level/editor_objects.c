// Seviye tasarimcisi: nesneler ve dunya (Asama 25.4b). Acik oda belgesi (ed.doc + ed.extras) uzerinde calisir; her islem
// tek Geri al adimidir (oda gecmisi) ve ekran islemi bitince belge kaydedilir (EdLvSave). Yerlestirilenler: nesne (prop),
// sablondan yaratik (spawn), alan, kapi, isik (kucuk alan + "light ad yaricap renk"), parcacik ("particles ad x y"),
// kamera bolgesi ("camera x y w h"). Odanin gorunumu: karanlik, vinyet, gren, piksel ("darkness", "look ..." kayitlari).
// Dunya: odalar "map X Y" kaydiyla haritada; surukle-birak yerini yazar; iki oda arasina kapi cifti baglanir.

// Acik oda belgesini istenen odaya getirir (oncekini kaydederek).
static bool EdLvRoom(int room) {
    if (room < 0 || room >= ed.project.count || ed.project.entries[room].type != MAG_CONTENT_ROOM) return EdFail("Bir oda seç.");
    if (ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) return true;
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (EdDirty() && !EdSave()) return false;
    return EdOpenRoom(room);
}
static bool EdLvSave(void) {
    return !ed.loaded || !EdDirty() || EdSave();
}

// --- Oda kayitlari: isik, parcacik, kamera bolgesi, gorunum ------------------------------------------------------------
enum { ED_REC_LIGHT, ED_REC_PARTICLES, ED_REC_CAMERA, ED_REC_SET_SCALE, ED_REC_PARTITION }; // partition: ic bolme duvari (25.4f)
typedef struct {
    int row, kind;
    char name[32], preset[16];
    int x, y, w, h, radius, time, zoom; // particles: time sn (0 yok); camera: zoom yuzde (0 yok)
    u32 color;
    f32 value;
    bool has_pos, carried; // particles: x y yazili; light: tasiyici alan (surukle alani tasir)
    short pts[14]; // partition: noktalar (x y ...), pts_n nokta; kutu x y w h ayak izlerinin siniri
    int pts_n, thick, height; // partition: kalinlik ve on yuz boyu (secim ve cizim)
    bool low; // partition: alcak duvar (atilinca gecilir)
} EdLvRecord;
#define ED_LV_RECORD_LIMIT 1024 // olcek kaydi nesne basina bir satir
static EdLvRecord ed_lv_records[ED_LV_RECORD_LIMIT];
static int ed_lv_record_count;
static const char* ed_lv_presets[] = {"dust", "rain", "snow", "embers", "smoke", "sparks", "debris", "fog"};
// ed.extras'taki isik/parcacik/kamera/olcek kayitlari (satir numarasi EdRewrite icin).
static void EdLvRecords(void) {
    ed_lv_record_count = 0;
    EdStructureRefresh();
    int row = 0;
    for (const char* p = ed.extras; *p; ++row) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        char line[256], copy[256], *w[ED_WORDS];
        if (n >= sizeof(line)) n = sizeof(line) - 1;
        memcpy(line, p, n);
        line[n] = 0;
        int count = EdWords(line, copy, sizeof(copy), w);
        EdLvRecord r = {row};
        bool ok = false;
        if (count >= 1 && !strcmp(w[0], "partition")) { // ic bolme duvari: noktalar ve ayak izlerinin kutusu
            MagPartition parts[8];
            int segs = MagPartitionParseText(line, parts, 8);
            MagWallLook look = EdWallLook();
            f32 t = MagPartitionThick(&look, EdWallsOn());
            if (segs > 0) {
                r.kind = ED_REC_PARTITION;
                r.low = parts[0].low;
                r.thick = (int)t;
                r.height = (int)(r.low ? MagPartitionLowHeight(MagPartitionHeight(&look)) : MagPartitionHeight(&look));
                r.pts[0] = (short)parts[0].x0, r.pts[1] = (short)parts[0].y0, r.pts_n = 1;
                f32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
                for (int k = 0; k < segs; ++k) {
                    if (r.pts_n < 7) r.pts[r.pts_n * 2] = (short)parts[k].x1, r.pts[r.pts_n * 2 + 1] = (short)parts[k].y1, ++r.pts_n;
                    f32 bx, by, bw, bh;
                    MagPartitionBox(&parts[k], t, &bx, &by, &bw, &bh);
                    x0 = fminf(x0, bx), y0 = fminf(y0, by), x1 = fmaxf(x1, bx + bw), y1 = fmaxf(y1, by + bh);
                }
                r.x = (int)x0, r.y = (int)y0, r.w = (int)(x1 - x0), r.h = (int)(y1 - y0);
                ok = true;
            }
        } else if (count == 4 && !strcmp(w[0], "light")) {
            r.kind = ED_REC_LIGHT;
            strcpy_s(r.name, 32, w[1]);
            r.radius = atoi(w[2]);
            r.color = (u32)strtoul(w[3], NULL, 16);
            int a = -1;
            for (int i = 0; i < ed_area_count; ++i)
                if (!strcmp(ed_areas[i].name, w[1])) a = i;
            r.x = r.y = -1;
            if (a >= 0) {
                r.x = ed_areas[a].x + ed_areas[a].w / 2;
                r.y = ed_areas[a].y + ed_areas[a].d / 2;
                r.carried = true;
            } else { // nesne ya da yaratik uzerinde (oyuncu: konumsuz)
                for (int i = 0; i < ed.doc.count; ++i)
                    if (!strcmp(ed.doc.props[i].name, w[1]))
                        r.x = ed.doc.props[i].x + ed.doc.props[i].w / 2, r.y = ed.doc.props[i].y + ed.doc.props[i].d / 2;
                for (int i = 0; i < ed_spawn_count; ++i)
                    if (!strcmp(ed_spawns[i].name, w[1])) {
                        bool enemy = ed_spawns[i].kind == 1; // dusman: ayak kutusunun ortasi (motor nesnenin ortasini alir)
                        r.x = ed_spawns[i].x + (enemy ? 15 : ed_spawns[i].w / 2);
                        r.y = ed_spawns[i].y + (enemy ? 36 : ed_spawns[i].d / 2);
                    }
            }
            ok = true;
        } else if (count >= 2 && !strcmp(w[0], "particles")) { // particles ad [x y] [time N]
            r.kind = ED_REC_PARTICLES;
            strcpy_s(r.preset, 16, w[1]);
            int k = 2;
            if (count >= 4 && strcmp(w[2], "time")) {
                r.x = atoi(w[2]);
                r.y = atoi(w[3]);
                r.has_pos = true;
                k = 4;
            } else
                r.x = ed.doc.width / 2, r.y = ed.doc.height / 2;
            if (k + 1 < count && !strcmp(w[k], "time")) r.time = atoi(w[k + 1]);
            ok = true;
        } else if ((count == 5 || (count == 7 && !strcmp(w[5], "zoom"))) && !strcmp(w[0], "camera")) {
            r.kind = ED_REC_CAMERA;
            r.x = atoi(w[1]);
            r.y = atoi(w[2]);
            r.w = atoi(w[3]);
            r.h = atoi(w[4]);
            r.zoom = count == 7 ? atoi(w[6]) : 0;
            ok = true;
        } else if (count == 4 && !strcmp(w[0], "set") && !strcmp(w[2], "scale")) {
            r.kind = ED_REC_SET_SCALE;
            strcpy_s(r.name, 32, w[1]);
            r.value = (f32)atof(w[3]);
            ok = true;
        }
        if (ok && ed_lv_record_count < ED_LV_RECORD_LIMIT) ed_lv_records[ed_lv_record_count++] = r;
        p = end ? end + 1 : p + n;
    }
}
static bool EdLvAppend(const char* line) {
    char next[ED_EXTRAS_BYTES];
    return EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, line, next, sizeof(next)) && EdCommitExtras(next);
}
static bool EdLvRemoveRow(int row) {
    char next[ED_EXTRAS_BYTES];
    return EdRewrite(ed.extras, row, NULL, NULL, NULL, NULL, NULL, next, sizeof(next)) && EdCommitExtras(next);
}
static int EdLvRoomWord(const char* record) { // "darkness 40" gibi tek kelimeli oda kaydinin satiri (-1 yok)
    int row = 0;
    size_t n = strlen(record);
    for (const char* p = ed.extras; *p; ++row) {
        if (!strncmp(p, record, n) && p[n] == ' ') return row;
        const char* end = strchr(p, '\n');
        if (!end) break;
        p = end + 1;
    }
    return -1;
}
// Oda kaydinin sayisal degeri ("darkness 40", "look vignette 30"); yoksa fallback.
static int EdLvRoomValue(const char* prefix, int fallback) {
    int row = EdLvRoomWord(prefix);
    if (row < 0) return fallback;
    const char* p = ed.extras;
    for (int k = 0; k < row; ++k) p = strchr(p, '\n') + 1;
    return atoi(p + strlen(prefix) + 1);
}
// Gorunum: karanlik 0..100, vinyet/gren 0..100, piksel 1..8. Varsayilana donunce kayit silinir.
static bool EdLvSetRoomValue(const char* prefix, int value, int fallback) {
    int row = EdLvRoomWord(prefix);
    char line[64];
    sprintf_s(line, sizeof(line), "%s %d", prefix, value);
    if (value == fallback) return row < 0 || EdLvRemoveRow(row);
    if (row < 0) return EdLvAppend(line);
    char next[ED_EXTRAS_BYTES];
    return EdRewrite(ed.extras, row, line, NULL, NULL, NULL, NULL, next, sizeof(next)) && EdCommitExtras(next);
}

// --- Yerlestirme ------------------------------------------------------------------------------------------------------------
static int EdLvSnap(int v, int grid) {
    return grid > 1 ? (int)floorf((f32)v / (f32)grid + 0.5f) * grid : v;
}
// Yeni nesne (prop) noktada.
static int EdLvPlaceProp(int x, int y) {
    if (!EdAdd(false)) return -1;
    int i = ed.doc.count - 1;
    MagLayout next = ed.doc;
    MagLayoutProp* p = &next.props[i];
    p->x = x - p->w / 2;
    p->y = y - p->d / 2;
    if (p->x < 0) p->x = 0;
    if (p->y < 0) p->y = 0;
    if (p->x + p->w > next.width) p->x = next.width - p->w;
    if (p->y + p->d > next.height) p->y = next.height - p->d;
    return EdCommit(&next) ? i : -1;
}
static bool EdLvNameUsed(const char* name) {
    bool used = EdNameTaken(name, -1);
    for (int i = 0; i < ed.doc.count; ++i) used |= !strcmp(ed.doc.props[i].name, name);
    for (int i = 0; i < ed_area_count; ++i) used |= !strcmp(ed_areas[i].name, name);
    return used;
}
static bool EdLvFreeName(const char* stem, char* out, size_t cap) {
    EdStructureRefresh();
    for (int k = 1; k < 1000; ++k) {
        sprintf_s(out, cap, "%s%d", stem, k);
        if (!EdLvNameUsed(out)) return true;
    }
    return false;
}
// Gorselden gelen nesne gorselin adini tasir: ilki "dolap", sonrakiler "dolap2", "dolap3" ...
static bool EdLvImageName(const char* stem, char* out, size_t cap) {
    EdStructureRefresh();
    for (int k = 1; k < 1000; ++k) {
        if (k == 1) sprintf_s(out, cap, "%s", stem);
        else sprintf_s(out, cap, "%s%d", stem, k);
        if (strcmp(out, "player") && !EdLvNameUsed(out)) return true;
    }
    return false;
}
static int EdLvPlaceArea(int x, int y, int w, int d) {
    char name[32];
    if (!EdLvFreeName("alan", name, sizeof(name))) return -1;
    int a = EdAddArea(name);
    if (a < 0) return -1;
    EdArea area = ed_areas[a];
    area.w = w;
    area.d = d;
    area.x = x - w / 2;
    area.y = y - d / 2;
    if (area.x < 0) area.x = 0;
    if (area.y < 0) area.y = 0;
    return EdSetArea(a, &area) ? a : -1;
}
// Cukur: alan + pit kaydi.
static int EdLvPlacePit(int x, int y, int w, int d) {
    char name[32], line[64];
    int a = EdLvFreeName("cukur", name, sizeof(name)) ? EdAddArea(name) : -1;
    if (a < 0) return -1;
    EdArea area = ed_areas[a];
    area.w = w, area.d = d;
    area.x = x - w / 2 < 0 ? 0 : x - w / 2, area.y = y - d / 2 < 0 ? 0 : y - d / 2;
    sprintf_s(line, sizeof(line), "pit %s", name);
    return EdSetArea(a, &area) && EdLvAppend(line) ? a : -1;
}
// Ayna ya da su: alan + mirror kaydi. Ayna duvarda durur (duvarin yuksekligi kadar), su zeminde.
static int EdLvPlaceMirror(int x, int y, bool water) {
    char name[32], line[64];
    const int w = water ? 192 : 64, d = water ? 96 : 48;
    int a = EdLvFreeName(water ? "su" : "ayna", name, sizeof(name)) ? EdAddArea(name) : -1;
    if (a < 0) return -1;
    EdArea area = ed_areas[a];
    area.w = w < ed.doc.width ? w : ed.doc.width, area.d = d < ed.doc.height ? d : ed.doc.height;
    area.x = x - w / 2 < 0 ? 0 : x - w / 2, area.y = y - d / 2 < 0 ? 0 : y - d / 2;
    if (area.x + area.w > ed.doc.width) area.x = ed.doc.width - area.w;
    if (area.y + area.d > ed.doc.height) area.y = ed.doc.height - area.d;
    sprintf_s(line, sizeof(line), water ? "mirror %s water" : "mirror %s", name);
    return EdSetArea(a, &area) && EdLvAppend(line) ? a : -1;
}
// Isik: noktada kucuk alan (isigin tasiyicisi) + light kaydi.
static bool EdLvPlaceLight(int x, int y, int radius, u32 color) {
    char name[32], line[96];
    if (!EdLvFreeName("isik", name, sizeof(name))) return false;
    int a = EdAddArea(name);
    if (a < 0) return false;
    EdArea area = ed_areas[a];
    area.w = area.d = 24;
    area.x = x - 12 < 0 ? 0 : x - 12;
    area.y = y - 12 < 0 ? 0 : y - 12;
    if (!EdSetArea(a, &area)) return false;
    sprintf_s(line, sizeof(line), "light %s %d %06X", name, radius, color & 0xFFFFFF);
    return EdLvAppend(line);
}
static bool EdLvPlaceParticles(const char* preset, int x, int y) {
    char line[96];
    sprintf_s(line, sizeof(line), "particles %s %d %d", preset, x, y);
    return EdLvAppend(line);
}
static bool EdLvPlaceCamera(int x, int y, int w, int h) {
    char line[96];
    sprintf_s(line, sizeof(line), "camera %d %d %d %d", x, y, w, h);
    return EdLvAppend(line);
}
// Ic bolme duvari (25.4f): noktalardan 'partition' kayitlari (kayit basina en cok 7 nokta; uzun cizgi bolunur, uclar ortak).
// Her parca yatay ya da dikey olmali; ayni nokta tekrar edilmez.
static bool EdLvAddPartition(const int (*pts)[2], int n, bool low) {
    if (n < 2) return EdFail("Duvar için en az iki nokta.");
    for (int k = 1; k < n; ++k)
        if ((pts[k][0] != pts[k - 1][0] && pts[k][1] != pts[k - 1][1]) || (pts[k][0] == pts[k - 1][0] && pts[k][1] == pts[k - 1][1]))
            return EdFail("Duvar parçaları yatay ya da dikey olmalı.");
    for (int start = 0; start < n - 1; start += 6) {
        int end = start + 6 < n - 1 ? start + 6 : n - 1, at;
        char line[256];
        at = sprintf_s(line, sizeof(line), "partition");
        for (int k = start; k <= end; ++k) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " %d %d", pts[k][0], pts[k][1]);
        if (low) strcat_s(line, sizeof(line), " low");
        if (!EdLvAppend(line)) return false;
    }
    return true;
}
// Bolme duvarinin k. noktasi (x, y)'ye gider; komsu parcalar yatay/dikey kalsin diye ayni ekseni paylasan noktalar da
// kayar. Sifir boylu parca cikarsa false (r degismez).
static bool EdPartitionMove(EdLvRecord* r, int k, int x, int y) {
    short pts[14];
    memcpy(pts, r->pts, sizeof(pts));
    if (k < 0 || k >= r->pts_n) return false;
    for (int d = -1; d <= 1; d += 2)
        for (int axis = 0; axis < 2; ++axis) // yatay parca y'yi, dikey parca x'i tasir
            for (int j = k; j + d >= 0 && j + d < r->pts_n && r->pts[(j + d) * 2 + axis] == r->pts[j * 2 + axis]; j += d)
                pts[(j + d) * 2 + axis] = (short)(axis ? y : x);
    pts[k * 2] = (short)x, pts[k * 2 + 1] = (short)y;
    for (int j = 0; j + 1 < r->pts_n; ++j)
        if (pts[j * 2] == pts[j * 2 + 2] && pts[j * 2 + 1] == pts[j * 2 + 3]) return false;
    memcpy(r->pts, pts, sizeof(pts));
    return true;
}
static bool EdLvSetRecord(int index, const EdLvRecord* r) {
    if (index < 0 || index >= ed_lv_record_count) return EdFail("Bir kayıt seç.");
    char line[128];
    if (r->kind == ED_REC_PARTICLES) {
        int at = r->has_pos ? sprintf_s(line, sizeof(line), "particles %s %d %d", r->preset, r->x, r->y)
                            : sprintf_s(line, sizeof(line), "particles %s", r->preset);
        if (r->time > 0) sprintf_s(line + at, sizeof(line) - (size_t)at, " time %d", r->time);
    } else if (r->kind == ED_REC_CAMERA) {
        int at = sprintf_s(line, sizeof(line), "camera %d %d %d %d", r->x, r->y, r->w < 32 ? 32 : r->w, r->h < 32 ? 32 : r->h);
        if (r->zoom && r->zoom != 100) sprintf_s(line + at, sizeof(line) - (size_t)at, " zoom %d", r->zoom);
    } else if (r->kind == ED_REC_LIGHT)
        sprintf_s(line, sizeof(line), "light %s %d %06X", r->name, r->radius, r->color & 0xFFFFFF);
    else if (r->kind == ED_REC_PARTITION) { // tasima: butun noktalar kutunun kaydigi kadar
        int dx = r->x - ed_lv_records[index].x, dy = r->y - ed_lv_records[index].y, at = sprintf_s(line, sizeof(line), "partition");
        for (int k = 0; k < r->pts_n; ++k)
            at += sprintf_s(line + at, sizeof(line) - (size_t)at, " %d %d", r->pts[k * 2] + dx, r->pts[k * 2 + 1] + dy);
        if (r->low) strcat_s(line, sizeof(line), " low");
    }
    else
        sprintf_s(line, sizeof(line), "set %s scale %g", r->name, (double)r->value);
    char next[ED_EXTRAS_BYTES];
    return EdRewrite(ed.extras, ed_lv_records[index].row, line, NULL, NULL, NULL, NULL, next, sizeof(next)) &&
           EdCommitExtras(next);
}
// Nesnenin cizim olcegi ("set ad scale X"); 1 olunca kayit silinir.
// Tuval her karede her nesne icin sorar: olcekler oda metni degismedikce yeniden okunmaz.
static f32 EdLvPropScale(const char* name) {
    static char text[ED_EXTRAS_BYTES];
    static bool ready;
    static int count;
    static struct {
        char name[32];
        f32 value;
    } rows[ED_LV_RECORD_LIMIT];
    if (!ready || strcmp(text, ed.extras)) {
        EdLvRecords();
        strcpy_s(text, sizeof(text), ed.extras);
        ready = true;
        count = 0;
        for (int i = 0; i < ed_lv_record_count; ++i)
            if (ed_lv_records[i].kind == ED_REC_SET_SCALE) {
                strcpy_s(rows[count].name, 32, ed_lv_records[i].name);
                rows[count++].value = ed_lv_records[i].value;
            }
    }
    for (int i = 0; i < count; ++i)
        if (!strcmp(rows[i].name, name)) return rows[i].value;
    return 1;
}
static bool EdLvSetPropScale(const char* name, f32 scale) {
    if (scale < 0.25f || scale > 8) return EdFail("Ölçek 0.25..8");
    for (int i = 0; i < ed.doc.count; ++i) // motor: olcekli kutu alt ortadan buyur ve duvarlarin icinde kalmali
        if (!strcmp(ed.doc.props[i].name, name)) {
            const MagLayoutProp* p = &ed.doc.props[i];
            f32 w = (f32)p->w * scale, d = (f32)p->d * scale, x = (f32)p->x + ((f32)p->w - w) * 0.5f,
                y = (f32)p->y + (f32)p->d - d;
            MagWallLook wl = EdWallLook();
            if (x < wl.side || y < wl.top || x + w > (f32)ed.doc.width - wl.side || y + d > (f32)ed.doc.height - wl.bottom)
                return EdFail("Bu ölçekte nesne odanın dışına taşar.");
        }
    EdLvRecords();
    int at = -1;
    for (int i = 0; i < ed_lv_record_count; ++i)
        if (ed_lv_records[i].kind == ED_REC_SET_SCALE && !strcmp(ed_lv_records[i].name, name)) at = i;
    char line[96];
    sprintf_s(line, sizeof(line), "set %s scale %g", name, (double)scale);
    if (fabsf(scale - 1) < 0.001f) return at < 0 || EdLvRemoveRow(ed_lv_records[at].row);
    if (at < 0) return EdLvAppend(line);
    EdLvRecord r = ed_lv_records[at];
    r.value = scale;
    return EdLvSetRecord(at, &r);
}
static bool EdLvResizeProp(int index, int w, int d) {
    if (index < 0 || index >= ed.doc.count) return EdFail("Bir nesne seç.");
    MagLayout next = ed.doc;
    MagLayoutProp* p = &next.props[index];
    p->w = w < 4 ? 4 : w;
    p->d = d < 2 ? 2 : d;
    if (p->x + p->w > next.width) p->w = next.width - p->x;
    if (p->y + p->d > next.height) p->d = next.height - p->y;
    return EdCommit(&next);
}

// --- Sablon alanlari: tip ve secenekler ----------------------------------------------------------------------------------
enum { ED_FIELD_NUMBER, ED_FIELD_CHOICE, ED_FIELD_REF, ED_FIELD_COLOR, ED_FIELD_TEXT };
typedef struct {
    const char* key;
    int type;
    const char* choices; // secenekler bosluklu; REF icin icerik turu
    int step;
} EdFieldType;
static const EdFieldType ed_field_types[] = {
    {"max_health", ED_FIELD_NUMBER, NULL, 10},  {"health", ED_FIELD_NUMBER, NULL, 10},
    {"damage", ED_FIELD_NUMBER, NULL, 1},       {"speed", ED_FIELD_NUMBER, NULL, 10},
    {"walk_speed", ED_FIELD_NUMBER, NULL, 10},  {"run_speed", ED_FIELD_NUMBER, NULL, 10},
    {"attack_delay", ED_FIELD_NUMBER, NULL, 1}, {"max_stamina", ED_FIELD_NUMBER, NULL, 10},
    {"scale", ED_FIELD_NUMBER, NULL, 1},        {"boss", ED_FIELD_CHOICE, "1 brute duelist hunter", 0},
    {"guard", ED_FIELD_NUMBER, NULL, 20},       {"follow", ED_FIELD_NUMBER, NULL, 20},
    {"patrol", ED_FIELD_TEXT, NULL, 0},         {"animation", ED_FIELD_REF, "animation", 0},
    {"sprite", ED_FIELD_REF, "image", 0},       {"color", ED_FIELD_COLOR, NULL, 0},
    {"weapon", ED_FIELD_NUMBER, NULL, 1},       {"size", ED_FIELD_TEXT, NULL, 0},
    {"jump", ED_FIELD_NUMBER, NULL, 20},        {"low", ED_FIELD_CHOICE, "1", 0},
    {"attack_range", ED_FIELD_NUMBER, NULL, 10}, {"surrender", ED_FIELD_CHOICE, "1", 0},
    {"present", ED_FIELD_CHOICE, "0 1", 0},     {"reflection", ED_FIELD_CHOICE, "0 1", 0},
    {"palette", ED_FIELD_NUMBER, NULL, 1},      {"companion", ED_FIELD_CHOICE, "0 1 2", 0},
};
static const EdFieldType* EdFieldTypeOf(const char* key) {
    for (size_t i = 0; i < sizeof(ed_field_types) / sizeof(ed_field_types[0]); ++i)
        if (!strcmp(ed_field_types[i].key, key)) return &ed_field_types[i];
    return NULL;
}
// Alan degerinin bir sonraki secenegi (dir +1/-1): sayi adim kadar, secim listede, basvuru projedeki ayni turden sonraki.
static bool EdFieldNext(const char* key, const char* value, int dir, char* out, size_t cap) {
    const EdFieldType* t = EdFieldTypeOf(key);
    if (!t) return false;
    if (t->type == ED_FIELD_NUMBER) {
        double v = atof(value);
        double step = t->step;
        if (!strcmp(key, "scale")) step = 0.25;
        v += dir * step;
        if (v < 0) v = 0;
        sprintf_s(out, cap, "%g", v);
        return true;
    }
    if (t->type == ED_FIELD_CHOICE) {
        char list[128], *words[16], *context = NULL;
        int n = 0, at = -1;
        strcpy_s(list, sizeof(list), t->choices);
        for (char* w = strtok_s(list, " ", &context); w && n < 16; w = strtok_s(NULL, " ", &context)) words[n++] = w;
        for (int i = 0; i < n; ++i)
            if (!strcmp(words[i], value)) at = i;
        at = at < 0 ? 0 : (at + dir + n) % n;
        strcpy_s(out, cap, words[at]);
        return true;
    }
    if (t->type == ED_FIELD_REF) {
        MagContentType type = !strcmp(t->choices, "animation") ? MAG_CONTENT_ANIMATION : MAG_CONTENT_IMAGE;
        int list[256], n = 0, at = -1;
        for (int i = 0; i < ed.project.count && n < 256; ++i)
            if (ed.project.entries[i].type == type) {
                char ref[80];
                sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[i].id);
                if (!strcmp(ref, value)) at = n;
                list[n++] = i;
            }
        if (!n) return false;
        at = at < 0 ? 0 : (at + dir + n) % n;
        sprintf_s(out, cap, "@%s", ed.project.entries[list[at]].id);
        return true;
    }
    if (t->type == ED_FIELD_COLOR) {
        static const char* palette[] = {"D9E2EF", "E06C75", "98C379", "61AFEF", "E5C07B", "C678DD", "56B6C2", "ABB2BF"};
        int at = -1;
        for (int i = 0; i < 8; ++i)
            if (!_stricmp(palette[i], value)) at = i;
        at = at < 0 ? 0 : (at + dir + 8) % 8;
        strcpy_s(out, cap, palette[at]);
        return true;
    }
    return false;
}

// --- Dunya ---------------------------------------------------------------------------------------------------------------
typedef struct {
    int asset, x, y; // haritadaki hucre
    bool placed; // "map" kaydi var
    int width, height;
    int floor; // haritanin kati (map X Y KAT); 0 en alt
    int doors[16], door_count; // kapinin hedefi (oda icerigi)
    int base; // oteki yuzse asil oda, degilse -1 (Eksikler 16)
    char region[32];
} EdWorldRoom;
enum { ED_WORLD_ROOMS = 256 };
static EdWorldRoom ed_world[ED_WORLD_ROOMS];
static int ed_world_count;
static bool EdRoomText(int room, char* text, size_t cap) {
    if (ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) { // acik belge: kaydedilmemis hali
        return EdSerialize(&ed.doc, text, cap); // ed.extras icinde (eskiden bir kez daha eklenir, her kayit iki kez sayilirdi)
    }
    return EdRoomRead(room, text, cap);
}
// Odalar ve yerleri: "map X Y" yoksa sirayla bos hucreye.
static void EdWorldRefresh(void) {
    static char text[ED_TEXT_BYTES], extras[ED_EXTRAS_BYTES];
    static unsigned revision; // Dunya ekrani her karede sorar: dosyalar yalniz degisince okunur
    static wchar_t root[1024];
    static int entries = -1;
    if (revision == ed_revision && entries == ed.project.count && !wcscmp(root, mag_editor_root) && !strcmp(extras, ed.loaded ? ed.extras : "")) return;
    revision = ed_revision, entries = ed.project.count;
    wcscpy_s(root, 1024, mag_editor_root);
    strcpy_s(extras, sizeof(extras), ed.loaded ? ed.extras : "");
    ed_world_count = 0;
    for (int i = 0; i < ed.project.count && ed_world_count < ED_WORLD_ROOMS; ++i) {
        if (ed.project.entries[i].type != MAG_CONTENT_ROOM) continue;
        EdWorldRoom* r = &ed_world[ed_world_count++];
        memset(r, 0, sizeof(*r));
        r->asset = i;
        char base[96];
        r->base = -1;
        if (EdRoomMirror(i, base, sizeof(base), NULL)) {
            char ref[100];
            sprintf_s(ref, sizeof(ref), "@%s", base);
            r->base = EdFindAsset(ref);
        }
        if (!EdRoomText(i, text, sizeof(text))) continue;
        for (char* p = text; *p;) {
            char* end = strchr(p, '\n');
            if (end) *end = 0;
            int a, b, c, d;
            char target[96];
            const int map = sscanf_s(p, "map %d %d %d", &a, &b, &c);
            if (map >= 2) {
                r->x = a;
                r->y = b;
                r->floor = map == 3 && c > 0 ? c : 0;
                r->placed = true;
            } else if (sscanf_s(p, "room %d %d", &c, &d) == 2) {
                r->width = c;
                r->height = d;
            } else if (sscanf_s(p, "region %31s", r->region, (unsigned)sizeof(r->region)) == 1) {
            } else if (sscanf_s(p, "door %*s %*d %95s", target, (unsigned)sizeof(target)) == 1 && r->door_count < 16) {
                int t = EdFindAsset(target);
                if (t >= 0) r->doors[r->door_count++] = t;
            }
            if (!end) break;
            p = end + 1;
        }
    }
    for (int i = 0; i < ed_world_count; ++i) { // yeri olmayanlar: bos ilk hucre
        if (ed_world[i].placed) continue;
        for (int k = 0;; ++k) {
            int x = k % 6, y = k / 6;
            bool used = false;
            for (int j = 0; j < ed_world_count; ++j)
                if (j != i && (ed_world[j].placed || j < i) && ed_world[j].floor == ed_world[i].floor && ed_world[j].x == x && ed_world[j].y == y) used = true;
            if (!used) {
                ed_world[i].x = x;
                ed_world[i].y = y;
                break;
            }
        }
    }
}
// Odanin metnine kayit satiri ekler ya da ayni onekli satiri degistirir (acik belgede extras uzerinden).
static bool EdRoomRecord(int room, const char* prefix, const char* line) {
    if (ed.loaded && !strcmp(ed.file, ed.project.entries[room].file)) {
        int row = EdLvRoomWord(prefix);
        char next[ED_EXTRAS_BYTES];
        if (row >= 0)
            return EdRewrite(ed.extras, row, line, NULL, NULL, NULL, NULL, next, sizeof(next)) && EdCommitExtras(next) &&
                   EdLvSave();
        return EdLvAppend(line) && EdLvSave();
    }
    static char text[ED_TEXT_BYTES], next[(ED_TEXT_BYTES + 256)];
    if (!EdRoomRead(room, text, sizeof(text)))
        return EdFail("Oda okunamadı.");
    size_t at = 0, n = strlen(prefix);
    bool replaced = false;
    next[0] = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        bool match = prefix[0] && len > n && !strncmp(p, prefix, n) && p[n] == ' ' && !replaced;
        if (match) {
            at += (size_t)sprintf_s(next + at, sizeof(next) - at, "%s\n", line);
            replaced = true;
        } else if (at + len + 2 < sizeof(next)) {
            memcpy(next + at, p, len);
            at += len;
            next[at++] = '\n';
            next[at] = 0;
        }
        p = end ? end + 1 : p + len;
    }
    if (!replaced) sprintf_s(next + at, sizeof(next) - at, "%s\n", line);
    return EdRoomStore(room, next) || EdFail("Oda yazılamadı.");
}
// Haritadaki yer; floor < 0: odanin kati oldugu gibi kalir.
static bool EdWorldPut(int room, int x, int y, int floor) {
    char line[64];
    if (floor < 0) {
        static char text[ED_TEXT_BYTES];
        floor = 0;
        if (EdRoomText(room, text, sizeof(text)))
            for (const char* p = text; p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
                int a, b, c;
                if (sscanf_s(p, "map %d %d %d", &a, &b, &c) == 3) floor = c;
            }
    }
    if (floor > 15) return EdFail("En çok 16 kat.");
    sprintf_s(line, sizeof(line), floor ? "map %d %d %d" : "map %d %d", x, y, floor);
    return EdRoomRecord(room, "map", line);
}
static bool EdWorldMove(int room, int x, int y) {
    return EdWorldPut(room, x, y, -1);
}
// Odanin bolgesi (project.mag region); NULL: bolgesiz.
static bool EdRoomRegion(int room, const char* name) {
    char line[48];
    if (ed.loaded && ed.asset == room) return EdLvSetRoomText("region", name) && EdLvSave();
    if (name) {
        sprintf_s(line, sizeof(line), "region %s", name);
        return EdRoomRecord(room, "region", line);
    }
    char* text = malloc(ED_TEXT_BYTES);
    bool ok = text && EdRoomRead(room, text, ED_TEXT_BYTES);
    char* p = ok ? strstr(text, "\nregion ") : NULL;
    if (p) {
        const char* end = strchr(p + 1, '\n');
        memmove(p, end ? end : p + strlen(p), (end ? strlen(end) : 0) + 1);
        ok = EdRoomStore(room, text);
    }
    free(text);
    return ok || EdFail("Oda yazılamadı.");
}
// Oteki yuz haritada: asil odanin hucresi, oteki yuzlerin katinda (ilkinde en ustte yeni kat). Hucre doluysa sagdaki ilk bos yer.
static int EdOtherSidePlace(int twin) { // donus: kat, -1 olmadi
    EdWorldRefresh();
    int me = -1, at = -1, top = 0, floor = -1;
    for (int i = 0; i < ed_world_count; ++i) {
        if (ed_world[i].asset == twin) me = i;
        if (ed_world[i].asset != twin && ed_world[i].floor > top) top = ed_world[i].floor;
        if (ed_world[i].asset != twin && ed_world[i].base >= 0 && floor < 0) floor = ed_world[i].floor;
    }
    for (int i = 0; me >= 0 && i < ed_world_count; ++i)
        if (ed_world[i].asset == ed_world[me].base) at = i;
    if (at < 0) return EdFail("Bu oda bir öteki yüz değil."), -1;
    if (floor < 0 || floor == ed_world[at].floor) floor = top < 15 ? top + 1 : top;
    int x = ed_world[at].x;
    const int y = ed_world[at].y;
    for (int i = 0; i < ed_world_count; ++i)
        if (i != me && ed_world[i].floor == floor && ed_world[i].x == x && ed_world[i].y == y) ++x, i = -1;
    return EdWorldPut(twin, x, y, floor) ? floor : -1;
}
// Iki odayi kapi cifti ile baglar: B, A'nin saginda/solunda/altinda/ustunde (haritadaki yere gore). Duvar yoksa eklenir.
static bool EdWorldConnect(int a, int b) {
    if (a == b) return EdFail("Aynı oda.");
    EdWorldRefresh();
    const EdWorldRoom *ra = NULL, *rb = NULL;
    for (int i = 0; i < ed_world_count; ++i) {
        if (ed_world[i].asset == a) ra = &ed_world[i];
        if (ed_world[i].asset == b) rb = &ed_world[i];
    }
    if (!ra || !rb) return EdFail("İki oda seç.");
    for (int k = 0; k < ra->door_count; ++k)
        if (ra->doors[k] == b) return EdFail("Bu odalar zaten bağlı.");
    int dx = rb->x - ra->x, dy = rb->y - ra->y;
    int side_a = abs(dx) >= abs(dy) ? (dx >= 0 ? 1 : 0) : (dy >= 0 ? 3 : 2), side_b = side_a ^ 1; // left 0 right 1 top 2 bottom 3
    char line[160];
    for (int k = 0; k < 2; ++k) {
        const EdWorldRoom* r = k ? rb : ra;
        int side = k ? side_b : side_a, other = k ? a : b;
        int edge = side < 2 ? r->height : r->width, offset = edge / 2;
        if (edge < 2 * ED_WALL + ED_DOOR_SPAN) return EdFail("Oda kapı için çok küçük.");
        // Ayni kenardaki baska kapilardan uzak dur.
        static char text[ED_TEXT_BYTES];
        if (EdRoomText(r->asset, text, sizeof(text)))
            for (int tries = 0; tries < 6; ++tries) {
                char needle[32];
                sprintf_s(needle, sizeof(needle), "door %s %d ", ed_sides[side], offset);
                if (!strstr(text, needle)) break;
                offset += ED_DOOR_SPAN + 16;
                if (offset + ED_DOOR_SPAN / 2 > edge - ED_WALL) offset = ED_WALL + ED_DOOR_SPAN / 2 + tries * 8;
            }
        if (!strstr(text, "\nwalls") && strncmp(text, "walls", 5) && !EdRoomRecord(r->asset, "walls", "walls")) return false;
        sprintf_s(line, sizeof(line), "door %s %d @%s", ed_sides[side], offset, ed.project.entries[other].id);
        if (!EdRoomRecord(r->asset, "", line)) return false;
    }
    return true;
}
// Yeni oda: dunyada bos hucreye.
static int EdWorldNewRoom(const char* name, int x, int y) {
    if (EdDirty() && !EdSave()) return -1;
    int room = EdNewContent(MAG_CONTENT_ROOM, name);
    if (room < 0) return -1;
    return EdWorldMove(room, x, y) ? EdFindAsset(ed.project.entries[room].file) : -1;
}
