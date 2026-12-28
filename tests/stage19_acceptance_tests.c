// Asama 19 kabul (27.5e'de kare sayfasina indirildi: iskelet ve piksele pisirme kaldirildi): Aseprite'tan alinan kareli
// karakter (ayak olaylari eklenir) ve ayni sayfanin hizli kopyasi, iki zeminli odadan (tas oda, tahta alan) kapidan
// ikinci odaya yurur. Ayni yuruyus iki kez kare kare ayni mantiksal kareleri ve olaylari (adim sesleri, zemin,
// ON_FOOTSTEP) uretir; hizli kopya farkli adim zamanlari verir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError());return 1;}}while(0)
static wchar_t root[1100];
static bool Put(const char* file,const char* text){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static bool Copy(const wchar_t* from,const char* to){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,to);for(wchar_t* c=path;*c;++c)if(*c==L'/')*c=L'\\';return CopyFileW(from,path,FALSE)!=0;}
static bool Dir(const char* name){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,name);return CreateDirectoryW(path,NULL)!=0;}
static bool Main(const char* anim){char text[512];snprintf(text,sizeof(text),"event Step() { Add(GAME, STEPS, 1); }\nvoid Start() { PlayerAnimation(\"%s\"); Room(ROOM_YARD); On(PLAYER, ON_FOOTSTEP, Step); }\nvoid Game() { PlayerControl(); }\n",anim);return Put("main.magc",text);}
// Bir yuruyus: tas/tahta odadan kapidan ikinci odaya. Kayit: her adimdaki durum+kare, adim sesleri (adim, ses), oda.
typedef struct { int frames[900],count,sounds,wood,stone,room_tick,steps; char sound[64][24]; int sound_tick[64]; } WalkRun;
static bool RunWalk(const char* anim,WalkRun* w){
    memset(w,0,sizeof(*w));if(!Main(anim))return false;MagDataSession(false);if(!EdOpenRoom(EdFindAsset("@room.yard"))||!EdPlay(1280,720)||!Engine_Start(1280,720))return false;
    int yard=Here();uint64_t seen=mag_audio.serial;
    for(int t=0;t<900;++t){GameInput in={0};in.d.is_down=true;if(!w->room_tick&&Here()==yard&&mag_player.x+mag_player.width>=1520){in.d.is_down=false;in.e.is_down=in.e.pressed=(t%2)==0;} // kapinin onunde: kullan
        if(!Engine_Step(&in))return false;w->frames[w->count++]=mag_player_pose.state*100+mag_player_pose.frame;
        if(!w->room_tick&&Here()!=yard)w->room_tick=t;
        for(int v=0;v<MAG_VOICE_LIMIT;++v){const MagVoice* voice=&mag_audio.voices[v];if(!voice->file[0]||voice->serial<=seen)continue;
            if(w->sounds<64){strncpy_s(w->sound[w->sounds],24,strstr(voice->file,"step_")?strstr(voice->file,"step_"):voice->file,_TRUNCATE);w->sound_tick[w->sounds]=t;}++w->sounds;
            if(strstr(voice->file,"wood"))++w->wood;else if(strstr(voice->file,"stone"))++w->stone;}
        seen=mag_audio.serial;}
    w->steps=(int)Get(GAME,MagGameValueId("steps"));EdStop();return true;
}
static bool Same(const WalkRun* a,const WalkRun* b){if(a->count!=b->count||a->sounds!=b->sounds||a->room_tick!=b->room_tick||a->steps!=b->steps)return false;
    for(int i=0;i<a->count;++i)if(a->frames[i]!=b->frames[i])return false;for(int i=0;i<a->sounds&&i<64;++i)if(a->sound_tick[i]!=b->sound_tick[i]||strcmp(a->sound[i],b->sound[i]))return false;return true;}
