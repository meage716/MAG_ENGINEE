# 2.5D hikâye oyunu için 100 madde

Bu liste motorun hikâye anlatan 2.5D (üstten bakışlı, derinlikli) bir oyun için neyi karşıladığını ölçer. Maddeler, bu türdeki oyunların oyuncuya ve ekibe sunduğu şeylerden çıkarıldı; motorda olanlardan değil. Her ✔ satırı bir sınamaya dayanır (`tests/<ad>_tests.c`): sınama geçmiyorsa madde ✔ değildir. ✔ 1, ◐ yarım, ✖ 0 puandır; toplamı `guide_doc_tests` yeniden hesaplar, elle yazılamaz.

**Puan: 92.5 / 100** (✔ 92, ◐ 1, ✖ 7)

## Dünya ve 2.5D görünüm: 9 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 1 | Karakter nesnenin önünden ve arkasından geçer (derinlik sırası) | ✔ | `exploration`, `level_player` |
| 2 | Yüksek ve derin duvarlı oda, kenar kenar doku | ✔ | `level_walls` |
| 3 | Oda içinde bölme duvarı | ✔ | `level_partition` |
| 4 | Karo haritası: otomatik köşe, canlandırma, katman, paralaks | ✔ | `tilemap_rules`, `level_paint` |
| 5 | Karakter gölgesi ve duvar dibi kararması | ✔ | `level_walls` |
| 6 | Boyalı ve piksel çizim aynı motorda bozulmadan | ✔ | `painted_art`, `atlas` |
| 7 | Oyuncuyu örten nesne saydamlaşır | ✔ | `story_comfort_editor` |
| 8 | Ayna ve su yansıması | ✔ | `mirror` |
| 9 | Merdiven, çukur, alçak engel, atlama | ✔ | `tilemap_rules`, `obstacles` |
| 10 | Gerçek yükseklik: köprünün hem altından hem üstünden geçmek; izometrik ya da 3B sahne | ✖ | Oda tek katlıdır; kat geçişi kapıyla yapılır. |

## Işık, hava, kamera: 10 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 11 | Karanlık oda, 64 renkli ışık | ✔ | `atmosphere` |
| 12 | Işık duvarda durur, kapı boşluğundan süzülür | ✔ | `light_walls` |
| 13 | Işık, nesne ve karakterin gölgesini yere uzatır; güneş ve ay gölgesi | ✔ | `cast_shadows` |
| 14 | Normal haritalı ışık (çizimin kabartısı); harita çizimden tek tıkla üretilir | ✔ | `relief` |
| 15 | Yağmur, kar, toz, köz, duman, sis | ✔ | `particles`, `atmosphere2` |
| 16 | Köşe kararması, gren, renk tonu, pikselleşme | ✔ | `look` |
| 17 | Oda geçişleri (kararma, perde, iris, piksel) | ✔ | `particles` |
| 18 | Kamera: izleme, bölge, yakınlaştırma, sarsıntı | ✔ | `camera_room`, `level_ease`, `hitfeel` |
| 19 | Zamanla bozulan bölge (çürüme, kasvet) | ✔ | `regions` |
| 20 | Aynı odanın öteki yüzü | ✔ | `other_side` |

## Karakter ve animasyon: 9 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 21 | Aseprite: çok dosya, etiket, yeniden alma | ✔ | `aseprite`, `aseprite_multi` |
| 22 | PNG sayfası, kare dizisi, klasör | ✔ | `animator_import` |
| 23 | 3B modelden (.glb) kare sayfası | ✔ | `mannequin_bake` |
| 24 | Dört ve sekiz yön, özel klip | ✔ | `custom_clip` |
| 25 | Kareye ses, efekt, vuruş anı | ✔ | `spots`, `cues_editor` |
| 26 | Kare ekleme, silme, soğan zarı, elle pozlama | ✔ | `anim_frames_editor` |
| 27 | Aynı çizimin başka renkleri (palet) | ✔ | `palette` |
| 28 | Üstüne takılan parça (şapka, fener) | ✔ | `wear` |
| 29 | Kemikli (iskelet) animasyon | ✖ | Vardı, kullanıcı kararıyla kaldırıldı: animasyon hazır karelerle yapılır. |
| 30 | Canlı portre: duygu, ağız, göz kırpma | ✔ | `atmosphere2`, `dialogue_look` |

