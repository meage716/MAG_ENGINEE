# 14 — Silah paketleri ve fare girdisi

combat.c içindeki MagWeaponSpec salt okunur tablo hasar, menzil, yarı açı,
hazırlık, bekleme, maliyet ve duraksamayı toplar. Set(PLAYER, WEAPON) tek enum ile bu
paketi seçer. Mevcut Set(PLAYER, DAMAGE)/Set(PLAYER, ATTACK_DELAY) sonradan özel ayar yapılmasına
izin verir. Kabul edilen saldırıda MagWeaponSpec mag_swing içine kopyalanır;
sonraki ayar değişikliği yarım saldırının hasarını değiştirmez.

MagKey'e KEY_MOUSE_LEFT ve 1–4 eklendi. Fare, mevcut ButtonState yapısını
kullanır; yeni platform fare dinleyicisi gerekmez. Tuş bağları enum sınırı,
ESC rezervasyonu ve saldırı/kaçınma çakışmasını denetler. P gibi diğer oyun
kısayolları için genel conflict manager yoktur. game_api.c içindeki
MagCombatMouse, tıklama karesinde basma koordinatını; diğer karelerde
mevcut fare koordinatını döndürür. Dünya noktası screen/zoom+camera ile
hesaplanır. Fare vektörü saldırı başlangıcında normalize edilip kilitlenir.

Fight önce çalışsa bile Game'deki sonraki Button tıklamayı tüketebilir.
MagTickCombat, Game bittikten sonra mag_click_used ve envanter görünürlük
isteğini kontrol ederek yeni talepleri filtreler. Bu tüm UI sistemi için
modal olay dağıtımı değildir; hazır Button ve Inventory yolu korunur.

Yeni saldırıda stamina koşulu sağlanırsa maliyet hemen düşer. Windup
sonraki tick'lerde azalır; sıfır olduğunda mevcut hedef durumlarıyla tek
koni sorgusu çalışır. Sonuç tekrar edilmez. Hasar veya kaçınma bekleyen
vuruşu keser; maliyet/cooldown korunur. Cooldown saldırının kabul edildiği
andan sayılır. Kullanıcı Set(PLAYER, ATTACK_DELAY) değerini hazırlıktan kısa yaparsa
yeni saldırı yine hazırlık bitmeden başlayamaz. Silah değişimi ayrıca
aktif görsel iz bitene kadar reddedilir.

Her silahın yarı açısının cos değeri yön nokta çarpımıyla karşılaştırılır.
Uzun kılıç geniş, mızrak dar koni kullanır. Engel segment/AABB kontrolü
korunur. Duraksama hedefin windup'ını sıfırlar ve kısa süre hareket/vuruşu
atlar; boss için bağışıklık veya direnç bu pakette yoktur. Bu nedenle
gelecek denge çalışmalarında boss direnci ayrı ayarlanabilir.

MagDrawAttack, aim açısı etrafında çizgiyi döndürür; mızrak daha kısa
hazırlık çizgisinden tam menzile uzar. MagWeaponLine küçük dünya dikdörtgenleri
kullanır. Boy ve kamera ölçeği ortak MagRoomRect üzerinden uygulanır.
Bu bir sprite animasyon sistemi veya sürekli süpürülen fizik kılıcı değildir.
MagCombatSwinging varken yürüyüş animasyonunun yönü kilitli aim'i ezmez.

Dayanıklılık float saklanır; Get(PLAYER, STAMINA) aşağı yuvarlanmış değeri döndürür.
Sınır 0 olduğunda maliyet denetimi atlanır; UI barı gizlenir. Yenilenme ve
hazırlık aynı en fazla 0.05 saniyelik keşif adımını kullanır. Silah tanımları
ve bağlar oda değişiminde korunur; pending swing oda sıfırlanmasında iptal
edilir. Restart bütün ayarları varsayılana döndürür.

weapon_tests gerçek frame/girdi yoluyla sol tık, remap, pencere dışı fare,
UI sonrası tüketim, snapshot aim, gecikmiş tek hasar, iptal, kaynak yetersizliği,
menzil/açı ve kamera dönüşümünü sınar. combat_example_tests örnekte uzun
kılıcın hazırlık süresini bekleyip gerçek fare saldırısıyla boss ödülünü sınar.

MSVC test bağlantısında LNK1000 IncrCalcPtrs iç hatası görüldü. build.bat
oyun bağlantısında zaten kullandığı /incremental:no seçeneğini testler için
de kullanıyor; önceki artımlı link durumuna bağlı kalmadan tam bağlantı
kurulur. Derleyici uyarıları /W4 /WX ile hata olmaya devam eder.
