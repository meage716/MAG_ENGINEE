#include "editor_root.h"
// 27.3b: oda kayitlari yiginda 64 KB tamponlarla duzenlenir; editor ve editor testleri 8 MiB yiginla baglanir.
#pragma comment(linker, "/STACK:8388608")
#include "../engine/core/story.c"
#include "../engine/core/input.c"
#include "../engine/renderer/render_core.c"
#include "../platform/win32_images.c"
#include "../platform/win32_data.c"
#include "../engine/renderer/images.c"
#include "../engine/core/packages.c"
#include "../engine/core/game_api.c"
#include "../../tools/project_validation.c"
#include "common/editor_guard.c" // onizleme korumasi ve cokme raporu (Eksikler 3)
#include "common/editor_model.c"
#include "common/editor_other_side.c" // Eksikler 16: oteki yuz odalari (yalniz farklar yazilir)
#include "common/editor_explain.c" // Eksikler 13: sorunlarin Turkcesi
#include "common/editor_links.c"
#include "level/editor_structure.c"
#include "common/editor_create.c"
#include "level/editor_templates.c"
#include "common/editor_content.c"
#include "common/editor_draft.c"
#include "code/editor_dll.c"

#include "common/editor_assets.c"
#include "common/editor_journal.c"

#include "common/editor_notes.c"
#include "common/editor_backup.c" // otomatik yedekler (Eksikler 3)
#include "animation/editor_aseprite.c"
#include "animation/editor_anim_files.c" // 27.5e: PNG okuma, .animag kaydi, karakter adi
#include "animation/editor_charimport.c"
#include "animation/editor_anim_cues.c" // Eksikler 5: kareye bagli ses/efekt, vurus izi, uzayan silah kayitlari
#include "animation/editor_anim_check.c" // 27.8e: kare kare denetim (AseComponents sonrasi)
#include "animation/editor_anim_frames.c" // 28.4: kare cogalt / ekle / sil / tasi / kopyala, sayfa ve kayitlar birlikte
#include "animation/editor_poses.c" // 28.4: katman pozlama (katmanlar elle, kare kare; sayfaya basilir)
#include "story/editor_dialogue.c"
#include "story/editor_scene.c"
#include "story/editor_story.c"
#include "story/editor_script_view.c"
#include "ui/editor_fonts.c"
#include "story/editor_books.c" // editor_fonts.c sonrasi (EdEnsureFolder, dil kodu)
#include "ui/editor_screens.c"
#include "ui/editor_ui_edit.c" // 25.9 UI/UX rolu modeli, HUD
#include "ui/editor_ui_tree.c" // 28.4 oge agaci, gruplama, bilesen, gezinme denetimi
#include "level/editor_tilemap_import.c"
#include "level/editor_paint.c"
#include "level/editor_tileprops.c"
#include "level/editor_objects.c"
#include "level/editor_inspect.c"
#include "level/editor_locks.c" // tuvalde kilitle / gizle (Eksikler 17)
#include "level/editor_player.c" // oyuncu tuvalde: gercek cizim, boy (scale / player_scale)
#include "level/editor_living.c" // Eksikler 16: kosul, arena, ayna, saldirilar ve evreler
#include "level/editor_creature.c" // yaratiklar ve sablonlar: gorunum, boy, sorun, farklari yay
#include "level/editor_imagetools.c"
#include "sound/editor_sound.c" // seviye modeli sonrasi (EdLvPutRow, EdSetManifestLine)
#include "level/editor_rules.c" // 25.11a/b: olay sayfasi, davranis ekle (EdLvSetEmitter, ExCompile)
#include "common/editor_database.c" // 25.11c: veritabani tablolari
#include "common/editor_palette.c" // 28.4: gorselin renk paletleri (palet resmi, satir ekle, renk yaz)
#include "common/editor_relief.c" // Eksikler 19: gorselin kabartisi (normal harita), cizimden uretme
#include "common/editor_packages.c" // 25.11d: paket disa/ice aktarma
#include "story/editor_voice.c" // Eksikler 18: satirin sesi, seslendirme listesi (editor_sound.c sonrasi)
#include "common/editor_publish.c" // 23.2: oyunu tek klasore paketleme
#include "common/editor_demo.c" // motorun demosu korunur: arayuz games\demo kopyasini acar
#include "common/editor_manage.c" // 27.5b: kullanimlariyla silme, yeniden adlandirma, dunya baglantisini kaldirma
#include "common/editor_impact.c" // 28.7: degisikligin etkisi, bayragi kim yaziyor/okuyor
#include "common/editor_stats.c"
#include "common/editor_awards.c" // Eksikler 19: basarim satirlari
#include "level/editor_companions.c" // Eksikler 19: yoldas adlari, nesne adini tasima
#include "common/editor_regions.c" // Eksikler 6: stat, hasar turu, yetenek satirlari
#include "common/editor_team_notes.c" // 27.5g: ekip notlari (yazar, tarih; data/notes.mag)
#include "animation/editor_mannequin.c" // 27.8: 3B manken (.glb) -> kare sayfasi (EdNameFromText sonrasi)
#include "animation/editor_ase_fx.c" // Aseprite yanindaki _baglari.json efektleri ve dizi (MqJ* sonrasi)
#include "code/editor_code.c" // 25.8 yazilimci: dosyalar, denetim, API, sablonlar, degerler
#include "../../tools/bot_core.c" // 25.8 test: botlar (koruma: testler de icerir)
#include "test/editor_bots.c" // 25.8 test: isci surecler, bulgular, isi, gerileme
#include "test/editor_issues.c" // Eksikler 13: Hata Merkezi, tests/issues.mag
#include "test/editor_intent.c" // Eksikler 13: test kurallari, tests/rules.mag
#include "test/editor_cover.c" // Eksikler 13: kapsama: neyin hic gorulmedigi
#include "test/editor_playtest.c" // 23.3b oyuncu test kayitlari (.magtest)
#include "cinema/editor_cinema.c" // Eksikler 8: ara sahne modeli
#include "story/editor_board.c" // 28.2: hikaye panosu (bolum, sahne, sahnenin baslangic hali)
#include "story/editor_report.c" // 28.2: onizleme raporu (gecilen dugum, karar, degisen deger)
#include "test/editor_world.c" // 28.7: dunya durumu ve neden
#include "shell/shell_ui.c"
#include "shell/shell_text.c"
#include "shell/preview.c"
#include "shell/shell_fields.c"
#include "shell/shell_dialog.c" // 27.5b: onay/ad penceresi, bildirim
#include "common/editor_export.c" // 28.8: yapay zeka icin paket (bulgu, sorun, nesne, varlik, an)
#include "level/level_screen.c"
#include "level/level_objects_screen.c"
#include "level/level_ease.c"
#include "level/level_inspector.c"
#include "level/level_creature_panel.c" // yaratik ve sablon ozellikleri (23 Aralik)
#include "level/level_menus.c" // 27.5c: seviye tuvali sag tik menusu
#include "animation/anim_screen.c"
#include "shell/shell_notes.c" // ekip notlari paneli (ust cubuk)
#include "shell/shell_backup.c" // yedekler penceresi (Eksikler 3)
#include "shell/shell_rows.c" // panel satir yardimcilari (AnRows)
#include "shell/shell_palette.c" // palet penceresi (28.4)
#include "shell/shell_cond.c" // kodsuz kosul satirlari (AnCond; 28.4)
#include "level/level_living_panel.c" // Eksikler 16: kosul, arena, yansima, bolge, oteki yuz, saldirilar ve evreler
#include "animation/anim_simple.c"
#include "animation/anim_studio.c" // 27.5f: animator studyosu (klipler, sahne, zaman seridi, ozellikler)
#include "animation/anim_frames.c" // 28.4: kare secimi ve islemleri, sogan zari, noktalar, katman pozlama
#include "animation/anim_cues.c" // Eksikler 5: karede ses/efekt, vurus izi, uzayan silah
#include "story/story_screen.c"
#include "story/story_inspect.c"
#include "story/story_books.c"
#include "story/story_board.c" // 28.2: hikaye panosu ekrani ve onizleme raporu sekmesi
#include "sound/sound_screen.c"
#include "level/level_rules_screen.c" // 25.11a (AnRows, StMix)
#include "level/level_database_screen.c" // 25.11c/d
#include "level/level_stats_screen.c"
#include "level/level_regions_screen.c" // Eksikler 6: Statlar ve Yetenekler sekmeleri
#include "level/level_awards_screen.c" // Eksikler 19: Basarimlar sekmesi
#include "level/level_ghost.c" // 28.7: yuruyen botlar, ulasilamayan yerler
#include "test/world_panel.c" // 28.7: dunya durumu ve neden (Test ve Yazilimci)
#include "code/code_screen.c" // 25.8 yazilimci ekrani
#include "code/code_map.c" // 27.5g kod haritasi: oyunda tikla, koduna git (disaridaki editor)
#include "test/test_screen.c" // 25.8 test ekrani
#include "ui/ui_screen.c" // 25.9 UI/UX ekrani
#include "ui/ui_tree.c" // 28.4 coklu secim, oge agaci, bilesen ve gezinme satirlari
#include "ui/ui_item_form.c" // Eksikler 9: secim, gosterge, izgara, sayfa, oyunun arayuz ayarlari
#include "cinema/cinema_screen.c" // Eksikler 8: Sinematik rolu
#include "shell/shell.c"
