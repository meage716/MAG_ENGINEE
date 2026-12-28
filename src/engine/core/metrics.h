// Olcum (Asama 22.2a): adim (CPU), kare (komut listesi kurma ve pikselleme), VM komutu, yukleme ve bellek. Durum degildir;
// geri sarmaya ve kayda girmez. Rapor: MagMetricsReport (game_api.c sonu), editorde Olcum paneli, --check-metrics.
#ifndef MAG_METRICS_H
#define MAG_METRICS_H
#include <windows.h>
typedef struct {
    unsigned long long steps, frames, images_loaded, rooms_loaded;
    double step_us, step_avg_us, step_max_us, build_us, raster_us, frame_avg_us, project_ms, room_ms, image_ms;
    int commands, text_bytes, dropped, peak_commands;
    int draw_calls, atlas_pages; // D3D11 karesi (27.4): cizim cagrisi, atlas sayfasi
    long long vm_step, vm_last, vm_total;
    // Adim dokumu (22.6, toplam mikrosaniye): capa denetimi, simulasyon (icinde Game ve dunya), gecmis kaydi, durum ozeti.
    double sum_anchor_us, sum_sim_us, sum_game_us, sum_world_us, sum_history_us, sum_digest_us;
} MagMetrics;
static MagMetrics mag_metrics;
static double MagNowUs(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER t;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000000.0 / (double)f.QuadPart;
}
static void MagMetricsReset(void) {
    memset(&mag_metrics, 0, sizeof(mag_metrics));
}
#endif
