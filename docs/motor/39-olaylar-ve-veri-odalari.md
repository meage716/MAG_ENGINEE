# 39 — Olaylar, veri odaları ve kararlı tutamaç

Kaynaklar: `src/engine/core/v2_state.c` (kalıcı durum), `src/engine/core/v2.c` (davranış). Test: `tests/v2_tests.c`.

## Olay kayıt defteri

`EVENT(Ad)` makrosu fonksiyonu tanımlar ve program başlarken `MagRegisterEvent("Ad", Ad)` çağırır:

- MSVC: `.CRT$XCU` bölümüne fonksiyon işaretçisi yazılır, bağlayıcı `/include` ile atmaz.
- GCC/Clang: `__attribute__((constructor))`.

Defter (`mag_event_defs`, 256 kayıt) süreç boyunca kalır. Yeniden başlatma ve kayıt yükleme onu sıfırlamaz. Kayıt kodlayıcı (`MagEncodeAction`) bir işaretçiyi önce `SaveAction` tablosunda, sonra olay defterinde arar ve **adın 64 bit özetini** yazar. Çözücü aynı özetle fonksiyonu bulur. EVENT olmayan bir işaretçi kayıtta açık hata verir: `CALLBACK IS NOT AN EVENT`.

`ROOM(OFFICE)`, `"ROOM_OFFICE"` adıyla kayıtlı bir olaydır. Veri odası kurulunca `room.office` kimliği `ROOM_OFFICE` adına çevrilir ve bu ad defterde aranır.

## Bağlantılar

```c
typedef struct { bool active; int object,kind,builtin,arg,count,script; i64 last; void (*action)(void); } MagBinding;
```

- 128 yuva. Kalıcı durumdadır (`disk_regions.inc`, `state_regions.inc`); işaretçi kayıtta adla kodlanır.
- `builtin`: 0 kullanıcı olayı, 1 mini oyun (`arg` = mini kimliği), 2 toplanan eşya (`arg` eşya, `count` adet).
- `script >= 0` ise olay betik fonksiyonudur. Doğrulama: parametresiz `void`.

`MagDispatchEvents` her adımda, `Game` çağrılmadan hemen önce çalışır:

1. `ON_USE` bağlantıları `Interact` ile denenir. Kullanım tuşu adımda bir kez tüketilir; ilk uygun bağlantı alır.
2. Diğer olaylar bir **ölçüye** bakar ve yalnız değişim anında tetiklenir:
   - `ON_ENTER` / `ON_EXIT`: alanın `inside` değeri 0→1 / 1→0.
   - `ON_ARRIVE`: `arrived` 0→1.
   - `ON_HURT`: can azaldı.
   - `ON_DEATH`: can ≤ 0 ya da nesne yok oldu.
   - `ON_DONE`: bağlı mini oyunun sonucu "kazandı".
   `last` bağlanma anında doldurulur. Bu yüzden bağlamak geçmiş bir olayı tetiklemez.
3. Veriyle bağlı mini oyunların sonucu tüketilir. Kazanılan kilitlenir, kayıp/iptal yeniden açılır.
4. `ON_USE` bağlantısı olmayan kapılar kullanılınca kendiliğinden geçer.

Oda değişiminde (`MagApplyRoom`) oda nesnelerine (`object >= 0`) bağlı bağlantılar silinir; `PLAYER`, `GAME` ve `ROOM_*` bağlantıları kalır. Oda kapanırken `ON_EXIT`, kurulurken `ON_ENTER` oda bağlantıları çalışır.

`Self()` çalışan bağlantının nesnesidir. İç içe olaylarda önceki değer geri yüklenir.

## Veri odaları

`Room(ROOM_X)` mevcut ertelenmiş geçiş makinesini kullanır. Kurucu her zaman tek bir iç fonksiyondur: `MagDataRoom`, kayıtta `"mag.room"` adıyla tutulur. Hangi odanın kurulacağı `mag_room_next` içindedir. Kapı yapısı (`MagDoor`) hedef odayı `room` alanında taşır. Geçişte kapı eşleştirmesi kurucu **ve** oda kimliğiyle yapılır.

Oda dosyası iki geçişte okunur:

1. `title`, `walls`, `position`, `fade`, `music`: yerleşimden önce.
2. `RoomLayout` (değişmeyen `room`/`prop`/`sprite` kayıtları). Yerleşim ayrıştırıcısı v2 kayıtlarını atlar (`MagRoomExtraRecord`).
3. `door`, `area`, `on`, `spawn`, `mini`, `set`: nesneler kurulduktan sonra, dosya sırasıyla.

Bilinmeyen olay adı hata kanalına yazılır, satır atlanır. Bu sayede aynı oda, olayların yalnız bir kısmını tanımlayan başka bir programda (ders örnekleri, editör) da açılır.

Kod ile kurulan eski oda kurucuları iç arayüzde kaldı: `MagRoomFn`, `MagInRoomFn`, `MagDoorFn`, `MagRoomLayout`. Testler ve editör önizlemesi bunları kullanır.

## Kararlı tutamaç

Kayıt yükleme artık nesne ve iş kimliklerini yeniden numaralandırmaz. Kayıttaki kimlik aynen döner. Sayaç (`mag_object_serial`) en büyük yüklenen kimliğe çekilir. Bu nedenle:

- Oyun durumundaki tamsayı tutamaçları için `SaveObject` / `SaveJob` gerekmez (iç adları testlerde kaldı).
- Betik globallerindeki `object` değerleri olduğu gibi kalır.

## İçerik sabitleri

`project.mag` iki yeni kayıt türü tanır: `value ad` ve `flag ad`. İki yeni içerik türü de eklendi: `template` ve `mini`. Sabit değerleri:

| Tür | Değer |
|---|---|
| room | `-1000 - sıra` (tutamaç alanı: nesneler ≥ 0, PLAYER −2, CAMERA −3, GAME −4) |
| action | `1000 + sıra` (`Play` klipten ayırır) |
| flag | `sıra` (0..511) |
| value | `64 + sıra` |
| diğerleri | aynı türdeki sıra |

Sabitleri `tools/catalog.c` iki yere yazar: `src/game/content.h` (derleme) ve, çalışırken, betik derleyicisinin sabit tablosu (`MagScriptConstants`). Ayar, betik, karakter, görev, diyalog ve senaryo kayıtları sabit üretmez; bunlar `@ad` ya da kendi kimlikleriyle kullanılır.

`Project()` başarıyla yüklenince `MagProjectSetup` eşya, ses, eylem ve mini oyun kayıtlarını sırayla yükler.

## Varsayılan kayıt

Oyun `State` çağırmazsa motor 1 baytlık boş bir durum bildirir ve kayıt araçlarını açar. Böylece disk geçmişi ve `SaveGame` her oyunda çalışır. Bellek içi 60 saniyelik pencereyi deneyen testler `MagForgetState()` ile bu durumu kaldırır.

## Girdi kaydı

`GameInput` tuşları `keys[MAG_KEY_SLOTS]` dizisinde tutar. Eski adlı alanlar (`in.e`, `in.d` ...) birlik (union) ile aynı belleğe bakar. Disk girdi kaydı (`MagDiskInput`) 64 bitlik maskelerle bütün `MagKey` tuşlarını ve hata ayıklama tuşunu saklar. Replay dosyası sürüm 2, `.magsave` arşivi sürüm 4 oldu.
