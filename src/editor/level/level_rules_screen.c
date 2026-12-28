// Seviye tasarimcisi "Olaylar" kipi (Asama 25.11a): olay sayfasi. Solda odanin kurallari kart kart ("ne zaman" ve kisa
// ozet; sec, sirala, sil), ustte "+ Yeni kural" tetik listesi; sagda secili kural: ne zaman, eger (kosullar, hepsi), o zaman
// (eylemler, sirayla) ve uretilen kod (okunur; Koda git). Her degisiklik koda yazilir ve odaya baglanir (Geri al tek adim).
// Model: editor_rules.c.
static struct {
    int sel, room;
    unsigned loaded; // ed_revision
    f32 list_scroll, form_scroll, form_content;
    char status[240];
} lru = {-1, -1, 0xFFFFFFFFu, 0, 0, 0, ""};
static void LruStatus(bool ok, const char* text) { strncpy_s(lru.status, sizeof(lru.status), ok ? text : EdExplained(ed.error), _TRUNCATE); }
// Odanin tetikleri: "nesne · kullanılınca" (nesne: kullanma, varma; yaratik: olum, hasar, varma; alan: girme, cikma).
enum { LRU_TRIGGERS = MAG_LAYOUT_LIMIT * 5 + 4 + MAG_ABILITY_LIMIT }; // yaratikta bes tetik; sonda oyuncu ve yetenekler
static int LruTriggers(const char* labels[], char texts[][64], char objects[][32], char triggers[][12], int cap) {
    EdStructureRefresh();
    int n = 0;
    static const char* prop_kinds[] = {"use", "arrive"};
    static const char* spawn_kinds[] = {"death", "hurt", "arrive", "surrender", "phase"};
    static const char* area_kinds[] = {"enter", "exit"};
    for (int i = 0; i < ed.doc.count; ++i)
        for (int k = 0; k < 2 && n < cap; ++k, ++n) {
            strcpy_s(objects[n], 32, ed.doc.props[i].name), strcpy_s(triggers[n], 12, prop_kinds[k]);
            snprintf(texts[n], 64, "%s · %s", ed.doc.props[i].name, EdRuleTriggerLabel(prop_kinds[k]));
            labels[n] = texts[n];
        }
    for (int i = 0; i < ed_spawn_count; ++i)
        for (int k = 0; k < 5 && n < cap; ++k, ++n) {
            strcpy_s(objects[n], 32, ed_spawns[i].name), strcpy_s(triggers[n], 12, spawn_kinds[k]);
            snprintf(texts[n], 64, "%s · %s", ed_spawns[i].name, EdRuleTriggerLabel(spawn_kinds[k]));
            labels[n] = texts[n];
        }
    for (int i = 0; i < ed_area_count; ++i)
        for (int k = 0; k < 2 && n < cap; ++k, ++n) {
            strcpy_s(objects[n], 32, ed_areas[i].name), strcpy_s(triggers[n], 12, area_kinds[k]);
            snprintf(texts[n], 64, "%s · %s", ed_areas[i].name, EdRuleTriggerLabel(area_kinds[k]));
            labels[n] = texts[n];
        }
    static const char* player_kinds[4] = {"hit", "hurt", "death", "footstep"}; // her odada
    for (int k = 0; k < 4 + ed.project.ability_count && n < cap; ++k, ++n) {
        const char* kind = k < 4 ? player_kinds[k] : "ability";
        strcpy_s(objects[n], 32, k < 4 ? ed_rule_global : ed.project.abilities[k - 4].name), strcpy_s(triggers[n], 12, kind);
        snprintf(texts[n], 64, "%s · %s", k < 4 ? "Oyuncu" : ed.project.abilities[k - 4].name, EdRuleTriggerLabel(kind));
        labels[n] = texts[n];
    }
    return n;
}
// Arguman secenekleri (tur: editor_rules.c EdRuleKind).
static const char* LruTargetLabel(const char* arg) {
    return !strcmp(arg, "@hits") ? "Son vurulanlar" : !strcmp(arg, "@player") ? "Oyuncu" : !strcmp(arg, "@self") ? "Kuralın nesnesi" : arg;
}
static int LruArgItems(int kind, const char* items[], char refs[][72], int cap) {
    int n = 0;
    if (kind == 16) {
        for (int i = 0; i < MAG_COUNTS && n < cap; ++i) items[n++] = mag_count_names[i];
        return n;
    }
    if (kind == 19) {
        for (int i = 0; i < ed.project.region_count && n < cap; ++i) items[n++] = ed.project.regions[i].name;
        return n;
    }
    if (kind == 20) {
        for (int i = 0; i < ed.project.award_count && n < cap; ++i) items[n++] = ed.project.awards[i].name;
        return n;
    }
    if (kind == 21) { // once bu odanin yaratiklari, sonra baska odalardaki yoldaslar
        EdStructureRefresh();
        for (int i = 0; i < ed_spawn_count && n < cap; ++i) strcpy_s(refs[n], 72, ed_spawns[i].name), items[n] = refs[n], ++n;
        char party[ED_COMPANIONS][32];
        const int here = n, members = EdCompanionNames(party);
        for (int i = 0; i < members && n < cap; ++i) {
            bool twice = false;
            for (int k = 0; k < here; ++k) twice |= !strcmp(items[k], party[i]);
            if (!twice) strcpy_s(refs[n], 72, party[i]), items[n] = refs[n], ++n;
        }
        return n;
    }
    if (kind == 10 || kind == 11) {
        for (int i = 0; i < (kind == 10 ? ed.project.stat_count : ed.project.ability_count) && n < cap; ++i)
            items[n++] = kind == 10 ? ed.project.stats[i].name : ed.project.abilities[i].name;
        return n;
    }
    if (kind == 12) {
        static const char* targets[3] = {"@hits", "@player", "@self"};
        for (int i = 0; i < 3 && n < cap; ++i) items[n++] = targets[i];
    }
    if (kind == 15) items[n++] = "@player", items[n++] = "@self";
    if (kind == 4 || kind == 12 || kind == 15) {
        EdStructureRefresh();
        for (int i = 0; i < ed.doc.count && n < cap; ++i) strcpy_s(refs[n], 72, ed.doc.props[i].name), items[n] = refs[n], ++n;
        for (int i = 0; i < ed_spawn_count && n < cap; ++i) strcpy_s(refs[n], 72, ed_spawns[i].name), items[n] = refs[n], ++n;
        for (int i = 0; i < ed_area_count && n < cap; ++i) strcpy_s(refs[n], 72, ed_areas[i].name), items[n] = refs[n], ++n;
        return n;
    }
    if (!EdRuleContent(kind)) return 0;
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == EdRuleContent(kind)) snprintf(refs[n], 72, "@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
    return n;
}
// Oyun degeri adlari (bayraklar ve degerler).
static int LruGameNames(const char* items[], int cap) {
    int n = 0;
    for (int i = 0; i < ed.project.flag_count && n < cap; ++i) items[n++] = ed.project.flags[i];
    for (int i = 0; i < ed.project.value_count && n < cap; ++i) items[n++] = ed.project.values[i];
    return n;
}
// Hedefin animasyonundaki klip adlari (oyuncu: ayar player_animation; nesne: oda kaydi anim; bilinmiyorsa yalniz durumlar).
static int LruClips(const char* target, const char* items[], int cap) {
    static MagAnimSet set;
    static char text[ED_TEXT_BYTES], ref[256], image[256];
    wchar_t path[1024];
    ref[0] = 0;
    if (!strcmp(target, "@self") && lru.sel >= 0 && lru.sel < ed_rule_count) target = ed_rules[lru.sel].object;
    if (!strcmp(target, "@player")) (void)EdSettingValue("player_animation", ref, sizeof(ref));
    else EdLvObjectRecord("anim", target, ref, sizeof(ref));
    ref[strcspn(ref, " ")] = 0; // "@anim.x [yon]"
    int n = 0, a = ref[0] == '@' ? EdFindAsset(ref) : -1;
    if (a < 0 || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text)) || !MagParseAnim(text, &set, image)) return 0;
    for (int i = 0; i < set.custom_count && n < cap; ++i) items[n++] = set.custom_names[i];
    return n;
}
// Projede o turden hic yoksa (ilk bayrak, ilk esya ...) adi hemen sorulur; icerik acilir, kural onunla yazilir.
static struct {
    int rule, index, arg;
    bool cond;
    char kind[12];
} lru_new;
static bool LruFlagKind(const char* kind) { return !strcmp(kind, "flag") || !strcmp(kind, "noflag"); }
static bool LruNewDone(const char* id, const char* text) {
    char arg[80];
    if (lru_new.arg == 2) {
        if (!EdAddGameName(id, LruFlagKind(lru_new.kind))) return false;
        strcpy_s(arg, sizeof(arg), id);
    } else {
        EdNewTitle(text);
        const int a = EdCreateNamed(EdRuleContent(lru_new.arg), id);
        ed_new_title[0] = 0;
        if (a < 0) return false;
        snprintf(arg, sizeof(arg), "@%s", ed.project.entries[a].id);
    }
    if (lru_new.rule < 0 || lru_new.rule >= ed_rule_count) return EdFail("Kural artık yok.");
    EdRule* r = &ed_rules[lru_new.rule];
    if (lru_new.cond ? lru_new.index < r->conds : lru_new.index < r->acts) {
        char* kind = lru_new.cond ? r->cond[lru_new.index].kind : r->act[lru_new.index].kind;
        char* to = lru_new.cond ? r->cond[lru_new.index].arg : r->act[lru_new.index].arg;
        strcpy_s(kind, 12, lru_new.kind), strncpy_s(to, 64, arg, _TRUNCATE);
        if (!lru_new.cond) r->act[lru_new.index].text[0] = 0;
    }
    return EdRuleCommit();
}
static void LruAskNew(int index, bool cond, const char* kind, int arg) {
    lru_new.rule = lru.sel, lru_new.index = index, lru_new.cond = cond, lru_new.arg = arg;
    strcpy_s(lru_new.kind, sizeof(lru_new.kind), kind);
    const int what = arg == 1 ? 2 : arg == 17 ? 3 : LruFlagKind(kind) ? 0 : 1;
    static const char* const title[4] = {"Yeni bayrak", "Yeni değer", "Yeni eşya", "Yeni görev"};
    static const char* const body[4] = {"Açık ya da kapalı bir iz. Örnek: Kapı açıldı.", "Sayı tutan bir iz. Örnek: Güven.",
                                        "Oyuncunun taşıdığı şey. Örnek: Kapı anahtarı.", "Oyuncunun göreceği başlık. Örnek: Zili bul."};
    ShAskWord(title[what], body[what], "", LruNewDone);
}
// Bir kosul ya da eylem satiri: tur | arguman | sayi | sil. Donus: 1 degisti, 2 silindi.
static int LruRow(AnRows* L, const char* key, int index, bool cond, char* kind, char* arg, int* n, int* m2, char* text) {
    ShRect r = AnNext(L);
    if (!AnShown(L, r)) return 0;
    const EdRuleKind* list = cond ? ed_rule_conds : ed_rule_acts;
    int count = cond ? ED_RULE_COND_KINDS : ED_RULE_ACT_KINDS;
    static const char* kinds[ED_RULE_ACT_KINDS > ED_RULE_COND_KINDS ? ED_RULE_ACT_KINDS : ED_RULE_COND_KINDS];
    for (int i = 0; i < count; ++i) kinds[i] = list[i].label;
    const EdRuleKind* d = EdRuleKindOf(list, count, kind);
    f32 del = ShDp(24), gap = ShDp(4), w = r.w - del - gap;
    int numbers = d ? d->number : 0;
    bool wide = d && !d->arg && numbers; // argumansiz: sayilar arguman yerini de kullanir
    f32 kw = w * 0.34f, nw = !numbers ? 0 : wide ? (w - kw - gap * (f32)numbers) / (f32)numbers : numbers == 2 ? fminf(ShDp(110), w * 0.21f) : ShDp(110);
    f32 aw = wide ? -gap : w - kw - nw * (f32)numbers - gap * (f32)(numbers + 1);
    char k1[24], k2[24], k3[24];
    snprintf(k1, sizeof(k1), "%s.k", key), snprintf(k2, sizeof(k2), "%s.a", key), snprintf(k3, sizeof(k3), "%s.n", key);
    int picked = -1, result = 0;
    if (ShFieldChoice(ShId(k1, index), (ShRect){r.x, r.y, kw, r.h}, "", d ? d->label : "?", kinds, count, &picked) && picked >= 0) {
        const int want = list[picked].arg;
        if (want != (d ? d->arg : -1)) {
            const bool flag = LruFlagKind(list[picked].kind);
            const MagContentType type = EdRuleContent(want);
            if (want == 2 ? flag ? !ed.project.flag_count : !ed.project.flag_count && !ed.project.value_count : (want == 1 || want == 17) && EdFirstOf(type) < 0) {
                LruAskNew(index, cond, list[picked].kind, want);
                return 0;
            }
        }
        strcpy_s(kind, 12, list[picked].kind);
        if (list[picked].arg != (d ? d->arg : -1)) arg[0] = 0, text[0] = 0;
        if ((list[picked].arg == 8 || list[picked].arg == 13) && !strcmp(text, "...")) text[0] = 0; // yazilmamis varsayilan
        if (list[picked].arg == 8 && !text[0])
            strcpy_s(text, ED_RULE_TEXT, !strcmp(kind, "tip") ? "{key use} bas." : !strcmp(kind, "inspect") ? "Burada bir şey var." : "...");
        if (EdRuleContent(list[picked].arg) && !arg[0]) { // ilk icerik: kural hemen gecerli olsun
            int a = EdFirstOf(EdRuleContent(list[picked].arg));
            if (a >= 0) snprintf(arg, 64, "@%s", ed.project.entries[a].id);
        }
        if (want == 2 && !arg[0]) { // ilk bayrak ya da deger: kural hemen gecerli, adi yandan degisir
            const bool flag = LruFlagKind(kind) || !ed.project.value_count;
            strcpy_s(arg, 64, flag && ed.project.flag_count ? ed.project.flags[0] : ed.project.values[0]);
        }
        if (list[picked].arg == 15) strcpy_s(arg, 64, "@self"), strcpy_s(text, ED_RULE_TEXT, "idle");
        if (list[picked].arg == 16) strcpy_s(arg, 64, mag_count_names[0]);
        // Turun olagan sayilari: secince hemen ise yarasin.
        static const struct {
            const char *kind, *arg;
            int n, m;
        } usual[] = {{"wait", "", 500, 0},     {"heal", "", 10, 0},        {"hurt", "", 10, 0},       {"around", "", 120, 10},    {"strike", "@hits", 10, 0},
                     {"chain", "", 3, 10},     {"stun", "@hits", 500, 0},  {"push", "@hits", 80, 0},  {"slow", "@hits", 40, 2000}, {"boost", "", 30, 3000},
                     {"palette", "@self", 1, 0},
                     {"stat", "", 10, 0},      {"statadd", "", 5, 0},      {"charge", "", 1, 0},      {"health", "", 50, 0},      {"hurtbelow", "", 30, 0},
                     {"combo", "", 3, 0},      {"chance", "", 50, 0},      {"count", "deaths", 1, 0}, {"regionrate", "", 50, 0}};
        for (size_t u = 0; u < sizeof(usual) / sizeof(usual[0]); ++u)
            if (!strcmp(usual[u].kind, kind)) {
                *n = usual[u].n, *m2 = usual[u].m;
                if (usual[u].arg[0]) strcpy_s(arg, 64, usual[u].arg);
            }
        if ((list[picked].arg == 10 || list[picked].arg == 11) && !arg[0]) { // ilk stat / yetenek
            if (list[picked].arg == 10 && ed.project.stat_count) strcpy_s(arg, 64, ed.project.stats[0].name);
            if (list[picked].arg == 11 && ed.project.ability_count) strcpy_s(arg, 64, ed.project.abilities[0].name);
        }
        if (list[picked].arg == 21 && !arg[0]) { // kuralin kendi yaratigi, yoksa ilki
            static const char* first[4];
            static char first_ref[4][72];
            const char* own = lru.sel >= 0 && lru.sel < ed_rule_count ? ed_rules[lru.sel].object : "";
            if (EdSpawnIndex(own) >= 0) strcpy_s(arg, 64, own);
            else if (LruArgItems(21, first, first_ref, 4)) strcpy_s(arg, 64, first[0]);
        }
        if (list[picked].arg == 4 && !arg[0]) { // odadaki ilk nesne: kural hemen gecerli, yanindaki listeden degisir
            static const char* first[4];
            static char first_ref[4][72];
            if (LruArgItems(4, first, first_ref, 4)) strcpy_s(arg, 64, first[0]);
        }
        if (list[picked].arg == 19 && !arg[0] && ed.project.region_count) strcpy_s(arg, 64, ed.project.regions[0].name);
        if (list[picked].arg == 20 && !arg[0] && ed.project.award_count) strcpy_s(arg, 64, ed.project.awards[0].name);
        return 1;
    }
    ShRect a = {r.x + kw + gap, r.y, aw, r.h};
    if (d && d->arg == 8) {
        if (ShFieldText(ShId(k2, index), a, "", text, ED_RULE_TEXT)) result = 1;
    } else if (d && (d->arg == 2 || d->arg == 7)) {
        static const char* names[260];
        int m = d->arg == 2 ? LruGameNames(names, 260) : LiEvents(names, 260);
        if (ShFieldTextList(ShId(k2, index), a, "", arg, 64, names, m)) result = 1;
    } else if (d && d->arg) {
        static const char* items[SH_POPUP_ITEMS];
        static char refs[SH_POPUP_ITEMS][72];
        static const char* shown[SH_POPUP_ITEMS];
        int m = LruArgItems(d->arg, items, refs, SH_POPUP_ITEMS);
        const bool own = d->arg == 1 || d->arg == 17; // esya, gorev: yazilan adiyla; sonda yenisi
        const bool named = own || d->arg == 12 || d->arg == 15 || d->arg == 16; // listede Turkce ad
        for (int i = 0; named && i < m; ++i) shown[i] = own ? EdItemShown(items[i]) : d->arg == 16 ? ed_count_labels[i] : LruTargetLabel(items[i]);
        if (own && m < SH_POPUP_ITEMS) shown[m] = d->arg == 1 ? "+ Yeni eşya…" : "+ Yeni görev…";
        const char* now = !arg[0] ? "(seç)" : d->arg == 16 ? (MagCountByName(arg) >= 0 ? ed_count_labels[MagCountByName(arg)] : arg)
                          : own ? EdItemShown(arg) : named ? LruTargetLabel(arg) : arg;
        ShRect pick = a;
        if (d->arg == 13 || d->arg == 15) { // yaninda metin (gorselin yazisi, klip adi)
            pick.w = a.w * 0.4f;
            ShRect tr = {a.x + pick.w + gap, a.y, a.w - pick.w - gap, a.h};
            if (d->arg == 15) {
                static const char* clips[MAG_ANIM_CORE + MAG_ANIM_CUSTOM];
                int c = LruClips(arg, clips, (int)(sizeof(clips) / sizeof(clips[0])));
                if (ShFieldTextList(ShId(k2, index + 1000), tr, "", text, 64, clips, c)) result = 1;
            } else if (ShFieldText(ShId(k2, index + 1000), tr, "", text, ED_RULE_TEXT)) result = 1;
        }
        bool hit = d->arg == 13 ? ShFieldImage(ShId(k2, index), pick, "", now, items, m, &picked)
                                : ShFieldChoice(ShId(k2, index), pick, "", now, named ? shown : items, m + (own && m < SH_POPUP_ITEMS), &picked);
        if (hit && own && picked == m) {
            LruAskNew(index, cond, kind, d->arg);
            return 0;
        }
        if (hit && picked >= 0 && picked < m) {
            strcpy_s(arg, 64, items[picked]);
            result = 1;
        }
    } else if (d && !wide)
        ShPvLine((ShRect){a.x + ShDp(6), a.y, a.w, a.h}, 12, shu.theme.dim, !strcmp(d->kind, "once") ? "bu kural bir kez çalışır" : "");
    for (int k = 0; k < numbers; ++k) {
        const char* unit = k ? d->unit2 : d->unit;
        int *value = k ? m2 : n, v = *value;
        bool ms = !strcmp(kind, "wait") || (unit && !strcmp(unit, "ms"));
        f32 uw = unit ? ShTextWidth(SH_FONT_BODY, unit, 11) + ShDp(4) : 0;
        ShRect box = {a.x + aw + gap + (f32)k * (nw + gap), r.y, nw - uw, r.h};
        int low = d->low ? d->low : cond && d->arg == 2 ? -100000 : 0;
        if (ShFieldNumber(ShId(k3, index * 4 + k), box, "", &v, low, 1000000, ms ? 100 : unit && !strcmp(unit, "px") ? 10 : 1) && v != *value) {
            *value = v;
            result = 1;
        }
        if (unit) ShPvLine((ShRect){box.x + box.w + ShDp(3), r.y, uw, r.h}, 11, shu.theme.dim, unit);
    }
    char k4[24];
    snprintf(k4, sizeof(k4), "%s.x", key);
    ShRect x = {r.x + r.w - del, r.y + ShDp(1), del, r.h - ShDp(2)};
    ShFieldSeen(ShId(k4, index), x);
    if (LoSmallButton(ShId(k4, index), x, "✕")) result = 2;
    return result;
}
static void LruForm(ShRect r, int room) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) lru.form_scroll -= shu.in.wheel * ShDp(60);
    if (lru.form_scroll > lru.form_content - area.h) lru.form_scroll = lru.form_content - area.h;
    if (lru.form_scroll < 0) lru.form_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), lru.form_scroll};
    if (lru.sel < 0 || lru.sel >= ed_rule_count || (!EdRuleIsGlobal(ed_rules[lru.sel].room) && strcmp(ed_rules[lru.sel].room, ed.project.entries[room].id))) {
        AnInfo(&L, "Soldan bir kural seç ya da üstten yeni kural ekle.");
        AnInfo(&L, "Kural: NE ZAMAN (nesne kullanılınca, alana girince ...) → EĞER (koşullar) → O ZAMAN (eylemler).");
        AnInfo(&L, "Kod yazılmaz; kural oyunun koduna okunur olay olarak yazılır ve odaya bağlanır.");
        lru.form_content = L.y - area.y;
        return;
    }
    EdRule* rule = &ed_rules[lru.sel];
    static const char* labels[LRU_TRIGGERS];
    static char texts[LRU_TRIGGERS][64], objects[LRU_TRIGGERS][32], triggers[LRU_TRIGGERS][12];
    int tc = LruTriggers(labels, texts, objects, triggers, LRU_TRIGGERS), picked = -1;
    char when[96];
    snprintf(when, sizeof(when), "%s · %s", EdRuleIsGlobal(rule->object) ? "Oyuncu" : rule->object, EdRuleTriggerLabel(rule->trigger));
    char head[64];
    snprintf(head, sizeof(head), EdRuleIsGlobal(rule->room) ? "KURAL %d · HER ODADA" : "KURAL %d", rule->id);
    AnHead(&L, head);
    if (AnPick(&L, "ru.when", 0, "Ne zaman", when, labels, tc, &picked) && picked >= 0 && picked < tc) {
        bool global = !strcmp(triggers[picked], "ability") || EdRuleIsGlobal(objects[picked]);
        strcpy_s(rule->room, sizeof(rule->room), global ? ed_rule_global : ed.project.entries[room].id);
        strcpy_s(rule->object, sizeof(rule->object), objects[picked]);
        strcpy_s(rule->trigger, sizeof(rule->trigger), triggers[picked]);
        LruStatus(EdRuleCommit(), "Tetik değişti.");
        return;
    }
    AnHead(&L, "EĞER (hepsi doğruysa)");
    for (int i = 0; i < rule->conds; ++i) {
        EdRuleCond* c = &rule->cond[i];
        char text[ED_RULE_TEXT] = "";
        int m2 = 0, k = LruRow(&L, "ru.c", i, true, c->kind, c->arg, &c->n, &m2, text);
        if (k == 2) {
            for (int j = i; j + 1 < rule->conds; ++j) rule->cond[j] = rule->cond[j + 1];
            --rule->conds;
        }
        if (k) {
            LruStatus(EdRuleCommit(), k == 2 ? "Koşul silindi." : "Koşul yazıldı.");
            return;
        }
    }
    if (!rule->conds) AnInfo(&L, "Koşul yok: her seferinde çalışır.");
    if (rule->conds < ED_RULE_CONDS && AnBtn(&L, "ru.cadd", 0, "+ Koşul", false)) {
        EdRuleCond* c = &rule->cond[rule->conds++];
        memset(c, 0, sizeof(*c));
        bool once = false;
        for (int i = 0; i + 1 < rule->conds; ++i) once |= !strcmp(rule->cond[i].kind, "once");
        strcpy_s(c->kind, sizeof(c->kind), "once");
        if (once && ed.project.flag_count) strcpy_s(c->kind, sizeof(c->kind), "flag"), strcpy_s(c->arg, sizeof(c->arg), ed.project.flags[0]);
        c->n = 1;
        LruStatus(EdRuleCommit(), "Koşul eklendi: türünü seç.");
        return;
    }
    AnHead(&L, "O ZAMAN (sırayla)");
    for (int i = 0; i < rule->acts; ++i) {
        EdRuleAct* a = &rule->act[i];
        int k = LruRow(&L, "ru.a", i, false, a->kind, a->arg, &a->n, &a->m, a->text);
        if (k == 1) EdRuleCleanText(a->text);
        if (k == 2) {
            for (int j = i; j + 1 < rule->acts; ++j) rule->act[j] = rule->act[j + 1];
            --rule->acts;
        }
        if (k) {
            LruStatus(EdRuleCommit(), k == 2 ? "Eylem silindi." : "Eylem yazıldı.");
            return;
        }
    }
    if (rule->acts < ED_RULE_ACTS && AnBtn(&L, "ru.aadd", 0, "+ Eylem", false)) {
        EdRuleAct* a = &rule->act[rule->acts++];
        memset(a, 0, sizeof(*a));
        strcpy_s(a->kind, sizeof(a->kind), "say");
        strcpy_s(a->text, sizeof(a->text), "...");
        a->n = 1;
        LruStatus(EdRuleCommit(), "Eylem eklendi: türünü seç.");
        return;
    }
    // Uretilen kod.
    AnHead(&L, "KOD (kendiliğinden yazılır)");
    static char code[8192];
    if (EdRuleCode(lru.sel, code, sizeof(code))) {
        f32 keep = L.h;
        L.h = ShDp(15);
        for (char *p = code, *e; *p; p = e ? e + 1 : p + strlen(p)) {
            e = strchr(p, '\n');
            if (e) *e = 0;
            ShRect line = AnNext(&L);
            if (AnShown(&L, line)) ShPvLine((ShRect){line.x + ShDp(6), line.y, line.w - ShDp(6), line.h}, 12, 0x98C379, p);
            if (!e) break;
        }
        L.h = keep;
    }
    char fn[128];
    EdRuleFunction(rule->room, rule->object, rule->trigger, fn, sizeof(fn));
    if (AnBtn(&L, "ru.go", 0, "Koda git →", false)) LruStatus(EdGoToEvent(fn), "Kod açıldı.");
    lru.form_content = L.y - area.y;
}
static void LoRules(ShRect r, int room) {
    const ShTheme* t = &shu.theme;
    if (room < 0) {
        ShTextWrap(SH_FONT_BODY, r, 13, t->dim, "Projede oda yok.", 2);
        return;
    }
    if (!EdLvRoom(room)) {
        ShBroken(r, room, ed.error);
        return;
    }
    if (lru.loaded != ed_revision || lru.room != room) {
        if (lru.room != room) lru.sel = -1, lru.list_scroll = lru.form_scroll = 0;
        lru.room = room;
        lru.loaded = ed_revision;
        if (!EdRulesLoad()) LruStatus(false, "");
    }
    if (ed_rule_focus >= 0 && ed_rule_focus < ed_rule_count) lru.sel = ed_rule_focus, lru.form_scroll = 0;
    ed_rule_focus = -1;
    const char* room_id = ed.project.entries[room].id;
    // Ust: yeni kural.
    f32 h = ShDp(28);
    static const char* labels[LRU_TRIGGERS];
    static char texts[LRU_TRIGGERS][64], objects[LRU_TRIGGERS][32], triggers[LRU_TRIGGERS][12];
    int tc = LruTriggers(labels, texts, objects, triggers, LRU_TRIGGERS), picked = -1;
    ShRect add = {r.x, r.y, fminf(ShDp(330), r.w * 0.45f), h};
    if (ShFieldChoice(ShId("ru.new", 0), add, "", tc ? "+ Yeni kural: ne zaman?" : "Odada nesne ya da alan yok", labels, tc, &picked) && picked >= 0 &&
        picked < tc) {
        int i = EdRuleNew(objects[picked], triggers[picked]);
        if (i >= 0) lru.sel = i, lru.loaded = ed_revision;
        LruStatus(i >= 0, "Kural eklendi: koşul ve eylemleri seç.");
    }
    ShPvLine((ShRect){add.x + add.w + ShDp(10), r.y, r.w - add.w - ShDp(10), h}, 12, lru.status[0] ? 0xE5C07B : t->dim,
             lru.status[0] ? lru.status : "Kural yaz: nesneye ya da alana olay bağla, kod yazmadan.");
    f32 top = r.y + h + ShDp(8), lw = fmaxf(ShDp(260), r.w * 0.40f);
    ShRect list = {r.x, top, lw, r.y + r.h - top};
    ShFillRound(list, 6, t->panel_alt);
    if (ShHover(list) && shu.in.wheel) lru.list_scroll -= shu.in.wheel * ShDp(60);
    f32 ch = ShDp(56), y = list.y + ShDp(6) - lru.list_scroll;
    int shown = 0;
    for (int i = 0; i < ed_rule_count; ++i) {
        const EdRule* rule = &ed_rules[i];
        if (strcmp(rule->room, room_id) && !EdRuleIsGlobal(rule->room)) continue;
        ShRect card = {list.x + ShDp(6), y, list.w - ShDp(12), ch};
        y += ch + ShDp(4);
        ++shown;
        if (card.y < list.y || card.y + card.h > list.y + list.h) continue;
        bool on = i == lru.sel;
        ShFillRound(card, 5, on ? StMix(t->accent, t->panel, 0.7f) : ShHover(card) ? t->hover : t->panel);
        char when[96], what[400];
        EdRuleSummary(rule, when, sizeof(when), what, sizeof(what));
        ShPvLine((ShRect){card.x + ShDp(8), card.y + ShDp(4), card.w - ShDp(90), ShDp(22)}, 13, t->text, when);
        if (!on && EdRuleIsGlobal(rule->room)) ShTextIn(SH_FONT_BODY, (ShRect){card.x + card.w - ShDp(80), card.y + ShDp(4), ShDp(72), ShDp(22)}, 11, t->dim, "her odada", SH_ALIGN_RIGHT);
        ShPvLine((ShRect){card.x + ShDp(8), card.y + ShDp(28), card.w - ShDp(16), ShDp(22)}, 11, on ? t->text : t->dim, what);
        ShFieldSeen(ShId("ru.card", i), card);
        if (on) { // sirala ve sil
            static const char* marks[3] = {"↑", "↓", "✕"};
            for (int k = 0; k < 3; ++k) {
                ShRect b = {card.x + card.w - ShDp(80) + (f32)k * ShDp(26), card.y + ShDp(4), ShDp(24), ShDp(22)};
                ShFieldSeen(ShId("ru.op", k), b);
                if (LoSmallButton(ShId("ru.op", k), b, marks[k])) {
                    if (k == 2) {
                        bool ok = EdRuleDelete(i);
                        if (ok) lru.sel = -1;
                        LruStatus(ok, "Kural silindi.");
                    } else {
                        int j = EdRuleMove(i, k ? 1 : -1);
                        if (j >= 0) lru.sel = j;
                        LruStatus(j >= 0, "Sıra değişti (aynı tetikte üstteki önce çalışır).");
                    }
                    lru.loaded = ed_revision;
                    return;
                }
            }
        }
        if (ShClick(ShId("ru.pick", i), (ShRect){card.x, card.y, card.w - (on ? ShDp(84) : 0), card.h})) lru.sel = i, lru.form_scroll = 0;
    }
    if (!shown)
        ShTextWrap(SH_FONT_BODY, ShInset(list, 12), 13, t->dim, "Bu odada kural yok. Üstteki listeden bir tetik seç: örneğin 'sandık · kullanılınca'.", 4);
    f32 total = (f32)shown * (ch + ShDp(4));
    if (lru.list_scroll > total - list.h + ShDp(8)) lru.list_scroll = total - list.h + ShDp(8);
    if (lru.list_scroll < 0) lru.list_scroll = 0;
    LruForm((ShRect){r.x + lw + ShDp(8), top, r.w - lw - ShDp(8), r.y + r.h - top}, room);
}
