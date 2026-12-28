#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
void Start(void) { Settings("settings/game.mag"); }
void Game(void) { }
static bool Parse(const char* source,MagSettings* result) {
    char text[4096]; strcpy_s(text,sizeof(text),source);
    return MagParseSettings(text,"test.mag",result);
}
static bool FixturePath(wchar_t* path,char* name) {
    wchar_t folder[1024]; DWORD n=GetModuleFileNameW(NULL,folder,1024);
    if(!n || n>=1024) return false;
    wchar_t* slash=wcsrchr(folder,L'\\'); if(!slash) return false; slash[1]=0;
    if(wcscat_s(folder,1024,L"data") || !GetTempFileNameW(folder,L"set",0,path)) return false;
    return WideCharToMultiByte(CP_UTF8,0,wcsrchr(path,L'\\')+1,-1,name,256,NULL,NULL)!=0;
}
static bool WriteFixture(const wchar_t* path,const char* text) {
    FILE* file=NULL;
    if(_wfopen_s(&file,path,L"wb") || !file) return false;
    bool ok=fwrite(text,1,strlen(text),file)==strlen(text);
    return fclose(file)==0 && ok;
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; MagSettings parsed;
    MagResetPackages(1280,720); MagDataSession(false);
    CHECK(Settings("settings/game.mag"));
    CHECK(mag_player.walk_speed==180 && mag_player.run_speed==300 && mag_player.height==40);
    CHECK(mag_ui_accent==0xBFA77A && mag_fade_seconds==0.2f && mag_hit_feel==HIT_BALANCED);
    CHECK(Settings("settings/calm.mag"));
    CHECK(mag_player.walk_speed==180 && mag_hit_feel==HIT_SOFT && !mag_hit_camera && mag_ui_accent==0x81B8B0);
    CHECK(Parse("# test\r\nMAG_SETTINGS 1\nplayer_scale 0.25\nplayer_color ffffff\nwalk_speed 0\nrun_speed 10000\nroom_fade 2",&parsed));
    CHECK(parsed.values[MAG_SET_SCALE]==0.25f && parsed.values[MAG_SET_COLOR]==16777215);
    CHECK(!Parse("MAG_SETTINGS 2",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nwalk_speed 20\nwalk_speed 30",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nwalk_speed 20\nextends settings/game.mag",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nextends a\nextends b",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nwalk_speeed 20",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nwalk_speed 20 extra",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nwalk_speed",&parsed));
    CHECK(!Parse("",&parsed));
    const char* invalid[]={"NaN","inf","-1","1e3","1,2","1.",".5","1.1234567","10001","0x10"};
    for(int i=0;i<10;++i) { f32 value=0; CHECK(!MagSettingValue(MAG_SET_WALK,invalid[i],&value)); }
    CHECK(!Parse("MAG_SETTINGS 1\nplayer_scale 0.24",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nplayer_color FFFFFG",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nui_accent 0x123456",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nhit_camera 2",&parsed));
    CHECK(!Parse("MAG_SETTINGS 1\nhit_feel giant",&parsed));
    CHECK(!Settings(NULL) && MagSettingsError()[0]);
    CHECK(!Settings("../settings/game.mag"));
    CHECK(!Settings("settings/missing.mag") && mag_hit_feel==HIT_SOFT);
    wchar_t path[1024]; char name[256],text[1024];
    CHECK(FixturePath(path,name));
    CHECK(WriteFixture(path,"MAG_SETTINGS 1\nwalk_speed 999\nui_accent INVALID"));
    CHECK(!Settings(name) && mag_player.walk_speed==180 && mag_ui_accent==0x81B8B0);
    CHECK(strstr(MagSettingsError(),":3")!=NULL);
    sprintf_s(text,sizeof(text),"MAG_SETTINGS 1\nextends %s\nwalk_speed 10",name);
    CHECK(WriteFixture(path,text));
    CHECK(!Settings(name) && strstr(MagSettingsError(),"cycle")!=NULL && mag_player.walk_speed==180);
    CHECK(WriteFixture(path,"MAG_SETTINGS 1\nextends settings/missing.mag\nwalk_speed 999"));
    CHECK(!Settings(name) && mag_player.walk_speed==180);
    CHECK(WriteFixture(path,"MAG_SETTINGS 1\nextends settings/calm.mag\nwalk_speed 220\nplayer_color 123456"));
    CHECK(Settings(name) && mag_player.walk_speed==220 && mag_player.color==0x123456 && !mag_hit_camera);
    const char* chain[8]={0}; MagSettings result={0};
    CHECK(!MagLoadSettings(name,&result,chain,8));
    // Bir zaman oturumu icinde dosya degisikligi replay sonucunu degistirmez.
    MagDataSession(true);
    CHECK(Settings(name) && mag_player.walk_speed==220);
    CHECK(WriteFixture(path,"MAG_SETTINGS 1\nwalk_speed 350"));
    CHECK(Settings(name) && mag_player.walk_speed==220);
    MagDataSession(false);
    CHECK(Settings(name) && mag_player.walk_speed==350);
    CHECK(Player(100,100));
    CHECK(!Settings("settings/game.mag") && mag_player.walk_speed==350);
    MagResetPackages(64,64);
    CHECK(WriteFixture(path,"MAG_SETTINGS 1\nplayer_scale 8\nwalk_speed 777"));
    CHECK(!Settings(name) && mag_player.height==40 && mag_player.walk_speed==240);
    CHECK(DeleteFileW(path));
    CHECK(Settings("settings/game.mag") && !MagSettingsError()[0]);
    printf("PASS: %d checks; settings, inherited profiles, atomic failure and replay content freeze.\n",checks);
    return 0;
}
