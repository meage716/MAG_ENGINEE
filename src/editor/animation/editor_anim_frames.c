// Kare islemleri (28.4, Eksikler 11): bir klibin karelerini cogaltma, bos kare ekleme, silme, tasima, kopyala/yapistir, ters
// cevirme, gidip gelme. Butun yonler birlikte islenir (klibin satirlari). Kareler sayfa PNG'sinde yer degistirir ve kareye
// bagli kayitlar (time, event, cue, point, fx, grip, combo hit=, stretch from/to, attack_frames) yeni sirayla yazilir;
// ikisi tek geri al adimidir.
//
// Yer: klip oldugu yerde buyur; yaninda baska klip ya da kullanilmayan cizim varsa sayfada bos yere tasinir, bos yer
// yoksa sayfa uzar (en cok 8192 piksel). Hucreleri baska bir kliple ortaksa duzenlenen klip kendi kopyasini alir: otekiler
// degismez. Aseprite'tan alinan animasyonda kare sirasi .editor/aseprite/<ad>.frames.txt'ye yazilir ve yeniden iceri
// almada yeni cizime yeniden uygulanir (EdFramesDetach / EdFramesAttach).
typedef struct {
    int src;   // >= 0: klibin eski karesi; -1: bos kare; <= -2: panodaki (-2 - src). kare
    bool twin; // kopya: ayak sesi, ses ve efekt tasinmaz (iki kez calmasin)
} EdFrameRef;
typedef struct {
    int count, rows, w, h;
    u32* pixels; // hucreler: (satir * count + kare) * w * h
    u32* wear[MAG_WEAR_MAX]; // takili parca sayfalarinin ayni kareleri (28.4; yalniz ayni animasyonda gecerli)
    char wear_id[MAG_WEAR_MAX][64];
    char* lines; // kareye bagli kayitlar: klip adi '*', kare 0..count-1
    char anim[64]; // hangi animasyondan (fx yalniz ayni animasyonda gecerli)
} EdFrameBoard;
typedef struct {
    int anim, image, asset; // project.mag sirasi, gorsel tablosu, gorselin project.mag sirasi
    int w, h;
    u32* px;
    char* text;
    // Ana sayfayla ayni yerlesimdeki takili parca sayfalari ('wear ... sheet', 28.4): kareler onlarda da ayni yere tasinir.
    struct {
        int asset, image;
        u32* px;
    } wear[MAG_WEAR_MAX];
    int wears;
} EdSheet;
static EdFrameBoard ed_frame_board; // kopyalanan kareler
static MagAnimSet ed_sheet_set; // EdSheet metninin ayrismis hali

static void EdBoardFree(EdFrameBoard* b) {
    for (int i = 0; i < MAG_WEAR_MAX; ++i) free(b->wear[i]);
    free(b->pixels);
    free(b->lines);
    memset(b, 0, sizeof(*b));
}
static void EdSheetFree(EdSheet* s) {
    free(s->px);
    free(s->text);
    for (int i = 0; i < s->wears; ++i) free(s->wear[i].px);
    s->px = NULL, s->text = NULL, s->wears = 0;
}
// Sayfa kopyalari: 0 ana sayfa, sonra takili parcalar.
static u32** EdSheetLayer(EdSheet* s, int k) {
    return k ? &s->wear[k - 1].px : &s->px;
}
static bool EdSheetParse(EdSheet* s, char* image_ref) {
    static char copy[EX_BYTES];
    strcpy_s(copy, sizeof(copy), s->text);
    return MagParseAnim(copy, &ed_sheet_set, image_ref) || EdFail(MagAnimationError());
}
static bool EdSheetLoad(int anim, EdSheet* s) {
    char ref[256];
    memset(s, 0, sizeof(*s));
    s->anim = anim;
    s->text = malloc(EX_BYTES);
    if (!s->text) return EdFail("Bellek yetmedi.");
    if (!EdAnimText(anim, s->text, EX_BYTES) || !EdSheetParse(s, ref)) return EdSheetFree(s), false;
    s->asset = EdFindAsset(ref);
    s->image = MagLoadImage(ref);
    const MagImage* im = MagImageAt(s->image);
    if (s->asset < 0 || !im) return EdSheetFree(s), EdFail("Animasyonun sayfası bir proje görseli olmalı.");
    s->w = im->width, s->h = im->height;
    size_t bytes = (size_t)s->w * (size_t)s->h * 4;
    s->px = malloc(bytes);
    if (!s->px) return EdSheetFree(s), EdFail("Bellek yetmedi.");
    memcpy(s->px, im->pixels, bytes);
    if (!MagCheckAnimImage(&ed_sheet_set, im)) return EdSheetFree(s), EdFail(MagAnimationError());
    for (int i = 0; i < ed_sheet_set.wear_count; ++i) { // ayni gorsel birkac satirda olabilir; boyu tutmayan parca zaten cizilmiyor
        const MagAnimWear* k = &ed_sheet_set.wear[i];
        int asset = k->sheet ? EdFindAsset(k->picture) : -1, image = asset >= 0 ? MagLoadImage(k->picture) : -1;
        const MagImage* wi = MagImageAt(image);
        bool have = !wi || wi->width != s->w || wi->height != s->h || asset == s->asset;
        for (int j = 0; j < s->wears; ++j) have |= s->wear[j].asset == asset;
        if (have) continue;
        u32* px = malloc(bytes);
        if (!px) return EdSheetFree(s), EdFail("Bellek yetmedi.");
        memcpy(px, wi->pixels, bytes);
        s->wear[s->wears].asset = asset, s->wear[s->wears].image = image, s->wear[s->wears].px = px;
        ++s->wears;
    }
    return true;
}
// Sayfa PNG'si yerine yazilir; bellekteki gorsel de degisir (dosya yeniden cozulmez). pixels sahipligi gorsel tablosuna gecer.
static bool EdSheetPng(int asset, int image, u32* pixels, int w, int h) {
    wchar_t png[1024], temp[1100];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, png, 1024)) return EdFail("Geçersiz dosya yolu.");
    swprintf_s(temp, 1100, L"%ls.kare-%lu.tmp", png, GetCurrentProcessId());
    EdJournalTouch(png);
    if (!AseSavePng(temp, pixels, w, h) || !EdReplaceFile(temp, png)) {
        DeleteFileW(temp);
        return EdFail("Sayfa PNG yazılamadı.");
    }
    if (image >= 0 && image < mag_image_count) {
        MagImage* im = &mag_images[image].image;
        mag_image_bytes += (size_t)w * h * 4 - (size_t)im->width * im->height * 4;
        free(im->pixels);
        *im = (MagImage){w, h, pixels};
    } else
        free(pixels);
    return true;
}
// Sayfa ve metin birlikte (tek geri al adimi).
static bool EdSheetStore(EdSheet* s) {
    char ref[256];
    wchar_t path[1024];
    MagImage im = {s->w, s->h, s->px};
    if (!EdSheetParse(s, ref) || !MagCheckAnimImage(&ed_sheet_set, &im)) return EdFail(MagAnimationError());
    if (!MagEditorAssetPath(ed.project.entries[s->anim].file, path, 1024)) return EdFail("Geçersiz dosya yolu.");
    if (!EdSheetPng(s->asset, s->image, s->px, s->w, s->h)) return false;
    s->px = NULL; // gorsel tablosunda
    for (int i = 0; i < s->wears; ++i) {
        if (!EdSheetPng(s->wear[i].asset, s->wear[i].image, s->wear[i].px, s->w, s->h)) return false;
        s->wear[i].px = NULL;
    }
    if (!EdWriteText(path, s->text)) return EdFail("Animasyon yazılamadı.");
    EdAnimCachesReset();
    ++ed_revision;
    (void)EdReliefFollow(s->asset);
    return true;
}
static int EdSheetRows(const MagAnimClip* c) {
    return ed_sheet_set.directions == 1 ? 1 : MagClipRows(&ed_sheet_set, c);
}
static void EdCellCopy(const u32* from, int from_w, int fx, int fy, u32* to, int to_w, int tx, int ty, int w, int h) {
    for (int y = 0; y < h; ++y)
        memcpy(to + (size_t)(ty + y) * to_w + tx, from + (size_t)(fy + y) * from_w + fx, (size_t)w * 4);
}

