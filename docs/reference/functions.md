# MAG fonksiyon başvurusu

api/catalog.inc kaynağından üretilmiştir: 327 kayıt.

Kullanım parçaları tek başına oyun değildir. catalog_* adları testteki örnek nesne/iş kimliklerini, CatalogRoom/Action/Convert örnek callback'lerini temsil eder. Her parça derlenir; anlamlı çalışan tarifler examples/catalog_recipes.h dosyasından test edilir. Bağlı test, ilgili davranışın regresyon testidir; her satır için tam kapsam iddiası yoktur.

Katalog motorun kullanıcı API'sidir; platform Engine_* ve iç Mag* fonksiyonları dahil değildir. VM için açık güvenli bağlama listesi api/script_bindings.inc içindedir. Ham işaretçili C çağrıları ve dış yan etkiler otomatik açılmaz; düğüm bağlayıcısı sonraki aşamadadır.

## Project

```c
bool Project(const char* file);
```

Kararlı içerik kimlikleri ve dosya türleri listesini yükler.

- Paket: Proje (core)
- Parametreler: file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Start başında, Room/Player'dan önce; geçerli proje dosyası ve içerik bağlantıları; Error().
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
Project("project.mag");
```

[Kaynak](../../src/engine/core/project.c) · [İlgili test](../../tests/animag_tests.c)

## Settings

```c
bool Settings(const char* file);
```

Veri dosyasından oyun ayarlarını atomik olarak yükler.

- Paket: Proje (core)
- Parametreler: file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Player/Room'dan önce; profili ve extends zincirini doğrular; başarısızsa ayarlar korunur; Error().
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
Settings("@settings.game");
```

[Kaynak](../../src/engine/core/settings.c) · [İlgili test](../../tests/project_tests.c)

## Error

```c
const char* Error(void);
```

Bütün paketlerdeki en son hatayı paket adıyla birlikte okur.

- Paket: Hata (core)
- Parametreler: Parametre yok.
- Dönüş: Motorun tuttuğu metin, örn. "ODA: ..."; değiştirme/free etme. Etkin hata yoksa boş metin.
- Çağrı yeri: Start veya Game; Debug derlemede aynı hatalar ekranın sol altında kendiliğinden görünür.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; paket hatalarını yalnız okur, değiştirmez. Gösterim içindir; oyun kuralını buna bağlama.
- Maliyet: En fazla 17 paket metni taranır; bellek ayırmaz.

```c
const char* hata = Error(); (void)hata;
```

[Kaynak](../../src/engine/core/errors.c) · [İlgili test](../../tests/error_channel_tests.c)

## ClearError

```c
void ClearError(void);
```

Görülen hataları okundu sayar; yeni bir hata gelene kadar Error() boş döner.

- Paket: Hata (core)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Start veya Game; istenildiği zaman.
- Etki: `write`
- Koşullar/hatalar: Paketlerin iç hata metinlerine dokunmaz; yalnız gösterimi susturur. Paket hatası temizlenip yeniden oluşursa veya metni değişirse tekrar gösterilir.
- Maliyet: En fazla 17 paket metni taranır; bellek ayırmaz.

```c
ClearError();
```

[Kaynak](../../src/engine/core/errors.c) · [İlgili test](../../tests/error_channel_tests.c)

## Time

```c
i64 Time(void);
```

Oyun saatini milisaniye olarak verir; konuşma, mini oyun ve oda geçişinde durur.

- Paket: Zaman (core)
- Parametreler: Parametre yok.
- Dönüş: Mevcut saat, tam sayı milisaniye.
- Çağrı yeri: Start veya Game; saati okur, ilerletmez.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; hata üretmez.
- Maliyet: O(1); bellek ayırmaz.

```c
i64 zaman = Time(); (void)zaman;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/snapshot_tests.c)

## After

```c
int After(int milliseconds, void (*action)(void));
```

Oda yerel bir işi gecikmeden sonra bir kez çalıştırır.

- Paket: Zaman (core)
- Parametreler: milliseconds: süre/aralık, milisaniye; action: void(void) callback; kayıt için SaveFunction bildir
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: milliseconds 1..86400000; NULL olmayan callback; oda başına 64 iş. Süre 60 Hz adımına yukarı yuvarlanır.
- Maliyet: En fazla 64 iş yuvası taraması; callback maliyeti kullanıcıya bağlı.

```c
int is = After(500, CatalogAction); (void)is;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## Every

```c
int Every(int milliseconds, void (*action)(void));
```

Oda yerel bir işi belirtilen aralıkta tekrarlar.

- Paket: Zaman (core)
- Parametreler: milliseconds: süre/aralık, milisaniye; action: void(void) callback; kayıt için SaveFunction bildir
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: milliseconds 1..86400000; NULL olmayan callback; oda başına 64 iş. Süre 60 Hz adımına yukarı yuvarlanır.
- Maliyet: En fazla 64 iş yuvası taraması; callback maliyeti kullanıcıya bağlı.

```c
int is = Every(1000, CatalogAction); (void)is;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/persistence_tests.c)

## Cancel

```c
bool Cancel(int job);
```

Bekleyen zamanlı işi iptal eder.

- Paket: Zaman (core)
- Parametreler: job: After/Every kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Cancel(catalog_job);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## Random

```c
int Random(int minimum, int maximum);
```

İki uç dahil rastgele tam sayı üretir; RNG ilerler.

- Paket: Zaman (core)
- Parametreler: minimum: dahil alt sınır; maximum: üst sınır
- Dönüş: İki uç dahil sayı; ters aralıkta minimum ve Error().
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `consume`
- Koşullar/hatalar: minimum<=maximum; ters aralıkta minimum + Error(). İki uç dahil.
- Maliyet: RNG ve yanlılık önleyen reddetme döngüsü; teorik sabit deneme sınırı yok.

```c
int zar = Random(1, 6); (void)zar;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/persistence_tests.c)

## RandomSeed

```c
void RandomSeed(u32 seed);
```

Tekrarlanabilir rastgele dizinin tohumunu ayarlar.

- Paket: Zaman (core)
- Parametreler: seed: u32 tohum, 0 geçerli
- Dönüş: Dönüş yok.
- Çağrı yeri: Genellikle Start içinde; tekrar çağırmak rastgele diziyi yeniden başlatır.
- Etki: `write`
- Koşullar/hatalar: 0 dahil bütün u32 tohumları geçerlidir.
- Maliyet: O(1); bellek ayırmaz.

```c
RandomSeed(42);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/persistence_tests.c)

## Get

```c
f32 Get(int object, int property);
```

Nesnenin özelliğini okur. PLAYER, CAMERA, GAME (bayrak/sayaç) ve nesne tutamaçlarının hepsinde aynı kalıp.

- Paket: Değer ve özellik (core)
- Parametreler: object: PLAYER, CAMERA veya nesne kimliği; property: X, Y, WIDTH, HEIGHT, SCALE, COLOR, VISIBLE, FACING, SPEED, WALK_SPEED, RUN_SPEED, USE_RANGE, HEALTH, MAX_HEALTH, STAMINA, MAX_STAMINA, DAMAGE, ATTACK_DELAY, WEAPON, LIFETIME, GROUP, MOVING, BEHAVIOR, BOSS, PHASE, PHASE_AT, ZOOM, LAYER, ROTATION, FLIP, COMBO_REACH, COMBO_SPEED, COMBO_ANGLE, DASH_READY, DASHING, DRAW_SCALE, LOW (1 alçak engel: atılan üstünden geçer), JUMP (düşman: en uzun atlayış, piksel), DAMAGE_TYPE, DAMAGE_TAKEN, COMBO_STEP, ATTACK_RANGE, ATTACK_WINDUP, SURRENDER, SURRENDERED, STUNNED, FOOT_X ve FOOT_Y (ayağın yerdeki noktası, salt okunur: mesafe bununla ölçülür), PALETTE (görselin renk paleti: 0 kendi renkleri)
- Dönüş: Özelliğin değeri; geçersiz tutamaç veya o nesnede olmayan özellikte 0. Tam sayı ve enum özellikler de sayı olarak döner.
- Çağrı yeri: Start veya Game; durumu değiştirmez.
- Etki: `query`
- Koşullar/hatalar: PLAYER: konum/boyut/renk/yön/hız/menzil/can/dayanıklılık/hasar/silah. CAMERA: X, Y, ZOOM. Nesne: konum/boyut/renk/görünürlük/yön/hız/ömür/grup/hareket/davranış; düşmanda can, hasar, boss ve evre.
- Maliyet: O(1); bellek ayırmaz.

```c
f32 can = Get(PLAYER, HEALTH); f32 x = Get(CAMERA, X); f32 n = Get(GAME, 512); (void)can; (void)x; (void)n;
```

[Kaynak](../../src/engine/core/properties.c) · [İlgili test](../../tests/properties_tests.c)

## Set

```c
bool Set(int object, int property, f32 value);
```

Nesnenin özelliğini yazar. GAME ile oyun bayrağı/sayacı; ANIMATION/SPRITE ile içerik kimliği atanır.

- Paket: Değer ve özellik (core)
- Parametreler: object: PLAYER, CAMERA veya nesne kimliği; property: Get ile aynı adlar; value: yeni değer (tam sayı özelliklerde en yakın tam sayıya yuvarlanır)
- Dönüş: Başarıda true; geçersiz değer, salt okunur özellik (MOVING, BEHAVIOR, PHASE) veya o nesnede olmayan özellikte false ve durum değişmez.
- Çağrı yeri: Start veya Game.
- Etki: `write`
- Koşullar/hatalar: X/Y çarpışmayı denetleyerek yerleştirir; CAMERA X/Y takibi kapatır. HEALTH oyuncuda 0..MAX_HEALTH aralığına sıkıştırılır, düşmanda 0 yenilgi yolundan geçer. VISIBLE 0 gizler, 1 gösterir. LAYER çizim katmanıdır: -1 arka (zemin, hep altta), 0 normal (ayak çizgisine göre), 1 ön (hep üstte); çarpışmayı değiştirmez. CAMERA ZOOM kamera ölçeğidir: 1 normal, 2 iki kat yakın (0.25..4); odanın camera_zoom kaydı ve kamera bölgesinin zoom değeriyle çarpılır, geçiş yumuşaktır; Get etkin ölçeği verir. ROTATION nesne görselini derece cinsinden alt ortası etrafında döndürür, FLIP 1 görseli yatay aynalar; ikisi de yalnız görseldir (çarpışma kutusu dönmez). Oyuncunun kendi dövüşünde (animasyonda combo/dash kaydı): COMBO_REACH, COMBO_SPEED ve COMBO_ANGLE dizi vuruşlarının menzili, hızı ve yay genişliği, yüzde 10..1000 (100 normal; yay 360°'yi geçmez); DASH_READY 0 iken atılma başlamaz (haklar betikte); DASHING salt okunur, atılma sürerken 1. DRAW_SCALE salt okunur: çizimin bir pikseli oyunda kaç piksel (animasyonun scale'i, art_scale ve nesnenin ölçeği birlikte); betikteki mesafeyi bununla çarp, karakterin boyu değişince kendisi uyar. PALETTE çizimin renklerini palet resminin o satırındaki renklerle değiştirir (oyuncu ve nesne; 0 kendi renkleri, project.mag palette satırı; o satır yoksa çizim olduğu gibi kalır).
- Maliyet: O(1); bellek ayırmaz.

```c
Set(PLAYER, WALK_SPEED, 240); Set(PLAYER, WEAPON, WEAPON_SWORD); Set(GAME, 0, 1);
```

[Kaynak](../../src/engine/core/properties.c) · [İlgili test](../../tests/properties_tests.c)

## Add

```c
bool Add(int object, int property, f32 amount);
```

Özelliğe ekler. GAME sayaçları tam sayı olarak toplanır.

- Paket: Değer ve özellik (core)
- Parametreler: object: tutamaç; property: özellik; amount: eklenecek (eksi olabilir)
- Dönüş: Set ile aynı.
- Çağrı yeri: Start veya Game.
- Etki: `write`
- Koşullar/hatalar: Set ile aynı sınırlar; can ve dayanıklılık üst sınırı aşmaz.
- Maliyet: O(1); bellek ayırmaz.

```c
Add(PLAYER, HEALTH, 25); Add(GAME, 512, 5);
```

[Kaynak](../../src/engine/core/properties.c) · [İlgili test](../../tests/properties_tests.c)

## Once

```c
bool Once(int id);
```

GAME bayrağı ilk kez açılırken true döner; sonraki çağrılar false. Sayaçta 0 ise 1 yapar.

- Paket: Değer ve özellik (core)
- Parametreler: id: project.mag flag/value adı (bayrak 0..511, sayaç 512..1023)
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `consume`
- Koşullar/hatalar: id 0..511. Geçersiz kimlikte false/0. AddValue taşmada eski değeri korur; Once yalnız ilk çağrıda true.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
if(Once(0)) AddItem(0, 1);
```

[Kaynak](../../src/engine/core/game_state.c) · [İlgili test](../../tests/game_state_tests.c)

## Spawn

```c
int Spawn(f32 x, f32 y, int template_id);
```

TEMPLATE_* şablonundan nesne kurar: tür, ölçü, can, hasar, hız, boss, animasyon, görsel ve davranış.

- Paket: Nesne ve dünya (core)
- Parametreler: x, y: dünya konumu; template_id: project.mag template kaydından üretilen TEMPLATE_*
- Dönüş: Nesne tutamacı; hata halinde -1.
- Çağrı yeri: Oda kurulurken veya oyun sırasında.
- Etki: `write`
- Koşullar/hatalar: Şablon MAG_TEMPLATE 1 dosyasıdır; extends ile başka şablondan türer (en fazla 4 kat). Yerleşmeyen veya reddedilen değer nesneyi geri alır ve Error() açıklar.
- Maliyet: Şablon dosyası her çağrıda okunur.

```c
int nobetci = Spawn(500, 300, TEMPLATE_GUARD); (void)nobetci;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Prop

```c
int Prop(f32 x, f32 y, f32 width, f32 depth);
```

Ayak kutusu verilen oda nesnesini oluşturur.

- Paket: Nesne ve dünya (core)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; width: genişlik, piksel; depth: ayak kutusu derinliği, piksel
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
int masa = Prop(300, 200, 60, 16); (void)masa;
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/camera_room_tests.c)

## Area

```c
int Area(f32 x, f32 y, f32 width, f32 depth);
```

Görünmez alan kurar. Oyuncu girince/çıkınca On(alan, ON_ENTER/ON_EXIT) çalışır; Inside ile sorgulanır.

- Paket: Nesne ve dünya (core)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; width: genişlik, piksel; depth: ayak kutusu derinliği, piksel
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
int alan = Area(400, 200, 100, 100); (void)alan;
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## Find

```c
int Find(const char* name);
```

Bu odadaki adlı nesneyi bulur: oda verisindeki prop, area ve spawn adları.

- Paket: Nesne ve dünya (core)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
int masa = Find("desk"); (void)masa;
```

[Kaynak](../../src/engine/core/layout.c) · [İlgili test](../../tests/layout_tests.c)

## Exists

```c
bool Exists(int object);
```

Nesne kimliğinin hâlen canlı olduğunu sorgular.

- Paket: Nesne ve dünya (core)
- Parametreler: object: canlı nesne kimliği, indeks değil
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool var = Exists(catalog_object); (void)var;
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/persistence_tests.c)

## Remove

```c
bool Remove(int object);
```

Nesneyi ve ona bağlı oda davranışlarını kaldırır.

- Paket: Nesne ve dünya (core)
- Parametreler: object: canlı nesne kimliği, indeks değil
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Remove(catalog_object);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/persistence_tests.c)

## Place

```c
bool Place(int object, f32 x, f32 y);
```

Nesneyi çarpışma kontrolüyle yerleştirir; PLAYER ve CAMERA da kabul eder.

- Paket: Nesne ve dünya (core)
- Parametreler: object: canlı nesne kimliği, PLAYER veya CAMERA; x: yatay konum, piksel; y: düşey konum, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Place(catalog_object, 400, 200);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## MoveTo

```c
bool MoveTo(int object, f32 x, f32 y);
```

Nesneye doğrusal hareket hedefi verir; yol bulma yapmaz.

- Paket: Nesne ve dünya (core)
- Parametreler: object: canlı nesne kimliği, indeks değil; x: yatay konum, piksel; y: düşey konum, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MoveTo(catalog_object, 500, 200);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_example_tests.c)

## Navigate

```c
bool Navigate(int object, f32 x, f32 y);
```

Engeller etrafından hedefe gitme davranışı bağlar.

- Paket: Nesne ve dünya (core)
- Parametreler: object: nesne; x/y: oda koordinatı.
- Dönüş: İstek kabulü; ulaşılmazsa BEHAVIOR_BLOCKED.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
Navigate(catalog_object,400,200);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Follow

```c
bool Follow(int object, int target, f32 distance);
```

Kamerayı veya bir nesneyi hedefe bağlar.

- Paket: Nesne ve dünya (core)
- Parametreler: object: CAMERA veya nesne kimliği; target: şimdilik PLAYER; distance: nesne için 20..2000 takip mesafesi, kamerada yok sayılır
- Dönüş: Başarıda true; desteklenmeyen hedef veya geçersiz mesafede false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Durdurmak için Stop(nesne) veya Stop(CAMERA).
- Maliyet: O(1); bellek ayırmaz.

```c
Follow(CAMERA, PLAYER, 0);
```

[Kaynak](../../src/engine/core/properties.c) · [İlgili test](../../tests/properties_tests.c)

## Patrol

```c
bool Patrol(int object, f32 x, f32 y);
```

Mevcut konum ve hedef arasında devriye bağlar.

- Paket: Nesne ve dünya (core)
- Parametreler: object: nesne; x/y: odadaki ayak kutusunun sol üst hedefi.
- Dönüş: Bağlandıysa true; rota bulunacağını garanti etmez.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
Patrol(catalog_enemy,400,200);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Guard

```c
bool Guard(int object, f32 radius);
```

Mevcut devriyeye veya sabit noktaya gözcülük ekler.

- Paket: Nesne ve dünya (core)
- Parametreler: object: nesne; radius:1..10000.
- Dönüş: Başarı; önce Patrol sonra Guard çağır.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
Guard(catalog_enemy,300);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Stop

```c
bool Stop(int object);
```

Nesnenin hareketini ve davranışını (devriye, takip, yol bulma) durdurur; Stop(CAMERA) kamera takibini kapatır.

- Paket: Nesne ve dünya (core)
- Parametreler: object: canlı nesne kimliği veya CAMERA
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Stop(catalog_object);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## Sees

```c
bool Sees(int object, f32 radius);
```

Mesafe ve görüş engelini denetler.

- Paket: Nesne ve dünya (core)
- Parametreler: object: nesne; radius:1..10000, karakter ölçeğiyle çarpılır.
- Dönüş: Oyuncu görüşteyse true; 360 derece görüş.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `query`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
bool goruyor = Sees(catalog_enemy, 300); (void)goruyor;
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Inside

```c
bool Inside(int trigger);
```

Son tamamlanan adımda oyuncu bölge içinde mi sorgular.

- Paket: Nesne ve dünya (core)
- Parametreler: trigger: Trigger kimliği
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool icerde = Inside(catalog_trigger); (void)icerde;
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## On

```c
bool On(int object, int kind, void (*action)(void));
```

Nesnenin olayına EVENT fonksiyonu bağlar: kullanınca, alana girince/çıkınca, varınca, hasar alınca, ölünce, mini oyun bitince, adım atınca.

- Paket: Nesne ve dünya (core)
- Parametreler: object: nesne, PLAYER, GAME veya ROOM_* tutamacı; kind: ON_USE, ON_ENTER, ON_EXIT, ON_ARRIVE, ON_HURT, ON_DEATH, ON_DONE, ON_FOOTSTEP (animasyonun ayak kare olayı 0/1; zemin sesi project.mag footstep tablosundan); action: EVENT(Ad) ile tanımlı fonksiyon
- Dönüş: Başarıda true; geçersiz nesne/olay veya 128 bağlantı dolu ise false.
- Çağrı yeri: Start, ROOM veya oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Aynı nesne+olay ikinci kez bağlanırsa yeni fonksiyon eskisinin yerini alır. Oda nesnelerinin bağlantıları oda değişince silinir; PLAYER, GAME ve ROOM_* bağlantıları kalır. Kayıt için fonksiyon EVENT ile tanımlanmalı.
- Maliyet: En fazla 128 bağlantı; her adımda bağlı olaylar taranır.

```c
On(catalog_object, ON_USE, CatalogEvent);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Damage

```c
bool Damage(int object, int amount);
```

Oyuncuya veya düşmana vuruş hissi, hasar animasyonu ve yenilgiyle birlikte hasar verir.

- Paket: Nesne ve dünya (core)
- Parametreler: object: PLAYER veya düşman kimliği; amount: 1..1000000
- Dönüş: Hasar uygulandıysa true; dokunulmazlık, kaçınma, ölü hedef veya geçersiz değerde false.
- Çağrı yeri: Game veya zamanlanmış iş.
- Etki: `write`
- Koşullar/hatalar: Oyuncuda dokunulmazlık ve kaçınma hasarı engeller. Can doğrudan değişsin istenirse Add(nesne, HEALTH, -n) kullanılır.
- Maliyet: O(1); bellek ayırmaz.

```c
Damage(PLAYER, 10);
```

[Kaynak](../../src/engine/core/properties.c) · [İlgili test](../../tests/properties_tests.c)

## Self

```c
int Self(void);
```

Çalışan olayın sahibini verir: kapı, alan, nesne ya da oda tutamacı.

- Paket: Nesne ve dünya (core)
- Parametreler: Parametre yok
- Dönüş: Olayın sahibi; olay dışında -1.
- Çağrı yeri: EVENT/ROOM fonksiyonu veya On ile bağlanan betik fonksiyonu içinde.
- Etki: `query`
- Koşullar/hatalar: Olay dışında -1. Olay içinde başka olay tetiklenirse önceki sahip geri gelir.
- Maliyet: O(1).

```c
int sahip = Self(); (void)sahip;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Player

```c
bool Player(f32 x, f32 y);
```

Oyuncuyu oluşturur veya konumlandırır.

- Paket: Oyuncu ve girdi (core)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Player(100, 100);
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/animag_tests.c)

## PlayerControl

```c
void PlayerControl(void);
```

Hazır oyuncu kontrolü: yürü, koş, saldır, kaçın. Envanter açıkken saldırmaz.

- Paket: Oyuncu ve girdi (core)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
PlayerControl();
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Pressed

```c
bool Pressed(int input);
```

Tuşun veya eylemin bu adımda yeni basıldığını sorgular.

- Paket: Oyuncu ve girdi (core)
- Parametreler: input: KEY_ tuşu (ham) veya INPUT_ eylemi (eşlenmiş tuş; UI odağındayken false)
- Dönüş: Basış kenarında true; aksi halde false.
- Çağrı yeri: Game içinde; her adım yeniden sor.
- Etki: `query`
- Koşullar/hatalar: Geçersiz tuş/eylem false döner; durum değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
if(Pressed(KEY_E)) Say("MERHABA"); if(Pressed(INPUT_USE)) Say("KULLAN");
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_model_tests.c)

## Held

```c
bool Held(int input);
```

Tuşun veya eylemin basılı tutulduğunu sorgular.

