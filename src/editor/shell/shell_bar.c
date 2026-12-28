// Ust cubuk isleri ve ortak pencereler (Eksikler 10; Asama 28.1). shell.c icinden, ust cubuktan once.
//   - Git: bir icerigi (ve satirini) sahibi olan rolde acar: oda satiri nesneyi secer, diyalog satiri dugumu, betik satiri
//     kod alanini. Ctrl+P, varlik listesindeki Ac, sorunlar ve kullanimlar ayni yoldan gider; klasik pencereye dusulmez.
//   - Kaydet: acik oda, kod ekranindaki yazi ve acik icerik birlikte (Ctrl+S her rolde). Geri al da odayi kaydeder.
//   - Oynat: oyunu girisinden tam ekran oynatir (F5); bu odadan, sahne kipinde ya da ayri oynatici penceresinde.
//   - Pencereler (shw): Sorunlar, Bildirimler, Nerede kullaniliyor, Kisayollar. Acikken alttaki ekran girdi almaz.
// Bildirim listesi shell_dialog.c'de tutulur (ShToast ve ShNewsAdd yazar).

enum { SHW_NONE, SHW_PROBLEMS, SHW_NEWS, SHW_USES, SHW_HELP, SHW_EXPORT };
static struct {
    int open, tab; // tab: Sorunlar 0 hepsi, 1 bu rol; Kisayollar 0 bu ekran, 1 genel
    bool fresh; // acan tiklama pencereyi kapatmasin
    f32 scroll, content;
    int asset; // Nerede kullaniliyor
    int menu_problem; // sag tiklanan sorun
    char name[64]; // doluysa bayrak ya da sayi: kim yaziyor, kim okuyor
} shw = {.asset = -1};
static void ShPanelOpen(int kind) {
    shw.open = shw.open == kind ? SHW_NONE : kind;
    shw.tab = 0, shw.scroll = 0, shw.fresh = true;
    shu.focus = 0;
    if (kind == SHW_NEWS) sh_news_unread = 0;
}

// --- Git ---------------------------------------------------------------------------------------------------------------
// Turu gosteren rol: once bulunulan rol, sonra ekrandaki sirayla; yoksa -1.
static int ShRoleFor(int type) {
    if (sh.screen == SH_ROLE && ShRoleOwns(sh.role, type)) return sh.role;
    for (int k = 0; k < SH_ROLES; ++k)
        if (ShRoleOwns(sh_role_order[k], type)) return sh_role_order[k];
    return -1;
}
static bool ShGoAsset(int asset) {
    if (asset < 0 || asset >= ed.project.count) return false;
    const MagContent* c = &ed.project.entries[asset];
    const int role = ShRoleFor(c->type);
    if (role < 0) return false;
    if (role != sh.role || sh.screen != SH_ROLE) ShOpenRole(role);
    sh.selected_asset = asset;
    if (c->type == MAG_CONTENT_ROOM) ShPvSetRoom(c->file);
    if (role == SH_ROLE_LEVEL && c->type == MAG_CONTENT_TEMPLATE) LoSelectTemplate(asset, "");
    if (role == SH_ROLE_LEVEL && c->type == MAG_CONTENT_ROOM && lv.mode != LV_MODE_TILES) lv.mode = LV_MODE_OBJECTS;
    if (role == SH_ROLE_LEVEL && c->type == MAG_CONTENT_ITEM) lv.mode = LV_MODE_DATA;
    if (role == SH_ROLE_CODE && c->type == MAG_CONTENT_SCRIPT) CdGoToFile(c->file, 1);
    return true;
}
// Dosyanin satiri (1'den); yoksa bos.
static void ShFileLine(const wchar_t* path, int line, char* out, size_t cap) {
    out[0] = 0;
    char* text = malloc(ED_TEXT_BYTES);
    if (text && EdRead(path, text, ED_TEXT_BYTES) && EdRoomUnfoldText(text, ED_TEXT_BYTES)) { // oteki yuzde satirlar acilmis odanin
        const char* p = text;
        for (int k = 1; k < line && p; ++k) p = strchr(p, '\n'), p = p ? p + 1 : NULL;
        if (p) snprintf(out, cap, "%.*s", (int)strcspn(p, "\r\n"), p);
    }
    free(text);
}
// Icerik + satir ("rooms/a.mag:12"). label: include edilen betik ya da src/game dosyasi icin gorunen yol.
static bool ShGoLine(int asset, int line, const char* label) {
    if (asset < 0 || asset >= ed.project.count) { // project.mag, include edilen betik, C kodu
        if (label && (strstr(label, ".magc") || !strncmp(label, "src/", 4))) {
            if (sh.role != SH_ROLE_CODE || sh.screen != SH_ROLE) ShOpenRole(SH_ROLE_CODE);
            char file[260];
            snprintf(file, sizeof(file), "%.250s", label);
            char* colon = strrchr(file, ':');
            if (colon) *colon = 0;
            CdGoToFile(file, line);
            return true;
        }
        if (ShProjectOpen() && EdOpenLocation(ed_manifest_path, line > 0 ? line : 1)) {
            ShToast("project.mag dışarıdaki editörde açıldı.");
            return true;
        }
        return false;
    }
    const MagContent* c = &ed.project.entries[asset];
    wchar_t path[1024];
    if (!ShGoAsset(asset)) return false;
    if (line <= 0) return true;
    if (c->type == MAG_CONTENT_SCRIPT) CdGoToFile(c->file, line);
    if (c->type == MAG_CONTENT_ROOM && MagEditorAssetPath(c->file, path, 1024)) {
        ShFileLine(path, line, lo.focus_line, sizeof(lo.focus_line)); // seviye ekrani oda acilinca satirin nesnesini secer
        lo.focus_line_room = asset;
        lv.mode = LV_MODE_OBJECTS;
    }
    if (c->type == MAG_CONTENT_DIALOGUE && EdStoryOpen(asset)) {
        EdProblem at = {0};
        at.asset = asset, at.line = line;
        strcpy_s(at.file, sizeof(at.file), c->file);
        const int node = EdStoryProblemNode(&at);
        st.asset = asset, st.want_asset = asset;
        StClearMarks();
        StSelect(node);
        if (node >= 0) StCenterOn(node);
    }
    return true;
}
// Satiri verilmemis bulguda (eksik basvuru): metindeki @basvurunun dosyada gectigi ilk satir; yoksa 0.
static int ShProblemLine(const EdProblem* p, int asset) {
    if (p->line > 0 || asset < 0 || asset >= ed.project.count) return p->line;
    const char* ref = strchr(p->text, '@');
    char want[96];
    wchar_t path[1024];
    if (!ref) return 0;
    snprintf(want, sizeof(want), "%.*s", (int)strcspn(ref, " \t()\"',;:"), ref);
    char* text = malloc(ED_TEXT_BYTES);
    int line = 0;
    if (text && want[1] && MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, ED_TEXT_BYTES) && EdRoomUnfoldText(text, ED_TEXT_BYTES)) {
        const char* hit = strstr(text, want);
        if (hit) line = 1;
        for (const char* c = text; hit && c < hit; ++c) line += *c == '\n';
    }
    free(text);
    return line;
}
static void ShGoProblem(const EdProblem* p) {
    const int asset = EdProblemAsset(p);
    if (asset < 0 && p->path[0]) {
        (void)ShGoLine(-1, p->line, p->file);
        return;
    }
    if (!ShGoLine(asset, ShProblemLine(p, asset), p->file)) ShToast("Bu dosyanın kendi ekranı yok.");
}

