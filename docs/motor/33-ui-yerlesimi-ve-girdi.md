# 33 — UI yerleşimi, Unicode ve girdi sınırı

## Bildirim ile çizim ayrı

ui_layout.c, MagWidgets içinde en fazla 8 panel ve 64 öğe tutar. Game her adımda listeyi yeniden bildirir. Panel anchor/boyut; öğe tür/id/panel/yükseklik/değer/etiket taşır. Aynı panelin düşey imleci her öğede ilerler. Taşan öğe listeye eklenmez; kullanıcı görmediği düğmeye basamaz.

MagBeginWidgets önceki etkin id listesinden Tab/Shift+Tab odağını seçer. Game çağrıları fare/Enter/ok kenarlarını değerlendirir. MagEndWidgets güncel listeyi toparlar ve artık görünmeyen odağı düzeltir. MagDrawWidgets yalnız kesinleşmiş bu veriyi çizer. UIDraw ile tekrar yan etki üretme yolu yoktur.

Kimlikler bir karede benzersizdir. Liste sırası değiştiğinde odak kimliği korunur. Devre dışı öğe odak sırasına katılmaz. En fazla 64 öğede tarama maliyeti küçüktür; karmaşık ağaç ve ayrı nesne tahsisi kullanılmadı. Çakışan panel z-order, scroll, sürükleme ve metin editörü kapsam dışıdır.

## Tek geometri, iki kullanım

MagWidgetGeometry hem hit testi hem çizim için çağrılır. Sanal çözünürlüğün oyun alanına fit ölçeği, kullanıcı yüzdesi ve panele sığma üst sınırı ortak hesaplanır. Anchor aynı hesap üzerinden köşe/merkez konumunu verir. UIPreview dünya/kamera ölçüsünü değiştirmeden yalnız UI uzayını değiştirir.

Fare aşağı basma konumu platformda saklanır; sonradan fare hareket etse bile tıklama ilk konumda değerlendirilir. Kaydırıcının değer hesabı da bu basma konumunu kullanır. Basılı sürükleme şu an uygulanmaz. Fare tıklamasının tüketim bilgisi mevcut combat/UI sözleşmesine katılır.

Eski UITitle, envanter, mini oyun ve anlatı ekranları kendi koordinat sistemlerini korur. Yeni panellere dönüşüm artımlı yapılabilir; UIScale bunların tamamını değiştiren küresel kamera ölçeği değildir.

## UTF-8

utf8.c bir Unicode scalar değerini sınırlı byte aralığından çözer. Overlong kodlama, surrogate aralığı, 0x10FFFF üstü ve eksik continuation reddedilir; hata bir byte tüketerek ilerler. NUL sonuna bakılmadan devam byte'ı okunmaz. MagUTF8Copy kapasite sınırında çok byte'lı karakteri parçalamaz.

TextLength ve TextWidth aynı okuyucuyu kullanır. TextScale mevcut 5×7 piksel çizicisinin konum ve glyph boyutlarını ölçekler. Text çağrısı scale=1 ile geriye uyumludur. Kayıtlı çizim komutunda w alanı metin ölçeğini taşır. Dosya şeması ve çalıştırılabilir sürüm kontrolleri eski kayıtları yanlış yorumlamayı engeller.

MagWidgetLine önce sözcük aralığında böler; sığmayan tek sözcüğü karakter sınırında keser. Ölçüm ve çizim aynı satır bölen işlevi kullanır. Bu bir genel font/dizgi motoru değildir: Latin/Türkçe piksel glyph'leri ve bilinmeyen kod noktası kutusu bulunur; bidi/IME/emoji shaping yoktur.

## Girdi katmanı

GameInput'a Tab ve Enter eklendi. Platform tuş eşlemesi, kare başı edge temizliği, odak kaybı, birleştirme ve disk tekrar oynatma bitleri birlikte güncellendi. MAG_SAVE_BUTTONS artık 23 oyun tuşu taşır; kabul edilmeyen üst bitler reddedilir. Bu parçaların yalnız birini değiştirmek yeniden yürütmede kaybolan basışlara yol açardı.

