// Eksikler 13 (28.5/28.6), Test Laboratuvari: bot kisilikleri labirentte yol bulur, atilarak gecer, anahtari bulur, dusmanla
// savasir, butun cevaplari dener; hedefe varan rota; test kurallari; kapsama; ayni tohum ayni oynanis.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError());return 1;}}while(0)
static bool WriteFile_(const char* file, const char* text) {
    wchar_t path[1024];
    return MagEditorAssetPath(file, path, 1024) && EdEnsureFolder(path) && EdWriteText(path, text);
}
static void Clean(const wchar_t* folder) {
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
}
static int Reached(int style, int trials, int steps, const char* goal, int* best) { // kac deneme hedefe vardi
    BotResult r;
    int n = 0;
    *best = steps;
    bot_style = style;
    if (!BotGoalSet(goal)) return -1;
    for (int s = 1; s <= trials; ++s) {
        if (!BotTrial((uint64_t)s, steps, 0, &r, NULL, NULL)) return -1;
        if (r.findings) fprintf(stderr, "  %s tohum %d adim %d: %s %s\n", bot_style_names[style], s, r.finding.step, r.finding.kind, r.finding.message);
        if (r.goal) ++n;
        if (r.goal && r.goal < *best) *best = r.goal;
    }
    fprintf(stderr, "%-10s %-26s %d/%d en iyi %.1f sn\n", bot_style_names[style], goal, n, trials, (double)*best / 60.0);
    return n;
}
static uint64_t Summary(void) { // nesne tutamaclari oturumdan oturuma degisir: oyunun gorunen hali karsilastirilir
    uint64_t h = 1469598103934665603u;
    const f32 v[8] = {mag_player.x, mag_player.y, (f32)Here(), (f32)mag_health, (f32)Get(GAME, MagGameValueId("altin")), (f32)Get(GAME, MagGameValueId("gun")),
                      (f32)MagFlag(0), (f32)MagFlag(1)};
    for (int i = 0; i < 8; ++i) {
        u32 k;
        memcpy(&k, &v[i], 4);
        h = (h ^ k) * 1099511628211u;
    }
    for (int i = 0; i < mag_prop_count; ++i) h = (h ^ (uint64_t)(int)(mag_props[i].x * 64) ^ ((uint64_t)(int)(mag_props[i].y * 64) << 32)) * 1099511628211u;
    return h;
}
static BotSeen* Seen(int kind, const char* key) { return BotSeenAt(bot_seen, kind, key, false); }
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-botlab-%lu", base, GetCurrentProcessId());
    Clean(folder);
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    CHECK(EdAddGameName("jale_teslim", true) && EdAddGameName("kurt_oldu", true) && EdAddGameName("altin", false) && EdAddGameName("gun", false));
    CHECK(EdRegisterContent(MAG_CONTENT_ITEM, "item.anahtar", "items/anahtar.mag", "MAG_ITEM 1\nname Anahtar\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_TEMPLATE, "template.kurt", "templates/kurt.mag", "MAG_TEMPLATE 1\nkind enemy\nhealth 40\nspeed 90\ndamage 2\n", NULL) >= 0);
    // Orta oda: boydan boya alcak duvar (yalniz atilarak gecilir) ve bir kurt.
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.orta", "rooms/orta.mag",
                            "MAG_LAYOUT 1\nwalls\nposition 1200 0\nroom 1200 700 222B32 100 300\npartition 700 0 700 700 low\n"
                            "spawn kurt 400 500 @template.kurt\non kurt death KurtOldu\ndoor left 300 @room.start\ndoor right 300 @room.son\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.son", "rooms/son.mag",
                            "MAG_LAYOUT 1\nwalls\nposition 2400 0\nroom 900 700 222B32 100 300\nprop jale 500 300 40 24 AA8855\ntalk jale @dialogue.jale\ndoor left 300 @room.orta\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.jale", "characters/jale.mag", "MAG_CHARACTER 1\nname|Jale\n", NULL) >= 0);
    int dialogue = EdStoryNewDialogue("jale");
    CHECK(dialogue >= 0);
    CHECK(WriteFile_(ed.project.entries[dialogue].file,
                     "MAG_DIALOGUE 1\nid|0\nspeaker|@character.jale\nentry|a\nnode|a|end|Ne istiyorsun?\nnode|b|end|Peki.\n"
                     "choice|a|bir|Seni teslim edecegim|b|repeat|show|all|required\nchoice|a|iki|Hicbir sey|end|repeat|show|all|required\nchoice|a|uc|Altin|end|repeat|show|all|required\nchoice|a|dort|Hosca kal|end|repeat|show|all|required\n"));
    const int room = EdFindAsset("@room.start"), script = EdFindAsset("@script.main");
    CHECK(room >= 0 && script >= 0);
    // Labirent: iki duvar arasindan S yaparak gecilir; kapi kilitli, anahtar sol altta.
    CHECK(WriteFile_(ed.project.entries[room].file,
                     "MAG_LAYOUT 1\nwalls\nposition 0 0\nroom 1200 800 222B32 100 120\npartition 400 0 400 600\npartition 800 200 800 800\n"
                     "prop sandik 100 700 40 24 AA8855\non sandik use Al\ndoor right 300 @room.orta lock @item.anahtar\n"));
    CHECK(WriteFile_(ed.project.entries[script].file,
                     "int adim = 0;\nvoid Start() { Set(PLAYER, MAX_HEALTH, 100); }\n"
                     "void Game() { PlayerControl(); Fight(); adim = adim + 1; if (adim % 600 == 0) { Set(GAME, GUN, Get(GAME, GUN) + 1); } }\n"
                     "event Al() { if (ItemCount(ITEM_ANAHTAR) == 0) { AddItem(ITEM_ANAHTAR, 1); } Set(GAME, ALTIN, Get(GAME, ALTIN) + 5); }\n"
                     "event KurtOldu() { Set(GAME, KURT_OLDU, 1); }\n"));
    CHECK(EdOpenProject(manifest) && EdOpenRoom(room) && EdPlay(1280, 720));
    fprintf(stderr, "anlati: %s\n", MagNarrativeError());
    CHECK(!MagRoomError()[0] && !Error()[0]);
    bot_no_history = true;
    // 1) Kosul dili: oda, girilen oda.
    bool v = false;
    CHECK(MagScreenCond("ROOM.room.start", &v) && v && MagScreenCond("ROOM.room.son", &v) && !v && MagScreenCond("!VISITED.room.son", &v) && v);
    CHECK(MagScreenCond("QUEST.quest.x.done", NULL));
    // 2) Kisilikler hedefe varir: labirent + anahtar + atilma. Karisik bot yol bilmez.
    int best = 0, fast = 0;
    CHECK(Reached(BOT_RUNNER, 8, 60 * 120, "ROOM.room.son", &fast) >= 7);
    CHECK(Reached(BOT_EXPLORER, 6, 60 * 180, "ROOM.room.son", &best) >= 4);
    CHECK(Reached(BOT_COMPLETER, 6, 60 * 180, "ROOM.room.son", &best) >= 5);
    CHECK(Reached(BOT_FIGHTER, 6, 60 * 180, "GAME.kurt_oldu", &best) >= 4);
    CHECK(Reached(BOT_CHAOS, 3, 60 * 60, "ROOM.room.son", &best) >= 0);
    CHECK(Reached(BOT_MIXED, 4, 60 * 60, "ROOM.room.son", &best) >= 0);
    fprintf(stderr, "hizli en iyi %d\n", fast);
    // 3) Ayni tohum + kisilik = ayni oynanis.
    for (int style = 0; style < BOT_STYLES; ++style) {
        BotResult a, b;
        bot_style = style;
        CHECK(BotGoalSet("") && BotTrial(5, 3000, 0, &a, NULL, NULL));
        const uint64_t digest = Summary();
        CHECK(BotTrial(6, 700, 0, &b, NULL, NULL) && BotTrial(5, 3000, 0, &b, NULL, NULL));
        if (a.steps != b.steps || a.uses != b.uses || digest != Summary())
            fprintf(stderr, "%s: adim %d/%d kullanim %d/%d\n", bot_style_names[style], a.steps, b.steps, a.uses, b.uses);
        CHECK(a.steps == b.steps && a.uses == b.uses && digest == Summary());
    }
    // 4) Uc durumlar: kod kisilikle birlikte; hal zorlasir, kaydet-yukle oyunu degistirmez, tohum ayni sonucu verir.
    {
        const int weak = BotStyleByName("explorer+weak"), full = BotStyleByName("runner+full"), save = BotStyleByName("completer+save");
        CHECK(weak == (BOT_EXPLORER | BOT_EDGE_WEAK << 4) && BotCodeOk(weak) && !strcmp(BotStyleWord(weak), "explorer+weak") && BotStyleByName("explorer+yok") < 0);
        BotResult a, b;
        BotStyleSet(full);
        CHECK(bot_style == BOT_RUNNER && bot_edge == BOT_EDGE_FULL && BotTrial(5, 120, 0, &a, NULL, NULL) && ItemCount(0) >= MAG_ITEM_MAX - 1);
        BotStyleSet(BOT_EXPLORER | BOT_EDGE_FLAGS << 4);
        CHECK(BotTrial(5, 60, 0, &a, NULL, NULL));
        for (int i = 0; i < mag_project.flag_count; ++i) CHECK(MagFlag(i));
        BotStyleSet(save);
        CHECK(BotTrial(5, 3000, 0, &a, NULL, NULL) && bot_edge_saves >= 5 && strcmp(a.finding.kind, "save"));
        const uint64_t digest = Summary();
        CHECK(BotTrial(5, 3000, 0, &b, NULL, NULL) && a.steps == b.steps && digest == Summary());
        wchar_t left[1024];
        CHECK(MagArchivePath(left, "bot_uc") && GetFileAttributesW(left) == INVALID_FILE_ATTRIBUTES); // kayit listesinde iz yok
        char what[140];
        bot_edge_after = bot_edge_before, bot_edge_after.health += 1;
        CHECK(!BotVisibleSame(&bot_edge_before, &bot_edge_after, what, sizeof(what)) && strstr(what, "health"));
        BotStyleSet(BOT_MIXED);
        CHECK(!bot_edge);
    }
    Clean(folder);
    printf("PASS: %d checks\n", checks);
    return 0;
}
