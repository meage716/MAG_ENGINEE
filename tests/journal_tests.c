// Asama 25.1b: ortak geri al/yinele ve icerik taslagi. Dosya gunlugu (yeni icerik, yeniden iceri alma, tasima)
// oda ve icerik belgesinin bellekteki gecmisiyle tek sirada; kaydedilmemis oda varken odayi etkileyen dosya adimi
// reddedilir; yeni eylem yinelemeyi siler; 100 adim siniri; proje disi dosyalar ve baska proje gunluge girmez.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,ed.error);return 1;}}while(0)
static bool WriteBytes(const wchar_t* path,const void* bytes,size_t n){FILE* f=NULL;if(_wfopen_s(&f,path,L"wb"))return false;bool ok=fwrite(bytes,1,n,f)==n;return fclose(f)==0&&ok;}
static bool FileThere(const wchar_t* path){return GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}
static bool SameBytes(const wchar_t* path,const void* bytes,size_t n){FILE* f=NULL;if(_wfopen_s(&f,path,L"rb"))return false;unsigned char got[256];size_t k=fread(got,1,sizeof(got),f);fclose(f);return k==n&&!memcmp(got,bytes,n);}
static const unsigned char png[]={0x89,0x50,0x4E,0x47,0x0D,0x0A,0x1A,0x0A,0x00,0x00,0x00,0x0D,0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1F,0x15,0xC4,
    0x89,0x00,0x00,0x00,0x0A,0x49,0x44,0x41,0x54,0x78,0x9C,0x63,0x00,0x01,0x00,0x00,0x05,0x00,0x01,0x0D,0x0A,0x2D,0xB4,0x00,0x00,0x00,0x00,0x49,0x45,0x4E,0x44,0xAE,0x42,0x60,0x82};
