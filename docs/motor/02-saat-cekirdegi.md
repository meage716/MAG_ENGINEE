# Saat çekirdeğinin kodu

Bu küçük adımın amacı, hikâyenin zamanını ve hangi aşamada olduğunu ayrı veriler olarak tutmaktır. Saati açık fonksiyon çağrılarıyla yönetiriz. [Hazır saat örneğinde](../../examples/story.c) bu çağrılar hareketle tetiklenir. Kullanıcı dosyası bu örnekten bağımsız ve boş tutulur. Saat kendiliğinden veya her karede `delta_time` eklenerek ilerlemez.

## 1. Veri: `StoryState`

`StoryState`, birbiriyle ilgili iki veriyi toplayan bir C yapısıdır:

```c
typedef struct {
    i64 time_ms;
    u32 stage_id;
} StoryState;
```

`i64`, projeye eklediğimiz `int64_t` kısaltmasıdır: işaretli 64 bit tam sayı. `time_ms` sıfır veya pozitif milisaniyedir; 10000 değeri 10. saniyeyi belirtir. `u32`, projede zaten bulunan işaretsiz 32 bit türdür. `stage_id` sıfır olmayan bir aşama kimliğidir.

Aşama kimlikleri sıra sayısı değildir. 2'den 1'e geçmeye çekirdek engel olmaz; hangi geçişin oyunda uygun olduğunu sonraki oyun kuralları belirler.

Saat `delta_time` üzerinden burada hesaplanmaz. Böylece görüntüleme hızı hikâyenin hangi durumda olduğunu kendiliğinden değiştirmez. Bu veri modeli tek başına bütün oyunu deterministik yapmış olmaz; mevcut hareket hâlâ kare başına `delta_time` kullanır.

## 2. Başlatma: `Engine_InitStory`

```c
bool Engine_InitStory(StoryState* story, u32 initial_stage);
```

Amaç: saati sıfıra, aşamayı verilen kimliğe ayarlamak. `story` yazılacak yapının adresidir; `initial_stage` başlangıç aşamasıdır. Başarıda `true`, boş işaretçi veya sıfır aşamada `false` döner. Başlatmayı tekrar çağırmak saati yeniden sıfırlar.

`StoryState story = {0};` tüm alanları sıfırlar ama aşama sıfır olduğu için henüz geçerli bir hikâye oluşturmaz. Diğer iki fonksiyondan önce `Engine_InitStory` çağrılmalıdır. Başlatılmamış yerel değişkenlerin içeriği okunmamalıdır.

## 3. İlerletme: `Engine_AdvanceStoryTo`

```c
bool Engine_AdvanceStoryTo(StoryState* story, i64 target_ms);
```

Amaç: saati belirtilen mutlak zamana ilerletmek. `target_ms=10000`, “10 saniye ekle” değil, “10. saniyeye git” demektir. Aynı hedef ikinci kez verilirse saat tekrar artmaz. Bu fonksiyon aşamayı değiştirmez.

Boş işaretçi, negatif hedef, geçersiz durum veya geçmişe giden hedef için `false` döner. Diğer geçerli hedeflerde `true` döner. Toplama yapılmadığı için `INT64_MAX` bile taşma oluşturmadan hedef olarak kullanılabilir.

Geçmişe gitmek daha sonra kayıt ve yeniden yürütmeyle eklenecek. Bu fonksiyon saati azaltmaz.

## 4. Aşama: `Engine_SetStoryStage`

```c
bool Engine_SetStoryStage(StoryState* story, u32 stage_id);
```

Amaç: aşamayı açık bir işlemle değiştirmek. Saate dokunmaz. Aynı aşamayı tekrar vermek başarılı bir etkisiz işlemdir. Boş işaretçi, sıfır aşama veya geçersiz mevcut durumda `false`; başarıda `true` döner.

## 5. Üç fonksiyonun birlikte kullanımı

```c
StoryState story = {0};
if (!Engine_InitStory(&story, 1)) return 1;
if (!Engine_AdvanceStoryTo(&story, 10000)) return 1;
if (!Engine_SetStoryStage(&story, 2)) return 1;
/* Son durum: time_ms = 10000, stage_id = 2. */
```

Bu parça `int` döndüren bir test veya konsol fonksiyonunun gövdesinde kullanılabilir. Oyunun `void GameUpdateAndRender` fonksiyonunda `return 1;` kullanılmaz; hazır saat örneği bu durumda hatayı nasıl saklayıp göstereceğimizi anlatır.

`&story` yapının adresini verir; fonksiyon asıl yapıyı bu adres üzerinden değiştirir. Sonuçları kontrol etmek, başarısız işlemi başarılı sanıp devam etmeyi önler. Bu örneğin aynı üç çağrısı `tests/story_time_tests.c` içinde çalıştırılır.

Üç fonksiyon da hatada mevcut veriyi korur. Her biri sabit iş yapar: zaman ve ek bellek maliyeti O(1)'dir; heap tahsisi yapılmaz.

## 6. Projeye yerleşimi ve test

Tür ve fonksiyon bildirimleri `src/engine/mag_engine.h`, uygulama `src/engine/core/story.c` içindedir. Derleme hiyerarşisi düzenlemesinden sonra kaynakları `src/mag_build.c` birleştirir; `build.bat` bu giriş dosyasını derler. Windows platformu modüllerin kaynak dosyalarını birleştirmez.

Normal derleme artık bu testleri otomatik çalıştırır. PowerShell'de:

```powershell
D:\MAG_ENGINE\build.bat debug --no-run
```

Test; başlangıcı, ders örneğini, saat/aşama bağımsızlığını, aynı hedefi, geriye gitmeyi, geçersiz girdilerde verinin korunmasını ve tam sayı sınırlarını kontrol eder. Kontroller optimize derlemede de çalışır; `assert` kullanımına bağlı değildir.

