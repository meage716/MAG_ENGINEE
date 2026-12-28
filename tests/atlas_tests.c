// 27.4: doku atlasi ve toplu cizim. 2000 farkli kucuk gorsel (olcekli, parca, donen, karo) tek karede: D3D11 (WARP) ile
// yazilim cizicisi ayni kareyi uretir; cizim cagrisi sayisi atlas sayfasi duzeyindedir (eskiden her gorsel bir cagri).
// Buyuk gorsel kendi dokusunda; gorselin pikselleri degisince atlas yeni pikselleri gosterir; sayfalar dolunca kare yine
// dogru cizilir ve sonraki karede atlas bastan kurulur; cihaz kaybinda atlas yeniden olusur.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,MagGpuError());return 1;}}while(0)
static u32 soft[1280 * 720], gpu[1280 * 720];
static GameOffscreenBuffer buffer = {soft, 1280, 720, 1280 * 4};
static int fill_seed;
static void Fill(u32* p, int w, int h) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            u32 r = (u32)((x * 37 + fill_seed * 11) & 255), g = (u32)((y * 53 + fill_seed * 7) & 255), b = (u32)((fill_seed * 29) & 255);
            bool hole = ((x + y + fill_seed) % 7) == 0; // saydam pikseller
            p[y * w + x] = hole ? 0 : 0xFF000000u | (r << 16) | (g << 8) | b;
        }
}
static double Compare(int* worst) {
    int bad = 0;
    *worst = 0;
    for (int i = 0; i < 1280 * 720; ++i) {
        u32 a = soft[i] & 0xFFFFFF, b = gpu[i] & 0xFFFFFF;
        int m = 0;
        for (int s = 0; s < 24; s += 8) {
            int d = abs((int)((a >> s) & 255) - (int)((b >> s) & 255));
            if (d > m) m = d;
        }
        if (m > *worst) *worst = m;
        if (m > 8) ++bad;
    }
    return (double)bad / (1280.0 * 720.0);
}
static int images[2000], big;
static void Scene(int count) {
    MagFrameBegin();
    (void)MagFrameClear(0x101820);
    for (int i = 0; i < count; ++i) {
        const MagImage* im = MagImageAt(images[i]);
        f32 x = (f32)((i % 50) * 25), y = (f32)((i / 50) * 17);
        if (i % 5 == 3)
            (void)MagFrameImage(images[i], 2, 1, im->width - 4, im->height - 2, x, y, 1, 1); // parca
        else
            (void)MagFrameImage(images[i], 0, 0, im->width, im->height, x, y, (f32)(1 + i % 2), (f32)(1 + i % 2));
    }
    const MagImage* b = MagImageAt(big);
    (void)MagFrameImage(big, 0, 0, b->width, b->height, 640, 180, 1, 1); // buyuk gorsel: kendi dokusu
    (void)MagFrameImageX(images[7], 0, 0, 12, 8, 6, 4, 1100, 600, 30, 3, 3, false); // donen
    mag_frame.recording = false;
}
int main(void) {
    int checks = 0;
    CHECK(Engine_Start(1280, 720));
    for (int i = 0; i < 2000; ++i) {
        char name[32];
        sprintf_s(name, sizeof(name), "atlas_%d", i);
        fill_seed = i;
        images[i] = MagMakeImage(name, 12 + i % 9, 8 + i % 7, Fill);
        CHECK(images[i] >= 0);
    }
    fill_seed = 99;
    big = MagMakeImage("atlas_big", 600, 520, Fill);
    CHECK(big >= 0);
    CHECK(MagGpuInit(NULL, 1280, 720, true) && MagGpuActive());

    // 1) 2000 gorsel: ayni kare, az cagri.
    Scene(2000);
    CHECK(mag_frame.count > 2000);
    MagFrameRaster(&buffer);
    CHECK(MagGpuReadback(gpu));
    int worst = 0;
    double diff = Compare(&worst);
    fprintf(stderr, "2000 images: %d commands, %d draw calls, %d atlas pages, differing %.4f%%, worst %d\n", mag_frame.count,
            mag_metrics.draw_calls, mag_metrics.atlas_pages, diff * 100, worst);
    CHECK(diff < 0.005);
    CHECK(mag_metrics.atlas_pages >= 1 && mag_metrics.atlas_pages <= 2);
    CHECK(mag_metrics.draw_calls <= 3 * mag_metrics.atlas_pages + 4); // eskiden ~2000
    // Ayni kare ikinci kez: atlas yeniden yazilmaz, sonuc ayni.
    CHECK(MagGpuReadback(gpu) && Compare(&worst) < 0.005 && mag_metrics.atlas_pages <= 2);

    // 2) Pikseller degisince atlas yeni pikselleri gosterir.
    {
        MagImage* im = (MagImage*)MagImageAt(images[0]);
        u32* fresh = malloc((size_t)im->width * im->height * 4);
        CHECK(fresh);
        for (int k = 0; k < im->width * im->height; ++k) fresh[k] = 0xFFFF00FF;
        u32* old = im->pixels;
        im->pixels = fresh; // yeniden yukleme gibi: yeni bellek
        Scene(2000);
        MagFrameRaster(&buffer);
        CHECK(MagGpuReadback(gpu) && Compare(&worst) < 0.005 && (gpu[1 * 1280 + 1] & 0xFFFFFF) == 0xFF00FF);
        im->pixels = old;
        free(fresh);
    }

    // 3) Sayfalar dolunca: kare dogru, sonraki karede atlas bastan.
    int resets = mag_atlas.resets;
    mag_atlas.limit = mag_atlas.pages; // yeni sayfa acilamaz
    mag_atlas.y = MAG_ATLAS_SIZE;       // son sayfa dolu
    for (int i = 0; i < MAG_IMAGE_LIMIT; ++i) mag_atlas.pixels[i] = NULL;
    Scene(300);
    MagFrameRaster(&buffer);
    CHECK(MagGpuReadback(gpu) && Compare(&worst) < 0.005 && mag_atlas.full); // gorseller kendi dokulariyla
    mag_atlas.limit = 0;
    CHECK(MagGpuReadback(gpu) && mag_atlas.resets == resets + 1 && !mag_atlas.full && Compare(&worst) < 0.005);

    // 4) Cihaz kaybi: atlas yeniden olusur.
    mag_gpu.lost_test = true;
    CHECK(MagGpuReadback(gpu) && MagGpuActive() && Compare(&worst) < 0.005 && mag_atlas.pages >= 1);
    {
        char report[2048];
        MagMetricsReport(report, sizeof(report));
        CHECK(strstr(report, "çizim çağrısı") && strstr(report, "atlas"));
    }
    MagGpuShutdown();
    printf("PASS: %d checks; 2000 different images (scaled, part, rotated, big) in one frame: D3D11 = software, draw calls at atlas "
           "page level, changed pixels show, full atlas still draws and rebuilds next frame, device loss rebuilds.\n",
           checks);
    return 0;
}
