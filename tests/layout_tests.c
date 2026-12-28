#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
// Test kullanicinin data/rooms/office.mag dosyasina bagli degil: ayni icerikte kendi fikstur odasini yazar ve siler.
#define OFFICE "rooms/layout_office_fixture.mag"
static const char office_text[]="MAG_LAYOUT 1\ntitle MAG / OFIS\nwalls\nposition 0 0\nroom 2400 1200 222B32 180 320\n"
    "prop desk 430 330 180 50 D9E2EF\nprop cabinet 840 250 90 40 D9E2EF\nprop cart 650 850 70 30 D9E2EF\n"
    "sprite desk @image.desk\nsprite cabinet @image.cabinet\nset cart speed 180\non desk use ReadDesk\non cabinet use OpenCabinet\n"
    "door right 600 @room.hall use ExitDoor\narea service_zone 350 800 220 160 enter CartGo exit CartBack\n";
static bool OfficeFixture(bool write) {
    wchar_t path[1024]; DWORD length=GetModuleFileNameW(NULL,path,1024); if(!length || length>=1024) return false;
    wchar_t* slash=wcsrchr(path,L'\\'); if(!slash) return false; slash[1]=0;
    if(wcscat_s(path,1024,L"data\\rooms\\layout_office_fixture.mag")) return false;
    if(!write) return DeleteFileW(path)!=0;
    FILE* file=NULL; if(_wfopen_s(&file,path,L"wb") || !file) return false;
    bool ok=fwrite(office_text,1,sizeof(office_text)-1,file)==sizeof(office_text)-1; return fclose(file)==0 && ok;
}
static bool loaded;
static void OfficeTest(void) { loaded=MagRoomLayout(OFFICE); }
void Start(void) { MagRoomFn(OfficeTest); }
void Game(void) { }
static bool Parse(const char* input,MagLayout* layout) {
    char text[32768];
    strcpy_s(text,sizeof(text),input);
    return MagParseLayout(text,layout);
}
// Gecici fixture sadece test exe'sinin data klasorunde yaratilir ve silinir.
static bool LoadFixture(const char* text,bool* loaded_out) {
    wchar_t folder[1024],path[1024]; char name[256];
    DWORD length=GetModuleFileNameW(NULL,folder,1024);
    if(!length || length>=1024) return false;
    wchar_t* slash=wcsrchr(folder,L'\\');
    if(!slash) return false;
    slash[1]=0;
    if(wcscat_s(folder,1024,L"data") || !GetTempFileNameW(folder,L"mag",0,path)) return false;
    FILE* file=NULL; bool ok=false;
    if(!_wfopen_s(&file,path,L"wb") && file) {
        size_t bytes=strlen(text);
        ok=fwrite(text,1,bytes,file)==bytes;
        if(fclose(file)) ok=false;
    }
    wchar_t* base=wcsrchr(path,L'\\');
    if(ok && base && WideCharToMultiByte(CP_UTF8,0,base+1,-1,name,256,NULL,NULL))
        *loaded_out=MagRoomLayout(name);
    else ok=false;
    if(!DeleteFileW(path)) ok=false;
    return ok;
}
int main(void) {
    if (!OfficeFixture(true) || !Project("project.mag")) return 1;
    int checks=0;
    static u32 pixels[1280*720];
    GameOffscreenBuffer buffer={pixels,1280,720,1280*4}; GameInput input={0};
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(loaded);
    CHECK(mag_world_w==2400 && mag_world_h==1200 && MagBackground()==0x222B32);
    CHECK(MagPlayerX()==180 && MagPlayerY()==320);
    CHECK(MagObjectIndex(Find("desk"))==0 && MagObjectIndex(Find("cabinet"))==1);
    CHECK(mag_props[MagObjectIndex(Find("desk"))].x==430 && mag_props[1].w==90);
    CHECK(Find("missing")==-1 && MagLayoutError()[0]);
    CHECK(!MagRoomLayout(OFFICE) && mag_prop_count==3);
    MagLayout parsed;
    CHECK(Parse("# hello\r\nMAG_LAYOUT 1\r\nroom 1000 900 ABCDEF 10 20\r\nprop cabinet 50 60 20 10 FF0000\nprop desk 100 100 30 20 000000",&parsed));
    CHECK(parsed.count==2 && parsed.background==0xABCDEF && !strcmp(parsed.props[1].name,"desk"));
    CHECK(!Parse("MAG_LAYOUT 2\nroom 100 100 0 0 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nroom 100 100 0 0 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0 extra",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nprop a 1 1 1 1 0\nprop a 2 2 1 1 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nprop a 95 1 10 1 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nprop a -1 1 1 1 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 1000000 0 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 99999999999999999 100 0 0 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100x 100 0 0 0",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nunknown 1",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1",&parsed));
    char data[32];
    CHECK(!MagReadDataText("../office.mag",data,sizeof(data)));
    CHECK(!MagReadDataText(OFFICE,data,sizeof(data))); // kapasite asimi
    CHECK(!MagReadDataText("rooms/missing.mag",data,sizeof(data)));
    MagResetPackages(1280,720); mag_room_building=true;
    CHECK(!MagRoomLayout("rooms/missing.mag") && mag_prop_count==0 && !mag_player.active && mag_world_w==1280);
    CHECK(MagRoomLayout(OFFICE)); // basarisiz yuklemeden sonra yeniden dene
    CHECK(MagObjectIndex(Find("desk"))==0);
    MagResetPackages(1280,720);
    CHECK(Find("desk")==-1); // oda kimlikleri eski odaya sizmaz
    mag_room_building=true;
    bool fixture_loaded=true;
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 10 20\nprop a 100 100 20 20 FF0000\nbroken",&fixture_loaded));
    CHECK(!fixture_loaded && mag_world_w==1280 && mag_prop_count==0 && !mag_player.active);
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 10 20\nprop a 10 50 30 20 FF0000",&fixture_loaded));
    CHECK(!fixture_loaded && mag_prop_count==0 && MagBackground()==0x111111);
    RoomWalls();
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 10 20",&fixture_loaded));
    CHECK(!fixture_loaded && !mag_player.active); // duvarin icinde spawn
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 100 200\nprop cabinet 300 300 20 20 FF0000\nprop desk 400 400 30 20 000000",&fixture_loaded));
    CHECK(fixture_loaded && MagObjectIndex(Find("desk"))==1 && MagObjectIndex(Find("cabinet"))==0);
    CHECK(MagBackground()==0xABCDEF && mag_props[0].color==0xFF0000 && MagPlayerY()==200);
    MagResetPackages(1280,720);
    mag_room_building=true;
    CHECK(MagPlayerScale(8));
    CHECK(MagRoomLayout(OFFICE)); // olcege gore dogrulanan spawn
    CHECK(mag_props[MagObjectIndex(Find("desk"))].image>=0);
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nsprite missing sprites/desk.png",&parsed));
    CHECK(!Parse("MAG_LAYOUT 1\nroom 100 100 0 0 0\nprop a 80 80 10 10 0\nsprite a a.png\nsprite a b.png",&parsed));
    MagResetPackages(1280,720); mag_room_building=true;
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 100 200\nprop a 300 300 20 20 FF0000\nsprite a absent-layout-image.png",&fixture_loaded));
    CHECK(!fixture_loaded && mag_prop_count==0 && !mag_player.active && mag_world_w==1280);
    MagDataSession(true);
    CHECK(LoadFixture("MAG_LAYOUT 1\nroom 1000 900 ABCDEF 100 200",&fixture_loaded));
    CHECK(fixture_loaded && mag_data_count==1);
    char cached_name[256],cached_text[32768];
    strcpy_s(cached_name,sizeof(cached_name),mag_data_cache[0].name);
    CHECK(MagReadDataText(cached_name,cached_text,sizeof(cached_text))); // fixture diskten silindi
    CHECK(strstr(cached_text,"ABCDEF")!=NULL);
    MagDataSession(false);
    CHECK(!MagReadDataText(cached_name,cached_text,sizeof(cached_text)));
    CHECK(OfficeFixture(false));
    printf("PASS: %d checks; layout data, named props, parser rejection and load lifecycle.\n",checks);
    return 0;
}
