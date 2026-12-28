// Asama 25.5g: Karakter ekle tek giris. Dosyalar siniflanir: buyuk tuvalde tek durus (kirpilir, 256 px'ten uzunsa kaliteli
// kucultulur), seffaf aralikli kareli sayfa (hucre tahmini), kare dizisi (sayisal sira: 1, 2, 10; ayni kutuyla kirpilip
// tek seride), kemik adli parcalar. Sayfa kurulumu gercek tiklarla: kareler suruklenir, duruma atanir, tek yon ve cizilen
// yan secilir, karakter olusur ('directions 1', 'facing left'); motor tek satirli sayfayi kabul eder, yukari/asagi
// giderken son yana bakar. Kutuphanenin taslak hareketleri isaretli ve sonda; "Eksikleri tamamla" kullanicinin
// hareketini korur. Cok dosya birakma siniflamaya gider. Yerlesim tasmaz. Goruntu build/animator-import-*.png.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,an.status,MagAnimationError());return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=At(x0,y0);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;in.mx=x1;in.my=y1;Frame(&in);in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Shot(const char* name){wchar_t path[300];swprintf_s(path,300,L"build\\animator-import-%hs.png",name);size_t n=(size_t)target.width*target.height;u32* px=malloc(n*4);if(!px)return;for(size_t i=0;i<n;++i)px[i]=((u32*)target.memory)[i]|0xFF000000u;AseSavePng(path,px,target.width,target.height);free(px);}
static u32* canvas;static int CW,CH;
static void Canvas(int w,int h){free(canvas);canvas=calloc((size_t)w*h,4);CW=w,CH=h;}
static void Box(int x,int y,int w,int h,u32 c){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)if(i>=0&&j>=0&&i<CW&&j<CH)canvas[j*CW+i]=0xFF000000u|c;}
static bool Save(const wchar_t* folder,const wchar_t* name,wchar_t* out){swprintf_s(out,1200,L"%ls\\%ls",folder,name);return AseSavePng(out,canvas,CW,CH);}
static bool Has(const char* file,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-charimport-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    mag_project=ed.project;
    wchar_t p1[1200],p2[1200],p3[1200];
    // 1) Tek durus buyuk tuvalde: kirpilir; 300 px boylu cizim 256'ya kucultulur.
    {Canvas(600,600);Box(250,200,60,100,0x3070C0);Box(260,180,40,20,0xE0C090);CHECK(Save(folder,L"adam.png",p1));
     const wchar_t* one[1]={p1};CHECK(EdCiOpen(one,1)&&ed_ci.kind==ED_CI_POSE&&ed_ci.sheet.width==64&&ed_ci.sheet.height==124&&ed_ci.changed);
     Canvas(2048,2048);Box(900,1000,120,300,0x3070C0);CHECK(Save(folder,L"buyuk.png",p1));
     CHECK(EdCiOpen(one,1)&&ed_ci.kind==ED_CI_POSE&&ed_ci.sheet.height==256&&ed_ci.sheet.width<=110&&ed_ci.sheet.width>=100);
     // kucultme kenarda koyu hale birakmaz: orta piksel rengi korunur
     u32 mid=ed_ci.sheet.pixels[(ed_ci.sheet.height/2)*ed_ci.sheet.width+ed_ci.sheet.width/2];CHECK((mid&0xFFFFFF)==0x3070C0&&(mid>>24)==255);}
    // 2) Kareli sayfa: 4 kare, seffaf araliklar.
    {Canvas(128,48);for(int k=0;k<4;++k)Box(k*32+6,4,20,40,0x30A040+(u32)k*0x101010);CHECK(Save(folder,L"serit.png",p1));
     const wchar_t* one[1]={p1};CHECK(EdCiOpen(one,1)&&ed_ci.kind==ED_CI_SHEET&&ed_ci.cell_w==24&&ed_ci.cell_h==44&&ed_ci.sheet.width==96&&ed_ci.changed&&ed_ci.clips[MAG_ANIM_WALK].count==4);}
    // 3) Kare dizisi: dosya adinda sayisal sira; ayni kutuyla kirpilir, tek seride dizilir.
    {static const u32 colors[3]={0xC03030,0x30C030,0x3030C0};static const wchar_t* names[3]={L"yuru_1.png",L"yuru_2.png",L"yuru_10.png"};wchar_t* outs[3]={p1,p2,p3};
     for(int k=0;k<3;++k){Canvas(512,512);Box(200+k*4,150,40,120,colors[k]);CHECK(Save(folder,names[k],outs[k]));}
     const wchar_t* files[3]={p3,p1,p2}; // karisik verildi
     CHECK(EdCiOpen(files,3)&&ed_ci.kind==ED_CI_SHEET&&ed_ci.count==3&&ed_ci.changed&&ed_ci.dirs==1);
     int fw=ed_ci.frame_w,fh=ed_ci.frame_h;CHECK(fw>=40&&fw<=60&&fh>=120&&fh<=130&&ed_ci.sheet.width==fw*3);
     for(int k=0;k<3;++k){int cx=k*fw+fw/2,cy=fh/2;u32 found=0;for(int dx=-12;dx<=12&&!found;++dx){u32 c=ed_ci.sheet.pixels[cy*ed_ci.sheet.width+cx+dx];if((c>>24)>200)found=c&0xFFFFFF;}CHECK(found==colors[k]);}
     CHECK(!strcmp(ed_ci.name,"yuru"));}
    // 3b) Hazir animasyon klasoru (19 Ekim): adlardan hareket ve yon; satirlar hareket x yon, eksik sag yan sol yanin aynasi,
    // eksik yonler kopyalanir; klasor birakilir gibi tek yol verilir; olusan animasyon motorca kabul edilir.
    {wchar_t sub[1200],f[1200];swprintf_s(sub,1200,L"%ls\\hazir",folder);CHECK(CreateDirectoryW(sub,NULL));
     static const wchar_t* dirs[3]={L"down",L"left",L"up"};
     for(int d=0;d<3;++d)for(int k=1;k<=2;++k){Canvas(48,64);Box(14,10,20,50,0x4060A0);if(d==1)Box(6,30,8,8,0xE0C090); // sol yan: el solda
        Box(14+k*2,60,8,4,0x503020);wchar_t name[64];swprintf_s(name,64,L"kahraman_walk_%ls_%d.png",dirs[d],k);CHECK(Save(sub,name,f));}
     Canvas(48,64);Box(14,10,20,50,0x4060A0);CHECK(Save(sub,L"kahraman_idle_down_1.png",f));
     const wchar_t* one[1]={sub};CHECK(EdCiOpen(one,1)&&ed_ci.kind==ED_CI_SHEET&&ed_ci.count==7&&ed_ci.dirs==4);
     CHECK(ed_ci.clips[MAG_ANIM_IDLE].on&&ed_ci.clips[MAG_ANIM_IDLE].row==0&&ed_ci.clips[MAG_ANIM_IDLE].count==1);
     CHECK(ed_ci.clips[MAG_ANIM_WALK].on&&ed_ci.clips[MAG_ANIM_WALK].row==4&&ed_ci.clips[MAG_ANIM_WALK].count==2&&!ed_ci.clips[MAG_ANIM_RUN].on);
     int cw=ed_ci.cell_w,ch=ed_ci.cell_h;CHECK(ed_ci.sheet.width==cw*2&&ed_ci.sheet.height==ch*8);
     // sol yan (satir 5): el solda; sag yan (satir 6, ayna): el sagda
     int hand_left=-1,hand_right=-1;
     for(int x=0;x<cw;++x){u32 a=ed_ci.sheet.pixels[(size_t)(5*ch+ch/2)*ed_ci.sheet.width+x],b=ed_ci.sheet.pixels[(size_t)(6*ch+ch/2)*ed_ci.sheet.width+x];
        if((a&0xFFFFFF)==0xE0C090&&hand_left<0)hand_left=x;if((b&0xFFFFFF)==0xE0C090)hand_right=x;}
     CHECK(hand_left>=0&&hand_right>=0&&hand_left<cw/2&&hand_right>cw/2);
     int made=EdCiFinishSheet();CHECK(made>=0&&Has(ed.project.entries[made].file,"clip walk 4 0 2")&&Has(ed.project.entries[made].file,"clip idle 0 0 1"));
     char ref[96];snprintf(ref,sizeof(ref),"@%s",ed.project.entries[made].id);mag_anim_set_count=0;MagDataSession(false);CHECK(MagLoadAnim(ref)>=0);}
    // 5) Arayuz: cok dosya birak -> kart -> Devam -> sayfa kurulumu; kareleri surukle, Kos'a ata, sola bakiyor, olustur.
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_ANIMATION;sh.preview=SH_PREVIEW_RIGHT;an.frozen=true;Frame(&none);Frame(&none);CHECK(!an.advanced);
    {const wchar_t* files[3]={p2,p3,p1};ShDropFiles(files,3,400,300);Frame(&none);CHECK(ed_ci.kind==ED_CI_SHEET&&ed_ci.count==3);
     ShRect go=ShFieldRect(ShId("an.cigo",0));CHECK(go.w>10);Shot("1-kart");Press(go);CHECK(an.step==3);Frame(&none);Shot("2-sayfa");
     f32 cw=(f32)ed_ci.cell_w*an.ci_k,ch=(f32)ed_ci.cell_h*an.ci_k;
     Drag(an.ci_x+cw*0.5f,an.ci_y+ch*0.5f,an.ci_x+cw*2.5f,an.ci_y+ch*0.5f);CHECK(an.ci_sel_row==0&&an.ci_sel_col==0&&an.ci_sel_count==3);
     Press(ShFieldRect(ShId("an.cistate",MAG_ANIM_RUN)));CHECK(ed_ci.clips[MAG_ANIM_RUN].on&&ed_ci.clips[MAG_ANIM_RUN].count==3);
     Drag(an.ci_x+cw*1.5f,an.ci_y+ch*0.5f,an.ci_x+cw*1.5f,an.ci_y+ch*0.5f);CHECK(an.ci_sel_col==1&&an.ci_sel_count==1);
     Press(ShFieldRect(ShId("an.cistate",MAG_ANIM_HURT)));CHECK(ed_ci.clips[MAG_ANIM_HURT].col==1);
     Press(ShFieldRect(ShId("an.cifacing",1)));CHECK(ed_ci.facing==1);
     Press(ShFieldRect(ShId("an.cimake",0)));Frame(&none);
     int anim=EdFindAsset("@anim.yuru");CHECK(anim>=0&&an.anim==anim&&ed_ci.kind==ED_CI_NONE&&an.step==0);
     const char* file=ed.project.entries[anim].file;
     CHECK(Has(file,"directions 1")&&Has(file,"facing left")&&Has(file,"clip run 0 0 3 8 loop")&&Has(file,"clip hurt 0 1 1 8 once")&&Has(file,"clip walk 0 0 3"));
     CHECK(EdFindAsset("@image.yuru_sheet")>=0);
     // Motor: tek satirli sayfa gecerli; yon: son yan.
     static char text[8192];static MagAnimSet set;char image[256];wchar_t path[1024];CHECK(MagEditorAssetPath(file,path,1024)&&EdRead(path,text,sizeof(text)));
     CHECK(MagParseAnim(text,&set,image)&&set.directions==1&&set.facing==1);
     MagAnimPose pose={0};pose.direction=2;CHECK(MagPoseViewDir(&set,&pose)==2);pose.side=1;pose.direction=0;CHECK(MagPoseViewDir(&set,&pose)==1);
     pose.side=2;pose.direction=3;CHECK(MagPoseViewDir(&set,&pose)==2);pose.side=0;CHECK(MagPoseViewDir(&set,&pose)==1); // hic yana gitmemis: cizilen yan
     Frame(&none);Shot("3-olustu");}
    // 6) Tek dosya kart: tur degistirilebilir (tek durus -> sayfa), Vazgec.
    {Canvas(128,48);for(int k=0;k<4;++k)Box(k*32+6,4,20,40,0x30A040);CHECK(Save(folder,L"serit2.png",p1));const wchar_t* one[1]={p1};CHECK(AnCharFiles(one,1));Frame(&none);
     Press(ShFieldRect(ShId("an.cikind",ED_CI_POSE)));CHECK(ed_ci.kind==ED_CI_POSE);Press(ShFieldRect(ShId("an.cikind",ED_CI_SHEET)));CHECK(ed_ci.kind==ED_CI_SHEET);
     Press(ShFieldRect(ShId("an.cicancel",0)));CHECK(ed_ci.kind==ED_CI_NONE);}
    // 8) Yerlesim: tasma yok (kart ve sayfa kurulumu).
    {const wchar_t* files[3]={p2,p3,p1};wchar_t q1[1200],q2[1200],q3[1200];static const wchar_t* names[3]={L"yuru_1.png",L"yuru_2.png",L"yuru_10.png"};
     swprintf_s(q1,1200,L"%ls\\%ls",folder,names[0]);swprintf_s(q2,1200,L"%ls\\%ls",folder,names[1]);swprintf_s(q3,1200,L"%ls\\%ls",folder,names[2]);files[0]=q1;files[1]=q2;files[2]=q3;
     const int sizes[3][2]={{1700,1000},{1280,720},{1920,1080}};
     for(int step=0;step<2;++step){CHECK(AnCharFiles(files,3));if(step)an.step=3;
        for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
            for(int s=0;s<3;++s){f32 sc=1.0f+0.25f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
                for(int place=0;place<3;++place){sh.preview=place;ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow step %d size %d scale %d place %d\n",step,k,s,place);CHECK(shu.overflow==0);}}
            free(t2.memory);}}
     EdCiClear();}
    sh.screen=SH_START;Frame(&none);free(target.memory);free(canvas);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; add character: big-canvas pose trimmed and scaled with clean edges, gapped sheet cells guessed, frame files in numeric order on one strip, ready animation folder (state and direction from file names, missing right side mirrored, bound and accepted by the engine); drop many files, card, sheet setup by real drags and state buttons, one-direction sheet facing left created and accepted by the engine, view follows the last side; type can be changed or cancelled; layouts without overflow.\n",checks);
    return 0;
}
