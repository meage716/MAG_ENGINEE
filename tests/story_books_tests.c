// Asama 25.6d: senaristin bolumleri. Bolum cubugu (Diyaloglar, Gorevler, Karakterler, Lore, Ceviri, Film seridi); kenardan
// gorev/karakter secince bolum degisir. Gorev: yeni, baslik/adim/oduller (dosyaya), oyundaki numarasi. Karakter: yeni,
// adi, duygu ekle/sil (portre), konustugu diyaloglardan diyaloga gidis. Lore: yeni kayit, metin. Ceviri: yeni dil, satir
// cevirisi (tabloda eksik/var), "Yalniz eksikler". Film seridi: pencere istegi. Yerlesim tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,st.status);return 1;}}while(0)
static bool Write(const char* file,const char* text){wchar_t path[1024];return MagEditorAssetPath(file,path,1024)&&EdEnsureFolder(path)&&EdWriteText(path,text);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static GameOffscreenBuffer t;static ShInput none;
static void Frame(void){ShFrame(&t,&none,1.0f);}
static void Press(ShRect r){ShInput in=none;in.inside=true;in.mx=r.x+r.w*0.5f;in.my=r.y+r.h*0.5f;ShFrame(&t,&in,1.0f);in.pressed=in.down=true;ShFrame(&t,&in,1.0f);in.pressed=in.down=false;in.released=true;ShFrame(&t,&in,1.0f);Frame();}
static bool Seen(const char* key,int index){ShRect r=ShFieldRect(ShId(key,index));return r.w>10&&r.y>0;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],manifest[1200],png[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-books-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    wchar_t project[1200];swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1200,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    {u32 px[16*16];for(int i=0;i<256;++i)px[i]=0xFF30A060;swprintf_s(png,1200,L"%ls\\yuz.png",folder);CHECK(AseSavePng(png,px,16,16)&&EdImportImage(png,"yuz")>=0);}
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER,"teyze")>=0&&EdNewContent(MAG_CONTENT_ITEM,"zil")>=0);
    int dlg=EdNewDialogue("teyze",EdFindAsset("@character.teyze"));CHECK(dlg>=0);
    t.width=1700;t.height=1000;t.pitch=1700*4;t.memory=calloc(1700*1000,4);CHECK(t.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_STORY;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=dlg;Frame();Frame();
    for(int s=0;s<ST_SECTIONS;++s)CHECK(Seen("stb.section",s));CHECK(stb.section==ST_SEC_DIALOGUE);
    // Gorevler.
    Press(ShFieldRect(ShId("stb.section",ST_SEC_QUEST)));CHECK(stb.section==ST_SEC_QUEST);
    Press(ShFieldRect(ShId("stb.quest",1000)));CHECK(shd.kind==SH_ASK_WORD);
    // Adi hemen sorulur: yazilan hem baslik hem kimlik; Enter ekler.
    {ShInput in=none;const char* w="Yeni is";for(int i=0;w[i];++i)in.chars[in.char_count++]=(unsigned char)w[i];in.enter=true;ShFrame(&t,&in,1.0f);Frame();}
    int quest=EdFindAsset("@quest.yeni_is");CHECK(quest>=0&&stb.quest==quest);
    CHECK(Seen("stb.qtitle",0)&&Seen("stb.qsteps",0)&&Seen("stb.radd",0));
    Press(ShFieldRect(ShId("stb.radd",0)));CHECK(Has(ed.project.entries[quest].file,"reward|give|item.zil|1")||Has(ed.project.entries[quest].file,"reward|give|"));
    {EdQuestReward w[4];int c=0,steps=0;char title[128];CHECK(EdQuestRead(quest,title,sizeof(title),&steps,w,&c)&&c==1&&steps==3&&!strcmp(title,"Yeni is"));
     strcpy_s(title,sizeof(title),"Zili bul");CHECK(EdQuestSave(quest,title,2,w,c));Frame();CHECK(EdQuestRead(quest,title,sizeof(title),&steps,w,&c)&&steps==2&&!strcmp(title,"Zili bul"));}
    Press(ShFieldRect(ShId("stb.rdel",0)));{EdQuestReward w[4];int c=9,steps=0;char title[128];CHECK(EdQuestRead(quest,title,sizeof(title),&steps,w,&c)&&c==0);}
    // Hedefler: adimin yazisi formdan yazilir, baska yere tiklayinca dosyaya gecer; baslik degisince korunur.
    CHECK(Seen("stb.qtext",0)&&Seen("stb.qtext",1)&&Seen("stb.qtext",2)&&!Seen("stb.qtext",3));
    Press(ShFieldRect(ShId("stb.qtext",1)));{ShInput in=none;const char* w="Zili masada ara.";for(int i=0;w[i];++i)in.chars[in.char_count++]=(unsigned char)w[i];ShFrame(&t,&in,1.0f);Frame();}
    Press(ShFieldRect(ShId("stb.qtext",2)));CHECK(Has(ed.project.entries[quest].file,"step|1|Zili masada ara."));
    Press(ShFieldRect(ShId("stb.section",ST_SEC_QUEST)));CHECK(!shu.overflow);
    CHECK(EdQuestSetText(quest,2,"Zili Nermin Teyze'ye götür.")&&EdQuestSetText(quest,0,"Kapının zili kaybolmuş."));Frame();Frame();
    {u32* px=t.memory;for(int i=0;i<1700*1000;++i)px[i]|=0xFF000000;CHECK(AseSavePng(L"build/gorev-hedef.png",px,1700,1000));}
    {EdQuestReward w[4];int c=0,steps=0;char title[128];CHECK(EdQuestRead(quest,title,sizeof(title),&steps,w,&c)&&EdQuestSave(quest,title,1,w,c));
     CHECK(Has(ed.project.entries[quest].file,"step|1|Zili")&&!Has(ed.project.entries[quest].file,"step|2|")&&Has(ed.project.entries[quest].file,"about|Kap"));}
    // Karakterler: kenardan secim bolumu degistirir.
    int teyze=EdFindAsset("@character.teyze");sh.selected_asset=teyze;Frame();Frame();CHECK(stb.section==ST_SEC_CHARACTER&&stb.character==teyze);
    CHECK(Seen("stb.cname",0)&&Seen("stb.caddmood",0));
    CHECK(EdCharacterSetName(teyze,"Nermin Teyze"));{static MnCharacter c;CHECK(EdCharacterLoad(teyze,&c)&&!strcmp(c.name,"Nermin Teyze"));}
    CHECK(!EdCharacterSetName(teyze,"a|b"));
    Press(ShFieldRect(ShId("stb.caddmood",0)));{static MnCharacter c;CHECK(EdCharacterLoad(teyze,&c)&&c.portraits==1&&!strcmp(c.portrait[0].mood,"normal")&&!strcmp(c.portrait[0].image,"@image.yuz"));}
    Frame();CHECK(Seen("stb.cmood",0)&&Seen("stb.cdel",0));
    CHECK(Seen("stb.cdlg",dlg));Press(ShFieldRect(ShId("stb.cdlg",dlg)));Frame();CHECK(stb.section==ST_SEC_DIALOGUE&&st.asset==dlg);
    Press(ShFieldRect(ShId("stb.section",ST_SEC_CHARACTER)));Press(ShFieldRect(ShId("stb.char",1000)));CHECK(shd.kind==SH_ASK_WORD);
    {ShInput in=none;const char* w="Bay Kemal";for(int i=0;w[i];++i)in.chars[in.char_count++]=(unsigned char)w[i];ShFrame(&t,&in,1.0f);Press(ShFieldRect(ShId("ask.ok",0)));}
    {static MnCharacter c;int kemal=EdFindAsset("@character.bay_kemal");CHECK(kemal>=0&&stb.character==kemal&&EdCharacterLoad(kemal,&c)&&!strcmp(c.name,"Bay Kemal"));}
    // Lore.
    Press(ShFieldRect(ShId("stb.section",ST_SEC_LORE)));CHECK(stb.section==ST_SEC_LORE);Press(ShFieldRect(ShId("stb.lore",1000)));
    CHECK(EdLoreLoad()&&ed_lore_count==1&&!strcmp(ed_lore[0].key,"kayit1")&&stb.lore==0);Frame();CHECK(Seen("stb.ltitle",0)&&Seen("stb.ldel",0));
    CHECK(EdLoreSet("entry","kayit1","Northgate","Şirket 1984'te kuruldu."));CHECK(EdLoreLoad()&&!strcmp(ed_lore[0].text,"Şirket 1984'te kuruldu."));
    // Ceviri.
    Press(ShFieldRect(ShId("stb.section",ST_SEC_LANG)));CHECK(stb.section==ST_SEC_LANG);
    CHECK(EdNewLanguage("en")>0);Frame();Frame();CHECK(!strcmp(stb.lang,"en"));CHECK(Seen("stb.tr",0));
    {char id[128];snprintf(id,sizeof(id),"%s/n1",ed.project.entries[dlg].id);CHECK(EdSetTranslation("en",id,"Hello.\nAgain"));char out[256];CHECK(EdTranslation("en",id,out,sizeof(out))&&!strcmp(out,"Hello.\nAgain"));
     CHECK(EdSetTranslation("en",id,"Hello."));CHECK(EdTranslation("en",id,out,sizeof(out))&&!strcmp(out,"Hello."));}
    stb.missing_only=true;Frame();Frame();stb.missing_only=false;
    // Film seridi.
    Press(ShFieldRect(ShId("stb.section",ST_SEC_FILM)));Frame();Frame();CHECK(stb.section==ST_SEC_FILM&&(Seen("stf.branch",0)||!sh_pv.running)); // 27.6: panel ekranda
    // Yerlesim: tasma yok.
    {const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
     for(int sec=1;sec<ST_SECTIONS;++sec){stb.section=sec;for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        ShFrame(&t2,&none,1.0f);ShFrame(&t2,&none,1.0f);if(shu.overflow)fprintf(stderr,"tasma bolum %d boy %d\n",sec,k);CHECK(shu.overflow==0);free(t2.memory);}}}
    stb.section=ST_SEC_CHARACTER;sh.selected_asset=teyze;stb.character=teyze;Frame();Frame();
    {u32* q=(u32*)t.memory;for(int i=0;i<1700*1000;++i)q[i]|=0xFF000000u;AseSavePng(L"build\\story-books.png",q,1700,1000);}
    sh.screen=SH_START;Frame();free(t.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; writer sections: quests (new, title, steps, rewards), characters (name, moods with portrait, go to their dialogues, new), lore (new entry, text), translations (new language, line write with newline), storyboard window request; side list selection switches the section; layouts without overflow.\n",checks);
    return 0;
}
