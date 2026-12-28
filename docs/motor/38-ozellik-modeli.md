# 38 — Özellik modeli

Kaynak: `src/engine/core/properties.c`. Test: `tests/properties_tests.c` (54 kontrol).

## Yönlendirme, kopya kural yok

`Get/Set` kendi doğrulama kuralı yazmaz. Her özellik, eski paket fonksiyonuna
yönlendirilir; bu fonksiyonlar artık iç adlarla durur (`MagWalkSpeed`,
`MagPropScale`, `MagEnemyHealth` …, bildirimleri `internal.h` içinde). Böylece
kurallar tek yerde kalır: örneğin `Set(PLAYER, SCALE, s)` hâlâ çarpışma ve oda
sınırı denetimini `MagPlayerScale` içinde yapar.

Tutamaç ayrımı:

| Tutamaç | Değer | Veri |
|---|---|---|
| `PLAYER` | -2 | `mag_player`, dövüş paketinin oyuncu alanları |
| `CAMERA` | -3 | `mag_camera_x/y`, `MagCameraZoom()` |
| nesne | `MagObjectIndex(h) >= 0` | `mag_props`, `mag_objects`, düşmanda `mag_enemies`, davranışta `mag_agents` |

Negatif sabitler geçerli nesne kimlikleriyle çakışmaz; -1 "geçersiz" anlamını korur.

## Sayı türü

Değerler `f32` taşınır. Tam sayı özellikler `roundf` ile yuvarlanır ve aralık
denetiminden sonra `int`'e çevrilir; aralık dışı değer `false`. Renk 24 bit
olduğu için `f32` içinde tam saklanır (2^24'e kadar her tam sayı kesin). Bu,
ileride simülasyonun sabit noktalı `number` türüne geçişinde değişecek tek
dönüşüm noktasıdır.

## Oyun dili

`MlConstant` artık bir `type` alanı taşır (0 = `ML_INT`). `PLAYER` ve `CAMERA`
`ML_OBJECT` türünde sabitlerdir; böylece `object` parametresi alan bütün
fonksiyonlara geçirilebilir, `int` ile `object` karışması derleme hatası olmaya
devam eder. Katalog üreteci `target` adlı parametreleri de `ML_OBJECT` sayar
(`Follow`).

## Kayıt

Yeni durum eklenmedi; `Get/Set` mevcut alanları okur/yazar. Snapshot düzeni ve
`.magsave` biçimi değişmedi.
