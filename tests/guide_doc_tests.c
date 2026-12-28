// Kullanim kilavuzu (docs/kullanici/KILAVUZ.md) eskimesin: kalin yazilan her dugme ve bolum adi editorun kaynaginda
// geciyor mu, resimler ve ic baglantilar yerinde mi, kod ornekleri derleniyor mu. Adim adim oyunun kendisi guide_tests'te.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static wchar_t repo[1024];
static bool FindRepo(void) { // calisma klasorunden yukari dogru
    if (!GetCurrentDirectoryW(1024, repo)) return false;
    for (int up = 0; up < 8; ++up) {
        wchar_t probe[1200];
        swprintf_s(probe, 1200, L"%ls\\api\\catalog.inc", repo);
        if (GetFileAttributesW(probe) != INVALID_FILE_ATTRIBUTES) return true;
        wchar_t* slash = wcsrchr(repo, L'\\');
        if (!slash) return false;
        *slash = 0;
    }
    return false;
}
static char* source; // editorun butun yazilari, sade harflerle
static size_t source_used;
enum { SOURCE_BYTES = 16 << 20 };
static void ReadSources(const wchar_t* folder) {
    wchar_t mask[1200];
    WIN32_FIND_DATAW d;
    swprintf_s(mask, 1200, L"%ls\\*", folder);
    HANDLE h = FindFirstFileW(mask, &d);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t path[1200];
        if (d.cFileName[0] == L'.') continue;
        swprintf_s(path, 1200, L"%ls\\%ls", folder, d.cFileName);
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { ReadSources(path); continue; }
        const wchar_t* dot = wcsrchr(d.cFileName, L'.');
        if (!dot || (wcscmp(dot, L".c") && wcscmp(dot, L".inc"))) continue;
        char* text = EdReadAll(path);
        if (!text) continue;
        const size_t n = strlen(text);
        if (source_used + n + 2 < SOURCE_BYTES) {
            ShFold(text, source + source_used, SOURCE_BYTES - source_used);
            source_used += strlen(source + source_used);
            source[source_used++] = '\n', source[source_used] = 0;
        }
        free(text);
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
// Kalin yazilmis ama dugme adi olmayanlar.
static bool Plain(const char* s) {
    static const char* const words[] = {"C++ ile masaüstü geliştirme", "Bayrak (olay)", "Değer (sayı)", "Sinematik (ara sahne)", "`examples/kilavuz`", "W A S D", "ayak izidir",
                                        "Hazırlığı", "+ kullanılınca olayı ekle", "iç adını değiştirme", "+ / −", "← →", "↑ ↓", "Tekerlek"};
    for (int i = 0; i < (int)(sizeof(words) / sizeof(words[0])); ++i)
        if (!strcmp(s, words[i])) return true;
    return false;
}
static int missing;
static void Label(const char* at, size_t n, int line) { // "Test → Hedef", "Ekran aç: Son": parca parca aranir
    char text[200], fold[200];
    if (n >= sizeof(text)) return;
    memcpy(text, at, n), text[n] = 0;
    if (!n || text[n - 1] == '.' || text[n - 1] == ':' || Plain(text)) return; // cumle ya da satir basi
    for (char* p = text; p && *p;) {
        char* arrow = strstr(p, " → ");
        char* colon = strstr(p, ": ");
        char* dot = strstr(p, " · ");
        char* cut = arrow;
        if (colon && (!cut || colon < cut)) cut = colon;
        if (dot && (!cut || dot < cut)) cut = dot;
        char* next = cut ? strchr(cut + 1, ' ') : NULL;
        if (cut) *cut = 0;
        while (*p == '+' || *p == ' ') ++p;
        const size_t len = strlen(p);
        if (len > 3 && !strcmp(p + len - 3, "…")) p[len - 3] = 0;
        ShFold(p, fold, sizeof(fold));
        // Ornek oyunun adlari (Nermin, Son, Acilis ...) aranmaz: yalniz ilk parca zorunlu
        if (fold[0] && !strstr(source, fold) && p == (text + strspn(text, "+ "))) {
            fprintf(stderr, "KILAVUZ.md:%d: editorde yok: \"%s\"\n", line, p);
            ++missing;
        }
        p = next ? next + 1 : NULL;
    }
}
// Baglantilar ve resimler: dosya yerinde mi, "#baslik" o dosyada var mi. dir: belgenin klasoru ("docs\\kullanici").
static int images, links;
static bool Links(const char* name, const wchar_t* dir, const char* guide) {
    wchar_t path[1300];
    int line = 1;
    bool code = false;
    for (const char* p = guide; *p; ++p) {
        if (*p == '\n') ++line;
        if (!strncmp(p, "```", 3)) code = !code, p += 2;
        if (code || p[0] != ']' || p[1] != '(') continue;
        char target[200] = "";
        const char* end = strchr(p, ')');
        if (!end || end - p - 2 >= 199) return fprintf(stderr, "%s:%d: baglanti kapanmamis\n", name, line), false;
        memcpy(target, p + 2, (size_t)(end - p - 2)), target[end - p - 2] = 0;
        ++links;
        p = end;
        if (strstr(target, "://")) continue;
        char* mark = strchr(target, '#');
        const char* text = guide;
        char* other = NULL;
        if (mark != target) {
            char file[200];
            strcpy_s(file, sizeof(file), target);
            if (strchr(file, '#')) *strchr(file, '#') = 0;
            wchar_t wide[200];
            MultiByteToWideChar(CP_UTF8, 0, file, -1, wide, 200);
            swprintf_s(path, 1300, L"%ls\\%ls\\%ls", repo, dir, wide);
            images += strstr(file, ".png") != NULL;
            if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
                fprintf(stderr, "%s:%d: dosya yok: %s\n", name, line, file), ++missing;
                continue;
            }
            if (mark) text = other = EdReadAll(path);
        }
        bool found = !mark;
        for (const char* q = text; mark && q && !found; q = strstr(q + 1, "\n#")) {
            const char* h = *q == '\n' ? q + 1 : q;
            if (*h != '#') continue;
            while (*h == '#') ++h;
            while (*h == ' ') ++h;
            char slug[200];
            int n = 0;
            for (; *h && *h != '\r' && *h != '\n' && n < 190; ++h) {
                const unsigned char c = (unsigned char)h[0], d = (unsigned char)h[1];
                if (c == ' ') slug[n++] = '-';
                else if (c == 0xC4 && d == 0xB0) slug[n++] = 'i', ++h; // buyuk I noktali
                else if (c == 0xC3 && d >= 0x80 && d <= 0x9E) slug[n++] = h[0], slug[n++] = (char)(h[1] + 32), ++h;
                else if (c == 0xC5 && d == 0x9E) slug[n++] = h[0], slug[n++] = '\x9F', ++h;
                else if (c >= 128) slug[n++] = h[0];
                else if (isalnum(c) || c == '-' || c == '_') slug[n++] = (char)tolower(c);
            }
            slug[n] = 0;
            found = !strcmp(slug, mark + 1);
        }
        if (!found) fprintf(stderr, "%s:%d: baslik yok: %s\n", name, line, target), ++missing;
        free(other);
    }
    return true;
}
int main(void) {
    int checks = 0;
    CHECK(FindRepo());
    wchar_t path[1300], folder[1200];
    swprintf_s(path, 1300, L"%ls\\docs\\kullanici\\KILAVUZ.md", repo);
    char* guide = EdReadAll(path);
    CHECK(guide && strlen(guide) > 20000);
    source = malloc(SOURCE_BYTES);
    CHECK(source != NULL);
    source[0] = 0;
    swprintf_s(folder, 1200, L"%ls\\src\\editor", repo);
    ReadSources(folder);
    CHECK(source_used > 1000000);

    int line = 1, labels = 0;
    for (char* p = guide; *p; ++p) {
        if (*p == '\n') ++line;
        if (p[0] == '*' && p[1] == '*') { // kalin yazi
            char* end = strstr(p + 2, "**");
            CHECK(end != NULL);
            Label(p + 2, (size_t)(end - p - 2), line);
            ++labels;
            p = end + 1;
            continue;
        }
    }
    CHECK(Links("KILAVUZ.md", L"docs\\kullanici", guide) && images >= 15);
    static const struct { const char* name; const wchar_t *dir, *file; } others[] = {
        {"README.md", L".", L"README.md"}, {"docs/README.md", L"docs", L"docs\\README.md"}, {"kullanici/README.md", L"docs\\kullanici", L"docs\\kullanici\\README.md"}};
    for (int i = 0; i < 3; ++i) {
        swprintf_s(path, 1300, L"%ls\\%ls", repo, others[i].file);
        char* text = EdReadAll(path);
        CHECK(text && Links(others[i].name, others[i].dir, text));
        free(text);
    }
    { // 100 madde listesi (docs/HIKAYE_OYUNU_100.md): puan satirlardan hesaplanir, her karsilanan maddenin sinamasi var
        swprintf_s(path, 1300, L"%ls\\docs\\HIKAYE_OYUNU_100.md", repo);
        char* text = EdReadAll(path);
        CHECK(text != NULL);
        int rows = 0, full = 0, half = 0, none = 0;
        for (char* p = strstr(text, "\n| 1 |"); p; p = strstr(p + 1, "\n| ")) {
            int number = 0;
            if (sscanf_s(p, "\n| %d |", &number) != 1) continue;
            char row[700] = "";
            const size_t n = strcspn(p + 1, "\n");
            CHECK(number == ++rows && n < sizeof(row));
            memcpy(row, p + 1, n);
            const bool yes = strstr(row, "| ✔ |") != NULL, part = strstr(row, "| ◐ |") != NULL, no = strstr(row, "| ✖ |") != NULL;
            CHECK(yes + part + no == 1);
            full += yes, half += part, none += no;
            char* mark = strchr(row, '`');
            CHECK(!yes || mark);
            while (!no && mark) { // `ad` -> tests/ad_tests.c
                char* end = strchr(mark + 1, '`');
                CHECK(end != NULL);
                *end = 0;
                swprintf_s(path, 1300, L"%ls\\tests\\%hs_tests.c", repo, mark + 1);
                if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return fprintf(stderr, "FAIL madde %d: sinama yok: %s\n", number, mark + 1), 1;
                mark = strchr(end + 1, '`');
            }
        }
        char total[96];
        sprintf_s(total, sizeof(total), half % 2 ? "**Puan: %d.5 / 100** (✔ %d, ◐ %d, ✖ %d)" : "**Puan: %d / 100** (✔ %d, ◐ %d, ✖ %d)", full + half / 2, full, half, none);
        if (rows != 100 || !strstr(text, total)) return fprintf(stderr, "FAIL 100 madde: %d satir, olmasi gereken: %s\n", rows, total), 1;
        CHECK(Links("HIKAYE_OYUNU_100.md", L"docs", text));
        free(text);
    }
    for (int i = 0; i < 2; ++i) { // tarayicida acilan hali belgenin son halinden uretilmis mi (python tools/make_guide_html.py)
        static const wchar_t* const pages[] = {L"KILAVUZ", L"README"};
        swprintf_s(path, 1300, L"%ls\\docs\\kullanici\\%ls.md", repo, pages[i]);
        char* text = EdReadAll(path);
        CHECK(text != NULL);
        unsigned mark = 2166136261u;
        for (const char* p = text; *p; ++p)
            if (*p != '\r') mark = (mark ^ (unsigned char)*p) * 16777619u;
        free(text);
        char want[40];
        snprintf(want, sizeof(want), "%ls.md %08X;", pages[i], mark);
        swprintf_s(path, 1300, L"%ls\\docs\\kullanici\\%ls.html", repo, pages[i]);
        text = EdReadAll(path);
        if (!text || !strstr(text, want)) fprintf(stderr, "%ls.html eski: python tools/make_guide_html.py\n", pages[i]);
        CHECK(text && strstr(text, want));
        free(text);
    }
    sh_folder[0] = 0;
    CHECK(ShGuideOpen() && sh.request == SH_REQ_FOLDER && wcsstr(sh_folder, L"KILAVUZ.html"));
    printf("%d dugme adi, %d baglanti, %d resim, eksik %d\n", labels, links, images, missing);
    CHECK(labels > 200 && links > 40 && missing == 0);

    // Kod ornekleri: bos bir projede, kilavuzda gecen iceriklerle derlenir.
    wchar_t base[1024], root[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base));
    swprintf_s(root, 1100, L"%lsmag-guidedoc-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\kod", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    swprintf_s(path, 1300, L"%ls\\examples\\kilavuz\\kapi.wav", repo);
    CHECK(EdImportSound(path, "kapi") >= 0 && EdNewContent(MAG_CONTENT_ITEM, "fener") >= 0);
    CHECK(EdAddGameName("dolap_acildi", true) && EdAddGameName("guven", false));
    mag_project = ed.project;
    static char code[16384];
    int blocks = 0;
    for (char* p = strstr(guide, "```c"); p; p = strstr(p, "```c")) {
        p = strchr(p, '\n');
        char* end = p ? strstr(p, "```") : NULL;
        CHECK(end && strlen(code) + (size_t)(end - p) + 2 < sizeof(code));
        strncat_s(code, sizeof(code), p, (size_t)(end - p));
        ++blocks;
        p = end + 3;
    }
    strcat_s(code, sizeof(code), "event Deneme() { Set(PLAYER, WALK_SPEED, 180); Add(GAME, GUVEN, 1); }\n");
    CHECK(strstr(guide, "`Set(PLAYER, WALK_SPEED, 180);`") && strstr(guide, "`Add(GAME, GUVEN, 1);`"));
    MlError error = {0};
    const bool ok = ExCompile(code, &error);
    if (!ok) fprintf(stderr, "kod: satir %d: %s\n", error.line, error.text);
    CHECK(blocks >= 2 && ok);
    printf("PASS: %d checks\n", checks);
    return 0;
}
