// Oyuncu tercihleri: arayuz olcegi, tuslar, ses, yazi hizi, dil ve secenekler (comfort.h). Dosya %LOCALAPPDATA%\MAGEngine\
// <ad>.magprefs, surum 2 duz metin; surum 1 (ikili) dosyalar okunur. Surec basina bir kez okunur: replay ayni tabani gorur.
// UserSettings(ad) oyunun kendisi cagirir; ayar 'preferences ad' ayni isi yalniz oyun penceresinde yapar (bot, test ve
// editorun onizlemesi oyuncunun dosyasina dokunmaz). Yazma: pencere, degisince en gec iki saniyede ve kapanirken; yalniz
// projenin ayarindan farkli olan yazilir.
typedef struct {
    u32 version;
    int scale, keys[32], volume[4];
    u32 checksum; // yalniz surum 1 dosyasi
    int text_speed; // -1: kayitli degil
    int options[MAG_OPTIONS];
    char language[16];
} MagPreferences;
static struct {
    char id[49];
    MagPreferences value;
    bool exists;
} mag_preferences_cache[4];
static MagPreferences mag_preferences_base; // projenin ayarlari: bundan farkli olan yazilir, projenin sonraki ayari ezilmez
static int mag_preferences_count, mag_preferences_active = -1;
static bool mag_preferences_host; // oyun penceresi (Engine_ProfileBegin)
static uint64_t mag_preferences_dirty; // degisikligin ani (GetTickCount64); 0: yazilacak yok
static char mag_preferences_error[160];
const char* MagUserSettingsError(void) {
    return mag_preferences_error;
}
static u32 MagPreferencesHash(const MagPreferences* p) {
    const u8* bytes = (const u8*)p;
    u32 hash = 2166136261u;
    for (size_t i = 0; i < offsetof(MagPreferences, checksum); ++i) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}
