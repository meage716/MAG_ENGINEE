# 25 — Ortak nesne yaşam döngüsü

## Düzen ve kimlik güvenliği

`core/world_objects.c`, exploration içinden eklenir. Sabit 128 elemanlı
`MagObjectState` dizisi, mevcut fizik/görsel `MagProp` dizisine paraleldir.
Düşman ve kapı bileşenleri aynı yuvaya bağlıdır. Dinamik bellek ayırma yoktur.
Bu sürüm genel ECS veya OOP sistemi kurmaz; ortak yaşam döngüsünü tek yere toplar.

Dışarı verilen int kimlik `seri * 128 + yuva` biçimindedir. Çözümleme önce negatif
kimliği reddeder, sonra `% 128` ile yuvayı bulur; aktiflik ve tam kimlik eşitliği
kontrol edilir. Kullanıcıya bu kodlama sözleşme olarak verilmez.
Seri, süreçte yeniden başlatmada/oda değişiminde sıfırlanmaz. Böylece eski kimlik,
aynı yuva yeniden kullanılsa bile yeni nesneye erişemez. Seri taşmaz: yaklaşık
16,7 milyon tahsisten sonra tahsis açıkça -1 döner. Motoru yeniden açmak yeni
bir süreç başlatır. Kimlik disk kaydı veya deterministik sonuç sayısı değildir.

Remove ilgili düşman durumunu, saldırının o yuvaya vurmuş olma bilgisini, kapıyı,
fizik kutusunu ve nesne durumunu temizler. Düşman sayacı da azaltılır.
Sonraki tahsis ilk boş yuvayı kullanır. `mag_prop_count` en büyük kullanılan
aralığı tutar; kaldırmada diziler kaydırılmaz. Oda sıfırlanırken aralık da sıfırlanır.
Eski testlerdeki özel dizi erişimleri `MagObjectIndex(kimlik)` ile çözümlenir;
oyun tarafındaki çağrılar hâlâ doğrudan kimliği kullanır.

RoomLayout önce bütün veriyi ve görselleri doğrular, kimlik kapasitesini kontrol
eder, sonra nesneleri yayımlar. İsim tablosu yuva yerine oluşturulduğundaki kimliği
saklar. Dolayısıyla kaldırılan `desk` yerine tahsis edilen kutu masa adını çalamaz.

## Ortak çarpışma ve hareket

Sekiz grubun 8x8 simetrik matrisi oda durumudur. Oyuncu hareketi/ölçek kontrolü,
kapıdan giriş kontrolü, düşman oluşturma ve hareketi, hedef hareketi, Place ve
Set(nesne, SCALE) ilgili grup çiftini sorgular. Saldırı engel kontrolü ACTOR grubunu kullanır.
Trigger bileşeni matrise rağmen asla fizik engeli olmaz. Gizlilik ayrı bir görsel
özelliktir; gizlenen katı nesnenin fiziği devam eder.

`MagObjectFits` konumu ve çarpışmayı mutasyon öncesinde kontrol eder.
`world_motion.c` dövüş bileşenlerinin ardından birleştirilir; yaşam süresini ve
hedef taleplerini işler. Hareket, mevcut eksen taramalı `MagMoveEnemy` yordamını
normal nesneler için de kullanır. Yalnız canlı karakterlerde üst sınır görsel
karakter yüksekliğini içerir. Normal eşyanın koordinatı ayak kutusudur.

Hedefe yön vektörü normalize edilir; adım `min(uzaklık, hız * dt)` olur.
X ve Y ayrı taranır; ince engel atlanmaz, itme ve yol bulma yapılmaz.
0,001 piksel toleransında hedefe varış tamamlanır. Hareket/varış talebi düşmanın
varsayılan AI hareketiyle yarışmaz: Stop edilene kadar AI bekler.
Animasyon hareket farkını kullanır; boşta Set(nesne, FACING) ile kaydedilmiş yönü alır.

## Adım sırası ve bölge kenarları

Kullanıcının Game çağrısı önceki adımın giriş/çıkış bilgisini okur ve istek verir.
Exploration oyuncuyu hareket ettirir, nesne hareketi/ömürlerini işler, dövüşü
ilerletir, sonra bölge örtüşmelerini ve karakter animasyonlarını günceller.
Böylece dövüşteki itme de sonraki Game'de bölge sonucuna yansır.
Bölge sorguları durumu tüketmez. Game sonrası eski kenarlar temizlenir;
duraklama yoksa yeni örtüşme ile içeri giriş/çıkış kenarları hesaplanır.
Tamamen atlanan çok ince bölgeler için süpürülmüş algılama henüz yoktur.

Diyalog, mini oyun, oda geçişi ve hit-stop ortak hareket/ömür ilerlemesini durdurur.
Çizim fonksiyonu yaşam süresi veya bölge kenarı değiştirmez. Dünya incelemesi
sadece dünya-kamera dönüşümüyle kutu ve mesafe çizgileri üretir. Etkileşim sınırı
nesne dikdörtgeninden oyuncunun ayak orta noktasına ölçülen uzaklığı gösterir;
yuvarlatılmış sınır yayları noktalı örneklenir.

## Maliyet ve determinizm sınırı

Kimlik çözümleme/sorgular O(1), tahsis en fazla 128 yuva tarar. Place/ölçek
kontrolü O(N), hareketli M nesne için adım O(M*N), bölgeler O(N)'dir.
Mevcut derinlik sıralaması O(N²) kalır. Uzaysal indeks için önce ölçüm gerekir.
İnceleme görünümü nesne başına sabit sayıda çizim üretir ve kapalıyken çalışmaz.
Sabit kapasite, kararlı yuva sırası ve aynı 60 Hz adım korunur; kayan nokta
hesapları için farklı makineler/derleyiciler arasında yeni garanti verilmez.

Prova alan bazlı hash'ine grup matrisi, aktiflik, tür, hedef, hız, yön, ömür,
bölge kenarları ve görünürlük eklendi. Süreç içindeki farklı replay başlangıçlarının
mutlak kimlik serileri bilerek hash dışındadır: önemli olan aynı nesne durumuna
ulaşılmasıdır. Kimlik güvenliği ayrı test edilir. Bu tam kayıt/snapshot formatı değildir.
Yeni dördüncü prova ofiste bölge, araba dönüşü ve inceleme aç/kapat akışıdır.

## Doğrulama

`world_tests.c`: kaldır/yeniden kullan, eski kimlikle mutasyon reddi, oda ve restart
geçersizliği, sonlu değer/sınır kontrolü, hedef varışı, yüksek hızlı ince engel,
grup filtresi, gizli katı nesne, düşman hedefi ve yön animasyonu, otomatik kaldırma,
diyalog/mini oyun duraklaması, ölçekli bölge kontrolü, tekrar etmeyen giriş,
çizim saflığı, isimli nesne kaldırma, seri ve yuva kapasitesi.

`world_example_tests.c` kullanıcı dersindeki gerçek main_game örneğini çalıştırır.
Mevcut bütün paketler aynı normal build'in Debug/Release kontrollerinde kalır.
