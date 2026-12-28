// Asama 17.4: yeni proje ve icerik yonetimi. Bos klasorden oynanabilir proje; gorsel iceri alma ve yeniden alma;
// dosya adini degistirme (kimlik ve baglantilar korunur, yolla yapilan basvuru tasinir); cogaltma; kullanim arama
// ve denetimli silme (kullanilan icerik silinmez, kayan sabit icin acik onay).
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteBytes(const wchar_t* path,const void* bytes,size_t n){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;bool ok=fwrite(bytes,1,n,f)==n;return fclose(f)==0&&ok;}
static bool FileThere(const wchar_t* path){return GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}
static const unsigned char png[]={0x89,0x50,0x4E,0x47,0x0D,0x0A,0x1A,0x0A,0x00,0x00,0x00,0x0D,0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1F,0x15,0xC4,
    0x89,0x00,0x00,0x00,0x0A,0x49,0x44,0x41,0x54,0x78,0x9C,0x63,0x00,0x01,0x00,0x00,0x05,0x00,0x01,0x0D,0x0A,0x2D,0xB4,0x00,0x00,0x00,0x00,0x49,0x45,0x4E,0x44,0xAE,0x42,0x60,0x82};
int main(void){
    int checks=0;wchar_t base[1024],root[1100],folder[1200],folder_c[1200],manifest[1300],path[1300],image[1300],bad[1300];char text[32768],uses[4096];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(root,1100,L"%lsmag-content-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));
    swprintf_s(folder,1200,L"%ls\\ilk_oyun",root);swprintf_s(folder_c,1200,L"%ls\\c_oyun",root);swprintf_s(manifest,1300,L"%ls\\data\\project.mag",folder);
    // Yeni proje: iki oda, birbirine kapi, betik girisi; bos olmayan klasore yazilmaz.
    CHECK(EdNewProject(folder,false));CHECK(!EdNewProject(folder,false)&&strstr(ed.error,"boş olmalı"));
    CHECK(EdOpenProject(manifest)&&ed.project.count==3&&ed.entry==ED_ENTRY_SCRIPT&&EdOpenRoom(0));
    EdStructureRefresh();CHECK(ed_door_count==1&&!strcmp(ed_doors[0].target,"@room.second")&&EdWallsOn());
    CHECK(EdPlay(960,540)&&Here()==EdRoomHandle(0)&&!Error()[0]);
    {CHECK(Place(PLAYER,1530,440));GameInput input={0};input.e.pressed=true;CHECK(Engine_Step(&input));for(int i=0;i<40;++i)CHECK(Engine_Step(NULL));CHECK(Here()==EdRoomHandle(1));}
    EdStop();
    // C girisli yeni proje: main_game.c (mag.h + content.h), script.main yok.
    CHECK(EdNewProject(folder_c,true));swprintf_s(path,1300,L"%ls\\src\\game\\main_game.c",folder_c);CHECK(EdRead(path,text,sizeof(text))&&strstr(text,"#include \"mag.h\"")&&strstr(text,"Room(ROOM_START)"));
    swprintf_s(path,1300,L"%ls\\data\\project.mag",folder_c);CHECK(EdOpenProject(path)&&EdFindAsset("@script.main")<0&&ed.entry!=ED_ENTRY_SCRIPT);
    CHECK(EdOpenProject(manifest)&&EdOpenRoom(0));
    // Gorsel iceri al: PNG denetimi, addan kimlik, sprites/ altina kopya; acik oda korunur.
    swprintf_s(image,1300,L"%ls\\Dot Image.PNG",root);swprintf_s(bad,1300,L"%ls\\bad.png",root);CHECK(WriteBytes(image,png,sizeof(png))&&WriteBytes(bad,"not a png",9));
    char name[64];EdImageName(image,name,64);CHECK(!strcmp(name,"dot_image"));CHECK(EdImportImage(bad,"bad")<0&&strstr(ed.error,"PNG"));
    int dot=EdImportImage(image,name);CHECK(dot>=0&&!strcmp(ed.project.entries[dot].file,"sprites/dot_image.png")&&ed.loaded&&!strcmp(ed.file,"rooms/start.mag"));
    EdImageName(image,name,64);CHECK(!strcmp(name,"dot_image_2"));CHECK(EdReimportImage(dot,image)&&!EdReimportImage(0,image));
    // Nesne gorseli dosya yoluyla: kullanim bulunur, silme reddedilir.
    {CHECK(EdAdd(false));MagLayout next=ed.doc;strcpy_s(next.props[0].sprite,256,"sprites/dot_image.png");CHECK(EdCommit(&next)&&EdSave());}
    CHECK(EdContentUses(dot,uses,sizeof(uses))==1&&strstr(uses,"rooms/start.mag:"));CHECK(!EdDeleteContent(dot,true,false)&&strstr(ed.error,"kullanılıyor"));
    // Dosya adini degistir: kimlik ayni, yolla yapilan basvuru yeni yola gecer; uzanti turle ayni olmali.
    CHECK(!EdRenameContentFile(dot,"sprites/art/dot.mag")&&strstr(ed.error,"aynı türde"));
    CHECK(EdRenameContentFile(dot,"sprites/art/dot.png"));dot=EdFindAsset("@image.dot_image");CHECK(dot>=0&&!strcmp(ed.project.entries[dot].file,"sprites/art/dot.png"));
    swprintf_s(path,1300,L"%ls\\data\\sprites\\art\\dot.png",folder);CHECK(FileThere(path));CHECK(ed.loaded&&!strcmp(ed.doc.props[0].sprite,"sprites/art/dot.png"));
    swprintf_s(path,1300,L"%ls\\data\\rooms\\start.mag",folder);CHECK(EdRead(path,text,sizeof(text))&&strstr(text,"sprite object_1 sprites/art/dot.png")&&!strstr(text,"dot_image.png"));
    // Acik odanin dosyasi tasinir; oda acik kalir.
    CHECK(EdRenameContentFile(0,"rooms/main/start_room.mag")&&ed.loaded&&!strcmp(ed.file,"rooms/main/start_room.mag")&&!FileThere(path));
    CHECK(EdRead(manifest,text,sizeof(text))&&strstr(text,"room room.start rooms/main/start_room.mag\n")&&strstr(text,"# Kimlikler kalıcı"));
    // Kullanimlar: kapidaki @kimlik ve betikteki sabit adi.
    CHECK(EdContentUses(1,uses,sizeof(uses))==1&&strstr(uses,"rooms/main/start_room.mag:"));
    CHECK(EdContentUses(0,uses,sizeof(uses))==2&&strstr(uses,"rooms/second.mag:")&&strstr(uses,"main.magc:"));
    // Cogalt: ayni klasor ve onek.
    int third=EdDuplicateContent(1,"third");CHECK(third>=0&&!strcmp(ed.project.entries[third].id,"room.third")&&!strcmp(ed.project.entries[third].file,"rooms/third.mag"));
    CHECK(EdDuplicateContent(1,"fourth")>=0&&EdDuplicateContent(1,"third")<0);
    // Denetimli silme: acik oda silinmez; sonraki sabit kayacaksa onay ister.
    CHECK(!EdDeleteContent(0,true,false)&&strstr(ed.error,"açık"));
    third=EdFindAsset("@room.third");CHECK(!EdDeleteContent(third,false,false)&&strstr(ed.error,"kayar"));CHECK(EdDeleteContent(third,true,false)&&EdFindAsset("@room.third")<0);
    swprintf_s(path,1300,L"%ls\\data\\rooms\\third.mag",folder);CHECK(!FileThere(path));CHECK(EdDeleteContent(EdFindAsset("@room.fourth"),false,false));
    {MagLayout next=ed.doc;next.props[0].sprite[0]=0;CHECK(EdCommit(&next)&&EdSave());}CHECK(EdDeleteContent(EdFindAsset("@image.dot_image"),false,false)&&EdFindAsset("@image.dot_image")<0);
    CHECK(EdRead(manifest,text,sizeof(text))&&!strstr(text,"third")&&!strstr(text,"fourth")&&!strstr(text,"image."));
    // Proje hala gecerli ve oynanir.
    CHECK(EdPlay(960,540)&&Here()==EdRoomHandle(0)&&!Error()[0]);EdStop();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;CHECK(!SHFileOperationW(&op)&&!FileThere(root));}
    printf("PASS: %d checks; new project (script and C), image import/reimport, rename keeps links, duplicate, uses and guarded delete.\n",checks);return 0;
}
