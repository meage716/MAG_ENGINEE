# Oyun dilinden motor çağrıları

Katalog imzalarından üretilir. `number` binde bir hassasiyettedir. C int/u32 sınırına sığmayan argüman VM hatasıdır. bool dönüşü false olan normal motor işlemi VM hatası sayılmaz; dönüşü kontrol et.

Dosya yükleme, kayıt servis istekleri, C callback/işaretçi API'leri bu listede yoksa C başlangıcında kalır.

## Settings

```c
bool Settings(string file);
```

Veri dosyasından oyun ayarlarını atomik olarak yükler.

## Error

```c
string Error();
```

Bütün paketlerdeki en son hatayı paket adıyla birlikte okur.

## ClearError

```c
void ClearError();
```

Görülen hataları okundu sayar; yeni bir hata gelene kadar Error() boş döner.

## Time

```c
int Time();
```

Oyun saatini milisaniye olarak verir; konuşma, mini oyun ve oda geçişinde durur.

## Random

```c
int Random(int minimum, int maximum);
```

İki uç dahil rastgele tam sayı üretir; RNG ilerler.

## RandomSeed

```c
void RandomSeed(int seed);
```

Tekrarlanabilir rastgele dizinin tohumunu ayarlar.

## Get

```c
number Get(object object, int property);
```

Nesnenin özelliğini okur. PLAYER, CAMERA, GAME (bayrak/sayaç) ve nesne tutamaçlarının hepsinde aynı kalıp.

## Set

```c
bool Set(object object, int property, number value);
```

Nesnenin özelliğini yazar. GAME ile oyun bayrağı/sayacı; ANIMATION/SPRITE ile içerik kimliği atanır.

## Add

```c
bool Add(object object, int property, number amount);
```

Özelliğe ekler. GAME sayaçları tam sayı olarak toplanır.

## Once

```c
bool Once(int id);
```

GAME bayrağı ilk kez açılırken true döner; sonraki çağrılar false. Sayaçta 0 ise 1 yapar.

## Spawn

```c
object Spawn(number x, number y, int template_id);
```

TEMPLATE_* şablonundan nesne kurar: tür, ölçü, can, hasar, hız, boss, animasyon, görsel ve davranış.

## Prop

```c
object Prop(number x, number y, number width, number depth);
```

Ayak kutusu verilen oda nesnesini oluşturur.

## Area

```c
object Area(number x, number y, number width, number depth);
```

Görünmez alan kurar. Oyuncu girince/çıkınca On(alan, ON_ENTER/ON_EXIT) çalışır; Inside ile sorgulanır.

## Find

```c
object Find(string name);
```

Bu odadaki adlı nesneyi bulur: oda verisindeki prop, area ve spawn adları.

## Exists

```c
bool Exists(object object);
```

Nesne kimliğinin hâlen canlı olduğunu sorgular.

## Remove

```c
bool Remove(object object);
```

Nesneyi ve ona bağlı oda davranışlarını kaldırır.

## Place

```c
bool Place(object object, number x, number y);
```

Nesneyi çarpışma kontrolüyle yerleştirir; PLAYER ve CAMERA da kabul eder.

## MoveTo

```c
bool MoveTo(object object, number x, number y);
```

Nesneye doğrusal hareket hedefi verir; yol bulma yapmaz.

## Navigate

```c
bool Navigate(object object, number x, number y);
```

Engeller etrafından hedefe gitme davranışı bağlar.

## Follow

```c
bool Follow(object object, object target, number distance);
```

Kamerayı veya bir nesneyi hedefe bağlar.

## Patrol

```c
bool Patrol(object object, number x, number y);
```

Mevcut konum ve hedef arasında devriye bağlar.

## Guard

```c
bool Guard(object object, number radius);
```

Mevcut devriyeye veya sabit noktaya gözcülük ekler.

## Stop

```c
bool Stop(object object);
```

Nesnenin hareketini ve davranışını (devriye, takip, yol bulma) durdurur; Stop(CAMERA) kamera takibini kapatır.

## Sees

```c
bool Sees(object object, number radius);
```

Mesafe ve görüş engelini denetler.

## Inside

```c
bool Inside(object trigger);
```

Son tamamlanan adımda oyuncu bölge içinde mi sorgular.

## Damage

```c
bool Damage(object object, int amount);
```

Oyuncuya veya düşmana vuruş hissi, hasar animasyonu ve yenilgiyle birlikte hasar verir.

## Self

```c
object Self();
```

Çalışan olayın sahibini verir: kapı, alan, nesne ya da oda tutamacı.

## Player

```c
bool Player(number x, number y);
```

Oyuncuyu oluşturur veya konumlandırır.

## PlayerControl

```c
void PlayerControl();
```

Hazır oyuncu kontrolü: yürü, koş, saldır, kaçın. Envanter açıkken saldırmaz.

## Pressed

```c
bool Pressed(int input);
```

Tuşun veya eylemin bu adımda yeni basıldığını sorgular.

## Held

```c
bool Held(int input);
```

Tuşun veya eylemin basılı tutulduğunu sorgular.

## Released

```c
bool Released(int input);
```

Tuşun veya eylemin bu adımda bırakıldığını sorgular.

## Bind

```c
bool Bind(int action, int key);
```

Bir eylemi fiziksel tuşa bağlar; tercih kaydında saklanır.

## MouseX

```c
number MouseX();
```

Game sırasında mantıksal ekran fare X konumunu okur.

## MouseY

```c
number MouseY();
```

Game sırasında mantıksal ekran fare Y konumunu okur.

## Room

```c
bool Room(object room);
```

ROOM_* odasına ertelenmiş geçiş ister; oda dosyası, kapılar, alanlar ve olaylar kendiliğinden kurulur.

## Here

```c
object Here();
```

Etkin odanın ROOM_* tutamacını verir.

## Go

```c
bool Go(object target);
```

ROOM_* odasına ya da kapının hedefine geçer.

## Door

```c
object Door(int side, number offset, object room);
```

