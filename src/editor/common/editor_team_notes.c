// Ekip notlari (27.5g): her pencereye (UI ekrani, motor penceresi, oyundaki nesne ...) baskalari icin not. Notlar proje
// klasorunde data/notes.mag dosyasindadir (git ile ekibe gider); her satir bir not:
//   anahtar|YYYY-MM-DD HH:MM|yazar|metin
// Anahtar notun yeri (ui:menu, uiwin:talk, obj:office:masa ...). Yazar kabuk ayarindaki ad (yoksa Windows kullanici adi).
// Ekleme ve silme ortak geri al'a girer (EdWriteText). Yalniz kendi notunu silebilirsin.
#define ED_NOTES 512
typedef struct {
    char key[64], when[20], author[48], text[400];
} EdTeamNote;
static EdTeamNote ed_tnotes[ED_NOTES];
static int ed_tnote_count;
static unsigned ed_tnotes_rev = 0xFFFFFFFFu;
static char ed_note_author[48]; // kabuk ayari "author" (shell.c)
static const char* EdNoteAuthor(void) {
    if (!ed_note_author[0]) {
        char name[48] = "";
        DWORD n = GetEnvironmentVariableA("USERNAME", name, sizeof(name));
        strcpy_s(ed_note_author, sizeof(ed_note_author), n && n < sizeof(name) ? name : "isimsiz");
    }
    return ed_note_author;
}
static bool EdNotesPath(wchar_t* path) { return MagEditorAssetPath("notes.mag", path, 1024); }
// Yazilacak alan: | ve satir sonu yerine bosluk.
static void EdNoteClean(char* out, size_t cap, const char* s) {
    size_t i = 0;
    for (; *s && i + 1 < cap; ++s) out[i++] = (*s == '|' || *s == '\n' || *s == '\r' || *s == '\t') ? ' ' : *s;
    out[i] = 0;
}
static void EdNotesLoad(void) {
    if (ed_tnotes_rev == ed_revision) return;
    ed_tnotes_rev = ed_revision;
    ed_tnote_count = 0;
    static char text[256 * 1024];
    wchar_t path[1024];
    if (!EdNotesPath(path) || !EdRead(path, text, sizeof(text))) return;
    for (char* p = text; *p && ed_tnote_count < ED_NOTES;) {
        char* end = strchr(p, '\n');
        if (end) *end = 0;
        size_t n = strlen(p);
        if (n && p[n - 1] == '\r') p[--n] = 0;
        char* f[4] = {p, NULL, NULL, NULL};
        int k = 1;
        for (char* c = p; *c && k < 4; ++c)
            if (*c == '|') *c = 0, f[k++] = c + 1;
        if (p[0] != '#' && k == 4 && f[0][0] && f[3][0]) {
            EdTeamNote* note = &ed_tnotes[ed_tnote_count++];
            strncpy_s(note->key, sizeof(note->key), f[0], _TRUNCATE);
            strncpy_s(note->when, sizeof(note->when), f[1], _TRUNCATE);
            strncpy_s(note->author, sizeof(note->author), f[2], _TRUNCATE);
            strncpy_s(note->text, sizeof(note->text), f[3], _TRUNCATE);
        }
        if (!end) break;
        p = end + 1;
    }
}
static bool EdNotesWrite(void) {
    static char out[256 * 1024];
    size_t at = 0;
    out[0] = 0;
    int w = snprintf(out, sizeof(out), "# MAG ekip notlari: anahtar|tarih|yazar|metin\n");
    at = w > 0 ? (size_t)w : 0;
    for (int i = 0; i < ed_tnote_count; ++i) {
        const EdTeamNote* n = &ed_tnotes[i];
        w = snprintf(out + at, sizeof(out) - at, "%s|%s|%s|%s\n", n->key, n->when, n->author, n->text);
        if (w < 0 || (size_t)w >= sizeof(out) - at) return EdFail("Not dosyası dolu.");
        at += (size_t)w;
    }
    wchar_t path[1024];
    if (!EdNotesPath(path)) return EdFail("Proje açık değil.");
    return EdWriteText(path, out);
}
static bool EdNoteAdd(const char* key, const char* text) {
    EdNotesLoad();
    char body[400];
    EdNoteClean(body, sizeof(body), text);
    char* s = body;
    while (*s == ' ') ++s;
    if (!s[0]) return EdFail("Not boş.");
    if (ed_tnote_count >= ED_NOTES) return EdFail("Not sınırı (512) doldu; eski notları sil.");
    EdTeamNote* n = &ed_tnotes[ed_tnote_count++];
    EdNoteClean(n->key, sizeof(n->key), key);
    EdNoteClean(n->author, sizeof(n->author), EdNoteAuthor());
    strcpy_s(n->text, sizeof(n->text), s);
    SYSTEMTIME t;
    GetLocalTime(&t);
    snprintf(n->when, sizeof(n->when), "%04d-%02d-%02d %02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
    bool ok = EdNotesWrite();
    if (!ok) --ed_tnote_count;
    ed_tnotes_rev = 0xFFFFFFFFu;
    return ok;
}
static bool EdNoteDelete(int index) {
    EdNotesLoad();
    if (index < 0 || index >= ed_tnote_count) return EdFail("Not bulunamadı.");
    if (strcmp(ed_tnotes[index].author, EdNoteAuthor())) return EdFail("Yalnız kendi notunu silebilirsin.");
    memmove(&ed_tnotes[index], &ed_tnotes[index + 1], (size_t)(ed_tnote_count - index - 1) * sizeof(ed_tnotes[0]));
    --ed_tnote_count;
    bool ok = EdNotesWrite();
    ed_tnotes_rev = 0xFFFFFFFFu;
    return ok;
}
static int EdNotesCount(const char* key) {
    EdNotesLoad();
    int n = 0;
    for (int i = 0; i < ed_tnote_count; ++i) n += !strcmp(ed_tnotes[i].key, key);
    return n;
}
