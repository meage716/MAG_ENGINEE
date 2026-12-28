// Rastgele oynayan botlar (Asama 18.3, 22.6): demo oyunu (src/game/main_game.c) ekransiz, cok cekirdekte dener.
//   bot_run.exe [--trials N] [--steps S] [--workers K] [--seed B] [--history] [--sweep]
//       N deneme (tohum B..B+N-1), rapor build/bot_report.txt, isi haritalari build/bots/heat_<oda>.png
//       --history: geri sarma gecmisi acik (oyundaki gibi; yavas). Varsayilan kapali: deneme tohumdan birebir yeniden oynanir.
//       --sweep: ayni tohumlar projedeki her ayar profiliyle (settings kayitlari) ayri ayri denenir; profil basina ozet.
//   bot_run.exe --replay TOHUM [--steps S] [--settings @settings.x]   ayni denemeyi oynatir, bulguda hata paketi yazar
// Koordinator kendini isci olarak baslatir (--worker ILK SAYI ADIM DOSYA GECMIS PROFIL); isci her denemeden once "BEGIN"
// yazar, boylece cokme o tohuma baglanir ve isci kalan tohumlardan yeniden baslatilir. Bulgu tohumu ve adimi ile raporlanir;
// her biri "--replay TOHUM" ile birebir yeniden oynatilir ve saves/bot-TOHUM.magsave hata paketi (yakin gecmisle) yazilir.
#include "../tests/test_runtime.h"
#include "../src/game/main_game.c"
#include "bot_core.c"
#include "visual_check.c"
#include <stdlib.h>
static u32 bot_pixels[16];
static GameOffscreenBuffer bot_buffer = {bot_pixels, 4, 4, 16};
static int BotPump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&bot_buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static u32 bot_heat_cells[BOT_HEAT_ROOMS * BOT_HEAT_W * BOT_HEAT_H];
static int BotWorker(uint64_t first, int count, int steps, const char* file) {
    // Cokme penceresi acilmaz: koordinator cikis kodundan ve son BEGIN satirindan anlar.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    // Denetim icin: MAG_BOT_CRASH=TOHUM o denemede bilerek coker (koordinatorun cokme yakalamasini sinar).
    char crash[32] = "";
    size_t crash_len = 0;
    if (getenv_s(&crash_len, crash, sizeof(crash), "MAG_BOT_CRASH")) crash[0] = 0;
    FILE* out = NULL;
    if (fopen_s(&out, file, "ab") || !out) return 3;
    bot_heat = bot_heat_cells;
    for (int i = 0; i < count; ++i) {
        uint64_t seed = first + (uint64_t)i;
        fprintf(out, "BEGIN %llu\n", (unsigned long long)seed);
        fflush(out);
        if (crash[0] && _strtoui64(crash, NULL, 10) == seed) RaiseException(0xE0000B07, EXCEPTION_NONCONTINUABLE, 0, NULL);
        BotResult r;
        if (!BotTrial(seed, steps, 0, &r, NULL, NULL)) {
            fprintf(out, "FAIL %llu engine did not start\n", (unsigned long long)seed);
            fflush(out);
            continue;
        }
        if (r.findings)
            fprintf(out, "FIND %llu %d %s %s\n", (unsigned long long)seed, r.finding.step, r.finding.kind, r.finding.message);
        fprintf(out, "END %llu %d %d %d\n", (unsigned long long)seed, r.steps, r.rooms, r.uses);
        fflush(out);
    }
    // Adim dokumu (22.6): toplam mikrosaniye. Isi: oda basina hucre sayaclari (satir: HEAT oda genislik yukseklik sayilar...).
    const MagMetrics* m = &mag_metrics;
    fprintf(out, "PROFILE %.0f %.0f %.0f %.0f %.0f %.0f %llu\n", m->sum_anchor_us, m->sum_sim_us, m->sum_game_us, m->sum_world_us,
            m->sum_history_us, m->sum_digest_us, m->steps);
    for (int room = 0; room < BOT_HEAT_ROOMS; ++room)
        if (bot_heat_w[room]) {
            fprintf(out, "HEAT %d %d %d", room, bot_heat_w[room], bot_heat_h[room]);
            const u32* g = &bot_heat_cells[room * BOT_HEAT_W * BOT_HEAT_H];
            for (int k = 0; k < bot_heat_w[room] * bot_heat_h[room]; ++k) fprintf(out, " %u", g[k]);
            fputc('\n', out);
        }
    // Olcum: bu iscinin harcadigi CPU suresi (cekirdek basina hiz = oyun suresi / CPU suresi).
    FILETIME created, ended, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user)) {
        ULARGE_INTEGER k, u;
        k.LowPart = kernel.dwLowDateTime;
        k.HighPart = kernel.dwHighDateTime;
        u.LowPart = user.dwLowDateTime;
        u.HighPart = user.dwHighDateTime;
        fprintf(out, "CPU %.3f\n", (double)(k.QuadPart + u.QuadPart) / 1e7);
    }
    fclose(out);
    return 0;
}
typedef struct {
    uint64_t seed;
    int step;
    char kind[16], message[200], profile[64];
} BotRow;
static BotRow bot_rows[4096];
static int bot_row_count;
static int BotReplay(uint64_t seed, int steps) {
    char package[64];
    sprintf_s(package, sizeof(package), "bot-%llu", (unsigned long long)seed);
    BotResult r;
    if (!BotTrial(seed, steps, 0, &r, package, BotPump)) {
        puts("Engine did not start");
        return 2;
    }
    printf("SEED %llu: %d steps, %d rooms, %d uses\n", (unsigned long long)seed, r.steps, r.rooms, r.uses);
    if (!r.findings) {
        puts("No finding in this trial.");
        return 0;
    }
    printf("FINDING %s at step %d (%.1f s): %s\n", r.finding.kind, r.finding.step, r.finding.step / 60.0, r.finding.message);
    printf("Bug package: saves\\%s.magsave (%s)\n", package,
           MagSaveError()[0] ? MagSaveError() : "nearby history; open with LoadGame / time tools");
    return 1;
}
// Bir deneme kumesi (bir ayar profiliyle). Isi hucreleri ortak toplamda birikir.
typedef struct {
    long long steps;
    int done, crashes, findings, room_hist[8];
    double cpu, wall, profile[6], profile_steps;
} BotSet;
static u32 bot_heat_total[BOT_HEAT_ROOMS * BOT_HEAT_W * BOT_HEAT_H];
static int bot_total_w[BOT_HEAT_ROOMS], bot_total_h[BOT_HEAT_ROOMS];
static bool BotRunSet(const wchar_t* exe, int trials, int steps, int workers, uint64_t base, const char* profile, BotSet* set) {
    memset(set, 0, sizeof(*set));
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    // Her isci ardisik bir tohum araligini dener; cokerse kalan tohumlardan yeniden baslatilir.
    typedef struct {
        uint64_t next, last;
        HANDLE process;
        char file[64];
        long offset;
    } Lane;
    Lane lanes[64];
    int per = trials / workers, extra = trials % workers;
    uint64_t at = base;
    int running = 0;
    for (int w = 0; w < workers; ++w) {
        int n = per + (w < extra);
        lanes[w] = (Lane){at, at + (uint64_t)n, NULL, "", 0};
        sprintf_s(lanes[w].file, 64, "build\\bot_worker_%d.txt", w);
        DeleteFileA(lanes[w].file);
        at += (uint64_t)n;
    }
    static char line[1 << 20]; // HEAT satiri uzun olabilir
    for (;;) {
        for (int w = 0; w < workers; ++w)
            if (!lanes[w].process && lanes[w].next < lanes[w].last) {
                wchar_t command[1400];
                swprintf_s(command, 1400, L"\"%ls\" --worker %llu %d %d %hs %hs %hs", exe, (unsigned long long)lanes[w].next,
                           (int)(lanes[w].last - lanes[w].next), steps, lanes[w].file, bot_no_history ? "nohistory" : "history",
                           profile[0] ? profile : "-");
                STARTUPINFOW si = {0};
                si.cb = sizeof(si);
                PROCESS_INFORMATION pi = {0};
                if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
                    puts("Cannot start a worker");
                    return false;
                }
                CloseHandle(pi.hThread);
                lanes[w].process = pi.hProcess;
                ++running;
            }
        if (!running) break;
        HANDLE handles[64];
        int map[64], n = 0;
        for (int w = 0; w < workers; ++w)
            if (lanes[w].process) {
                handles[n] = lanes[w].process;
                map[n++] = w;
            }
        DWORD index = WaitForMultipleObjects((DWORD)n, handles, FALSE, INFINITE);
        if (index >= WAIT_OBJECT_0 + (DWORD)n) return false;
        Lane* lane = &lanes[map[index - WAIT_OBJECT_0]];
        DWORD code = 0;
        GetExitCodeProcess(lane->process, &code);
        CloseHandle(lane->process);
        lane->process = NULL;
        --running;
        // Iscinin yeni satirlarini oku: son BEGIN'in END'i yoksa o tohum coktu.
        FILE* in = NULL;
        uint64_t open_seed = 0;
        bool open = false;
        if (!fopen_s(&in, lane->file, "rb") && in) {
            fseek(in, lane->offset, SEEK_SET);
            while (fgets(line, sizeof(line), in)) {
                unsigned long long seed = 0;
                int a = 0, b = 0, c = 0;
                char kind[16] = "", *message = NULL;
                double seconds = 0, part[6];
                unsigned long long part_steps = 0;
                if (sscanf_s(line, "CPU %lf", &seconds) == 1)
                    set->cpu += seconds;
                else if (sscanf_s(line, "PROFILE %lf %lf %lf %lf %lf %lf %llu", &part[0], &part[1], &part[2], &part[3], &part[4],
                                  &part[5], &part_steps) == 7) {
                    for (int k = 0; k < 6; ++k) set->profile[k] += part[k];
                    set->profile_steps += (double)part_steps;
                } else if (!strncmp(line, "HEAT ", 5)) {
                    char* p = line + 5;
                    int room = (int)strtol(p, &p, 10), w = (int)strtol(p, &p, 10), h = (int)strtol(p, &p, 10);
                    if (room >= 0 && room < BOT_HEAT_ROOMS && w > 0 && w <= BOT_HEAT_W && h > 0 && h <= BOT_HEAT_H) {
                        bot_total_w[room] = w;
                        bot_total_h[room] = h;
                        u32* g = &bot_heat_total[room * BOT_HEAT_W * BOT_HEAT_H];
                        for (int k = 0; k < w * h; ++k) g[k] += (u32)strtoul(p, &p, 10);
                    }
                } else if (sscanf_s(line, "BEGIN %llu", &seed) == 1) {
                    open = true;
                    open_seed = seed;
                } else if (sscanf_s(line, "END %llu %d %d %d", &seed, &a, &b, &c) == 4) {
                    open = false;
                    set->steps += a;
                    ++set->done;
                    set->room_hist[b < 7 ? b : 7]++;
                    lane->next = seed + 1;
                } else if (sscanf_s(line, "FIND %llu %d %15s", &seed, &a, kind, (unsigned)sizeof(kind)) == 3 &&
                           bot_row_count < 4096) {
                    message = strchr(strchr(strchr(line + 5, ' ') + 1, ' ') + 1, ' ');
                    ++set->findings;
                    BotRow* row = &bot_rows[bot_row_count++];
                    row->seed = seed;
                    row->step = a;
                    strcpy_s(row->kind, 16, kind);
                    strcpy_s(row->profile, 64, profile);
                    strcpy_s(row->message, 200, message ? message + 1 : "");
                    size_t len = strlen(row->message);
                    while (len && (row->message[len - 1] == '\n' || row->message[len - 1] == '\r')) row->message[--len] = 0;
                }
            }
            lane->offset = ftell(in);
            fclose(in);
        }
        if (open) {
            ++set->crashes;
            ++set->done;
            ++set->findings;
            if (bot_row_count < 4096) {
                BotRow* row = &bot_rows[bot_row_count++];
                row->seed = open_seed;
                row->step = -1;
                strcpy_s(row->kind, 16, "crash");
                strcpy_s(row->profile, 64, profile);
                sprintf_s(row->message, 200, "worker process ended with code 0x%08lX during this trial", (unsigned long)code);
            }
            lane->next = open_seed + 1;
        } else if (code != 0)
            lane->next = lane->last; // calismadi: tekrar deneme yok
    }
    QueryPerformanceCounter(&end);
    set->wall = (double)(end.QuadPart - start.QuadPart) / (double)frequency.QuadPart;
    for (int w = 0; w < workers; ++w) DeleteFileA(lanes[w].file);
    return true;
}
// Isi haritasi: hucre basina 8 piksel; hic gidilmemis koyu, logaritmik olcekte mavi -> yesil -> sari -> kirmizi.
static int BotHeatImages(char names[][64], int count, FILE* f) {
    CreateDirectoryW(L"build", NULL);
    CreateDirectoryW(L"build\\bots", NULL);
    int written = 0;
    for (int room = 0; room < BOT_HEAT_ROOMS; ++room) {
        int w = bot_total_w[room], h = bot_total_h[room];
        if (!w) continue;
        const u32* g = &bot_heat_total[room * BOT_HEAT_W * BOT_HEAT_H];
        u32 peak = 1;
        int visited = 0;
        for (int k = 0; k < w * h; ++k) {
            if (g[k] > peak) peak = g[k];
            visited += g[k] > 0;
        }
        static u32 image[BOT_HEAT_W * 8 * BOT_HEAT_H * 8];
        int iw = w * 8, ih = h * 8;
        for (int y = 0; y < ih; ++y)
            for (int x = 0; x < iw; ++x) {
                u32 v = g[(y / 8) * w + x / 8];
                u32 c = 0x202428;
                if (v) {
                    double t = log((double)v + 1.0) / log((double)peak + 1.0);
                    int r = (int)(t < 0.5 ? 0 : (t - 0.5) * 2 * 255),
                        gr = (int)(t < 0.5 ? t * 2 * 255 : 255 - (t - 0.5) * 2 * 155), b = (int)(t < 0.5 ? 255 * (1 - t * 2) : 0);
                    c = ((u32)r << 16) | ((u32)gr << 8) | (u32)b;
                }
                if (x % 8 == 0 || y % 8 == 0) c = ((c >> 1) & 0x7F7F7F) + 0x101010; // hucre cizgisi
                image[y * iw + x] = c;
            }
        const char* name = room < count ? names[room] : "room";
        wchar_t path[300];
        swprintf_s(path, 300, L"build\\bots\\heat_%hs.png", name);
        bool ok = VisualSavePng(path, image, iw, ih);
        if (ok) ++written;
        fprintf(f, "  %-24s coverage %5.1f%% of %d cells, busiest cell %u steps -> build/bots/heat_%s.png%s\n", name,
                visited * 100.0 / (w * h), w * h, peak, name, ok ? "" : " (NOT WRITTEN)");
    }
    return written;
}
// Projedeki odalar (IMAGE adlari icin) ve ayar profilleri: data/project.mag satirlari.
static int BotProjectList(const char* kind, char out[][64], int cap) {
    FILE* f = NULL;
    if (fopen_s(&f, "data\\project.mag", "rb") || !f) return 0;
    char row[512];
    int n = 0;
    size_t k = strlen(kind);
    while (fgets(row, sizeof(row), f) && n < cap)
        if (!strncmp(row, kind, k) && row[k] == ' ') {
            char id[64] = "";
            if (sscanf_s(row + k + 1, "%63s", id, (unsigned)sizeof(id)) == 1) strcpy_s(out[n++], 64, id);
        }
    fclose(f);
    return n;
}
int main(int argc, char** argv) {
    int trials = 200, steps = 3600, workers = 0;
    uint64_t base = 1;
    bool history = false, sweep = false;
    char replay_settings[64] = "";
    if (argc >= 8 && !strcmp(argv[1], "--worker")) {
        bot_no_history = strcmp(argv[6], "history") != 0;
        if (strcmp(argv[7], "-")) MagSettingsOverride(argv[7]);
        return BotWorker(_strtoui64(argv[2], NULL, 10), atoi(argv[3]), atoi(argv[4]), argv[5]);
    }
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--replay") && i + 1 < argc) {
            uint64_t seed = _strtoui64(argv[++i], NULL, 10);
            for (int k = i + 1; k + 1 < argc; ++k) {
                if (!strcmp(argv[k], "--steps")) steps = atoi(argv[k + 1]);
                if (!strcmp(argv[k], "--settings")) strcpy_s(replay_settings, 64, argv[k + 1]);
            }
            if (replay_settings[0]) MagSettingsOverride(replay_settings);
            return BotReplay(seed, steps);
        } else if (!strcmp(argv[i], "--trials") && i + 1 < argc)
            trials = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--steps") && i + 1 < argc)
            steps = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--workers") && i + 1 < argc)
            workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc)
            base = _strtoui64(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--history"))
            history = true;
        else if (!strcmp(argv[i], "--sweep"))
            sweep = true;
        else {
            puts(
                "Usage: bot_run.exe [--trials N] [--steps S] [--workers K] [--seed B] [--history] [--sweep] | --replay SEED [--steps S] [--settings @settings.x]");
            return 2;
        }
    }
    if (trials < 1 || trials > 100000 || steps < 60 || steps > 216000) return 2;
    bot_no_history = !history;
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    if (workers < 1) workers = (int)info.dwNumberOfProcessors;
    if (workers > 64) workers = 64;
    if (workers > trials) workers = trials;
    wchar_t exe[1024];
    if (!GetModuleFileNameW(NULL, exe, 1024)) return 2;
    CreateDirectoryW(L"build", NULL);
    static char profiles[16][64], rooms[BOT_HEAT_ROOMS][64];
    int profile_count = 0, room_count = BotProjectList("room", rooms, BOT_HEAT_ROOMS);
    if (sweep) {
        char ids[16][64];
        int n = BotProjectList("settings", ids, 16);
        for (int i = 0; i < n; ++i) sprintf_s(profiles[profile_count++], 64, "@%s", ids[i]);
    }
    if (!profile_count) profiles[profile_count++][0] = 0;
    static BotSet sets[16];
    for (int p = 0; p < profile_count; ++p)
        if (!BotRunSet(exe, trials, steps, workers, base, profiles[p], &sets[p])) return 2;
    FILE* report = NULL;
    if (fopen_s(&report, "build\\bot_report.txt", "wb") || !report) report = stdout;
    for (int pass = 0; pass < 2; ++pass) {
        FILE* f = pass ? stdout : report;
        if (pass && f == report) break;
        for (int p = 0; p < profile_count; ++p) {
            const BotSet* s = &sets[p];
            double game = (double)s->steps / 60.0;
            fprintf(f, "MAG BOTS / %d trials x %d steps / seeds %llu..%llu / %d workers%s%s\n", s->done, steps,
                    (unsigned long long)base, (unsigned long long)(base + (uint64_t)trials - 1), workers,
                    profiles[p][0] ? " / settings " : "", profiles[p]);
            fprintf(f, "Game time %.0f s, wall %.1f s, throughput %.0fx real time (all workers, headless)\n", game, s->wall,
                    s->wall > 0 ? game / s->wall : 0);
            // 1000x hedefi: cekirdek basina ekransiz hiz x cekirdek sayisi. Bos zamani atlama yok (her adim simule edilir).
            fprintf(f, "Measure: %.0fx per core headless (game s / CPU s) x %d workers = %.0fx; idle-time skipping: not used\n",
                    s->cpu > 0 ? game / s->cpu : 0, workers, s->wall > 0 ? game / s->wall : 0);
            if (s->profile_steps > 0) {
                double n = s->profile_steps;
                fprintf(
                    f,
                    "Step breakdown (us/step, %s): simulate %.1f (Game %.1f, world %.1f), history %.1f, state digest %.1f, anchor check %.1f\n",
                    bot_no_history ? "history off" : "history on", s->profile[1] / n, s->profile[2] / n, s->profile[3] / n,
                    s->profile[4] / n, s->profile[5] / n, s->profile[0] / n);
            }
            fprintf(f, "Rooms reached per trial: 1:%d 2:%d 3:%d 4+:%d\n", s->room_hist[1], s->room_hist[2], s->room_hist[3],
                    s->room_hist[4] + s->room_hist[5] + s->room_hist[6] + s->room_hist[7]);
            fprintf(f, "Findings: %d (crash %d)\n", s->findings, s->crashes);
        }
        fprintf(f, "Heat maps (all trials):\n");
        BotHeatImages(rooms, room_count, f);
        for (int i = 0; i < bot_row_count; ++i)
            fprintf(f, "  %-6s seed %llu step %d%s%s: %s\n    replay: bot_run.exe --replay %llu --steps %d%s%s\n",
                    bot_rows[i].kind, (unsigned long long)bot_rows[i].seed, bot_rows[i].step,
                    bot_rows[i].profile[0] ? " settings " : "", bot_rows[i].profile, bot_rows[i].message,
                    (unsigned long long)bot_rows[i].seed, steps, bot_rows[i].profile[0] ? " --settings " : "",
                    bot_rows[i].profile);
    }
    if (report != stdout) fclose(report);
    return bot_row_count ? 1 : 0;
}
