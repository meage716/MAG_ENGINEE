// Asama 25.7b: boyali varliklar seviyede. Kapi kendi gorseliyle cizilir (oda kaydi 'image', panelden secilir). Gorsel
// araclari: bos kenari kirp (yerinde, Geri al ile doner), parcalara ayir (dort yatak dort gorsel, okuma sirasi). Katmanli
// sahne: ayni tuvaldeki PNG'ler odaya yerlerini koruyarak yerlesir; buyuk katman arkada ve carpismasiz, nesnenin kutusu
// cizimin tabaninda; motor odayi yukler ve oyuncu zeminin ustunde yurur. Cok PNG birakmak sahne, tek PNG kirpilmis nesne.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagRoomError(),lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in){ShFrame(&target,in,1.0f);}
static void Click(f32 x,f32 y){ShInput in=none;in.inside=true;in.mx=x;in.my=y;Frame(&in);in.pressed=in.down=true;Frame(&in);in.pressed=in.down=false;in.released=true;Frame(&in);Frame(&none);}
static void Press(ShRect r){Click(r.x+r.w*0.5f,r.y+r.h*0.5f);}
static u32* px;static int PW,PH;
static void Canvas(int w,int h){free(px);px=calloc((size_t)w*h,4);PW=w,PH=h;}
static void Box(int x,int y,int w,int h,u32 c){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)if(i>=0&&j>=0&&i<PW&&j<PH)px[j*PW+i]=0xFF000000u|c;}
static bool Save(const wchar_t* folder,const wchar_t* name,wchar_t* out){swprintf_s(out,1200,L"%ls\\%ls",folder,name);return AseSavePng(out,px,PW,PH);}
static bool Size(int asset,int* w,int* h){MagImage im;if(!EdImgLoadAsset(asset,&im))return false;*w=im.width;*h=im.height;free(im.pixels);return true;}
static bool Has(int room,const char* needle){wchar_t path[1024];static char text[65536];return MagEditorAssetPath(ed.project.entries[room].file,path,1024)&&EdRead(path,text,sizeof(text))&&strstr(text,needle)!=NULL;}
static int PropNamed(const char* stem){for(int i=0;i<ed.doc.count;++i)if(!strncmp(ed.doc.props[i].name,stem,strlen(stem)))return i;return -1;}
int main(void){
    int checks=0;wchar_t base[1024],folder[1100],project[1200],manifest[1300],p1[1200],p2[1200],p3[1200];
    CHECK(GetTempPathW(1024,base)>0);swprintf_s(folder,1100,L"%lsmag-lvassets-%lu",base,GetCurrentProcessId());
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    CHECK(CreateDirectoryW(folder,NULL));CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",folder));
    swprintf_s(project,1200,L"%ls\\oyun",folder);CHECK(EdNewProject(project,false));swprintf_s(manifest,1300,L"%ls\\data\\project.mag",project);CHECK(EdOpenProject(manifest));mag_project=ed.project;
    int room=EdFindAsset("@room.start");CHECK(room>=0&&EdOpenRoom(room));
    // 1) Kirp: 400x300 tuvalde 60x80 cizim.
    Canvas(400,300);Box(170,100,60,80,0x8A5A3A);CHECK(Save(folder,L"tablo.png",p1));int tablo=EdImportImage(p1,"tablo");CHECK(tablo>=0);EdJournalBreak();
    {int w,h;CHECK(EdImageTrim(tablo)&&Size(tablo,&w,&h)&&w==62&&h==82);EdJournalBreak();CHECK(EdUndoAll(false)>0&&Size(tablo,&w,&h)&&w==400&&h==300);CHECK(EdUndoAll(true)>0&&Size(tablo,&w,&h)&&w==62);}
    // 2) Parcalara ayir: dort yatak (iki satir), okuma sirasi.
    Canvas(500,300);Box(20,20,100,60,0xC09030);Box(260,30,100,60,0x3040A0);Box(30,180,100,60,0x30A040);Box(280,170,100,60,0xA03030);Box(122,40,3,3,0xC09030);
    CHECK(Save(folder,L"yataklar.png",p1));int beds=EdImportImage(p1,"yataklar");CHECK(beds>=0);
    {int first=-1,n=EdImageSplit(beds,&first);CHECK(n==4&&first>=0);
     static const u32 colors[4]={0xC09030,0x3040A0,0x30A040,0xA03030};
     for(int k=0;k<4;++k){char ref[64];sprintf_s(ref,sizeof(ref),"@image.yataklar_%d",k+1);int a=EdFindAsset(ref);CHECK(a>=0);MagImage im;CHECK(EdImgLoadAsset(a,&im));u32 c=im.pixels[(im.height/2)*im.width+im.width/2]&0xFFFFFF;CHECK(c==colors[k]);if(k==0)CHECK(im.width>=105);free(im.pixels);}}
    // 3) Kapi gorseli: motor kapinin yerine gorseli cizer.
    Canvas(40,80);Box(0,0,40,80,0x5A3A20);Box(4,4,32,72,0xB08050);CHECK(Save(folder,L"kapi.png",p1));CHECK(EdImportImage(p1,"kapi")>=0);
    EdStructureRefresh();CHECK(ed_door_count>=1);
    {EdDoor d=ed_doors[0];strcpy_s(d.image,sizeof(d.image),"@image.kapi");CHECK(EdSetDoor(0,&d)&&EdSave()&&Has(room,"image @image.kapi"));
     CHECK(EdPlay(1280,720)&&Engine_Start(1280,720));int door=-1;for(int i=0;i<mag_prop_count;++i)if(mag_objects[i].active&&mag_doors[i].active)door=i;CHECK(door>=0);
     const MagImage* im=MagImageAt(mag_props[door].image);CHECK(im&&im->width==40&&im->height==80);
     Place(PLAYER,mag_props[door].x-90,mag_props[door].y+mag_props[door].d*0.5f-20);for(int t=0;t<10;++t)CHECK(Engine_Step(NULL));Place(CAMERA,mag_props[door].x-600,mag_props[door].y-200);static u32 frame_px[1280*720];static GameOffscreenBuffer frame={frame_px,1280,720,1280*4};CHECK(Engine_Draw(&frame));
     f32 ox,oy,s,z=MagCameraZoom();MagProp* p=&mag_props[door];MagDoorImageRect(mag_doors[door].side==SIDE_LEFT||mag_doors[door].side==SIDE_RIGHT,p->x,p->y,p->w,p->d,40,80,&ox,&oy,&s);
     int fx=(int)((ox+20*s-MagRenderCameraX())*z),fy=(int)((oy+40*s-MagRenderCameraY())*z);CHECK(fx>0&&fy>0&&fx<1280&&fy<720);CHECK((frame_px[fy*1280+fx]&0xFFFFFF)==0xB08050);
     EdStop();}
    // Bozuk gorsel reddedilir.
    {EdDoor d=ed_doors[0];strcpy_s(d.image,sizeof(d.image),"@image.yok");CHECK(!EdSetDoor(0,&d));}
    // 4) Katmanli sahne: 1056x594 tuval; zemin (alt %60), masa (orta), lamba (sol ust).
    Canvas(1056,594);Box(0,240,1056,354,0x6A6A60);CHECK(Save(folder,L"Zemin.png",p1));
    Canvas(1056,594);Box(400,300,240,120,0x8A6A40);CHECK(Save(folder,L"Masa.png",p2));
    Canvas(1056,594);Box(100,60,60,120,0xE0D090);CHECK(Save(folder,L"Lamba.png",p3));
    int before=ed.doc.count;
    {const wchar_t* layers[3]={p1,p2,p3};int got=EdSceneImport(layers,3,NULL);CHECK(got==3&&ed.doc.count==before+3);}
    {f32 k=fminf((f32)ed.doc.width/1056.0f,(f32)ed.doc.height/594.0f);int zemin=PropNamed("zemin"),masa=PropNamed("masa"),lamba=PropNamed("lamba");CHECK(zemin>=0&&masa>=0&&lamba>=0);
     const char* zn=ed.doc.props[zemin].name;char rec[96];sprintf_s(rec,sizeof(rec),"layer %s back",zn);CHECK(strstr(ed.extras,rec)!=NULL);sprintf_s(rec,sizeof(rec),"set %s group 2",zn);CHECK(strstr(ed.extras,rec)!=NULL);
     const char* mn=ed.doc.props[masa].name;sprintf_s(rec,sizeof(rec),"set %s group",mn);CHECK(!strstr(ed.extras,rec));
     f32 sx,sy,sw,sh2;CHECK(EdLvSpriteRect(masa,&sx,&sy,&sw,&sh2));CHECK(fabsf(sx-400*k)<4&&fabsf(sy-300*k)<4&&fabsf(sw-240*k)<4&&fabsf(sh2-120*k)<4);
     const MagLayoutProp* m=&ed.doc.props[masa];CHECK(m->y+m->d>=(int)(420*k)-2&&m->d<=(int)(120*k*0.25f)+2);
     CHECK(EdLvSpriteRect(lamba,&sx,&sy,&sw,&sh2)&&fabsf(sx-100*k)<4&&fabsf(sy-60*k)<4);
     // Motor: oda yuklenir, oyuncu zeminin ustunde yurur (zemin carpismasiz), masaya giremez.
     CHECK(EdPlay(1280,720)&&Engine_Start(1280,720));Place(PLAYER,700*k,500*k);f32 x0=mag_player.x;
     for(int t=0;t<30;++t){GameInput in={0};in.d.is_down=true;CHECK(Engine_Step(&in));}CHECK(mag_player.x>x0+20);
     EdStop();}
    // Duvar katmani (tepeden, tuvalin %40'i): ust duvarin yuksekligi onun tabani; Turkce dosya adi temiz kimlik olur.
    {Canvas(1056,594);Box(0,0,1056,240,0xB0A898);wchar_t pw[1200];CHECK(Save(folder,L"Duvar çıkış.png",pw));const wchar_t* one[1]={pw};int wall=0;
     CHECK(EdSceneImport(one,1,&wall)==1);f32 k=fminf((f32)ed.doc.width/1056.0f,(f32)ed.doc.height/594.0f);CHECK(abs(wall-(int)(240*k))<=1);CHECK(EdFindAsset("@image.duvar_cikis")>=0);}
    // 5) Arayuz: Gorseller sekmesi (secim, kirp, parcala), cok PNG birakma sahne, tek PNG kirpilmis nesne.
    target.width=1700;target.height=1000;target.pitch=1700*4;target.memory=calloc(1700*1000,4);CHECK(target.memory);none.mx=none.my=-1;
    sh.screen=SH_ROLE;sh.role=SH_ROLE_LEVEL;sh.preview=SH_PREVIEW_RIGHT;sh.selected_asset=room;Frame(&none);Frame(&none);lv.mode=LV_MODE_OBJECTS;lo.panel_tab=1;Frame(&none);
    {CHECK(ShFieldRect(ShId("lo.scene",0)).w>10);int k=-1;for(int i=0;i<64;++i)if(lo.image_rects[i].w>10){k=i;break;}CHECK(k>=0);
     Canvas(300,300);Box(100,100,50,50,0x404040);CHECK(Save(folder,L"vazo.png",p1));int vazo=EdImportImage(p1,"vazo");CHECK(vazo>=0);Frame(&none);
     lo.img_sel=vazo+1;Frame(&none);ShRect trim=ShFieldRect(ShId("lo.imgtrim",0));CHECK(trim.w>10);Press(trim);int w,h;CHECK(Size(vazo,&w,&h)&&w==52&&h==52);
     Canvas(300,300);Box(100,100,50,50,0x404040);CHECK(Save(folder,L"saksi.png",p1));
     int count=ed.doc.count;const wchar_t* one[1]={p1};ShDropFiles(one,1,lv.canvas_rect.x+lv.canvas_rect.w*0.5f,lv.canvas_rect.y+lv.canvas_rect.h*0.5f);
     int saksi=EdFindAsset("@image.saksi");CHECK(saksi>=0&&Size(saksi,&w,&h)&&w==50&&h==50&&ed.doc.count==count+1);
     count=ed.doc.count;const wchar_t* layers[2]={p2,p3};ShDropFiles(layers,2,500,400);CHECK(ed.doc.count==count+2&&strstr(lv.status,"Katmanlı sahne")!=NULL);
     {size_t n=(size_t)target.width*target.height;u32* shot=malloc(n*4);for(size_t i=0;shot&&i<n;++i)shot[i]=((u32*)target.memory)[i]|0xFF000000u;Frame(&none);if(shot){for(size_t i=0;i<n;++i)shot[i]=((u32*)target.memory)[i]|0xFF000000u;AseSavePng(L"build\\level-assets.png",shot,target.width,target.height);free(shot);}}}
    sh.screen=SH_START;Frame(&none);free(target.memory);free(px);
    {wchar_t from[1110]={0};wcscpy_s(from,1100,folder);SHFILEOPSTRUCTW op={0};op.wFunc=FO_DELETE;op.pFrom=from;op.fFlags=FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;SHFileOperationW(&op);}
    printf("PASS: %d checks; painted assets in the level: trim in place with undo, split four beds into four images in reading order, door drawn with its own image (bad image refused), layered scene keeps positions (big layer behind and without collision, object box at the drawing's base) and plays, image tab trim, many PNGs dropped become a scene, one dropped PNG becomes a trimmed object.\n",checks);
    return 0;
}
