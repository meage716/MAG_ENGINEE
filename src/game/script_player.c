// Oynatici (27.2): .magc ile yazilan her proje bu exe ile calisir; derleyici gerekmez.
// build_output\mag_player.exe dosyasini projenin data/ klasorunun yanina kopyala (adini degistirebilirsin) ve calistir.
// Editorun Oynat'i ile ayni kurulum (editor_model.c Start): data/project.mag, projedeki ilk ayar dosyasi, sonra
// @script.main kaydindaki betik (genellikle data/main.magc). mag_build.c motordan sonra ekler; ic adlari gorur.
#include "../engine/mag.h"

void Start(void) {
    if (!Project("project.mag")) return; // hata Debug derlemede ekranda, surumde Error() ile okunur
    char id[80];
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_SETTINGS) {
            sprintf_s(id, sizeof(id), "@%s", mag_project.entries[i].id);
            (void)Settings(id);
            break;
        }
    Script("@script.main");
}

void Game(void) {}
