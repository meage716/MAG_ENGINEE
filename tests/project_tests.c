#include "test_runtime.h"
#include "../tools/project_validation.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
void Start(void) { }
void Game(void) { }
static bool Parse(const char* source,MagProject* result) {
    static char text[400000]; strcpy_s(text,sizeof(text),source); return MagParseProject(text,result); // 27.3: 4096 icerik
}
static bool Fixture(wchar_t* path,char* name,const char* text) {
    wchar_t folder[1024]; DWORD n=GetModuleFileNameW(NULL,folder,1024);
    if(!n || n>=1024) return false;
    wchar_t* slash=wcsrchr(folder,L'\\'); if(!slash) return false; slash[1]=0;
    if(wcscat_s(folder,1024,L"data") || !GetTempFileNameW(folder,L"prj",0,path)) return false;
    if(!WideCharToMultiByte(CP_UTF8,0,wcsrchr(path,L'\\')+1,-1,name,256,NULL,NULL)) return false;
    FILE* file=NULL; if(_wfopen_s(&file,path,L"wb") || !file) return false;
    bool ok=fwrite(text,1,strlen(text),file)==strlen(text); return fclose(file)==0 && ok;
}
int main(void) {
    int checks=0; CHECK(Project("project.mag"));
    static MagProject original,candidate; original=mag_project;
    CHECK(MagFindContent("ui.editor_panel")>=0 && !strcmp(MagContentPath("@ui.editor_panel",MAG_CONTENT_SCRIPT),"ui/editor_panel.magc"));
    CHECK(!strcmp(MagContentPath("@room.office",MAG_CONTENT_ROOM),"rooms/office.mag"));
    CHECK(MagContentPath("@room.office",MAG_CONTENT_ITEM)==NULL && strstr(MagProjectError(),"wrong content type"));
    CHECK(MagContentPath("@room.missing",MAG_CONTENT_ROOM)==NULL && strstr(MagProjectError(),"unknown content id"));
    CHECK(!strcmp(MagContentPath("legacy.mag",MAG_CONTENT_ROOM),"legacy.mag"));
    CHECK(Parse("MAG_PROJECT 1\nroom room.office rooms/hall.mag",&candidate));
    mag_project=candidate;
    CHECK(!strcmp(MagContentPath("@room.office",MAG_CONTENT_ROOM),"rooms/hall.mag"));
    mag_project=original;
    const char* invalid[]={"MAG_PROJECT 2\nroom a rooms/a.mag", "MAG_PROJECT 1", "MAG_PROJECT 1\nroom a rooms/a.mag\nitem a items/b.mag",
        "MAG_PROJECT 1\nroom a rooms/a.mag\nroom b ROOMS/A.mag", "MAG_PROJECT 1\nroom A rooms/a.mag",
        "MAG_PROJECT 1\nroom a ../a.mag", "MAG_PROJECT 1\nroom a /a.mag", "MAG_PROJECT 1\nimage a a.mag",
        "MAG_PROJECT 1\nother a a.mag", "MAG_PROJECT 1\nroom a ./a.mag", "MAG_PROJECT 1\nroom a a.mag extra"};
    for(int i=0;i<11;++i) CHECK(!Parse(invalid[i],&candidate));
    static char large[300000]="MAG_PROJECT 1\n"; char line[100];
    for(int i=0;i<MAG_CONTENT_LIMIT;++i) { sprintf_s(line,sizeof(line),"room r%d rooms/r%d.mag\n",i,i); strcat_s(large,sizeof(large),line); }
    CHECK(Parse(large,&candidate) && candidate.count==MAG_CONTENT_LIMIT && MAG_CONTENT_LIMIT==4096);
    strcat_s(large,sizeof(large),"room overflow rooms/overflow.mag\n"); CHECK(!Parse(large,&candidate));
    wchar_t path[1024]; char name[256];
    CHECK(Fixture(path,name,"MAG_PROJECT 9"));
    CHECK(!Project(name) && !memcmp(&original,&mag_project,sizeof(original)));
    CHECK(DeleteFileW(path));
    CHECK(!Project("missing-project.mag") && mag_project.count==original.count);
    MagResetPackages(1280,720); CHECK(Project("project.mag"));
    CHECK(Settings("@settings.game") && mag_player.walk_speed==180);
    CHECK(ItemData(0,"@item.battery") && MagTakeItem(0) && ItemCount(0)==1);
    CHECK(!ItemData(0,"@room.office") && ItemCount(0)==1 && !strcmp(mag_items[0].name,"PIL"));
    CHECK(PlayerAnimation("@anim.hero"));
    CHECK(Player(100,100) && !Project("project.mag") && mag_project.count==original.count);
    MagResetPackages(1280,720); CHECK(Project("project.mag"));
    FILE* report=NULL; CHECK(!tmpfile_s(&report) && report);
    static MagProjectReport result;
    CHECK(MagCheckProject(&result,report) && result.errors==0 && result.warnings==0 && result.links==30);
    bool affected[MAG_CONTENT_LIMIT];
    CHECK(MagProjectImpact(&result,MagFindContent("quest.base"),affected)==3 && affected[MagFindContent("scenario.delivery")]); int image=MagFindContent("image.desk");
    CHECK(MagProjectImpact(&result,image,affected)==3 && affected[MagFindContent("room.office")] && affected[MagFindContent("room.hall")] && affected[MagFindContent("room.arena")]); // kapilar odalari baglar
    // Dolayli baglilik ve dongude biten etki sorgusu.
    MagReportUse(&result,MagFindContent("settings.calm"),MagFindContent("room.office"));
    CHECK(MagProjectImpact(&result,image,affected)==4 && affected[MagFindContent("settings.calm")]);
    MagReportUse(&result,image,MagFindContent("settings.calm"));
    CHECK(MagProjectImpact(&result,image,affected)==4);
    // Bir raporda birden fazla kirik dosya; oyun durumu degismez.
    int room=MagFindContent("room.office"),item=MagFindContent("item.note");
    strcpy_s(mag_project.entries[room].file,256,"rooms/missing.mag");
    strcpy_s(mag_project.entries[item].file,256,"items/missing.mag");
    CHECK(!MagCheckProject(&result,report) && result.errors>=2);
    mag_project=original;
    CHECK(Fixture(path,name,"MAG_ITEM 1\nname BROKEN\nicon @room.office"));
    strcpy_s(mag_project.entries[item].file,256,name);
    CHECK(!MagCheckProject(&result,report) && result.errors==1);
    CHECK(DeleteFileW(path)); mag_project=original;
    CHECK(Fixture(path,name,"MAG_SETTINGS 1\nextends @settings.game"));
    strcpy_s(mag_project.entries[MagFindContent("settings.game")].file,256,name);
    CHECK(!MagCheckProject(&result,report) && result.errors>=1);
    CHECK(DeleteFileW(path)); mag_project=original;
    CHECK(Fixture(path,name,"MAG_ANIM 1\nsheet @image.hero 16 24\nclip idle 1000 0 1 4 loop"));
    strcpy_s(mag_project.entries[MagFindContent("anim.hero")].file,256,name);
    CHECK(!MagCheckProject(&result,report) && result.errors==1);
    CHECK(DeleteFileW(path)); mag_project=original;
    CHECK(!fclose(report));
    printf("PASS: %d checks; stable ids, typed links, atomic manifests, content validation and impact graph.\n",checks);
    return 0;
}
