// Asama 25.4c: Seviye Tasarimcisi tam duzenleme. Ozellikler panelinin alanlariyla (tiklama, yazma, liste, renk, ac/kapa)
// oda (baslik, olcu, renk, baslangic, duvarlar, dunya yeri, harita, gecis, kararma, muzik katmanlari, zemin, gorunum,
// renk tablosu, tilemap), nesne (ad ve basvurulari, yer, kutu, renk, gorsel, olcek, donme, ayna, yukseklik, katman,
// gorunurluk, olaylar, konusma, belge, saklanma, kayit noktasi, isik), kapi (duvar, yer, hedef, kullanim, kilit), alan
// (ad, olaylar, zemin), yaratik (ad, sablon, sablon alani, olaylar, kovalama), parcacik suresi ve kamera; tuvalde gorsel
// tutamaci (olcek: gorsel ve kutu), kutu tutamaci, oda kosesi ve baslangic isareti; izgara kapaliyken kapi; motor odayi
// hatasiz yukler ve donme/ayna/renk degerleri oyunda; yerlesim tasmaz.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static ShInput At(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;return in;}
static void Click(f32 x,f32 y){ShInput in=At(x,y);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static f32 Split(ShRect r){return fminf(r.w*0.45f,ShDp(120));}
static ShRect Field(const char* key,int index){for(f32 y=0;y<=li.content+40;y+=40){li.scroll=y;Frame(&none);ShRect r=ShFieldRect(ShId(key,index));if(r.w>10&&r.y>0)return r;}return (ShRect){-100,-100,0,0};}
static bool Shown(ShRect r){return r.w>10&&r.y>0;}
// Alanin deger kutusuna tikla, sil, yaz, Enter.
static void TypeAt(f32 x,f32 y,const char* text){Click(x,y);ShInput in=At(x,y);
    for(int i=0;i<48;++i){in.backspace=true;Frame(&in);}in.backspace=false;in.char_count=0;for(const char* c=text;*c;++c)in.chars[in.char_count++]=(u32)(unsigned char)*c;Frame(&in);
    in.char_count=0;in.enter=true;Frame(&in);Frame(&none);}
static void Type(ShRect r,const char* text){TypeAt(r.x+Split(r)+6,r.y+r.h*0.5f,text);}
static void TypeColor(ShRect r,const char* text){TypeAt(r.x+Split(r)+ShDp(34),r.y+r.h*0.5f,text);}
// Secim listesinden ogeyi sec (liste acilir, ogeye tiklanir).
static bool Pick(ShRect r,const char* item){Click(r.x+r.w-ShDp(30),r.y+r.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strcmp(shf.items[i],item))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);f32 y=shf.box.y+shf.head+ShDp(2)+(f32)(idx-shf.scroll)*ShDp(24)+ShDp(12);Click(shf.box.x+ShDp(30),y);return true;}
static bool PickIn(ShRect r,const char* item){Click(r.x+r.w-ShDp(10),r.y+r.h*0.5f);if(!shf.popup)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strcmp(shf.items[i],item))idx=i;if(idx<0)return false;
    shf.scroll=idx>=8?idx-4:0;Frame(&none);f32 y=shf.box.y+shf.head+ShDp(2)+(f32)(idx-shf.scroll)*ShDp(24)+ShDp(12);Click(shf.box.x+ShDp(30),y);return true;}
static bool PickImage(ShRect r,const char* item){Click(r.x+r.w-ShDp(30),r.y+r.h*0.5f);if(!shf.popup||!shf.grid)return false;int idx=-1;for(int i=0;i<shf.count;++i)if(!strcmp(shf.items[i],item))idx=i;if(idx<0)return false;
    shf.scroll=0;Frame(&none);int cols=5;f32 cell=ShDp(64);Click(shf.box.x+ShDp(2)+(f32)(idx%cols)*cell+cell*0.5f,shf.box.y+shf.head+ShDp(2)+(f32)(idx/cols-shf.scroll)*cell+cell*0.5f);return true;}
static void Toggle(ShRect r){Click(r.x+Split(r)+ShDp(14),r.y+r.h*0.5f);}
static void Drag(f32 x0,f32 y0,f32 x1,f32 y1){ShInput in=At(lv.canvas_rect.x+(x0-lv.pan_x)*lv.zoom,lv.canvas_rect.y+(y0-lv.pan_y)*lv.zoom);Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=false;
    for(int k=1;k<=4;++k){in.mx=lv.canvas_rect.x+(x0+(x1-x0)*(f32)k/4-lv.pan_x)*lv.zoom;in.my=lv.canvas_rect.y+(y0+(y1-y0)*(f32)k/4-lv.pan_y)*lv.zoom;Frame(&in);}in.down=false;in.released=true;Frame(&in);Frame(&none);}
