# 15 — Sürümlü yerleşim yükleyicisi

## Ayrım

`src/platform/win32_data.c`, exe yanındaki data dizininden sınırlı boyutta metin
okur. Çalışma klasörüne bağımlı değildir. Mutlak yollar, `..`, gömülü NUL ve
tampona sığmayan dosyalar reddedilir. Dosya adı UTF-8 olarak Windows yoluna
çevrilir; v1 kayıt anahtarları ve adları ASCII'dir. UTF-8 BOM desteklenmez.

`src/engine/core/layout.c` platform çağrısı yapmadan metni ayrıştırır.
`MagParseLayout` önce geçici `MagLayout` yapısını oluşturur; her satırın alan
sayısı, sayı sınırları, isimleri ve sürümü kontrol edilir. `strtol` dönüşünün
son karakteri ve taşma hatası kontrol edildiğinden `100x` veya aşırı büyük
sayılar geçerli veri sayılmaz. Satır numarası tanılamada korunur.

`RoomLayout`, bu tanımın mevcut karakter boyutuna göre yerleşebilirliğini
kontrol eder. Bütün kontroller geçince oda ölçüsü, arka plan, başlangıç ve
prop dizisi tek aşamada yayımlanır. Yayın bölümünde dosya işlemi veya bellek
ayırma yoktur. Tek iş parçacıklı mevcut motorda bu, yarım yüklemeyi önler;
eşzamanlı erişim için bir senkronizasyon garantisi değildir.

## Kimlik ve yaşam süresi

Adlar ayrı 64x32 baytlık dizide tutulur. `LayoutProp` adı geçerli odanın
sayısal prop indeksine çevirir. Sıra değişse bile oyun adı kullanarak doğru
nesneyi bulur. Bu, proje genelinde GUID veya kalıcı kayıt kimliği sistemi
değildir. Oda sıfırlanırken `MagResetLayout` adları mantıksal olarak temizler.

Eski `RoomSize`, `Prop` ve C oda kurucuları çalışmaya devam eder. Mevcut kapı
bağlantıları C fonksiyonlarıdır. Ofis dosyadan yüklenir; diğer odalar, eşya
tanımları ve davranışlar bu küçük pakette taşınmaz.

## Maliyet ve sınırlar

Okuma tamponu 32 KiB'dir; sprite yollarının eklenmesiyle geçici tanım yaklaşık
20 KiB ek yığın belleği kullanır.
Kalıcı adlar yaklaşık 2 KiB'dir. Okuma O(dosya boyutu), ad denetimi O(n²),
yayın O(n), arama O(n); n en çok 64. Kare başına dosya okunmaz.
Gelecekte aynı doğrulanmış tanımı editör önizlemesi ve içerik derleyicisi
kullanabilir. Önceki durum görüntülerinin yeniden oynatılmasında değişmiş
disk dosyasını okumak yerine sürümlü içerik kullanılmalıdır; replay henüz yoktur.

## Doğrulama

`tests/layout_tests.c`: gerçek dosyadan yükleme, adla bulma, ters sırada kayıt,
geçersiz sürüm, yinelenen isim/oda, fazla alan, taşma, yanlış sayı, oda dışı
nesne, dosya kapasitesi, eksik dosya ve oda yaşam süresi.
Mevcut ölçek, kapı, mini oyun ve dövüş örnek testleri de veriyle kurulan ofisten
başlayarak çalışır. Kullanıcı dersindeki API çağrıları aynı yükleyiciyi sınar.