- Paket: Oyuncu ve girdi (core)
- Parametreler: input: KEY_ tuşu veya INPUT_ eylemi
- Dönüş: Basılıysa true; aksi halde false.
- Çağrı yeri: Game içinde; her adım yeniden sor.
- Etki: `query`
- Koşullar/hatalar: Geçersiz tuş/eylem false döner; durum değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
bool kosuyor = Held(INPUT_RUN); (void)kosuyor;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_model_tests.c)

## Released

```c
bool Released(int input);
```

Tuşun veya eylemin bu adımda bırakıldığını sorgular.

- Paket: Oyuncu ve girdi (core)
- Parametreler: input: KEY_ tuşu veya INPUT_ eylemi
- Dönüş: Bırakma kenarında true; aksi halde false.
- Çağrı yeri: Game içinde; her adım yeniden sor.
- Etki: `query`
- Koşullar/hatalar: Geçersiz tuş/eylem false döner; durum değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
if(Released(KEY_MOUSE_LEFT)) Say("BIRAKILDI");
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_model_tests.c)

## Bind

```c
bool Bind(int action, int key);
```

Bir eylemi fiziksel tuşa bağlar; tercih kaydında saklanır.

- Paket: Oyuncu ve girdi (core)
- Parametreler: action: INPUT_ eylemi veya INPUT_CUSTOM+n (en fazla 32 eylem); key: KEY_ tuşu
- Dönüş: Başarıda true; geçersiz istekte false ve eşleme değişmez.
- Çağrı yeri: Start veya Game.
- Etki: `write`
- Koşullar/hatalar: Saldırı ve kaçınma Escape'e veya birbirinin tuşuna bağlanamaz.
- Maliyet: O(1); bellek ayırmaz.

```c
Bind(INPUT_ATTACK, KEY_F);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/input_model_tests.c)

## MouseX

```c
f32 MouseX(void);
```

Game sırasında mantıksal ekran fare X konumunu okur.

- Paket: Oyuncu ve girdi (core)
- Parametreler: Parametre yok.
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
f32 x = MouseX(); (void)x;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_tests.c)

## MouseY

```c
f32 MouseY(void);
```

Game sırasında mantıksal ekran fare Y konumunu okur.

- Paket: Oyuncu ve girdi (core)
- Parametreler: Parametre yok.
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
f32 y = MouseY(); (void)y;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_tests.c)

## Room

```c
bool Room(int room);
```

ROOM_* odasına ertelenmiş geçiş ister; oda dosyası, kapılar, alanlar ve olaylar kendiliğinden kurulur.

- Paket: Oda (core)
- Parametreler: room: project.mag içindeki room kaydından üretilen ROOM_* tutamacı
- Dönüş: Başarıda true; bilinmeyen oda veya devam eden geçişte false.
- Çağrı yeri: Start veya oyun sırasında; geçiş sonraki adımda uygulanır.
- Etki: `request`
- Koşullar/hatalar: Oda project.mag içinde olmalı. Önceki odanın nesneleri, işleri ve oda nesnesi bağlantıları silinir. ROOM(AD) olayı varsa oda kurulunca çalışır.
- Maliyet: Oda dosyası okunur ve doğrulanır; sabit kapasiteler.

```c
Room(ROOM_OFFICE);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Here

```c
int Here(void);
```

Etkin odanın ROOM_* tutamacını verir.

- Paket: Oda (core)
- Parametreler: Parametre yok
- Dönüş: ROOM_* tutamacı; veri odası yoksa -1.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Kod ile kurulan eski oda kurucularında -1.
- Maliyet: O(1).

```c
if(Here() == ROOM_ARENA) Set(PLAYER, WEAPON, WEAPON_SWORD);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Go

```c
bool Go(int target);
```

ROOM_* odasına ya da kapının hedefine geçer.

- Paket: Oda (core)
- Parametreler: target: ROOM_* tutamacı veya kapı nesnesi
- Dönüş: Başarıda true; geçersiz hedef veya devam eden geçişte false.
- Çağrı yeri: Olay fonksiyonu veya Game içinde.
- Etki: `request`
- Koşullar/hatalar: Kapı ile geçişte oyuncu hedef odadaki karşı kapının önüne yerleşir. Menzil denetlenmez; kapının kullanım olayından çağır.
- Maliyet: Sabit kapasiteli geçiş isteği.

```c
Go(ROOM_HALL);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Door

```c
int Door(MagSide side, f32 offset, int room);
```

Duvar kenarında ROOM_* odasına açılan kapı kurar. Kullanım olayı bağlanmazsa kendiliğinden geçer.

- Paket: Oda (core)
- Parametreler: side: SIDE_LEFT/RIGHT/TOP/BOTTOM; offset: kenar boyunca piksel; room: hedef ROOM_* tutamacı
- Dönüş: Kapı tutamacı; hata halinde -1.
- Çağrı yeri: Oda kurulurken (ROOM veya oda verisi); duvarlar açık olmalı.
- Etki: `write`
- Koşullar/hatalar: Duvarlar açık, kapı kenara sığmalı, hedef oda project.mag içinde olmalı. Oda verisinde: door right 600 @room.hall [use Olay].
- Maliyet: Sabit kapasiteli nesne ayırma.

```c
int kapi = Door(SIDE_RIGHT, 300, ROOM_HALL); (void)kapi;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## RoomSize

```c
bool RoomSize(int width, int height);
```

Odanın dünya boyutunu ayarlar.

- Paket: Oda (core)
- Parametreler: width: genişlik, piksel; height: yükseklik, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: 1..100000; oyuncu, duvar ve nesneler sığmalı; platform modunda reddedilir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
RoomSize(800, 600);
```

[Kaynak](../../src/engine/core/rooms.c) · [İlgili test](../../tests/animag_tests.c)

## AddItem

```c
bool AddItem(int item, int count);
```

Eşya adedini artırır (en fazla 999).

- Paket: Envanter (core)
- Parametreler: item: tanımlı enum; count:1..999.
- Dönüş: Başarı.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
AddItem(0, 3);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## SpendItem

```c
bool SpendItem(int item, int count);
```

Yeterli eşya varsa adedi azaltır; yoksa hiçbir şey değişmez.

- Paket: Envanter (core)
- Parametreler: item: tanımlı enum; count:1..999.
- Dönüş: Başarı.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
SpendItem(0, 2);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## ItemCount

```c
int ItemCount(int item);
```

Envanterde eşya adedini okur.

- Paket: Envanter (core)
- Parametreler: item: Item kimliği
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Eşya kimliği (ITEM_AD); Item/ItemData tanım kurar, diğerleri tanımlı eşya ister; geçersiz sorgu false/0.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
int adet = ItemCount(0); (void)adet;
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/combat_example_tests.c)

## TradeItem

```c
bool TradeItem(int give, int take, int count);
```

İki farklı eşya arasında eşit adet atomik takas yapar.

- Paket: Envanter (core)
- Parametreler: give/take: tanımlı enumlar; count:1..999.
- Dönüş: Başarı; başarısızlık iki adedi de korur.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
TradeItem(0, 1, 2);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## UseItem

```c
bool UseItem(int item);
```

Eşyayı kullanır: verideki heal/weapon etkisini uygular ve keep yoksa bir adet harcar.

- Paket: Envanter (core)
- Parametreler: item: Item kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Etki uygulanamazsa (can dolu, can sistemi kapalı) eşya harcanmaz ve false döner.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
if(UseItem(0)) Say("KULLANILDI");
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## Pickup

```c
bool Pickup(int object, int item, int count);
```

Nesneyi toplanabilir yapar: oyuncu kullanınca eşya eklenir ve nesne kalkar.

- Paket: Envanter (core)
- Parametreler: object: nesne referansı; item: tanımlı enum; count:1..999.
- Dönüş: Yalnız alınan adımda true.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
Pickup(catalog_object, 0, 1);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Inventory

```c
void Inventory(void);
```

Envanteri MENU eylemiyle (varsayılan P) açıp kapatılır yapar; açıkken çizer.

- Paket: Envanter (core)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde her kare.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Komut kaydı sınırlı; çizim maliyeti metin uzunluğu ve piksel alanına bağlı.

```c
Inventory();
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## Talk

```c
bool Talk(int id);
```

Konuşmayı başlatır.

- Paket: Anlatı (core)
- Parametreler: id: diyalog ya da görev dosyasındaki numara (id|N); oyun dilinde DIALOGUE_AD ve QUEST_AD sabitleri.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: İçerik yüklenmeli; geçerli konuşma, boş modal alan ve bitmiş oda geçişi gerekir.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
Talk(0);
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## Say

```c
bool Say(const char* text);
```

Hazır konuşma panelinde bir metin açar.

- Paket: Anlatı (core)
- Parametreler: text: metin, kopyalama/kırpma koşulları aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: NULL/boş metin, 255 bayttan uzun metin, geçersiz işaret veya zaten açık konuşmada false. Metin kelimeyle sarılır ve 4 satırlık sayfalara bölünür (E: tamamla / sonraki sayfa / kapat); işaretler SayAs ile aynı.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Say("KAPI KILITLI");
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/camera_room_tests.c)

## Talking

```c
bool Talking(void);
```

Konuşma panelinin açık olup olmadığını sorgular.

- Paket: Anlatı (core)
- Parametreler: Parametre yok.
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool konusma = Talking(); (void)konusma;
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/camera_example_tests.c)

## StartQuest

```c
bool StartQuest(int id);
```

Başlamamış görevi başlatır.

- Paket: Anlatı (core)
- Parametreler: id: diyalog ya da görev dosyasındaki numara (id|N); oyun dilinde DIALOGUE_AD ve QUEST_AD sabitleri.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Yalnız başlamamış görev başlatılabilir; aksi halde false ve değişiklik yok.
- Maliyet: O(1); bellek ayırmaz.

```c
StartQuest(0);
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## AdvanceQuest

```c
bool AdvanceQuest(int id);
```

Görevi ilerletir; son adımda ödülleri tek işlemde verir.

- Paket: Anlatı (core)
- Parametreler: id: diyalog ya da görev dosyasındaki numara (id|N); oyun dilinde DIALOGUE_AD ve QUEST_AD sabitleri.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Aktif görev gerekir; son adımın ödülü verilemezse ilerleme dahil geri alınır.
- Maliyet: Durum bölgelerinin kopyası + en fazla 8 etki / 4 ödül; yedek bellek tekrar kullanılır.

```c
AdvanceQuest(0);
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## EndQuest

```c
bool EndQuest(int id, bool success);
```

Görevi başarıyla veya başarısız bitirir; başarıda kalan adımlar tamamlanır ve ödüller verilir.

- Paket: Anlatı (core)
- Parametreler: id: görev kimliği; success: true başarılı, false başarısız
- Dönüş: Başarıda true; görev etkin değilse false.
- Çağrı yeri: Oyun sırasında; anlatı Start içinde yüklenmiş olmalı.
- Etki: `write`
- Koşullar/hatalar: Ödül verilemezse hiçbir değişiklik kalmaz.
- Maliyet: Sabit kapasite.

```c
EndQuest(0, true);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Quest

```c
int Quest(int id);
```

Görev durumunu verir: 0 başlamadı, 1 sürüyor, 2 başarılı, 3 başarısız.

- Paket: Anlatı (core)
- Parametreler: id: diyalog ya da görev dosyasındaki numara (id|N); oyun dilinde DIALOGUE_AD ve QUEST_AD sabitleri.
- Dönüş: 0 başlamadı, 1 aktif, 2 tamamlandı, 3 başarısız; geçersiz kimlikte -1.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
int durum = Quest(0); (void)durum;
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## QuestStep

```c
int QuestStep(int id);
```

Tamamlanan görev adımlarını okur; geçersiz -1.

- Paket: Anlatı (core)
- Parametreler: id: diyalog ya da görev dosyasındaki numara (id|N); oyun dilinde DIALOGUE_AD ve QUEST_AD sabitleri.
- Dönüş: Tamamlanan adım sayısı; geçersiz kimlikte -1.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
QuestStep(0);
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## MiniTask

```c
bool MiniTask(int object, int mini);
```

Nesneyi mini oyuna bağlar: oyuncu kullanınca başlar, kazanılınca kilitlenir, kaybedince yeniden denenebilir.

- Paket: Mini oyun (core)
- Parametreler: object: nesne; mini: project.mag mini kaydından üretilen MINI_* veya kodla tanımlı mini oyun kimliği
- Dönüş: Başarı; okunmamış sonuç varken yeniden başlatmaz.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Kazanınca On(nesne, ON_DONE, Olay) çalışır. Oda değişince bağlantı silinir.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
MiniTask(catalog_object, 0);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## MiniStart

```c
bool MiniStart(int id);
```

Uygun durumda tanımlı mini oyunu başlatır.

- Paket: Mini oyun (core)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Tanımlı mini; başka mini/diyalog/geçiş yok; belgede satırlar önceden kurulmuş olmalı.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MiniStart(0);
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/combat_tests.c)

## MiniStatus

```c
int MiniStatus(int id);
```

Mini oyun sonucunu tüketmeden sorgular.

- Paket: Mini oyun (core)
- Parametreler: id: tanımlı mini oyun 0..15.
- Dönüş: MINI_NONE/RUNNING/WON/FAILED/CANCELLED; geçersizse -1.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `query`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
MiniStatus(0);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## MiniResult

```c
int MiniResult(int id);
```

Bitmiş sonucu yalnız bir kez verir.

- Paket: Mini oyun (core)
- Parametreler: id: mini oyun 0..15.
- Dönüş: MiniStatus değerleri; terminal sonuç okununca temizlenir.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
MiniResult(0);
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## Play

```c
bool Play(int object, int what);
```

Nesnede klip (CLIP_*) veya eylem (ACTION_*) oynatır.

- Paket: Animasyon ve ses (core)
- Parametreler: object: PLAYER veya düşman; what: CLIP_* ya da project.mag eyleminden üretilen ACTION_*
- Dönüş: Başarıda true; uygun değilse false.
- Çağrı yeri: Oyun sırasında.
- Etki: `request`
- Koşullar/hatalar: Eylem yalnız oyuncuda; görüntü, ses ve vuruş çizelgesi veride. Animasyon yüklü olmalı.
- Maliyet: O(1).

```c
Play(PLAYER, CLIP_HURT);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Playing

```c
bool Playing(int object);
```

Nesnede elle başlatılan klip veya eylem sürüyor mu?

- Paket: Animasyon ve ses (core)
- Parametreler: object: PLAYER veya düşman
- Dönüş: Sürüyorsa true.
- Çağrı yeri: Salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Geçersiz nesnede false.
- Maliyet: O(1).

```c
bool oynuyor = Playing(PLAYER); (void)oynuyor;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Sound

```c
bool Sound(int id);
```

SOUND_* sesini efekt kanalında bir kez çalar.

- Paket: Animasyon ve ses (core)
- Parametreler: id: project.mag sound kaydından üretilen SOUND_*
- Dönüş: Başarıda true; ses yüklü değilse false.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Ses project.mag içinde veya SoundData ile yüklenmiş olmalı; 16 ses aynı anda; dolarsa yeni ses en eski tek seferlik sesin yerini alır.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
Sound(SOUND_STEP);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## Music

```c
bool Music(int id);
```

Müzik grubunun döngülü parçasını değiştirir.

- Paket: Animasyon ve ses (core)
- Parametreler: id: Sound ile bağlanmış döngü sesi (SOUND_AD).
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
Music(0);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## Volume

```c
bool Volume(int bus, int percent);
```

Ses grubunun seviyesini yüzde olarak ayarlar.

- Paket: Animasyon ve ses (core)
- Parametreler: bus: ses grubu; percent: 0..100 anlık düzey.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
Volume(AUDIO_MUSIC, 40);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## StopAudio

```c
bool StopAudio(int bus);
```

Belirtilen ses grubunu durdurur.

- Paket: Animasyon ve ses (core)
- Parametreler: bus: AUDIO_EFFECTS, AUDIO_MUSIC, AUDIO_AMBIENCE veya AUDIO_UI.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
StopAudio(AUDIO_EFFECTS);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## UIPanel

```c
bool UIPanel(int anchor, int width, int height);
```

Sabit boyutlu, ekrana bağlanan UI panelini açar.

- Paket: UI ve çizim (core)
- Parametreler: anchor: UI_ köşe/merkez; width:120..1600; height:60..1600.
- Dönüş: Başarı; en fazla 8 panel.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIPanel(UI_CENTER,360,400);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIEnd

```c
void UIEnd(void);
```

Geçerli paneli kapatır.

- Paket: UI ve çizim (core)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIEnd();
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIText

```c
void UIText(const char* text);
```

Açık UIPanel içinde metin satırı ekler; panel yoksa üst durum satırını yazar.

- Paket: UI ve çizim (core)
- Parametreler: text: UTF-8 metin
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde her kare.
- Etki: `frame`
- Koşullar/hatalar: Panel içinde satıra sarılır; durum satırı 48 bayt. Oda başlığı oda verisindeki title satırından gelir.
- Maliyet: Sabit kapasite.

```c
UIText("KAPI KILITLI");
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## UIButton

```c
bool UIButton(int id, const char* text);
```

Fare/klavye ile etkinleşen düğme ekler.

- Paket: UI ve çizim (core)
- Parametreler: id: karede benzersiz 0..1023; text: tek satır etiket.
- Dönüş: Tıklama veya odaklı Enter basışında true.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIButton(1,"Devam");
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIToggle

```c
bool UIToggle(int id, const char* text, bool value);
```

Aç/kapat denetimi ekler.

- Paket: UI ve çizim (core)
- Parametreler: id: benzersiz; text: tek satır; value: mevcut değer.
- Dönüş: Yeni değer; oyun değişkenine ata.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIToggle(2,"Ses",true);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UISlider

```c
int UISlider(int id, const char* text, int value);
```

Yüzde ayarı ekler.

- Paket: UI ve çizim (core)
- Parametreler: id: benzersiz; text: tek satır; value:0..100; ok tuşu adımı 5.
- Dönüş: Yeni yüzde; oyun değişkenine ata.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UISlider(3,"Ses",50);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIHint

```c
void UIHint(const char* text);
```

Hazır arayüzün yardım metnini ayarlar.

- Paket: UI ve çizim (core)
- Parametreler: text: metin, kopyalama/kırpma koşulları aşağıda
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: NULL boş metin yapar; 96 bayt sınırı, fazlası kırpılır. Her Game çağrısında yeniden ver.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
UIHint("E ETKILESIM");
```

[Kaynak](../../src/engine/core/ui.c) · [İlgili test](../../tests/ui_tests.c)

## Rect

```c
void Rect(f32 x, f32 y, f32 width, f32 height, u32 color);
```

Açık renk parametresiyle dolu dikdörtgen çizer.

- Paket: UI ve çizim (core)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; width: genişlik, piksel; height: yükseklik, piksel; color: 0xRRGGBB renk
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Komut kaydı sınırlı; çizim maliyeti metin uzunluğu ve piksel alanına bağlı.

```c
Rect(20, 20, 100, 40, 0x90C8C0);
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_api_tests.c)

## Text

```c
void Text(f32 x, f32 y, u32 color, const char* text);
```

Açık renk parametresiyle metin çizer.

- Paket: UI ve çizim (core)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; color: 0xRRGGBB renk; text: metin, kopyalama/kırpma koşulları aşağıda
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Komut kaydı sınırlı; çizim maliyeti metin uzunluğu ve piksel alanına bağlı.

```c
Text(20, 20, 0xFFFFFF, "MERHABA");
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_helpers_tests.c)

## State

```c
bool State(void* state, int bytes, int version);
```

Oyunun kendi durum yapısını kayda ve geri sarmaya dahil eder; kayıt araçlarını açar.

- Paket: Kayıt (core)
- Parametreler: state: oyun durum yapısı; bytes: 1..65536; version: 1 ve üzeri sürüm
- Dönüş: Başarıda true; geçersiz boyutta false.
- Çağrı yeri: Start içinde, oda kurulmadan önce.
- Etki: `write`
- Koşullar/hatalar: Yapıdaki nesne tutamaçları kayıttan aynen döner; ayrıca bildirmek gerekmez. Sürüm değişince Migration gerekir.
- Maliyet: O(1).

```c
State(&catalog_data, sizeof(catalog_data), 1);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Migration

```c
bool Migration(int from_version, bool (*convert)(const void*, int, void*, int));
```

Eski sürümdeki oyun durumunu yeni State yapısına çeviren fonksiyonu bildirir.

- Paket: Kayıt (core)
- Parametreler: from_version: kaynak kullanıcı veri sürümü; convert: eski adres/boyut, yeni adres/boyut alan saf bool converter
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Kaynak sürüm >=1; NULL olmayan saf converter; en fazla 16 kaynak sürüm.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Migration(1, CatalogConvert);
```

[Kaynak](../../src/engine/core/snapshot_codec.c) · [İlgili test](../../tests/snapshot_tests.c)

## SaveGame

```c
bool SaveGame(const char* name);
```

Tam durumu ve dal ağacını kaydetme isteği kuyruğa alır.

- Paket: Kayıt (core)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Game içinde istek verilebilir; kare sonunda servis edilir.
- Etki: `request`
- Koşullar/hatalar: Ad 1..48 harf/rakam/_/-; Remember gerekir. true yalnız isteğin kabulü; sonucu Error()/SaveStatus ile izle. Uyumlu şema/aynı data; aynı anda tek işlem.
- Maliyet: İstek O(1); servis maliyeti durum/dosya boyutu ve gerekiyorsa tekrar adımlarıyla orantılı.

```c
SaveGame("quick");
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/replay_tree_tests.c)

## LoadGame

```c
bool LoadGame(const char* name);
```

Tam durum ve dal ağacını yükleme isteği kuyruğa alır.

- Paket: Kayıt (core)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Game içinde istek verilebilir; kare sonunda servis edilir.
- Etki: `request`
- Koşullar/hatalar: Ad 1..48 harf/rakam/_/-; Remember gerekir. true yalnız isteğin kabulü; sonucu Error()/SaveStatus ile izle. Uyumlu şema/aynı data; aynı anda tek işlem.
- Maliyet: İstek O(1); servis maliyeti durum/dosya boyutu ve gerekiyorsa tekrar adımlarıyla orantılı.

```c
LoadGame("quick");
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/replay_tree_tests.c)

## RestartGame

```c
void RestartGame(void);
```

Oyunun yeniden başlatılmasını talep eder.

- Paket: Kayıt (core)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `request`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
RestartGame();
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/camera_room_tests.c)

## Script

```c
bool Script(const char* file);
```

Oyun betiğini derler ve Start fonksiyonunu işlemsel çalıştırır.

- Paket: Betik (core)
- Parametreler: file: data/ altında UTF-8 .magc dosyası; en fazla 32767 bayt.
- Dönüş: Başarıda true; okuma/derleme/yürütme hatasında false.
- Çağrı yeri: C Start içinde, kaynak ve proje kurulumu sırasında.
- Etki: `write`
- Koşullar/hatalar: Kaynak hatası Error() içinde satır numarasıyla gelir. Hatalı Start yürütmesi geri alınır. VM için 20000 komut ve 32 frame sınırı.
- Maliyet: Yeni kaynakta token/komut sayısına bağlı derleme; aynı oturum kaynağı önbellekten kullanılır.

```c
Script("language_demo.magc");
```

[Kaynak](../../src/engine/core/script.c) · [İlgili test](../../tests/language_tests.c)

## ScriptEvent