Duvar kenarında ROOM_* odasına açılan kapı kurar. Kullanım olayı bağlanmazsa kendiliğinden geçer.

## RoomSize

```c
bool RoomSize(int width, int height);
```

Odanın dünya boyutunu ayarlar.

## AddItem

```c
bool AddItem(int item, int count);
```

Eşya adedini artırır (en fazla 999).

## SpendItem

```c
bool SpendItem(int item, int count);
```

Yeterli eşya varsa adedi azaltır; yoksa hiçbir şey değişmez.

## ItemCount

```c
int ItemCount(int item);
```

Envanterde eşya adedini okur.

## TradeItem

```c
bool TradeItem(int give, int take, int count);
```

İki farklı eşya arasında eşit adet atomik takas yapar.

## UseItem

```c
bool UseItem(int item);
```

Eşyayı kullanır: verideki heal/weapon etkisini uygular ve keep yoksa bir adet harcar.

## Pickup

```c
bool Pickup(object object, int item, int count);
```

Nesneyi toplanabilir yapar: oyuncu kullanınca eşya eklenir ve nesne kalkar.

## Inventory

```c
void Inventory();
```

Envanteri MENU eylemiyle (varsayılan P) açıp kapatılır yapar; açıkken çizer.

## Talk

```c
bool Talk(int id);
```

Konuşmayı başlatır.

## Say

```c
bool Say(string text);
```

Hazır konuşma panelinde bir metin açar.

## Talking

```c
bool Talking();
```

Konuşma panelinin açık olup olmadığını sorgular.

## StartQuest

```c
bool StartQuest(int id);
```

Başlamamış görevi başlatır.

## AdvanceQuest

```c
bool AdvanceQuest(int id);
```

Görevi ilerletir; son adımda ödülleri tek işlemde verir.

## EndQuest

```c
bool EndQuest(int id, bool success);
```

Görevi başarıyla veya başarısız bitirir; başarıda kalan adımlar tamamlanır ve ödüller verilir.

## Quest

```c
int Quest(int id);
```

Görev durumunu verir: 0 başlamadı, 1 sürüyor, 2 başarılı, 3 başarısız.

## QuestStep

```c
int QuestStep(int id);
```

Tamamlanan görev adımlarını okur; geçersiz -1.

## MiniTask

```c
bool MiniTask(object object, int mini);
```

Nesneyi mini oyuna bağlar: oyuncu kullanınca başlar, kazanılınca kilitlenir, kaybedince yeniden denenebilir.

## MiniStart

```c
bool MiniStart(int id);
```

Uygun durumda tanımlı mini oyunu başlatır.

## MiniStatus

```c
int MiniStatus(int id);
```

Mini oyun sonucunu tüketmeden sorgular.

## MiniResult

```c
int MiniResult(int id);
```

Bitmiş sonucu yalnız bir kez verir.

## Play

```c
bool Play(object object, int what);
```

Nesnede klip (CLIP_*) veya eylem (ACTION_*) oynatır.

## Playing

```c
bool Playing(object object);
```

Nesnede elle başlatılan klip veya eylem sürüyor mu?

## Sound

```c
bool Sound(int id);
```

SOUND_* sesini efekt kanalında bir kez çalar.

## Music

```c
bool Music(int id);
```

Müzik grubunun döngülü parçasını değiştirir.

## Volume

```c
bool Volume(int bus, int percent);
```

Ses grubunun seviyesini yüzde olarak ayarlar.

## StopAudio

```c
bool StopAudio(int bus);
```

Belirtilen ses grubunu durdurur.

## UIPanel

```c
bool UIPanel(int anchor, int width, int height);
```

Sabit boyutlu, ekrana bağlanan UI panelini açar.

## UIEnd

```c
void UIEnd();
```

Geçerli paneli kapatır.

## UIText

```c
void UIText(string text);
```

Açık UIPanel içinde metin satırı ekler; panel yoksa üst durum satırını yazar.

## UIButton

```c
bool UIButton(int id, string text);
```

Fare/klavye ile etkinleşen düğme ekler.

## UIToggle

```c
bool UIToggle(int id, string text, bool value);
```

Aç/kapat denetimi ekler.

## UISlider

```c
int UISlider(int id, string text, int value);
```

Yüzde ayarı ekler.

## UIHint

```c
void UIHint(string text);
```

Hazır arayüzün yardım metnini ayarlar.

## Rect

```c
void Rect(number x, number y, number width, number height, int color);
```

Açık renk parametresiyle dolu dikdörtgen çizer.

## Text

```c
void Text(number x, number y, int color, string text);
```

Açık renk parametresiyle metin çizer.

## SaveGame

```c
bool SaveGame(string name);
```

Tam durumu ve dal ağacını kaydetme isteği kuyruğa alır.

## LoadGame

```c
bool LoadGame(string name);
```

Tam durum ve dal ağacını yükleme isteği kuyruğa alır.

## RestartGame

```c
void RestartGame();
```

Oyunun yeniden başlatılmasını talep eder.

## Expect

```c
bool Expect(bool condition, string text);
```

Her adımda kontrol edilen oyun kuralı. İlk ihlal adım numarasıyla hata kanalına yazılır.

## Watch

```c
void Watch(string name, number value);
```

Değeri geliştirme göstergesinde adıyla gösterir.

## VisualTime

```c
int VisualTime();
```

Simülasyonun görsel saatini milisaniye olarak okur.

## ScaleValue

```c
bool ScaleValue(int id, int numerator, int denominator);
```

GAME sayacını tam sayı oranıyla ölçekler.

## SaveIdentity

```c
bool SaveIdentity(string identity);
```

Kayıtların ait olduğu oyunun kararlı adını belirler.

## SaveStatus

```c
string SaveStatus();
```

Kayıt/yükleme işlem durumunu arayüz için okur.

## Background

```c
void Background(int color);
```

Arka plan rengini ayarlar ve temizleme komutu verir.

## PlayerSprite

