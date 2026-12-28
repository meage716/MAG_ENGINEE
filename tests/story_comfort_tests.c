// Eksikler 18, hikaye oyununun rahatligi: konusma gecmisi, kendiliginden ilerleme, okunmus yaziyi hizli gecme, sureli
// secenek, satirin seslendirmesi, kosu tusu (ac/kapa), otomatik kayit ve oyuncuyu orten nesnenin saydamlasmasi.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s / %s\n",__LINE__,#x,ed.error,Error(),MagRoomError(),MagNarrativeError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static bool Keys(int down, int pressed) { // bir adim; -1 yok
    GameInput in = {0};
    in.focused = true;
    in.mouse_x = in.mouse_y = 5;
    if (down >= 0) in.keys[down].is_down = true;
    if (pressed >= 0) in.keys[pressed].is_down = in.keys[pressed].pressed = true;
    return Engine_Step(&in);
}
static bool Steps(int n) {
    for (int i = 0; i < n; ++i)
        if (!Keys(-1, -1)) return false;
    return true;
}
static bool Hold(int key, int n) {
    for (int i = 0; i < n; ++i)
        if (!Keys(key, i ? -1 : key)) return false;
    return true;
}
static bool Pump(void) {
    for (int i = 0; i < 30000 && SaveBusy(); ++i) MagServiceSave(&buffer), Sleep(1);
    return !SaveBusy() && !MagSaveError()[0];
}
static const char* Key_(void) { return TalkActive() ? mag_narrative_def.nodes[mag_narrative.node].key : ""; }
static bool Open(const char* ref) {
    if (TalkActive()) (void)TalkCancel();
    return Talk(MnJumpTarget(&mag_narrative_def, ref)) && Steps(1);
}
static bool Finish(void) {
    for (int i = 0; i < 2000 && !MagPresentDone(); ++i)
        if (!Steps(1)) return false;
    return MagPresentDone() && Steps(20);
}
static int Until(const char* node, int most) { // kac adimda o dugume gelindi (-1 gelmedi)
    for (int i = 0; i < most; ++i) {
        if (!strcmp(Key_(), node)) return i;
        if (!Steps(1)) return -1;
    }
    return -1;
}
static bool Wave(const wchar_t* path, int frames) { // 44100 Hz, 16 bit, tek kanal
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    u32 bytes = (u32)frames * 2, riff = 36 + bytes, size = 16, rate = 44100, per = 88200;
    unsigned short format = 1, channels = 1, block = 2, bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&size, 4, 1, f);
    fwrite(&format, 2, 1, f), fwrite(&channels, 2, 1, f), fwrite(&rate, 4, 1, f), fwrite(&per, 4, 1, f);
    fwrite(&block, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < frames; ++i) {
        short v = (short)(i % 100 * 80);
        fwrite(&v, 2, 1, f);
    }
    return fclose(f) == 0;
}
static const char* LineVoice(void) { // calan satir sesinin dosyasi
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & MAG_VOICE_LINE)) return mag_audio.voices[i].file;
    return "";
}
static bool Parse(const wchar_t* folder, const char* extra) { // dialogue.dene dosyasi bu ek satirlarla okunur mu
    static MnDefinitions defs;
    static char text[4096];
    wchar_t path[1300];
    sprintf_s(text, sizeof(text),
              "MAG_DIALOGUE 1\nid|7\nspeaker|@character.ron\nentry|a\nnode|a|b|Selam\nchoice|a|k|Evet|b|repeat|show|all|required\n"
              "node|b|end|Peki\nchoice|b|z|Tamam|end|repeat|show|all|required\n%s\n",
              extra);
    swprintf_s(path, 1300, L"%ls\\data\\dialogue\\dene.mag", folder);
    if (!EdWriteText(path, text)) return false;
    MagDataSession(false);
    return MnLoadDefinitions(&defs);
}
static bool GoRoom(const char* room) {
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(room, MAG_CONTENT_ROOM))) return false;
    for (int i = 0; i < 300 && (MagTransitioning() || mag_room_pending); ++i)
        if (!Steps(1)) return false;
    return Steps(3) && !MagRoomError()[0];
}
static bool AutoFrames(int n) { // oyun penceresi gibi: adim, kayit hizmeti, otomatik kayit
    for (int i = 0; i < n; ++i) {
        if (!Steps(1)) return false;
        Engine_AutosaveFrame();
        if (SaveBusy() && !Pump()) return false;
    }
    return true;
}
static f32 Moved(int held, int n) { // sagda yurunen yol (once ayni yere doner)
    if (!Set(PLAYER, X, 200) || !Set(PLAYER, Y, 400) || !Steps(1)) return -1;
    const f32 from = mag_player.x;
    for (int i = 0; i < n; ++i) {
        GameInput in = {0};
        in.focused = true;
        in.d.is_down = true;
        if (held >= 0) in.keys[held].is_down = true;
        if (!Engine_Step(&in)) return -1;
    }
    const f32 moved = mag_player.x - from;
    return Steps(1) ? floorf(moved * 100 + 0.5f) / 100 : -1;
}
static u32 Pixel(f32 x, f32 y) {
    Engine_Draw(&buffer);
    return pixels[(int)y * 1280 + (int)x] & 0xFFFFFF;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], folder[1100], manifest[1200], file[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-rahat-%lu", base, GetCurrentProcessId());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest));
    static const wchar_t* const sounds[3] = {L"merhaba", L"hello", L"kisa"};
    for (int i = 0; i < 3; ++i) {
        char name[32];
        swprintf_s(file, 1300, L"%ls\\%ls.wav", folder, sounds[i]);
        sprintf_s(name, sizeof(name), "%ls", sounds[i]);
        CHECK(Wave(file, i == 2 ? 22050 : 88200) && EdImportSound(file, name) >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_CHARACTER, "character.ron", "characters/ron.mag", "MAG_CHARACTER 1\nname|Ron\n", NULL) >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.ron", "dialogue/ron.mag",
                            "MAG_DIALOGUE 1\nid|0\nspeaker|@character.ron\nentry|ilk\nnode|ilk|iki|Gece yarısı kim geldi?\nvoice|ilk|@sound.merhaba\n"
                            "node|iki|soru|Ben bir ses duydum.\nnode|soru|end|Ne diyeceksin?\ntime|soru|2.5|sus\n"
                            "choice|soru|sus|Hiçbir şey.|sustu|repeat|show|all|required\nchoice|soru|anlat|Anlatayım.|anlatti|repeat|show|all|required\n"
                            "node|sustu|end|Öyle olsun.\nnode|anlatti|end|Peki.\n",
                            NULL) >= 0);
    CHECK(EdNewQuest("mektup", "Eski mektup", 2) >= 0);
    CHECK(EdSetSettingKey("autosave", "both") && EdSetSettingKey("see_through", "35") && EdSetSettingKey("auto_key", "T"));

    // 1) Kayitlar: dogrusu okunur, yanlisi reddedilir.
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.dene", "dialogue/dene.mag",
                            "MAG_DIALOGUE 1\nid|7\nspeaker|@character.ron\nentry|a\nnode|a|end|Selam\n", NULL) >= 0);
    CHECK(Parse(folder, "time|a|4\nvoice|a|@sound.kisa") && Parse(folder, "time|a|4.5|k") && Parse(folder, ""));
    CHECK(!Parse(folder, "time|a|0") && !Parse(folder, "time|a|601") && !Parse(folder, "time|a|4,5") && !Parse(folder, "time|yok|4"));
    CHECK(!Parse(folder, "time|a|4|z") && strstr(MagNarrativeError(), "choice of this node")); // z baska dugumun
    CHECK(!Parse(folder, "voice|a|@sound.yok") && !Parse(folder, "voice|a|@character.ron") && !Parse(folder, "voice|a|@sound.kisa|k"));
    CHECK(Parse(folder, "") && EdOpenProject(manifest) && EdPlay(1280, 720) && Steps(2));

    // 2) Gecmis: soylenen satirlar, secilen yanit ve Say yazisi; TAB acar, kapatan tus konusmayi ilerletmez.
    CHECK(!mag_flow.open && Keys(-1, KEY_TAB) && !mag_flow.open); // konusma yokken acilmaz
    CHECK(Open("@dialogue.ron") && !strcmp(Key_(), "ilk") && mag_flow.count == 1 && mag_flow.fresh);
    CHECK(strstr(LineVoice(), "merhaba"));
    CHECK(Finish() && Keys(-1, KEY_E) && !strcmp(Key_(), "iki") && !LineVoice()[0]); // sonraki satirda ses kesilir
    CHECK(Finish() && Keys(-1, KEY_TAB) && mag_flow.open);
    const i64 opened = ReplayStep();
    CHECK(Steps(200) && !strcmp(Key_(), "iki") && mag_flow.count == 2);
    Engine_Draw(&buffer);
    CHECK(AseSavePng(L"build/gecmis.png", pixels, 1280, 720));
    CHECK(Keys(-1, KEY_E) && !mag_flow.open && !strcmp(Key_(), "iki") && Steps(2) && !strcmp(Key_(), "iki"));
    CHECK(Keys(-1, KEY_E) && !strcmp(Key_(), "soru") && Finish() && TalkWaiting());
    CHECK(Keys(-1, KEY_DOWN) && Keys(-1, KEY_E) && !strcmp(Key_(), "anlatti"));
    CHECK(mag_flow.count == 5 && MagHistoryAt(3)->kind == MAG_LINE_CHOICE);
    {
        const MagHistoryRow a = MagHistoryRowOf(MagHistoryAt(0)), b = MagHistoryRowOf(MagHistoryAt(3));
        CHECK(!strcmp(a.name, "Ron") && !strcmp(a.text, "Gece yarısı kim geldi?") && !strcmp(b.text, "Anlatayım."));
    }
    const i64 later = ReplayStep();
    CHECK(ReplaySeek(opened) && Pump() && mag_flow.open && mag_flow.count == 2 && !strcmp(Key_(), "iki"));
    CHECK(ReplaySeek(later) && Pump() && !mag_flow.open && mag_flow.count == 5 && ReplayFork() && Pump() && TalkCancel());
    CHECK(Say("Kapı kilitli.") && mag_flow.count == 6 && !strcmp(MagHistoryAt(5)->text, "Kapı kilitli.") && Finish());
    CHECK(Keys(-1, KEY_E) && !Talking());
    for (int i = 0; i < 80; ++i) { // halka dolar, en eskisi duser; kaydirma sinirda durur
        char line[64];
        sprintf_s(line, sizeof(line), "Satır %d", i);
        CHECK(Say(line) && Finish() && Keys(-1, KEY_E) && !Talking());
    }
    CHECK(mag_flow.count == MAG_HISTORY && !strcmp(MagHistoryAt(MAG_HISTORY - 1)->text, "Satır 79") && !strcmp(MagHistoryAt(0)->text, "Satır 16"));
    CHECK(TalkHistory() && !TalkHistory() && Hold(KEY_UP, 900));
    printf("gecmis: kaydirma %d / %d\n", mag_flow.scroll, MagHistoryMost());
    CHECK(mag_flow.scroll == MagHistoryMost() && mag_flow.scroll > 60);
    Engine_Draw(&buffer);
    CHECK(AseSavePng(L"build/gecmis-kaydirma.png", pixels, 1280, 720));
    CHECK(Keys(-1, KEY_RIGHT) && mag_flow.scroll < MagHistoryMost() && Hold(KEY_DOWN, 900) && mag_flow.scroll == 0 && Keys(-1, KEY_ESCAPE) && !mag_flow.open);

    // 3) Sureli secenek: yazi bitince baslar, bitince adli secenek secilir; geri sarinca ayni; ayar iki katina cikarir, kapatir.
    CHECK(Open("@dialogue.ron") && Finish() && Keys(-1, KEY_E) && Finish() && Keys(-1, KEY_E) && !strcmp(Key_(), "soru"));
    for (int i = 0; i < 2000 && !MagPresentDone(); ++i) CHECK(mag_flow.timer_us == 0 && Steps(1));
    const i64 asked = ReplayStep();
    CHECK(Keys(-1, KEY_DOWN)); // focus baska secenekte olsa da adli olan
    Engine_Draw(&buffer);
    CHECK(AseSavePng(L"build/sureli-secenek.png", pixels, 1280, 720));
    int took = Until("sustu", 1000);
    printf("sureli: %d adim\n", took);
    CHECK(took > 140 && took < 160); // 2.5 sn = 150 adim
    const i64 chosen = ReplayStep();
    CHECK(ReplaySeek(asked) && Pump() && !strcmp(Key_(), "soru") && ReplaySeek(chosen) && Pump() && !strcmp(Key_(), "sustu"));
    CHECK(ReplayFork() && Pump() && MagHistoryAt(mag_flow.count - 2)->kind == MAG_LINE_CHOICE);
    MagOptionWrite(OPTION_TIMER, 1);
    CHECK(Open("@dialogue.ron") && Finish() && Keys(-1, KEY_E) && Finish() && Keys(-1, KEY_E) && Finish());
    took = Until("sustu", 1500);
    CHECK(took > 270 && took < 300);
    MagOptionWrite(OPTION_TIMER, 2);
    CHECK(Open("@dialogue.ron") && Finish() && Keys(-1, KEY_E) && Finish() && Keys(-1, KEY_E) && Finish());
    CHECK(Until("sustu", 1500) < 0 && !strcmp(Key_(), "soru"));
    MagOptionWrite(OPTION_TIMER, 0);

    // 4) Hizli gecme: okunmus satirlar CTRL basiliyken akar, secenekte durur; okunmamis satir ancak ayarla.
    CHECK(Open("@dialogue.ron") && !mag_flow.fresh);
    CHECK(Hold(KEY_CTRL, 40) && !strcmp(Key_(), "soru") && Hold(KEY_CTRL, 60) && !strcmp(Key_(), "soru"));
    memset(mag_flow.read, 0, sizeof(mag_flow.read));
    CHECK(Open("@dialogue.ron") && mag_flow.fresh && Hold(KEY_CTRL, 60) && !strcmp(Key_(), "ilk"));
    MagOptionWrite(OPTION_SKIP, 1);
    CHECK(Hold(KEY_CTRL, 40) && !strcmp(Key_(), "soru"));
    MagOptionWrite(OPTION_SKIP, 0);

    // 5) Kendiliginden ilerleme: ses bitmeden gecmez, secenekte durur; tusla acilip kapanir.
    CHECK(Open("@dialogue.ron") && Keys(-1, KEY_T));
    CHECK(MagKeyByName("T") == KEY_T && MagKeyByName("q") == KEY_Q && MagKeyByName("Q") == KEY_Q && MagKeyByName("4") == KEY_4); // buyuk harf rakama donmez
    CHECK(mag_options[OPTION_AUTO] == 2);
    took = Until("iki", 2000);
    CHECK(took >= 115); // 2 sn ses = 120 adim
    CHECK(Until("soru", 2000) > 60 && Steps(80) && !strcmp(Key_(), "soru"));
    CHECK(Keys(-1, KEY_T) && mag_options[OPTION_AUTO] == 0 && TalkCancel());
    CHECK(Open("@dialogue.ron") && Until("iki", 1500) < 0 && TalkCancel() && Steps(2) && !LineVoice()[0]);
    { // agiz sesin duzeyine uyar: sessiz yerde kapanir, ses calmiyorsa hece hizinda oynar (Eksikler 19)
        MnCharacter who = {0};
        strcpy_s(who.mouth, sizeof(who.mouth), "@image.agiz");
        CHECK(Open("@dialogue.ron") && LineVoice()[0]);
        MagSoundAsset* a = &mag_sounds[MagFindSound(LineVoice())];
        short* pcm = (short*)a->pcm;
        const u32 half = a->frames / 2;
        CHECK(a->pcm && !a->stream && a->channels == 1 && a->loud >= 0);
        for (u32 i = half; i < a->frames; ++i) pcm[i] = 0;
        a->loud = 0;
        CHECK(MagSoundLevel(a, 0) > 80 && MagSoundLevel(a, half + a->rate / 10) == 0 && MagSoundLevel(a, a->frames) == 0);
        int open = 0, quiet = 0;
        while (LineVoice()[0] && Steps(1)) {
            const bool shown = MagPortraitMouth(&who, 0, true, MagFlowVoiceLevel(), mag_sim_tick) != NULL;
            open += shown, quiet += !shown && LineVoice()[0];
        }
        CHECK(open >= 55 && open <= 66 && quiet >= 50 && MagFlowVoiceLevel() == -1 && TalkCancel());
        for (u32 i = half; i < a->frames; ++i) pcm[i] = pcm[i - half];
        a->loud = 0;
    }

    // 6) Kosu tusu: basili tut ya da ac/kapa.
    const f32 walk = Moved(-1, 20), run = Moved(KEY_SHIFT, 20);
    CHECK(walk > 5 && run > walk * 1.2f && Moved(-1, 20) == walk);
    MagOptionWrite(OPTION_RUN, 1);
    CHECK(Keys(-1, KEY_SHIFT) && Steps(5) && Moved(-1, 20) == run && Moved(-1, 20) == run);
    CHECK(Keys(-1, KEY_SHIFT) && Moved(-1, 20) == walk && Keys(-1, KEY_SHIFT) && Moved(-1, 20) == run);
    MagOptionWrite(OPTION_RUN, 0);
    CHECK(Moved(-1, 20) == walk);

    // 7) Otomatik kayit: yeni oyunun basinda yazmaz; oda degisince ve gorev ilerleyince yazar; listede kendi satiri vardir.
    wchar_t slot[1024];
    CHECK(MagArchivePath(slot, "auto"));
    DeleteFileW(slot);
    EdStop();
    {
        static u32 px[60 * 160];
        for (int i = 0; i < 60 * 160; ++i) px[i] = 0xFFFF0000u;
        swprintf_s(file, 1300, L"%ls\\dolap.png", folder);
        CHECK(AseSavePng(file, px, 60, 160) && EdImportImage(file, "dolap") >= 0);
    }
    CHECK(EdRegisterContent(MAG_CONTENT_ROOM, "room.bahce", "rooms/bahce.mag",
                            "MAG_LAYOUT 1\ntitle Bahçe\nwalls\nposition 0 0\nroom 1280 720 202020 200 400\nprop dolap 600 400 60 20 "
                            "D9E2EF\nsprite dolap @image.dolap\n", NULL) >= 0);
    CHECK(EdOpenProject(manifest) && EdPlay(1280, 720) && Steps(2));
    CHECK(AutoFrames(60) && GetFileAttributesW(slot) == INVALID_FILE_ATTRIBUTES);
    CHECK(GoRoom("@room.bahce") && AutoFrames(30) && GetFileAttributesW(slot) != INVALID_FILE_ATTRIBUTES && mag_autosave.writes == 1);
    CHECK(AutoFrames(200) && mag_autosave.writes == 1); // ayni odada bir kez
    CHECK(StartQuest(0) && Open("@dialogue.ron") && AutoFrames(20) && mag_autosave.writes == 1); // konusurken bekler
    CHECK(TalkCancel() && AutoFrames(20) && mag_autosave.writes == 2);
    CHECK(MagScreenLastSave() == MAG_SLOT_AUTO);
    const int garden = mag_room_id;
    EdStop();
    CHECK(EdPlay(1280, 720) && Steps(2) && mag_room_id != garden && AutoFrames(60) && mag_autosave.writes == 2); // yeni oyun eskisini ezmez
    CHECK(LoadGame("auto") && Pump() && mag_room_id == garden && Quest(0) == 1 && AutoFrames(60) && mag_autosave.writes == 2);

    // 8) Okunmus satirlar butun oynayislarda ortak (profil dosyasi).
    swprintf_s(file, 1300, L"%ls\\profil.txt", folder);
    Engine_ProfileBegin(file);
    CHECK(Open("@dialogue.ron") && Finish() && Keys(-1, KEY_E) && TalkCancel());
    Engine_ProfileEnd();
    EdStop();
    Engine_ProfileBegin(file);
    CHECK(EdPlay(1280, 720) && Steps(2) && Open("@dialogue.ron") && !mag_flow.fresh && Finish() && Keys(-1, KEY_E) && !mag_flow.fresh);
    CHECK(Finish() && Keys(-1, KEY_E) && !strcmp(Key_(), "soru") && mag_flow.fresh && TalkCancel()); // hic gorulmemisti
    Engine_ProfileEnd();

    // 9) Saydamlasma: oyuncu nesnenin arkasindayken nesne incelir, onundeyken ve uzaktayken dolu cizilir.
    CHECK(GoRoom("@room.bahce") && mag_ui_config.see_through == 35);
    const int dolap = Find("dolap");
    const MagProp* p = &mag_props[MagObjectIndex(dolap)];
    const MagImage* im = MagImageAt(p->image);
    CHECK(dolap && im && im->width == 60);
    const f32 scale = mag_pixel_scale * p->scale, foot = p->y + p->d, mid = p->x + p->w * 0.5f, high = foot - 15 * scale;
    CHECK(Set(PLAYER, X, 200) && Set(PLAYER, Y, 400) && Steps(1) && Pixel(mid, high) == 0xFF0000); // uzakta dolu
    CHECK(Set(PLAYER, X, mid - mag_player.width * 0.5f) && Set(PLAYER, Y, foot + 2) && Steps(1) && Pixel(mid, high) == 0xFF0000); // onunde dolu
    CHECK(Set(PLAYER, Y, foot - 40 * scale - mag_player.height)); // arkasinda
    const f32 body = mag_player.y + mag_player.height * 0.5f;
    const u32 seen = Pixel(mid, high), over = Pixel(mid, body);
    CHECK((seen >> 16) < 0xA0 && (seen >> 16) > 0x40); // zemin gorunur: %35 kirmizi
    CHECK((over >> 16) != 0xFF && over != seen); // oyuncu gorunur
    CHECK(AseSavePng(L"build/saydam.png", pixels, 1280, 720));
    mag_ui_config.see_through = 0;
    CHECK(Pixel(mid, high) == 0xFF0000 && Pixel(mid, body) == 0xFF0000);
    EdStop();
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {.wFunc = FO_DELETE, .pFrom = from, .fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI};
        SHFileOperationW(&op);
    }
    printf("PASS: %d checks; talk history, auto advance, skip, timed choice, line voice, run toggle, autosave.\n", checks);
    return 0;
}
