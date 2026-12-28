// Dosya: src/platform/win32_crash.c
// Cokme raporu (oyun ve editor). Program beklenmedik bicimde durunca <klasor>\YYYYMMDD-HHMMSS\ altina iki dosya yazar:
//   rapor.txt  hata turu, yeri (fonksiyon ve satir: .pdb yanindaysa), cagri yigini, uygulamanin satirlari (details)
//   cokme.dmp  Visual Studio ile acilan bellek goruntusu
// Yakalananlar: erisim hatasi, sifira bolme, yigin tasmasi, C kitapliginin "gecersiz parametre" ve abort sonlandirmalari.
// Rapor ayri bir is parcaciginda yazilir (yigin tasmasinda cokenin yigini kullanilamaz) ve en cok 20 saniye surer.
// Uygulama motorun ic durumuna yalniz details/files icinde bakar; orada olusan ikinci hata yakalanir, rapor yarim kalmaz.
#include <signal.h>
#include <dbghelp.h>
typedef struct {
    bool installed;
    wchar_t folder[900]; // raporlarin toplandigi klasor (yoksa olusturulur)
    void (*details)(FILE* out);
    void (*files)(const wchar_t* report); // rapor klasorune ek dosyalar
    void (*message)(const wchar_t* report); // kapanmadan once kullaniciya; NULL sessiz
    volatile LONG busy;
    wchar_t last[1024]; // son yazilan rapor klasoru
    char where[320]; // son hatanin yeri: "MagMoveFeet (exploration.c:512)"
} MagCrash;
static MagCrash mag_crash;
#define MAG_CRASH_PARAMETER 0xE0004D41u // C kitapligi gecersiz parametre
#define MAG_CRASH_ABORT 0xE0004D42u // abort()

typedef BOOL(WINAPI* MagMiniDumpFn)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                    PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);
typedef BOOL(WINAPI* MagSymInitFn)(HANDLE, PCWSTR, BOOL);
typedef DWORD(WINAPI* MagSymOptionsFn)(DWORD);
typedef BOOL(WINAPI* MagSymAddrFn)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);
typedef BOOL(WINAPI* MagSymLineFn)(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64);
typedef BOOL(WINAPI* MagSymCleanFn)(HANDLE);
typedef BOOL(WINAPI* MagWalkFn)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID, PREAD_PROCESS_MEMORY_ROUTINE64,
                                PFUNCTION_TABLE_ACCESS_ROUTINE64, PGET_MODULE_BASE_ROUTINE64, PTRANSLATE_ADDRESS_ROUTINE64);
typedef struct {
    EXCEPTION_POINTERS* info;
    DWORD thread;
    bool ok;
} MagCrashJob;

