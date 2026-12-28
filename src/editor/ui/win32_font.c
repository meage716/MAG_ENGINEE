// UI/UX: yazi tipi alani, --check-font, --check-language.
// Yazi tipi alani (Asama 21.1): ust onizleme (ornek metin, boyut, kapsam), alt tanim metni; Uygula dogrular.
static void ExPaintFont(int w, int h) {
    (void)h;
    if (ex_font_stale && !ed.playing) {
        MagFontsReset();
        ex_font_stale = false;
    }
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[ex.asset].id);
    int font = MagFontFind(ref);
    if (font < 0) {
        Text(16, 16, 0xF26B7A, MagFontError());
        return;
    }
    const MagFont* f = &mag_fonts[font];
    char info[200];
    snprintf(info, sizeof(info), "%s  %s  %d px  satır %d px  yedek %s  lisans %s", ref, f->ttf ? "TTF/OTF" : "resimden", f->size,
             f->line, f->fallback_ref[0] ? f->fallback_ref : "pixel", f->license[0] ? f->license : "YAZILMAMIS");
    Text(16, 12, 0x8FA3B0, info);
    static const char* lines[] = {"AaBbCcÇçDdEeFfGgĞğHhIıİiJjKkLlMm", "NnOoÖöPpRrSsŞşTtUuÜüVvYyZz", "0123456789 .,;:!?()\"'-+=/",
                                  "Hızlı kahverengi tilki tembel köpeğin üstünden atlar."};
    f32 y = 44;
    for (int i = 0; i < 4; ++i) {
        MagFontText(font, 16, y, 0xF2EEE6, lines[i], 1.0f);
        y += (f32)MagFontLine(font) + 6;
    }
    MagFontText(font, 16, y, mag_ui_accent, "Büyük: Kapı kilitli!", 2.0f);
    y += (f32)MagFontLine(font) * 2 + 12;
    char missing[200];
    int n = EdFontCoverage(font, missing, sizeof(missing));
    char report[260];
    if (n)
        snprintf(report, sizeof(report), "Projede bu font ve yedekleriyle çizilemeyen %d harf: %s (5x7 kutu çizilir)", n,
                 missing);
    else
        strcpy_s(report, sizeof(report), "Proje metinlerindeki bütün harfler bu fontla çizilebiliyor.");
    Text(16, y, n ? 0xE6CF98 : 0x85E6A0, report);
    (void)w;
}
static void ExFontShow(void) {
    ShowWindow(ex_preview, SW_SHOW);
    ShowWindow(ex_code, SW_SHOW);
    ExSet(ex_code, ex.text);
    ShowWindow(GetDlgItem(ex_window, EX_APPLY), SW_SHOW);
    SetWindowTextW(GetDlgItem(ex_window, EX_APPLY), L"Uygula (doğrula)");
    ShowWindow(GetDlgItem(ex_window, EX_FONT_DEFAULT), SW_SHOW);
    ShowWindow(ex_labels[0], SW_SHOW);
    SetWindowTextW(
        ex_labels[0],
        L"Tanım: file (TTF/OTF) ya da image + cell + chars (resimden font); size, line, advance, fallback (@font.x ya da pixel), license. Eksik harf yedekten, en sonda 5x7. Karakterin konuşma fontu: kitapta.");
    ex_font_stale = true;
}
static bool ExFontCommand(int id, int event) {
    if (id != EX_FONT_DEFAULT || event != BN_CLICKED || !ex.active || ex.kind != EX_FONT) return false;
    char ref[80];
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[ex.asset].id);
    if (EdSetDefaultFont(ref)) {
        char m[160];
        snprintf(m, sizeof(m), "Varsayılan font %s (ayar dosyasında 'font %s'). Text, Say ve konuşma bu fontla çizilir.", ref,
                 ref);
        EdFail(m);
    }
    EdStatus();
    return true;
}
static void ExFontLayout(int w, int h) {
    int side = w - 266;
    MoveWindow(ex_preview, 8, 54, side - 24, (h - 62) / 2, TRUE);
    MoveWindow(ex_code, 8, 58 + (h - 62) / 2, side - 24, h - 66 - (h - 62) / 2, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_APPLY), side, 54, 250, 28, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_FONT_DEFAULT), side, 88, 250, 28, TRUE);
    MoveWindow(ex_labels[0], side, 124, 250, 200, TRUE);
}
// --check-font: gecici projede sistem TTF'i ve uretilen PNG font eklenir, onizleme cizilir, varsayilan ve karakter fontu yazilir.
static bool ExFontProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200], ttf[1024];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-font-probe-%lu", base, GetCurrentProcessId());
    if (!GetEnvironmentVariableW(L"WINDIR", ttf, 1024)) return EdFail("font probe: WINDIR");
    wcscat_s(ttf, 1024, L"\\Fonts\\arial.ttf");
    if (GetFileAttributesW(ttf) == INVALID_FILE_ATTRIBUTES) return EdFail("font probe: arial.ttf yok");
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
    ok = ok && EdOpenProject(manifest) && EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0;
    int font = ok ? EdImportFont(ttf, "govde", 20) : -1;
    EdRefresh();
    ok = ok && font >= 0;
    if (!ok) stage = 1;
    if (ok) {
        ExWorkspaceOpen(font);
        ok = ex.active && ex.kind == EX_FONT && IsWindowVisible(ex_preview);
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        int lit = 0;
        if (ok && ex_buffer.memory)
            for (int i = 0; i < ex_buffer.width * ex_buffer.height; ++i) {
                u32 p = ((u32*)ex_buffer.memory)[i] & 0xFFFFFF;
                if (p != 0x151B22 && p != 0x8FA3B0) ++lit;
            }
        ok = ok && lit > 400;
        if (!ok) stage = 2;
    }
    if (ok) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_FONT_DEFAULT, BN_CLICKED), 0);
        int s = EdFindAsset("@settings.game");
        wchar_t path[1024];
        static char text[4096];
        ok = s >= 0 && MagEditorAssetPath(ed.project.entries[s].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
             strstr(text, "font @font.govde");
        if (!ok) stage = 3;
    }
    if (ok) {
        ex.active = false;
        ExWorkspaceBook();
        int row = -1;
        for (int i = 0; i < ex_book_count; ++i)
            if (ex_book_rows[i].kind == 0) row = i;
        ok = row >= 0;
        if (ok) {
            SendMessageW(ex_book_list, LB_SETCURSEL, (WPARAM)row, 0);
            ExBookSelect();
            int pick = -1;
            for (int i = 0; i < ex_book_font_count; ++i)
                if (!strcmp(ex_book_fonts[i], "@font.govde")) pick = i;
            SendMessageW(ex_book_font, CB_SETCURSEL, (WPARAM)pick, 0);
            SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_BOOK_FONT, BN_CLICKED), 0);
            static MnCharacter c;
            ok = pick >= 0 && EdCharacterLoad(EdFindAsset("@character.guard"), &c) && !strcmp(c.font, "@font.govde");
        }
        if (!ok) stage = 4;
    }
    ExWorkspaceClose(false);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "font probe stage %d: %s / %s", stage, ed.error, MagFontError());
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
// --check-language: gecici projede ceviri tablosu olusturulur, bir ceviri yazilir; diyalog panelinde dil onizlemesi ve eksik ceviri raporu.
static bool ExLanguageProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-language-probe-%lu", base, GetCurrentProcessId());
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
    ok = ok && EdOpenProject(manifest) && EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0;
    int d = ok ? EdNewDialogue("guard", EdFindAsset("@character.guard")) : -1;
    EdRefresh();
    ok = ok && d >= 0 && EdNewLanguage("en") >= 2;
    if (!ok) stage = 1;
    if (ok) {
        wchar_t path[1024];
        static char text[MAG_SETTINGS_BYTES];
        ok = MagEditorAssetPath("lang/en.tsv", path, 1024) && EdRead(path, text, sizeof(text));
        char* line = ok ? strstr(text, "dialogue.guard/n1\t\n") : NULL;
        ok = line != NULL;
        if (ok) {
            static char out[MAG_SETTINGS_BYTES];
            *line = 0;
            sprintf_s(out, sizeof(out), "%sdialogue.guard/n1\tHello there.\n%s", text, line + strlen("dialogue.guard/n1\t\n"));
            ok = EdWriteText(path, out);
        }
        if (!ok) stage = 2;
    }
    if (ok) {
        ExWorkspaceOpen(d);
        ok = ex.active && ex.kind == EX_DIALOGUE;
        ex_dlg_node = 0;
        ex_dlg_choice = -1;
        ExShowFields();
        int pick = -1;
        for (int i = 0; i < ex_dlg_lang_count; ++i)
            if (!strcmp(ex_dlg_langs[i], "en")) pick = i + 1;
        SendMessageW(ex_dlg_lang, CB_SETCURSEL, (WPARAM)pick, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_LANG, CBN_SELCHANGE), (LPARAM)ex_dlg_lang);
        wchar_t shown[400];
        GetWindowTextW(ex_dlg_present, shown, 400);
        ok = ok && pick > 0 && wcsstr(shown, L"Hello there.") && wcsstr(shown, L"sayfa");
        if (!ok) stage = 3;
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
    if (ok) {
        ex.active = false;
        ed.links_stale = true;
        EdRefreshLinks();
        bool missing = false;
        for (int i = 0; i < ed_problem_count; ++i)
            missing = missing || strstr(ed_problems[i].text, "lang/en.tsv: missing translation for character.guard/name");
        ok = missing;
        if (!ok) stage = 4;
    }
    ExWorkspaceClose(false);
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "language probe stage %d: %s", stage, ed.error);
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
