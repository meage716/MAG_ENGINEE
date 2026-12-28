// Senarist ozellik paneli (Asama 25.6a): secili dugumun, cercevenin ya da (secim yokken) diyalogun her alani. Dugum:
// tur, giris, metin (cok satirli yazi alani), konusan ve duygu, sonraki hedef (Son, dugum, baska diyalog), girince
// etkileri; secenekler: metin, hedef, bir kez / tutmazsa gizle / biri yeter, kosullar (tur, ad, karsilastirma, deger),
// etkiler, sira (kosul dalinda ilk uyan kazanir). Olay etkisinde Koda git (tanim yoksa eklenir). Model: editor_story.c.
static const char* st_effect_names[9] = {"Bayrak yap",   "Değer ata",     "Değer ekle",      "Eşya ver",  "Eşya al",
                                         "Görev başlat", "Görev ilerlet", "Görev başarısız", "Olay çağır"};
static const char* st_rule_kinds[ED_DLG_KINDS] = {"Bayrak", "Değer", "Eşya", "Görev durumu", "Görev adımı", "Oynanış"};
static int StRuleNames(int kind) { // kosul turunun ad listesi (gorev durumu ve adimi ayni gorevler)
    return kind == 3 || kind == 4 ? 3 : kind < 0 ? 0 : kind;
}
static const char* st_rule_ops[6] = {"=", "≠", "≥", "≤", ">", "<"};
static const char* st_quest_status[4] = {"başlamadı", "sürüyor", "bitti", "başarısız"};
static bool StNewSpeakerDone(const char* id, const char* text); // story_books.c

