// Ekip notlari paneli (kullanici istegi): ust cubukta arama kutusunun yaninda "Notlar" dugmesi, her rolde ayni. Panelde
// bulunulan yerin (acik ekran, motor penceresi, nesne ya da rol) notlari, butun notlar ve benim notlarim; not ekle, kendi
// notunu sil, yazar adi. Yer anahtari ekranlar AnNotes cagirdiginda yazilir (shell_rows.c); cagirmayan ekranda rolun anahtari.
// Model: common/editor_team_notes.c (data/notes.mag).

static void ShDarken(int keep); // shell.c
static struct {
    bool open;
    int tab; // 0 burasi, 1 tumu, 2 benim
    char key[64], label[96]; // bu karede gecerli yer (onceki kareden)
    char next_key[64], next_label[96]; // bu karede ekranlarin yazdigi
    char draft[400], author[48];
    f32 scroll, content;
    char status[160];
} shn;

// Ekranlar her karede bulunulan yeri yazar (son yazan gecerli).
static void ShNotesContext(const char* key, const char* label) {
    strncpy_s(shn.next_key, sizeof(shn.next_key), key, _TRUNCATE);
    strncpy_s(shn.next_label, sizeof(shn.next_label), label ? label : key, _TRUNCATE);
}
// Kare sonu: yazilan yer bir sonraki karede panelin "burasi" olur.
static void ShNotesFrameEnd(void) {
    strcpy_s(shn.key, sizeof(shn.key), shn.next_key);
    strcpy_s(shn.label, sizeof(shn.label), shn.next_label);
}
static void ShNotesOpen(int tab) {
    shn.open = true, shn.tab = tab, shn.scroll = 0, shn.status[0] = 0;
    shu.focus = 0;
}
// Anahtarin okunur adi: ui:menu -> "Ekran: menu".
static void ShNoteWhere(const char* key, char* out, size_t cap) {
    static const struct {
        const char *prefix, *label;
    } kinds[] = {{"ui:", "Ekran"}, {"uiwin:", "Motor penceresi"}, {"uislot:", "Hazır ekran"}, {"obj:", "Nesne"},
                 {"code:", "Kod"}, {"role:", "Rol"}, {"room:", "Oda"}};
    for (int i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); ++i) {
        size_t n = strlen(kinds[i].prefix);
        if (!strncmp(key, kinds[i].prefix, n)) {
            snprintf(out, cap, "%s: %s", kinds[i].label, key + n);
            return;
        }
    }
    snprintf(out, cap, "%s", key);
}
static int ShNotesCount(int tab) {
    EdNotesLoad();
    int n = 0;
    for (int i = 0; i < ed_tnote_count; ++i)
        n += tab == 1 || (tab == 0 && !strcmp(ed_tnotes[i].key, shn.key)) || (tab == 2 && !strcmp(ed_tnotes[i].author, EdNoteAuthor()));
    return n;
}
static void ShNotesPanel(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    ShDarken(90);
    EdNotesLoad();
    f32 pw = fminf(ShDp(560), w - ShDp(40)), ph = fminf(ShDp(560), h - ShDp(100));
    ShRect box = {w - pw - ShDp(20), ShDp(52), pw, ph};
    if (box.x < ShDp(20)) box.x = (w - pw) * 0.5f;
    ShFillRound((ShRect){box.x, box.y + ShDp(4), box.w, box.h}, 10, 0x080808);
    ShFillRound(box, 9, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(box, 1), 8, t->panel);
    ShFieldSeen(ShId("notes.box", 0), box);
    f32 x = box.x + ShDp(14), y = box.y + ShDp(12), iw = box.w - ShDp(28);
    ShTextIn(SH_FONT_BOLD, (ShRect){x, y, iw - ShDp(40), ShDp(24)}, 15, t->text, "Notlar", SH_ALIGN_LEFT);
    ShRect close = {box.x + box.w - ShDp(40), y, ShDp(26), ShDp(26)};
    ShFieldSeen(ShId("notes.close", 0), close);
    if (ShButtonIcon(ShId("notes.close", 0), close, SHI_CLOSE, NULL, SH_BUTTON_QUIET, false)) {
        shn.open = false;
        return;
    }
    y += ShDp(32);
    // Sekmeler.
    char tabs[3][96];
    snprintf(tabs[0], sizeof(tabs[0]), "Burası (%d)", ShNotesCount(0));
    snprintf(tabs[1], sizeof(tabs[1]), "Tümü (%d)", ShNotesCount(1));
    snprintf(tabs[2], sizeof(tabs[2]), "Benim (%d)", ShNotesCount(2));
    f32 tx = x;
    for (int k = 0; k < 3; ++k) {
        f32 tw = ShTabWidth(tabs[k]);
        ShRect tr = {tx, y, tw, ShDp(28)};
        ShFieldSeen(ShId("notes.tab", k), tr);
        if (ShTab(ShId("notes.tab", k), tr, tabs[k], shn.tab == k)) shn.tab = k, shn.scroll = 0;
        tx += tw + ShDp(4);
    }
    y += ShDp(34);
    char where[128];
    ShNoteWhere(shn.key, where, sizeof(where));
    char line[200];
    snprintf(line, sizeof(line), "Yeni not buraya: %s", shn.label[0] ? shn.label : where);
    ShPvLine((ShRect){x, y, iw, ShDp(18)}, 11, t->dim, line);
    y += ShDp(20);
    // Yazma kutusu + Ekle (Enter da ekler).
    uint64_t input = ShId("notes.input", 0), author_id = ShId("notes.author", 0);
    if (shu.focus != author_id) shu.focus = input;
    ShRect field = {x, y, iw - ShDp(84), ShDp(32)};
    ShTextBox(input, field, shn.draft, sizeof(shn.draft), "Not yaz: ekip görür (Enter ekler)");
    ShRect add = {x + iw - ShDp(78), y, ShDp(78), ShDp(32)};
    ShFieldSeen(ShId("notes.add", 0), add);
    bool adding = ShButton(ShId("notes.add", 0), add, "Ekle", SH_BUTTON_PRIMARY) || (shu.in.enter && shu.focus == input);
    if (adding) {
        if (EdNoteAdd(shn.key[0] ? shn.key : "role:genel", shn.draft)) {
            shn.draft[0] = 0;
            snprintf(shn.status, sizeof(shn.status), "Not eklendi.");
        } else
            snprintf(shn.status, sizeof(shn.status), "%s", EdExplained(ed.error));
        EdNotesLoad();
    }
    y += ShDp(40);
    // Liste: en yeni ustte.
    f32 bottom = box.y + box.h - ShDp(54);
    ShRect list = {x, y, iw, bottom - y};
    if (ShHover(list) && shu.in.wheel) shn.scroll -= shu.in.wheel * ShDp(60), shu.in.wheel = 0;
    if (shn.scroll > shn.content - list.h) shn.scroll = shn.content - list.h;
    if (shn.scroll < 0) shn.scroll = 0;
    f32 ly = list.y - shn.scroll;
    int shown = 0;
    for (int i = ed_tnote_count - 1; i >= 0; --i) {
        const EdTeamNote* n = &ed_tnotes[i];
        bool mine = !strcmp(n->author, EdNoteAuthor());
        if (shn.tab == 0 && strcmp(n->key, shn.key)) continue;
        if (shn.tab == 2 && !mine) continue;
        ++shown;
        int lines = (int)(ShTextWidth(SH_FONT_BODY, n->text, 13) / fmaxf(1, iw - ShDp(16))) + 1;
        if (lines > 6) lines = 6;
        f32 rh = ShDp(24) + (f32)lines * ShDp(18) + ShDp(10);
        ShRect row = {list.x, ly, list.w, rh};
        ly += rh + ShDp(6);
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        ShFillRound(row, 6, t->panel_alt);
        char head[200], at[128];
        ShNoteWhere(n->key, at, sizeof(at));
        if (shn.tab == 0) snprintf(head, sizeof(head), "%s · %s", n->author, n->when);
        else snprintf(head, sizeof(head), "%s · %s · %s", n->author, n->when, at);
        ShPvLine((ShRect){row.x + ShDp(8), row.y + ShDp(4), row.w - ShDp(16) - (mine ? ShDp(50) : 0), ShDp(18)}, 11,
                 mine ? t->accent : t->dim, head);
        if (mine) {
            ShRect del = {row.x + row.w - ShDp(52), row.y + ShDp(3), ShDp(46), ShDp(20)};
            ShFieldSeen(ShId("notes.del", i), del);
            if (ShButton(ShId("notes.del", i), del, "Sil", SH_BUTTON_QUIET)) {
                snprintf(shn.status, sizeof(shn.status), "%s", EdNoteDelete(i) ? "Not silindi." : ed.error);
                return; // liste degisti
            }
        }
        ShTextWrap(SH_FONT_BODY, (ShRect){row.x + ShDp(8), row.y + ShDp(24), row.w - ShDp(16), (f32)lines * ShDp(18)}, 13,
                   t->text, n->text, lines);
    }
    shn.content = ly + shn.scroll - list.y;
    if (!shown)
        ShTextWrap(SH_FONT_BODY, (ShRect){list.x, list.y + ShDp(6), list.w, ShDp(40)}, 13, t->dim,
                   shn.tab == 0 ? "Burada not yok. Yukarıya yaz, Enter'a bas." : "Not yok.", 2);
    // Alt: yazar adi ve durum.
    f32 by = box.y + box.h - ShDp(44);
    ShTextIn(SH_FONT_BODY, (ShRect){x, by, ShDp(70), ShDp(30)}, 12, t->dim, "Adın", SH_ALIGN_LEFT);
    if (!shn.author[0]) strcpy_s(shn.author, sizeof(shn.author), EdNoteAuthor());
    if (ShTextBox(author_id, (ShRect){x + ShDp(70), by, ShDp(170), ShDp(30)}, shn.author, sizeof(shn.author), "adın") && shn.author[0]) {
        EdNoteClean(ed_note_author, sizeof(ed_note_author), shn.author);
        ShSettingsSave();
    }
    if (shn.status[0]) ShPvLine((ShRect){x + ShDp(252), by, iw - ShDp(252), ShDp(30)}, 12, 0xE5C07B, shn.status);
    if (shu.in.escape || (shu.in.pressed && !ShHover(box))) shn.open = false, shu.focus = 0;
}
