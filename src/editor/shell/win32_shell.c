// Yeni editor kabugunun pencere baglantisi (Asama 25.1a).
//
// Kabuk, ana editor penceresinin butun istemci alanini kaplayan bir cocuk penceredir. Gorunurken klasik denetimler gizlenir;
// "Klasik gorunum" kabugu gizleyip klasik denetimleri eski gorunurlukleriyle geri getirir, klasik ust seritteki "Roller"
// dugmesi kabuga doner. Kabugun istekleri (proje ac, varlik ac, klasik gorunum) WM_APP ile ertelenir: diyaloglar boyama
// sirasinda acilmaz.

#include <mmsystem.h>
#pragma comment(lib, "winmm.lib") // PlaySoundW: sesi dinle (25.4f)
enum { SH_WM_REQUEST = WM_APP + 25 }; // ED_SHELL win32_editor.c'de
// Coklu dosya secimi: tam yollar full'e, paths onlari gosterir. Donus: dosya sayisi (0: vazgecildi).
static int ShWin32PickMany(const wchar_t* title, const wchar_t* filter, wchar_t full[][1024], const wchar_t** paths) {
    static wchar_t list[32768];
    list[0] = 0;
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ed_window;
    ofn.lpstrTitle = title;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = list;
    ofn.nMaxFile = 32768;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return 0;
    int n = 0;
    const wchar_t* first = list;
    const wchar_t* next = first + wcslen(first) + 1;
    if (!*next) wcscpy_s(full[n], 1024, first), paths[n] = full[n], ++n; // tek dosya: tam yol
    for (; *next && n < ED_CI_FILES; next += wcslen(next) + 1) // klasor + adlar
        swprintf_s(full[n], 1024, L"%ls\\%ls", first, next), paths[n] = full[n], ++n;
    return n;
}

static HWND sh_window;
static GameOffscreenBuffer sh_buffer;
static ShInput sh_input;
static HWND sh_hidden[256];
static int sh_hidden_count;
static bool sh_tracking;

static f32 ShWin32Scale(void) {
    HDC dc = GetDC(sh_window ? sh_window : ed_window);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(sh_window ? sh_window : ed_window, dc);
    return (dpi > 0 ? (f32)dpi / 96.0f : 1.0f) * ShUiScale(); // kullanicinin yazi/arayuz olcegi (A- A+)
}

static bool ShWin32Buffer(GameOffscreenBuffer* b, int w, int h) {
    if (w < 64 || h < 64 || w > 7680 || h > 4320) return false;
    if (w == b->width && h == b->height) return true;
    void* data = realloc(b->memory, (size_t)w * (size_t)h * 4);
    if (!data) return false;
    *b = (GameOffscreenBuffer){data, w, h, w * 4};
    return true;
}
static void ShWin32Present(HDC dc, const GameOffscreenBuffer* b) {
    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = b->width;
    bi.bmiHeader.biHeight = -b->height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(dc, 0, 0, (DWORD)b->width, (DWORD)b->height, 0, 0, 0, (UINT)b->height, b->memory, &bi, DIB_RGB_COLORS);
}
static void ShWin32ClearInput(ShInput* in) {
    ShInput keep = {0};
    keep.mx = in->mx;
    keep.my = in->my;
    keep.inside = in->inside;
    keep.down = in->down;
    keep.rdown = in->rdown;
    keep.mdown = in->mdown;
    *in = keep;
}
// Pano (25.6a): yazi alani Windows panosunu UTF-8 olarak okur ve yazar.
static bool ShWin32ClipGet(char* out, size_t cap) {
    bool ok = false;
    if (!OpenClipboard(sh_window)) return false;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t* w = h ? (const wchar_t*)GlobalLock(h) : NULL;
    if (w) {
        ok = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)cap, NULL, NULL) > 0;
        GlobalUnlock(h);
    }
    CloseClipboard();
    return ok;
}
static void ShWin32ClipSet(const char* text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    if (n <= 0 || !OpenClipboard(sh_window)) return;
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (size_t)n * sizeof(wchar_t));
    wchar_t* w = h ? (wchar_t*)GlobalLock(h) : NULL;
    if (w) {
        MultiByteToWideChar(CP_UTF8, 0, text, -1, w, n);
        GlobalUnlock(h);
        if (!SetClipboardData(CF_UNICODETEXT, h)) GlobalFree(h);
    } else if (h)
        GlobalFree(h);
    CloseClipboard();
}
// Dosya birakma (25.4d): Explorer'dan birakilan ilk dosya ve yeri; kabuk karesi rol ekranina iletir.
static wchar_t sh_drop_path[1024];
static wchar_t sh_drop_paths[ED_CI_FILES][1024]; // 25.5g: birakilan butun dosyalar
static int sh_drop_count;
static f32 sh_drop_x, sh_drop_y;
static bool sh_drop_pending;

// Ayri onizleme penceresi (onizleme yeri "ayri pencere"; ikinci monitore tasinabilir). Kapatinca onizleme saga doner.
static HWND sh_pv_window;
static GameOffscreenBuffer sh_pv_buffer;
static ShInput sh_pv_input;
static void ShWin32PreviewPaint(void) {
    RECT r;
    GetClientRect(sh_pv_window, &r);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(sh_pv_window, &ps);
    if (ShWin32Buffer(&sh_pv_buffer, r.right, r.bottom)) {
        ShBegin(&sh_pv_buffer, &sh_pv_input, ShWin32Scale());
        ShPreviewView(ShInset((ShRect){0, 0, (f32)r.right, (f32)r.bottom}, 8));
        ShEnd();
        ShWin32Present(dc, &sh_pv_buffer);
    }
    EndPaint(sh_pv_window, &ps);
    ShWin32ClearInput(&sh_pv_input);
}
static void ShWin32Redraw(void);
static LRESULT CALLBACK ShWin32PreviewProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: ShWin32PreviewPaint(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE:
        sh.preview = SH_PREVIEW_RIGHT;
        ShSettingsSave();
        ShowWindow(window, SW_HIDE);
        ShWin32Redraw();
        return 0;
    case WM_MOUSEMOVE:
        sh_pv_input.mx = (f32)(short)LOWORD(lp);
        sh_pv_input.my = (f32)(short)HIWORD(lp);
        sh_pv_input.inside = true;
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        sh_pv_input.mx = (f32)(short)LOWORD(lp);
        sh_pv_input.my = (f32)(short)HIWORD(lp);
        sh_pv_input.pressed = sh_pv_input.down = true;
        SetCapture(window);
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP:
        sh_pv_input.released = true;
        sh_pv_input.down = false;
        if (GetCapture() == window && !sh_pv_input.rdown) ReleaseCapture();
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_RBUTTONDOWN: // oyunun sag tusu (mizrak)
        sh_pv_input.mx = (f32)(short)LOWORD(lp);
        sh_pv_input.my = (f32)(short)HIWORD(lp);
        sh_pv_input.rpressed = sh_pv_input.rdown = true;
        SetCapture(window);
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_RBUTTONUP:
        sh_pv_input.rdown = false;
        if (GetCapture() == window && !sh_pv_input.down) ReleaseCapture();
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) sh_pv.focus = false;
        if (wp == VK_F11) sh_pv_want_full = true;
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_SIZE: InvalidateRect(window, NULL, FALSE); return 0;
    default: break;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
// Tam ekran onizleme: oyun karesi tek basina, editorun bulundugu monitorde kenarliksiz pencerede; klavye
// oyunda. Olcek onizlemenin olcek kipi (Tam kat: oyunun kendisi gibi piksel net). Esc ya da F11 cikar.
static HWND sh_pv_full;
static GameOffscreenBuffer sh_pv_full_buffer;
static ShInput sh_pv_full_input;
static ULONGLONG sh_pv_full_since;
static void ShWin32FullPaint(void) {
    RECT r;
    GetClientRect(sh_pv_full, &r);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(sh_pv_full, &ps);
    if (ShWin32Buffer(&sh_pv_full_buffer, r.right, r.bottom)) {
        ShBegin(&sh_pv_full_buffer, &sh_pv_full_input, ShWin32Scale());
        ShRect all = {0, 0, (f32)r.right, (f32)r.bottom};
        ShFill(all, 0x000000);
        if (sh_pv.frame.memory) {
            f32 keep = sh_pv_shown_k;
            ShRect shown = ShPvBlitMode(all, sh_pv.scale);
            sh_pv_shown_k = keep; // paneldeki yuzde etiketi tam ekrandan etkilenmez
            sh_pv.focus = true;
            ShPvMouseTrack(shown, all); // fare oyuna (tam ekranda da)
        }
        if (GetTickCount64() - sh_pv_full_since < 2500) {
            const char* text = "Çıkmak için F11 (Esc oyunun tuşu)";
            ShRect tip = {ShDp(16), ShDp(16), ShTextWidth(SH_FONT_BODY, text, 13) + ShDp(24), ShDp(30)};
            ShFillRound(tip, 4, 0x202020);
            ShTextIn(SH_FONT_BODY, (ShRect){tip.x + ShDp(10), tip.y, tip.w - ShDp(12), tip.h}, 13, 0xE0E0E0, text, SH_ALIGN_LEFT);
        }
        ShEnd();
        ShWin32Present(dc, &sh_pv_full_buffer);
    }
    EndPaint(sh_pv_full, &ps);
    ShWin32ClearInput(&sh_pv_full_input);
}
static void ShWin32FullExit(void) {
    if (!sh_pv_full) return;
    HWND w = sh_pv_full;
    sh_pv_full = NULL;
    sh_pv_fullscreen = false;
    sh_pv.focus = false;
    sh_pv.play_game = false; // Oynat bitti: onizleme rolun kipine doner
    DestroyWindow(w);
    SetForegroundWindow(ed_window);
    if (sh_window) SetFocus(sh_window);
    ShWin32Redraw();
}
static LRESULT CALLBACK ShWin32FullProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: ShWin32FullPaint(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_KEYDOWN:
        if (wp == VK_F11) ShWin32FullExit();
        if (wp == VK_ESCAPE) sh_pv_full_since = GetTickCount64(); // Esc oyuna gider (duraklatma menusu); nasil cikilacagi yeniden yazilir
        return 0;
    case WM_SYSKEYDOWN:
        if (wp == VK_F4) ShWin32FullExit();
        return 0;
    case WM_CLOSE: ShWin32FullExit(); return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) != WA_INACTIVE) sh_pv.focus = true;
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: // tam ekranda fare oyunun (konum, sol ve sag tus)
        sh_pv_full_input.mx = (f32)(short)LOWORD(lp);
        sh_pv_full_input.my = (f32)(short)HIWORD(lp);
        sh_pv_full_input.inside = true;
        if (msg == WM_LBUTTONDOWN) sh_pv_full_input.pressed = sh_pv_full_input.down = true;
        if (msg == WM_LBUTTONUP) sh_pv_full_input.released = true, sh_pv_full_input.down = false;
        if (msg == WM_RBUTTONDOWN) sh_pv_full_input.rpressed = sh_pv_full_input.rdown = true;
        if (msg == WM_RBUTTONUP) sh_pv_full_input.rdown = false;
        if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) SetCapture(window);
        if ((msg == WM_LBUTTONUP || msg == WM_RBUTTONUP) && !sh_pv_full_input.down && !sh_pv_full_input.rdown &&
            GetCapture() == window)
            ReleaseCapture();
        InvalidateRect(window, NULL, FALSE);
        return 0;
    default: break;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
