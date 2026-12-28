# 21 — Eşya tanımını oyun durumundan ayırmak

Kullanıcı arayüzü [eşya dosyaları dersinde](../kullanici/README.md).
`inventory.c` enum kimlikleri ve adetleri; yeni `item_data.c` sürümlü dosya okuyucusunu
tutar. Mevcut derleme düzeninde ikisi `packages.c` içinden birleştirilir.

## Doğrulama ve tek seferde uygulama

`MagItemData`, geçici bir `MagItem` ve resim yolunu taşır. `MagParseItem` satırları
ayırır; yorumları/kenar boşluklarını temizler. Başlık zorunludur. Bit kümesiyle
tekrar eden alanlar reddedilir. Alan değeri satırın devamıdır; ad ve açıklamada
boşluk bulunabilir. Üst profil veya baştaki tanımı devralma bu dosya biçiminde yoktur.

`MagItemName`, mevcut `ItemName` doğrulamasından ayrılmış saf yardımcıdır; dosya
okuyucusu ile C setter'ı aynı sınırları kullanır. `MagItemDescription` geçici dört
satır hazırlar; yalnız tüm metin uygunsa hedefe kopyalar. Bir satır en fazla 24
karakter, sözcükler bölünmez. Sığmayan içerik kesilmek yerine reddedilir.

`ItemData` önce enum aralığını, dosyayı ve metni, ardından isteğe bağlı resmi
doğrular. Hiçbiri başarısız olmadığında mevcut adedi yeni tanıma kopyalar ve
tek yapı atamasıyla yayınlar. Yeni kimlikte toplam tanım sayısı bir kez artar;
yeniden yüklemede artmaz. Eksik resim ne yeni eşya oluşturur ne eskiyi değiştirir.
Atomiklik eşya durumu içindir; platform dosya/resim okuyucularının önbellekleri
bu sözleşmeden ayrı mevcut mekanizmalardır.

Bu dersin ilk sürümünde tanım ve adet aynı yapıdaydı. Proje altyapısı aşamasında
adet ayrı `mag_item_amounts` dizisine taşındı; bkz. [güncel mimari](23-proje-ve-icerik.md).
Proje çapında kalıcı içerik kimliği, ayrı içerik veritabanı veya kayıt biçimi
eklendiği iddia edilmez. Oyunun enum değerleri henüz bu süreçteki kimliklerdir.

## Envanter çizimi

Her eşya dört adet 25 baytlık açıklama satırı tutar: 32 eşya için ek 3200 bayt.
Okuyucu 4 KiB sabit metin tamponu kullanır; kendi heap tahsisi yoktur. Açıklama
çiziminde yeni tahsis veya kelime çözümleme yapılmaz, yalnız dört metin çağrısı vardır.
Sağ panelde resim 96 piksele sığdırılır; açıklama ad/grup/adet altında gösterilir.
Kart seçimi, gruplar, sayfalama ve P ile aç/kapat mantığı korunur.

## Tekrar oynatma ve doğrulama

`MagReadDataText` aynı zaman oturumu boyunca ilk okunan metni korur. Eşya dosyaları
diğer içeriklerle ortak 32 metinlik kapasiteyi kullanır. Daha büyük projeler için
bu kapasite ve içerik yaşam döngüsü ayrıca ele alınmalıdır. Resimler mevcut resim
önbelleğinden gelir; yeni yükleyici o önbelleğin davranışını değiştirmez.

`item_data_tests.c` adedi koruyan yeniden yükleme, geçersiz enum/yol, bozuk alanlar,
varsayılanlar, eksik resimde değişmezlik, satır sınırları ve gerçek veri dosyalarını
doğrular. Envanteri gerçek çiziciyle çizip inceleme için `build/item_inventory.ppm` üretir.
`examples/ready.c` de yeni yüklemeyi kullandığından mevcut A/B/yeniden yürütme ve
oyun testleri dosya tanımlarını gerçek akışta çalıştırır.