```c
bool PlayerSprite(string file);
```

Oyuncuya eski sabit düzenli PNG sprite sayfasını bağlar.

## PlayerAnimation

```c
bool PlayerAnimation(string file);
```

Oyuncuya .animag animasyon tanımını bağlar.

## EnemyAnimation

```c
bool EnemyAnimation(object enemy, string file);
```

Canlı düşmana .animag animasyon tanımını bağlar.

## HitFeel

```c
bool HitFeel(int preset);
```

Hazır vuruş hissi ayarını seçer.

## HitCamera

```c
void HitCamera(bool enabled);
```

Vuruş kaynaklı kamera etkisini açar veya kapatır.

## FrameSize

```c
bool FrameSize(int width, int height);
```

Eski sprite sayfasındaki bir kare boyutunu belirler.

## AnimationSpeed

```c
bool AnimationSpeed(number frames_per_second);
```

Eski sprite animasyonunun saniyedeki kare sayısını ayarlar.

## PropSprite

```c
bool PropSprite(object object, string file);
```

Nesneye PNG görseli bağlar.

## Walk

```c
void Walk();
```

Bu adım WASD/oklarla yürüme isteğini etkinleştirir.

## Run

```c
void Run();
```

Bu adım Shift ile koşabilme isteğini etkinleştirir; Walk ile birlikte kullanılır.

## Hit

```c
bool Hit(number x, number y, number width, number height);
```

Oyuncu kutusunun verilen dikdörtgenle çakışmasını sorgular.

## RoomPosition

```c
bool RoomPosition(number x, number y);
```

Odanın ortak haritadaki başlangıç konumunu ayarlar.

## RoomWalls

```c
void RoomWalls();
```

Odaya 32 piksel sınır duvarı ekler; yeterli alan gerekir.

## RoomFade

```c
bool RoomFade(int milliseconds);
```

Oda geçişinin kararma süresini milisaniye cinsinden ayarlar.

## CameraPan

```c
bool CameraPan(number x, number y, int milliseconds);
```

Kamerayı verilen sürede hedef konuma doğrusal kaydırır (ara sahne); Get(CAMERA, MOVING) sürerken 1.

## Cutscene

```c
bool Cutscene(bool active);
```

Ara sahne kilidi: açıkken PlayerControl oyuncuya girdi vermez ve kullanım kapalıdır.

## Cinema

```c
bool Cinema(string scene);
```

Ara sahneyi oynatır (Sinematik rolünde kurulan zaman çizelgesi). Sürerken oyuncu kilitlidir ve oyunun arayüzü gizlidir; atlanınca da aynı sonuca varır.

## CinemaActive

```c
bool CinemaActive();
```

Ara sahne sürüyor mu? Olayda: wait until !CinemaActive().

## CinemaSkip

```c
bool CinemaSkip();
```

Süren ara sahneyi atlar: kalan işaretler (olay, bayrak, eşya, yürüyüşün sonu, müzik) sırayla uygulanır; seçim ve konuşmada durur.

## CinemaTime

```c
int CinemaTime();
```

Süren ara sahnenin geçen süresi.

## Collection

```c
int Collection(int kind);
```

Motor koleksiyonunun öğe sayısı: oda nesneleri, canlı düşmanlar, kapılar, alanlar ya da eldeki eşyalar.

## CollectionAt

```c
int CollectionAt(int kind, int index);
```

Motor koleksiyonunun index sırasındaki öğesi: nesne tutamacı ya da (envanterde) eşya kimliği.

## SayAs

```c
bool SayAs(string character, string text);
```

Konuşan karakterle Say: adı panelin üstünde, portresi solda; {mood ad} duyguyu değiştirir.

## TextSpeed

```c
bool TextSpeed(int characters_per_second);
```

Daktilo hızı: konuşma ve Say metni harf harf açılır; E önce sayfayı tamamlar.

## TextTyping

```c
bool TextTyping();
```

Konuşma ya da Say sayfası daktiloyla hâlâ yazılıyorsa true.

## Font

```c
int Font(string name);
```

Projedeki fontu yükler ve tutamacını verir (TTF/OTF ya da resimden font; yedek zinciriyle).

## FontDefault

```c
bool FontDefault(string name);
```

Text, Say ve konuşmanın varsayılan fontu (karakterin kendi fontu yoksa).

## TextFont

```c
void TextFont(int font, number x, number y, int color, string text);
```

Verilen fontla metin çizer; eksik harf yedek fonttan.

## TextMeasure

```c
int TextMeasure(int font, string text);
```

Metnin en geniş satırının piksel genişliği (kerning dahil); çizimden bağımsız.

## FontMissing

```c
int FontMissing(int font, string text);
```

Fontun ve yedeklerinin çizemediği ilk harf (Unicode kod noktası).

## Language

```c
bool Language(string code);
```

Oyunun dilini seçer: lang/<kod>.tsv çevirileri (diyalog, seçenek, karakter, eşya, motor metinleri) ve motorun yerleşik Türkçe/İngilizce metinleri.

## LanguageCurrent

```c
string LanguageCurrent();
```

Etkin dil kodu; kaynak metinlerde boş.

## Tr

```c
string Tr(string id, string fallback);
```

Kimliğin etkin dildeki çevirisi; yoksa fallback. Betik ve C metinleri için (ör. ui/kapi_kilitli).

## Screen

```c
bool Screen(string ui);
```

Veriyle tanımlı UI ekranını açar (editörde düzenlenen MAG_SCREEN dosyası); en üstteki ekran girdiyi alır.

## ScreenClose

```c
bool ScreenClose(string ui);
```

Ekranı kapatır; boş metin en üsttekini kapatır.

## ScreenShown

```c
bool ScreenShown(string ui);
```

Ekran açık mı.

## ScreenButton

```c
bool ScreenButton(string name);
```

Bu karede en üst ekranda adıyla etkinleşen düğme ya da öğe.

## QuitGame

```c
bool QuitGame();
```

