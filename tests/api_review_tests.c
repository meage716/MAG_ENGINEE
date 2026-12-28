// Asama 23.1: API gozden gecirme denetimi. Kaldirilan ya da degisen API'nin eski kullanimi derslerde, orneklerde, demo
// betiklerinde ve oyun kodunda kalmasin:
//   - kaldirilan adlar: PixelScale (Set(PLAYER, SCALE)), UIScaleValue (UIScaleLevel);
//   - hazir adlar sabit: Particles("..") / RoomTransition("..") yerine PARTICLES_* / TRANSITION_*;
//   - kodda sureler milisaniye, oranlar yuzde: RoomFade, Chase, MiniTime, Particles suresi ve Vignette, Grain, ColorGrade,
//     Darkness, Tension kesirli sayi almaz.
// Depo koku calisma klasorunden yukari dogru aranir (paralel testler build\jobs\<test>\<yapi> icinde calisir).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static char root[MAX_PATH];
static bool FindRoot(void) {
    if(!GetCurrentDirectoryA(MAX_PATH,root)) return false;
    for(int up=0;up<8;++up) { char probe[MAX_PATH]; sprintf_s(probe,sizeof(probe),"%s\\api\\catalog.inc",root); if(GetFileAttributesA(probe)!=INVALID_FILE_ATTRIBUTES) return true;
        char* slash=strrchr(root,'\\'); if(!slash) return false; *slash=0; }
    return false;
}
// Bir argumanin metni (0'dan sayilir) kesirli sayi iceriyor mu: rakam '.' rakam ya da sayidan sonra 'f'.
static bool Fractional(const char* call,int arg) {
    const char* p=strchr(call,'('); if(!p) return false; ++p; int depth=0,index=0; const char* start=p;
    for(;*p;++p) { if(*p=='(') ++depth; else if(*p==')') { if(!depth) break; --depth; } else if(*p==',' && !depth) { if(index==arg) break; ++index; start=p+1; } }
    if(index!=arg) return false;
    for(const char* q=start;q<p;++q) { if(*q=='.' && q>start && q[-1]>='0' && q[-1]<='9' && q[1]>='0' && q[1]<='9') return true; if(*q=='f' && q>start && q[-1]>='0' && q[-1]<='9') return true; }
    return false;
}
static int bad;
static void Scan(const char* path) {
    FILE* f=NULL; if(fopen_s(&f,path,"rb") || !f) return; static char text[1<<20]; size_t n=fread(text,1,sizeof(text)-1,f); fclose(f); text[n]=0;
    static const char* removed[]={"PixelScale(","UIScaleValue(","Particles(\"","RoomTransition(\""};
    static const struct { const char* name; int arg; } numeric[]={{"RoomFade(",0},{"Chase(",1},{"MiniTime(",1},{"Particles(",3},{"Vignette(",0},{"Grain(",0},{"ColorGrade(",1},{"Darkness(",0},{"Tension(",0}};
    int line=1;
    for(char* p=text;*p;++p) {
        if(*p=='\n') { ++line; continue; }
        for(size_t k=0;k<sizeof(removed)/sizeof(removed[0]);++k) if(!strncmp(p,removed[k],strlen(removed[k])) && (p==text || !(isalnum((unsigned char)p[-1]) || p[-1]=='_'))) { fprintf(stderr,"%s:%d: old API %s\n",path,line,removed[k]); ++bad; }
        for(size_t k=0;k<sizeof(numeric)/sizeof(numeric[0]);++k) { size_t len=strlen(numeric[k].name);
            if(!strncmp(p,numeric[k].name,len) && (p==text || !(isalnum((unsigned char)p[-1]) || p[-1]=='_')) && Fractional(p,numeric[k].arg)) { fprintf(stderr,"%s:%d: %s takes integer milliseconds or percent\n",path,line,numeric[k].name); ++bad; } }
    }
}
static int ScanDir(const char* dir,const char* pattern) {
    char query[MAX_PATH]; sprintf_s(query,sizeof(query),"%s\\%s\\%s",root,dir,pattern); WIN32_FIND_DATAA d; HANDLE h=FindFirstFileA(query,&d); int count=0;
    if(h==INVALID_HANDLE_VALUE) return 0;
    do { if(!strcmp(d.cFileName,"73-api-kurallari.md")) continue; // goc tablosu eski bicimleri bilerek gosterir
        char path[MAX_PATH]; sprintf_s(path,sizeof(path),"%s\\%s\\%s",root,dir,d.cFileName); Scan(path); ++count; } while(FindNextFileA(h,&d));
    FindClose(h); return count;
}
// Oyun durumu "= (MagTur){0}" ile degil MAG_CLEAR ile sifirlanir (capacity.h): dolgu baytlari copte kalirsa geri sarma ayni oyunu farkli sanir.
static int Unclear(const char* line) {
    static const char* const local[]={"MagHistory)","MagBranchInfo)","MagItemData)","MagSettings)","MagCandidate)"}; // iz ve kayit disi sonuclar
    while(*line==' ') ++line;
    const char* at=strstr(line," = (Mag"); if(!at) return 0;
    if(!strncmp(line,"Mag",3) || !strncmp(line,"static ",7) || !strncmp(line,"const ",6)) return 0; // yerel tanim
    const char* end=strchr(at,')'); if(!end || strncmp(end,"){0};",5)) return 0;
    for(size_t i=0;i<sizeof(local)/sizeof(local[0]);++i) if(!strncmp(at+4,local[i],strlen(local[i]))) return 0;
    return 1;
}
static int ScanClear(void) {
    char query[MAX_PATH]; sprintf_s(query,sizeof(query),"%s\\src\\engine\\core\\*.c",root); WIN32_FIND_DATAA d; HANDLE h=FindFirstFileA(query,&d); int count=0;
    if(h==INVALID_HANDLE_VALUE) return 0;
    do { char path[MAX_PATH]; sprintf_s(path,sizeof(path),"%s\\src\\engine\\core\\%s",root,d.cFileName); FILE* f=NULL; if(fopen_s(&f,path,"rb") || !f) continue;
        static char line[8192]; for(int n=1;fgets(line,sizeof(line),f);++n) if(Unclear(line)) { fprintf(stderr,"%s:%d: use MAG_CLEAR for game state\n",path,n); ++bad; }
        fclose(f); ++count; } while(FindNextFileA(h,&d));
    FindClose(h); return count;
}
int main(void) {
    int checks=0; CHECK(FindRoot());
    CHECK(Unclear("    mag_player_pose = (MagAnimPose){0};") && !Unclear("    MagAnimPose p = (MagAnimPose){0};") && !Unclear("    *info = (MagBranchInfo){0};"));
    CHECK(ScanClear()>50 && bad==0);
    int files=ScanDir("docs\\kullanici","*.md")+ScanDir("examples","*.c")+ScanDir("data","*.magc")+ScanDir("data\\story","*.magc")+ScanDir("src\\game","*.c");
    CHECK(files>=20); // tek kullanici dersi (docs/kullanici/README.md), ornekler, demo betikleri ve oyun kodu
    // Kendi denetimi: kesirli arguman yakalanir, tam sayi gecer.
    CHECK(Fractional("RoomFade(0.3f);",0) && !Fractional("RoomFade(300);",0) && Fractional("Chase(e, 1.5);",1) && !Fractional("Chase(Find(\"a\"), 20000);",1));
    CHECK(bad==0);
    printf("PASS: %d checks; %d lessons, examples, demo scripts and game files use the reviewed API (no removed names, preset constants, integer milliseconds and percents).\n",checks,files);
    return 0;
}
