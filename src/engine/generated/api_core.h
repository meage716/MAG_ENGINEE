// GENERATED from api/catalog.inc. Edit source, then run catalog.bat.
#ifndef MAG_GENERATED_CORE_H
#define MAG_GENERATED_CORE_H
// Kararlı içerik kimlikleri ve dosya türleri listesini yükler.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Project(const char* file);
// Veri dosyasından oyun ayarlarını atomik olarak yükler.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Settings(const char* file);
// Bütün paketlerdeki en son hatayı paket adıyla birlikte okur.
// Start veya Game; Debug derlemede aynı hatalar ekranın sol altında kendiliğinden görünür. | Motorun tuttuğu metin, örn. "ODA: ..."; değiştirme/free etme. Etkin hata yoksa boş metin.
const char* Error(void);
// Görülen hataları okundu sayar; yeni bir hata gelene kadar Error() boş döner.
// Start veya Game; istenildiği zaman. | Dönüş yok.
void ClearError(void);
// Oyun saatini milisaniye olarak verir; konuşma, mini oyun ve oda geçişinde durur.
// Start veya Game; saati okur, ilerletmez. | Mevcut saat, tam sayı milisaniye.
i64 Time(void);
// Oda yerel bir işi gecikmeden sonra bir kez çalıştırır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Geçerli kimlik; hata veya bulunamama halinde -1.
int After(int milliseconds, void (*action)(void));
// Oda yerel bir işi belirtilen aralıkta tekrarlar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Geçerli kimlik; hata veya bulunamama halinde -1.
int Every(int milliseconds, void (*action)(void));
// Bekleyen zamanlı işi iptal eder.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Cancel(int job);
// İki uç dahil rastgele tam sayı üretir; RNG ilerler.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | İki uç dahil sayı; ters aralıkta minimum ve Error().
int Random(int minimum, int maximum);
// Tekrarlanabilir rastgele dizinin tohumunu ayarlar.
// Genellikle Start içinde; tekrar çağırmak rastgele diziyi yeniden başlatır. | Dönüş yok.
void RandomSeed(u32 seed);
// Nesnenin özelliğini okur. PLAYER, CAMERA, GAME (bayrak/sayaç) ve nesne tutamaçlarının hepsinde aynı kalıp.
// Start veya Game; durumu değiştirmez. | Özelliğin değeri; geçersiz tutamaç veya o nesnede olmayan özellikte 0. Tam sayı ve enum özellikler de sayı olarak döner.
f32 Get(int object, int property);
// Nesnenin özelliğini yazar. GAME ile oyun bayrağı/sayacı; ANIMATION/SPRITE ile içerik kimliği atanır.
// Start veya Game. | Başarıda true; geçersiz değer, salt okunur özellik (MOVING, BEHAVIOR, PHASE) veya o nesnede olmayan özellikte false ve durum değişmez.
bool Set(int object, int property, f32 value);
// Özelliğe ekler. GAME sayaçları tam sayı olarak toplanır.
// Start veya Game. | Set ile aynı.
bool Add(int object, int property, f32 amount);
// GAME bayrağı ilk kez açılırken true döner; sonraki çağrılar false. Sayaçta 0 ise 1 yapar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Once(int id);
// TEMPLATE_* şablonundan nesne kurar: tür, ölçü, can, hasar, hız, boss, animasyon, görsel ve davranış.
// Oda kurulurken veya oyun sırasında. | Nesne tutamacı; hata halinde -1.
int Spawn(f32 x, f32 y, int template_id);
// Ayak kutusu verilen oda nesnesini oluşturur.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Geçerli kimlik; hata veya bulunamama halinde -1.
int Prop(f32 x, f32 y, f32 width, f32 depth);
// Görünmez alan kurar. Oyuncu girince/çıkınca On(alan, ON_ENTER/ON_EXIT) çalışır; Inside ile sorgulanır.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Geçerli kimlik; hata veya bulunamama halinde -1.
int Area(f32 x, f32 y, f32 width, f32 depth);
// Bu odadaki adlı nesneyi bulur: oda verisindeki prop, area ve spawn adları.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Geçerli kimlik; hata veya bulunamama halinde -1.
int Find(const char* name);
// Nesne kimliğinin hâlen canlı olduğunu sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Exists(int object);
// Nesneyi ve ona bağlı oda davranışlarını kaldırır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Remove(int object);
// Nesneyi çarpışma kontrolüyle yerleştirir; PLAYER ve CAMERA da kabul eder.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Place(int object, f32 x, f32 y);
// Nesneye doğrusal hareket hedefi verir; yol bulma yapmaz.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MoveTo(int object, f32 x, f32 y);
// Engeller etrafından hedefe gitme davranışı bağlar.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | İstek kabulü; ulaşılmazsa BEHAVIOR_BLOCKED.
bool Navigate(int object, f32 x, f32 y);
// Kamerayı veya bir nesneyi hedefe bağlar.
// Start, oda kurucusu veya Game. | Başarıda true; desteklenmeyen hedef veya geçersiz mesafede false.
bool Follow(int object, int target, f32 distance);
// Mevcut konum ve hedef arasında devriye bağlar.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Bağlandıysa true; rota bulunacağını garanti etmez.
bool Patrol(int object, f32 x, f32 y);
// Mevcut devriyeye veya sabit noktaya gözcülük ekler.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Başarı; önce Patrol sonra Guard çağır.
bool Guard(int object, f32 radius);
// Nesnenin hareketini ve davranışını (devriye, takip, yol bulma) durdurur; Stop(CAMERA) kamera takibini kapatır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Stop(int object);
// Mesafe ve görüş engelini denetler.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Oyuncu görüşteyse true; 360 derece görüş.
bool Sees(int object, f32 radius);
// Son tamamlanan adımda oyuncu bölge içinde mi sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Inside(int trigger);
// Nesnenin olayına EVENT fonksiyonu bağlar: kullanınca, alana girince/çıkınca, varınca, hasar alınca, ölünce, mini oyun bitince, adım atınca.
// Start, ROOM veya oyun sırasında; tek ana iş parçacığı. | Başarıda true; geçersiz nesne/olay veya 128 bağlantı dolu ise false.
bool On(int object, int kind, void (*action)(void));
// Oyuncuya veya düşmana vuruş hissi, hasar animasyonu ve yenilgiyle birlikte hasar verir.
// Game veya zamanlanmış iş. | Hasar uygulandıysa true; dokunulmazlık, kaçınma, ölü hedef veya geçersiz değerde false.
bool Damage(int object, int amount);
// Çalışan olayın sahibini verir: kapı, alan, nesne ya da oda tutamacı.
// EVENT/ROOM fonksiyonu veya On ile bağlanan betik fonksiyonu içinde. | Olayın sahibi; olay dışında -1.
int Self(void);
// Oyuncuyu oluşturur veya konumlandırır.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Player(f32 x, f32 y);
// Hazır oyuncu kontrolü: yürü, koş, saldır, kaçın. Envanter açıkken saldırmaz.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Dönüş yok.
void PlayerControl(void);
// Tuşun veya eylemin bu adımda yeni basıldığını sorgular.
// Game içinde; her adım yeniden sor. | Basış kenarında true; aksi halde false.
bool Pressed(int input);
// Tuşun veya eylemin basılı tutulduğunu sorgular.
// Game içinde; her adım yeniden sor. | Basılıysa true; aksi halde false.
bool Held(int input);
// Tuşun veya eylemin bu adımda bırakıldığını sorgular.
// Game içinde; her adım yeniden sor. | Bırakma kenarında true; aksi halde false.
bool Released(int input);
// Bir eylemi fiziksel tuşa bağlar; tercih kaydında saklanır.
// Start veya Game. | Başarıda true; geçersiz istekte false ve eşleme değişmez.
bool Bind(int action, int key);
// Game sırasında mantıksal ekran fare X konumunu okur.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
f32 MouseX(void);
// Game sırasında mantıksal ekran fare Y konumunu okur.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
f32 MouseY(void);
// ROOM_* odasına ertelenmiş geçiş ister; oda dosyası, kapılar, alanlar ve olaylar kendiliğinden kurulur.
// Start veya oyun sırasında; geçiş sonraki adımda uygulanır. | Başarıda true; bilinmeyen oda veya devam eden geçişte false.
bool Room(int room);
// Etkin odanın ROOM_* tutamacını verir.
// Motorun ana iş parçacığında salt sorgu. | ROOM_* tutamacı; veri odası yoksa -1.
int Here(void);
// ROOM_* odasına ya da kapının hedefine geçer.
// Olay fonksiyonu veya Game içinde. | Başarıda true; geçersiz hedef veya devam eden geçişte false.
bool Go(int target);
// Duvar kenarında ROOM_* odasına açılan kapı kurar. Kullanım olayı bağlanmazsa kendiliğinden geçer.
// Oda kurulurken (ROOM veya oda verisi); duvarlar açık olmalı. | Kapı tutamacı; hata halinde -1.
int Door(MagSide side, f32 offset, int room);
// Odanın dünya boyutunu ayarlar.
// Oda kurucusunda veya uygun dünya durumunda; önce oda boyutunu kur. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool RoomSize(int width, int height);
// Eşya adedini artırır (en fazla 999).
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Başarı.
bool AddItem(int item, int count);
// Yeterli eşya varsa adedi azaltır; yoksa hiçbir şey değişmez.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Başarı.
bool SpendItem(int item, int count);
// Envanterde eşya adedini okur.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | İmzadaki türde mevcut değer; özel sınır/hata koşulları aşağıda.
int ItemCount(int item);
// İki farklı eşya arasında eşit adet atomik takas yapar.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Başarı; başarısızlık iki adedi de korur.
bool TradeItem(int give, int take, int count);
// Eşyayı kullanır: verideki heal/weapon etkisini uygular ve keep yoksa bir adet harcar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool UseItem(int item);
// Nesneyi toplanabilir yapar: oyuncu kullanınca eşya eklenir ve nesne kalkar.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Yalnız alınan adımda true.
bool Pickup(int object, int item, int count);
// Envanteri MENU eylemiyle (varsayılan P) açıp kapatılır yapar; açıkken çizer.
// Game içinde her kare. | Dönüş yok.
void Inventory(void);
// Konuşmayı başlatır.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool Talk(int id);
// Hazır konuşma panelinde bir metin açar.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Say(const char* text);
// Konuşma panelinin açık olup olmadığını sorgular.
// Motorun ana iş parçacığında salt sorgu; giriş sorgularını Game içinde kullan. | Koşul sağlanıyorsa true; aksi halde false.
bool Talking(void);
// Başlamamış görevi başlatır.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool StartQuest(int id);
// Görevi ilerletir; son adımda ödülleri tek işlemde verir.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Başarıda true; geçersiz kimlik/evre, kapasite veya uygulama hatasında false.
bool AdvanceQuest(int id);
// Görevi başarıyla veya başarısız bitirir; başarıda kalan adımlar tamamlanır ve ödüller verilir.
// Oyun sırasında; anlatı Start içinde yüklenmiş olmalı. | Başarıda true; görev etkin değilse false.
bool EndQuest(int id, bool success);
// Görev durumunu verir: 0 başlamadı, 1 sürüyor, 2 başarılı, 3 başarısız.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | 0 başlamadı, 1 aktif, 2 tamamlandı, 3 başarısız; geçersiz kimlikte -1.
int Quest(int id);
// Tamamlanan görev adımlarını okur; geçersiz -1.
// Narrative: Start içinde Project sonrasında, sahne kurulmadan önce. Diğerleri ana oyun iş parçacığında. | Tamamlanan adım sayısı; geçersiz kimlikte -1.
int QuestStep(int id);
// Nesneyi mini oyuna bağlar: oyuncu kullanınca başlar, kazanılınca kilitlenir, kaybedince yeniden denenebilir.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | Başarı; okunmamış sonuç varken yeniden başlatmaz.
bool MiniTask(int object, int mini);
// Uygun durumda tanımlı mini oyunu başlatır.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool MiniStart(int id);
// Mini oyun sonucunu tüketmeden sorgular.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | MINI_NONE/RUNNING/WON/FAILED/CANCELLED; geçersizse -1.
int MiniStatus(int id);
// Bitmiş sonucu yalnız bir kez verir.
// Ayarlar Start içinde; etkileşim/sorgular Game içinde. | MiniStatus değerleri; terminal sonuç okununca temizlenir.
int MiniResult(int id);
// Nesnede klip (CLIP_*) veya eylem (ACTION_*) oynatır.
// Oyun sırasında. | Başarıda true; uygun değilse false.
bool Play(int object, int what);
// Nesnede elle başlatılan klip veya eylem sürüyor mu?
// Salt sorgu. | Sürüyorsa true.
bool Playing(int object);
// SOUND_* sesini efekt kanalında bir kez çalar.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | Başarıda true; ses yüklü değilse false.
bool Sound(int id);
// Müzik grubunun döngülü parçasını değiştirir.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool Music(int id);
// Ses grubunun seviyesini yüzde olarak ayarlar.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool Volume(int bus, int percent);
// Belirtilen ses grubunu durdurur.
// Sound/ActionData C Start içinde; diğerleri Game veya kayıtlı olay içinde. | bool: sorgu/olay sonucu veya işlemin başarı durumu; tüketen sorgular işareti temizler.
bool StopAudio(int bus);
// Sabit boyutlu, ekrana bağlanan UI panelini açar.
// Start: ayarlar; Game: panel ve denetimler. | Başarı; en fazla 8 panel.
bool UIPanel(int anchor, int width, int height);
// Geçerli paneli kapatır.
// Start: ayarlar; Game: panel ve denetimler. | Dönüş yok.
void UIEnd(void);
// Açık UIPanel içinde metin satırı ekler; panel yoksa üst durum satırını yazar.
// Game içinde her kare. | Dönüş yok.
void UIText(const char* text);
// Fare/klavye ile etkinleşen düğme ekler.
// Start: ayarlar; Game: panel ve denetimler. | Tıklama veya odaklı Enter basışında true.
bool UIButton(int id, const char* text);
// Aç/kapat denetimi ekler.
// Start: ayarlar; Game: panel ve denetimler. | Yeni değer; oyun değişkenine ata.
bool UIToggle(int id, const char* text, bool value);
// Yüzde ayarı ekler.
// Start: ayarlar; Game: panel ve denetimler. | Yeni yüzde; oyun değişkenine ata.
int UISlider(int id, const char* text, int value);
// Hazır arayüzün yardım metnini ayarlar.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void UIHint(const char* text);
// Açık renk parametresiyle dolu dikdörtgen çizer.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Rect(f32 x, f32 y, f32 width, f32 height, u32 color);
// Açık renk parametresiyle metin çizer.
// Game içinde; adım/kare isteğini her çağrıda yeniden ver. | Dönüş yok.
void Text(f32 x, f32 y, u32 color, const char* text);
// Oyunun kendi durum yapısını kayda ve geri sarmaya dahil eder; kayıt araçlarını açar.
// Start içinde, oda kurulmadan önce. | Başarıda true; geçersiz boyutta false.
bool State(void* state, int bytes, int version);
// Eski sürümdeki oyun durumunu yeni State yapısına çeviren fonksiyonu bildirir.
// Start kurulumu; dosya/kayıt fonksiyonlarının koşulları aşağıda. | Başarıda true; geçersiz girdi veya uygun olmayan durumda false.
bool Migration(int from_version, bool (*convert)(const void*, int, void*, int));
// Tam durumu ve dal ağacını kaydetme isteği kuyruğa alır.
// Game içinde istek verilebilir; kare sonunda servis edilir. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool SaveGame(const char* name);
// Tam durum ve dal ağacını yükleme isteği kuyruğa alır.
// Game içinde istek verilebilir; kare sonunda servis edilir. | true istek kabul edildi demektir; tamamlanma sonucu Error()/SaveStatus üzerinden okunur.
bool LoadGame(const char* name);
// Oyunun yeniden başlatılmasını talep eder.
// Kurulum veya etkin simülasyon; tek ana iş parçacığı. | Dönüş yok.
void RestartGame(void);
// Oyun betiğini derler ve Start fonksiyonunu işlemsel çalıştırır.
// C Start içinde, kaynak ve proje kurulumu sırasında. | Başarıda true; okuma/derleme/yürütme hatasında false.
bool Script(const char* file);
// Adlandırılan parametresiz void betik fonksiyonunu işlemsel çalıştırır.
// Ana oyun iş parçacığında; iç içe VM çağrısı reddedilir. | Başarıda true; olay bulunamazsa, betik etkin değilse veya yürütme hatasında false.
bool ScriptEvent(const char* name);
// Her adımda kontrol edilen oyun kuralı. İlk ihlal adım numarasıyla hata kanalına yazılır.
// Game içinde her adım. | Koşulun kendisi.
bool Expect(bool condition, const char* text);
// Değeri geliştirme göstergesinde adıyla gösterir.
// Game içinde. | Dönüş yok.
void Watch(const char* name, f32 value);
// Olay fonksiyonu tanımlar ve program başlarken adıyla kaydeder. On, After, Every ve oda verisi bu adı kullanır.
// Dosya düzeyinde. | Dönüş yok; void(void) fonksiyon tanımlar.
#define EVENT(name) MAG_EVENT_DEFINE(name, #name)
// Oda kurulunca çalışan fonksiyon: ROOM(OFFICE) ROOM_OFFICE odasına girilince çalışır.
// Dosya düzeyinde. | Dönüş yok.
#define ROOM(name) MAG_EVENT_DEFINE(MagRoom_##name, "ROOM_" #name)
// Kullanıcının başlangıç/yeniden başlatma kurulum callback'idir.
// Motor çağırır; kullanıcı tanımlar. Doğrudan çağırma. | Dönüş yok.
void Start(void);
// Kullanıcının simülasyon callback'idir; kurulumda dt=0 ile de çağrılır.
// Motor çağırır; kullanıcı tanımlar. Doğrudan çağırma. | Dönüş yok.
void Game(void);
#endif