// ---- kayitlar ----
// Kelimeleri tek satir yazar; clip_at/frame_at yerindeki kelimeler degisir (-1: degismez).
static bool EdFrameLine(char* out, size_t cap, size_t* at, char** w, int n, int clip_at, const char* clip, int frame_at, int frame) {
    for (int k = 0; k < n; ++k) {
        char num[16];
        const char* word = w[k];
        if (k == clip_at) word = clip;
        if (k == frame_at) snprintf(num, sizeof(num), "%d", frame), word = num;
        if (!AseAppend(out, cap, at, "%s%s", k ? " " : "", word)) return false;
    }
    return AseAppend(out, cap, at, "\n");
}
// Kareye bagli kaydin klip ve kare kelimesinin yeri. sound: ses/efekt/ayak (kopyaya gecmez).
static bool EdFrameWords(char** w, int n, int* clip_at, int* frame_at, bool* sound) {
    static const struct {
        const char* word;
        int clip, frame, least;
        bool sound;
    } kinds[] = {{"time", 1, 2, 4, false}, {"event", 1, 2, 4, true}, {"cue", 1, 2, 5, true}, {"point", 2, 4, 7, false}, {"fx", 1, 3, 10, false}, {"grip", -1, 2, 5, false}};
    for (int k = 0; k < (int)(sizeof(kinds) / sizeof(kinds[0])); ++k)
        if (n >= kinds[k].least && !strcmp(w[0], kinds[k].word)) {
            *clip_at = kinds[k].clip, *frame_at = kinds[k].frame, *sound = kinds[k].sound;
            return true;
        }
    return false;
}
// Metindeki klibin kayitlari yeni kare listesine gore yazilir; row/col/n yeni yer ve kare sayisi, new_name yeni ad.
static bool EdFramesText(const char* text, const char* name, const char* new_name, const EdFrameRef* list, int n,
                         const EdFrameBoard* board, bool fx_ok, int row, int col, char* out, size_t cap) {
    size_t at = 0;
    bool same_name = !strcmp(name, new_name), ok = true;
    out[0] = 0;
    for (const char* p = text; *p && ok;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        int len = (int)(end - p);
        if (len && p[len - 1] == '\r') --len;
        char line[512], copy[512], *w[ED_WORDS];
        if (len >= (int)sizeof(line)) return EdFail("Animasyon satırı çok uzun.");
        memcpy(line, p, (size_t)len);
        line[len] = 0;
        p = *end ? end + 1 : end;
        int wn = EdWords(line, copy, sizeof(copy), w), clip_at, frame_at;
        bool sound;
        bool attack = !strcmp(name, "attack") && wn && (!strcmp(w[0], "grip") || !strcmp(w[0], "attack_frames"));
        if (wn >= 5 && !strcmp(w[0], "clip") && !strcmp(w[1], name)) {
            char nr[16], nc[16], nn[16];
            snprintf(nr, sizeof(nr), "%d", row), snprintf(nc, sizeof(nc), "%d", col), snprintf(nn, sizeof(nn), "%d", n);
            w[1] = (char*)new_name, w[2] = nr, w[3] = nc, w[4] = nn;
            ok = EdFrameLine(out, cap, &at, w, wn, -1, NULL, -1, 0);
        } else if (attack && !strcmp(w[0], "attack_frames") && wn >= 3) { // hazirlik, etkin, toparlanma kareleri
            int prepare = atoi(w[1]), active = atoi(w[2]), count[3] = {0}, phase = 0;
            for (int i = 0; i < n; ++i) {
                if (list[i].src >= 0) phase = list[i].src < prepare ? 0 : list[i].src < prepare + active ? 1 : 2;
                ++count[phase];
            }
            if (count[0] && count[1] && count[2]) ok = AseAppend(out, cap, &at, "attack_frames %d %d\n", count[0], count[1]);
        } else if (EdFrameWords(w, wn, &clip_at, &frame_at, &sound) && (clip_at < 0 ? attack : !strcmp(w[clip_at], name))) {
            int f = atoi(w[frame_at]);
            bool placed = false;
            for (int i = 0; i < n && ok; ++i)
                if (list[i].src == f && !(sound && (list[i].twin || placed))) {
                    placed = true;
                    if (i == f && same_name) ok = AseAppend(out, cap, &at, "%s\n", line);
                    else ok = EdFrameLine(out, cap, &at, w, wn, clip_at, new_name, frame_at, i);
                }
        } else if (wn >= 2 && !strcmp(w[1], name) && (!strcmp(w[0], "combo") || !strcmp(w[0], "stretch"))) {
            char words[3][24] = {"", "", ""};
            bool keep = true;
            w[1] = (char*)new_name;
            if (!strcmp(w[0], "combo")) {
                for (int k = 2; k < wn; ++k)
                    if (!strncmp(w[k], "hit=", 4)) { // vurus karesi: kare kalktiysa en yakin sira
                        int hit = atoi(w[k] + 4), to = hit < n ? hit : n - 1;
                        for (int i = n - 1; i >= 0; --i)
                            if (list[i].src == hit) to = i;
                        snprintf(words[0], sizeof(words[0]), "hit=%d", to);
                        w[k] = words[0];
                    }
            } else { // uzayan silahin kare araligi
                int from_at = -1, to_at = -1;
                for (int k = 3; k + 1 < wn; k += 2)
                    if (!strcmp(w[k], "from")) from_at = k + 1;
                    else if (!strcmp(w[k], "to")) to_at = k + 1;
                int from = from_at > 0 ? atoi(w[from_at]) : 0, to = to_at > 0 ? atoi(w[to_at]) : 1000, first = -1, last = -1;
                for (int i = 0; i < n; ++i)
                    if (list[i].src >= from && list[i].src <= to) last = i, first = first < 0 ? i : first;
                keep = first >= 0;
                snprintf(words[1], sizeof(words[1]), "%d", first), snprintf(words[2], sizeof(words[2]), "%d", last);
                if (from_at > 0) w[from_at] = words[1];
                if (to_at > 0) w[to_at] = words[2];
            }
            if (keep) ok = EdFrameLine(out, cap, &at, w, wn, -1, NULL, -1, 0);
        } else if (!same_name && wn >= 2 && !strcmp(w[1], name) && (!strcmp(w[0], "variant") || !strcmp(w[0], "dash")))
            ok = EdFrameLine(out, cap, &at, w, wn, 1, new_name, -1, 0);
        else
            ok = AseAppend(out, cap, &at, "%s\n", line);
    }
    for (int i = 0; i < n && ok && board && board->lines; ++i) { // panodan gelen karelerin kayitlari
        if (list[i].src > -2) continue;
        for (const char* p = board->lines; *p && ok;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            char line[512], copy[512], *w[ED_WORDS];
            snprintf(line, sizeof(line), "%.*s", (int)(end - p), p);
            p = *end ? end + 1 : end;
            int wn = EdWords(line, copy, sizeof(copy), w), clip_at, frame_at;
            bool sound;
            if (!EdFrameWords(w, wn, &clip_at, &frame_at, &sound) || clip_at < 0 || atoi(w[frame_at]) != -2 - list[i].src) continue;
            if ((sound && list[i].twin) || (!fx_ok && !strcmp(w[0], "fx"))) continue;
            ok = EdFrameLine(out, cap, &at, w, wn, clip_at, new_name, frame_at, i);
        }
    }
    return ok || EdFail("Animasyon metni çok uzun.");
}

