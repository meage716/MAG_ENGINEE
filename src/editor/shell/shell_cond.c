// Kodsuz kosul satirlari (28.4 / 28.2): "GAME.kapi&ITEM.item.anahtar>=2" metnini (screens.c MagScreenCond) secilerek
// duzenlenen satirlara cevirir: ne (olay, sayi, esya, can, stat ...), nasil (aciksa, en az ...), kac; "+ ve ayrica" ile en
// cok 4 parca. Ekran ogesi (show, enable), nisangahin ikinci hali ve takili parca (wear when) ayni satirlari kullanir.
enum { SH_COND_MAX = 4, SH_COND_LIST = 1024 };
typedef struct {
    char bind[64];
    int op, n; // op 0: aciksa, 1: degilse; 2.. sh_cond_ops
} ShCondPart;
static const char* const sh_cond_ops[8] = {"", "", ">=", "<=", "=", "!=", "<", ">"};
static const char* const sh_cond_words[8] = {"varsa / açıksa", "yoksa / kapalıysa", "en az", "en çok", "eşitse", "eşit değilse", "küçükse", "büyükse"};
static int ShCondSplit(const char* text, ShCondPart* out, int cap) {
    int n = 0;
    for (const char* s = text; *s && n < cap;) {
        ShCondPart* p = &out[n++];
        memset(p, 0, sizeof(*p));
        if (*s == '!') p->op = 1, ++s;
        size_t len = strcspn(s, "=!<>&");
        size_t take = len < sizeof(p->bind) ? len : sizeof(p->bind) - 1;
        memcpy(p->bind, s, take);
        s += len;
        for (int k = 2; k < 8 && *s && *s != '&' && p->op < 2; ++k)
            if (!strncmp(s, sh_cond_ops[k], strlen(sh_cond_ops[k])) && (k != 6 || s[1] != '=') && (k != 7 || s[1] != '='))
                p->op = k, p->n = atoi(s + strlen(sh_cond_ops[k]) + (s[0] == '=' && s[1] == '=')); // '==' de yazilabilir
        while (*s && *s != '&') ++s;
        if (*s) ++s;
    }
    return n;
}
static bool ShCondJoin(const ShCondPart* p, int n, char* out, size_t cap) { // false: sigmadi
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < n; ++i) {
        if (!p[i].bind[0]) continue;
        int k = p[i].op < 2 ? snprintf(out + at, cap - at, "%s%s%s", at ? "&" : "", p[i].op ? "!" : "", p[i].bind)
                            : snprintf(out + at, cap - at, "%s%s%s%d", at ? "&" : "", p[i].bind, sh_cond_ops[p[i].op], p[i].n);
        if (k < 0 || (size_t)k >= cap - at) return false;
        at += (size_t)k;
    }
    return true;
}
// Evet/hayir olan sey mi (sayi sorulmaz).
static bool ShCondFlag(const char* bind) {
    if (!strcmp(bind, "BOSS") || !strcmp(bind, "SAVES") || !strcmp(bind, "SELECTED")) return true;
    if (!strncmp(bind, "STAT.", 5) && (strstr(bind, ".grown") || strstr(bind, ".changed"))) return true;
    if (!strncmp(bind, "ROOM.", 5) || !strncmp(bind, "VISITED.", 8)) return true; // Eksikler 13
    if (!strncmp(bind, "REGION.", 7) && strstr(bind, ".here")) return true; // Eksikler 16
    if (!strncmp(bind, "QUEST.", 6)) {
        char key[64];
        const int part = MagScreenQuestPart(bind + 6, key, sizeof(key));
        return part >= 1 && part <= 3;
    }
    if (strncmp(bind, "GAME.", 5)) return false;
    for (int i = 0; i < ed.project.flag_count; ++i)
        if (!strcmp(ed.project.flags[i], bind + 5)) return true;
    return false;
}
static const struct {
    const char *bind, *label;
} sh_cond_fixed[] = {{"HEALTH", "Can"},
                     {"HEALTH.percent", "Can (yüzde)"},
                     {"STAMINA", "Dayanıklılık"},
                     {"STAMINA.percent", "Dayanıklılık (yüzde)"},
                     {"BOSS", "Boss dövüşü"},
                     {"BOSS.percent", "Boss canı (yüzde)"},
                     {"BOSS.phase", "Boss evresi"},
                     {"REGION", "Bulunulan bölgenin düzeyi"},
                     {"SAVES", "Kayıt dosyası"},
                     {"PLAYTIME", "Toplam oynama (dakika)"},
                     {"SELECTED", "Çantada seçili eşya"},
                     {"PAGE", "Ekranın açık sayfası"},
                     {"FLOOR", "Haritada bakılan kat"},
                     {"LANGUAGE", "Dilin sırası"}};
