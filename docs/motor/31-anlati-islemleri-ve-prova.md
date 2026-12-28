# 31 — Anlatı tanımları, atomik işlemler ve prova

## Tanım ile durumu ayırma

`narrative_state.h` kapasite ve veri yapılarını; `narrative_data.c` sürümlü UTF-8
okuyucularını; `narrative.c` sorgu/işlem/UI davranışını taşır. Karakter, görev,
düğüm, seçenek, kural ve etki tanımları oturum boyunca değişmez. Yükleme geçici
MnDefinitions üzerinde doğrulanır; hata varsa canlı tanım değiştirilmez.

MnState yalnız oynanış durumudur: açık diyalog/düğüm, sayfa/odak, görev
ilerlemesi, kullanılan seçenekler, son değişimler ve kararlar. RAM ve disk bölge
listelerine eklendi. Tanım metinleri snapshot'a kopyalanmaz; içerik parmak izi
yanlış sürümle yorumlamayı engeller. Sayfa sınırları UTF-8 devam baytına
gelemez; indeksler, görev evreleri ve günlük sınırları yüklemede doğrulanır.

Native Windows kayıt şeması genişledi. Eski kayıtlar için otomatik göç varmış
gibi davranılmamalıdır: bölge/şema ve içerik kontrolü uyuşmazlığı reddeder.
Uzun dal geçmişi önceki kayıt altyapısını kullanır; iki dal sınırı eklenmedi.

## Koşul çalıştırıcısı

MnRule tür/slot/karşılaştırma/beklenen değer/kaynak satırını tutar. MnEvaluate
bütün koşulların gerçek değer ve bool sonuçlarını üretir. Aynı fonksiyon hem
ChoiceAvailable hem Choose hem ChoiceWhy tarafından kullanılır. Açıklama için
ayrı tahmin mantığı yoktur. ALL/ANY birleşimi salt okunur; native oyun
fonksiyonları, rastgelelik veya VM yan etkileri koşullarda çağrılmaz.

Bu model serbest metin lore'un anlamını çıkarmıyor. Kural açıkça tanımlanır.
ChoiceWhy şu anki koşul sonucunu açıklar; tarihsel bir koşulun açıklaması için
önce o zamana gidilir. Her değerlendirme kalıcı dev bir loga yazılmaz.

## Değişimin nedenini izleme

SetFlag, Once, SetValue, AddValue, TakeItem ve UseItem gerçek değişimlerinde
MagNarrativeObserve çağırır. Görev durum/adım değişimleri de aynı yere gider.
Log eski/yeni değer, simülasyon adımı, kaynak satırı ve işlemi tutar. Değer
aynı kaldıysa kayıt üretilmez. 128 kayıtlık halka, en eski kaydı üzerine yazar.
Bulunamayan köken için açıkça 'kayıt tutulmuyor' sonucu verilir.

VM, native çağrıdan önce fonksiyon adını ve bytecode'un kaynak satırını bildirir.
Seçim etkileri diyalog/seçenek, ödüller görev/ödül bağlamına geçer. Doğrudan C
çağrısının kaynak konumu elde yoksa 'game code / source not tracked' yazılır;
uydurulmaz. El ile engine globali yazmak bu gözlemi atlar; public setter kullanılmalı.

ChoiceCauseStep ilk başarısız koşulun bilinen son yazıcısını verir. Bu,
oyundaki bütün nedensellik zincirinin ispatı değildir. Önceki olaylara yeniden
yürütme aracıyla gidilir. Her karakter ilişkisi için ayrı sistem kurulmadı;
ilişkiler şimdilik isimlendirilmiş enum sayaçlarıdır.

## İşlemsel seçenek ve ödül

MnBegin disk durum bölgelerini, tıklama tüketimini ve nesne seri numarasını
yeniden kullanılabilir yedek alana kopyalar. Choose önce güncel koşulları sınar,
sonra etkileri sırasıyla uygular. Biri başarısızsa MnEnd tüm değişiklikleri geri
alır, hata açıklamasını korur. Başarılı işlemde seçenek kullanımı ve semantik
karar kaydı yazılır, hedef düğüme geçilir.

Görev adımı ve son adım ödülleri aynı işlem içindedir. Give kapasiteyi, take
mevcut adedi, add i64 taşmasını kontrol eder. Başarısız son ödül önceki tüketimi
geri alır. Tamamlanmış görev tekrar tamamlanamaz; ödül sayacı bir kez artar.

VM olayının dış işlemi ile seçenek işleminin yedek alanları ayrıdır. Böylece
betik Choose çağırabilir; daha sonraki VM hatası bütün olayı geri alabilir.
Bir native fonksiyonun false dönmesi VM hatası değildir. Oyun kodu gerekli
sonuçları denetlemelidir; bu önceki dil sözleşmesini değiştirmez.

After etkisi yalnız ilişkili ve gerçekten yüklü betiğin parametresiz void
olayını planlar. Hem içerik kontrolünde olay imzası hem çalışma anında betik
parmak izi doğrulanır. Olay aynı anda iç içe VM çalıştırmaz; mevcut iş kuyruğuna
eklenir ve kararlı saat/sıra kurallarını kullanır.

