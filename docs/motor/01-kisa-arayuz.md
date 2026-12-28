# Kısa C arayüzü nasıl çalışıyor?

Güncelleme: burada anlatılan ilk sürümün giriş/odak eksikleri [girdi paketinde](04-girdi-ve-etkilesim.md) ele alındı. Tarihsel test sayıları yerine güncel toplam için son paket bölümüne bak.

Bu bölüm ilk kısa arayüz paketini anlatır. Sonraki oyun paketi ve güncel 163 denetimin açıklaması [oyun yardımcıları](03-oyun-yardimcilari.md) bölümündedir; kullanıcı dosyasında artık küçük oyun vardır.

## Hedef ve sorumluluklar

Oyun geliştiricisi bir fonksiyon ve sıradan C verileriyle çalışır. OOP, makrolarla gizlenmiş yeni sözdizimi veya sınıf yaşam döngüsü yoktur. Yeni dosya `src/engine/mag.h`, kısa fonksiyonları bildirir; `core/game_api.c` onları uygular. Alttaki mevcut `mag_engine.h` arayüzü iç motor ve eski ders için kullanılmaya devam eder.

`src/game/main_game.c` yalnız `mag.h` dahil eder ve `Game(void)` tanımlar. Windows hâlâ `GameUpdateAndRender(buffer, input, delta_time)` çağırır. Bu fonksiyon artık normal oyun için `game_api.c` içinde tanımlıdır. Oyuncunun dosyasına kurulum kodu eklenmez.

## Kare verisini kısa fonksiyonlara ulaştırma

```c
static GameOffscreenBuffer* mag_buffer;
static GameInput* mag_input;
static f32 mag_delta_time;
```

Bu üç değişken yalnız geçerli `Game()` çağrısının bağlamını tutar. Tampon veya tuşlar kopyalanmaz, adresleri ödünç alınır. Heap tahsisi yoktur. Çağrı sırası:

1. Tampon adresi, bellek adresi, pozitif boyutlar ve satır uzunluğu doğrulanır. Eski renderer'ın tam sayı çarpımları taşmasın diye toplam bayt sayısı `INT_MAX` ile sınırlandırılır. Bu denetimler verilen adresin gerçekten yeterli tahsisi gösterdiğini ispatlamaz; o platformun sorumluluğudur.
2. Kare adresleri atanır. Negatif veya sonlu olmayan süre sıfıra çevrilir.
3. `Clear(0x00111111)` önceki görüntüyü temizler.
4. Kullanıcının `Game()` fonksiyonu bir kez çağrılır.
5. Adresler `NULL`, süre sıfır yapılır. Eski kare verisi çağrı dışına taşınmaz.

Bu bilinçli bir **tek oyun, tek iş parçacığı** tasarımıdır. Eşzamanlı iki dünya, iç içe kare çağrısı veya başka iş parçacığından çizim desteklenmez. İleride böyle bir ihtiyaç çıkarsa bağlamı açıkça taşıyan iç API gerekir. Global bir bağlam kısa kullanım sağlar ama bu kısıtı yok etmez.

## `Clear`

Geçerli kare tamponu varsa mevcut `Engine_ClearBackground` fonksiyonuna delegasyon yapar; yoksa işlem yapmaz. Renderer bitişik `u32` piksellerin her birine rengi yazar. Maliyet O(genişlik × yükseklik), ek bellek O(1)'dir.

Motor koyu temizlemeyi zaten yaptığı için oyunun ayrıca `Clear` çağırması ikinci bir doldurma yapar. Şimdilik basit ve öngörülebilir davranışı seçtik; bunu bedelsiz bir soyutlama olarak sunmuyoruz. İleride ölçüm veya arka plan ayarıyla gereksiz ikinci temizlemeyi kaldırabiliriz.

## `Rect`

Kullanıcı konum ve boyut verir. Alt renderer iki köşe ister; kısa fonksiyon `right = x + width`, `bottom = y + height` hesaplar. Negatif/sıfır boyutlar, NaN, sonsuzluk ve taşarak sonsuz olan toplamlar çizilmez.

Tamamen ekran dışındaki dikdörtgenler erken döner. Kısmen dışarıdakiler önce ekran sınırlarına kırpılır; sonra eski `Engine_DrawRectangle` çağrılır. Bu sıralama eski fonksiyonun ekran dışındaki adres hesaplamalarını kısa API yolunda önler. Eski düşük seviyeli fonksiyonun genel güvenliği bu adımda yeniden yazılmadı.

Koordinatlar tam piksele kesilir; renk `0x00RRGGBB`, alfa karıştırması yoktur. Kırpma sabit iş, boyama görünür alanla orantılıdır. Ek bellek O(1)'dir. Fonksiyonun `void` olması, geçersiz geometrinin sessizce çizilmemesi şeklinde açık bir sözleşmedir; tanılama kaydı ileriki konu olabilir.