```c
bool ScriptEvent(const char* name);
```

Adlandırılan parametresiz void betik fonksiyonunu işlemsel çalıştırır.

- Paket: Betik (core)
- Parametreler: name: parametresiz void/event betik fonksiyonunun adı.
- Dönüş: Başarıda true; olay bulunamazsa, betik etkin değilse veya yürütme hatasında false.
- Çağrı yeri: Ana oyun iş parçacığında; iç içe VM çağrısı reddedilir.
- Etki: `write`
- Koşullar/hatalar: 20000 komut bütçesi. Hatalı çağrı geri alınır ve betik durur.
- Maliyet: Çalışan komutlar ve native işlemler + durum kopyası.

```c
ScriptEvent("Pulse");
```

[Kaynak](../../src/engine/core/script.c) · [İlgili test](../../tests/language_tests.c)

## Expect

```c
bool Expect(bool condition, const char* text);
```

Her adımda kontrol edilen oyun kuralı. İlk ihlal adım numarasıyla hata kanalına yazılır.

- Paket: Doğrulama (core)
- Parametreler: condition: doğru olması gereken koşul; text: kuralın açıklaması
- Dönüş: Koşulun kendisi.
- Çağrı yeri: Game içinde her adım.
- Etki: `query`
- Koşullar/hatalar: Aynı kural bir kez raporlanır (en fazla 16 farklı kural). Oyunu durdurmaz.
- Maliyet: O(1).

```c
Expect(ItemCount(0) <= 1, "ANAHTAR EN FAZLA BIR KEZ ALINIR");
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Watch

```c
void Watch(const char* name, f32 value);
```

Değeri geliştirme göstergesinde adıyla gösterir.

- Paket: Doğrulama (core)
- Parametreler: name: en fazla 23 bayt ad; value: izlenen sayı
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde.
- Etki: `frame`
- Koşullar/hatalar: En fazla 12 ad; Debug derlemede ekranın sağ üstünde görünür.
- Maliyet: O(12).

```c
Watch("CAN", Get(PLAYER, HEALTH));
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## EVENT

```c
#define EVENT(name) MAG_EVENT_DEFINE(name, #name)
```

Olay fonksiyonu tanımlar ve program başlarken adıyla kaydeder. On, After, Every ve oda verisi bu adı kullanır.

- Paket: Nesne ve dünya (macro)
- Parametreler: name: fonksiyon adı; gövde süslü parantezle yazılır.
- Dönüş: Dönüş yok; void(void) fonksiyon tanımlar.
- Çağrı yeri: Dosya düzeyinde.
- Etki: `write`
- Koşullar/hatalar: Ad 63 baytı geçmemeli; 256 olaya kadar. Kayıt dosyası fonksiyonu adıyla bulur, adını değiştirme.
- Maliyet: Program başında bir kez kayıt.

```c
Say("MERHABA");
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## ROOM

```c
#define ROOM(name) MAG_EVENT_DEFINE(MagRoom_##name, "ROOM_" #name)
```

Oda kurulunca çalışan fonksiyon: ROOM(OFFICE) ROOM_OFFICE odasına girilince çalışır.

- Paket: Oda (macro)
- Parametreler: name: ROOM_ öneki olmadan oda adı (OFFICE).
- Dönüş: Dönüş yok.
- Çağrı yeri: Dosya düzeyinde.
- Etki: `write`
- Koşullar/hatalar: Oda nesneleri, kapılar ve bağlantılar kurulduktan sonra çalışır; Self() oda tutamacıdır.
- Maliyet: Oda girişinde bir kez.

```c
Say("ODA");
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

## Start

```c
void Start(void);
```

Kullanıcının başlangıç/yeniden başlatma kurulum callback'idir.

- Paket: Yaşam döngüsü (callback)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Motor çağırır; kullanıcı tanımlar. Doğrudan çağırma.
- Etki: `callback`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Kullanıcının yazdığı koda bağlı.

```c
Player(100, 100); Set(PLAYER, WALK_SPEED, 180);
```

[Kaynak](../../src/game/main_game.c) · [İlgili test](../../tests/animag_tests.c)

## Game

```c
void Game(void);
```

Kullanıcının simülasyon callback'idir; kurulumda dt=0 ile de çağrılır.

- Paket: Yaşam döngüsü (callback)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Motor çağırır; kullanıcı tanımlar. Doğrudan çağırma.
- Etki: `callback`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Kullanıcının yazdığı koda bağlı.

```c
PlayerControl();
```

[Kaynak](../../src/game/main_game.c) · [İlgili test](../../tests/animag_tests.c)

## VisualTime

```c
i64 VisualTime(void);
```

Simülasyonun görsel saatini milisaniye olarak okur.

- Paket: Saat ve matematik (advanced)
- Parametreler: Parametre yok.
- Dönüş: Mevcut saat, tam sayı milisaniye.
- Çağrı yeri: Start veya Game; saati okur, ilerletmez.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; hata üretmez.
- Maliyet: O(1); bellek ayırmaz.

```c
i64 zaman = VisualTime(); (void)zaman;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## Scheduled

```c
bool Scheduled(int job);
```

İş kimliğinin halen etkin olup olmadığını sorgular.

- Paket: Saat ve matematik (advanced)
- Parametreler: job: After/Every kimliği
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool etkin = Scheduled(catalog_job); (void)etkin;
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/persistence_tests.c)

## CheckedAdd

```c
bool CheckedAdd(i64 a, i64 b, i64* result);
```

Taşmayı denetleyerek iki i64 değeri toplar.

- Paket: Saat ve matematik (advanced)
- Parametreler: a: ilk işlenen; b: ikinci işlenen; result: yazılabilir i64 çıktı adresi
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: result NULL olamaz; i64 taşmada false, çıktı korunur; Error().
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
i64 sonuc = 0; CheckedAdd(20, 5, &sonuc);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## CheckedMul

```c
bool CheckedMul(i64 a, i64 b, i64* result);
```

Taşmayı denetleyerek iki i64 değeri çarpar.

- Paket: Saat ve matematik (advanced)
- Parametreler: a: ilk işlenen; b: ikinci işlenen; result: yazılabilir i64 çıktı adresi
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: result NULL olamaz; i64 taşmada false, çıktı korunur; Error().
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
i64 sonuc = 0; CheckedMul(20, 5, &sonuc);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## CheckedDiv

```c
bool CheckedDiv(i64 a, i64 b, i64* result);
```

Sıfıra bölme ve i64 taşmasını denetleyerek böler.

- Paket: Saat ve matematik (advanced)
- Parametreler: a: ilk işlenen; b: ikinci işlenen; result: yazılabilir i64 çıktı adresi
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: NULL çıktı, b=0 ve INT64_MIN/-1 reddedilir; çıktı korunur; Error().
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
i64 sonuc = 0; CheckedDiv(20, 5, &sonuc);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## ScaleValue

```c
bool ScaleValue(int id, i64 numerator, i64 denominator);
```

GAME sayacını tam sayı oranıyla ölçekler.

- Paket: Saat ve matematik (advanced)
- Parametreler: id: GAME sayacı (512..1023); numerator: pay; denominator: payda, sıfır olamaz
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: id 512..1023; ara çarpım i64 içinde kalmalı, bölen 0 olamaz; hatada eski sayaç korunur.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
ScaleValue(64, 3, 2);
```

[Kaynak](../../src/engine/core/timing.c) · [İlgili test](../../tests/timing_tests.c)

## SaveIdentity

```c
bool SaveIdentity(const char* identity);
```

Kayıtların ait olduğu oyunun kararlı adını belirler.

- Paket: Kayıt (advanced)
- Parametreler: identity: kararlı oyun kayıt adı
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: 1..63 bayt, boş olmayan kararlı oyun kimliği.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
SaveIdentity("ornek-oyun");
```

[Kaynak](../../src/engine/core/snapshot_codec.c) · [İlgili test](../../tests/replay_tree_tests.c)

## SaveStatus

```c
const char* SaveStatus(void);
```

Kayıt/yükleme işlem durumunu arayüz için okur.

- Paket: Kayıt (advanced)
- Parametreler: Parametre yok.
- Dönüş: Motorun tuttuğu metin; değiştirme/free etme. Sonraki işlem değiştirebilir; hata yoksa boş metin.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
const char* durum = SaveStatus(); (void)durum;
```

[Kaynak](../../src/engine/core/persistence.c) · [İlgili test](../../tests/persistence_tests.c)

## Background

```c
void Background(u32 color);
```

Arka plan rengini ayarlar ve temizleme komutu verir.

- Paket: Hazır paket (advanced)
- Parametreler: color: 0xRRGGBB renk
- Dönüş: Dönüş yok.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Background(0x182028);
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/camera_room_tests.c)

## PlayerSprite

```c
bool PlayerSprite(const char* file);
```

Oyuncuya eski sabit düzenli PNG sprite sayfasını bağlar.

- Paket: Animasyon (advanced)
- Parametreler: file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
PlayerSprite("sprites/hero.png");
```

[Kaynak](../../src/engine/core/animation.c) · [İlgili test](../../tests/animag_tests.c)

## PlayerAnimation

```c
bool PlayerAnimation(const char* file);
```

Oyuncuya .animag animasyon tanımını bağlar.

- Paket: Animasyon (advanced)
- Parametreler: file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
PlayerAnimation("@anim.hero");
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/animag_tests.c)

## EnemyAnimation

```c
bool EnemyAnimation(int enemy, const char* file);
```

Canlı düşmana .animag animasyon tanımını bağlar.

- Paket: Dövüş (advanced)
- Parametreler: enemy: canlı düşman kimliği; file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
EnemyAnimation(catalog_enemy, "@anim.hero");
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/animag_tests.c)

## HitFeel

```c
bool HitFeel(MagHitFeel preset);
```

Hazır vuruş hissi ayarını seçer.

- Paket: Vuruş hissi (advanced)
- Parametreler: preset: MagHitFeel ayarı
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
HitFeel(HIT_BALANCED);
```

[Kaynak](../../src/engine/core/combat_feedback.c) · [İlgili test](../../tests/hitfeel_tests.c)

## HitCamera

```c
void HitCamera(bool enabled);
```

Vuruş kaynaklı kamera etkisini açar veya kapatır.

- Paket: Vuruş hissi (advanced)
- Parametreler: enabled: true açar, false kapatır
- Dönüş: Dönüş yok.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
HitCamera(true);
```

[Kaynak](../../src/engine/core/combat_feedback.c) · [İlgili test](../../tests/hitfeel_tests.c)

## FrameSize

```c
bool FrameSize(int width, int height);
```

Eski sprite sayfasındaki bir kare boyutunu belirler.

- Paket: Animasyon (advanced)
- Parametreler: width: genişlik, piksel; height: yükseklik, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: width 1..2048, height 1..512; varsa sprite ızgarasına uymalı; Error().
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
FrameSize(16, 24);
```

[Kaynak](../../src/engine/core/animation.c) · [İlgili test](../../tests/camera_room_tests.c)

## AnimationSpeed

```c
bool AnimationSpeed(f32 frames_per_second);
```

Eski sprite animasyonunun saniyedeki kare sayısını ayarlar.

- Paket: Animasyon (advanced)
- Parametreler: frames_per_second: kare/saniye
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Sonlu 0..60 kare/saniye.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
AnimationSpeed(8);
```

[Kaynak](../../src/engine/core/animation.c) · [İlgili test](../../tests/sprite_tests.c)

## PropSprite

```c
bool PropSprite(int object, const char* file);
```

Nesneye PNG görseli bağlar.

- Paket: Etkileşim ve nesne (advanced)
- Parametreler: object: canlı nesne kimliği, indeks değil; file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
PropSprite(catalog_object, "@image.desk");
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/camera_room_tests.c)

## Walk

```c
void Walk(void);
```

Bu adım WASD/oklarla yürüme isteğini etkinleştirir.

- Paket: Hazır paket (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Walk();
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/animag_tests.c)

## Run

```c
void Run(void);
```

Bu adım Shift ile koşabilme isteğini etkinleştirir; Walk ile birlikte kullanılır.

- Paket: Hazır paket (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Walk(); Run();
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/animag_tests.c)

## Hit

```c
bool Hit(f32 x, f32 y, f32 width, f32 height);
```

Oyuncu kutusunun verilen dikdörtgenle çakışmasını sorgular.

- Paket: Hazır paket (advanced)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; width: genişlik, piksel; height: yükseklik, piksel
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool temas = Hit(200, 100, 40, 40); (void)temas;
```

[Kaynak](../../src/engine/core/packages.c) · [İlgili test](../../tests/ready_packages_tests.c)

## RoomPosition

```c
bool RoomPosition(f32 x, f32 y);
```

Odanın ortak haritadaki başlangıç konumunu ayarlar.

- Paket: Oda ve kamera (advanced)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Sonlu koordinatlar, mutlak değer <=1000000.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
RoomPosition(0, 0);
```

[Kaynak](../../src/engine/core/camera.c) · [İlgili test](../../tests/walls_scale_tests.c)

## RoomWalls

```c
void RoomWalls(void);
```

Odaya 32 piksel sınır duvarı ekler; yeterli alan gerekir.

- Paket: Oda ve kamera (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
RoomWalls();
```

[Kaynak](../../src/engine/core/camera.c) · [İlgili test](../../tests/combat_tests.c)

## RoomFade

```c
bool RoomFade(int milliseconds);
```

Oda geçişinin kararma süresini milisaniye cinsinden ayarlar.

- Paket: Oda ve kamera (advanced)
- Parametreler: milliseconds: 0..2000
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: 0..2000 ms; geçiş sürerken ayar değişmez. Veri dosyalarında (oda kaydı fade, ayar room_fade) süre saniyedir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
RoomFade(300);
```

[Kaynak](../../src/engine/core/camera.c) · [İlgili test](../../tests/save_demo_tests.c)

## CameraPan

```c
bool CameraPan(f32 x, f32 y, int milliseconds);
```

Kamerayı verilen sürede hedef konuma doğrusal kaydırır (ara sahne); Get(CAMERA, MOVING) sürerken 1.

- Paket: Oda ve kamera (advanced)
- Parametreler: x: kamera sol kenarı, piksel; y: kamera üst kenarı, piksel; milliseconds: 0..60000 süre (0 anında)
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Takibi kapatır; Follow(CAMERA, PLAYER, 0) yeniden takip ettirir. Oda sınırına kırpılır. Oyun saatiyle ilerler, duraklatmada durur.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
CameraPan(300, 200, 500);
```

[Kaynak](../../src/engine/core/camera.c) · [İlgili test](../../tests/cutscene_tests.c)

## Cutscene

```c
bool Cutscene(bool active);
```

Ara sahne kilidi: açıkken PlayerControl oyuncuya girdi vermez ve kullanım kapalıdır.

- Paket: Oda ve kamera (advanced)
- Parametreler: active: true ara sahne başlar, false biter
- Dönüş: Her zaman true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Kayda ve geri sarmaya girer. MoveTo, Play ve Say ara sahnede çalışır.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Cutscene(true);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/cutscene_tests.c)

## Cinema

```c
bool Cinema(const char* scene);
```

Ara sahneyi oynatır (Sinematik rolünde kurulan zaman çizelgesi). Sürerken oyuncu kilitlidir ve oyunun arayüzü gizlidir; atlanınca da aynı sonuca varır.

- Paket: Oda ve kamera (advanced)
- Parametreler: scene: "@cinema.x"
- Dönüş: Sahne başladıysa true; bilinmeyen içerikte ya da başka sahne sürerken false.
- Çağrı yeri: Olay ve Game içinde; Start'ta açılış sahnesi için de.
- Etki: `write`
- Koşullar/hatalar: Kayda ve geri sarmaya girer: sahnenin ortasında kaydedilen oyun oradan sürer. Oda kaydı: cinema @cinema.x [once].
- Maliyet: Sahne dosyası bir kez ayrıştırılır; 64 katman, 2048 anahtar, 512 işaret.

```c
Cinema("@cinema.giris");
```

[Kaynak](../../src/engine/core/cinema.c) · [İlgili test](../../tests/cinema_tests.c)

## CinemaActive

```c
bool CinemaActive(void);
```

Ara sahne sürüyor mu? Olayda: wait until !CinemaActive().

- Paket: Oda ve kamera (advanced)
- Parametreler: Parametre yok.
- Dönüş: Sürüyorsa true.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Son oda kurulana kadar true kalır.
- Maliyet: Sabit süre.

```c
bool suruyor = CinemaActive(); (void)suruyor;
```

[Kaynak](../../src/engine/core/cinema.c) · [İlgili test](../../tests/cinema_tests.c)

## CinemaSkip

```c
bool CinemaSkip(void);
```

Süren ara sahneyi atlar: kalan işaretler (olay, bayrak, eşya, yürüyüşün sonu, müzik) sırayla uygulanır; seçim ve konuşmada durur.

- Paket: Oda ve kamera (advanced)
- Parametreler: Parametre yok.
- Dönüş: Atladıysa true; sahne yoksa ya da seçim bekliyorsa false.
- Çağrı yeri: Olay ve Game içinde.
- Etki: `write`
- Koşullar/hatalar: Tek seferlik sesler, alt yazılar ve sarsıntı oynamaz.
- Maliyet: En çok 2048 işaret.

```c
CinemaSkip();
```

[Kaynak](../../src/engine/core/cinema.c) · [İlgili test](../../tests/cinema_tests.c)

## CinemaTime

```c
int CinemaTime(void);
```

Süren ara sahnenin geçen süresi.

- Paket: Oda ve kamera (advanced)
- Parametreler: Parametre yok.
- Dönüş: Milisaniye; sahne yoksa 0.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Konuşma, seçim ve duraklatma menüsünde ilerlemez.
- Maliyet: Sabit süre.

```c
int ms = CinemaTime(); (void)ms;
```

[Kaynak](../../src/engine/core/cinema.c) · [İlgili test](../../tests/cinema_tests.c)

## Collection

```c
int Collection(int kind);
```

Motor koleksiyonunun öğe sayısı: oda nesneleri, canlı düşmanlar, kapılar, alanlar ya da eldeki eşyalar.

- Paket: Nesne ve dünya (advanced)
- Parametreler: kind: COLLECTION_OBJECTS, COLLECTION_ENEMIES, COLLECTION_DOORS, COLLECTION_AREAS, COLLECTION_INVENTORY
- Dönüş: Öğe sayısı; geçersiz türde 0.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Betikte foreach (o in enemies) bu sayıyı her turda yeniden okur. Sıra nesne yuvası sırasıdır.
- Maliyet: O(nesne kapasitesi).

```c
int n = Collection(COLLECTION_ENEMIES); (void)n;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/cutscene_tests.c)

## CollectionAt

```c
int CollectionAt(int kind, int index);
```

Motor koleksiyonunun index sırasındaki öğesi: nesne tutamacı ya da (envanterde) eşya kimliği.

- Paket: Nesne ve dünya (advanced)
- Parametreler: kind: COLLECTION_* türü; index: 0..Collection(kind)-1
- Dönüş: Tutamaç ya da eşya kimliği; aralık dışında -1.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Döngüde silinen nesne sonraki öğeyi kaydırabilir; silmeden önce topla.
- Maliyet: O(nesne kapasitesi).

```c
int first = CollectionAt(COLLECTION_OBJECTS, 0); (void)first;
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/cutscene_tests.c)

## SayAs

```c
bool SayAs(const char* character, const char* text);
```

Konuşan karakterle Say: adı panelin üstünde, portresi solda; {mood ad} duyguyu değiştirir.

- Paket: Anlatı (advanced)
- Parametreler: character: @character.x; text: işaretli metin ({mood}, {shake}, {wave}, {color RRGGBB}, {pause ms})
- Dönüş: Başarıda true; geçersiz karakter, işaret veya açık konuşmada false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Bilinmeyen duygu ya da kapanmayan etiket reddedilir. Portreler karakter dosyasında: portrait|duygu|@image.x.
- Maliyet: Metin uzunluğuyla doğrusal düzen.

```c
SayAs("@character.guard", "{mood angry}DUR!");
```

[Kaynak](../../src/engine/core/presentation.c) · [İlgili test](../../tests/presentation_tests.c)

## TextSpeed

```c
bool TextSpeed(int characters_per_second);
```

Daktilo hızı: konuşma ve Say metni harf harf açılır; E önce sayfayı tamamlar.

- Paket: Anlatı (advanced)
- Parametreler: characters_per_second: 0 anında (varsayılan), 1..1000
- Dönüş: Başarıda true; aralık dışında false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Ayar dosyasında text_speed. Kayda ve geri sarmaya girer; konuşma oyun saatini durdursa da ilerler.
- Maliyet: O(1).

```c
TextSpeed(40);
```

[Kaynak](../../src/engine/core/presentation.c) · [İlgili test](../../tests/presentation_tests.c)

## TextTyping

```c
bool TextTyping(void);
```

Konuşma ya da Say sayfası daktiloyla hâlâ yazılıyorsa true.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Yazılıyorsa true; tamam ya da konuşma yoksa false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu.
- Etki: `query`
- Koşullar/hatalar: {pause} süreleri dahildir; E ile tamamlanan sayfa hemen false olur.
- Maliyet: Metin uzunluğuyla doğrusal düzen.

```c
bool yaziyor = TextTyping(); (void)yaziyor;
```

[Kaynak](../../src/engine/core/presentation.c) · [İlgili test](../../tests/presentation_tests.c)

## Font

```c
int Font(const char* name);
```

Projedeki fontu yükler ve tutamacını verir (TTF/OTF ya da resimden font; yedek zinciriyle).

- Paket: Yazı tipi (advanced)
- Parametreler: name: @font.x ya da pixel (yerleşik 5x7)
- Dönüş: Tutamaç (0 pixel); bulunamaz ya da yüklenemezse -1.
- Çağrı yeri: Kurulum ya da oyun sırasında; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Hata yazı tipi hata kanalına dosya:satır ile düşer. Aynı ad ikinci kez yüklenmez.
- Maliyet: İlk çağrıda dosya okuma; sonra O(font sayısı).

```c
int baslik = Font("@font.baslik"); (void)baslik;
```

[Kaynak](../../src/engine/core/fonts.c) · [İlgili test](../../tests/font_tests.c)

## FontDefault

```c
bool FontDefault(const char* name);
```

Text, Say ve konuşmanın varsayılan fontu (karakterin kendi fontu yoksa).

- Paket: Yazı tipi (advanced)
- Parametreler: name: @font.x ya da pixel
- Dönüş: Başarıda true; font yüklenemezse false.
- Çağrı yeri: Start içinde ya da oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Ayar dosyasında font @font.x. Kayda girer; sayfa düzeni fontla ölçüldüğü için oyun durumunu etkiler.
- Maliyet: O(1) (ilk yüklemeden sonra).

```c
FontDefault("pixel");
```

[Kaynak](../../src/engine/core/fonts.c) · [İlgili test](../../tests/font_tests.c)

## TextFont

```c
void TextFont(int font, f32 x, f32 y, u32 color, const char* text);
```

Verilen fontla metin çizer; eksik harf yedek fonttan.

- Paket: Yazı tipi (advanced)
- Parametreler: font: Font tutamacı; x, y: sol üst, piksel; color: 0xRRGGBB; text: en fazla 256 bayt (UTF-8)
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; her karede yeniden.
- Etki: `frame`
- Koşullar/hatalar: Geçersiz tutamaç pixel ile çizer.
- Maliyet: Komut kaydı sınırlı; glifler önbellekte.