Oyundan çıkış ister; platform döngüsü kapanır (editörde önizleme durur). UI quit eylemi aynı işi yapar.

## SavePoint

```c
bool SavePoint(object object, int cost_item);
```

Nesneyi kayıt noktası yapar: kullanınca kayıt yuvaları açılır (@ui.saves yoksa 1. yuvaya kaydeder). Bedel eşyası verilirse her kayıt bir adet harcar.

## SaveAllowed

```c
bool SaveAllowed();
```

Şu an kayıt yapılabilir mi: save_anywhere false ise yalnız kullanılan kayıt noktasındayken true.

## RoomVisited

```c
bool RoomVisited(object room);
```

Odaya bu oyunda girildi mi. Harita ekranı (map öğesi) gezilen odaları ve kapıyla bilinenleri bundan çizer.

## ReadDocument

```c
bool ReadDocument(int item);
```

Eşyanın page satırlarını belge okuyucuda açar; okuyucu açıkken oyun girdisi durur (E sonraki sayfa, Sol önceki, P kapatır).

## Combine

```c
int Combine(int a, int b);
```

İki eşyayı birleştirir: tarif eşya dosyasında (combine @item.b @item.c); ikisinden birer adet harcanır, sonuç eklenir.

## HideSpot

```c
bool HideSpot(object object);
```

Nesneyi gizlenme noktası yapar: E ile saklanılır, E ile çıkılır. Saklanan oyuncuyu düşmanlar görmez, izlemez, vurmaz; oyuncu yürümez ve çizilmez.

## TileAt

```c
int TileAt(string layer, number x, number y);
```

Odanın tilemap katmanında dünya noktasındaki hücreyi okur (tileset hücre numarası).

## SetTile

```c
bool SetTile(string layer, number x, number y, int tile);
```

Odanın tilemap katmanında dünya noktasındaki hücreyi oyun sırasında değiştirir (kapı açmak, duvar yıkmak).

## Climbing

```c
bool Climbing();
```

Oyuncunun ayağı tilemap merdiven hücresinde mi (merdivende yalnız dikey ve yavaş yürünür).

## Hidden

```c
bool Hidden();
```

Oyuncu şu an saklanıyor mu.

## Chase

```c
bool Chase(object enemy, int milliseconds);
```

Kovalama başlatır: düşman oyuncuyu nerede olursa olsun izler. Kaçış: süre dolması, görülmeden 3 sn saklanmak, odadan çıkmak (oda kaydında kaçış alanı da). Yakalanma: düşman yetişir ya da gözü önünde saklanılır.

## ChaseStatus

```c
int ChaseStatus();
```

Son kovalamanın durumu.

## PixelSize

```c
bool PixelSize(int size);
```

Düşük iç çözünürlük: dünya katmanı (temizleme, Game çizimleri, oda, nesneler, karakterler) her size x size blok tek mantıksal piksel olacak biçimde çizilir; tam sayı katlı büyütme. Arayüz etkilenmez.

## Vignette

```c
bool Vignette(int percent);
```

Kenarları karartır (merkezden uzaklığın karesiyle); köşelerde yüzde kadar kararma.

## Grain

```c
bool Grain(int percent);
```

Film greni: mantıksal piksel başına deterministik gürültü (adım sayacına bağlı; aynı adım aynı desen, kayıt ve geri sarma sapmaz).

## ColorGrade

```c
bool ColorGrade(int image, int percent);
```

Renk LUT'u ile renk düzenleme. LUT görseli S*S x S şerittir (x = mavi*S + kırmızı, y = yeşil; S 2..64); renk üç doğrusal örneklenir ve yüzde oranında karıştırılır.

## Particles

```c
int Particles(int preset, number x, number y, int milliseconds);
```

Hazır parçacık yayıcısı başlatır: PARTICLES_DUST, PARTICLES_RAIN, PARTICLES_SNOW, PARTICLES_FOG (ekran boyunca ortam), PARTICLES_EMBERS, PARTICLES_SMOKE (noktadan sürekli), PARTICLES_SPARKS ve PARTICLES_DEBRIS (bir kez patlama). Parçacıklar durum tutmaz; konumlar yayıcının tohumu ve yaşından hesaplanır, kayıt ve geri sarma sapmaz.

## StopParticles

```c
bool StopParticles(int id);
```

Yayıcıyı durdurur; -1 hepsini durdurur.

## RoomTransition

```c
bool RoomTransition(int style);
```

Oda geçişinin biçimi: TRANSITION_FADE (karar), TRANSITION_WIPE (perde), TRANSITION_IRIS (oyuncunun çevresinde daralan daire), TRANSITION_PIXEL (pikselleşip kararır). Süre RoomFade ile.

## Darkness

```c
bool Darkness(int percent);
```

Odanın karanlığı: dünya katmanı (1 - yüzde) ile çarpılır; ışıklar aldığını geri verir. Karanlıkta düşmanların görüşü oyuncunun bulunduğu yerin ışığıyla kısalır (en az %25).

## Light

```c
bool Light(object object, number radius, int color);
```

Nesneye (ya da PLAYER) ışık bağlar; ışık onu izler. Karanlığın aldığını rengiyle ve (1 - uzaklık/yarıçap)^2 düşümüyle geri verir.

## Noise

```c
bool Noise(object object, number radius);
```

Nesnenin (ya da PLAYER) bulunduğu yerden ses çıkarır: yarıçap içindeki bekçi ve devriyeler duyar ve sesin geldiği yere bakmaya gider.

## Heard

```c
bool Heard(object object);
```

Bekçi ya da devriye son davranış adımında bir ses duydu mu.

## Tension

```c
bool Tension(int percent);
```

Oyunun istediği gerilim. Geçerli gerilim hedefe akar (yukarı 40/sn, aşağı 20/sn); yönetmen açıksa hedef ikisinin büyüğüdür.

## TensionLevel

```c
int TensionLevel();
```

Geçerli gerilim.

## MusicLayer

```c
bool MusicLayer(int sound, int from);
```