## 7. Fonksiyonun içini okuyalım: başlatma

`src/engine/core/story.c` içindeki uygulama:

```c
bool Engine_InitStory(StoryState* story, u32 initial_stage) {
    if (story == NULL || initial_stage == 0) {
        return false;
    }

    story->time_ms = 0;
    story->stage_id = initial_stage;
    return true;
}
```

`StoryState* story` bir yapı kopyası değil, değiştirilecek yapının adresidir. Fonksiyon bu adresin gösterdiği nesneye yazabilir. Adresin geçerli bir nesneyi göstermesi çağıranın sorumluluğudur; `NULL` denetimi serbest bırakılmış belleği veya rastgele adresi geçerli hale getirmez.

`NULL`, burada hiçbir nesneyi göstermeyen işaretçi değeridir. Tanımı için `<stddef.h>` eklenmiştir. `||` mantıksal VEYA'dır: adres boşsa **veya** aşama sıfırsa işlem reddedilir. Koşul doğru olduğunda `return false;` fonksiyonu hemen bitirir.

Kontroller yazma işlemlerinden önce gelir. Hatalı çağrı bu yüzden eski veriyi bozmaz. `story->time_ms`, adresin gösterdiği yapının zaman alanıdır; `(*story).time_ms` ifadesinin kısa yazımıdır. İki atama geçerli başlangıcı kurar; son `return true;` çağırana başarı bildirir.

Bu fonksiyon önceki alanları okumadığı için sıfırlanmış bir yapıyı başlatabilir; daha önce başlatılmış yapıyı da sıfıra döndürür. Bunu her karede çağırmamak gerekir.

## 8. İlerletme kodu: mutlak hedef

```c
bool Engine_AdvanceStoryTo(StoryState* story, i64 target_ms) {
    if (story == NULL || target_ms < 0) {
        return false;
    }
    if (story->stage_id == 0 || story->time_ms < 0 || target_ms < story->time_ms) {
        return false;
    }

    story->time_ms = target_ms;
    return true;
}
```

İlk koşul adresi ve hedefin negatif olup olmadığını kontrol eder. İkinci koşul mevcut durumun geçerli olmasını ve hedefin geçmişte olmamasını ister. Adres kontrolü önce yapıldığı için ikinci koşul `NULL` üzerinden alan okumaz.

Başarıda tek alan yazılır: `time_ms = target_ms`. `+=` kullanılmadığına dikkat et. Önce 10000, sonra tekrar 10000 verirsen sonuç 20000 olmaz. Eşit zaman kabul edilir; karşılaştırma `<` olduğu için yalnız daha küçük hedef reddedilir.

Bu fonksiyon olayları hesaplamaz, hareketi simüle etmez, uyumaz ve bilgisayarın gerçek saatini okumaz. Şimdiki görevi geçerli mutlak zamanı saklamaktır. Olay işleme ve tekrar oynatma ayrı gelecek paketlerdir.

## 9. Aşama kodu: tek sorumluluk

```c
bool Engine_SetStoryStage(StoryState* story, u32 stage_id) {
    if (story == NULL || stage_id == 0) {
        return false;
    }
    if (story->stage_id == 0 || story->time_ms < 0) {
        return false;
    }

    story->stage_id = stage_id;
    return true;
}
```

İlk koşul girdiyi, ikinci mevcut yapıyı doğrular. Son atama yalnız `stage_id` alanını değiştirir. Fonksiyonda zaman ataması bulunmaması saat ile aşamanın bağımsız tutulmasını sağlar. Kimliklerin hangi sırada ilerleyeceğini çekirdek belirlemez; oyun dosyasındaki kurallar belirler.

Örneğin 1'den 2'ye geçmek geçerlidir. 2'den 1'e geçmek de çekirdek açısından geçerlidir. Buna karşılık 0, bu dersin sözleşmesinde geçersiz kimliktir. `u32` işaretsiz olduğundan negatif aşama kullanma; negatif bir sayının bu türe dönüştürülmesi beklenmedik büyük bir kimlik üretir.

## 10. Hata kontrolü ile bütün işlemin başarısı aynı şey mi?

Her fonksiyon **kendi başarısız çağrısında** veriyi değiştirmez. Üç başarılı/başarısız çağrıdan oluşan bir dizinin tamamı otomatik geri alınmaz. Örneğin başlatma ve ilerletme başarılı, aşama ataması başarısızsa saat ilerletilmiş halde kalır.

Henüz bir olay işlemi veya işlem grubu için atomik geri alma sistemi kurmadık. hazır saat örneği'deki örnek yalnız mevcut fonksiyonların ayrı sözleşmelerini kullanır. İleride olaylar ve sanal makine eklenirken bütün olayın hata halinde geri alınması ayrıca uygulanacak.

Bu dosyadaki değişikliklerin maliyeti üç kısa doğrulama ve atama yordamıdır. Sabit sayıda işlem ve ek alan kullandıkları için O(1) deriz; bu, sıfır süre veya bütün oyunun O(1) olduğu anlamına gelmez.

Öncelik güncellendi: önce genel motorun bellek, oyun durumu, girdi ve zaman döngüsü temelleri tamamlanacak. Hikâye sistemi bunların üzerinde bir modül olarak ilerleyecek. Güncel sıra ve tek dosyada oyun yazma hedefi proje README dosyasındadır.

Anlatım düzeni için başvuru: [Standart C Programlama Dili](https://www.kadifeli.com/fedon/stdcprtr.php). Bu notlar ve örnekler MAG Engine için özgün olarak yazılmıştır.

