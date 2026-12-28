// Katman pozlama (28.4, kullanici istegi 3 Aralik): katmanli bir dosyanin (Aseprite) ya da ayri PNG'lerin katmanlari klibin bir
// yonunde kare kare ELLE yerlestirilir: tam piksel tasima, aynalama, gizleme, katmanin baska cizimini secme. Ara poz yok,
// dondurme yok: editor hicbir seyi kendisi belirlemez. Sonuc sayfanin hucrelerine basilir; .animag normal kare sayfasidir.
//
// Kaynak projede kalir: .editor/poses/<anim>/<klip>_<yon>.pose (metin: katmanlar ve kare kare pozlar) ve ayni adli .png
// (katman cizimleri, hucre izgarasi). Kareler sonradan yeniden duzenlenir; kare islemleri (editor_anim_frames.c) ve
// Aseprite'tan yeniden alma pozlari da tasir.
enum { ED_POSE_LAYERS = 32, ED_POSE_CELLS = 1024 };
typedef struct {
    short x, y; // kaydirma, piksel
    unsigned char cel; // katmanin hangi cizimi
    bool flip, hide;
} EdPose;
typedef struct {
    char name[48];
    int first, cels; // cizimlerin ilk hucresi ve sayisi
    bool off; // goz kapali: hicbir karede yok
} EdPoseLayer;
typedef struct {
    bool open;
    char anim[64], clip[24];
    int dir, frames, w, h, count; // count: katman; alttan uste
    EdPoseLayer layer[ED_POSE_LAYERS];
    EdPose pose[64][ED_POSE_LAYERS];
    u32* cells; // hucreler art arda, w * h
    int cell_count;
    short box[ED_POSE_CELLS][4]; // hucredeki cizimin siniri (x0 y0 x1 y1; bos: x1 = 0)
    FILETIME png_time;
} EdPoseSet;
static EdPoseSet ed_pose; // studyoda acik olan
static unsigned ed_pose_revision;
static const u32* ed_pose_shown; // hangi bellek gorselinin hucrelerine yazildi
static bool ed_pose_dirty; // bellekte gorunuyor, PNG'ye henuz basilmadi
static int ed_pose_auto = 8 * 1024 * 1024; // bu kadar pikselden kucuk sayfa her islemde hemen basilir; buyukte Kaydet'te

static const char* EdPoseDirWord(int dir) {
    return dir < 0 || dir > 7 ? "down" : mag_direction8_names[dir];
}
static bool EdPosePath(const char* anim_id, const char* clip, int dir, const char* ext, wchar_t* path) {
    char relative[200];
    snprintf(relative, sizeof(relative), ".editor/poses/%s/%s_%s.%s", anim_id, clip, EdPoseDirWord(dir), ext);
    return MagEditorAssetPath(relative, path, 1024);
}
static void EdPoseFree(EdPoseSet* p) {
    free(p->cells);
    memset(p, 0, sizeof(*p));
}
static void EdPoseBox(EdPoseSet* p, int cell) {
    const u32* px = p->cells + (size_t)cell * p->w * p->h;
    short* b = p->box[cell];
    b[0] = b[1] = 32000, b[2] = b[3] = 0;
    for (int y = 0; y < p->h; ++y)
        for (int x = 0; x < p->w; ++x)
            if (px[(size_t)y * p->w + x] >> 24) {
                if (x < b[0]) b[0] = (short)x;
                if (y < b[1]) b[1] = (short)y;
                if (x >= b[2]) b[2] = (short)(x + 1);
                if (y >= b[3]) b[3] = (short)(y + 1);
            }
}
static int EdPoseCel(const EdPoseSet* p, int frame, int layer) { // o karede gorunen hucre
    const EdPoseLayer* l = &p->layer[layer];
    int cel = p->pose[frame][layer].cel;
    return l->first + (cel < l->cels ? cel : l->cels - 1);
}
// Bir katmanin karedeki pikseli (hucre koordinati); disarisi 0.
static u32 EdPosePixel(const EdPoseSet* p, int frame, int layer, int x, int y) {
    const EdPose* o = &p->pose[frame][layer];
    int cell = EdPoseCel(p, frame, layer), sx = x - o->x, sy = y - o->y;
    const short* b = p->box[cell];
    if (sx < b[0] || sx >= b[2] || sy < b[1] || sy >= b[3]) return 0;
    if (o->flip) sx = b[0] + b[2] - 1 - sx; // kendi yerinde aynalanir
    return p->cells[((size_t)cell * p->h + sy) * p->w + sx];
}
static void EdPoseCompose(const EdPoseSet* p, int frame, u32* out) {
    memset(out, 0, (size_t)p->w * p->h * 4);
    for (int l = 0; l < p->count; ++l) {
        const EdPose* o = &p->pose[frame][l];
        if (p->layer[l].off || o->hide) continue;
        const short* b = p->box[EdPoseCel(p, frame, l)];
        for (int y = b[1] + o->y; y < b[3] + o->y; ++y)
            for (int x = b[0] + o->x; x < b[2] + o->x; ++x) {
                if (x < 0 || y < 0 || x >= p->w || y >= p->h) continue;
                u32 c = EdPosePixel(p, frame, l, x, y);
                if (c >> 24) AseBlend(&out[(size_t)y * p->w + x], c, 255);
            }
    }
}
// Karede en ustteki katman (fare); yoksa -1.
static int EdPoseHit(const EdPoseSet* p, int frame, int x, int y) {
    for (int l = p->count - 1; l >= 0; --l)
        if (!p->layer[l].off && !p->pose[frame][l].hide && EdPosePixel(p, frame, l, x, y) >> 24) return l;
    return -1;
}

