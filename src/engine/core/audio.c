// Deterministic audio intent; hardware playback is a separate presentation step.
#include "ogg_vorbis.c"
// MAG_SOUND_LIMIT: capacity.h (project.mag 'capacity sounds N', 22.2b)
#define MAG_VOICE_LIMIT 32
#define MAG_AUDIO_BYTES ((size_t)512 * 1024 * 1024) // butun sesler; seslendirmeli oyun binlerce satir tasir (Eksikler 18)
#define MAG_AUDIO_OPEN_BYTES ((size_t)64 * 1024 * 1024) // acilmis sesler bunu gecince yeni OGG'ler akar (stream)
// OGG: kisa sesler PCM'e acilir; uzunlar (acilmis hali mag_ogg_stream_bytes'i asan) sikistirilmis kalir ve akar (stream).
typedef struct {
    char file[256];
    u8* pcm;
    u8* ogg;
    u32 bytes, rate, channels, frames, ogg_bytes;
    bool stream;
    uint64_t hash;
    int loud; // en gur 50 ms'nin duzeyi (MagSoundLevel ilk soruldugunda olcer); 0 olculmedi
} MagSoundAsset;
static MagSoundAsset mag_sounds[MAG_SOUND_MAX]; // dosya onbellegi (durum degil); sinir MAG_SOUND_LIMIT
static int mag_sound_count;
static size_t mag_sound_bytes;
static size_t mag_ogg_stream_bytes = 2u * 1024u * 1024u;
static void (*mag_audio_release)(void); // ses aygiti: calan sesler ornekleri okuyor, once onlar birakilir (win32_audio.c)
static void MagFreeSounds(void) {
    if (mag_audio_release) mag_audio_release();
    for (int i = 0; i < mag_sound_count; ++i) {
        free(mag_sounds[i].pcm);
        free(mag_sounds[i].ogg);
    }
    mag_sound_count = 0;
    mag_sound_bytes = 0;
}
// Ses niyeti. gain 0..1000 ses kazanci, layer 0 ana, 1..4 gerilim katmani (22.5b). 25.7f: pitch perde yuzdesi (0 = 100),
// delay baslamadan once beklenen adim (vurgu vurusta baslar), flags konumlu/vurgu/katman acik, x y radius konumlu sesin yeri.
#define MAG_VOICE_POSITIONED 1
#define MAG_VOICE_STINGER 2
#define MAG_VOICE_LAYER_ON 4
#define MAG_VOICE_THEME 8 // konusanin temasi: muzikten ayri, kendi acilip kapanir (tale.c)
#define MAG_VOICE_REGION 16 // bolgenin ortam katmani (regions.c)
#define MAG_VOICE_LINE 32 // konusma satirinin seslendirmesi (talk_flow.c); calarken muzik ve ortam kisilir
typedef struct {
    char file[256];
    uint64_t serial, position;
    int bus, gain, layer;
    bool loop;
    int flags, pitch, delay;
    f32 x, y, radius;
} MagVoice;
// next_music: tempolu muzik calarken yeni parca bir sonraki olcu basinda baslar (25.7f).
typedef struct {
    MagVoice voices[MAG_VOICE_LIMIT];
    uint64_t serial;
    int gain[4], target[4], fade[4];
    char next_music[256];
} MagAudioState;
// Ses kimligi -> dosya (kayda girer); kapasiteyle arenadan (22.2b).
static char mag_sound_bindings_fixed[MAG_SOUND_DEFAULT][256];
static char (*mag_sound_bindings)[256] = mag_sound_bindings_fixed;
static MagAudioState mag_audio;
static char mag_audio_error[192];
static bool MagAudioFail(const char* text) {
    strcpy_s(mag_audio_error, sizeof(mag_audio_error), text);
    return false;
}
const char* MagAudioError(void) {
    return mag_audio_error;
}
static u32 MagWaveU32(const u8* p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static unsigned int MagWaveU16(const u8* p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}
static bool MagDecodeWave(const u8* data, size_t bytes, MagSoundAsset* asset) {
    if (bytes < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4) || (uint64_t)MagWaveU32(data + 4) + 8 != bytes)
        return MagAudioFail("WAV: invalid RIFF length/header");
    bool format = false, pcm = false;
    u32 offset = 0, length = 0;
    for (size_t at = 12; at < bytes;) {
        if (bytes - at < 8) return MagAudioFail("WAV: truncated chunk");
        u32 n = MagWaveU32(data + at + 4);
        const u8* p = data + at + 8;
        if ((uint64_t)n + 8 + (n & 1) > bytes - at) return MagAudioFail("WAV: chunk outside file");
        if (!memcmp(data + at, "fmt ", 4)) {
            if (format || n < 16 || MagWaveU16(p) != 1 || MagWaveU16(p + 14) != 16)
                return MagAudioFail("WAV: PCM signed 16-bit required");
            asset->channels = MagWaveU16(p + 2);
            asset->rate = MagWaveU32(p + 4);
            if ((asset->channels != 1 && asset->channels != 2) || (asset->rate != 44100 && asset->rate != 48000) ||
                MagWaveU16(p + 12) != asset->channels * 2 || MagWaveU32(p + 8) != asset->rate * asset->channels * 2)
                return MagAudioFail("WAV: mono/stereo 44100/48000 Hz required");
            format = true;
        } else if (!memcmp(data + at, "data", 4)) {
            if (pcm || !n) return MagAudioFail("WAV: duplicate/empty data");
            pcm = true;
            offset = (u32)(at + 8);
            length = n;
        }
        at += (size_t)n + 8 + (n & 1);
    }
    if (!format || !pcm || length % (asset->channels * 2)) return MagAudioFail("WAV: missing format/data or partial sample");
    asset->frames = length / (asset->channels * 2);
    asset->bytes = length;
    asset->pcm = malloc(length);
    if (!asset->pcm) return MagAudioFail("WAV: allocation failed");
    memcpy(asset->pcm, data + offset, length);
    asset->hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < bytes; ++i) {
        asset->hash ^= data[i];
        asset->hash *= UINT64_C(1099511628211);
    }
    return true;
}
static void MagSoundHash(const u8* data, size_t bytes, MagSoundAsset* asset) {
    asset->hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < bytes; ++i) {
        asset->hash ^= data[i];
        asset->hash *= UINT64_C(1099511628211);
    }
}
static bool MagDecodeOgg(const u8* data, size_t bytes, MagSoundAsset* asset) {
    int error = 0;
    stb_vorbis* v = bytes <= INT_MAX ? stb_vorbis_open_memory(data, (int)bytes, &error, NULL) : NULL;
    if (!v) return MagAudioFail("OGG: not a valid Vorbis file");
    stb_vorbis_info info = stb_vorbis_get_info(v);
    unsigned int total = stb_vorbis_stream_length_in_samples(v);
    if ((info.channels != 1 && info.channels != 2) || (info.sample_rate != 44100 && info.sample_rate != 48000) || !total ||
        total > UINT32_MAX / 4) {
        stb_vorbis_close(v);
        return MagAudioFail("OGG: mono/stereo 44100/48000 Hz required");
    }
    asset->channels = (u32)info.channels;
    asset->rate = info.sample_rate;
    asset->frames = total;
    size_t pcm = (size_t)total * asset->channels * 2;
    if (pcm > mag_ogg_stream_bytes || mag_sound_bytes + pcm > MAG_AUDIO_OPEN_BYTES) {
        asset->stream = true;
        asset->ogg = malloc(bytes);
        if (!asset->ogg) {
            stb_vorbis_close(v);
            return MagAudioFail("OGG: allocation failed");
        }
        memcpy(asset->ogg, data, bytes);
        asset->ogg_bytes = asset->bytes = (u32)bytes;
    } else {
        asset->pcm = malloc(pcm);
        if (!asset->pcm) {
            stb_vorbis_close(v);
            return MagAudioFail("OGG: allocation failed");
        }
        unsigned int got = 0;
        while (got < total) {
            int n = stb_vorbis_get_samples_short_interleaved(v, info.channels, (short*)asset->pcm + (size_t)got * asset->channels,
                                                             (int)((total - got) * asset->channels));
            if (n <= 0) break;
            got += (unsigned int)n;
        }
        if (!got) {
            stb_vorbis_close(v);
            free(asset->pcm);
            asset->pcm = NULL;
            return MagAudioFail("OGG: no samples");
        }
        asset->frames = got;
        asset->bytes = got * asset->channels * 2;
    }
    stb_vorbis_close(v);
    MagSoundHash(data, bytes, asset);
    return true;
}
// Akis okuyucu: cozucunun bulundugu yerden 'frames' kare yazar; dongude sona gelince basa sarar. Donus: yazilan kare.
static int MagOggRead(stb_vorbis* v, int channels, bool loop, short* out, int frames) {
    int done = 0;
    bool wrapped = false;
    while (done < frames) {
        int n = stb_vorbis_get_samples_short_interleaved(v, channels, out + (size_t)done * channels, (frames - done) * channels);
        if (n > 0) {
            done += n;
            wrapped = false;
            continue;
        }
        if (!loop || wrapped || !stb_vorbis_seek_start(v)) break;
        wrapped = true;
    }
    return done;
}
static stb_vorbis* MagOggOpen(const MagSoundAsset* a, uint64_t position) {
    int error = 0;
    stb_vorbis* v = a->ogg ? stb_vorbis_open_memory(a->ogg, (int)a->ogg_bytes, &error, NULL) : NULL;
    if (v && position && !stb_vorbis_seek(v, (unsigned int)position)) {
        stb_vorbis_close(v);
        v = NULL;
    }
    return v;
}
static bool MagReadWave(const char* file, MagSoundAsset* asset) {
    wchar_t path[1024], relative[256];
    if (!file || !MagContentFile(file, MAG_CONTENT_SOUND) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, file, -1, relative, 256))
        return MagAudioFail("Invalid sound path (.wav or .ogg)");
    const char* extension = strrchr(file, '.');
    bool ogg = extension && !_stricmp(extension, ".ogg");
    DWORD n = MagExeFile(path, 1024);
    if (!n || n >= 1024) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"data\\") || wcscat_s(path, 1024, relative)) return false;
