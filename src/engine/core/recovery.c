// Kaza kurtarma: oyun cokerse ya da birden kapanirsa (elektrik, gorev yoneticisi) oyuncu kaldigi yerden surer.
// Oyun penceresi (win32_main.c) sakin anlarda 30 saniyede bir ilerlemeyi adlarla yazar: <exe>\crash\devam.magkayit
// (bicim save_portable.c). Duzgun cikista dosya silinir; acilista duruyorsa oyun duzgun kapanmamistir ve oyuncuya sorulur.
// Durum degil: geri sarmaya ve kayda girmez, simulasyonu etkilemez. Editor onizlemesi, botlar ve testler yazmaz.
#define MAG_RECOVERY_SECONDS 30
static struct {
    bool allowed, failed;
    HANDLE lock; // ayni klasorden ikinci pencere kaza kaydina dokunmaz
    wchar_t folder[900], path[1000];
    uint64_t written; // son yazilan adim
    int writes;
    char* offered; // acilista bulunan ilerleme (oyuncu evet derse yuklenir)
} mag_recovery;
// Yazmaya uygun an: olay, konusma, ara sahne, gecis ya da ekran yarim degil; oyuncu hayatta.
static bool MagRecoveryCalm(void) {
    if (!mag_started || mag_history_replaying || mag_save_replaying || mag_time_seeking || SaveBusy() || StoryBusy())
        return false;
    if (!mag_player.active || mag_room_pending || mag_cutscene || mag_screen.count || mag_dialog[0] || Talking() || mag_mini >= 0)
        return false;
    if (mag_combat_enabled && mag_health <= 0) return false;
    for (int i = 0; i < ML_FIBERS; ++i)
        if (mag_script_state.fibers[i].function >= 0) return false;
    return true;
}
static bool MagRecoveryWrite(const wchar_t* path) {
    size_t bytes = 0;
    char* text = MagPortableWrite(&bytes);
    if (!text) return false;
    wchar_t temporary[1100];
    swprintf_s(temporary, 1100, L"%ls.tmp", path);
    FILE* f = NULL;
    bool ok = !_wfopen_s(&f, temporary, L"wb") && f && fwrite(text, 1, bytes, f) == bytes;
    if (f) ok = !fclose(f) && ok;
    free(text);
    return ok && MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING);
}
// Yazilabilir rapor klasoru: exe'nin yani, olmazsa %LOCALAPPDATA%\MagEngine\crash\<exe adi>.
static bool MagRecoveryFolder(wchar_t* out, size_t cap) {
    wchar_t exe[1024], local[600];
    DWORD n = MagUserFile(exe, 1024);
    wchar_t* slash = n && n < 1024 ? wcsrchr(exe, L'\\') : NULL;
    if (!slash) return false;
    wchar_t name[128];
    wcsncpy_s(name, 128, slash + 1, _TRUNCATE);
    slash[1] = 0;
    if (swprintf_s(out, cap, L"%lscrash", exe) < 0) return false;
    if (CreateDirectoryW(out, NULL) || GetLastError() == ERROR_ALREADY_EXISTS) {
        wchar_t probe[1024];
        swprintf_s(probe, 1024, L"%ls\\yaz.tmp", out);
        HANDLE h = CreateFileW(probe, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            return true;
        }
    }
    n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 600);
    if (!n || n >= 600) return false;
    swprintf_s(out, cap, L"%ls\\MagEngine", local);
    CreateDirectoryW(out, NULL);
    swprintf_s(out, cap, L"%ls\\MagEngine\\crash", local);
    CreateDirectoryW(out, NULL);
    swprintf_s(out, cap, L"%ls\\MagEngine\\crash\\%ls", local, name);
    return CreateDirectoryW(out, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}
