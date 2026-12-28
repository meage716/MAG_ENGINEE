// Seviye tuvalinde nesneyi kilitle (secilmez, tasinmaz) ya da yalniz editorde gizle: altindakine ulasmak icin. Oyunu etkilemez;
// oda ve ada gore tutulur, projede .editor/kilit.txt (satir: oda ad bayraklar). Ad degisince kilit kendiliginden kalkar.
enum { ED_HELD_LOCK = 1, ED_HELD_HIDE = 2, ED_HELD_LIMIT = 512 };
static struct {
    struct {
        char room[80], name[64];
        int flags;
    } row[ED_HELD_LIMIT];
    int count;
    wchar_t project[1024];
} ed_held;
static bool EdHeldPath(wchar_t* path, bool create) {
    if (!ed_manifest_path[0]) return false;
    wchar_t folder[1024];
    if (create && MagEditorAssetPath(".editor", folder, 1024)) CreateDirectoryW(folder, NULL);
    return MagEditorAssetPath(".editor/kilit.txt", path, 1024);
}
static void EdHeldLoad(void) {
    if (!wcscmp(ed_held.project, ed_manifest_path)) return;
    ed_held.count = 0;
    wcscpy_s(ed_held.project, 1024, ed_manifest_path);
    wchar_t path[1024];
    static char text[ED_HELD_LIMIT * 160];
    if (!EdHeldPath(path, false) || !EdRead(path, text, sizeof(text))) return;
    for (const char* p = text; *p && ed_held.count < ED_HELD_LIMIT;) {
        char room[80] = "", name[64] = "";
        int flags = 0;
        if (sscanf_s(p, "%79s %63s %d", room, (unsigned)sizeof(room), name, (unsigned)sizeof(name), &flags) == 3 && (flags &= 3) != 0) {
            strcpy_s(ed_held.row[ed_held.count].room, 80, room);
            strcpy_s(ed_held.row[ed_held.count].name, 64, name);
            ed_held.row[ed_held.count++].flags = flags;
        }
        const char* end = strchr(p, '\n');
        if (!end) break;
        p = end + 1;
    }
}
static const char* EdHeldRoom(void) {
    return ed.asset >= 0 && ed.asset < ed.project.count ? ed.project.entries[ed.asset].id : "";
}
static int EdHeld(const char* name) { // acik odadaki nesne/yaratik: ED_HELD_* bayraklari
    EdHeldLoad();
    const char* room = EdHeldRoom();
    for (int i = 0; i < ed_held.count; ++i)
        if (!strcmp(ed_held.row[i].name, name) && !strcmp(ed_held.row[i].room, room)) return ed_held.row[i].flags;
    return 0;
}
static bool EdHeldAny(void) {
    EdHeldLoad();
    const char* room = EdHeldRoom();
    for (int i = 0; i < ed_held.count; ++i)
        if (!strcmp(ed_held.row[i].room, room)) return true;
    return false;
}
static bool EdHeldSave(void) {
    wchar_t path[1024];
    if (!EdHeldPath(path, true)) return false;
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return EdFail("Kilit bilgisi yazılamadı (.editor/kilit.txt).");
    for (int i = 0; i < ed_held.count; ++i) fprintf(f, "%s %s %d\n", ed_held.row[i].room, ed_held.row[i].name, ed_held.row[i].flags);
    fclose(f);
    return true;
}
static bool EdHold(const char* name, int flag, bool on) {
    EdHeldLoad();
    const char* room = EdHeldRoom();
    if (!room[0] || !name[0]) return false;
    int at = 0;
    while (at < ed_held.count && (strcmp(ed_held.row[at].name, name) || strcmp(ed_held.row[at].room, room))) ++at;
    if (at == ed_held.count) {
        if (!on) return true;
        if (at >= ED_HELD_LIMIT) return EdFail("En çok 512 nesne kilitlenir ya da gizlenir.");
        strcpy_s(ed_held.row[at].room, 80, room);
        strcpy_s(ed_held.row[at].name, 64, name);
        ed_held.row[at].flags = 0;
        ++ed_held.count;
    }
    ed_held.row[at].flags = on ? ed_held.row[at].flags | flag : ed_held.row[at].flags & ~flag;
    if (!ed_held.row[at].flags) ed_held.row[at] = ed_held.row[--ed_held.count];
    return EdHeldSave();
}
static bool EdHeldClear(void) { // odadaki butun kilit ve gizlemeler
    EdHeldLoad();
    const char* room = EdHeldRoom();
    for (int i = ed_held.count - 1; i >= 0; --i)
        if (!strcmp(ed_held.row[i].room, room)) ed_held.row[i] = ed_held.row[--ed_held.count];
    return EdHeldSave();
}
