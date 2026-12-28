// Animasyon dosyasi yardimcilari (27.5e: iskelet modeli kaldirilinca editor_animator/anim_edit/markers'tan kalanlar).
// EdLoadPng proje disi PNG (WIC), EdAnimText/EdAnimRecord .animag kaydi yazma (motor dogrular), EdCiDefaultName
// kullanilmayan karakter adi, EdAnimCachesReset motorun animasyon onbellegi.
static char ed_ci_default[48];
static void EdAnimCachesReset(void) {
    mag_anim_set_count = 0;
    MagDataSession(false);
    MagPaletteStale(); // sayfa degismis olabilir: paletli kareler yeniden boyanir
}
// Dosya yolundan PNG (WIC, BGRA). Proje disi dosyalar icin (iceri alma, isi haritasi).
static bool EdLoadPng(const wchar_t* path, MagImage* out) {
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return false;
    HRESULT init = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) return false;
    IWICImagingFactory* factory = NULL;
    IWICBitmapDecoder* decoder = NULL;
    IWICBitmapFrameDecode* frame = NULL;
    IWICFormatConverter* converter = NULL;
    UINT w = 0, h = 0;
    bool ok = false;
    if (SUCCEEDED(
            CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&factory)) &&
        SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(factory, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad,
                                                               &decoder)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame)) && SUCCEEDED(IWICBitmapFrameDecode_GetSize(frame, &w, &h)) &&
        w && h && w <= 8192 && h <= 8192 && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(factory, &converter)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(converter, (IWICBitmapSource*)frame, &GUID_WICPixelFormat32bppBGRA,
                                                 WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom))) {
        free(out->pixels);
        out->pixels = malloc((size_t)w * h * 4);
        ok = out->pixels && SUCCEEDED(IWICFormatConverter_CopyPixels(converter, NULL, w * 4, w * h * 4, (BYTE*)out->pixels));
        out->width = (int)w;
        out->height = (int)h;
    }
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (factory) IWICImagingFactory_Release(factory);
    return ok;
}
static bool EdAnimText(int anim, char* text, size_t cap) {
    wchar_t path[1024];
    if (anim < 0 || anim >= ed.project.count || ed.project.entries[anim].type != MAG_CONTENT_ANIMATION)
        return EdFail("Animasyon seçin.");
    return (MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) && EdRead(path, text, cap)) ||
           EdFail("Animasyon okunamadı.");
}
// Ilk kelimeleri 'key' olan kayit (kelime kelime): ilki line ile degisir, digerleri silinir; yoksa eklenir; line NULL: silinir.
static bool EdAnimRecord(int anim, const char* key, const char* line) {
    static char text[EX_BYTES], out[EX_BYTES], copy[EX_BYTES];
    if (!EdAnimText(anim, text, sizeof(text))) return false;
    char kc[256], *kw[ED_WORDS];
    int kn = EdWords(key, kc, sizeof(kc), kw);
    size_t at = 0;
    bool placed = false;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        int len = (int)(end - p);
        if (len && p[len - 1] == '\r') --len;
        char row[512], rc[512], *rw[ED_WORDS];
        snprintf(row, sizeof(row), "%.*s", len, p);
        int rn = EdWords(row, rc, sizeof(rc), rw);
        bool match = rn >= kn && kn > 0;
        for (int i = 0; i < kn && match; ++i) match = !strcmp(rw[i], kw[i]);
        if (match) {
            if (line && !placed && !AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Animasyon metni çok uzun.");
            placed = true;
        } else if (!AseAppend(out, sizeof(out), &at, "%s\n", row))
            return EdFail("Animasyon metni çok uzun.");
        p = *end ? end + 1 : end;
    }
    if (line && !placed && !AseAppend(out, sizeof(out), &at, "%s\n", line)) return EdFail("Animasyon metni çok uzun.");
    static MagAnimSet set;
    char sheet[256];
    strcpy_s(copy, sizeof(copy), out);
    if (!MagParseAnim(copy, &set, sheet)) return EdFail(MagAnimationError());
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) || !EdWriteText(path, out))
        return EdFail("Animasyon yazılamadı.");
    EdAnimCachesReset();
    return true;
}
static void EdCiDefaultName(const char* base) {
    char name[48];
    size_t n = 0;
    for (const char* p = base; *p && n < 30; ++p) {
        char c = (char)tolower((unsigned char)*p);
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_') name[n++] = c;
    }
    name[n] = 0;
    if (!n || !(name[0] >= 'a' && name[0] <= 'z')) strcpy_s(name, sizeof(name), "karakter");
    for (int k = 0; k < 100; ++k) { // kullanilmayan ad
        char ref[96];
        if (k)
            snprintf(ed_ci_default, sizeof(ed_ci_default), "%.36s%d", name, k + 1);
        else
            snprintf(ed_ci_default, sizeof(ed_ci_default), "%.38s", name);
        snprintf(ref, sizeof(ref), "@anim.%s", ed_ci_default);
        if (EdFindAsset(ref) < 0) return;
    }
}