## `Held` ve `DeltaTime`

`Held`, `MagKey` değerini `switch` ile mevcut dört WASD alanına eşler. Giriş adresi yoksa veya anahtar geçersizse `false` döner. Doğrudan basılı durumunu okur; basıldı/bırakıldı olayları üretmez. Mevcut platformun odak kaybı ve `was_down` eksikleri bu sarmalayıcıyla çözülmüş sayılmaz.

`DeltaTime` o kareye atanmış saniye değerini döndürür. İki fonksiyon da O(1)'dir. Değişken kare süresini okumak sabit adımlı simülasyon kurmak değildir; tam deterministik fizik garantisi yoktur.

## Örnek seçimi ve derleme

`src/mag_build.c` kaynakları hâlâ tek çeviri birimine toplar. Normal dal `game_api.c` ve kullanıcının `main_game.c` dosyasını içerir. `MAG_EXAMPLE_MOVEMENT` seçilirse aynı API ile `examples/movement.c` kullanılır. `MAG_EXAMPLE_STORY` seçilirse eski `examples/story.c` kendi ayrıntılı `GameUpdateAndRender` tanımını sağlar; bu dalda yeni bağdaştırıcı alınmaz. Böylece aynı fonksiyon iki kez tanımlanmaz.

Seçim `build.bat --example=movement` veya `--example=story` ile yapılır. Betik `MagExampleFlag` üzerinden `/D` derleyici tanımını geçirir; `MagTarget` nesne, exe ve kopya adını belirler. Oyun dosyası yer değiştirmez veya üzerine örnek kopyalanmaz. Örnek exe'leri normal `mag_game.exe` çıktısını da değiştirmez. Bilinmeyen seçenek reddedilir; birden çok örnek seçeneğinde son seçenek geçerlidir.

Betik kendi klasöründe çalışmak için `pushd "%~dp0"`, dönüş için `popd` kullanır. `shift /1` betiğin yolunu koruyarak seçenekleri okur. Visual Studio `vswhere` ile bulunur; `vcvars64.bat` x64 ortamını kurar. `/std:c17 /utf-8 /W4 /WX` C17, UTF-8 ve uyarılarda durma davranışını seçer. Debug `/Od /Z7`, Release `/O2 /DNDEBUG` kullanır. `/Fo` nesne, `/Fe` program dosyasını belirler. Windows oyunu `user32.lib` ve `gdi32.lib` ile bağlanır.

## Birikimli testler neden kullanıcı dosyasına bağlı değil?

Eski ders testi kullanıcı dosyasını içeriyordu; kullanıcı kendi oyununu yazınca motor testleri onun karakter konumlarını bekleyecekti. Bunu ayırdık: eski kaynak `examples/story.c` olarak korunur ve eski 20 denetim onu çalıştırır. Saat çekirdeğinin 34 denetimi de kalır.

Yeni `movement_example_tests.c`, gerçek kısa hareket örneğini çalıştırır. 6 denetim başlangıç görüntüsünü, mesafeyi, eski görüntünün temizlenmesini, karşıt tuşları ve dikey hareketi kontrol eder. Kullanıcı bu dosyayı değil kendi oyununu değiştirir; sabit örnek bir başvuru olarak kalır.

`game_api_tests.c`, sabit bir test `Game()` fonksiyonu sağlar. 61 denetim varsayılan temizlemeyi, bağlamın çağrı sonrası bırakılmasını, giriş/süreyi, kırpmayı ve geçersiz geometriyi sınar. Piksel alanının önüne ve arkasına koruma değerleri konur; seçilmiş çizimlerde bunların değişmediği kontrol edilir. Bu, her mümkün bellek hatasının ispatı değildir.

Toplam 121 denetim Debug ve Release'te çalışır. `CHECK` makrosu başarısız beklentide satır/ifade yazar ve `1` döndürür; optimize derlemede kapatılan `assert` değildir. Betik test veya derleme hatasında durur ve oyun başlatmaz. Her testin metin çıktısı `build/debug` ve `build/release` altındadır.

Kullanıcının `main_game.c` dosyası normal oyun derlemesinde yine derlenir. Motor testleri kullanıcının oyun kurallarını otomatik doğrulamaz; bunlar ileride oyununa özel testlerdir. Pencere mesajları ve gerçek ekrana sunum bu bellek testlerinin kapsamı dışındadır.

## Sonraki paketlere kural

Yeni araç hem kısa kullanım hem açık matematik sözleşmesi sunmalı. Ortak işlemi motor yapar; hız, koordinat, birim, zaman ve oyuna özgü kararlar açık kalır. Özellikler kullanıcı şablonuna ders kodu eklemek yerine örneklerde birikir. Yeni fonksiyonlar kullanıcı kitabında kullanım, burada uygulama ve maliyetleriyle birlikte anlatılır.
