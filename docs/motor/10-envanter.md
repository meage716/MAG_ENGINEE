# 10 — Enum envanterinin iç yapısı

inventory.c, packages.c içinde birleştirilir. 32 sabit kayıt vardır.
Her kayıt defined, name[25], count, image ve group tutar. Item(type)
doğrudan dizi yuvasını kullanır; tanım sırası veya görünen ad kimliği
belirlemez. 7 ve 23 gibi aralıklı değerler desteklenir. Aynı enum sayısını
iki sembole vermek iki eşya oluşturmaz; aynı kayda erişilir.

Item çağrısı yalnız ilk tanımda defined ve varsayılan adı ayarlar; image=-1
resim bulunmadığını belirtir. TakeItem/UseItem önce tanım ve adet sınırını
denetler. İşlemler başarısızsa adet değişmez. ItemName yerel tampon üzerinde
doğrular; ancak başarılı olunca kopyalar. ItemIcon da yükleme başarılıysa
eski görsel kimliğini değiştirir. Ortak PNG cache kullanılır; 32 yol ve
64 MiB mevcut resim bütçesi envanter ve sahne görselleri arasında ortaktır.

MagResetPackages kayıtları siler. Room geçişleri silmez. Enum değerleri
oturumlar arasında oyun koduyla sabit tutulabilir fakat disk kayıt biçimi
henüz yoktur; değerleri değiştirerek eski kayıt uyumluluğu vaat etmiyoruz.
Tüm işlemler tek oyun iş parçacığı içindir.

Sayfa çizimi 32 kaydı tarayıp sahip olunanların kimliklerini yerel owned
listesine toplar. Her sayfada 8 slot vardır. Silinen/tüketilen türler sonrası
sayfa sınırı düzeltilir; seçilen tür kalmadıysa görünür sayfanın ilk türü
seçilir. MagUIConsumeClick tıklamanın basıldığı koordinatı kullanır;
Button ile aynı karelik tüketim bayrağını paylaşır. Slot ve sayfalama
oyun durumundaki adetleri değiştirmez.

MagItemPicture ortak MagDrawImageScaled çağrısını kullanır. Ölçek,
min(alan/en, alan/boy) değeridir. Resim ortalanır, alpha korunur, en ve boy
aynı çarpanla çizilir. PNG yoksa yer tutucu çizilir.

inventory_tests sınırlar, oda devamlılığı, enum boşlukları, sayfalama,
seçim ve ikon hatasını; ui_tests aynı isimli iki türün farklı kimliklerini
ve HUD davranışını kontrol eder. scaled_example_tests gerçek anahtar alma,
tüketme ve geri dönüş akışını üç karakter ölçeğinde yürütür.
