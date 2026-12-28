// Hikaye oyunu standartlari editorde (Eksikler 18): satirin sesi ve dildeki seslendirmesi (birakilan dosya adindan baglanir),
// sureli secim, seslendirme listesi, ad degisince ceviri ve seslerin birlikte gitmesi, UI rolunde konusma gecmisi penceresi,
// konusma tuslari, otomatik kayit, hazir Ayarlar ekraninin Konusma sayfasi ve seviyede oyuncuyu orten nesne.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,st.status,uiv.status,shd.error,Error());Shot(L"build\\comfort-fail.png");return 1;}}while(0)
#include "click_driver.h"
static bool Wav(const wchar_t* path, u32 frames) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    const u32 rate = 48000, bytes = frames * 2;
    struct { char riff[4]; u32 size; char wave[8]; u32 fmt; unsigned short tag, ch; u32 rate, avg; unsigned short align, bits; char data[4]; u32 len; } h =
        {{'R','I','F','F'}, 36 + bytes, {'W','A','V','E','f','m','t',' '}, 16, 1, 1, rate, rate * 2, 2, 16, {'d','a','t','a'}, bytes};
    fwrite(&h, 1, 44, f);
    for (u32 i = 0; i < frames; ++i) {
        const short s = (short)(sinf((f32)i * 0.05f) * 9000.0f);
        fwrite(&s, 2, 1, f);
    }
    return fclose(f) == 0;
}
static int Sounds(void) {
    int n = 0;
    for (int a = 0; a < ed.project.count; ++a) n += ed.project.entries[a].type == MAG_CONTENT_SOUND;
    return n;
}
static char* Lang(const char* file) { // dil klasorundeki dosya (ilk 64 KB)
    static char text[65536];
    wchar_t path[1024];
    text[0] = 0;
    if (MagEditorAssetPath(file, path, 1024)) (void)EdRead(path, text, sizeof(text));
    return text;
}
static bool Setting(const char* key, const char* value) {
    char now[256] = "";
    const bool have = EdSettingValue(key, now, sizeof(now));
    if (value ? have && !strcmp(now, value) : !have) return true;
    fprintf(stderr, "ayar %s: '%s'\n", key, have ? now : "(yok)");
    return false;
}
static bool Chosen(const char* key) { // konusma gecmisindeki son secim
    for (int i = 1; i <= mag_flow.count; ++i) {
        const MagTalkLine* l = &mag_flow.line[(mag_flow.next - i + MAG_HISTORY * 2) % MAG_HISTORY];
        if (l->kind == MAG_LINE_CHOICE) return !strcmp(mag_narrative_def.choices[l->index].key, key);
    }
    return false;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], root[1100], project[1200], manifest[1300], file[1200], path[1024];
    if (!GetTempPathW(1024, base)) return 1;
    swprintf_s(root, 1100, L"%lsmag-comfort-%lu", base, GetCurrentProcessId());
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
    const int nermin = EdNewContent(MAG_CONTENT_CHARACTER, "nermin");
    CHECK(nermin >= 0 && EdNewDialogue("ev", nermin) >= 0);
    int dialogue = EdFindAsset("@dialogue.ev");
    CHECK(dialogue >= 0 && EdStoryOpen(dialogue) && EdStorySetText(0, "Kapıyı sen mi açtın?"));
    const int say = EdStoryAddNode(ED_NODE_SAY, 600, 60);
    CHECK(say > 0 && EdStorySetText(say, "Peki."));
    char first[48], second[48];
    strcpy_s(first, sizeof(first), ed_story.node[0].key), strcpy_s(second, sizeof(second), ed_story.node[say].key);
    while (ed_story.choices) CHECK(EdStoryDeleteChoice(0));
    const int yes = EdStoryAddChoice(0), no = EdStoryAddChoice(0);
    CHECK(yes >= 0 && no >= 0 && EdStorySetChoiceText(yes, "Evet.") && EdStorySetChoiceText(no, "Hayır."));
    StLink(0, yes, second);
    CHECK(!strcmp(ed_story.choice[yes].next, second) && EdNewLanguage("en") >= 0 && Errors() == 0);

    // 1) Saniye alani: virgul de nokta da olur.
    {
        int t = -1;
        CHECK(EdSecondsRead("4,5", &t) && t == 45 && EdSecondsRead(" 10 ", &t) && t == 100 && EdSecondsRead("", &t) && t == 0 && EdSecondsRead("0", &t) && t == 0);
        CHECK(!EdSecondsRead("0.5", &t) && !EdSecondsRead("601", &t) && !EdSecondsRead("uzun", &t) && !EdSecondsRead("4.5.", &t));
    }

    // 2) Birakilan ses: adi satirin kimligiyse o satira; dil ekiyle o dilin sesine.
    ShOpenRole(SH_ROLE_STORY);
    st.want_asset = dialogue;
    Frame(&none), Frame(&none);
    CHECK(st.asset == dialogue);
    char name[128], own[160], ref[96];
    EdVoiceFile("dialogue.ev", first, name, sizeof(name));
    snprintf(ref, sizeof(ref), "@sound.%s", name), snprintf(own, sizeof(own), "voice|%s|%s", first, ref);
    wchar_t takes[2][1200];
    swprintf_s(takes[0], 1200, L"%ls\\%hs.wav", root, name), swprintf_s(takes[1], 1200, L"%ls\\%hs_en.wav", root, name);
    CHECK(Wav(takes[0], 9600) && Wav(takes[1], 9600));
    {
        const wchar_t* two[2] = {takes[0], takes[1]};
        ShDropFiles(two, 2, 900, 500);
    }
    Frame(&none), Frame(&none);
    CHECK(Sounds() == 2 && Has("@dialogue.ev", own) && !strcmp(ed_story.node[0].voice, ref) && st.asset == dialogue);
    char row[256];
    snprintf(row, sizeof(row), "dialogue.ev/%s/voice\t@sound.%s_en", first, name);
    CHECK(strstr(Lang("lang/en.tsv"), row) && Errors() == 0);
    // Ayni adla yeni kayit: ayni ses yenilenir, yeni varlik olmaz.
    CHECK(Wav(takes[0], 24000));
    ShDropFile(takes[0], 900, 500);
    Frame(&none);
    CHECK(Sounds() == 2);
    {
        const EdSoundShape* shape = EdSoundPeaks(EdFindAsset(ref), 32);
        CHECK(shape && shape->seconds > 0.4f);
    }
    // Baska adla birakilan: secili karta baglanir; kart secili degilse yalniz projeye girer.
    swprintf_s(file, 1200, L"%ls\\Son Kayıt.wav", root);
    CHECK(Wav(file, 4800));
    StSelect(EdDlgNodeAt(&ed_story, second));
    ShDropFile(file, 900, 500);
    Frame(&none);
    CHECK(Sounds() == 3 && ed_story.node[EdDlgNodeAt(&ed_story, second)].voice[0] == '@');
    StSelect(-1);
    ShDropFile(file, 900, 500);
    Frame(&none);
    CHECK(Sounds() == 4 && strstr(st.status, "projeye eklendi"));
    swprintf_s(file, 1200, L"%ls\\not.txt", root);
    CHECK(!StDropFile(file));

    // 3) Panel: sesi dinle, dildeki sesi kaldir ve yeniden sec; sure ve sure dolunca.
    StSelect(0);
    CHECK(Press("st.voiceplay", 0) && sh.request == SH_REQ_PLAY_SOUND && !strcmp(sh_sound, ref));
    sh.request = SH_REQ_NONE;
    CHECK(Press("st.more", 0) && st.more);
    CHECK(Secenek("st.voice", 1, "(yok)") && !strstr(Lang("lang/en.tsv"), "/voice\t@"));
    char en[96];
    snprintf(en, sizeof(en), "@sound.%s_en", name);
    CHECK(Secenek("st.voice", 1, en) && strstr(Lang("lang/en.tsv"), row));
    CHECK(Type("st.time", 0, "4,5"));
    snprintf(row, sizeof(row), "time|%s|4.5|\n", first);
    CHECK(Has("@dialogue.ev", row) && ed_story.node[0].tenths == 45);
    CHECK(Type("st.time", 0, "0,2") && ed_story.node[0].tenths == 45 && strstr(st.status, "Süre 1")); // gecersiz: yazilmaz, soyler
    CHECK(Secenek("st.late", 0, "Hayır."));
    snprintf(row, sizeof(row), "time|%s|4.5|%s\n", first, ed_story.choice[no].key);
    CHECK(Has("@dialogue.ev", row) && Errors() == 0);
    st.fit_asset = -1;
    Frame(&none), Frame(&none);
    CHECK(Shot(L"build\\comfort-writer.png"));

    // 4) Oyunda: ses calar, sure dolunca secilen secenek secilir.
    CHECK(Press("st.play", 0) && sh_pv.running && Steps(12, 0) && TalkActive());
    CHECK(MagFlowVoicePlaying() && mag_narrative_def.nodes[mag_narrative.node].time_ms == 4500);
    CHECK(Steps(600, 0) && !TalkActive() && Chosen(ed_story.choice[no].key));

    // 5) Kopyalanan kartin suresi kendi secenegine bakar; silinen secenek sureyi bozmaz.
    {
        const int list[1] = {0};
        int count = 0;
        const int copy = EdStoryDuplicate(list, 1, &count);
        CHECK(copy > 0 && count == 1 && ed_story.node[copy].late[0] && strcmp(ed_story.node[copy].late, ed_story.node[0].late));
        const int late = EdDlgChoiceAt(&ed_story, ed_story.node[copy].late);
        CHECK(late >= 0 && !strcmp(ed_story.choice[late].node, ed_story.node[copy].key) && EdStoryDeleteChoice(late));
        CHECK(ed_story.node[copy].tenths == 45 && !ed_story.node[copy].late[0]);
        CHECK(EdStoryDelete(&copy, 1));
    }

    // 6) Sag tik menusu: sure ve ses.
    StClearMarks(), StSelect(EdDlgNodeAt(&ed_story, second));
    stc.node = st.node;
    CHECK(StcLabel(SC_TIME)[0] == '!' && StcLabel(SC_LISTEN)[0] != '!'); // secenegi yok: soluk
    stc.node = 0, StSelect(0);
    StContextDo(SC_TIME);
    Frame(&none);
    CHECK(Pick("8 saniye") && ed_story.node[0].tenths == 80);
    StContextDo(SC_VOICE);
    Frame(&none);
    CHECK(sh.request == SH_REQ_IMPORT_SOUND);
    sh.request = SH_REQ_NONE;

    // 7) Seslendirme listesi: dosya adi, konusan, metin.
    CHECK(Press("stb.section", ST_SEC_LANG) && Press("stb.voices", 0));
    snprintf(row, sizeof(row), "%s.ogg\tNermin\tKapıyı sen mi açtın?\t%s", name, ref);
    if (!strstr(Lang("lang/seslendirme_listesi.tsv"), row)) fprintf(stderr, "%s\n", Lang("lang/seslendirme_listesi.tsv"));
    CHECK(strstr(Lang("lang/seslendirme_listesi.tsv"), name) && strstr(Lang("lang/seslendirme_listesi.tsv"), "Kapıyı sen mi açtın?"));
    char codes[8][16];
    CHECK(EdLanguages(codes, 8) == 1); // liste dil sayilmaz

    // 8) Ad degisince ceviri, seslendirme ve satirin sesi birlikte gider.
    snprintf(row, sizeof(row), "dialogue.ev/%s", first);
    CHECK(EdSetTranslation("en", row, "Did you open the door?"));
    dialogue = EdFindAsset("@dialogue.ev");
    CHECK(EdRenameAsset(dialogue, "mutfak"));
    snprintf(row, sizeof(row), "dialogue.mutfak/%s\tDid you open the door?", first);
    CHECK(strstr(Lang("lang/en.tsv"), row) && !strstr(Lang("lang/en.tsv"), "dialogue.ev/"));
    const int sound = EdFindAsset(en);
    CHECK(sound >= 0 && EdScanUses(sound) && ed_use_blocking == 1); // baska dilde kullaniliyor: silinmez
    CHECK(!EdDeleteAsset(sound) && EdFindAsset(en) >= 0);
    CHECK(EdRenameAsset(sound, "kapi_ingilizce"));
    snprintf(row, sizeof(row), "dialogue.mutfak/%s/voice\t@sound.kapi_ingilizce", first);
    CHECK(strstr(Lang("lang/en.tsv"), row) && EdRenameAsset(EdFindAsset(ref), "kapi") && Has("@dialogue.mutfak", "|@sound.kapi\n") && Errors() == 0);
    // Projede olmayan ses: denetim soyler.
    snprintf(row, sizeof(row), "dialogue.mutfak/%s/voice", first);
    CHECK(EdSetTranslation("en", row, "@sound.yok") && Errors() == 1 && EdSetTranslation("en", row, "@sound.kapi_ingilizce") && Errors() == 0);

    // 9) UI rolu: konusma gecmisi penceresi, ornegi ve yazisi; konusma tuslari ve otomatik kayit.
    ShOpenRole(SH_ROLE_UI);
    Frame(&none), Frame(&none);
    int e = 0;
    while (e < UI_ENGINE && ui_engine[e].window != MAG_WIN_HISTORY) ++e;
    CHECK(e < UI_ENGINE && Press("ui.engine", e) && ui_wdrawn.id == MAG_WIN_HISTORY && shu.overflow == 0);
    CHECK(Shot(L"build\\comfort-history.png"));
    CHECK(Press("ui.game", 0) && uiv.game);
    CHECK(Secenek("ug.talkkey", 0, "H") && Setting("history_key", "h") && Secenek("ug.talkkey", 0, "TAB") && Setting("history_key", NULL));
    CHECK(Secenek("ug.talkkey", 1, "G") && Setting("auto_key", "g") && Secenek("ug.talkkey", 2, "(yok)") && Setting("skip_key", "none"));
    CHECK(Secenek("ug.autosave", 0, "Odaya girince ve") && Setting("autosave", "both") && shu.overflow == 0);
    // Hazir Ayarlar ekraninin ucuncu sayfasi.
    CHECK(EdReadyScreenAdd("settings", NULL) >= 0 && Errors() == 0);
    CHECK(Has("@ui.settings", "bind=OPTION.timer") && Has("@ui.settings", "page:3"));

    // 10) Seviye: oyuncunun onundeki nesne.
    ShOpenRole(SH_ROLE_LEVEL);
    Frame(&none), Frame(&none);
    lo.sel_kind = LO_SEL_ROOM;
    CHECK(Type("li.see", 0, "40") && Setting("see_through", "40") && Type("li.see", 0, "0") && Setting("see_through", NULL));
    CHECK(MagEditorAssetPath("lang/en.tsv", path, 1024) && Errors() == 0);
    printf("PASS: %d checks; line voices by file name and per language, timed choices, voice list, renames carry translations, history window, talk keys, autosave, settings page, see-through.\n", checks);
    return 0;
}