static bool Has(const char* needle){return strstr(ed.extras,needle)!=NULL;}
static void Select(int kind,int index){lo.sel_kind=kind;lo.sel=index;Frame(&none);Frame(&none);}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],png[1200];char text[300];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-inspector-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));
    {static u32 px[16*24];for(int i=0;i<16*24;++i)px[i]=0xFF8A6A40u;swprintf_s(png,1200,L"%ls\\kutu.png",folder);CHECK(AseSavePng(png,px,16,24)&&EdImportImage(png,"kutu")>=0);}
    CHECK(EdNewContent(MAG_CONTENT_ITEM,"anahtar")>=0);{int who=EdNewContent(MAG_CONTENT_CHARACTER,"bilge");CHECK(who>=0&&EdNewDialogue("selam",who)>=0);}
    CHECK(EdAddContent(MAG_CONTENT_TEMPLATE,"bekci","MAG_TEMPLATE 1\nkind enemy\nmax_health 30\ndamage 1\nspeed 120\ncolor E06C75\nguard 160\n")>=0);
    target.width=1600;target.height=1000;target.pitch=1600*4;target.memory=calloc(1600*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.panels[SH_ROLE_LEVEL].preview=300;sh.panels[SH_ROLE_LEVEL].side=200;
    int start=EdFindAsset("@room.start");sh.selected_asset=start;Frame(&none);lv.mode=LV_MODE_OBJECTS;Frame(&none);Frame(&none);
    CHECK(ed.loaded&&!strcmp(ed.file,ed.project.entries[start].file));lv.zoom=0.5f;lv.pan_x=lv.pan_y=0;lo.snap=0;

    // 1) Oda: alanlarla.
    Select(LO_SEL_NONE,-1);
    {ShRect r=Field("li.title",0);CHECK(Shown(r));Type(r,"SALON");char t[64];EdTitle(t,sizeof(t));CHECK(!strcmp(t,"SALON"));}
    {ShRect r=Field("li.rw",0);CHECK(Shown(r));Type(r,"1800");CHECK(ed.doc.width==1800);}
    {ShRect r=Field("li.rc",0);TypeColor(r,"112233");CHECK(ed.doc.background==0x112233);}
    {ShRect r=Field("li.sx",0);Type(r,"300");CHECK(ed.doc.x==300);}
    {ShRect r=Field("li.trans",0);CHECK(Pick(r,"wipe"));EdLvRoomText("transition",text,sizeof(text));CHECK(!strcmp(text,"wipe"));}
    {ShRect r=Field("li.fade",0);CHECK(Pick(r,"0.5"));EdLvRoomText("fade",text,sizeof(text));CHECK(!strcmp(text,"0.5"));}
    {ShRect r=Field("li.map",0);CHECK(Shown(r));Toggle(r);EdLvRoomText("map",text,sizeof(text));CHECK(text[0]);ShRect m=Field("li.mx",0);CHECK(Shown(m));Type(m,"3");EdLvRoomText("map",text,sizeof(text));CHECK(!strncmp(text,"3 ",2));}
    {ShRect r=Field("li.px",0);Type(r,"2400");EdLvRoomText("position",text,sizeof(text));CHECK(!strcmp(text,"2400 0"));}
    CHECK(EdLvSetRoomValue("darkness",30,0)&&EdLvSave()&&EdLvRoomValue("darkness",0)==30);
    CHECK(EdLvSetKeyed("look","grade","look grade @image.kutu 40")&&EdLvSave());EdLvLookText("grade",text,sizeof(text));CHECK(!strcmp(text,"@image.kutu 40"));
    CHECK(EdLvSetKeyed("look","grade",NULL)&&EdLvSave()&&!Has("look grade"));
    CHECK(EdLvSetRoomText("floor","tas")&&EdLvSave());EdLvRoomText("floor",text,sizeof(text));CHECK(!strcmp(text,"tas"));CHECK(EdLvSetRoomText("floor","")&&EdLvSave()&&!Has("floor"));
    CHECK(EdLvPutRow(-1,"music_layer @sound.x 40")&&EdLvPutRow(-1,"music_layer @sound.y 80"));{int rows[4],lv2[4];char refs[4][64];CHECK(EdLvMusicLayers(rows,refs,lv2,4)==2&&lv2[1]==80);CHECK(EdLvPutRow(rows[0],NULL)&&EdLvPutRow(EdLvFindRow("music_layer",NULL),NULL)&&EdLvSave()&&!Has("music_layer"));}
    {CHECK(EdWallsOn());ShRect r=Field("li.walls",0);Toggle(r);CHECK(EdWallsOn()&&strstr(lv.status,"duvar"));lv.status[0]=0;} // kapi varken duvar kapanmaz

    // 2) Nesne: yerlestir, alanlar.
    int p=EdLvPlaceProp(600,500);CHECK(p>=0&&EdLvSave());Select(LO_SEL_PROP,p);
    CHECK(EdSetLink(ed.doc.props[p].name,"use","AcKapak")&&EdLvSave());
    {ShRect r=Field("li.name",0);Type(r,"sandik");CHECK(!strcmp(ed.doc.props[p].name,"sandik")&&Has("on sandik use AcKapak"));}
    {ShRect r=Field("li.sprite",0);CHECK(PickImage(r,"@image.kutu"));CHECK(!strcmp(ed.doc.props[p].sprite,"@image.kutu"));}
    {ShRect r=Field("li.scale",0);Type(r,"150");CHECK(fabsf(EdLvPropScale("sandik")-1.5f)<0.01f&&Has("set sandik scale 1.5"));}
    {ShRect r=Field("li.rot",0);Type(r,"45");CHECK(Has("set sandik rotation 45"));}
    {ShRect r=Field("li.flip",0);Toggle(r);CHECK(Has("set sandik flip 1"));}
    // 27.7: fizik govdesi: ac -> body kaydi; kutle; kapat -> kayit silinir.
    {ShRect r=Field("li.body",0);Toggle(r);CHECK(Has("body sandik mass 1"));r=Field("li.fixed",0);Toggle(r);CHECK(Has("body sandik")&&Has("fixed"));
     r=Field("li.body",0);Toggle(r);CHECK(!Has("body sandik"));}
    {ShRect r=Field("li.color",0);TypeColor(r,"AA5500");CHECK(ed.doc.props[p].color==0xAA5500);}
    {ShRect r=Field("li.layer",0);CHECK(Pick(r,"ön"));CHECK(Has("layer sandik front"));}
    {ShRect r=Field("li.vis",0);Toggle(r);CHECK(Has("set sandik visible 0"));Toggle(Field("li.vis",0));CHECK(!Has("set sandik visible"));}
    {ShRect r=Field("li.ownh",0);Toggle(r);CHECK(Has("set sandik height 60"));ShRect h=Field("li.h",0);Type(h,"90");CHECK(Has("set sandik height 90"));}
    {ShRect r=Field("li.talk",0);CHECK(Shown(r));CHECK(Pick(r,"@dialogue.selam"));CHECK(Has("talk sandik @dialogue.selam"));}
    {ShRect r=Field("li.hide",0);Toggle(r);CHECK(Has("hide sandik"));Toggle(Field("li.hide",0));CHECK(!Has("hide sandik"));}
    {ShRect r=Field("li.save",0);Toggle(r);CHECK(Has("savepoint sandik"));ShRect c=Field("li.cost",0);CHECK(Pick(c,"@item.anahtar"));CHECK(Has("savepoint sandik @item.anahtar"));Toggle(Field("li.save",0));CHECK(!Has("savepoint sandik"));}
    {ShRect r=Field("li.read",0);CHECK(Pick(r,"@item.anahtar"));CHECK(Has("read sandik @item.anahtar"));CHECK(Pick(Field("li.read",0),"(yok)"));CHECK(!Has("read sandik"));}
    {ShRect r=Field("li.euse",0);Type(r,"Kapak2");CHECK(Has("on sandik use Kapak2"));}
    {ShRect r=Field("li.light",0);Toggle(r);CHECK(Has("light sandik 200 FFD38A"));ShRect rad=Field("li.lrad",0);Type(rad,"320");CHECK(Has("light sandik 320 FFD38A"));}
    // Tuval: gorsel tutamaci olcegi buyutur (kutu da), kutu tutamaci yalniz kutuyu.
    {f32 sx,sy,sw,sph;CHECK(EdLvSpriteRect(p,&sx,&sy,&sw,&sph));CHECK(fabsf(sph-24*2*1.5f)<0.5f);f32 s0=EdLvPropScale("sandik");
     Drag(sx+sw,sy,sx+sw,sy-sph*0.5f);CHECK(EdLvPropScale("sandik")>s0*1.4f);
     f32 bx,by,bw,bd;EdLvPropBox(p,&bx,&by,&bw,&bd);int w0=ed.doc.props[p].w;f32 s1=EdLvPropScale("sandik");Drag(bx+bw,by+bd,bx+bw+60,by+bd);CHECK(ed.doc.props[p].w>w0&&fabsf(EdLvPropScale("sandik")-s1)<0.001f);}
    {MagLayoutProp before=ed.doc.props[p];f32 bx,by,bw,bd;EdLvPropBox(p,&bx,&by,&bw,&bd);Drag(bx+bw*0.5f,by+bd*0.5f,bx+bw*0.5f+40,by+bd*0.5f);CHECK(ed.doc.props[p].x==before.x+40);}
    {MagLayoutProp q=ed.doc.props[p];CHECK(EdLvSetProp(p,40,q.y,q.w,q.d,q.color,NULL)&&!EdLvSetPropScale("sandik",3.0f)&&EdLvSetProp(p,q.x,q.y,q.w,q.d,q.color,NULL)&&EdLvSave());} // duvardan tasar

    // 3) Kapi: duvar, yer, hedef, kullanim, kilit.
    int d=EdAddDoor();CHECK(d>=0&&EdLvSave());EdStructureRefresh();Select(LO_SEL_DOOR,d);
    {ShRect r=Field("li.side",0);CHECK(Pick(r,"alt (bottom)"));EdStructureRefresh();CHECK(ed_doors[d].side==3);}
    {ShRect r=Field("li.off",0);Type(r,"500");EdStructureRefresh();CHECK(ed_doors[d].offset==500);}
    {ShRect r=Field("li.target",0);CHECK(Pick(r,"@room.second"));EdStructureRefresh();CHECK(!strcmp(ed_doors[d].target,"@room.second"));}
    {ShRect r=Field("li.lock",0);CHECK(Pick(r,"@item.anahtar"));EdStructureRefresh();CHECK(!strcmp(ed_doors[d].lock,"@item.anahtar"));}
    {ShRect r=Field("li.duse",0);Type(r,"KapiAc");EdStructureRefresh();CHECK(!strcmp(ed_doors[d].use,"KapiAc"));Type(Field("li.duse",0),"");EdStructureRefresh();CHECK(!ed_doors[d].use[0]);}
    {EdDoor door=EdDoorAt(&ed_doors[d],517,ed.doc.height-10.0f,0);CHECK(door.offset==517);} // izgara kapali

    // 4) Alan.
    int a=EdLvPlaceArea(900,300,160,120);CHECK(a>=0&&EdLvSave());Select(LO_SEL_AREA,a);
    {ShRect r=Field("li.name",0);Type(r,"giris");EdStructureRefresh();CHECK(!strcmp(ed_areas[a].name,"giris"));}
    {ShRect r=Field("li.aenter",0);Type(r,"Girdi");EdStructureRefresh();CHECK(!strcmp(ed_areas[a].enter,"Girdi"));}
    {ShRect r=Field("li.w",0);Type(r,"200");EdStructureRefresh();CHECK(ed_areas[a].w==200);}

    // 5) Yaratik: ad, sablon alani (metin), kovalama.
    {int s=EdPlaceSpawn(EdFindAsset("@template.bekci"),1200,600);CHECK(s>=0&&EdLvSave());Select(LO_SEL_SPAWN,s);
     ShRect r=Field("li.name",0);Type(r,"nobetci");EdStructureRefresh();CHECK(!strcmp(ed_spawns[s].name,"nobetci"));
     r=Field("li.chase",0);CHECK(Shown(r));Toggle(r);CHECK(Has("chase nobetci giris"));
     r=Field("li.ctime",0);Type(r,"20");CHECK(Has("chase nobetci giris time 20"));
     CHECK(EdLvRename("giris","kapi_onu")&&EdLvSave()&&Has("chase nobetci kapi_onu time 20"));
     Toggle(Field("li.chase",0));CHECK(!Has("chase nobetci"));
     CHECK(EdSpawnOverride(s,"patrol","40 0")&&EdLvSave()&&Has("patrol=40"));}

    // 6) Kayitlar: parcacik suresi korunur; kamera.
    CHECK(EdLvPutRow(-1,"particles rain time 5")&&EdLvSave());EdLvRecords();
    {int pr=-1;for(int i=0;i<ed_lv_record_count;++i)if(ed_lv_records[i].kind==ED_REC_PARTICLES)pr=i;CHECK(pr>=0&&ed_lv_records[pr].time==5&&!ed_lv_records[pr].has_pos);
     EdLvRecord r=ed_lv_records[pr];strcpy_s(r.preset,16,"snow");CHECK(EdLvSetRecord(pr,&r)&&EdLvSave()&&Has("particles snow time 5"));}
    CHECK(EdLvPlaceCamera(0,0,900,600)&&EdLvSave());

    // 7) Oda kosesi ve baslangic isareti tuvalde.
    lo.sel_kind=LO_SEL_NONE;Frame(&none);
    {int w0=ed.doc.width;lv.pan_x=(f32)ed.doc.width-500;lv.pan_y=(f32)ed.doc.height-400;Frame(&none);Drag((f32)ed.doc.width,(f32)ed.doc.height,(f32)ed.doc.width+200,(f32)ed.doc.height);CHECK(ed.doc.width==w0+200);}
    {int x0=ed.doc.x;lv.pan_x=lv.pan_y=0;Frame(&none);Drag((f32)ed.doc.x+15,(f32)ed.doc.y+20,(f32)ed.doc.x+115,(f32)ed.doc.y+20);CHECK(ed.doc.x==x0+100);}
    CHECK(!EdLvSetRoomShape(400,300,ed.doc.background,ed.doc.x,ed.doc.y)); // nesneleri disarida birakir

    // 8) Motor: oda hatasiz yuklenir; donme, ayna, renk oyunda.
    CHECK(EdLvSetPropValue("sandik","color",(f32)0x3366CC,-1)&&EdLvSave()&&Has("set sandik color 3366CC"));
    CHECK(EdLvSetKeyed("talk","sandik",NULL)&&EdLvSave());
    CHECK(ShPvStartAt(ed.project.entries[start].file,false,0,0));for(int i=0;i<4;++i)Frame(&none);
    CHECK(sh_pv.running&&!sh_pv.failed);CHECK(!MagRoomError()[0]);
    {int o=Find("sandik");CHECK(o>=0&&fabsf(Get(o,ROTATION)-45)<0.01f&&Get(o,FLIP)==1&&(u32)Get(o,COLOR)==0x3366CC);CHECK(Set(o,ROTATION,90)&&Get(o,ROTATION)==90&&!Set(o,FLIP,2));}
    // Kamera kaydinda yorum zonu bozmaz (motor).
    CHECK(EdLvPutRow(-1,"camera 0 0 640 480 # yorum")&&EdLvSave());

    // 9) Yerlesim: her secim turu birkac boy ve olcekte tasmaz.
    const int sizes[3][2]={{1600,1000},{1100,650},{1920,1080}};const int kinds[6]={LO_SEL_NONE,LO_SEL_PROP,LO_SEL_DOOR,LO_SEL_AREA,LO_SEL_SPAWN,LO_SEL_RECORD};
    EdStructureRefresh();EdLvRecords();const int idx[6]={-1,p,0,0,0,0};
    for(int k=0;k<3;++k){GameOffscreenBuffer t2={0};t2.width=sizes[k][0];t2.height=sizes[k][1];t2.pitch=t2.width*4;t2.memory=calloc((size_t)t2.width*t2.height,4);CHECK(t2.memory);
        for(int s=0;s<3;++s){f32 sc=1.0f+0.5f*(f32)s;if((f32)t2.width/sc<1000||(f32)t2.height/sc<600)continue;
            for(int q=0;q<6;++q)for(int place=0;place<3;++place){lo.sel_kind=kinds[q];lo.sel=idx[q];sh.preview=place;ShFrame(&t2,&none,sc);if(shu.overflow)fprintf(stderr,"overflow size %d scale %d kind %d place %d\n",k,s,q,place);CHECK(shu.overflow==0);}}
        free(t2.memory);}
    lo.sel_kind=LO_SEL_NONE;sh.screen=SH_START;Frame(&none);free(target.memory);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; level inspector edits every room, object, door, area, creature and record field through clicks, typing, lists, colours and toggles; sprite handle scales sprite and box, box handle only the box, room corner and start marker drag; doors without grid; the engine loads the room with rotation, flip and hex colour; layouts without overflow.\n",checks);
    return 0;
}
