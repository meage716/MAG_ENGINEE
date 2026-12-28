# 16 — Sınırlı giriş günlüğü ve yeniden yürütme

`Engine_TimeFrame` platform ile mevcut `GameUpdateAndRender` arasındaki isteğe
bağlı geliştirme katmanıdır. Mevcut paket işlevleri ve doğrudan test arayüzü
korunur. Start içindeki `TimeTools(true)` katmanı açar. İlk kurulum sessiz giriş
ve sıfır dt ile yapılır; bu, zaman cetvelinin sıfır anıdır.

## Güncelleme yolu

Canlı sürede double birikici 1/60 adımlar çıkarır. `MagTimeMerge`, simülasyon
adımı henüz gelmemişse basma/bırakma kenarlarını korur; ilk fare basışının
koordinatını da korur. Bir adım işlendiğinde kenarlar temizlenir, basılı tuşlar
kalır. Geliştirme kısayolları oyun günlüğüne aktarılmaz.

Girdi günlüğü sabit 3600 kayıttır. Her kayıt gerçek GameInput ve sabit adım ile
aynı oyun girişini çağırır. Başlangıçtan yeniden yürütme, motoru ve Start ile
kullanıcı durumunu yeniden kurar. Bellek görüntüsü kopyalanmadığı için ham
işaretçileri seri hale getirmez; fakat Start'ın eksiksiz sıfırlaması zorunludur.

Kapasite aşımında oyun aynı sabit adımla ilerler, yeni kayıt yazılmaz. Ayrı
`mag_time_unrecorded` sayacı canlı sürenin kayıt dışındaki bölümünü tutar.
Kayıt sayısı ve cursor kapasiteyi aşmaz. Kayıt dışı ilerleme varken seek,
hedef cursor ile eşit olsa bile sıfırdan yeniden kurar; aksi halde 60. saniye
etiketi altında daha sonraki canlı durum gösterilirdi. Kayıt dışı devam,
seek ile bırakılır; bu sınır araç çubuğunda açıkça gösterilir.

`time_capacity_tests.c` gerçek 3600 adımı doldurur; 60 saniye sonrasında canlı
güncelleme/girdi, duraklat/adım, son kayıtlı ana dönüş, dallanma ve sıfırlamayı
iki derleme modunda kontrol eder.

Geri gitme hedefi daha erkense sıfır anı yeniden kurulur. Sonra sunum çağrısı
başına en fazla 30 eski giriş çalışır. F5 yeniden yürütmeyi durdurabilir; F8
tamamlanmış bir noktada gelecek kayıt sayısını kısaltır. İlk dallanma eski günlüğü
ikinci RAM yuvasında korur. [A/B uygulaması](19-ab-denemeleri.md).

Duraklama sırasında oyun çağrısı yapılmaz. Mevcut piksel alanı korunur, yalnız
alt araç çubuğu yeniden çizilir. Bu katman genel render/simülasyon ayrımı
değildir: yeniden yürütme sırasında mevcut çizim de çalışır. Yeniden çizimden
bağımsız simülasyon ve durum görüntüleri sonraki temel iyileştirmelerdir.

## İçerik sabitleme

`MagDataSession(true)` metin dosyalarını ad ve ilk okuma sonucuyla tutar; bozuk
ve eksik dosyanın sonucu da oturumda sabittir. Kapasite 16 dosya x 32 KiB'dir.
F9/R önbelleği temizler. PNG cache zaten süreç boyunca yaşar. Bu sınırlar
sürümler arası replay doğruluğu, farklı makine determinizmi veya dış etkileri
geri alma garantisi oluşturmaz. Oyun mantığı yalnız motor girdilerine bağlı
olmalıdır. Oturum sırasında TimeTools modunu değiştirmek desteklenmez.

## İçerik eklemesi

Yerleşim tanımında opsiyonel `sprite ad yol` kaydı var. Dosya ve başlangıç
doğrulandıktan sonra görseller yüklenir, tümü başarılıysa oda yayımlanır.
Görsel önbelleği hatalı bir denemede de büyüyebilir; atomiklik oda durumuyla
sınırlıdır. MagLayout artık prop başına 256 bayt yol taşır: geçici tanım yaklaşık
20 KiB, metinle birlikte yığın ihtiyacı yaklaşık 52 KiB'dir.

## Testler

Geri/ileri yürütmede kullanıcı sayaçları, bir kez basılan tuşlar, konum ve örnek
envanter durumu karşılaştırılır. Gerçek örneğin araç çubuğu haricindeki piksel
çıktısı aynı olmak zorundadır. Eksik sprite yükleme işleminde oda korunur;
diskten silinen geçici metin dosyası oturum önbelleğinden okunmaya devam eder.
Testler normal Debug/Release derlemesine otomatik katılır.

Gelecek animasyon veri uzantısı kullanıcı kararıyla `.animag` olarak ayrıldı.
Bu yalnız isim kararıdır; okuyucu ve animasyon zaman sözleşmesi henüz uygulanmadı.
