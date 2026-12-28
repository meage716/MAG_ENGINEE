// Ayni C okuyuculari: kontrol araci ile oyun dosya kurallari ayrismaz.
#include "../tests/test_runtime.h"
#include "project_validation.c"
void Start(void) {}
void Game(void) {}
int main(int argc, char** argv) {
    if (argc != 1 && !(argc == 3 && !strcmp(argv[1], "--uses"))) {
        fprintf(stderr, "Usage: project_check.exe [--uses content.id]\n");
        return 2;
    }
    if (!Project("project.mag")) {
        fprintf(stderr, "%s\n", MagProjectError());
        return 1;
    }
    static MagProjectReport report; // icerik x icerik tablosu (2 MB): yigina konmaz
    bool ok = MagCheckProject(&report, stdout);
    if (argc == 3) {
        int target = MagFindContent(argv[2]);
        if (target < 0) {
            fprintf(stderr, "Unknown content id: %s\n", argv[2]);
            return 2;
        }
        bool affected[MAG_CONTENT_LIMIT];
        int count = MagProjectImpact(&report, target, affected);
        printf("\nIMPACT %s: %d dependent assets\n", argv[2], count);
        for (int i = 0; i < mag_project.count; ++i)
            if (affected[i] && i != target)
                printf("  %s (%s)\n", mag_project.entries[i].id, MagReportUses(&report, i, target) ? "direct" : "indirect");
    }
    return ok ? 0 : 1;
}
