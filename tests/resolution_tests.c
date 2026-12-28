// oyunun ic cozunurlugu. Ayar "resolution GENxYUK" (320x180..3840x2160, cift, bir kez, extends zinciri);
// Engine_ProjectResolution motor baslamadan projenin ilk ayar dosyasindan okur (oyun penceresi, botlar); editor ayni
// degeri EdGameResolution ile okur, UI ekranindan yazar; kabuk onizlemesinin "Oyun" boyu bu boyutta; motor bu boyutta
// baslar ve dunya/gorunum olcusu odur. Ayar yoksa eski davranis (pencere 1280x720, onizleme 960x540).
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSettingsError(),Error());return 1;}}while(0)
static bool Put(const wchar_t* folder, const wchar_t* name, const char* text) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\data\\%ls", folder, name);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    fputs(text, f);
    fclose(f);
    ed_revision++; // dis degisiklik: editorun onbellekleri yenilensin
    return true;
}
static bool Parse(const char* body, MagSettings* s) {
    static char text[512];
    strcpy_s(text, sizeof(text), body);
    return MagParseSettings(text, "a.mag", s);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-res-%lu", base, GetCurrentProcessId());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    // 1) Ayar yok: eski davranis.
    int w = 1, h = 1;
    CHECK(!Engine_ProjectResolution(&w, &h) && w == 1 && h == 1);
    CHECK(!EdGameResolution(&w, &h));
    {int fw, fh; ShPvSizeOf(0, &fw, &fh); CHECK(fw == 960 && fh == 540);}
    // 2) Editorden yazilir (UI ekraninin yaptigi), motor ve editor ayni degeri okur.
    CHECK(EdSetSettingKey("resolution", "960x540"));
    CHECK(Engine_ProjectResolution(&w, &h) && w == 960 && h == 540);
    CHECK(EdGameResolution(&w, &h) && w == 960 && h == 540);
    {int fw, fh; ShPvSizeOf(0, &fw, &fh); CHECK(fw == 960 && fh == 540); ShPvSizeOf(1, &fw, &fh); CHECK(fw == 1280 && fh == 720);}
    CHECK(EdSetSettingKey("resolution", "640x360"));
    CHECK(Engine_ProjectResolution(&w, &h) && w == 640 && h == 360);
    CHECK(EdGameResolution(&w, &h) && w == 640 && h == 360);
    CHECK(EdSetSettingKey("resolution", NULL) && !EdGameResolution(&w, &h)); // varsayilana don
    // 3) Ayar dosyasi ayristirmasi: gecerli kabul, gecersiz satir numarasiyla reddedilir.
    {MagSettings s;
     CHECK(Parse("MAG_SETTINGS 1\nresolution 960x540\n", &s) && s.res_w == 960 && s.res_h == 540);
     CHECK(!Parse("MAG_SETTINGS 1\nresolution 961x540\n", &s) && strstr(MagSettingsError(), "resolution"));
     CHECK(!Parse("MAG_SETTINGS 1\nresolution 960x540\nresolution 960x540\n", &s) && strstr(MagSettingsError(), ":3"));
     CHECK(!Parse("MAG_SETTINGS 1\nresolution 100x100\n", &s));
     CHECK(!Parse("MAG_SETTINGS 1\nresolution 960x540x2\n", &s));
     CHECK(!Parse("MAG_SETTINGS 1\nresolution 960x540\nextends settings/x.mag\n", &s));}
    // 4) extends zinciri: ilk ayar dosyasinda yoksa ebeveyninden (listede olmayan yol da olur).
    CHECK(Put(folder, L"settings\\base.mag", "MAG_SETTINGS 1\nresolution 480x270\n"));
    CHECK(Put(folder, L"settings\\game.mag", "MAG_SETTINGS 1\nextends settings/base.mag\nwalk_speed 120\n"));
    CHECK(Engine_ProjectResolution(&w, &h) && w == 480 && h == 270);
    // Okuma oyunun hata kanalina iz birakmaz; bozuk ayar: yok sayilir.
    CHECK(Put(folder, L"settings\\game.mag", "MAG_SETTINGS 1\nresolution 7x7\n"));
    mag_settings_error[0] = 0;
    w = h = 5;
    CHECK(!Engine_ProjectResolution(&w, &h) && w == 5 && h == 5 && !mag_settings_error[0]);
    // 5) Motor bu boyutta baslar: dunya ve gorunum olcusu; cizim ayni boyda tampon ister.
    CHECK(Put(folder, L"settings\\game.mag", "MAG_SETTINGS 1\nresolution 960x540\n"));
    CHECK(EdGameResolution(&w, &h) && w == 960 && h == 540);
    CHECK(Engine_Start(w, h) && Engine_Step(NULL) && mag_view_w == 960 && mag_view_h == 540);
    {static u32 px[960 * 540]; GameOffscreenBuffer b = {px, 960, 540, 960 * 4}; CHECK(Engine_Draw(&b));
     static u32 big[1280 * 720]; GameOffscreenBuffer b2 = {big, 1280, 720, 1280 * 4}; CHECK(!Engine_Draw(&b2));}
    // 6) Pencereye tam kat: 1920x1080 ekranda 2 kat, kenar yok; 1366x768'de 1 kat, ortada.
    {int v[4]; mag_view_upscale = 1; Engine_ViewRect(1920, 1080, 960, 540, v); CHECK(v[0] == 0 && v[1] == 0 && v[2] == 1920 && v[3] == 1080);
     Engine_ViewRect(1366, 768, 960, 540, v); CHECK(v[2] == 960 && v[3] == 540 && v[0] == 203 && v[1] == 114); mag_view_upscale = 0;}
    // 7) Onizleme: "Oyun" boyunda baslar.
    sh_pv.size = 0;
    sh_pv.mode = SH_PV_GAME;
    CHECK(ShPvStart() && sh_pv.frame.width == 960 && sh_pv.frame.height == 540);
    ShPvStop();
    printf("resolution_tests: %d checks passed\n", checks);
    return 0;
}
