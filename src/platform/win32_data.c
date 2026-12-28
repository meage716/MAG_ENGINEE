// Icerik yollarini calisma klasorune degil exe/data klasorune baglar.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include "../engine/core/data_file.h"
// Oynatici baska bir proje klasoruyle de calisir (editorun "Ayri pencerede oyna"si: mag_player.exe --project KLASOR). Bos:
// exe'nin klasoru. Veri <klasor>\\data'dan okunur; kayitlar ve raporlar <klasor>\\build\\oyna altina yazilir.
static wchar_t mag_home[800];
DWORD MagExeFile(wchar_t* path, DWORD cap) {
    if (!mag_home[0]) return GetModuleFileNameW(NULL, path, cap);
    return swprintf_s(path, cap, L"%ls\\oyna.exe", mag_home) < 0 ? 0 : (DWORD)wcslen(path);
}
static wchar_t
    mag_user_home[800]; // yalniz yazilan dosyalar baska klasore (editorun bot iscileri: kullanicinin kayitlari korunur)
void MagUserHome(const wchar_t* folder) {
    if (!folder || wcslen(folder) >= 700)
        mag_user_home[0] = 0;
    else
        wcscpy_s(mag_user_home, 800, folder);
}
DWORD MagUserFile(wchar_t* path, DWORD cap) { // yazilan dosyalarin yani
    if (mag_user_home[0]) return swprintf_s(path, cap, L"%ls\\oyna.exe", mag_user_home) < 0 ? 0 : (DWORD)wcslen(path);
    if (!mag_home[0]) return GetModuleFileNameW(NULL, path, cap);
    return swprintf_s(path, cap, L"%ls\\build\\oyna\\oyna.exe", mag_home) < 0 ? 0 : (DWORD)wcslen(path);
}
bool MagHomeSet(const wchar_t* folder) {
    wchar_t path[1024];
    if (!folder || !folder[0] || wcslen(folder) >= 700 || GetFileAttributesW(folder) == INVALID_FILE_ATTRIBUTES) return false;
    wcscpy_s(mag_home, 800, folder);
    size_t n = wcslen(mag_home);
    while (n > 3 && (mag_home[n - 1] == L'\\' || mag_home[n - 1] == L'/')) mag_home[--n] = 0;
    swprintf_s(path, 1024, L"%ls\\build", mag_home);
    CreateDirectoryW(path, NULL);
    swprintf_s(path, 1024, L"%ls\\build\\oyna", mag_home);
    CreateDirectoryW(path, NULL);
    return true;
}
static bool MagReadDataTextDisk(const char* name, char* buffer, size_t capacity) {
    wchar_t path[1024], relative[256];
    if (!name || !name[0] || !buffer || capacity < 2 || strlen(name) >= 256 || name[0] == '/' || name[0] == '\\' ||
        strstr(name, "..") || strchr(name, ':'))
        return false;
    DWORD length = MagExeFile(path, 1024);
    if (!length || length >= 1024 || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, relative, 256)) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"data\\") || wcscat_s(path, 1024, relative)) return false;
#ifdef MAG_EDITOR
    if (!MagEditorAssetPath(name, path, 1024)) return false;
#endif
#ifdef MAG_EDITOR
    if (mag_editor_override_name[0] && !strcmp(name, mag_editor_override_name)) {
        if (strlen(mag_editor_override_text) >= capacity) return false;
        strcpy_s(buffer, capacity, mag_editor_override_text);
        return true;
    }
