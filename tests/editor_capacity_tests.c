// 27.3b: editor buyuk dosyalarla calisir. 600 alan kayitli (~40 KB) oda editorde acilir, nesne tasinir, kaydedilir ve
// kayitlarin hepsi korunur (eskiden oda 32 KB, prop disi kayitlar 4 KB ile sinirliydi); 256 addan kalabalik odaya
// ekleme reddedilir (oyun acamaz), sinir icindeki 40 KB'lik odaya eklenir; 40 KB'lik betik editorun
// denetiminden gecer. Kayit icerik ozeti: data/ degismediyse ikinci kayit klasoru yeniden okumaz, bir dosya degisince okur.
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
static int Count(const char* text, const char* word) {
    int n = 0;
    for (const char* p = strstr(text, word); p; p = strstr(p + 1, word)) ++n;
    return n;
}
static char room_base[ED_TEXT_BYTES]; // alansiz oda metni
// 200 alan, her satirda uzun aciklama: ad siniri icinde, dosya 32 KB'dan buyuk.
static bool WriteLongRoom(char* text, size_t cap, const wchar_t* path) {
    strcpy_s(text, cap, room_base);
    size_t at = strlen(text);
    for (int i = 0; i < 200; ++i)
        at += (size_t)sprintf_s(text + at, cap - at, "area alan_%03d %d %d 20 20 # %0160d\n", i, 100 + (i % 20) * 30, 100 + (i / 20) * 30, i);
    return at > 32768 && EdWriteText(path, text);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], path[1024];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-edcap-%lu", base, GetCurrentProcessId());
    RemoveFolder(folder);
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    int room = EdFindAsset("@room.start");
    CHECK(room >= 0 && MagEditorAssetPath(ed.project.entries[room].file, path, 1024));
    static char text[ED_TEXT_BYTES];
    CHECK(EdRead(path, text, sizeof(text)));
    strcpy_s(room_base, sizeof(room_base), text);
    size_t at = strlen(text);
    for (int i = 0; i < 600; ++i)
        at += (size_t)sprintf_s(text + at, sizeof(text) - at, "area alan_%03d %d %d 20 20 # uzun bir aciklama satiri burada\n",
                                i, 100 + (i % 20) * 30, 100 + (i / 20) * 30);
    CHECK(at > 32768 && EdWriteText(path, text));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room));
    CHECK(strlen(ed.extras) > 4096 && Count(ed.extras, "area alan_") == 600);
    // Elle yazilmis asiri kalabalik oda (motorun ad tablosu 256): acilir, ekleme reddedilir, duzenleme kayit kaybetmez.
    int before = ed.doc.count, width = ed.doc.width;
    CHECK(!EdAdd(false) && ed.doc.count == before && strstr(ed.error, "256"));
    CHECK(EdLvSetRoomShape(width + 40, ed.doc.height, ed.doc.background, ed.doc.x, ed.doc.y) && EdSave());
    static char saved[ED_TEXT_BYTES];
    CHECK(EdRead(path, saved, sizeof(saved)) && Count(saved, "area alan_") == 600 && strlen(saved) > 32768);
    CHECK(EdUndo() && ed.doc.width == width && EdSave() && EdRead(path, saved, sizeof(saved)) && Count(saved, "area alan_") == 600);
    // Sinirin icinde ama buyuk (40 KB) oda: nesne eklenir, kaydedilir, kayitlarin hepsi durur.
    CHECK(WriteLongRoom(text, sizeof(text), path));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room));
    CHECK(strlen(ed.extras) > 4096 && Count(ed.extras, "area alan_") == 200);
    before = ed.doc.count;
    CHECK(EdAdd(false) && ed.doc.count == before + 1); // yeni nesne: oda belgesi degisir
    CHECK(EdSave());
    CHECK(EdRead(path, saved, sizeof(saved)) && Count(saved, "area alan_") == 200 && strlen(saved) > 32768);
    CHECK(EdUndo() && EdSave() && EdRead(path, saved, sizeof(saved)) && Count(saved, "area alan_") == 200);

    // Buyuk betik editor denetiminden gecer.
    {
        static char big[65536];
        int n = 0;
        for (int i = 0; i < 700; ++i)
            n += sprintf_s(big + n, sizeof(big) - (size_t)n, "int Yardimci%d(int x) { return x + %d; } // dolgu dolgu dolgu dolgu\n", i, i);
        n += sprintf_s(big + n, sizeof(big) - (size_t)n, "void Start() { }\nvoid Game() { int y = Yardimci699(1); }\n");
        MlError error = {0};
        mag_project = ed.project;
        CHECK(n > 32768 && ExCompile(big, &error));
    }

    // Icerik ozeti onbellegi.
    uint64_t exe = 0, content = 0, exe2 = 0, content2 = 0;
    CHECK(MagFingerprints(&exe, &content));
    int reads = mag_fingerprint_cache.reads;
    CHECK(MagFingerprints(&exe2, &content2) && exe2 == exe && content2 == content && mag_fingerprint_cache.reads == reads);
    {
        wchar_t data[1100];
        CHECK(mag_editor_root[0] && swprintf_s(data, 1100, L"%ls\\edcap_touch.txt", mag_editor_root) > 0); // acik projenin icerigi
        FILE* f = NULL;
        CHECK(!_wfopen_s(&f, data, L"wb") && f);
        fputs("degisti\n", f);
        fclose(f);
        CHECK(MagFingerprints(&exe2, &content2) && content2 != content && mag_fingerprint_cache.reads == reads + 1);
        DeleteFileW(data);
    }
    RemoveFolder(folder);
    printf("PASS: %d checks; 600-area room (%zu bytes) opens, edits, saves and undoes with every record kept, 40 KB script "
           "passes the editor check, content fingerprint cached until data changes.\n",
           checks, at);
    return 0;
}
