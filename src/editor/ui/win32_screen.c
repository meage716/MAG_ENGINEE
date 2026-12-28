// UI/UX: ekran duzenleyici, --check-screen, --check-ready, --check-kit.
// UI duzenleyici alani (Asama 21.3): onizlemede tikla-sec, surukle-tasi, sag alt koseden boyutla (4 px izgara); sagda tur ve
// ekle/sil, alti hizalama, oge alanlari (Uygula tek adim), Metin gorunumu (tema, modal, diger ozellikler dosyada).
static const char* ex_scr_keys[9] = {"name", "x", "y", "w", "h", "text", "action", "bind", "font"};
static void ExScreenFields(void) {
    static const wchar_t* labels[9] = {L"Ad",
                                       L"X",
                                       L"Y",
                                       L"Genişlik",
                                       L"Yükseklik",
                                       L"Metin (çevrilir: ui.ad/öğe)",
                                       L"Eylem (close, open:@ui.x, event:Ad, set:GAME.x=1 ...)",
                                       L"Bağ (GAME.ad, HEALTH, ITEM.item.x)",
                                       L"Font (@font.ad)"};
    bool have = ex_screen.ok && ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count;
    ex_refreshing = true;
    for (int i = 0; i < 9; ++i) {
        ShowWindow(ex_labels[i], SW_SHOW);
        ShowWindow(ex_fields[i], SW_SHOW);
        SetWindowTextW(ex_labels[i], labels[i]);
        char value[200] = "";
        if (have) {
            const MagScreenItem* it = &ex_screen.item[ex_scr_sel];
            if (i == 0)
                strcpy_s(value, sizeof(value), it->name);
            else if (i < 5)
                snprintf(value, sizeof(value), "%d", (int)(i == 1 ? it->x : i == 2 ? it->y : i == 3 ? it->w : it->h));
            else
                strcpy_s(value, sizeof(value), i == 5 ? it->text : i == 6 ? it->action : i == 7 ? it->bind : it->font);
        }
        ExSet(ex_fields[i], value);
        EnableWindow(ex_fields[i], have);
    }
    ex_refreshing = false;
}
// Onizleme (21.4): cozunurluk ve metin (kaynak, ceviri dili, uzatma) secimi; tasan ogeler bilgi satirinda.
static const int ex_scr_sizes[5][2] = {{0, 0}, {800, 600}, {1366, 768}, {1920, 1080}, {2560, 1440}};
static void ExScreenView(int* w, int* h, const char** lang, int* pseudo) {
    int r = (int)SendMessageW(ex_scr_res, CB_GETCURSEL, 0, 0), t = (int)SendMessageW(ex_scr_text, CB_GETCURSEL, 0, 0);
    *w = r > 0 && r < 5 ? ex_scr_sizes[r][0] : ex_screen.design_w;
    *h = r > 0 && r < 5 ? ex_scr_sizes[r][1] : ex_screen.design_h;
    *lang = "";
    *pseudo = 0;
    if (t > 0 && t <= ex_scr_lang_count)
        *lang = ex_scr_langs[t - 1];
    else if (t == ex_scr_lang_count + 1)
        *pseudo = 40;
    else if (t == ex_scr_lang_count + 2)
        *pseudo = 100;
}
static void ExScreenInfo(void) {
    if (!ex_screen.ok) {
        SetWindowTextW(ex_scr_info, L"");
        return;
    }
    int w, h, pseudo;
    const char* lang;
    ExScreenView(&w, &h, &lang, &pseudo);
    char list[600];
    int n = EdScreenOverflowReport(&ex_screen, w, h, lang, pseudo, list, sizeof(list));
    char text[700];
    if (n)
        snprintf(text, sizeof(text), "Taşan %d öğe (%dx%d): %s", n, w, h, list);
    else
        snprintf(text, sizeof(text), "Taşan öğe yok (%dx%d).", w, h);
    wchar_t wide[760];
    EdWide(text, wide, 760);
    SetWindowTextW(ex_scr_info, wide);
}
static void ExScreenFillCombos(void) {
    int keep = (int)SendMessageW(ex_scr_text, CB_GETCURSEL, 0, 0);
    SendMessageW(ex_scr_text, CB_RESETCONTENT, 0, 0);
    SendMessageW(ex_scr_text, CB_ADDSTRING, 0, (LPARAM)L"Metin: kaynak");
    ex_scr_lang_count = EdLanguages(ex_scr_langs, 16);
    for (int i = 0; i < ex_scr_lang_count; ++i) {
        wchar_t t[48];
        swprintf_s(t, 48, L"Metin: %hs", ex_scr_langs[i]);
        SendMessageW(ex_scr_text, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(ex_scr_text, CB_ADDSTRING, 0, (LPARAM)L"Metin: uzun (+%40)");
    SendMessageW(ex_scr_text, CB_ADDSTRING, 0, (LPARAM)L"Metin: çok uzun (+%100)");
    SendMessageW(ex_scr_text, CB_SETCURSEL, (WPARAM)(keep > 0 && keep <= ex_scr_lang_count + 2 ? keep : 0), 0);
    if (SendMessageW(ex_scr_res, CB_GETCURSEL, 0, 0) < 0) SendMessageW(ex_scr_res, CB_SETCURSEL, 0, 0);
}
static void ExScreenShow(void) {
    if (ex_scr_raw) {
        ShowWindow(ex_code, SW_SHOW);
        ExSet(ex_code, ex.text);
    } else {
        ShowWindow(ex_preview, SW_SHOW);
        ShowWindow(ex_scr_kind, SW_SHOW);
        ShowWindow(ex_scr_res, SW_SHOW);
        ShowWindow(ex_scr_text, SW_SHOW);
        ShowWindow(ex_scr_info, SW_SHOW);
        ExScreenFillCombos();
        ExScreenFields();
        ExScreenInfo();
    }
    int ids[] = {EX_APPLY, EX_SCR_ADD, EX_SCR_DEL, EX_SCR_A0, EX_SCR_A1, EX_SCR_A2, EX_SCR_A3, EX_SCR_A4, EX_SCR_A5, EX_SCR_RAW};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
        ShowWindow(GetDlgItem(ex_window, ids[i]), ex_scr_raw && i > 0 && i < 9 ? SW_HIDE : SW_SHOW);
    SetWindowTextW(GetDlgItem(ex_window, EX_SCR_RAW), ex_scr_raw ? L"Görsel düzen" : L"Metin görünümü");
    SetWindowTextW(GetDlgItem(ex_window, EX_APPLY), ex_scr_raw ? L"Uygula (doğrula)" : L"Öğeyi uygula");
}
static void ExScreenLayout(int w, int h) {
    int side = w - 266;
    if (ex_scr_raw)
        MoveWindow(ex_code, 8, 54, side - 24, h - 62, TRUE);
    else
        MoveWindow(ex_preview, 8, 54, side - 24, h - 62, TRUE);
    MoveWindow(ex_scr_kind, side, 54, 124, 300, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_SCR_ADD), side + 128, 54, 62, 24, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_SCR_DEL), side + 194, 54, 58, 24, TRUE);
    for (int i = 0; i < 6; ++i)
        MoveWindow(GetDlgItem(ex_window, EX_SCR_A0 + i), side + (i % 3) * 84, 82 + (i / 3) * 26, 82, 24, TRUE);
    for (int i = 0; i < 9; ++i) {
        MoveWindow(ex_labels[i], side, 140 + i * 44, 250, 18, TRUE);
        MoveWindow(ex_fields[i], side, 158 + i * 44, 250, 22, TRUE);
    }
    MoveWindow(ex_scr_res, 8, 54, 180, 300, TRUE);
    MoveWindow(ex_scr_text, 196, 54, 220, 300, TRUE);
    if (!ex_scr_raw) MoveWindow(ex_preview, 8, 84, side - 24, h - 92, TRUE);
    MoveWindow(ex_scr_info, side, h - 150, 250, 74, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_APPLY), side, h - 70, 250, 28, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_SCR_RAW), side, h - 38, 250, 28, TRUE);
}
static void ExPaintScreen(int w, int h) {
    if (!ex_screen.ok) {
        Text(16, 16, 0xF26B7A, ex_screen.error);
        Text(16, 40, 0xADB5BC, "Metin görünümünde düzeltin.");
        return;
    }
    int rw, rh, pseudo;
    const char* lang;
    ExScreenView(&rw, &rh, &lang, &pseudo);
    char keep_lang[16];
    strcpy_s(keep_lang, sizeof(keep_lang), mag_language);
    strcpy_s(mag_language, sizeof(mag_language), lang);
    mag_screen_pseudo = pseudo;
    if (SendMessageW(ex_scr_res, CB_GETCURSEL, 0, 0) > 0) {
        static u32* frame;
        static int fw, fh;
        if (fw != rw || fh != rh) {
            free(frame);
            frame = malloc((size_t)rw * rh * 4);
            fw = rw;
            fh = rh;
        }
        if (frame) {
            GameOffscreenBuffer target = {frame, rw, rh, rw * 4}, *old = mag_buffer;
            for (int i = 0; i < rw * rh; ++i) frame[i] = 0x151B22;
            mag_buffer = &target;
            MagImageTarget(&target);
            MagScreenDrawDef(&ex_screen, (f32)rw, (f32)rh, -1, MAG_SCREEN_SAMPLE);
            mag_buffer = old;
            MagImageTarget(old);
            f32 s = fminf((f32)w / (f32)rw, (f32)h / (f32)rh);
            int ox = (int)(((f32)w - (f32)rw * s) * 0.5f), oy = (int)(((f32)h - (f32)rh * s) * 0.5f);
            u32* dst = (u32*)ex_buffer.memory;
            for (int y = 0; y < (int)((f32)rh * s) && oy + y < h; ++y)
                for (int x = 0; x < (int)((f32)rw * s) && ox + x < w; ++x)
                    dst[(oy + y) * w + ox + x] = frame[(int)((f32)y / s) * rw + (int)((f32)x / s)];
        }
        strcpy_s(mag_language, sizeof(mag_language), keep_lang);
        mag_screen_pseudo = 0;
        char note[96];
        snprintf(note, sizeof(note), "önizleme %d x %d (düzenleme tasarım çözünürlüğünde)", rw, rh);
        Text(8, (f32)h - 22, 0x8FA3B0, note);
        return;
    }
    MagScreenRect view = MagScreenView(&ex_screen, (f32)w, (f32)h);
    Rect(view.x, view.y, view.w, view.h, 0x0E1318);
    MagScreenDrawDef(&ex_screen, (f32)w, (f32)h, -1, MAG_SCREEN_SAMPLE);
    strcpy_s(mag_language, sizeof(mag_language), keep_lang);
    mag_screen_pseudo = 0;
    if (ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count) {
        MagScreenRect r = MagScreenBox(&ex_screen, ex_scr_sel, view);
        u32 c = 0x66CFE6;
        Rect(r.x - 1, r.y - 1, r.w + 2, 1, c);
        Rect(r.x - 1, r.y + r.h, r.w + 2, 1, c);
        Rect(r.x - 1, r.y, 1, r.h, c);
        Rect(r.x + r.w, r.y, 1, r.h, c);
        Rect(r.x + r.w - 5, r.y + r.h - 5, 10, 10, c);
        char label[80];
        snprintf(label, sizeof(label), "%s %s", mag_screen_kinds[ex_screen.item[ex_scr_sel].kind],
                 ex_screen.item[ex_scr_sel].name);
        Text(r.x, r.y - 18 > 0 ? r.y - 18 : r.y + r.h + 4, c, label);
    }
    char info[96];
    snprintf(info, sizeof(info), "tasarım %d x %d  %s", ex_screen.design_w, ex_screen.design_h, ex_screen.modal ? "modal" : "");
    Text(8, (f32)h - 22, 0x8FA3B0, info);
}
static void ExScreenMouse(UINT m, int x, int y) {
    if (ex_scr_raw || !ex_screen.ok || SendMessageW(ex_scr_res, CB_GETCURSEL, 0, 0) > 0) return;
    RECT rc;
    GetClientRect(ex_preview, &rc);
    f32 vw = (f32)rc.right, vh = (f32)rc.bottom;
    MagScreenRect view = MagScreenView(&ex_screen, vw, vh);
    if (m == WM_LBUTTONDOWN) {
        if (ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count) {
            MagScreenRect r = MagScreenBox(&ex_screen, ex_scr_sel, view);
            if (fabsf((f32)x - (r.x + r.w)) < 8 && fabsf((f32)y - (r.y + r.h)) < 8) {
                ex_scr_drag = 2;
                ex_scr_mx = x;
                ex_scr_my = y;
                ex_scr_ox = ex_screen.item[ex_scr_sel].w;
                ex_scr_oy = ex_screen.item[ex_scr_sel].h;
                SetCapture(ex_preview);
                return;
            }
        }
        ex_scr_sel = ExScreenHit(&ex_screen, vw, vh, (f32)x, (f32)y);
        ExScreenFields();
        if (ex_scr_sel >= 0) {
            ex_scr_drag = 1;
            ex_scr_mx = x;
            ex_scr_my = y;
            ex_scr_ox = ex_screen.item[ex_scr_sel].x;
            ex_scr_oy = ex_screen.item[ex_scr_sel].y;
            SetCapture(ex_preview);
        }
        InvalidateRect(ex_preview, NULL, FALSE);
        return;
    }
    if (m == WM_MOUSEMOVE && ex_scr_drag && ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count) {
        f32 dx = ((f32)(x - ex_scr_mx)) / view.s, dy = ((f32)(y - ex_scr_my)) / view.s;
        MagScreenItem* it = &ex_screen.item[ex_scr_sel];
        if (ex_scr_drag == 1) {
            it->x = (f32)((int)(ex_scr_ox + dx) / 4 * 4);
            it->y = (f32)((int)(ex_scr_oy + dy) / 4 * 4);
        } else {
            it->w = fmaxf(8, (f32)((int)(ex_scr_ox + dx) / 4 * 4));
            it->h = fmaxf(8, (f32)((int)(ex_scr_oy + dy) / 4 * 4));
        }
        InvalidateRect(ex_preview, NULL, FALSE);
        return;
    }
    if (m == WM_LBUTTONUP && ex_scr_drag) {
        int mode = ex_scr_drag;
        ex_scr_drag = 0;
        ReleaseCapture();
        if (ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count) {
            const MagScreenItem* it = &ex_screen.item[ex_scr_sel];
            bool moved = mode == 1 ? (it->x != ex_scr_ox || it->y != ex_scr_oy) : (it->w != ex_scr_ox || it->h != ex_scr_oy);
            if (moved) {
                bool ok = mode == 1 ? ExScreenMove(ex_scr_sel, (int)it->x, (int)it->y)
                                    : ExScreenResize(ex_scr_sel, (int)it->w, (int)it->h);
                if (!ok) ExScreenDecode();
            }
        }
        ExScreenFields();
        ExCaption();
        EdStatus();
        InvalidateRect(ex_preview, NULL, FALSE);
    }
}
static bool ExScreenApplyFields(void) {
    if (ex_scr_sel < 0 || ex_scr_sel >= ex_screen.count) return EdFail("Önce önizlemeden bir öge seçin.");
    static char values[9][200];
    const char* v[9];
    for (int i = 0; i < 9; ++i) {
        if (!ExText(ex_fields[i], values[i], 200)) return false;
        v[i] = values[i];
    }
    return ExScreenSetMany(ex_scr_sel, ex_scr_keys, v, 9);
}
static bool ExScreenCommand(int id, int event) {
    if (ex.kind != EX_SCREEN || !ex.active) return false;
    if ((id == EX_SCR_RES || id == EX_SCR_TEXT) && event == CBN_SELCHANGE) {
        ExScreenInfo();
        InvalidateRect(ex_preview, NULL, FALSE);
        return true;
    }
    if (event != BN_CLICKED) return false;
    bool ok = true;
    if (id == EX_SCR_RAW) {
        if (ex_scr_raw && ex_pending && !ExApply()) {
            EdStatus();
            return true;
        }
        ex_scr_raw = !ex_scr_raw;
        ExShowFields();
        EdStatus();
        return true;
    }
    if (id == EX_SCR_ADD) {
        int kind = (int)SendMessageW(ex_scr_kind, CB_GETCURSEL, 0, 0);
        int parent = ex_scr_sel >= 0 && ex_scr_sel < ex_screen.count
                         ? (ex_screen.item[ex_scr_sel].kind == SC_PANEL ? ex_scr_sel : ex_screen.item[ex_scr_sel].parent)
                         : -1;
        int i = ExScreenAdd(kind, parent);
        ok = i >= 0;
        if (ok) ex_scr_sel = i;
    } else if (id == EX_SCR_DEL) {
        ok = ExScreenDelete(ex_scr_sel);
        if (ok) ex_scr_sel = -1;
    } else if (id >= EX_SCR_A0 && id <= EX_SCR_A5)
        ok = ex_scr_sel >= 0 ? ExScreenAlign(ex_scr_sel, id - EX_SCR_A0) : EdFail("Önce bir öge seçin.");
    else
        return false;
    (void)ok;
    ExShowFields();
    EdStatus();
    return true;
}
// --check-screen: gecici projede ekran olusturulur; onizlemede oge surukle/boyutla, alan uygula, oge ekle ve hizala, metin gorunumu.
static bool ExScreenProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-screen-probe-%lu", base, GetCurrentProcessId());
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
    int s = ok ? EdNewScreen("pause") : -1;
    EdRefresh();
    ok = ok && s >= 0;
    if (!ok) stage = 1;
    if (ok) {
        ExWorkspaceOpen(s);
        ok = ex.active && ex.kind == EX_SCREEN && ex_screen.ok && ex_screen.count == 3 && IsWindowVisible(ex_preview);
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        if (!ok) stage = 2;
    }
    if (ok) {
        RECT rc;
        GetClientRect(ex_preview, &rc);
        MagScreenRect view = MagScreenView(&ex_screen, (f32)rc.right, (f32)rc.bottom);
        MagScreenRect r = MagScreenBox(&ex_screen, 2, view);
        int cx = (int)(r.x + r.w * 0.5f), cy = (int)(r.y + r.h * 0.5f), dx = (int)(40 * view.s), dy = (int)(20 * view.s);
        ExScreenMouse(WM_LBUTTONDOWN, cx, cy);
        ExScreenMouse(WM_MOUSEMOVE, cx + dx, cy + dy);
        ExScreenMouse(WM_LBUTTONUP, cx + dx, cy + dy);
        ok = ex_scr_sel == 2 && ex_screen.item[2].x >= 152 && ex_screen.item[2].x <= 164 && ex_screen.item[2].y >= 232;
        if (ok) {
            r = MagScreenBox(&ex_screen, 2, view);
            int hx = (int)(r.x + r.w), hy = (int)(r.y + r.h);
            ExScreenMouse(WM_LBUTTONDOWN, hx, hy);
            ExScreenMouse(WM_MOUSEMOVE, hx + (int)(40 * view.s), hy);
            ExScreenMouse(WM_LBUTTONUP, hx + (int)(40 * view.s), hy);
            ok = ex_screen.item[2].w >= 272;
        }
        if (!ok) stage = 3;
    }
    if (ok) {
        SetWindowTextW(ex_fields[5], L"Devam et");
        ex_pending = true;
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_APPLY, BN_CLICKED), 0);
        ok = !strcmp(ex_screen.item[2].text, "Devam et");
        if (!ok) stage = 4;
    }
    if (ok) {
        SendMessageW(ex_scr_kind, CB_SETCURSEL, SC_SLIDER, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCR_ADD, BN_CLICKED), 0);
        ok = ex_screen.count == 4 && ex_screen.item[3].kind == SC_SLIDER && ex_screen.item[3].parent == 0 && ex_scr_sel == 3;
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCR_A1, BN_CLICKED), 0);
        ok = ok && ex_screen.item[3].anchor % 3 == 1 && ex_screen.item[3].x == 0;
        if (!ok) stage = 5;
    }
    if (ok) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCR_RAW, BN_CLICKED), 0);
        static char text[EX_BYTES];
        ok = ex_scr_raw && IsWindowVisible(ex_code) && ExText(ex_code, text, sizeof(text)) && strstr(text, "MAG_SCREEN 1") &&
             strstr(text, "slider slider1");
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCR_RAW, BN_CLICKED), 0);
        ok = ok && !ex_scr_raw && ExSave();
        if (!ok) stage = 6;
    }
    ExWorkspaceClose(false);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "screen probe stage %d: %s", stage, ed.error);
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
// --check-ready: gecici projeye hazir ekranlar eklenir; ayar dosyasi menu/pause; onizlemede cozunurluk ve uzun metin tasmayi gosterir.
static bool ExReadyProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-ready-probe-%lu", base, GetCurrentProcessId());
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
    int made = ok ? EdReadyScreens() : -1;
    EdRefresh();
    ok = ok && made == ED_READY_SCREENS && EdReadyScreens() == 0;
    if (!ok) stage = 1;
    if (ok) {
        int s = EdFindAsset("@settings.game");
        wchar_t path[1024];
        static char text[4096];
        ok = s >= 0 && MagEditorAssetPath(ed.project.entries[s].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
             strstr(text, "menu @ui.main_menu") && strstr(text, "pause @ui.pause");
        if (!ok) stage = 2;
    }
    if (ok) {
        ExWorkspaceOpen(EdFindAsset("@ui.main_menu"));
        ok = ex.active && ex.kind == EX_SCREEN && ex_screen.ok;
        wchar_t info[800];
        GetWindowTextW(ex_scr_info, info, 800);
        ok = ok && wcsstr(info, L"Taşan öğe yok");
        SendMessageW(ex_scr_res, CB_SETCURSEL, 1, 0);
        SendMessageW(ex_scr_text, CB_SETCURSEL, (WPARAM)(ex_scr_lang_count + 2), 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCR_TEXT, CBN_SELCHANGE), (LPARAM)ex_scr_text);
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        GetWindowTextW(ex_scr_info, info, 800);
        ok = ok && wcsstr(info, L"Taşan") && wcsstr(info, L"continue") && wcsstr(info, L"800x600");
        if (!ok) stage = 3;
    }
    ExWorkspaceClose(false);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "ready probe stage %d: %s", stage, ed.error);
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
// --check-kit (21.6a): hazir ekranlara harita gelir (ayar map @ui.map); UI alaninda harita ogesi cizilir ve eklenir.
static bool ExKitProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-kit-probe-%lu", base, GetCurrentProcessId());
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
    ok = ok && EdOpenProject(manifest) && EdReadyScreens() == ED_READY_SCREENS;
    EdRefresh();
    if (!ok) stage = 1;
    if (ok) {
        int s = EdFindAsset("@settings.game");
        wchar_t path[1024];
        static char text[4096];
        ok = s >= 0 && MagEditorAssetPath(ed.project.entries[s].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
             strstr(text, "map @ui.map") && SendMessageW(ed_link_kind, CB_GETCOUNT, 0, 0) == 9;
        if (!ok) stage = 2;
    } // 21.6b: fail/cancel olaylari bag panelinde
    if (ok) {
        ExWorkspaceOpen(EdFindAsset("@ui.map"));
        ok = ex.active && ex.kind == EX_SCREEN && ex_screen.ok && SendMessageW(ex_scr_kind, CB_GETCOUNT, 0, 0) == SC_KINDS;
        bool has = false;
        for (int i = 0; ok && i < ex_screen.count; ++i) has = has || ex_screen.item[i].kind == SC_MAP;
        ok = ok && has;
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        if (!ok) stage = 3;
    }
    if (ok) {
        ok = ExScreenAdd(SC_MAP, -1) >= 0 && strstr(ex.text, "\nmap map1 ") != NULL && ExSave();
        if (!ok) stage = 4;
    }
    ExWorkspaceClose(false);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "kit probe stage %d: %s", stage, ed.error);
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
