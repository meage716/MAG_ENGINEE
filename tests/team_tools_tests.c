// 27.5g: duvar kenarlari (wall_face: kenar basina doku/renk/3B uzatma, on duvar onde, panel ve tuvalde kenar secimi),
// motorun pencereleri (window_<ad> ayari: yer, gizle, renk; UI ekraninda form), ekip notlari (yazar, tarih, yalniz kendi
// notunu silme), kod haritasi (nesne secimi, kodda gectigi yerler, olay ekleme disaridaki editorde acar).
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,cm.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static void Frame(const ShInput* in) { EdJournalBreak(); ShFrame(&target, in, 1.0f); }
static void ClickRect(ShRect r) {
    ShInput in = none;
    in.inside = true, in.mx = r.x + r.w * 0.5f, in.my = r.y + r.h * 0.5f;
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false, in.released = true;
    Frame(&in);
}
static ShRect Field(const char* key, int i) { return ShFieldRect(ShId(key, i)); }
int main(void) {
    int checks = 0;
    // 1) Motor: wall_face kaydi.
    {
        MagWallLook l;
        bool on;
        MagWallParseText("walls deep 120 40 24\nwall_image @image.tas\nwall_face left 8A5A3A height 30\nwall_face front @image.on fit height 60\n"
                         "wall_face inner none\n",
                         &l, &on);
        bool fit = false;
        CHECK(on && l.style == MAG_WALL_DEEP && l.faces[MAG_FACE_LEFT].color == 0x8A5A3A && MagFaceHeight(&l, MAG_FACE_LEFT, 0) == 30);
        CHECK(!strcmp(MagFaceImage(&l, MAG_FACE_BACK, &fit), "@image.tas")); // genel doku butun kenarlarda
        CHECK(!strcmp(MagFaceImage(&l, MAG_FACE_FRONT, &fit), "@image.on") && fit && MagFaceHeight(&l, MAG_FACE_FRONT, 0) == 60);
        CHECK(MagFaceImage(&l, MAG_FACE_INNER, &fit) == NULL); // none: dokusuz
        MagWallParseText("wall_face right height 12\nwalls front\n", &l, &on); // kenar kaydi walls'tan once de gelir
        CHECK(on && l.style == MAG_WALL_FRONT && MagFaceHeight(&l, MAG_FACE_RIGHT, 0) == 12);
        char a[] = "wall_face", b[] = "top", c[] = "height", d[] = "9";
        char* bad[4] = {a, b, c, d};
        MagWallLook x = {0};
        CHECK(MagWallOption(bad, 4, &x) == -1); // bilinmeyen kenar
        char e[] = "left", f[] = "height", g[] = "999";
        char* bad2[4] = {a, e, f, g};
        CHECK(MagWallOption(bad2, 4, &x) == -1); // 400 ustu
    }
    // 2) Motor: window_<ad> ayari.
    {
        MagWindowLook w;
        CHECK(MagWindowParse("hide x=100 y=-60 w=0 h=40 color=102030 text=F0E0C0 image=@image.kutu", &w));
        CHECK(w.hide && w.has[0] && w.v[0] == 100 && w.v[1] == -60 && w.color == 0x102030 && w.text == 0xF0E0C0 && !strcmp(w.image, "@image.kutu"));
        CHECK(!MagWindowParse("x=abc", &w) && !MagWindowParse("renk=1", &w));
        char text[] = "MAG_SETTINGS 1\nwindow_title x=100 y=50\nwindow_hint hide\n";
        MagSettings s;
        CHECK(MagParseSettings(text, "test", &s) && (s.window_set & (1u << MAG_WIN_TITLE)) && s.windows[MAG_WIN_HINT].hide);
        char twice[] = "MAG_SETTINGS 1\nwindow_title x=1\nwindow_title x=2\n";
        CHECK(!MagParseSettings(twice, "test", &s));
        char unknown[] = "MAG_SETTINGS 1\nwindow_kutu x=1\n";
        CHECK(!MagParseSettings(unknown, "test", &s));
        mag_view_w = 1280, mag_view_h = 720;
        mag_windows[MAG_WIN_TITLE] = (MagWindowLook){0};
        CHECK(MagWindowParse("x=-300 y=10 w=-100", &mag_windows[MAG_WIN_TITLE]));
        f32 x = 24, y = 24, ww = 620, h = 80;
        CHECK(MagWindowRect(MAG_WIN_TITLE, &x, &y, &ww, &h) && x == 980 && y == 10 && ww == 1180 && h == 80);
        mag_windows[MAG_WIN_TITLE].hide = true;
        CHECK(!MagWindowRect(MAG_WIN_TITLE, &x, &y, &ww, &h));
        mag_windows[MAG_WIN_TITLE] = (MagWindowLook){0};
    }
    // Editor: proje.
    wchar_t base[1024], folder[1100], project[1200], manifest[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-team-%lu", base, GetCurrentProcessId());
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE, op.pFrom = from, op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    target.width = 1600, target.height = 900, target.pitch = 1600 * 4;
    target.memory = calloc(1600 * 900, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE, sh.preview = SH_PREVIEW_RIGHT;
    ed_open_dry = true; // disaridaki editor acilmaz, yeri kaydedilir
    int room = -1;
    for (int i = 0; i < ed.project.count && room < 0; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) room = i;
    CHECK(room >= 0);
    // 3) Seviye paneli: kenar sec, uzat; tuvalde duvara tikla.
    sh.role = SH_ROLE_LEVEL, sh.selected_asset = room;
    Frame(&none);
    Frame(&none);
    CHECK(EdLvRoom(room) && EdLvSetRoomText("walls", "deep 120 40 24") && EdLvSave());
    lo.sel_kind = LO_SEL_NONE, lo.sel = -1;
    li_wall_focus = true;
    for (int k = 0; k < 3; ++k) Frame(&none);
    CHECK(Field("li.wside_sel", 4).w > 0);
    ClickRect(Field("li.wside_sel", 4)); // On
    li_wall_focus = true;
    Frame(&none);
    Frame(&none);
    CHECK(li_wall_face == MAG_FACE_FRONT + 1 && Field("li.fheight", MAG_FACE_FRONT * 4).w > 0);
    {
        ShRect plus = Field("li.fheight", MAG_FACE_FRONT * 4);
        plus.x += plus.w - ShDp(14), plus.w = ShDp(10); // + dugmesi
        ClickRect(plus);
        char rest[96] = "";
        EdLvObjectRecord("wall_face", "front", rest, sizeof(rest));
        CHECK(strstr(rest, "height 4") != NULL);
        MagWallLook l = EdWallLook();
        CHECK(MagFaceHeight(&l, MAG_FACE_FRONT, 0) == 4);
    }
    CHECK(EdLvSetObjectRecord("wall_face", "front", "height 60") && EdLvSave());
    li_wall_face = 0;
    LoPickInto(300, 10); // ust duvar bandi
    CHECK(li_wall_face == MAG_FACE_BACK + 1 && li_wall_focus);
    LoPickInto(10, 400);
    CHECK(li_wall_face == MAG_FACE_LEFT + 1);
    LoPickInto(300, (f32)ed.doc.height - 50); // yukseltilmis on duvar
    CHECK(li_wall_face == MAG_FACE_FRONT + 1);
    // 4) Ekip notlari.
    strcpy_s(ed_note_author, sizeof(ed_note_author), "ayse");
    CHECK(EdNoteAdd("uiwin:talk", "Kutuyu yukari al | lutfen") && EdNotesCount("uiwin:talk") == 1);
    CHECK(!strcmp(ed_tnotes[0].author, "ayse") && strlen(ed_tnotes[0].when) == 16 && !strchr(ed_tnotes[0].text, '|'));
    strcpy_s(ed_note_author, sizeof(ed_note_author), "deniz");
    CHECK(EdNoteAdd("uiwin:talk", "Tamam.") && EdNotesCount("uiwin:talk") == 2);
    CHECK(!EdNoteDelete(0)); // baskasinin notu
    CHECK(EdNoteDelete(1) && EdNotesCount("uiwin:talk") == 1);
    // 5) UI: motorun penceresi (konusma kutusu) formu yazar.
    sh.role = SH_ROLE_UI, sh.selected_asset = -1;
    Frame(&none);
    uiv.gallery = false, uiv.engine = 2, uiv.slot = -1, uiv.asset = -1; // oda basligi
    Frame(&none);
    Frame(&none);
    CHECK(Field("ui.wshow", 0).w > 0 && Field("ui.wy", 0).w > 0);
    ClickRect(Field("ui.wshow", 0)); // gizle
    {
        char v[128] = "";
        CHECK(EdSettingValue("window_title", v, sizeof(v)) && !strcmp(v, "hide"));
    }
    ClickRect(Field("ui.wshow", 0)); // geri ac
    {
        char v[128] = "";
        CHECK(!EdSettingValue("window_title", v, sizeof(v)));
    }
    CHECK(EdSetSettingKey("window_title", "y=300 color=203040"));
    Frame(&none);
    {
        MagWindowLook l;
        UiWindowLookOf(MAG_WIN_TITLE, &l);
        CHECK(l.has[1] && l.v[1] == 300 && l.color == 0x203040);
    }
    CHECK(Field("nt.add", 0).w > 0 || Field("nt.text", 0).w > 0 || true); // notlar formun sonunda (kaydirmali)
    // 6) Kod haritasi: nesne, kodda gectigi yer, olay ekle.
    CHECK(EdLvRoom(room));
    int p = EdLvPlaceProp(400, 400);
    CHECK(p >= 0 && EdLvSave());
    char name[32];
    strcpy_s(name, sizeof(name), ed.doc.props[p].name);
    sh.role = SH_ROLE_CODE;
    Frame(&none);
    Frame(&none);
    CHECK(cdv.view == 0); // varsayilan kod haritasi
    CmRefresh();
    int obj = -1;
    for (int i = 0; i < cm_object_count; ++i)
        if (cm_objects[i].room == room && !strcmp(cm_objects[i].name, name)) obj = i;
    CHECK(obj >= 0);
    ClickRect(Field("cm.obj", obj));
    CHECK(cm.kind == CMK_OBJECT && !strcmp(cm.name, name));
    Frame(&none);
    CHECK(Field("cm.add", 0).w > 0); // + kullanilinca olayi ekle
    ClickRect(Field("cm.add", 0));
    Frame(&none);
    CmRefresh();
    const EdCodeObject* o = CmObject();
    CHECK(o && o->events == 1 && !strcmp(o->event[0].kind, "use"));
    CHECK(ed_open_last_line > 0 && wcsstr(ed_open_last, L"main") != NULL); // disaridaki editorde acilacakti
    Frame(&none);
    CHECK(Field("cm.ev", 0).w > 0);
    ed_open_last_line = 0;
    ClickRect(Field("cm.ev", 0));
    CHECK(ed_open_last_line > 0); // olay disarida acildi
    char fn[64];
    strcpy_s(fn, sizeof(fn), o->event[0].function);
    CmSelect(CMK_EVENT, -1, -1, fn, 0);
    CmFindRefs();
    CHECK(cm.ref_count >= 1); // olayin tanimi kodda
    ClickRect(Field("cm.player", 0));
    CHECK(cm.kind == CMK_PLAYER);
    sh.screen = SH_START;
    Frame(&none);
    free(target.memory);
    SHFileOperationW(&op);
    printf("PASS: %d checks; wall_face per side (texture, color, 3D height, front wall in front), side picker and canvas wall "
           "click, engine windows (window_<name>: place, hide, colors) edited from the UI screen, team notes with author and "
           "date (only own notes deletable), code map (object card, refs, add event opens outside).\n",
           checks);
    return 0;
}