// ---- sayfada yer ----
// Dikdortgen (hucre) baska bir klibin ya da cesidin kullandigi yerle kesisiyor mu.
static bool EdSheetUsed(int skip, int row, int col, int rows, int cols) {
    for (int c = 0; c < MAG_ANIM_COUNT + ed_sheet_set.custom_count + ed_sheet_set.variant_count; ++c) {
        if (c == skip) continue;
        int variant = c - MAG_ANIM_COUNT - ed_sheet_set.custom_count;
        const MagAnimClip* k = variant >= 0 ? &ed_sheet_set.variants[variant].clip : EdCheckClip(&ed_sheet_set, c);
        if (!k->defined) continue;
        int kr = variant >= 0 ? (ed_sheet_set.directions ? ed_sheet_set.directions : 4) : EdSheetRows(k);
        if (row < k->row + kr && row + rows > k->row && col < k->column + k->count && col + cols > k->column) return true;
    }
    return false;
}
static bool EdSheetDrawn(EdSheet* s, int row, int col) { // hucrede (ana sayfada ya da takili parcada) cizim var mi
    int w = ed_sheet_set.width, h = ed_sheet_set.height;
    for (int k = 0; k <= s->wears; ++k)
        for (int y = 0; y < h; ++y) {
            const u32* p = *EdSheetLayer(s, k) + (size_t)(row * h + y) * s->w + (size_t)col * w;
            for (int x = 0; x < w; ++x)
                if (p[x] >> 24) return true;
        }
    return false;
}
// Klibin yeni kare dizisi: metin ve pikseller bellekte degisir (EdSheetStore yazar). clip: durum ya da ozel klip sirasi.
static bool EdFramesEdit(EdSheet* s, int clip, const char* new_name, const EdFrameRef* list, int n, const EdFrameBoard* board) {
    char name[24], ref[256];
    const MagAnimClip old = *EdCheckClip(&ed_sheet_set, clip);
    strcpy_s(name, sizeof(name), EdCheckClipName(&ed_sheet_set, clip));
    if (!new_name) new_name = name;
    if (n < 1) return EdFail("Klipte en az bir kare kalır: bütün klip için 'Klibi sil'.");
    if (n > 64) return EdFail("Bir klipte en çok 64 kare olur.");
    int rows = EdSheetRows(&old), w = ed_sheet_set.width, h = ed_sheet_set.height;
    if (board && (board->w != w || board->h != h)) {
        for (int i = 0; i < n; ++i)
            if (list[i].src <= -2) {
                char what[120];
                snprintf(what, sizeof(what), "Kopyalanan kare başka boyda (%d×%d); bu animasyonun karesi %d×%d.", board->w, board->h, w, h);
                return EdFail(what);
            }
    }
    // cells: katman basina (ana sayfa, takili parcalar) yeni klibin hucreleri.
    size_t cell = (size_t)w * h, block = cell * (size_t)(rows * n);
    bool same = board && !strcmp(board->anim, ed.project.entries[s->anim].id); // parca kareleri yalniz ayni animasyonda gecerli
    u32* cells = calloc(block * (size_t)(s->wears + 1), 4);
    if (!cells) return EdFail("Bellek yetmedi.");
    for (int p = 0; p <= s->wears; ++p)
        for (int r = 0; r < rows; ++r)
            for (int i = 0; i < n; ++i) {
                u32* to = cells + block * (size_t)p + cell * (size_t)(r * n + i);
                if (list[i].src >= 0 && list[i].src < old.count)
                    EdCellCopy(*EdSheetLayer(s, p), s->w, (old.column + list[i].src) * w, (old.row + r) * h, to, w, 0, 0, w, h);
                else if (list[i].src <= -2 && board) { // panonun satiri: az satirli panoda ayni yan
                    int k = -2 - list[i].src, br = r < board->rows ? r : board->rows == 1 ? 0 : (r == 4 || r == 6) ? 1 : 2;
                    const u32* from = p == 0 ? board->pixels : NULL;
                    for (int q = 0; q < MAG_WEAR_MAX && p && same && !from; ++q)
                        if (board->wear[q] && !strcmp(board->wear_id[q], ed.project.entries[s->wear[p - 1].asset].id)) from = board->wear[q];
                    if (from && k < board->count) memcpy(to, from + cell * (size_t)(br * board->count + k), cell * 4);
                }
            }
    // Yer: oldugu yerde, yoksa sayfada bos bir dikdortgen, yoksa sayfanin altinda.
    int cols = s->w / w, all = s->h / h, row = old.row, col = old.column, limit = 8192;
    bool shared = EdSheetUsed(clip, old.row, old.column, rows, old.count), here = !shared && (col + n) * w <= limit;
    for (int r = 0; r < rows && here; ++r)
        for (int c = old.count; c < n && here; ++c)
            if (col + c < cols && (EdSheetUsed(clip, row + r, col + c, 1, 1) || EdSheetDrawn(s, row + r, col + c))) here = false;
    if (!here) {
        unsigned char* taken = malloc((size_t)cols * all);
        if (!taken) return free(cells), EdFail("Bellek yetmedi.");
        for (int r = 0; r < all; ++r)
            for (int c = 0; c < cols; ++c) {
                bool own = !shared && r >= old.row && r < old.row + rows && c >= old.column && c < old.column + old.count;
                taken[r * cols + c] = !own && (EdSheetUsed(clip, r, c, 1, 1) || EdSheetDrawn(s, r, c));
                if (shared && r >= old.row && r < old.row + rows && c >= old.column && c < old.column + old.count) taken[r * cols + c] = 1;
            }
        row = -1;
        for (int r = 0; r + rows <= all && row < 0; ++r)
            for (int c = 0; c + n <= cols && row < 0; ++c) {
                bool open = true;
                for (int y = 0; y < rows && open; ++y)
                    for (int x = 0; x < n && open; ++x) open = !taken[(r + y) * cols + c + x];
                if (open) row = r, col = c;
            }
        free(taken);
        if (row < 0) row = all, col = 0;
    }
    int nw = (col + n) * w > s->w ? (col + n) * w : s->w, nh = (row + rows) * h > s->h ? (row + rows) * h : s->h;
    if (nw > limit || nh > limit) {
        free(cells);
        return EdFail("Sayfada yer kalmadı (en çok 8192 × 8192 piksel): kullanılmayan bir klibi sil.");
    }
    if (nw != s->w || nh != s->h) {
        for (int p = 0; p <= s->wears; ++p) {
            u32 **px = EdSheetLayer(s, p), *grown = calloc((size_t)nw * nh, 4);
            if (!grown) return free(cells), EdFail("Bellek yetmedi."); // cagiran EdSheet'i yazmadan birakir
            EdCellCopy(*px, s->w, 0, 0, grown, nw, 0, 0, s->w, s->h);
            free(*px);
            *px = grown;
        }
        s->w = nw, s->h = nh;
    }
    for (int p = 0; p <= s->wears; ++p) {
        u32* px = *EdSheetLayer(s, p);
        if (!shared) // eski yer bosalir
            for (int y = 0; y < rows * h; ++y) memset(px + (size_t)(old.row * h + y) * s->w + (size_t)old.column * w, 0, (size_t)old.count * w * 4);
        for (int r = 0; r < rows; ++r)
            for (int i = 0; i < n; ++i) EdCellCopy(cells + block * (size_t)p + cell * (size_t)(r * n + i), w, 0, 0, px, s->w, (col + i) * w, (row + r) * h, w, h);
    }
    free(cells);
    char* out = malloc(EX_BYTES);
    if (!out) return EdFail("Bellek yetmedi.");
    bool fx_ok = board && !strcmp(board->anim, ed.project.entries[s->anim].id);
    bool ok = EdFramesText(s->text, name, new_name, list, n, board, fx_ok, row, col, out, EX_BYTES);
    if (ok) strcpy_s(s->text, EX_BYTES, out);
    free(out);
    return ok && EdSheetParse(s, ref);
}
// Klibin kareleri panoya (pikseller butun yonler, kayitlar). s ve ed_sheet_set yuklu.
static bool EdBoardTake(EdSheet* s, int clip, const int* frames, int n, EdFrameBoard* b) {
    const MagAnimClip* c = EdCheckClip(&ed_sheet_set, clip);
    const char* name = EdCheckClipName(&ed_sheet_set, clip);
    int rows = EdSheetRows(c), w = ed_sheet_set.width, h = ed_sheet_set.height;
    size_t cell = (size_t)w * h, at = 0;
    EdBoardFree(b);
    b->pixels = calloc(cell * (size_t)(rows * n), 4);
    b->lines = malloc(EX_BYTES);
    if (!b->pixels || !b->lines) return EdBoardFree(b), EdFail("Bellek yetmedi.");
    b->count = n, b->rows = rows, b->w = w, b->h = h;
    strcpy_s(b->anim, sizeof(b->anim), ed.project.entries[s->anim].id);
    b->lines[0] = 0;
    for (int p = 0; p <= s->wears; ++p) {
        u32* to = p ? b->wear[p - 1] = calloc(cell * (size_t)(rows * n), 4) : b->pixels;
        if (!to) return EdBoardFree(b), EdFail("Bellek yetmedi.");
        if (p) strcpy_s(b->wear_id[p - 1], sizeof(b->wear_id[0]), ed.project.entries[s->wear[p - 1].asset].id);
        for (int r = 0; r < rows; ++r)
            for (int i = 0; i < n; ++i)
                EdCellCopy(*EdSheetLayer(s, p), s->w, (c->column + frames[i]) * w, (c->row + r) * h, to + cell * (size_t)(r * n + i), w, 0, 0, w, h);
    }
    for (const char* p = s->text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512], copy[512], *words[ED_WORDS];
        snprintf(line, sizeof(line), "%.*s", (int)(end - p), p);
        p = *end ? end + 1 : end;
        int wn = EdWords(line, copy, sizeof(copy), words), clip_at, frame_at;
        bool sound;
        if (!EdFrameWords(words, wn, &clip_at, &frame_at, &sound) || clip_at < 0 || strcmp(words[clip_at], name)) continue;
        for (int i = 0; i < n; ++i)
            if (atoi(words[frame_at]) == frames[i] && !EdFrameLine(b->lines, EX_BYTES, &at, words, wn, clip_at, "*", frame_at, i))
                return EdBoardFree(b), EdFail("Kopyalanan kayıtlar çok uzun.");
    }
    return true;
}