#ifdef MAG_EDITOR
    if (!MagEditorAssetPath(file, path, 1024)) return false;
#endif
    FILE* stream = NULL;
    if (_wfopen_s(&stream, path, L"rb")) return MagAudioFail(ogg ? "Cannot open OGG" : "Cannot open WAV");
    bool ok = fseek(stream, 0, SEEK_END) == 0;
    long length = ok ? ftell(stream) : -1;
    if (length < 12 || length > (ogg ? 32 : 8) * 1024 * 1024) {
        fclose(stream);
        return MagAudioFail(ogg ? "OGG file limit: 32 MiB" : "WAV file limit: 8 MiB");
    }
    rewind(stream);
    u8* data = malloc((size_t)length);
    ok = data && fread(data, 1, (size_t)length, stream) == (size_t)length && !ferror(stream);
    fclose(stream);
    if (ok) ok = ogg ? MagDecodeOgg(data, (size_t)length, asset) : MagDecodeWave(data, (size_t)length, asset);
    free(data);
    if (ok) strcpy_s(asset->file, sizeof(asset->file), file);
    return ok;
}
static int MagLoadSound(const char* reference) {
    const char* file = MagContentPath(reference, MAG_CONTENT_SOUND);
    if (!file) {
        MagAudioFail("Unknown sound content");
        return -1;
    }
    for (int i = 0; i < mag_sound_count; ++i)
        if (!strcmp(file, mag_sounds[i].file)) return i;
    if (mag_sound_count == MAG_SOUND_LIMIT) {
        MagCapacityFull("sounds", MAG_SOUND_LIMIT);
        MagAudioFail(mag_capacity_error);
        return -1;
    }
    MagSoundAsset sound = {0};
    if (!MagReadWave(file, &sound)) return -1;
    if (sound.bytes > MAG_AUDIO_BYTES - mag_sound_bytes) {
        free(sound.pcm);
        free(sound.ogg);
        MagAudioFail("Sounds use more than 512 MiB; save long WAV files as OGG");
        return -1;
    }
    if (!mag_sound_count && atexit(MagFreeSounds)) {
        free(sound.pcm);
        free(sound.ogg);
        return -1;
    }
    mag_sound_bytes += sound.bytes;
    mag_sounds[mag_sound_count] = sound;
    return mag_sound_count++;
}
static int MagFindSound(const char* file) {
    for (int i = 0; i < mag_sound_count; ++i)
        if (!strcmp(file, mag_sounds[i].file)) return i;
    return -1;
}
static void MagResetAudio(void) {
    memset(&mag_audio, 0, sizeof(mag_audio));
    memset(mag_sound_bindings, 0, (size_t)MAG_SOUND_LIMIT * 256);
    for (int i = 0; i < 4; ++i) mag_audio.gain[i] = mag_audio.target[i] = 1000;
    mag_audio_error[0] = 0;
}
bool SoundData(int id, const char* file) {
    if (id < 0 || id >= MAG_SOUND_LIMIT) return MagAudioFail("Sound ID outside capacity (capacity sounds N in project.mag)");
    int asset = MagLoadSound(file);
    if (asset < 0) return false;
    strcpy_s(mag_sound_bindings[id], 256, mag_sounds[asset].file);
    mag_audio_error[0] = 0;
    return true;
}
// Ana parca: grubun konumsuz, katmansiz dongusu (muzik ya da ortam sesi tektir).
static bool MagIsTrack(const MagVoice* v, int bus) {
    return v->file[0] && v->bus == bus && v->loop && !v->layer &&
           !(v->flags & (MAG_VOICE_POSITIONED | MAG_VOICE_THEME | MAG_VOICE_REGION));
}
static MagVoice* MagTrack(int bus) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (MagIsTrack(&mag_audio.voices[i], bus)) return &mag_audio.voices[i];
    return NULL;
}
static u32 MagVoiceStep(const MagVoice* v, u32 rate) {
    return (u32)((uint64_t)rate * (uint64_t)(v->pitch ? v->pitch : 100) / 6000u);
} // adim basina kare
// Ses secenegi (25.7f, project.mag tempo/vary/alt): baglanmis dosya adiyla.
static const MagSoundOption* MagSoundOptionOf(const char* file) {
    for (int k = 0; file && file[0] && k < mag_project.sound_option_count; ++k) {
        int id = MagContentOrdinal(mag_project.sound_options[k].sound, MAG_CONTENT_SOUND);
        if (id >= 0 && id < MAG_SOUND_LIMIT && !strcmp(mag_sound_bindings[id], file)) return &mag_project.sound_options[k];
    }
    return NULL;
}
// Muzigin vurus (bar false) ya da olcu (true) boyu kare olarak; tempo yoksa 0.
static u32 MagMusicUnit(bool bar) {
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    const MagSoundOption* o = t ? MagSoundOptionOf(t->file) : NULL;
    int asset = t ? MagFindSound(t->file) : -1;
    if (!o || !o->bpm || asset < 0) return 0;
    u32 beat = (u32)((uint64_t)mag_sounds[asset].rate * 60u / (uint64_t)o->bpm);
    return bar ? beat * (u32)o->beats : beat;
}
// Son adimda muzik bir vurus/olcu sinirini gecti mi (dongu basi da sinirdir); tempo yoksa her adim.
static bool MagMusicCrossed(bool bar) {
    u32 unit = MagMusicUnit(bar);
    if (!unit) return true;
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    int asset = MagFindSound(t->file);
    return !t->delay && t->position % unit < MagVoiceStep(t, mag_sounds[asset].rate);
}
static uint64_t MagAudioHash(uint64_t x) {
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    x *= UINT64_C(0xc4ceb9fe1a85ec53);
    x ^= x >> 33;
    return x;
}
static MagVoice* MagStartVoice(const char* file, int bus, bool loop) {
    if (bus < 0 || bus > 3 || !file || !file[0] || MagFindSound(file) < 0 || mag_audio.serial == UINT64_MAX) {
        MagAudioFail("Sound not loaded or serial exhausted");
        return NULL;
    }
    const char* chosen = file;
    int pitch = 100, gain = 1000;
    const MagSoundOption* o = loop ? NULL : MagSoundOptionOf(file);
    if (o) { // cesitleme: ayni dizi her zaman ayni secim (belirlenimci; sira sayaci kayitta)
        uint64_t h = MagAudioHash(mag_audio.serial + 1);
        int pick = o->alt_count ? (int)(h % (uint64_t)(o->alt_count + 1)) : 0;
        if (pick > 0) {
            int id = MagContentOrdinal(o->alts[pick - 1], MAG_CONTENT_SOUND);
            if (id >= 0 && id < MAG_SOUND_LIMIT && mag_sound_bindings[id][0] && MagFindSound(mag_sound_bindings[id]) >= 0)
                chosen = mag_sound_bindings[id];
        }
        if (o->pitch) pitch += (int)((h >> 16) % (uint64_t)(2 * o->pitch + 1)) - o->pitch;
        if (o->volume) gain -= (int)((h >> 32) % (uint64_t)(o->volume + 1)) * 10;
    }
    if (loop)
        for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
            if (MagIsTrack(&mag_audio.voices[i], bus) && !strcmp(mag_audio.voices[i].file, file)) return &mag_audio.voices[i];
    if (loop && bus == AUDIO_MUSIC) {
        for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
            if (mag_audio.voices[i].layer) memset(&mag_audio.voices[i], 0, sizeof(mag_audio.voices[i]));
        mag_tension.layers = 0;
    } // yeni parca: katmanlar biter
    int slot = -1;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (!mag_audio.voices[i].file[0]) {
            slot = i;
            break;
        }
    // Music and ambience are single tracks; replacement does not require a free voice.
    if (loop)
        for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
            if (MagIsTrack(&mag_audio.voices[i], bus)) {
                slot = i;
                break;
            }
    // Kanallar doluysa tek seferlik yeni ses en eski tek seferlik sesin yerini alir (hizli tiklama sesi yutmasin; botlar
    // tek ekranli bir oyunda buldu). Donguler (muzik, ortam, konumlu dongu) calmaya devam eder.
    if (slot < 0 && !loop) {
        uint64_t oldest = UINT64_MAX;
        for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
            if (!mag_audio.voices[i].loop && mag_audio.voices[i].serial < oldest) {
                oldest = mag_audio.voices[i].serial;
                slot = i;
            }
    }
    if (slot < 0) {
        MagAudioFail("Voice capacity 16; new sound rejected");
        return NULL;
    }
    MagVoice voice;
    MAG_CLEAR(voice);
    strcpy_s(voice.file, sizeof(voice.file), chosen);
    voice.serial = ++mag_audio.serial;
    voice.bus = bus;
    voice.loop = loop;
    voice.gain = gain;
    voice.pitch = pitch;
    mag_audio.voices[slot] = voice;
    return &mag_audio.voices[slot];
}
static bool MagPlaySoundFile(const char* file, int bus, bool loop) {
    return MagStartVoice(file, bus, loop) != NULL;
}
bool Sound(int id) {
    return id >= 0 && id < MAG_SOUND_LIMIT && MagPlaySoundFile(mag_sound_bindings[id], AUDIO_EFFECTS, false);
}
bool UISound(int id) {
    return id >= 0 && id < MAG_SOUND_LIMIT && MagPlaySoundFile(mag_sound_bindings[id], AUDIO_UI, false);
}
// Tempolu muzik calarken baska parca olcu basinda baslar (bekleyen parca next_music); ayni parca bekleyeni iptal eder.
bool Music(int id) {
    if (id < 0 || id >= MAG_SOUND_LIMIT || !mag_sound_bindings[id][0] || MagFindSound(mag_sound_bindings[id]) < 0)
        return MagAudioFail("Sound not loaded");
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    if (t && strcmp(t->file, mag_sound_bindings[id]) && MagMusicUnit(true)) {
        strcpy_s(mag_audio.next_music, sizeof(mag_audio.next_music), mag_sound_bindings[id]);
        return true;
    }
    mag_audio.next_music[0] = 0;
    return MagPlaySoundFile(mag_sound_bindings[id], AUDIO_MUSIC, true);
}
bool Ambience(int id) {
    return id >= 0 && id < MAG_SOUND_LIMIT && MagPlaySoundFile(mag_sound_bindings[id], AUDIO_AMBIENCE, true);
}
bool StopAudio(int bus) {
    if (bus < 0 || bus > 3) return false;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].bus == bus) MAG_CLEAR(mag_audio.voices[i]);
    if (bus == AUDIO_MUSIC) {
        mag_tension.layers = 0;
        mag_audio.next_music[0] = 0;
    }
    return true;
}
// Yalniz ana parcayi durdurur (oda kaydi 'ambience none': odanin konumlu sesleri surer).
static void MagStopTrack(int bus) {
    MagVoice* t = MagTrack(bus);
    if (t) MAG_CLEAR(*t);
}
// Vurgu (25.7f): muzik grubunda bir kez; tempolu muzikte bir sonraki vurusta baslar, calarken muzigi kisar.
bool Stinger(int id) {
    if (id < 0 || id >= MAG_SOUND_LIMIT) return MagAudioFail("Stinger: sound id");
    u32 beat = MagMusicUnit(false), wait = 0;
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    if (beat) {
        u32 step = MagVoiceStep(t, mag_sounds[MagFindSound(t->file)].rate);
        u32 left = beat - (u32)(t->position % beat);
        wait = left <= step ? 0 : (left + step - 1) / step;
    }
    MagVoice* v = MagStartVoice(mag_sound_bindings[id], AUDIO_MUSIC, false);
    if (!v) return false;
    v->flags |= MAG_VOICE_STINGER;
    v->delay = (int)wait;
    return true;
}
// Konumlu ses (25.7f): dunyadaki noktada bir kez; oyuncuya uzakligi duzeyi, yonu sol/sagi belirler.
static MagVoice* MagStartAt(const char* file, int bus, bool loop, f32 x, f32 y, f32 radius) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(radius) || radius < 50 || radius > 100000) {
        MagAudioFail("SoundAt: finite position, radius 50..100000");
        return NULL;
    }
    MagVoice* v = NULL;
    int slot = -1;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (!mag_audio.voices[i].file[0]) {
            slot = i;
            break;
        }
    if (loop) { // konumlu dongu tek parca kurali disinda: bos yuvaya (tek seferlik ses doluysa en eskinin yerini alir)
        if (slot < 0) {
            MagAudioFail("Voice capacity 16; new sound rejected");
            return NULL;
        }
        if (!file || !file[0] || MagFindSound(file) < 0 || mag_audio.serial == UINT64_MAX) {
            MagAudioFail("Sound not loaded or serial exhausted");
            return NULL;
        }
        v = &mag_audio.voices[slot];
        MAG_CLEAR(*v);
        strcpy_s(v->file, sizeof(v->file), file);
        v->serial = ++mag_audio.serial;
        v->bus = bus;
        v->loop = true;
        v->gain = 1000;
        v->pitch = 100;
    } else
        v = MagStartVoice(file, bus, false);
    if (v) {
        v->flags |= MAG_VOICE_POSITIONED;
        v->x = x;
        v->y = y;
        v->radius = radius;
    }
    return v;
}
bool SoundAt(int id, f32 x, f32 y) {
    return id >= 0 && id < MAG_SOUND_LIMIT && MagStartAt(mag_sound_bindings[id], AUDIO_EFFECTS, false, x, y, 1200.0f) != NULL;
}
// Muzik vurusu: parcanin (dongu basindan) kacinci vurusu; tempo yoksa -1.
int MusicBeat(void) {
    u32 beat = MagMusicUnit(false);
    const MagVoice* t = MagTrack(AUDIO_MUSIC);
    return beat && t ? (int)(t->position / beat) : -1;
}
// Vurgu calarken muzigin kisilmasi (sunum; 0..1).
static f32 MagAudioDuck(const MagVoice* v) {
    if (v->flags & (MAG_VOICE_STINGER | MAG_VOICE_THEME)) return 1.0f;
    f32 hush = v->bus == AUDIO_MUSIC || v->bus == AUDIO_AMBIENCE ? 1.0f - mag_tale.hush : 1.0f; // konusan kisar
    if ((v->bus == AUDIO_MUSIC || v->bus == AUDIO_AMBIENCE) && MagFlowVoicePlaying()) hush *= 0.55f; // seslendirme anlasilsin
    if (v->bus != AUDIO_MUSIC) return hush;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* s = &mag_audio.voices[i];
        if (s->file[0] && (s->flags & MAG_VOICE_STINGER) && !s->delay) return 0.35f * hush;
    }
    return hush;
}
bool Volume(int bus, int percent) {
    if (bus < 0 || bus > 3 || percent < 0 || percent > 100) return false;
    mag_audio.gain[bus] = mag_audio.target[bus] = percent * 10;
    mag_audio.fade[bus] = 0;
    return true;
}
bool FadeAudio(int bus, int percent, int milliseconds) {
    if (bus < 0 || bus > 3 || percent < 0 || percent > 100 || milliseconds < 1 || milliseconds > 60000) return false;
    mag_audio.target[bus] = percent * 10;
    mag_audio.fade[bus] = (milliseconds * 60 + 999) / 1000;
    return true;
}
// Ses saati oyunun saatinden ayridir (Eksikler 18): konusma, mini oyun, kapi gecisi ve isabet duraklamasi muzigi, ortam
// sesini ve baslamis sesleri durdurmaz. Adim adim ilerler, bu yuzden geri sarma ve kayit ayni yerden surer.
static void MagTickAudio(void) {
    for (int i = 0; i < 4; ++i)
        if (mag_audio.fade[i] > 0) {
            mag_audio.gain[i] += (mag_audio.target[i] - mag_audio.gain[i]) / mag_audio.fade[i];
            if (!--mag_audio.fade[i]) mag_audio.gain[i] = mag_audio.target[i];
        }
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* voice = &mag_audio.voices[i];
        if (!voice->file[0]) continue;
        if (voice->delay > 0) {
            --voice->delay;
            continue;
        }
        int asset = MagFindSound(voice->file);
        if (asset < 0) continue;
        const MagSoundAsset* sound = &mag_sounds[asset];
        voice->position += MagVoiceStep(voice, sound->rate);
        if (voice->position >= sound->frames) {
            if (voice->loop)
                voice->position %= sound->frames;
            else
                MAG_CLEAR(*voice);
        }
    }
    if (mag_audio.next_music[0] && (!MagTrack(AUDIO_MUSIC) || MagMusicCrossed(true))) { // bekleyen parca olcu basinda
        char next[256];
        strcpy_s(next, sizeof(next), mag_audio.next_music);
        mag_audio.next_music[0] = 0;
        (void)MagPlaySoundFile(next, AUDIO_MUSIC, true);
    }
}

int AudioLevel(int bus) {
    return bus >= 0 && bus < 4 ? mag_audio.target[bus] / 10 : -1;
}
