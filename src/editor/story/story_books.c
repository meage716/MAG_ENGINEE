// Senarist bolumleri (Asama 25.6d): Bölümler (28.2, story_board.c) | Diyaloglar | Gorevler | Karakterler | Belgeler | Lore | Ceviri | Film seridi. Diyaloglar tuvaldir
// (story_screen.c); digerleri solda liste, sagda form. Kenardaki varlik listesinden gorev/karakter/lore secilince bolum
// kendiliginden degisir. Model: editor_books.c ve editor_dialogue.c (gorev, portre, lore), editor_fonts.c (font, dil).
enum { ST_SEC_BOARD, ST_SEC_DIALOGUE, ST_SEC_QUEST, ST_SEC_CHARACTER, ST_SEC_DOC, ST_SEC_LORE, ST_SEC_LANG, ST_SEC_FILM, ST_SECTIONS };
static const char* st_section_names[ST_SECTIONS] = {"Bölümler", "Diyaloglar", "Görevler", "Karakterler", "Belgeler", "Lore", "Çeviri", "Film şeridi"};
static struct {
    int section, last_selected;
    int quest, character, lore; // secili gorev/karakter (proje sirasi), lore kaydi (ed_lore sirasi)
    char lang[16], new_lang[16], new_mood[24];
    bool missing_only, want_storyboard, want_image; // want_image: portre dosyasi secilsin (kabuk)
    f32 list_scroll, form_scroll, form_content, table_scroll;
    uint64_t lore_area;
    char lore_text[1100];
    int lore_text_for; // hangi kaydin metni alanda (-1 yok)
    int doc, doc_page;  // secili belge (esya, proje sirasi) ve onizlenen sayfa
    int doc_text_for;   // sayfa alanlarindaki metinlerin belgesi
    char doc_text[MAG_ITEM_PAGES][MAG_ITEM_PAGE];
    GameOffscreenBuffer doc_frame;
} stb = {.section = ST_SEC_DIALOGUE, .last_selected = -2, .quest = -1, .character = -1, .lore = -1, .lore_text_for = -1, .doc = -1, .doc_text_for = -1};

// Bolum cubugu. Donus: kullandigi yukseklik.
static f32 StSectionBar(ShRect r, int* selected) {
    if (st.want_asset >= 0) stb.section = ST_SEC_DIALOGUE; // baska bolumden diyaloga gidis
    // Kenardan secilen varlik bolumu belirler.
    if (*selected != stb.last_selected) {
        stb.last_selected = *selected;
        if (*selected >= 0 && *selected < ed.project.count) {
            MagContentType type = ed.project.entries[*selected].type;
            if (type == MAG_CONTENT_DIALOGUE) stb.section = ST_SEC_DIALOGUE;
            if (type == MAG_CONTENT_QUEST) stb.section = ST_SEC_QUEST, stb.quest = *selected;
            if (type == MAG_CONTENT_CHARACTER) stb.section = ST_SEC_CHARACTER, stb.character = *selected;
            if (type == MAG_CONTENT_LORE) stb.section = ST_SEC_LORE;
            if (type == MAG_CONTENT_ITEM) stb.section = ST_SEC_DOC, stb.doc = *selected;
        }
    }
    f32 h = ShDp(30), x = r.x;
    ShFill((ShRect){r.x, r.y + h - 1, r.w, 1}, shu.theme.border);
    f32 total = 0;
    for (int s = 0; s < ST_SECTIONS; ++s) total += ShTabWidth(st_section_names[s]) + ShDp(2);
    const f32 right = r.x + r.w - (total > r.w ? ShDp(104) : 0); // dar panel: sigmayanlar "Diğer" listesinde
    for (int s = 0; s < ST_SECTIONS; ++s) {
        f32 w = ShTabWidth(st_section_names[s]);
        if (x + w > right + 1) {
            const char* rest[ST_SECTIONS];
            for (int k = s; k < ST_SECTIONS; ++k) rest[k - s] = st_section_names[k];
            int picked = -1;
            if (ShFieldChoice(ShId("stb.secmore", 0), (ShRect){r.x + r.w - ShDp(102), r.y + ShDp(1), ShDp(102), h - ShDp(3)}, NULL,
                              stb.section >= s ? st_section_names[stb.section] : "Diğer", rest, ST_SECTIONS - s, &picked) &&
                picked >= 0 && picked < ST_SECTIONS - s)
                stb.section = s + picked;
            break;
        }
        ShRect b = {x, r.y, w, h};
        ShFieldSeen(ShId("stb.section", s), b);
        if (ShTab(ShId("stb.section", s), b, st_section_names[s], stb.section == s)) stb.section = s;
        x += w + ShDp(2);
    }
    return h + ShDp(8);
}
// Soldaki liste: satirlar (etiket), ustte "+ Yeni" dugmesi. Donus: tiklanan satir (-1 yok), *made: yeni istendi.
static int StBookList(ShRect r, const char* key, const char* const* labels, int count, int current, const char* new_label, bool* made) {
    const ShTheme* t = &shu.theme;
    f32 h = ShDp(26), y = r.y;
    ShRect add = {r.x, y, r.w, h};
    ShFieldSeen(ShId(key, 1000), add);
    *made = LoRowButton(ShId(key, 1000), add, new_label, false);
    y += h + ShDp(6);
    ShRect list = {r.x, y, r.w, r.y + r.h - y};
    ShFillRound(list, 6, t->panel_alt);
    if (ShHover(list) && shu.in.wheel) stb.list_scroll -= shu.in.wheel * ShDp(60);
    f32 total = (f32)count * (h + ShDp(2));
    if (stb.list_scroll > total - list.h) stb.list_scroll = total - list.h;
    if (stb.list_scroll < 0) stb.list_scroll = 0;
    int clicked = -1;
    for (int i = 0; i < count; ++i) {
        ShRect row = {list.x + ShDp(4), list.y + ShDp(4) + (f32)i * (h + ShDp(2)) - stb.list_scroll, list.w - ShDp(8), h};
        if (row.y < list.y || row.y + row.h > list.y + list.h) continue;
        ShFieldSeen(ShId(key, i), row);
        if (LoRowButton(ShId(key, i), row, labels[i], i == current)) clicked = i;
    }
    if (!count) ShPvLine((ShRect){list.x + ShDp(8), list.y + ShDp(6), list.w - ShDp(16), h}, 12, t->dim, "Henüz yok: üstteki düğmeyle ekle.");
    return clicked;
}
// Form alani (kaydirmali satirlar).
static AnRows StBookForm(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) stb.form_scroll -= shu.in.wheel * ShDp(60);
    if (stb.form_scroll > stb.form_content - area.h) stb.form_scroll = stb.form_content - area.h;
    if (stb.form_scroll < 0) stb.form_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), stb.form_scroll};
    return L;
}
static void StBookFormEnd(AnRows* L) { stb.form_content = L->y - L->area.y; }
static void StNameList(int kind, char names[][64], char labels[][128], const char** items, int* count) {
    *count = EdDlgChoices(kind, names, labels, ED_NAME_LIST);
    for (int i = 0; i < *count; ++i) items[i] = labels[i];
}

// Formda cok satirli yazi kutusu; baska yere tiklaninca ya da Enter ile yazar. Donus: value degisti.
static bool StBookArea(AnRows* L, uint64_t id, char* value, size_t cap, int min_lines, int max_lines, const char* placeholder) {
    const f32 keep = L->h;
    char before[1024];
    MagTextCut(before, sizeof(before), value);
    L->h = ShAreaHeight(13, L->area.w, sha.id == id ? sha.text : value, min_lines, max_lines);
    ShRect r = AnNext(L);
    L->h = keep;
    ShAreaLeave(id, r);
    if (!AnShown(L, r)) return false;
    ShFieldSeen(id, r);
    return ShTextArea(id, r, value, cap, 13, 0, placeholder) == SH_AREA_COMMIT && strcmp(before, value);
}

