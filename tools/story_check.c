#include "../tests/test_runtime.h"
#include "narrative_validation.c"
static int anchor;
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    Project("project.mag");
    Narrative();
    Script("@script.narrative");
}
void Game(void) {
    ScriptStep();
}
int main(int argc, char** argv) {
    if (!Engine_Start(1000, 700) || MagNarrativeError()[0] || MagScriptError()[0]) {
        fprintf(stderr, "%s %s\n", MagNarrativeError(), MagScriptError());
        return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--choices")) {
        Talk(0);
        MnUnpage();
        return MnRehearse(stdout, 120) ? 0 : 1;
    }
    char text[32768];
    MnScenario scenario;
    const char* file = argc > 1 ? argv[1] : "@scenario.delivery";
    if (argc > 2 || !MagReadDataText(MagContentPath(file, MAG_CONTENT_SCENARIO), text, sizeof(text)) ||
        !MnParseScenario(text, &scenario)) {
        fprintf(stderr, "%s\n", MagNarrativeError());
        return 1;
    }
    MnResult result = MnRunScenario(&scenario);
    printf("%s / line %d / tick %llu\n", result.message, result.line, (unsigned long long)result.tick);
    return result.status;
}
