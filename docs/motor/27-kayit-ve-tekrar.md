# 27 — Tam durum şeması, disk günlüğü ve işlemsel yükleme

Güncel dal/arşiv uzantısı: [Ders 28](28-cok-dalli-gecmis.md). Snapshot v2 kalır;
arşiv v3 artık çoklu dal tablosunu da taşır.

## Sorumluluklar

- `persistence.c`: RAM snapshot/checkpoint ve eski v1 replay uyumluluğu.
- `snapshot_codec.c`: etiketli disk şeması, callback/link çözümü, sürüm dönüşümü, doğrulama ve commit.
- `disk_regions.inc`: diske giren bütün değişebilir motor bölgeleri.
- `disk_floats.inc`: bu bölgelerdeki tekil float değerlerinin doğrulama listesi.
- `history_store.c`: eklemeli geçici disk günlüğü, kontrol noktaları ve A/B ebeveyn bağlantıları.
- `save_service.c`: arka plan dosya işi, kademeli yükleme/seek ve hata paketi.

Motor tek translation unit kullanmayı sürdürür. `time_tools.c` bu modülleri
paketlerden sonra içerir; bildirimler game_api.c başındadır.

## Ne kaydediliyor?

Oyuncu/dünya, nesne durumları, kapılar ve bekleyen oda geçişi, kamera, bütün
mevcut dövüş/animasyon oynatma alanları, çizim komutları, UI, envanter, mini
oyunlar, bayrak/değerler, hikâye/oyun/görsel saatleri, RNG ve iş kuyruğu diske girer.
Remember bloğu sona eklenir. `mag_restart`, karedeki geçici işaretçiler ve çizim
hedefi taşınmaz; commit bunları güvenli başlangıca getirir. Nesne ve iş seri
sayaçları geriye alınmaz. Görsel pikselleri, içerik önbelleği ve proje tanımları
kaynak dosyalarından sağlanır; RAM adresleri disk formatına konmaz.

Yeni değişebilir global ekleyen geliştirici state_regions.inc (RAM) ve
disk_regions.inc (disk) kapsamını birlikte değerlendirmelidir. Yeni float alanı
varsa disk_floats.inc de güncellenir; yapı alanlarına açık doğrulama eklenir.
Şema boyutlarının aynı kalması yapı içi alan değişiminin uyumlu olduğunu kanıtlamaz:
yapı düzeni değişirse MagDiskSchema sürüm tohumunu artır. Bunu atlamak uyum hatasıdır.

## Biçim ve kararlı bağlantılar

`.magsave`; arşiv başlığı, tam snapshot, girdi günlüğü ve son FNV özeti içerir.
V3 arşiv başlığında çoklu dal tablosu da vardır; v2 dosyalar okunmaya devam eder.
Snapshot başlığı kimlik, şema/content özeti, boyut, çözünürlük, kullanıcı sürümü,
kaynak adları ve kendi checksum'ını taşır. Her bölge isim özeti + bayt boyutuyla
etiketlenir; yükleyici bilinen sırayı ve boyutu doğrular. Bölgeler 8 bayt hizalanır.

Bu **Windows x64 yerel ikili şemasıdır**: enum/bool/yapı yerleşimi ve ABI korunur.
Platformlar arası standart serileştirme değildir. Şema ve içerik aynıysa exe'nin
hash'i önemli değildir; Debug'dan Release'e ve yeni sürece geçiş test edilir.
Bilinmeyen motor şeması reddedilir. FNV veri bozulmasını fark etmek içindir,
kriptografik imza veya güvenilmeyen kod çalıştırma sınırı değildir.

Oda ve iş fonksiyonları SaveAction adının 64 bit özetiyle taşınır. Yükleyici
bunu yalnız önceden kayıtlı fonksiyonlara çözer; bilinmeyen isim hata verir.
SaveFunction makrosu fonksiyon adını kullanır. 128 callback, 256 kullanıcı linki
ve 16 kullanıcı sürüm dönüştürücüsü mevcut sabit kapasitelerdir.

Görsel indeksleri dosya adlarından, animasyon setleri `.animag` adlarından yeniden
çözülür. Envanter enumları oyun şemasının parçasıdır; sırasını değiştirmenin bedava
uyumlu olduğunu varsayma. Kullanıcı nesne/iş alanları adres değil Remember bloğu
içindeki offset olarak bildirilir. Commit bütün canlı nesne ve işlere yeni süreç
kimliği ayırır; kayıtlı kullanıcı alanları ile layout bağlantılarını eşzamanlı
çevirir. Eski snapshot'ta bulunmayan bağlantılar -1 olur.

## İşlem akışı ve geri alma

1. Save/Load isteği kare sonunda kabul edilir; aynı anda tek işlem yürür.
2. Worker 64 KiB parçalarla dosya okur/yazar ve checksum kontrol eder. Motorun
   oynanış durumunu değiştirmez. Yazma fflush + FlushFileBuffers sonrası
   MoveFileExW ile eski dosyanın yerine geçer.
3. Ana iş parçacığı başlık, bölge sınırları, metin sonları, bool/enum/float
   değerleri, callback ve kaynak bağlantılarını kontrol eder.
4. Günlük indeksleme kare başına en fazla 512 kayıt ve yaklaşık 256 KiB okuma
   bütçesiyle ilerler (tek kontrol noktası bu byte bütçesini aşabilir).
   Kaynak hazırlama kare başına bir görsel veya animasyon setidir.