static void ShWin32FullEnter(void) {
    if (sh_pv_full || !sh_pv.running) return;
    MONITORINFO mi = {sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(ed_window, MONITOR_DEFAULTTONEAREST), &mi)) return;
    RECT m = mi.rcMonitor;
    sh_pv_full = CreateWindowExW(0, L"MagShellFull", L"MAG — Tam ekran", WS_POPUP | WS_VISIBLE, m.left, m.top, m.right - m.left,
                                 m.bottom - m.top, ed_window, NULL, GetModuleHandleW(NULL), NULL);
    if (!sh_pv_full) return;
    sh_pv_fullscreen = true;
    sh_pv.focus = true;
    sh_pv_full_since = GetTickCount64();
    SetForegroundWindow(sh_pv_full);
    SetFocus(sh_pv_full);
}
// Ayri pencere yalniz rol ekraninda ve onizleme yeri "ayri pencere" iken gorunur.
static void ShWin32PreviewSync(void) {
    sh_pv_windowed = sh.preview == SH_PREVIEW_WINDOW;
    bool want = sh_window && IsWindowVisible(sh_window) && sh.screen == SH_ROLE && sh.preview == SH_PREVIEW_WINDOW;
    if (want && !sh_pv_window) {
        f32 s = ShWin32Scale();
        sh_pv_window =
            CreateWindowExW(0, L"MagShellPreview", L"MAG — Canlı önizleme", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            (int)(720 * s), (int)(460 * s), ed_window, NULL, GetModuleHandleW(NULL), NULL);
    }
    if (!sh_pv_window) return;
    if (want && !IsWindowVisible(sh_pv_window)) ShowWindow(sh_pv_window, SW_SHOWNOACTIVATE);
    if (!want && IsWindowVisible(sh_pv_window)) ShowWindow(sh_pv_window, SW_HIDE);
}

// Kareyi ciz ve pencereye aktar; tek seferlik girdileri temizle.
// --check-speed olcumu (13 Aralik): kare cizimi, ekrana aktarma, onizleme kareleri arasi sure.
static struct {
    bool on;
    int paints, pv_frames, gaps, fast;
    double frame_ms, present_ms, frame_max, last_pv, gap_max;
} sh_speed;
static double ShWin32Seconds(void);
static bool ShWin32Inside(f32 x, f32 y);
static double sh_full_at; // son tam kare (hizli yol en cok 500 ms surer: arac cubugu, durum yazisi guncel kalsin)
static void ShWin32Paint(HDC given) {
    if (!sh_window) return;
    RECT r;
    GetClientRect(sh_window, &r);
    PAINTSTRUCT ps;
    HDC dc = given ? given : BeginPaint(sh_window, &ps);
    if (ShWin32Buffer(&sh_buffer, r.right, r.bottom)) {
        sh_input.shift = GetKeyState(VK_SHIFT) < 0;
        sh_input.ctrl = GetKeyState(VK_CONTROL) < 0;
        sh_input.alt = GetKeyState(VK_MENU) < 0;
        if (sh_drop_pending) { // birakilan dosya bu karede rol ekranina
            sh_drop_pending = false;
            const wchar_t* paths[ED_CI_FILES];
            for (int k = 0; k < sh_drop_count; ++k) paths[k] = sh_drop_paths[k];
            ShDropFiles(paths, sh_drop_count, sh_drop_x, sh_drop_y);
        }
        double t0 = sh_speed.on ? ShWin32Seconds() : 0;
        ShFrame(&sh_buffer, &sh_input, ShWin32Scale());
        (void)ShPvFastCheck(&sh_buffer);
        sh_full_at = ShWin32Seconds();
        double t1 = sh_speed.on ? ShWin32Seconds() : 0;
        ShWin32Present(dc, &sh_buffer);
        if (sh_speed.on) {
            double t2 = ShWin32Seconds();
            sh_speed.paints++;
            sh_speed.frame_ms += (t1 - t0) * 1000;
            sh_speed.present_ms += (t2 - t1) * 1000;
            if ((t1 - t0) * 1000 > sh_speed.frame_max) sh_speed.frame_max = (t1 - t0) * 1000;
        }
    }
    if (!given) EndPaint(sh_window, &ps);
    ShWin32ClearInput(&sh_input);
    if (sh.request) PostMessageW(sh_window, SH_WM_REQUEST, 0, 0);
    ShWin32PreviewSync();
}