## Hikâye: 9.5 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 31 | Dallanan konuşma: koşul, etki, gizli seçenek | ✔ | `story_engine`, `narrative` |
| 32 | Görsel tuval ve senaryo metni aynı veriden | ✔ | `story_screen`, `story_script` |
| 33 | Görev: adım, hedef, ödül | ✔ | `narrative`, `writer_flow` |
| 34 | Bölüm ve sahne panosu, sahneden oynatma | ✔ | `story_board` |
| 35 | Karaktere özel konuşma görünüşü, akıllı cevap | ✔ | `story_kit` |
| 36 | Konuşma geçmişi, otomatik ilerleme, hızlı geçme, süreli seçim | ✔ | `story_comfort` |
| 37 | Seslendirme: satır başına, dil başına, kayıt listesi | ✔ | `story_comfort_editor` |
| 38 | Çeviri: yeni dil, eksik denetimi, çevirmen tablosu | ✔ | `translation`, `role_gaps` |
| 39 | Latin dışı yazı (Kiril, Japonca, Arapça) | ◐ | `font`, `spaceless_text` · Kiril, Japonca ve Çince tam (satır harf arasından, kurallarıyla bölünür). Sağdan sola yazı (Arapça, İbranice) ve Tayca satır bölme yok. |
| 40 | Başka seçimi deneme (film şeridi), hikâye hatası denetimi | ✔ | `film_panel`, `narrative_analysis` |

## Ara sahne ve anlatım: 9 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 41 | Katmanlı zaman çizelgesi (görsel, yazı, renk, ses) | ✔ | `cinema`, `cinema_editor` |
| 42 | Odanın içinde sahne: kamera ve yürüyen karakterler | ✔ | `cinema` |
| 43 | Atlanınca izlenenle aynı sonuç | ✔ | `cinema` |
| 44 | Alt yazı | ✔ | `cinema` |
| 45 | Ara laf (karakterin kendi kendine sözü) | ✔ | `story_bark` |
| 46 | Belge, mektup, günlük okuma; defter | ✔ | `play_kit`, `story_kit_editor` |
| 47 | Yakından bakma | ✔ | `story_kit` |
| 48 | Menünün arkasında yaşayan sahne | ✔ | `player_ui` |
| 49 | Video dosyası oynatma | ✖ | Ara sahne motorun içinde kurulur. |
| 50 | Ağız sesin düzeyine göre oynar | ✔ | `atmosphere2`, `story_comfort` |

## Ses: 10 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 51 | Müzik, ortam, efekt, arayüz grupları ve düzeyleri | ✔ | `media`, `sound_screen` |
| 52 | Tempo: parça ve vurgu ölçü başında | ✔ | `sound_music` |
| 53 | Gerilimle açılan müzik katmanı | ✔ | `tension` |
| 54 | Konumlu ses (uzaklık, sol ve sağ) | ✔ | `sound_music` |
| 55 | Odanın yankısı | ✔ | `atmosphere2`, `audio_device` |
| 56 | Duvarın arkasındaki ses boğuk | ✔ | `atmosphere2`, `audio_device` |
| 57 | Zemine göre adım sesi | ✔ | `footstep` |
| 58 | Aynı sesin çeşitlemesi | ✔ | `sound_music` |
| 59 | Ses altyazısı: "[kapı gıcırdadı]" (duymayan oyuncu için) | ✔ | `story_access` |
| 60 | Editörde dinleme, dalga görüntüsü, önizlemede oyunun sesi | ✔ | `sound_screen`, `preview` |

## Oynanış: 10 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 61 | Envanter, birleştirme, eşya sayfası | ✔ | `inventory`, `play_kit` |
| 62 | Kilit, anahtar, bulmaca kodsuz | ✔ | `no_code` |
| 63 | Mini oyun (hazır ve özel) | ✔ | `minigame`, `hide_chase` |
| 64 | Düşman: görme, duyma, devriye, kovalama | ✔ | `hide_chase`, `atmosphere` |
| 65 | Gizlenme ve kaçış | ✔ | `hide_chase`, `obstacles` |
| 66 | Yakın dövüş, atılma | ✔ | `melee`, `melee_editor` |
| 67 | Statlar, yetenekler, hasar türleri | ✔ | `stats`, `stats_editor` |
| 68 | Boss evreleri ve arena | ✔ | `boss`, `living_editor` |
| 69 | İtilen kutu, rüzgâr, kayma | ✔ | `physics` |
| 70 | Yanında yürüyen yoldaş, kapıdan birlikte geçer | ✔ | `companion` |