Ana müziğe gerilim katmanı ekler: aynı konumda döngüde çalar, gerilim eşiği geçince 1 saniyede açılır, altına inince kapanır.

## Stinger

```c
bool Stinger(int id);
```

Müziğin üstünde bir kez çalan vurgu (bulundun, kapı açıldı): tempolu müzikte bir sonraki vuruşta başlar, çalarken müzik kısılır.

## SoundAt

```c
bool SoundAt(int id, number x, number y);
```

Dünyadaki bir noktada bir kez ses çalar: oyuncuya uzaklık düzeyi, yön sol/sağ kanalı belirler.

## MusicBeat

```c
int MusicBeat();
```

Çalan müziğin kaçıncı vuruşta olduğunu söyler (döngü başında sıfırlanır); oyunu müzikle eşlemek için.

## Director

```c
bool Director(bool enabled);
```

Deterministik gerilim yönetmeni: kovalama, arayan ya da ses duyan bekçi, yakın düşman, düşük can ve karanlıktan gerilim hesaplar; birikim, doruk (en çok 5 sn) ve dinlenme (8 sn) evreleriyle tempo verir.

## DirectorPhase

```c
int DirectorPhase();
```

Yönetmenin evresi.

## MiniFinish

```c
bool MiniFinish(int id, bool won);
```

Etkin mini oyunu sonuçla bitirir (ortak sözleşme): kazanıldı ya da kaybedildi. Özel (custom) mini oyun kendi olay fonksiyonundan çağırır.

## MiniCurrent

```c
int MiniCurrent();
```

Etkin mini oyunun kimliği.

## MiniEvent

```c
bool MiniEvent(int id, string name);
```

Özel (MINI_CUSTOM) mini oyunun olay fonksiyonunu bağlar: mini oyun sürerken her karede çalışır, ekranı çizer, MiniFinish ile biter. Veride: type custom + event Ad.

## Travel

```c
bool Travel(object door);
```

Yakındaki kapıyı kullanarak bağlı odaya geçiş ister.

## Arrived

```c
bool Arrived(object object);
```

Nesnenin son hedefe ulaşıp ulaşmadığını sorgular; tüketmez.

## CollisionBetween

```c
bool CollisionBetween(int a, int b, bool enabled);
```

İki grubun çarpışmasını simetrik olarak ayarlar.

## Entered

```c
bool Entered(object trigger);
```

Son tamamlanan adımda oyuncu bölgeye girdi mi sorgular; tüketmez.

## Exited

```c
bool Exited(object trigger);
```

Son tamamlanan adımda oyuncu bölgeden çıktı mı sorgular; tüketmez.

## Interact

```c
bool Interact(object object);
```

Yakın nesnede E basışını değerlendirir ve kabul edilirse tüketir.

## Item

```c
int Item(int type);
```

Enum kimlikli eşya tanımı oluşturur veya mevcut kimliği döndürür.

## ItemData

```c
bool ItemData(int type, string file);
```

Eşya tanımını .mag dosyasından yükler; adet korunur.

## ItemDescription

```c
bool ItemDescription(int item, string text);
```

Hazır envanterin eşya açıklamasını ayarlar.

## ItemName

```c
bool ItemName(int item, string name);
```

Hazır envanterin eşya adını ayarlar.

## ItemIcon

```c
bool ItemIcon(int item, string file);
```

Eşyaya PNG ikon bağlar.

## ItemGroup

```c
bool ItemGroup(int item, int group);
```

Eşyanın envanter kategorisini belirler.

## UIAccent

```c
void UIAccent(int color);
```

Hazır arayüzün vurgu rengini ayarlar.

## MiniGame

```c
bool MiniGame(int id, int type);
```

Enum türüyle bir mini oyun tanımlar.

## MiniDifficulty

```c
bool MiniDifficulty(int id, int level);
```

Mini oyunun zorluğunu 1..5 arasında ayarlar.

## MiniTime

```c
bool MiniTime(int id, int milliseconds);
```

Mini oyunun süre sınırını milisaniye olarak belirler; 0 sınırsızdır.

## MiniDocuments

```c
bool MiniDocuments(int id, string left, string right);
```

Belge karşılaştırmanın iki metin sütununu tanımlar.

## MiniActive

```c
bool MiniActive();
```

Herhangi bir mini oyun açık mı sorgular.

## Fight

```c
void Fight();
```

Bu adım ayarlı saldırı/kaçınma girişlerini işler.

## AimMouse

```c
void AimMouse(bool enabled);
```

Fareyle saldırı yönlendirmesini açar/kapatır.

## Enemy

```c
object Enemy(number x, number y);
```

Konumu uygun yeni düşman oluşturur.

## EnemyDefeated

```c
bool EnemyDefeated(object enemy);
```

Düşmanın yenildiği bilgisini bir kez okur ve tüketir.

## BoundKey

```c
int BoundKey(int action);
```

Eylemin bağlı olduğu tuşu okur; ayar ekranı için.

## DeltaTime

```c
number DeltaTime();
```

Mevcut Game çağrısının etkin saniye adımını okur.

## Axis

```c
number Axis(int negative, int positive);
```

İki tuş veya eylemden -1/0/1 yön ekseni üretir.

## Clear

```c
void Clear(int color);
```

Arka plan temizleme çizim komutu üretir.

## Button

```c
bool Button(number x, number y, number width, number height, string label);
```

Boyutları açık verilen düğme çizer ve basılmasını sorgular.

## ImageLoad

```c
int ImageLoad(string file);
```

PNG görselini yükler; kart, masa ve parti oyunları odasız çizer.

## ImageWidth

```c
int ImageWidth(int image);
```

Görselin piksel genişliği.

## ImageHeight

```c
int ImageHeight(int image);
```

Görselin piksel yüksekliği.

## DrawImage

```c
void DrawImage(int image, number x, number y, number width, number height);
```

Görselin tamamını verilen dikdörtgene ölçekleyerek çizer.

## DrawOpacity

