# 6. Oda hareketi ve etkileşim uygulaması

`core/exploration.c` hazır paketlerin özel verisine erişen bir uygulama parçasıdır; packages.c içinden bir kez birleştirilir. Kullanıcı API'si mag.h içindedir. Tek hareket modu üstten oda hareketidir; eski platform paketi kaldırıldı (mag_platform alanı yalnız kayıt düzeni için duruyor, her zaman false). Genel bir 3D sistem kurulmadı.

## Veri ve matematik

MagProp x/y/genişlik/zemin derinliği/görsel yükseklik/renk saklar. Sabit 128 elemanlı dizi yeniden başlatmada sayaçla temizlenir. Kimlik dizi indeksidir. Silme ve kalıcı nesne kimliği henüz yok; Restart sonrası eski indeksleri saklamak yanlış olur.

WASD ve ok eksenleri -1..1 aralığına sınırlanır. İki eksen birden sıfır dışındaysa 1/sqrt(2) ile çarpılır. Seçilen hız ve dt ile yer değiştirme hesaplanır. MagMoveFeet karakterin alt 8 pikselini (karakter daha kısaysa bütün yüksekliğini) zemin kutusu olarak kullanır. Önce x, sonra y boyunca tarama yapar: başlangıç ve hedef arasındaki ilk sınırda durur. Böylece yalnız son konuma bakan örtüşme testinin ince engelleri atlama problemi önlenir. Eksen sırasından ötürü köşe davranışı yönlere göre farklı olabilir; tam fizik çözümü değildir. Başlangıç örtüşmeleri çözülmez.

## Derinlik çizimi

Nesneler y+depth anahtarıyla kararlı ekleme sıralamasına girer. Karakter, ayak çizgisine göre araya çizilir. Eşit nesne derinlikleri ekleme sırasını korur; eşitlikte karakter öne gelir. Prop görüntüsü y-height noktasından başlar; çarpışma kutusu y..y+depth aralığında kalır. Sıralama en kötü O(n²), çarpışma O(n), görünür çizim piksel alanıyla orantılı. 128 sınırı iş miktarını sınırlar; performans garantisi/ölçümü sayılmaz.

## Girdi tüketimi ve konuşma

E tuşu Win32 eşlemesi, GameInput, kare hazırlama ve odak temizleme listelerine eklendi. MagBeginExploration önce konuşmanın açık olup olmadığını kaydeder; E/Space ile kapatsa bile o kareyi modal tutar. Interact menzil karesini karşılaştırır, ilk uygun çağrı tek E olayını tüketir. Say metni 256 baytlık iç diziye kopyalar ve aynı karede hareketi durdurur. Böylece açma ve kapama için tek tuş olayının iki kez kullanılması önlenir.

Say bir kuyruk veya tam diyalog ağacı değildir. Açık metin varken yeni metin reddedilir. Geliştiricinin kendi simülasyon değişkenlerini durdurmak için Talking sorgulaması gerekir. Panel sahneden sonra çizilir; normal Game çizimi halen sahneden öncedir.

## Testler

exploration_tests gerçek renderer/adaptör/paketleri birlikte çalıştırır. Hızın vektör uzunluğunu ve hem arkada hem önde aynı pikselin rengini denetler. Çarpışma testi 10000 hızla bir karede masayı geçme girişiminde sınırda kalmayı doğrular. Oda örneği klavyeyle oynanır; test nesne konumuna ışınlanarak sonucu üretmez. 
