// 2B tuval (25 Ekim, tek ekranli oyun): dosyadan gorsel yukleme, olcekli ve parcali cizim, tiklama alanlari.
// Kart, masa ve parti oyunlari oda kurmadan yalniz Game() icinde cizer. Cizim her adimda kaydedilir (draw_commands.c);
// tiklama alani o adimin tiklamasini bir kez verir (ayni karede ilk soran alir: Button ve UI dugmeleriyle ortak) ve
// botlarin hedefi olur (tools/bot_core.c, mag_click_areas game_api.c'de).
int ImageLoad(const char* file) {
    return MagLoadImage(file);
}
int ImageWidth(int image) {
    const MagImage* m = MagImageAt(image);
    return m ? m->width : 0;
}
int ImageHeight(int image) {
    const MagImage* m = MagImageAt(image);
    return m ? m->height : 0;
}
void DrawImagePart(int image, int sx, int sy, int sw, int sh, f32 x, f32 y, f32 width, f32 height) {
    const MagImage* m = MagImageAt(image);
    if (!m || sw <= 0 || sh <= 0 || sx < 0 || sy < 0 || sx > m->width - sw || sy > m->height - sh || !isfinite(x) ||
        !isfinite(y) || !isfinite(width) || !isfinite(height) || width <= 0 || height <= 0)
        return;
    MagDrawImageScaled(image, sx, sy, sw, sh, x, y, width / (f32)sw, height / (f32)sh);
}
void DrawImage(int image, f32 x, f32 y, f32 width, f32 height) {
    const MagImage* m = MagImageAt(image);
    if (m) DrawImagePart(image, 0, 0, m->width, m->height, x, y, width, height);
}
bool ClickArea(f32 x, f32 y, f32 width, f32 height) {
    return MagUIConsumeClick(x, y, width, height);
}
