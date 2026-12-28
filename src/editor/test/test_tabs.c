// Test ekraninin sekmeleri (Eksikler 13; test_screen.c icinden): Hatalar, Kurallar, Kapsama, Rota.
static void TsPanel(ShRect r) { ShFillRound(r, 6, shu.theme.panel_alt); }
static u32 TsStatusColor(int status) {
    static const u32 colors[ED_ISSUE_STATES] = {0xC9774A, 0x5FBF77, 0x7A828C, 0xE0605A};
    return colors[status >= 0 && status < ED_ISSUE_STATES ? status : 0];
}
// --- Hatalar -----------------------------------------------------------------------------------------------------------
enum { TS_I_PLAY, TS_I_LEVEL, TS_I_RETRY, TS_I_REG, TS_I_LINE, TS_I_FIXED, TS_I_IGNORE, TS_I_OPEN, TS_I_AI, TS_I_LINE2, TS_I_DELETE, TS_I_COUNT };
static void TsIssueDo(int what) {
    const int i = test_view.issue;
    if (i < 0 || i >= ed_issue_count) return;
    EdBotFinding f;
    EdIssueFinding(&ed_issues[i], &f);
    if (what == TS_I_PLAY) TsStatus(TsReplay(&f), "Hatanın anı önizlemede.");
    if (what == TS_I_LEVEL) TsStatus(TsShowInLevel(&f), "Hatanın yeri Seviye Tasarımcısında.");
    if (what == TS_I_RETRY) TsStatus(EdIssueRetry(i), "Aynı tohum yeniden oynanıyor: hata çıkmazsa satırda yazar.");
    if (what == TS_I_REG) TsStatus(f.steps ? EdBotRegressionAdd(&f) : EdFail("Bu kaydın tohumu yok."), "Gerileme testine eklendi (tests/bots.mag).");
    if (what == TS_I_FIXED) TsStatus(EdIssueSetStatus(i, ED_ISSUE_FIXED), "Düzeldi olarak işaretlendi: yeniden çıkarsa haber verilir.");
    if (what == TS_I_IGNORE) TsStatus(EdIssueSetStatus(i, ED_ISSUE_IGNORED), "Bilerek böyle: bir daha uyarmaz.");
    if (what == TS_I_AI) TsExport(&f);
    if (what == TS_I_OPEN) TsStatus(EdIssueSetStatus(i, ED_ISSUE_OPEN), "Yeniden açıldı.");
    if (what == TS_I_DELETE) TsStatus(EdIssueDelete(i), "Kayıt silindi."), test_view.issue = -1;
}
static void TsIssues(ShRect r) {
    const ShTheme* t = &shu.theme;
    TsPanel(r);
    EdIssuesLoad();
    const bool detail = test_view.issue >= 0 && test_view.issue < ed_issue_count;
    static int shown[ED_ISSUE_LIMIT];
    int n = 0;
    for (int pass = 0; pass < 2; ++pass) // bekleyenler once, yeniden eskiye
        for (int i = ed_issue_count - 1; i >= 0; --i) {
            const bool waits = ed_issues[i].status == ED_ISSUE_OPEN || ed_issues[i].status == ED_ISSUE_AGAIN;
            if (waits == !pass && (waits || test_view.issues_all || i == test_view.issue)) shown[n++] = i;
        }
    ShRect top = {r.x + ShDp(8), r.y + ShDp(4), r.w - ShDp(16), ShDp(24)};
    char text[420];
    snprintf(text, sizeof(text), "%d bekleyen · toplam %d", EdIssuesOpen(), ed_issue_count);
    ShPvLine((ShRect){top.x, top.y, top.w * 0.45f, top.h}, 12, t->dim, text);
    (void)ShFieldToggle(ShId("ts.iall", 0), (ShRect){top.x + top.w * 0.45f, top.y, top.w * 0.55f, top.h}, "Kapananları da göster", &test_view.issues_all);
    const f32 dh = detail ? fminf(ShDp(196), r.h * 0.55f) : 0;
    ShRect list = {r.x + ShDp(6), r.y + ShDp(32), r.w - ShDp(12), r.h - ShDp(38) - dh};
    if (!n)
        TsWrap(ShInset(list, 6),
               "Bekleyen hata yok. Botların bulduğu, oynarken bozulan test kuralları ve oyuncu kayıtlarındaki çökmeler burada birikir; kapatılana kadar durur (tests/issues.mag, ekiple paylaşılır).", 4);
    const f32 rh = ShDp(42), step = rh + ShDp(3);
    test_view.issue_scroll = TsScroll(list, step * (f32)n, test_view.issue_scroll);
    for (int k = 0; k < n; ++k) {
        const EdIssue* e = &ed_issues[shown[k]];
        ShRect row = {list.x, list.y + step * (f32)k - test_view.issue_scroll, list.w, rh};
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        const uint64_t id = ShId("ts.issue", shown[k]);
        ShFieldSeen(id, row);
        ShFillRound(row, 4, test_view.issue == shown[k] ? t->accent_soft : ShHover(row) ? t->hover : t->panel);
        ShFill((ShRect){row.x, row.y + ShDp(4), ShDp(3), row.h - ShDp(8)}, TsStatusColor(e->status));
        snprintf(text, sizeof(text), "#%d %s · %s%s%d kez · son %s%s%s", e->number, TsKind(e->kind), e->room[0] ? ShFriendlyNameOf(e->room) : "", e->room[0] ? " · " : "", e->count,
                 e->last, e->status ? " · " : "", e->status ? ed_issue_names[e->status] : "");
        ShPvLine((ShRect){row.x + ShDp(10), row.y + ShDp(2), row.w - ShDp(14), ShDp(19)}, 12, e->passed ? 0x5FBF77 : t->dim, e->passed ? "Yeniden denendi, çıkmadı: düzeldi mi?" : text);
        ShPvLine((ShRect){row.x + ShDp(10), row.y + ShDp(20), row.w - ShDp(14), ShDp(20)}, 13, t->text, TsSay(e->kind, e->message));
        if (ShClick(id, row)) test_view.issue = shown[k];
        if (shu.in.double_click && ShHover(row)) test_view.issue = shown[k], TsIssueDo(TS_I_PLAY);
        if (ShHover(row) && shu.in.rpressed) {
            test_view.issue = shown[k];
            const bool seed = e->steps > 0, waits = e->status == ED_ISSUE_OPEN || e->status == ED_ISSUE_AGAIN;
            const char* items[TS_I_COUNT] = {seed ? "▶ Önizlemede aç" : "!▶ Önizlemede aç", "Seviyede göster", seed ? "Yeniden dene" : "!Yeniden dene", seed ? "+ Gerileme testine ekle" : "!+ Gerileme testine ekle", "-",
                                             "Düzeldi", "Bilerek böyle (uyarma)", waits ? "!Yeniden aç" : "Yeniden aç", "Yapay zekâ için paketle…", "-", "Kaydı sil"};
            ShFieldMenuOpen(ShId("ts.imenu", 0), shu.in.mx, shu.in.my, items, TS_I_COUNT);
            shu.in.rpressed = false;
        }
    }
    int picked = -1;
    if (ShFieldMenuPicked(ShId("ts.imenu", 0), &picked)) TsIssueDo(picked);
    if (!detail || test_view.issue < 0 || test_view.issue >= ed_issue_count) return;
    EdIssue* e = &ed_issues[test_view.issue];
    ShRect box = {r.x + ShDp(6), r.y + r.h - dh, r.w - ShDp(12), dh - ShDp(6)};
    ShFill((ShRect){box.x, box.y, box.w, 1}, t->border);
    ShRect lines = {box.x + ShDp(4), box.y + ShDp(6), box.w - ShDp(8), ShLineHeight(13) * 3};
    ShTextWrap(SH_FONT_BODY, lines, 13, t->text, TsSay(e->kind, e->message), 3);
    AnRows L = {.area = {box.x + ShDp(4), lines.y + lines.h + ShDp(4), box.w - ShDp(8), box.y + box.h - lines.y - lines.h - ShDp(4)}, .h = ShDp(26)};
    L.y = L.area.y;
    char goal[128];
    ShCondText(e->goal, goal, sizeof(goal));
    snprintf(text, sizeof(text), "İlk %s · %s · %s%s%s", e->first, !strcmp(e->source, "preview") ? "önizlemede oynarken" : !strcmp(e->source, "player") ? "oyuncu kaydından" : "bot buldu",
             e->steps ? ShBotName(e->style) : "tohum yok", e->goal[0] ? " · hedef: " : "", goal);
    AnInfo(&L, text);
    ShRect row = AnNext(&L);
    if (AnShown(&L, row)) {
        static const char* const names[4] = {"▶ Önizlemede aç", "Seviyede göster", "Yeniden dene", "+ Teste ekle"};
        const f32 w = (row.w - ShDp(18)) / 4;
        for (int i = 0; i < 4; ++i) {
            ShRect b = {row.x + (w + ShDp(6)) * (f32)i, row.y, w, row.h};
            ShFieldSeen(ShId("ts.ido", i), b);
            if (LoRowButton(ShId("ts.ido", i), b, names[i], false)) TsIssueDo(i);
        }
    }
    int status = -1;
    if (AnPick(&L, "ts.istatus", test_view.issue, "Durum", ed_issue_names[e->status], ed_issue_names, ED_ISSUE_AGAIN, &status) && status >= 0)
        TsStatus(EdIssueSetStatus(test_view.issue, status), "Durum yazıldı.");
    if (test_view.issue < 0 || test_view.issue >= ed_issue_count) return;
    char note[200];
    strcpy_s(note, sizeof(note), e->note);
    if (AnTxt(&L, "ts.inote", e->number, "Not", note, sizeof(note))) TsStatus(EdIssueSetNote(test_view.issue, note), "Not yazıldı.");
}
// --- Kurallar ----------------------------------------------------------------------------------------------------------
static const char* const ts_rule_adds[BOT_RULE_KINDS] = {"Şu varken bu da hep olmalı", "Şu odaya girince bu olmalı", "Şu odadan bu olmadan çıkılmamalı", "Bu asla olmamalı",
                                                         "Bu en çok bir kez olmalı", "Bu bir kez olunca bozulmamalı", "Şundan sonra belli sürede bu olmalı", "En az bir oynanışta bu olmalı"};