```c
TextFont(0, 40, 40, 0xFFFFFF, "Merhaba");
```

[Kaynak](../../src/engine/core/fonts.c) · [İlgili test](../../tests/font_tests.c)

## TextMeasure

```c
int TextMeasure(int font, const char* text);
```

Metnin en geniş satırının piksel genişliği (kerning dahil); çizimden bağımsız.

- Paket: Yazı tipi (advanced)
- Parametreler: font: Font tutamacı; text: UTF-8 metin
- Dönüş: Genişlik, piksel.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Ekransız ve çizimli çalışmada aynı değer.
- Maliyet: Metin uzunluğuyla doğrusal.

```c
int genislik = TextMeasure(0, "MERHABA"); (void)genislik;
```

[Kaynak](../../src/engine/core/fonts.c) · [İlgili test](../../tests/font_tests.c)

## FontMissing

```c
int FontMissing(int font, const char* text);
```

Fontun ve yedeklerinin çizemediği ilk harf (Unicode kod noktası).

- Paket: Yazı tipi (advanced)
- Parametreler: font: Font tutamacı; text: UTF-8 metin
- Dönüş: Kod noktası; hepsi varsa 0.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: project_check aynı denetimle konuşma metinlerinde eksik harfi uyarır.
- Maliyet: Metin uzunluğuyla doğrusal.

```c
int eksik = FontMissing(0, "Ağ"); (void)eksik;
```

[Kaynak](../../src/engine/core/fonts.c) · [İlgili test](../../tests/font_tests.c)

## Language

```c
bool Language(const char* code);
```

Oyunun dilini seçer: lang/<kod>.tsv çevirileri (diyalog, seçenek, karakter, eşya, motor metinleri) ve motorun yerleşik Türkçe/İngilizce metinleri.

- Paket: Dil (advanced)
- Parametreler: code: en, tr, pt-br ... (2..8 harf); boş: kaynak metinler
- Dönüş: Başarıda true; dosya yoksa (en ve tr dışında), kod geçersizse ya da konuşma açıkken false.
- Çağrı yeri: Start içinde ya da konuşma kapalıyken; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Ayar dosyasında language en. Kayda girer; sayfa düzeni dile bağlıdır. Eksik çeviri kaynak metne düşer.
- Maliyet: İlk seçimde dosya okuma (en fazla 1 MiB, 8192 satır).

```c
Language("en");
```

[Kaynak](../../src/engine/core/translation.c) · [İlgili test](../../tests/translation_tests.c)

## LanguageCurrent

```c
const char* LanguageCurrent(void);
```

Etkin dil kodu; kaynak metinlerde boş.

- Paket: Dil (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dil kodu ya da boş metin.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Geçici gösterge; değiştirme.
- Maliyet: O(1).

```c
const char* dil = LanguageCurrent(); (void)dil;
```

[Kaynak](../../src/engine/core/translation.c) · [İlgili test](../../tests/translation_tests.c)

## Tr

```c
const char* Tr(const char* id, const char* fallback);
```

Kimliğin etkin dildeki çevirisi; yoksa fallback. Betik ve C metinleri için (ör. ui/kapi_kilitli).

- Paket: Dil (advanced)
- Parametreler: id: lang tablosundaki kimlik; fallback: kaynak metin
- Dönüş: Çeviri ya da fallback.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Boş çeviri eksik sayılır. Dönen metin dil değişene kadar geçerli.
- Maliyet: Tablo boyuyla doğrusal arama.

```c
Say(Tr("ui/kapi_kilitli", "Kapı kilitli."));
```

[Kaynak](../../src/engine/core/translation.c) · [İlgili test](../../tests/translation_tests.c)

## Screen

```c
bool Screen(const char* ui);
```

Veriyle tanımlı UI ekranını açar (editörde düzenlenen MAG_SCREEN dosyası); en üstteki ekran girdiyi alır.

- Paket: Görsel UI (advanced)
- Parametreler: ui: @ui.x
- Dönüş: Başarıda true (zaten açıksa da); bilinmeyen ya da bozuk ekranda false.
- Çağrı yeri: Start ya da oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Modal ekran oyun girdisini alır (UIHasFocus). En fazla 8 ekran. Kayda girer.
- Maliyet: İlk açılışta dosya okuma; çizim öğe sayısıyla doğrusal.

```c
Screen("@ui.pause");
```

[Kaynak](../../src/engine/core/screens.c) · [İlgili test](../../tests/screen_tests.c)

## ScreenClose

```c
bool ScreenClose(const char* ui);
```

Ekranı kapatır; boş metin en üsttekini kapatır.

- Paket: Görsel UI (advanced)
- Parametreler: ui: @ui.x ya da boş
- Dönüş: Kapandıysa true.
- Çağrı yeri: Oyun sırasında.
- Etki: `write`
- Koşullar/hatalar: Düğmenin close eylemi aynı işi yapar.
- Maliyet: O(ekran sayısı).

```c
ScreenClose("");
```

[Kaynak](../../src/engine/core/screens.c) · [İlgili test](../../tests/screen_tests.c)

## ScreenShown

```c
bool ScreenShown(const char* ui);
```

Ekran açık mı.

- Paket: Görsel UI (advanced)
- Parametreler: ui: @ui.x
- Dönüş: Açıksa true.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Geçersiz adda false.
- Maliyet: O(ekran sayısı).

```c
bool acik = ScreenShown("@ui.pause"); (void)acik;
```

[Kaynak](../../src/engine/core/screens.c) · [İlgili test](../../tests/screen_tests.c)

## ScreenButton

```c
bool ScreenButton(const char* name);
```

Bu karede en üst ekranda adıyla etkinleşen düğme ya da öğe.

- Paket: Görsel UI (advanced)
- Parametreler: name: öğe adı (ekran dosyasındaki)
- Dönüş: Bu karede etkinleştiyse true.
- Çağrı yeri: Game içinde.
- Etki: `query`
- Koşullar/hatalar: Eylemi olmayan düğmeler oyun koduna bu yolla bağlanır.
- Maliyet: O(1).

```c
if (ScreenButton("quit")) {}
```

[Kaynak](../../src/engine/core/screens.c) · [İlgili test](../../tests/screen_tests.c)

## QuitGame

```c
bool QuitGame(void);
```

Oyundan çıkış ister; platform döngüsü kapanır (editörde önizleme durur). UI quit eylemi aynı işi yapar.

- Paket: Görsel UI (advanced)
- Parametreler: Parametre yok.
- Dönüş: Her zaman true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `request`
- Koşullar/hatalar: Kayıt istenmez; gerekiyorsa önce SaveGame. Yeniden başlatma isteği temizler.
- Maliyet: O(1).

```c
QuitGame();
```

[Kaynak](../../src/engine/core/screens.c) · [İlgili test](../../tests/ready_screens_tests.c)

## SavePoint

```c
bool SavePoint(int object, int cost_item);
```

Nesneyi kayıt noktası yapar: kullanınca kayıt yuvaları açılır (@ui.saves yoksa 1. yuvaya kaydeder). Bedel eşyası verilirse her kayıt bir adet harcar.

- Paket: Kayıt (advanced)
- Parametreler: object: odadaki nesne; cost_item: eşya ya da -1 (bedelsiz)
- Dönüş: Başarıda true.
- Çağrı yeri: Oda kurulurken ya da oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçersiz nesne veya eşyada false. Oda kaydı: savepoint ad [@item.x]. Ayar save_anywhere false iken başka yerde kayıt reddedilir.
- Maliyet: O(bağlantı sayısı).

```c
bool ok = SavePoint(Find("altar"), -1); (void)ok;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/play_kit_tests.c)

## SaveAllowed

```c
bool SaveAllowed(void);
```

Şu an kayıt yapılabilir mi: save_anywhere false ise yalnız kullanılan kayıt noktasındayken true.

- Paket: Kayıt (advanced)
- Parametreler: Parametre yok.
- Dönüş: Kayıt serbestse true.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Bedel eşyası eksikse true dönse de kayıt reddedilir.
- Maliyet: O(1).

```c
bool olur = SaveAllowed(); (void)olur;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/play_kit_tests.c)

## RoomVisited

```c
bool RoomVisited(int room);
```

Odaya bu oyunda girildi mi. Harita ekranı (map öğesi) gezilen odaları ve kapıyla bilinenleri bundan çizer.

- Paket: Oda (advanced)
- Parametreler: room: ROOM_* tutamacı
- Dönüş: Girildiyse true.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Geçersiz odada false. En çok 64 oda izlenir.
- Maliyet: O(1).

```c
bool gitti = RoomVisited(Here()); (void)gitti;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/play_kit_tests.c)

## ReadDocument

```c
bool ReadDocument(int item);
```

Eşyanın page satırlarını belge okuyucuda açar; okuyucu açıkken oyun girdisi durur (E sonraki sayfa, Sol önceki, P kapatır).

- Paket: Envanter (advanced)
- Parametreler: item: page satırı olan eşya
- Dönüş: Açıldıysa true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `request`
- Koşullar/hatalar: Tanımsız eşya ya da page satırı yoksa false. Sayfalar çeviriden (<eşya>/pageN). Oda kaydı: read ad @item.x.
- Maliyet: O(1); çizim O(sayfa metni).

```c
(void)ReadDocument(0);
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/play_kit_tests.c)

## Combine

```c
int Combine(int a, int b);
```

İki eşyayı birleştirir: tarif eşya dosyasında (combine @item.b @item.c); ikisinden birer adet harcanır, sonuç eklenir.

- Paket: Envanter (advanced)
- Parametreler: a, b: farklı eşyalar, ikisi de envanterde
- Dönüş: Sonuç eşyası; yoksa -1.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Tarif yoksa, eşya eksikse ya da sonuç doluysa -1 ve hiçbir şey değişmez. Tarif iki yönde de geçerli.
- Maliyet: O(tarif sayısı).

```c
int sonuc = Combine(0, 1); (void)sonuc;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/play_kit_tests.c)

## HideSpot

```c
bool HideSpot(int object);
```

Nesneyi gizlenme noktası yapar: E ile saklanılır, E ile çıkılır. Saklanan oyuncuyu düşmanlar görmez, izlemez, vurmaz; oyuncu yürümez ve çizilmez.

- Paket: Oynanış paketleri (advanced)
- Parametreler: object: odadaki nesne
- Dönüş: Başarıda true.
- Çağrı yeri: Oda kurulurken ya da oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçersiz nesnede false. Oda kaydı: hide ad. Kovalamada düşman yakındayken saklanmak yakalanmaktır.
- Maliyet: O(bağlantı sayısı).

```c
bool ok = HideSpot(Find("wardrobe")); (void)ok;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/hide_chase_tests.c)

## TileAt

```c
int TileAt(const char* layer, f32 x, f32 y);
```

Odanın tilemap katmanında dünya noktasındaki hücreyi okur (tileset hücre numarası).

- Paket: Oynanış paketleri (advanced)
- Parametreler: layer: tilemap dosyasındaki katman adı; x, y: dünya koordinatı
- Dönüş: Hücre numarası (satır * sütun sayısı + sütun); boş hücre, harita dışı, bilinmeyen katman ya da tilemap yoksa -1.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Tilemap odanın tiles kaydından ilk kullanımda okunur; okunamazsa -1 ve oda kurulurken hata.
- Maliyet: O(katman sayısı).

```c
int tile = TileAt("ground", 100, 120); (void)tile;
```

[Kaynak](../../src/engine/core/tilemap.c) · [İlgili test](../../tests/tilemap_tests.c)

## SetTile

```c
bool SetTile(const char* layer, f32 x, f32 y, int tile);
```

Odanın tilemap katmanında dünya noktasındaki hücreyi oyun sırasında değiştirir (kapı açmak, duvar yıkmak).

- Paket: Oynanış paketleri (advanced)
- Parametreler: layer: katman adı; x, y: dünya koordinatı; tile: tileset hücre numarası, -1 boşaltır
- Dönüş: Başarıda true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Tilemap yoksa, nokta harita dışındaysa, katman bilinmiyorsa ya da oyun başına 256 değişen hücre aşılırsa false. Değişiklik kayıt durumudur: kayıtla gelir, geri sarmada geri döner; otomatik döşeme komşuları yeniden çözülür.
- Maliyet: O(değişiklik sayısı + harita).

```c
bool ok = SetTile("ground", 100, 120, 0); (void)ok;
```

[Kaynak](../../src/engine/core/tilemap.c) · [İlgili test](../../tests/tilemap_rules_tests.c)

## Climbing

```c
bool Climbing(void);
```

Oyuncunun ayağı tilemap merdiven hücresinde mi (merdivende yalnız dikey ve yavaş yürünür).

- Paket: Oynanış paketleri (advanced)
- Parametreler: Parametre yok.
- Dönüş: Merdivendeyse true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Tilemap ya da oyuncu yoksa false.
- Maliyet: O(katman sayısı).

```c
bool up = Climbing(); (void)up;
```

[Kaynak](../../src/engine/core/tilemap.c) · [İlgili test](../../tests/tilemap_rules_tests.c)

## Hidden

```c
bool Hidden(void);
```

Oyuncu şu an saklanıyor mu.

- Paket: Oynanış paketleri (advanced)
- Parametreler: Parametre yok.
- Dönüş: Saklanıyorsa true.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Oda değişince saklanma biter.
- Maliyet: O(1).

```c
bool saklandi = Hidden(); (void)saklandi;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/hide_chase_tests.c)

## Chase

```c
bool Chase(int enemy, int milliseconds);
```

Kovalama başlatır: düşman oyuncuyu nerede olursa olsun izler. Kaçış: süre dolması, görülmeden 3 sn saklanmak, odadan çıkmak (oda kaydında kaçış alanı da). Yakalanma: düşman yetişir ya da gözü önünde saklanılır.

- Paket: Oynanış paketleri (advanced)
- Parametreler: enemy: yaşayan düşman; milliseconds: 0 (sınırsız) ya da 1..3600000
- Dönüş: Başladıysa true.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Ölü/geçersiz düşmanda false. Oda kaydı: chase düşman tetik [escape alan] [time N] [done Olay] [caught Olay].
- Maliyet: O(1) başlatma; kare başına O(1).

```c
bool basladi = Chase(Find("stalker"), 20000); (void)basladi;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/hide_chase_tests.c)

## ChaseStatus

```c
int ChaseStatus(void);
```

Son kovalamanın durumu.

- Paket: Oynanış paketleri (advanced)
- Parametreler: Parametre yok.
- Dönüş: 0 yok, 1 sürüyor, 2 kaçıldı, 3 yakalandı.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Yeni kovalama başlayınca sıfırlanır.
- Maliyet: O(1).

```c
int durum = ChaseStatus(); (void)durum;
```

[Kaynak](../../src/engine/core/play_kit.c) · [İlgili test](../../tests/hide_chase_tests.c)

## PixelSize

```c
bool PixelSize(int size);
```

Düşük iç çözünürlük: dünya katmanı (temizleme, Game çizimleri, oda, nesneler, karakterler) her size x size blok tek mantıksal piksel olacak biçimde çizilir; tam sayı katlı büyütme. Arayüz etkilenmez.

- Paket: Görünüm (advanced)
- Parametreler: size: 1 (kapalı) .. 8
- Dönüş: Başarıda true; aralık dışında false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oyun geneli değer: ayar dosyasının pixel değerini değiştirir. Oda kaydı look pixel N yalnız o odada geçerlidir. İki çizici (yazılım, D3D11) aynı sonucu verir.
- Maliyet: Kare başına O(piksel).

```c
(void)PixelSize(4);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/look_tests.c)

## Vignette

```c
bool Vignette(int percent);
```

Kenarları karartır (merkezden uzaklığın karesiyle); köşelerde yüzde kadar kararma.

- Paket: Görünüm (advanced)
- Parametreler: percent: 0 (kapalı) .. 100
- Dönüş: Başarıda true; geçersiz değerde false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oyun geneli değer; oda kaydı look vignette 0..100 yalnız o odada. Arayüz etkilenmez.
- Maliyet: Kare başına O(piksel).

```c
(void)Vignette(40);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/look_tests.c)

## Grain

```c
bool Grain(int percent);
```

Film greni: mantıksal piksel başına deterministik gürültü (adım sayacına bağlı; aynı adım aynı desen, kayıt ve geri sarma sapmaz).

- Paket: Görünüm (advanced)
- Parametreler: percent: 0 (kapalı) .. 100 (kanal başına en çok ±32)
- Dönüş: Başarıda true; geçersiz değerde false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oyun geneli değer; oda kaydı look grain 0..100 yalnız o odada. Arayüz etkilenmez.
- Maliyet: Kare başına O(piksel).

```c
(void)Grain(15);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/look_tests.c)

## ColorGrade

```c
bool ColorGrade(int image, int percent);
```

Renk LUT'u ile renk düzenleme. LUT görseli S*S x S şerittir (x = mavi*S + kırmızı, y = yeşil; S 2..64); renk üç doğrusal örneklenir ve yüzde oranında karıştırılır.

- Paket: Görünüm (advanced)
- Parametreler: image: IMAGE_X (-1 kapatır); percent: 0..100 karışım
- Dönüş: Başarıda true; görsel yoksa ya da şerit ölçüsü yanlışsa false.
- Çağrı yeri: Her zaman; görsel ilk kullanımda yüklenir. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oyun geneli değer; ayar dosyası grade @image.x, oda kaydı look grade @image.x [0..100]. Arayüz etkilenmez.
- Maliyet: Kare başına O(piksel).

```c
(void)ColorGrade(-1, 0); /* LUT: ColorGrade(IMAGE_X, 80) */
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/look_tests.c)

## Particles

```c
int Particles(int preset, f32 x, f32 y, int milliseconds);
```

Hazır parçacık yayıcısı başlatır: PARTICLES_DUST, PARTICLES_RAIN, PARTICLES_SNOW, PARTICLES_FOG (ekran boyunca ortam), PARTICLES_EMBERS, PARTICLES_SMOKE (noktadan sürekli), PARTICLES_SPARKS ve PARTICLES_DEBRIS (bir kez patlama). Parçacıklar durum tutmaz; konumlar yayıcının tohumu ve yaşından hesaplanır, kayıt ve geri sarma sapmaz.

- Paket: Görünüm (advanced)
- Parametreler: preset: PARTICLES_*; x, y: dünya konumu (ortamda kullanılmaz); milliseconds: 0 sürekli, yoksa yayma süresi (en çok 3600000)
- Dönüş: Yayıcı kimliği 0..15; hazır, değer ya da yer geçersizse -1.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oda değişince yayıcılar silinir; oda kaydı: particles ad [x y] [time saniye] (veride adlar: dust, rain, snow, fog, embers, smoke, sparks). Dünya katmanında çizilir (görünüm uygulanır). En çok 48 yayıcı; biten yayıcının yeri yeniden kullanılır.
- Maliyet: Kare başına O(parçacık); ekransız koşuda hiç hesaplanmaz.

```c
int duman = Particles(PARTICLES_SMOKE, 320, 240, 0); (void)duman;
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/particles_tests.c)

## StopParticles

```c
bool StopParticles(int id);
```

Yayıcıyı durdurur; -1 hepsini durdurur.

- Paket: Görünüm (advanced)
- Parametreler: id: Particles dönüşü ya da -1
- Dönüş: Başarıda true; bilinmeyen yayıcıda false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Durdurulan yayıcının parçacıkları hemen kaybolur.
- Maliyet: O(1).

```c
(void)StopParticles(-1);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/particles_tests.c)

## RoomTransition

```c
bool RoomTransition(int style);
```

Oda geçişinin biçimi: TRANSITION_FADE (karar), TRANSITION_WIPE (perde), TRANSITION_IRIS (oyuncunun çevresinde daralan daire), TRANSITION_PIXEL (pikselleşip kararır). Süre RoomFade ile.

- Paket: Görünüm (advanced)
- Parametreler: style: TRANSITION_*
- Dönüş: Başarıda true; bilinmeyen biçimde false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oyun geneli değer; ayar room_transition, oda kaydı transition biçim (veride adlar: fade, wipe, iris, pixel; o odaya giriş ve çıkışta).
- Maliyet: Kare başına O(satır).

```c
(void)RoomTransition(TRANSITION_IRIS);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/particles_tests.c)

## Darkness

```c
bool Darkness(int percent);
```

Odanın karanlığı: dünya katmanı (1 - yüzde) ile çarpılır; ışıklar aldığını geri verir. Karanlıkta düşmanların görüşü oyuncunun bulunduğu yerin ışığıyla kısalır (en az %25).

- Paket: Işık ve ses (advanced)
- Parametreler: percent: 0 (aydınlık) .. 100
- Dönüş: Başarıda true; aralık dışında false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Oda değişince 0 olur; oda kaydı darkness N. Arayüz etkilenmez. İki çizici aynı sonucu verir.
- Maliyet: Kare başına O(piksel x ışık).

```c
(void)Darkness(70);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/atmosphere_tests.c)

## Light

```c
bool Light(int object, f32 radius, u32 color);
```

Nesneye (ya da PLAYER) ışık bağlar; ışık onu izler. Karanlığın aldığını rengiyle ve (1 - uzaklık/yarıçap)^2 düşümüyle geri verir.

- Paket: Işık ve ses (advanced)
- Parametreler: object: PLAYER ya da etkin nesne; radius: 0 (kaldırır) .. 4000 dünya pikseli; color: RRGGBB
- Dönüş: Başarıda true; nesne yoksa, değer geçersizse ya da 64 ışık doluysa false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Aynı nesneye yeniden çağrılırsa ışığı değişir. Oda değişince ışıklar silinir; oda kaydı light ad|player yarıçap RRGGBB.
- Maliyet: Kare başına O(piksel x ışık).

```c
(void)Light(PLAYER, 180, 0xFFE0B0);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/atmosphere_tests.c)

## Noise

```c
bool Noise(int object, f32 radius);
```

Nesnenin (ya da PLAYER) bulunduğu yerden ses çıkarır: yarıçap içindeki bekçi ve devriyeler duyar ve sesin geldiği yere bakmaya gider.

- Paket: Işık ve ses (advanced)
- Parametreler: object: PLAYER ya da etkin nesne; radius: 1..4000 dünya pikseli (oyuncu ölçeğiyle)
- Dönüş: Ses kuyruğa girdiyse true; saklanan oyuncu, geçersiz değer ya da adımda 8 sesten fazlası false.
- Çağrı yeri: Oyun sırasında; ses aynı ya da sonraki davranış adımında işlenir.
- Etki: `write`
- Koşullar/hatalar: Ses duvardan geçer. Koşan oyuncu ayar run_noise N ile kendiliğinden ses çıkarır.
- Maliyet: O(1); davranış adımında O(ajan x ses).

```c
(void)Noise(PLAYER, 260);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/atmosphere_tests.c)

## Heard

```c
bool Heard(int object);
```

Bekçi ya da devriye son davranış adımında bir ses duydu mu.

- Paket: Işık ve ses (advanced)
- Parametreler: object: davranışlı nesne (Guard, Patrol)
- Dönüş: Duyduysa true.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Duyan ajan sesin geldiği yere gider; Guard yarıçapı yalnız görmeyi belirler.
- Maliyet: O(1).

