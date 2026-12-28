// Eksikler 3: otomatik yedekler. Yalniz degisen icerik saklanir; fark, tek dosya ve butun proje geri getirme, Ctrl+Z, bozuk
// project.mag, seyreltme ve icerik temizligi, eksik/bozuk yedek, kabuktaki pencere ve arka plan isi.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,shb.status); return 1; } } while(0)
static GameOffscreenBuffer target;
static void Frame(const ShInput* in) { ShFrame(&target, in, 1.0f); }
static void Press(ShRect r) {
    ShInput in = {0};
    in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    in.inside = true;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false, in.released = true;
    Frame(&in);
    in.released = false;
    Frame(&in);
}
static bool PressId(const char* key, int i) {
    ShInput none = {0};
    none.mx = none.my = -1;
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, i));
    if (r.w <= 0) return false;
    Press(r);
    return true;
}
static int Objects(const wchar_t* folder) {
    int n = 0;
    for (int b = 0; b < 256; ++b) {
        wchar_t mask[1200];
        WIN32_FIND_DATAW f;
        swprintf_s(mask, 1200, L"%ls\\dosyalar\\%02x\\*", folder, b);
        HANDLE h = FindFirstFileW(mask, &f);
        if (h == INVALID_HANDLE_VALUE) continue;
        do n += !(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
        while (FindNextFileW(h, &f));
        FindClose(h);
    }
    return n;
}
static bool Same(const wchar_t* path, const char* text) {
    static char now[65536];
    return EdRead(path, now, sizeof(now)) && !strcmp(now, text);
}
static bool Put(const wchar_t* path, const char* text) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    bool ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], room[1300], script[1300], folder[900], extra[1300], path[1300];
    static char room1[65536], room2[65536], main1[65536], text[65536];
    char s1[16], s2[16], s3[16];
    static EdBackupDiffRow rows[64];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-backup-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    swprintf_s(project, 1200, L"%ls\\Şato Oyunu", root); // Turkce ve bosluklu klasor
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    swprintf_s(room, 1300, L"%ls\\data\\rooms\\start.mag", project);
    swprintf_s(script, 1300, L"%ls\\data\\main.magc", project);
    swprintf_s(extra, 1300, L"%ls\\data\\rooms\\sonradan.mag", project);
    CHECK(EdNewProject(project, false) && EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("rooms/start.mag")));
    swprintf_s(path, 1300, L"%ls\\build", project);
    CreateDirectoryW(path, NULL);
    swprintf_s(path, 1300, L"%ls\\build\\cikti.txt", project);
    CHECK(Put(path, "yedeklenmez") && EdRead(room, room1, sizeof(room1)) && EdRead(script, main1, sizeof(main1)));
    wchar_t backup_root[1100];
    CHECK(EdBackupRoot(manifest, backup_root, 1100) && !_wcsicmp(backup_root, project) && EdBackupFolder(backup_root, folder, 900));

    // 1. Ilk yedek, degismeyen proje, degisen tek dosya: yalniz yeni icerik saklanir.
    CHECK(EdBackupTake(project, ED_BACKUP_AUTO, s1) == 1 && strlen(s1) == 15);
    int first = Objects(folder);
    EdBackupSet set;
    CHECK(EdBackupLoad(folder, s1, &set) && set.count >= 3 && first >= 3 && first <= set.count && EdBackupFind(&set, "data/rooms/start.mag") &&
          EdBackupFind(&set, "data/project.mag") && !EdBackupFind(&set, "build/cikti.txt"));
    EdBackupFree(&set);
    CHECK(EdBackupTake(project, ED_BACKUP_AUTO, s2) == 0 && !strcmp(s1, s2) && EdBackupDiff(project, s1, rows, 64) == 0);
    CHECK(strstr(room1, "222B32"));
    strcpy_s(room2, sizeof(room2), room1);
    memcpy(strstr(room2, "222B32"), "445566", 6);
    EdJournalBreak();
    CHECK(EdWriteText(room, room2) && EdOpenRoom(EdFindAsset("rooms/start.mag")) && Put(extra, "room \"Yeni\" 960 540\n"));
    CHECK(EdBackupTake(project, ED_BACKUP_AUTO, s2) == 1 && strcmp(s2, s1) > 0 && Objects(folder) == first + 2);
    CHECK(EdBackupDiff(project, s1, rows, 64) == 2 && rows[0].kind == ED_BACKUP_CHANGED && !strcmp(rows[0].path, "data/rooms/start.mag") &&
          rows[1].kind == ED_BACKUP_NEW && !strcmp(rows[1].path, "data/rooms/sonradan.mag"));

    // 2. Kaydedilmemis degisiklik varken geri getirme yok; tek dosya geri gelir, Ctrl+Z geri alir.
    MagLayout next = ed.doc;
    next.background = 0x112233;
    CHECK(EdCommit(&next) && EdDirty() && EdBackupRestoreOpen(s1, NULL) == -1 && strstr(ed.error, "Kaydedilmemiş") && EdUndo() && !EdDirty());
    CHECK(DeleteFileW(script) && EdBackupRestoreOpen(s1, "data/main.magc") == 1 && Same(script, main1) && Same(room, room2));
    CHECK(EdBackupRestoreOpen(s1, "data/rooms/start.mag") == 1 && Same(room, room1) && ed.loaded && ed.doc.background == 0x222B32);
    CHECK(EdUndoAll(false) && Same(room, room2) && ed.doc.background == 0x445566);
    // Butun proje: sonradan eklenen dosya yerinde kalir; onceki hal de yedektedir.
    CHECK(EdBackupRestoreOpen(s1, NULL) == 1 && Same(room, room1) && GetFileAttributesW(extra) != INVALID_FILE_ATTRIBUTES);
    static EdBackupEntry list[ED_BACKUP_LIST];
    int count = EdBackupList(project, list, ED_BACKUP_LIST);
    CHECK(count >= 3 && list[0].reason != ED_BACKUP_MANUAL && strcmp(list[0].stamp, list[1].stamp) > 0 && !strcmp(list[count - 1].stamp, s1));
    bool before = false;
    for (int i = 0; i < count; ++i) before |= list[i].reason == ED_BACKUP_BEFORE;
    CHECK(before && EdBackupTake(project, ED_BACKUP_MANUAL, s3) == 1 && EdBackupTake(project, ED_BACKUP_MANUAL, s2) == 0 && !strcmp(s2, s3));

    // 3. Icerigi eksik ya da bozuk yedek hicbir dosyaya dokunmaz.
    CHECK(EdBackupLoad(folder, s1, &set));
    char hash[65];
    strcpy_s(hash, sizeof(hash), EdBackupFind(&set, "data/main.magc")->hash);
    EdBackupFree(&set);
    wchar_t object[1200], aside[1300];
    EdBackupObject(folder, hash, object, 1200);
    swprintf_s(aside, 1300, L"%ls.yan", object);
    CHECK(MoveFileW(object, aside) && Put(script, "void Start() {}\n") && EdBackupRestore(project, s1, NULL) == -1 && strstr(ed.error, "eksik") &&
          Same(script, "void Start() {}\n"));
    CHECK(Put(object, "bozuk icerik") && EdBackupRestore(project, s1, NULL) == -1 && strstr(ed.error, "geri getirilemedi") && Same(script, "void Start() {}\n"));
    CHECK(DeleteFileW(object) && MoveFileW(aside, object));
    swprintf_s(path, 1300, L"%ls\\20200101-000000.yedek", folder);
    CHECK(Put(path, "MAG_BACKUP 1\nneden elle\nf yarim") && !EdBackupLoad(folder, "20200101-000000", &set) && DeleteFileW(path));
    sprintf_s(text, sizeof(text), "MAG_BACKUP 1\nneden elle\nf %s 10 10 ../../disari.txt\nend 1\n", hash);
    CHECK(Put(path, text) && !EdBackupLoad(folder, "20200101-000000", &set) && DeleteFileW(path)); // proje disina yazilmaz

    // 4. project.mag bozuk: proje acilmaz, kok yoluyla geri gelir.
    CHECK(Put(manifest, "bozuk") && !EdOpenProject(manifest));
    CHECK(EdBackupRestore(project, s1, NULL) >= 1 && EdOpenProject(manifest) && EdOpenRoom(EdFindAsset("rooms/start.mag")) && Same(script, main1));

    // 5. Seyreltme: eski otomatikler gunde/haftada/ayda bire iner, elle alinan kalir, sahipsiz icerik silinir.
    EdBackupNow(s2);
    long long now = 0;
    CHECK(EdBackupWhen(s2, &now));
    int planted = 0;
    for (int k = 0; k < 400; ++k) { // 400 gun boyunca gunde iki yedek (en yenisi 2 gun once)
        for (int j = 0; j < 2 && planted < ED_BACKUP_LIST - 40; ++j) {
            if (k > 40 && (k % 5 || j)) continue;
            ULONGLONG ticks = (ULONGLONG)(now - (k + 2) * 86400ll - j * 3600) * 10000000ull;
            FILETIME ft = {(DWORD)ticks, (DWORD)(ticks >> 32)};
            SYSTEMTIME t;
            CHECK(FileTimeToSystemTime(&ft, &t));
            swprintf_s(path, 1300, L"%ls\\%04d%02d%02d-%02d%02d%02d.yedek", folder, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
            sprintf_s(text, sizeof(text), "MAG_BACKUP 1\nneden %s\nf %s 10 10 data/main.magc\nend 1\n", k == 100 ? "elle" : "otomatik", hash);
            CHECK(Put(path, text));
            ++planted;
        }
    }
    swprintf_s(object, 1200, L"%ls\\dosyalar\\00", folder);
    CreateDirectoryW(object, NULL);
    swprintf_s(object, 1200, L"%ls\\dosyalar\\00\\%064d", folder, 0); // hicbir yedegin gostermedigi icerik
    CHECK(Put(object, "sahipsiz") && planted > 100);
    int had = EdBackupList(project, list, ED_BACKUP_LIST);
    CHECK(EdBackupPrune(project) > 50 && GetFileAttributesW(object) == INVALID_FILE_ATTRIBUTES);
    count = EdBackupList(project, list, ED_BACKUP_LIST);
    int day = 0, week = 0, older = 0, manual = 0;
    for (int i = 0; i < count; ++i) {
        long long when = 0;
        EdBackupWhen(list[i].stamp, &when);
        long long age = (now - when) / 86400;
        manual += list[i].reason == ED_BACKUP_MANUAL;
        if (age >= 2 && age < 30) ++day;
        else if (age >= 30 && age < 182) ++week;
        else if (age >= 182) ++older;
    }
    CHECK(count < had && day >= 26 && day <= 29 && week >= 18 && week <= 25 && older >= 6 && older <= 9 && manual == 2 && EdBackupPrune(project) == 0);
    EdBackupObject(folder, hash, object, 1200);
    CHECK(GetFileAttributesW(object) != INVALID_FILE_ATTRIBUTES);

    // 6. Kabuk: ⋯ → Yedekler; yedek sec, tek dosya ve hepsi (iki tik), Esc; Ctrl+P'den de acilir.
    target.width = 1500, target.height = 860, target.pitch = 1500 * 4;
    target.memory = calloc(1500 * 860, 4);
    CHECK(target.memory);
    ShOpenRole(SH_ROLE_LEVEL);
    CHECK(PressId("top.more", 0) && shf.popup != 0);
    CHECK(PressId("sh.menu", SH_MORE_BACKUP));
    CHECK(shb.open && shb.count == count);
    int at = -1;
    for (int i = 0; i < shb.count; ++i)
        if (!strcmp(shb.list[i].stamp, s1)) at = i;
    CHECK(at >= 0 && PressId("backup.row", at) && shb.selected == at);
    EdJournalBreak();
    CHECK(EdWriteText(room, room2) && EdReopenProject("rooms/start.mag"));
    ShInput none = {0};
    none.mx = none.my = -1;
    Frame(&none);
    CHECK(shb.rows_count >= 1 && !strcmp(shb.rows[0].path, "data/rooms/start.mag") && PressId("backup.one", 0) && Same(room, room1) && strstr(shb.status, "geri geldi"));
    CHECK(PressId("backup.close", 0) && !shb.open);
    CHECK(EdWriteText(room, room2) && EdReopenProject("rooms/start.mag") && ShBackupOpen(NULL));
    for (int i = 0; i < shb.count; ++i)
        if (!strcmp(shb.list[i].stamp, s1)) at = i;
    CHECK(PressId("backup.row", at) && PressId("backup.all", 0) && shb.confirm && Same(room, room2) && PressId("backup.all", 0) && Same(room, room1) && !shb.confirm);
    int overflow = shu.overflow;
    Frame(&none);
    CHECK(shu.overflow == 0 || overflow == shu.overflow);
    none.escape = true;
    Frame(&none);
    none.escape = false;
    CHECK(!shb.open);
    // Arka plan: proje acilinca kendiliginden, dugmeyle elle.
    memcpy(strstr(room2, "445566"), "778899", 6); // hicbir yedekte olmayan hal
    CHECK(EdWriteText(room, room2) && EdReopenProject("rooms/start.mag") && EdBackupTick() == -2 && !EdBackupBusy());
    ed_backup.next = 0;
    CHECK(EdBackupTick() == -2 && EdBackupBusy());
    int got = -2;
    for (int i = 0; i < 2000 && got == -2; ++i) Sleep(5), got = EdBackupTick();
    CHECK(got == 1 && ed_backup.taken == 1 && !EdBackupBusy() && ed_backup.next > GetTickCount64());
    // Acilamayan proje: pencere baslangic ekraninda acilir, geri getirince projeyi yeniden acmak ister.
    CHECK(Put(manifest, "bozuk") && !EdOpenProject(manifest));
    sh.screen = SH_START;
    CHECK(ShBackupOpen(manifest) && shb.closed_project);
    for (int i = 0; i < shb.count; ++i)
        if (!strcmp(shb.list[i].stamp, s1)) at = i;
    CHECK(PressId("backup.row", at) && PressId("backup.all", 0) && PressId("backup.all", 0) && shb.want_reopen && EdOpenProject(manifest));
    if (GetEnvironmentVariableW(L"MAG_SHOT", path, 1300)) { // goruntu: gozle bakmak icin
        CHECK(ShBackupOpen(NULL));
        shb.selected = shb.count - 1;
        ShBackupDiffNow();
        Frame(&none);
        FILE* f = NULL;
        BITMAPFILEHEADER bf = {0x4D42, 54 + 1500 * 860 * 4, 0, 0, 54};
        BITMAPINFOHEADER bi = {40, 1500, -860, 1, 32, 0, 0, 0, 0, 0, 0};
        if (!_wfopen_s(&f, path, L"wb") && f) fwrite(&bf, 14, 1, f), fwrite(&bi, 40, 1, f), fwrite(target.memory, 4, 1500 * 860, f), fclose(f);
    }
    printf("PASS: %d checks; project backups keep only new content, single file and whole project come back (Ctrl+Z, previous state saved first), broken project.mag restored by path, damaged backup touches nothing, thinning by day/week/month with cleanup, panel and background run.\n", checks);
    return 0;
}
