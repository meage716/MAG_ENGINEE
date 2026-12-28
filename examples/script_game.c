// Ayni demo, oyun dilinde. C yalniz projeyi kurar; oyunun kurallari data/main.magc icinde.
// Yeni bir proje bu dosyayla baslar: kodu .magc'de yaz, kaydedince oyun kapanmadan yenilenir.
#include "../src/engine/mag.h"

void Start(void) {
    if (!Project("project.mag")) return; // hata Debug derlemede ekranda gorunur
    Settings("@settings.game");
    RandomSeed(42);
    Script("@script.main");             // Start/Game ve olaylar betikte; her adim kendiliginden calisir
}

void Game(void) {}