static void ShWin32Redraw(void) {
    if (sh_window && IsWindowVisible(sh_window)) RedrawWindow(sh_window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
}

static void ShWin32Resize(void) {
    if (!sh_window) return;
    RECT r;
    GetClientRect(ed_window, &r);
    MoveWindow(sh_window, 0, 0, r.right, r.bottom, TRUE);
}

static BOOL CALLBACK ShWin32HideChild(HWND child, LPARAM unused) {
    (void)unused;
    if (child != sh_window && GetParent(child) == ed_window && IsWindowVisible(child) && sh_hidden_count < 256) {
        sh_hidden[sh_hidden_count++] = child;
        ShowWindow(child, SW_HIDE);
    }
    return TRUE;
}

// Kabugu gosterir (klasik denetimler gizlenir) ya da gizler (gizlenenler geri gelir).
static void ShWin32Show(bool show) {
    if (!sh_window) return;
    if (show && !IsWindowVisible(sh_window)) {
        if (ed.playing) SendMessageW(ed_window, WM_COMMAND, ED_PLAY, 0); // onizlemeyi durdur
        sh_hidden_count = 0;
        EnumChildWindows(ed_window, ShWin32HideChild, 0);
        ShWin32Resize();
        SetWindowPos(sh_window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetFocus(sh_window);
        ShWin32Redraw();
    } else if (!show && IsWindowVisible(sh_window)) {
        ShPvStop(); // klasik gorunumde motor klasik Oynat'indir
        ShowWindow(sh_window, SW_HIDE);
        ShWin32PreviewSync();
        for (int i = 0; i < sh_hidden_count; ++i) ShowWindow(sh_hidden[i], SW_SHOW);
        sh_hidden_count = 0;
        SetFocus(ed_canvas);
        InvalidateRect(ed_window, NULL, TRUE);
    }
}

// Klasik gorunume gec ve rolu eski karsiligina ayarla.
static void ShWin32Classic(int classic_role) {
    ShWin32Show(false);
    if (classic_role >= 0 && classic_role < 6 && classic_role != ed.role) {
        SendMessageW(ed_role, CB_SETCURSEL, (WPARAM)classic_role, 0);
        SendMessageW(ed_window, WM_COMMAND, MAKEWPARAM(ED_ROLE, CBN_SELCHANGE), (LPARAM)ed_role);
    }
}

// Acilista son projeyi acar (dosyasi duran ve okunan ilk proje); motorun demosu kendiliginden acilmaz.
// --- Cokme raporu ------------------------------------------------------------------------------------------------------
static void EdCrashDetails(FILE* out) {
    fprintf(out, "editor rol %d (%s), ekran %d\n", sh.role, sh.role >= 0 && sh.role < SH_ROLES ? sh_roles[sh.role].name : "?", sh.screen);
    fprintf(out, "proje %.120s, %d icerik, acik dosya %.200s\n", sh.project_name, ed.project.count, ed.loaded ? ed.file : "-");
    fprintf(out, "kaydedilmemis %d, son islem %.150s\n", ed.loaded && EdDirty(), ed_journal.last);
    fprintf(out, "onizleme %d, kip %d, icerik %.100s, durum %.180s\n", sh_pv.running, sh_pv.mode, sh_pv.asset, sh_pv.status);
    fprintf(out, "fare %.0f %.0f, etkin denetim %llX, odak %llX\n", shu.in.mx, shu.in.my, (unsigned long long)shu.active,
            (unsigned long long)shu.focus);
    if (sh_pv.running || ed.playing) Engine_CrashDetails(out);
}
static void EdCrashMessage(const wchar_t* report) {
    if (ed_unattended) return;
    wchar_t text[1500];
    swprintf_s(text, 1500,
               L"Editör beklenmedik şekilde durdu.\n\nKaydettiklerin yerinde. Kaydedilmemiş değişikliklerin taslağı da duruyor: yeniden "
               L"açınca kurtarmak isteyip istemediğin sorulur.\n\nHata raporu:\n%ls",
               report[0] ? report : L"(yazılamadı)");
    MessageBoxW(NULL, text, L"MAG Engine durdu", MB_OK | MB_ICONERROR | MB_SETFOREGROUND | MB_TASKMODAL);
}
static void EdCrashInstall(void) {
    wchar_t folder[900];
    if (EdCrashFolder(folder, 900)) MagCrashInstall(folder, EdCrashDetails, NULL, EdCrashMessage);
}

static void EdOpenLast(void) {
    if (!sh.loaded_settings) ShSettingsLoad();
    for (int i = 0; i < sh.recent_count; ++i) {
        wchar_t path[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, sh.recent[i], -1, path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES &&
            EdOpenProjectSafe(path))
            return;
    }
}

static void ShWin32OpenPath(const wchar_t* path) {
    if (!EdResolveDirty()) return;
    if (EdOpenProjectSafe(path)) {
        EdFit();
        EdOfferDraft();
        ShRecentAdd(ed_manifest_path);
        if (ed_demo_opened) ShToast("Motorun demosu korunur: senin kopyan açıldı (games\\demo).");
    } else { // acilamadi: nedeni ve varsa yedekleri
        char why[300];
        snprintf(why, sizeof(why), "Proje açılamadı: %.250s", ed.error[0] ? ed.error : "dosya okunamadı");
        ShToast(why);
        if (ShBackupOpen(path)) strcpy_s(shb.status, sizeof(shb.status), why);
    }
    EdRefresh();
}

static void ShWin32Request(void) {
    int request = sh.request, arg = sh.request_arg;
    sh.request = SH_REQ_NONE;
    wchar_t before[1024];
    wcscpy_s(before, 1024, ed_manifest_path);
    switch (request) {
    case SH_REQ_CLASSIC: ShWin32Classic(arg); break;
    case SH_REQ_OPEN_ASSET:
        if (arg >= 0 && arg < ed.project.count) {
            int role = sh.screen == SH_ROLE ? sh_roles[sh.role].classic : ed.role;
            ShWin32Classic(role);
            EdActivateAsset(arg);
            EdRefresh();
        }
        break;
    case SH_REQ_OPEN_PROJECT: SendMessageW(ed_window, WM_COMMAND, ED_OPEN, 0); break;
    case SH_REQ_STORYBOARD: SbOpen(); break; // 25.6d: senaristin Film seridi bolumu
    case SH_REQ_NEW_PROJECT: SendMessageW(ed_window, WM_COMMAND, ED_NEW_PROJECT, 0); break;
    case SH_REQ_IMPORT_IMAGE: { // 25.4b: seviye ekranindan gorsel (tileset)
        wchar_t path[1024];
        char name[64];
        if (sh.role == SH_ROLE_STORY) { // senarist: portreler (her dosya bir duygu)
            static wchar_t full[ED_CI_FILES][1024];
            const wchar_t* paths[ED_CI_FILES];
            const int n = ShWin32PickMany(L"Portre resimleri: her dosya bir duygu", L"PNG görsel (*.png)\0*.png\0\0", full, paths);
            for (int i = 0; i < n; ++i) (void)StDropFile(paths[i]);
            break;
        }
        if (EdPickFile(L"Görsel içeri al", path)) {
            if (sh.role == SH_ROLE_CINEMA) { // sinematik: yeni katman olur
                (void)CvDropFile(path);
                break;
            }
            EdImageName(path, name, 64);
            LvSetStatus(EdImportImage(path, name) >= 0 ? "Görsel içeri alındı: şimdi tileset kur." : ed.error);
        }
    } break;
    case SH_REQ_IMPORT_SCENE: { // 25.7b: ayni tuvaldeki katman PNG'leri
        static wchar_t full[ED_CI_FILES][1024];
        const wchar_t* paths[ED_CI_FILES];
        int n = ShWin32PickMany(L"Katmanlı sahne: aynı tuval ölçüsündeki PNG katmanlarını seç", L"PNG katmanlar (*.png)\0*.png\0\0", full, paths);
        if (n > 0) (void)LoSceneFiles(paths, n);
    } break;
    case SH_REQ_IMPORT_MAP: { // hazir harita: Tiled / LDtk
        static wchar_t full[ED_CI_FILES][1024];
        const wchar_t* paths[ED_CI_FILES];
        int n = ShWin32PickMany(L"Hazır harita: Tiled ya da LDtk", L"Tiled ya da LDtk (*.tmx;*.ldtk)\0*.tmx;*.ldtk\0\0", full, paths);
        if (n > 0) (void)LoImportMap(paths[0]);
    } break;
    case SH_REQ_REIMPORT_IMAGE: { // gorseli yerinde yenile
        wchar_t path[1024];
        const int asset = sh.request_arg;
        if (EdPickFile(L"Görselin yeni hâli (PNG)", path)) (void)ShReimportImage(asset, path);
    } break;
    case SH_REQ_EXPORT_PACKAGE: { // 25.11d: secilenler ve bagimliliklari tek dosyaya
        static wchar_t file[1024];
        wcscpy_s(file, 1024, L"paket.magpaket");
        OPENFILENAMEW ofn = {0};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = ed_window;
        ofn.lpstrTitle = L"Paketi kaydet";
        ofn.lpstrFilter = L"MAG paketi (*.magpaket)\0*.magpaket\0\0";
        ofn.lpstrDefExt = L"magpaket";
        ofn.lpstrFile = file;
        ofn.nMaxFile = 1024;
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetSaveFileNameW(&ofn)) (void)LdbExportFile(file);
    } break;
    case SH_REQ_IMPORT_PACKAGE: {
        static wchar_t full[ED_CI_FILES][1024];
        const wchar_t* paths[ED_CI_FILES];
        int n = ShWin32PickMany(L"Paket içe aktar", L"MAG paketi (*.magpaket)\0*.magpaket\0\0", full, paths);
        for (int i = 0; i < n; ++i) (void)LdbImportFile(paths[i]);
    } break;
    case SH_REQ_IMPORT_SOUND: { // 25.7e: ses rolu
        static wchar_t full[ED_CI_FILES][1024];
        const wchar_t* paths[ED_CI_FILES];
        int n = ShWin32PickMany(L"Ses içeri al: WAV ya da OGG", L"Ses (*.wav;*.ogg)\0*.wav;*.ogg\0\0", full, paths);
        for (int i = 0; i < n; ++i) (void)(sh.role == SH_ROLE_STORY ? StDropFile(paths[i]) : SoDropFile(paths[i])); // senarist: secili satirin sesi
    } break;
    case SH_REQ_IMPORT_FONT: { // UI: yazi tipi
        static wchar_t full[ED_CI_FILES][1024];
        const wchar_t* paths[ED_CI_FILES];
        int n = ShWin32PickMany(L"Yazı tipi yükle: TTF, OTF ya da resimden font (PNG)", L"Yazı tipi (*.ttf;*.otf;*.ttc;*.png)\0*.ttf;*.otf;*.ttc;*.png\0\0", full, paths);
        for (int i = 0; i < n; ++i) UiFontImported(paths[i]);
    } break;
    case SH_REQ_PLAY_SOUND: { // 25.4f: sesi bellekte WAV'a cevirip Windows'un caleriyla cal; bos ad durdurur (25.7e)
        static u8* wav;
        size_t bytes;
        PlaySoundW(NULL, NULL, 0);
        free(wav);
        wav = NULL;
        if (!sh_sound[0]) break;
        if (EdSoundWav(sh_sound, &wav, &bytes))
            PlaySoundW((LPCWSTR)wav, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
        else
            LvSetStatus(ed.error);
    } break;
    case SH_REQ_IMPORT_CHARACTER: { // 25.5a: animator sihirbazi
        wchar_t path[1024];
        if (arg == 4) { // 25.5g: Karakter ekle - birden cok dosya secilebilir (kare dizisi, parcalar)
            static wchar_t full[ED_CI_FILES][1024];
            const wchar_t* paths[ED_CI_FILES];
            int n = ShWin32PickMany(L"Animasyon ekle: PNG (tek duruş, sayfa, kareler), Aseprite ya da 3B manken (.glb)",
                                    L"Animasyon (*.png;*.aseprite;*.ase;*.glb)\0*.png;*.aseprite;*.ase;*.glb\0\0", full, paths);
            const wchar_t* ext = n > 0 ? wcsrchr(paths[0], L'.') : NULL;
            bool all_ase = n >= 2;
            for (int i = 0; i < n; ++i) all_ase = all_ase && AnAsepritePath(paths[i]);
            if (n == 1 && ext && (!_wcsicmp(ext, L".glb") || !_wcsicmp(ext, L".aseprite") || !_wcsicmp(ext, L".ase"))) {
                if (AnDropFile(paths[0], 0, 0) && AnIsCharacter(an.anim)) sh.selected_asset = an.anim; // 27.5d: dogrudan ice al
            } else if (all_ase) { // birden cok Aseprite dosyasi tek karakter
                if (AnImportAsepriteMany(paths, n, -1) >= 0 && AnIsCharacter(an.anim)) sh.selected_asset = an.anim;
            } else if (n > 0)
                (void)AnCharFiles(paths, n);
        } else if (arg == 5) { // secili animasyona Aseprite dosyasi ekle (kaynaklarina eklenir, yeniden alinir)
            static wchar_t full[ED_CI_FILES][1024]; // secici en cok ED_CI_FILES yazar
            const wchar_t* paths[ED_CI_FILES];
            int n = ShWin32PickMany(L"Animasyona Aseprite dosyası ekle", L"Aseprite (*.aseprite;*.ase)\0*.aseprite;*.ase\0\0", full, paths);
            if (n > 0) (void)AnImportAsepriteMany(paths, n, an.anim);
        } else if (arg == 6) { // 28.4: gosterilen kareye disaridan cizim
            if (EdPickFile(L"Karenin çizimi (PNG)", path)) AnFramePngFile(path);
        } else if (arg == 7) { // kareyi disarida boyamak icin kaydet
            static wchar_t file[1024];
            wcscpy_s(file, 1024, L"kare.png");
            OPENFILENAMEW ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = ed_window;
            ofn.lpstrTitle = L"Kareyi PNG olarak kaydet";
            ofn.lpstrFilter = L"PNG (*.png)\0*.png\0\0";
            ofn.lpstrDefExt = L"png";
            ofn.lpstrFile = file;
            ofn.nMaxFile = 1024;
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (GetSaveFileNameW(&ofn)) AnFrameSaveFile(file);
        } else if (arg == 8 || arg == 9) { // katman pozlama: Aseprite ya da PNG'ler
            static wchar_t full[ED_CI_FILES][1024];
            const wchar_t* paths[ED_CI_FILES];
            int n = arg == 8 ? ShWin32PickMany(L"Katmanlı Aseprite dosyası", L"Aseprite (*.aseprite;*.ase)\0*.aseprite;*.ase\0\0", full, paths)
                             : ShWin32PickMany(L"Katman yapılacak PNG'ler", L"PNG (*.png)\0*.png\0\0", full, paths);
            if (n > 0) (void)AnLayerFiles(paths, n);
        } else if (EdPickFile(L"Karakterin resmi (PNG)", path))
            (void)AnSimpleImport(path);
    } break;
    case SH_REQ_FOLDER: ShellExecuteW(ed_window, L"open", sh_folder, NULL, NULL, SW_SHOWNORMAL); break;
    case SH_REQ_RECENT:
        if (arg >= 0 && arg < sh.recent_count) {
            wchar_t path[1024];
            if (MultiByteToWideChar(CP_UTF8, 0, sh.recent[arg], -1, path, 1024)) ShWin32OpenPath(path);
        }
        break;
    default: break;
    }
    if (wcscmp(before, ed_manifest_path) && ed_manifest_path[0]) ShRecentAdd(ed_manifest_path);
    ShWin32Redraw();
}

static LRESULT CALLBACK ShWin32Proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: ShWin32Paint(NULL); return 0;
    case WM_ERASEBKGND: return 1;
    case SH_WM_REQUEST: ShWin32Request(); return 0;
    case WM_MOUSEMOVE:
        sh_input.mx = (f32)(short)LOWORD(lp);
        sh_input.my = (f32)(short)HIWORD(lp);
        sh_input.inside = true;
        if (!sh_tracking) {
            TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, window, 0};
            sh_tracking = TrackMouseEvent(&t) != 0;
        }
        // Oyun oynanirken (onizleme odakta, fare karenin icinde) editoru cizmeye gerek yok: fare oyuna zamanlayicida gider.
        if (!(sh_pv_fast.ok && sh_pv.focus && ShWin32Inside(sh_input.mx, sh_input.my)))
            InvalidateRect(window, NULL, FALSE); // hareketler birlesir: her ileti tam kare cizmesin (onizleme takiliyordu)
        return 0;
    case WM_MOUSELEAVE:
        sh_tracking = false;
        sh_input.inside = false;
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        sh_input.mx = (f32)(short)LOWORD(lp);
        sh_input.my = (f32)(short)HIWORD(lp);
        sh_input.inside = true;
        sh_input.pressed = sh_input.down = true;
        sh_input.double_click = msg == WM_LBUTTONDBLCLK;
        SetCapture(window);
        SetFocus(window);
        ShWin32Redraw();
        return 0;
    case WM_LBUTTONUP:
        sh_input.mx = (f32)(short)LOWORD(lp);
        sh_input.my = (f32)(short)HIWORD(lp);
        sh_input.released = true;
        sh_input.down = false;
        if (GetCapture() == window) ReleaseCapture();
        ShWin32Redraw();
        return 0;
    case WM_RBUTTONDOWN:
        sh_input.mx = (f32)(short)LOWORD(lp);
        sh_input.my = (f32)(short)HIWORD(lp);
        sh_input.rpressed = sh_input.rdown = true;
        SetCapture(window);
        ShWin32Redraw();
        return 0;
    case WM_RBUTTONUP:
        sh_input.rdown = false;
        if (GetCapture() == window && !sh_input.down) ReleaseCapture();
        ShWin32Redraw();
        return 0;
    case WM_MBUTTONDOWN:
        sh_input.mx = (f32)(short)LOWORD(lp);
        sh_input.my = (f32)(short)HIWORD(lp);
        sh_input.mpressed = sh_input.mdown = true;
        SetCapture(window);
        ShWin32Redraw();
        return 0;
    case WM_MBUTTONUP:
        sh_input.mdown = false;
        if (GetCapture() == window && !sh_input.down && !sh_input.rdown) ReleaseCapture();
        ShWin32Redraw();
        return 0;
    case WM_MOUSEWHEEL:
        sh_input.wheel = (f32)GET_WHEEL_DELTA_WPARAM(wp) / 120.0f;
        ShWin32Redraw();
        return 0;
    case WM_KILLFOCUS: // baska pencereye gecis (Alt+Tab, kapanis): yazilan alan kaydedilir
        if (sh.screen == SH_ROLE) ShFieldsFlush(&sh_buffer, ShWin32Scale()), ShWin32Redraw();
        break;
    case WM_CHAR:
        if (sh_pv.focus) return 0; // klavye onizlemedeki oyunda
        if (wp == 32 && (GetKeyState(VK_CONTROL) & 0x8000)) return 0; // Ctrl+Bosluk bosluk yazmaz
        if (wp >= 32 && sh_input.char_count < 32) sh_input.chars[sh_input.char_count++] = (u32)wp;
        ShWin32Redraw();
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_F11 && sh.screen == SH_ROLE) { // onizleme tam ekran (Esc ya da F11 cikar)
            sh_pv_want_full = true;
            return 0;
        }
        if (wp == VK_F5 && sh.screen == SH_ROLE) { // oyunu bastan / bu odadan oyna
            if (GetKeyState(VK_SHIFT) < 0) sh_input.play_room = true;
            else sh_input.play = true;
            ShWin32Redraw();
            return 0;
        }
        if (sh_pv.focus) { // oyun klavyesi: Esc onizlemeden cikar, Shift+Esc oyuna gider (basili tusun tekrari kare cizmez)
            if (wp == VK_ESCAPE && GetKeyState(VK_SHIFT) >= 0) sh_pv.focus = false, ShWin32Redraw();
            return 0;
        }
        if (wp == VK_F1) {
            sh_input.help = true;
            ShWin32Redraw();
            return 0;
        }
        if (wp == 'P' && (GetKeyState(VK_CONTROL) & 0x8000))
            sh_input.ctrl_p = true;
        else if (wp == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000))
            sh_input.complete = true;
        else if ((wp == 'C' || wp == 'V' || wp == 'D' || wp == 'X' || wp == 'A' || wp == 'F' || wp == 'S' || wp == 'G') &&
                 (GetKeyState(VK_CONTROL) & 0x8000)) {
            if (wp == 'C') sh_input.copy = true;
            if (wp == 'V') sh_input.paste = true;
            if (wp == 'D') sh_input.duplicate = true;
            if (wp == 'X') sh_input.cut = true; // 25.6a: yazi alani
            if (wp == 'A') sh_input.select_all = true;
            if (wp == 'F') sh_input.find = true;
            if (wp == 'S') sh_input.save = true; // 25.8: kod ekrani
            if (wp == 'G') sh_input.group = true; // 28.4: UI ogelerini grupla (Shift: coz)
        } else if (wp == VK_LEFT)
            sh_input.left = true;
        else if (wp == VK_RIGHT)
            sh_input.right = true;
        else if (wp == VK_HOME)
            sh_input.home = true;
        else if (wp == VK_END)
            sh_input.end = true;
        else if (wp == VK_DELETE)
            sh_input.del = true;
        else if (wp == VK_F2)
            sh_input.f2 = true;
        else if ((wp == 'Z' || wp == 'Y') && (GetKeyState(VK_CONTROL) & 0x8000)) {
            if (wp == 'Z')
                sh_input.undo = true;
            else
                sh_input.redo = true;
        } else if (wp == VK_RETURN)
            sh_input.enter = true;
        else if (wp == VK_ESCAPE)
            sh_input.escape = true;
        else if (wp == VK_BACK)
            sh_input.backspace = true;
        else if (wp == VK_UP)
            sh_input.up = true;
        else if (wp == VK_DOWN)
            sh_input.down_key = true;
        else if (wp == VK_TAB)
            sh_input.tab = true;
        else
            break;
        ShWin32Redraw();
        return 0;
    case WM_SETCURSOR: SetCursor(LoadCursorW(NULL, MAKEINTRESOURCEW(32512))); return TRUE;
    case WM_DROPFILES: { // Explorer'dan dosya: ilk dosya birakildigi yere
        HDROP drop = (HDROP)wp;
        POINT at = {0, 0};
        DragQueryPoint(drop, &at);
        UINT count = DragQueryFileW(drop, 0xFFFFFFFF, NULL, 0); // 25.5g: hepsi (kare dizisi, parcalar)
        sh_drop_count = 0;
        for (UINT k = 0; k < count && sh_drop_count < ED_CI_FILES; ++k)
            if (DragQueryFileW(drop, k, sh_drop_paths[sh_drop_count], 1024)) ++sh_drop_count;
        if (sh_drop_count) {
            wcscpy_s(sh_drop_path, 1024, sh_drop_paths[0]);
            sh_drop_x = (f32)at.x;
            sh_drop_y = (f32)at.y;
            sh_drop_pending = true;
        }
        DragFinish(drop);
        SetForegroundWindow(ed_window);
        ShWin32Redraw();
        return 0;
    }
    default: break;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

