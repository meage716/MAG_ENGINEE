# Oyun yardımcıları ve Topla ve Kaç

Bu bölüm ilk oyun paketini anlatır. Girdi, can ve atılma geliştirmeleri ile güncel test kapsamı [sonraki bölümde](04-girdi-ve-etkilesim.md) açıklanır.

Kullanım sözleşmeleri [kullanıcı dersinde](../kullanici/README.md). Bu bölüm uygulama ve doğrulamayı açıklar. Yeni işlevler mevcut `core/game_api.c` içine eklendi; kamu bildirimleri `mag.h` içinde. Oyun yaklaşık 60 satırlık prosedürel C kodudur; motor kurulumunu içermez.

## Axis ve R tuşunun yolu

`Axis` pozitif tuşun mantıksal değerinden negatifinkini çıkarıp `f32` döndürür. İki adet `Held` çağrısı ve çıkarma yapar; zaman/bellek O(1). Bu bir analog eksen veya yumuşatma değildir.

`KEY_R` enum sonuna eklendi; mevcut tuş değerleri değişmedi. `GameInput` içine `r` durumu, Windows mesaj işleme bölümüne R eşlemesi eklendi. `Held` anahtar seçimine de aynı alan bağlandı. Yalnız enum eklemek yeterli olmazdı: fiziksel tuştan oyun sorgusuna kadar bu üç bağlantı gerekir. Basılma olayı ve odak kaybı davranışı bu paketin kapsamı değildir.

## Clamp

Önce üç sayının sonlu olduğu ve aralığın doğru yönde verildiği kontrol edilir. Geçersiz durumda `NAN` döner. Sonra iki karşılaştırmayla alt sınır, üst sınır veya özgün değer seçilir. Verilen değişkeni adres üzerinden değiştirmez; sonuç döndürür. Zaman/bellek O(1).

## Overlap

Eksenlere paralel iki dikdörtgen için x ve y aralıkları ayrı sınanır. A'nın sol kenarı B'nin sağından küçük; B'nin solu A'nın sağından küçük olmalıdır. Aynı iki koşul y ekseninde de gerekir. Dört koşul birlikte doğruysa alanlar kesişir. `<` kullanıldığı için salt kenar teması dışarıda kalır.

Konumların negatif olması geçerlidir; boyutlar pozitif olmalıdır. NaN/sonsuz girdi reddedilir. Sağ/alt kenar toplamları `double` içinde hesaplanır; böylece sonlu büyük `float` sayıların toplamı `float` taşması üretmez. Tahsis yapılmaz, maliyet O(1)'dir.

Bu ayrık kare testi iki kare arasında geçilen bütün yolu kontrol etmez. Çok hızlı veya ince nesneler için sürekli çarpışma testi değildir. Oyundaki hız/süre sınırı, oyuncu ve engel boyutları bu küçük örneğe göre seçildi; genel fizik garantisi vermiyoruz.

## Text

Yazı için dış dosya veya font kütüphanesi yüklenmez. Özgün 36 glifin her biri yedi bayt tutar; bir satırın beş biti beş sütunu gösterir. Glif tablosu 252 bayttır. Büyük harf ve rakam dizinleri hesaplanır; küçük ASCII harf büyük harfe çevrilir. Boşluk, kısa çizgi ve eğik çizgi ayrıca işlenir; desteklenmeyen baytlar kutudur.

Her dolu bit `Rect` ile 2×2 piksel olarak çizilir. Bu sayede mevcut güvenli kırpma kullanılır. NUL sonuna veya 256 bayta ulaşınca durulur; yeni satır x'i başlangıca getirir ve y'yi 20 artırır. İşaretçinin geçerli bir C dizgesini göstermesi çağıranın sorumluluğudur. Byte sınırı Unicode desteği değildir; UTF-8 Türkçe harfler birden fazla kutu üretebilir.

Maliyet sınırlı metin uzunluğuyla orantılıdır: her karakter için 35 bit kontrolü ve dolu bitlerde küçük çizimler. Heap tahsisi ve her kare font üretimi yoktur. Doğrudan piksel yazımı veya font atlası kadar optimize değildir; kısa HUD yazılarına yeterli bu ilk sürümde performans iddiasını ölçmeden büyütmüyoruz.

## Örnek ve kullanıcı dosyası

Bu tur kullanıcının isteğiyle oyun `src/game/main_game.c` içine yazıldı. Sabit öğretim kopyası `examples/collector.c` içinde kalır. Başlık dosyasının göreli yolu dışında bu turun sonunda aynıdırlar. İleride kullanıcının oyununu değiştirmesi örnek testlerini bozmaz.

`MAG_EXAMPLE_COLLECTOR` derleme seçimi sabit kopyayı seçer; `--example=collector` ayrı `mag_collector.exe` çıktısı üretir. Testler örneği, normal oyun derlemesi ise kullanıcı dosyasını derler. Her ikisini bu tur doğruladık.

## Test kapsamı

- `game_helpers_tests.c`: 17 denetim. Eksenin üç sonucu, R girdisi, sınırlandırma, geçersiz aralık, dikdörtgen kesişmesi/kenar teması, geçersiz geometri, yazı pikseli ve tampon koruma değerleri.
- `collector_tests.c`: 25 denetim. İlk görüntü, hareket, tek seferlik puan, kaybetme, sonuç ekranında durma, iki sonuçtan yeniden başlama, kazanma, sınır ve engelin yön değiştirmesi. İlk vakalar açık yapay konumlarla kuralları ayrı sınar.
- Aynı oyun testinin sonunda başlangıçtan itibaren 60 Hz tuş girdileriyle bütün parçalar toplanır. Yön tuşlarıyla yol alınır ve uygun engel konumu beklenir; bu akışta oyuncu konumu elle atlanmaz. Kazanma koşuluna ulaşılması küçük oyunun en az bir oynanabilir rotası olduğunu doğrular.

Önceki 121 denetim korunur; toplam 163 denetim Debug ve Release'te çalışır. Testler Windows'un gerçek klavye mesajlarını veya pencere sunumunu taklit etmez; bunlar ayrı elle kontrol alanıdır. Sabit kare girdisiyle kazanma, bütün platformda deterministik oyun garantisi olarak sunulmaz.
