// Onizleme korumasi: oyunun kodu (C DLL'i ya da motor) onizlemede cokerse editor kapanmaz. Hata yakalanir, cokme raporu yazilir
// (platform/win32_crash.c; editor kurduysa), onizleme durur ve hatanin yeri kullaniciya soylenir. Yeniden baslatinca motor
// bastan kurulur (Engine_Start). Hata ayiklayici bagliyken hata ona birakilir.
#include <malloc.h>
#include "../../platform/win32_crash.c"
static char ed_guard_text[400]; // son yakalanan hata ("" yok); onizleme okuyup temizler
static int ed_guard_count;
// Editorun hata raporlari: %LOCALAPPDATA%\MagEngine\cokme.
static bool EdCrashFolder(wchar_t* out, size_t cap) {
    wchar_t base[600];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, 600);
    if (!n || n >= 600) return false;
    return swprintf_s(out, cap, L"%ls\\MagEngine\\cokme", base) > 0;
}
static int EdGuardFilter(EXCEPTION_POINTERS* info) {
    if (IsDebuggerPresent()) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = info->ExceptionRecord->ExceptionCode;
    bool written = MagCrashWrite(info);
    ++ed_guard_count;
    (void)_snprintf_s(ed_guard_text, sizeof(ed_guard_text), _TRUNCATE, "Oyun çöktü%s%s: %s. Editör açık; düzeltip yeniden başlat.",
                      written && mag_crash.where[0] ? " → " : "", written ? mag_crash.where : "", MagCrashName(code));
    return EXCEPTION_EXECUTE_HANDLER;
}
static bool EdGuardStart(int width, int height) {
    bool ok = false, overflow = false;
    ed_guard_text[0] = 0;
    __try {
        ok = Engine_Start(width, height) && Engine_Step(NULL);
    } __except (EdGuardFilter(GetExceptionInformation())) {
        overflow = GetExceptionCode() == EXCEPTION_STACK_OVERFLOW;
    }
    if (overflow) (void)_resetstkoflw();
    return ok;
}
static bool EdGuardStep(const GameInput* input) {
    bool ok = false, overflow = false;
    __try {
        ok = Engine_Step(input);
    } __except (EdGuardFilter(GetExceptionInformation())) {
        overflow = GetExceptionCode() == EXCEPTION_STACK_OVERFLOW;
    }
    if (overflow) (void)_resetstkoflw();
    return ok;
}
static bool EdGuardDraw(GameOffscreenBuffer* buffer) {
    bool ok = false, overflow = false;
    __try {
        ok = Engine_Draw(buffer);
    } __except (EdGuardFilter(GetExceptionInformation())) {
        overflow = GetExceptionCode() == EXCEPTION_STACK_OVERFLOW;
    }
    if (overflow) (void)_resetstkoflw();
    return ok;
}
