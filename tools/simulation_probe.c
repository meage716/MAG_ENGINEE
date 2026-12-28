#include "../tests/test_runtime.h"
#include "../examples/ready.c"
#include "probe_state.c"
enum { PROBE_MAX = 1000 };
static uint64_t expected[PROBE_MAX];
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 5120};
static GameInput ProbeInput(int scenario, int tick) {
    GameInput in = {0};
    if (scenario == 0) {
        if (tick < 30)
            in.w.is_down = true;
        else if (tick < 230)
            in.d.is_down = true;
        else if (tick < 232)
            in.e.pressed = true;
        else if (tick < 342)
            in.s.is_down = true;
        else if (tick < 865)
            in.d.is_down = true;
        else if (tick == 865)
            in.e.pressed = true;
        if (tick == 900 || tick == 930) in.p.pressed = true;
    } else if (scenario == 1) {
        in.d.is_down = tick < 160;
        in.s.is_down = tick < 160;
        in.mouse_inside = true;
        in.mouse_x = 700;
        in.mouse_y = 420;
        if (tick % 45 == 0) {
            in.mouse_left.pressed = true;
            in.mouse_press_inside = true;
            in.mouse_press_x = 700;
            in.mouse_press_y = 420;
        }
        in.space.pressed = tick % 100 == 0;
        in.combat_view.pressed = tick == 20;
    } else if (scenario == 3) {
        in.w.is_down = tick >= 170 && tick < 205;
        in.f.pressed = tick == 10 || tick == 340;
    } else {
        in.d.is_down = tick < 90;
        if (tick == 90) in.e.pressed = true;
        if (tick == 100) in.p.pressed = true;
    }
    return in;
}
static bool ProbeSetup(int scenario) {
    if (!Engine_Start(1280, 720) || MagProjectError()[0]) return false;
    if (scenario == 1) {
        RoomFade(0);
        Room(ROOM_ARENA);
        Engine_Step(NULL);
    }
    if (scenario == 2) {
        RoomFade(0);
        Room(ROOM_HALL);
        Engine_Step(NULL);
        if (!MiniStart(MINI_SAFE)) return false;
    }
    if (scenario == 3) {
        if (!Player(400, 800)) return false;
    }
    return true;
}
static void ProbeDifference(int scenario, int tick) {
    static MagProbeField fast[4096], drawn[4096];
    mag_probe_capture = fast;
    (void)MagProbeHash();
    int count = mag_probe_field_count;
    mag_probe_capture = NULL;
    if (!ProbeSetup(scenario)) return;
    for (int i = 0; i <= tick; ++i) {
        GameInput in = ProbeInput(scenario, i);
        Engine_Step(&in);
        Engine_Draw(&buffer);
    }
    mag_probe_capture = drawn;
    (void)MagProbeHash();
    int limit = count < mag_probe_field_count ? count : mag_probe_field_count;
    for (int i = 0; i < limit; ++i)
        if (fast[i].hash != drawn[i].hash)
            printf("  FIELD %s / headless %016llX rendered %016llX\n", fast[i].name, (unsigned long long)fast[i].hash,
                   (unsigned long long)drawn[i].hash);
    mag_probe_capture = NULL;
}
int main(void) {
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    const char* names[] = {"office-key-door-inventory", "arena-movement-combat", "mini-game-pause-cancel",
                           "region-cart-world-view"};
    const int counts[] = {960, 360, 150, 360};
    puts("MAG SIMULATION PROBE / 60 Hz / release build recommended");
    puts("Same process, same content, same scripted setup and input. No waiting for wall-clock frames.");
    for (int scenario = 0; scenario < 4; ++scenario) {
        if (!ProbeSetup(scenario)) return 2;
        Engine_Draw(&buffer); // Kaynak yukleme ve ilk cizim olcum disinda.
        QueryPerformanceCounter(&start);
        for (int tick = 0; tick < counts[scenario]; ++tick) {
            GameInput in = ProbeInput(scenario, tick);
            Engine_Step(&in);
            Engine_Draw(&buffer);
            expected[tick] = MagProbeHash();
        }
        QueryPerformanceCounter(&end);
        double rendered = (double)(end.QuadPart - start.QuadPart) / (double)frequency.QuadPart;
        if (!ProbeSetup(scenario)) return 2;
        QueryPerformanceCounter(&start);
        for (int tick = 0; tick < counts[scenario]; ++tick) {
            GameInput in = ProbeInput(scenario, tick);
            Engine_Step(&in);
            uint64_t actual = MagProbeHash();
            if (actual != expected[tick]) {
                printf("FAIL first difference: %s tick %d rendered %016llX headless %016llX\n", names[scenario], tick + 1,
                       (unsigned long long)expected[tick], (unsigned long long)actual);
                ProbeDifference(scenario, tick);
                return 1;
            }
        }
        QueryPerformanceCounter(&end);
        double headless = (double)(end.QuadPart - start.QuadPart) / (double)frequency.QuadPart;
        printf("PASS %s: %d ticks match / rendered %.3f ms / headless %.3f ms / ratio %.2fx\n", names[scenario], counts[scenario],
               rendered * 1000, headless * 1000, headless > 0 ? rendered / headless : 0);
    }
    puts("Scope: explicit engine-state fields in tools/probe_state.c; not a full snapshot or cross-machine guarantee.");
    return 0;
}
