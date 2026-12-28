# 30 — Derleyici, VM ve işlemsel motor bağlantısı

Bu ders motorun içine bakmak isteyenler içindir. Kullanım için
[31. kullanıcı dersini](../kullanici/README.md) oku.

## Kodun yeri ve sorumluluklar

- `src/engine/language/language.h`: sabit kapasiteler, değer, bytecode, program,
  çalışma durumu ve host sınırı. Kaydedilen değerlerde adres bulunmaz.
- `language.c`: lexer, iki geçişli derleyici, tür denetimi ve stack VM.
- `src/engine/core/script.c`: gerçek motor çağrıları, zamanlı işler, işlemsel
  yürütme ve kullanıcıya açık beş C yardımcısı.
- `api/script_bindings.inc`: dile açılması incelenmiş motor fonksiyonları.
  İmzaları tekrar yazmaz; isimleri seçer.
- `tools/catalog.c`: mevcut katalog imzalarından adapter, tür imzası,
  başvuru ve VM erişim bilgisi üretir.
- `tools/language_check.c`: kaynak kontrolü ve ayrı süreçte olay provası.
- `tests/language_tests.c`: gerçek derleyici ve aynı motor üzerinde testler.

## Kaynaktan komuta

`MlCompile(program, source, host, error)` önce token üretir. Her token kaynak
satırı ve sütununu taşır. Yorum/metin sınırları, kaynak ve token kapasitesi
denetlenir. Derleyici çalışma belleği yalnız derleme sırasında heap'tedir.

İlk geçiş global sabit başlangıçlarını, enumları ve fonksiyon imzalarını
toplar; gövdelerin token aralıklarını bulur. Böylece ileride tanımlanan bir
fonksiyona çağrı mümkündür. İkinci geçiş gövdeleri tür denetimiyle bytecode'a
çevirir. İfade önceliği precedence climbing ile çözülür. Kısa devre ve koşullar
atlama komutlarına; döngüler koşul/gövde/güncelleme atlamalarına dönüşür.

Yereller slot taşır ve sözcüksel kapsamda aranır. Değişken ilk değer ataması
gerçek komuttur; döngüde yerel değişken her girişte yeniden başlatılır.
For içindeki continue güncelleme bölümüne, while içindeki continue koşula gider.
Fonksiyonların tüm dönüş yolları muhafazakâr olarak denetlenir: sonsuz döngü
içinden dönüldüğünü kanıtlamaya çalışmaz. Değer fonksiyonunda açık return yazılır.

Her komutun kaynak konumu vardır. Bytecode dışarıdan yüklenmez; yalnız bu
derleyicinin ürettiği oturum içi program yürütülür. Yabancı bytecode biçimi veya
güvenlik sandbox'ı sağlandığı iddia edilmez.

## Değer ve matematik modeli

`MlValue` bir i64 ve tür etiketi taşır. String ve function değerleri program
havuzuna indeks; object güvenli motor kimliğidir. Kullanıcıya işaretçi açılmaz.
Enumlar int sabit/alias olarak çözülür; ayrı nominal enum türü yoktur.

`number` i64 üzerinde 1000 ölçeklidir. İşlemler taşmadan önce denetlenir;
işaretli taşma veya INT64_MIN / -1 C belirsiz davranışına bırakılmaz.
Sabit sayı çarpma/bölmesinde ara i64 kapasitesi de sınırdır. Kalan ve int bölme
sıfıra doğru kuralları izler. Host f32 dönüşü binde bire kesilir, sonlu/sığan
sonuç şarttır. Bu model native float fiziği yeniden yazmaz.

## Yürütme ve sınırlar

`MlRun` bir entry fonksiyonu çalıştırır. 32 frame'lik yeniden kullanılan
workspace tek engine thread içindir; reentrant çağrı reddedilir. Her frame
yerelleri ve ifade yığınını tutar. Game çağrılarında yeniden heap ayırmaz.
Çağrılacak yeni frame temizlenir; dönülen sonuç üst frame'e taşınır.

