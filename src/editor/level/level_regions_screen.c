// Veritabani -> Bolgeler (Eksikler 16): her bolge bir kart: ad, sayac, dakikada kac puan, en cok, dusmanlara etkisi, duzey
// degisince olay; altinda duzeyleri (esik, kose karartma, gren, karanlik, iri piksel, renk tablosu, ses, parcacik). Verilmeyen
// alan onceki duzeyden gelir: satirda gorunen deger oyunda gorunendir. Model: editor_regions.c.

static const char* LdbRegionRef(const char* ref) { return !strcmp(ref, "none") || !ref[0] ? "(yok)" : ref[0] == '@' ? strchr(ref, '.') ? strchr(ref, '.') + 1 : ref : ref; }
static int LdbRegionPick(uint64_t id, ShRect r, const char* label, const char* now, MagContentType type, char* out, size_t cap) {
    static const char* items[SH_POPUP_ITEMS];
    static char refs[SH_POPUP_ITEMS][72];
    int n = 0, picked = -1;
    items[n++] = "(öncekiyle aynı)", items[n++] = "(yok)";
    for (int a = 0; a < ed.project.count && n < SH_POPUP_ITEMS; ++a)
        if (ed.project.entries[a].type == type) snprintf(refs[n], 72, "@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
    if (!ShFieldChoice(id, r, label, now, items, n, &picked) || picked < 0 || picked >= n) return 0;
    strcpy_s(out, cap, picked == 0 ? "" : picked == 1 ? "none" : refs[picked]);
    return 1;
}
static void LdbRegions(ShRect r) {
    const ShTheme* t = &shu.theme;
    const f32 rh = ShDp(28), gap = ShDp(4), foot = ShDp(24);
    ShRect box = {r.x, r.y, r.w, r.h - foot};
    ShFillRound(box, 6, t->panel_alt);
    ShRect area = ShInset(box, 8);
    const int count = ed.project.region_count;
    static f32 content;
    LdbScroll(box, content);
    f32 y = area.y - ldb.scroll, right = area.x + area.w;
    ShRect line = {area.x, y, area.w, rh};
    if (LdbShown(area, line)) ShTextIn(SH_FONT_BOLD, line, 13, t->text, "Bölgeler", SH_ALIGN_LEFT);
    if (LdbHeadButton("rgn.add", area, &right, y, "+ Yeni bölge")) {
        const int i = EdRegionAdd(NULL);
        char now[64] = "x", m[240];
        bool ok = i >= 0;
        if (ok && ed.loaded) { // acik oda bolgesizse hemen icine girsin
            EdLvRoomText("region", now, sizeof(now));
            if (!now[0]) ok = EdLvSetRoomText("region", ed.project.regions[i].name) && EdLvSave();
        }
        snprintf(m, sizeof(m), "Bölge eklendi%s. Adını yaz; değer oyuncu bölgedeyken her dakika artar.", ok && !now[0] ? " ve açık oda içine alındı" : "");
        LdbStatus(ok, m);
        return;
    }
    y += rh + gap;
    if (!count) {
        ShRect info = {area.x, y, area.w, rh * 3};
        if (LdbShown(area, info))
            ShTextWrap(SH_FONT_BODY, info, 13, t->dim,
                       "Bölge, birkaç odanın ortak bozulmasıdır: oyuncu oradayken bir sayaç dolar, eşikleri geçince ekran kararır, ses değişir, düşmanlar güçlenir ve koşullu nesneler ortaya çıkar. "
                       "“Yeni bölge” üç düzeyli hazır bir tane kurar.", 4);
        y += rh * 3 + gap;
    }
    EdWorldRefresh();
    for (int i = 0; i < count; ++i) {
        MagRegionDef d = ed.project.regions[i];
        const f32 height = gap * 3 + (rh + gap) * 3 + (rh * 2 + gap * 3) * (f32)(d.level_count + 1) + ShDp(6);
        ShRect card = {area.x, y, area.w, height};
        y += height + ShDp(8);
        if (card.y + card.h < area.y || card.y > area.y + area.h) continue;
        ShRect seen = {card.x, fmaxf(card.y, area.y), card.w, 0};
        seen.h = fminf(card.y + card.h, area.y + area.h) - seen.y;
        ShFillRound(seen, 5, t->panel);
        ShRect row = {card.x + ShDp(8), card.y + gap * 2, card.w - ShDp(16), rh};
        bool changed = false;
        int picked = -1;
        if (LdbShown(area, row)) {
            char name[40];
            strcpy_s(name, sizeof(name), d.name);
            f32 x = row.x;
            if (ShFieldText(ShId("rgn.name", i), LdbCut(row, &x, 0.25f), "", name, sizeof(name))) {
                LdbStatus(EdRegionRename(i, name), "Ad değişti; kullanıldığı her yerde güncellendi.");
                return;
            }
            static const char* values[MAG_GAME_VALUE_LIMIT];
            for (int k = 0; k < ed.project.value_count; ++k) values[k] = ed.project.values[k];
            if (ShFieldChoice(ShId("rgn.value", i), LdbCut(row, &x, 0.27f), "Sayacı", d.value_name, values, ed.project.value_count, &picked) && picked >= 0)
                strcpy_s(d.value_name, sizeof(d.value_name), values[picked]), changed = true;
            int rate = (int)floorf(d.rate * 10 + 0.5f); // onda bir puan
            if (ShFieldNumber(ShId("rgn.rate", i * 4), LdbCut(row, &x, 0.25f), "10 dakikada", &rate, -1000000, 1000000, 5)) d.rate = (f32)rate / 10.0f, changed = true;
            if (ShFieldNumber(ShId("rgn.max", i * 4), LdbCut(row, &x, 0.19f), "En çok", &d.maximum, 1, 1000000, 10)) changed = true;
            ShRect del = {row.x + row.w - ShDp(24), row.y + ShDp(1), ShDp(24), rh - ShDp(2)};
            ShFieldSeen(ShId("rgn.del", i), del);
            if (LoSmallButton(ShId("rgn.del", i), del, "✕")) {
                LdbStatus(EdRegionDelete(i), "Bölge silindi (sayacı kaldı).");
                return;
            }
        }
        row.y += rh + gap;
        if (LdbShown(area, row)) {
            f32 x = row.x;
            if (ShFieldNumber(ShId("rgn.hp", i * 4), LdbCut(row, &x, 0.22f), "Düşman canı +%", &d.health, -90, 1000, 10)) changed = true;
            if (ShFieldNumber(ShId("rgn.dmg", i * 4), LdbCut(row, &x, 0.22f), "Hasarı +%", &d.damage, -90, 1000, 10)) changed = true;
            if (ShFieldNumber(ShId("rgn.spd", i * 4), LdbCut(row, &x, 0.20f), "Hızı +%", &d.speed, -90, 1000, 5)) changed = true;
            static const char* events[260];
            const int e = LiEvents(events, 260);
            if (ShFieldTextList(ShId("rgn.event", i), LdbCut(row, &x, 0.36f), "Düzey değişince", d.event, sizeof(d.event), events, e)) {
                if (!strcmp(d.event, "(yok)")) d.event[0] = 0;
                if (d.event[0] && !EdIdentifier(d.event)) {
                    EdFail("Olay adı: harf, rakam ve _.");
                    LdbStatus(false, "");
                    return;
                }
                changed = true;
            }
        }
        row.y += rh + gap;
        if (LdbShown(area, row)) { // odalari ve olaya git
            char rooms[400] = "", shown[64];
            int n = 0;
            for (int w = 0; w < ed_world_count; ++w)
                if (!strcmp(ed_world[w].region, d.name)) {
                    ShFriendlyName(ed.project.entries[ed_world[w].asset].id, shown, sizeof(shown));
                    const size_t at = strlen(rooms);
                    snprintf(rooms + at, sizeof(rooms) - at, "%s%s", n++ ? ", " : "", shown);
                }
            char m[460];
            snprintf(m, sizeof(m), n ? "Odalar: %s" : "Hiçbir oda bu bölgede değil: oda panelinde ya da Dünya'da odaya sağ tık → Bölgesi.", rooms);
            const f32 bw = ShDp(110);
            ShPvLine((ShRect){row.x + ShDp(4), row.y, row.w - bw - ShDp(12), rh}, 12, n ? t->text : 0xE5C07B, m);
            ShRect go = {row.x + row.w - bw, row.y + ShDp(1), bw, rh - ShDp(2)};
            if (d.event[0]) {
                ShFieldSeen(ShId("rgn.go", i), go);
                if (LoRowButton(ShId("rgn.go", i), go, "Koda git", false)) {
                    LdbStatus(EdGoToEvent(d.event), "Kod açıldı.");
                    return;
                }
            }
        }
        row.y += rh + gap * 2;
        for (int k = 0; k <= d.level_count; ++k, row.y += rh * 2 + gap * 3) {
            const MagRegionLevel now = EdRegionShown(&ed.project.regions[i], k);
            MagRegionLevel set = ed.project.regions[i].look[k].line ? ed.project.regions[i].look[k] : ed_region_same;
            bool look = false;
            const int id = i * 16 + k;
            ShRect one = row, two = {row.x, row.y + rh + gap, row.w, rh};
            if (LdbShown(area, one)) {
                f32 x = one.x;
                ShRect head = LdbCut(one, &x, 0.10f), at = LdbCut(one, &x, 0.19f);
                char label[40];
                snprintf(label, sizeof(label), "Düzey %d", k);
                ShTextFit(SH_FONT_BOLD, head, 12, t->text, label, SH_ALIGN_LEFT);
                if (k) {
                    if (ShFieldNumber(ShId("rgn.at", id * 4), at, "Şu değerden", &d.levels[k - 1], 1, 1000000, 5)) changed = true;
                } else
                    ShPvLine(at, 12, t->dim, "ilk eşiğin altı");
                int v = now.vignette;
                if (ShFieldNumber(ShId("rgn.vig", id * 4), LdbCut(one, &x, 0.18f), "Köşe %", &v, 0, 100, 5)) set.vignette = v, look = true;
                v = now.grain;
                if (ShFieldNumber(ShId("rgn.grain", id * 4), LdbCut(one, &x, 0.17f), "Gren %", &v, 0, 100, 5)) set.grain = v, look = true;
                v = now.darkness;
                if (ShFieldNumber(ShId("rgn.dark", id * 4), LdbCut(one, &x, 0.18f), "Karanlık %", &v, 0, 100, 5)) set.darkness = v, look = true;
                v = now.pixel;
                if (ShFieldNumber(ShId("rgn.pix", id * 4), LdbCut(one, &x, 0.18f), "İri piksel", &v, 0, 8, 1)) set.pixel = v, look = true;
            }
            if (LdbShown(area, two)) {
                f32 x = two.x + two.w * 0.10f;
                if (LdbRegionPick(ShId("rgn.grade", id), LdbCut(two, &x, 0.22f), "Renk tablosu", LdbRegionRef(now.grade), MAG_CONTENT_IMAGE, set.grade, sizeof(set.grade)))
                    look = true, set.amount = set.grade[0] == '@' ? now.amount : -1;
                ShRect power = LdbCut(two, &x, 0.10f);
                int v = now.amount;
                if (now.grade[0] == '@' && ShFieldNumber(ShId("rgn.amount", id * 4), power, "%", &v, 0, 100, 10)) {
                    strcpy_s(set.grade, sizeof(set.grade), now.grade);
                    set.amount = v, look = true;
                }
                if (LdbRegionPick(ShId("rgn.amb", id), LdbCut(two, &x, 0.19f), "Ortam", LdbRegionRef(now.ambience), MAG_CONTENT_SOUND, set.ambience, sizeof(set.ambience))) look = true;
                if (LdbRegionPick(ShId("rgn.mus", id), LdbCut(two, &x, 0.19f), "Müzik", LdbRegionRef(now.music), MAG_CONTENT_SOUND, set.music, sizeof(set.music))) look = true;
                static const char* const fx[MAG_PARTICLE_PRESETS + 2] = {"(öncekiyle aynı)", "(yok)", "Toz", "Yağmur", "Kar", "Köz", "Duman", "Kıvılcım", "Moloz", "Sis"};
                picked = -1;
                if (ShFieldChoice(ShId("rgn.fx", id), LdbCut(two, &x, 0.16f), "", now.particles < 0 ? "Parçacık yok" : fx[now.particles + 2], (const char* const*)fx, MAG_PARTICLE_PRESETS + 2, &picked) && picked >= 0)
                    set.particles = picked == 0 ? -1 : picked == 1 ? -2 : picked - 2, look = true;
                if (k) {
                    ShRect del = {two.x + two.w - ShDp(24), two.y + ShDp(1), ShDp(24), rh - ShDp(2)};
                    ShFieldSeen(ShId("rgn.ldel", id), del);
                    if (LoSmallButton(ShId("rgn.ldel", id), del, "✕")) {
                        LdbStatus(EdRegionDropLevel(i, k), "Düzey silindi; sonrakiler bir aşağı kaydı.");
                        return;
                    }
                }
            }
            if (look) {
                LdbStatus(EdRegionLevelWrite(d.name, k, &set), "Yazıldı: oyunda iki saniyede yumuşak geçer.");
                return;
            }
        }
        row.y = card.y + card.h - rh - gap;
        if (LdbShown(area, row) && d.level_count < MAG_REGION_LEVELS) {
            ShRect add = {row.x, row.y + ShDp(1), ShDp(130), rh - ShDp(2)};
            ShFieldSeen(ShId("rgn.ladd", i), add);
            if (LoRowButton(ShId("rgn.ladd", i), add, "+ Düzey", false)) {
                LdbStatus(EdRegionAddLevel(i), "Düzey eklendi: eşiğini ve görünüşünü ayarla.");
                return;
            }
        }
        if (changed) {
            LdbStatus(EdRegionWrite(&d), "Yazıldı.");
            return;
        }
    }
    content = y + ldb.scroll - area.y + ShDp(20);
    ShPvLine((ShRect){r.x, r.y + r.h - foot, r.w, foot}, 12, ldb.status[0] ? 0xE5C07B : t->dim,
             ldb.status[0] ? ldb.status : "Koşullu nesne: seviyede seç → “Şu olunca odada” → Bölge düzeyi. Ekranda: {REGION.ad}, dolum çubuğu REGION.ad.percent.");
}
