// 27.3: kapasiteler. Proje 'capacity' satiri olmadan iceriginden kapasite alir (250 kayitli nesneli oda varsayilan 128'e
// takilmaz); 800 gorselli proje yuklenir ve betik sabitleri eksiksizdir; 32'den fazla gorsel yukluyken kayit/yukleme calisir
// (eski bicimde bozuluyordu); 16'dan fazla animasyon dosyasi yuklenir; 'capacity props 6000' ile 5000 nesne kodla kurulur,
// adim atilir, kaydedilir, yuklenir, denetim noktasina geri donulur; tutamaclar kapasiteden bagimsizdir; kucuk kapasiteyle
// alinan anlik goruntu buyuk kapasitede acilir, tersi acik hatayla reddedilir.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n[%s] [%s] [%s] [%s] [%s]\n",__LINE__,#e,MagProjectError(),Error(),MagSaveError(),mag_capacity_error,MagSpriteError()); return 1; } } while(0)
enum { LAYOUT_PROPS = 250, IMAGES = 800, RUNTIME_PROPS = 5000, ANIMS = 20 };
static int anchor, mode;
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    SaveIdentity("capacity-auto-test");
    TimeTools(true); // Checkpoint / RestoreCheckpoint
    if (!Project(mode ? "capB.mag" : "capA.mag")) return;
    Room(MAG_ROOM_BASE);
}
void Game(void) {}
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 5120};
static wchar_t data_root[1024];
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Engine_Step(NULL)) return false;
    return true;
}
static bool Pump(void) {
    for (int i = 0; i < 60000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static FILE* Open(const wchar_t* relative) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls%ls", data_root, relative);
    FILE* f = NULL;
    return !_wfopen_s(&f, path, L"wb") ? f : NULL;
}
static bool WriteProject(const wchar_t* name, const char* extra) {
    FILE* f = Open(name);
    if (!f) return false;
    fprintf(f, "MAG_PROJECT 1\n%sroom room.a cap/a.mag\n", extra);
    for (int i = 0; i < IMAGES; ++i) fprintf(f, "image image.i%d cap/img/%d.png\n", i, i);
    for (int i = 0; i < ANIMS; ++i) fprintf(f, "animation anim.c%d cap/c%d.animag\n", i, i);
    fprintf(f, "image image.hero sprites/hero_animag.png\n"); // hero.animag bu gorseli kullanir
    fclose(f);
    return true;
}
static u8* Snapshot(size_t* size) {
    u8* made = MagMakeSnapshot(size);
    return made;
}
int main(void) {
    int checks = 0;
    DWORD n = GetModuleFileNameW(NULL, data_root, 1000);
    CHECK(n > 0 && n < 1000);
    wchar_t* slash = wcsrchr(data_root, L'\\');
    CHECK(slash);
    wcscpy_s(slash + 1, 16, L"data\\");
    wchar_t path[1300], from[1300];
    swprintf_s(path, 1300, L"%lscap", data_root);
    CreateDirectoryW(path, NULL);
    swprintf_s(path, 1300, L"%lscap\\img", data_root);
    CreateDirectoryW(path, NULL);
    swprintf_s(from, 1300, L"%lssprites\\desk.png", data_root);
    for (int i = 0; i < IMAGES; ++i) {
        swprintf_s(path, 1300, L"%lscap\\img\\%d.png", data_root, i);
        CHECK(CopyFileW(from, path, FALSE));
    }
    swprintf_s(from, 1300, L"%lsanimations\\hero.animag", data_root);
    for (int i = 0; i < ANIMS; ++i) {
        swprintf_s(path, 1300, L"%lscap\\c%d.animag", data_root, i);
        CHECK(CopyFileW(from, path, FALSE));
    }
    FILE* f = Open(L"cap\\a.mag");
    CHECK(f);
    fprintf(f, "MAG_LAYOUT 1\nroom 9000 11000 222B32 100 100\n");
    for (int i = 0; i < LAYOUT_PROPS; ++i) fprintf(f, "prop p%d %d %d 20 10 D9E2EF\n", i, 400 + (i % 20) * 150, 400 + (i / 20) * 150);
    for (int i = 0; i < 100; ++i) fprintf(f, "sprite p%d @image.i%d\n", i, i);
    fclose(f);
    CHECK(WriteProject(L"capA.mag", "") && WriteProject(L"capB.mag", "capacity props 6000\n"));

    // A: 'capacity' satiri yok; kapasite icerikten.
    CHECK(Engine_Start(1280, 720));
    CHECK(!MagProjectError()[0] && !mag_capacity_error[0]);
    CHECK(MAG_PROP_LIMIT > LAYOUT_PROPS && MAG_PROP_LIMIT < 1024 && MAG_ITEM_LIMIT == MAG_ITEM_DEFAULT);
    int cap_a = MAG_PROP_LIMIT;
    CHECK(Steps(2));
    CHECK(Find("p0") >= 0 && Find("p249") >= 0 && mag_layout_count == LAYOUT_PROPS);
    for (int i = 0; i < IMAGES; ++i) {
        char id[32];
        sprintf_s(id, sizeof(id), "@image.i%d", i);
        CHECK(MagLoadImage(id) >= 0);
    }
    CHECK(mag_image_count >= IMAGES);
    for (int i = 0; i < ANIMS; ++i) {
        char id[32];
        sprintf_s(id, sizeof(id), "@anim.c%d", i);
        CHECK(MagLoadAnim(MagContentPath(id, MAG_CONTENT_ANIMATION)) >= 0);
    }
    CHECK(mag_anim_set_count >= ANIMS);
    {
        MlHost host = MagScriptHostInfo();
        static MlProgram program;
        MlError error = {0};
        CHECK(MlCompile(&program, "int a = IMAGE_I799; int b = IMAGE_I0;", &host, &error)); // sabitler eksiksiz
    }
    // Kayit: 800 gorsel yuklu (eski bicim 32'de bozuluyordu).
    int p7 = Find("p7"), p50 = Find("p50");
    int image50 = mag_props[MagObjectIndex(p50)].image;
    CHECK(image50 >= 0 && p7 % MAG_HANDLE_STRIDE == MagObjectIndex(p7));
    CHECK(SaveGame("cap") && Pump());
    CHECK(Remove(p7) && !Exists(p7) && Steps(1));
    CHECK(LoadGame("cap") && Pump() && Steps(1));
    CHECK(Exists(p7) && Find("p7") == p7 && mag_props[MagObjectIndex(p50)].image >= 0);
    size_t size_a = 0;
    u8* snap_a = Snapshot(&size_a);
    CHECK(snap_a && size_a);

    // B: 'capacity props 6000'; 5000 nesne kodla.
    mode = 1;
    CHECK(Engine_Start(1280, 720));
    CHECK(!MagProjectError()[0] && MAG_PROP_LIMIT == 6000);
    CHECK(Steps(2) && Find("p249") >= 0);
    int made = 0, last = -1;
    for (int i = 0; i < RUNTIME_PROPS; ++i) {
        int h = Prop(100.0f + (f32)(i % 80) * 100.0f, 3600.0f + (f32)(i / 80) * 100.0f, 8, 8);
        if (h >= 0) {
            ++made;
            last = h;
        }
    }
    CHECK(made == RUNTIME_PROPS && mag_prop_count >= RUNTIME_PROPS + LAYOUT_PROPS && !mag_capacity_error[0]);
    CHECK(last % MAG_HANDLE_STRIDE == MagObjectIndex(last) && MagObjectIndex(last) > 1024); // yuva eski ust sinirin otesinde
    LARGE_INTEGER freq, t0, t1;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    CHECK(Steps(60));
    QueryPerformanceCounter(&t1);
    double step_ms = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart / 60.0;
    CHECK(Engine_Draw(&buffer));
    printf("5250 nesne: adim %.2f ms\n", step_ms);
    CHECK(step_ms < 100);
    CHECK(SaveGame("capb") && Pump());
    CHECK(Remove(last) && !Exists(last) && Steps(1));
    CHECK(LoadGame("capb") && Pump() && Steps(1));
    CHECK(Exists(last) && mag_prop_count >= RUNTIME_PROPS + LAYOUT_PROPS);
    CHECK(Checkpoint());
    MagProcessPersistence(&buffer); // denetim noktasi istegi karede uygulanir
    CHECK(!MagSaveError()[0] && Remove(last) && Steps(1) && !Exists(last));
    CHECK(RestoreCheckpoint());
    MagProcessPersistence(&buffer);
    CHECK(!MagSaveError()[0] && Steps(1) && Exists(last)); // geri donus
    // Kucuk kapasiteyle (A) alinan anlik goruntu buyuk kapasitede acilir.
    {
        MagCandidate c = {0};
        c.bytes = snap_a;
        c.size = size_a;
        CHECK(MagParseSnapshot(&c));
        bool grown = false;
        for (size_t i = 0; i < MAG_DISK_COUNT; ++i)
            if (c.grown[i]) grown = true;
        CHECK(grown && MagValidateCandidate(&c));
        MagObjectState* objects = MagCandidateField(&c, "mag_objects");
        CHECK(objects[p7 % MAG_HANDLE_STRIDE].active && objects[p7 % MAG_HANDLE_STRIDE].handle == p7); // ayni tutamac
        CHECK(!objects[cap_a].active && !objects[5999].active);                                          // buyuyen kisim bos
        MagFreeCandidate(&c);
    }
    size_t size_b = 0;
    u8* snap_b = Snapshot(&size_b);
    CHECK(snap_b && size_b > size_a);

    // A'ya donus: buyuk kapasiteli anlik goruntu acik hatayla reddedilir.
    mode = 0;
    CHECK(Engine_Start(1280, 720));
    CHECK(MAG_PROP_LIMIT == cap_a);
    {
        MagCandidate c = {0};
        c.bytes = snap_b;
        c.size = size_b;
        CHECK(!MagParseSnapshot(&c) && strstr(MagSaveError(), "LARGER CAPACITY"));
        MagFreeCandidate(&c);
    }
    printf("PASS: %d checks; capacity from content (%d slots for a 250-prop room, no capacity line), 800 images and 20 animation "
           "files load, script constants complete, save/load with 800 images loaded, 5000 runtime props at capacity 6000 step, "
           "save, load and restore a checkpoint, handles independent of capacity, smaller-capacity snapshot opens at a larger "
           "capacity and the reverse is rejected.\n",
           checks, cap_a);
    return 0;
}