// --- Kaydet ------------------------------------------------------------------------------------------------------------
static int ShUnsaved(void) { // kaydedilmemis yer sayisi
    if (!ShProjectOpen() || ed.playing) return 0;
    return (ed.loaded && EdDirty()) + (ex.active && ExDirty()) + (cdv.file_count > 0 && !cdv.unreadable && CdDirty()) + (shf.edit && shf.dirty);
}
// Hepsini kaydeder. quiet: basarida bildirim yok (geri al sonrasi).
static bool ShSaveAll(bool quiet) {
    if (!ShProjectOpen() || ed.playing) return false;
    int n = 0;
    ed.error[0] = 0;
    if (ed_pose_dirty) { // katman pozlama: bekleyen kareler sayfaya basilir
        if (!EdPoseFlush()) return ShToast(ed.error), false;
        ++n;
    }
    if (ed.loaded && EdDirty()) {
        if (!EdSave()) return ShToast(ed.error), false;
        ++n;
    }
    if (ex.active && ExDirty()) {
        if (!ExSave()) return ShToast(ed.error), false;
        ++n;
    }
    if (cdv.file_count > 0 && !cdv.unreadable && CdDirty()) {
        if (!CdSave()) return ShToast(ed.error[0] ? ed.error : "Kod kaydedilemedi."), false;
        ++n;
    }
    if (!quiet) ShToast(n ? "Kaydedildi." : "Her şey kayıtlı.");
    return true;
}
static void ShUndo(bool redo) { // Ctrl+Z / Ctrl+Y ve dugmeler
    ed.error[0] = 0;
    const int done = EdUndoAll(redo);
    char text[200];
    snprintf(text, sizeof(text), "%s", done ? ed_journal.last : ed.error[0] ? ed.error : ed_journal.last);
    shf.reload = true; // acik yazi alani geri alinan degeri gosterir
    // Oda geri alininca dosyasi da ayni hale gelir: rol ekranlari her islemi kaydeder, geri al da kaydedilir.
    if (done == ED_UNDO_ROOM && EdDirty() && !EdSave()) snprintf(text, sizeof(text), "%s", ed.error);
    LvSetStatus(text);
    ShToast(text);
}

// --- Oynat -------------------------------------------------------------------------------------------------------------
enum { SH_PLAY_GAME, SH_PLAY_ROOM, SH_PLAY_WINDOW };
static bool ShPlayerPath(wchar_t* exe, size_t cap) { // editorun yanindaki build_output\mag_player.exe
    wchar_t path[1024];
    DWORD n = GetModuleFileNameW(NULL, path, 1024);
    wchar_t* cut = n && n < 1024 ? wcsrchr(path, L'\\') : NULL;
    if (!cut) return false;
    *cut = 0;
    swprintf_s(exe, cap, L"%ls\\build_output\\mag_player.exe", path);
    if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) return true;
    swprintf_s(exe, cap, L"%ls\\mag_player.exe", path);
    return GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES;
}
static bool ShPlay(int how) {
    if (!ShProjectOpen()) return false;
    if (!ShSaveAll(true)) return false;
    if (how == SH_PLAY_WINDOW) {
        wchar_t exe[1200], root[1024], command[2600];
        if (EdFindAsset("@script.main") < 0) // C girisi: oynatici yalniz .magc oynatir
            return ShToast("Bu projenin girişi C kodu: kendi penceresinde build.bat ile açılır. Burada F5 ile oynayabilirsin."), false;
        if (!ShPlayerPath(exe, 1200)) return ShToast("Oynatıcı daha hazır değil: yarım dakika sonra yeniden dene ya da tools\\player.bat çalıştır."), false;
        wcscpy_s(root, 1024, mag_editor_root);
        wchar_t* up = wcsrchr(root, L'\\');
        if (up) *up = 0;
        swprintf_s(command, 2600, L"\"%ls\" --project \"%ls\"", exe, root);
        STARTUPINFOW si = {0};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {0};
        if (!CreateProcessW(exe, command, NULL, NULL, FALSE, 0, NULL, root, &si, &pi)) return ShToast("Oynatıcı başlatılamadı."), false;
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        ShToast("Oyun kendi penceresinde açıldı.");
        return true;
    }
    if (sh.screen != SH_ROLE) sh.screen = SH_ROLE;
    sh_pv.play_game = how == SH_PLAY_GAME;
    sh_pv.scene[0] = 0, sh_pv.scene_play = 0; // oyun: yeni oyundan
    ShPvRole(how == SH_PLAY_GAME ? SH_PV_ENTRY : SH_PV_GAME, sh.selected_asset);
    const char* room = NULL;
    if (how == SH_PLAY_ROOM) {
        room = sh.selected_asset >= 0 && ed.project.entries[sh.selected_asset].type == MAG_CONTENT_ROOM ? ed.project.entries[sh.selected_asset].file
               : ed.loaded ? ed.file
                           : NULL;
        sh_pv.play_game = true;
    }
    sh_pv.failed = false;
    sh_pv.paused = false;
    if (!ShPvStartAt(room, false, 0, 0) && !sh_pv.wait_dll) {
        sh_pv.play_game = false;
        ShToast(sh_pv.status[0] ? sh_pv.status : "Oyun başlatılamadı.");
        return false;
    }
    sh_pv.focus = true;
    sh_pv_want_full = true;
    return true;
}

// Paket: <proje>\\dist\\<oyun> (23.2); oynatici editorun yanindaki build_output'tan.
static bool ShPublish(void) {
    if (!ShProjectOpen()) return false;
    (void)ShSaveAll(true);
    wchar_t exe[1200] = L"", out[1200], root[1024];
    (void)ShPlayerPath(exe, 1200);
    wcscpy_s(root, 1024, mag_editor_root);
    wchar_t* up = wcsrchr(root, L'\\');
    if (up) *up = 0;
    const wchar_t* name = wcsrchr(root, L'\\');
    swprintf_s(out, 1200, L"%ls\\dist", root);
    CreateDirectoryW(out, NULL);
    swprintf_s(out, 1200, L"%ls\\dist\\%ls", root, name ? name + 1 : L"oyun");
    char report[400], text[260];
    ed.error[0] = 0;
    const bool ok = EdPublish(out, exe, report, sizeof(report));
    if (ok) snprintf(text, sizeof(text), "%.250s", report);
    else snprintf(text, sizeof(text), "Paket üretilmedi: %.220s", ed.error);
    ShNewsAdd(text, !ok, true);
    return ok;
}