## Giriş, sayfalama ve yeniden yürütme

GameInput artık story_tagged ve story_choice alanlarını içerir. Canlı E
basışından önce seçeneğin kalıcı proje/düğüm/seçenek anahtarından türetilen
64 bit kimliği yakalanır. Aynı karede yön değişimi de hesaba katılır. Kimlik
çakışması içerik yüklemede reddedilir; salt hash teorik evrensel tekillik sağlamaz.

Etiketli sıfır kimlik 'bu girdi bir seçenek değildi' demektir. Yeniden yürütme
bunu sonradan yeni bir seçime çeviremez. Seçim kimliği artık bu düğümde yoksa
veya koşulu bozulduysa uygulanmaz. Yeni karar beklenir. Disk giriş kaydı aynı
alanları taşır ve doğrular. Anlatı durumu gözlem hash'ine/A-B karşılaştırmasına
dahil edildi. Çizim, sorgu ve simülasyon testleri ayrı tutulur.

Metin UTF-8 doğrulanır; satır kaydırma kod noktası sınırını korur. Üç metin satırı
bir sayfa, odaklı tek seçenek ayrı alandır. Neden görünümü ayrıca sayfalanır.
Text temel Türkçe glifleri ve noktalama çizer. Bu genel font shaping veya
bütün Unicode desteği değildir; UI/font mimarisi 10. aşamada genişleyecek.

## Senaryo aracı ve seçim provası

`tools/narrative_validation.c` test komutlarını ayrıştırır. Aynı parser proje
kontrolünde kullanılır. Statik test tanımı 256 komut/32 invariant/3600 adım ile
sınırlı. Invariant'lar dosyadaki yerinden bağımsız olarak başlangıçtan itibaren
geçerlidir; bütün komutlar ve yürütülen her simülasyon adımından sonra sınanır.
İlk ihlal, invariant satırı ve simülasyon adımıyla raporlanır.

MnRunScenario mevcut durumun RAM kopyasında test eder. set/give açık fixture
kurar; başka durumda o anki canlı/replay durumu başlangıçtır. Araç örneğinin
Start/Game bağlantısı demo betiğidir; başka oyuna taşıyan bunu değiştirmelidir.
Eksik seçim WAIT'tir, başarı değildir. choose metin sayfalarını ilerletebilir;
close seçim yapmaz. step konuşma girdisi bekleniyorsa durur.

MnRehearse mevcut düğümün seçeneklerini aynı snapshot'tan ayrı ayrı uygular.
Her seçenekten sonra en fazla 600 adım (CLI 120) ve 256 otomatik metin sayfası
ilerler. Yeni zorunlu seçimde durur. Değişen bayrak/değer/eşya/görevleri raporlar.
Bütün alt dalları veya bütün oyunu önceden hesapladığını iddia etmez.

Her iki araç history/save tekrar bayraklarını ayarlar, yeni geçmiş yazımını ve
motorun disk isteklerini bastırır; sonunda canlı durumu geri yükler. Yeni görsel
belleğini bırakır, nesne serisini korur. C oyununun kullanıcı durumu Remember
ile kayıtlı olmalıdır. Bu native C koduna yönelik genel sandbox değildir;
oyun kendi dosya/ağ işlemini doğrudan yaparsa motor bunu geri alamaz. Prova
aktif bir kayıt servisi veya Game/VM çağrısının içinden başlatılamaz.

## Katalog, içerik ve test bağlantısı

22 kısa API tek katalogdan başlık/belge/örneklere üretilir; 17 bool/sayı/işlem
çağrısı VM'ye açılır. Dönen C metin pointer'ları VM'ye sokulmaz. Toplam bağlayıcı
sayısı 150 normal + 4 özel olaydır. Metin önbelleği yeni içerikler için 32'ye
çıkarıldı; bu dinamik sınırsız önbellek değildir.

Tırnak içindeki sözdizimi karakterlerinin token türünü dikkate almaması
MlIs içinde düzeltildi. Start/Game imza doğrulaması ortak derleyiciye taşındı;
CLI kontrolü ile oyun yükleyicisi artık aynı sözleşmeyi uygular. language_tests
bu iki eski hatayı negatif/pozitif örneklerle kontrol eder.

narrative_tests; salt sorgu, en az üç farklı sonuç, ödül geri alma/tek seferlik
ödül, gecikmiş olay, eski seçim kimliği, sayfa kaydı, bozuk snapshot, invariant'ın
ilk ihlal anı, WAIT, çizimli/ekransız eşleşme, canlı durumu koruyan prova ve gerçek
ReplaySeek akışını sınar. golden.mag gerçek test girdisidir. project_tests yeni
türleri ve quest.base -> quest.document -> dialogue.guard -> scenario.delivery
bağımlılıklarını denetler. Katalog örnekleri derlenir; bütün örneklerin tek başına
rastgele yürütülmesi davranış testi sayılmaz.

Kapasiteler ileride ölçümle büyütülebilir; şu aşamada güvenilir sınırlar ve açık
hatalar tercih edildi. Prova kopya boyutu raporlanır; 1000x iddiası yapılmaz.
