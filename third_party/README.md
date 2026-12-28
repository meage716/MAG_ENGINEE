# Üçüncü taraf kod

| Dosya | Sürüm | Kaynak | Lisans | Kullanan |
|---|---|---|---|---|
| `stb_vorbis.c` | v1.22 (son değişiklik `1ee679ca2ef7`, 12 Temmuz 2021) | https://github.com/nothings/stb | Kamu malı ya da MIT (dosyanın sonundaki iki lisanstan biri) | `src/engine/core/ogg_vorbis.c`: OGG Vorbis çözme ve akış (Aşama 19.3) |
| `stb_truetype.h` | v1.26 | https://github.com/nothings/stb | Kamu malı ya da MIT | `src/engine/core/fonts.c`: TTF/OTF yazı tipleri (Aşama 21.1) |

- Dosya değiştirilmeden kullanılır. Derleyici uyarıları yalnız `ogg_vorbis.c` sarmalayıcısında kapatılır; stb'nin genel adlı makroları (`CHECK`, `L`, `C`, `R`, …) içeri alındıktan sonra kaldırılır.
- SHA-256 `stb_vorbis.c`: `4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636`
- SHA-256 `stb_truetype.h`: `ecd30b05e0dd4fea3a13c26810dd9e1992dc379049482c393d5a19e6b5090aab` (11 Ekim 2026'da indirildi; uyarılar yalnız `fonts.c` içinde kapalı, `STBTT_STATIC`)

## Hazır yazı tipleri (`fonts/`)

Editörün UI ekranında **Yazı tipi** listesinde "Hazır" diye görünür; seçilince projenin `fonts/` klasörüne kopyalanır (`EdReadyFontAdd`, `src/editor/ui/editor_fonts.c`). Hepsi SIL Open Font License 1.1 (her fontun yanında `.OFL.txt`); oyunla birlikte dağıtılabilir, font tek başına satılamaz. 22 Aralık 2026'da https://github.com/google/fonts `ofl/` klasöründen indirildi, değiştirilmedi.

| Dosya | Font | SHA-256 (ilk 16) |
|---|---|---|
| `PressStart2P-Regular.ttf` | Press Start 2P | `034c77f1f05ec894` |
| `VT323-Regular.ttf` | VT323 | `cf4de751ada78cea` |
| `Silkscreen-Regular.ttf` | Silkscreen | `c845473330b94c20` |
| `PixelifySans.ttf` | Pixelify Sans (değişken; varsayılan kalınlık) | `9ba86cd010a4de30` |
| `IMFellEnglish-Regular.ttf` | IM Fell English | `fe9705bbde51af80` |
| `Cinzel.ttf` | Cinzel (değişken; varsayılan kalınlık) | `f4d83d34d1f6c741` |
