// Film seridi penceresi (Asama 20.4): Oynat sirasinda kayitli secimler an olarak listelenir. Bir ana gidilir, o anda farkli
// secim yeni adli dala uygulanir (eski gelecek arka planda yeniden yurur), dallar karsilastirilir, aciklamanin kaynagi
// (diyalog dosyasi ve secenek) diyalog alaninda acilir. Motor tarafi: src/engine/core/storyboard.c.
enum { SB_BRANCH = 6000, SB_MOMENTS, SB_SEEK, SB_END, SB_OPTION, SB_NAME, SB_RETAKE, SB_OTHER, SB_COMPARE, SB_SOURCE, SB_TEXT };
static HWND sb_window, sb_branch, sb_moments, sb_option, sb_name, sb_other, sb_text;
static int sb_branch_ids[64], sb_branch_count, sb_moment_count;
static char sb_options[16][48];
static int sb_option_count;
static bool sb_waiting, sb_refresh_after;
static void SbSetText(const char* text) {
    static wchar_t wide[9000], out[18000];
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, 9000);
    size_t at = 0;
    for (const wchar_t* p = wide; *p && at < 17990; ++p) {
        if (*p == L'\n') out[at++] = L'\r';
        out[at++] = *p;
    }
    out[at] = 0;
    SetWindowTextW(sb_text, out);
}
static void SbOptions(void) {
    SendMessageW(sb_option, CB_RESETCONTENT, 0, 0);
    sb_option_count = 0;
    int row = (int)SendMessageW(sb_moments, LB_GETCURSEL, 0, 0);
    MagStoryMoment m;
    if (row < 0 || !StoryMomentAt(row, &m)) return;
    for (int i = 0; i < mag_narrative_def.choices_count && sb_option_count < 16; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        const MnNode* n = &mag_narrative_def.nodes[c->node];
        if (c->alt || strcmp(n->key, m.node) || strcmp(mag_narrative_def.dialogues[n->dialogue].key, m.dialogue) ||
            !strcmp(c->key, m.choice))
            continue;
        strcpy_s(sb_options[sb_option_count++], 48, c->key);
        wchar_t t[200];
        swprintf_s(t, 200, L"%hs: %hs", c->key, c->text);
        SendMessageW(sb_option, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(sb_option, CB_SETCURSEL, 0, 0);
    wchar_t name[96];
    swprintf_s(name, 96, L"Deneme %hs %d", sb_option_count ? sb_options[0] : "", ReplayCount() + 1);
    SetWindowTextW(sb_name, name);
}
static void SbRefresh(void) {
    SendMessageW(sb_branch, CB_RESETCONTENT, 0, 0);
    SendMessageW(sb_other, CB_RESETCONTENT, 0, 0);
    sb_branch_count = 0;
    int current = ReplayCurrent();
    for (int i = 0; i < ReplayCount() && sb_branch_count < 64; ++i) {
        int id = ReplayBranchAt(i);
        MagBranchInfo info;
        if (!ReplayInfo(id, &info)) continue;
        wchar_t t[240];
        swprintf_s(t, 240, L"%d · %hs%ls", id, info.name, info.reason[0] ? L" — " : L"");
        if (info.reason[0]) {
            wchar_t r[140];
            EdWide(info.reason, r, 140);
            wcscat_s(t, 240, r);
        }
        SendMessageW(sb_branch, CB_ADDSTRING, 0, (LPARAM)t);
        SendMessageW(sb_other, CB_ADDSTRING, 0, (LPARAM)t);
        if (id == current)
            SendMessageW(sb_branch, CB_SETCURSEL, (WPARAM)sb_branch_count, 0);
        else
            SendMessageW(sb_other, CB_SETCURSEL, (WPARAM)sb_branch_count, 0);
        sb_branch_ids[sb_branch_count++] = id;
    }
    SendMessageW(sb_moments, LB_RESETCONTENT, 0, 0);
    sb_moment_count = StoryMoments(0);
    for (int i = 0; i < sb_moment_count; ++i) {
        MagStoryMoment m;
        StoryMomentAt(i, &m);
        wchar_t t[300], x[120];
        EdWide(m.text, x, 120);
        swprintf_s(t, 300, L"Adım %lld · %hs / %hs → %hs: %ls", (long long)m.step, m.dialogue, m.node, m.choice, x);
        SendMessageW(sb_moments, LB_ADDSTRING, 0, (LPARAM)t);
    }
    if (sb_moment_count <= 0)
        SendMessageW(sb_moments, LB_ADDSTRING, 0, (LPARAM)L"Bu dalda henüz seçim yok: oynayıp bir konuşmada seçim yapın.");
    else
        SendMessageW(sb_moments, LB_SETCURSEL, 0, 0);
    SbOptions();
}
static bool SbBusy(void) {
    if (SaveBusy() || StoryBusy()) {
        SbSetText("Film şeridi: işlem sürüyor (arka planda yeniden yürütme)...");
        return true;
    }
    return false;
}
static void SbTick(void) {
    if (!sb_window || !sb_waiting || SaveBusy() || StoryBusy()) return;
    sb_waiting = false;
    if (MagSaveError()[0] && !StoryText()[0])
        SbSetText(MagSaveError());
    else
        SbSetText(StoryText()[0] ? StoryText() : "Hazir.");
    if (sb_refresh_after) {
        sb_refresh_after = false;
        int row = (int)SendMessageW(sb_moments, LB_GETCURSEL, 0, 0);
        SbRefresh();
        if (row >= 0 && row < sb_moment_count) SendMessageW(sb_moments, LB_SETCURSEL, (WPARAM)row, 0);
    }
    EdPlayButtons();
}
// Kaynaga git: diyalog alaninda secenek secili acilir; oyun duraklar.
static bool SbSource(void) {
    MagStoryMoment s;
    if (!StorySource(&s)) return EdFail("Kaynak yok: önce bir an, yeniden çekim ya da karşılaştırma sonucu gerekir.");
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", s.dialogue);
    int asset = EdFindAsset(ref);
    if (asset < 0) return EdFail("Diyalog projede bulunamadı.");
    if (ed.playing) {
        ed.paused = true;
        EdPlayButtons();
    }
    ExWorkspaceOpen(asset);
    if (!ex.active || ex.kind != EX_DIALOGUE) return false;
    for (int j = 0; j < ex_dlg.choices; ++j)
        if (!strcmp(ex_dlg.choice[j].key, s.choice)) {
            ex_dlg_choice = j;
            ex_dlg_node = EdDlgNodeAt(&ex_dlg, ex_dlg.choice[j].node);
        }
    ExShowFields();
    char m[200];
    snprintf(m, sizeof(m), "Kaynak: %s satır %d, seçenek %s", s.file, s.line, s.choice);
    EdFail(m);
    EdStatus();
    return true;
}
static LRESULT CALLBACK SbProc(HWND w, UINT msg, WPARAM p, LPARAM l) {
    if (msg == WM_CLOSE) {
        ShowWindow(w, SW_HIDE);
        return 0;
    }
    if (msg == WM_SIZE) {
        int cw = LOWORD(l), ch = HIWORD(l), x = cw - 300;
        MoveWindow(sb_branch, 8, 8, x - 16, 300, TRUE);
        MoveWindow(sb_moments, 8, 40, x - 16, ch - 260, TRUE);
        int y = 40;
        int ids[2] = {SB_SEEK, SB_END};
        for (int i = 0; i < 2; ++i) MoveWindow(GetDlgItem(w, ids[i]), x + (i * 146), y, 140, 26, TRUE);
        y += 40;
        MoveWindow(sb_option, x, y, 284, 300, TRUE);
        y += 30;
        MoveWindow(sb_name, x, y, 284, 24, TRUE);
        y += 28;
        MoveWindow(GetDlgItem(w, SB_RETAKE), x, y, 284, 26, TRUE);
        y += 44;
        MoveWindow(sb_other, x, y, 284, 300, TRUE);
        y += 30;
        MoveWindow(GetDlgItem(w, SB_COMPARE), x, y, 284, 26, TRUE);
        y += 44;
        MoveWindow(GetDlgItem(w, SB_SOURCE), x, y, 284, 26, TRUE);
        MoveWindow(sb_text, 8, ch - 212, cw - 16, 204, TRUE);
        return 0;
    }
    if (msg == WM_COMMAND) {
        int id = LOWORD(p), event = HIWORD(p);
        if (id == SB_MOMENTS && event == LBN_SELCHANGE) {
            SbOptions();
            return 0;
        }
        if (id == SB_BRANCH && event == CBN_SELCHANGE) {
            int row = (int)SendMessageW(sb_branch, CB_GETCURSEL, 0, 0);
            if (row >= 0 && row < sb_branch_count && sb_branch_ids[row] != ReplayCurrent() && !SbBusy()) {
                if (ed.playing) {
                    ed.paused = true;
                    EdPlayButtons();
                }
                if (ReplaySelect(sb_branch_ids[row])) {
                    sb_waiting = sb_refresh_after = true;
                    SbSetText("Dal seciliyor...");
                } else
                    SbSetText(MagSaveError());
            }
            return 0;
        }
        if (event != BN_CLICKED) return 0;
        int row = (int)SendMessageW(sb_moments, LB_GETCURSEL, 0, 0);
        if (id == SB_SEEK) {
            if (SbBusy()) return 0;
            if (ed.playing) {
                ed.paused = true;
                EdPlayButtons();
            }
            if (StorySeek(row)) {
                sb_waiting = true;
                SbSetText("Ana gidiliyor (snapshot + yeniden yürütme)...");
            } else
                SbSetText(StoryText());
            return 0;
        }
        if (id == SB_END) {
            if (SbBusy()) return 0;
            if (ReplaySeek(ReplayLength())) {
                sb_waiting = true;
                mag_story_text[0] = 0;
                SbSetText("Dalin sonuna donuluyor...");
            } else
                SbSetText(MagSaveError());
            return 0;
        }
        if (id == SB_RETAKE) {
            int o = (int)SendMessageW(sb_option, CB_GETCURSEL, 0, 0);
            char name[64];
            if (SbBusy()) return 0;
            if (o < 0 || o >= sb_option_count || !ExText(sb_name, name, sizeof(name))) {
                SbSetText("Bir an, farklı bir seçenek ve dal adı seçin.");
                return 0;
            }
            if (ed.playing) {
                ed.paused = true;
                EdPlayButtons();
            }
            if (StoryRetake(row, sb_options[o], name)) {
                sb_waiting = sb_refresh_after = true;
                SbSetText("Yeni dal aciliyor; eski gelecek arka planda yeniden yurutuluyor...");
            } else
                SbSetText(StoryText());
            return 0;
        }
        if (id == SB_COMPARE) {
            int o = (int)SendMessageW(sb_other, CB_GETCURSEL, 0, 0);
            if (SbBusy()) return 0;
            if (o < 0 || o >= sb_branch_count) {
                SbSetText("Karşılaştırılacak dalı seçin.");
                return 0;
            }
            StoryCompare(ReplayCurrent(), sb_branch_ids[o]);
            SbSetText(StoryText());
            return 0;
        }
        if (id == SB_SOURCE) {
            if (!SbSource())
                SbSetText(ed.error);
            else
                SetForegroundWindow(ed_window);
            EdStatus();
            return 0;
        }
    }
    return DefWindowProcW(w, msg, p, l);
}
static HWND SbControl(const wchar_t* type, const wchar_t* text, DWORD style, int id) {
    HWND c = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, sb_window, (HMENU)(INT_PTR)id,
                             GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)ed_font, TRUE);
    return c;
}
static void SbOpen(void) {
    if (!ed.playing) {
        EdFail("Film şeridi Oynat sırasında açılır: oynayın, konuşmada seçim yapın, sonra açın.");
        EdStatus();
        return;
    }
    if (!sb_window) {
        WNDCLASSW wc = {0};
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpfnWndProc = SbProc;
        wc.lpszClassName = L"MagStoryboard";
        wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassW(&wc);
        sb_window =
            CreateWindowExW(WS_EX_TOOLWINDOW, L"MagStoryboard", L"Film şeridi — anlar, dallar, neden",
                            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 120, 120, 980, 640, ed_window, NULL, wc.hInstance, NULL);
        sb_branch = SbControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, SB_BRANCH);
        sb_moments = SbControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | WS_BORDER | WS_TABSTOP, SB_MOMENTS);
        SendMessageW(sb_moments, LB_SETHORIZONTALEXTENT, 1600, 0);
        SbControl(L"BUTTON", L"Bu ana git", WS_TABSTOP, SB_SEEK);
        SbControl(L"BUTTON", L"Dalın sonuna dön", WS_TABSTOP, SB_END);
        sb_option = SbControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, SB_OPTION);
        sb_name = SbControl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, SB_NAME);
        SendMessageW(sb_name, EM_SETLIMITTEXT, 60, 0);
        SbControl(L"BUTTON", L"Seçimi değiştir → yeni dal", WS_TABSTOP, SB_RETAKE);
        sb_other = SbControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, SB_OTHER);
        SbControl(L"BUTTON", L"Etkin dalla karşılaştır", WS_TABSTOP, SB_COMPARE);
        SbControl(L"BUTTON", L"Kaynağa git", WS_TABSTOP, SB_SOURCE);
        sb_text = SbControl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER, SB_TEXT);
        RECT r;
        GetClientRect(sb_window, &r);
        SendMessageW(sb_window, WM_SIZE, 0, MAKELPARAM(r.right, r.bottom));
    }
    ShowWindow(sb_window, SW_SHOW);
    SetForegroundWindow(sb_window);
    SbRefresh();
    SbSetText("Bir an seçin: Bu ana git (seçenekler ve nedenleri), Seçimi değiştir (yeni dal), Karşılaştır, Kaynağa git.");
}
// --check-storyboard: gecici projede oynanir; pencereden secim degistirilir, dallar karsilastirilir, kaynak acilir.
static bool SbProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-storyboard-probe-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    static const char* talk =
        "MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\nnode|n1|end|Ne yaparsın?\nchoice|n1|help|Yardım et.|n2|once|show|all|required\neffect|help|add|trust|10\nchoice|n1|rude|Kabalık et.|n2|repeat|show|all|required\n"
        "node|n2|end|Bir şey daha?\nchoice|n2|secret|Gizli geçit?|end|once|show|all|required\ncondition|secret|value|trust|ge|10\nchoice|n2|bye|Hoşça kal.|end|repeat|show|all|required\n";
    int stage = 0;
    bool ok = EdNewProject(folder, false);
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    ok = ok && EdOpenProject(manifest) && EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0 && EdAddGameName("trust", false);
    int dialogue = ok ? EdNewDialogue("guard", EdFindAsset("@character.guard")) : -1, room = EdFindAsset("@room.start");
    ok = ok && dialogue >= 0 && room >= 0;
    if (ok) {
        wchar_t path[1024];
        static char text[ED_TEXT_BYTES];
        ok = MagEditorAssetPath(ed.project.entries[dialogue].file, path, 1024) && EdWriteText(path, talk) &&
             MagEditorAssetPath(ed.project.entries[room].file, path, 1024) && EdRead(path, text, sizeof(text)) && EdRoomUnfoldText(text, sizeof(text));
        if (ok) {
            strcat_s(text, sizeof(text), "prop guard 236 410 30 24 AABBCC\n");
            ok = EdRoomStore(room, text) && EdBindTalk(room, "guard", dialogue);
        }
    }
    if (!ok) stage = 1;
    if (ok) {
        EdRefresh();
        ok = EdOpenRoom(room) && EdPlay(1280, 720);
        GameInput in = {0};
        for (int t = 0; ok && t < 12; ++t) {
            in = (GameInput){0};
            in.d.is_down = true;
            ok = Engine_Step(&in);
        }
        for (int t = 0; ok && t < 8 && !TalkActive(); ++t) {
            in = (GameInput){0};
            in.e.is_down = in.e.pressed = (t % 2) == 0;
            ok = Engine_Step(&in);
        }
        for (int k = 0; ok && k < 2; ++k) {
            in = (GameInput){0};
            in.e.is_down = in.e.pressed = true;
            ok = Engine_Step(&in);
            in = (GameInput){0};
            ok = ok && Engine_Step(&in);
        }
        for (int t = 0; ok && t < 90; ++t) {
            in = (GameInput){0};
            ok = Engine_Step(&in);
        }
        ok = ok && !TalkActive() && MagValue(0) == 10;
        if (!ok) stage = 2;
    }
    if (ok) {
        SbOpen();
        ok = sb_window && IsWindowVisible(sb_window) && sb_moment_count == 2;
        SendMessageW(sb_moments, LB_SETCURSEL, 0, 0);
        SbOptions();
        ok = ok && sb_option_count == 1 && !strcmp(sb_options[0], "rude");
        SetWindowTextW(sb_name, L"Kaba");
        SendMessageW(sb_window, WM_COMMAND, MAKEWPARAM(SB_RETAKE, BN_CLICKED), 0);
        for (int i = 0; i < 100000 && (SaveBusy() || StoryBusy()); ++i) {
            MagServiceSave(&ed_buffer);
            MagStoryService();
        }
        SbTick();
        wchar_t shown[2000];
        GetWindowTextW(sb_text, shown, 2000);
        ok = ok && ReplayCount() == 2 && wcsstr(shown, L"ayrıldı") && SendMessageW(sb_branch, CB_GETCOUNT, 0, 0) == 2;
        if (!ok) stage = 3;
    }
    if (ok) {
        SendMessageW(sb_other, CB_SETCURSEL, 0, 0);
        SendMessageW(sb_window, WM_COMMAND, MAKEWPARAM(SB_COMPARE, BN_CLICKED), 0);
        wchar_t shown[2000];
        GetWindowTextW(sb_text, shown, 2000);
        ok = wcsstr(shown, L"A 'rude'") && wcsstr(shown, L"B 'help'");
        if (!ok) stage = 4;
    }
    if (ok) {
        SendMessageW(sb_window, WM_COMMAND, MAKEWPARAM(SB_SOURCE, BN_CLICKED), 0);
        ok = ex.active && ex.kind == EX_DIALOGUE && ex_dlg_choice >= 0 && !strcmp(ex_dlg.choice[ex_dlg_choice].key, "help") &&
             ed.paused;
        RedrawWindow(sb_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        if (!ok) stage = 5;
    }
    ex.active = false;
    if (sb_window) ShowWindow(sb_window, SW_HIDE);
    if (ed.playing) EdStop();
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "storyboard probe stage %d: %s / %s / %s", stage, ed.error, MagSaveError(), StoryText());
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
