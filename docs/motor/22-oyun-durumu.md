# 22 — Motorun yönettiği küçük oyun durumu

Uygulama `src/engine/core/game_state.c`; kullanıcı sözleşmesi
[oyun durumu dersindedir](../kullanici/README.md).

`MagGameState`, 64 bool bayrak ve 64 işaretli 64 bit sayı içerir. Dinamik ayırma,
hash tablosu veya nesne hiyerarşisi yoktur. Geçerli kimlik doğrudan dizi indeksidir.
Hedef derlemede yaklaşık 576 bayt tutar; diske yazılabilir bir ABI olarak sunulmaz.

## Sıfırlama ve odalar

`MagResetPackages` başlangıcında `MagResetGameState` çağrılır. Böylece normal
başlangıç ve zaman provasının başlangıçtan yeniden kurması aynı yolu kullanır.
Oda geçişinin yerel sıfırlaması bunu çağırmaz; oyunun ilerlemesi odalar arasında
korunur. Kullanıcıya açık genel sıfırlama fonksiyonu eklenmedi: tek bir değer
`SetFlag`/`SetValue` ile değiştirilebilir, bütün oyun `RestartGame` ile yeniden kurulur.

## Sayı güvenliği

`AddValue`, toplama yapmadan önce pozitif miktarda `value > INT64_MAX - amount`,
negatif miktarda `value < INT64_MIN - amount` kontrolünü yapar. Kontrol ifadesinin
kendisi de işaretli taşmaya girmez; `INT64_MIN` miktarı ayrıca test edilir.
Başarısızlıkta sayı yazılmaz. Bu atomiklik tek sayaç işlemine aittir; birden fazla
API çağrısı veya Once içindeki ödül işlemleri için işlem/rollback sistemi değildir.

`Once` normal bayrağı okuyup açar. İlk çağrı true, sonraki çağrılar false döner.
Salt sorgu `Flag`dır. Bu ayrım gelecekte dil bağlayıcısında ve editör düğümlerinde
okuma/yazma etkisini açık tutmak için önemlidir.

## Zaman işaretleri

Kaydedilen yeni bir adım öncesinde durumun küçük bir kopyası alınır. Adımdan
sonra değişiklik varsa `MAG_EVENT_STATE` biti işaretlenir. Aynı adımda geri alınan
değişiklik görünmez; bu net durum farkıdır, tam atama geçmişi veya neden açıklaması
değildir. Yapı sıfırlanmış bellekten başlar; alanlar yalnız yardımcılarla yazılır.
Yeniden yürütmede önceki işaretler kullanılır; kayıt dışı canlı devamda işaret yoktur.

Bu paket anlık durum görüntülerinden seek uygulamaz. Mevcut yeniden yürütme
mekanizması `Start` ve kayıtlı girdilerle durumu yeniden kurar. Kalıcı kayıt,
şema sürümleme, isimli proje kimlikleri ve düzenlenebilir durum denetçisi sonraki
işlerdir. Enum sayısını sonradan değiştirmek için henüz kayıt göçü sözleşmesi yoktur.

## Örnek ve doğrulama

Ana oyun ile `examples/ready.c` içindeki ilerleme bool'ları bayraklara taşındı.
UI'nin geçici aç/kapat bilgisi yerel kaldı. Mini oyunların bayrak bağlantısı açık
bir eşleme dizisindedir; enumların sıralarının denk gelmesine güvenilmez.

`game_state_tests.c` sayaç uçlarını, hatada değişmezliği, Once yeniden açmayı,
oda geçişinde korunmayı, F2/F3 işaretini, geçmişi yeniden kurmayı ve A/B ayrımını
gerçek motor döngüsünde denetler. Mevcut örnek testlerinin doğruladığı davranışlar
korundu; doğrudan eski bool okuyan ifadeler yeni `Flag` çağrılarına taşındı.
