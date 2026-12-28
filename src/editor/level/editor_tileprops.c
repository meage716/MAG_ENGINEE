// Seviye: karonun davranisi ve zemin malzemesi (25.4f). Karo secilince "uzerinde yurunur", malzeme (tas, ahsap, hali...)
// ve malzemenin adim sesi ayni panelde degisir: tileset dosyasinin 'solid' ve 'floor ad karolar' kayitlari yeniden
// yazilir, ses project.mag'in 'footstep malzeme @sound.x' satiridir. Otomatik doseme kuralinin gecilmezligi kendi
// satirindadir ('auto ad [solid] ...'). Tileset gorselinin hucre boyu gorselden tahmin edilir (hucre sinirlarinda renk
// sicramasi). Sesi dinlemek icin ses dosyasi bellekte WAV'a cevrilir (cal: win32_shell.c).

static const char* ed_floor_presets[8] = {"tas", "ahsap", "hali", "cim", "metal", "toprak", "fayans", "su"};
static const char* ed_floor_names_tr[8] = {"Taş", "Ahşap", "Halı", "Çim", "Metal", "Toprak", "Fayans", "Su"};

// Malzemenin gosterilen adi (hazirsa Turkce).
static const char* EdFloorLabel(const char* floor) {
    for (int i = 0; i < 8; ++i)
        if (!strcmp(floor, ed_floor_presets[i])) return ed_floor_names_tr[i];
    return floor;
}
static bool EdTilesetPath(wchar_t* path) {
    int set = EdFindAsset(ed_paint.tileset);
    return (set >= 0 && MagEditorAssetPath(ed.project.entries[set].file, path, 1024)) || EdFail("Tileset bulunamadı.");
}
// Metni dogrular, yazar ve haritayi yeniden okur (secili katman korunur).
static bool EdTilesetStore(const wchar_t* path, const char* text) {
    static char copy[65536];
    MagTileset check;
    char error[200] = "";
    strcpy_s(copy, sizeof(copy), text);
    if (!MagTilesetParse(copy, ed_paint.tileset, &check, error, sizeof(error))) return EdFail(error);
    if (!EdWriteText(path, text)) return EdFail("Tileset yazılamadı.");
    int layer = ed_paint.layer;
    if (!EdPaintOpen(ed_paint.room)) return false;
    ed_paint.layer = layer < ed_paint.map.layer_count ? layer : 0;
    return true;
}
// Karo kumesini 'a-b c' bicimine yazar (satir basina en cok 40 kelime; fazlasi yeni satir).
static bool EdTileRanges(char* out, size_t cap, size_t* at, const char* head, const bool* on) {
    int words = 0;
    for (int t = 0; t < MAG_TILE_KINDS; ++t) {
        if (!on[t]) continue;
        int e = t;
        while (e + 1 < MAG_TILE_KINDS && on[e + 1]) ++e;
        if (!words && !AseAppend(out, cap, at, "%s", head)) return false;
        if (!(e > t ? AseAppend(out, cap, at, " %d-%d", t, e) : AseAppend(out, cap, at, " %d", t))) return false;
        if (++words == 40) {
            if (!AseAppend(out, cap, at, "\n")) return false;
            words = 0;
        }
        t = e;
    }
    return !words || AseAppend(out, cap, at, "\n");
}
// Karolarin davranisi: kind -1 degismez, 0 yurunur, MAG_TILE_SOLID/LOW/PIT engel; floor NULL degismez, "" malzemesiz.
static bool EdTileSetProps(const short* tiles, int n, int kind, const char* floor) {
    if (!ed_paint.open || n < 1) return EdFail("Önce paletten karo seç.");
    if (floor && floor[0] && (!EdContentName(floor) || strlen(floor) >= 32)) return EdFail("Malzeme adı: küçük harf, rakam ve _.");
    static char text[65536], out[65536];
    wchar_t path[1024];
    if (!EdTilesetPath(path) || !EdRead(path, text, sizeof(text))) return EdFail("Tileset okunamadı.");
    MagTileset s = ed_paint.map.set;
    static bool on[MAG_TILE_KINDS];
    const int kinds = MAG_TILE_SOLID | MAG_TILE_LOW | MAG_TILE_PIT;
    for (int i = 0; i < n; ++i) {
        int t = tiles[i];
        if (t < 0 || t >= MAG_TILE_KINDS) continue;
        if (kind >= 0) s.flags[t] = (u8)((s.flags[t] & ~kinds) | (kind & kinds));
        if (floor) {
            int name = -1;
            for (int k = 0; k < s.floor_count && floor[0]; ++k)
                if (!strcmp(s.floors[k], floor)) name = k;
            if (floor[0] && name < 0) {
                if (s.floor_count == MAG_TILE_NAMES) return EdFail("Bir tilesette en çok 16 malzeme.");
                strcpy_s(s.floors[s.floor_count], 32, floor);
                name = s.floor_count++;
            }
            s.floor[t] = (signed char)name;
        }
    }
    // Eski solid/low/pit/floor satirlari cikar, yenileri sona.
    size_t at = 0;
    out[0] = 0;
    for (char* cursor = text; *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t len = strlen(line);
        if (len && line[len - 1] == '\r') line[--len] = 0;
        if (!strncmp(line, "solid ", 6) || !strncmp(line, "floor ", 6) || !strncmp(line, "low ", 4) || !strncmp(line, "pit ", 4))
            continue;
        if (!AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Tileset çok büyük.");
    }
    for (int k = MAG_TILE_SOLID; k <= MAG_TILE_PIT; k <<= 1) {
        if (!(k & kinds)) continue;
        for (int t = 0; t < MAG_TILE_KINDS; ++t) on[t] = (s.flags[t] & k) != 0;
        if (!EdTileRanges(out, sizeof(out), &at, EdTileKindWord(k, false), on)) return EdFail("Tileset çok büyük.");
    }
    for (int k = 0; k < s.floor_count; ++k) {
        for (int t = 0; t < MAG_TILE_KINDS; ++t) on[t] = s.floor[t] == k;
        char head[48];
        snprintf(head, sizeof(head), "floor %s", s.floors[k]);
        if (!EdTileRanges(out, sizeof(out), &at, head, on)) return EdFail("Tileset çok büyük.");
    }
    return EdTilesetStore(path, out);
}
// Otomatik doseme kuralinin engel turu (0: zemin kurali yolu kapatmaz).
static bool EdAutoSetKind(int group, int kind) {
    if (!ed_paint.open || group < 0 || group >= ed_paint.map.set.auto_count) return EdFail("Kural seç.");
    static char text[65536], out[65536];
    wchar_t path[1024];
    if (!EdTilesetPath(path) || !EdRead(path, text, sizeof(text))) return EdFail("Tileset okunamadı.");
    const char* name = ed_paint.map.set.autos[group].name;
    size_t at = 0;
    out[0] = 0;
    for (char* cursor = text; *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t len = strlen(line);
        if (len && line[len - 1] == '\r') line[--len] = 0;
        char head[48];
        snprintf(head, sizeof(head), "auto %s ", name);
        if (!strncmp(line, head, strlen(head))) {
            const char* rest = line + strlen(head);
            if (!strncmp(rest, "solid ", 6)) rest += 6;
            if (!strncmp(rest, "low ", 4) || !strncmp(rest, "pit ", 4)) rest += 4;
            if (!AseAppend(out, sizeof(out), &at, "%s%s%s%s\n", head, EdTileKindWord(kind, false), kind ? " " : "", rest))
                return EdFail("Tileset çok büyük.");
        } else if (!AseAppend(out, sizeof(out), &at, "%s\n", line))
            return EdFail("Tileset çok büyük.");
    }
    return EdTilesetStore(path, out);
}
// Malzemenin adim sesi (project.mag); yoksa "".
static const char* EdFootstepSound(const char* floor) {
    for (int i = 0; i < ed.project.footstep_count; ++i)
        if (!strcmp(ed.project.footsteps[i].floor, floor)) return ed.project.footsteps[i].sound;
    return "";
}
// project.mag'e 'footstep malzeme @sound.x' (varsa degisir; sound NULL ya da "": siler). Proje yeniden okunur.
// project.mag satiri (25.7f genellestirme): "keyword key [key2]" ile baslayan satirlar silinir, line verilirse sona eklenir;
// sonuc ayristirilarak denetlenir, proje yeniden acilir (acik oda ve tilemap korunur).
static bool EdSetManifestLine(const char* keyword, const char* key, const char* key2, const char* add) {
    if (EdDirty()) return EdFail("Önce odayı kaydet.");
    char* text = malloc(ED_MANIFEST_BYTES);
    char* out = malloc(ED_MANIFEST_BYTES);
    static MagProject check;
    static char copy[ED_MANIFEST_BYTES];
    bool ok = text && out && EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES);
    size_t at = 0;
    if (ok) out[0] = 0;
    for (char* cursor = text; ok && *cursor;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t len = strlen(line);
        if (len && line[len - 1] == '\r') line[--len] = 0;
        char a[16] = "", b[80] = "", c[80] = "";
        int got = sscanf_s(line, "%15s %79s %79s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c, (unsigned)sizeof(c));
        if (got >= 2 && !strcmp(a, keyword) && !strcmp(b, key) && (!key2 || (got == 3 && !strcmp(c, key2)))) {
            if (add && add[0]) ok = AseAppend(out, ED_MANIFEST_BYTES, &at, "%s\n", add); // yerinde degisir (sira korunur)
            add = NULL;
            continue;
        }
        ok = AseAppend(out, ED_MANIFEST_BYTES, &at, "%s\n", line);
    }
    if (ok && add && add[0]) ok = AseAppend(out, ED_MANIFEST_BYTES, &at, "%s\n", add);
    if (ok) {
        strcpy_s(copy, sizeof(copy), out);
        ok = MagParseProject(copy, &check);
        if (!ok) {
            char m[320];
            snprintf(m, sizeof(m), "project.mag geçersiz olurdu: %.250s", MagProjectError());
            EdFail(m);
        }
    }
    char keep[256];
    strcpy_s(keep, sizeof(keep), ed.loaded ? ed.file : "");
    if (ok) ok = EdWriteText(ed_manifest_path, out) || EdFail("project.mag yazılamadı.");
    free(text);
    free(out);
    if (!ok) return ed.error[0] ? false : EdFail("project.mag okunamadı.");
    int room = ed_paint.room, layer = ed_paint.layer;
    if (!EdReopenProject(keep[0] ? keep : NULL)) return false;
    mag_project = ed.project;
    if (room >= 0 && EdPaintOpen(room)) ed_paint.layer = layer < ed_paint.map.layer_count ? layer : 0;
    return true;
}
static bool EdSetFootstep(const char* floor, const char* sound) {
    if (!floor || !EdContentName(floor) || strlen(floor) >= 32) return EdFail("Malzeme adı: küçük harf, rakam ve _.");
    if (sound && sound[0] && EdFindAsset(sound) < 0) return EdFail("Ses bulunamadı.");
    char line[160] = "";
    if (sound && sound[0]) sprintf_s(line, sizeof(line), "footstep %s %s", floor, sound);
    return EdSetManifestLine("footstep", floor, NULL, line);
}
// Gorselin hucre boyu tahmini: her aday boy icin hucre sinirlarindaki (x ve y bu boyun kati) komsu piksel farki,
// butun komsu farklarin ortalamasina orani. Tileset'te karolar sinirda degisir; en yuksek oran kazanir (esitlikte buyuk
// boy). Gorsel olculeri aday boyun kati olmali.
static int EdTileSizeGuess(const MagImage* im) {
    static const int sizes[8] = {8, 12, 16, 24, 32, 48, 64, 128};
    if (!im || im->width < 8 || im->height < 8) return 16;
    double total = 0;
    long long count = 0;
    for (int y = 0; y < im->height; ++y)
        for (int x = 1; x < im->width; ++x) {
            u32 a = im->pixels[y * im->width + x], b = im->pixels[y * im->width + x - 1];
            total += abs((int)(a & 255) - (int)(b & 255)) + abs((int)((a >> 8) & 255) - (int)((b >> 8) & 255)) +
                     abs((int)((a >> 16) & 255) - (int)((b >> 16) & 255)) + abs((int)(a >> 24) - (int)(b >> 24));
            ++count;
        }
    double mean = count ? total / (double)count + 1 : 1;
    int best = 0;
    double best_score = 0;
    for (int k = 0; k < 8; ++k) {
        int s = sizes[k];
        if (im->width % s || im->height % s || im->width / s < 1 || im->height / s < 1 || (im->width == s && im->height == s)) continue;
        double edge = 0;
        long long n = 0;
        for (int y = 0; y < im->height; ++y)
            for (int x = s; x < im->width; x += s) {
                u32 a = im->pixels[y * im->width + x], b = im->pixels[y * im->width + x - 1];
                edge += abs((int)(a & 255) - (int)(b & 255)) + abs((int)((a >> 8) & 255) - (int)((b >> 8) & 255)) +
                        abs((int)((a >> 16) & 255) - (int)((b >> 16) & 255)) + abs((int)(a >> 24) - (int)(b >> 24));
                ++n;
            }
        for (int y = s; y < im->height; y += s)
            for (int x = 0; x < im->width; ++x) {
                u32 a = im->pixels[y * im->width + x], b = im->pixels[(y - 1) * im->width + x];
                edge += abs((int)(a & 255) - (int)(b & 255)) + abs((int)((a >> 8) & 255) - (int)((b >> 8) & 255)) +
                        abs((int)((a >> 16) & 255) - (int)((b >> 16) & 255)) + abs((int)(a >> 24) - (int)(b >> 24));
                ++n;
            }
        double score = n ? edge / (double)n / mean : 0;
        if (score >= best_score * 0.98) best_score = score, best = s; // esitlikte buyuk boy (kucuk boyun sinirlari onu da kapsar)
    }
    if (best) return best;
    for (int k = 7; k >= 0; --k)
        if (im->width % sizes[k] == 0 && im->height % sizes[k] == 0 && sizes[k] < im->width) return sizes[k];
    return 16;
}
// Sesi dinlemek icin bellekte WAV (16 bit PCM; uzun OGG'nin ilk 8 saniyesi). *wav serbest birakilir (free).
static bool EdSoundWav(const char* sound, u8** wav, size_t* bytes) {
    *wav = NULL, *bytes = 0;
    int i = sound && sound[0] ? MagLoadSound(sound) : -1;
    if (i < 0) return EdFail("Ses okunamadı.");
    const MagSoundAsset* a = &mag_sounds[i];
    const u8* pcm = a->pcm;
    short* decoded = NULL;
    u32 frames = a->frames, channels = a->channels;
    if (a->stream) { // uzun ses: ilk 8 saniye cozulur
        int error = 0;
        stb_vorbis* v = stb_vorbis_open_memory(a->ogg, (int)a->ogg_bytes, &error, NULL);
        if (!v) return EdFail("Ses çözülemedi.");
        u32 want = a->rate * 8 < a->frames ? a->rate * 8 : a->frames;
        decoded = malloc((size_t)want * channels * 2);
        frames = decoded ? (u32)stb_vorbis_get_samples_short_interleaved(v, (int)channels, decoded, (int)(want * channels)) : 0;
        stb_vorbis_close(v);
        pcm = (const u8*)decoded;
    }
    if (!pcm || !frames || !channels) {
        free(decoded);
        return EdFail("Ses boş.");
    }
    u32 data = frames * channels * 2;
    u8* out = malloc(44 + (size_t)data);
    if (!out) {
        free(decoded);
        return EdFail("Bellek yetmedi.");
    }
    u32 fields[11] = {0x46464952u, 36 + data, 0x45564157u, 0x20746D66u, 16, 1u | (channels << 16), a->rate, a->rate * channels * 2,
                      (channels * 2) | (16u << 16), 0x61746164u, data};
    memcpy(out, fields, 44);
    memcpy(out + 44, pcm, data);
    free(decoded);
    *wav = out, *bytes = 44 + (size_t)data;
    return true;
}