// --- Ust cubugun parcalari ---------------------------------------------------------------------------------------------
static void ShFolderWant(const wchar_t* folder) { // Dosya Gezgini'nde ac (win32_shell.c)
    wcscpy_s(sh_folder, 1100, folder);
    sh_folder_want = true;
}
// Kullanim kilavuzu (docs/kullanici/KILAVUZ.html) tarayicida acilir: baslangic ekrani ve ⋯ menusu.
static bool ShGuideOpen(void) {
    wchar_t dir[1024];
    const DWORD n = GetModuleFileNameW(NULL, dir, 1024);
    if (!n || n >= 1024) return false;
    for (wchar_t* cut = wcsrchr(dir, L'\\'); cut; cut = wcsrchr(dir, L'\\')) { // editorun klasoru, sonra ustleri
        *cut = 0;
        swprintf_s(sh_folder, 1100, L"%ls\\docs\\kullanici\\KILAVUZ.html", dir);
        if (GetFileAttributesW(sh_folder) != INVALID_FILE_ATTRIBUTES) {
            sh.request = SH_REQ_FOLDER;
            return true;
        }
    }
    ShToast("Kılavuz bulunamadı: docs/kullanici/KILAVUZ.html");
    return false;
}
// Proje adi ve menusu. Donus: kapladigi genislik.
static f32 ShProjectMenu(ShRect r, const char* project) {
    const ShTheme* t = &shu.theme;
    const uint64_t id = ShId("top.project", 0);
    ShFieldSeen(id, r);
    const bool open = shf.popup == id, clicked = ShClick(id, r);
    if (ShHover(r) || open) ShFillRound(r, 4, open ? t->pressed : t->hover);
    ShPvLine((ShRect){r.x + ShDp(4), r.y, r.w - ShDp(26), r.h}, 13, t->text, project);
    ShFieldChevron((ShRect){r.x + r.w - ShDp(20), r.y, ShDp(16), r.h}, t->dim);
    enum { PM_PATH, PM_INFO, PM_LINE, PM_FOLDER, PM_PUBLISH, PM_DIST, PM_BACKUP, PM_LINE2, PM_OPEN, PM_NEW, PM_START, PM_LINE3, PM_RECENT };
    static int recent[SH_RECENT];
    static int recents;
    wchar_t root[1100], dist[1200];
    wcscpy_s(root, 1100, mag_editor_root);
    wchar_t* up = wcsrchr(root, L'\\');
    if (up) *up = 0;
    swprintf_s(dist, 1200, L"%ls\\dist", root);
    if (clicked) {
        static char text[PM_RECENT + SH_RECENT][64];
        static const char* items[PM_RECENT + SH_RECENT];
        char path[1200], mine[512] = "";
        (void)WideCharToMultiByte(CP_UTF8, 0, root, -1, path, sizeof(path), NULL, NULL);
        (void)WideCharToMultiByte(CP_UTF8, 0, ed_manifest_path, -1, mine, sizeof(mine), NULL, NULL);
        const char* tail = path; // uzun yolun sonu gorunur
        if (strlen(path) > 56) {
            tail = path + strlen(path) - 52;
            while (((u8)*tail & 0xC0) == 0x80) ++tail;
        }
        sprintf_s(text[PM_PATH], 64, ShProjectOpen() ? "!%s%s" : "!Proje açık değil", tail != path ? "…" : "", tail);
        int rooms = 0, talks = 0;
        for (int i = 0; i < ed.project.count; ++i)
            rooms += ed.project.entries[i].type == MAG_CONTENT_ROOM, talks += ed.project.entries[i].type == MAG_CONTENT_DIALOGUE;
        sprintf_s(text[PM_INFO], 64, "!%d içerik · %d oda · %d diyalog", ed.project.count, rooms, talks);
        const char* off = ShProjectOpen() ? "" : "!";
        strcpy_s(text[PM_LINE], 64, "-");
        sprintf_s(text[PM_FOLDER], 64, "%sProje klasörünü aç", off);
        sprintf_s(text[PM_PUBLISH], 64, "%sOyunu paketle (dist)", off);
        sprintf_s(text[PM_DIST], 64, "%sPaket klasörünü aç", ShProjectOpen() && GetFileAttributesW(dist) != INVALID_FILE_ATTRIBUTES ? "" : "!");
        sprintf_s(text[PM_BACKUP], 64, "%sYedekler…", off);
        strcpy_s(text[PM_LINE2], 64, "-");
        strcpy_s(text[PM_OPEN], 64, "Başka proje aç…");
        strcpy_s(text[PM_NEW], 64, "Yeni proje…");
        strcpy_s(text[PM_START], 64, "Başlangıç ekranı");
        strcpy_s(text[PM_LINE3], 64, "-");
        recents = 0;
        for (int i = 0; i < sh.recent_count; ++i) {
            if (!_stricmp(sh.recent[i], mine)) continue;
            char name[128];
            ShProjectName(sh.recent[i], name, sizeof(name));
            snprintf(text[PM_RECENT + recents], 64, "Son: %.50s", name);
            recent[recents++] = i;
        }
        const int count = recents ? PM_RECENT + recents : PM_LINE3;
        for (int i = 0; i < count; ++i) items[i] = text[i];
        ShFieldMenuOpen(id, r.x, r.y + r.h, items, count);
    }
    int picked = -1;
    if (ShFieldMenuPicked(id, &picked)) {
        if (picked == PM_FOLDER) ShFolderWant(root);
        else if (picked == PM_PUBLISH) (void)ShPublish();
        else if (picked == PM_DIST) ShFolderWant(dist);
        else if (picked == PM_BACKUP) (void)ShBackupOpen(NULL);
        else if (picked == PM_OPEN) sh.request = SH_REQ_OPEN_PROJECT;
        else if (picked == PM_NEW) sh.request = SH_REQ_NEW_PROJECT;
        else if (picked == PM_START) sh.screen = SH_START;
        else if (picked >= PM_RECENT && picked < PM_RECENT + recents) sh.request = SH_REQ_RECENT, sh.request_arg = recent[picked - PM_RECENT];
    }
    return r.w;
}
// Oyna (dugme + secenekler) ve kayit durumu. Donus: solunda kalan yerin sag siniri.
static f32 ShBarActions(f32 right, f32 y, f32 h, bool wide) {
    const ShTheme* t = &shu.theme;
    // Secenek oku
    const uint64_t menu_id = ShId("top.playmenu", 0);
    ShRect arrow = {right - ShDp(20), y, ShDp(20), h};
    ShFieldSeen(menu_id, arrow);
    if (ShClick(menu_id, arrow)) {
        static char entry[2][64];
        static const char* items[7] = {"Oyunu baştan oyna\tF5", "Bu odadan oyna\tShift+F5", "Kendi penceresinde oyna", "Önizlemeyi tam ekran yap\tF11", "-", entry[0], entry[1]};
        // Projede hem oyun dili hem C varsa hangisinin oynanacagi secilir.
        const bool both = ShProjectOpen() && EdFindAsset("@script.main") >= 0 && EdDllAvailable();
        sprintf_s(entry[0], 64, "%s  Oyun dili (.magc) ile oyna", ed.entry == ED_ENTRY_SCRIPT ? "✓" : "   ");
        sprintf_s(entry[1], 64, "%s  C kodu ile oyna", ed.entry == ED_ENTRY_C ? "✓" : "   ");
        ShFieldMenuOpen(menu_id, arrow.x + arrow.w - ShDp(260), y + h, items, both ? 7 : 4);
    }
    if (ShHover(arrow) || shf.popup == menu_id) ShFillRound(arrow, 4, t->hover);
    ShFieldChevron(arrow, t->dim);
    int picked = -1;
    if (ShFieldMenuPicked(menu_id, &picked)) {
        if (picked == 0) (void)ShPlay(SH_PLAY_GAME);
        if (picked == 1) (void)ShPlay(SH_PLAY_ROOM);
        if (picked == 2) (void)ShPlay(SH_PLAY_WINDOW);
        if (picked == 3) sh_pv_want_full = true;
        if ((picked == 5 || picked == 6) && !ed.playing) {
            ed.entry = picked == 5 ? ED_ENTRY_SCRIPT : ED_ENTRY_C;
            ShPvRestart();
            ShToast(picked == 5 ? "Önizleme ve Oyna artık oyun dilini (.magc) çalıştırır." : "Önizleme ve Oyna artık C kodunu çalıştırır (gerekirse derlenir).");
        }
    }
    const uint64_t play_id = ShId("top.play", 0);
    const f32 pw = wide ? ShButtonIconWidth("Oyna") : h;
    ShRect play = {arrow.x - pw - ShDp(1), y, pw, h};
    ShFieldSeen(play_id, play);
    if (ShButtonIcon(play_id, play, SHI_PLAY, wide ? "Oyna" : NULL, wide ? SH_BUTTON_PRIMARY : SH_BUTTON_QUIET, false)) (void)ShPlay(SH_PLAY_GAME);
    ShHint(play, "Oyunu baştan, tam ekran oyna (F5). Çıkmak için F11.");
    right = play.x - ShDp(6);
    // Kayit durumu: kaydedilmemis varsa vurgulu "Kaydet", yoksa soluk onay
    const int unsaved = ShUnsaved();
    const uint64_t save_id = ShId("top.save", 0);
    const char* label = unsaved ? "Kaydet" : "Kaydedildi";
    const f32 sw = wide ? ShButtonIconWidth("Kaydedildi") : h;
    ShRect save = {right - sw, y, sw, h};
    ShFieldSeen(save_id, save);
    const bool clicked = ShClick(save_id, save);
    if (ShHover(save)) ShFillRound(save, 4, shu.active == save_id ? t->pressed : t->hover);
    const u32 color = unsaved ? 0xE5C07B : t->dim;
    ShIcon((ShRect){save.x + (wide ? ShDp(8) : 0), y, wide ? ShDp(18) : sw, h}, unsaved ? SHI_SAVE : SHI_CHECK, 13, color);
    if (wide) ShTextIn(SH_FONT_BODY, (ShRect){save.x + ShDp(32), y, sw - ShDp(34), h}, 13, color, label, SH_ALIGN_LEFT);
    ShHint(save, unsaved ? "Kaydedilmemiş değişiklik var: hepsini kaydet (Ctrl+S)." : "Her şey kayıtlı.");
    if (clicked) (void)ShSaveAll(false);
    return save.x - ShDp(4);
}
// Sorunlar ve bildirimler. Donus: solunda kalan yerin sag siniri.
static f32 ShBarAlerts(f32 right, f32 y, f32 h) {
    const ShTheme* t = &shu.theme;
    char count[12] = "";
    const uint64_t bell_id = ShId("top.bell", 0);
    if (sh_news_unread) sprintf_s(count, sizeof(count), "%d", sh_news_unread > 99 ? 99 : sh_news_unread);
    f32 w = h + (count[0] ? ShTextWidth(SH_FONT_BOLD, count, 12) + ShDp(4) : 0);
    ShRect bell = {right - w, y, w, h};
    ShFieldSeen(bell_id, bell);
    bool clicked = ShClick(bell_id, bell);
    if (ShHover(bell)) ShFillRound(bell, 4, t->hover);
    ShIcon((ShRect){bell.x, y, h, h}, SHI_BELL, 14, count[0] ? t->accent : t->text);
    if (count[0]) ShTextIn(SH_FONT_BOLD, (ShRect){bell.x + h - ShDp(4), y, w - h + ShDp(4), h}, 12, t->accent, count, SH_ALIGN_LEFT);
    ShHint(bell, "Bildirimler: biten işler ve hatalar.");
    if (clicked) ShPanelOpen(SHW_NEWS);
    right = bell.x - ShDp(2);
    const uint64_t problems_id = ShId("top.problems", 0);
    count[0] = 0;
    if (ed_problem_count) sprintf_s(count, sizeof(count), "%d", ed_problem_count);
    w = h + (count[0] ? ShTextWidth(SH_FONT_BOLD, count, 12) + ShDp(4) : 0);
    ShRect problems = {right - w, y, w, h};
    const u32 color = ed_problem_errors ? t->danger : ed_problem_count ? 0xE5C07B : t->text;
    ShFieldSeen(problems_id, problems);
    clicked = ShClick(problems_id, problems);
    if (ShHover(problems)) ShFillRound(problems, 4, t->hover);
    ShIcon((ShRect){problems.x, y, h, h}, SHI_WARNING, 14, color);
    if (count[0]) ShTextIn(SH_FONT_BOLD, (ShRect){problems.x + h - ShDp(4), y, w - h + ShDp(4), h}, 12, color, count, SH_ALIGN_LEFT);
    ShHint(problems, ed_problem_count ? "Projedeki sorunlar: tıkla, yerine git." : "Projede sorun yok.");
    if (clicked) ShPanelOpen(SHW_PROBLEMS);
    return problems.x - ShDp(4);
}
// Varlik listesinin aramasi: kimlik ya da okunur ad.
static bool ShAssetMatch(int i) {
    if (!sh.asset_query[0]) return true;
    char name[96];
    ShFriendlyName(ed.project.entries[i].id, name, sizeof(name));
    return ShMatch(ed.project.entries[i].id, sh.asset_query) || ShMatch(name, sh.asset_query);
}

