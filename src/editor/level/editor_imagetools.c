// Gorsel araclari (25.7b): kirp, parcalara ayir, katmanli sahne. Boyali varliklar cogu zaman buyuk bir tuvalin icinde
// kucuk durur (2048 px tuvalde bir tablo) ya da bir resimde birden cok esya vardir (dort yatak). Katmanli sahne: ayni
// tuval olcusundeki PNG'ler (cizim programinin katmanlari) odaya yerleri bozulmadan yerlesir; buyuk katmanlar (zemin,
// duvar) arkada ve carpismasiz, digerleri nesne (carpisma kutusu cizimin tabaninda).

// Gecici PNG (gorsel iceri alma kaynak dosyadan kopyalar).
static bool EdImgTempPng(const u32* px, int w, int h, const char* tag, wchar_t* out) {
    wchar_t temp[1024];
    if (!GetTempPathW(1024, temp)) return EdFail("Geçici klasör yok.");
    static unsigned serial;
    swprintf_s(out, 1100, L"%lsmag_img_%lu_%u_%hs.png", temp, GetCurrentProcessId(), ++serial, tag);
    return AseSavePng(out, px, w, h) || EdFail("Görsel yazılamadı.");
}
static bool EdImgLoadAsset(int asset, MagImage* im) {
    wchar_t path[1024];
    *im = (MagImage){0};
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_IMAGE) return EdFail("Görsel seç.");
    return (MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdLoadPng(path, im)) || EdFail("Görsel okunamadı.");
}
// Kullanilmayan gorsel adi (taban, taban_2, taban_3 ...).
static void EdImgFreeName(const char* base, char* out, size_t cap) {
    char stem[40], ref[96];
    snprintf(stem, sizeof(stem), "%.36s", base[0] ? base : "gorsel");
    for (int k = 1; k < 1000; ++k) {
        if (k == 1)
            snprintf(out, cap, "%s", stem);
        else
            snprintf(out, cap, "%s_%d", stem, k);
        snprintf(ref, sizeof(ref), "@image.%s", out);
        if (EdFindAsset(ref) < 0) return;
    }
}
// Gorsel bir animasyonun (kare ya da efekt sayfasi) ya da karo setinin sayfasi mi: kareler piksel yerleriyle okunur, boyu
// degisirse bozulur. Donus: kullanan icerigin sirasi, yoksa -1. Tablo icerik degisince yeniden kurulur (seviye ekrani her
// karede butun gorselleri sorar).
static int EdImageSheetUser(int asset) {
    static int user[MAG_CONTENT_LIMIT];
    static unsigned at = 0xFFFFFFFFu;
    static wchar_t root[1024];
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_IMAGE) return -1;
    if (at == ed_revision && !wcscmp(root, mag_editor_root)) return user[asset];
    at = ed_revision;
    wcscpy_s(root, 1024, mag_editor_root);
    for (int i = 0; i < MAG_CONTENT_LIMIT; ++i) user[i] = -1;
    static char text[EX_BYTES];
    for (int i = 0; i < ed.project.count; ++i) {
        MagContentType type = ed.project.entries[i].type;
        if (type != MAG_CONTENT_ANIMATION && type != MAG_CONTENT_TILESET) continue;
        if (!MagReadDataText(ed.project.entries[i].file, text, sizeof(text))) continue;
        for (const char* p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
            char key[24] = "", ref[256] = "";
            if (sscanf_s(p, " %23s %255s", key, (unsigned)sizeof(key), ref, (unsigned)sizeof(ref)) != 2) continue;
            if (strcmp(key, "sheet") && strcmp(key, "fx_sheet") && strcmp(key, "image")) continue;
            int image = ref[0] == '@' ? EdFindAsset(ref) : -1;
            for (int k = 0; ref[0] != '@' && k < ed.project.count && image < 0; ++k)
                if (ed.project.entries[k].type == MAG_CONTENT_IMAGE && !strcmp(ref, ed.project.entries[k].file)) image = k;
            if (image >= 0 && user[image] < 0) user[image] = i;
        }
    }
    return user[asset];
}
static bool EdImageResizable(int asset) {
    int user = EdImageSheetUser(asset);
    if (user < 0) return true;
    char what[200];
    snprintf(what, sizeof(what), "Bu görsel %.80s içeriğinin sayfası: boyu değişirse kareleri bozulur.", ed.project.entries[user].id);
    return EdFail(what);
}
// Bos kenarlari kirpar (1 px pay); dosya yerinde degisir (Geri al adimi).
static bool EdImageTrim(int asset) {
    MagImage im;
    if (!EdImageResizable(asset)) return false;
    if (!EdImgLoadAsset(asset, &im)) return false;
    int x0, y0, x1, y1;
    bool ok = EdImgBounds(im.pixels, im.width, im.height, &x0, &y0, &x1, &y1) || EdFail("Görsel boş.");
    if (ok) {
        x0 = x0 > 1 ? x0 - 1 : 0, y0 = y0 > 1 ? y0 - 1 : 0, x1 = x1 + 1 < im.width ? x1 + 1 : im.width, y1 = y1 + 1 < im.height ? y1 + 1 : im.height;
        if (x0 == 0 && y0 == 0 && x1 == im.width && y1 == im.height) ok = EdFail("Kırpılacak boş kenar yok.");
    }
    u32* crop = ok ? malloc((size_t)(x1 - x0) * (y1 - y0) * 4) : NULL;
    if (ok && !crop) ok = EdFail("Bellek yetmedi.");
    wchar_t temp[1100];
    if (ok) {
        for (int y = y0; y < y1; ++y) memcpy(crop + (size_t)(y - y0) * (x1 - x0), im.pixels + (size_t)y * im.width + x0, (size_t)(x1 - x0) * 4);
        ok = EdImgTempPng(crop, x1 - x0, y1 - y0, "kirp", temp) && EdReimportImage(asset, temp);
        DeleteFileW(temp);
    }
    free(crop);
    free(im.pixels);
    return ok;
}
// Oyun boyuna kucultur (25.7d): bos kenarlar kirpilir, cizim verilen piksel boyuna (oyunda iki kati) alan ortalamasiyla
// kucultulur; zaten kisaysa yalniz kirpilir. Dosya yerinde degisir (Geri al adimi).
static bool EdImageFit(int asset, int height) {
    MagImage im;
    if (height < 4 || height > 4096) return EdFail("Boy 4..4096 piksel.");
    if (!EdImageResizable(asset)) return false;
    if (!EdImgLoadAsset(asset, &im)) return false;
    int x0, y0, x1, y1;
    bool ok = EdImgBounds(im.pixels, im.width, im.height, &x0, &y0, &x1, &y1) || EdFail("Görsel boş.");
    int w = ok ? x1 - x0 : 0, h = ok ? y1 - y0 : 0, dh = h > height ? height : h, dw = h > 0 ? (int)((f32)w * (f32)dh / (f32)h + 0.5f) : 0;
    if (dw < 1) dw = 1;
    if (ok && w == im.width && h == im.height && dh == h) ok = EdFail("Görsel zaten bu boyda.");
    u32* crop = ok ? malloc((size_t)w * h * 4) : NULL;
    u32* out = ok ? malloc((size_t)dw * dh * 4) : NULL;
    if (ok && (!crop || !out)) ok = EdFail("Bellek yetmedi.");
    wchar_t temp[1100];
    if (ok) {
        for (int y = 0; y < h; ++y) memcpy(crop + (size_t)y * w, im.pixels + (size_t)(y0 + y) * im.width + x0, (size_t)w * 4);
        if (dw == w && dh == h)
            memcpy(out, crop, (size_t)w * h * 4);
        else
            EdImgResize(crop, w, h, out, dw, dh);
        ok = EdImgTempPng(out, dw, dh, "boy", temp) && EdReimportImage(asset, temp);
        DeleteFileW(temp);
    }
    free(crop);
    free(out);
    free(im.pixels);
    return ok;
}
// Parcalara ayirir: opak piksellerin bagli bolgeleri (8 komsu); 6 pikselden yakin ya da ortusen kutular birlesir, cok kucuk
// kirintilar en yakin parcaya katilir. Her parca yeni gorsel (taban_1, taban_2 ...; okuma sirasi). Donus: parca sayisi.
static int EdImageSplit(int asset, int* first) {
    MagImage im;
    if (first) *first = -1;
    if (!EdImgLoadAsset(asset, &im)) return 0;
    int w = im.width, h = im.height, count = 0;
    int* label = malloc((size_t)w * h * sizeof(int));
    int* stack = malloc((size_t)w * h * sizeof(int));
    enum { PARTS = 64 };
    int bx0[PARTS], by0[PARTS], bx1[PARTS], by1[PARTS];
    long long area[PARTS];
    bool ok = (label && stack) || EdFail("Bellek yetmedi.");
    for (int i = 0; ok && i < w * h; ++i) label[i] = -1;
    for (int i = 0; ok && i < w * h; ++i) {
        if (label[i] >= 0 || (im.pixels[i] >> 24) <= 16) continue;
        int id = count < PARTS ? count++ : PARTS - 1, top = 0;
        if (id == count - 1) bx0[id] = w, by0[id] = h, bx1[id] = 0, by1[id] = 0, area[id] = 0;
        stack[top++] = i;
        label[i] = id;
        while (top) {
            int p = stack[--top], x = p % w, y = p / w;
            if (x < bx0[id]) bx0[id] = x;
            if (y < by0[id]) by0[id] = y;
            if (x + 1 > bx1[id]) bx1[id] = x + 1;
            if (y + 1 > by1[id]) by1[id] = y + 1;
            ++area[id];
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                    int q = ny * w + nx;
                    if (label[q] < 0 && (im.pixels[q] >> 24) > 16) label[q] = id, stack[top++] = q;
                }
        }
    }
    // Birlestir: ortusen ya da 6 px'ten yakin kutular; kirintilar (en buyugun %1'i) en yakina.
    bool merged = true;
    while (ok && merged) {
        merged = false;
        long long big = 0;
        for (int a = 0; a < count; ++a) big = area[a] > big ? area[a] : big;
        for (int a = 0; a < count && !merged; ++a)
            for (int b = a + 1; b < count && !merged; ++b) {
                int gx = bx0[b] > bx1[a] ? bx0[b] - bx1[a] : bx0[a] > bx1[b] ? bx0[a] - bx1[b] : 0;
                int gy = by0[b] > by1[a] ? by0[b] - by1[a] : by0[a] > by1[b] ? by0[a] - by1[b] : 0;
                bool tiny = area[a] * 100 < big || area[b] * 100 < big;
                if ((gx <= 6 && gy <= 6) || (tiny && gx + gy < 64)) {
                    bx0[a] = bx0[a] < bx0[b] ? bx0[a] : bx0[b], by0[a] = by0[a] < by0[b] ? by0[a] : by0[b];
                    bx1[a] = bx1[a] > bx1[b] ? bx1[a] : bx1[b], by1[a] = by1[a] > by1[b] ? by1[a] : by1[b];
                    area[a] += area[b];
                    --count;
                    bx0[b] = bx0[count], by0[b] = by0[count], bx1[b] = bx1[count], by1[b] = by1[count], area[b] = area[count];
                    merged = true;
                }
            }
    }
    // Ince kopru (25.7d): boyali iki esya bir firca iziyle birbirine degebilir. Parcanin icinde neredeyse bos bir sutun ya da
    // satir seridi (en dolu sutunun/satirin %3'unden az, en az 3 px, iki yani parcanin en az %15'i) varsa oradan bolunur.
    for (int k = 0; ok && k < count;) {
        bool cut = false;
        for (int axis = 0; axis < 2 && !cut && count < PARTS; ++axis) {
            int a0 = axis ? by0[k] : bx0[k], a1 = axis ? by1[k] : bx1[k], b0 = axis ? bx0[k] : by0[k], b1 = axis ? bx1[k] : by1[k], len = a1 - a0;
            int* fill = calloc((size_t)(len > 0 ? len : 1), sizeof(int));
            if (!fill) break;
            int most = 0;
            for (int s = a0; s < a1; ++s) {
                for (int t = b0; t < b1; ++t) fill[s - a0] += (im.pixels[axis ? (size_t)s * w + t : (size_t)t * w + s] >> 24) > 16;
                most = fill[s - a0] > most ? fill[s - a0] : most;
            }
            // Vadi: iki yanin tepesinin %40'indan az dolu, en az 3 px; en derini (oran en kucuk) secilir.
            int* left = calloc((size_t)(len > 0 ? len : 1) * 2, sizeof(int));
            int best = -1;
            f32 best_ratio = 0.4f;
            if (left) {
                int* right = left + len;
                for (int s = 0; s < len; ++s) left[s] = s ? (fill[s - 1] > left[s - 1] ? fill[s - 1] : left[s - 1]) : 0;
                for (int s = len - 1; s >= 0; --s) right[s] = s + 1 < len ? (fill[s + 1] > right[s + 1] ? fill[s + 1] : right[s + 1]) : 0;
                for (int s = len * 15 / 100; s < len - len * 15 / 100;) {
                    int e = s, low = fill[s];
                    while (e < len - len * 15 / 100 && fill[e] * 10 < (left[s] < right[e] ? left[s] : right[e]) * 4) low = fill[e] < low ? fill[e] : low, ++e;
                    if (e - s >= 3) {
                        int peak = left[s] < right[e - 1] ? left[s] : right[e - 1];
                        f32 ratio = peak > 0 ? (f32)low / (f32)peak : 1.0f;
                        if (ratio < best_ratio) best_ratio = ratio, best = a0 + (s + e) / 2;
                    }
                    s = e > s ? e : s + 1;
                }
                free(left);
            }
            (void)most;
            free(fill);
            if (best < 0) continue;
            int n2 = count++; // yeni parca: kesimin ikinci yani; sinirlar opak piksele daralir
            for (int part = 0; part < 2; ++part) {
                int q = part ? n2 : k, lo = part ? best : a0, hi = part ? a1 : best, x0 = w, y0 = h, x1 = 0, y1 = 0;
                long long n = 0;
                for (int s = lo; s < hi; ++s)
                    for (int t = b0; t < b1; ++t) {
                        int x = axis ? t : s, y = axis ? s : t;
                        if ((im.pixels[(size_t)y * w + x] >> 24) <= 16) continue;
                        x0 = x < x0 ? x : x0, y0 = y < y0 ? y : y0, x1 = x + 1 > x1 ? x + 1 : x1, y1 = y + 1 > y1 ? y + 1 : y1, ++n;
                    }
                bx0[q] = x0, by0[q] = y0, bx1[q] = x1, by1[q] = y1, area[q] = n;
            }
            cut = true;
        }
        if (!cut) ++k;
    }
    { // uzak kirintilar (en buyugun %1'i) parca olmaz
        long long big = 0;
        for (int a = 0; a < count; ++a) big = area[a] > big ? area[a] : big;
        for (int a = 0; a < count;)
            if (area[a] * 100 < big) {
                --count;
                bx0[a] = bx0[count], by0[a] = by0[count], bx1[a] = bx1[count], by1[a] = by1[count], area[a] = area[count];
            } else
                ++a;
    }
    if (ok && count < 2) ok = EdFail("Görselde ayrı parçalar bulunamadı (aralarında saydam boşluk olmalı).");
    // Okuma sirasi: satirlar (ortusen dikey araliklar), satir icinde soldan saga.
    for (int i = 1; ok && i < count; ++i)
        for (int j = i; j > 0; --j) {
            int a = j - 1, b = j;
            bool same_row = by0[b] < by1[a] && by0[a] < by1[b];
            bool after = same_row ? bx0[a] > bx0[b] : by0[a] > by0[b];
            if (!after) break;
            int t;
            long long ta;
            t = bx0[a], bx0[a] = bx0[b], bx0[b] = t;
            t = by0[a], by0[a] = by0[b], by0[b] = t;
            t = bx1[a], bx1[a] = bx1[b], bx1[b] = t;
            t = by1[a], by1[a] = by1[b], by1[b] = t;
            ta = area[a], area[a] = area[b], area[b] = ta;
        }
    int made = 0;
    const char* id = ok ? strchr(ed.project.entries[asset].id, '.') : NULL;
    char base[48];
    snprintf(base, sizeof(base), "%.34s", id ? id + 1 : "parca");
    for (int k = 0; ok && k < count; ++k) {
        int cw = bx1[k] - bx0[k] + 2, ch = by1[k] - by0[k] + 2;
        u32* part = calloc((size_t)cw * ch, 4);
        if (!part) {
            ok = EdFail("Bellek yetmedi.");
            break;
        }
        for (int y = 0; y < ch - 2; ++y)
            for (int x = 0; x < cw - 2; ++x) part[(y + 1) * cw + x + 1] = im.pixels[(by0[k] + y) * w + bx0[k] + x];
        char stem[48], name[48];
        snprintf(stem, sizeof(stem), "%s_%d", base, k + 1);
        EdImgFreeName(stem, name, sizeof(name));
        wchar_t temp[1100];
        int made_asset = EdImgTempPng(part, cw, ch, "parca", temp) ? EdImportImage(temp, name) : -1;
        DeleteFileW(temp);
        free(part);
        if (made_asset < 0) {
            ok = false;
            break;
        }
        if (first && *first < 0) *first = made_asset;
        ++made;
    }
    free(label);
    free(stack);
    free(im.pixels);
    return ok ? made : 0;
}
// Konusma kutusu gorseli (25.7c): gorseldeki guclu opak (alfa >= 160) bolgelerin en buyugu kutu, ikincisi (en buyugun
// %2'sinden buyukse) isim etiketi. Her birinin govdesi alinir (satir ve sutun kaplamasi en genisin %60'i): soluk eskiz
// izleri ve balon kuyrugu atilir. Yeni gorseller <ad>_kutu, <ad>_isim; ayarlar dialogue_box ve name_box yazilir.
static bool EdDialogueSkin(int asset) {
    MagImage im;
    if (!EdImgLoadAsset(asset, &im)) return false;
    int w = im.width, h = im.height, found = 0, best[2] = {-1, -1};
    long long area[2] = {0, 0};
    int* label = malloc((size_t)w * h * sizeof(int));
    int* stack = malloc((size_t)w * h * sizeof(int));
    bool ok = (label && stack) || EdFail("Bellek yetmedi.");
    for (int i = 0; ok && i < w * h; ++i) label[i] = -1;
    for (int i = 0; ok && i < w * h; ++i) {
        if (label[i] >= 0 || (im.pixels[i] >> 24) < 160) continue;
        int id = found++, top = 0;
        long long size = 0;
        stack[top++] = i, label[i] = id;
        while (top) {
            int p = stack[--top], x = p % w, y = p / w;
            ++size;
            int nb[4] = {x > 0 ? p - 1 : -1, x + 1 < w ? p + 1 : -1, y > 0 ? p - w : -1, y + 1 < h ? p + w : -1};
            for (int k = 0; k < 4; ++k)
                if (nb[k] >= 0 && label[nb[k]] < 0 && (im.pixels[nb[k]] >> 24) >= 160) label[nb[k]] = id, stack[top++] = nb[k];
        }
        if (size > area[0])
            area[1] = area[0], best[1] = best[0], area[0] = size, best[0] = id;
        else if (size > area[1])
            area[1] = size, best[1] = id;
    }
    if (ok && best[0] < 0) ok = EdFail("Görselde opak bölge yok.");
    if (ok && area[1] * 50 < area[0]) best[1] = -1;
    char made[2][72] = {"", ""};
    const char* dot = strchr(ed.project.entries[asset].id, '.');
    for (int part = 0; ok && part < 2 && best[part] >= 0; ++part) {
        int id = best[part], x0 = w, y0 = h, x1 = 0, y1 = 0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (label[y * w + x] == id) x0 = x < x0 ? x : x0, y0 = y < y0 ? y : y0, x1 = x + 1 > x1 ? x + 1 : x1, y1 = y + 1 > y1 ? y + 1 : y1;
        int* rows = calloc((size_t)(y1 - y0) + (size_t)(x1 - x0), sizeof(int));
        if (!rows) {
            ok = EdFail("Bellek yetmedi.");
            break;
        }
        int* cols = rows + (y1 - y0), most = 0;
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) rows[y - y0] += label[y * w + x] == id;
            most = rows[y - y0] > most ? rows[y - y0] : most;
        }
        int ry0 = y0, ry1 = y1;
        while (ry0 < ry1 && rows[ry0 - y0] * 10 < most * 6) ++ry0;
        while (ry1 > ry0 && rows[ry1 - 1 - y0] * 10 < most * 6) --ry1;
        most = 0;
        for (int x = x0; x < x1; ++x) {
            for (int y = ry0; y < ry1; ++y) cols[x - x0] += label[y * w + x] == id;
            most = cols[x - x0] > most ? cols[x - x0] : most;
        }
        int rx0 = x0, rx1 = x1;
        while (rx0 < rx1 && cols[rx0 - x0] * 10 < most * 6) ++rx0;
        while (rx1 > rx0 && cols[rx1 - 1 - x0] * 10 < most * 6) --rx1;
        free(rows);
        int cw = rx1 - rx0, ch = ry1 - ry0;
        if (cw < 8 || ch < 8) {
            if (part == 0) ok = EdFail("Kutu çok küçük.");
            break;
        }
        u32* crop = malloc((size_t)cw * ch * 4);
        if (!crop) {
            ok = EdFail("Bellek yetmedi.");
            break;
        }
        for (int y = 0; y < ch; ++y)
            for (int x = 0; x < cw; ++x) {
                u32 c = im.pixels[(size_t)(ry0 + y) * w + rx0 + x];
                crop[y * cw + x] = (c >> 24) < 40 ? 0 : c; // soluk eskiz izi
            }
        char stem[48], name[48];
        snprintf(stem, sizeof(stem), "%.30s_%s", dot ? dot + 1 : "diyalog", part ? "isim" : "kutu");
        EdImgFreeName(stem, name, sizeof(name));
        wchar_t temp[1100];
        int image = EdImgTempPng(crop, cw, ch, "kutu", temp) ? EdImportImage(temp, name) : -1;
        DeleteFileW(temp);
        free(crop);
        if (image < 0) {
            ok = false;
            break;
        }
        snprintf(made[part], sizeof(made[part]), "@%s", ed.project.entries[image].id);
    }
    free(label);
    free(stack);
    free(im.pixels);
    if (!ok) return false;
    return EdSetSettingKey("dialogue_box", made[0]) && EdSetSettingKey("name_box", made[1][0] ? made[1] : NULL);
}
// Tek PNG'yi nesne icin iceri alir: tuvalin cogu bossa (cizim alani %70'ten az) bos kenarlar kirpilir.
// Motorun siniri 2048 x 2048: daha buyuk cizim oranini koruyarak kucultulur (25.7d).
// Ayni dosya projede zaten varsa onun sirasi (-1 yok): "agac" adli gorsel birakilan PNG'nin kendisi ya da kirpilmisiyse.
static int EdImageSame(const wchar_t* path) {
    char base[64], ref[80];
    EdImageBase(path, base, sizeof(base));
    snprintf(ref, sizeof(ref), "@image.%s", base);
    const int asset = EdFindAsset(ref);
    wchar_t have[1024];
    MagImage a = {0}, b = {0};
    if (asset < 0 || !MagEditorAssetPath(ed.project.entries[asset].file, have, 1024) || !EdLoadPng(path, &a)) return -1;
    bool same = false;
    if (EdLoadPng(have, &b)) {
        int x0 = 0, y0 = 0, x1 = a.width, y1 = a.height;
        if ((a.width != b.width || a.height != b.height) && !EdImgBounds(a.pixels, a.width, a.height, &x0, &y0, &x1, &y1)) x1 = 0;
        same = x1 - x0 == b.width && y1 - y0 == b.height;
        for (int y = 0; same && y < b.height; ++y)
            same = !memcmp(a.pixels + (size_t)(y0 + y) * a.width + x0, b.pixels + (size_t)y * b.width, (size_t)b.width * 4);
    }
    free(a.pixels), free(b.pixels);
    return same ? asset : -1;
}
static int EdImportImageTrimmed(const wchar_t* path, const char* name) {
    MagImage im = {0};
    if (!EdLoadPng(path, &im)) return EdImportImage(path, name);
    int x0 = 0, y0 = 0, x1 = im.width, y1 = im.height, asset = -1;
    bool trim = EdImgBounds(im.pixels, im.width, im.height, &x0, &y0, &x1, &y1) && (long long)(x1 - x0) * (y1 - y0) * 10 < (long long)im.width * im.height * 7;
    if (!trim) x0 = 0, y0 = 0, x1 = im.width, y1 = im.height;
    int w = x1 - x0, h = y1 - y0, dw = w, dh = h;
    if (w > 2048 || h > 2048) {
        f32 k = fminf(2048.0f / (f32)w, 2048.0f / (f32)h);
        dw = (int)((f32)w * k), dh = (int)((f32)h * k);
        dw = dw < 1 ? 1 : dw, dh = dh < 1 ? 1 : dh;
    }
    if (!trim && dw == w && dh == h) {
        free(im.pixels);
        return EdImportImage(path, name);
    }
    u32* crop = malloc((size_t)w * h * 4);
    u32* out = malloc((size_t)dw * dh * 4);
    wchar_t temp[1100];
    if (crop && out) {
        for (int y = 0; y < h; ++y) memcpy(crop + (size_t)y * w, im.pixels + (size_t)(y0 + y) * im.width + x0, (size_t)w * 4);
        if (dw == w && dh == h)
            memcpy(out, crop, (size_t)w * h * 4);
        else
            EdImgResize(crop, w, h, out, dw, dh);
        if (EdImgTempPng(out, dw, dh, "nesne", temp)) asset = EdImportImage(temp, name), DeleteFileW(temp);
    }
    free(crop);
    free(out);
    free(im.pixels);
    return asset;
}
// Katmanli sahne: ayni tuval olcusundeki PNG'ler acik odaya. Tuval odaya sigar (oran korunur, ust sol); her katman kendi
// sinirindan kirpilir ve oyundaki boyuna kucultulur. Buyuk katman (tuvalin %35'inden fazlasi): arkada, carpismasiz
// (dekor grubu). Digerleri nesne: carpisma kutusu cizimin tabaninda (genisligin %80'i, boyun %20'si). Donus: yerlesen katman.
static int EdSceneImport(const wchar_t* const* paths, int n, int* wall_line) {
    if (wall_line) *wall_line = 0;
    if (!ed.loaded) {
        EdFail("Önce bir oda aç.");
        return 0;
    }
    if (n < 1) {
        EdFail("PNG katmanı yok.");
        return 0;
    }
    MagImage first = {0}; // EdLoadPng onceki pikselleri serbest birakir: bos baslamali
    if (!EdLoadPng(paths[0], &first)) {
        EdFail("PNG okunamadı.");
        return 0;
    }
    int cw = first.width, ch = first.height;
    free(first.pixels);
    f32 k = fminf((f32)ed.doc.width / (f32)cw, (f32)ed.doc.height / (f32)ch);
    f32 f = k / (f32)mag_pixel_scale; // gorselin kendi olcegi (oyunda mag_pixel_scale ile cizilir)
    int placed = 0;
    for (int i = 0; i < n; ++i) {
        MagImage im = {0};
        if (!EdLoadPng(paths[i], &im)) {
            EdFail("PNG okunamadı.");
            break;
        }
        if (im.width != cw || im.height != ch) {
            free(im.pixels);
            EdFail("Katmanlar aynı tuval ölçüsünde olmalı (ilk katmanla aynı).");
            break;
        }
        int x0, y0, x1, y1;
        if (!EdImgBounds(im.pixels, cw, ch, &x0, &y0, &x1, &y1)) { // bos katman
            free(im.pixels);
            continue;
        }
        int w = x1 - x0, h = y1 - y0, dw = w, dh = h;
        f32 scale = 1;
        if (f < 1)
            dw = (int)((f32)w * f + 0.5f), dh = (int)((f32)h * f + 0.5f);
        else
            scale = f;
        if (dw < 1) dw = 1;
        if (dh < 1) dh = 1;
        u32* crop = malloc((size_t)w * h * 4);
        u32* out = malloc((size_t)dw * dh * 4);
        if (!crop || !out) {
            free(crop), free(out), free(im.pixels);
            EdFail("Bellek yetmedi.");
            break;
        }
        for (int y = 0; y < h; ++y) memcpy(crop + (size_t)y * w, im.pixels + (size_t)(y0 + y) * cw + x0, (size_t)w * 4);
        if (dw == w && dh == h)
            memcpy(out, crop, (size_t)w * h * 4);
        else
            EdImgResize(crop, w, h, out, dw, dh);
        bool background = (long long)w * h * 100 > (long long)cw * ch * 35;
        // Duvar katmani: arkada, tuvalin tepesinden baslar, alt kenari tuvalin %75'inden yukarida: duvarin tabani odanin ust
        // duvar yuksekligi olur (oyuncu boyali duvarin ustune yurumez).
        if (background && wall_line && y0 * 20 < ch && y1 * 4 < ch * 3 && (int)((f32)y1 * k) > *wall_line) *wall_line = (int)((f32)y1 * k);
        free(crop);
        free(im.pixels);
        char base[64], name[48], ref[96];
        EdImageName(paths[i], base, sizeof(base));
        EdImgFreeName(base, name, sizeof(name));
        wchar_t temp[1100];
        int asset = EdImgTempPng(out, dw, dh, "katman", temp) ? EdImportImage(temp, name) : -1;
        DeleteFileW(temp);
        free(out);
        if (asset < 0) break;
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
        // Yer: cizimin dunyadaki dikdortgeni; kutu tabanda.
        f32 sx = (f32)x0 * k, sy = (f32)y0 * k, sw = (f32)w * k, sh = (f32)h * k;
        int bw = background ? (int)sw : (int)(sw * 0.8f), bd = background ? 4 : (int)(sh * 0.2f);
        if (bw < 8) bw = 8;
        if (bd < 4) bd = 4;
        int bx = (int)(sx + (sw - (f32)bw) * 0.5f), by = (int)(sy + sh) - bd;
        if (bx < 0) bx = 0;
        if (by < 0) by = 0;
        if (bx + bw > ed.doc.width) bw = ed.doc.width - bx;
        if (by + bd > ed.doc.height) by = ed.doc.height - bd;
        int prop = EdLvPlaceProp(bx + bw / 2, by + bd / 2);
        if (prop < 0 || !EdLvSetProp(prop, bx, by, bw, bd, 0x888888, ref)) break;
        char stem[40], pname[48];
        snprintf(stem, sizeof(stem), "%.30s", name);
        if (EdLvImageName(stem, pname, sizeof(pname))) (void)EdLvRename(ed.doc.props[prop].name, pname);
        char pn[32], layer[64];
        strcpy_s(pn, sizeof(pn), ed.doc.props[prop].name);
        if (scale != 1 && !EdLvSetPropScale(pn, scale)) break;
        snprintf(layer, sizeof(layer), "layer %s back", pn); // arka katman: editorde gorselinden tutulmaz (yalniz kutusu, Liste)
        if (background && !(EdLvAppend(layer) && EdLvSetPropValue(pn, "group", (f32)GROUP_DECOR, 0))) break;
        if (!EdLvSave()) break; // sonraki gorsel iceri alinmadan oda kaydedilir (icerik eklemek kayitli oda ister)
        ++placed;
    }
    return placed;
}
