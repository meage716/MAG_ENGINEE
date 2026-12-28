// Karakter ekle (25.5g): tek giris. Birakilan ya da secilen dosyalar siniflanir ve sonuc gorselle gosterilir:
// - tek PNG, tek durus -> isaretlerle iskelet (25.5e);
// - tek PNG, kareli sayfa (seffaf araliklar ya da kare seridi) -> sayfa kurulumu;
// - birden cok PNG: kemik adliysa parcali karakter (sihirbaz), degilse kare dizisi (sayisal siraya gore tek seride dizilir);
// - Aseprite: kemik katmani varsa parcali, yoksa kareli sayfa (etiketler klip olur);
// - adinda yon sozcugu olan PNG'ler (on, yan, arka...; 25.7c): yonlu duruslar -> her resim iskeletin bir gorunusu (4 yon).
// - hazir animasyon kareleri (19 Ekim, kullanici: "animasyon baglama kismi kolay olsun"): adinda hareket sozcugu olan
//   PNG'ler (walk/yuru, run/kos, idle/bekle, attack/saldiri ...) ve istege bagli yon sozcugu (down/on, left/sol, right/sag,
//   up/arka) hareket x yon satirlarina dizilir ve kendiliginden baglanir; eksik sag/sol yan aynalanir. Klasor birakilinca
//   icindeki PNG'ler alinir.
// Buyuk tuvaldeki kucuk cizim (2048 px tuvalde 300 px karakter) bos kenarlardan kirpilir; cok buyukse kaliteli kucultulur
// (alan ortalamasi, alfa onceden carpilmis). Sayfa kurulumu: hucre boyu tahmin edilir, kareler secilip duruma atanir
// (Bekle, Yuru...), tek yonlu sayfada (yalniz yandan cizilmis karakter) 'directions 1' ve cizilen yan yazilir: motor sola/
// saga aynalar, yukari/asagi giderken son yana bakar.
enum { ED_CI_NONE, ED_CI_POSE, ED_CI_SHEET, ED_CI_ASE_SHEET, ED_CI_VIEWS };
static const char* ed_ci_kind_names[5] = {"—", "Tek duruş", "Kareli sayfa", "Kareli sayfa (Aseprite)", "Yönlü duruşlar"};
enum { ED_CI_FILES = 256 }; // hazir animasyon klasoru: hareket x yon x kare
typedef struct {
    bool on;
    int row, col, count;
} EdCiClip;
static struct {
    int kind, suggested;
    int count;
    wchar_t paths[ED_CI_FILES][1024];
    char name[40];
    MagImage sheet; // tek gorsel ya da dizinin birlesimi (kirpilmis/kucultulmus)
    bool changed; // sheet kaynak dosyadan farkli (yeni PNG yazilir)
    int cell_w, cell_h, guess_w, guess_h, frame_w, frame_h; // frame: dizide bir karenin olcusu
    int target_h; // oyundaki boy siniri (0: kucultme yok)
    int dirs, facing, fps; // 1 ya da 4 yon; cizilen yan 1 sol 2 sag
    EdCiClip clips[MAG_ANIM_COUNT];
    char info[200];
    int view_file[4];   // yonlu duruslar: gorunus (on, sol yan, sag yan, arka) -> dosya (-1 yok)
    bool side_flip;     // yan resim saga bakiyor: aynalanip sol yan olur
    MagImage views[4];  // kirpilmis, ortak oranda kucultulmus gorunusler
} ed_ci;

