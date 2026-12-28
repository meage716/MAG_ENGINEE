// Veritabani -> Statlar ve Yetenekler (Eksikler 6). Statlar: ad, baslangic, en az, en cok, gorev; altinda hasar turleri ve
// dusuren direnc. Yetenekler: her yetenek bir kart (tus, bekleme, hak, bedel, klip, olay) ve "Kural yaz" ile kodsuz olay.
// Her degisiklik project.mag satirina yazilir (Geri al tek adim). Model: editor_stats.c.

static void LdbScroll(ShRect r, f32 content) {
    if (ShHover(r) && shu.in.wheel) ldb.scroll -= shu.in.wheel * ShDp(60);
    if (ldb.scroll > content - r.h) ldb.scroll = content - r.h;
    if (ldb.scroll < 0) ldb.scroll = 0;
}
// Satirin solundan genislik yuzdesiyle hucre keser.
static ShRect LdbCut(ShRect row, f32* x, f32 share) {
    f32 w = row.w * share;
    ShRect c = {*x, row.y, w - ShDp(4), row.h};
    *x += w;
    return c;
}
static bool LdbShown(ShRect area, ShRect r) { return r.y >= area.y && r.y + r.h <= area.y + area.h; }
static bool LdbHeadButton(const char* key, ShRect area, f32* right, f32 y, const char* label) {
    f32 w = ShTextWidth(SH_FONT_BODY, label, 13) + ShDp(22);
    ShRect b = {*right - w, y, w, ShDp(26)};
    *right = b.x - ShDp(6);
    if (!LdbShown(area, b)) return false;
    ShFieldSeen(ShId(key, 0), b);
    return LoRowButton(ShId(key, 0), b, label, false);
}
static void LdbStats(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 rh = ShDp(28), gap = ShDp(2), foot = ShDp(24);
    ShRect box = {r.x, r.y, r.w, r.h - foot};
    ShFillRound(box, 6, t->panel_alt);
    ShRect area = ShInset(box, 8);
    int stats = ed.project.stat_count, damages = ed.project.damage_count;
    LdbScroll(box, (f32)(stats + damages + 8) * (rh + gap));
    f32 y = area.y - ldb.scroll, right = area.x + area.w;
    static const char* heads[5] = {"Ad", "Başlangıç", "En az", "En çok", "Motordaki görevi"};
    static const f32 share[5] = {0.24f, 0.17f, 0.15f, 0.17f, 0.23f};
    ShRect line = {area.x, y, area.w, rh};
    if (LdbShown(area, line)) ShTextIn(SH_FONT_BOLD, line, 13, t->text, "Statlar", SH_ALIGN_LEFT);
    if (LdbHeadButton("stt.add", area, &right, y, "+ Yeni stat")) {
        int i = EdStatAdd(ED_ST_STAT, NULL);
        LdbStatus(i >= 0, "Stat eklendi: adını yaz, görevini seç. Oyuncu bu değerle başlar.");
        return;
    }
    if (LdbHeadButton("stt.ready", area, &right, y, "Hazır set ekle")) {
        int n = EdStatReadySet();
        LdbStatus(n >= 0, n ? "Hazır set eklendi: can, güç, zırh, direnç, saldırı hızı, hız, can çalma, hızlandırma; fiziksel ve büyü hasarı." : "Hazır setin hepsi zaten var.");
        return;
    }
    y += rh + gap;
    if (stats) {
        f32 x = area.x;
        ShRect row = {area.x, y, area.w, rh};
        for (int k = 0; k < 5; ++k) {
            ShRect c = LdbCut(row, &x, share[k]);
            if (LdbShown(area, c)) ShPvLine(c, 12, t->dim, heads[k]);
        }
        y += rh;
    } else {
        ShRect info = {area.x, y, area.w, rh * 2};
        if (LdbShown(area, info))
            ShTextWrap(SH_FONT_BODY, info, 13, t->dim,
                       "Henüz stat yok. Stat, karakterin sayısıdır: zırh, saldırı hızı, büyü gücü… Hazır set olağanları tek tıkla ekler; görev verilen stat motorda kendiliğinden işler.", 3);
        y += rh * 2 + gap;
    }
    for (int i = 0; i < stats; ++i, y += rh + gap) {
        ShRect row = {area.x, y, area.w, rh};
        if (!LdbShown(area, row)) continue;
        MagStatDef d = ed.project.stats[i];
        char name[40];
        strcpy_s(name, sizeof(name), d.name);
        f32 x = area.x;
        if (ShFieldText(ShId("stt.name", i), LdbCut(row, &x, share[0]), "", name, sizeof(name))) {
            LdbStatus(EdStatRename(ED_ST_STAT, i, name), "Ad değişti; kullanıldığı her yerde güncellendi.");
            return;
        }
        static const char* keys[3] = {"stt.start", "stt.low", "stt.high"};
        f32* fields[3] = {&d.start, &d.low, &d.high};
        for (int k = 0; k < 3; ++k) {
            int v = (int)*fields[k];
            if (ShFieldNumber(ShId(keys[k], i * 4), LdbCut(row, &x, share[k + 1]), "", &v, -1000000, 1000000, 5)) {
                *fields[k] = (f32)v;
                LdbStatus(EdStatWrite(&d), "Yazıldı.");
                return;
            }
        }
        int picked = -1;
        if (ShFieldChoice(ShId("stt.role", i), LdbCut(row, &x, share[4]), "", ed_stat_roles[d.role], ed_stat_roles, MAG_ROLE_COUNT, &picked) && picked >= 0) {
            d.role = picked;
            LdbStatus(EdStatWrite(&d), picked ? "Görev verildi: motor bu değeri kendiliğinden kullanır." : "Görev kaldırıldı: yalnız oyunun sayısı.");
            return;
        }
        ShRect del = {area.x + area.w - ShDp(26), row.y + ShDp(1), ShDp(24), rh - ShDp(2)};
        ShFieldSeen(ShId("stt.del", i), del);
        if (LoSmallButton(ShId("stt.del", i), del, "✕")) {
            LdbStatus(EdStatDelete(ED_ST_STAT, i), "Stat silindi.");
            return;
        }
    }
    y += ShDp(12);
    right = area.x + area.w;
    line = (ShRect){area.x, y, area.w, rh};
    if (LdbShown(area, line)) ShTextIn(SH_FONT_BOLD, line, 13, t->text, "Hasar türleri", SH_ALIGN_LEFT);
    if (LdbHeadButton("dmg.add", area, &right, y, "+ Yeni tür")) {
        LdbStatus(EdStatAdd(ED_ST_DAMAGE, NULL) >= 0, "Hasar türü eklendi: adını yaz, düşüren statı seç.");
        return;
    }
    y += rh + gap;
    for (int i = 0; i < damages; ++i, y += rh + gap) {
        ShRect row = {area.x, y, area.w, rh};
        if (!LdbShown(area, row)) continue;
        const MagDamageDef* d = &ed.project.damages[i];
        char name[40];
        strcpy_s(name, sizeof(name), d->name);
        f32 x = area.x;
        if (ShFieldText(ShId("dmg.name", i), LdbCut(row, &x, share[0]), "", name, sizeof(name))) {
            LdbStatus(EdStatRename(ED_ST_DAMAGE, i, name), "Ad değişti; kullanıldığı her yerde güncellendi.");
            return;
        }
        const char* items[MAG_STAT_LIMIT + 1];
        int n = 0, picked = -1;
        items[n++] = "(düşürülemez)";
        for (int k = 0; k < stats; ++k) items[n++] = ed.project.stats[k].name;
        if (ShFieldChoice(ShId("dmg.res", i), LdbCut(row, &x, 0.40f), "Düşüren stat", d->resist_name[0] ? d->resist_name : items[0], items, n, &picked) && picked >= 0) {
            LdbStatus(EdDamageWrite(d->name, picked ? items[picked] : ""), "Yazıldı.");
            return;
        }
        ShPvLine((ShRect){x + ShDp(6), row.y, area.x + area.w - x - ShDp(36), rh}, 12, t->dim, i ? "100 direnç hasarı yarıya indirir" : "olağan vuruşun türü");
        ShRect del = {area.x + area.w - ShDp(26), row.y + ShDp(1), ShDp(24), rh - ShDp(2)};
        ShFieldSeen(ShId("dmg.del", i), del);
        if (LoSmallButton(ShId("dmg.del", i), del, "✕")) {
            LdbStatus(EdStatDelete(ED_ST_DAMAGE, i), "Hasar türü silindi.");
            return;
        }
    }
    if (!damages) {
        ShRect info = {area.x, y, area.w, rh};
        if (LdbShown(area, info)) ShPvLine(info, 12, t->dim, "Tür yoksa her vuruş aynıdır ve hiçbir stat düşürmez.");
    }
    ShPvLine((ShRect){r.x, r.y + r.h - foot, r.w, foot}, 12, ldb.status[0] ? 0xE5C07B : t->dim,
             ldb.status[0] ? ldb.status : "Yaratığın statı: seviyede yaratığı seç → STATLAR. Ekranda göstermek için {STAT.ad}, dolum çubuğu için STAT.ad.");
}
// Oyuncu animasyonunun ozel klipleri (yetenek klibi).
static int LdbClips(const char* items[], int cap) {
    int n = 0;
    items[n++] = "(yok)";
    if (EdPlayerView()->drawn)
        for (int i = 0; i < ed_player_set.custom_count && n < cap; ++i) items[n++] = ed_player_set.custom_names[i];
    return n;
}
static void LdbAbilities(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 rh = ShDp(28), gap = ShDp(4), foot = ShDp(24), card = rh * 2 + gap * 3 + ShDp(6);
    ShRect box = {r.x, r.y, r.w, r.h - foot};
    ShFillRound(box, 6, t->panel_alt);
    ShRect area = ShInset(box, 8);
    int count = ed.project.ability_count;
    LdbScroll(box, rh * 3 + (f32)count * (card + gap) + ShDp(20));
    f32 y = area.y - ldb.scroll, right = area.x + area.w;
    ShRect line = {area.x, y, area.w, rh};
    if (LdbShown(area, line)) ShTextIn(SH_FONT_BOLD, line, 13, t->text, "Yetenekler", SH_ALIGN_LEFT);
    if (LdbHeadButton("abl.add", area, &right, y, "+ Yeni yetenek")) {
        LdbStatus(EdStatAdd(ED_ST_ABILITY, NULL) >= 0, "Yetenek eklendi: adını yaz, tuşunu seç, sonra Kural yaz ile ne yapacağını belirle.");
        return;
    }
    y += rh + gap;
    if (!count) {
        ShRect info = {area.x, y, area.w, rh * 2};
        if (LdbShown(area, info))
            ShTextWrap(SH_FONT_BODY, info, 13, t->dim, "Yetenek: tuşa basınca çalışan, bekleme süresi ve hakkı olan güç (kalkan, atılma vuruşu, girdap). Ne yapacağını kural ya da kod söyler.", 3);
    }
    static const char* keys[KEY_COUNT + 1];
    keys[0] = "(tuşsuz)";
    for (int k = 0; k < KEY_COUNT; ++k) keys[k + 1] = EdKeyLabel(k);
    for (int i = 0; i < count; ++i, y += card + gap) {
        ShRect all = {area.x, y, area.w, card};
        if (all.y + all.h < area.y || all.y > area.y + area.h) continue;
        MagAbilityDef a = ed.project.abilities[i];
        ShRect one = {area.x + ShDp(6), y + gap, area.w - ShDp(12), rh}, two = {one.x, one.y + rh + gap, one.w, rh};
        if (LdbShown(area, all)) ShFillRound(all, 5, t->panel);
        bool changed = false;
        int picked = -1;
        if (LdbShown(area, one)) {
            char name[40];
            strcpy_s(name, sizeof(name), a.name);
            f32 x = one.x;
            if (ShFieldText(ShId("abl.name", i), LdbCut(one, &x, 0.22f), "", name, sizeof(name))) {
                LdbStatus(EdStatRename(ED_ST_ABILITY, i, name), "Ad değişti; kullanıldığı her yerde güncellendi.");
                return;
            }
            if (ShFieldChoice(ShId("abl.key", i), LdbCut(one, &x, 0.17f), "Tuş", EdKeyLabel(a.key), keys, KEY_COUNT + 1, &picked) && picked >= 0) a.key = picked - 1, changed = true;
            int ms = (int)floorf(a.cooldown * 1000.0f + 0.5f);
            if (ShFieldNumber(ShId("abl.cool", i * 4), LdbCut(one, &x, 0.24f), "Bekleme (ms)", &ms, 0, 3600000, 100)) a.cooldown = (f32)ms / 1000.0f, changed = true;
            if (ShFieldNumber(ShId("abl.char", i * 4), LdbCut(one, &x, 0.17f), "Hak", &a.charges, 1, 99, 1)) changed = true;
            bool open = !a.locked;
            if (ShFieldToggle(ShId("abl.lock", i), (ShRect){x, one.y, one.x + one.w - x - ShDp(30), rh}, "Baştan açık", &open)) a.locked = !open, changed = true;
            ShRect del = {one.x + one.w - ShDp(24), one.y + ShDp(1), ShDp(24), rh - ShDp(2)};
            ShFieldSeen(ShId("abl.del", i), del);
            if (LoSmallButton(ShId("abl.del", i), del, "✕")) {
                LdbStatus(EdStatDelete(ED_ST_ABILITY, i), "Yetenek silindi.");
                return;
            }
        }
        if (LdbShown(area, two)) {
            f32 x = two.x;
            static const char* costs[MAG_GAME_VALUE_LIMIT + 2];
            int n = 0;
            costs[n++] = "(bedelsiz)", costs[n++] = "stamina";
            for (int k = 0; k < ed.project.value_count; ++k) costs[n++] = ed.project.values[k];
            if (ShFieldChoice(ShId("abl.cost", i), LdbCut(two, &x, 0.22f), "Bedel", a.cost ? !strcmp(a.cost_name, "stamina") ? "Dayanıklılık" : a.cost_name : "yok", costs, n, &picked) && picked >= 0) {
                strcpy_s(a.cost_name, sizeof(a.cost_name), picked ? costs[picked] : "");
                a.cost = !picked ? 0 : a.cost ? a.cost : 1;
                changed = true;
            }
            ShRect amount = LdbCut(two, &x, 0.12f);
            if (a.cost && ShFieldNumber(ShId("abl.n", i * 4), amount, "", &a.cost, 1, 1000000, 1)) changed = true;
            static const char* clips[MAG_ANIM_CUSTOM + 1];
            int c = LdbClips(clips, MAG_ANIM_CUSTOM + 1);
            if (ShFieldChoice(ShId("abl.clip", i), LdbCut(two, &x, 0.21f), "Klip", a.clip[0] ? a.clip : "yok", clips, c, &picked) && picked >= 0) {
                strcpy_s(a.clip, sizeof(a.clip), picked ? clips[picked] : "");
                changed = true;
            }
            static const char* events[260];
            int e = LiEvents(events, 260);
            if (ShFieldTextList(ShId("abl.event", i), LdbCut(two, &x, 0.29f), "Olay", a.event, sizeof(a.event), events, e)) {
                if (!strcmp(a.event, "(yok)")) a.event[0] = 0;
                if (a.event[0] && !EdIdentifier(a.event)) {
                    EdFail("Olay adı: harf, rakam ve _.");
                    LdbStatus(false, "");
                    return;
                }
                changed = true;
            }
            f32 half = (two.x + two.w - x) * 0.5f;
            ShRect rule = {x, two.y + ShDp(1), half - ShDp(3), rh - ShDp(2)}, go = {x + half, rule.y, half, rule.h};
            ShFieldSeen(ShId("abl.rule", i), rule);
            ShFieldSeen(ShId("abl.go", i), go);
            if (LoRowButton(ShId("abl.rule", i), rule, "Kural yaz", false)) {
                int at = -1;
                if (EdRulesLoad())
                    for (int k = 0; k < ed_rule_count; ++k)
                        if (EdRuleIsGlobal(ed_rules[k].room) && !strcmp(ed_rules[k].trigger, "ability") && !strcmp(ed_rules[k].object, a.name)) at = k;
                if (at < 0) at = EdRuleNew(a.name, "ability");
                if (at >= 0) ed_rule_focus = at, lv.mode = LV_MODE_RULES;
                LdbStatus(at >= 0, "Kural açıldı.");
                return;
            }
            if (a.event[0] && LoRowButton(ShId("abl.go", i), go, "Koda git", false)) {
                LdbStatus(EdGoToEvent(a.event), "Kod açıldı.");
                return;
            }
        }
        if (changed) {
            LdbStatus(EdAbilityWrite(&a), "Yazıldı.");
            return;
        }
    }
    ShPvLine((ShRect){r.x, r.y + r.h - foot, r.w, foot}, 12, ldb.status[0] ? 0xE5C07B : t->dim,
             ldb.status[0] ? ldb.status : "Ekranda: {ABILITY.ad.charges} kalan hak, ABILITY.ad dolum çubuğu. Kapalı başlayan yetenek kural ya da kodla açılır.");
}
