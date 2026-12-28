> Bu ilk paket açıklamasıdır. Silah hazırlığı, fare ve dayanıklılık güncellemesi 14-silahlar-ve-kontroller.md içindedir.

# 13 — Dövüş paketinin iç yapısı

combat.c, packages.c içinde birleştirilir. Oyuncu için azami/mevcut can,
saldırı ayarları ve kısa zamanlayıcılar tutulur. MAG_PROP_LIMIT uzunluğunda
MagEnemy dizisi, oda içi Prop kimliğiyle indekslenir; tanımlı canlı düşman
sayısı 32 ile sınırlıdır. Enemy oluştururken önce ayak çakışmaları kontrol
edilir, sonra Prop yaratılır. Düşmanlar aynı ayak derinlik sıralamasından
geçer; MagDrawEnemy ilgili Prop'un özel çizimini yapar.

MagResetExploration oda düşmanlarını ve dövüş zamanlayıcılarını temizler.
Can ve saldırı ayarları oturum boyunca kalır; MagResetCombat restart'ta
bunları da sıfırlar. Yenilmiş düşmanda genişlik ve ayak derinliği sıfırlanır;
çarpışma taramaları sıfır alanı atlar, kimlik olay okunabilsin diye korunur.
Yeni odaya geçince Prop kimlikleri tekrar kullanılabilir; bunlar kalıcı
entity kimlikleri değildir. EnemyDefeated kenarı okununca temizlenir.

Game içinde Fight yalnız F/Space basma kenarlarını talep bayraklarına
aktarır. MagBeginPackages her kare bu bayrakları temizler. Keşif hareketinden
sonra hareket yönü güncellenir, MagTickCombat çalışır, animasyon/kamera ve
çizim devam eder. Böylece aynı karede D+F yeni sağ yöne vurur. Kaçınma
talebi normal yürümeyi o kare engeller; normalize yön ile MagMoveFeet
kullanılarak uygulanır. Son kaçınma adımında da hasar koruması sürer.

Vuruşta hedef ayak merkezine uzaklık ve yön nokta çarpımı hesaplanır.
cos(45 derece) eşiği toplam 90 derece koni verir. Menzil karakter boyuyla
ölçeklenir. MagSegmentBox segmenti her Prop'un ayak AABB'siyle slab testi
üzerinden kesiştirir; hedefin kendi kutusu atlanır. Can azaltmadan önce
bütün vuruş koşulları denetlenir. Bir hedef aynı saldırıda bir kez işlenir;
yakındaki birden fazla hedef vurulabilir. Öldürme sırasında kutu boşalır;
sonraki hedeflerin engel sorgusu bu yeni durumu görür. İşleme Prop sırasıdır.

Düşman hareketi X sonra Y eksen taramasıdır. Diğer Prop'lar ve oyuncunun
ayak kutusu engeldir. Bu gerçek pathfinding değildir. Takip, menzile girince
uyarı, vuruş ve cooldown adımlarıyla çalışır. Uyarıda yerinde bekler;
oyuncunun güncel uzaklığı/engel çizgisi vuruş anında tekrar değerlendirilir.
Hasar sonrası oyuncunun 0.5 saniyelik korunması aynı karede çok sayıda
hasarı da engeller. Her düşman yine kendi cooldown'una geçer.

Boss yalnız düşük can davranış katsayılarını değiştirir. Set(düşman, MAX_HEALTH)
ayarı tam canı da doldurur; oyun bunu her kare çağırmamalıdır. Ölümden sonra
Set(düşman, MAX_HEALTH) ile diriltme reddedilir çünkü ayak kutusu kaldırılmıştır.
Add(PLAYER, HEALTH, n) ölü oyuncuyu diriltmez; Set(PLAYER, MAX_HEALTH) bilinçli yeniden kurulum içindir.
Pozitif int sınırları 1.000.000 ile kısıtlı; toplama/çıkarma önce sınırla
karşılaştırılarak taşma önlenir. Float ayarlar sonlu olmalıdır.

MagTickCombat sıfır delta, diyalog, mini oyun veya oda geçişinde çalışmaz.
Keşif paketinin en fazla 0.05 saniyelik adımını kullanır; uzun karelerde
geçen bütün duvar zamanı simüle edilmez. Bu paket deterministik sabit-adım
simülasyon veya fizik motoru garantisi vermez. HUD dünya çiziminden sonra
çizilir; mini oyun arka planına can göstergesi de dahil olur.

Maliyet: oyuncu saldırısı en çok düşman sayısı × Prop sayısı engel kontrolü;
düşman hareketi de benzer biçimde O(E×P). E<=32, P<=128. Dinamik bellek
ayrılmaz. Uzamsal indeksleme, yol bulma, düşman animasyonu, ses, knockback,
menzilli saldırı ve gelişmiş boss desenleri bu ilk pakette yoktur.

combat_tests gerçek frame/girdi yolu üzerinden yön değişimini, beklemeyi,
ince engelden kaçınmanın geçememesini, ölçekli menzili, tek ölüm olayını,
can sınırlarını ve modal durmayı doğrular. combat_example_tests portal,
boss ödülü ve yeniden oda kurulumunu gerçek örnekte sınar. F, mevcut input
kenar/focus temizliği listesine ve Win32 tuş eşlemesine eklendi.

