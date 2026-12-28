// Yedekler penceresi (Eksikler 3): ust cubukta ⋯ → Yedekler. Solda yedekler (gun ve saat), sagda secili yedekle simdiki
// projenin farki; tek dosya ya da hepsi geri getirilir. Acilamayan proje icin baslangic ekranindan da acilir: o zaman proje
// kok yoluyla geri getirilir ve yeniden acilir. Model: common/editor_backup.c.
static struct {
    bool open, closed_project; // closed_project: proje acilamadi, kok yoluyla calisilir
    wchar_t root[1100], manifest[1100];
    EdBackupEntry list[ED_BACKUP_LIST];
    int count, selected;
    EdBackupDiffRow* rows;
    int row_cap, rows_count; // rows_count: farkli dosya sayisi (-1 okunamadi)
    int revision, taken, finished; // liste ve fark ne zaman yenilendi; gorulen son is
    bool confirm, fresh; // fresh: acildigi kare (acan tik pencereyi hemen kapatmasin)
    f32 list_scroll, row_scroll;
    char status[300];
    bool want_reopen; // baslangic ekrani: geri getirilen proje acilsin (win32_shell.c)
} shb = {.selected = -1};
static wchar_t sh_folder[1100]; // Dosya Gezgini'nde acilacak klasor (shell.c SH_REQ_FOLDER)
static bool sh_folder_want;
static void ShCrashFolderOpen(void) { // editorun hata raporlari
    if (!EdCrashFolder(sh_folder, 1100)) return;
    EdBackupDirs(sh_folder);
    CreateDirectoryW(sh_folder, NULL);
    sh_folder_want = true;
}