// ---- Gorevler ----
static const char* st_reward_ops[4] = {"flag", "set", "add", "give"};
static const char* st_reward_names[4] = {"Bayrak yap", "Değer ata", "Değer ekle", "Eşya ver"};
// Listenin "+" dugmesi adini sorar: yazilan hem gorunen ad, hem kimlik (Nermin Teyze -> character.nermin_teyze).
static bool StNewNamed(MagContentType type, const char* id, const char* text, int* selected) {
    char name[64], ref[96];
    strcpy_s(name, sizeof(name), id);
    for (int k = 2; k < 1000; ++k) { // ayni adli ikinci kisi: _2
        snprintf(ref, sizeof(ref), "@%s.%s", type == MAG_CONTENT_QUEST ? "quest" : "character", name);
        if (EdFindAsset(ref) < 0) break;
        snprintf(name, sizeof(name), "%.40s_%d", id, k);
    }
    EdNewTitle(text);
    const int made = EdCreateNamed(type, name);
    ed_new_title[0] = 0;
    if (made < 0) return false;
    *selected = made;
    stb.form_scroll = 0;
    return true;
}
static bool StNewCharacterDone(const char* id, const char* text) { return StNewNamed(MAG_CONTENT_CHARACTER, id, text, &stb.character); }
static bool StNewSpeakerDone(const char* id, const char* text) { // diyalog panelinden: yeni karakter bu diyalogun konusani olur
    if (!StNewNamed(MAG_CONTENT_CHARACTER, id, text, &stb.character)) return false;
    char ref[96];
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[stb.character].id);
    return EdStorySetSpeaker(ref);
}
static bool StNewQuestDone(const char* id, const char* text) { return StNewNamed(MAG_CONTENT_QUEST, id, text, &stb.quest); }
static void StQuestBook(ShRect r, int* selected) {
    static EdQuestRow rows[MN_QUESTS];
    static const char* labels[MN_QUESTS];
    static char titles[MN_QUESTS][160];
    int n = EdQuestRows(rows, MN_QUESTS), current = -1;
    for (int i = 0; i < n; ++i) {
        snprintf(titles[i], sizeof(titles[i]), "%s  ·  %d", rows[i].title[0] ? rows[i].title : ed.project.entries[rows[i].asset].id, rows[i].slot);
        labels[i] = titles[i];
        if (rows[i].asset == stb.quest) current = i;
    }
    if (current < 0 && n) current = 0, stb.quest = rows[0].asset;
    f32 lw = fminf(ShDp(260), r.w * 0.34f);
    bool made = false;
    int clicked = StBookList((ShRect){r.x, r.y, lw, r.h}, "stb.quest", labels, n, current, "+ Yeni görev", &made);
    if (clicked >= 0) stb.quest = rows[clicked].asset, *selected = stb.last_selected = stb.quest;
    if (made) {
        ShAskWord("Yeni görev", "Oyuncunun göreceği başlık. Örnek: Zili bul.", "", StNewQuestDone);
        return;
    }
    if (stb.quest < 0) return;
    AnRows L = StBookForm((ShRect){r.x + lw + ShDp(8), r.y, r.w - lw - ShDp(8), r.h});
    char title[128];
    int steps = 1, count = 0;
    EdQuestReward rewards[4];
    if (!EdQuestRead(stb.quest, title, sizeof(title), &steps, rewards, &count)) {
        AnInfo(&L, ed.error);
        return;
    }
    char head[128];
    snprintf(head, sizeof(head), "GÖREV · %s", ed.project.entries[stb.quest].id);
    AnHead(&L, head);
    int slot = -1;
    for (int i = 0; i < n; ++i)
        if (rows[i].asset == stb.quest) slot = rows[i].slot;
    char info[96];
    snprintf(info, sizeof(info), "Oyundaki numarası: %d (diyalogda Görev başlat / ilerlet)", slot);
    AnInfo(&L, info);
    bool change = AnTxt(&L, "stb.qtitle", 0, "Başlık", title, sizeof(title));
    static char words[MN_QUEST_STEPS + 1][MN_QUEST_TEXT];
    if (EdQuestTexts(stb.quest, words)) {
        AnInfo(&L, "Özet (görev günlüğünde: {QUEST.about})");
        if (StBookArea(&L, ShId("stb.qtext", 0), words[0], MN_QUEST_TEXT, 2, 5, "Görev ne anlatıyor?")) {
            StDone(EdQuestSetText(stb.quest, 0, words[0]), "Özet yazıldı.");
            return;
        }
        change |= AnNum(&L, "stb.qsteps", 0, "Adım sayısı", &steps, 1, 32, 1);
        AnHead(&L, "HEDEFLER (oyuncunun o anda yapacağı iş)");
        AnHint(&L, "Adım sürerken günlükte ve ekranda görünür: {QUEST.goal} seçili görevin, {GOAL} en son değişen görevin hedefidir.");
        for (int s = 1; s <= steps && s <= MN_QUEST_STEPS; ++s) {
            char label[48];
            snprintf(label, sizeof(label), "%d. adım", s);
            AnInfo(&L, label);
            if (StBookArea(&L, ShId("stb.qtext", s), words[s], MN_QUEST_TEXT, 1, 4, "Oyuncu ne yapacak? Örnek: Çekmecede anahtarı ara.")) {
                StDone(EdQuestSetText(stb.quest, s, words[s]), "Hedef yazıldı.");
                return;
            }
        }
    }
    AnHead(&L, "ÖDÜLLER (görev bitince)");
    int remove = -1;
    for (int i = 0; i < count; ++i) {
        int op = EdDlgIndex(rewards[i].op, st_reward_ops, 4), picked = -1;
        if (op < 0) op = 0;
        if (AnPick(&L, "stb.rop", i, "Ödül", st_reward_names[op], st_reward_names, 4, &picked) && picked >= 0 && picked != op) {
            strcpy_s(rewards[i].op, sizeof(rewards[i].op), st_reward_ops[picked]);
            static char names[ED_NAME_LIST][64], nl[ED_NAME_LIST][128];
            int kind = picked == 0 ? 0 : picked <= 2 ? 1 : 2, k = EdDlgChoices(kind, names, nl, ED_NAME_LIST);
            strcpy_s(rewards[i].target, sizeof(rewards[i].target), k ? names[0] : "");
            change = true;
        }
        static char names[ED_NAME_LIST][64], nl[ED_NAME_LIST][128];
        static const char* items[ED_NAME_LIST];
        int kind = op == 0 ? 0 : op <= 2 ? 1 : 2, k = 0;
        StNameList(kind, names, nl, items, &k);
        if (AnPick(&L, "stb.rtarget", i, "Hedef", rewards[i].target[0] ? rewards[i].target : "(seç)", items, k, &picked) && picked >= 0 && picked < k) {
            strcpy_s(rewards[i].target, sizeof(rewards[i].target), names[picked]);
            change = true;
        }
        int amount = atoi(rewards[i].amount);
        if (AnNum(&L, "stb.ramount", i, "Miktar", &amount, op == 0 ? 0 : -100000, op == 0 ? 1 : 100000, 1)) {
            snprintf(rewards[i].amount, sizeof(rewards[i].amount), "%d", amount);
            change = true;
        }
        if (AnBtn(&L, "stb.rdel", i, "Bu ödülü sil", false)) remove = i;
    }
    if (remove >= 0) {
        memmove(&rewards[remove], &rewards[remove + 1], (size_t)(count - remove - 1) * sizeof(rewards[0]));
        --count, change = true;
    }
    if (count < 4 && AnBtn(&L, "stb.radd", 0, "+ Ödül", false)) {
        static char names[ED_NAME_LIST][64], nl[ED_NAME_LIST][128];
        int k = EdDlgChoices(2, names, nl, ED_NAME_LIST);
        EdQuestReward* w = &rewards[count++];
        strcpy_s(w->op, sizeof(w->op), k ? "give" : "flag");
        k = k ? k : EdDlgChoices(0, names, nl, ED_NAME_LIST);
        strcpy_s(w->target, sizeof(w->target), k ? names[0] : "");
        strcpy_s(w->amount, sizeof(w->amount), "1");
        change = true;
    }
    if (change) StDone(EdQuestSave(stb.quest, title, steps, rewards, count), "Görev yazıldı.");
    StBookFormEnd(&L);
}

