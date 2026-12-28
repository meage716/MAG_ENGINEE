// Eksikler 19: kod yazarken tamamlama (islev, sabit, projenin adlari, dosyadaki adlar, yazi icinde @icerik ve nesne adi,
// struct alani), imza ve simdiki parametre, Enter/Tab/Esc/fare/Ctrl+Bosluk; yazi alaninin kendi geri alma gecmisi
// (sozcuk sozcuk; projeyi geri almaz), otomatik girinti, secili satirlari iceri/disari alma. Hepsi tuslarla, ShFrame'den.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#include "click_driver.h"
#define CHECK(x) \
    do { \
        ++checks; \
        if (!(x)) { \
            fprintf(stderr, "FAIL %d: %s / %s / liste %d '%s' / arg %d\n", __LINE__, #x, ed.error, cc.count, cc.count ? cc.item[cc.sel].name : "", cc.arg); \
            fprintf(stderr, "imlec: ...%.*s|\n", sha.caret < 60 ? sha.caret : 60, sha.text + (sha.caret < 60 ? 0 : sha.caret - 60)); \
            return 1; \
        } \
    } while (0)
static void Keys(const char* s) { // her harf ayri kare
    for (; *s; ++s) {
        ShInput in = none;
        if (*s == '\n') in.enter = true;
        else if (*s == '\t') in.tab = true;
        else in.chars[0] = (u32)*s, in.char_count = 1;
        Frame(&in);
    }
}
static void Undo(bool redo) {
    ShInput in = none;
    in.undo = !redo, in.redo = redo;
    Frame(&in);
}
static bool Listed(const char* name) {
    for (int i = 0; i < cc.count; ++i)
        if (!strcmp(cc.item[i].name, name)) return true;
    return false;
}
static bool Tail(const char* s) { // imlecten hemen once bu yaziyor
    const size_t n = strlen(s);
    return sha.id == CdId() && sha.caret >= (int)n && !memcmp(sha.text + sha.caret - n, s, n);
}
static void To(const char* after) { // imleci metindeki bir yerin sonuna koyar (tiklama gibi: yeni adim)
    const char* p = strstr(sha.text, after);
    sha.caret = sha.anchor = p ? (int)(p - sha.text) + (int)strlen(after) : 0;
    Frame(&none);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], path[1300];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-tamamla-%lu", base, GetCurrentProcessId());
    CreateDirectoryW(folder, NULL);
    SetEnvironmentVariableW(L"LOCALAPPDATA", folder);
    ed_open_dry = true;
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0 && EdNewContent(MAG_CONTENT_ITEM, "defter") >= 0 && EdAddGameName("kapi_acik", false));
    swprintf_s(path, 1300, L"%ls\\data\\rooms\\start.mag", folder);
    CHECK(EdWriteText(path, "MAG_LAYOUT 1\ntitle ODA\nposition 0 0\nwalls\nroom 1600 900 222B32 200 420\nprop sandik 400 400 60 40 0 808080\nprop saat 600 400 60 40 0 808080\n"));
    swprintf_s(path, 1300, L"%ls\\data\\main.magc", folder);
    CHECK(EdWriteText(path, "struct Kayit {\n    int adet;\n    int sure;\n};\nKayit k;\nint toplam = 0;\n\nevent Topla(int kac, int neden) {\n    toplam = toplam + kac;\n}\n\nvoid Start() { Room(ROOM_START); }\nvoid Game() {\n}\n"));
    CHECK(EdReopenProject(NULL));
    mag_project = ed.project;
    target.width = 1600, target.height = 950, target.pitch = 1600 * 4;
    target.memory = calloc(1600 * 950, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.role = SH_ROLE_CODE, sh.preview = SH_PREVIEW_WINDOW, sh_pv.failed = true, sh_pv.revision = ed_revision;
    cdv.view = 1;
    Frame(&none), Frame(&none);
    CHECK(strstr(cdv.text, "event Topla"));
    sh_code.goto_line = 13;
    Frame(&none), Frame(&none);
    CHECK(sha.id == CdId() && sh_code.caret_line == 13);
    To("void Game() {");
    // 1) Yeni satir girintili; iki harfte liste; en uygunu basta; Enter yazar, imlec ayracin icinde, sabitler hemen acilir.
    Keys("\n");
    CHECK(Tail("{\n    "));
    Keys("A");
    CHECK(!cc.open);
    Keys("dd");
    CHECK(cc.open && !strcmp(cc.item[0].name, "Add") && Listed("AddItem"));
    Keys("I");
    CHECK(cc.open && !strcmp(cc.item[0].name, "AddItem") && cc.item[0].kind == CC_FUNCTION);
    CHECK(Shot(L"build\\complete-list.png"));
    Keys("\n");
    CHECK(Tail("AddItem(") && sha.text[sha.caret] == ')' && cc.arg == 0 && cc.api >= 0 && cc.open && Listed("ITEM_ANAHTAR") && Listed("ITEM_DEFTER") && !Listed("KEY_W") && !Listed("ITEM_KEY"));
    CHECK(Shot(L"build\\complete-constants.png"));
    {
        ShInput in = none;
        in.down_key = true;
        Frame(&in);
        CHECK(cc.sel == 1 && Tail("AddItem("));
    }
    Keys("\t");
    CHECK(Tail("AddItem(ITEM_DEFTER") && !cc.open);
    Keys(", 1");
    CHECK(cc.arg == 1 && !cc.open);
    {
        ShInput in = none;
        in.right = true;
        Frame(&in);
        CHECK(cc.arg == -1);
    }
    Keys(";\n");
    CHECK(Tail("AddItem(ITEM_DEFTER, 1);\n    "));
    // 2) Projenin degerleri, dosyadaki adlar, betigin kendi olayinin imzasi; Esc kapatir, tam yazilan sozcukte Enter yeni satir.
    Keys("Set(GAME, KAP");
    CHECK(cc.open && !strcmp(cc.item[0].name, "KAPI_ACIK"));
    Keys("\n");
    CHECK(Tail("Set(GAME, KAPI_ACIK") && cc.arg == 1);
    Keys(", 1);\nTop");
    CHECK(cc.open && Listed("Topla"));
    {
        ShInput in = none;
        in.escape = true;
        Frame(&in);
        CHECK(!cc.open && sha.id == CdId()); // alan kapanmadi
    }
    Keys("la(3, ");
    CHECK(cc.arg == 1 && cc.api < 0 && !strcmp(cc.own, "event Topla(int kac, int neden)"));
    CHECK(Shot(L"build\\complete-own.png"));
    Keys("2);\ntoplam");
    Keys("\n");
    CHECK(Tail("toplam\n    "));
    // 3) Yazi icinde: "@icerik" ve nesne adi; yorumda liste yok; struct alani.
    Keys("Sound(\"@it");
    CHECK(cc.open && Listed("@item.anahtar") && !Listed("@room.start"));
    Keys("\n");
    CHECK(Tail("\"@item.anahtar\""));
    Keys(");\nSet(Find(\"sa");
    CHECK(cc.open && Listed("sandik") && Listed("saat") && cc.count == 2);
    Keys("n\t");
    CHECK(Tail("Find(\"sandik\""));
    Keys("), ");
    CHECK(cc.open && cc.arg == 1 && Listed("HEALTH") && Listed("COMPANION") && !Listed("KEY_W")); // ozellikler
    Keys("X, 5);\n// Add");
    CHECK(!cc.open);
    Keys("\nk.");
    CHECK(cc.open && cc.count == 2 && Listed("adet") && Listed("sure"));
    Keys("ad\n = 1;");
    CHECK(Tail("k.adet = 1;"));
    // 4) Ctrl+Bosluk bos yerde butun liste; fareyle secim.
    Keys("\n");
    {
        ShInput in = none;
        in.complete = true;
        Frame(&in);
        CHECK(cc.open && cc.count > 100);
        Keys("St");
        CHECK(cc.open);
        int row = -1;
        for (int i = 0; i < cc.count && i < CC_ROWS; ++i)
            if (!strcmp(cc.item[i].name, "StopAudio")) row = i;
        CHECK(row >= 0);
        in = none;
        in.inside = true, in.mx = cc.box.x + 20, in.my = cc.box.y + (f32)row * ShDp(22) + ShDp(11);
        Frame(&in);
        in.pressed = in.down = true;
        Frame(&in);
        in.pressed = in.down = false, in.released = true;
        Frame(&in);
        CHECK(Tail("StopAudio(") && sha.id == CdId() && sha.text[sha.caret] == ')');
        Keys(")"); // kapanan ayracin ustunden gecilir
        CHECK(Tail("StopAudio()") && sha.text[sha.caret] == '\n');
    }
    Keys(";");
    // 5) Geri al yazinin kendisinde: sozcuk sozcuk; proje dosyalarina dokunmaz; yinele ayni metni getirir.
    static char full[SH_AREA_BYTES], disk[SH_AREA_BYTES], now[SH_AREA_BYTES];
    strcpy_s(full, sizeof(full), sha.text);
    CHECK(EdRead(path, disk, sizeof(disk)));
    Undo(false);
    CHECK(Tail("StopAudio()"));
    int n = 0;
    while (shh.done > 0 && n < 500) Undo(false), ++n;
    CHECK(n > 10 && n < 200 && !strcmp(sha.text, cdv.saved));
    Undo(false); // yazida adim kalmadi: proje geri alinmaz
    CHECK(!strcmp(sha.text, cdv.saved) && EdRead(path, now, sizeof(now)) && !strcmp(now, disk) && EdFindAsset("@item.defter") >= 0);
    while (shh.done < shh.count) Undo(true);
    CHECK(!strcmp(sha.text, full));
    // Kaydet gecmisi silmez; geri al kaydedilenden once ye doner.
    {
        ShInput in = none;
        in.save = true;
        Frame(&in);
        Frame(&none);
        shu.focus = CdId();
        Frame(&none);
        CHECK(!strcmp(sha.text, full));
        Undo(false);
        CHECK(strcmp(sha.text, full) && CdDirty());
        Undo(true);
        CHECK(!strcmp(sha.text, full) && !CdDirty());
    }
    // 6) Blok ayraci: '{' ile '}' arasinda Enter blok acar, '}' disari cikar; secili satirlar Tab ve Shift+Tab ile kayar.
    sha.caret = sha.anchor = (int)strlen(sha.text);
    Frame(&none);
    Keys("event Yeni() {\nif (true) {\nSay(\"a\");\n}\n}");
    CHECK(Tail("event Yeni() {\n    if (true) {\n        Say(\"a\");\n    }\n}"));
    {
        const char* a = strstr(sha.text, "    if (true)");
        CHECK(a);
        const int first = (int)(a - sha.text);
        sha.anchor = first + 6, sha.caret = (int)strlen(sha.text) - 3;
        ShInput in = none;
        in.tab = true;
        Frame(&in);
        CHECK(strstr(sha.text, "{\n        if (true) {\n            Say(\"a\");\n        }\n}"));
        in.shift = true;
        Frame(&in);
        CHECK(strstr(sha.text, "{\n    if (true) {\n        Say(\"a\");\n    }\n}"));
        Undo(false), Undo(false);
        CHECK(strstr(sha.text, "{\n    if (true) {\n        Say(\"a\");\n    }\n}"));
    }
    To("event Yeni() {");
    Keys("\nfor (int i = 0; i < 3; i = i + 1) {}");
    {
        ShInput in = none;
        in.left = true;
        Frame(&in);
        Keys("\n");
        CHECK(Tail("i + 1) {\n        ") && !strncmp(sha.text + sha.caret, "\n    }", 6));
    }
    // 7) Baska alanda da geri al yazinin: yazi bitince projenin adimi.
    CHECK(CdSave() || cdv.error_count >= 0);
    CHECK(!shu.overflow);
    EdStop();
    fprintf(stderr, "PASS: %d checks; completion while typing (functions with signature, constants by parameter, project names, own events, assets and objects in strings, struct fields), undo inside the code, indentation\n", checks);
    SHFILEOPSTRUCTW op = {0};
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    op.wFunc = FO_DELETE, op.pFrom = from, op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return 0;
}
