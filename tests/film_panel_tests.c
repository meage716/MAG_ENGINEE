// 27.6: film seridi rol ekraninda (senarist). Oynanan kaydin secim anlari panelde listelenir; ana tiklayinca motor o ana
// gider; "Bunu dene" baska secenekle yeni dal acar (eski dalin girdileri arka planda yeniden yurur); iki dal karsilastirilir;
// hic denenmemis secimler butun dallardan bulunur; Kaynaga git diyalogda o dugumu secer. Panel dogrudan cizilir (onizleme
// motoru bu testin oynadigi kayittir).
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagSaveError(),StoryText());return 1;}}while(0)
static GameInput Key(bool e, bool d) {
    GameInput in = {0};
    in.e.is_down = in.e.pressed = e;
    in.d.is_down = d;
    return in;
}
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static GameOffscreenBuffer target;
static int Pump(void) {
    int frames = 0;
    for (; frames < 100000 && (SaveBusy() || StoryBusy()); ++frames) {
        MagServiceSave(&buffer);
        MagStoryService();
    }
    return SaveBusy() || StoryBusy() || MagSaveError()[0] ? -1 : frames;
}
static bool Press(void) {
    GameInput in = Key(true, false);
    if (!Engine_Step(&in)) return false;
    in = Key(false, false);
    return Engine_Step(&in);
}
static const char* dialogue_text =
    "MAG_DIALOGUE 1\nid|0\nspeaker|@character.guard\nentry|n1\n"
    "node|n1|end|Kapı kilitli. Ne yaparsın?\n"
    "choice|n1|help|Yardım et.|n2|once|show|all|required\neffect|help|add|trust|10\n"
    "choice|n1|rude|Kabalık et.|n2|repeat|show|all|required\n"
    "node|n2|end|Peki. Bir şey daha?\n"
    "choice|n2|secret|Gizli geçidi sor.|end|once|show|all|required\n"
    "choice|n2|bye|Hoşça kal.|end|repeat|show|all|required\n";
// Paneli bir kare cizer; (x, y) verilirse oraya tiklar.
static ShRect panel = {0, 0, 640, 980};
static void Panel(const ShInput* in) {
    ShBegin(&target, in, 1.0f);
    ShFieldsBegin();
    StFilmBook(panel);
    ShFieldsEnd();
    ShEnd();
}
static void Click(ShRect r) {
    ShInput in = {0};
    in.inside = true;
    in.mx = r.x + r.w * 0.5f;
    in.my = r.y + r.h * 0.5f;
    Panel(&in);
    in.pressed = in.down = true;
    Panel(&in);
    in.pressed = in.down = false;
    in.released = true;
    Panel(&in);
    ShInput none = {0};
    none.mx = none.my = -1;
    Panel(&none);
}
static bool Seen(const char* key, int index) {
    ShRect r = ShFieldRect(ShId(key, index));
    return r.w > 10 && r.y >= 0;
}
static void Redraw(void) {
    ShInput none = {0};
    none.mx = none.my = -1;
    Panel(&none);
    Panel(&none);
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-filmpanel-%lu", base, GetCurrentProcessId());
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0 && EdAddGameName("trust", false));
    int dialogue = EdNewDialogue("guard", EdFindAsset("@character.guard")), room = EdFindAsset("@room.start");
    CHECK(dialogue >= 0 && room >= 0);
    {
        wchar_t path[1024];
        static char text[ED_TEXT_BYTES];
        CHECK(MagEditorAssetPath(ed.project.entries[dialogue].file, path, 1024) && EdWriteText(path, dialogue_text));
        CHECK(MagEditorAssetPath(ed.project.entries[room].file, path, 1024) && EdRead(path, text, sizeof(text)));
        strcat_s(text, sizeof(text), "prop guard 236 410 30 24 AABBCC\n");
        CHECK(EdWriteText(path, text));
    }
    CHECK(EdBindTalk(room, "guard", dialogue));
    // Oyna: bekciye yuru, konus; yardim et, sonra gizli gecidi sor; biraz dolas.
    CHECK(EdOpenRoom(room) && EdPlay(1280, 720) && Engine_Start(1280, 720) && mag_narrative.enabled);
    for (int t = 0; t < 12; ++t) {
        GameInput in = Key(false, true);
        CHECK(Engine_Step(&in));
    }
    for (int t = 0; t < 6 && !TalkActive(); ++t) {
        GameInput in = Key((t % 2) == 0, false);
        CHECK(Engine_Step(&in));
    }
    CHECK(TalkActive() && TalkWaiting() && !strcmp(ChoiceAt(0), "help") && Press());
    CHECK(TalkWaiting() && !strcmp(ChoiceAt(0), "secret") && Press() && !TalkActive());
    for (int t = 0; t < 120; ++t) {
        GameInput in = Key(false, (t / 30) % 2 == 0);
        CHECK(Engine_Step(&in));
    }
    CHECK(ReplayCount() == 1 && StoryMoments(0) == 2);

    target.width = 640;
    target.height = 1000;
    target.pitch = 640 * 4;
    target.memory = calloc(640 * 1000, 4);
    CHECK(target.memory);
    sh_pv.running = true; // panelin onizleme denetimi; motor bu testin kaydi
    Redraw();
    CHECK(Seen("stf.moment", 0) && Seen("stf.moment", 1) && Seen("stf.branch", 0) && !Seen("stf.try", 0));
    // Hic denenmemis: rude (n1) ve bye (n2); help ve secret secildi.
    // Ana tikla: motor o ana gider.
    Click(ShFieldRect(ShId("stf.moment", 0)));
    CHECK(Pump() >= 0 && sh_pv.paused && StoryText()[0]);
    Redraw();
    CHECK(Seen("stf.try", 0) && Seen("stf.source", 0) && !Seen("stf.try", 1)); // n1'de tek diger secenek: rude
    // Bunu dene: yeni dal.
    Click(ShFieldRect(ShId("stf.try", 0)));
    CHECK(Pump() >= 0 && ReplayCount() == 2);
    Redraw();
    CHECK(Seen("stf.branch", 1) && Seen("stf.compare", 0) || Seen("stf.compare", 1));
    {
        int k = Seen("stf.compare", 0) ? 0 : 1;
        Click(ShFieldRect(ShId("stf.compare", k)));
        CHECK(Pump() >= 0 && StoryText()[0]);
    }
    // Kaynaga git: diyalog acilir, n1 secili.
    Redraw();
    stf.moment = 0;
    Redraw();
    CHECK(Seen("stf.source", 0));
    Click(ShFieldRect(ShId("stf.source", 0)));
    CHECK(st.asset == dialogue && stb.section == ST_SEC_DIALOGUE && st.node >= 0 && !strcmp(ed_story.node[st.node].key, "n1"));
    EdStop();
    printf("PASS: %d checks; storyboard in the writer's screen: moments listed from the played record, a click seeks the engine "
           "there, 'try this' opens a branch with the other choice, branches compared, go to source selects the node.\n",
           checks);
    return 0;
}