```c
void DrawOpacity(int percent);
```

Sonraki çizimlerin (Rect, Text, görsel) saydamlığını verir; adımın sonuna kadar geçerlidir.

## DrawImagePart

```c
void DrawImagePart(int image, int sx, int sy, int sw, int sh, number x, number y, number width, number height);
```

Görselin bir parçasını ölçekleyerek çizer (dokuz parça panel, sayfa karesi).

## ClickArea

```c
bool ClickArea(number x, number y, number width, number height);
```

Dikdörtgene bu adımda tıklandı mı; alan botların hedefi de olur.

## Clamp

```c
number Clamp(number value, number minimum, number maximum);
```

Değeri alt/üst sınırlara sıkıştırır.

## Overlap

```c
bool Overlap(number ax, number ay, number aw, number ah, number bx, number by, number bw, number bh);
```

İki dikdörtgenin kesişmesini sorgular.

## Narrative

```c
bool Narrative();
```

İçerik listesindeki karakter, konuşma ve görevleri yükler.

## TalkActive

```c
bool TalkActive();
```

Konuşmanın açık olduğunu sorgular.

## TalkWaiting

```c
bool TalkWaiting();
```

Zorunlu seçim beklenip beklenmediğini sorgular.

## TalkNext

```c
bool TalkNext();
```

Metnin sonraki sayfasına veya düğümüne geçer.

## TalkCancel

```c
bool TalkCancel();
```

Konuşmayı kapatır.

## TalkNode

```c
string TalkNode();
```

Geçerli düğüm anahtarını okur.

## Choose

```c
bool Choose(string key);
```

Seçeneğin koşullarını yeniden denetleyip etkilerini atomik uygular.

## ChoiceAvailable

```c
bool ChoiceAvailable(string key);
```

Seçeneğin koşullarını durumu değiştirmeden sorgular.

## ChoiceCount

```c
int ChoiceCount();
```

Görünür seçenek sayısını verir.

## ChoiceAt

```c
string ChoiceAt(int index);
```

Görünür seçeneğin anahtarını okur.

## SoundData

```c
bool SoundData(int id, string file);
```

Ses kimliğine WAV dosyası bağlar. project.mag içindeki sound kayıtları bunu kendiliğinden yapar.

## UISound

```c
bool UISound(int id);
```

UI grubunda bir kez ses çalar; konuşma saatinden bağımsızdır.

## Ambience

```c
bool Ambience(int id);
```

Ortam grubunun döngülü parçasını değiştirir.

## FadeAudio

```c
bool FadeAudio(int bus, int percent, int milliseconds);
```

Grubun sesini verilen sürede hedef seviyeye taşır.

## PlayClip

```c
bool PlayClip(int clip);
```

Oyuncuda klibi baştan oynatır; once klibi bitince otomatik harekete döner.

## QueueClip

```c
bool QueueClip(int clip);
```

Manuel once klibinin sonrasına tek geçiş ekler.

## StopClip

```c
void StopClip();
```

Manuel klip denetimini bırakır.

## ClipDone

```c
bool ClipDone();
```

Manuel klibin tamamlanmasını bir kez tüketir.

## AnimationEvent

```c
bool AnimationEvent(int id);
```

Oyuncunun animasyon kare işaretini bir kez tüketir.

## EnemyClip

```c
bool EnemyClip(object enemy, int clip);
```

Düşmana tanımlı bir klibi manuel oynatır.

## EnemyAnimationEvent

```c
bool EnemyAnimationEvent(object enemy, int id);
```

Düşmanın animasyon işaretini bir kez tüketir.

## Body

```c
bool Body(object object, number mass);
```

Nesneyi fizik gövdesi yapar (oyuncu iter, Push fırlatır); 0 kütle gövdeyi kaldırır.

## Push

```c
bool Push(object object, number vx, number vy);
```

Gövdeye hız ekler (fırlatma); kütleye bölünür, sürtünme yavaşlatır.

## Pit

```c
bool Pit(object area, int damage);
```

Alanı çukur yapar: ayağı alana giren oyuncu düşer, hasar alır ve son güvenli yerine döner.

## Breakable

```c
bool Breakable(object object, int health);
```

Nesneyi kırılabilir yapar: vuruş, HitLine ve Damage canını azaltır; bitince kırılır ve çarpışması kalkar.

## Flee

```c
bool Flee(object object, number x, number y, number radius);
```

Düşmanın kaçış yoluna bir durak ekler: oyuncu yarıçapa girince sıradaki durağa koşar.

## Stat

```c
number Stat(object object, int property);
```

Statın ya da özelliğin güçlenmelerle birlikte şimdiki değerini verir.

## Boost

```c
bool Boost(object object, int property, int percent, int milliseconds, int source);
```

Statı ya da özelliği bir süre yüzdeyle artırır ya da azaltır (hız, saldırı gücü, kalkan, yavaşlatma).

## Strike

```c
int Strike(object attacker, object target, int amount, int type);
```

Bir karakterin ötekine vurmasını sağlar: hedefin direnci düşülür, can çalma işler, hedef hits koleksiyonuna eklenir.

## HitCircle

```c
int HitCircle(number x, number y, number radius, int damage);
```

Dairenin içindeki düşmanlara ve kırılabilir nesnelere vurur ya da onları yalnız bulur (patlama, girdap, kalkan darbesi).

## NextTarget

```c
object NextTarget(object object, number radius);
```

Sıçrayan vuruşun bir sonraki hedefini bulur: nesneye en yakın, bu vuruşta henüz vurulmamış düşman.

## Beam

```c
bool Beam(string image, object from, object to, int milliseconds);
```

İki nesne arasına kısa süreli bir çizgi çizer (elektrik, ışın, zincir); nesneler hareket ederse çizgi de uzar.

## Stun

```c
bool Stun(object object, int milliseconds);
```

Karakteri sersemletir: süre bitene kadar yürüyemez ve vuramaz.

## Knockback

```c
bool Knockback(object object, object from, number distance);
```

