# 36 — İçerik belgeleri ve rol araçları

> Bu ders teslim edildiği sürümün kapsamını anlatır.

## Dosya sorumlulukları

- `editor_assets.c`: animasyon/metin/UI belgesi, sınırlandırılmış geçmiş, derleme,
  atomik değiştirme, UI şablonundan `.magc` üretimi.
- `editor_notes.c`: projeye bağlı eklemeli not günlüğü ve yerel yazar kimliği.
- `win32_workspace.c` ve rol klasörlerindeki `win32_*.c` parçaları (25.1b'de `win32_workspaces.c`'den
  bölündü, [Ders 40](40-editor-kod-duzeni.md)): ana pencerenin alt pencerelerinde role ait kontroller,
  önizlemeler, fonksiyon önerileri ve not görünümü.
- `editor_runtime.h`: bu parçaları aynı gerçek motor ve derleyiciyle birleştirir.

Runtime API kataloğuna yeni oyun fonksiyonu eklenmedi. Yeni işlemler editöre özeldir;
çıktıları var olan RoomLayout, PlayerAnimation ve Script fonksiyonları tüketir.

## Belge işlemleri

`ExOpen(asset)` manifest indeksindeki `.animag` / `.magc` dosyasını okur. Kaynak,
kaydedilmiş metin ve ilk geçmiş kopyası kurulur. UI şablon başlığı tek başına yeterli
değildir: üstbilgideki değerlerden yeniden üretilen kod ile kaynak da eşleşmelidir.
CRLF/LF farkı tolere edilir. Kod değiştirilmişse form yerine yazılımcı metin alanı açılır.

`ExCommit(text)` önce motor ayrıştırıcısı/derleyicisiyle doğrular; başarılıysa tek geçmiş
kopyası ekler. `ExHistory(redo)` bir önceki/sonraki kopyayı yükler. Başarısız derleme
belgeyi değiştirmez; kullanıcının geçersiz taslağı Win32 metin kutusunda korunur.
Açılıştaki geçersiz kod da düzeltilebilsin diye okunabilir, ancak doğrulanmadan kaydedilemez.

`ExClip(clip,row,column,count,fps,loop,width,height,sheet)` yalnız ilgili sheet/clip
kayıtlarını değiştirir. Diğer klipler, saldırı evreleri, el tutuşları ve ilgisiz yorumlar
korunur. Değiştirilen kaydın satır içi yorumu korunmaz. `ExEvent(clip,frame,id,remove)`
olay ekler/kaldırır; 1 ile 10 gibi kimliklerin önek eşleşmesi karıştırılmaz.

`ExSave()` / `ExAtomic(relative,expected,text)` kaynak metnini diskle karşılaştırır,
geçici dosyaya yazıp flush eder, tekrar karşılaştırır ve MoveFileEx ile değiştirir.
Hata halinde düzenlenen belge korunur. İki denetim arasında dış yazarı engelleyen ağ
kilidi değildir; gerçek LAN eşitlemesi 20. aşamadadır. Crash sonrası kalan geçici dosya
aynı işlem kimliğinde yeni kaydı engelleyebilir; kaynak otomatik silinmez.

## Şablon ve önizleme

`ExUIGenerate(ui,out,cap)` üç panel şablonundan normal `.magc` kodu üretir. Parametreleri
boyut/ölçek/ankraj/renk ve UTF-8 metinlerdir. Metin kaçışları kod içine güvenli yazılır.
Çıktının başındaki form bilgileri hex kodlanmış yorumlardır; runtime derleyici bunları
normal yorum olarak atlar. Derleyici, kaynak ve form için ayrı davranış motorları yoktur.

Panel taşması gerçek MagWidgetAdd kurallarıyla denetlenir. Doğrulama ve çizim geçici
widget durumuyla çalışır, ardından eski durumu geri koyar. Önizleme düğme/slider girdi
fonksiyonlarını çağırmaz; görsel kontrolleri doğrudan hazırlar. Böylece çizim eylem tüketmez.

Animasyon önizlemesi tanımdan satır/sütun/kare seçip gerçek sprite çizicisini çağırır.
Olay karelerini gösterir ama oyun olayını yürütmez. Geçersiz veya eksik PNG için yer
tutucu sunar; kayıtlı kimlik yine zorunludur. PNG mevcutsa gerçek resim boyutu ile klip
sınırları denetlenir. Önbellekte eksik sayılan dosyayı yenilemek için proje yeniden açılır.

`ExCompile(text,error)` motorun MlCompile ve aynı host imzalarını kullanır, scripti
çalıştırmaz. Start/Game imzaları da kontrol edilir. Öneri listesi yalnız dil bağlayıcısındaki
fonksiyonları sunar; açıklamalar `api/catalog.inc` içinden gelir. C örnekleri dil örneği
olarak yeniden üretilmez. Tamamlama yalnız ASCII fonksiyon adı önekine dayanır.

## Notlar

`ExNotesLoad()` / `ExNotesParse(text)` sürümlü günlüğü okur. `ExNoteAdd(asset,name,body,parent)`
güncel dosyayı yeniden okuyup artan sıra ve zaman bilgisiyle yeni kayıt ekler. parent=0
yeni not; başka sıra numarası ilgili nota ek durum/yanıt kaydıdır. İlk yazar değişmez.
Yazar/rol/içerik/gövde korunur; kullanıcı metni komut veya format olarak çalıştırılmaz.
Metin alanları satır sınırını bozamaması için hex UTF-8 saklanır. Bozuk dosya üstüne yazılmaz.

`ExIdentity()` Windows profilinde GUID üretip saklar; görünen ad bu GUID'den ayrıdır.
Bu yerel atıf sağlar, kimlik doğrulama sağlamaz. Tarih UTC görüntülenir; yerel sıralama
artan kayıt numarasıdır. Sunucu sırası, çevrimdışı birleştirme ve not sürüm yönetimi henüz yoktur.

## Maliyet ve çalışan örnek

İçerik geçmişi 65 × 32768 bayt (~2 MiB) sabit kapasitedir. Yeni belge açmak geçmişi sıfırlar;
oda geçmişi ayrıca korunur. Notlar 128 kayıt / 32 KiB arşivle sınırlıdır. Her not eklemede
arşiv okunur ve yeni sürüm yazılır; küçük ekip için başlangıç yaklaşımıdır.

`ExClip(1,4,0,4,12,true,16,24,"@image.hero")` yürüme klibini 12 FPS yapar.
`ExEvent(1,2,0,false)` üçüncü kareye 0 numaralı işareti ekler. Bu işlemlerin gerçek
örnekleri `tests/editor_assets_tests.c` içinde, geçici proje üzerinde çalışır.
`tests/editor_example_tests.c` doğrudan `examples/editor.c` dosyasını derleyerek oyun
bağlantısını sınar. Native `--check-*` modları kontrollerin değişiklik/geri alma/hata
akışını ve gerçek pencere çizimini kaynak dosyalara kaydetmeden doğrular.
