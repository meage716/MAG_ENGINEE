// Editoru kullanici gibi suren testlerin ortak eli (writer_flow, guide): tiklar, yazar, listeden secer, ekran goruntusu alir.
// Hepsi ShFrame'den gecer: dugme gercekten ekranda ve tiklanabilir degilse is olmaz. editor_runtime.h'den sonra icerilir.
#pragma once
static GameOffscreenBuffer target;
static ShInput none;
static int clicks;
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static bool Shot(const wchar_t* path) {
    u32* copy = malloc((size_t)target.width * (size_t)target.height * 4);
    if (!copy) return false;
    for (int i = 0; i < target.width * target.height; ++i) copy[i] = ((u32*)target.memory)[i] | 0xFF000000u;
    const bool ok = AseSavePng(path, copy, target.width, target.height);
    free(copy);
    if (shu.overflow) fprintf(stderr, "tasan: %s\n", shu.overflow_text);
    return ok && !shu.overflow;
}
static void MouseAt(f32 x, f32 y, bool right) {
    ShInput in = none;
    in.inside = true, in.mx = x, in.my = y;
    Frame(&in);
    if (right) in.rpressed = in.rdown = true;
    else in.pressed = in.down = true;
    Frame(&in);
    in.rpressed = in.rdown = in.pressed = in.down = false, in.released = !right;
    Frame(&in);
    Frame(&none);
    ++clicks;
}
static bool In(ShRect r) { return r.w > 1 && r.y > 0 && r.y + r.h <= (f32)target.height + 1; }
static ShRect Find_(const char* key, int index) { // gorunmuyorsa panel kaydirilir (kullanici tekerlegi cevirir gibi)
    f32* const scroll[] = {&st.ins_scroll, &stb.form_scroll, &cv.panel_scroll, &li.scroll, &lru.form_scroll, &so.form_scroll, &uiv.form_scroll, &uiv.list_scroll, &uiv.game_scroll, &AnHomeScroll};
    Frame(&none);
    ShRect r = ShFieldRect(ShId(key, index));
    for (int s = 0; s < (int)(sizeof(scroll) / sizeof(scroll[0])) && !In(r); ++s) {
        const f32 keep = *scroll[s];
        for (f32 y = 0; y < 3000 && !In(r); y += 90) {
            *scroll[s] = y;
            Frame(&none), Frame(&none);
            r = ShFieldRect(ShId(key, index));
            if (*scroll[s] < y - 1) break;
        }
        if (!In(r)) *scroll[s] = keep, Frame(&none);
    }
    return r;
}
static bool Press(const char* key, int index) {
    const ShRect r = Find_(key, index);
    if (!In(r)) return fprintf(stderr, "ekranda yok: %s %d\n", key, index), false;
    MouseAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
    return true;
}
static void Write(const char* text) { // odaktaki alana; Turkce harflerle
    ShInput in = none;
    in.select_all = true;
    Frame(&in);
    in.select_all = false;
    for (const unsigned char* c = (const unsigned char*)text; *c;) {
        in.char_count = 0;
        while (*c && in.char_count < 12) {
            u32 u = *c++;
            if (u >= 0xC0) {
                int more = u >= 0xE0 ? 2 : 1;
                u &= u >= 0xE0 ? 15 : 31;
                for (; more; --more) u = u << 6 | (*c++ & 63);
            }
            in.chars[in.char_count++] = u;
        }
        Frame(&in);
    }
}
static void Enter(void) {
    ShInput in = none;
    in.enter = true;
    Frame(&in), Frame(&none);
}
static bool Type(const char* key, int index, const char* text) { // alana tikla, yaz, Enter
    const ShRect r = Find_(key, index);
    if (!In(r)) return fprintf(stderr, "alan yok: %s %d\n", key, index), false;
    MouseAt(r.x + r.w * 0.62f, r.y + fminf(r.h * 0.5f, 14), false);
    Write(text), Enter();
    return true;
}
static bool Pick(const char* item) { // acik listeden
    int at = -1;
    for (int i = 0; i < shf.count && at < 0; ++i)
        if (!strncmp(shf.items[i], item, strlen(item))) at = i;
    if (!shf.popup || at < 0) {
        fprintf(stderr, "listede yok: %s (%d oge)", item, shf.count);
        for (int i = 0; i < shf.count && i < 12; ++i) fprintf(stderr, " [%s]", shf.items[i]);
        fprintf(stderr, "\n");
        return false;
    }
    ShInput in = none;
    in.inside = true, in.mx = shf.box.x + 20, in.my = shf.box.y + 20;
    for (int k = 0; k < 200 && (at < shf.scroll || at >= shf.scroll + shf.lines); ++k) in.wheel = at < shf.scroll ? 1.0f : -1.0f, Frame(&in);
    Frame(&none);
    const ShRect r = ShFieldRect(ShId("sh.menu", at));
    MouseAt(r.x + r.w * 0.5f, r.y + r.h * 0.5f, false);
    return true;
}
static bool Seen(const char* key, int index) { return In(Find_(key, index)); }
static bool Secenek(const char* key, int index, const char* item) {
    const ShRect r = Find_(key, index);
    if (!In(r)) return fprintf(stderr, "secici yok: %s %d\n", key, index), false;
    MouseAt(r.x + r.w - 14, r.y + r.h * 0.5f, false);
    return Pick(item);
}
static bool Ask(const char* text) { // ad penceresi
    if (shd.kind == SH_ASK_NONE) return false;
    Write(text), Enter();
    ++clicks;
    return shd.kind == SH_ASK_NONE;
}
static bool Has(const char* ref, const char* needle) {
    static char text[262144];
    wchar_t path[1024];
    const int a = EdFindAsset(ref);
    if (a >= 0 && MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, needle)) return true;
    fprintf(stderr, "dosyada yok (%s): %s\n%s\n", ref, needle, a >= 0 ? text : "-");
    return false;
}
static bool Steps(int n, int key) { // onizlemede oyun adimlari; key > 0 ilk adimda basilir, -1 E
    static GameInput in;
    for (int i = 0; i < n; ++i) {
        memset(&in, 0, sizeof(in));
        in.focused = true;
        if (key > 0 && !i) in.keys[key].pressed = in.keys[key].is_down = true;
        if (key < 0 && !i) in.e.pressed = in.e.is_down = true;
        sh_pv.focus = true;
        (void)ShPvTick(&in, 1.0 / 60.0);
        if (!sh_pv.running) return false;
    }
    return true;
}
static int Errors(void) {
    static MagProjectReport report;
    ed.links_stale = true;
    EdRefreshLinks();
    mag_project = ed.project;
    MagCheckProject(&report, stderr);
    return report.errors;
}
