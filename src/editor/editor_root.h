#ifndef MAG_EDITOR_ROOT_H
#define MAG_EDITOR_ROOT_H
#define MAG_EDITOR 1
#include <stdbool.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <wchar.h>
#ifdef PlaySound
#undef PlaySound
#endif
#include <stdio.h>
static wchar_t mag_editor_root[1024];
// Oynat sirasinda duzenlenen odanin kaydedilmemis metni (dosya degismez).
// Editor metin kapasiteleri (27.3b): dosya metni 256 KB (eskiden 32 KB), odanin prop disi kayitlari 64 KB (eskiden 4 KB).
#define ED_TEXT_BYTES 262144
#define ED_EXTRAS_BYTES 65536
#define ED_MANIFEST_BYTES (1 << 20) // project.mag: motorun okudugu sinir (project.c); tek yerden
static char mag_editor_override_name[256], mag_editor_override_text[ED_TEXT_BYTES];
static bool MagEditorAssetPath(const char* name, wchar_t* path, size_t capacity) {
    if (!mag_editor_root[0]) return true;
    if (!name || name[0] == '/' || name[0] == '\\' || strstr(name, "..") || strchr(name, ':')) return false;
    wchar_t relative[256];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, relative, 256)) return false;
    return swprintf_s(path, capacity, L"%ls\\%ls", mag_editor_root, relative) > 0;
}
#endif
