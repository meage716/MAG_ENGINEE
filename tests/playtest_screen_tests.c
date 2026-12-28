// 23.3b editor: oyuncu test kayitlari. Birakilan .magtest projenin playtest klasorune girer; Test ekrani oturum, olum,
// takilma, birakma sayilarini ve oda listesini (sorunlu oda once) gosterir; odaya tik Seviye Tasarimcisini o odada, sorun
// yerine en yakin nesne secili ve isaretler acik getirir; bilinmeyen oda ve bozuk dosya atlanir; yerlesim tasmaz.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,test_view.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { ShFrame(&target, in, 1.0f); }
static void ClickRect(ShRect r) {
    ShInput in = none;
    in.inside = true;
    in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
}
static bool WriteText(const wchar_t* path, const char* text) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    fputs(text, f);
    fclose(f);
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], file[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-playtest-%lu", base, GetCurrentProcessId());
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    target.width = 1400, target.height = 900, target.pitch = 1400 * 4;
    target.memory = calloc(1400 * 900, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    // Iki oturum: ikinci odada iki olum ve takilma, birinci odada birakma; bilinmeyen oda ve bozuk dosya atlanir.
    swprintf_s(file, 1300, L"%ls\\oturum1.magtest", folder);
    CHECK(WriteText(file, "MAG_PLAYTEST 1\nstart 2026-11-14 10:00:00\npos room.start 300 500 0.0\npos room.second 400 420 5.0\n"
                          "death room.second 900 430 9.5\npos room.second 410 420 10.0\nstuck room.second 900 430 130.0\n"
                          "pos room.yok 1 1 131.0\nquit room.second 905 431 131.0\n"));
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_TEST;
    sh.preview = SH_PREVIEW_RIGHT;
    ShDropFile(file, 10, 10);
    CHECK(shd.toast[0] && strstr(shd.toast, "Oyuncu kaydı eklendi"));
    swprintf_s(file, 1300, L"%ls\\oturum2.magtest", folder);
    CHECK(WriteText(file, "MAG_PLAYTEST 1\npos room.start 200 300 0.0\ndeath room.second 880 440 4.0\nquit room.start 220 310 20.0\n"));
    CHECK(EdPlaytestImport(file));
    swprintf_s(file, 1300, L"%ls\\bozuk.magtest", folder);
    CHECK(WriteText(file, "baska bir dosya\ndeath room.start 1 1 1\n") && EdPlaytestImport(file));
    CHECK(EdPlaytestLoad(true) == 2);
    static EdPlayRoom rooms[16];
    int n = EdPlaytestRooms(rooms, 16);
    int second = EdFindAsset("@room.second"), start = EdFindAsset("@room.start");
    CHECK(n == 2 && rooms[0].asset == second && rooms[0].count[ED_PT_DEATH] == 2 && rooms[0].count[ED_PT_STUCK] == 1 &&
          rooms[0].count[ED_PT_QUIT] == 1 && rooms[1].asset == start && rooms[1].count[ED_PT_QUIT] == 1);
    f32 hx, hy;
    CHECK(EdPlaytestHot(second, &hx, &hy) && hx == 900 && hy == 430);
    // Test ekrani: ozet ve oda satiri; tik -> Seviye Tasarimcisi o odada, isaretler acik.
    Frame(&none);
    Frame(&none);
    CHECK(shu.overflow == 0);
    ShRect row = ShFieldRect(ShId("ts.play", 0));
    CHECK(row.w > 0);
    ClickRect(row);
    Frame(&none);
    Frame(&none);
    Frame(&none);
    CHECK(sh.role == SH_ROLE_LEVEL && sh.selected_asset == second && lo.heat && ed.loaded && ed.asset == second);
    CHECK(!lo.focus_want); // odak uygulandi
    CHECK(shu.overflow == 0);
    sh.screen = SH_START;
    Frame(&none);
    free(target.memory);
    SHFileOperationW(&op);
    printf("PASS: %d checks; playtest logs in the editor: dropped .magtest copied into the project, sessions counted, rooms sorted by "
           "problems (death, stuck, quit), hot spot is the first death, unknown room and foreign file skipped, test screen row opens the "
           "level designer in that room with markers on; layouts without overflow.\n",
           checks);
    return 0;
}