```c
bool duydu = Heard(Find("guard")); (void)duydu;
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/atmosphere_tests.c)

## Tension

```c
bool Tension(int percent);
```

Oyunun istediği gerilim. Geçerli gerilim hedefe akar (yukarı 40/sn, aşağı 20/sn); yönetmen açıksa hedef ikisinin büyüğüdür.

- Paket: Işık ve ses (advanced)
- Parametreler: percent: 0..100
- Dönüş: Başarıda true; aralık dışında false.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Müzik katmanları gerilim eşiğine göre açılıp kapanır (MusicLayer).
- Maliyet: O(1); adım başına O(ses).

```c
(void)Tension(80);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/tension_tests.c)

## TensionLevel

```c
int TensionLevel(void);
```

Geçerli gerilim.

- Paket: Işık ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: 0..100.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Adım içinde akar; aynı girdi aynı değeri verir.
- Maliyet: O(1).

```c
int gerilim = TensionLevel(); (void)gerilim;
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/tension_tests.c)

## MusicLayer

```c
bool MusicLayer(int sound, int from);
```

Ana müziğe gerilim katmanı ekler: aynı konumda döngüde çalar, gerilim eşiği geçince 1 saniyede açılır, altına inince kapanır.

- Paket: Işık ve ses (advanced)
- Parametreler: sound: SOUND_X (SoundData ile yüklü); from: 1..100 gerilim eşiği
- Dönüş: Başarıda true; ses yoksa, eşik geçersizse, 4 katman ya da 16 ses doluysa false.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Aynı ses yeniden verilirse eşiği değişir. Ana müzik başka parçaya geçerse ya da StopAudio(AUDIO_MUSIC) ile katmanlar silinir. Oda kaydı music_layer @sound.x eşik.
- Maliyet: O(ses).

```c
(void)MusicLayer(0, 50);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/tension_tests.c)

## Stinger

```c
bool Stinger(int id);
```

Müziğin üstünde bir kez çalan vurgu (bulundun, kapı açıldı): tempolu müzikte bir sonraki vuruşta başlar, çalarken müzik kısılır.

- Paket: Işık ve ses (advanced)
- Parametreler: id: SOUND_X (SoundData ile yüklü)
- Dönüş: Başarıda true; ses yoksa ya da 16 ses doluysa false.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Tempo project.mag kaydından: tempo @sound.muzik BPM [vuruş]. Tempo yoksa hemen başlar. Müzik grubunun düzeyiyle çalar.
- Maliyet: O(ses).

```c
(void)Stinger(0);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/sound_music_tests.c)

## SoundAt

```c
bool SoundAt(int id, f32 x, f32 y);
```

Dünyadaki bir noktada bir kez ses çalar: oyuncuya uzaklık düzeyi, yön sol/sağ kanalı belirler.

- Paket: Işık ve ses (advanced)
- Parametreler: id: SOUND_X; x, y: dünya koordinatı
- Dönüş: Başarıda true; ses yoksa, konum sonlu değilse ya da 16 ses doluysa false.
- Çağrı yeri: Oyun sırasında; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: 1200 birim yarıçap: yarıçapın %30'una kadar tam, yarıçapta sessiz. Odanın sürekli konumlu sesi oda kaydıyla: emitter @sound.x x y [yarıçap]. Başka karakterlerin adım sesi de yerinden duyulur.
- Maliyet: O(ses).

```c
(void)SoundAt(0, 400, 300);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/sound_music_tests.c)

## MusicBeat

```c
int MusicBeat(void);
```

Çalan müziğin kaçıncı vuruşta olduğunu söyler (döngü başında sıfırlanır); oyunu müzikle eşlemek için.

- Paket: Işık ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: Vuruş sırası; müzik yoksa ya da parçanın tempo kaydı yoksa -1.
- Çağrı yeri: Her zaman; tek ana iş parçacığı.
- Etki: `query`
- Koşullar/hatalar: Tempo project.mag kaydından: tempo @sound.muzik BPM [vuruş]. Tempolu müzikte yeni parça (Music) ve gerilim katmanları ölçü başında değişir.
- Maliyet: O(ses).

```c
int beat = MusicBeat(); (void)beat;
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/sound_music_tests.c)

## Director

```c
bool Director(bool enabled);
```

Deterministik gerilim yönetmeni: kovalama, arayan ya da ses duyan bekçi, yakın düşman, düşük can ve karanlıktan gerilim hesaplar; birikim, doruk (en çok 5 sn) ve dinlenme (8 sn) evreleriyle tempo verir.

- Paket: Işık ve ses (advanced)
- Parametreler: enabled: true açar, false kapatır
- Dönüş: Her zaman true.
- Çağrı yeri: Her zaman; tek ana iş parçacığı. Kayda girer.
- Etki: `write`
- Koşullar/hatalar: Ayar director true. Dinlenme evresinde (DirectorPhase 3) yeni tehdit çıkarmamak oyunun kararıdır.
- Maliyet: Adım başına O(nesne).

```c
(void)Director(true);
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/tension_tests.c)

## DirectorPhase

```c
int DirectorPhase(void);
```

Yönetmenin evresi.

- Paket: Işık ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: 0 kapalı, 1 birikim, 2 doruk, 3 dinlenme.
- Çağrı yeri: Her zaman; salt sorgu. Kayda girer.
- Etki: `query`
- Koşullar/hatalar: Doruk gerilim 75'e ulaşınca başlar.
- Maliyet: O(1).

```c
if (DirectorPhase() == 3) { /* dinlenme: yeni düşman yok */ }
```

[Kaynak](../../src/engine/core/look.c) · [İlgili test](../../tests/tension_tests.c)

## MiniFinish

```c
bool MiniFinish(int id, bool won);
```

Etkin mini oyunu sonuçla bitirir (ortak sözleşme): kazanıldı ya da kaybedildi. Özel (custom) mini oyun kendi olay fonksiyonundan çağırır.

- Paket: Mini oyun (advanced)
- Parametreler: id: etkin mini oyun (MiniCurrent); won: kazanıldı mı
- Dönüş: Bittiyse true.
- Çağrı yeri: Mini oyun sürerken; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Etkin değilse ya da id farklıysa false. Sonuç MiniStatus/MiniResult ile okunur; oda kaydında done/fail olayı çalışır.
- Maliyet: O(1).

```c
bool bitti = MiniFinish(MiniCurrent(), true); (void)bitti;
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/hide_chase_tests.c)

## MiniCurrent

```c
int MiniCurrent(void);
```

Etkin mini oyunun kimliği.

- Paket: Mini oyun (advanced)
- Parametreler: Parametre yok.
- Dönüş: Kimlik 0..15; yoksa -1.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Yok.
- Maliyet: O(1).

```c
int etkin = MiniCurrent(); (void)etkin;
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/hide_chase_tests.c)

## MiniEvent

```c
bool MiniEvent(int id, const char* name);
```

Özel (MINI_CUSTOM) mini oyunun olay fonksiyonunu bağlar: mini oyun sürerken her karede çalışır, ekranı çizer, MiniFinish ile biter. Veride: type custom + event Ad.

- Paket: Mini oyun (advanced)
- Parametreler: id: MINI_CUSTOM türünde mini oyun; name: EVENT ya da betik olay adı
- Dönüş: Bağlandıysa true.
- Çağrı yeri: Kurulumda; mini oyun açıkken değil.
- Etki: `write`
- Koşullar/hatalar: Tür custom değilse, ad boşsa ya da 47 baytı aşarsa false.
- Maliyet: O(1).

```c
bool ok = MiniEvent(0, "PuzzleStep"); (void)ok;
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/hide_chase_tests.c)

## Travel

```c
bool Travel(int door);
```

Yakındaki kapıyı kullanarak bağlı odaya geçiş ister.

- Paket: Etkileşim ve nesne (advanced)
- Parametreler: door: Door kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Travel(catalog_door);
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/walls_scale_tests.c)

## Arrived

```c
bool Arrived(int object);
```

Nesnenin son hedefe ulaşıp ulaşmadığını sorgular; tüketmez.

- Paket: Nesne (advanced)
- Parametreler: object: canlı nesne kimliği, indeks değil
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool vardi = Arrived(catalog_object); (void)vardi;
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_example_tests.c)

## CollisionBetween

```c
bool CollisionBetween(MagGroup a, MagGroup b, bool enabled);
```

İki grubun çarpışmasını simetrik olarak ayarlar.

- Paket: Nesne (advanced)
- Parametreler: a: ilk işlenen; b: ikinci işlenen; enabled: true açar, false kapatır
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Geçerli grup enumları; GROUP_TRIGGER çifti değiştirilemez; simetrik uygulanır.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
CollisionBetween(GROUP_ACTOR, GROUP_1, false);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## Entered

```c
bool Entered(int trigger);
```

Son tamamlanan adımda oyuncu bölgeye girdi mi sorgular; tüketmez.

- Paket: Nesne (advanced)
- Parametreler: trigger: Trigger kimliği
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Salt sorgu; etkin olmayan/geçersiz kimlikte false veya 0 olabilir. Kaynak bağlantısı kesin dönüş yolunu gösterir.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
if(Entered(catalog_trigger)) Set(GAME, 0, 1);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_example_tests.c)

## Exited

```c
bool Exited(int trigger);
```

Son tamamlanan adımda oyuncu bölgeden çıktı mı sorgular; tüketmez.

- Paket: Nesne (advanced)
- Parametreler: trigger: Trigger kimliği
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Salt sorgu; etkin olmayan/geçersiz kimlikte false veya 0 olabilir. Kaynak bağlantısı kesin dönüş yolunu gösterir.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
if(Exited(catalog_trigger)) Set(GAME, 0, 0);
```

[Kaynak](../../src/engine/core/world_objects.c) · [İlgili test](../../tests/world_tests.c)

## Interact

```c
bool Interact(int object);
```

Yakın nesnede E basışını değerlendirir ve kabul edilirse tüketir.

- Paket: Etkileşim ve nesne (advanced)
- Parametreler: object: canlı nesne kimliği, indeks değil
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `consume`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
if(Interact(catalog_object)) Say("MERHABA");
```

[Kaynak](../../src/engine/core/exploration.c) · [İlgili test](../../tests/camera_room_tests.c)

## Item

```c
int Item(int type);
```

Enum kimlikli eşya tanımı oluşturur veya mevcut kimliği döndürür.

- Paket: Envanter (advanced)
- Parametreler: type: eşya enum kimliği veya mini tür enumu
- Dönüş: Eşya kimliği; hatada -1.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Eşya kimliği (ITEM_AD); Item/ItemData tanım kurar, diğerleri tanımlı eşya ister; geçersiz sorgu false/0.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Item(0);
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## ItemData

```c
bool ItemData(int type, const char* file);
```

Eşya tanımını .mag dosyasından yükler; adet korunur.

- Paket: Envanter (advanced)
- Parametreler: type: eşya enum kimliği veya mini tür enumu; file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Eşya kimliği (ITEM_AD); Item/ItemData tanım kurar, diğerleri tanımlı eşya ister; geçersiz sorgu false/0.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
ItemData(0, "@item.battery");
```

[Kaynak](../../src/engine/core/item_data.c) · [İlgili test](../../tests/item_data_tests.c)

## ItemDescription

```c
bool ItemDescription(int item, const char* text);
```

Hazır envanterin eşya açıklamasını ayarlar.

- Paket: Envanter (advanced)
- Parametreler: item: Item kimliği; text: metin, kopyalama/kırpma koşulları aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Tanımlı eşya; en çok 399 bayt UTF-8 metin, \n yeni satır; çizerken pencereye göre satırlara bölünür.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
ItemDescription(0, "Küçük bir pil.");
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/item_data_tests.c)

## ItemName

```c
bool ItemName(int item, const char* name);
```

Hazır envanterin eşya adını ayarlar.

- Paket: Envanter (advanced)
- Parametreler: item: Item kimliği; name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Tanımlı eşya; 1..63 bayt UTF-8 metin, yazıldığı gibi görünür.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
ItemName(0, "Pil");
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## ItemIcon

```c
bool ItemIcon(int item, const char* file);
```

Eşyaya PNG ikon bağlar.

- Paket: Envanter (advanced)
- Parametreler: item: Item kimliği; file: data/ altı dosya veya @proje.kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Önbellek araması; yükleme çağrısında ilk kullanım dosya boyutu/çözmeye bağlı. Hata sorgusu O(1).

```c
ItemIcon(0, "@image.desk");
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## ItemGroup

```c
bool ItemGroup(int item, MagItemGroup group);
```

Eşyanın envanter kategorisini belirler.

- Paket: Envanter (advanced)
- Parametreler: item: Item kimliği; group: grup enumu
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Eşya kimliği (ITEM_AD); Item/ItemData tanım kurar, diğerleri tanımlı eşya ister; geçersiz sorgu false/0.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
ItemGroup(0, ITEM_CONSUMABLE);
```

[Kaynak](../../src/engine/core/inventory.c) · [İlgili test](../../tests/inventory_tests.c)

## UIAccent

```c
void UIAccent(u32 color);
```

Hazır arayüzün vurgu rengini ayarlar.

- Paket: UI (advanced)
- Parametreler: color: 0xRRGGBB renk
- Dönüş: Dönüş yok.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
UIAccent(0x90C8C0);
```

[Kaynak](../../src/engine/core/ui.c) · [İlgili test](../../tests/ui_tests.c)

## MiniGame

```c
bool MiniGame(int id, MagMiniType type);
```

Enum türüyle bir mini oyun tanımlar.

- Paket: Mini oyun (advanced)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda; type: eşya enum kimliği veya mini tür enumu
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Mini tanımları 0..15; tür MINI_LOCK..MINI_ALIGN. Aynı anda tek etkin mini.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MiniGame(0, MINI_LOCK);
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/combat_tests.c)

## MiniDifficulty

```c
bool MiniDifficulty(int id, int level);
```

Mini oyunun zorluğunu 1..5 arasında ayarlar.

- Paket: Mini oyun (advanced)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda; level: zorluk 1..5
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Tanımlı oyun, level 1..5; etkin mini oyun varken değişmez.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MiniDifficulty(0, 3);
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/minigame_tests.c)

## MiniTime

```c
bool MiniTime(int id, int milliseconds);
```

Mini oyunun süre sınırını milisaniye olarak belirler; 0 sınırsızdır.

- Paket: Mini oyun (advanced)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda; milliseconds: 0..3600000
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Tanımlı oyun; 0..3600000 ms, 0 sınırsız (mini dosyasında time saniyedir); etkin mini varken değişmez.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MiniTime(0, 30000);
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/minigame_tests.c)

## MiniDocuments

```c
bool MiniDocuments(int id, const char* left, const char* right);
```

Belge karşılaştırmanın iki metin sütununu tanımlar.

- Paket: Mini oyun (advanced)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda; left: sol belge satırları, satır sonu \n; right: sağ belge satırları, satır sonu \n
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Tanımlı MINI_DOCUMENTS; aynı sayıda 1..4 satır, satır başına 32 ASCII karakter; etkin mini varken değişmez.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
MiniDocuments(0, "AD ALI", "AD VELI");
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/minigame_tests.c)

## MiniActive

```c
bool MiniActive(void);
```

Herhangi bir mini oyun açık mı sorgular.

- Paket: Mini oyun (advanced)
- Parametreler: Parametre yok.
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Mini tanımları 0..15; tür MINI_LOCK..MINI_ALIGN. Aynı anda tek etkin mini.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool etkin = MiniActive(); (void)etkin;
```

[Kaynak](../../src/engine/core/minigames.c) · [İlgili test](../../tests/minigame_example_tests.c)

## Fight

```c
void Fight(void);
```

Bu adım ayarlı saldırı/kaçınma girişlerini işler.

- Paket: Dövüş (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
Fight();
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/animag_tests.c)

## AimMouse

```c
void AimMouse(bool enabled);
```

Fareyle saldırı yönlendirmesini açar/kapatır.

- Paket: Dövüş (advanced)
- Parametreler: enabled: true açar, false kapatır
- Dönüş: Dönüş yok.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
AimMouse(true);
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/animag_tests.c)

## Enemy

```c
int Enemy(f32 x, f32 y);
```

Konumu uygun yeni düşman oluşturur.

- Paket: Dövüş (advanced)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur.
- Etki: `write`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
int dusman = Enemy(500, 300); (void)dusman;
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/animag_tests.c)

## EnemyDefeated

```c
bool EnemyDefeated(int enemy);
```

Düşmanın yenildiği bilgisini bir kez okur ve tüketir.

- Paket: Dövüş (advanced)
- Parametreler: enemy: canlı düşman kimliği
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Kurulum veya etkin simülasyon; tek ana iş parçacığı.
- Etki: `consume`
- Koşullar/hatalar: Eşleşen sonuç yoksa false; true döndüğünde sonuç temizlenir, tekrar sorgu false verir.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
if(EnemyDefeated(catalog_enemy)) AddItem(0, 1);
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/combat_tests.c)

## BoundKey

```c
int BoundKey(int action);
```

Eylemin bağlı olduğu tuşu okur; ayar ekranı için.

- Paket: Girdi ve çizim (advanced)
- Parametreler: action: INPUT_ eylemi
- Dönüş: KEY_ değeri; eşleme yoksa -1.
- Çağrı yeri: Start veya Game.
- Etki: `query`
- Koşullar/hatalar: Geçersiz eylemde -1.
- Maliyet: O(1); bellek ayırmaz.

```c
int tus = BoundKey(INPUT_USE); (void)tus;
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/input_model_tests.c)

## DeltaTime

```c
f32 DeltaTime(void);
```

Mevcut Game çağrısının etkin saniye adımını okur.

- Paket: Girdi ve çizim (advanced)
- Parametreler: Parametre yok.
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
f32 dt = DeltaTime(); (void)dt;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_api_tests.c)

## Axis

```c
f32 Axis(int negative, int positive);
```

İki tuş veya eylemden -1/0/1 yön ekseni üretir.

- Paket: Girdi ve çizim (advanced)
- Parametreler: negative: eksi yön tuşu; positive: artı yön tuşu
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
f32 yon = Axis(KEY_A, KEY_D); (void)yon;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_helpers_tests.c)

## Clear

```c
void Clear(u32 color);
```

Arka plan temizleme çizim komutu üretir.

- Paket: Girdi ve çizim (advanced)
- Parametreler: color: 0xRRGGBB renk
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `frame`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Komut kaydı sınırlı; çizim maliyeti metin uzunluğu ve piksel alanına bağlı.

```c
Clear(0x182028);
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_api_tests.c)

## Button

```c
bool Button(f32 x, f32 y, f32 width, f32 height, const char* label);
```

Boyutları açık verilen düğme çizer ve basılmasını sorgular.

- Paket: Girdi ve çizim (advanced)
- Parametreler: x: yatay konum, piksel; y: düşey konum, piksel; width: genişlik, piksel; height: yükseklik, piksel; label: düğme yazısı
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Game içinde; adım/kare isteğini her çağrıda yeniden ver.
- Etki: `consume`
- Koşullar/hatalar: Geçerli kimlik/enum, sonlu sayılar ve uygun paket durumu gerekir; özel ret koşulları kaynak bağlantısında. Başarısız bool işlem false, nesne oluşturma -1 verir.
- Maliyet: Komut kaydı sınırlı; çizim maliyeti metin uzunluğu ve piksel alanına bağlı.

```c
if(Button(20, 20, 200, 40, "DEVAM")) Set(GAME, 0, 1);
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/input_tests.c)

## ImageLoad

```c
int ImageLoad(const char* file);
```

PNG görselini yükler; kart, masa ve parti oyunları odasız çizer.

- Paket: Girdi ve çizim (advanced)
- Parametreler: file: data/ altı PNG yolu veya @image.kimliği
- Dönüş: Görsel tutamacı (0 ve üzeri); bulunamazsa ya da sınır dolarsa -1 ve Error().
- Çağrı yeri: Start içinde (ilk yükleme dosyayı çözer); aynı ad aynı tutamacı döndürür.
- Etki: `write`
- Koşullar/hatalar: En çok 256 görsel ve 512 MiB çözülmüş piksel; yalnız data/ altı göreli yol.
- Maliyet: İlk çağrıda PNG çözme; sonra ad araması.

```c
int kart = ImageLoad("img/kart.png"); (void)kart;
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## ImageWidth

```c
int ImageWidth(int image);
```

Görselin piksel genişliği.

- Paket: Girdi ve çizim (advanced)
- Parametreler: image: ImageLoad tutamacı
- Dönüş: Genişlik, piksel; geçersiz tutamaçta 0.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Geçersiz tutamaç 0 verir.
- Maliyet: O(1).

```c
int genislik = ImageWidth(0); (void)genislik;
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## ImageHeight

```c
int ImageHeight(int image);
```

Görselin piksel yüksekliği.

- Paket: Girdi ve çizim (advanced)
- Parametreler: image: ImageLoad tutamacı
- Dönüş: Yükseklik, piksel; geçersiz tutamaçta 0.
- Çağrı yeri: Her zaman; salt sorgu.
- Etki: `query`
- Koşullar/hatalar: Geçersiz tutamaç 0 verir.
- Maliyet: O(1).

```c
int yukseklik = ImageHeight(0); (void)yukseklik;
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## DrawImage

```c
void DrawImage(int image, f32 x, f32 y, f32 width, f32 height);
```

Görselin tamamını verilen dikdörtgene ölçekleyerek çizer.

- Paket: Girdi ve çizim (advanced)
- Parametreler: image: ImageLoad tutamacı; x, y: sol üst, piksel; width, height: çizim boyu, piksel
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; her karede yeniden.
- Etki: `frame`
- Koşullar/hatalar: Geçersiz tutamaç ya da boy çizilmez. Ölçek 64 katı geçemez; art painted ayarında yumuşak.
- Maliyet: Komut kaydı sınırlı (adım başına 512 çizim).

```c
DrawImage(0, 40, 40, 128, 128);
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## DrawOpacity

```c
void DrawOpacity(int percent);
```

Sonraki çizimlerin (Rect, Text, görsel) saydamlığını verir; adımın sonuna kadar geçerlidir.

- Paket: Girdi ve çizim (advanced)
- Parametreler: percent: 0 görünmez, 100 tam
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; çizimden önce.
- Etki: `frame`
- Koşullar/hatalar: Her adım 100 ile başlar. Aralık dışı değer 0 ya da 100 sayılır.
- Maliyet: Yarı saydam çizim yazılım çizicide biraz daha pahalıdır; GPU çizicide fark yoktur.

```c
DrawOpacity(50);
```

[Kaynak](../../src/engine/core/draw_commands.c) · [İlgili test](../../tests/cinema_tests.c)

## DrawImagePart

```c
void DrawImagePart(int image, int sx, int sy, int sw, int sh, f32 x, f32 y, f32 width, f32 height);
```

Görselin bir parçasını ölçekleyerek çizer (dokuz parça panel, sayfa karesi).

- Paket: Girdi ve çizim (advanced)
- Parametreler: image: ImageLoad tutamacı; sx, sy, sw, sh: kaynak dikdörtgen, piksel; x, y: sol üst; width, height: çizim boyu, piksel
- Dönüş: Dönüş yok.
- Çağrı yeri: Game içinde; her karede yeniden.
- Etki: `frame`
- Koşullar/hatalar: Kaynak görselin dışına taşan parça çizilmez. Ölçek 64 katı geçemez.
- Maliyet: Komut kaydı sınırlı (adım başına 512 çizim).

```c
DrawImagePart(0, 0, 0, 16, 16, 40, 40, 64, 64);
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## ClickArea

