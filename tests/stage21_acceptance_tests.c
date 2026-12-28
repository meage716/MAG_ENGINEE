// Asama 21 kabul (eski 17): bos projeden yalniz editor islemleri ve veriyle kurulan bolum, gercek girdiyle oynanir; kendi
// fontu (sistem TTF'i varsayilan font) ve iki dil. Masada belge okunur; kosullu diyalog anahtarsiz kilitli secenegi gosterir;
// belge karsilastirma mini oyunu kazanilinca anahtar envantere girer; anahtarla kosullu secenek acilir; menuden kayit alinir;
// kilitli kapidan anahtarla gecilir; arenada sablondan dusman ve boss varyanti (kod kopyalamadan) vardir; ayarlardan Ingilizceye
// gecilir (esya, karakter, dugum ve ekran metinleri); kayit yuklenince oyun kayit anina doner ve devam edilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSaveError(),MagScreenError(),mag_narrative_error);return 1;}}while(0)
static u32 pixels[1280*720];static GameOffscreenBuffer buffer={pixels,1280,720,1280*4};
static bool Key(int key){GameInput in={0};in.keys[key].is_down=in.keys[key].pressed=true;if(!Engine_Step(&in))return false;GameInput up={0};return Engine_Step(&up);}
static bool Walk1(bool right){GameInput in={0};if(right)in.d.is_down=true;else in.a.is_down=true;return Engine_Step(&in);}
static bool WalkTo(f32 x){for(int i=0;i<400;++i){if(fabsf(mag_player.x-x)<3)break;if(!Walk1(mag_player.x<x))return false;}GameInput up={0};return Engine_Step(&up)&&fabsf(mag_player.x-x)<6;}
static bool Steps(int n){for(int i=0;i<n;++i)if(!Engine_Step(NULL))return false;return true;}
static bool Press(const char* name,bool release){const MagScreenDef* d=MagScreenTop();if(!d)return false;MagScreenRect view=MagScreenView(d,1280,720);for(int i=0;i<d->count;++i)if(!strcmp(d->item[i].name,name)){MagScreenRect r=MagScreenBox(d,i,view);
    GameInput in={0};in.mouse_left.is_down=in.mouse_left.pressed=true;in.mouse_x=in.mouse_press_x=r.x+r.w/2;in.mouse_y=in.mouse_press_y=r.y+r.h/2;in.mouse_inside=in.mouse_press_inside=true;if(!Engine_Step(&in))return false;if(!release)return true;GameInput up={0};return Engine_Step(&up);}return false;}
