// 27.5: rol ekranlarinin gercek isle olcumu. Her rol icin gercek bir oyundan bir is, kullanicinin yapacagi gibi kabuk
// ekranindan (fare tiklamasi, surukleme, yazma) yapilir; adimlar sayilir ve build/role_tasks.txt'ye yazilir.
// Rapor once/sonra karsilastirmasinin tabanidir: ekran degisince adim sayisi buradan okunur.
// Seviye Tasarimcisi isi (bolge 4, kutuphane): yeni oda, giris odasina kapi, baslik "Kutuphane", uc gorselli nesne,
// kapiya anahtar kilidi. Senarist isi: Valentin ile ilk konusma (iki satir, iki secenekli secim, secenege etki).
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,lv.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static int steps;
static char log_text[4096];
static void Frame(const ShInput* in) {
    ShFrame(&target, in, 1.0f);
}
static ShInput At(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true;
    in.mx = x;
    in.my = y;
    return in;
}
static void Note(const char* what) {
    ++steps;
    size_t n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "  %2d. %s\n", steps, what);
}
static void Click(f32 x, f32 y) {
    ShInput in = At(x, y);
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
}
static void ClickRect(ShRect r, const char* what) {
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    Note(what);
}
static void Drag(f32 x0, f32 y0, f32 x1, f32 y1, const char* what) {
    ShInput in = At(x0, y0);
    Frame(&in);
    in.pressed = in.down = true;
    Frame(&in);
    in.pressed = false;
    for (int k = 1; k <= 5; ++k) {
        in.mx = x0 + (x1 - x0) * (f32)k / 5;
        in.my = y0 + (y1 - y0) * (f32)k / 5;
        Frame(&in);
    }
    in.down = false;
    in.released = true;
    Frame(&in);
    Frame(&none);
    Note(what);
}
static f32 SX(f32 wx) {
    return lv.canvas_rect.x + (wx - lv.pan_x) * lv.zoom;
}
static f32 SY(f32 wy) {
    return lv.canvas_rect.y + (wy - lv.pan_y) * lv.zoom;
}
static ShRect Field(const char* key, int index) {
    for (f32 y = 0; y <= li.content + 40; y += 40) {
        li.scroll = y;
        Frame(&none);
        ShRect r = ShFieldRect(ShId(key, index));
        if (r.w > 10 && r.y > 0) return r;
    }
    return (ShRect){-100, -100, 0, 0};
}
static f32 Split(ShRect r) {
    return fminf(r.w * 0.45f, ShDp(120));
}
// Alana yaz: tikla + yaz + Enter (kullanici icin tek adim sayilir).
static void Type(ShRect r, const char* text, const char* what) {
    f32 x = r.x + Split(r) + 6, y = r.y + r.h * 0.5f;
    Click(x, y);
    ShInput in = At(x, y);
    for (int i = 0; i < 48; ++i) {
        in.backspace = true;
        Frame(&in);
    }
    in.backspace = false;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0;
    in.enter = true;
    Frame(&in);
    Frame(&none);
    Note(what);
}
// Secim listesi: ac (1) + sec (1).
static bool Pick(ShRect r, const char* item, const char* what) {
    Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
    Note("liste ac");
    if (!shf.popup) return false;
    int idx = -1;
    for (int i = 0; i < shf.count; ++i)
        if (!strcmp(shf.items[i], item)) idx = i;
    if (idx < 0) return false;
    shf.scroll = idx >= 8 ? idx - 4 : 0;
    Frame(&none);
    Click(shf.box.x + ShDp(30), shf.box.y + shf.head + ShDp(2) + (f32)(idx - shf.scroll) * ShDp(24) + ShDp(12));
    Note(what);
    return true;
}
// Secim listesi: ac (1) + adinda 'part' gecen ogeyi sec (1).
static bool PickLike(ShRect r, const char* part, const char* what) {
    Click(r.x + r.w - ShDp(30), r.y + r.h * 0.5f);
    Note("liste ac");
    if (!shf.popup) return false;
    int idx = -1;
    for (int i = 0; i < shf.count && idx < 0; ++i)
        if (strstr(shf.items[i], part)) idx = i;
    if (idx < 0) return false;
    shf.scroll = idx >= 8 ? idx - 4 : 0;
    Frame(&none);
    Click(shf.box.x + ShDp(30), shf.box.y + shf.head + ShDp(2) + (f32)(idx - shf.scroll) * ShDp(24) + ShDp(12));
    Note(what);
    return true;
}
static int ImageCell(const char* ref) {
    int asset = EdFindAsset(ref), n = 0;
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_IMAGE) {
            if (i == asset) return n;
            ++n;
        }
    return -1;
}
// Senarist tuvali: yazma tuvalin disinda imlecle (odak alanindadir).
static ShInput StoryOver(void) {
    return At(st.canvas.x + ShDp(30), st.canvas.y + ShDp(30));
}
static void StoryType(const char* text, const char* what) {
    ShInput in = StoryOver();
    in.mx = -5;
    in.inside = true;
    in.char_count = 0;
    for (const char* c = text; *c; ++c) in.chars[in.char_count++] = (u32)(unsigned char)*c;
    Frame(&in);
    in.char_count = 0;
    in.enter = true;
    Frame(&in);
    Frame(&none);
    Note(what);
}
static ShRect StoryField(const char* key, int index) {
    for (f32 y = 0; y <= st.ins_content + 40; y += 40) {
        st.ins_scroll = y;
        Frame(&none);
        ShRect r = ShFieldRect(ShId(key, index));
        if (r.w > 10 && r.y > 0) return r;
    }
    return (ShRect){-100, -100, 0, 0};
}
static int WorldIndex(int asset) {
    for (int i = 0; i < ed_world_count; ++i)
        if (ed_world[i].asset == asset) return i;
    return -1;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], project[1200], manifest[1300], png[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-roletask-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(project, 1200, L"%ls\\oyun", folder);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    // Hazirlik (isin parcasi degil): uc gorsel ve anahtar esya projede.
    const char* names[3] = {"raf", "masa", "koltuk"};
    for (int k = 0; k < 3; ++k) {
        static u32 px[16 * 24];
        for (int i = 0; i < 16 * 24; ++i) px[i] = 0xFF000000u | (0x302010u * (u32)(k + 2));
        swprintf_s(png, 1200, L"%ls\\%hs.png", folder, names[k]);
        CHECK(AseSavePng(png, px, 16, 24) && EdImportImage(png, names[k]) >= 0);
    }
    CHECK(EdNewContent(MAG_CONTENT_ITEM, "anahtar") >= 0);
    target.width = 1700;
    target.height = 1000;
    target.pitch = 1700 * 4;
    target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_LEVEL;
    sh.preview = SH_PREVIEW_RIGHT;
    ed_open_dry = true;
    int start = EdFindAsset("@room.start");
    sh.selected_asset = start;
    Frame(&none);
    Frame(&none);
    lo.snap = 0;
    strcpy_s(log_text, sizeof(log_text), "SEVIYE TASARIMCISI - kutuphane (yeni oda, kapi, baslik, 3 gorsel, kilit)\n");

    // 1) Dunya: yeni oda ve kapi.
    ClickRect(ShFieldRect(ShId("lv.tab", LV_MODE_WORLD)), "Dunya sekmesi");
    CHECK(lv.mode == LV_MODE_WORLD);
    int before = ed.project.count;
    ClickRect(ShFieldRect(ShId("lo.wnew", 0)), "Yeni oda");
    CHECK(ed.project.count == before + 1);
    int room = ed.project.count - 1;
    ClickRect(ShFieldRect(ShId("lo.wlink", 0)), "Bagla kipi");
    Frame(&none);
    {
        int a = WorldIndex(start), b = WorldIndex(room);
        CHECK(a >= 0 && b >= 0);
        ShRect ra = LoWorldBox(&ed_world[a]), rb = LoWorldBox(&ed_world[b]);
        Drag(ra.x + ra.w * 0.5f, ra.y + ra.h * 0.5f, rb.x + rb.w * 0.5f, rb.y + rb.h * 0.5f, "giris odasindan yeni odaya surukle (kapi)");
    }
    // 2) Yeni odayi ac: Dunya'da odaya cift tik (27.5a; eskiden sol liste + Nesneler sekmesi, 2 adim).
    {
        ShRect rb = LoWorldBox(&ed_world[WorldIndex(room)]);
        ShInput in = At(rb.x + rb.w * 0.5f, rb.y + rb.h * 0.5f);
        Frame(&in);
        in.pressed = in.down = in.double_click = true;
        Frame(&in);
        in.pressed = in.down = in.double_click = false;
        in.released = true;
        Frame(&in);
        Frame(&none);
        Frame(&none);
        Note("Dunya'da yeni odaya cift tik (acar)");
    }
    CHECK(ed.loaded && !strcmp(ed.file, ed.project.entries[room].file));
    // 3) Baslik: oda bos yere tiklayinca secilir.
    if (lo.sel_kind != LO_SEL_NONE && lo.sel_kind != LO_SEL_ROOM) { // secim yokken panel zaten odanindir
        Click(SX(4), SY(4));
        Note("odanin bos yerine tikla (secim kalkar)");
    }
    Type(Field("li.title", 0), "Kutuphane", "Baslik alanina yaz");
    // 4) Gorseller: sekme + her gorsel icin kucuk resme tikla, tuvale tikla.
    ClickRect(ShFieldRect(ShId("lo.ptab", 1)), "Gorseller sekmesi");
    if (lo.panel_tab != 1) lo.panel_tab = 1;
    Frame(&none);
    Frame(&none);
    for (int k = 0; k < 3; ++k) {
        char ref[32];
        sprintf_s(ref, sizeof(ref), "@image.%s", names[k]);
        int cell = ImageCell(ref);
        CHECK(cell >= 0);
        ShRect c = lo.image_rects[cell];
        Drag(c.x + c.w * 0.5f, c.y + c.h * 0.5f, SX((f32)(300 + 200 * k)), SY(400), "kucuk resmi tuvale surukle");
    }
    int placed = 0;
    for (int i = 0; i < ed.doc.count; ++i) placed += ed.doc.props[i].sprite[0] != 0;
    CHECK(placed == 3);
    // 5) Kapi kilidi: kapiyi sec, Kilit listesinden anahtar.
    EdStructureRefresh();
    CHECK(ed_door_count >= 1);
    {
        int dx, dy, dw, dh;
        EdDoorRect(&ed_doors[0], &ed.doc, &dx, &dy, &dw, &dh);
        Click(SX((f32)dx + (f32)dw * 0.5f), SY((f32)dy + (f32)dh * 0.5f));
        Note("tuvalde kapiya tikla");
        if (lo.sel_kind != LO_SEL_DOOR) {
            lo.sel_kind = LO_SEL_DOOR;
            lo.sel = 0;
            Note("TAKILMA: kapi tuvalden secilemedi");
        }
    }
    CHECK(Pick(Field("li.lock", 0), "@item.anahtar", "Kilit: anahtar"));
    EdStructureRefresh();
    CHECK(!strcmp(ed_doors[0].lock, "@item.anahtar"));
    {
        char title[300];
        EdTitle(title, sizeof(title));
        CHECK(!strcmp(title, "Kutuphane"));
    }
    size_t n = strlen(log_text);
    int level_steps = steps;
    snprintf(log_text + n, sizeof(log_text) - n, "  TOPLAM: %d adim\n", steps);

    // SENARIST: Valentin ile ilk konusma. Iki satir, iki secenekli secim, birinci secenek bir degeri arttirir.
    steps = 0;
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "SENARIST - Valentin (iki satir, iki secenek, secenege etki)\n");
    CHECK(EdAddGameName("guven", false));
    sh.role = SH_ROLE_STORY;
    sh.selected_asset = -1;
    Frame(&none);
    Frame(&none);
    ClickRect(ShFieldRect(ShId("st.first", 0)), "Ilk diyalog");
    Frame(&none);
    CHECK(st.asset >= 0 && ed_story.nodes == 1);
    {
        ShRect n1 = st.views[0].box;
        ShInput in = At(n1.x + n1.w + ShDp(120), n1.y + ShDp(40));
        Frame(&in);
        in.pressed = in.down = in.double_click = true;
        Frame(&in);
        in.pressed = in.down = in.double_click = false;
        in.released = true;
        Frame(&in);
        Frame(&none);
        Note("bos yere cift tik (yeni satir)");
    }
    StoryType("Sen... burada misin?", "satiri yaz + Enter");
    {
        ShInput in = StoryOver();
        Frame(&in);
        Frame(&none);
        in = StoryOver();
        in.tab = true;
        Frame(&in);
        Frame(&none);
        Note("Tab (bagli sonraki satir)");
    }
    StoryType("Kapiyi acma.", "satiri yaz + Enter");
    int story_before = ed_story.nodes;
    ClickRect(ShFieldRect(ShId("st.add", ED_NODE_CHOICE)), "+ Secim");
    CHECK(ed_story.nodes == story_before + 1 && EdStoryChoiceCount(&ed_story, story_before) == 2);
    int first = -1, second = -1;
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].node, ed_story.node[story_before].key)) {
            if (first < 0)
                first = j;
            else if (second < 0)
                second = j;
        }
    CHECK(first >= 0 && second >= 0);
    const char* texts[2] = {"Sana guveniyorum.", "Gitmeliyim."};
    int picks[2] = {first, second};
    for (int k = 0; k < 2; ++k) {
        ShRect r = StoryField("st.ctext", picks[k]);
        CHECK(r.w > 10);
        Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
        Frame(&none);
        ShInput in = StoryOver();
        in.mx = -5;
        in.select_all = true;
        Frame(&in);
        StoryType(texts[k], "secenek metnine tikla + yaz");
        CHECK(!strcmp(ed_story.choice[picks[k]].text, texts[k]));
    }
    {
        ShRect o = StoryField("st.copen", first);
        ClickRect(o, "secenegin kosul/etki bolumunu ac");
        ShRect e = StoryField("st.eadd", 50000 + first);
        CHECK(e.w > 10);
        ClickRect(e, "+ Etki (ilk deger: guven +1)");
        CHECK(ed_story.choice[first].effects == 1 && !strcmp(ed_story.choice[first].effect[0].target, "guven"));
    }
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "  TOPLAM: %d adim\n", steps);
    int story_steps = steps;

    // UI: duraklatma menusu. Hazir menuler, duraklatma ekraninda ilk dugmenin yazisi "Devam et", kopyasi "Ayarlar".
    steps = 0;
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "UI - duraklatma menusu (hazir menu, dugme yazisi, yeni dugme)\n");
    sh.role = SH_ROLE_UI;
    sh.selected_asset = -1;
    Frame(&none);
    Frame(&none);
    ClickRect(ShFieldRect(ShId("ui.make", 1)), "Hazir menuler (ana menu + duraklatma)");
    int pause = EdFindAsset("@ui.pause");
    CHECK(pause >= 0);
    if (uiv.asset != pause) {
        sh.selected_asset = pause;
        Note("sol listede duraklatma ekranina tikla");
        Frame(&none);
        Frame(&none);
    }
    CHECK(ed_ui.ok && uiv.asset == pause);
    int button = -1;
    for (int i = 0; i < ed_ui.def.count && button < 0; ++i)
        if (ed_ui.def.item[i].kind == SC_BUTTON) button = i;
    CHECK(button >= 0);
    {
        ShRect r = UiItemRect(button, NULL);
        ClickRect((ShRect){r.x + r.w * 0.5f - 1, r.y + r.h * 0.5f - 1, 2, 2}, "tuvalde dugmeye tikla");
        CHECK(uiv.sel == button);
    }
    {
        ShRect r = {-100, -100, 0, 0};
        for (f32 y = 0; y <= uiv.form_content + 60 && r.w < 10; y += 40) {
            uiv.form_scroll = y;
            Frame(&none);
            Frame(&none);
            ShRect s = ShFieldRect(ShId("ui.text", 0));
            if (s.w > 10 && s.y > 0) r = s;
        }
        CHECK(r.w > 10);
        Type(r, "Devam et", "Yazi alanina yaz");
        CHECK(!strcmp(ed_ui.def.item[button].text, "Devam et"));
    }
    {
        int before_count = ed_ui.def.count;
        ShInput in = At(-5, -5);
        in.inside = true;
        shu.focus = 0;
        in.duplicate = true;
        Frame(&in);
        Frame(&none);
        Note("Ctrl+D (kopya)");
        CHECK(ed_ui.def.count == before_count + 1 && uiv.sel == before_count);
        ShRect r = {-100, -100, 0, 0};
        for (f32 y = 0; y <= uiv.form_content + 60 && r.w < 10; y += 40) {
            uiv.form_scroll = y;
            Frame(&none);
            Frame(&none);
            ShRect s = ShFieldRect(ShId("ui.text", 0));
            if (s.w > 10 && s.y > 0) r = s;
        }
        Type(r, "Ayarlar", "Yazi alanina yaz");
        CHECK(!strcmp(ed_ui.def.item[uiv.sel].text, "Ayarlar"));
    }
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "  TOPLAM: %d adim\n", steps);
    int ui_steps = steps;

    // SES: kutuphaneye ortam sesi. WAV dosyasini birak, odayi sec, ortam sesi olarak bagla.
    steps = 0;
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "SES - kutuphane ortam sesi (birak, oda, bagla)\n");
    {
        int frames = 44100 / 4;
        swprintf_s(png, 1200, L"%ls\\ugultu.wav", folder);
        FILE* f = NULL;
        CHECK(!_wfopen_s(&f, png, L"wb") && f);
        u32 data = (u32)frames * 2, h[11] = {0x46464952u, 36 + data, 0x45564157u, 0x20746D66u, 16, 1u | (1u << 16), 44100, 88200,
                                              2u | (16u << 16), 0x61746164u, data};
        fwrite(h, 4, 11, f);
        for (int i = 0; i < frames; ++i) {
            short s = (short)(3000 * ((i / 50) % 2 ? 1 : -1));
            fwrite(&s, 2, 1, f);
        }
        fclose(f);
    }
    sh.role = SH_ROLE_SOUND;
    sh.selected_asset = -1;
    Frame(&none);
    Frame(&none);
    ShDropFile(png, 600, 400);
    Frame(&none);
    Note("WAV dosyasini editore birak");
    CHECK(EdFindAsset("@sound.ugultu") >= 0);
    {
        ShRect r = {-100, -100, 0, 0};
        for (f32 y = 0; y <= so.form_content + 60 && r.w < 10; y += 40) {
            so.form_scroll = y;
            Frame(&none);
            Frame(&none);
            ShRect s = ShFieldRect(ShId("so.room", 0));
            if (s.w > 10 && s.y > 0) r = s;
        }
        CHECK(r.w > 10);
        if (so.room != room) CHECK(PickLike(r, ed.project.entries[room].id, "Oda: kutuphane")); // seviyede acik oda zaten secili
        CHECK(so.room == room);
    }
    {
        ShRect r = {-100, -100, 0, 0};
        for (f32 y = 0; y <= so.form_content + 60 && r.w < 10; y += 40) {
            so.form_scroll = y;
            Frame(&none);
            Frame(&none);
            ShRect s = ShFieldRect(ShId("so.amb", 0));
            if (s.w > 10 && s.y > 0) r = s;
        }
        CHECK(r.w > 10);
        CHECK(PickLike(r, "ugultu", "Ortam sesi: ugultu"));
        static char rt[ED_TEXT_BYTES];
        wchar_t rp[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, rp, 1024) && EdRead(rp, rt, sizeof(rt)) && strstr(rt, "ambience @sound.ugultu"));
    }
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "  TOPLAM: %d adim\n", steps);
    int sound_steps = steps;

    // YAZILIMCI: kutuphane kapisi anahtarla acilsin (oyun dilinde olay). Sablonlar sekmesi, kilitli kapi sablonu, Kaydet.
    steps = 0;
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "YAZILIMCI - kilitli kapi olayi (sablon, kaydet)\n");
    sh.role = SH_ROLE_CODE;
    cdv.view = 1; // kod alani (varsayilan kod haritasi, 27.5g)
    sh.selected_asset = -1;
    Frame(&none);
    Frame(&none);
    ClickRect(ShFieldRect(ShId("cd.tab", 3)), "Sablonlar sekmesi");
    Frame(&none);
    Frame(&none);
    size_t code_before = strlen(cdv.text);
    ClickRect(ShFieldRect(ShId("cd.tpl", 1)), "Kilitli kapi sablonu");
    Frame(&none);
    CHECK(strlen(cdv.text) > code_before && strstr(cdv.text, "Kilitli"));
    ClickRect(ShFieldRect(ShId("cd.save", 0)), "Kaydet (denetler)");
    CHECK(!CdDirty() && cdv.error_count == 0);
    n = strlen(log_text);
    snprintf(log_text + n, sizeof(log_text) - n, "  TOPLAM: %d adim\n", steps);
    int code_steps = steps;
    steps = level_steps + story_steps + ui_steps + sound_steps + code_steps;
    FILE* out = NULL;
    if (!_wfopen_s(&out, L"role_tasks.txt", L"wb") && out) {
        fputs(log_text, out);
        fclose(out);
    }
    fputs(log_text, stderr);
    printf("PASS: %d checks; role tasks through the shell: level designer (library room, door, title, three images, lock) %d "
           "steps, writer (two lines, two choices, effect) %d steps, UI (ready menus, button text, new button) %d steps, sound (drop, room, ambience) "
           "%d steps, programmer (template, save) %d steps (report role_tasks.txt).\n",
           checks, level_steps, story_steps, ui_steps, sound_steps, code_steps);
    return 0;
}
