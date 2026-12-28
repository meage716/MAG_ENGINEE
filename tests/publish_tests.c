// 23.2: paketleme. Oyun diliyle yazilmis proje tek klasore cikar: <oyun>.exe (oynatici) + data/ altinda yalniz kullanilanlar
// (proje listesi, icerik dosyalari, betigin include ettigi dosya, ceviri); lore, .editor/ ve kullanilmayan dosya disarida;
// rapor her dosyanin nedenini yazar. Paketlenmis proje editorde acilip denetlenince hatasizdir (eksik dosya yok).
// Kaydedilmemis oda, Sorunlar panelindeki hata ve oynaticinin yoklugu paketlemeyi durdurur.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static void RemoveFolder(const wchar_t* folder) {
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
}
static bool OnDisk(const wchar_t* dir, const wchar_t* rel) {
    wchar_t path[1400];
    swprintf_s(path, 1400, L"%ls\\%ls", dir, rel);
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
static bool Put(const wchar_t* root, const wchar_t* rel, const char* text) {
    wchar_t path[1400];
    swprintf_s(path, 1400, L"%ls\\%ls", root, rel);
    EdPackDirs(path);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    fputs(text, f);
    fclose(f);
    return true;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], data[1300], out[1300], player[1300], png[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-publish-%lu", base, GetCurrentProcessId());
    RemoveFolder(folder);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\yabanci", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    swprintf_s(data, 1300, L"%ls\\data", project);
    CHECK(EdOpenProject(manifest));
    // Icerik: gorsel, lore, include edilen betik, ceviri; disarida kalacaklar: kullanilmayan dosya, editor notu.
    {
        static u32 px[8 * 8];
        for (int i = 0; i < 64; ++i) px[i] = 0xFF884422;
        swprintf_s(png, 1300, L"%ls\\resim.png", folder);
        CHECK(AseSavePng(png, px, 8, 8) && EdImportImage(png, "resim") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_LORE, "lore.dunya", "lore/dunya.mag", "MAG_LORE 1\n", NULL) >= 0);
    CHECK(Put(data, L"yardim\\araclar.magc", "int Iki() { return 2; }\n"));
    {
        wchar_t path[1024];
        int script = EdFindAsset("@script.main");
        CHECK(script >= 0 && MagEditorAssetPath(ed.project.entries[script].file, path, 1024));
        CHECK(EdWriteText(path, "include \"yardim/araclar.magc\";\nint sayi = 0;\nvoid Start() { sayi = Iki(); }\nvoid Game() { PlayerControl(); }\n"));
    }
    CHECK(Put(data, L"lang\\en.tsv", "selam\tHello\n"));
    CHECK(Put(data, L"lang\\tum_metinler.tsv", "selam\tSelam\n"));
    CHECK(Put(data, L"eski_cizim.png", "x"));
    CHECK(EdReadyFontAdd(1) >= 0); // yazi tipi: tanim + TTF + lisans
    CHECK(Put(data, L".editor\\notlar.txt", "yazar notu"));
    swprintf_s(player, 1300, L"%ls\\mag_player.exe", folder);
    CHECK(Put(folder, L"mag_player.exe", "MZ oynatici"));
    swprintf_s(out, 1300, L"%ls\\dist\\yabanci", project);
    CHECK(EdOpenProject(manifest));

    // Oynatici yoksa durur.
    {
        wchar_t none[1300];
        swprintf_s(none, 1300, L"%ls\\yok.exe", folder);
        CHECK(!EdPublish(out, none, NULL, 0) && strstr(ed.error, "Oynatıcı"));
    }
    // Paketle.
    char report[400];
    CHECK(EdPublish(out, player, report, sizeof(report)));
    CHECK(strstr(report, "PAKET yabanci") && strstr(report, "dışarıda"));
    CHECK(OnDisk(out, L"yabanci.exe") && OnDisk(out, L"data\\project.mag") && OnDisk(out, L"data\\yardim\\araclar.magc") &&
          OnDisk(out, L"data\\lang\\en.tsv") && !OnDisk(out, L"data\\lang\\tum_metinler.tsv"));
    CHECK(OnDisk(out, L"data\\fonts\\vt323.mag") && OnDisk(out, L"data\\fonts\\vt323.ttf") && OnDisk(out, L"data\\fonts\\vt323.OFL.txt"));
    {
        int img = EdFindAsset("@image.resim"), lore = EdFindAsset("@lore.dunya");
        CHECK(img >= 0 && lore >= 0);
        wchar_t rel[300], with[400];
        MultiByteToWideChar(CP_UTF8, 0, ed.project.entries[img].file, -1, rel, 300);
        for (wchar_t* p = rel; *p; ++p) if (*p == L'/') *p = L'\\';
        swprintf_s(with, 400, L"data\\%ls", rel);
        CHECK(OnDisk(out, with));
        MultiByteToWideChar(CP_UTF8, 0, ed.project.entries[lore].file, -1, rel, 300);
        for (wchar_t* p = rel; *p; ++p) if (*p == L'/') *p = L'\\';
        swprintf_s(with, 400, L"data\\%ls", rel);
        CHECK(!OnDisk(out, with)); // lore disarida
    }
    CHECK(!OnDisk(out, L"data\\eski_cizim.png") && !OnDisk(out, L"data\\.editor\\notlar.txt"));
    {
        wchar_t rp[1400];
        static char text[256 * 1024];
        swprintf_s(rp, 1400, L"%ls_rapor.txt", out);
        CHECK(EdRead(rp, text, sizeof(text)));
        CHECK(strstr(text, "+ data/project.mag") && strstr(text, "betik include") && strstr(text, "+ data/lang/en.tsv  ") &&
              strstr(text, "- data/eski_cizim.png") && strstr(text, "projede kullanılmıyor") && strstr(text, "yazar notu") &&
              strstr(text, "- data/.editor") && strstr(text, "görsel image.resim"));
    }
    // Paketlenmis proje kendi basina eksiksiz: editorde acilir, Sorunlar bos.
    {
        wchar_t packed[1400];
        swprintf_s(packed, 1400, L"%ls\\data\\project.mag", out);
        CHECK(EdOpenProject(packed));
        ed.links_stale = true;
        EdRefreshLinks();
        for (int i = 0; i < ed_problem_count; ++i)
            if (ed_problems[i].error) fprintf(stderr, "problem: %s\n", ed_problems[i].text);
        CHECK(ed_problem_errors == 0);
        CHECK(EdOpenProject(manifest));
    }
    // Hata: Sorunlar panelinde hata varsa paket yok.
    {
        int room = EdFindAsset("@room.start");
        wchar_t rp[1024];
        static char text[ED_TEXT_BYTES];
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, rp, 1024) && EdRead(rp, text, sizeof(text)));
        strcat_s(text, sizeof(text), "door right 300 @room.yok\n");
        CHECK(EdWriteText(rp, text) && EdOpenProject(manifest));
        CHECK(!EdPublish(out, player, report, sizeof(report)) && strstr(ed.error, "hata var"));
    }
    RemoveFolder(folder);
    printf("PASS: %d checks; packaging: the player exe under the game's name plus only the used data (project list, content files, "
           "script includes, translations), lore, editor notes and unused files left out with reasons in the report, the packed "
           "project opens with no problems, missing player and project errors stop the package.\n",
           checks);
    return 0;
}