static bool MagPreferencesValid(const MagPreferences* p) {
    if ((p->version != 1 && p->version != 2) || (p->version == 1 && p->checksum != MagPreferencesHash(p)) || p->scale < 75 ||
        p->scale > 200)
        return false;
    for (int i = 0; i < 32; ++i)
        if (p->keys[i] < -1 || p->keys[i] >= KEY_COUNT) return false;
    for (int i = 0; i < 4; ++i)
        if (p->volume[i] < 0 || p->volume[i] > 100) return false;
    return true;
}
static bool MagPreferencesPath(const char* id, wchar_t* path) {
    if (!id || !id[0] || strlen(id) > 48) return false;
    for (int i = 0; id[i]; ++i)
        if (!((id[i] >= 'a' && id[i] <= 'z') || (id[i] >= 'A' && id[i] <= 'Z') || (id[i] >= '0' && id[i] <= '9') ||
              id[i] == '-' || id[i] == '_'))
            return false;
    wchar_t base[768], name[64];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, 768);
    if (!n || n >= 768) return false;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, id, -1, name, 64)) return false;
    if (swprintf_s(path, 1024, L"%ls\\MAGEngine", base) < 0) return false;
    if (!CreateDirectoryW(path, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    return swprintf_s(path, 1024, L"%ls\\MAGEngine\\%ls.magprefs", base, name) > 0;
}
static void MagPreferencesNow(MagPreferences* p) { // oyunun simdiki tercihleri
    memset(p, 0, sizeof(*p));
    p->version = 2;
    p->scale = mag_widgets.scale;
    memcpy(p->keys, mag_widgets.bindings, sizeof(p->keys));
    for (int i = 0; i < 4; ++i) p->volume[i] = mag_audio.target[i] / 10;
    p->text_speed = mag_present.cps;
    memcpy(p->options, mag_options, sizeof(p->options));
    strcpy_s(p->language, sizeof(p->language), mag_language);
}
// Surum 2 metni: bilinmeyen ya da gecersiz satir atlanir, o tercih oyunun kendi degerinde kalir.
static bool MagPreferencesParse(char* text, MagPreferences* p) {
    static const char* const buses[4] = {"effects", "music", "ambience", "ui"};
    char* context = NULL;
    char* line = strtok_s(text, "\r\n", &context);
    if (!line || strcmp(line, "MAG_PREFS 2")) return false;
    while ((line = strtok_s(NULL, "\r\n", &context))) {
        char a[24] = "", b[40] = "", c[40] = "";
        const int n = sscanf_s(line, "%23s %39s %39s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c, (unsigned)sizeof(c));
        const int v = n >= 2 ? atoi(n == 3 ? c : b) : 0;
        if (n == 2 && !strcmp(a, "scale") && v >= 75 && v <= 200) p->scale = v;
        if (n == 2 && !strcmp(a, "text_speed") && v >= 0 && v <= 1000) p->text_speed = v;
        if (n == 2 && !strcmp(a, "language") && MagLanguageCode(b)) strcpy_s(p->language, sizeof(p->language), b);
        if (n != 3) continue;
        for (int i = 0; i < 4; ++i)
            if (!strcmp(a, "volume") && !strcmp(b, buses[i]) && v >= 0 && v <= 100) p->volume[i] = v;
        if (!strcmp(a, "option") && MagOptionByName(b) >= 0 && v >= 0 && v <= mag_option_most[MagOptionByName(b)])
            p->options[MagOptionByName(b)] = v;
        const int slot = atoi(b), key = !strcmp(c, "none") ? -1 : MagKeyByName(c);
        if (!strcmp(a, "key") && slot >= 0 && slot < 32 && (key >= 0 || !strcmp(c, "none"))) p->keys[slot] = key;
    }
    return true;
}
bool UserSettings(const char* profile) {
    // Loading during a running game is forbidden: Start is the configuration boundary.
    if (mag_sim_tick || !profile) return false;
    wchar_t path[1024];
    if (!MagPreferencesPath(profile, path)) {
        strcpy_s(mag_preferences_error, 160, "Invalid profile or LOCALAPPDATA unavailable");
        return false;
    }
    MagPreferencesNow(&mag_preferences_base);
    int i = 0;
    for (; i < mag_preferences_count; ++i)
        if (!strcmp(profile, mag_preferences_cache[i].id)) break;
    if (i == mag_preferences_count) {
        if (i == 4) return false;
        FILE* file = NULL;
        MagPreferences candidate = mag_preferences_base;
        bool exists = false;
        errno_t error = _wfopen_s(&file, path, L"rb");
        if (!error && file) {
            static char text[8192];
            exists = true;
            const size_t n = fread(text, 1, sizeof(text) - 1, file);
            text[n] = 0;
            bool ok = !ferror(file) && fgetc(file) == EOF;
            fclose(file);
            const size_t old = offsetof(MagPreferences, text_speed); // surum 1: ikili
            if (ok && n == old && *(u32*)(void*)text == 1) {
                memcpy(&candidate, text, old);
            } else if (ok)
                ok = MagPreferencesParse(text, &candidate);
            if (!ok || !MagPreferencesValid(&candidate)) {
                strcpy_s(mag_preferences_error, 160, "Invalid user settings; defaults retained");
                return false;
            }
        } else if (error != ENOENT) {
            strcpy_s(mag_preferences_error, 160, "User settings cannot be read");
            return false;
        }
        strcpy_s(mag_preferences_cache[i].id, 49, profile);
        mag_preferences_cache[i].value = candidate;
        mag_preferences_cache[i].exists = exists;
        ++mag_preferences_count;
    }
    mag_preferences_active = i;
    mag_preferences_error[0] = 0;
    if (mag_preferences_cache[i].exists) {
        const MagPreferences* p = &mag_preferences_cache[i].value;
        UIScale(p->scale);
        memcpy(mag_widgets.bindings, p->keys, sizeof(p->keys));
        for (int j = 0; j < 4; ++j) Volume(j, p->volume[j]);
        if (p->text_speed >= 0) (void)TextSpeed(p->text_speed);
        if (strcmp(p->language, mag_language) && (!p->language[0] || MagLanguageCode(p->language))) (void)Language(p->language);
        for (int k = 0; k < MAG_OPTIONS; ++k)
            if (p->options[k] >= 0) MagOptionWrite(k, p->options[k]);
    }
    return true;
}
static void MagUserPreferences(const char* profile) {
    if (mag_preferences_host && profile[0]) (void)UserSettings(profile);
}
void Engine_StoreUserSettings(void) {
    if (mag_preferences_active < 0 || mag_record_draw) return;
    static const char* const buses[4] = {"effects", "music", "ambience", "ui"};
    MagPreferences p;
    const MagPreferences* base = &mag_preferences_base;
    MagPreferencesNow(&p);
    mag_preferences_cache[mag_preferences_active].value = p;
    mag_preferences_cache[mag_preferences_active].exists = true;
    mag_preferences_dirty = 0;
    static char text[8192];
    int at = sprintf_s(text, sizeof(text), "MAG_PREFS 2\n");
    if (p.scale != base->scale) at += sprintf_s(text + at, sizeof(text) - (size_t)at, "scale %d\n", p.scale);
    if (p.text_speed != base->text_speed) at += sprintf_s(text + at, sizeof(text) - (size_t)at, "text_speed %d\n", p.text_speed);
    if (strcmp(p.language, base->language))
        at += sprintf_s(text + at, sizeof(text) - (size_t)at, "language %s\n", p.language[0] ? p.language : "tr");
    for (int i = 0; i < 4; ++i)
        if (p.volume[i] != base->volume[i])
            at += sprintf_s(text + at, sizeof(text) - (size_t)at, "volume %s %d\n", buses[i], p.volume[i]);
    for (int i = 0; i < MAG_OPTIONS; ++i)
        if (p.options[i] >= 0 && p.options[i] != base->options[i])
            at += sprintf_s(text + at, sizeof(text) - (size_t)at, "option %s %d\n", mag_option_names[i], p.options[i]);
    for (int i = 0; i < 32; ++i) {
        char name[24] = "none";
        if (p.keys[i] >= 0) strcpy_s(name, sizeof(name), mag_key_names[p.keys[i]]);
        for (char* c = name; *c; ++c)
            if (*c == ' ') *c = '_';
        if (p.keys[i] != base->keys[i]) at += sprintf_s(text + at, sizeof(text) - (size_t)at, "key %d %s\n", i, name);
    }
    wchar_t path[1024], temp[1040];
    if (!MagPreferencesPath(mag_preferences_cache[mag_preferences_active].id, path) ||
        swprintf_s(temp, 1040, L"%ls.tmp", path) < 0)
        return;
    HANDLE file = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        strcpy_s(mag_preferences_error, 160, "Cannot write user settings");
        return;
    }
    DWORD written = 0;
    bool ok = WriteFile(file, text, (DWORD)at, &written, NULL) && written == (DWORD)at && FlushFileBuffers(file);
    CloseHandle(file);
    if (!ok || !MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp);
        strcpy_s(mag_preferences_error, 160, "Cannot commit user settings; previous file retained");
    }
}
// Kayit yuklenince tercihler kaydin degil oyuncunun olur (eski kayit sesi ve tuslari geri getirmez).
static MagPreferences mag_preferences_kept;
static void MagPreferencesLoad(bool loaded) {
    if (mag_preferences_active < 0) return;
    if (!loaded) {
        MagPreferencesNow(&mag_preferences_kept);
        return;
    }
    const MagPreferences* p = &mag_preferences_kept;
    if (!p->version) return;
    mag_widgets.scale = p->scale;
    memcpy(mag_widgets.bindings, p->keys, sizeof(p->keys));
    for (int i = 0; i < 4; ++i) mag_audio.target[i] = mag_audio.gain[i] = p->volume[i] * 10, mag_audio.fade[i] = 0;
    mag_present.cps = p->text_speed;
}
// Oyun penceresinin karesi: tercih degistiyse onbellek hemen (oyun yeniden baslasa da secim kalir), dosya iki saniye icinde.
static void MagPreferencesFrame(void) {
    if (mag_preferences_active < 0 || !mag_started || mag_time_seeking) return;
    MagPreferences p;
    MagPreferencesNow(&p);
    if (memcmp(&p, &mag_preferences_cache[mag_preferences_active].value, sizeof(p))) {
        mag_preferences_cache[mag_preferences_active].value = p;
        mag_preferences_cache[mag_preferences_active].exists = true;
        if (!mag_preferences_dirty) mag_preferences_dirty = GetTickCount64();
    }
    if (mag_preferences_dirty && GetTickCount64() > mag_preferences_dirty + 2000) Engine_StoreUserSettings();
}
