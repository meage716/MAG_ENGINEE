// Asama 18 kabul: bilerek bozulmus uc ornek otomatik bulunur. Ulasilamayan diyalog dugumu ve kilitli odada kalan anahtar
// oyun calistirilmadan (Sorunlar paneli / project_check) dosya:satir ile; iki kez verilen odul botlarla, ilk ihlal aninda
// yazilan hata paketiyle: paket yuklenince oyun ihlal anindadir.
#include "../src/editor/editor_runtime.h"
#include "../tools/bot_core.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static wchar_t root[1100],data[1200];
static bool Put(const char* file,const char* text){
    wchar_t path[1400];if(swprintf_s(path,1400,L"%ls\\%hs",data,file)<0)return false;for(wchar_t* c=path;*c;++c)if(*c==L'/')*c=L'\\';
    wchar_t dir[1400];wcscpy_s(dir,1400,path);wchar_t* slash=wcsrchr(dir,L'\\');if(slash){*slash=0;CreateDirectoryW(dir,NULL);}
    FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;
}
static const EdProblem* Problem(const char* text){for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,text))return &ed_problems[i];return NULL;}
static u32 pixels[16];static GameOffscreenBuffer buffer={pixels,4,4,16};
static int Pump(void){for(int i=0;i<30000&&SaveBusy();++i){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
int main(void){
    int checks=0;wchar_t base[1024],manifest[1300];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1100,L"%lsmag-stage18-%lu",base,GetCurrentProcessId());swprintf_s(data,1200,L"%ls\\data",root);CHECK(CreateDirectoryW(root,NULL)&&CreateDirectoryW(data,NULL));
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.hall rooms/hall.mag\nroom room.vault rooms/vault.mag\nitem item.coin items/coin.mag\nitem item.vault_key items/vault_key.mag\n"
                           "character character.clerk story/clerk.mag\ndialogue dialogue.clerk story/clerk_talk.mag\nscript script.main main.magc\n"));
    // Bozuk 1: anahtar yalniz kendi kilidinin arkasinda (vault). Bozuk 3: sandik her kullanimda para verir.
    CHECK(Put("rooms/hall.mag","MAG_LAYOUT 1\nwalls\nroom 1200 700 223344 200 340\nprop chest 360 330 60 24 AABBCC\non chest use GiveCoin\ndoor right 350 @room.vault lock @item.vault_key\n"));
    CHECK(Put("rooms/vault.mag","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 120 300\nprop safe 400 300 60 24 AABBCC\non safe use GiveKey\ndoor left 300 @room.hall\n"));
    CHECK(Put("items/coin.mag","MAG_ITEM 1\nname PARA\ngroup general\ndescription PARLAK\n")&&Put("items/vault_key.mag","MAG_ITEM 1\nname KASA ANAHTARI\ngroup key\ndescription KASAYI ACAR\n"));
    // Bozuk 2: 'secret' dugumune hicbir yol yok.
    CHECK(Put("story/clerk.mag","MAG_CHARACTER 1\nname|Memur\n"));
    CHECK(Put("story/clerk_talk.mag","MAG_DIALOGUE 1\nid|0\nspeaker|@character.clerk\nentry|start\nnode|start|end|Merhaba.\nnode|secret|end|Gizli.\nchoice|start|bye|Hosca kal.|end|repeat|show|all|required\n"));
    CHECK(Put("main.magc","event GiveCoin() { AddItem(ITEM_COIN, 1); }\nevent GiveKey() { AddItem(ITEM_VAULT_KEY, 1); }\nvoid Start() { Room(ROOM_HALL); }\n"
                         "void Game() { PlayerControl(); Expect(ItemCount(ITEM_COIN) <= 1, \"PARA EN FAZLA BIR KEZ\"); }\n"));
    swprintf_s(manifest,1300,L"%ls\\project.mag",data);CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));
    // Statik: Sorunlar paneli (project_check ile ayni) iki hatayi dosya ve satirla verir.
    ed.links_stale=true;EdRefreshLinks();
    {const EdProblem* p=Problem("softlock: key @item.vault_key");CHECK(p&&p->error&&!strcmp(p->file,"rooms/hall.mag")&&p->line==6&&strstr(p->text,"only in @room.vault (rooms/vault.mag:5 safe use -> GiveKey)"));}
    {const EdProblem* p=Problem("node 'secret' is never reached");CHECK(p&&p->error&&!strcmp(p->file,"story/clerk_talk.mag")&&p->line==6);}
    // Calisma ani: botlar parayi iki kez alir; Expect ihlali tohum ve adimla.
    CHECK(EdPlay(1280,720)&&!Error()[0]);BotResult r={0};uint64_t found=0;
    for(uint64_t seed=1;seed<=30&&!found;++seed){CHECK(BotTrial(seed,3600,0,&r,NULL,NULL));if(r.findings){CHECK(!strcmp(r.finding.kind,"expect")&&strstr(r.finding.message,"PARA EN FAZLA BIR KEZ"));found=seed;}}
    CHECK(found);int step=r.finding.step;
    // Yeniden oynatma: ayni tohum ayni adim; bulgu aninda hata paketi; paket yuklenince oyun ihlal anindadir.
    CHECK(BotTrial(found,3600,0,&r,"stage18",Pump)&&r.findings&&r.finding.step==step);
    CHECK(BotTrial(found,1,0,&r,NULL,NULL)&&ItemCount(0)==0); // oyun bastan: yukleme gercekten durumu geri getirmeli
    CHECK(LoadGame("stage18")&&Pump());CHECK(ItemCount(0)==2&&Here()==EdRoomHandle(0));
    EdStop();
    {wchar_t path[1024];DWORD n=GetModuleFileNameW(NULL,path,1024);CHECK(n&&n<1024);wchar_t* slash=wcsrchr(path,L'\\');CHECK(slash);slash[1]=0;CHECK(!wcscat_s(path,1024,L"saves\\stage18.magsave"));DeleteFileW(path);}
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; stage 18 acceptance: unreachable node and key behind its own lock (file:line), double reward by bots (seed %llu, step %d) reopened at the violation from its bug package.\n",checks,(unsigned long long)found,step);
    return 0;
}