static void ShWin32Init(HINSTANCE instance) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = ShWin32Proc;
    wc.lpszClassName = L"MagShell";
    wc.style = CS_DBLCLKS;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    if (!RegisterClassW(&wc)) return;
    sh_window = CreateWindowExW(WS_EX_ACCEPTFILES, L"MagShell", L"", WS_CHILD | WS_CLIPSIBLINGS | WS_TABSTOP, 0, 0, 100, 100,
                                ed_window, NULL, instance, NULL);
    sh_clip_get = ShWin32ClipGet; // yazi alani Windows panosunu kullanir (25.6a)
    sh_clip_set = ShWin32ClipSet;
    WNDCLASSW pc = {0};
    pc.hInstance = instance;
    pc.lpfnWndProc = ShWin32PreviewProc;
    pc.lpszClassName = L"MagShellPreview";
    pc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    RegisterClassW(&pc);
    WNDCLASSW fc = {0};
    fc.hInstance = instance;
    fc.lpfnWndProc = ShWin32FullProc;
    fc.lpszClassName = L"MagShellFull";
    fc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    RegisterClassW(&fc);
}

static bool ShWin32Inside(f32 x, f32 y) {
    return x >= sh_pv_seen.x && y >= sh_pv_seen.y && x < sh_pv_seen.x + sh_pv_seen.w && y < sh_pv_seen.y + sh_pv_seen.h;
}
// Hizli yol: yeni oyun karesi yalniz onizleme alanina (son tam karenin ustune) cizilir ve yalniz o alan ekrana aktarilir.
static bool ShWin32FastPreview(void) {
    if (!sh_pv_fast.ok || sh.preview != SH_PREVIEW_RIGHT || sh_pv_full || !sh_buffer.memory || sh_pv_fast.target != &sh_buffer ||
        ShWin32Seconds() - sh_full_at > 0.5 || GetUpdateRect(sh_window, NULL, FALSE))
        return false;
    GameOffscreenBuffer* keep = shu.target;
    shu.target = &sh_buffer;
    ShRect shown = ShPvBlitModeEx(sh_pv_fast.area, sh_pv.scale, &sh_pv_view);
    shu.target = keep;
    if (fabsf(shown.x - sh_pv_screen.x) > 0.5f || fabsf(shown.w - sh_pv_screen.w) > 0.5f) return sh_pv_fast.ok = false; // yerlesim degisti
    if (sh_pv.focus) { // odak cercevesi (ShOutline gibi, 1 piksel)
        int x0 = (int)sh_pv_seen.x, y0 = (int)sh_pv_seen.y, x1 = (int)(sh_pv_seen.x + sh_pv_seen.w) - 1, y1 = (int)(sh_pv_seen.y + sh_pv_seen.h) - 1;
        u32 c = shu.theme.accent;
        for (int y = y0; y <= y1; ++y) {
            if (y < 0 || y >= sh_buffer.height) continue;
            u32* row = (u32*)((unsigned char*)sh_buffer.memory + (size_t)y * (size_t)sh_buffer.pitch);
            if (y == y0 || y == y1)
                for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < sh_buffer.width; ++x) row[x] = c;
            else {
                if (x0 >= 0 && x0 < sh_buffer.width) row[x0] = c;
                if (x1 >= 0 && x1 < sh_buffer.width) row[x1] = c;
            }
        }
    }
    HDC dc = GetDC(sh_window);
    if (!dc) return false;
    ShRect a = sh_pv_fast.area;
    IntersectClipRect(dc, (int)a.x, (int)a.y, (int)(a.x + a.w + 1), (int)(a.y + a.h + 1));
    ShWin32Present(dc, &sh_buffer);
    ReleaseDC(sh_window, dc);
    return true;
}
// Editor zamanlayicisi (16 ms): onizlemenin karesi. Klavye yalniz onizleme odaktayken ve pencere ondeyken oyuna gider.
// Saat yuksek cozunurluklu (GetTickCount64 16 ms adimliydi: adimlar 0/1/2 diye atlayip takiliyordu); ileti dongusu
// ayrica bir sonraki oyun adiminin zamaninda uyanir (ShWin32PaceWait).
#include "../../platform/win32_pad.c"
#include "../../platform/win32_audio.c" // onizlemede oyunun sesi (Eksikler 18)
static GameInput sh_pv_keys;
static double sh_pv_clock;
static double ShWin32Seconds(void) {
    static LARGE_INTEGER freq;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)freq.QuadPart;
}
static void ShWin32FlushFields(void) {
    if (sh_window && sh.screen == SH_ROLE) ShFieldsFlush(&sh_buffer, ShWin32Scale());
}
static void ShWin32Timer(void) {
    if (!ed_unattended) {
        if (EdBackupTick() != -2 && shb.open) ShWin32Redraw();
        if (shb.want_reopen) { // baslangic ekrani: geri getirilen proje
            wchar_t path[1100];
            shb.want_reopen = shb.open = false;
            wcscpy_s(path, 1100, shb.manifest);
            ShWin32OpenPath(path);
            if (ShProjectOpen()) sh.screen = SH_ROLE;
            ShWin32Redraw();
        }
    }
    if (!sh_window || !IsWindowVisible(sh_window) || sh.screen != SH_ROLE) {
        sh_pv_clock = 0;
        ShWin32FullExit();
        if (mag_xaudio) Engine_PresentAudio(false);
        return;
    }
    if (ShFieldsDue()) ShWin32Redraw(); // yazilan alan kaydedilecek / ipucu / Tab odagi
    if (sh_pv_want_window) { // onizleme dugmesi: ayri pencere <-> sag panel
        sh_pv_want_window = false;
        sh.preview = sh.preview == SH_PREVIEW_WINDOW ? SH_PREVIEW_RIGHT : SH_PREVIEW_WINDOW;
        ShSettingsSave();
        ShWin32PreviewSync();
        ShWin32Redraw();
    }
    if (sh_pv_want_full && !(sh_pv.wait_dll && !sh_pv.running)) { // C oyunu derlenirken istek bekler
        sh_pv_want_full = false;
        ShWin32FullEnter();
        if (!sh_pv_full) sh_pv.play_game = false;
    }
    if (sh_pv_full && !sh_pv.running) ShWin32FullExit();
    double now = ShWin32Seconds();
    double elapsed = sh_pv_clock > 0 ? now - sh_pv_clock : 0;
    sh_pv_clock = now;
    HWND front = GetForegroundWindow();
    bool keys = sh_pv.focus && (front == ed_window || (sh_pv_window && front == sh_pv_window) || (sh_pv_full && front == sh_pv_full));
    static const int letters[26] = {KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M,
                                    KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z};
    static const int digits[10] = {KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9};
    static const int vk[] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT, VK_CONTROL, VK_SPACE, VK_RETURN, VK_TAB, VK_BACK},
                     map[] = {KEY_UP,   KEY_DOWN,  KEY_LEFT,  KEY_RIGHT, KEY_SHIFT,
                              KEY_CTRL, KEY_SPACE, KEY_ENTER, KEY_TAB,   KEY_BACKSPACE};
    // Oyun kolunun tuttugu tus burada birakilmaz (Engine_PadHolds); kol ShPvTick'te islenir.
    sh_pv_pad_live = keys;
    if (keys) sh_pv_pad = Win32PadRead();
    else memset(&sh_pv_pad, 0, sizeof(sh_pv_pad));
    for (int i = 0; i < 26; ++i)
        Engine_SetButton(&sh_pv_keys.keys[letters[i]], (keys && (GetAsyncKeyState('A' + i) & 0x8000)) || Engine_PadHolds(letters[i]));
    for (int i = 0; i < 10; ++i)
        Engine_SetButton(&sh_pv_keys.keys[digits[i]], (keys && (GetAsyncKeyState('0' + i) & 0x8000)) || Engine_PadHolds(digits[i]));
    for (int i = 0; i < (int)(sizeof(vk) / sizeof(vk[0])); ++i)
        Engine_SetButton(&sh_pv_keys.keys[map[i]], (keys && (GetAsyncKeyState(vk[i]) & 0x8000)) || Engine_PadHolds(map[i]));
    // Esc: tam ekranda oyunun; panelde Shift ile (Esc onizlemeden cikar).
    Engine_SetButton(&sh_pv_keys.keys[KEY_ESCAPE],
                     Engine_PadHolds(KEY_ESCAPE) || (keys && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) &&
                                                     ((sh_pv_full && front == sh_pv_full) || (GetAsyncKeyState(VK_SHIFT) & 0x8000))));
    if (sh_pv_fast.ok && sh_pv.focus) { // hizli yolda fare buradan oyuna (tam kare cizilmiyor)
        ShInput keep = shu.in;
        shu.in = sh_input;
        ShPvMouseTrack(sh_pv_screen, sh_pv_seen);
        shu.in = keep;
    }
    bool ticked = false;
    if (ShPvTick(&sh_pv_keys, elapsed)) {
        bool elsewhere = sh_pv_full || (sh.preview == SH_PREVIEW_WINDOW && sh_pv_window && IsWindowVisible(sh_pv_window));
        if (elsewhere) { // onizleme ayri pencerede ya da tam ekranda: editor yalniz ara sira (durum, arac cubugu)
            if (ShWin32Seconds() - sh_full_at > 0.5) ShWin32Redraw();
        } else if (ShWin32FastPreview()) {
            if (sh_speed.on) sh_speed.fast++;
        } else
            ShWin32Redraw();
        if (sh_speed.on) { // onizleme karesi ekranda: araliklar
            double t = ShWin32Seconds(), gap = sh_speed.last_pv > 0 ? (t - sh_speed.last_pv) * 1000 : 0;
            sh_speed.last_pv = t;
            sh_speed.pv_frames++;
            if (gap > sh_speed.gap_max) sh_speed.gap_max = gap;
            if (gap > 25) sh_speed.gaps++;
        }
        if (sh_pv_window && IsWindowVisible(sh_pv_window)) RedrawWindow(sh_pv_window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        if (sh_pv_full) RedrawWindow(sh_pv_full, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        ticked = true;
    } else if (sh_pv_full && GetTickCount64() - sh_pv_full_since < 2700)
        InvalidateRect(sh_pv_full, NULL, FALSE); // ipucu kaybolsun (duraklatilmis onizleme)
    if (sh_pv_save) sh_pv_save = false, ShSettingsSave();
    const bool sound = ShPvSoundOn() && !ed.playing && (front == ed_window || (sh_pv_window && front == sh_pv_window) || (sh_pv_full && front == sh_pv_full));
    if (sound || mag_xaudio) Engine_PresentAudio(sound); // aygit ilk seste acilir
    // Ekranin kendi canlandirmasi (animator sahnesi, sinematik): onizleme duraklatilmis, ayri pencerede ya da hizli yoldayken
    // de akici. 13-26 Aralik arasinda animator sahnesi bu yuzden saniyede iki kez yenileniyordu.
    if (sh_live && !ed.playing && ShWin32Seconds() - sh_full_at > (sh_live > 1 ? 0.014 : ticked ? 0.030 : 0.028)) ShWin32Redraw();
}
// Ileti dongusunun beklemesi: onizleme oynarken bir sonraki 1/60 sn adiminda uyanir (yuksek cozunurluklu zamanlayici),
// boylece her adim zamaninda cizilir. Donus: zamanlayici caldi (true) ya da ileti var (false).
static HANDLE ShWin32PaceTimer(void) {
    timeBeginPeriod(1); // eski Windows'ta zamanlayici 15,6 ms adimli kalmasin
    HANDLE pace = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    return pace ? pace : CreateWaitableTimerW(NULL, FALSE, NULL);
}
static bool ShWin32PaceWait(HANDLE pace) {
    bool run = pace && sh_window && IsWindowVisible(sh_window) && sh.screen == SH_ROLE && sh_pv.running && !sh_pv.paused &&
               !ed.playing && sh_pv_clock > 0;
    static double armed; // kurulu son tarih (her iletide yeniden kurulunca fare akisinda hic calmiyordu)
    static bool ticked; // her adimdan sonra iletilere de sira gelir (kare 1/60 sn'den uzun surunce pencere donuyordu)
    bool late = false;
    if (run) {
        double deadline = sh_pv_clock + (1.0 / 60.0 - sh_pv.accumulator) * 100.0 / (double)(sh_pv.speed > 100 ? 100 : sh_pv.speed ? sh_pv.speed : 100), now = ShWin32Seconds();
        late = now >= deadline - 0.0003;
        if (late && !ticked) return armed = 0, ticked = true; // adim zamani geldi: oyun once
        ticked = false;
        if (!late && fabs(deadline - armed) > 0.0001) {
            armed = deadline;
            LARGE_INTEGER at;
            at.QuadPart = -(LONGLONG)((deadline - now) * 1e7); // goreli, 100 ns
            SetWaitableTimer(pace, &at, 0, NULL, NULL, FALSE);
        }
    } else if (pace && armed != 0) {
        armed = 0;
        CancelWaitableTimer(pace);
    }
    DWORD got = MsgWaitForMultipleObjectsEx(run && !late ? 1 : 0, &pace, late ? 0 : INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    ticked = run && !late && got == WAIT_OBJECT_0;
    return ticked;
}

// Klavye iletileri kabuga dogrudan gider (diyalog islemesi Enter/Esc/oklari yutmasin).
static bool ShWin32Route(MSG* msg) {
    if (!sh_window || msg->hwnd != sh_window || !IsWindowVisible(sh_window)) return false;
    if (msg->message < WM_KEYFIRST || msg->message > WM_KEYLAST) return false;
    TranslateMessage(msg);
    DispatchMessageW(msg);
    return true;
}

// --check-shell: kabuk acilir, rol karti tiklanir, klasik gorunume gecilir ve "Roller" ile geri donulur.
static void ShWin32Click(f32 x, f32 y) {
    LPARAM at = MAKELPARAM((int)x, (int)y);
    SendMessageW(sh_window, WM_MOUSEMOVE, 0, at);
    SendMessageW(sh_window, WM_LBUTTONDOWN, MK_LBUTTON, at);
    SendMessageW(sh_window, WM_LBUTTONUP, 0, at);
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

// Kabugun goruntusu (gozle denetim icin BMP).
static void ShWin32Shot(const wchar_t* path) {
    FILE* shot = NULL;
    if (!sh_buffer.memory || _wfopen_s(&shot, path, L"wb") || !shot) return;
    BITMAPFILEHEADER fh = {0};
    BITMAPINFOHEADER ih = {0};
    DWORD bytes = (DWORD)sh_buffer.width * (DWORD)sh_buffer.height * 4;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + bytes;
    ih.biSize = sizeof(ih);
    ih.biWidth = sh_buffer.width;
    ih.biHeight = -sh_buffer.height;
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    fwrite(&fh, sizeof(fh), 1, shot);
    fwrite(&ih, sizeof(ih), 1, shot);
    fwrite(sh_buffer.memory, 1, bytes, shot);
    fclose(shot);
}
static void ShWin32Run(int ticks) {
    for (int i = 0; i < ticks; ++i) {
        sh_pv_clock = ShWin32Seconds() - 0.017;
        ShWin32Timer();
    }
    ShWin32Redraw();
}
// --check-speed (13 Aralik): MAG_CHECK_PROJECT projesi, ekrani kaplayan pencerede gercek ileti dongusuyle her rolde 3'er
// saniye (once fare durgun, sonra onizlemenin uzerinde surekli oynuyor). Rapor build/editor-speed.txt.
static bool ShWin32SpeedProbe(void) {
    wchar_t manifest[1024];
    if (GetEnvironmentVariableW(L"MAG_CHECK_PROJECT", manifest, 1024) && !EdOpenProject(manifest)) return false;
    mag_project = ed.project;
    ShowWindow(ed_window, SW_MAXIMIZE);
    ShWin32Show(true);
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_LEVEL;
    for (int i = 0; i < 1200 && !sh_pv.running && (!sh_pv.failed || sh_pv.wait_dll); ++i) {
        ShWin32Run(1);
        Sleep(10);
    }
    FILE* out = NULL;
    if (_wfopen_s(&out, L"build/editor-speed.txt", L"wb") || !out) return false;
    RECT wr;
    GetClientRect(sh_window, &wr);
    fprintf(out, "window %ldx%ld, game frame %dx%d\n", wr.right, wr.bottom, sh_pv.frame.width, sh_pv.frame.height);
    SetTimer(ed_window, 1, 16, NULL);
    HANDLE pace = ShWin32PaceTimer();
    for (int role = 0; role < SH_ROLES + 1; ++role) // son tur: Seviye, onizleme ayri pencerede
        for (int mouse = 0; mouse < 2; ++mouse) {
            bool windowed = role == SH_ROLES;
            sh.role = windowed ? SH_ROLE_LEVEL : role;
            if (windowed != (sh.preview == SH_PREVIEW_WINDOW)) {
                sh_pv_want_window = true;
                ShWin32Run(2);
            }
            ShWin32Run(5);
            sh_pv.focus = mouse != 0;
            memset(&sh_speed, 0, sizeof(sh_speed));
            sh_speed.on = true;
            int steps0 = sh_pv.steps;
            double start = ShWin32Seconds(), next_move = start;
            int k = 0, messages = 0;
            MSG m;
            while (ShWin32Seconds() - start < 3.0) {
                if (mouse && ShWin32Seconds() >= next_move) { // oyun faresi: ~500 hareket/sn onizlemenin uzerinde
                    next_move += 0.002;
                    ++k;
                    f32 x = sh_pv_screen.x + sh_pv_screen.w * (0.5f + 0.3f * sinf((f32)k * 0.05f));
                    f32 y = sh_pv_screen.y + sh_pv_screen.h * (0.5f + 0.3f * cosf((f32)k * 0.07f));
                    PostMessageW(windowed && sh_pv_window ? sh_pv_window : sh_window, WM_MOUSEMOVE, 0, MAKELPARAM((int)x, (int)y));
                }
                if (ShWin32PaceWait(pace))
                    ShWin32Timer();
                else if (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&m);
                    DispatchMessageW(&m);
                    ++messages;
                }
            }
            sh_speed.on = false;
            double secs = ShWin32Seconds() - start;
            fprintf(out, "%-22s %s: preview %.1f fps (fast %.1f/s), steps %.1f/s, longest gap %.1f ms, gaps >25 ms %d, paints %.1f/s, frame %.2f ms (max %.2f), present %.2f ms, messages %.0f/s\n",
                    windowed ? "Seviye (ayrı pencere)" : sh_roles[role].name, mouse ? "mouse moving" : "mouse still ", sh_speed.pv_frames / secs, sh_speed.fast / secs, (sh_pv.steps - steps0) / secs,
                    sh_speed.gap_max, sh_speed.gaps, sh_speed.paints / secs, sh_speed.paints ? sh_speed.frame_ms / sh_speed.paints : 0,
                    sh_speed.frame_max, sh_speed.paints ? sh_speed.present_ms / sh_speed.paints : 0, messages / secs);
            fflush(out);
        }
    if (sh.preview == SH_PREVIEW_WINDOW) sh_pv_want_window = true, ShWin32Run(2);
    KillTimer(ed_window, 1);
    if (pace) CloseHandle(pace);
    fclose(out);
    return true;
}
// --check-roles (26 Ekim): MAG_CHECK_PROJECT ortam degiskenindeki projeyi (yoksa acik projeyi) acar; C girisinde oyun
// DLL'inin derlenip onizlemede calismasini bekler; her rolun ekranini build/editor-roles-N.bmp olarak kaydeder.
// Rapor build/editor-roles.txt: rol basina onizleme durumu ve rolun icerik sayisi (bos rol ekranini yakalamak icin).
static bool ShWin32RolesProbe(void) {
    wchar_t manifest[1024];
    if (GetEnvironmentVariableW(L"MAG_CHECK_PROJECT", manifest, 1024) && !EdOpenProject(manifest)) return false;
    mag_project = ed.project;
    ShWin32Show(true);
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_CODE;
    for (int i = 0; i < 1200 && !sh_pv.running && (!sh_pv.failed || sh_pv.wait_dll); ++i) {
        ShWin32Run(1);
        Sleep(50);
    }
    FILE* out = NULL;
    if (_wfopen_s(&out, L"build/editor-roles.txt", L"wb") || !out) return false;
    bool ok = true;
    for (int role = 0; role < SH_ROLES; ++role) {
        sh.role = role;
        sh.selected_asset = -1;
        for (int i = 0; i < ed.project.count && sh.selected_asset < 0; ++i) // rolun ilk icerigi secili
            if (ShRoleOwns(role, ed.project.entries[i].type)) sh.selected_asset = i;
        ShWin32Run(30);
        wchar_t path[64];
        swprintf_s(path, 64, L"build/editor-roles-%d.bmp", role);
        ShWin32Shot(path);
        int owned = 0;
        for (int i = 0; i < ed.project.count; ++i) owned += ShRoleOwns(role, ed.project.entries[i].type);
        fprintf(out, "%s: preview %s (%s), contents %d\n", sh_roles[role].name, sh_pv.running ? "running" : "stopped", sh_pv.status, owned);
        ok = ok && sh_pv.running;
    }
    fprintf(out, "%s\n", ok ? "PASS: every role runs the game preview" : "FAIL: preview not running in every role");
    fclose(out);
    // Gozle denetim icin ek goruntuler: seviye Nesneler/Dunya kipleri, oyun karesi (tam boy), senarist diyalog tuvali,
    // baslangic ekrani.
    sh.role = SH_ROLE_LEVEL;
    sh.selected_asset = -1;
    for (int i = 0; i < ed.project.count && sh.selected_asset < 0; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) sh.selected_asset = i;
    lv.mode = LV_MODE_OBJECTS;
    ShWin32Run(10);
    ShWin32Shot(L"build/editor-roles-level-objects.bmp");
    if (sh_pv.frame.memory) { // onizlemenin oyun karesi
        GameOffscreenBuffer keep = sh_buffer;
        sh_buffer = sh_pv.frame;
        ShWin32Shot(L"build/editor-roles-game.bmp");
        sh_buffer = keep;
    }
    lv.mode = LV_MODE_WORLD;
    ShWin32Run(10);
    ShWin32Shot(L"build/editor-roles-level-world.bmp");
    lv.mode = LV_MODE_TILES;
    sh.role = SH_ROLE_STORY;
    sh.selected_asset = -1;
    for (int i = 0; i < ed.project.count && sh.selected_asset < 0; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_DIALOGUE) sh.selected_asset = i;
    stb.section = ST_SEC_DIALOGUE;
    ShWin32Run(10);
    ShWin32Shot(L"build/editor-roles-story-dialogue.bmp");
    if (sh_pv.frame.memory) { // senaristin onizlemesi: diyalog kutusu ve portre tam boy
        GameOffscreenBuffer keep = sh_buffer;
        sh_buffer = sh_pv.frame;
        ShWin32Shot(L"build/editor-roles-story-game.bmp");
        sh_buffer = keep;
    }
    sh.screen = SH_START;
    ShWin32Run(2);
    ShWin32Shot(L"build/editor-roles-start.bmp");
    sh.screen = SH_ROLE;
    ShWin32Show(false);
    return ok;
}
// --check-preview (25.2a): seviye tasarimcisi ekraninda onizleme kendiliginden calisir; zamanlayiciyla adim atar; ayri
// pencereye tasinir ve kapatinca saga doner; klasik gorunume gecince durur.
static bool ShWin32PreviewProbe(void) {
    ShWin32Show(true);
    ShWin32Redraw();
    ShRect card = sh.r_cards[SH_ROLE_LEVEL];
    ShWin32Click(card.x + card.w * 0.5f, card.y + card.h * 0.5f);
    bool started = sh.screen == SH_ROLE && sh_pv.running;
    for (int i = 0; i < 40; ++i) {
        sh_pv_clock = ShWin32Seconds() - 0.017;
        ShWin32Timer();
    }
    bool stepping = sh_pv.running && sh_pv.steps >= 30;
    ShWin32Redraw();
    ShWin32Shot(L"build/editor-preview-shell.bmp");
    ShRect shown = sh_pv_screen;
    bool visible = shown.w > 100 && shown.h > 50;
    // 25.2b: her rolun onizlemesi kendi kipinde calisir (animator sahnesi, diyalog, ekran ...).
    int modes = 0;
    for (int role = 0; role < SH_ROLES; ++role) {
        sh.role = role;
        sh.selected_asset = -1;
        ShWin32Run(5);
        modes += sh_pv.mode == sh_roles[role].preview && (sh_pv.running || sh_pv.failed);
        if (role == SH_ROLE_ANIMATION) ShWin32Shot(L"build/editor-preview-anim.bmp");
        if (role == SH_ROLE_UI) ShWin32Shot(L"build/editor-preview-ui.bmp");
    }
    sh.role = SH_ROLE_LEVEL;
    ShWin32Run(2);
    int place = sh.preview;
    sh.preview = SH_PREVIEW_WINDOW;
    ShWin32Redraw();
    bool window = sh_pv_window && IsWindowVisible(sh_pv_window);
    SendMessageW(sh_pv_window, WM_CLOSE, 0, 0);
    bool back = sh.preview == SH_PREVIEW_RIGHT && !IsWindowVisible(sh_pv_window);
    sh.preview = place;
    ShSettingsSave();
    ShWin32Show(false);
    bool stopped = !sh_pv.running;
    bool ok = started && stepping && visible && modes == SH_ROLES && window && back && stopped;
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"build/editor-preview.txt", L"wb") && out) {
        fprintf(
            out, "%s (started %d, steps %d, frame %.0fx%.0f, role modes %d/%d, window %d, back %d, stopped %d, status '%s')\n",
            ok ? "PASS: live preview runs in the level designer screen, steps on the editor timer, every role runs its own preview mode, moves to its own window and back, stops in classic view"
               : "FAIL: preview probe",
            started, sh_pv.steps, shown.w, shown.h, modes, SH_ROLES, window, back, stopped, sh_pv.status);
        fclose(out);
    }
    return ok;
}

