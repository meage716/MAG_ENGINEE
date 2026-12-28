// Asama 25.7f: muzikte tempo ve olcu, vurgu, konumlu ses, cesitleme. project.mag 'tempo/vary/alt' (yanlislar reddedilir),
// editor islemleri; motor: MusicBeat, tempolu muzikte yeni parca olcu basinda, gerilim katmani olcu basinda acilir, Stinger
// bir sonraki vurusta baslar ve muzigi kisar; cesitleme ayni diziyle ayni secim (dosya, perde, ses); SoundAt ve baskasinin
// adimi konumlu; oda kaydi 'emitter' (ambience none ona dokunmaz, odaya donus kesmez, baska oda durdurur, yanlis kayit oda
// hatasi). Ekran: tempo/cesitleme alanlari, konumlu ses haritasinda surukle, ekle, sil; tasma yok.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,so.status,MagRoomError(),MagProjectError());return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static int Count(const char* file,const char* needle){wchar_t path[1024];static char text[65536];int n=0;if(file?!(MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))):!EdRead(ed_manifest_path,text,sizeof(text)))return -1;for(const char* p=strstr(text,needle);p;p=strstr(p+1,needle))++n;return n;}
static bool SaveWav(const wchar_t* path,f32 seconds,f32 hz){int n=(int)(44100*seconds);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb")||!f)return false;
    u32 data=(u32)n*2,h[11]={0x46464952u,36+data,0x45564157u,0x20746D66u,16,1u|(1u<<16),44100,88200,2u|(16u<<16),0x61746164u,data};fwrite(h,4,11,f);
    for(int i=0;i<n;++i){short s=(short)(16000*sinf(6.2831853f*hz*(f32)i/44100.0f));fwrite(&s,2,1,f);}fclose(f);return true;}
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>6&&r.y>0&&r.y+r.h<(f32)t.height;}
static bool FieldAt(const char* key,int index){for(f32 y=0;y<=so.form_content+40;y+=40){so.form_scroll=y;Frame();Frame();if(Seen(key,index))return true;}return false;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
static const MagVoice* Emitter(void){for(int i=0;i<MAG_VOICE_LIMIT;++i){const MagVoice* v=&mag_audio.voices[i];if(v->file[0]&&v->loop&&(v->flags&MAG_VOICE_POSITIONED))return v;}return NULL;}
static const MagVoice* Newest(void){const MagVoice* best=NULL;for(int i=0;i<MAG_VOICE_LIMIT;++i){const MagVoice* v=&mag_audio.voices[i];if(v->file[0]&&(!best||v->serial>best->serial))best=v;}return best;}
static const MagVoice* Stung(void){for(int i=0;i<MAG_VOICE_LIMIT;++i){const MagVoice* v=&mag_audio.voices[i];if(v->file[0]&&(v->flags&MAG_VOICE_STINGER))return v;}return NULL;}
static const MagVoice* LayerVoice(void){for(int i=0;i<MAG_VOICE_LIMIT;++i){const MagVoice* v=&mag_audio.voices[i];if(v->file[0]&&v->layer)return v;}return NULL;}
static bool ParseFails(const char* tail){static MagProject p;char x[1024];sprintf_s(x,sizeof(x),"MAG_PROJECT 1\nsound sound.a audio/a.wav\nsound sound.b audio/b.wav\n%s",tail);return !MagParseProject(x,&p);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-music-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    static const char* names[6]={"muzik","muzik2","vurgu","adim","adim2","ugultu"};static const f32 lengths[6]={4,2,0.5f,0.1f,0.1f,1},tones[6]={110,165,880,300,420,220};
    for(int i=0;i<6;++i){wchar_t w[1200];swprintf_s(w,1200,L"%ls\\%hs.wav",folder,names[i]);CHECK(SaveWav(w,lengths[i],tones[i])&&EdImportSound(w,names[i])>=0);}
    // 1) project.mag kayitlari.
    CHECK(ParseFails("tempo @sound.a 20\n")&&ParseFails("tempo @sound.a 120 0\n")&&ParseFails("tempo @sound.a 120\ntempo @sound.a 90\n")&&ParseFails("vary @sound.a 60 0\n")&&ParseFails("vary @sound.a 5\n"));
    CHECK(ParseFails("alt @sound.a @sound.a\n")&&ParseFails("alt @sound.a @sound.c\n")&&ParseFails("tempo @sound.c 120\n")&&ParseFails("alt @sound.a @sound.b\nalt @sound.a @sound.b\n")&&ParseFails("tempo @image.a 120\n"));
    {static MagProject p;char x[]="MAG_PROJECT 1\nsound sound.a audio/a.wav\nsound sound.b audio/b.wav\ntempo @sound.a 120 3\nvary @sound.a 10 20\nalt @sound.a @sound.b\n";
     CHECK(MagParseProject(x,&p)&&p.sound_option_count==1&&p.sound_options[0].bpm==120&&p.sound_options[0].beats==3&&p.sound_options[0].pitch==10&&p.sound_options[0].volume==20&&p.sound_options[0].alt_count==1);}
    // 2) Editor islemleri.
    int mz=EdFindAsset("@sound.muzik"),ad=EdFindAsset("@sound.adim"),ad2=EdFindAsset("@sound.adim2");CHECK(mz>=0&&ad>=0&&ad2>=0);
    CHECK(EdSoundSetTempo(mz,120,4)&&EdSoundSetTempo(mz,120,4)&&Count(NULL,"tempo @sound.muzik 120 4")==1&&EdSoundOption(mz).bpm==120);
    CHECK(!EdSoundSetTempo(mz,10,4)&&EdSoundOption(mz).bpm==120);
    CHECK(EdSoundSetVary(ad,20,30)&&EdSoundOption(ad).pitch==20&&EdSoundAlt(ad,ad2,true)&&EdSoundOption(ad).alt_count==1&&!EdSoundAlt(ad,ad,true));
    CHECK(EdSoundAlt(ad,ad2,false)&&EdSoundOption(ad).alt_count==0&&Count(NULL,"alt @sound.adim")==0&&EdSoundAlt(ad,ad2,true)&&EdSetFootstep("default","@sound.adim"));
    {static char u[8][128];int k=EdSoundUses(EdFindAsset("@sound.adim2"),u,8);CHECK(k==1&&strstr(u[0],"çeşit · sound.adim"));}
    int start=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(start>=0&&second>=0);
    CHECK(Write(ed.project.entries[start].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nmusic @sound.muzik\nemitter @sound.ugultu 400 300 600\nambience none\ndoor right 450 @room.second\n"));
    CHECK(Write(ed.project.entries[second].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 2B2632 200 420\nmusic none\ndoor left 450 @room.start\n"));
    CHECK(EdReopenProject(NULL));start=EdFindAsset("@room.start");second=EdFindAsset("@room.second");mz=EdFindAsset("@sound.muzik");
    int M=MagContentOrdinal("@sound.muzik",MAG_CONTENT_SOUND),M2=MagContentOrdinal("@sound.muzik2",MAG_CONTENT_SOUND),V=MagContentOrdinal("@sound.vurgu",MAG_CONTENT_SOUND),A=MagContentOrdinal("@sound.adim",MAG_CONTENT_SOUND),U=MagContentOrdinal("@sound.ugultu",MAG_CONTENT_SOUND);
    CHECK(M>=0&&M2>=0&&V>=0&&A>=0&&U>=0);
    // 3) Konumlu oda sesi.
    CHECK(EdOpenRoom(start)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(2)&&!MagRoomError()[0]);
    const MagVoice* e=Emitter();CHECK(e&&e->bus==AUDIO_AMBIENCE&&e->x==400&&e->y==300&&e->radius==600&&!MagTrack(AUDIO_AMBIENCE));uint64_t serial=e->serial;
    {f32 g,p;mag_player.x=400-mag_player.width*0.5f;mag_player.y=300-mag_player.height;MagVoiceSpatial(e,&g,&p);CHECK(g==1&&p==0);
     mag_player.x+=300;MagVoiceSpatial(e,&g,&p);CHECK(g>0&&g<1&&p<0);mag_player.x+=1000;MagVoiceSpatial(e,&g,&p);CHECK(g==0);}
    int here=Here();CHECK(Room(here)&&Steps(2)&&Emitter()&&Emitter()->serial==serial); // ayni oda: kesilmez
    CHECK(Room(MAG_ROOM_BASE-MagContentOrdinal("@room.second",MAG_CONTENT_ROOM)));for(int i=0;i<200&&Emitter();++i)CHECK(Steps(1));CHECK(!Emitter()&&!MagTrack(AUDIO_MUSIC));
    // 4) Tempo: vurus, olcu basinda parca degisimi (120 vurus/dk, 44100 Hz: vurus 30 adim, olcu 120 adim).
    CHECK(Music(M)&&MusicBeat()==0&&Steps(31)&&MusicBeat()==1);
    {int k=31,switched=-1;CHECK(Music(M2)&&mag_audio.next_music[0]&&strstr(MagTrack(AUDIO_MUSIC)->file,"muzik.wav"));
     for(;k<300&&switched<0;++k){CHECK(Steps(1));if(strstr(MagTrack(AUDIO_MUSIC)->file,"muzik2.wav"))switched=k+1;}
     fprintf(stderr,"track switch at step %d\n",switched);CHECK(switched==120&&!mag_audio.next_music[0]&&MusicBeat()==-1);}
    CHECK(Music(M)&&strstr(MagTrack(AUDIO_MUSIC)->file,"muzik.wav")); // tempo yok: hemen
    {CHECK(Music(M2)&&mag_audio.next_music[0]&&Music(M)&&!mag_audio.next_music[0]);} // ayni parca bekleyeni iptal eder
    // Gerilim katmani olcu basinda acilir.
    {CHECK(StopAudio(AUDIO_MUSIC)&&Music(M)&&MusicLayer(U,50)&&Tension(100));int k=0,open=-1;
     for(;k<400&&open<0;++k){CHECK(Steps(1));if(LayerVoice()&&LayerVoice()->gain>0)open=k+1;}
     fprintf(stderr,"layer opens at step %d (tension %d)\n",open,TensionLevel());CHECK(open==120);CHECK(Tension(0));}
    // 5) Vurgu: bir sonraki vurusta, calarken muzik kisilir; tempo yoksa hemen.
    {CHECK(StopAudio(AUDIO_MUSIC)&&Music(M)&&Steps(10)&&Stinger(V));const MagVoice* s=Stung();CHECK(s&&s->delay==20&&s->bus==AUDIO_MUSIC&&MagAudioDuck(MagTrack(AUDIO_MUSIC))==1.0f);
     CHECK(Steps(20)&&Stung()&&Stung()->delay==0&&Stung()->position==0&&MagAudioDuck(MagTrack(AUDIO_MUSIC))<0.5f&&MagTrack(AUDIO_MUSIC)->position%22050==0);
     CHECK(Steps(40)&&!Stung()&&MagAudioDuck(MagTrack(AUDIO_MUSIC))==1.0f);
     CHECK(StopAudio(AUDIO_MUSIC)&&Music(M2)&&Stinger(V)&&Stung()->delay==0&&!Stinger(-1));}
    // 6) Cesitleme: iki dosya, perde ve ses dagilir; ayni sira sayaciyla ayni dizi.
    {static char files[2][40][256];static int pitch[2][40],gain[2][40];uint64_t s0=mag_audio.serial;
     for(int pass=0;pass<2;++pass){mag_audio.serial=s0;for(int i=0;i<40;++i){CHECK(StopAudio(AUDIO_EFFECTS)&&Sound(A));const MagVoice* v=Newest();strcpy_s(files[pass][i],256,v->file);pitch[pass][i]=v->pitch;gain[pass][i]=v->gain;}}
     int alt=0,pmin=999,pmax=0,gmin=9999,gmax=0;for(int i=0;i<40;++i){alt+=strstr(files[0][i],"adim2.wav")!=NULL;if(pitch[0][i]<pmin)pmin=pitch[0][i];if(pitch[0][i]>pmax)pmax=pitch[0][i];if(gain[0][i]<gmin)gmin=gain[0][i];if(gain[0][i]>gmax)gmax=gain[0][i];}
     fprintf(stderr,"variation: alt %d/40 pitch %d..%d gain %d..%d\n",alt,pmin,pmax,gmin,gmax);
     CHECK(alt>5&&alt<35&&pmin>=80&&pmax<=120&&pmin<pmax&&gmin>=700&&gmax<=1000&&gmin<gmax);
     CHECK(!memcmp(files[0],files[1],sizeof(files[0]))&&!memcmp(pitch[0],pitch[1],sizeof(pitch[0]))&&!memcmp(gain[0],gain[1],sizeof(gain[0])));}
    // 7) SoundAt; baskasinin adimi konumlu, oyuncununki degil.
    CHECK(StopAudio(AUDIO_EFFECTS)&&SoundAt(A,100,200)&&(Newest()->flags&MAG_VOICE_POSITIONED)&&Newest()->x==100&&Newest()->y==200&&!SoundAt(A,NAN,0)&&!SoundAt(-1,0,0));
    CHECK(StopAudio(AUDIO_EFFECTS));MagFootstep(3,500,400);CHECK(Newest()&&(Newest()->flags&MAG_VOICE_POSITIONED)&&Newest()->x==500);
    CHECK(StopAudio(AUDIO_EFFECTS));MagFootstep(PLAYER,500,400);CHECK(Newest()&&!(Newest()->flags&MAG_VOICE_POSITIONED));
    CHECK(MagValidateAudio(&mag_audio,mag_sound_bindings));
    EdStop();
    // Yanlis konumlu ses kaydi oda hatasidir.
    CHECK(Write(ed.project.entries[start].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nemitter @sound.yok 10 10\ndoor right 450 @room.second\n"));
    CHECK(EdOpenRoom(start)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(2));CHECK(strstr(MagRoomError(),"emitter")!=NULL);EdStop();
    CHECK(Write(ed.project.entries[start].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nmusic @sound.muzik\nemitter @sound.ugultu 400 300 600\ndoor right 450 @room.second\n"));CHECK(EdOpenRoom(start));
    // 8) Ekran.
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_SOUND;sh.preview=SH_PREVIEW_RIGHT;Frame();sh.selected_asset=mz;so.room=start;Frame();Frame();
    CHECK(FieldAt("so.bpm",0)&&FieldAt("so.beats",0)&&FieldAt("so.pitch",0)&&FieldAt("so.altadd",0));
    CHECK(FieldAt("so.map",0)&&FieldAt("so.dot",0));
    {ShRect d=ShFieldRect(ShId("so.dot",0));ShInput in=none;in.inside=true;in.mx=d.x+d.w*0.5f;in.my=d.y+d.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);
     in.pressed=false;in.mx+=30;in.my+=10;ShFrame(&t,&in,1.0f);ShFrame(&t,&in,1.0f);in.down=false;in.released=true;ShFrame(&t,&in,1.0f);
     CHECK(Count(ed.project.entries[start].file,"emitter @sound.ugultu 400 300 600")==0&&Count(ed.project.entries[start].file,"emitter @sound.ugultu ")==1);}
    CHECK(FieldAt("so.emadd",0));Press(ShFieldRect(ShId("so.emadd",0)));CHECK(Count(ed.project.entries[start].file,"emitter @sound.muzik 800 450 800")==1);
    CHECK(FieldAt("so.emdel",1));Press(ShFieldRect(ShId("so.emdel",1)));CHECK(Count(ed.project.entries[start].file,"emitter ")==1);
    {u32* q=(u32*)t.memory;CHECK(FieldAt("so.map",0));for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\sound-music.png",q,1700,1000);}
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(f32 y=0;y<=so.form_content;y+=200){so.form_scroll=y;ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma %d %.0f\n",k,y);CHECK(shu.overflow==0);}free(t2.memory);}}
    sh.screen=SH_START;Frame();free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; music tempo: beat count, a new track starts on the bar, tension layer opens on the bar, stinger waits for the beat and ducks the music; variation picks file, pitch and volume deterministically; positioned sounds and other characters' steps; room emitters survive ambience none and re-entry, stop in another room, bad record is a room error; project records and editor operations; screen tempo/variation fields, emitter map drag, add, delete; layouts without overflow.\n",checks);
    return 0;
}
