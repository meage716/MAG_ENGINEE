# 35 — Editör belgesi ve işlem geçmişi

> Bu ders teslim edildiği sürümün kapsamını anlatır.

`src/editor/editor_runtime.h` aynı motoru editörün ayrı giriş noktasıyla birleştirir.
`common/editor_model.c` belge, doğrulama, geçmiş ve kaydı (ortak geri al: `common/editor_journal.c`, [Ders 40](40-editor-kod-duzeni.md)); `win32_editor.c` Win32 kontrolleri,
seçim, sürükleme ve çizim alanını yönetir. Roller ayrı süreçler değildir.
Oyun API kataloğuna editör fonksiyonları eklenmedi: bunlar özel uygulama işlemleridir.

## Model fonksiyonları

- `EdOpenProject(manifest)`: UTF-16 tam/bağıl manifest yolunu ayrıştırır. Başarılıysa
  kaynak kökünü kurar; görsel/ses/animasyon önbelleğini sıfırlar. bool döndürür.
- `EdOpenRoom(asset)`: manifest sıra numarasındaki odayı okur; doc/saved/history kurar.
- `EdCommit(next)`: aday MagLayout doğrulanır; yalnız başarılıysa tek geçmiş girdisi olur.
  Nesne sınırı/adı/görsel türü ve başlangıç çarpışması burada kontrol edilir.
- `EdMove(index,x,y)`, `EdAdd(duplicate)`, `EdDelete()`: aday kopya üretip ortak Commit'e gider.
- `EdUndo()` / `EdRedo()`: belge kopyasına geçer. Yeni işlem eski ileri dalını keser.
- `EdSave()`: kaynak metni açılıştaki metinle karşılaştırır, geçici dosyayı yazar ve
  flush eder; tekrar karşılaştırıp MoveFileEx ile yerine geçirir. Hata bool false ve
  `ed.error` ile taşınır. İki kontrol arasındaki dış yazara karşı ağ kilidi/CAS değildir.
- `EdPlay(width,height)`: belgenin kopyasıyla gerçek Engine_Start/Step başlatır.
  `EdStop()` yalnız önizlemeyi durdurur. Belge oyun snapshot bölgelerinin dışındadır.
- `EdRefreshLinks()`: kayıtlı kaynak grafiğini önbellekler; etkin odanın güncel görsel
  bağlantılarını üzerine işler. Proje/oda açma ve kaydetme tam grafiği yeniler.

Örnek: `EdMove(0,340,320); EdUndo();` ilk nesneyi taşır ve geri alır.
Çalışan karşılığı `tests/editor_tests.c` içindedir. Yanlış adayın belgeyi değiştirmediği,
çakışmada diskin korunması ve önizlemenin belgeyi değiştirmemesi de sınanır.

## Maliyet ve sınırlar

Geçmiş pointer değil tam MagLayout kopyaları tutar: 65 × sizeof(MagLayout).
Bir commit O(n²) isim doğrulaması ve sabit boyutlu kopyadır; n<=64. Kapasitede en eski
kopya kaydırılır. Daha karmaşık delta sistemi ölçüm sonrası düşünülebilir.
Nesne seçimi O(n), çizim sıralaması O(n²), bağlantı grafiği en fazla128×128'dir.
Sürükleme sırasında belge mutasyonu yapılmaz; bırakmada tek commit oluşur.

MAG_EDITOR kaynak kökü sadece editör derlemesinde etkinleşir; normal oyun yükleyicileri
exe/data davranışını korur. Oyuncu başlangıcı ve çizim varsayılan ölçülerdedir. Sahne
önizlemesi oyun betiklerini çalıştıran proje önizlemesi değildir. Zaman çizgisi ve özel
ayar profillerinin editöre bağlanması sonraki iş paketidir.

Arayüz Unicode Win32 metin kontrolleri ve mevcut yazılım çizicisini kullanır. Önizleme
60 Hz sabit adım biriktirir; tek timer gecikmesinde en fazla0.1 saniye işler. Odak dışındaki
süre eklenmez. Pencere yeniden boyutlanınca önizleme durur.

`--check` gerçek pencere kontrollerini oluşturur, Ekle/Geri al komutlarını gönderir ve
pencereyi ekran dışında çizerek BMP alır. Bu kontrol uzun süreli elle kullanım testi değildir.
