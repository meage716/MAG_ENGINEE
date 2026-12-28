// Asama 17 kabul akisi (eski 14): bos projede iki oda, kilitli kapi ve anahtar; kapiya fonksiyon bagla; koda git ve
// koddan nesneye geri don; Oynat'ta anahtarla gec; yeniden acinca sahne ve baglantilar ayni; icerik dosyasinin adi
// degisir, baglanti kopmaz; kaydetmeden kapanan editorun taslagi kurtarilir. Hepsi editor modeliyle, ekransiz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteText(const wchar_t* path,const char* text){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
// Oyuncuyu yerlestir, E'ye bas, 40 adim ilerle.
static bool UseAt(f32 x,f32 y){if(!Place(PLAYER,x,y))return false;GameInput input={0};input.e.pressed=true;if(!Engine_Step(&input))return false;for(int i=0;i<40;++i)if(!Engine_Step(NULL))return false;return true;}
int main(void){
    int checks=0;wchar_t base[1024],root[1100],folder[1200],manifest[1300],script[1300];char uses[2048];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(root,1100,L"%lsmag-acceptance-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));
    swprintf_s(folder,1200,L"%ls\\kabul",root);swprintf_s(manifest,1300,L"%ls\\data\\project.mag",folder);swprintf_s(script,1300,L"%ls\\data\\main.magc",folder);
    // 1. Bos projede iki oda (kapiyla bagli), anahtar esyasi ve sandik.
    CHECK(EdNewProject(folder,false)&&EdOpenProject(manifest)&&EdOpenRoom(0));
    // item.key motorun ITEM_BRASS_KEY sabitiyle (esya grubu) cakisir: editor reddeder.
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"key")<0&&strstr(ed.error,"motorun kullandığı"));
    int key=EdNewContent(MAG_CONTENT_ITEM,"brass_key");CHECK(key>=0&&ed.loaded&&!strcmp(ed.file,"rooms/start.mag"));
    CHECK(EdAdd(false));{MagLayout next=ed.doc;next.props[0].x=400;next.props[0].y=420;CHECK(EdCommit(&next));}
    char chest[32];strcpy_s(chest,32,ed.doc.props[0].name);
    // 2. Yazilimci kisa fonksiyonlari yazar: sandik anahtari verir, kapi anahtarla acilir.
    CHECK(WriteText(script,"event TakeKey() { if (ItemCount(ITEM_BRASS_KEY) == 0) { AddItem(ITEM_BRASS_KEY, 1); } }\n"
                           "event OpenDoor() { if (ItemCount(ITEM_BRASS_KEY) > 0) { Go(Self()); } }\n"
                           "void Start() { Room(ROOM_START); }\nvoid Game() { PlayerControl(); }\n"));
    EdScanEvents();CHECK(EdEventIndex("OpenDoor")>=0&&ed_events[EdEventIndex("OpenDoor")].line==2);
    // 3. Tasarimci baglar: sandiga TakeKey, kapiya OpenDoor (kapi kilitli olur).
    CHECK(EdSetLink(chest,"use","TakeKey"));EdStructureRefresh();CHECK(ed_door_count==1&&EdStructureEvent(ed_doors[0].row,"use","OpenDoor"));
    // 4. Kapidan koda (kart: olay ve tanim satiri), koddan nesneye (kullanim listesi).
    EdPick(ED_PICK_DOOR,0);{bool found=false;int n=EdObjectCard();for(int i=0;i<n;++i)if(!strcmp(ed_card[i].function,"OpenDoor")&&ed_card[i].line==2&&wcsstr(ed_card[i].path,L"main.magc"))found=true;CHECK(found);}
    EdSelect(0);{bool found=false;int n=EdObjectCard();for(int i=0;i<n;++i)if(!strcmp(ed_card[i].function,"TakeKey"))found=true;CHECK(found);}
    CHECK(EdEventUses("OpenDoor",uses,sizeof(uses))==1&&strstr(uses,"room.start: door right 450 use"));
    CHECK(EdEventUses("TakeKey",uses,sizeof(uses))==1&&strstr(uses,chest));
    // 5. Editor kaydetmeden kapanir (cokme): taslak kalir, oda yeniden acilinca kurtarilir; Geri al kayitli hale doner.
    CHECK(EdDirty()&&EdWriteDraft()&&EdDraftExists(ed.file));
    ed.doc=ed.saved;strcpy_s(ed.extras,sizeof(ed.extras),ed.saved_extras);CHECK(EdOpenProject(manifest)&&EdOpenRoom(0)&&!EdDirty()&&ed.doc.count==0);
    {bool stale=true;CHECK(EdDraftExists(ed.file)&&EdRecoverDraft(&stale)&&!stale&&EdDirty()&&ed.doc.count==1&&strstr(ed.extras,"use OpenDoor"));}
    CHECK(EdUndo()&&!EdDirty()&&ed.doc.count==0);CHECK(EdRedo()&&EdDirty());
    CHECK(EdSave()&&!EdDirty()&&!EdDraftExists(ed.file));
    // 6. Oynat: anahtarsiz kapi gecilmez; sandiktan anahtar alinir; kapidan ikinci odaya gecilir.
    CHECK(EdPlay(960,540)&&Here()==EdRoomHandle(0)&&!Error()[0]);
    CHECK(UseAt(1530,440)&&Here()==EdRoomHandle(0)&&ItemCount(0)==0);
    CHECK(UseAt(350,400)&&ItemCount(0)==1);
    CHECK(UseAt(1530,440)&&Here()==EdRoomHandle(1));EdStop();
    // 7. Yeniden ac: sahne ve baglantilar ayni.
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(0)&&ed.doc.count==1&&!strcmp(ed.doc.props[0].name,chest)&&ed.doc.props[0].x==400);
    {char link[64];sprintf_s(link,sizeof(link),"on %s use TakeKey",chest);CHECK(strstr(ed.extras,link)&&strstr(ed.extras,"door right 450 @room.second use OpenDoor"));}
    // 8. Icerik dosyalarinin adi degisir: kimlikler ayni, baglanti kopmaz, oyun ayni oynanir.
    CHECK(EdRenameContentFile(EdFindAsset("@room.second"),"rooms/levels/hall.mag"));CHECK(EdRenameContentFile(EdFindAsset("@item.brass_key"),"items/keys/brass.mag"));
    EdScanEvents();EdLinksRefresh();EdStructureRefresh();CHECK(EdBrokenLinks()==0&&!strcmp(ed_doors[0].target,"@room.second")&&!strcmp(ed.project.entries[EdFindAsset("@room.second")].file,"rooms/levels/hall.mag"));
    CHECK(EdPlay(960,540)&&!Error()[0]&&UseAt(350,400)&&ItemCount(0)==1&&UseAt(1530,440)&&Here()==EdRoomHandle(EdFindAsset("@room.second")));EdStop();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;CHECK(!SHFileOperationW(&op));}
    printf("PASS: %d checks; stage 17 acceptance: two rooms, locked door and key, links, code<->object, draft recovery, play, reopen and rename.\n",checks);return 0;
}