static void EdCiClear(void) {
    free(ed_ci.sheet.pixels);
    for (int v = 0; v < 4; ++v) free(ed_ci.views[v].pixels);
    memset(&ed_ci, 0, sizeof(ed_ci));
}
// Opak sinirlar (alfa > 16). Bos goruntude false.
static bool EdImgBounds(const u32* px, int w, int h, int* x0, int* y0, int* x1, int* y1) {
    *x0 = w, *y0 = h, *x1 = 0, *y1 = 0;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if ((px[y * w + x] >> 24) > 16) {
                if (x < *x0) *x0 = x;
                if (y < *y0) *y0 = y;
                if (x + 1 > *x1) *x1 = x + 1;
                if (y + 1 > *y1) *y1 = y + 1;
            }
    return *x1 > *x0 && *y1 > *y0;
}
// Alan ortalamasiyla kucultme (alfa onceden carpilir: kenarlarda koyu hale olmaz).
static void EdImgResize(const u32* src, int sw, int sh, u32* dst, int dw, int dh) {
    for (int y = 0; y < dh; ++y)
        for (int x = 0; x < dw; ++x) {
            f32 fx0 = (f32)x * (f32)sw / (f32)dw, fx1 = (f32)(x + 1) * (f32)sw / (f32)dw, fy0 = (f32)y * (f32)sh / (f32)dh,
                fy1 = (f32)(y + 1) * (f32)sh / (f32)dh;
            f32 a = 0, r = 0, g = 0, b = 0, area = 0;
            for (int sy = (int)fy0; sy < (int)ceilf(fy1) && sy < sh; ++sy)
                for (int sx = (int)fx0; sx < (int)ceilf(fx1) && sx < sw; ++sx) {
                    f32 wx = fminf(fx1, (f32)sx + 1) - fmaxf(fx0, (f32)sx), wy = fminf(fy1, (f32)sy + 1) - fmaxf(fy0, (f32)sy), k = wx * wy;
                    u32 c = src[sy * sw + sx];
                    f32 al = (f32)(c >> 24) / 255.0f;
                    a += al * k, r += (f32)((c >> 16) & 255) * al * k, g += (f32)((c >> 8) & 255) * al * k, b += (f32)(c & 255) * al * k;
                    area += k;
                }
            u32 out = 0;
            if (a > 0.0001f && area > 0) {
                u32 A = (u32)fminf(255, a / area * 255 + 0.5f), R = (u32)fminf(255, r / a + 0.5f), G = (u32)fminf(255, g / a + 0.5f),
                    B = (u32)fminf(255, b / a + 0.5f);
                out = A << 24 | R << 16 | G << 8 | B;
            }
            dst[y * dw + x] = out;
        }
}
// Dosya adlarini sayisal siraya gore karsilastirir ("yuru_2" < "yuru_10").
static int EdNaturalCompare(const wchar_t* a, const wchar_t* b) {
    while (*a && *b) {
        if (iswdigit(*a) && iswdigit(*b)) {
            unsigned long long x = 0, y = 0;
            while (iswdigit(*a)) x = x * 10 + (unsigned long long)(*a++ - L'0');
            while (iswdigit(*b)) y = y * 10 + (unsigned long long)(*b++ - L'0');
            if (x != y) return x < y ? -1 : 1;
            continue;
        }
        wchar_t ca = towlower(*a), cb = towlower(*b);
        if (ca != cb) return ca < cb ? -1 : 1;
        ++a, ++b;
    }
    return *a ? 1 : *b ? -1 : 0;
}
// Kareli sayfa tahmini: tamamen seffaf sutun/satir araliklari hucreleri ayirir; aralik yoksa kare seridi (genislik
// yuksekligin kati). Donus: hucre sayisi (1: tek durus).
static int EdSheetGuess(const MagImage* im, int* cw, int* ch) {
    *cw = im->width, *ch = im->height;
    int runs_x = 0, runs_y = 0;
    bool in = false;
    for (int x = 0; x < im->width; ++x) {
        bool any = false;
        for (int y = 0; y < im->height && !any; ++y) any = (im->pixels[y * im->width + x] >> 24) > 16;
        if (any && !in) ++runs_x;
        in = any;
    }
    in = false;
    for (int y = 0; y < im->height; ++y) {
        bool any = false;
        for (int x = 0; x < im->width && !any; ++x) any = (im->pixels[y * im->width + x] >> 24) > 16;
        if (any && !in) ++runs_y;
        in = any;
    }
    if (runs_x >= 2 && im->width % runs_x == 0) *cw = im->width / runs_x;
    if (runs_y >= 2 && im->height % runs_y == 0) *ch = im->height / runs_y;
    if (*cw == im->width && *ch == im->height && im->width % im->height == 0 && im->width / im->height >= 2) *cw = im->height; // serit
    return (im->width / *cw) * (im->height / *ch);
}
// Gorseli kirpar (opak sinirlar + 2 px) ve oyundaki boy sinirindan buyukse kucultur. Donus: degisti.
static bool EdCiFit(MagImage* im, int target_h) {
    int x0, y0, x1, y1;
    if (!EdImgBounds(im->pixels, im->width, im->height, &x0, &y0, &x1, &y1)) return false;
    x0 = x0 > 2 ? x0 - 2 : 0, y0 = y0 > 2 ? y0 - 2 : 0, x1 = x1 + 2 < im->width ? x1 + 2 : im->width, y1 = y1 + 2 < im->height ? y1 + 2 : im->height;
    int w = x1 - x0, h = y1 - y0, dw = w, dh = h;
    if (target_h > 0 && h > target_h) dh = target_h, dw = (int)((f32)w * (f32)target_h / (f32)h + 0.5f);
    if (dw < 1) dw = 1;
    if (x0 == 0 && y0 == 0 && w == im->width && h == im->height && dw == w) return false;
    u32* crop = malloc((size_t)w * h * 4);
    u32* out = malloc((size_t)dw * dh * 4);
    if (!crop || !out) {
        free(crop);
        free(out);
        return false;
    }
    for (int y = 0; y < h; ++y) memcpy(crop + (size_t)y * w, im->pixels + (size_t)(y0 + y) * im->width + x0, (size_t)w * 4);
    if (dw == w && dh == h)
        memcpy(out, crop, (size_t)w * h * 4);
    else
        EdImgResize(crop, w, h, out, dw, dh);
    free(crop);
    free(im->pixels);
    im->pixels = out, im->width = dw, im->height = dh;
    return true;
}
// Kareler izgaraya: butun kareler ayni kutuyla (birlesik opak sinir) kirpilir, ayni oranda kucultulur; k. hucre
// file[k] dosyasindan, (row[k], col[k]) yerine, flip[k] ise aynalanmis. rows x cols hucre.
static bool EdCiComposeGrid(int cells, const int* file, const int* row, const int* col, const bool* flip, int rows, int cols) {
    static MagImage frames[ED_CI_FILES];
    memset(frames, 0, sizeof(frames));
    int ux0 = 1 << 30, uy0 = 1 << 30, ux1 = 0, uy1 = 0, fw = 0, fh = 0, n = 0;
    bool ok = true;
    for (int i = 0; i < ed_ci.count && ok; ++i) {
        ok = EdLoadPng(ed_ci.paths[i], &frames[n]) || EdFail("Kare okunamadı.");
        if (!ok) break;
        MagImage* f = &frames[n++];
        if (f->width > fw) fw = f->width;
        if (f->height > fh) fh = f->height;
    }
    // Hizalama: kareler ayni tuvalde cizildiyse (sinirlar ortusur) tuvaldeki yerleri korunur (adim, inip kalkma); figur her
    // karede tuvalin baska yerindeyse (birlesik kutu tek figurden cok buyuk) her kare kendi sinirindan alinir ve ayaklari
    // (alt orta) ayni noktaya oturur.
    static int ox[ED_CI_FILES], oy[ED_CI_FILES], bx0[ED_CI_FILES], by0[ED_CI_FILES], bx1[ED_CI_FILES], by1[ED_CI_FILES];
    static bool drawn[ED_CI_FILES];
    int max_w = 0, max_h = 0;
    memset(drawn, 0, sizeof(drawn));
    for (int i = 0; i < n && ok; ++i) {
        ox[i] = (fw - frames[i].width) / 2, oy[i] = fh - frames[i].height; // farkli olculu kareler alt ortadan
        drawn[i] = EdImgBounds(frames[i].pixels, frames[i].width, frames[i].height, &bx0[i], &by0[i], &bx1[i], &by1[i]);
        if (!drawn[i]) continue;
        if (bx1[i] - bx0[i] > max_w) max_w = bx1[i] - bx0[i];
        if (by1[i] - by0[i] > max_h) max_h = by1[i] - by0[i];
        if (bx0[i] + ox[i] < ux0) ux0 = bx0[i] + ox[i];
        if (by0[i] + oy[i] < uy0) uy0 = by0[i] + oy[i];
        if (bx1[i] + ox[i] > ux1) ux1 = bx1[i] + ox[i];
        if (by1[i] + oy[i] > uy1) uy1 = by1[i] + oy[i];
    }
    if (ok && ux1 > ux0 && ((f32)(ux1 - ux0) > 1.5f * (f32)max_w || (f32)(uy1 - uy0) > 1.3f * (f32)max_h)) {
        ux0 = uy0 = 1 << 30, ux1 = uy1 = 0;
        for (int i = 0; i < n; ++i) {
            if (!drawn[i]) continue;
            ox[i] = fw / 2 - (bx0[i] + bx1[i]) / 2, oy[i] = fh - by1[i]; // ayak noktasi tuvalin alt ortasina
            if (bx0[i] + ox[i] < ux0) ux0 = bx0[i] + ox[i];
            if (by0[i] + oy[i] < uy0) uy0 = by0[i] + oy[i];
            if (bx1[i] + ox[i] > ux1) ux1 = bx1[i] + ox[i];
            if (by1[i] + oy[i] > uy1) uy1 = by1[i] + oy[i];
        }
    }
    if (ok && ux1 <= ux0) ok = EdFail("Karelerde çizim yok.");
    int w = 0, h = 0, dw = 0, dh = 0;
    if (ok) {
        ux0 -= 2, uy0 -= 2, ux1 += 2, uy1 += 2; // kenar payi (tuvalin disi seffaf)
        w = ux1 - ux0, h = uy1 - uy0, dw = w, dh = h;
        if (ed_ci.target_h > 0 && h > ed_ci.target_h) dh = ed_ci.target_h, dw = (int)((f32)w * (f32)dh / (f32)h + 0.5f);
        if (dw < 1) dw = 1;
        ok = ((size_t)dw * (size_t)cols <= 8192 && (size_t)dh * (size_t)rows <= 8192) || EdFail("Sayfa çok büyük (en çok 8192 px).");
    }
    u32* strip = ok ? calloc((size_t)dw * cols * (size_t)dh * rows, 4) : NULL;
    u32* cell = ok ? malloc((size_t)w * h * 4) : NULL;
    u32* scaled = ok ? malloc((size_t)dw * dh * 4) : NULL;
    if (ok && (!strip || !cell || !scaled)) ok = EdFail("Bellek yetmedi.");
    for (int k = 0; k < cells && ok; ++k) {
        int i = file[k];
        if (i < 0 || i >= n) continue;
        memset(cell, 0, (size_t)w * h * 4);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                int sx = ux0 + x - ox[i], sy = uy0 + y - oy[i];
                if (sx >= 0 && sy >= 0 && sx < frames[i].width && sy < frames[i].height) cell[y * w + (flip[k] ? w - 1 - x : x)] = frames[i].pixels[sy * frames[i].width + sx];
            }
        if (dw == w && dh == h)
            memcpy(scaled, cell, (size_t)w * h * 4);
        else
            EdImgResize(cell, w, h, scaled, dw, dh);
        for (int y = 0; y < dh; ++y)
            memcpy(strip + (size_t)(row[k] * dh + y) * dw * cols + (size_t)col[k] * dw, scaled + (size_t)y * dw, (size_t)dw * 4);
    }
    for (int i = 0; i < n; ++i) free(frames[i].pixels);
    free(cell);
    free(scaled);
    if (!ok) {
        free(strip);
        return false;
    }
    free(ed_ci.sheet.pixels);
    ed_ci.sheet = (MagImage){0};
    ed_ci.sheet.pixels = strip, ed_ci.sheet.width = dw * cols, ed_ci.sheet.height = dh * rows;
    ed_ci.cell_w = ed_ci.guess_w = ed_ci.frame_w = dw, ed_ci.cell_h = ed_ci.guess_h = ed_ci.frame_h = dh;
    ed_ci.changed = true;
    return true;
}
// Kare dizisi: tek seride, dosya sirasiyla.
static bool EdCiCompose(void) {
    static int file[ED_CI_FILES], row[ED_CI_FILES], col[ED_CI_FILES];
    static bool flip[ED_CI_FILES];
    for (int i = 0; i < ed_ci.count; ++i) file[i] = i, row[i] = 0, col[i] = i, flip[i] = false;
    return EdCiComposeGrid(ed_ci.count, file, row, col, flip, 1, ed_ci.count);
}
// Kareli sayfa: butun hucreler ayni kutuyla (hucre icindeki birlesik opak sinir + 2 px) kirpilir, oyundaki boy sinirindan
// buyukse ayni oranda kucultulur; hizalama korunur. Donus: degisti.
static bool EdCiTrimSheet(void) {
    int cw = ed_ci.cell_w, ch = ed_ci.cell_h, columns = ed_ci.sheet.width / cw, rows = ed_ci.sheet.height / ch;
    if (cw < 1 || ch < 1 || columns < 1 || rows < 1) return false;
    int x0 = cw, y0 = ch, x1 = 0, y1 = 0;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            for (int y = 0; y < ch; ++y)
                for (int x = 0; x < cw; ++x)
                    if ((ed_ci.sheet.pixels[(size_t)(r * ch + y) * ed_ci.sheet.width + (size_t)(c * cw + x)] >> 24) > 16) {
                        if (x < x0) x0 = x;
                        if (y < y0) y0 = y;
                        if (x + 1 > x1) x1 = x + 1;
                        if (y + 1 > y1) y1 = y + 1;
                    }
    if (x1 <= x0) return false;
    x0 = x0 > 2 ? x0 - 2 : 0, y0 = y0 > 2 ? y0 - 2 : 0, x1 = x1 + 2 < cw ? x1 + 2 : cw, y1 = y1 + 2 < ch ? y1 + 2 : ch;
    int w = x1 - x0, h = y1 - y0, dw = w, dh = h;
    if (ed_ci.target_h > 0 && h > ed_ci.target_h) dh = ed_ci.target_h, dw = (int)((f32)w * (f32)dh / (f32)h + 0.5f);
    if (dw < 1) dw = 1;
    if (w == cw && h == ch && dw == w) return false;
    u32* out = calloc((size_t)dw * columns * (size_t)dh * rows, 4);
    u32* cell = malloc((size_t)w * h * 4);
    u32* scaled = malloc((size_t)dw * dh * 4);
    if (!out || !cell || !scaled) {
        free(out), free(cell), free(scaled);
        return false;
    }
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c) {
            for (int y = 0; y < h; ++y)
                memcpy(cell + (size_t)y * w, ed_ci.sheet.pixels + (size_t)(r * ch + y0 + y) * ed_ci.sheet.width + (size_t)(c * cw + x0), (size_t)w * 4);
            if (dw == w && dh == h)
                memcpy(scaled, cell, (size_t)w * h * 4);
            else
                EdImgResize(cell, w, h, scaled, dw, dh);
            for (int y = 0; y < dh; ++y)
                memcpy(out + (size_t)(r * dh + y) * dw * columns + (size_t)c * dw, scaled + (size_t)y * dw, (size_t)dw * 4);
        }
    free(cell), free(scaled), free(ed_ci.sheet.pixels);
    ed_ci.sheet.pixels = out, ed_ci.sheet.width = dw * columns, ed_ci.sheet.height = dh * rows;
    ed_ci.cell_w = ed_ci.guess_w = dw, ed_ci.cell_h = ed_ci.guess_h = dh;
    ed_ci.changed = true;
    return true;
}
// Dosya adindaki yon sozcugu (25.7c): 0 on, 1 sol yan, 2 sag yan, 3 arka, 4 yan (hangi yan belli degil), -1 yok.
static int EdCiDirWord(const wchar_t* path) {
    static const char* words[5][7] = {{"on", "onden", "front", "down", "asagi", "face", 0},
                                      {"sol", "soldan", "left", 0},
                                      {"sag", "sagdan", "right", 0},
                                      {"arka", "arkadan", "back", "up", "yukari", "behind", 0},
                                      {"yan", "yandan", "side", "profil", "profile", 0}};
    char base[64];
    EdImageName(path, base, sizeof(base));
    int found = -1;
    for (char* tok = base; *tok;) {
        char word[64];
        size_t n = 0;
        while (*tok && *tok != '_' && n + 1 < sizeof(word)) word[n++] = *tok++;
        while (n && word[n - 1] >= '0' && word[n - 1] <= '9') --n; // yan1, yan_2
        word[n] = 0;
        while (*tok == '_') ++tok;
        for (int d = 0; d < 5; ++d)
            for (int k = 0; words[d][k]; ++k)
                if (!strcmp(word, words[d][k]) && (found < 0 || (found == 4 && (d == 1 || d == 2)))) found = d; // "sol yan": sol
    }
    return found;
}
// Iki yan resmin siluetleri: b, a'nin aynasina a'nin kendisinden cok benziyorsa (oteki yana bakiyor) true.
static bool EdCiMirrored(const MagImage* a, const MagImage* b) {
    enum { GW = 24, GH = 48 };
    int x0[2], y0[2], x1[2], y1[2];
    const MagImage* im[2] = {a, b};
    for (int i = 0; i < 2; ++i)
        if (!EdImgBounds(im[i]->pixels, im[i]->width, im[i]->height, &x0[i], &y0[i], &x1[i], &y1[i])) return false;
    int same = 0, mirror = 0;
    for (int gy = 0; gy < GH; ++gy)
        for (int gx = 0; gx < GW; ++gx) {
            bool on[3];
            for (int i = 0; i < 3; ++i) { // 0: a, 1: a aynasi, 2: b
                const MagImage* m = im[i == 2];
                int k = i == 2, fx = i == 1 ? GW - 1 - gx : gx;
                int px = x0[k] + (x1[k] - x0[k]) * fx / GW + (x1[k] - x0[k]) / (2 * GW), py = y0[k] + (y1[k] - y0[k]) * gy / GH + (y1[k] - y0[k]) / (2 * GH);
                on[i] = (m->pixels[(size_t)py * m->width + px] >> 24) > 128;
            }
            same += on[0] == on[2], mirror += on[1] == on[2];
        }
    return mirror > same + GW * GH / 50;
}
// Gorunus resimlerinden onizleme seridi (on, sol, sag, arka; tabanlar hizali, 8 px aralik).
static void EdCiViewStrip(void) {
    int w = 0, h = 0;
    for (int v = 0; v < 4; ++v)
        if (ed_ci.views[v].pixels) w += ed_ci.views[v].width + 8, h = ed_ci.views[v].height > h ? ed_ci.views[v].height : h;
    free(ed_ci.sheet.pixels);
    ed_ci.sheet = (MagImage){0};
    if (w <= 0 || !(ed_ci.sheet.pixels = calloc((size_t)w * h, 4))) return;
    ed_ci.sheet.width = w, ed_ci.sheet.height = h;
    int x = 4;
    for (int v = 0; v < 4; ++v) {
        const MagImage* m = &ed_ci.views[v];
        if (!m->pixels) continue;
        for (int y = 0; y < m->height; ++y) memcpy(ed_ci.sheet.pixels + (size_t)(h - m->height + y) * w + x, m->pixels + (size_t)y * m->width, (size_t)m->width * 4);
        x += m->width + 8;
    }
}
static void EdCiFlipImage(MagImage* m) {
    for (int y = 0; y < m->height; ++y)
        for (int x = 0; x < m->width / 2; ++x) {
            u32* row = m->pixels + (size_t)y * m->width, t = row[x];
            row[x] = row[m->width - 1 - x], row[m->width - 1 - x] = t;
        }
}
// Yan resim saga bakiyor (ya da tersi): sol ve sag yan yer degistirir; yalniz bir yan varsa aynalanir.
static void EdCiFlipSide(void) {
    ed_ci.side_flip = !ed_ci.side_flip;
    if (ed_ci.views[1].pixels && ed_ci.views[2].pixels) {
        MagImage t = ed_ci.views[1];
        ed_ci.views[1] = ed_ci.views[2], ed_ci.views[2] = t;
        int f = ed_ci.view_file[1];
        ed_ci.view_file[1] = ed_ci.view_file[2], ed_ci.view_file[2] = f;
    } else if (ed_ci.views[1].pixels)
        EdCiFlipImage(&ed_ci.views[1]);
    EdCiViewStrip();
}
// Yonlu duruslar: her dosyanin adinda yon sozcugu ve en az iki ayri yon. Belirsiz ikinci yan: ilkinin aynasiysa sag yan,
// degilse (ayni yone bakan ikinci kare) kullanilmaz. Gorunusler ayni kutuyla degil, ayni oranla kucultulur (boylari korunur).
// Donus: 1 yonlu, 0 degil, -1 hata.
static int EdCiViews(void) {
    int dir[ED_CI_FILES], mask = 0;
    for (int i = 0; i < ed_ci.count; ++i) {
        dir[i] = EdCiDirWord(ed_ci.paths[i]);
        if (dir[i] < 0) return 0;
        mask |= 1 << (dir[i] == 4 ? 1 : dir[i]);
    }
    if ((mask & (mask - 1)) == 0) return 0; // tek yon: kare dizisi
    for (int v = 0; v < 4; ++v) ed_ci.view_file[v] = -1;
    int unused = 0, spare = -1;
    for (int pass = 0; pass < 2; ++pass) // once acik yonler, sonra belirsiz yanlar
        for (int i = 0; i < ed_ci.count; ++i) {
            if ((dir[i] == 4) != (pass == 1)) continue;
            int v = dir[i] == 4 ? (ed_ci.view_file[1] < 0 ? 1 : -1) : dir[i];
            if (v >= 0 && ed_ci.view_file[v] < 0)
                ed_ci.view_file[v] = i;
            else if (dir[i] == 4 && spare < 0 && ed_ci.view_file[2] < 0)
                spare = i;
            else
                ++unused;
        }
    MagImage raw[4] = {0}, extra = {0};
    int bx0[4], by0[4], bx1[4], by1[4], tallest = 0;
    bool ok = true;
    for (int v = 0; v < 4 && ok; ++v) {
        if (ed_ci.view_file[v] < 0) continue;
        ok = EdLoadPng(ed_ci.paths[ed_ci.view_file[v]], &raw[v]) || EdFail("PNG okunamadı.");
        if (ok && !EdImgBounds(raw[v].pixels, raw[v].width, raw[v].height, &bx0[v], &by0[v], &bx1[v], &by1[v])) ok = EdFail("Resimde çizim yok.");
        if (ok && by1[v] - by0[v] > tallest) tallest = by1[v] - by0[v];
    }
    if (ok && spare >= 0 && EdLoadPng(ed_ci.paths[spare], &extra)) {
        if (raw[1].pixels && EdCiMirrored(&raw[1], &extra) && EdImgBounds(extra.pixels, extra.width, extra.height, &bx0[2], &by0[2], &bx1[2], &by1[2])) {
            raw[2] = extra, extra = (MagImage){0}, ed_ci.view_file[2] = spare;
            if (by1[2] - by0[2] > tallest) tallest = by1[2] - by0[2];
        } else
            ++unused;
    } else if (spare >= 0)
        ++unused;
    free(extra.pixels);
    f32 k = ed_ci.target_h > 0 && tallest + 4 > ed_ci.target_h ? (f32)ed_ci.target_h / (f32)(tallest + 4) : 1.0f;
    for (int v = 0; v < 4 && ok; ++v) {
        if (!raw[v].pixels) continue;
        int x0 = bx0[v] > 2 ? bx0[v] - 2 : 0, y0 = by0[v] > 2 ? by0[v] - 2 : 0, x1 = bx1[v] + 2 < raw[v].width ? bx1[v] + 2 : raw[v].width,
            y1 = by1[v] + 2 < raw[v].height ? by1[v] + 2 : raw[v].height, w = x1 - x0, h = y1 - y0;
        int dw = (int)((f32)w * k + 0.5f), dh = (int)((f32)h * k + 0.5f);
        dw = dw < 1 ? 1 : dw, dh = dh < 1 ? 1 : dh;
        u32* crop = malloc((size_t)w * h * 4);
        u32* out = malloc((size_t)dw * dh * 4);
        if (!crop || !out) {
            free(crop), free(out);
            ok = EdFail("Bellek yetmedi.");
            break;
        }
        for (int y = 0; y < h; ++y) memcpy(crop + (size_t)y * w, raw[v].pixels + (size_t)(y0 + y) * raw[v].width + x0, (size_t)w * 4);
        if (dw == w && dh == h)
            memcpy(out, crop, (size_t)w * h * 4);
        else
            EdImgResize(crop, w, h, out, dw, dh);
        free(crop);
        free(ed_ci.views[v].pixels);
        ed_ci.views[v] = (MagImage){0};
        ed_ci.views[v].pixels = out, ed_ci.views[v].width = dw, ed_ci.views[v].height = dh;
    }
    for (int v = 0; v < 4; ++v) free(raw[v].pixels);
    if (!ok) return -1;
    if (!ed_ci.views[1].pixels && ed_ci.views[2].pixels) { // yalniz sag yan: aynasi sol yan (iskelet sagi aynalar)
        ed_ci.views[1] = ed_ci.views[2], ed_ci.views[2] = (MagImage){0};
        ed_ci.view_file[1] = ed_ci.view_file[2], ed_ci.view_file[2] = -1;
        EdCiFlipImage(&ed_ci.views[1]);
    }
    EdCiViewStrip();
    { // ad: yon sozcugunden onceki kisim (erk_on -> erk)
        char base[64], prefix[64] = "";
        EdImageName(ed_ci.paths[0], base, sizeof(base));
        for (char* tok = base; *tok;) {
            char* start = tok;
            while (*tok && *tok != '_') ++tok;
            char save = *tok;
            *tok = 0;
            wchar_t probe[80];
            swprintf_s(probe, 80, L"%hs.png", start);
            bool direction = EdCiDirWord(probe) >= 0;
            *tok = save;
            if (direction) break;
            snprintf(prefix + strlen(prefix), sizeof(prefix) - strlen(prefix), "%s%.*s", prefix[0] ? "_" : "", (int)(tok - start), start);
            while (*tok == '_') ++tok;
        }
        EdCiDefaultName(prefix[0] ? prefix : "karakter");
        strcpy_s(ed_ci.name, sizeof(ed_ci.name), ed_ci_default);
    }
    char list[96] = "";
    static const char* names[4] = {"ön", "sol yan", "sağ yan", "arka"};
    for (int v = 0; v < 4; ++v)
        if (ed_ci.views[v].pixels) snprintf(list + strlen(list), sizeof(list) - strlen(list), "%s%s", list[0] ? ", " : "", names[v]);
    snprintf(ed_ci.info, sizeof(ed_ci.info), "Yönler: %s%s. Eksik yan, karşı yanın aynası olur%s.", list,
             ed_ci.views[2].pixels ? "" : " (sağ yan, sol yanın aynası)", unused ? "; aynı yöndeki fazla resim kullanılmadı" : "");
    return 1;
}
// Dosya adindaki hareket sozcugu: durum (MAG_ANIM_*) ya da -1.
static int EdCiStateWord(const wchar_t* path) {
    static const char* words[MAG_ANIM_COUNT][8] = {
        {"idle", "bekle", "bekleme", "stand", "durus", "breathe", 0}, {"walk", "walking", "yuru", "yurume", "yuruyus", 0},
        {"run", "running", "kos", "kosu", "sprint", 0},              {"attack", "saldiri", "vurus", "slash", "punch", "swing", 0},
        {"hurt", "hasar", "damage", "hit", "darbe", 0},               {"death", "die", "dead", "olum", "olu", 0},
        {"dodge", "roll", "kacin", "kacis", "kacma", 0},              {"pickup", "pick", "esya", "topla", "al", 0},
        {"open", "ac", "kapi", "use", "kullan", 0},                   {"talk", "konus", "konusma", "speak", 0},
        {"fall", "dus", "dusme", "jump", "zipla", 0},                 {"climb", "tirman", "tirmanma", "ladder", 0}};
    char base[64];
    EdImageName(path, base, sizeof(base));
    for (char* tok = base; *tok;) {
        char word[64];
        size_t n = 0;
        while (*tok && *tok != '_' && n + 1 < sizeof(word)) word[n++] = *tok++;
        while (n && word[n - 1] >= '0' && word[n - 1] <= '9') --n;
        word[n] = 0;
        while (*tok == '_') ++tok;
        for (int s = 0; s < MAG_ANIM_COUNT; ++s)
            for (int k = 0; words[s][k]; ++k)
                if (!strcmp(word, words[s][k])) return s;
    }
    return -1;
}
// Hazir animasyon kareleri: hareket (ve yon) sozcuklu dosyalar hareket x yon satirlarina dizilir, klipler baglanir.
// Donus: 1 yapildi, 0 bu tur degil, -1 hata.
static int EdCiNamedFrames(void) {
    static int state_of[ED_CI_FILES], dir_of[ED_CI_FILES];
    int named = 0, with_dir = 0;
    for (int i = 0; i < ed_ci.count; ++i) {
        state_of[i] = EdCiStateWord(ed_ci.paths[i]);
        int d = EdCiDirWord(ed_ci.paths[i]);
        dir_of[i] = d == 4 ? 1 : d; // "yan": sol yan
        named += state_of[i] >= 0, with_dir += dir_of[i] >= 0;
    }
    if (named < 2 || named * 2 < ed_ci.count) return 0;
    for (int i = 0; i < ed_ci.count; ++i) // hareketi yazilmamis kare: tek hareket varsa ona, yoksa beklemeye
        if (state_of[i] < 0) state_of[i] = MAG_ANIM_IDLE;
    int dirs = with_dir > 0 ? 4 : 1, count[MAG_ANIM_COUNT][4] = {{0}}, block = 0, cols = 0;
    for (int i = 0; i < ed_ci.count; ++i) {
        if (dir_of[i] < 0) dir_of[i] = 0;
        if (dirs == 1) dir_of[i] = 0;
        ++count[state_of[i]][dir_of[i]];
    }
    static int file[ED_CI_FILES * 2], row[ED_CI_FILES * 2], col[ED_CI_FILES * 2];
    static bool flip[ED_CI_FILES * 2];
    int cells = 0, state_row[MAG_ANIM_COUNT];
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        state_row[s] = -1;
        int any = 0;
        for (int d = 0; d < 4; ++d) any += count[s][d];
        if (!any) continue;
        state_row[s] = block * dirs, ++block;
        for (int d = 0; d < dirs; ++d) {
            // kaynak yon: kendisi; yoksa sag<->sol ayna; yoksa asagi<->yukari; yoksa ilk bulunan
            int from = d, mirror = 0;
            if (!count[s][d]) {
                if ((d == 1 || d == 2) && count[s][3 - d]) from = 3 - d, mirror = 1;
                else if ((d == 0 || d == 3) && count[s][3 - d]) from = 3 - d;
                else for (int e = 0; e < 4; ++e) if (count[s][e]) { from = e; break; }
            }
            int c = 0;
            for (int i = 0; i < ed_ci.count && cells < ED_CI_FILES * 2; ++i)
                if (state_of[i] == s && dir_of[i] == from)
                    file[cells] = i, row[cells] = state_row[s] + d, col[cells] = c++, flip[cells] = mirror, ++cells;
            if (c > cols) cols = c;
        }
    }
    if (!cells || !EdCiComposeGrid(cells, file, row, col, flip, block * dirs, cols)) return cells ? -1 : 0;
    ed_ci.dirs = dirs;
    size_t at = 0;
    at += (size_t)snprintf(ed_ci.info, sizeof(ed_ci.info), "%d kare, %s: ", ed_ci.count, dirs == 4 ? "4 yön" : "tek yön");
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        if (state_row[s] < 0) continue;
        int frames = 0;
        for (int d = 0; d < 4; ++d) frames = count[s][d] > frames ? count[s][d] : frames;
        ed_ci.clips[s] = (EdCiClip){true, state_row[s], 0, frames};
        if (at < sizeof(ed_ci.info) - 24) at += (size_t)snprintf(ed_ci.info + at, sizeof(ed_ci.info) - at, "%s%s %d", at > 14 && ed_ci.info[at - 2] != ':' ? ", " : "", mag_anim_names[s], frames);
    }
    if (!ed_ci.clips[MAG_ANIM_IDLE].on) // motor bekleme ister: ilk hareketin ilk karesi
        for (int s = 0; s < MAG_ANIM_COUNT; ++s)
            if (state_row[s] >= 0) {
                ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, state_row[s], 0, 1};
                break;
            }
    if (dirs == 4 && at < sizeof(ed_ci.info) - 40) snprintf(ed_ci.info + at, sizeof(ed_ci.info) - at, ". Eksik yönler aynalandı ya da kopyalandı.");
    return 1;
}
// Birakilan/secilen yollardan klasorleri acar (icindeki PNG ve Aseprite dosyalari). Donus: dosya sayisi.
static int EdCiExpand(const wchar_t* const* paths, int n) {
    int count = 0;
    for (int i = 0; i < n && count < ED_CI_FILES; ++i) {
        DWORD at = GetFileAttributesW(paths[i]);
        if (at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY)) {
            wcscpy_s(ed_ci.paths[count++], 1024, paths[i]);
            continue;
        }
        wchar_t pattern[1100];
        swprintf_s(pattern, 1100, L"%ls\\*", paths[i]);
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pattern, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            const wchar_t* e = wcsrchr(fd.cFileName, L'.');
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !e || (_wcsicmp(e, L".png") && _wcsicmp(e, L".aseprite") && _wcsicmp(e, L".ase"))) continue;
            if (count < ED_CI_FILES) swprintf_s(ed_ci.paths[count++], 1024, L"%ls\\%ls", paths[i], fd.cFileName);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return count;
}
// Dosyalari siniflar. Sonuc ed_ci'de (tur, onizleme gorseli, tahminler, varsayilan klipler).
static bool EdCiOpen(const wchar_t* const* paths, int n) {
    EdCiClear();
    if (n < 1) return EdFail("Dosya yok.");
    n = EdCiExpand(paths, n);
    if (n < 1) return EdFail("Klasörde PNG ya da Aseprite dosyası yok.");
    for (int i = 1; i < n; ++i) // sayisal sira
        for (int j = i; j > 0 && EdNaturalCompare(ed_ci.paths[j - 1], ed_ci.paths[j]) > 0; --j) {
            static wchar_t swap[1024];
            wcscpy_s(swap, 1024, ed_ci.paths[j]);
            wcscpy_s(ed_ci.paths[j], 1024, ed_ci.paths[j - 1]);
            wcscpy_s(ed_ci.paths[j - 1], 1024, swap);
        }
    ed_ci.count = n, ed_ci.dirs = 4, ed_ci.facing = 2, ed_ci.fps = 8, ed_ci.target_h = 256;
    char base[64];
    EdImageName(ed_ci.paths[0], base, sizeof(base));
    { // ad: sondaki rakam ve _ atilir (yuru_01 -> yuru)
        size_t m = strlen(base);
        while (m > 1 && ((base[m - 1] >= '0' && base[m - 1] <= '9') || base[m - 1] == '_')) base[--m] = 0;
        EdCiDefaultName(base);
        strcpy_s(ed_ci.name, sizeof(ed_ci.name), ed_ci_default);
    }
    const wchar_t* ext = wcsrchr(ed_ci.paths[0], L'.');
    if (ext && (!_wcsicmp(ext, L".aseprite") || !_wcsicmp(ext, L".ase"))) { // etiketler klip olur
        ed_ci.kind = ed_ci.suggested = ED_CI_ASE_SHEET;
        snprintf(ed_ci.info, sizeof(ed_ci.info), "Aseprite: etiketler klip olur.");
        return true;
    }
    for (int i = 0; i < n; ++i) {
        const wchar_t* e = wcsrchr(ed_ci.paths[i], L'.');
        if (!e || _wcsicmp(e, L".png")) return EdFail("Karakter için PNG ya da Aseprite dosyaları bırakılır.");
    }
    if (n >= 2) { // hazir animasyon kareleri: hareket sozcuklu dosya adlari (19 Ekim)
        int named = EdCiNamedFrames();
        if (named < 0) return false;
        if (named > 0) {
            ed_ci.kind = ed_ci.suggested = ED_CI_SHEET;
            return true;
        }
    }
    if (n >= 2 && n <= 8) { // yonlu duruslar (25.7c)
        int views = EdCiViews();
        if (views < 0) return false;
        if (views > 0) {
            ed_ci.kind = ed_ci.suggested = ED_CI_VIEWS;
            return true;
        }
    }
    if (n >= 2) { // kare dizisi
        if (!EdCiCompose()) return false;
        ed_ci.kind = ed_ci.suggested = ED_CI_SHEET;
        ed_ci.clips[MAG_ANIM_WALK] = (EdCiClip){true, 0, 0, n};
        ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, 0, 0, 1};
        ed_ci.dirs = 1;
        snprintf(ed_ci.info, sizeof(ed_ci.info), "%d kare sayısal sırayla tek seride dizildi (%d × %d px). Yürüme ve bekleme hazır.", n,
                 ed_ci.frame_w, ed_ci.frame_h);
        return true;
    }
    if (!EdLoadPng(ed_ci.paths[0], &ed_ci.sheet)) return EdFail("PNG okunamadı.");
    int cells = EdSheetGuess(&ed_ci.sheet, &ed_ci.guess_w, &ed_ci.guess_h);
    ed_ci.cell_w = ed_ci.guess_w, ed_ci.cell_h = ed_ci.guess_h;
    if (cells >= 2) {
        ed_ci.kind = ed_ci.suggested = ED_CI_SHEET;
        int columns = ed_ci.sheet.width / ed_ci.cell_w, rows = ed_ci.sheet.height / ed_ci.cell_h;
        ed_ci.dirs = rows >= 4 ? 4 : 1;
        ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, 0, 0, 1};
        if (columns >= 2) ed_ci.clips[MAG_ANIM_WALK] = (EdCiClip){true, 0, 0, columns};
        bool trimmed = EdCiTrimSheet();
        snprintf(ed_ci.info, sizeof(ed_ci.info), "Kareli sayfa: %d × %d hücre (%d × %d px)%s.", columns, rows, ed_ci.cell_w, ed_ci.cell_h,
                 trimmed ? ", boş kenarlar kırpıldı" : "");
    } else {
        ed_ci.kind = ed_ci.suggested = ED_CI_POSE;
        ed_ci.changed = EdCiFit(&ed_ci.sheet, ed_ci.target_h);
        ed_ci.cell_w = ed_ci.sheet.width, ed_ci.cell_h = ed_ci.sheet.height;
        snprintf(ed_ci.info, sizeof(ed_ci.info), "Tek duruş: %d × %d px%s.", ed_ci.sheet.width, ed_ci.sheet.height,
                 ed_ci.changed ? " (boş kenarlar kırpıldı)" : "");
    }
    return true;
}
// Yonlu duruslar -> dort yonlu duran karakter (27.5d): satir sirasi asagi, sol, sag, yukari; hucre en buyuk gorunus, gorunus
// tabanda ortada. Eksik yan aynalanir (sol <-> sag), eksik on/arka digerinden ya da yandan kopyalanir. Bekleme klibi 1 kare.
static bool EdCiViewsToSheet(void) {
    int w = 0, h = 0, have = 0;
    for (int v = 0; v < 4; ++v)
        if (ed_ci.views[v].pixels) {
            ++have;
            if (ed_ci.views[v].width > w) w = ed_ci.views[v].width;
            if (ed_ci.views[v].height > h) h = ed_ci.views[v].height;
        }
    if (!have || w <= 0 || h <= 0) return EdFail("Yön resmi yok.");
    u32* px = calloc((size_t)w * h * 4, 4);
    if (!px) return EdFail("Bellek yetmedi.");
    for (int row = 0; row < 4; ++row) {
        int src = row;
        bool mirror = false;
        if (!ed_ci.views[src].pixels && (row == 1 || row == 2) && ed_ci.views[3 - row].pixels) src = 3 - row, mirror = true; // sol <-> sag
        if (!ed_ci.views[src].pixels) src = row == 0 ? 3 : row == 3 ? 0 : src; // on <-> arka
        if (!ed_ci.views[src].pixels)
            for (int k = 0; k < 4 && !ed_ci.views[src].pixels; ++k) src = k;
        const MagImage* m = &ed_ci.views[src];
        int ox = (w - m->width) / 2, oy = h - m->height;
        for (int y = 0; y < m->height; ++y)
            for (int x = 0; x < m->width; ++x) {
                int sx = mirror ? m->width - 1 - x : x;
                px[(size_t)(row * h + oy + y) * w + ox + x] = m->pixels[(size_t)y * m->width + sx];
            }
    }
    free(ed_ci.sheet.pixels);
    ed_ci.sheet = (MagImage){0};
    ed_ci.sheet.pixels = px, ed_ci.sheet.width = w, ed_ci.sheet.height = h * 4;
    ed_ci.cell_w = w, ed_ci.cell_h = h;
    ed_ci.kind = ED_CI_SHEET, ed_ci.dirs = 4, ed_ci.changed = true;
    memset(ed_ci.clips, 0, sizeof(ed_ci.clips));
    ed_ci.clips[MAG_ANIM_IDLE] = (EdCiClip){true, 0, 0, 1};
    return true;
}
// Sayfa kurulumu: secili hucre araligini duruma atar (count 0: kaldirir).
static void EdCiAssign(int state, int row, int col, int count) {
    if (state < 0 || state >= MAG_ANIM_COUNT) return;
    ed_ci.clips[state] = (EdCiClip){count > 0, row, col, count};
}
// Sayfali karakteri olusturur: gorsel (degistiyse yeni PNG) ve animasyon. Donus: animasyonun sirasi.
static int EdCiFinishSheet(void) {
    if (!EdContentName(ed_ci.name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar).");
        return -1;
    }
    int columns = ed_ci.cell_w > 0 ? ed_ci.sheet.width / ed_ci.cell_w : 0, rows = ed_ci.cell_h > 0 ? ed_ci.sheet.height / ed_ci.cell_h : 0;
    if (columns < 1 || rows < 1 || ed_ci.sheet.width % ed_ci.cell_w || ed_ci.sheet.height % ed_ci.cell_h) {
        EdFail("Hücre boyu görsele tam bölünmeli.");
        return -1;
    }
    bool any = false;
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) any = any || ed_ci.clips[s].on;
    if (!any) {
        EdFail("En az bir duruma kare ata (Bekle, Yürü…).");
        return -1;
    }
    char image_name[48], ref[80];
    snprintf(image_name, sizeof(image_name), "%s_sheet", ed_ci.name);
    int image;
    if (ed_ci.changed || ed_ci.count > 1) { // birlesik/kirpilmis: once gecici PNG
        wchar_t temp[1024], file[1100];
        if (!GetTempPathW(1024, temp)) {
            EdFail("Geçici klasör yok.");
            return -1;
        }
        swprintf_s(file, 1100, L"%lsmag_%hs.png", temp, image_name);
        if (!AseSavePng(file, ed_ci.sheet.pixels, ed_ci.sheet.width, ed_ci.sheet.height)) {
            EdFail("Sayfa yazılamadı.");
            return -1;
        }
        image = EdImportImage(file, image_name);
        DeleteFileW(file);
    } else
        image = EdImportImage(ed_ci.paths[0], image_name);
    if (image < 0) return -1;
    static char text[4096];
    size_t at = 0;
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[image].id);
    AseAppend(text, sizeof(text), &at, "MAG_ANIM 1\n# Karakter ekle ile kuruldu (Animator).\nsheet %s %d %d\n", ref, ed_ci.cell_w, ed_ci.cell_h);
    if (ed_ci.dirs == 1) AseAppend(text, sizeof(text), &at, "directions 1\nfacing %s\n", ed_ci.facing == 1 ? "left" : "right");
    for (int s = 0; s < MAG_ANIM_COUNT; ++s) {
        const EdCiClip* c = &ed_ci.clips[s];
        if (!c->on) continue;
        bool loop = s == MAG_ANIM_IDLE || s == MAG_ANIM_WALK || s == MAG_ANIM_RUN || s == MAG_ANIM_TALK || s == MAG_ANIM_FALL || s == MAG_ANIM_CLIMB;
        AseAppend(text, sizeof(text), &at, "clip %s %d %d %d %d %s\n", mag_anim_names[s], c->row, c->col, c->count, ed_ci.fps, loop ? "loop" : "once");
    }
    static char copy[4096];
    static MagAnimSet set;
    char image_ref[256];
    strcpy_s(copy, sizeof(copy), text);
    if (!MagParseAnim(copy, &set, image_ref)) {
        EdFail(MagAnimationError());
        return -1;
    }
    if (!MagCheckAnimImage(&set, &ed_ci.sheet)) {
        EdFail(MagAnimationError());
        return -1;
    }
    char id[80], file[96];
    snprintf(id, sizeof(id), "anim.%s", ed_ci.name);
    snprintf(file, sizeof(file), "animations/%s.animag", ed_ci.name);
    return EdRegisterContent(MAG_CONTENT_ANIMATION, id, file, text, NULL);
}