// ---- dosya ----
static bool EdPoseSave(EdPoseSet* p, bool pictures) {
    static char text[131072];
    wchar_t path[1024], png[1024], temp[1100];
    size_t at = 0;
    if (!EdPosePath(p->anim, p->clip, p->dir, "pose", path) || !EdPosePath(p->anim, p->clip, p->dir, "png", png))
        return EdFail("Geçersiz dosya yolu.");
    EdMakeDirs(path);
    int cols = 8192 / p->w;
    if (cols > p->cell_count) cols = p->cell_count;
    if (cols < 1) cols = 1;
    int rows = p->cell_count ? (p->cell_count + cols - 1) / cols : 1;
    if (rows * p->h > 8192) return EdFail("Katman çizimleri çok büyük; bir katmanı sil.");
    bool ok = AseAppend(text, sizeof(text), &at, "MAG_POSE 1\n# layer <ilk hücre> <çizim sayısı> <on|off> <ad>; pose <kare> <katman> <x> <y> <çizim> [flip] [hide]\ncell %d %d\nframes %d\ncells %d %d\n",
                        p->w, p->h, p->frames, p->cell_count, cols);
    for (int l = 0; l < p->count && ok; ++l)
        ok = AseAppend(text, sizeof(text), &at, "layer %d %d %s %s\n", p->layer[l].first, p->layer[l].cels, p->layer[l].off ? "off" : "on", p->layer[l].name);
    for (int f = 0; f < p->frames && ok; ++f)
        for (int l = 0; l < p->count && ok; ++l) {
            const EdPose* o = &p->pose[f][l];
            if (!o->x && !o->y && !o->cel && !o->flip && !o->hide) continue;
            ok = AseAppend(text, sizeof(text), &at, "pose %d %d %d %d %d%s%s\n", f, l, o->x, o->y, o->cel, o->flip ? " flip" : "", o->hide ? " hide" : "");
        }
    if (!ok) return EdFail("Poz dosyası çok uzun.");
    if (pictures && p->cell_count) {
        int w = cols * p->w, h = rows * p->h;
        u32* sheet = calloc((size_t)w * h, 4);
        if (!sheet) return EdFail("Bellek yetmedi.");
        for (int c = 0; c < p->cell_count; ++c)
            EdCellCopy(p->cells + (size_t)c * p->w * p->h, p->w, 0, 0, sheet, w, c % cols * p->w, c / cols * p->h, p->w, p->h);
        swprintf_s(temp, 1100, L"%ls.tmp", png);
        EdJournalTouch(png);
        ok = AseSavePng(temp, sheet, w, h) && EdReplaceFile(temp, png);
        free(sheet);
        if (!ok) return DeleteFileW(temp), EdFail("Katman görseli yazılamadı.");
    }
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (GetFileAttributesExW(png, GetFileExInfoStandard, &info)) p->png_time = info.ftLastWriteTime;
    return EdWriteText(path, text) || EdFail("Poz dosyası yazılamadı.");
}
// frames: klibin simdiki kare sayisi (dosyadakinden farkliysa pozlar son pozla uzar ya da kesilir).
static bool EdPoseLoad(EdPoseSet* p, const char* anim_id, const char* clip, int dir, int w, int h, int frames) {
    static char text[131072];
    wchar_t path[1024], png[1024];
    if (!EdPosePath(anim_id, clip, dir, "pose", path) || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES || !EdRead(path, text, sizeof(text))) return false;
    EdPosePath(anim_id, clip, dir, "png", png);
    WIN32_FILE_ATTRIBUTE_DATA info = {0};
    GetFileAttributesExW(png, GetFileExInfoStandard, &info);
    bool keep = p->open && p->cells && !strcmp(p->anim, anim_id) && !strcmp(p->clip, clip) && p->dir == dir && !CompareFileTime(&info.ftLastWriteTime, &p->png_time);
    u32* cells = keep ? p->cells : NULL;
    int old_count = p->cell_count;
    if (!keep) free(p->cells);
    static EdPoseSet next;
    memset(&next, 0, sizeof(next));
    if (keep) memcpy(next.box, p->box, sizeof(next.box));
    next.png_time = info.ftLastWriteTime;
    strcpy_s(next.anim, sizeof(next.anim), anim_id);
    strcpy_s(next.clip, sizeof(next.clip), clip);
    next.dir = dir;
    int cols = 1, file_frames = 0;
    for (const char* q = text; *q;) {
        const char* end = strchr(q, '\n');
        if (!end) end = q + strlen(q);
        char line[256];
        snprintf(line, sizeof(line), "%.*s", (int)(end - q), q);
        q = *end ? end + 1 : end;
        for (char* c = line; *c; ++c)
            if (*c == '\r') *c = 0;
        int a, b, v[5], at = 0;
        char word[8];
        if (sscanf_s(line, "cell %d %d", &a, &b) == 2) next.w = a, next.h = b;
        else if (sscanf_s(line, "frames %d", &a) == 1) file_frames = a < 1 ? 1 : a > 64 ? 64 : a;
        else if (sscanf_s(line, "cells %d %d", &a, &b) == 2) next.cell_count = a, cols = b < 1 ? 1 : b;
        else if (sscanf_s(line, "layer %d %d %7s %n", &a, &b, word, (unsigned)sizeof(word), &at) == 3 && next.count < ED_POSE_LAYERS) {
            EdPoseLayer* l = &next.layer[next.count++];
            l->first = a, l->cels = b, l->off = !strcmp(word, "off");
            strncpy_s(l->name, sizeof(l->name), at ? line + at : "", _TRUNCATE);
        } else if (sscanf_s(line, "pose %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4]) == 5 && v[0] >= 0 && v[0] < 64 && v[1] >= 0 && v[1] < ED_POSE_LAYERS)
            next.pose[v[0]][v[1]] = (EdPose){(short)v[2], (short)v[3], (unsigned char)v[4], strstr(line, " flip") != NULL, strstr(line, " hide") != NULL};
    }
    bool ok = next.w == w && next.h == h && next.cell_count >= 0 && next.cell_count <= ED_POSE_CELLS && file_frames;
    for (int l = 0; l < next.count; ++l) ok = ok && next.layer[l].first >= 0 && next.layer[l].cels >= 1 && next.layer[l].first + next.layer[l].cels <= next.cell_count;
    if (ok && !(keep && old_count == next.cell_count)) {
        if (keep) free(cells), cells = NULL;
        MagImage im = {0};
        ok = !next.cell_count || (EdLoadPng(png, &im) && cols * w <= im.width && (next.cell_count + cols - 1) / cols * h <= im.height);
        next.cells = ok ? calloc((size_t)w * h * (size_t)(next.cell_count ? next.cell_count : 1), 4) : NULL;
        ok = next.cells != NULL;
        for (int c = 0; c < next.cell_count && ok; ++c) {
            EdCellCopy(im.pixels, im.width, c % cols * w, c / cols * h, next.cells + (size_t)c * w * h, w, 0, 0, w, h);
            EdPoseBox(&next, c);
        }
        free(im.pixels);
    } else if (ok)
        next.cells = cells;
    else if (keep)
        free(cells);
    if (!ok) {
        free(next.cells);
        memset(p, 0, sizeof(*p));
        return EdFail("Katman pozları okunamadı (kare boyu değişmiş olabilir).");
    }
    next.frames = frames < 1 ? 1 : frames > 64 ? 64 : frames;
    for (int f = file_frames; f < next.frames; ++f) memcpy(next.pose[f], next.pose[file_frames - 1], sizeof(next.pose[f]));
    next.open = true;
    *p = next;
    return true;
}
static void EdPoseClose(void) {
    EdPoseFree(&ed_pose);
    ed_pose_shown = NULL;
    ed_pose_dirty = false;
}

// ---- sayfa ----
// Acik pozlari bellekteki sayfa gorseline yazar (sahne, zaman seridi ve canli onizleme hemen gosterir). Donus: fark var miydi.
static bool EdPoseWrite(const EdPoseSet* p, const MagAnimClip* clip, u32* sheet, int sheet_w, int sheet_h, int only) { // only -1: butun kareler
    u32* cell = malloc((size_t)p->w * p->h * 4);
    bool changed = false;
    for (int f = 0; f < p->frames && f < clip->count && cell; ++f) {
        if (only >= 0 && f != only) continue;
        int x0 = (clip->column + f) * p->w, y0 = (clip->row + p->dir) * p->h;
        if (x0 + p->w > sheet_w || y0 + p->h > sheet_h) break;
        EdPoseCompose(p, f, cell);
        for (int y = 0; y < p->h; ++y) {
            u32* to = sheet + (size_t)(y0 + y) * sheet_w + x0;
            if (memcmp(to, cell + (size_t)y * p->w, (size_t)p->w * 4)) memcpy(to, cell + (size_t)y * p->w, (size_t)p->w * 4), changed = true;
        }
    }
    free(cell);
    return changed;
}
static void EdPoseShow(const MagAnimClip* clip, const char* sheet_ref, int only) {
    const MagImage* im = MagImageAt(MagLoadImage(sheet_ref));
    if (!ed_pose.open || !im) return;
    if (im->pixels != ed_pose_shown) ed_pose_dirty = false; // dosyadan taze
    ed_pose_shown = im->pixels;
    if (EdPoseWrite(&ed_pose, clip, im->pixels, im->width, im->height, only)) ed_pose_dirty = true;
}
static bool EdPoseBake(void) { // acik klibin yonunu PNG'ye basar
    if (!ed_pose.open) return true;
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", ed_pose.anim);
    int anim = EdFindAsset(ref);
    EdSheet s;
    if (anim < 0 || !EdSheetLoad(anim, &s)) return ed.error[0] ? false : EdFail("Animasyon bulunamadı.");
    int c = MagAnimClipByName(&ed_sheet_set, ed_pose.clip);
    bool ok = c >= 0 || EdFail("Klip bulunamadı.");
    if (ok) {
        const MagAnimClip clip = *EdCheckClip(&ed_sheet_set, c);
        EdPoseWrite(&ed_pose, &clip, s.px, s.w, s.h, -1);
        ok = EdSheetStore(&s);
        const MagImage* im = MagImageAt(s.image);
        if (ok) ed_pose_shown = im ? im->pixels : NULL, ed_pose_dirty = false, ed_pose_revision = ed_revision;
    }
    EdSheetFree(&s);
    return ok;
}
// Ekrandan cikarken, Kaydet'te, oynatirken: bekleyen kareler basilir.
static bool EdPoseFlush(void) {
    return !ed_pose.open || !ed_pose_dirty || EdPoseBake();
}
// Klip ve yon icin poz dosyasini acar (yoksa kapatir). dir: sayfadaki satir. Her karede cagrilir; dosya degismediyse ucuz.
static bool EdPoseOpen(int anim, const MagAnimSet* set, int c, int dir, const char* sheet_ref) {
    const char *id = ed.project.entries[anim].id, *clip = EdCheckClipName(set, c);
    const MagAnimClip* k = EdCheckClip(set, c);
    bool same = ed_pose.open && !strcmp(ed_pose.anim, id) && !strcmp(ed_pose.clip, clip) && ed_pose.dir == dir;
    static char closed[128];
    char key[128];
    snprintf(key, sizeof(key), "%s/%s/%d/%u", id, clip, dir, ed_revision);
    if (same && ed_pose_revision == ed_revision) {
        const MagImage* im = MagImageAt(MagLoadImage(sheet_ref));
        if (im && im->pixels != ed_pose_shown) EdPoseShow(k, sheet_ref, -1); // gorsel yeniden yuklendi
        return true;
    }
    if (!same && !strcmp(key, closed)) return false;
    if (ed_pose.open && !same) EdPoseFlush(), snprintf(key, sizeof(key), "%s/%s/%d/%u", id, clip, dir, ed_revision);
    if (!EdPoseLoad(&ed_pose, id, clip, dir, set->width, set->height, k->count)) {
        EdPoseClose();
        strcpy_s(closed, sizeof(closed), key);
        return false;
    }
    closed[0] = 0;
    ed_pose_revision = ed_revision;
    EdPoseShow(k, sheet_ref, -1);
    return true;
}
// Islemin sonu: poz dosyasi yazilir; kucuk sayfa hemen basilir (tek geri al adimi).
static bool EdPoseCommit(bool pictures) {
    if (!EdPoseSave(&ed_pose, pictures)) return false;
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", ed_pose.anim);
    int anim = EdFindAsset(ref);
    static char text[EX_BYTES];
    static MagAnimSet set;
    char sheet[256];
    if (anim < 0 || !EdAnimText(anim, text, sizeof(text)) || !MagParseAnim(text, &set, sheet)) return false;
    int c = MagAnimClipByName(&set, ed_pose.clip);
    const MagImage* im = MagImageAt(MagLoadImage(sheet));
    if (c < 0 || !im) return EdFail("Klip bulunamadı.");
    EdPoseShow(EdCheckClip(&set, c), sheet, -1);
    ed_pose_revision = ed_revision;
    if (ed_pose_dirty && im->width * im->height <= ed_pose_auto) return EdPoseBake();
    return true;
}

// ---- katmanlar ----
static int EdPoseNewLayer(EdPoseSet* p, const char* name, const u32* cells, int cels, bool off) {
    if (p->count == ED_POSE_LAYERS) return EdFail("En çok 32 katman."), -1;
    if (cels < 1 || p->cell_count + cels > ED_POSE_CELLS) return EdFail("Katman çizimleri çok büyük; bir katmanı sil."), -1;
    size_t cell = (size_t)p->w * p->h;
    int unique = 1; // butun kareler ayniysa tek cizim yeter
    for (int i = 1; i < cels && unique; ++i) unique = !memcmp(cells, cells + cell * i, cell * 4);
    if (unique) cels = 1;
    u32* grown = realloc(p->cells, cell * (size_t)(p->cell_count + cels) * 4);
    if (!grown) return EdFail("Bellek yetmedi."), -1;
    p->cells = grown;
    memcpy(p->cells + cell * p->cell_count, cells, cell * (size_t)cels * 4);
    int at = p->count++;
    EdPoseLayer* l = &p->layer[at];
    memset(l, 0, sizeof(*l));
    MagUTF8Copy(l->name, sizeof(l->name), name[0] ? name : "Katman");
    for (char* c = l->name; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    l->first = p->cell_count, l->cels = cels, l->off = off;
    p->cell_count += cels;
    for (int i = 0; i < cels; ++i) EdPoseBox(p, l->first + i);
    for (int f = 0; f < 64; ++f) p->pose[f][at] = (EdPose){0, 0, (unsigned char)(cels > 1 ? (f < cels ? f : cels - 1) : 0), false, false};
    return at;
}
static void EdPoseSwap(EdPoseSet* p, int a, int b) {
    EdPoseLayer l = p->layer[a];
    p->layer[a] = p->layer[b], p->layer[b] = l;
    for (int f = 0; f < 64; ++f) {
        EdPose o = p->pose[f][a];
        p->pose[f][a] = p->pose[f][b], p->pose[f][b] = o;
    }
}
static bool EdPoseMoveLayer(int layer, int step) { // step +1: uste
    int to = layer + step;
    if (!ed_pose.open || layer < 0 || layer >= ed_pose.count || to < 0 || to >= ed_pose.count) return false;
    EdPoseSwap(&ed_pose, layer, to);
    return EdPoseCommit(false);
}
static bool EdPoseDeleteLayer(int layer) {
    EdPoseSet* p = &ed_pose;
    if (!p->open || layer < 0 || layer >= p->count) return EdFail("Katman seç.");
    if (p->count == 1) return EdFail("Son katman silinmez; katmanları tümüyle bırakmak için 'Pozları kaldır'.");
    int first = p->layer[layer].first, cels = p->layer[layer].cels;
    size_t cell = (size_t)p->w * p->h;
    for (int l = layer; l + 1 < p->count; ++l) EdPoseSwap(p, l, l + 1);
    --p->count;
    memmove(p->cells + cell * first, p->cells + cell * (first + cels), cell * (size_t)(p->cell_count - first - cels) * 4);
    memmove(p->box[first], p->box[first + cels], sizeof(p->box[0]) * (size_t)(p->cell_count - first - cels));
    p->cell_count -= cels;
    for (int l = 0; l < p->count; ++l)
        if (p->layer[l].first > first) p->layer[l].first -= cels;
    for (int f = 0; f < 64; ++f) memset(&p->pose[f][p->count], 0, sizeof(EdPose));
    return EdPoseCommit(true);
}
// Pozlari kaldir: kareler sayfada oldugu gibi kalir, katman kaynagi silinir.
static bool EdPoseRemove(void) {
    if (!ed_pose.open) return EdFail("Bu klipte katman yok.");
    if (!EdPoseFlush()) return false;
    static const char* const exts[2] = {"pose", "png"};
    for (int i = 0; i < 2; ++i) {
        wchar_t path[1024];
        if (!EdPosePath(ed_pose.anim, ed_pose.clip, ed_pose.dir, exts[i], path)) continue;
        EdJournalTouch(path);
        DeleteFileW(path);
    }
    EdPoseClose();
    return true;
}
static bool EdPoseStart(int anim, const MagAnimSet* set, int c, int dir) { // bos poz kumesi (katman eklenince yazilir)
    const MagAnimClip* k = EdCheckClip(set, c);
    if (!EdPoseFlush()) return false;
    EdPoseClose();
    strcpy_s(ed_pose.anim, sizeof(ed_pose.anim), ed.project.entries[anim].id);
    strcpy_s(ed_pose.clip, sizeof(ed_pose.clip), EdCheckClipName(set, c));
    ed_pose.dir = dir, ed_pose.frames = k->count, ed_pose.w = set->width, ed_pose.h = set->height;
    ed_pose.open = true;
    return true;
}
// Klibin simdiki kareleri bir katman olur (ustune baska katman eklenir).
static bool EdPoseAddFrames(int anim, const MagAnimSet* set, int c, int dir, const char* sheet_ref) {
    const MagAnimClip* k = EdCheckClip(set, c);
    const MagImage* im = MagImageAt(MagLoadImage(sheet_ref));
    if (!im) return EdFail("Sayfa okunamadı.");
    if (!ed_pose.open && !EdPoseStart(anim, set, c, dir)) return false;
    size_t cell = (size_t)set->width * set->height;
    u32* cells = malloc(cell * (size_t)k->count * 4);
    if (!cells) return EdFail("Bellek yetmedi.");
    for (int f = 0; f < k->count; ++f)
        EdCellCopy(im->pixels, im->width, (k->column + f) * set->width, (k->row + dir) * set->height, cells + cell * f, set->width, 0, 0, set->width, set->height);
    int at = EdPoseNewLayer(&ed_pose, "Kare çizimi", cells, k->count, false);
    free(cells);
    return at >= 0 && EdPoseCommit(true);
}
// Cizimi hucreye koyar: ayni boy oldugu gibi; kucuk ve buyuk tuval ortada, tabani hizali. Kesilen dolu piksel varsa false.
static bool EdPoseFit(const u32* px, int pw, int ph, u32* cell, int w, int h) {
    int ox = (w - pw) / 2, oy = h - ph;
    bool whole = true;
    memset(cell, 0, (size_t)w * h * 4);
    for (int y = 0; y < ph; ++y)
        for (int x = 0; x < pw; ++x) {
            u32 c = px[(size_t)y * pw + x];
            if (!(c >> 24)) continue;
            int tx = x + ox, ty = y + oy;
            if (tx < 0 || ty < 0 || tx >= w || ty >= h) whole = false;
            else cell[(size_t)ty * w + tx] = c;
        }
    return whole;
}
static bool EdPoseAddPng(int anim, const MagAnimSet* set, int c, int dir, const char* sheet_ref, const wchar_t* const* paths, int n) {
    int w = set->width, h = set->height, added = 0;
    if (!ed_pose.open && !EdPoseAddFrames(anim, set, c, dir, sheet_ref)) return false; // once kare cizimi altta
    u32* cell = malloc((size_t)w * h * 4);
    if (!cell) return EdFail("Bellek yetmedi.");
    bool ok = true;
    for (int i = 0; i < n && ok; ++i) {
        MagImage im = {0};
        char name[48] = "";
        const wchar_t* file = paths[i];
        for (const wchar_t* p = paths[i]; *p; ++p)
            if (*p == L'/' || *p == L'\\') file = p + 1;
        int len = (int)wcslen(file);
        for (int k = len - 1; k > 0; --k)
            if (file[k] == L'.') len = k, k = 0; // uzantisiz dosya adi
        len = len > 20 ? 20 : len;
        name[WideCharToMultiByte(CP_UTF8, 0, file, len, name, 47, NULL, NULL)] = 0;
        ok = EdLoadPng(paths[i], &im) || EdFail("PNG okunamadı.");
        if (ok && !EdPoseFit(im.pixels, im.width, im.height, cell, w, h)) { // tuval buyuk: cizimin kendisi sigiyor mu
            int x0, y0, x1, y1;
            ok = EdImgBounds(im.pixels, im.width, im.height, &x0, &y0, &x1, &y1) && x1 - x0 <= w && y1 - y0 <= h;
            if (ok) {
                u32* cut = malloc((size_t)(x1 - x0) * (y1 - y0) * 4);
                ok = cut != NULL;
                if (ok) EdCellCopy(im.pixels, im.width, x0, y0, cut, x1 - x0, 0, 0, x1 - x0, y1 - y0), EdPoseFit(cut, x1 - x0, y1 - y0, cell, w, h);
                free(cut);
            }
            if (!ok) {
                char what[160];
                snprintf(what, sizeof(what), "%.60s kareden büyük (kare %d×%d piksel).", name, w, h);
                EdFail(what);
            }
        }
        free(im.pixels);
        if (ok) ok = EdPoseNewLayer(&ed_pose, name, cell, 1, false) >= 0, added += ok;
    }
    free(cell);
    return (added ? EdPoseCommit(true) : true) && ok;
}
// Aseprite katmanlari. source: tek dosya ya da '|' ile birden cok (animasyonun kaynagi). Klibin (ve yonun) etiketi aranir;
// yoksa dosyanin basindan klibin kare sayisi kadar (tek kareli dosyada o kare).
static bool EdPoseAddAse(int anim, const MagAnimSet* set, int c, int dir, const wchar_t* source) {
    static wchar_t files[4096];
    const char* clip = EdCheckClipName(set, c);
    int w = set->width, h = set->height, frames[64], n = 0, count = EdCheckClip(set, c)->count;
    wcscpy_s(files, 4096, source);
    wchar_t *context = NULL, *first = NULL;
    bool found = false;
    for (wchar_t* path = wcstok_s(files, L"|", &context); path && !found; path = wcstok_s(NULL, L"|", &context)) {
        if (!first) first = path;
        if (!AseLoad(path)) return false;
        ase_custom_count = 0;
        int any = -1, exact = -1;
        for (int i = 0; i < ase.tag_count; ++i) {
            int d, s = AseTagState(ase.tags[i].name, &d);
            if (s < 0) s = AseTagCustom(ase.tags[i].name, &d);
            if (s < 0 || strcmp(s < MAG_ANIM_COUNT ? mag_anim_names[s] : ase_custom_names[s - MAG_ANIM_COUNT], clip)) continue;
            if (d == dir) exact = i;
            if (d < 0) any = i;
        }
        if (exact < 0) exact = any;
        if (exact >= 0) n = AseTagFrames(&ase.tags[exact], frames), found = true;
    }
    if (!found) {
        if (!first || !AseLoad(first)) return ed.error[0] ? false : EdFail("Aseprite dosyası okunamadı.");
        for (int f = 0; f < ase.frames && f < count && n < 64; ++f) frames[n++] = f;
    }
    if (!ed_pose.open && !EdPoseStart(anim, set, c, dir)) return false;
    size_t cell = (size_t)w * h, canvas = (size_t)ase.width * ase.height;
    u32 *cells = malloc(cell * (size_t)n * 4), *whole = malloc(canvas * 4);
    bool ok = (cells && whole) || EdFail("Bellek yetmedi."), group[17], fits = true;
    int added = 0;
    for (int i = 0; i < 17; ++i) group[i] = true;
    for (int l = 0; l < ase.layer_count && ok; ++l) {
        const AseLayer* a = &ase.layers[l];
        int level = a->level > 15 ? 15 : a->level;
        bool shown = a->visible && group[level], drawn = false;
        if (a->type == 1) group[level + 1] = shown;
        if (a->type != 0) continue;
        for (int f = 0; f < n; ++f) {
            memset(whole, 0, canvas * 4);
            for (int k = 0; k < ase.cel_count; ++k) {
                const AseCel* e = &ase.cels[k];
                if (e->frame != frames[f] || e->layer != l || !e->pixels) continue;
                for (int y = 0; y < e->h; ++y)
                    for (int x = 0; x < e->w; ++x) {
                        int tx = e->x + x, ty = e->y + y;
                        if (tx >= 0 && ty >= 0 && tx < ase.width && ty < ase.height && e->pixels[y * e->w + x] >> 24)
                            AseBlend(&whole[(size_t)ty * ase.width + tx], e->pixels[y * e->w + x], e->opacity * a->opacity / 255), drawn = true;
                    }
            }
            if (!EdPoseFit(whole, ase.width, ase.height, cells + cell * f, w, h) && shown) fits = false;
        }
        if (!drawn) continue;
        ok = EdPoseNewLayer(&ed_pose, a->name, cells, n, !shown) >= 0;
        added += ok;
    }
    int cw = ase.width, ch = ase.height;
    AseFree();
    free(cells);
    free(whole);
    if (ok && !added) ok = EdFail("Dosyada dolu katman yok.");
    if (ok && !fits) {
        char what[160];
        snprintf(what, sizeof(what), "Dosyanın tuvali (%d×%d) kareden (%d×%d) büyük: çizimin bir bölümü dışarıda kalıyor.", cw, ch, w, h);
        ok = EdFail(what);
    }
    if (!ok) return EdPoseClose(), ++ed_revision, false;
    return EdPoseCommit(true);
}

// ---- kare islemleri, ad, yeniden alma ----
static EdPoseSet ed_pose_other; // acik olmayan yonler
static void EdPosesRemap(int anim, const char* clip, const EdFrameRef* list, int n, const char* new_name) {
    (void)new_name;
    EdSheet s = {0};
    const char* id = ed.project.entries[anim].id;
    for (int d = 0; d < 8; ++d) {
        wchar_t path[1024];
        if (!EdPosePath(id, clip, d, "pose", path) || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) continue;
        if (!s.px && !EdSheetLoad(anim, &s)) return;
        int c = MagAnimClipByName(&ed_sheet_set, clip), foreign[64], fn = 0;
        if (c < 0) break;
        const MagAnimClip* k = EdCheckClip(&ed_sheet_set, c);
        if (!EdPoseLoad(&ed_pose_other, id, clip, d, ed_sheet_set.width, ed_sheet_set.height, 64)) continue;
        EdPoseSet* p = &ed_pose_other;
        static EdPose old[64][ED_POSE_LAYERS];
        memcpy(old, p->pose, sizeof(old));
        for (int i = 0; i < n; ++i)
            for (int l = 0; l < p->count; ++l) {
                p->pose[i][l] = list[i].src >= 0 ? old[list[i].src][l] : (EdPose){.hide = true};
                if (list[i].src <= -2 && l == 0) foreign[fn++] = i;
            }
        p->frames = n;
        size_t cell = (size_t)p->w * p->h;
        u32* cells = fn ? malloc(cell * (size_t)fn * 4) : NULL;
        if (cells) { // yapistirilan kareler: cizimleri ayri bir katman
            for (int i = 0; i < fn; ++i)
                EdCellCopy(s.px, s.w, (k->column + foreign[i]) * p->w, (k->row + d) * p->h, cells + cell * i, p->w, 0, 0, p->w, p->h);
            int at = EdPoseNewLayer(p, "Yapıştırılan kare", cells, fn, false);
            for (int f = 0; f < n && at >= 0; ++f) p->pose[f][at].hide = true;
            for (int i = 0; i < fn && at >= 0; ++i) p->pose[foreign[i]][at] = (EdPose){.cel = (unsigned char)(p->layer[at].cels > 1 ? i : 0)};
            free(cells);
        }
        EdPoseSave(p, fn > 0);
        EdPoseFree(p);
    }
    EdSheetFree(&s);
}
static void EdPosesRenamed(int anim, const char* old_name, const char* new_name) {
    if (new_name && !strcmp(old_name, new_name)) return;
    static const char* const exts[2] = {"pose", "png"};
    for (int d = 0; d < 8; ++d)
        for (int i = 0; i < 2; ++i) {
            wchar_t from[1024], to[1024];
            if (!EdPosePath(ed.project.entries[anim].id, old_name, d, exts[i], from) || GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES) continue;
            EdJournalTouch(from);
            if (new_name && EdPosePath(ed.project.entries[anim].id, new_name, d, exts[i], to)) EdJournalTouch(to), CopyFileW(from, to, FALSE);
            DeleteFileW(from);
        }
}
// Aseprite'tan yeniden alindiktan sonra: pozlu yonler yeniden basilir (tek yazma).
static bool EdPosesBakeAll(int anim) {
    EdSheet s = {0};
    bool ok = true, any = false;
    const char* id = ed.project.entries[anim].id;
    if (ed_pose.open) EdPoseClose();
    wchar_t folder[1024];
    char relative[120];
    snprintf(relative, sizeof(relative), ".editor/poses/%s", id);
    if (!MagEditorAssetPath(relative, folder, 1024) || GetFileAttributesW(folder) == INVALID_FILE_ATTRIBUTES) return true;
    if (!EdSheetLoad(anim, &s)) return false;
    for (int c = 0; c < MAG_ANIM_COUNT + ed_sheet_set.custom_count && ok; ++c) {
        const MagAnimClip* k = EdCheckClip(&ed_sheet_set, c);
        for (int d = 0; d < 8 && k->defined && ok; ++d) {
            wchar_t path[1024];
            const char* clip = EdCheckClipName(&ed_sheet_set, c);
            if (!EdPosePath(id, clip, d, "pose", path) || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) continue;
            ok = EdPoseLoad(&ed_pose_other, id, clip, d, ed_sheet_set.width, ed_sheet_set.height, k->count);
            if (ok && EdPoseWrite(&ed_pose_other, k, s.px, s.w, s.h, -1)) any = true;
            EdPoseFree(&ed_pose_other);
        }
    }
    ok = ok && (!any || EdSheetStore(&s));
    EdSheetFree(&s);
    return ok;
}