// "20261225-140500" -> "Bugün 14:05", "Dün 14:05", "23 Aralık 14:05" (baska yilda yil da yazilir).
static void ShBackupWhen(const char* stamp, const char* today, char* out, size_t cap) {
    static const char* const months[] = {"Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran", "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"};
    long long a = 0, b = 0;
    int month = (stamp[4] - '0') * 10 + stamp[5] - '0', day = (stamp[6] - '0') * 10 + stamp[7] - '0';
    if (!EdBackupWhen(stamp, &a) || !EdBackupWhen(today, &b) || month < 1 || month > 12) {
        snprintf(out, cap, "%s", stamp);
        return;
    }
    long long days = b / 86400 - a / 86400;
    if (days == 0) snprintf(out, cap, "Bugün %.2s:%.2s", stamp + 9, stamp + 11);
    else if (days == 1) snprintf(out, cap, "Dün %.2s:%.2s", stamp + 9, stamp + 11);
    else if (strncmp(stamp, today, 4)) snprintf(out, cap, "%d %s %.4s %.2s:%.2s", day, months[month - 1], stamp, stamp + 9, stamp + 11);
    else snprintf(out, cap, "%d %s %.2s:%.2s", day, months[month - 1], stamp + 9, stamp + 11);
}
static void ShBackupDiffNow(void) {
    if (!shb.rows) {
        shb.row_cap = 2000;
        shb.rows = calloc((size_t)shb.row_cap, sizeof(*shb.rows));
        if (!shb.rows) shb.row_cap = 0;
    }
    shb.rows_count = shb.selected >= 0 && shb.selected < shb.count ? EdBackupDiff(shb.root, shb.list[shb.selected].stamp, shb.rows, shb.row_cap) : 0;
    shb.confirm = false;
    shb.revision = (int)ed_revision;
}
static void ShBackupRefresh(const char* keep) { // keep: secili kalacak yedek (NULL en yenisi)
    shb.count = EdBackupList(shb.root, shb.list, ED_BACKUP_LIST);
    shb.selected = shb.count ? 0 : -1;
    for (int i = 0; keep && i < shb.count; ++i)
        if (!strcmp(shb.list[i].stamp, keep)) shb.selected = i;
    shb.taken = ed_backup.taken;
    ShBackupDiffNow();
}
// Acik projenin yedekleri; manifest verilirse acilamayan projeninki. Donus: gosterilecek yedek var.
static bool ShBackupOpen(const wchar_t* manifest) {
    const wchar_t* path = manifest ? manifest : ed_manifest_path;
    if (!EdBackupRoot(path, shb.root, 1100)) return false;
    wcsncpy_s(shb.manifest, 1100, path, _TRUNCATE);
    shb.closed_project = manifest != NULL;
    shb.list_scroll = shb.row_scroll = 0;
    shb.status[0] = 0;
    shu.focus = 0;
    ShBackupRefresh(NULL);
    if (manifest && !shb.count) return false;
    shb.open = shb.fresh = true;
    return true;
}
static void ShBackupApply(const char* only) {
    char stamp[16], when[64], today[16];
    strcpy_s(stamp, sizeof(stamp), shb.list[shb.selected].stamp);
    ed.error[0] = 0;
    int n = shb.closed_project ? EdBackupRestore(shb.root, stamp, only) : EdBackupRestoreOpen(stamp, only);
    EdBackupNow(today);
    ShBackupWhen(stamp, today, when, sizeof(when));
    if (n < 0) snprintf(shb.status, sizeof(shb.status), "%s", EdExplained(ed.error));
    else if (only) snprintf(shb.status, sizeof(shb.status), "%.120s geri geldi (%s).%s", only, when, shb.closed_project ? "" : " Ctrl+Z geri alır.");
    else snprintf(shb.status, sizeof(shb.status), "Proje %s hâline döndü: %d dosya. Önceki hâli de yedekte.", when, n);
    if (n > 0 && shb.closed_project) shb.want_reopen = true;
    ShBackupRefresh(stamp);
}
static void ShBackupPanel(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    if (shb.fresh) shu.in.pressed = shu.in.released = false, shb.fresh = false;
    ShDarken(90);
    if (shb.taken != ed_backup.taken && !EdBackupBusy()) ShBackupRefresh(shb.selected > 0 ? shb.list[shb.selected].stamp : NULL);
    else if (shb.revision != (int)ed_revision) ShBackupDiffNow();
    if (shb.finished != ed_backup.finished) {
        shb.finished = ed_backup.finished;
        if (ed_backup.reason == ED_BACKUP_MANUAL)
            strcpy_s(shb.status, sizeof(shb.status),
                     ed_backup.result == 1   ? "Yedek alındı."
                     : ed_backup.result == 0 ? "Son yedekten beri değişiklik yok."
                                             : "Yedek alınamadı: diskte yer var mı?");
    }
    f32 pw = fminf(ShDp(860), w - ShDp(40)), ph = fminf(ShDp(560), h - ShDp(80));
    ShRect box = {floorf((w - pw) * 0.5f), floorf((h - ph) * 0.5f), pw, ph};
    ShFillRound((ShRect){box.x, box.y + ShDp(4), box.w, box.h}, 10, 0x080808);
    ShFillRound(box, 9, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(box, 1), 8, t->panel);
    ShFieldSeen(ShId("backup.box", 0), box);
    f32 x = box.x + ShDp(14), y = box.y + ShDp(12), iw = box.w - ShDp(28);
    ShTextIn(SH_FONT_BOLD, (ShRect){x, y, iw - ShDp(40), ShDp(24)}, 15, t->text, "Yedekler", SH_ALIGN_LEFT);
    ShRect close = {box.x + box.w - ShDp(40), y, ShDp(26), ShDp(26)};
    ShFieldSeen(ShId("backup.close", 0), close);
    if (ShButtonIcon(ShId("backup.close", 0), close, SHI_CLOSE, NULL, SH_BUTTON_QUIET, false)) {
        shb.open = false;
        return;
    }
    y += ShDp(28);
    ShPvLine((ShRect){x, y, iw, ShDp(18)}, 12, t->dim,
             shb.closed_project ? "Proje açılamadı. Bir yedeği seç ve bu hâle döndür; şimdiki dosyalar da saklanır."
                                : "Proje çalışırken kendiliğinden yedeklenir. Geri getirmeden önceki hâl de saklanır.");
    y += ShDp(26);
    f32 bottom = box.y + box.h - ShDp(80), left_w = fminf(ShDp(230), iw * 0.36f);
    // Sol: yedekler.
    char today[16];
    EdBackupNow(today);
    ShRect list = {x, y, left_w, bottom - y};
    f32 rh = ShDp(40), content = (f32)shb.count * rh;
    ShFillRound(list, 6, t->panel_alt);
    if (ShHover(list) && shu.in.wheel) shb.list_scroll -= shu.in.wheel * ShDp(60), shu.in.wheel = 0;
    if (shb.list_scroll > content - list.h) shb.list_scroll = content - list.h;
    if (shb.list_scroll < 0) shb.list_scroll = 0;
    for (int i = 0; i < shb.count; ++i) {
        ShRect row = {list.x + ShDp(4), list.y + (f32)i * rh - shb.list_scroll + ShDp(2), list.w - ShDp(8), rh - ShDp(4)};
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        uint64_t id = ShId("backup.row", i);
        char when[64];
        static const char* const reasons[] = {"otomatik", "elle alındı", "geri getirmeden önce"};
        ShFieldSeen(id, row);
        if (ShClick(id, row) && i != shb.selected) {
            shb.selected = i, shb.row_scroll = 0, shb.status[0] = 0;
            ShBackupDiffNow();
        }
        if (i == shb.selected || ShHover(row)) ShFillRound(row, 4, i == shb.selected ? t->accent_soft : t->hover);
        ShBackupWhen(shb.list[i].stamp, today, when, sizeof(when));
        ShPvLine((ShRect){row.x + ShDp(8), row.y + ShDp(2), row.w - ShDp(16), ShDp(18)}, 13, t->text, when);
        ShPvLine((ShRect){row.x + ShDp(8), row.y + ShDp(19), row.w - ShDp(16), ShDp(15)}, 11, t->dim, reasons[shb.list[i].reason]);
    }
    if (!shb.count)
        ShTextWrap(SH_FONT_BODY, ShInset(list, 10), 13, t->dim, EdBackupBusy() ? "İlk yedek alınıyor…" : "Henüz yedek yok.", 2);
    // Sag: simdiki halden farki.
    f32 rx = x + left_w + ShDp(14), rw = iw - left_w - ShDp(14);
    int changes = 0;
    for (int i = 0; i < shb.rows_count && i < shb.row_cap; ++i) changes += shb.rows[i].kind != ED_BACKUP_NEW;
    char head[160];
    if (shb.selected < 0) head[0] = 0;
    else if (shb.rows_count < 0) strcpy_s(head, sizeof(head), "Bu yedek okunamadı.");
    else if (!shb.rows_count) strcpy_s(head, sizeof(head), "Proje şu an bu yedekle aynı.");
    else snprintf(head, sizeof(head), "Şimdiki projeden farkı: %d dosya", shb.rows_count);
    ShPvLine((ShRect){rx, y, rw, ShDp(20)}, 13, t->text, head);
    ShRect rows = {rx, y + ShDp(24), rw, bottom - y - ShDp(24)};
    rh = ShDp(30);
    int shown = shb.rows_count < shb.row_cap ? shb.rows_count : shb.row_cap;
    content = (f32)(shown > 0 ? shown : 0) * rh;
    if (ShHover(rows) && shu.in.wheel) shb.row_scroll -= shu.in.wheel * ShDp(60), shu.in.wheel = 0;
    if (shb.row_scroll > content - rows.h) shb.row_scroll = content - rows.h;
    if (shb.row_scroll < 0) shb.row_scroll = 0;
    bool busy = EdBackupBusy();
    for (int i = 0; i < shown; ++i) {
        ShRect row = {rows.x, rows.y + (f32)i * rh - shb.row_scroll, rows.w, rh - ShDp(3)};
        if (row.y < rows.y - 0.5f || row.y + row.h > rows.y + rows.h + 0.5f) continue;
        static const char* const kinds[] = {"değişti", "silinmiş", "sonradan eklendi"};
        static const u32 colors[] = {0xE5C07B, 0xE06C75, 0x8A9199};
        const EdBackupDiffRow* d = &shb.rows[i];
        ShFillRound(row, 4, t->panel_alt);
        f32 kw = ShDp(112), bw = d->kind == ED_BACKUP_NEW ? 0 : ShDp(86);
        ShPvLine((ShRect){row.x + ShDp(8), row.y, kw - ShDp(8), row.h}, 11, colors[d->kind], kinds[d->kind]);
        ShPvLine((ShRect){row.x + kw, row.y, row.w - kw - bw - ShDp(6), row.h}, 12, t->text, d->path);
        if (bw > 0 && !busy) {
            ShRect one = {row.x + row.w - bw, row.y + ShDp(2), bw - ShDp(3), row.h - ShDp(4)};
            ShFieldSeen(ShId("backup.one", i), one);
            if (ShButton(ShId("backup.one", i), one, "Geri getir", SH_BUTTON_QUIET)) {
                char path[300];
                strcpy_s(path, sizeof(path), d->path);
                ShBackupApply(path);
                return; // liste degisti
            }
        }
    }
    // Alt: durum ve dugmeler.
    f32 by = box.y + box.h - ShDp(46);
    if (shb.status[0] || busy)
        ShPvLine((ShRect){x, by - ShDp(26), iw, ShDp(20)}, 12, 0xE5C07B, busy ? "Yedek alınıyor…" : shb.status);
    ShRect take = {x, by, ShDp(130), ShDp(32)}, folder = {x + ShDp(138), by, ShDp(116), ShDp(32)};
    if (!shb.closed_project && !busy) {
        ShFieldSeen(ShId("backup.take", 0), take);
        if (ShButton(ShId("backup.take", 0), take, "Şimdi yedekle", SH_BUTTON_NORMAL)) {
            shb.status[0] = 0;
            (void)EdBackupStart(ED_BACKUP_MANUAL);
        }
    }
    ShFieldSeen(ShId("backup.folder", 0), folder);
    if (ShButton(ShId("backup.folder", 0), folder, "Klasörü aç", SH_BUTTON_QUIET) && EdBackupFolder(shb.root, sh_folder, 1100)) sh_folder_want = true;
    if (shb.selected >= 0 && changes > 0 && !busy) {
        char label[96];
        snprintf(label, sizeof(label), shb.confirm ? "Eminim: %d dosyayı değiştir" : "Hepsini bu hâle döndür", changes);
        f32 bw = ShDp(240);
        ShRect all = {x + iw - bw, by, bw, ShDp(32)};
        ShFieldSeen(ShId("backup.all", 0), all);
        if (ShButton(ShId("backup.all", 0), all, label, SH_BUTTON_PRIMARY)) {
            if (shb.confirm) ShBackupApply(NULL);
            else shb.confirm = true;
        }
    }
    if (shu.in.escape || (shu.in.pressed && !ShHover(box))) shb.open = false, shu.focus = 0;
}