// --check-level (25.4a): gecici projede Seviye Tasarimcisi ekrani gercek pencerede; paletten hucre secilir, tuvale
// tiklanir, tilemap dosyasi yazilir; Ctrl+Z geri alir. Goruntu build/editor-level-shell.bmp.
static bool ShWin32LevelProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200], png[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-level-probe-%lu", base, GetCurrentProcessId());
    bool ok = EdNewProject(folder, false);
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    ok = ok && EdOpenProject(manifest);
    static u32 px[128 * 32];
    for (int t = 0; t < 16; ++t)
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x)
                px[(t / 8 * 16 + y) * 128 + (t % 8) * 16 + x] =
                    0xFF000000u | ((u32)(t * 15) << 16) | ((u32)(240 - t * 15) << 8) | 0x40u;
    swprintf_s(png, 1200, L"%ls\\tiles.png", folder);
    ok = ok && AseSavePng(png, px, 128, 32) && EdImportImage(png, "tiles") >= 0 &&
         EdNewTileset(EdFindAsset("@image.tiles"), "dungeon", 16, 32) >= 0;
    int room = EdFindAsset("@room.start");
    ok = ok && EdPaintCreate(room, "@tileset.dungeon");
    EdBrush floor = {ED_BRUSH_TILE};
    floor.count = floor.w = floor.h = 1;
    EdPaintStrokeBegin();
    EdPaintRect(0, 0, 49, 28, &floor);
    ok = ok && EdPaintStrokeEnd();
    ShWin32Show(true);
    ShWin32Redraw();
    ShRect card = sh.r_cards[SH_ROLE_LEVEL];
    ShWin32Click(card.x + card.w * 0.5f, card.y + card.h * 0.5f);
    sh.selected_asset = EdFindAsset("@room.start");
    ShWin32Redraw();
    ok = ok && sh.screen == SH_ROLE && sh.role == SH_ROLE_LEVEL && ed_paint.open && lv.pal_k > 0;
    ShWin32Click(lv.pal_img.x + 3.5f * 16 * lv.pal_k, lv.pal_img.y + 8 * lv.pal_k); // hucre 3
    lv.tool = LV_BRUSH;
    EdJournalBreak(); // ileti dongusu yok: vurus kendi adimi
    ShWin32Click(lv.canvas_rect.x + (2 * 32 + 16) * lv.zoom, lv.canvas_rect.y + (2 * 32 + 16) * lv.zoom);
    int painted = ed_paint.open ? ed_paint.map.layers[0].cells[2 * ed_paint.map.columns + 2] : -9;
    ShWin32Redraw();
    ShWin32Shot(L"build/editor-level-shell.bmp");
    SendMessageW(sh_window, WM_KEYDOWN, 'Z', 0); // Ctrl basili degil: geri al yok
    int undone = -9;
    { // Ctrl+Z: kabuk girdisi
        sh_input.undo = true;
        ShWin32Redraw();
        ShWin32Redraw();
        undone = ed_paint.open ? ed_paint.map.layers[0].cells[2 * ed_paint.map.columns + 2] : -9;
    }
    ok = ok && painted == 3 && undone == 0;
    // Nesneler kipi: nesne gercek pencere iletileriyle (bas, surukle, birak) tasinir.
    lv.mode = LV_MODE_OBJECTS;
    ShWin32Redraw();
    int prop = EdLvPlaceProp(320, 320), from_x = -1, to_x = -1;
    if (prop >= 0 && EdLvSave()) {
        ShWin32Redraw();
        const MagLayoutProp* p = &ed.doc.props[prop];
        from_x = p->x;
        // Tuval kullanicinin panel olculerine gore dar olabilir: nesne tuvalin ortasina gelsin.
        lv.pan_x = (f32)p->x + (f32)p->w * 0.5f - lv.canvas_rect.w * 0.5f / lv.zoom;
        lv.pan_y = (f32)p->y + (f32)p->d * 0.5f - lv.canvas_rect.h * 0.5f / lv.zoom;
        ShWin32Redraw();
        int x = (int)(lv.canvas_rect.x + ((f32)p->x + (f32)p->w * 0.5f - lv.pan_x) * lv.zoom),
            y = (int)(lv.canvas_rect.y + ((f32)p->y + (f32)p->d * 0.5f - lv.pan_y) * lv.zoom);
        SendMessageW(sh_window, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        SendMessageW(sh_window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
        for (int k = 1; k <= 8; ++k) {
            SendMessageW(sh_window, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x + k * 8, y));
            ShWin32Run(1);
        }
        SendMessageW(sh_window, WM_LBUTTONUP, 0, MAKELPARAM(x + 64, y));
        ShWin32Redraw();
        to_x = ed.doc.props[prop].x;
    }
    bool dragged = prop >= 0 && to_x >= from_x + (int)(48 / lv.zoom) && !EdDirty();
    ok = ok && dragged;
    // Delete tusu gercek klavye iletisiyle (25.4d): secili nesne silinir.
    int before = ed.doc.count;
    SendMessageW(sh_window, WM_KEYDOWN, VK_DELETE, 0);
    ShWin32Redraw();
    bool deleted = prop >= 0 && ed.doc.count == before - 1;
    ok = ok && deleted;
    ShWin32Show(false);
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"build/editor-level.txt", L"wb") && out) {
        fprintf(out, "%s (painted %d, undone %d, prop x %d -> %d, deleted %d, overflow %d, error '%s', status '%s')\n",
                ok ? "PASS: level designer screen paints the tilemap from the palette in the real window, Ctrl+Z undoes the "
                     "stroke and an object is dragged with real mouse messages"
                   : "FAIL: level probe",
                painted, undone, from_x, to_x, deleted, shu.overflow, ed.error, lv.status);
        fclose(out);
    }
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}