#endif
    FILE* file = NULL;
    if (_wfopen_s(&file, path, L"rb") || !file) return false;
    size_t count = fread(buffer, 1, capacity - 1, file);
    bool ok = !ferror(file) && fgetc(file) == EOF && !ferror(file) && !memchr(buffer, 0, count);
    fclose(file);
    buffer[count] = 0;
    if (count >= 3 && (unsigned char)buffer[0] == 0xEF && (unsigned char)buffer[1] == 0xBB && (unsigned char)buffer[2] == 0xBF)
        memmove(buffer, buffer + 3, count - 2); // UTF-8 BOM (Not Defteri) atlanir (25.7d)
    return ok;
}
// Sinirli oturum onbellegi: basarili ve basarisiz okumalar yeniden yurutmede sabit.
// Tablo (ad, metnin yeri) durum bolgesindedir; metinler yalniz eklenen ayri bir alanda (durum degil): 1024 dosya, dosya
// basina en cok 1 MiB (27.3; eskiden 32 KB) (oyun denemesi, 19 Ekim: 64 dosyalik onbellek dolunca 65. dosya hic yuklenmiyordu). Alandaki kayit
// adiyla dogrulanir (eski bir anlik goruntu baska oturumun alanina bakarsa dosya yeniden okunur).
enum { MAG_DATA_TEXT_LIMIT = 1024 };
static struct {
    char name[256];
    int at;
    bool ok;
} mag_data_cache[MAG_DATA_TEXT_LIMIT];
static int mag_data_count;
static bool mag_data_session;
static char* mag_data_arena;
static size_t mag_data_used, mag_data_cap;
static unsigned mag_data_serial;
unsigned MagDataSerial(void) {
    return mag_data_session ? mag_data_serial : 0;
}
void MagDataSession(bool active) {
    if (!++mag_data_serial) mag_data_serial = 1;
    mag_data_count = 0;
    mag_data_used = 0;
    mag_data_session = active;
}
// Alana "ad\0metin\0" ekler. Donus: yeri (-1 sigmadi).
static int MagDataArenaPut(const char* name, const char* text) {
    size_t n = strlen(name) + 1, t = strlen(text) + 1;
    if (mag_data_used + n + t > (size_t)INT_MAX) return -1;
    if (mag_data_used + n + t > mag_data_cap) {
        size_t cap = mag_data_cap ? mag_data_cap : 1u << 20;
        while (cap < mag_data_used + n + t) cap *= 2;
        char* grown = (char*)realloc(mag_data_arena, cap);
        if (!grown) return -1;
        mag_data_arena = grown;
        mag_data_cap = cap;
    }
    int at = (int)mag_data_used;
    memcpy(mag_data_arena + at, name, n);
    memcpy(mag_data_arena + at + n, text, t);
    mag_data_used += n + t;
    return at;
}
static const char* MagDataArenaText(int index) {
    int at = mag_data_cache[index].at;
    const char* name = mag_data_cache[index].name;
    if (at < 0 || (size_t)at >= mag_data_used || strcmp(mag_data_arena + at, name)) return NULL;
    return mag_data_arena + at + strlen(name) + 1;
}
bool MagReadDataText(const char* name, char* buffer, size_t capacity) {
    if (!mag_data_session) return MagReadDataTextDisk(name, buffer, capacity);
    if (!name || !buffer || capacity < 2 || strlen(name) >= 256) return false;
    int index = 0;
    for (; index < mag_data_count; ++index)
        if (!strcmp(name, mag_data_cache[index].name)) break;
    if (index == mag_data_count && mag_data_count == MAG_DATA_TEXT_LIMIT) return false;
    const char* text = index < mag_data_count && mag_data_cache[index].ok ? MagDataArenaText(index) : NULL;
    if (index == mag_data_count || (mag_data_cache[index].ok && !text)) {
        static char read[1 << 20]; // 27.3: dosya basina 1 MiB (betik, proje listesi)
        if (index == mag_data_count) ++mag_data_count;
        strcpy_s(mag_data_cache[index].name, 256, name);
        mag_data_cache[index].ok = MagReadDataTextDisk(name, read, sizeof(read));
        mag_data_cache[index].at = mag_data_cache[index].ok ? MagDataArenaPut(name, read) : -1;
        mag_data_cache[index].ok = mag_data_cache[index].ok && mag_data_cache[index].at >= 0;
        text = mag_data_cache[index].ok ? MagDataArenaText(index) : NULL;
    }
    if (!mag_data_cache[index].ok || !text || strlen(text) >= capacity) return false;
    strcpy_s(buffer, capacity, text);
    return true;
}

// Anında yeniden yukleme: once proje kokundeki kaynak data/ (build.bat'in yani), yoksa exe/data.
// Oturum onbellegini atlar ve okunan yeni metni onbellege yazar (RestartGame eski kodu geri getirmez).
bool MagReadSourceText(const char* name, char* buffer, size_t capacity) {
    if (!name || !name[0] || !buffer || capacity < 2 || strlen(name) >= 256 || name[0] == '/' || name[0] == '\\' ||
        strstr(name, "..") || strchr(name, ':'))
        return false;
    bool ok = false;
#ifndef MAG_EDITOR
    wchar_t root[1024], relative[256], path[1024];
    DWORD length = MagExeFile(root, 1024);
    if (length && length < 1024 && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, relative, 256)) {
        for (int up = 0; up < 4 && !ok; ++up) {
            wchar_t* slash = wcsrchr(root, L'\\');
            if (!slash) break;
            *slash = 0;
            if (swprintf_s(path, 1024, L"%ls\\build.bat", root) < 0 || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
                continue;
            if (swprintf_s(path, 1024, L"%ls\\data\\%ls", root, relative) < 0) break;
            FILE* file = NULL;
            if (_wfopen_s(&file, path, L"rb") || !file) break;
            size_t count = fread(buffer, 1, capacity - 1, file);
            ok = !ferror(file) && fgetc(file) == EOF && !ferror(file) && !memchr(buffer, 0, count);
            fclose(file);
            buffer[count] = 0;
            break;
        }
    }
#endif
    if (!ok) ok = MagReadDataTextDisk(name, buffer, capacity);
    for (int i = 0; ok && i < mag_data_count; ++i)
        if (!strcmp(mag_data_cache[i].name, name) && strlen(buffer) < ((size_t)1 << 20)) {
            int at = MagDataArenaPut(name, buffer);
            if (at >= 0) mag_data_cache[i].at = at, mag_data_cache[i].ok = true, ++mag_data_serial;
        }
    return ok;
}
