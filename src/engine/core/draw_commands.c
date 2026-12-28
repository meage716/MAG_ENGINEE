// Game icindeki cizimler veri olur; tekrar cizmek Game'i tekrar calistirmaz.
enum { MAG_DRAW_CLEAR, MAG_DRAW_RECT, MAG_DRAW_TEXT, MAG_DRAW_IMAGE, MAG_DRAW_LIMIT = 512 };
typedef struct {
    int kind, image, sx, sy, width, height;
    f32 x, y, w, h;
    u32 color;
    char text[257];
    u8 fade; // saydamlik: 0 tam gorunur, 255 gorunmez (DrawOpacity; Eksikler 8)
} MagDrawCommand;
static MagDrawCommand mag_draw_commands[MAG_DRAW_LIMIT];
static int mag_draw_count;
static bool mag_record_draw;
static char mag_draw_error[96];
static u8 mag_draw_fade; // DrawOpacity: bu adimda sonraki cizimlerin saydamligi; adim basinda 0
void DrawOpacity(int percent) {
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    mag_draw_fade = (u8)((100 - percent) * 255 / 100);
}
const char* MagDrawError(void) {
    return mag_draw_error;
}
static MagDrawCommand* MagDrawPush(int kind) {
    if (mag_draw_count == MAG_DRAW_LIMIT) {
        strcpy_s(mag_draw_error, sizeof(mag_draw_error), "DRAW LIST FULL - MAX 512 COMMANDS PER GAME TICK");
        return NULL;
    }
    MagDrawCommand* command = &mag_draw_commands[mag_draw_count++];
    memset(command, 0, sizeof(*command));
    command->kind = kind;
    command->fade = mag_draw_fade;
    return command;
}
bool MagRecordImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y) {
    if (!mag_record_draw) return false;
    MagDrawCommand* command = MagDrawPush(MAG_DRAW_IMAGE);
    if (command) {
        command->image = image;
        command->sx = sx;
        command->sy = sy;
        command->width = width;
        command->height = height;
        command->x = x;
        command->y = y;
        command->w = scale_x;
        command->h = scale_y;
    }
    return true;
}
// Kare komut listesi (Asama 22.2a): Engine_Draw butun cizimi once bu listeye kaydeder, sonra listeyi pikselle isler
// (MagFrameRaster). Arka uc (yazilim cizici; 22.3'te D3D11) yalniz listeyi gorur. Ekransiz kosuda Engine_Draw cagrilmaz:
// liste hic kurulmaz. Liste durum degildir; her karede cizimden yeniden kurulur. Metinler ayri havuzda.
enum {
    MAG_FRAME_CLEAR,
    MAG_FRAME_RECT,
    MAG_FRAME_TEXT,
    MAG_FRAME_IMAGE,
    MAG_FRAME_IMAGE_X,
    MAG_FRAME_FADE,
    MAG_FRAME_LOOK,
    MAG_FRAME_TILES,
    MAG_FRAME_CLIP, // sonraki komutlar bu dikdortgene kirpilir; w < 0 kirpmayi bitirir (ayna, Eksikler 16)
    MAG_FRAME_VISION, // butun karenin renk donusumu (vision.c, Eksikler 19)
    MAG_FRAME_SHADOW, // resmin yere dusen silueti: x/y kose, px/py ve w/h kaynak eksenleri, color ust|alt koyuluk (cast_shadows.c)
    MAG_FRAME_LIMIT = 32768,
    MAG_FRAME_TEXT_BYTES = 1 << 20
};
typedef struct {
    u8 kind, flip;
    unsigned short font;
    int image, sx, sy, width, height, text;
    f32 x, y, w, h, px, py, deg;
    u32 color;
    bool area; // gorsel kucultulurken kaynak ortalamasi (images.c mag_image_area)
    u8 fade; // saydamlik: 0 tam, 255 gorunmez (Eksikler 8); iki cizici de ayni kurali uygular
    bool ghost; // golge dusurmez: vurus efekti, uzayan silah (cast_shadows.c)
    int relief, relief_x, relief_y, relief_power; // kabarti resmi (sira + 1; 0 yok), kaynak kosesi, siddet yuzde (relief.c)
} MagFrameCommand;
static struct {
    MagFrameCommand commands[MAG_FRAME_LIMIT];
    char text[MAG_FRAME_TEXT_BYTES];
    MagFrameLight lights[MAG_LIGHTS];
    f32 shade[MAG_LIGHTS][MAG_SHADE_RAYS]; // isigin duvarda bittigi uzaklik, piksel (light_walls.c)
    int count, text_used, dropped, light_count;
    int world; // dunya katmaninin komut sayisi (gosterge ve ekranlar haric): kayit resmi (save_info.c)
    bool recording;
} mag_frame; // lights: LOOK komutunun isiklari (22.5a)
static u8 mag_frame_fade; // sonraki komutlarin saydamligi (MagFrameOpacity)
static bool mag_frame_ghost; // sonraki komutlar golge dusurmez
static void MagFrameOpacity(f32 opacity) {
    opacity = !isfinite(opacity) || opacity < 0 ? 0 : opacity > 1 ? 1 : opacity;
    mag_frame_fade = (u8)(255 - (int)(opacity * 255.0f + 0.5f));
}
static int MagFrameCount(void) {
    return mag_frame.count;
}
static void MagFrameBegin(void) {
    mag_frame_fade = 0;
    mag_frame_ghost = false;
    mag_image_palette = 0;
    ++mag_recolor_frame; // onceki karenin paletli hucreleri artik bosaltilabilir (images.c)
    mag_frame.count = mag_frame.text_used = mag_frame.dropped = 0;
    mag_frame.recording = true;
    mag_ui_hit_count = 0; // arayuz kutulari karede yeniden toplanir
}
// Kare oturumu (22.3): Engine_TimeFrame oyunu ve ust katmanlari (zaman araci, kayit satiri, hata) tek listede toplar; sonunda
// liste yazilim ciziciye ya da GPU'ya (win32_d3d11.c) verilir. Oturum yokken Engine_Draw listeyi hemen isler.
static bool mag_frame_session, mag_frame_gpu; // gpu: oturum sonunda liste GPU'ya birakilir (pikseli GPU yazar)
// Metin maskesi (22.3): GPU metni, motorun kendi glif cizimiyle (TTF alfa, 5x7 dikdortgen) uretilen alfa maskesinden ciziyor.
static struct {
    unsigned char* data;
    int x, y, w, h;
} mag_text_mask;
static MagFrameCommand* MagFramePush(int kind) {
    if (!mag_frame.recording || mag_frame_fade == 255) return NULL; // gorunmez cizim listeye girmez
    if (mag_frame.count == MAG_FRAME_LIMIT) {
        ++mag_frame.dropped;
        return NULL;
    }
    MagFrameCommand* c = &mag_frame.commands[mag_frame.count++];
    memset(c, 0, sizeof(*c));
    c->kind = (u8)kind;
    c->fade = mag_frame_fade;
    c->ghost = mag_frame_ghost;
    return c;
}
static bool MagFrameClear(u32 color) {
    if (!mag_frame.recording) return false;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_CLEAR);
    if (c) c->color = color;
    return true;
}
static bool MagFrameRect(f32 x, f32 y, f32 w, f32 h, u32 color) {
    if (!mag_frame.recording) return false;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_RECT);
    if (c) {
        c->x = x;
        c->y = y;
        c->w = w;
        c->h = h;
        c->color = color;
    }
    return true;
}
static bool MagFrameText(int font, f32 x, f32 y, u32 color, const char* text, f32 scale) {
    if (!mag_frame.recording) return false;
    if (!text) return true;
    size_t n = strlen(text);
    if (n > 1024) n = 1024;
    if ((size_t)mag_frame.text_used + n + 1 > MAG_FRAME_TEXT_BYTES) {
        ++mag_frame.dropped;
        return true;
    }
    MagFrameCommand* c = MagFramePush(MAG_FRAME_TEXT);
    if (!c) return true;
    c->font = (unsigned short)(font < 0 ? 0 : font);
    c->x = x;
    c->y = y;
    c->color = color;
    c->w = scale;
    c->text = mag_frame.text_used;
    memcpy(mag_frame.text + mag_frame.text_used, text, n);
    mag_frame.text[mag_frame.text_used + (int)n] = 0;
    mag_frame.text_used += (int)n + 1;
    return true;
}
bool MagFrameImage(int image, int sx, int sy, int width, int height, f32 x, f32 y, f32 scale_x, f32 scale_y) {
    if (!mag_frame.recording) return false;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_IMAGE);
    if (c) {
        c->image = image;
        c->sx = sx;
        c->sy = sy;
        c->width = width;
        c->height = height;
        c->x = x;
        c->y = y;
        c->w = scale_x;
        c->h = scale_y;
        c->area = mag_image_area;
        c->relief = mag_image_relief[0], c->relief_x = mag_image_relief[1], c->relief_y = mag_image_relief[2];
        c->relief_power = mag_image_relief[3];
    }
    return true;
}
bool MagFrameImageX(int image, int sx, int sy, int width, int height, f32 pivot_x, f32 pivot_y, f32 x, f32 y, f32 degrees,
                    f32 scale_x, f32 scale_y, bool flip) {
    if (!mag_frame.recording) return false;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_IMAGE_X);
    if (c) {
        c->image = image;
        c->sx = sx;
        c->sy = sy;
        c->width = width;
        c->height = height;
        c->px = pivot_x;
        c->py = pivot_y;
        c->x = x;
        c->y = y;
        c->deg = degrees;
        c->w = scale_x;
        c->h = scale_y;
        c->flip = flip;
        c->area = mag_image_area;
        c->relief = mag_image_relief[0], c->relief_x = mag_image_relief[1], c->relief_y = mag_image_relief[2];
        c->relief_power = mag_image_relief[3];
    }
    return true;
}
// Gorunum (22.4a): dunya katmaninin sonu. sx piksel, image LUT gorseli (-1 yok), px karisim, w vinyet, h gren, sy tohum.
// 22.5a: deg karanlik 0..1, width isik sayisi (isiklar mag_frame.lights).
static void MagFrameLook(const MagLookValues* v, u32 seed, f32 darkness, const MagFrameLight* lights, int light_count) {
    if (!MagLookActive(v) && darkness <= 0) return;
    MagFrameCommand* c = MagFramePush(MAG_FRAME_LOOK);
    if (!c) return;
    c->sx = v->pixel;
    c->image = v->grade - 1;
    c->px = v->amount;
    c->w = v->vignette;
    c->h = v->grain;
    c->sy = (int)seed;
    c->deg = darkness > 0 ? darkness : 0;
    c->width = darkness > 0 ? light_count : 0;
    if (c->width) memcpy(mag_frame.lights, lights, sizeof(MagFrameLight) * (size_t)light_count);
    mag_frame.light_count = c->width;
}
static bool MagFrameFade(f32 amount) {
    if (!mag_frame.recording) return false;
    if (amount > 0) {
        MagFrameCommand* c = MagFramePush(MAG_FRAME_FADE);
        if (c) c->w = amount;
    }
    return true;
}
static void MagDrawRecorded(void) {
    for (int i = 0; i < mag_draw_count; ++i) {
        const MagDrawCommand* c = &mag_draw_commands[i];
        mag_frame_fade = c->fade;
        if (c->kind == MAG_DRAW_CLEAR)
            Clear(c->color);
        else if (c->kind == MAG_DRAW_RECT)
            Rect(c->x, c->y, c->w, c->h, c->color);
        else if (c->kind == MAG_DRAW_TEXT)
            MagFontText(c->image, c->x, c->y, c->color, c->text, c->w > 0 ? c->w : 1.0f); // image: font indeksi
        else
            MagDrawImageScaled(c->image, c->sx, c->sy, c->width, c->height, c->x, c->y, c->w, c->h);
    }
    mag_frame_fade = 0;
}
