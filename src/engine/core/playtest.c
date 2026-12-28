// Oyuncu test kaydi (23.3b): ayar 'playtest true' olan oyunda oyuncunun yolculugu metin dosyasina yazilir; tasarimci
// dosyalari editorde (Test rolu, seviye tuvali) gorur. Durum degil, geri sarmaya ve kayda girmez; simulasyonu etkilemez.
// Yalniz gercek oyun penceresinde yazar (win32_main.c Engine_PlaytestBegin cagirir): editor onizlemesi, botlar ve testler yazmaz;
// geri sarma/yeniden oynatma sirasinda da yazmaz.
//   dosya: <exe klasoru>\playtest\YYYYMMDD-HHMMSS.magtest
//   MAG_PLAYTEST 1 / start <tarih> / pos <oda> x y t (saniyede bir) / death ... / stuck ... (ayni odada 120 sn) / quit ...
// Konum oyuncunun ayak ortasi (dunya), t oyun saniyesi (adim * 1/60).
#include <share.h>
static struct {
    bool allowed, open, failed, died;
    FILE* file;
    int room; // son oda (mag_room_id; veri odasi MAG_ROOM_BASE - sira); INT_MIN yok
    uint64_t room_tick, sample_tick;
    bool stuck_noted;
    int lines;
} mag_playtest = {.room = INT_MIN};
// Odanin adi: veri odasi kimligi (room.mutfak), kodla kurulan oda "room_<tutamac>".
static const char* MagPlaytestRoomId(int room) {
    static char name[32];
    int ordinal = MAG_ROOM_BASE - room;
    for (int i = 0; room <= MAG_ROOM_BASE && i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ROOM && ordinal-- == 0) return mag_project.entries[i].id;
    sprintf_s(name, sizeof(name), "room_%d", room < 0 ? -room : room);
    return name;
}
static void MagPlaytestLine(const char* kind) {
    if (!mag_playtest.file || mag_playtest.room == INT_MIN) return;
    f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
    fprintf(mag_playtest.file, "%s %s %d %d %.1f\n", kind, MagPlaytestRoomId(mag_playtest.room), (int)x, (int)y,
            (double)mag_sim_tick * MAG_FIXED_STEP);
    if (++mag_playtest.lines % 30 == 0) fflush(mag_playtest.file);
}
static bool MagPlaytestOpen(void) {
    wchar_t path[1100];
    DWORD n = MagUserFile(path, 1024);
    wchar_t* slash = n ? wcsrchr(path, L'\\') : NULL;
    if (!slash) return false;
    wcscpy_s(slash + 1, 64, L"playtest");
    CreateDirectoryW(path, NULL);
    SYSTEMTIME now;
    GetLocalTime(&now);
    size_t len = wcslen(path);
    swprintf_s(path + len, 1100 - len, L"\\%04u%02u%02u-%02u%02u%02u.magtest", now.wYear, now.wMonth, now.wDay, now.wHour,
               now.wMinute, now.wSecond);
    mag_playtest.file = _wfsopen(path, L"wb", _SH_DENYNO); // oyun surerken editor okuyabilir
    if (!mag_playtest.file) return false;
    fprintf(mag_playtest.file, "MAG_PLAYTEST 1\nstart %04u-%02u-%02u %02u:%02u:%02u\n", now.wYear, now.wMonth, now.wDay,
            now.wHour, now.wMinute, now.wSecond);
    return true;
}
void Engine_PlaytestBegin(void) {
    mag_playtest.allowed = true;
}
// Her pencere karesinden sonra: oyun durumuna bakar, gereken satirlari yazar.
void Engine_PlaytestFrame(void) {
    if (!mag_playtest.allowed || mag_playtest_setting != 1 || mag_playtest.failed || !mag_started) return;
    if (mag_history_replaying || mag_save_replaying || mag_time_seeking || SaveBusy()) return;
    if (!mag_player.active) return;
    if (!mag_playtest.open) {
        mag_playtest.open = true;
        if (!MagPlaytestOpen()) {
            mag_playtest.failed = true;
            return;
        }
    }
    int room = mag_room_id;
    if (room != mag_playtest.room) {
        mag_playtest.room = room;
        mag_playtest.room_tick = mag_sim_tick;
        mag_playtest.stuck_noted = false;
        MagPlaytestLine("pos");
        mag_playtest.sample_tick = mag_sim_tick;
    }
    if (mag_sim_tick >= mag_playtest.sample_tick + 60) {
        mag_playtest.sample_tick = mag_sim_tick;
        MagPlaytestLine("pos");
    }
    bool dead = mag_combat_enabled && mag_health <= 0;
    if (dead && !mag_playtest.died) MagPlaytestLine("death");
    mag_playtest.died = dead;
    if (!mag_playtest.stuck_noted && mag_sim_tick >= mag_playtest.room_tick + 120 * 60) {
        mag_playtest.stuck_noted = true;
        MagPlaytestLine("stuck");
    }
}
// Oyun kapanirken: birakma noktasi ve dosyanin kapanmasi.
void Engine_PlaytestEnd(void) {
    if (!mag_playtest.file) return;
    MagPlaytestLine("quit");
    fclose(mag_playtest.file);
    mag_playtest.file = NULL;
}