// --check-animator (27.5e): bos projede Animator rolu gercek pencerede acilir; Aseprite birakilir (etiketler klip),
// gercek tikla "Oyuncunun animasyonu" ayara yazilir; canli onizleme karakteri oynatir.
static bool ShWin32AnimatorProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200], walker[1024];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-animator-probe-%lu", base, GetCurrentProcessId());
    bool ok = GetFullPathNameW(L"examples\\aseprite\\walker.aseprite", 1024, walker, NULL) && EdNewProject(folder, false);
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    ok = ok && EdOpenProject(manifest);
    ShWin32Show(true);
    ShWin32Redraw();
    ShRect card = sh.r_cards[SH_ROLE_ANIMATION];
    ShWin32Click(card.x + card.w * 0.5f, card.y + card.h * 0.5f);
    ok = ok && sh.screen == SH_ROLE && sh.role == SH_ROLE_ANIMATION && an.step == 0;
    if (ok) ShDropFile(walker, an.preview_rect.x + 8, an.preview_rect.y + 8);
    ShWin32Redraw();
    ShWin32Redraw();
    bool imported = AnIsCharacter(an.anim) && an.set_ok && an.set.clips[MAG_ANIM_WALK].defined;
    ShRect player = {0};
    for (int k = 0; k < 40 && player.w <= 0; ++k) { // sag paneli dugme gorunene kadar kaydir (alti Dovus bolumu)
        AnHomeScroll = (f32)k * ShDp(60);
        ShWin32Redraw();
        player = ShFieldRect(ShId("an.player", 0));
    }
    if (player.w > 0) ShWin32Click(player.x + player.w * 0.5f, player.y + player.h * 0.5f);
    char value[96] = "";
    bool setting = EdSettingValue("player_animation", value, sizeof(value)) && strstr(value, "@anim.") != NULL;
    ShWin32Run(30);
    ok = ok && imported && setting && sh_pv.running && !sh_pv.failed;
    ShWin32Redraw();
    ShWin32Shot(L"build/editor-animator-shell.bmp");
    ShWin32Show(false);
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"build/editor-animator.txt", L"wb") && out) {
        fprintf(out, "%s (imported %d, setting '%s', preview %d, preview status '%s', overflow %d, error '%s', status '%s')\n",
                ok ? "PASS: animator screen takes a dropped Aseprite as a sheet character and a real click makes it the player animation"
                   : "FAIL: animator probe",
                imported, value, sh_pv.running, sh_pv.status, shu.overflow, ed.error, an.status);
        fclose(out);
    }
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}

