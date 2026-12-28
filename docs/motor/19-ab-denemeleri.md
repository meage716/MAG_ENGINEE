# 19 — İki giriş günlüğü ve adım işaretleri

Etkin günlüğün yanında aynı 3600 giriş kapasiteli ikinci günlük tutulur.
İlk geçmişten F8, tüm eski girdileri/işaretleri diğer yuvaya kopyalar. Etkin
günlük cursor noktasında kısaltılır. Sonraki F8 diğer yuvaya dokunmaz.
F10 günlükleri, işaretleri, uzunluk ve saklanan cursor değerlerini değiştirir;
Start ile sıfırdan kurup seçilen anı mevcut sınırlı yeniden yürütmeyle açar.

Ham oyun belleği veya kullanıcı C değişkenleri kopyalanmaz. Bu nedenle yeni
serileştirme sözleşmesi gerekmiyor; fakat eski Start'ın tüm durumu sıfırlama
zorunluluğu devam ediyor. Yeniden yürütme aynı oturum içerik cache'ini kullanır.
Kayıtsız kuyruk varken yuva değişimi reddedilir; kuyruk bir replay gibi sunulmaz.

Her yeni kayıt adımında oda kurucu kimliği, can, başarılı hasar sayacı ve
32 eşyanın adetleri önce/sonra karşılaştırılır. Üç bitlik işaret saklanır.
Yeniden yürütme yalnız mevcut işareti okur. İlk kurulum, kare içi ara değerler
ve kayıtsız kuyruk bu günlüğe dahil değildir. F2/F3 mevcut cursor'dan önceki/
sonraki işaretli adımı arar ve olay sonrası duruma seek eder.

Ek bellek: 3600 x sizeof(GameInput) ve iki 3600 baytlık işaret dizisi.
İlk fork ve yuva değişimi O(kayıt uzunluğu); işaret tespiti mevcut sabit 32
eşya kapasitesiyle sınırlıdır. Şerit çizimi ve olay araması en çok 3600 kaydı
tarar. Heap ayırma veya kare başına dosya okuma yoktur. Bu kapasite ileride
uzun kayıt/snapshot çalışmasında tekrar ele alınacak.

time_branch_tests.c iki farklı oyun sonucunu, tekrar yuva değişimini, eski
yuvanın korunmasını, olay atlamayı, işaretlerin yeni dalda değişmesini,
kayıtsız geçişin reddini, reset ve giriş odağı davranışını doğrular.