// --- Olaylari izle: arka planda biten isler ve hatalar bildirime ---------------------------------------------------------
static void ShWatch(void) {
    static bool failed, building, bots;
    static char script[160];
    if (sh_pv.failed && !failed) {
        char text[260];
        snprintf(text, sizeof(text), "Önizleme durdu: %s", sh_pv.status[0] ? sh_pv.status : "oyun başlamadı");
        ShNewsAdd(text, true, true);
    }
    failed = sh_pv.failed;
    const char* error = sh_pv.running ? MagScriptError() : "";
    if (error[0] && strncmp(error, script, sizeof(script) - 1)) {
        char text[260];
        snprintf(text, sizeof(text), "Betik hatası: %.220s", error);
        ShNewsAdd(text, true, true);
    }
    snprintf(script, sizeof(script), "%s", error);
    if (building && !ed_dll.building) ShNewsAdd(ed_dll.last > 0 ? "C kodu derlendi." : "C kodu derlenemedi: Yazılımcı ekranındaki Hatalar'a bak.", ed_dll.last <= 0, true);
    building = ed_dll.building;
    if (bots && !ed_bots.running) {
        char text[200];
        snprintf(text, sizeof(text), "Botlar bitti: %d deneme, %d bulgu.", ed_bots.done, ed_bots.found_count);
        if (ed_bots.goals) snprintf(text, sizeof(text), "Botlar bitti: %d deneme, %d bulgu, %d kez hedefe varıldı.", ed_bots.done, ed_bots.found_count, ed_bots.goals);
        ShNewsAdd(text, ed_bots.found_count > 0, true);
    }
    bots = ed_bots.running;
}

