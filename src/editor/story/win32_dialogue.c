// Senarist: diyalog grafigi.
// Diyalog grafigi (Asama 20.1): dugumler kutu, secenekler kutunun satirlari; sagdaki kare = baglanti ucu. Ucu bir
// dugume surukle: baglanti; bosluga birak: son (end). Kutuyu surukle: tasi; bos alani surukle: kaydir. Sag panel:
// metin, secenek ayarlari, adli kosul ve etkiler (listeden), dugum/secenek ekle-sil, giris, nesneye bagla, metin tablosu.
#define EX_DLG_W 230
static int ExDlgNodeHeight(int i) {
    int rows = 0;
    for (int j = 0; j < ex_dlg.choices; ++j)
        if (!strcmp(ex_dlg.choice[j].node, ex_dlg.node[i].key)) ++rows;
    return 58 + rows * 20;
}
static int ExDlgRow(int node, int j) {
    int r = 0;
    for (int k = 0; k < j; ++k)
        if (!strcmp(ex_dlg.choice[k].node, ex_dlg.node[node].key)) ++r;
    return r;
}
static void ExDlgScreen(int i, f32* x, f32* y) {
    bool moving = ex_dlg_drag == 1 && ex_dlg_drag_node == i;
    *x = (f32)((moving ? ex_dlg_mx : ex_dlg.node[i].x) - ex_dlg_ox);
    *y = (f32)((moving ? ex_dlg_my : ex_dlg.node[i].y) - ex_dlg_oy);
}
static void ExDlgLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 color) {
    f32 dx = x1 - x0, dy = y1 - y0;
    int steps = (int)fmaxf(fabsf(dx), fabsf(dy)) / 2 + 1;
    if (steps > 2000) steps = 2000;
    for (int s = 0; s <= steps; ++s) {
        f32 t = (f32)s / (f32)steps;
        Rect(x0 + dx * t - 1, y0 + dy * t - 1, 2, 2, color);
    }
}
static void ExDlgPort(int node, int choice, f32* x, f32* y) {
    f32 nx, ny;
    ExDlgScreen(node, &nx, &ny);
    *x = nx + EX_DLG_W;
    *y = choice < 0 ? ny + 12 : ny + 58 + ExDlgRow(node, choice) * 20 + 8;
}
static void ExDlgClip(char* out, size_t cap, const char* text, size_t limit) {
    size_t n = 0;
    for (; text[n] && n < limit && n + 1 < cap; ++n) out[n] = text[n];
    if (text[n] && n >= 3) {
        out[n - 1] = out[n - 2] = out[n - 3] = '.';
    }
    out[n] = 0;
}
static void ExPaintDialogue(int w, int h) {
    Rect(0, 0, (f32)w, (f32)h, 0x151B22);
    // Baglantilar.
    for (int i = 0; i < ex_dlg.nodes; ++i) {
        if (strcmp(ex_dlg.node[i].next, "end")) {
            int t = EdDlgNodeAt(&ex_dlg, ex_dlg.node[i].next);
            if (t >= 0) {
                f32 x0, y0, x1, y1;
                ExDlgPort(i, -1, &x0, &y0);
                ExDlgScreen(t, &x1, &y1);
                ExDlgLine(x0, y0, x1, y1 + 12, 0x5E7C99);
            }
        }
    }
    for (int j = 0; j < ex_dlg.choices; ++j) {
        int n = EdDlgNodeAt(&ex_dlg, ex_dlg.choice[j].node), t = EdDlgNodeAt(&ex_dlg, ex_dlg.choice[j].next);
        if (n >= 0 && t >= 0) {
            f32 x0, y0, x1, y1;
            ExDlgPort(n, j, &x0, &y0);
            ExDlgScreen(t, &x1, &y1);
            ExDlgLine(x0, y0, x1, y1 + 12, j == ex_dlg_choice ? 0xFFD27A : 0xBFA77A);
        }
    }
    for (int i = 0; i < ex_dlg.nodes; ++i) {
        f32 x, y;
        ExDlgScreen(i, &x, &y);
        int hgt = ExDlgNodeHeight(i);
        bool sel = i == ex_dlg_node && ex_dlg_choice < 0, entry = !strcmp(ex_dlg.node[i].key, ex_dlg.entry);
        Rect(x, y, EX_DLG_W, (f32)hgt, 0x222B35);
        Rect(x, y, EX_DLG_W, 24, entry ? 0x3B4A3A : 0x2E3A46);
        ExOutline(x, y, EX_DLG_W, (f32)hgt, sel ? 2.0f : 1.0f, sel ? 0xFFD27A : 0x46505A);
        char label[160], line[64];
        snprintf(label, sizeof(label), "%s%s", ex_dlg.node[i].key, entry ? "  GIRIS" : "");
        TextScale(x + 6, y + 5, 0xE6E6E6, label, 1.0f);
        ExDlgClip(line, sizeof(line), ex_dlg.node[i].text, 26);
        TextScale(x + 6, y + 30, 0xC8CDD2, line, 1.0f);
        if (strlen(ex_dlg.node[i].text) > 26) {
            ExDlgClip(line, sizeof(line), ex_dlg.node[i].text + 26, 26);
            TextScale(x + 6, y + 42, 0xC8CDD2, line, 1.0f);
        }
        Rect(x + EX_DLG_W - 6, y + 8, 8, 8, strcmp(ex_dlg.node[i].next, "end") ? 0x5E7C99 : 0x6A737D);
        for (int j = 0; j < ex_dlg.choices; ++j)
            if (!strcmp(ex_dlg.choice[j].node, ex_dlg.node[i].key)) {
                f32 ry = y + 58 + ExDlgRow(i, j) * 20;
                bool cs = j == ex_dlg_choice;
                Rect(x + 2, ry, EX_DLG_W - 4, 18, cs ? 0x4A5F73 : 0x2A3440);
                ExDlgClip(line, sizeof(line), ex_dlg.choice[j].text, 22);
                snprintf(label, sizeof(label), "%s%s%s", ex_dlg.choice[j].hidden ? "- " : "> ", line,
                         ex_dlg.choice[j].rules ? "  K" : "");
                TextScale(x + 6, ry + 4, 0xE6E6E6, label, 1.0f);
                Rect(x + EX_DLG_W - 6, ry + 4, 8, 8, strcmp(ex_dlg.choice[j].next, "end") ? 0xBFA77A : 0x6A737D);
            }
    }
    if (ex_dlg_drag == 2) {
        f32 x0, y0;
        ExDlgPort(ex_dlg_drag_node, ex_dlg_drag_choice, &x0, &y0);
        ExDlgLine(x0, y0, (f32)ex_dlg_mx, (f32)ex_dlg_my, 0x71CBA5);
    }
    TextScale(8, (f32)h - 18, 0x8A949E, "KUTU: TAŞI   UÇ: BAĞLA (BOŞLUK = SON)   BOŞ ALAN: KAYDIR   K: KOŞULLU", 1.0f);
}
// Isabet: dugum, secenek satiri ya da uc (port). Donus: dugum (yoksa -1).
static int ExDlgHit(int mx, int my, int* choice, bool* port) {
    *choice = -1;
    *port = false;
    for (int i = ex_dlg.nodes - 1; i >= 0; --i) {
        f32 x, y;
        ExDlgScreen(i, &x, &y);
        int hgt = ExDlgNodeHeight(i);
        if (mx < x || mx > x + EX_DLG_W + 6 || my < y || my > y + hgt) continue;
        for (int j = 0; j < ex_dlg.choices; ++j)
            if (!strcmp(ex_dlg.choice[j].node, ex_dlg.node[i].key)) {
                f32 ry = y + 58 + ExDlgRow(i, j) * 20;
                if (my >= ry && my < ry + 18) {
                    *choice = j;
                    *port = mx >= x + EX_DLG_W - 10;
                    return i;
                }
            }
        *port = my < y + 24 && mx >= x + EX_DLG_W - 10;
        return i;
    }
    return -1;
}
static void ExDlgMouse(UINT m, int mx, int my) {
    if (ex.kind != EX_DIALOGUE || !ex.active) return;
    if (m == WM_LBUTTONDOWN) {
        int choice;
        bool port;
        int node = ExDlgHit(mx, my, &choice, &port);
        ex_dlg_mx = mx;
        ex_dlg_my = my;
        if (node < 0) {
            ex_dlg_drag = 3;
            ex_dlg_px = mx;
            ex_dlg_py = my;
            SetCapture(ex_preview);
            return;
        }
        ex_dlg_node = node;
        ex_dlg_choice = choice;
        if (port) {
            ex_dlg_drag = 2;
            ex_dlg_drag_node = node;
            ex_dlg_drag_choice = choice;
        } else {
            ex_dlg_drag = 1;
            ex_dlg_drag_node = node;
            ex_dlg_px = mx - ex_dlg.node[node].x;
            ex_dlg_py = my - ex_dlg.node[node].y;
            ex_dlg_mx = ex_dlg.node[node].x;
            ex_dlg_my = ex_dlg.node[node].y;
        }
        SetCapture(ex_preview);
        ExShowFields();
        return;
    }
    if (m == WM_MOUSEMOVE && ex_dlg_drag) {
        if (ex_dlg_drag == 1) {
            ex_dlg_mx = mx - ex_dlg_px;
            ex_dlg_my = my - ex_dlg_py;
        } else if (ex_dlg_drag == 2) {
            ex_dlg_mx = mx;
            ex_dlg_my = my;
        } else {
            ex_dlg_ox -= mx - ex_dlg_px;
            ex_dlg_oy -= my - ex_dlg_py;
            ex_dlg_px = mx;
            ex_dlg_py = my;
        }
        InvalidateRect(ex_preview, NULL, FALSE);
        return;
    }
    if (m == WM_LBUTTONUP && ex_dlg_drag) {
        int kind = ex_dlg_drag;
        ex_dlg_drag = 0;
        ReleaseCapture();
        if (kind == 1 && (ex_dlg_mx != ex_dlg.node[ex_dlg_drag_node].x || ex_dlg_my != ex_dlg.node[ex_dlg_drag_node].y))
            ExDlgMove(ex_dlg_drag_node, ex_dlg_mx < 0 ? 0 : ex_dlg_mx, ex_dlg_my < 0 ? 0 : ex_dlg_my);
        else if (kind == 2) {
            int choice;
            bool port;
            int target = ExDlgHit(mx, my, &choice, &port);
            const char* key = target >= 0 ? ex_dlg.node[target].key : "end";
            if (ex_dlg_drag_choice >= 0)
                ExDlgLinkChoice(ex_dlg_drag_choice, key);
            else
                ExDlgLinkNode(ex_dlg_drag_node, key);
        }
        ExShowFields();
        EdStatus();
    }
}
// Panel: secim listeleri.
static char ex_dlg_names[ED_NAME_LIST][64], ex_dlg_labels[ED_NAME_LIST][128];
static int ex_dlg_name_count;
static void ExDlgFillNames(HWND combo, int kind) {
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    ex_dlg_name_count = EdDlgChoices(kind, ex_dlg_names, ex_dlg_labels, ED_NAME_LIST);
    for (int i = 0; i < ex_dlg_name_count; ++i) {
        wchar_t t[128];
        EdWide(ex_dlg_labels[i], t, 128);
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)t);
    }
    if (ex_dlg_name_count) SendMessageW(combo, CB_SETCURSEL, 0, 0);
}
static int ex_dlg_target_count;
static char ex_dlg_targets[ED_NAME_LIST][64];
static void ExDlgFillTargets(void) {
    int op = (int)SendMessageW(ex_dlg_effect, CB_GETCURSEL, 0, 0);
    int kind = op == 0 ? 0 : op <= 2 ? 1 : op <= 4 ? 2 : 3;
    SendMessageW(ex_dlg_target, CB_RESETCONTENT, 0, 0);
    static char labels[ED_NAME_LIST][128];
    ex_dlg_target_count = EdDlgChoices(kind, ex_dlg_targets, labels, ED_NAME_LIST);
    for (int i = 0; i < ex_dlg_target_count; ++i) {
        wchar_t t[128];
        EdWide(labels[i], t, 128);
        SendMessageW(ex_dlg_target, CB_ADDSTRING, 0, (LPARAM)t);
    }
    if (ex_dlg_target_count) SendMessageW(ex_dlg_target, CB_SETCURSEL, 0, 0);
    SetWindowTextW(ex_dlg_amount, op == 0 || op >= 5 ? L"1" : L"1");
}
static void ExDlgPanel(void) { // secime gore panel icerigi
    wchar_t text[2100];
    bool node = ex_dlg_node >= 0 && ex_dlg_node < ex_dlg.nodes, choice = ex_dlg_choice >= 0 && ex_dlg_choice < ex_dlg.choices;
    EdWide(choice ? ex_dlg.choice[ex_dlg_choice].text : node ? ex_dlg.node[ex_dlg_node].text : "", text, 2100);
    SetWindowTextW(ex_dlg_text, text);
    SendMessageW(ex_dlg_once, BM_SETCHECK, choice && ex_dlg.choice[ex_dlg_choice].once ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(ex_dlg_hide, BM_SETCHECK, choice && ex_dlg.choice[ex_dlg_choice].hidden ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(ex_dlg_any, BM_SETCHECK, choice && ex_dlg.choice[ex_dlg_choice].any ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(ex_dlg_rules, LB_RESETCONTENT, 0, 0);
    SendMessageW(ex_dlg_effects, LB_RESETCONTENT, 0, 0);
    if (choice) {
        const EdDlgChoice* c = &ex_dlg.choice[ex_dlg_choice];
        for (int r = 0; r < c->rules; ++r) {
            wchar_t t[160];
            swprintf_s(t, 160, L"%hs %hs %hs %hs", c->rule[r].kind, c->rule[r].id, c->rule[r].op, c->rule[r].value);
            SendMessageW(ex_dlg_rules, LB_ADDSTRING, 0, (LPARAM)t);
        }
        for (int e = 0; e < c->effects; ++e) {
            wchar_t t[160];
            swprintf_s(t, 160, L"%hs %hs %hs", c->effect[e].op, c->effect[e].target, c->effect[e].amount);
            SendMessageW(ex_dlg_effects, LB_ADDSTRING, 0, (LPARAM)t);
        }
    }
    SendMessageW(ex_dlg_speaker, CB_RESETCONTENT, 0, 0);
    int row = 0;
    for (int a = 0; a < ed.project.count && row < 64; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
            wchar_t t[96];
            swprintf_s(t, 96, L"@%hs", ed.project.entries[a].id);
            SendMessageW(ex_dlg_speaker, CB_ADDSTRING, 0, (LPARAM)t);
            if (!strcmp(ex_dlg.speaker + 1, ed.project.entries[a].id)) SendMessageW(ex_dlg_speaker, CB_SETCURSEL, (WPARAM)row, 0);
            ++row;
        }
    {
        int keep = (int)SendMessageW(ex_dlg_lang, CB_GETCURSEL, 0, 0);
        SendMessageW(ex_dlg_lang, CB_RESETCONTENT, 0, 0);
        SendMessageW(ex_dlg_lang, CB_ADDSTRING, 0, (LPARAM)L"Önizleme dili: kaynak metin");
        ex_dlg_lang_count = EdLanguages(ex_dlg_langs, 16);
        for (int i = 0; i < ex_dlg_lang_count; ++i) {
            wchar_t t[64];
            swprintf_s(t, 64, L"Önizleme dili: %hs", ex_dlg_langs[i]);
            SendMessageW(ex_dlg_lang, CB_ADDSTRING, 0, (LPARAM)t);
        }
        SendMessageW(ex_dlg_lang, CB_SETCURSEL, (WPARAM)(keep > 0 && keep <= ex_dlg_lang_count ? keep : 0), 0);
    }
    int kind = (int)SendMessageW(ex_dlg_kind, CB_GETCURSEL, 0, 0);
    ExDlgFillNames(ex_dlg_name, kind < 0 ? 1 : kind);
    ExDlgFillTargets();
    ExDlgFillTags();
    ExDlgPresent();
}
static HWND ex_dlg_controls[29];
static int ex_dlg_control_count;
static void ExDlgLayout(int w, int h) {
    int x = w - 262, y = 54;
    MoveWindow(ex_preview, 8, 54, x - 16, h - 62, TRUE);
    MoveWindow(ex_dlg_speaker, x, y, 254, 200, TRUE);
    y += 30;
    MoveWindow(ex_dlg_text, x, y, 254, 74, TRUE);
    y += 78;
    MoveWindow(GetDlgItem(ex_window, EX_DLG_APPLY), x, y, 254, 24, TRUE);
    y += 28;
    MoveWindow(ex_dlg_tag, x, y, 170, 300, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_TAG), x + 174, y, 80, 24, TRUE);
    y += 28;
    MoveWindow(ex_dlg_present, x, y, 254, 46, TRUE);
    y += 48;
    MoveWindow(ex_dlg_lang, x, y, 254, 300, TRUE);
    y += 28;
    MoveWindow(ex_dlg_once, x, y, 80, 20, TRUE);
    MoveWindow(ex_dlg_hide, x + 84, y, 80, 20, TRUE);
    MoveWindow(ex_dlg_any, x + 168, y, 86, 20, TRUE);
    y += 24;
    int ids[4] = {EX_DLG_NODE, EX_DLG_CHOICE, EX_DLG_DELETE, EX_DLG_ENTRY};
    for (int i = 0; i < 4; ++i) MoveWindow(GetDlgItem(ex_window, ids[i]), x + (i % 2) * 128, y + (i / 2) * 28, 126, 26, TRUE);
    y += 58;
    MoveWindow(ex_dlg_rules, x, y, 254, 52, TRUE);
    y += 54;
    MoveWindow(ex_dlg_kind, x, y, 124, 200, TRUE);
    MoveWindow(ex_dlg_name, x + 128, y, 126, 300, TRUE);
    y += 28;
    MoveWindow(ex_dlg_op, x, y, 60, 200, TRUE);
    MoveWindow(ex_dlg_value, x + 64, y, 60, 200, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_RULE), x + 128, y, 126, 24, TRUE);
    y += 30;
    MoveWindow(ex_dlg_effects, x, y, 254, 52, TRUE);
    y += 54;
    MoveWindow(ex_dlg_effect, x, y, 124, 240, TRUE);
    MoveWindow(ex_dlg_target, x + 128, y, 126, 300, TRUE);
    y += 28;
    MoveWindow(ex_dlg_amount, x, y, 60, 200, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_EFFECT), x + 64, y, 190, 24, TRUE);
    y += 30;
    MoveWindow(GetDlgItem(ex_window, EX_DLG_REMOVE), x, y, 254, 24, TRUE);
    y += 28;
    MoveWindow(GetDlgItem(ex_window, EX_DLG_TALK), x, y, 126, 26, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_TEXTS), x + 128, y, 126, 26, TRUE);
}
static void ExDlgShow(void) {
    for (int i = 0; i < ex_dlg_control_count; ++i) ShowWindow(ex_dlg_controls[i], SW_SHOW);
    ShowWindow(ex_preview, SW_SHOW);
    ExDlgPanel();
}
static bool ExDlgText(HWND c, char* out, int cap) {
    return ExText(c, out, cap);
}
static bool ExDlgInsertTag(int tag);
static void ExDlgPresent(void);
static bool ExDlgCommand(int id, int event) {
    if (ex.kind != EX_DIALOGUE || !ex.active) return false;
    if (id == EX_DLG_TEXT && event == EN_CHANGE) {
        ExDlgPresent();
        return true;
    }
    if (id == EX_DLG_LANG && event == CBN_SELCHANGE) {
        ExDlgPresent();
        return true;
    }
    bool choice = ex_dlg_choice >= 0 && ex_dlg_choice < ex_dlg.choices, node = ex_dlg_node >= 0 && ex_dlg_node < ex_dlg.nodes;
    if (id == EX_DLG_KIND && event == CBN_SELCHANGE) {
        int kind = (int)SendMessageW(ex_dlg_kind, CB_GETCURSEL, 0, 0);
        ExDlgFillNames(ex_dlg_name, kind);
        return true;
    }
    if (id == EX_DLG_EFFECT_KIND && event == CBN_SELCHANGE) {
        ExDlgFillTargets();
        return true;
    }
    if (id == EX_DLG_SPEAKER && event == CBN_SELCHANGE) {
        wchar_t t[96];
        int row = (int)SendMessageW(ex_dlg_speaker, CB_GETCURSEL, 0, 0);
        if (row >= 0) {
            SendMessageW(ex_dlg_speaker, CB_GETLBTEXT, (WPARAM)row, (LPARAM)t);
            char ref[96];
            WideCharToMultiByte(CP_UTF8, 0, t, -1, ref, 96, NULL, NULL);
            ExDlgSetSpeaker(ref);
        }
        EdStatus();
        return true;
    }
    if (event != BN_CLICKED) return id == EX_DLG_TEXT || id == EX_DLG_VALUE || id == EX_DLG_AMOUNT;
    bool ok = true;
    char text[2100], value[32];
    if (id == EX_DLG_APPLY) {
        if (!ExDlgText(ex_dlg_text, text, sizeof(text))) return true;
        bool once = SendMessageW(ex_dlg_once, BM_GETCHECK, 0, 0) == BST_CHECKED,
             hide = SendMessageW(ex_dlg_hide, BM_GETCHECK, 0, 0) == BST_CHECKED,
             any = SendMessageW(ex_dlg_any, BM_GETCHECK, 0, 0) == BST_CHECKED;
        ok = choice ? ExDlgSetChoice(ex_dlg_choice, text, once, hide, any)
             : node ? ExDlgSetNode(ex_dlg_node, text)
                    : EdFail("Bir düğüm ya da seçenek seçin.");
    } else if (id == EX_DLG_NODE) {
        int i = ExDlgAddNode(ex_dlg_ox + 40 + (ex_dlg.nodes % 4) * 260, ex_dlg_oy + 40 + (ex_dlg.nodes / 4) * 200);
        ok = i >= 0;
        if (ok) {
            ex_dlg_node = i;
            ex_dlg_choice = -1;
        }
    } else if (id == EX_DLG_CHOICE) {
        if (!node)
            ok = EdFail("Önce düğümü seçin.");
        else {
            int j = ExDlgAddChoice(ex_dlg_node);
            ok = j >= 0;
            if (ok) ex_dlg_choice = j;
        }
    } else if (id == EX_DLG_DELETE) {
        if (choice) {
            ok = ExDlgDeleteChoice(ex_dlg_choice);
            ex_dlg_choice = -1;
        } else if (node) {
            ok = ExDlgDeleteNode(ex_dlg_node);
            ex_dlg_node = 0;
        }
    } else if (id == EX_DLG_ENTRY) {
        ok = node ? ExDlgSetEntry(ex_dlg_node) : EdFail("Önce düğümü seçin.");
    } else if (id == EX_DLG_RULE) {
        static const char* ops[6] = {"eq", "ne", "ge", "le", "gt", "lt"};
        int kind = (int)SendMessageW(ex_dlg_kind, CB_GETCURSEL, 0, 0), name = (int)SendMessageW(ex_dlg_name, CB_GETCURSEL, 0, 0),
            op = (int)SendMessageW(ex_dlg_op, CB_GETCURSEL, 0, 0);
        if (!choice || kind < 0 || name < 0 || op < 0 || !ExDlgText(ex_dlg_value, value, sizeof(value)))
            ok = EdFail("Seçenek, tür, ad ve karşılaştırma seçin.");
        else
            ok = ExDlgAddRule(ex_dlg_choice, ed_dlg_kinds[kind], ex_dlg_names[name], ops[op], value);
    } else if (id == EX_DLG_EFFECT) {
        int op = (int)SendMessageW(ex_dlg_effect, CB_GETCURSEL, 0, 0),
            target = (int)SendMessageW(ex_dlg_target, CB_GETCURSEL, 0, 0);
        if (!choice || op < 0 || target < 0 || !ExDlgText(ex_dlg_amount, value, sizeof(value)))
            ok = EdFail("Seçenek, işlem ve hedef seçin.");
        else
            ok = ExDlgAddEffect(ex_dlg_choice, ed_dlg_effects[op], ex_dlg_targets[target], value);
    } else if (id == EX_DLG_REMOVE) {
        int r = (int)SendMessageW(ex_dlg_rules, LB_GETCURSEL, 0, 0), e = (int)SendMessageW(ex_dlg_effects, LB_GETCURSEL, 0, 0);
        ok = !choice  ? EdFail("Seçenek seçin.")
             : r >= 0 ? ExDlgDeleteRule(ex_dlg_choice, r)
             : e >= 0 ? ExDlgDeleteEffect(ex_dlg_choice, e)
                      : EdFail("Listeden bir koşul ya da etki seçin.");
    } else if (id == EX_DLG_TALK) {
        char name[64];
        if (!EdPromptText(L"Nesneye bağla", L"Odadaki nesnenin adı (kullanınca bu diyalog açılır)", L"", name, 64)) return true;
        int room = ed.loaded ? EdFindAsset(ed.file) : -1;
        if (room < 0)
            for (int a = 0; a < ed.project.count && room < 0; ++a)
                if (ed.project.entries[a].type == MAG_CONTENT_ROOM) room = a;
        ok = ExDirty() ? EdFail("Önce diyaloğu kaydedin.") : EdBindTalk(room, name, ex.asset);
        if (ok) {
            char m[160];
            snprintf(m, sizeof(m), "%s kullanınca @%s açılır (talk kaydı).", name, ed.project.entries[ex.asset].id);
            EdFail(m);
        }
    } else if (id == EX_DLG_TAG) {
        ok = ExDlgInsertTag((int)SendMessageW(ex_dlg_tag, CB_GETCURSEL, 0, 0));
        EdStatus();
        return true;
    } else if (id == EX_DLG_TEXTS) {
        ok = EdExportTexts();
        if (ok) EdFail("Metin tablosu: lang/tum_metinler.tsv (kararlı kimlik -> metin).");
    } else
        return false;
    (void)ok;
    ExShowFields();
    EdStatus();
    return true;
}
