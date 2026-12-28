> Güncel ölçek ve geçiş davranışı için [duvar, fade ve ortak ölçek](09-duvarlar-gecis-ve-olcek.md) bölümüne bak. Bu bölüm önceki paketin tasarımını anlatır.

# 7. PNG önbelleği ve animasyonun iç işleyişi

## Sorumluluklar

platform/win32_images.c Windows Imaging Component ile ilk kareyi düz alpha 32 bit BGRA'ya çevirir. Çekirdeğe COM nesnesi taşımaz; MagImage genişlik/yükseklik/piksel adresidir. [Microsoft WIC piksel biçimleri](https://learn.microsoft.com/en-us/windows/win32/wic/-wic-codec-native-pixel-formats) kanal sırasını, [Initialize](https://learn.microsoft.com/en-us/windows/win32/api/wincodec/nf-wincodec-iwicformatconverter-initialize) dönüştürücüyü açıklar.

renderer/images.c önbellek ve çizimi, core/animation.c yön/kare seçimini yönetir. exploration.c bunları mevcut derinlik sırasında çağırır. Görsel yoksa önceki şekil çizimi sürer. Mevcut çarpışma ve etkileşim kuralları korunur.

## Ömür ve sınırlar

GetModuleFileNameW ile exe dizini bulunur; data ve UTF-8'den dönüştürülen göreli yol eklenir. Yol 255 bayttan kısa olmalıdır. Üst dizin ve mutlak yollar reddedilir. Önbellek ayraç/harf büyüklüğü farklarını birleştirir; tüm dosya yolu eşdeğerliklerini çözmez.

Her yeni dosyada COM başlatma sonucu denetlenir. Önceden farklı apartment varsa mevcut COM bağlamı kullanılır. Factory/decoder/frame/converter bütün çıkışlarda bırakılır; yalnız başarılı CoInitializeEx için CoUninitialize yapılır. Boyut sınırından sonra piksel belleği ayrılır; çözme başarısızsa hemen bırakılır.

Önbellek 32 başarılı/başarısız yol saklar. Restart bellek bırakmaz; atexit süreç sonunda görüntüleri serbest bırakır. Önbellek bütçesi 64 MiB. Bütçe çözmeden sonra denetlendiğinden geçici olarak en fazla 16 MiB ek piksel belleği ve WIC'nin kendi belleği kullanılabilir; bütçe tüm sürecin bellek üst sınırı değildir. Çizimde heap tahsisi yoktur.

## Çizim

MagImageTarget geçerli kare tamponunu açar ve kare sonunda kapatır. Kaynak hücre sınırları doğrulanır. Hedef önce float alanda kırpılır, sonra int'e çevrilir; büyük konumlar int taşmasına dönüşmez. Tam sayı ölçek nearest-neighbor kopyadır.

Alpha 0 hedefi korur, 255 RGB'yi doğrudan yazar. Ara değerlerde kanal başına `(src*a + dst*(255-a) + 127)/255` hesaplanır. Bu basit renk uzayında karıştırmadır; renk yönetimi veya doğrusal ışık iddiası yoktur. Görselin alt ortası mantıksal kutunun ayak/taban noktasına bağlanır. PixelScale fizik ve Hit kutusunu büyütmez.

## Animasyon

Durum: görüntü kimliği, hücre ölçüsü, ölçek, yön, kare, fps ve kesirli kare sayacı. Dört yön satırı, bir bekleme sütunu ve devamında yürüyüş kareleri vardır. Gerçek hareket farkı sıfırsa bekleme seçilir; engel/konuşmada yürüyüş oynatılmaz. Baskın eksen bakışı belirler; eşitlikte dikey öncelik. Yön değişimi sayacı sıfırlar.

Sayaç `dt * fps * koşma_oranı` kadar artar, yürüyüş sütunu sayısı üzerinden fmod ile sarılır. Oran en fazla 8. Durmak sayacı sıfırlar, bakışı korur. Bu küçük hazır pakettir; genel animasyon grafiği değildir.

## Doğrulama

sprite_tests gerçek Windows çözücüsünü çağırır. Yol önbelleği/restart, bozuk dosya, geçersiz grid/ölçek/fps, dört yön, koşma, bekleme, konuşma, duvar, alpha, kırpma ve gerçek PNG'lerle ön/arka sırası doğrulanır. Debug/Release /W4 /WX kullanılır. Farklı çalışma klasöründen çalıştırma exe-relative yüklemeyi kontrol eder.

tools/generate_demo_assets.ps1 projeye ait özgün küçük piksel çizimlerini üretir. Normal build aracı çalıştırmaz; PNG'ler data/sprites içindedir. alpha.png ve broken.png yükleyici test verileridir. Oda örneği sprite'larla da klavye rotası testinden geçer.

