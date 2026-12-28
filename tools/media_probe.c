// Device smoke test is separate from portable/headless behavior tests.
#include "../tests/test_runtime.h"
#include "../src/platform/win32_audio.c"
static int anchor;
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    Project("project.mag");
    SoundData(0, "@sound.step");
    SoundData(1, "@sound.room");
    ActionData(0, "@action.swing");
    Player(200, 240);
    MagPlayerHealth(100);
    PlayerAnimation("@anim.media");
    MagActionView(true);
}
void Game(void) {}
int main(int argc, char** argv) {
    bool listen = argc == 2 && !strcmp(argv[1], "--listen");
    if (argc > 2 || (argc == 2 && !listen)) {
        fprintf(stderr, "Usage: media_probe.exe [--listen]\n");
        return 1;
    }
    if (!Engine_Start(1000, 700) || !MagAudioDevice()) {
        fprintf(stderr, "DEVICE UNAVAILABLE: %s\n", AudioDeviceError());
        return 2;
    }
    Volume(AUDIO_EFFECTS, listen ? 30 : 0);
    Sound(0);
    MagAudioState before = mag_audio;
    Engine_PresentAudio(true);
    int voices = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_hardware_voices[i]) ++voices;
    if (voices != 1 || memcmp(&before, &mag_audio, sizeof(before))) return 1;
    Sleep(120);
    Engine_PresentAudio(false);
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_hardware_voices[i]) return 1;
    // Export the real engine framebuffer, not a UI mockup.
    PlayAction(0);
    for (int i = 0; i < 5; ++i) Engine_Step(NULL);
    static u32 pixels[1000 * 700];
    GameOffscreenBuffer buffer = {pixels, 1000, 700, 4000};
    if (!Engine_Draw(&buffer)) return 1;
    FILE* picture = NULL;
    if (fopen_s(&picture, "build/media-preview.ppm", "wb")) return 1;
    fprintf(picture, "P6\n1000 700\n255\n");
    for (int i = 0; i < 1000 * 700; ++i) {
        fputc((int)((pixels[i] >> 16) & 255), picture);
        fputc((int)((pixels[i] >> 8) & 255), picture);
        fputc((int)(pixels[i] & 255), picture);
    }
    fclose(picture);
    puts(
        "PASS: XAudio2 initialized; committed voice created; focus loss releases output; presentation leaves logical state unchanged.");
    puts(listen ? "Requested audible sample submitted." : "Muted device test; subjective listening not asserted.");
    return 0;
}
