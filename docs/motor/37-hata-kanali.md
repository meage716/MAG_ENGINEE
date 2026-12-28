# 37 — Tek hata kanalı

Kaynak: `src/engine/core/errors.c`. Test: `tests/error_channel_tests.c`.
Kullanım: [kullanıcı 38](../kullanici/README.md).

## Tasarım: okuyan, yazmayan kanal

Paketler hata metinlerini eskisi gibi kendi tamponlarında tutar
(`mag_layout_error`, `mag_settings_error`…). Bazı paketler bu tamponu iş akışında
da kullanır; örneğin kayıt servisi `mag_save_error[0]` boşsa varsayılan mesajı
yazar. Bu yüzden kanal tamponlara **hiç yazmaz**; yalnız mevcut sorgu
fonksiyonlarını (`MagLayoutError()` vb., `src/engine/core/internal.h`) okur. Mevcut davranış değişmez.

Her kaynak için üç değer tutulur:

| Alan | Anlamı |
|---|---|
| `seen` | Son okunan metnin 32 bit FNV-1a özeti; 0 = boş |
| `cleared` | `ClearError()` anında görülen özet |
| `order` | Metin en son ne zaman değişti (artan sayaç) |

`MagErrorsObserve()` 17 kaynağı okur. Özet değiştiyse `seen` güncellenir; metin
boş değilse ve okundu sayılan metin değilse `order` yeni sıra numarasını alır.
Metin boşalırsa `cleared` sıfırlanır; aynı hata sonradan yeniden oluşursa tekrar
etkin olur.

`Error()` önce gözlem yapar, sonra `seen != 0 && seen != cleared` olan kaynaklar
arasında `order` değeri en büyük olanı `"PAKET: metin"` biçiminde döndürür.
`ClearError()` her kaynağın `cleared` değerini `seen` yapar.

## Neden adım sonunda gözlem?

`MagSimulate` her 60 Hz adımın sonunda `MagErrorsObserve()` çağırır. Gözlem
yalnız çizimde yapılsaydı, çizimli ve ekransız (`simulation_probe`) çalışmada
iki farklı adımda oluşan hataların sırası farklı çıkabilirdi. Adım sonu gözlem
sırayı simülasyona bağlar. Yine de kanal oyun durumunun parçası değildir:
snapshot'a girmez, yükleme sonrası sıra sayaçları sıfırdan devam eder. Bu yüzden
oyun kuralı `Error()` üzerine kurulmamalıdır.

Sınır: bir paket aynı adım içinde hatasını silip **aynı metni** yeniden yazarsa
kanal bunu yeni hata saymaz (iki gözlem arasında boş hâli görmemiştir).
Farklı metin her zaman yeni hatadır.

## Gösterge

`Engine_ErrorOverlay(bool)` göstergeyi açar/kapatır. `win32_main.c` Debug
derlemede (`NDEBUG` tanımsız) açar; testler ve araçlar varsayılan olarak kapalı
çalışır, bu yüzden piksel karşılaştıran testler etkilenmez.

`Engine_TimeFrame` kayıt satırlarını çizdikten sonra `MagErrorsDraw` çağırır: en
yeni üç etkin hata, sol altta `y = yükseklik - 150 - 22·i` satırlarına
`0xF26B7A` rengiyle yazılır. Satır 127 bayta kısaltılır.

## Maliyet

Gözlem: 17 metin × ortalama uzunluk kadar bayt okuma; ayırma yok. Bir adımda
mikrosaniyeler düzeyinde ve hata yokken çoğu metin boş olduğu için birkaç
karşılaştırmadan ibarettir.

## Test

`tests/error_channel_tests.c` şunları doğrular: paket ön eki; en yeni hatanın
öne geçmesi; `ClearError()` sonrası boş dönüş ve paket metinlerinin korunması;
silinip yeniden oluşan hatanın tekrar görünmesi; `Error()` çağrılmadan adım
sonunda sıralama; göstergenin kapalıyken çizime dokunmaması, açıkken yazması ve
hata yokken hiçbir şey çizmemesi.