Karakteri bir nesneden uzağa savurur; eksi uzaklık ona doğru çeker (girdap, kanca).

## UseAbility

```c
bool UseAbility(int ability);
```

Oyuncunun yeteneğini kullanır: hakkı ve bedeli düşer, klibi ve olayı çalışır.

## AbilityCharges

```c
int AbilityCharges(int ability);
```

Yeteneğin şu an kullanılabilecek hak sayısını verir.

## AbilityTime

```c
int AbilityTime(int ability);
```

Sıradaki hakkın dolmasına kalan süreyi verir.

## SetAbility

```c
bool SetAbility(int ability, bool enabled);
```

Yeteneği açar ya da kapatır (hikâyede kazanılan güç).

## AbilityGive

```c
bool AbilityGive(int ability, int charges);
```

Yeteneğe hak geri verir (öldürünce yenilenen beceri).

## RegionLevel

```c
int RegionLevel(int region);
```

Bölgenin düzeyini verir (çürüme, tehlike, kuşatma): değeri kaç eşiği geçtiyse o sayı.

## RegionRate

```c
bool RegionRate(int region, int percent);
```

Bölgenin değerinin değişme hızını ayarlar: 0 durdurur, 100 olağan, 200 iki katı.

## RoomRegion

```c
int RoomRegion();
```

Bulunulan odanın bölgesini verir.

## OtherSide

```c
bool OtherSide();
```

Oyuncuyu bulunduğu odanın öteki yüzüne (aynadaki hâline) geçirir; öteki yüzdeyse geri getirir.

## HitLine

```c
int HitLine(number x0, number y0, number x1, number y1, number width, int damage);
```

Genişlikli düz çizgi boyunca düşmanlara vurur: içlerinden geçer, engel keser (mızrak, ışın gibi oyuna özgü saldırılar için).

## PlayAnimation

```c
bool PlayAnimation(object object, string name);
```

Oyuncuda, düşmanda ya da oda kaydı anim olan nesnede adlı klibi baştan oynatır; boş ad durdurur.

## Inspect

```c
bool Inspect(string text);
```

İnceleme kutusu: bir nesneye bakınca çıkan, konuşanı ve portresi olmayan küçük yazı kutusu.

## LookAt

```c
bool LookAt(string image, string text);
```

Yakından bakma: oda kararır, resim büyük gösterilir, altında inceleme yazısı çıkar.

## Tip

```c
bool Tip(string text);
```

Tuş istemi: "{key dodge} ile atıl". Aynı istem oynanış boyunca bir kez çıkar.

## TipAlways

```c
bool TipAlways(string text, int milliseconds);
```

Tuş istemini her çağrıda gösterir (boss sahnesinde tekrar hatırlatma).

## QuestGoal

```c
string QuestGoal(int id);
```

Süren görevin sıradaki adımında oyuncunun okuyacağı hedef.

## DialogueLine

```c
string DialogueLine(string dialogue);
```

Bir diyaloğun şimdi söyleyeceği metin; konuşma açılmaz, hiçbir şey değişmez.

## JournalAdd

```c
bool JournalAdd();
```

Defterin şimdiki satırını notlara ekler (kaydedince kendiliğinden eklenir).

## JournalCount

```c
int JournalCount();
```

Defterdeki not sayısı.

## JournalNote

```c
string JournalNote(int index);
```

Defterden bir not; 0 en yenisi.

## Award

```c
bool Award(string name);
```

Bir başarımı verir: bildirimi çıkar ve oyuncunun dosyasında kalır.

## Awarded

```c
bool Awarded(string name);
```

Başarım kazanıldı mı?

## Companion

```c
int Companion(string name);
```

Yoldaşın durumu: yanımızda mı, bir yerde mi bekliyor?

## SetCompanion

```c
bool SetCompanion(string name, int mode);
```

Yaratığı yoldaş yapar, bekletir, uzaktan çağırır ya da ayırır.

## TalkHistory

```c
bool TalkHistory();
```

Konuşma geçmişini açar: söylenen son satırlar, seçilen yanıtlar ve ara sahne yazıları.

## PlayCount

```c
int PlayCount(int counter);
```

Oynayış sayacı: oyuncu kaç kez öldü, kayıt yükledi, kaydetti, yazıyı geçti; kaç dakika oynadı, oyunu kaç kez açtı.

## Effect

```c
bool Effect(string animation, number x, number y, int angle);
```

Bir animasyonu dünyada bir noktada bir kez oynatır ve kaldırır: vuruş izi, kıvılcım, toz, büyü.

## EffectOn

```c
bool EffectOn(object object, string animation, int milliseconds);
```

Animasyonu bir nesnenin üstünde oynatır; nesneyle birlikte gider (sersemleme yıldızları, kalkan, iyileşme).

## Stretch

```c
bool Stretch(object object, number x, number y, int milliseconds);
```

Karakterin elinden verilen noktaya parça parça uzanır ve geri çekilir (kamçı, ışık kılıcı, zincir, kanca).

## Attach

```c
bool Attach(object object, int image, int grip_x, int grip_y);
```

Karakterin eline (silah kemiği ya da sayfanın el noktası) görsel takar.

## ActionData

```c
bool ActionData(int id, string file);
```

Animasyon, ses, vuruş ve olay işaretlerini bir eylem kimliğine yükler.

## PlayAction

```c
bool PlayAction(int id);
```

Yüklü eylemi oyuncuda tek çağrıyla başlatır.

## StopAction

```c
bool StopAction();
```

Eylemi iptal eder; geçmiş etkileri geri almaz.

## ActionActive

```c
bool ActionActive();
```

Bir eylemin sürüp sürmediğini sorgular.

## ActionDone

```c
bool ActionDone();
```

Başarılı eylem tamamlanmasını bir kez tüketir.

## ActionEvent

```c
bool ActionEvent(int id);
```

Eylemdeki numaralı işareti bir kez tüketir.

## TextLength

```c
int TextLength(string text);
```

UTF-8 karakter sayısını ölçer.