static void TsRuleForm(ShRect r) {
    const ShTheme* t = &shu.theme;
    const int i = test_view.rule;
    BotRule rule = ed_intents[i];
    ShRect inner = ShInset(r, 8);
    test_view.form_scroll = TsScroll(inner, test_view.form_content, test_view.form_scroll);
    AnRows L = {.area = inner, .y = inner.y, .h = ShDp(26), .scroll = test_view.form_scroll, .panel = ShId("ts.rform", 0)};
    bool changed = false;
    int picked = -1;
    if (ed_intent_bad[i]) {
        ShRect row = AnNext(&L);
        if (AnShown(&L, row)) ShPvLine(row, 12, 0xE0605A, ed_intent_why[i]);
    }
    changed = AnTxt(&L, "ts.rtitle", i, "Kural", rule.title, sizeof(rule.title)) || changed;
    AnHint(&L, "Bozulunca okunacak cümle: 'Jale teslim olmadan depodan çıkılmaz'.");
    if (AnPick(&L, "ts.rkind", i, "Tür", ts_rule_adds[rule.kind], ts_rule_adds, BOT_RULE_KINDS, &picked) && picked >= 0 && picked != rule.kind) {
        const bool room = picked == BOT_RULE_ENTER || picked == BOT_RULE_LEAVE;
        if (room && strncmp(rule.when, "ROOM.", 5)) rule.when[0] = 0;
        rule.kind = picked, changed = true;
    }
    const bool room = rule.kind == BOT_RULE_ENTER || rule.kind == BOT_RULE_LEAVE;
    if (room) {
        static const char* items[MAG_CONTENT_LIMIT];
        static char refs[MAG_CONTENT_LIMIT][72];
        const int n = LiContent(MAG_CONTENT_ROOM, false, items, refs, MAG_CONTENT_LIMIT);
        picked = -1;
        if (AnPick(&L, "ts.rroom", i, "Oda", !strncmp(rule.when, "ROOM.", 5) ? ShFriendlyNameOf(rule.when + 5) : "(seç)", items, n, &picked) && picked >= 0) {
            char when[80];
            snprintf(when, sizeof(when), "ROOM.%s", items[picked][0] == '@' ? items[picked] + 1 : items[picked]);
            if (strlen(when) < sizeof(rule.when)) strcpy_s(rule.when, sizeof(rule.when), when), changed = true;
        }
    } else if (rule.kind == BOT_RULE_ALWAYS || rule.kind == BOT_RULE_WITHIN || rule.kind == BOT_RULE_NEVER)
        changed = AnCond(&L, "ts.rwhen", i, rule.kind == BOT_RULE_WITHIN ? "Şu olunca" : rule.kind == BOT_RULE_NEVER ? "Yalnız şu varken" : "Şu varken", rule.when, sizeof(rule.when)) || changed;
    if (rule.kind == BOT_RULE_WITHIN) changed = AnNum(&L, "ts.rsecs", i, "Kaç saniyede", &rule.seconds, 1, 3600, 5) || changed;
    static const char* const expects[BOT_RULE_KINDS] = {"Bu olmalı", "Bu olmalı", "Bu olmalı", "Asla olmasın", "Bir kez olsun", "Bozulmasın", "Bu olmalı", "Bu olmalı"};
    changed = AnCond(&L, "ts.rexpect", i, expects[rule.kind], rule.expect, sizeof(rule.expect)) || changed;
    if (rule.kind != BOT_RULE_REACH) {
        changed = AnCond(&L, "ts.rexcept", i, "Şu varsa sorma", rule.except, sizeof(rule.except)) || changed;
        AnHint(&L, "İstisna: bu tutarken kural denetlenmez.");
        changed = AnTog(&L, "ts.rwarn", i, "Yalnız uyar (deneme sürsün)", &rule.warning) || changed;
    }
    changed = AnTog(&L, "ts.ron", i, "Denetleniyor", &rule.on) || changed;
    // Sonuc: son kosuda.
    char text[200];
    if (rule.kind == BOT_RULE_REACH) {
        const BotSeen* s = ed_bots.seen ? BotSeenAt(ed_bots.seen, BOT_SEE_RULE, rule.id, false) : NULL;
        if (!ed_bots.seen_trials) strcpy_s(text, sizeof(text), "Botlar oynayınca kaç denemede ulaşıldığı burada yazar.");
        else snprintf(text, sizeof(text), "Son koşu: %d denemenin %d tanesinde ulaşıldı%s", ed_bots.seen_trials, s ? s->trials : 0, s && s->trials ? "." : ": YOL YOK ya da çok zor.");
    } else {
        int broken = 0;
        char tail[40];
        snprintf(tail, sizeof(tail), "[%s]", rule.id);
        for (int k = 0; k < ed_bots.found_count; ++k) broken += strstr(ed_bots.found[k].message, tail) != NULL;
        snprintf(text, sizeof(text), broken ? "Son koşuda %d denemede bozuldu: Bulgular sekmesinde." : "Son koşuda bozulmadı. Önizlemede oynarken de denetlenir.", broken);
    }
    AnInfo(&L, text);
    ShRect row = AnNext(&L);
    if (AnShown(&L, row)) {
        const f32 w = (row.w - ShDp(6)) / 2;
        ShRect a = {row.x, row.y, w, row.h}, b = {row.x + w + ShDp(6), row.y, w, row.h};
        ShFieldSeen(ShId("ts.rcopy", 0), a), ShFieldSeen(ShId("ts.rdel", 0), b);
        if (LoRowButton(ShId("ts.rcopy", 0), a, "Çoğalt", false)) {
            const bool ok = EdIntentCopy(i);
            TsStatus(ok, "Kural çoğaltıldı.");
            if (ok) test_view.rule = ed_intent_count - 1;
            changed = false;
        }
        if (LoRowButton(ShId("ts.rdel", 0), b, "Sil", false)) {
            TsStatus(EdIntentDelete(i), "Kural silindi (Ctrl+Z geri getirir).");
            test_view.rule = -1;
            changed = false;
        }
    }
    test_view.form_content = L.y - inner.y;
    if (changed) TsStatus(EdIntentSet(i, &rule), "Kural yazıldı.");
    (void)t;
}
static void TsRules(ShRect r) {
    const ShTheme* t = &shu.theme;
    EdIntentsLoad();
    const f32 lh = test_view.rule >= 0 && test_view.rule < ed_intent_count ? r.h * 0.42f : r.h;
    ShRect box = {r.x, r.y, r.w, lh};
    TsPanel(box);
    ShRect add = {box.x + ShDp(6), box.y + ShDp(5), fminf(ShDp(150), box.w * 0.4f), ShDp(26)};
    ShFieldSeen(ShId("ts.rnew", 0), add);
    if (LoRowButton(ShId("ts.rnew", 0), add, "+ Kural ekle", false)) ShFieldMenuOpen(ShId("ts.rkinds", 0), add.x, add.y + add.h, ts_rule_adds, BOT_RULE_KINDS);
    ShPvLine((ShRect){add.x + add.w + ShDp(8), add.y, box.w - add.w - ShDp(20), add.h}, 12, t->dim, "Oyunda hep tutması gerekenler: botlar ve önizleme her an denetler, oyunu değiştirmez.");
    int picked = -1;
    if (ShFieldMenuPicked(ShId("ts.rkinds", 0), &picked) && picked >= 0 && picked < BOT_RULE_KINDS) {
        const int at = EdIntentNew(picked, "");
        TsStatus(at >= 0, "Kural eklendi: aşağıda doldur.");
        if (at >= 0) test_view.rule = at, test_view.form_scroll = 0;
    }
    ShRect list = {box.x + ShDp(6), box.y + ShDp(36), box.w - ShDp(12), box.h - ShDp(42)};
    if (!ed_intent_count)
        TsWrap(ShInset(list, 6), "Örnek: 'Jale teslim olmadan depodan çıkılmaz', 'Anahtar bir kez alınınca kaybolmaz', 'Son sahneye en az bir oynanışta ulaşılır'. Koşullar ekranlardakiyle aynı: oda, eşya, olay, görev, stat.", 4);
    const f32 rh = ShDp(28), step = rh + ShDp(3);
    test_view.rule_scroll = TsScroll(list, step * (f32)ed_intent_count, test_view.rule_scroll);
    for (int i = 0; i < ed_intent_count; ++i) {
        ShRect row = {list.x, list.y + step * (f32)i - test_view.rule_scroll, list.w, rh};
        if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
        const uint64_t id = ShId("ts.rule", i);
        const BotRule* rule = &ed_intents[i];
        ShFieldSeen(id, row);
        ShFillRound(row, 4, test_view.rule == i ? t->accent_soft : ShHover(row) ? t->hover : t->panel);
        ShFill((ShRect){row.x, row.y + ShDp(4), ShDp(3), row.h - ShDp(8)}, ed_intent_bad[i] ? 0xE0605A : !rule->on ? 0x7A828C : rule->warning ? 0xB7A05A : 0x5FBF77);
        char text[260];
        if (rule->title[0]) EdIntentText(rule, text, sizeof(text));
        else { // baslik yoksa kosullardan okunur cumle
            char when[96] = "", expect[96] = "(boş)";
            ShCondText(rule->when, when, sizeof(when));
            if (rule->expect[0]) ShCondText(rule->expect, expect, sizeof(expect));
            snprintf(text, sizeof(text), "%s: %s%s%s", ed_intent_kinds[rule->kind], when, when[0] ? " → " : "", expect);
        }
        ShPvLine((ShRect){row.x + ShDp(10), row.y, row.w - ShDp(14), row.h}, 13, rule->on ? t->text : t->dim, text);
        if (ed_intent_bad[i]) ShHint(row, ed_intent_why[i]);
        if (ShClick(id, row)) test_view.rule = i, test_view.form_scroll = 0;
        if (ShHover(row) && shu.in.rpressed) {
            const char* items[5] = {rule->on ? "Denetlemeyi durdur" : "Denetle", rule->warning ? "Hata say" : "Yalnız uyar", "Çoğalt", "-", "Sil"};
            test_view.rule = i;
            ShFieldMenuOpen(ShId("ts.rmenu", 0), shu.in.mx, shu.in.my, items, 5);
            shu.in.rpressed = false;
        }
    }
    picked = -1;
    if (ShFieldMenuPicked(ShId("ts.rmenu", 0), &picked) && test_view.rule >= 0 && test_view.rule < ed_intent_count) {
        BotRule rule = ed_intents[test_view.rule];
        if (picked == 0) rule.on = !rule.on;
        if (picked == 1) rule.warning = !rule.warning;
        if (picked < 2) TsStatus(EdIntentSet(test_view.rule, &rule), "Kural yazıldı.");
        if (picked == 2) TsStatus(EdIntentCopy(test_view.rule), "Kural çoğaltıldı.");
        if (picked == 4) TsStatus(EdIntentDelete(test_view.rule), "Kural silindi (Ctrl+Z geri getirir)."), test_view.rule = -1;
    }
    if (test_view.rule < 0 || test_view.rule >= ed_intent_count || lh >= r.h) return;
    ShRect form = {r.x, r.y + lh + ShDp(6), r.w, r.h - lh - ShDp(6)};
    TsPanel(form);
    TsRuleForm(form);
}
// --- Kapsama -----------------------------------------------------------------------------------------------------------
static bool TsCoverGoal(const EdCoverItem* c, char* goal, size_t cap) { // buraya varan yolu aramak icin hedef
    if (c->kind == BOT_SEE_ROOM) return snprintf(goal, cap, "ROOM.%s", c->key) < 64;
    if (c->kind == BOT_SEE_FLAG) return snprintf(goal, cap, "GAME.%s", c->key) < 64;
    if (c->kind == BOT_SEE_ITEM) return snprintf(goal, cap, "ITEM.%s>=1", c->key) < 64;
    if (c->kind == BOT_SEE_QUEST) return snprintf(goal, cap, "QUEST.%s.active", c->key) < 64;
    if (c->kind == BOT_SEE_QUEST_DONE) return snprintf(goal, cap, "QUEST.%s.done", c->key) < 64;
    return false;
}
static void TsCoverGo(const EdCoverItem* c) {
    if (c->kind == BOT_SEE_RULE) test_view.tab = TS_TAB_RULES, test_view.rule = c->line - 1;
    else if (c->asset < 0) TsStatus(EdFail("Bunun kendi ekranı yok: Senarist'in Değerler paneline ya da koda bak."), "");
    else {
        ts_go_asset = c->asset, ts_go_line = c->line;
        if (c->kind == BOT_SEE_NODE || c->kind == BOT_SEE_CHOICE || c->kind == BOT_SEE_ALT) st.cover = true; // tuvalde de gorunsun
    }
}
static void TsTimes(ShRect list) { // oda basina adim ve cizim sureleri
    const ShTheme* t = &shu.theme;
    const f32 rh = ShDp(24), name = list.w * 0.34f, col = (list.w - name) / 4;
    static const char* const heads[4] = {"adım ort.", "en uzun", "çizim ort.", "en uzun"};
    for (int k = 0; k < 4; ++k) ShPvLine((ShRect){list.x + name + col * (f32)k, list.y, col, rh}, 12, t->dim, heads[k]);
    int row = 1;
    for (int room = 0; room < BOT_HEAT_ROOMS; ++room) {
        const BotPerf* p = &ed_bots.perf[room];
        const int asset = EdBotsRoomAsset(room);
        const f32 y = list.y + rh * (f32)row;
        if (!p->steps || asset < 0 || y + rh > list.y + list.h) continue;
        ++row;
        ShPvLine((ShRect){list.x + ShDp(4), y, name - ShDp(6), rh}, 13, t->text, ShFriendlyNameOf(ed.project.entries[asset].id));
        const double ms[4] = {p->step_us / p->steps / 1000.0, p->step_max / 1000.0, p->draws ? p->draw_us / p->draws / 1000.0 : 0, p->draw_max / 1000.0};
        for (int k = 0; k < 4; ++k) {
            char text[32];
            snprintf(text, sizeof(text), ms[k] < 10 ? "%.2f ms" : "%.0f ms", ms[k]);
            const bool slow = ms[k] > (k & 1 ? 33.0 : 8.0); // ortalama adim ya da cizim bir karenin yarisi; en uzun iki kare
            ShPvLine((ShRect){list.x + name + col * (f32)k, y, col, rh}, 12, slow ? 0xE0605A : t->dim, k >= 2 && !p->draws ? "-" : text);
        }
    }
    if (row == 1) TsWrap(list, "Botlar oynayınca her odanın adım ve çizim süresi burada görünür. Kırmızı: bir karenin (16,7 ms) sınırına yaklaşıyor.", 3);
}
static void TsCover(ShRect r) {
    const ShTheme* t = &shu.theme;
    TsPanel(r);
    if (!EdCoverRefresh()) return;
    ShRect inner = ShInset(r, 8);
    if (!ed_bots.seen_trials) {
        TsWrap(inner, "Botları başlat: hangi odaya, konuşmaya, seçeneğe, eşyaya, göreve hiç ulaşılmadığı burada listelenir. Çok denemede de çıkmayan yer büyük olasılıkla erişilmezdir.", 4);
        return;
    }
    const f32 lw = fminf(ShDp(230), inner.w * 0.44f), rh = ShDp(34);
    f32 y = inner.y;
    char text[200];
    snprintf(text, sizeof(text), "%d denemede görülen", ed_bots.seen_trials);
    ShPvLine((ShRect){inner.x, y, lw, ShDp(20)}, 12, t->dim, text);
    y += ShDp(22);
    if (test_view.cover_kind < BOT_SEE_KINDS && !ed_cover_all[test_view.cover_kind]) test_view.cover_kind = 0;
    for (int k = 0; k <= BOT_SEE_KINDS; ++k) {
        if (k < BOT_SEE_KINDS && (!ed_cover_all[k] || !ed_cover_names[k][0])) continue;
        ShRect row = {inner.x, y, lw, rh};
        if (row.y + row.h > inner.y + inner.h) break;
        y += rh + ShDp(2);
        const uint64_t id = ShId("ts.ckind", k);
        ShFieldSeen(id, row);
        ShFillRound(row, 4, test_view.cover_kind == k ? t->accent_soft : ShHover(row) ? t->hover : t->panel);
        if (ShClick(id, row)) test_view.cover_kind = k, test_view.cover_scroll = 0, test_view.cover_sel = -1;
        if (k == BOT_SEE_KINDS) {
            ShPvLine((ShRect){row.x + ShDp(8), row.y, row.w - ShDp(12), row.h}, 13, t->text, "Süreler (oda başına)");
            continue;
        }
        const f32 part = (f32)ed_cover_hit[k] / (f32)ed_cover_all[k];
        snprintf(text, sizeof(text), "%d / %d", ed_cover_hit[k], ed_cover_all[k]);
        const f32 num = ShTextWidth(SH_FONT_BODY, text, 12) + ShDp(8);
        ShPvLine((ShRect){row.x + ShDp(8), row.y + ShDp(2), row.w - ShDp(14) - num, ShDp(20)}, 13, t->text, ed_cover_names[k]);
        ShTextIn(SH_FONT_BODY, (ShRect){row.x + row.w - num - ShDp(4), row.y + ShDp(2), num, ShDp(20)}, 12, t->dim, text, SH_ALIGN_RIGHT);
        ShRect bar = {row.x + ShDp(8), row.y + row.h - ShDp(9), row.w - ShDp(16), ShDp(4)};
        ShFill(bar, t->bg);
        ShFill((ShRect){bar.x, bar.y, bar.w * part, bar.h}, part >= 0.999f ? 0x5FBF77 : part > 0.5f ? t->accent : 0xC9774A);
    }
    ShRect right = {inner.x + lw + ShDp(10), inner.y, inner.w - lw - ShDp(10), inner.h};
    if (test_view.cover_kind == BOT_SEE_KINDS) {
        TsTimes(right);
        return;
    }
    (void)ShFieldToggle(ShId("ts.call", 0), (ShRect){right.x, right.y, right.w, ShDp(22)}, "Görülenleri de göster", &test_view.cover_all);
    static int shown[ED_COVER_LIMIT];
    int n = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ed_cover_count; ++i)
            if (ed_cover[i].kind == test_view.cover_kind && !ed_cover[i].trials == !pass && (!pass || test_view.cover_all)) shown[n++] = i;
    ShRect list = {right.x, right.y + ShDp(26), right.w, right.h - ShDp(26 + 34)};
    if (!n) TsWrap(list, "Hepsi görüldü.", 1);
    const f32 lh = ShDp(24), step = lh + ShDp(2);
    test_view.cover_scroll = TsScroll(list, step * (f32)n, test_view.cover_scroll);
    for (int k = (int)(test_view.cover_scroll / step); k < n; ++k) {
        const EdCoverItem* c = &ed_cover[shown[k]];
        ShRect row = {list.x, list.y + step * (f32)k - test_view.cover_scroll, list.w, lh};
        if (row.y < list.y - 0.5f) continue;
        if (row.y + row.h > list.y + list.h + 0.5f) break;
        const uint64_t id = ShId("ts.cover", shown[k]);
        ShFieldSeen(id, row);
        ShFillRound(row, 4, test_view.cover_sel == shown[k] ? t->accent_soft : ShHover(row) ? t->hover : t->panel);
        if (c->trials) snprintf(text, sizeof(text), "%d deneme", c->trials);
        else strcpy_s(text, sizeof(text), "hiç");
        const f32 num = ShTextWidth(SH_FONT_BODY, text, 12) + ShDp(10);
        ShPvLine((ShRect){row.x + ShDp(8), row.y, row.w - num - ShDp(12), row.h}, 13, t->text, c->label);
        ShTextIn(SH_FONT_BODY, (ShRect){row.x + row.w - num - ShDp(2), row.y, num, row.h}, 12, c->trials ? t->dim : 0xE0605A, text, SH_ALIGN_RIGHT);
        if (ShClick(id, row)) test_view.cover_sel = shown[k];
        if (shu.in.double_click && ShHover(row)) TsCoverGo(c);
        if (ShHover(row) && shu.in.rpressed) {
            char goal[96];
            const char* items[2] = {"Yerine git", TsCoverGoal(c, goal, sizeof(goal)) ? "Botların hedefi yap" : "!Botların hedefi yap"};
            test_view.cover_sel = shown[k];
            ShFieldMenuOpen(ShId("ts.cmenu2", 0), shu.in.mx, shu.in.my, items, 2);
            shu.in.rpressed = false;
        }
    }
    const bool have = test_view.cover_sel >= 0 && test_view.cover_sel < ed_cover_count && ed_cover[test_view.cover_sel].kind == test_view.cover_kind;
    int act = -1, picked = -1;
    if (ShFieldMenuPicked(ShId("ts.cmenu2", 0), &picked)) act = picked;
    if (have) {
        const f32 w = (right.w - ShDp(6)) / 2;
        ShRect a = {right.x, right.y + right.h - ShDp(28), w, ShDp(26)}, b = {right.x + w + ShDp(6), a.y, w, a.h};
        char goal[96];
        ShFieldSeen(ShId("ts.cgo", 0), a), ShFieldSeen(ShId("ts.cgoal", 0), b);
        if (LoRowButton(ShId("ts.cgo", 0), a, "Yerine git", false)) act = 0;
        if (TsCoverGoal(&ed_cover[test_view.cover_sel], goal, sizeof(goal)) && LoRowButton(ShId("ts.cgoal", 0), b, "Botların hedefi yap", false)) act = 1;
    }
    if (!have || act < 0) return;
    const EdCoverItem* c = &ed_cover[test_view.cover_sel];
    if (act == 0) TsCoverGo(c);
    char goal[96];
    if (act == 1 && TsCoverGoal(c, goal, sizeof(goal))) {
        strcpy_s(ed_bots.goal, sizeof(ed_bots.goal), goal);
        TsStatus(true, "Hedef seçildi: Botları başlat, varan olursa yolu Rota sekmesinde.");
    }
}
// --- Rota --------------------------------------------------------------------------------------------------------------
static void TsRoute(ShRect r) {
    const ShTheme* t = &shu.theme;
    TsPanel(r);
    ShRect inner = ShInset(r, 8);
    const EdBotRoute* best = &ed_bots.route;
    if (!best->count) {
        TsWrap(inner, ed_bots.goal[0] && ed_bots.seen_trials && !ed_bots.running ? "Hiçbir bot hedefe varamadı: süreyi ya da deneme sayısını artır; yine olmuyorsa yol kapalı olabilir (Sorunlar'a bak)."
                                                                                 : "Solda bir Hedef seç (şu odadayken, görev bitti ...) ve botları başlat: en hızlı varan botun yolu burada çizilir.", 4);
        return;
    }
    char text[260], goal[128];
    ShCondText(best->goal, goal, sizeof(goal));
    snprintf(text, sizeof(text), "%.1f sn · %s · tohum %llu · hedef: %s", (double)best->steps / 60.0, ShBotName(best->style), (unsigned long long)best->seed, goal);
    ShPvLine((ShRect){inner.x, inner.y, inner.w, ShDp(20)}, 13, t->text, text);
    // Gecilen odalar sirayla.
    int rooms[MAG_KIT_ROOMS], n = 0;
    for (int i = 0; i < best->count && n < MAG_KIT_ROOMS; ++i)
        if (best->point[i].room >= 0 && (!n || rooms[n - 1] != best->point[i].room)) rooms[n++] = best->point[i].room;
    if (test_view.route_room < 0 || test_view.route_room >= n) test_view.route_room = 0;
    f32 x = inner.x, y = inner.y + ShDp(24);
    for (int i = 0; i < n; ++i) {
        const int asset = EdBotsRoomAsset(rooms[i]);
        snprintf(text, sizeof(text), "%d. %s", i + 1, asset >= 0 ? ShFriendlyNameOf(ed.project.entries[asset].id) : "?");
        const f32 w = ShTextWidth(SH_FONT_BODY, text, 13) + ShDp(18);
        if (x + w > inner.x + inner.w) x = inner.x, y += ShDp(27);
        if (y > inner.y + inner.h * 0.35f) break;
        ShRect b = {x, y, fminf(w, inner.w), ShDp(24)};
        ShFieldSeen(ShId("ts.rroomtab", i), b);
        if (LoRowButton(ShId("ts.rroomtab", i), b, text, test_view.route_room == i)) test_view.route_room = i;
        x += w + ShDp(4);
    }
    y += ShDp(30);
    ShRect map = {inner.x, y, inner.w, inner.y + inner.h - y - ShDp(34)};
    if (map.h > ShDp(40) && n) (void)TsHeatDraw(map, rooms[test_view.route_room], true, NULL);
    const f32 w = (inner.w - ShDp(6)) / 2;
    ShRect a = {inner.x, inner.y + inner.h - ShDp(28), w, ShDp(26)}, b = {inner.x + w + ShDp(6), a.y, w, a.h};
    ShFieldSeen(ShId("ts.routeplay", 0), a), ShFieldSeen(ShId("ts.routelevel", 0), b);
    if (LoRowButton(ShId("ts.routeplay", 0), a, "▶ Bu yolu önizlemede izle", false))
        TsStatus(ShPvBotStart(best->seed, best->style, ed_bots.profile, best->goal, 0), "En hızlı bot önizlemede oynuyor.");
    if (LoRowButton(ShId("ts.routelevel", 0), b, "Odayı seviyede aç", false) && n) test_view.go_level = EdBotsRoomAsset(rooms[test_view.route_room]), lv.mode = LV_MODE_OBJECTS;
}