static const char* MagCrashName(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "bellek erisim hatasi";
    case EXCEPTION_STACK_OVERFLOW: return "yigin tasmasi (sonsuz ozyineleme ya da cok buyuk yerel dizi)";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "sifira bolme";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "gecersiz komut";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "dizi siniri";
    case EXCEPTION_IN_PAGE_ERROR: return "disk ya da ag okuma hatasi";
    case MAG_CRASH_PARAMETER: return "C kitapligina gecersiz parametre (sigmayan metin, kapali dosya ...)";
    case MAG_CRASH_ABORT: return "program kendini durdurdu (abort)";
    default: return "beklenmeyen hata";
    }
}
// Adres -> "modul.exe+0x1234  Fonksiyon (dosya.c:12)"; ad bulunamazsa yalniz modul ve konum.
static void MagCrashAddress(HANDLE process, DWORD64 address, MagSymAddrFn symbol, MagSymLineFn line, char* out, size_t cap,
                            char* where, size_t where_cap) {
    char module[MAX_PATH] = "?", name[300] = "";
    HMODULE base = NULL;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)(uintptr_t)address, &base) &&
        base)
        (void)GetModuleFileNameA(base, module, MAX_PATH);
    const char* file = strrchr(module, '\\');
    file = file ? file + 1 : module;
    union {
        SYMBOL_INFO info;
        char bytes[sizeof(SYMBOL_INFO) + 256];
    } s = {0};
    s.info.SizeOfStruct = sizeof(SYMBOL_INFO);
    s.info.MaxNameLen = 255;
    DWORD64 offset = 0;
    if (symbol && symbol(process, address, &offset, &s.info)) {
        IMAGEHLP_LINE64 l = {0};
        l.SizeOfStruct = sizeof(l);
        DWORD column = 0;
        if (line && line(process, address, &column, &l) && l.FileName) {
            const char* source = strrchr(l.FileName, '\\');
            (void)_snprintf_s(name, sizeof(name), _TRUNCATE, "%s (%s:%lu)", s.info.Name, source ? source + 1 : l.FileName,
                              l.LineNumber);
        } else
            (void)_snprintf_s(name, sizeof(name), _TRUNCATE, "%s+0x%llX", s.info.Name, (unsigned long long)offset);
    }
    unsigned long long at = base ? (unsigned long long)(address - (DWORD64)(uintptr_t)base) : (unsigned long long)address;
    (void)_snprintf_s(out, cap, _TRUNCATE, "%s+0x%llX  %s", file, at, name);
    if (where) {
        if (name[0])
            (void)_snprintf_s(where, where_cap, _TRUNCATE, "%s", name);
        else
            (void)_snprintf_s(where, where_cap, _TRUNCATE, "%s+0x%llX", file, at);
    }
}
static void MagCrashStack(FILE* out, HMODULE help, const MagCrashJob* job) {
    HANDLE process = GetCurrentProcess();
    MagSymInitFn start = (MagSymInitFn)(void*)GetProcAddress(help, "SymInitializeW");
    MagSymOptionsFn options = (MagSymOptionsFn)(void*)GetProcAddress(help, "SymSetOptions");
    MagSymAddrFn symbol = (MagSymAddrFn)(void*)GetProcAddress(help, "SymFromAddr");
    MagSymLineFn line = (MagSymLineFn)(void*)GetProcAddress(help, "SymGetLineFromAddr64");
    MagSymCleanFn clean = (MagSymCleanFn)(void*)GetProcAddress(help, "SymCleanup");
    MagWalkFn walk = (MagWalkFn)(void*)GetProcAddress(help, "StackWalk64");
    PFUNCTION_TABLE_ACCESS_ROUTINE64 table =
        (PFUNCTION_TABLE_ACCESS_ROUTINE64)(void*)GetProcAddress(help, "SymFunctionTableAccess64");
    PGET_MODULE_BASE_ROUTINE64 module = (PGET_MODULE_BASE_ROUTINE64)(void*)GetProcAddress(help, "SymGetModuleBase64");
    wchar_t folder[1024];
    DWORD n = GetModuleFileNameW(NULL, folder, 1024);
    wchar_t* slash = n && n < 1024 ? wcsrchr(folder, L'\\') : NULL;
    if (slash) *slash = 0;
    if (options) (void)options(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_NO_PROMPTS);
    bool symbols = start && start(process, slash ? folder : NULL, TRUE);
    char text[700];
    MagCrashAddress(process, (DWORD64)(uintptr_t)job->info->ExceptionRecord->ExceptionAddress, symbols ? symbol : NULL, line,
                    text, sizeof(text), mag_crash.where, sizeof(mag_crash.where));
    fprintf(out, "yer %s\n", text);
    fflush(out);
#if defined(_M_X64)
    HANDLE thread = OpenThread(THREAD_GET_CONTEXT | THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, job->thread);
    if (symbols && walk && table && module && thread) {
        CONTEXT context = *job->info->ContextRecord;
        STACKFRAME64 frame = {0};
        frame.AddrPC.Offset = context.Rip, frame.AddrPC.Mode = AddrModeFlat;
        frame.AddrFrame.Offset = context.Rbp, frame.AddrFrame.Mode = AddrModeFlat;
        frame.AddrStack.Offset = context.Rsp, frame.AddrStack.Mode = AddrModeFlat;
        fprintf(out, "\n-- cagri yigini\n");
        for (int i = 0; i < 48 && walk(IMAGE_FILE_MACHINE_AMD64, process, thread, &frame, &context, NULL, table, module, NULL);
             ++i) {
            if (!frame.AddrPC.Offset) break;
            // Donus adresi cagridan sonraki komuttur: satir icin bir bayt geriden bakilir.
            MagCrashAddress(process, frame.AddrPC.Offset - (i ? 1 : 0), symbol, line, text, sizeof(text), NULL, 0);
            fprintf(out, "%2d  %s\n", i, text);
            // C kitapligi ya da Windows icinde coktuyse hatanin yeri olarak programdaki ilk fonksiyon gosterilir.
            if (!strstr(mag_crash.where, ".c:")) {
                const char* name = strstr(text, "  ");
                if (name && strstr(name, ".c:") && !strstr(name, "win32_crash.c"))
                    strcpy_s(mag_crash.where, sizeof(mag_crash.where), name + 2);
            }
        }
    }
    if (thread) CloseHandle(thread);
#else
    (void)walk, (void)table, (void)module;
#endif
    if (symbols && clean) (void)clean(process);
}
static int MagCrashEnsureFolder(const wchar_t* path) {
    wchar_t part[1024];
    if (wcscpy_s(part, 1024, path)) return 0;
    for (wchar_t* c = part + 3; *c; ++c)
        if (*c == L'\\') {
            *c = 0;
            (void)CreateDirectoryW(part, NULL);
            *c = L'\\';
        }
    return CreateDirectoryW(path, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}
static DWORD WINAPI MagCrashWorker(void* arg) {
    MagCrashJob* job = arg;
    const EXCEPTION_RECORD* record = job->info->ExceptionRecord;
    SYSTEMTIME now;
    GetLocalTime(&now);
    wchar_t report[1024], path[1100];
    if (!MagCrashEnsureFolder(mag_crash.folder)) return 0;
    for (int k = 0; k < 20; ++k) { // ayni saniyede ikinci rapor: ad _2, _3 ...
        wchar_t tail[8] = L"";
        if (k) swprintf_s(tail, 8, L"_%d", k + 1);
        swprintf_s(report, 1024, L"%ls\\%04u%02u%02u-%02u%02u%02u%ls", mag_crash.folder, now.wYear, now.wMonth, now.wDay,
                   now.wHour, now.wMinute, now.wSecond, tail);
        if (CreateDirectoryW(report, NULL)) break;
    }
    wcscpy_s(mag_crash.last, 1024, report);
    swprintf_s(path, 1100, L"%ls\\rapor.txt", report);
    FILE* out = NULL;
    if (_wfopen_s(&out, path, L"wb") || !out) return 0;
    wchar_t exe[1024] = L"";
    char exe8[2048] = "";
    (void)GetModuleFileNameW(NULL, exe, 1024);
    const wchar_t* name = wcsrchr(exe, L'\\'); // yalniz dosya adi: klasor yolu kisisel bilgi tasiyabilir
    (void)WideCharToMultiByte(CP_UTF8, 0, name ? name + 1 : exe, -1, exe8, sizeof(exe8), NULL, NULL);
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS* nt = dos ? (const IMAGE_NT_HEADERS*)((const char*)dos + dos->e_lfanew) : NULL;
    fprintf(out, "MAG COKME RAPORU 1\nzaman %04u-%02u-%02u %02u:%02u:%02u\nprogram %s (yapi %08lX)\nhata 0x%08lX %s", now.wYear,
            now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, exe8, nt ? nt->FileHeader.TimeDateStamp : 0ul,
            record->ExceptionCode, MagCrashName(record->ExceptionCode));
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
        fprintf(out, " (%s 0x%llX)",
                record->ExceptionInformation[0] == 1   ? "yazma"
                : record->ExceptionInformation[0] == 8 ? "calistirma"
                                                       : "okuma",
                (unsigned long long)record->ExceptionInformation[1]);
    fputc('\n', out);
    fflush(out);
    // Bellek goruntusu once: sonraki adimlar bozuk durumda takilsa da elde kalir.
    HMODULE help = LoadLibraryExW(L"dbghelp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (help) {
        MagMiniDumpFn dump = (MagMiniDumpFn)(void*)GetProcAddress(help, "MiniDumpWriteDump");
        swprintf_s(path, 1100, L"%ls\\cokme.dmp", report);
        HANDLE file =
            dump ? CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL) : INVALID_HANDLE_VALUE;
        if (file != INVALID_HANDLE_VALUE) {
            MINIDUMP_EXCEPTION_INFORMATION e = {job->thread, job->info, FALSE};
            (void)dump(GetCurrentProcess(), GetCurrentProcessId(), file, (MINIDUMP_TYPE)(MiniDumpWithIndirectlyReferencedMemory),
                       &e, NULL, NULL);
            CloseHandle(file);
        }
    }
    __try {
        if (help) MagCrashStack(out, help, job);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fprintf(out, "(yigin okunamadi)\n");
    }
    fflush(out);
    __try {
        if (mag_crash.details) {
            fprintf(out, "\n-- durum\n");
            mag_crash.details(out);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fprintf(out, "(durumun gerisi okunamadi)\n");
    }
    fclose(out);
    __try {
        if (mag_crash.files) mag_crash.files(report);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ;
    }
    job->ok = true;
    return 0;
}
// Raporu yazar; ayni anda ikinci cagri reddedilir. Donus: rapor yazildi mi (yeri mag_crash.last / where).
static bool MagCrashWrite(EXCEPTION_POINTERS* info) {
    if (!mag_crash.installed || InterlockedCompareExchange(&mag_crash.busy, 1, 0)) return false;
    mag_crash.last[0] = 0;
    mag_crash.where[0] = 0;
    static MagCrashJob job; // is parcacigi zaman asiminda kalirsa da gecerli
    job = (MagCrashJob){info, GetCurrentThreadId(), false};
    HANDLE thread = CreateThread(NULL, 1 << 20, MagCrashWorker, &job, 0, NULL);
    bool done = thread && WaitForSingleObject(thread, 20000) == WAIT_OBJECT_0;
    if (thread) CloseHandle(thread);
    if (done) InterlockedExchange(&mag_crash.busy, 0);
    return done && job.ok;
}
static LONG WINAPI MagCrashFilter(EXCEPTION_POINTERS* info) {
    bool written = MagCrashWrite(info);
    if (mag_crash.message) mag_crash.message(written ? mag_crash.last : L"");
    return EXCEPTION_EXECUTE_HANDLER; // program sonlanir
}
static void __cdecl MagCrashParameter(const wchar_t* expression, const wchar_t* function, const wchar_t* file, unsigned int line,
                                      uintptr_t reserved) {
    (void)expression, (void)function, (void)file, (void)line, (void)reserved;
    RaiseException(MAG_CRASH_PARAMETER, EXCEPTION_NONCONTINUABLE, 0, NULL);
}
static void __cdecl MagCrashAbort(int code) {
    (void)code;
    RaiseException(MAG_CRASH_ABORT, EXCEPTION_NONCONTINUABLE, 0, NULL);
}
static void MagCrashInstall(const wchar_t* folder, void (*details)(FILE*), void (*files)(const wchar_t*),
                            void (*message)(const wchar_t*)) {
    wcscpy_s(mag_crash.folder, 900, folder);
    mag_crash.details = details;
    mag_crash.files = files;
    mag_crash.message = message;
    mag_crash.installed = true;
    ULONG guarantee = 32768; // yigin tasmasinda suzgec calisabilsin
    (void)SetThreadStackGuarantee(&guarantee);
    (void)SetUnhandledExceptionFilter(MagCrashFilter);
    (void)_set_invalid_parameter_handler(MagCrashParameter);
    (void)signal(SIGABRT, MagCrashAbort);
    (void)_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}
