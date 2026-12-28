# Giriş durumları, Win32 bağlantısı ve düğmeler

Kullanıcı arayüzü [Ders 5](../kullanici/README.md) içinde. Bu pakette giriş durumu bağımsız `core/input.c` dosyasına ayrıldı. `game_api.c` kısa sorguları sağlar; Windows mesajlarının bağlanması `platform/win32_main.c` içindedir.

## Neden yalnız is_down ve was_down yetmedi?

Bir tuşa iki oyun karesi arasında basılıp bırakılabilir. Yalnız son durumu karşılaştırırsak önceki ve sonraki değerler ikisi de `false` olur; dokunuş kaybolur. `ButtonState` bu yüzden dört mantıksal alan taşır: şu an basılı, kare başında basılı, bu kare basıldı, bu kare bırakıldı.

`Engine_BeginInputFrame` her düğmenin önceki `is_down` değerini `was_down` içine alır, iki olay bayrağını temizler. `Engine_SetButton` yalnız gerçek geçişte son durumu değiştirir ve ilgili olay bayrağını doğru yapar; diğer olayı silmez. Böylece aynı karede iki olay da doğru kalabilir. Aynı basılı durumun tekrar bildirimi etkisizdir. Bir karede aynı tuşa birden çok basışın sayısı/sırası tutulmaz; bu genel olay kuyruğu değildir.

Tuş alanları yapı içinde ayrı üyeler olarak durur. Üzerlerinde pointer aritmetiğiyle diziymiş gibi ilerlemek yerine açık bir işaretçi listesi kullanılır. Yeni tuş eklendiğinde enum, `GameInput` alanı, liste, kısa API eşlemesi ve Windows eşlemesi birlikte güncellenmelidir.

## İç fonksiyon sözleşmeleri

- `Engine_BeginInputFrame(GameInput*)`: mevcut durumu koruyup tek karelik olayları temizler; her mesaj toplama turundan önce çağrılır.
- `Engine_SetButton(ButtonState*, bool down)`: bir fiziksel durum geçişini biriktirir. Tekrarlanan aynı durum yeni olay üretmez.
- `Engine_ReleaseInput(GameInput*)`: odak kaybında bütün basılı durumları bırakır, bekleyen basılmaları iptal eder, fare içeride/başlangıç bayraklarını ve odağı temizler.
- `Engine_MapPointer(GameInput*, int x, int y, int client_w, int client_h, int game_w, int game_h)`: pencere istemci koordinatını oyun çizim koordinatına ölçekler. Pozitif olmayan boyutlarda konum sıfır, içeride bayrağı yanlış olur. Hesap `double` ara değerle yapılır; dış konumlar kırpılmaz.
- `Engine_SetMouseLeft(GameInput*, bool down)`: sol düğme geçişini kaydeder; karedeki ilk basılmanın konumunu ve içeride olup olmadığını saklar.

Hepsi `void` döndürür; boş hedef adresinde işlem yapmaz. Adresin geçerli nesneyi göstermesi çağıranın sorumluluğudur. İşlem maliyeti mevcut sabit tuş sayısıyla sınırlıdır; kare başına heap tahsisi yoktur.

## Windows mesaj yolu

Önceki çift giriş tamponu kaldırıldı. Platformun tek `global_input` durumu artık pencere yordamından güncellenir. Bunun nedeni `WM_KILLFOCUS` gibi mesajların yalnız ana kuyruk döngüsünde değil, pencere yordamına senkron olarak da gelebilmesidir. Her kare önce olay bayrakları temizlenir, sonra mesajlar işlenir ve oyun aynı durumun adresiyle çağrılır.

`Win32Key` Windows sanal tuşunu doğru alana eşler. Normal ve sistem tuş mesajları tanınır; basılı tutmanın bit-30 tekrarları yok sayılır. Sistem mesajları sonrasında varsayılan Windows yordamına bırakılır; Alt+F4 gibi kısayollar korunur. Esc basılması pencere döngüsünü sonlandırır.

`WM_KILLFOCUS` bütün girdiyi bırakır ve varsa fare yakalamayı kaldırır. Odak geri geldiğinde eski basılı tuş yeniden canlandırılmaz; yeni fiziksel basma gerekir. Dahili bırakılma bayrakları oluşturulsa da oyun odaksızken güncellenmediği için kullanıcıya her odak kaybında bir `Released` çağrısı görüleceği garanti edilmez. Odak kaybında kalıcı eylem iptali ileride ayrı odak olayı gerektirebilir.

Oyun odaksız veya küçültülmüşse simülasyon çağrısı atlanır, CPU döngüsünde 10 ms beklenir. Zaman ölçümü devam ettiği için arka planda geçen uzun süre geri dönüşte tek kareye yüklenmez. Bu bir sabit adım veya oyun içi `paused` değişkeni değildir; P ile duraklatılmış durum ayrı kalır.

## Fare koordinatı ve yakalama

