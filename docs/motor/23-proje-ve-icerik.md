# 23 — Kimlik çözümleme ve ortak içerik doğrulaması

[Kullanıcı dersi](../kullanici/README.md), dosya biçimlerini ve kullanım
örneklerini içerir. Bu aşama runtime registry, veri bağlantıları, tanım/durum
ayrımı ve geliştirme aracını birlikte getirir.

## 1. Sınırlar ve yaşam döngüsü

`core/content.h` içerik türlerini ve `MagContentPath` çözümleyicisini tanımlar.
`core/project.c` en fazla 128 adet `MagContent` kaydını saklar: 64 bayt kimlik,
256 bayt yol ve tür. Proje tablosu yaklaşık 41 KiB'dir. Yükleme sırasında ayrıca
geçici tablo ve 32 KiB metin tamponu kullanılır; yeni heap tahsisi yapılmaz.

Kimlik açıkça atanmış, büyük/küçük harfe duyarlı ASCII metindir. Arama doğrusal,
en fazla 128 karşılaştırmadır; içerik yükleme sınırında kullanılır. Dosya taşımak
kimliği değiştirmez. Tablo sırası ve çözülen dizi indeksi kalıcı kimlik değildir.
İçerik sürüm göçü, otomatik GUID yönetimi veya dosya yeniden adlandırma aracı yoktur.

`Project` aday tabloyu doğruladıktan sonra tek atamayla yayınlar. Oyuncu/oda
kurulduktan sonra proje değiştirmeyi reddeder. Tablo paket durum sıfırlamasında
silinmez; `Start` içinde Project tekrar çağrılarak mevcut içerik oturumundan kurulur.
Bu, eski doğrudan dosya kullanan örneklerin de kayıtlı bağımlılıkları çözmesini sağlar.
Başarısız yüklemede önceki tablo korunur; örnek oyun `Error()` ile ilerlemeyi
durdurur. Çözülen yol işaretçisini sonraki Project yüklemesi boyunca saklama.

## 2. Yükleyici entegrasyonu

Oda/eşya/animasyon/ayar yükleyicileri, sınırlarında beklenen türle kimliği çözer.
Resim yükleyicisi aynı işlemi görüntü türüyle yapar; böylece sprite, icon ve sheet
aynı yoldan geçer. Ayar zincirinde her üst profil çözülür; döngü kontrolü gerçek
dosya yolu üzerinde mevcut sekiz seviye kuralını kullanır.

`@` ile başlamayan yollar eski davranışını korur. Bu uyumluluk yolu statik
kontrol raporunda uyarılır; dosya da listede bulunmalıdır. Yeni proje verilerinde
tüm bağımlılıklar kimlik kullanır. Çözümleyici dosya varlığını kontrol etmez;
okuma ve semantik hata ilgili yükleyicinin sorumluluğundadır.

Animasyonun resim boyutu ve klip sınırı kontrolü `MagCheckAnimImage` yardımcısına
ayrıldı. Oyun ve araç aynı kontrolü çağırır; kopya doğrulama kuralı üretilmez.
Başlık/alan çözümleyicileri de doğrudan motorun mevcut saf okuyucularıdır.

## 3. Tanım, davranış ve durum

Eşya adı/görseli/grubu/açıklaması `MagItem` tanımında, sahip olunan adetler ayrı
`mag_item_amounts` dizisindedir. `ItemData` tanımı değiştirirken miktara dokunmaz.
Tanımların C setter'ları uyumluluk için kalır; kullanıcı bunları çağırırsa tanım
çalışma sırasında değişebilir. Bu paket bütün tanımların salt okunur olduğunu iddia etmez.

Animasyonda ortak `MagAnimSet` ile karaktere ait `MagAnimPose` ayrımı korunur.
Oda yerleşimi geçici tanımdan dünya nesnelerine kurulur. Oyunun ilerleme bayrakları
ve sayaçları `game_state.c`, davranış ve callback bağlantıları `main_game.c`
içindedir. Arena geometrisi de artık oda dosyasından yüklenir; düşman oluşturma
ve kapı hedefleri davranış olarak C'de kalır.

Bu sınırlar kayıt/dil/editör için hazırlıktır; dünyanın bütün değişkenlerinin tek
seri hale getirilebilir yapıda toplandığı veya kayıt dosyası sözleşmesi olduğu
anlamına gelmez. Bunlar simülasyon ayrımından sonra ele alınacaktır.

## 4. Kontrol aracı ve etki grafiği

`tools/project_check.c`, aynı tek çeviri birimi düzeniyle motor okuyucularını
derler. `tools/project_validation.c` yalnız araç ve testlere dahildir; oyun
exe'sine rapor veya bağımlılık matrisi eklenmez.

Araç `data/project.mag` dosyasını kendi exe konumuna göre açar. Exe bu nedenle
proje kökünde üretilir. Önce PNG'leri tek tek çözer, boyutlarını tutar ve piksel
belleğini bırakır; bütün proje resimlerini oyun önbelleğine yığmaz. Sonra her
kayıtlı metni kendi format kapasitesine göre okur. Bir dosyanın ilk sözdizimi
hatasından sonra diğer dosyaya geçer; bağımsız sorunları raporda biriktirir.

Gerçek `sprite/icon/sheet/extends` alanları 128×128 bool bağımlılık matrisine
kenar ekler. `--uses` ters yönde sabit noktaya kadar işaret yayar. Dolaylı
bağımlılar da bulunur, döngüde sonsuza girmez. Matris yaklaşık 16 KiB, arama
yalnız komut çalışınca yapılır. Eksik/yanlış türde bağlantı kenar oluşturmaz;
hatalı projede etki raporu kısmi olabilir.

Sınırlar açıkça raporlanır: C callback çözümleme, kapı erişilebilirliği, özel
ölçekli oda başlangıcı ve kayıt dışı dosyalar kontrol kapsamı dışındadır.
Metin/animasyon/resim oturum kapasitelerini aşan kayıt sayısı uyarılır; kayıtlı
olmak aynı anda yüklenmiş olmak değildir. Mevcut sınırlar 32 metin (manifest
dahil), 8 animasyon seti, 32 resim ve 64 MiB çözülmüş resim önbelleğidir.

## 5. Derleme ve testler

Normal derleme önce kontrol exe'sini `/W4 /WX` ile üretir ve kaynak veriyi
kontrol eder. Hatalı proje veri kopyalama ve oyun testlerine geçemez. `--check-only`
aynı işi oyun derlemeden çalıştırır; `build/project_report.txt` tam rapordur.

`project_tests.c` kimlik ve yol çakışmasını, sınırları, tür güvenliğini, aynı
kimliğin yeni yola eşlenmesini, hatalı manifestte tablonun korunmasını ve çağrı
zamanını denetler. Gerçek proje üzerinde bağlantıları ve etki sorgusunu doğrular.
Geçici dosyalarla eksik içerik, yanlış tür, ayar döngüsü ve resim dışına taşan
animasyon klibi üretilir. Bir raporda birden fazla hata toplandığı kontrol edilir.

Mevcut motor testleri, kimlikli ortak verileri okuyabilmek için test girişinde
projeyi yükler. Oyun örneği testleri doğrudan yeni `Start` akışını çalıştırır;
oda geçişi, ölçek, envanter, dövüş ve zaman provası davranışı birlikte korunur.
