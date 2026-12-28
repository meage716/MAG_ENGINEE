#include "../tests/test_runtime.h"
#include "../examples/gameplay.c"
int main(void) {
    static u32 pixels[1000 * 700];
    GameOffscreenBuffer buffer = {pixels, 1000, 700, 4000};
    if (!Engine_Start(1000, 700) || MagScriptError()[0]) return 1;
    for (int i = 0; i < 180; ++i)
        if (!Engine_Step(NULL)) return 1;
    if (MagScriptError()[0] || !Engine_Draw(&buffer)) return 1;
    FILE* file = NULL;
    if (fopen_s(&file, "build/gameplay-preview.ppm", "wb")) return 1;
    fprintf(file, "P6\n1000 700\n255\n");
    for (int i = 0; i < 700000; ++i) {
        fputc((int)((pixels[i] >> 16) & 255), file);
        fputc((int)((pixels[i] >> 8) & 255), file);
        fputc((int)(pixels[i] & 255), file);
    }
    fclose(file);
    puts("PASS: gameplay example ran 180 ticks and rendered with no script error.");
    return 0;
}
