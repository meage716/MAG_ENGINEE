// Ses rolu modeli (Asama 25.7e): ses iceri alma (WAV/OGG), dalga bicimi, kullanildigi yerler. Oda sesi (muzik, ortam
// sesi, muzik katmanlari, adim zemini) seviye modelinin oda kayitlariyla yazilir (EdLvRoom + EdLvSetRoomText); adim sesi
// tablosu EdSetFootstep (editor_tileprops.c); karistirici ayar dosyasina (volume_effects/music/ambience/ui).
static const char* ed_sound_buses[4] = {"effects", "music", "ambience", "ui"};
static const char* ed_sound_bus_names[4] = {"Efekt", "Müzik", "Ortam", "Arayüz"};

// WAV ya da OGG dosyasini data/audio/<ad>.<uzanti> olarak kopyalar ve sound.<ad> diye kaydeder.
static int EdImportSound(const wchar_t* source, const char* name) {
    const wchar_t* ext = source ? wcsrchr(source, L'.') : NULL;
    bool wav = ext && !_wcsicmp(ext, L".wav"), ogg = ext && !_wcsicmp(ext, L".ogg");
    if (!wav && !ogg) {
        EdFail("Ses: WAV ya da OGG dosyası.");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar).");
        return -1;
    }
    HANDLE h = CreateFileW(source, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    char head[12] = {0};
    DWORD got = 0;
    LARGE_INTEGER size = {0};
    bool readable = h != INVALID_HANDLE_VALUE && GetFileSizeEx(h, &size) && ReadFile(h, head, 12, &got, NULL) && got == 12;
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (!readable || size.QuadPart > 64ll * 1024 * 1024 || (wav && (memcmp(head, "RIFF", 4) || memcmp(head + 8, "WAVE", 4))) ||
        (ogg && memcmp(head, "OggS", 4))) {
        EdFail("Ses dosyası okunamadı (WAV/OGG, en çok 64 MiB).");
        return -1;
    }
    char id[64], file[96];
    sprintf_s(id, sizeof(id), "sound.%s", name);
    sprintf_s(file, sizeof(file), "audio/%s.%s", name, wav ? "wav" : "ogg");
    int asset = EdRegisterContent(MAG_CONTENT_SOUND, id, file, NULL, source);
    if (asset < 0) return -1;
    mag_project = ed.project;
    char ref[72];
    sprintf_s(ref, sizeof(ref), "@%s", id);
    if (MagLoadSound(ref) < 0) {
        char m[300];
        snprintf(m, sizeof(m), "Ses çözülemedi (PCM WAV 16 bit ya da OGG Vorbis): %s", MagAudioError());
        EdFail(m);
        return -1;
    }
    return asset;
}
// Dalga bicimi: n parcanin tepe genligi (0..1); uzun OGG'nin ilk 60 sn'si. Proje degisene kadar onbellekte.
typedef struct {
    int asset, n, channels, rate;
    uint64_t revision;
    f32 seconds, peaks[512];
    bool stream;
} EdSoundShape;
static const EdSoundShape* EdSoundPeaks(int asset, int n) {
    static EdSoundShape cache[32];
    static int next;
    if (n < 1) n = 1;
    if (n > 512) n = 512;
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_SOUND) return NULL;
    for (int i = 0; i < 32; ++i)
        if (cache[i].asset == asset && cache[i].n == n && cache[i].revision == ed_revision && cache[i].rate) return &cache[i];
    EdSoundShape* s = &cache[next++ % 32];
    memset(s, 0, sizeof(*s));
    s->asset = asset, s->n = n, s->revision = ed_revision;
    char ref[72];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    mag_project = ed.project;
    int i = MagLoadSound(ref);
    if (i < 0) return NULL;
    const MagSoundAsset* a = &mag_sounds[i];
    const short* pcm = (const short*)a->pcm;
    short* decoded = NULL;
    u32 frames = a->frames;
    if (a->stream) {
        int error = 0;
        stb_vorbis* v = stb_vorbis_open_memory(a->ogg, (int)a->ogg_bytes, &error, NULL);
        u32 want = a->rate * 60 < a->frames ? a->rate * 60 : a->frames;
        decoded = v ? malloc((size_t)want * a->channels * 2) : NULL;
        frames = decoded ? (u32)stb_vorbis_get_samples_short_interleaved(v, (int)a->channels, decoded, (int)(want * a->channels)) : 0;
        if (v) stb_vorbis_close(v);
        pcm = decoded;
    }
    s->channels = (int)a->channels, s->rate = (int)a->rate, s->stream = a->stream;
    s->seconds = a->rate ? (f32)a->frames / (f32)a->rate : 0;
    if (pcm && frames && a->channels) {
        for (int k = 0; k < n; ++k) {
            u32 from = (u32)((uint64_t)frames * (uint64_t)k / (uint64_t)n), to = (u32)((uint64_t)frames * (uint64_t)(k + 1) / (uint64_t)n);
            int peak = 0;
            for (u32 f = from; f < to; f += 1 + (to - from) / 256) // parca basina en cok ~256 ornek
                for (u32 c = 0; c < a->channels; ++c) {
                    int v = pcm[(size_t)f * a->channels + c];
                    v = v < 0 ? -v : v;
                    peak = v > peak ? v : peak;
                }
            s->peaks[k] = (f32)peak / 32768.0f;
        }
    }
    free(decoded);
    if (!s->rate) s->rate = 1;
    return s;
}
// Sesin kullanildigi yerler: odalar (muzik, ortam, katman), adim sesi tablosu, oyun kodu (SOUND_X sabiti).
static int EdSoundUses(int asset, char lines[][128], int cap) {
    if (asset < 0 || asset >= ed.project.count) return 0;
    char ref[72], constant[72];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    MagConstantName(ed.project.entries[asset].id, constant, sizeof(constant));
    int n = 0;
    static char text[ED_MANIFEST_BYTES]; // oda 1 MiB'a kadar
    for (int a = 0; a < ed.project.count && n < cap; ++a) {
        MagContentType t = ed.project.entries[a].type;
        if (t != MAG_CONTENT_ROOM && t != MAG_CONTENT_SCRIPT) continue;
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (char* p = text; *p && n < cap;) {
            char* end = strchr(p, '\n');
            size_t len = end ? (size_t)(end - p) : strlen(p);
            char line[300];
            if (len < sizeof(line)) {
                memcpy(line, p, len);
                line[len] = 0;
                const char* hit = t == MAG_CONTENT_ROOM ? strstr(line, ref) : strstr(line, constant);
                if (hit && (t == MAG_CONTENT_SCRIPT || (hit[strlen(ref)] == 0 || hit[strlen(ref)] == ' ' || hit[strlen(ref)] == '\r'))) {
                    char what[48];
                    sscanf_s(line, "%47s", what, (unsigned)sizeof(what));
                    snprintf(lines[n++], 128, "%s · %s", ed.project.entries[a].id, t == MAG_CONTENT_ROOM ? what : "kodda");
                }
            }
            p += len + (end ? 1 : 0);
        }
    }
    if (n < cap && ed_manifest_path[0] && EdRead(ed_manifest_path, text, sizeof(text))) // adim sesi tablosu
        for (char* p = text; *p && n < cap;) {
            char a[16] = "", b[32] = "", c[80] = "";
            if (sscanf_s(p, "%15s %31s %79s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c, (unsigned)sizeof(c)) == 3 && !strcmp(a, "footstep") && !strcmp(c, ref))
                snprintf(lines[n++], 128, "adım sesi · %s zemini", b);
            else if (n < cap && !strcmp(a, "alt") && !strcmp(c, ref)) snprintf(lines[n++], 128, "çeşit · %s", b + 1); // 25.7f
            char* end = strchr(p, '\n');
            p = end ? end + 1 : p + strlen(p);
        }
    return n;
}
// Karistiricinin varsayilani (ayar dosyasi; yoksa 100).
static int EdSoundBusDefault(int bus) {
    char key[32], value[16];
    sprintf_s(key, sizeof(key), "volume_%s", ed_sound_buses[bus]);
    return EdSettingValue(key, value, sizeof(value)) ? atoi(value) : 100;
}
static bool EdSoundSetBusDefault(int bus, int percent) {
    if (bus < 0 || bus > 3 || percent < 0 || percent > 100) return EdFail("Ses düzeyi 0..100.");
    char key[32], value[16];
    sprintf_s(key, sizeof(key), "volume_%s", ed_sound_buses[bus]);
    sprintf_s(value, sizeof(value), "%d", percent);
    return EdSetSettingKey(key, percent == 100 ? NULL : value);
}
// --- 25.7f: tempo, cesitleme, cesit sesler (project.mag), odanin konumlu sesleri ------------------------------------
// Sesin secenekleri (proje ayristirilmis haliyle); yoksa bos.
static MagSoundOption EdSoundOption(int asset) {
    MagSoundOption none = {0};
    if (asset < 0 || asset >= ed.project.count) return none;
    char ref[72];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    for (int k = 0; k < ed.project.sound_option_count; ++k)
        if (!strcmp(ed.project.sound_options[k].sound, ref)) return ed.project.sound_options[k];
    return none;
}
static bool EdSoundRef(int asset, char* ref, size_t cap) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_SOUND) return EdFail("Ses seçili değil.");
    sprintf_s(ref, cap, "@%s", ed.project.entries[asset].id);
    return true;
}
// Tempo: bpm 0 kaydi siler; 30..300 vurus/dk, olcude 1..16 vurus.
static bool EdSoundSetTempo(int asset, int bpm, int beats) {
    char ref[72], line[128] = "";
    if (!EdSoundRef(asset, ref, sizeof(ref))) return false;
    if (bpm && (bpm < 30 || bpm > 300 || beats < 1 || beats > 16)) return EdFail("Tempo 30..300 vuruş/dk, ölçüde 1..16 vuruş.");
    if (bpm) sprintf_s(line, sizeof(line), "tempo %s %d %d", ref, bpm, beats);
    return EdSetManifestLine("tempo", ref, NULL, line);
}
// Cesitleme: her calista perde +-pitch %, ses -volume %'ye kadar; ikisi 0 kaydi siler.
static bool EdSoundSetVary(int asset, int pitch, int volume) {
    char ref[72], line[128] = "";
    if (!EdSoundRef(asset, ref, sizeof(ref))) return false;
    if (pitch < 0 || pitch > 50 || volume < 0 || volume > 90) return EdFail("Perde 0..50, ses 0..90 (yüzde).");
    if (pitch || volume) sprintf_s(line, sizeof(line), "vary %s %d %d", ref, pitch, volume);
    return EdSetManifestLine("vary", ref, NULL, line);
}
// Altyazi: duymayan oyuncu icin sesin yazisi; bos yazi satiri siler (Eksikler 19).
static bool EdSoundSetCaption(int asset, const char* text) {
    char ref[72], line[256] = "", clean[MAG_CAPTION_BYTES * 2];
    if (!EdSoundRef(asset, ref, sizeof(ref))) return false;
    strncpy_s(clean, sizeof(clean), text, _TRUNCATE);
    for (char* c = clean; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    text = MagTrimmed(clean);
    if (strlen(text) >= MAG_CAPTION_BYTES) return EdFail("Altyazı en çok 95 harf olabilir.");
    if (strchr(text, '#')) return EdFail("Altyazıda # kullanılamaz.");
    if (text[0]) snprintf(line, sizeof(line), "caption %s %s", ref, text);
    return EdSetManifestLine("caption", ref, NULL, line);
}
// Cesit ses: her calista sesin kendisi ya da cesitlerinden biri (en cok 4).
static bool EdSoundAlt(int asset, int alt, bool add) {
    char ref[72], other[72], line[200];
    if (!EdSoundRef(asset, ref, sizeof(ref)) || !EdSoundRef(alt, other, sizeof(other))) return false;
    if (asset == alt) return EdFail("Ses kendisinin çeşidi olamaz.");
    MagSoundOption o = EdSoundOption(asset);
    if (add && o.alt_count >= MAG_SOUND_ALT_LIMIT) return EdFail("En çok 4 çeşit.");
    sprintf_s(line, sizeof(line), "alt %s %s", ref, other);
    return EdSetManifestLine("alt", ref, other, add ? line : NULL);
}
// Acik odanin konumlu sesleri: "emitter @sound.x X Y [yaricap]".
typedef struct {
    int row, x, y, radius;
    char ref[64];
} EdEmitter;
static int EdLvEmitters(EdEmitter* out, int cap) {
    int n = 0, r = 0;
    for (const char* p = ed.extras; *p && n < cap; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            int c = EdWords(line, copy, sizeof(copy), w);
            if ((c == 4 || c == 5) && !strcmp(w[0], "emitter")) {
                out[n].row = r, out[n].x = atoi(w[2]), out[n].y = atoi(w[3]), out[n].radius = c == 5 ? atoi(w[4]) : 800;
                strcpy_s(out[n++].ref, 64, w[1]);
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return n;
}
// Adim sesi, animasyonun isaretli karesinde cikar. Oyuncunun yuruyus ve kosusunda hic isaret yoksa o klip sayisi doner;
// write: iki ayak isaretlenir (ilk kare sol, orta kare sag). Yeri Animator'de kareden degisir. -1: animasyon yok.
static int EdPlayerFeet(bool write) {
    static MagAnimSet set;
    static char text[EX_BYTES], image[256];
    static uint64_t seen; // surum + 1: her karede dosya okunmaz
    static int known;
    char ref[96];
    if (!write && seen == (uint64_t)ed_revision + 1) return known;
    seen = write ? 0 : (uint64_t)ed_revision + 1, known = -1;
    const int anim = EdSettingValue("player_animation", ref, sizeof(ref)) ? EdFindAsset(ref) : -1;
    if (anim < 0 || !EdAnimText(anim, text, sizeof(text)) || !MagParseAnim(text, &set, image)) return -1;
    int bare = 0;
    for (int state = MAG_ANIM_WALK; state <= MAG_ANIM_RUN; ++state) {
        const MagAnimClip* c = &set.clips[state];
        bool marked = !c->defined || c->count < 2;
        for (int i = 0; i < set.event_count; ++i) marked |= set.events[i].clip == state && set.events[i].id < 2;
        if (marked) continue;
        ++bare;
        for (int foot = 0; write && foot < 2; ++foot) {
            char key[48], line[56];
            snprintf(key, sizeof(key), "event %s %d", mag_anim_names[state], foot * c->count / 2);
            snprintf(line, sizeof(line), "%s %d", key, foot);
            if (!EdAnimRecord(anim, key, line)) return -1;
        }
    }
    return known = bare;
}
// row < 0 ekler; ref NULL siler. Oda belgesi acik olmali (EdLvRoom); kaydedilir.
static bool EdLvSetEmitter(int row, const char* ref, int x, int y, int radius) {
    char line[160];
    if (ref) {
        if (EdFindAsset(ref) < 0) return EdFail("Ses bulunamadı.");
        if (radius < 50 || radius > 100000) return EdFail("Yarıçap 50..100000.");
        if (x < 0 || y < 0 || x > ed.doc.width || y > ed.doc.height) return EdFail("Konum odanın içinde olmalı.");
        sprintf_s(line, sizeof(line), "emitter %s %d %d %d", ref, x, y, radius);
    }
    return EdLvPutRow(row, ref ? line : NULL) && EdLvSave();
}
