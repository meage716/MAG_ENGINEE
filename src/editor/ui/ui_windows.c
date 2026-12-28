// UI rolu: motorun kendi cizdigi pencereler (konusma, ipucu, envanter, can/silah, kayit bildirimi ...). Ornek tuvali oyunla ayni
// cizim fonksiyonlarini kullanir; yeri, renkleri, parcalari ve yazilari ayar dosyasina (window_<ad>, text KIMLIK) yazilir.
// ui_screen.c icinden eklenir (uiv, UiStatus, UiRender oradan).
// --- Motorun kendi cizdigi pencereler (27.5g): ayar dosyasinda window_<ad> (ui.c MagWindowLook) ------------------
static void UiWindowLookOf(int id, MagWindowLook* l) {
    char key[24], value[512];
    snprintf(key, sizeof(key), "window_%s", mag_window_names[id]);
    if (!EdSettingValue(key, value, sizeof(value)) || !MagWindowParse(value, l)) memset(l, 0, sizeof(*l));
}
static bool UiWindowWrite(int id, const MagWindowLook* l) {
    static const char* keys[4] = {"x", "y", "w", "h"};
    char v[512] = "", part[96], key[24];
    if (l->hide) strcat_s(v, sizeof(v), " hide");
    for (int k = 0; k < 4; ++k)
        if (l->has[k]) snprintf(part, sizeof(part), " %s=%d", keys[k], (int)l->v[k]), strcat_s(v, sizeof(v), part);
    if (l->color) snprintf(part, sizeof(part), " color=%06X", l->color & 0xFFFFFF), strcat_s(v, sizeof(v), part);
    if (l->text) snprintf(part, sizeof(part), " text=%06X", l->text & 0xFFFFFF), strcat_s(v, sizeof(v), part);
    if (l->image[0]) snprintf(part, sizeof(part), " image=%s", l->image), strcat_s(v, sizeof(v), part);
    if (l->off) {
        strcat_s(v, sizeof(v), " off=");
        bool first = true;
        for (int k = 0; k < 4; ++k)
            if (l->off & (1u << k)) strcat_s(v, sizeof(v), first ? "" : ","), strcat_s(v, sizeof(v), mag_window_parts[k]), first = false;
    }
    if (l->size) snprintf(part, sizeof(part), " size=%d", l->size), strcat_s(v, sizeof(v), part);
    if (l->font[0]) snprintf(part, sizeof(part), " font=%s", l->font), strcat_s(v, sizeof(v), part);
    if (l->pad) snprintf(part, sizeof(part), " pad=%d", l->pad), strcat_s(v, sizeof(v), part);
    if (l->choices) strcat_s(v, sizeof(v), l->choices == 2 ? " choices=above" : " choices=inside");
    for (int k = 0; k < MAG_INKS; ++k)
        if (l->ink[k]) snprintf(part, sizeof(part), " %s=%06X", mag_window_inks[k], l->ink[k] & 0xFFFFFF), strcat_s(v, sizeof(v), part);
    snprintf(key, sizeof(key), "window_%s", mag_window_names[id]);
    return EdSetSettingKey(key, v[0] ? v + 1 : NULL);
}
// Motorun varsayilan yeri (ui.c, presentation.c, narrative.c, exploration.c, play_kit.c ile ayni).
static void UiWindowDefault(int id, f32 W, f32 H, f32* x, f32* y, f32* w, f32* h) {
    switch (id) {
    case MAG_WIN_TALK: *x = 8, *y = fmaxf(8, H - 242), *w = W - 16, *h = H - *y - 8; break;
    case MAG_WIN_SAY: *x = 20, *y = fmaxf(0, H - 150), *w = W - 40, *h = 130; break;
    case MAG_WIN_TITLE: *x = 24, *y = 24, *w = 620, *h = 80; break;
    case MAG_WIN_HINT: *x = 24, *y = H - 56, *w = W - 48, *h = 36; break;
    case MAG_WIN_INSPECT: *x = 40, *y = 110, *w = 280, *h = 28; break;
    case MAG_WIN_COMBAT: *x = fmaxf(24, W - 360), *y = 24, *w = 336, *h = 140; break;
    case MAG_WIN_NOTE: *w = fminf(480, W - 32), *h = 74, *x = (W - *w) * 0.5f, *y = fmaxf(0, H - 100); break;
    case MAG_WIN_TIP: *w = 240, *h = 40, *x = (W - *w) * 0.5f, *y = H - 148; break;
    case MAG_WIN_CONFIRM: *w = fminf(520, W - 32), *h = 168, *x = (W - *w) * 0.5f, *y = (H - *h) * 0.5f; break;
    case MAG_WIN_HISTORY: *w = fminf(860, W - 40), *h = H - 40, *x = (W - *w) * 0.5f, *y = 20; break;
    case MAG_WIN_SOUND: *w = 260, *h = 40, *x = W - 24 - *w, *y = H - 262 - *h; break;
    case MAG_WIN_AWARD: *w = 300, *h = 60, *x = (W - *w) * 0.5f, *y = 24; break;
    case MAG_WIN_CAPTION: *w = 420, *h = 48, *x = (W - *w) * 0.5f, *y = H - 66; break;
    default: *w = fminf(760, W - 60), *h = fminf(500, H - 60), *x = (W - *w) * 0.5f, *y = (H - *h) * 0.5f; break;
    }
}
static void UiWindowEffective(int id, const MagWindowLook* l, f32 W, f32 H, f32* x, f32* y, f32* w, f32* h) {
    UiWindowDefault(id, W, H, x, y, w, h);
    if (l->has[0]) *x = l->v[0] < 0 ? W + l->v[0] : l->v[0];
    if (l->has[1]) *y = l->v[1] < 0 ? H + l->v[1] : l->v[1];
    if (l->has[2]) *w = l->v[2] <= 0 ? W + l->v[2] : l->v[2];
    if (l->has[3]) *h = l->v[3] <= 0 ? H + l->v[3] : l->v[3];
}
static int ui_wpart = -1; // secili motor yazisi (MSG_*; ornekte cerceveli), -1 yok
// Say kutusunda motorun kendi soyledikleri.
static const int ui_says[] = {MSG_DOOR_LOCKED, MSG_DOOR_CLOSED, MSG_DOOR_ARENA, MSG_SAVED, MSG_SAVE_NEEDS, MSG_SAVE_POINT_ONLY, MSG_DOC_EMPTY, MSG_MINI_FAILED};
enum { UI_SAYS = sizeof(ui_says) / sizeof(ui_says[0]), UI_WTEXTS = 24 };
static int ui_sample_kind[MAG_WINS]; // birden cok hali olan pencerede ornekte gorunen (UiSampleKinds sirasi)
static int UiSampleKinds(int id, const char* const** names) {
    static const char* const talk[] = {"Konuşma ve seçenekler", "Neden kilitli sayfası (F)"};
    static const char* const bag[] = {"Dolu çanta", "Boş çanta"};
    static const char* const mini[] = {"Kilit açma", "Belge karşılaştırma", "Parça hizalama"};
    static const char* const chase[] = {"Süresiz kaçış", "Süreli kaçış"};
    static const char* const boss[] = {"Boss aşaması", "Yenilgi"};
    static const char* const caption[] = {"Alt yazı", "Sahnede seçim"};
    static const char* const history[] = {"Dolu geçmiş", "Boş geçmiş"};
    switch (id) {
    case MAG_WIN_TALK: return *names = talk, 2;
    case MAG_WIN_INVENTORY: return *names = bag, 2;
    case MAG_WIN_MINI: return *names = mini, 3;
    case MAG_WIN_CHASE: return *names = chase, 2;
    case MAG_WIN_BOSS: return *names = boss, 2;
    case MAG_WIN_CAPTION: return *names = caption, 2;
    case MAG_WIN_HISTORY: return *names = history, 2;
    default: return 0;
    }
}
// Yazi pencerenin hangi halinde gorunur; -1: hepsinde.
static int UiKindOfText(int id, int m) {
    switch (id) {
    case MAG_WIN_TALK:
        return m == MSG_CHOICE_NONE || (m >= MSG_TALK_FINISH && m <= MSG_TALK_CONTINUE) || m == MSG_TALK_AUTO || m == MSG_TALK_FAST ? 0 : 1;
    case MAG_WIN_INVENTORY:
        return m == MSG_INV_EMPTY ? 1 : m == MSG_INV_AMOUNT || (m >= MSG_GROUP_GENERAL && m <= MSG_GROUP_QUEST) ? 0 : -1;
    case MAG_WIN_MINI:
        return m == MSG_MINI_TITLE_LOCK || m == MSG_MINI_ANGLE || m == MSG_MINI_FEEL ? 0
               : m == MSG_MINI_TITLE_COMPARE || m == MSG_MINI_MARK                   ? 1
               : m == MSG_MINI_TITLE_ALIGN || m == MSG_MINI_PIECE || m == MSG_MINI_TARGET || m == MSG_MINI_WHEEL ? 2 : -1;
    case MAG_WIN_CHASE: return m == MSG_CHASE_TIMED;
    case MAG_WIN_HISTORY: return m == MSG_HISTORY_EMPTY ? 1 : -1;
    case MAG_WIN_BOSS: return m == MSG_DEFEATED;
    default: return -1;
    }
}
// Ornek: pencere motorun kendi cizimiyle, ornek degerlerle. Yazilar tiklanabilsin diye kutulari kaydedilir (MagUiHitAdd 4:
// MSG_*, pencere, satir).
static int ui_sample_weapon; // can ve silah paneli orneginde gorunen silah (secili silah yazisi)
static void UiWindowDraw(int id, f32 W, f32 H) {
    f32 x, y, w, h;
    UiWindowDefault(id, W, H, &x, &y, &w, &h);
    bool shown = MagWindowRect(id, &x, &y, &w, &h) && !(id == MAG_WIN_COMBAT && UiCombatOff());
    if (!shown && UiCanHide(id)) {
        Text(24, 24, 0x8A9096, "(gizli: oyunda görünmez)");
        return;
    }
    const u32 accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent);
    const int kind = ui_sample_kind[id];
    char line[MAG_TEXT_CUSTOM_BYTES + 64];
    switch (id) {
    case MAG_WIN_COMBAT: {
        f32 left;
        (void)MagDrawCombatPanel(88, 100, 70, 70, 100, ui_sample_weapon, false, &left);
    } break;
    case MAG_WIN_TITLE:
        if (!MagWindowFrame(id, x, y, w, h, 0x20272F)) Rect(x, y, 3, h, accent);
        Text(x + 20, y + 18, MagWindowInk(id, 0xEBE9E3), "Oda başlığı");
        Text(x + 20, y + 50, accent, "Durum yazısı");
        break;
    case MAG_WIN_HINT:
        MagWindowFrame(id, x, y, w, h, 0x20272F);
        Text(x + 16, y + 12, MagWindowInk(id, 0xADB5BC), "İpucu: anahtarı masada ara.");
        break;
    case MAG_WIN_INSPECT: {
        bool framed = mag_windows[id].color || mag_windows[id].image[0];
        if (framed) MagWindowFrame(id, x, y, w, h, 0x20272F);
        (void)snprintf(line, sizeof(line), MagText(MSG_INSPECT), "E");
        MagWindowText(id, MSG_INSPECT, framed ? x + 12 : x, framed ? y + 8 : y, MagWindowInk(id, 0xE6CF98), line);
    } break;
    case MAG_WIN_SAY:
    case MAG_WIN_NOTE:
    case MAG_WIN_TALK: { // motorun kendi yerlesimi ve cizimi (MagTalkPlace, MagTalkFrame, MagDrawChoiceRows)
        const u32 ink = MagWindowInk(id, id == MAG_WIN_TALK ? 0xE1E7EB : 0xD9E2EF);
        bool engine_says = false; // Say kutusunda motorun soyledigi secili: kutuda o yazar
        for (int k = 0; id == MAG_WIN_SAY && k < UI_SAYS; ++k) engine_says = engine_says || ui_wpart == ui_says[k];
        static MnCharacter sample;
        strcpy_s(sample.name, sizeof(sample.name), "Valentin");
        const MnCharacter* who = id == MAG_WIN_NOTE || engine_says ? NULL : &sample;
        const int font = MagTalkFont(id, who);
        MagTalkBox box;
        (void)MagTalkPlace(id, who, font, &box);
        MagUiHitAdd(2, id, -1, -1, box.left, box.top, box.bw, box.bh);
        MagTalkFrame(id, who, &box, id == MAG_WIN_NOTE ? 0x171C20 : id == MAG_WIN_SAY ? 0x20272F : 0x142127);
        if (who && !box.plate) Text(box.left + 16, box.top + 10, accent, sample.name);
        else if (who) MagPresentName(sample.name, box.left, box.top, accent);
        x = box.left, y = box.top, h = box.bh;
        if (id == MAG_WIN_TALK && kind == 1) { // F: secenek neden kilitli
            const bool met = ui_wpart == MSG_WHY_MET, yes = met || ui_wpart == MSG_YES;
            const int only = ui_wpart == MSG_WHY_NOT_HERE || ui_wpart == MSG_WHY_USED ? ui_wpart : -1;
            const int rule = ui_wpart >= MSG_WHY_FLAG && ui_wpart <= MSG_WHY_COUNT ? ui_wpart : MSG_WHY_FLAG;
            f32 tx = x + 16, ty = y + 34;
            if (only >= 0)
                MagWindowText(id, only, tx, ty, ink, MagText((MagMessage)only));
            else {
                const MagMessage state = met ? MSG_WHY_MET : MSG_WHY_UNMET;
                MagWindowText(id, state, tx, ty, ink, MagText(state));
                Text(tx + (f32)TextWidth(MagText(state)), ty, ink, " / dialogue.valentin:12");
                MagWindowText(id, rule, tx, ty + 24, ink, MagText((MagMessage)rule));
                f32 at = tx + (f32)TextWidth(MagText((MagMessage)rule));
                const char* middle = yes ? "[2]: 1 = 1 -> " : "[2]: 0 = 1 -> ";
                Text(at, ty + 24, ink, middle);
                at += (f32)TextWidth(middle);
                MagWindowText(id, yes ? MSG_YES : MSG_NO, at, ty + 24, ink, MagText(yes ? MSG_YES : MSG_NO));
                if (ui_wpart == MSG_WHY_NO_LOG) strcpy_s(line, sizeof(line), MagText(MSG_WHY_NO_LOG));
                else (void)snprintf(line, sizeof(line), MagText(MSG_WHY_LAST_CHANGE), "main.magc", 42, 900LL, 0LL, 1LL);
                const char* log = line;
                while (*log == '\n' || *log == ' ') ++log;
                MagWindowText(id, ui_wpart == MSG_WHY_NO_LOG ? MSG_WHY_NO_LOG : MSG_WHY_LAST_CHANGE, tx, ty + 48, ink, log);
            }
            MagWindowText(id, MSG_WHY_KEYS, x + 16, y + h - 22, accent, MagText(MSG_WHY_KEYS));
            break;
        }
        if (engine_says) {
            (void)snprintf(line, sizeof(line), MagText((MagMessage)ui_wpart), "Anahtar");
            MagPresentDrawRich(line, font, box.width, box.lines, box.x, box.y, ink);
            MagUiHitAdd(4, ui_wpart, id, 0, box.x, box.y, fmaxf(24, (f32)TextWidth(line)), (f32)MagFontLine(font));
        } else
            MagPresentDrawRich(id == MAG_WIN_NOTE ? "Kapı kolu soğuk. Biri az önce buradaymış." : "Bu kutu oyunda böyle görünür.", font, box.width,
                               box.lines, box.x, box.y, ink);
        const bool keys_off = (mag_windows[id].off & MAG_OFF_KEYS) != 0;
        if (id == MAG_WIN_TALK) {
            const MagMessage keys = ui_wpart == MSG_TALK_FINISH ? MSG_TALK_FINISH : ui_wpart == MSG_TALK_CONTINUE ? MSG_TALK_CONTINUE : MSG_TALK_CHOOSE;
            static const MagChoiceRow rows[3] = {{"Anahtar nerede?", true}, {"Sonra konuşalım.", true}, {"Mektubu göster (kilitli seçenek)", false}};
            if (ui_wpart == MSG_CHOICE_NONE || keys == MSG_TALK_CHOOSE)
                MagDrawChoiceRows(&box, font, ink, accent, rows, ui_wpart == MSG_CHOICE_NONE ? 0 : 3, 0);
            // Tus yazisi kapaliysa ornekte yalniz secilince (duzenlenirken) gorunur.
            if (!keys_off || ui_wpart == (int)keys) MagWindowText(id, keys, x + 16, y + h - 20, accent, MagText(keys));
            else MagTalkMoreMark(&box, accent);
            if (ui_wpart == MSG_TALK_AUTO || ui_wpart == MSG_TALK_FAST) MagFlowMarkText(id, &box, (MagMessage)ui_wpart);
        } else if (id == MAG_WIN_SAY && (!keys_off || ui_wpart == MSG_SAY_FINISH || ui_wpart == MSG_SAY_CONTINUE)) {
            const MagMessage keys = ui_wpart == MSG_SAY_FINISH ? MSG_SAY_FINISH : MSG_SAY_CONTINUE;
            (void)snprintf(line, sizeof(line), MagText(keys), "E");
            MagWindowText(id, keys, box.x, y + h - 24, accent, line);
        } else
            MagTalkMoreMark(&box, accent);
    } break;
    case MAG_WIN_TIP: { // tus kapagi: secili tus adi, yoksa etkilesim tusu
        // Yazilar adla eslesir: araya yeni yazi girince (PAD_STICK) sira kaymaz.
        static const char* const keys[MSG_COUNT] = {[MSG_KEY_SPACE] = "space", [MSG_KEY_MOUSE] = "mouse", [MSG_KEY_RIGHT_MOUSE] = "right_mouse",
                                                    [MSG_KEY_UP] = "UP", [MSG_KEY_DOWN] = "DOWN", [MSG_KEY_LEFT] = "LEFT", [MSG_KEY_RIGHT] = "RIGHT"};
        const char* key = ui_wpart >= 0 && ui_wpart < MSG_COUNT ? keys[ui_wpart] : NULL;
        const bool named = key || ui_wpart == MSG_PAD_STICK;
        if (ui_wpart == MSG_PAD_STICK)
            snprintf(line, sizeof(line), "%s: örnek istem.", MagText(MSG_PAD_STICK));
        else
            snprintf(line, sizeof(line), "{key %s} bas: örnek istem.", key ? key : "use");
        f32 tx = 0, ty = 0;
        MagDrawTipView(line, &tx, &ty);
        if (named) MagUiHitAdd(4, ui_wpart, id, 0, tx, ty, (f32)TextWidth(MagText((MagMessage)ui_wpart)), (f32)MagFontLine(MagWindowFont(id)));
    } break;
    case MAG_WIN_HISTORY: {
        static const MagHistoryRow rows[] = {{"Kate", "Kapıyı kim açtı?", MAG_LINE_NODE}, {"Valentin", "Ben açtım. Sen uyuyordun, seni uyandırmak istemedim.", MAG_LINE_NODE},
                                             {"", "Bana yalan söyleme.", MAG_LINE_CHOICE}, {"Valentin", "Peki. Kapı zaten açıktı.", MAG_LINE_NODE}, {"", "Kapı kolu soğuk.", MAG_LINE_SAY}};
        MagDrawHistoryView(rows, kind ? 0 : 5, 0);
    } break;
    case MAG_WIN_CAPTION: { // alt yazi, istenirse secim, sag ustte secili (yoksa basili tut) gecme yazisi
        static MnCharacter sample;
        strcpy_s(sample.name, sizeof(sample.name), "Valentin");
        const f32 top = MagDrawCaptionView(&sample, "Sis kalkmadan kapıya varmalıyız.", H - 18, 1, true);
        static const char* const rows[] = {"Kapıyı aç", "Geri dön"};
        if (kind == 1) MagDrawCaptionChoices(rows, 2, 0, top);
        MagDrawSkipHint(ui_wpart == MSG_CINEMA_SKIP || ui_wpart == MSG_CINEMA_NEXT ? ui_wpart : MSG_CINEMA_HOLD, 0.45f, 1);
    } break;
    case MAG_WIN_CONFIRM: MagDrawConfirmView("Kaydedilmemiş ilerleme kaybolur. Çıkılsın mı?", MagText(MSG_CONFIRM_YES), MagText(MSG_CONFIRM_NO), ui_wpart == MSG_CONFIRM_YES); break;
    case MAG_WIN_READER:
        MagDrawReaderView("Mektup", "Belgenin metni burada satır satır okunur; uzun satır kâğıdın genişliğine göre bölünür.\\n\\nYeni paragraf.", "",
                          0, 3);
        break;
    case MAG_WIN_INVENTORY: {
        const MagInvLayout l = MagInvPlace();
        MagInvView v = {.selected = 0, .hover = -1, .pages = 1, .amount = 2, .image = -1, .group = ITEM_KEY};
        if (ui_wpart >= MSG_GROUP_GENERAL && ui_wpart <= MSG_GROUP_QUEST) v.group = ui_wpart - MSG_GROUP_GENERAL;
        for (int k = 0; kind == 0 && k < 3 && MagScreenSampleItem(k); ++k, ++v.count) {
            v.slot[k].name = MagScreenSampleItem(k), v.slot[k].amount = k ? 1 : 2;
            v.slot[k].image = mag_items[k].defined ? mag_items[k].image : -1;
        }
        if (v.count) v.name = v.slot[0].name, v.image = v.slot[0].image, v.text = mag_items[0].defined && mag_item_extra[0].about[0] ? MagItemText(0, true) : "Eşyanın açıklaması burada yazar. Uzun metin satırlara bölünür.";
        MagDrawInventoryView(&l, &v);
    } break;
    case MAG_WIN_MINI: {
        MagMiniView v = {.type = kind, .difficulty = 2, .tries = 3, .seconds = ui_wpart == MSG_MINI_STATUS_FREE ? -1 : 20, .cursor = 1,
                         .wheels = {2, 5, 1}, .targets = {4, 5, 7}, .rows = 3, .marks = 2, .position = 35,
                         .left = {"Ad: Valentin", "Yaş: 34", "Şehir: Londra"}, .right = {"Ad: Valentin", "Yaş: 43", "Şehir: Londra"}};
        MagDrawMiniView(&v);
    } break;
    case MAG_WIN_HIDDEN: MagKitNotice(id, MSG_HIDDEN, MagText(MSG_HIDDEN)); break;
    case MAG_WIN_SAVE: {
        const int m = ui_wpart >= MSG_SAVING && ui_wpart <= MSG_LOAD_PARTIAL ? ui_wpart : MSG_SAVED;
        MagKitNotice(id, m, MagText((MagMessage)m));
    } break;
    case MAG_WIN_SOUND: {
        static const char* const heard[2] = {"yağmur cama vuruyor", "kapı gıcırdar"};
        static const int side[2] = {0, 1};
        MagDrawCaptionLines(heard, side, 2);
    } break;
    case MAG_WIN_AWARD: MagDrawAwardNote(-1, ed.project.award_count ? ed.project.awards[0].title : "İlk adım", 1); break;
    case MAG_WIN_CHASE:
        (void)snprintf(line, sizeof(line), MagText(MSG_CHASE_TIMED), 12);
        MagKitNotice(id, kind ? MSG_CHASE_TIMED : MSG_CHASE, kind ? line : MagText(MSG_CHASE));
        break;
    case MAG_WIN_BARK: MagPresentBubble("Bu gece hava çok soğuk, değil mi?", W * 0.5f, H * 0.5f); break;
    case MAG_WIN_BOSS: {
        f32 left, note = MagCombatNoteY(MagDrawCombatPanel(88, 100, 70, 70, 100, 0, false, &left));
        (void)snprintf(line, sizeof(line), MagText(MSG_BOSS_PHASE), 1);
        MagDrawCombatNote(kind ? MSG_DEFEATED : MSG_BOSS_PHASE, kind ? MagText(MSG_DEFEATED) : line, left, note - 8);
    } break;
    default: break;
    }
}
// Motor yazilari (ayar 'text KIMLIK metin'): onbellek ve tek satir duzenleyici (Motorun yazilari listesi ve pencere paneli).
static char ui_custom_text[MSG_COUNT][MAG_TEXT_CUSTOM_BYTES];
static bool ui_custom_has[MSG_COUNT];
static void UiCustomRefresh(void) {
    static unsigned rev = 0xFFFFFFFFu;
    static int count = -1;
    if (rev == ed_revision && count == ed.project.count) return;
    rev = ed_revision, count = ed.project.count;
    for (int m = 0; m < MSG_COUNT; ++m) {
        char key[80];
        snprintf(key, sizeof(key), "text %s", mag_message_ids[m]);
        ui_custom_has[m] = EdSettingValue(key, ui_custom_text[m], sizeof(ui_custom_text[m]));
    }
}
static const char* UiMsgNow(int m) {
    UiCustomRefresh();
    return ui_custom_has[m] ? ui_custom_text[m] : mag_message_text[m][0];
}
static char ui_text_keep[MSG_COUNT][MAG_TEXT_CUSTOM_BYTES];
static void UiTextsIn(void) {
    UiCustomRefresh();
    memcpy(ui_text_keep, mag_text_custom, sizeof(ui_text_keep));
    for (int m = 0; m < MSG_COUNT; ++m) {
        strcpy_s(mag_text_custom[m], MAG_TEXT_CUSTOM_BYTES, ui_custom_has[m] ? ui_custom_text[m] : "");
        if (shf.edit == ShId("ui.text_msg", m) && shu.focus == shf.edit && MagTextFormatOk(shf.text, mag_message_text[m][0]))
            strncpy_s(mag_text_custom[m], MAG_TEXT_CUSTOM_BYTES, shf.text, _TRUNCATE);
    }
}
static void UiTextsOut(void) {
    memcpy(mag_text_custom, ui_text_keep, sizeof(ui_text_keep));
}
// Her motor yazisi: oyunda nerede gorunur; yer tutuculari sirayla "aciklama=ornek deger".
static const struct {
    const char* where;
    const char* args[5];
} ui_text_help[MSG_COUNT] = {
    [MSG_CINEMA_HOLD] = {"Ara sahnede sağ üstte: atlamak için tuşu basılı tutmak gerekirken. {key use} oyuncunun etkileşim tuşu olur."},
    [MSG_CINEMA_SKIP] = {"Ara sahnede sağ üstte: tek basışta atlanan sahnede. {key use} oyuncunun etkileşim tuşu olur."},
    [MSG_CINEMA_NEXT] = {"Ara sahnede sağ üstte: sahne oyuncunun tuşunu beklerken. {key use} oyuncunun etkileşim tuşu olur."},
    [MSG_CONFIRM_YES] = {"Onay kutusunun sol düğmesi (öğenin kendi yazısı yoksa)."},
    [MSG_CONFIRM_NO] = {"Onay kutusunun sağ düğmesi: işi yapmadan kapatır (öğenin kendi yazısı yoksa)."},
    [MSG_ACT_LEFT] = {"Tuşlar listesinde: sola yürüme."},
    [MSG_ACT_RIGHT] = {"Tuşlar listesinde: sağa yürüme."},
    [MSG_ACT_UP] = {"Tuşlar listesinde: yukarı yürüme."},
    [MSG_ACT_DOWN] = {"Tuşlar listesinde: aşağı yürüme."},
    [MSG_ACT_RUN] = {"Tuşlar listesinde: koşma."},
    [MSG_ACT_USE] = {"Tuşlar listesinde: kullanma ve konuşma."},
    [MSG_ACT_ATTACK] = {"Tuşlar listesinde: saldırı."},
    [MSG_ACT_DODGE] = {"Tuşlar listesinde: atılma."},
    [MSG_ACT_MENU] = {"Tuşlar listesinde: duraklatma ve geri."},
    [MSG_KEY_WAIT] = {"Tuşlar listesinde: seçilen işin yeni tuşu beklenirken."},
    [MSG_KEY_NONE] = {"Tuşlar listesinde: tuşu olmayan iş."},
    [MSG_INSPECT] = {"İncelenebilir bir nesnenin yanındayken ekranda çıkan yazı.", {"etkileşim tuşu=E"}},
    [MSG_SAY_CONTINUE] = {"Say kutusunun altında: yazı bitti, devam tuşu.", {"etkileşim tuşu=E"}},
    [MSG_SAY_FINISH] = {"Say kutusunun altında: yazı hâlâ yazılıyor, tuş hemen tamamlar.", {"etkileşim tuşu=E"}},
    [MSG_CHOICE_NONE] = {"Konuşmada açık seçenek kalmadığında."},
    [MSG_WHY_KEYS] = {"Seçeneğin neden kilitli olduğunu gösteren sayfanın tuşları (F)."},
    [MSG_TALK_FINISH] = {"Konuşma kutusunun altında: yazı hâlâ yazılıyor."},
    [MSG_TALK_CHOOSE] = {"Konuşma kutusunun altında: seçenekler açıkken."},
    [MSG_TALK_CONTINUE] = {"Konuşma kutusunun altında: yazı bitti, devam tuşu."},
    [MSG_WHY_NOT_HERE] = {"Neden sayfası (F): seçenek bu adımda yok."},
    [MSG_WHY_USED] = {"Neden sayfası (F): seçenek bir kez kullanılabilir."},
    [MSG_WHY_MET] = {"Neden sayfası (F): koşullar tamam."},
    [MSG_WHY_UNMET] = {"Neden sayfası (F): eksik koşul var."},
    [MSG_WHY_FLAG] = {"Neden sayfasında koşulun türü: bayrak."},
    [MSG_WHY_VALUE] = {"Neden sayfasında koşulun türü: sayı değeri."},
    [MSG_WHY_ITEM] = {"Neden sayfasında koşulun türü: eşya."},
    [MSG_WHY_QUEST_STATUS] = {"Neden sayfasında koşulun türü: görevin durumu."},
    [MSG_WHY_QUEST_STEP] = {"Neden sayfasında koşulun türü: görevin adımı."},
    [MSG_WHY_COUNT] = {"Neden sayfasında koşulun türü: oynanış sayacı (ölüm, süre ...)."},
    [MSG_YES] = {"Neden sayfasında bayrağın değeri."},
    [MSG_NO] = {"Neden sayfasında bayrağın değeri."},
    [MSG_WHY_LAST_CHANGE] = {"Neden sayfası (F): değerin son değiştiği yer.",
                             {"dosyanın adı=main.magc", "satır=42", "oyun adımı=900", "eski değer=0", "yeni değer=1"}},
    [MSG_WHY_NO_LOG] = {"Neden sayfası (F): eski değişim kaydı yok."},
    [MSG_INV_TITLE] = {"Motorun kendi envanterinin başlığı."},
    [MSG_INV_HINT] = {"Motorun kendi envanteri: eşya seçilmemişken."},
    [MSG_INV_EMPTY] = {"Motorun kendi envanteri: çanta boşken."},
    [MSG_INV_BACK] = {"Motorun kendi envanteri: önceki sayfa düğmesi."},
    [MSG_INV_NEXT] = {"Motorun kendi envanteri: sonraki sayfa düğmesi."},
    [MSG_INV_CLOSE] = {"Motorun kendi envanteri: kapatma tuşu."},
    [MSG_INV_AMOUNT] = {"Envanterde seçili eşyanın adedi.", {"eşyanın adedi=2"}},
    [MSG_GROUP_GENERAL] = {"Envanterde eşya grubunun adı."},
    [MSG_GROUP_KEY] = {"Envanterde eşya grubunun adı: anahtarlar."},
    [MSG_GROUP_CONSUMABLE] = {"Envanterde eşya grubunun adı: kullanınca biten eşyalar."},
    [MSG_GROUP_QUEST] = {"Envanterde eşya grubunun adı: görev eşyaları."},
    [MSG_MINI_ANGLE] = {"Kilit açma mini oyunu: tuşlar."},
    [MSG_MINI_FEEL] = {"Kilit açma mini oyunu: çubuğun anlamı."},
    [MSG_MINI_PIECE] = {"Parça döndürme mini oyunu: tuşlar."},
    [MSG_MINI_TARGET] = {"Parça döndürme mini oyunu: şimdiki ve istenen durum."},
    [MSG_MINI_MARK] = {"Farklı satırı bulma mini oyunu: tuşlar."},
    [MSG_MINI_CONFIRM] = {"Mini oyunların altında: onay ve vazgeç tuşları."},
    [MSG_MINI_PAUSED] = {"Mini oyun açıkken üstte."},
    [MSG_MINI_FAILED] = {"Mini oyun kaybedilince."},
    [MSG_DEFEATED] = {"Can bitince, can ve silah panelinin altında."},
    [MSG_QUEST_NONE] = {"Görev listesinde görevin durumu."},
    [MSG_QUEST_ACTIVE] = {"Görev listesinde görevin durumu."},
    [MSG_QUEST_DONE] = {"Görev listesinde görevin durumu."},
    [MSG_QUEST_FAILED] = {"Görev listesinde görevin durumu."},
    [MSG_HISTORY] = {"Konuşma geçmişinin başlığı."},
    [MSG_HISTORY_KEYS] = {"Konuşma geçmişinin altındaki tuşlar.", {"geçmişi kapatan tuş=TAB"}},
    [MSG_HISTORY_EMPTY] = {"Konuşma geçmişi: henüz kimse konuşmadıysa."},
    [MSG_TALK_AUTO] = {"Konuşma kutusunun sağ üstünde: yazı kendiliğinden ilerlerken."},
    [MSG_TALK_FAST] = {"Konuşma kutusunun sağ üstünde: okunmuş konuşma hızla geçilirken."},
    [MSG_SLOT_AUTO] = {"Kaydet / yükle ekranında oyunun kendi yazdığı yuvanın adı."},
    [MSG_SLOT_AUTO_ONLY] = {"Oyuncu otomatik kaydın üstüne kaydetmek isteyince."},
    [MSG_SLOT] = {"Kaydet / yükle ekranında kayıt yuvasının adı.", {"yuva sırası=1"}},
    [MSG_SLOT_EMPTY] = {"Kaydet / yükle ekranında boş yuva."},
    [MSG_SAVED] = {"Oyun kaydedilince kısa bildirim."},
    [MSG_AWARD] = {"Başarım bildiriminin küçük üst yazısı."},
    [MSG_AWARD_DONE] = {"Başarımlar listesinde: kazanılanın durumu ({ROW.status})."},
    [MSG_AWARD_LOCKED] = {"Başarımlar listesinde: kazanılmayanın durumu ({ROW.status})."},
    [MSG_AWARD_HIDDEN] = {"Başarımlar listesinde: gizli başarımın adının yerinde."},
    [MSG_SAVING] = {"Kayıt sürerken (Kayıt bildirimi)."},
    [MSG_LOADING] = {"Kayıt açılırken (Kayıt bildirimi)."},
    [MSG_SAVE_FAILED] = {"Kayıt yazılamayınca: disk dolu ya da klasöre yazılamıyor."},
    [MSG_LOAD_FAILED] = {"Kayıt dosyası yok, bozuk ya da başka bir oyunun olunca."},
    [MSG_LOAD_PARTIAL] = {"Oyun güncellendikten sonra eski kayıt açılınca: ilerleme gelir, oda baştan başlar."},
    [MSG_SAVE_NEEDS] = {"Kayıt eşyası yokken kaydetmek istenince.", {"gereken eşyanın adı=Mürekkep"}},
    [MSG_SAVE_POINT_ONLY] = {"Kayıt noktasından uzakta kaydetmek istenince."},
    [MSG_DOC_EMPTY] = {"Sayfası olmayan belge açılınca."},
    [MSG_DOC_HINT] = {"Belge okuyucunun altında.", {"açık sayfa=1", "sayfa sayısı=3"}},
    [MSG_COMBINE_PICK] = {"Eşya birleştirirken: ilk eşya seçildi, ikincisi bekleniyor.", {"ilk eşyanın adı=Şişe"}},
    [MSG_COMBINED] = {"İki eşya birleşince.", {"oluşan eşyanın adı=Meşale"}},
    [MSG_COMBINE_NONE] = {"Birleşmeyen iki eşya seçilince."},
    [MSG_HIDDEN] = {"Oyuncu gizlenme yerindeyken."},
    [MSG_CHASE] = {"Kovalama başlayınca."},
    [MSG_HUD_HEALTH] = {"Can ve silah panelinde, can çubuğunun üstündeki yazı.", {"oyuncunun şimdiki canı=88", "en çok can=100"}},
    [MSG_HUD_STAMINA] = {"Can ve silah panelinde, dayanıklılık çubuğunun altındaki yazı.", {"oyuncunun şimdiki dayanıklılığı=70"}},
    [MSG_WEAPON_FIST] = {"Panelin en altında, oyuncu silahsızken."},
    [MSG_WEAPON_KNIFE] = {"Panelin en altında, elinde bıçak varken."},
    [MSG_WEAPON_SWORD] = {"Panelin en altında, elinde kılıç varken."},
    [MSG_WEAPON_LONGSWORD] = {"Panelin en altında, elinde uzun kılıç varken."},
    [MSG_WEAPON_SPEAR] = {"Panelin en altında, elinde mızrak varken."},
    [MSG_INV_PAGE] = {"Motorun kendi envanteri: sayfa sayısı.", {"açık sayfa=1", "sayfa sayısı=2"}},
    [MSG_LIST_EMPTY] = {"Ekranlardaki listede gösterilecek bir şey yokken (öğenin kendi yazısı yoksa)."},
    [MSG_QUESTS_EMPTY] = {"Görev listesi boşken (öğenin kendi yazısı yoksa)."},
    [MSG_QUEST_STEP] = {"Görevler ekranında görevin adımı.", {"şimdiki adım=1", "adım sayısı=3"}},
    [MSG_DOOR_LOCKED] = {"Kilitli kapıya anahtarsız gelince Say kutusunda.", {"gereken eşyanın adı=Anahtar"}},
    [MSG_DOOR_CLOSED] = {"Koşulu henüz tutmayan kapıda (Ne zaman var), Say kutusunda.", {0}},
    [MSG_DOOR_ARENA] = {"Boss dövüşü sürerken kapanan kapıda, Say kutusunda.", {0}},
    [MSG_MINI_TITLE_LOCK] = {"Kilit açma mini oyununun başlığı."},
    [MSG_MINI_TITLE_COMPARE] = {"Farklı satırı bulma mini oyununun başlığı."},
    [MSG_MINI_TITLE_ALIGN] = {"Parça döndürme mini oyununun başlığı."},
    [MSG_MINI_STATUS] = {"Mini oyunda başlığın altında, süre varken.", {"kalan deneme=3", "kalan saniye=20"}},
    [MSG_MINI_STATUS_FREE] = {"Mini oyunda başlığın altında, süre yokken.", {"kalan deneme=3"}},
    [MSG_MINI_WHEEL] = {"Parça döndürme mini oyununda parçanın içinde.", {"şimdiki durum=2", "istenen durum=5"}},
    [MSG_CHASE_TIMED] = {"Süreli kovalamada, ekranın üstünde.", {"kalan saniye=12"}},
    [MSG_BOSS_PHASE] = {"Boss dövüşünde, can ve silah panelinin altında.", {"boss'un aşaması=1"}},
    [MSG_KEY_SPACE] = {"Tuş istemlerinde ve metindeki {key ...} yerinde boşluk tuşunun adı."},
    [MSG_KEY_MOUSE] = {"Tuş istemlerinde sol fare düğmesinin adı."},
    [MSG_KEY_RIGHT_MOUSE] = {"Tuş istemlerinde sağ fare düğmesinin adı."},
    [MSG_PAD_STICK] = {"Oyun koluyla oynarken, yürüme tuşlarının ({key move}) yerinde."},
    [MSG_KEY_UP] = {"Tuş istemlerinde yukarı okun adı."},
    [MSG_KEY_DOWN] = {"Tuş istemlerinde aşağı okun adı."},
    [MSG_KEY_LEFT] = {"Tuş istemlerinde sol okun adı."},
    [MSG_KEY_RIGHT] = {"Tuş istemlerinde sağ okun adı."},
};
// Bir sonraki yer tutucu (%d, %s, %.95s, %lld): baslangic ve bitis bayti; yoksa false.
static bool UiPlaceholder(const char* s, int from, int* start, int* end) {
    for (int i = from; s[i]; ++i) {
        if (s[i] != '%') continue;
        int k = i + 1;
        if (s[k] == '%') {
            i = k;
            continue;
        }
        while (s[k] && strchr("0123456789.-+l", s[k])) ++k;
        if (!s[k]) return false;
        *start = i, *end = k + 1;
        return true;
    }
    return false;
}
// Yazinin ipucu: nerede gorunur, her yer tutucu ne yazar, oyundaki ornek. over >= 0: imlecin ustundeki yer tutucu.
static void UiEngineTextHint(int m, const char* text, int over, char* out, size_t cap) {
    char sample[400] = "", rows[400] = "", row[160];
    int at = 0, start, end, n = 0;
    while (UiPlaceholder(text, at, &start, &end)) {
        const char* arg = n < 5 && ui_text_help[m].args[n] ? ui_text_help[m].args[n] : "motorun yazdığı değer=?";
        const char* eq = strchr(arg, '=');
        int d = eq ? (int)(eq - arg) : (int)strlen(arg);
        snprintf(row, sizeof(row), "\n%s%.*s : %.*s (ör. %s)", over == n ? "\x01" : "", end - start, text + start, d, arg, eq ? eq + 1 : "?");
        strncat_s(rows, sizeof(rows), row, _TRUNCATE);
        snprintf(row, sizeof(row), "%.*s%s", start - at, text + at, eq ? eq + 1 : "?");
        strncat_s(sample, sizeof(sample), row, _TRUNCATE);
        at = end, ++n;
    }
    strncat_s(sample, sizeof(sample), text + at, _TRUNCATE);
    snprintf(out, cap, "%s%s%s%s%s", ui_text_help[m].where ? ui_text_help[m].where : mag_message_ids[m], rows,
             n ? "\nOyunda: " : "", n ? sample : "", n ? "\nBu işaretleri silme, sıralarını değiştirme: motor yerine değeri yazar." : "");
}
// Bir motor yazisinin satiri: etiket, yazi alani (yazinca kaydolur, bos yerlesige dondurur); degistirildiyse altinda yerlesik.
static void UiEngineTextRow(AnRows* L, int m, const char* label_or_null) {
    UiCustomRefresh();
    const char* builtin = mag_message_text[m][0];
    char now[MAG_TEXT_CUSTOM_BYTES], label[96];
    bool custom = ui_custom_has[m];
    uint64_t id = ShId("ui.text_msg", m);
    strcpy_s(now, sizeof(now), custom ? ui_custom_text[m] : builtin);
    snprintf(label, sizeof(label), "%s%s", custom ? "● " : "", label_or_null ? label_or_null : mag_message_ids[m]);
    if (AnTxt(L, "ui.text_msg", m, label, now, sizeof(now))) {
        char key[80];
        snprintf(key, sizeof(key), "text %s", mag_message_ids[m]);
        bool reset = !now[0] || !strcmp(now, builtin);
        if (!reset && strchr(now, '#')) {
            (void)EdFail("Yazıda # olamaz (ayar dosyasında yorum başlar).");
            UiStatus(false, "");
        } else if (!reset && !MagTextFormatOk(now, builtin)) {
            char msg[200];
            snprintf(msg, sizeof(msg), "Kaydedilmedi: işaretler aynı sırada kalmalı (motorunki: %s)", builtin);
            (void)EdFail(msg);
            UiStatus(false, msg);
        } else
            UiStatus(EdSetSettingKey(key, reset ? NULL : now), reset ? "Motorun yazısına döndü." : "Yazı kaydedildi (Ctrl+Z geri alır).");
    }
    if (shu.focus == id) ui_wpart = m; // ornekte de secili
    ShRect r = L->last;
    if (AnShown(L, r) && ShHover(r)) { // ipucu: yazinin yeri; %d'nin ustunde o isaretin anlami vurgulu
        f32 split = ShFieldSplit(r, label);
        ShRect box = {r.x + split, r.y, r.w - split, r.h};
        const char* text = shu.focus == id ? shf.text : custom ? ui_custom_text[m] : builtin;
        int over = -1, at = 0, start, end;
        if (ShHover(box)) {
            int byte = ShFieldAt(box, text, shu.focus == id ? shf.view : 0, shu.in.mx);
            for (int n = 0; UiPlaceholder(text, at, &start, &end); at = end, ++n)
                if (byte >= start && byte <= end && text[byte]) over = n;
            if (!text[byte] && at == byte && at) { // yazinin sonundaki isaret: imlec onun ustunde mi
                f32 x0 = box.x + ShDp(6) + ShFieldWidth(text, 0, start), x1 = box.x + ShDp(6) + ShFieldWidth(text, 0, end);
                if (shu.in.mx >= x0 && shu.in.mx <= x1) over = 99;
            }
            if (over == 99) {
                over = -1;
                for (at = 0; UiPlaceholder(text, at, &start, &end); at = end) ++over;
            }
        }
        char hint[600];
        UiEngineTextHint(m, text, over, hint, sizeof(hint));
        ShHint(r, hint);
    }
    if (custom) {
        ShRect hint = AnNext(L);
        if (AnShown(L, hint)) {
            char was[200];
            snprintf(was, sizeof(was), "Motorun yazısı: %s", builtin);
            ShPvLine((ShRect){hint.x + ShDp(8), hint.y, hint.w - ShDp(8), hint.h}, 11, shu.theme.dim, was);
        }
    }
}
// Motor penceresinin icindeki yazilar (sirasiyla).
static int UiWindowTexts(int id, int* out, const char** labels) {
    int n = 0;
#define UW(m_, l_) (out[n] = (m_), labels[n++] = (l_))
    switch (id) {
    case MAG_WIN_COMBAT:
        UW(MSG_HUD_HEALTH, "Yazı"), UW(MSG_HUD_STAMINA, "Yazı"), UW(MSG_WEAPON_FIST, "Silahsızken");
        UW(MSG_WEAPON_KNIFE, "Bıçak"), UW(MSG_WEAPON_SWORD, "Kılıç"), UW(MSG_WEAPON_LONGSWORD, "Uzun kılıç");
        UW(MSG_WEAPON_SPEAR, "Mızrak");
        break;
    case MAG_WIN_TALK:
        if (ui_sample_kind[id] == 1) {
            UW(MSG_WHY_UNMET, "Koşul eksik"), UW(MSG_WHY_MET, "Koşullar tamam"), UW(MSG_WHY_NOT_HERE, "Bu adımda yok");
            UW(MSG_WHY_USED, "Bir kez seçilmiş"), UW(MSG_WHY_FLAG, "Tür: bayrak"), UW(MSG_WHY_VALUE, "Tür: değer");
            UW(MSG_WHY_ITEM, "Tür: eşya"), UW(MSG_WHY_QUEST_STATUS, "Tür: görev durumu"), UW(MSG_WHY_QUEST_STEP, "Tür: görev adımı");
            UW(MSG_WHY_COUNT, "Tür: sayaç");
            UW(MSG_YES, "Evet"), UW(MSG_NO, "Hayır"), UW(MSG_WHY_LAST_CHANGE, "Son değişiklik"), UW(MSG_WHY_NO_LOG, "Kayıt yoksa");
            UW(MSG_WHY_KEYS, "Alttaki tuşlar");
            break;
        }
        UW(MSG_TALK_CONTINUE, "Devam"), UW(MSG_TALK_FINISH, "Tamamla"), UW(MSG_TALK_CHOOSE, "Seçenek seç");
        UW(MSG_CHOICE_NONE, "Uygun seçenek yok"), UW(MSG_TALK_AUTO, "Kendiliğinden ilerlerken"), UW(MSG_TALK_FAST, "Hızlı geçerken");
        break;
    case MAG_WIN_SAY:
        UW(MSG_SAY_CONTINUE, "Devam"), UW(MSG_SAY_FINISH, "Tamamla"), UW(MSG_DOOR_LOCKED, "Kilitli kapı"), UW(MSG_DOOR_CLOSED, "Kapalı kapı"), UW(MSG_DOOR_ARENA, "Boss dövüşünde kapı"), UW(MSG_SAVED, "Kaydedilince");
        UW(MSG_SAVE_NEEDS, "Kayıt eşyası yok"), UW(MSG_SAVE_POINT_ONLY, "Kayıt noktası değil"), UW(MSG_DOC_EMPTY, "Belge boşsa");
        UW(MSG_MINI_FAILED, "Mini oyun bitti");
        break;
    case MAG_WIN_INSPECT: UW(MSG_INSPECT, "İncele yazısı"); break;
    case MAG_WIN_HISTORY: UW(MSG_HISTORY, "Başlık"), UW(MSG_HISTORY_KEYS, "Alttaki tuşlar"), UW(MSG_HISTORY_EMPTY, "Boşken"); break;
    case MAG_WIN_READER: UW(MSG_DOC_HINT, "Alt satır"); break;
    case MAG_WIN_INVENTORY:
        UW(MSG_INV_TITLE, "Başlık"), UW(MSG_INV_HINT, "Başlığın altı"), UW(MSG_INV_EMPTY, "Çanta boşken"), UW(MSG_INV_AMOUNT, "Eşyanın adedi");
        UW(MSG_GROUP_GENERAL, "Tür: genel"), UW(MSG_GROUP_KEY, "Tür: anahtar"), UW(MSG_GROUP_CONSUMABLE, "Tür: tüketilen");
        UW(MSG_GROUP_QUEST, "Tür: görev"), UW(MSG_INV_BACK, "Önceki sayfa"), UW(MSG_INV_NEXT, "Sonraki sayfa"), UW(MSG_INV_PAGE, "Sayfa sayısı");
        UW(MSG_INV_CLOSE, "Kapatma tuşu");
        break;
    case MAG_WIN_MINI:
        if (ui_sample_kind[id] == 0) UW(MSG_MINI_TITLE_LOCK, "Başlık"), UW(MSG_MINI_ANGLE, "Tuşlar"), UW(MSG_MINI_FEEL, "Çubuğun altı");
        else if (ui_sample_kind[id] == 1) UW(MSG_MINI_TITLE_COMPARE, "Başlık"), UW(MSG_MINI_MARK, "Tuşlar");
        else UW(MSG_MINI_TITLE_ALIGN, "Başlık"), UW(MSG_MINI_PIECE, "Tuşlar"), UW(MSG_MINI_WHEEL, "Parçanın içi"), UW(MSG_MINI_TARGET, "Parçaların altı");
        UW(MSG_MINI_STATUS, "Süre varken"), UW(MSG_MINI_STATUS_FREE, "Süre yokken"), UW(MSG_MINI_CONFIRM, "Onay tuşları");
        UW(MSG_MINI_PAUSED, "Ekranın altı");
        break;
    case MAG_WIN_CONFIRM: UW(MSG_CONFIRM_YES, "Onay düğmesi"), UW(MSG_CONFIRM_NO, "Vazgeçme düğmesi"); break;
    case MAG_WIN_HIDDEN: UW(MSG_HIDDEN, "Yazı"); break;
    case MAG_WIN_AWARD: UW(MSG_AWARD, "Üst yazı"); break;
    case MAG_WIN_SAVE:
        UW(MSG_SAVED, "Kaydedilince"), UW(MSG_SAVING, "Kaydedilirken"), UW(MSG_LOADING, "Yüklenirken"), UW(MSG_SAVE_FAILED, "Kaydedilemeyince");
        UW(MSG_LOAD_FAILED, "Yüklenemeyince"), UW(MSG_LOAD_PARTIAL, "Oyun değişmişse");
        break;
    case MAG_WIN_CHASE: UW(MSG_CHASE, "Süre yokken"), UW(MSG_CHASE_TIMED, "Süre varken"); break;
    case MAG_WIN_BOSS: UW(MSG_BOSS_PHASE, "Boss aşaması"), UW(MSG_DEFEATED, "Yenilince"); break;
    case MAG_WIN_TIP:
        UW(MSG_KEY_SPACE, "Boşluk tuşu"), UW(MSG_KEY_MOUSE, "Sol fare"), UW(MSG_KEY_RIGHT_MOUSE, "Sağ fare"), UW(MSG_KEY_UP, "Yukarı ok");
        UW(MSG_KEY_DOWN, "Aşağı ok"), UW(MSG_KEY_LEFT, "Sol ok"), UW(MSG_KEY_RIGHT, "Sağ ok"), UW(MSG_PAD_STICK, "Oyun kolunda yürüme");
        break;
    case MAG_WIN_CAPTION: UW(MSG_CINEMA_HOLD, "Basılı tutunca geçilen"), UW(MSG_CINEMA_SKIP, "Tek basışla geçilen"), UW(MSG_CINEMA_NEXT, "Tuş beklerken"); break;
    default: break;
    }
#undef UW
    return n;
}
static bool UiHudShowsHealth(void) { // projenin HUD ekraninda can gostergesi var mi (panelle birlikte iki can olur)
    char v[96];
    if (!EdSettingValue("hud", v, sizeof(v))) return false;
    const MagScreenDef* d = MagScreenDefOf(EdFindAsset(v));
    for (int i = 0; d && d->ok && i < d->count; ++i)
        if ((d->item[i].kind == SC_GAUGE || d->item[i].kind == SC_TEXT) && !strcmp(d->item[i].bind, "HEALTH")) return true;
    return false;
}
// Ornekte pencereyi surukleme: govdeden tasi, sag alt koseden boyutlandir; birakinca ayara yazilir (bir geri al adimi).
static struct {
    int mode, id; // 0 yok, 1 tasi, 2 boyut
    bool moved;
    f32 mx, my, x, y, w, h; // baslangic: imlec (ekran) ve pencere (oyun pikseli)
} ui_wdrag;
static void UiWindowDragLook(MagWindowLook* l, f32 s, f32 W, f32 H) {
    f32 dx = (shu.in.mx - ui_wdrag.mx) / s, dy = (shu.in.my - ui_wdrag.my) / s;
    if (ui_wdrag.mode == 1) {
        f32 x = floorf(fmaxf(0, fminf(ui_wdrag.x + dx, W - ui_wdrag.w)) + 0.5f);
        f32 y = floorf(fmaxf(0, fminf(ui_wdrag.y + dy, H - ui_wdrag.h)) + 0.5f);
        // Sag/alt yariya birakilan pencere o kenardan olculur (eksi deger): cozunurluk degisince kenarda kalir.
        l->has[0] = l->has[1] = true;
        l->v[0] = x + ui_wdrag.w * 0.5f > W * 0.5f + 1 ? x - W : x;
        l->v[1] = y + ui_wdrag.h * 0.5f > H * 0.5f + 1 ? y - H : y;
    } else {
        l->has[2] = l->has[3] = true;
        l->v[2] = floorf(fmaxf(40, fminf(ui_wdrag.w + dx, W - ui_wdrag.x)) + 0.5f);
        l->v[3] = floorf(fmaxf(20, fminf(ui_wdrag.h + dy, H - ui_wdrag.y)) + 0.5f);
        if (!l->has[0]) l->has[0] = true, l->v[0] = ui_wdrag.x; // varsayilan yeri boya bagli pencere kaymasin
        if (!l->has[1]) l->has[1] = true, l->v[1] = ui_wdrag.y;
        if (ui_wdrag.id == MAG_WIN_BARK) l->has[0] = l->has[1] = l->has[3] = false, l->v[2] = fmaxf(l->v[2], 60); // yeri karakterin ustu
    }
}
// Ornekte tiklanabilen yazilar (motorun cizerken kaydettigi, ornek koordinatinda).
static MagUiHit ui_wparts[UI_WTEXTS];
static int ui_wpart_count;
static struct {
    int id;
    f32 x, y, w, h;
} ui_wdrawn = {-1}; // ornegin cizdigi kutu (yeri yazidan ya da ekrandan hesaplanan pencerelerin sayi alanlari)
static bool UiWindowHasText(int id, int m) { // yazi pencerenin herhangi bir halinde var mi
    const int keep = ui_sample_kind[id];
    const char* const* names;
    int kinds = UiSampleKinds(id, &names), msgs[UI_WTEXTS];
    const char* labels[UI_WTEXTS];
    bool has = false;
    for (int k = 0; k < (kinds ? kinds : 1) && !has; ++k) {
        ui_sample_kind[id] = kinds ? k : keep;
        for (int i = 0, n = UiWindowTexts(id, msgs, labels); i < n; ++i) has = has || msgs[i] == m;
    }
    ui_sample_kind[id] = keep;
    return has;
}
static void UiWindowSample(ShRect canvas, int e) {
    const ShTheme* t = &shu.theme;
    int rw = ui_sizes[uiv.res][0], rh = ui_sizes[uiv.res][1];
    f32 s;
    ShRect in = UiZoomView(canvas, rw, rh, &s);
    int id = ui_engine[e].window;
    if (!AnBuffer(&uiv.frame, rw, rh)) return;
    u32* px = (u32*)uiv.frame.memory;
    for (int i = 0; i < rw * rh; ++i) px[i] = (i / rw) > rh * 2 / 3 ? 0x2A2F26 : 0x1B2128; // ornek zemin
    // Motorun genel durumu gecici: ekran boyu, pencere gorunumu ve konusma kutusu resmi (ayar dosyasindan).
    int keep_w = mag_view_w, keep_h = mag_view_h;
    static MagWindowLook keep_look[MAG_WINS];
    memcpy(keep_look, mag_windows, sizeof(keep_look));
    char keep_box[sizeof(mag_talk_look.box)], keep_name[sizeof(mag_talk_look.name)];
    strcpy_s(keep_box, sizeof(keep_box), mag_talk_look.box);
    strcpy_s(keep_name, sizeof(keep_name), mag_talk_look.name);
    char v[96];
    strcpy_s(mag_talk_look.box, sizeof(mag_talk_look.box), EdSettingValue("dialogue_box", v, sizeof(v)) ? v : "");
    strcpy_s(mag_talk_look.name, sizeof(mag_talk_look.name), EdSettingValue("name_box", v, sizeof(v)) ? v : "");
    UiWindowLookOf(id, &mag_windows[id]);
    if (id == MAG_WIN_BOSS) UiWindowLookOf(MAG_WIN_COMBAT, &mag_windows[MAG_WIN_COMBAT]); // yazinin yeri panelin altinda
    {
        int kind = ui_wpart >= 0 && UiWindowHasText(id, ui_wpart) ? UiKindOfText(id, ui_wpart) : -1;
        if (kind >= 0) ui_sample_kind[id] = kind; // secili yazi ornekte gorunsun
    }
    if (ui_wdrag.mode && (ui_wdrag.id != id || shu.in.escape || (!shu.in.down && !shu.in.released))) ui_wdrag.mode = 0;
    if (ui_wdrag.mode && fabsf(shu.in.mx - ui_wdrag.mx) + fabsf(shu.in.my - ui_wdrag.my) > ShDp(3)) ui_wdrag.moved = true;
    if (ui_wdrag.mode && ui_wdrag.moved) UiWindowDragLook(&mag_windows[id], s, (f32)rw, (f32)rh);
    MagWindowLook shown_look = mag_windows[id];
    mag_view_w = rw, mag_view_h = rh;
    GameOffscreenBuffer* old = mag_buffer;
    mag_project = ed.project;
    mag_buffer = &uiv.frame;
    MagImageTarget(&uiv.frame);
    int keep_hits = mag_ui_hit_count; // ornegin kutulari onizlemenin listesine karismaz
    ui_sample_weapon = ui_wpart > MSG_WEAPON_FIST && ui_wpart <= MSG_WEAPON_SPEAR ? ui_wpart - MSG_WEAPON_FIST : 0;
    UiTextsIn(); // yazilar ayardaki son hal; yazilmakta olan alan kaydedilmeden once de ornekte
    UiWindowDraw(id, (f32)rw, (f32)rh);
    UiTextsOut();
    ui_wpart_count = 0;
    f32 bx, by, bw, bh; // pencerenin cizilen yeri
    UiWindowEffective(id, &shown_look, (f32)rw, (f32)rh, &bx, &by, &bw, &bh);
    bool drawn = false; // ilk kutu pencerenin kendisi (mini oyunun alt satiri ikinci kutu)
    for (int i = keep_hits; i < mag_ui_hit_count; ++i)
        if (mag_ui_hits[i].kind == 4 && mag_ui_hits[i].asset == id && ui_wpart_count < UI_WTEXTS) ui_wparts[ui_wpart_count++] = mag_ui_hits[i];
        else if (mag_ui_hits[i].kind == 2 && mag_ui_hits[i].id == id && !drawn)
            bx = mag_ui_hits[i].x, by = mag_ui_hits[i].y, bw = mag_ui_hits[i].w, bh = mag_ui_hits[i].h, drawn = true;
    ui_wdrawn.id = id, ui_wdrawn.x = bx, ui_wdrawn.y = by, ui_wdrawn.w = bw, ui_wdrawn.h = bh;
    mag_ui_hit_count = keep_hits;
    mag_buffer = old;
    MagImageTarget(old);
    mag_view_w = keep_w, mag_view_h = keep_h;
    memcpy(mag_windows, keep_look, sizeof(keep_look));
    strcpy_s(mag_talk_look.box, sizeof(mag_talk_look.box), keep_box);
    strcpy_s(mag_talk_look.name, sizeof(mag_talk_look.name), keep_name);
    ShBlitClip(&uiv.frame, in, canvas);
    ShOutlineClip(in, canvas, t->border);
    // Icindeki yazilar: ustune gelince cerceve, tikla: sagda o yazi duzenlenir.
    for (int i = 0; i < ui_wpart_count; ++i) {
        const MagUiHit* u = &ui_wparts[i];
        ShRect pr = {in.x + u->x * s - ShDp(3), in.y + u->y * s - ShDp(2), u->w * s + ShDp(6), u->h * s + ShDp(4)};
        bool hover = ShHover(pr) && ShHover(canvas) && !ShZoomOnBadge(&uiv.zoom, canvas);
        ShFieldSeen(ShId("ui.wpart", i), ShClipRect(pr, canvas));
        if (hover || u->id == ui_wpart) ShOutlineClip(pr, canvas, u->id == ui_wpart ? t->accent : ShMix(t->accent, t->panel, 0.5f));
        if (hover && shu.in.pressed) {
            ui_wpart = u->id;
            shu.focus = ShId("ui.text_msg", u->id); // sagdaki alana gecer: hemen yazilir
            shf.all_next = true;
            UiStatus(true, "Yaz: sağdaki alan seçili. Sürüklersen pencere taşınır.");
        }
    }
    // Pencerenin kendisi: govdeden surukle tasi, sag alt koseden boyutlandir.
    bool visible = !shown_look.hide && !(id == MAG_WIN_COMBAT && UiCombatOff());
    if (visible || !UiCanHide(id)) {
        ShRect box = {in.x + bx * s, in.y + by * s, bw * s, bh * s};
        ShRect grip = {box.x + box.w - ShDp(7), box.y + box.h - ShDp(7), ShDp(14), ShDp(14)};
        bool on = ShHover(canvas) && !ShZoomOnBadge(&uiv.zoom, canvas), on_grip = on && ShHover(grip), on_box = on && ShHover(box);
        ShFieldSeen(ShId("ui.wbox_move", 0), ShClipRect(box, canvas));
        ShFieldSeen(ShId("ui.wbox_size", 0), ShClipRect(grip, canvas));
        if (on_box || on_grip || ui_wdrag.mode) {
            ShOutlineClip(box, canvas, t->accent);
            ShFillClip(grip, canvas, t->accent);
        }
        if (shu.in.pressed && (on_grip || on_box)) {
            ui_wdrag.mode = on_grip ? 2 : id == MAG_WIN_BARK ? 0 : 1, ui_wdrag.id = id, ui_wdrag.moved = false;
            if (!ui_wdrag.mode) UiStatus(true, "Balonun yeri konuşan karakterin üstü: yalnız genişliği değişir (sağ alt köşe).");
            ui_wdrag.mx = shu.in.mx, ui_wdrag.my = shu.in.my;
            ui_wdrag.x = bx, ui_wdrag.y = by, ui_wdrag.w = bw, ui_wdrag.h = bh;
            shu.in.pressed = false;
        } else if (shu.in.released && ui_wdrag.mode) {
            if (ui_wdrag.moved)
                UiStatus(UiWindowWrite(id, &shown_look), ui_wdrag.mode == 1 ? "Pencere taşındı (Ctrl+Z geri alır)." : "Pencere boyutlandı (Ctrl+Z geri alır).");
            ui_wdrag.mode = 0;
        }
    }
    ShZoomBadge(&uiv.zoom, canvas, "ui.zoomfit");
}
// Pencere rengi satiri: kendi rengi yoksa motorunki gorunur; degistirince kendi rengi olur ("●").
static void UiWindowColorRow(AnRows* L, int index, const char* label, u32* own, u32 fallback, const char* hint) {
    char text[96];
    snprintf(text, sizeof(text), "%s%s", *own ? "● " : "", label);
    ShRect r = AnNext(L);
    u32 c = *own ? *own : fallback;
    if (AnFieldRow(L, r, ShId("ui.wcolor", index * 4)) && ShFieldColor(ShId("ui.wcolor", index * 4), r, text, &c)) *own = c ? c : 1;
    AnHint(L, hint);
}
static void UiWindowForm(ShRect form, int e) {
    const ShTheme* t = &shu.theme;
    ShRect area = ShInset(form, 10);
    static f32 scroll, content;
    const uint64_t panel = ShId("ui.wform", 0);
    if (ShHover(area) && shu.in.wheel) scroll -= shu.in.wheel * ShDp(60);
    scroll += ShFieldScroll(panel);
    if (scroll > content - area.h) scroll = content - area.h;
    if (scroll < 0) scroll = 0;
    AnRows L = {area, area.y, ShDp(26), scroll, panel};
    AnHead(&L, ui_engine[e].label);
    {
        ShRect r = AnNext(&L);
        AnGrow(&L, ShDp(18)), r.h += ShDp(18);
        if (AnShown(&L, r)) ShTextWrap(SH_FONT_BODY, r, 12, t->text, ui_engine[e].where, 3);
    }
    int id = ui_engine[e].window;
    char go[64];
    snprintf(go, sizeof(go), "%s rolüne git", ui_role_names[ui_engine[e].role]);
    if (ui_engine[e].role != 4 && AnBtn(&L, "ui.goto", 0, go, false)) ui_goto_role = ui_engine[e].role;
    char note_key[48];
    snprintf(note_key, sizeof(note_key), "uiwin:%s", mag_window_names[id]);
    MagWindowLook look, was;
    UiWindowLookOf(id, &look);
    was = look;
    if (UiCanHide(id)) {
        bool off = id == MAG_WIN_COMBAT && UiCombatOff(), show = !look.hide && !off;
        if (AnTog(&L, "ui.wshow", 0, "Oyunda görünür", &show)) {
            look.hide = !show;
            if (show && off && !EdSetSettingKey("combat_hud", NULL)) UiStatus(false, "");
        }
        AnHint(&L, "Kapalıysa bu pencere oyunda hiç çizilmez.");
    }
    int picked = -1;
    if (id == MAG_WIN_BOSS && UiCombatOff()) AnInfo(&L, "Can ve silah göstergesi kapalı: bu yazı da çıkmaz.");
    {
        const char* const* names;
        int kinds = UiSampleKinds(id, &names);
        if (kinds) {
            if (AnPick(&L, "ui.wkind", 0, "Örnekte görünen", names[ui_sample_kind[id]], names, kinds, &picked) && picked >= 0)
                ui_sample_kind[id] = picked, ui_wpart = -1, shu.focus = 0;
            AnHint(&L, "Pencerenin hangi hâlini düzenliyorsun: yazıları ve ortadaki örnek ona göre değişir. Oyunu değiştirmez.");
        }
    }
    int msgs[UI_WTEXTS];
    const char* labels[UI_WTEXTS];
    int count = UiWindowTexts(id, msgs, labels), selected = -1;
    for (int k = 0; k < count; ++k)
        if (msgs[k] == ui_wpart) selected = k;
    if (selected < 0) ui_wpart = -1;
    const u32 accent = mag_ui_accent ? mag_ui_accent : 0xBFA77A;
    if (id == MAG_WIN_COMBAT) { // her satir kendi bolumunde: gorunurluk, yazi, yazi rengi, cubuk rengi
        static const char* heads[3] = {"CAN", "DAYANIKLILIK", "SİLAH ADI"};
        static const char* shows[3] = {"Can satırı: panelin en üstünde yazı ve can çubuğu. HUD ekranında can göstergen varsa burada kapat.",
                                       "Dayanıklılık satırı: çubuk ve yazı. Oyunda dayanıklılık kullanılmıyorsa zaten çizilmez.",
                                       "Silah adı: panelin en altında, oyuncunun elindeki silah."};
        for (int part = 0; part < 3; ++part) {
            AnHead(&L, heads[part]);
            bool on = !(look.off & (1u << part));
            if (AnTog(&L, "ui.wpartshow", part, "Görünür", &on)) look.off = on ? look.off & ~(1u << part) : look.off | (1u << part);
            AnHint(&L, shows[part]);
            if (part == 0 && on && UiHudShowsHealth()) {
                ShRect r = AnNext(&L);
                AnGrow(&L, ShDp(18)), r.h += ShDp(18);
                if (AnShown(&L, r))
                    ShTextWrap(SH_FONT_BODY, r, 12, t->accent, "HUD ekranın da canı gösteriyor: oyunda iki can olur. Birini kapat.", 2);
            }
            if (!on) continue;
            for (int k = part; k < (part == 2 ? count : part + 1); ++k) UiEngineTextRow(&L, msgs[k], labels[k]);
            if (part == 0) {
                UiWindowColorRow(&L, 0, "Yazı rengi", &look.text, 0xEBE9E3, "Can yazısının rengi.");
                UiWindowColorRow(&L, 1, "Çubuk rengi", &look.ink[MAG_INK_HEALTHBAR], accent, "Can çubuğunun dolu kısmı. Hasar alınca kısa süre beyaz yanar.");
            } else if (part == 1) {
                UiWindowColorRow(&L, 2, "Yazı rengi", &look.ink[MAG_INK_STAMINA], 0xADB5BC, "Dayanıklılık yazısının rengi.");
                UiWindowColorRow(&L, 3, "Çubuk rengi", &look.ink[MAG_INK_STAMINABAR], 0x9CBFB2, "Dayanıklılık çubuğunun dolu kısmı.");
            } else
                UiWindowColorRow(&L, 4, "Yazı rengi", &look.ink[MAG_INK_WEAPON], accent, "Silah adının rengi.");
        }
    } else {
        AnHead(&L, "İÇİNDEKİ YAZILAR");
        if (!count) {
            ShRect r = AnNext(&L);
            AnGrow(&L, ShDp(18)), r.h += ShDp(18);
            if (AnShown(&L, r))
                ShTextWrap(SH_FONT_BODY, r, 12, t->dim,
                           id == MAG_WIN_BARK    ? "Yazıyı oyun verir: Seviye'de karakterin Ara laf alanı; metni Senarist yazar."
                           : id == MAG_WIN_TITLE ? "Yazıyı oyun verir: oda başlığı Seviye'de odanın Başlık alanı; kodda UITitle."
                           : id == MAG_WIN_NOTE  ? "Yazıyı oyun verir: Seviye'de nesnenin olay sayfası (Yazıyla incele) ya da kodda Inspect(\"...\")."
                                               : "Yazıyı oyun verir: kodda UIHint(\"...\") ya da Yazılımcı rolünde.",
                           2);
        }
        for (int k = 0; k < count; ++k) UiEngineTextRow(&L, msgs[k], labels[k]);
    }
    AnHead(&L, "YER VE BOY");
    f32 W = (f32)ui_sizes[uiv.res][0], H = (f32)ui_sizes[uiv.res][1], wx, wy, ww, wh;
    UiWindowEffective(id, &look, W, H, &wx, &wy, &ww, &wh);
    if (id == MAG_WIN_COMBAT) { // boy katiyla buyuyen varsayilan yer
        f32 k = look.size > 1 ? (f32)look.size : 1;
        if (!look.has[0]) wx = fmaxf(24, W - 24 - 336 * k);
        if (!look.has[2]) ww = 336 * k;
        if (!look.has[3]) wh = 140 * k;
        int size = look.size > 1 ? look.size : 1;
        if (AnNum(&L, "ui.wsize", 0, "Boy (kat)", &size, 1, 4, 1)) {
            look.size = size > 1 ? size : 0;
            look.has[2] = look.has[3] = false; // kutu yeni boya uyar
        }
        AnHint(&L, "Yazıları ve çubukları birlikte büyütür: 1 = motorun boyu, 4 = dört katı. Kutunun genişliği ve yüksekliği de ona uyar.");
    }
    if (id >= MAG_WIN_INVENTORY && ui_wdrawn.id == id) wx = ui_wdrawn.x, wy = ui_wdrawn.y, ww = ui_wdrawn.w, wh = ui_wdrawn.h;
    if (id == MAG_WIN_HIDDEN || id == MAG_WIN_CHASE || id == MAG_WIN_SAVE) {
        const int base = id == MAG_WIN_CHASE ? 2 : 1;
        int size = look.size ? look.size : base;
        if (AnNum(&L, "ui.wsize", 0, "Yazı boyu (kat)", &size, 1, 4, 1)) look.size = size == base ? 0 : size, look.has[2] = look.has[3] = false;
        AnHint(&L, "Yazıyı büyütür; kutu yazıya uyar.");
    }
    int X = (int)wx, Y = (int)wy, Wd = (int)ww, Ht = (int)wh;
    if (id == MAG_WIN_BARK) {
        Wd = look.has[2] ? (int)look.v[2] : 324;
        if (AnNum(&L, "ui.ww", 0, "En çok genişlik", &Wd, 60, 960, 4)) look.has[2] = true, look.v[2] = (f32)Wd;
        AnHint(&L, "Laf bundan uzunsa alt satıra geçer; kısa lafta balon küçülür. Yeri hep konuşan karakterin üstü.");
    } else {
        if (AnNum(&L, "ui.wx", 0, "X", &X, 0, 7680, 4)) look.has[0] = true, look.v[0] = (f32)X;
        AnHint(&L, "Ekranın solundan uzaklık (piksel). Pencereyi örnekte sürükleyerek de taşıyabilirsin.");
        if (AnNum(&L, "ui.wy", 0, "Y", &Y, 0, 4320, 4)) look.has[1] = true, look.v[1] = (f32)Y;
        AnHint(&L, "Ekranın üstünden uzaklık (piksel).");
        if (AnNum(&L, "ui.ww", 0, "Genişlik", &Wd, 40, 7680, 4)) look.has[2] = true, look.v[2] = (f32)Wd;
        AnHint(&L, "Kutunun genişliği. Örnekte sağ alt köşeden de çekebilirsin; çubuklar genişliğe uyar.");
        if (AnNum(&L, "ui.wh", 0, "Yükseklik", &Ht, 20, 4320, 4)) look.has[3] = true, look.v[3] = (f32)Ht;
        AnHint(&L, "Kutunun yüksekliği.");
    }
    if ((look.has[0] || look.has[1] || look.has[2] || look.has[3]) && AnBtn(&L, "ui.wreset", 0, "Yeri ve boyu varsayılana döndür", false))
        memset(look.has, 0, sizeof(look.has)), look.size = 0;
    AnHead(&L, id == MAG_WIN_COMBAT ? "KUTU" : "GÖRÜNÜŞ");
    static const u32 box_colors[MAG_WINS] = {0x142127, 0x20272F, 0x20272F, 0x20272F, 0x20272F, 0xE9E1CC, 0x20272F,
                                             0x20272F, 0x20272F, 0x101419, 0x3A1416, 0xFFFDF8, 0x20272F, 0x171C20, 0x12181D, 0x080B0E, 0x20272F, 0x101419, 0x161C21, 0x101419, 0x161C21};
    static const u32 text_colors[MAG_WINS] = {0xE1E7EB, 0xD9E2EF, 0xEBE9E3, 0xADB5BC, 0xE6CF98, 0x2B2219, 0xEBE9E3,
                                              0xEBE9E3, 0xEBE9E3, 0xEBE9E3, 0xF26B7A, 0x2A2420, 0xE2AB62, 0xD9E2EF, 0xE1E7EB, 0xF1EFE8, 0xEBE9E3, 0xEBE9E3, 0xDDE2E5, 0xDDE2E5, 0xEBE9E3};
    // Pencereye ozgu parcalar: renk satirinin sirasi (ui.wcolor), renk, yerlesik renk (0: oyunun vurgu rengi).
    static const struct {
        int window, index, ink;
        const char* label;
        u32 base;
        const char* hint;
    } parts[] = {
        {MAG_WIN_TALK, 11, MAG_INK_SELECT, "Seçili seçeneğin zemini", 0x22343C, "Üstünde durulan seçeneğin arkasındaki şerit."},
        {MAG_WIN_TALK, 13, MAG_INK_CHOSEN, "Seçili seçeneğin yazısı", 0xF2E6C8, "Üstünde durulan seçeneğin yazısı."},
        {MAG_WIN_TALK, 12, MAG_INK_CHOICE, "Diğer seçenekler", 0xC5CED3, "Seçilebilen diğer seçeneklerin yazısı."},
        {MAG_WIN_TALK, 14, MAG_INK_LOCKED, "Kilitli seçenek", 0x6E7E84, "Koşulu tutmayan seçeneğin yazısı."},
        {MAG_WIN_CAPTION, 11, MAG_INK_SELECT, "Seçili seçeneğin zemini", 0x3A3427, "Sahnede seçim: üstünde durulan satır."},
        {MAG_WIN_CAPTION, 13, MAG_INK_CHOSEN, "Seçili seçeneğin yazısı", 0xFFF4DA, "Üstünde durulan seçeneğin yazısı."},
        {MAG_WIN_CAPTION, 12, MAG_INK_CHOICE, "Diğer seçenekler", 0xC9CED2, "Öteki seçeneklerin yazısı."},
        {MAG_WIN_HISTORY, 9, MAG_INK_DIM, "Alttaki tuşlar", 0x8E9AA1, "Tuşlar ve boşken çıkan yazı."},
        {MAG_WIN_HISTORY, 13, MAG_INK_CHOSEN, "Oyuncunun yanıtı", 0xF2E6C8, "Seçilen yanıtların yazısı."},
        {MAG_WIN_HISTORY, 10, MAG_INK_SLOT, "Kaydırma çubuğunun yolu", 0x2A333A, "Sağdaki kaydırma çubuğunun zemini."},
        {MAG_WIN_HISTORY, 15, MAG_INK_SHADE, "Arka karartma", 0x0C0F12, "Pencere açıkken oyunun üstüne çekilen koyu perde."},
        {MAG_WIN_CAPTION, 9, MAG_INK_DIM, "Geçme yazısı", 0xC9CED2, "Sağ üstteki \"geçmek için\" yazısı."},
        {MAG_WIN_CONFIRM, 11, MAG_INK_SELECT, "Seçili düğme", 0x716044, "Üstünde durulan düğmenin zemini."},
        {MAG_WIN_CONFIRM, 13, MAG_INK_CHOSEN, "Seçili düğmenin yazısı", 0xFFF4DA, "Üstünde durulan düğmenin yazısı."},
        {MAG_WIN_CONFIRM, 12, MAG_INK_CHOICE, "Öteki düğmenin yazısı", 0xC9CED2, "Seçili olmayan düğmenin yazısı."},
        {MAG_WIN_READER, 9, MAG_INK_DIM, "Alt satırın rengi", 0x6B5A44, "Sayfa numarası ve tuşlar."},
        {MAG_WIN_READER, 15, MAG_INK_SHADE, "Arka plan", 0x0C0F12, "Belge açıkken oyunun yerini kaplayan renk."},
        {MAG_WIN_INVENTORY, 9, MAG_INK_DIM, "Yardımcı yazılar", 0xADB5BC, "Tuşlar, adet ve sayfa sayısı."},
        {MAG_WIN_INVENTORY, 10, MAG_INK_SLOT, "Eşya kutusu", 0x171E25, "Eşyaların durduğu kutuların zemini."},
        {MAG_WIN_INVENTORY, 11, MAG_INK_SELECT, "Seçili eşyanın çerçevesi", 0, "Seçili eşyanın kutusunun kenarı."},
        {MAG_WIN_MINI, 9, MAG_INK_DIM, "Yardımcı yazılar", 0xADB5BC, "Deneme, süre ve ipuçları."},
        {MAG_WIN_MINI, 10, MAG_INK_SLOT, "İç kutular", 0x171E25, "Çubuğun, parçaların ve satırların zemini."},
        {MAG_WIN_MINI, 11, MAG_INK_SELECT, "Seçili satır", 0x39434D, "Belge karşılaştırmada üstünde durulan satır."},
    };
    UiWindowColorRow(&L, 5, "Kutu rengi", &look.color, box_colors[id],
                     id == MAG_WIN_INSPECT || id == MAG_WIN_BOSS ? "Kutunun zemini. Renk verince yazının arkasına kutu çizilir."
                                                                 : "Kutunun zemini (kutu resmi seçiliyse resim çizilir).");
    if (id == MAG_WIN_INVENTORY || id == MAG_WIN_MINI)
        UiWindowColorRow(&L, 6, "Çizgi rengi", &look.ink[MAG_INK_BORDER], 0x47505A, "Pencerenin kenarı ve içindeki ince çizgiler.");
    else if (id != MAG_WIN_READER)
        UiWindowColorRow(&L, 6, "Çerçeve rengi", &look.ink[MAG_INK_BORDER], id == MAG_WIN_BARK ? 0xF2EEE6 : 0x47505A, "Kutunun ince kenar çizgisi.");
    if (id == MAG_WIN_COMBAT)
        UiWindowColorRow(&L, 7, "Çubuk zemini", &look.ink[MAG_INK_BARBG], 0x171E25, "Can ve dayanıklılık çubuklarının boş kısmı.");
    else {
        UiWindowColorRow(&L, 0, "Yazı rengi", &look.text, text_colors[id], "Penceredeki asıl yazının rengi.");
        if (id == MAG_WIN_TITLE || id == MAG_WIN_SAY || id == MAG_WIN_NOTE || id == MAG_WIN_TIP || id == MAG_WIN_TALK || id == MAG_WIN_READER || id == MAG_WIN_INVENTORY || id == MAG_WIN_MINI || id == MAG_WIN_CAPTION || id == MAG_WIN_CONFIRM || id == MAG_WIN_HISTORY || id == MAG_WIN_AWARD)
            UiWindowColorRow(&L, 8, "Vurgu rengi", &look.ink[MAG_INK_ACCENT], accent,
                             id == MAG_WIN_TITLE       ? "Soldaki çizgi ve durum yazısı."
                             : id == MAG_WIN_READER    ? "Kâğıdın üstündeki çizgi."
                             : id == MAG_WIN_INVENTORY ? "Eşyanın türü, adetler ve sayfa düğmeleri."
                             : id == MAG_WIN_MINI      ? "Başlık, işaretler ve onay satırı."
                             : id == MAG_WIN_NOTE || id == MAG_WIN_TIP ? "Kutunun solundaki ince çizgi."
                             : id == MAG_WIN_AWARD ? "Üst yazı ve soldaki ince çizgi."
                             : id == MAG_WIN_CONFIRM ? "Seçili düğmenin çerçevesi."
                             : id == MAG_WIN_HISTORY ? "Başlık, konuşanın adı ve kaydırma çubuğu."
                             : id == MAG_WIN_CAPTION ? "Konuşanın adı, seçili satırın çizgisi, geçerken dolan çizgi."
                                                       : "Konuşanın adı, işaretler ve alttaki tuş yazısı.");
        for (int k = 0; k < (int)(sizeof(parts) / sizeof(parts[0])); ++k)
            if (parts[k].window == id)
                UiWindowColorRow(&L, parts[k].index, parts[k].label, &look.ink[parts[k].ink], parts[k].base ? parts[k].base : accent, parts[k].hint);
    }
    bool own = look.color || look.text;
    for (int k = 0; k < MAG_INKS; ++k) own = own || look.ink[k];
    if (own && AnBtn(&L, "ui.wcolorreset", 0, "Renkleri varsayılana döndür", false)) look.color = look.text = 0, memset(look.ink, 0, sizeof(look.ink));
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72];
    int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, UI_LIST);
    if (AnPick(&L, "ui.wimage", 0, "Kutu resmi", look.image[0] ? look.image : "(yok)", items, n, &picked) && picked >= 0)
        strcpy_s(look.image, sizeof(look.image), picked == 0 ? "" : items[picked]);
    AnHint(&L, "Kutuyu projedeki bir resimle çizer. Resim dokuz parçaya bölünür: köşeler bozulmaz, kenarlar ve orta kutuya göre uzar.");
    if (id == MAG_WIN_TALK || id == MAG_WIN_SAY || id == MAG_WIN_NOTE || id == MAG_WIN_TIP || id == MAG_WIN_READER || id == MAG_WIN_CAPTION || id == MAG_WIN_CONFIRM || id == MAG_WIN_HISTORY || id == MAG_WIN_SOUND || id == MAG_WIN_AWARD) { // yazi (Eksikler 7)
        static const char* font_items[UI_LIST];
        static char font_refs[UI_LIST][72];
        int f = LiContent(MAG_CONTENT_FONT, true, font_items, font_refs, UI_LIST);
        font_items[0] = "(oyununki)";
        if (AnPick(&L, "ui.wfont", 0, "Yazı tipi", look.font[0] ? look.font : font_items[0], font_items, f, &picked) && picked >= 0 && picked < f)
            strcpy_s(look.font, sizeof(look.font), picked ? font_items[picked] : "");
        AnHint(&L, "Yalnız bu pencerenin yazı tipi. Karakterin kendi yazı tipi varsa konuşmada o kullanılır.");
    }
    if (id == MAG_WIN_TALK || id == MAG_WIN_SAY || id == MAG_WIN_NOTE || id == MAG_WIN_CAPTION || id == MAG_WIN_HISTORY) {
        int pad = look.pad;
        if (AnNum(&L, "ui.wpad", 0, "İç boşluk (0: motorun)", &pad, 0, 80, 2)) look.pad = pad;
        AnHint(&L, "Yazının kutunun kenarına uzaklığı. Verince yazı kutunun genişliğine ve yüksekliğine sığdırılır.");
    }
    if (id == MAG_WIN_TALK) {
        static const char* const places[3] = {"Kendiliğinden (alçak kutuda üstte)", "Kutunun içinde", "Kutunun üstünde, sağda"};
        if (AnPick(&L, "ui.wchoices", 0, "Seçenekler", places[look.choices], places, 3, &picked) && picked >= 0) look.choices = picked;
    }
    if (id == MAG_WIN_TALK || id == MAG_WIN_SAY) {
        bool keys = !(look.off & MAG_OFF_KEYS);
        if (AnTog(&L, "ui.wkeys", 0, "Alttaki tuş yazısı", &keys)) look.off = keys ? look.off & ~(u32)MAG_OFF_KEYS : look.off | MAG_OFF_KEYS;
        AnHint(&L, "Kapalıysa tuşların yerine yazı bitince yanıp sönen küçük bir işaret çıkar.");
    }
    if (memcmp(&look, &was, sizeof(look))) {
        UiStatus(UiWindowWrite(id, &look), "Ayar dosyasına yazıldı (window_...); önizleme yeni görünüşle.");
        content = L.y - area.y;
        return;
    }
    if (id == MAG_WIN_TALK || id == MAG_WIN_SAY) { // konusma gorunusu (25.7c ayarlari; senarist panelinde de var)
        AnHead(&L, "KONUŞMA");
        char v[96];
        const char* box = EdSettingValue("dialogue_box", v, sizeof(v)) ? v : "(yok)";
        if (AnPick(&L, "ui.wbox", 0, "Konuşma kutusu resmi", box, items, n, &picked) && picked >= 0) {
            UiStatus(EdSetSettingKey("dialogue_box", picked == 0 ? NULL : items[picked]), "Yazıldı.");
            content = L.y - area.y;
            return;
        }
        char nv[96];
        const char* name = EdSettingValue("name_box", nv, sizeof(nv)) ? nv : "(yok)";
        if (AnPick(&L, "ui.wname", 0, "Ad etiketi resmi", name, items, n, &picked) && picked >= 0) {
            UiStatus(EdSetSettingKey("name_box", picked == 0 ? NULL : items[picked]), "Yazıldı.");
            content = L.y - area.y;
            return;
        }
        static const char* portraits[2] = {"Küçük (yazının yanında)", "Büyük (kutunun üstünde)"};
        char pv[16];
        int big = EdSettingValue("portrait", pv, sizeof(pv)) && !strcmp(pv, "big");
        if (AnPick(&L, "ui.wportrait", 0, "Portre", portraits[big], portraits, 2, &picked) && picked >= 0 && picked != big) {
            UiStatus(EdSetSettingKey("portrait", picked ? "big" : NULL), "Yazıldı.");
            content = L.y - area.y;
            return;
        }
    }
    if (id == MAG_WIN_TALK || id == MAG_WIN_TIP) { // davranis ayarlari (Eksikler 7)
        char sv[32];
        AnHead(&L, "DAVRANIŞ");
        if (id == MAG_WIN_TALK) {
            bool cancel = !(EdSettingValue("talk_cancel", sv, sizeof(sv)) && !strcmp(sv, "false"));
            if (AnTog(&L, "ui.wcancel", 0, "P konuşmayı yarıda bırakır", &cancel)) UiStatus(EdSetSettingKey("talk_cancel", cancel ? NULL : "false"), "Yazıldı.");
            AnHint(&L, "Kapalıysa oyuncu konuşmayı sonuna kadar dinler; yazıyı yine E ile hızla tamamlar.");
        } else {
            int seconds = EdSettingValue("tip_time", sv, sizeof(sv)) ? (atoi(sv) + 500) / 1000 : 5;
            if (AnNum(&L, "ui.wtiptime", 0, "Ekranda kalma (sn)", &seconds, 1, 60, 1)) {
                snprintf(sv, sizeof(sv), "%d", seconds * 1000);
                UiStatus(EdSetSettingKey("tip_time", seconds == 5 ? NULL : sv), "Yazıldı.");
            }
            AnHint(&L, "Oyuncu istenen tuşa basınca süre dolmadan kapanır.");
        }
    }
    AnNotes(&L, note_key);
    content = L.y - area.y;
}

