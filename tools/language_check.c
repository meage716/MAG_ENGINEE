// Build-time source diagnostics, also usable before opening the game/editor.
#include "../tests/test_runtime.h"
#include <stdio.h>
void Start(void) {}
void Game(void) {}
static void Report(const char* file, const char* source, const MlError* error) {
    fprintf(stderr, "%s:%d:%d: %s\n", file, error->line, error->column, error->text);
    const char* line = source;
    int n = 1;
    while (*line && n < error->line) {
        if (*line++ == '\n') ++n;
    }
    const char* end = strchr(line, '\n');
    size_t length = end ? (size_t)(end - line) : strlen(line);
    if (length > 256) length = 256;
    fprintf(stderr, "%.*s\n", (int)length, line);
    for (int i = 1; i < error->column && i < 257; ++i) fputc(' ', stderr);
    fputs("^\n", stderr);
}
int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        puts("Usage: language.bat data/file.magc [zero-argument-event]");
        return 2;
    }
    FILE* file = NULL;
    if (fopen_s(&file, argv[1], "rb") || !file) {
        fprintf(stderr, "Cannot open %s\n", argv[1]);
        return 1;
    }
    static char source[ML_SOURCE_BYTES];
    size_t n = fread(source, 1, sizeof(source) - 1, file);
    bool ok = !ferror(file) && fgetc(file) == EOF && !memchr(source, 0, n);
    fclose(file);
    source[n] = 0;
    if (!ok) {
        fputs("Source exceeds 32767 bytes or contains NUL\n", stderr);
        return 1;
    }
    if (!Engine_Start(800, 600)) return 1;
    // Icerik sabitleri (ROOM_*, SOUND_*, oyun degerleri) data/project.mag'den gelir.
    FILE* manifest = NULL;
    static char project[131072];
    if (!fopen_s(&manifest, "data/project.mag", "rb") && manifest) {
        size_t bytes = fread(project, 1, sizeof(project) - 1, manifest);
        fclose(manifest);
        project[bytes] = 0;
        if (!MagParseProject(project, &mag_project)) {
            fprintf(stderr, "%s\n", MagProjectError());
            return 1;
        }
    }
    MlHost host = MagScriptHostInfo();
    if (!MlCompile(&mag_script_program, source, &host, &mag_script_error)) {
        Report(argv[1], source, &mag_script_error);
        return 1;
    }
    printf("PASS: %d functions, %d globals, %d bytecode instructions; %d engine/event bindings.\n",
           mag_script_program.functions_count, mag_script_program.global_count, mag_script_program.count, host.count);
    if (argc == 3) {
        MlReset(&mag_script_program, &mag_script_state);
        if (!ScriptEvent(argv[2])) {
            Report(argv[1], source, &mag_script_error);
            return 1;
        }
        puts("PASS: event completed in isolated engine state.");
    }
    return 0;
}
