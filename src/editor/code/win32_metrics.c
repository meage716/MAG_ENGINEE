// Yazilimci/Test: --check-metrics.
// --check-metrics (22.2a): gecici projede Oynat, olcum paneli acik; kare listesi, adim, VM, yukleme ve bellek olculur.
static bool ExMetricsProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-metrics-probe-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    int stage = 0;
    bool ok = EdNewProject(folder, false);
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    ok = ok && EdOpenProject(manifest);
    EdRefresh();
    int room = ok ? EdFindAsset("@room.start") : -1;
    ok = ok && room >= 0 && EdOpenRoom(room);
    EdRefresh();
    RECT r;
    GetClientRect(ed_canvas, &r);
    ok = ok && EdPlay(r.right, r.bottom);
    if (!ok) stage = 1;
    if (ok) {
        SendMessageW(ed_window, WM_COMMAND, MAKEWPARAM(ED_METRICS, BN_CLICKED), 0);
        for (int i = 0; i < 120 && ok; ++i) {
            ok = Engine_Step(NULL);
            if (i % 10 == 0) RedrawWindow(ed_canvas, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        }
        ok = ok && ed_metrics_open && mag_metrics.frames > 0 && mag_metrics.commands > 0 && mag_metrics.steps >= 120 &&
             mag_metrics.vm_total > 0 && mag_metrics.rooms_loaded > 0 && mag_metrics.build_us > 0;
        if (!ok) stage = 2;
    }
    EdStop();
    if (ed_metrics_open) SendMessageW(ed_window, WM_COMMAND, MAKEWPARAM(ED_METRICS, BN_CLICKED), 0);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "metrics probe stage %d: %s", stage, ed.error);
        EdFail(m);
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
