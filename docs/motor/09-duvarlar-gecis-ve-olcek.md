# 9. Duvar, kapı bağlantısı, fade ve ortak ölçek

## Referans ve dönüşümler

Referans gövde 30×40. MagBodyScale yükseklik/40, Get(CAMERA, ZOOM) bunun tersidir. Hareket temel hız×dt×ölçek, Set(PLAYER, USE_RANGE) temel menzil×ölçek, ayak derinliği boy×0.2. Sprite kaynak çözünürlüğünden bağımsız olarak gövdeye oturtulur. Set(PLAYER, WIDTH/HEIGHT)/Set(PLAYER, SCALE) etkin karakterin ayak orta noktasını korur; yeni kutu oda dışına veya nesne içine giriyorsa atama yapılmaz. Platform arşivinin eski hareket kuralları ayrı kalır.

Görünen dünya alanı ekran/zoom kadardır. Kamera merkez ve sınır hesabı bu alanı kullanır; MagRoomRect ve sprite konumu `(world-camera)*zoom` olur. Görsel çizicide ayrı x/y float ölçekleri ve nearest-neighbor örnekleme eklendi. UI koordinatlarına zoom uygulanmaz. Sabit kamera açısı korunur; yalnız yakınlık/görünen alan değişir.

PixelScale artık Set(PLAYER, SCALE, scale/2) uyumluluk kısayoludur. Önceki sadece görsel ölçek davranışının değişmesi bilinçlidir; fizik ve çizim birbirinden kopmasın. Set(nesne, SCALE) ise bir nesnenin ölçülerini mevcut mutlak ölçeğine oranla günceller; alt orta ankrajı sabittir. Görsel ve çarpışma aynı katsayıyı alır. Etkileşim nesnenin gerçek zemin kutusuna uzaklıktan hesaplandığı için büyüyen nesneye ayrıca menzil uydurulmaz.

## Duvar ve bağlantı

RoomWalls 32 birim iç sınır açar. Yürüme bu iç alana sınırlanır; kapı da fiziksel katı yüzeydir. Duvarlar çizilir, aktif odanın dışında kalan sağ/alt ekran alanı siyaha maskelenir. Yalnız mevcut nesne listesi çizilir; komşu içerik aynı anda yüklenip çizilmez. Genel iç duvar bölme/saydam pencere sistemi değildir.

RoomPosition oda haritası kökenidir. Door kenar, merkez ve hedef kurucuyu saklar. Kapılar 120 birim uzunlukta sabit mimari elemandır. Travel kaynak kapının harita noktasını ve kurucusunu saklar. Hedef kurulduktan sonra zıt kenarda, kaynağa geri bağlanan ve aynı harita noktasındaki kapıyı arar. Tolerans 0.1 dünya birimidir. Giriş konumu hedef duvarın iç tarafına karakter boyuna göre boşlukla yerleştirilir; ayak kutusu nesnelere karşı kontrol edilir. İçeri bakış yönü atanır.

Hatalı bağlantı veya kapalı girişte hedef kurucunun yedek Player konumu kalır ve Error() gösterilir. C kurucusunun yan etkileri geri alınmaz. Birden çok odanın genel harita çakışma denetimi henüz yoktur. Doğru oda konumları ve karşılıklı kapılar testle doğrulanmalıdır.

## Fade durum makinesi

0: normal, 1: kararma, 2: açılma. RoomFade varsayılan 0'dır; örnekte yarım geçiş süresi 0.2 saniye. İlk oda hemen kurulur. Sonraki geçişte önce mevcut sahnenin siyah oranı artar. 1'e ulaşılan karede hedef kurulur, framebuffer tamamen siyaha çarpılır. Sonraki karelerde yeni sahne açılır. İki odanın renklerini karıştıran crossfade yapılmaz.

Fade tick gerçek delta değerini (en fazla 0.05 saniye) alır. Geçiş sırasında Game girdisi nötrleştirilir ve DeltaTime sıfır verilir. Game çizim için çalışmaya devam eder; kullanıcının zamandan bağımsız sayacı kendiliğinden durmaz. Fade en sonda bütün framebuffer RGB kanallarını kalan parlaklıkla çarpar; UI da kararır. Restart bekleyen bağlantı ve fazı sıfırlar. Fade süresi devam eden geçişte değiştirilemez.

## Maliyet ve kontrol

Ölçek/kamera sabit iş, Set(nesne, SCALE) ve karakter büyüme denetimi nesne sayısıyla artar. Kapı eşleştirme ve giriş uygunluğu sınırlı nesne listesini tarar. Fade geçiş sırasında ekran piksel sayısıyla orantılıdır; ek tam ekran tampon ayırmaz. Yeni sahne kurucusu halen senkron çalışır; ilk PNG yüklemesi siyah kareyi uzatabilir.

walls_scale_tests: menzil, gövde ankrajı, eşya mutlak ölçeği, duvar sınırı, komşu harita konumu, giriş konumu, parlaklık değişimi, tam siyah kare, girdi donması, restart. scaled_example_tests: gerçek örnek yarım/normal/iki kat karakterle klavye rotası. Eski örnekler camera_basics.c dahil sabit dosyalarda korunur. PixelScale beklentisi yeni API anlamına göre güncellendi.
