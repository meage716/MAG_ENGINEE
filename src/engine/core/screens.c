// Gorsel UI ekranlari (Asama 21.3): ekran bir veri dosyasidir (icerik turu 'ui', MAG_SCREEN 1). Oyun kodu yalniz
// Screen("@ui.pause") der; gorunum (yerlesim, tema, font, metin) editorde degisir, kod degismez. Ogeler: panel, text, image,
// button, toggle, slider, list, gauge. Dugme -> hazir eylem (close, open:@ui.x, event:Ad, set/add/toggle:GAME.x, language:kod);
// gosterge ve ayar -> oyun degeri (bind=GAME.x, HEALTH, ITEM.item.x). Metinler ceviriden (ui.ad/oge) ve {GAME.x} yer tutucularla.
// Odak: Tab/asagi-yukari, Enter/E/Bosluk etkinlestirir, sol-sag ayar; fare gezdirme ve tiklama. Esc ya da menu tusu geri.
// Listenin satiri row= kalibi ({ROW.name} {ROW.count} {ROW.title} {ROW.status} {ROW.step} {ROW.goal} {ROW.slot} {ROW.date} {ROW.time}),
// bosken yazan empty=; renkler: fill zemin, select secili/odakli, border kenar, track cubuk zemini, on/off dugme isigi.
// Eksikler 9: sayfalar (page=, action=page:N), kosullar (show=, enable=), ipucu ({TIP}), onay kutusu (confirm=), arka sahne
// (backdrop), giris animasyonu (enter), choice (secenek satiri), roll (akan yazi), izgara liste, tus atama listesi, gosterge
// bicimleri. Cizim screen_draw.c'dedir.
// Bilesen (28.4): "component true" yazan ekran dosyasi, baska ekranlara yerlestirilen bir parcadir (kart, baslik, dugme takimi).
// use AD @ui.x X Y [parent= anchor= page= show= ...] [oge.ozellik=deger ...]: bilesenin paneli ve icindekiler bu ekranin ogeleri
// olur (AD, AD_oge); yazilan ozellik yalniz bu yerde degisir, gerisi bilesen dosyasindan gelir.
enum { MAG_SCREEN_DEFS = 64, MAG_SCREEN_LIST = 512, MAG_SCREEN_ITEMS = 160, MAG_SCREEN_USES = 32, MAG_SCREEN_ROW = 320 };
enum {
    SC_PANEL,
    SC_TEXT,
    SC_IMAGE,
    SC_BUTTON,
    SC_TOGGLE,
    SC_SLIDER,
    SC_LIST,
    SC_GAUGE,
    SC_MAP, // kesfedilen odalar (21.6a)
    SC_CHOICE, // < deger >: dil, zorluk, tam ekran
    SC_ROLL, // akan yazi: jenerik
    SC_KINDS
};
enum { SG_LINE, SG_HIDDEN, SG_FULL = 4, SG_DOTS, SG_CLOCK, SG_FRAMES }; // look: gosterge
enum { SL_BOX, SL_HIDDEN, SL_PICTURE = 8 }; // look: liste
static const char* const mag_screen_kinds[SC_KINDS] = {"panel", "text",  "image", "button", "toggle", "slider",
                                                       "list",  "gauge", "map",   "choice", "roll"};
static const char* const mag_screen_anchors[9] = {"top-left", "top",         "top-right", "left",        "center",
                                                  "right",    "bottom-left", "bottom",    "bottom-right"};
