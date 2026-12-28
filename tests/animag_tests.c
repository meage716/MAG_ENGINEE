#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static int enemy;
void Start(void) {
    TimeTools(true);
    RoomSize(2000,1200); Player(100,100); MagWalkSpeed(180); MagRunSpeed(300);
    PlayerAnimation("animations/hero.animag"); MagPlayerHealth(100); MagSetWeapon(WEAPON_SWORD); AimMouse(false);
    enemy=Enemy(700,100); EnemyAnimation(enemy,"animations/enemy.animag");
}
void Game(void) { Walk(); Run(); Fight(); }
static u32 pixels[1280*720];
static GameOffscreenBuffer buffer={pixels,1280,720,5120};
static GameInput input;
static void Step(void) { GameUpdateAndRender(&buffer,&input,0.05f); Engine_BeginInputFrame(&input); }
static bool Parse(const char* source) {
    char text[32768],image[256]; MagAnimSet set;
    strcpy_s(text,sizeof(text),source); return MagParseAnim(text,&set,image);
}
static bool Fixture(const char* text,bool* accepted) {
    wchar_t folder[1024],path[1024]; char file_name[256];
    DWORD n=GetModuleFileNameW(NULL,folder,1024);
    if(!n || n>=1024) return false;
    wchar_t* slash=wcsrchr(folder,L'\\'); if(!slash) return false;
    slash[1]=0;
    if(wcscat_s(folder,1024,L"data") || !GetTempFileNameW(folder,L"ani",0,path)) return false;
    FILE* file=NULL; bool ok=false;
    if(!_wfopen_s(&file,path,L"wb") && file) {
        size_t size=strlen(text); ok=fwrite(text,1,size,file)==size;
        if(fclose(file)) ok=false;
    }
    wchar_t* base=wcsrchr(path,L'\\');
    if(ok && base && WideCharToMultiByte(CP_UTF8,0,base+1,-1,file_name,256,NULL,NULL)) *accepted=PlayerAnimation(file_name);
    else ok=false;
    if(!DeleteFileW(path)) ok=false;
    return ok;
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; Step();
    CHECK(mag_player_pose.enabled && mag_enemies[MagObjectIndex(enemy)].pose.enabled);
    CHECK(!MagAnimationError()[0] && !MagAnimationWarning()[0]);
    CHECK(mag_anim_set_count==2 && mag_player_pose.state==MAG_ANIM_IDLE);
    input.d.is_down=true; Step();
    CHECK(mag_player_pose.state==MAG_ANIM_WALK && mag_player_pose.direction==2);
    for(int i=0;i<3;++i) Step();
    CHECK(mag_player_pose.frame>0);
    input.shift.is_down=true; Step(); CHECK(mag_player_pose.state==MAG_ANIM_RUN);
    input=(GameInput){0}; Step(); CHECK(mag_player_pose.state==MAG_ANIM_IDLE);
    CHECK(mag_enemies[MagObjectIndex(enemy)].pose.state==MAG_ANIM_WALK && mag_enemies[MagObjectIndex(enemy)].pose.direction==1);
    input.mouse_left.pressed=true; input.mouse_press_inside=true; Step();
    CHECK(mag_player_pose.state==MAG_ANIM_ATTACK);
    input=(GameInput){0}; CHECK(MagHurt(5)); Step();
    CHECK(mag_player_pose.state==MAG_ANIM_HURT && !mag_swing_pending);
    for(int i=0;i<12;++i) Step();
    input.space.pressed=true; Step(); CHECK(mag_player_pose.state==MAG_ANIM_DODGE);
    input=(GameInput){0}; for(int i=0;i<12;++i) Step();
    CHECK(MagHurt(100)); Step(); CHECK(mag_player_pose.state==MAG_ANIM_DEATH);
    for(int i=0;i<20;++i) Step();
    CHECK(mag_player_pose.frame==3);
    f32 held=mag_player_pose.time; Step(); CHECK(mag_player_pose.time==held);
    // Oynatma saati cizimle degismez.
    mag_buffer=&buffer; MagImageTarget(&buffer);
    CHECK(MagDrawActorSprite()); CHECK(MagDrawActorSprite());
    CHECK(mag_player_pose.time==held); mag_buffer=NULL; MagImageTarget(NULL);
    // Bir tanim, iki bagimsiz oynatici.
    MagAnimPose a={0},b={0}; a.enabled=b.enabled=true; a.set=b.set=0;
    MagStepPose(&a,MAG_ANIM_WALK,0,0); MagStepPose(&b,MAG_ANIM_WALK,0,0);
    MagStepPose(&a,MAG_ANIM_WALK,0,0.2f); CHECK(a.frame!=b.frame);
    for(int i=0;i<1000;++i) MagStepPose(&a,MAG_ANIM_WALK,3,0.05f);
    CHECK(a.frame>=0 && a.frame<4 && a.time<0.5f && a.direction==3);
    MagStepPose(&b,MAG_ANIM_DEATH,0,0); MagStepPose(&b,MAG_ANIM_DEATH,0,10);
    CHECK(b.frame==3);
    int previous=mag_player_pose.set;
    CHECK(!PlayerAnimation("animations/absent.animag") && mag_player_pose.set==previous && mag_player_pose.enabled);
    CHECK(!EnemyAnimation(-1,"animations/hero.animag"));
    CHECK(Parse("# test\nMAG_ANIM 1\nsheet sprites/character.png 16 24\nclip idle 0 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 2"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 0 24\nclip idle 0 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 0 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 unknown"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nclip idle 0 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip bad 0 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle -1 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 99999999999999 24"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip walk 0 0 1 4 loop"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nattack_frames 1 1"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nclip attack 0 0 4 8 once\nattack_frames 2 2"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nclip attack 0 0 4 8 once\ngrip right 0 16 10"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nclip attack 0 0 4 8 once\ngrip right 0 12 10\ngrip right 0 12 10"));
    // Asama 19.1: degisken kare suresi ve kare noktalari (pivot / el / ayak).
    {
        static MagAnimSet timed,saved; char text[32768],image[256];
        strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\nclip walk 4 0 4 10 loop\ntime walk 1 300\n"
            "point pivot walk down 0 8 20\npoint hand walk down 2 12 13\npoint foot walk left 1 6 24\n");
        CHECK(MagParseAnim(text,&timed,image));
        const MagAnimClip* w=&timed.clips[MAG_ANIM_WALK];
        CHECK(w->timed && !timed.clips[MAG_ANIM_IDLE].timed && fabsf(MagClipLength(w)-0.6f)<1e-4f);
        CHECK(MagClipFrameAt(w,0.05f)==0 && MagClipFrameAt(w,0.15f)==1 && MagClipFrameAt(w,0.39f)==1 && MagClipFrameAt(w,0.41f)==2 && MagClipFrameAt(w,0.55f)==3 && MagClipFrameAt(w,9)==3);
        CHECK(MagAnimPointAt(&timed,MAG_POINT_PIVOT,MAG_ANIM_WALK,0,3)->y==20);   // kare tanimsiz: klibin ilk karesi
        CHECK(!MagAnimPointAt(&timed,MAG_POINT_HAND,MAG_ANIM_WALK,0,1) && MagAnimPointAt(&timed,MAG_POINT_HAND,MAG_ANIM_WALK,0,2)->x==12);
        CHECK(!MagAnimPointAt(&timed,MAG_POINT_PIVOT,MAG_ANIM_WALK,1,0) && MagAnimPointAt(&timed,MAG_POINT_FOOT,MAG_ANIM_WALK,1,1)->y==24);
        // Oynatici: 100 / 300 / 100 / 100 ms; dongu toplam sureden.
        saved=mag_anim_sets[0]; mag_anim_sets[0]=timed;
        MagAnimPose t={0}; t.enabled=true; t.set=0; MagRestartPose(&t);
        MagStepPose(&t,MAG_ANIM_WALK,0,0); CHECK(t.frame==0);
        MagStepPose(&t,MAG_ANIM_WALK,0,0.15f); CHECK(t.frame==1);
        MagStepPose(&t,MAG_ANIM_WALK,0,0.2f); CHECK(t.frame==1);
        MagStepPose(&t,MAG_ANIM_WALK,0,0.1f); CHECK(t.frame==2);
        MagStepPose(&t,MAG_ANIM_WALK,0,0.2f); CHECK(t.frame==0 && t.cycles==1);
        // Nokta dunyada: pivot (8,20) ayak noktasina oturur; el (12,13) ondan olcekli uzaklikta.
        t.frame=2; f32 x=0,y=0;
        CHECK(MagPosePoint(&t,MAG_POINT_HAND,100,200,30,40,&x,&y) && fabsf(x-108)<1e-3f && fabsf(y-186)<1e-3f);
        CHECK(!MagPosePoint(&t,MAG_POINT_FOOT,100,200,30,40,&x,&y));
        mag_anim_sets[0]=saved;
    }
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 2 4 loop\ntime idle 2 100"));      // klip disi kare
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 2 4 loop\ntime idle 1 0"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 2 4 loop\ntime idle 1 100\ntime idle 1 120"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 2 4 loop\ntime walk 0 100"));      // tanimsiz klip
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\npoint pivot idle down 0 17 24")); // kare disi
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\npoint elbow idle down 0 8 24"));
    CHECK(!Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\npoint pivot idle down 0 8 24\npoint pivot idle down 0 8 23"));
    CHECK(Parse("MAG_ANIM 1\nsheet a 16 24\nclip idle 0 0 1 4 loop\npoint pivot idle up 0 16 24\npoint hand idle down 0 0 0\ntime idle 0 10000"));
    bool accepted=true;
    CHECK(Fixture("MAG_ANIM 1\nsheet sprites/character.png 16 24\nclip idle 0 0 4 4 loop",&accepted));
    CHECK(!accepted && mag_player_pose.set==previous); // atlas disina tasma
    CHECK(Fixture("MAG_ANIM 1\nsheet sprites/character.png 15 24\nclip idle 0 0 1 4 loop",&accepted));
    CHECK(!accepted && mag_player_pose.set==previous);
    CHECK(Fixture("MAG_ANIM 1\nsheet sprites/character.png 16 24\nclip idle 0 0 1 4 loop",&accepted));
    CHECK(accepted && strstr(MagAnimationWarning(),"walk") && !MagAnimationError()[0]);
    mag_buffer=&buffer; MagImageTarget(&buffer);
    MagStepPose(&mag_player_pose,MAG_ANIM_WALK,0,0);
    CHECK(MagDrawActorSprite()); // yurume klibi yoksa bekleme klibiyle yurur (kutu gorunmez)
    MagStepPose(&mag_player_pose,MAG_ANIM_ATTACK,0,0);
    CHECK(MagDrawActorSprite() && mag_player_pose.state==MAG_ANIM_IDLE); // oteki cizilmemis durumlar da beklemeyle oynar
    mag_buffer=NULL; MagImageTarget(NULL);
    CHECK(PlayerAnimation("animations/hero.animag") && !MagAnimationWarning()[0]);
    CHECK(PlayerSprite("sprites/character.png") && !mag_player_pose.enabled); // eski API korunur
    // Gercek dusman saldirisi/hasari dahil sabit girdilerle goruntu eslesmesi.
    input=(GameInput){0}; Engine_TimeFrame(&buffer,&input,0);
    input.d.is_down=true;
    for(int i=0;i<130;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0}; input.mouse_left.pressed=true; input.mouse_press_inside=true;
    Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    input=(GameInput){0};
    for(int i=0;i<60;++i) Engine_TimeFrame(&buffer,&input,MAG_TIME_STEP);
    int end=mag_time_count,life=MagHealth(),enemy_life=MagEnemyLife(enemy);
    MagAnimPose player_pose=mag_player_pose,enemy_pose=mag_enemies[MagObjectIndex(enemy)].pose;
    u32 hash=2166136261u;
    for(int i=0;i<1280*660;++i) hash=(hash^pixels[i])*16777619u;
    MagTimeSeek(&buffer,0);
    CHECK(mag_time_cursor==0 && MagHealth()==100);
    MagTimeSeek(&buffer,end);
    for(int i=0;i<100 && mag_time_seeking;++i) Engine_TimeFrame(&buffer,&input,0);
    CHECK(!mag_time_seeking && MagHealth()==life && MagEnemyLife(enemy)==enemy_life);
    CHECK(mag_player_pose.state==player_pose.state && mag_player_pose.frame==player_pose.frame && mag_player_pose.time==player_pose.time);
    CHECK(mag_enemies[MagObjectIndex(enemy)].pose.state==enemy_pose.state && mag_enemies[MagObjectIndex(enemy)].pose.frame==enemy_pose.frame && mag_enemies[MagObjectIndex(enemy)].pose.time==enemy_pose.time);
    u32 replay_hash=2166136261u;
    for(int i=0;i<1280*660;++i) replay_hash=(replay_hash^pixels[i])*16777619u;
    CHECK(hash==replay_hash);
    f32 paused_time=mag_player_pose.time;
    Engine_TimeFrame(&buffer,&input,0.5f);
    CHECK(mag_player_pose.time==paused_time);
    FILE* preview=NULL;
    if(!fopen_s(&preview,"build/animag_preview.ppm","wb") && preview) {
        fprintf(preview,"P6\n1280 720\n255\n");
        for(int i=0;i<1280*720;++i) {
            unsigned char rgb[3]={(unsigned char)(pixels[i]>>16),(unsigned char)(pixels[i]>>8),(unsigned char)pixels[i]};
            fwrite(rgb,1,3,preview);
        }
        fclose(preview);
    }
    printf("PASS: %d checks; animag parser, binding, states, independent clocks, frame times, points, fallback and legacy API.\n",checks);
    return 0;
}