// --- Pencereler --------------------------------------------------------------------------------------------------------
// Ortak cerceve: karartma, kutu, baslik, kapat. Donus: icerik alani (kaydirmali); kapandiysa w = 0.
static ShRect ShPanelBox(f32 w, f32 h, f32 pw, f32 ph, const char* title) {
    const ShTheme* t = &shu.theme;
    if (shw.fresh) shu.in.pressed = shu.in.released = false, shw.fresh = false;
    ShDarken(90);
    pw = fminf(pw, w - ShDp(40)), ph = fminf(ph, h - ShDp(80));
    ShRect box = {w - pw - ShDp(20), ShDp(52), pw, ph};
    if (box.x < ShDp(20)) box.x = (w - pw) * 0.5f;
    ShFillRound((ShRect){box.x, box.y + ShDp(4), box.w, box.h}, 10, 0x080808);
    ShFillRound(box, 9, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(box, 1), 8, t->panel);
    ShFieldSeen(ShId("panel.box", 0), box);
    ShTextIn(SH_FONT_BOLD, (ShRect){box.x + ShDp(14), box.y + ShDp(12), box.w - ShDp(68), ShDp(24)}, 15, t->text, title, SH_ALIGN_LEFT);
    ShRect close = {box.x + box.w - ShDp(40), box.y + ShDp(12), ShDp(26), ShDp(26)};
    ShFieldSeen(ShId("panel.close", 0), close);
    const bool out = shu.in.escape || (shu.in.pressed && !ShHover(box));
    if (ShButtonIcon(ShId("panel.close", 0), close, SHI_CLOSE, NULL, SH_BUTTON_QUIET, false) || out) {
        shw.open = SHW_NONE;
        shu.in.escape = false;
        return (ShRect){0};
    }
    return (ShRect){box.x + ShDp(14), box.y + ShDp(46), box.w - ShDp(28), box.h - ShDp(58)};
}
static void ShPanelScroll(ShRect list) {
    if (ShHover(list) && shu.in.wheel) shw.scroll -= shu.in.wheel * ShDp(60), shu.in.wheel = 0;
    if (shw.scroll > shw.content - list.h) shw.scroll = shw.content - list.h;
    if (shw.scroll < 0) shw.scroll = 0;
}
static bool ShPanelRow(ShRect list, ShRect row) {
    return row.y >= list.y - 0.5f && row.y + row.h <= list.y + list.h + 0.5f;
}
static f32 ShPanelTabs(ShRect r, const char* key, char tabs[][64], int count) {
    f32 x = r.x;
    for (int k = 0; k < count; ++k) {
        const f32 tw = ShTabWidth(tabs[k]);
        const ShRect tr = {x, r.y, tw, ShDp(28)};
        ShFieldSeen(ShId(key, k), tr);
        if (ShTab(ShId(key, k), tr, tabs[k], shw.tab == k)) shw.tab = k, shw.scroll = 0;
        x += tw + ShDp(4);
    }
    return ShDp(36);
}
// Sorun satiri: nokta, icerigin adi, metin (iki satira kadar); tiklayinca yerine gider.
static void ShProblemsList(ShRect list, bool role_only) {
    const ShTheme* t = &shu.theme;
    f32 y = list.y - shw.scroll;
    int shown = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ed_problem_count; ++i) {
            const EdProblem* p = &ed_problems[i];
            if (p->error != (pass == 0)) continue;
            const int asset = EdProblemAsset(p);
            const int type = asset >= 0 && asset < ed.project.count ? (int)ed.project.entries[asset].type : -1;
            if (role_only && !ShRoleOwns(sh.role, type)) continue;
            char name[96] = "Proje";
            if (type >= 0) ShFriendlyName(ed.project.entries[asset].id, name, sizeof(name));
            const f32 tw = list.w - ShDp(40);
            int lines = ShWrapLines(SH_FONT_BODY, tw, 12, p->say);
            if (lines > 4) lines = 4;
            const f32 rh = ShDp(26) + (f32)lines * ShLineHeight(12) + ShDp(6);
            const ShRect row = {list.x, y, list.w, rh};
            y += rh + ShDp(4);
            const int at = shown++;
            if (!ShPanelRow(list, row)) continue;
            const uint64_t id = ShId("problem.row", at);
            ShFieldSeen(id, row);
            const bool clicked = ShClick(id, row);
            ShFillRound(row, 5, ShHover(row) ? t->hover : t->panel_alt);
            ShFillRound((ShRect){row.x + ShDp(10), row.y + ShDp(10), ShDp(8), ShDp(8)}, 4, p->error ? t->danger : 0xE5C07B);
            ShPvLine((ShRect){row.x + ShDp(28), row.y + ShDp(3), row.w * 0.6f, ShDp(20)}, 13, t->text, name);
            ShTextIn(SH_FONT_BODY, (ShRect){row.x + row.w - ShDp(110), row.y + ShDp(3), ShDp(100), ShDp(20)}, 11, t->dim,
                     p->error ? "Hata" : "Uyarı", SH_ALIGN_RIGHT);
            ShTextWrap(SH_FONT_BODY, (ShRect){row.x + ShDp(28), row.y + ShDp(23), tw, (f32)lines * ShLineHeight(12)}, 12, t->dim, p->say, lines);
            if (clicked) {
                shw.open = SHW_NONE;
                ShGoProblem(p);
                return;
            }
            if (ShHover(row) && shu.in.rpressed) {
                static const char* items[2] = {"Yerine git", "Yapay zekâ için paketle…"};
                shw.menu_problem = i;
                ShFieldMenuOpen(ShId("problem.menu", 0), shu.in.mx, shu.in.my, items, 2);
                shu.in.rpressed = false;
            }
        }
    shw.content = y + shw.scroll - list.y;
    if (!shown)
        ShTextWrap(SH_FONT_BODY, (ShRect){list.x, list.y + ShDp(4), list.w, ShDp(40)}, 13, t->dim,
                   ed_problem_count ? "Bu rolde sorun yok." : "Sorun yok: bağlantılar, kilitler ve anlatı denetimi temiz.", 2);
}
static void ShProblemsWindow(f32 w, f32 h) {
    ShRect r = ShPanelBox(w, h, ShDp(620), ShDp(600), "Sorunlar");
    if (r.w <= 0) return;
    static char tabs[2][64];
    int mine = 0;
    for (int i = 0; i < ed_problem_count; ++i) {
        const int asset = EdProblemAsset(&ed_problems[i]);
        mine += asset >= 0 && asset < ed.project.count && ShRoleOwns(sh.role, ed.project.entries[asset].type);
    }
    sprintf_s(tabs[0], 64, "Bütün proje (%d)", ed_problem_count);
    sprintf_s(tabs[1], 64, "Bu rol (%d)", mine);
    const f32 used = ShPanelTabs(r, "problem.tab", tabs, 2);
    r.y += used, r.h -= used;
    ShPanelScroll(r);
    int picked = -1;
    if (ShFieldMenuPicked(ShId("problem.menu", 0), &picked) && shw.menu_problem < ed_problem_count) {
        const EdProblem* p = &ed_problems[shw.menu_problem];
        shw.open = SHW_NONE;
        if (picked == 0) ShGoProblem(p);
        else EdExportProblem(p);
        return;
    }
    ShProblemsList(r, shw.tab == 1);
}
static void ShNewsWindow(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    ShRect r = ShPanelBox(w, h, ShDp(520), ShDp(520), "Bildirimler");
    if (r.w <= 0) return;
    sh_news_unread = 0;
    if (sh_news_count) {
        ShRect clear = {r.x + r.w - ShDp(90), r.y, ShDp(90), ShDp(28)};
        ShFieldSeen(ShId("news.clear", 0), clear);
        if (ShButton(ShId("news.clear", 0), clear, "Temizle", SH_BUTTON_QUIET)) sh_news_count = 0;
        r.y += ShDp(34), r.h -= ShDp(34);
    }
    ShPanelScroll(r);
    f32 y = r.y - shw.scroll;
    for (int i = sh_news_count - 1; i >= 0; --i) {
        const ShNews* n = &sh_news[i];
        int lines = ShWrapLines(SH_FONT_BODY, r.w - ShDp(90), 13, n->text);
        if (lines > 4) lines = 4;
        const ShRect row = {r.x, y, r.w, (f32)lines * ShLineHeight(13) + ShDp(12)};
        y += row.h + ShDp(4);
        if (!ShPanelRow(r, row)) continue;
        ShFillRound(row, 5, t->panel_alt);
        ShFillRound((ShRect){row.x + ShDp(10), row.y + ShDp(12), ShDp(7), ShDp(7)}, 4, n->bad ? t->danger : 0x6CC28A);
        ShTextWrap(SH_FONT_BODY, (ShRect){row.x + ShDp(26), row.y + ShDp(6), r.w - ShDp(90), row.h - ShDp(8)}, 13, t->text, n->text, lines);
        ShTextIn(SH_FONT_BODY, (ShRect){row.x + row.w - ShDp(58), row.y + ShDp(4), ShDp(50), ShDp(22)}, 11, t->dim, n->when, SH_ALIGN_RIGHT);
    }
    shw.content = y + shw.scroll - r.y;
    if (!sh_news_count) ShPvLine((ShRect){r.x, r.y, r.w, ShDp(24)}, 13, t->dim, "Bildirim yok.");
}
// Varligin kullanildigi yerler (editor_manage.c EdScanUses): tiklayinca oraya gider.
static void ShUsesOpen(int asset) {
    if (asset < 0 || asset >= ed.project.count) return;
    (void)ShSaveAll(true); // tarama diskteki hali okur
    (void)EdScanImpact(asset); // dogrudan (ed_use_list) + dolayli (ed_impact; 28.7)
    shw.open = SHW_NONE;
    ShPanelOpen(SHW_USES);
    shw.asset = asset;
    shw.name[0] = 0;
}
// Bayrak ya da sayi: kim yaziyor, kim okuyor.
static void ShNameUsesOpen(const char* name) {
    (void)ShSaveAll(true);
    ed_impact_count = 0;
    (void)EdScanName(name);
    shw.open = SHW_NONE;
    ShPanelOpen(SHW_USES);
    shw.asset = -1;
    strcpy_s(shw.name, sizeof(shw.name), name);
}
static void ShUsesWindow(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    char title[160], name[96] = "?";
    const bool named = shw.name[0] != 0; // bayrak ya da sayi
    if (shw.asset >= 0 && shw.asset < ed.project.count) ShFriendlyName(ed.project.entries[shw.asset].id, name, sizeof(name));
    if (named) strcpy_s(name, sizeof(name), shw.name);
    snprintf(title, sizeof(title), named ? "“%s”: kim yazıyor, kim okuyor (%d)" : "“%s” nerede kullanılıyor (%d)", name, ed_use_total);
    ShRect r = ShPanelBox(w, h, ShDp(600), ShDp(520), title);
    if (r.w <= 0) return;
    ShPanelScroll(r);
    f32 y = r.y - shw.scroll;
    if (!named && ed_use_count) { // ozet: degisirse ne etkilenir
        char what[200], text[260];
        EdImpactText(what, sizeof(what));
        snprintf(text, sizeof(text), "Değişirse etkilenir: %s", what[0] ? what : "yalnız proje ayarı");
        const ShRect row = {r.x, y, r.w, ShDp(24)};
        if (ShPanelRow(r, row)) ShPvLine(row, 13, t->text, text);
        y += row.h + ShDp(4);
    }
    int order[ED_USES_MAX], n = 0; // yazanlar once
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ed_use_count; ++i)
            if (!named ? !pass : ed_use_writes[i] == !pass) order[n++] = i;
    for (int j = 0; j < n; ++j) {
        const int i = order[j];
        const EdUse* u = &ed_use_list[i];
        const ShRect row = {r.x, y, r.w, ShDp(46)};
        y += row.h + ShDp(4);
        if (!ShPanelRow(r, row)) continue;
        const uint64_t id = ShId("use.row", i);
        ShFieldSeen(id, row);
        const bool clicked = ShClick(id, row);
        ShFillRound(row, 5, ShHover(row) ? t->hover : t->panel_alt);
        const int type = u->asset >= 0 && u->asset < ed.project.count ? (int)ed.project.entries[u->asset].type : -1;
        ShIcon((ShRect){row.x + ShDp(8), row.y, ShDp(20), row.h}, type >= 0 ? ShTypeIcon(type) : u->asset == -1 ? SHI_SETTINGS : SHI_CODE, 14, t->dim);
        const f32 tag = named ? ShDp(64) : 0;
        ShPvLine((ShRect){row.x + ShDp(36), row.y + ShDp(3), row.w - ShDp(44) - tag, ShDp(20)}, 13, t->text, u->where);
        if (named) ShTextIn(SH_FONT_BOLD, (ShRect){row.x + row.w - tag - ShDp(8), row.y + ShDp(3), tag, ShDp(20)}, 12, ed_use_writes[i] ? 0xE5C07B : t->dim, ed_use_writes[i] ? "yazıyor" : "okuyor", SH_ALIGN_RIGHT);
        ShPvLine((ShRect){row.x + ShDp(36), row.y + ShDp(23), row.w - ShDp(44), ShDp(18)}, 12, t->dim, u->text);
        if (clicked) {
            shw.open = SHW_NONE;
            (void)ShGoLine(u->asset, u->line, u->where);
            return;
        }
    }
    if (ed_impact_count) { // zincirle etkilenenler
        const ShRect head = {r.x, y + ShDp(4), r.w, ShDp(24)};
        if (ShPanelRow(r, head)) ShPvLine(head, 13, t->accent, "Dolaylı etkilenenler");
        y += head.h + ShDp(8);
    }
    for (int i = 0; i < ed_impact_count; ++i) {
        const EdImpactRow* e = &ed_impact[i];
        const ShRect row = {r.x, y, r.w, ShDp(28)};
        y += row.h + ShDp(3);
        if (!ShPanelRow(r, row)) continue;
        const uint64_t id = ShId("use.impact", i);
        ShFieldSeen(id, row);
        const bool clicked = ShClick(id, row);
        ShFillRound(row, 5, ShHover(row) ? t->hover : t->panel_alt);
        ShIcon((ShRect){row.x + ShDp(8), row.y, ShDp(20), row.h}, ShTypeIcon((int)ed.project.entries[e->asset].type), 14, t->dim);
        char target[96], via[96], text[260];
        ShFriendlyName(ed.project.entries[e->asset].id, target, sizeof(target));
        ShFriendlyName(e->via >= 0 && e->via < ed.project.count ? ed.project.entries[e->via].id : "?", via, sizeof(via));
        if (e->how[0]) snprintf(text, sizeof(text), "%s  ·  %s", target, e->how);
        else snprintf(text, sizeof(text), "%s  ·  %s üzerinden", target, via);
        ShPvLine((ShRect){row.x + ShDp(36), row.y, row.w - ShDp(44), row.h}, 13, t->text, text);
        if (clicked) {
            shw.open = SHW_NONE;
            (void)ShGoAsset(e->asset);
            return;
        }
    }
    shw.content = y + shw.scroll - r.y;
    if (!ed_use_count)
        ShTextWrap(SH_FONT_BODY, (ShRect){r.x, r.y, r.w, ShDp(44)}, 13, t->dim, named ? "Hiçbir yerde geçmiyor: kullanılmayan bir ad." : "Hiçbir yerde kullanılmıyor: silmek oyunu etkilemez.", 2);
    else if (ed_use_total > ed_use_count) {
        char more[80];
        snprintf(more, sizeof(more), "… ve %d yer daha", ed_use_total - ed_use_count);
        if (y + ShDp(20) <= r.y + r.h) ShPvLine((ShRect){r.x, y, r.w, ShDp(20)}, 12, t->dim, more);
    }
}

