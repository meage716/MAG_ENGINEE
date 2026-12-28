// GENERATED from api/catalog.inc.
#ifndef MAG_GENERATED_ADVANCED_H
#define MAG_GENERATED_ADVANCED_H
// Simülasyonun görsel saatini milisaniye olarak okur.
// Start veya Game; saati okur, ilerletmez. | Mevcut saat, tam sayı milisaniye.
i64 VisualTime(void);
// İş kimliğinin halen etkin olup olmadığını sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Scheduled(int job);
// Taşmayı denetleyerek iki i64 değeri toplar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool CheckedAdd(i64 a, i64 b, i64* result);
// Taşmayı denetleyerek iki i64 değeri çarpar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool CheckedMul(i64 a, i64 b, i64* result);
// Sıfıra bölme ve i64 taşmasını denetleyerek böler.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool CheckedDiv(i64 a, i64 b, i64* result);
// GAME sayacını tam sayı oranıyla ölçekler.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ScaleValue(int id, i64 numerator, i64 denominator);
// Kayıtların ait olduğu oyunun kararlı adını belirler.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool SaveIdentity(const char* identity);
// Kayıt/yükleme işlem durumunu arayüz için okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Motorun tuttuğu metin; değiştirme/free etme. Sonraki işlem değiştirebilir; hata yoksa boş metin.
const char* SaveStatus(void);
// Arka plan rengini ayarlar ve temizleme komutu verir.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Dönüş yok.
void Background(u32 color);
// Oyuncuya eski sabit düzenli PNG sprite sayfasını bağlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool PlayerSprite(const char* file);
// Oyuncuya .animag animasyon tanımını bağlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool PlayerAnimation(const char* file);
// Canlı düşmana .animag animasyon tanımını bağlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool EnemyAnimation(int enemy, const char* file);
// Hazır vuruş hissi ayarını seçer.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool HitFeel(MagHitFeel preset);
// Vuruş kaynaklı kamera etkisini açar veya kapatır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Dönüş yok.
void HitCamera(bool enabled);
// Eski sprite sayfasındaki bir kare boyutunu belirler.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool FrameSize(int width, int height);
// Eski sprite animasyonunun saniyedeki kare sayısını ayarlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool AnimationSpeed(f32 frames_per_second);
// Nesneye PNG görseli bağlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool PropSprite(int object, const char* file);
// Bu adım WASD/oklarla yürüme isteğini etkinleştirir.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Walk(void);
// Bu adım Shift ile koşabilme isteğini etkinleştirir; Walk ile birlikte kullanılır.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Run(void);
// Oyuncu kutusunun verilen dikdörtgenle çakışmasını sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Hit(f32 x, f32 y, f32 width, f32 height);
// Odanın ortak haritadaki başlangıç konumunu ayarlar.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool RoomPosition(f32 x, f32 y);
// Odaya 32 piksel sınır duvarı ekler; yeterli alan gerekir.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Dönüş yok.
void RoomWalls(void);
// Oda geçişinin kararma süresini milisaniye cinsinden ayarlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool RoomFade(int milliseconds);
// Kamerayı verilen sürede hedef konuma doğrusal kaydırır (ara sahne); Get(CAMERA, MOVING) sürerken 1.
// Oyun sırasında; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool CameraPan(f32 x, f32 y, int milliseconds);
// Ara sahne kilidi: açıkken PlayerControl oyuncuya girdi vermez ve kullanım kapalıdır.
// Oyun sırasında; tek ana iş parçacığı. | Her zaman true.
bool Cutscene(bool active);
// Ara sahneyi oynatır (Sinematik rolünde kurulan zaman çizelgesi). Sürerken oyuncu kilitlidir ve oyunun arayüzü gizlidir; atlanınca da aynı sonuca varır.
// Olay ve Game içinde; Start'ta açılış sahnesi için de. | Sahne başladıysa true; bilinmeyen içerikte ya da başka sahne sürerken false.
bool Cinema(const char* scene);
// Ara sahne sürüyor mu? Olayda: wait until !CinemaActive().
// Her zaman; salt sorgu. | Sürüyorsa true.
bool CinemaActive(void);
// Süren ara sahneyi atlar: kalan işaretler (olay, bayrak, eşya, yürüyüşün sonu, müzik) sırayla uygulanır; seçim ve konuşmada durur.
// Olay ve Game içinde. | Atladıysa true; sahne yoksa ya da seçim bekliyorsa false.
bool CinemaSkip(void);
// Süren ara sahnenin geçen süresi.
// Her zaman; salt sorgu. | Milisaniye; sahne yoksa 0.
int CinemaTime(void);
// Motor koleksiyonunun öğe sayısı: oda nesneleri, canlı düşmanlar, kapılar, alanlar ya da eldeki eşyalar.
// Oyun sırasında; tek ana iş parçacığı. | Öğe sayısı; geçersiz türde 0.
int Collection(int kind);
// Motor koleksiyonunun index sırasındaki öğesi: nesne tutamacı ya da (envanterde) eşya kimliği.
// Oyun sırasında; tek ana iş parçacığı. | Tutamaç ya da eşya kimliği; aralık dışında -1.
int CollectionAt(int kind, int index);
// Konuşan karakterle Say: adı panelin üstünde, portresi solda; {mood ad} duyguyu değiştirir.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz karakter, işaret veya açık konuşmada false.
bool SayAs(const char* character, const char* text);
// Daktilo hızı: konuşma ve Say metni harf harf açılır; E önce sayfayı tamamlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; aralık dışında false.
bool TextSpeed(int characters_per_second);
// Konuşma ya da Say sayfası daktiloyla hâlâ yazılıyorsa true.
// Motorun ana iş parçacığında salt sorgu. | Yazılıyorsa true; tamam ya da konuşma yoksa false.
bool TextTyping(void);
// Projedeki fontu yükler ve tutamacını verir (TTF/OTF ya da resimden font; yedek zinciriyle).
// Kurulum ya da oyun sırasında; tek ana iş parçacığı. | Tutamaç (0 pixel); bulunamaz ya da yüklenemezse -1.
int Font(const char* name);
// Text, Say ve konuşmanın varsayılan fontu (karakterin kendi fontu yoksa).
// Start içinde ya da oyun sırasında; tek ana iş parçacığı. | Başarıda true; font yüklenemezse false.
bool FontDefault(const char* name);
// Verilen fontla metin çizer; eksik harf yedek fonttan.
// Game içinde; her karede yeniden. | Dönüş yok.
void TextFont(int font, f32 x, f32 y, u32 color, const char* text);
// Metnin en geniş satırının piksel genişliği (kerning dahil); çizimden bağımsız.
// Her zaman; salt sorgu. | Genişlik, piksel.
int TextMeasure(int font, const char* text);
// Fontun ve yedeklerinin çizemediği ilk harf (Unicode kod noktası).
// Her zaman; salt sorgu. | Kod noktası; hepsi varsa 0.
int FontMissing(int font, const char* text);
// Oyunun dilini seçer: lang/<kod>.tsv çevirileri (diyalog, seçenek, karakter, eşya, motor metinleri) ve motorun yerleşik Türkçe/İngilizce metinleri.
// Start içinde ya da konuşma kapalıyken; tek ana iş parçacığı. | Başarıda true; dosya yoksa (en ve tr dışında), kod geçersizse ya da konuşma açıkken false.
bool Language(const char* code);
// Etkin dil kodu; kaynak metinlerde boş.
// Her zaman; salt sorgu. | Dil kodu ya da boş metin.
const char* LanguageCurrent(void);
// Kimliğin etkin dildeki çevirisi; yoksa fallback. Betik ve C metinleri için (ör. ui/kapi_kilitli).
// Her zaman; salt sorgu. | Çeviri ya da fallback.
const char* Tr(const char* id, const char* fallback);
// Veriyle tanımlı UI ekranını açar (editörde düzenlenen MAG_SCREEN dosyası); en üstteki ekran girdiyi alır.
// Start ya da oyun sırasında; tek ana iş parçacığı. | Başarıda true (zaten açıksa da); bilinmeyen ya da bozuk ekranda false.
bool Screen(const char* ui);
// Ekranı kapatır; boş metin en üsttekini kapatır.
// Oyun sırasında. | Kapandıysa true.
bool ScreenClose(const char* ui);
// Ekran açık mı.
// Her zaman; salt sorgu. | Açıksa true.
bool ScreenShown(const char* ui);
// Bu karede en üst ekranda adıyla etkinleşen düğme ya da öğe.
// Game içinde. | Bu karede etkinleştiyse true.
bool ScreenButton(const char* name);
// Oyundan çıkış ister; platform döngüsü kapanır (editörde önizleme durur). UI quit eylemi aynı işi yapar.
// Oyun sırasında; tek ana iş parçacığı. | Her zaman true.
bool QuitGame(void);
// Nesneyi kayıt noktası yapar: kullanınca kayıt yuvaları açılır (@ui.saves yoksa 1. yuvaya kaydeder). Bedel eşyası verilirse her kayıt bir adet harcar.
// Oda kurulurken ya da oyun sırasında; tek ana iş parçacığı. | Başarıda true.
bool SavePoint(int object, int cost_item);
// Şu an kayıt yapılabilir mi: save_anywhere false ise yalnız kullanılan kayıt noktasındayken true.
// Her zaman; salt sorgu. | Kayıt serbestse true.
bool SaveAllowed(void);
// Odaya bu oyunda girildi mi. Harita ekranı (map öğesi) gezilen odaları ve kapıyla bilinenleri bundan çizer.
// Her zaman; salt sorgu. Kayda girer. | Girildiyse true.
bool RoomVisited(int room);
// Eşyanın page satırlarını belge okuyucuda açar; okuyucu açıkken oyun girdisi durur (E sonraki sayfa, Sol önceki, P kapatır).
// Oyun sırasında; tek ana iş parçacığı. | Açıldıysa true.
bool ReadDocument(int item);
// İki eşyayı birleştirir: tarif eşya dosyasında (combine @item.b @item.c); ikisinden birer adet harcanır, sonuç eklenir.
// Oyun sırasında; tek ana iş parçacığı. | Sonuç eşyası; yoksa -1.
int Combine(int a, int b);
// Nesneyi gizlenme noktası yapar: E ile saklanılır, E ile çıkılır. Saklanan oyuncuyu düşmanlar görmez, izlemez, vurmaz; oyuncu yürümez ve çizilmez.
// Oda kurulurken ya da oyun sırasında; tek ana iş parçacığı. | Başarıda true.
bool HideSpot(int object);
// Odanın tilemap katmanında dünya noktasındaki hücreyi okur (tileset hücre numarası).
// Oyun sırasında; tek ana iş parçacığı. | Hücre numarası (satır * sütun sayısı + sütun); boş hücre, harita dışı, bilinmeyen katman ya da tilemap yoksa -1.
int TileAt(const char* layer, f32 x, f32 y);
// Odanın tilemap katmanında dünya noktasındaki hücreyi oyun sırasında değiştirir (kapı açmak, duvar yıkmak).
// Oyun sırasında; tek ana iş parçacığı. | Başarıda true.
bool SetTile(const char* layer, f32 x, f32 y, int tile);
// Oyuncunun ayağı tilemap merdiven hücresinde mi (merdivende yalnız dikey ve yavaş yürünür).
// Oyun sırasında; tek ana iş parçacığı. | Merdivendeyse true.
bool Climbing(void);
// Oyuncu şu an saklanıyor mu.
// Her zaman; salt sorgu. Kayda girer. | Saklanıyorsa true.
bool Hidden(void);
// Kovalama başlatır: düşman oyuncuyu nerede olursa olsun izler. Kaçış: süre dolması, görülmeden 3 sn saklanmak, odadan çıkmak (oda kaydında kaçış alanı da). Yakalanma: düşman yetişir ya da gözü önünde saklanılır.
// Oyun sırasında; tek ana iş parçacığı. | Başladıysa true.
bool Chase(int enemy, int milliseconds);
// Son kovalamanın durumu.
// Her zaman; salt sorgu. Kayda girer. | 0 yok, 1 sürüyor, 2 kaçıldı, 3 yakalandı.
int ChaseStatus(void);
// Düşük iç çözünürlük: dünya katmanı (temizleme, Game çizimleri, oda, nesneler, karakterler) her size x size blok tek mantıksal piksel olacak biçimde çizilir; tam sayı katlı büyütme. Arayüz etkilenmez.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; aralık dışında false.
bool PixelSize(int size);
// Kenarları karartır (merkezden uzaklığın karesiyle); köşelerde yüzde kadar kararma.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; geçersiz değerde false.
bool Vignette(int percent);
// Film greni: mantıksal piksel başına deterministik gürültü (adım sayacına bağlı; aynı adım aynı desen, kayıt ve geri sarma sapmaz).
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; geçersiz değerde false.
bool Grain(int percent);
// Renk LUT'u ile renk düzenleme. LUT görseli S*S x S şerittir (x = mavi*S + kırmızı, y = yeşil; S 2..64); renk üç doğrusal örneklenir ve yüzde oranında karıştırılır.
// Her zaman; görsel ilk kullanımda yüklenir. Kayda girer. | Başarıda true; görsel yoksa ya da şerit ölçüsü yanlışsa false.
bool ColorGrade(int image, int percent);
// Hazır parçacık yayıcısı başlatır: PARTICLES_DUST, PARTICLES_RAIN, PARTICLES_SNOW, PARTICLES_FOG (ekran boyunca ortam), PARTICLES_EMBERS, PARTICLES_SMOKE (noktadan sürekli), PARTICLES_SPARKS ve PARTICLES_DEBRIS (bir kez patlama). Parçacıklar durum tutmaz; konumlar yayıcının tohumu ve yaşından hesaplanır, kayıt ve geri sarma sapmaz.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Yayıcı kimliği 0..15; hazır, değer ya da yer geçersizse -1.
int Particles(int preset, f32 x, f32 y, int milliseconds);
// Yayıcıyı durdurur; -1 hepsini durdurur.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; bilinmeyen yayıcıda false.
bool StopParticles(int id);
// Oda geçişinin biçimi: TRANSITION_FADE (karar), TRANSITION_WIPE (perde), TRANSITION_IRIS (oyuncunun çevresinde daralan daire), TRANSITION_PIXEL (pikselleşip kararır). Süre RoomFade ile.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; bilinmeyen biçimde false.
bool RoomTransition(int style);
// Odanın karanlığı: dünya katmanı (1 - yüzde) ile çarpılır; ışıklar aldığını geri verir. Karanlıkta düşmanların görüşü oyuncunun bulunduğu yerin ışığıyla kısalır (en az %25).
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; aralık dışında false.
bool Darkness(int percent);
// Nesneye (ya da PLAYER) ışık bağlar; ışık onu izler. Karanlığın aldığını rengiyle ve (1 - uzaklık/yarıçap)^2 düşümüyle geri verir.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; nesne yoksa, değer geçersizse ya da 64 ışık doluysa false.
bool Light(int object, f32 radius, u32 color);
// Nesnenin (ya da PLAYER) bulunduğu yerden ses çıkarır: yarıçap içindeki bekçi ve devriyeler duyar ve sesin geldiği yere bakmaya gider.
// Oyun sırasında; ses aynı ya da sonraki davranış adımında işlenir. | Ses kuyruğa girdiyse true; saklanan oyuncu, geçersiz değer ya da adımda 8 sesten fazlası false.
bool Noise(int object, f32 radius);
// Bekçi ya da devriye son davranış adımında bir ses duydu mu.
// Her zaman; salt sorgu. Kayda girer. | Duyduysa true.
bool Heard(int object);
// Oyunun istediği gerilim. Geçerli gerilim hedefe akar (yukarı 40/sn, aşağı 20/sn); yönetmen açıksa hedef ikisinin büyüğüdür.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Başarıda true; aralık dışında false.
bool Tension(int percent);
// Geçerli gerilim.
// Her zaman; salt sorgu. Kayda girer. | 0..100.
int TensionLevel(void);
// Ana müziğe gerilim katmanı ekler: aynı konumda döngüde çalar, gerilim eşiği geçince 1 saniyede açılır, altına inince kapanır.
// Oyun sırasında; tek ana iş parçacığı. Kayda girer. | Başarıda true; ses yoksa, eşik geçersizse, 4 katman ya da 16 ses doluysa false.
bool MusicLayer(int sound, int from);
// Müziğin üstünde bir kez çalan vurgu (bulundun, kapı açıldı): tempolu müzikte bir sonraki vuruşta başlar, çalarken müzik kısılır.
// Oyun sırasında; tek ana iş parçacığı. Kayda girer. | Başarıda true; ses yoksa ya da 16 ses doluysa false.
bool Stinger(int id);
// Dünyadaki bir noktada bir kez ses çalar: oyuncuya uzaklık düzeyi, yön sol/sağ kanalı belirler.
// Oyun sırasında; tek ana iş parçacığı. Kayda girer. | Başarıda true; ses yoksa, konum sonlu değilse ya da 16 ses doluysa false.
bool SoundAt(int id, f32 x, f32 y);
// Çalan müziğin kaçıncı vuruşta olduğunu söyler (döngü başında sıfırlanır); oyunu müzikle eşlemek için.
// Her zaman; tek ana iş parçacığı. | Vuruş sırası; müzik yoksa ya da parçanın tempo kaydı yoksa -1.
int MusicBeat(void);
// Deterministik gerilim yönetmeni: kovalama, arayan ya da ses duyan bekçi, yakın düşman, düşük can ve karanlıktan gerilim hesaplar; birikim, doruk (en çok 5 sn) ve dinlenme (8 sn) evreleriyle tempo verir.
// Her zaman; tek ana iş parçacığı. Kayda girer. | Her zaman true.
bool Director(bool enabled);
// Yönetmenin evresi.
// Her zaman; salt sorgu. Kayda girer. | 0 kapalı, 1 birikim, 2 doruk, 3 dinlenme.
int DirectorPhase(void);
// Etkin mini oyunu sonuçla bitirir (ortak sözleşme): kazanıldı ya da kaybedildi. Özel (custom) mini oyun kendi olay fonksiyonundan çağırır.
// Mini oyun sürerken; tek ana iş parçacığı. | Bittiyse true.
bool MiniFinish(int id, bool won);
// Etkin mini oyunun kimliği.
// Her zaman; salt sorgu. | Kimlik 0..15; yoksa -1.
int MiniCurrent(void);
// Özel (MINI_CUSTOM) mini oyunun olay fonksiyonunu bağlar: mini oyun sürerken her karede çalışır, ekranı çizer, MiniFinish ile biter. Veride: type custom + event Ad.
// Kurulumda; mini oyun açıkken değil. | Bağlandıysa true.
bool MiniEvent(int id, const char* name);
// Yakındaki kapıyı kullanarak bağlı odaya geçiş ister.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Travel(int door);
// Nesnenin son hedefe ulaşıp ulaşmadığını sorgular; tüketmez.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Arrived(int object);
// İki grubun çarpışmasını simetrik olarak ayarlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool CollisionBetween(MagGroup a, MagGroup b, bool enabled);
// Son tamamlanan adımda oyuncu bölgeye girdi mi sorgular; tüketmez.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Entered(int trigger);
// Son tamamlanan adımda oyuncu bölgeden çıktı mı sorgular; tüketmez.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Exited(int trigger);
// Yakın nesnede E basışını değerlendirir ve kabul edilirse tüketir.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Interact(int object);
// Enum kimlikli eşya tanımı oluşturur veya mevcut kimliği döndürür.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Eşya kimliği; hatada -1.
int Item(int type);
// Eşya tanımını .mag dosyasından yükler; adet korunur.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ItemData(int type, const char* file);
// Hazır envanterin eşya açıklamasını ayarlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ItemDescription(int item, const char* text);
// Hazır envanterin eşya adını ayarlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ItemName(int item, const char* name);
// Eşyaya PNG ikon bağlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ItemIcon(int item, const char* file);
// Eşyanın envanter kategorisini belirler.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ItemGroup(int item, MagItemGroup group);
// Hazır arayüzün vurgu rengini ayarlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Dönüş yok.
void UIAccent(u32 color);
// Enum türüyle bir mini oyun tanımlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MiniGame(int id, MagMiniType type);
// Mini oyunun zorluğunu 1..5 arasında ayarlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MiniDifficulty(int id, int level);
// Mini oyunun süre sınırını milisaniye olarak belirler; 0 sınırsızdır.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MiniTime(int id, int milliseconds);
// Belge karşılaştırmanın iki metin sütununu tanımlar.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MiniDocuments(int id, const char* left, const char* right);
// Herhangi bir mini oyun açık mı sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool MiniActive(void);
// Bu adım ayarlı saldırı/kaçınma girişlerini işler.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Fight(void);
// Fareyle saldırı yönlendirmesini açar/kapatır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Dönüş yok.
void AimMouse(bool enabled);
// Konumu uygun yeni düşman oluşturur.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Geçerli kimlik; hata veya bulunamama halinde -1.
int Enemy(f32 x, f32 y);
// Düşmanın yenildiği bilgisini bir kez okur ve tüketir.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool EnemyDefeated(int enemy);
// Eylemin bağlı olduğu tuşu okur; ayar ekranı için.
// Start veya Game. | KEY_ değeri; eşleme yoksa -1.
int BoundKey(int action);
// Mevcut Game çağrısının etkin saniye adımını okur.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
f32 DeltaTime(void);
// İki tuş veya eylemden -1/0/1 yön ekseni üretir.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
f32 Axis(int negative, int positive);
// Arka plan temizleme çizim komutu üretir.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Clear(u32 color);
// Boyutları açık verilen düğme çizer ve basılmasını sorgular.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Button(f32 x, f32 y, f32 width, f32 height, const char* label);
// PNG görselini yükler; kart, masa ve parti oyunları odasız çizer.
// Start içinde (ilk yükleme dosyayı çözer); aynı ad aynı tutamacı döndürür. | Görsel tutamacı (0 ve üzeri); bulunamazsa ya da sınır dolarsa -1 ve Error().
int ImageLoad(const char* file);
// Görselin piksel genişliği.
// Her zaman; salt sorgu. | Genişlik, piksel; geçersiz tutamaçta 0.
int ImageWidth(int image);
// Görselin piksel yüksekliği.
// Her zaman; salt sorgu. | Yükseklik, piksel; geçersiz tutamaçta 0.
int ImageHeight(int image);
// Görselin tamamını verilen dikdörtgene ölçekleyerek çizer.
// Game içinde; her karede yeniden. | Dönüş yok.
void DrawImage(int image, f32 x, f32 y, f32 width, f32 height);
// Sonraki çizimlerin (Rect, Text, görsel) saydamlığını verir; adımın sonuna kadar geçerlidir.
// Game içinde; çizimden önce. | Dönüş yok.
void DrawOpacity(int percent);
// Görselin bir parçasını ölçekleyerek çizer (dokuz parça panel, sayfa karesi).
// Game içinde; her karede yeniden. | Dönüş yok.
void DrawImagePart(int image, int sx, int sy, int sw, int sh, f32 x, f32 y, f32 width, f32 height);
// Dikdörtgene bu adımda tıklandı mı; alan botların hedefi de olur.
// Game içinde; tıklanabilir her şey için her karede yeniden. | Bu adımda alana basıldıysa true; tıklama bir kez sayılır.
bool ClickArea(f32 x, f32 y, f32 width, f32 height);
// Değeri alt/üst sınırlara sıkıştırır.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
f32 Clamp(f32 value, f32 minimum, f32 maximum);
// İki dikdörtgenin kesişmesini sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Overlap(f32 ax, f32 ay, f32 aw, f32 ah, f32 bx, f32 by, f32 bw, f32 bh);
// Betik zamanlı olaylarını ve Game fonksiyonunu ortak bütçeyle çalıştırır.
// C Game içinde adım başına bir kez. | Başarıda true; yüklü/etkin betik yoksa veya yürütme hatasında false.
bool ScriptStep(void);
// İçerik listesindeki karakter, konuşma ve görevleri yükler.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool Narrative(void);
// Konuşmanın açık olduğunu sorgular.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Koşul sağlanıyorsa true, aksi halde false.
bool TalkActive(void);
// Zorunlu seçim beklenip beklenmediğini sorgular.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Koşul sağlanıyorsa true, aksi halde false.
bool TalkWaiting(void);
// Metnin sonraki sayfasına veya düğümüne geçer.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool TalkNext(void);
// Konuşmayı kapatır.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool TalkCancel(void);
// Geçerli düğüm anahtarını okur.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Motorun tuttuğu düğüm anahtarı; konuşma yoksa boş metin.
const char* TalkNode(void);
// Seçeneğin koşullarını yeniden denetleyip etkilerini atomik uygular.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool Choose(const char* key);
// Seçeneğin koşullarını durumu değiştirmeden sorgular.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Koşul sağlanıyorsa true, aksi halde false.
bool ChoiceAvailable(const char* key);
// Görünür seçenek sayısını verir.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Görünür seçenek sayısı; konuşma yoksa 0.
int ChoiceCount(void);
// Görünür seçeneğin anahtarını okur.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Motorun tuttuğu anahtar; geçersiz sırada boş metin. Değiştirme/free etme.
const char* ChoiceAt(int index);
// Ses kimliğine WAV dosyası bağlar. project.mag içindeki sound kayıtları bunu kendiliğinden yapar.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool SoundData(int id, const char* file);
// UI grubunda bir kez ses çalar; konuşma saatinden bağımsızdır.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool UISound(int id);
// Ortam grubunun döngülü parçasını değiştirir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool Ambience(int id);
// Grubun sesini verilen sürede hedef seviyeye taşır.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool FadeAudio(int bus, int percent, int milliseconds);
// Oyuncuda klibi baştan oynatır; once klibi bitince otomatik harekete döner.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool PlayClip(int clip);
// Manuel once klibinin sonrasına tek geçiş ekler.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool QueueClip(int clip);
// Manuel klip denetimini bırakır.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | Dönüş yok.
void StopClip(void);
// Manuel klibin tamamlanmasını bir kez tüketir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool ClipDone(void);
// Oyuncunun animasyon kare işaretini bir kez tüketir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool AnimationEvent(int id);
// Düşmana tanımlı bir klibi manuel oynatır.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool EnemyClip(int enemy, int clip);
// Düşmanın animasyon işaretini bir kez tüketir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool EnemyAnimationEvent(int enemy, int id);
// Nesneyi fizik gövdesi yapar (oyuncu iter, Push fırlatır); 0 kütle gövdeyi kaldırır.
// Start, oda kurucusu veya Game. | Başarıda true; geçersiz nesne ya da kütlede false.
bool Body(int object, f32 mass);
// Gövdeye hız ekler (fırlatma); kütleye bölünür, sürtünme yavaşlatır.
// Olay veya Game. | Başarıda true; gövde değilse ya da sabit gövdede false.
bool Push(int object, f32 vx, f32 vy);
// Alanı çukur yapar: ayağı alana giren oyuncu düşer, hasar alır ve son güvenli yerine döner.
// Start, oda kurucusu veya Game. | Başarıda true; alan değilse ya da odada 32 çukur varsa false.
bool Pit(int area, int damage);
// Nesneyi kırılabilir yapar: vuruş, HitLine ve Damage canını azaltır; bitince kırılır ve çarpışması kalkar.
// Start, oda kurucusu veya Game. | Başarıda true; uygun olmayan nesnede ya da odada 64 kırılabilir nesne varsa false.
bool Breakable(int object, int health);
// Düşmanın kaçış yoluna bir durak ekler: oyuncu yarıçapa girince sıradaki durağa koşar.
// Start, oda kurucusu veya Game. | Başarıda true; durak oda dışındaysa ya da yolda 16 durak varsa false.
bool Flee(int object, f32 x, f32 y, f32 radius);
// Statın ya da özelliğin güçlenmelerle birlikte şimdiki değerini verir.
// Her aşamada. | Güçlenmiş değer; statı olmayan nesnede 0.
f32 Stat(int object, int property);
// Statı ya da özelliği bir süre yüzdeyle artırır ya da azaltır (hız, saldırı gücü, kalkan, yavaşlatma).
// Game veya kayıtlı olay içinde. | Başarıda true; güçlenmeyen özellikte, düşman olmayan nesnede ya da geçersiz değerde false.
bool Boost(int object, int property, int percent, int milliseconds, int source);
// Bir karakterin ötekine vurmasını sağlar: hedefin direnci düşülür, can çalma işler, hedef hits koleksiyonuna eklenir.
// Game veya kayıtlı olay içinde. | Verilen hasar; hedef ölü, teslim olmuş, dokunulmaz ya da girdi geçersizse 0.
int Strike(int attacker, int target, int amount, int type);
// Dairenin içindeki düşmanlara ve kırılabilir nesnelere vurur ya da onları yalnız bulur (patlama, girdap, kalkan darbesi).
// Game veya kayıtlı olay içinde. | Dairedeki hedef sayısı.
int HitCircle(f32 x, f32 y, f32 radius, int damage);
// Sıçrayan vuruşun bir sonraki hedefini bulur: nesneye en yakın, bu vuruşta henüz vurulmamış düşman.
// Game veya kayıtlı olay içinde. | Düşmanın kimliği; yoksa -1.
int NextTarget(int object, f32 radius);
// İki nesne arasına kısa süreli bir çizgi çizer (elektrik, ışın, zincir); nesneler hareket ederse çizgi de uzar.
// Game veya kayıtlı olay içinde. | Başarıda true; görsel ya da nesne yoksa false.
bool Beam(const char* image, int from, int to, int milliseconds);
// Karakteri sersemletir: süre bitene kadar yürüyemez ve vuramaz.
// Game veya kayıtlı olay içinde. | Başarıda true; ölü, teslim olmuş ya da düşman olmayan nesnede false.
bool Stun(int object, int milliseconds);
// Karakteri bir nesneden uzağa savurur; eksi uzaklık ona doğru çeker (girdap, kanca).
// Game veya kayıtlı olay içinde. | Başarıda true.
bool Knockback(int object, int from, f32 distance);
// Oyuncunun yeteneğini kullanır: hakkı ve bedeli düşer, klibi ve olayı çalışır.
// Game veya kayıtlı olay içinde. | Kullanıldıysa true; hak yoksa, bedel yetmiyorsa ya da oyuncu o an kullanamıyorsa false.
bool UseAbility(int ability);
// Yeteneğin şu an kullanılabilecek hak sayısını verir.
// Her aşamada. | Hak sayısı; kapalı ya da bilinmeyen yetenekte 0.
int AbilityCharges(int ability);
// Sıradaki hakkın dolmasına kalan süreyi verir.
// Her aşamada. | Milisaniye; haklar doluysa 0.
int AbilityTime(int ability);
// Yeteneği açar ya da kapatır (hikâyede kazanılan güç).
// Start, Game veya kayıtlı olay içinde. | Yetenek varsa true.
bool SetAbility(int ability, bool enabled);
// Yeteneğe hak geri verir (öldürünce yenilenen beceri).
// Game veya kayıtlı olay içinde. | Başarıda true; kapalı yetenekte false.
bool AbilityGive(int ability, int charges);
// Bölgenin düzeyini verir (çürüme, tehlike, kuşatma): değeri kaç eşiği geçtiyse o sayı.
// Her aşamada. | 0 (ilk eşiğin altı) .. eşik sayısı; bölge yoksa 0.
int RegionLevel(int region);
// Bölgenin değerinin değişme hızını ayarlar: 0 durdurur, 100 olağan, 200 iki katı.
// Game veya kayıtlı olay içinde. | Bölge varsa ve yüzde sınırdaysa true.
bool RegionRate(int region, int percent);
// Bulunulan odanın bölgesini verir.
// Her aşamada. | REGION_AD numarası; oda bir bölgede değilse -1.
int RoomRegion(void);
// Oyuncuyu bulunduğu odanın öteki yüzüne (aynadaki hâline) geçirir; öteki yüzdeyse geri getirir.
// Oyun sırasında; genellikle aynanın use olayında. | Geçiş başladıysa true; odanın öteki yüzü yoksa, konuşurken ya da geçiş sürerken false.
bool OtherSide(void);
// Genişlikli düz çizgi boyunca düşmanlara vurur: içlerinden geçer, engel keser (mızrak, ışın gibi oyuna özgü saldırılar için).
// Game veya kayıtlı olay içinde. | Vurulan düşman sayısı; geçersiz girdide 0.
int HitLine(f32 x0, f32 y0, f32 x1, f32 y1, f32 width, int damage);
// Oyuncuda, düşmanda ya da oda kaydı anim olan nesnede adlı klibi baştan oynatır; boş ad durdurur.
// Start, oda kurucusu, olay veya Game. | Başarıda true; animasyonsuz nesne ya da bilinmeyen klip adında false.
bool PlayAnimation(int object, const char* name);
// İnceleme kutusu: bir nesneye bakınca çıkan, konuşanı ve portresi olmayan küçük yazı kutusu.
// Olay veya Game. | Başarıda true; boş, 1023 bayttan uzun ya da geçersiz metinde veya açık konuşmada false.
bool Inspect(const char* text);
// Yakından bakma: oda kararır, resim büyük gösterilir, altında inceleme yazısı çıkar.
// Olay veya Game. | Başarıda true; bilinmeyen resim ya da açık konuşmada false.
bool LookAt(const char* image, const char* text);
// Tuş istemi: "{key dodge} ile atıl". Aynı istem oynanış boyunca bir kez çıkar.
// Start, oda kurucusu, olay veya Game. | Gösterilirse true; daha önce gösterildiyse ya da geçersiz metinde false.
bool Tip(const char* text);
// Tuş istemini her çağrıda gösterir (boss sahnesinde tekrar hatırlatma).
// Olay veya Game. | Başarıda true; geçersiz metin ya da sürede false.
bool TipAlways(const char* text, int milliseconds);
// Süren görevin sıradaki adımında oyuncunun okuyacağı hedef.
// Start sonrası her yer. | Hedef metni; görev sürmüyorsa ya da adımın metni yoksa boş metin.
const char* QuestGoal(int id);
// Bir diyaloğun şimdi söyleyeceği metin; konuşma açılmaz, hiçbir şey değişmez.
// Start sonrası her yer. | Metin (akıllı cevaplar ve koşullu dallar hesaba katılır); yoksa boş metin.
const char* DialogueLine(const char* dialogue);
// Defterin şimdiki satırını notlara ekler (kaydedince kendiliğinden eklenir).
// Olay veya Game. | Eklenirse true; ayarda journal yoksa ya da satır boşsa false.
bool JournalAdd(void);
// Defterdeki not sayısı.
// Her yer. | 0..64.
int JournalCount(void);
// Defterden bir not; 0 en yenisi.
// Her yer. | Notun metni; geçersiz sırada boş metin.
const char* JournalNote(int index);
// Bir başarımı verir: bildirimi çıkar ve oyuncunun dosyasında kalır.
// Olay veya Game. | İlk kez kazanılınca true; zaten kazanıldıysa ya da ad yoksa false.
bool Award(const char* name);
// Başarım kazanıldı mı?
// Her yer. | Kazanıldıysa true; ad yoksa false.
bool Awarded(const char* name);
// Yoldaşın durumu: yanımızda mı, bir yerde mi bekliyor?
// Her yer. | 1 oyuncuyla geliyor, 2 bir odada bekliyor, 0 yoldaş değil, -1 öldü.
int Companion(const char* name);
// Yaratığı yoldaş yapar, bekletir, uzaktan çağırır ya da ayırır.
// Olay veya Game. | Uygulandıysa true; ad bu odada değilse ve yoldaş da değilse false.
bool SetCompanion(const char* name, int mode);
// Konuşma geçmişini açar: söylenen son satırlar, seçilen yanıtlar ve ara sahne yazıları.
// Olay veya Game. | Açılırsa true; zaten açıksa false.
bool TalkHistory(void);
// Oynayış sayacı: oyuncu kaç kez öldü, kayıt yükledi, kaydetti, yazıyı geçti; kaç dakika oynadı, oyunu kaç kez açtı.
// Her yer. | Sayaç; bilinmeyen sayaçta 0.
int PlayCount(int counter);
// Bir animasyonu dünyada bir noktada bir kez oynatır ve kaldırır: vuruş izi, kıvılcım, toz, büyü.
// Start, oda kurucusu, olay veya Game. | Başarıda true; bilinmeyen animasyon ya da geçersiz yer için false.
bool Effect(const char* animation, f32 x, f32 y, int angle);
// Animasyonu bir nesnenin üstünde oynatır; nesneyle birlikte gider (sersemleme yıldızları, kalkan, iyileşme).
// Start, oda kurucusu, olay veya Game. | Başarıda true; görünmeyen nesne, bilinmeyen animasyon ya da geçersiz sürede false.
bool EffectOn(int object, const char* animation, int milliseconds);
// Karakterin elinden verilen noktaya parça parça uzanır ve geri çekilir (kamçı, ışık kılıcı, zincir, kanca).
// Olay veya Game. | Başarıda true; animasyonunda stretch kaydı olmayan karakterde ya da geçersiz değerde false.
bool Stretch(int object, f32 x, f32 y, int milliseconds);
// Karakterin eline (silah kemiği ya da sayfanın el noktası) görsel takar.
// Start, oda kurucusu veya Game. | Başarıda true; animasyonsuz nesne, bilinmeyen görsel ya da geçersiz nokta için false.
bool Attach(int object, int image, int grip_x, int grip_y);
// Animasyon, ses, vuruş ve olay işaretlerini bir eylem kimliğine yükler.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool ActionData(int id, const char* file);
// Yüklü eylemi oyuncuda tek çağrıyla başlatır.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool PlayAction(int id);
// Eylemi iptal eder; geçmiş etkileri geri almaz.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool StopAction(void);
// Bir eylemin sürüp sürmediğini sorgular.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool ActionActive(void);
// Başarılı eylem tamamlanmasını bir kez tüketir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool ActionDone(void);
// Eylemdeki numaralı işareti bir kez tüketir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool ActionEvent(int id);
// UTF-8 karakter sayısını ölçer.
// Start: ayarlar; Game: panel ve denetimler. | Karakter sayısı.
int TextLength(const char* text);
// En geniş satırı doğal piksel ölçüsünde ölçer.
// Start: ayarlar; Game: panel ve denetimler. | Ölçeksiz piksel genişliği.
int TextWidth(const char* text);
// Ölçekli UTF-8 piksel metni çizer.
// Start: ayarlar; Game: panel ve denetimler. | Dönüş yok.
void TextScale(f32 x, f32 y, u32 color, const char* text, f32 scale);
// Sonraki denetimlerin etkinliğini ayarlar.
// Start: ayarlar; Game: panel ve denetimler. | Dönüş yok.
void UIEnabled(bool enabled);
// Eşlenmiş oyun girdisini UI için yakalar.
// Start: ayarlar; Game: panel ve denetimler. | Dönüş yok.
void UIModal(bool enabled);
// UI modal girdi yakalamasını okur.
// Start: ayarlar; Game: panel ve denetimler. | Yakalıyorsa true.
bool UIHasFocus(void);
// Yeni panel sisteminin ölçeğini ayarlar.
// Start: ayarlar; Game: panel ve denetimler. | Başarı.
bool UIScale(int percent);
// UI ölçek yüzdesini okur.
// Start: ayarlar; Game: panel ve denetimler. | 75..200.
int UIScaleLevel(void);
// UI için sanal çözünürlük önizlemesini açar.
// Start: ayarlar; Game: panel ve denetimler. | Başarı; pencere veya dünya değişmez.
bool UIPreview(int width, int height);
// Kullanıcı tercihlerini Start sırasında yükler.
// Start: ayarlar; Game: panel ve denetimler. | Başarı; eksik dosyada varsayılanlar; bozuk dosyada false.
bool UserSettings(const char* profile);
// Ses grubunun hedef yüzdesini okur.
// Start veya Game. | 0..100 hedef; geçersiz grupta -1.
int AudioLevel(int bus);
// Etkin mini oyunu iptal eder.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | İptal varsa true; sonuç MINI_CANCELLED.
bool MiniCancel(void);
#endif