enum { SH_COND_FIXED = sizeof(sh_cond_fixed) / sizeof(*sh_cond_fixed) };
static void ShCondLabel(const char* bind, char* out, size_t cap) { // ekranda gorunen ad
    for (int i = 0; i < SH_COND_FIXED; ++i)
        if (!strcmp(bind, sh_cond_fixed[i].bind)) {
            strcpy_s(out, cap, sh_cond_fixed[i].label);
            return;
        }
    const char* dot = strchr(bind, '.');
    const char* name = dot ? dot + 1 : bind;
    const char* part = dot && !strncmp(bind, "STAT.", 5) ? strchr(name, '.') : NULL;
    if (part && (!strcmp(part, ".grown") || !strcmp(part, ".changed"))) {
        snprintf(out, cap, "Stat %s: %.*s", part[1] == 'g' ? "baştan beri değişti" : "geçici güçlendi", (int)(part - name), name);
        return;
    }
    if (dot && !strncmp(bind, "REGION.", 7)) {
        const char* tail = strchr(name, '.');
        const int n = tail ? (int)(tail - name) : (int)strlen(name);
        snprintf(out, cap, "%s: %.*s", !tail ? "Bölge düzeyi" : !strcmp(tail, ".here") ? "Şu bölgedeyken" : !strcmp(tail, ".percent") ? "Bölgenin doluluğu (yüzde)" : !strcmp(tail, ".max") ? "Bölgenin en çoğu" : "Bölgenin sayacı", n, name);
        return;
    }
    const char* kind = !strncmp(bind, "GAME.", 5)      ? (ShCondFlag(bind) ? "Olay" : "Sayı")
                       : !strncmp(bind, "ITEM.", 5)    ? "Eşya"
                       : !strncmp(bind, "STAT.", 5)    ? "Stat"
                       : !strncmp(bind, "ABILITY.", 8) ? "Yetenek"
                       : !strncmp(bind, "AWARD.", 6)   ? "Başarım kazanıldı"
                       : !strncmp(bind, "COMPANION.", 10) ? "Yoldaş (1 yanında, 2 bekliyor)"
                       : !strncmp(bind, "ROOM.", 5)    ? "Şu odadayken"
                       : !strncmp(bind, "VISITED.", 8) ? "Şu odaya girildi"
                       : !strncmp(bind, "COUNT.", 6)   ? "Sayaç"
                       : !strncmp(bind, "OPTION.", 7)  ? "Seçenek"
                       : !strncmp(bind, "VOLUME.", 7)  ? "Ses düzeyi"
                                                       : "";
    const char* shown = EdItemShown(name); // yazilan ad ("Bahçe anahtarı")
    if (shown != name && strncmp(bind, "QUEST.", 6)) name = shown;
    else if (!strncmp(name, "item.", 5) || !strncmp(name, "room.", 5)) name += 5;
    if (!strncmp(bind, "QUEST.", 6)) {
        static const char* const parts[5] = {"Görevin durumu", "Görev sürüyor", "Görev bitti", "Görev başarısız", "Görevin adımı"};
        char key[64];
        const int part2 = MagScreenQuestPart(name, key, sizeof(key));
        const char* title = EdItemShown(key);
        snprintf(out, cap, "%s: %.40s", parts[part2], title != key ? title : strncmp(key, "quest.", 6) ? key : key + 6);
        return;
    }
    snprintf(out, cap, "%s%s%.40s", kind, kind[0] ? ": " : "", name);
}
// Butun kosul okunur cumle: "Şu odadayken: bahce ve Eşya: anahtar (en az 1)"; "!" ile baslayan parca "yok: ..." olur.
static void ShCondText(const char* cond, char* out, size_t cap) {
    out[0] = 0;
    for (const char* p = cond; p && *p;) {
        char bind[80], label[96];
        const size_t n = strcspn(p, "&");
        strncpy_s(bind, sizeof(bind), p, n < 79 ? n : 79);
        p = p[n] ? p + n + 1 : NULL;
        const bool not = bind[0] == '!';
        const size_t op = strcspn(bind + not, "<>=!") + not;
        char tail[32] = "";
        if (bind[op]) {
            const bool equal = bind[op + 1] == '=';
            const char* number = bind + op + 1 + equal;
            if (bind[op] == '>' && !equal) snprintf(tail, sizeof(tail), " (> %.12s)", number);
            else if (bind[op] == '<' && !equal) snprintf(tail, sizeof(tail), " (< %.12s)", number);
            else if (bind[op] == '!') snprintf(tail, sizeof(tail), " (%.12s değil)", number);
            else snprintf(tail, sizeof(tail), " (%s %.12s)", bind[op] == '>' ? "en az" : bind[op] == '<' ? "en çok" : "tam", number);
            bind[op] = 0;
        }
        ShCondLabel(bind + not, label, sizeof(label));
        const size_t at = strlen(out);
        if (at + 1 < cap) snprintf(out + at, cap - at, "%s%s%s%s", at ? " ve " : "", not ? "değil: " : "", label, tail);
    }
}
// Secilebilecek her sey. Proje degisince yeniden kurulur. binds[0] bos: "(koşul yok)".
static int ShCondSubjects(const char*** items, char (**binds)[64]) {
    static char bind[SH_COND_LIST][64], label[SH_COND_LIST][64];
    static const char* item[SH_COND_LIST];
    static int n;
    static unsigned revision = 0xFFFFFFFFu;
    static wchar_t root[1024];
    if (revision != ed_revision || wcscmp(root, mag_editor_root)) {
        revision = ed_revision;
        wcscpy_s(root, 1024, mag_editor_root);
        n = 0;
        bind[n++][0] = 0;
        for (int i = 0; i < ed.project.flag_count && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "GAME.%s", ed.project.flags[i]);
        for (int i = 0; i < ed.project.value_count && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "GAME.%s", ed.project.values[i]);
        for (int a = 0; a < ed.project.count && n < SH_COND_LIST; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_ITEM && strlen(ed.project.entries[a].id) < 58) snprintf(bind[n++], 64, "ITEM.%s", ed.project.entries[a].id);
        for (int i = 0; i < SH_COND_FIXED && n < SH_COND_LIST; ++i) strcpy_s(bind[n++], 64, sh_cond_fixed[i].bind);
        for (int i = 0; i < ed.project.stat_count && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "STAT.%s", ed.project.stats[i].name);
        for (int i = 0; i < ed.project.stat_count * 2 && n < SH_COND_LIST; ++i)
            snprintf(bind[n++], 64, "STAT.%s.%s", ed.project.stats[i / 2].name, i % 2 ? "changed" : "grown");
        for (int i = 0; i < ed.project.ability_count && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "ABILITY.%s", ed.project.abilities[i].name);
        for (int i = 0; i < ed.project.award_count && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "AWARD.%s", ed.project.awards[i].name);
        {
            char party[ED_COMPANIONS][32]; // Eksikler 19
            const int members = EdCompanionNames(party);
            for (int i = 0; i < members && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "COMPANION.%s", party[i]);
        }
        for (int i = 0; i < ed.project.region_count * 3 && n < SH_COND_LIST; ++i) { // Eksikler 16
            static const char* const tails[3] = {"", ".percent", ".here"};
            snprintf(bind[n++], 64, "REGION.%s%s", ed.project.regions[i / 3].name, tails[i % 3]);
        }
        for (int a = 0; a < ed.project.count && n + 3 < SH_COND_LIST; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_QUEST && strlen(ed.project.entries[a].id) < 50) {
                static const char* const parts[4] = {"done", "active", "failed", "step"};
                for (int k = 0; k < 4; ++k) snprintf(bind[n++], 64, "QUEST.%s.%s", ed.project.entries[a].id, parts[k]);
            }
        for (int a = 0; a < ed.project.count && n + 1 < SH_COND_LIST; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_ROOM && strlen(ed.project.entries[a].id) < 54) {
                snprintf(bind[n++], 64, "ROOM.%s", ed.project.entries[a].id);
                snprintf(bind[n++], 64, "VISITED.%s", ed.project.entries[a].id);
            }
        for (int i = 0; i < MAG_COUNTS && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "COUNT.%s", mag_count_names[i]);
        for (int i = 0; i < MAG_OPTIONS && n < SH_COND_LIST; ++i) snprintf(bind[n++], 64, "OPTION.%s", mag_option_names[i]);
        strcpy_s(label[0], sizeof(label[0]), "(koşul yok)");
        for (int i = 1; i < n; ++i) ShCondLabel(bind[i], label[i], sizeof(label[i]));
        for (int i = 0; i < n; ++i) item[i] = label[i];
    }
    *items = item, *binds = bind;
    return n;
}
// Satirlar. label: ilk satirin basi ("Şu olunca görünür"). Donus: v degisti (gecerli ya da bos). index: ayni anahtarda kacinci.
static bool AnCond(AnRows* L, const char* key, int index, const char* label, char* v, size_t cap) {
    ShCondPart part[SH_COND_MAX + 1];
    int n = ShCondSplit(v, part, SH_COND_MAX);
    const char** items;
    char(*binds)[64];
    int count = ShCondSubjects(&items, &binds);
    bool changed = false;
    static uint64_t adding; // "+ ve ayrica" basildi: bos satir acik
    const uint64_t base = ShId(key, index * 256);
    int rows = n;
    if (!n || (adding == base && n < SH_COND_MAX)) memset(&part[rows++], 0, sizeof(part[0]));
    for (int i = 0; i < rows; ++i) {
        char shown[64];
        int picked = -1;
        if (part[i].bind[0]) ShCondLabel(part[i].bind, shown, sizeof(shown));
        else strcpy_s(shown, sizeof(shown), i ? "(seç)" : items[0]);
        ShRect r = AnNext(L);
        if (AnShown(L, r) && ShFieldChoice(ShId(key, index * 256 + i * 16), r, i ? "ve" : label, shown, items, count, &picked) && picked >= 0 && picked < count) {
            strcpy_s(part[i].bind, sizeof(part[i].bind), binds[picked]);
            if (ShCondFlag(part[i].bind)) part[i].op = part[i].op > 1 ? 0 : part[i].op;
            else if (part[i].op < 2) part[i].op = 2, part[i].n = !strcmp(part[i].bind, "HEALTH.percent") ? 30 : 1;
            if (!strcmp(part[i].bind, "HEALTH.percent")) part[i].op = 3;
            adding = 0, changed = true;
        }
        if (!part[i].bind[0]) continue;
        r = AnNext(L);
        if (!AnShown(L, r)) continue;
        const bool flag = ShCondFlag(part[i].bind);
        ShRect left = {r.x, r.y, flag ? r.w : r.w * 0.5f - ShDp(3), r.h}, right = {r.x + r.w * 0.5f + ShDp(3), r.y, r.w * 0.5f - ShDp(3), r.h};
        picked = -1;
        if (ShFieldChoice(ShId(key, index * 256 + i * 16 + 4), left, "", sh_cond_words[part[i].op], sh_cond_words, flag ? 2 : 8, &picked) && picked >= 0)
            part[i].op = picked, changed = true;
        if (!flag && part[i].op >= 2) {
            int number = part[i].n;
            if (ShFieldNumber(ShId(key, index * 256 + i * 16 + 8), right, "", &number, -1000000, 1000000, 1)) part[i].n = number, changed = true;
        }
    }
    if (n && rows == n && n < SH_COND_MAX && AnBtn(L, key, index * 256 + 255, "+ ve ayrıca", false)) adding = base;
    if (!changed) return false;
    char next[128];
    if (!ShCondJoin(part, rows, next, cap < sizeof(next) ? cap : sizeof(next)) || (next[0] && !MagScreenCond(next, NULL))) {
        ShToast("Koşul çok uzun: en çok 63 harf. Kısa adlı bir olay ya da sayı kullan.");
        return false;
    }
    if (!strcmp(next, v)) return false;
    strcpy_s(v, cap, next);
    return true;
}
