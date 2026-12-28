// Test rolu modeli (Asama 25.8): acik projenin oyununda rastgele oynayan botlar (tools/bot_core.c). Editor kendini
// "--bot-worker IS_DOSYASI" ile isci olarak baslatir: isci projeyi acar, oyunu girisinden (betik ya da C DLL) kurar ve
// tohum araligini oynar; ciktisi bot_run ile ayni satirlardir (BEGIN/FIND/END/HEAT/CPU). Koordinator (editor) cikti
// dosyalarini her karede okur; isci coker ya da kapanirsa son BEGIN tohumu "crash" bulgusu olur ve kalan tohumlardan yeni
// isci baslar. Bitince isi haritalari <proje>/build/bots/heat_<oda>.png (seviye ekranindaki Isi bunu gosterir).
// Eksikler 13: kisilik (bot_styles.c; -1 karisik: her tohum baska kisilik), hedef ve en iyi rota, kapsama, oda basina sure,
// test kurallari (tests/rules.mag), donma denetimi: isci saniyede bir TICK yazar, susarsa durdurulur ve bulgu "hang" olur.
// Isciler kayitlarini <proje>/build/bots/isci_N icine yazar (kullanicinin kayitlari korunur; her denemeden once bosaltilir:
// bir denemenin kaydi oteki denemeyi degistirmez). Durdurulunca o ana kadar gelen isi, kapsama ve rota yazilir.
// Gerileme testleri: bulgu tek tikla <proje>/tests/bots.mag'e eklenir; "Hepsini dene" o tohumlari yeniden oynar.
#define ED_BOT_LANES 16
#define ED_BOT_FINDS 256
typedef struct {
    uint64_t seed;
    int step, steps, style;
    char kind[16], message[200], room[64], profile[72], goal[64]; // profile ve goal botun oyununu degistirir: yeniden oynatirken gerekir
} EdBotFinding;
typedef struct { // hedefe varan (ya da en uzaga giden) deneme
    uint64_t seed;
    int style, steps, count;
    char goal[64];
    BotPoint* point; // [BOT_ROUTE_LIMIT]
} EdBotRoute;
enum { ED_BOT_WALKS = 24, ED_WALK_POINTS = 240 };
typedef struct { // bir denemenin izi (seviye tuvalinde yuruyen bot)
    uint64_t seed;
    int style, found, every, count; // every: iki nokta arasindaki adim
    BotPoint point[ED_WALK_POINTS];
} EdBotWalk;
typedef struct {
    uint64_t next, last; // aralik: tohum; gerileme: ed_bots.seeds sirasi
    HANDLE process;
    wchar_t job[1100], out[1100];
    long long offset;
    uint64_t begun;
    bool open, started;
    char where[200]; // cokerse yeri (iscinin CRASH satiri)
    ULONGLONG heard, cpu; // son satirin ani ve iscinin o ana kadar harcadigi islemci zamani, ms (donma denetimi)
    int tick, style; // son bildirilen adim, oynanan kisilik
} EdBotLane;
static struct {
    bool running, regression;
    int trials, steps, workers;
    uint64_t base;
    char profile[72];
    int done, crashes;
    long long played;
    double cpu;
    ULONGLONG started;
    EdBotLane lane[ED_BOT_LANES];
    int lanes;
    EdBotFinding found[ED_BOT_FINDS];
    int found_count;
    EdBotWalk walk[ED_BOT_WALKS]; // son denemeler (halka)
    int walks;
    bool edges; // uc durumlarla
    uint64_t seeds[ED_BOT_FINDS];
    int seed_steps[ED_BOT_FINDS], seed_style[ED_BOT_FINDS], seed_result[ED_BOT_FINDS], seed_count; // sonuc: 0 bekliyor, 1 gecti, 2 bulgu surdu
    char seed_profile[ED_BOT_FINDS][72], seed_goal[ED_BOT_FINDS][64];
    int style, goals, hangs, runs; // style -1: karisik; runs: baslatilan kosu sayisi (ekranlarin onbellegi)
    char goal[64];
    bool draw; // arada bir kare de ciz
    EdBotRoute route;
    BotSeen* seen; // [BOT_SEEN_LIMIT] kapsama
    int seen_trials;
    BotPerf perf[BOT_HEAT_ROOMS];
    u32 heat[BOT_HEAT_ROOMS * BOT_HEAT_W * BOT_HEAT_H];
    int heat_w[BOT_HEAT_ROOMS], heat_h[BOT_HEAT_ROOMS];
    char status[240];
} ed_bots = {.trials = 40, .steps = 60 * 60, .workers = 4, .base = 1, .style = -1, .draw = true};
// Susan isci: sessizken bu kadar islemci harcadiysa donmustur (bitmeyen dongu). Saat tek basina olcu degil: bilgisayar
// doluyken dusuk oncelikli isci dakikalarca sira bekleyebilir. Hic islemci harcamadan bekleyen isci icin ust sinir ayri.
static int ed_bot_quiet_ms = 45000, ed_bot_wait_ms = 600000;
static DWORD ed_bot_priority = BELOW_NORMAL_PRIORITY_CLASS; // botlar oynarken editor akici kalsin (testler normal verir)
static ULONGLONG EdBotCpu(HANDLE process) { // iscinin harcadigi islemci zamani, ms
    FILETIME created, ended, kernel, user;
    if (!process || !GetProcessTimes(process, &created, &ended, &kernel, &user)) return 0;
    const ULARGE_INTEGER k = {.LowPart = kernel.dwLowDateTime, .HighPart = kernel.dwHighDateTime};
    const ULARGE_INTEGER u = {.LowPart = user.dwLowDateTime, .HighPart = user.dwHighDateTime};
    return (k.QuadPart + u.QuadPart) / 10000;
}
static int EdBotStyleOf(int style, uint64_t seed) { return BotCodeOk(style) ? style : (int)((seed + BOT_STYLES - 1) % BOT_STYLES); }
// Uc durumlarla: 7 hal 6 kisiligin ustune sirayla (42 tohumda butun eslesmeler).
static int EdBotCodeOf(int style, uint64_t seed, bool edges) {
    const int code = EdBotStyleOf(style, seed);
    return edges && !(code >> 4) ? code | (1 + (int)((seed + BOT_EDGES - 2) % (BOT_EDGES - 1))) << 4 : code;
}
static void EdIssueFound(const EdBotFinding* f, const char* source); // editor_issues.c
static void EdIssuesDone(bool finished);
static void EdBotsStatus(const char* text) { strncpy_s(ed_bots.status, sizeof(ed_bots.status), text, _TRUNCATE); }
static bool EdBotsPath(const wchar_t* tail, wchar_t* out) {
    wchar_t joined[1300];
    if (!mag_editor_root[0]) return false;
    swprintf_s(joined, 1300, L"%ls\\..\\%ls", mag_editor_root, tail);
    return GetFullPathNameW(joined, 1100, out, NULL) > 0;
}
static bool EdBotTold(const char* name, uint64_t seed) { // ortam degiskeni bu tohumu mu soyluyor (testler)
    char value[32] = "";
    size_t n = 0;
    return !getenv_s(&n, value, sizeof(value), name) && n > 1 && _strtoui64(value, NULL, 10) == seed;
}
// --- Isci ----------------------------------------------------------------------------------------------------------
// Is dosyasi (UTF-8): "manifest YOL" "out YOL" "home YOL" "steps N" "profile -|@settings.x" "style AD|mix" "goal KOSUL" "draw N",
// "range ILK SAYI" ya da "list T1:kisilik T2:kisilik ..."; profile ve goal kendinden sonraki tohumlara uygulanir ("-": yok).
// Cikti: BEGIN tohum kisilik | TICK adim | FIND/WARN tohum adim kisilik oda tur ileti | GOAL tohum adim kisilik sayi oda:x:y ... |
// SEE tur sayi anahtar | END tohum adim oda kullanim | HEAT ... | PERF oda adim us enuzun kare us enuzun | CPU sn | DONE.
static FILE* ed_bot_out; // iscinin cikti dosyasi
static void EdBotBeat(int step) {
    fprintf(ed_bot_out, "TICK %d\n", step);
    fflush(ed_bot_out);
}
static void EdBotFindLine(const char* word, uint64_t seed, const BotFinding* f) {
    char message[200];
    strcpy_s(message, sizeof(message), f->message);
    for (char* c = message; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    const char* room = BotRoomId(MAG_ROOM_BASE - Here());
    fprintf(ed_bot_out, "%s %llu %d %s %s %s %s\n", word, (unsigned long long)seed, f->step, BotStyleWord(BotStyleCode()), room[0] ? room : "-", f->kind, message);
}
static void EdBotClean(const wchar_t* folder) { // iscinin kayit klasoru: yalniz bizim build\\bots\\isci_N
    wchar_t find[1100], path[1400];
    static const wchar_t* const parts[3] = {L"", L"\\saves", L"\\crash"};
    for (int k = 0; k < 3; ++k) {
        WIN32_FIND_DATAW d;
        swprintf_s(find, 1100, L"%ls%ls\\*", folder, parts[k]);
        HANDLE h = FindFirstFileW(find, &d);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            swprintf_s(path, 1400, L"%ls%ls\\%ls", folder, parts[k], d.cFileName);
            DeleteFileW(path);
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
}
static void EdBotFlush(u32* cells, BotPerf* perf) { // isi ve sureler birikince (ve sonda); sonra sifirlanir
    for (int k = 0; k < BOT_HEAT_ROOMS; ++k) {
        if (bot_heat_w[k]) {
            u32* g = &cells[k * BOT_HEAT_W * BOT_HEAT_H];
            fprintf(ed_bot_out, "HEAT %d %d %d", k, bot_heat_w[k], bot_heat_h[k]);
            for (int c = 0; c < bot_heat_w[k] * bot_heat_h[k]; ++c) fprintf(ed_bot_out, " %u", g[c]);
            fputc('\n', ed_bot_out);
            memset(g, 0, sizeof(u32) * BOT_HEAT_W * BOT_HEAT_H);
        }
        if (perf[k].steps)
            fprintf(ed_bot_out, "PERF %d %d %.0f %.0f %d %.0f %.0f\n", k, perf[k].steps, perf[k].step_us, perf[k].step_max, perf[k].draws, perf[k].draw_us,
                    perf[k].draw_max);
        memset(&perf[k], 0, sizeof(perf[k]));
    }
    fflush(ed_bot_out);
}
static void EdBotCrashed(const wchar_t* report) { // cokme raporu yazildi: yeri koordinatore
    (void)report;
    if (!ed_bot_out) return;
    fprintf(ed_bot_out, "CRASH %.180s\n", mag_crash.where);
    fflush(ed_bot_out);
}
static int EdBotWorker(const wchar_t* job) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    static char text[65536];
    if (!EdRead(job, text, sizeof(text))) return 3;
    char manifest[1024] = "", out_path[1024] = "", home[1024] = "";
    int steps = 3600, style = BOT_MIXED;
    bool edges = false;
    static struct {
        char profile[72], goal[64];
    } plan[ED_BOT_FINDS + 1];
    int plans = 0;
    bool used = false; // su anki plana tohum verildi: sonraki profile/goal yeni plan acar
    static uint64_t seeds[8192];
    static signed char styles[8192];
    static short plan_of[8192];
    int count = 0;
    for (char* line = text; line && *line;) {
        char* end = strchr(line, '\n');
        if (end) *end = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[n - 1] = 0;
        if (!strncmp(line, "manifest ", 9)) strcpy_s(manifest, sizeof(manifest), line + 9);
        else if (!strncmp(line, "out ", 4)) strcpy_s(out_path, sizeof(out_path), line + 4);
        else if (!strncmp(line, "home ", 5)) strcpy_s(home, sizeof(home), line + 5);
        else if (!strncmp(line, "goal ", 5) || !strncmp(line, "profile ", 8)) {
            const char* value = strchr(line, ' ') + 1;
            if (used && plans < ED_BOT_FINDS) plan[plans + 1] = plan[plans], ++plans, used = false;
            if (!strcmp(value, "-")) value = "";
            if (line[0] == 'g') strncpy_s(plan[plans].goal, sizeof(plan[0].goal), value, _TRUNCATE);
            else strncpy_s(plan[plans].profile, sizeof(plan[0].profile), value, _TRUNCATE);
        }
        else if (!strncmp(line, "draw ", 5)) bot_draw_every = atoi(line + 5);
        else if (!strncmp(line, "style ", 6)) style = BotStyleByName(line + 6); // mix: -1
        else if (!strncmp(line, "edges ", 6)) edges = atoi(line + 6) != 0;
        else if (!strncmp(line, "steps ", 6)) steps = atoi(line + 6);
        else if (!strncmp(line, "range ", 6)) {
            unsigned long long first = 0;
            int k = 0;
            if (sscanf_s(line + 6, "%llu %d", &first, &k) == 2)
                for (int i = 0; i < k && count < 8192; ++i) {
                    used = true, plan_of[count] = (short)plans;
                    styles[count] = (signed char)EdBotCodeOf(style, first + (uint64_t)i, edges), seeds[count++] = first + (uint64_t)i;
                }
        } else if (!strncmp(line, "list ", 5)) {
            char* p = line + 5;
            while (*p && count < 8192) {
                char* e;
                unsigned long long s = _strtoui64(p, &e, 10);
                if (e == p) break;
                styles[count] = BOT_MIXED;
                if (*e == ':') styles[count] = (signed char)EdBotStyleOf((int)strtol(e + 1, &e, 10), 1);
                used = true, plan_of[count] = (short)plans;
                seeds[count++] = s;
                p = e;
            }
        }
        line = end ? end + 1 : NULL;
    }
    wchar_t wmanifest[1024], wout[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, manifest, -1, wmanifest, 1024) || !MultiByteToWideChar(CP_UTF8, 0, out_path, -1, wout, 1024)) return 3;
    FILE* out = NULL;
    out = _wfsopen(wout, L"ab", _SH_DENYNO); // koordinator yazilirken okur
    if (!out) return 3;
    wchar_t whome[1024] = L"";
    if (home[0] && MultiByteToWideChar(CP_UTF8, 0, home, -1, whome, 1024)) {
        CreateDirectoryW(whome, NULL);
        MagUserHome(whome);
    }
    bool ready = EdOpenProject(wmanifest);
    wchar_t reports[1100];
    ed_bot_out = out;
    if (ready && EdBotsPath(L"build\\bots\\cokme", reports) && wcslen(reports) < 900) { // coken tohumun raporu projede kalir
        MagCrashInstall(reports, Engine_CrashDetails, Engine_CrashFiles, EdBotCrashed);
    }
    mag_project = ed.project;
    int room = -1;
    for (int a = 0; a < ed.project.count && room < 0; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ROOM) room = a;
    // Odasiz oyun (kart/parti oyunu): betik ya da C girisi oda acmadan oynar; botlar tiklama alanlarina tiklar.
    ready = ready && (room >= 0 ? EdOpenRoom(room) : ed.entry != ED_ENTRY_PREVIEW || EdFail("Projede oda ya da oyun girişi yok"));
    if (ready && ed.entry == ED_ENTRY_C) ready = (EdDllFresh() || EdFail("C DLL derlenmemiş: önce Oynat ya da Derle")) && EdDllLoad();
    if (ready) MagSettingsOverride(plan[0].profile);
    ready = ready && EdPlay(1280, 720);
    if (!ready) {
        fprintf(out, "FAIL %s\n", ed.error[0] ? ed.error : "oyun kurulamadı");
        fclose(out);
        return 4;
    }
    static u32 cells[BOT_HEAT_ROOMS * BOT_HEAT_W * BOT_HEAT_H];
    static BotPerf perf[BOT_HEAT_ROOMS];
    static char rules[65536];
    wchar_t rules_path[1100];
    if (EdBotsPath(L"tests\\rules.mag", rules_path) && EdRead(rules_path, rules, sizeof(rules))) BotRulesRead(rules);
    bot_seen = calloc(BOT_SEEN_LIMIT, sizeof(*bot_seen));
    bot_heat = cells;
    bot_perf = perf;
    bot_beat = EdBotBeat;
    bot_no_history = true;
    int best = 0, planned = -1;
    ULONGLONG flushed = GetTickCount64();
    for (int i = 0; i < count; ++i) {
        BotStyleSet(styles[i]);
        if (planned != plan_of[i]) {
            planned = plan_of[i];
            MagSettingsOverride(plan[planned].profile);
            if (!BotGoalSet(plan[planned].goal)) fprintf(out, "FAIL hedef kosulu okunamadi: %s\n", plan[planned].goal);
        }
        if (whome[0]) EdBotClean(whome);
        fprintf(out, "BEGIN %llu %d\n", (unsigned long long)seeds[i], BotStyleCode());
        fflush(out);
        if (EdBotTold("MAG_BOT_HANG", seeds[i])) // denetim icin: bu denemede bilerek donar
            for (volatile int spin = 1; spin;) spin = 1;
        if (EdBotTold("MAG_BOT_WAIT", seeds[i])) Sleep(4000); // denetim icin: islemci bulamayan isci gibi bekler
        BotResult r;
        if (!BotTrial(seeds[i], steps, 0, &r, NULL, NULL)) {
            fprintf(out, "FAIL %llu oyun başlamadı: %.160s %.160s\n", (unsigned long long)seeds[i], MagScriptError(), Error());
            fflush(out);
            continue;
        }
        for (int k = 0; k < r.warnings; ++k) EdBotFindLine("WARN", seeds[i], &r.warning[k]);
        if (r.findings) EdBotFindLine("FIND", seeds[i], &r.finding);
        if (r.goal && (!best || r.goal < best)) {
            best = r.goal;
            fprintf(out, "GOAL %llu %d %d %d", (unsigned long long)seeds[i], r.goal, BotStyleCode(), bot_route_count);
            for (int k = 0; k < bot_route_count; ++k) fprintf(out, " %d:%d:%d", bot_route[k].room, bot_route[k].x, bot_route[k].y);
            fputc('\n', out);
        } else if (r.goal)
            fprintf(out, "GOAL %llu %d %d 0\n", (unsigned long long)seeds[i], r.goal, BotStyleCode());
        const int every = 1 + bot_route_count / ED_WALK_POINTS; // iz (seviye tuvalinde bot): seyrek noktalar
        fprintf(out, "WALK %llu %d %d %d", (unsigned long long)seeds[i], BotStyleCode(), r.findings, every * 15);
        for (int k = 0; k < bot_route_count; k += every) fprintf(out, " %d:%d:%d", bot_route[k].room, bot_route[k].x, bot_route[k].y);
        fputc('\n', out);
        for (int k = 0; bot_seen && k < BOT_SEEN_LIMIT; ++k)
            if (bot_seen[k].key[0]) fprintf(out, "SEE %d %d %s\n", bot_seen[k].kind, bot_seen[k].total, bot_seen[k].key);
        if (bot_seen) memset(bot_seen, 0, sizeof(*bot_seen) * BOT_SEEN_LIMIT);
        fprintf(out, "END %llu %d %d %d\n", (unsigned long long)seeds[i], r.steps, r.rooms, r.uses);
        fflush(out);
        if (GetTickCount64() - flushed > 4000) EdBotFlush(cells, perf), flushed = GetTickCount64();
    }
    EdBotFlush(cells, perf);
    FILETIME created, ended, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user)) {
        ULARGE_INTEGER k, u;
        k.LowPart = kernel.dwLowDateTime, k.HighPart = kernel.dwHighDateTime, u.LowPart = user.dwLowDateTime, u.HighPart = user.dwHighDateTime;
        fprintf(out, "CPU %.3f\n", (double)(k.QuadPart + u.QuadPart) / 1e7);
    }
    fprintf(out, "DONE\n");
    fclose(out);
    return 0;
}
// --- Koordinator ---------------------------------------------------------------------------------------------------
static bool EdBotsLaunch(int w) {
    EdBotLane* l = &ed_bots.lane[w];
    if (l->next >= l->last) return false;
    char manifest[1024], out[1024], home[1024] = "";
    wchar_t whome[1100], name[64];
    swprintf_s(name, 64, L"build\\bots\\isci_%d", w);
    WideCharToMultiByte(CP_UTF8, 0, ed_manifest_path, -1, manifest, sizeof(manifest), NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, l->out, -1, out, sizeof(out), NULL, NULL);
    if (EdBotsPath(name, whome) && wcslen(whome) < 700) WideCharToMultiByte(CP_UTF8, 0, whome, -1, home, sizeof(home), NULL, NULL);
    static char text[65536];
    size_t at = (size_t)snprintf(text, sizeof(text), "manifest %s\nout %s\nhome %s\nsteps %d\nstyle %s\nedges %d\ndraw %d\n", manifest, out, home, ed_bots.steps,
                                 BotCodeOk(ed_bots.style) ? BotStyleWord(ed_bots.style) : "mix", ed_bots.edges && !ed_bots.regression,
                                 ed_bots.draw ? 120 : 0);
    if (ed_bots.regression) {
        for (uint64_t i = l->next; i < l->last && at + 256 < sizeof(text); ++i)
            at += (size_t)snprintf(text + at, sizeof(text) - at, "profile %s\ngoal %s\nlist %llu:%d\n", ed_bots.seed_profile[i][0] ? ed_bots.seed_profile[i] : "-",
                                   ed_bots.seed_goal[i][0] ? ed_bots.seed_goal[i] : "-", (unsigned long long)ed_bots.seeds[i], ed_bots.seed_style[i]);
    } else
        snprintf(text + at, sizeof(text) - at, "profile %s\ngoal %s\nrange %llu %d\n", ed_bots.profile[0] ? ed_bots.profile : "-", ed_bots.goal[0] ? ed_bots.goal : "-",
                 (unsigned long long)l->next, (int)(l->last - l->next));
    FILE* f = NULL;
    if (_wfopen_s(&f, l->job, L"wb") || !f) return EdFail("Bot iş dosyası yazılamadı.");
    fputs(text, f);
    fclose(f);
    wchar_t exe[1100], command[2400];
    if (!GetModuleFileNameW(NULL, exe, 1100)) return false;
    swprintf_s(command, 2400, L"\"%ls\" --bot-worker \"%ls\"", exe, l->job);
    STARTUPINFOW si = {0};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {0};
    if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW | ed_bot_priority, NULL, NULL, &si, &pi))
        return EdFail("Bot işçisi başlatılamadı.");
    CloseHandle(pi.hThread);
    l->process = pi.hProcess;
    l->open = false;
    l->started = false; // ilk BEGIN gelince
    l->heard = GetTickCount64();
    l->cpu = 0;
    return true;
}
static bool EdBotsBegin(void) {
    if (!ed_manifest_path[0]) return EdFail("Önce proje aç.");
    if (EdDirty() && !EdSave()) return false; // isciler dosyadan okur
    if (ed.entry == ED_ENTRY_C && !EdDllFresh()) return EdFail("C oyunu derlenmemiş: önce kodu derle (Yazılımcı · Derle).");
    wchar_t dir[1100];
    if (!EdBotsPath(L"build", dir)) return EdFail("Proje yolu bulunamadı.");
    CreateDirectoryW(dir, NULL);
    wcscat_s(dir, 1100, L"\\bots");
    CreateDirectoryW(dir, NULL);
    ed_bots.done = ed_bots.crashes = 0;
    ed_bots.played = 0;
    ed_bots.cpu = 0;
    ed_bots.found_count = ed_bots.goals = ed_bots.hangs = 0;
    ++ed_bots.runs;
    if (!ed_bots.seen) ed_bots.seen = calloc(BOT_SEEN_LIMIT, sizeof(BotSeen));
    if (!ed_bots.route.point) ed_bots.route.point = calloc(BOT_ROUTE_LIMIT, sizeof(BotPoint));
    if (!ed_bots.seen || !ed_bots.route.point) return EdFail("Bellek yetmedi.");
    if (!ed_bots.regression) { // gerileme kosusu son olcumu silmez
        memset(ed_bots.seen, 0, sizeof(BotSeen) * BOT_SEEN_LIMIT);
        ed_bots.seen_trials = 0;
        memset(ed_bots.perf, 0, sizeof(ed_bots.perf));
        ed_bots.route.steps = ed_bots.route.count = ed_bots.walks = 0;
        strcpy_s(ed_bots.route.goal, sizeof(ed_bots.route.goal), ed_bots.goal);
    }
    memset(ed_bots.heat, 0, sizeof(ed_bots.heat));
    memset(ed_bots.heat_w, 0, sizeof(ed_bots.heat_w));
    memset(ed_bots.heat_h, 0, sizeof(ed_bots.heat_h));
    ed_bots.started = GetTickCount64();
    uint64_t total = ed_bots.regression ? (uint64_t)ed_bots.seed_count : (uint64_t)ed_bots.trials;
    int workers = ed_bots.workers < 1 ? 1 : ed_bots.workers > ED_BOT_LANES ? ED_BOT_LANES : ed_bots.workers;
    if ((uint64_t)workers > total) workers = (int)total;
    ed_bots.lanes = workers;
    uint64_t at = ed_bots.regression ? 0 : ed_bots.base, per = total / (uint64_t)workers, extra = total % (uint64_t)workers;
    for (int w = 0; w < workers; ++w) {
        EdBotLane* l = &ed_bots.lane[w];
        memset(l, 0, sizeof(*l));
        uint64_t n = per + ((uint64_t)w < extra);
        l->next = at, l->last = at + n;
        at += n;
        swprintf_s(l->job, 1100, L"%ls\\job_%d.txt", dir, w);
        swprintf_s(l->out, 1100, L"%ls\\out_%d.txt", dir, w);
        DeleteFileW(l->out);
        if (!EdBotsLaunch(w)) return false;
    }
    ed_bots.running = true;
    EdBotsStatus(ed_bots.regression ? "Gerileme testleri oynanıyor..." : "Botlar oynuyor...");
    return true;
}
static bool EdBotsStart(int trials, int seconds, int workers, uint64_t base, const char* profile) {
    if (ed_bots.running) return EdFail("Botlar zaten çalışıyor.");
    if (trials < 1 || trials > 5000 || seconds < 5 || seconds > 3600) return EdFail("Deneme 1..5000, süre 5..3600 sn.");
    ed_bots.regression = false;
    ed_bots.trials = trials, ed_bots.steps = seconds * 60, ed_bots.workers = workers, ed_bots.base = base;
    strcpy_s(ed_bots.profile, sizeof(ed_bots.profile), profile ? profile : "");
    return EdBotsBegin();
}
static void EdBotsFind(uint64_t seed, int step, int style, const char* room, const char* kind, const char* message) {
    EdBotFinding one = {.seed = seed, .step = step, .steps = ed_bots.steps, .style = style};
    strncpy_s(one.kind, sizeof(one.kind), kind, _TRUNCATE);
    strncpy_s(one.message, sizeof(one.message), message, _TRUNCATE);
    strncpy_s(one.room, sizeof(one.room), strcmp(room, "-") ? room : "", _TRUNCATE);
    strcpy_s(one.profile, sizeof(one.profile), ed_bots.profile);
    strcpy_s(one.goal, sizeof(one.goal), ed_bots.goal);
    if (ed_bots.regression) {
        one.profile[0] = one.goal[0] = 0;
        for (int i = 0; i < ed_bots.seed_count; ++i)
            if (ed_bots.seeds[i] == seed && ed_bots.seed_style[i] == style) {
                if (strcmp(kind, "warning")) ed_bots.seed_result[i] = 2;
                strcpy_s(one.profile, sizeof(one.profile), ed_bots.seed_profile[i]);
                strcpy_s(one.goal, sizeof(one.goal), ed_bots.seed_goal[i]);
            }
    }
    EdIssueFound(&one, "bot"); // kalici hata kaydi (editor_issues.c)
    if (ed_bots.found_count < ED_BOT_FINDS) ed_bots.found[ed_bots.found_count++] = one;
}
// "TOHUM KOD BULGU ARALIK oda:x:y ...": son izler halkada durur.
static void EdBotWalkRead(char* p) {
    EdBotWalk* w = &ed_bots.walk[ed_bots.walks % ED_BOT_WALKS];
    w->seed = _strtoui64(p, &p, 10);
    w->style = (int)strtol(p, &p, 10), w->found = (int)strtol(p, &p, 10), w->every = (int)strtol(p, &p, 10), w->count = 0;
    while (*p == ' ' && w->count < ED_WALK_POINTS) {
        BotPoint at = {0};
        at.room = (short)strtol(p, &p, 10);
        if (*p == ':') at.x = (short)strtol(p + 1, &p, 10);
        if (*p == ':') at.y = (short)strtol(p + 1, &p, 10);
        w->point[w->count++] = at;
    }
    if (w->count > 1 && w->every > 0) ++ed_bots.walks;
}
// Iscinin yeni satirlari.
static void EdBotsLine(EdBotLane* l, char* line) {
    unsigned long long s = 0;
    l->heard = GetTickCount64();
    l->cpu = EdBotCpu(l->process);
    if (!strncmp(line, "BEGIN ", 6)) {
        char* p = line + 6;
        l->begun = _strtoui64(p, &p, 10), l->style = (int)strtol(p, NULL, 10), l->open = l->started = true, l->tick = 0;
    } else if (!strncmp(line, "TICK ", 5)) l->tick = atoi(line + 5);
    else if (!strncmp(line, "CRASH ", 6)) strncpy_s(l->where, sizeof(l->where), line + 6, _TRUNCATE);
    else if (!strncmp(line, "FIND ", 5) || !strncmp(line, "WARN ", 5)) {
        int step = 0, used = 0;
        char kind[16] = "", style[16] = "", room[64] = "";
        if (sscanf_s(line + 5, "%llu %d %15s %63s %15s %n", &s, &step, style, (unsigned)sizeof(style), room, (unsigned)sizeof(room), kind, (unsigned)sizeof(kind), &used) >= 5)
            EdBotsFind(s, step, BotStyleByName(style), room, kind, line + 5 + used);
    } else if (!strncmp(line, "GOAL ", 5)) {
        char* p = line + 5;
        s = _strtoui64(p, &p, 10);
        const int steps = (int)strtol(p, &p, 10), style = (int)strtol(p, &p, 10), n = (int)strtol(p, &p, 10);
        EdBotRoute* best = &ed_bots.route;
        ++ed_bots.goals;
        if (!ed_bots.regression && n > 0 && n <= BOT_ROUTE_LIMIT && (!best->steps || steps < best->steps || (steps == best->steps && s < best->seed))) {
            best->seed = s, best->style = style, best->steps = steps, best->count = 0;
            for (int i = 0; i < n; ++i) {
                BotPoint at = {0};
                at.room = (short)strtol(p, &p, 10);
                if (*p == ':') at.x = (short)strtol(p + 1, &p, 10);
                if (*p == ':') at.y = (short)strtol(p + 1, &p, 10);
                best->point[best->count++] = at;
            }
        }
    } else if (!strncmp(line, "WALK ", 5)) {
        if (!ed_bots.regression) EdBotWalkRead(line + 5);
    } else if (!strncmp(line, "SEE ", 4)) {
        char* p = line + 4;
        const int kind = (int)strtol(p, &p, 10), total = (int)strtol(p, &p, 10);
        if (!ed_bots.regression && kind >= 0 && kind < BOT_SEE_KINDS && *p == ' ' && p[1]) {
            BotSeen* seen = BotSeenAt(ed_bots.seen, kind, p + 1, true);
            if (seen) ++seen->trials, seen->total += total;
        }
    } else if (!strncmp(line, "PERF ", 5)) {
        int room = 0, steps = 0, draws = 0;
        double us = 0, most = 0, draw = 0, draw_most = 0;
        if (!ed_bots.regression && sscanf_s(line + 5, "%d %d %lf %lf %d %lf %lf", &room, &steps, &us, &most, &draws, &draw, &draw_most) == 7 && room >= 0 && room < BOT_HEAT_ROOMS) {
            BotPerf* perf = &ed_bots.perf[room];
            perf->steps += steps, perf->step_us += us, perf->draws += draws, perf->draw_us += draw;
            if (most > perf->step_max) perf->step_max = most;
            if (draw_most > perf->draw_max) perf->draw_max = draw_most;
        }
    } else if (!strncmp(line, "END ", 4)) {
        int steps = 0, rooms = 0, uses = 0;
        if (sscanf_s(line + 4, "%llu %d %d %d", &s, &steps, &rooms, &uses) == 4) {
            ++ed_bots.done, ed_bots.played += steps, l->open = false;
            if (!ed_bots.regression) ++ed_bots.seen_trials;
            if (ed_bots.regression) {
                for (int i = 0; i < ed_bots.seed_count; ++i)
                    if (ed_bots.seeds[i] == s && ed_bots.seed_style[i] == l->style && !ed_bots.seed_result[i]) ed_bots.seed_result[i] = 1;
                ++l->next; // liste sirasi
            } else
                l->next = s + 1;
        }
    } else if (!strncmp(line, "HEAT ", 5)) {
        char* p = line + 5;
        int room = (int)strtol(p, &p, 10), w = (int)strtol(p, &p, 10), h = (int)strtol(p, &p, 10);
        if (room >= 0 && room < BOT_HEAT_ROOMS && w > 0 && w <= BOT_HEAT_W && h > 0 && h <= BOT_HEAT_H) {
            u32* g = &ed_bots.heat[room * BOT_HEAT_W * BOT_HEAT_H];
            if (ed_bots.heat_w[room] != w || ed_bots.heat_h[room] != h) memset(g, 0, sizeof(u32) * BOT_HEAT_W * BOT_HEAT_H);
            ed_bots.heat_w[room] = w, ed_bots.heat_h[room] = h;
            for (int k = 0; k < w * h; ++k) g[k] += (u32)strtoul(p, &p, 10);
        }
    } else if (!strncmp(line, "CPU ", 4))
        ed_bots.cpu += atof(line + 4);
    else if (!strncmp(line, "FAIL ", 5)) {
        char m[240];
        snprintf(m, sizeof(m), "İşçi: %.220s", line + 5);
        EdBotsStatus(m);
    }
}
static void EdBotsRead(EdBotLane* l) {
    FILE* f = _wfsopen(l->out, L"rb", _SH_DENYNO);
    if (!f) return;
    _fseeki64(f, 0, SEEK_END);
    long long size = _ftelli64(f);
    if (size > l->offset) {
        size_t n = (size_t)(size - l->offset);
        char* data = malloc(n + 1);
        _fseeki64(f, l->offset, SEEK_SET);
        if (data && fread(data, 1, n, f) == n) {
            data[n] = 0;
            char* last = strrchr(data, '\n');
            if (last) {
                *last = 0;
                l->offset += (long long)(last - data) + 1;
                for (char* line = data; line;) {
                    char* end = strchr(line, '\n');
                    if (end) *end = 0;
                    EdBotsLine(l, line);
                    line = end ? end + 1 : NULL;
                }
            }
        }
        free(data);
    }
    fclose(f);
}
// Isi haritasi PNG: hucre 8 piksel, hic gidilmemis koyu, logaritmik mavi -> yesil -> sari -> kirmizi (bot_run ile ayni).
static u32 EdBotsHeatColor(u32 v, u32 peak) {
    if (!v) return 0x202428;
    double t = log((double)v + 1.0) / log((double)peak + 1.0);
    int r = (int)(t < 0.5 ? 0 : (t - 0.5) * 2 * 255), g = (int)(t < 0.5 ? t * 2 * 255 : 255 - (t - 0.5) * 2 * 155), b = (int)(t < 0.5 ? 255 * (1 - t * 2) : 0);
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}
static int EdBotsRoomAsset(int ordinal) {
    for (int a = 0, k = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ROOM && k++ == ordinal) return a;
    return -1;
}
static int EdBotsHeatImages(void) {
    int written = 0;
    static u32 image[BOT_HEAT_W * 8 * BOT_HEAT_H * 8];
    for (int room = 0; room < BOT_HEAT_ROOMS; ++room) {
        int w = ed_bots.heat_w[room], h = ed_bots.heat_h[room], asset = EdBotsRoomAsset(room);
        if (!w || asset < 0) continue;
        const u32* g = &ed_bots.heat[room * BOT_HEAT_W * BOT_HEAT_H];
        u32 peak = 1;
        for (int k = 0; k < w * h; ++k) peak = g[k] > peak ? g[k] : peak;
        int iw = w * 8, ih = h * 8;
        for (int y = 0; y < ih; ++y)
            for (int x = 0; x < iw; ++x) {
                u32 c = EdBotsHeatColor(g[(y / 8) * w + x / 8], peak);
                if (x % 8 == 0 || y % 8 == 0) c = ((c >> 1) & 0x7F7F7F) + 0x101010;
                image[y * iw + x] = c | 0xFF000000u;
            }
        wchar_t name[200], path[1100];
        swprintf_s(name, 200, L"build\\bots\\heat_%hs.png", ed.project.entries[asset].id);
        if (EdBotsPath(name, path) && AseSavePng(path, image, iw, ih)) ++written;
    }
    return written;
}
// Kapsama ve rota dosyalari (build/bots/coverage.txt, route.txt): editor kapanip acilinca da durur.
static void EdBotsSave(void) {
    wchar_t path[1100];
    FILE* f = NULL;
    if (ed_bots.regression || !ed_bots.seen) return;
    if (EdBotsPath(L"build\\bots\\coverage.txt", path) && !_wfopen_s(&f, path, L"wb") && f) {
        fprintf(f, "MAG_BOTS 1 %d\n", ed_bots.seen_trials);
        for (int i = 0; i < BOT_SEEN_LIMIT; ++i)
            if (ed_bots.seen[i].key[0]) fprintf(f, "SEE %s %d %d %s\n", bot_see_words[ed_bots.seen[i].kind], ed_bots.seen[i].trials, ed_bots.seen[i].total, ed_bots.seen[i].key);
        for (int k = 0; k < BOT_HEAT_ROOMS; ++k) {
            const BotPerf* p = &ed_bots.perf[k];
            const int asset = EdBotsRoomAsset(k);
            if (p->steps && asset >= 0)
                fprintf(f, "PERF %s %d %.0f %.0f %d %.0f %.0f\n", ed.project.entries[asset].id, p->steps, p->step_us, p->step_max, p->draws, p->draw_us, p->draw_max);
        }
        fclose(f);
    }
    f = NULL;
    const EdBotRoute* r = &ed_bots.route;
    if (r->count && EdBotsPath(L"build\\bots\\route.txt", path) && !_wfopen_s(&f, path, L"wb") && f) {
        fprintf(f, "MAG_ROUTE 1\nseed %llu\nstyle %s\nsteps %d\ngoal %s\n", (unsigned long long)r->seed, BotStyleWord(r->style), r->steps, r->goal);
        for (int i = 0; i < r->count; ++i) {
            const int asset = EdBotsRoomAsset(r->point[i].room);
            fprintf(f, "at %s %d %d\n", asset >= 0 ? ed.project.entries[asset].id : "-", r->point[i].x, r->point[i].y);
        }
        fclose(f);
    }
    f = NULL;
    if (ed_bots.walks && EdBotsPath(L"build\\bots\\walks.txt", path) && !_wfopen_s(&f, path, L"wb") && f) {
        const int n = ed_bots.walks < ED_BOT_WALKS ? ed_bots.walks : ED_BOT_WALKS;
        fprintf(f, "MAG_WALKS 1 %d\n", ed.project.count); // icerik sayisi degistiyse oda numaralari guvenilmez
        for (int i = 0; i < n; ++i) {
            const EdBotWalk* w = &ed_bots.walk[i];
            fprintf(f, "%llu %d %d %d", (unsigned long long)w->seed, w->style, w->found, w->every);
            for (int k = 0; k < w->count; ++k) fprintf(f, " %d:%d:%d", w->point[k].room, w->point[k].x, w->point[k].y);
            fputc('\n', f);
        }
        fclose(f);
    }
}
static int EdBotsRoomOrdinal(const char* id) {
    for (int a = 0, k = 0; a < ed.project.count; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ROOM) {
            if (!strcmp(ed.project.entries[a].id, id)) return k;
            ++k;
        }
    return -1;
}
static bool EdBotsLoad(void) { // proje acilinca (ekranlar ister): son kosunun kapsamasi ve rotasi
    static wchar_t loaded[1024];
    if (ed_bots.running || !wcscmp(loaded, ed_manifest_path)) return false;
    wcscpy_s(loaded, 1024, ed_manifest_path);
    if (!ed_bots.seen) ed_bots.seen = calloc(BOT_SEEN_LIMIT, sizeof(BotSeen));
    if (!ed_bots.route.point) ed_bots.route.point = calloc(BOT_ROUTE_LIMIT, sizeof(BotPoint));
    if (!ed_bots.seen || !ed_bots.route.point) return false;
    memset(ed_bots.seen, 0, sizeof(BotSeen) * BOT_SEEN_LIMIT);
    memset(ed_bots.perf, 0, sizeof(ed_bots.perf));
    memset(ed_bots.heat, 0, sizeof(ed_bots.heat));
    memset(ed_bots.heat_w, 0, sizeof(ed_bots.heat_w));
    ed_bots.seen_trials = ed_bots.route.count = ed_bots.route.steps = ed_bots.found_count = ed_bots.done = 0;
    ed_bots.status[0] = 0;
    ++ed_bots.runs;
    wchar_t path[1100];
    FILE* f = NULL;
    char line[400];
    if (EdBotsPath(L"build\\bots\\coverage.txt", path) && !_wfopen_s(&f, path, L"rb") && f) {
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = 0;
            char word[16] = "", key[116] = "";
            int trials = 0, total = 0;
            BotPerf p = {0};
            if (sscanf_s(line, "MAG_BOTS 1 %d", &trials) == 1) ed_bots.seen_trials = trials;
            else if (sscanf_s(line, "SEE %15s %d %d %115s", word, (unsigned)sizeof(word), &trials, &total, key, (unsigned)sizeof(key)) == 4) {
                for (int k = 0; k < BOT_SEE_KINDS; ++k) {
                    BotSeen* seen = strcmp(word, bot_see_words[k]) ? NULL : BotSeenAt(ed_bots.seen, k, key, true);
                    if (seen) seen->trials = trials, seen->total = total;
                }
            } else if (sscanf_s(line, "PERF %115s %d %lf %lf %d %lf %lf", key, (unsigned)sizeof(key), &p.steps, &p.step_us, &p.step_max, &p.draws, &p.draw_us, &p.draw_max) == 7) {
                const int room = EdBotsRoomOrdinal(key);
                if (room >= 0 && room < BOT_HEAT_ROOMS) ed_bots.perf[room] = p;
            }
        }
        fclose(f);
    }
    f = NULL;
    EdBotRoute* r = &ed_bots.route;
    if (EdBotsPath(L"build\\bots\\route.txt", path) && !_wfopen_s(&f, path, L"rb") && f) {
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = 0;
            char id[80] = "";
            int x = 0, y = 0;
            if (!strncmp(line, "seed ", 5)) r->seed = _strtoui64(line + 5, NULL, 10);
            else if (!strncmp(line, "style ", 6)) r->style = EdBotStyleOf(BotStyleByName(line + 6), 1);
            else if (!strncmp(line, "steps ", 6)) r->steps = atoi(line + 6);
            else if (!strncmp(line, "goal ", 5)) strncpy_s(r->goal, sizeof(r->goal), line + 5, _TRUNCATE);
            else if (sscanf_s(line, "at %79s %d %d", id, (unsigned)sizeof(id), &x, &y) == 3 && r->count < BOT_ROUTE_LIMIT)
                r->point[r->count++] = (BotPoint){(short)EdBotsRoomOrdinal(id), (short)x, (short)y};
        }
        fclose(f);
    }
    f = NULL;
    ed_bots.walks = 0;
    if (EdBotsPath(L"build\\bots\\walks.txt", path) && !_wfopen_s(&f, path, L"rb") && f) {
        static char row[8192];
        int entries = 0;
        if (fgets(row, sizeof(row), f) && sscanf_s(row, "MAG_WALKS 1 %d", &entries) == 1 && entries == ed.project.count)
            while (fgets(row, sizeof(row), f)) EdBotWalkRead(row);
        fclose(f);
    }
    return true;
}
static void EdBotsStop(void) { // o ana kadar gelen isi, kapsama ve rota kalir
    if (!ed_bots.running) return;
    for (int w = 0; w < ed_bots.lanes; ++w)
        if (ed_bots.lane[w].process) {
            TerminateProcess(ed_bots.lane[w].process, 1);
            (void)WaitForSingleObject(ed_bots.lane[w].process, 2000);
            EdBotsRead(&ed_bots.lane[w]);
            CloseHandle(ed_bots.lane[w].process);
            ed_bots.lane[w].process = NULL;
        }
    ed_bots.running = false;
    (void)EdBotsHeatImages();
    EdBotsSave();
    EdIssuesDone(false);
    EdBotsStatus("Durduruldu: oynanan kısmın sonuçları duruyor.");
}
// Her karede: yeni satirlar, biten/coken/donan isciler, bitis. Donus: bir sey degisti.
static bool EdBotsPoll(void) {
    if (!ed_bots.running) return false;
    bool alive = false;
    for (int w = 0; w < ed_bots.lanes; ++w) {
        EdBotLane* l = &ed_bots.lane[w];
        if (!l->process) continue;
        EdBotsRead(l);
        bool hung = false;
        if (WaitForSingleObject(l->process, 0) == WAIT_TIMEOUT) {
            if (EdBotCpu(l->process) - l->cpu < (ULONGLONG)ed_bot_quiet_ms && GetTickCount64() - l->heard < (ULONGLONG)ed_bot_wait_ms) {
                alive = true;
                continue;
            }
            hung = l->open; // sustu: oyun bir adimda takildi (sonsuz dongu)
            TerminateProcess(l->process, 1);
            (void)WaitForSingleObject(l->process, 2000);
            if (!hung) EdBotsStatus("İşçi: başlamadı (ses yok).");
        }
        DWORD code = 0;
        GetExitCodeProcess(l->process, &code);
        CloseHandle(l->process);
        l->process = NULL;
        EdBotsRead(l);
        if (l->open) { // cokme: tohum bulgu olur, kalanlardan yeni isci
            ++ed_bots.done;
            ++*(hung ? &ed_bots.hangs : &ed_bots.crashes);
            char m[300];
            if (hung) snprintf(m, sizeof(m), "oyun dondu: %.1f. saniyeden sonra bir adım bitmedi (bitmeyen döngü?)", (double)l->tick / 60.0);
            else snprintf(m, sizeof(m), "oyun çöktü%s%s (0x%lX; rapor build\\bots\\cokme)", l->where[0] ? ": " : "", l->where, (unsigned long)code);
            l->where[0] = 0;
            EdBotsFind(l->begun, l->tick, l->style, "", hung ? "hang" : "crash", m);
            l->open = false;
            if (ed_bots.regression)
                ++l->next;
            else
                l->next = l->begun + 1;
            l->offset = 0;
            DeleteFileW(l->out);
            if (EdBotsLaunch(w)) alive = true;
        } else if (code && l->next < l->last && !ed_bots.status[0])
            EdBotsStatus("Bot işçisi başlayamadı.");
    }
    if (!alive) {
        ed_bots.running = false;
        int images = EdBotsHeatImages();
        EdBotsSave();
        EdIssuesDone(true);
        char m[240];
        double minutes = (double)ed_bots.played / 3600.0;
        if (ed_bots.regression) {
            int pass = 0;
            for (int i = 0; i < ed_bots.seed_count; ++i) pass += ed_bots.seed_result[i] == 1;
            snprintf(m, sizeof(m), "Gerileme: %d/%d geçti.", pass, ed_bots.seed_count);
        } else
            snprintf(m, sizeof(m), "Bitti: %d deneme, %.1f dk oyun, %d bulgu, %d çökme%s, %d ısı haritası.", ed_bots.done, minutes, ed_bots.found_count,
                     ed_bots.crashes, ed_bots.hangs ? ", DONMA VAR" : "", images);
        if (!strstr(ed_bots.status, "İşçi:")) EdBotsStatus(m);
    }
    return true;
}
// --- Gerileme testleri (tests/bots.mag): "seed T steps N [style AD] [profile @settings.x] [goal KOSUL] kind K mesaj" --------
static int EdBotRegressionLoad(EdBotFinding* out, int cap) {
    wchar_t path[1100];
    static char text[65536];
    if (!EdBotsPath(L"tests\\bots.mag", path) || !EdRead(path, text, sizeof(text))) return 0;
    int n = 0;
    for (char* line = text; line && *line && n < cap;) {
        char* end = strchr(line, '\n');
        if (end) *end = 0;
        unsigned long long s;
        int steps = 0, used = 0, more = 0;
        char kind[16] = "", key[12] = "", value[72] = "";
        EdBotFinding row = {0}; // eski satir (style yok): karisik bot
        if (sscanf_s(line, "seed %llu steps %d %n", &s, &steps, &used) >= 2 && used) {
            const char* p = line + used;
            while (!kind[0] && sscanf_s(p, "%11s %71s %n", key, (unsigned)sizeof(key), value, (unsigned)sizeof(value), &more) >= 2) {
                p += more ? more : (int)strlen(p);
                if (!strcmp(key, "style")) row.style = EdBotStyleOf(BotStyleByName(value), 1);
                else if (!strcmp(key, "profile")) strcpy_s(row.profile, sizeof(row.profile), value);
                else if (!strcmp(key, "goal")) strncpy_s(row.goal, sizeof(row.goal), value, _TRUNCATE);
                else if (!strcmp(key, "kind")) strncpy_s(kind, sizeof(kind), value, _TRUNCATE);
                else break;
                more = 0;
            }
            used = (int)(p - line);
        }
        if (kind[0]) {
            out[n] = row;
            out[n].seed = s, out[n].steps = steps;
            strcpy_s(out[n].kind, sizeof(out[n].kind), kind);
            strncpy_s(out[n].message, sizeof(out[n].message), used ? line + used : "", _TRUNCATE);
            size_t k = strlen(out[n].message);
            while (k && (out[n].message[k - 1] == '\r' || out[n].message[k - 1] == ' ')) out[n].message[--k] = 0;
            ++n;
        }
        line = end ? end + 1 : NULL;
    }
    return n;
}
static bool EdBotRegressionWrite(const EdBotFinding* list, int n) {
    wchar_t path[1100], dir[1100];
    if (!EdBotsPath(L"tests", dir) || !EdBotsPath(L"tests\\bots.mag", path)) return EdFail("Proje yolu bulunamadı.");
    CreateDirectoryW(dir, NULL);
    static char text[65536];
    size_t at = (size_t)snprintf(text, sizeof(text), "# Bot gerileme testleri (Test rolu): bu tohumlar bir zaman bulgu verdi; tekrar oynanir, bulgu olmamali.\n");
    for (int i = 0; i < n && at < sizeof(text); ++i)
        at += (size_t)snprintf(text + at, sizeof(text) - at, "seed %llu steps %d style %s%s%s%s%s kind %s %s\n", (unsigned long long)list[i].seed, list[i].steps,
                               BotStyleWord(list[i].style), list[i].profile[0] ? " profile " : "", list[i].profile, list[i].goal[0] ? " goal " : "",
                               list[i].goal, list[i].kind, list[i].message);
    if (at >= sizeof(text)) return EdFail("Gerileme testleri çok uzun: eskileri çıkar.");
    return EdWriteQuiet(path, text) || EdFail("tests/bots.mag yazılamadı.");
}
static bool EdBotRegressionAdd(const EdBotFinding* f) {
    static EdBotFinding list[ED_BOT_FINDS];
    int n = EdBotRegressionLoad(list, ED_BOT_FINDS);
    for (int i = 0; i < n; ++i)
        if (list[i].seed == f->seed && list[i].style == f->style) return EdFail("Bu tohum zaten testlerde.");
    if (n >= ED_BOT_FINDS) return EdFail("En çok 256 test.");
    list[n] = *f;
    if (list[n].steps < f->step + 600) list[n].steps = f->step + 600; // bulgunun anini da oynar
    return EdBotRegressionWrite(list, n + 1);
}
static bool EdBotRegressionRemove(uint64_t seed, int style) {
    static EdBotFinding list[ED_BOT_FINDS];
    int n = EdBotRegressionLoad(list, ED_BOT_FINDS), k = 0;
    for (int i = 0; i < n; ++i)
        if (list[i].seed != seed || list[i].style != style) list[k++] = list[i];
    return k == n ? EdFail("Bu tohum testlerde yok.") : EdBotRegressionWrite(list, k);
}
static bool EdBotRegressionRun(void) {
    if (ed_bots.running) return EdFail("Botlar zaten çalışıyor.");
    static EdBotFinding list[ED_BOT_FINDS];
    int n = EdBotRegressionLoad(list, ED_BOT_FINDS);
    if (!n) return EdFail("Gerileme testi yok: bir bulguyu '+ Teste ekle' ile ekle.");
    ed_bots.regression = true;
    ed_bots.seed_count = n;
    ed_bots.steps = 0;
    for (int i = 0; i < n; ++i) {
        ed_bots.seeds[i] = list[i].seed, ed_bots.seed_style[i] = list[i].style, ed_bots.seed_steps[i] = list[i].steps, ed_bots.seed_result[i] = 0;
        strcpy_s(ed_bots.seed_profile[i], sizeof(ed_bots.seed_profile[i]), list[i].profile);
        strcpy_s(ed_bots.seed_goal[i], sizeof(ed_bots.seed_goal[i]), list[i].goal);
        if (list[i].steps > ed_bots.steps) ed_bots.steps = list[i].steps;
    }
    return EdBotsBegin();
}