int main(void){
    int checks=0;wchar_t base[1024],manifest[1200],walker[1024],wood[1024],stone[1024];CHECK(GetTempPathW(1024,base)>0);
    CHECK(GetFullPathNameW(L"examples\\aseprite\\walker.aseprite",1024,walker,NULL));
    CHECK(GetFullPathNameW(L"tests\\fixtures\\step_wood.ogg",1024,wood,NULL)&&GetFullPathNameW(L"tests\\fixtures\\step_stone.ogg",1024,stone,NULL));
    swprintf_s(root,1100,L"%lsmag-stage19-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL)&&Dir("rooms")&&Dir("audio"));
    CHECK(Copy(wood,"audio/step_wood.ogg")&&Copy(stone,"audio/step_stone.ogg"));
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.yard rooms/yard.mag\nroom room.hall rooms/hall.mag\nsound sound.step_wood audio/step_wood.ogg\nsound sound.step_stone audio/step_stone.ogg\n"
                           "script script.main main.magc\nvalue steps\nfootstep stone @sound.step_stone\nfootstep wood @sound.step_wood\n"));
    CHECK(Put("rooms/yard.mag","MAG_LAYOUT 1\nfloor stone\nwalls\nroom 1600 900 223344 200 420\narea planks 40 40 760 820 floor wood\ndoor right 420 @room.hall\n"));
    CHECK(Put("rooms/hall.mag","MAG_LAYOUT 1\nfloor wood\nwalls\nroom 1200 700 332244 120 340\ndoor left 340 @room.yard\n")&&Main("@anim.knight"));
    swprintf_s(manifest,1200,L"%ls\\project.mag",root);CHECK(EdOpenProject(manifest));
    // Kareli karakter (Aseprite etiketleri klip), yuruyuse iki ayak olayi; hizli kopya (yuruyus 2 kat fps).
    int knight=EdImportAseprite(walker,"knight");CHECK(knight>=0);
    static char text[EX_BYTES];static MagAnimSet set;char sheet[256];
    {wchar_t path[1024];CHECK(MagEditorAssetPath(ed.project.entries[knight].file,path,1024)&&EdRead(path,text,sizeof(text)));
     static char copy[EX_BYTES];strcpy_s(copy,sizeof(copy),text);CHECK(MagParseAnim(copy,&set,sheet)&&set.clips[MAG_ANIM_WALK].defined&&set.clips[MAG_ANIM_WALK].count>=2);
     char ev[96];snprintf(ev,sizeof(ev),"event walk 0 1\nevent walk %d 2\n",set.clips[MAG_ANIM_WALK].count/2);strcat_s(text,sizeof(text),ev);CHECK(EdWriteText(path,text));}
    int giant=EdRegisterContent(MAG_CONTENT_ANIMATION,"anim.giant","animations/giant.animag",text,NULL);CHECK(giant>=0);
    CHECK(EdAnimClipEdit(giant,"walk","walk",set.clips[MAG_ANIM_WALK].fps*2,1));
    // Ayni yuruyus iki kez: ayni mantiksal kareler ve olaylar; hizli kopya farkli.
    static WalkRun walk_a,walk_b,walk_g;
    CHECK(RunWalk("@anim.knight",&walk_a)&&RunWalk("@anim.knight",&walk_b)&&RunWalk("@anim.giant",&walk_g));
    printf("knight: %d steps (stone %d, wood %d), door at %d; fast copy: %d steps (stone %d, wood %d), door at %d\n",walk_a.steps,walk_a.stone,walk_a.wood,walk_a.room_tick,walk_g.steps,walk_g.stone,walk_g.wood,walk_g.room_tick);
    CHECK(Same(&walk_a,&walk_b));
    CHECK(walk_a.room_tick>0&&walk_g.room_tick>0&&walk_a.wood>=2&&walk_a.stone>=2&&walk_g.wood>=2&&walk_g.stone>=2&&walk_a.steps==walk_a.sounds&&walk_g.steps==walk_g.sounds);
    CHECK(walk_g.sounds!=walk_a.sounds||walk_g.sound_tick[1]!=walk_a.sound_tick[1]); // hizli kopya farkli adim
    ed.links_stale=true;EdRefreshLinks();CHECK(ed_problem_errors==0);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; stage 19 acceptance: Aseprite sheet character with footstep events, two floors and a door, repeated runs identical in frames and events, faster copy steps differently.\n",checks);
    return 0;
}
