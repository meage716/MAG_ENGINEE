// Motorun demosu korunur: arayuzden acilan <motor>\data yerine <motor>\games\demo kopyasi acilir; kopya bir kez olusturulur,
// kullanicinin degisikligi sonraki acilista durur, motorun data klasorune hicbir sey yazilmaz. Baska projeler dogrudan acilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool Folder(const wchar_t* root, const wchar_t* rel) {
    wchar_t path[1400];
    swprintf_s(path, 1400, L"%ls\\%ls", root, rel);
    return CreateDirectoryW(path, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}
static bool Same(const wchar_t* a, const wchar_t* b) {
    static char x[262144], y[262144];
    return EdRead(a, x, sizeof(x)) && EdRead(b, y, sizeof(y)) && !strcmp(x, y);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], engine[1100], manifest[1300], copy[1300], room[1300], room_copy[1300], other[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(engine, 1100, L"%lsmag-demo-%lu", base, GetCurrentProcessId());
    // Motor deposu gibi duran klasor: tests\golden, src\engine\core, data (gercek demo), src\game.
    CHECK(Folder(engine, L"") && Folder(engine, L"tests") && Folder(engine, L"tests\\golden") && Folder(engine, L"src") &&
          Folder(engine, L"src\\engine") && Folder(engine, L"src\\game"));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", engine);
    swprintf_s(copy, 1300, L"%ls\\data", engine);
    CHECK(EdCopyFolder(L"data", copy, 0));
    wchar_t path[1300];
    CHECK(EdDemoManifest(manifest, path, 1300) && !wcscmp(path, manifest) && !ed_demo_opened); // henuz motor deposu degil
    CHECK(Folder(engine, L"src\\engine\\core"));
    swprintf_s(path, 1300, L"%ls\\src\\game\\main_game.c", engine);
    CHECK(CopyFileW(L"src\\game\\main_game.c", path, FALSE));
    // Ilk acilis: kopya olusur ve o acilir.
    CHECK(EdOpenProjectSafe(manifest) && ed_demo_opened && ed.loaded);
    swprintf_s(copy, 1300, L"%ls\\games\\demo\\data\\project.mag", engine);
    CHECK(!_wcsicmp(ed_manifest_path, copy) && Same(manifest, copy));
    swprintf_s(path, 1300, L"%ls\\games\\demo\\src\\game\\main_game.c", engine);
    CHECK(GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
    // Kopyada yapilan is motorun verisine dokunmaz ve sonraki acilista durur.
    swprintf_s(room, 1300, L"%ls\\data\\rooms\\office.mag", engine);
    swprintf_s(room_copy, 1300, L"%ls\\games\\demo\\data\\rooms\\office.mag", engine);
    CHECK(Same(room, room_copy) && !strcmp(ed.file, "rooms/office.mag"));
    CHECK(ed.doc.count > 0 && EdMove(0, ed.doc.props[0].x + 16, ed.doc.props[0].y) && EdSave());
    CHECK(!Same(room, room_copy) && Same(room, L"data\\rooms\\office.mag"));
    i32 moved = ed.doc.props[0].x;
    CHECK(EdOpenProjectSafe(manifest) && ed_demo_opened && ed.loaded && ed.doc.props[0].x == moved);
    // Kopyanin kendisi ve baska proje oldugu gibi acilir.
    CHECK(EdOpenProjectSafe(copy) && !ed_demo_opened && !_wcsicmp(ed_manifest_path, copy));
    swprintf_s(other, 1300, L"%ls\\oyun", engine);
    CHECK(EdNewProject(other, false));
    swprintf_s(other, 1300, L"%ls\\oyun\\data\\project.mag", engine);
    CHECK(EdOpenProjectSafe(other) && !ed_demo_opened && !_wcsicmp(ed_manifest_path, other));
    printf("PASS demo guard: %d checks; the engine demo opens as games\\demo, edits stay in the copy, other projects open directly.\n", checks);
    return 0;
}
