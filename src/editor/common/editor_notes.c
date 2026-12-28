// Append-only editor metadata: excluded from the runtime manifest and snapshots.
#define EX_NOTES 128
typedef struct {
    int sequence, parent, role;
    unsigned long long time;
    char author[64], name[96], asset[64], body[1024];
} ExNote;
static ExNote ex_notes[EX_NOTES];
static int ex_note_count;
static char ex_author[64], ex_notes_source[EX_BYTES];
static bool ExIdentity(void) {
    if (ex_author[0]) return true;
    wchar_t folder[1024], file[1100];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, 1024);
    if (!n || n > 900) return EdFail("LOCALAPPDATA bulunamadı.");
    wcscat_s(folder, 1024, L"\\MAG_ENGINE");
    if (!CreateDirectoryW(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    swprintf_s(file, 1100, L"%ls\\editor-author.id", folder);
    char identity[64];
    if (EdRead(file, identity, sizeof(identity)) && strlen(identity) == 38) {
        strcpy_s(ex_author, 64, identity);
        return true;
    }
    GUID id;
    wchar_t wide[64];
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(&id, wide, 64)) return false;
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, identity, 64, NULL, NULL);
    HANDLE f = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return EdFail("Yazar kimliği okunamadı; yerel kimlik dosyasını kontrol edin.");
    DWORD written = 0;
    bool ok =
        WriteFile(f, identity, (DWORD)strlen(identity), &written, NULL) && written == strlen(identity) && FlushFileBuffers(f);
    CloseHandle(f);
    if (ok) strcpy_s(ex_author, 64, identity);
    return ok;
}
static bool ExNotesParse(const char* text) {
    ex_note_count = 0;
    if (strncmp(text, "MAG_NOTES 1\n", 12)) return EdFail("Not dosyası bozuk; üzerine yazılmadı.");
    const char* p = text + 12;
    while (*p) {
        if (ex_note_count == EX_NOTES) return EdFail("Not kapasitesi 128 kayıt.");
        const char* end = strchr(p, '\n');
        if (!end) return EdFail("Eksik not kaydı.");
        char row[2600], name[192], asset[128], body[2048], extra;
        size_t n = (size_t)(end - p);
        if (n >= sizeof(row)) return false;
        memcpy(row, p, n);
        row[n] = 0;
        ExNote note = {0};
        int count = sscanf_s(row, "%d %d %d %llu %63s %191s %127s %2047s %c", &note.sequence, &note.parent, &note.role,
                             &note.time, note.author, (unsigned)sizeof(note.author), name, (unsigned)sizeof(name), asset,
                             (unsigned)sizeof(asset), body, (unsigned)sizeof(body), &extra, 1u);
        if (count != 8 || note.sequence != ex_note_count + 1 || note.parent < 0 || note.parent >= note.sequence ||
            note.role < 0 || note.role > 5 || !ExUnhex(note.name, sizeof(note.name), name) ||
            !ExUnhex(note.asset, sizeof(note.asset), asset) || !ExUnhex(note.body, sizeof(note.body), body) || !note.name[0] ||
            !note.body[0] || !MagContentId(note.asset))
            return EdFail("Geçersiz not kaydı; dosya korundu.");
        ex_notes[ex_note_count++] = note;
        p = end + 1;
    }
    return true;
}
static bool ExNotesLoad(void) {
    wchar_t path[1024] = {0};
    if (!MagEditorAssetPath(".editor/notes.mag", path, 1024)) return false;
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
        if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND)
            return EdFail("Not dosyasına erişilemiyor.");
        strcpy_s(ex_notes_source, sizeof(ex_notes_source), "MAG_NOTES 1\n");
        ex_note_count = 0;
        return true;
    }
    return EdRead(path, ex_notes_source, sizeof(ex_notes_source)) && ExNotesParse(ex_notes_source);
}
static bool ExNoteAdd(const char* asset, const char* name, const char* body, int parent) {
    if (!ex_author[0] || !name[0] || strlen(name) >= 96 || !body[0] || strlen(body) >= 1024 || !MagContentId(asset))
        return EdFail("Yazar ve not metni gerekli (95 / 1023 UTF-8 bayt).");
    if (!ExNotesLoad()) return false;
    if (ex_note_count == EX_NOTES || parent < 0 || parent > ex_note_count)
        return EdFail("Not kapasitesi veya bağlantısı geçersiz.");
    if (parent && strcmp(ex_notes[parent - 1].asset, asset)) return EdFail("Not farklı bir içeriğe ait.");
    char a[192], b[128], c[2048], row[2600], next[EX_BYTES];
    ExHex(a, sizeof(a), name);
    ExHex(b, sizeof(b), asset);
    ExHex(c, sizeof(c), body);
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER value;
    value.LowPart = now.dwLowDateTime;
    value.HighPart = now.dwHighDateTime;
    snprintf(row, sizeof(row), "%d %d %d %llu %s %s %s %s\n", ex_note_count + 1, parent, ed.role, value.QuadPart, ex_author, a, b,
             c);
    if (strlen(ex_notes_source) + strlen(row) >= EX_BYTES) return EdFail("Not arşivi 32 KiB sınırında; kayıt yapılmadı.");
    strcpy_s(next, sizeof(next), ex_notes_source);
    strcat_s(next, sizeof(next), row);
    wchar_t folder[1024] = {0}, path[1024] = {0};
    MagEditorAssetPath(".editor", folder, 1024);
    if (!CreateDirectoryW(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return EdFail("Not klasörü oluşturulamadı.");
    MagEditorAssetPath(".editor/notes.mag", path, 1024);
    bool exists = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    if (!ExAtomic(".editor/notes.mag", exists ? ex_notes_source : NULL, next)) return false;
    return ExNotesLoad();
}