// --- Kisayollar (F1) ---------------------------------------------------------------------------------------------------
typedef struct {
    const char *key, *text;
} ShKeyHelp;
static const ShKeyHelp sh_help_general[] = {
    {"Ctrl+S", "Her şeyi kaydet"}, {"Ctrl+Z / Ctrl+Y", "Geri al / yinele"}, {"Ctrl+P", "Her şeyi ara: oda, diyalog, komut"},
    {"Ctrl+F", "Bulunduğun ekranda ara"}, {"F5", "Oyunu baştan oyna (tam ekran)"}, {"Shift+F5", "Bu odadan oyna"},
    {"F11", "Önizlemeyi tam ekran yap ya da kapat"}, {"F2", "Seçili varlığı yeniden adlandır"}, {"Ctrl+D", "Çoğalt"},
    {"Delete", "Sil"}, {"Esc", "Seçimi bırak, açık listeyi ya da pencereyi kapat"}, {"Sağ tık", "Üstündeki şeyle yapılabilecekler"},
    {"Orta tuş / sağ sürükle", "Tuvali kaydır"}, {"Tekerlek", "Yakınlaştır ya da listeyi kaydır"}, {"Tab", "Sonraki yazı alanı"},
    {"Başlığa tık", "Panelin bölümünü kapat ya da aç"}, {NULL, NULL}};