// ---- Aseprite kare sirasi ----
// Aseprite'tan alinan animasyonda kareler editorde degisince: klip simdiki ad, ozgun ad, ozgun kare sayisi ve her karenin
// ozgun sirasi (-1: bos, yapistirilmis ya da baska klipten).
typedef struct {
    char name[24], orig[24];
    int orig_n, n;
    int list[64];
} EdFrameLog;
static EdFrameLog ed_frame_log[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM];
static int ed_frame_log_count;
static bool EdFrameLogPath(const char* anim_id, wchar_t* path) {
    char relative[160];
    snprintf(relative, sizeof(relative), ".editor/aseprite/%s.frames.txt", anim_id);
    return MagEditorAssetPath(relative, path, 1024);
}
static void EdFrameLogLoad(const char* anim_id) {
    wchar_t path[1024];
    static char text[32768];
    ed_frame_log_count = 0;
    if (!EdFrameLogPath(anim_id, path) || !EdRead(path, text, sizeof(text))) return;
    for (const char* p = text; *p && ed_frame_log_count < MAG_ANIM_COUNT + MAG_ANIM_CUSTOM;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512], *w[80], *context = NULL;
        int n = 0;
        snprintf(line, sizeof(line), "%.*s", (int)(end - p), p);
        p = *end ? end + 1 : end;
        for (char* t = strtok_s(line, " \t\r", &context); t && n < 80; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
        if (n < 5 || strcmp(w[0], "clip") || strlen(w[1]) >= 24 || strlen(w[2]) >= 24) continue;
        EdFrameLog* k = &ed_frame_log[ed_frame_log_count++];
        strcpy_s(k->name, sizeof(k->name), w[1]);
        strcpy_s(k->orig, sizeof(k->orig), w[2]);
        k->orig_n = atoi(w[3]), k->n = 0;
        for (int i = 4; i < n && k->n < 64; ++i) k->list[k->n++] = w[i][0] == 'x' ? -1 : atoi(w[i]);
    }
}
static bool EdFrameLogSave(const char* anim_id) {
    static char text[32768];
    size_t at = 0;
    wchar_t path[1024];
    if (!EdFrameLogPath(anim_id, path)) return false;
    bool ok = AseAppend(text, sizeof(text), &at, "MAG_FRAMES 1\n# clip <ad> <Aseprite adı> <Aseprite kare sayısı> <kareler; x: Aseprite'ta yok>\n");
    for (int i = 0; i < ed_frame_log_count && ok; ++i) {
        const EdFrameLog* k = &ed_frame_log[i];
        bool plain = k->n == k->orig_n && !strcmp(k->name, k->orig);
        for (int f = 0; f < k->n && plain; ++f) plain = k->list[f] == f;
        if (plain) continue; // Aseprite'taki gibi
        ok = AseAppend(text, sizeof(text), &at, "clip %s %s %d", k->name, k->orig, k->orig_n);
        for (int f = 0; f < k->n && ok; ++f)
            ok = k->list[f] < 0 ? AseAppend(text, sizeof(text), &at, " x") : AseAppend(text, sizeof(text), &at, " %d", k->list[f]);
        ok = ok && AseAppend(text, sizeof(text), &at, "\n");
    }
    return ok && EdWriteText(path, text);
}
static EdFrameLog* EdFrameLogOf(const char* name, int count) {
    for (int i = 0; i < ed_frame_log_count; ++i)
        if (!strcmp(ed_frame_log[i].name, name)) return &ed_frame_log[i];
    if (ed_frame_log_count >= MAG_ANIM_COUNT + MAG_ANIM_CUSTOM) return NULL;
    EdFrameLog* k = &ed_frame_log[ed_frame_log_count++];
    strcpy_s(k->name, sizeof(k->name), name);
    strcpy_s(k->orig, sizeof(k->orig), name);
    k->orig_n = k->n = count;
    for (int f = 0; f < count && f < 64; ++f) k->list[f] = f;
    return k;
}
static void EdFrameLogApply(const char* name, int count, const EdFrameRef* list, int n) {
    EdFrameLog* k = EdFrameLogOf(name, count);
    if (!k) return;
    int next[64];
    for (int i = 0; i < n; ++i) next[i] = list[i].src >= 0 && list[i].src < k->n ? k->list[list[i].src] : -1;
    memcpy(k->list, next, sizeof(next));
    k->n = n;
}
// Klibin adi degisti ya da klip silindi (new_name NULL); EdAnimClipEdit cagirir.
static void EdFramesRenamed(int anim, const char* old_name, const char* new_name) {
    if (!AseHasBase(anim) || (new_name && !strcmp(old_name, new_name))) return;
    EdSheet s;
    char ref[256];
    static char text[EX_BYTES];
    memset(&s, 0, sizeof(s));
    s.text = text;
    if (!EdAnimText(anim, text, sizeof(text)) || !EdSheetParse(&s, ref)) return;
    EdFrameLogLoad(ed.project.entries[anim].id);
    if (new_name) {
        int c = MagAnimClipByName(&ed_sheet_set, new_name);
        EdFrameLog* k = c >= 0 ? EdFrameLogOf(old_name, EdCheckClip(&ed_sheet_set, c)->count) : NULL;
        if (k) strcpy_s(k->name, sizeof(k->name), new_name);
    } else
        for (int i = 0; i < ed_frame_log_count; ++i)
            if (!strcmp(ed_frame_log[i].name, old_name)) ed_frame_log[i--] = ed_frame_log[--ed_frame_log_count];
    EdFrameLogSave(ed.project.entries[anim].id);
}

