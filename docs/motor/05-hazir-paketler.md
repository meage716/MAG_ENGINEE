> Bu bölüm ilk platform paketinin uygulamasını anlatır. Güncel varsayılan oda hareketi için [2.5D oda ve etkileşim](06-oda-ve-etkilesim.md) bölümüne bak. Platform fonksiyonları artık mag_advanced.h içindedir.

# 5. Hazır paketlerin iç işleyişi

## Dosya sınırı

`mag.h` yalnız kısa kullanıcı fonksiyonlarını ve `mag_types.h` temel türlerini gösterir. `mag_advanced.h` elle kontrol için `Clear`, `Rect`, `Text`, `Button`, `Clamp`, `Overlap` araçlarını saklar. `mag_engine.h` platformun ve çekirdeğin yapıları içindir. Önceki beş parametreli `Button` artık `Button` adındadır; kısa `Button` üç parametre alır. Eski özel oyunlarda ileri başlığı kullanıp boş bir `Start()` eklemek gerekir.

`core/packages.c` kalıcı ayarları ve tek hazır karakterin durumunu taşır. `core/packages.h` yalnız motorun paket yaşam döngüsüdür. Bunlar nesne/sınıf sistemi değildir; şimdilik tek oyun bağlamına ait statik C verileridir. Aynı süreçte birden çok dünyayı veya eşzamanlı motor örneğini desteklemez.

## Kare ve yeniden başlatma

`GameUpdateAndRender` tamponu doğrular, girdi ve süre bağlamını açar. İlk çalıştırmada veya bekleyen yeniden başlatmada `MagResetPackages` varsayılanları kurar ve kullanıcının `Start()` fonksiyonunu çağırır. `MagBeginPackages` yalnız karelik davranış isteklerini temizler. Arka plan temizlenir; `Game()` çağrılır; `MagEndPackages` hareketi uygular ve hazır çizimi yapar. Sonunda geçici bağlam adresleri temizlenir.

`RestartGame` yalnız bir bayrak bırakır; mevcut `Game()` içine yeniden girmez. Kullanıcının bütün statik değişkenlerini keşfedip sıfırlamayız. Kullanıcı bunları `Start()` içinde sıfırlar. Start içinde çizilen geçici şekiller kare temizlemesinde silinir; orada ayarlar yapılmalıdır.

## Hareket nasıl hesaplanır?

`Walk/Run` birer bool istek ayarlar. Aynı karede tekrar çağrı çift fizik adımı üretmez. Yön iki klavye ekseninin toplamının -1..1 aralığına sınırlandırılmasıdır. Koşma isteği ve Shift birlikteyse koşma hızı seçilir. Yatay konum `x += yön * hız * dt` ile ilerler ve görünür alana sınırlanır.

Aşağı pozitif koordinat kullanıyoruz. Yerçekimi 1800 piksel/saniye². Kullanıcının seçtiği h yüksekliğini başlangıç hızına `vy = -sqrt(2 * 1800 * h)` ile çeviriyoruz. Havadaki konum `y += vy * dt + 0.5 * 1800 * dt * dt`, hız `vy += 1800 * dt`. Düşerken ayak zemine ulaşınca y zemine oturtulur, vy sıfırlanır. Tuşun basılma kenarı gerektiği için basılı Space inişte otomatik zıplatmaz.

Bu, düz zeminde tek karakter içindir. Katı nesne çarpışması veya sürekli çarpışma çözümü değildir. Kare süresi 0..0.05 saniyeye sınırlıdır; atılan süre telafi edilmez. Örneklenmiş tepe yüksekliği teorik h değerinden az fark edebilir. Kayan nokta ve değişken adım nedeniyle platformlar arası deterministik fizik iddia etmiyoruz.

## Çizim, sorgu ve maliyet

Background kalıcı ayardır; nesne ve oyuncu rengi `Set(..., COLOR, renk)` ile verilir. Çizim Rect/Text/Button ile renk açıkça verilerek yapılır. Çizimde alan maliyeti değişmez; kısalan imza performans ölçümü yerine geçmez. Paket ayarları, sorgular, hareket adımı sabit iş yapar ve heap ayırmaz. Statik bellek miktarı sabittir. Text en fazla 256 bayt işler. Metin geçerli C dizgesi olmalıdır.

Game içindeki sorgular önceki tamamlanan hareketi görür; davranışlar Game bittikten sonra uygulanır. Oda ve karakter en son çizilir. Bu sıralama şimdilik kullanıcı dersinde açıkça belirtilir; genel katman/sahne sistemi sonraki konudur. İç hikâye saati (MagStory/MagStoryTimeTo/MagStoryStageSet) tek StoryState üzerinde gerçek çekirdek fonksiyonlarına bağlanır; oyun koduna açık değildir.

## Doğrulama

`tests/test_runtime.h` testleri gerçek çekirdek, girdi, renderer, paket ve adaptörle birleştirir. Eski örnekler korunur. `ready_packages_tests.c` ayarlar/hatalar, bir kez başlangıç, ertelenmiş sıfırlama, yürüme/koşma, tekrar/sıra, renk/düğme ve iç saat bağımsızlığını sınar. Testler Debug ve Release olarak standart derlemenin parçasıdır.