static const ShKeyHelp sh_help_roles[SH_ROLES][14] = {
    [SH_ROLE_LEVEL] = {{"Sürükle", "Nesneyi taşı; köşesinden boyutlandır"}, {"Shift+tık / kutu çiz", "Birden çok seç"},
                       {"Alt", "Sürüklerken hizalamayı kapat"}, {"Ok tuşları", "Seçileni 1 birim taşı (Shift: ızgara adımı)"}, {"R / Shift+R", "15° döndür"}, {"F", "Yansıt"},
                       {"+ / - / 0", "Büyüt, küçült, odayı sığdır"}, {"B R F E I K", "Karo: fırça, dikdörtgen, doldur, silgi, damlalık, kural"},
                       {"X", "Karo: rastgele karo"}, {"Ctrl+C / Ctrl+V", "Kopyala, yapıştır"},
                       {"Çift tık", "Oyuncu: animatörde aç; kapı: odaya git"}, {NULL, NULL}},
    [SH_ROLE_ANIMATION] = {{"Boşluk", "Oynat / duraklat"}, {"← / →", "Önceki / sonraki kare"}, {"Home", "İlk kare"}, {"↑ / ↓", "Önceki / sonraki klip"},
                           {"Shift+tık / sürükle (kareler)", "Birden çok kare seç / kareleri taşı"},
                           {"Ctrl+C / X / V / D", "Kareleri kopyala, kes, yapıştır, çoğalt"}, {"Delete, Ctrl+← / →", "Seçili kareleri sil, taşı"}, {"Ok tuşları (katman, nokta)", "Katmanı ya da noktayı 1 piksel taşı (Shift: 10); kare için , ve ."},
                           {"Sağ tık (zaman çizelgesi)", "Kare işlemleri; kareye ses, efekt, vuruş"}, {"Dosya bırak", "Aseprite, PNG ya da .glb al (katman kipinde: katman)"}, {NULL, NULL}},
    [SH_ROLE_STORY] = {{"Tab", "Seçili düğümden sonra yeni satır"}, {"Enter", "Metni düzenle"}, {"Ctrl+D", "Düğümü çoğalt"}, {"F", "Bütün diyaloğu sığdır"},
                       {"Ok tuşları", "Düğümü taşı (Shift: uzağa)"}, {"Port sürükle", "Seçeneği başka düğüme bağla"},
                       {"Bölümler: oklar, Enter", "Kartlarda gez, konuşmasını aç"}, {"Bölümler: Ctrl+D, Delete", "Sahneyi çoğalt, sil"}, {NULL, NULL}},
    [SH_ROLE_CINEMA] = {{"Boşluk", "Sahneyi oynat / duraklat"}, {"← / →", "Zamanı 0,1 sn kaydır (Shift: 1 sn)"}, {"Ok tuşları (katman seçili)", "Katmanı 1 piksel taşı (Shift: 10)"}, {"Sürükle (zaman çizelgesi)", "Anahtarı ya da işareti taşı"},
                        {"Sağ tık", "Anahtar ve işaret ekle"}, {"K", "Bu ana anahtar ekle"}, {"Dosya bırak", "PNG katman, ses işareti olur"}, {NULL, NULL}},
    [SH_ROLE_SOUND] = {{"Tık", "Sesi seç ve dinle"}, {"Dosya bırak", "WAV ya da OGG al"}, {NULL, NULL}},
    [SH_ROLE_UI] = {{"Sürükle", "Öğeyi taşı; köşesinden boyutlandır"}, {"Ok tuşları", "Seçileni 4 birim taşı (Shift: 16)"},
                    {"Ctrl+D", "Öğeyi çoğalt"}, {"Boş yerden çerçeve, Shift+tık", "Birden çok öğe seç (Ctrl+A: hepsi)"},
                    {"Ctrl+G / Ctrl+Shift+G", "Grupla / grubu çöz"}, {"Ctrl+C / Ctrl+V", "Kopyala; başka ekrana da yapıştır"}, {"Alt", "Sürüklerken kenarlara yapışmayı kapat"},
                    {"Çift tık", "Grubun ya da bileşenin içindekini seç"}, {"Önizlemede sağ tık", "Görünen yazının ya da kutunun ayarını aç"}, {NULL, NULL}},
    [SH_ROLE_CODE] = {{"Ctrl+S", "Kaydet ve denetle"}, {"Ctrl+F", "Kodda ara; Enter sonraki, Shift+Enter önceki"}, {"Satır numarasına tık", "Kesme noktası"},
                      {"Ctrl+Boşluk", "Öneri listesi (iki harfte kendiliğinden açılır; Enter ya da Tab yazar)"}, {"Ctrl+Z / Ctrl+Y", "Yazdığını geri al, yinele"},
                      {"Tab / Shift+Tab", "Dört boşluk; seçili satırları içeri ya da dışarı al"}, {"Önizlemede nesneye tık", "Nesnenin kod kartını aç"}, {NULL, NULL}},
    [SH_ROLE_TEST] = {{"Bulguya ya da hataya çift tık", "O deneyi önizlemede aynı ana kadar oynat"}, {"Sağ tık", "Seviyede göster, yeniden dene, teste ekle, durumunu değiştir"},
                      {"Kapsamada çift tık", "Görülmeyen odayı, konuşmayı, ekranı kendi yerinde aç"},
                      {".magtest bırak", "Oyuncunun kaydını haritada göster"}, {NULL, NULL}}};
