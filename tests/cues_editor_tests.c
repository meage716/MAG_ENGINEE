// Eksikler 5 (editor): animatorde karenin sesi ve efekti (panel, zaman seridinin sag tik menusu), adli klipte sure ve ayak
// sesi, vurus izi, uzayan silah; sahnede cizim; klip adi degisince ve silinince bagli kayitlar, Aseprite'tan yeniden alinca
// korunur; kullanimlar ve ad degistirme .animag'i gorur; kirilan nesnede efekt animasyonu, olay sayfasinda "Efekt oynat".
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError(),an.status);return 1;}}while(0)
static GameOffscreenBuffer target;
static ShInput none;
static char text[EX_BYTES];
static void Frame(const ShInput* in) {
    EdJournalBreak();
    ShFrame(&target, in, 1.0f);
}
static ShInput At(f32 x, f32 y) {
    ShInput in = none;
    in.inside = true;
    in.mx = x;
    in.my = y;
    return in;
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
// Ozellik panelini alan gorunene kadar kaydirir (yalniz gorunen satir cizilir).
static ShRect Field(uint64_t id) {
    for (f32 y = 0; y < 6000; y += 200) {
        AnHomeScroll = y;
        Frame(&none);
        ShRect r = ShFieldRect(id);
        if (r.w > 0) return r;
        if (AnHomeScroll < y - 1) break; // son
    }
    return (ShRect){0, 0, 0, 0};
}
static bool Press(uint64_t id) {
    ShRect r = Field(id);
    if (r.w <= 0) return false;
    Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    return true;
}
static bool PickItem(const char* part) {
    for (int i = 0; i < shf.count; ++i)
        if (strstr(shf.items[i], part)) {
            ShRect r = ShFieldRect(ShId("sh.menu", i));
            Click(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
            return true;
        }
    return false;
}
static bool Read(int asset) {
    wchar_t path[1024];
    return asset >= 0 && MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, sizeof(text));
}
static bool SaveWav(const wchar_t* path) { // 1 sn sessize yakin 44100 Hz
    static short pcm[44100];
    for (int i = 0; i < 44100; ++i) pcm[i] = (short)(i % 100 * 20);
    u32 data = sizeof(pcm), head[11] = {0x46464952, 36 + data, 0x45564157, 0x20746D66, 16, 1 | 1 << 16, 44100, 88200, 2 | 16 << 16,
                                        0x61746164, data};
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    bool ok = fwrite(head, sizeof(head), 1, f) == 1 && fwrite(pcm, sizeof(pcm), 1, f) == 1;
    return !fclose(f) && ok;
}
static void RClick(ShRect r) {
    ShInput in = At(r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    Frame(&in);
    in.rpressed = in.rdown = true;
    Frame(&in);
    in.rpressed = in.rdown = false;
    Frame(&in);
}
static bool Pick(uint64_t id, const char* item) { return Press(id) && PickItem(item); }
static int Sahne(u32 rgb) { // sahnede bu rengin piksel sayisi
    ShRect r = an.preview_rect;
    int n = 0;
    for (int y = (int)r.y; y < (int)(r.y + r.h); ++y)
        for (int x = (int)r.x; x < (int)(r.x + r.w); ++x) n += (((u32*)target.memory)[y * target.width + x] & 0xFFFFFF) == rgb;
    return n;
}
static bool Has(const char* piece) { return Read(an.anim) && strstr(text, piece); }
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], source[1024], file[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    CHECK(GetFullPathNameW(L"tests\\fixtures\\fx_char.aseprite", 1024, source, NULL));
    swprintf_s(root, 1100, L"%lsmag-cues-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    // Proje: karakter (Aseprite), iki ses, efekt sayfasi, halat ve uc gorseli.
    int anim = EdImportAseprite(source, "kisi");
    CHECK(anim >= 0);
    swprintf_s(file, 1300, L"%ls\\pat.wav", root);
    CHECK(SaveWav(file) && EdImportSound(file, "pat") >= 0);
    swprintf_s(file, 1300, L"%ls\\islik.wav", root);
    CHECK(SaveWav(file) && EdImportSound(file, "islik") >= 0);
    {
        static u32 px[32 * 16];
        for (int i = 0; i < 32 * 16; ++i) px[i] = 0xFFFF00FFu;
        swprintf_s(file, 1300, L"%ls\\iz.png", root);
        CHECK(AseSavePng(file, px, 32, 16) && EdImportImage(file, "iz") >= 0);
        for (int i = 0; i < 32 * 16; ++i) px[i] = 0xFFFFFF00u;
        swprintf_s(file, 1300, L"%ls\\halat.png", root);
        CHECK(AseSavePng(file, px, 8, 2) && EdImportImage(file, "halat") >= 0);
        for (int i = 0; i < 32 * 16; ++i) px[i] = 0xFF00FFFFu;
        swprintf_s(file, 1300, L"%ls\\uc.png", root);
        CHECK(AseSavePng(file, px, 4, 4) && EdImportImage(file, "uc") >= 0);
        wchar_t path[1024];
        CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.iz", "sprites/iz.animag",
                                "MAG_ANIM 1\nsheet @image.iz 16 16\ndirections 1\nnative\nclip idle 0 0 2 5 once\n", NULL) >= 0);
        (void)path;
    }
    anim = EdFindAsset("@anim.kisi");
    CHECK(anim >= 0 && EdFindAsset("@anim.iz") >= 0);

    // 1) Karenin paneli: ses, efekt, yeri, yonu; ikinci kayit; kaldirma.
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4, target.memory = calloc(1700 * 1000, 4);
    CHECK(target.memory);
    none.mx = none.my = -1;
    sh.screen = SH_ROLE;
    sh.role = SH_ROLE_ANIMATION;
    sh.preview = SH_PREVIEW_RIGHT;
    an.frozen = true;
    sh.selected_asset = anim;
    Frame(&none);
    Frame(&none);
    CHECK(an.anim == anim && an.set_ok);
    int vur1 = MAG_ANIM_COUNT;
    while (vur1 < MAG_ANIM_COUNT + an.set.custom_count && strcmp(an.set.custom_names[vur1 - MAG_ANIM_COUNT], "vur1")) ++vur1;
    CHECK(vur1 < MAG_ANIM_COUNT + an.set.custom_count);
    an.sheet_clip = vur1, an.sheet_clip_anim = anim, an.paused = true, an.dir_view = 2, an.dir = 2;
    const MagAnimClip* clip = EdCheckClip(&an.set, vur1);
    CHECK(clip->count >= 3);
    AnSeekFrame(clip, 1);
    CHECK(Pick(ShId("an.csound", 0), "@sound.islik") && Has("\ncue vur1 1 sound @sound.islik\n") && AnFrameOf(EdCheckClip(&an.set, vur1)) == 1);
    CHECK(Pick(ShId("an.ceffect", 0), "@anim.iz") && Has("\ncue vur1 1 sound @sound.islik effect @anim.iz\n"));
    CHECK(Pick(ShId("an.cplace", 0), "Elinde") && Has("effect @anim.iz at hand\n"));
    CHECK(Press(ShId("an.cturn", 0)) && Has("effect @anim.iz at hand turn\n") && an.set.cues[0].turn);
    CHECK(Press(ShId("an.csound", 1)) && !strcmp(an.want_sound, "") && !strcmp(sh_sound, "@sound.islik")); // dinle
    CHECK(Press(ShId("an.cmore", 0)) && Pick(ShId("an.csound", 4), "@sound.pat"));
    CHECK(an.set.cue_count == 2 && Has("\ncue vur1 1 sound @sound.pat\n") && Has("\ncue vur1 1 sound @sound.islik effect"));
    CHECK(Pick(ShId("an.csound", 4), "(yok)") && an.set.cue_count == 1);
    // Adli klipte sure ve ayak sesi (motor okuyor; ekran eskiden "yok" diyordu).
    CHECK(Press(ShId("an.ftime", 0) + 2) && Has("\ntime vur1 1 ") && clip->ms[1] > 0);
    CHECK(Pick(ShId("an.ffoot", 0), "Sol ayak") && Has("\nevent vur1 1 0\n") && AnFootAt(vur1, 1) == 0);
    // Sahne: efekt elde, karede baslar; onceki karede yok.
    AnSeekFrame(EdCheckClip(&an.set, vur1), 1);
    Frame(&none);
    CHECK(Sahne(0xFF00FF) > 100);
    AnSeekFrame(EdCheckClip(&an.set, vur1), 0);
    Frame(&none);
    CHECK(EdCheckClip(&an.set, vur1)->loop || Sahne(0xFF00FF) == 0);

    // 2) Zaman seridinin menusu: baska kareye ses, efekt; kaldir; vurus karesi.
    an_fx_hidden = false;
    RClick(ShFieldRect(ShId("an.frame", 2)));
    CHECK(AnFrameOf(EdCheckClip(&an.set, vur1)) == 2 && PickItem("Bu karede ses") && PickItem("@sound.pat"));
    CHECK(Has("\ncue vur1 2 sound @sound.pat\n"));
    RClick(ShFieldRect(ShId("an.frame", 2)));
    CHECK(PickItem("Bu karede efekt") && PickItem("@anim.iz") && Has("\ncue vur1 2 sound @sound.pat effect @anim.iz\n"));
    RClick(ShFieldRect(ShId("an.frame", 2)));
    CHECK(PickItem("Ses ve efektini kald") && !Has("\ncue vur1 2 ") && an.set.cue_count == 1);
    RClick(ShFieldRect(ShId("an.frame", 2)));
    CHECK(PickItem("Ayak sesi: sa") && AnFootAt(vur1, 2) == 1);
    RClick(ShFieldRect(ShId("an.frame", 2)));
    CHECK(PickItem("Vuruş karesi yap") && Has(" hit=2 "));
    CHECK(EdUndoAll(false) > 0); // tek adim
    Frame(&none);
    CHECK(!Has(" hit=2 "));

    // 3) Vurus izi ve uzayan silah.
    CHECK(Pick(ShId("an.hsound", 0), "@sound.pat") && Pick(ShId("an.heffect", 0), "@anim.iz") && Press(ShId("an.hturn", 0)));
    CHECK(Has("\nhit sound @sound.pat effect @anim.iz turn\n") && an.set.hit.turn);
    CHECK(EdAnimStretchWrite(anim, &an.set, vur1, &(MagAnimStretch){.part = "@image.halat", .to = -1, .out = 0, .back = 0}));
    Frame(&none);
    Frame(&none);
    CHECK(Has("\nstretch vur1 @image.halat out 0 back 0\n") && an.set.stretch_count == 1);
    CHECK(Press(ShId("an.sfield", 0) + 2) && Has("\nstretch vur1 @image.halat reach 8 out 0 back 0\n")); // boy +8
    CHECK(Press(ShId("an.sfield", 4) + 2) && Has(" reach 8 from 1 out 0")); // ilk kare +1
    CHECK(Press(ShId("an.sfield", 8) + 1) && an.set.stretch[0].to == clip->count - 2); // son kare -1
    {
        MagAnimStretch s = an.set.stretch[0];
        s.reach = 60, s.from = 0, s.to = -1;
        strcpy_s(s.tip, sizeof(s.tip), "@image.uc");
        CHECK(EdAnimStretchWrite(anim, &an.set, vur1, &s));
        AnRefresh();
        AnSeekFrame(EdCheckClip(&an.set, vur1), 2);
        Frame(&none);
        Frame(&none);
        CHECK(Sahne(0xFFFF00) > 40 && Sahne(0x00FFFF) > 4);
        for (int i = 0; i < 1700 * 1000; ++i) ((u32*)target.memory)[i] |= 0xFF000000u;
        CHECK(AseSavePng(L"editor-cues.png", target.memory, 1700, 1000));
    }
    CHECK(ShFieldRect(ShId("an.frame", 1)).w > 0 && shu.overflow == 0);

    // 4) Yeniden iceri alma, kullanimlar, klip adi ve silme.
    CHECK(EdReimportAseprite(anim, NULL));
    AnRefresh();
    CHECK(an.set.cue_count == 1 && an.set.stretch_count == 1 && an.set.hit.effect[0] && an.set.combo_count == 2);
    CHECK(EdScanUses(EdFindAsset("@sound.islik")) == 1 && EdScanUses(EdFindAsset("@anim.iz")) == 2 && EdScanUses(EdFindAsset("@image.halat")) == 1);
    CHECK(EdAnimClipEdit(anim, "vur1", "savur", 0, -1));
    AnRefresh();
    CHECK(Has("\ncue savur 1 ") && Has("\nstretch savur ") && Has("\ncombo savur ") && Has("\nfx savur right ") && Has("\ntime savur 1 ") && !Has(" vur1"));
    CHECK(EdAnimClipEdit(anim, "savur", NULL, 0, -1));
    AnRefresh();
    CHECK(an.set_ok && !an.set.cue_count && !an.set.stretch_count && an.set.combo_count == 1 && !Has("savur"));
    CHECK(EdUndoAll(false) > 0);
    AnRefresh();
    CHECK(an.set.cue_count == 1);

    // 5) Kirilan nesnede efekt animasyonu, olay sayfasinda "Efekt oynat".
    {
        int room = EdFindAsset("@room.start");
        wchar_t path[1024];
        CHECK(room >= 0 && MagEditorAssetPath(ed.project.entries[room].file, path, 1024));
        CHECK(EdWriteText(path, "MAG_LAYOUT 1\nwalls\nroom 1600 900 222B32 200 450\nprop vazo 700 380 40 40 AA8855\nbreak vazo 5 effect @anim.iz keep\n"));
        CHECK(EdReopenProject(NULL) && EdLvRoom(room = EdFindAsset("@room.start")));
        EdBreak b = EdLvBreak("vazo");
        CHECK(b.on && !strcmp(b.effect, "@anim.iz") && b.keep && b.health == 5);
        b.health = 7;
        CHECK(EdLvSetBreak("vazo", &b) && EdLvSave() && EdRead(path, text, sizeof(text)) && strstr(text, "break vazo 7 effect @anim.iz keep"));
        CHECK(EdRulesLoad());
        int rule = EdRuleNew("vazo", "use");
        CHECK(rule >= 0);
        strcpy_s(ed_rules[rule].act[0].kind, 12, "effect");
        strcpy_s(ed_rules[rule].act[0].arg, 64, "@anim.yok");
        CHECK(!EdRuleCommit());
        rule = EdRuleNew("vazo", "use");
        CHECK(rule >= 0);
        strcpy_s(ed_rules[rule].act[0].kind, 12, "effect");
        strcpy_s(ed_rules[rule].act[0].arg, 64, "@anim.iz");
        CHECK(EdRuleCommit());
        wchar_t script[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[EdFindAsset("@script.main")].file, script, 1024) && EdRead(script, text, sizeof(text)));
        CHECK(strstr(text, "EffectOn(Find(\"vazo\"), \"@anim.iz\", 0);"));
        static MagProjectReport report;
        MagCheckProject(&report, stdout);
        CHECK(report.errors == 0);
        CHECK(EdSetSettingKey("player_animation", "@anim.kisi"));
        CHECK(EdPlay(1280, 720) && ed.playing); // kural oyunda efekti baslatir; efekt kirik (gizli) nesnede de yerinde oynar
        for (int i = 0; i < 40; ++i) CHECK(Engine_Step(&(GameInput){0}));
        int vazo = Find("vazo"), before = mag_spot_count;
        CHECK(vazo >= 0 && Damage(vazo, 100) && mag_spot_count == before + 1 && EffectOn(vazo, "@anim.iz", 0) && mag_spot_count == before + 2);
        CHECK(!EffectOn(vazo, "@anim.iz", 500));
        EdStop();
    }
    printf("PASS: %d checks; frame sound/effect rows (listen, place, turn, second record), named clip timing and footstep, timeline menu, "
           "hit mark, stretching weapon, stage drawing, reimport/rename/delete keep records, uses, breakable effect and rule action\n", checks);
    return 0;
}
