# Meraklısına: motorun iç işleyişi

> **Aşama 15 notu:** Eski bölümlerde geçen bazı fonksiyonlar artık iç adlarla durur ve yalnız motor, testler ve araçlar kullanır: `Room/InRoom/Door(fonksiyon)` → `MagRoomFn/MagInRoomFn/MagDoorFn`, `RoomLayout` → `MagRoomLayout`, `Flag/SetFlag/Value/SetValue/AddValue` → `Mag*`, `TakeItem/HasItem` → `Mag*`, `UITitle/UIStatus` → `Mag*`, `Remember/SaveObject/SaveJob/SaveAction` → `Mag*`. Oyun kodundaki karşılıkları: [API v2 geçiş tablosu](../API_V2_GECIS.md). Yeni yapı: [39](39-olaylar-ve-veri-odalari.md).

## Kodu ilk kez okuyan için harita (27.1)

Motor iki birleşme dosyasıyla tek derleme birimidir: `core/packages.c` (hazır paketler) ve onu izleyen `core/game_api.c` (giriş noktaları, betik, anlatı, ekranlar, çizici). Bir dosyanın neyi gördüğü, bu iki dosyadaki `#include` sırasından okunur. Her `.c` dosyasının ilk satırları ne tuttuğunu ve kimin çağırdığını söyler.

| Ne arıyorsun | Nereden başla |
|---|---|
| Bir karenin akışı | `core/game_api.c`: `Engine_Step` (simülasyon), `Engine_Draw` (çizim) |
| Oyun fonksiyonlarının listesi | `api/catalog.inc` (tek kaynak); başlıklar `mag.h`, `mag_advanced.h`, `mag_tools.h` |
| Oyun dili | `language/language.c` (derleyici + VM), `core/script.c` (motor bağları), `api/script_bindings.inc` |
| Oda verisi, olaylar, şablonlar | `core/v2.c` (olaylar, bağlama), `core/room_records.c` (oda dosyasının kayıtları; yeni kayıt sözcüğü `MagRoomExtraRecord`), `core/templates.c`, `core/room_text.c` (öteki yüz); oda kurulumu `core/rooms.c`, kamera `core/camera.c` |
| Hareket ve çarpışma | `core/exploration.c`, `core/walls.c`, `core/tilemap.c`, `core/obstacles.c` (alçak engel, çukur, kırılan), `core/physics.c` |
| Dövüş, stat, yetenek, boss | `core/combat.c`, `core/stats.c`, `core/boss.c`, `core/spots.c` (efekt, kare sesi) |
| Bölge, koşullu nesne, ayna | `core/regions.c`, `core/mirror.c` |
| Konuşma ve görev | `core/narrative.c` (çalışma anı, seçenek satırları), `core/narrative_data.c` (veri), `core/presentation.c` (sunum), `core/tale.c` (sayaç, defter, yer tutucular), `core/cinema.c` (ara sahne) |
| Ekranlar ve motor pencereleri | `core/screen_parse.c` (dosya), `core/screens.c` (değerler, eylemler, girdi), `core/screen_draw.c` (çizim), `core/ui.c` (motorun kendi pencereleri) |
| Oyun durumu, kayıt, geri sarma | `core/state_regions.inc` ve `disk_regions.inc` (durum listesi), `core/snapshot_codec.c`, `core/history_store.c`, `core/save_service.c`, `core/save_portable.c` (adlarla kayıt), `core/recovery.c` (kaza kurtarma) |
| Çizim | `core/draw_commands.c` (kare komut listesi), `core/metrics.c` (yazılım çizici), `platform/win32_d3d11.c` (ekran kartı) |
| Ses | `core/audio.c` (ses niyeti), `platform/win32_audio.c` (karıştırıcı) |
| Pencere ve girdi | `platform/win32_main.c`, `core/input.c` |

**Durum kuralı:** oyunun gidişini etkileyen her değişken `state_regions.inc`'te, kayda girecekse `disk_regions.inc`'te listelenir; girmeyecekse gerekçesiyle `disk_excluded.inc`'e yazılır. `tests/state_audit_tests.c` bunu denetler.

**Kapasite (27.3):** `core/capacity.h`. Kapasite `Project()` içinde içerikten hesaplanır (`MagCapacityAuto`, project.c) ve bir çalışma boyunca sabittir. Tutamaç = nesil × `MAG_HANDLE_STRIDE` + yuva (world_objects.c); nesil yuva başınadır ve durum değildir. Kayıt şeması dizilerde öge boyuna bakar, kapasiteye bakmaz: küçük kapasiteyle alınan anlık görüntü büyük kapasitede açılır (`MagParseSnapshot`, `MagCandidate.grown`). Anlık görüntü biçimi 4: görsel ve animasyon adları başlıktan sonra değişken tablodadır.

