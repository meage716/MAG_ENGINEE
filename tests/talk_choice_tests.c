// Konusmada uzun secenekler ve fare: 300 bayta kadar secenek alt satira gecer, fare altindaki secenegi secer, tiklama
// secer / yaziyi tamamlar / ilerletir; yeni sayfanin ilk aninda tiklama sayilmaz; cok secenekte odak gorunur kalir;
// geri sarma ayni sonucu verir. Esya yazilari: her harf, noktalama ve uzunluk.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagNarrativeError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static f32 mouse_x = 5, mouse_y = 5;
static bool Step_(char key) {
    GameInput in = {0};
    in.focused = true;
    in.mouse_inside = true;
    in.mouse_x = mouse_x, in.mouse_y = mouse_y;
    if (key == 'e') in.e.pressed = in.e.is_down = true;
    if (key == ' ') in.space.pressed = in.space.is_down = true;
    if (key == 'v') in.down.pressed = in.down.is_down = true;
    if (key == 'w') in.w.pressed = in.w.is_down = true;
    if (key == 'm') {
        in.mouse_left.pressed = in.mouse_left.is_down = true;
        in.mouse_press_x = mouse_x, in.mouse_press_y = mouse_y, in.mouse_press_inside = true;
    }
    return Engine_Step(&in);
}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Step_(0)) return false;
    return true;
}
static bool Finish(void) {
    for (int i = 0; i < 2000 && !MagPresentDone(); ++i)
        if (!Step_(0)) return false;
    return Steps(20) && MagPresentDone();
}
static bool Pump(void) { // geri sarma ve kayit arka planda biter
    for (int i = 0; i < 30000 && SaveBusy(); ++i) MagServiceSave(&buffer), Sleep(1);
    return !SaveBusy() && !MagSaveError()[0];
}
static const char* Key_(void) { return TalkActive() ? mag_narrative_def.nodes[mag_narrative.node].key : ""; }
static bool Rows(MagChoiceList* l) { // ekrandaki secenek listesi
    static MagChoiceRow row[MAG_CHOICE_ROWS];
    MagTalkBox box;
    const MnCharacter* who = MnSpeaker();
    const int font = MagTalkFont(MAG_WIN_TALK, who);
    int start, n = MnChoiceRows(row, &start);
    (void)MagTalkPlace(MAG_WIN_TALK, who, font, &box);
    box.slack = MnChoiceSlack(font);
    MagChoicePlace(&box, font, row, n, mag_narrative.focus - start, l);
    return n > 0;
}
static void Over(const MagChoiceList* l, int k) { // k. gorunen satirin ortasi
    f32 y = l->y;
    for (int i = 0; i < k; ++i) y += l->h[i];
    mouse_x = l->x + 60, mouse_y = y + l->h[k] * 0.5f - 3;
}
static bool Open(const char* ref) {
    if (TalkActive()) TalkCancel();
    return Talk(MnJumpTarget(&mag_narrative_def, ref)) && Steps(1);
}
static bool Shot(const wchar_t* file) {
    Engine_Draw(&buffer);
    return AseSavePng(file, pixels, 1280, 720);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-secenek-%lu", base, GetCurrentProcessId());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.ron", "characters/ron.mag", "MAG_CHARACTER 1\nname|Ron\n", NULL) >= 0);
    static const char* const uzun =
        "Bu mektubu dün gece, herkes uyuduktan sonra, kilitli çekmecenin arkasında buldum; üstünde senin adın yazıyor, ama yazı "
        "babamın yazısı. Bunu bana açıklamak zorundasın, Ron.";
    CHECK(strlen(uzun) > 150 && strlen(uzun) < 300);
    static char text[8192], big[400];
    sprintf_s(text, sizeof(text),
              "MAG_DIALOGUE 1\nid|0\nspeaker|@character.ron\nentry|ilk\nnode|ilk|soru|Gece yarısı kim geldi, biliyor musun?\n"
              "node|soru|end|Ne diyeceksin?\nchoice|soru|a|Hiçbir şey.|sus|repeat|show|all|required\n"
              "choice|soru|b|%s|anlat|repeat|show|all|required\nchoice|soru|c|Sonra konuşalım.|end|repeat|show|all|required\n"
              "node|sus|end|Öyle olsun.\nnode|anlat|end|Peki. Otur, anlatayım.\n",
              uzun);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.ron", "dialogue/ron.mag", text, NULL) >= 0);
    size_t at = (size_t)sprintf_s(text, sizeof(text), "MAG_DIALOGUE 1\nid|1\nspeaker|@character.ron\nentry|cok\nnode|cok|end|Hangisi?\n");
    for (int i = 0; i < 9; ++i)
        at += (size_t)sprintf_s(text + at, sizeof(text) - at, "choice|cok|s%d|Seçenek %d|end|repeat|show|all|required\n", i, i + 1);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.cok", "dialogue/cok.mag", text, NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.mektup", "items/mektup.mag",
                            "MAG_ITEM 1\nname Yırtık mektup (1878)\ngroup quest\ndescription Üstünde \"Ron\" yazıyor, mührü kırık. Kenarı "
                            "yanmış; biri bunu okumamı istememiş. Oda #3'te, çekmecenin arkasında duruyordu.\n",
                            NULL) >= 0);
    CHECK(EdSetSettingKey("text_speed", "40"));
    // Gorevin ozeti ve adim adim hedefi editor modeliyle yazilir; baslik kaydi yazilari korur, silinen adiminki duser.
    const int quest = EdNewQuest("mektup", "Eski mektup", 3), other = EdNewQuest("yangin", "Yangın", 2);
    CHECK(quest >= 0 && other >= 0);
    CHECK(EdQuestSetText(quest, 1, "Çekmecede anahtarı ara.") && EdQuestSetText(quest, 3, "Ron'a götür: {item item.mektup}.") &&
          EdQuestSetText(quest, 0, "Biri bu mektubu saklamış.") && EdQuestSetText(other, 1, "Dumanın geldiği yere git."));
    CHECK(!EdQuestSetText(quest, 4, "Yok") && EdQuestSave(quest, "Eski mektup", 3, NULL, 0));
    static char words[MN_QUEST_STEPS + 1][MN_QUEST_TEXT];
    CHECK(EdQuestTexts(quest, words) && !strcmp(words[1], "Çekmecede anahtarı ara.") && !words[2][0] && !strcmp(words[0], "Biri bu mektubu saklamış."));
    CHECK(EdQuestSave(other, "Yangın", 1, NULL, 0) && EdQuestSetText(other, 1, "") && EdQuestTexts(other, words) && !words[1][0]);
    CHECK(EdQuestSave(other, "Yangın", 2, NULL, 0) && EdQuestSetText(other, 1, "Dumanın geldiği yere git."));
    {
        char* table = EdTextTableAll(NULL);
        CHECK(table && strstr(table, "quest.mektup/about\tBiri bu") && strstr(table, "quest.mektup/step1\tÇekmecede") && !strstr(table, "quest.mektup/step2"));
        free(table);
    }
    CHECK(EdOpenProject(manifest) && EdPlay(1280, 720) && Steps(2));

    // 1) Tiklama: yazi bitmeden tamamlar, sonra ilerletir; sayfanin ilk aninda sayilmaz.
    CHECK(Open("@dialogue.ron") && !strcmp(Key_(), "ilk") && !MagPresentDone());
    CHECK(Step_('m') && !MagPresentDone()); // 0.2 sn dolmadi
    CHECK(Steps(15) && !MagPresentDone() && Step_('m') && MagPresentDone() && !strcmp(Key_(), "ilk"));
    CHECK(Step_('m') && !strcmp(Key_(), "soru"));
    CHECK(Finish() && TalkWaiting() && ChoiceCount() == 3);

    // 2) Uzun secenek alt satirlara gecer, hicbir harfi kaybolmaz; bos yere tiklamak bir sey yapmaz.
    MagChoiceList l;
    CHECK(Rows(&l) && l.shown >= 2 && l.lines[0] == 1 && l.lines[1] >= 2 && l.h[1] > l.h[0]);
    CHECK(Shot(L"build/secenek-uzun.png"));
    mouse_x = 640, mouse_y = 60;
    CHECK(Step_('m') && !strcmp(Key_(), "soru") && mag_narrative.focus == 0);

    // 3) Fare altindakini secer; duran fare tuslara karismaz; W/S ve oklar gezer.
    CHECK(Rows(&l)); Over(&l, 1);
    CHECK(Step_(0) && mag_narrative.focus == 1 && Step_('w') && mag_narrative.focus == 0 && Steps(3) && mag_narrative.focus == 0);
    CHECK(Step_('v') && mag_narrative.focus == 1);
    const i64 here = ReplayStep();
    CHECK(Rows(&l)); Over(&l, 1);
    CHECK(Step_('m') && !strcmp(Key_(), "anlat"));
    const i64 after = ReplayStep();

    // 4) Geri sarma: tiklama ayni secimi yapar.
    CHECK(ReplaySeek(here) && Pump() && !strcmp(Key_(), "soru"));
    CHECK(ReplaySeek(after) && Pump() && !strcmp(Key_(), "anlat") && ReplayFork() && Pump());
    CHECK(TalkCancel() && Open("@dialogue.ron") && Finish() && Step_('e') && !strcmp(Key_(), "soru") && Finish());
    mouse_x = 5, mouse_y = 5;
    CHECK(Step_(0) && Step_(' ') && !strcmp(Key_(), "sus")); // BOSLUK da secer
    CHECK(TalkCancel());

    // 5) Dokuz secenek: odak hep gorunur, fare gorunen satiri dogru secer.
    CHECK(Open("@dialogue.cok") && Finish() && ChoiceCount() == 9);
    for (int i = 0; i < 9; ++i) {
        CHECK(Rows(&l) && l.shown == 5 && mag_narrative.focus >= l.first && mag_narrative.focus < l.first + l.shown);
        if (i < 8) CHECK(Step_('v') && mag_narrative.focus == i + 1);
    }
    CHECK(l.first == 4 && Shot(L"build/secenek-cok.png"));
    Over(&l, 0);
    CHECK(Step_(0) && mag_narrative.focus == 4 && TalkCancel());

    // 6) Say de tiklamayla ilerler ve kapanir.
    CHECK(Say("Kapı kilitli.") && Steps(1) && Step_('m') && Talking());
    CHECK(Finish() && Step_('m') && !Talking());

    // 7) Esya yazisi: canta penceresinde satirlara bolunur, ekran sozcukleri ayni metni verir.
    CHECK(!strcmp(MagItemText(0, false), "Yırtık mektup (1878)") && strstr(MagItemText(0, true), "Oda #3'te"));
    CHECK(MagTakeItem(0));
    char word[600];
    CHECK(MagScreenWord("SELECTED.description", word, sizeof(word)));
    CHECK(SaveGame("esya") && Pump());
    MagInventory();
    mag_inventory_selected = 0;
    CHECK(Shot(L"build/esya-uzun.png"));

    // Gorev hedefi: siradaki adimin yazisi; {GOAL} en son degisen suren gorevinki; bitince bos; geri sarilinca doner.
    const int m = MagStoryNumber(ed.project.entries[EdFindAsset("@quest.mektup")].file), y = MagStoryNumber(ed.project.entries[EdFindAsset("@quest.yangin")].file);
    CHECK(m >= 0 && y >= 0 && !QuestGoal(m)[0] && !QuestGoal(-1)[0]);
    CHECK(StartQuest(m) && Steps(1) && !strcmp(QuestGoal(-1), "Çekmecede anahtarı ara.") && !strcmp(QuestGoal(m), QuestGoal(-1)));
    CHECK(StartQuest(y) && Steps(1) && !strcmp(QuestGoal(-1), "Dumanın geldiği yere git."));
    const i64 early = ReplayStep();
    CHECK(Steps(3) && AdvanceQuest(m) && Steps(1) && !QuestGoal(m)[0] && AdvanceQuest(m) && Steps(1));
    CHECK(!strcmp(QuestGoal(-1), "Ron'a götür: Yırtık mektup (1878)."));
    CHECK(MagScreenWord("GOAL", word, sizeof(word)) && !strcmp(word, QuestGoal(m)));
    CHECK(MagScreenWord("GOAL.quest.yangin", word, sizeof(word)) && !strcmp(word, "Dumanın geldiği yere git."));
    CHECK(AdvanceQuest(m) && Steps(1) && MagQuestDone(m) && !QuestGoal(m)[0] && !strcmp(QuestGoal(-1), "Dumanın geldiği yere git."));
    CHECK(ReplaySeek(early) && Pump() && !strcmp(QuestGoal(m), "Çekmecede anahtarı ara.") && ReplayFork() && Pump());

    // Motorun hazir yazisi: butun ASCII isaretleri ve Bati Avrupa harfleri cizilir (kutu cikmaz).
    CHECK(!FontMissing(0, "#$%&*@^_`{|}~\\ … £ € ° • « » ¿ ¡ ß § † → Éàêëïîñòóôõöùúûüýç"));
    for (u32 c = 33; c < 127; ++c) {
        const char one[2] = {(char)c, 0};
        CHECK(!FontMissing(0, one));
    }
    for (int i = 0; i < 1280 * 720; ++i) pixels[i] = 0x101418;
    mag_buffer = &buffer;
    MagFontTextRaw(0, 20, 30, 0xFFFFFF, "# $ % & * @ ^ _ ` { | } ~ \\ … £5 €3 20° • « » ¿ ¡ ß § †", 2);
    MagFontTextRaw(0, 20, 100, 0xFFFFFF, "→ ← ↑ ↓ ½ × É à ê ë ï ñ ò ó õ ö ù û ü ý ç Å ş ğ", 2);
    mag_buffer = NULL;
    for (int i = 0; i < 1280 * 200; ++i) pixels[i] |= 0xFF000000u;
    CHECK(AseSavePng(L"build/isaretler.png", pixels, 1280, 200));

    // 8) Sinir: 300 bayt olur, 301 olmaz.
    static MnDefinitions defs;
    for (int extra = 0; extra < 2; ++extra) {
        memset(big, 'a', sizeof(big));
        big[300 + extra] = 0;
        sprintf_s(text, sizeof(text), "MAG_DIALOGUE 1\nid|1\nspeaker|@character.ron\nentry|a\nnode|a|end|Selam\nchoice|a|k|%s|end|repeat|show|all|required\n", big);
        wchar_t path[1300];
        swprintf_s(path, 1300, L"%ls\\data\\dialogue\\cok.mag", folder);
        CHECK(EdWriteText(path, text));
        MagDataSession(false);
        CHECK(MnLoadDefinitions(&defs) == !extra);
    }
    EdStop();
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {.wFunc = FO_DELETE, .pFrom = from, .fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI};
        SHFileOperationW(&op);
    }
    printf("PASS: %d checks; long dialogue choices wrap, mouse picks and advances, free item texts.\n", checks);
    return 0;
}
