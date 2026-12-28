// Dosya: src/platform/win32_main.c
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

// Platform code uses the public API. src/mag_build.c assembles the program.
#include "../engine/mag_engine.h"
#include "../engine/mag.h"
#include "../engine/core/data_file.h"
#if !defined(MAG_EXAMPLE_STORY)
#include "win32_pad.c" // oyun kolu (Eksikler 18)
#endif

static bool global_running = true;

typedef struct {
    BITMAPINFO info;
    void* memory;
    int width;
    int height;
    int pitch;
} Win32OffscreenBuffer;

static Win32OffscreenBuffer global_backbuffer;
static GameInput global_input;
// Cizici (22.3): varsayilan D3D11 (kare komut listesini GPU isler); "--software" ya da MAG_RENDERER=software yazilim cizicisi.
// GPU kurulamazsa ya da cihaz kaybolup geri gelmezse ayni liste yazilimla islenir. Tanimlar motor dosyalarinda (ayni birim).
#if !defined(MAG_EXAMPLE_STORY)
static bool MagGpuInit(HWND window, int width, int height, bool warp);
static bool MagGpuPresent(void);
static bool MagGpuActive(void);
static void MagGpuShutdown(void);
static void MagFrameRaster(GameOffscreenBuffer* buffer);
static bool mag_frame_gpu;
static bool global_gpu;
static bool MagRecoveryFolder(wchar_t* out, size_t cap); // recovery.c
static bool global_smoke_failed; // 23.3c: --smoke denemesi hata kanalinda hata buldu
#endif

