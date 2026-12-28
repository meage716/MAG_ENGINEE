// Asama 19.3 kabul: OGG ve kare olaylari. Iki zeminli odada (tas oda, tahta alan) yuruyen oyuncunun ayak kare
// olaylari zemine gore farkli OGG sesini calar ve On(PLAYER, ON_FOOTSTEP, fn) her adimda calisir. OGG kisa ses PCM'e
// acilir; uzun ses akar (akis okuyucu dongude basa sarar, butun cozumle ayni ornekler). Tabloda olmayan zemin reddedilir.
#include "../src/editor/editor_runtime.h"
#include "../tools/bot_core.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,Error());return 1;}}while(0)
static wchar_t root[1100];
static bool Put(const char* file,const char* text){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static bool Copy(const wchar_t* from,const char* to){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,to);for(wchar_t* c=path;*c;++c)if(*c==L'/')*c=L'\\';return CopyFileW(from,path,FALSE)!=0;}
static bool Dir(const char* name){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,name);return CreateDirectoryW(path,NULL)!=0;}
static unsigned char music_file[65536];static short whole[44100*3*2+64],streamed[44100*2*8];
int main(void){
    int checks=0;wchar_t base[1024],manifest[1200],walker[1024],wood[1024],stone[1024],music[1024];CHECK(GetTempPathW(1024,base)>0);
    CHECK(GetFullPathNameW(L"examples\\aseprite\\walker.aseprite",1024,walker,NULL)&&GetFullPathNameW(L"tests\\fixtures\\step_wood.ogg",1024,wood,NULL));
    CHECK(GetFullPathNameW(L"tests\\fixtures\\step_stone.ogg",1024,stone,NULL)&&GetFullPathNameW(L"tests\\fixtures\\music.ogg",1024,music,NULL));
    swprintf_s(root,1100,L"%lsmag-footstep-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL)&&Dir("rooms")&&Dir("audio"));
    CHECK(Copy(wood,"audio/step_wood.ogg")&&Copy(stone,"audio/step_stone.ogg")&&Copy(music,"audio/music.ogg"));
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.yard rooms/yard.mag\nsound sound.step_wood audio/step_wood.ogg\nsound sound.step_stone audio/step_stone.ogg\nsound sound.music audio/music.ogg\n"
                           "script script.main main.magc\nvalue steps\n# Zemin -> adim sesi\nfootstep stone @sound.step_stone\nfootstep wood @sound.step_wood\n"));
    CHECK(Put("rooms/yard.mag","MAG_LAYOUT 1\nfloor stone\nwalls\nroom 1600 900 223344 200 420\narea planks 40 40 760 820 floor wood\n"));
    CHECK(Put("main.magc","event Step() { Add(GAME, STEPS, 1); }\nvoid Start() { PlayerAnimation(\"@anim.walker\"); Room(ROOM_YARD); On(PLAYER, ON_FOOTSTEP, Step); }\nvoid Game() { PlayerControl(); }\n"));
    swprintf_s(manifest,1200,L"%ls\\project.mag",root);CHECK(EdOpenProject(manifest));
    // Animasyon: Aseprite orneginden; yurumenin 1. ve 3. karesi ayak olayi (0 sol, 1 sag).
    int anim=EdImportAseprite(walker,"walker");CHECK(anim>=0&&ExOpen(anim)&&ExEvent(MAG_ANIM_WALK,0,0,false)&&ExEvent(MAG_ANIM_WALK,2,1,false)&&ExSave());ex.active=false;
    // OGG: kisa ses PCM, 48 kHz mono.
    {int k=MagLoadSound("@sound.step_wood");CHECK(k>=0&&!mag_sounds[k].stream&&mag_sounds[k].pcm&&mag_sounds[k].rate==48000&&mag_sounds[k].channels==1&&mag_sounds[k].frames>5000);}
    // Oyun: tahta alandan tas zemine yuru.
    CHECK(EdOpenRoom(EdFindAsset("@room.yard")));CHECK(EdPlay(1280,720)&&!strstr(Error(),"HATA")); // eksik klip uyarisi olabilirCHECK(Engine_Start(1280,720)&&Here()==EdRoomHandle(0));
    int wood_steps=0,stone_steps=0,wrong=0;uint64_t seen=mag_audio.serial;f32 last_wood=0,first_stone=0;GameInput in={0};in.d.is_down=true;
    for(int t=0;t<420;++t){CHECK(Engine_Step(&in));
        for(int v=0;v<MAG_VOICE_LIMIT;++v){const MagVoice* voice=&mag_audio.voices[v];if(!voice->file[0]||voice->serial<=seen)continue;f32 x=mag_player.x+mag_player.width*0.5f;
            if(strstr(voice->file,"step_wood")){++wood_steps;last_wood=x;if(x>=800)++wrong;}else if(strstr(voice->file,"step_stone")){++stone_steps;if(!first_stone)first_stone=x;if(x<800)++wrong;}}
        seen=mag_audio.serial;}
    CHECK(mag_player.x>1000);
    printf("wood %d stone %d (last wood x %.0f, first stone x %.0f)\n",wood_steps,stone_steps,last_wood,first_stone);
    CHECK(wood_steps>=4&&stone_steps>=4&&!wrong&&last_wood<first_stone);
    CHECK(Get(GAME,MagGameValueId("steps"))==(f32)(wood_steps+stone_steps));
    EdStop();
    // Akis: zorla akan sesi parca parca okuyup butun cozumle karsilastir; dongude basa sarar.
    {wchar_t path[1300];swprintf_s(path,1300,L"%ls\\audio\\music.ogg",root);FILE* f=NULL;CHECK(!_wfopen_s(&f,path,L"rb")&&f);size_t bytes=fread(music_file,1,sizeof(music_file),f);fclose(f);CHECK(bytes>1000&&bytes<sizeof(music_file));
     size_t saved=mag_ogg_stream_bytes;mag_ogg_stream_bytes=0;MagSoundAsset a={0};CHECK(MagDecodeOgg(music_file,bytes,&a)&&a.stream&&a.ogg&&a.rate==44100&&a.channels==2&&a.frames>=44100*3-2048);mag_ogg_stream_bytes=saved;
     int channels=0,rate=0;short* full=NULL;int total=stb_vorbis_decode_memory(music_file,(int)bytes,&channels,&rate,&full);CHECK(total==(int)a.frames&&channels==2&&full);memcpy(whole,full,(size_t)total*4);free(full);
     stb_vorbis* v=MagOggOpen(&a,0);CHECK(v);int got=0;while(got<total+30000){int n=MagOggRead(v,2,true,streamed+got*2,1000);CHECK(n==1000);got+=n;}stb_vorbis_close(v);
     bool same=true;for(int i=0;i<got*2&&same;++i)same=streamed[i]==whole[i%(total*2)];CHECK(same);
     v=MagOggOpen(&a,(uint64_t)total-500);CHECK(v);int n=MagOggRead(v,2,false,streamed,1000);CHECK(n==500);stb_vorbis_close(v); // dongusuz: sonda durur
     same=true;for(int i=0;i<1000&&same;++i)same=streamed[i]==whole[(total-500)*2+i];CHECK(same);
     free(a.ogg);}
    // Tabloda olmayan zemin: oda kurulamaz; project_check ayni hatayi verir.
    CHECK(Put("rooms/yard.mag","MAG_LAYOUT 1\nfloor carpet\nwalls\nroom 1600 900 223344 200 420\n"));MagDataSession(false);
    ed.links_stale=true;EdRefreshLinks();{bool found=false;for(int i=0;i<ed_problem_count;++i)if(strstr(ed_problems[i].text,"floor 'carpet'")&&ed_problems[i].error)found=true;CHECK(found);}
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.yard rooms/yard.mag\nfootstep stone @sound.missing\n")&&!EdOpenProject(manifest)&&strstr(MagProjectError(),"footstep sound must be a registered"));
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; footsteps: wood and stone floors play different OGG steps on animation foot events, ON_FOOTSTEP runs each step, OGG decode and streaming loop, floor table validation.\n",checks);
    return 0;
}
