// Ses aygitinda yanki kanali ve boguk ses (Eksikler 18): gercek XAudio2 yolu. Aygiti olmayan bilgisayarda (CI) yalniz
// hesap bolumu calisir. Ses duyulmaz: gruplarin duzeyi sifirdir.
#include "../src/editor/editor_runtime.h"
#include "../src/platform/win32_audio.c"
#include <math.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,Error(),AudioDeviceError());return 1;}}while(0)
static bool Wav(const wchar_t* path) {
    static short pcm[24000];
    for (int i = 0; i < 24000; ++i) pcm[i] = (short)(9000 * sin(i * 0.05));
    unsigned char h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x80, 0xBB, 0, 0, 0, 0x77, 1, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a'};
    const u32 data = sizeof(pcm), riff = data + 36;
    memcpy(h + 4, &riff, 4), memcpy(h + 40, &data, 4);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    const bool ok = fwrite(h, 1, 44, f) == 44 && fwrite(pcm, 1, sizeof(pcm), f) == sizeof(pcm);
    return !fclose(f) && ok;
}
static void Present(int n) {
    for (int i = 0; i < n; ++i) Engine_PresentAudio(true), Sleep(2);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], path[1300];
    if (!GetTempPathW(1024, base)) return 1;
    swprintf_s(root, 1100, L"%lsmag-aygit-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    swprintf_s(project, 1200, L"%ls\\oyun", root), swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    swprintf_s(path, 1300, L"%ls\\damla.wav", root);
    CHECK(EdNewProject(project, false) && EdOpenProject(manifest) && Wav(path));
    const int asset = EdImportSound(path, "damla");
    CHECK(asset >= 0 && EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720));
    const int sound = MagContentOrdinal("@sound.damla", MAG_CONTENT_SOUND);
    CHECK(sound >= 0 && Engine_Step(NULL));
    for (int bus = 0; bus < 4; ++bus) mag_audio.gain[bus] = mag_audio.target[bus] = 0; // sessiz sinama
    // 1) Yankisiz odada yanki kanali hic acilmaz.
    mag_echo_cache.room = mag_room_id, mag_echo_cache.amount = 0;
    CHECK(Ambience(sound));
    Present(3);
    if (!mag_xaudio) {
        printf("PASS: %d checks; no audio device on this machine, device part skipped.\n", checks);
        return 0;
    }
    CHECK(!mag_echo_voice);
    // 2) Yankili oda: kanal acilir, calan ses iki kanala baglanip surer; hazir degisince parametreler degisir.
    mag_echo_cache.kind = 5, mag_echo_cache.amount = 60;
    Present(120);
    CHECK(mag_echo_voice && mag_echo_kind == 5 && fabsf(mag_echo_level - 1.2f) < 0.01f && !AudioDeviceError()[0]);
    int slot = -1;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_hardware_voices[i]) slot = i;
    CHECK(slot >= 0 && MagVoiceEchoes(&mag_audio.voices[slot]));
    XAUDIO2_VOICE_STATE state;
    mag_hardware_voices[slot]->lpVtbl->GetState(mag_hardware_voices[slot], &state, 0);
    CHECK(state.SamplesPlayed > 0); // aygit gercekten okuyor
    for (int kind = 0; kind < MAG_ECHOES; ++kind) {
        mag_echo_cache.kind = kind;
        Present(2);
        CHECK(mag_echo_kind == kind);
    }
    // 3) Konumlu ses: filtre ve iki kanalli yon matrisi hata vermez; bogukluk yumusak iner cikar.
    MagVoice* v = &mag_audio.voices[slot];
    MagVoice near_voice = *v;
    near_voice.flags |= MAG_VOICE_POSITIONED, near_voice.x = 100, near_voice.y = 100, near_voice.radius = 800;
    near_voice.serial = ++mag_audio.serial;
    *v = near_voice;
    Present(4);
    CHECK(mag_hardware_voices[slot] && mag_hardware_serial[slot] == near_voice.serial);
    XAUDIO2_FILTER_PARAMETERS filter = {0};
    MagVoiceMix(mag_hardware_voices[slot], v, 1, 1.0f), Sleep(40);
    mag_hardware_voices[slot]->lpVtbl->GetFilterParameters(mag_hardware_voices[slot], &filter);
    CHECK(filter.Type == LowPassFilter && fabsf(filter.Frequency - 0.1f) < 0.001f);
    MagVoiceMix(mag_hardware_voices[slot], v, 1, 0.0f), Sleep(40);
    mag_hardware_voices[slot]->lpVtbl->GetFilterParameters(mag_hardware_voices[slot], &filter);
    CHECK(fabsf(filter.Frequency - 1.0f) < 0.001f);
    // 4) Yankisiz odaya gecis: kuyruk yumusak susar, kanal acik kalir. Muzik ve arayuz yankilanmaz.
    mag_echo_cache.amount = 0;
    Present(120);
    CHECK(mag_echo_level == 0 && mag_echo_voice && !AudioDeviceError()[0]);
    MagVoice music = {.bus = AUDIO_MUSIC}, ui = {.bus = AUDIO_UI};
    CHECK(!MagVoiceEchoes(&music) && !MagVoiceEchoes(&ui));
    printf("PASS: %d checks; the reverb send opens in the first echoing room, playing sounds continue on both outputs, presets switch, muffling filters positioned sounds, the tail fades out.\n", checks);
    return 0;
}
