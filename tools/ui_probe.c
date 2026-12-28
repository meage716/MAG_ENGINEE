// Actual renderer exports at the supported preview aspects, without changing the world.
#include "../tests/test_runtime.h"
#include "../examples/interface.c"
int main(void) {
    static u32 pixels[1000 * 700];
    GameOffscreenBuffer buffer = {pixels, 1000, 700, 4000};
    if (!Engine_Start(1000, 700) || MagScriptError()[0]) return 1;
    UIScale(100);
    const int widths[] = {0, 800, 1280, 1920}, heights[] = {0, 600, 720, 1080};
    for (int k = 0; k < 4; ++k) {
        if (!UIPreview(widths[k], heights[k]) || !Engine_Step(NULL) || !Engine_Draw(&buffer) || MagUIError()[0] ||
            MagScriptError()[0]) {
            fprintf(stderr, "%s %s\n", MagUIError(), MagScriptError());
            return 1;
        }
        char path[128];
        sprintf_s(path, sizeof(path), "build/ui-preview-%d.ppm", k);
        FILE* file = NULL;
        if (fopen_s(&file, path, "wb")) return 1;
        fprintf(file, "P6\n1000 700\n255\n");
        for (int i = 0; i < 700000; ++i) {
            fputc((int)((pixels[i] >> 16) & 255), file);
            fputc((int)((pixels[i] >> 8) & 255), file);
            fputc((int)(pixels[i] & 255), file);
        }
        fclose(file);
    }
    puts("PASS: actual UI renderer at native, 800x600, 1280x720 and 1920x1080; no layout overflow.");
    return 0;
}
