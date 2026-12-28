#include <shellapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#endif
// Nesne-kod baglantilari. Baglantilar oda verisinde durur (on / door ... use / area ... enter exit / mini ... done).
// Olay tanimlari kaynaktan taranir: C'de EVENT(Ad) ve ROOM(AD), .magc'de event Ad() ve room AD.
// Bulunamayan tanim icin tahminle satir acilmaz; baglanti "kopuk" gosterilir.
typedef struct {
    char name[64];
    wchar_t path[512];
    int line;
} EdEvent;
typedef struct {
    int row;
    char target[64], kind[16], function[64];
    bool editable;
} EdLink; // row: extras satiri
enum { ED_EVENT_LIMIT = 1024 };
static EdEvent ed_events[ED_EVENT_LIMIT];
static int ed_event_count;
static EdLink ed_links[ED_LINK_LIMIT];
static int ed_link_count;
static bool EdIdentifier(const char* s) {
    if (!s[0] || strlen(s) > 63 || !((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z') || s[0] == '_')) return false;
    for (; *s; ++s)
        if (!((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '_')) return false;
    return true;
}
static void EdAddEvent(const char* name, const wchar_t* path, int line) {
    if (ed_event_count == ED_EVENT_LIMIT || !EdIdentifier(name)) return;
    for (int i = 0; i < ed_event_count; ++i)
        if (!strcmp(ed_events[i].name, name)) return;
    EdEvent* e = &ed_events[ed_event_count++];
    strcpy_s(e->name, 64, name);
    wcscpy_s(e->path, 512, path);
    e->line = line;
}
// Bir kaynak metninde olay tanimlarini bulur. script: .magc sozdizimi.
static void EdScanText(const char* text, const wchar_t* path, bool script) {
    int line = 1;
    const char* p = text;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        const char* q = p;
        while (q < end && (*q == ' ' || *q == '\t')) ++q;
        char name[72] = {0};
        const char* start = NULL;
        const char* prefix = "";
        if (!script && !strncmp(q, "EVENT(", 6))
            start = q + 6;
        else if (!script && !strncmp(q, "ROOM(", 5)) {
            start = q + 5;
            prefix = "ROOM_";
        } else if (script && !strncmp(q, "event ", 6))
            start = q + 6;
        else if (script && !strncmp(q, "room ", 5)) {
            start = q + 5;
            prefix = "ROOM_";
        }
        if (start) {
            while (start < end && *start == ' ') ++start;
            size_t n = 0;
            char id[64];
            while (start + n < end && n < 63 &&
                   ((start[n] >= 'A' && start[n] <= 'Z') || (start[n] >= 'a' && start[n] <= 'z') ||
                    (start[n] >= '0' && start[n] <= '9') || start[n] == '_')) {
                id[n] = start[n];
                ++n;
            }
            id[n] = 0;
            if (n) {
                sprintf_s(name, sizeof(name), "%s%s", prefix, id);
                EdAddEvent(name, path, line);
            }
        }
        p = *end ? end + 1 : end;
        ++line;
    }
}
// Betiklerin include ettigi, listede olmayan dosyalar (degisiklikte yeniden okunur).
static char ed_extra_scripts[32][260];
static int EdExtraScripts(void) {
    static unsigned at = ~0u;
    static int count;
    static wchar_t root[1024];
    if (at != ed_revision || wcscmp(root, mag_editor_root)) {
        at = ed_revision;
        wcscpy_s(root, 1024, mag_editor_root);
        count = mag_editor_root[0] ? MagScriptExtras(&ed.project, ed_extra_scripts, 32) : 0;
    }
    return count;
}
static void EdScanEvents(void) {
    ed_event_count = 0;
    if (!mag_editor_root[0]) return;
    char* text = malloc(262144);
    if (!text) return;
    // C kaynaklari: proje kokunun yanindaki src/game (data/ klasorunun bir ustu).
    wchar_t pattern[1100], dir[1100];
    swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
    swprintf_s(pattern, 1100, L"%ls\\*.c", dir);
    WIN32_FIND_DATAW found;
    HANDLE find = FindFirstFileW(pattern, &found);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            wchar_t path[512], full[512];
            if (swprintf_s(path, 512, L"%ls\\%ls", dir, found.cFileName) < 0) continue;
            if (!GetFullPathNameW(path, 512, full, NULL)) continue;
            if (EdRead(full, text, 262144)) EdScanText(text, full, false);
        } while (FindNextFileW(find, &found));
        FindClose(find);
    }
    int extra = EdExtraScripts();
    for (int i = 0; i < ed.project.count + extra; ++i)
        if (i >= ed.project.count || ed.project.entries[i].type == MAG_CONTENT_SCRIPT) {
            wchar_t path[1024];
            if (MagEditorAssetPath(i < ed.project.count ? ed.project.entries[i].file : ed_extra_scripts[i - ed.project.count], path, 1024) &&
                EdRead(path, text, 262144)) {
                wchar_t full[512];
                if (GetFullPathNameW(path, 512, full, NULL)) EdScanText(text, full, true);
            }
        }
    free(text);
}
static int EdEventIndex(const char* name) {
    for (int i = 0; i < ed_event_count; ++i)
        if (!strcmp(ed_events[i].name, name)) return i;
    return -1;
}
// Oda kayitlarindaki baglantilari satir satir cikarir.
static int EdParseLinks(const char* extras, EdLink* out, int capacity) {
    int count = 0, row = 0;
    const char* p = extras;
    while (*p && count < capacity) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512];
        size_t len = (size_t)(end - p);
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            char* w[12];
            int n = 0;
            char* context = NULL;
            for (char* t = strtok_s(line, " \t\r", &context); t && n < 12; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
            if (n == 4 && !strcmp(w[0], "on")) {
                EdLink* l = &out[count++];
                *l = (EdLink){row, "", "", "", true};
                strcpy_s(l->target, 64, w[1]);
                strcpy_s(l->kind, 16, w[2]);
                strcpy_s(l->function, 64, w[3]);
            } else if (n >= 6 && !strcmp(w[0], "door")) {
                for (int k = 4; k + 1 < n; k += 2)
                    if (!strcmp(w[k], "use")) {
                        EdLink* l = &out[count++];
                        *l = (EdLink){row, "", "use", "", false};
                        sprintf_s(l->target, 64, "door %.12s %.12s", w[1], w[2]);
                        strcpy_s(l->function, 64, w[k + 1]);
                        break;
                    }
            } else if (n >= 8 && !strcmp(w[0], "area")) {
                for (int k = 6; k + 1 < n && count < capacity; k += 2) {
                    EdLink* l = &out[count++];
                    *l = (EdLink){row, "", "", "", false};
                    strcpy_s(l->target, 64, w[1]);
                    strcpy_s(l->kind, 16, w[k]);
                    strcpy_s(l->function, 64, w[k + 1]);
                }
            } else if (n == 5 && !strcmp(w[0], "mini") && !strcmp(w[3], "done")) {
                EdLink* l = &out[count++];
                *l = (EdLink){row, "", "done", "", false};
                strcpy_s(l->target, 64, w[1]);
                strcpy_s(l->function, 64, w[4]);
            }
        }
        p = *end ? end + 1 : end;
        ++row;
    }
    return count;
}
static void EdLinksRefresh(void) {
    ed_link_count = ed.loaded ? EdParseLinks(ed.extras, ed_links, ED_LINK_LIMIT) : 0;
}
static bool EdLinkBroken(const EdLink* l) {
    return EdEventIndex(l->function) < 0;
}
static int EdBrokenLinks(void) {
    int n = 0;
    for (int i = 0; i < ed_link_count; ++i) n += EdLinkBroken(&ed_links[i]);
    return n;
}
// Nesne paneli: on <nesne> <olay> <Fonksiyon>. Bos fonksiyon baglantiyi kaldirir.
static bool EdSetLink(const char* object, const char* kind, const char* function) {
    if (!ed.loaded || ed.playing) return EdFail("Önce bir oda aç ve önizlemeyi durdur.");
    bool known = false;
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, object)) known = true;
    for (const char* p = ed.extras; *p && !known;) {
        char a[8], b[64];
        if (sscanf_s(p, "%7s %63s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b)) == 2 && !strcmp(a, "spawn") &&
            !strcmp(b, object))
            known = true;
        const char* end = strchr(p, '\n');
        p = end ? end + 1 : p + strlen(p);
    } // sablondan yerlestirilen (21.5)
    if (!known) return EdFail("Bu odadan bir nesne seç.");
    if (MagEventKindByName(kind) < 0) return EdFail("Olay: use, enter, exit, arrive, hurt, death ya da done.");
    if (function[0] && !EdIdentifier(function)) return EdFail("Olay adı: harf, rakam ve _.");
    char next[ED_EXTRAS_BYTES];
    size_t at = 0;
    next[0] = 0;
    bool placed = false;
    const char* p = ed.extras;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[512];
        size_t len = (size_t)(end - p);
        if (len >= sizeof(line)) return EdFail("Oda kaydı çok uzun.");
        memcpy(line, p, len);
        line[len] = 0;
        char a[16], b[64], c[16], d[64];
        bool same = sscanf_s(line, "%15s %63s %15s %63s", a, (unsigned)sizeof(a), b, (unsigned)sizeof(b), c, (unsigned)sizeof(c),
                             d, (unsigned)sizeof(d)) == 4 &&
                    !strcmp(a, "on") && !strcmp(b, object) && !strcmp(c, kind);
        if (same) {
            if (function[0] && !placed) {
                int k = sprintf_s(line, sizeof(line), "on %s %s %s", object, kind, function);
                if (k < 0) return false;
                len = (size_t)k;
                placed = true;
            } else
                len = 0;
        }
        if (len) {
            if (at + len + 2 >= sizeof(next)) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
            memcpy(next + at, line, len);
            at += len;
            next[at++] = '\n';
            next[at] = 0;
        }
        p = *end ? end + 1 : end;
    }
    if (function[0] && !placed) {
        int k = sprintf_s(next + at, sizeof(next) - at, "on %s %s %s\n", object, kind, function);
        if (k < 0) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
    }
    if (!EdCommitExtras(next)) return false;
    EdLinksRefresh();
    return true;
}
// Bir oda metninde baglanti konumundaki fonksiyon adini degistirir; degisen sayisini dondurur.
static int EdRenameInText(const char* text, const char* from, const char* to, char* out, size_t cap) {
    int changed = 0;
    size_t at = 0;
    out[0] = 0;
    const char* p = text;
    while (*p) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        size_t len = (size_t)(end - p);
        char line[512];
        if (len >= sizeof(line)) return -1;
        memcpy(line, p, len);
        line[len] = 0;
        char copy[512];
        strcpy_s(copy, sizeof(copy), line);
        char* hash = strchr(copy, '#');
        if (hash) *hash = 0;
        char* w[12];
        int n = 0;
        char* context = NULL;
        for (char* t = strtok_s(copy, " \t\r", &context); t && n < 12; t = strtok_s(NULL, " \t\r", &context)) w[n++] = t;
        bool hit[12] = {0};
        int hits = 0;
        if (n == 4 && !strcmp(w[0], "on") && !strcmp(w[3], from)) hit[3] = true;
        if (n >= 6 && !strcmp(w[0], "door"))
            for (int k = 4; k + 1 < n; k += 2)
                if (!strcmp(w[k], "use") && !strcmp(w[k + 1], from)) hit[k + 1] = true;
        if (n >= 8 && !strcmp(w[0], "area"))
            for (int k = 7; k < n; k += 2)
                if (!strcmp(w[k], from)) hit[k] = true;
        if (n == 5 && !strcmp(w[0], "mini") && !strcmp(w[3], "done") && !strcmp(w[4], from)) hit[4] = true;
        for (int k = 0; k < n; ++k) hits += hit[k];
        if (hits) {
            char rebuilt[512];
            size_t r = 0;
            rebuilt[0] = 0;
            for (int k = 0; k < n; ++k) {
                int m = sprintf_s(rebuilt + r, sizeof(rebuilt) - r, "%s%s", k ? " " : "", hit[k] ? to : w[k]);
                if (m < 0) return -1;
                r += (size_t)m;
            }
            const char* comment = strchr(line, '#');
            if (comment) {
                int m = sprintf_s(rebuilt + r, sizeof(rebuilt) - r, " %s", comment);
                if (m < 0) return -1;
                r += (size_t)m;
            }
            strcpy_s(line, sizeof(line), rebuilt);
            len = r;
            changed += hits;
        }
        bool newline = *end == '\n';
        if (at + len + 2 >= cap) return -1;
        memcpy(out + at, line, len);
        at += len;
        if (newline) out[at++] = '\n';
        out[at] = 0;
        p = newline ? end + 1 : end;
    }
    return changed;
}
// Gecici dosyayi hedefin yerine koyar. Hedefi baska bir surec (tarayici, dizinleyici) kisa sure acik tutabilir:
// paylasim hatasinda birkac kez yeniden dener.
static bool EdReplaceFile(const wchar_t* temp, const wchar_t* path) {
    for (int retry = 0;; ++retry) {
        if (MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        DWORD why = GetLastError();
        if (retry == 40 || (why != ERROR_ACCESS_DENIED && why != ERROR_SHARING_VIOLATION && why != ERROR_LOCK_VIOLATION))
            return false;
        Sleep(5);
    }
}
static bool EdWriteText(const wchar_t* path, const char* text) {
    EdJournalTouch(path);
    wchar_t temp[1080];
    if (swprintf_s(temp, 1080, L"%ls.editor-%lu.tmp", path, GetCurrentProcessId()) < 0) return false;
    HANDLE file = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0, bytes = (DWORD)strlen(text);
    bool ok = WriteFile(file, text, bytes, &wrote, NULL) && wrote == bytes && FlushFileBuffers(file);
    CloseHandle(file);
    if (ok) ok = EdReplaceFile(temp, path);
    if (!ok) DeleteFileW(temp);
    return ok;
}
// Oyunu degistirmeyen dosya (test kurallari, gerileme tohumlari): geri al'a girer ama onizleme bastan baslamaz (preview.c).
static unsigned ed_quiet_from, ed_quiet_to;
static bool EdWriteQuiet(const wchar_t* path, const char* text) {
    const unsigned before = ed_quiet_to == ed_revision ? ed_quiet_from : ed_revision;
    if (!EdWriteText(path, text)) return false;
    ed_quiet_from = before, ed_quiet_to = ed_revision;
    return true;
}
// Kodda olay yeniden adlandirildiginda: butun odalardaki baglantilari yeni ada tasir.
static int EdRenameLinks(const char* from, const char* to) {
    if (ed.playing || EdDirty()) {
        EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
        return -1;
    }
    if (!EdIdentifier(from) || !EdIdentifier(to)) {
        EdFail("Olay adı: harf, rakam ve _.");
        return -1;
    }
    char* text = malloc(ED_TEXT_BYTES);
    char* out = malloc(ED_TEXT_BYTES);
    if (!text || !out) {
        free(text);
        free(out);
        EdFail("Bellek yetmedi.");
        return -1;
    }
    int total = 0;
    for (int i = 0; i < ed.project.count && total >= 0; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
            wchar_t path[1024];
            if (!MagEditorAssetPath(ed.project.entries[i].file, path, 1024) || !EdRead(path, text, ED_TEXT_BYTES)) continue;
            int n = EdRenameInText(text, from, to, out, ED_TEXT_BYTES);
            if (n < 0) {
                EdFail("Oda dosyası yeniden yazılamayacak kadar büyük.");
                total = -1;
                break;
            }
            if (n) {
                if (!EdWriteText(path, out)) {
                    EdFail("Oda dosyası yazılamadı.");
                    total = -1;
                    break;
                }
                total += n;
            }
        }
    free(text);
    free(out);
    if (total > 0 && ed.loaded) {
        int asset = ed.asset, selected = ed.selected;
        MagDataSession(false);
        if (EdOpenRoom(asset)) ed.selected = selected < ed.doc.count ? selected : -1;
        EdLinksRefresh();
    }
    return total;
}
// Koddan nesneye: bu olayi kullanan oda/nesne listesi. Satirlar out icine "\n" ile yazilir.
static int EdEventUses(const char* function, char* out, size_t cap) {
    int count = 0;
    size_t at = 0;
    out[0] = 0;
    char* text = malloc(ED_TEXT_BYTES);
    char* extras = malloc(ED_EXTRAS_BYTES);
    EdLink* links = malloc(sizeof(EdLink) * ED_LINK_LIMIT);
    if (text && extras && links)
        for (int i = 0; i < ed.project.count; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
                const char* source = NULL;
                if (ed.loaded && i == ed.asset)
                    source = ed.extras;
                else if (EdRoomRead(i, text, ED_TEXT_BYTES) &&
                         EdExtractExtras(text, extras, ED_EXTRAS_BYTES))
                    source = extras;
                if (!source) continue;
                int n = EdParseLinks(source, links, ED_LINK_LIMIT);
                for (int k = 0; k < n; ++k)
                    if (!strcmp(links[k].function, function)) {
                        int m =
                            snprintf(out + at, cap - at, "%s: %s %s\n", ed.project.entries[i].id, links[k].target, links[k].kind);
                        if (m < 0 || (size_t)m >= cap - at) break;
                        at += (size_t)m;
                        ++count;
                    }
            }
    free(text);
    free(extras);
    free(links);
    return count;
}
// Kaynak dosyayi satirinda acar. Tercih (25.8+, kabuk ayari code_editor): Visual Studio (devenv /Edit, satira git),
// VS Code (-g dosya:satir) ya da Not Defteri; tercih edilen yoksa siradaki. Testler dis editoru acmaz: son acilacak yer
// ve uygulama kaydedilir.
enum { ED_CODE_VS, ED_CODE_VSCODE, ED_CODE_NOTEPAD, ED_CODE_EDITORS };
static const char* ed_code_editor_names[ED_CODE_EDITORS] = {"Visual Studio", "VS Code", "Not Defteri"};
static int ed_code_editor = ED_CODE_VS;
static bool ed_open_dry;
static wchar_t ed_open_last[512];
static int ed_open_last_line, ed_open_last_app;
// Visual Studio'nun devenv.exe yolu (vswhere -latest; bir kez sorulur).
static bool EdVisualStudio(wchar_t* out, size_t cap) {
    static wchar_t found[1024];
    static int state; // 0 sorulmadi, 1 var, 2 yok
    if (!state) {
        state = 2;
        wchar_t vswhere[1024], command[1200];
        DWORD n = GetEnvironmentVariableW(L"ProgramFiles(x86)", vswhere, 900);
        if (n && n < 900) {
            wcscat_s(vswhere, 1024, L"\\Microsoft Visual Studio\\Installer\\vswhere.exe");
            swprintf_s(command, 1200, L"\"%ls\" -latest -property productPath", vswhere);
            SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
            HANDLE read = NULL, write = NULL;
            if (GetFileAttributesW(vswhere) != INVALID_FILE_ATTRIBUTES && CreatePipe(&read, &write, &sa, 0)) {
                SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
                STARTUPINFOW si = {0};
                si.cb = sizeof(si), si.dwFlags = STARTF_USESTDHANDLES, si.hStdOutput = write, si.hStdError = write;
                PROCESS_INFORMATION pi = {0};
                if (CreateProcessW(NULL, command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
                    CloseHandle(write), write = NULL;
                    char text[2048] = "";
                    DWORD got = 0, total = 0;
                    while (total + 1 < sizeof(text) && ReadFile(read, text + total, (DWORD)sizeof(text) - 1 - total, &got, NULL) && got) total += got;
                    text[total] = 0;
                    WaitForSingleObject(pi.hProcess, 5000);
                    CloseHandle(pi.hProcess), CloseHandle(pi.hThread);
                    char* end = strpbrk(text, "\r\n");
                    if (end) *end = 0;
                    if (text[0] && MultiByteToWideChar(CP_ACP, 0, text, -1, found, 1024) && GetFileAttributesW(found) != INVALID_FILE_ATTRIBUTES) state = 1;
                }
                if (write) CloseHandle(write);
                CloseHandle(read);
            }
        }
    }
    if (state == 1 && out) wcscpy_s(out, cap, found);
    return state == 1;
}
static bool EdOpenLocation(const wchar_t* path, int line) {
    if (line < 1) line = 1;
    if (ed_open_dry) {
        wcscpy_s(ed_open_last, 512, path);
        ed_open_last_line = line;
        ed_open_last_app = ed_code_editor;
        return true;
    }
    wchar_t args[1400];
    wchar_t devenv[1024];
    if (ed_code_editor == ED_CODE_VS && EdVisualStudio(devenv, 1024)) {
        swprintf_s(args, 1400, L"/Edit \"%ls\" /Command \"Edit.GoTo %d\"", path, line);
        if ((INT_PTR)ShellExecuteW(NULL, L"open", devenv, args, NULL, SW_SHOWNORMAL) > 32) return true;
    }
    swprintf_s(args, 1400, L"-g \"%ls:%d\"", path, line);
    if (ed_code_editor != ED_CODE_NOTEPAD && (INT_PTR)ShellExecuteW(NULL, L"open", L"code", args, NULL, SW_SHOWNORMAL) > 32) return true;
    return (INT_PTR)ShellExecuteW(NULL, L"open", L"notepad.exe", path, NULL, SW_SHOWNORMAL) > 32 ||
           EdFail("Kaynak dosya için bir editör açılamadı.");
}
// Koda git: olayin tanim satiri. Bulunamayan tanim icin dosya acilmaz.
static bool EdOpenEvent(const char* function) {
    EdScanEvents();
    int e = EdEventIndex(function);
    if (e < 0) {
        char text[160];
        sprintf_s(text, sizeof(text), "%.48s kodda bulunamadı (src/game ya da .magc): EVENT(%.36s) olarak yaz.", function, function);
        return EdFail(text);
    }
    return EdOpenLocation(ed_events[e].path, ed_events[e].line);
}
// Koda git (25.4d): olay tanimi varsa acilir; yoksa oyunun koduna bos tanim eklenir (.magc giriste 'event Ad() {}',
// C giriste 'EVENT(Ad) {}', dosyanin satir sonuyla) ve o satir acilir. Ekleme tek Geri al adimidir.
static bool EdGoToEvent(const char* name) {
    if (!EdIdentifier(name)) return EdFail("Olay adı: harf, rakam ve _ (rakamla başlamaz).");
    EdScanEvents();
    if (EdEventIndex(name) < 0) {
        int script = EdFindAsset("@script.main");
        wchar_t path[1024];
        bool magc = script >= 0 && MagEditorAssetPath(ed.project.entries[script].file, path, 1024);
        if (!magc) swprintf_s(path, 1024, L"%ls\\..\\src\\game\\main_game.c", mag_editor_root);
        static char text[262144];
        if (!EdRead(path, text, sizeof(text) - 256)) return EdFail("Oyun kodu bulunamadı (main.magc ya da src/game/main_game.c).");
        const char* nl = strstr(text, "\r\n") ? "\r\n" : "\n";
        size_t n = strlen(text);
        char stub[200];
        sprintf_s(stub, sizeof(stub), magc ? "%s%sevent %s() {%s}%s" : "%s%sEVENT(%s) {%s}%s", n && text[n - 1] != '\n' ? nl : "", nl,
                  name, nl, nl);
        strcat_s(text, sizeof(text), stub);
        if (!EdWriteText(path, text)) return EdFail("Oyun koduna yazılamadı.");
        EdScanEvents();
        ed.links_stale = true;
    }
    return EdOpenEvent(name);
}
