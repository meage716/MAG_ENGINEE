#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
void Start(void) { }
void Game(void) { MagInventory(); }
static bool Parse(const char* source,MagItemData* result) {
    char text[4096]; strcpy_s(text,sizeof(text),source);
    return MagParseItem(text,"test.mag",result);
}
int main(void) {
    if (!Project("project.mag")) return 1;
    int checks=0; MagItemData data;
    static u32 pixels[1280*720]; GameOffscreenBuffer buffer={pixels,1280,720,5120}; GameInput input={0};
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(ItemData(0,"items/office_key.mag") && mag_item_count==1 && !MagHasItem(0));
    CHECK(!strcmp(mag_items[0].name,"OFIS ANAHTARI") && mag_items[0].group==ITEM_KEY && mag_items[0].image>=0);
    CHECK(mag_item_extra[0].about[0] && MagTakeItem(0) && MagTakeItem(0));
    CHECK(ItemData(0,"items/battery.mag") && ItemCount(0)==2 && mag_item_count==1);
    CHECK(mag_items[0].group==ITEM_CONSUMABLE && !strcmp(mag_items[0].name,"PIL"));
    MagItem before=mag_items[0];
    CHECK(!ItemData(0,"items/missing.mag") && !memcmp(&before,&mag_items[0],sizeof(before)));
    CHECK(!ItemData(-1,"items/note.mag") && !ItemData(32,"items/note.mag"));
    CHECK(!ItemData(1,NULL) && !MagValidItem(1));
    CHECK(!ItemData(1,"../items/note.mag"));
    CHECK(ItemData(1,"items/note.mag") && !MagItemError()[0] && mag_item_count==2);
    CHECK(Parse("# comment\r\nMAG_ITEM 1\r\nname test item\r\ndescription some words for testing\r\n",&data));
    CHECK(!strcmp(data.item.name,"test item") && !strcmp(data.extra.label,"test item") && data.item.group==ITEM_GENERAL && data.item.image==-1);
    CHECK(!strcmp(data.extra.about,"some words for testing"));
    // Hikaye metni: kucuk harf, Turkce, noktalama, tirnak, # ve satir basi oldugu gibi kalir.
    CHECK(Parse("MAG_ITEM 1\nname Eski mektup (1878)\ndescription \"Ron'un evi, oda #3.\"\\nMührü kırık; kokusu tuhaf…\n",&data));
    CHECK(!strcmp(data.extra.label,"Eski mektup (1878)") && !strcmp(data.extra.about,"\"Ron'un evi, oda #3.\"\nMührü kırık; kokusu tuhaf…"));
    CHECK(Parse("MAG_ITEM 1\nname Mektup\npage Oda #3, ikinci kat\ngroup key # yorum\n",&data) && !strcmp(data.extra.page[0],"Oda #3, ikinci kat") && data.item.group==ITEM_KEY);
    const char* invalid[]={"MAG_ITEM 2\nname TEST", "MAG_ITEM 1", "MAG_ITEM 1\nname TEST\nname OTHER",
        "MAG_ITEM 1\nname TEST\ngroup wrong", "MAG_ITEM 1\nname TEST\nunknown field",
        "MAG_ITEM 1\nname 0123456789012345678901234567890123456789012345678901234567890123", "MAG_ITEM 1\nname TEST\nicon",
        "MAG_ITEM 1\nname TEST\ngroup key extra", "MAG_ITEM 1\nname TEST\ndescription bozuk \xFF"};
    for(int i=0;i<9;++i) CHECK(!Parse(invalid[i],&data));
    CHECK(ItemDescription(0,"one two three.") && !strcmp(mag_item_extra[0].about,"one two three."));
    static char longest[401]; memset(longest,'a',400);
    CHECK(!ItemDescription(0,longest) && !strcmp(mag_item_extra[0].about,"one two three."));
    longest[399]=0; CHECK(ItemDescription(0,longest) && strlen(mag_item_extra[0].about)==399);
    CHECK(!ItemDescription(0,NULL) && !ItemDescription(31,"TEXT"));
    CHECK(ItemDescription(0,"") && !mag_item_extra[0].about[0]);
    // Uzun aciklama cizimde satirlara bolunur, sigmayan son satir "..." ile biter.
    {char rows[8][MAG_WRAP_ROW]; CHECK(MagWrapText(0,"bir iki uc dort bes alti yedi sekiz dokuz on",200,rows,8)>1);
     CHECK(MagDrawWrapped(0,0,200,2,18,0xFFFFFF,"bir iki uc dort bes alti yedi sekiz dokuz on")==2);}
    // Dosya okunur ama gorsel yuklenemezse onceki tanim da korunur.
    wchar_t folder[1024],path[1024]; char name[256];
    CHECK(GetModuleFileNameW(NULL,folder,1024)>0);
    wchar_t* slash=wcsrchr(folder,L'\\'); CHECK(slash!=NULL); slash[1]=0;
    CHECK(!wcscat_s(folder,1024,L"data") && GetTempFileNameW(folder,L"itm",0,path));
    CHECK(WideCharToMultiByte(CP_UTF8,0,wcsrchr(path,L'\\')+1,-1,name,256,NULL,NULL));
    FILE* file=NULL; CHECK(!_wfopen_s(&file,path,L"wb") && file);
    CHECK(fputs("MAG_ITEM 1\nname REPLACEMENT\nicon icons/missing-test.png",file)>=0);
    CHECK(!fclose(file)); before=mag_items[0];
    CHECK(!ItemData(0,name) && !memcmp(&before,&mag_items[0],sizeof(before)));
    CHECK(!ItemData(2,name) && !MagValidItem(2) && mag_item_count==2);
    CHECK(DeleteFileW(path));
    CHECK(ItemData(0,"items/office_key.mag") && ItemCount(0)==2);
    GameUpdateAndRender(&buffer,&input,0);
    CHECK(mag_inventory_selected==0);
    FILE* picture=NULL; CHECK(!fopen_s(&picture,"build/item_inventory.ppm","wb") && picture);
    fprintf(picture,"P6\n1280 720\n255\n");
    for(int i=0;i<1280*720;++i) { fputc((int)((pixels[i]>>16)&255),picture); fputc((int)((pixels[i]>>8)&255),picture); fputc((int)(pixels[i]&255),picture); }
    CHECK(!fclose(picture));
    printf("PASS: %d checks; item data, preserved counts, atomic failures and wrapped inventory descriptions.\n",checks);
    return 0;
}
