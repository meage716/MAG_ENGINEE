> Güncel ölçek ve geçiş davranışı için [duvar, fade ve ortak ölçek](09-duvarlar-gecis-ve-olcek.md) bölümüne bak. Bu bölüm önceki paketin tasarımını anlatır.

# 8. Kamera ve oda yaşam döngüsü

## Ayrı koordinat alanları

packages.c artık mag_world_w/h ile oda sınırlarını, mag_view_w/h ile ekranın mantıksal piksel boyutunu ayrı tutar. Oda büyütmek pencereyi veya piksel tamponunu büyütmez. Hareket ve nesne doğrulaması dünya sınırını kullanır; diyalog paneli ve metin sarma ekran boyutunu kullanır.

camera.c kameranın x/y ve takip bayrağını tutar. Takip merkezi karakterin mantıksal kutusudur. Ofset merkez eksi yarım ekran olarak hesaplanır; 0..max(0,oda-ekran) aralığına sınırlanıp floor ile tam piksele alınır. Küçük odada sonuç sıfırdır. Place(CAMERA, x, y) aynı sınırlamayı elle verilen sol üst konuma uygular ve takibi kapatır.

Dünya durumu kamerayla değiştirilmez. MagRoomRect ve sprite çizim noktası dünya koordinatından ofseti çıkarır. PNG kırpma/alpha ve yazılımsal şekil çizicisi geri kalan işi aynen yapar. Derinlik sırası dünya y değerleriyle hesaplanır. Mouse ve kullanıcı UI çağrıları ekran alanında kalır; kamera onlara uygulanmaz. Otomatik genel UI katmanı henüz yoktur.

## Geçiş nasıl uygulanır?

rooms.c oda boyutu ve kurulumunu yönetir. Room bir C fonksiyon işaretçisini bekleyen alana koyar, hemen çağırmaz. Bekleyen istek varken ikincisi reddedilir. Oda kurucusu içinden yeni Room isteği de reddedilir; aynı karede iç içe kurulum oluşmaz. InRoom etkin işaretçiyi karşılaştırır.

GameUpdateAndRender sırası: bağlamı aç; varsa restart/Start çalıştır; bekleyen odayı uygula; kare paketlerini başlat; arka planı temizle; Game çağır; hareket/animasyon/kamera/sahneyi işle; geçici bağlamları kapat. Start'ın seçtiği ilk oda ilk Game'den önce hazırdır. Game sırasında seçilen oda bir sonraki geçerli kareye kalır. Bozuk tamponla çağrıda geçiş tüketilmez.

MagApplyRoom eski nesneleri ve konuşmayı temizler, dünya boyutunu ekran boyutuna döndürür, karakteri devre dışı bırakır, hareket ve animasyon sayaçlarını sıfırlar. Kullanıcı kurucusu oda boyutunu, nesneleri ve Player girişini kurar. Kamera yeni girişe oturur. Stil, hız, sprite bağları, PNG önbelleği ve hikâye saati yeniden kurulmaz. Kullanıcının C statikleri zaten motorun mülkiyetinde değildir.

Giriş karesinde sıfırlanmış yerel GameInput bağlama verilir. Platformun gerçek GameInput verisi değiştirilmez. Böylece kapı tuşunun kenarı ve basılı hareket yeni odada uygulanmaz; sonraki karede platformun normal girdisi devam eder. Yerel adres callback ömrü içinde kullanılır; çıkışta mag_input temizlenir.

Bu tam bir işlem sistemi değildir. Kullanıcı kurucusu başarısız çağrılar yaparsa otomatik geri alma yoktur; C kodunun yan etkilerini genel olarak geri alamayız. İlk sürümde doğrulanmış kurucular ve testler kullanılır. Asenkron içerik, oda durumunu serileştirme, kalıcı nesne kimliği, geçiş efekti ve genel sahne yığını eklenmedi.

## Doğrulama ve maliyet

RoomSize boyut aralığını, mevcut karakterin ve nesnelerin sığıp sığmadığını atamadan önce denetler. Küçültme dışarıda içerik bırakacaksa eski boyut korunur. Kamera güncellemesi O(1), RoomSize O(n), geçiş nesne listesini sayaçla sıfırlar; kurucu maliyeti içeriğe bağlıdır. Yeni görüntü ilk kez kullanılıyorsa mevcut senkron PNG yüklemesi geçiş karesinde yapılır. Önbellekteki görüntü tekrar çözülmez.

camera_room_tests gerçek ekran tamponunda çevrilmiş şekil, PNG nesnesi ve karakter piksellerini kontrol eder. UI ve diyalog sabitliği, sınır/küçük oda, elle kamera, geçersiz ayarlar, ertelenmiş geçiş, tek bekleyen istek, giriş girdi yalıtımı, saat ve hızın korunması, restart önceliği test edilir. camera_example_tests gerçek örneği klavyeyle dolaşır; anahtar, ileri/geri oda geçişi, kamera sınırı ve önbelleğin büyümemesini kontrol eder. Önceki tek oda oyunu room_basics.c ile eski testlerde korunur.