typedef struct {
    int kind, parent, anchor, align, size, focus, max, rows, line, look;
    f32 x, y, w, h;
    u32 color, fill;
    char name[32], text[160], font[64], image[64], action[96], bind[64], source[64];
    u32 here, room, unknown, link; // map: bulunulan / gezilen / bilinen oda kutusu, baglanti cizgisi (0: varsayilan)
    int box; // map: kutu payi yuzde 30..100 (0: 72)
    char empty[96], row[160]; // list: bosken yazan, satir kalibi (bos: kaynagin varsayilani; | saga yaslar, \n alt satir)
    u32 select, border, track, on, off; // 0: temanin ya da motorun rengi
    int wrap; // text: 1 kutunun genisligine bolunur, ustten baslar (Eksikler 7)
    // Eksikler 9
    int page; // 0: her sayfada
    char show[64], enable[64]; // kosul: [!]BAG[islem sayi], & ile birden cok
    char active[64], marker[64], cell[64], fill_image[64]; // odaktaki dugmenin resmi, odak isareti, izgara hucresi, dolu gosterge
    char tip[96], confirm[120], yes[32], no[32];
    char options[160], values[96]; // choice: secenekler ve degerleri (|)
    char max_bind[64], filter[16]; // gostergenin en cogu bir bagdan; cantada esya grubu
    int cols, frames, notches, pulse, dir, speed; // izgara sutunu; gosterge: kare, bolme, yanip sonme yuzdesi, yon; roll: px/sn
    u32 ghost; // azalan gostergenin izi
    int use, own; // bilesenden geldi: yer (sira+1) ve o yerde degisen yazilar (MAG_SCREEN_WORDS sirasi, bit)
} MagScreenItem;
typedef struct {
    char name[32], ref[64];
    int first, count; // ogeleri: first panel, gerisi icindekiler (bilesendeki sirayla)
} MagScreenUse;
typedef struct {
    bool ok, modal, back, component;
    int uses;
    MagScreenUse use[MAG_SCREEN_USES];
    int asset, count, design_w, design_h;
    u32 panel, accent, text, dim;
    u32 button, border, select; // dugme zemini, kenar/cubuk zemini, secili ve odakli oge (0: motorun rengi)
    char id[64], font[64], error[200], backdrop[64];
    char lost[72]; // use satirinda yazilan ama bilesende artik olmayan oge
    int enter, enter_ms, pages; // enter: 1 fade, 2 rise
    MagScreenItem item[MAG_SCREEN_ITEMS];
} MagScreenDef;
static int mag_screen_pause = -1, mag_screen_map = -1;
static bool mag_quit_requested, mag_screen_ate;
static int mag_screen_pseudo; // pseudo: editor onizlemesi, metin +%
static int mag_screen_level = -1; // cizilen ya da islenen ekranin yigindaki sirasi (screen_draw.c)
static int mag_screen_sample_page = 1; // editorun tuvalinde gosterilen sayfa
static int mag_screen_empty = -1; // editorun tuvali: bu liste bos gosterilir (bosken yazani duzenlerken); oyunda hep -1
#include "screen_parse.c" // dosyanin okunmasi: MagScreenParse, MagScreenDefOf
// Deger baglari: GAME.ad (bayrak 0/1 ya da deger), HEALTH, ITEM.item.x.
// ABILITY.ad: hakkin doluluk yuzdesi (gosterge); ABILITY.ad.charges hak sayisi; ABILITY.ad.time kalan saniye (yukari yuvarli).
static i64 MagScreenAbility(const char* bind) {
    char name[64];
    strncpy_s(name, sizeof(name), bind, _TRUNCATE);
    char* dot = strchr(name, '.');
    if (dot) *dot++ = 0;
    int id = MagAbilityByName(name);
    if (id < 0) return 0;
    if (dot && !strcmp(dot, "charges")) return AbilityCharges(id);
    int ms = AbilityTime(id);
    if (dot && !strcmp(dot, "time")) return (ms + 999) / 1000;
    if (mag_hero.ability[id].off) return 0;
    f32 all = MagAbilityCooldown(&mag_project.abilities[id]) * 1000.0f;
    return AbilityCharges(id) || all <= 0 ? 100 : (i64)(100.0f - 100.0f * fminf(1, (f32)ms / all));
}
static i64 MagScreenPercent(i64 v, i64 most) {
    return most > 0 ? (v < 0 ? 0 : v >= most ? 100 : (v * 100 + most - 1) / most) : 0;
}
// Suren boss dovusu: ilk canli boss (nesne sirasi) ya da -1.
static int MagScreenBoss(void) {
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_enemies[i].boss && MagEnemyLife(mag_objects[i].handle) > 0) return i;
    return -1;
}
// Kayit yuvalari 1..9; MAG_SLOT_AUTO oyunun kendi yazdigi (ayar autosave, recovery.c): listede en ustte, oyuncu ustune yazamaz.
enum { MAG_SLOT_AUTO = 10 };
static void MagSlotName(int slot, char out[16]) {
    if (slot == MAG_SLOT_AUTO)
        strcpy_s(out, 16, "auto");
    else
        sprintf_s(out, 16, "slot%d", slot);
}
static bool MagScreenSaved(int slot) { // yuvada kayit var mi
    wchar_t path[1024];
    char name[16];
    MagSlotName(slot, name);
    return MagArchivePath(path, name) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
static int MagScreenLastSave(void) { // en son yazilan yuva; 0 yok
    int best = 0;
    uint64_t newest = 0;
    for (int slot = 1; slot <= MAG_SLOT_AUTO; ++slot) {
        wchar_t path[1024];
        char name[16];
        WIN32_FILE_ATTRIBUTE_DATA a;
        MagSlotName(slot, name);
        if (!MagArchivePath(path, name) || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) continue;
        const uint64_t t = (uint64_t)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime;
        if (t > newest) newest = t, best = slot;
    }
    return best;
}
static int MagScreenPage(void) { // cizilen/islenen ekranin sayfasi
    const int level = mag_screen_level;
    if (level >= 0) return mag_screen.page[level] > 0 ? mag_screen.page[level] : 1;
    return mag_screen_sample ? mag_screen_sample_page : 1;
}
static i64 MagScreenRead(const char* bind) {
    if (!strcmp(bind, "HEALTH")) return MagHealth();
    if (!strcmp(bind, "HEALTH.max")) return mag_max_health;
    if (!strcmp(bind, "HEALTH.percent")) return MagScreenPercent(MagHealth(), mag_max_health);
    if (!strcmp(bind, "STAMINA")) return (i64)mag_stamina;
    if (!strcmp(bind, "STAMINA.max")) return mag_max_stamina;
    if (!strcmp(bind, "STAMINA.percent")) return MagScreenPercent((i64)mag_stamina, mag_max_stamina);
    if (!strncmp(bind, "BOSS", 4)) {
        const int i = MagScreenBoss();
        if (i < 0) return 0;
        if (!bind[4]) return 1;
        const int handle = mag_objects[i].handle;
        return !strcmp(bind + 5, "life")    ? MagEnemyLife(handle)
               : !strcmp(bind + 5, "max")   ? mag_enemies[i].maximum
               : !strcmp(bind + 5, "phase") ? MagEnemyPhase(handle)
                                            : MagScreenPercent(MagEnemyLife(handle), mag_enemies[i].maximum);
    }
    if (!strcmp(bind, "SAVES")) {
        int n = 0;
        for (int slot = 1; slot <= MAG_SLOT_AUTO; ++slot) n += MagScreenSaved(slot);
        return n;
    }
    if (!strcmp(bind, "AWARDS")) return mag_screen_sample ? 1 : MagAwardCount(); // basarimlar (Eksikler 19)
    if (!strcmp(bind, "AWARDS.max")) return mag_screen_sample ? 3 : mag_project.award_count;
    if (!strncmp(bind, "AWARD.", 6)) return Awarded(bind + 6);
    if (!strncmp(bind, "COMPANION.", 10)) return Companion(bind + 10); // 1 yanimda, 2 bekliyor, -1 oldu (Eksikler 19)
    if (!strcmp(bind, "PLAYTIME")) return (mag_tale.total_steps + mag_tale.steps) / 3600; // butun oynanislar, dakika
    if (!strcmp(bind, "SELECTED")) return mag_screen.item >= 0 && ItemCount(mag_screen.item) > 0;
    if (!strcmp(bind, "PAGE")) return MagScreenPage();
    if (!strcmp(bind, "FLOOR")) return MagKitFloor(mag_screen.floor);
    if (!strncmp(bind, "OPTION.", 7)) return MagOptionRead(MagOptionByName(bind + 7));
    if (!strncmp(bind, "COUNT.", 6)) return MagCountRead(MagCountByName(bind + 6));
    if (!strncmp(bind, "STAT.", 5)) {
        char name[40];
        strncpy_s(name, sizeof(name), bind + 5, _TRUNCATE);
        char* dot =
            strchr(name, '.'); // .base guclenmesiz, .changed guclenme -1/0/1; .start oyunun basindaki, .grown ona gore -1/0/1
        if (dot) *dot++ = 0;
        const int id = MagStatByName(name);
        if (id < 0) return 0;
        const f32 now = Stat(PLAYER, MAG_STAT_BASE + id), base = Get(PLAYER, MAG_STAT_BASE + id);
        if (dot && !strcmp(dot, "changed")) return now > base + 0.01f ? 1 : now < base - 0.01f ? -1 : 0;
        if (dot && (!strcmp(dot, "start") || !strcmp(dot, "grown"))) {
            const f32 start = mag_project.stats[id].start;
            return dot[0] == 's' ? (i64)floorf(start + 0.5f) : base > start + 0.01f ? 1 : base < start - 0.01f ? -1 : 0;
        }
        return (i64)floorf((dot ? base : now) + 0.5f);
    }
    if (!strncmp(bind, "ABILITY.", 8)) return MagScreenAbility(bind + 8);
    if (!strcmp(bind, "REGION")) return RegionLevel(REGION_HERE); // bulunulan bolgenin duzeyi
    if (!strncmp(bind, "REGION.", 7)) { // REGION.x: duzey; .value .max .percent .here
        char name[40];
        strncpy_s(name, sizeof(name), bind + 7, _TRUNCATE);
        char* dot = strchr(name, '.');
        if (dot) *dot++ = 0;
        const int id = MagRegionByName(name);
        if (id < 0) return 0;
        const MagRegionDef* d = &mag_project.regions[id];
        if (!dot) return RegionLevel(id);
        return !strcmp(dot, "value")     ? MagValue(d->value)
               : !strcmp(dot, "max")     ? d->maximum
               : !strcmp(dot, "percent") ? MagValue(d->value) * 100 / d->maximum
               : !strcmp(dot, "here")    ? RoomRegion() == id
                                         : 0;
    }
    if (!strcmp(bind, "TEXTSPEED")) return mag_present.cps;
    if (!strcmp(bind, "UISCALE")) return UIScaleLevel();
    if (!strncmp(bind, "VOLUME.", 7)) {
        for (int i = 0; i < 4; ++i)
            if (!strcmp(bind + 7, mag_screen_buses[i])) return AudioLevel(i);
        return 0;
    }
    if (!strncmp(bind, "ITEM.", 5)) {
        int item = MagContentOrdinal(bind + 5, MAG_CONTENT_ITEM);
        return item >= 0 ? ItemCount(item) : 0;
    }
    if (!strncmp(bind, "ROOM.", 5) || !strncmp(bind, "VISITED.", 8)) { // ROOM.room.x: oyuncu simdi o odada (Eksikler 13)
        const int room = MagContentOrdinal(strchr(bind, '.') + 1, MAG_CONTENT_ROOM);
        return room < 0 ? 0 : bind[0] == 'R' ? Here() == MAG_ROOM_BASE - room : RoomVisited(MAG_ROOM_BASE - room);
    }
    if (!strncmp(bind, "QUEST.",
                 6)) { // QUEST.quest.x: 0 baslamadi, 1 suruyor, 2 bitti, 3 basarisiz; .active .done .failed 0/1; .step
        char key[64];
        const int part = MagScreenQuestPart(bind + 6, key, sizeof(key));
        for (int i = 0; i < MN_QUESTS; ++i)
            if (mag_narrative_def.quests[i].defined && !strcmp(mag_narrative_def.quests[i].key, key)) {
                const int v = part == 4 ? QuestStep(i) : Quest(i);
                return v < 0 ? 0 : part >= 1 && part <= 3 ? v == part : v;
            }
        return 0;
    }
    if (!strncmp(bind, "GAME.", 5)) {
        int id = MagGameValueId(bind + 5);
        return id < 0 ? 0 : id < MAG_STATE_LIMIT ? (MagFlag(id) ? 1 : 0) : MagValue(id - MAG_STATE_LIMIT);
    }
    return 0;
}
static void MagScreenWrite(const char* bind, i64 value) {
    if (!strcmp(bind, "TEXTSPEED")) {
        (void)TextSpeed((int)(value < 0 ? 0 : value > 1000 ? 1000 : value));
        return;
    }
    if (!strcmp(bind, "UISCALE")) {
        (void)UIScale((int)(value < 75 ? 75 : value > 200 ? 200 : value));
        return;
    }
    if (!strncmp(bind, "VOLUME.", 7)) {
        for (int i = 0; i < 4; ++i)
            if (!strcmp(bind + 7, mag_screen_buses[i])) (void)Volume(i, (int)(value < 0 ? 0 : value > 100 ? 100 : value));
        return;
    }
    if (!strncmp(bind, "OPTION.", 7)) {
        MagOptionWrite(MagOptionByName(bind + 7), (int)(value < 0 ? 0 : value > 1000 ? 1000 : value));
        return;
    }
    if (strncmp(bind, "GAME.", 5)) return;
    int id = MagGameValueId(bind + 5);
    if (id < 0) return;
    if (id < MAG_STATE_LIMIT)
        (void)MagSetFlag(id, value != 0);
    else
        (void)MagSetValue(id - MAG_STATE_LIMIT, value);
}
// Metin: ceviri (ui.ad/oge) ve yer tutucular: {GAME.x} {HEALTH} {ITEM.x} {VOLUME.x} sayi; {SELECTED.name|description|count}
// (listede secili esya), {QUEST.title|status|step|goal|about} (secili gorev), {GOAL} / {GOAL.quest.x} (simdiki hedef), {SLOT.number} (secili kayit yuvasi). Editor onizlemesi metni uzatabilir.
static const char* MagQuestStatusText(int status) {
    static const MagMessage m[4] = {MSG_QUEST_NONE, MSG_QUEST_ACTIVE, MSG_QUEST_DONE, MSG_QUEST_FAILED};
    return MagText(m[status < 0 || status > 3 ? 0 : status]);
}
static const char* MagQuestTitle(int q) {
    if (q < 0 || q >= MN_QUESTS || !mag_narrative.enabled || !mag_narrative_def.quests[q].defined) return "";
    char id[96];
    sprintf_s(id, sizeof(id), "%s/title", mag_narrative_def.quests[q].key);
    return MagTr(id, mag_narrative_def.quests[q].title);
}
// Ornek degerler (editorun tuvali): secili esya, secili gorev ve bildirim oyundaki gibi gorunsun.
static const char* const mag_screen_sample_quests[3] = {"Kayıp anahtar", "Eski mektup", "Bodrumdaki ses"};
static const char* const mag_screen_sample_goals[3] = {"Çekmecede anahtarı ara.", "Mektubu Ron'a götür.", "Bodruma in."};
static const char* const mag_screen_sample_notes[3] = {"Kapı bu sabah açıktı. Ben kilitlemiştim.", "Yağmur üç gündür dinmedi.",
                                                       "Mektup masada duruyor."};
static const char* const mag_screen_sample_awards[3][2] = {
    {"İlk adım", "Evden çık."}, {"Meraklı", "On eşyayı incele."}, {"", ""}};
static const char* MagScreenSampleItem(int i) { // projenin esyalari; yoksa ornek adlar
    static const char* const names[3] = {"Anahtar", "Mektup", "Fener"};
    int k = 0;
    for (int a = 0; a < mag_project.count; ++a)
        if (mag_project.entries[a].type == MAG_CONTENT_ITEM && k++ == i) {
            const char* name = i < MAG_ITEM_LIMIT && mag_items[i].defined ? MagItemText(i, false) : "";
            return name[0] ? name : mag_project.entries[a].id + 5;
        }
    return k ? NULL : i < 3 ? names[i] : NULL;
}
static bool MagScreenSampleWord(const char* bind, char* out, size_t cap) {
    if (!strcmp(bind, "QUEST.title")) return strcpy_s(out, cap, mag_screen_sample_quests[0]) == 0;
    if (!strcmp(bind, "QUEST.status")) return strncpy_s(out, cap, MagText(MSG_QUEST_ACTIVE), _TRUNCATE) == 0;
    if (!strcmp(bind, "QUEST.step")) return snprintf(out, cap, MagText(MSG_QUEST_STEP), 1, 3) > 0;
    if (!strcmp(bind, "QUEST.goal") || !strncmp(bind, "GOAL", 4)) return strcpy_s(out, cap, mag_screen_sample_goals[0]) == 0;
    if (!strcmp(bind, "QUEST.about")) return strcpy_s(out, cap, "Görevin özeti burada yazar.") == 0;
    if (!strcmp(bind, "SELECTED.name")) return strncpy_s(out, cap, MagScreenSampleItem(0), _TRUNCATE) == 0;
    if (!strcmp(bind, "SELECTED.description")) return strcpy_s(out, cap, "Seçili eşyanın açıklaması burada yazar.") == 0;
    if (!strcmp(bind, "SELECTED.count")) return strcpy_s(out, cap, "2") == 0;
    if (!strcmp(bind, "KIT.note")) return snprintf(out, cap, MagText(MSG_COMBINED), MagScreenSampleItem(0)) > 0;
    if (!strcmp(bind, "NOTE.text") || !strcmp(bind, "JOURNAL")) return strcpy_s(out, cap, mag_screen_sample_notes[0]) == 0;
    if (!strcmp(bind, "TIP")) return strcpy_s(out, cap, "Odaktaki öğenin ipucu burada yazar.") == 0;
    if (!strcmp(bind, "BOSS.name")) return strcpy_s(out, cap, "Boss") == 0;
    if (!strcmp(bind, "SLOT.room")) return strcpy_s(out, cap, "Eski ofis") == 0;
    if (!strcmp(bind, "SLOT.play")) return strcpy_s(out, cap, "1:07") == 0;
    if (!strcmp(bind, "SLOT.date")) return strcpy_s(out, cap, "14.03.2026") == 0;
    if (!strcmp(bind, "SLOT.time")) return strcpy_s(out, cap, "21:40") == 0;
    if (!strcmp(bind, "SLOT.note")) return strcpy_s(out, cap, mag_screen_sample_notes[0]) == 0;
    return false;
}
static const char* MagScreenPart(const MagScreenDef* d, const MagScreenItem* it, const char* part, const char* own);
static const char* MagScreenTip(void); // odaktaki ogenin ipucu
static bool MagSlotInfo(int slot);
static bool MagScreenRowWord(const char* bind, char* out, size_t cap);
static const char* MagKitFloorName(const char* floors, int offset, char* out, size_t cap);
static void MagPretty(const char* name, char* out, size_t cap) { // eski_dost -> Eski dost
    MagUTF8Copy(out, cap, name);
    for (char* c = out; *c; ++c)
        if (*c == '_') *c = ' ';
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 32);
}
static const char* MagScreenBossName(char* out, size_t cap) { // ceviri boss/<nesne>, yoksa nesnenin adi
    const int i = MagScreenBoss();
    out[0] = 0;
    for (int k = 0; i >= 0 && k < mag_layout_count; ++k)
        if (mag_layout_handles[k] == mag_objects[i].handle) {
            char key[48], pretty[40];
            sprintf_s(key, sizeof(key), "boss/%.40s", mag_layout_names[k]);
            MagPretty(mag_layout_names[k], pretty, sizeof(pretty));
            MagUTF8Copy(out, cap, MagTr(key, pretty));
            break;
        }
    return out;
}
static bool MagScreenWord(const char* bind, char* out, size_t cap) {
    int item = mag_screen.item, q = mag_screen.quest;
    if (mag_screen_sample && MagScreenSampleWord(bind, out, cap)) return true;
    if (!strcmp(bind, "SELECTED.name")) {
        MagTextCut(out, cap, item >= 0 && ItemCount(item) > 0 ? MagItemText(item, false) : "");
        return true;
    }
    if (!strcmp(bind, "SELECTED.description")) {
        MagTextCut(out, cap, item >= 0 && ItemCount(item) > 0 ? MagItemText(item, true) : "");
        return true;
    }
    if (!strcmp(bind, "SELECTED.count")) {
        sprintf_s(out, cap, "%d", item >= 0 ? ItemCount(item) : 0);
        return true;
    }
    if (!strcmp(bind, "QUEST.title")) {
        MagTextCut(out, cap, MagQuestTitle(q));
        return true;
    }
    if (!strcmp(bind, "QUEST.status")) {
        strcpy_s(out, cap, q >= 0 ? MagQuestStatusText(Quest(q)) : "");
        return true;
    }
    if (!strcmp(bind, "QUEST.step")) {
        if (q >= 0 && mag_narrative.enabled && mag_narrative_def.quests[q].defined)
            (void)snprintf(out, cap, MagText(MSG_QUEST_STEP), QuestStep(q), mag_narrative_def.quests[q].steps);
        else
            out[0] = 0;
        return true;
    }
    // Gorevin yazilari: secili gorevin hedefi ve ozeti; {GOAL} en son degisen suren gorevin hedefi, {GOAL.quest.x} o gorevinki.
    if (!strcmp(bind, "QUEST.goal") || !strcmp(bind, "QUEST.about") || !strcmp(bind, "GOAL") ||
        !strncmp(bind, "GOAL.quest.", 11)) {
        int id = bind[0] == 'Q' ? q : -1;
        if (bind[4] == '.')
            for (int k = 0; k < MN_QUESTS && id < 0 && mag_narrative.enabled; ++k)
                if (mag_narrative_def.quests[k].defined && !strcmp(mag_narrative_def.quests[k].key, bind + 5)) id = k;
        const bool any = !strcmp(bind, "GOAL");
        MagTextCut(out, cap, !strcmp(bind, "QUEST.about") ? MagQuestText(id, 0) : id >= 0 || any ? QuestGoal(id) : "");
        return true;
    }
    // Defter (Eksikler 7): secili not, defterin simdiki satiri, bir diyalogun simdi soyleyecegi.
    if (!strcmp(bind, "NOTE.text") || !strcmp(bind, "JOURNAL") || !strncmp(bind, "LINE.dialogue.", 14)) {
        char ref[72];
        sprintf_s(ref, sizeof(ref), "@%.68s", bind + 5);
        const char* text = bind[0] == 'N' ? JournalNote(mag_screen.note) : bind[0] == 'J' ? MagJournalLine() : DialogueLine(ref);
        MagUTF8Copy(out, cap, MagExpandPlain(text));
        return true;
    }
    if (!strcmp(bind, "TIP")) {
        MagUTF8Copy(out, cap, MagExpandPlain(MagScreenTip()));
        return true;
    }
    if (!strcmp(bind, "BOSS.name")) {
        (void)MagScreenBossName(out, cap);
        return true;
    }
    if (!strcmp(bind, "FLOOR.name")) {
        const MagScreenDef* d = mag_screen_level >= 0 ? MagScreenDefOf(mag_screen.asset[mag_screen_level]) : NULL;
        const char* floors = "";
        for (int i = 0; d && i < d->count; ++i)
            if (d->item[i].kind == SC_MAP && d->item[i].options[0])
                floors = MagScreenPart(d, &d->item[i], "options", d->item[i].options);
        (void)MagKitFloorName(floors, mag_screen.floor, out, cap);
        return true;
    }
    if (!strncmp(bind, "SLOT.", 5) && strcmp(bind, "SLOT.number")) { // secili kaydin karti
        char row[40];
        sprintf_s(row, sizeof(row), "ROW.%.30s", bind + 5);
        (void)MagSlotInfo(mag_screen.slot);
        return MagScreenRowWord(row, out, cap);
    }
    if (!strcmp(bind, "SLOT.number")) {
        sprintf_s(out, cap, "%d", mag_screen.slot);
        return true;
    }
    if (MagKitWord(bind, out, cap)) return true; // {KIT.note} {COMBINE.first} (21.6a)
    if (MagScreenBind(bind) && bind[0]) {
        sprintf_s(out, cap, "%lld", (long long)MagScreenRead(bind));
        return true;
    }
    return false;
}
// Yer tutuculari acar: src icindeki {AD} -> MagScreenWord ya da (row verildiyse) satirin degerleri.
typedef bool (*MagScreenWordFn)(const char* bind, char* out, size_t cap);
static void MagScreenExpand(const char* src, MagScreenWordFn row_word, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    for (const char* p = src; *p && at + 1 < cap;) {
        if (*p == '{' && p[1] != '{') {
            const char* close = strchr(p, '}');
            if (close && close - p < 70) {
                char bind[72], word[2100];
                memcpy(bind, p + 1, (size_t)(close - p - 1));
                bind[close - p - 1] = 0;
                if ((row_word && row_word(bind, word, sizeof(word))) || MagScreenWord(bind, word, sizeof(word))) {
                    size_t n = strlen(word);
                    if (n > cap - 1 - at) n = cap - 1 - at;
                    memcpy(out + at, word, n);
                    at += n;
                    out[at] = 0;
                    p = close + 1;
                    continue;
                }
            }
        }
        out[at++] = *p++;
        out[at] = 0;
    }
}
// Cevirinin anahtari: ui.ad/oge[/parca]. Bilesenden gelen ve degistirilmemis yazi bilesenin anahtariyla bir kez cevrilir.
static const char* const mag_screen_parts[8] = {"", "/empty", "/row", "/tip", "/confirm", "/yes", "/no", "/options"};
static void MagScreenKey(const MagScreenDef* d, const MagScreenItem* it, int part, char* key, size_t cap) {
    if (it->use > 0 && it->use <= d->uses && !(it->own >> part & 1)) {
        const MagScreenUse* u = &d->use[it->use - 1];
        const size_t n = strlen(u->name);
        if (it->name[n] == '_') {
            sprintf_s(key, cap, "%s/%s%s", u->ref + 1, it->name + n + 1, mag_screen_parts[part]);
            return;
        }
    }
    sprintf_s(key, cap, "%s/%s%s", d->id, it->name, mag_screen_parts[part]);
}
static const char* MagScreenText(const MagScreenDef* d, const MagScreenItem* it, char* out, size_t cap) {
    char key[112];
    MagScreenKey(d, it, 0, key, sizeof(key));
    MagScreenExpand(MagExpandPlain(MagTr(key, it->text)), NULL, out, cap); // {key use} de yazilir (Eksikler 7)
    if (mag_screen_pseudo > 0 && out[0]) {
        size_t n = strlen(out), extra = n * (size_t)mag_screen_pseudo / 100, at = n;
        for (size_t i = 0; i < extra && at + 1 < cap; ++i) out[at++] = '~';
        out[at] = 0;
    }
    return out;
}
static int MagScreenFont(const MagScreenDef* d, const MagScreenItem* it) {
    const char* ref = it->font[0] ? it->font : d->font;
    int f = ref[0] ? MagFontFind(ref) : MagFontCurrent();
    return f < 0 ? 0 : f;
}
// Tasarim cozunurlugu gorunume sigdirilir (ortalanir); oge kutusu ebeveynine gore ankrajla.
typedef struct {
    f32 x, y, w, h, s;
} MagScreenRect;
static MagScreenRect MagScreenView(const MagScreenDef* d, f32 vw, f32 vh) {
    MagScreenRect r;
    r.s = fminf(vw / (f32)d->design_w, vh / (f32)d->design_h);
    r.w = (f32)d->design_w * r.s;
    r.h = (f32)d->design_h * r.s;
    r.x = (vw - r.w) * 0.5f;
    r.y = (vh - r.h) * 0.5f;
    return r;
}
static MagScreenRect MagScreenBox(const MagScreenDef* d, int index, MagScreenRect view) {
    const MagScreenItem* it = &d->item[index];
    MagScreenRect p = it->parent >= 0 ? MagScreenBox(d, it->parent, view) : view;
    MagScreenRect r;
    r.s = view.s;
    f32 ax = (f32)(it->anchor % 3) * 0.5f, ay = (f32)(it->anchor / 3) * 0.5f;
    r.w = it->w * view.s;
    r.h = it->h * view.s;
    r.x = p.x + ax * (p.w - r.w) + it->x * view.s;
    r.y = p.y + ay * (p.h - r.h) + it->y * view.s;
    return r;
}
static bool MagScreenFocusable(const MagScreenItem* it) {
    return it->kind == SC_BUTTON || it->kind == SC_TOGGLE || it->kind == SC_SLIDER || it->kind == SC_LIST ||
           it->kind == SC_CHOICE;
}
// Oge bu sayfada ve kosulu tutuyor mu (paneli gizliyse kendisi de gizli). Editorun tuvali kosula bakmaz.
static bool MagScreenSeen(const MagScreenDef* d, int i, int page) {
    for (; i >= 0; i = d->item[i].parent) {
        const MagScreenItem* it = &d->item[i];
        bool yes = true;
        if (it->page && it->page != page) return false;
        if (it->show[0] && !mag_screen_sample && (!MagScreenCond(it->show, &yes) || !yes)) return false;
    }
    return true;
}
// Bos yuvayi yukleyen dugme de soluktur (eskiden ekran kapanip "SAVE NOT FOUND" hatasi cikiyordu; bot buldu).
static bool MagScreenLoads(const MagScreenItem* it) {
    if (strncmp(it->action, "load:", 5) || mag_screen_sample) return true;
    const char* a = it->action + 5;
    const int slot = !strcmp(a, "selected") ? mag_screen.slot : !strcmp(a, "last") ? MagScreenLastSave() : atoi(a);
    return slot > 0 && MagScreenSaved(slot);
}
static bool MagScreenLive(const MagScreenDef* d, int i) { // enable=: tutmuyorsa soluk ve secilemez
    if (!MagScreenLoads(&d->item[i])) return false;
    for (; i >= 0; i = d->item[i].parent) {
        bool yes = true;
        if (d->item[i].enable[0] && !mag_screen_sample && (!MagScreenCond(d->item[i].enable, &yes) || !yes)) return false;
    }
    return true;
}
static bool MagScreenHere(const MagScreenItem* it, int page) { // sekme dugmesi: acik olan sayfa
    int to;
    return !strncmp(it->action, "page:", 5) && MagScreenNumber(it->action + 5, 1, 20, &to) && to == page;
}
static int MagScreenListSlot(const MagScreenDef* d, int index) { // ekrandaki kacinci liste (secim ve kaydirma her listenin)
    int k = 0;
    for (int i = 0; i < index; ++i) k += d->item[i].kind == SC_LIST;
    return k < MAG_SCREEN_LISTS ? k : MAG_SCREEN_LISTS - 1;
}
// Liste satirlari ve her satirin kimligi (esya, gorev, kayit yuvasi; metin listesinde sira). Satirin yazisi row= kalibindan:
// kalipta {ROW.x} o satirin degeri; kalip yoksa kaynagin varsayilani.
static struct { // yazilmakta olan satir
    char name[256], status[96], step[96], date[32], time[16];
    int count;
    char room[64], play[24], note[200], key[48]; // kayit karti ve tus listesi (Eksikler 9)
    char goal[MN_QUEST_TEXT];
} mag_screen_line;
static bool MagScreenRowWord(const char* bind, char* out, size_t cap) {
    if (strncmp(bind, "ROW.", 4)) return false;
    const char* w = bind + 4;
    const char* v = !strcmp(w, "name") || !strcmp(w, "title") || !strcmp(w, "slot") ? mag_screen_line.name
                    : !strcmp(w, "status")                                          ? mag_screen_line.status
                    : !strcmp(w, "step")                                            ? mag_screen_line.step
                    : !strcmp(w, "goal")                                            ? mag_screen_line.goal
                    : !strcmp(w, "date")                                            ? mag_screen_line.date
                    : !strcmp(w, "time")                                            ? mag_screen_line.time
                    : !strcmp(w, "room")                                            ? mag_screen_line.room
                    : !strcmp(w, "play")                                            ? mag_screen_line.play
                    : !strcmp(w, "note") || !strcmp(w, "about")                     ? mag_screen_line.note
                    : !strcmp(w, "key")                                             ? mag_screen_line.key
                                                                                    : NULL;
    if (!strcmp(w, "count")) return snprintf(out, cap, "%d", mag_screen_line.count) > 0;
    if (!v) return false;
    strncpy_s(out, cap, v, _TRUNCATE);
    return true;
}
static const char* MagScreenRowDefault(const char* source) {
    return !strcmp(source, "quests")   ? "{ROW.title} - {ROW.status}"
           : !strcmp(source, "saves")  ? "{ROW.slot} - {ROW.date} {ROW.time}"
           : !strcmp(source, "keys")   ? "{ROW.name}|{ROW.key}"
           : !strcmp(source, "awards") ? "{ROW.name} - {ROW.status}"
                                       : "{ROW.name}";
}
// Bosken yazan: ogenin empty= yazisi (ceviri ui.ad/oge/empty), yoksa kaynagin motor yazisi.
static MagMessage MagScreenEmptyMessage(const char* source) {
    return !strcmp(source, "inventory") ? MSG_INV_EMPTY : !strcmp(source, "quests") ? MSG_QUESTS_EMPTY : MSG_LIST_EMPTY;
}
static const char* MagScreenPart(const MagScreenDef* d, const MagScreenItem* it, const char* part, const char* own) {
    char key[128];
    if (!d) return own;
    int k = 1;
    while (k < 7 && strcmp(mag_screen_parts[k] + 1, part)) ++k;
    MagScreenKey(d, it, k, key, sizeof(key));
    return MagTr(key, own);
}
static void MagScreenRowText(const MagScreenDef* d, const MagScreenItem* it, char out[MAG_SCREEN_ROW]) {
    char text[MAG_SCREEN_ROW * 2], pattern[256];
    MagUTF8Copy(pattern, sizeof(pattern), it->row[0] ? MagScreenPart(d, it, "row", it->row) : MagScreenRowDefault(it->source));
    char* w = pattern;
    for (const char* c = pattern; *c; ++c) // | saga yaslar, \n alt satir
        if (*c == '|')
            *w++ = '\t';
        else if (c[0] == '\\' && c[1] == 'n')
            *w++ = '\n', ++c;
        else
            *w++ = *c;
    *w = 0;
    MagScreenExpand(pattern, MagScreenRowWord, text, sizeof(text));
    size_t n = strlen(text);
    while (n && (text[n - 1] == ' ' || text[n - 1] == '\n')) text[--n] = 0; // bos yuvada saat yok
    MagUTF8Copy(out, MAG_SCREEN_ROW, text);
}
static bool MagSlotInfo(int slot) { // yuvanin adi, tarihi, saati (bos yuvada tarih yerine MSG_SLOT_EMPTY)
    wchar_t path[1024];
    char name[16];
    MagSlotName(slot, name);
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (slot == MAG_SLOT_AUTO)
        strncpy_s(mag_screen_line.name, sizeof(mag_screen_line.name), MagText(MSG_SLOT_AUTO), _TRUNCATE);
    else
        (void)snprintf(mag_screen_line.name, sizeof(mag_screen_line.name), MagText(MSG_SLOT), slot);
    mag_screen_line.count = slot;
    mag_screen_line.room[0] = mag_screen_line.play[0] = mag_screen_line.note[0] = 0;
    if (mag_screen_sample ? slot > 1 : !MagArchivePath(path, name) || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) {
        strncpy_s(mag_screen_line.date, sizeof(mag_screen_line.date), MagText(MSG_SLOT_EMPTY), _TRUNCATE);
        mag_screen_line.time[0] = 0;
        return false;
    }
    SYSTEMTIME t = {.wDay = 14, .wMonth = 3, .wYear = 2026, .wHour = 21, .wMinute = 40};
    if (!mag_screen_sample) {
        FILETIME local;
        FileTimeToLocalFileTime(&a.ftLastWriteTime, &local);
        FileTimeToSystemTime(&local, &t);
    }
    sprintf_s(mag_screen_line.date, sizeof(mag_screen_line.date), "%02d.%02d.%04d", t.wDay, t.wMonth, t.wYear);
    sprintf_s(mag_screen_line.time, sizeof(mag_screen_line.time), "%02d:%02d", t.wHour, t.wMinute);
    if (mag_screen_sample) {
        strcpy_s(mag_screen_line.room, sizeof(mag_screen_line.room), "Eski ofis");
        strcpy_s(mag_screen_line.play, sizeof(mag_screen_line.play), "1:07");
        strcpy_s(mag_screen_line.note, sizeof(mag_screen_line.note), mag_screen_sample_notes[0]);
    } else {
        const MagSaveInfo* info = MagSaveInfoOf(name);
        if (info) {
            strcpy_s(mag_screen_line.room, sizeof(mag_screen_line.room), info->room);
            strcpy_s(mag_screen_line.note, sizeof(mag_screen_line.note), info->note);
            MagPlayText(info->steps, mag_screen_line.play, sizeof(mag_screen_line.play));
        }
    }
    return true;
}
static int MagScreenSlotPicture(int slot) {
    char name[16];
    MagSlotName(slot, name);
    const MagSaveInfo* info = mag_screen_sample ? NULL : MagSaveInfoOf(name);
    return info ? info->shot : -1;
}
static int MagScreenRowPicture(const MagScreenItem* it, int id) { // look=picture ve izgara: satirin resmi
    if (!strcmp(it->source, "saves")) return MagScreenSlotPicture(id);
    if (!strcmp(it->source, "inventory") && id >= 0 && id < MAG_ITEM_LIMIT && mag_items[id].defined) return mag_items[id].image;
    if (!strcmp(it->source, "awards") && !mag_screen_sample && id >= 0 && id < mag_project.award_count && mag_awards.earned[id] &&
        mag_project.awards[id].image[0])
        return MagLoadImage(mag_project.awards[id].image);
    return -1;
}
static bool MagScreenItemIn(const char* filter, int item) { // cantanin filtresi
    if (!filter[0]) return true;
    if (!strcmp(filter, "document")) return mag_item_extra[item].pages > 0;
    if (!strcmp(filter, "weapon")) return mag_items[item].weapon > 0;
    return mag_items[item].group == (!strcmp(filter, "key")          ? ITEM_KEY
                                     : !strcmp(filter, "consumable") ? ITEM_CONSUMABLE
                                     : !strcmp(filter, "quest")      ? ITEM_QUEST
                                                                     : ITEM_GENERAL);
}
// Tus listesi: dokuz temel is ve yeteneklerin tuslari. Satirin kimligi eylem sirasidir (INPUT_LEFT'ten).
static bool MagScreenKeyRow(int slot) {
    static const MagMessage words[9] = {MSG_ACT_LEFT, MSG_ACT_RIGHT,  MSG_ACT_UP,    MSG_ACT_DOWN, MSG_ACT_RUN,
                                        MSG_ACT_USE,  MSG_ACT_ATTACK, MSG_ACT_DODGE, MSG_ACT_MENU};
    char* name = mag_screen_line.name;
    if (slot < 9)
        MagUTF8Copy(name, sizeof(mag_screen_line.name), MagText(words[slot]));
    else {
        const int a = slot - MAG_ABILITY_SLOT;
        if (a < 0 || a >= mag_project.ability_count) return false;
        char key[64], pretty[64];
        sprintf_s(key, sizeof(key), "ability/%.40s", mag_project.abilities[a].name);
        MagPretty(mag_project.abilities[a].name, pretty, sizeof(pretty));
        MagUTF8Copy(name, sizeof(mag_screen_line.name), MagTr(key, pretty));
    }
    const int bound = BoundKey(INPUT_LEFT + slot);
    const bool waiting = !mag_screen_sample && mag_screen.wait_key == slot + 1;
    MagUTF8Copy(mag_screen_line.key, sizeof(mag_screen_line.key),
                waiting      ? MagText(MSG_KEY_WAIT)
                : bound >= 0 ? MagKeyWord(bound) // tus atama listesi hep klavyenin adini yazar

                             : MagText(MSG_KEY_NONE));
    return true;
}
static int MagScreenListOf(const MagScreenDef* d, const MagScreenItem* it, char rows[][MAG_SCREEN_ROW], int* ids, int cap) {
    int n = 0;
    memset(&mag_screen_line, 0, sizeof(mag_screen_line));
    if (!strcmp(it->source, "inventory")) {
        if (mag_screen_sample) {
            for (int i = 0; i < 3 && n < cap && MagScreenSampleItem(i); ++i) {
                strncpy_s(mag_screen_line.name, sizeof(mag_screen_line.name), MagScreenSampleItem(i), _TRUNCATE);
                mag_screen_line.count = i == 0 ? 2 : 1;
                MagScreenRowText(d, it, rows[n]);
                ids[n++] = i;
            }
            return n;
        }
        for (int i = 0; i < MAG_ITEM_LIMIT && n < cap; ++i)
            if (ItemCount(i) > 0 && MagScreenItemIn(it->filter, i)) {
                strncpy_s(mag_screen_line.name, sizeof(mag_screen_line.name), MagItemText(i, false), _TRUNCATE);
                mag_screen_line.count = ItemCount(i);
                MagScreenRowText(d, it, rows[n]);
                ids[n++] = i;
            }
        return n;
    }
    if (!strcmp(it->source, "quests")) {
        for (int q = 0; q < (mag_screen_sample ? 3 : MN_QUESTS) && n < cap; ++q) {
            int status = mag_screen_sample ? q + 1 : 0;
            if (!mag_screen_sample) {
                if (!mag_narrative.enabled || !mag_narrative_def.quests[q].defined || Quest(q) <= 0) continue;
                status = Quest(q);
            }
            strncpy_s(mag_screen_line.name, sizeof(mag_screen_line.name),
                      mag_screen_sample ? mag_screen_sample_quests[q] : MagQuestTitle(q), _TRUNCATE);
            strncpy_s(mag_screen_line.status, sizeof(mag_screen_line.status), MagQuestStatusText(status), _TRUNCATE);
            (void)snprintf(mag_screen_line.step, sizeof(mag_screen_line.step), MagText(MSG_QUEST_STEP),
                           mag_screen_sample ? 1 : QuestStep(q), mag_screen_sample ? 3 : mag_narrative_def.quests[q].steps);
            MagTextCut(mag_screen_line.goal, sizeof(mag_screen_line.goal),
                       mag_screen_sample ? mag_screen_sample_goals[q] : QuestGoal(q));
            MagScreenRowText(d, it, rows[n]);
            ids[n++] = q;
        }
        return n;
    }
    if (!strcmp(it->source, "notes")) { // defter: en yeni not ustte (Eksikler 7)
        const int notes = mag_screen_sample ? 3 : JournalCount();
        for (int k = 0; k < notes && n < cap; ++k) {
            char* name = mag_screen_line.name;
            MagUTF8Copy(name, sizeof(mag_screen_line.name),
                        MagExpandPlain(mag_screen_sample ? mag_screen_sample_notes[k] : JournalNote(k)));
            for (char* c = name; *c; ++c)
                if (*c == '\n') *c = ' ';
            mag_screen_line.count = notes - k;
            MagScreenRowText(d, it, rows[n]);
            ids[n++] = k;
        }
        return n;
    }
    if (!strcmp(it->source, "awards")) { // basarimlar: gizli olanin adi kazanilana kadar yazilmaz (Eksikler 19)
        const int all = mag_screen_sample ? 3 : mag_project.award_count;
        for (int i = 0; i < all && n < cap; ++i) {
            const bool got = mag_screen_sample ? i == 0 : mag_awards.earned[i] != 0,
                       secret = !got && (mag_screen_sample ? i == 2 : mag_project.awards[i].hidden);
            MagTextCut(mag_screen_line.name, sizeof(mag_screen_line.name),
                       secret              ? MagText(MSG_AWARD_HIDDEN)
                       : mag_screen_sample ? mag_screen_sample_awards[i][0]
                                           : MagAwardText(i, false));
            MagTextCut(mag_screen_line.note, sizeof(mag_screen_line.note),
                       secret              ? ""
                       : mag_screen_sample ? mag_screen_sample_awards[i][1]
                                           : MagAwardText(i, true));
            MagTextCut(mag_screen_line.status, sizeof(mag_screen_line.status), MagText(got ? MSG_AWARD_DONE : MSG_AWARD_LOCKED));
            mag_screen_line.count = i + 1;
            MagScreenRowText(d, it, rows[n]);
            ids[n++] = i;
        }
        return n;
    }
    if (!strcmp(it->source, "keys")) {
        for (int slot = 0; slot < 32 && n < cap; ++slot)
            if (MagScreenKeyRow(slot)) {
                MagScreenRowText(d, it, rows[n]);
                ids[n++] = slot;
            }
        return n;
    }
    if (!strcmp(it->source, "saves")) {
        if (!mag_screen_sample && n < cap && (mag_ui_config.autosave || MagScreenSaved(MAG_SLOT_AUTO))) {
            (void)MagSlotInfo(MAG_SLOT_AUTO);
            MagScreenRowText(d, it, rows[n]);
            ids[n++] = MAG_SLOT_AUTO;
        }
        for (int k = 0; k < it->rows && k < 9 && n < cap; ++k) {
            (void)MagSlotInfo(k + 1);
            MagScreenRowText(d, it, rows[n]);
            ids[n++] = k + 1;
        }
        return n;
    }
    char all[512]; // metin listesi: satirlar | ile; ceviri ve {GAME.x} yer tutuculari metin ogesindeki gibi
    if (d) {
        int pseudo = mag_screen_pseudo;
        mag_screen_pseudo = 0;
        (void)MagScreenText(d, it, all, sizeof(all));
        mag_screen_pseudo = pseudo;
    } else
        strcpy_s(all, sizeof(all), it->text);
    const char* p = all;
    while (*p && n < cap) {
        const char* bar = strchr(p, '|');
        char one[512];
        size_t len = bar ? (size_t)(bar - p) : strlen(p);
        memcpy(one, p, len);
        one[len] = 0;
        MagUTF8Copy(rows[n], MAG_SCREEN_ROW, one);
        ids[n] = n;
        ++n;
        if (!bar) break;
        p = bar + 1;
    }
    return n;
}
// Secim degisti: listenin kaynagina gore secili esya/gorev/yuva.
static void MagScreenPick(const MagScreenItem* it, int row) {
    static char rows[MAG_SCREEN_LIST][MAG_SCREEN_ROW];
    static int ids[MAG_SCREEN_LIST];
    int n = MagScreenListOf(NULL, it, rows, ids, MAG_SCREEN_LIST);
    if (row < 0 || row >= n) return;
    if (!strcmp(it->source, "inventory"))
        mag_screen.item = ids[row];
    else if (!strcmp(it->source, "quests"))
        mag_screen.quest = ids[row];
    else if (!strcmp(it->source, "saves"))
        mag_screen.slot = ids[row];
    else if (!strcmp(it->source, "notes"))
        mag_screen.note = ids[row];
}
static int MagScreenListRows(const MagScreenItem* it, char rows[][MAG_SCREEN_ROW], int cap) {
    static int ids[MAG_SCREEN_LIST];
    return MagScreenListOf(NULL, it, rows, ids, cap < MAG_SCREEN_LIST ? cap : MAG_SCREEN_LIST);
}
// Secenek satiri (choice): degerin karsiligi olan secenek. LANGUAGE dil kodudur, digerleri sayidir (values yoksa 0, 1, 2 ...).
static int MagScreenChoiceNow(const MagScreenItem* it) {
    char one[96];
    const int n = MagScreenPartOf(it->options, -1, NULL, 0);
    const bool language = !strcmp(it->bind, "LANGUAGE");
    const i64 now = language ? 0 : MagScreenRead(it->bind);
    for (int i = 0; i < n; ++i) {
        if (!it->values[0]) {
            if (!language && now == i) return i;
            continue;
        }
        (void)MagScreenPartOf(it->values, i, one, sizeof(one));
        if (language ? !strcmp(one, mag_language[0] ? mag_language : "tr") : _strtoi64(one, NULL, 10) == now) return i;
    }
    return 0;
}
static bool MagScreenChoiceMove(const MagScreenItem* it, int step) { // sonraki/onceki secenek; uclarda doner
    const int n = MagScreenPartOf(it->options, -1, NULL, 0);
    if (n < 2) return false;
    const int to = (MagScreenChoiceNow(it) + step + n) % n;
    char one[96];
    (void)MagScreenPartOf(it->values, to, one, sizeof(one));
    if (!strcmp(it->bind, "LANGUAGE")) return Language(one);
    MagScreenWrite(it->bind, it->values[0] ? _strtoi64(one, NULL, 10) : to);
    return true;
}
#include "screen_draw.c"
static int MagScreenAssetOf(const char* ui) {
    if (!ui || ui[0] != '@') return -1;
    int a = MagFindContent(ui + 1);
    return a >= 0 && mag_project.entries[a].type == MAG_CONTENT_UI ? a : -1;
}
static const MagScreenDef* MagScreenTop(void) {
    return mag_screen.count ? MagScreenDefOf(mag_screen.asset[mag_screen.count - 1]) : NULL;
}
static bool MagScreenModal(void) {
    for (int i = 0; i < mag_screen.count; ++i) {
        const MagScreenDef* d = MagScreenDefOf(mag_screen.asset[i]);
        if (d && d->ok && d->modal) return true;
    }
    return false;
}
static int MagScreenFirstFocus(const MagScreenDef* d) {
    int best = -1;
    const int page = MagScreenPage();
    for (int i = 0; i < d->count; ++i)
        if (MagScreenFocusable(&d->item[i]) && MagScreenSeen(d, i, page) && MagScreenLive(d, i) &&
            (best < 0 || d->item[i].focus < d->item[best].focus))
            best = i;
    return best;
}
static int MagScreenStep(const MagScreenDef* d, int current, int direction) { // siradaki oge; ucta -1
    int order = current >= 0 ? d->item[current].focus : (direction > 0 ? -1 : 1000), best = -1;
    const int page = MagScreenPage();
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        if (!MagScreenFocusable(it) || i == current || !MagScreenSeen(d, i, page) || !MagScreenLive(d, i)) continue;
        int o = it->focus;
        if (direction > 0 ? (o > order || (o == order && i > current)) : (o < order || (o == order && i < current))) {
            if (best < 0 || (direction > 0 ? (o < d->item[best].focus || (o == d->item[best].focus && i < best))
                                           : (o > d->item[best].focus || (o == d->item[best].focus && i > best))))
                best = i;
        }
    }
    return best;
}
// Ok tusu: o yondeki en yakin oge; hizada olan once gelir, sola/saga yalniz ayni satirdakiler. Yoksa -1.
static int MagScreenToward(const MagScreenDef* d, int current, int dx, int dy) {
    if (current < 0 || current >= d->count) return -1;
    const MagScreenRect view = {0, 0, (f32)d->design_w, (f32)d->design_h, 1};
    const MagScreenRect a = MagScreenBox(d, current, view);
    const int page = MagScreenPage();
    int best = -1;
    f32 least = 0;
    for (int i = 0; i < d->count; ++i) {
        if (i == current || !MagScreenFocusable(&d->item[i]) || !MagScreenSeen(d, i, page) || !MagScreenLive(d, i)) continue;
        const MagScreenRect b = MagScreenBox(d, i, view);
        const f32 cx = b.x + b.w * 0.5f - a.x - a.w * 0.5f, cy = b.y + b.h * 0.5f - a.y - a.h * 0.5f;
        f32 ahead = dx > 0 ? b.x - a.x - a.w : dx < 0 ? a.x - b.x - b.w : dy > 0 ? b.y - a.y - a.h : a.y - b.y - b.h;
        const f32 aside =
            dx ? fmaxf(0, fmaxf(b.y - a.y - a.h, a.y - b.y - b.h)) : fmaxf(0, fmaxf(b.x - a.x - a.w, a.x - b.x - b.w));
        if ((dx ? cx * (f32)dx : cy * (f32)dy) <= 0 || ahead < -0.5f * (dx ? fminf(a.w, b.w) : fminf(a.h, b.h)) ||
            (dx && aside > 0))
            continue;
        ahead = fmaxf(0, ahead) + aside * 3 + fabsf(dx ? cy : cx) * 0.1f;
        if (best < 0 || ahead < least) best = i, least = ahead;
    }
    // Genis bir oge arada kalan satiri atlatmasin: secilenin ustunde (yolda) ve onunla ayni sutunda olan once gelir.
    for (int turn = 0; dy && best >= 0 && turn < d->count; ++turn) {
        const MagScreenRect to = MagScreenBox(d, best, view);
        int between = -1;
        f32 nearest = 0;
        for (int i = 0; i < d->count; ++i) {
            if (i == current || i == best || !MagScreenFocusable(&d->item[i]) || !MagScreenSeen(d, i, page) ||
                !MagScreenLive(d, i))
                continue;
            const MagScreenRect b = MagScreenBox(d, i, view);
            const f32 ahead = dy > 0 ? b.y - a.y - a.h : a.y - b.y - b.h;
            const bool way = ahead >= 0 && (dy > 0 ? b.y + b.h <= to.y + 1 : b.y >= to.y + to.h - 1);
            if (way && b.x < to.x + to.w && b.x + b.w > to.x && (between < 0 || ahead < nearest)) between = i, nearest = ahead;
        }
        if (between < 0) break;
        best = between;
    }
    return best;
}
static int MagScreenNextFocus(const MagScreenDef* d, int current, int direction) {
    const int best = MagScreenStep(d, current, direction);
    return best >= 0 ? best : (direction > 0 ? MagScreenFirstFocus(d) : current);
}
// Ok tusunun gittigi oge: yondeki en yakin; asagida kimse yoksa basa doner, digerlerinde yerinde kalir. Tab focus= sirasidir.
static int MagScreenArrow(const MagScreenDef* d, int current, int dx, int dy) {
    const int to = MagScreenToward(d, current, dx, dx ? 0 : dy);
    return to >= 0 ? to : dy > 0 && !dx ? MagScreenFirstFocus(d) : current;
}
// Arayuz sesleri (ayar ui_sound_move, ui_sound_press, ui_sound_back, ui_sound_award; ui yolundan calar).
enum { MAG_UIS_MOVE, MAG_UIS_PRESS, MAG_UIS_BACK, MAG_UIS_AWARD };
static void MagScreenSound(int kind) {
    const char* ref = mag_ui_config.sound[kind];
    const int sound = ref[0] ? MagContentOrdinal(ref, MAG_CONTENT_SOUND) : -1;
    if (sound >= 0) (void)UISound(sound);
}
static const char* MagScreenTip(void) {
    const int level = mag_screen_level >= 0 ? mag_screen_level : mag_screen.count - 1;
    if (level < 0 || level >= mag_screen.count) return "";
    const MagScreenDef* d = MagScreenDefOf(mag_screen.asset[level]);
    const int focus = mag_screen.focus[level];
    if (!d || !d->ok || focus < 0 || focus >= d->count || !d->item[focus].tip[0]) return "";
    return MagScreenPart(d, &d->item[focus], "tip", d->item[focus].tip);
}
bool Screen(const char* ui) {
    int asset = MagScreenAssetOf(ui);
    if (asset < 0) {
        sprintf_s(mag_screen_error, sizeof(mag_screen_error), "SCREEN: unknown ui content %.80s (ui ui.x screens/x.mag)",
                  ui ? ui : "");
        return false;
    }
    const MagScreenDef* d = MagScreenDefOf(asset);
    if (!d || !d->ok) return false;
    for (int i = 0; i < mag_screen.count; ++i)
        if (mag_screen.asset[i] == asset) return true; // zaten acik
    if (mag_screen.count == MAG_SCREEN_STACK) {
        strcpy_s(mag_screen_error, sizeof(mag_screen_error), "SCREEN: at most 8 screens open");
        return false;
    }
    const int i = mag_screen.count++, outer = mag_screen_level;
    mag_screen.asset[i] = asset;
    mag_screen.page[i] = 1;
    mag_screen.opened[i] = mag_sim_tick;
    mag_screen.roll[i] = 0;
    mag_screen.confirm = mag_screen.wait_key = 0;
    memset(mag_screen.scroll[i], 0, sizeof(mag_screen.scroll[i]));
    memset(mag_screen.select[i], 0, sizeof(mag_screen.select[i]));
    mag_screen_level = i;
    mag_screen.focus[i] = MagScreenFirstFocus(d);
    char seen[4][16] = {"", "", "", ""};
    int kinds = 0;
    for (int k = 0; k < d->count; ++k) { // her kaynagin ilk listesinde ilk satir secili
        const MagScreenItem* it = &d->item[k];
        if (it->kind != SC_LIST || !it->source[0] || !strcmp(it->source, "text") || !strcmp(it->source, "keys")) continue;
        bool again = false;
        for (int s = 0; s < kinds; ++s) again = again || !strcmp(seen[s], it->source);
        if (again || kinds == 4) continue;
        strncpy_s(seen[kinds++], 16, it->source, _TRUNCATE);
        MagScreenPick(it, 0);
    }
    mag_screen_level = outer;
    return true;
}
bool ScreenClose(const char* ui) {
    if (!mag_screen.count) return false;
    int at = mag_screen.count - 1;
    if (ui && ui[0]) {
        int asset = MagScreenAssetOf(ui);
        at = -1;
        for (int i = 0; i < mag_screen.count; ++i)
            if (mag_screen.asset[i] == asset) at = i;
        if (at < 0) return false;
    }
    for (int i = at; i + 1 < mag_screen.count; ++i) {
        mag_screen.asset[i] = mag_screen.asset[i + 1];
        mag_screen.focus[i] = mag_screen.focus[i + 1];
        mag_screen.page[i] = mag_screen.page[i + 1];
        mag_screen.opened[i] = mag_screen.opened[i + 1];
        mag_screen.roll[i] = mag_screen.roll[i + 1];
        memcpy(mag_screen.scroll[i], mag_screen.scroll[i + 1], sizeof(mag_screen.scroll[i]));
        memcpy(mag_screen.select[i], mag_screen.select[i + 1], sizeof(mag_screen.select[i]));
    }
    mag_screen.confirm = mag_screen.wait_key = 0;
    --mag_screen.count;
    return true;
}
bool ScreenShown(const char* ui) {
    int asset = MagScreenAssetOf(ui);
    for (int i = 0; i < mag_screen.count; ++i)
        if (mag_screen.asset[i] == asset) return true;
    return false;
}
bool ScreenButton(const char* name) {
    return name && mag_screen.pressed[0] && !strcmp(mag_screen.pressed, name);
}
static void (*MagEventByName(const char* name))(void);
static int MagScreenKeyAt(const MagScreenItem* it, int row) { // tus listesinin satiri -> eylem sirasi
    static char rows[MAG_SCREEN_LIST][MAG_SCREEN_ROW];
    static int ids[MAG_SCREEN_LIST];
    const int n = MagScreenListOf(NULL, it, rows, ids, MAG_SCREEN_LIST);
    return row >= 0 && row < n ? ids[row] : -1;
}
static void MagScreenGo(int page) { // acik ekranin sayfasi; odak gorunen ilk ogeye
    const int top = mag_screen.count - 1;
    const MagScreenDef* d = MagScreenTop();
    if (top < 0 || !d || !d->ok) return;
    const int pages = d->pages > 0 ? d->pages : 1, outer = mag_screen_level;
    mag_screen.page[top] = page < 1 ? pages : page > pages ? 1 : page;
    mag_screen_level = top;
    const int focus = mag_screen.focus[top];
    if (focus < 0 || !MagScreenSeen(d, focus, mag_screen.page[top]) || !MagScreenLive(d, focus))
        mag_screen.focus[top] = MagScreenFirstFocus(d);
    mag_screen_level = outer;
}
static void MagScreenRun(const MagScreenItem* it) {
    strcpy_s(mag_screen.pressed, sizeof(mag_screen.pressed), it->name);
    const char* a = it->action;
    if (!strcmp(a, "close") || !strcmp(a, "back")) {
        (void)ScreenClose("");
        return;
    }
    if (!strcmp(a, "restart")) {
        RestartGame();
        return;
    }
    if (!strcmp(a, "quit")) {
        (void)QuitGame();
        return;
    }
    if (!strncmp(a, "page:", 5)) {
        const int now = mag_screen.count ? mag_screen.page[mag_screen.count - 1] : 1;
        MagScreenGo(!strcmp(a + 5, "next") ? now + 1 : !strcmp(a + 5, "prev") ? now - 1 : atoi(a + 5));
        return;
    }
    if (!strncmp(a, "floor:", 6)) {
        mag_screen.floor = MagKitFloorMove(mag_screen.floor, !strcmp(a + 6, "next") ? 1 : -1);
        return;
    }
    if (!strcmp(a, "keys:reset")) {
        MagDefaultKeys();
        return;
    }
    if (!strncmp(a, "save:", 5) || !strncmp(a, "load:", 5)) {
        const int slot = !strcmp(a + 5, "selected") ? mag_screen.slot
                         : !strcmp(a + 5, "last")   ? MagScreenLastSave()
                                                    : atoi(a + 5);
        char name[16];
        if (slot < 1) return; // hic kayit yok
        MagSlotName(slot, name);
        if (a[0] == 's') {
            if (slot == MAG_SLOT_AUTO)
                MagKitNote(MagText(MSG_SLOT_AUTO_ONLY));
            else if (MagKitSaveGate())
                (void)SaveGame(name);
        } else {
            (void)ScreenClose("");
            (void)LoadGame(name);
        }
        return;
    }
    if (!strcmp(a, "read:selected")) {
        if (!ReadDocument(mag_screen.item)) {
            MagKitNote(MagText(MSG_DOC_EMPTY));
        }
        return;
    }
    if (!strcmp(a, "history")) {
        (void)TalkHistory();
        return;
    }
    if (!strcmp(a, "combine:selected")) {
        MagKitCombineSelected(mag_screen.item);
        return;
    }
    if (!strncmp(a, "open:", 5)) {
        (void)Screen(a + 5);
        return;
    }
    if (!strncmp(a, "language:", 9)) {
        (void)Language(a + 9);
        return;
    }
    if (!strncmp(a, "event:", 6)) {
        void (*fn)(void) = MagEventByName(a + 6);
        if (fn)
            fn();
        else
            (void)ScriptEvent(a + 6);
        return;
    }
    if (!strncmp(a, "toggle:", 7)) {
        MagScreenWrite(a + 7, MagScreenRead(a + 7) ? 0 : 1);
        return;
    }
    if (!strncmp(a, "set:", 4) || !strncmp(a, "add:", 4)) {
        char bind[72];
        const char* eq = strchr(a, '=');
        size_t n = (size_t)(eq - (a + 4));
        if (n >= sizeof(bind)) return;
        memcpy(bind, a + 4, n);
        bind[n] = 0;
        i64 v = _strtoi64(eq + 1, NULL, 10);
        MagScreenWrite(bind, a[0] == 's' ? v : MagScreenRead(bind) + v);
    }
}
// Onay: confirm= yazisi olan dugme once sorar; kaydetmede yalniz dolu yuvada.
static bool MagScreenAsks(const MagScreenItem* it) {
    if (!it->confirm[0]) return false;
    if (strncmp(it->action, "save:", 5)) return true;
    if (!strcmp(it->action + 5, "selected") && mag_screen.slot == MAG_SLOT_AUTO) return false;
    return MagScreenSaved(!strcmp(it->action + 5, "selected") ? mag_screen.slot : atoi(it->action + 5));
}
static void MagScreenConfirmWords(const MagScreenDef* d, const MagScreenItem* it, char* text, size_t cap, const char** yes,
                                  const char** no) {
    MagScreenExpand(MagExpandPlain(MagScreenPart(d, it, "confirm", it->confirm)), NULL, text, cap);
    *yes = it->yes[0] ? MagScreenPart(d, it, "yes", it->yes) : MagText(MSG_CONFIRM_YES);
    *no = it->no[0] ? MagScreenPart(d, it, "no", it->no) : MagText(MSG_CONFIRM_NO);
}
static void MagScreenActivate(const MagScreenDef* d, int index) {
    const MagScreenItem* it = &d->item[index];
    strcpy_s(mag_screen.pressed, sizeof(mag_screen.pressed), it->name);
    if (it->kind == SC_CHOICE) {
        if (MagScreenChoiceMove(it, 1)) MagScreenSound(MAG_UIS_PRESS);
    } else if (it->kind == SC_TOGGLE && it->bind[0]) {
        MagScreenWrite(it->bind, MagScreenRead(it->bind) ? 0 : 1);
        MagScreenSound(MAG_UIS_PRESS);
    }
    if (it->kind != SC_BUTTON && !it->action[0]) return;
    if (MagScreenAsks(it)) {
        mag_screen.confirm = index + 1;
        mag_screen.confirm_pick = 0; // varsayilan: vazgec
        MagScreenSound(MAG_UIS_MOVE);
        return;
    }
    if (it->kind == SC_BUTTON || it->kind == SC_LIST)
        MagScreenSound(!strcmp(it->action, "close") || !strcmp(it->action, "back") ? MAG_UIS_BACK : MAG_UIS_PRESS);
    MagScreenRun(it);
}
static bool MagBackPressed(void) { // geri / duraklat: Esc ve menu isinin tusu (varsayilan P)
    const int menu = BoundKey(INPUT_MENU);
    return MagKeyPressed(KEY_ESCAPE) || (menu >= 0 && MagKeyPressed((MagKey)menu));
}
// Esc oyunun mu: duraklatma ekrani varsa ya da kapanacak bir sey aciksa pencere kapanmaz (win32_main.c).
bool Engine_EscapeUsed(void) {
    if (!mag_started) return false;
    if (mag_screen_pause >= 0 || mag_screen.confirm || mag_screen.wait_key || MagKitReading() || MagFlowOpen() || MiniActive() ||
        mag_inventory_open)
        return true;
    if (TalkActive() && mag_talk_cancel) return true;
    const MagScreenDef* d = MagScreenTop();
    return d && d->ok && d->back;
}
static int MagScreenKeyFor(int asset) { // bu ekrani acan tus (ayar map, open_<tus>); -1 yok
    if (mag_screen_map >= 0 && asset == mag_screen_map) return KEY_M;
    for (int i = 0; i < mag_ui_config.open_count; ++i)
        if (MagScreenAssetOf(mag_ui_config.open[i].ref) == asset) return mag_ui_config.open[i].key;
    return -1;
}
static int MagScreenOpenKey(void) { // basilan tusun actigi ekran (icerik sirasi); -1 yok
    if (MagBackPressed()) return mag_screen_pause;
    if (mag_screen_map >= 0 && MagKeyPressed(KEY_M)) return mag_screen_map;
    for (int i = 0; i < mag_ui_config.open_count; ++i)
        if (MagKeyPressed((MagKey)mag_ui_config.open[i].key)) return MagScreenAssetOf(mag_ui_config.open[i].ref);
    return -1;
}
// Onay kutusu acikken butun girdi onundur.
static void MagScreenConfirmInput(const MagScreenDef* d) {
    const int index = mag_screen.confirm - 1;
    mag_screen_ate = true;
    if (index < 0 || index >= d->count) {
        mag_screen.confirm = 0;
        return;
    }
    const MagScreenItem* it = &d->item[index];
    char text[512];
    const char *yes, *no;
    MagScreenConfirmWords(d, it, text, sizeof(text), &yes, &no);
    const MagConfirmPlace p = MagConfirmLayout(yes, no);
    int answer = -1;
    for (int k = 0; k < 2; ++k) {
        if (mag_screen.pointer_moved && mag_input->mouse_x >= p.bx[k] && mag_input->mouse_x < p.bx[k] + p.bw &&
            mag_input->mouse_y >= p.by && mag_input->mouse_y < p.by + p.bh)
            mag_screen.confirm_pick = k == 0;
        if (MagUIConsumeClick(p.bx[k], p.by, p.bw, p.bh)) answer = k == 0;
    }
    if (MagKeyPressed(KEY_LEFT) || MagKeyPressed(KEY_RIGHT) || MagKeyPressed(KEY_UP) || MagKeyPressed(KEY_DOWN) ||
        MagKeyPressed(KEY_TAB)) {
        mag_screen.confirm_pick = !mag_screen.confirm_pick;
        MagScreenSound(MAG_UIS_MOVE);
    }
    if (MagKeyPressed(KEY_ENTER) || MagKeyPressed(KEY_SPACE) || MagKeyPressed(KEY_E)) answer = mag_screen.confirm_pick;
    if (MagBackPressed()) answer = 0;
    if (answer < 0) return;
    mag_screen.confirm = 0;
    MagScreenSound(answer ? MAG_UIS_PRESS : MAG_UIS_BACK);
    if (answer) MagScreenRun(it);
}
// Tus atama: beklenen tusa basilir; o tus baska bir isteyse isler tuslarini degistirir. Esc vazgecer.
static void MagScreenKeyInput(void) {
    const int slot = mag_screen.wait_key - 1;
    mag_screen_ate = true;
    if (MagKeyPressed(KEY_ESCAPE)) {
        mag_screen.wait_key = 0;
        MagScreenSound(MAG_UIS_BACK);
        return;
    }
    for (int key = 0; key < KEY_COUNT; ++key) {
        if (key == KEY_ESCAPE || !MagKeyPressed((MagKey)key)) continue;
        const int old = BoundKey(INPUT_LEFT + slot);
        for (int other = 0; other < 32; ++other)
            if (other != slot && BoundKey(INPUT_LEFT + other) == key &&
                (other < 9 || (other >= MAG_ABILITY_SLOT && other - MAG_ABILITY_SLOT < mag_project.ability_count)))
                mag_widgets.bindings[other] = old;
        mag_widgets.bindings[slot] = key;
        mag_screen.wait_key = 0;
        if (key == KEY_MOUSE_LEFT) (void)MagUIConsumeClick(0, 0, (f32)mag_view_w, (f32)mag_view_h);
        MagScreenSound(MAG_UIS_PRESS);
        return;
    }
}
static void MagScreenRollInput(const MagScreenDef* d, int top) { // akan yazi: basili tutunca dort kat hizli
    const int page = MagScreenPage();
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        if (it->kind != SC_ROLL || !MagScreenSeen(d, i, page) || mag_screen.roll[top] >= 1e8f) continue;
        const bool fast = MagKeyDown(KEY_SPACE) || MagKeyDown(KEY_E) || MagKeyDown(KEY_ENTER) || mag_input->mouse_left.is_down;
        mag_screen.roll[top] += (f32)it->speed / 60.0f * (fast ? 4.0f : 1.0f);
        const int rows = MagScreenRollRows(d, it, mag_roll_rows, MAG_ROLL_ROWS);
        if (mag_screen.roll[top] > it->h + (f32)rows * MagScreenRollLine(d, it)) {
            mag_screen.roll[top] = 1e9f; // bitti
            if (it->action[0]) MagScreenRun(it);
        }
        return; // ekranda bir akan yazi
    }
}
static int MagScreenRowAt(const MagScreenItem* it, MagScreenRect r, f32 x, f32 y) { // farenin satiri (kaydirma haric)
    const int cols = it->cols > 0 ? it->cols : 1;
    int c = (int)((x - r.x) / (r.w / (f32)cols)), k = (int)((y - r.y) / (r.h / (f32)it->rows));
    c = c < 0 ? 0 : c >= cols ? cols - 1 : c;
    k = k < 0 ? 0 : k >= it->rows ? it->rows - 1 : k;
    return k * cols + c;
}
static int MagScreenListCount(const MagScreenItem* it) {
    static char rows[MAG_SCREEN_LIST][MAG_SCREEN_ROW];
    return MagScreenListRows(it, rows, MAG_SCREEN_LIST);
}
static void MagScreenListMove(const MagScreenItem* it, int top, int slot, int to) { // secim ve gorunen satirlar
    const int cols = it->cols > 0 ? it->cols : 1;
    int* scroll = &mag_screen.scroll[top][slot];
    mag_screen.select[top][slot] = to;
    if (to < *scroll) *scroll = to / cols * cols;
    while (to >= *scroll + it->rows * cols) *scroll += cols;
    MagScreenPick(it, to);
    MagScreenSound(MAG_UIS_MOVE);
}
// Listede yon tuslari. Donus false: ucta, odak komsu ogeye gecer.
static bool MagScreenListKeys(const MagScreenItem* it, int top, int slot) {
    const int cols = it->cols > 0 ? it->cols : 1, n = MagScreenListCount(it), now = mag_screen.select[top][slot];
    int to = now;
    if (MagKeyPressed(KEY_DOWN)) to += cols;
    if (MagKeyPressed(KEY_UP)) to -= cols;
    if (it->cols && MagKeyPressed(KEY_RIGHT)) ++to;
    if (it->cols && MagKeyPressed(KEY_LEFT)) --to;
    if (MagKeyPressed(KEY_DOWN) && to >= n && now / cols < (n - 1) / cols) to = n - 1; // eksik son satir
    if (to < 0 || to >= n) return false;
    if (to != now) MagScreenListMove(it, top, slot, to);
    return true;
}
static void MagScreenFocusTo(int top, int index) {
    if (index < 0 || mag_screen.focus[top] == index) return;
    mag_screen.focus[top] = index;
    MagScreenSound(MAG_UIS_MOVE);
}
static void MagScreenTopInput(const MagScreenDef* d, int top) {
    MagScreenRect view = MagScreenView(d, (f32)mag_view_w, (f32)mag_view_h);
    const int page = MagScreenPage();
    int focus = mag_screen.focus[top];
    if (focus >= 0 && (!MagScreenSeen(d, focus, page) || !MagScreenLive(d, focus))) // kosulu degisti
        mag_screen.focus[top] = focus = MagScreenFirstFocus(d);
    if (focus < 0) mag_screen.focus[top] = focus = MagScreenFirstFocus(d);
    for (int i = d->count - 1; i >= 0; --i) {
        const MagScreenItem* it = &d->item[i];
        if (!MagScreenFocusable(it) || !MagScreenSeen(d, i, page) || !MagScreenLive(d, i)) continue;
        const MagScreenRect r = MagScreenBox(d, i, view);
        const bool over = mag_screen.pointer_moved && mag_input->mouse_x >= r.x && mag_input->mouse_x < r.x + r.w &&
                          mag_input->mouse_y >= r.y && mag_input->mouse_y < r.y + r.h;
        const int slot = it->kind == SC_LIST ? MagScreenListSlot(d, i) : 0;
        if (over && !MagKeyPressed(KEY_MOUSE_LEFT)) { // gezdirme: odak; kendi eylemi olan listede satir da secilir
            MagScreenFocusTo(top, i);
            focus = i;
            if (it->kind == SC_LIST && it->action[0]) {
                const int at = mag_screen.scroll[top][slot] + MagScreenRowAt(it, r, mag_input->mouse_x, mag_input->mouse_y);
                if (at != mag_screen.select[top][slot] && at < MagScreenListCount(it)) MagScreenListMove(it, top, slot, at);
            }
            break;
        }
        if (!MagUIConsumeClick(r.x, r.y, r.w, r.h)) continue;
        mag_screen.focus[top] = i;
        mag_screen_ate = true;
        strcpy_s(mag_screen.pressed, sizeof(mag_screen.pressed), it->name);
        if (it->kind == SC_SLIDER && it->bind[0]) {
            f32 t = (mag_input->mouse_press_x - r.x) / r.w;
            MagScreenWrite(it->bind, (i64)lroundf((t < 0 ? 0 : t > 1 ? 1 : t) * (f32)it->max));
        } else if (it->kind == SC_LIST) {
            const int at =
                mag_screen.scroll[top][slot] + MagScreenRowAt(it, r, mag_input->mouse_press_x, mag_input->mouse_press_y);
            if (at >= MagScreenListCount(it)) return;
            MagScreenListMove(it, top, slot, at);
            if (!strcmp(it->source, "keys")) {
                mag_screen.wait_key = MagScreenKeyAt(it, at) + 1;
                return;
            }
            if (it->action[0]) MagScreenActivate(d, i);
        } else if (it->kind == SC_CHOICE) {
            const f32 middle = r.x + r.w * (it->text[0] ? 0.75f : 0.5f);
            if (MagScreenChoiceMove(it, mag_input->mouse_press_x < middle ? -1 : 1)) MagScreenSound(MAG_UIS_PRESS);
            if (it->action[0]) MagScreenRun(it);
        } else
            MagScreenActivate(d, i);
        return;
    }
    if (focus < 0) return;
    const MagScreenItem* it = &d->item[focus];
    const bool up = MagKeyPressed(KEY_UP), down = MagKeyPressed(KEY_DOWN), left = MagKeyPressed(KEY_LEFT),
               right = MagKeyPressed(KEY_RIGHT), tab = MagKeyPressed(KEY_TAB);
    if (tab) {
        MagScreenFocusTo(top, MagScreenNextFocus(d, focus, MagKeyDown(KEY_SHIFT) ? -1 : 1));
        return;
    }
    if (it->kind == SC_LIST && (up || down || (it->cols && (left || right)))) {
        mag_screen_ate = true;
        if (!MagScreenListKeys(it, top, MagScreenListSlot(d, focus)))
            MagScreenFocusTo(top, MagScreenArrow(d, focus, right - left, down - up));
        return;
    }
    if (up || down) {
        MagScreenFocusTo(top, MagScreenArrow(d, focus, 0, down - up));
        return;
    }
    if (it->kind == SC_SLIDER && it->bind[0] && (left || right)) {
        i64 step = it->max / 20 ? it->max / 20 : 1, v = MagScreenRead(it->bind) + (right ? step : -step);
        MagScreenWrite(it->bind, v < 0 ? 0 : v > it->max ? it->max : v);
        MagScreenSound(MAG_UIS_MOVE);
        return;
    }
    if (it->kind == SC_CHOICE && (left || right)) {
        mag_screen_ate = true;
        strcpy_s(mag_screen.pressed, sizeof(mag_screen.pressed), it->name);
        if (MagScreenChoiceMove(it, left ? -1 : 1)) MagScreenSound(MAG_UIS_MOVE);
        if (it->action[0]) MagScreenRun(it);
        return;
    }
    if (left || right) { // yan yana sekmeler, listenin yanindaki dugmeler
        MagScreenFocusTo(top, MagScreenArrow(d, focus, right - left, 0));
        return;
    }
    if (MagKeyPressed(KEY_ENTER) || MagKeyPressed(KEY_SPACE) || MagKeyPressed(KEY_E)) {
        mag_screen_ate = true;
        strcpy_s(mag_screen.pressed, sizeof(mag_screen.pressed), it->name);
        if (it->kind == SC_LIST) {
            const int at = mag_screen.select[top][MagScreenListSlot(d, focus)];
            MagScreenPick(it, at);
            if (!strcmp(it->source, "keys")) {
                mag_screen.wait_key = MagScreenKeyAt(it, at) + 1;
                MagScreenSound(MAG_UIS_PRESS);
                return;
            }
            if (it->confirm[0] && it->action[0] && !MagScreenListCount(it)) return;
        }
        MagScreenActivate(d, focus);
    }
}
// Ust ekranin girdisi (Game'den once). Odak, etkinlestirme, ayar ve liste.
static void MagScreenInput(void) {
    mag_screen.pressed[0] = 0;
    mag_screen_ate = false;
    mag_screen.pointer_moved = mag_input && mag_input->mouse_inside &&
                               (mag_input->mouse_x != mag_screen.pointer_x || mag_input->mouse_y != mag_screen.pointer_y);
    if (mag_input) mag_screen.pointer_x = mag_input->mouse_x, mag_screen.pointer_y = mag_input->mouse_y;
    if (mag_flow_ate) { // konusma gecmisi onde (talk_flow.c)
        mag_screen_ate = true;
        return;
    }
    if (MagKitInput()) {
        mag_screen_ate = true;
        return;
    }
    if (!mag_input) return; // belge okuyucu onde (21.6a)
    if (!mag_screen.count) {
        const int open = MagScreenOpenKey();
        const bool dying = mag_ui_config.death[0] && mag_hud.dead > 0; // olum ekrani acilacak
        if (open >= 0 && !dying && !Talking() && !MiniActive() && !UIHasFocus() && !mag_inventory_open) {
            char ref[80];
            sprintf_s(ref, sizeof(ref), "@%s", mag_project.entries[open].id);
            if (Screen(ref)) {
                mag_screen_ate = true;
                MagScreenSound(MAG_UIS_PRESS);
            }
        }
        return;
    }
    const int top = mag_screen.count - 1;
    const MagScreenDef* d = MagScreenTop();
    if (!d || !d->ok) return;
    mag_screen_level = top;
    const int key = MagScreenKeyFor(mag_screen.asset[top]);
    if (mag_screen.wait_key)
        MagScreenKeyInput();
    else if (mag_screen.confirm)
        MagScreenConfirmInput(d);
    else if ((d->back && MagBackPressed()) || (key >= 0 && MagKeyPressed((MagKey)key))) { // geri, ya da acan tus kapatir
        (void)ScreenClose("");
        mag_screen_ate = true;
        MagScreenSound(MAG_UIS_BACK);
    } else {
        MagScreenTopInput(d, top);
        if (mag_screen.count == top + 1 && MagScreenTop() == d) MagScreenRollInput(d, top);
    }
    mag_screen_level = -1;
}
// HUD (25.9): oyuncu varken, acik modal ekran ve ara sahne yokken; odak yok, girdi almaz. Konusma ve ekranlar ustunde cizilir.
static const MagScreenDef* MagScreenHudDef(void) {
    if (mag_screen_hud < 0 || !mag_player.active || mag_cutscene || MagScreenModal()) return NULL;
    const MagScreenDef* d = MagScreenDefOf(mag_screen_hud);
    return d && d->ok ? d : NULL;
}
static void MagScreenDrawHud(void) {
    const MagScreenDef* d = MagHudOpacity() > 0 ? MagScreenHudDef() : NULL;
    if (d) MagScreenDrawDef(d, (f32)mag_view_w, (f32)mag_view_h, -1, MAG_SCREEN_HUD_LEVEL);
}
static void MagScreenHudTick(f32 dt) { // azalan gostergenin izi: yarim saniye bekler, sonra iner
    const MagScreenDef* d = mag_screen_hud >= 0 ? MagScreenDefOf(mag_screen_hud) : NULL;
    for (int i = 0; d && d->ok && i < d->count; ++i) {
        if (d->item[i].kind != SC_GAUGE || !d->item[i].ghost) continue;
        const int slot = MagScreenGhostSlot(d, i);
        if (slot < 0) break;
        const f32 t = MagScreenFraction(&d->item[i]);
        f32 *g = &mag_hud.ghost[slot], *hold = &mag_hud.hold[slot];
        if (t >= *g)
            *g = t, *hold = 0.5f;
        else if (*hold > 0)
            *hold -= dt;
        else
            *g = fmaxf(t, *g - dt * 0.6f);
    }
}
static void MagScreenDraw(void) {
    for (int i = 0; i < mag_screen.count; ++i)
        MagScreenDrawDef(MagScreenDefOf(mag_screen.asset[i]), (f32)mag_view_w, (f32)mag_view_h,
                         i == mag_screen.count - 1 ? mag_screen.focus[i] : -1, i);
    const MagScreenDef* d = MagScreenTop();
    if (mag_screen.confirm && d && d->ok && mag_screen.confirm <= d->count) {
        char text[512];
        const char *yes, *no;
        MagScreenConfirmWords(d, &d->item[mag_screen.confirm - 1], text, sizeof(text), &yes, &no);
        MagDrawConfirmView(text, yes, no, mag_screen.confirm_pick);
    }
}
// Gezinme denetimi (proje denetimi ve UI ekrani). Kosullar tutuyormus sayilir. item -1: ekranin tamami; other: ust uste binen
// oge ya da sayfa.
enum { MAG_NAV_ARROWS = 1, MAG_NAV_IDLE, MAG_NAV_OVERLAP, MAG_NAV_PAGE, MAG_NAV_STUCK, MAG_NAV_MAX = 40 };
typedef struct {
    int kind, item, other;
} MagScreenNavIssue;
static int MagScreenNavCheck(const MagScreenDef* d, MagScreenNavIssue* out, int cap) {
    static const int dir[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    static bool said[MAG_SCREEN_ITEMS], seen[MAG_SCREEN_ITEMS];
    const bool sample = mag_screen_sample;
    const int shown = mag_screen_sample_page, level = mag_screen_level;
    int n = 0;
    memset(said, 0, sizeof(said));
    mag_screen_sample = true;
    mag_screen_level = -1;
    for (int p = 1; p <= (d->pages ? d->pages : 1); ++p) {
        int stack[MAG_SCREEN_ITEMS], top = 0;
        mag_screen_sample_page = p;
        memset(seen, 0, sizeof(seen));
        const int first = MagScreenFirstFocus(d);
        if (first >= 0) stack[top++] = first, seen[first] = true;
        while (top) { // oklarla gidilen her oge
            const int at = stack[--top], kind = d->item[at].kind;
            for (int k = 0; k < 4; ++k) {
                if (k < 2 && (kind == SC_SLIDER || kind == SC_CHOICE)) continue; // sola/saga degeri degistirir
                const int to = MagScreenArrow(d, at, dir[k][0], dir[k][1]);
                if (to >= 0 && !seen[to]) seen[to] = true, stack[top++] = to;
            }
        }
        for (int i = 0; i < d->count; ++i) {
            const MagScreenItem* it = &d->item[i];
            if (!MagScreenFocusable(it) || !MagScreenSeen(d, i, p) || said[i]) continue;
            if (!seen[i] && n < cap) said[i] = true, out[n++] = (MagScreenNavIssue){MAG_NAV_ARROWS, i, -1};
            if (it->kind == SC_BUTTON && !it->action[0] && n < cap)
                said[i] = true, out[n++] = (MagScreenNavIssue){MAG_NAV_IDLE, i, -1};
            const MagScreenRect view = {0, 0, (f32)d->design_w, (f32)d->design_h, 1}, a = MagScreenBox(d, i, view);
            for (int k = i + 1; k < d->count && n < cap; ++k) {
                if (!MagScreenFocusable(&d->item[k]) || !MagScreenSeen(d, k, p) || it->show[0] || d->item[k].show[0]) continue;
                const MagScreenRect b = MagScreenBox(d, k, view);
                if (fminf(a.x + a.w, b.x + b.w) - fmaxf(a.x, b.x) > 6 && fminf(a.y + a.h, b.y + b.h) - fmaxf(a.y, b.y) > 6)
                    said[i] = true, out[n++] = (MagScreenNavIssue){MAG_NAV_OVERLAP, k, i};
            }
        }
    }
    bool leaves = d->back || d->component || !d->modal, stepper = d->component;
    for (int i = 0; i < d->count; ++i) {
        const char* a = d->item[i].action;
        stepper = stepper || !strcmp(a, "page:next") || !strcmp(a, "page:prev");
        if (a[0] && strncmp(a, "page:", 5) && strncmp(a, "floor:", 6)) leaves = true; // olay da kapatabilir
    }
    for (int p = 2; p <= d->pages && !stepper; ++p) {
        bool opened = false;
        for (int i = 0; i < d->count; ++i) opened = opened || MagScreenHere(&d->item[i], p);
        if (!opened && n < cap) out[n++] = (MagScreenNavIssue){MAG_NAV_PAGE, -1, p};
    }
    if (!leaves && n < cap) out[n++] = (MagScreenNavIssue){MAG_NAV_STUCK, -1, -1};
    mag_screen_sample = sample;
    mag_screen_sample_page = shown;
    mag_screen_level = level;
    return n;
}
// Araclar icin (proje denetimi, ceviri tablosu, editor): ekranin cevrilecek yazilari, basvurulari ve baglari tek yerden.
static bool MagScreenWordAt(const MagScreenDef* d, int k, char* key, size_t cap, const char** own, int* line) {
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        const char* words[] = {it->text, it->empty, it->row, it->tip, it->confirm, it->yes, it->no, it->options};
        for (int j = 0; j < (int)(sizeof(words) / sizeof(*words)); ++j)
            if (words[j][0] && (!it->use || it->own >> j & 1) && !k--) { // bilesenin degismeyen yazisi kendi dosyasinda
                MagScreenKey(d, it, j, key, cap);
                *own = words[j];
                if (line) *line = it->line;
                return true;
            }
    }
    return false;
}
static bool MagScreenRefAt(const MagScreenDef* d, int k, const char** ref, MagContentType* type) {
    if (d->font[0] && strcmp(d->font, "pixel") && !k--) return *ref = d->font, *type = MAG_CONTENT_FONT, true;
    if (d->backdrop[0] && !k--) return *ref = d->backdrop, *type = MAG_CONTENT_CINEMA, true;
    for (int i = 0; i < d->uses; ++i)
        if (!k--) return *ref = d->use[i].ref, *type = MAG_CONTENT_UI, true;
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        const char* images[] = {strcmp(it->image, "@SELECTED") && strcmp(it->image, "@SLOT") ? it->image : "", it->active,
                                it->marker, it->cell, it->fill_image};
        for (int j = 0; j < 5; ++j)
            if (images[j][0] && !k--) return *ref = images[j], *type = MAG_CONTENT_IMAGE, true;
        if (it->font[0] && strcmp(it->font, "pixel") && !k--) return *ref = it->font, *type = MAG_CONTENT_FONT, true;
        if (it->kind == SC_ROLL && it->source[0] && !k--) return *ref = it->source, *type = MAG_CONTENT_ITEM, true;
        if (!strncmp(it->action, "open:", 5) && !k--) return *ref = it->action + 5, *type = MAG_CONTENT_UI, true;
    }
    return false;
}
static bool MagScreenBindAt(const MagScreenDef* d, int k, char bind[72], const MagScreenItem** owner) {
    for (int i = 0; i < d->count; ++i) {
        const MagScreenItem* it = &d->item[i];
        const char* a = it->action;
        const char* from[] = {it->bind, it->max_bind,
                              !strncmp(a, "set:", 4) || !strncmp(a, "add:", 4) ? a + 4
                              : !strncmp(a, "toggle:", 7)                      ? a + 7
                                                                               : "",
                              it->show, it->enable};
        for (int j = 0; j < 5; ++j)
            for (const char* p = from[j]; *p;) {
                while (*p == '!' || *p == '&') ++p;
                const size_t n = strcspn(p, "=!<>&");
                if (n && !k--) {
                    strncpy_s(bind, 72, p, n < 71 ? n : 71);
                    *owner = it;
                    return true;
                }
                p += n;
                p += strcspn(p, "&"); // islem ve sayi
            }
    }
    return false;
}
// Tasma (Asama 21.4): metni kutusuna sigmayan ogeler (etkin dil ve tasarim ya da verilen gorunum). names: oge adlari.
static int MagScreenOverflow(const MagScreenDef* d, f32 vw, f32 vh, char names[][32], int* widths, int* boxes, int cap) {
    if (!d || !d->ok) return 0;
    MagScreenRect view = MagScreenView(d, vw, vh);
    int n = 0;
    char text[512];
    for (int i = 0; i < d->count && n < cap; ++i) {
        const MagScreenItem* it = &d->item[i];
        if (it->kind == SC_PANEL || it->kind == SC_IMAGE || it->kind == SC_LIST || it->kind == SC_ROLL || it->kind == SC_MAP ||
            !it->text[0])
            continue;
        MagScreenRect r = MagScreenBox(d, i, view);
        int font = MagScreenFont(d, it);
        f32 scale = r.s * (f32)it->size;
        MagScreenText(d, it, text, sizeof(text));
        f32 room = (it->kind == SC_CHOICE ? r.w * 0.5f : r.w) - (it->kind == SC_TOGGLE ? r.h : 0) - 12 * r.s,
            width = (f32)TextMeasure(font, text) * scale;
        if (it->wrap) { // bolunen yazida yukseklik
            static char rows[64][MAG_WRAP_ROW];
            width = (f32)MagWrapText(font, text, room / scale, rows, 64) * ((f32)MagFontLine(font) + 4) * scale;
            room = r.h;
        }
        if (width > room + 0.5f) {
            strcpy_s(names[n], 32, it->name);
            if (widths) widths[n] = (int)lroundf(width / view.s);
            if (boxes) boxes[n] = (int)lroundf(room / view.s);
            ++n;
        }
    }
    return n;
}
// Ayar dosyasi: menu @ui.x (Start'ta acilir), pause @ui.x (P ile acilir), map @ui.x (M ile acilir, 21.6a).
static bool MagScreenSettings(const char* menu, const char* pause, const char* map, const char* hud) {
    if (hud[0]) {
        int a = MagScreenAssetOf(hud);
        if (a < 0 || !MagScreenDefOf(a) || !MagScreenDefOf(a)->ok) {
            sprintf_s(mag_screen_error, sizeof(mag_screen_error), "SCREEN: hud %.80s is not a valid ui content", hud);
            return false;
        }
        mag_screen_hud = mag_screen_hud_base = a;
    }
    if (pause[0]) {
        int a = MagScreenAssetOf(pause);
        if (a < 0) {
            sprintf_s(mag_screen_error, sizeof(mag_screen_error), "SCREEN: pause %.80s is not a ui content", pause);
            return false;
        }
        mag_screen_pause = a;
    }
    if (map[0]) {
        int a = MagScreenAssetOf(map);
        if (a < 0) {
            sprintf_s(mag_screen_error, sizeof(mag_screen_error), "SCREEN: map %.80s is not a ui content", map);
            return false;
        }
        mag_screen_map = a;
    }
    if (menu[0] && !Screen(menu)) return false;
    return true;
}