// --check-story (25.6a): bos projede Senarist rolu gercek pencerede: ilk diyalog dugmesi, bos yere gercek cift tik
// (WM_LBUTTONDBLCLK) yeni satir, gercek harfler (WM_CHAR) ve Enter, Tab ile bagli sonraki satir; goruntu
// build/editor-story-shell.bmp, rapor build/editor-story.txt.
static bool ShWin32StoryProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-story-probe-%lu", base, GetCurrentProcessId());
    bool ok = EdNewProject(folder, false);
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    ok = ok && EdOpenProject(manifest) && EdAddGameName("guven", false);
    ShWin32Show(true);
    ShWin32Redraw();
    ShRect card = sh.r_cards[SH_ROLE_STORY];
    ShWin32Click(card.x + card.w * 0.5f, card.y + card.h * 0.5f);
    ok = ok && sh.screen == SH_ROLE && sh.role == SH_ROLE_STORY;
    ShRect first = ShFieldRect(ShId("st.first", 0));
    ShWin32Click(first.x + first.w * 0.5f, first.y + first.h * 0.5f);
    ShWin32Redraw();
    bool made = st.asset >= 0 && ed_story_asset == st.asset && ed_story.nodes == 1;
    // Bos bir nokta: dugum, port ve cerceve olmayan yer.
    int x = -1, y = -1;
    bool corner;
    for (f32 yy = st.canvas.y + ShDp(40); yy < st.canvas.y + st.canvas.h - ShDp(150) && x < 0; yy += ShDp(20))
        for (f32 xx = st.canvas.x + st.canvas.w - ShDp(20); xx > st.canvas.x + ShDp(20) && x < 0; xx -= ShDp(20))
            if (StNodeAt(xx, yy) < 0 && !StPortAt(xx, yy) && StGroupAt(xx, yy, &corner) < 0) x = (int)xx, y = (int)yy;
    LPARAM at = MAKELPARAM(x, y);
    SendMessageW(sh_window, WM_MOUSEMOVE, 0, at);
    SendMessageW(sh_window, WM_LBUTTONDOWN, MK_LBUTTON, at);
    SendMessageW(sh_window, WM_LBUTTONUP, 0, at);
    SendMessageW(sh_window, WM_LBUTTONDBLCLK, MK_LBUTTON, at);
    SendMessageW(sh_window, WM_LBUTTONUP, 0, at);
    ShWin32Redraw();
    bool added = made && x >= 0 && ed_story.nodes == 2;
    const wchar_t* line = L"Merhaba yolcu.";
    for (const wchar_t* c = line; *c; ++c) SendMessageW(sh_window, WM_CHAR, *c, 0);
    SendMessageW(sh_window, WM_KEYDOWN, VK_RETURN, 0);
    ShWin32Redraw();
    bool typed = added && !strcmp(ed_story.node[1].text, "Merhaba yolcu.");
    SendMessageW(sh_window, WM_MOUSEMOVE, 0, MAKELPARAM((int)(st.canvas.x + 20), (int)(st.canvas.y + 20)));
    SendMessageW(sh_window, WM_KEYDOWN, VK_TAB, 0);
    ShWin32Redraw();
    bool tabbed = typed && ed_story.nodes == 3 && !strcmp(ed_story.node[1].next, ed_story.node[2].key);
    for (const wchar_t* c = L"Nereye gidiyorsun?"; *c; ++c) SendMessageW(sh_window, WM_CHAR, *c, 0);
    SendMessageW(sh_window, WM_KEYDOWN, VK_RETURN, 0);
    ShWin32Redraw();
    ok = ok && made && added && typed && tabbed && !strcmp(ed_story.node[2].text, "Nereye gidiyorsun?");
    ShWin32Shot(L"build/editor-story-shell.bmp");
    ShWin32Show(false);
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"build/editor-story.txt", L"wb") && out) {
        fprintf(
            out, "%s (made %d, double-click %d at %d,%d, typed %d, tab %d, nodes %d, overflow %d, error '%s', status '%s')\n",
            ok ? "PASS: writer screen makes the first dialogue, a real double-click adds a line, real keys type it and Tab adds the next linked line"
               : "FAIL: story probe",
            made, added, x, y, typed, tabbed, ed_story.nodes, shu.overflow, ed.error, st.status);
        fclose(out);
    }
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}