**Biçim:** `python tools/format.py` motoru, platform katmanını ve araçları depo kökündeki `.clang-format` ile biçimler; yalnız boşluğun değiştiğini token dizisiyle kanıtlar. `--check` dosya değiştirmeden bakar, `--long` 200 karakterden uzun satırları sayar.


Bu bölüm oyun yazmak için zorunlu değildir. Normal kullanım [kullanıcı kitabındadır](../kullanici/README.md).

1. [Kısa C arayüzü nasıl çalışıyor?](01-kisa-arayuz.md): `Game()` bağlantısı, kare verisinin ömrü, çizim ve maliyetler.
2. [Saat çekirdeğinin kodu](02-saat-cekirdegi.md): veri modeli, doğrulama ve atama yordamları.
3. [Oyun yardımcıları](03-oyun-yardimcilari.md): yön, sınırlandırma, çarpışma, piksel yazısı ve küçük oyun testleri.
4. [Girdi ve etkileşim](04-girdi-ve-etkilesim.md): olay bayrakları, Windows odağı, fare dönüşümü ve düğmeler.

Her yeni paket burada uygulama gerekçesi, kodun açıklaması, maliyet, sınırlar ve testlerle anlatılır. Kullanıcı kitabı ise yalnız gerekli sözleşmeyi ve kısa oyun kullanımını içerir. Fonksiyonların kullanıcı tarafındaki ve iç uygulamadaki anlamı aynı kalmalıdır.

5. [Hazır paketler ve yaşam döngüsü](05-hazir-paketler.md): Start, kalıcı ayarlar, hareket, kısa çizim ve testler. Güncel giriş budur; önceki bölümler ayrıntılı araçları açıklar.

6. [2.5D oda ve etkileşim](06-oda-ve-etkilesim.md): ayak çarpışması, derinlik sırası, E ve hazır konuşma. Güncel hareket modu budur.

7. [PNG ve animasyonun iç işleyişi](07-gorseller-ve-animasyon.md)

8. [Kamera ve oda yaşam döngüsü](08-kamera-ve-odalar.md)

9. [Duvar/kapı, fade ve ölçeğin uygulanması](09-duvarlar-gecis-ve-olcek.md)

- [Surumlu yerlesim yukleyicisi](15-oda-verisi.md)

- [Girdi gunlugu ve zaman provasi](16-zaman-provasi.md)

- [Animag tanimlari ve karakter oynaticilari](17-animag.md)

- [Etkin pencere ve geri bildirim](18-vurus-hissi.md)

- [Iki giris gunlugu ve adim isaretleri](19-ab-denemeleri.md)

- [Ayar semasi ve atomik profil yukleme](20-ayar-profilleri.md)

- [Esya tanimi ve adet ayrimi](21-esya-dosyalari.md)

- [Motorun yonettigi oyun durumu](22-oyun-durumu.md)

- [Kimlik cozumleme, ortak dogrulama ve etki grafigi](23-proje-ve-icerik.md)

- [Simulasyon/cizim siniri ve prova karsilastirmasi](24-simulasyon-ve-cizim.md)

- [Ortak nesne yaşam döngüsü](25-dunya-ve-nesneler.md)

- [Tamsayı saat ve kararlı iş dağıtımı](26-zaman-ve-olaylar.md)

- [Tam durum, disk geçmişi ve işlemsel yükleme](27-kayit-ve-tekrar.md)

- [Dal tablosu, koruma ve v3 arşiv](28-cok-dalli-gecmis.md)

- [Tek katalog ve üretilen sözleşmeler](29-fonksiyon-katalogu.md)

- [Derleyici, VM ve işlemsel bağlantı](30-derleyici-ve-vm.md)

- [31 — Anlatı işlemleri ve prova](31-anlati-islemleri-ve-prova.md)

- [32 — Animasyon olayları ve sesin motor tarafı](32-animasyon-olaylari-ve-ses.md)

- [33 — UI yerleşimi ve girdi sınırı](33-ui-yerlesimi-ve-girdi.md)

- [34 — Oynanış sözleşmeleri ve bütçeli yol bulma](34-oynanis-davranis-ve-yol-bulma.md)

35. [Editör belgesi ve işlemler](35-editor-belgesi-ve-islemler.md).

36. [İçerik belgeleri ve rol araçları](36-editor-icerik-ve-rol-araclari.md).

37. [Tek hata kanalı](37-hata-kanali.md).

38. [Özellik modeli](38-ozellik-modeli.md).

39. [Olaylar, veri odaları ve kararlı tutamaç](39-olaylar-ve-veri-odalari.md).

40. [Editör kod düzeni (rol klasörleri, biçim) ve ortak geri al](40-editor-kod-duzeni.md).