Bind 32 eylem yuvasını (INPUT_LEFT … INPUT_LEFT+31) KEY_ sabitine eşler; yuva = eylem − INPUT_LEFT. Held/Pressed/Released bir eylem aldığında UIModal yakalamasına ve tüketilmiş fareye saygı gösterir; tuş aldığında ham sorgudur. Hazır yürüyüş, koşu ve Interact eşlemeye bağlandı; yeni dövüş istekleri modal UI sırasında iptal edilir. Eski AttackButton/DodgeButton ve anlatı ekranı kendi kontrollerini korur; yeni paketlerin davranış sözleşmeleri 11. aşamada ortaklaştırılacak.

Modal UI dünyayı dondurmaz. Oyun saati durdurma ve girdi yakalama farklı kararlardır. Bu ayrım, ayar paneli açıkken çalışması gereken animasyon/simülasyonun yanlışlıkla durmasını engeller.

## Kayıt ve işlem güvenliği

MagWidgets snapshot ve disk bölgelerine eklendi. Validasyon panel/öğe sayıları, referanslar, metin sonlandırma, enum aralıkları, ölçek, değer ve eşlemeleri denetler. VM hatasında UI/tuş değişiklikleri de geri alınır. MagTrace UI durumunu kapsar; Tab/Enter ile değişmiş odağın replay sırasında aynı kalması test edilir. Çizimin snapshot byte'larını değiştirmediği ayrıca sınanır.

## Kullanıcı tercihleri ve disk

user_settings.c profili LOCALAPPDATA/MAGEngine altında tutar. Dar ASCII profil adı dizin geçişini önler. Sürüm, ölçek, 32 eşleme, dört hedef ses yüzdesi ve checksum bir yerel Windows kayıt yapısına yazılır. Tam boyut ve checksum doğrulanmadan çalışma durumuna uygulanmaz. Bu ağ aktarım biçimi veya kötü niyetli dosyaya karşı kriptografik imza değildir.

Bir profil süreçte yalnız ilk yüklemede diskten okunur; sonraki Start/tekrar yürütme aynı başlangıç tercihlerini görür. En fazla dört profil önbelleklenir. Eksik dosya varsayılanları korur; bozuk dosya hata verir. Kaydetme Game/VM içinde yapılmaz: Win32 ana döngüsü çıkınca Engine_StoreUserSettings güncel tercihleri geçici dosyaya yazar, FlushFileBuffers ve MoveFileExW ile değiştirir. Tamamlanmayan yazma önceki dosyanın üstüne kısmi içerik koymaz. İşlemin zorla sonlandırılması son oturum tercihlerini kaybettirebilir.

## Testler ve örnek

ui_layout_tests: Unicode sınırları, sözcük bölme, odak sırası/devre dışı denetim, modal hareket, ölçekli tıklama, saf çizim, eşleme, input disk dönüşümü, gerçek ReplaySeek, kayıt/yükleme, VM geri alma ve tercih dosyası roundtrip. interface_demo.magc aynı bağlayıcıyla derlenir.

ui_probe dört gerçek framebuffer görünümü üretir; taklit HTML arayüzü kullanmaz. Tam derlemede 50 test dosyası Debug/Release geçti. Son UI düzeltmelerinden sonra UI, input, exploration, combat, snapshot ve persistence testleri iki yapılandırmada yeniden geçti. Bu, masaüstündeki bütün fare/ekran düzenlerinin elle denendiği anlamına gelmez.

API kataloğu 292 kayıttır. Yeni 23 çağrının imza/belge/örnekleri ortak catalog.inc kaynağından üretilir. Tekrar kullanılabilir oyun davranışları 11. aşama; görsel editör 12. aşamadır.