// ---- islemler (UI) ----
static void EdPosesRemap(int anim, const char* clip, const EdFrameRef* list, int n, const char* new_name); // editor_poses.c
static bool EdFramesApply(int anim, const char* clip_name, const EdFrameRef* list, int n, const EdFrameBoard* board) {
    EdSheet s;
    if (!EdSheetLoad(anim, &s)) return false;
    int clip = MagAnimClipByName(&ed_sheet_set, clip_name), count = clip >= 0 ? EdCheckClip(&ed_sheet_set, clip)->count : 0;
    bool ok = clip >= 0 || EdFail("Klip bulunamadı.");
    ok = ok && EdFramesEdit(&s, clip, NULL, list, n, board) && EdSheetStore(&s);
    EdSheetFree(&s);
    if (!ok) return false;
    if (AseHasBase(anim)) {
        EdFrameLogLoad(ed.project.entries[anim].id);
        EdFrameLogApply(clip_name, count, list, n);
        EdFrameLogSave(ed.project.entries[anim].id);
    }
    EdPosesRemap(anim, clip_name, list, n, clip_name);
    return true;
}
static int EdFramesCount(int anim, const char* clip) { // klibin kare sayisi (0: okunamadi)
    EdSheet s = {0};
    char ref[256];
    static char text[EX_BYTES];
    s.text = text;
    if (!EdAnimText(anim, text, sizeof(text)) || !EdSheetParse(&s, ref)) return 0;
    int c = MagAnimClipByName(&ed_sheet_set, clip);
    if (c < 0) return EdFail("Klip bulunamadı."), 0;
    return EdCheckClip(&ed_sheet_set, c)->count;
}
static bool EdFramesRange(int anim, const char* clip, int* first, int* count, int* total) {
    *total = EdFramesCount(anim, clip);
    if (!*total) return false;
    if (*first < 0 || *first >= *total || *count < 1) return EdFail("Kare seçili değil.");
    if (*first + *count > *total) *count = *total - *first;
    return true;
}
static bool EdFramesDuplicate(int anim, const char* clip, int first, int count) {
    EdFrameRef list[128];
    int total, n = 0;
    if (!EdFramesRange(anim, clip, &first, &count, &total)) return false;
    for (int f = 0; f < total; ++f) {
        list[n++] = (EdFrameRef){f, false};
        if (f == first + count - 1)
            for (int k = 0; k < count; ++k) list[n++] = (EdFrameRef){first + k, true};
    }
    return EdFramesApply(anim, clip, list, n, NULL);
}
// at: yeni bos karenin sirasi (0..kare sayisi).
static bool EdFramesBlank(int anim, const char* clip, int at) {
    EdFrameRef list[66];
    int total = EdFramesCount(anim, clip), n = 0;
    if (!total) return false;
    for (int f = 0; f <= total; ++f) {
        if (f == at) list[n++] = (EdFrameRef){-1, false};
        if (f < total) list[n++] = (EdFrameRef){f, false};
    }
    return EdFramesApply(anim, clip, list, n, NULL);
}
static bool EdFramesDelete(int anim, const char* clip, int first, int count) {
    EdFrameRef list[64];
    int total, n = 0;
    if (!EdFramesRange(anim, clip, &first, &count, &total)) return false;
    for (int f = 0; f < total; ++f)
        if (f < first || f >= first + count) list[n++] = (EdFrameRef){f, false};
    return EdFramesApply(anim, clip, list, n, NULL);
}
// Aralik, oteki karelerin arasinda 'to' sirasina gecer (to: tasindiktan sonra ilk karenin sirasi).
static bool EdFramesMove(int anim, const char* clip, int first, int count, int to) {
    EdFrameRef list[64];
    int total, n = 0, rest[64], r = 0;
    if (!EdFramesRange(anim, clip, &first, &count, &total)) return false;
    to = to < 0 ? 0 : to > total - count ? total - count : to;
    if (to == first) return true;
    for (int f = 0; f < total; ++f)
        if (f < first || f >= first + count) rest[r++] = f;
    for (int i = 0; i <= r; ++i) {
        if (i == to)
            for (int k = 0; k < count; ++k) list[n++] = (EdFrameRef){first + k, false};
        if (i < r) list[n++] = (EdFrameRef){rest[i], false};
    }
    return EdFramesApply(anim, clip, list, n, NULL);
}
static bool EdFramesReverse(int anim, const char* clip, int first, int count) {
    EdFrameRef list[64];
    int total;
    if (!EdFramesRange(anim, clip, &first, &count, &total)) return false;
    if (count < 2) return EdFail("Ters çevirmek için en az iki kare seç.");
    for (int f = 0; f < total; ++f) list[f] = (EdFrameRef){f >= first && f < first + count ? first + count - 1 - (f - first) : f, false};
    return EdFramesApply(anim, clip, list, total, NULL);
}
// Gidip gelme: sondan bir onceki kareden ikinciye dogru geri donus eklenir (1 2 3 4 -> 1 2 3 4 3 2).
static bool EdFramesPingPong(int anim, const char* clip) {
    EdFrameRef list[128];
    int total = EdFramesCount(anim, clip), n = 0;
    if (!total) return false;
    if (total < 3) return EdFail("Geri dönüş için en az üç kare gerekir.");
    for (int f = 0; f < total; ++f) list[n++] = (EdFrameRef){f, false};
    for (int f = total - 2; f >= 1; --f) list[n++] = (EdFrameRef){f, true};
    return EdFramesApply(anim, clip, list, n, NULL);
}
static bool EdFramesCopy(int anim, const char* clip, int first, int count) {
    EdSheet s;
    int total, frames[64];
    if (!EdFramesRange(anim, clip, &first, &count, &total) || !EdSheetLoad(anim, &s)) return false;
    for (int i = 0; i < count; ++i) frames[i] = first + i;
    bool ok = EdBoardTake(&s, MagAnimClipByName(&ed_sheet_set, clip), frames, count, &ed_frame_board);
    EdSheetFree(&s);
    return ok;
}
// Panodaki kareler 'at' sirasina girer (baska klipten ve baska animasyondan da; ayni kare boyu).
static bool EdFramesPaste(int anim, const char* clip, int at) {
    EdFrameRef list[128];
    int total = EdFramesCount(anim, clip), n = 0;
    if (!total) return false;
    if (!ed_frame_board.count) return EdFail("Kopyalanmış kare yok (Ctrl+C).");
    for (int f = 0; f <= total; ++f) {
        if (f == at)
            for (int k = 0; k < ed_frame_board.count; ++k) list[n++] = (EdFrameRef){-2 - k, true};
        if (f < total) list[n++] = (EdFrameRef){f, false};
    }
    return EdFramesApply(anim, clip, list, n, &ed_frame_board);
}
// Bir yonun bir karesine disaridan cizim: PNG kareden kucukse ayak hizasinda ortalanir. dir: sayfadaki satir (0..rows-1).
static bool EdFramePng(int anim, const char* clip, int dir, int frame, const wchar_t* path) {
    MagImage im = {0};
    EdSheet s;
    if (!EdLoadPng(path, &im)) return EdFail("PNG okunamadı.");
    if (!EdSheetLoad(anim, &s)) return free(im.pixels), false;
    int c = MagAnimClipByName(&ed_sheet_set, clip), w = ed_sheet_set.width, h = ed_sheet_set.height;
    const MagAnimClip* k = c >= 0 ? EdCheckClip(&ed_sheet_set, c) : NULL;
    bool ok = (k && frame >= 0 && frame < k->count && dir >= 0 && dir < EdSheetRows(k)) || EdFail("Kare seçili değil.");
    if (ok && (im.width > w || im.height > h)) {
        char what[120];
        snprintf(what, sizeof(what), "Çizim kareden büyük: %d×%d, kare %d×%d.", im.width, im.height, w, h);
        ok = EdFail(what);
    }
    if (ok) {
        int x0 = (k->column + frame) * w, y0 = (k->row + dir) * h;
        for (int y = 0; y < h; ++y) memset(s.px + (size_t)(y0 + y) * s.w + x0, 0, (size_t)w * 4);
        EdCellCopy(im.pixels, im.width, 0, 0, s.px, s.w, x0 + (w - im.width) / 2, y0 + h - im.height, im.width, im.height);
        if (EdSheetUsed(c, k->row + dir, k->column + frame, 1, 1)) AseWarn("bu hücreyi başka bir klip de kullanıyor");
        ok = EdSheetStore(&s);
    }
    EdSheetFree(&s);
    free(im.pixels);
    return ok;
}
// Karenin bir yonu PNG olarak (disarida boyamak icin).
static bool EdFrameSavePng(int anim, const char* clip, int dir, int frame, const wchar_t* path) {
    EdSheet s;
    if (!EdSheetLoad(anim, &s)) return false;
    int c = MagAnimClipByName(&ed_sheet_set, clip), w = ed_sheet_set.width, h = ed_sheet_set.height;
    const MagAnimClip* k = c >= 0 ? EdCheckClip(&ed_sheet_set, c) : NULL;
    bool ok = (k && frame >= 0 && frame < k->count && dir >= 0 && dir < EdSheetRows(k)) || EdFail("Kare seçili değil.");
    u32* cell = ok ? malloc((size_t)w * h * 4) : NULL;
    if (ok && !cell) ok = EdFail("Bellek yetmedi.");
    if (ok) {
        EdCellCopy(s.px, s.w, (k->column + frame) * w, (k->row + dir) * h, cell, w, 0, 0, w, h);
        ok = AseSavePng(path, cell, w, h) || EdFail("PNG yazılamadı.");
    }
    free(cell);
    EdSheetFree(&s);
    return ok;
}