5. RAM yedeği tutulur. Tüm gerekli kaynaklar hazır ve aday geçerliyse alanlar
   commit edilir; bu son kopyalama bölümünde başarısız olabilecek işlem yoktur.
6. Hata halinde yeni kaynaklar temizlenir ve eski RAM durumu korunur/geri alınır.
   ReplaySwap sırasında hata olursa seçili dal da geri döner.

Simülasyon işlem boyunca bekler; çizim ve pencere mesajları sürer. Seek sırasında
aday checkpoint üzerinde kademeli yürütme yapılır; ekranda ara yükleme durumu
görülebilir. Hata olursa işlem öncesi durum geri gelir. Bu bir hard realtime
zaman garantisi değildir: PNG çözme ve kullanıcı callback maliyetleri ayrıca ölçülmelidir.
Motor fonksiyonlarını başka thread'den çağırma. Engine_Start işlem sürerken reddedilir.

## Uzun geçmiş ve dallar

Her adım kaydı parent node, depth, girdi ve davranış izi taşır. Yaklaşık 600 adımda
bir tam snapshot bulunur. Append-only temp dosyasına yazılır; RAM yalnız indeks ve
mevcut çalışma verisini tutar. Normal kapanışta temp dosyası silinir; kalıcı kayıt
ancak SaveGame/BugReport ile oluşur. Ani süreç sonlanmasında temp artığı kalabilir.
Disk alanı tükenirse açık hata verilir; yeni tam durum kaydı hâlâ denenebilir.

Her dal ayrı head düğümünü gösterir; ortak önek kopyalanmaz. Fork o anın tam durumunu aynı
adım numarasında yeni bir checkpoint olarak sabitler. Canlı dal sonunda SaveGame
de aynı sabitlemeyi yapar. Böylece araçla yapılan değişiklikten sonra devam
eden girdi akışı önceki yanlış checkpoint'e dayanmaz. Geçmişin ortasındaki yeni
oynanış için açık Fork gerekir. Kaydedilmiş geleceğe rastgele yeni girdi eklenmez.

ReplaySeek hedefin atasındaki en yakın snapshot'ı açar ve en fazla 599 adımı
kare başına 30 adım bütçesiyle yürütür. İndekste hedefi bulma ebeveyn zinciri
uzunluğuyla orantılıdır; arama indeksi optimizasyonu ölçüm sonrasında yapılabilir.
Her yürütülen adım gerçek MagCaptureTrace / MagTraceDigest sonucuyla karşılaştırılır.
Bu gözlenen motor alanları kontrolüdür; bütün kullanıcı C alanlarının semantik
kanıtı değildir. RNG ve kararlı iş sırası tekrarın temelidir. Fizik float alanları
için farklı işlemciler arasında bit eşitliği garantisi yoktur.

RAM Checkpoint ayrıca günlük epoch, imleç/head/dal ve çalışma penceresini tutar.
Yeni oturum/disk yüklemesi epoch değiştirir; önceki checkpoint reddedilir.
Başarısız yükleme epoch değiştirmez. Eski 60 saniyelik detay paneli ayrı tutulur;
uzun geçmiş arama ve kayıt için sınır oluşturmaz.

## Göç

RememberVersion sürüm veya byte boyutu farklıysa kayıtlı Migration(from)
çağrılır. Çıkış belleği sıfırlanır ve mevcut kullanıcı blok boyutundadır.
Dönüşüm başarısızsa commit yapılmaz. Converter motoru değiştirmeyen saf fonksiyon
olmalıdır. Callback isimleri ayrıca çözülür. Otomatik C alan keşfi, otomatik motor
şeması göçü veya otomatik data dönüşümü yoktur; desteklenen yollar açıkça bildirilir.
Davranış değişmişse doğrudan snapshot açılabilir, eski replay devamı ise iz farkıyla
reddedilebilir. Bunlar birbirinden farklı uyum sözleşmeleridir.

## Ek özellik ve doğrulama

BugReport en yakın kontrol noktası ile hata anı arasındaki en fazla yaklaşık
10 saniyelik kuyruğu ayrı arşive çıkarır. Düğümleri küçük arşiv içinde yeniden
numaralar; tam son durum sayesinde alıcı doğrudan hata anını açar.

Yeni snapshot_tests; 70 saniye, yeni süreç, Debug→Release, canlı kimlikler,
zamanlı callback, A/B, dialog/mini, bozuk dosya ve kullanıcı sürüm göçünü sınar.
save_demo_tests gerçek örnekte sprite/animasyon, oda fade'i, dövüş ve mini oyun
alanlarını probe hash'iyle karşılaştırır. save_lesson_tests dersin gerçek kaynak
dosyasını çalıştırır. Eski persistence_tests v1 import/export hata yollarını korur.

Örnek snapshot: 208024 bayt. Kullanıcı bloğu en fazla 64 KiB, snapshot üst sınırı
2 MiB. Geçmiş dosya boyutu için 60 saniye gibi yapay bir süre sınırı yoktur;
her düğüm için RAM indeks maliyeti ve disk kapasitesi vardır. RAM rollback yaklaşık
6,6 MiB'dir. Kaynak cache sınırları (32 görsel/64 MiB, 8 animasyon seti) korunur.
