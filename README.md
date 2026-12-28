# MAG Engine

Windows için, C17 ile yazılmış **2.5D hikâye ve macera oyunu motoru**. Yukarıdan ve biraz yandan bakılan odalarda geçen oyunlar içindir: keşif, konuşma, bulmaca, gizlenme, yakın dövüş, korku. Oyun editörde kurulur; kuralların çoğu için kod gerekmez.

![Seviye Tasarımcısı: örnek oyunun odası](docs/kullanici/resim/04-kahraman.png)

## Başla

```powershell
.\editor.bat
```

Gereken: Windows 10/11 ve Visual Studio'nun C++ bileşeni. Sonra [kullanım kılavuzundaki ilk oyunu](docs/kullanici/KILAVUZ.md#4-ilk-oyun-kayıp-anahtar) kur: iki oda, bir karakter, bir görev, menü ve son.

## Belgeler

| Belge | Kimin için |
|---|---|
| [Kullanım kılavuzu](docs/kullanici/KILAVUZ.md) | Oyun yapan herkes: ekranlar, adım adım ilk oyun, "nasıl yaparım" tabloları, sorun giderme. Editörde **⋯ → Kullanım kılavuzu** tarayıcıda açar |
| [Bütün özellikler](docs/kullanici/README.md) | Bir ayarın ya da dosya satırının ayrıntısı |
| [Fonksiyon listesi](docs/reference/functions.md) | Oyun kodu yazanlar |
| [Motorun içi](docs/motor/README.md) | Motoru değiştirenler |
| [100 maddelik ölçü](docs/HIKAYE_OYUNU_100.md) | Motorun neyi yapıp neyi yapamadığını merak edenler |

## Neler var

- **Sekiz rol, tek editör:** Seviye Tasarımcısı, Animatör, Senarist, Sinematik, Ses, UI/UX, Yazılımcı, Test. Oyun her ekranda yanda canlı oynar.
- **Dünya:** odalar, 3B görünen duvarlar, karolar, kapılar, ışık ve karanlık, parçacıklar, uçurumlar, kırılan nesneler, aynalar, odanın öteki yüzü, zamanla bozulan bölgeler.
- **Hikâye:** dallanan konuşmalar, görevler, karakterler, belgeler ve defter, çeviri, ara sahneler, hikâye panosu.
- **Oynanış:** kodsuz kurallar, envanter, gizlenme ve kovalama, yakın dövüş, yetenekler, evreli bosslar, mini oyunlar.
- **Kayıt ve zaman:** kayıt yuvaları, oyun güncellenince de açılan kayıtlar, geri sarma ve dallanan zaman.
- **Deneme:** farklı kişilikte botlar, ısı haritaları, görülmeyen içerik listesi, tekrar oynatılabilen hatalar.
- **Yayın:** tek tıkla paket; oynayanın hiçbir şey kurması gerekmez.

## Motoru geliştirirken

| Komut | Ne yapar |
|---|---|
| `.\build.bat` | Bütün denetimler ve testler, sonra örnek oyun |
| `.\build.bat --fast --no-run` | Günlük hızlı deneme |
| `.\catalog.bat` | Fonksiyon kataloğundan başlıkları ve belgeleri üretir |

Kaynak düzeni: `src/engine` (motor), `src/platform` (Windows), `src/editor` (editör, role göre klasörlerde), `tools` (denetim ve bot araçları), `tests`, `examples`.
