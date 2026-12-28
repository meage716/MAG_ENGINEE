// Asama 25.5b kabul (27.5e'de kare sayfasina indirildi: iskelet kaldirildi): .animag 'variant' ayrisir ve hatalari
// yakalanir, eski iskelet kayitlari (rig/motion/blend/ik/tune, @motion cesidi) acik hatayla reddedilir; oyunda
// merdivende tirmanma kendiliginden, dururken kare donar, dusme PlayClip ile; cesit secimi darbeye (light/heavy/knockback)
// ve yone (front/knees/back) gore, digerleri belirlenimci; elde tutulan gorsel (Attach) cizimi degistirir, gecersiz
// gorsel reddedilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError());return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdWriteText(path,text);}
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Hold(char key,int n){GameInput in={0};if(key=='w')in.w.is_down=true;if(key=='s')in.s.is_down=true;for(int i=0;i<n;++i)if(!Engine_Step(&in))return false;return true;}
static const char* anim_text=
    "MAG_ANIM 1\nsheet @image.kahraman 16 24\ndirections 1\n"
    "clip idle 0 0 2 8 loop\nclip walk 1 0 4 8 loop\nclip fall 2 0 2 8 loop\nclip climb 3 0 2 8 loop\n"
    "clip hurt 4 0 2 8 once\nclip death 5 0 2 8 once\nclip talk 6 0 2 8 loop\n"
    "variant hurt light 7 0 2 8 once\nvariant hurt heavy 8 0 2 8 once\nvariant hurt knockback 9 0 2 8 once\n"
    "variant death front 10 0 2 8 once\nvariant death knees 11 0 2 8 once\nvariant death back 12 0 2 8 once\n"
    "variant fall tumble 13 0 2 8 loop\nclip run 14 0 4 8 loop\nclip attack 15 0 2 8 once\nclip dodge 16 0 2 8 once\n";