## TextWidth

```c
int TextWidth(string text);
```

En geniş satırı doğal piksel ölçüsünde ölçer.

## TextScale

```c
void TextScale(number x, number y, int color, string text, number scale);
```

Ölçekli UTF-8 piksel metni çizer.

## UIEnabled

```c
void UIEnabled(bool enabled);
```

Sonraki denetimlerin etkinliğini ayarlar.

## UIModal

```c
void UIModal(bool enabled);
```

Eşlenmiş oyun girdisini UI için yakalar.

## UIHasFocus

```c
bool UIHasFocus();
```

UI modal girdi yakalamasını okur.

## UIScale

```c
bool UIScale(int percent);
```

Yeni panel sisteminin ölçeğini ayarlar.

## UIScaleLevel

```c
int UIScaleLevel();
```

UI ölçek yüzdesini okur.

## UIPreview

```c
bool UIPreview(int width, int height);
```

UI için sanal çözünürlük önizlemesini açar.

## UserSettings

```c
bool UserSettings(string profile);
```

Kullanıcı tercihlerini Start sırasında yükler.

## AudioLevel

```c
int AudioLevel(int bus);
```

Ses grubunun hedef yüzdesini okur.

## MiniCancel

```c
bool MiniCancel();
```

Etkin mini oyunu iptal eder.

## SaveBusy

```c
bool SaveBusy();
```

Asenkron kayıt/yükleme/arama işleminin sürüp sürmediğini sorgular.

## SaveProgress

```c
int SaveProgress();
```

Asenkron işlemin yaklaşık ilerleme yüzdesini okur.

## BugReport

```c
bool BugReport(string name);
```

Mevcut durum ve yakın girdi kuyruğu için kısa hata paketi ister.

## Checkpoint

```c
bool Checkpoint();
```

Kare sonunda tek RAM deneme noktası alma isteği verir.

## RestoreCheckpoint

```c
bool RestoreCheckpoint();
```

Uyumlu RAM deneme noktasına dönüş isteği verir.

## ChoiceWhy

```c
string ChoiceWhy(string key);
```

Gerçek değerlendiricinin sonuçlarını ve son değişim kaydını açıklar.

## ChoiceCauseStep

```c
int ChoiceCauseStep(string key);
```

İlk başarısız koşulun son değişim adımını verir.

## DebugView

```c
void DebugView(int views);
```

Geliştirme görünümlerini açar: VIEW_WORLD, VIEW_COMBAT, VIEW_BEHAVIOR, VIEW_ACTION (birleştirilebilir).

## Olay uyarlayıcıları

```c
int After(int milliseconds, event action);
int Every(int milliseconds, event action);
bool Cancel(int job);
bool Scheduled(int job);
bool On(object target, int event, event action);
```

C fonksiyon adresi yerine parametresiz void betik fonksiyonunun adını ver. Betik işleri ayrı 64 yuvalı kuyruktadır; oda geçişinde kendiliğinden silinmez, Cancel ile yönetilir. On ile bağlanan fonksiyon olay anında çalışır; olayın sahibi Self() ile okunur.
## Betiğe açılmayanlar

Bu fonksiyonlar oyun dilinden çağrılmaz; gerekçeleri `api/script_unbound.inc` dosyasındadır.

| Fonksiyon | Gerekçe |
|---|---|
| `Project` | Betik projeden sonra yüklenir; projeyi oynatıcı ya da C girişi açar. |
| `Script` | Betiği yükleyen çağrı; oynatıcı ya da C girişi yapar. |
| `ScriptEvent` | C'den betik olayı çağırır; betikte olay doğrudan çağrılır. |
| `ScriptStep` | Betiği adımlatan motor çağrısı; betiğin içinden anlamsız. |
| `ScriptReload` | Geliştirme aracı: betiği yeniden yükler (Debug'da kendiliğinden). |
| `ScriptBreak` | Geliştirme aracı: durma noktası; editörün kod ekranı kullanır. |
| `Start` | C girişinin geri çağrısı; betikte `event Start`. |
| `Game` | C girişinin geri çağrısı; betikte `event Game`. |
| `State` | C yapısını kayda bağlar; betikte global değişkenler ve struct'lar kendiliğinden kaydedilir. |
| `Migration` | C kayıt yapısının sürüm göçü; betik globalleri adla eşlenir. |
| `CheckedAdd` | Sonucu işaretçiyle verir; betikte tam sayı taşması zaten VM hatasıdır. |
| `CheckedMul` | Sonucu işaretçiyle verir; betikte tam sayı taşması zaten VM hatasıdır. |
| `CheckedDiv` | Sonucu işaretçiyle verir; betikte sıfıra bölme zaten VM hatasıdır. |
| `TimeTools` | Geliştirme aracı: zaman şeridini açar; oyun kuralı değil. |
| `ReplaySeek` | Geliştirme aracı: adımın ortasında durumu değiştirir; editör ve testler kullanır. |
| `ReplayFork` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayBranch` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplaySelect` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayCurrent` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayCount` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayBranchAt` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayRename` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayReason` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayProtect` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayDelete` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayLimit` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplaySwap` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayStep` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayLength` | Geliştirme aracı (dallar ve geri sarma); editör ve testler kullanır. |
| `ReplayInfo` | Geliştirme aracı; sonucu C yapısına yazar. |
| `StoryMoments` | Film şeridi aracı; editör kullanır. |
| `StoryMomentAt` | Film şeridi aracı; sonucu C yapısına yazar. |
| `StorySeek` | Film şeridi aracı; adımın ortasında durumu değiştirir. |
| `StoryRetake` | Film şeridi aracı; editör kullanır. |
| `StoryBusy` | Film şeridi aracı; editör kullanır. |
| `StoryCompare` | Film şeridi aracı; editör kullanır. |
| `StoryText` | Film şeridi aracı; editör kullanır. |
| `StorySource` | Film şeridi aracı; sonucu C yapısına yazar. |
