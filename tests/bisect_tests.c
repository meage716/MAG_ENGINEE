// Asama 18.4: ikiye bolerek arama (tools/bisect.c). Gecici bir git deposunda testi bozan commit ve commit edilmemis
// degisikliklerden testi bozan dosya otomatik bulunur; calisma agaci degismez.
#define BISECT_LIBRARY
#include "../tools/bisect.c"
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static wchar_t repo[1100];
static bool Write(const char* name,const char* text){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",repo,name);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb")||!f)return false;fputs(text,f);return fclose(f)==0;}
static bool Git(const char* args){char line[600];sprintf_s(line,sizeof(line),"git -c user.name=mag -c user.email=mag@test -c core.autocrlf=false %s",args);return BisectShell(repo,line,NULL,0)==0;}
int main(void){
    int checks=0;char result[700],value[16],message[64];wchar_t base[1024];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(repo,1100,L"%lsmag-bisect-test-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(repo,NULL));
    CHECK(Git("init -q")&&Write("a.txt","a\n")&&Write("b.txt","b\n")&&Write("c.txt","c\n"));
    // 8 commit: value.txt 1..8; test "value 5'ten buyuk degil" 6. commit'te bozulur.
    for(int i=1;i<=8;++i){sprintf_s(value,sizeof(value),"%d\n",i);CHECK(Write("value.txt",value));sprintf_s(message,sizeof(message),"commit -q -am \"deger %d\"",i);CHECK(Git(i==1?"add -A":"status")&&Git(message));if(i==1)CHECK(Git("tag good"));}
    const char* test="findstr /r /x \"[1-5]\" value.txt >nul";
    bool found=BisectCommits(repo,"good","HEAD",test,result,sizeof(result));if(!found)fprintf(stderr,"result: %s\n",result);CHECK(found);CHECK(strstr(result,"deger 6")!=NULL);
    // Calisma agaci ve dal yerinde: bisect gecici worktree'de.
    {char head[128];CHECK(BisectShell(repo,"git log -1 --format=%s",head,sizeof(head))==0&&strstr(head,"deger 8"));CHECK(BisectShell(repo,"git worktree list",head,sizeof(head))==0&&!strstr(head,"mag-bisect-commits"));}
    // Iyi commit zaten bozuksa aciklayici sonuc.
    CHECK(!BisectCommits(repo,"HEAD~1","HEAD",test,result,sizeof(result))&&strstr(result,"already fails at the good commit"));
    // Icerik: uc dosya degisti (biri yeni), testi bozan c.txt.
    CHECK(Git("checkout -q HEAD~3"));
    CHECK(Write("a.txt","a2\n")&&Write("c.txt","bad\n")&&Write("new.txt","yeni\n"));
    const char* content="findstr /c:bad c.txt >nul && exit /b 1 || exit /b 0";
    CHECK(BisectContent(repo,content,result,sizeof(result)));CHECK(strstr(result,"c.txt (changed)")!=NULL);
    {char text[64];wchar_t path[1300];swprintf_s(path,1300,L"%ls\\c.txt",repo);FILE* f=NULL;CHECK(!_wfopen_s(&f,path,L"rb")&&f);size_t n=fread(text,1,63,f);text[n]=0;fclose(f);CHECK(!strcmp(text,"bad\n"));}
    // Degisiklikler testi bozmuyorsa: bulunacak bir sey yok.
    CHECK(Write("c.txt","c\n"));CHECK(!BisectContent(repo,content,result,sizeof(result))&&strstr(result,"passes with all changes"));
    {wchar_t from[1110]={0};wcscpy_s(from,1100,repo);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; bisect: first bad commit, unchanged working tree, good-already-bad message, breaking uncommitted file.\n",checks);
    return 0;
}
