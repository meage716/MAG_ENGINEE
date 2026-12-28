# 28 — Dal tablosu, koruma ve v3 arşiv

## Temsil

history_store.c içindeki MagHistory artık iki head yerine 256 MagBranch yuvası
tutar. Dal kimliği yuva+1'dir. branch_count şimdiye kadar ayrılmış kimlik sayısı,
ReplayCount ise alive yuvalarının sayısıdır. Silinen kimlik yeniden kullanılmaz.
MagBranch head, fork_step, parent, alive/locked, ad ve nedeni içerir. Varsayılan
bütçe 256; ReplayLimit ile aşağı çekilebilir. Bu açık, sabit metadata bütçesidir;
otomatik büyüyen veya sınırsız dal tablosu değildir.

Girdi günlüğü değişmedi: düğümler önceki düğüme parent bağlantısıyla gider.
Yeni dal, seçili anın snapshot'ını aynı depth'te bir anchor düğümü olarak ekler;
bu düğümün parent'ı eski düğümün önceki adımıdır. Ortak girdi öneki kopyalanmaz.
Dal parent kimliği ayrı anlam taşır: hangi denemeden türediğini gösterir.

## Oluşturma ve kontrol akışı

MagBranchCreate önce uygun zaman, benzersiz ad ve bütçeyi kontrol eder. Aday
yuvayı kurar ve anchor yazmayı dener. Başarısızsa aktif dal/kimlik sayısı/imleç
değiştirilmez; hata çağırana döner. Başarıda revision artar ve gerekirse yerel
zaman penceresi yeni başlangıca alınır. ReplayFork her zaman yeni kimlik ayırır.

MagHistoryCanStep, oyun Game çağrısından önce korumayı kontrol eder. Referans
korumalıysa otomatik bir dal açar; snapshot alınmadan veya dal bütçesi ayrılmadan
oynanış adımı çalışmaz. SaveGame korunan dalın head'ini yeni anchor ile değiştirmez.
Tek başına zaman araması salt izleme sayılır. Referans koruması motor araçlarının
sözleşmesidir; C'nin doğrudan bellek erişimini engellemez.

Dal yönetimi callback ortasında reddedilir: mag_input doluyken yeni dal, silme,
seçme veya metadata değişikliği yoktur. Bu çağrılar editör/araç katmanına aittir.
Oynanıştan otomatik seçim dalları için 8. aşamada adım sonu istek bağlantısı gerekir.
Kayıt yükleme/seek sürerken de değişiklik kabul edilmez. Salt sorgular serbesttir.

ReplaySelect bir dalı seçip mevcut seek servisinden o dalın başını açmasını ister.
Hata halinde hem RAM durum hem önceki seçili dal geri gelir. ReplaySwap canlı
listede çevrim yapar. F10 ileri, Shift+F10 geri; F8 yeni dal; Shift+F8 koruma.
Eski Remember kullanmayan derslerin sınırlı A/B aracı uyumluluk için kalır.

## Silme ve RAM checkpoint

Aktif, korunan veya yaşayan çocuğu bulunan dal silinemez. Yaprak silmede alive
ve head temizlenir; kaynak düğümler dosyada kalır. Böylece ortak düğümler ve RAM
checkpoint imleçleri bozulmaz. Kompaksiyon/erişilemeyen düğüm temizliği bu pakette
yoktur. Kaydedilen arşiv silinmiş dalın eski girdi baytlarını da taşıyabilir.

RAM checkpoint dal tablosunun kopyasını ve revision değerini tutar. Dal yönetimi
revision değiştirirse eski checkpoint restore reddedilir. Normal head ilerlemesi
revision değiştirmez; aynı çalışma dalındaki deneme noktası davranışı korunur.
Disk yükleme/yeni oturum epoch kontrolü önceki gibi sürer.

## v3 uyumluluk

MagArchiveHeader eski MagArchiveV2 başlığını prefix olarak korur. V3 buna dal
sayısı, bütçe ve tam MagBranch tablosunu ekler. Worker başta yalnız v2 prefix'ini
okur; version'a göre başlık boyutunu belirler. Checksum dosyada gerçekten bulunan
başlık uzunluğuyla hesaplanır. V2 bütünlük kontrolünden sonra iki metadata yuvasına
dönüştürülür; eski kayıtta olmayan parent/reason bilgisi tahmin edilmez.

V3 dal tablosu aynı arşiv checksum'ının içindedir. Günlük indekslendikten sonra
alive/locked değerleri, ayrılmış kimlik sayısı, limitler, metin sonları, benzersiz
adlar, head sınırları, parent'ın önceki yaşayan bir dal olması, fork depth ve
seçili cursor'un dalın atası olması kontrol edilir. Böylece döngülü/bozuk ağaç
commit öncesi reddedilir. Parent bilgisi köken notudur; farklı dalların son
head'leri değişebildiğinden ikisinin aynı düğüm olması şart değildir.

Snapshot şeması değişmedi: doğrudan durum yükleme hâlâ v2 codec ile yapılır.
Eski motor yeni v3 arşivi reddeder. Windows x64 ABI ve aynı içerik gereksinimleri
korunur. BugReport tek dal tablosuyla yakın girdi kuyruğunu paketler.

## Maliyet ve doğrulama

Metadata tablo boyutu 256 * sizeof(MagBranch): mevcut Windows x64 yapıda 56 KiB.
Dosya başlığı bu sabit tabloyu taşır. Bir fork ayrıca yaklaşık 203 KiB snapshot
üretir. Dal sorguları/isim araması en fazla 256 yuva tarar. Geçmiş araması ve
oyun girdilerinin maliyeti önceki mekanizmayla aynıdır.

replay_tree_tests: çoklu kardeş ve alt dal, paylaşılan ön düğüm, eski dalların
sonuçları, koruma ile otomatik fork, dolu bütçede uygulanmayan adım, silme ve
kimlik tekrarını engelleme, revision/checkpoint, yeni süreçte ağaç yükleme,
v2→v3 uyumu, doğru checksum taşıyan bozuk parent ve UI kısayollarını test eder.
Dersin ReplayLesson fonksiyonu örnek dosyadan doğrudan testin içine alınır.
Eski snapshot/gerçek oyun/ilk zaman aracı testleri de normal build kapsamındadır.