static bool ShWin32Probe(void) {
    ShWin32Show(true);
    ShWin32Redraw();
    bool ok = sh_window && IsWindowVisible(sh_window) && sh.screen == SH_START && !IsWindowVisible(ed_canvas);
    ShRect card = sh.r_cards[SH_ROLE_ANIMATION];
    ShWin32Click(card.x + card.w * 0.5f, card.y + card.h * 0.5f);
    ok = ok && sh.screen == SH_ROLE && sh.role == SH_ROLE_ANIMATION;
    RECT r;
    GetClientRect(sh_window, &r);
    f32 s = ShWin32Scale();
    ShWin32Redraw(); // rol ekraninin karesi: ust cubugun yerleri
    ShRect more = ShFieldRect(ShId("top.more", 0)); // "Daha fazla" menusu -> Klasik gorunum
    ShWin32Click(more.x + more.w * 0.5f, more.y + more.h * 0.5f);
    ShWin32Redraw();
    ShRect classic = ShFieldRect(ShId("sh.menu", SH_MORE_CLASSIC));
    ShWin32Click(classic.x + classic.w * 0.5f, classic.y + classic.h * 0.5f);
    ok = ok && !IsWindowVisible(sh_window) && IsWindowVisible(ed_canvas) && ed.role == sh_roles[SH_ROLE_ANIMATION].classic;
    SendMessageW(ed_window, WM_COMMAND, ED_SHELL, 0);
    ok = ok && IsWindowVisible(sh_window) && sh.screen == SH_ROLE;
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"build/editor-shell.txt", L"wb") && out) {
        fprintf(
            out, "%s (scale %.2f, %dx%d, overflow %d)\n",
            ok ? "PASS: shell opens, role card opens the animator screen, Classic view restores classic controls with the matching role, Roles returns to the shell"
               : "FAIL: shell probe",
            s, (int)r.right, (int)r.bottom, shu.overflow);
        fclose(out);
    }
    ShWin32Show(false);
    return ok;
}