int main(void){
    int checks=0;static char text[65536];
    // 1) Ayristirma: sayfa cesidi; eski iskelet kayitlari reddedilir.
    {static MagAnimSet set;char sheet[256];
     strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.a 16 24\nclip idle 0 0 4 8 loop\nvariant idle bored 0 4 4 8 loop\n");CHECK(MagParseAnim(text,&set,sheet)&&set.variant_count==1&&set.variants[0].clip.column==4);
     strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.a 16 24\nclip idle 0 0 4 8 loop\nvariant death back 0 4 4 8 once\n");CHECK(!MagParseAnim(text,&set,sheet)); // tabansiz cesit
     static const char* old[6]={"rig @rig.a\n","motion idle @motion.a\n","blend 150\n","ik feet\n","tune idle legs 10\n","variant idle bored @motion.x\n"};
     for(int i=0;i<6;++i){snprintf(text,sizeof(text),"MAG_ANIM 1\nsheet @image.a 16 24\nclip idle 0 0 4 8 loop\n%s",old[i]);CHECK(!MagParseAnim(text,&set,sheet)&&strstr(MagAnimationError(),"skeleton removed"));}}

    // 2) Proje: merdivenli oda, kareli karakter.
    wchar_t base[1024],folder[1100],manifest[1200],png[1200];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(folder,1100,L"%lsmag-anim2-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {static u32 px[64*16];for(int i=0;i<64*16;++i)px[i]=0xFF000000u|(u32)(i*2654435761u>>8);swprintf_s(png,1200,L"%ls\\tiles.png",folder);CHECK(AseSavePng(png,px,64,16)&&EdImportImage(png,"tiles")>=0);}
    {static u32 px[64*408];for(int i=0;i<64*408;++i)px[i]=0xFF000000u|(u32)(0x203040+(i/64/24)*0x0A0B0C);swprintf_s(png,1200,L"%ls\\kahraman.png",folder);CHECK(AseSavePng(png,px,64,408)&&EdImportImage(png,"kahraman")>=0);}
    CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION,"anim.kahraman","animations/kahraman.animag",anim_text,NULL)>=0);
    CHECK(EdRegisterContent(MAG_CONTENT_TILESET,"tileset.t","tilesets/t.mag","MAG_TILESET 1\nimage @image.tiles\ncell 16 16\nsize 32 32\nladder 1\n",NULL)>=0);
    {static char map[65536];int at=sprintf_s(map,sizeof(map),"MAG_TILEMAP 1\ntileset @tileset.t\ngrid 30 20\nlayer ground\n");
     for(int r=0;r<20;++r){at+=sprintf_s(map+at,sizeof(map)-at,"row %d",r);for(int c=0;c<30;++c)at+=sprintf_s(map+at,sizeof(map)-at," %d",c==6&&r>=4&&r<=16?1:0);at+=sprintf_s(map+at,sizeof(map)-at,"\n");}
     {wchar_t dir[1300];swprintf_s(dir,1300,L"%ls\\data\\tilemaps",folder);CreateDirectoryW(dir,NULL);}CHECK(Write("tilemaps/start.mag",map));}
    int room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(room>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle MERDIVEN\nroom 1600 900 222B32 200 420\ntiles tilemaps/start.mag\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { PlayerAnimation(\"@anim.kahraman\"); }\nvoid Game() { PlayerControl(); }\n"));
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    MagDataSession(false);CHECK(EdOpenRoom(room)&&EdPlay(1280,720)&&Steps(2)&&!Error()[0]&&mag_player_pose.enabled);
    const MagAnimSet* set=&mag_anim_sets[mag_player_pose.set];CHECK(set->variant_count==7&&set->clips[MAG_ANIM_FALL].defined&&set->clips[MAG_ANIM_CLIMB].defined);

    // 3) Tirmanma kendiliginden (merdiven), dururken kare donar; dusme PlayClip ile.
    CHECK(Place(PLAYER,6*32+16-mag_player.width*0.5f,12*32)&&Steps(1)&&Climbing());
    CHECK(Hold('w',6)&&mag_player_pose.state==MAG_ANIM_CLIMB);{f32 t=mag_player_pose.time;CHECK(Steps(5)&&mag_player_pose.state==MAG_ANIM_CLIMB&&mag_player_pose.time==t);}
    CHECK(Place(PLAYER,600,600)&&Steps(2)&&!Climbing()&&mag_player_pose.state==MAG_ANIM_IDLE);
    CHECK(PlayClip(CLIP_FALL)&&Steps(1)&&mag_player_pose.state==MAG_ANIM_FALL);StopClip();CHECK(Steps(1));

    // 4) Cesit secimi.
    {MagAnimPose p=mag_player_pose;int heavy=0,knock=0;
     for(int i=0;i<40;++i){p.context=1;int v=MagChooseVariant(&p,MAG_ANIM_HURT);CHECK(v>0);const char* n=set->variants[v-1].name;CHECK(!strcmp(n,"heavy")||!strcmp(n,"knockback"));heavy+=!strcmp(n,"heavy");knock+=!strcmp(n,"knockback");}
     CHECK(heavy>0&&knock>0);
     p.context=0;{int v=MagChooseVariant(&p,MAG_ANIM_HURT);CHECK(v>0&&!strcmp(set->variants[v-1].name,"light"));}
     p.context=2;{int v=MagChooseVariant(&p,MAG_ANIM_DEATH);CHECK(v>0&&!strcmp(set->variants[v-1].name,"back"));}
     p.context=0;{int v=MagChooseVariant(&p,MAG_ANIM_DEATH);CHECK(v>0&&(!strcmp(set->variants[v-1].name,"front")||!strcmp(set->variants[v-1].name,"knees")));}
     // Diger durumlar: taban ve cesitler belirlenimci sirayla; ayni sayactan ayni sira.
     MagAnimPose a=mag_player_pose,b2=mag_player_pose;a.picks=b2.picks=7;bool base_seen=false,var_seen=false;
     for(int i=0;i<30;++i){int x=MagChooseVariant(&a,MAG_ANIM_FALL),y=MagChooseVariant(&b2,MAG_ANIM_FALL);CHECK(x==y);base_seen|=x==0;var_seen|=x>0;}
     CHECK(base_seen&&var_seen);
     CHECK(MagChooseVariant(&a,MAG_ANIM_WALK)==0);} // cesitsiz durum

    // 5) Elde tutulan gorsel: gecerli/gecersiz.
    {int image=-1;for(int i=0;i<MAG_CONTENT_LIMIT;++i){const char* f=MagContentFileAt(MAG_CONTENT_IMAGE,i);if(f&&strstr(f,"tiles")){image=i;break;}}CHECK(image>=0);
     CHECK(Attach(PLAYER,image,2,8)&&mag_player_pose.attach==image+1&&!Attach(PLAYER,MAG_CONTENT_LIMIT,0,0)&&Attach(PLAYER,-1,0,0)&&!mag_player_pose.attach&&Attach(PLAYER,image,2,8));
     CHECK(Steps(3)&&!Error()[0]);}
    EdStop();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; animation engine (sheets): variant records, old skeleton records rejected with a clear error, climb on ladders and fall clip, variants by hit weight and direction or deterministic order, held image attach.\n",checks);
    return 0;
}
