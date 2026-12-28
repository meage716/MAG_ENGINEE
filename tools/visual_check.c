// Gorsel regresyon (Asama 18.5): gercek yazilimsal cizicinin goruntusu altin goruntuyle (tests/golden/*.png) piksel
// piksel karsilastirilir. Fark varsa build/visual/<ad>-actual.png ve <ad>-diff.png (farkli pikseller kirmizi) yazilir.
// Altin goruntuleri yenilemek: MAG_GOLDEN_UPDATE=1 ortam degiskeniyle testi calistir (degisiklik bilincli ise).
#define COBJMACROS
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
static IWICImagingFactory* VisualFactory(void) {
    static IWICImagingFactory* factory;
    if (factory) return factory;
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&factory)))
        factory = NULL;
    return factory;
}
// 32 bit BGRX pikselleri PNG olarak yazar.
static bool VisualSavePng(const wchar_t* path, const u32* pixels, int width, int height) {
    IWICImagingFactory* f = VisualFactory();
    if (!f) return false;
    IWICStream* stream = NULL;
    IWICBitmapEncoder* encoder = NULL;
    IWICBitmapFrameEncode* frame = NULL;
    bool ok = false;
    if (SUCCEEDED(IWICImagingFactory_CreateStream(f, &stream)) &&
        SUCCEEDED(IWICStream_InitializeFromFilename(stream, path, GENERIC_WRITE)) &&
        SUCCEEDED(IWICImagingFactory_CreateEncoder(f, &GUID_ContainerFormatPng, NULL, &encoder)) &&
        SUCCEEDED(IWICBitmapEncoder_Initialize(encoder, (IStream*)stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(encoder, &frame, NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame, NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetSize(frame, (UINT)width, (UINT)height))) {
        // PNG kodlayicisi 32bpp BGR almaz; alfasi dolu BGRA yazilir.
        WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
        u32* opaque = malloc((size_t)width * height * 4);
        if (opaque) {
            for (int i = 0; i < width * height; ++i) opaque[i] = pixels[i] | 0xFF000000u;
        }
        if (opaque && SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(frame, &format)) &&
            IsEqualGUID(&format, &GUID_WICPixelFormat32bppBGRA) &&
            SUCCEEDED(IWICBitmapFrameEncode_WritePixels(frame, (UINT)height, (UINT)width * 4, (UINT)width * 4 * (UINT)height,
                                                        (BYTE*)opaque)) &&
            SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(encoder)))
            ok = true;
        free(opaque);
    }
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (encoder) IWICBitmapEncoder_Release(encoder);
    if (stream) IWICStream_Release(stream);
    return ok;
}
// PNG'yi 32 bit BGRX olarak okur (cagiran free eder).
static u32* VisualLoadPng(const wchar_t* path, int* width, int* height) {
    IWICImagingFactory* f = VisualFactory();
    if (!f) return NULL;
    IWICBitmapDecoder* decoder = NULL;
    IWICBitmapFrameDecode* frame = NULL;
    IWICFormatConverter* converter = NULL;
    u32* pixels = NULL;
    UINT w = 0, h = 0;
    if (SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(f, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                               &decoder)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame)) &&
        SUCCEEDED(IWICImagingFactory_CreateFormatConverter(f, &converter)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(converter, (IWICBitmapSource*)frame, &GUID_WICPixelFormat32bppBGR,
                                                 WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICBitmapFrameDecode_GetSize(frame, &w, &h)) && w && h && w <= 8192 && h <= 8192 &&
        (pixels = malloc((size_t)w * h * 4)) != NULL) {
        if (FAILED(IWICFormatConverter_CopyPixels(converter, NULL, w * 4, w * h * 4, (BYTE*)pixels))) {
            free(pixels);
            pixels = NULL;
        }
    }
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    *width = (int)w;
    *height = (int)h;
    return pixels;
}
// Karsilastirma: kanal farki tolerance'tan buyuk piksel sayisi ve en buyuk kanal farki; diff (bos olabilir) farkli pikselleri
// kirmizi, ayni olanlari soluk gosterir.
typedef struct {
    int differing, max_delta;
} VisualDiff;
static VisualDiff VisualCompare(const u32* a, const u32* b, int count, int tolerance, u32* diff) {
    VisualDiff r = {0, 0};
    for (int i = 0; i < count; ++i) {
        int d = 0;
        for (int s = 0; s < 24; s += 8) {
            int x = (int)((a[i] >> s) & 255) - (int)((b[i] >> s) & 255);
            if (x < 0) x = -x;
            if (x > d) d = x;
        }
        if (d > r.max_delta) r.max_delta = d;
        bool differs = d > tolerance;
        r.differing += differs;
        if (diff) {
            u32 g = ((a[i] >> 16 & 255) + (a[i] >> 8 & 255) + (a[i] & 255)) / 12;
            diff[i] = differs ? 0xFF2020u : (g << 16 | g << 8 | g);
        }
    }
    return r;
}
// Bir sahneyi altin goruntuyle karsilastirir. Donus: true esit (ya da yenilendi). message: aciklama.
static bool VisualCheck(const char* name, const u32* pixels, int width, int height, char* message, size_t cap) {
    wchar_t golden[300], path[300];
    swprintf_s(golden, 300, L"tests\\golden\\%hs.png", name);
    char update[8] = "";
    size_t n = 0;
    if (getenv_s(&n, update, sizeof(update), "MAG_GOLDEN_UPDATE")) update[0] = 0;
    if (update[0] == '1') {
        CreateDirectoryW(L"tests\\golden", NULL);
        bool ok = VisualSavePng(golden, pixels, width, height);
        sprintf_s(message, cap, "%s: golden image %s", name, ok ? "updated" : "could not be written");
        return ok;
    }
    int gw = 0, gh = 0;
    u32* expected = VisualLoadPng(golden, &gw, &gh);
    if (!expected) {
        sprintf_s(message, cap, "%s: missing tests/golden/%s.png - run the test with MAG_GOLDEN_UPDATE=1", name, name);
        return false;
    }
    if (gw != width || gh != height) {
        sprintf_s(message, cap, "%s: size %dx%d, golden %dx%d", name, width, height, gw, gh);
        free(expected);
        return false;
    }
    u32* diff = malloc((size_t)width * height * 4);
    VisualDiff r = VisualCompare(pixels, expected, width * height, 2, diff);
    free(expected);
    // Ayni goruntu: tolerans 2 (Debug/Release yuvarlama), farkli piksel en fazla %0.05.
    bool ok = r.differing * 2000 <= width * height;
    if (!ok) {
        CreateDirectoryW(L"build", NULL);
        CreateDirectoryW(L"build\\visual", NULL);
        swprintf_s(path, 300, L"build\\visual\\%hs-actual.png", name);
        VisualSavePng(path, pixels, width, height);
        swprintf_s(path, 300, L"build\\visual\\%hs-diff.png", name);
        if (diff) VisualSavePng(path, diff, width, height);
    }
    sprintf_s(message, cap, "%s: %d differing pixels (max channel delta %d)%s", name, r.differing, r.max_delta,
              ok ? "" : " - see build/visual/");
    free(diff);
    return ok;
}