static void ShHelpWindow(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    ShRect r = ShPanelBox(w, h, ShDp(560), ShDp(600), "Kısayollar");
    if (r.w <= 0) return;
    static char tabs[2][64];
    sprintf_s(tabs[0], 64, "%s", sh_roles[sh.role].name);
    sprintf_s(tabs[1], 64, "Her ekranda");
    const f32 used = ShPanelTabs(r, "help.tab", tabs, 2);
    r.y += used, r.h -= used;
    ShPanelScroll(r);
    f32 y = r.y - shw.scroll;
    if (shw.tab == 0) {
        y += ShTextWrap(SH_FONT_BODY, (ShRect){r.x, y, r.w, ShDp(40)}, 13, t->dim, sh_roles[sh.role].text, 2) + ShDp(8);
    }
    const ShKeyHelp* list = shw.tab == 0 ? sh_help_roles[sh.role] : sh_help_general;
    const f32 kw = fminf(ShDp(200), r.w * 0.4f);
    for (; list->key; ++list) {
        int lines = ShWrapLines(SH_FONT_BODY, r.w - kw - ShDp(12), 13, list->text);
        const ShRect row = {r.x, y, r.w, (f32)(lines > 1 ? lines : 1) * ShLineHeight(13) + ShDp(10)};
        y += row.h;
        if (!ShPanelRow(r, row)) continue;
        ShPvLine((ShRect){row.x, row.y, kw, ShDp(26)}, 13, t->accent, list->key);
        ShTextWrap(SH_FONT_BODY, (ShRect){row.x + kw + ShDp(12), row.y + ShDp(4), r.w - kw - ShDp(12), row.h}, 13, t->text, list->text, lines);
    }
    shw.content = y + shw.scroll - r.y;
}
static void ShExportWindow(f32 w, f32 h); // shell_export.c
static void ShPanelDraw(f32 w, f32 h) {
    if (shw.open == SHW_PROBLEMS) ShProblemsWindow(w, h);
    else if (shw.open == SHW_NEWS) ShNewsWindow(w, h);
    else if (shw.open == SHW_USES) ShUsesWindow(w, h);
    else if (shw.open == SHW_HELP) ShHelpWindow(w, h);
    else if (shw.open == SHW_EXPORT) ShExportWindow(w, h);
}
