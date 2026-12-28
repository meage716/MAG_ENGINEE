// Asama 19.2 kabul: Aseprite iceri alma. Ornek dosya (examples/aseprite/walker.aseprite) tek komutla animasyon olur ve
// oynar; etiket -> klip (yon son ekleri, aynalama), slice -> pivot/el, kare sureleri -> fps + time. Yeniden iceri
// almada elle yapilan duzeltmeler (fps, kare suresi, silinen nokta, eklenen olay) korunur. zlib'in uc blok turu,
// indeksli ve gri renk, gizli katman, grup, opaklik, bagli cel denetlenir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static wchar_t root[1100];
static bool Put(const char* file,const char* text){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static char text[EX_BYTES];
static bool Load(const char* file){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);return EdRead(path,text,sizeof(text));}
static bool Has(const char* line){char needle[160];snprintf(needle,sizeof(needle),"\n%s\n",line);return strstr(text,needle)!=NULL;}
static u32 Pixel(const char* image,int x,int y){const MagImage* m=MagImageAt(MagLoadImage(image));return m&&x<m->width&&y<m->height?m->pixels[y*m->width+x]:0xDEADBEEFu;}
int main(void){
    int checks=0;wchar_t base[1024],manifest[1200],sample[1024],v2[1024],indexed[1024],gray[1024];CHECK(GetTempPathW(1024,base)>0);
    CHECK(GetFullPathNameW(L"examples\\aseprite\\walker.aseprite",1024,sample,NULL)&&GetFullPathNameW(L"tests\\fixtures\\walker_v2.aseprite",1024,v2,NULL));
    CHECK(GetFullPathNameW(L"tests\\fixtures\\indexed.aseprite",1024,indexed,NULL)&&GetFullPathNameW(L"tests\\fixtures\\gray.aseprite",1024,gray,NULL));
    // zlib: saklanan blok ve Adler-32 ("abc"); bozuk saglama reddedilir.
    {unsigned char z[]={0x78,0x01,0x01,0x03,0x00,0xFC,0xFF,'a','b','c',0x02,0x4D,0x01,0x27};unsigned char out[3];CHECK(AseInflate(z,sizeof(z),out,3)&&!memcmp(out,"abc",3));z[13]^=1;CHECK(!AseInflate(z,sizeof(z),out,3));}
    // A 256-frame source can move its hand on every frame without a 64-key
    // slice rejection. Check the final frame's coordinates, plus the bound.
    {unsigned char chunk[16+256*20]={0};uint32_t keys=256;uint16_t len=2;
     memcpy(chunk,&keys,4);memcpy(chunk+12,&len,2);chunk[14]='e';chunk[15]='l';
     for(uint32_t i=0;i<256;++i){uint32_t key[5]={i,i%64,40+i%8,1,1};memcpy(chunk+16+i*20,key,20);}
     AseRead q={chunk,sizeof(chunk),0,false};CHECK(AseChunk(&q,0,0x2022)&&!q.bad);
     CHECK(ase.slice_count==1&&ase.slices[0].keys==256);int x=0,y=0;
     CHECK(AseSlicePoint(&ase.slices[0],255,&x,&y)&&x==63&&y==47);AseFree();
     keys=257;memcpy(chunk,&keys,4);AseRead too_many={chunk,sizeof(chunk),0,false};
     CHECK(!AseChunk(&too_many,0,0x2022));AseFree();ed.error[0]=0;}
    swprintf_s(root,1100,L"%lsmag-aseprite-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));{wchar_t rooms[1200];swprintf_s(rooms,1200,L"%ls\\rooms",root);CHECK(CreateDirectoryW(rooms,NULL));}
    CHECK(Put("project.mag","MAG_PROJECT 1\nroom room.yard rooms/yard.mag\n")&&Put("rooms/yard.mag","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\n"));
    swprintf_s(manifest,1200,L"%ls\\project.mag",root);CHECK(EdOpenProject(manifest));
    // Tek komut: sayfa + animasyon.
    int anim=EdImportAseprite(sample,"walker");CHECK(anim>=0&&!strcmp(ed.project.entries[anim].id,"anim.walker")&&EdFindAsset("@image.walker")>=0);
    CHECK(strstr(ase_report,"5 klip")==NULL&&strstr(ase_report,"4 klip")&&!strstr(ase_report,"notlar")); // 27.8a: durum adi olmayan etiket ozel klip
    CHECK(Load("animations/walker.animag")&&!strncmp(text,"MAG_ANIM 1\n# Aseprite'tan üretildi (walker.aseprite)",51));
    CHECK(Has("sheet @image.walker 16 24")&&Has("clip idle 0 0 1 2 loop")&&Has("clip walk 4 0 4 8 loop")&&Has("clip attack 12 0 3 13 once"));
    CHECK(Has("time attack 0 80")&&Has("time attack 2 200")&&!strstr(text,"time walk"));
    CHECK(Has("point pivot walk down 0 8 24")&&Has("point pivot walk right 0 8 24")&&Has("point hand walk down 0 12 13")&&Has("point hand walk right 0 4 13"));
    CHECK(Has("point hand attack down 1 14 11")&&Has("point hand attack down 2 14 11")&&!strstr(text,"point hand walk down 1"));
    // Sayfa: gizli katman yok, golge yari saydam, govde opak; sag satir sol etiketin aynasi; yukari kendi etiketi.
    {const MagImage* m=MagImageAt(MagLoadImage("sprites/walker.png"));CHECK(m&&m->width==64&&m->height==13*4*24);} // 27.8a: ozel klip "notlar" 12 durumun arkasinda
    CHECK(Pixel("sprites/walker.png",0,0)>>24==0&&Pixel("sprites/walker.png",3,22)==0x80000000u&&(Pixel("sprites/walker.png",6,10)>>16&255)==40);
    CHECK((Pixel("sprites/walker.png",6,4*24+10)>>16&255)==50&&Pixel("sprites/walker.png",11,4*24+6)==0xFFFFE600u);
    CHECK(Pixel("sprites/walker.png",3,6*24+6)==0xFFFFE600u&&Pixel("sprites/walker.png",10,7*24+6)==0xFFFFE600u);
    // Editorde acilir (Oynat ile onizlenir) ve motor ayni klibi oynatir.
    CHECK(ExOpen(anim)&&ex.kind==EX_ANIMATION&&ex.anim.clips[MAG_ANIM_ATTACK].timed);
    {int set=MagLoadAnim("animations/walker.animag");CHECK(set>=0&&!MagAnimationError()[0]);MagAnimPose pose={0};pose.enabled=true;pose.set=set;MagRestartPose(&pose);
     MagStepPose(&pose,MAG_ANIM_ATTACK,0,0);MagStepPose(&pose,MAG_ANIM_ATTACK,0,0.09f);CHECK(pose.frame==1);MagStepPose(&pose,MAG_ANIM_ATTACK,0,0.1f);CHECK(pose.frame==2);
     MagStepPose(&pose,MAG_ANIM_ATTACK,0,1);CHECK(pose.frame==2);}
    // Elle duzeltmeler: yurume 12 fps, saldiri son karesi 250 ms, bekleme pivotu silindi, yurumeye olay eklendi.
    CHECK(ExClip(MAG_ANIM_WALK,4,0,4,12,true,16,24,"@image.walker")&&ExFrameTime(MAG_ANIM_ATTACK,2,250));
    CHECK(ExPoint(MAG_POINT_PIVOT,MAG_ANIM_IDLE,0,0,0,0,false,true)&&ExEvent(MAG_ANIM_WALK,1,0,false)&&ExSave());
    // Yeni surum: yurume 6 kare, saldiri son karesi 300 ms, el noktasi yer degistirdi.
    CHECK(EdReimportAseprite(anim,v2));CHECK(strstr(ase_report,"yeniden"));
    CHECK(Load("animations/walker.animag")&&Has("clip walk 4 0 6 12 loop")&&Has("time attack 2 250")&&Has("time attack 1 80"));
    CHECK(!strstr(text,"point pivot idle down")&&Has("point pivot idle left 0 8 24")&&Has("event walk 1 0"));
    CHECK(Has("point hand attack down 1 13 10")&&!strstr(text,"point hand attack down 1 14 11"));
    {const MagImage* m=MagImageAt(MagLoadImage("sprites/walker.png"));CHECK(m&&m->width==96);}
    CHECK(ex.active&&ex.asset==anim&&ex.anim.clips[MAG_ANIM_WALK].count==6&&ex.anim.clips[MAG_ANIM_WALK].fps==12);
    // Ayni kaynakla tekrar: degisiklik yok (taban guncellendi).
    {static char before[EX_BYTES];strcpy_s(before,sizeof(before),text);CHECK(EdReimportAseprite(anim,NULL)&&Load("animations/walker.animag")&&!strcmp(before,text));}
    // Indeksli (saydam indeks, ham + saklanan zlib) ve git-gel etiketi.
    int second=EdImportAseprite(indexed,"cube");CHECK(second>=0&&Load("animations/cube.animag")&&Has("clip idle 0 0 1 10 loop")&&Has("clip run 8 0 2 10 loop"));
    CHECK(Pixel("sprites/cube.png",1,1)==0xFFFF0000u&&Pixel("sprites/cube.png",6,1)>>24==0&&Pixel("sprites/cube.png",8+1,8*8+1)==0xFF00FF00u&&Pixel("sprites/cube.png",8+1,8*8+6)>>24==0);
    // Gri, etiketsiz: butun kareler bekleme; cel kaymasi ve opakligi.
    int third=EdImportAseprite(gray,"ghost");CHECK(third>=0&&Load("animations/ghost.animag")&&Has("clip idle 0 0 2 20 loop")&&Has("time idle 1 150"));
    CHECK(Pixel("sprites/ghost.png",2,1)==0x80C8C8C8u&&Pixel("sprites/ghost.png",1,1)>>24==0&&Pixel("sprites/ghost.png",8,0)==0xFFC8C8C8u);
    // Bozuk dosya ve kullanilan ad: proje degismez.
    int count=ed.project.count;CHECK(EdImportAseprite(sample,"walker")<0&&ed.project.count==count);
    {wchar_t bad[1300];swprintf_s(bad,1300,L"%ls\\bad.aseprite",root);FILE* f=NULL;CHECK(!_wfopen_s(&f,bad,L"wb")&&f);unsigned char junk[200]={0};junk[4]=0xE0;junk[5]=0xA5;junk[6]=1;fwrite(junk,1,sizeof(junk),f);fclose(f);
     CHECK(EdImportAseprite(bad,"bad")<0&&ed.project.count==count&&ed.error[0]);}
    ed.links_stale=true;EdRefreshLinks();CHECK(ed_problem_errors==0);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; aseprite import: zlib (stored/fixed/dynamic), layers, groups, opacity, linked cels, indexed and gray, tags to clips with mirrored directions, slices to points, frame times, re-import keeps manual fixes.\n",checks);
    return 0;
}
