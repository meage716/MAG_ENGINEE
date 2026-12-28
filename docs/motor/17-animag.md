# 17 — Paylaşılan klip tanımı ve karakter oynatıcıları

`animag.c`, platformdan bağımsız metin ayrıştırma, tanım önbelleği, klip
örnekleme ve sprite çizimini içerir. `animation.c` eski sprite düzenini korur;
yeni bağ varsa ortak oynatıcıya yönlendirir. `combat.c`, motor durumundan
görsel durum seçer. Hasar ve çarpışma hesapları klipten bağımsızdır.

## Veri ve sahiplik

`MagAnimSet`: bir PNG, kare ölçüleri, yedi sabit durum için klip tanımı ve uyarı.
Tanımlar en çok 8 adettir. Aynı dosyayı bağlayan karakterler bu tanımı paylaşır.
`MagAnimPose`: bağlı tanım indeksi, durum, yön, yerel saat, kare ve düşmanın
son konumu. Oyuncunun ve her düşmanın ayrı oynatıcısı vardır. Hiçbir C fonksiyon
işaretçisi dosyaya yazılmaz.

Yeni dosya geçici yapıda ayrıştırılır. Sayıların son karakteri ve taşma kontrol
edilir; sıra/sürüm, tekrar eden klip ve zorunlu idle kontrolü yapılır. PNG
yüklendikten sonra tam kare bölünebilirliği ve dört yönlü satır/sütun sınırları
kontrol edilir. Tümü başarılıysa önbelleğe yayımlanıp karaktere bağlanır.
Başarısızlık eski bağı korur. PNG önbelleği başarısız denemede büyüyebilir;
atomiklik karakter bağlantısına aittir. Statik tanım kapasitesi yeniden
başlatmada sıfırlanır, PNG cache süreç ömürlü kalır.

## Zaman

`MagStepPose`, durum değişiminde sıfırıncı kareyi seçer; sonraki adımlarda dt
biriktirir. Döngü süresi kareSayısı/fps'dir. Loop saati bu süreyle mod alınır;
once bu sürede sınırlandırılır, kare indeksi son kareye kısılır. Saat sürekli
büyümez. Yeni saldırı/hasar olayları aynı durumdayken de saati yeniden başlatır.

`MagDrawPose` const oynatıcı alır ve saat değiştirmez. Çizim sıklığı animasyon
süresini değiştirmez. Oynatıcı saati mevcut float simülasyon adımını kullanır;
farklı donanımlar arasında bit düzeyinde determinizm iddiası yoktur.

`MagTickCharacterAnimations`, hareket ve dövüş güncellemesinden sonra çalışır.
Oyuncunun gerçek yer değiştirmesi, koşma talebi ve dövüş durumu; düşmanın gerçek
yer değiştirmesi, saldırı hazırlığı ve hasar tepkisi kullanılır. Modal konuşma,
mini oyun, fade ve sıfır dt saatleri durdurur. TimeTools duraklatması oyun
çağrısını tümden atladığı için saat de durur.

## Ölüm ve eski davranışlar

Düşman ölünce mevcut çarpışma kutusu sıfırlanır ve tek seferlik ödül olayı
korunur. Animasyon bağlı düşman görseli sabit 30x40 gövde/ayak referansıyla ölüm
klibini tamamlar; animasyon bağlanmamış eski düşman eskisi gibi görünmez olur.
Ölü düşmanlar hareket veya saldırı güncellemesine dönmez. Oda değişince ceset
oynatıcıları temizlenir. Oyuncunun tanımı korunur, odada yerel saati sıfırlanır.

## Maliyet ve kapsam

32 KiB okuma tamponu, küçük geçici tanım ve sabit 8 tanımlık cache kullanılır.
Her aktif düşman için bir oynatıcı eklenir; döngü mevcut prop dizisi sınırıyla
sınırlıdır. Piksel çizimi mevcut renderer üzerinden geçer. Kare başına dosya
okuma veya heap ayırma yoktur.

Henüz klip olayları, kök hareketi, silah ankrajı, animasyon karıştırma veya
otomatik sheet bölme editörü yoktur. `.animag` v1 dört sabit yön kullanır.
`tools/generate_animag_demo.ps1` tamamen kodla çizilmiş öğretim/test atlaslarını
üretir; oyun üretim sanatı değildir.

`animag_tests.c` ayrıştırma, sınır, hata halinde bağın korunması, eksik durum,
bağımsız saat, loop/once, görsel durumlar ve gerçek girişlerin tekrarında saat/
piksel eşitliğini sınar. Boss örneği ölüm klibinin çarpışmayı/ödülü bozmadığını
test eder. Eski sprite testleri de çalışmaya devam eder.

## Klip satırları, özel klip kayıtları, çok dosyalı içeri alma

- `MagAnimClip.rows` (`clip ... rows=1|4|8`): klibin sayfadaki satır sayısı; 0 sayfanın yön sayısı.
  `MagClipRows`/`MagClipRow` çizimde ve sayfa sınırı denetiminde tek kaynaktır: 1 satırda her yön ilk
  satır, 4 satırlı klipte 8 yönlü sayfada çapraz yanın satırı. Editörün önizlemesi (`AnClipRow`) ve kare
  denetimi (`EdAnimCheck`) aynı fonksiyonları kullanır.
- `time`, `event`, `point` özel klip adını da kabul eder (`MagAnimClipByName`, `MagAnimClipAt`); özel
  klibin `clip` satırı önce gelmelidir. Özel kliplerin ve çaprazların noktaları dört yönlü diziye
  sığmadığı için `xpoints` listesinde (en çok 1024). `MagAnimPointAt` önce bu listeye bakar (o kare,
  yoksa ilk kare; çaprazda yoksa aynı klibin yanı), sonra eski diziye (özel klipte beklemenin noktası).
