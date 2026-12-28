// Windows Imaging Component; C arayuzu, BGRA duz alpha.
#define COBJMACROS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wincodec.h>
#include <stdlib.h>
#include "../engine/renderer/images.h"
#include "../engine/core/data_file.h"
bool MagDecodePNG(const char* name, MagImage* out) {
    wchar_t path[1024], relative[256];
    DWORD length = MagExeFile(path, 1024);
    if (!length || length >= 1024 || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, relative, 256)) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"data\\") || wcscat_s(path, 1024, relative)) return false;
#ifdef MAG_EDITOR
    if (!MagEditorAssetPath(name, path, 1024)) return false;
#endif
    HRESULT init = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) return false;
    IWICImagingFactory* factory = NULL;
    IWICBitmapDecoder* decoder = NULL;
    IWICBitmapFrameDecode* frame = NULL;
    IWICFormatConverter* converter = NULL;
    UINT width = 0, height = 0;
    GUID format;
    bool ok = false;
    HRESULT hr =
        CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&factory);
    if (FAILED(hr)) goto done;
    hr = IWICImagingFactory_CreateDecoderFromFilename(factory, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) goto done;
    if (FAILED(IWICBitmapDecoder_GetContainerFormat(decoder, &format)) || !IsEqualGUID(&format, &GUID_ContainerFormatPng))
        goto done;
    if (FAILED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame))) goto done;
    if (FAILED(IWICBitmapFrameDecode_GetSize(frame, &width, &height)) || !width || !height || width > 8192 ||
        height > 8192) // 27.8a: hareket sayfalari (eskiden 2048)
        goto done;
    if (FAILED(IWICImagingFactory_CreateFormatConverter(factory, &converter))) goto done;
    hr = IWICFormatConverter_Initialize(converter, (IWICBitmapSource*)frame, &GUID_WICPixelFormat32bppBGRA,
                                        WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) goto done;
    out->pixels = (u32*)malloc((size_t)width * height * 4);
    if (!out->pixels) goto done;
    hr = IWICFormatConverter_CopyPixels(converter, NULL, width * 4, width * height * 4, (BYTE*)out->pixels);
    if (FAILED(hr)) {
        free(out->pixels);
        out->pixels = NULL;
        goto done;
    }
    out->width = (int)width;
    out->height = (int)height;
    ok = true;
done:
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (factory) IWICImagingFactory_Release(factory);
    if (SUCCEEDED(init)) CoUninitialize();
    return ok;
}
