// Test rolu ekrani (Asama 25.8; Eksikler 13'te 28.5 ve 28.6 ile genisledi). Solda bot ayarlari (kisilik, hedef, deneme, sure,
// cekirdek, ilk tohum, ayar profili), Baslat/Durdur, Onizlemede izle, ilerleme; gerileme testleri; oyuncu kayitlari.
// Sagda bes sekme: Bulgular (son kosu + isi haritasi), Hatalar (Hata Merkezi: tests/issues.mag; durum, not, yeniden dene),
// Kurallar (tests/rules.mag: oyunda her zaman tutmasi gerekenler), Kapsama (neyin hic gorulmedigi, oda basina sure),
// Rota (hedefe en hizli varan botun yolu), Dunya (oyunun butun degerleri, son degisimleri ve nedeni; world_panel.c). Modeller: editor_bots.c, editor_issues.c, editor_intent.c, editor_cover.c.
enum { TS_TAB_FINDS, TS_TAB_ISSUES, TS_TAB_RULES, TS_TAB_COVER, TS_TAB_ROUTE, TS_TAB_WORLD, TS_TABS };
static struct {
    int trials, seconds, workers, seed, sel, heat_room, reg_sel, go_level;
    f32 left_scroll, left_content, find_scroll;
    char status[240];
    int tab, issue, rule, cover_kind, cover_sel, route_room;
    bool issues_all, cover_all, cover_open;
    f32 issue_scroll, rule_scroll, form_scroll, form_content, cover_scroll;
} test_view = {40, 60, 4, 1, -1, -1, -1, -1, .issue = -1, .rule = -1, .cover_sel = -1, .route_room = -1};
static int ts_go_asset = -1, ts_go_line; // kapsama: goruleni kendi ekraninda ac (shell.c)
// Sigarsa tek satir kirpilir (dar panelde tasma olmaz).
static void TsWrap(ShRect r, const char* text, int lines) {
    if (ShWrapLines(SH_FONT_BODY, r.w, 12, text) <= lines && ShLineHeight(12) * (f32)lines <= r.h + 1)
        ShTextWrap(SH_FONT_BODY, r, 12, shu.theme.dim, text, lines);
    else
        ShPvLine((ShRect){r.x, r.y, r.w, ShDp(20)}, 12, shu.theme.dim, text);
}
static void TsStatus(bool ok, const char* text) { strncpy_s(test_view.status, sizeof(test_view.status), ok ? text : ed.error, _TRUNCATE); }
// Bulgunun anini onizlemede gosterir: ayni bot (kisilik, hedef, ayar profili, tohum) oyunu o adima kadar oynar ve durur. Uzun
// denemede sarma onizleme zamanlayicisinda surer (editor donmaz).
static bool TsReplay(const EdBotFinding* f) {
    if (!f->steps) return EdFail("Bu kaydın yeniden oynatılacak tohumu yok (oynarken ya da oyuncu kaydından geldi).");
    if (!ShPvBotStart(f->seed, f->style, f->profile, f->goal, f->step + 1)) return false;
    ShPvBotRush(4000);
    return true;
}
// Seviyede goster (27.6): bulgunun anini onizlemede acar, sonra Seviye Tasarimcisi o odada, oyuncunun yerine en yakin
// nesneyi secili ve isi haritasini acik getirir.
static void TsExport(const EdBotFinding* f); // yapay zeka icin paket
static int ts_goto_level = -1;
static bool TsShowInLevel(const EdBotFinding* f) {
    if (!f->steps && !f->room[0]) return EdFail("Bu kaydın odası bilinmiyor.");
    if (!f->steps) { // yalniz odasi belli (cokme, onizlemede bozulan kural)
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", f->room);
        ts_goto_level = EdFindAsset(ref);
        lv.mode = LV_MODE_OBJECTS;
        return ts_goto_level >= 0 || EdFail("Oda projede yok.");
    }
    if (!TsReplay(f)) return false;
    if (sh_pv.bot) return EdFail("Oyun o ana sarılıyor: durunca yeniden dene.");
    int ordinal = MAG_ROOM_BASE - mag_room_id, asset = -1, k = 0;
    for (int i = 0; i < ed.project.count && asset < 0; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && k++ == ordinal) asset = i;
    if (asset < 0) return EdFail("Bulgunun odası bulunamadı.");
    lo.focus_want = true;
    lo.focus_room = asset;
    lo.focus_x = mag_player.x + mag_player.width * 0.5f;
    lo.focus_y = mag_player.y + mag_player.height;
    ts_goto_level = asset; // kabuk (shell.c) rolu degistirir
    lv.mode = LV_MODE_OBJECTS;
    return true;
}
static const char* TsKind(const char* kind) { // bulgu turu ekranda
    static const char* const names[][2] = {{"stuck", "Takılma"}, {"modal", "Kapanmayan pencere"}, {"error", "Oyun hatası"}, {"expect", "Oyun kuralı"},
                                           {"rule", "Test kuralı"}, {"warning", "Uyarı"}, {"save", "Kayıt"}, {"crash", "Çökme"}, {"hang", "Donma"}};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        if (!strcmp(kind, names[i][0])) return names[i][1];
    return kind;
}
static u32 TsKindColor(const char* kind) { return !strcmp(kind, "crash") || !strcmp(kind, "hang") ? 0xD05A5A : !strcmp(kind, "warning") ? 0xB7A05A : 0xC9774A; }
static const char* TsSay(const char* kind, const char* message) { // okunur ileti; test kuralinin kimligi ([kural_1]) yazilmaz
    static char out[520];
    strncpy_s(out, sizeof(out), EdExplained(message), _TRUNCATE);
    char* tail = !strcmp(kind, "rule") ? strrchr(out, '[') : NULL;
    if (tail && tail > out && strchr(tail, ']')) {
        while (tail > out && tail[-1] == ' ') --tail;
        *tail = 0;
    }
    return out;
}
static void TsLeft(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect inner = ShInset(r, 8);
    if (ShHover(inner) && shu.in.wheel) test_view.left_scroll -= shu.in.wheel * ShDp(60);
    if (test_view.left_scroll > test_view.left_content - inner.h) test_view.left_scroll = test_view.left_content - inner.h;
    if (test_view.left_scroll < 0) test_view.left_scroll = 0;
    AnRows L = {inner, inner.y, ShDp(26), test_view.left_scroll};
    AnHead(&L, "BOTLAR");
    bool idle = !ed_bots.running;
    if (idle) {
        static const char* const styles[BOT_STYLES + 1] = {"Hepsi (her tohum başka)", "Karışık: rastgele gezer", "Keşifçi: görülmemiş yere gider", "Tamamlayıcı: her şeyi kullanır",
                                                           "Hızlı: koşar, konuşma geçer", "Dövüşçü: düşman arar", "Kaotik: rastgele tuşlar"};
        int style = -1;
        if (AnPick(&L, "ts.style", 0, "Kişilik", ed_bots.style >= 0 ? sh_bot_names[ed_bots.style] : "Hepsi", styles, BOT_STYLES + 1, &style) && style >= 0) ed_bots.style = style - 1;
        AnHint(&L, "Botun oynama biçimi. Hepsi: tohumlar altı kişiliğe sırayla dağılır.");
        (void)AnCond(&L, "ts.goal", 0, "Hedef", ed_bots.goal, sizeof(ed_bots.goal));
        AnHint(&L, "Bot buna ulaşınca deneme biter; en hızlı varan yol Rota sekmesinde.");
        AnNum(&L, "ts.trials", 0, "Deneme", &test_view.trials, 1, 5000, 10);
        AnNum(&L, "ts.secs", 0, "Süre (sn)", &test_view.seconds, 5, 3600, 10);
        AnNum(&L, "ts.workers", 0, "Çekirdek", &test_view.workers, 1, ED_BOT_LANES, 1);
        AnNum(&L, "ts.seed", 0, "İlk tohum", &test_view.seed, 1, 1000000, 1);
        static const char* items[32];
        static char refs[32][72];
        int n = 0, picked = -1;
        items[n++] = "(oyunun ayarları)";
        for (int a = 0; a < ed.project.count && n < 32; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_SETTINGS) snprintf(refs[n], 72, "@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
        if (AnPick(&L, "ts.profile", 0, "Ayar profili", ed_bots.profile[0] ? ed_bots.profile : items[0], items, n, &picked) && picked >= 0)
            strcpy_s(ed_bots.profile, sizeof(ed_bots.profile), picked ? items[picked] : "");
        AnTog(&L, "ts.edges", 0, "Uç durumlarla", &ed_bots.edges);
        AnHint(&L, "Oyun zor yerden başlar: can 1, boş ya da dolu çanta, bütün bayraklar açık, rastgele değer, rastgele oda, arada kaydet-yükle.");
        AnTog(&L, "ts.draw", 0, "Çizimi de dene", &ed_bots.draw);
        AnHint(&L, "İki saniyede bir kare çizilir: çizim hatası ve çizim süresi de ölçülür.");
        if (AnBtn(&L, "ts.start", 0, "▶ Botları başlat", false)) {
            char profile[72];
            strcpy_s(profile, sizeof(profile), ed_bots.profile);
            bool ok = EdBotsStart(test_view.trials, test_view.seconds, test_view.workers, (uint64_t)test_view.seed, profile);
            test_view.sel = -1;
            TsStatus(ok, "Botlar başladı.");
        }
        if (AnBtn(&L, "ts.watch", 0, sh_pv.bot && !sh_pv.bot_until ? "■ İzlenen botu durdur" : "▶ Önizlemede izle", sh_pv.bot)) {
            if (sh_pv.bot) ShPvBotEnd(), TsStatus(true, "Bot bıraktı: önizlemede buradan sen oyna.");
            else TsStatus(ShPvBotStart((uint64_t)test_view.seed, EdBotCodeOf(ed_bots.style, (uint64_t)test_view.seed, ed_bots.edges), ed_bots.profile, ed_bots.goal, 0), "Bot önizlemede oynuyor (ilk tohum).");
        }
        AnHint(&L, "Tek bot gözünün önünde oynar: ilk tohumla, seçili kişilikle.");
    } else if (AnBtn(&L, "ts.stop", 0, "■ Durdur", true)) {
        EdBotsStop();
        TsStatus(true, "Durduruldu.");
    }
    // Ilerleme.
    int total = ed_bots.regression ? ed_bots.seed_count : ed_bots.trials;
    ShRect bar = AnNext(&L);
    if (AnShown(&L, bar)) {
        ShFillRound(bar, 4, t->bg);
        f32 k = total > 0 ? fminf(1.0f, (f32)ed_bots.done / (f32)total) : 0;
        if (k > 0) ShFillRound((ShRect){bar.x, bar.y, bar.w * k, bar.h}, 4, ShMix(t->bg, ed_bots.found_count ? 0xC9774A : t->accent, 0.4f)); // yazi her dolulukta okunur
        char text[96];
        snprintf(text, sizeof(text), "%d / %d deneme", ed_bots.done, total);
        ShPvLine((ShRect){bar.x + ShDp(8), bar.y, bar.w - ShDp(16), bar.h}, 12, t->text, text);
    }
    char line[200];
    double game_s = (double)ed_bots.played / 60.0, wall = ed_bots.started ? (double)(GetTickCount64() - ed_bots.started) / 1000.0 : 0;
    snprintf(line, sizeof(line), "Bulgu %d · çökme %d · oyun %.1f dk", ed_bots.found_count, ed_bots.crashes, game_s / 60.0);
    AnInfo(&L, line);
    if (ed_bots.played && wall > 0.5) {
        snprintf(line, sizeof(line), "Hız: gerçek zamanın %.0f katı (%d çekirdek)", game_s / wall, ed_bots.lanes);
        AnInfo(&L, line);
    }
    if (ed_bots.goals) {
        snprintf(line, sizeof(line), "Hedefe varan: %d deneme · en hızlı %.1f sn", ed_bots.goals, (double)ed_bots.route.steps / 60.0);
        AnInfo(&L, line);
    }
    if (ed_bots.status[0]) AnInfo(&L, ed_bots.status);
    // Gerileme testleri.
    AnHead(&L, "GERİLEME TESTLERİ");
    static EdBotFinding reg[ED_BOT_FINDS];
    int rn = EdBotRegressionLoad(reg, ED_BOT_FINDS);
    if (!rn) AnInfo(&L, "Bulguyu '+ Teste ekle' ile kaydet; sonra burada yeniden dene.");
    else if (idle && AnBtn(&L, "ts.regrun", 0, "▶ Hepsini dene", false)) TsStatus(EdBotRegressionRun(), "Gerileme testleri oynanıyor...");
    for (int i = 0; i < rn; ++i) {
        int result = 0;
        if (ed_bots.regression)
            for (int k = 0; k < ed_bots.seed_count; ++k)
                if (ed_bots.seeds[k] == reg[i].seed && ed_bots.seed_style[k] == reg[i].style) result = ed_bots.seed_result[k];
        snprintf(line, sizeof(line), "%s %s · tohum %llu · %.140s", result == 1 ? "✓" : result == 2 ? "✗" : "·", TsKind(reg[i].kind), (unsigned long long)reg[i].seed,
                 TsSay(reg[i].kind, reg[i].message));
        if (AnBtn(&L, "ts.reg", i, line, test_view.reg_sel == i)) test_view.reg_sel = i;
        if (test_view.reg_sel == i && idle) {
            ShRect row = AnNext(&L);
            if (AnShown(&L, row)) {
                f32 w = (row.w - ShDp(6)) / 2;
                ShRect a = {row.x, row.y, w, row.h}, b = {row.x + w + ShDp(6), row.y, w, row.h};
                ShFieldSeen(ShId("ts.regplay", 0), a);
                ShFieldSeen(ShId("ts.regdel", 0), b);
                if (LoRowButton(ShId("ts.regplay", 0), a, "Önizlemede oyna", false)) {
                    EdBotFinding whole = reg[i];
                    whole.step = whole.steps - 1;
                    TsStatus(TsReplay(&whole), "Önizlemede oynandı.");
                }
                if (LoRowButton(ShId("ts.regdel", 0), b, "Testlerden çıkar", false)) {
                    TsStatus(EdBotRegressionRemove(reg[i].seed, reg[i].style), "Çıkarıldı.");
                    test_view.reg_sel = -1;
                }
            }
        }
    }
    // 23.3b: oyuncu test kayitlari (oyun 'playtest true' ile yazar; .magtest dosyasini editore birak).
    AnHead(&L, "OYUNCU KAYITLARI");
    int sessions = EdPlaytestLoad(false);
    {
        char now[16] = "";
        bool on = EdSettingValue("playtest", now, sizeof(now)) && !strcmp(now, "true");
        if (AnBtn(&L, "ts.record", 0, on ? "✓ Paketlenen oyun oyuncuyu kaydeder" : "Oyuncu kaydını aç", on))
            TsStatus(EdSetSettingKey("playtest", on ? NULL : "true"), on ? "Oyuncu kaydı kapandı." : "Oyuncu kaydı açık: paketlenen oyun yanına playtest klasörü yazar.");
    }
    if (!sessions)
        AnInfo(&L, "Oyunu oynayanların playtest klasörünü (ya da çökme raporu klasörünü) buraya bırak.");
    else {
        static EdPlayRoom rooms[MAG_KIT_ROOMS];
        int n = EdPlaytestRooms(rooms, MAG_KIT_ROOMS), sum[ED_PT_KINDS] = {0};
        for (int i = 0; i < n; ++i)
            for (int k = 0; k < ED_PT_KINDS; ++k) sum[k] += rooms[i].count[k];
        snprintf(line, sizeof(line), "%d oturum · %d ölüm · %d takılma · %d bırakma%s", sessions, sum[ED_PT_DEATH], sum[ED_PT_STUCK], sum[ED_PT_QUIT],
                 sum[ED_PT_CRASH] ? " · ÇÖKME VAR" : "");
        AnInfo(&L, line);
        for (int i = 0; i < n && i < 8; ++i) {
            char name[96];
            ShFriendlyName(ed.project.entries[rooms[i].asset].id, name, sizeof(name));
            char crash[32] = "";
            if (rooms[i].count[ED_PT_CRASH]) snprintf(crash, sizeof(crash), "ÇÖKME %d · ", rooms[i].count[ED_PT_CRASH]);
            snprintf(line, sizeof(line), "%s · %sölüm %d · takılma %d · bırakma %d · %d sn", name, crash, rooms[i].count[ED_PT_DEATH],
                     rooms[i].count[ED_PT_STUCK], rooms[i].count[ED_PT_QUIT], rooms[i].count[ED_PT_POS]);
            if (AnBtn(&L, "ts.play", i, line, false)) { // seviyede: odanin sorun yeri, isaretler acik
                f32 x = 0, y = 0;
                lo.focus_want = EdPlaytestHot(rooms[i].asset, &x, &y);
                lo.focus_room = rooms[i].asset;
                lo.focus_x = x, lo.focus_y = y;
                ts_goto_level = rooms[i].asset;
                lv.mode = LV_MODE_OBJECTS;
                lo.heat = true, lo.heat_room = -1;
                TsStatus(true, "Oyuncu kayıtları seviyede: kırmızı ölüm, sarı takılma, mavi bırakma, mor çökme.");
            }
        }
    }
    test_view.left_content = L.y - inner.y;
}
static void TsFindings(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShPvLine((ShRect){r.x + ShDp(10), r.y + ShDp(4), r.w - ShDp(20), ShDp(22)}, 12, t->dim, "SON KOŞUNUN BULGULARI");
    ShRect list = {r.x + ShDp(6), r.y + ShDp(28), r.w - ShDp(12), r.h - ShDp(28 + 40)};
    if (ShHover(list) && shu.in.wheel) test_view.find_scroll -= shu.in.wheel * ShDp(60);
    f32 rh = ShDp(26), total = (f32)ed_bots.found_count * (rh + ShDp(2));
    if (test_view.find_scroll > total - list.h) test_view.find_scroll = total - list.h;
    if (test_view.find_scroll < 0) test_view.find_scroll = 0;
    if (!ed_bots.found_count)
        TsWrap(ShInset(list, 6),
                   ed_bots.done ? "Bulgu yok: botlar takılmadı, hata ya da kural ihlali görmedi." : "Botları başlat: oyunu oynayıp takılma, hata, bozulan kural, donma ve çökme ararlar.", 3);
    for (int i = 0; i < ed_bots.found_count; ++i) {
        ShRect row = {list.x, list.y + (f32)i * (rh + ShDp(2)) - test_view.find_scroll, list.w, rh};
        if (row.y < list.y || row.y + row.h > list.y + list.h) continue;
        const EdBotFinding* f = &ed_bots.found[i];
        char text[300];
        snprintf(text, sizeof(text), "%s · %.1f sn · %s %llu · %.200s", TsKind(f->kind), (double)f->step / 60.0, ShBotName(f->style), (unsigned long long)f->seed,
                 TsSay(f->kind, f->message));
        ShFieldSeen(ShId("ts.find", i), row);
        ShFillRound(row, 4, test_view.sel == i ? StMix(t->accent, t->panel, 0.7f) : ShHover(row) ? t->hover : t->panel);
        ShFill((ShRect){row.x, row.y + ShDp(4), ShDp(3), row.h - ShDp(8)}, TsKindColor(f->kind));
        ShPvLine((ShRect){row.x + ShDp(8), row.y, row.w - ShDp(12), row.h}, 12, t->text, text);
        ShHint(row, TsSay(f->kind, f->message));
        if (ShClick(ShId("ts.find", i), row)) test_view.sel = i;
        if (ShHover(row) && shu.in.rpressed) { // 27.5c sag tik: bulguyla yapilabilenler
            static const char* items[4] = {"▶ Önizlemede aç", "Seviyede göster", "+ Teste ekle (gerileme)", "Yapay zekâ için paketle…"};
            test_view.sel = i;
            ShFieldMenuOpen(ShId("ts.cmenu", 0), shu.in.mx, shu.in.my, items, 4);
            shu.in.rpressed = false;
        }
    }
    {
        int picked = -1;
        if (ShFieldMenuPicked(ShId("ts.cmenu", 0), &picked) && test_view.sel >= 0 && test_view.sel < ed_bots.found_count) {
            const EdBotFinding* f = &ed_bots.found[test_view.sel];
            if (picked == 0) TsStatus(TsReplay(f), "Bulgunun anı önizlemede.");
            if (picked == 1) TsStatus(TsShowInLevel(f), "Bulgunun yeri Seviye Tasarımcısında.");
            if (picked == 2) TsStatus(EdBotRegressionAdd(f), "Gerileme testine eklendi (tests/bots.mag).");
            if (picked == 3) TsExport(f);
        }
    }
    if (test_view.sel >= 0 && test_view.sel < ed_bots.found_count) {
        const EdBotFinding* f = &ed_bots.found[test_view.sel];
        f32 y = r.y + r.h - ShDp(34), w = fminf(ShDp(180), (r.w - ShDp(30)) / 3);
        ShRect a = {r.x + ShDp(8), y, w, ShDp(28)}, b = {a.x + w + ShDp(6), y, w, ShDp(28)}, c = {b.x + w + ShDp(6), y, w, ShDp(28)};
        ShFieldSeen(ShId("ts.replay", 0), a);
        ShFieldSeen(ShId("ts.addreg", 0), b);
        if (LoRowButton(ShId("ts.level", 0), c, "Seviyede göster", false))
            TsStatus(TsShowInLevel(f), "Bulgunun yeri Seviye Tasarımcısında.");
        if (ShButton(ShId("ts.replay", 0), a, "▶ Önizlemede aç", SH_BUTTON_PRIMARY)) TsStatus(TsReplay(f), "Bulgunun anı önizlemede.");
        if (LoRowButton(ShId("ts.addreg", 0), b, "+ Teste ekle", false)) TsStatus(EdBotRegressionAdd(f), "Gerileme testine eklendi (tests/bots.mag).");
    }
}
// Bulgunun ani onizlemede oynatilir, durunca paket hazirlanir (shell_export.c bekler).
static void TsExport(const EdBotFinding* f) {
    const bool played = f->steps && TsReplay(f);
    EdExportFinding(f, TsKind(f->kind));
    ed_export.wait = played;
}
// Odanin boyu (dosyadan; ed_revision ile yenilenir): rota isi haritasiz da cizilebilsin.
static void TsRoomSize(int ordinal, int* w, int* h) {
    static unsigned revision;
    static int of = -1, rw, rh;
    if (of != ordinal || revision != ed_revision) {
        of = ordinal, revision = ed_revision, rw = 800, rh = 600;
        char* text = malloc(ED_TEXT_BYTES);
        const int asset = EdBotsRoomAsset(ordinal);
        if (text && asset >= 0 && EdRoomText(asset, text, ED_TEXT_BYTES))
            for (const char* p = text; p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
                if (sscanf_s(p, "room %d %d", &rw, &rh) == 2) break;
        free(text);
        if (rw < 16) rw = 16;
        if (rh < 16) rh = 16;
    }
    *w = rw, *h = rh;
}
// Odanin isi haritasi (varsa) ve istenirse en iyi rotanin bu odadaki cizgisi. Donus: en kalabalik hucre; seen: gezilen yuzde.
static u32 TsHeatDraw(ShRect area, int k, bool route, double* seen) {
    int rw, rh, cell = BOT_HEAT_CELL;
    TsRoomSize(k, &rw, &rh);
    while (rw > cell * BOT_HEAT_W || rh > cell * BOT_HEAT_H) cell *= 2;
    const int w = ed_bots.heat_w[k] ? ed_bots.heat_w[k] : (rw + cell - 1) / cell, h = ed_bots.heat_h[k] ? ed_bots.heat_h[k] : (rh + cell - 1) / cell;
    const u32* g = &ed_bots.heat[k * BOT_HEAT_W * BOT_HEAT_H];
    u32 peak = 1;
    int walked = 0;
    for (int c = 0; ed_bots.heat_w[k] && c < w * h; ++c) peak = g[c] > peak ? g[c] : peak, walked += g[c] > 0;
    if (seen) *seen = (double)walked * 100.0 / (double)(w * h);
    const f32 px = fminf(area.w / (f32)w, area.h / (f32)h), ox = area.x + (area.w - px * (f32)w) * 0.5f, oy = area.y + (area.h - px * (f32)h) * 0.5f;
    if (px <= 0) return peak;
    const f32 body = fmaxf(1, px - (px > 4 ? 1 : 0));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            u32 color = EdBotsHeatColor(ed_bots.heat_w[k] ? g[y * w + x] : 0, peak);
            if (route) color = ((color >> 1) & 0x7F7F7F) + 0x101214; // rota onde
            ShFill((ShRect){ox + (f32)x * px, oy + (f32)y * px, body, body}, color);
        }
    if (!route) return peak;
    const EdBotRoute* best = &ed_bots.route;
    const f32 scale = px / (f32)cell, dot = fmaxf(2, ShDp(2.5f));
    int first = -1, last = -1;
    for (int i = 0; i < best->count; ++i) {
        if (best->point[i].room != k) continue;
        const f32 x1 = ox + (f32)best->point[i].x * scale, y1 = oy + (f32)best->point[i].y * scale;
        if (first < 0) first = i;
        if (last >= 0 && last == i - 1) {
            const f32 x0 = ox + (f32)best->point[last].x * scale, y0 = oy + (f32)best->point[last].y * scale;
            const int n = 1 + (int)(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) / dot);
            for (int s = 0; s <= n; ++s)
                ShFill((ShRect){x0 + (x1 - x0) * (f32)s / (f32)n - dot * 0.5f, y0 + (y1 - y0) * (f32)s / (f32)n - dot * 0.5f, dot, dot}, 0xF2C94C);
        }
        last = i;
    }
    for (int e = 0; e < 2; ++e) { // giris yesil, cikis kirmizi
        const int i = e ? last : first;
        if (i < 0) continue;
        const f32 size = ShDp(8), x = ox + (f32)best->point[i].x * scale, y = oy + (f32)best->point[i].y * scale;
        ShFillRound((ShRect){x - size * 0.5f, y - size * 0.5f, size, size}, size * 0.5f, e ? 0xE0605A : 0x5FBF77);
    }
    return peak;
}
static void TsHeat(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    static const char* items[BOT_HEAT_ROOMS];
    static char refs[BOT_HEAT_ROOMS][80];
    static int rooms[BOT_HEAT_ROOMS];
    int n = 0;
    for (int k = 0; k < BOT_HEAT_ROOMS; ++k)
        if (ed_bots.heat_w[k] && EdBotsRoomAsset(k) >= 0) {
            snprintf(refs[n], sizeof(refs[0]), "@%s", ed.project.entries[EdBotsRoomAsset(k)].id); // listede yazilan adiyla
            rooms[n] = k, items[n] = refs[n], ++n;
        }
    ShPvLine((ShRect){r.x + ShDp(10), r.y + ShDp(4), fminf(ShDp(118), r.w - ShDp(14)), ShDp(22)}, 12, t->dim, "ISI HARİTASI");
    if (!n) {
        TsWrap(ShInset((ShRect){r.x, r.y + ShDp(26), r.w, r.h - ShDp(26)}, 8), "Botlar bitince odalarda nerede dolaştıkları burada görünür.", 2);
        return;
    }
    int at = 0;
    for (int i = 0; i < n; ++i)
        if (rooms[i] == test_view.heat_room) at = i;
    test_view.heat_room = rooms[at];
    int picked = -1;
    if (ShFieldChoice(ShId("ts.room", 0), (ShRect){r.x + ShDp(130), r.y + ShDp(3), ShDp(170), ShDp(24)}, "", items[at], items, n, &picked) && picked >= 0)
        test_view.heat_room = rooms[picked];
    ShRect go = {r.x + ShDp(306), r.y + ShDp(3), fminf(ShDp(190), r.w - ShDp(312)), ShDp(24)};
    ShFieldSeen(ShId("ts.golevel", 0), go);
    if (go.w > ShDp(60) && LoRowButton(ShId("ts.golevel", 0), go, "Seviye ekranında göster", false)) {
        test_view.go_level = EdBotsRoomAsset(test_view.heat_room); // kabuk seviye rolune gecer (shell.c)
        lv.mode = LV_MODE_OBJECTS, lo.heat = true, lo.heat_room = -1;
    }
    double seen = 0;
    const u32 peak = TsHeatDraw((ShRect){r.x + ShDp(8), r.y + ShDp(32), r.w - ShDp(16), r.h - ShDp(56)}, test_view.heat_room, false, &seen);
    char text[120];
    snprintf(text, sizeof(text), "Gezilen alan %%%.0f · en kalabalık hücre %u adım", seen, peak);
    ShPvLine((ShRect){r.x + ShDp(10), r.y + r.h - ShDp(22), r.w - ShDp(20), ShDp(20)}, 12, t->dim, text);
    (void)selected;
}
static f32 TsScroll(ShRect list, f32 total, f32 at) { // tekerlek ve sinir
    if (ShHover(list) && shu.in.wheel) at -= shu.in.wheel * ShDp(60);
    if (at > total - list.h) at = total - list.h;
    return at < 0 ? 0 : at;
}
#include "test_tabs.c"
static void TsScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    (void)EdBotsPoll();
    (void)EdBotsLoad();
    EdIntentsLoad();
    f32 h = ShDp(22);
    if (!ed_bots.running && !strcmp(test_view.status, "Botlar başladı.")) test_view.status[0] = 0; // sonuc solda
    ShPvLine((ShRect){r.x, r.y, r.w, h}, 12, test_view.status[0] ? 0xE5C07B : t->dim,
             test_view.status[0] ? test_view.status : "Botlar oyunu oyuncu gibi oynar; takılma, hata, bozulan kural, donma ve çökme bulgu olur.");
    f32 top = r.y + h + ShDp(6), lw = fmaxf(ShDp(290), r.w * 0.34f);
    lw = ShInnerSplit(6, (ShRect){r.x, top, r.w, r.y + r.h - top}, lw, ShDp(8), false); // kenardan surukle
    TsLeft((ShRect){r.x, top, lw, r.y + r.h - top});
    ShRect right = {r.x + lw + ShDp(8), top, r.w - lw - ShDp(8), r.y + r.h - top};
    char names[TS_TABS][32] = {"Bulgular", "Hatalar", "Kurallar", "Kapsama", "Rota", "Dünya"};
    const int waiting = EdIssuesOpen();
    if (ed_bots.found_count) snprintf(names[0], sizeof(names[0]), "Bulgular (%d)", ed_bots.found_count);
    if (waiting) snprintf(names[1], sizeof(names[1]), "Hatalar (%d)", waiting);
    f32 x = right.x;
    const f32 tab_h = ShDp(28);
    for (int i = 0; i < TS_TABS; ++i) {
        ShRect tab = {x, right.y, fminf(ShTabWidth(names[i]), right.x + right.w - x), tab_h};
        if (tab.w < ShDp(20)) break;
        ShFieldSeen(ShId("ts.tab", i), tab);
        if (ShTab(ShId("ts.tab", i), tab, names[i], test_view.tab == i)) test_view.tab = i;
        x += tab.w + ShDp(2);
    }
    right.y += tab_h + ShDp(6), right.h -= tab_h + ShDp(6);
    if (test_view.tab == TS_TAB_ISSUES) TsIssues(right);
    else if (test_view.tab == TS_TAB_RULES) TsRules(right);
    else if (test_view.tab == TS_TAB_COVER) TsCover(right);
    else if (test_view.tab == TS_TAB_ROUTE) TsRoute(right);
    else if (test_view.tab == TS_TAB_WORLD) WvPanel(right);
    else {
        f32 fh = right.h * 0.48f;
        TsFindings((ShRect){right.x, right.y, right.w, fh});
        TsHeat((ShRect){right.x, right.y + fh + ShDp(8), right.w, right.h - fh - ShDp(8)}, selected);
    }
}
