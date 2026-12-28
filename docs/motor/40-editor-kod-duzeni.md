# 40 — Editör kod düzeni ve ortak geri al (25.1b)

> Bu ders teslim edildiği sürümün kapsamını anlatır.

## Klasörler

Editör hâlâ tek birim olarak derlenir. Kaynaklar role göre klasörlere ayrıldı.

| Klasör | Dosyalar |
|---|---|
| `src/editor/` | `editor_build.c` (editör girişi), `editor_runtime.h` (motor + platformsuz editör; testler bunu içerir), `editor_root.h`, `.clang-format` |
| `common/` | `editor_model.c` (oda belgesi, geçmiş, Oynat), `editor_links.c`, `editor_create.c`, `editor_content.c`, `editor_draft.c`, `editor_assets.c` (içerik belgesi), `editor_journal.c` (ortak geri al, içerik taslağı), `editor_notes.c`, `win32_editor.c` (klasik ana pencere), `win32_workspace.c` (çalışma alanlarının ortak parçası), `win32_workspace_window.c` (çizim, pencere işlemleri, denetimlerin kuruluşu, `EdUndoAction`) |
| `level/` | `editor_structure.c`, `editor_templates.c`, `win32_templates.c` |
| `animation/` | `editor_aseprite.c`, `editor_anim_files.c` (PNG okuma, `.animag` kaydı), `editor_charimport.c` (karakter ekle), `editor_anim_check.c` (kare denetimi, klip düzenleme), `editor_mannequin.c` (3B manken), `anim_screen.c` + `anim_simple.c` (rol ekranı), `win32_sheet.c`; iskelet/hareket/YZ 27.5e'de kaldırıldı |
| `story/` | `editor_dialogue.c`, `editor_scene.c`, `win32_dialogue.c`, `win32_book.c`, `win32_scene.c`, `win32_storyboard.c` |
| `ui/` | `editor_fonts.c` (font ve dil), `editor_screens.c`, `win32_font.c`, `win32_screen.c` |
| `code/` | `editor_dll.c`, `win32_metrics.c` |
| `shell/` | `shell_ui.c`, `shell.c`, `win32_shell.c` |

Dosyaların görevleri:

- `editor_*.c` dosyaları platformsuzdur: `editor_runtime.h` içerir.
- `win32_*.c` dosyaları arayüzdür: `common/win32_editor.c` içerir.

Eski `win32_workspaces.c` (151 KB) konu konu ardışık parçalara bölündü. İçerme sırası önemlidir:

1. Ortak parça en önce gelir.
2. Rol parçaları ortadadır.
3. `win32_workspace_window.c` en sondadır, çünkü hepsini kullanır.

Bir parçayı başka yere taşırsan derleyici bildirim sırasını denetler. `/W4 /WX` altında bildirilmemiş fonksiyon (C4013) hatadır.

Klasik ana pencere (`win32_editor.c`) tek dosya kaldı. Rol ekranları 25.3–25.9'da doldukça onun yerini alacak.

## Biçim

Editör kodu `src/editor/.clang-format` ile biçimlenir: 4 boşluk, 130 sütun, ayraç aynı satırda.

clang-format şunları değiştirmez:

- içerme sırası (`SortIncludes: Never`);
- yorumlar (`ReflowComments: false`);
- metin sabitleri (`BreakStringLiterals: false`);
- satır sonu (`LineEnding: DeriveLF`).

25.1b'de bütün editör kodu bir kez biçimlendi. Doğrulama: her dosyada metin sabitleri dışındaki bütün boşluklar silindi ve biçimden önceki hâliyle karşılaştırıldı. 38 dosyanın hepsi aynı çıktı; yalnız boşluk değişti. Yeni editör kodu da bu biçimde yazılır.

## Ortak geri al (`common/editor_journal.c`)

Geri al zincirinde üç kaynak vardır:

