# 34 — Oynanış sözleşmeleri ve bütçeli yol bulma

## Ortak durum, kısa dış yüzey

gameplay.c 21 kısa çağrı ekler. PlayerControl mevcut Walk/Run/Fight isteklerini birleştirir; ayrı simülatör yoktur. AddItems/SpendItems/TradeItems, bütün miktar koşullarını yazmadan önce denetler. MagNarrativeObserve her değişmiş eşya türü için çağrılır. Pickup kapasiteyi etkileşimden önce kontrol eder; yalnız başarılı aktarımda nesneyi kaldırır. UseHealingItem önce Add(PLAYER, HEALTH, n) başarısını doğrular, sonra tüketir.

MiniStatus, mevcut iç sonuç 1/2/3 değerlerini public WON/FAILED/CANCELLED enumuna çevirir. MiniResult terminal sonucu temizler. MiniStart, okunmamış sonucu artık ezmez. Eski üç sonuç sorgusu aynı depoyu tüketir; ayrı çelişen sonuç bayrakları yaratılmaz. MiniTask etkileşim ve başlatma koşullarını birleştirir.

Saldırı ve kaçınma Bind(INPUT_ATTACK/INPUT_DODGE, tuş) eylem eşlemesini kullanır. Fight adım başında etkin eşlemeyi okur. Snapshot tuş aralığı KEY_ENTER'a kadar genişletildi. Mini iptali INPUT_MENU üzerinden okunur. Anlatı ekranının semantik seçim girdisi kendi sözleşmesini korur.

## Davranış tanımı ve durumu

gameplay_state.h, nesne yuvasına paralel 128 MagBehaviorAgent tutar. Mod, gözlenen durum, devriye bacağı, hafıza/adım sayaçları, başlangıç/hedef/son görülen konum ve bir yol noktası saklanır. Nesne işaretçisi veya yeniden yüklemede değişen raw handle saklanmaz; slot ilişkisi mevcut snapshot remap düzeniyle korunur.

Bağlama mevcut manuel hareketi durdurur. MoveTo/Stop davranışı kaldırır; tek hareket sahibi vardır. Remove ve oda reseti ilgili davranışları temizler. Boss eşiği aynı slot verisinde korunur; davranış değiştirmek boss evresini sıfırlamaz. Profil yalnız hasarsız ve vuruş hazırlığında olmayan Enemy'ye uygulanır.

Tick sırası: oyuncu/nesne hareketi, davranış hareketi, dövüş, animasyon. Yeni davranış sahibi düşman için eski otomatik takip hareketi devre dışıdır; CHASE durumunda mevcut yakın saldırı hâlâ kullanılır. Follow şablonu saldırmaz ve oyuncu hedef seçimi onu atlar. Genel faction sistemi değildir.

## Algı ve hafıza

SeesPlayer ölçekli yarıçap ile mesafeyi, mevcut segment/AABB işleviyle görüş engelini sınar. Omnidirectional görüş tercih edildi; açı/işitme şimdilik yok. Görüş varsa son görülen konum güncellenir, hafıza 120 adıma kurulur. Görüş yokken sayaç düşer. Hafıza bitince bekçi evine, devriyeci devriyesine döner. Durum değişince eski yol noktası iptal edilir.

Diyalog, mini oyun ve oda geçişinde davranış adımı da mevcut oyun saati durmasına uyar. UI modal yakalama bir dünya durdurma isteği değildir. Baygın/yaralı düşmanın stun ve windup süresinde davranış hareketi yapılmaz.

## Bütçeli BFS

MagNavClear, aday rotada ayak kutusunu hesaba katar: engel kutusunu karakter genişliği/derinliğiyle genişletir, sol üst konumun segmentini bu kutuda sınar. Oda sınırları ve düşmanın üst görsel sınırı da doğrulanır. MagMoveEnemy gerçek hareketi yeniden süpürerek çarpışma uygular.

Izgara en fazla 4096 hücre. Hücre boyu max(32,ceil(en büyük oda boyu/64)). Komşu sırası sağ/aşağı/sol/yukarı sabittir. Parent ve queue geçici sabit dizilerdir; heap tahsisi yoktur. Arama hedefe görüşü olan ilk hücrede biter; parent zincirinden yalnız sonraki yol noktası tutulur. Başlangıç ve hedefin oda içinde olduğu aramadan önce denetlenir; bozuk/dışarı taşmış durum queue indeksine dönüşmez.

Her adımda en fazla iki arama; slot başlangıcı bir artırılarak servis sırası döndürülür. Ulaşılamayan hedef 30 adım bekler. Dinamik engel mevcut waypoint segmentini bozarsa yeniden arama istenir. Bu, toplam adım süresini sabitlemez: her arama 4096 hücre ve oda nesneleriyle sınırlıdır. Gerçek CPU bütçesi gelecekte ölçüm aşamasında ayarlanacak. Kaba ızgara dar geçitleri kaçırabilir; kalabalık kaçınması/navmesh vaat edilmez.

## Snapshot, replay ve hata

Agent dizisi, servis imleci ve görünüm bayrağı state/disk bölgelerine katıldı. Agent enum/sayaç/float aralıkları ve servis imleci yükleme adayında doğrulanır. Trace davranış durumunu ve servis sırasını da kapsar. Remove sonrası eski nesne referansı yeni slota davranış bağlayamaz. Script bağlayıcısı object/enum türlerini katalogdan üretir; VM işlemi başarısızsa eşya ve davranış değişiklikleri rollback'e katılır.

## Testler

gameplay_tests engel etrafından varışı, kapalı yol bildirimini, devriye gidiş/dönüşünü, görüş sonrası eve dönüşü, takipçinin oyuncu vuruşundan korunmasını, manuel kontrol önceliğini, eski referansı, envanter atomikliğini, iyileştirmeyi, mini sonuç tüketimini ve boss eşiğini sınar. Gerçek SaveGame/LoadGame ile ReplaySeek karşılaştırması kullanılır. Snapshot byte karşılaştırması BehaviorView çiziminin salt okuma olduğunu denetler. Çok sayıda CHECK simülasyonun her adımının başarılı kaldığını sınar; her CHECK ayrı bir senaryo anlamına gelmez.

Örnek data/gameplay_demo.magc dilin gerçek bağlayıcısında çalışır. tools/gameplay_probe.c gerçek motoru 180 adım ilerletip framebuffer çıkarır. Bu kontroller tüm odaların veya tüm ölçeklerin yol bulacağını kanıtlamaz; sınırlar kullanıcı 35 dersinde açıktır.

Sıradaki aşama 12: tek uygulamada proje/içerik tarayıcısı, sahne seçimi/taşıma, özellikler, undo/redo, kaydetme ve rol temeli. Davranışlar yeni bir editör simülatörüyle yeniden yazılmayacak; aynı çekirdek çağrıları kullanılacak.
