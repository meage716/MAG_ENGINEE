// Asama 25.7e: ses rolu. WAV/OGG iceri alma (yanlis uzanti/baslik reddedilir, Turkce ad temiz kimlik), dalga bicimi ve
// sure, kullanildigi yerler; oda kayitlari 'ambience @sound.x', 'music none' (motor caliyor/susturuyor; yanlis basvuru oda
// hatasi; project_check bagi), ayar volume_* (karistiricinin varsayilani). Ekran: kutuphane satirinda dinle/durdur
// (kabuk istegi), oda sesi alanlari, gerilim katmani ekle, adim zemini ekle, karistirici; dosya birakma; tasma yok.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,so.status,MagRoomError());return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static bool HasManifest(const char* needle){static char text[65536];return EdRead(ed_manifest_path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
// 44100 Hz mono 16 bit sinus (genlik 0.5).
static bool SaveWav(const wchar_t* path,f32 seconds,f32 hz){int n=(int)(44100*seconds);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb")||!f)return false;
    u32 data=(u32)n*2,h[11]={0x46464952u,36+data,0x45564157u,0x20746D66u,16,1u|(1u<<16),44100,88200,2u|(16u<<16),0x61746164u,data};fwrite(h,4,11,f);
    for(int i=0;i<n;++i){short s=(short)(16000*sinf(6.2831853f*hz*(f32)i/44100.0f));fwrite(&s,2,1,f);}fclose(f);return true;}
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>10&&r.y>0;}
static bool Steps(int n){for(int i=0;i<n;++i){GameInput in={0};if(!Engine_Step(&in))return false;}return true;}
static int Voices(int bus){int n=0;for(int i=0;i<MAG_VOICE_LIMIT;++i)n+=mag_audio.voices[i].file[0]&&mag_audio.voices[i].bus==bus;return n;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],wav[1200],bad[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-sound-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    // 1) Iceri alma.
    swprintf_s(wav,1200,L"%ls\\uğultu.wav",folder);CHECK(SaveWav(wav,1.0f,220));
    int a=EdImportSound(wav,"ugultu");CHECK(a>=0&&!strcmp(ed.project.entries[a].file,"audio/ugultu.wav"));
    swprintf_s(bad,1200,L"%ls\\ses.mp3",folder);CHECK(SaveWav(bad,0.1f,220)&&EdImportSound(bad,"mp")<0);
    swprintf_s(bad,1200,L"%ls\\sahte.wav",folder);{FILE* f=NULL;CHECK(!_wfopen_s(&f,bad,L"wb")&&f);fputs("bu bir ses degil ama uzun bir metin",f);fclose(f);}CHECK(EdImportSound(bad,"sahte")<0);
    {const EdSoundShape* s=EdSoundPeaks(a,64);CHECK(s&&s->rate==44100&&s->channels==1&&fabsf(s->seconds-1.0f)<0.01f);f32 mx=0;for(int i=0;i<64;++i)mx=fmaxf(mx,s->peaks[i]);CHECK(mx>0.45f&&mx<0.52f);}
    // 2) Motor: ortam sesi, muzik none, yanlis basvuru; ayar volume_*.
    {wchar_t m[1200];swprintf_s(m,1200,L"%ls\\muzik.wav",folder);CHECK(SaveWav(m,2.0f,110)&&EdImportSound(m,"muzik")>=0);}
    int room=EdFindAsset("@room.start"),second=EdFindAsset("@room.second");CHECK(room>=0&&second>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nmusic @sound.muzik\nambience @sound.ugultu\ndoor right 450 @room.second\n"));CHECK(EdOpenRoom(room));
    CHECK(Write(ed.project.entries[second].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 2B2632 200 420\nmusic none\ndoor left 450 @room.start\n"));
    CHECK(EdSetSettingKey("volume_music","40")&&EdSetSettingKey("volume_ambience","70"));
    {MagSettings s;char x[]="MAG_SETTINGS 1\nvolume_ui 120\n";CHECK(!MagParseSettings(x,"x",&s));}
    CHECK(EdReopenProject(NULL));room=EdFindAsset("@room.start");second=EdFindAsset("@room.second");
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(3));
    CHECK(!MagRoomError()[0]&&Voices(AUDIO_AMBIENCE)==1&&Voices(AUDIO_MUSIC)==1&&AudioLevel(AUDIO_MUSIC)==40&&AudioLevel(AUDIO_AMBIENCE)==70);
    CHECK(Room(MAG_ROOM_BASE-MagContentOrdinal("@room.second",MAG_CONTENT_ROOM)));for(int i=0;i<200&&Voices(AUDIO_MUSIC);++i)CHECK(Steps(1));
    CHECK(Voices(AUDIO_MUSIC)==0&&Voices(AUDIO_AMBIENCE)==1);                                          // music none; ortam suruyor
    EdStop();
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nambience @sound.yok\ndoor right 450 @room.second\n"));
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Engine_Start(1280,720)&&Steps(2));CHECK(strstr(MagRoomError(),"ambience")!=NULL);EdStop();
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 420\nmusic @sound.muzik\nambience @sound.ugultu\ndoor right 450 @room.second\n"));CHECK(EdOpenRoom(room));
    // 3) Kullanildigi yerler.
    {static char uses[16][128];int u=EdSoundUses(a,uses,16);CHECK(u==1&&strstr(uses[0],"room.start")&&strstr(uses[0],"ambience"));}
    // 4) Ekran.
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_SOUND;sh.preview=SH_PREVIEW_RIGHT;Frame();sh.selected_asset=a;Frame();Frame();
    CHECK(Seen("so.import",0)&&Seen("so.play",0)&&Seen("so.play",1)&&Seen("so.listen",0)&&Seen("so.room",0)&&Seen("so.music",0)&&Seen("so.amb",0));
    {ShRect p=ShFieldRect(ShId("so.play",1));ShInput in=none;in.inside=true;in.mx=p.x+p.w*0.5f;in.my=p.y+p.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;
     sh.request=SH_REQ_NONE;ShFrame(&t,&in,1.0f);CHECK(sh.request==SH_REQ_PLAY_SOUND&&!strcmp(sh_sound,"@sound.ugultu")&&!strcmp(so.playing,"@sound.ugultu"));sh.request=SH_REQ_NONE;}
    {ShRect p=ShFieldRect(ShId("so.stopall",0));ShInput in=none;in.inside=true;in.mx=p.x+p.w*0.5f;in.my=p.y+p.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;
     sh.request=SH_REQ_NONE;ShFrame(&t,&in,1.0f);CHECK(sh.request==SH_REQ_PLAY_SOUND&&!sh_sound[0]&&!so.playing[0]);sh.request=SH_REQ_NONE;}
    {ShRect p=ShFieldRect(ShId("so.import",0));ShInput in=none;in.inside=true;in.mx=p.x+p.w*0.5f;in.my=p.y+p.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;
     sh.request=SH_REQ_NONE;ShFrame(&t,&in,1.0f);CHECK(sh.request==SH_REQ_IMPORT_SOUND);sh.request=SH_REQ_NONE;}
    so.room=room;Frame();Frame();CHECK(Seen("so.ladd",0));Press(ShFieldRect(ShId("so.ladd",0)));CHECK(Has(ed.project.entries[room].file,"music_layer @sound.muzik 50")||Has(ed.project.entries[room].file,"music_layer @sound.ugultu 50"));
    Frame();CHECK(Seen("so.layer",0)&&Seen("so.level",0));Press(ShFieldRect(ShId("so.ldel",0)));CHECK(!Has(ed.project.entries[room].file,"music_layer"));
    // adim zemini: secili sesle
    strcpy_s(so.new_floor,sizeof(so.new_floor),"karo");Frame();
    {bool found=false;for(f32 y=0;y<=so.form_content+40&&!found;y+=40){so.form_scroll=y;Frame();found=Seen("so.addfloor",0);}CHECK(found);}
    Press(ShFieldRect(ShId("so.addfloor",0)));CHECK(HasManifest("footstep karo @sound.ugultu"));
    {bool found=false;for(f32 y=0;y<=so.form_content+40&&!found;y+=40){so.form_scroll=y;Frame();found=Seen("so.bus",4);}CHECK(found);}
    CHECK(EdSoundBusDefault(AUDIO_MUSIC)==40&&EdSoundSetBusDefault(AUDIO_MUSIC,100)&&EdSoundBusDefault(AUDIO_MUSIC)==100);
    // birakma
    {wchar_t d[1200];swprintf_s(d,1200,L"%ls\\Kapı gıcırtısı.wav",folder);CHECK(SaveWav(d,0.3f,660));const wchar_t* files[1]={d};ShDropFiles(files,1,600,400);CHECK(EdFindAsset("@sound.kapi_gicirtisi")>=0);}
    {u32* q=(u32*)t.memory;so.form_scroll=0;Frame();Frame();for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\sound-screen.png",q,1700,1000);}
    // tasma
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma %d\n",k);CHECK(shu.overflow==0);free(t2.memory);}}
    sh.screen=SH_START;Frame();free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; sound role: WAV import (bad type/header refused), waveform and length, room ambience and music none in the engine, bad reference is a room error, bus defaults from settings, uses list, screen listen/stop/import requests, tension layer add/remove, footstep floor with the selected sound, mixer, dropped file with Turkish name, layouts without overflow.\n",checks);
    return 0;
}
