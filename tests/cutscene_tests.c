// Asama 20.2 kabul: ara sahne = .magc. Sahne betikte '// @cutscene' isaretli bir olaydir; gorsel duzenleyici ayni metni
// okur ve yazar: duzenleyicide degisen adim metinde, metinde degisen satir duzenleyicide; taninmayan satir 'kod' adimi
// olarak aynen kalir. Oyunda alana girince sahne calisir: kilit (Cutscene), kamera kaydirma (CameraPan), konusma,
// animasyon. Dil: motor koleksiyonlarinda foreach (enemies, inventory, objects), yerel dizi.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagScriptError());return 1;}}while(0)
static i64 Global(const char* name){for(int i=0;i<mag_script_program.global_count;++i)if(!strcmp(mag_script_program.globals[i],name))return mag_script_state.globals[i].n;return -999;}
static GameInput Key(bool e,bool d){GameInput in={0};in.e.is_down=in.e.pressed=e;in.d.is_down=d;return in;}
static const char* script=
    "int n_enemy; int n_item; int n_object; object last; int best;\n"
    "room START { Enemy(900, 300); Enemy(1100, 300); }\n"
    "event Census() { foreach (e in enemies) { n_enemy += 1; last = e; } foreach (i in inventory) { n_item += ItemCount(i); } foreach (o in objects) { n_object += 1; }\n"
    "    int scores[3]; scores[0] = 4; scores[2] = 9; foreach (k in scores) { if (scores[k] > best) { best = scores[k]; } } }\n"
    "void Start() { AddItem(ITEM_COIN, 3); Room(ROOM_START); }\n"
    "void Game() { PlayerControl(); }\n"
    "\n"
    "// @cutscene Giris\n"
    "event SceneGiris() {\n"
    "    Cutscene(true);\n"
    "    CameraPan(400, 0, 500);\n"
    "    wait 500;\n"
    "    Say(\"Hos geldin.\"); wait until !Talking();\n"
    "    Play(PLAYER, CLIP_IDLE);\n"
    "    Follow(CAMERA, PLAYER, 0);\n"
    "    Cutscene(false);\n"
    "}\n";
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],sound[1024];CHECK(GetTempPathW(1024,base)>0&&GetFullPathNameW(L"tests\\fixtures\\step_wood.ogg",1024,sound,NULL));
    swprintf_s(folder,1100,L"%lsmag-cutscene-%lu",base,GetCurrentProcessId());CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    {wchar_t dir[1300],path[1300];swprintf_s(dir,1300,L"%ls\\data\\audio",folder);CHECK(CreateDirectoryW(dir,NULL));swprintf_s(path,1300,L"%ls\\step.ogg",dir);CHECK(CopyFileW(sound,path,FALSE));}
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"coin")>=0&&EdProjectAppend("sound sound.step audio/step.ogg"));
    int room=EdFindAsset("@room.start"),code=EdFindAsset("@script.main");CHECK(room>=0&&code>=0);
    {wchar_t path[1024];static char text[32768];CHECK(MagEditorAssetPath(ed.project.entries[code].file,path,1024)&&EdWriteText(path,script));
     CHECK(MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text)));strcat_s(text,sizeof(text),"area gate 420 300 120 260 enter SceneGiris\n");CHECK(EdWriteText(path,text));}
    // Duzenleyici: metinden adimlar.
    CHECK(ExOpen(code)&&ex.kind==EX_CODE);static EdSceneInfo scenes[8];static EdSceneStep steps[64];
    CHECK(EdSceneList(ex.text,scenes,8)==1&&!strcmp(scenes[0].title,"Giris")&&!strcmp(scenes[0].name,"SceneGiris"));
    int n=EdSceneSteps(ex.text,&scenes[0],steps,64);CHECK(n==7&&steps[0].kind==SCN_LOCK&&steps[1].kind==SCN_CAMERA&&!strcmp(steps[1].c,"500")&&steps[2].kind==SCN_WAIT&&!strcmp(steps[2].a,"500"));
    CHECK(steps[3].kind==SCN_SAY&&!strcmp(steps[3].a,"Hos geldin.")&&steps[4].kind==SCN_PLAY&&!strcmp(steps[4].a,"PLAYER")&&!strcmp(steps[4].b,"CLIP_IDLE")&&steps[5].kind==SCN_FOLLOW&&steps[6].kind==SCN_UNLOCK);
    // Duzenleyicide degisen sahne metinde: bekleme 800, muzik adimi, kod adimi; geri kalan metin aynen.
    static EdSceneStep edited[64];memcpy(edited,steps,sizeof(steps));strcpy_s(edited[2].a,sizeof(edited[2].a),"800");
    memmove(&edited[3],&edited[2],(size_t)(n-2)*sizeof(EdSceneStep));edited[2]=(EdSceneStep){SCN_MUSIC,"SOUND_STEP","",""};++n;                    // kameradan sonra muzik
    edited[n++]=(EdSceneStep){SCN_CODE,"if (n_item > 0) { n_object += 0; }","",""};
    CHECK(ExSceneSet(0,edited,n));
    CHECK(strstr(ex.text,"    wait 800;\n")&&strstr(ex.text,"    CameraPan(400, 0, 500);\n    Music(SOUND_STEP);\n    wait 800;\n")&&strstr(ex.text,"    if (n_item > 0) { n_object += 0; }\n"));
    CHECK(strstr(ex.text,"room START { Enemy(900, 300); Enemy(1100, 300); }\n")&&strstr(ex.text,"void Game() { PlayerControl(); }\n"));
    {int again=EdSceneSteps(ex.text,&scenes[0],steps,64);EdSceneList(ex.text,scenes,8);again=EdSceneSteps(ex.text,&scenes[0],steps,64);CHECK(again==9&&steps[8].kind==SCN_CODE&&steps[2].kind==SCN_MUSIC);}
    // Metinde degisen sahne duzenleyicide.
    {static char text[EX_BYTES];strcpy_s(text,sizeof(text),ex.text);char* at=strstr(text,"wait 800;");CHECK(at);memcpy(at,"wait 600;",9);CHECK(ExCommit(text));
     CHECK(EdSceneList(ex.text,scenes,8)==1&&EdSceneSteps(ex.text,&scenes[0],steps,64)==9&&steps[3].kind==SCN_WAIT&&!strcmp(steps[3].a,"600"));}
    // Derlenmeyen adim reddedilir; metin degismez.
    {static char before[EX_BYTES];strcpy_s(before,sizeof(before),ex.text);int k=EdSceneSteps(ex.text,&scenes[0],edited,64);edited[k++]=(EdSceneStep){SCN_CODE,"Bozuk(","",""};CHECK(!ExSceneSet(0,edited,k)&&!strcmp(before,ex.text));}
    // Konusma metni kacislari: tirnak ve ters bolu gidip gelir.
    {int k=EdSceneSteps(ex.text,&scenes[0],edited,64);strcpy_s(edited[4].a,sizeof(edited[4].a),"\"Dur\" dedi.");CHECK(edited[4].kind==SCN_SAY&&ExSceneSet(0,edited,k));
     EdSceneList(ex.text,scenes,8);CHECK(EdSceneSteps(ex.text,&scenes[0],steps,64)==9&&!strcmp(steps[4].a,"\"Dur\" dedi."));}
    // Yeni sahne.
    CHECK(ExSceneNew("Final")&&EdSceneList(ex.text,scenes,8)==2&&!strcmp(scenes[1].name,"SceneFinal")&&EdSceneSteps(ex.text,&scenes[1],steps,64)==3);
    CHECK(ExSave());ex.active=false;
    // Oyun: koleksiyonlar ve alana girince ara sahne.
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720));CHECK(Engine_Start(1280,720));
    CHECK(ScriptEvent("Census")&&Global("n_enemy")==2&&Global("n_item")==3&&Global("n_object")==2&&Global("best")==9&&Global("last")==CollectionAt(COLLECTION_ENEMIES,1));
    CHECK(Collection(COLLECTION_DOORS)==1&&Collection(COLLECTION_AREAS)==1&&CollectionAt(COLLECTION_INVENTORY,0)==0&&CollectionAt(COLLECTION_ENEMIES,5)==-1&&Collection(99)==0);
    for(int t=0;t<200&&!mag_cutscene;++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));}                                     // alana yuru: sahne baslar
    f32 x0=mag_player.x,cam0=Get(CAMERA,X);bool moving=false;
    for(int t=0;t<20;++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));moving=moving||Get(CAMERA,MOVING)==1;}
    CHECK(mag_cutscene&&mag_player.x==x0&&moving&&Get(CAMERA,X)!=cam0);                                                         // kilit: D yurutmez; kamera kayiyor
    for(int t=0;t<60&&!Talking();++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));}
    CHECK(Talking()&&mag_cutscene&&mag_player.x==x0);
    for(int t=0;t<40&&mag_cutscene;++t){GameInput in=Key((t%2)==0,false);CHECK(Engine_Step(&in));}
    CHECK(!mag_cutscene&&!Talking());
    for(int t=0;t<20;++t){GameInput in=Key(false,true);CHECK(Engine_Step(&in));}
    CHECK(mag_player.x>x0+20);                                                                                                         // sahne bitti: oyuncu yurur
    EdStop();
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; cutscene = .magc: editor and text share one source both ways, code lines kept, scene runs (lock, camera pan, talk); foreach over engine collections and local arrays.\n",checks);
    return 0;
}
