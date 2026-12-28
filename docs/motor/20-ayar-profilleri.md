# 20 — Ayar şeması, profiller ve atomik uygulama

Uygulama `src/engine/core/settings.c` içindedir. Dış arayüz yalnız
`Settings(file)` ve `Error()` fonksiyonlarıdır. Kullanıcı örneği:
[Ayar profilleri](../kullanici/README.md).

## Veri ile davranışın ayrılması

`MagSettingSpec` dizisi alan adlarını ve sayısal sınırlarını tutar.
`MagSettings.values` geçici değerler, `present` hangi alanların gerçekten
yazıldığını gösteren bit kümesidir. Böylece yazılmayan değer sıfırla karıştırılmaz.
Bu, ayar şeması için ilk adımdır; bütün motor fonksiyonlarının kataloğu veya
editör bağlayıcısı henüz oluşturulmadı.

`MagSettingValue` renkleri tam altı hex basamak, boolean ve presetleri açık adlar,
sayıları ASCII ondalık olarak okur. Sayı çözümlemesi locale kullanmaz; üs, NaN,
sonsuzluk ve sessiz taşma yolları kabul edilmez. En büyük renk 0xFFFFFF olduğu
için burada float içinde tutulan RGB değerleri de tam temsil edilir.

## İşlem sırası

1. `MagParseSettings` bir dosyayı geçici yapıya çözer. Başlık/sürüm, alan adları,
   tekrarlar, sözdizimi ve sınırlar burada kontrol edilir. Hata dosya/satırla tutulur.
2. `MagLoadSettings` önce üst profili çözer, sonra çocuğun belirtilmiş alanlarını
   üzerine yazar. Dosya başına 4095 bayt içerik, zincir başına en fazla sekiz profil
   kabul edilir. Aynı yolun zincirde tekrarı hata verir; farklı yol yazımlarıyla
   kurulan döngüler de derinlik sınırında durur.
3. `Settings` tüm zincir başarıyla çözülmeden oyun durumuna dokunmaz. Yükleme
   oyuncu/oda kurulmadan önce yapılır. Duruma bağlı boyut kontrolü `Set(PLAYER, SCALE)`
   üzerinden önce gerçekleştirilir; bu fonksiyon başarısızlıkta yazmaz.
4. Ardından önceden doğrulanmış diğer alanlar mevcut kısa API'lerle uygulanır.
   Başlangıç koşulları ve sayısal sınırlar nedeniyle bu çağrılar başarısız olmaz.

Yeni alan eklerken yalnız şemaya ad eklemek yeterli değildir: değer okuyucusu,
uygulama ve hatada değişmezlik testleri de güncellenmelidir. Duruma bağlı yeni
işlem eklenirse tüm başarısızlık kontrolleri ilk yazmadan önce bitmelidir.

## Maliyet ve tekrar oynatma

Sekiz alan üzerinde sabit tarama vardır. İşlem yalnız başlangıçta çalışır;
kare başına ayar dosyası okuması veya bellek ayırması yapılmaz. Özyinelemeli
yükleyici her seviyede yaklaşık 4 KiB metin ve küçük geçici yapılar taşır;
sekiz seviye ile sınırlandırılmıştır. Kendisinin heap tahsisi yoktur.

Dosyalar mevcut `MagReadDataText` üzerinden okunur. Zaman provasında motorun
16 dosyalık ortak içerik önbelleğine katılırlar; bu kapasite animasyon/oda
dosyalarıyla ortaktır. F9 yeni içerik oturumu başlatır, eski A/B girdileri silinir.
Bir oturum içindeki dosya değişikliği mevcut yeniden yürütmeyi değiştirmez.

## Doğrulama

`tests/settings_tests.c` gerçek game/calm profillerini, üç seviyeli devralmayı,
yanlış sürümü, tekrar/eksik alanı, sayısal/renk sınırlarını, eksik üst dosyayı,
döngüyü, derinlik sınırını, yanlış çağrı zamanını ve küçük dünyaya sığmayan
ölçeği kontrol eder. Geçici dosyada okuma sonrası içerik değiştirilerek oturum
sabitlemesi de doğrulanır. Geçici dosya test sonunda silinir.

`examples/ready.c` ve `src/game/main_game.c` aynı profil çağrısını kullanır.
Mevcut oyun ve zaman testleri davranışın önceki ayarlarla eşleşmesini denetler.
