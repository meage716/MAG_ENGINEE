// XAudio2 through its C interface. Hardware pointers never enter snapshots.
#define CINTERFACE
#include <xaudio2.h>
#include <xaudio2fx.h>
static HMODULE mag_xaudio_dll;
static IXAudio2* mag_xaudio;
static IXAudio2MasteringVoice* mag_master;
// Yanki (Eksikler 18): tek ortak yanki kanali; ilk yankili odada acilir. Efekt ve ortam sesleri hem ana kanala hem buraya
// gider, kanalin duzeyi odanin yuzdesidir. Muzik, arayuz ve satir sesi yankilanmaz.
static IXAudio2SubmixVoice* mag_echo_voice;
static bool mag_echo_tried;
static int mag_echo_kind = -1;
static f32 mag_echo_level, mag_muffle[MAG_VOICE_LIMIT]; // boguklugun yumusayan degeri 0..1
static IXAudio2SourceVoice* mag_hardware_voices[MAG_VOICE_LIMIT];
static uint64_t mag_hardware_serial[MAG_VOICE_LIMIT], mag_hardware_tick;
static bool mag_audio_attempted, mag_audio_com;
static char mag_audio_device_error[192];
const char* AudioDeviceError(void) {
    return mag_audio_device_error;
}
// Akan OGG (Asama 19.3): ses basina cozucu ve 3 dongusel tampon (her biri ~0.25 sn); kuyruk azaldikca doldurulur.
#define MAG_STREAM_BUFFERS 3
static stb_vorbis* mag_stream_decoder[MAG_VOICE_LIMIT];
static short* mag_stream_memory[MAG_VOICE_LIMIT];
static int mag_stream_next[MAG_VOICE_LIMIT], mag_stream_frames[MAG_VOICE_LIMIT], mag_stream_channels[MAG_VOICE_LIMIT];
static bool mag_stream_loop[MAG_VOICE_LIMIT], mag_stream_done[MAG_VOICE_LIMIT];
static void MagDestroyVoice(int i) {
    if (mag_hardware_voices[i]) mag_hardware_voices[i]->lpVtbl->DestroyVoice(mag_hardware_voices[i]);
    mag_hardware_voices[i] = NULL;
    mag_hardware_serial[i] = 0;
    if (mag_stream_decoder[i]) stb_vorbis_close(mag_stream_decoder[i]);
    mag_stream_decoder[i] = NULL;
    free(mag_stream_memory[i]);
    mag_stream_memory[i] = NULL;
}
static void MagStreamFeed(int i) {
    IXAudio2SourceVoice* voice = mag_hardware_voices[i];
    if (!voice || !mag_stream_decoder[i]) return;
    XAUDIO2_VOICE_STATE state;
    voice->lpVtbl->GetState(voice, &state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
    int channels = mag_stream_channels[i], frames = mag_stream_frames[i];
    for (UINT32 queued = state.BuffersQueued; queued < MAG_STREAM_BUFFERS && !mag_stream_done[i]; ++queued) {
        short* samples = mag_stream_memory[i] + (size_t)mag_stream_next[i] * frames * channels;
        int n = MagOggRead(mag_stream_decoder[i], channels, mag_stream_loop[i], samples, frames);
        XAUDIO2_BUFFER buffer = {0};
        buffer.AudioBytes = (UINT32)(n * channels * 2);
        buffer.pAudioData = (const BYTE*)samples;
        if (n < frames) {
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            mag_stream_done[i] = true;
            if (!n) break;
        }
        if (FAILED(voice->lpVtbl->SubmitSourceBuffer(voice, &buffer, NULL))) {
            mag_stream_done[i] = true;
            break;
        }
        mag_stream_next[i] = (mag_stream_next[i] + 1) % MAG_STREAM_BUFFERS;
    }
}
static void MagAudioSilence(void) { // ses dosyalari bellekten silinmeden once
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) MagDestroyVoice(i);
}
static void MagAudioShutdown(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) MagDestroyVoice(i);
    if (mag_echo_voice) mag_echo_voice->lpVtbl->DestroyVoice(mag_echo_voice);
    mag_echo_voice = NULL;
    if (mag_master) mag_master->lpVtbl->DestroyVoice(mag_master);
    if (mag_xaudio) mag_xaudio->lpVtbl->Release(mag_xaudio);
    if (mag_xaudio_dll) FreeLibrary(mag_xaudio_dll);
    if (mag_audio_com) CoUninitialize();
    mag_audio_com = false;
    mag_master = NULL;
    mag_xaudio = NULL;
    mag_xaudio_dll = NULL;
}
static bool MagAudioDevice(void) {
    if (mag_audio_attempted) return mag_xaudio != NULL;
    mag_audio_attempted = true;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    mag_audio_com = SUCCEEDED(hr);
    mag_xaudio_dll = LoadLibraryExW(L"xaudio2_9.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!mag_xaudio_dll) mag_xaudio_dll = LoadLibraryExW(L"xaudio2_8.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef HRESULT(WINAPI * MagCreateXAudio)(IXAudio2**, UINT32, XAUDIO2_PROCESSOR);
    MagCreateXAudio create = NULL;
    FARPROC proc = mag_xaudio_dll ? GetProcAddress(mag_xaudio_dll, "XAudio2Create") : NULL;
    _Static_assert(sizeof(create) == sizeof(proc), "Windows function pointer size");
    memcpy(&create, &proc, sizeof(create));
    if (!create || FAILED(create(&mag_xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR)) ||
        FAILED(mag_xaudio->lpVtbl->CreateMasteringVoice(mag_xaudio, &mag_master, 2, 48000, 0, NULL, NULL,
                                                        AudioCategory_GameEffects))) {
        strcpy_s(mag_audio_device_error, sizeof(mag_audio_device_error), "XAudio2 output unavailable; simulation remains active");
        MagAudioShutdown();
        return false;
    }
    if (atexit(MagAudioShutdown)) {
        MagAudioShutdown();
        return false;
    }
    mag_audio_release = MagAudioSilence;
    return true;
}
static bool MagEchoOpen(void) {
    if (mag_echo_voice || mag_echo_tried) return mag_echo_voice != NULL;
    mag_echo_tried = true;
    typedef HRESULT(WINAPI * MagCreateReverb)(IUnknown**);
    MagCreateReverb create = NULL;
    FARPROC proc = GetProcAddress(mag_xaudio_dll, "CreateAudioReverb");
    memcpy(&create, &proc, sizeof(create));
    IUnknown* reverb = NULL;
    if (!create || FAILED(create(&reverb)) || !reverb) return false;
    XAUDIO2_EFFECT_DESCRIPTOR effect = {reverb, TRUE, 2};
    XAUDIO2_EFFECT_CHAIN chain = {1, &effect};
    const HRESULT hr = mag_xaudio->lpVtbl->CreateSubmixVoice(mag_xaudio, &mag_echo_voice, 2, 48000, 0, 0, NULL, &chain);
    reverb->lpVtbl->Release(reverb); // kanal kendi basvurusunu tutar
    if (FAILED(hr)) {
        mag_echo_voice = NULL;
        return false;
    }
    mag_echo_kind = -1, mag_echo_level = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) MagDestroyVoice(i); // calan sesler iki kanala birden baglanip kaldigi yerden surer
    return true;
}
static void MagEchoUpdate(void) {
    static const XAUDIO2FX_REVERB_I3DL2_PARAMETERS presets[MAG_ECHOES] = {
        XAUDIO2FX_I3DL2_PRESET_ROOM,          XAUDIO2FX_I3DL2_PRESET_STONEROOM, XAUDIO2FX_I3DL2_PRESET_CONCERTHALL,
        XAUDIO2FX_I3DL2_PRESET_STONECORRIDOR, XAUDIO2FX_I3DL2_PRESET_BATHROOM,  XAUDIO2FX_I3DL2_PRESET_CAVE,
        XAUDIO2FX_I3DL2_PRESET_SEWERPIPE,     XAUDIO2FX_I3DL2_PRESET_FOREST};
    int kind = 0;
    const int amount = MagRoomEcho(&kind);
    if (!mag_echo_voice && (!amount || !MagEchoOpen())) return;
    if (amount && kind != mag_echo_kind) {
        XAUDIO2FX_REVERB_PARAMETERS native;
        ReverbConvertI3DL2ToNative(&presets[kind], &native, FALSE);
        if (SUCCEEDED(
                mag_echo_voice->lpVtbl->SetEffectParameters(mag_echo_voice, 0, &native, sizeof(native), XAUDIO2_COMMIT_NOW)))
            mag_echo_kind = kind;
    }
    const f32 want = (f32)amount / 100.0f * 2.0f; // hazirlar kisik gelir (-10 dB)
    mag_echo_level += (want - mag_echo_level) * 0.08f;
    if (fabsf(want - mag_echo_level) < 0.005f) mag_echo_level = want;
    mag_echo_voice->lpVtbl->SetVolume(mag_echo_voice, mag_echo_level, XAUDIO2_COMMIT_NOW);
}
static bool MagVoiceEchoes(const MagVoice* v) {
    return mag_echo_voice && (v->bus == AUDIO_EFFECTS || v->bus == AUDIO_AMBIENCE);
}
// Sesin duzeyi: grup x ses kazanci x vurgu kisma x uzaklik; perde; konumlu seste sol/sag (25.7f). Ana ses iki kanallidir.
static void MagVoiceMix(IXAudio2SourceVoice* voice, const MagVoice* intent, int channels, f32 muffle) {
    f32 gain = 1.0f, pan = 0.0f;
    MagVoiceSpatial(intent, &gain, &pan);
    if (intent->flags & MAG_VOICE_POSITIONED) { // duvarin arkasinda: tizler kesilir (~760 Hz), ses kisilir
        const XAUDIO2_FILTER_PARAMETERS filter = {LowPassFilter, 1.0f - 0.9f * muffle, 1.0f};
        voice->lpVtbl->SetFilterParameters(voice, &filter, XAUDIO2_COMMIT_NOW);
        gain *= 1.0f - 0.45f * muffle;
    }
    voice->lpVtbl->SetVolume(
        voice, (f32)mag_audio.gain[intent->bus] / 1000.0f * (f32)intent->gain / 1000.0f * MagAudioDuck(intent) * gain,
        XAUDIO2_COMMIT_NOW);
    voice->lpVtbl->SetFrequencyRatio(voice, (f32)(intent->pitch ? intent->pitch : 100) / 100.0f, XAUDIO2_COMMIT_NOW);
    if (!(intent->flags & MAG_VOICE_POSITIONED) || channels < 1 || channels > 2) return;
    f32 left = pan > 0 ? 1.0f - pan : 1.0f, right = pan < 0 ? 1.0f + pan : 1.0f, matrix[4] = {0};
    if (channels == 1) {
        matrix[0] = left;
        matrix[1] = right;
    } else {
        matrix[0] = left;
        matrix[3] = right;
    } // indeks: hedef*kaynak_kanal + kaynak
    voice->lpVtbl->SetOutputMatrix(voice, (IXAudio2Voice*)mag_master, (UINT32)channels, 2, matrix, XAUDIO2_COMMIT_NOW);
    if (MagVoiceEchoes(intent))
        voice->lpVtbl->SetOutputMatrix(voice, (IXAudio2Voice*)mag_echo_voice, (UINT32)channels, 2, matrix, XAUDIO2_COMMIT_NOW);
}
void Engine_PresentAudio(bool focused) {
    // Lazy device opening avoids starting audio services for silent projects.
    bool any = false;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0]) any = true;
    if (!any && !mag_audio_attempted) return;
    if (!MagAudioDevice()) return;
    bool paused = !focused || SaveBusy() || mag_time_paused || mag_time_seeking;
    uint64_t tick = Engine_Tick();
    bool discontinuity = tick < mag_hardware_tick || tick - mag_hardware_tick > 15;
    MagEchoUpdate();
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* intent = &mag_audio.voices[i];
        const f32 want = intent->file[0] && MagVoiceMuffled(intent) ? 1.0f : 0.0f;
        mag_muffle[i] = mag_hardware_serial[i] == intent->serial ? mag_muffle[i] + (want - mag_muffle[i]) * 0.15f : want;
        if (paused || !intent->file[0] || intent->delay > 0 || discontinuity) {
            MagDestroyVoice(i);
            continue;
        }
        if (mag_hardware_serial[i] != intent->serial) {
            MagDestroyVoice(i);
            int id = MagFindSound(intent->file);
            if (id < 0) continue;
            const MagSoundAsset* a = &mag_sounds[id];
            WAVEFORMATEX format = {0};
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = (WORD)a->channels;
            format.nSamplesPerSec = a->rate;
            format.wBitsPerSample = 16;
            format.nBlockAlign = (WORD)(a->channels * 2);
            format.nAvgBytesPerSec = a->rate * format.nBlockAlign;
            IXAudio2SourceVoice* voice = NULL;
            XAUDIO2_SEND_DESCRIPTOR send[2] = {{0, (IXAudio2Voice*)mag_master}, {0, (IXAudio2Voice*)mag_echo_voice}};
            const XAUDIO2_VOICE_SENDS sends = {2, send};
            const UINT32 use = intent->flags & MAG_VOICE_POSITIONED ? XAUDIO2_VOICE_USEFILTER : 0;
            if (FAILED(mag_xaudio->lpVtbl->CreateSourceVoice(mag_xaudio, &voice, &format, use, 2.0f, NULL,
                                                             MagVoiceEchoes(intent) ? &sends : NULL, NULL))) {
                strcpy_s(mag_audio_device_error, sizeof(mag_audio_device_error), "XAudio2 voice creation failed");
                continue;
            }
            if (a->stream) {
                // Akis: mantiksal konumdan cozmeye baslanir; dongu cozucude.
                mag_stream_frames[i] = (int)a->rate / 4;
                mag_stream_channels[i] = (int)a->channels;
                mag_stream_loop[i] = intent->loop;
                mag_stream_done[i] = false;
                mag_stream_next[i] = 0;
                mag_stream_memory[i] = malloc((size_t)MAG_STREAM_BUFFERS * mag_stream_frames[i] * a->channels * sizeof(short));
                mag_stream_decoder[i] = MagOggOpen(a, intent->position);
                mag_hardware_voices[i] = voice;
                mag_hardware_serial[i] = intent->serial;
                if (!mag_stream_memory[i] || !mag_stream_decoder[i]) {
                    MagDestroyVoice(i);
                    strcpy_s(mag_audio_device_error, sizeof(mag_audio_device_error), "OGG stream could not start");
                    continue;
                }
                MagStreamFeed(i);
                MagVoiceMix(voice, intent, (int)a->channels, mag_muffle[i]);
                voice->lpVtbl->Start(voice, 0, XAUDIO2_COMMIT_NOW);
                continue;
            }
            XAUDIO2_BUFFER buffer = {0};
            buffer.AudioBytes = a->bytes;
            buffer.pAudioData = a->pcm;
            buffer.PlayBegin = (UINT32)intent->position;
            buffer.PlayLength = a->frames - buffer.PlayBegin;
            // Start at logical cursor, then repeat the complete music/ambience buffer.
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            if (FAILED(voice->lpVtbl->SubmitSourceBuffer(voice, &buffer, NULL))) {
                voice->lpVtbl->DestroyVoice(voice);
                continue;
            }
            if (intent->loop) {
                buffer.PlayBegin = 0;
                buffer.PlayLength = a->frames;
                buffer.LoopBegin = 0;
                buffer.LoopLength = a->frames;
                buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
                voice->lpVtbl->SubmitSourceBuffer(voice, &buffer, NULL);
            }
            mag_hardware_voices[i] = voice;
            mag_hardware_serial[i] = intent->serial;
            MagVoiceMix(voice, intent, (int)a->channels, mag_muffle[i]);
            voice->lpVtbl->Start(voice, 0, XAUDIO2_COMMIT_NOW);
        } else if (mag_hardware_voices[i]) {
            int id = MagFindSound(intent->file);
            MagVoiceMix(mag_hardware_voices[i], intent, id >= 0 ? (int)mag_sounds[id].channels : 1, mag_muffle[i]);
            MagStreamFeed(i);
        } // ses kazanci: gerilim katmanlari (22.5b)
    }
    mag_hardware_tick = tick;
}
