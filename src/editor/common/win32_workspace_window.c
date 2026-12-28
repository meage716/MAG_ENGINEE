// Rol calisma alanlari: cizim, pencere islemleri ve denetimlerin kurulusu (son parca).
static void ExPaint(HWND window, HDC given) {
    PAINTSTRUCT ps;
    HDC dc = given ? given : BeginPaint(window, &ps);
    RECT r;
    GetClientRect(window, &r);
    int w = r.right, h = r.bottom;
    if (w > 0 && h > 0 && w <= 4096 && h <= 2160) {
        size_t bytes = (size_t)w * h * 4;
        void* memory = realloc(ex_buffer.memory, bytes);
        if (memory) {
            ex_buffer = (GameOffscreenBuffer){memory, w, h, w * 4};
            mag_buffer = &ex_buffer;
            MagImageTarget(&ex_buffer);
            Clear(0x151B22);
            if (ex.active && ex.kind == EX_DIALOGUE)
                ExPaintDialogue(w, h);
            else if (ex.active && ex.kind == EX_FONT)
                ExPaintFont(w, h);
            else if (ex.active && ex.kind == EX_SCREEN)
                ExPaintScreen(w, h);
            else if (ex.kind == EX_ANIMATION)
                ExPaintSheet(w, h);
            else if (ex.kind == EX_UI) {
                MagWidgets old = mag_widgets;
                int oldw = mag_view_w, oldh = mag_view_h;
                u32 accent = mag_ui_accent;
                mag_view_w = w;
                mag_view_h = h;
                MagResetWidgets();
                UIScale(ex.ui.scale);
                UIAccent(ex.ui.accent);
                UIPanel(ex.ui.anchor, ex.ui.width, ex.ui.height);
                MagUIMessage(ex.ui.title);
                MagUIMessage(ex.ui.message);
                if (ex.ui.kind == 2) {
                    MagWidgetAdd(2, 2, "Ses", 1);
                    MagWidgetAdd(3, 3, "Ses duzeyi", 50);
                } else if (ex.ui.kind == 1)
                    MagWidgetAdd(1, 2, "Ayarlar", 0);
                MagWidgetAdd(1, 1, ex.ui.button, 0);
                UIEnd();
                MagDrawWidgets();
                mag_widgets = old;
                mag_view_w = oldw;
                mag_view_h = oldh;
                mag_ui_accent = accent;
            }
            mag_buffer = NULL;
            MagImageTarget(NULL);
            BITMAPINFO bi = {0};
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            SetDIBitsToDevice(dc, 0, 0, (DWORD)w, (DWORD)h, 0, 0, 0, (UINT)h, memory, &bi, DIB_RGB_COLORS);
        }
    }
    if (!given) EndPaint(window, &ps);
}
static LRESULT CALLBACK ExPreviewProc(HWND w, UINT m, WPARAM p, LPARAM l) {
    if (m == WM_PAINT) {
        ExPaint(w, NULL);
        return 0;
    }
    if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN || m == WM_MOUSEMOVE || m == WM_LBUTTONUP) {
        if (m != WM_MOUSEMOVE) SetFocus(w);
        if (ex.kind == EX_DIALOGUE)
            ExDlgMouse(m, (int)(short)LOWORD(l), (int)(short)HIWORD(l));
        else if (ex.kind == EX_SCREEN)
            ExScreenMouse(m, (int)(short)LOWORD(l), (int)(short)HIWORD(l));
        else
            ExMouse(m, (int)(short)LOWORD(l), (int)(short)HIWORD(l));
        return 0;
    }
    if (m == WM_CAPTURECHANGED && (ex_drag || ex_dlg_drag)) {
        ex_drag = 0;
        ex_dlg_drag = 0;
        InvalidateRect(w, NULL, FALSE);
        return 0;
    }
    if (m == WM_MOUSEWHEEL && ex.kind == EX_DIALOGUE) {
        ex_dlg_oy -= (int)(GET_WHEEL_DELTA_WPARAM(p) / 120 * 60);
        InvalidateRect(w, NULL, FALSE);
        return 0;
    }
    if (m == WM_MOUSEWHEEL) {
        ex_scroll -= (f32)GET_WHEEL_DELTA_WPARAM(p) / 120.0f * 48.0f;
        InvalidateRect(w, NULL, FALSE);
        return 0;
    }
    if (m == WM_PRINTCLIENT) {
        ExPaint(w, (HDC)p);
        return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(w, m, p, l);
}
static LRESULT CALLBACK ExProc(HWND w, UINT m, WPARAM p, LPARAM l) {
    if (m == WM_SIZE) return 0;
    if (m == WM_COMMAND) {
        int id = LOWORD(p), event = HIWORD(p);
        if (ex_refreshing) return 0;
        if (ex_book_mode) {
            if (ExBookCommand(id, event)) return 0;
        } else if (ExDlgCommand(id, event) || ExSceneCommand(id, event) || ExFontCommand(id, event) ||
                   ExScreenCommand(id, event) || ExTplCommand(id, event))
            return 0;
        if ((id >= EX_FIELD && id < EX_FIELD + 9 && event == EN_CHANGE) || (id == EX_CODE_TEXT && event == EN_CHANGE)) {
            ex_pending = true;
            if (id == EX_CODE_TEXT) ExCompletions();
            ExCaption();
            return 0;
        }
        if ((id == EX_IMAGE || id == EX_TEMPLATE || id == EX_ANCHOR) && event == CBN_SELCHANGE) {
            ex_pending = true;
            ExCaption();
            return 0;
        }
        if ((id == EX_CLIP || id == EX_DIRECTION || id == EX_FRAME) && event == CBN_SELCHANGE) {
            if (!ExApply()) {
                EdStatus();
                SendMessageW(ex_clip, CB_SETCURSEL, (WPARAM)ex_selected_clip, 0);
                return 0;
            }
            if (id == EX_CLIP) {
                ex_selected_clip = (int)SendMessageW(ex_clip, CB_GETCURSEL, 0, 0);
                ex_selected_frame = 0;
                ExShowFields();
                ExReveal();
            } else if (id == EX_DIRECTION)
                ex_selected_direction = (int)SendMessageW(ex_direction, CB_GETCURSEL, 0, 0);
            else
                ex_selected_frame = (int)SendMessageW(ex_frame, CB_GETCURSEL, 0, 0);
            InvalidateRect(ex_preview, NULL, FALSE);
            return 0;
        }
        if (id == EX_COMPLETE) {
            int row = (int)SendMessageW(ex_complete, LB_GETCURSEL, 0, 0);
            if (row >= 0) {
                const MlSignature* sig = &mag_script_signatures[ex_completion_rows[row]];
                if (event == LBN_SELCHANGE) {
                    for (int i = 0; i < (int)(sizeof(ex_help) / sizeof(ex_help[0])); ++i)
                        if (!strcmp(sig->name, ex_help[i].name)) {
                            char help[1800];
                            snprintf(help, sizeof(help), "%s\r\n\r\n%s\r\n\r\n%s", ex_help[i].signature, ex_help[i].summary,
                                     ex_help[i].example);
                            ExSet(ex_labels[0], help);
                            break;
                        }
                } else if (event == LBN_DBLCLK) {
                    DWORD a = 0, b = 0;
                    SendMessageW(ex_code, EM_GETSEL, (WPARAM)&a, (LPARAM)&b);
                    wchar_t* all = malloc(((size_t)GetWindowTextLengthW(ex_code) + 1) * sizeof(wchar_t));
                    if (all) {
                        GetWindowTextW(ex_code, all, GetWindowTextLengthW(ex_code) + 1);
                        DWORD start = a;
                        while (start > 0 && ((all[start - 1] >= 'a' && all[start - 1] <= 'z') ||
                                             (all[start - 1] >= 'A' && all[start - 1] <= 'Z') || all[start - 1] == '_'))
                            --start;
                        free(all);
                        wchar_t name[100];
                        swprintf_s(name, 100, L"%hs()", sig->name);
                        SendMessageW(ex_code, EM_SETSEL, start, b);
                        SendMessageW(ex_code, EM_REPLACESEL, TRUE, (LPARAM)name);
                        DWORD caret = start + (DWORD)wcslen(name) - (sig->argc ? 1u : 0u);
                        SendMessageW(ex_code, EM_SETSEL, caret, caret);
                        SetFocus(ex_code);
                    }
                }
            }
            return 0;
        }
        if (id == EX_EVENTS && event == LBN_SELCHANGE) {
            int row = (int)SendMessageW(ex_events, LB_GETCURSEL, 0, 0);
            if (row >= 0 && !ex_pending) {
                ex_selected_clip = ex.anim.events[row].clip;
                ex_selected_frame = ex.anim.events[row].frame;
                SendMessageW(ex_event, CB_SETCURSEL, (WPARAM)ex.anim.events[row].id, 0);
                ExShowFields();
            }
            return 0;
        }
        if (id == EX_NOTE_LIST && event == LBN_SELCHANGE) {
            int row = (int)SendMessageW(ex_note_list, LB_GETCURSEL, 0, 0);
            if (row >= 0 && ex_note_rows[row] >= 0) {
                ExNote* note = &ex_notes[ex_note_rows[row]];
                wchar_t detail[1200], body[1024];
                EdWide(note->body, body, 1024);
                swprintf_s(detail, 1200, L"#%d | Yazar kimliği: %hs | Bağlı not: %d\r\n%ls", note->sequence, note->author,
                           note->parent, body);
                ExSet(ex_note_detail, note->body);
                FILETIME ft;
                ULARGE_INTEGER time;
                time.QuadPart = note->time;
                ft.dwLowDateTime = time.LowPart;
                ft.dwHighDateTime = time.HighPart;
                SYSTEMTIME utc;
                FileTimeToSystemTime(&ft, &utc);
                swprintf_s(detail, 1200, L"#%d | %04u-%02u-%02u %02u:%02u UTC | Yazar: %hs | Bağlı not: %d", note->sequence,
                           utc.wYear, utc.wMonth, utc.wDay, utc.wHour, utc.wMinute, note->author, note->parent);
                SetWindowTextW(ex_caption, detail);
            }
            return 0;
        }
        if (event != BN_CLICKED) return 0;
        if (id == EX_LOOP) {
            ex_pending = true;
            ExCaption();
            return 0;
        }
        if (id == EX_UICOLOR) {
            static COLORREF custom[16];
            CHOOSECOLORW pick = {0};
            pick.lStructSize = sizeof(pick);
            pick.hwndOwner = w;
            pick.lpCustColors = custom;
            pick.Flags = CC_FULLOPEN | CC_RGBINIT;
            pick.rgbResult = RGB((ex.ui.accent >> 16) & 255, (ex.ui.accent >> 8) & 255, ex.ui.accent & 255);
            if (ChooseColorW(&pick)) {
                wchar_t hex[16];
                swprintf_s(hex, 16, L"%02X%02X%02X", (unsigned)GetRValue(pick.rgbResult), (unsigned)GetGValue(pick.rgbResult),
                           (unsigned)GetBValue(pick.rgbResult));
                SetWindowTextW(ex_fields[6], hex);
            }
            return 0;
        }
        if (id == EX_APPLY) {
            if (ExApply()) {
                if (ex.kind != EX_CODE)
                    ExShowFields();
                else {
                    EdFail("Derleme başarılı. Kaydet ile diske yazabilirsiniz.");
                    EdStatus();
                }
            }
            return 0;
        }
        if (id == EX_EVENT_ADD || id == EX_EVENT_DEL) {
            if (ExApply()) {
                int eventid = (int)SendMessageW(ex_event, CB_GETCURSEL, 0, 0);
                if (eventid >= 0 && ExEvent(ex_selected_clip, ex_selected_frame, eventid, id == EX_EVENT_DEL)) ExShowFields();
            }
            EdStatus();
            return 0;
        }
        if (id == EX_NOTE_ADD || id == EX_NOTE_DONE) {
            char name[96], body[1024];
            int parent = 0;
            if (!ExText(ex_note_author, name, sizeof(name))) return 0;
            if (id == EX_NOTE_DONE) {
                int row = (int)SendMessageW(ex_note_list, LB_GETCURSEL, 0, 0);
                if (row < 0 || ex_note_rows[row] < 0) return 0;
                parent = ex_notes[ex_note_rows[row]].parent ? ex_notes[ex_note_rows[row]].parent
                                                            : ex_notes[ex_note_rows[row]].sequence;
                strcpy_s(body, sizeof(body), "Tamamlandi");
            } else if (!ExText(ex_note_text, body, sizeof(body)))
                return 0;
            if (ExNoteAdd(ex_note_asset, name, body, parent)) {
                if (id == EX_NOTE_ADD) SetWindowTextW(ex_note_text, L"");
                ExNotesRefresh();
                ed.error[0] = 0;
            }
            EdStatus();
            return 0;
        }
    }
    return DefWindowProcW(w, m, p, l);
}
static void ExInit(HINSTANCE instance) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = ExProc;
    wc.lpszClassName = L"MagWorkspace";
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);
    wc.lpfnWndProc = ExPreviewProc;
    wc.lpszClassName = L"MagAssetPreview";
    wc.hbrBackground = NULL;
    RegisterClassW(&wc);
    ex_window = CreateWindowExW(WS_EX_CONTROLPARENT, L"MagWorkspace", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 800, 600, ed_window,
                                NULL, instance, NULL);
    ex_caption = ExControl(L"STATIC", L"", 0, 0);
    ex_preview = CreateWindowW(L"MagAssetPreview", L"", WS_CHILD | WS_BORDER, 0, 0, 400, 400, ex_window, NULL, instance, NULL);
    for (int i = 0; i < 9; ++i) {
        ex_labels[i] = ExControl(L"STATIC", L"", 0, 0);
        ex_fields[i] = ExControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, EX_FIELD + i);
        SendMessageW(ex_fields[i], EM_SETLIMITTEXT, 255, 0);
    }
    ExControl(L"BUTTON", L"Uygula", WS_TABSTOP, EX_APPLY);
    ExControl(L"BUTTON", L"Renk seç", WS_TABSTOP, EX_UICOLOR);
    ex_loop = ExControl(L"BUTTON", L"Animasyonu tekrarla", BS_AUTOCHECKBOX | WS_TABSTOP, EX_LOOP);
    ex_clip = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_CLIP);
    for (int i = 0; i < MAG_ANIM_COUNT; ++i) SendMessageW(ex_clip, CB_ADDSTRING, 0, (LPARAM)ex_clip_names[i]);
    ex_direction = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_DIRECTION);
    const wchar_t* directions[] = {L"Aşağı", L"Sol", L"Sağ", L"Yukarı"};
    for (int i = 0; i < 4; ++i) SendMessageW(ex_direction, CB_ADDSTRING, 0, (LPARAM)directions[i]);
    ex_frame = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_FRAME);
    ex_image = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_IMAGE);
    ex_event = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_EVENT);
    for (int i = 0; i < 64; ++i) {
        wchar_t label[80];
        swprintf_s(label, 80,
                   i == 0   ? L"Sol ayak teması (%d)"
                   : i == 1 ? L"Sağ ayak teması (%d)"
                   : i == 2 ? L"Vuruş işareti (%d)"
                   : i == 3 ? L"İptal penceresi açılır (%d)"
                   : i == 4 ? L"İptal penceresi kapanır (%d)"
                            : L"Özel olay %d",
                   i);
        SendMessageW(ex_event, CB_ADDSTRING, 0, (LPARAM)label);
    }
    SendMessageW(ex_event, CB_SETCURSEL, 0, 0);
    ex_tool = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_TOOL);
    {
        const wchar_t* tools[] = {L"Araç: kareleri seç (klip)", L"Araç: sayfayı böl (ilk kareyi çiz)", L"Araç: pivot noktası",
                                  L"Araç: el noktası", L"Araç: ayak noktası"};
        for (int i = 0; i < 5; ++i) SendMessageW(ex_tool, CB_ADDSTRING, 0, (LPARAM)tools[i]);
        SendMessageW(ex_tool, CB_SETCURSEL, 0, 0);
    }
    ex_all = ExControl(L"BUTTON", L"Noktayı bu yönün tüm karelerine uygula", BS_AUTOCHECKBOX | WS_TABSTOP, EX_POINT_ALL);
    ex_dlg_speaker = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_SPEAKER);
    ex_dlg_text = ExControl(L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, EX_DLG_TEXT);
    SendMessageW(ex_dlg_text, EM_SETLIMITTEXT, 2048, 0);
    ex_dlg_once = ExControl(L"BUTTON", L"Bir kez", BS_AUTOCHECKBOX | WS_TABSTOP, 0);
    ex_dlg_hide = ExControl(L"BUTTON", L"Gizli", BS_AUTOCHECKBOX | WS_TABSTOP, 0);
    ex_dlg_any = ExControl(L"BUTTON", L"Herhangi", BS_AUTOCHECKBOX | WS_TABSTOP, 0);
    ex_dlg_rules = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER, 0);
    ex_dlg_effects = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER, 0);
    ex_dlg_kind = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_DLG_KIND);
    {
        const wchar_t* k[5] = {L"Bayrak", L"Değer", L"Eşya", L"Görev durumu", L"Görev adımı"};
        for (int i = 0; i < 5; ++i) SendMessageW(ex_dlg_kind, CB_ADDSTRING, 0, (LPARAM)k[i]);
        SendMessageW(ex_dlg_kind, CB_SETCURSEL, 1, 0);
    }
    ex_dlg_name = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_NAME);
    ex_dlg_op = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_DLG_OP);
    {
        const wchar_t* o[6] = {L"=", L"≠", L"≥", L"≤", L">", L"<"};
        for (int i = 0; i < 6; ++i) SendMessageW(ex_dlg_op, CB_ADDSTRING, 0, (LPARAM)o[i]);
        SendMessageW(ex_dlg_op, CB_SETCURSEL, 2, 0);
    }
    ex_dlg_value = ExControl(L"COMBOBOX", L"", CBS_DROPDOWN | WS_TABSTOP | WS_VSCROLL, EX_DLG_VALUE);
    ex_dlg_amount = ExControl(L"COMBOBOX", L"", CBS_DROPDOWN | WS_TABSTOP | WS_VSCROLL, EX_DLG_AMOUNT);
    {
        const wchar_t* v[6] = {L"0", L"1", L"2", L"3", L"5", L"10"};
        for (int i = 0; i < 6; ++i) {
            SendMessageW(ex_dlg_value, CB_ADDSTRING, 0, (LPARAM)v[i]);
            SendMessageW(ex_dlg_amount, CB_ADDSTRING, 0, (LPARAM)v[i]);
        }
        SetWindowTextW(ex_dlg_value, L"1");
        SetWindowTextW(ex_dlg_amount, L"1");
    }
    ex_dlg_effect = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_EFFECT_KIND);
    {
        const wchar_t* e[8] = {L"Bayrak koy", L"Değer ata",    L"Değer ekle",    L"Eşya ver",
                               L"Eşya al",    L"Görev başlat", L"Görev ilerlet", L"Görev başarısız"};
        for (int i = 0; i < 8; ++i) SendMessageW(ex_dlg_effect, CB_ADDSTRING, 0, (LPARAM)e[i]);
        SendMessageW(ex_dlg_effect, CB_SETCURSEL, 2, 0);
    }
    ex_dlg_target = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_TARGET);
    ex_scr_res = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_SCR_RES);
    {
        const wchar_t* r[5] = {L"Çözünürlük: tasarım", L"800 x 600", L"1366 x 768", L"1920 x 1080", L"2560 x 1440"};
        for (int i = 0; i < 5; ++i) SendMessageW(ex_scr_res, CB_ADDSTRING, 0, (LPARAM)r[i]);
        SendMessageW(ex_scr_res, CB_SETCURSEL, 0, 0);
    }
    ex_scr_text = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_SCR_TEXT);
    ex_scr_info = ExControl(L"STATIC", L"", 0, 0);
    ex_scr_kind = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_SCR_KIND);
    {
        const wchar_t* k[SC_KINDS] = {L"Panel", L"Metin",    L"Resim", L"Düğme", L"Aç/kapa", L"Ayar (kaydırıcı)",
                               L"Liste", L"Gösterge", L"Harita", L"Seçim", L"Akan yazı"};
        for (int i = 0; i < SC_KINDS; ++i) SendMessageW(ex_scr_kind, CB_ADDSTRING, 0, (LPARAM)k[i]);
        SendMessageW(ex_scr_kind, CB_SETCURSEL, 3, 0);
    }
    {
        struct {
            int id;
            const wchar_t* label;
        } b[] = {{EX_SCR_ADD, L"Ekle"},    {EX_SCR_DEL, L"Sil"}, {EX_SCR_A0, L"Sola"},
                 {EX_SCR_A1, L"Ortala ↔"}, {EX_SCR_A2, L"Sağa"}, {EX_SCR_A3, L"Üste"},
                 {EX_SCR_A4, L"Ortala ↕"}, {EX_SCR_A5, L"Alta"}, {EX_SCR_RAW, L"Metin görünümü"}};
        for (int i = 0; i < 9; ++i) ExControl(L"BUTTON", b[i].label, WS_TABSTOP, b[i].id);
    }
    ex_dlg_lang = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_LANG);
    ex_dlg_tag = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_DLG_TAG_LIST);
    ExControl(L"BUTTON", L"Etiket ekle", WS_TABSTOP, EX_DLG_TAG);
    ex_dlg_present = ExControl(L"STATIC", L"", 0, 0);
    ex_book_font = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_BOOK_FONT_LIST);
    ExControl(L"BUTTON", L"Konuşma fontunu kaydet", WS_TABSTOP, EX_BOOK_FONT);
    ExControl(L"BUTTON", L"Oyunun varsayılan fontu yap", WS_TABSTOP, EX_FONT_DEFAULT);
    ex_book_image = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_BOOK_IMAGE);
    ExControl(L"BUTTON", L"Portre ekle / değiştir", WS_TABSTOP, EX_BOOK_PORTRAIT);
    {
        struct {
            int id;
            const wchar_t* label;
        } b[] = {{EX_DLG_APPLY, L"Metni ve ayarları uygula"},
                 {EX_DLG_NODE, L"Düğüm ekle"},
                 {EX_DLG_CHOICE, L"Seçenek ekle"},
                 {EX_DLG_DELETE, L"Sil"},
                 {EX_DLG_ENTRY, L"Giriş yap"},
                 {EX_DLG_RULE, L"Koşul ekle"},
                 {EX_DLG_EFFECT, L"Etki ekle"},
                 {EX_DLG_REMOVE, L"Seçili koşul/etkiyi kaldır"},
                 {EX_DLG_TALK, L"Nesneye bağla…"},
                 {EX_DLG_TEXTS, L"Metin tablosu"}};
        for (int i = 0; i < 10; ++i) ExControl(L"BUTTON", b[i].label, WS_TABSTOP, b[i].id);
    }
    {
        HWND c[] = {ex_dlg_speaker,
                    ex_dlg_text,
                    ex_dlg_once,
                    ex_dlg_hide,
                    ex_dlg_any,
                    ex_dlg_rules,
                    ex_dlg_effects,
                    ex_dlg_kind,
                    ex_dlg_name,
                    ex_dlg_op,
                    ex_dlg_value,
                    ex_dlg_effect,
                    ex_dlg_target,
                    ex_dlg_amount,
                    GetDlgItem(ex_window, EX_DLG_APPLY),
                    GetDlgItem(ex_window, EX_DLG_NODE),
                    GetDlgItem(ex_window, EX_DLG_CHOICE),
                    GetDlgItem(ex_window, EX_DLG_DELETE),
                    GetDlgItem(ex_window, EX_DLG_ENTRY),
                    GetDlgItem(ex_window, EX_DLG_RULE),
                    GetDlgItem(ex_window, EX_DLG_EFFECT),
                    GetDlgItem(ex_window, EX_DLG_REMOVE),
                    GetDlgItem(ex_window, EX_DLG_TALK),
                    GetDlgItem(ex_window, EX_DLG_TEXTS),
                    ex_dlg_tag,
                    GetDlgItem(ex_window, EX_DLG_TAG),
                    ex_dlg_present,
                    ex_dlg_lang};
        for (int i = 0; i < 28; ++i) ex_dlg_controls[i] = c[i];
        ex_dlg_control_count = 28;
    }
    ex_scene_pick = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_SCENE_PICK);
    ex_scene_list = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | WS_BORDER | WS_TABSTOP, EX_SCENE_LIST);
    SendMessageW(ex_scene_list, LB_SETHORIZONTALEXTENT, 1600, 0);
    ex_scene_kind = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_SCENE_KIND);
    for (int i = 0; i < SCN_KINDS; ++i) SendMessageW(ex_scene_kind, CB_ADDSTRING, 0, (LPARAM)ex_scene_labels[i]);
    SendMessageW(ex_scene_kind, CB_SETCURSEL, 0, 0);
    {
        struct {
            int id;
            const wchar_t* label;
        } b[] = {{EX_SCENE_TOGGLE, L"Sahne görünümü"},
                 {EX_SCENE_ADD, L"Adım ekle"},
                 {EX_SCENE_SET, L"Adımı güncelle"},
                 {EX_SCENE_DEL, L"Sil"},
                 {EX_SCENE_UP, L"Yukarı"},
                 {EX_SCENE_DOWN, L"Aşağı"},
                 {EX_SCENE_NEW, L"Yeni sahne"}};
        for (int i = 0; i < 7; ++i) ExControl(L"BUTTON", b[i].label, WS_TABSTOP, b[i].id);
    }
    ex_book_list = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, EX_BOOK_LIST);
    ex_book_steps = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, EX_BOOK_STEPS);
    for (int i = 1; i <= 10; ++i) {
        wchar_t t[24];
        swprintf_s(t, 24, L"%d adım", i);
        SendMessageW(ex_book_steps, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(ex_book_steps, CB_SETCURSEL, 0, 0);
    {
        struct {
            int id;
            const wchar_t* label;
        } b[] = {{EX_BOOK_SAVE, L"Kaydet"},          {EX_BOOK_LORE, L"Yeni lore kaydı"}, {EX_BOOK_DELETE, L"Sil"},
                 {EX_BOOK_FLAG, L"Bayrak ekle"},     {EX_BOOK_VALUE, L"Değer ekle"},     {EX_BOOK_QUEST, L"Yeni görev"},
                 {EX_BOOK_DIALOGUE, L"Yeni diyalog"}};
        for (int i = 0; i < 7; ++i) ExControl(L"BUTTON", b[i].label, WS_TABSTOP, b[i].id);
    }
    ExControl(L"BUTTON", L"Olay ekle", WS_TABSTOP, EX_EVENT_ADD);
    ExControl(L"BUTTON", L"Olay kaldır", WS_TABSTOP, EX_EVENT_DEL);
    ex_events = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_TABSTOP | WS_VSCROLL | WS_BORDER, EX_EVENTS);
    ex_template = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_TEMPLATE);
    const wchar_t* templates[] = {L"Bilgi paneli", L"Ana menü", L"Ses ayarları"};
    for (int i = 0; i < 3; ++i) SendMessageW(ex_template, CB_ADDSTRING, 0, (LPARAM)templates[i]);
    ex_anchor = ExControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, EX_ANCHOR);
    const wchar_t* anchors[] = {L"Sol üst", L"Sağ üst", L"Orta", L"Sol alt", L"Sağ alt"};
    for (int i = 0; i < 5; ++i) SendMessageW(ex_anchor, CB_ADDSTRING, 0, (LPARAM)anchors[i]);
    ex_code = ExControl(L"EDIT", L"",
                        WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                        EX_CODE_TEXT);
    SendMessageW(ex_code, EM_SETLIMITTEXT, EX_BYTES - 1, 0);
    ex_complete = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_TABSTOP | WS_VSCROLL | WS_BORDER, EX_COMPLETE);
    ex_note_list = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | WS_BORDER, EX_NOTE_LIST);
    SendMessageW(ex_note_list, LB_SETHORIZONTALEXTENT, 2600, 0);
    ex_note_detail = ExControl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0);
    ex_note_author = ExControl(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, EX_NOTE_AUTHOR);
    SendMessageW(ex_note_author, EM_SETCUEBANNER, TRUE, (LPARAM)L"Görünen adınız");
    SendMessageW(ex_note_author, EM_SETLIMITTEXT, 95, 0);
    ex_note_text = ExControl(L"EDIT", L"", ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, EX_NOTE_TEXT);
    SendMessageW(ex_note_text, EM_SETLIMITTEXT, 1023, 0);
    ExControl(L"BUTTON", L"Not ekle", WS_TABSTOP, EX_NOTE_ADD);
    ExControl(L"BUTTON", L"Tamamlandı olarak işaretle", WS_TABSTOP, EX_NOTE_DONE);
    ex_tpl_list = ExControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, EX_TPL_LIST);
    {
        struct {
            int id;
            const wchar_t* label;
        } b[] = {{EX_TPL_OWN, L"Bu şablonda değiştir"},
                 {EX_TPL_INHERIT, L"Mirasa döndür"},
                 {EX_TPL_VARIANT, L"Yeni varyant…"},
                 {EX_TPL_PLACE, L"Açık odaya yerleştir"}};
        for (int i = 0; i < 4; ++i) ExControl(L"BUTTON", b[i].label, WS_TABSTOP, b[i].id);
    }
}
// Ortak Geri al / Yinele (25.1b): hangi aracta yapildiysa son adim (editor_journal.c EdUndoAll); gorunen alan yenilenir.
static void EdUndoAction(bool redo) {
    ed_pending = false;
    ed.error[0] = 0;
    int which = EdUndoAll(redo);
    if (ex_visible && !ex_notes_mode) {
        if (!ex.active)
            ExWorkspaceClose(false);
        else {
            ExShowFields();
            InvalidateRect(ex_preview, NULL, FALSE);
        }
    }
    EdRefresh();
    if (ed.error[0]) {
        EdStatus();
        return;
    }
    (void)which;
    wchar_t text[256];
    EdWide(ed_journal.last, text, 256);
    SetWindowTextW(ed_status, text);
}