int main(void){
    int checks=0;wchar_t base[1024],root[1100],folder[1200],other[1200],manifest[1300],path[1300],image[1300],image2[1300],dot[1300],moved[1300],scratch[1300],outside[1300];
    static char before[32768],text[32768],text0[EX_BYTES],edited[EX_BYTES];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(root,1100,L"%lsmag-journal-%lu",base,GetCurrentProcessId());CHECK(CreateDirectoryW(root,NULL));
    swprintf_s(folder,1200,L"%ls\\oyun",root);swprintf_s(other,1200,L"%ls\\baska",root);swprintf_s(manifest,1300,L"%ls\\data\\project.mag",folder);
    swprintf_s(image,1300,L"%ls\\dot.png",root);swprintf_s(image2,1300,L"%ls\\dot2.png",root);swprintf_s(dot,1300,L"%ls\\data\\sprites\\dot.png",folder);
    swprintf_s(moved,1300,L"%ls\\data\\sprites\\art\\dot.png",folder);swprintf_s(scratch,1300,L"%ls\\data\\scratch.txt",folder);swprintf_s(outside,1300,L"%ls\\outside.txt",folder);
    unsigned char png2[sizeof(png)+4];memcpy(png2,png,sizeof(png));memset(png2+sizeof(png),7,4);
    CHECK(WriteBytes(image,png,sizeof(png))&&WriteBytes(image2,png2,sizeof(png2)));
    CHECK(EdNewProject(folder,false)&&EdNewProject(other,false)&&EdOpenProject(manifest)&&EdOpenRoom(0));
    CHECK(EdRead(manifest,before,sizeof(before)));

    // 1) Dosya adimi: yeni gorsel = PNG kopyasi + project.mag, tek adim. Geri al ikisini de geri getirir, oda acik kalir.
    EdJournalBreak();int asset=EdImportImage(image,"dot");
    CHECK(asset>=0&&ed_journal.undo_count==1&&ed_journal.undo[0]->count==2&&FileThere(dot));
    CHECK(EdUndoNext(false)==ED_UNDO_FILES&&EdUndoAll(false)==ED_UNDO_FILES);
    CHECK(!FileThere(dot)&&EdRead(manifest,text,sizeof(text))&&!strcmp(text,before)&&EdFindAsset("@image.dot")<0);
    CHECK(ed.loaded&&!strcmp(ed.file,"rooms/start.mag")&&strstr(ed_journal.last,"Geri alındı"));
    CHECK(EdUndoNext(true)==ED_UNDO_FILES&&EdUndoAll(true)==ED_UNDO_FILES&&SameBytes(dot,png,sizeof(png))&&EdFindAsset("@image.dot")>=0);
    CHECK(EdUndoAll(true)==ED_UNDO_NONE&&strstr(ed_journal.last,"yok"));

    // 2) Tek sira: oda adimi (bellekte), sonra dosya adimi (ikili dosya). Geri al once dosyayi, sonra odayi; oda gecmisi korunur.
    EdJournalBreak();CHECK(EdAdd(false)&&ed.doc.count==1&&EdSave());
    EdJournalBreak();asset=EdFindAsset("@image.dot");CHECK(EdReimportImage(asset,image2)&&SameBytes(dot,png2,sizeof(png2)));
    CHECK(EdUndoAll(false)==ED_UNDO_FILES&&SameBytes(dot,png,sizeof(png))&&ed.doc.count==1);
    CHECK(EdUndoAll(false)==ED_UNDO_ROOM&&ed.doc.count==0&&EdDirty());
    CHECK(EdUndoAll(true)==ED_UNDO_ROOM&&ed.doc.count==1&&!EdDirty());
    CHECK(EdUndoAll(true)==ED_UNDO_FILES&&SameBytes(dot,png2,sizeof(png2)));

    // 3) Icerik belgesi ayni sirada; Kaydet gunluge girmez.
    int script=EdFindAsset("@script.main");CHECK(script>=0&&ExOpen(script));strcpy_s(text0,sizeof(text0),ex.text);
    sprintf_s(edited,sizeof(edited),"%s\n// bir\n",text0);
    EdJournalBreak();CHECK(ExCommit(edited)&&ExDirty()&&EdUndoNext(false)==ED_UNDO_CONTENT);
    CHECK(EdUndoAll(false)==ED_UNDO_CONTENT&&!strcmp(ex.text,text0)&&EdUndoAll(true)==ED_UNDO_CONTENT&&!strcmp(ex.text,edited));
    int groups=ed_journal.undo_count;CHECK(ExSave()&&!ExDirty()&&ed_journal.undo_count==groups);

    // 4) Icerik taslagi: kaydedilmemis metin build/editor-drafts/ altina; "cokme" sonrasi acilinca kurtarilir, Kaydet siler.
    sprintf_s(edited,sizeof(edited),"%s\n// iki\n",ex.text);CHECK(ExCommit(edited)&&ExWriteDraft()&&ExDraftExists());
    ex.active=false;CHECK(ExOpen(script)&&!ExDirty()&&ExDraftExists());
    {bool stale=true;CHECK(ExRecoverDraft(&stale)&&!stale&&ExDirty()&&!strcmp(ex.text,edited));}
    CHECK(ExSave()&&!ExDraftExists()&&!ExWriteDraft());
    ex.active=false;

    // 5) Kaydedilmemis oda varken odayi/projeyi etkileyen dosya adimi reddedilir; oda geri alinca dosya adimi gelir.
    EdJournalBreak();CHECK(EdRenameContentFile(asset,"sprites/art/dot.png")&&FileThere(moved)&&!FileThere(dot));
    {MagLayoutProp p=ed.doc.props[0];CHECK(EdMove(0,(int)p.x+16,(int)p.y)&&EdDirty());}
    CHECK(!EdJournalApply(false)&&strstr(ed.error,"kaydedilmemiş")&&FileThere(moved));
    CHECK(EdUndoAll(false)==ED_UNDO_ROOM&&!EdDirty());
    CHECK(EdUndoAll(false)==ED_UNDO_FILES&&FileThere(dot)&&!FileThere(moved)&&!strcmp(ed.project.entries[EdFindAsset("@image.dot")].file,"sprites/dot.png"));

    // 6) Yeni eylem yinelemeyi siler.
    CHECK(ed_journal.redo_count==1);EdJournalBreak();CHECK(EdImportImage(image,"dot_b")>=0&&ed_journal.redo_count==0&&EdUndoNext(true)==ED_UNDO_NONE);

    // 7) Proje disi yazma (build/, proje klasorunun ustu) gunluge girmez.
    groups=ed_journal.undo_count;EdJournalBreak();CHECK(EdWriteText(outside,"x")&&ed_journal.undo_count==groups);
    CHECK(EdWriteDraft()==false&&ed_journal.undo_count==groups);

    // 8) Sinir: 120 adimdan son 100'u tutulur; hepsi geri alininca dosya 20. adimdan onceki halde.
    for(int i=0;i<120;++i){char n[16];sprintf_s(n,sizeof(n),"%d",i);EdJournalBreak();CHECK(EdWriteText(scratch,n));}
    CHECK(ed_journal.undo_count==ED_JOURNAL_GROUPS);
    for(int i=0;i<ED_JOURNAL_GROUPS;++i)CHECK(EdUndoAll(false)==ED_UNDO_FILES);
    CHECK(EdRead(scratch,text,sizeof(text))&&!strcmp(text,"19")&&ed_journal.undo_count==0&&ed_journal.redo_count==ED_JOURNAL_GROUPS);
    CHECK(EdUndoAll(false)==ED_UNDO_NONE||EdUndoNext(false)==ED_UNDO_NONE);

    // 9) Baska proje acilinca gunluk bosalir (eski projenin dosyalarina yazilmaz).
    swprintf_s(path,1300,L"%ls\\data\\project.mag",other);CHECK(EdOpenProject(path)&&EdUndoAll(true)==ED_UNDO_NONE&&ed_journal.redo_count==0);
    CHECK(EdRead(scratch,text,sizeof(text))&&!strcmp(text,"19"));

    EdJournalClear();
    {wchar_t from[1110]={0};wcscpy_s(from,1100,root);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; one undo order across room, content and file steps (import, reimport, move), unsaved room blocks file undo, new action clears redo, 100-step limit, outside files and other projects ignored, content draft recovery.\n",checks);
    return 0;
}
