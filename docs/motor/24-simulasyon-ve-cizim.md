# 24 — Simülasyon ve çizim sınırı

[Kullanıcı dersi](../kullanici/README.md) çağrıların sözleşmesini
ve prova aracını anlatır. Bu aşama mevcut kısa API'yi koruyarak motor akışını ayırır.

## Güncelleme

`MagSimulate` içinde giriş bağlanır, başlangıç/yeniden başlatma işlenir, oda geçişi
ve vuruş geri bildirimi güncellenir. Dünya etkinse paket talepleri temizlenir,
Game çalışır ve `MagEndPackages` fizik/dövüş/animasyon/kamera hesabını bitirir.
Envanter seçimi `MagTickInventory`, mini oyun hesabı `MagTickMini` içindedir.
Bu yol hiçbir piksel tamponu istemez.

`MagEndExploration` artık yalnız günceller; `MagDrawExploration` yalnız okur.
Platform hareketinin çizimi de `MagDrawPackages` içine ayrıldı. Envanterin sayfa
ve seçim normalleştirmesi çizimden çıkarıldı. Karakter çizimi hata metni yazmaz;
görsel yükleme/çerçeve ayarı doğrulaması kendi setter'larında kalır.

## Sunum

`Engine_Draw` tamponu bağlar, arka planı ve saklı kullanıcı komutlarını çizer;
dünya, HUD, envanter, mini oyun ve kararma katmanlarını ekler. Sonra tampon/girdi
işaretçilerini bırakır. Game, fizik veya olay tüketme çağrısı içermez.
Son simülasyon girdisinin basış kenarları temizlenmiş kopyası yalnız hover için
okunur. Tekrar çizim seçim veya tıklama üretmez.

Mini oyun arka planının malloc edilmiş tam ekran kopyası kaldırıldı. Dünya
güncellenmediği için mevcut sahne yeniden çizilebilir; yeni piksel alanına çizim
de aynı sonucu üretir. Bu hem ekransız akışı mümkün kılar hem arka plan için
çözünürlüğe bağlı ek bellek ihtiyacını kaldırır.

## Kullanıcı çizim komutları

`draw_commands.c` Game içindeki Clear/Rect/Text/Image çağrılarını kaydeder.
Text en fazla 256 karakterini kopyalar; Rect/Text/Button çağrıları da
aynı sınırdan geçer. Kullanıcı çizimi eski sırayla dünya çiziminden önce oynatılır.
Hazır paket çizimleri listeye kaydedilmez; doğrudan readonly dünya durumunu okur.

Liste sabit 512 kayıttır, yaklaşık 152 KiB tutar; heap ayırmaz. Her etkin Game
başında temizlenir; mini oyun/vuruş duraklamasında son komutlar korunur. Taşmada
komut eklenmez ve hata Error() ile raporlanır. Bunun dışında oyun durumu devam eder.
Gelecekte karmaşık kullanıcı çizimi için ayrı sunum callback'i gerekebilir;
bu aşamada kullanıcıya yeni bir zorunlu fonksiyon yazdırılmadı.

Button'ın hit testi güncellemede çalışır; piksel tamponu şartı kaldırıldı, geçerli
simülasyon girdisi şartı korundu. Resim komutları çizim anında var olan resim
önbelleğini okur; headless çalıştırma henüz asset decode'u tamamen kaldırmaz.

## Ortak sabit adım

`MAG_FIXED_STEP` 1/60 saniyedir. `Engine_Step` doğrudan bu adımı kullanır.
`MagFixedFrames`, kayıt açık/kapalı pencere akışları için aynı birikici ve
MagTimeMerge kenar birleştirmesini kullanır. Adım oluşmadığında giriş tutulur;
birden fazla adımda pressed/released yalnız ilk adıma gider.

Birikici 0.25 saniye ile sınırlandırılır; bir sunumda en fazla 8 adım işlenir.
Seek sırasında 30 adımlık mevcut bütçe korunur. MagTimeStep artık günceller,
MagTimeDraw ulaşılan dünyayı bir kez çizip zaman çubuğunu ekler. F5 sırasında
piksel alanı eski kareye güvenilerek bırakılmaz, mevcut durumdan yeniden çizilir.

`GameUpdateAndRender` eski testlerin dt kontrollü tek adım adaptörüdür. Bu API'nin
varlığı sabit adım garantisinin kapsamını belirler: normal platform Engine_TimeFrame,
yeni toplu araç Engine_Step kullanır. Adaptöre rastgele dt veren dış kod kendi
adım boyutunu seçmiş olur.

## Prova ve testler

`simulation_tests.c` pikseli temizleyip durumu ilerletmeden yeniden çizimi,
headless adımın piksel yazmamasını, düğmelerin bir kez tüketilmesini, envanter
seçimini, mini oyun dondurmasını, çizim kapasite hatasını ve 30/120 sunum hızında
aynı 60 adımlık sonucu kontrol eder. Eski zaman/oda/dövüş testleri aynı build'dedir.

`tools/simulation_probe.c` gerçek örnek oyunu üç senaryoda çalıştırır. İlk
geçişte her adım çizilir, ikinci geçişte çizim çağrılmaz. Her iki geçişte aynı
alan bazlı 64 bit parmak izi hesaplanır. İlk uyuşmazlıkta araç hata verir;
alan tanısı için o noktaya kadar çizimli geçiş yeniden denenir. Bu tanı yeniden
üretilmeyen veya alan sayısı değişen hatalarda sınırlı kalabilir.

`probe_state.c` açık seçili alanları hash'ler; struct padding'i topluca hash'lemez.
Diyalogda yalnız NUL sonuna kadar etkin metin alınır; eski tampon kuyruğu oyun
durumu sayılmaz. Aynı süreçteki oda callback işaretçileri de kapsamdadır; dolayısıyla
hash değerleri süreçler arasında karşılaştırılacak dosya kimlikleri değildir.
Bu bir kriptografik doğrulama, tam snapshot veya bütün kullanıcı değişkenlerinin
kanıtı değildir. Kapsam genişledikçe liste ve testler birlikte güncellenmelidir.

Normal build, Release prova aracını üretir ve `build/simulation_report.txt`
raporuna yazar; uyuşmazlık oyun çıktısının güncellenmesini durdurur. Ölçümde uyku
yoktur; ilk kurulum ve ilk çizim hariç, adım/çizim/parmak izi maliyetleri vardır.
