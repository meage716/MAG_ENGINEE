// 27.5d: Animator yalniz hazir animasyonu alir (otomatik uretim yok). Aseprite karakterinde klip secici, secili klibin durumu
// (baska duruma baglama), kare hizi, dongu, silme (bekleme silinemez), ozel ada tasima (olay satirlariyla), oyuncunun animasyonu
// (ayar player_animation), oyundaki boy; tek PNG tek kareli karaktere, yonlu PNG'ler dort yonlu duran karaktere gider (isaret /
// iskelet adimi yok); iskelete cevirme ve Gelismis dugmesi yok; yerlesim her boyda tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,an.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){EdJournalBreak();ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static bool Read(int asset,char* text,size_t cap){wchar_t path[1024];return asset>=0&&MagEditorAssetPath(ed.project.entries[asset].file,path,1024)&&EdRead(path,text,cap);}
// Acik secim listesinde metni iceren ogeyi sec.
static bool PickItem(const char* part){for(int i=0;i<shf.count;++i)if(strstr(shf.items[i],part)){Press(ShFieldRect(ShId("sh.menu",i)));return true;}return false;}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=At(x0,y0);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;for(int k=1;k<=4;++k){in.mx=x0+(x1-x0)*(f32)k/4;in.my=y0+(y1-y0)*(f32)k/4;Frame(&in);}in.down=false;in.released=true;Frame(&in);Frame(&none);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],walker[1024];static char text[65536];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-animsimple-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    CHECK(GetFullPathNameW(L"examples\\aseprite\\walker.aseprite",1024,walker,NULL));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_ANIMATION;sh.preview=SH_PREVIEW_RIGHT;an.frozen=true;
    int sheet=EdImportAseprite(walker,"yuruyen");CHECK(sheet>=0);sh.selected_asset=sheet;Frame(&none);Frame(&none);
    CHECK(!an.advanced&&an.step==0&&an.anim==sheet&&an.set_ok&&an.set.clips[MAG_ANIM_WALK].defined);
    // Otomatik uretim yolu yok.
    CHECK(ShFieldRect(ShId("an.fromsheet",0)).w<=0&&ShFieldRect(ShId("an.advanced",0)).w<=0&&ShFieldRect(ShId("an.step3",1)).w<=0);
    // 1) Studyo: soldaki klip listesinden yurume.
    CHECK(ShFieldRect(ShId("an.clip",MAG_ANIM_IDLE)).w>0&&ShFieldRect(ShId("an.clip",MAG_ANIM_WALK)).w>0);
    Press(ShFieldRect(ShId("an.clip",MAG_ANIM_WALK)));CHECK(an.sheet_clip==MAG_ANIM_WALK&&!an.paused);
    // Zaman seridi: 3. kareye tikla -> durur, o kare; sag ok bir sonraki; kare suresi ve ayak sesi yazilir.
    {const MagAnimClip* c=&an.set.clips[MAG_ANIM_WALK];CHECK(c->count>=3);Press(ShFieldRect(ShId("an.frame",2)));CHECK(an.paused&&AnFrameOf(c)==2);
     ShInput key=At(an.preview_rect.x+20,an.preview_rect.y+20);key.right=true;Frame(&key);Frame(&none);CHECK(AnFrameOf(&an.set.clips[MAG_ANIM_WALK])==3%c->count);
     Press(ShFieldRect(ShId("an.frame",2)));
     Press(ShFieldRect(ShId("an.ftime",0)+2));Frame(&none);CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"time walk 2 10"));
     Press(ShFieldRect(ShId("an.ffoot",0)));CHECK(PickItem("Sol"));Frame(&none);CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"event walk 2 0")&&AnFootAt(MAG_ANIM_WALK,2)==0);
     Press(ShFieldRect(ShId("an.ftime",0)+1));Frame(&none);CHECK(Read(sheet,text,sizeof(text))&&!strstr(text,"time walk 2"));}
    // Sag tik: sahnede menu.
    {ShInput in=At(an.preview_rect.x+30,an.preview_rect.y+30);Frame(&in);in.rpressed=in.rdown=true;Frame(&in);in.rpressed=in.rdown=false;Frame(&in);CHECK(shf.popup==ShId("an.cmenu",0));shf.popup=0;Frame(&none);}
    // 2) Kare hizi + (gercek tik) ve dongu kapat.
    {int fps=an.set.clips[MAG_ANIM_WALK].fps;ShRect plus=ShFieldRect(ShId("an.clipfps",0)+2);CHECK(plus.w>0);Press(plus);Frame(&none);
     CHECK(an.set.clips[MAG_ANIM_WALK].fps==fps+1);}
    {CHECK(an.set.clips[MAG_ANIM_WALK].loop);Press(ShFieldRect(ShId("an.cliploop",0)));Frame(&none);CHECK(!an.set.clips[MAG_ANIM_WALK].loop);}
    // 3) Durum: yurume klibi kosuya baglanir.
    Press(ShFieldRect(ShId("an.clipstate",0)));CHECK(PickItem("(run)"));Frame(&none);
    CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"clip run ")&&!strstr(text,"clip walk ")&&an.sheet_clip==MAG_ANIM_RUN);
    // 4) Ozel ada tasima (model): adla bagli satirlar da tasinir; sonra sil; bekleme silinemez.
    CHECK(EdAnimClipEdit(sheet,"run","zipla",0,-1));CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"clip zipla ")&&!strstr(text,"clip run "));
    Frame(&none);CHECK(an.set.custom_count>=1);
    an.sheet_clip=MAG_ANIM_COUNT;Frame(&none);Press(ShFieldRect(ShId("an.clipdel",0)));Frame(&none);
    CHECK(Read(sheet,text,sizeof(text))&&!strstr(text,"zipla"));
    CHECK(!EdAnimClipEdit(sheet,"idle",NULL,0,-1));
    // 5) Oyunda kullan: oyuncunun animasyonu (ayar), oyundaki boy.
    Press(ShFieldRect(ShId("an.player",0)));{char v[80];CHECK(EdSettingValue("player_animation",v,sizeof(v))&&!strcmp(v,"@anim.yuruyen"));}
    Press(ShFieldRect(ShId("an.scale",0)+2));Frame(&none);CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"scale 105"));
    // 5a) Gercek piksel boyu (tik) ve piksel olcegi 1x: ayara yazilir, onizleme yeniden baslasa da 1x kalir.
    {if(!an.set.native){Press(ShFieldRect(ShId("an.native",0)));Frame(&none);}
     CHECK(an.set.native&&Read(sheet,text,sizeof(text))&&strstr(text,"\nnative"));
     ShRect sc=ShFieldRect(ShId("an.artscale",0));CHECK(sc.w>0);Press(sc);CHECK(PickItem("1×"));Frame(&none);
     {char v[16];CHECK(EdSettingValue("art_scale",v,sizeof(v))&&!strcmp(v,"1"));}
     CHECK(ed_art_scale==1&&mag_pixel_scale==1);
     MagResetAnimation();CHECK(mag_pixel_scale==2);Frame(&none);Frame(&none);CHECK(ed_art_scale==1); // onizleme motoru sifirlasa da
     Press(sc);CHECK(PickItem("2×"));Frame(&none);{char v[16];CHECK(!EdSettingValue("art_scale",v,sizeof(v))&&ed_art_scale==2);}}
    // 5b) Sayfa gorunumu: bir satirda iki kare surukle -> adli klip.
    {Press(ShFieldRect(ShId("an.sheetview",0)));CHECK(an.sheet_view);Frame(&none);
     f32 cw=(f32)an.set.width*an.ci_k,ch=(f32)an.set.height*an.ci_k;CHECK(cw>4);
     Drag(an.ci_x+cw*0.5f,an.ci_y+ch*0.5f,an.ci_x+cw*1.5f,an.ci_y+ch*0.5f);CHECK(an.sv_count==2&&an.sv_row==0);
     Press(ShFieldRect(ShId("an.svname",0)));{ShInput in=At(-1,-1);const char* w="selam";for(const char* c=w;*c;++c)in.chars[in.char_count++]=(u32)*c;Frame(&in);in.char_count=0;in.enter=true;Frame(&in);Frame(&none);}
     Press(ShFieldRect(ShId("an.svadd",0)));Frame(&none);
     CHECK(Read(sheet,text,sizeof(text))&&strstr(text,"clip selam 0 0 2 ")&&!an.sheet_view&&an.sheet_clip>=MAG_ANIM_COUNT);}
    // 6) Tek PNG: tek kareli karakter (isaret adimi yok).
    {static u32 px[32*48];for(int y=8;y<46;++y)for(int x=10;x<22;++x)px[y*32+x]=0xFF336699u;wchar_t png[1200];swprintf_s(png,1200,L"%ls\\tas.png",folder);CHECK(AseSavePng(png,px,32,48));
     CHECK(AnSimpleImport(png)&&an.step==0&&ed_ci.kind==ED_CI_POSE);Frame(&none);Frame(&none);
     Press(ShFieldRect(ShId("an.cigo",0)));CHECK(an.step==3&&ed_ci.kind==ED_CI_SHEET);Frame(&none);
     Press(ShFieldRect(ShId("an.cimake",0)));Frame(&none);
     int a=EdFindAsset("@anim.tas");CHECK(a>=0&&Read(a,text,sizeof(text))&&strstr(text,"clip idle 0 0 1 "));}
    // 7) Yonlu PNG'ler: dort yonlu duran karakter.
    {static u32 front[24*40],side[20*40];for(int y=4;y<40;++y){for(int x=4;x<20;++x)front[y*24+x]=0xFF884422u;for(int x=2;x<12;++x)side[y*20+x]=0xFF228844u;}
     wchar_t f[1200],s[1200];swprintf_s(f,1200,L"%ls\\kahraman_on.png",folder);swprintf_s(s,1200,L"%ls\\kahraman_sol.png",folder);
     CHECK(AseSavePng(f,front,24,40)&&AseSavePng(s,side,20,40));const wchar_t* files[2]={f,s};
     CHECK(AnCharFiles(files,2)&&ed_ci.kind==ED_CI_VIEWS);Frame(&none);Frame(&none);
     Press(ShFieldRect(ShId("an.cigo",0)));CHECK(an.step==3&&ed_ci.dirs==4&&ed_ci.sheet.height==ed_ci.cell_h*4);
     Press(ShFieldRect(ShId("an.cimake",0)));Frame(&none);
     int a=EdFindAsset("@anim.kahraman");CHECK(a>=0&&Read(a,text,sizeof(text))&&strstr(text,"clip idle 0 0 1 "));
     static MagAnimSet set;char img[256];strcpy_s(text,sizeof(text),text);CHECK(MagParseAnim(text,&set,img)&&set.directions!=1);}
    // 8) Yerlesim: birkac boy ve olcekte tasmaz.
    an.anim=sheet;sh.selected_asset=sheet;
    const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int sc=0;sc<3;++sc){f32 scale=1.0f+0.25f*(f32)sc;if((f32)t2.width/scale<1000||(f32)t2.height/scale<600)continue;
            for(int place=0;place<3;++place){an.step=0;sh.preview=place;ShFrame(&t2,&none,scale);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d place %d\n",k,sc,place);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; animator studio takes ready animation only: clip list, timeline frame pick and arrow keys, frame duration and footstep written, right-click menu, sheet view drag to a named clip, clip bound to another state, fps and loop by real clicks, moved to a custom name with its records, deleted (idle refused), player animation setting, in-game size; single PNG becomes a one-frame character and direction PNGs a four-direction standing character without markers or skeleton; no skeleton/advanced buttons; layouts without overflow.\n",checks);
    return 0;
}
