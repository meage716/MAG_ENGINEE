// 23.3b: oyuncu test kaydi. Ayar 'playtest true' (ayar dosyasi okunur), yalniz oyun penceresi izin verince
// (MagPlaytestBegin) <exe>\playtest\*.magtest yazilir: odaya giriste ve saniyede bir konum, olum (yukselen kenar), ayni odada
// 120 sn takilma (bir kez), kapanista birakma noktasi. Izin yokken, ayar kapaliyken ve geri sarma sirasinda yazilmaz.
#include "test_runtime.h"
#include <stdio.h>
#include <shellapi.h>
#include <share.h>
#pragma comment(lib, "shell32.lib")
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,Error()); return 1; } } while(0)
static void Oda(void) {
    RoomSize(1600, 900);
    Player(400, 300);
}
void Start(void) {
    MagRoomFn(Oda);
}
void Game(void) {}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i) {
        if (!Engine_Step(NULL)) return false;
        Engine_PlaytestFrame();
    }
    return true;
}
// playtest klasorundeki tek dosyanin metni.
static bool ReadLog(char* text, size_t cap, int* files) {
    wchar_t pattern[1100], path[1100];
    DWORD n = GetModuleFileNameW(NULL, pattern, 1024);
    wchar_t* slash = n ? wcsrchr(pattern, L'\\') : NULL;
    if (!slash) return false;
    wcscpy_s(slash + 1, 64, L"playtest\\*.magtest");
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    *files = 0;
    text[0] = 0;
    if (h == INVALID_HANDLE_VALUE) return true;
    do {
        ++*files;
        wcscpy_s(path, 1100, pattern);
        wcscpy_s(wcsrchr(path, L'\\') + 1, 300, f.cFileName);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    FILE* file = NULL;
    file = _wfsopen(path, L"rb", _SH_DENYNO); // oyun dosyayi acik tutar
    if (!file) return false;
    size_t got = fread(text, 1, cap - 1, file);
    text[got] = 0;
    fclose(file);
    return true;
}
static int Count(const char* text, const char* word) {
    int n = 0;
    for (const char* p = strstr(text, word); p; p = strstr(p + 1, word)) n += p == text || p[-1] == '\n';
    return n;
}
int main(void) {
    int checks = 0;
    static char text[1 << 20];
    int files = 0;
    // Ayar okunur.
    {
        MagSettings s = {0};
        char setting[] = "MAG_SETTINGS 1\nplaytest true\n", bad[] = "MAG_SETTINGS 1\nplaytest evet\n";
        CHECK(MagParseSettings(setting, "t", &s) && s.playtest == 1);
        MagSettings b = {0};
        CHECK(!MagParseSettings(bad, "t", &b));
    }
    {
        wchar_t dir[1100];
        DWORD n = GetModuleFileNameW(NULL, dir, 1024);
        wcscpy_s(wcsrchr(dir, L'\\') + 1, 64, L"playtest");
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, dir);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
        (void)n;
    }
    CHECK(Engine_Start(1280, 720));
    CHECK(Engine_Step(NULL));
    // Izin yok (editor, bot, test): ayar acik olsa da dosya yok.
    mag_playtest_setting = 1;
    CHECK(Steps(120) && ReadLog(text, sizeof(text), &files) && files == 0);
    // Oyun penceresi izin verir: konum ornekleri.
    Engine_PlaytestBegin();
    CHECK(Steps(181) && ReadLog(text, sizeof(text), &files) && files == 1);
    Engine_PlaytestEnd(); // dosya kapanir (okumak icin); yeniden acilmaz, kontrol sonra ayni dosyaya eklenmez
    CHECK(ReadLog(text, sizeof(text), &files) && !strncmp(text, "MAG_PLAYTEST 1\nstart ", 21));
    CHECK(Count(text, "pos ") >= 3 && Count(text, "quit ") == 1 && strstr(text, "quit room_"));
    // Yeni oturum: olum (bir kez), takilma (120 sn sonra bir kez), geri sarma sirasinda yazilmaz.
    {
        wchar_t dir[1100];
        DWORD n = GetModuleFileNameW(NULL, dir, 1024);
        wcscpy_s(wcsrchr(dir, L'\\') + 1, 64, L"playtest");
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, dir);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
        (void)n;
    }
    mag_playtest.open = mag_playtest.failed = false;
    mag_playtest.room = INT_MIN;
    mag_playtest.lines = 0;
    CHECK(Steps(10));
    mag_combat_enabled = true;
    mag_health = 0;
    CHECK(Steps(30));
    mag_health = 3;
    CHECK(Steps(30));
    mag_health = 0;
    CHECK(Steps(5));
    mag_health = 3;
    mag_combat_enabled = false;
    CHECK(Steps(120 * 60));
    mag_history_replaying = true;
    int before = mag_playtest.lines;
    CHECK(Steps(300));
    CHECK(mag_playtest.lines == before); // geri sarma/yeniden oynatma sirasinda yazilmaz
    mag_history_replaying = false;
    Engine_PlaytestEnd();
    CHECK(ReadLog(text, sizeof(text), &files) && files == 1);
    CHECK(Count(text, "death ") == 2 && Count(text, "stuck ") == 1 && Count(text, "quit ") == 1 && Count(text, "pos ") >= 120);
    {
        char room[64];
        int x = 0, y = 0;
        float t = 0;
        const char* d = strstr(text, "\ndeath ");
        CHECK(d && sscanf_s(d + 1, "death %63s %d %d %f", room, (unsigned)sizeof(room), &x, &y, &t) == 4);
        CHECK(!strncmp(room, "room_", 5) && x > 300 && x < 500 && y > 300 && t > 0);
    }
    // Ayar kapali: yazilmaz.
    mag_playtest.open = false;
    mag_playtest_setting = 2;
    before = mag_playtest.lines;
    CHECK(Steps(120) && mag_playtest.lines == before && !mag_playtest.file);
    printf("PASS: %d checks; playtest log: setting parsed, written only when the game window allows it, position on room entry and "
           "every second, death on the rising edge, stuck after 120 s in one room (once), quit point on close; nothing during replay "
           "or with the setting off.\n",
           checks);
    return 0;
}