// Acilista bir kez. Donus: gecen oturumdan kalan ilerlemenin saati ("20:31") ya da NULL; soru pencerenin isidir.
const char* Engine_RecoveryBegin(const wchar_t* folder) {
    static char when[32];
    memset(&mag_recovery, 0, sizeof(mag_recovery));
    if (!folder || wcscpy_s(mag_recovery.folder, 900, folder) ||
        swprintf_s(mag_recovery.path, 1000, L"%ls\\devam.magkayit", folder) < 0)
        return NULL;
    uint64_t hash = UINT64_C(14695981039346656037);
    for (const wchar_t* c = folder; *c; ++c) {
        wchar_t lower = (wchar_t)towlower(*c);
        MagTraceHash(&hash, &lower, sizeof(lower));
    }
    wchar_t name[64];
    swprintf_s(name, 64, L"MagEngineRecovery-%016llX", (unsigned long long)hash);
    mag_recovery.lock = CreateMutexW(NULL, FALSE, name);
    if (!mag_recovery.lock || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (mag_recovery.lock) CloseHandle(mag_recovery.lock);
        mag_recovery.lock = NULL;
        return NULL;
    }
    mag_recovery.allowed = true;
    WIN32_FILE_ATTRIBUTE_DATA info;
    FILE* f = NULL;
    if (!GetFileAttributesExW(mag_recovery.path, GetFileExInfoStandard, &info) || info.nFileSizeHigh ||
        info.nFileSizeLow > MAG_PORTABLE_MAX || _wfopen_s(&f, mag_recovery.path, L"rb") || !f)
        return NULL;
    size_t size = info.nFileSizeLow;
    mag_recovery.offered = malloc(size + 1);
    bool ok = mag_recovery.offered && fread(mag_recovery.offered, 1, size, f) == size;
    fclose(f);
    if (ok) mag_recovery.offered[size] = 0;
    // Yarim ya da bozuk dosya onerilmez.
    if (!ok || strncmp(mag_recovery.offered, "MAGSAVE 1\n", 10) || size < 16 ||
        strcmp(mag_recovery.offered + size - 4, "end\n")) {
        Engine_RecoveryAnswer(false);
        return NULL;
    }
    FILETIME local;
    SYSTEMTIME t = {0};
    (void)FileTimeToLocalFileTime(&info.ftLastWriteTime, &local);
    (void)FileTimeToSystemTime(&local, &t);
    sprintf_s(when, sizeof(when), "%02u.%02u.%04u %02u:%02u", t.wDay, t.wMonth, t.wYear, t.wHour, t.wMinute);
    return when;
}
void Engine_RecoveryAnswer(bool resume) {
    if (resume) return;
    free(mag_recovery.offered);
    mag_recovery.offered = NULL;
    if (mag_recovery.allowed) DeleteFileW(mag_recovery.path);
}
// Her pencere karesinden sonra: evet denmisse oyun baslar baslamaz yukler; sonra araliklarla yazar.
void Engine_RecoveryFrame(void) {
    if (!mag_recovery.allowed || !mag_started) return;
    if (mag_recovery.offered) {
        if (SaveBusy() || mag_sim_tick < 1) return;
        char* text = mag_recovery.offered;
        mag_recovery.offered = NULL;
        (void)MagResumePortable(text); // metin artik onun; olmazsa hata Error()'da, yeni oyun surer
        mag_recovery.written = mag_sim_tick;
        return;
    }
    if (mag_recovery.failed || mag_sim_tick < mag_recovery.written + MAG_RECOVERY_SECONDS * 60) {
        if (mag_sim_tick < mag_recovery.written) mag_recovery.written = mag_sim_tick; // eski kayit yuklendi
        return;
    }
    if (!MagRecoveryCalm()) return;
    mag_recovery.written = mag_sim_tick;
    mag_recovery.failed = !MagRecoveryWrite(mag_recovery.path);
    if (!mag_recovery.failed) ++mag_recovery.writes;
}
// Otomatik kayit (Eksikler 18, ayar autosave): oda degisince ve/veya gorev ilerleyince ilk sakin anda "auto" yuvasina tam kayit.
// Yalniz oyun penceresi cagirir; onizleme, botlar ve testler yazmaz. Yeni oyunun basi ve yuklemenin hemen ardi yazilmaz:
// eski otomatik kayit, oyuncu gercekten ilerleyince degisir. Sayaclari ve defteri degistirmez (oyuncunun kaydi degildir).
static struct {
    int room;
    uint64_t quests, tick;
    bool known, wanted;
    int writes;
} mag_autosave;
static uint64_t MagAutosaveQuests(void) {
    uint64_t hash = UINT64_C(14695981039346656037);
    for (int q = 0; q < MN_QUESTS && mag_narrative.enabled; ++q) {
        const int now[2] = {mag_narrative.quests[q].status, mag_narrative.quests[q].step};
        MagTraceHash(&hash, now, sizeof(now));
    }
    return hash;
}
void Engine_AutosaveFrame(void) {
    const int mode = mag_ui_config.autosave;
    if (!mode || !mag_started) {
        mag_autosave.known = false;
        return;
    }
    if (SaveBusy() || mag_history_replaying || mag_save_replaying || mag_time_seeking) return;
    const uint64_t quests = MagAutosaveQuests();
    if (!mag_autosave.known || mag_sim_tick < mag_autosave.tick || mag_tale_loaded) { // yeni oyun, yukleme, geri sarma
        mag_autosave.room = mag_room_id;
        mag_autosave.quests = quests;
        mag_autosave.known = true;
        mag_autosave.wanted = mag_tale_loaded = false;
    }
    mag_autosave.tick = mag_sim_tick;
    if (mag_room_id != mag_autosave.room && (mode & 1)) mag_autosave.wanted = true;
    if (quests != mag_autosave.quests && (mode & 2)) mag_autosave.wanted = true;
    mag_autosave.room = mag_room_id;
    mag_autosave.quests = quests;
    if (!mag_autosave.wanted || !MagRecoveryCalm() || UIHasFocus() || MagTransitioning()) return;
    if (mag_kit.chase_status == 1 || (mag_combat_enabled && mag_health * 4 < mag_max_health)) return; // cikmaz kayit olmasin
    mag_autosave.wanted = false;
    if (MagQueueV2(1, "auto")) ++mag_autosave.writes;
}
// Duzgun cikis.
void Engine_RecoveryEnd(void) {
    if (mag_recovery.allowed) DeleteFileW(mag_recovery.path);
    if (mag_recovery.lock) CloseHandle(mag_recovery.lock);
    free(mag_recovery.offered);
    memset(&mag_recovery, 0, sizeof(mag_recovery));
}
// Cokme raporunun "durum" bolumu (win32_crash.c): bozuk bellekte de okunabilsin diye yalniz duz alanlar, once en gerekli olan.
void Engine_CrashDetails(FILE* out) {
    fprintf(out, "oyun %.60s\nadim %llu (%.1f sn)\n", mag_save_identity, (unsigned long long)mag_sim_tick,
            (double)mag_sim_tick * MAG_FIXED_STEP);
    if (mag_started) {
        f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
        fprintf(out, "oda %s\noyuncu %d %d\n", MagPlaytestRoomId(mag_room_id), (int)x, (int)y);
        fprintf(out, "can %d/%d, ekran %d, konusma %d, ara sahne %d, mini oyun %d\n", mag_health, mag_max_health,
                mag_screen.count, mag_narrative.dialogue, mag_cutscene, mag_mini);
    }
    fprintf(out, "icerik %d kayit, %d gorsel, %d animasyon\n", mag_project.count, mag_image_count, mag_anim_set_count);
    fprintf(out, "son hata %.300s\n", Error());
    if (mag_script_trace_count > 0) fprintf(out, "betik izi %.200s\n", mag_script_trace[mag_script_trace_count - 1].text);
}
// Raporun yanina: editorun Test ekranina birakilan yer kaydi ve son ilerleme.
void Engine_CrashFiles(const wchar_t* report) {
    wchar_t path[1100];
    if (mag_started && mag_player.active) {
        const wchar_t* stamp = wcsrchr(report, L'\\');
        swprintf_s(path, 1100, L"%ls\\cokme-%ls.magtest", report, stamp ? stamp + 1 : L"1");
        FILE* f = NULL;
        if (!_wfopen_s(&f, path, L"wb") && f) {
            f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
            fprintf(f, "MAG_PLAYTEST 1\ncrash %s %d %d %.1f\n", MagPlaytestRoomId(mag_room_id), (int)x, (int)y,
                    (double)mag_sim_tick * MAG_FIXED_STEP);
            fclose(f);
        }
    }
    if (mag_recovery.allowed) {
        swprintf_s(path, 1100, L"%ls\\ilerleme.magkayit", report);
        (void)CopyFileW(mag_recovery.path, path, TRUE);
    }
}
bool Engine_RecoveryTurkish(void) {
    return !mag_language[0] || !strncmp(mag_language, "tr", 2);
}
