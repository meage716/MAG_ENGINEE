# 29 — Tek API kataloğu ve üretilen sözleşmeler

## Kaynak ve üretilen dosyalar

api/catalog.inc tek düzenlenen kaynaktır. MAG_API satırı scope, C dönüş tipi,
ad, parametre imzası ve insanın okuyacağı sözleşme alanlarını taşır. MAG_MACRO
SaveFunction gibi gerçek C makrolarını ayrı kaydeder; Start/Game callback scope'undadır.
mag.h enum ve veri yapılarını tutar, generated/api_core.h dosyasını içerir.
mag_advanced.h generated/api_advanced.h dosyasını içerir. Fonksiyon bildirimi
artık elle iki farklı yerde yazılmaz. Var olan public imzalar korunmuştur.

C17 tools/catalog.c bu kaynağı metadata dizisi olarak derler. --write ile:

- src/engine/generated/api_core.h ve api_advanced.h;
- docs/reference/functions.md, functions.json ve index.html;
- tests/generated/catalog_examples.inc üretilir.

Normal build önce araç derleyicisini çalıştırır, sonra --check ile beklenen
çıktıyı geçici stream üzerinde yeniden üretip dosyalarla byte byte karşılaştırır.
Stale dosya build'i durdurur; kaynak dosyalar check sırasında değişmez. Yinelenen
isimler, boş zorunlu alanlar, bilinmeyen scope/effect, eksik kaynak/test dosyaları
reddedilir. C derleyicisi parametre ve dönüş tiplerini denetler.

C17 dışında kod üretim çalışma zamanı gerekmez. tools/compiler.bat, build.bat
ve catalog.bat için mevcut Visual Studio keşfini ortaklaştırır. Derleme araçları
oyun exe'sine linklenmez; metin kataloğu runtime RAM yükü oluşturmaz.

## İmza, örnek ve semantik doğrulama

catalog_tests.c her normal fonksiyon için tam tipli volatile fonksiyon işaretçisi
oluşturur ve linkler. Header ile gerçek implementasyon ayrışırsa C derlemesi
hata verir; bildirimi olup implementasyonu olmayan fonksiyon linker'da yakalanır.
Katalogdaki kullanım parçaları ayrı C fonksiyon gövdelerine üretilir. Bu parçalar yalnız
derleme kontrolüdür; yanlış sırayla hepsini rastgele çalıştırmak semantik test
sayılmaz. examples/catalog_recipes.h doğrudan testte içerilir; öğretici tariflerin
beklenen sonuçları gerçek simülasyon üzerinde doğrulanır. Önceki paket testleri
korunur. Metadata'daki test bağlantısı ilgili davranış testini gösterir; otomatik
satır kapsamı veya her hata yolunun kapsandığı anlamına gelmez.

Dokümantasyon alanları halen insan tarafından kaynak kodla uyumlu tutulmalıdır.
Üretici açıklamanın anlamını C gövdesinden kanıtlamaz. Örneğin MiniWon tüketen,
Inside salt sorgu olarak açıkça işaretlenir. Bir implementasyonun yan etkisi
veya sınırı değişirse aynı değişiklikte katalog ve ilgili davranış testi güncellenir.

## Bağlayıcıya hazırlık

JSON schema_version=1 taşır. Her kayıt scope, return_type, arguments, category,
summary, parameter_help, returns, phase, effect, errors, cost, example, source ve
test alanlarına sahiptir. API adı mevcut katalog anahtarıdır. Fonksiyon adını
kırarak değiştirmek gelecekteki bağlayıcı uyumunu da etkiler.

binding_status explicit_vm_subset değerindedir. İncelenmiş çağrıların VM
adaptörleri katalogdan üretilir; editör düğümleri sonraki aşamadadır. Pointer,
callback ve kullanıcı veri bloğu alanları açık uyarlama gerektirir. C adreslerini doğrudan VM'ye vermek
ve bütün C API'sini koşulsuz betiğe açmak doğru değildir. Callback/macro/advanced
ayrımı bu seçimi kolaylaştırır; type/enum tanımlarının otomatik dil dönüşümü
ayrı iş olacaktır.

## Arama ekranı

tools/catalog_page.html şablonuna JSON güvenli biçimde gömülür. <, >, & ve kontrol
karakterleri JSON kaçışlarıyla yazılır; kullanıcı metni DOM'a textContent ile
eklenir. Ağ/CDN bağımlılığı yoktur. Amaç/isim/paket araması Türkçe harfleri
sadeleştirir. Etki filtresi özellikle tüketen sorguların ayrımını görünür kılar.
Panoya yazma desteklenmiyorsa kodu seçerek Ctrl+C alternatifini sunar.

Bu sayfa engine editörü değildir; mevcut motor geliştirmesinin çevrimdışı
başvurusudur. Editorün kod alanı 13. aşamada bu JSON'u tüketebilir.

## Yeni fonksiyon ekleme sırası

1. İşlevi ilgili modülde yaz; hata ve yan etki sözleşmesini açıklaştır.
2. api/catalog.inc içine imza, parametre birimleri, kullanım yeri, sınırlar,
   maliyet ve uygun örnek ekle. Salt sorgu/tüketme ayrımını kontrol et.
3. Gerekli anlamlı davranış testini ekle; kaynak/test yolunu kataloğa bağla.
4. catalog.bat ile çıktıları üret; build.bat --no-run ile Debug/Release kontrol et.

Sadece başlığı veya üretilmiş kitabı düzenlemek çözüm değildir; normal build
bu ayrışmayı reddeder. Dersler kullanıcı ve motor olarak iki katmanda kalır.

7. aşama güncellemesi: açık adapter listesi ve üretilen VM köprüsü eklendi. Güncel sınırlar için [VM dersi](30-derleyici-ve-vm.md).