static ShRect StCell(ShRect r, f32 from, f32 to) {
    return (ShRect){r.x + r.w * from, r.y, r.w * (to - from) - (to < 1 ? ShDp(3) : 0), r.h};
}
// Ad listesi (tur: 0 bayrak, 1 deger, 2 esya, 3 gorev): yazilan adlar ve gorunen etiketler.
static int StNames(int kind, const char** items, char names[][64], char labels[][128], int cap) {
    int n = EdDlgChoices(kind, names, labels, cap);
    for (int i = 0; i < n; ++i) items[i] = labels[i];
    return n;
}
static const char* StNameShown(int kind, const char* name) {
    static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
    const char* items[ED_NAME_LIST];
    int n = StNames(kind, items, names, labels, ED_NAME_LIST);
    for (int k = 0; k < n; ++k)
        if (!strcmp(names[k], name)) return labels[k];
    return name;
}
// Listede olmayan ad ekrandan kurulur: "+ Yeni ..." adini sorar, sonra satira yazilir. Kod ya da project.mag acmak gerekmez.
enum { ST_NEW_NONE, ST_NEW_EFFECT, ST_NEW_RULE, ST_NEW_ADD_EFFECT, ST_NEW_ADD_RULE };
static struct {
    int what, kind, base; // kind: 0 bayrak, 1 deger, 2 esya, 3 gorev; base: kosul satiri (StRuleRow)
    bool node, ready;
    int index, e; // etki: dugum/secenek sirasi ve etkinin sirasi
    char word[12], name[64]; // etki islemi ya da kosul turu; kurulan ad
} st_new;
static const char* const st_new_labels[4] = {"+ Yeni bayrak…", "+ Yeni değer…", "+ Yeni eşya…", "+ Yeni görev…"};
static int StNamesNew(int kind, const char** items, char names[][64], char labels[][128], int cap) { // sonuna "+ Yeni ..." eklenir
    const int n = StNames(kind, items, names, labels, cap - 1);
    if (kind >= 0 && kind <= 3) items[n] = st_new_labels[kind];
    return kind >= 0 && kind <= 3 ? n + 1 : n;
}
static bool StNewDone(const char* id, const char* text) {
    char name[64];
    strcpy_s(name, sizeof(name), id);
    if (st_new.kind <= 1) {
        if (!EdAddGameName(id, st_new.kind == 0)) return false;
    } else if (st_new.kind == 2) {
        EdNewTitle(text);
        const int a = EdCreateNamed(MAG_CONTENT_ITEM, id);
        ed_new_title[0] = 0;
        if (a < 0) return false;
        strcpy_s(name, sizeof(name), ed.project.entries[a].id);
    } else {
        const int a = EdNewQuest(id, text, 1);
        static EdQuestRow rows[MN_QUESTS];
        const int n = a >= 0 ? EdQuestRows(rows, MN_QUESTS) : 0;
        int slot = -1;
        for (int i = 0; i < n; ++i)
            if (rows[i].asset == a) slot = rows[i].slot;
        if (slot < 0) return false;
        snprintf(name, sizeof(name), "%d", slot);
    }
    const int what = st_new.what;
    st_new.what = ST_NEW_NONE;
    if (what == ST_NEW_EFFECT) return EdStorySetEffect(st_new.node, st_new.index, st_new.e, st_new.word[0] ? st_new.word : NULL, name, NULL);
    if (what == ST_NEW_ADD_EFFECT) return EdStoryAddEffect(st_new.node, st_new.index, "flag");
    if (what == ST_NEW_ADD_RULE) return EdStoryAddRule(st_new.index);
    if (what == ST_NEW_RULE) { // satir bir sonraki karede kendi sahibine yazar (secenek, baska ad, portre katmani)
        strcpy_s(st_new.name, sizeof(st_new.name), name);
        st_new.what = what, st_new.ready = true;
    }
    return true;
}
static void StAskNew(int what, int kind, const char* word) { // node, index, e, base onceden yazilir
    static const char* const title[4] = {"Yeni bayrak", "Yeni değer", "Yeni eşya", "Yeni görev"};
    static const char* const body[4] = {"Olup biten bir şey: açık ya da kapalı. Örnek: kapıyı gördü.", "Artıp azalan bir sayı. Örnek: güven.",
                                        "Çantaya giren eşya. Resmi ve açıklaması Veritabanı'ndan yazılır.",
                                        "Oyuncunun gördüğü başlık. Adımları ve hedefleri Görevler bölümünden yazılır."};
    if (kind < 0 || kind > 3) return;
    st_new.what = what, st_new.kind = kind, st_new.ready = false;
    strcpy_s(st_new.word, sizeof(st_new.word), word ? word : "");
    ShAskWord(title[kind], body[kind], "", StNewDone);
}
// Hedef listesi: Son, bu diyalogun dugumleri, diger diyaloglar.
static int StTargets(const char** items, char keys[][48], char labels[][64], int cap) {
    int n = 0;
    strcpy_s(keys[n], 48, "end"), strcpy_s(labels[n], 64, "Son (diyalog biter)"), items[n] = labels[n], ++n;
    static const char* const fresh[2][2] = {{"+say", "+ Yeni konuşma kartı"}, {"+choice", "+ Yeni seçim kartı"}}; // StLink kurar
    for (int k = 0; k < 2; ++k, ++n) strcpy_s(keys[n], 48, fresh[k][0]), strcpy_s(labels[n], 64, fresh[k][1]), items[n] = labels[n];
    for (int i = 0; i < ed_story.nodes && n < cap; ++i, ++n) {
        strcpy_s(keys[n], 48, ed_story.node[i].key);
        EdStoryTargetLabel(ed_story.node[i].key, labels[n], 64);
        items[n] = labels[n];
    }
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_DIALOGUE && a != ed_story_asset) {
            snprintf(keys[n], 48, "@%s", ed.project.entries[a].id);
            snprintf(labels[n], 64, "→ %s", ed.project.entries[a].id);
            items[n] = labels[n];
            ++n;
        }
    return n;
}
static bool StTargetPick(AnRows* L, const char* key, int index, const char* label, const char* current, char* out) {
    static char keys[160][48], labels[160][64];
    const char* items[160];
    int n = StTargets(items, keys, labels, 160), picked = -1;
    char shown[64];
    EdStoryTargetLabel(current, shown, sizeof(shown));
    if (!strcmp(current, "end")) strcpy_s(shown, sizeof(shown), "Son (diyalog biter)");
    if (!AnPick(L, key, index, label, shown, items, n, &picked) || picked < 0 || picked >= n) return false;
    strcpy_s(out, 48, keys[picked]);
    return true;
}
// Karti ya da secenegi hedefe baglar; "+say" / "+choice" hedefin kendisini de sagina kurar, secer ve yazisini acar.
static void StLink(int node, int choice, const char* target) {
    if (target[0] != '+') {
        StDone(EdStoryLink(node, choice, target), "Bağlandı.");
        return;
    }
    char from[48], key[48];
    strcpy_s(from, sizeof(from), ed_story.node[node].key);
    const int x = ed_story.node[node].x + ST_NODE_W + 80;
    int y = ed_story.node[node].y;
    for (bool moved = true; moved;) { // dolu yere degil: altindaki bos yere
        moved = false;
        for (int i = 0; i < ed_story.nodes && !moved; ++i) {
            const EdDlgNode* k = &ed_story.node[i];
            if (abs(k->x - x) >= ST_NODE_W + 20 || y + 150 <= k->y || y >= k->y + EdStoryNodeHeight(i) + 20) continue;
            y = k->y + EdStoryNodeHeight(i) + 24, moved = true;
        }
    }
    const int made = EdStoryAddNode(!strcmp(target, "+say") ? ED_NODE_SAY : ED_NODE_CHOICE, x, y);
    if (made < 0) {
        StSetStatus(ed.error);
        return;
    }
    strcpy_s(key, sizeof(key), ed_story.node[made].key);
    const bool ok = EdStoryLink(EdDlgNodeAt(&ed_story, from), choice, key);
    StClearMarks();
    StSelect(EdDlgNodeAt(&ed_story, key));
    StEnsureVisible(st.node);
    st.focus_text = true, st.focus_choice = -1;
    StDone(ok, "Kart eklendi ve bağlandı: sözünü yaz.");
}
// Etkiler (dugumun ya da secenegin). Bir degisiklikten sonra donulur (model yeniden okundu).
static void StEffects(AnRows* L, bool node, int index) {
    int* count;
    EdDlgEffect* list = EdStoryEffects(node, index, &count);
    if (!list) return;
    for (int e = 0; e < *count; ++e) {
        const EdDlgEffect* x = &list[e];
        int op = EdDlgIndex(x->op, ed_dlg_effects, 9), base = (node ? 0 : 50000) + index * 8 + e, picked = -1;
        ShRect r = AnNext(L);
        if (AnShown(L, r)) {
            if (ShFieldChoice(ShId("st.eop", base), StCell(r, 0, 0.42f), NULL, op >= 0 ? st_effect_names[op] : x->op,
                              st_effect_names, 9, &picked)) {
                const int need = picked == 0 ? 0 : picked <= 2 ? 1 : picked <= 4 ? 2 : picked < 8 ? 3 : -1;
                char first[64];
                if (need >= 0 && !EdStoryFirstName(need, first, sizeof(first))) {
                    st_new.node = node, st_new.index = index, st_new.e = e;
                    StAskNew(ST_NEW_EFFECT, need, ed_dlg_effects[picked]);
                    return;
                }
                StDone(EdStorySetEffect(node, index, e, ed_dlg_effects[picked], NULL, NULL), "Etki yazıldı.");
                return;
            }
            ShRect cell = StCell(r, 0.42f, 0.88f);
            if (op == 8) { // olay adi ve Koda git
                char name[64];
                strcpy_s(name, sizeof(name), x->target);
                if (ShFieldText(ShId("st.etg", base), (ShRect){cell.x, cell.y, cell.w - ShDp(26), cell.h}, NULL, name,
                                sizeof(name))) {
                    StDone(EdStorySetEffect(node, index, e, NULL, name, NULL), "Olay adı yazıldı (kodda yoksa eklendi).");
                    return;
                }
                ShRect go = {cell.x + cell.w - ShDp(24), cell.y + ShDp(2), ShDp(24), cell.h - ShDp(4)};
                ShFieldSeen(ShId("st.ego", base), go);
                if (LoSmallButton(ShId("st.ego", base), go, "→")) StDone(EdGoToEvent(x->target), "Kod açıldı.");
            } else {
                static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
                const char* items[ED_NAME_LIST];
                int kind = op == 0 ? 0 : op <= 2 ? 1 : op <= 4 ? 2 : 3, n = StNamesNew(kind, items, names, labels, ED_NAME_LIST);
                if (ShFieldChoice(ShId("st.etg", base), cell, NULL, StNameShown(kind, x->target), items, n, &picked) &&
                    picked < n) {
                    if (picked == n - 1) {
                        st_new.node = node, st_new.index = index, st_new.e = e;
                        StAskNew(ST_NEW_EFFECT, kind, NULL);
                        return;
                    }
                    StDone(EdStorySetEffect(node, index, e, NULL, names[picked], NULL), "Etki yazıldı.");
                    return;
                }
            }
            ShRect del = StCell(r, 0.88f, 1);
            ShFieldSeen(ShId("st.edel", base), del);
            if (LoSmallButton(ShId("st.edel", base), del, "×")) {
                StDone(EdStoryDeleteEffect(node, index, e), "Etki silindi.");
                return;
            }
        }
        if (op >= 0 && op <= 4) { // miktar
            int v = atoi(x->amount);
            if (AnNum(L, "st.eam", base,
                      op == 0   ? "Değer (0/1)"
                      : op == 2 ? "Ekle (- azaltır)"
                                : "Miktar",
                      &v,
                      op == 0   ? 0
                      : op >= 3 ? 1
                                : -9999,
                      op == 0   ? 1
                      : op >= 3 ? 999
                                : 9999,
                      1)) {
                char amount[24];
                snprintf(amount, sizeof(amount), "%d", v);
                StDone(EdStorySetEffect(node, index, e, NULL, NULL, amount), "Etki yazıldı.");
                return;
            }
        }
    }
    if (AnBtn(L, "st.eadd", (node ? 0 : 50000) + index, "+ Etki", false)) {
        char first[64];
        if (EdStoryFirstName(1, first, sizeof(first)) || EdStoryFirstName(0, first, sizeof(first)))
            StDone(EdStoryAddEffect(node, index, EdStoryFirstName(1, first, sizeof(first)) ? NULL : "flag"), "Etki eklendi.");
        else {
            st_new.node = node, st_new.index = index;
            StAskNew(ST_NEW_ADD_EFFECT, 0, NULL);
        }
    }
}
// Kosul satiri (secenek, akilli cevap, karakterin baska adi): tur ve ad, altinda karsilastirma ve deger. Donus: 0 yok,
// 1 degisti (out yeni kosul), 2 silinsin.
static int StRuleRow(AnRows* L, int base, const EdDlgRule* x, EdDlgRule* out) {
    int kind = EdDlgIndex(x->kind, ed_dlg_kinds, ED_DLG_KINDS), op = EdDlgIndex(x->op, ed_dlg_ops, 6), picked = -1;
    static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
    const char* items[ED_NAME_LIST];
    *out = *x;
    ShRect r = AnNext(L);
    if (st_new.what == ST_NEW_RULE && st_new.ready && st_new.base == base) { // sorulan ad kuruldu
        st_new.what = ST_NEW_NONE, st_new.ready = false;
        if (st_new.word[0]) {
            strcpy_s(out->kind, sizeof(out->kind), st_new.word);
            strcpy_s(out->op, sizeof(out->op), st_new.kind == 0 || st_new.kind == 3 ? "eq" : "ge");
            strcpy_s(out->value, sizeof(out->value), "1");
        }
        strcpy_s(out->id, sizeof(out->id), st_new.name);
        return 1;
    }
    if (AnShown(L, r)) {
        if (ShFieldChoice(ShId("st.rkind", base), StCell(r, 0, 0.42f), NULL, kind >= 0 ? st_rule_kinds[kind] : x->kind, st_rule_kinds,
                          ED_DLG_KINDS, &picked)) {
            if (!StNames(StRuleNames(picked), items, names, labels, ED_NAME_LIST)) {
                st_new.base = base;
                StAskNew(ST_NEW_RULE, StRuleNames(picked), ed_dlg_kinds[picked]);
                return 0;
            }
            strcpy_s(out->kind, sizeof(out->kind), ed_dlg_kinds[picked]);
            strcpy_s(out->id, sizeof(out->id), names[0]);
            strcpy_s(out->op, sizeof(out->op), picked == 0 || picked == 3 ? "eq" : "ge");
            strcpy_s(out->value, sizeof(out->value), "1");
            return 1;
        }
        int name_kind = StRuleNames(kind), n = StNamesNew(name_kind, items, names, labels, ED_NAME_LIST);
        if (ShFieldChoice(ShId("st.rid", base), StCell(r, 0.42f, 1), NULL, StNameShown(name_kind, x->id), items, n, &picked) &&
            picked < n) {
            if (name_kind <= 3 && picked == n - 1) {
                st_new.base = base;
                StAskNew(ST_NEW_RULE, name_kind, NULL);
                return 0;
            }
            strcpy_s(out->id, sizeof(out->id), names[picked]);
            return 1;
        }
    }
    r = AnNext(L);
    if (!AnShown(L, r)) return 0;
    if (ShFieldChoice(ShId("st.rop", base), StCell(r, 0, 0.26f), NULL, op >= 0 ? st_rule_ops[op] : x->op, st_rule_ops, 6, &picked)) {
        strcpy_s(out->op, sizeof(out->op), ed_dlg_ops[picked]);
        return 1;
    }
    ShRect cell = StCell(r, 0.26f, 0.88f);
    int v = atoi(x->value);
    if (kind == 3) { // gorev durumu: adiyla
        if (ShFieldChoice(ShId("st.rstat", base), cell, NULL, v >= 0 && v <= 3 ? st_quest_status[v] : x->value, st_quest_status, 4,
                          &picked)) {
            snprintf(out->value, sizeof(out->value), "%d", picked);
            return 1;
        }
    } else if (ShFieldNumber(ShId("st.rval", base * 4), cell, NULL, &v, kind == 0 || kind == 5 ? 0 : -9999, kind == 0 ? 1 : 9999, 1)) {
        snprintf(out->value, sizeof(out->value), "%d", v);
        return 1;
    }
    ShRect del = StCell(r, 0.88f, 1);
    ShFieldSeen(ShId("st.rdel", base), del);
    return LoSmallButton(ShId("st.rdel", base), del, "×") ? 2 : 0;
}
// Kosullar (secenegin ya da akilli cevabin).
static void StRules(AnRows* L, int j) {
    for (int k = 0; k < ed_story.choice[j].rules; ++k) {
        EdDlgRule now;
        int result = StRuleRow(L, j * 8 + k, &ed_story.choice[j].rule[k], &now);
        if (!result) continue;
        StDone(result == 2 ? EdStoryDeleteRule(j, k) : EdStorySetRule(j, k, now.kind, now.id, now.op, now.value),
               result == 2 ? "Koşul silindi." : "Koşul yazıldı.");
        return;
    }
    if (!AnBtn(L, "st.radd", j, "+ Koşul", false)) return;
    char first[64];
    if (EdStoryFirstName(1, first, sizeof(first)) || EdStoryFirstName(0, first, sizeof(first)) || EdStoryFirstName(2, first, sizeof(first)))
        StDone(EdStoryAddRule(j), "Koşul eklendi.");
    else {
        st_new.index = j;
        StAskNew(ST_NEW_ADD_RULE, 0, NULL);
    }
}
// Yazi alani satiri: yuksekligi metne gore (min..max satir). kind: 0 dugum metni, 1 secenek metni.
static void StTextRow(AnRows* L, uint64_t id, int kind, int index, char* value, size_t cap, int min_lines, int max_lines,
                      const char* placeholder) {
    const char* now = sha.id == id ? sha.text : value;
    f32 keep = L->h;
    L->h = ShAreaHeight(13, L->area.w, now, min_lines, max_lines);
    ShRect r = AnNext(L);
    L->h = keep;
    if (!AnShown(L, r)) return;
    ShFieldSeen(id, r);
    bool want = st.focus_text && ((kind == 0 && st.focus_choice < 0) || (kind == 1 && st.focus_choice == index));
    if (want) shu.focus = id;
    ShAreaLeave(id, r);
    int result = ShTextArea(id, r, value, cap, 13, 0, placeholder);
    if (sha.id == id) st.area_id = id, st.area_kind = kind, st.area_index = index;
    if (want && sha.id == id) { // yeni dugumde yazmaya hazir: metnin hepsi secili
        sha.anchor = 0;
        sha.caret = (int)strlen(sha.text);
        st.focus_text = false;
    }
    if (result != SH_AREA_COMMIT) return;
    if (kind == 0 && strcmp(value, ed_story.node[index].text))
        StDone(EdStorySetText(index, value), "Metin yazıldı.");
    else if (kind == 1 && strcmp(value, ed_story.choice[index].text))
        StDone(EdStorySetChoiceText(index, value), "Seçenek yazıldı.");
}
// Satirin sesi (Eksikler 18): secici ve dinle; ayrintilarda her dilin kendi seslendirmesi. reply -1: satirin kendisi.
static bool StVoiceRow(AnRows* L, int i, int reply) {
    static const char* items[SH_POPUP_ITEMS];
    static char ids[SH_POPUP_ITEMS][72];
    static char codes[8][16], voices[8][96], of[160];
    static uint64_t revision = UINT64_MAX;
    static int langs;
    int n = 0, picked = -1;
    items[n] = "(yok)", ids[n++][0] = 0;
    for (int a = 0; a < ed.project.count && n < SH_POPUP_ITEMS; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_SOUND) {
            snprintf(ids[n], 72, "@%s", ed.project.entries[a].id);
            items[n] = ids[n], ++n;
        }
    char id[160] = "";
    (void)EdVoiceId(i, reply, id, sizeof(id));
    if (st.more && (revision != ed_revision || strcmp(of, id))) { // dil dosyalari yalniz degisince okunur
        revision = ed_revision;
        strcpy_s(of, sizeof(of), id);
        langs = EdLanguages(codes, 8);
        for (int l = 0; l < langs; ++l)
            if (!EdTranslation(codes[l], id, voices[l], sizeof(voices[l]))) voices[l][0] = 0;
    }
    const int base = reply >= 0 ? (reply + 1) * 16 : 0;
    for (int l = -1; l < (st.more ? langs : 0); ++l) {
        const char* now = l >= 0 ? voices[l] : reply >= 0 ? ed_story.choice[reply].voice : ed_story.node[i].voice;
        char label[48], file[128], hint[320];
        snprintf(label, sizeof(label), l < 0 ? "Ses" : "Ses (%s)", l < 0 ? "" : codes[l]);
        ShRect r = AnNext(L);
        if (!AnShown(L, r)) continue;
        ShRect play = StCell(r, 0.88f, 1);
        ShFieldSeen(ShId("st.voiceplay", base + l + 1), play);
        const bool hit = ShFieldChoice(ShId("st.voice", base + l + 1), now[0] ? StCell(r, 0, 0.88f) : r, label, now[0] ? now : items[0], items, n, &picked);
        if (now[0] && LoSmallButton(ShId("st.voiceplay", base + l + 1), play, "▶")) strcpy_s(st.want_play, sizeof(st.want_play), now);
        EdVoiceFile(ed.project.entries[ed_story_asset].id, reply >= 0 ? ed_story.choice[reply].key : ed_story.node[i].key, file, sizeof(file));
        snprintf(hint, sizeof(hint), "Satır söylenirken çalar. Kaydettiğin dosyayı bu ekrana bırak: adı %.90s%s%s.ogg ise kendisi bağlanır, başka adla bırakırsan seçili karta bağlanır.",
                 file, l < 0 ? "" : "_", l < 0 ? "" : codes[l]);
        AnHint(L, hint);
        if (!hit || picked < 0 || picked >= n) continue;
        const bool ok = l < 0 ? EdStorySetVoice(i, reply, ids[picked]) : EdSetTranslation(codes[l], id, ids[picked]);
        StDone(ok, picked ? "Ses yazıldı: satır söylenirken çalar." : "Ses kaldırıldı.");
        return true;
    }
    return false;
}
// Sureli secim (Eksikler 18): oyuncu bu sure icinde secmezse kendiliginden secilir.
static bool StTimeRows(AnRows* L, int i) {
    const EdDlgNode* k = &ed_story.node[i];
    char value[24] = "";
    if (k->tenths) EdSecondsWrite(k->tenths, value, sizeof(value));
    if (AnTxt(L, "st.time", 0, "Seçmek için süre (sn)", value, 8)) {
        int tenths = 0;
        if (!EdSecondsRead(value, &tenths)) StSetStatus("Süre 1 ile 600 saniye arasında olmalı (4 ya da 4,5). Süresiz: boş bırak.");
        else StDone(EdStorySetTime(i, tenths, k->late), tenths ? "Süreli seçim: konuşma kutusunun üstünde süre çubuğu iner." : "Seçim süresiz.");
        return true;
    }
    AnHint(L, "Boş: süre yok. Süre dolunca aşağıdaki seçenek seçilir. Oyuncu ayarlardan süreyi iki katına çıkarabilir ya da kapatabilir.");
    if (!k->tenths) return false;
    static const char* items[ED_DLG_CHOICES + 1];
    static char keys[ED_DLG_CHOICES + 1][48];
    int n = 0, picked = -1, now = 0;
    items[n] = "O an üstünde durulan", keys[n++][0] = 0;
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].node, k->key)) {
            if (!strcmp(ed_story.choice[j].key, k->late)) now = n;
            strcpy_s(keys[n], sizeof(keys[n]), ed_story.choice[j].key);
            items[n++] = ed_story.choice[j].text;
        }
    if (!AnPick(L, "st.late", 0, "Süre dolunca", items[now], items, n, &picked) || picked < 0 || picked >= n) return false;
    StDone(EdStorySetTime(i, k->tenths, keys[picked]), "Süre dolunca bu seçenek seçilir.");
    return true;
}
// Akilli cevaplar (Eksikler 7): ayni satir, kosula gore baska soz. En ozel kosul kazanir; bir kez olanlar tukenince
// siradakine, hicbiri tutmazsa satirin kendi metnine gecilir.
static bool StAltPanel(AnRows* L, int i) { // donus: model degisti (dugum yeniden okunmali)
    const EdDlgNode* k = &ed_story.node[i];
    int count = EdStoryAltCount(&ed_story, i), number = 0;
    char head[64];
    snprintf(head, sizeof(head), "AKILLI CEVAPLAR (%d)", count);
    AnHead(L, head);
    if (count) AnInfo(L, "Koşulu tutan en özel söz söylenir; yoksa üstteki metin.");
    for (int j = 0; j < ed_story.choices; ++j) {
        if (strcmp(ed_story.choice[j].alt, k->key)) continue;
        const EdDlgChoice* c = &ed_story.choice[j];
        ++number;
        ShRect r = AnNext(L);
        if (AnShown(L, r)) {
            char rules[200] = "";
            EdStoryRulesLabel(c, rules, sizeof(rules));
            snprintf(head, sizeof(head), "CEVAP %d", number);
            ShFieldHeader(r, head);
            f32 b = ShDp(22);
            const char* marks[3] = {"↑", "↓", "×"};
            for (int s = 0; s < 3; ++s) {
                ShRect sr = {r.x + r.w - (f32)(3 - s) * (b + ShDp(3)), r.y + (r.h - b) * 0.5f, b, b};
                ShFieldSeen(ShId("st.cop", j * 3 + s), sr);
                if (!LoSmallButton(ShId("st.cop", j * 3 + s), sr, marks[s])) continue;
                StDone(s < 2 ? EdStoryMoveChoice(j, s ? 1 : -1) : EdStoryDeleteChoice(j), s < 2 ? "Sıra değişti." : "Cevap silindi.");
                return true;
            }
        }
        static char text[2049];
        strcpy_s(text, sizeof(text), c->text);
        StTextRow(L, ShId("st.ctext", j), 1, j, text, sizeof(text), 2, 6, "Bu durumda ne der?");
        if (j >= ed_story.choices) return true;
        c = &ed_story.choice[j];
        bool once = c->once, any = c->any;
        if (AnTog(L, "st.conce", j, "Yalnız bir kez söyler", &once) || (c->rules > 1 && AnTog(L, "st.cany", j, "Biri yeter", &any))) {
            StDone(EdStorySetChoiceFlags(j, once, false, any), "Cevap yazıldı.");
            return true;
        }
        if ((st.more || c->voice[0]) && StVoiceRow(L, i, j)) return true;
        int before = ed_story.choices, rules = c->rules;
        StRules(L, j);
        if (ed_story.choices != before || ed_story.choice[j].rules != rules) return true;
    }
    if (AnBtn(L, "st.altadd", i, "+ Akıllı cevap (duruma göre başka söz)", false)) {
        int made = EdStoryAddAlt(i, NULL);
        StDone(made >= 0, "Cevap eklendi: sözünü yaz, koşulunu seç.");
        if (made >= 0) st.focus_text = true, st.focus_choice = made;
        return true;
    }
    return false;
}
// Bu satirda yakindan bakilan resim (mektup, fotograf): konusma surerken ekranda durur.
static bool StPictureRow(AnRows* L, int i) {
    static const char* images[SH_POPUP_ITEMS];
    static char ids[SH_POPUP_ITEMS][72];
    int n = 0, picked = -1;
    images[n] = "(yok)", ids[n++][0] = 0;
    for (int a = 0; a < ed.project.count && n < SH_POPUP_ITEMS; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_IMAGE) {
            snprintf(ids[n], 72, "@%s", ed.project.entries[a].id);
            images[n] = ids[n], ++n;
        }
    const char* now = ed_story.node[i].picture;
    ShRect r = AnNext(L);
    if (!AnShown(L, r)) return false;
    if (!ShFieldImage(ShId("st.picture", 0), r, "Yakından bak (resim)", now[0] ? now : "(yok)", images, n, &picked) || picked < 0 || picked >= n)
        return false;
    StDone(EdStorySetPicture(i, ids[picked]), picked ? "Resim yazıldı: satır söylenirken ekranda durur." : "Resim kaldırıldı.");
    return true;
}
// Bu diyalogdan aktarilan sinematik (adi <diyalog>_sahne...; ya da son aktarilan): kendi rolunde acar.
static void StCinemaLink(AnRows* L) {
    static int found = -1, seen_asset = -1;
    static uint64_t seen = UINT64_MAX;
    if (seen != ed_revision || seen_asset != ed_story_asset) {
        seen = ed_revision, seen_asset = ed_story_asset, found = -1;
        if (ed_story_asset < 0) return;
        char start[72];
        snprintf(start, sizeof(start), "cinema.%.32s_sahne", EdAssetName(ed_story_asset));
        for (int a = 0; a < ed.project.count && found < 0; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_CINEMA && !strncmp(ed.project.entries[a].id, start, strlen(start))) found = a;
    }
    const int go = st.cinema_for == ed_story_asset && st.cinema >= 0 && st.cinema < ed.project.count && ed.project.entries[st.cinema].type == MAG_CONTENT_CINEMA ? st.cinema : found;
    if (go < 0 || go >= ed.project.count) return;
    char label[128];
    snprintf(label, sizeof(label), "→ Sinematikte aç: %s", EdAssetName(go));
    if (AnBtn(L, "st.cinopen", 0, label, false)) st.go = go + 1;
}
static void StNodePanel(AnRows* L, int i) {
    const EdDlgNode* k = &ed_story.node[i];
    int type = EdNodeType(&ed_story, i), picked = -1;
    bool talk = type == ED_NODE_SAY || type == ED_NODE_CHOICE, branch = !k->text[0];
    char title[96];
    snprintf(title, sizeof(title), "%s · %s", ed_node_names[type], k->key);
    AnHead(L, title);
    if (AnBtn(L, "st.play", 0, "▶ Buradan oynat (önizlemede)", false)) { // canli onizleme bu dugumden
        strcpy_s(sh_pv.talk_from, sizeof(sh_pv.talk_from), k->key);
        sh_pv.scene_play = 0;
        StDone(ShPvRestart(), "Önizleme bu satırdan oynuyor.");
    }
    StCinemaLink(L);
    { // 25.6b: yazarin durumu ve notu (oyunu etkilemez)
        static const char* states[4] = {"(yok)", "taslak", "gözden geçir", "tamam"};
        int s = k->status >= 0 && k->status < 4 ? k->status : 0;
        if (AnPick(L, "st.status", 0, "Durum", states[s], states, 4, &picked) && picked >= 0 && picked < 4 && picked != s) {
            StDone(EdStorySetStatus(i, picked), "Durum yazıldı.");
            return;
        }
        static char note[160];
        strcpy_s(note, sizeof(note), k->note);
        if (AnTxt(L, "st.note", 0, "Not", note, sizeof(note)) && strcmp(note, k->note)) {
            StDone(EdStorySetNote(i, note), "Not yazıldı.");
            return;
        }
        picked = -1;
    }
    if (AnBtn(L, "st.more", 0, st.more ? "Ayrıntıları gizle ▾" : "Ayrıntılar ▸ (tür, ses, süre, girince, işlemler)", st.more))
        st.more = !st.more;
    if (st.more) {
        if (AnPick(L, "st.type", 0, "Tür", ed_node_names[type], ed_node_names, ED_NODE_TYPES, &picked) && picked != type) {
            StDone(EdStorySetType(i, picked), "Tür değişti (Ctrl+Z geri alır).");
            return;
        }
        if (strcmp(ed_story.entry, k->key)) {
            if (AnBtn(L, "st.entry", 0, "Giriş yap (diyalog buradan başlar)", false))
                StDone(EdStorySetEntry(i), "Giriş düğümü bu.");
        } else
            AnInfo(L, "★ Diyalog bu düğümden başlar.");
    }
    if (talk) {
        AnHead(L, "METİN");
        static char text[2049];
        strcpy_s(text, sizeof(text), k->text);
        StTextRow(L, ShId("st.text", i), 0, i, text, sizeof(text), 3, 10, "Satırı yaz… (Enter yazar)");
        if (i >= ed_story.nodes) return;
        k = &ed_story.node[i];
        // Konusan: diyalogun konusani ya da bu satirin kendi konusani.
        const char* items[MN_CHARACTERS + 8];
        static char refs[MN_CHARACTERS + 8][72], labels[MN_CHARACTERS + 8][64];
        int n = 0;
        snprintf(labels[n], 64, "Diyaloğun (%s)", StPersonName(ed_story.speaker)), strcpy_s(refs[n], 72, ""),
            items[n] = labels[n], ++n;
        for (int a = 0; a < ed.project.count && n < MN_CHARACTERS + 8; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
                snprintf(refs[n], 72, "@%s", ed.project.entries[a].id);
                strncpy_s(labels[n], 64, StPersonName(refs[n]), _TRUNCATE);
                items[n] = labels[n];
                ++n;
            }
        const char* shown = k->who[0] ? StPersonName(k->who) : labels[0];
        if (AnPick(L, "st.who", 0, "Konuşan", shown, items, n, &picked) && picked < n) {
            StDone(EdStorySetWho(i, refs[picked]), "Konuşan yazıldı.");
            return;
        }
        const MnCharacter* who = StPerson(StSpeakerRef(i));
        const char* moods[MN_PORTRAITS + 1];
        int m = 0;
        moods[m++] = "(yok)";
        for (int p = 0; who && p < who->portraits; ++p) moods[m++] = who->portrait[p].mood;
        char mood[32];
        EdStoryMood(k->text, mood, sizeof(mood));
        if (m > 1) {
            if (AnPick(L, "st.mood", 0, "Duygu (portre)", mood[0] ? mood : "(yok)", moods, m, &picked) && picked < m) {
                StDone(EdStorySetMood(i, picked ? moods[picked] : ""), "Duygu yazıldı.");
                return;
            }
        } else
            AnInfo(L, "Duygu için karaktere portre ekle.");
        if (StAltPanel(L, i)) return;
        if ((st.more || k->picture[0]) && StPictureRow(L, i)) return;
        if ((st.more || k->voice[0]) && StVoiceRow(L, i, -1)) return;
    }
    if (type != ED_NODE_CHOICE) {
        char target[48];
        if (StTargetPick(L, "st.next", 0,
                         branch && EdStoryChoiceCount(&ed_story, i) ? "Değilse"
                         : type == ED_NODE_JUMP                     ? "Atlanacak"
                                                                    : "Sonra",
                         k->next, target)) {
            StLink(i, -1, target);
            return;
        }
    }
    if (!talk || st.more || k->effects) { // konusmada etki yoksa ayrintilarda
        AnHead(L, talk ? "GİRİNCE (İSTEĞE BAĞLI)" : "GİRİNCE");
        StEffects(L, true, i);
        if (i >= ed_story.nodes) return;
    }
    k = &ed_story.node[i];
    if (type == ED_NODE_CHOICE || type == ED_NODE_BRANCH) {
        int number = 0;
        if (branch) {
            bool best = k->best;
            if (AnTog(L, "st.best", i, "En özel dal kazansın", &best)) {
                StDone(EdStorySetBest(i, best), best ? "Koşulu en çok olan dal kazanır." : "Dallar sırayla denenir: ilk uyan kazanır.");
                return;
            }
            AnHint(L, "Kapalı: sırayla ilk uyan dal. Açık: koşulu en çok ve en belirli olan dal kazanır.");
        }
        for (int j = 0; j < ed_story.choices; ++j) {
            if (strcmp(ed_story.choice[j].node, k->key)) continue;
            const EdDlgChoice* c = &ed_story.choice[j];
            ++number;
            char head[64];
            snprintf(head, sizeof(head), !branch ? "SEÇENEK %d" : k->best ? "DAL %d (en özel kazanır)" : "DAL %d (ilk uyan kazanır)", number);
            ShRect r = AnNext(L);
            if (AnShown(L, r)) {
                ShFieldHeader(r, head);
                f32 b = ShDp(22);
                const char* marks[3] = {"↑", "↓", "×"};
                for (int s = 0; s < 3; ++s) {
                    ShRect sr = {r.x + r.w - (f32)(3 - s) * (b + ShDp(3)), r.y + (r.h - b) * 0.5f, b, b};
                    ShFieldSeen(ShId("st.cop", j * 3 + s), sr);
                    if (!LoSmallButton(ShId("st.cop", j * 3 + s), sr, marks[s])) continue;
                    if (s < 2)
                        StDone(EdStoryMoveChoice(j, s ? 1 : -1), "Sıra değişti.");
                    else
                        StDone(EdStoryDeleteChoice(j), "Seçenek silindi.");
                    return;
                }
            }
            if (!branch) {
                static char text[ED_CHOICE_TEXT];
                strcpy_s(text, sizeof(text), c->text);
                StTextRow(L, ShId("st.ctext", j), 1, j, text, sizeof(text), 1, 3, "Oyuncunun cevabı…");
                if (j >= ed_story.choices) return;
                c = &ed_story.choice[j];
            }
            char target[48];
            if (StTargetPick(L, "st.cnext", j, "Gider", c->next, target)) {
                StLink(i, j, target);
                return;
            }
            bool open = branch || st.open[j] || st.more; // kosul dalinda kosul hep gorunur
            if (!branch) {
                char label[64];
                snprintf(label, sizeof(label), "%s Koşul ve etki (%d)", open ? "▾" : "▸", c->rules + c->effects);
                if (AnBtn(L, "st.copen", j, label, open)) st.open[j] = !st.open[j];
            }
            if (!open) continue;
            bool once = c->once, hidden = c->hidden, any = c->any;
            if (AnTog(L, "st.conce", j, "Bir kez", &once) || (!branch && AnTog(L, "st.chide", j, "Tutmazsa gizle", &hidden)) ||
                (c->rules > 1 && AnTog(L, "st.cany", j, "Biri yeter", &any))) {
                StDone(EdStorySetChoiceFlags(j, once, hidden, any), "Seçenek yazıldı.");
                return;
            }
            StRules(L, j);
            if (j >= ed_story.choices) return;
            StEffects(L, false, j);
            if (j >= ed_story.choices) return;
        }
        if (AnBtn(L, "st.cadd", i, branch ? "+ Dal" : "+ Seçenek", false)) StDone(EdStoryAddChoice(i) >= 0, "Seçenek eklendi.");
        if (!branch && number && (st.more || ed_story.node[i].tenths) && StTimeRows(L, i)) return;
    } else if (talk) {
        if (AnBtn(L, "st.cadd", i, "+ Seçenek (oyuncu seçer)", false)) {
            bool ok = EdStorySetType(i, ED_NODE_CHOICE);
            int a = ok ? EdStoryAddChoice(i) : -1, b = a >= 0 ? EdStoryAddChoice(i) : -1;
            StDone(b >= 0, "Seçim oldu: iki seçenek eklendi.");
            return;
        }
    }
    if (!st.more) return;
    AnHead(L, "İŞLEMLER");
    ShRect r = AnNext(L);
    if (AnShown(L, r)) {
        ShRect dup = StCell(r, 0, 0.5f), del = StCell(r, 0.5f, 1);
        ShFieldSeen(ShId("st.dup", 0), dup);
        ShFieldSeen(ShId("st.del", 0), del);
        if (LoRowButton(ShId("st.dup", 0), dup, "Çoğalt (Ctrl+D)", false)) {
            int list[1] = {i}, count = 0, first = EdStoryDuplicate(list, 1, &count);
            StDone(first >= 0, "Çoğaltıldı.");
            if (first >= 0) StSelect(first);
            return;
        }
        if (LoRowButton(ShId("st.del", 0), del, "Sil (Delete)", false)) {
            StDeleteSelection();
            return;
        }
    }
}
static void StGroupPanel(AnRows* L, int g) {
    AnHead(L, "ÇERÇEVE");
    EdDlgGroup* k = &ed_story.group[g];
    char title[64];
    strcpy_s(title, sizeof(title), k->title);
    if (AnTxt(L, "st.gtitle", 0, "Başlık", title, sizeof(title))) {
        StDone(EdStorySetGroup(g, title, k->x, k->y, k->w, k->h), "Başlık yazıldı.");
        return;
    }
    AnInfo(L, "Başlıktan sürükle: içindekilerle taşınır.");
    AnInfo(L, "Sağ alt köşe: boyutlandırır.");
    if (AnBtn(L, "st.gdel", 0, "Çerçeveyi sil (düğümler kalır)", false)) {
        StDone(EdStoryDeleteGroup(g), "Çerçeve silindi.");
        st.group = -1;
    }
}
static void StDialoguePanel(AnRows* L) {
    char title[96];
    snprintf(title, sizeof(title), "DİYALOG · %s", ed_story_asset >= 0 ? ed.project.entries[ed_story_asset].id : "");
    AnHead(L, title);
    char line[96];
    snprintf(line, sizeof(line), "Oyundaki numarası: %s (Talk ile açılır)", ed_story.id);
    AnInfo(L, line);
    if (AnBtn(L, "st.playall", 0, "▶ Baştan oynat (önizlemede)", false)) {
        sh_pv.talk_from[0] = 0;
        sh_pv.scene_play = 0;
        StDone(ShPvRestart(), "Önizleme diyaloğu baştan oynuyor.");
    }
    StCinemaLink(L);
    { // olaydan sonra baska konusma: giriste kosul dugumu (28.2)
        static char names[ED_NAME_LIST][64], event_labels[ED_NAME_LIST][128];
        static const char* events[ED_NAME_LIST + 1];
        int count = EdDlgChoices(0, names, event_labels, ED_NAME_LIST), hit = -1;
        events[0] = "+ Yeni olay (bayrak)";
        for (int i = 0; i < count; ++i) events[i + 1] = event_labels[i];
        if (AnPick(L, "st.afterevent", 0, "Olaydan sonra", "başka konuş…", events, count + 1, &hit) && hit >= 0) {
            StAfterEvent(hit);
            return;
        }
        AnHint(L, "Olay (bayrak) olduktan sonra konuşma yeni satırlardan başlar; olay olmadıysa eskisi gibi.");
    }
    const char* items[MN_CHARACTERS + 8];
    static char refs[MN_CHARACTERS + 8][72], labels[MN_CHARACTERS + 8][64];
    int n = 0, picked = -1;
    for (int a = 0; a < ed.project.count && n < MN_CHARACTERS + 8; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
            snprintf(refs[n], 72, "@%s", ed.project.entries[a].id);
            strncpy_s(labels[n], 64, StPersonName(refs[n]), _TRUNCATE);
            items[n] = labels[n];
            ++n;
        }
    if (AnPick(L, "st.speaker", 0, "Konuşan", StPersonName(ed_story.speaker), items, n, &picked) && picked < n) {
        StDone(EdStorySetSpeaker(refs[picked]), "Konuşan yazıldı.");
        return;
    }
    {
        const char* scripts[64];
        static char script_refs[64][72];
        int s = 0;
        scripts[s] = "(yok)", script_refs[s][0] = 0, ++s;
        for (int a = 0; a < ed.project.count && s < 64; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_SCRIPT) {
                snprintf(script_refs[s], 72, "@%s", ed.project.entries[a].id);
                scripts[s] = script_refs[s];
                ++s;
            }
        if (AnPick(L, "st.script", 0, "Olayların betiği", ed_story.script[0] ? ed_story.script : "(yok)", scripts, s, &picked) &&
            picked < s) {
            StDone(EdStorySetScript(script_refs[picked]), "Betik yazıldı.");
            return;
        }
    }
    {
        char target[48];
        static char keys[ED_DLG_NODES][48], node_labels[ED_DLG_NODES][64];
        const char* node_items[ED_DLG_NODES];
        int count = 0;
        for (int i = 0; i < ed_story.nodes && count < ED_DLG_NODES; ++i, ++count) {
            strcpy_s(keys[count], 48, ed_story.node[i].key);
            EdStoryTargetLabel(ed_story.node[i].key, node_labels[count], 64);
            node_items[count] = node_labels[count];
        }
        char shown[64];
        EdStoryTargetLabel(ed_story.entry, shown, sizeof(shown));
        if (AnPick(L, "st.dentry", 0, "Giriş", shown, node_items, count, &picked) && picked < count) {
            strcpy_s(target, sizeof(target), keys[picked]);
            StDone(EdStorySetEntry(EdDlgNodeAt(&ed_story, target)), "Giriş düğümü yazıldı.");
            return;
        }
    }
    if (ed_story_asset >= 0 && ed_story_asset < ed.project.count) { // Eksikler 7: karakterin defteri bu diyalogdan yazilir
        char ref[80], journal[80] = "";
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[ed_story_asset].id);
        (void)EdSettingValue("journal", journal, sizeof(journal));
        bool on = !strcmp(journal, ref);
        if (AnTog(L, "st.journal", 0, "Defterin notları bu diyalogdan", &on)) {
            StDone(EdSetSettingKey("journal", on ? ref : NULL), on ? "Defter bu diyaloğun satırlarını yazar (koşula göre)." : "Defterin diyaloğu kaldırıldı.");
            return;
        }
        AnHint(L, "Karakterin günlüğü: her düğüm bir not, koşulları tutan yazılır. Olay sayfasında \"Deftere yaz\" ile eklenir.");
    }
    { // 25.7c: konusma gorunusu (butun diyaloglar) ve konusanin portresi
        AnHead(L, "GÖRÜNÜŞ (bütün diyaloglar)");
        const char* images[SH_POPUP_ITEMS];
        static char image_ids[SH_POPUP_ITEMS][64];
        static int image_assets[SH_POPUP_ITEMS];
        int m = 0;
        images[m] = "(çizilmiş panel)", image_assets[m++] = -1;
        for (int a = 0; a < ed.project.count && m < SH_POPUP_ITEMS; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_IMAGE) {
                const char* d = strchr(ed.project.entries[a].id, '.');
                strcpy_s(image_ids[m], 64, d ? d + 1 : ed.project.entries[a].id);
                images[m] = image_ids[m], image_assets[m++] = a;
            }
        char box[72], big[16];
        EdSettingValue("dialogue_box", box, sizeof(box));
        EdSettingValue("portrait", big, sizeof(big));
        const char* shown = box[0] ? (strchr(box, '.') ? strchr(box, '.') + 1 : box) : "(çizilmiş panel)";
        if (AnPick(L, "st.box", 0, "Kutu görseli", shown, images, m, &picked) && picked < m) {
            if (image_assets[picked] < 0)
                StDone(EdSetSettingKey("dialogue_box", NULL) && EdSetSettingKey("name_box", NULL), "Kutu çizilmiş panele döndü.");
            else
                StDone(EdDialogueSkin(image_assets[picked]), "Kutu görseli kesildi ve ayarlandı (isim etiketi de varsa o da).");
            return;
        }
        bool on = !strcmp(big, "big");
        if (AnBtn(L, "st.big", 0, on ? "Büyük portre: açık (kutunun üstünde)" : "Büyük portre: kapalı (yazının yanında küçük)", on)) {
            StDone(EdSetSettingKey("portrait", on ? "small" : "big"), on ? "Portre küçük." : "Portre büyük: kutunun üstünde durur.");
            return;
        }
        int speaker = ed_story.speaker[0] ? EdFindAsset(ed_story.speaker) : -1;
        static MnCharacter who;
        if (speaker >= 0 && EdCharacterLoad(speaker, &who)) {
            int mood = MnDefaultMood(&who);
            const char* now = mood >= 0 ? who.portrait[mood].image : "(yok)";
            if (strchr(now, '.')) now = strchr(now, '.') + 1;
            images[0] = "(portre yok)";
            if (AnPick(L, "st.portrait", 0, "Konuşanın portresi", now, images, m, &picked) && picked < m) {
                const char* key = mood >= 0 ? who.portrait[mood].mood : "normal";
                StDone(EdSetPortrait(speaker, key, image_assets[picked]), image_assets[picked] < 0 ? "Portre kaldırıldı." : "Portre yazıldı.");
                return;
            }
        }
    }
    if (AnBtn(L, "st.makechar", 0, "+ Yeni karakter…", false))
        ShAskWord("Yeni karakter", "Oyunda görünen adı. Örnek: Nermin Teyze. Bu diyaloğun konuşanı olur.", "", StNewSpeakerDone);
    AnHead(L, "NASIL");
    AnInfo(L, "Boş yere çift tık: yeni satır; Tab: arkasına yeni satır.");
    AnInfo(L, "Portu (sağdaki nokta) sürükle: bağla; boşluğa bırak: yeni düğüm.");
    AnInfo(L, "Metinsiz düğüm kendiliğinden ilerler (koşul, değer, görev, olay).");
    AnInfo(L, "Rozet: sorun; altta listesi, tıklayınca düğüme gider.");
}
static void StInspector(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) st.ins_scroll -= shu.in.wheel * ShDp(60);
    if (st.ins_scroll > st.ins_content - area.h) st.ins_scroll = st.ins_content - area.h;
    if (st.ins_scroll < 0) st.ins_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), st.ins_scroll};
    if (st.node >= 0 && st.node < ed_story.nodes)
        StNodePanel(&L, st.node);
    else if (st.group >= 0 && st.group < ed_story.groups)
        StGroupPanel(&L, st.group);
    else
        StDialoguePanel(&L);
    st.ins_content = L.y - area.y;
    if (st.ins_content > area.h) {
        f32 k = area.h / st.ins_content;
        ShFill((ShRect){r.x + r.w - ShDp(4), area.y + st.ins_scroll * k, ShDp(3), area.h * k}, t->dim);
    }
}
