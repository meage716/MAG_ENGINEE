// Paletler (28.4, model): bir gorselin renkleri palet resminde durur (project.mag "palette @image.x @image.y"); ilk satir
// cizimin renkleri, alttaki her satir bir palet. Nesne, yaratik, oyuncu ve ara sahne katmani PALETTE numarasiyla secer
// (motor: renderer/images.c). Burada palet resmi cizimden uretilir, satir eklenir, renkler yazilir; her islem dosyaya
// yazilir ve geri alinir. Pencere: shell/shell_palette.c.
enum { ED_PALETTE_ROWS = 64 }; // pencerenin urettigi en cok palet (motor siniri 255)
static const MagPaletteDef* EdPaletteLinkOf(int asset) {
    if (asset < 0 || asset >= ed.project.count) return NULL;
    for (int i = 0; i < ed.project.palette_count; ++i)
        if (!strcmp(ed.project.palettes[i].image + 1, ed.project.entries[asset].id)) return &ed.project.palettes[i];
    return NULL;
}
static int EdPaletteAsset(int asset) { // gorselin palet resmi (proje icerigi) ya da -1
    const MagPaletteDef* p = EdPaletteLinkOf(asset);
    return p ? EdFindAsset(p->palette) : -1;
}
static const MagImage* EdPaletteImage(int asset) {
    int palette = EdPaletteAsset(asset);
    return palette < 0 ? NULL : MagImageAt(MagLoadImage(ed.project.entries[palette].file));
}
static int EdPaletteRows(int asset) { // palet sayisi (cizimin kendi renkleri haric)
    const MagImage* p = EdPaletteImage(asset);
    return p ? p->height - 1 : 0;
}
// Gorselin dosyasindan proje icerigi (cizim onizlemeleri gorsel tablosunun sirasini bilir).
static int EdPaletteOwner(int image) {
    if (image < 0 || image >= mag_image_count) return -1;
    char name[256];
    strcpy_s(name, sizeof(name), mag_images[image].name); // gorsel tablosu yolu '\\' ile tutabilir
    for (char* p = name; *p; ++p)
        if (*p == '\\') *p = '/';
    return EdFindAsset(name);
}
// Cizimdeki renkler (saydam olmayan, tekrarsiz), griler once, sonra tona ve parlakliga gore. cap asilirsa cap + 1.
static int EdPaletteOrder(const void* a, const void* b) {
    int key[2];
    for (int i = 0; i < 2; ++i) {
        u32 c = *(const u32*)(i ? b : a);
        int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), l = (int)(c & 255);
        int hi = r > g ? (r > l ? r : l) : g > l ? g : l, lo_c = r < g ? (r < l ? r : l) : g < l ? g : l, d = hi - lo_c;
        int hue = d * 8 <= hi || hi < 24 ? 0 : hi == r ? 1 + ((g - l) * 2 / d + 12) % 12 : hi == g ? 1 + 4 + (l - r) * 2 / d : 1 + 8 + (r - g) * 2 / d;
        key[i] = hue * 1024 + r * 2 + g * 5 / 2 + l / 2;
    }
    if (key[0] != key[1]) return key[0] - key[1];
    return *(const u32*)a < *(const u32*)b ? -1 : 1;
}
static int EdPaletteColors(int asset, u32* out, int cap) {
    const MagImage* im = asset >= 0 && asset < ed.project.count ? MagImageAt(MagLoadImage(ed.project.entries[asset].file)) : NULL;
    if (!im || cap > MAG_PALETTE_COLORS) return 0;
    u32 table[1024];
    u8 used[1024] = {0};
    int n = 0;
    u32 last = 0;
    for (size_t i = 0, total = (size_t)im->width * (size_t)im->height; i < total; ++i) {
        u32 c = im->pixels[i];
        if (c == last || !(c >> 24)) continue;
        last = c;
        c &= 0xFFFFFF;
        u32 k = (c * 2654435761u) >> 22;
        while (used[k] && table[k] != c) k = (k + 1) & 1023;
        if (used[k]) continue;
        if (n == cap) return cap + 1;
        used[k] = 1, table[k] = c, out[n++] = c;
    }
    qsort(out, (size_t)n, sizeof(*out), EdPaletteOrder);
    return n;
}
// Yeni pikselleri palet resmine yazar (dosya, gorsel tablosu, geri al adimi). pixels: malloc, sahiplenir.
static bool EdPaletteStore(int palette, u32* pixels, int w, int h) {
    if (!pixels) return EdFail("Bellek yetmedi.");
    int image = MagLoadImage(ed.project.entries[palette].file);
    if (!EdSheetPng(palette, image, pixels, w, h)) {
        free(pixels);
        return false;
    }
    MagPaletteStale();
    ++ed_revision;
    return true;
}
static bool EdPaletteLink(int asset, int palette) { // palette -1: bag kalkar (palet resmi projede kalir)
    char image[72], line[200] = "";
    snprintf(image, sizeof(image), "@%s", ed.project.entries[asset].id);
    if (palette >= 0) snprintf(line, sizeof(line), "palette %s @%s", image, ed.project.entries[palette].id);
    return EdSetManifestLine("palette", image, NULL, line);
}
// Cizimin renklerinden palet resmi: ilk satir renkler, altinda ayni renklerle ilk palet. Donus: gorselin yeni sirasi (-1 hata).
static bool EdPaletteNew(int asset) {
    u32 colors[MAG_PALETTE_COLORS];
    int n = EdPaletteColors(asset, colors, MAG_PALETTE_COLORS);
    if (n > MAG_PALETTE_COLORS)
        return EdFail("Bu çizimde 256'dan çok renk var. Palet, az renkli (piksel) çizimler içindir; boyalı resme uygulanamaz.");
    if (n < 1) return EdFail("Görsel okunamadı ya da tamamen saydam.");
    char name[48] = "", id[72], file[96], base[64], keep[72];
    const char* dot = strchr(ed.project.entries[asset].id, '.');
    snprintf(base, sizeof(base), "%.33s_palet", dot ? dot + 1 : ed.project.entries[asset].id);
    snprintf(keep, sizeof(keep), "@%s", ed.project.entries[asset].id);
    for (int k = 1; k < 1000; ++k) { // bos ad: kate_palet, kate_palet_2 ...
        if (k == 1) snprintf(name, sizeof(name), "%s", base);
        else snprintf(name, sizeof(name), "%.36s_%d", base, k);
        snprintf(id, sizeof(id), "@image.%s", name);
        if (EdFindAsset(id) < 0) break;
    }
    snprintf(id, sizeof(id), "image.%s", name);
    snprintf(file, sizeof(file), "sprites/%s.png", name);
    u32* px = malloc((size_t)n * 2 * 4);
    wchar_t temp[1024], dir[900];
    if (!px || !GetTempPathW(900, dir)) {
        free(px);
        return EdFail("Bellek yetmedi.");
    }
    for (int i = 0; i < n; ++i) px[i] = px[n + i] = 0xFF000000u | colors[i];
    swprintf_s(temp, 1024, L"%lsmag-palet-%lu.png", dir, GetCurrentProcessId());
    bool ok = AseSavePng(temp, px, n, 2) || EdFail("Palet resmi yazılamadı.");
    free(px);
    int palette = ok ? EdRegisterContent(MAG_CONTENT_IMAGE, id, file, NULL, temp) : -1;
    DeleteFileW(temp);
    return palette >= 0 && EdPaletteLink(EdFindAsset(keep), palette);
}
static u32* EdPaletteCopy(int asset, int* palette, int* w, int* h, int more_w, int more_h) {
    const MagImage* p = EdPaletteImage(asset);
    *palette = EdPaletteAsset(asset);
    if (!p || p->height < 1) return NULL;
    *w = p->width + more_w, *h = p->height + more_h;
    u32* px = calloc((size_t)*w * (size_t)(*h > 0 ? *h : 1), 4);
    for (int y = 0; px && y < p->height && y < *h; ++y) memcpy(px + (size_t)y * *w, p->pixels + (size_t)y * p->width, (size_t)p->width * 4);
    return px;
}
// Yeni palet, from satirinin kopyasi (0: cizimin renkleri). Yeni paletin numarasi rows'a yazilir.
static bool EdPaletteAdd(int asset, int from, int* row) {
    int palette, w, h, rows = EdPaletteRows(asset);
    if (rows >= ED_PALETTE_ROWS) return EdFail("Bir çizimde en çok 64 palet.");
    u32* px = EdPaletteCopy(asset, &palette, &w, &h, 0, 1);
    if (!px) return EdFail("Palet resmi okunamadı.");
    if (from < 0 || from >= h - 1) from = 0;
    memcpy(px + (size_t)(h - 1) * w, px + (size_t)from * w, (size_t)w * 4);
    if (!EdPaletteStore(palette, px, w, h)) return false;
    if (row) *row = h - 1;
    return true;
}
static bool EdPaletteDropLast(int asset) { // yalniz sonuncu: otekilerin numarasi degismez
    int palette, w, h;
    if (EdPaletteRows(asset) < 2) return EdFail("Son palet silinmez: bağı kaldırmak için 'Paleti ayır'.");
    u32* px = EdPaletteCopy(asset, &palette, &w, &h, 0, -1);
    return px ? EdPaletteStore(palette, px, w, h) : EdFail("Palet resmi okunamadı.");
}
// Satirin renkleri (n: palet resminin eni). colors[i]: 0xRRGGBB.
static bool EdPaletteWrite(int asset, int row, const u32* colors, int n) {
    int palette, w, h;
    u32* px = EdPaletteCopy(asset, &palette, &w, &h, 0, 0);
    if (!px || row < 1 || row >= h || n > w) {
        free(px);
        return EdFail("Palet bulunamadı.");
    }
    for (int i = 0; i < n; ++i) px[(size_t)row * w + i] = 0xFF000000u | (colors[i] & 0xFFFFFF);
    return EdPaletteStore(palette, px, w, h);
}
// Cizimde olup palet resminin ilk satirinda olmayan renkler (cizim sonradan degisti). grow: sona eklenir, paletlerde ayni renk.
static int EdPaletteMissing(int asset, bool grow) {
    const MagImage* p = EdPaletteImage(asset);
    u32 colors[MAG_PALETTE_COLORS], add[MAG_PALETTE_COLORS];
    int n = p ? EdPaletteColors(asset, colors, MAG_PALETTE_COLORS) : 0, missing = 0;
    if (n > MAG_PALETTE_COLORS) return 0;
    for (int i = 0; i < n; ++i) {
        bool have = false;
        for (int k = 0; k < p->width && !have; ++k) have = (p->pixels[k] >> 24) && (p->pixels[k] & 0xFFFFFF) == colors[i];
        if (!have) add[missing++] = colors[i];
    }
    if (!grow || !missing) return missing;
    if (p->width + missing > MAG_PALETTE_COLORS) return EdFail("Palet resminde en çok 256 renk olur."), -1;
    int palette, w, h, at = p->width;
    u32* px = EdPaletteCopy(asset, &palette, &w, &h, missing, 0);
    for (int y = 0; px && y < h; ++y)
        for (int i = 0; i < missing; ++i) px[(size_t)y * w + at + i] = 0xFF000000u | add[i];
    return px && EdPaletteStore(palette, px, w, h) ? missing : -1;
}
