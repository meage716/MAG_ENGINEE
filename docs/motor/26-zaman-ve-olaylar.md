# 26 — Tamsayı saat ve kararlı iş dağıtımı

## Kaynak yerleşimi

`core/timing.c` game_state sonrasında packages içine birleşir. Saatler, PRNG,
i64 matematik ve 64 işlik kuyruk burada tutulur. `game_api.c` simülasyon sınırında
saatleri bir kez ilerletir; MagBeginPackages ardından, Game öncesinde işleri çalıştırır.
MagResetPackages başlangıç durumunu sıfırlar; oda uygulaması yalnız işleri temizler.
İş kimliği serisi süreç boyunca korunur; sıra numarası yeni odada sıfırlanır.

Game/Visual saatleri uint64 adım sayısıdır. Ms dönüşümü bölüm ve kalanla yapılır:
`tick/60*1000 + tick%60*1000/60`. Bu, float dt birikimini ve 16 ms kesme sürüklenmesini
ortadan kaldırır. Dönüşümün i64 sınırına gelmeden sayaç ilerlemesi reddedilir.
Visual her pozitif simülasyon çağrısında, Game yalnız adım başında etkinse artar.
Anlatı saati mevcut i64 StoryState alanıdır; motorun iç saatidir ve oyun koduna açık değildir.
Çizim hiçbir saati ilerletmez. Mevcut animasyon/fizik dt hesapları değiştirilmedi.

## İşler

MagJob aktiflik, güvenli kimlik, son tarih, tekrar periyodu, eklenme sırası ve
callback taşır. Kimlik `seri*64+yuva`; çözümleme aktiflik ve tam kimliği doğrular.
Seri taşmadan tahsis reddedilir. Tekrar başlatma/eski oda kimlikleri yeni işi iptal edemez.
Süre tamsayı ms'den `ceil(ms*60/1000)` adıma çevrilir. Alt sınır bir adımdır.

Dağıtıcı en erken son tarihi seçer, eşitlikte eklenme sırasını kullanır.
Tek seferlik iş callback öncesinde pasifleştirilir. Tekrarlanan işin son tarihi
callback öncesinde eski son tarih + periyot yapılır; çalıştırıldığı andan hesaplanmaz.
Callback yuvasını yeniden kullanabilir; dönüşte o yuvaya eski iş adına yazılmaz.
İptal, yeni tahsis, diyalog, mini oyun, oda isteği ve restart callback aralarında
gözlenir. Çağrı bütçesi 64'tür. Uzun C callback'i zaman aşımıyla kesen VM henüz yoktur.

## Matematik ve RNG

CheckedAdd/CheckedMul/CheckedDiv hatalı işaretsiz dönüşüm veya C signed overflow
oluşturmadan önce sınır kontrolü yapar. Hata çıkış adresine yazmaz. ScaleValue,
kontrollü çarpım ve bölme başarılı olduktan sonra sayaç alanını değiştirir.
Bölme C17 tamsayı kuralıyla sıfıra kesilir. Ara çarpım genişletilmez.

PRNG durum geçişi uint32 LCG, çıktı karıştırması RXS-M-XS biçimindedir:
`state=state*1664525+1013904223`, değişken kaydırma/xor, 277803737 ile unsigned
çarpım ve son xor. Tüm taşmalar tanımlı mod 2^32'dir. Çıktı karıştırması düz
LCG'nin düşük bit desenlerini doğrudan oyun seçimine taşımamayı sağlar.
Aralık dönüşümü 64 bit genişlik ve rejection sampling kullanır; 2^32 tam aralığı
da temsil edilir. Aynı tohum/çağrı dizisi Debug ve Release'te sabit referansla sınanır.

## A/B gözlem izi

`time_compare.c`, time_tools içinden eklenir. Kayıt adımı tamamlanınca açıkça seçilen
alanlar MagTrace içine alınır. Arşivleme ve F10 dal değiştirme iz dizisini de taşır;
geriden yürütmede eski iz üstüne yazılmaz. Yeni B adımları kendi izini üretir.
Dirty bayrağı karşılaştırmayı yeni kayıt/çatallanma/dal değişimine sınırlar.
İlk fark ortak önekte doğrusal aranır. Alanlar sabit öncelikle raporlanır; aynı
adımda birçok fark varsa ekranda ilk alan gösterilir.

Kimlik serileri ve padding hash'e alınmaz. Nesne/işler alan alan hash'lenir;
callback adresi yalnız aynı süreç içinde karşılaştırılır. Flag/Value/item,
oyuncu koordinatı, can ve saatler gerçek A/B değerleriyle gösterilir. Nesne ve
iş kuyruğu için yalnız hash özeti vardır; hash çakışması teorik olarak mümkündür.
Bu tam motor durumunun kanıtı veya kalıcı kayıt değildir. Yuva düzeni değişirse
semantik olarak eşdeğer bazı düzenler de farklı raporlanabilir.

İz kapasitesi 2*3600; sizeof(MagTrace) MSVC x64 üzerinde test aracında ölçülebilir.
Yaklaşık 4,89 MiB ek sabit alan; oyun yayınında geliştirme araçlarını ayıklama
16. aşamaya aittir. İlk uygulama bounded ve basittir; snapshot fark aracı değildir.

## Sayısal garanti ve doğrulama

Yeni tamsayı işlemler, tohum dizisi, etkin 60 Hz tick ve callback sırası için
aynı giriş/başlangıç koşullarında test edilen Debug/Release sonuçları eşleşir.
Eski float hareket, trigonometrik kamera ve animasyon sayaçları için platformlar
arası bit eşitliği henüz hedeflenen bu kapsamın dışındadır. C callback içindeki
harici saat/dosya/sistem rand() kullanımı bu tekrarlanabilirliği bozabilir.

Timing testleri: tam 60 adım/saniye, ayrı anlatı saati, diyalog/mini duraklaması,
çizim saflığı, aynı tarih sırası, iptal edilen sonraki iş, kendi kendini iptal,
callback içinde yeni iş, konuşmada dağıtım durması, oda temizliği, kapasite,
yuvarlama ve 10 saniyelik tekrar; tam signed aralık RNG ve seed tekrarları;
i64 min/max/0/-1 sınırları; gerçek kayıt/çatallanma/F10 ile ilk Value farkı.
Örnek testi gerçek Office/ServiceSignal fonksiyonlarını çalıştırır.
Prova hash'ine saat/PRNG/aktif iş alanları eklendi; çizimli/ekransız mevcut dört
akış yeni servis olayı dahil karşılaştırılır.
