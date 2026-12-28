// Asama 19.1 kabul: sprite sayfasi duzenleyici. Klip, kare suresi ve pivot/el/ayak noktalari editorun fare islemleriyle
// (ExSlice / ExClipCells / ExFrameTime / ExPoint; arayuz bunlari surukleme ve tiklamadan cagirir) kurulur; hicbir sayi
// alani yazilmaz. Kaydedilen .animag motorda ayni klibi, sureyi ve noktalari verir.
#include "../src/editor/editor_runtime.h"
#include "../tools/visual_check.c"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static wchar_t root[1100];
static bool Put(const char* file,const char* text){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;size_t n=strlen(text);bool ok=fwrite(text,1,n,f)==n;return fclose(f)==0&&ok;}
static bool Read(const char* file,char* text,size_t cap){wchar_t path[1300];swprintf_s(path,1300,L"%ls\\%hs",root,file);return EdRead(path,text,cap);}
static u32 sheet[64*192];
int main(void){
    int checks=0;wchar_t base[1024],folder[1200],manifest[1200];CHECK(GetTempPathW(1024,base)>0);
    swprintf_s(root,1100,L"%lsmag-sheet-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));swprintf_s(folder,1200,L"%ls\\sprites",root);CHECK(CreateDirectoryW(folder,NULL));
    // 4 x 8 kareli sayfa (16 x 24): her karenin rengi sutun ve satirindan.
    for(int y=0;y<192;++y)for(int x=0;x<64;++x)sheet[y*64+x]=0xFF000000u|(u32)((x/16)*60)<<16|(u32)((y/24)*30)<<8|((x%16==0||y%24==0)?0xFFu:0x40u);
    swprintf_s(folder,1200,L"%ls\\sprites\\walker.png",root);CHECK(VisualSavePng(folder,sheet,64,192));
    CHECK(Put("project.mag","MAG_PROJECT 1\nimage image.walker sprites/walker.png\nroom room.yard rooms/yard.mag\n"));
    swprintf_s(folder,1200,L"%ls\\rooms",root);CHECK(CreateDirectoryW(folder,NULL));CHECK(Put("rooms/yard.mag","MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\n"));
    swprintf_s(manifest,1200,L"%ls\\project.mag",root);CHECK(EdOpenProject(manifest));
    // Secili gorselden yeni animasyon: izgara tahmin edilir (24 yukseklik, 16 genislik), bekleme klibi ilk kare.
    int image=EdFindAsset("@image.walker");CHECK(image>=0);CHECK(ExNewAnimation("walker",EdFindAsset("@room.yard"))<0); // gorsel degil
    CHECK(ExNewAnimation("Walker",image)<0); // gecersiz ad
    int anim=ExNewAnimation("walker",image);CHECK(anim>=0&&!strcmp(ed.project.entries[anim].file,"animations/walker.animag"));
    CHECK(ExOpen(anim)&&ex.kind==EX_ANIMATION&&ex.anim.width==16&&ex.anim.height==24&&ex.anim.clips[MAG_ANIM_IDLE].defined);
    // Sayfayi bol: yanlis cizilen ilk kare gorselin bolenine oturur; dogrusu tekrar cizilir.
    CHECK(ExSlice(30,50)&&ex.anim.width==32&&ex.anim.height==48);CHECK(!ExSlice(64,96)&&ex.anim.width==32); // dort yon satiri sigmaz
    CHECK(ExSlice(15,23)&&ex.anim.width==16&&ex.anim.height==24);
    // Klip: sol yon satirinda (5) sagdan sola dort kare surukle -> ilk yon satiri 4, sutun 0, 4 kare.
    CHECK(ExClipCells(MAG_ANIM_WALK,1,3,5,0));{const MagAnimClip* c=&ex.anim.clips[MAG_ANIM_WALK];CHECK(c->defined&&c->row==4&&c->column==0&&c->count==4&&c->fps==8&&c->loop);}
    CHECK(ExClipCells(MAG_ANIM_ATTACK,0,1,0,2)&&!ex.anim.clips[MAG_ANIM_ATTACK].loop&&ex.anim.clips[MAG_ANIM_ATTACK].count==2);
    CHECK(!ExClipCells(MAG_ANIM_RUN,0,0,6,1)&&!ex.anim.clips[MAG_ANIM_RUN].defined);   // dort yon satiri sayfadan tasar
    CHECK(!ExClipCells(MAG_ANIM_RUN,2,0,1,1)&&!ex.anim.clips[MAG_ANIM_RUN].defined);   // sag yon icin ustte satir yok
    // Kare suresi: seritte kenar surukleme (10 ms adim); esit sureye donunce kayit kalkar.
    CHECK(ExFrameTime(MAG_ANIM_WALK,2,243)&&ex.anim.clips[MAG_ANIM_WALK].ms[2]==240&&ExFrameMs(MAG_ANIM_WALK,1)==125);
    CHECK(ExFrameTime(MAG_ANIM_WALK,2,121)&&!ex.anim.clips[MAG_ANIM_WALK].ms[2]&&!strstr(ex.text,"time walk 2"));
    CHECK(ExFrameTime(MAG_ANIM_WALK,3,300)&&ExFrameTime(MAG_ANIM_WALK,1,60)&&ExFrameMs(MAG_ANIM_WALK,3)==300&&ExFrameMs(MAG_ANIM_WALK,1)==60);
    CHECK(!ExFrameTime(MAG_ANIM_RUN,0,100));
    // Noktalar: tiklanan piksel; "tum kareler" ilk kareye yazar, ozel kareler silinir; sag tik siler.
    CHECK(ExPoint(MAG_POINT_HAND,MAG_ANIM_WALK,0,3,12,13,false,false)&&ex.anim.points[MAG_POINT_HAND][MAG_ANIM_WALK][0][3].defined);
    CHECK(ExPoint(MAG_POINT_PIVOT,MAG_ANIM_WALK,0,2,7,20,false,false));
    CHECK(ExPoint(MAG_POINT_PIVOT,MAG_ANIM_WALK,0,1,8,24,true,false));
    {const MagAnimPoint* p=MagAnimPointAt(&ex.anim,MAG_POINT_PIVOT,MAG_ANIM_WALK,0,2);CHECK(p&&p->x==8&&p->y==24&&!ex.anim.points[MAG_POINT_PIVOT][MAG_ANIM_WALK][0][2].defined);}
    CHECK(ExPoint(MAG_POINT_FOOT,MAG_ANIM_WALK,1,0,99,-5,false,false)&&ex.anim.points[MAG_POINT_FOOT][MAG_ANIM_WALK][1][0].x==16&&ex.anim.points[MAG_POINT_FOOT][MAG_ANIM_WALK][1][0].y==0); // kareye kirpilir
    CHECK(ExPoint(MAG_POINT_FOOT,MAG_ANIM_WALK,1,0,0,0,false,true)&&!ex.anim.points[MAG_POINT_FOOT][MAG_ANIM_WALK][1][0].defined);
    CHECK(!ExPoint(MAG_POINT_HAND,MAG_ANIM_WALK,0,4,1,1,false,false));
    CHECK(ExEvent(MAG_ANIM_WALK,3,1,false));
    // Klip kisalinca disarda kalan sure, nokta ve olay budanir; digerleri kalir.
    CHECK(ExClipCells(MAG_ANIM_WALK,0,0,4,1)&&ex.anim.clips[MAG_ANIM_WALK].count==2);
    CHECK(!ex.anim.clips[MAG_ANIM_WALK].ms[3]&&ex.anim.clips[MAG_ANIM_WALK].ms[1]==60&&!ex.anim.points[MAG_POINT_HAND][MAG_ANIM_WALK][0][3].defined&&ex.anim.points[MAG_POINT_PIVOT][MAG_ANIM_WALK][0][0].defined&&ex.anim.event_count==0);
    // Her islem tek geri alma adimi; geri/ileri ayni metni verir.
    char now[EX_BYTES];strcpy_s(now,sizeof(now),ex.text);CHECK(ExHistory(false)&&ex.anim.clips[MAG_ANIM_WALK].count==4&&ExHistory(true)&&!strcmp(ex.text,now));
    CHECK(ExSave()&&!ExDirty());
    // Diskteki dosya motorda gecerli: ayni klip, sure ve pivot.
    {static char text[EX_BYTES];char picture[256];static MagAnimSet loaded;CHECK(Read("animations/walker.animag",text,sizeof(text))&&strstr(text,"# Editörde oluşturuldu"));
     CHECK(MagParseAnim(text,&loaded,picture)&&!strcmp(picture,"@image.walker")&&loaded.clips[MAG_ANIM_WALK].row==4&&loaded.clips[MAG_ANIM_WALK].count==2);
     CHECK(loaded.clips[MAG_ANIM_WALK].timed&&fabsf(MagClipLength(&loaded.clips[MAG_ANIM_WALK])-0.185f)<1e-4f&&MagClipFrameAt(&loaded.clips[MAG_ANIM_WALK],0.15f)==1);
     const MagAnimPoint* p=MagAnimPointAt(&loaded,MAG_POINT_PIVOT,MAG_ANIM_WALK,0,1);CHECK(p&&p->x==8&&p->y==24);}
    // Proje denetimi: animasyon ve gorsel bagi temiz.
    ed.links_stale=true;EdRefreshLinks();CHECK(ed_problem_errors==0);
    // Temizlik
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; sprite sheet editor: slice by drawing a cell, clip by dragging cells, frame time by dragging, pivot/hand/foot by clicking, pruning, undo, engine reads the result.\n",checks);
    return 0;
}
