// Senarist: ara sahne gorunumu.
// Sahne gorunumu (Asama 20.2): kod alaninda ayni betik metninin '// @cutscene' olaylari adim listesi olarak duzenlenir.
// Tek kaynak metindir: her degisiklik metni yazar (derlenmeyen reddedilir); kod gorunumune donunce metin oradadir.
static EdSceneInfo ex_scenes[32];
static int ex_scene_count;
static EdSceneStep ex_scene_steps[128];
static int ex_scene_step_count;
static const wchar_t* ex_scene_labels[SCN_KINDS] = {
    L"Bekle (ms)",    L"Koşulu bekle", L"Konuş", L"Kamera kaydır", L"Kamera oyuncuyu izlesin",
    L"Nesneyi yürüt", L"Animasyon",    L"Ses",   L"Müzik",         L"Oyuncuyu kilitle",
    L"Kilidi aç",     L"Kod satırı"};
static void ExSceneParse(void) {
    ex_scene_count = EdSceneList(ex.text, ex_scenes, 32);
    int pick = (int)SendMessageW(ex_scene_pick, CB_GETCURSEL, 0, 0);
    if (pick < 0 || pick >= ex_scene_count) pick = 0;
    SendMessageW(ex_scene_pick, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < ex_scene_count; ++i) {
        wchar_t t[128];
        swprintf_s(t, 128, L"%hs (%hs)", ex_scenes[i].title, ex_scenes[i].name);
        SendMessageW(ex_scene_pick, CB_ADDSTRING, 0, (LPARAM)t);
    }
    if (ex_scene_count) SendMessageW(ex_scene_pick, CB_SETCURSEL, (WPARAM)pick, 0);
    ex_scene_step_count = ex_scene_count ? EdSceneSteps(ex.text, &ex_scenes[pick], ex_scene_steps, 128) : 0;
    int sel = (int)SendMessageW(ex_scene_list, LB_GETCURSEL, 0, 0);
    SendMessageW(ex_scene_list, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < ex_scene_step_count; ++i) {
        const EdSceneStep* s = &ex_scene_steps[i];
        char text[400];
        switch (s->kind) {
        case SCN_WAIT: snprintf(text, sizeof(text), "Bekle %s ms", s->a); break;
        case SCN_WAIT_UNTIL: snprintf(text, sizeof(text), "Bekle: %s", s->a); break;
        case SCN_SAY: snprintf(text, sizeof(text), "Konus: %s", s->a); break;
        case SCN_CAMERA: snprintf(text, sizeof(text), "Kamera -> %s, %s (%s ms)", s->a, s->b, s->c); break;
        case SCN_FOLLOW: snprintf(text, sizeof(text), "Kamera oyuncuyu izler"); break;
        case SCN_MOVE: snprintf(text, sizeof(text), "Yuru: %s -> %s, %s", s->a, s->b, s->c); break;
        case SCN_PLAY: snprintf(text, sizeof(text), "Animasyon: %s %s", s->a, s->b); break;
        case SCN_SOUND: snprintf(text, sizeof(text), "Ses: %s", s->a); break;
        case SCN_MUSIC: snprintf(text, sizeof(text), "Muzik: %s", s->a); break;
        case SCN_LOCK: snprintf(text, sizeof(text), "Oyuncu kilitli"); break;
        case SCN_UNLOCK: snprintf(text, sizeof(text), "Kilit açık"); break;
        default: snprintf(text, sizeof(text), "Kod: %s", s->a);
        }
        wchar_t w[420];
        EdWide(text, w, 420);
        SendMessageW(ex_scene_list, LB_ADDSTRING, 0, (LPARAM)w);
    }
    if (sel >= 0 && sel < ex_scene_step_count) SendMessageW(ex_scene_list, LB_SETCURSEL, (WPARAM)sel, 0);
}
static void ExSceneFieldLabels(int kind) {
    static const wchar_t* l[SCN_KINDS][3] = {{L"Süre (ms)", NULL, NULL},
                                             {L"Koşul (ör. !Talking())", NULL, NULL},
                                             {L"Metin", NULL, NULL},
                                             {L"X", L"Y", L"Süre (ms)"},
                                             {NULL, NULL, NULL},
                                             {L"Nesne adı", L"X", L"Y"},
                                             {L"Nesne (PLAYER ya da ad)", L"Klip (CLIP_...)", NULL},
                                             {L"Ses (SOUND_...)", NULL, NULL},
                                             {L"Müzik (SOUND_...)", NULL, NULL},
                                             {NULL, NULL, NULL},
                                             {NULL, NULL, NULL},
                                             {L"Kod satırı", NULL, NULL}};
    for (int i = 0; i < 3; ++i) {
        bool on = kind >= 0 && kind < SCN_KINDS && l[kind][i];
        ShowWindow(ex_labels[i], on ? SW_SHOW : SW_HIDE);
        ShowWindow(ex_fields[i], on ? SW_SHOW : SW_HIDE);
        if (on) SetWindowTextW(ex_labels[i], l[kind][i]);
    }
}
static void ExSceneSelect(void) {
    int row = (int)SendMessageW(ex_scene_list, LB_GETCURSEL, 0, 0);
    if (row < 0 || row >= ex_scene_step_count) return;
    const EdSceneStep* s = &ex_scene_steps[row];
    SendMessageW(ex_scene_kind, CB_SETCURSEL, (WPARAM)s->kind, 0);
    ExSceneFieldLabels(s->kind);
    ex_refreshing = true;
    ExSet(ex_fields[0], s->a);
    ExSet(ex_fields[1], s->b);
    ExSet(ex_fields[2], s->c);
    ex_refreshing = false;
}
static bool ExSceneRead(EdSceneStep* s) {
    memset(s, 0, sizeof(*s));
    s->kind = (int)SendMessageW(ex_scene_kind, CB_GETCURSEL, 0, 0);
    if (s->kind < 0) return EdFail("Adım türü seçin.");
    return ExText(ex_fields[0], s->a, sizeof(s->a)) && ExText(ex_fields[1], s->b, sizeof(s->b)) &&
           ExText(ex_fields[2], s->c, sizeof(s->c));
}
static void ExSceneLayout(int w, int h) {
    int side = w - 266;
    MoveWindow(ex_scene_pick, 8, 54, side - 24, 300, TRUE);
    MoveWindow(ex_scene_list, 8, 84, side - 24, h - 92, TRUE);
    MoveWindow(ex_scene_kind, side, 54, 258, 300, TRUE);
    for (int i = 0; i < 3; ++i) {
        MoveWindow(ex_labels[i], side, 86 + i * 48, 258, 19, TRUE);
        MoveWindow(ex_fields[i], side, 105 + i * 48, 258, 25, TRUE);
    }
    int ids[7] = {EX_SCENE_ADD, EX_SCENE_SET, EX_SCENE_DEL, EX_SCENE_UP, EX_SCENE_DOWN, EX_SCENE_NEW, EX_SCENE_TOGGLE};
    for (int i = 0; i < 7; ++i)
        MoveWindow(GetDlgItem(ex_window, ids[i]), side + (i % 2) * 130, 240 + (i / 2) * 32, 126, 28, TRUE);
}
static void ExSceneShow(void) {
    HWND c[] = {ex_scene_pick,
                ex_scene_list,
                ex_scene_kind,
                GetDlgItem(ex_window, EX_SCENE_ADD),
                GetDlgItem(ex_window, EX_SCENE_SET),
                GetDlgItem(ex_window, EX_SCENE_DEL),
                GetDlgItem(ex_window, EX_SCENE_UP),
                GetDlgItem(ex_window, EX_SCENE_DOWN),
                GetDlgItem(ex_window, EX_SCENE_NEW),
                GetDlgItem(ex_window, EX_SCENE_TOGGLE)};
    for (size_t i = 0; i < sizeof(c) / sizeof(c[0]); ++i) ShowWindow(c[i], SW_SHOW);
    SetWindowTextW(GetDlgItem(ex_window, EX_SCENE_TOGGLE), L"Kod görünümü");
    ExSceneParse();
    ExSceneFieldLabels((int)SendMessageW(ex_scene_kind, CB_GETCURSEL, 0, 0));
    ExSceneSelect();
}
static bool ExSceneCommand(int id, int event) {
    if (!ex.active || ex.kind != EX_CODE || ed.project.entries[ex.asset].type != MAG_CONTENT_SCRIPT) return false;
    if (id == EX_SCENE_TOGGLE && event == BN_CLICKED) {
        if (!ex_scene_mode && ex_pending && !ExApply()) {
            EdStatus();
            return true;
        }
        ex_scene_mode = !ex_scene_mode;
        ExShowFields();
        EdStatus();
        return true;
    }
    if (!ex_scene_mode) return false;
    if (id == EX_SCENE_PICK && event == CBN_SELCHANGE) {
        SendMessageW(ex_scene_list, LB_SETCURSEL, (WPARAM)-1, 0);
        ExSceneParse();
        return true;
    }
    if (id == EX_SCENE_LIST && event == LBN_SELCHANGE) {
        ExSceneSelect();
        return true;
    }
    if (id == EX_SCENE_KIND && event == CBN_SELCHANGE) {
        ExSceneFieldLabels((int)SendMessageW(ex_scene_kind, CB_GETCURSEL, 0, 0));
        return true;
    }
    if (id >= EX_FIELD && id < EX_FIELD + 3) return true;
    if (event != BN_CLICKED) return false;
    int pick = (int)SendMessageW(ex_scene_pick, CB_GETCURSEL, 0, 0), row = (int)SendMessageW(ex_scene_list, LB_GETCURSEL, 0, 0);
    static EdSceneStep steps[128];
    int n = ex_scene_step_count;
    memcpy(steps, ex_scene_steps, sizeof(steps));
    bool ok = false;
    if (id == EX_SCENE_NEW) {
        char title[96];
        if (EdPromptText(L"Yeni sahne", L"Sahne başlığı", L"", title, 96) && ExSceneNew(title)) {
            ExSceneParse();
            SendMessageW(ex_scene_pick, CB_SETCURSEL, (WPARAM)(ex_scene_count - 1), 0);
            ExSceneParse();
        }
        EdStatus();
        return true;
    }
    if (pick < 0) {
        EdFail("Betikte sahne yok: Yeni sahne.");
        EdStatus();
        return true;
    }
    if (id == EX_SCENE_ADD) {
        static EdSceneStep fresh;
        if (n == 128 || !ExSceneRead(&fresh)) {
            EdStatus();
            return true;
        }
        int at = row >= 0 ? row + 1 : n;
        memmove(&steps[at + 1], &steps[at], (size_t)(n - at) * sizeof(EdSceneStep));
        steps[at] = fresh;
        ++n;
        ok = ExSceneSet(pick, steps, n);
        if (ok) {
            ExSceneParse();
            SendMessageW(ex_scene_list, LB_SETCURSEL, (WPARAM)at, 0);
        }
    } else if (id == EX_SCENE_SET) {
        if (row < 0)
            EdFail("Listeden adım seçin.");
        else if (ExSceneRead(&steps[row]))
            ok = ExSceneSet(pick, steps, n);
    } else if (id == EX_SCENE_DEL) {
        if (row < 0)
            EdFail("Listeden adım seçin.");
        else {
            memmove(&steps[row], &steps[row + 1], (size_t)(n - row - 1) * sizeof(EdSceneStep));
            ok = ExSceneSet(pick, steps, n - 1);
        }
    } else if (id == EX_SCENE_UP || id == EX_SCENE_DOWN) {
        int other = row + (id == EX_SCENE_UP ? -1 : 1);
        if (row < 0 || other < 0 || other >= n)
            EdFail("Taşınacak adım yok.");
        else {
            EdSceneStep t = steps[row];
            steps[row] = steps[other];
            steps[other] = t;
            ok = ExSceneSet(pick, steps, n);
            if (ok) {
                ExSceneParse();
                SendMessageW(ex_scene_list, LB_SETCURSEL, (WPARAM)other, 0);
            }
        }
    } else
        return false;
    if (ok) ExSceneParse();
    ExCaption();
    EdStatus();
    return true;
}
// --check-scene: betikte sahne; adim eklenir (metne yazilir); metinde degisen bekleme sahne gorunumunde.
static bool ExSceneProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-scene-probe-%lu", base, GetCurrentProcessId());
    if (!EdNewProject(folder, false)) return EdFail("scene probe: project");
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    bool ok = EdOpenProject(manifest);
    int code = ok ? EdFindAsset("@script.main") : -1;
    ed.role = 5;
    SendMessageW(ed_role, CB_SETCURSEL, 5, 0);
    EdRefresh();
    if (code >= 0) ExWorkspaceOpen(code);
    ok = code >= 0 && ex.active && ex.kind == EX_CODE && ExSceneNew("Giris");
    if (ok) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCENE_TOGGLE, BN_CLICKED), 0);
        ok = ex_scene_mode && ex_scene_count == 1 && ex_scene_step_count == 3;
    }
    if (ok) {
        SendMessageW(ex_scene_list, LB_SETCURSEL, 1, 0);
        SendMessageW(ex_scene_kind, CB_SETCURSEL, SCN_SAY, 0);
        SetWindowTextW(ex_fields[0], L"Merhaba");
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCENE_ADD, BN_CLICKED), 0);
        ok = ex_scene_step_count == 4 && ex_scene_steps[2].kind == SCN_SAY &&
             strstr(ex.text, "    Say(\"Merhaba\"); wait until !Talking();\n");
    }
    if (ok) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCENE_TOGGLE, BN_CLICKED), 0);
        ok = !ex_scene_mode;
        static char text[EX_BYTES];
        ok = ok && ExText(ex_code, text, sizeof(text)) && strstr(text, "Say(\"Merhaba\")");
        char* at = ok ? strstr(text, "wait 500;") : NULL;
        ok = at != NULL;
        if (ok) {
            memcpy(at, "wait 700;", 9);
            ExSet(ex_code, text);
            ex_pending = true;
            SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_SCENE_TOGGLE, BN_CLICKED), 0);
            ok = ex_scene_mode && ex_scene_steps[1].kind == SCN_WAIT && !strcmp(ex_scene_steps[1].a, "700");
        }
    }
    if (ok) {
        ok = ExSave();
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
    if (!ok && !ed.error[0]) EdFail("scene probe: steps/text");
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}