- `.animag` en çok 128 KiB (`MAG_ANIM_TEXT_BYTES`; okuma tamponları statik).
- Editör (`editor_aseprite.c`): kaynak `a.aseprite|b.aseprite` birden çok dosyadır (`AseGenerateMany`):
  dosyalar sırayla okunur, klipler `AsePack` bloklarına kopyalanır (aynalama uygulanmış), aynı adlı
  klip ikinci kez atlanır. Hücre en geniş tuvaldir (önce bütün başlıklar okunur, `AseCanvasSize`);
  yüksekliği farklı dosya reddedilir, dar tuval hücrenin ortasına ve tabana konur (`ase_pack_ox/oy`, noktalar da kayar). Bloklar satır sınıfına (8, 4, 1) göre
  raflara dizilir; genişlik uzun kenarı en kısa sayfayı verecek biçimde seçilir. Tek dosya eski
  yerleşime (durum × 4/8 satır) sığıyorsa eski yol değişmez (testlerdeki satır numaraları aynı kalır).
  Taban dosyası (`.editor/aseprite/<id>.txt`) birleşik kaynağı saklar; yeniden içeri alma hepsini okur.

## Çizim boyu: kutuya sığdırma, `scale`, `native`

- `MagPoseScale` tek kaynaktır (`MagDrawPose` ve `MagPosePoint`). Eski davranış: kare, aktörün kutusuna
  sığar (oyuncu 30×40 → kare 32×48); 16×24'lük eski sprite'lar için yazılmıştı, büyük karede karakter küçülür.
- `scale YÜZDE`: kutuya göre yüzde, oran korunur (25.7d).
- `native`: kare kendi piksel boyunda, `mag_pixel_scale × scale/100` (oda görselleriyle aynı ölçek); kutu
  yalnız ayak alanıdır. `anim` kayıtlı nesnede nesnenin `scale`'i de çarpılır (`mag_pose_native_scale`).
  Aseprite'tan içeri alınan karakterler `native` yazılır.
- `mag_pixel_scale` (dünya pikseli / sanat pikseli) ayar dosyasında `art_scale 1..4` (varsayılan 2); oda
  görselleri, duvar dokusu ve `native` animasyonlar bu ölçekte çizilir. Editör `EdArtRefresh`'te okur.

## Dövüş kayıtları ve vuruş efektleri

- `combo <klip> angle= reach= damage= hit= active= window=` (en çok 8, sıra dosyadaki sıra; varsayılan 60° / 112 px /
  %100 / 0 / 2 kare / 600 ms), `dash <klip|none> distance= time= guard= cooldown=` (160 / 180 / 220 / 400). Değerler tam
  sayı (ms, px, yüzde); vuruş karesi klibin içinde olmalı. Motorda yalnız genel parçalar; oyuna özgü kurallar betikte.
- Yöne göre menzil: `combo` satırında `down= left= right= up= downleft= downright= upleft= upright=` (px) o yönün kendi
  menzili. `combo <klip> auto ...`: yazılmayan `reach`, `hit` ve `active` vuruş efektinin çiziminden ölçülür
  (`MagComboMeasure`, `MagLoadAnim` ve animatörde). Efekt el yüksekliğindedir: her pikselin el noktasına göre uzaklığı
  zemindeki uzaklık sayılır, yayın içindeki en uzak pikselin %95'i menzildir; en uzak hâlin %65'ini geçen kareler (yönlerin
  ortalaması) etkin karelerdir. Oyun, editördeki yay ve panel aynı `MagComboReach`'i kullanır (yazılan yön → ölçü → bütün
  yönler). Çizim yeniden içeri alınınca ölçü kendiliğinden yenilenir; Aseprite içeri alma efekti olan vuruşu `auto` yazar.
- `fx_sheet <görsel>` ve `fx <klip> <yön8> <kare> sx sy w h ox oy [behind]` (en çok 1024): efekt karesi hücreye göre
  (`ox`, `oy` eksi olabilir); `MagDrawPose` `behind` olanları gövdeden önce, kalanları sonra çizer (tek yönlü aynada x
  aynalanır). `MagLoadAnim` efekt sayfasını yükler ve dikdörtgenleri denetler.
- Oynanış `combat.c`: `mag_melee` (durum + disk bölgesi): dizi adımı, sıradaki tık, pencere, `reach_bonus`/`speed_bonus`/`angle_bonus`
  (betikten `COMBO_REACH`/`COMBO_SPEED`/`COMBO_ANGLE`), `dash_locked` (`DASH_READY`), atılma beklemesi. `MagTickMelee` vuruş karesinde
  yay (`MagMeleeArc`), atılma `MagTickCombat`'ta; `DASHING` = `mag_dodge_time > 0`. Dizi sürerken yürünmez
  (`MagCombatCanWalk`). `HitLine` (genel: çizgi boyunca, düşmanlardan geçer, engel keser). Ayar `hurt_guard` (ms) →
  `mag_hurt_guard`, verilince `mag_hurt_blink` (`MagPlayerBlink`). Örnek oyun kuralları `examples/dovus/kamci_dovusu.magc`.
- Editör: `editor_ase_fx.c` `<kaynak>_baglari.json` (bindings: clip `ad_yön`, on_vurus_frame, effect, effect_start_frame,
  anchors_px, effect_origin_px, effect_behind_body) → kırpılmış kareler raflara (`AseFxSheet`), `fx_sheet @image.<ad>_fx`,
  `fx`, `combo` (3+ vuruşta sonuncusu 120° %150). Animatör `AnCombatPanel` (anim_studio.c), sahnede `AnPreviewFx`.
