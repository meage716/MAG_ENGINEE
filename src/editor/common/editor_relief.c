// Kabarti (Eksikler 19, model): gorselin isik altindaki hacmi. project.mag'de `relief @image.x @image.x_kabarti`; kabarti
// resmi (normal harita) burada cizimden uretilir: siluetin kenari yuvarlanir, parlaklik ince ayrinti verir. Elle cizilmis
// ya da baska programdan gelen ayni boydaki resim de baglanabilir. Oyunda karanlik odada isik cizimin egimine gore vurur
// (motor: core/relief.c). Her islem dosyaya yazilir ve geri alinir.
enum { ED_RELIEF_PIXELS = 24 * 1024 * 1024 }; // uretilecek en buyuk resim (alan)
static int EdReliefAsset(int asset) { // gorselin kabarti resmi (proje icerigi) ya da -1
    if (asset < 0 || asset >= ed.project.count) return -1;
    for (int i = 0; i < ed.project.relief_count; ++i)
        if (!strcmp(ed.project.reliefs[i].image + 1, ed.project.entries[asset].id)) return EdFindAsset(ed.project.reliefs[i].palette);
    return -1;
}
static int EdReliefPercent(int asset) {
    for (int i = 0; asset >= 0 && i < ed.project.relief_count; ++i)
        if (!strcmp(ed.project.reliefs[i].image + 1, ed.project.entries[asset].id)) return ed.project.reliefs[i].percent;
    return 100;
}
static bool EdReliefLink(int asset, int relief, int percent) { // relief -1: bag kalkar (resim projede kalir)
    if (asset < 0 || asset >= ed.project.count) return EdFail("Görsel seçili değil.");
    char image[72], line[200] = "";
    snprintf(image, sizeof(image), "@%s", ed.project.entries[asset].id);
    if (relief >= 0) {
        const MagImage *a = MagImageAt(MagLoadImage(ed.project.entries[asset].file)), *b = MagImageAt(MagLoadImage(ed.project.entries[relief].file));
        if (!a || !b || a->width != b->width || a->height != b->height) return EdFail("Kabartı resmi, görselle aynı boyda olmalı.");
        if (percent == 100) snprintf(line, sizeof(line), "relief %s @%s", image, ed.project.entries[relief].id);
        else snprintf(line, sizeof(line), "relief %s @%s %d", image, ed.project.entries[relief].id, percent);
    }
    if (!EdSetManifestLine("relief", image, NULL, line)) return false;
    MagPaletteStale();
    ++ed_revision;
    return true;
}
// Cizimden egim: yukseklik = kenara uzaklik (yuvarlak profil, en cok `round` piksel) + parlaklik; egim komsulardan.
static u32* EdReliefPixels(const MagImage* im) {
    const int w = im->width, h = im->height;
    const size_t total = (size_t)w * (size_t)h;
    const f32 round = Clamp((f32)min(w, h) / 9.0f, 2.5f, 14.0f);
    f32* far_from = malloc(total * sizeof(f32));
    u32* out = malloc(total * 4);
    if (!far_from || !out) {
        free(far_from), free(out);
        return NULL;
    }
    for (size_t i = 0; i < total; ++i) far_from[i] = im->pixels[i] >> 24 >= 128 ? 1e6f : 0;
    // Iki gecisli uzaklik donusumu (dik 1, capraz 1.41); resmin kenari da saydam sayilir.
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < h; ++k)
            for (int j = 0; j < w; ++j) {
                const int x = pass ? w - 1 - j : j, y = pass ? h - 1 - k : k, s = pass ? 1 : -1;
                f32* d = &far_from[(size_t)y * w + x];
                if (*d <= 0) continue;
                const bool side = x + s >= 0 && x + s < w, up = y + s >= 0 && y + s < h, back = x - s >= 0 && x - s < w;
                *d = fminf(*d, (side ? far_from[(size_t)y * w + x + s] : 0) + 1);
                *d = fminf(*d, (up ? far_from[(size_t)(y + s) * w + x] : 0) + 1);
                if (up && side) *d = fminf(*d, far_from[(size_t)(y + s) * w + x + s] + 1.4142f);
                if (up && back) *d = fminf(*d, far_from[(size_t)(y + s) * w + x - s] + 1.4142f);
            }
    for (size_t i = 0; i < total; ++i) {
        const f32 t = 1 - fminf(far_from[i], round) / round;
        const u32 c = im->pixels[i];
        const f32 light = ((f32)(c >> 16 & 255) * 0.3f + (f32)(c >> 8 & 255) * 0.59f + (f32)(c & 255) * 0.11f) / 255.0f;
        far_from[i] = c >> 24 >= 128 ? round * 0.75f * sqrtf(fmaxf(0, 1 - t * t)) + 1.4f * light : 0;
    }
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = (size_t)y * w + x;
            if (im->pixels[i] >> 24 < 128) {
                out[i] = 0;
                continue;
            }
            f32 g[2] = {0, 0}; // Sobel: komsu disaridaysa ya da saydamsa sifir yukseklik
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int px = x + dx, py = y + dy;
                    const f32 v = px < 0 || py < 0 || px >= w || py >= h ? 0 : far_from[(size_t)py * w + px];
                    g[0] += v * (f32)(dx * (dy ? 1 : 2)) / 8;
                    g[1] += v * (f32)(dy * (dx ? 1 : 2)) / 8;
                }
            const f32 nx = -g[0], ny = g[1]; // yesil yukari: asagi artan yukseklik yukari bakar
            const f32 len = sqrtf(nx * nx + ny * ny + 1);
            out[i] = 0xFF000000u | (u32)((nx / len * 0.5f + 0.5f) * 255.0f + 0.5f) << 16 |
                     (u32)((ny / len * 0.5f + 0.5f) * 255.0f + 0.5f) << 8 | (u32)((1 / len * 0.5f + 0.5f) * 255.0f + 0.5f);
        }
    free(far_from);
    return out;
}
// Kabartiyi cizimden uretir (varsa ayni resme yeniden) ve baglar.
static bool EdReliefMake(int asset) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_IMAGE) return EdFail("Görsel seçili değil.");
    if (EdDirty()) return EdFail("Önce odayı kaydet.");
    const MagImage* im = MagImageAt(MagLoadImage(ed.project.entries[asset].file));
    if (!im) return EdFail("Görsel okunamadı.");
    if ((size_t)im->width * (size_t)im->height > ED_RELIEF_PIXELS) return EdFail("Görsel çok büyük: kabartı en çok 24 milyon piksellik resimden üretilir.");
    const int w = im->width, h = im->height, old = EdReliefAsset(asset);
    u32* px = EdReliefPixels(im);
    if (!px) return EdFail("Bellek yetmedi.");
    if (old >= 0) return EdPaletteStore(old, px, w, h);
    char base[64], name[48] = "", id[72], file[96], keep[72];
    const char* dot = strchr(ed.project.entries[asset].id, '.');
    snprintf(base, sizeof(base), "%.31s_kabarti", dot ? dot + 1 : ed.project.entries[asset].id);
    snprintf(keep, sizeof(keep), "@%s", ed.project.entries[asset].id);
    for (int k = 1; k < 1000; ++k) {
        if (k == 1) snprintf(name, sizeof(name), "%s", base);
        else snprintf(name, sizeof(name), "%.40s_%d", base, k);
        snprintf(id, sizeof(id), "@image.%s", name);
        if (EdFindAsset(id) < 0) break;
    }
    snprintf(id, sizeof(id), "image.%s", name);
    snprintf(file, sizeof(file), "sprites/%s.png", name);
    wchar_t temp[1024], dir[900];
    bool ok = GetTempPathW(900, dir) > 0;
    if (ok) swprintf_s(temp, 1024, L"%lsmag-kabarti-%lu.png", dir, GetCurrentProcessId());
    ok = (ok && AseSavePng(temp, px, w, h)) || EdFail("Kabartı resmi yazılamadı.");
    free(px);
    const int relief = ok ? EdRegisterContent(MAG_CONTENT_IMAGE, id, file, NULL, temp) : -1;
    if (ok) DeleteFileW(temp);
    return relief >= 0 && EdReliefLink(EdFindAsset(keep), relief, 100);
}
// Cizim degisti (yeniden iceri alma, kare islemi): editorun urettigi kabarti da yenilenir. Elle baglanan resme dokunulmaz.
static bool EdReliefFollow(int asset) {
    const int relief = EdReliefAsset(asset);
    return relief < 0 || !strstr(ed.project.entries[relief].id, "_kabarti") || EdReliefMake(asset);
}
// Icerigin cizimi: gorselin kendisi ya da animasyonun sayfasi.
static int EdReliefImageOf(int asset) {
    if (asset < 0 || asset >= ed.project.count) return -1;
    if (ed.project.entries[asset].type == MAG_CONTENT_IMAGE) return asset;
    if (ed.project.entries[asset].type != MAG_CONTENT_ANIMATION) return -1;
    const EdFigure* f = EdFigureOf(asset);
    return f->drawn ? EdPaletteOwner(f->st.image) : -1;
}
// Secim listesi (seviye paneli, animator, varlik menusu ayni listeyi kullanir): yok, cizimden uret, ayni boydaki resimler.
enum { ED_RELIEF_CHOICES = 64 };
static const char* ed_relief_items[ED_RELIEF_CHOICES];
static int ed_relief_ids[ED_RELIEF_CHOICES];
static int EdReliefChoices(int asset) {
    int n = 0;
    ed_relief_items[n] = "Yok (düz)", ed_relief_ids[n++] = -1;
    ed_relief_items[n] = EdReliefAsset(asset) >= 0 ? "Çizimden yeniden üret" : "Çizimden üret", ed_relief_ids[n++] = -2;
    const MagImage* im = MagImageAt(MagLoadImage(ed.project.entries[asset].file));
    for (int i = 0; im && i < ed.project.count && n < ED_RELIEF_CHOICES; ++i) {
        if (i == asset || ed.project.entries[i].type != MAG_CONTENT_IMAGE) continue;
        const char* id = ed.project.entries[i].id;
        if (!strstr(id, "kabarti") && !strstr(id, "normal") && !strstr(id, "relief") && strcmp(id + strlen(id) - 2, "_n")) continue;
        const MagImage* other = MagImageAt(MagLoadImage(ed.project.entries[i].file));
        im = MagImageAt(MagLoadImage(ed.project.entries[asset].file)); // tablo buyumus olabilir
        if (!im || !other || other->width != im->width || other->height != im->height) continue;
        ed_relief_items[n] = id, ed_relief_ids[n++] = i;
    }
    return n;
}
static bool EdReliefPick(int asset, int choice) {
    if (choice < 0 || choice >= ED_RELIEF_CHOICES) return false;
    return ed_relief_ids[choice] == -2 ? EdReliefMake(asset) : EdReliefLink(asset, ed_relief_ids[choice], EdReliefPercent(asset));
}
static const char* EdReliefShown(int asset) {
    const int relief = EdReliefAsset(asset);
    return relief < 0 ? "Yok (düz)" : ed.project.entries[relief].id;
}
// Baska bir gorselin paleti ya da kabartisi: odaya konacak bir cizim degildir (paletlerde gizlenir, aranirsa cikar).
static bool EdImageHelper(int asset) {
    for (int i = 0; i < ed.project.relief_count; ++i)
        if (!strcmp(ed.project.reliefs[i].palette + 1, ed.project.entries[asset].id)) return true;
    for (int i = 0; i < ed.project.palette_count; ++i)
        if (!strcmp(ed.project.palettes[i].palette + 1, ed.project.entries[asset].id)) return true;
    return false;
}
