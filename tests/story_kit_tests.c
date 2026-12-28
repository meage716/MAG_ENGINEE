// Eksikler 7: hikaye anlatimi. Oynayis sayaclari (olum, yukleme, kayit, gecilen yazi), butun kayitlarda ortak hafiza (forever),
// akilli cevaplar (alt), en ozel dal (pick best), kosullu karakter adi, karakterin konusma tarzi (kutu, yanki, titreme, ses,
// muzik), metin isaretleri ({key} {value} {count} {item}), tus istemi, inceleme kutusu, yakindan bakma, defter, resimli belge
// sayfasi, konusma penceresinin olculeri, ekran sozcukleri; tam ve tasinabilir kayit, geri sarma.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagSaveError(),MagNarrativeError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static wchar_t folder[1100], manifest[1200];
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) {
        MagServiceSave(&buffer);
        Sleep(1);
    }
    return !SaveBusy() && !MagSaveError()[0];
}
static bool Steps(int n, char key) {
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        in.focused = true;
        if (!i) {
            if (key == 'e') in.e.pressed = in.e.is_down = true;
            if (key == 'p') in.p.pressed = in.p.is_down = true;
            if (key == 's') in.space.pressed = in.space.is_down = true;
            if (key == 'v') in.down.pressed = in.down.is_down = true;
            if (key == 'f') in.f.pressed = in.f.is_down = true;
        }
        if (!Engine_Step(&in)) return false;
    }
    return true;
}
static bool Finish(void) { // yaziyi sonuna kadar bekle
    for (int i = 0; i < 2000 && !MagPresentDone(); ++i)
        if (!Steps(1, 0)) return false;
    return MagPresentDone();
}
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static bool WriteAsset(const char* ref, const char* text) {
    int a = EdFindAsset(ref);
    bool ok = a >= 0 && WriteFile_(ed.project.entries[a].file, text);
    MagDataSession(false); // okuma onbellegi tazelensin
    return ok;
}
static const char* Line_(void) {
    return TalkActive() ? MnNodeText(mag_narrative.node) : "";
}
static i64 Value_(const char* name) {
    return MagValue(MagGameValueId(name) - MAG_STATE_LIMIT);
}
static bool SetValue_(const char* name, i64 v) {
    return MagSetValue(MagGameValueId(name) - MAG_STATE_LIMIT, v);
}
static void MagRunEvent_(const char* name) { // betikteki olay
    MagKitFire(name);
    (void)Steps(1, 0);
}
static bool Again(void) { // konusmayi bastan
    if (TalkActive() && !TalkCancel()) return false;
    return Talk(MnJumpTarget(&mag_narrative_def, "@dialogue.duvar"));
}
static bool Shot(const wchar_t* file) {
    Engine_Draw(&buffer);
    return AseSavePng(file, pixels, 1280, 720);
}
static int DiffRows(const u32* a, const u32* b, int* first, int* last) { // iki karenin ayristigi satirlar
    int n = 0;
    *first = -1, *last = -1;
    for (int y = 0; y < 720; ++y)
        if (memcmp(a + y * 1280, b + y * 1280, 1280 * 4)) {
            if (*first < 0) *first = y;
            *last = y;
            ++n;
        }
    return n;
}
static int SoundVoices(int flag) {
    int n = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) n += mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & flag);
    return n;
}
static void WaveFile(const wchar_t* path, int frames) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return;
    u32 bytes = (u32)frames * 2, riff = 36 + bytes, sixteen = 16, rate = 48000, second = 96000;
    unsigned short pcm = 1, mono = 1, align = 2, bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&sixteen, 4, 1, f);
    fwrite(&pcm, 2, 1, f), fwrite(&mono, 2, 1, f), fwrite(&rate, 4, 1, f), fwrite(&second, 4, 1, f);
    fwrite(&align, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < frames; ++i) {
        short s = (short)((i / 40 % 2) * 4000 - 2000);
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-story-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("biliyor", true) && EdAddGameName("anahtar", true) && EdAddGameName("dost", true) && EdAddGameName("bitti", true) &&
          EdAddGameName("sayi", false) && EdAddGameName("oyun", false));
    static u32 px[64 * 48];
    for (int i = 0; i < 64 * 48; ++i) px[i] = 0xFF000000u | (u32)(i % 64 * 3) << 16 | 0x4060;
    swprintf_s(path, 1300, L"%ls\\resim.png", folder);
    CHECK(AseSavePng(path, px, 64, 48) && EdImportImage(path, "foto") >= 0);
    for (int i = 0; i < 64 * 48; ++i) px[i] = i / 64 < 4 || i / 64 > 43 || i % 64 < 4 || i % 64 > 59 ? 0xFFAA2222 : 0xFF221111;
    CHECK(AseSavePng(path, px, 64, 48) && EdImportImage(path, "kutu") >= 0);
    swprintf_s(path, 1300, L"%ls\\tik.wav", folder);
    WaveFile(path, 9600);
    CHECK(EdImportSound(path, "tik") >= 0);
    WaveFile(path, 48000);
    CHECK(EdImportSound(path, "tema") >= 0 && EdImportSound(path, "muzik") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.yabanci", "characters/yabanci.mag",
                            "MAG_CHARACTER 1\nname|Yabancı\nname_if|Bay Hollis|flag|biliyor|eq|1\nlook|box|@image.kutu\nlook|echo|AA3344\n"
                            "look|text|EEDDCC\nlook|edge|882222\nlook|shake|3\nlook|speed|50\nlook|hush|80\nlook|pale|40\n"
                            "look|voice|@sound.tik\nlook|theme|@sound.tema\nlook|pitch|70\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.mektup", "items/mektup.mag",
                            "MAG_ITEM 1\nname Mektup\ngroup quest\npage Sevgili {value oyun}. okur, {key use} ile çevir.\n"
                            "page_image @image.foto\npage_image @image.foto\npage Son.\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.duvar", "dialogue/duvar.mag",
                            "MAG_DIALOGUE 1\nid|0\nspeaker|@character.yabanci\nentry|ilk\n"
                            "node|ilk|son|Duvar konuşmuyor.\n"
                            "alt|ilk|oldu|repeat|all|{count deaths} kez öldün. Saydım.\ncondition|oldu|count|deaths|ge|3\n"
                            "alt|ilk|dost1|once|all|Anahtarı buldun, dostum.\ncondition|dost1|flag|anahtar|eq|1\ncondition|dost1|flag|dost|eq|1\n"
                            "effect|dost1|add|sayi|10\n"
                            "alt|ilk|bir|once|all|İlk kez geldin.\nalt|ilk|iki|once|all|Yine mi?\neffect|iki|add|sayi|1\n"
                            "node|son|end|Git.\npicture|son|@image.foto\n"
                            "choice|son|a|Peki.|end|repeat|show|all|required\nchoice|son|b|{key use} bas|end|repeat|show|all|required\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.dal", "dialogue/dal.mag",
                            "MAG_DIALOGUE 1\nid|1\nspeaker|@character.yabanci\nentry|yol\nnode|yol|hic|\npick|yol|best\n"
                            "choice|yol|genel||g|repeat|hide|all|required\ncondition|genel|flag|anahtar|eq|1\n"
                            "choice|yol|ozel||o|repeat|hide|all|required\ncondition|ozel|flag|anahtar|eq|1\ncondition|ozel|flag|dost|eq|1\n"
                            "node|hic|end|Hiçbiri.\nnode|g|end|Genel.\nnode|o|end|Özel.\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.defter", "dialogue/defter.mag",
                            "MAG_DIALOGUE 1\nid|2\nspeaker|@character.yabanci\nentry|not\nnode|not|end|Yazacak bir şey yok.\n"
                            "alt|not|n1|once|all|Kapı bu sabah açıktı.\nalt|not|n2|once|all|{count saves}. not. Yağmur dinmedi.\n",
                            NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_UI, "ui.defter", "ui/defter.mag",
                            "MAG_SCREEN 1\nmodal true\nlist liste 0 -120 600 200 source=notes rows=6\n"
                            "text metin 0 120 600 200 text=\"{NOTE.text}\" wrap=true align=center\n"
                            "text say 0 300 600 30 text=\"{COUNT.deaths} / {LINE.dialogue.duvar} / {key attack}\"\n",
                            NULL) >= 0);
    CHECK(EdSetSettingKey("journal", "@dialogue.defter") && EdSetSettingKey("tip_time", "1000") && EdSetSettingKey("text_speed", "40"));
    CHECK(WriteAsset("@room.start", "MAG_LAYOUT 1\nroom 1600 900 222B32 400 400\nmusic @sound.muzik\nprop duvar 700 300 60 60 AA8855\n"));
    CHECK(WriteAsset("@script.main", "void Start() { }\nvoid Game() { PlayerControl(); }\n"
                                     "event Ver() { Set(GAME, ANAHTAR, 1); Set(GAME, DOST, 1); }\n"
                                     "event Bak() { Inspect(\"Tozlu bir ayna.\"); }\n"
                                     "event Yakin() { LookAt(\"@image.foto\", \"Arkasında bir tarih var.\"); }\n"
                                     "event Ogret() { Tip(\"{key dodge} ile atıl.\"); if (PlayCount(COUNT_DEATHS) > 2) { TipAlways(\"{key move} ile yürü\", 4000); } }\n"
                                     "event Deftere() { JournalAdd(); Set(GAME, SAYI, JournalCount()); }\n"));
    { // ortak hafiza: 'forever'
        static char text[65536];
        FILE* f = NULL;
        CHECK(_wfopen_s(&f, manifest, L"rb") == 0 && f);
        text[fread(text, 1, sizeof(text) - 1, f)] = 0;
        fclose(f);
        char* a = strstr(text, "flag bitti");
        CHECK(a != NULL);
        memmove(a + 18, a + 10, strlen(a + 10) + 1), memcpy(a + 10, " forever", 8);
        a = strstr(text, "value oyun");
        CHECK(a != NULL);
        memmove(a + 18, a + 10, strlen(a + 10) + 1), memcpy(a + 10, " forever", 8);
        CHECK(WriteFile_("project.mag", text));
    }
    CHECK(EdOpenProject(manifest));
    int forever = 0;
    for (int i = 0; i < ed.project.flag_count; ++i) forever += ed.project.flag_forever[i];
    for (int i = 0; i < ed.project.value_count; ++i) forever += ed.project.value_forever[i];
    CHECK(forever == 2);
    static MagProjectReport report;
    CHECK(MagCheckProject(&report, stderr) && report.errors == 0);
    CHECK(EdOpenRoom(EdFindAsset("@room.start")) && EdPlay(1280, 720) && !Error()[0] && Steps(2, 0) && mag_narrative.enabled && MagTrack(AUDIO_MUSIC));

    // 1) Akilli cevaplar: her biri bir kez, sonra kosulsuz olan; en cok kosullu olan once.
    CHECK(Again() && !strcmp(Line_(), "İlk kez geldin."));
    CHECK(!strcmp(MnCharacterName(MnSpeaker()), "Yabancı"));
    CHECK(Again() && !strcmp(Line_(), "Yine mi?") && Value_("sayi") == 1);
    CHECK(Again() && !strcmp(Line_(), "Duvar konuşmuyor.") && Value_("sayi") == 1);
    CHECK(MagSetFlag(MagGameValueId("anahtar"), true) && Again() && !strcmp(Line_(), "Duvar konuşmuyor."));
    CHECK(MagSetFlag(MagGameValueId("dost"), true));
    CHECK(!strcmp(DialogueLine("@dialogue.duvar"), "Anahtarı buldun, dostum.") && Value_("sayi") == 1); // bakmak degistirmez
    CHECK(!strcmp(DialogueLine("@dialogue.duvar"), "Anahtarı buldun, dostum."));
    CHECK(Again() && !strcmp(Line_(), "Anahtarı buldun, dostum.") && Value_("sayi") == 11);
    CHECK(MagSetFlag(MagGameValueId("biliyor"), true) && !strcmp(MnCharacterName(MnSpeaker()), "Bay Hollis"));
    // Cevaptan sonra dugumun yolu surer; cevaplar secenek listesine girmez.
    CHECK(ChoiceCount() == 0 && Finish() && Steps(1, 'e') && !strcmp(TalkNode(), "son") && ChoiceCount() == 2 && !strcmp(ChoiceAt(0), "a"));
    CHECK(!strcmp(MnChoiceText(MnCurrentChoice("b")), "{cap}E{/cap} bas"));
    CHECK(Finish() && Shot(L"konusma.png") && Steps(1, 'v') && Steps(1, 'e') && !TalkActive());
    CHECK(MagTaleLine(MagTaleDialogue("@dialogue.yok"), NULL, NULL)[0] == 0);
    // En ozel dal (metinsiz dugum).
    CHECK(Talk(MnJumpTarget(&mag_narrative_def, "@dialogue.dal")) && !strcmp(Line_(), "Özel.") && TalkCancel());
    CHECK(MagSetFlag(MagGameValueId("dost"), false) && Talk(MnJumpTarget(&mag_narrative_def, "@dialogue.dal")) && !strcmp(Line_(), "Genel.") && TalkCancel());
    CHECK(MagSetFlag(MagGameValueId("anahtar"), false) && !strcmp(DialogueLine("@dialogue.dal"), "Hiçbiri."));

    // 2) Sayaclar: olum; kayit yuklenince geri gitmez.
    CHECK(PlayCount(COUNT_DEATHS) == 0 && PlayCount(99) == 0);
    CHECK(SaveGame("hikaye") && Pump() && PlayCount(COUNT_SAVES) == 1 && JournalCount() == 1 && !strcmp(JournalNote(0), "Kapı bu sabah açıktı."));
    for (int i = 0; i < 3; ++i) {
        CHECK(MagPlayerHealth(100) && (i ? MagHurt(200) : Set(PLAYER, HEALTH, 0)) && !mag_health); // vurusla ya da betikle
        CHECK(Steps(1, 0));
    }
    CHECK(PlayCount(COUNT_DEATHS) == 3);
    CHECK(LoadGame("hikaye") && Pump() && Steps(1, 0) && PlayCount(COUNT_DEATHS) == 3 && PlayCount(COUNT_LOADS) == 1 && PlayCount(COUNT_SAVES) == 1);
    CHECK(Again() && !strcmp(Line_(), "3 kez öldün. Saydım.") && MagNarrativeValidate(&mag_narrative));
    i64 skips = PlayCount(COUNT_SKIPS);
    CHECK(!MagPresentDone() && Steps(1, 'e') && MagPresentDone() && PlayCount(COUNT_SKIPS) == skips + 1);
    CHECK(TalkCancel());

    // 3) Konusma tarzi: yavas yazi, harf sesi, tema, kisilan muzik, karartma, yanki.
    CHECK(Steps(90, 0) && Again() && SoundVoices(MAG_VOICE_THEME) == 0);
    CHECK(Steps(60, 0) && SoundVoices(MAG_VOICE_THEME) == 1 && mag_tale.hush > 0.75f && mag_tale.pale > 0.35f && mag_tale.voice_shown > 0);
    int ticks = 0, music = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* v = &mag_audio.voices[i];
        ticks += v->file[0] && v->bus == AUDIO_UI && v->pitch >= 60 && v->pitch <= 80;
        if (v->file[0] && MagIsTrack(v, AUDIO_MUSIC)) music += MagAudioDuck(v) < 0.3f ? 1 : 100;
    }
    CHECK(ticks >= 1 && music == 1); // odanin muzigi durmaz, kisilir
    CHECK(MagFrameLookValues().vignette > 0.3f);
    {
        const MnCharacter* who = MnSpeaker();
        static MnLayout slow, normal;
        CHECK(MnLayoutText("Merhaba dünya", who, 0, 60, &slow) && MnLayoutText("Merhaba dünya", NULL, 0, 60, &normal) &&
              slow.glyph[slow.count - 1].time > normal.glyph[normal.count - 1].time * 3 / 2);
    }
    CHECK(Finish() && Shot(L"tarz.png"));
    CHECK(TalkCancel() && Steps(90, 0) && SoundVoices(MAG_VOICE_THEME) == 0 && mag_tale.hush == 0 && mag_tale.pale == 0);

    // 4) Tus istemi: bir kez; sure ya da yazdigi tus kapatir; konusurken bekler.
    CHECK(!Tip("") && !Tip("{key yokboyle}") && Tip("{key dodge} ile atıl.") && !Tip("{key dodge} ile atıl."));
    CHECK(!strcmp(MagExpandPlain(mag_tale.tip), "[BOŞLUK] ile atıl.") && Shot(L"istem.png"));
    CHECK(Steps(30, 0) && mag_tale.tip[0] && Steps(1, 's') && !mag_tale.tip[0]);
    CHECK(TipAlways("{key attack} vur", 500) && Again() && Steps(60, 0) && mag_tale.tip[0] && TalkCancel() && Steps(31, 0) && !mag_tale.tip[0]);
    CHECK(TipAlways("{key move} ile yürü", 0) && !strcmp(MagExpandPlain(mag_tale.tip), "[W] [A] [S] [D] ile yürü") && mag_tale.tip_us == 1000000);
    CHECK(!TipAlways("x", 100) && !TipAlways("x", 90000) && Steps(61, 0) && !mag_tale.tip[0]);
    CHECK(Bind(INPUT_DODGE, KEY_Q) && !strcmp(MagExpandPlain("{key dodge}"), "[Q]"));
    MagRunEvent_("Ogret");
    CHECK(mag_tale.tip[0] && strstr(mag_tale.tip, "yürü")); // betikten: Tip gorulmustu, TipAlways olum sayisiyla

    // 5) Inceleme kutusu ve yakindan bakma.
    MagRunEvent_("Bak");
    CHECK(mag_dialog[0] && mag_present.say_speaker == MAG_SPEAKER_NOTE && MagSayWindow() == MAG_WIN_NOTE && Finish() && Shot(L"inceleme.png"));
    CHECK(Steps(1, 'e') && !mag_dialog[0]);
    static u32 before[1280 * 720];
    Engine_Draw(&buffer);
    memcpy(before, pixels, sizeof(before));
    MagRunEvent_("Yakin");
    CHECK(mag_tale.look[0] && Finish() && Shot(L"yakindan.png"));
    int first, last;
    CHECK(DiffRows(before, pixels, &first, &last) > 600);
    CHECK(Steps(1, 'e') && !mag_dialog[0] && !mag_tale.look[0] && !LookAt("@image.yok", "x") && !LookAt("foto", "x"));
    CHECK(LookAt("@image.foto", NULL) && Steps(2, 0) && Steps(1, 'e') && Steps(1, 'e') && !mag_dialog[0]);
    CHECK(Say("Uzun metin kutusu 256 baytta kesilmez: aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa son") && strlen(mag_dialog) > 256);
    for (int i = 0; i < 8 && mag_dialog[0]; ++i) CHECK(Steps(1, 'e'));
    CHECK(!mag_dialog[0]);

    // 6) Defter: kaydederken yazildi; ikinci not baska; ayni satir iki kez girmez; ekranda liste ve metin.
    MagRunEvent_("Deftere");
    CHECK(Value_("sayi") == 2 && !strcmp(JournalNote(0), "1. not. Yağmur dinmedi.") && !strcmp(JournalNote(1), "Kapı bu sabah açıktı.") && !JournalNote(2)[0]);
    CHECK(JournalAdd() && JournalCount() == 3 && JournalAdd() && JournalCount() == 3 && !strcmp(JournalNote(0), "Yazacak bir şey yok."));
    CHECK(Screen("@ui.defter") && Steps(2, 0));
    {
        char word[2100];
        CHECK(MagScreenWord("NOTE.text", word, sizeof(word)) && !strcmp(word, "Yazacak bir şey yok."));
        mag_screen.note = 1;
        CHECK(MagScreenWord("NOTE.text", word, sizeof(word)) && !strcmp(word, "1. not. Yağmur dinmedi."));
        CHECK(MagScreenWord("COUNT.deaths", word, sizeof(word)) && !strcmp(word, "3") && !MagScreenWord("COUNT.yok", word, sizeof(word)));
        CHECK(MagScreenWord("LINE.dialogue.duvar", word, sizeof(word)) && !strcmp(word, "3 kez öldün. Saydım."));
        CHECK(MagScreenWord("JOURNAL", word, sizeof(word)) && !strcmp(word, "Yazacak bir şey yok."));
    }
    CHECK(Shot(L"defter.png") && ScreenClose("") && Steps(1, 0));
    {
        static char rows[16][MAG_WRAP_ROW];
        CHECK(MagWrapText(0, "bir iki uc", 40, rows, 16) == 3 && !strcmp(rows[1], "iki"));
        CHECK(MagWrapText(0, "a\\n\\nb", 400, rows, 16) == 3 && !rows[1][0] && MagWrapText(0, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", 60, rows, 16) >= 4);
        CHECK(MagWrapText(0, "", 60, rows, 16) == 0 && MagWrapText(0, "ğğğğğğğğğğğğ", 60, rows, 16) >= 2 && MagWrapText(0, "x y z", 5, rows, 2) == 2);
    }

    // 7) Resimli belge.
    const int letter = MagContentOrdinal("item.mektup", MAG_CONTENT_ITEM);
    CHECK(mag_item_extra[letter].pages == 3 && mag_item_extra[letter].picture[0][0] && mag_item_extra[letter].picture[1][0] &&
          !mag_item_extra[letter].page[1][0] && !mag_item_extra[letter].picture[2][0]);
    CHECK(SetValue_("oyun", 4) && !strcmp(MagKitPage(letter, 0), "Sevgili 4. okur, [E] ile çevir."));
    CHECK(ReadDocument(letter) && Steps(1, 0) && Shot(L"belge.png") && Steps(1, 'e') && Shot(L"belge2.png") && Steps(1, 'e') && Steps(1, 'e') && !MagKitReading());

    // 8) Pencere olculeri: varsayilan yer degismedi; w/h verilince yazi kutuya sigar; alcak kutuda secenekler ustte.
    {
        MagTalkBox b;
        CHECK(MagTalkPlace(MAG_WIN_TALK, NULL, 0, &b) && b.left == 8 && b.top == 478 && b.bw == 1264 && b.x == 24 && b.y == 512 && b.width == 720 &&
              b.lines == 64 / MagFontLine(0) && !b.above && !b.plate);
        CHECK(MagTalkPlace(MAG_WIN_SAY, NULL, 0, &b) && b.left == 20 && b.top == 570 && b.bh == 130 && b.x == 40 && b.y == 586 && b.width == 1200 &&
              b.lines == 88 / MagFontLine(0));
        MagWindowLook look;
        CHECK(MagWindowParse("x=120 y=400 w=720 h=120 pad=14 off=keys choices=above", &look) && look.pad == 14 && look.choices == 2 && (look.off & MAG_OFF_KEYS));
        CHECK(!MagWindowParse("pad=0", &look) && !MagWindowParse("choices=left", &look) && !MagWindowParse("font=x", &look));
        CHECK(MagWindowParse("x=120 y=400 w=720 h=120 pad=14 off=keys", &mag_windows[MAG_WIN_TALK]));
        CHECK(MagTalkPlace(MAG_WIN_TALK, NULL, 0, &b) && b.left == 120 && b.top == 400 && b.width == 692 && b.above && b.lines >= 3 && b.lines <= 8 &&
              b.y + (f32)(b.lines * MagFontLine(0)) <= 520);
        CHECK(MagSetFlag(MagGameValueId("biliyor"), false) && Again() && Finish() && Steps(1, 'e') && Finish() && Shot(L"kutu.png") && TalkCancel());
        memset(&mag_windows[MAG_WIN_TALK], 0, sizeof(mag_windows[MAG_WIN_TALK]));
        CHECK(!MagWindowParse("w=20", &mag_windows[MAG_WIN_TALK]) || (MagTalkPlace(MAG_WIN_TALK, NULL, 0, &b) && b.width >= 144 && b.lines >= 1));
        memset(&mag_windows[MAG_WIN_TALK], 0, sizeof(mag_windows[MAG_WIN_TALK]));
    }
    // P: ayar kapatir; surumde F calismaz ve tus yazisinda gorunmez.
    CHECK(strstr(MnKeysText(MSG_TALK_FINISH), "P:") != NULL && strstr(MnKeysText(MSG_CHOICE_NONE), "F:") != NULL);
    mag_talk_cancel = false;
    CHECK(Again() && Steps(1, 'p') && TalkActive() && !strstr(MnKeysText(MSG_TALK_FINISH), "P:"));
    mag_talk_cancel = true;
    CHECK(Steps(1, 'p') && !TalkActive());
    MagTimeControls(false);
    CHECK(!strstr(MnKeysText(MSG_CHOICE_NONE), "F:") && strstr(MnKeysText(MSG_CHOICE_NONE), "P:"));
    MagTimeControls(true);

    // 9) Tam kayit: hepsi geri gelir; konusmanin ortasinda da.
    CHECK(Again() && Steps(5, 0) && TipAlways("{key use} bas", 3000) && SaveGame("orta") && Pump());
    const MagTaleState kept = mag_tale;
    const int kept_alt = mag_narrative.alt;
    CHECK(kept_alt > 0 && TalkCancel() && Steps(30, 0) && LoadGame("orta") && Pump());
    CHECK(mag_narrative.alt == kept_alt && TalkActive() && !strcmp(mag_tale.tip, kept.tip) && mag_tale.note_count == kept.note_count &&
          mag_tale.seen_count == kept.seen_count && !mag_save_fallback[0]);
    CHECK(TalkCancel() && Steps(1, 0));
    // Geri sarma: sayac ve defter o ana doner (yukleme degil).
    {
        const int deaths = PlayCount(COUNT_DEATHS), loads = PlayCount(COUNT_LOADS);
        CHECK(Steps(2, 0));
        CHECK(MagPlayerHealth(100) && Steps(1, 0));
        const i64 here = Engine_Tick();
        CHECK(Steps(20, 0) && Set(PLAYER, HEALTH, 0) && Steps(2, 0) && PlayCount(COUNT_DEATHS) == deaths + 1);
        CHECK(ReplaySeek(here));
        CHECK(Pump());
        CHECK(PlayCount(COUNT_DEATHS) == deaths && PlayCount(COUNT_LOADS) == loads);
        CHECK(ReplayFork() && Pump());
    }

    // 10) Tasinabilir kayit: oyun guncellenince sayac, ipucu ve defter adla gelir.
    size_t bytes = 0;
    char* old = MagPortableWrite(&bytes);
    CHECK(old && bytes > 100);
    const int notes = JournalCount(), saves = PlayCount(COUNT_SAVES), deaths = PlayCount(COUNT_DEATHS), seen = mag_tale.seen_count;
    CHECK(WriteAsset("@room.start", "MAG_LAYOUT 1\nroom 1600 900 222B32 400 400\nmusic @sound.muzik\nprop duvar 700 300 60 60 AA8855\nprop yeni 900 300 60 60 AA8855\n"));
    CHECK(EdPlay(1280, 720) && Steps(2, 0) && PlayCount(COUNT_DEATHS) == 0 && JournalCount() == 0);
    CHECK(MagResumePortable(old) && Steps(1, 0) && !TalkActive());
    CHECK(JournalCount() == notes && PlayCount(COUNT_SAVES) == saves && PlayCount(COUNT_DEATHS) == deaths && mag_tale.seen_count == seen &&
          PlayCount(COUNT_LOADS) == 3 && !Tip("{key dodge} ile atıl."));

    // 11) Ortak hafiza (profil): yeni oyunda, yuklenen eski kayitta ve sonraki aciliste kalir; oteki degerler kalmaz.
    swprintf_s(path, 1300, L"%ls\\profil.txt", folder);
    CHECK(MagSetFlag(MagGameValueId("bitti"), false) && SaveGame("once") && Pump());
    Engine_ProfileBegin(path);
    CHECK(EdPlay(1280, 720) && Steps(2, 0) && PlayCount(COUNT_OPENS) == 1 && mag_tale.run != 0 && !MagFlag(MagGameValueId("bitti")));
    CHECK(MagSetFlag(MagGameValueId("bitti"), true) && SetValue_("oyun", 7) && SetValue_("sayi", 5) && Steps(1, 0));
    mag_tale.counts[COUNT_DEATHS] = 9;
    Engine_ProfileFrame();
    CHECK(SaveGame("profil") && Pump());
    mag_tale.counts[COUNT_DEATHS] = 12;
    Engine_ProfileFrame();
    CHECK(LoadGame("once") && Pump() && MagFlag(MagGameValueId("bitti")) && Value_("oyun") == 7 && Value_("sayi") != 5);
    Engine_ProfileEnd();
    CHECK(GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
    Engine_ProfileBegin(path); // oyun kapatilip yeniden acildi
    CHECK(EdPlay(1280, 720) && Steps(2, 0) && PlayCount(COUNT_OPENS) == 2 && MagFlag(MagGameValueId("bitti")) && Value_("oyun") == 7 &&
          PlayCount(COUNT_DEATHS) == 0 && Value_("sayi") == 0);
    CHECK(LoadGame("profil") && Pump() && PlayCount(COUNT_DEATHS) == 12); // o oynanisin en buyuk sayaci
    Engine_ProfileEnd();
    CHECK(EdPlay(1280, 720) && Steps(2, 0) && !MagFlag(MagGameValueId("bitti")) && PlayCount(COUNT_OPENS) == 0); // onizlemede ortak hafiza yok

    // 12) Hatali satirlar.
    CHECK(!strcmp(MagExpand("duz yazi"), "duz yazi") && !strcmp(MagExpandPlain("a\\nb"), "a\nb") && !strcmp(MagExpandPlain("{item item.mektup}"), "Mektup"));
    CHECK(!strcmp(MagExpandPlain("{value yok}"), "{value yok}") && !Say("{value yok}") && !strcmp(MagExpandPlain("{{key use}"), "{{key use}"));
    static MnDefinitions defs;
    static const char* const bad[] = {"alt|yok|k|once|all|x\n", "alt|a|k|bazen|all|x\n", "alt|a|k|once|all|\n", "pick|a|worst\n",
                                      "picture|a|@image.yok\n", "alt|a|k|once|all|x\ncondition|k|count|yok|ge|1\n"};
    for (int i = 0; i < 6; ++i) {
        static char text[2048];
        sprintf_s(text, sizeof(text), "MAG_DIALOGUE 1\nid|1\nspeaker|@character.yabanci\nentry|a\nnode|a|end|Selam\n%s", bad[i]);
        CHECK(WriteAsset("@dialogue.dal", text));
        CHECK(!MnLoadDefinitions(&defs));
    }
    CHECK(WriteAsset("@dialogue.dal", "MAG_DIALOGUE 1\nid|1\nspeaker|@character.yabanci\nentry|a\nnode|a|end|Selam\n") && MnLoadDefinitions(&defs));
    static const char* const bad_look[] = {"look|box|kutu\n", "look|speed|5\n", "look|shake|90\n", "look|yok|1\n", "look|echo|kirmizi\n",
                                           "name_if|X|flag|yok|eq|1\n"};
    for (int i = 0; i < 6; ++i) {
        static char text[2048];
        sprintf_s(text, sizeof(text), "MAG_CHARACTER 1\nname|Yabancı\n%s", bad_look[i]);
        CHECK(WriteAsset("@character.yabanci", text) && !MnLoadDefinitions(&defs));
    }
    printf("PASS story kit: %d checks\n", checks);
    return 0;
}
