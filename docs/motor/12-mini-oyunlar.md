# 12 — Mini oyun çalışma zamanı

core/minigames.c, packages.c içinde UI ve envanterden sonra birleştirilir.
Public API mag.h içindedir. 16 MagMini tanımı tür/zorluk/süre/sonuç ve iki
4×33 belge tamponu tutar. Tek aktif kimlik ile deneme sayacı, seçili parça,
işaret bitleri ve kilit konumu ortak çalışma durumudur. Rastgele üretim,
dosya erişimi ve script çalıştırma kullanılmaz.

MiniGame aynı türü tekrar tanımlamayı idempotent tutar. Ayar fonksiyonları
aktif oyun varken reddedilir. MiniDocuments iki yerel tamponu doğrular;
ikisi de geçerliyse tanıma kopyalar. Böylece bir belgedeki hata diğerini
yarım değiştirmez. Satırlar ASCII büyük harfe çevrilerek strcmp ile
karşılaştırılır. Sonuç 1 kazanma, 2 başarısızlık, 3 vazgeçmedir. Public
sorgu yalnız kendi sonucunu tüketir; MiniStart yeni denemede eski sonucu
sıfırlar. Bu sonucun disk kaydı veya ağ eşitlemesi henüz yoktur.

GameUpdateAndRender kare başındaki MiniActive durumunu mini_frame olarak
saklar. Aktif karede oda değişimi ve Game çağrısı atlanır; dünya için boş
GameInput ve sıfır delta kullanılır. Mini oyun girdi bağlamı yalnız
MagTickMini sırasında geri verilir. Yeni başlatılan mini oyun aynı karede
tick almaz; onu başlatan E tuşu yanlış onaya dönüşmez. Kapanış karesi de
Game çağırmaz, sonuç sonraki karede oyuna teslim edilir. Standart platform
kare başında kenar girdilerini temizler; tutulan hareket tuşu oyun devam
ettiğinde yeniden harekete sebep olabilir. P basma kenarı envantere sızmaz.

Başlangıç Game çağrısının kalan kodunu MiniStart kesemez; C çağrısı normal
olarak döner. O kare sonunda dünya hareketi sıfır delta ile durdurulur.
Daha sonraki karelerde kullanıcı Game kodu tamamen durduğu için kullanıcı
sayaçları da ilerlemez. Motor dışında başlatılmış iş parçacıkları veya dış
ses sistemleri bu paket tarafından durdurulmaz.

Dünya ve HUD çizildikten sonra mini oyunun arka planı bir kez kopyalanır.
Sonraki karelerde aynı framebuffer geri yüklenir; Game içinde çizilmiş özel
Rect/Text öğeleri de korunur. 1280×720×4 = 3,686,400 bayt geçici bellek
kullanır. Başarılı kapanış, başarısızlık, vazgeçme veya restart bunu serbest
bırakır. Ayırma başarısızsa temel dünya yeniden çizilir; Game ilerletilmez,
fakat özel anlık Game çizimleri korunamayabilir. Yüzey boyutu değişirse
arka plan yeniden hazırlanır. Bu ekran kopyası oyun durumunun snapshot veya
save sistemi değildir. Envanter arka plana alınmaz; mini oyun kendi alt
kontrol çubuğunu çizer. UI vurgu rengi ve panel yardımcısı yeniden kullanılır.

Sayaç, platformdan alınan geçerli kare süresini kullanır. Kilit hareketinin
adımı en çok 0.05 saniye uygulanır; uzun karede süre gerçek gelen süre kadar
azalırken hareket sıçramaz. P öncelikle iptal eder; süre biterse E onayından
önce başarısızlık oluşur. Kilit hedefi 35+7*zorluk, toleransı 12-2*zorluk;
hizalama hedefi (zorluk+2*parça)%8 olur. Bunlar ilk paket için açık ve
tekrar edilebilir içerik kurallarıdır, sabit-adımlı deterministik simülasyon
garantisi değildir. Belge ve hizalama kontrolleri basma kenarına dayanır.

minigame_tests gerçek GameUpdateAndRender üzerinden çözümleri ve hata
yollarını yürütür; Game çağrı sayısı/oyuncu konumunun sabit kaldığını,
özel çizimin korunduğunu ve sonucun bir kez tüketildiğini kontrol eder.
minigame_example_tests gerçek örnekte kasa etkileşimini ve tek ödülü
kontrol eder. Diğer paketlerin kümülatif testleri de build.bat üzerinden
Debug ve optimize Release biçiminde çalıştırılır.
