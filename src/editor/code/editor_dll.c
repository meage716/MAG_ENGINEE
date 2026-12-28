// C girisli Oynat: oyunun C kodu (src/game/main_game.c) tools/game_dll.bat ile DLL olarak derlenir ve editor
// surecinde calisir; motor fonksiyonlari mag_editor.exe'den gelir (src/engine/generated/mag_exports.def).
// Oyun calisirken kaynak degisirse arka planda yeniden derlenir ve yeni kod durum korunarak yuklenir.
// Canli durumdaki fonksiyon adresleri (On, After/Every, kapilar, oda kurucusu) EVENT adlariyla yeni DLL'e tasinir.
typedef struct {
    HMODULE module;
    uintptr_t base, size;
    wchar_t copy[1100];
    HANDLE build;
    bool building, play_after;
    int last; // son derlemenin sonucu: 1 basarili, -1 hata (kim yoklarsa yoklasin; onizleme ve kod ekrani ortak)
    ULONGLONG source, checked;
    int serial, reloads;
} EdDll;
static EdDll ed_dll;
// Proje koku data/ klasorunun bir ustu: src/game ve build/game orada. Motor (tools/game_dll.bat) editorun yaninda;
// motor deposundaki demo projede ikisi ayni klasordur, Yeni proje ile acilan projede ayridir.
static bool EdDllPath(const wchar_t* tail, wchar_t* out, DWORD cap) {
    if (!mag_editor_root[0]) return false;
    wchar_t joined[1200];
    if (swprintf_s(joined, 1200, L"%ls\\..\\%ls", mag_editor_root, tail) < 0) return false;
    DWORD n = GetFullPathNameW(joined, cap, out, NULL);
    return n && n < cap;
}
static bool EdEnginePath(const wchar_t* tail, wchar_t* out, DWORD cap) {
    wchar_t exe[1100];
    DWORD n = GetModuleFileNameW(NULL, exe, 1100);
    if (!n || n >= 1100) return false;
    wchar_t* slash = wcsrchr(exe, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    wchar_t joined[1300];
    if (swprintf_s(joined, 1300, L"%ls%ls", exe, tail) < 0) return false;
    n = GetFullPathNameW(joined, cap, out, NULL);
    return n && n < cap;
}
static bool EdDllAvailable(void) {
    wchar_t code[1100], bat[1100];
    return EdDllPath(L"src\\game\\main_game.c", code, 1100) && EdEnginePath(L"tools\\game_dll.bat", bat, 1100) &&
           GetFileAttributesW(code) != INVALID_FILE_ATTRIBUTES && GetFileAttributesW(bat) != INVALID_FILE_ATTRIBUTES;
}
static ULONGLONG EdDllTime(FILETIME t) {
    return ((ULONGLONG)t.dwHighDateTime << 32) | t.dwLowDateTime;
}
static ULONGLONG EdDllFileTime(const wchar_t* path) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    return GetFileAttributesExW(path, GetFileExInfoStandard, &a) ? EdDllTime(a.ftLastWriteTime) : 0;
}
// Oyun kaynaklarinin (src/game/*.c, *.h) ve project.mag'in (content.h ondan uretilir) en yeni yazma zamani.
static ULONGLONG EdDllSourceTime(void) {
    wchar_t dir[1100], pattern[1200];
    if (!EdDllPath(L"src\\game", dir, 1100)) return 0;
    swprintf_s(pattern, 1200, L"%ls\\*", dir);
    ULONGLONG newest = EdDllFileTime(ed_manifest_path);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE) return newest;
    do {
        const wchar_t* dot = wcsrchr(f.cFileName, L'.');
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && dot && (!_wcsicmp(dot, L".c") || !_wcsicmp(dot, L".h")) &&
            EdDllTime(f.ftLastWriteTime) > newest)
            newest = EdDllTime(f.ftLastWriteTime);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return newest;
}
// Derlenmis DLL kaynaklardan ve editorden yeniyse yeniden derlemeden yuklenebilir.
static bool EdDllFresh(void) {
    wchar_t dll[1100], exe[1100];
    if (!EdDllPath(L"build\\game\\mag_game.dll", dll, 1100) || !GetModuleFileNameW(NULL, exe, 1100)) return false;
    ULONGLONG built = EdDllFileTime(dll);
    return built && built >= EdDllSourceTime() && built >= EdDllFileTime(exe);
}
// Arka planda tools/game_dll.bat; cikti build/game/build.log. play_after: bitince Oynat baslar.
static bool EdDllBuild(bool play_after) {
    if (ed_dll.building) {
        ed_dll.play_after |= play_after;
        return true;
    }
    if (!EdDllAvailable())
        return EdFail("C ile başlayan oyun için projede src/game/main_game.c, editörün yanında tools/game_dll.bat gerekir.");
    wchar_t root[1100], engine[1100], dir[1100], bat[1100], log[1100], command[3600];
    if (!EdDllPath(L".", root, 1100) || !EdEnginePath(L".", engine, 1100) || !EdDllPath(L"build", dir, 1100) ||
        !EdEnginePath(L"tools\\game_dll.bat", bat, 1100))
        return EdFail("Geçersiz proje yolu.");
    CreateDirectoryW(dir, NULL);
    wcscat_s(dir, 1100, L"\\game");
    CreateDirectoryW(dir, NULL);
    swprintf_s(log, 1100, L"%ls\\build.log", dir);
    swprintf_s(command, 3600, L"cmd.exe /d /s /c \"\"%ls\" \"%ls\" >\"%ls\" 2>&1\"", bat, root, log);
    STARTUPINFOW si = {0};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {0};
    ULONGLONG source = EdDllSourceTime();
    if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, engine, &si, &pi))
        return EdFail("tools/game_dll.bat başlatılamadı.");
    CloseHandle(pi.hThread);
    ed_dll.build = pi.hProcess;
    ed_dll.building = true;
    ed_dll.play_after = play_after;
    ed_dll.source = source;
    return true;
}
// 0: suruyor veya derleme yok, 1: basarili, -1: hata (ed.error: derleyicinin ilk hata satiri).
static int EdDllPoll(void) {
    if (!ed_dll.building || WaitForSingleObject(ed_dll.build, 0) == WAIT_TIMEOUT) return 0;
    DWORD code = 1;
    GetExitCodeProcess(ed_dll.build, &code);
    CloseHandle(ed_dll.build);
    ed_dll.build = NULL;
    ed_dll.building = false;
    ed_dll.last = code ? -1 : 1;
    if (!code) return 1;
    wchar_t path[1100];
    char text[16384] = "", line[200] = "C build failed: see build/game/build.log";
    if (EdDllPath(L"build\\game\\build.log", path, 1100)) {
        FILE* f = NULL;
        if (!_wfopen_s(&f, path, L"rb") && f) {
            size_t n = fread(text, 1, sizeof(text) - 1, f);
            text[n] = 0;
            fclose(f);
        }
    }
    for (char* row = text; *row;) {
        char* end = strchr(row, '\n');
        if (end) *end = 0;
        if (strstr(row, "error") || strstr(row, "hata") || strstr(row, "HATA")) {
            const char* name = strrchr(row, '\\');
            sprintf_s(line, sizeof(line), "C: %.180s", name ? name + 1 : row);
            break;
        }
        if (!end) break;
        row = end + 1;
    }
    for (char* c = line; *c; ++c)
        if ((unsigned char)*c < 32 || (unsigned char)*c > 126) *c = ' ';
    EdFail(line);
    return -1;
}
static bool EdDllInside(void (*f)(void), uintptr_t base, uintptr_t size) {
    uintptr_t p = (uintptr_t)f;
    return f && p >= base && p - base < size;
}
static uintptr_t EdDllImageSize(HMODULE m) {
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)m;
    return ((const IMAGE_NT_HEADERS*)((const u8*)m + dos->e_lfanew))->OptionalHeader.SizeOfImage;
}
// Olay kayit defterinden araliktaki kayitlari cikarir (DLL bosaltilmadan once).
static int EdDllForget(uintptr_t base, uintptr_t size, MagEventDef* removed, int cap) {
    int kept = 0, n = 0;
    for (int i = 0; i < mag_event_def_count; ++i) {
        if (EdDllInside(mag_event_defs[i].action, base, size)) {
            if (removed && n < cap) removed[n] = mag_event_defs[i];
            ++n;
        } else
            mag_event_defs[kept++] = mag_event_defs[i];
    }
    mag_event_def_count = kept;
    return n;
}
// Canli durumda fonksiyon adresi tutan alanlar: snapshot_codec.c MagActionsInField ile ayni liste + kayit adlari.
static int EdDllSlots(void (**slots[])(void), int cap) {
    int n = 0;
#define ED_SLOT(p) \
    do { \
        if (n < cap) slots[n++] = &(p); \
    } while (0)
    ED_SLOT(mag_room_current);
    ED_SLOT(mag_room_pending);
    ED_SLOT(mag_travel_from);
    for (int i = 0; i < MAG_JOB_LIMIT; ++i)
        if (mag_jobs[i].active) ED_SLOT(mag_jobs[i].action);
    for (int i = 0; i < MAG_BINDING_LIMIT; ++i)
        if (mag_bindings[i].active) ED_SLOT(mag_bindings[i].action);
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (mag_doors[i].active) ED_SLOT(mag_doors[i].target);
    for (int i = 0; i < mag_saved_action_count; ++i) ED_SLOT(mag_saved_actions[i].action);
#undef ED_SLOT
    return n;
}
// Eski DLL araligindaki adresleri ayni adli (yeni kaydedilmis) olaylara tasir. Once hepsi cozulur; eksik ad varsa hicbiri degismez.
static bool EdDllRemap(uintptr_t base, uintptr_t size, const MagEventDef* old, int old_count) {
    static void (**slots[512])(void);
    static void (*mapped[512])(void);
    int n = EdDllSlots(slots, 512);
    for (int i = 0; i < n; ++i) {
        void (*f)(void) = *slots[i];
        mapped[i] = f;
        if (!EdDllInside(f, base, size)) continue;
        const char* name = NULL;
        for (int k = 0; k < old_count && !name; ++k)
            if (old[k].action == f) name = old[k].name;
        mapped[i] = name ? MagEventByName(name) : NULL;
        if (!mapped[i]) {
            char text[160];
            sprintf_s(text, sizeof(text), "Yeni kod yüklenmedi: %.60s yeni kodda yok. Oyunu durdurup yeniden oynat.",
                      name ? name : "EVENT olmayan bir işlev");
            return EdFail(text);
        }
    }
    for (int i = 0; i < n; ++i) *slots[i] = mapped[i];
    return true;
}
// DLL'e ait Migration ve kayit adlari bosaltilan kodu gostermesin.
static void EdDllDropRange(uintptr_t base, uintptr_t size) {
    int kept = 0;
    for (int i = 0; i < mag_migration_count; ++i) {
        uintptr_t p = (uintptr_t)mag_migrations[i].convert;
        if (p < base || p - base >= size) mag_migrations[kept++] = mag_migrations[i];
    }
    mag_migration_count = kept;
    kept = 0;
    for (int i = 0; i < mag_saved_action_count; ++i)
        if (!EdDllInside(mag_saved_actions[i].action, base, size)) mag_saved_actions[kept++] = mag_saved_actions[i];
    mag_saved_action_count = kept;
}
// build/game/mag_game.dll'in bir kopyasini yukler (derleyici asil dosyayi yazabilsin). Oyun calisiyorsa eski kodun
// yerine gecer: oyun durumu oldugu gibi kalir, yalniz fonksiyonlar degisir. Basarisizlikta eski kod calismaya devam eder.
static bool EdDllLoad(void) {
    wchar_t built[1100], copy[1100];
    if (!EdDllPath(L"build\\game\\mag_game.dll", built, 1100) || !EdDllPath(L"build\\game", copy, 1100))
        return EdFail("Geçersiz proje yolu.");
    swprintf_s(copy + wcslen(copy), 1100 - wcslen(copy), L"\\mag_game_live_%lu_%d.dll", GetCurrentProcessId(), ++ed_dll.serial);
    if (!CopyFileW(built, copy, FALSE)) return EdFail("build/game/mag_game.dll kopyalanamadı.");
    static MagEventDef old[256];
    int old_count = ed_dll.module ? EdDllForget(ed_dll.base, ed_dll.size, old, 256) : 0;
    HMODULE m = LoadLibraryW(copy); // EVENT/ROOM kayitlari burada (DLL baslangici) yapilir
    void (*start)(void) = m ? (void (*)(void))GetProcAddress(m, "Start") : NULL,
         (*game)(void) = m ? (void (*)(void))GetProcAddress(m, "Game") : NULL;
    uintptr_t base = (uintptr_t)m, size = m ? EdDllImageSize(m) : 0;
    bool ok = start && game;
    if (!ok)
        EdFail(m ? "Oyunun C kodunda Start ve Game fonksiyonları olmalı." : "Oyunun DLL'i yüklenemedi (editör yeniden derlendiyse editor.bat çalıştır).");
    else if (ed_dll.module)
        ok = EdDllRemap(ed_dll.base, ed_dll.size, old, old_count);
    if (!ok) {
        if (m) {
            EdDllForget(base, size, NULL, 0);
            FreeLibrary(m);
        }
        for (int i = 0; i < old_count; ++i) mag_event_defs[mag_event_def_count++] = old[i];
        DeleteFileW(copy);
        return false;
    }
    if (ed_dll.module) {
        EdDllDropRange(ed_dll.base, ed_dll.size);
        FreeLibrary(ed_dll.module);
        DeleteFileW(ed_dll.copy);
        ++ed_dll.reloads;
    }
    ed_dll.module = m;
    ed_dll.base = base;
    ed_dll.size = size;
    wcscpy_s(ed_dll.copy, 1100, copy);
    ed_game_start = start;
    ed_game_step = game;
    ed.error[0] = 0;
    return true;
}
static void EdDllUnload(void) {
    if (!ed_dll.module) return;
    EdDllForget(ed_dll.base, ed_dll.size, NULL, 0);
    EdDllDropRange(ed_dll.base, ed_dll.size);
    FreeLibrary(ed_dll.module);
    DeleteFileW(ed_dll.copy);
    ed_dll.module = NULL;
    ed_dll.base = ed_dll.size = 0;
    ed_game_start = ed_game_step = NULL;
    ed_dll.reloads = 0;
}
// C girisinde Oynat: guncel DLL varsa hemen yuklenir (true), yoksa derleme baslar ve bitince EdDllTick 1 dondurur.
static bool EdDllPrepare(bool* ready) {
    *ready = false;
    if (ed_dll.module && EdDllSourceTime() <= ed_dll.source && !ed_dll.building) {
        *ready = true;
        return true;
    }
    if (!ed_dll.building && EdDllFresh()) {
        ed_dll.source = EdDllSourceTime();
        if (EdDllLoad()) {
            *ready = true;
            return true;
        }
    }
    return EdDllBuild(true);
}
// Editor zamanlayicisindan: 1 derleme bitti ve Oynat baslamali, 2 kod anlik yeniden yuklendi, -1 hata (ed.error), 0 yok.
static int EdDllTick(void) {
    int built = EdDllPoll();
    if (built < 0) {
        ed_dll.play_after = false;
        return -1;
    }
    if (built > 0) {
        bool play = ed_dll.play_after;
        ed_dll.play_after = false;
        if (play) return EdDllLoad() ? 1 : -1;
        if (ed.playing && ed.play_c) return EdDllLoad() ? 2 : -1;
        return 0;
    }
    if (ed.playing && ed.play_c && !ed_dll.building) {
        ULONGLONG now = GetTickCount64();
        if (now - ed_dll.checked >= 400) {
            ed_dll.checked = now;
            if (EdDllSourceTime() > ed_dll.source && !EdDllBuild(false)) return -1;
        }
    }
    return 0;
}
// --check-dll: derle, C girisiyle oynat, ayni kodu anlik yeniden yukle; oyun durumu ve olay baglantilari korunmali.
// demo: motor deposundaki demo (GAME degeri ve EVENT baglantilari da denetlenir); degilse Yeni proje ile kurulan C projesi.
static bool EdDllCheck(bool demo) {
    if (!ed.loaded) return EdFail("Önce bir oda aç.");
    ed.entry = ED_ENTRY_C;
    if (!EdDllBuild(false)) return false;
    int built = 0;
    for (int i = 0; i < 3000 && !(built = EdDllPoll()); ++i) Sleep(100);
    if (built <= 0) return built ? false : EdFail("C derlemesi zaman aşımına uğradı.");
    if (!EdDllLoad() || !EdPlay(960, 540)) return false;
    for (int i = 0; i < 30; ++i)
        if (!Engine_Step(NULL)) return EdFail("Oyunun adımı çalışmadı.");
    int room = Here(), bindings = 0;
    void (*before)(void) = MagEventByName("ReadDesk");
    if (room != EdRoomHandle(EdFindAsset(ed.file)) || (demo && !Set(GAME, MAG_STATE_LIMIT, 7)))
        return EdFail("C kodu düzenlenen odada başlamadı.");
    for (int i = 0; i < MAG_BINDING_LIMIT; ++i)
        if (mag_bindings[i].active && mag_bindings[i].action) ++bindings;
    uintptr_t old_base = ed_dll.base, old_size = ed_dll.size;
    if (!EdDllLoad()) return false;
    for (int i = 0; i < MAG_BINDING_LIMIT; ++i)
        if (mag_bindings[i].active && EdDllInside(mag_bindings[i].action, old_base, old_size))
            return EdFail("Bir olay hâlâ kaldırılmış koda bağlı.");
    if (ed_dll.reloads != 1 || Here() != room || (demo && Get(GAME, MAG_STATE_LIMIT) != 7) ||
        (before && (MagEventByName("ReadDesk") == before || !EdDllInside(MagEventByName("ReadDesk"), ed_dll.base, ed_dll.size))))
        return EdFail("Reload lost game state");
    for (int i = 0; i < 60; ++i)
        if (!Engine_Step(NULL)) return EdFail("Yeniden yükledikten sonra oyunun adımı çalışmadı.");
    if (!demo) {
        EdStructureRefresh();
        if (ed_door_count < 1) return EdFail("Yeni projede kapı yok.");
        int rx, ry, rw, rh;
        EdDoorRect(&ed_doors[0], &ed.doc, &rx, &ry, &rw, &rh);
        // Kapiya yuru, E ile gec: yeni projenin iki odasi C kodundan da baglidir.
        if (!Place(PLAYER, (f32)(rx - 40), (f32)(ry + rh / 2 - 20))) return EdFail("Oyuncu kapıya konamadı.");
        GameInput input = {0};
        input.e.pressed = true;
        if (!Engine_Step(&input)) return EdFail("Oyunun adımı çalışmadı.");
        for (int i = 0; i < 40; ++i)
            if (!Engine_Step(NULL)) return EdFail("Oyunun adımı çalışmadı.");
        if (Here() == room) return EdFail("Kapı ikinci odaya götürmedi.");
    }
    EdStop();
    EdDllUnload();
    return !demo || bindings > 0 || EdFail("Hiçbir olay bağlantısı denenmedi.");
}
// --check-dll-new: gecici klasorde C girisli Yeni proje kurar ve EdDllCheck(false) ile dener; klasor sonra silinir.
static bool EdDllCheckNewProject(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    if (!GetTempPathW(1024, base)) return EdFail("Geçici klasör bulunamadı.");
    swprintf_s(folder, 1100, L"%lsmag-new-c-%lu", base, GetCurrentProcessId());
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    bool ok = EdNewProject(folder, true) && EdOpenProject(manifest) && EdOpenRoom(0) && EdDllCheck(false);
    char error[256];
    strcpy_s(error, sizeof(error), ed.error);
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    strcpy_s(ed.error, sizeof(ed.error), error);
    return ok;
}
