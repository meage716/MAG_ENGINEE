// Derleyici bu dosyadan baslar. #include kaynaklari tek ceviri biriminde toplar.
// Oyun gelistiricisi davranislarini game/main_game.c dosyasina yazar.
#include "engine/mag_engine.h"

#include "engine/core/story.c"
#include "engine/core/input.c"
#include "engine/renderer/render_core.c"
#include "platform/win32_main.c"

#if defined(MAG_EXAMPLE_STORY)
#include "../examples/story.c"
#else
#include "platform/win32_images.c"
#include "platform/win32_data.c"
#include "engine/renderer/images.c"
#include "engine/core/packages.c"
#include "engine/core/game_api.c"
#include "platform/win32_audio.c"
#if defined(MAG_EXAMPLE_EDITOR)
#include "../examples/editor.c"
#elif defined(MAG_EXAMPLE_GAMEPLAY)
#include "../examples/gameplay.c"
#elif defined(MAG_EXAMPLE_INTERFACE)
#include "../examples/interface.c"
#elif defined(MAG_EXAMPLE_MEDIA)
#include "../examples/media.c"
#elif defined(MAG_EXAMPLE_NARRATIVE)
#include "../examples/narrative.c"
#elif defined(MAG_EXAMPLE_LANGUAGE)
#include "../examples/language.c"
#elif defined(MAG_EXAMPLE_MOVEMENT)
#include "../examples/movement.c"
#elif defined(MAG_EXAMPLE_READY)
#include "../examples/ready.c"
#elif defined(MAG_EXAMPLE_SCRIPT)
#include "../examples/script_game.c"
#elif defined(MAG_EXAMPLE_COLLECTOR)
#include "../examples/collector.c"
#elif defined(MAG_PLAYER)
// Oynatici: .magc projeleri icin hazir giris (27.2).
#include "game/script_player.c"
#elif defined(MAG_GAME_INCLUDE)
// Depo disindaki bir oyun (games/<oyun>/src/...): cl /DMAG_GAME_INCLUDE=\"../games/x/src/game.c\" (src/'e gore yol).
#include MAG_GAME_INCLUDE
#else
#include "game/main_game.c"
#endif
#endif