## Oyuncunun arayüzü ve rahatlığı: 10 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 71 | HUD, menü ve ekranları sürükleyerek kurma | ✔ | `screen`, `player_ui_editor` |
| 72 | Hazır ekranlar (menü, ayar, kayıt, çanta, harita, ölüm) | ✔ | `ready_screens`, `player_ui_editor` |
| 73 | Tuş değiştirme | ✔ | `player_ui` |
| 74 | Oyun kolu: tuş istemi, titreşim, menüde gezinme | ✔ | `gamepad` |
| 75 | Kolun çubuğuyla yavaş ve hızlı yürüme | ✔ | `gamepad` |
| 76 | Tam ekran, ölçek, yazı boyu ve hızı | ✔ | `player_ui`, `resolution` |
| 77 | Kayıt yuvaları, otomatik kayıt, kayıt kartı | ✔ | `player_ui`, `story_comfort` |
| 78 | Sarsıntı ve parlama kısma, süresiz seçim, koşuyu açıp kapama | ✔ | `story_comfort`, `player_ui` |
| 79 | Renk körlüğü, yüksek karşıtlık ve etkileşim işareti seçenekleri | ✔ | `story_access` |
| 80 | Başarımlar | ✔ | `story_access` |

## Editör: 9 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 81 | Baştan sona kodsuz oyun | ✔ | `guide`, `writer_flow` |
| 82 | Canlı önizleme, geri sarma, kare kare | ✔ | `preview` |
| 83 | Her ekranda ortak geri al | ✔ | `journal` |
| 84 | Olay sayfası (kodsuz kural) | ✔ | `no_code` |
| 85 | Kod: anında yenileme, durma noktası, değişken izleme | ✔ | `script_first`, `code_test_role` |
| 86 | Kod yazarken tamamlama önerisi | ✔ | `code_complete` |
| 87 | Ad değişince her yer, nerede kullanılıyor, değişikliğin etkisi | ✔ | `editor_manage`, `world_panel` |
| 88 | Projeler arası paket | ✔ | `no_code`, `wear` |
| 89 | Kullanım kılavuzu; yazılanlar sınanıyor | ✔ | `guide`, `guide_doc` |
| 90 | Ekipçe aynı projede çalışma, birleştirme | ✖ | Yol haritasında 24.x, kullanıcı kararıyla en son. |

## Sağlamlık ve yayın: 7 / 10

| # | Madde | | Kanıt / not |
|---|---|---|---|
| 91 | Oyunu oynayan botlar, kapsama, hedefe varma | ✔ | `bot_lab`, `test_lab_screen` |
| 92 | Hatayı aynı adımla yeniden oynatma | ✔ | `determinism`, `timeline` |
| 93 | Çökme raporu, kaldığı yerden devam | ✔ | `crash` |
| 94 | Projenin kendiliğinden yedeği | ✔ | `backup` |
| 95 | Güncellenen oyunda eski kayıt açılır | ✔ | `save_update`, `save_migration` |
| 96 | Kalabalık oda ve büyük içerikte akıcılık | ✔ | `capacity_auto`, `atlas`, `collector` |
| 97 | Tek tıkla paket, derleyici gerekmez | ✔ | `publish` |
| 98 | Windows dışı (Mac, Linux, Android, Switch) | ✖ | Öncelik değil (12 Kasım kararı). |
| 99 | Mağaza bağlantısı (Steam) | ✖ | Ertelendi; mağaza hesabı ve onun kitaplığı gerekir. |
| 100 | Motorla bitmiş, başkalarının oynadığı bir oyun | ✖ | Asıl sınav: ilk oyun. |

## Bu puan ne demek değil

- Motorun Unity ya da Godot kadar geniş olduğu anlamına gelmez: 3B, mobil, çok oyunculu, mağaza eklentileri yoktur.
- Oyunun iyi olacağını söylemez. Son madde bunun için var: motor gerçek bir oyunla, gerçek oyuncularla sınanmadan tamamlanmış sayılmaz.
- Her maddenin ağırlığı aynıdır; senin oyunun için bir ✖ önemsiz, başka biri vazgeçilmez olabilir.
