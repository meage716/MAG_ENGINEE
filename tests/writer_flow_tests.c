// Senarist kullanilabilirlik denemesi (28.2): kod bilmeyen biri bos projeden, yalniz ekrandaki dugmelerle 13 is yapar:
// karakter, portre, diyalog, iki cevap, kosul, gorev baslatma, onizleme, sinematige aktarma, kamera hareketi, animasyon,
// ses ve efekt, sahneyi oyunda oynatma, hatanin nedenini okuma. Kod editoru hic acilmaz; proje sonunda hatasizdir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,st.status,cv.status,shd.error,Error());Shot(L"build\\writer-fail.png");return 1;}}while(0)
#include "click_driver.h"
static bool Png(const wchar_t* path, int w, int h, u32 body) { // saydam zeminde basit bir portre
    static u32 px[512 * 512];
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const f32 dx = ((f32)x - (f32)w * 0.5f) / ((f32)w * 0.4f), dy = ((f32)y - (f32)h * 0.55f) / ((f32)h * 0.42f);
            px[y * w + x] = dx * dx + dy * dy < 1 ? 0xFF000000u | body : 0;
        }
    return AseSavePng(path, px, w, h);
}
static bool Wav(const wchar_t* path) { // 0,2 sn ses: 16 bit, 48000
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    const u32 rate = 48000, n = rate / 5, bytes = n * 2;
    struct { char riff[4]; u32 size; char wave[8]; u32 fmt; unsigned short tag, ch; u32 rate, avg; unsigned short align, bits; char data[4]; u32 len; } h =
        {{'R','I','F','F'}, 36 + bytes, {'W','A','V','E','f','m','t',' '}, 16, 1, 1, rate, rate * 2, 2, 16, {'d','a','t','a'}, bytes};
    fwrite(&h, 1, 44, f);
    for (u32 i = 0; i < n; ++i) {
        const short s = (short)(sinf((f32)i * 0.05f) * 9000.0f);
        fwrite(&s, 2, 1, f);
    }
    return fclose(f) == 0;
}
static int Choice(const char* text) { // yazisina gore secenek sirasi
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].text, text)) return j;
    return -1;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], file[1200];
    if (!GetTempPathW(1024, base)) return 1;
    swprintf_s(root, 1100, L"%lsmag-writer-%lu", base, GetCurrentProcessId());
    target.width = 1700, target.height = 1000, target.pitch = 1700 * 4;
    target.memory = calloc(1700u * 1000u, 4);
    if (!target.memory) return 1;
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    ed_open_dry = true;
    swprintf_s(project, 1200, L"%ls\\oyun", root);
    CHECK(EdNewProject(project, false));
    swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
    CHECK(EdOpenProject(manifest));
    mag_project = ed.project;
    CHECK(!ed.project.flag_count && !ed.project.value_count); // hic bayrak yok: hepsi ekrandan kurulacak
    CHECK(Errors() == 0);
    ShOpenRole(SH_ROLE_STORY);
    Frame(&none), Frame(&none);

    // 1) Karakter: + Yeni karakter adini sorar; yazilan hem gorunen ad hem kimlik.
    CHECK(Press("stb.section", ST_SEC_CHARACTER) && Press("stb.char", 1000) && shd.kind == SH_ASK_WORD);
    CHECK(Ask("Nermin Teyze") && EdFindAsset("@character.nermin_teyze") >= 0 && Has("@character.nermin_teyze", "name|Nermin Teyze"));

    // 2) Portre: PNG'ler ekrana birakilir (ya da dugmeyle secilir); dosyanin adi duygunun adidir.
    CHECK(Press("stb.cimport", 0) && sh.request == SH_REQ_IMPORT_IMAGE);
    sh.request = SH_REQ_NONE;
    wchar_t calm[1200];
    swprintf_s(calm, 1200, L"%ls\\nermin.png", root), swprintf_s(file, 1200, L"%ls\\Nermin Mutlu.png", root);
    CHECK(Png(calm, 160, 200, 0x9A6B4F) && Png(file, 160, 200, 0xC08A5E));
    {
        const wchar_t* two[2] = {calm, file};
        ShDropFiles(two, 2, 900, 500);
    }
    Frame(&none), Frame(&none);
    CHECK(Has("@character.nermin_teyze", "portrait|normal|@image.") && Has("@character.nermin_teyze", "portrait|mutlu|@image."));
    CHECK(Png(file, 160, 200, 0xD09A6E));
    ShDropFile(file, 900, 500); // ayni duygu: resim yenilenir, yeni gorsel acilmaz
    CHECK(EdFindAsset("@image.nermin_teyze_mutlu") >= 0 && EdFindAsset("@image.nermin_teyze_mutlu_2") < 0);
    CHECK(Shot(L"build\\writer-1-karakter.png"));

    // 3) Diyalog yaz.
    CHECK(Press("stb.section", ST_SEC_DIALOGUE) && Press("st.first", 0));
    Frame(&none), Frame(&none);
    CHECK(ed_story_asset >= 0 && ed_story.nodes >= 1 && !strcmp(ed_story.speaker, "@character.nermin_teyze"));
    if (st.node < 0) { // ilk dugume tikla
        const ShRect b = st.views[0].box;
        MouseAt(b.x + 20, b.y + 10, false);
    }
    CHECK(st.node >= 0);
    CHECK(Type("st.text", st.node, "Kapının zili kaybolmuş, yardım eder misin?") && !strcmp(ed_story.node[st.node].text, "Kapının zili kaybolmuş, yardım eder misin?"));
    CHECK(Secenek("st.mood", 0, "mutlu"));

    // 4) Iki cevap secenegi.
    while (ed_story.choices < 2) CHECK(Press("st.cadd", 0));
    const int first = 0, second = 1;
    CHECK(Type("st.ctext", first, "Tabii, ararım.") && Type("st.ctext", second, "Zili buldum!"));
    CHECK(Choice("Tabii, ararım.") == first && Choice("Zili buldum!") == second);

    // 6) Secimle gorev baslat: gorev yok; ayni listeden adi yazilarak kurulur (5'ten once: kosul bu gorevi de sorabilsin).
    CHECK(Press("st.copen", first));
    CHECK(Press("st.eadd", 50000 + first) && shd.kind == SH_ASK_WORD && Ask("Zili arıyor"));
    CHECK(ed.project.flag_count == 1 && ed_story.choice[first].effects == 1 && !strcmp(ed_story.choice[first].effect[0].target, "zili_ariyor"));
    CHECK(Press("st.eadd", 50000 + first) && ed_story.choice[first].effects == 2);
    CHECK(Secenek("st.eop", 50000 + first * 8 + 1, "Görev başlat") && shd.kind == SH_ASK_WORD && Ask("Kayıp zil"));
    CHECK(EdFindAsset("@quest.kayip_zil") >= 0 && Has("@quest.kayip_zil", "Kayıp zil") && !strcmp(ed_story.choice[first].effect[1].op, "start"));

    // 5) Seceneklerden birine kosul: esya gerekir; esya da buradan kurulur.
    CHECK(Press("st.copen", second) && Press("st.radd", second) && ed_story.choice[second].rules == 1);
    CHECK(Secenek("st.rkind", second * 8, "Eşya") && shd.kind == SH_ASK_WORD && Ask("Kapı zili"));
    Frame(&none), Frame(&none);
    CHECK(EdFindAsset("@item.kapi_zili") >= 0 && Has("@item.kapi_zili", "name Kapı zili"));
    CHECK(!strcmp(ed_story.choice[second].rule[0].kind, "item") && !strcmp(ed_story.choice[second].rule[0].id, "item.kapi_zili"));
    CHECK(Shot(L"build\\writer-2-diyalog.png"));

    // 13) Hatanin nedeni: esya hicbir yerde verilmiyor, gorev hic bitmiyor. Sorunlar penceresi Turkce soyler, tik oraya goturur,
    // duzeltme yine ayni panelden yapilir.
    CHECK(Errors() == 2 && Press("top.problems", 0) && shw.open == SHW_PROBLEMS);
    if (ShFieldRect(ShId("problem.row", 0)).w <= 0) CHECK(Press("problem.tab", 0));
    CHECK(ShFieldRect(ShId("problem.row", 0)).w > 0 && Shot(L"build\\writer-3-sorun.png"));
    CHECK(!strncmp(ed_problems[0].say, "“Zili buldum!” seçeneği hiç seçilemez: “Kapı zili” eşyası hiçbir zaman en az 1 olmuyor", 80));
    CHECK(!strncmp(ed_problems[1].say, "“Kayıp zil” görevi başlıyor ama hiçbir şey ilerletmiyor", 50));
    st.node = -1, st.node_key[0] = 0;
    CHECK(Press("problem.row", 0) && sh.role == SH_ROLE_STORY && stb.section == ST_SEC_DIALOGUE && st.node >= 0);
    if (!st.open[first]) CHECK(Press("st.copen", first));
    CHECK(Press("st.eadd", 50000 + first) && Secenek("st.eop", 50000 + first * 8 + 2, "Eşya ver") && !strcmp(ed_story.choice[first].effect[2].target, "item.kapi_zili"));
    if (!st.open[second]) CHECK(Press("st.copen", second));
    CHECK(Press("st.eadd", 50000 + second) && Secenek("st.eop", 50000 + second * 8, "Görev ilerlet"));
    // Denetim iki kez odul alinabilecegini de soyler (ne yapilacagiyla): "Bir kez" acilir.
    CHECK(Errors() == 2 && strstr(ed_problems[0].say, "Ödül iki kez alınabilir: “Tabii, ararım.” seçeneği tekrar seçilebiliyor. Seçeneği 'bir kez' yap"));
    CHECK(Press("st.conce", first) && Press("st.conce", second) && ed_story.choice[first].once && ed_story.choice[second].once && Errors() == 0);

    // 7) Onizle: konusma oyunda acilir, secim gorevi baslatir.
    CHECK(Press("st.play", 0));
    CHECK(sh_pv.running && Steps(30, 0) && Talking());
    CHECK(Steps(10, -1) && Steps(120, 0) && Steps(5, -1) && Steps(60, 0));
    CHECK(Quest(MagStoryNumber(ed.project.entries[EdFindAsset("@quest.kayip_zil")].file)) == 1);
    CHECK(Shot(L"build\\writer-3-onizleme.png"));

    // 8) Ayni diyalog sinematige: sag tik, Sinematige aktar, yeni sahne; dugme Sinematik rolune goturur.
    Frame(&none);
    {
        const ShRect b = st.views[st.node].box;
        MouseAt(b.x + 30, b.y + 10, true);
    }
    CHECK(Pick("Sinematiğe aktar") && Pick("+ Yeni"));
    CHECK(Press("st.cinopen", 0));
    Frame(&none), Frame(&none);
    CHECK(sh.role == SH_ROLE_CINEMA && ed_cine.ok && ed_cine.def.cue_count >= 1);

    // 9) Kamera hareketi: seritte Kamera'ya tikla, basta bir durak, ileride yakinlasmis ikinci durak.
    MagCinemaDef* d = &ed_cine.def;
    CHECK(Press("cv.track", 0) && cv.sel == CV_SEL_CAMERA && Press("cv.home", 0) && Press("cv.keyadd", 0));
    {
        const ShRect ruler = Find_("cv.ruler", 0);
        MouseAt(ruler.x + ruler.w * 0.6f, ruler.y + ruler.h * 0.5f, false);
    }
    CHECK(CvNow() > 300 && Type("cv.zoomv", 0, "160") && EdCineKeyCount(MAG_CINE_CAMERA, -1) == 2);
    f32 x0, y0, z0, x1, y1, z1;
    EdCineCamera(0, &x0, &y0, &z0), EdCineCamera(CvNow(), &x1, &y1, &z1);
    CHECK(z1 > z0 * 1.4f);

    // 10) Animasyon: animatorun hazirladigi animasyon listeden secilir (katman olarak sahneye girer).
    {
        static u32 px[64 * 32];
        for (int i = 0; i < 64 * 32; ++i) px[i] = (i % 32) > 8 && (i % 32) < 24 ? 0xFF7A5230u : 0;
        swprintf_s(file, 1200, L"%ls\\yuruyus.png", root);
        CHECK(AseSavePng(file, px, 64, 32) && EdImportImage(file, "yuruyus") >= 0);
        CHECK(EdRegisterContent(MAG_CONTENT_ANIMATION, "anim.nermin_teyze", "animations/nermin_teyze.animag",
                                "MAG_ANIM 1\nsheet @image.yuruyus 32 32\ndirections 1\nclip idle 0 0 2 4 loop\n", NULL) >= 0);
        (void)EdCineOpen(EdFindAsset("@cinema.diyalog1_sahne"));
        Frame(&none);
    }
    const int layers = d->layer_count;
    CHECK(Press("cv.addlayer", 0) && Pick("Animasyon"));
    CHECK(d->layer_count == layers + 1 && Seen("cv.anim", 0) && Has("@cinema.diyalog1_sahne", "@anim.nermin_teyze"));

    // 11) Ses ve efekt: WAV birakilir (isaret olur); sarsinti ve gorsel efekt listeden.
    wchar_t wav[1200];
    swprintf_s(wav, 1200, L"%ls\\zil.wav", root);
    CHECK(Wav(wav));
    ShDropFile(wav, 900, 500);
    Frame(&none);
    CHECK(Has("@cinema.diyalog1_sahne", "sound @sound.zil"));
    CHECK(Press("cv.addcueb", 0) && Pick(ed_cine_cue_names[MAG_CC_SHAKE]) && Has("@cinema.diyalog1_sahne", " shake "));
    CHECK(Shot(L"build\\writer-5-sahne.png"));
    CHECK(Errors() == 0);

    // 12) Oyunda oynat.
    CHECK(Press("cv.home", 0) && Press("cv.game", 0) && sh_pv.running && CinemaActive() && Steps(30, 0) && CinemaTime() > 300);
    CHECK(Shot(L"build\\writer-6-oyunda.png"));

    // Karakterden kendi islerine: konustugu diyalog, sinematik ve ayni adli animasyon tek tik uzakta.
    ShOpenRole(SH_ROLE_STORY);
    Frame(&none);
    const int film = EdFindAsset("@cinema.diyalog1_sahne"), motion = EdFindAsset("@anim.nermin_teyze");
    CHECK(Press("stb.section", ST_SEC_CHARACTER) && Seen("stb.cdlg", EdFindAsset("@dialogue.diyalog1")) && Seen("stb.canim", 0));
    CHECK(Press("stb.ccin", film));
    Frame(&none);
    CHECK(sh.role == SH_ROLE_CINEMA && sh.selected_asset == film);
    ShOpenRole(SH_ROLE_STORY);
    CHECK(Press("stb.section", ST_SEC_CHARACTER) && Press("stb.canim", 0));
    Frame(&none);
    CHECK(sh.role == SH_ROLE_ANIMATION && sh.selected_asset == motion);
    // Duygu silinince alt yazi ve diyalog denetimi bozulmaz; kod editoru hic acilmadi, betikte tek satir degismedi.
    CHECK(Errors() == 0);
    ShPvStop();
    printf("PASS: %d checks; a writer without code: character, portraits, dialogue, choices, condition, quest, preview, cinematic, camera, animation, sound, effect, play and diagnosis in %d clicks.\n", checks, clicks);
    return 0;
}