Her komut ortak bütçeden bir düşer. ScriptStep'in tüm zamanlı olayları ve Game
aynı 200000 komut bütçesini paylaşır (27.2; ölçüm: Release'te saniyede ~140 milyon komut, bütçenin tamamı ~1,5 ms). Her olay için bütçe sıfırlanarak sınır
aşılamaz. Native fonksiyonun iç çalışma maliyeti ayrı olduğundan bu bir
milisaniye garantisi değildir. Yığın/derinlik/kapasite hataları açıkça döner.

Hata halinde bytecode konumu ve frame zinciri okunur. Yerel/global değerler
4096 baytlık tanıya sığdığı kadar yazılır. Global değerler geri almadan önce
alındığı için hataya yol açan değer görünür; motor durumu daha sonra geri döner.

## Birden çok dosya: include (27.3b)

`MlExpand` derlemeden önce `include "ad"` satırlarını açar: dosyayı `MlHost.read` okur (motorda `MagScriptReadInclude`,
yol `data/` altına göre ya da `@script.kimlik`), her dosya bir kez eklenir, en çok 8 iç içe ve 31 dosya. Çıktı tek
metindir; dosya değişimlerini `#file "ad" SATIR` işaretleri bildirir. Sözcük ayırıcı satır numarasını
`dosya sırası * ML_LINE_FILE + satır` olarak kodlar; ana dosyanın sırası 0 olduğu için tek dosyalı betikte hiçbir
satır numarası değişmez. Hata kaydı (`MlError.file`, `line`) derleme ve çalışma hatasında çözülmüş olarak gelir
(`MlErrorWhere`). Parmak izi açılmış metnin özetidir: include edilen dosya değişince yeniden yükleme bunu görür
(`MlFingerprint`, `MagScriptSwap`). Kaynak en çok 1 MiB'dir (açılmış hâliyle).

## Neden her C fonksiyonu otomatik açılmadı?

İmza üretmek, fonksiyonun yan etkilerini güvenli yapmak değildir. Kaynak
yükleyici yeni bellek tutabilir; disk kaydı geri alınamayan dış etki oluşturur;
C callback'leri ham adres taşır. Bu nedenle tek katalog ve açık izin listesi
birlikte kullanılır. Bilinmeyen pointer türünü jeneratör kabul etmez.

236 scalar/string/opaque-object adapter imzası katalogdan üretilir (27.2: oyun dili birinci dil; en çok 12 argüman). Betiğe açılmayan her fonksiyon gerekçesiyle `api/script_unbound.inc`'te yazılıdır; `tools/catalog --check` gerekçesiz bağsız fonksiyonu reddeder ve derleyici bu fonksiyon çağrılırsa gerekçeyi hataya ekler (`MagScriptExplain`). Kayıt istekleri (`SaveGame`, `LoadGame`, `Checkpoint`) zaten kuyruğa girip adımdan sonra uygulandığı için doğrudan bağlıdır. int/u32
sınır kontrolleri cast'ten önce yapılır. object parametreleri mevcut object,
enemy, trigger isim sözleşmesine göre etiketlenir; yeni API eklerken liste ve
üretilen imza incelenmelidir. Fonksiyon isimleri bir kez whitelist'te bulunur;
parametre imzalarının ikinci elle yazılmış kopyası yoktur.

After/Every/Cancel/Scheduled dört açık uyarlayıcıdır. C callback yerine
parametresiz void betik fonksiyon indeksi alır. Kullanıcı string ile fonksiyon
adı yazmaz; `After(500, Alarm)` çağrısı derleme sırasında kontrol edilir.

## İşlemsel yürütme

ScriptStep veya ScriptEvent öncesi disk snapshot bölgelerinin **canlı** kopyası
ayrı, yeniden kullanılan rollback belleğine alınır. Dosyaya yazılmaz; pointer
alanları aynı süreçteki adresleriyle kalır. Ek olarak tıklama tüketim durumu ve
nesne serial sayacı korunur. Açık izin listesi bu bölgelerin dışındaki kaynak
yükleme/servis yan etkilerine ulaşamaz.

VM hatasında kopya geri yüklenir, tanı korunur ve betik faulted durumuna geçer.
O ScriptStep içindeki önceki olaylar da aynı transaction'a dahildir. Başka C
oyun kodunun önce yaptığı işlemler veya adımın engine saat ilerlemesi geri
alınmaz; sınır sadece betik çağrısıdır. Normal false sonucu VM exception değildir.

Bu ilk güvenilir yöntem kopyalama maliyeti taşır: adım başına kayıt bölgelerinin
boyutuyla orantılıdır. Bellek yeniden kullanılır. Henüz yazma günlüğü/delta
transaction veya JIT yoktur; bunları ölçüm gerekçesiyle ekleyeceğiz.

## Zaman, kayıt ve replay

MlState; globaller, 64 iş, sıra sayacı, etkinlik ve kaynak parmak izini tutar.
İş zamanı integer 60 Hz tick'tir. Aynı vadede oluşturma sırası belirleyicidir.
Başlangıçtaki sıra üst sınırı yakalanır; yeni eklenen iş aynı turda çalışmaz.
Betik kuyruğu C'nin oda yerel kuyruğundan ayrıdır ve Cancel ile yönetilir.

MlState ve MlError hem RAM rollback hem disk snapshot bölgelerine eklendi.
Disk yüklemede türler, string/function indeksleri, bool değerleri, iş sınırları
ve program parmak izi doğrulanır. Global object değerleri mevcut snapshot
nesne yeniden eşlemesiyle yeni kimliklere çevrilir. Yereller çağrı sonunda yoktur;
orta fonksiyondan kayıt/yield olmadığı için yerel bağlantı eşlemesi gerekmez.

Tekrar oynatma digest'ine betik durumu eklendi. Object kimlikleri slotla
normalleştirilir; diskten yüklemenin yeni nesil kimliği üretmesi sahte fark
oluşturmaz. Diğer global değerler ve zamanlı kuyruk karşılaştırmaya katılır.
Detay paneli betik durumundaki ilk ayrılığı SCRIPT STATE olarak işaretler.

Kaynak okuma mevcut oturum cache'ini kullanır. Aynı kaynak yeniden yürütmede
tekrar derlenmez. Program oturum içinde değişirse eski snapshot doğrudan yeni
programa uygulanmaz. Eski stage-6 disk şeması için otomatik göç yoktur.

## Doğrulama

Debug ve Release aynı testleri yürütür: ileri fonksiyon çağrısı, sabit sayı,
enum/string/bool, kısa devre, for/while/break/continue, kapsam, derleme hataları,
runtime taşma/bölme/derinlik/bütçe, RNG/nesne geri alma, olay sırası ve iptal.
Gerçek .magc örneği hareket ve zamanlı puan üretir. Snapshot yüklemesi object
globalini yeniler; geçmişte 60/180 adımlarına gidilir ve yeni dal açılır.
Bu testler bütün mümkün programların doğrulandığı anlamına gelmez.
