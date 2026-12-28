# 18 — Etkin pencere ve deterministik geri bildirim

Oyuncu saldırısı mevcut hazırlık sayacından 0,15 saniyelik etkin pencereye
geçer. `mag_swing_hits` oda prop kapasitesinde sabit bir bit/boolean tablosudur;
başarılı hedef her salınımda bir kez işaretlenir. Bir adımda önce adaylar
belirlenir, sonra hasar/itme uygulanır. Böylece aynı adım içindeki döngü
sırası, ölümle açılan görüş hattından fazladan hasar üretmez.

`mag_swing_running`, hazırlık/etkin pencere/toparlanmanın görsel yaşam süresini
tutar. Hasar ve kaçınma bu akışı iptal eder. `MagPhasePose`, `.animag` içindeki
prepare/active kare sayılarını gerçek evre ilerlemesine eşler. Artan saatle
çizim yapmak yerine hesaplanmış evre gösterilir. Düşmanın saldırı görseli
kendi hazırlık, vuruş ve toparlanma zamanını kullanır; gerçek düşman hasarı
mevcut tek temas anında çözülmeye devam eder.

`grip` verisi yön ve klip içi kare başına kaynak piksel noktasıdır. Oynatıcı
karesiyle seçilip gövde ölçeğine dönüştürülür. Tanım olmayan kareler yönün
sıfırıncı karesine döner. Modelde 4x64 nokta vardır. Yükleme sırasında noktalar
çerçeve boyutuna ve attack kare sayısına göre doğrulanır. Fizik kökü ayak
merkezinde kalır; el noktası yalnız silah görselini etkiler.

`combat_feedback.c` sabit presetleri, duraklama ve kamera darbesini yönetir.
İtme mevcut süpürmeli hareket yordamlarına gider; engellerin içinden geçmez.
Boss mesafesi azaltılır. Hasar bildirimi aynı adımda birden çok kez gelse bile
duraklamalar toplanmaz, en büyük kalan süre tutulur.

GameUpdateAndRender önce geri bildirim süresini ilerletir. Hitstop sürüyorsa
Game çağrısı atlanır, dünya sıfır dt ile çizilir ve son UI talepleri korunur.
Giriş kenarları MagTimeMerge ile birleştirilip ilk serbest adıma verilir.
Kayıt dosyası değil sınırlı bir bekleyen giriş yapısıdır. Duraklatma, diyalog,
mini oyun ve geçişler kendi mevcut zaman kurallarını korur.

Kamera darbesi sin/cos ve sabit süreyle hesaplanır; rastgelelik içermez.
Mantıksal kamera konumuna yazılmaz. Sprite, oda çizimi ve fare nişanı aynı
render kamera dönüşümünü kullanır. UI ekran koordinatında kalır. Aynı girdilerin
yeniden yürütülmesinde hasar, itme, duraklama ve görüntü eşitliği test edilir;
farklı makineler arasında bit düzeyinde determinizm iddiası yoktur.

F4 geliştirme görünümü salt çizimdir. Koniyi, evreyi ve vurulan hedefleri gösterir;
simülasyona yeni nesne veya koşul eklemez. Tuş normal girdiye dahil olduğu için
canlı açma/kapama tekrar yürütülebilir. Duraklatılmış görüntüde yeni F4 girdisi
işlenmez; önce canlı adım gerekir.

Maliyet: her aktif saldırı adımında mevcut hedef/engel taraması, en fazla 128
hedef için bayraklar ve geçici adaylar; kamera ve preset O(1). F4 yaklaşık
24 yay parçası ve düşman kutuları çizer. Kare başına dosya okuma veya heap
ayırma yoktur. Ses, kombo kuyruğu, düşman silah donanımı ve olay editörü bu
paketin kapsamı değildir.