// ---- Karakter: baska adlar ve konusma gorunusu (Eksikler 7) ----
static bool StFirstRule(EdDlgRule* r);
static bool StCharacterNames(AnRows* L) { // donus: dosya degisti
    EdAlias list[MN_ALIASES + 1];
    int n = EdCharacterAliases(stb.character, "name_if", list);
    AnHead(L, "ADI DEĞİŞİR (koşula göre, ilk tutan)");
    for (int i = 0; i < n; ++i) {
        char name[96];
        strcpy_s(name, sizeof(name), list[i].name);
        bool changed = AnTxt(L, "stb.alias", i, "O zaman adı", name, sizeof(name)) && strcmp(name, list[i].name);
        if (changed) strcpy_s(list[i].name, sizeof(list[i].name), name);
        EdDlgRule now;
        int result = StRuleRow(L, 900000 + i, &list[i].rule, &now);
        if (result == 1) list[i].rule = now, changed = true;
        if (result == 2) {
            memmove(&list[i], &list[i + 1], (size_t)(n - i - 1) * sizeof(list[0]));
            StDone(EdCharacterSetAliases(stb.character, "name_if", list, n - 1), "Ad kaldırıldı.");
            return true;
        }
        if (changed) {
            StDone(EdCharacterSetAliases(stb.character, "name_if", list, n), "Ad yazıldı.");
            return true;
        }
    }
    if (n < MN_ALIASES && AnBtn(L, "stb.addalias", 0, "+ Başka ad (ör. adını öğrenince)", false)) {
        EdAlias* a = &list[n];
        memset(a, 0, sizeof(*a));
        strcpy_s(a->name, sizeof(a->name), "Yeni ad");
        if (!StFirstRule(&a->rule)) {
            StSetStatus(ed.error);
            return true;
        }
        StDone(EdCharacterSetAliases(stb.character, "name_if", list, n + 1), "Ad eklendi: ne zaman değişeceğini seç.");
        return true;
    }
    return false;
}
// Yeni kosulun ilk hali: projenin ilk bayragi (yoksa 'olay1' eklenir) aciksa.
static bool StFirstRule(EdDlgRule* r) {
    memset(r, 0, sizeof(*r));
    strcpy_s(r->op, sizeof(r->op), "eq"), strcpy_s(r->value, sizeof(r->value), "1"), strcpy_s(r->kind, sizeof(r->kind), "flag");
    if (EdStoryFirstName(0, r->id, sizeof(r->id))) return true;
    if (!EdAddGameName("olay1", true)) return false;
    strcpy_s(r->id, sizeof(r->id), "olay1");
    return true;
}
// Portrenin ustune binen katmanlar (28.4): kosulu tutanlarin hepsi portrenin cercevesine cizilir.
static bool st_over_hidden;
static bool StCharacterOverlays(AnRows* L) { // donus: dosya degisti
    EdAlias list[MN_OVERLAYS + 1];
    int n = EdCharacterAliases(stb.character, "overlay", list);
    AnHead(L, "PORTRENİN ÜSTÜNE BİNEN KATMAN (koşula göre)");
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    for (int i = 0; i < n; ++i) {
        int m = LiContent(MAG_CONTENT_IMAGE, false, items, refs, SH_POPUP_ITEMS), picked = -1;
        ShRect r = AnNext(L);
        bool changed = AnShown(L, r) && ShFieldImage(ShId("stb.over", i), r, "Katman görseli", list[i].name, items, m, &picked) && picked >= 0;
        AnHint(L, "Saydam zeminli resim; portreyle aynı tuvalde çiz (damarlar, yara, gözyaşı). Bütün duygularda görünür.");
        if (changed) strcpy_s(list[i].name, sizeof(list[i].name), LiPicked(items, picked));
        EdDlgRule now;
        int result = StRuleRow(L, 910000 + i, &list[i].rule, &now);
        if (result == 1) list[i].rule = now, changed = true;
        if (result == 2) {
            memmove(&list[i], &list[i + 1], (size_t)(n - i - 1) * sizeof(list[0]));
            StDone(EdCharacterSetAliases(stb.character, "overlay", list, n - 1), "Katman kaldırıldı.");
            return true;
        }
        if (changed) {
            StDone(EdCharacterSetAliases(stb.character, "overlay", list, n), "Katman yazıldı.");
            return true;
        }
    }
    bool shown = !st_over_hidden;
    if (n && AnTog(L, "stb.overshow", 0, "Önizlemede göster", &shown)) st_over_hidden = !shown;
    if (n < MN_OVERLAYS && AnBtn(L, "stb.addover", 0, "+ Katman ekle (ör. karanlık yolda damarlar)", false)) {
        int image = -1;
        for (int a = 0; a < ed.project.count && image < 0; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_IMAGE) image = a;
        bool ok = image >= 0 || EdFail("Projede görsel yok: önce bir görsel içeri al.");
        if (ok) {
            memset(&list[n], 0, sizeof(list[n]));
            snprintf(list[n].name, sizeof(list[n].name), "@%s", ed.project.entries[image].id);
            ok = StFirstRule(&list[n].rule) && EdCharacterSetAliases(stb.character, "overlay", list, n + 1);
        }
        StDone(ok, "Katman eklendi: görselini ve ne zaman görüneceğini seç.");
        return true;
    }
    return false;
}
// Canli portre (Eksikler 18): agiz ve goz katmani; butun duygulara ya da tek duyguya. Onizlemede oynar.
static int st_live_mood; // 0: butun duygular, sonra duygu sirasi + 1
static bool st_live_talk = true;
static bool StCharacterLive(AnRows* L, const MnCharacter* who) {
    if (!who->portraits) return false;
    AnHead(L, "CANLI PORTRE (konuşurken ağız, göz kırpma)");
    if (st_live_mood > who->portraits) st_live_mood = 0;
    static const char* moods[MN_PORTRAITS + 1];
    int picked = -1;
    moods[0] = "Bütün duygular";
    for (int i = 0; i < who->portraits; ++i) moods[i + 1] = who->portrait[i].mood;
    if (AnPick(L, "stb.livemood", 0, "Hangi duyguda", moods[st_live_mood], moods, who->portraits + 1, &picked) && picked >= 0 && picked <= who->portraits)
        st_live_mood = picked;
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    static const char* const labels[2] = {"Açık ağız", "Kapalı göz"};
    static const char* const keys[2] = {"mouth", "blink"};
    for (int k = 0; k < 2; ++k) {
        const MnPortrait* p = st_live_mood ? &who->portrait[st_live_mood - 1] : NULL;
        const char* now = k ? (p ? p->blink : who->blink) : (p ? p->mouth : who->mouth);
        const int m = LiContent(MAG_CONTENT_IMAGE, true, items, refs, SH_POPUP_ITEMS);
        const ShRect r = AnNext(L);
        const bool changed = AnShown(L, r) && ShFieldImage(ShId("stb.live", k), r, labels[k], now[0] ? now : items[0], items, m, &picked) && picked >= 0;
        AnHint(L, k ? "Saydam zeminli resim: yalnız kapalı gözler, portreyle aynı tuvalde. Birkaç saniyede bir görünür."
                    : "Saydam zeminli resim: yalnız açık ağız, portreyle aynı tuvalde. Satır yazılırken ve sesi çalarken oynar.");
        if (!changed) continue;
        const char* mood = p ? p->mood : "*";
        char line[160] = "";
        if (picked) snprintf(line, sizeof(line), "%s|%s|%s\n", keys[k], mood, LiPicked(items, picked));
        StDone(EdCharacterRow(stb.character, keys[k], mood, line), picked ? "Canlı portre yazıldı: soldaki önizlemede oynar." : "Kaldırıldı.");
        return true;
    }
    if (who->mouth[0] || (st_live_mood && who->portrait[st_live_mood - 1].mouth[0])) (void)AnTog(L, "stb.livetalk", 0, "Önizlemede konuşsun", &st_live_talk);
    return false;
}
static bool StCharacterLook(AnRows* L, const MnCharacter* who) {
    const MnTalkStyle* s = &who->look;
    AnHead(L, "KONUŞMA GÖRÜNÜŞÜ (yalnız bu karakter)");
    static const char* items[SH_POPUP_ITEMS];
    static char ids[SH_POPUP_ITEMS][72];
    static const char* const ref_labels[4] = {"Kutu görseli", "Ad etiketi görseli", "Tema müziği", "Harf sesi"};
    const char* refs[4] = {s->box, s->plate, s->theme, s->voice};
    for (int k = 0; k < 4; ++k) { // gorsel ve sesler
        MagContentType type = k < 2 ? MAG_CONTENT_IMAGE : MAG_CONTENT_SOUND;
        int n = 0, picked = -1;
        items[n] = k < 2 ? "(oyununki)" : "(yok)", ids[n++][0] = 0;
        for (int a = 0; a < ed.project.count && n < SH_POPUP_ITEMS; ++a)
            if (ed.project.entries[a].type == type) {
                snprintf(ids[n], 72, "@%s", ed.project.entries[a].id);
                items[n] = ids[n], ++n;
            }
        ShRect r = AnNext(L);
        if (!AnShown(L, r)) continue;
        const char* now = refs[k][0] ? refs[k] : items[0];
        bool hit = k < 2 ? ShFieldImage(ShId("stb.lookref", k), r, ref_labels[k], now, items, n, &picked)
                         : ShFieldChoice(ShId("stb.lookref", k), r, ref_labels[k], now, items, n, &picked);
        if (k == 2) AnHint(L, "Bu karakter konuşurken çalar; konuşma bitince oyunun müziğine döner.");
        if (k == 3) AnHint(L, "Yazı çıkarken harflerle birlikte duyulan kısa ses.");
        if (!hit || picked < 0 || picked >= n) continue;
        StDone(EdCharacterLook(stb.character, mn_look_keys[k], ids[picked]), "Görünüş yazıldı.");
        return true;
    }
    static const char* const color_labels[4] = {"Yazı rengi", "Ad rengi", "Yankı rengi", "Kenar rengi"};
    static const u32 color_default[4] = {0xF2EFE6, 0xD9C08A, 0x7A1F1F, 0xBFA77A};
    const u32 colors[4] = {s->text, s->name, s->echo, s->edge};
    for (int k = 0; k < 4; ++k) { // renkler: x genel renge dondurur
        ShRect r = AnNext(L);
        if (!AnShown(L, r)) continue;
        bool own = colors[k] != 0;
        u32 c = own ? colors[k] & 0xFFFFFF : color_default[k];
        if (ShFieldColor(ShId("stb.lookcolor", k), own ? StCell(r, 0, 0.88f) : r, color_labels[k], &c)) {
            char hex[8];
            snprintf(hex, sizeof(hex), "%06X", c & 0xFFFFFF);
            StDone(EdCharacterLook(stb.character, mn_look_keys[4 + k], hex), "Renk yazıldı.");
            return true;
        }
        if (k == 2) AnHint(L, "Yazının arkasında kayan ikinci gölge (tekinsiz sesler için).");
        if (!own) continue;
        ShRect del = StCell(r, 0.88f, 1);
        ShFieldSeen(ShId("stb.lookclear", k), del);
        if (LoSmallButton(ShId("stb.lookclear", k), del, "×")) {
            StDone(EdCharacterLook(stb.character, mn_look_keys[4 + k], NULL), "Renk oyununkine döndü.");
            return true;
        }
    }
    static const char* const number_labels[6] = {"Konuşma hızı (%)",    "Satır sonunda bekle (ms)", "Yazı titremesi (px)",
                                                 "Müziği kıs (%)", "Ekranı karart (%)",        "Ses perdesi (%)"};
    static const short number_default[6] = {100, 0, 0, 0, 0, 100}, number_step[6] = {10, 50, 1, 10, 10, 5};
    const int numbers[6] = {s->speed, s->pause, s->shake, s->hush, s->pale, s->pitch};
    for (int k = 0; k < 6; ++k) {
        int v = numbers[k] ? numbers[k] : number_default[k];
        if (!AnNum(L, "stb.looknum", k, number_labels[k], &v, mn_look_range[8 + k][0], mn_look_range[8 + k][1], number_step[k])) continue;
        char value[16];
        snprintf(value, sizeof(value), "%d", v);
        StDone(EdCharacterLook(stb.character, mn_look_keys[8 + k], v == number_default[k] ? NULL : value), "Görünüş yazıldı.");
        return true;
    }
    return false;
}
// ---- Karakterler ----
// Birakilan ya da secilen PNG: Karakterler bolumunde secili karakterin duygusu olur; baska bolumde yalniz projeye girer.
// Birakilan ses (Eksikler 18): adi bir satirin kimligiyse (nermin_n1.ogg) o satira, degilse secili karta baglanir.
static bool SoDropFile(const wchar_t* path); // sound_screen.c
static bool StDropVoice(const wchar_t* path) {
    const wchar_t* base = wcsrchr(path, L'\\');
    char file[128] = "", text[200];
    base = base ? base + 1 : path;
    for (int i = 0; base[i] && i < 120; ++i) file[i] = base[i] < 128 ? (char)base[i] : '_', file[i + 1] = 0;
    if (strrchr(file, '.')) *strrchr(file, '.') = 0;
    const int keep = ed_story_asset;
    EdVoiceLine at = {0};
    bool named = EdVoiceFind(file, &at), ok;
    ed.error[0] = 0;
    if (!named && stb.section == ST_SEC_DIALOGUE && st.node >= 0 && st.node < ed_story.nodes && ed_story.node[st.node].text[0])
        at.asset = ed_story_asset, at.node = st.node, at.reply = -1, named = true;
    if (named) {
        ok = EdVoiceTake(path, file, &at);
        if (EdStoryOpen(at.asset) && at.node < ed_story.nodes)
            snprintf(text, sizeof(text), "Ses bağlandı: %.40s, \"%.60s\"%s%s", ed.project.entries[at.asset].id + 9,
                     StBody(at.reply >= 0 ? ed_story.choice[at.reply].text : ed_story.node[at.node].text), at.lang[0] ? " · " : "", at.lang);
        else strcpy_s(text, sizeof(text), "Ses bağlandı.");
    } else {
        ok = SoDropFile(path);
        strcpy_s(text, sizeof(text), "Ses projeye eklendi. Bir karta bağlamak için kartı seçip bırak ya da sağ panelde Ses satırından seç.");
    }
    if (keep >= 0) EdStoryOpen(keep);
    StDone(ok, text);
    return ok;
}
static bool StDropFile(const wchar_t* path) {
    const wchar_t* dot = wcsrchr(path, L'.');
    if (dot && (!_wcsicmp(dot, L".wav") || !_wcsicmp(dot, L".ogg"))) return StDropVoice(path);
    if (!dot || _wcsicmp(dot, L".png")) {
        StSetStatus("Bu ekrana ses (WAV, OGG) bırakılır: satırın sesi olur. PNG, Karakterler bölümünde portre olur.");
        return false;
    }
    char name[64], image[64], ref[96], mood[64];
    EdImageBase(path, name, sizeof(name));
    const bool portrait = stb.section == ST_SEC_CHARACTER && stb.character >= 0 && stb.character < ed.project.count &&
                          ed.project.entries[stb.character].type == MAG_CONTENT_CHARACTER;
    static MnCharacter who;
    if (portrait && EdCharacterLoad(stb.character, &who)) {
        const char* own = EdAssetName(stb.character);
        char shown[64], first[64];
        if (!EdNameFromText(who.name, shown, sizeof(shown))) strcpy_s(shown, sizeof(shown), own);
        strcpy_s(first, sizeof(first), shown); // "Nermin Teyze": nermin_mutlu.png da olur
        if (strchr(first, '_')) *strchr(first, '_') = 0;
        const char* const names[3] = {own, shown, first};
        strcpy_s(mood, sizeof(mood), name);
        for (int i = 0; i < 3; ++i) { // kate_mutlu -> mutlu; kate -> normal
            const size_t n = strlen(names[i]);
            if (n < 2 || strncmp(name, names[i], n) || (name[n] && name[n] != '_')) continue;
            strcpy_s(mood, sizeof(mood), name[n] ? name + n + 1 : "normal");
            break;
        }
        if (!mood[0]) strcpy_s(mood, sizeof(mood), "normal");
        mood[23] = 0;
        const int had = MnMoodIndex(&who, mood);
        if (had >= 0) { // ayni duygu: resim yerinde yenilenir
            const int old = EdFindAsset(who.portrait[had].image);
            StDone(old >= 0 && EdReimportImage(old, path), "Portrenin resmi yenilendi.");
            return old >= 0;
        }
        snprintf(image, sizeof(image), "%.32s_%.23s", own, mood);
        for (int k = 2; snprintf(ref, sizeof(ref), "@image.%s", image) > 0 && EdFindAsset(ref) >= 0 && k < 100; ++k)
            snprintf(image, sizeof(image), "%.32s_%.23s_%d", own, mood, k);
        ed.error[0] = 0;
        const int a = EdImportImage(path, image);
        const bool ok = a >= 0 && EdSetPortrait(stb.character, mood, a);
        char text[160];
        snprintf(text, sizeof(text), "%.40s duygusu eklendi.", mood);
        StDone(ok, text);
        return ok;
    }
    strcpy_s(image, sizeof(image), name);
    for (int k = 2; snprintf(ref, sizeof(ref), "@image.%s", image) > 0 && EdFindAsset(ref) >= 0 && k < 100; ++k) snprintf(image, sizeof(image), "%.50s_%d", name, k);
    ed.error[0] = 0;
    const bool ok = EdImportImage(path, image) >= 0;
    StDone(ok, "Görsel projeye eklendi: portre, belge resmi ve Yakından bak listelerinde görünür.");
    return ok;
}
static void StCharacterBook(ShRect r, int* selected) {
    static const char* labels[64];
    static char names[64][100];
    static int assets[64];
    static MnCharacter who;
    int n = 0, current = -1;
    for (int a = 0; a < ed.project.count && n < 64; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
            const char* dot = strchr(ed.project.entries[a].id, '.');
            if (EdCharacterLoad(a, &who) && who.name[0])
                snprintf(names[n], sizeof(names[n]), "%s", who.name);
            else
                snprintf(names[n], sizeof(names[n]), "%s", dot ? dot + 1 : ed.project.entries[a].id);
            labels[n] = names[n];
            if (a == stb.character) current = n;
            assets[n++] = a;
        }
    if (current < 0 && n) current = 0, stb.character = assets[0];
    f32 lw = fminf(ShDp(240), r.w * 0.3f);
    bool made = false;
    int clicked = StBookList((ShRect){r.x, r.y, lw, r.h}, "stb.char", labels, n, current, "+ Yeni karakter", &made);
    if (clicked >= 0) stb.character = assets[clicked], *selected = stb.last_selected = stb.character;
    if (made) {
        ShAskWord("Yeni karakter", "Oyunda görünen adı. Örnek: Nermin Teyze.", "", StNewCharacterDone);
        return;
    }
    if (stb.character < 0 || !EdCharacterLoad(stb.character, &who)) return;
    f32 fx = r.x + lw + ShDp(8), fw = r.w - lw - ShDp(8), pw = fminf(ShDp(220), fw * 0.34f);
    ShRect preview = {fx + fw - pw, r.y, pw, r.h};
    AnRows L = StBookForm((ShRect){fx, r.y, fw - pw - ShDp(8), r.h});
    char ref[96];
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[stb.character].id);
    char head[128];
    snprintf(head, sizeof(head), "KARAKTER · %s", ed.project.entries[stb.character].id);
    AnHead(&L, head);
    char name[96];
    strcpy_s(name, sizeof(name), who.name);
    if (AnTxt(&L, "stb.cname", 0, "Adı", name, sizeof(name)) && strcmp(name, who.name)) {
        StDone(EdCharacterSetName(stb.character, name), "Ad yazıldı.");
        return;
    }
    { // yazi tipi
        static const char* fonts[32];
        static char font_refs[32][72];
        int f = 0, picked = -1;
        fonts[f] = "(oyunun yazı tipi)", font_refs[f][0] = 0, ++f;
        for (int a = 0; a < ed.project.count && f < 32; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_FONT) snprintf(font_refs[f], 72, "@%s", ed.project.entries[a].id), fonts[f] = font_refs[f], ++f;
        if (AnPick(&L, "stb.cfont", 0, "Yazı tipi", who.font[0] ? who.font : "(oyunun yazı tipi)", fonts, f, &picked) && picked >= 0 && picked < f) {
            StDone(EdSetCharacterFont(stb.character, font_refs[picked]), "Yazı tipi yazıldı.");
            return;
        }
    }
    AnHead(&L, "PORTRELER (duygular)");
    static const char* images[SH_POPUP_ITEMS];
    static char image_ids[SH_POPUP_ITEMS][64];
    static int image_assets[SH_POPUP_ITEMS];
    int m = 0;
    for (int a = 0; a < ed.project.count && m < SH_POPUP_ITEMS; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_IMAGE) {
            const char* d = strchr(ed.project.entries[a].id, '.');
            strcpy_s(image_ids[m], 64, d ? d + 1 : ed.project.entries[a].id);
            images[m] = image_ids[m], image_assets[m++] = a;
        }
    for (int p = 0; p < who.portraits; ++p) {
        int picked = -1;
        const char* shown = strchr(who.portrait[p].image, '.') ? strchr(who.portrait[p].image, '.') + 1 : who.portrait[p].image;
        if (AnPick(&L, "stb.cmood", p, who.portrait[p].mood, shown, images, m, &picked) && picked >= 0 && picked < m) {
            StDone(EdSetPortrait(stb.character, who.portrait[p].mood, image_assets[picked]), "Portre yazıldı.");
            return;
        }
        char del[64];
        snprintf(del, sizeof(del), "'%s' duygusunu sil", who.portrait[p].mood);
        if (AnBtn(&L, "stb.cdel", p, del, false)) {
            StDone(EdSetPortrait(stb.character, who.portrait[p].mood, -1), "Duygu silindi.");
            return;
        }
    }
    AnTxt(&L, "stb.cnewmood", 0, "Yeni duygu adı", stb.new_mood, sizeof(stb.new_mood));
    if (AnBtn(&L, "stb.caddmood", 0, "+ Duygu ekle (sonra görselini seç)", false)) {
        int image = who.portraits ? EdFindAsset(who.portrait[0].image) : (m ? image_assets[0] : -1);
        if (image < 0) { // projede hic gorsel yok: dosya secilir
            stb.want_image = true;
            return;
        }
        if (!stb.new_mood[0]) strcpy_s(stb.new_mood, sizeof(stb.new_mood), who.portraits ? "yeni" : "normal");
        bool ok = image >= 0 && EdSetPortrait(stb.character, stb.new_mood, image);
        StDone(ok, "Duygu eklendi.");
        if (ok) stb.new_mood[0] = 0;
        return;
    }
    if (AnBtn(&L, "stb.cimport", 0, "+ PNG'den duygu…", false)) stb.want_image = true;
    AnHint(&L, "Bir ya da birkaç PNG seç (ya da bu ekrana sürükle): her dosya bir duygu olur, adı dosyanın adıdır (kate_mutlu.png → mutlu). Aynı duygu varsa resmi yenilenir.");
    AnHead(&L, "KONUŞTUĞU DİYALOGLAR");
    int shown_dialogues = 0;
    static bool speaks_in[MAG_CONTENT_LIMIT], acts_in[MAG_CONTENT_LIMIT];
    static uint64_t speaks_revision = UINT64_MAX;
    static int speaks_character = -1;
    if (speaks_revision != ed_revision || speaks_character != stb.character) { // proje degisince yeniden taranir
        static EdDialogue scan;
        static char text[EX_BYTES];
        speaks_revision = ed_revision, speaks_character = stb.character;
        for (int a = 0; a < ed.project.count && a < MAG_CONTENT_LIMIT; ++a) {
            speaks_in[a] = acts_in[a] = false;
            wchar_t path[1024];
            if (ed.project.entries[a].type == MAG_CONTENT_CINEMA) { // alt yazisinda konusan
                char word[100];
                snprintf(word, sizeof(word), " %s ", ref);
                acts_in[a] = MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && EdRead(path, text, sizeof(text)) && strstr(text, word) != NULL;
                continue;
            }
            if (ed.project.entries[a].type != MAG_CONTENT_DIALOGUE || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) ||
                !EdRead(path, text, sizeof(text)) || !EdDlgParse(text, &scan))
                continue;
            bool speaks = !strcmp(scan.speaker, ref);
            for (int i = 0; i < scan.nodes && !speaks; ++i) speaks = !strcmp(scan.node[i].who, ref);
            speaks_in[a] = speaks;
        }
    }
    for (int a = 0; a < ed.project.count && a < MAG_CONTENT_LIMIT; ++a) {
        if (!speaks_in[a]) continue;
        if (AnBtn(&L, "stb.cdlg", a, ed.project.entries[a].id, false)) {
            stb.section = ST_SEC_DIALOGUE, st.want_asset = a;
            return;
        }
        ++shown_dialogues;
    }
    if (!shown_dialogues) AnInfo(&L, "Henüz hiçbir diyalogda konuşmuyor.");
    { // baska rollerdeki isleri: konustugu sinematikler, ayni adli animasyon
        char anim[96];
        snprintf(anim, sizeof(anim), "@anim.%s", EdAssetName(stb.character));
        const int motion = EdFindAsset(anim);
        int films = 0;
        for (int a = 0; a < ed.project.count && a < MAG_CONTENT_LIMIT; ++a) films += acts_in[a];
        if (films || motion >= 0) AnHead(&L, "SİNEMATİK VE ANİMASYON");
        for (int a = 0; a < ed.project.count && a < MAG_CONTENT_LIMIT; ++a) {
            char label[96];
            snprintf(label, sizeof(label), "→ Sinematikte aç: %s", EdAssetName(a));
            if (acts_in[a] && AnBtn(&L, "stb.ccin", a, label, false)) st.go = a + 1;
        }
        if (motion >= 0 && AnBtn(&L, "stb.canim", 0, "→ Animatörde aç", false)) st.go = motion + 1;
    }
    if (StCharacterNames(&L) || StCharacterLive(&L, &who) || StCharacterOverlays(&L) || StCharacterLook(&L, &who)) return;
    StBookFormEnd(&L);
    // Onizleme: varsayilan portre buyuk.
    ShFillRound(preview, 6, shu.theme.panel_alt);
    int mood = st_live_mood > 0 && st_live_mood <= who.portraits ? st_live_mood - 1 : MnDefaultMood(&who);
    if (mood >= 0) {
        ShThumb(ShInset(preview, 10), who.portrait[mood].image);
        const uint64_t time = GetTickCount64() * 60 / 1000;
        const char* live[2] = {MagPortraitBlink(&who, mood, time), MagPortraitMouth(&who, mood, st_live_talk, -1, time)};
        for (int i = 0; i < 2; ++i)
            if (live[i]) ShThumb(ShInset(preview, 10), live[i]);
        if (who.mouth[0] || who.blink[0] || who.portrait[mood].mouth[0] || who.portrait[mood].blink[0]) sh_live = sh_live > 1 ? sh_live : 1;
        for (int i = 0; i < who.overlays && !st_over_hidden; ++i) ShThumb(ShInset(preview, 10), who.overlay[i].image); // ayni tuval, ayni yer
    }
    else ShPvLine((ShRect){preview.x + ShDp(10), preview.y + ShDp(10), preview.w - ShDp(20), ShDp(22)}, 12, shu.theme.dim, "Portre yok");
}