static bool Top(const char* id){const MagScreenDef* d=MagScreenTop();return d&&!strcmp(d->id,id);}
static int Pump(void){int n=0;for(;n<30000&&SaveBusy();++n){MagServiceSave(&buffer);Sleep(1);}return !SaveBusy()&&!MagSaveError()[0];}
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Read(const char* file,char* out,size_t cap){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdRead(path,out,cap);}
// Konusma: daktiloyu bitir, istenen secenege in, sec; sonra kapanana kadar ilerle.
static bool Pick(const char* choice){for(int i=0;i<8&&!TalkWaiting();++i)if(!Key(KEY_E))return false;if(!TalkWaiting())return false;for(int i=0;i<8&&strcmp(ChoiceAt(mag_narrative.focus),choice);++i)if(!Key(KEY_DOWN))return false;return Key(KEY_E);}
static bool TalkDone(void){for(int i=0;i<12&&Talking();++i)if(!Key(KEY_E))return false;return !Talking();}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],ttf[1024];
    CHECK(GetTempPathW(1024,base)>0&&GetEnvironmentVariableW(L"WINDIR",ttf,1024)>0);wcscat_s(ttf,1024,L"\\Fonts\\arial.ttf");CHECK(GetFileAttributesW(ttf)!=INVALID_FILE_ATTRIBUTES);
    swprintf_s(folder,1100,L"%lsmag-stage21-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    // --- Kurulum: editor islemleri ---
    CHECK(EdNewProject(folder,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",folder);CHECK(EdOpenProject(manifest));
    CHECK(EdImportFont(ttf,"govde",20)>=0&&EdSetDefaultFont("@font.govde"));                                                        // 21.1 kendi fontu
    CHECK(EdReadyScreens()==ED_READY_SCREENS);                                                                                                       // 21.4 hazir ekranlar (+harita)
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"office_key")>=0&&EdNewContent(MAG_CONTENT_ITEM,"note")>=0&&EdNewContent(MAG_CONTENT_CHARACTER,"guard")>=0&&EdAddGameName("trusted",true));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.office_key")].file,"MAG_ITEM 1\nname OFIS ANAHTARI\ngroup key\ndescription SAG KAPIYI ACAR\nkeep true\n"));
    CHECK(Write(ed.project.entries[EdFindAsset("@item.note")].file,"MAG_ITEM 1\nname NOT\ngroup quest\ndescription KASA KAYDI\npage Kasa kayıtlarını karşılaştır.\\nFarklı satırı bul.\n"));
    CHECK(EdRegisterContent(MAG_CONTENT_MINI,"mini.compare","minis/compare.mag","MAG_MINI 1\ntype documents\ndifficulty 2\nleft KASA 1200\nleft TARIH 12\nright KASA 1200\nright TARIH 13\n",NULL)>=0);  // belge mini oyunu
    // Sablon + varyant (21.5): dusman ve boss, kod kopyalamadan.
    int dog=EdAddContent(MAG_CONTENT_TEMPLATE,"dog","MAG_TEMPLATE 1\nkind enemy\nmax_health 40\ndamage 1\nspeed 60\n");CHECK(dog>=0);
    int boss=EdNewVariant(dog,"boss_dog");CHECK(boss>=0&&EdTemplateSet(boss,"boss","1")&&EdTemplateSet(boss,"max_health","120"));
    // Kosullu diyalog (20.1 araclari): anahtar varsa "Anahtari goster" acilir ve guveni bayrakla yazar.
    int guard=EdFindAsset("@character.guard"),dialogue=EdNewDialogue("guard",guard);CHECK(dialogue>=0&&ExOpen(dialogue)&&ex.kind==EX_DIALOGUE);
    static char names[64][64],labels[64][128];int key_row=-1,n_items=EdDlgChoices(2,names,labels,64);for(int i=0;i<n_items;++i)if(strstr(names[i],"office_key"))key_row=i;CHECK(key_row>=0);
    CHECK(ExDlgSetNode(0,"Dur! Kimsin?"));int n2=ExDlgAddNode(320,40);CHECK(n2==1&&ExDlgSetNode(n2,"Geç."));
    int c1=ExDlgAddChoice(0),c2=ExDlgAddChoice(0);CHECK(c1==0&&c2==1);
    CHECK(ExDlgSetChoice(c1,"Anahtarı göster.",false,false,false)&&ExDlgAddRule(c1,"item",names[key_row],"ge","1")&&ExDlgAddEffect(c1,"flag","trusted","1")&&ExDlgLinkChoice(c1,"n2"));
    CHECK(ExDlgSetChoice(c2,"Hiç.",false,false,false)&&ExSave());ex.active=false;
    // Odalar ve kod: masa (belge), terminal (mini oyun -> anahtar), nobetci (konusma), anahtarli kapi; arena.
    int room=EdFindAsset("@room.start"),arena=EdFindAsset("@room.second"),code=EdFindAsset("@script.main");CHECK(room>=0&&arena>=0&&code>=0);
    CHECK(Write(ed.project.entries[room].file,"MAG_LAYOUT 1\ntitle OFIS\nwalls\nroom 900 600 222B32 120 300\nprop desk 110 280 40 24 6B5A44\nprop terminal 300 280 40 24 4FB3C8\nprop post 500 280 30 24 AABBCC\n"
        "door right 300 @room.second lock @item.office_key\nread desk @item.note\nmini terminal @mini.compare done GiveKey\n"));
    CHECK(Write(ed.project.entries[arena].file,"MAG_LAYOUT 1\ntitle ARENA\nwalls\nroom 900 600 302020 120 300\ndoor left 300 @room.start\n"));
    CHECK(Write(ed.project.entries[code].file,"void Start() { Set(PLAYER, MAX_HEALTH, 100); }\nvoid Game() { PlayerControl(); }\nevent GiveKey() { AddItem(ITEM_OFFICE_KEY, 1); }\n"));
    CHECK(EdBindTalk(room,"post",dialogue));
    CHECK(EdOpenRoom(arena)&&EdPlaceSpawn(dog,600,300)==0&&EdPlaceSpawn(boss,760,300)==1&&EdSave());                              // sahnede sablondan
    {static MagContentGraph g;mag_project=ed.project;MagDataSession(false);MagBuildContentGraph(&g);bool via=false;for(int i=0;i<g.source_count;++i)via=via||strstr(g.sources[i].via,"terminal done");MagGraphFree(&g);CHECK(via);} // kilit analizi mini oyun odulunu gorur
    ed.links_stale=true;EdRefreshLinks();for(int i=0;i<ed_problem_count;++i)if(ed_problems[i].error)fprintf(stderr,"problem: %s\n",ed_problems[i].text);CHECK(ed_problem_errors==0);
    // --- Oyun: gercek girdi ---
    CHECK(EdOpenRoom(room)&&EdPlay(1280,720));wchar_t slot_path[1024];CHECK(MagArchivePath(slot_path,"slot1"));DeleteFileW(slot_path);
    int key=MagContentOrdinal("@item.office_key",MAG_CONTENT_ITEM),note=MagContentOrdinal("@item.note",MAG_CONTENT_ITEM),start=Here();CHECK(key>=0&&note>=0);
    CHECK(!strcmp(mag_font_default,"@font.govde")&&MagFontCurrent()>0&&mag_fonts[MagFontCurrent()].ttf);                            // kendi fontu
    CHECK(Top("ui.main_menu")&&Key(KEY_ENTER)&&mag_screen.count==0);
    // Belge: masada E, iki satir, P kapatir.
    CHECK(Key(KEY_E)&&MagKitReading()&&ItemCount(note)==1&&Key(KEY_P)&&!MagKitReading());
    // Kosullu diyalog anahtarsiz: secenek kilitli; "Hic" ile kapanir.
    CHECK(WalkTo(490)&&Key(KEY_E)&&Talking());for(int i=0;i<8&&!TalkWaiting();++i)CHECK(Key(KEY_E));CHECK(!ChoiceAvailable("c1")&&Pick("c2")&&TalkDone()&&!MagFlag(0));
    // Belge mini oyunu: farkli satiri isaretle, onayla -> anahtar envanterde.
    CHECK(WalkTo(300)&&Key(KEY_E)&&MiniActive()&&Key(KEY_S)&&Key(KEY_SPACE)&&Key(KEY_E)&&!MiniActive()&&Steps(2)&&ItemCount(key)==1);
    // Anahtarla kosullu secenek: guven bayragi.
    CHECK(WalkTo(490)&&Key(KEY_E)&&Talking()&&Pick("c1")&&!strcmp(TalkNode(),"n2")&&TalkDone()&&MagFlag(0));
    // Kayit: menuden 1. yuva.
    CHECK(Key(KEY_P)&&Top("ui.pause")&&Press("saves",true)&&Top("ui.saves")&&Press("save",false)&&Pump()&&GetFileAttributesW(slot_path)!=INVALID_FILE_ATTRIBUTES);
    {GameInput up={0};CHECK(Engine_Step(&up)&&Key(KEY_P)&&Key(KEY_P)&&mag_screen.count==0);}
    // Kilitli kapi: anahtar envanterde, kapidan gecilir (anahtar harcanmaz).
    CHECK(WalkTo(830)&&Key(KEY_E));for(int i=0;i<300&&Here()==start;++i)CHECK(Steps(1));CHECK(Here()==start-1&&ItemCount(key)==1);
    // Arena: sablondan dusman ve boss varyanti.
    {int d=Find("dog"),b=Find("boss_dog");CHECK(d>=0&&b>=0&&Get(d,MAX_HEALTH)==40&&Get(b,MAX_HEALTH)==120&&Get(b,BOSS)==1&&Get(d,BOSS)==0&&Get(b,DAMAGE)==1);
     CHECK(Damage(d,100)&&Steps(2)&&Get(d,HEALTH)==0);}
    // Iki dil: Ingilizce cevirisi; ayarlardan gecilir.
    {static char tsv[4096];const char* dk=mag_narrative_def.dialogues[0].key;
     snprintf(tsv,sizeof(tsv),"item.office_key/name\tOFFICE KEY\ncharacter.guard/name\tGUARD\n%s/n1\tStop! Who are you?\n%s/c1\tShow the key.\nui.pause/resume\tResume\n",dk,dk);CHECK(Write("lang/en.tsv",tsv));}
    CHECK(Key(KEY_P)&&Top("ui.pause")&&Press("settings",true)&&Top("ui.settings")&&Press("english",true)&&!strcmp(LanguageCurrent(),"en"));
    CHECK(!strcmp(MagItemText(key,false),"OFFICE KEY")&&!strcmp(MnCharacterName(&mag_narrative_def.characters[0]),"GUARD")&&!strcmp(MnNodeText(0),"Stop! Who are you?"));
    {char t[256];CHECK(Key(KEY_P)&&Top("ui.pause"));const MagScreenDef* d=MagScreenTop();int r=-1;for(int i=0;i<d->count;++i)if(!strcmp(d->item[i].name,"resume"))r=i;CHECK(r>=0&&!strcmp(MagScreenText(d,&d->item[r],t,sizeof(t)),"Resume"));}
    CHECK(Engine_Draw(&buffer));CHECK(Key(KEY_P)&&mag_screen.count==0);
    // Kayit yukle: ofise, kayit anina; devam: kapidan yeniden gecilir.
    CHECK(LoadGame("slot1")&&Pump());CHECK(Here()==start&&ItemCount(key)==1&&MagFlag(0)&&!RoomVisited(start-1));
    CHECK(Steps(2)&&WalkTo(830)&&Key(KEY_E));for(int i=0;i<300&&Here()==start;++i)CHECK(Steps(1));CHECK(Here()==start-1&&Find("boss_dog")>=0);
    EdStop();DeleteFileW(slot_path);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    (void)Read;
    printf("PASS: %d checks; chapter from an empty project with own TTF font and two languages: document read, conditional dialogue locked then open with the key, document mini game gives the key, save from the menu, locked door with the key, enemy and boss from template and variant, English switch, load and continue.\n",checks);
    return 0;
}