```c
bool ClickArea(f32 x, f32 y, f32 width, f32 height);
```

Dikdörtgene bu adımda tıklandı mı; alan botların hedefi de olur.

- Paket: Girdi ve çizim (advanced)
- Parametreler: x, y: sol üst, piksel; width, height: alan boyu, piksel
- Dönüş: Bu adımda alana basıldıysa true; tıklama bir kez sayılır.
- Çağrı yeri: Game içinde; tıklanabilir her şey için her karede yeniden.
- Etki: `consume`
- Koşullar/hatalar: Aynı adımda tıklamayı ilk soran alır (Button ve UI düğmeleriyle ortak). Botlar bu adımın alanlarından birine tıklar.
- Maliyet: O(1); adım başına en çok 256 alan bota görünür.

```c
if (ClickArea(40, 40, 200, 60)) {}
```

[Kaynak](../../src/engine/core/canvas.c) · [İlgili test](../../tests/canvas_tests.c)

## Clamp

```c
f32 Clamp(f32 value, f32 minimum, f32 maximum);
```

Değeri alt/üst sınırlara sıkıştırır.

- Paket: Girdi ve çizim (advanced)
- Parametreler: value: atanan/sınırlanan değer; minimum: dahil alt sınır; maximum: üst sınır
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Sonlu girdiler ve minimum<=maximum gerekir; aksi halde NaN.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
f32 hiz = Clamp(120, 0, 100); (void)hiz;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_helpers_tests.c)

## Overlap

```c
bool Overlap(f32 ax, f32 ay, f32 aw, f32 ah, f32 bx, f32 by, f32 bw, f32 bh);
```

İki dikdörtgenin kesişmesini sorgular.

- Paket: Girdi ve çizim (advanced)
- Parametreler: ax: ilk kutu X, piksel; ay: ilk kutu Y, piksel; aw: ilk kutu genişlik, piksel; ah: ilk kutu yükseklik, piksel; bx: ikinci kutu X, piksel; by: ikinci kutu Y, piksel; bw: ikinci kutu genişlik, piksel; bh: ikinci kutu yükseklik, piksel
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Sonlu koordinat ve pozitif boyut; geçersizde false; yalnız kenar teması kesişme değildir.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool temas = Overlap(0, 0, 20, 20, 10, 10, 20, 20); (void)temas;
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/game_helpers_tests.c)

## ScriptStep

```c
bool ScriptStep(void);
```

Betik zamanlı olaylarını ve Game fonksiyonunu ortak bütçeyle çalıştırır.

- Paket: Oyun dili (advanced)
- Parametreler: Parametre yok.
- Dönüş: Başarıda true; yüklü/etkin betik yoksa veya yürütme hatasında false.
- Çağrı yeri: C Game içinde adım başına bir kez.
- Etki: `write`
- Koşullar/hatalar: Olaylar ve Game birlikte 20000 komut. VM hatası bu çağrıyı geri alır ve betiği durdurur; native false sonuçları otomatik hata değildir.
- Maliyet: Çalışan komutlar ve native işlemler + durum bölgelerinin kopya maliyeti; belleği yeniden kullanır.

```c
ScriptStep();
```

[Kaynak](../../src/engine/core/script.c) · [İlgili test](../../tests/language_tests.c)

## Narrative

```c
bool Narrative(void);
```

İçerik listesindeki karakter, konuşma ve görevleri yükler.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Start içinde Project sonrasında, sahne kurulmadan önce. Geçici tanımda doğrular; başarısız yükleme önceki tanımları değiştirmez. Error() ayrıntıyı verir.
- Maliyet: Dosya okuma, UTF-8 ve bağlantı doğrulama; geçici tanım belleği ayırır.

```c
Narrative();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## TalkActive

```c
bool TalkActive(void);
```

Konuşmanın açık olduğunu sorgular.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Koşul sağlanıyorsa true, aksi halde false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
TalkActive();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## TalkWaiting

```c
bool TalkWaiting(void);
```

Zorunlu seçim beklenip beklenmediğini sorgular.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Koşul sağlanıyorsa true, aksi halde false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
TalkWaiting();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## TalkNext

```c
bool TalkNext(void);
```

Metnin sonraki sayfasına veya düğümüne geçer.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Zorunlu seçimde false; seçim otomatik seçilmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
TalkNext();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## TalkCancel

```c
bool TalkCancel(void);
```

Konuşmayı kapatır.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Açık konuşma yoksa false; mevcut görevler geri alınmaz.
- Maliyet: O(1); bellek ayırmaz.

```c
TalkCancel();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## TalkNode

```c
const char* TalkNode(void);
```

Geçerli düğüm anahtarını okur.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Motorun tuttuğu düğüm anahtarı; konuşma yoksa boş metin.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: O(1); bellek ayırmaz.

```c
TalkNode();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## Choose

```c
bool Choose(const char* key);
```

Seçeneğin koşullarını yeniden denetleyip etkilerini atomik uygular.

- Paket: Anlatı (advanced)
- Parametreler: key: bu diyalog içindeki kalıcı seçenek anahtarı; görünen metni değil.
- Dönüş: Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `write`
- Koşullar/hatalar: Koşulları yeniden sınar. Etkilerden biri başarısızsa bütün etkiler geri alınır; Error() okunur.
- Maliyet: Durum bölgelerinin kopyası + en fazla 8 etki / 4 ödül; yedek bellek tekrar kullanılır.

```c
Choose("accept");
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## ChoiceAvailable

```c
bool ChoiceAvailable(const char* key);
```

Seçeneğin koşullarını durumu değiştirmeden sorgular.

- Paket: Anlatı (advanced)
- Parametreler: key: bu diyalog içindeki kalıcı seçenek anahtarı; görünen metni değil.
- Dönüş: Koşul sağlanıyorsa true, aksi halde false.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
ChoiceAvailable("accept");
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## ChoiceCount

```c
int ChoiceCount(void);
```

Görünür seçenek sayısını verir.

- Paket: Anlatı (advanced)
- Parametreler: Parametre yok.
- Dönüş: Görünür seçenek sayısı; konuşma yoksa 0.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
ChoiceCount();
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## ChoiceAt

```c
const char* ChoiceAt(int index);
```

Görünür seçeneğin anahtarını okur.

- Paket: Anlatı (advanced)
- Parametreler: index: görünür seçenek sırası; sıfır tabanlı.
- Dönüş: Motorun tuttuğu anahtar; geçersiz sırada boş metin. Değiştirme/free etme.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
ChoiceAt(0);
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## SoundData

```c
bool SoundData(int id, const char* file);
```

Ses kimliğine WAV dosyası bağlar. project.mag içindeki sound kayıtları bunu kendiliğinden yapar.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: ses yuvası (SOUND_AD); file: data yolu veya @sound kimliği.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
SoundData(0, "@sound.step");
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## UISound

```c
bool UISound(int id);
```

UI grubunda bir kez ses çalar; konuşma saatinden bağımsızdır.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: Sound ile bağlanmış ses yuvası (SOUND_AD).
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı (dolarsa en eski tek seferlik sesin yerine); PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
UISound(0);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## Ambience

```c
bool Ambience(int id);
```

Ortam grubunun döngülü parçasını değiştirir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: Sound ile bağlanmış döngü sesi (SOUND_AD).
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
Ambience(0);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## FadeAudio

```c
bool FadeAudio(int bus, int percent, int milliseconds);
```

Grubun sesini verilen sürede hedef seviyeye taşır.

- Paket: Animasyon ve ses (advanced)
- Parametreler: bus: ses grubu; percent: 0..100 hedef; milliseconds: 1..60000 süre.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
FadeAudio(AUDIO_MUSIC,0,500);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/media_tests.c)

## PlayClip

```c
bool PlayClip(int clip);
```

Oyuncuda klibi baştan oynatır; once klibi bitince otomatik harekete döner.

- Paket: Animasyon ve ses (advanced)
- Parametreler: clip: tanımlanmış CLIP_ sabiti.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
PlayClip(CLIP_HURT);
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/media_tests.c)

## QueueClip

```c
bool QueueClip(int clip);
```

Manuel once klibinin sonrasına tek geçiş ekler.

- Paket: Animasyon ve ses (advanced)
- Parametreler: clip: tek seferlik mevcut klipten sonra oynatılacak CLIP_ sabiti.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
QueueClip(CLIP_IDLE);
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/media_tests.c)

## StopClip

```c
void StopClip(void);
```

Manuel klip denetimini bırakır.

- Paket: Animasyon ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: Dönüş yok.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
StopClip();
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/media_tests.c)

## ClipDone

```c
bool ClipDone(void);
```

Manuel klibin tamamlanmasını bir kez tüketir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
ClipDone();
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/media_tests.c)

## AnimationEvent

```c
bool AnimationEvent(int id);
```

Oyuncunun animasyon kare işaretini bir kez tüketir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: 0..63 olay kimliği; okuma bekleyen işareti tüketir.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
AnimationEvent(0);
```

[Kaynak](../../src/engine/core/animag.c) · [İlgili test](../../tests/media_tests.c)

## EnemyClip

```c
bool EnemyClip(int enemy, int clip);
```

Düşmana tanımlı bir klibi manuel oynatır.

- Paket: Animasyon ve ses (advanced)
- Parametreler: enemy: yaşayan nesne referansı; clip: tanımlanmış CLIP_ sabiti.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
EnemyClip(catalog_enemy,CLIP_HURT);
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/media_tests.c)

## EnemyAnimationEvent

```c
bool EnemyAnimationEvent(int enemy, int id);
```

Düşmanın animasyon işaretini bir kez tüketir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: enemy: nesne referansı; id: tüketilecek 0..63 olay kimliği.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
EnemyAnimationEvent(catalog_enemy,0);
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/media_tests.c)

## Body

```c
bool Body(int object, f32 mass);
```

Nesneyi fizik gövdesi yapar (oyuncu iter, Push fırlatır); 0 kütle gövdeyi kaldırır.

- Paket: Nesne ve dünya (advanced)
- Parametreler: object: oda nesnesi (alan ve kapı değil); mass: 0.1..1000, 0 kaldırır
- Dönüş: Başarıda true; geçersiz nesne ya da kütlede false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Oda kaydı body ad [mass M] [friction F] [bounce B] [fixed] aynı şeyi veriden yapar. Odada en çok 64 gövde; gövdeler kutudur. Kayda girer.
- Maliyet: O(gövde sayısı); bellek ayırmaz.

```c
Body(Find("sandik"), 2);
```

[Kaynak](../../src/engine/core/physics.c) · [İlgili test](../../tests/physics_tests.c)

## Push

```c
bool Push(int object, f32 vx, f32 vy);
```

Gövdeye hız ekler (fırlatma); kütleye bölünür, sürtünme yavaşlatır.

- Paket: Nesne ve dünya (advanced)
- Parametreler: object: gövde; vx, vy: piksel/saniye
- Dönüş: Başarıda true; gövde değilse ya da sabit gövdede false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Duvara, nesneye ya da oyuncuya çarpınca durur ya da sekme oranıyla geri döner. Alan kaydı force ivme ve sürtünme çarpanı verir (eğim, buz).
- Maliyet: O(nesne sayısı) her adım.

```c
Push(Find("top"), 300, 0);
```

[Kaynak](../../src/engine/core/physics.c) · [İlgili test](../../tests/physics_tests.c)

## Pit

```c
bool Pit(int area, int damage);
```

Alanı çukur yapar: ayağı alana giren oyuncu düşer, hasar alır ve son güvenli yerine döner.

- Paket: Nesne ve dünya (advanced)
- Parametreler: area: bu odadaki alan; damage: 0 ve üstü, -1 ayardaki fall_damage (varsayılan 10)
- Dönüş: Başarıda true; alan değilse ya da odada 32 çukur varsa false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Atılırken (Boşluk) düşülmez; düşmanlar ve gövdeler çukura girmez, JUMP özelliği olan düşman üstünden atlar. Oda kaydı pit alan [damage N] [fall Olay], karo setinde pit 5 6. Kayda girer.
- Maliyet: O(1).

```c
(void)Pit(Find("bosluk"), 20);
```

[Kaynak](../../src/engine/core/obstacles.c) · [İlgili test](../../tests/obstacles_tests.c)

## Breakable

```c
bool Breakable(int object, int health);
```

Nesneyi kırılabilir yapar: vuruş, HitLine ve Damage canını azaltır; bitince kırılır ve çarpışması kalkar.

- Paket: Nesne ve dünya (advanced)
- Parametreler: object: oda nesnesi (düşman, alan ve kapı değil); health: 1 ve üstü
- Dönüş: Başarıda true; uygun olmayan nesnede ya da odada 64 kırılabilir nesne varsa false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Kırılınca nesnenin animasyonunda break klibi varsa oynar, yoksa broken görseli kalır, o da yoksa nesne kaybolur; ON_HURT ve ON_DEATH çalışır. Oda kaydı break ad can [effect AD] [sound @sound.x] [broken @image.x] [keep]. Kayda girer.
- Maliyet: O(kırılabilir nesne).

```c
(void)Breakable(Find("sandik"), 3);
```

[Kaynak](../../src/engine/core/obstacles.c) · [İlgili test](../../tests/obstacles_tests.c)

## Flee

```c
bool Flee(int object, f32 x, f32 y, f32 radius);
```

Düşmanın kaçış yoluna bir durak ekler: oyuncu yarıçapa girince sıradaki durağa koşar.

- Paket: Nesne ve dünya (advanced)
- Parametreler: object: düşman; x/y: durak (ayak kutusunun sol üstü); radius: 1..10000 piksel
- Dönüş: Başarıda true; durak oda dışındaysa ya da yolda 16 durak varsa false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Kaçarken saldırmaz (BEHAVIOR_FLEE); son durakta davranış biter ve kendini savunur. JUMP özelliği varsa alçak engeli ve çukuru atlar. Bittikten sonra yeniden çağrılırsa yeni yol başlar. Oda kaydı flee düşman yarıçap x y [x y ...] [done Olay]. Kayda girer.
- Maliyet: Durak başına yol araması.

```c
(void)Flee(Find("hirsiz"), 900, 400, 220);
```

[Kaynak](../../src/engine/core/obstacles.c) · [İlgili test](../../tests/obstacles_tests.c)

## Stat

```c
f32 Stat(int object, int property);
```

Statın ya da özelliğin güçlenmelerle birlikte şimdiki değerini verir.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: object: PLAYER ya da düşman; property: STAT_AD (project.mag stat satırı) ya da DAMAGE, SPEED, WALK_SPEED, COMBO_SPEED, COMBO_REACH, COMBO_ANGLE, DAMAGE_TAKEN gibi özellik
- Dönüş: Güçlenmiş değer; statı olmayan nesnede 0.
- Çağrı yeri: Her aşamada.
- Etki: `query`
- Koşullar/hatalar: Get taban değeri verir, Stat o anki güçlenmeleri ekler. Güçlenmeyen özellikte Get ile aynıdır.
- Maliyet: O(etkin güçlenme).

```c
f32 guc = Stat(PLAYER, DAMAGE); (void)guc;
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## Boost

```c
bool Boost(int object, int property, int percent, int milliseconds, int source);
```

Statı ya da özelliği bir süre yüzdeyle artırır ya da azaltır (hız, saldırı gücü, kalkan, yavaşlatma).

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: object: PLAYER ya da düşman; property: STAT_AD, DAMAGE, SPEED, COMBO_SPEED (saldırı hızı), COMBO_REACH, COMBO_ANGLE ya da DAMAGE_TAKEN; percent: -100..10000 (0 bu kaynağı kaldırır); milliseconds: 0..3600000 (0: kaldırılana kadar); source: güçlenmenin kaynağı, oyunun verdiği numara
- Dönüş: Başarıda true; güçlenmeyen özellikte, düşman olmayan nesnede ya da geçersiz değerde false.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Aynı kaynak yeniden verilirse süresi yenilenir, farklı kaynakların yüzdeleri toplanır. Yavaşlatma: SPEED eksi; kalkan: DAMAGE_TAKEN eksi. Süre konuşma ve menüde durur. Düşmanınki oda değişince biter, oyuncununki sürer. Aynı anda en çok 128.
- Maliyet: O(etkin güçlenme).

```c
(void)Boost(PLAYER, SPEED, 30, 4000, 1);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## Strike

```c
int Strike(int attacker, int target, int amount, int type);
```

Bir karakterin ötekine vurmasını sağlar: hedefin direnci düşülür, can çalma işler, hedef hits koleksiyonuna eklenir.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: attacker: vuran (PLAYER ya da düşman); target: PLAYER, düşman ya da kırılabilir nesne; amount: hasar, 1..1000000; type: DAMAGE_AD (project.mag damage satırı) ya da 0 (vuranın kendi türü)
- Dönüş: Verilen hasar; hedef ölü, teslim olmuş, dokunulmaz ya da girdi geçersizse 0.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Hasar = miktar × 100 / (100 + direnç statı) × DAMAGE_TAKEN. Damage dirence bakmayan ham hasardır. ON_HIT çalıştırmaz: ON_HIT olayının içinden zincirleme vuruş yapılabilir.
- Maliyet: Oda nesnesi sayısından bağımsız.

```c
(void)Strike(PLAYER, Find("kurt"), 20, 0);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## HitCircle

```c
int HitCircle(f32 x, f32 y, f32 radius, int damage);
```

Dairenin içindeki düşmanlara ve kırılabilir nesnelere vurur ya da onları yalnız bulur (patlama, girdap, kalkan darbesi).

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: x, y: merkez, dünya pikseli; radius: yarıçap, piksel; damage: her birine hasar, 0 yalnız bulur
- Dönüş: Dairedeki hedef sayısı.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Hedefler hits koleksiyonunda kalır: foreach (o in hits). Merkezle hedef arasındaki duvar keser. Direnç ve can çalma oyuncunun vuruşu gibi işler.
- Maliyet: Nesne sayısıyla doğrusal; bellek ayırmaz.

```c
int n = HitCircle(200, 200, 90, 15); (void)n;
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## NextTarget

```c
int NextTarget(int object, f32 radius);
```

Sıçrayan vuruşun bir sonraki hedefini bulur: nesneye en yakın, bu vuruşta henüz vurulmamış düşman.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: object: sıçramanın çıktığı PLAYER ya da nesne; radius: en çok uzaklık, piksel
- Dönüş: Düşmanın kimliği; yoksa -1.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `query`
- Koşullar/hatalar: hits koleksiyonundakiler, ölüler, teslim olanlar ve duvar arkasındakiler atlanır. Bulunana Strike yapılınca o da hits'e girer.
- Maliyet: Nesne sayısıyla doğrusal.

```c
int o = NextTarget(PLAYER, 160); if (o >= 0) (void)Strike(PLAYER, o, 10, 0);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## Beam

```c
bool Beam(const char* image, int from, int to, int milliseconds);
```

İki nesne arasına kısa süreli bir çizgi çizer (elektrik, ışın, zincir); nesneler hareket ederse çizgi de uzar.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: image: @image.x; from, to: PLAYER ya da oda nesneleri; milliseconds: 1..60000
- Dönüş: Başarıda true; görsel ya da nesne yoksa false.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Yalnız çizimdir, hasar vermez. Görsel, soldan sağa uzanan parça olarak yan yana döşenir. Aynı anda en çok 16; dolunca en eskisi gider.
- Maliyet: O(1).

```c
(void)Beam("@image.kivilcim", PLAYER, Find("kurt"), 150);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## Stun

```c
bool Stun(int object, int milliseconds);
```

Karakteri sersemletir: süre bitene kadar yürüyemez ve vuramaz.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: object: PLAYER ya da düşman; milliseconds: 1..60000
- Dönüş: Başarıda true; ölü, teslim olmuş ya da düşman olmayan nesnede false.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Animasyonunda stun adlı klip varsa o oynar. Ayarlar: boss_stun bosslarda sürenin yüzdesi, stun_again bu süre içindeki ikinci sersemletmeyi yarıya indirir. Get(nesne, STUNNED) okur.
- Maliyet: O(1).

```c
(void)Stun(Find("kurt"), 1200);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## Knockback

```c
bool Knockback(int object, int from, f32 distance);
```

Karakteri bir nesneden uzağa savurur; eksi uzaklık ona doğru çeker (girdap, kanca).

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: object: PLAYER ya da düşman; from: savuran PLAYER ya da nesne; distance: piksel, -2000..2000
- Dönüş: Başarıda true.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 0,15 saniyede kayar, duvarda ve nesnede durur. Çekilen, çekenin ötesine geçmez.
- Maliyet: O(1); hareket adım başına bir çarpışma taraması.

```c
(void)Knockback(Find("kurt"), PLAYER, 60);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## UseAbility

```c
bool UseAbility(int ability);
```

Oyuncunun yeteneğini kullanır: hakkı ve bedeli düşer, klibi ve olayı çalışır.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: ability: ABILITY_AD (project.mag ability satırı)
- Dönüş: Kullanıldıysa true; hak yoksa, bedel yetmiyorsa ya da oyuncu o an kullanamıyorsa false.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Yeteneğin tuşu varsa motor kendisi çağırır. Konuşma, menü, ara sahne, sersemlik, düşme ve atılma sırasında kullanılamaz.
- Maliyet: O(1) ve olayın kendisi.

```c
(void)UseAbility(0);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## AbilityCharges

```c
int AbilityCharges(int ability);
```

Yeteneğin şu an kullanılabilecek hak sayısını verir.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: ability: ABILITY_AD
- Dönüş: Hak sayısı; kapalı ya da bilinmeyen yetenekte 0.
- Çağrı yeri: Her aşamada.
- Etki: `query`
- Koşullar/hatalar: Ekranda {ABILITY.ad.charges} aynı sayıyı yazar.
- Maliyet: O(1).

```c
int hak = AbilityCharges(0); (void)hak;
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## AbilityTime

```c
int AbilityTime(int ability);
```

Sıradaki hakkın dolmasına kalan süreyi verir.

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: ability: ABILITY_AD
- Dönüş: Milisaniye; haklar doluysa 0.
- Çağrı yeri: Her aşamada.
- Etki: `query`
- Koşullar/hatalar: Bekleme, haste görevli statla kısalır: taban × 100 / (100 + değer). Ekranda {ABILITY.ad} saniye olarak yazar, bind=ABILITY.ad doluluk yüzdesidir.
- Maliyet: O(1).

```c
int ms = AbilityTime(0); (void)ms;
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## SetAbility

```c
bool SetAbility(int ability, bool enabled);
```

Yeteneği açar ya da kapatır (hikâyede kazanılan güç).

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: ability: ABILITY_AD; enabled: true açar, false kapatır
- Dönüş: Yetenek varsa true.
- Çağrı yeri: Start, Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: project.mag'de locked yazan yetenek kapalı başlar. Açılan yetenek dolu başlar. Kayda girer.
- Maliyet: O(1).