Mesaj koordinatları işaretli 16 bit olarak okunur; pencere dışına sürüklemede negatif değer korunur. `GetClientRect` ile iç alan boyutu bulunur ve `x * oyun_genişliği / pencere_genişliği` uygulanır. Bu, mevcut `StretchDIBits` çiziminin tüm istemci alanını doldurmasıyla eşleşir. İleride letterbox/kamera eklenirse dönüşüm de değişmelidir.

Sol basmada `SetCapture`, bırakmada `ReleaseCapture` kullanılır; böylece düğme dışarıda bırakılınca basılı kalmaz. Başka pencere yakalamayı alırsa hâlâ basılı sol tuş iptal edilir. Doğal bırakma sonrasındaki capture değişimi kısa tıklama olayını silmez.

Kare sonunda `GetCursorPos` ve `ScreenToClient` ile mevcut konum güncellenir; pencere boyutu değişince veya imleç dışarı çıkınca eski konumda takılmaz. İlk basma konumu ayrıca saklandığı için bu güncelleme tıklamanın hedefini değiştirmez.

## Kısa API ve Button

`MagFindKey` tek eşlemeden düğme alanını döndürür. İç `MagKeyDown/MagKeyPressed/MagKeyReleased` aynı alanın ilgili bitini okur; oyun kodu bunları `Held/Pressed/Released` ile kullanır ve eylemler (`INPUT_...`) önce `BoundKey` ile tuşa çevrilir; olayı tüketmez. Fare sorguları da mevcut kare bağlamını okur. Geçerli bağlam yoksa sayısal değerler sıfır, mantıksal değerler yanlış olur.

`Button` anlık çizilen basit bir araçtır; kalıcı UI ağacı veya nesne kurmaz. Geometriyi doğrular, güncel konumla hover rengini seçer, `Rect` ve `Text` çağırır. Tıklama için güncel imleç yerine ilk basma konumunu kullanır. Sağ/alt sınırlar dışarıdadır. `mag_click_used` bir karede yalnız ilk uygun düğmenin tıklamayı işlemesini sağlar; her `Game()` çağrısından önce sıfırlanır.

Düğme basılma anında etkinleşir; bırakma ve klavye odak gezinmesi henüz yoktur. Etiket metni düğme içine kırpılmaz. Maliyet görünür alanın boyanması ve sınırlı metin uzunluğu kadardır; hit testi sabit maliyetlidir. `Pressed(KEY_MOUSE_LEFT)` olayı düğme tarafından silinmez; oyun aynı tıklamayı ayrıca sorgularsa başka iş de yapabilir.

## Oyun tarafındaki matematik

`Dash` son yönü kopyalar ve 0.16 saniyelik atılma ile 1.2 saniyelik beklemeyi kurar. `UpdateGame` atılmanın kalan süresini o karenin süresiyle sınırlar; kalan kare bölümünü normal hızla hesaplar. Bu, son karenin tamamını atılma hızıyla geçirmekten doğacak mesafe hatasını önler. Bekleme süresi başlangıçtan itibaren sayılır; hazır olmadan yapılan giriş tamponlanmaz.

WASD ve ok eksenleri toplanıp -1..1'e sınırlanır. Çapraz vektör `1/sqrt(2)` ile ölçeklenir. Hasarda 1 saniyelik korunma kurulur; yalnız süre bitince tekrar can azalır. Sonuç veya P duraklatması `UpdateGame` çağrısını atlar; tüm bu süreler birlikte donar. Çizim ve fare düğmeleri devam eder.

Oyun hâlâ değişken adımlıdır ve delta 0.05 ile sınırlandırılır. Ayrık dikdörtgen çarpışması genel sürekli çarpışma çözümü değildir. Hız/süre ve mevcut engel boyutları bu örneğe göre seçildi. Sabit adım sonraki temel pakettir.

## Doğrulama

Önceki testlerin davranışları korunur; tek canla kaybetme vakası artık açıkça son can durumu kurar. R testleri yeni basılma olayını sağlar. Eski tam oynanış rotası da geçerlidir.

`input_tests.c`: 35 denetim. Kısa dokunma, basılı tutma, aynı karede bırakıp yeniden basma, bütün tuşların odak kaybında bırakılması, fare ölçekleme, boş pencere boyutu, ilk basma konumu, dışarıdan sürükleme, tıklamanın tek düğmede işlenmesi ve çağrı dışı davranışlar.

`collector_actions_tests.c`: 17 denetim. Atılma mesafesi/son kare payı, bekleme ve basılı tutma, duraklatmada zamanların donması, fareyle devam etme, korunma, üçüncü hasarda yenilgi, fare/R ile sıfırlama ve çift yön tuşunda sabit hız.

Toplam 215 denetim Debug ve Release'te çalışır. Bunlar ortak giriş mantığını ve oyun davranışını sınar; Windows'un gerçekten odak/capture mesajı göndermesini otomatik olarak ispatlamaz. Windows penceresinde manuel adımlar kullanıcı dersinin sonunda listelenmiştir.