| Kaynak | Geçmiş | Sıra |
|---|---|---|
| Oda belgesi | `ed.history` (bellekte) | `ed.history_seq[]` |
| İçerik belgesi | `ex.history` (bellekte) | `ex.history_seq[]` |
| Dosya günlüğü | `ed_journal.undo/redo` (eski ve yeni dosya baytları) | adımın `seq` değeri |

Sıra nasıl işler:

- Her adım `ed_undo_seq` sayacından bir sıra alır. `EdCommitAll` ve `ExCommit` sırayı yazar.
- `EdUndoAll(false)` en büyük sıradaki adımı geri alır.
- `EdUndoAll(true)` geri alınmış adımların en küçük sıralısını yineler.
- `EdUndoNext` sıradaki adımın kaynağını döndürür.

Dosya günlüğü:

- **`EdJournalTouch(yol)`:** Dosya değişmeden hemen önce çağrılır. Dosyanın o anki hâlini adıma ekler. Bir adımda aynı dosya yalnız bir kez saklanır, yani ilk hâli.
- **Kancalar:** `EdWriteText`, `EdRegisterContent` (yeni dosya), `EdRenameContentFile` (iki uç), `EdDeleteContent`, `EdReimportImage`, Aseprite/pişirme PNG'leri, font kopyası.
- **Proje dışı:** Proje kökü (`mag_editor_root`) dışındaki yollar günlüğe girmez. Örnek: `build/`, taslaklar, geçici dosyalar.
- **Günlüğe girmeyenler:** Oda ve içerik belgesinin kendi Kaydet'i (`EdSave`, `ExSave`). Onların bellekteki geçmişi var.
- **`EdJournalBreak()`:** Yeni adım başlatır. İleti döngüsü bunu her iletide çağırır; böylece bir kullanıcı eylemi tek adım olur. Testler de adımları bununla ayırır.
- **Yeni adım açılınca:** Bütün yinele zincirleri (oda, içerik, dosya) biter. Oda ya da içerik adımı da dosya yinelemesini siler (`EdJournalDropRedo`).
- **`EdJournalApply(redo)`:** Bir adımı geri alır ya da yineler.
  1. Dosyaların şimdiki hâlini ters yöne saklar.
  2. Hedef hâli yazar: geçici dosya + `MoveFileExW`. Önceden olmayan dosya silinir.
  3. Adım `project.mag`'e ya da açık odaya dokunduysa `EdReopenProject` çağrılır. Dokunmadıysa yalnız önbellekler sıfırlanır, böylece oda geçmişi korunur.
  4. Açık içerik belgesi kaydedilmişse dosyadan yeniden açılır.
  5. Etkilenen oda ya da içerik kaydedilmemişse adım reddedilir.
- **Sınırlar:**
  - en çok 100 adım;
  - toplam 64 MiB (en eski adımlar düşer);
  - tek dosya 16 MiB. Daha büyük dosyaya dokunan adım geri alınamaz.
- **Proje kökü değişince** günlük boşalır.

Win32 tarafı (`EdUndoAction`, `win32_workspace_window.c`):

1. Araç çubuğundaki Geri al/Yinele, Ctrl+Z/Ctrl+Y ve çalışma alanının araç çubuğu aynı işlevi çağırır.
2. Sonra görünen alan yenilenir.
3. Durum satırına `ed_journal.last` yazılır.

## İçerik taslağı

`ExWriteDraft`, `ExDraftExists`, `ExRecoverDraft` ve `ExDeleteDraft` oda taslağıyla aynı biçimi kullanır: `MAG_DRAFT 1 <kaydedilmiş metnin özeti>` satırı ve ardından metin. Dosya `build/editor-drafts/` altına yazılır.

| Ne zaman | Ne olur |
|---|---|
| İki saniyelik zamanlayıcı | Taslak yazılır (`win32_editor.c`) |
| `ExSave` | Taslak silinir |
| Kapatırken "Hayır" | Taslak silinir |
| İçerik açılırken (`ExWorkspaceOpen` → `ExOfferDraft`) | Kurtarma sorulur |

Test: `tests/journal_tests.c`.