static void Win32ResizeDIBSection(Win32OffscreenBuffer* buffer, int width, int height) {
    if (buffer->memory) VirtualFree(buffer->memory, 0, MEM_RELEASE);
    buffer->width = width;
    buffer->height = height;
    buffer->pitch = width * 4;
    buffer->info.bmiHeader.biSize = sizeof(buffer->info.bmiHeader);
    buffer->info.bmiHeader.biWidth = buffer->width;
    buffer->info.bmiHeader.biHeight = -buffer->height;
    buffer->info.bmiHeader.biPlanes = 1;
    buffer->info.bmiHeader.biBitCount = 32;
    buffer->info.bmiHeader.biCompression = BI_RGB;
    buffer->memory = VirtualAlloc(0, (buffer->width * buffer->height) * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

// Oyun alani Engine_ViewRect dikdortgenine (oran korunur, "upscale integer" tam sayi kat); kenarlar siyah (22.4a).
static void Win32DisplayBufferInWindow(HDC dc, int win_w, int win_h, Win32OffscreenBuffer* buffer) {
    int view[4];
    Engine_ViewRect(win_w, win_h, buffer->width, buffer->height, view);
    if (view[0] > 0) {
        PatBlt(dc, 0, 0, view[0], win_h, BLACKNESS);
        PatBlt(dc, view[0] + view[2], 0, win_w - view[0] - view[2], win_h, BLACKNESS);
    }
    if (view[1] > 0) {
        PatBlt(dc, 0, 0, win_w, view[1], BLACKNESS);
        PatBlt(dc, 0, view[1] + view[3], win_w, win_h - view[1] - view[3], BLACKNESS);
    }
    StretchDIBits(dc, view[0], view[1], view[2], view[3], 0, 0, buffer->width, buffer->height, buffer->memory, &buffer->info,
                  DIB_RGB_COLORS, SRCCOPY);
}

// Oyun tuslari (MagKey) ve gelistirme tuslari ayri: F2-F10 ikisini birden doldurur.
static ButtonState* Win32Key(u32 key) {
    int k = -1;
    if (key >= 'A' && key <= 'Z') {
        static const int map[26] = {KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M,
                                    KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z};
        k = map[key - 'A'];
    } else if (key >= '0' && key <= '9') {
        static const int map[10] = {KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9};
        k = map[key - '0'];
    } else if (key >= VK_F1 && key <= VK_F12)
        k = KEY_F1 + (int)(key - VK_F1);
    else
        switch (key) {
        case VK_UP: k = KEY_UP; break;
        case VK_DOWN: k = KEY_DOWN; break;
        case VK_LEFT: k = KEY_LEFT; break;
        case VK_RIGHT: k = KEY_RIGHT; break;
        case VK_SHIFT: k = KEY_SHIFT; break;
        case VK_CONTROL: k = KEY_CTRL; break;
        case VK_MENU: k = KEY_ALT; break;
        case VK_BACK: k = KEY_BACKSPACE; break;
        case VK_TAB: k = KEY_TAB; break;
        case VK_RETURN: k = KEY_ENTER; break;
        case VK_SPACE: k = KEY_SPACE; break;
        case VK_ESCAPE: k = KEY_ESCAPE; break;
        default: break;
        }
    return k >= 0 ? &global_input.keys[k] : NULL;
}
static ButtonState* Win32ToolKey(u32 key) {
    switch (key) {
    case VK_F5: return &global_input.time_pause;
    case VK_F4: return &global_input.combat_view;
    case VK_F2: return &global_input.time_previous_event;
    case VK_F3: return &global_input.time_next_event;
    case VK_F10: return &global_input.time_swap;
    case VK_F6: return &global_input.time_back;
    case VK_F7: return &global_input.time_next;
    case VK_F8: return &global_input.time_branch;
    case VK_F9: return &global_input.time_reset;
    default: return NULL;
    }
}

static bool Win32EscapeUsed(void) {
#if defined(MAG_EXAMPLE_STORY)
    return false;
#else
    return Engine_EscapeUsed();
#endif
}
// Alt+Enter: kenarliksiz tam ekran ve geri (pencere yeri saklanir). MAG_START_FULLSCREEN ile tam ekranda baslar.
static void Win32ToggleFullscreen(HWND window) {
    static WINDOWPLACEMENT previous = {sizeof(WINDOWPLACEMENT)};
    DWORD style = (DWORD)GetWindowLongA(window, GWL_STYLE);
    if (style & WS_OVERLAPPEDWINDOW) {
        MONITORINFO monitor = {sizeof(monitor)};
        if (GetWindowPlacement(window, &previous) &&
            GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor)) {
            SetWindowLongA(window, GWL_STYLE, (LONG)(style & ~WS_OVERLAPPEDWINDOW));
            SetWindowPos(window, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top,
                         monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
#if !defined(MAG_EXAMPLE_STORY)
        Engine_SetFullscreen(true);
#endif
    } else {
#if !defined(MAG_EXAMPLE_STORY)
        Engine_SetFullscreen(false);
#endif
        SetWindowLongA(window, GWL_STYLE, (LONG)(style | WS_OVERLAPPEDWINDOW));
        SetWindowPlacement(window, &previous);
        SetWindowPos(window, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

static void Win32UpdatePointer(HWND window, int x, int y) {
    RECT client;
    GetClientRect(window, &client);
    Engine_MapPointer(&global_input, x, y, client.right, client.bottom, global_backbuffer.width, global_backbuffer.height);
}

LRESULT CALLBACK Win32MainWindowCallback(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
    if (message == WM_SETFOCUS) {
        global_input.focused = true;
        return 0;
    }
    if (message == WM_KILLFOCUS) {
        Engine_ReleaseInput(&global_input);
        if (GetCapture() == window) ReleaseCapture();
        return 0;
    }
    if (message == WM_KEYDOWN || message == WM_KEYUP || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) {
        bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
        bool repeat = down && (l_param & ((LPARAM)1 << 30)) != 0;
        if (global_input.focused && !repeat) {
            // Iki Shift birlikte basiliyken birini birakmak kosmayi kesmemeli.
            if (w_param == VK_SHIFT) down = (GetKeyState(VK_LSHIFT) & 0x8000) != 0 || (GetKeyState(VK_RSHIFT) & 0x8000) != 0;
            Engine_SetButton(Win32Key((u32)w_param), down);
            Engine_SetButton(Win32ToolKey((u32)w_param), down);
#if !defined(MAG_NO_ESCAPE_QUIT)
            if (w_param == VK_ESCAPE && down && !Win32EscapeUsed()) global_running = false; // duraklatma ekrani varsa Esc oyunun
#endif
            if (w_param == VK_RETURN && down && (message == WM_SYSKEYDOWN || (GetKeyState(VK_MENU) & 0x8000)))
                Win32ToggleFullscreen(window);
        }
        if (message == WM_SYSKEYDOWN && w_param == VK_RETURN) return 0; // Alt+Enter: tam ekran (Windows'un bip sesi yok)
        if (message == WM_KEYDOWN || message == WM_KEYUP) return 0;
        // Alt+F4 gibi sistem kisayollarini Windows'a birak.
    }
    if (message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN || message == WM_LBUTTONUP) {
        Win32UpdatePointer(window, (short)LOWORD(l_param), (short)HIWORD(l_param));
        if (message == WM_LBUTTONDOWN && global_input.focused) {
            Engine_SetMouseLeft(&global_input, true);
            SetCapture(window);
        }
        if (message == WM_LBUTTONUP) {
            Engine_SetMouseLeft(&global_input, false);
            if (GetCapture() == window) ReleaseCapture();
        }
        return 0;
    }
    if ((message == WM_RBUTTONDOWN || message == WM_RBUTTONUP) && global_input.focused) {
        Engine_SetButton(&global_input.keys[KEY_MOUSE_RIGHT], message == WM_RBUTTONDOWN);
        return 0;
    }
#if !defined(MAG_EXAMPLE_STORY)
    if (message == WM_SETCURSOR && LOWORD(l_param) == HTCLIENT && Engine_CursorHidden()) {
        SetCursor(NULL); // oyunun kendi imleci var (ayar cursor, cursor_ui)
        return TRUE;
    }
#endif
    if (message == WM_CAPTURECHANGED && global_input.mouse_left.is_down) {
        Engine_SetMouseLeft(&global_input, false);
        global_input.mouse_left.pressed = false;
        global_input.mouse_press_inside = false;
    }
    if (message == WM_CLOSE || message == WM_DESTROY) {
        global_running = false;
        return 0;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
#if !defined(MAG_EXAMPLE_STORY)
        if (global_gpu && MagGpuActive()) {
            (void)MagGpuPresent();
            EndPaint(window, &paint);
            return 0;
        } // son liste yeniden sunulur
#endif
        RECT rect;
        GetClientRect(window, &rect);
        Win32DisplayBufferInWindow(dc, rect.right - rect.left, rect.bottom - rect.top, &global_backbuffer);
        EndPaint(window, &paint);
        return 0;
    }
    return DefWindowProcA(window, message, w_param, l_param);
}

#if !defined(MAG_EXAMPLE_STORY)
#include "win32_crash.c"
#ifndef MAG_WINDOW_TITLE
#define MAG_WINDOW_TITLE "Mag Engine V2"
#endif
static void Win32CrashMessage(const wchar_t* report) {
    wchar_t text[1400];
    bool turkish = Engine_RecoveryTurkish();
    swprintf_s(text, 1400,
               turkish ? L"Oyun beklenmedik şekilde durdu.\n\nYeniden açtığında kaldığın yerden devam edebilirsin.%ls%ls"
                       : L"The game stopped unexpectedly.\n\nWhen you start it again you can continue where you left off.%ls%ls",
               report[0] ? (turkish ? L"\n\nHata raporu:\n" : L"\n\nError report:\n") : L"", report);
    MessageBoxW(NULL, text, turkish ? L"Oyun durdu" : L"Game stopped", MB_OK | MB_ICONERROR | MB_SETFOREGROUND | MB_TASKMODAL);
}
// Cokme raporu ve gecen oturumdan devam sorusu. Denemede (--smoke) soru ve kutu yok.
static void Win32RecoveryBegin(HWND window, bool quiet) {
    wchar_t folder[900];
    if (!MagRecoveryFolder(folder, 900)) return;
    MagCrashInstall(folder, Engine_CrashDetails, Engine_CrashFiles, quiet ? NULL : Win32CrashMessage);
    if (quiet) return;
    const char* when = Engine_RecoveryBegin(folder);
    if (!when) return;
    wchar_t text[400];
    bool turkish = Engine_RecoveryTurkish();
    swprintf_s(text, 400,
               turkish ? L"Oyun geçen sefer düzgün kapanmadı.\n\n%hs anındaki ilerlemenden devam etmek ister misin?"
                       : L"The game did not close properly last time.\n\nContinue from your progress at %hs?",
               when);
    Engine_RecoveryAnswer(
        MessageBoxW(window, text, turkish ? L"Kaldığın yerden devam" : L"Continue", MB_YESNO | MB_ICONQUESTION) == IDYES);
}
void MagTimeControls(bool on); // time_tools.c: gelistirici zaman seridi ve kisayollari
#endif
int CALLBACK WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_code) {
    (void)prev_instance, (void)show_code;
    WNDCLASSA window_class = {0};
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = Win32MainWindowCallback;
    window_class.hInstance = instance;
    window_class.lpszClassName = "MagEngineClass";

    if (!RegisterClassA(&window_class)) return 0;

#if defined(MAG_PLAYER)
    { // --project "KLASOR": baska klasordeki proje (editorun ayri pencerede oynatmasi)
        const wchar_t* at = wcsstr(GetCommandLineW(), L"--project ");
        if (at) {
            wchar_t folder[800];
            const wchar_t* start = at + 10;
            while (*start == L' ') ++start;
            const wchar_t close = *start == L'"' ? L'"' : L' '; // bosluksuz yol tirnaksiz da olur
            if (close == L'"') ++start;
            const wchar_t* end = wcschr(start, close);
            const size_t n = end ? (size_t)(end - start) : close == L' ' ? wcslen(start) : 0;
            if (n && n < 700) {
                wmemcpy(folder, start, n);
                folder[n] = 0;
                (void)MagHomeSet(folder);
            }
        }
    }
#endif
    // Oyunun ic cozunurlugu: projenin ayari (resolution 960x540) ya da 1280x720. Pencere bunun tam katinda acilir:
    // calisma alanina sigan en buyuk kat (960x540, 1080p ekranda pencerede 1 kat, tam ekranda Alt+Enter 2 kat).
    int game_w = 1280, game_h = 720, zoom = 1;
#if !defined(MAG_EXAMPLE_STORY)
    if (Engine_ProjectResolution(&game_w, &game_h)) {
        RECT work, frame = {0, 0, 0, 0};
        AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, FALSE);
        if (SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0))
            while ((zoom + 1) * game_w <= work.right - work.left - (frame.right - frame.left) &&
                   (zoom + 1) * game_h <= work.bottom - work.top - (frame.bottom - frame.top))
                ++zoom;
    }
#endif
    Win32ResizeDIBSection(&global_backbuffer, game_w, game_h);
    if (!global_backbuffer.memory) {
        MessageBoxA(NULL, "Goruntu bellegi ayrilamadi.", "MAG", MB_OK | MB_ICONERROR);
        return 1;
    }
#ifndef MAG_WINDOW_TITLE
#define MAG_WINDOW_TITLE "Mag Engine V2" // hikaye ornegi: yukaridaki tanim o yapida yok
#endif
    // Cizim alani tam oyunun katinda olsun (dis olcu degil): pencerede kucultme olursa ince yazilar titrek gorunuyordu.
    RECT outer = {0, 0, game_w * zoom, game_h * zoom};
    AdjustWindowRect(&outer, WS_OVERLAPPEDWINDOW, FALSE);
    HWND window =
        CreateWindowExA(0, window_class.lpszClassName, MAG_WINDOW_TITLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT,
                        CW_USEDEFAULT, outer.right - outer.left, outer.bottom - outer.top, 0, 0, instance, 0);

    if (!window) return 0;
#if defined(MAG_START_FULLSCREEN)
    Win32ToggleFullscreen(window);
#endif

#if !defined(MAG_EXAMPLE_STORY) && !defined(NDEBUG)
    Engine_ErrorOverlay(true); // Debug derlemede hatalar ekranda gorunur
#endif
#if !defined(MAG_EXAMPLE_STORY) && defined(NDEBUG)
    { // Surum: zaman seridi ve F5-F10/R kisayollari gizli (MAG_DEV=1 acar); kayit surer.
        char dev[8] = "";
        GetEnvironmentVariableA("MAG_DEV", dev, sizeof(dev));
        MagTimeControls(dev[0] == '1');
    }
#endif
#if !defined(MAG_EXAMPLE_STORY)
    {
        char renderer[32] = "";
        GetEnvironmentVariableA("MAG_RENDERER", renderer, sizeof(renderer));
        bool software = (cmd_line && strstr(cmd_line, "--software")) || !_stricmp(renderer, "software");
        global_gpu = !software && MagGpuInit(window, global_backbuffer.width, global_backbuffer.height, false);
    }
#endif
    LARGE_INTEGER freq, last_counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last_counter);
#if !defined(MAG_EXAMPLE_STORY)
    Engine_PlaytestBegin(); // 23.3b: ayar 'playtest true' ise oyuncu test kaydi (yalniz bu pencerede)
    // 23.3c: "--smoke N" N kare oynar, kapanir; hata kanali bossa 0 (CI'da kaynak klasoru olmadan paket denemesi).
    int smoke = 0, smoke_frames = 0;
    const char* smoke_text = cmd_line ? strstr(cmd_line, "--smoke ") : NULL;
    if (smoke_text) smoke = atoi(smoke_text + 8);
    if (smoke <= 0) Engine_ProfileBegin(NULL); // butun kayitlarda ortak bayrak ve sayaclar (tale.c)
    Win32RecoveryBegin(window, smoke > 0);
    QueryPerformanceCounter(&last_counter); // soru ekrandayken gecen sure oyuna sayilmaz
#endif

    while (global_running) {
        Engine_BeginInputFrame(&global_input);

        MSG message;
        if (Engine_QuitRequested()) global_running = false;
        while (PeekMessageA(&message, 0, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) global_running = false;
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }

        GameOffscreenBuffer engine_buffer = {global_backbuffer.memory, global_backbuffer.width, global_backbuffer.height,
                                             global_backbuffer.pitch};

        LARGE_INTEGER end_counter;
        QueryPerformanceCounter(&end_counter);
        f32 delta_time = (f32)(end_counter.QuadPart - last_counter.QuadPart) / (f32)freq.QuadPart;
        last_counter = end_counter;

        if (!global_running) break;
#if !defined(MAG_EXAMPLE_STORY)
        if (smoke > 0) global_input.focused = true; // deneme: odak beklenmez
#endif
        if (!global_input.focused || IsIconic(window)) {
            // Arka planda can kaybi yok; geri donuste buyuk sure biriktirme.
#if !defined(MAG_EXAMPLE_STORY)
            Engine_PresentAudio(false);
#endif
            Sleep(10);
            continue;
        }
        POINT cursor;
        if (GetCursorPos(&cursor) && ScreenToClient(window, &cursor)) Win32UpdatePointer(window, cursor.x, cursor.y);
#if !defined(MAG_EXAMPLE_STORY)
        if (smoke <= 0) { // oyun kolu: tuslar motorun eslemesinden (gamepad.c)
            const EnginePad pad = Win32PadRead();
            Engine_PadInput(&global_input, &pad, delta_time);
            Win32PadRumble(Engine_PadRumble());
        }
#endif

#if defined(MAG_EXAMPLE_STORY)
        GameUpdateAndRender(&engine_buffer, &global_input, delta_time);
#else
        mag_frame_gpu = global_gpu && MagGpuActive(); // kare listesi GPU'ya kalir
        Engine_TimeFrame(&engine_buffer, &global_input, delta_time);
        Engine_PlaytestFrame();
        Engine_ProfileFrame();
        const int full = Engine_Fullscreen(); // ayarlar ekranindaki secenek (OPTION.fullscreen)
        if (full >= 0 && smoke <= 0 && (full == 0) != ((GetWindowLongA(window, GWL_STYLE) & WS_OVERLAPPEDWINDOW) != 0))
            Win32ToggleFullscreen(window);
        Engine_RecoveryFrame();
        if (smoke <= 0) Engine_AutosaveFrame();
        if (smoke > 0 && ++smoke_frames >= smoke) {
            global_running = false;
            global_smoke_failed = Engine_RealError()[0] != 0 || Engine_Tick() == 0;
        }
        Engine_PresentAudio(true);
        if (mag_frame_gpu) {
            mag_frame_gpu = false;
            if (MagGpuPresent()) continue;
            MagFrameRaster(&engine_buffer);
            global_gpu = false; // GPU geri gelmedi: ayni liste yazilimla, bundan sonra yazilim
        }
#endif

        HDC dc = GetDC(window);
        RECT rect;
        GetClientRect(window, &rect);
        Win32DisplayBufferInWindow(dc, rect.right - rect.left, rect.bottom - rect.top, &global_backbuffer);
        ReleaseDC(window, dc);
    }
#if !defined(MAG_EXAMPLE_STORY)
    Engine_PlaytestEnd();
    Engine_ProfileEnd();
    Engine_RecoveryEnd();
    Engine_StoreUserSettings();
    MagGpuShutdown();
    if (global_smoke_failed) {
        char text[300];
        snprintf(text, sizeof(text), "MAG SMOKE FAILED: %s\n", Engine_RealError());
        OutputDebugStringA(text);
        FILE* f = NULL; // CI okur: exe'nin yaninda smoke.txt
        if (!fopen_s(&f, "smoke.txt", "wb") && f) fputs(text, f), fclose(f);
        return 1;
    }
#endif
    return 0;
}
