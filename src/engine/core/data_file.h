#ifndef MAG_DATA_FILE_H
#define MAG_DATA_FILE_H
#include <stddef.h>
#include "../mag_types.h"
unsigned long MagExeFile(wchar_t* path, unsigned long cap); // veri klasorunun yani (win32_data.c)
unsigned long MagUserFile(wchar_t* path, unsigned long cap); // kayit ve raporlarin yani
void MagUserHome(const wchar_t* folder); // NULL: olagan yer (win32_data.c)
bool MagHomeSet(const wchar_t* folder); // --project KLASOR
bool MagReadDataText(const char* name, char* buffer, size_t capacity);
void MagDataSession(bool active);
unsigned MagDataSerial(void); // oturum onbelleginin numarasi (dosyalar sabit); 0: oturum yok, her okuma diskten
bool MagReadSourceText(const char* name, char* buffer, size_t capacity); // kaynak data/ once, onbellek atlanir
#endif
