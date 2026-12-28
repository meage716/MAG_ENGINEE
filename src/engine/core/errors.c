// Tek hata kanali. Paketler kendi hata metinlerini tutmaya devam eder; bu dosya
// onlari yalniz okur. Degisen ilk/son metin "en son hata" olur ve Error() ile verilir.
// Gozlem her simulasyon adiminin sonunda yapilir; boylece cizimli ve ekransiz
// calismada ayni siralama olusur. Error() oyun kurali icin degil, gostermek icindir.
typedef struct {
    const char* module;
    const char* (*read)(void);
    u32 seen; // son okunan metnin ozeti; 0 = bos
    u32 cleared; // ClearError aninda gorulen ozet; ayni metin yeniden gosterilmez
    uint64_t order; // en son degisme sirasi
} MagErrorSource;

static MagErrorSource mag_error_sources[] = {
    {"ZAMAN", MagTimingError, 0, 0, 0},
    {"KAYIT", MagSaveError, 0, 0, 0},
    {"PROJE", MagProjectError, 0, 0, 0},
    {"CIZIM", MagDrawError, 0, 0, 0},
    {"AYAR", MagSettingsError, 0, 0, 0},
    {"ANIMASYON", MagAnimationError, 0, 0, 0},
    {"ANIMASYON UYARI", MagAnimationWarning, 0, 0, 0},
    {"GORSEL", MagSpriteError, 0, 0, 0},
    {"ODA", MagRoomError, 0, 0, 0},
    {"YERLESIM", MagLayoutError, 0, 0, 0},
    {"ESYA", MagItemError, 0, 0, 0},
    {"BETIK", MagScriptError, 0, 0, 0},
    {"ANLATI", MagNarrativeError, 0, 0, 0},
    {"SES", MagAudioError, 0, 0, 0},
    {"EYLEM", MagActionError, 0, 0, 0},
    {"UI", MagUIError, 0, 0, 0},
    {"KULLANICI AYARI", MagUserSettingsError, 0, 0, 0},
    {"OLAY", MagEventError, 0, 0, 0},
    {"KURAL", MagExpectError, 0, 0, 0},
    {"YAZI TIPI", MagFontError, 0, 0, 0},
    {"DIL", MagLanguageError, 0, 0, 0},
    {"EKRAN", MagScreenError, 0, 0, 0},
    {"KAPASITE", MagCapacityError, 0, 0, 0},
    {"GORUNUM", MagLookError, 0, 0, 0}, // parcacik, isik, gerilim ve efektler (Eksikler 5: once kanala bagli degildi)
};
#define MAG_ERROR_SOURCE_COUNT ((int)(sizeof(mag_error_sources) / sizeof(mag_error_sources[0])))
static uint64_t mag_error_order;
static bool mag_error_overlay;
static char mag_error_text[320];

static u32 MagErrorHash(const char* text) {
    if (!text || !text[0]) return 0;
    u32 h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p) {
        h ^= *p;
        h *= 16777619u;
    }
    return h ? h : 1;
}
static void MagErrorsObserve(void) {
    for (int i = 0; i < MAG_ERROR_SOURCE_COUNT; ++i) {
        MagErrorSource* s = &mag_error_sources[i];
        u32 h = MagErrorHash(s->read());
        if (h == s->seen) continue;
        s->seen = h;
        if (!h) s->cleared = 0; // paket hatasini temizledi; ayni metin yeniden olusursa tekrar gosterilir
        if (h && h != s->cleared) s->order = ++mag_error_order;
    }
}
static bool MagErrorActive(const MagErrorSource* s) {
    return s->seen && s->seen != s->cleared;
}
static void MagErrorFormat(const MagErrorSource* s, char* out, size_t size) {
    const char* text = s->read();
    if (s->read == MagScriptError && MagScriptLine() > 0)
        (void)snprintf(out, size, "%s %s%ssatir %d: %s", s->module, mag_script_error.file, mag_script_error.file[0] ? " " : "",
                       MagScriptLine(), text ? text : "");
    else
        (void)snprintf(out, size, "%s: %s", s->module, text ? text : "");
}
// Etkin hatalari en yeniden eskiye siralar; en fazla 'limit' kaynak doner.
static int MagErrorsNewest(int* found, int limit) {
    int all[MAG_ERROR_SOURCE_COUNT];
    int count = 0;
    for (int i = 0; i < MAG_ERROR_SOURCE_COUNT; ++i) {
        if (!MagErrorActive(&mag_error_sources[i])) continue;
        int at = count++;
        all[at] = i;
        while (at > 0 && mag_error_sources[all[at - 1]].order < mag_error_sources[all[at]].order) {
            int t = all[at - 1];
            all[at - 1] = all[at];
            all[at] = t;
            --at;
        }
    }
    if (count > limit) count = limit;
    for (int i = 0; i < count; ++i) found[i] = all[i];
    return count;
}

static const char* MagErrorPick(bool warnings) {
    MagErrorsObserve();
    int newest = -1;
    for (int i = 0; i < MAG_ERROR_SOURCE_COUNT; ++i)
        if (MagErrorActive(&mag_error_sources[i]) && (warnings || mag_error_sources[i].read != MagAnimationWarning) &&
            (newest < 0 || mag_error_sources[i].order > mag_error_sources[newest].order))
            newest = i;
    if (newest < 0) {
        mag_error_text[0] = 0;
        return mag_error_text;
    }
    MagErrorFormat(&mag_error_sources[newest], mag_error_text, sizeof(mag_error_text));
    return mag_error_text;
}
const char* Error(void) {
    return MagErrorPick(true);
}
// Cizilmemis klip uyarisi (kosu, saldiri ...) hata sayilmaz: paket denemesi ve botlar bunu sorar.
const char* Engine_RealError(void) {
    return MagErrorPick(false);
}
void ClearError(void) {
    MagErrorsObserve();
    for (int i = 0; i < MAG_ERROR_SOURCE_COUNT; ++i) mag_error_sources[i].cleared = mag_error_sources[i].seen;
    mag_error_text[0] = 0;
}
void Engine_ErrorOverlay(bool enabled) {
    mag_error_overlay = enabled;
}

// Gelistirme gostergesi: son uc hata sol altta, kayit satirlarinin ustunde.
static void MagDrawWatches(void);
static void MagErrorsDraw(GameOffscreenBuffer* buffer) {
    if (!mag_error_overlay || !MagBufferValid(buffer)) return;
    int found[3];
    int count = MagErrorsNewest(found, 3);
    mag_buffer = buffer;
    MagDrawWatches();
    if (!count) {
        mag_buffer = NULL;
        return;
    }
    for (int i = 0; i < count; ++i) {
        char line[128];
        char full[320];
        MagErrorFormat(&mag_error_sources[found[i]], full, sizeof(full));
        (void)snprintf(line, sizeof(line), "[HATA] %s", full);
        Text(16, buffer->height - 150.0f - 22.0f * (f32)i, 0xF26B7A, line);
    }
    mag_buffer = NULL;
}