// ---- Aseprite'tan yeniden alma ----
// Once (EdFramesDetach): 'current' metnindeki degismis kliplerin kayitlari ozgun kare sirasina cevrilir (uc yonlu birlestirme
// ayni kareleri karsilastirsin), Aseprite'ta olmayan kareler (x) pikselleriyle saklanir. Sonra (EdFramesAttach) yeni
// cizime ayni sira yeniden uygulanir; Aseprite'ta sona eklenen kareler sona gelir, kalkan kareler duser.
static struct {
    EdFrameLog log[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM];
    EdFrameBoard board[MAG_ANIM_COUNT + MAG_ANIM_CUSTOM];
    int count;
} ed_frame_keep;
static bool EdFramesDetach(int anim, const char* base, char* current, size_t cap) {
    for (int i = 0; i < ed_frame_keep.count; ++i) EdBoardFree(&ed_frame_keep.board[i]);
    ed_frame_keep.count = 0;
    EdFrameLogLoad(ed.project.entries[anim].id);
    if (!ed_frame_log_count) return true;
    EdSheet s;
    if (!EdSheetLoad(anim, &s)) return false;
    char* out = malloc(EX_BYTES);
    bool ok = out != NULL;
    strcpy_s(s.text, EX_BYTES, current);
    for (int i = 0; i < ed_frame_log_count && ok; ++i) {
        const EdFrameLog* k = &ed_frame_log[i];
        int c = MagAnimClipByName(&ed_sheet_set, k->name), foreign[64], fn = 0;
        if (c < 0 || EdCheckClip(&ed_sheet_set, c)->count != k->n) continue; // klip silinmis ya da sayfadan yeniden kesilmis
        for (int f = 0; f < k->n; ++f)
            if (k->list[f] < 0) foreign[fn++] = f;
        EdFrameBoard* b = &ed_frame_keep.board[ed_frame_keep.count];
        memset(b, 0, sizeof(*b));
        if (fn && !EdBoardTake(&s, c, foreign, fn, b)) ok = false;
        int row = 0, col = 0, count = k->orig_n; // tabandaki yer: birlestirmede 'degismedi' sayilsin
        for (const char* p = base; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
            char name[24] = "";
            int v[3];
            if (sscanf_s(p, "clip %23s %d %d %d", name, (unsigned)sizeof(name), &v[0], &v[1], &v[2]) == 4 && !strcmp(name, k->orig)) row = v[0], col = v[1], count = v[2];
        }
        EdFrameRef back[64];
        if (count > 64) count = 64;
        for (int f = 0; f < count; ++f) {
            back[f] = (EdFrameRef){-1, false};
            for (int j = k->n - 1; j >= 0; --j)
                if (k->list[j] == f) back[f].src = j;
        }
        ok = ok && EdFramesText(s.text, k->name, k->orig, back, count, NULL, false, row, col, out, EX_BYTES);
        if (ok) strcpy_s(s.text, EX_BYTES, out), ed_frame_keep.log[ed_frame_keep.count++] = *k;
    }
    if (ok) strcpy_s(current, cap, s.text);
    free(out);
    EdSheetFree(&s);
    ed_frame_log_count = 0;
    return ok;
}
static bool EdFramesAttach(int anim) {
    if (!ed_frame_keep.count) return true;
    EdSheet s;
    if (!EdSheetLoad(anim, &s)) return false;
    bool ok = true;
    ed_frame_log_count = 0;
    for (int i = 0; i < ed_frame_keep.count && ok; ++i) {
        const EdFrameLog* k = &ed_frame_keep.log[i];
        int c = MagAnimClipByName(&ed_sheet_set, k->orig), n = 0, x = 0;
        if (c < 0) continue; // Aseprite'tan kalkmis
        int count = EdCheckClip(&ed_sheet_set, c)->count;
        EdFrameRef list[128];
        bool seen[64] = {false};
        for (int f = 0; f < k->n; ++f) {
            int o = k->list[f];
            if (o < 0) list[n++] = (EdFrameRef){-2 - x++, false};
            else if (o < count) list[n++] = (EdFrameRef){o, seen[o]}, seen[o] = true;
        }
        for (int f = k->orig_n; f < count && n < 64; ++f) list[n++] = (EdFrameRef){f, false};
        if (!n) continue;
        ok = EdFramesEdit(&s, c, k->name, list, n, &ed_frame_keep.board[i]);
        if (ok) {
            EdFrameLogApply(k->orig, count, list, n);
            for (int j = 0; j < ed_frame_log_count; ++j)
                if (!strcmp(ed_frame_log[j].name, k->orig)) strcpy_s(ed_frame_log[j].name, sizeof(ed_frame_log[j].name), k->name);
        }
    }
    ok = ok && EdSheetStore(&s) && EdFrameLogSave(ed.project.entries[anim].id);
    EdSheetFree(&s);
    for (int i = 0; i < ed_frame_keep.count; ++i) EdBoardFree(&ed_frame_keep.board[i]);
    ed_frame_keep.count = 0;
    return ok;
}