```c
(void)SetAbility(0, true);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## AbilityGive

```c
bool AbilityGive(int ability, int charges);
```

Yeteneğe hak geri verir (öldürünce yenilenen beceri).

- Paket: Statlar ve yetenekler (advanced)
- Parametreler: ability: ABILITY_AD; charges: eklenecek hak, en az 1
- Dönüş: Başarıda true; kapalı yetenekte false.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Haklar en çok project.mag'deki sayıya çıkar.
- Maliyet: O(1).

```c
(void)AbilityGive(0, 1);
```

[Kaynak](../../src/engine/core/stats.c) · [İlgili test](../../tests/stats_tests.c)

## RegionLevel

```c
int RegionLevel(int region);
```

Bölgenin düzeyini verir (çürüme, tehlike, kuşatma): değeri kaç eşiği geçtiyse o sayı.

- Paket: Bölgeler (advanced)
- Parametreler: region: REGION_AD (project.mag region satırı) ya da REGION_HERE (bulunulan odanın bölgesi)
- Dönüş: 0 (ilk eşiğin altı) .. eşik sayısı; bölge yoksa 0.
- Çağrı yeri: Her aşamada.
- Etki: `query`
- Koşullar/hatalar: Değerin kendisi oyun sayacıdır: GAME üzerinden okunur ve yazılır. Koşullarda REGION.ad>=2 yazılır.
- Maliyet: O(eşik sayısı).

```c
int duzey = RegionLevel(REGION_HERE); (void)duzey;
```

[Kaynak](../../src/engine/core/regions.c) · [İlgili test](../../tests/regions_tests.c)

## RegionRate

```c
bool RegionRate(int region, int percent);
```

Bölgenin değerinin değişme hızını ayarlar: 0 durdurur, 100 olağan, 200 iki katı.

- Paket: Bölgeler (advanced)
- Parametreler: region: REGION_AD ya da REGION_HERE; percent: 0..1000
- Dönüş: Bölge varsa ve yüzde sınırdaysa true.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: project.mag'deki rate (dakikada puan) bu yüzdeyle çarpılır. Kayda girer; yeni oyunda 100'e döner.
- Maliyet: O(1).

```c
(void)RegionRate(REGION_HERE, 50);
```

[Kaynak](../../src/engine/core/regions.c) · [İlgili test](../../tests/regions_tests.c)

## RoomRegion

```c
int RoomRegion(void);
```

Bulunulan odanın bölgesini verir.

- Paket: Bölgeler (advanced)
- Parametreler: Yok
- Dönüş: REGION_AD numarası; oda bir bölgede değilse -1.
- Çağrı yeri: Her aşamada.
- Etki: `query`
- Koşullar/hatalar: Oda dosyasındaki region kaydından gelir.
- Maliyet: O(1).

```c
int bolge = RoomRegion(); (void)bolge;
```

[Kaynak](../../src/engine/core/regions.c) · [İlgili test](../../tests/regions_tests.c)

## OtherSide

```c
bool OtherSide(void);
```

Oyuncuyu bulunduğu odanın öteki yüzüne (aynadaki hâline) geçirir; öteki yüzdeyse geri getirir.

- Paket: Bölgeler (advanced)
- Parametreler: Yok
- Dönüş: Geçiş başladıysa true; odanın öteki yüzü yoksa, konuşurken ya da geçiş sürerken false.
- Çağrı yeri: Oyun sırasında; genellikle aynanın use olayında.
- Etki: `request`
- Koşullar/hatalar: Oyuncu aynı yerin aynadaki karşılığında, sağı solu değişmiş yöne bakarak belirir; orada bir nesne varsa en yakın boş yere konur.
- Maliyet: Oda geçişi kadar.

```c
if (!OtherSide()) Say("Ayna yalnız beni gösteriyor.");
```

[Kaynak](../../src/engine/core/regions.c) · [İlgili test](../../tests/other_side_tests.c)

## HitLine

```c
int HitLine(f32 x0, f32 y0, f32 x1, f32 y1, f32 width, int damage);
```

Genişlikli düz çizgi boyunca düşmanlara vurur: içlerinden geçer, engel keser (mızrak, ışın gibi oyuna özgü saldırılar için).

- Paket: Dövüş (advanced)
- Parametreler: x0, y0: başlangıç, piksel; x1, y1: bitiş, piksel; width: çizginin genişliği, piksel; damage: her düşmana hasar, 0 yalnız bulur (hedefler hits koleksiyonunda)
- Dönüş: Vurulan düşman sayısı; geçersiz girdide 0.
- Çağrı yeri: Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: Uzunluk ya da genişlik 0 ise 0. Hedefin direnci düşülür. Her düşmana çağrı başına bir kez; düşman olmayan çarpışan nesne çizgiyi keser.
- Maliyet: Nesne sayısıyla doğrusal; bellek ayırmaz.

```c
int vurulan = HitLine(100, 200, 356, 200, 24, 12); (void)vurulan;
```

[Kaynak](../../src/engine/core/combat.c) · [İlgili test](../../tests/melee_tests.c)

## PlayAnimation

```c
bool PlayAnimation(int object, const char* name);
```

Oyuncuda, düşmanda ya da oda kaydı anim olan nesnede adlı klibi baştan oynatır; boş ad durdurur.

- Paket: Animasyon ve ses (advanced)
- Parametreler: object: PLAYER, düşman ya da anim kayıtlı nesne; name: durum adı (talk, open ...) ya da animasyonun özel klibi (otur, seans ...)
- Dönüş: Başarıda true; animasyonsuz nesne ya da bilinmeyen klip adında false.
- Çağrı yeri: Start, oda kurucusu, olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Özel klip .animag dosyasında clip <ad> satır sütun sayı fps loop|once ile tanımlanır (en çok 48). Oyuncu ve düşmanda once klip bitince hareket döner; nesnede son karesinde kalır. Kayda girer.
- Maliyet: O(klip sayısı); bellek ayırmaz.

```c
PlayAnimation(Find("moreau"), "seans");
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/custom_clip_tests.c)

## Inspect

```c
bool Inspect(const char* text);
```

İnceleme kutusu: bir nesneye bakınca çıkan, konuşanı ve portresi olmayan küçük yazı kutusu.

- Paket: Anlatı (advanced)
- Parametreler: text: işaretli metin; {key use}, {value x}, {count deaths}, {item item.x} de yazılır
- Dönüş: Başarıda true; boş, 1023 bayttan uzun ya da geçersiz metinde veya açık konuşmada false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Say gibi sayfa sayfa okunur ve oyunu durdurur. Yeri, boyu, resmi ve yazı tipi UI rolünde (İnceleme kutusu; window_note).
- Maliyet: O(metin); bellek ayırmaz.

```c
Inspect("Tozlu bir ayna.");
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## LookAt

```c
bool LookAt(const char* image, const char* text);
```

Yakından bakma: oda kararır, resim büyük gösterilir, altında inceleme yazısı çıkar.

- Paket: Anlatı (advanced)
- Parametreler: image: @image.x; text: inceleme yazısı, NULL ya da boş: yalnız resim
- Dönüş: Başarıda true; bilinmeyen resim ya da açık konuşmada false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Kutu kapanınca resim de kapanır. Konuşmada aynı iş için düğüme resim verilir (picture).
- Maliyet: O(metin).

```c
LookAt("@image.fotograf", "Arkasında bir tarih var.");
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## Tip

```c
bool Tip(const char* text);
```

Tuş istemi: "{key dodge} ile atıl". Aynı istem oynanış boyunca bir kez çıkar.

- Paket: Anlatı (advanced)
- Parametreler: text: işaretli metin; {key use} o işin şimdiki tuşunu tuş kapağıyla yazar (use, attack, dodge, run, move, menu, yetenek adı ya da tuş adı)
- Dönüş: Gösterilirse true; daha önce gösterildiyse ya da geçersiz metinde false.
- Çağrı yeri: Start, oda kurucusu, olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Oyunu durdurmaz. Süresi (ayar tip_time) dolunca ya da yazdığı tuşa basılınca kapanır; konuşma ve ekran açıkken bekler. Kayda girer.
- Maliyet: O(görülen istem sayısı).

```c
Tip("{key dodge} ile atıl.");
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## TipAlways

```c
bool TipAlways(const char* text, int milliseconds);
```

Tuş istemini her çağrıda gösterir (boss sahnesinde tekrar hatırlatma).

- Paket: Anlatı (advanced)
- Parametreler: text: Tip gibi; milliseconds: 500..60000, 0: ayardaki süre
- Dönüş: Başarıda true; geçersiz metin ya da sürede false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Ekrandaki istemin yerini alır.
- Maliyet: O(metin).

```c
TipAlways("{key attack} basılı tut.", 4000);
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## QuestGoal

```c
const char* QuestGoal(int id);
```

Süren görevin sıradaki adımında oyuncunun okuyacağı hedef.

- Paket: Anlatı (advanced)
- Parametreler: id: görev numarası (oyun dilinde QUEST_AD); -1 en son değişen süren görev.
- Dönüş: Hedef metni; görev sürmüyorsa ya da adımın metni yoksa boş metin.
- Çağrı yeri: Start sonrası her yer.
- Etki: `query`
- Koşullar/hatalar: Görev dosyasında step|1|metin ile yazılır, editörde Görevler kitabında. Ekranda aynı iş {GOAL} ya da {GOAL.quest.x} ile yapılır. Metin sonraki çağrılara kadar geçerlidir.
- Maliyet: O(değişim günlüğü).

```c
Tip(QuestGoal(-1));
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/talk_choice_tests.c)

## DialogueLine

```c
const char* DialogueLine(const char* dialogue);
```

Bir diyaloğun şimdi söyleyeceği metin; konuşma açılmaz, hiçbir şey değişmez.

- Paket: Anlatı (advanced)
- Parametreler: dialogue: @dialogue.x
- Dönüş: Metin (akıllı cevaplar ve koşullu dallar hesaba katılır); yoksa boş metin.
- Çağrı yeri: Start sonrası her yer.
- Etki: `query`
- Koşullar/hatalar: Defter satırı, ölüm ekranının sözü, duvardaki değişen yazı için. Ekranda aynı iş {LINE.dialogue.x} ile yapılır. Metin sonraki çağrılara kadar geçerlidir.
- Maliyet: O(diyaloğun düğümleri).

```c
Inspect(DialogueLine("@dialogue.duvar"));
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## JournalAdd

```c
bool JournalAdd(void);
```

Defterin şimdiki satırını notlara ekler (kaydedince kendiliğinden eklenir).

- Paket: Anlatı (advanced)
- Parametreler: Yok.
- Dönüş: Eklenirse true; ayarda journal yoksa ya da satır boşsa false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Satırlar ayardaki journal @dialogue.x diyaloğundan gelir; 'bir kez' satır yazılınca sıradaki not başka olur. En çok 64 not; dolunca en eskisi düşer.
- Maliyet: O(diyaloğun düğümleri).

```c
JournalAdd();
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## JournalCount

```c
int JournalCount(void);
```

Defterdeki not sayısı.

- Paket: Anlatı (advanced)
- Parametreler: Yok.
- Dönüş: 0..64.
- Çağrı yeri: Her yer.
- Etki: `query`
- Koşullar/hatalar: Ekranda liste kaynağı notes aynı notları gösterir.
- Maliyet: O(1).

```c
if (JournalCount() > 0) Say("Defterde not var.");
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## JournalNote

```c
const char* JournalNote(int index);
```

Defterden bir not; 0 en yenisi.

- Paket: Anlatı (advanced)
- Parametreler: index: 0..JournalCount()-1
- Dönüş: Notun metni; geçersiz sırada boş metin.
- Çağrı yeri: Her yer.
- Etki: `query`
- Koşullar/hatalar: Not yazıldığı andaki sayıları tutar; sayı içermeyen not etkin dile çevrilir.
- Maliyet: O(diyaloğun düğümleri).

```c
Text(20, 20, 0xFFFFFF, JournalNote(0));
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## Award

```c
bool Award(const char* name);
```

Bir başarımı verir: bildirimi çıkar ve oyuncunun dosyasında kalır.

- Paket: Anlatı (advanced)
- Parametreler: name: project.mag'deki award satırının adı
- Dönüş: İlk kez kazanılınca true; zaten kazanıldıysa ya da ad yoksa false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Koşulu olan başarım kendiliğinden kazanılır, bu çağrı gerekmez (editörde Veritabanı, Başarımlar). Kazanılanlar bütün kayıtlarda ortaktır; yeni oyun silmez.
- Maliyet: O(başarım).

```c
Award("ilk_adim");
```

[Kaynak](../../src/engine/core/awards.c) · [İlgili test](../../tests/story_access_tests.c)

## Awarded

```c
bool Awarded(const char* name);
```

Başarım kazanıldı mı?

- Paket: Anlatı (advanced)
- Parametreler: name: project.mag'deki award satırının adı
- Dönüş: Kazanıldıysa true; ad yoksa false.
- Çağrı yeri: Her yer.
- Etki: `query`
- Koşullar/hatalar: Ekranda ve koşullarda aynı iş: AWARD.ad (0/1), AWARDS kazanılan sayısı, AWARDS.max hepsi.
- Maliyet: O(başarım).

```c
if (Awarded("ilk_adim")) Say("Daha önce buradaydın.");
```

[Kaynak](../../src/engine/core/awards.c) · [İlgili test](../../tests/story_access_tests.c)

## Companion

```c
int Companion(const char* name);
```

Yoldaşın durumu: yanımızda mı, bir yerde mi bekliyor?

- Paket: Nesne ve dünya (advanced)
- Parametreler: name: yaratığın oda dosyasındaki adı
- Dönüş: 1 oyuncuyla geliyor, 2 bir odada bekliyor, 0 yoldaş değil, -1 öldü.
- Çağrı yeri: Her yer.
- Etki: `query`
- Koşullar/hatalar: SetCompanion değiştirir. Yaratığın COMPANION özelliği aynı değeri taşır. Koşullarda COMPANION.ad.
- Maliyet: O(yoldaş).

```c
if (Companion("rana") == 1) Say("Rana: Buradayım.");
```

[Kaynak](../../src/engine/core/companions.c) · [İlgili test](../../tests/companion_tests.c)

## SetCompanion

```c
bool SetCompanion(const char* name, int mode);
```

Yaratığı yoldaş yapar, bekletir, uzaktan çağırır ya da ayırır.

- Paket: Nesne ve dünya (advanced)
- Parametreler: name: yaratığın oda dosyasındaki adı; mode: 1 oyuncuyla gelir, 2 olduğu yerde bekler, 0 ayrılır (kendi odasına döner)
- Dönüş: Uygulandıysa true; ad bu odada değilse ve yoldaş da değilse false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Başka odada bekleyen yoldaş 1 ile çağrılınca hemen oyuncunun yanına gelir. Kapıdan birlikte geçince canı, adı, konuşması ve olayları onunla gelir; oyuncunun yolunu kesmez, vurulmaz. Ölen yoldaş geri gelmez. En çok 16.
- Maliyet: O(yoldaş + oda kaydı).

```c
SetCompanion("rana", 1);
```

[Kaynak](../../src/engine/core/companions.c) · [İlgili test](../../tests/companion_tests.c)

## TalkHistory

```c
bool TalkHistory(void);
```

Konuşma geçmişini açar: söylenen son satırlar, seçilen yanıtlar ve ara sahne yazıları.

- Paket: Anlatı (advanced)
- Parametreler: Yok.
- Dönüş: Açılırsa true; zaten açıksa false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: En çok 64 satır. Oyuncu konuşurken TAB ile de açar (ayar history_key); ekran düğmesinde eylem history. Pencerenin görünüşü window_history.
- Maliyet: O(1).

```c
TalkHistory();
```

[Kaynak](../../src/engine/core/talk_flow.c) · [İlgili test](../../tests/story_comfort_tests.c)

## PlayCount

```c
int PlayCount(int counter);
```

Oynayış sayacı: oyuncu kaç kez öldü, kayıt yükledi, kaydetti, yazıyı geçti; kaç dakika oynadı, oyunu kaç kez açtı.

- Paket: Anlatı (advanced)
- Parametreler: counter: COUNT_DEATHS, COUNT_LOADS, COUNT_SAVES, COUNT_SKIPS, COUNT_MINUTES, COUNT_OPENS
- Dönüş: Sayaç; bilinmeyen sayaçta 0.
- Çağrı yeri: Her yer.
- Etki: `query`
- Koşullar/hatalar: Eski kayıt yüklenince geri gitmez (aynı oynanışın en büyük değeri). Diyalogda koşul türü sayaç (count) ve metinde {count deaths} aynı değeri okur. COUNT_OPENS yalnız oyun penceresinde sayılır.
- Maliyet: O(1).

```c
if (PlayCount(COUNT_DEATHS) >= 10) Say("On kez öldün.");
```

[Kaynak](../../src/engine/core/tale.c) · [İlgili test](../../tests/story_kit_tests.c)

## Effect

```c
bool Effect(const char* animation, f32 x, f32 y, int angle);
```

Bir animasyonu dünyada bir noktada bir kez oynatır ve kaldırır: vuruş izi, kıvılcım, toz, büyü.

- Paket: Görünüm (advanced)
- Parametreler: animation: @anim.id (bekleme klibi oynar); x, y: nokta, dünya pikseli (karenin pivotu, yoksa ortası oraya oturur); angle: derece, 0 sağ, 90 aşağı; tek yönlü sayfa döner, 4/8 yönlü sayfa o yönün satırını çizer
- Dönüş: Başarıda true; bilinmeyen animasyon ya da geçersiz yer için false.
- Çağrı yeri: Start, oda kurucusu, olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Nesnelerle birlikte ayak çizgisine göre sıralanır. Aynı anda en çok 48; dolunca en eskisi kalkar. Oda değişince silinir; kayda ve geri sarmaya girer. Karakterin karesine bağlamak için animasyonda cue kaydı vardır.
- Maliyet: O(efekt sayısı); bellek ayırmaz.

```c
Effect("@anim.kivilcim", 320, 240, 0);
```

[Kaynak](../../src/engine/core/spots.c) · [İlgili test](../../tests/spots_tests.c)

## EffectOn

```c
bool EffectOn(int object, const char* animation, int milliseconds);
```

Animasyonu bir nesnenin üstünde oynatır; nesneyle birlikte gider (sersemleme yıldızları, kalkan, iyileşme).

- Paket: Görünüm (advanced)
- Parametreler: object: PLAYER ya da görünen nesne (süre 0 ise gizli nesnede de bir kez oynar); animation: @anim.id; milliseconds: 0 bir kez, yoksa süre boyunca döner (en çok 3600000)
- Dönüş: Başarıda true; görünmeyen nesne, bilinmeyen animasyon ya da geçersiz sürede false.
- Çağrı yeri: Start, oda kurucusu, olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Gövdenin ortasında, nesnenin hemen önünde çizilir. Nesne yok olur ya da gizlenirse efekt de biter. Kayda girer.
- Maliyet: O(efekt sayısı); bellek ayırmaz.

```c
EffectOn(PLAYER, "@anim.kalkan", 2000);
```

[Kaynak](../../src/engine/core/spots.c) · [İlgili test](../../tests/spots_tests.c)

## Stretch

```c
bool Stretch(int object, f32 x, f32 y, int milliseconds);
```

Karakterin elinden verilen noktaya parça parça uzanır ve geri çekilir (kamçı, ışık kılıcı, zincir, kanca).

- Paket: Görünüm (advanced)
- Parametreler: object: PLAYER ya da düşman; x, y: hedef, dünya pikseli; milliseconds: toplam süre, 1..60000
- Dönüş: Başarıda true; animasyonunda stretch kaydı olmayan karakterde ya da geçersiz değerde false.
- Çağrı yeri: Olay veya Game.
- Etki: `write`
- Koşullar/hatalar: Görünüşü animasyonun ilk stretch kaydı verir: parça görseli, uç görseli, çıkış ve dönüş süresi. Yalnız çizimdir; vuruş için HitLine ya da Damage kullan. Nesne başına bir tane, en çok 8. Kayda girer.
- Maliyet: O(1); bellek ayırmaz.

```c
Stretch(PLAYER, 400, 300, 500);
```

[Kaynak](../../src/engine/core/spots.c) · [İlgili test](../../tests/spots_tests.c)

## Attach

```c
bool Attach(int object, int image, int grip_x, int grip_y);
```

Karakterin eline (silah kemiği ya da sayfanın el noktası) görsel takar.

- Paket: Animasyon ve ses (advanced)
- Parametreler: object: PLAYER veya düşman; image: IMAGE_* içerik sırası, -1 çıkarır; grip_x, grip_y: görselin tutma noktası (piksel)
- Dönüş: Başarıda true; animasyonsuz nesne, bilinmeyen görsel ya da geçersiz nokta için false.
- Çağrı yeri: Start, oda kurucusu veya Game.
- Etki: `write`
- Koşullar/hatalar: Görsel kemikle döner ve aynalanır; çizim karakterin üstündedir. Kayda girer.
- Maliyet: O(1); bellek ayırmaz.

```c
Attach(PLAYER, -1, 0, 0);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/animation_v2_tests.c)

## ActionData

```c
bool ActionData(int id, const char* file);
```

Animasyon, ses, vuruş ve olay işaretlerini bir eylem kimliğine yükler.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: 0..15 eylem yuvası; file: data yolu veya @action kimliği.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
ActionData(0,"@action.swing");
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## PlayAction

```c
bool PlayAction(int id);
```

Yüklü eylemi oyuncuda tek çağrıyla başlatır.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: ActionData ile bağlanmış 0..15 eylem yuvası.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
PlayAction(0);
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## StopAction

```c
bool StopAction(void);
```

Eylemi iptal eder; geçmiş etkileri geri almaz.

- Paket: Animasyon ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
StopAction();
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## ActionActive

```c
bool ActionActive(void);
```

Bir eylemin sürüp sürmediğini sorgular.

- Paket: Animasyon ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `query`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
ActionActive();
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## ActionDone

```c
bool ActionDone(void);
```

Başarılı eylem tamamlanmasını bir kez tüketir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: Parametre yok.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
ActionDone();
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## ActionEvent

```c
bool ActionEvent(int id);
```

Eylemdeki numaralı işareti bir kez tüketir.

- Paket: Animasyon ve ses (advanced)
- Parametreler: id: tüketilecek 0..63 eylem olay kimliği.
- Dönüş: bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
- Çağrı yeri: Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde.
- Etki: `write`
- Koşullar/hatalar: 32 ses kanalı; PCM 16-bit mono/stereo, 44.1/48 kHz, dosya başına 8 MiB. Eylem klibi once olmalı. Ayrıntılar kılavuzun Ses bölümünde.
- Maliyet: Sınırlı dizi taraması; yükleyiciler ilk kullanımda dosya okur/bellek ayırır. Eylem işaretleri oyun adımında, fiziksel ses ayrı sunumda.

```c
ActionEvent(0);
```

[Kaynak](../../src/engine/core/actions.c) · [İlgili test](../../tests/media_tests.c)

## TextLength

```c
int TextLength(const char* text);
```

UTF-8 karakter sayısını ölçer.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: text: en fazla 256 bayt okunur; hatalı byte yerine bir yedek karakter sayılır.
- Dönüş: Karakter sayısı.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `query`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
TextLength("Türkçe");
```

[Kaynak](../../src/engine/core/utf8.c) · [İlgili test](../../tests/ui_layout_tests.c)

## TextWidth

```c
int TextWidth(const char* text);
```

En geniş satırı doğal piksel ölçüsünde ölçer.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: text: UTF-8; satır sonları ayrı ölçülür.
- Dönüş: Ölçeksiz piksel genişliği.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `query`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
TextWidth("Ölçü");
```

[Kaynak](../../src/engine/core/utf8.c) · [İlgili test](../../tests/ui_layout_tests.c)

## TextScale

```c
void TextScale(f32 x, f32 y, u32 color, const char* text, f32 scale);
```

