// GENERATED from api/catalog.inc. Gelistirme araclari: editor, dal/replay ve hata ayiklama.
#ifndef MAG_GENERATED_TOOLS_H
#define MAG_GENERATED_TOOLS_H
// Son Script() dosyasını yeniden derler; oyun durmadan yeni kod çalışır.
// Game dışında, geliştirme sırasında; Debug derleme .magc kaydedilince kendiliğinden çağırır. | Başarıda veya kaynak değişmediyse true; derleme hatası ya da tür değiştiren global varsa false ve eski betik çalışmaya devam eder.
bool ScriptReload(void);
// Betik satırına durma noktası koyar ya da kaldırır.
// Geliştirme sırasında, Start/Game içinde ya da araç kodunda. | Durma noktası artık varsa true; kaldırıldıysa veya geçersizse false.
bool ScriptBreak(int line);
// Asenkron kayıt/yükleme/arama işleminin sürüp sürmediğini sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool SaveBusy(void);
// Asenkron işlemin yaklaşık ilerleme yüzdesini okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Yaklaşık 0..100; boşta 0.
int SaveProgress(void);
// Aktif dalın belirtilen simülasyon adımına asenkron gider.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool ReplaySeek(i64 step);
// Benzersiz adla yeni dal açar; önceki dalları korur.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayFork(void);
// Mevcut andan adlandırılmış yeni dal açıp seçer.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Geçerli kimlik; hata veya bulunamama halinde -1.
int ReplayBranch(const char* name);
// Kimliği verilen dalın sonunu asenkron açar.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool ReplaySelect(int id);
// Seçili dal kimliğini okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Pozitif dal kimliği; yoksa -1.
int ReplayCurrent(void);
// Silinmemiş dal sayısını okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Yaşayan dal sayısı.
int ReplayCount(void);
// Canlı dal listesindeki sırayı kararlı dal kimliğine çevirir.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Pozitif kimlik; sıra dışında -1.
int ReplayBranchAt(int index);
// Seçili dalın benzersiz adını değiştirir.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayRename(const char* name);
// Seçili dalın oluşturulma nedeni açıklamasını değiştirir.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayReason(const char* reason);
// Seçili dalı referans olarak korur veya korumasını kaldırır.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayProtect(bool protect);
// Seçili olmayan, korunmayan ve yaşayan çocuğu olmayan dalı kaldırır.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayDelete(int id);
// Oturumda ayrılabilecek dal kimliği bütçesini ayarlar.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool ReplayLimit(int count);
// Bir dalın adını, kökenini ve koruma bilgisini çıktı yapısına yazar.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool ReplayInfo(int id, MagBranchInfo* info);
// Sonraki yaşayan dalın sonunu asenkron açar.
// Araç katmanında, Start/Game/iş callback dışında; SaveBusy false. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool ReplaySwap(void);
// Aktif dalda seçili simülasyon adımını okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
i64 ReplayStep(void);
// Aktif dalın kayıtlı son adımını okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
i64 ReplayLength(void);
// Mevcut durum ve yakın girdi kuyruğu için kısa hata paketi ister.
// Game içinde istek verilebilir; kare sonunda servis edilir. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool BugReport(const char* name);
// Kare sonunda tek RAM deneme noktası alma isteği verir.
// Game içinde istek verilebilir; kare sonunda servis edilir. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool Checkpoint(void);
// Uyumlu RAM deneme noktasına dönüş isteği verir.
// Game içinde istek verilebilir; kare sonunda servis edilir. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool RestoreCheckpoint(void);
// Geliştirme zaman şeridi ve dal kontrollerini açar/kapatır.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Dönüş yok.
void TimeTools(bool enabled);
// Gerçek değerlendiricinin sonuçlarını ve son değişim kaydını açıklar.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | 2049 baytlık geçici açıklama; sonraki ChoiceWhy çağrısında yenilenir. Değiştirme/free etme.
const char* ChoiceWhy(const char* key);
// İlk başarısız koşulun son değişim adımını verir.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | İlk başarısız koşulun son yazıldığı simülasyon adımı; kayıt yoksa -1.
i64 ChoiceCauseStep(const char* key);
// Dalın anlatı anlarını (kayıtlı seçimler) listeler; simülasyon gerekmez.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | An sayısı (en fazla 256); geçersiz dal ya da meşgulse -1.
int StoryMoments(int branch);
// Listelenen anın adımını, diyaloğunu, düğümünü, seçimini ve kaynak satırını verir.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | Başarıda true; aralık dışında false.
bool StoryMomentAt(int index, MagStoryMoment* out);
// Seçimden hemen önceki ana gider (snapshot + arka planda yeniden yürütme); seçenekler kural çalıştırıcısıyla StoryText içinde açıklanır.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | İstek kabul edildiyse true; sonuç StoryBusy false olunca StoryText içinde.
bool StorySeek(int index);
// O anda adlı yeni dal açar, farklı seçimi uygular ve eski dalın kalan girdilerini arka planda yeniden yürütür.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | İstek kabul edildiyse true; sonuç StoryText ve StorySource.
bool StoryRetake(int index, const char* choice, const char* name);
// Film şeridi işlemi (ana gitme ya da yeniden yürütme) sürüyorsa true.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | Sürüyorsa true.
bool StoryBusy(void);
// İki dalı adım adım karşılaştırır: ilk farklı durum ve ilk farklı girdi; seçimler ve etkileri StoryText içinde.
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | İlk ayrışma adımı; aynıysa -1; hata -2.
int StoryCompare(int a, int b);
// Son film şeridi sonucunun açıklaması (seçenekler, neden, ayrışma).
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | 4096 baytlık geçici metin; değiştirme.
const char* StoryText(void);
// Son açıklamanın kaynağı: diyalog, seçim anahtarı, dosya ve satır (Kaynağa git).
// Geçmiş kaydı açıkken (TimeTools), ana oyun iş parçacığında; işlem sürerken dış adımlar bekler. | Kaynak varsa true.
bool StorySource(MagStoryMoment* out);
// Geliştirme görünümlerini açar: VIEW_WORLD, VIEW_COMBAT, VIEW_BEHAVIOR, VIEW_ACTION (birleştirilebilir).
// Geliştirme araçları. | Dönüş yok.
void DebugView(int views);
#endif