// ---- Lore ----
// ---- Belgeler (Eksikler 7): esyanin sayfalari, yazi ve resim; sagda oyundaki gorunusu ----
static void UiWindowLookOf(int id, MagWindowLook* l); // ui_screen.c
static uint64_t StDocTextId(int doc, int page) { return ShId("stb.doctext", doc * MAG_ITEM_PAGES + page); } // belge basina ayri alan
// Yazilirken baska belgeye ya da bolume gecildi: metin kendi belgesine yazilir. Donus: yazildi.
static bool StDocPending(int drawn) {
    static EdPage page[MAG_ITEM_PAGES + 1];
    if (!sha.id) return false;
    for (int a = 0; a < ed.project.count; ++a) {
        if (a == drawn || ed.project.entries[a].type != MAG_CONTENT_ITEM) continue;
        for (int i = 0; i < MAG_ITEM_PAGES; ++i) {
            if (sha.id != StDocTextId(a, i)) continue;
            char text[MAG_ITEM_PAGE];
            uint64_t id;
            if (shu.focus == sha.id) shu.focus = 0; // alani artik cizilmiyor
            int count = EdItemPages(a, page, NULL, 0);
            if (!ShAreaPending(&id, text, sizeof(text)) || i >= count || !strcmp(page[i].text, text)) return false;
            strcpy_s(page[i].text, sizeof(page[i].text), text);
            StDone(EdItemSetPages(a, page, count), "Sayfa yazıldı.");
            return true;
        }
    }
    return false;
}
static void StDocBook(ShRect r, int* selected) {
    static const char* labels[256];
    static char names[256][64];
    static int assets[256], bare[SH_POPUP_ITEMS], n, bare_count;
    static const char* bare_items[SH_POPUP_ITEMS];
    static unsigned revision = 0xFFFFFFFFu;
    static EdPage page[MAG_ITEM_PAGES + 1];
    if (revision != ed_revision) { // esyalar proje degisince yeniden okunur
        revision = ed_revision, n = bare_count = 0;
        for (int a = 0; a < ed.project.count; ++a) {
            if (ed.project.entries[a].type != MAG_CONTENT_ITEM) continue;
            char name[64] = "";
            int pages = EdItemPages(a, page, name, sizeof(name));
            if (pages > 0 && n < 256) {
                snprintf(names[n], sizeof(names[0]), "%s", name[0] ? name : ed.project.entries[a].id);
                labels[n] = names[n], assets[n++] = a;
            } else if (bare_count < SH_POPUP_ITEMS)
                bare_items[bare_count] = ed.project.entries[a].id, bare[bare_count++] = a;
        }
    }
    int current = -1;
    for (int i = 0; i < n; ++i)
        if (assets[i] == stb.doc) current = i;
    if (current < 0 && n && (stb.doc < 0 || stb.doc >= ed.project.count || ed.project.entries[stb.doc].type != MAG_CONTENT_ITEM))
        current = 0, stb.doc = assets[0];
    f32 lw = fminf(ShDp(230), r.w * 0.28f);
    bool made = false;
    int clicked = StBookList((ShRect){r.x, r.y, lw, r.h}, "stb.doc", labels, n, current, "+ Yeni belge", &made);
    if (clicked >= 0) stb.doc = assets[clicked], stb.doc_page = 0, *selected = stb.last_selected = stb.doc;
    if (StDocPending(stb.doc)) return;
    if (made) {
        char name[48];
        for (int k = 1; k < 1000; ++k) {
            char ref[64];
            snprintf(name, sizeof(name), "belge%d", k);
            snprintf(ref, sizeof(ref), "@item.%s", name);
            if (EdFindAsset(ref) < 0) break;
        }
        int a = EdNewContent(MAG_CONTENT_ITEM, name);
        memset(&page[0], 0, sizeof(page[0]));
        strcpy_s(page[0].text, sizeof(page[0].text), "Belgenin metni.");
        bool ok = a >= 0 && EdItemSetPages(a, page, 1);
        if (a >= 0) stb.doc = a, stb.doc_page = 0;
        StDone(ok, "Belge eklendi. Seviye'de bir nesneye Davranış ekle → Belge ile bağla.");
        return;
    }
    f32 fx = r.x + lw + ShDp(8), fw = r.w - lw - ShDp(8), pw = fw * 0.44f;
    AnRows L = StBookForm((ShRect){fx, r.y, fw - pw - ShDp(8), r.h});
    ShRect view = {fx + fw - pw, r.y, pw, r.h};
    char title[64] = "";
    int count = stb.doc >= 0 ? EdItemPages(stb.doc, page, title, sizeof(title)) : -1, picked = -1;
    if (bare_count && AnPick(&L, "stb.docitem", 0, "Eşyaya sayfa ekle", "(eşya seç)", bare_items, bare_count, &picked) && picked >= 0 && picked < bare_count) {
        memset(&page[0], 0, sizeof(page[0]));
        strcpy_s(page[0].text, sizeof(page[0].text), "Belgenin metni.");
        stb.doc = bare[picked], stb.doc_page = 0;
        StDone(EdItemSetPages(stb.doc, page, 1), "Eşya artık okunabilir bir belge.");
        return;
    }
    if (count < 0) {
        AnInfo(&L, "Soldan bir belge seç ya da yeni belge ekle.");
        StBookFormEnd(&L);
        return;
    }
    char head[128];
    snprintf(head, sizeof(head), "BELGE · %s", ed.project.entries[stb.doc].id);
    AnHead(&L, head);
    char renamed[64];
    strcpy_s(renamed, sizeof(renamed), title);
    if (AnTxt(&L, "stb.docname", 0, "Başlık (eşyanın adı)", renamed, sizeof(renamed)) && strcmp(renamed, title)) {
        StDone(EdItemSetName(stb.doc, renamed), "Başlık yazıldı.");
        return;
    }
    if (stb.doc_page >= count) stb.doc_page = count ? count - 1 : 0;
    if (stb.doc_text_for != stb.doc * 100 + count) { // baska belge ya da sayfa sayisi degisti
        for (int i = 0; i < count; ++i) strcpy_s(stb.doc_text[i], sizeof(stb.doc_text[0]), page[i].text);
        stb.doc_text_for = stb.doc * 100 + count;
    }
    static const char* images[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    int m = LiContent(MAG_CONTENT_IMAGE, true, images, refs, SH_POPUP_ITEMS);
    for (int i = 0; i < count; ++i) {
        ShRect r1 = AnNext(&L);
        if (AnShown(&L, r1)) { // sayfa basligi ve islemleri
            char label[32];
            snprintf(label, sizeof(label), "Sayfa %d / %d", i + 1, count);
            if (LoRowButton(ShId("stb.docsel", i), StCell(r1, 0, 0.55f), label, i == stb.doc_page)) stb.doc_page = i;
            static const char* const marks[3] = {"↑", "↓", "✕"};
            for (int k = 0; k < 3; ++k) {
                ShRect b = StCell(r1, 0.55f + 0.15f * (f32)k, 0.70f + 0.15f * (f32)k);
                ShFieldSeen(ShId("stb.docop", i * 4 + k), b);
                if (!LoSmallButton(ShId("stb.docop", i * 4 + k), b, marks[k])) continue;
                int to = i + (k ? 1 : -1);
                if (k == 2) memmove(&page[i], &page[i + 1], (size_t)(count - i - 1) * sizeof(page[0]));
                else if (to < 0 || to >= count) continue;
                else {
                    EdPage t = page[i];
                    page[i] = page[to], page[to] = t, stb.doc_page = to;
                }
                stb.doc_text_for = -1;
                StDone(EdItemSetPages(stb.doc, page, k == 2 ? count - 1 : count), k == 2 ? "Sayfa silindi." : "Sayfa taşındı.");
                return;
            }
        }
        ShRect box = AnNext(&L);
        box.h = ShDp(26) * 6;
        AnGrow(&L, box.h - ShDp(26));
        if (AnShown(&L, box) || (box.y < L.area.y + L.area.h && box.y + box.h > L.area.y)) {
            uint64_t id = StDocTextId(stb.doc, i);
            ShAreaLeave(id, box);
            ShFieldSeen(ShId("stb.doctext", i), box);
            if (shu.focus != id && sha.id != id) strcpy_s(stb.doc_text[i], sizeof(stb.doc_text[0]), page[i].text);
            else stb.doc_page = i;
            int result = ShTextArea(id, box, stb.doc_text[i], sizeof(stb.doc_text[0]), 13, SH_AREA_MULTILINE, "Sayfanın metni…");
            if (result == SH_AREA_COMMIT && strcmp(stb.doc_text[i], page[i].text)) {
                strcpy_s(page[i].text, sizeof(page[i].text), stb.doc_text[i]);
                StDone(EdItemSetPages(stb.doc, page, count), "Sayfa yazıldı.");
                return;
            }
        }
        ShRect ir = AnNext(&L);
        if (AnShown(&L, ir) && ShFieldImage(ShId("stb.docimage", i), ir, "Resim (yazının üstünde)", page[i].picture[0] ? page[i].picture : images[0], images, m, &picked) &&
            picked >= 0 && picked < m) {
            strcpy_s(page[i].picture, sizeof(page[i].picture), picked ? images[picked] : "");
            stb.doc_page = i;
            StDone(EdItemSetPages(stb.doc, page, count), "Sayfanın resmi yazıldı.");
            return;
        }
        AnGrow(&L, ShDp(8));
    }
    if (count < MAG_ITEM_PAGES && AnBtn(&L, "stb.docadd", 0, "+ Sayfa", false)) {
        memset(&page[count], 0, sizeof(page[0]));
        stb.doc_page = count;
        StDone(EdItemSetPages(stb.doc, page, count + 1), "Sayfa eklendi.");
        return;
    }
    AnInfo(&L, "Metinde {key use}, {value ad}, {i}…{/i} gibi işaretler çalışır.");
    StBookFormEnd(&L);
    // Onizleme: motorun okuyucusu, projenin pencere gorunusuyle.
    if (!count || view.w < 40) return;
    int vw = 960, vh = 540;
    if (!AnBuffer(&stb.doc_frame, vw, vh)) return;
    u32* px = (u32*)stb.doc_frame.memory;
    for (int i = 0; i < vw * vh; ++i) px[i] = 0x1B2128;
    const int keep_w = mag_view_w, keep_h = mag_view_h, keep_hits = mag_ui_hit_count;
    const MagWindowLook keep_look = mag_windows[MAG_WIN_READER];
    GameOffscreenBuffer* old = mag_buffer;
    UiWindowLookOf(MAG_WIN_READER, &mag_windows[MAG_WIN_READER]);
    mag_view_w = vw, mag_view_h = vh, mag_project = ed.project, mag_buffer = &stb.doc_frame;
    MagImageTarget(&stb.doc_frame);
    const EdPage* p = &page[stb.doc_page];
    MagDrawReaderView(title, MagExpandPlain(shu.focus == StDocTextId(stb.doc, stb.doc_page) ? stb.doc_text[stb.doc_page] : p->text), p->picture, stb.doc_page, count);
    mag_buffer = old;
    MagImageTarget(old);
    mag_view_w = keep_w, mag_view_h = keep_h, mag_ui_hit_count = keep_hits;
    mag_windows[MAG_WIN_READER] = keep_look;
    f32 s = fminf(view.w / (f32)vw, view.h / (f32)vh);
    ShRect in = {view.x, view.y, (f32)vw * s, (f32)vh * s};
    ShBlitClip(&stb.doc_frame, in, view);
    ShOutlineClip(in, view, shu.theme.border);
}
static void StLoreBook(ShRect r) {
    static const char* labels[128];
    static int index[128];
    int n = 0, current = -1;
    if (!EdLoreLoad()) ed_lore_count = 0;
    for (int i = 0; i < ed_lore_count && n < 128; ++i)
        if (!strcmp(ed_lore[i].kind, "entry")) {
            labels[n] = ed_lore[i].title[0] ? ed_lore[i].title : ed_lore[i].key;
            if (i == stb.lore) current = n;
            index[n++] = i;
        }
    if (current < 0 && n) current = 0, stb.lore = index[0];
    if (!n) stb.lore = -1;
    f32 lw = fminf(ShDp(260), r.w * 0.34f);
    bool made = false;
    int clicked = StBookList((ShRect){r.x, r.y, lw, r.h}, "stb.lore", labels, n, current, "+ Yeni lore kaydı", &made);
    if (clicked >= 0) stb.lore = index[clicked];
    if (made) {
        char key[32];
        for (int k = 1; k < 1000; ++k) {
            snprintf(key, sizeof(key), "kayit%d", k);
            bool used = false;
            for (int i = 0; i < ed_lore_count && !used; ++i) used = !strcmp(ed_lore[i].key, key);
            if (!used) break;
        }
        StDone(EdLoreSet("entry", key, "Yeni kayıt", "Bu dünyada…"), "Lore kaydı eklendi.");
        if (EdLoreLoad())
            for (int i = 0; i < ed_lore_count; ++i)
                if (!strcmp(ed_lore[i].key, key)) stb.lore = i;
        return;
    }
    if (stb.lore < 0 || stb.lore >= ed_lore_count) return;
    EdLoreEntry e = ed_lore[stb.lore];
    ShRect form = {r.x + lw + ShDp(8), r.y, r.w - lw - ShDp(8), r.h};
    AnRows L = StBookForm(form);
    char head[128];
    snprintf(head, sizeof(head), "LORE · %s", e.key);
    AnHead(&L, head);
    char title[128];
    strcpy_s(title, sizeof(title), e.title);
    if (AnTxt(&L, "stb.ltitle", 0, "Başlık", title, sizeof(title)) && strcmp(title, e.title)) {
        StDone(EdLoreSet("entry", e.key, title, e.text), "Başlık yazıldı.");
        return;
    }
    AnInfo(&L, "Metin (Ctrl+Enter ya da başka yere tıkla: yazılır):");
    ShRect box = AnNext(&L);
    box.h = ShDp(26) * 8;
    AnGrow(&L, box.h - ShDp(26));
    uint64_t id = ShId("stb.ltext", 0);
    ShAreaLeave(id, box);
    if (stb.lore_text_for != stb.lore && shu.focus != id) strcpy_s(stb.lore_text, sizeof(stb.lore_text), e.text), stb.lore_text_for = stb.lore;
    if (AnShown(&L, box) || box.y < form.y + form.h) {
        int result = ShTextArea(id, box, stb.lore_text, sizeof(stb.lore_text), 13, SH_AREA_MULTILINE, "Lore metni…");
        if (result == SH_AREA_COMMIT && strcmp(stb.lore_text, e.text)) {
            StDone(EdLoreSet("entry", e.key, e.title, stb.lore_text), "Lore metni yazıldı.");
            stb.lore_text_for = -1;
        }
    }
    if (AnBtn(&L, "stb.ldel", 0, "Bu kaydı sil", false)) {
        StDone(EdLoreDelete("entry", e.key), "Lore kaydı silindi.");
        stb.lore = -1;
    }
    StBookFormEnd(&L);
}

// ---- Ceviri ----
static void StLanguageBook(ShRect r) {
    const ShTheme* t = &shu.theme;
    static char codes[16][16];
    static const char* items[16];
    int nc = EdLanguages(codes, 16), picked = -1;
    for (int i = 0; i < nc; ++i) items[i] = codes[i];
    bool known = false;
    for (int i = 0; i < nc; ++i) known = known || !strcmp(codes[i], stb.lang);
    if (!known) strcpy_s(stb.lang, sizeof(stb.lang), nc ? codes[0] : "");
    f32 h = ShDp(26), x = r.x, y = r.y;
    if (nc && ShFieldChoice(ShId("stb.lang", 0), (ShRect){x, y, ShDp(200), h}, "Dil", stb.lang, items, nc, &picked) && picked >= 0 && picked < nc)
        strcpy_s(stb.lang, sizeof(stb.lang), codes[picked]);
    x += ShDp(208);
    ShFieldText(ShId("stb.newlang", 0), (ShRect){x, y, ShDp(150), h}, "Yeni", stb.new_lang, sizeof(stb.new_lang));
    x += ShDp(156);
    ShRect add = {x, y, ShDp(150), h};
    ShFieldSeen(ShId("stb.addlang", 0), add);
    if (LoRowButton(ShId("stb.addlang", 0), add, "+ Dil (eksikleri ekle)", false)) {
        const char* code = stb.new_lang[0] ? stb.new_lang : stb.lang;
        int added = EdNewLanguage(code);
        char m[96];
        snprintf(m, sizeof(m), "%s: %d metin çeviriye eklendi.", code, added);
        StDone(added >= 0, m);
        if (added >= 0) strcpy_s(stb.lang, sizeof(stb.lang), code), stb.new_lang[0] = 0;
    }
    x += ShDp(156);
    ShRect miss = {x, y, ShDp(180), h};
    ShFieldSeen(ShId("stb.missing", 0), miss);
    ShFieldToggle(ShId("stb.missing", 0), miss, "Yalnız eksikler", &stb.missing_only);
    x += ShDp(186);
    if (x + ShDp(328) > r.x + r.w) x = r.x, y += h + ShDp(6); // dar alanda ikinci satir
    ShRect table_out = {x, y, ShDp(170), h};
    if (x + table_out.w <= r.x + r.w) {
        ShFieldSeen(ShId("stb.export", 0), table_out);
        if (LoRowButton(ShId("stb.export", 0), table_out, "Çevirmene tablo ver…", false)) {
            const bool ok = EdExportTexts();
            StDone(ok, "Oyunun bütün yazıları lang/tum_metinler.tsv dosyasında (Excel ile açılır).");
            wchar_t folder[1024];
            if (ok && MagEditorAssetPath("lang", folder, 1024)) wcscpy_s(sh_folder, 1100, folder), sh_folder_want = true;
        }
        x += table_out.w + ShDp(8);
        ShRect voices = {x, y, ShDp(150), h};
        if (x + voices.w <= r.x + r.w) {
            ShFieldSeen(ShId("stb.voices", 0), voices);
            if (LoRowButton(ShId("stb.voices", 0), voices, "Seslendirme listesi…", false)) {
                int missing = 0;
                const int lines = EdExportVoices(&missing);
                char m[160];
                snprintf(m, sizeof(m), "lang/seslendirme_listesi.tsv: %d satır, %d satırın sesi yok (Excel ile açılır).", lines, missing);
                StDone(lines >= 0, m);
                wchar_t folder[1024];
                if (lines >= 0 && MagEditorAssetPath("lang", folder, 1024)) wcscpy_s(sh_folder, 1100, folder), sh_folder_want = true;
            }
            ShHint(voices, "Konuşulan her satır: kaydedilecek dosyanın adı, konuşan, metin. Kayıtları bu adlarla topluca bu ekrana bırak: her biri kendi satırına bağlanır.");
            x += voices.w + ShDp(8);
        }
        ShHint(table_out, "Oyundaki bütün yazıları tek tabloya yazar ve klasörünü açar. Çeviri, dilin kendi dosyasına (lang/en.tsv) yazılır.");
    }
    y += h + ShDp(8);
    if (!stb.lang[0]) {
        ShPvLine((ShRect){r.x, y, r.w, h}, 12, t->dim, "Dil yok: kodu yaz (en, de…) ve + Dil. Oyun metinleri kaynak dilinde kalır, çeviri yanına yazılır.");
        return;
    }
    // Metin tablosu ve ceviriler (proje degisince yeniden).
    static char* table;
    static uint64_t table_revision = UINT64_MAX;
    static char table_lang[16];
    static MagTrTable words;
    static char* data;
    if (table_revision != ed_revision || strcmp(table_lang, stb.lang)) {
        table_revision = ed_revision;
        strcpy_s(table_lang, sizeof(table_lang), stb.lang);
        free(table), table = EdTextTableAll(NULL);
        MagTrFree(&words), free(data), data = NULL;
        char file[64], error[200];
        sprintf_s(file, sizeof(file), "lang/%s.tsv", stb.lang);
        if (MagTrReadFile(file, &data) && !MagTrParse(data, &words, error, sizeof(error))) MagTrFree(&words);
    }
    if (!table) return;
    ShRect list = {r.x, y, r.w, r.y + r.h - y};
    ShFillRound(list, 6, t->panel_alt);
    if (ShHover(list) && shu.in.wheel) stb.table_scroll -= shu.in.wheel * ShDp(60);
    if (stb.table_scroll < 0) stb.table_scroll = 0;
    f32 rh = ShDp(28), cy = list.y + ShDp(4) - stb.table_scroll;
    int row = 0, missing = 0, total = 0;
    for (char* p = table; *p;) {
        char* line = p;
        char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        p += len + (end ? 1 : 0);
        char rowtext[2200];
        if (len >= sizeof(rowtext)) continue;
        memcpy(rowtext, line, len);
        rowtext[len] = 0;
        char* tab = strchr(rowtext, '\t');
        if (!tab) continue;
        *tab = 0;
        const char* id = rowtext;
        const char* source = tab + 1;
        const int have = MagTrFind(&words, id);
        const char* now = have >= 0 ? words.entries[have].text : "";
        ++total;
        if (!now[0]) ++missing;
        if (stb.missing_only && now[0]) continue;
        int me = row++;
        if (cy + rh < list.y || cy > list.y + list.h - rh) {
            cy += rh;
            continue;
        }
        f32 w1 = list.w * 0.22f, w2 = list.w * 0.36f;
        ShPvLine((ShRect){list.x + ShDp(8), cy, w1 - ShDp(8), rh}, 11, t->dim, id);
        ShPvLine((ShRect){list.x + w1, cy, w2 - ShDp(6), rh}, 12, t->text, source);
        static char value[2048];
        strncpy_s(value, sizeof(value), now, _TRUNCATE);
        ShRect field = {list.x + w1 + w2, cy + ShDp(2), list.w - w1 - w2 - ShDp(8), rh - ShDp(4)};
        if (!now[0]) ShFillRound(field, 4, StMix(0xE5C07B, t->panel_alt, 0.8f));
        if (ShFieldText(ShId("stb.tr", me), field, "", value, sizeof(value)) && strcmp(value, now)) {
            StDone(EdSetTranslation(stb.lang, id, value), "Çeviri yazıldı.");
            table_revision = UINT64_MAX;
        }
        cy += rh;
    }
    char summary[96];
    snprintf(summary, sizeof(summary), "%d metin · %d eksik", total, missing);
    const f32 sw = ShTextWidth(SH_FONT_BODY, summary, 12) + ShDp(4); // sagda, dugmelerin ustune binmez
    if (r.x + r.w - sw > x) ShPvLine((ShRect){r.x + r.w - sw, r.y, sw, h}, 12, missing ? 0xE5C07B : t->dim, summary);
    f32 content = (f32)row * rh + ShDp(8);
    if (stb.table_scroll > content - list.h) stb.table_scroll = content > list.h ? content - list.h : 0;
}

// ---- Film seridi ----
// Film seridi rol ekraninda (27.6): canli onizlemenin kaydindan secim anlari. Ana tikla -> onizleme o ana gider (duraklar);
// baska secenegi dene -> yeni dal, eski dalin kalan girdileri arka planda yeniden yurur; iki dali karsilastir; hic
// denenmemis secimler butun dallarin anlarindan; Kaynaga git diyalogda o dugumu acar. Islemler onizleme zamanlayicisinda
// (MagStoryService) surer; sonuc metni StoryText.
static struct {
    int moment, branch_seen;
} stf = {-1, -1};
// Anin diger secenekleri (secilen haric). Donus: sayi.
static int StFilmOptions(const MagStoryMoment* m, const MnChoice** out, int cap) {
    int n = 0;
    for (int i = 0; i < mag_narrative_def.choices_count && n < cap; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        const MnNode* node = &mag_narrative_def.nodes[c->node];
        if (c->alt || strcmp(node->key, m->node) || strcmp(mag_narrative_def.dialogues[node->dialogue].key, m->dialogue) || !strcmp(c->key, m->choice))
            continue;
        out[n++] = c;
    }
    return n;
}
static void StFilmBook(ShRect r) {
    AnRows L = StBookForm(r);
    AnHead(&L, "FİLM ŞERİDİ");
    bool busy = SaveBusy() || StoryBusy();
    if (!sh_pv.running) {
        AnInfo(&L, "Önizleme çalışmıyor: sağdaki önizlemeyi başlat, bir konuşmada seçim yap.");
        StBookFormEnd(&L);
        return;
    }
    AnInfo(&L, busy ? "İşlem sürüyor (arka planda yeniden yürütme)…" : "Bir ana tıkla: önizleme o ana gider. Başka seçeneği dene: yeni dal açılır.");
    // Dallar.
    int current = ReplayCurrent(), count = ReplayCount();
    if (current != stf.branch_seen) stf.moment = -1, stf.branch_seen = current;
    AnHead(&L, "DALLAR");
    for (int i = 0; i < count && i < 32; ++i) {
        int id = ReplayBranchAt(i);
        MagBranchInfo info;
        if (!ReplayInfo(id, &info)) continue;
        char label[160];
        snprintf(label, sizeof(label), "%s%s%s", info.name[0] ? info.name : "ana dal", info.reason[0] ? " — " : "", info.reason);
        if (AnBtn(&L, "stf.branch", i, label, id == current) && id != current && !busy) {
            ReplaySelect(id);
            sh_pv.paused = true;
        }
    }
    // Anlar.
    AnHead(&L, "ANLAR");
    int moments = StoryMoments(0);
    if (moments <= 0) AnInfo(&L, "Bu dalda henüz seçim yok: önizlemede bir konuşmada seçim yap.");
    for (int i = 0; i < moments && i < 64; ++i) {
        MagStoryMoment m;
        if (!StoryMomentAt(i, &m)) continue;
        char label[200];
        snprintf(label, sizeof(label), "Adım %lld · %s → %s", (long long)m.step, m.dialogue, m.text[0] ? m.text : m.choice);
        if (AnBtn(&L, "stf.moment", i, label, i == stf.moment) && !busy) {
            stf.moment = i;
            if (StorySeek(i)) sh_pv.paused = true;
        }
    }
    // Secili an: baska secenek, kaynak.
    MagStoryMoment sel;
    if (stf.moment >= 0 && stf.moment < moments && StoryMomentAt(stf.moment, &sel)) {
        AnHead(&L, "BU ANDA");
        const MnChoice* options[16];
        int n = StFilmOptions(&sel, options, 16);
        if (!n) AnInfo(&L, "Bu düğümde başka seçenek yok.");
        for (int k = 0; k < n; ++k) {
            char label[160];
            snprintf(label, sizeof(label), "Bunu dene: %s", options[k]->text[0] ? options[k]->text : options[k]->key);
            if (AnBtn(&L, "stf.try", k, label, false) && !busy) {
                char name[64];
                snprintf(name, sizeof(name), "Deneme %s %d", options[k]->key, count + 1);
                if (StoryRetake(stf.moment, options[k]->key, name)) sh_pv.paused = false;
            }
        }
        if (AnBtn(&L, "stf.source", 0, "Kaynağa git (diyalogda düğüm)", false)) {
            char ref[80];
            snprintf(ref, sizeof(ref), "@%s", sel.dialogue);
            int asset = EdFindAsset(ref);
            if (asset >= 0 && EdStoryOpen(asset)) {
                st.want_asset = asset;
                st.asset = asset;
                stb.section = ST_SEC_DIALOGUE;
                StClearMarks();
                StSelect(EdDlgNodeAt(&ed_story, sel.node));
                if (st.node >= 0) StCenterOn(st.node);
            }
        }
    }
    // Karsilastir.
    if (count > 1) {
        AnHead(&L, "KARŞILAŞTIR");
        for (int i = 0; i < count && i < 32; ++i) {
            int id = ReplayBranchAt(i);
            MagBranchInfo info;
            if (id == current || !ReplayInfo(id, &info)) continue;
            char label[120];
            snprintf(label, sizeof(label), "Bu dalla: %s", info.name[0] ? info.name : "ana dal");
            if (AnBtn(&L, "stf.compare", i, label, false) && !busy) (void)StoryCompare(current, id);
        }
    }
    // Hic denenmemis secimler: butun dallarin anlarinda gecen dugumlerin secilmemis secenekleri.
    {
        static char taken[2048][96];
        static char nodes[1024][96];
        int tc = 0, nc = 0;
        for (int b = 0; b < count && b < 32; ++b) {
            int id = ReplayBranchAt(b), k = StoryMoments(id);
            for (int i = 0; i < k; ++i) {
                MagStoryMoment m;
                if (!StoryMomentAt(i, &m)) continue;
                if (tc < 2048) snprintf(taken[tc++], 96, "%s/%s/%s", m.dialogue, m.node, m.choice);
                char key[96];
                snprintf(key, sizeof(key), "%s/%s", m.dialogue, m.node);
                bool seen = false;
                for (int q = 0; q < nc && !seen; ++q) seen = !strcmp(nodes[q], key);
                if (!seen && nc < 1024) strcpy_s(nodes[nc++], 96, key);
            }
        }
        (void)StoryMoments(0); // etkin dalin listesi geri (StoryMomentAt onu okur)
        int shown = 0;
        for (int i = 0; i < mag_narrative_def.choices_count; ++i) {
            const MnChoice* c = &mag_narrative_def.choices[i];
            const MnNode* node = &mag_narrative_def.nodes[c->node];
            char key[96], full[96];
            snprintf(key, sizeof(key), "%s/%s", mag_narrative_def.dialogues[node->dialogue].key, node->key);
            snprintf(full, sizeof(full), "%s/%s", key, c->key);
            bool reached = false, done = false;
            for (int q = 0; q < nc && !reached; ++q) reached = !strcmp(nodes[q], key);
            for (int q = 0; q < tc && !done; ++q) done = !strcmp(taken[q], full);
            if (!reached || done || c->alt) continue;
            if (!shown++) AnHead(&L, "HİÇ DENENMEMİŞ SEÇİMLER");
            if (shown <= 12) {
                char label[200];
                snprintf(label, sizeof(label), "%s → %s", key, c->text[0] ? c->text : c->key);
                AnInfo(&L, label);
            }
        }
        if (shown > 12) {
            char more[64];
            snprintf(more, sizeof(more), "… ve %d tane daha", shown - 12);
            AnInfo(&L, more);
        }
    }
    // Son sonuc.
    const char* text = StoryText();
    if (text[0] && !busy) {
        AnHead(&L, "SONUÇ");
        int lines = 0;
        for (const char* p = text; *p && lines < 14; ++lines) {
            const char* e = strchr(p, '\n');
            char line[200];
            int len = e ? (int)(e - p) : (int)strlen(p);
            snprintf(line, sizeof(line), "%.*s", len < 190 ? len : 190, p);
            AnInfo(&L, line);
            p = e ? e + 1 : p + len;
        }
    }
    StBookFormEnd(&L);
}

// Diyalog disi bolumler. Donus: cizildi (diyalog bolumu degil).
static void StBoardBook(ShRect r, int* selected); // story_board.c
static bool StBooks(ShRect r, int* selected) {
    if (stb.section != ST_SEC_DOC) (void)StDocPending(-1);
    switch (stb.section) {
    case ST_SEC_BOARD: StBoardBook(r, selected); break;
    case ST_SEC_QUEST: StQuestBook(r, selected); break;
    case ST_SEC_CHARACTER: StCharacterBook(r, selected); break;
    case ST_SEC_DOC: StDocBook(r, selected); break;
    case ST_SEC_LORE: StLoreBook(r); break;
    case ST_SEC_LANG: StLanguageBook(r); break;
    case ST_SEC_FILM: StFilmBook(r); break;
    default: return false;
    }
    return true;
}
