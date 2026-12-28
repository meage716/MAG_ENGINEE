# MAG Engine kullanım kılavuzu

Bu kılavuz motoru hiç bilmeyen biri içindir. Önce ekranı tanırsın, sonra baştan sona küçük bir oyun kurarsın, sonra da yapmak istediğin şeyi tablolardan bulursun.

- **Hemen başlamak istiyorsan:** [Kurulum](#1-kurulum) ve [İlk oyun: Kayıp Anahtar](#4-ilk-oyun-kayıp-anahtar). Oyun kodsuz kurulur, yaklaşık bir akşam sürer.
- **Bir şeyi nasıl yapacağını arıyorsan:** [Nasıl yaparım?](#5-nasıl-yaparım) ve [Hikâye ve korku tarifleri](#6-hikâye-ve-korku-tarifleri).
- **Bir şey çalışmıyorsa:** [Sorun giderme](#10-sorun-giderme).
- **Bir ayarın bütün ayrıntısı:** [README.md](README.md). Bu kılavuz işi anlatır, README her düğmeyi ve her dosya satırını anlatır.

İçindekiler:

1. [Kurulum](#1-kurulum)
2. [Ekranı tanı](#2-ekranı-tanı)
3. [Sözcükler](#3-sözcükler)
4. [İlk oyun: Kayıp Anahtar](#4-ilk-oyun-kayıp-anahtar)
5. [Nasıl yaparım?](#5-nasıl-yaparım)
6. [Hikâye ve korku tarifleri](#6-hikâye-ve-korku-tarifleri)
7. [Kod ne zaman gerekir](#7-kod-ne-zaman-gerekir)
8. [Denemek, düzeltmek, yayınlamak](#8-denemek-düzeltmek-yayınlamak)
9. [Ekip olarak çalışmak](#9-ekip-olarak-çalışmak)
10. [Sorun giderme](#10-sorun-giderme)
11. [Kısayollar](#11-kısayollar)
12. [Sınırlar ve motorun yapmadıkları](#12-sınırlar-ve-motorun-yapmadıkları)

---

## 1. Kurulum

**Gerekenler:** Windows 10 ya da 11 ve Visual Studio'nun **C++ ile masaüstü geliştirme** bileşeni (editörü derlemek için). Oyununu oynayacak kişide bunların hiçbiri gerekmez.

Editörü aç:

```powershell
.\editor.bat
```

İlk açılış bir iki dakika sürer, çünkü editör senin bilgisayarında derlenir. Editör açıldıktan sonra siyah pencere yarım dakika daha çalışır: paketlemede kullanılan oynatıcıyı hazırlar. Kendiliğinden kapanır.

> PowerShell'de baştaki `.\` şarttır.

Motorun kendi örnek oyununu açmak istersen **Proje aç…** ile motor klasörünü seç. Editör örneğin bir kopyasını (`games/demo`) açar; orada her şeyi bozabilirsin.

---

## 2. Ekranı tanı

![Başlangıç ekranı](resim/01-baslangic.png)

Başlangıç ekranında bir proje açarsın, sonra **rolünü** seçersin. Rol, o işin ekranıdır; tek başına çalışıyorsan hepsi sensin. Rolü istediğin an üstten değiştirirsin, hiçbir şey kaybolmaz.

| Rol | Burada ne yapılır |
|---|---|
| **Seviye Tasarımcısı** | Odalar, eşyalar, duvarlar, kapılar, ışık, düşmanlar, kodsuz kurallar |
| **Animatör** | Çizilmiş animasyonları oyuna almak, vuruşlar, kare sesleri |
| **Senarist** | Konuşmalar, görevler, karakterler, belgeler, çeviri |
| **Sinematik** | Ara sahneler: kamera, katman, alt yazı, ses |
| **Ses** | Müzik, ortam sesi, adım sesleri |
| **UI/UX** | Menüler, göstergeler, yazı tipleri |
| **Yazılımcı** | Oyun kodu ve hata ayıklama |
| **Test** | Oyunu botlara oynatmak, bulunan hatalar |

Her rol ekranının düzeni aynıdır:

![Oda ekranı](resim/02-oda.png)

- **Sol, Varlıklar:** projenin içeriği. Çift tık açar, sağ tık yeniden adlandırır, çoğaltır, siler ve nerede kullanıldığını gösterir.
- **Orta:** çalışma alanın.
- **Sağ, canlı önizleme:** oyunun kendisi. Bir şeyi değiştirdiğin an burada görürsün. Önizlemeye tıklarsan klavye oyuna geçer, yürüyebilir ve oyunun sesini duyarsın (hoparlör düğmesi sesi kapatır).
- **Alt:** sorunlar. "Sorun yok" yazıyorsa her şey yerindedir.
- **Üst:** proje menüsü, rol, arama (**Ctrl+P**), notlar, geri al, kaydet, **Oyna** (**F5**).

Beş alışkanlık işini çok kolaylaştırır:

1. **Sağ tıkla.** Neredeyse her şeyin üstünde, onunla yapılabilecek işlerin listesi çıkar.
2. **Dosyayı bırak.** Resim, ses, Aseprite dosyası: Windows klasöründen tutup ekrana bırak, içeri alınır.
3. **Korkma, geri al.** **Ctrl+Z** oda, konuşma, ekran, dosya, hepsini geri alır. Ayrıca proje kendiliğinden yedeklenir (**⋯ → Yedekler…**).
4. **Ctrl+P ile ara.** Adını hatırladığın her şeyi bulur ve kendi ekranında açar.
5. **F1'e bas.** Bulunduğun ekranın kısayolları çıkar. Bu kılavuz da editörden açılır: **⋯ → Kullanım kılavuzu**.

---

## 3. Sözcükler

| Sözcük | Anlamı |
|---|---|
| **Oda** | Oyuncunun içinde yürüdüğü yer: ev, sokak, bahçe |
| **Nesne** | Odada duran bir şey: dolap, masa, kişi |
| **Alan** | Odada görünmeyen bir bölge; girince ya da çıkınca bir şey olur |
| **Kapı** | İki odayı bağlar |
| **Eşya** | Oyuncunun çantasına giren şey |
| **Şablon** | Bir düşmanın ya da nesnenin kalıbı: bir kez yaparsın, istediğin kadar koyarsın |
| **Bayrak (olay)** | "Oldu / olmadı" bilgisi: *anahtarı arıyor* |
| **Değer (sayı)** | Sayılan bilgi: *güven 7* |
| **Kart** | Konuşmadaki bir söz ya da seçim |
| **Kural** | "Şu olunca, eğer şöyleyse, şunu yap" |
| **Sinematik (ara sahne)** | Kendiliğinden oynayan sahne |
| **Ekran** | Menü, çanta, gösterge gibi arayüz |
| **Bot** | Oyununu senin yerine oynayan deneme oyuncusu |

---

## 4. İlk oyun: Kayıp Anahtar

Kuracağın oyun: Nermin Teyze bahçe kapısının anahtarını kaybetmiş. Oyuncu onunla konuşur, dolapta anahtarı bulur, geri verir, bahçeye çıkar ve oyun biter. İki oda, bir karakter, seçenekli konuşma, görev, kilitli kapı, ses, menü ve iki ara sahne var. Hiç kod yazmayacaksın.

Resimler, sesler ve karakter hazır: motor klasöründe **`examples/kilavuz`**. Windows'ta bu klasörü açık tut.

> Bu bölümdeki her adım, motorun testinde gerçek tıklamalarla yapılır (`tests/guide_tests.c`). Ekran görüntüleri de oradan gelir. Bir adım çalışmıyorsa sorun sende değildir, bildir.

### 4.1 Projeyi aç

1. Başlangıç ekranında **Yeni proje…**
2. Boş bir klasör seç ve adını `Kayıp Anahtar` koy. Klasörün adı oyunun adı olur.

Editör iki odalı, içinde yürünen bir oyun kurar. Sağdaki önizlemeye tıkla ve **W A S D** ile yürü; **Shift** koşturur. Mavi kutu oyuncudur, birazdan yerine karakter gelecek.

### 4.2 Oda: Nermin Teyze'nin evi

**Seviye Tasarımcısı** rolünü seç, soldan **Başlangıç** odasına tıkla, üstten **Nesneler** sekmesini aç. Hiçbir nesne seçili değilken sağ panel odanın kendisini gösterir.

1. **Başlık:** `Nermin Teyze'nin evi`
2. **Genişlik** `1120`, **Yükseklik** `672`. Görünüm odaya kendiliğinden sığar.
3. **Duvar** bölümünde **Stardew gibi** düğmesi: üst duvarın yüzü görünür, oda derinlik kazanır.
4. **Zemin rengi:** `5B4636`

Şimdi `examples/kilavuz` klasöründen `dolap.png`, `masa.png`, `saksi.png` ve `nermin.png` dosyalarını sırayla odaya bırak. Her biri bıraktığın yerde bir nesne olur.

![Eşyalar yerleşti](resim/03-esyalar.png)

- Nesneyi **sürükle:** taşınır. **Sağ üst köşesindeki sarı nokta:** büyütür, küçültür.
- Nesnenin altındaki küçük kutu **ayak izidir**: oyuncu oraya basamaz, ama arkasından geçebilir. 2.5D görünüm buradan gelir; önde olan arkadakini örter, bunu sen ayarlamazsın.

### 4.3 Kahraman

**Animatör** rolüne geç ve `kahraman.aseprite` dosyasını ekrana bırak. Motor dosyadaki etiketleri okur: *Bekle* ve *Yürü* klipleri dört yönüyle gelir.

![Kahraman](resim/04-kahraman.png)

Sağ panelde **Oyuncunun animasyonu yap** düğmesine bas. Önizlemede artık mavi kutu yerine kahraman yürür.

> Elinde Aseprite dosyası yoksa tek bir PNG de olur: durduğu resmi bırak, tek kareli karakter olur. Yönleri ayrı resimlerse adlarına yön yaz (`kahraman_on.png`, `kahraman_sol.png`) ve hepsini birlikte bırak.

### 4.4 Karakter ve yüzleri

**Senarist** rolüne geç, üstten **Karakterler** sekmesi.

1. **+ Yeni karakter**, adı `Nermin Teyze`. Adları istediğin gibi, Türkçe harflerle yazarsın.
2. `nermin_normal.png` ve `nermin_mutlu.png` dosyalarını birlikte ekrana bırak. İki **duygu** oluşur: *normal* ve *mutlu*. Duygunun adını dosyanın adından alır.

![Karakter ve portreler](resim/05-karakter.png)

### 4.5 Konuşma ve görev

**Diyaloglar** sekmesi, **+ Yeni diyalog**. Tuvalde bir kart belirir; tıkla, sağ panelde düzenle.

1. **Metin:** `Bahçe kapısının anahtarını kaybettim. Yardım eder misin?`
2. İki kez **+ Seçenek (oyuncu seçer)**. Yazıları: `Tabii, ararım.` ve `Anahtarı buldum!`
3. İlk seçeneğin **Koşul ve etki** satırını aç:
   - **+ Etki** bas. Yeni bir olay adı sorar: `Anahtarı arıyor`. Bu bir bayraktır, oyuncunun aramaya başladığını hatırlar.
   - Yine **+ Etki**, türünü **Görev başlat** yap, yeni görevin adı: `Kayıp anahtar`.
   - **Bir kez** aç.
4. İkinci seçeneğin **Koşul ve etki** satırını aç:
   - **+ Koşul**, türü **Eşya**, yeni eşyanın adı: `Bahçe anahtarı`. Oyuncuda anahtar yoksa bu seçenek seçilemez.
   - **+ Etki**, türü **Görev ilerlet**. Görevin tek adımı olduğu için ilerletmek onu bitirir.
   - **Bir kez** aç.
5. İkinci seçeneğin **Gider** listesinden **+ Yeni konuşma kartı** seç. Yeni kart bağlanmış olarak gelir: `Çok teşekkür ederim! Bahçe artık senin.` ve **Duygu:** *mutlu*.

![Konuşma tuvali](resim/06-konusma.png)

Sağ panelin üstündeki **Buradan oynat (önizlemede)** konuşmayı önizlemede hemen açar. Aşağıda iki sorun yazdığına dikkat et: *"Anahtarı buldum!" seçeneği hiç seçilemez, çünkü "Bahçe anahtarı" eşyasını veren yer yok.* Motor haklı, anahtarı henüz bir yere koymadın. Sıradaki adımda kendiliğinden kaybolacak.

### 4.6 Nermin konuşsun, dolapta anahtar olsun

**Seviye Tasarımcısı → Nesneler**. Nermin Teyze'ye tıkla, sağ panelde **Konuşma** listesinden konuşmanı seç. Artık oyunda yanına gelip **E**'ye basınca konuşur.

Dolap için bir **kural** gerekiyor. Üstten **Olaylar** sekmesi:

1. **+ Yeni kural: ne zaman?** listesinden **dolap · kullanılınca**.
2. **Eğer** bölümünde **+ Koşul** iki kez: birincisi **Yalnız bir kez**, ikincisi **Bayrak açık** ve `anahtari_ariyor`.
3. **O zaman** bölümünde ilk eylemi **Eşya ver** yap: `Bahçe anahtarı`, 1 adet.
4. **+ Eylem**, **Söyle:** `Dolabın arkasında bir anahtar buldun.`

![Dolabın kuralı](resim/08-kural.png)

Kuralın altında motorun yazdığı kod görünür. Okuman gerekmez; merak edersen oyun dilini böyle öğrenirsin.

### 4.7 Kilitli kapı ve bahçe

**Nesneler** sekmesine dön, sağ duvardaki kapıya tıkla. **Kilit (anahtar eşya)** listesinden **Bahçe anahtarı**'nı seç. Bitti: anahtarı olmayan geçemez.

![Kapının kilidi](resim/09-kapi.png)

**Götürdüğü odayı aç** seni ikinci odaya götürür. Orayı bahçe yap:

1. **Başlık** `Bahçe`, duvarlar **Sade**, **Zemin rengi** `3F5B3A`.
2. `agac.png` dosyasını iki kez bırak. İkinci seferde resim yeniden alınmaz, aynısı kullanılır.

![Bahçe](resim/10-bahce.png)

### 4.8 Ses

**Ses** rolü. `ruzgar.wav` ve `adim.wav` dosyalarını bırak; ▶ ile dinle.

1. **Oda** listesinden **Bahçe**, **Ortam sesi:** `ruzgar`.
2. Kütüphanede `adim` seçiliyken **+ Zemin (seçili sesle)**: artık her yerde adım sesi var.
3. **+ Yürüyüşe iki adım işareti:** sesin, ayağın yere bastığı karelerde çalmasını sağlar.

![Sesler](resim/11-ses.png)

### 4.9 Menüler

**UI/UX** rolü. Oyunun bütün ekranları küçük resimlerle dizilir; hepsinin hazır bir şablonu var.

![Arayüz galerisi](resim/12-arayuz.png)

Solda altta **Hazır ekranların hepsi** düğmesine bas. Ana menü, duraklatma (**P** ya da **Esc**), ayarlar, kaydet/yükle, envanter, görevler ve harita projeye eklenir ve yerlerine bağlanır. Oyunun artık menüyle açılır, başlığında projenin adı yazar.

![Ana menü](resim/13-menu.png)

Bir yazıya tıkla, sağda değiştir. Bir düğmeyi sürükle, yerini değiştir. Renkler ve yazı tipi sağdaki listededir.

### 4.10 Açılış ve son

**Sinematik** rolü. Şablonlardan **Açılış**'ı seç: gece gökyüzü, başlık, iki alt yazı ve yavaş bir kamera hazır gelir. Zaman çizelgesinde bir alt yazıya tıkla ve kendi cümleni yaz:

- `O sabah Nermin Teyze'nin sesi bütün sokağı uyandırdı.`
- `Yine bir şeyini kaybetmiş olmalıydı.`

![Açılış sahnesi](resim/14-sinematik.png)

Sonra **+ Yeni sahne → Son kartları**. Hiçbir katman seçili değilken sağ paneldeki **Bitince** bölümünde **Sonra** satırını **Ekran aç** yap ve ana menüyü seç: oyun bitince menüye döner. Kartlardan ikisinin yazısını değiştir: `O gün bahçe yeniden açıldı.` ve `Nermin Teyze anahtarı bir daha kaybetmedi.`

![Son sahnesi](resim/15-son.png)

Şimdi sahneleri oyuna bağla:

- **Açılış:** Seviye → Nermin Teyze'nin evi → oda panelinde **Girişte ara sahne: Açılış**. Yalnız ilk girişte oynar.
- **Son:** Bahçe'ye geç, **Olaylar → + Yeni kural → agac · kullanılınca**, eylemi **Ara sahne oynat: Son**.

![Son sahnesini açan kural](resim/16-son-kural.png)

### 4.11 Oyna

**F5**. Oyun baştan, tam ekranda açılır: menü, **Yeni oyun**, açılış sahnesi, ev. Baştan sona bir kez bitir. **F11** editöre döner.

### 4.12 Botlar da oynasın

**Test** rolü. **Hedef** listesinden **Görev bitti: Kayıp anahtar**, **Deneme** `24`, **Botları başlat**. Yarım dakikada 24 deneme oyuncusu oyununu yaklaşık 20 dakika oynar; takılan, donan, hata veren yeri bulur.

![Bot sonuçları](resim/17-test.png)

- **Kapsama** sekmesi hiç görülmeyen oda, kart ve seçenekleri söyler.
- **Rota** sekmesi oyunu en hızlı bitiren botun yolunu çizer.

![Kapsama](resim/18-kapsama.png)

![Rota](resim/19-rota.png)

### 4.13 Arkadaşına ver

Sol üstte projenin adına tıkla, **Oyunu paketle (dist)**.

![Proje menüsü](resim/20-paket.png)

Projenin içindeki `dist` klasöründe oyununun adını taşıyan bir klasör oluşur; içinde `Kayıp Anahtar.exe` ve `data` vardır. O klasörü sıkıştırıp gönder. Karşıdakinin hiçbir şey kurması gerekmez.

**Tebrikler, bir oyun bitirdin.** Bundan sonra yapacağın her oyun aynı adımların büyüğüdür.

---

## 5. Nasıl yaparım?

### Odalar ve dünya

| İstediğin | Nereden |
|---|---|
| Yeni oda | Varlıklar'daki **+** ya da Seviye → **Dünya** → boş yere sağ tık |
| İki odayı kapıyla bağlamak | Seviye → **Dünya** → bir odadan ötekine sürükle |
| Bağlantıyı kaldırmak | Dünya'da çizgiye tıkla, **Delete** |
| Odayı bölmek (iç duvar) | Nesneler → Ekle → **Duvar çiz (iç bölme)**, köşelere tıkla, **Enter** |
| Üstünden atlanan alçak duvar | Ekle → **Alçak duvar çiz (atlanır)** |
| Duvarların görünüşü, dokusu | Hiçbir şey seçili değilken oda paneli → **Duvar** |
| Zemini karolarla boyamak | Seviye → **Tilemap** → görselini seç, **Uygula**, boya |
| Tiled ya da LDtk haritası | Dosyayı seviye ekranına bırak |
| Boyalı, katmanlı sahne | Nesneler → Görseller → **Katmanlı sahne** |
| Kamera bir bölgede kalsın / yaklaşsın | Ekle → **Kamera bölgesi**; oda panelinde **Kamera ölçeği %** |
| Kata göre harita, işaretler | Dünya'da kat düğmeleri; oda panelinde harita işareti |
| Bir noktadan denemek | **Buradan oyna**, sonra tuvale tıkla |

### Nesneler

| İstediğin | Nereden |
|---|---|
| İncelenince yazı | Nesneye sağ tık → Davranış ekle → **İncelenebilir** |
| Saklanma yeri | Davranış ekle → **Saklanma yeri** |
| Kayıt noktası | Davranış ekle → **Kayıt noktası** |
| Okunan mektup, günlük | Senarist → **Belgeler** → yaz; sonra nesnede Davranış ekle → **Belge** |
| Kırılan sandık | Davranış ekle → **Kırılabilir** |
| İtilen sandık | Nesne paneli → **Fizik gövdesi** |
| Işık, mum, lamba | Davranış ekle → **Işık** ya da Ekle → **Işık** |
| Yaklaşınca duyulan ses (saat, damla) | Davranış ekle → **Ses kaynağı** |
| Hareketli nesne ya da kişi | Nesne paneli → **Animasyon** |
| Bir şey olunca ortaya çıksın | Nesne paneli → **Şu olunca var** |
| Yanında yürüyen yoldaş | Yaratığa sağ tık → Davranış ekle → **Yoldaş olsun (kapıdan da gelir)** |
| Kendi kendine konuşan kişi | Konuşmayı yaz; nesne panelinde **Ara laf** |
| Aynı nesneden çok koymak | **Ctrl+D**, ya da **Ctrl+C / Ctrl+V** (başka odaya da) |
| Yanlışlıkla oynamasın | Sağ tık → **Kilitle** |

### Kurallar (kodsuz)

Seviye → **Olaylar**. Her kural üç parçadır: **ne zaman**, **eğer**, **o zaman**.

- **Ne zaman:** nesne kullanılınca, alana girince ya da çıkınca, düşman ölünce ya da hasar alınca, boss evre değişince, yetenek kullanılınca.
- **Eğer:** eşyası var, bayrak açık, değer en az, görev sürüyor ya da bitti, can, şans, yalnız bir kez …
- **O zaman:** söyle, konuşma başlat, eşya ver ya da al, görev, ses, efekt, göster, gizle, ortaya çıkar, odaya git, ara sahne, ekran aç, bekle …

Aynı şeye birden çok kural yazabilirsin; üstteki önce çalışır.

### Konuşma ve hikâye

| İstediğin | Nereden |
|---|---|
| Hızlı yazmak | Senarist → **Senaryo** görünümü: düz metin yaz, **Ctrl+Enter** |
| Koşullu seçenek | Seçeneğin **Koşul ve etki** satırı |
| Duruma göre başka söz | Kartta **Akıllı cevaplar** |
| Bir kez söylenen söz | Seçenekte **Bir kez** |
| Tek kart içinde duyguyu değiştirmek | Kartı ikiye böl, her birine kendi duygusunu ver |
| Görevin adımları ve hedef yazısı | **Görevler** → adım sayısı, **Hedefler** |
| Hikâyenin haritası | **Bölümler**: her sahne bir kart; ▶ o sahneden başlatır |
| Ortadan denemek | Bölümler'de kartın **Oyun bu sahnede nasıl başlasın** bölümü |
| Seçmediğim seçenek ne yapardı | **Film şeridi** → **Bunu dene** |
| Karakterin adı sonradan öğrenilsin | Karakter → **Adı değişir** |
| Konuşma kutusunun görünüşü | Diyalog panelinde **Görünüş** ya da UI/UX → Konuşma kutusu |
| Cevap için süre vermek | Kartta **Ayrıntılar** → **Seçmek için süre (sn)**; altında **Süre dolunca** ne seçilsin |
| Bir satırı seslendirmek | WAV ya da OGG dosyasını kartın üstüne bırak, ya da karta sağ tık → **Ses dosyası bağla…** |
| Seslendirme sanatçısına liste | **Çeviri** → **Seslendirme listesi…**: her satır, kimin söylediği ve dosyanın adı |
| İkinci dil | **Çeviri** → dil kodu yaz (`en`), **+ Dil**; ya da tabloyu dışarı aktarıp çevirmene ver |
| Japonca, Çince | Aynı yol; oyunun yazı tipine o harfleri taşıyan bir dosya yükle. Satırlar harf arasından bölünür |

### Karakter ve dövüş

| İstediğin | Nereden |
|---|---|
| Aseprite'ı güncelledim, yenile | Animatör → animasyona sağ tık → **Aseprite'tan yeniden al** |
| Karakterin oyundaki boyu | Animatör → **Oyundaki boy**, ya da Seviye'de oyuncuyu köşesinden büyüt |
| Kareye ses ya da efekt | Zaman çizelgesinde kareye sağ tık |
| Vuruş dizisi (sol tık), atılma (Boşluk) | Animatör → **Dövüş** |
| Düşman yapmak | Seviye → Ekle → **+ Düşman şablonu**; animasyonunu, canını, hızını panelden ver |
| Devriye, bekçi, kovalama | Düşmana sağ tık → **Davranış ekle** |
| Boss: saldırılar, evreler, kapanan kapılar | Şablonda **Saldırılar** ve **Evreler**; odada **Boss dövüşü** |
| Güç, zırh, direnç | Veritabanı → **Statlar** → **Hazır set ekle** |
| Q, R gibi yetenekler | Veritabanı → **Yetenekler**; etkisini **Kural yaz** ile kur |
| Aynı çizim, başka renk | Animatör → **Paletleri düzenle…** |
| Üstüne giyilen şey, yara | Animatör → **Takılı parçalar** |

### Ses ve görünüm

| İstediğin | Nereden |
|---|---|
| Odanın müziği | Ses → oda seç → **Müzik** |
| Kovalanınca yükselen müzik | Ses → **+ Gerilim katmanı** |
| Zemine göre adım sesi | Ses → **Adım sesleri**; karoda Tilemap → **Malzeme** |
| Aynı ses hep aynı duyulmasın | Sesi seç → **Çeşitleme** |
| Işık duvarın arkasına geçmesin | Oda paneli → **Işık duvardan geçmez (proje)** |
| Oyuncu dolabın arkasında kaybolmasın | Oda paneli → **Oyuncunun önündeki saydamlaşır % (proje)** |
| Işık, eşyanın gölgesini yere düşürsün | Oda paneli → **Işık gölge düşürür % (proje)** |
| Güneşli ya da ay ışıklı sokak | Oda paneli → **Güneş ya da ay gölgesi**, sonra **Gölge düşer** |
| Sütun, yüz, taş ışıkta hacimli dursun | Nesne paneli → **Kabartı (ışıkta hacim)** → **Çizimden üret** |
| Karanlık oda | Oda paneli → **Karanlık %**, sonra birkaç ışık koy |
| Köşe kararması, gren, renk tonu | Oda paneli → **Görünüm** |
| Yağmur, kar, toz, sis | Ekle → **Parçacık: Yağmur** ve ötekiler |
| Duymayan oyuncu için "[kapı gıcırdadı]" | Ses → sesi seç → **Altyazı** |
| Koridor yankılansın, mağara uğuldasın | Ses → oda seç → **Yankı** |
| Duvarın ardındaki ses boğuk gelsin | Ses → **Duvarın arkasındaki ses boğuk (proje)** |
| Aynada yansıma, su | Ekle → **Ayna (duvarda)** / **Su yansıması** |

### Arayüz

| İstediğin | Nereden |
|---|---|
| Can çubuğu, eşya sayacı | UI/UX → **Hazır HUD**, sonra **+ HUD öğesi** |
| Tuşla açılan ekran (I: çanta) | Ekranın panelinde **Oyunda açan tuş** |
| Ölüm ekranı | **Oyunun ayarları** → **Hazır ölüm ekranını ekle** |
| Motorun yazdığı bir sözü değiştirmek | UI/UX → **Motorun yazıları** |
| Ekrandaki bir şeyin ayarı nerede | Önizlemede üstüne sağ tık: ayarı açılır |
| Yazı tipi | Ekranın panelinde **Yazı tipi**: altı hazır ya da kendi dosyan |
| Oyun kendisi kaydetsin | **Oyunun ayarları** → **Otomatik kayıt** |
| Konuşmayı geri okumak, hızlı geçmek | Hazır gelir (**TAB**, **CTRL** basılı); tuşları **Oyunun ayarları** → **Konuşma** |
| Oyun kolunun düğmeleri | **Oyunun ayarları** → **Oyun kolu** |
| Konuşanın ağzı oynasın, gözü kırpsın | Senarist → Karakterler → **Açık ağız**, **Kapalı göz** |
| Başarım | Seviye → Veritabanı → **Başarımlar** → **+ Yeni başarım**; koşulunu listeden seç |
| Bir parçayı her ekranda kullanmak | Öğeleri seç → sağ tık → **Bileşen yap** |

---

## 6. Hikâye ve korku tarifleri

Her tarif bir akşamlık iştir ve kodsuzdur.

**Karanlık koridor.** Oda panelinde **Karanlık** `80`. Oyuncuyu seçip ona ışık ver ya da duvara iki mum koy (Ekle → **Işık**). Ses'te odaya düşük bir ortam sesi ve bir yere damla sesi koy. Karanlıkta düşman da daha az görür.

**Kovalayan yaratık.** Yaratığa sağ tık → Davranış ekle → **Kovalasın**. Ekle → **Alan** ile koridorun sonuna bir alan çiz ve yaratığın panelinde **Kaçış alanı** olarak seç: oraya varan kurtulur. Yolun ortasına **Saklanma yeri** olan bir dolap koy. Ses'te **+ Gerilim katmanı** ekle; kovalama başlayınca müzik kendiliğinden kalınlaşır.

**Üç sona giden hikâye.** Senarist'te bir **değer** aç (`güven`). Seçeneklere **Değere ekle** etkisi ver. Son konuşmada üç seçenek yap, her birine koşul koy: *güven en az 8*, *güven en az 4*, koşulsuz. Her biri kendi sinematiğine gitsin. **Test → Hedef** ile botlara her sonu arattır; ulaşılamayan son varsa söylerler.

**Öteki yüz.** Seviye → **Dünya** → odaya sağ tık → **Öteki yüzünü yarat**. Odanın ters hâli oluşur; asıl odada değiştirdiğin her şey oraya da gelir. Orada bir dolabı sil, duvarı karart, bir şey ekle. Aynaya sağ tık → Davranış ekle → **Öteki yüze geçiş**.

**Çürüyen ev.** Veritabanı → **Bölgeler** → **+ Yeni bölge**. Odaları bölgeye kat. Oyuncu orada kaldıkça sayı artar; her düzeyde köşeler kararır, gren artar, düşmanlar güçlenir. Lekeleri **Şu olunca var: bölge düzeyi en az 2** ile koy: duvarlar gözünün önünde değil, odaya döndüğünde değişir.

**Önce ses, sonra görüntü.** Bir alan çiz, kuralı *girince, yalnız bir kez*: **Ses çal** (kapı gıcırtısı), **Bekle** `1500`, **Göster** (gölge), **Bekle** `400`, **Gizle**. Korku, gördüğünden çok beklediğindir.

**Boss.** Düşman şablonunda **Saldırı ekle**: hazır yedi saldırıdan üçü yeter. Her saldırının **Hazırlığı** oyuncunun göreceği işarettir, kısaltmadan önce iki kere düşün. **Evreler** `60 30`. Odada yaratığa sağ tık → **Boss dövüşü**: kapılar kapanır, müzik girer, yenilince açılır.

**Menünün arkasında yaşayan görüntü.** Sinematik → **Menü arkası** şablonu; kendi resimlerini katman yap. UI/UX → ana menü → **Arkada oynayan sahne**.

---

### Oyuncunun rahatlığı

Oyuncular hikâye oyununda bunları bekler. Hepsi motorda hazırdır; hazır **Ayarlar** ekranını eklersen (UI/UX → **Hazır ekranların hepsi**) oyuncu da seçebilir:

| Ne | Oyuncu ne görür |
|---|---|
| Konuşma geçmişi | Konuşurken **TAB**: söylenen son 64 satır ve seçilenler |
| Kendiliğinden ilerleyen yazı | Ayarlar → Konuşma: yavaş, orta, hızlı |
| Okunmuş yazıyı hızlı geçme | **CTRL** basılı; okunmamış satırda ve seçimde durur |
| Süreli seçimi uzatma | İki kat süre ya da süresiz |
| Yazı hızı, sarsıntı, parlama, kol titreşimi | Ayarlar → **Ses, dil** ve **Görünüş** |
| Koşuyu basılı tutmadan | Ayarlar → Konuşma sayfasında **Koşu**: aç / kapa |
| Tuşları değiştirme | Hazır **Tuşlar** ekranı |
| Ses altyazısı, renk körlüğü düzeltmesi, yüksek karşıtlık, kullanılabilir şeylere işaret | Ayarlar → **Erişim** |

---

## 7. Kod ne zaman gerekir

Oda, konuşma, görev, sahne, menü ve çoğu bulmaca kodsuzdur. Kod, oyununa özgü bir kural istediğinde gerekir: özel bir mini oyun, alışılmadık bir silah, kendi sayaçların.

Kod **Yazılımcı** rolünde, `main.magc` dosyasında yazılır. Dil C'ye benzer, kaydedince oyun kapanmadan devreye girer. Bir projenin en kısa kodu şudur:

```c
void Start() { Room(ROOM_START); }
void Game() { PlayerControl(); }
```

Bir nesneye olay eklemenin kolay yolu: **Kod haritası**nda önizlemedeki nesneye tıkla, **+ kullanılınca olayı ekle**. Kod dosyaya eklenir, nesneye bağlanır, sen içini doldurursun:

```c
event DolapKullan() {
    if (Once(DOLAP_ACILDI)) {
        Sound(SOUND_KAPI);
        wait 400;
        AddItem(ITEM_FENER, 1);
        Say("Rafın arkasında bir fener vardı.");
    } else {
        Say("Boş.");
    }
}
```

Bilmen gereken beş şey:

- İçeriğin adı koda büyük harfle gelir: `item.fener` → `ITEM_FENER`, `sound.kapi` → `SOUND_KAPI`, oda `start` → `ROOM_START`.
- `Get`, `Set`, `Add` her şeyi okur ve değiştirir: `Set(PLAYER, WALK_SPEED, 180);`
- Oyunun değerleri `GAME` üzerindedir: `Add(GAME, GUVEN, 1);`
- `wait 400;` 400 milisaniye bekler, oyun durmaz.
- Yazarken öneri listesi açılır: motorun fonksiyonları ve projendeki adlar. **Enter** yazar, **Ctrl+Boşluk** listeyi elle açar.
- Yanlış yazdığın adın doğrusunu editör önerir. **API** sekmesinde her fonksiyonun açıklaması ve örneği var; **İmlece ekle** kodu senin yerine yazar.

Kuralların ürettiği kod `// @rules-begin` ile `// @rules-end` arasındadır. Oraya elle yazma, editör yeniden yazar.

Dilin tamamı: [README, bölüm 4](README.md#4-oyun-kodu-oyun-dili-magc). Fonksiyonlar: `docs/reference/functions.md`.

---

## 8. Denemek, düzeltmek, yayınlamak

**Önizlemede:** geri sarma düğmesi son saniyeleri geri alır; hatayı gördüğün an geri sar ve kare kare izle. Göz simgesinden oyunu yavaşlatabilir, geçilmez yerleri ve düşmanların görüşünü açabilirsin.

**Botlarla:** her büyük değişiklikten sonra **Botları başlat**. Bulgu çıkarsa:

1. Bulguya çift tık: önizleme o ana kadar aynısını oynatır ve durur.
2. Düzelt.
3. **+ Teste ekle:** bot aynı oyunu bir daha oynar; hata geri dönerse söyler.

**Kurallarla:** Test → **Kurallar** → "Anahtar bir kez alınınca kaybolmaz" gibi hep doğru kalması gerekenleri yaz. Botlar ve sen oynarken editör denetler.

**Oyuncularla:** Test → **Oyuncu kaydını aç**, sonra paketle ve bir arkadaşına ver. Oyun, kendi klasöründeki `playtest` klasörüne arkadaşının nereden geçtiğini, nerede öldüğünü ve takıldığını yazar (internete bir şey gönderilmez). O dosyayı sana göndersin, editöre bırak: odaların üstünde yolu ve işaretleri görünür. Oyun çökerse `crash` klasöründeki rapor hatanın yerini söyler.

**Yayın öncesi liste:**

- [ ] Sorunlar listesi boş.
- [ ] Botlar "Hepsi" kişiliğiyle ve **Uç durumlarla** açıkken bulgu vermiyor.
- [ ] Kapsama'da görülmeyen oda, konuşma ya da son yok.
- [ ] Oyunu baştan sona paketlenmiş hâliyle bir kez bitirdin.
- [ ] Başka bir bilgisayarda açtın.
- [ ] Kaydet, çık, aç, yükle çalışıyor.

Yayından sonra düzeltme yaparsan oyuncunun eski kaydı yine açılır. Tek kural: yayınlanmış bir eşyanın, görevin ya da bayrağın **iç adını değiştirme**; görünen adını istediğin gibi değiştirebilirsin.

---

## 9. Ekip olarak çalışmak

- **Herkes kendi rolünde.** Oda, konuşma, ekran ve sahne ayrı dosyalardır; iki kişi aynı anda ayrı dosyalarda çalışabilir.
- **Notlar:** üst çubuktaki **Notlar** bulunduğun odaya, konuşmaya ya da ekrana not bırakır. Yazanın adı ve tarihi görünür; notlar projeyle birlikte taşınır.
- **Hatalar ortak:** Test → **Hatalar** listesi proje klasöründedir, ekip aynı listeyi görür.
- **Parça paylaşmak:** Veritabanı → **Paket** seçtiğin içerikleri bütün resim ve sesleriyle tek dosya yapar (`.magpaket`). Karşıdaki dosyayı editöre bırakır.
- **Projeyi paylaşmak:** şimdilik git ya da ortak klasör. Editörün kendi birleştirme aracı henüz yok; aynı dosyada aynı anda iki kişi çalışmasın.
- **Yapay zekâya sormak:** bir soruna ya da nesneye sağ tık → **Yapay zekâ için paketle…**. Editör ilgili her şeyi tek metinde toplar, kopyalayıp istediğin yardımcıya yapıştırırsın. Motor internete hiçbir şey göndermez.

---

## 10. Sorun giderme

| Ne oluyor | Neden | Ne yapmalı |
|---|---|---|
| Önizlemede ses yok | Önizleme seçili değil, hoparlör kapalı ya da hız %100 değil | Önizlemeye tıkla; hoparlör düğmesine bak |
| Önizleme siyah | Oyun duraklatılmış ya da bir sahnenin başında | ▶ bas; baştan başlat düğmesini dene |
| Klavye oyuna gitmiyor | Önizleme seçili değil | Önizlemeye bir kez tıkla (çerçevesi sarı olur) |
| Karakter kutu olarak görünüyor | Oyuncunun animasyonu seçilmemiş | Animatör → **Oyuncunun animasyonu yap** |
| Karakter koşarken yürüyor | Koşu klibi yok | Beklenen davranış; koşu klibi çizilince kendiliğinden kullanılır |
| Nesnenin içinden geçiliyor ya da uzaktan çarpılıyor | Ayak kutusu çizime uymuyor | Kutunun sağ alt köşesini sürükle |
| Yaratığın çevresi kırmızı | Duvarın ya da bir nesnenin içinde | Boş bir yere taşı; neden panelde yazar |
| Kapı açılmıyor | Kilitli ve anahtar yok, ya da kapının önü kapalı | Kapıya tıkla, kilidine bak; Sorunlar'ı oku |
| Seçenek gri | Koşulu tutmuyor | Senarist → **Değerler**'den değeri değiştirip dene |
| Kural çalışmıyor | Koşulu tutmuyor ya da "yalnız bir kez" zaten çalıştı | Test → **Dünya**: hangi değerin ne zaman, neden değiştiği yazar |
| Ses çıkmıyor | Dosya türü ya da kanal kapalı | WAV (16 bit, 44100 ya da 48000) ya da OGG kullan; Ses → Karıştırıcı |
| Resim bulanık | Piksel sanatı küçültülmüş | Boyu %50, %100, %200 gibi seç; ya da resim boyalıysa **Boyalı çizim**i aç |
| Karakterin üstünde çizgi, kopuk parça | Karedeki çizim hatası | Animatör → **Denetim** satırına tıkla, kareyi gösterir |
| "Bu dosya okunamıyor" | Dosya elle bozulmuş | **Dosyayı aç** hatalı satırda açar; ya da **Yedekten geri getir** |
| "Oyun çöktü" | Koddaki bir hata | İleti satırı yazar; düzelt, yeniden başlat. Editör açık kalır |
| Paketlenmiyor | Sorunlar'da hata var ya da oynatıcı hazır değil | Hatayı düzelt; oynatıcı için editörü açtıktan sonra yarım dakika bekle |
| Yanlış bir şey sildim | | **Ctrl+Z**; olmadıysa **⋯ → Yedekler…** |
| Yazılar küçük | | **⋯ → Yazıyı büyüt** |
| Panel kayboldu | Bölümü kapanmış ya da çok daralmış | Başlığına tıkla; **⋯ → Panelleri varsayılana döndür** |

---

## 11. Kısayollar

Her ekranda:

| Tuş | İş |
|---|---|
| **F5** / **Shift+F5** | Oyunu baştan / bu odadan oyna |
| **F11** | Önizlemeyi tam ekran yap ya da kapat |
| **Ctrl+S** | Her şeyi kaydet |
| **Ctrl+Z** / **Ctrl+Y** | Geri al / yinele |
| **Ctrl+P** | Her şeyi ara |
| **Ctrl+F** | Bulunduğun ekranda ara |
| **F2**, **Ctrl+D**, **Delete** | Yeniden adlandır, çoğalt, sil |
| **F1** | Bulunduğun rolün kısayolları |
| **Esc** | Seçimi bırak, pencereyi kapat |
| Tekerlek, orta tuş | Yakınlaştır, kaydır |

Rol rol en çok kullanılanlar:

| Rol | Tuşlar |
|---|---|
| Seviye | Oklar 1 birim taşır, **Shift** ile ızgara kadar; **R** döndürür, **F** aynalar, **+ / −** boy, **0** odayı sığdırır; Tilemap'te **B** fırça, **R** dikdörtgen, **F** doldur, **E** silgi, **I** damlalık |
| Animatör | **Boşluk** oynat, **← →** kare, **↑ ↓** klip |
| Senarist | **Tab** sonraki kart, **Enter** metni yaz, **F** sığdır |
| Sinematik | **Boşluk** oynat, **← →** 0,1 saniye, **K** anahtar koy |
| UI/UX | Oklar 4 birim, **Ctrl+G** grupla, **Alt** yapışmayı kapatır |
| Yazılımcı | Satır numarasına tık: kesme noktası; **Ctrl+Boşluk** öneri listesi |

Oyunda: **W A S D** yürü, **Shift** koş, **E** kullan, **P** ya da **Esc** duraklat, **M** harita, **Boşluk** atıl (dövüş varsa), sol tık vur.

---

## 12. Sınırlar ve motorun yapmadıkları

Bir oyunun sığacağı en büyük boylar:

| Ne | En çok |
|---|---|
| Oda | 256 |
| Bir odada nesne, alan ve yaratık | 256 |
| Bir odada ışık / parçacık kaynağı | 64 / 48 |
| Konuşma / kart / seçenek | 512 / 8192 / 4096 |
| Karakter / görev | 64 / 128 |
| Bayrak / değer | 512 / 512 |
| Eşya, ses, görsel | 4096 |
| Bir görselin boyu | 2048 × 2048 (kare sayfası 8192) |
| Çeviri satırı | Sınır yok |

Neden sınır var? Motor oyunun her anını saklar; geri sarma, kayıt ve botlar bu yüzden her zaman birebir aynı sonucu verir. Bunun için oyunun durumunun yeri baştan ayrılır. Oyunun anına girmeyen şeylerde (çeviri, metin, dosya sayısı) sınır ya yoktur ya da çok yüksektir. Birkaç saatlik bir hikâye oyunu bu sayıların küçük bir kısmını kullanır.

Motor şunları **yapmaz**:

- **İzometrik görünüm ve 3B oyun.** Kamera yukarıdan ve biraz önden bakar.
- **Windows dışı.** Telefon, konsol, Mac yok.
- **Her oyun kolu.** Xbox kolu ve onu taklit eden kollar çalışır; PlayStation kolu Steam üzerinden.
- **Çevrim içi oyun.**
- **Sağdan sola yazı.** Arapça ve İbranice yok; Japonca ve Çince var.
- **Kendiliğinden animasyon üretmek.** Kareleri sen ya da sanatçın çizer; motor onları alır, denetler, oynatır.
- **Ekip birleştirme aracı.** Şimdilik git.

Bunlardan biri oyunun için şartsa bunu baştan bil.
