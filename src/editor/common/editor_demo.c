// Motorun demosunu koruma: <motor>\data hem demo oyunu hem de testlerin (iz ozeti, gorsel, bot) verisidir; editorde yapilan
// deneme bu klasore yazilirsa derleme bozulur. Bu yuzden arayuzden acilan motor demosu <motor>\games\demo kopyasina
// yonlendirilir (ilk acilista olusturulur; sonraki acilislarda kullanicinin degistirdigi kopya gelir). Komut satiri
// denetimleri (--check...) EdOpenProject'i dogrudan cagirir. editor_publish.c sonrasi (EdEnsureFolder).

static bool ed_demo_opened; // son acilis motorun demosu yerine kopyasini actiysa

// Projenin koku: <kok>\data\project.mag -> <kok>.
static bool EdManifestRoot(const wchar_t* manifest, wchar_t* root, size_t cap) {
    wchar_t full[1024];
    DWORD n = GetFullPathNameW(manifest, 1024, full, NULL);
    if (!n || n >= 1024) return false;
    for (int k = 0; k < 2; ++k) {
        wchar_t* slash = wcsrchr(full, L'\\');
        if (!slash) return false;
        *slash = 0;
    }
    return wcscpy_s(root, cap, full) == 0;
}
static bool EdIsFolder(const wchar_t* root, const wchar_t* name) {
    wchar_t path[1200];
    if (swprintf_s(path, 1200, L"%ls\\%ls", root, name) < 0) return false;
    DWORD a = GetFileAttributesW(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
// Motorun kendi deposu mu (testlerin altin verisi ve motor kaynagi birlikte durur).
static bool EdIsEngineRoot(const wchar_t* root) {
    return EdIsFolder(root, L"tests\\golden") && EdIsFolder(root, L"src\\engine\\core");
}
static bool EdCopyFolder(const wchar_t* from, const wchar_t* to, int depth) {
    if (depth > 12) return false;
    CreateDirectoryW(to, NULL);
    wchar_t mask[1200];
    if (swprintf_s(mask, 1200, L"%ls\\*", from) < 0) return false;
    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW(mask, &found);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (found.cFileName[0] == L'.') continue; // ".", "..", .editor
        wchar_t a[1200], b[1200];
        ok = swprintf_s(a, 1200, L"%ls\\%ls", from, found.cFileName) > 0 && swprintf_s(b, 1200, L"%ls\\%ls", to, found.cFileName) > 0 &&
             ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? EdCopyFolder(a, b, depth + 1) : CopyFileW(a, b, TRUE) != 0);
    } while (ok && FindNextFileW(h, &found));
    FindClose(h);
    return ok;
}
// manifest motorun demosuysa kopyasinin yolunu yazar (gerekirse olusturur); degilse yolu aynen yazar.
static bool EdDemoManifest(const wchar_t* manifest, wchar_t* out, size_t cap) {
    wchar_t root[1024], copy[1100], from[1200], to[1200];
    ed_demo_opened = false;
    if (!EdManifestRoot(manifest, root, 1024) || !EdIsEngineRoot(root)) return wcscpy_s(out, cap, manifest) == 0;
    swprintf_s(copy, 1100, L"%ls\\games\\demo", root);
    swprintf_s(out, cap, L"%ls\\data\\project.mag", copy);
    ed_demo_opened = true;
    if (GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES) return true;
    swprintf_s(to, 1200, L"%ls\\games", root);
    CreateDirectoryW(to, NULL);
    CreateDirectoryW(copy, NULL);
    swprintf_s(from, 1200, L"%ls\\data", root);
    swprintf_s(to, 1200, L"%ls\\data", copy);
    if (!EdCopyFolder(from, to, 0)) return EdFail("Demo kopyalanamadı (games\\demo).");
    static const wchar_t* const files[] = {L"main_game.c", L"content.h"}; // C girisi: demo DLL olarak da calisir
    swprintf_s(to, 1200, L"%ls\\src", copy);
    CreateDirectoryW(to, NULL);
    swprintf_s(to, 1200, L"%ls\\src\\game", copy);
    CreateDirectoryW(to, NULL);
    for (int i = 0; i < 2; ++i) {
        swprintf_s(from, 1200, L"%ls\\src\\game\\%ls", root, files[i]);
        swprintf_s(to, 1200, L"%ls\\src\\game\\%ls", copy, files[i]);
        if (GetFileAttributesW(from) != INVALID_FILE_ATTRIBUTES && !CopyFileW(from, to, TRUE)) return EdFail("Demo kopyalanamadı (src\\game).");
    }
    return true;
}
// Arayuzden proje acma: motorun demosu yerine kopyasi acilir, ilk oda gelir.
static bool EdOpenProjectSafe(const wchar_t* manifest) {
    wchar_t path[1200];
    if (!EdDemoManifest(manifest, path, 1200) || !EdOpenProject(path)) return false;
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
            EdOpenRoom(i);
            break;
        }
    return true;
}