Ölçekli UTF-8 piksel metni çizer.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: x/y: ekran koordinatı; color: RGB; text: 256 bayt; scale: 0.05..4.
- Dönüş: Dönüş yok.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
TextScale(20,40,0xFFFFFF,"Çığ",1);
```

[Kaynak](../../src/engine/core/game_api.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIEnabled

```c
void UIEnabled(bool enabled);
```

Sonraki denetimlerin etkinliğini ayarlar.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: enabled: false fare ve klavye etkileşimini kapatır.
- Dönüş: Dönüş yok.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIEnabled(false);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIModal

```c
void UIModal(bool enabled);
```

Eşlenmiş oyun girdisini UI için yakalar.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: enabled: true eylem okumalarını (Held/Pressed(INPUT_...)) ve hazır yürümeyi durdurur; ham tuş okumaları (Pressed(KEY_...)) değişmez.
- Dönüş: Dönüş yok.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIModal(true);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIHasFocus

```c
bool UIHasFocus(void);
```

UI modal girdi yakalamasını okur.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: Parametre yok; tek bir düğmenin odağını sorgulamaz.
- Dönüş: Yakalıyorsa true.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `query`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIHasFocus();
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIScale

```c
bool UIScale(int percent);
```

Yeni panel sisteminin ölçeğini ayarlar.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: percent:75..200. Eski koordinatlı HUD ayrı kalır.
- Dönüş: Başarı.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIScale(125);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIScaleLevel

```c
int UIScaleLevel(void);
```

UI ölçek yüzdesini okur.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: Parametre yok.
- Dönüş: 75..200.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `query`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIScaleLevel();
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UIPreview

```c
bool UIPreview(int width, int height);
```

UI için sanal çözünürlük önizlemesini açar.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: 640..3840 x 360..2160; (0,0) gerçek oyun alanına döner.
- Dönüş: Başarı; pencere veya dünya değişmez.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UIPreview(1280,720);
```

[Kaynak](../../src/engine/core/ui_layout.c) · [İlgili test](../../tests/ui_layout_tests.c)

## UserSettings

```c
bool UserSettings(const char* profile);
```

Kullanıcı tercihlerini Start sırasında yükler.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: profile:1..48 ASCII harf/rakam/tire/alt çizgi; uygulamaya özgü.
- Dönüş: Başarı; eksik dosyada varsayılanlar; bozuk dosyada false.
- Çağrı yeri: Start: ayarlar; Game: panel ve denetimler.
- Etki: `write`
- Koşullar/hatalar: Geçersiz istek değiştirilmez; Error() yerleşim/kapasite hatasını bildirir.
- Maliyet: Sınırlı diziler: 8 panel,64 öğe,32 eşleme; metin 256 bayt. Yükleme yalnız Start. 

```c
UserSettings("my-game");
```

[Kaynak](../../src/engine/core/user_settings.c) · [İlgili test](../../tests/ui_layout_tests.c)

## AudioLevel

```c
int AudioLevel(int bus);
```

Ses grubunun hedef yüzdesini okur.

- Paket: Genel UI ve giriş (advanced)
- Parametreler: bus: AUDIO_ sabiti.
- Dönüş: 0..100 hedef; geçersiz grupta -1.
- Çağrı yeri: Start veya Game.
- Etki: `query`
- Koşullar/hatalar: Durumu değiştirmez.
- Maliyet: O(1).

```c
AudioLevel(AUDIO_MUSIC);
```

[Kaynak](../../src/engine/core/audio.c) · [İlgili test](../../tests/ui_layout_tests.c)

## MiniCancel

```c
bool MiniCancel(void);
```

Etkin mini oyunu iptal eder.

- Paket: Oynanış paketleri (advanced)
- Parametreler: Parametre yok.
- Dönüş: İptal varsa true; sonuç MINI_CANCELLED.
- Çağrı yeri: Ayarlar Start içinde; etkileşim/sorgular Game içinde.
- Etki: `write`
- Koşullar/hatalar: Geçersiz parametre false/-1; mevcut durum korunur. Ayrıntılar kılavuzun Hazır oynanış bölümünde.
- Maliyet: Sınırlı diziler; yol arama en fazla 4096 hücre ve adımda iki arama; görüş nesne taraması.

```c
MiniCancel();
```

[Kaynak](../../src/engine/core/gameplay.c) · [İlgili test](../../tests/gameplay_tests.c)

## ScriptReload

```c
bool ScriptReload(void);
```

Son Script() dosyasını yeniden derler; oyun durmadan yeni kod çalışır.

- Paket: Oyun dili (tools)
- Parametreler: Parametre yok.
- Dönüş: Başarıda veya kaynak değişmediyse true; derleme hatası ya da tür değiştiren global varsa false ve eski betik çalışmaya devam eder.
- Çağrı yeri: Game dışında, geliştirme sırasında; Debug derleme .magc kaydedilince kendiliğinden çağırır.
- Etki: `write`
- Koşullar/hatalar: Globaller adla eşleşir, değerler korunur; aynı adlı globalin türü değiştiyse yükleme reddedilir. Zamanlayıcılar ve On bağlantıları fonksiyon adıyla yeniden bağlanır, bekleyen wait olayları iptal olur. Start yeniden çalışmaz.
- Maliyet: Kaynak okuma + derleme; değişmeyen kaynakta yalnız karşılaştırma.

```c
(void)ScriptReload();
```

[Kaynak](../../src/engine/core/script.c) · [İlgili test](../../tests/language_v2_tests.c)

## ScriptBreak

```c
bool ScriptBreak(int line);
```

Betik satırına durma noktası koyar ya da kaldırır.

- Paket: Oyun dili (tools)
- Parametreler: line: .magc satır numarası (1..); aynı satır ikinci kez verilirse kaldırılır.
- Dönüş: Durma noktası artık varsa true; kaldırıldıysa veya geçersizse false.
- Çağrı yeri: Geliştirme sırasında, Start/Game içinde ya da araç kodunda.
- Etki: `write`
- Koşullar/hatalar: Satıra gelindiğinde fonksiyon adı ve yerel değerler sol üstte görünür; adım bitince zaman araçları oyunu duraklatır. Sonra kare kare ilerlenir ya da geri sarılır. En çok 16 satır.
- Maliyet: Durma noktası yokken ek maliyet yok; varken satır değişiminde kısa bir tarama.

```c
ScriptBreak(12);
```

[Kaynak](../../src/engine/core/script.c) · [İlgili test](../../tests/language_v2_tests.c)

## SaveBusy

```c
bool SaveBusy(void);
```

Asenkron kayıt/yükleme/arama işleminin sürüp sürmediğini sorgular.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: Parametre yok.
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
bool mesgul = SaveBusy(); (void)mesgul;
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/replay_tree_tests.c)

## SaveProgress

```c
int SaveProgress(void);
```

Asenkron işlemin yaklaşık ilerleme yüzdesini okur.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: Parametre yok.
- Dönüş: Yaklaşık 0..100; boşta 0.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Çoğunlukla O(1); LayoutProp ve dal listesi gibi ad/kimlik sorguları sabit kapasiteyi tarar.

```c
int yuzde = SaveProgress(); (void)yuzde;
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/ready_packages_tests.c)

## ReplaySeek

```c
bool ReplaySeek(i64 step);
```

Aktif dalın belirtilen simülasyon adımına asenkron gider.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: step: 60 Hz simülasyon adımı, milisaniye değil
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `request`
- Koşullar/hatalar: Boşta; negatif/aktif dal dışı adım reddedilir; asenkron sonucu Error() ile izle.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplaySeek(0);
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayFork

```c
bool ReplayFork(void);
```

Benzersiz adla yeni dal açar; önceki dalları korur.

- Paket: Dallar (tools)
- Parametreler: Parametre yok.
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında, boşta; kimlik bütçesi doluysa false, eski dallar silinmez.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayFork();
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/snapshot_tests.c)

## ReplayBranch

```c
int ReplayBranch(const char* name);
```

Mevcut andan adlandırılmış yeni dal açıp seçer.

- Paket: Dallar (tools)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: Geçerli kimlik; hata veya bulunamama halinde -1.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında, callback dışında, boşta. Benzersiz ad 1..63 bayt; kontrol karakteri yok.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
int dal = ReplayBranch("Alternatif"); (void)dal;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplaySelect

```c
bool ReplaySelect(int id);
```

Kimliği verilen dalın sonunu asenkron açar.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `request`
- Koşullar/hatalar: Araç katmanında, boşta; yaşayan pozitif kimlik. Başarısız yüklemede eski durum/dal korunur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplaySelect(ReplayCurrent());
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayCurrent

```c
int ReplayCurrent(void);
```

Seçili dal kimliğini okur.

- Paket: Dallar (tools)
- Parametreler: Parametre yok.
- Dönüş: Pozitif dal kimliği; yoksa -1.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
int dal = ReplayCurrent(); (void)dal;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayCount

```c
int ReplayCount(void);
```

Silinmemiş dal sayısını okur.

- Paket: Dallar (tools)
- Parametreler: Parametre yok.
- Dönüş: Yaşayan dal sayısı.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
int sayi = ReplayCount(); (void)sayi;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayBranchAt

```c
int ReplayBranchAt(int index);
```

Canlı dal listesindeki sırayı kararlı dal kimliğine çevirir.

- Paket: Dallar (tools)
- Parametreler: index: sıfır tabanlı canlı dal sırası
- Dönüş: Pozitif kimlik; sıra dışında -1.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
int dal = ReplayBranchAt(0); (void)dal;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayRename

```c
bool ReplayRename(const char* name);
```

Seçili dalın benzersiz adını değiştirir.

- Paket: Dallar (tools)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında, callback dışında, boşta. Benzersiz ad 1..63 bayt; kontrol karakteri yok.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayRename("Referans");
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayReason

```c
bool ReplayReason(const char* reason);
```

Seçili dalın oluşturulma nedeni açıklamasını değiştirir.

- Paket: Dallar (tools)
- Parametreler: reason: yalnız açıklama; davranış üretmez
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında; 0..127 bayt, kontrol karakteri yok; boş metin temizler.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayReason("Kapiyi acmadan deneme");
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayProtect

```c
bool ReplayProtect(bool protect);
```

Seçili dalı referans olarak korur veya korumasını kaldırır.

- Paket: Dallar (tools)
- Parametreler: protect: referans koruması
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında; korunan dalda canlı devam yeni dal açar, bütçe doluysa adım uygulanmaz.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayProtect(true);
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayDelete

```c
bool ReplayDelete(int id);
```

Seçili olmayan, korunmayan ve yaşayan çocuğu olmayan dalı kaldırır.

- Paket: Dallar (tools)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında; seçili/korunan/yaşayan çocuklu dal silinemez; disk baytları hemen temizlenmez.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayDelete(catalog_branch);
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayLimit

```c
bool ReplayLimit(int count);
```

Oturumda ayrılabilecek dal kimliği bütçesini ayarlar.

- Paket: Dallar (tools)
- Parametreler: count: dal kimliği bütçesi
- Dönüş: Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `write`
- Koşullar/hatalar: Araç katmanında; 2..256, ayrılmış kimlik sayısının altına indirilemez.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplayLimit(64);
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplayInfo

```c
bool ReplayInfo(int id, MagBranchInfo* info);
```

Bir dalın adını, kökenini ve koruma bilgisini çıktı yapısına yazar.

- Paket: Dallar (tools)
- Parametreler: id: sisteme ait kimlik; sınırlar aşağıda; info: yazılabilir MagBranchInfo adresi
- Dönüş: Koşul sağlanıyorsa true; aksi halde false.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Salt sorgu; etkin olmayan/geçersiz kimlikte false veya 0 olabilir. Kaynak bağlantısı kesin dönüş yolunu gösterir.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
MagBranchInfo bilgi; ReplayInfo(ReplayCurrent(), &bilgi);
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## ReplaySwap

```c
bool ReplaySwap(void);
```

Sonraki yaşayan dalın sonunu asenkron açar.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: Parametre yok.
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Araç katmanında, Start/Game/iş callback dışında; SaveBusy false.
- Etki: `request`
- Koşullar/hatalar: Araç katmanında, boşta; en az iki yaşayan dal gerekir.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
ReplaySwap();
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/snapshot_tests.c)

## ReplayStep

```c
i64 ReplayStep(void);
```

Aktif dalda seçili simülasyon adımını okur.

- Paket: Dallar (tools)
- Parametreler: Parametre yok.
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
i64 adim = ReplayStep(); (void)adim;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/snapshot_tests.c)

## ReplayLength

```c
i64 ReplayLength(void);
```

Aktif dalın kayıtlı son adımını okur.

- Paket: Dallar (tools)
- Parametreler: Parametre yok.
- Dönüş: İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
- Çağrı yeri: Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan.
- Etki: `query`
- Koşullar/hatalar: Parametresiz sorgu; mevcut paket durumunu okur.
- Maliyet: Metadata en fazla 256 yuva; Seek/Select ayrıca geçmiş zinciri ve checkpointten tekrar yürütme maliyeti taşır.

```c
i64 uzunluk = ReplayLength(); (void)uzunluk;
```

[Kaynak](../../src/engine/core/history_store.c) · [İlgili test](../../tests/replay_tree_tests.c)

## BugReport

```c
bool BugReport(const char* name);
```

Mevcut durum ve yakın girdi kuyruğu için kısa hata paketi ister.

- Paket: Kayıt ve geçmiş (tools)
- Parametreler: name: ad, uzunluk ve benzersizlik koşulları aşağıda
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Game içinde istek verilebilir; kare sonunda servis edilir.
- Etki: `request`
- Koşullar/hatalar: Ad 1..48 harf/rakam/_/-; Remember gerekir. true yalnız isteğin kabulü; sonucu Error()/SaveStatus ile izle. Uyumlu şema/aynı data; aynı anda tek işlem.
- Maliyet: İstek O(1); servis maliyeti durum/dosya boyutu ve gerekiyorsa tekrar adımlarıyla orantılı.

```c
BugReport("kapi-hatasi");
```

[Kaynak](../../src/engine/core/save_service.c) · [İlgili test](../../tests/snapshot_tests.c)

## Checkpoint

```c
bool Checkpoint(void);
```

Kare sonunda tek RAM deneme noktası alma isteği verir.

- Paket: Kayıt (tools)
- Parametreler: Parametre yok.
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Game içinde istek verilebilir; kare sonunda servis edilir.
- Etki: `request`
- Koşullar/hatalar: TimeTools ve Remember gerekir; RAM isteği kare sonunda uygulanır; sonuç Error()/SaveStatus. Yeni oturum/yükleme/dal metadata değişimi eski checkpointi geçersiz kılar.
- Maliyet: İstek O(1); servis maliyeti durum/dosya boyutu ve gerekiyorsa tekrar adımlarıyla orantılı.

```c
Checkpoint();
```

[Kaynak](../../src/engine/core/persistence.c) · [İlgili test](../../tests/persistence_tests.c)

## RestoreCheckpoint

```c
bool RestoreCheckpoint(void);
```

Uyumlu RAM deneme noktasına dönüş isteği verir.

- Paket: Kayıt (tools)
- Parametreler: Parametre yok.
- Dönüş: true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
- Çağrı yeri: Game içinde istek verilebilir; kare sonunda servis edilir.
- Etki: `request`
- Koşullar/hatalar: TimeTools ve Remember gerekir; RAM isteği kare sonunda uygulanır; sonuç Error()/SaveStatus. Yeni oturum/yükleme/dal metadata değişimi eski checkpointi geçersiz kılar.
- Maliyet: İstek O(1); servis maliyeti durum/dosya boyutu ve gerekiyorsa tekrar adımlarıyla orantılı.

```c
RestoreCheckpoint();
```

[Kaynak](../../src/engine/core/persistence.c) · [İlgili test](../../tests/persistence_tests.c)

## TimeTools

```c
void TimeTools(bool enabled);
```

Geliştirme zaman şeridi ve dal kontrollerini açar/kapatır.

- Paket: Zaman aracı (tools)
- Parametreler: enabled: true açar, false kapatır
- Dönüş: Dönüş yok.
- Çağrı yeri: Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda.
- Etki: `write`
- Koşullar/hatalar: Dönüşle hata bildirmez; etkin bağlam koşullarına uy. Çizim kapasitesi için Error(), paket için ilgili hata sorgusunu kullan.
- Maliyet: Sabit kapasitelerle sınırlı alan işlemi; mikrosaniye performans vaadi değildir.

```c
TimeTools(true);
```

[Kaynak](../../src/engine/core/time_tools.c) · [İlgili test](../../tests/animag_tests.c)

## ChoiceWhy

```c
const char* ChoiceWhy(const char* key);
```

Gerçek değerlendiricinin sonuçlarını ve son değişim kaydını açıklar.

- Paket: Anlatı (tools)
- Parametreler: key: bu diyalog içindeki kalıcı seçenek anahtarı; görünen metni değil.
- Dönüş: 2049 baytlık geçici açıklama; sonraki ChoiceWhy çağrısında yenilenir. Değiştirme/free etme.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
ChoiceWhy("accept");
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## ChoiceCauseStep

```c
i64 ChoiceCauseStep(const char* key);
```

İlk başarısız koşulun son değişim adımını verir.

- Paket: Anlatı (tools)
- Parametreler: key: bu diyalog içindeki kalıcı seçenek anahtarı; görünen metni değil.
- Dönüş: İlk başarısız koşulun son yazıldığı simülasyon adımı; kayıt yoksa -1.
- Çağrı yeri: Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında.
- Etki: `query`
- Koşullar/hatalar: Geçersiz sorgu güvenli boş/false/-1 sonucu verir; oyun durumunu değiştirmez.
- Maliyet: En fazla 256 seçenek, 8 koşul ve son 128 değişim kaydıyla sınırlı tarama.

```c
ChoiceCauseStep("accept");
```

[Kaynak](../../src/engine/core/narrative.c) · [İlgili test](../../tests/narrative_tests.c)

## StoryMoments

```c
int StoryMoments(int branch);
```

Dalın anlatı anlarını (kayıtlı seçimler) listeler; simülasyon gerekmez.

- Paket: Film şeridi (tools)
- Parametreler: branch: dal kimliği (ReplayBranchAt), 0 etkin dal
- Dönüş: An sayısı (en fazla 256); geçersiz dal ya da meşgulse -1.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Seçim metni anlatı tanımından gelir; tanım yoksa ? yazılır.
- Maliyet: Dal uzunluğunca kayıt okuma.

```c
int anlar = StoryMoments(0); (void)anlar;
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StoryMomentAt

```c
bool StoryMomentAt(int index, MagStoryMoment* out);
```

Listelenen anın adımını, diyaloğunu, düğümünü, seçimini ve kaynak satırını verir.

- Paket: Film şeridi (tools)
- Parametreler: index: 0..StoryMoments-1; out: yazılabilir MagStoryMoment
- Dönüş: Başarıda true; aralık dışında false.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Son StoryMoments listesini okur.
- Maliyet: O(1).

```c
MagStoryMoment an; StoryMomentAt(0, &an);
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StorySeek

```c
bool StorySeek(int index);
```

Seçimden hemen önceki ana gider (snapshot + arka planda yeniden yürütme); seçenekler kural çalıştırıcısıyla StoryText içinde açıklanır.

- Paket: Film şeridi (tools)
- Parametreler: index: etkin dalın an sırası
- Dönüş: İstek kabul edildiyse true; sonuç StoryBusy false olunca StoryText içinde.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `request`
- Koşullar/hatalar: Liste etkin dal için olmalı. Geçmişte durulur: sona ReplaySeek(ReplayLength()) ile dönülür.
- Maliyet: Son checkpointten en fazla 600 adım.

```c
StorySeek(0);
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StoryRetake

```c
bool StoryRetake(int index, const char* choice, const char* name);
```

O anda adlı yeni dal açar, farklı seçimi uygular ve eski dalın kalan girdilerini arka planda yeniden yürütür.

- Paket: Film şeridi (tools)
- Parametreler: index: an; choice: aynı düğümün başka seçenek anahtarı; name: yeni dal adı
- Dönüş: İstek kabul edildiyse true; sonuç StoryText ve StorySource.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `request`
- Koşullar/hatalar: Seçenek o anda kilitliyse dal açılmaz, nedeni yazılır. Eski gelecekteki bir seçim artık geçersizse yürütme orada durur ve nedeni (ChoiceWhy) yazılır.
- Maliyet: Karede en fazla 60 adım; dal uzunluğunca.

```c
StoryRetake(0, "leave", "Reddetti");
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StoryBusy

```c
bool StoryBusy(void);
```

Film şeridi işlemi (ana gitme ya da yeniden yürütme) sürüyorsa true.

- Paket: Film şeridi (tools)
- Parametreler: Parametre yok.
- Dönüş: Sürüyorsa true.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Platform döngüsü işlemi her karede ilerletir.
- Maliyet: O(1).

```c
bool mesgul = StoryBusy(); (void)mesgul;
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StoryCompare

```c
int StoryCompare(int a, int b);
```

İki dalı adım adım karşılaştırır: ilk farklı durum ve ilk farklı girdi; seçimler ve etkileri StoryText içinde.

- Paket: Film şeridi (tools)
- Parametreler: a, b: dal kimlikleri
- Dönüş: İlk ayrışma adımı; aynıysa -1; hata -2.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Durum farkı her adımın kayıtlı iz özetinden (bayrak, değer, eşya, anlatı, nesneler) okunur.
- Maliyet: Ortak geçmişten sonra kayıt okuma.

```c
int fark = StoryCompare(1, 2); (void)fark;
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StoryText

```c
const char* StoryText(void);
```

Son film şeridi sonucunun açıklaması (seçenekler, neden, ayrışma).

- Paket: Film şeridi (tools)
- Parametreler: Parametre yok.
- Dönüş: 4096 baytlık geçici metin; değiştirme.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Sonraki işlem metni yeniler.
- Maliyet: O(1).

```c
const char* aciklama = StoryText(); (void)aciklama;
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## StorySource

```c
bool StorySource(MagStoryMoment* out);
```

Son açıklamanın kaynağı: diyalog, seçim anahtarı, dosya ve satır (Kaynağa git).

- Paket: Film şeridi (tools)
- Parametreler: out: yazılabilir MagStoryMoment
- Dönüş: Kaynak varsa true.
- Çağrı yeri: Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler.
- Etki: `query`
- Koşullar/hatalar: Editör bu bilgiyle diyalog alanını açıp seçeneği seçer.
- Maliyet: O(1).

```c
MagStoryMoment kaynak; StorySource(&kaynak);
```

[Kaynak](../../src/engine/core/storyboard.c) · [İlgili test](../../tests/storyboard_tests.c)

## DebugView

```c
void DebugView(int views);
```

Geliştirme görünümlerini açar: VIEW_WORLD, VIEW_COMBAT, VIEW_BEHAVIOR, VIEW_ACTION (birleştirilebilir).

- Paket: Araç (tools)
- Parametreler: views: VIEW_* bayraklarının birleşimi; VIEW_NONE hepsini kapatır
- Dönüş: Dönüş yok.
- Çağrı yeri: Geliştirme araçları.
- Etki: `write`
- Koşullar/hatalar: Oyun durumunu değiştirmez.
- Maliyet: O(1).

```c
DebugView(VIEW_WORLD | VIEW_BEHAVIOR);
```

[Kaynak](../../src/engine/core/v2.c) · [İlgili test](../../tests/v2_tests.c)

