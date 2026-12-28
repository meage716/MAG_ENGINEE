# 32 — Animasyon olayları ve sesin motor tarafı

## Üç ayrı sorumluluk

core/audio.c WAV doğrular ve değişmeyen PCM önbelleğini yönetir. MagAudioState yalnız dosya bağları, kanal kimlikleri, örnek konumları ve grup kazançlarını tutar. platform/win32_audio.c bu kesinleşmiş niyetleri XAudio2 seslerine çevirir. Çekirdek Windows ses aygıtı olmadan test edilir.

60 Hz adımda 44100 Hz dosya 735, 48000 Hz dosya 800 örnek ilerler. Böylece mantıksal konum için kesirli birikim yoktur. Fade kalan adımlar üzerinden tam sayı kazancını hedefe taşır. UI saati modal oyun durmasında ilerler; diğer gruplar oyun saatini izler. Sesin fiziksel konumu işletim sistemi tarafından yürütülür; örnek hassasiyetinde cihaz eşitliği vaat edilmez.

32 dosya / 32 MiB PCM ve 16 kanal sınırları sabit bellek ve çalışma maliyetini görünür kılar. RIFF boyutu, chunk sınırları/padding, encoding, sample rate, block align ve byte rate yüklemede doğrulanır. Ham PCM dışındaki kodlayıcılar reddedilir. Başarılı kaynak yüklemesi önbellekte süreç sonuna kadar kalır; atexit önce cihazı, sonra PCM'yi serbest bırakır. Uzun oyunlarda kaynak boşaltma/streaming sonraki optimizasyon konusudur.

## C17 ile XAudio2

Windows SDK C arayüzü kullanılır. Sistem32 içinden xaudio2_9, yoksa xaudio2_8 yüklenir. COM ve mastering voice tembel başlatılır. Dinamik yükleme sayesinde aygıt yokluğu simülasyonun başlatılmasını engellemez. Sunum seri numarasına göre source voice açar, mantıksal konumdan kalan veriyi gönderir. Döngüde ilk kalan parçadan sonra tam döngü tamponu gelir.

Engine_PresentAudio snapshot bölgesine yazmaz. Odak kaybı, kayıt işlemi, zaman provasında duraklama/arama ve geriye zaman sıçramasında cihaz kanalları bırakılır. Yeniden sunum güncel niyetten başlar; geçmiş kısa sesleri boşaltan bir kuyruk bulunmaz. Hitstop fiziksel çıkışı örnek düzeyinde kilitlemez; ses donanımı ile mantıksal saat arasında küçük fark mümkündür.

## Klipler ve olaylar

animag.c klip başına 64 kare ve dosya başına 32 işareti doğrular. MagAnimPose normal durumu, zorlanan klibi, tek kuyruk yuvasını ve son gözlenen kare/döngüyü taşır. MagObservePose geçilen kareleri tarar; döngü sarılması ve bir tam döngünün aşılması ayrıca değerlendirilir. Olaylar 64 bit kümede tutulur: aynı işaretin tekrarları tüketilene kadar birleşir.

Çizim hiçbir işaret üretmez. MagFinishAnimationStep son pozu gözler; Game olayı sonraki adımda okuyabilir. Hasar ve ölüm, zorlanan klipten önceliklidir. Görüntü klibi oynatmanın fiziksel hareket veya dokunulmazlık sağlamaması sorumlulukların karışmasını engeller.

## Veriyle eylem

actions.c, MAG_ACTION 1 tanımını hem çalışma zamanında hem içerik doğrulamasında aynı okuyucuyla çözer. Kimlikler dosya yollarına bağlanır. once klip zorunluluğu sonlanma süresini belirler. Tam sayı ticks*fps/60 karesi, işaretlerin önce kare sonra dosya sırasıyla işlenmesini sağlar. En fazla 16 tanım ve tanım başına 16 işaret bulunur.

PlayAction başlangıç yönünü yakalar. Ses, hit ve event aynı çizelgededir. MagActionStrike mevcut silah geometrisi/duvar kontrolünden hedefleri seçer; ortak MagDealHit hasar, itme, sendeleme ve vuruş hissini uygular. Durum adımı başında veya dövüşten sonra yaralanan oyuncunun eylemi iptal edilir. Kuyrukta kalan vuruş uygulanmaz; gerçekleşmiş etkiler korunur. Ses kapasitesi hatası oynanış işlemini geri almaz.

ActionView aynı tanımı okuyarak kareleri gösterir. Ayrı bir önizleme simülatörü yazılmadı; gelecekte editör de aynı veri ve çalıştırıcıyı kullanabilir.

## Kayıt, tekrar ve VM

Audio/eylem durumu ve genişletilen pozlar snapshot ve disk bölgelerine katıldı; süreç içi PCM işaretçileri katılmadı. Yükleme adayında ses konumu ve grup değerleri doğrulanır; eylem kaynak dosyası yeniden okunup tanımla karşılaştırılır. Eski şemalı kayıtların uyum kontrolü atlanmaz.

MagTrace ses niyetini ve animasyon/eylem durumunu içerir. Animasyon önbellek indeksleri yerine dosya kimliği kullanılır. VM başarısız olduğunda oyun durumu ile ses/eylem niyetleri geri alınır; yeni görüntü/animasyon önbellek yükleri de işlem sınırında temizlenir. Fiziksel ses sunumu kesinleşen adımlardan sonra olduğundan başarısız betiğin sesi hoparlöre gitmez.

## Doğrulama

tests/media_tests.c gerçek WAV okuyucusunu, kanal sınırını, fade hedefini, tüketilen olayları, döngü işaretlerini, tek vuruşu, kesilmeyi, modal durmayı, çizim saflığını, kayıt/yüklemeyi, ReplaySeek eşitliğini ve VM geri almayı sınar. Örnek .magc de aynı bağlayıcıda derlenir. Normal build bütün dersleri Debug ve Release çalıştırır.

media_probe.bat ayrı aygıt probudur: XAudio2 açar, sessiz source voice oluşturur, odak kaybında bırakır ve mantıksal durumu byte karşılaştırmasıyla denetler. Bu test müziğin öznel kalitesini veya tüm Windows aygıtlarını kanıtlamaz. --listen manuel dinleme sağlar. build/media-preview.ppm gerçek motor çizimini kaydeder.

API imzaları api/catalog.inc kaynağından üretilir. Kullanıcı örneği ve sınırlar kullanıcı kitabının 33. bölümündedir. Sonraki aşama genel UI/metin/giriş; düşman eylemleri, kombo politikaları ve davranış şablonları oynanış aşamasında genişletilir.
