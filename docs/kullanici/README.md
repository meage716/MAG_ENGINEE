# MAG Engine: motor ne yapar, nasıl kullanılır

> Motoru ilk kez açıyorsan önce [kullanım kılavuzunu](KILAVUZ.md) oku: adım adım bir oyun kurar. Bu ders her bölümün ayrıntısıdır.

Bu ders MAG Engine'i baştan sona anlatır: ne olduğunu, bir oyunun hangi parçalardan oluştuğunu, motorun her parçada senin yerine ne yaptığını ve editörün nasıl kullanıldığını. Fonksiyonların tam listesi ve parametreleri `docs/reference/functions.md` içindedir. O dosya `api/catalog.inc` kataloğundan üretilir, bu yüzden her zaman günceldir.

İçindekiler:

1. [MAG Engine nedir](#1-mag-engine-nedir)
2. [Bir oyunun parçaları](#2-bir-oyunun-parçaları)
3. [İlk oyun](#3-ilk-oyun)
4. [Oyun kodu: oyun dili](#4-oyun-kodu-oyun-dili-magc)
5. [Her şey bir nesne: Get, Set, Add](#5-her-şey-bir-nesne-get-set-add)
6. [Odalar, kapılar ve alanlar](#6-odalar-kapılar-ve-alanlar)
7. [Oyuncu, hareket ve çarpışma](#7-oyuncu-hareket-ve-çarpışma)
8. [Eşyalar, envanter ve oyun durumu](#8-eşyalar-envanter-ve-oyun-durumu)
9. [Görseller ve animasyon](#9-görseller-ve-animasyon)
10. [Ses ve müzik](#10-ses-ve-müzik)
11. [Hikâye: diyalog, görev, karakter, ara sahne](#11-hikâye-diyalog-görev-karakter-ara-sahne)
12. [Arayüz: ekranlar, yazı tipleri, diller](#12-arayüz-ekranlar-yazı-tipleri-diller)
13. [Hazır oynanış](#13-hazır-oynanış)
14. [Görünüm: ışık, karanlık, parçacık, geçiş, gerilim](#14-görünüm-ışık-karanlık-parçacık-geçiş-gerilim)
15. [Zaman: kayıt, geri sarma, dallar](#15-zaman-kayıt-geri-sarma-dallar)
16. [Test ve denetim araçları](#16-test-ve-denetim-araçları)
17. [Editör](#17-editör)
18. [Çizim, başarım ve kapasite](#18-çizim-başarım-ve-kapasite)
19. [Kurallar ve hatalar](#19-kurallar-ve-hatalar)
20. [Derleme ve klasörler](#20-derleme-ve-klasörler)

---

## 1. MAG Engine nedir

MAG Engine, Windows için C17 ile yazılmış bir **2.5D macera ve aksiyon oyunu motorudur**. Yukarıdan ve biraz yandan bakılan odalarda yürünen oyunlar içindir: keşif, bulmaca, diyalog, gizlenme, yakın dövüş.

Motorun temel fikirleri:

- **Oyun veridir, kod yalnız kuraldır.** Odalar, nesneler, kapılar, eşyalar, diyaloglar ve ekranlar metin dosyalarında durur. Bunları editörde ya da elle düzenlersin. Kodda yalnız "ne olunca ne olur" yazar.
- **Az kodla çok iş.** Yürüme, koşma, çarpışma, kamera, envanter, diyalog paneli, kayıt menüsü gibi işler hazırdır. Tek satırla açılır.
- **Belirlenimci.** Oyun sabit adımla (saniyede 60) ilerler; aynı girdiler her zaman aynı sonucu verir. Geri sarma, dallanan zaman, botlar ve yeniden oynatma bunun üstüne kuruludur.
- **Hata saklanmaz.** Yanlış bir çağrı oyunu çökertmez; `Error()` ile okunabilen tek bir hata kanalına yazar ve Debug derlemede ekranda görünür.
- **Her şey denetlenir.** Proje denetimi, içerik grafiği, anlatı analizi, botlar ve görsel regresyon oyunun bozulmadığını sürekli sınar.

---

## 2. Bir oyunun parçaları

Bir MAG projesi şu klasörlerden oluşur:

```
oyunum/
  data/
    project.mag        içerik listesi (her içerik bir satır)
    main.magc          oyun kodu (oyun dili) - ya da src/game/main_game.c (C)
    rooms/*.mag        odalar
    items/*.mag        eşyalar
    sprites/*.png      görseller
    animations/*.animag
    story/*.mag        diyaloglar, görevler, karakterler
    audio/*.wav|ogg    sesler
    screens/*.mag      arayüz ekranları
    settings/*.mag     ayar profilleri
  src/game/main_game.c (C girişi seçildiyse)
  build/               derleme çıktıları, taslaklar, raporlar
```

### `project.mag`: içerik listesi

Projede kullanılan her dosya burada bir satırdır: tür, kalıcı kimlik, dosya yolu.

```
MAG_PROJECT 1
settings settings.game settings/game.mag
room room.office rooms/office.mag
room room.hall rooms/hall.mag
item item.battery items/battery.mag
animation anim.hero animations/hero.animag
image image.hero sprites/hero_animag.png
dialogue dialogue.guard story/guard_talk.mag
sound sound.step audio/step.wav
script script.main main.magc
```

Kurallar:

- **Kimlik kalıcıdır.** Dosyayı taşırsan yalnız sağdaki yol değişir. Editördeki "Dosya adını değiştir" bunu ve bütün başvuruları senin yerine yapar.
- **Her kayıt kodda bir sabit üretir.** `room.office` → `ROOM_OFFICE`, `item.battery` → `ITEM_BATTERY`. C'de sabitler `src/game/content.h` dosyasına yazılır; oyun dilinde doğrudan tanımlıdır.
- **Sıra serbesttir.** Sabitler aynı türdeki sıraya göre verilir ama oyuncunun kaydı sırayı değil kimliği tutar: araya ekleyebilir, sırayı değiştirebilirsin. Kimliği değiştirirsen (ya da silersen) o parça eski kayıttan gelmez.
- **Ad motor sabitiyle çakışamaz.** Örneğin `item.key` → `ITEM_KEY` motorun bir sabitidir; editör ve proje denetimi bu adı reddeder.

İçerik türleri: oda, eşya, animasyon, görsel, ayar, betik, karakter, görev, diyalog, senaryo, ses, eylem, şablon, mini oyun, lore, yazı tipi, ekran, karo seti, ara sahne.

İçerik satırlarının yanında proje kayıtları da vardır: `value`/`flag` (oyun değerleri), `capacity`, `footstep zemin @sound.x` (adım sesi), `tempo @sound.x BPM [vuruş]` (müziğin ölçüsü), `vary @sound.x PERDE SES` (her çalışta yüzde sapma), `alt @sound.x @sound.y` (her çalışta seslerden biri). Ses rolü bunları ekrandan yazar.

---

## 3. İlk oyun

En kısa yol editördür:

1. `.\editor.bat` ile editörü aç.
2. Başlangıç ekranında **Yeni proje…** seç ve boş bir klasör göster.

Motor iki odalı, kapıyla bağlı, oynanabilir bir proje kurar. Projenin dosyaları:

`data/rooms/start.mag`:

```
MAG_LAYOUT 1
title Başlangıç
walls
room 1600 900 222B32 200 420
door right 450 @room.second
```

`data/main.magc`:

```c
void Start() { Room(ROOM_START); }
void Game() {
    PlayerControl();
    UIHint("WASD YURU / SHIFT KOS / E KULLAN");
}
```

Bu kadar kodla şunlar hazırdır:

- WASD ile yürüme, Shift ile koşma;
- duvarlarla çarpışma;
- oyuncuyu izleyen kamera;
- kapıya gelip E'ye basınca kararan ekranla diğer odaya geçiş.

Oda satırının anlamı: `room genişlik yükseklik arkaplan_rengi oyuncu_x oyuncu_y`. `walls` odanın kenarlarına duvar koyar. `door right 450 @room.second` sağ duvarda, 450 yüksekliğinde, ikinci odaya açılan bir kapıdır.

Rol ekranındaki **canlı önizlemede** oyun hemen çalışır. Dosyayı değiştirip kaydedince önizleme aynı yerde yenilenir.

Önizleme oyunun iç çözünürlüğünde (ayar `resolution`, yoksa seçilen boyda) çizilir ve panele ölçeklenir. Sağ üstteki ölçek seçicisi: **Sığdır** (panele sığar; küçültürken pikseller ortalanır, yazılar okunur kalır), **Tam kat (piksel net)** (oyunun tam ekrandaki gibi 1×, 2×, 3× …), **1:1** (her oyun pikseli bir ekran pikseli; sığmazsa kırpılır). Seçicide şu anki yüzde de yazar. Önizlemeyi büyütmek için panel ayırıcısını sürükle (orta alan genişliğin %30'una kadar daralır). **⧉** önizlemeyi ayrı, boyutu değişen bir pencereye taşır (bir daha basınca geri gelir); **⛶** ya da **F11** önizlemeyi editörün bulunduğu ekranda tam ekran açar (aynı ölçek seçimiyle; klavye oyunda), **F11** çıkar (**Esc** oyuna gider: duraklatma menüsü). Animatör sahnesi karakterin boyuna göre büyür ve animatörde seçilen yöne bakar (**Tüm yönler**de yönler sırayla döner).

---

## 4. Oyun kodu: oyun dili (`.magc`)

Oyunlar **oyun diliyle** yazılır. Bu derste bütün örnekler `.magc`'dir. C girişi de durur ve aynı API'yi, aynı odaları, aynı olayları kullanır; motorun içine inmek isteyen için bölümün sonunda anlatılır.

### Ortak yapı

| Parça | Ne zaman çalışır |
|---|---|
| `Start()` | Oyun başlarken bir kez |
| `Game()` | Her adımda (saniyede 60) |
| Olay | Oda dosyasındaki bir şey olunca |
| Oda kodu | O oda kurulunca |

Olaylar oda dosyasında bağlanır:

```
on desk use ReadDesk                 # masaya E basılınca
door right 600 @room.hall use ExitDoor
area service_zone 350 800 220 160 enter CartGo exit CartBack
```

### Oyun dili (`.magc`)

C'ye benzer, kısa ve güvenli bir dildir. Motorun içinde derlenir ve sanal makinede çalışır. Debug derlemede dosyayı kaydettiğinde **oyun kapanmadan** yeni kod devreye girer.

```c
event OpenCabinet() {
    if (Once(GOT_KEY)) { AddItem(ITEM_OFFICE_KEY, 1); Say("ANAHTARI ALDIN"); }
    else { Say("DOLAP BOS"); }
}
event ExitDoor() {
    if (Get(GAME, DOOR_OPEN) == 1 || SpendItem(ITEM_OFFICE_KEY, 1)) { Set(GAME, DOOR_OPEN, 1); Go(Self()); }
    else { Say("KAPI KILITLI - ANAHTAR GEREKIYOR"); }
}
room OFFICE { Every(2000, ServiceSignal); }   // oda değişince iş kendiliğinden biter
```

Dilin özellikleri:

- **Değişkenler:** `int`, `bool`, `number` (kesirli; sabit nokta, 3 ondalık), `string`, `object`; global ve yerel `struct` ile diziler.
- **Akış:** `if`, `while`, `for`, `foreach` (diziler ve koleksiyonlar üzerinde). `i++` ve `++i` aynıdır. Renkler onaltılık yazılır: `Light(PLAYER, 192, 0xBFE4FF);`.
- **`event Ad()`:** olay fonksiyonu. **`room AD { }`:** oda kodu.
- **`wait 500;`** yarım saniye bekler. **`wait until !Talking();`** koşul doğru olana kadar bekler. Bekleyen olay kayda girer; oyun kaydedilip açılınca kaldığı yerden sürer. Ara sahneler böyle yazılır.
- **Birden çok dosya:** `include "betikler/yardimci.magc";` satırı o dosyayı ekler. Yol `data/` klasörüne göredir (ya da `@script.ad`). Aynı dosya iki kez yazılsa da bir kez eklenir; en çok 31 dosya. Hata iletisi hangi dosyanın hangi satırı olduğunu söyler. Kaydedilen her dosya oyun kapanmadan devreye girer.
- **Fonksiyonlar:** kendi fonksiyonun en çok 12 parametre alır. Motor fonksiyonlarının hemen hepsi betikten çağrılır: çizim (`Clear`, `Rect`, `Text`, `DrawImage`, `DrawImagePart`, `Button`), kayıt (`SaveGame`, `LoadGame`), yardımcılar (`Clamp`, `Overlap`), içerik yükleyiciler ve gerisi. Liste: `docs/reference/language_bindings.md`.
- **Betiğe açılmayanlar:** geri sarma ve film şeridi araçları ile C'ye özgü birkaç fonksiyon. Her birinin gerekçesi aynı belgenin sonundadır; çağırırsan derleyici gerekçeyi söyler.
- **Hata bildirimi:** Derleme hataları satır ve sütunla bildirilir. Yanlış yazdığın adın doğrusu önerilir: `Unknown function ... 'Clmp' - did you mean 'Clamp'?`. Kod ekranında kesme noktası koyup bir satırda durabilirsin.
- **Adım bütçesi:** bir adımdaki bütün betik kodu en çok 200 000 komut çalıştırır (sonsuz döngü oyunu dondurmasın diye). Basit bir döngü turu ~15 komuttur; ölçülen hız saniyede ~9 milyon tur.
- **Kayıt:** global değişkenler, diziler ve `struct`'lar kendiliğinden kayda girer. `SaveGame("ad")` isteği kuyruğa girer ve adım bittikten sonra uygulanır; sonucu `SaveStatus()` söyler.

**Derleyici gerekmez.** `build_output\mag_player.exe` hazır oynatıcıdır: projenin `data/` klasörünün yanına kopyalanır, `data/project.mag`'i ve `@script.main` kaydındaki betiği yükler. Editördeki Oynat ile aynı kurulumu yapar: projedeki ilk ayar dosyasını, sonra betiği yükler.

### C (isteğe bağlı)

C'de aynı şey makrolarla yazılır:

```c
#include "mag.h"
#include "content.h"
EVENT(OpenCabinet) {
    if (Once(GOT_KEY)) { AddItem(ITEM_OFFICE_KEY, 1); Say("ANAHTARI ALDIN"); }
    else Say("DOLAP BOS");
}
ROOM(OFFICE) { Every(2000, ServiceSignal); }
void Start(void) {
    if (!Project("project.mag")) return;
    Settings("@settings.game");
    Room(ROOM_OFFICE);
}
void Game(void) { PlayerControl(); Inventory(); }
```

C kodu editörde bir DLL olarak derlenir (`tools/game_dll.bat`). Kaydedince arka planda yeniden derlenir ve **oyun durumu korunarak** yeni kod yüklenir. Bitmiş oyun ise tek bir exe olur.

### Başlıklar

| Başlık | İçerik |
|---|---|
| `mag.h` | Çekirdek fonksiyonlar (88) |
| `mag_advanced.h` | İleri özellikler (140) |
| `mag_tools.h` | Araçlar: kayıt, dallar, test (35) |

Hepsi tek bir katalogdan (`api/catalog.inc`) üretilir. Oyun dilindeki bağlar ve fonksiyon belgesi de aynı katalogdan gelir.

---

## 5. Her şey bir nesne: Get, Set, Add

Oyuncu, kamera, nesneler, düşmanlar ve oyunun kendisi birer **tutamaçla** gösterilir. Özellikleri üç fonksiyonla okunur ve değişir:

```c
Set(PLAYER, MAX_HEALTH, 100);
Set(PLAYER, WEAPON, WEAPON_LONGSWORD);
Set(PLAYER, SCALE, 2);              // oyuncunun boyu; menzil, hız ve kamera birlikte uyarlanır
f32 x = Get(PLAYER, X);
Add(GAME, SERVICE_PULSES, 1);       // oyun değeri
int cart = Find("cart");            // odadaki nesne, adıyla
MoveTo(cart, 1100, 850);
Remove(Find("boss"));
```

- `PLAYER`, `CAMERA` ve `GAME` hazır tutamaçlardır.
- Nesneler `Find("ad")` ile bulunur.
- Odada adlandırılmış nesnenin tutamacı **kararlıdır**: kayıttan dönünce ya da oda yeniden kurulunca aynı kalır.
- `Self()` olayı başlatan nesnedir; örneğin kapı olayında kapının kendisi.
- Kamera ölçeği: `Set(CAMERA, ZOOM, 2)` iki kat yakınlaştırır (0.25..4); odanın `camera_zoom` kaydı ve kamera bölgesinin ölçeğiyle çarpılır, geçiş yumuşaktır. Canlı önizlemede serbest kamerada fare tekeri ve `-`/`+` düğmeleri de bunu kullanır.
- Nesne görseli `SCALE` ile büyür (çarpışma kutusu da), `ROTATION` ile derece cinsinden döner, `FLIP 1` ile aynalanır. Döndürme ve ayna yalnız görseldir. Oda dosyasında: `set ad rotation 45`, `set ad flip 1`, `set ad color 3366CC`.

---

## 6. Odalar, kapılar ve alanlar

Oda dosyası (`data/rooms/*.mag`) bir odanın her şeyini tutar. Motor odayı bu dosyadan kurar.

```
MAG_LAYOUT 1
title MAG / OFIS
walls
room 2400 1200 222B32 180 320
prop desk 430 330 180 50 D9E2EF            # ad x y genişlik çarpışma_derinliği renk
sprite desk @image.desk
on desk use ReadDesk
door right 600 @room.hall use ExitDoor
area service_zone 350 800 220 160 enter CartGo exit CartBack
spawn guard1 900 400 @template.guard health=60
```

Oda kayıtları:

| Kayıt | Ne yapar |
|---|---|
| `prop` | Nesne |
| `sprite` | Nesnenin görseli |
| `layer` | Çizim katmanı |
| `door` | Kapı, kilit dahil: `lock @item.x`; kendi görseli: `image @image.x` |
| `area` | Giriş/çıkış olaylı bölge |
| `spawn` | Şablondan yaratık, alan farklarıyla |
| `talk` | Konuşulabilir karakter |
| `bark` | Ara laf: `bark ad @dialogue.x [yarıçap]`; oyuncu yakındayken karakter baloncukta kendi kendine konuşur |
| `anim` | Nesne animasyonu: `anim ad @anim.x [yön]` (yön: down, left, right, up); nesnenin görseli yerine animasyonu çizilir (bekleme klibi; oyuncu onunla konuşurken `talk` klibi ve oyuncuya döner). Oyunun durumuna girmez. Seviye ekranında nesne panelinde **Animasyon** ve **Bakış yönü** |
| `read` | Okunabilir belge |
| `hide` | Gizlenme yeri |
| `savepoint` | Kayıt noktası |
| `chase` | Kovalama |
| `mini` | Mini oyun |
| `particles`, `transition`, `look`, `darkness`, `light`, `music_layer` | Görünüm ve ses |
| `music`, `ambience` | Odaya girince müzik ya da ortam sesi: `music @sound.x`; `none` susturur, kayıt yoksa önceki ses sürer |
| `emitter` | Konumlu ses: `emitter @sound.x x y [yarıçap]`; odanın bir noktasından döngüde duyulur, oyuncu yaklaştıkça yükselir, sol/sağ yönü vardır |
| `floor` | Zemine göre adım sesi |
| `map` | Haritadaki konum |
| `walls`, `wall_color`, `wall_image`, `shading`, `wall_face` | Duvar stili, rengi, dokusu, 3B hissi ve kenar başına görünüm |

**Duvarlar.** `walls` tek başına her yana 32 piksel ince duvar koyar (üstten bakış). İki stil daha var:

```
walls front 112 24 16       # önden yüksek (Stardew gibi): üst duvarın yüzü görünür; üst, yan, alt kalınlık
walls deep 96 40 40         # derin (Lamentum gibi): yüksek ve koyu üst duvar, kalın yanlar
wall_color 8A7A66 3B3530    # duvar yüzü ve üst kenar rengi
wall_image @image.tugla     # duvar yüzünün dokusu (yan yana döşenir; sonuna fit: doku duvar boyuna oturur, süpürgelik altta kalır)
shading 60                  # 3B hissi %: nesne ve oyuncu gölgesi, duvar dibi kararması, yüzde ışık geçişi
wall_face left 8A5A3A height 30          # sol duvarın kendi rengi, odaya bakan iç yüzü 30 piksel (3B)
wall_face front @image.tas fit height 60 # ön duvar 60 piksel yükselir: nesnelerin önünde çizilir
wall_face inner none                     # iç bölme duvarları dokusuz
```

- **Doku bütün duvarlara uygulanır:** `wall_image` arka, sol, sağ, ön duvarda ve iç bölme duvarlarında görünür.
- **Kenar kenar:** `wall_face back|left|right|front|inner` ile her kenarın kendi dokusu (`@image.x`, `none` dokusuz), rengi ve uzatması (`height`) olur. Uzatma 3B hissidir, çarpışmayı değiştirmez:
  - **Arka:** duvar yüzünün boyu; kısa tutulunca üstü karanlık boşluk olur (Lamentum'daki gibi yüksek duvar için kalınlığı da artır).
  - **Sol / Sağ:** duvarın odaya bakan iç yüzü (kalınlıktan geniş olamaz).
  - **Ön:** alt duvar yükselir ve oyuncunun, nesnelerin önünde çizilir; oyuncu arkasına girince duvar alçalır, oyuncu görünür.
  - **İç:** bütün iç bölme duvarlarının yüzü.

- Oyuncu üst duvarın yüzüne giremez; kapı üst duvarda duvarın dibinde çizilir, yan duvardaki kapı üst ve alt duvarın arasında kalır.
- **Duvar süsü:** önden yüksek ya da derin duvarın yüzüne konan görselli nesne (tablo, pencere, raf) duvara asılır; ayak derinliği küçük (2 ve altı) nesne gölge almaz.
- Editörde oda panelindeki **DUVAR** bölümünde hazır görünümler (Sade, Stardew gibi, Lamentum gibi), stil, yükseklikler, renkler, doku ve 3B hissi vardır; tuval duvarları oyundaki gibi gösterir. Üstteki **Hepsi | Arka | Sol | Sağ | Ön | İç** düğmeleri kenarı seçer: doku, kendi rengi, 3B uzatma ve kalınlık (sol ve sağ birlikte). Tuvalde bir duvara tıklamak da o kenarı açar.

Motorun odada senin yerine yaptıkları:

- **Derinlik sırası.** Çizim ön/arka sırası ayak hizasına göre kendiliğinden hesaplanır.
- **Kapı geçişi.** Oda değişince kararma ya da seçtiğin geçiş oynar; oyuncu kapının karşısına konur.
- **Oda işlerinin sona ermesi.** Odaya bağlı zamanlayıcılar ve işler, oda değişince kendiliğinden biter.

### Tilemap: hücreyle döşenen odalar

Odanın zemini, duvarları ve süsleri bir **tileset** görselinden hücre hücre döşenebilir.

**Tileset** (`tilesets/*.mag`, `project.mag`'de `tileset tileset.zindan tilesets/zindan.mag`):

```
MAG_TILESET 1
image @image.zindan
cell 16 16          # dokudaki hücre boyu
size 32 32          # dünyadaki hücre boyu (tile ölçeği; yazmazsan cell ile aynı)
solid 1 8-11        # geçilmez hücreler
low 12              # alçak engel: yürünmez, atılınca üstünden geçilir
pit 13              # çukur: içine yürüyen düşer
floor grass 2 3     # zemin türü: adım sesi project.mag footstep tablosundan
trigger water 6     # tetik hücresi
hide 9              # gizlenme yeri: üstünde E ile saklanılır
```

Hücre numarası soldan sağa, yukarıdan aşağı sayılır: `satır × sütun_sayısı + sütun`.

**Tilemap** (`tilemaps/*.mag`) oda dosyasına `tiles tilemaps/zindan.mag` kaydıyla bağlanır:

```
MAG_TILEMAP 1
tileset @tileset.zindan
grid 40 24              # sütun satır
layer zemin             # nesnelerin altında
row 0 1 1 1 1 . . 2     # satır numarası ve hücreler ('.' boş)
layer duvar solid       # "solid": dolu hücreleri geçilmez (duvar katmanı); "low" alçak engel, "pit" çukur
layer cati above        # "above": nesnelerin ve oyuncunun üstünde (ön plan)
row 3 . . . 5
event water enter Splash exit Dry
```

Motorun senin yerine yaptıkları:

- **Çarpışma.** Geçilmez hücre oyuncuyu ve düşmanları durdurur; alçak engel ve çukur [Engeller ve geçiş](#engeller-ve-geçiş-alçak-engel-çukur-kırılabilir-nesne-kaçan-düşman) bölümünde.
- **Tetik olayları.** Oyuncunun ayağı tetik hücresine girince `enter` olayı, çıkınca `exit` olayı çalışır.
- **Zemin.** Zemin hücresi adım sesini belirler. Sıra: odanın `floor` kaydı < tile zemini < alanın `floor`'u.
- **Gizlenme.** Gizlenme hücresinde E ile saklanılır, E ile çıkılır.
- **Çizim.**
  - Her katman tek bir çizim komutudur; yalnız ekrandaki hücreler çizilir.
  - Komşu hücreler arasında dikiş boşluğu kalmaz.
  - Yazılım çizicisi ve D3D11 aynı kareyi üretir.
- **Kayıt ve geri sarma.** Tilemap oyun durumu değildir; oda verisinden kurulur. Kayıt, geri sarma ve botlar aynı haritayı görür.
- **Hata bildirimi.** Bozuk tileset ya da tilemap, oda kurulurken satır numarasıyla bildirilir; `project_check` de yakalar.

Yeni tilemap hazır iki katmanla gelir: **zemin** ve geçilmez **duvar**. Editörde paletin üstündeki katman listesinden katman seçilir; **Geçiş** (Yürünür, Duvar, Alçak engel, Çukur), **Üstte** (oyuncunun önünde), **Gizli** ve **×** (sil) her satırdadır; **+ Katman ekle** hazır Zemin, Duvar ve Dekor (üstte) katmanlarını ekler; seçili katmanın adı altta değişir.

Kodda bir hücreyi okumak için: `TileAt("zemin", x, y)`. Hücre numarasını döndürür; boşsa ya da harita dışındaysa `-1`.

**Kurallar ve canlı hücreler.** Tileset'te:

| Kayıt | Ne yapar |
|---|---|
| `auto wall solid 16 17 … 31` | **Otomatik döşeme.** Tilemap'te `$wall` yazılan hücre, komşularına göre 16 parçadan birini alır (maske: kuzey 1, doğu 2, güney 4, batı 8). Kenarlar ve köşeler kendiliğinden seçilir. `solid`: grubun bütün hücreleri geçilmez (**kenar kuralından otomatik çarpışma**). |
| `anim 6 200 6 7 8` | **Canlı hücre.** 6 numaralı hücre 200 ms'de bir 6, 7, 8 olarak döner (su, ateş). Oyun saatiyle döndüğü için geri sarmada da aynıdır. |
| `ladder 12` | **Merdiven.** Üstünde yalnız dikey ve yavaş yürünür. `Climbing()` merdivende olup olmadığını söyler. |

**Katman seçenekleri:** `layer ad [above] [hidden] [parallax 50]`.

- `hidden`: Katman çizilmez, yalnız çarpışır (görünmez duvar).
- `parallax 50`: Katman kameranın yarı hızıyla kayar (uzak arka plan). Paralaks katmanı çarpışmaya katılmaz.

**Oyun sırasında hücre değiştirme:** `SetTile("ground", x, y, 0)`. Kapı açmak ya da duvar yıkmak için kullanılır; `-1` hücreyi boşaltır.

- Otomatik döşeme komşuları yeniden çözülür.
- Değişiklik kayıt durumudur: kayıtla gelir, geri sarmada geri döner, odaya bağlı kalır.
- Oyun başına en çok 256 hücre değişebilir.

**Tiled ve LDtk'den içeri alma** (Seviye Tasarımcısı'nda tilemap'i olmayan odada **+ Tiled / LDtk haritası al…**, ya da dosyayı ekrana bırak):

- **Tiled (`.tmx`):**
  - Ortogonal, sonlu harita ve tek tileset (içinde ya da harici `.tsx`).
  - Katman verisi CSV, base64 ya da base64+zlib olabilir.
  - Tile property'leri hücre özelliği olur: `solid`, `hide`, `ladder` (bool), `floor`, `trigger` (metin).
  - Tile animasyonu canlı hücre olur.
  - `parallaxx` paralaks, `visible="0"` gizli katman olur. Katmana `above` özelliği verilirse ön plan olur.
- **LDtk (`.ldtk`):**
  - İlk seviye içeri alınır: Tiles ve AutoLayer katmanları.
  - IntGrid değerleri gizli çarpışma katmanı olur.
  - Tileset enum etiketleri `Solid`, `Hide`, `Ladder` hücre özelliği olur. Özel veri satırları (`floor grass`, `trigger water`) zemin ve tetik olur.
  - Adı Above, Front ya da Roof ile başlayan katman ön plan olur.

İçeri alma üç içerik yazar: görsel `image.ad`, tileset `tileset.ad` ve harita `tilemaps/ad.mag`. Harita açık odaya bağlanır. Tek Ctrl+Z hepsini geri alır. Örnek dosyalar `examples/tilemaps/` altındadır (`tools/make_tilemap_samples.py` üretir).

### Şablonlar

Aynı türden çok yaratık (bekçi, düşman, boss) için bir **şablon** yazılır. Odada `spawn ad x y @template.guard alan=değer` ile yerleştirilir. Varyantlar şablondan türer; yalnız farkları yazılır. Editör her alanın hangi şablondan geldiğini gösterir.

Şablonlar ve yaratıklar Seviye Tasarımcısı'nda düzenlenir (bkz. Özellikler paneli). Dosyada `scale 1.5` boyu, `color RRGGBB` animasyonsuz düşmanın rengini, `sprite @image.x` tek resmini verir. Varyantta ya da yaratıkta tabandan geleni kapatmak için `animation none`, `sprite none`, `boss 0`, `guard 0` yazılır. `patrol dx dy` yaratığın durduğu yerden ölçülür.

---

## 7. Oyuncu, hareket ve çarpışma

- **`PlayerControl()`** yürüme, koşma, saldırı ve kaçınmayı bir çağrıda açar. Girdi tuşları `Bind(INPUT_ATTACK, KEY_MOUSE_LEFT)` ile değişir.
- **Çarpışma** ayak dikdörtgeniyle yapılır. Nesnelerin çarpışma derinliği oda dosyasındaki değerdir. Duvarlar ve kapalı kapılar geçilmez.
- **Kamera.** `Follow(CAMERA, PLAYER, 0)` kamerayı oyuncuya bağlar; kamera oda sınırında durur. `CameraPan(x, y, süre_ms)` ara sahnede kamerayı kaydırır.
- **Düşmanlar** hazır davranışlarla gelir: devriye, görme, duyma, kovalama, saldırı. Yakın dövüşte silah seçimi, darbe hissi (`HitFeel`), kaçınma ve boss vardır.
- **Karakterin kendi dövüşü.** Motor yalnız her aksiyon oyununda işe yarayan parçaları verir; bunlar oyuncunun animasyonundaki kayıtlarla açılır (animatörün **Dövüş** bölümü, kod gerekmez). Kayıt yoksa eski saldırı ve kaçınma çalışır.
  - **Dizi (sol tık):** `combo` kaydı olan klipler sırayla oynar (kamçı 1, 2, 3 …). Her vuruş kendi klibidir; **vuruş karesinde** yay içindeki düşmana bir kez vurur. Vuruş sürerken basılan tık sırada bekler. Klip bitince **sonraki vuruş süresi** (varsayılan 600 ms) içinde basılırsa dizi sürer, geçerse başa döner. Nişan farenin yönü (fare yoksa karakterin baktığı yön).
  - **Menzil yöne göre:** her yönün menzili ayrı olabilir. Animatörde sahnedeki yönü seç; **Menzil: Sağ** alanı ya da sarı yayın kenarı yalnız o yönü değiştirir, **Geri al** eski hâline döndürür. **Çizimden kendisi ayarla** açıkken menzili ve vuruş karelerini motor, vuruş efektinin (kamçının) çiziminden ölçer; çizimi yeniden alınca kendisi yeniler. Vuruş karesi de yöne göredir: o yönde kamçının **bakılan yönün üstünden geçtiği** kare (panelde **Vuruş karesi: Sağ** gibi yazar; elle değiştirirsen bütün yönlerde o kare olur, **Çizimden** düğmesi geri verir). İsabet duraklamasında ekranda bu kare kalır. Elle yazdığın değer ölçünün önüne geçer. Kapatınca ölçülen değerler yazılı kalır, oyunda bir şey değişmez.
  - **Atılma (Boşluk):** hareket yönünde mesafe/süre (160 px / 180 ms), başında dokunulmazlık (220 ms), iki atılma arasında bekleme (400 ms). Ayaktaki düşman atılmayı durdurur. Kayıt yoksa eski kaçınma (dayanıklılık) kalır.
  - **Hasar sonrası dokunulmazlık:** ayar `hurt_guard MS` (varsayılan 500); ayar verilince karakter bu sürede yanıp söner.
  - **Uzaklık** ayaktan ölçülür: `Get(PLAYER, FOOT_X)`, `Get(dusman, FOOT_Y)` oyuncuda ve nesnede aynı anlamdadır (`Y + HEIGHT` nesnede ayak değildir).
  - **Oyuna özgü kurallar betikte.** Motorun betiğe verdikleri: `HitLine(x0, y0, x1, y1, genişlik, hasar)` çizgi boyunca düşmanlara vurur (içlerinden geçer, engel keser); `Set(PLAYER, COMBO_REACH, 125)`, `COMBO_SPEED` ve `COMBO_ANGLE` dizinin menzili, hızı ve yay genişliği (yüzde; yayın içindeki herkese vurulur); `Set(PLAYER, DASH_READY, 0)` atılmayı durdurur, `Get(PLAYER, DASHING)` atılma sürüyor mu; `Get(PLAYER, DRAW_SCALE)` çizimin bir pikseli oyunda kaç piksel (betikte mesafeyi bununla çarp: karakterin boyu değişince mızrağın boyu da uyar). Oyuna özgü bir dövüşün kuralları hazır örnek olarak `examples/dovus/kamci_dovusu.magc` dosyasında: projenin `data/` klasörüne kopyala, betiğine `include "kamci_dovusu.magc";` ve `Game` içine `KamciDovusu();` yaz. Sayılar dosyanın başında.
  - **Efektler:** vuruş efektleri (kamçı izi, elektrik) karakterle birlikte, doğru karede, gövdenin önünde ya da arkasında çizilir. Aseprite dosyasının yanına çizim aracının yazdığı `<ad>_baglari.json` konursa içeri alma efekt dosyalarını okur, `sprites/<ad>_fx.png` sayfasına dizer ve vuruş karelerinden diziyi kendisi kurar.
- **Etkileşim.** E tuşu önündeki nesnenin `use` olayını çalıştırır.

---

### Statlar, hasar türleri ve yetenekler

Oyununun stat listesini sen yazarsın; motor yalnız anlamını bildiği görevleri bağlar. Hepsi **Seviye Tasarımcısı → Veritabanı → Statlar / Yetenekler** sekmelerinde, kod yazmadan.

- **Stat:** adı, oyuncunun başlangıç değeri, en azı, en çoğu ve istersen **motordaki görevi**. **Hazır set ekle** sekiz stat ve iki hasar türü yazar (can, güç, zırh, direnç, saldırı hızı, hız, can çalma, hızlandırma). Dosyada: `stat guc 10 as damage`.

| Görev | Ne yapar |
|---|---|
| Azami can (`health`) | `MAX_HEALTH` ile aynı sayı |
| Saldırı gücü (`damage`) | vuruşun hasarı (`DAMAGE`) |
| Hareket hızı (`speed`) | yüzde; 100 normal |
| Saldırı hızı (`attack_speed`) | yüzde; dizi, silah ve düşman saldırısı |
| Vuruş menzili (`reach`) | yüzde |
| Hızlandırma (`haste`) | yetenek beklemesi: taban × 100 / (100 + değer) |
| Can çalma (`lifesteal`) | verdiğin hasarın yüzdesi kadar can |
| (görevsiz) | yalnız sayı; zırh ve direnç böyledir, kodda da kullanılır |

- **Hasar türü ve onu düşüren stat:** `damage fiziksel zirh`. Hasar = güç × 100 / (100 + zırh); 100 zırh yarıya indirir, eksi zırh artırır. İlk tür olağan vuruşun türüdür.
- **Düşmanda:** şablonda ya da yaratıkta aynı statlar (panelde **STATLAR**). Yazılmayan stat 0'dır; yüzde görevlilerde 100. **Hasar türü**, **Vuruş menzili**, **Hazırlık**, **Vuruşlar arası**, **Aldığı hasar %** ve **Teslim olur** aynı panelin DÖVÜŞ bölümündedir. Teslim olan düşman canı bitince ölmez; vurmaz, vurulmaz, `surrender` olayı çalışır.
- **Güçlenme:** `Boost(PLAYER, SPEED, 20, 3000, 1)` 3 sn %20 hız. Son sayı **kaynak**: aynı kaynak süreyi yeniler, başka kaynak üstüne eklenir. Yavaşlatma eksi yüzde, kalkan `DAMAGE_TAKEN` eksi. `Get` tabanı, `Stat` güçlenmiş hâli verir.
- **Yetenek:** adı, tuşu, beklemesi, hakkı (iki hak: iki kez üst üste), bedeli (dayanıklılık ya da bir oyun değeri), klibi ve çalıştıracağı olay. **Kural yaz** düğmesi olay sayfasını açar. **Baştan açık** kapalıysa hikâyede `SetAbility(ABILITY_GIRDAP, true)` ya da kuralda **Yeteneği aç** ile kazanılır.
- **Her odada çalışan kurallar:** olay sayfasındaki listenin sonunda **oyuncunun vuruşu tutunca**, **hasar alınca**, **ölünce**, **adım atınca** ve her yetenek vardır. `project.mag`'de `on player hit Olay` satırıdır.
- **Savaş eylemleri** (olay sayfasında hazır; kodda aynı adla): **Çevreye vur** `HitCircle`, **Vur** `Strike` (dirençler işler), **Vuruşu sıçrat** `NextTarget` + `Strike`, **Sersemlet** `Stun`, **Savur / çek** `Knockback`, **Yavaşlat** ve **Güçlendir** `Boost`, iki nesne arasına ışın `Beam`. Son vuruşun hedefleri `foreach (e in hits)` ile gezilir.
- **Ekranda:** `{STAT.guc}`, `{ABILITY.girdap}` (kalan saniye), `{ABILITY.girdap.charges}`; göstergede `bind=STAT.guc`, `bind=ABILITY.girdap`, `bind=STAMINA`.
- **Sersemletme kuralları** animatörün **Dövüş** bölümünde: boss payı (`boss_stun 40`) ve üst üste sersemletme (`stun_again 4000`).
- **Ad değiştirmek güvenlidir:** Statlar sekmesinde adı değiştirince şablonlar, odalar, ekranlar, betikler ve kurallar birlikte değişir. Kullanılan stat silinmez; nerede kullanıldığı yazılır.
- **Tam örnek:** `examples/dovus/vena_yetenekleri.magc` (yük, elektrikli vuruş, duvardan geçen ışın, perde, girdap, aşırı yük). Dosyanın başında kurulumu ve `project.mag` satırları yazar.

### Engeller ve geçiş: alçak engel, çukur, kırılabilir nesne, kaçan düşman

Hepsi seviye ekranından kurulur (nesneye, alana ya da düşmana tıkla; sağ tık menüsünde de var); oda dosyasına şu kayıtlar yazılır.

- **Alçak engel** (masa, korkuluk, alçak duvar): yürüyen durur, **atılan (Boşluk) üstünden geçer**. Görüşü ve vuruşu kesmez. Nesnede `set masa low 1`, bölme duvarında satır sonunda `low`, karoda `low` hücresi ya da katmanı. Atılma engelin içinde bitecekse ötesine kadar uzar; engel atılmadan genişse duvar gibi durdurur.
- **Çukur:** alan kaydı `pit cukur [damage N] [fall Olay]` ya da karoda `pit`. İçine yürüyen küçülerek düşer, hasar alır ve **son güvenli yerine** döner; atılarak üstünden geçilir. Hasar yazılmazsa projenin ayarı (`fall_damage`, varsayılan 10; ses `fall_sound @sound.x`). Ayar: oyuncuyu seç → **Çukura düşme hasarı**. Düşmanlar ve itilen nesneler çukura girmez.
- **Kırılabilir nesne** (sandık, fıçı): `break sandik 60 [effect AD|@anim.x|none] [sound @sound.x] [broken @image.x] [keep]`. Oyuncunun vuruşu, `HitLine` ve `Damage(nesne, N)` canını azaltır; bitince parçacık (ya da seçtiğin kırılma animasyonu) ve ses çıkar, nesnenin `death` olayı çalışır, içinden geçilir. `broken` kırık hâlin görselini bırakır (yazılmazsa kaybolur); `keep` odaya dönünce de kırık tutar.
- **Atlayan düşman:** düşmanda (ya da şablonunda) `jump=160`: yolunun üstündeki alçak engelin ve çukurun üstünden en çok 160 piksel atlar. `0` atlamaz.
- **Kaçan düşman:** `flee jale 260 900 300 1200 520 [done Yakalandi]`: oyuncu 260 pikselden yaklaşınca sıradaki durağa koşar, orada yeniden bekler; son durakta `done` olayı çalışır ve kendini savunmaya başlar. Tuvalde: düşmanı seç → **Oyuncudan kaçar** → **+ Durak ekle**, sonra duraklara sırayla tıkla (Enter ya da Esc bitirir). Mor duraklar ve yarıçap halkası sürüklenir. En çok 16 durak.
- Koddan: `Pit(alan, hasar)` (−1: ayardaki hasar), `Breakable(nesne, can)`, `Flee(düşman, x, y, yarıçap)`, `Set(nesne, LOW, 1)`, `Set(düşman, JUMP, 160)`.
- Kayda, geri sarmaya ve botlara girer. Düşman artık karo duvarından ve bölme duvarından geçemez, arkasını da göremez.

### Fizik: itilen, kayan, fırlatılan nesneler

- **Gövde:** oda kaydı `body sandik` nesneyi gövde yapar. Oyuncu yürürken iter; ağır gövde (`mass 3`) yavaş gider, oyuncu onun hızında ilerler. Seçenekler: `mass M` (0,1..1000), `friction F` (px/sn², varsayılan 600), `bounce B` (0..1, duvardan sekme), `fixed` (itilmez). Seviye ekranında nesne panelinde **Fizik gövdesi** aynı ayarları yazar.
- **Fırlatma:** `Push(Find("top"), 300, 0)` gövdeye hız ekler (kütleye bölünür); sürtünme yavaşlatır, duvara ya da nesneye çarpınca durur ya da seker. `Body(nesne, kütle)` koddan gövde kurar, `0` kaldırır.
- **Eğim, rüzgâr, buz:** alan kaydı `force alan fx fy [friction YÜZDE]` alanın içindeki gövdelere ivme verir ve sürtünmeyi çarpar (`force buz 0 0 friction 10` kaygan zemin).
- **Bulmaca plakası:** gövde bir alana girince alanın giriş olayı çalışır (oyuncu girmiş gibi). Sandığı plakaya itince kapı açılan bulmaca kodsuz kurulur: `area plaka ... enter KapiyiAc` ya da olay sayfasında kural.
- Gövdeler kutudur (ayak kutusu), kayda girer; geri sarma ve botlar aynı sonucu görür.

## 8. Eşyalar, envanter ve oyun durumu

Eşya dosyası (`items/battery.mag`):

```
MAG_ITEM 1
name Pil
group consumable
icon @icon.battery
description Mini oyunlardan kazanılır. Fenerin yedek enerjisi.
heal 25
```

Ad en çok 63, açıklama en çok 399 bayttır (Türkçe harf iki bayt sayılır). Yazıldığı gibi görünür: büyük-küçük harf ve bütün noktalama işaretleri serbesttir. Sığmayan yazı çantada kendiliğinden alt satıra geçer.

Kodda:

```c
AddItem(ITEM_BATTERY, 2);
if (SpendItem(ITEM_OFFICE_KEY, 1)) { ... }
int n = ItemCount(ITEM_BATTERY);
Inventory();                       // P ile açılan hazır çanta
```

Eşyaya ek özellikler verilebilir:

- **`page`:** okunabilir belge yapar.
- **`combine`:** iki eşyayı birleştirince üçüncüsünü verir.

**Oyun durumu** `project.mag` içinde adlandırılır:

```c
Set(GAME, DOOR_OPEN, 1);
if (Get(GAME, DOOR_OPEN) == 1) { ... }
if (Once(GOT_KEY)) { ... }         // yalnız ilk seferde doğru
```

Bütün durum kayda girer. Zaman şeridinde bir değerin ne zaman değiştiği işaretlenir.

---

## 9. Görseller ve animasyon

- **Görseller:** PNG. Motor dosyaları önbellekte tutar ve sınırları denetler.
- **Çizilmemiş klip:** koşu yoksa yürüyüş, öteki durumlarda bekleme klibi oynar. Dövüşlü oyunda Sorunlar eksik klipleri yazar.
- **`.animag` animasyonları.** Tek dosyada bir sprite sayfası tanımlanır. Her durum bir klipte durur: bekleme, yürüme, koşma, saldırı, hasar, ölüm, kaçınma, alma, açma, konuşma, düşme, tırmanma. Her klip dört yönde oynar. Motor hangi klibin oynayacağını hareketten kendisi seçer; oyuncu merdivendeyken tırmanma klibi oynar (durunca kare donar). Düşme ve alma/açma/konuşma `PlayClip` ile oynar.

  ```
  MAG_ANIM 1
  sheet @image.hero 16 24
  clip idle 0 0 1 4 loop
  clip walk 4 0 4 8 loop
  clip attack 12 0 4 12 once
  ```

  - **Hikâyeye özgü klipler:** durum adı olmayan her klip adlı özel kliptir: `clip otur 48 0 3 10 once`, `clip seans 52 0 2 6 loop` (en çok 48). Kodda `PlayAnimation(Find("moreau"), "seans")` oda kaydı `anim` olan nesnede, düşmanda ya da `PLAYER`'da oynatır; boş ad durdurur. Nesnede `once` klip son karesinde kalır (diz çökmüş son poz), oyuncuda bitince yürümeye döner.
  - **Sekiz yön:** `directions 8` ile her klip sekiz satırdır: aşağı, sol, sağ, yukarı, sol-aşağı, sağ-aşağı, sol-yukarı, sağ-yukarı. Oyuncu çapraz yürüyünce çapraz satır çizilir, dururken son yön kalır. Oyunun yönü (vuruş, etkileşim) dört yönlü kalır.

  - **Klibin satır sayısı:** `clip uzun_bekle 32 0 16 9 once rows=1` her yönde aynı satırı çizer (yalnız önden çizilmiş klip); `rows=4` sekiz yönlü sayfada çaprazlarda yanın satırını çizer. Verilmezse klip sayfanın yön sayısı kadar satırdır. Aseprite içeri alma bunu kendisi yazar; tek yönlü klip sayfada 8 satır kaplamaz.

  Ek kayıtlar (durumlarda ve özel kliplerde; özel klibin `clip` satırı önce gelir):
  - `time`: tek tek kare süreleri (`time kamci1 0 55`).
  - `point`: elin ya da ayağın yeri; yön sekiz addan biri: `down left right up downleft downright upleft upright` (`point hand kamci1 downleft 3 70 52`). Çaprazda nokta yoksa yanınki, özel klipte hiç yoksa beklemeninki kullanılır.
  - `event`: ayak değince adım sesi.
  - `cue`: bir kareye ses ve efekt: `cue kamci1 3 sound @sound.islik effect @anim.kivilcim at hand turn`. `at`: `feet` (varsayılan), `center`, `hand` (o karenin el noktası); `turn` efekti karakterin baktığı yöne çevirir. Kare oynayınca bir kez çalışır; oyuncuda, düşmanda, `anim` kayıtlı nesnede. En çok 64.
  - `hit`: vuruş düşmana tutunca **onun üstünde** çıkan ses ve efekt: `hit sound @sound.saklama effect @anim.isabet turn`.
  - `stretch`: elden nişan yönüne parça parça uzayan silah (kamçı, zincir, ışık kılıcı): `stretch kamci2 @image.halat tip @image.uc reach 180 from 2 to 5 out 60 back 90`. Parça görseli sağa bakan küçük bir çizimdir, motor yan yana dizer ve her açıda çevirir; `reach` yazılmazsa vuruşun menzili kadar uzar, `out`/`back` uzama ve geri dönüş süresidir (ms). Klip başına bir, en çok 8.
  - `attack_frames`: vuruşun aktif kareleri.
- **Aseprite içeri alma.** `.aseprite` dosyası doğrudan içeri alınır:
  - Etiketler klip olur. Durum adı (`bekle`, `yuru`, `idle` ...) durum klibi, başka her etiket (`otur`, `seans`, `kaybol` ...) adlı özel klip olur.
  - Yön son ekleri: `_asagi/_sol/_sag/_yukari` (ya da İngilizcesi); çapraz son ek (`_asagisol`, `_yukarisag` ...) varsa animasyon sekiz yönlü olur, eksik çapraz karşı çaprazın aynası ya da yan görünüştür.
  - Sayfa en çok 8192 × 8192 piksel. Klipler sayfaya yan yana dizilir; eski yerleşime (klip başına sabit 4/8 satır) sığmayan dosya kendiliğinden sığdırılır.
  - **Bir karakter, birden çok dosya:** büyük karakter dosyalara bölünür (Kate: `kate_hareket`, `kate_kamci`, `kate_yetenek`, `kate_hasar`, `kate_eylem`, `kate_son`). Animatöre dosyaların hepsini birlikte bırak, seç ya da klasörü bırak: hepsi tek animasyon olur (ad, dosya adlarının ortak öneki: `kate`). Tuval yüksekliği farklı olanlar (föy, portre) atlanır ve iletide sayılır. Yüksekliği aynı, genişliği farklı dosyalar birleşir: hücre en geniş tuvaldir, dar tuval ortasına konur, taban ve noktalar korunur (Kate: hareket 128×240, kamçı 192×240); aynı adlı klip iki dosyada varsa ilki alınır. Sonradan dosya eklemek için animatörde sağ tık → **Aseprite dosyası ekle…**; **Aseprite'tan yeniden al** bütün dosyaları yeniden okur (elle düzeltmeler korunur).
  - **Denetim:** içeri alınca kareler denetlenir ve rapor içeri alma iletisine eklenir: yarı saydam piksel (boyalı çizimde serbest), bekleme/yürüme/koşmada taban kayması, karede ayrı duran 3+ piksellik parça, palet dışı renk (ayar dosyasında `anim_palette @image.palet` verilirse). Örnek: `Denetim: pickup sol 3. kare: kopuk parca`.
  - Slice'lar nokta olur.
  - Yeniden içeri alınca editörde yaptığın elle düzeltmeler korunur (üç yönlü birleştirme).
- **Durum çeşitleri:** `variant idle sikildi 0 4 4 8 loop` (satır, sütun, kare, fps, döngü). Hasarda darbe ağırsa `heavy` ya da `knockback`, hafifse `light`; ölümde arkadan vurulunca `back`, önden `front` ya da `knees` seçilir. Diğer çeşitler taban klibiyle birlikte sırayla (belirlenimci) seçilir. Çeşitler kare olayı (adım, vuruş) taşımaz.
- **Efekt oynatmak.** Efekt, bekleme klibi `once` olan küçük bir animasyondur (kıvılcım, toz, kan, büyü); tek yön yeter (`directions 1`, `native`).
  - `Effect("@anim.kivilcim", x, y, 45)` dünyada o noktada bir kez oynatır ve kaldırır; son sayı derece (0 sağ, 90 aşağı). Tek yönlü çizim o açıya döner, 4/8 yönlü çizimde o yönün satırı seçilir.
  - `EffectOn(dusman, "@anim.yildiz", 2000)` nesnenin üstünde 2 saniye döner ve onunla gider (sersemleme yıldızları, kalkan); süre 0 ise bir kez oynar.
  - `Stretch(PLAYER, x, y, 300)` karakterin `stretch` parçasını verilen noktaya uzatır ve geri çeker (kanca, mızrak).
  - Efektler derinliğe göre karakterlerin önünde ya da arkasında çizilir; kayda ve geri sarmaya girer. Aynı anda en çok 48 efekt; dolunca en eskisi düşer.
- **Takı:** `Attach(PLAYER, IMAGE_KILIC, 2, 8)` görseli sayfanın el noktasına takar. `-1` çıkarır.
- **İskelet kaldırıldı (27.5e).** Eski `rig`/`motion`/`blend`/`ik`/`tune` kayıtları açık bir hatayla reddedilir; eski iskeletli karakteri kare sayfasına çevirip (bu sürümden önce Piksele pişir ile) öyle getir. `project.mag`'deki `rig`/`motion` satırları uyarı verir: sil.
- **Kodda:**

  ```c
  Set(PLAYER, ANIMATION, ANIM_HERO);   // ya da PlayerAnimation("animations/hero.animag")
  PlayClip(CLIP_ATTACK);
  if (ClipDone()) { ... }
  PlayAnimation(PLAYER, "incele");      // adlı özel klip (betikte de aynı)
  ```

---

## 10. Ses ve müzik

- **Biçimler.** WAV ve OGG desteklenir. Uzun OGG dosyaları belleğe yüklenmez, akarak çalar.
- **Kanallar.** Dört kanal vardır: efekt, müzik, ortam, arayüz. Her kanalın düzeyi ayrıdır; `FadeAudio` ile yumuşakça değişir. Varsayılan düzeyler ayar dosyasında: `volume_effects`, `volume_music`, `volume_ambience`, `volume_ui` (yüzde).
- **Çalma.** `Sound(SOUND_X)` efekt, `Music(SOUND_X)` döngülü müzik, `Ambience(SOUND_X)` döngülü ortam sesi çalar. Odaya bağlı ses için oda kaydı yeter: `music @sound.x`, `ambience @sound.x` (`none` susturur).
- **WAV.** 16 bit PCM, mono ya da stereo, 44100 ya da 48000 Hz. Başka biçim içeri alınırken hata verir.
- **Adım sesleri zemine göre.** `project.mag`'de `footstep halı @sound.x` tanımlanır; oda ya da alan `floor halı` der. Animasyonun ayak olayı sesi çalar.
- **Müzik katmanları ve gerilim.**
  - `Tension(yüzde)` gerilimi ayarlar; müzik katmanları gerilime göre açılır.
  - `Director` açıkken motor gerilimi kendisi hesaplar: kovalama, bekçi, düşman, can ve karanlıktan.
  - Gerilim birikim, doruk ve dinlenme evrelerinden geçer. Hesap belirlenimcidir.
- **Duyulma.** `Noise` ile çıkan ses ve koşarken çıkan ses düşmanlarca duyulur (`Heard`).
- **Tempo ve ölçü.** `project.mag`'de `tempo @sound.muzik 120 4` (vuruş/dk, ölçüde vuruş). Tempolu müzik çalarken `Music` ile verilen yeni parça bir sonraki ölçü başında girer; gerilim katmanları da ölçü başında açılıp kapanır. `MusicBeat()` kaçıncı vuruşta olunduğunu söyler (oyunu müzikle eşlemek için).
- **Vurgu.** `Stinger(SOUND_X)` müziğin üstünde bir kez çalar: tempolu müzikte bir sonraki vuruşta başlar, çalarken müzik kısılır. Örnek: düşman fark edince, kapı açılınca.
- **Konumlu ses.** `SoundAt(SOUND_X, x, y)` dünyadaki bir noktada çalar; oyuncuya uzaklık düzeyi, yön sol/sağı belirler. Odanın sürekli konumlu sesleri `emitter` kaydıyla (buzdolabı, saat, damla). Başka karakterlerin adım sesi de yerinden duyulur.
- **Yankı.** Oda kaydı `echo stone 60`: efektler ve ortam sesi o odanın büyüklüğünde yankılanır. Yerler: `room` (küçük oda), `stone` (taş oda), `hall` (salon), `corridor` (taş koridor), `bath` (banyo), `cave` (mağara), `pipe` (boru, lağım), `forest` (orman); sayı yüzde, yazılmazsa 60. `echo none` kapatır. Müzik, arayüz sesi ve seslendirme yankılanmaz; odadan çıkınca kuyruk sönerek biter. Editörde Ses → oda → **Yankı**.
- **Duvarın arkasındaki ses.** Ayar `sound_walls true`: konumlu ses ile oyuncunun arasında geçilmez karo ya da bölme duvarı varsa sesin tizleri kesilir; kapıdan geçince açılır.
- **Ses hiç kesilmez.** Konuşurken, mini oyunda, kapı geçişinde ve isabet duraklamasında müzik, ortam sesi ve başlamış efektler sürer. Oyunun penceresi arka plana geçince ses durur, geri gelince kaldığı yerden sürer.
- **Altyazı.** `caption @sound.kapi [kapı gıcırdadı]` (Ses rolünde sesi seç → **Altyazı**): oyuncu ayarlardan açınca, ses duyulurken yazısı ekranın sağında çıkar; konumlu seste sesin geldiği yan da görünür. Duymayan ya da sessiz oynayan içindir.
- **Çeşitleme.** `vary @sound.adim 8 30`: her çalışta perde ±%8, ses %30'a kadar azalır; `alt @sound.adim @sound.adim2`: her çalışta seslerden biri. Seçim belirlenimcidir (aynı oyun aynı sesleri çalar; geri sarma bozulmaz).

---

## 11. Hikâye: diyalog, görev, karakter, ara sahne

**Diyaloglar** düğüm ve seçeneklerden oluşur (`story/*.mag`). Editörde grafik olarak kurulur; düğümler sürüklenip bağlanır.

```
MAG_DIALOGUE 1
id|0
speaker|@character.guard
entry|opening
node|opening|end|Hoş geldin. ...
choice|opening|accept|Belgeyi aramayı kabul et.|accepted|once|show|all|required
condition|accept|quest|0|eq|0
effect|accept|start|0|1
```

- **Koşullar:** görev durumu, eşya, bayrak, değer.
- **Etkiler:** görev başlat ya da ilerlet, eşya ver ya da al, bayrak ve değer, olay çalıştır.
- **Düğüm türleri:**
  - Her satırın kendi konuşanı olabilir: `who|n2|@character.ayse` (yoksa diyalogun konuşanı).
  - Düğüme girince etki: `do|n3|add|guven|1` (seçenek etkisiyle aynı işlemler).
  - **Metinsiz düğüm** oyuncuya görünmez, kendiliğinden ilerler: önce giriş etkileri uygulanır. Seçenekleri varsa koşul dalıdır: koşulu tutan ilk seçenek seçilir (metni boş kalabilir), hiçbiri tutmazsa `node`'un devamı. Metinsiz düğümler kendi aralarında döngü kuramaz (hata).
  - Başka diyaloga atlama: devam ya da seçenek hedefi `@dialogue.ad` olur; o diyalogun girişinden sürer.
  - Bir etki başarısız olursa (ör. olmayan eşyayı almak) o adımdaki her şey geri alınır.
- **Gizli seçenek.** Kapalı bir seçeneğin neden açılmadığı oyunda incelenebilir.
- **Kodsuz konuşma.** Odada `talk` kaydı yeter. Kodla başlatmak için `Talk(id)` kullanılır.
- **Sunum:**
  - Karakter portresi ve duygusu. Ayar `portrait big` portreyi görsel romanlardaki gibi büyük, kutunun üstünde durur çizer (varsayılan `small`: yazının yanında küçük).
  - Kutunun görseli: ayar `dialogue_box @image.x` (ve isteğe bağlı `name_box @image.y`, konuşanın adı etiketin içinde). Görsel dokuz dilimle gerilir: köşeler bozulmaz, kenarlar ve orta uzar. Görsel yoksa çizilmiş panel.
  - Daktilo hızı (`TextSpeed`).
  - Titreme, dalga ve renk etiketleri.
  - Uzun metin, panelin yüksekliğine göre sayfalara bölünür.
  - **Canlı portre.** Karakter dosyasında `mouth|*|@image.agiz` ve `blink|*|@image.goz`: konuşurken ağız açılıp kapanır, birkaç saniyede bir göz kırpar. `*` bütün duygular içindir; yerine duygunun adı yazılırsa yalnız onda. Görsel, portreyle aynı tuvalde, zemini saydam ve yalnız ağız ya da göz çizili bir PNG'dir. Editörde Senarist → **Karakterler → Canlı portre** (soldaki önizlemede oynar).
- **Süreli seçim.** Düğüme `time|n3|4.5|sus`: seçenekler çıkınca 4,5 saniye sayılır, süre dolunca `sus` seçilir (yazılmazsa o an üstünde durulan). Süre çubuğu kutunun üstünde iner. Geçmiş açıkken, duraklatınca ve yazı daktilodayken süre durur. Oyuncu `OPTION.timer` ile süreyi iki katına çıkarır ya da kapatır.
- **Satırın sesi.** `voice|n3|@sound.x` satır söylenirken çalar, satır geçilince susar; `voice|n3|@sound.y|v2` akıllı cevabın sesi. Başka dilin sesi çeviri dosyasındadır: `dialogue.x/n3/voice<TAB>@sound.z`. Düzeyi `OPTION.voice`. Senarist'te dosyayı karta bırakmak yeter; **Çeviri → Seslendirme listesi…** bütün satırları söyleyeni ve beklenen dosya adıyla `lang/seslendirme_listesi.tsv`'ye yazar, o adla gelen dosya kendi satırını bulur.
- **Geçmiş, kendiliğinden ilerleme, hızlı geçme.** Konuşurken `history_key` (varsayılan Tab) son 64 satırı açar (betikte `TalkHistory()`); `OPTION.auto` yazıyı okuma süresine göre ilerletir (`auto_key` ile tek tuş); `skip_key` (varsayılan Ctrl) basılıyken daha önce okunmuş satırlar hızla geçer, okunmamışta ve seçenekte durur (`OPTION.skip` 1: okunmamışı da geçer).
- **Seçenekler.** Bir seçeneğin yazısı en çok 300 bayttır, sığmazsa alt satıra geçer (en çok 4 satır). Ekrana sığmayan seçenek varsa listenin üstünde ya da altında ok çıkar. Oyuncu ↑ ↓ ya da W S ile gezer, E, Enter ya da Boşluk ile seçer; fareyle de seçeneğe tıklar. Tıklamak konuşmayı da ilerletir: ilk tık yazıyı tamamlar, ikincisi geçer.
- **Görevler** adım adım ilerler ve ödül verir. Oyuncunun okuduğu yazılar görev dosyasındadır: `about|` görevin özeti, `step|1|` birinci adım sürerken yapılacak iş (en çok 300 bayt).

  ```
  MAG_QUEST 1
  id|0
  title|Eski mektup
  steps|2
  about|Biri bu mektubu yıllarca saklamış.
  step|1|Çekmecede anahtarı ara.
  step|2|Mektubu Ron'a götür.
  ```

  Ekranda `{QUEST.goal}` seçili görevin şimdiki hedefini, `{QUEST.about}` özetini, `{GOAL}` en son değişen görevin hedefini, `{GOAL.quest.mektup}` belli bir görevinkini yazar. Kodda `QuestGoal(QUEST_MEKTUP)`; `Tip(QuestGoal(-1));` hedefi kısa istem olarak gösterir.
- **Karakterler** ad, portre ve yazı tipi taşır. **Lore** kitabı oyunu değiştirmeyen bilgi sayfalarıdır.
- **Ara sahne (Sinematik).** İçerik türü `cinema` (`cinemas/*.mag`). Bir zaman çizelgesidir: görsel, animasyon, renk ve yazı katmanları anahtar karelerle hareket eder; kamera kayar ve yakınlaşır; işaretler ses, alt yazı, seçim, konuşma, olay ve oyuncu yürütme çalıştırır. Editörün **Sinematik** rolünde kurulur (bölüm 17). İki biçimi vardır: oyunu örten sahne (`cover true`: açılış, son, anı) ve odanın üstünde oynayan sahne (`cover false`: odadaki nesneler ve oyuncu yürür, kamera odayı gezer).
  - **Başlatmak:** odanın panelinde **Girişte ara sahne** (oda kaydı `cinema @cinema.x once`), olay sayfasında **Ara sahne oynat**, diyalogda olay, ya da kodda `Cinema("@cinema.x");` ardından `wait until !CinemaActive();`.
  - **Atlamak:** oyuncu kullan tuşunu basılı tutar (`skip hold`), bir kez basar (`tap`) ya da atlayamaz (`off`). Atlanan sahne izlenen sahneyle **aynı sonuca** varır: kalan bayrak, eşya, olay, müzik ve yürüyüşlerin sonu sırayla uygulanır; yalnız kısa sesler, alt yazılar ve sarsıntı geçilir. Seçimde ve konuşmada durur, çünkü onlara oyuncu karar verir.
  - **Bitince:** odaya git, olay çalıştır, ekran aç, başka sahneye geç ya da konuşma başlat (`end room @room.cati 320 410`).
  - Kayıt, geri sarma ve yeniden oynatma sahnenin ortasında da çalışır. Yazılar çeviri tablosuna girer. Sorunlar paneli eksik içeriği, tanımsız olayı, olmayan bayrağı ve odada bulunmayan nesneyi söyler.
- **Ara sahne (kodla).** Oyun dilinde `// @cutscene Başlık` ile işaretlenmiş bir olaydır. Editör onu adım listesi olarak da gösterir, ama tek kaynak metindir. `Cutscene` oyuncu kontrolünü kilitler.

  ```c
  // @cutscene Bekçi uyarır
  event GuardScene() {
      Cutscene(true);
      Say("BEKCI: DUR!");
      wait until !Talking();
      CameraPan(400, 300, 1500);
      wait 1500;
      Cutscene(false);
  }
  ```
- **Akıllı cevaplar.** Bir satırın aynı anda birden çok karşılığı olabilir: `alt|düğüm|ad|once|all|metin`. Koşulu tutanlardan **en özel** olan (en çok koşullu) söylenir. `once` olan bir kez söylenir, sonra sıra ötekine geçer; hiçbiri tutmazsa satırın kendi metni. Koşulsuz dallarda da `pick|düğüm|best` aynı kuralı uygular.

  ```
  node|selam|son|Duvar konuşmuyor.
  alt|selam|cok_oldu|repeat|all|{count deaths} kez öldün. Saydım.
  condition|cok_oldu|count|deaths|ge|10
  ```
- **Oynanış sayaçları.** `deaths` (ölüm), `loads` (kayıt yükleme), `saves`, `skips` (geçilen konuşma), `minutes` (oynama), `opens` (oyunun açılışı). Koşulda `count`, metinde `{count deaths}`, kodda `PlayCount(COUNT_DEATHS)`. Kayıt yüklemek bunları geri almaz. `project.mag`'de `flag ad forever` ya da `value ad forever` yazılan bayrak ve değer de bütün kayıtlarda ortaktır.
- **Metindeki yer tutucular.** `{key use}` oyuncunun o eyleme atadığı tuşu, `{value para}` bir değeri, `{count deaths}` sayacı, `{item belge}` eşyanın adını yazar. Konuşmada, belgede, ekranda ve tuş isteminde çalışır.
- **İncele, yakından bak, tuş istemi:**
  - `Inspect("Eski bir masa.")` inceleme kutusunu açar (konuşma kutusundan ayrı görünüşü vardır).
  - `LookAt("@image.telgraf", "Hızla yazılmış.")` resmi büyük gösterir, altına yazısını yazar. Diyalogda bir satıra `picture|düğüm|@image.x` aynı işi yapar.
  - `Tip("{key use} ile kapıyı aç.")` ekranın altında kısa bir istem gösterir. Aynı istem yalnız ilk kez çıkar; her seferinde istersen `TipAlways`. Süresi ayar `tip_time` (ms).
- **Karaktere özel konuşma görünüşü.** Karakter dosyasında `look|anahtar|değer`: kendi kutusu (`box`), ad etiketi (`plate`), müziği (`theme`), konuşma sesi (`voice`) ve perdesi (`pitch`), yazı/ad/kenar renkleri, yazı hızı (`speed`), dize sonunda duraklama (`pause`), titreme (`shake`), öteki seslerin kısılması (`hush`), ekranın solması (`pale`). `name_if|Yabancı|flag|tanisti|eq|0` koşul tutarken karakterin adını değiştirir. `overlay|@image.damar|flag|karanlik|eq|1` koşul tutarken portrenin üstüne aynı çerçevede bir resim bindirir (en çok 4; bütün duygularda görünür; resmi portreyle aynı tuvalde, saydam zeminle çiz).
- **Defter.** Ayar `journal @dialogue.defter` karakterin günlüğünü o diyalogdan yazar: `JournalAdd()` o an koşulu tutan satırı deftere ekler, kayıt noktasında kendiliğinden eklenir. Hazır **Defter** ekranı notları listeler; metinde `{JOURNAL}` şu anki düşünceyi yazar.
- **Belge.** Eşyanın sayfaları (`page METİN`, en çok 12) ve sayfa resmi (`page_image @image.x`). `ReadDocument` ya da oda kaydı `read` açar.
- **Görev bitirmek.** `EndQuest(QUEST_X, true)` görev hangi adımda olursa olsun bitirir ve ödülleri verir; `AdvanceQuest` bir adım ilerletir. Oyun dilinde her diyalogun ve görevin sabiti vardır: `Talk(DIALOGUE_BEKCI)`, `StartQuest(QUEST_KAPI)`.
- **Senaryolar.** Senaryo dosyaları bir hikâye yolunu komut komut oynatır ve değişmezleri denetler. Örnek değişmez: "aynı ödül iki kez alınmaz". Bozulursa ilk ihlal eden komut satırı bildirilir.
- **Film şeridi.** Oynanışta verilen her seçim bir "an"dır. Bir anı seçip farklı bir seçim yaparsan yeni bir dal açılır; eski gelecek arka planda yürür ve iki dal karşılaştırılabilir.

---

## 12. Arayüz: ekranlar, yazı tipleri, diller

- **Ekranlar** (`screens/*.mag`) veriyle tanımlanır:
  - Öğeler: düğme, metin, liste, kaydırıcı, harita.
  - Hazır eylemler: kaydet, yükle, geri, çık, ses düzeyi.
  - Öğeler oyun değerine bağlanabilir.
  - Düğmenin görseli olabilir (`image=@image.x`: kutu yerine resim) ya da düğme görünmez olabilir (`look=hidden`): bir resmin üstünde tıklanan yer (masa yakın planında mektup, telefon, lamba). Seçili düğmenin çevresinde ince çerçeve çıkar.

  Editörde sürükleyip bırakarak kurulur. Kodda:

  ```c
  Screen("@ui.pause");
  if (ScreenButton("resume")) { ScreenClose("@ui.pause"); }
  ```
- **Hazır ekranlar.** Tek komutla 11 ekran eklenir: ana menü, duraklat, ayarlar (iki sayfa), kayıt/yükle, envanter, eşya, görevler, defter, harita, tuşlar, ölüm ekranı. Ayrı ayrı eklenenler: **ızgara çanta** (sekmeli, resimli) ve **jenerik**. Ayar dosyasında `menu`, `pause`, `map`, `death` ile bağlanır.
- **Sayfalar (sekme).** Öğeye `page=2` yazılınca yalnız o sayfada görünür; düğmenin işi `page:2`, `page:next`, `page:prev`. Açık sayfanın düğmesi seçili çizilir.
- **Bileşen: bir kez çiz, her yerde kullan.** Dosyasında `component true` yazan ekran bir parçadır (düğme, kart, başlık); başka ekran onu `use DEVAM @ui.dugme 40 60 text.text="Devam"` satırıyla koyar. Bileşen değişince kullanan bütün ekranlar değişir; ekranda yalnız farklar yazılır (yazı, resim, eylem, koşul).
- **Koşul.** `show=GAME.anahtar` (öğe yalnız o zaman görünür), `enable=SAVES` (tutmazsa soluk, basılmaz). Editörde listeden seçilir: ne (olay, sayı, eşya, can, stat …), nasıl (açıksa, en az …), kaç; **+ ve ayrıca** ile en çok 4 koşul. Dosyadaki yazımı: `GAME.x`, `!GAME.x`, `HEALTH<30`, `GAME.gun>=2&!GAME.gece`. Aynı koşul satırları animatörün takılı parçalarında ve nişangâhın ikinci hâlinde de vardır.
- **Seçim öğesi** (`choice`): `< Türkçe >` gibi sağ-sol değişen satır; `bind=` yazdığı değer, `options="Kapalı|Az|Tam"`, `values="0|50|100"`. Oyuncunun seçenekleri: `OPTION.shake` (sarsıntı), `OPTION.flash` (parlama), `OPTION.hud` (0 hep, 1 gerektiğinde, 2 gizli), `OPTION.tips` (tuş istemleri), `OPTION.fullscreen`, `OPTION.integer` (tam katla büyütme), `LANGUAGE` (dil).
- **Göstergenin görünüşü** (`gauge`): çizgi, dolu kutu (`look=full`), yan yana simgeler (`look=dots`), saat gibi dolan (`look=clock`), kare kare resim (`look=frames`). `dir=` yön, `notches=` bölme, `pulse=30` azalınca yanıp söner, `ghost=RRGGBB` azalırken iz bırakır, `image=` çerçeve ve `fill_image=` dolu hâlinin resmi, `max=HEALTH.max`.
- **Izgara liste.** `cols=6` listeyi kutucuklara çevirir, `cell=@image.x` kutucuğun resmi, `filter=key|document|weapon...` çantanın bir bölümü. `look=picture` kayıt listesinde ekran görüntüsünü de çizer.
- **Stat ve oynama süresi.** Yazıda ve göstergede `STAT.guc` (şimdiki), `STAT.guc.start` (başlangıçtaki), `STAT.guc.grown` (oyun boyunca kazandığı); `look=strike` eski değerin üstünü el yazısı gibi çizer. `PLAYTIME` bütün oynanışların dakikasıdır: `look=frames` gösterge ona bağlanınca ana menünün mumu oynadıkça kısalır. `{LINE.dialogue.ad}` bir konuşmanın şu an söyleyeceği ilk sözü yazar (akıllı cevaplarla): ölüm ekranında duruma göre değişen cümle.
- **Önce sor.** `confirm="Emin misin?"`: basınca önce onay kutusu çıkar (`yes=`, `no=` düğme yazıları). Kaydetmede yalnız dolu yuvada sorar.
- **Akan yazı** (`roll`): jenerik. `* ` ile başlayan satır başlık; `source=@item.x` bir belgenin sayfalarını akıtır; `speed=`; bitince `action=`.
- **Arka sahne ve açılış.** `backdrop @cinema.menu` ekranın arkasında bir ara sahneyi döndürür (katmanlı canlı ana menü); `enter fade 400` belirerek, `enter rise 300` aşağıdan gelerek açar.
- **Kayıt yuvası** odanın adını, oynama süresini, tarihini, karakterin notunu ve küçük ekran görüntüsünü bilir: satırda `{ROW.room} {ROW.play} {ROW.date} {ROW.time} {ROW.note}`, seçili yuva için `{SLOT.room}` … ve resim öğesinde `image=@SLOT`.
- **Tuşlar ekranı:** `source=keys` listesi oyuncunun bütün tuşlarını gösterir; satıra Enter, sonra yeni tuş. Başka işte kullanılan tuş yer değiştirir; `keys:reset` varsayılana döner.
- **Oyun kolu.** Xbox kolu (XInput) takılınca çalışır; motor kolu tuşlara çevirir, bu yüzden kayıt, geri sarma ve betikteki `KeyPressed`, `ActionDown` aynı kalır. Oyunda sol çubuk yürütür (yavaş itince yavaş yürür), sağ çubuk nişan alır; A kullan, B kaçın, X ve RT saldır, LT koş, LB/RB ilk iki yetenek, Y `i`, BACK `m`, START duraklat. Ekranda A seçer, B geri; konuşmada B hızlı geçer, Y geçmişi açar. Son kullanılan aygıt kolsa `{key use}` gibi istemler kolun düğmesini yazar. Değiştirmek: `pad_x use`, `pad_rb firtina`, `pad_ls none` (iş: `use attack dodge run menu`, yetenek adı, tuş adı) ya da UI/UX → **Oyunun ayarları → Oyun kolu**; `gamepad false` kapatır. Kol çıkarsa oyun duraklar. Titreşim `OPTION.rumble`.
- **Otomatik kayıt.** Ayar `autosave room|quest|both`: odaya girince ya da görev ilerleyince ayrı bir yuvaya kaydeder (kayıt listesinde en üstte). Konuşurken, kovalanırken ve can çok azken bekler.
- **Oyunun arayüz ayarları** (ayar dosyası): `death @ui.death` ve `death_delay 1500` (ölüm ekranı), `open_i @ui.bag` (tuşla açılan ekran, en çok 8), `hud_show always|fight|hidden` ve `hud_calm 4000` (gerektiğinde görünen gösterge), `hurt_flash B02020`, `cursor` / `cursor_ui @image.x`, `cursor_alt @image.x` ve `cursor_alt_when ABILITY.firtina>=100` (nişangâhın yüklü hâli), `ui_sound_move|press|back @sound.x`, `preferences oyunum` (oyuncunun seçimleri bilgisayarında saklanır).
- **HUD.** Oyun sırasında hep görünen ekran: ayar dosyasında `hud @ui.hud`. Girdi almaz, oyunu durdurmaz; modal bir ekran (menü, duraklat) ya da ara sahne açıkken çizilmez. Oda kaydı `hud @ui.x` o odada başka HUD, `hud none` HUD'suz oda. Boss dövüşünde `BOSS.percent`, `BOSS.phase`, `{BOSS.name}`; yetenekte `ABILITY.ad` (hazır olma), `.charges` (hak), `.time` (kalan saniye). Göstergeler oyun değerine bağlanır (`bind=HEALTH`, `GAME.x`, `ITEM.item.x`); yazılarda `{GAME.x}`, `{ITEM.item.x}` değeri yazar.
- **Başarımlar.** `project.mag`: `award ilk_adim GAME.evden_cikti @image.kupa | İlk Adım | Evden ilk kez çık.` Koşul tutunca kendiliğinden kazanılır (`none` yazılırsa yalnız kuralla ya da `Award("ilk_adim")` ile); `hidden` kazanılana kadar gizler. Kazanılan başarım oyuncunun dosyasında durur: yeni oyun ve eski kayıt onu silmez. Bildirimin görünüşü UI/UX → Motorun ekranları → **Başarım bildirimi**. Editörde Veritabanı → **Başarımlar**: ekle, koşulunu seç, resmini ver, hazır **Başarımlar** ekranını kur. Ekranda `{AWARDS}` / `{AWARDS.max}`, listede `source=awards`.
- **Görme kolaylıkları.** Hazır **Ayarlar** ekranının **Erişim** sayfasında oyuncu seçer: ses altyazısı, renk görme düzeltmesi (kırmızı, yeşil ya da mavi zayıf), yüksek karşıtlık ve kullanılabilir şeylere işaret. Kendi ekranında `OPTION.captions`, `OPTION.color`, `OPTION.contrast`, `OPTION.marks`.
- **Yazı tipleri:**
  - TTF, OTF ya da TTC dosyası, ya da resimden üretilen bir piksel fontu eklenir.
  - Projenin varsayılan fontu ve karakter başına font seçilebilir.
  - Eksik harfler yedek fonttan gelir; editör fontun kapsamını denetler.
  - Motorun kendi piksel yazısında Türkçe ve Batı Avrupa harfleri, bütün noktalama işaretleri ve `… £ € ° ← → ↑ ↓ † § ½` vardır.
  - Oyunun genel yazı tipi ve boyu UI/UX rolünde **Oyunun ayarları → Yazı tipi** bölümündedir; bu yazı tipinde olmayan harfler orada yazar.
- **Diller.**
  - Çeviriler `lang/<dil>.tsv` dosyalarında durur; dil `Language` ile değişir.
  - Motorun kendi oyuncu metinleri de (`api/messages.inc`) çevrilir.
  - Japonca ve Çince gibi boşluksuz dillerde satır harf arasından bölünür; nokta, virgül ve kapanış işareti satır başına düşmez. O harfleri taşıyan bir yazı tipi gerekir (yedek font da olur). Sağdan sola yazılan diller (Arapça, İbranice) desteklenmez.
  - Eksik çeviriler raporlanır. Editörde diyalog başka dilde önizlenebilir.
  - Çeviri dosyasının satır sayısında sınır yoktur; tablo oyunun büyüklüğü kadar yer kaplar.
  - **Çevirmene tablo ver…** (Senarist → Çeviri) oyunun bütün yazılarını ve bütün dilleri `lang/tum_metinler.tsv` içinde yan yana yazar; Excel ile açılır.

- **Kodla çizilen ekranlar (kart ve parti oyunları).** Oda kurmadan, yalnız `Game` içinde çizen oyunlar için:
  - `ImageLoad("img/kart.png")` görsel tutamacı verir (`@image.x` de olur); `ImageWidth`, `ImageHeight` boyunu.
  - `DrawImage(görsel, x, y, genişlik, yükseklik)` görseli ölçekleyerek, `DrawImagePart(görsel, sx, sy, sw, sh, x, y, genişlik, yükseklik)` bir parçasını çizer (dokuz parça panel, düğme uçları).
  - `ClickArea(x, y, genişlik, yükseklik)` o adımda alana tıklandıysa true verir; tıklama bir kez sayılır (aynı karede ilk soran alır). Test rolünün botları bu alanlara tıklayarak oyunu oynar.
  - Oyunun bütün durumu tek yapıdaysa `State(&durum, sizeof durum, 1)` onu kayda ve geri sarmaya katar; rastgelelik için `Random`/`RandomSeed` kullan (bot denemesi aynı tohumla aynı oyunu oynar).

  ```c
  static int kart;
  void Start(void) { Project("project.mag"); kart = ImageLoad("img/kart.png"); }
  void Game(void) {
      DrawImage(kart, 40, 40, 200, 300);
      if (ClickArea(40, 40, 200, 300)) { /* karta dokunuldu */ }
  }
  ```

  Odası olmayan proje editörde de çalışır: önizleme oyunun girişini oynatır (C oyununu kendisi derler), görseller ve sesler `project.mag`'e kayıtlıysa rollerin listelerinde görünür.

---

## 13. Hazır oynanış

Tek satırla açılan oynanış parçaları:

| Özellik | Nasıl |
|---|---|
| Kayıt noktası | Oda kaydı `savepoint`. Ayar `save_anywhere` kapalıysa yalnız orada kayıt yapılır. |
| Harita | Gezilen odalar haritada açılır (`RoomVisited`). M tuşuyla açılır. Katlı harita: oda kaydı `map X Y KAT`, harita öğesinde `floors="Bodrum|Zemin|Üst kat"`, düğmelerde `floor:next` / `floor:prev`. İşaret: oda kaydı `mark @image.x X% Y% [bayrak|!bayrak]`. |
| Belge okuyucu | Eşyaya `page` ya da odaya `read` yazılır; motor sayfalı okuyucuyu açar. |
| Eşya birleştirme | Eşyaya `combine` yazılır ya da `Combine` çağrılır. |
| Gizlenme | Oda kaydı `hide`. Gizlenen oyuncuyu düşman görmez ve vuramaz. |
| Kovalama | Oda kaydı `chase`, ya da `Chase(düşman, süre_ms)`. |
| Yoldaş | Yaratığa Davranış ekle → **Yoldaş olsun (kapıdan da gelir)**; şablonda ya da oda satırında `companion=1` (2: çağrılana kadar bekler). Peşinden gelir, kapıdan birlikte geçer, "bekle" denince kaldığı odada durur, uzaktan çağrılır; kayda girer. Kodda `SetCompanion("mike", 1)`, `Companion("mike")`; koşulda `COMPANION.mike`. Kural eylemleri: yanına gelsin, beklesin, ayrılsın. |
| Mini oyunlar | Hazır: kilit, belge, hizalama. `MINI_CUSTOM` ile kendi mini oyununu yazarsın. Bitince `ON_DONE`, `ON_FAIL` ya da `ON_CANCEL` olayı çalışır. |
| Ayarlar | Ayar profilleri (`settings/*.mag`); bir profil `extends` ile başka bir profilden türer. |

Kayıt sırasında mini oyun açıksa, kayıt açılınca mini oyun da geri gelir.

### Yaşayan dünya: bölgeler, koşullu nesneler, aynalar ve öteki yüz

Hepsi editörden kurulur; oda dosyasına ve `project.mag`'e yazılan satırlar aşağıda.

- **Bölge** (zamanla bozulan, tehlikesi artan yer): bir sayısı ve en çok 8 eşiği vardır. Sayı oyuncu o bölgenin odalarındayken dakika başına artar; eşik geçilince **düzey** yükselir, odanın görünüşü ve düşmanları değişir. **Seviye → Veritabanı → Bölgeler → + Yeni bölge** üç hazır düzeyle açar: köşe karartması, gren, karanlık, iri piksel, renk tablosu, ortam sesi, müzik, parçacık; düşman canı, hasarı ve hızı düzey başına yüzde; düzey değişince çalışan olay. Oda, oda panelindeki **Bölge** satırından ya da Dünya'da odaya sağ tık → **Bölgesi** ile bölgeye girer.
  - Dosyada: `region curume rate 2 max 100 levels 25 50 75 health 20 event CurumeArtti` ve `region_level curume 2 vignette 50 grain 35 darkness 25 particles dust`; odada `region curume`. Yazılmayan alan bir alt düzeyinkidir.
  - Kodda: `RegionLevel(REGION_CURUME)`, `RegionRate(REGION_CURUME, 0)` (durdur), `RoomRegion()`; sayının kendisi `GAME.curume`. Ekranda `{REGION.curume}`, göstergede `bind=REGION.curume.percent`.
- **Koşullu nesne:** nesne, yaratık ya da alan panelinde **Şu olunca var**. Koşul tutmuyorsa oyunda yoktur: görünmez, çarpmaz, kullanılmaz. Koşullar öteki yerlerle aynıdır (olay, sayı, eşya, stat, görev, gezilen oda, bölge düzeyi). **Yalnız odaya girince değişsin** açıksa oyuncunun gözü önünde belirmez. Dosyada `when leke REGION.curume>=2 enter`. Kapıda aynı satır kapıyı koşul tutana kadar kapalı tutar (`when=`), karo katmanında bütün katmanı (`layer pas when REGION.curume>=2`). Kuralda **Ortaya çıkar** / **Ortadan kaybet**, kodda `Set(nesne, PRESENT, 0)`.
- **Ayna ve su:** alanı seç → **Bu alan yansıtır**, ya da Ekle listesinden **Ayna (duvarda)** / **Su yansıması**. Ayna, camın kendisi kadar bir alandır: önünde duran camda önü arkası değişmiş görünür. Gecikme verilirse yansıma geç kıpırdar; **Oyuncunun yerine görünen** başka bir animasyon seçilirse camda başkası durur. Bir odada en çok 8.
- **Öteki yüz** (aynanın öbür tarafı): Dünya'da odaya sağ tık → **Öteki yüzünü yarat**. Yeni oda asıl odanın sağı solu ters hâlidir; dosyasında yalnız `mirror_of @room.salon` ve farklar durur. Asıl odada değişen her şey oraya da gelir. Farklar olağan biçimde düzenlenir: karanlığı değiştir, nesneyi sil (dosyaya `without dolap` yazılır), yeni nesne koy. Kapılar öteki yüzler arasında bağlanır. **Yalnız görünüşü** seçilirse yaratıklar, olaylar ve kilitler gelmez.
  - Geçiş: nesneye sağ tık → Davranış ekle → **Öteki yüze geçiş**; ya da kodda `OtherSide()`. Oyuncu aynı yerin karşılığında durur; yeniden çağırınca döner.
  - Karolar aynı dosyadan ters çizilir. Yalnız öteki yüzde değiştirmek için Tilemap'te **Karoları ayır**; odayı büsbütün ayırmak için oda panelinde **Bağımsız odaya çevir**.

### Boss dövüşü: saldırılar, evreler, arena

Düşman şablonunun panelinde **SALDIRILAR** ve **EVRELER**; odadaki yaratığın panelinde **BOSS DÖVÜŞÜ (ARENA)**.

- **Saldırı ekle:** yedi hazır saldırı (savurma, çevreye ya da oyuncunun yerine daire, çizgi, atılma, çağırma ...). Her saldırının hazırlığı (yerde işaret büyür), vurma süresi, sonraki durması (oyuncunun fırsatı), beklemesi, uzaklığı, hasarı, itmesi, klibi ve olayı ayarlanır. Düşman yukarıdan aşağıya bakar: evresi, uzaklığı ve beklemesi uygun olan ilk saldırıyı yapar, sonra bir alttan devam eder. En çok 12 saldırı.
- **Evreler:** can azaldıkça 2–4 evre. Her evrenin hızı, hasarı, saldırı sıklığı; geçişte durma süresi (hasar almaz), klibi, müziği ve olayı vardır. Saldırıda **Hangi evrede** seçilir.
- **Arena:** dövüş başlayınca (oyuncu alana girince ya da boss görünce) kapılar kapanır, dövüş müziği çalar; boss yenilince açılır, odanın müziği döner ve **Yenilince** olayı çalışır.
- Kuralda yaratığın **evre değişince** tetiği vardır; kodda `ON_PHASE` ve `Get(boss, PHASE)`.
- Dosyada (şablon): `phases 66 33`, `phase 2 speed 120 event Kizdi`, `move ezme shape circle phase 2-3 windup 900 radius 140 damage 25`; oda: `arena canavar area meydan music @sound.boss done BossOldu`.
- Varyantta tabandan gelen saldırı `move ezme none` ile kapanır (panelde **bu yaratıkta olmasın**).

---

## 14. Görünüm: ışık, karanlık, parçacık, geçiş, gerilim

| Özellik | Nasıl | Not |
|---|---|---|
| Oyunun iç çözünürlüğü | Ayar `resolution 960x540` (UI ekranında **Oyun: …**) | Oyun bu boyutta çizilir; pencere tam katında açılır (1080p ekranda pencere 1 kat, tam ekran Alt+Enter 2 kat). `upscale integer` (UI ekranında **Büyütme: tam kat**) pikselleri hep keskin tutar. Önizlemenin **Oyun** boyu ve botlar da bu boyutta. Verilmezse 1280×720. |
| Piksel görünümü | `PixelSize` | Düşük iç çözünürlük, tam sayı katlı büyütme |
| Renk | `ColorGrade` (renk LUT'u), `Vignette`, `Grain` | Oranlar yüzde |
| Odaya özel görünüm | Oda kaydı `look` | |
| Karanlık ve ışık | `Darkness(yüzde)`, `Light(...)` | Karanlıkta düşman daha az görür (`Sees`); oyuncunun ışığı geri verir |
| Işık duvardan geçmez | Ayar `light_walls true` | Geçilmez karo ve bölme duvarı ışığı keser, duvarın yüzü aydınlanır, kapı boşluğundan ışık süzülür; alçak engel kesmez. `Sees` de bunu izler: lambanın arkasındaki duvarda saklanan oyuncu karanlıktadır. Yazılım ve D3D11 çizicide aynı |
| Örten nesne saydamlaşır | Ayar `see_through 45` | Oyuncunun önüne geçen büyük nesne %45 görünür kalır |
| Işığın gölgesi | Ayar `cast_shadows 60` (oda panelinde **Işık gölge düşürür % (proje)**) | Karanlık odada ışık, nesnenin ve karakterin çiziminden yere gölge uzatır: ışık yaklaşınca kısalır, uzaklaşınca uzar. En yakın üç ışık sayılır; nesne kendi ışığıyla gölge düşürmez |
| Güneş ya da ay gölgesi | Oda kaydı `sun YÖN BOY [KOYULUK]`: `sun 135 70 35` (oda paneli **Güneş ya da ay gölgesi**) | Aydınlık odada da çalışır; bütün gölgeler aynı yana düşer. Yön 0 sağ, 90 aşağı, 180 sol; boy yüzde. Öteki yüzde ters yana düşer |
| Kabartı (normal harita) | `project.mag`: `relief @image.sutun @image.sutun_kabarti [güç]` (nesne, yaratık, oyuncu panelinde ve animatörde **Kabartı (ışıkta hacim)**) | Karanlık odada ışık çizimin eğimine göre vurur: ışığa bakan yan parlar, öteki yan koyulaşır. Kabartı resmini editör çizimden üretir; başka programda yapılan, aynı boydaki normal harita da bağlanır (kırmızı sağ, yeşil yukarı). Çizim yenilenince üretilmiş kabartı da yenilenir |
| Parçacıklar | `Particles(PARTICLES_RAIN, ...)` | Yağmur, kar, toz, köz, duman, kıvılcım, moloz ve **sis** (`PARTICLES_FOG`: büyük, yumuşak bulutlar; kamerayla değil dünyayla kayar). Durum taşımaz: kayıt ve geri sarma bozulmaz |
| Oda geçişleri | `RoomTransition(TRANSITION_IRIS, ...)` | Kararma, perde, iris, pikselleşme |
| Gerilim ve yönetmen | Bkz. bölüm 10 | |

---

## 15. Zaman: kayıt, geri sarma, dallar

Motor sabit adımla ilerlediği ve bütün durum kayıt bölgelerinde tutulduğu için oyunun geçmişi kesin olarak saklanabilir:

- **Kayıt ve yükleme.** Kayıt yuvaları vardır. Kayıt arka planda yapılır; oyun donmaz. Oyunu güncellediğinde de açılır ([Eski kayıtlar](#eski-kayıtlar)).
- **Zaman şeridi:**
  - Oyunu duraklatıp geri ve ileri gidebilirsin.
  - Kayıtlı bir anı açabilir, "buradan devam" diyebilirsin.
  - Bayrak ve değer değişimleri şeritte işaretlidir.
- **Dallar:**
  - Geçmişte bir noktadan yeni dal açılır; eski gelecek silinmez.
  - Dallar adlandırılır, korunur ve karşılaştırılır (A/B denemesi).
  - Araçlar: `ReplaySeek`, `ReplayBranch`, `ReplaySelect`.
- **Yeniden oynatma.** Bir oturum girdileriyle kaydedilir ve aynen tekrarlanır. Botların bulduğu hatalar böyle yeniden üretilir.
- **Beklentiler.** `Expect(koşul, "mesaj")` oyun sırasında bir kuralı denetler, örneğin `Expect(ItemCount(ITEM_OFFICE_KEY) <= 1, "ANAHTAR EN FAZLA BIR KEZ ALINIR")`. Bozulduğu an zaman şeridinde işaretlenir.

---

### Eski kayıtlar

Oyunu yayınladın, sonra bir diyaloğu düzelttin, eşya ekledin, bir düşmanı zayıflattın. Oyuncunun eski kaydı yine açılır. Kayıt dosyasında iki şey durur: anın tam görüntüsü (oyun değişmediyse birebir aynı kareden devam eder, geri sarma da gelir) ve ilerlemenin **adlarla** yazılmış hâli. Oyunun içeriği ya da motor değiştiyse ikincisi kullanılır:

- **Gelen:** bayraklar ve değerler, eşyalar, görevler ve adımları, bir kez seçilen seçenekler, gezilen odalar, `SetTile` ile değişen hücreler, betiğin global değişkenleri (dizi ve `struct` dahil), `Every`/`After` zamanlayıcıları, oyuncunun yeri, canı, sesi, tuşları, oyunda kazandığı hız ve can artışları, çalan müzik, C oyununun `State` belleği.
- **Yeni sürümden gelen:** ayarların, eşya tanımlarının, betiğin ve odaların yeni hâli. Yeni bir bayrak ya da eşya `Start`'ın verdiği değerle başlar. Yürüme hızını değiştirdiysen eski kayıtta da yeni hız geçerlidir (oyuncu hızı oyunda kazanmadıysa).
- **Baştan başlayan:** oyuncunun bulunduğu oda. Düşmanlar ve nesneler odaya yeni girilmiş gibidir, oda olayı çalışır; oyuncu kaydettiği yerdedir (orası artık doluysa en yakın boş yerde). Açık konuşma ve bekleyen `wait` sürmez, geri sarma geçmişi o andan başlar.
- Kaydın odası yeni sürümde yoksa oyun başlangıç odasından, ilerleme yerinde olarak sürer. Oda olayı hata verirse yükleme olmaz ve o anki oyun bozulmaz.

Kayıtlar kimlikle eşlendiği için yayından sonra bir eşyanın, görevin, bayrağın ya da betik değişkeninin **adını değiştirme**. Betikte eşya kimliğini `int` değişkende saklıyorsan (`int silah = ITEM_KNIFE;`) motor onun bir eşya olduğunu bilemez; bunun yerine bayrak ya da değer kullan.

Motor kodunda kural: oyun durumuna yeni alan yapının **sonuna** eklenir.

### Bir oyun ne kadar büyük olabilir?

| Ne | En çok |
|---|---|
| Diyalog / konuşma düğümü / seçenek | 512 / 8192 / 4096 |
| Karakter / görev | 64 / 128 |
| Bayrak / değer | 512 / 512 |
| Oda (harita ve "gezildi" bilgisi) | 256 |
| Bir odada nesne, alan ve yaratık | 256 |
| Eşya, ses | 4096 (projedeki sayıya göre yer ayrılır) |
| Bir odada ışık / parçacık kaynağı | 64 / 48 |
| Aynı anda çalan ses | 32 |
| Betikte global / fonksiyon / `struct` türü / global dizi ve `struct` | 4096 / 1024 / 64 / 512 |

## 16. Test ve denetim araçları

| Araç | Ne yapar |
|---|---|
| `project_check` | Proje denetimi. Yanlış başvuruları, kırık bağlantıları ve taşan metinleri `HATA/UYARI dosya:satır` biçiminde bildirir. Editörün Sorunlar paneli bunu gösterir. |
| İçerik grafiği | Hangi kapı hangi eşyayla açılıyor, eşya nereden geliyor. Ulaşılamayan oda, alınamayan anahtar ve döngüyü bulur. Eşyanın kaynağı olay kodu (`AddItem`, `Pickup`) ya da odadaki `talk`/`bark` kaydının diyalogudur (`give` etkisi). |
| Anlatı analizi | Ulaşılamayan düğüm, hiç açılmayan seçenek, çift ödül, eksik çeviri. |
| Botlar (`bot_run`) | Binlerce rastgele oyun oynar; çöken, takılan ya da `Expect` bozan oturumu tohumuyla bildirir. `--replay TOHUM` aynısını oynatır. `--sweep` ayar profillerini tarar. Odalar için ısı haritası üretir (`build/bots/heat_<oda>.png`). |
| `bisect` | Bir test hangi değişiklikte bozuldu, ikiye bölerek bulur. Açık, commit edilmemiş değişikliğini de hesaba katar. |
| Görsel regresyon | Ekran görüntüleri altın görüntülerle karşılaştırılır (`tests/golden`). Bilinçli değişiklikte `MAG_GOLDEN_UPDATE=1`. |
| Belirlenimcilik testi | Aynı oyun aynı girdiyle her makinede aynı durum özetini üretir. |
| Ölçüm | Editörün Ölçüm paneli adım, kare, sanal makine, yükleme ve bellek sürelerini gösterir. |
| Oyuncu test kaydı | Test ekranında **Oyuncu kaydı** açılınca (ayar dosyasında `playtest true`) oyun, oynayan kişinin yolculuğunu `<oyun klasörü>\playtest\<tarih>.magtest` dosyasına yazar: odaya girişte ve saniyede bir konum, ölüm, aynı odada 120 sn kalma (takılma), oyunu kapattığı yer. Yalnız gerçek oyun penceresi yazar (editör önizlemesi ve botlar yazmaz); geri sarma sırasında yazılmaz. |
| Paket denemesi | `oyun.exe --smoke 180` oyunu 180 kare oynatıp kapatır; hata kanalı boşsa çıkış kodu 0, değilse 1 ve yanındaki `smoke.txt` nedenini yazar. CI her push'ta paketi kaynak klasörü olmadan böyle dener. |
| Çökme raporu | Oyun beklenmedik şekilde kapanırsa oyun klasöründe `crash\<tarih>` oluşur: hatanın türü, kodda hangi fonksiyon ve satır, hangi oda, oyuncunun yeri, son hata iletisi ve bellek dökümü. Klasördeki `.magtest` dosyası Test ekranına bırakılınca çökmenin yeri odada mor × ile görünür. |
| Kaldığı yerden devam | Oyun sakin anlarda (kovalama, ara sahne, konuşma yokken) 30 saniyede bir ilerlemeyi ayrı bir dosyaya yazar. Oyun ya da bilgisayar birden kapanırsa sonraki açılışta "kaldığın yerden devam?" sorulur. Düzgün çıkışta dosya silinir; kayıt noktası kurallarını bozmaz. |

---

## 17. Editör

`.\editor.bat` ile açılır. Editör motorun kendisiyle çalışır: önizlemede gördüğün oyun, dışa verilen oyunun aynısıdır.

### Başlangıç ekranı ve roller

Editör en son çalıştığın projeyle açılır. Başlangıç ekranından başka proje seçebilirsin (aç, yeni, son projeler); sonra bir rol kartına tıklarsın. Motorun kendi demosunu (`data/`) açarsan editör onun yerine `games/demo` kopyasını açar: demoda istediğini değiştirebilirsin, motorun testleri bozulmaz. Her rolün ekranı yalnız kendi işini gösterir:

| Rol | İşi |
|---|---|
| Seviye Tasarımcısı | Odalar, nesneler, kapılar, alanlar, şablonlar, ışık ve kamera |
| Animatör | Sprite sayfası, Aseprite, kare dizisi, 3B manken (.glb), denetim |
| Senarist | Diyalog grafiği, görevler, karakterler, belgeler, lore, çeviri, film şeridi |
| Sinematik | Ara sahneler: katmanlar, kamera, alt yazı, ses, seçim; zaman çizelgesi |
| Ses | Müzik, efekt, katmanlar, gerilim |
| UI/UX | Ekranlar, HUD, hazır ekranlar, yazı tipleri, diller |
| Yazılımcı | Oyun kodu, hata ayıklama, API, olay şablonları, nesnelerin olayları, Visual Studio |
| Test | Botlar, bulgular, gerileme testleri, ısı haritaları |

**Üst çubuk** (soldan sağa; pencere daralınca düğmelerin yalnız simgesi kalır):

| Düğme | Ne yapar |
|---|---|
| **M** işareti | Başlangıç ekranı |
| Proje adı | Proje menüsü: projenin özeti, klasörünü aç, yedekler, paketle, başka proje aç, yeni proje, son projeler |
| Rol düğmesi | Rol listesi; uygulamayı kapatmadan rol değiştirirsin |
| Arama (Ctrl+P) | Her şeyde arar: içerik, rol, komut. Bulunan içerik kendi rolünde açılır |
| Notlar | Bulunduğun yerin notları (yanındaki sayı) |
| ⚠ ve sayı | Projenin sorunları; tıklayınca liste açılır |
| Zil | Bildirimler: önizleme durdu, betik hatası, bot bulgusu, paketleme sonucu. Sayı okunmamış olanlar |
| Geri al / yinele | Ctrl+Z / Ctrl+Y; oda, içerik ve dosya değişiklikleri tek sıradadır |
| Kaydet | **Kaydedildi** ya da **Kaydet •** (kaydedilmemiş iş var). Ctrl+S her ekranda açık olan her şeyi kaydeder |
| **Oyna** ve yanındaki ok | F5 oyunu baştan tam ekranda oynatır. Okta: bu odadan (Shift+F5), kendi penceresinde, önizlemeyi tam ekran yap (F11) |
| **⋯** | Klasik görünüm, başlangıç, oyunu paketle, yedekler, hata raporları, önizlemenin yeri, yazıyı büyüt/küçült (varsayılan %130; saklanır), panelleri varsayılana döndür, kısayollar |

- **Sorunlar:** bir soruna tıkla, editör o yere gider: odada o satırın nesnesini, diyalogda düğümü, betikte satırı seçer. Alttaki şerit de aynı listeyi açar.
- **Okunamayan dosya:** bir odanın, diyaloğun, ekranın, animasyonun ya da sahnenin dosyası bozuksa ekranda **Bu dosya okunamıyor** kartı çıkar: nedeni yazar, **Dosyayı aç** hatalı satırda açar, **Yedekten geri getir** projenin yedeklerini açar. Öteki dosyalar açılmaya devam eder.
- **Kapanan bölümler:** sağ panellerde bir bölümün başlığına tıkla, bölüm kapanır; tekrar tıkla, açılır. Rol başına saklanır.

Rol ekranının düzeni:

| Bölge | Ne var |
|---|---|
| Sol | Varlıklar: türe göre gruplu (Odalar, Görseller ...), yazdığın adla (oda başlığı, eşyanın, karakterin ve ara sahnenin adı); üstünde arama kutusu (Ctrl+F), teker kaydırır. Çift tık kendi ekranında açar; sağ tıkta yeniden adlandır, çoğalt, sil ve **Nerede kullanılıyor…** (kullanan her satır; tıklayınca oraya gider) |
| Orta | Çalışma alanı |
| Sağ | Canlı önizleme. **⋯** menüsünden sola, alta ya da ayrı pencereye taşınır; **⧉** ayrı pencere, **⛶**/F11 tam ekran, ölçek seçicisi Sığdır / Tam kat / 1:1. |
| Alt | Sorunlar (çoğu rolde ince durum şeridi: "Sorun yok" ya da sorun sayısı) |

Panel ölçüleri rol başına kaydedilir (**⋯ → Panelleri varsayılana döndür** geri alır).

**Her ekranda aynı olan kısayollar** (F1 bulunduğun rolün tam listesini açar):

| Tuş | İş |
|---|---|
| Ctrl+S | Her şeyi kaydet |
| Ctrl+Z / Ctrl+Y | Geri al / yinele |
| Ctrl+P | Her şeyi ara: oda, diyalog, komut |
| Ctrl+F | Bulunduğun ekranda ara |
| F5 / Shift+F5 | Oyunu baştan / bu odadan oyna |
| F11 | Önizlemeyi tam ekran yap ya da kapat |
| F1 | Kısayollar |
| F2, Ctrl+D, Delete | Yeniden adlandır, çoğalt, sil |
| Esc | Seçimi bırak, açık listeyi ya da pencereyi kapat |
| Açık listede yaz | Listeyi süz (Türkçe harf ve büyük/küçük fark etmez); oklar gezer, Enter seçer |
| Sağ tık | Üstündeki şeyle yapılabilecekler |
| Orta tuş ya da sağ sürükle, tekerlek | Tuvali kaydır, yakınlaştır |

**Önizlemenin düğmeleri:** duraklat, bir adım ilerlet, geri sar, baştan başlat ve göz simgesi. Gözde **oyunun hızı** (%25 – %400) ve **görünüm** vardır: geçilmez yerler, alan ve tetikler, düşmanların görüşü, nesne adları. Bunlar yalnız önizlemeye çizilir, oyunu değiştirmez.

Bütün rollerin kendi ekranı var. **⋯ → Klasik görünüm** eski araçları açar (hiçbir özellik kaybolmadı); bir içeriğe çift tıklarsan klasik görünümde açılır, klasik görünümün üstündeki **Roller** düğmesi yeni ekrana döner.

### Rol rehberleri: ilk 15 dakika

Her rol kendi ekranında baştan sona iş görür. Aşağıdakiler yeni bir projede ilk adımlardır; ayrıntılar rolün bölümünde.

- **Seviye Tasarımcısı:** odayı seç, **Nesneler**de görseli tuvale sürükle, **Ekle**den kapı ve alan koy; nesneye sağ tıkla → davranış ekle (saklanma, ışık, devriye ...). **Olaylar**da "sandık · kullanılınca → eşya ver" gibi kuralı kod yazmadan kur. **Veritabanı**nda eşya ve şablonları tabloda düzenle. **Buradan oyna** ile o noktadan dene.
- **Animatör:** Aseprite dosyasını, kare sayfasını ya da yön resimlerini ekrana bırak, kartta türünü onayla; kliplerin durumunu seç (Bekle, Yürü, Saldır …), **Oyuncunun animasyonu yap**, önizlemede oynat.
- **Senarist:** **Bölümler**de hikâyenin sahnelerini kart kart diz, karttan konuşmayı **+ Yeni kur** ile aç; tuvalde çift tıkla satır yaz, Tab ile sonrakini ekle, seçeneklere koşul ve etki ver; **Senaryo** görünümünde düz metin olarak yaz; **▶ Buradan oynat** ile önizlemede dene. Görev, karakter, lore ve çeviri üstteki bölümlerde.
- **Sinematik:** şablon seç (**Açılış**, **Oda sahnesi** ...); görselini tuvale bırak, sürükleyip yerine koy; zaman çizelgesinde başka bir ana geç, katmanı yeniden sürükle: arası kendiliğinden hareket eder. **+ İşaret** ile alt yazı ve ses koy; **Oyunda izle** ile dene.
- **Ses:** sesleri bırak, ▶ ile dinle; odayı seçip müzik, ortam sesi, gerilim katmanı ve konumlu ses (haritada sürükle) ver; efektlere çeşitleme, müziğe tempo.
- **UI/UX:** **Hazır ekranlar** (ana menü, duraklat ...) ve **Hazır HUD** tek tık; ekranı seç, öğeye tıkla, sürükle, köşeden boyutla, sağda yazı, eylem ve değer bağla; taşma uyarısını izle.
- **Yazılımcı:** **Nesneler**den bir nesnenin olayına git ya da olayı yoksa ekle; kodu yaz, Ctrl+S; satır numarasına tıklayıp kesme noktası koy, önizlemede durunca değerlere bak; **Visual Studio'da aç**.
- **Test:** oyuna `Expect` kuralları yazdır; **Botları başlat**; bulguyu **Önizlemede aç**, düzeltilince **+ Teste ekle** ile gerileme testi yap; ısı haritasında hiç gidilmeyen yerlere bak.

### UI/UX

UI/UX rolü oyunun ekranlarını kurar; önizleme seçili ekranı oyunun içinde açar.

- **Bütün ekranlar:** hiçbir ekran açık değilken (ya da listede **Bütün ekranlar**) oyunun her ekranı küçük resimle görünür. **Oyunun ekranları:** ana menü, duraklatma, ayarlar, kaydet/yükle, envanter, eşya inceleme, görevler, harita, HUD, ölüm ekranı, tuşlar, ızgara çanta, jenerik; projede yoksa hazır şablonu soluk görünür, tıklayınca önizlenir, **Projeye ekle ve oyunda kullan** ekler ve yerine bağlar (ana menü `menu`, duraklatma `pause`, harita `map`, HUD `hud` ayarı). **Projenin diğer ekranları:** kodla açılanlar.
- **Oyunun ayarları** (listenin üstünde): tek bir ekranın değil bütün oyunun arayüzü. Ölüm ekranı ve bekleme süresi (**Hazır ölüm ekranını ekle**), **+ Tuşla açılan ekran**, göstergelerin ne zaman göründüğü, hasarda kenar parlaması, oyunda ve ekranlarda imleç, nişangâhın koşula bağlı ikinci hâli, seçim / basma / geri sesleri (seçince çalar), oyuncunun seçeneklerinin saklanacağı ad.
- **Sayfalı ekran:** tuvalin üstünde sayfa numaraları; tıklayınca o sayfa görünür, **+** yeni sayfa açar, eklenen öğe görünen sayfaya girer. Sekme düğmesi: **Basınca** → **Sayfa aç: 2**. Öğenin sayfası **Görünme: sayfa, koşul, ipucu** bölümünde.
- **Öğeler sekmesi:** ekran açıkken listenin yanında **Öğeler**: ekranın bütün öğeleri iç içe ağaç olarak. Sürükle: sırasını değiştir ya da başka panelin içine koy (yeri aynı kalır); göz yalnız editörde gizler, kilit tuvalde seçilmesini kapatır. Listede alttaki öndedir.
- **Birden çok öğe:** boş yerden çerçeve çiz ya da Shift+tık; Ctrl+A hepsi. Birlikte taşınır, silinir, kopyalanır; sağda **Hizala**, **Yatay / Dikey aralıkları eşitle**, hepsinin yazı ve zemin rengi, sayfası, ne zaman göründüğü. Sürüklerken öteki öğelerin kenarına ve ortasına yapışır (Alt kapatır).
- **Grup:** **Ctrl+G** seçilenleri görünmez bir panele koyar: birlikte taşınır ve birlikte gizlenir; içine çift tıkla girilir, **Ctrl+Shift+G** çözer. **Ctrl+C / Ctrl+V** başka ekrana da yapıştırır.
- **Bileşen:** seçilenlere sağ tık → **Bileşen yap**; listede **Bileşenler** altında durur (adı F2). Başka ekranda sağ tık → **Bileşen ekle**. Ekrandaki kopyada yazı, resim ve eylem değişir (● farklı olan; **Bileşendeki hâline döndür**), yeri ve boyu bileşendedir (**Bileşeni aç**). **Bileşenden ayır** bağımsız öğelere çevirir. Kullanılan bileşen silinmek istenirse kullanan ekranlar sorulur.
- **Gezinme:** ekranın panelinde **Tuvalde göster** Tab sırasını sayıyla, ok tuşlarıyla gidilen yeri çizgiyle gösterir; klavyeyle ulaşılamayan düğme ve üst üste binen düğmeler yazılır, **Tab sırasını yerleşime göre düzelt** onarır. Aynı denetim Sorunlar'da da çıkar.
- **Hazır HUD parçası Karakter kartı:** adı ve statları başlangıç değeri üstü çizili, yanında yenisiyle gösterir.
- **Görünme bölümü:** **Şu olunca görünür**, **Şu olunca basılır** (listeden seç ya da yaz), **İpucu** (öğe seçiliyken ekrandaki `{TIP}` yazısında çıkar; yoksa **İpucunu gösteren yazı ekle**).
- **Seçim öğesi:** **Neyi değiştirir** listesinden seç (dil, sarsıntı, parlama, göstergeler, tuş istemleri, tam ekran, tam katla büyütme, yazı hızı, zorluk): yazıları ve karşılıkları birlikte gelir. Seçenek satırında solda oyuncunun gördüğü yazı, sağda karşılığı; yazıyı boşaltmak seçeneği siler, **+ Seçenek ekle**.
- **Gösterge öğesi:** **Biçim**, yön, bölme ya da simge sayısı, çerçeve ve dolu resmi, azalınca yanıp sönme, iz, en çok değeri bir değerden (`HEALTH.max`).
- **Liste öğesinde Dizilişi:** satırlar, zeminsiz, resimli, ızgara (sütun, hücre resmi); **Yalnız şunlar** çantanın bir bölümü.
- **Düğmede Önce sor** (onay sorusu ve iki düğmenin yazısı) ve **Seçili hâlinin resmi** (seçiliyken çizilen resim, yanındaki işaret). Onay kutusunun yeri ve renkleri: Motorun çizdikleri → **Onay kutusu**.
- **Ekranın kendisi:** **Oyunda açan tuş** (kod gerekmez), **Açılışı** (belirerek / aşağıdan gelerek ve süresi), **Arkada oynayan sahne**.
- **Motorun kendi çizdiği pencereler:** konuşma kutusu, kısa konuşma (Say), oda başlığı, ipucu satırı, "E: incele" yazısı, can/silah göstergesi, belge okuyucu, motorun envanteri, mini oyunlar, saklanma yazısı, kaçış yazısı, konuşma balonu, boss ve yenilgi yazısı. Birine tıklayınca ortada oyundaki gibi örneği, sağda ayarları: **Oyunda görünür**, **X / Y / Genişlik / Yükseklik** (**Yeri ve boyu varsayılana döndür**), kutu, çerçeve, yazı ve vurgu rengi (● = sen değiştirdin; **Renkleri varsayılana döndür**), kutu resmi (dokuz dilim); konuşma kutusunda ayrıca kutu resmi, ad etiketi ve küçük/büyük portre. Pencereyi örnekte sürükleyerek taşı, sağ alt köşesinden boyutlandır (Esc vazgeçer, Ctrl+Z geri alır). Can ve silah paneli de bir penceredir (`window_combat`) ve parça parça düzenlenir: **Can** (görünür, yazı, yazı rengi, çubuk rengi), **Dayanıklılık** (aynıları), **Silah adı** (görünür, her silahın yazısı, renk), **Yer ve boy** (**Boy (kat)** 1–4: yazılar ve çubuklar birlikte büyür), **Kutu** (kutu, çerçeve, çubuk zemini, resim). Örnekte yazıya tıklayınca sağdaki alanı seçilir, hemen yazarsın. Dosyada: `window_combat off=stamina size=2 healthbar=C0392B stamina=7FB3D5 staminabar=2E86C1 weapon=F4D03F barbg=1A1A1A border=C9A35B` (`text=` can yazısının, diğer pencerelerde `accent=` vurgunun rengi). Konuşma, Say ve incele pencerelerinin motor yazıları da kendi panellerinde. Ayar dosyasına `window_<ad>` satırı yazılır (`window_title y=300 color=203040`, `window_hint hide`; ad: talk, say, title, hint, inspect, reader, combat, inventory, mini, hidden, chase, bark, boss; eksi x/y sağdan/alttan, 0 ya da eksi genişlik/yükseklik ekran boyundan o kadar az). Önizleme yeni görünüşle sürer.
- **Kayıt bildirimi:** oyun kaydedilirken, kaydedilince ve bir kayıt açılamayınca sol altta kısa süre çıkan yazı; yeri, rengi ve yazıları listede **Kayıt bildirimi** satırından değişir (ayar `window_save`).
- **Pencerenin hâlleri:** birden çok hâli olan pencerede **Örnekte görünen** listesi hangi hâli düzenlediğini seçer: konuşma (seçenekler / "neden kilitli" sayfası), envanter (dolu / boş çanta), mini oyun (kilit açma / belge karşılaştırma / parça hizalama), kaçış (süresiz / süreli), boss (aşama / yenilgi). Yazıları ve örnek ona göre değişir; bir yazıya tıklayınca örnek o yazının göründüğü hâle geçer. Konuşmada seçili, diğer ve kilitli seçeneğin rengi; envanterde eşya kutusu ve seçili çerçeve; belgede arka plan ayrı ayrı değişir (`window_talk select=22343C choice=C5CED3 chosen=F2E6C8 locked=6E7E84`, `window_reader dim=6B5A44 shade=0C0F12`, `window_inventory slot=171E25`). Saklanma ve kaçış yazısında **Yazı boyu (kat)** 1–4; balonda yalnız **En çok genişlik** (yeri hep konuşanın üstü). Konuşma, envanter ve mini oyun gizlenmez: açıkken oyunu durdururlar.
- **Liste öğesi:** **Liste** (çantadaki eşyalar, görevler, kayıt yuvaları, kendi satırların), **Her satırda yazan** (`row="{ROW.title} - {ROW.status}"`; **+ Satıra ekle** parçaları gösterir: eşyada `{ROW.name}` `{ROW.count}`, görevde `{ROW.title}` `{ROW.status}` `{ROW.step}`, yuvada `{ROW.slot}` `{ROW.date}` `{ROW.time}`), **Liste boşken yazan** (`empty="Defterim boş"`; vermezsen "ÇANTAN BOŞ" / "HENÜZ GÖREV YOK"), satır sayısı, yazı hizası, boyu, tipi. İkisi de çeviri tablosuna girer (`ui.quests/log/empty`, `ui.quests/log/row`). Kayıt listesi yükleme düğmesiyle açılmışsa boş yuvalar soluk durur ve seçilmez. Tuval listeyi örnek eşya ve görevlerle doldurur; **Tuvalde boş hâlini göster** ve **Tuvalde seçili hâlini göster** oyunu değiştirmeden öteki hâlleri gösterir.
- **Öğenin renkleri:** türüne göre çizilen her parça: yazı, zemin, kenar ya da soldaki çizgi, çubuğun dolu ve boş kısmı, açık / kapalı ışığı, seçiliyken zemin (`fill=`, `border=`, `track=`, `on=`, `off=`, `select=`); ● senin verdiğin renktir, **Renkleri temaya döndür** hepsini siler. Ekranın panelinde aynı renklerin bütün ekran için olanı: **Düğme zemini**, **Kenar ve çubuk zemini**, **Seçili öğe** (`theme ... button= border= select=`). Panelin görünüşü çizgili / düz / görünmez (`look=flat`, `look=hidden`) ya da kutu resmi; düğme resmi **Resim düğmenin boyuna uzar** ile çerçeve gibi uzar (`look=frame`).
- **Değer ekle:** yazı alanının altındaki liste yazının sonuna oyundaki bir değeri koyar: görevin adı / durumu / adımı, seçili eşya, bildirim, can, ses, projenin değer ve bayrakları, bir eşyanın adedi. **Motorun burada yazdıkları** bölümü o öğede motorun yazdığı sözcükleri verir (görevde "sürüyor / tamamlandı", kayıtta yuva adı).
- **Notlar:** her rolde üst çubukta arama kutusunun yanında **Notlar** (yanındaki sayı bulunduğun yerin notları). Panel: yaz, **Enter** (ya da **Ekle**); sekmeler **Burası** (açık ekran, motor penceresi, nesne ya da rol), **Tümü** (bütün notlar, yeriyle), **Benim**. Not yazanın adı ve tarihiyle görünür (ad panelin altındaki **Adın** alanında, ilk açılışta Windows kullanıcı adı); yalnız kendi notunu silebilirsin. Ekranların panelindeki **Notlar (N): göster, ekle** satırı da paneli açar. Notlar proje klasöründe `data/notes.mag`'dedir, git ile ekibe gider.
- **Yakınlaştırma:** bütün tuvallerde (UI, motor penceresi örneği, animatör sahnesi, ses haritası, canlı önizleme) tekerlek imlecin altındaki noktayı yerinde tutarak yakınlaştırır, orta tuşla sürükleme kaydırır; sağ alttaki **%N · Sığdır** geri döndürür.
- **Sol liste sağ tık:** ekranda aç, projeye ekle (ve oyunda kullan), oyunda kullan / kullanma, HUD yap / kaldır, yeniden adlandır (F2), çoğalt (Ctrl+D), sil (Delete); motor penceresinde gizle / göster / varsayılana döndür, rolüne git.
- **Renk seçici:** renk alanında kutuya ya da oka tıkla: doygunluk/parlaklık alanı ve renk tonu şeridi (sürükle), 24 hazır renk, son kullanılanlar, eski/yeni renk ve `#RRGGBB`. Esc ya da eski renge tıklamak geri alır.
- **Yazı tipi:** ekranın panelinde **Yazı tipi** listesi: projedeki fontlar, **(oyunun)**, altı hazır font (Press Start 2P, VT323, Silkscreen, Pixelify Sans, IM Fell English, Cinzel; OFL lisanslı, seçince projenin `fonts/` klasörüne lisans metniyle kopyalanır) ve **Dosyadan yükle…** (.ttf, .otf ya da resimden font .png). Fontta olmayan Türkçe harfler durum satırında yazılır (yedek fonttan çizilir).
- **Şablondan düzenleme:** projede olmayan hazır ekranın önizlemesinde bir öğeye (ör. "Adet: …" yazısı) çift tıkla: ekran projeye eklenir, o öğe seçili açılır; yazısını sağda değiştir.
- **Harita öğesi:** seçiliyken **Haritanın parçaları**: bulunulan / gezilen / bilinen ama gezilmemiş oda kutusunun rengi, bağlantı çizgisi rengi, gezilmemiş odada yazan (varsayılan `?`), kutu boyu (hücrenin yüzdesi); **Haritayı varsayılana döndür**. Ekran dosyasında `map ... here=RRGGBB room=RRGGBB unknown=RRGGBB line=RRGGBB box=50 text="?"`. Oda adları odanın başlığıdır (Seviye).
- **Önizlemede sağ tık:** oyun önizlemede çalışırken imleci bir arayüz kutusunun (ekran öğesi, konuşma kutusu, ipucu, oda başlığı, "E: incele", belge okuyucu, can/silah göstergesi, envanter, mini oyun, saklanma ya da kaçış yazısı, balon) üstüne getir: adı imlecin yanında görünür; sağ tıkla UI rolünde o ekran öğesi seçili açılır ya da o motor penceresinin ayarları gelir. Motorun yazısının tam üstündeysen o yazının alanı seçili gelir.
- **Yazı alanları (UI rolünün panelleri):** yazdığın yarım saniye içinde kendiliğinden kaydolur, Enter gerekmez; **Tab** / **Shift+Tab** alandan alana geçer (panel kendiliğinden kayar), **Ctrl+Z** son değişikliği geri alır, **Esc** kaydedilmemiş yazıyı bırakır. Kaydedilemeyen yazının çerçevesi kırmızı olur, nedeni üstte yazar (ör. `%d` silinmiş). İmleç, Home/End, Ctrl+A/C/X/V her rolün yazı alanında çalışır; başka yere tıklamak yazılanı her zaman kaydeder.
- **İki can görünüyorsa:** hem HUD ekranında cana bağlı bir gösterge (`bind=HEALTH`) hem motorun can/silah paneli canı gösterir; UI rolü bunu panelde yazar. Listede **Can ve silah göstergesi** → **Can** bölümünde **Görünür**'ü ya da panelin tamamı için **Oyunda görünür**'ü kapat.
- **Motorun yazıları:** listenin üstünde. Motorun oyuncuya yazdığı her şey (ör. envanterdeki `ADET / %d`, "E / BOŞLUK: devam") kimliğiyle; yazınca kaydolur. Bir satırın üstünde durunca oyunda nerede çıktığı, `%d`/`%s`'in üstünde durunca o işaretin ne yazdığı (ör. "oyuncunun şimdiki canı") ve oyundaki örneği görünür. Ayar dosyasına `text KIMLIK metin` yazılır (`text INV_AMOUNT Adet: %d`); boş bırakmak motorun yazısına döndürür. `%d`, `%s` yer tutucuları aynı sırada kalmalı, `#` olamaz (motor ve editör reddeder). Dil seçiliyse o dilin `engine/KIMLIK` çevirisi önce gelir.
- **Ekranlar (sol):** aynı gruplar liste olarak. Ad yazıp **+ Yeni ekran**; **Hazır ekranların hepsi** eksik şablonları ekler ve bağlar; **Hazır HUD** can çubuğu ve ipucuyla `ui.hud` ekler ve HUD yapar. Ekranın panelinde **Oyundaki yeri** (kodla açılır / ana menü / duraklatma / harita / HUD / ölüm ekranı) ayarı yazar.
- **Oyunun çözünürlüğü:** üst şeritte **Oyun: 1280 × 720 / 960 × 540 / 640 × 360 / 1920 × 1080 / 480 × 270** oyunun iç çözünürlüğünü (ayar `resolution`), **Büyütme: sığdır / tam kat** pencereye büyütmeyi (ayar `upscale`) yazar. Tuval de oyunun boyuna geçer.
- **Tuval (orta):** ekran seçilen çözünürlükte (üstte: 1280 × 720, 1920 × 1080 ...) motorun kendi çizimiyle. Öğeye tıkla: seç; sürükle: taşı; sağ alttaki kare: boyutla (bırakınca yazılır, 4 piksel adım). **Delete** siler, **Ctrl+D** çoğaltır, oklar 4 (Shift ile 16) kaydırır.
- **Özellikler (sağ):** öğe seçili değilken ekranın kendisi: tasarım ölçüsü, oyunu durdurur (modal), P ile kapanır, **oyun sırasında hep görünür (HUD)**, tema renkleri, yazı tipi; **+ Öğe** (panel, metin, görsel, düğme, aç/kapa, kaydırıcı, liste, gösterge, harita, seçim, akan yazı) ve **+ HUD öğesi** (can çubuğu, can simgeleri, dayanıklılık, boss can çubuğu, yetenek, eşya sayacı, oyun değeri, mini harita, simge, ipucu); bu çözünürlükte ve çeviri %30 uzarsa taşan yazılar. Öğe seçiliyken: ad, konum ve ölçü, bağlı köşe, hizala (sol/orta/sağ/üst/orta/alt), yazı, yazı hizası ve boyu, **Basınca** (kapat, geri, ekran aç, olay, kaydet/yükle ...), **Değer** (can, ses düzeyi, oyun değeri, eşya sayısı), görsel, görünmez düğme, liste türü ve satır, renkler, içinde olduğu panel, Tab sırası; çoğalt, sil.

### Boyalı çizim

Proje piksel sanatı değil de elle boyanmış resimlerle yapılıyorsa ayar dosyasına `art painted` yazılır (seviye ekranında oda panelinde ya da animatörün ilk adımında **Boyalı çizim (proje)** düğmesi aynı işi yapar). Varsayılan `art pixel`.

- Ölçeklenen ve dönen görseller yumuşak çizilir: küçültmede alan ortalaması, büyütmede iki doğrusal süzme. Saydam kenarda koyu hale çıkmaz.
- D3D11'de görseller mipmap'li dokuyla çizilir; oyun alanı pencereye yumuşak büyütülür. Tilemap karoları ve yazılar keskin kalır.
- Editör projenin ayarını açılışta okur; önizleme, tuval ve kartlar da yumuşak çizer.

### Boyalı varlıklar: katmanlı sahne, kırpma, kapı görseli

Boyalı oyunlarda bir sahne çoğu zaman aynı büyüklükte birkaç katman resmidir (zemin, duvar, masa, dolap…). Seviye ekranının **Görseller** sekmesinde:

- **+ Katmanlı sahne…**: katman dosyalarını birlikte seç (ya da hepsini birden tuvale bırak). Tuval odaya sığacak kadar küçültülür, her katman kendi yerinde nesne olur. Tuvalin üçte birinden büyük katmanlar arka plandır: arkada çizilir, çarpışmaz. Diğerlerinin kutusu çiziminin tabanındadır (oyuncu masanın önünden geçer, içinden geçemez). Tepeden başlayan bir duvar katmanı varsa odanın üst duvarı onun tabanına oturur. Ctrl+Z geri alır.
- Tek PNG bırakıldığında boş kenarları kırpılır (çizim tuvalin büyük kısmını kaplamıyorsa).
- Seçili görselde **Kırp** boş kenarları atar (yerleşmiş nesneler kaymaz); **Parçalara ayır** aynı resimdeki ayrı çizimleri (ör. dört yatak) okuma sırasıyla ayrı görsellere ayırır: `yataklar_1`, `yataklar_2`… Boyası birbirine taşmış iki eşya da aradaki boşluktan ayrılır; uzaktaki küçük kırıntılar parça olmaz.
- **Dosyayı küçült:** büyük boyalı resmin dosyası **Yeni boy** kadar piksele küçültülür (oyunda görüneceği boy); boş kenarlar da gider, Ctrl+Z geri alır. Bir karakterin ya da karo setinin sayfası olan görselde **Kırp** ve bu düğme çıkmaz: boyu değişirse kareleri bozulur. Motorun sınırı 2048 × 2048'dir; daha büyük resim içeri alınırken kendiliğinden küçülür.
- Oyuncu ölçeği 2 iken (`player_scale 2`) görselin bir pikseli ekranda bir pikseldir: boyalı resimler en keskin bu ayarda görünür.
- Türkçe dosya adları temiz kimlik olur (`Duvar çıkış.png` → `@image.duvar_cikis`).
- Kapının görseli: kapı panelinde **Görsel** (kayıtta `image @image.x`). Yan kapı görseli kapı boyunca, üst ve alt kapıda kapının içine sığacak biçimde, tabanı hizalı çizilir.

### Seviye Tasarımcısı: oda ve tilemap boyama

Seviye Tasarımcısı ekranının çalışma alanı odayı ve tilemap'i gösterir.

**Kurulum.** Odada tilemap yoksa ekran iki yol sunar:

1. **Var olan tileset:** listeden seç, **Bu tileset ile tilemap kur**.
2. **Görselden yeni tileset:** görseli seç (ya da **İçeri al…**). Görsel hücre çizgileriyle görünür; hücre boyu (8, 16, 24, 32, 48, 64) görselden tahmin edilir ve ★ ile işaretlenir. Çizgiler karoların sınırına oturmuyorsa başka boy seç. Özel boy ve oyundaki boy **Ayrıntılar**'dadır. **Uygula** tileset'i ve tilemap'i birlikte kurar.

Tilemap oda ölçüsünde kurulur; hazır katmanlar `zemin` ve geçilmez `duvar`; odaya `tiles` kaydı eklenir.

**Ekran düzeni:**

- **Solda tuval.** Hücreler, ızgara ve odanın nesneleri ana hatlarıyla görünür.
  - Sağ tıkla sürükleyerek kaydırılır.
  - Tekerlekle imlecin altındaki nokta yerinde kalarak yakınlaştırılır.
- **Sağda katmanlar ve palet (hep açık).**
  - **Katmanlar:** her satırda göz (yalnız düzenlerken gizler, oyunu etkilemez), kilit (o katmana boyanmaz), **Geçiş** (Yürünür, Duvar, Alçak engel, Çukur), **Üstte** (oyuncunun önünde çizilir), sil. Uzun liste tekerlekle kayar. Seçili katmanın adı ve **Oyunda gizli** (oyunda çizilmez) altta.
  - **Palet:** **− + Sığdır** ya da tekerlekle yakınlaşır, sağ tıkla kayar. Bir hücreye tıklamak onu seçer; sürükleyerek bölge seçilirse desen (damga) fırçası olur. Seçili karo büyük görünür; altında **son kullanılan** karolar.
  - **Karonun zemini:** **Geçiş** (Yürünür, Duvar, Alçak engel, Çukur), **Malzeme** (Taş, Ahşap, Halı, Çim, Metal, Toprak, Fayans, Su), malzemenin **Adım sesi** ve **▶ Dinle**. Malzeme tileset'e (`floor ahsap 3`), ses project.mag'e (`footstep ahsap @sound.x`) yazılır; o karoda yürürken o ses çalar.
  - **Otomatik döşeme kuralları:** kurala tıklamak o grupla boyar; yanındaki **Geçilmez / Yürünür** değiştirir. Seçili kuralın köşeleri küçük bir deneme alanında görünür.

**Araçlar** (tuş, tuval üstündeyken):

| Araç | Tuş | Ne yapar |
|---|---|---|
| Fırça | B | Tek hücre ya da desen basar |
| Dikdörtgen | R | Sürüklenen alanı fırçayla döşer; desen tekrarlanır |
| Doldur | F | Aynı değerdeki bitişik bölgeyi doldurur |
| Silgi | E | Hücreyi boşaltır |
| Damlalık | I | Haritadan bölge ya da tek hücre alır; fırça olur |
| Kural | K | "Örnekten kural üret" (aşağıda); önce **Zemin kuralı** mı **Duvar kuralı** mı seçilir |
| Rastgele | X | Fırça ve dikdörtgen, paletteki seçimden rastgele hücre basar (süsleme) |

**Örnekten kural üret:**

1. Haritaya bir duvarın uçlarını, ortalarını ve köşelerini elle boya.
2. Paletten o duvarın hücrelerini seç.
3. Kural aracıyla örnek bölgeyi işaretle.

Editör her hücrenin komşuluğundan 16 parçalık otomatik döşeme kuralını çıkarır. Görmediği komşuluklar en yakın görülen komşuluktan doldurulur. Zemin kuralı (halı, çim) üzerinde yürünür (`auto kural1 …`), duvar kuralı geçilmezdir (`auto kural1 solid …`); örnek o gruba çevrilir. Artık o kuralla boyanan her şekil uçlarını kendisi seçer.

**Kayıt.** Her vuruş fare bırakılınca dosyaya yazılır. Her vuruş tek Ctrl+Z adımıdır ve canlı önizleme aynı anda yenilenir.

**Kipler.** Ekranın üstünde üç kip vardır: **Tilemap**, **Nesneler** ve **Dünya**.

Kiplerin yanında iki düğme daha vardır:

- **Buradan oyna:** Bu düğmeden sonra tuvale tıkla. Canlı önizleme o noktadan başlar ve klavye önizlemeye geçer.
- **Isı:** Botların ısı haritasını odanın üstüne bindirir. Harita `build/bots/heat_<oda>.png` dosyasından okunur. Önce botları çalıştır: `build.bat --bots N`.

**Nesneler kipi:**

- **Yerleştirme.** Paletten bir şey seç, sonra tuvale tıkla. Seçenekler:
  - nesne, alan, kapı;
  - **ışık** (yarıçap ve renk);
  - **kamera bölgesi**: oyuncu içindeyken kamera bölgenin dışına çıkmaz;
  - **Duvar çiz (iç bölme)**: köşelere sırayla tıkla; her parça yatay ya da dikey olur (imleç kilitlenir). **Enter** ya da çift tık bitirir, **Esc** vazgeçer. Köşeler, duvarın yüzü ve çarpışma birlikte oluşur (`partition 200 300 600 300 600 500`); görünüm odanın duvarından gelir (stil, doku, renk). Oyuncu duvarın arkasındayken duvar onu örter. Duvar seçilip sürüklenir; seçiliyken **köşelerindeki sarı noktalar** da sürüklenir (iç köşe iki yanındaki parçayı taşır, uçtaki nokta duvarı uzatır ya da kısaltır), panelde köşeleri sayıyla değişir, **Del** siler;
  - **Alçak duvar çiz (atlanır)** ve **Çukur**: yürüyen durur ya da düşer, atılan geçer (bölüm 7, Engeller ve geçiş);
  - **parçacık**: toz, yağmur, kar, köz, duman, kıvılcım, moloz, sis;
  - projedeki **şablonlar** (yaratık yerleştirir): satıra tıklayınca şablon hem eline gelir (tuvale tıkla, konur) hem sağda kendi paneliyle açılır; satıra sağ tık: yerleştir, düzenle, yeniden adlandır, çoğalt, sil;
  - **+ Düşman şablonu**: yeni bir şablon ekler ve panelini açar.
- **Bir odaya ne kadar sığar:** nesne, alan ve yaratık birlikte en çok 256; kapı 64; ışık 64; parçacık kaynağı 48. Oda dolunca editör bunu yazar ve yenisini eklemez.
- **Taşıma ve boyutlama:**
  - Seçileni sürükleyerek taşırsın; nesneyi görselinin herhangi bir yerinden tutabilirsin.
  - Görselli nesnenin iki tutamacı vardır. **Görselin sağ üst köşesi** ölçektir: görsel de çarpışma kutusu da birlikte büyür, tıpkı oyundaki gibi. **Kutunun sağ alt köşesi** yalnız çarpışma kutusunu değiştirir.
  - **Oyuncu** başlangıç noktasında kendi çizimiyle, oyundaki boyuyla durur ve öteki nesneler gibi düzenlenir: tıkla seç, sürükle (başlangıç noktası taşınır), **sağ üst sarı köşeden**, **+ / −** ile ya da panelden boyunu değiştir, çift tıkla Animatörde aç. Ayağındaki ince mavi kutu, çarpışma kutusudur.
    - **Boy bütün odalarda geçerlidir** (animasyonun `scale` değeri); başlangıç noktası yalnız bu odanındır. Çarpışma kutusu aynı kalır; çizimden ölçülen (`auto`) kamçı menzili ve gölge boyla birlikte değişir.
    - **Hız ve menzil boyla birlikte** açıkken (varsayılan) yürüme, koşu, koşu sesi, atılma mesafesi ve elle yazılan menziller de aynı oranda değişir; durum satırı ne değiştiğini yazar, tek Ctrl+Z hepsini geri alır. Yalnız projede yazılı değerler değişir.
    - Çizim dosyada hep tam boydur. Oyunda küçülünce çizgileri kopmadan küçülür (%50, %65 …); büyürken tam katlar (%200) en temizdir. Panel bunu yazar.
    - Animasyonu olmayan oyuncu renkli kutudur; sağ alt köşesinden büyütmek gövdeyi (`player_scale`) büyütür.
  - **Yaratık** (düşman) tuvalde oyundaki çizimi, rengi ve boyuyla durur. Boyu **sağ üst sarı köşeden**, **+ / −** ile, panelden ya da sağ tık menüsünden değişir; ayak yerinde kalır, çarpışma kutusu ve vuruş menzili de birlikte büyür. Bu değişiklik yalnız o yaratığındır.
    - Seçiliyken devriyesinin **ucu** (mavi nokta), bekçiliğinin **yarıçapı** (kırmızı halka) ve ışığının **yarıçapı** da tuvalden sürüklenir. Işık yarıçapı nesnede, alanda ve tek başına ışıkta da böyledir.
    - **Çift tık** yaratığın şablonunu açar.
    - Kırmızı çerçeve: oyun bu yerleşimi kabul etmez ve odayı açmaz (duvarın içinde, bir nesnenin ya da başka yaratığın üstünde). Nedeni panelde yazar. Sürüklerken yaratık duvarın içine girmez.
  - **Kilitle ve gizle** (sağ tık ya da **Liste** sekmesindeki kilit ve göz): kilitli nesne tuvalde tıklayınca seçilmez, yanlışlıkla taşınmaz; gizli nesne yalnız editörde görünmez, oyunda durur. Boş yere sağ tık → **Kilitleri ve gizlileri kaldır**. Bilgi `.editor/kilit.txt` içindedir, oyuna ve pakete girmez.
  - **Kapıya çift tık** (ya da sağ tık → Götürdüğü odayı aç) öteki odayı açar.
  - **Odanın sağ alt köşesi** de sürüklenir.
  - **Hizalama:** sürüklerken nesne yakındaki bir nesnenin ortasına, üst ya da alt kenarına oturur (pembe çizgi); aynı sırada iki nesnenin arasına bırakılırsa iki boşluk eşitlenir (duvara tablo dizerken). **Alt** basılıyken hizalama kapalıdır.
  - **Duvar süsleri:** üst duvarın üstünde duran nesneler (tablo, pencere, lamba) duvarın boyu değişince duvarla birlikte kayar.
  - **Izgara** düğmesi yakalamayı ayarlar: 8, 16, 32 ya da kapalı. Kapalıyken kapı da tam bıraktığın yere oturur. **Del** seçileni siler.
- **Önizlemede taşıma.** Sağdaki canlı önizlemede de bir nesneye, yaratığa, alana ya da ışığa basıp sürükleyebilirsin. Bıraktığında oda dosyası yazılır ve önizleme yenilenir. Boş bir yere basarsan önizleme eskisi gibi davranır: klavyeyi alır, serbest kamerada kamerayı kaydırır. Bu yalnız önizlemedeki oda, seviye ekranında açık olan odaysa çalışır.
- Tilemap'i olmayan bir oda ilk açıldığında ekran **Nesneler** kipinde başlar; oda tuvale sığar.
- **Hızlı çalışma:**
  - **Tuval çubuğu:** ızgara, uzaklaş/yaklaş ve ölçek yüzdesi, **Sığdır** (oda tuvale sığar), **1:1**, **Kamera görüşü** (oyuncunun başladığı yerde oyunun ekranı, odanın kamera ölçeğiyle).
  - **Görseller sekmesi:** projenin görselleri küçük resim olarak durur. Birine tıklayıp tuvale tıkla ya da doğrudan tuvale sürükle: görselli nesne oluşur (adı görselden gelir, kutusu görselin genişliğinde). Görseli bir nesnenin üstüne bırakırsan o nesnenin görseli değişir. Explorer'dan PNG'yi tuvale bırakmak da görseli içeri alır ve oraya koyar. Animasyon sayfaları ve karo resimleri bu listede durmaz; arama kutusuna adını yazarsan gelir.
  - **Liste sekmesi:** odadaki her şey; arama kutusu; satıra tıklayınca seçilir ve tuval ona gelir.
  - **Döndürme tutamacı:** seçili görselin üstündeki daireyi sürükle; 15 derece adımla döner, Shift basılıyken serbest.
  - **Grup:** Shift+tık nesneyi gruba ekler ya da çıkarır; boş yerde sürüklemek bant seçimidir. Grup birlikte sürüklenir; özellikler panelinde Çoğalt, hizalama (sol, sağ, üst, alt, orta) ve eşit aralık vardır.
  - **Kısayollar** (bir yazı alanı seçili değilken): Delete sil, Ctrl+D çoğalt, Ctrl+C / Ctrl+V kopyala ve farenin yerine yapıştır (başka odaya da; nesneye bağlı olaylar ve kayıtlar da gelir), oklar 1 piksel kaydırır (Shift ile ızgara kadar), R / Shift+R 15 derece döndürür, F aynalar, + / - ölçekler, 0 sığdırır, Esc seçimi ve yerleştirmeyi bırakır.
  - Fare bir şeyin üstündeyken ince çerçeve ve adı görünür; sürüklerken yer, ölçü, ölçek ya da açı yazar. Alt satır farenin dünya koordinatını gösterir.
  - **Koda git:** her olay alanının yanındaki **→** düğmesi. Olay adı boşsa ad önerilir (örneğin `SandikKullan`) ve bağlanır; tanım oyunun kodunda yoksa eklenir (`main.magc`'de `event SandikKullan() {}`, C girişte `EVENT(SandikKullan) {}`) ve kod o satırda açılır.
  - Nesne panelinde görselin küçük resmi görünür; tıklayınca bütün görseller küçük resim ızgarasında açılır. Üstteki Çoğalt, ⟲, ⟳, Ayna düğmeleri tek tıklık işlerdir.
- **Özellikler paneli.** Seçilenin her alanı burada değişir; panel fare tekerleğiyle kayar. Alan türleri:
  - **Sayı:** kutuya tıklayıp yaz (Enter, Tab ya da başka yere tık kaydeder, Esc vazgeçer), kutuyu yatay sürükle ya da `-`/`+` kullan.
  - **Metin:** tıkla ve yaz.
  - **Liste (▾):** tıklayınca açılır; olay alanlarında ad yazabilir ya da listeden seçebilirsin.
  - **Renk:** onaltılık değer yaz ya da hazır renklerden seç.
  - **Aç/kapa.**
  Her değişiklik oda dosyasına yazılır ve tek Ctrl+Z adımıdır.
- **Oyuncu seçiliyken:**
  - Animasyonu, boyu (yüzde; altında oyun ekranında kaç piksel tuttuğu yazar), **Boyu %100 yap**, **Animatörde aç**.
  - Bu odadaki başlangıç noktası. Oyuncu orada bir nesneye ya da duvara basıyorsa panel uyarır.
  - Bütün odalar için yürüme ve koşma hızı, koşu sesi, çarpışma gövdesinin boyu.
- **Hiçbir şey seçili değilken: oda.**
  - Başlık, genişlik ve yükseklik, zemin rengi, oyuncunun başlangıç noktası, duvarlar (odada kapı varken kapanmaz).
  - Dünya konumu (kapıdan varışta eşleşir), haritada sabit yer.
  - Geçiş türü, kararma süresi, müzik ve gerilime göre açılan **müzik katmanları** (ekle, değiştir, kaldır), adım zemini.
  - Görünüm: karanlık, vinyet, gren, piksel, renk tablosu (LUT) ve oranı. Tilemap dosyası takılır ya da çıkarılır.
  - **Kamera ölçeği %** (oda kaydı `camera_zoom 150`); kamera bölgesinin de kendi ölçeği olabilir (`camera x y g y zoom 200`). Oyuncu bölgeye girince kamera yumuşakça o ölçeğe geçer.
- **Nesne:**
  - Ad (değiştirince odadaki bütün bağlantılar da yeni adı alır), konum, kutu genişliği ve derinliği, renk, görsel.
  - **Ölçek**, **döndürme** (derece) ve **ayna**. Döndürme ve ayna yalnız görseldir; çarpışma kutusu dönmez.
  - Kendi yüksekliği, katman (arka, normal, ön), başta görünür olup olmadığı.
  - Olaylar: kullanınca, varınca.
  - Davranışlar: konuşma (diyalog), belge (eşya), saklanma yeri, kayıt noktası ve bedeli, mini oyun ve kazanma/kaybetme/vazgeçme olayları, ışık (yarıçap ve renk).
  - **Engel:** alçak engel, kırılabilir (dayanıklılık, kırık hâli, ses, parçacık, kalıcı, kırılınca olayı).
- **Kapı:** duvar (sol, sağ, üst, alt), duvardaki yeri, hedef oda, kullanma olayı (o zaman geçiş `Go` ile yapılır), kilit (anahtar eşya).
- **Alan:** ad, konum ve ölçü, giriş ve çıkış olayları, adım zemini, ışık, çukur (kendi hasarı, düşünce olayı).
- **Yaratık:**
  - Ad, konum, şablon; **Şablonu düzenle**, **Çoğalt**.
  - **Boy** (yüzde; altında oyunda kaç piksel tuttuğu yazar), animasyon ya da tek resim, renk, can, hasar, hız, boss türü, hareket (hep saldırır / devriye / bekçi / oyuncunun yanında), **Ayrıntılar** düğmesinin altında katman, görünürlük, yükseklik, ömür, bakış yönü. Şablonda yazmayan alanlar da görünür.
  - Değiştirdiğin alan **yalnız bu yaratığın farkı** olur: satırda `•` ve **×** çıkar, × şablondaki değere döndürür. Bir yaratıkta en çok 11 fark olur.
  - Fark varken üç düğme: **Aynı şablondaki hepsine uygula (bu oda)**, **Şablona yaz (bütün odalar)** (o şablondan gelen her yaratık değişir) ve **Farkları sil (şablona dön)**.
  - Olaylar: hasar alınca, ölünce, varınca.
  - **Kovalama:** tetik alanı, kaçış alanı, süre, kurtulunca ve yakalanınca olayları.
  - Işık.
- **Şablon** (soldaki varlık listesinden, sağdaki **Ekle** listesinden ya da yaratığa çift tıkla açılır):
  - Üstte önizlemesi ve kaç odada kaç yaratığın onu kullandığı. Buradaki her değişiklik şablon dosyasına yazılır ve ondan gelen **bütün yaratıklar** birlikte değişir; tek Ctrl+Z adımıdır.
  - Alanlar yaratıktakilerle aynı; ayrıca tür (düşman, nesne, alan), kutu ölçüsü ve **Taban şablon**: tabandan gelen değerler soluk yazar, × tabandaki değere döndürür.
  - **Odaya yerleştir**, **Varyant oluştur** (bundan türeyen yeni şablon), **Yeniden adlandır**, **Çoğalt**. Yaratıktan geldiysen en üstteki **← yaratığına dön** o yaratığı seçer.
- **Işık, parçacık, kamera bölgesi:** ışıkta yarıçap ve renk; parçacıkta tür, bütün oda ya da nokta ve süre; kamera bölgesinde konum ve ölçü.

**Dünya kipi:**

- Odalar haritada kutu olarak görünür. Kapılar kutular arasında çizgidir.
- **Taşı:** Kutuyu sürükleyerek odayı yerleştirirsin. Yer `map X Y` kaydı olarak odaya yazılır; oyundaki haritayı da bu belirler.
- **Bağla:** Bir odadan diğerine sürüklersen iki odaya da karşılıklı kapı eklenir. Duvar yoksa duvar da eklenir. Oyuncu gelince geldiği odaya dönen en yakın kapının önünde durur; odayı büyütünce ya da kapıyı kaydırınca bağlantı bozulmaz.
- **Yeni oda:** Haritaya yeni bir oda ekler. Boş bir yere sağ tıklayıp **Buraya yeni oda** dersen oda o hücreye konur.
- **Bağlantıyı kaldırmak:** Çizgiye tıkla (seçilince kalınlaşır), sonra Delete ya da **Bağlantıyı kaldır**. İki odadaki kapı birlikte silinir. Çizgiye sağ tık da aynı menüyü açar.
- **Odaya sağ tık:** Aç, Yeniden adlandır, Çoğalt, Bağlantılarını kaldır, Sil.
- **Gezinmek:** Sağ tuşla sürükleyince harita kayar, tekerlek yakınlaştırır. Çift tık odayı Nesneler kipinde açar.

Bu ekranla boş bir projeden iki odalı bir seviye kurulabilir:

1. Görseli içeri al ve tileset kur.
2. Odaları boya.
3. Nesneleri, yaratıkları, ışığı ve kamerayı yerleştir.
4. Odaları bağla.
5. **Buradan oyna**'ya bas.

### Kodsuz araçlar: olay sayfası, davranış ekle, veritabanı, paket

Seviye Tasarımcısı'nın üst şeridinde **Olaylar** ve **Veritabanı** kipleri vardır. Kod yazmadan bulmaca kurulur.

- **Olay sayfası (Olaylar):** her kural üç parçadır.
  - **Ne zaman:** nesne kullanılınca ya da varınca; yaratık ölünce, hasar alınca, varınca, teslim olunca ya da evre değişince; alana girince ya da çıkınca; her odada oyuncunun vuruşu tutunca, hasar alınca, ölünce, adım atınca, yetenek kullanılınca. Üstteki **+ Yeni kural** listesinden seçilir.
  - **Eğer** (hepsi doğruysa): eşyası var/yok, bayrak açık/kapalı, değer en az/az/eşit, can ve stat, vuruş dizisinin sırası, şans (%), oynanış sayacı en az (ölüm, yükleme …), görev sürüyor/bitti, bölge düzeyi en az, **yalnız bir kez**. Koşul yoksa her seferinde çalışır.
  - **O zaman** (sırayla): söyle, yazıyla incele, yakından göster (resim ve yazı), tuş istemi, konuşma başlat, görev başlat/ilerlet/bitir, deftere yaz, animasyon oynat, müzik, eşya ver/al, değer yap/ekle, ses ya da vurgu çal, efekt oynat (nesnenin, alanda oyuncunun üstünde), göster/gizle, ortaya çıkar/ortadan kaybet, kaldır, odaya git, öteki yüze geç, bölgenin hızı, ekran aç, bekle, kodu çalıştır; savaşta can ver/al, çevreye vur, sıçrat, sersemlet, savur, güçlendir, stat değiştir, yetenek aç/kapat (bkz. Statlar, hasar türleri ve yetenekler).
  - Kural oyunun koduna (`main.magc` ya da C girişte `src/game/main_game.c`) okunur bir olay olarak yazılır ve odaya bağlanır; panelin altında üretilen kod görünür, **Koda git** açar. Kod `// @rules-begin` ile `// @rules-end` arasındadır; elle değiştirme, editör orayı kurallardan yeniden yazar.
  - Aynı tetikte birden çok kural olabilir; kartta ↑ ↓ sırayı (üstteki önce çalışır), ✕ silmeyi yapar. Tetikte önceden yazılmış bir olay varsa ilk kural onu çağırır; son kural silinince bağlantı ona geri döner.
  - Yeni bayrak adı yazılırsa `project.mag`'e kendiliğinden eklenir. Eşya ve görev listelerindeki **+ Yeni eşya…** ve **+ Yeni görev…** adını sorar, içeriği hemen oluşturur ve kurala bağlar.
- **Davranış ekle:** tuvalde nesneye ya da yaratığa **sağ tık** (ya da özellikler panelinde **+ Davranış ekle**). Yaratık: devriye gezsin, bekçi olsun (yaklaşınca kovalar ve vurur), yanında yürüsün (oyuncunun belli uzaklığında yürür, saldırmaz; yoldaş için) (üçü birbirinin yerine), kovalasın (tetik alanı yoksa çevresinde açılır), kaçsın, atlasın. Nesne: saklanma yeri, alçak engel, kırılabilir, incelenebilir (yazısı olay sayfasında), konuşma, belge, kayıt noktası, ışık, ses kaynağı, öteki yüze geçiş. Yaratıkta boss dövüşü; alanda ayna, su yansıması ve çukur. **Kural ekle** olay sayfasını o nesnenin kuralıyla açar. Ayarları özellikler panelinde.
- **Veritabanı:** Eşyalar, Şablonlar, Karakterler, Statlar, Yetenekler ve Bölgeler tabloda; her sütun dosyanın bir alanıdır. Hücreye tıkla, yaz, Enter; seçimli sütunlarda liste açılır. Yanlış değer (bilinmeyen grup, tür) yazılmaz. Soldaki kutularla satır seç, altta sütun ve değer verip **Seçilenlere uygula**. **+ Yeni** satır ekler. Shift+teker yatay kaydırır.
- **Paket:** Veritabanı'nın **Paket** sekmesinde içerikleri işaretle (şablon, ekran, eşya, karakter, animasyon ...). Kullandıkları görseller, animasyonlar, sesler, yazı tipleri (dosyasıyla), statlar, yetenekler ve bölgeler kendiliğinden pakete girer. **Dışa aktar** tek `.magpaket` dosyası yazar. Başka projede **Paket içe aktar** (ya da dosyayı editöre bırak): aynı içerik varsa atlanır, adı aynı ama içeriği farklıysa yeni adla (`_2`) eklenir ve paketteki başvurular yeni ada çevrilir.

### Animatör

Animatör **hazır animasyonu** oyuna alır; animasyon üretmez (iskelet, işaret, hareket üretimi yok). Kareleri bir çizim aracında, sanatçıyla ya da 3B mankenden hazırla, animatöre bırak.

- **Ekle:** üstteki **+ Ekle…** ya da dosyayı/klasörü ekrana bırak. Aseprite (`.aseprite`: etiketler klip olur), PNG (kare sayfası, kare dizisi, tek duruş, yön resimleri: `kahraman_on.png`, `kahraman_sol.png` …), 3B manken (`.glb`). Editör ne olduğunu bulur ve kartta gösterir; yanlışsa türü değiştir, **Devam**. Tek duruş tek kareli, yön resimleri dört yönlü duran karakter olur.
- **Stüdyo düzeni:** solda klip listesi (küçük resim, ad, kare sayısı, fps, döner/bir kez; bulgulu klipte kırmızı nokta), ortada sahne, altında oynatıcı ve zaman çizelgesi, sağda seçilenin özellikleri.
- **Sahne:** seçili klip, yön ve kare; üstte **Tüm yönler** (karakterin bütün yönleri bir bakışta: 8 yönlüde pusula gibi 3×3, ortası boş; 4 yönlüde 2×2; bir hücreye çift tık o yönü büyütür) ve **Tek yön** seçici, yakınlaştır/uzaklaştır, **Sayfa** (bütün kare sayfası). Sağ tık (sahnede ya da klipte): oynat/duraklat, önceki/sonraki kare, sayfadan yeni klip, klibi sil, oyuncunun animasyonu yap, animasyon ekle.
- **Oynatıcı:** başa, önceki kare, oynat/duraklat, sonraki kare ve hız (0,25× – 2×). Boşluk oynatır, ←/→ kare kare, Home başa, ↑/↓ klip değiştirir.
- **Zaman çizelgesi:** her kare küçük resim, altında süresi (ms); tıkla o kareye git. Ayak olayı olan karede nokta, denetim bulgusu olan kare kırmızı çerçeveli.
- **Kare paneli:** seçili karenin **Süresi** (− / + ile; varsayılan fps'den farklıysa `time` kaydı) ve **Ayak** (yok / sol / sağ: adım sesi, `event` kaydı). Altında **Ses** (▶ dinletir) ve **Efekt**: efektin yeri (ayakta, ortada, elinde) ve **Bakılan yöne dönsün**. Aynı kareye birden çoğu için **+ Bu kareye bir tane daha** (en çok 4). Hepsi adlı kliplerde de çalışır.
- **Kare işlemleri:** zaman çizelgesinde kareye tıkla, **Shift+tık** ile aralık seç. Sürükle: yerini değiştir. **Ctrl+D** çoğalt, **Ctrl+C / X / V** kopyala, kes, yapıştır (başka klibe de), **Delete** sil, **Ctrl+← / →** taşı. Sağ tıkta ayrıca: sonrasına boş kare, ters çevir, **Geri dönüş ekle** (1 2 3 → 1 2 3 2), kareye PNG'den çizim al, kareyi PNG olarak kaydet. Sayfa resmi, bütün yönler, kare süreleri, sesler, efektler, noktalar ve takılı parçalar birlikte taşınır; tek Ctrl+Z hepsini geri getirir.
- **Soğan zarı** (oynatıcının sağındaki katman simgesi): önceki kare kırmızı, sonraki kare mavi, yarı saydam görünür.
- **Noktalar** (sahnenin üstünde): yere basma, el ve ayak noktasını sahnede tut, sürükle (tam piksel). **Bütün karelere yaz** kapalıyken yalnız gösterilen karede değişir. El noktası efektin, takılı eşyanın ve uzayan silahın yeridir.
- **Katmanlar** (elle pozlama; ara poz üretmez): katmanlı Aseprite dosyasını ya da PNG'leri sahneye bırak. Sahnede bir katmana tıkla, her karede elle yerine sürükle; ok tuşu 1 piksel, Shift+ok 10 piksel. **Aynala**, **Bu karede gizle**, sırasını değiştir, **Önceki karenin pozunu al**. **Sayfaya bas** (Ctrl+S) kareleri normal kare sayfasına yazar; pozlar saklanır, sonra yine düzenlersin.
- **Takılı parçalar (giysi, eşya, yara):** karakterin çizimine dokunmadan üstüne binen resimler. **+ Parça ekle** ile görseli seç, sahnede sarı çerçevenin içinden sürükle. **Yeri** (elinde, ayağında, karenin ortasında …), **Hangi yönde**, **Gövdenin arkasında** ve **Ne zaman takılı** (koşul: olay, eşya, can, stat …). Koşul tutunca oyunda kendiliğinden görünür; kod gerekmez. Örnek: `Olay: kolye takıldı` varsa kolye, `Can (yüzde)` en çok 30 ise yara, `Sayı: kurban` en az 3 ise yaratığın üçüncü parçası.
  - **Kare kare parça:** Aseprite'ta adı **+** ile başlayan katman (`+Kolye`; grup da olur, kapalı olsa da alınır) ana çizime girmez, kendi sayfasına çizilir (`image.kate_kolye`) ve takılı parça olarak eklenir. Dosyayı yeniden alınca parça yenilenir, seçtiğin koşul kalır.
- **Paletler:** aynı çizimin başka renkleri. Animatörde, seviyede oyuncunun, yaratığın ya da nesnenin panelinde **Paletleri düzenle…**: **Çizimin renklerinden palet oluştur**, bir palet seç, çizimde bir renge tıkla ve yenisini seç; birkaç rengi birlikte kaydırabilirsin. **+ Bundan yeni palet** yeni satır açar. Seçilen palet yaratıkta `palette`, oyuncuda ayar `player_palette`, kodda `Set(nesne, PALETTE, 2)`, olay sayfasında **Rengini değiştir (palet)** eylemidir. Çizim bir kez durur, renkler ayrı küçük bir resimdedir.
- **Karenin sağ tık menüsü** (zaman çizelgesinde): **Bu karede ses**, **Bu karede efekt**, bunları kaldır, **Ayak sesi**, **Vuruş karesi yap**. Ses, efekt ve vuruş kareleri küçük simgeyle işaretlidir; **Oynatırken sesleri duy** açıkken klip oynarken sesler de duyulur.
- **Klip:** **Durum** onu oyunda hangi anda oynayacağını seçer (Bekle, Yürü, Koş, Saldır …). **Özel ad** klibi betikten oynatılan adlı klip yapar (`PlayAnimation(nesne, "ad")`). **Kare hızı**, **Döngü**, **Bu klibi sil** (bekleme silinemez; Ctrl+Z geri getirir).
- **Sayfadan yeni klip:** **Sayfa** görünümünde bir satırda hücreleri sürükleyerek seç; sağda durum seç (o duruma bağlanır) ya da ad yazıp **Adlı klip ekle**.
- **Denetim:** kopuk parça, taban kayması, yarı saydam piksel, palet dışı renk; satıra tıkla, sahne o karede durur.
- **Dövüş:** seçili klip **Dizide (sol tık)** mi, sırası (**Önce**/**Sonra**), yay açısı, menzil, hasar (%), vuruş karesi, etkin kare sayısı, sonraki vuruş süresi; **Atılma (Boşluk)** için klip (ya da klipsiz) ve değerleri; hasar sonrası dokunulmazlık; **Efektleri sahnede göster**. **Vuruş tutunca** (düşmanın üstünde çıkan ses ve efekt) ve **Uzayan silah** (parça ve uç görseli, boy, hangi karelerde, uzama ve dönüş süresi) da burada. Efektler sahnede de oyundaki gibi çizilir. Ayrıntı: 7. bölüm.
- **Oyunda kullan:** **Oyuncunun animasyonu yap** ayar dosyasına `player_animation @anim.x` yazar (kod gerekmez; betik `Set(PLAYER, ANIMATION, …)` ile değiştirebilir). **Gerçek piksel boyu**: çizim kendi piksel boyunda (oda görselleriyle aynı ölçek; Aseprite'tan gelen karakterlerde açık). Kapalıysa kare oyuncunun 30×40 kutusuna sığdırılır (eski küçük sprite'lar). **Piksel ölçeği** projenin `art_scale` ayarıdır: 1× bir sanat pikseli bir oyun pikseli, 2× (varsayılan) iki; oda görselleri de bu ölçekte çizilir. Altta karenin oyundaki boyu ve ekranın yüzdesi yazar. **Oyundaki boy** (yüzde), tek yönlü sayfada **Çizim** (sola/sağa bakıyor; öteki yan aynalanır). Nesneye: Seviye → nesnenin panelinde Animasyon.

**3B mankenden kareler.** İskeletli bir 3B model (`.glb`, glTF) animatöre bırakılınca bütün animasyonları 4 yönden, 48 piksel boyda, piksel net bir sprite sayfasına pişirilir: `sprites/<ad>.png` ve `animations/<ad>.animag`. Klipler animasyon adlarından bulunur (`Idle` → bekleme, `Walk` → yürüme, `Run`/`Jog` → koşu, `Attack`/`Punch` → saldırı, `Hit` → hasar, `Death` → ölüm ...); kalanlar adlı özel klip olur (`PlayAnimation(nesne, "otur")`). Yürüme ve koşuda ayak olayları (adım sesi) kendiliğinden yazılır. Ölçek bütün kliplerde aynıdır, ayak karenin tabanındadır. Ücretsiz (CC0) hazır mankenler ve hareketler bu yolla doğrudan oyuna girer (deneme: Quaternius *Universal Animation Library*). Farklı boy, 8 yön ya da kendi klip eşlemen için komut satırı aracı: `build\mannequin_bake.exe manken.glb klasör ad --height 64 --dirs 8 --clip idle=Idle_Loop --clip otur=Sitting_Idle_Loop` (`--list` animasyonları yazar, `--preview idle,walk` göz atmak için önizleme üretir).


### Senarist

Senarist rolünün ekranı diyalog tuvalidir; sağda seçilenin bütün alanları, altta senaryonun sorunları.

- **Bölümler (hikâyenin panosu):** üstteki ilk sekme. Hikâye bölümlere, bölüm sahnelere ayrılır; her sahne bir karttır. Pano yalnız ekibin düzenidir (`data/board.mag`), oyuna ve pakete girmez.
  - Boş panoda **+ İlk bölüm** ya da **Projedeki odalardan ve konuşmalardan kur** (her oda ve konuşma bir kart olur). **+ Sahne**, **+ Bölüm**; kartı sürükleyerek sırala ya da başka bölüme koy.
  - Karta tıkla: başlık, durum (taslak, gözden geçir, tamam: soldaki renk), **oda, konuşma, sinematik, görev** bağları ve not. Listede **+ Yeni kur** içeriği sahnenin adıyla oluşturur ve bağlar; yandaki düğme onu kendi rolünde açar. Silinmiş içerik kırmızı görünür. İçeriğin adı değişince bağ da değişir.
  - **Oyun bu sahnede nasıl başlasın:** bayraklar, değerler, eşyalar, görevin adımı, oyuncunun yeri. **Çalışan önizlemenin halini al** önizlemenin o anki durumunu yazar; **Önceki sahnenin başlangıcını kopyala** bir öncekinden başlatır. Yalnız denemede kullanılır, projenin kendisi değişmez.
  - Karttaki **▶** (ya da **Odadan / Konuşmadan / Sinematikten**) önizlemeyi o sahneden, o hâlle başlatır: on birinci sahneyi denemek için baştan oynamak gerekmez.
  - Sağ tık: oynat, aç, durum, sonrasına sahne ekle, çoğalt, sil. Klavye: oklar gezer, Enter konuşmayı açar, Ctrl+D, Delete.
- **Rapor (alt panel):** önizlemede olanların sırası: geçilen düğümler, verilen kararlar, akıllı cevaplar, tutan koşullar, değişen bayrak / değer / eşya / görev, gezilen odalar ("guven: 7 → 10"). Sağda konuşmanın kaç düğümünün görüldüğü ve son değerler. Satıra tıklayınca o düğüme gider; geri sarınca ileride kalanlar solar, yeni oynanış onların yerini alır. **Oyunun başı** listesi önizlemeyi bir sahnenin hâliyle başlatır; **Kopyala** raporu panoya alır.
- **Olaydan sonra başka konuş:** diyalog panelinde **Olaydan sonra** ya da boş yere sağ tık. Olayı seç (ya da yenisini aç): konuşmanın girişine koşul gelir, olay olduktan sonra yeni satırlardan başlar, olmadan eskisi gibi sürer. Birden çok olay olabilir; en son eklenen önce denenir. Tek bir satır değişecekse satıra sağ tık → **Olaydan sonra başka söyle ▸** (akıllı cevap).
- **Sinematiğe aktar:** satırları seç, sağ tık → **Sinematiğe aktar ▸** yeni ya da var olan ara sahne. Satırlar konuşma sırasıyla, okuma süresine göre alt yazı işareti olur; uzun metin cümle sonunda bölünür. Diyalog değişmez. Aktarınca sağ panelde **→ Sinematikte aç** çıkar: kamera, hareket ve ses orada eklenir.

- **Diyalog:** üst şeritte ‹ ad › ile seçilir; **+ Yeni diyalog** tek tıkla oluşturur (konuşan karakter yoksa "anlatici" oluşur).
- **Düğüm türleri** renkli kartlardır: Konuşma, Seçim, Koşul, Değer, Görev, Olay, Ara sahne, Atla. Kartın boyu metne göre uzar; başlıkta tür, konuşan, duygu ve portre görünür. Giriş düğümünün üstünde **GİRİŞ** yazar.
- **Hızlı yazma:**
  - Boş yere çift tık: yeni satır, metni hemen yazarsın; Enter yazar.
  - **Tab:** seçili satırın arkasına bağlı yeni satır.
  - Kartın sağındaki noktayı sürükle: başka karta bırak bağlanır; boşluğa bırakınca tür menüsü açılır ve yeni düğüm bağlı gelir (**Son** da seçilebilir).
  - Üst şeritteki **+ Konuşma**, **+ Seçim**, **+ Koşul** ve **+ Diğer ▾** (değer, görev, olay, ara sahne, atla) seçili düğümün arkasına ekler ve bağlar.
  - Çift tık karta: metni yaz. Delete sil, Ctrl+C / Ctrl+V / Ctrl+D, oklar taşır, F sığdırır, Ctrl+F arar, sağ tuşla sürükle kaydırır, teker ölçekler, Esc seçimi bırakır.
- **Sağ panel (sade):** metin, konuşan, duygu (portre), Sonra (Son, düğüm ya da başka diyalog) ve seçeneklerin metni ile hedefi. **▶ Buradan oynat** sağdaki canlı önizlemede diyaloğu bu satırdan başlatır (diyalog panelinde **▶ Baştan oynat**). Seçeneğin **Koşul ve etki** düğmesi koşullarını, etkilerini, bir kez / tutmazsa gizle / biri yeter seçeneklerini açar. **Ayrıntılar** tür, giriş yap, girince etkileri ve işlemleri gösterir. Etkide **Olay çağır** seçilince olay oyunun koduna eklenir; **→** koda gider.
- **Yazarken yenisini aç:** koşul ve etki listelerinin sonunda **+ Yeni bayrak… / değer… / eşya… / görev…** vardır. Adını istediğin gibi yazarsın ("Kapı zili"); içerik açılır, satıra bağlanır ve her yerde bu adla görünür. Projede o türden hiçbir şey yoksa pencere kendiliğinden açılır. Diyalogda konuşan yoksa **+ Yeni karakter…** aynı şeyi yapar.
- **Bağlantılar:** koşullu seçeneğin koşulu bağlantının üstünde yazar (`güven ≥ 3`). Başka diyaloga atlama ve Son, portun yanında etiket olur.
- **Çerçeve:** seçili düğümleri saran sahne çerçevesi; başlığından sürükleyince içindekiler de taşınır, sağ alt köşesinden boyutlanır.
- **Düzenle:** girişten sağa doğru sütunlara dizer. **Sığdır:** hepsini gösterir. Sağ altta küçük harita; tıklayıp sürükleyince görünüm oraya gelir.
- **Sorunlar:** sorunu olan kartın köşesinde kırmızı (hata) ya da sarı (uyarı) rozet; alt paneldeki satıra tıklayınca o düğüme gidilir. Sorunlar iç adlarla değil, senin yazdıklarınla anlatılır: “Zili buldum!” seçeneği hiç seçilemez, çünkü “Kapı zili” eşyasını veren yer yok.
- Sağdaki canlı önizleme seçili diyalogu oyunun içinde oynatır.
- **Senaryo görünümü:** üst şeritte **Tuval | Senaryo**. Senaryoda aynı diyalog düz metindir; yazıp **Ctrl+Enter** (ya da **Uygula**) tuvale işler, Esc vazgeçer:

  ```
  == selam (tamam)
  // not: Teyze yorgun konuşur
  Nermin Teyze: Uyandın demek evladım.
  -> soru

  == soru
  Sor bakalım.
  * Burası neresi? -> nere
  * Zili buldum. -> SON   # zil ≥ 1
  ```

  `== ad` düğüm başlığıdır (parantezde durum: taslak, gözden geçir, tamam); `AD:` karakterin adıyla konuşanı seçer (yazmazsan diyalogun konuşanı); `* metin -> hedef` seçenektir, koşulu ve etkisi yerinde kalır; `-> hedef` devamıdır (`SON` biter, `@dialogue.x` başka diyaloga atlar); `//` not, `#` bilgi satırıdır (okunmaz). Yeni başlık yeni konuşma düğümü açar; metinden silinen düğüm diyalogdan da silinir. Hatalı satır (oksuz seçenek, olmayan hedef, iki kez aynı ad) uygulanmaz ve satırı söylenir.
- **Bölümler:** senarist ekranının üstünde **Bölümler | Diyaloglar | Görevler | Karakterler | Belgeler | Lore | Çeviri | Film şeridi**. Soldaki listeden görev ya da karakter seçince bölüm kendiliğinden değişir.
  - **Görevler:** + Yeni görev; başlık, özet, adım sayısı, **Hedefler** (her adımda oyuncunun okuyacağı iş), bitince ödüller (bayrak, değer, eşya); oyundaki numarası (diyalogda Görev başlat / ilerlet bununla). Adım sayısını azaltınca silinen adımların hedefi de silinir.
  - **Karakterler:** + Yeni karakter; adı, yazı tipi, duygular (her duygunun portre görseli; ekle, değiştir, sil), büyük portre önizlemesi. Portreleri tek seferde ekle: PNG'leri ekrana bırak ya da **+ PNG'den duygu…**; duygunun adı dosyadan gelir (`nermin_mutlu.png` → mutlu, aynı ad gelirse resim yenilenir). Altında karakterin geçtiği yerler: konuştuğu diyaloglar, sinematikler ve animasyonu; tıklayınca kendi rolünde açılır. Altında **Adı değişir** (koşula göre başka ad) ve **Konuşma görünüşü** (kutu, etiket, müzik, ses, renkler, hız, duraklama, titreme …).
  - **Belgeler:** mektup, günlük, gazete. **+ Yeni belge** ya da var olan bir eşyaya sayfa ekle. Her sayfanın yazısı ve resmi vardır; ↑ ↓ sırayı değiştirir, ✕ siler. Sağda oyundaki okuyucunun aynısı görünür. Yazı, alandan çıkınca kaydolur. Odada bir nesneye bağlamak için Seviye'de **Davranış ekle → Belge**.
  - **Lore:** oyunda görünmeyen, ekibin bilgi sayfaları; başlık ve metin.
  - **Çeviri:** dil seç ya da yeni dil kodu yazıp **+ Dil** (eksik metinler tabloya eklenir); her satırda kimlik, kaynak metin ve çeviri; eksikler sarı, **Yalnız eksikler** süzer.
  - **Film şeridi:** canlı önizlemede oynanan oyunun seçim anları ekranın içinde. **Dallar** listesinden dal değiştirilir. **Anlar** listesinde bir ana tıklayınca önizleme o ana gider ve durur. **Bu anda** bölümünde diğer seçenekler **Bunu dene** düğmeleridir: yeni dal açılır, eski dalın kalan girdileri arka planda yeniden oynanır. **Karşılaştır** iki dalın ilk farkını ve seçimlerin etkisini yazar. **Hiç denenmemiş seçimler**, oynanan düğümlerde hiçbir dalda seçilmemiş seçenekleri listeler. **Kaynağa git** diyalogda o düğümü açar.
- **Ara laf:** karakterin kendi kendine söylediği kısa sözler. Bir diyalog yaz (senaryoda alt alta: `== a` / `Of, dizlerim.` / `-> b` …; giriş satırından `->` zinciri), seviye ekranında nesnenin panelinde **Ara laf** olarak seç (kayıt `bark ad @dialogue.x`). Oyuncu yakındayken karakter 6 saniyede bir 3 saniye konuşur, baloncuk başının üstündedir; konuşma ya da ekran açıkken susar. Oyunun durumuna girmez, geri sarma bozulmaz.
- **Değerler (önizleme):** alt paneldeki **Değerler** sekmesi canlı önizlemedeki oyunun bayraklarını (tıkla aç/kapat), değerlerini (− +), eşyalarını (− +) ve oynanış sayaçlarını (ölüm, yükleme … − +) gösterir; koşullu dalları denemek için değiştirilir. Bayrağa ya da değere sağ tık: **Bütün kayıtlarda ortak olsun** (∞ işareti).
- **Akıllı cevaplar ve resim:** seçili satırın panelinde **Akıllı cevaplar** bölümü koşullu karşılıkları ekler, **Resim** yakından bakılan görseli seçer. Diyalog panelindeki **Defterin notları bu diyalogdan** karakterin günlüğünün kaynağını belirler.
- **Durum ve not:** panelde her düğümün **Durum**u (taslak, gözden geçir, tamam: kartın solunda renkli şerit) ve **Not**u (başlıkta ✎) vardır; oyunu etkilemez.
- **Görünüş** (diyalog panelinde, bütün diyaloglar için): **Kutu görseli** listeden bir görsel seçilir; editör onu keser: görseldeki en büyük opak bölge kutu, ikincisi isim etiketi olur, soluk eskiz izleri ve balon kuyruğu atılır (`<ad>_kutu`, `<ad>_isim`). **(çizilmiş panel)** eski görünüme döner. **Büyük portre** düğmesi portreyi kutunun üstüne alır. **Konuşanın portresi** diyalogun konuşanına portre görseli verir.

### Sinematik

Ara sahnenin bütün işi tek ekranda: üstte sahne seçici ve oynatma düğmeleri, ortada tuval, sağda seçilenin özellikleri, altta zaman çizelgesi.

**Yeni sahne.** **Yeni sahne** düğmesi beş başlangıç sunar: boş, **Açılış** (derinlikli gökyüzü, başlık, kararma), **Oda sahnesi** (açık odada yürüyüş ve alt yazı), **Son** (kapanış kartları) ve **Menü arkası** (dönen canlı fon). Seviye ekranında odanın panelindeki **+ Bu odaya ara sahne** odaya bağlı bir sahne açar.

**Katmanlar ve hareket**

- Katman eklemek için görseli, animasyonu ya da sesi sol listeden tuvale bırak, PNG'yi Explorer'dan bırak ya da **+ Katman**'ı kullan (görsel, animasyon, renk, yazı).
- Tuvalde katmana tıkla: sürükleyince taşınır, köşesinden boyutlanır, üstündeki tutamaçla döner. Shift ile sürüklersen katmanın bütün hareketi birlikte kayar, Alt yapışmayı kapatır. Ok tuşları 1, Shift ile 10 piksel iter. Üst üste katmanlarda yeniden tıklamak alttakini seçer.
- **Hareket iki adımdır:** oynatma başını başka bir ana götür ve katmanı yeni yerine sürükle. O anda bir anahtar oluşur, iki anahtarın arası yumuşak geçer. Yer, ölçek, dönüş, görünürlük, en ve boy ayrı ayrı anahtarlanır: soldurmak hareketi bozmaz.
- Anahtarın **geçişi** (düz, yavaş başla, yavaş bitir, yumuşak, bekle) sağ panelde ya da anahtara sağ tıkla değişir.
- **Kamerayla %** katmanın kamerayla ne kadar kaydığıdır: 100 kamerayla birlikte, 30 uzak bir dağ gibi az, 0 hiç. **Döşe** görseli yan yana tekrarlar (yürüyen bulut, akan su). **Başlar / Biter** katmanın göründüğü aralıktır (çizelgede çubuğun iki ucu).
- Katmanın sırası: sağ tık → **Öne al / Arkaya al**.

**Kamera.** Çizelgede **Kamera** satırını seç: tuvali sürükleyince kamera o anda oraya bakar, **Yakınlık %** yaklaştırır. Oynatma başı başka bir andayken değiştirdiğin değer o ana ikinci bir durak koyar; kamera ikisinin arasında kendisi gider. Oda sahnesinde kamera bir nesneyi ya da oyuncuyu izleyebilir (**Kime bakar**).

**İşaretler.** **+ İşaret** oynatma başının durduğu ana ekler. Her işaret kendi satırında durur, sürüklenerek taşınır, süresi olanların sağ kenarı uzatılır:

| Grup | İşaretler |
|---|---|
| Ses | Ses, müzik, ortam sesi (`none` susturur) |
| Yazı | Alt yazı (konuşanıyla), konuşma (diyalog), seçim |
| Oyun | Olay, bayrak, değer, eşya ver/al, görev, oda değiştir |
| Oyuncular | Yürüt, döndür, animasyon, göster, gizle, efekt |
| Akış | Yer imi, atla, tuş bekle, sarsıntı |

**Seçim** sahneyi durdurur; her seçenek bir **yer imine** gider, böylece sahne içinde dallanma kurulur. Süresi 0 olan alt yazı oyuncu tuşa basana kadar bekler.

**Oda sahnesi.** Üstteki **Kamera | Oda** düğmeleri görünümü değiştirir. **Oda** görünümünde odanın tamamı görünür: bir nesneye, yaratığa ya da oyuncuya tıkla, boş yere sağ tıkla → **Buraya yürüsün**. Yürüyüşün hedefi ve kameranın baktığı yer sürüklenir. Nesnenin adını Seviye'de değiştirirsen sahnedeki adı da değişir.

**Zaman çizelgesi.** Cetvele tıklamak oynatma başını taşır. Tekerlek satırları, Shift + tekerlek zamanı kaydırır; Ctrl + tekerlek yakınlaştırır. Katman satırına çift tık o ana anahtar koyar. Sahnenin sonu sağdaki çizgidir, sürüklenir. Cetvele sağ tık: yer imi koy, sahne burada bitsin, sona gelince buraya dönsün.

**Kısayollar:** Boşluk oynat/durdur, Home/End, ←/→ 0,1 sn (Shift ile 1 sn), K anahtar koy, Delete, Ctrl+D, Ctrl+C/V (anahtar, işaret, katman), Ctrl+Z/Y.

**Denemek.** Oynat düğmesi sahneyi tuvalde oynatır. **Oyunda izle** gerçek oyunda, oynatma başından başlatır: ses, konuşma ve seçimler çalışır. Alt yazının kutusu ve "geçmek için" yazısı **UI/UX → Ara sahne yazısı** ile değişir.

### Ses

Ses rolü bir odanın bütün sesini tek ekranda kurar.

- **Kütüphane (sol):** her ses bir satır: ▶ dinle, uzunluk, mono/stereo ve küçük dalga biçimi. **+ Ses içeri al** ya da dosyaları ekrana bırak (WAV/OGG; ad Türkçe harfsiz yazılır, `Kapı gıcırtısı.wav` → `sound.kapi_gicirtisi`). **■ Durdur** dinlemeyi keser.
- **Seçili ses:** büyük dalga biçimi, Dinle/Durdur ve **kullanıldığı yerler** (oda kayıtları, adım sesi tablosu, oyun kodundaki `SOUND_X`).
- **Oda sesi:** oda seç; **Müzik** ve **Ortam sesi** listeden (`(yok)` kaydı siler; susturmak için oda dosyasına `music none`). **+ Gerilim katmanı** müziğe gerilim %50'yi geçince açılan katman ekler (kovalamada duyulur); katmanın sesi ve eşiği satırında değişir, **Bu katmanı sil** kaldırır. **Adım zemini** odanın zeminini seçer.
- **Adım sesleri:** her zemin için ses; **+ Zemin** yeni zemini seçili sesle ekler.
- **Karıştırıcı:** dört kanalın varsayılan düzeyi (ayar dosyasına; önizlemede hemen duyulur).
- **Tempo** (seçili ses müzikse): vuruş/dk ve ölçüde vuruş; 0 kaydı siler.
- **Çeşitleme** (seçili ses efektse): perde ± % ve ses − %; **+ Çeşit ses** her çalışta yerine çalabilecek ses ekler, **Bu çeşidi çıkar** kaldırır.
- **Konumlu sesler** (oda sesinde): küçük oda haritasında her ses bir nokta, noktalı halka duyulduğu alan; noktayı sürükle-bırak taşır. Satırlarda ses, yarıçap ve sil; **+ Konumlu ses** seçili sesi oda ortasına koyar.

### Yazılımcı

Yazılımcı rolü oyunun kodunu yazar ve ayıklar; sağdaki önizleme oyunu girişinden çalıştırır.

- **Kod:** üstte **Kod** sekmesi; dosya seçilir (`main.magc`, C girişte `src/game/*.c|h`). **Kaydet** ya da **Ctrl+S** yazar ve denetler; önizleme yeni kodla sürer. Tab dört boşluk koyar.
- **Yazarken öneri:** iki harften sonra liste açılır: motor fonksiyonları, sabitler, projendeki eşya, ses, oda, bayrak adları ve dosyandaki adlar; yanında kısa açıklaması durur. **Enter** ya da **Tab** yazar, **↑ ↓** gezer, **Esc** kapatır, **Ctrl+Boşluk** elle açar. Parantez açılınca fonksiyonun parametreleri görünür. **Ctrl+Z** kod alanının içinde yazdığını geri alır.
- **Hatalar:** derleme hatası satırıyla listelenir, satır kırmızı olur; tıklayınca o satıra gidilir. Çalışırken çıkan betik hatası da burada. C girişte **Derle** arka planda DLL'i derler; derleyicinin hataları satırlarıyla gelir.
- **Dünya:** oyunun bütün değerleri, son değişimleri ve nedenleri (Test rolündeki panelin aynısı; bkz. Test).
- **Hata ayıkla:** satır numarasının yanına tıkla: kesme noktası (kırmızı nokta). O satır çalışınca önizleme o karede durur, satır sarı olur; o karede çalışan satırlar değerleriyle listelenir (tıkla: satıra git). **Devam** sürdürür, **Bir kare** ilerletir. Betiğin genel değişkenleri, oyun değerleri (bayraklar, değerler) ve `Watch` canlı görünür.
- **API:** motor fonksiyonlarını ara (ad, konu ya da açıklama); seçince imza, açıklama, parametreler ve örnek; **İmlece ekle** örneği koda koyar.
- **Şablonlar:** hazır olaylar (eşya alınınca, kilitli kapı, düşman ölünce, alana girince, odaya geç, ara sahne) projenin eşya/oda/ses adlarıyla dosyanın sonuna eklenir; sonra seviye ekranında bir nesneye bağlanır.
- **Kod haritası (varsayılan):** kod burada yazılmak zorunda değil. Sağdaki oyunda (önizleme) bir nesneye ya da oyuncuya tıkla (üzerine gelince adı görünür) ya da soldaki listeden seç: odalara göre nesneler, oyuncu, karakterler, eşyalar, diyaloglar, sesler, ekranlar ve koddaki olaylar. Ortadaki kartta bağlı olaylar ("kullanılınca → SandikKullan"): tıklayınca kod dışarıdaki editörde (Visual Studio, VS Code, Not Defteri; üstte seçilir) o satırda açılır; **Göster** kodu kartta salt okunur gösterir, **Burada** editörün kendi kod alanında açar. Olayı olmayana **+ kullanılınca / girince ... olayı ekle**: olay koda eklenir, nesneye bağlanır, dışarıda açılır. **Kodda geçtiği yerler** nesnenin adının geçtiği bütün satırlar (tıkla: dışarıda o satır). Başka odadaki nesne için **Bu odayı önizlemede aç**.
- **Nesneler** sekmesi (kod alanının yanında): aynı liste, olaylara git ve **VS**.
- **Visual Studio'da aç:** dosya, imlecin satırında Visual Studio'da açılır (yanındaki ▾ ile VS Code ya da Not Defteri seçilir; tercih saklanır; seviye ekranındaki "Koda git" de bunu kullanır). Dışarıda kaydedince bu ekran dosyayı kendiliğinden yeniden okur.

### Test

Test rolü oyunu botlara oynatır: botlar bir oyuncu gibi yürür, kapılardan geçer, nesneleri kullanır, konuşmada seçenek seçer, dövüşür. Solda botların ayarları, sağda altı sekme vardır: **Bulgular, Hatalar, Kurallar, Kapsama, Rota, Dünya**.

- **Botlar:** deneme sayısı, süre, çekirdek, ilk tohum ve ayar profili; **Botları başlat**. Her çekirdekte editörün kendisi işçi olarak oyunu ekransız oynar (oyunun kendi kodu: `main.magc` ya da derlenmiş C DLL'i). İlerleme, bulgu ve çökme sayısı, hız görünür. **Çizimi de dene** iki saniyede bir kare çizdirir: çizim hatası ve çizim süresi de ölçülür. Donan bir bot (bir dakika ses vermeyen) durdurulur ve bulgu olur; **Durdur** o ana kadar gelen sonucu saklar.
- **Kişilik:** *Karışık* rastgele gezer; *Keşifçi* görülmemiş yere gider; *Tamamlayıcı* her şeyi kullanır, bütün cevapları dener; *Hızlı* koşar, konuşmayı geçer; *Dövüşçü* düşman arar; *Kaotik* tuşlara rastgele basar. *Hepsi* seçiliyken tohumlar kişiliklere sırayla dağılır. Bütün kişilikler yolu odanın engellerine bakarak bulur, alçak duvarın üstünden atılır, kilitli kapı için anahtar arar.
- **Hedef:** bir koşul (şu odadayken, görev bitti, eşya var …). Bot oraya varınca deneme biter; varan deneme sayısı ve en hızlısı solda yazar, yolu **Rota** sekmesindedir.
- **Uç durumlarla:** açıkken her ikinci deneme oyunu zor bir hâlden başlatır: can 1, boş ya da ağzına kadar dolu çanta, bütün bayraklar açık, rastgele değerler, rastgele oda, arada kaydedip yükleme. "Bu hiç olmaz" sandığın hâller böyle bulunur. Kaydet–yükle denemesinde yüklenen oyun kaydedilenle aynı değilse (oda, yer, can, bayrak, değer, eşya, görev) bulgu olur. Kapsama ve rota yalnız oyuncunun da varabileceği hâllerden sayılır.
- **Önizlemede izle:** tek bot gözünün önünde oynar (ilk tohum, seçili kişilik). Durdurunca oyun olduğu yerde kalır, oradan sen oynarsın.
- **Bulgular:** kural ihlali (`Expect`), hata kanalına düşen hata, takılma (10 sn ilerleyemedi), kapanmayan konuşma/mini oyun/ekran ve çökme. Açık bir ekran (menü, gün sonu) ya da belge okuyucu takılma sayılmaz: bot ekranın düğmelerinden birine tıklar ya da okuyucuyu kapatır. Her bulgu tohum ve anıyla gelir; aynı tohum aynı oyunu oynar. **Önizlemede aç** o tohumu o ana kadar oynatıp önizlemede durdurur (geri sar, kare kare ilerle). **+ Teste ekle** bulguyu gerileme testlerine (`tests/bots.mag`) yazar.
- **Hatalar (Hata Merkezi):** botların bulduğu, önizlemede oynarken bozulan kurallar ve oyuncuların çökme kayıtları burada birikir ve sen kapatana kadar durur (`tests/issues.mag`: dosya projede olduğu için ekip aynı listeyi görür). Aynı hata bir kez yazılır, kaç kez ve en son ne zaman çıktığı görünür. Seçince: **▶ Önizlemede aç**, **Seviyede göster**, **Yeniden dene** (aynı tohum bir kez daha oynanır; hata çıkmazsa satır "düzeldi mi?" der), **+ Teste ekle**, durum ve not. *Düzeldi* denen hata yeniden çıkarsa "Yeniden çıktı" olur; *Bilerek böyle* denen bir daha uyarmaz.
- **Kurallar:** oyunda hep tutması gerekenleri kod yazmadan söylersin: "Jale teslim olmadan depodan çıkılmaz", "Anahtar bir kez alınınca kaybolmaz", "Son sahneye en az bir oynanışta ulaşılır". **+ Kural ekle** türü sorar (şu varken bu da olmalı, odaya girince, odadan çıkınca, asla, en çok bir kez, bozulmasın, belli sürede, en az bir oynanışta); koşullar listeden seçilir, **Şu varsa sorma** istisnadır. Botlar ve önizlemede oynarken editör her adımda denetler; oyunun kendisine girmez (`tests/rules.mag`). Koşuldaki oda ya da eşya projede yoksa kural kırmızı olur; içeriğin adı değişince kural da değişir. Ctrl+Z geri alır.
- **Kapsama:** botların hangi odayı, konuşma kartını, seçeneği, olayı, eşyayı, görevi, etkileşimi, sinematiği ve ekranı gördüğü; önce hiç görülmeyenler. Çok denemede de çıkmayan yer büyük olasılıkla erişilmezdir. Çift tık (ya da **Yerine git**) onu kendi ekranında açar; **Botların hedefi yap** oraya varan yolu arattırır. **Süreler** her odanın adım ve çizim süresidir; kırmızı, karenin süresine (16,7 ms) yaklaşan yer. Aynı sonuç Senarist tuvalinde de görünür: **Kapsama** düğmesi (ya da sağ tık) her kartın kaç denemede görüldüğünü, seçeneklerin kaç kez seçildiğini yazar.
- **Rota:** hedefe en hızlı varan botun geçtiği odalar ve ısı haritasının üstünde yolu (yeşil giriş, kırmızı çıkış). "En hızlı" botların bulduğudur; oyuncu daha kısasını bulabilir. **▶ Bu yolu önizlemede izle**.
- **Dünya:** önizlemede oynanan oyunun o anki bütün değerleri: oda, can, bayraklar, sayılar, eşyalar, görevler, statlar. Her satırda değerin en son ne zaman ve **neden** değiştiği yazar ("sandık kullanılınca → Al (main:12)", "Konuşma jale: 'Para ver'"). Satıra tıklayınca bütün geçmişi açılır; geçmişteki satıra tıklayınca önizleme **değişmeden hemen önceki ana** gider ve durur, oradan kare kare ilerlersin. Sağ tık **Nedenin yerini aç** (betik satırı, konuşma, sinematik) ve **Kim yazıyor, kim okuyor** (o bayrağın ya da sayının geçtiği bütün yerler) der. Değer buradan değiştirilir (bayrağa tıkla, − / +, Shift ile onar onar): "param olsaydı ne olurdu" diye denemek için; oyun o değerle sürer. **Akış** görünümü olayları ve değişiklikleri sırayla gösterir. Aynı panel Yazılımcı'da da vardır (**Dünya** sekmesi).
- **Gerileme testleri:** kayıtlı tohumlar **Hepsini dene** ile yeniden oynanır; ✓ bulgu yok, ✗ bulgu sürüyor.
- **Isı haritası:** botların odada nerede dolaştığı; **Seviye ekranında göster** seviye ekranındaki Isı'yı açar (`build/bots/heat_<oda>.png`).
- **Yürüyen botlar:** Seviye Tasarımcısı'nın üstündeki **Botlar** düğmesi son denemelerin izlerini odanın üstünde çizer (her kişiliğin rengi ayrı) ve botları o yolda yürütür; hedefe en hızlı varan yol kalındır. Kırmızı çizgili yer oyuncunun **şu an ulaşamadığı** yerdir, kırmızı kutu yanına gidilemeyen nesne ya da kapıdır (önizlemede o oda açıkken; bir kapıyı açınca ya da sandığı itince yenilenir).
- **Seviyede göster:** bir bulguyu seçip bu düğmeye basınca önizleme bulgunun anına gider, Seviye Tasarımcısı o odada açılır, oyuncunun yerine en yakın nesne seçili ve ısı haritası açık gelir (iki tık).
- Kurallar sekmesinin yetmediği yerde kodda `Expect(koşul, "metin")` yaz: botlar onu da her adımda denetler.
- **Sorunların dili:** sorun, bulgu ve hata iletileri ne olduğunu ve ne yapılacağını Türkçe söyler; çevirisi olmayan motor iletisi olduğu gibi görünür.
- **Arayüz oyunları:** oyun `ClickArea`, `Button` ya da UI düğmeleriyle tıklanabilir alan bildirdiyse bot bunlardan birine tıklar; az tıklananı seçer, böylece ekranlar arasında ilerler (kart oyunu baştan sona oynanır). Önceden tıklanacak alan olan oyunda 60 sn hiç alan kalmazsa "takılma" bulgusudur.
- **Oyuncu kayıtları:** test edenlerin `.magtest` dosyalarını editöre bırak (her rolde; projenin `playtest/` klasörüne kopyalanır). Test ekranında oturum, ölüm, takılma ve bırakma sayıları ile odalar (sorunlu oda önce) görünür. Bir odaya tıklayınca Seviye Tasarımcısı o odada açılır, sorunun yerine en yakın nesne seçili gelir ve **Isı** açıkken tuvalde işaretler çizilir: kırmızı × ölüm, sarı kare takılma, mavi kare bırakma, soluk mavi noktalar oyuncunun dolaştığı yerler.
- **Ses kanalları:** aynı anda 32 ses; dolunca yeni tek seferlik ses en eskisinin yerini alır (hızlı tıklamada ses kaybolmaz; botlar buldu).

### Yapay zekâya sormak: paket

Motorun içinde yapay zekâ yoktur ve motor hiçbir yere bir şey göndermez. Bir sorunu dışarıdaki bir yapay zekâya sormak istersen, sorunun bütün verisini tek metinde toplar; sen kopyalayıp yapıştırırsın.

- **Nereden:** sağ tık → **Yapay zekâ için paketle…** Bot bulgusunda, Hatalar'daki kayıtta, Sorunlar penceresindeki satırda, seviyedeki nesne ve yaratıkta, varlık listesinde, Dünya'nın Akış satırında (o an) ve Yazılımcı'nın nesne kartında vardır.
- **İçinde ne var:** ne olduğu, nasıl tekrarlanacağı (tohum, kişilik, saniye), oyunun o anki hâli (oda, can, bayraklar, sayılar, çanta, görevler), son olaylar ve nedenleri, ilgili fonksiyonların tam kodu, ilgili dosyalar, kodda geçen motor fonksiyonlarının açıklaması ve aynı bilginin JSON'u. Bulguda önce o an önizlemede oynatılır, sonra paket yazılır.
- **Ne gideceğini görürsün:** pencere metnin tamamını gösterir. Göndermek istemediğin parçayı (ör. **İlgili dosyalar**) düğmesinden kapat. Bilgisayarının klasör yolları metne girmez.
- **Kopyala ve kaydet:** metin panoya gider, `build/ai/<zaman>.md` ve `.json` olarak da yazılır. Üstteki kutuya sorunu yazarsan metnin başına eklenir.

### Canlı önizleme

Oyun rol ekranında sürekli çalışır ve düzenlemeyi kilitlemez.

- **Kendiliğinden yenilenme.** Bir dosya değişince önizleme yenilenir; oyuncu aynı odada, aynı yerde kalır. Değişikliğin editörde ya da başka bir programda yapılması fark etmez. Kaydedilmemiş oda da önizlemede görünür.
- **Düğmeler:** duraklat, kare kare, geri sar (bir saniye), baştan, göz (hız ve görünmeyenler), hoparlör.
- **Oyunun sesi.** Kareye tıklayıp oynarken, tam ekranda, **▶ Buradan oynat** ile konuşma oynarken ve Sinematik rolünde oyunun sesi duyulur: müzik, yankı, seslendirme, her şey. Hoparlör düğmesi kapatır, seçim saklanır. Yavaş ya da hızlı oynatmada, duraklatınca ve bot oynarken ses yoktur.
- **Çözünürlük:** sağdaki seçici oyunun penceresini belirler (1920 × 1080'den 320 × 180'e; piksel oyunlar için küçükler). Seçim saklanır.
- **Klavye.** Oyun oynamak için kareye tıkla; Esc klavyeyi editöre geri verir.
- **Göz simgesi → Başarım:** önizlemenin üstünde kare süresi, çizim çağrısı ve bellek.
- **Oyna'nın yanındaki ok:** projede hem `.magc` hem C girişi varsa oyunun hangisiyle çalışacağı da buradan seçilir.

Önizleme rolün işini gösterir:

| Rol | Önizleme |
|---|---|
| Seviye Tasarımcısı | Seçili odada oyun; oyun kamerası ya da sürükleyerek serbest kamera |
| Animatör | Seçili animasyon tek başına, zemin ızgarasında. Durum düğmesiyle değişir. |
| Senarist | Seçili diyalog oyunun içinde başlar |
| Ses | Odada oyun; çalan sesler ve kanal düzeyleri listelenir |
| UI/UX | Seçili ekran; çözünürlük seçilebilir |
| Yazılımcı, Test | Oyun kendi girişinden başlar |

### Sağ tık menüleri

Her ekranda sağ tık, tıklanan şeyle yapılabilenleri listeler; kısayolu varsa sağda yazar, o an yapılamayan soluk görünür. Sağ tuşu basılı tutup sürüklemek ise görünümü kaydırır.

| Ekran | Neye | Menüde |
|---|---|---|
| Seviye (Nesneler) | Nesne | Kopyala, Yapıştır, Çoğalt, Sil; Görseli değiştir, 90° döndür, Yatay çevir, Öne/Normal/Arkaya; Davranış ekle ▸, Kullanınca… (koda git), Bundan şablon yap; Buradan oyna |
| | Oyuncu | Büyüt, Küçült, Boyu %100 yap; Animatörde aç; Yapıştır, Buradan oyna, Odayı sığdır |
| | Yaratık | Kopyala, Yapıştır, Çoğalt, Sil; Büyüt, Küçült, Boyu %100 yap; Şablonu düzenle, Aynı şablondakilere uygula, Farklarını şablona yaz, Animatörde aç; Davranış ekle ▸; Kaçış durağı ekle, Son durağı sil; Buradan oyna |
| | Şablon (Ekle listesinde) | Odaya yerleştir, Düzenle, Yeniden adlandır, Çoğalt, Sil |
| | Kapı | Götürdüğü odayı aç, Yapıştır, Sil, Buradan oyna |
| | Alan, ışık, parçacık, kamera, bölme duvarı | Kopyala, Yapıştır, Çoğalt, Sil; Çukur yap (alan), Alçak engel yap (bölme duvarı); Buradan oyna |
| | Nesne (devamı) | Kilitle (seçilmesin), Editörde gizle |
| | Boş yer | Kilitleri ve gizlileri kaldır; Yapıştır; Buraya nesne / yaratık ▸ (şablon) / ışık / parçacık / alan / çukur; Buradan bölme duvarı ya da alçak duvar çiz; Oyuncu başlangıcı buraya; Buradan oyna; Odayı sığdır |
| Seviye (Tilemap) | Tuval | Araçlar (Fırça, Dikdörtgen, Doldur, Silgi, Damlalık, Kural), Rastgele boyama, Odayı sığdır |
| Seviye (Dünya) | Oda / bağlantı / boş yer | Aç, Yeniden adlandır, Çoğalt, Bağlantılarını kaldır, Sil / Bağlantıyı kaldır / Buraya yeni oda |
| Senarist | Düğüm | Metni yaz, ▶ Buradan oynat, Seçenek ekle, Giriş düğümü yap, Durum ▸, Kopyala, Yapıştır, Çoğalt, Sil, Çerçeveye al |
| | Çerçeve / boş yer | Başlığı değiştir, Çerçeveyi sil / Buraya yeni düğüm ▸ (tür), Yapıştır, Çerçeve, Otomatik yerleştir, Hepsini sığdır, ▶ Baştan oynat |
| UI | Öğe / boş yer | Çoğalt, Sil, Hizala ▸, (panelde) İçine ekle ▸ / Buraya ekle ▸ (tür, tıklanan yere) |
| Ses | Kütüphanedeki ses | ▶ Dinle, Odanın müziği yap, Odanın ortam sesi yap, Konumlu ses olarak ekle, Yeniden adlandır, Çoğalt, Sil, Bütün sesleri durdur |
| Yazılımcı | Kod alanı | Kes, Kopyala, Yapıştır, Tümünü seç, API'de ara (imleçteki ad), Bu satıra kesme noktası, Kaydet, Denetle |
| Test | Bulgu | ▶ Önizlemede aç, Seviyede göster, + Teste ekle, Yapay zekâ için paketle |
| Her rol | Varlık listesi / veritabanı satırı | Aç, Yeniden adlandır, Çoğalt, Dosyadan yenile (görsel), Nerede kullanılıyor, Yapay zekâ için paketle, Sil |
| | Sorunlar penceresindeki satır | Yerine git, Yapay zekâ için paketle |

### Varlıkları yönetmek: ekle, adlandır, çoğalt, sil

Soldaki **Varlıklar** listesi her rolde aynı biçimde çalışır:

- **Sağ tık** bir varlıkta: Aç, Yeniden adlandır (F2), Çoğalt (Ctrl+D), Sil (Delete). Kısayollar fare listenin üstündeyken çalışır.
- **+** (başlıkta): rolün ekleyebildiği türler: oda, eşya, karakter, şablon, diyalog, görev, ekran, betik dosyası.
- **Ad yazmak:** Adı Türkçe ve boşluklu yazabilirsin; editör kimliğe çevirir ("Mutfak Odası" → `room.mutfak_odasi`) ve pencerede gösterir.
- **Yeniden adlandır:** kimlik, dosya adı ve bütün kullanımlar birlikte değişir: kapılar, diyaloglar, ayarlar, betikteki ve C kodundaki sabit (`ROOM_ODA1` → `ROOM_MUTFAK`).
- **Sil:** pencere varlığın nerede kullanıldığını listeler. Kapı, konuşma, spawn ve ayar satırları gibi bağlantılar varlıkla birlikte silinir (**Bağlantılarıyla sil**). Kod, diyalog ya da odadaki bir nesne kullanıyorsa silme yapılmaz; liste nereden kaldırman gerektiğini gösterir. Dosya Geri Dönüşüm Kutusu'na gider.
- **Nerede kullanılıyor (değişirse ne olur):** sağ tık menüsündeki bu pencere önce özeti yazar ("Değişirse etkilenir: 3 oda, 2 konuşma"), sonra doğrudan kullanan yerleri, en altta **dolaylı etkilenenleri** listeler: görsel → animasyon → şablon → oda, eşya → betikteki olay → o olayı kullanan oda. Satıra tıklayınca oraya gidilir.
- **Dosyadan yenile…** (görselde sağ tık): çizimi dışarıda değiştirdiysen yeni PNG'yi aynı görselin yerine koyar; kullanıldığı her yerde yeni hâli görünür. Boyu değiştiyse hangi animasyon ya da karo setinin karelerini denetlemen gerektiği yazılır. Ctrl+Z eskisine döndürür.
- Veritabanı tablosunda da satıra sağ tık, Delete ve **Sil** düğmesi aynı pencereyi açar.
- Her işlemden sonra altta kısa bir bildirim çıkar. Ctrl+Z (ya da üst çubuktaki geri al oku) işlemin değiştirdiği bütün dosyaları tek adımda geri getirir.

### Ortak geri al ve taslaklar

- **Ortak geri al.** Ctrl+Z ve Ctrl+Y (ya da üst çubuktaki geri al / yinele okları; yapılacak adım yoksa soluk) editörün her yerinde tek bir zinciri kullanır: oda düzenlemesi, içerik düzenlemesi ve dosya işlemleri (yeni içerik, içeri alma, silme, taşıma, bağlama). Bir düğmeyle değişen bütün dosyalar tek adımdır.
- **Taslaklar.** Kaydedilmemiş oda ve içerikler iki saniyede bir `build/editor-drafts/` altına yazılır. Editör beklenmedik biçimde kapanırsa, içerik yeniden açılınca kurtarma önerilir.

### Klasik görünümün araçları

Aşağıdaki işlerin hepsi rol ekranlarında da vardır; klasik görünüm alışkanlık ve karşılaştırma için durur.

- **Sahne düzenleyici.** Nesne ekle, sürükle, çoğalt, hizala, dağıt; çoklu seçim. Kapı, alan ve duvar sahnede çizilir.
- **Bağlantı paneli.** Bir nesnenin olayını koddaki fonksiyona bağlar.
  - "Koda git" ilgili koda atlar.
  - "Adı taşı", olayın adını değiştirince bütün odalardaki bağlantıları günceller.
- **Oynat.** Duraklatıp nesneyi sürükleyebilir ve "Kaynağa yaz" ile konumu dosyaya işleyebilirsin.
- **İçerik ▾.** Yeni oda, eşya ya da karakter; görsel ya da Aseprite içeri al; dosya adını değiştir; kullanımları bul; denetimli sil (kullanılan içerik silinmez).
- **Notlar.** İçeriklere ekip notları eklenir.

### Editör denetimleri

`mag_editor.exe --check-*` komutları editörü pencerede gerçekten çalıştırıp sınar. Bunlar `build.bat` ve CI tarafından kullanılır.

---

## 18. Çizim, başarım ve kapasite

- **Simülasyon ve çizim ayrıdır.** Oyun saniyede 60 adım ilerler; çizim ekranın hızında yapılır. Ekransız çalışmada (testler, botlar) hiç çizim yapılmaz.
- **Kare komut listesi.** Bütün çizim önce bir komut listesine yazılır. Liste yazılımla (CPU) ya da **D3D11** ile çizilir; iki çizici aynı kareyi üretir.
  - D3D11 açılamazsa motor WARP'a, o da olmazsa yazılım çizicisine geçer.
  - Oyunu yazılım çizicisiyle başlatmak için `--software`.
  - D3D11 küçük görselleri (512 pikselden küçük) 2048×2048'lik atlas sayfalarında toplar; art arda çizilen farklı sprite'lar tek çizim çağrısıyla gider (2000 farklı sprite ≈ 3 çağrı). Editörün Ölçüm panelinde `GPU:` satırı çağrı ve sayfa sayısını gösterir.
- **Kapasiteler.** Motor kapasiteyi projenin içeriğinden kendisi hesaplar: en kalabalık odanın kayıt sayısı (yarısı kadar da kodla kurulanlar için pay), eşya, ses ve eylem sayısı. Küçük projede varsayılanlar geçerlidir (128 nesne, 32 eşya).
  - Kodla çok nesne kuruyorsan `project.mag` içine `capacity props 6000` yazarsın. Üst sınırlar: 16 384 nesne, 4096 eşya ve ses, 256 eylem.
  - Sınır aşılırsa açık bir `KAPASITE` hatası verilir, sessizce kesilmez.
  - Bu sınırlar kayda ve geri sarmaya giren oyun durumu içindir: motor her adımda bütün durumu saklayabildiği için boyu baştan bellidir. Durum olmayan veriler (çeviri tablosu gibi) yalnız bellekle sınırlıdır.
  - Diğer sınırlar: 4096 içerik kaydı, 4096 görsel (toplam 2 GiB), 128 animasyon dosyası, oda dosyasında 256 `prop` kaydı, oda ve betik dosyası 1 MiB.
  - Betik: 4096 global değişken, 1024 fonksiyon, 4096 metin.
  - Nesne tutamaçları kapasiteden bağımsızdır; kapasite büyüse de aynı kalır.
- **Ölçek.** Çekirdek simülasyon gerçek zamandan yaklaşık 1400 kat hızlı koşar. Botlar bu hızla binlerce oturum oynar.

---

## 19. Kurallar ve hatalar

API'nin ortak kuralları:

- **Süreler:** Kodda süreler milisaniyedir: `RoomFade(300)`, `Chase(e, 20000)`, `Every(2000, Ad)`. Veri dosyalarında saniye yazılır (`room_fade 0.2`).
- **Oranlar:** Oranlar 0–100 arası tam sayı yüzdedir: `Vignette(30)`, `Darkness(70)`, `Tension(50)`.
- **Hazır seçenekler:** Hazır seçenekler kodda sabittir (`PARTICLES_RAIN`, `TRANSITION_IRIS`); veri dosyalarında adıyla yazılır (`rain`, `iris`).
- **Ölçek:** Oyuncunun boyu `Set(PLAYER, SCALE, x)` ile değişir.

**Hatalar** tek kanaldan gelir:

```c
if (!Room(ROOM_HALL)) { const char* why = Error(); }
```

- **Bildirim:** Her fonksiyon başarısını `bool` ile bildirir; nedeni `Error()` verir.
- **Debug derleme:** Hata ekranın altında da yazılır.
- **Betik hataları:** Satır ve sütunuyla `Error()` kanalına ve editörün Sorunlar paneline yazılır.

---

## 20. Derleme ve klasörler

### Komutlar

| Komut | Ne yapar |
|---|---|
| `.\build.bat` | Kataloğu, oyun dilini ve projeyi denetler; bütün testleri Debug ve Release'te paralel çalıştırır; oyunu derler. |
| `.\build.bat --quick` | Değişmeyen testleri atlar. |
| `.\build.bat --example script` | Demoyu oyun diliyle açar. |
| `.\tools\player.bat` | Hazır oynatıcıyı (`build_output\mag_player.exe`) derler. Paketleme bunu kullanır; `editor.bat` ve `build.bat` kendiliğinden çağırır. |
| Editör ⋯ → **Oyunu paketle (dist)** | `<proje>\dist\<oyun>\` altına `<oyun>.exe` ve yalnız oyunun kullandığı `data/` dosyaları; rapor `dist\<oyun>_rapor.txt`. |
| `.\editor.bat` | Editörü derler ve açar, ardından oynatıcıyı hazırlar. |
| `.\catalog.bat` | Katalogdan başlıkları, belgeleri ve `content.h`'yi üretir. |

PowerShell'de komutun başındaki `.\` şarttır.

### Kaza kurtarma

- **Oyunun kodu çökerse editör kapanmaz.** Önizleme durur, "Oyun çöktü" iletisi hatanın yerini (fonksiyon ve satır) yazar. Kodu düzeltip yeniden başlat. Botlar da çöken oyunun yerini bulgu satırında gösterir.
- **Editör çökerse** kaydettiklerin yerindedir, kaydedilmemiş oda ve içerik taslağı bir sonraki açılışta önerilir. Rapor: ⋯ → **Hata raporları klasörü**.
- **Otomatik yedekler:** proje açılınca ve çalışırken 20 dakikada bir kendiliğinden yedeklenir; hiçbir şey değişmediyse yeni yedek yazılmaz, aynı dosya iki kez yer kaplamaz. Son 24 saatin hepsi, 30 gün boyunca günde bir, 26 hafta boyunca haftada bir, sonra ayda bir yedek kalır.
- **Geri dönmek:** ⋯ → **Yedekler…** Solda tarih seç, sağda o günden bugüne değişen dosyalar görünür. Yanındaki **Geri getir** yalnız o dosyayı, **Hepsini bu hâle döndür** bütün projeyi eski hâline getirir. Geri getirmeden önceki hâl de yedeklenir; Ctrl+Z ile de dönülür. Sonradan eklediğin dosyalar silinmez.
- **Şimdi yedekle:** büyük bir değişiklikten önce elle yedek al; elle alınan yedek hiç silinmez.
- **Proje açılmıyorsa** (`project.mag` bozulduysa) başlangıç ekranında yedekler penceresi kendiliğinden gelir.
- Yedekler bu bilgisayardadır (`%LOCALAPPDATA%\MagEngine\yedek`). Disk bozulmasına karşı projeyi ayrıca başka bir yerde de sakla.

### Paketleme

Editörün ⋯ menüsünde **Oyunu paketle (dist)** oyunu başkasına verilecek tek klasöre çıkarır. Önce denetler: kaydedilmemiş oda ya da Sorunlar panelinde hata varsa paket üretilmez.

- Pakete girenler: `project.mag`, projedeki her içerik dosyası, betiklerin `include` ettiği dosyalar, odaların `tiles` kaydındaki tilemap dosyaları, yazı tiplerinin TTF dosyaları, çeviriler (`data/lang/*.tsv`), oyun adıyla oynatıcı (`<oyun>.exe`).
- Dışarıda kalanlar: lore (yazar notu; paketteki proje listesinden de çıkar), `.editor/` klasörü, projede kullanılmayan dosyalar.
- Rapor her dosyanın neden pakette olduğunu ya da neden dışarıda kaldığını ve boyunu yazar.
- Yalnız oyun diliyle (`.magc`) yazılan projeler paketlenir; C girişi `build.bat` ile derlenir.

### Kaynak klasörleri

| Klasör | İçerik |
|---|---|
| `src/engine/core/` | Motorun çekirdeği: odalar, nesneler, kayıt, anlatı, ses, görünüm … |
| `src/engine/language/` | Oyun dilinin derleyicisi ve sanal makinesi |
| `src/platform/` | Windows penceresi, ses, D3D11 |
| `src/editor/` | Editör, role göre klasörlerde: `common`, `level`, `animation`, `story`, `cinema`, `sound`, `ui`, `code`, `test`, `shell` |
| `tools/` | `project_check`, `bot_run`, `bisect`, `test_run`, `catalog` |
| `tests/` | Her özelliğin testi (`*_tests.c`) |
| `data/` | Demo oyunun verisi |
| `examples/` | Örnek oyunlar ve Aseprite dosyaları |

### Demo

`data/` içindeki demo ofis, koridor ve arena odalarından oluşur. Masayı incele, dolaptan anahtarı al, kilitli kapıdan geç; koridorda mini oyunlar, arenada düşmanlar ve boss vardır. Aynı oyun iki kez yazılmıştır: C ile (`src/game/main_game.c`) ve oyun diliyle (`data/main.magc`).

### Diğer belgeler

| Belge | İçerik |
|---|---|
| [`KILAVUZ.md`](KILAVUZ.md) | Kullanım kılavuzu: ilk oyun, "nasıl yaparım" tabloları, sorun giderme |
| `docs/reference/functions.md` | Fonksiyon listesi ve parametreleri |
| `docs/reference/language_bindings.md` | Oyun dilinin bağları |
| `docs/motor/` | Motorun iç yapısı (geliştiriciler için) |
