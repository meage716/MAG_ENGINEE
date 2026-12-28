// Oyun kolu (XInput): Windows'un kendi kutuphanesi calisirken yuklenir; yoksa kol yok sayilir. Oyun penceresi (win32_main.c) ve
// editorun onizlemesi (win32_shell.c) kullanir. Cevirme motorda (core/gamepad.c). Bagli olmayan yuva saniyede bir yoklanir:
// XInputGetState bos yuvada yavastir.
typedef struct {
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
} Win32PadState; // XINPUT_STATE
typedef struct {
    WORD low, high;
} Win32PadMotor; // XINPUT_VIBRATION
typedef DWORD(WINAPI* Win32PadGet)(DWORD, Win32PadState*);
typedef DWORD(WINAPI* Win32PadSet)(DWORD, Win32PadMotor*);
static struct {
    bool loaded;
    Win32PadGet get;
    Win32PadSet set;
    int slot; // kullanilan yuva + 1
    ULONGLONG next;
    WORD motor;
} win32_pad;
static f32 Win32PadStick(SHORT v) {
    const f32 k = (f32)v / 32767.0f;
    return k < -1 ? -1 : k;
}
static EnginePad Win32PadRead(void) {
    EnginePad out = {0};
    if (!win32_pad.loaded) {
        win32_pad.loaded = true;
        HMODULE m = LoadLibraryExA("xinput1_4.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!m) m = LoadLibraryExA("xinput9_1_0.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (m) {
            *(FARPROC*)&win32_pad.get = GetProcAddress(m, "XInputGetState");
            *(FARPROC*)&win32_pad.set = GetProcAddress(m, "XInputSetState");
        }
    }
    if (!win32_pad.get) return out;
    Win32PadState s = {0};
    const ULONGLONG now = GetTickCount64();
    if (win32_pad.slot && win32_pad.get((DWORD)win32_pad.slot - 1, &s) != ERROR_SUCCESS)
        win32_pad.slot = 0, win32_pad.next = now + 1000;
    if (!win32_pad.slot && now >= win32_pad.next) {
        win32_pad.next = now + 1000;
        for (DWORD i = 0; i < 4 && !win32_pad.slot; ++i)
            if (win32_pad.get(i, &s) == ERROR_SUCCESS) win32_pad.slot = (int)i + 1;
    }
    if (!win32_pad.slot) return out;
    static const struct {
        WORD bit;
        int button;
    } map[] = {{0x1000, MAG_PAD_A},    {0x2000, MAG_PAD_B},    {0x4000, MAG_PAD_X},    {0x8000, MAG_PAD_Y},
               {0x0100, MAG_PAD_LB},   {0x0200, MAG_PAD_RB},   {0x0020, MAG_PAD_BACK}, {0x0010, MAG_PAD_START},
               {0x0040, MAG_PAD_LS},   {0x0080, MAG_PAD_RS},   {0x0001, MAG_PAD_UP},   {0x0002, MAG_PAD_DOWN},
               {0x0004, MAG_PAD_LEFT}, {0x0008, MAG_PAD_RIGHT}};
    out.connected = true;
    for (int i = 0; i < (int)(sizeof(map) / sizeof(map[0])); ++i)
        if (s.buttons & map[i].bit) out.buttons |= 1u << map[i].button;
    out.lx = Win32PadStick(s.lx), out.ly = -Win32PadStick(s.ly); // motorda asagi arti
    out.rx = Win32PadStick(s.rx), out.ry = -Win32PadStick(s.ry);
    out.lt = (f32)s.lt / 255.0f, out.rt = (f32)s.rt / 255.0f;
    return out;
}
static void Win32PadRumble(f32 k) {
    const WORD level = (WORD)((k < 0 ? 0 : k > 1 ? 1 : k) * 65535.0f);
    if (!win32_pad.set || !win32_pad.slot || level == win32_pad.motor) return;
    Win32PadMotor m = {level, (WORD)(level / 2)};
    (void)win32_pad.set((DWORD)win32_pad.slot - 1, &m);
    win32_pad.motor = level;
}
