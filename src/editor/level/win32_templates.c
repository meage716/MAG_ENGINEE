// Seviye tasarimcisi: sablon alani.
// Sablon alani (Asama 21.5): ustte cozulmus alanlar ve kaynaklari, altta yalniz bu sablonun metni. Sagda varyant ve yerlestirme.
static void ExTplFill(void) {
    SendMessageW(ex_tpl_list, LB_RESETCONTENT, 0, 0);
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[ex.asset].id);
    if (!EdTemplateView(ref, ex.text, &ex_tpl_view)) {
        wchar_t t[200];
        EdWide(ex_tpl_view.error, t, 200);
        SendMessageW(ex_tpl_list, LB_ADDSTRING, 0, (LPARAM)t);
        ex_tpl_view.count = 0;
        EdStatus();
        return;
    }
    for (int i = 0; i < ex_tpl_view.count; ++i) {
        char row[200];
        wchar_t t[220];
        EdTplRow(&ex_tpl_view.f[i], row, sizeof(row));
        EdWide(row, t, 220);
        SendMessageW(ex_tpl_list, LB_ADDSTRING, 0, (LPARAM)t);
    }
    // Kullananlar: bu sablondan tureyen varyantlar ve odalardaki yerlestirmeler (diskteki hal).
    char variants[300] = "";
    int vn = 0, placed = 0;
    static char text[ED_TEXT_BYTES];
    for (int i = 0; i < ed.project.count; ++i) {
        wchar_t path[1024];
        if (!MagEditorAssetPath(ed.project.entries[i].file, path, 1024)) continue;
        if (ed.project.entries[i].type == MAG_CONTENT_TEMPLATE && i != ex.asset && EdRead(path, text, sizeof(text))) {
            {
                char needle[90];
                snprintf(needle, sizeof(needle), "extends %s", ref);
                char* at = strstr(text, needle);
                if (at && (at[strlen(needle)] == '\n' || at[strlen(needle)] == '\r' || at[strlen(needle)] == ' ' ||
                           !at[strlen(needle)])) {
                    ++vn;
                    if (strlen(variants) < 200) {
                        strcat_s(variants, sizeof(variants), vn > 1 ? ", " : "");
                        strcat_s(variants, sizeof(variants), ed.project.entries[i].id);
                    }
                }
            }
        }
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && EdRead(path, text, sizeof(text)))
            for (const char* p = text; *p;) {
                char a[8] = "", t[80] = "";
                if (sscanf_s(p, "%7s %*s %*s %*s %79s", a, (unsigned)sizeof(a), t, (unsigned)sizeof(t)) == 2 &&
                    !strcmp(a, "spawn") && !strcmp(t, ref))
                    ++placed;
                const char* end = strchr(p, '\n');
                p = end ? end + 1 : p + strlen(p);
            }
    }
    char info[900];
    snprintf(
        info, sizeof(info),
        "%s%s%s\r\nTüreyen varyant: %d%s%s%s. Odalarda yerleştirme: %d.\r\n\r\nListe: '← @template.x' üst şablondan gelir, '· bu şablon' bu dosyada. Bir alanı seçip 'Bu şablonda değiştir': satır metne eklenir; değeri değiştirip Uygula. 'Mirasa döndür': satır silinir, değer üstten gelir.\r\n\r\nYeni varyant: 'extends' ile yeni şablon, kod kopyalanmaz. Açık odaya yerleştir: sahnede şablondan nesne (spawn); nesneye özel farklar sahnede sağ panelde (alan=değer).",
        ex_tpl_view.base[0] ? "Taban: " : "Taban yok (kök şablon)", ex_tpl_view.base, "", vn, vn ? " (" : "", variants,
        vn ? ")" : "", placed);
    ExSet(ex_labels[0], info);
}
static void ExTplShow(void) {
    ShowWindow(ex_tpl_list, SW_SHOW);
    ShowWindow(ex_code, SW_SHOW);
    ExSet(ex_code, ex.text);
    ShowWindow(GetDlgItem(ex_window, EX_APPLY), SW_SHOW);
    SetWindowTextW(GetDlgItem(ex_window, EX_APPLY), L"Uygula (doğrula)");
    ShowWindow(ex_labels[0], SW_SHOW);
    int ids[] = {EX_TPL_OWN, EX_TPL_INHERIT, EX_TPL_VARIANT, EX_TPL_PLACE};
    for (int i = 0; i < 4; ++i) ShowWindow(GetDlgItem(ex_window, ids[i]), SW_SHOW);
    ExTplFill();
}
static void ExTplLayout(int w, int h) {
    int side = w - 266;
    MoveWindow(ex_tpl_list, 8, 54, side - 24, (h - 62) / 2, TRUE);
    MoveWindow(ex_code, 8, 58 + (h - 62) / 2, side - 24, h - 66 - (h - 62) / 2, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_APPLY), side, 54, 250, 28, TRUE);
    int ids[] = {EX_TPL_OWN, EX_TPL_INHERIT, EX_TPL_VARIANT, EX_TPL_PLACE};
    for (int i = 0; i < 4; ++i) MoveWindow(GetDlgItem(ex_window, ids[i]), side, 92 + i * 34, 250, 28, TRUE);
    MoveWindow(ex_labels[0], side, 232, 250, h - 240, TRUE);
}
static bool ExTplCommand(int id, int event) {
    if (!ex.active || ex.kind != EX_TPL || ex_book_mode) return false;
    if (id < EX_TPL_OWN || id > EX_TPL_PLACE || event != BN_CLICKED) return false;
    if (id == EX_TPL_OWN || id == EX_TPL_INHERIT) {
        int row = (int)SendMessageW(ex_tpl_list, LB_GETCURSEL, 0, 0);
        if (!ExApply()) {
            EdStatus();
            return true;
        }
        if (row < 0 || row >= ex_tpl_view.count) {
            EdFail("Listeden bir alan seçin.");
            EdStatus();
            return true;
        }
        EdTplField f = ex_tpl_view.f[row];
        if (id == EX_TPL_OWN && f.origin == 0) {
            EdFail("Alan zaten bu şablonda: değeri metinde değiştirip Uygula.");
            EdStatus();
            return true;
        }
        if (id == EX_TPL_INHERIT && f.origin != 0) {
            EdFail("Bu alan zaten üst şablondan geliyor.");
            EdStatus();
            return true;
        }
        static char next[ED_TEMPLATE_BYTES];
        if (EdTplSetText(ex.text, f.key, id == EX_TPL_OWN ? f.value : "", next, sizeof(next)) && ExCommit(next)) {
            ExSet(ex_code, ex.text);
            ex_pending = false;
            ExTplFill();
            for (int i = 0; i < ex_tpl_view.count; ++i)
                if (!strcmp(EdTplSlot(ex_tpl_view.f[i].key), EdTplSlot(f.key)))
                    SendMessageW(ex_tpl_list, LB_SETCURSEL, (WPARAM)i, 0);
            char m[160];
            snprintf(m, sizeof(m),
                     id == EX_TPL_OWN ? "%s bu şablonda: değeri metinde değiştirip Uygula, sonra Kaydet."
                                      : "%s artık üst şablondan geliyor. Kaydet ile yazın.",
                     f.key);
            EdFail(m);
        }
        ExCaption();
        EdStatus();
        return true;
    }
    if (!ExApply() || !ExSave()) {
        EdStatus();
        return true;
    }
    int asset = ex.asset;
    if (id == EX_TPL_VARIANT) {
        char name[64];
        if (!EdPromptText(L"Yeni varyant", L"Ad: küçük harf, rakam ve _ (ör. captain). Yalnız farkları yazarsınız.", L"", name,
                          64))
            return true;
        int v = EdNewVariant(asset, name);
        EdRefresh();
        if (v >= 0) {
            ExWorkspaceClose(false);
            ExWorkspaceOpen(v);
            EdFail("Varyant oluşturuldu: alanlar tabandan geliyor. Değiştirmek istediğini seçip 'Bu şablonda değiştir'.");
        }
        EdStatus();
        return true;
    }
    if (!ed.loaded) {
        EdFail("Önce sahnede bir oda açın.");
        EdStatus();
        return true;
    }
    ExWorkspaceClose(false);
    int s = EdPlaceSpawn(asset, ed.doc.width / 2, ed.doc.height / 2);
    EdRefresh();
    if (s >= 0) {
        char m[200];
        snprintf(m, sizeof(m),
                 "%s odanın ortasına yerleştirildi: sürükleyin; farklar sağda (alan=değer). Kaydet ile odaya yazılır.",
                 ed_spawns[s].name);
        EdFail(m);
    }
    EdStatus();
    return true;
}
// --check-template: gecici projede sablon ve varyant; varyantta alan devralinir, degistirilir; odaya yerlestirilir, nesneye ozel fark sahne panelinden.
static bool ExTemplateProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-template-probe-%lu", base, GetCurrentProcessId());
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
    int guard = ok ? EdAddContent(MAG_CONTENT_TEMPLATE, "guard", "MAG_TEMPLATE 1\nkind enemy\nmax_health 60\ndamage 10\n") : -1;
    int v = guard >= 0 ? EdNewVariant(guard, "captain") : -1;
    EdRefresh();
    ok = ok && v >= 0;
    if (!ok) stage = 1;
    if (ok) {
        ExWorkspaceOpen(v);
        ok = ex.active && ex.kind == EX_TPL && SendMessageW(ex_tpl_list, LB_GETCOUNT, 0, 0) == 3;
        for (int i = 0; ok && i < ex_tpl_view.count; ++i)
            ok = ex_tpl_view.f[i].origin == 1 && !strcmp(ex_tpl_view.f[i].from, "@template.guard");
        if (!ok) stage = 2;
    }
    if (ok) {
        int row = -1;
        for (int i = 0; i < ex_tpl_view.count; ++i)
            if (!strcmp(ex_tpl_view.f[i].key, "max_health")) row = i;
        SendMessageW(ex_tpl_list, LB_SETCURSEL, (WPARAM)row, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_TPL_OWN, BN_CLICKED), 0);
        ok = row >= 0 && strstr(ex.text, "max_health 60") != NULL;
        if (ok) {
            static char next[ED_TEMPLATE_BYTES];
            ok = EdTplSetText(ex.text, "max_health", "150", next, sizeof(next));
            if (ok) {
                ExSet(ex_code, next);
                ex_pending = true;
                SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_APPLY, BN_CLICKED), 0);
            }
            ok = ok && !ex_pending && strstr(ex.text, "max_health 150");
            for (int i = 0; ok && i < ex_tpl_view.count; ++i)
                if (!strcmp(ex_tpl_view.f[i].key, "max_health"))
                    ok = ex_tpl_view.f[i].origin == 0 && !strcmp(ex_tpl_view.f[i].value, "150");
            ok = ok && ExSave();
        }
        if (!ok) stage = 3;
    }
    if (ok) {
        ExWorkspaceClose(false);
        ok = EdOpenRoom(EdFindAsset("@room.start"));
        if (ok) {
            ExWorkspaceOpen(v);
            SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_TPL_PLACE, BN_CLICKED), 0);
            EdStructureRefresh();
            ok = !ex.active && ed.pick_kind == ED_PICK_SPAWN && ed_spawn_count == 1 && !strcmp(ed_spawns[0].name, "captain") &&
                 ed_spawns[0].resolved && EdHitSpawn((f32)ed_spawns[0].x + 5, (f32)ed_spawns[0].y + 5) == 0;
        }
        if (!ok) stage = 4;
    }
    if (ok) {
        EdProperties();
        SetWindowTextW(ed_fields[4], L"damage=4");
        ed_pending = true;
        ok = EdApplyFields() && strstr(ed.extras, "spawn captain") && strstr(ed.extras, "@template.captain damage=4");
        int n = ok ? EdObjectCard() : 0;
        bool own = false, inherited = false;
        for (int i = 0; i < n; ++i) {
            if (strstr(ed_card[i].text, "damage = 4") && strstr(ed_card[i].text, "bu nesne")) own = true;
            if (strstr(ed_card[i].text, "kind = enemy") && strstr(ed_card[i].text, "template.guard")) inherited = true;
        }
        ok = ok && own && inherited && EdSave();
        if (!ok) stage = 5;
    }
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "template probe stage %d: %s", stage, ed.error);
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
