// Statlar, hasar turleri ve yetenekler editorde (Eksikler 6): project.mag'deki stat / damage / ability satirlarinin
// modeli. Yazma satiri yerinde degistirir (sira korunur: kayitlardaki stat sirasi). Yeniden adlandirma butun kullanimlari
// tasir (sablon alani, odada yaratigin farki ve set kaydi, ekran {STAT.x}, betik/C sabiti, olay sayfasi); silme
// kullanilan adi reddeder ve ilk yerini soyler. Ekran: level_database_screen.c (Statlar, Yetenekler).

enum { ED_ST_STAT, ED_ST_DAMAGE, ED_ST_ABILITY, ED_ST_REGION, ED_ST_AWARD,
       ED_ST_COMPANION }; // bolge (Eksikler 16): editor_regions.c; basarim: editor_awards.c; yoldas: editor_companions.c (yalniz basvurulari)
static const char* const ed_stat_words[6] = {"stat", "damage", "ability", "region", "award", ""};
static const char* const ed_stat_prefix[6] = {"STAT_", "DAMAGE_", "ABILITY_", "REGION_", "AWARD_", ""};
static const char* const ed_stat_roles[MAG_ROLE_COUNT] = {"—",
                                                          "Azami can",
                                                          "Saldırı gücü",
                                                          "Hareket hızı (%)",
                                                          "Saldırı hızı (%)",
                                                          "Vuruş menzili (%)",
                                                          "Hızlandırma (yetenek bekleme)",
                                                          "Can çalma (%)"};
static const char* EdKeyLabel(int key) {
    static const struct {
        int key;
        const char* label;
    } names[] = {{KEY_SPACE, "Boşluk"}, {KEY_MOUSE_LEFT, "Sol tık"}, {KEY_MOUSE_RIGHT, "Sağ tık"}, {KEY_UP, "Yukarı ok"},
                 {KEY_DOWN, "Aşağı ok"}, {KEY_LEFT, "Sol ok"},  {KEY_RIGHT, "Sağ ok"},        {KEY_BACKSPACE, "Geri tuşu"}};
    if (key < 0 || key >= KEY_COUNT) return "(tuşsuz)";
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        if (names[i].key == key) return names[i].label;
    return mag_key_names[key];
}
static int EdStatCount(int kind) {
    if (kind == ED_ST_REGION) return ed.project.region_count;
    if (kind == ED_ST_AWARD) return ed.project.award_count;
    return kind == ED_ST_STAT ? ed.project.stat_count : kind == ED_ST_DAMAGE ? ed.project.damage_count : ed.project.ability_count;
}
static const char* EdStatName(int kind, int i) {
    if (i < 0 || i >= EdStatCount(kind)) return "";
    if (kind == ED_ST_REGION) return ed.project.regions[i].name;
    if (kind == ED_ST_AWARD) return ed.project.awards[i].name;
    return kind == ED_ST_STAT ? ed.project.stats[i].name : kind == ED_ST_DAMAGE ? ed.project.damages[i].name : ed.project.abilities[i].name;
}
static bool EdStatNameOk(int kind, const char* name) {
    if (!MagPlainName(name) || strlen(name) > 22) return EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 22).");
    if (kind == ED_ST_STAT && MagPropertyByName(name) >= 0) return EdFail("Bu ad motorun bir özelliği (health, damage, speed …); başka ad seç, görevini listeden ver.");
    if (kind == ED_ST_DAMAGE && (!strcmp(name, "type") || !strcmp(name, "taken"))) return EdFail("Bu ad kullanılamaz.");
    for (int i = 0; i < EdStatCount(kind); ++i)
        if (!strcmp(EdStatName(kind, i), name)) return EdFail("Bu ad zaten var.");
    return true;
}
static void EdStatText(const MagStatDef* d, char* out, size_t cap) {
    int n = snprintf(out, cap, "stat %s %g", d->name, d->start);
    if (d->low != 0) n += snprintf(out + n, cap - (size_t)n, " min %g", d->low);
    if (d->high != 1000000) n += snprintf(out + n, cap - (size_t)n, " max %g", d->high);
    if (d->role) snprintf(out + n, cap - (size_t)n, " as %s", mag_stat_roles[d->role]);
}
static void EdAbilityText(const MagAbilityDef* a, char* out, size_t cap) {
    int n = snprintf(out, cap, "ability %s", a->name);
    if (a->key >= 0 && a->key < KEY_COUNT) {
        char key[24];
        strcpy_s(key, sizeof(key), mag_key_names[a->key]);
        for (char* c = key; *c; ++c) *c = *c == ' ' ? '_' : (char)tolower((unsigned char)*c);
        n += snprintf(out + n, cap - (size_t)n, " key %s", key);
    }
    if (a->cooldown > 0) n += snprintf(out + n, cap - (size_t)n, " cooldown %g", a->cooldown);
    if (a->charges > 1) n += snprintf(out + n, cap - (size_t)n, " charges %d", a->charges);
    if (a->cost > 0 && a->cost_name[0]) n += snprintf(out + n, cap - (size_t)n, " cost %s %d", a->cost_name, a->cost);
    if (a->clip[0]) n += snprintf(out + n, cap - (size_t)n, " clip %s", a->clip);
    if (a->event[0]) n += snprintf(out + n, cap - (size_t)n, " event %s", a->event);
    if (a->locked) snprintf(out + n, cap - (size_t)n, " locked");
}
// Satiri yazar (ad ayni kalir); acik oda once kaydedilir.
static bool EdStatPut(int kind, const char* name, const char* line) {
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    return EdLvSave() && EdSetManifestLine(ed_stat_words[kind], name, NULL, line);
}
static bool EdStatWrite(const MagStatDef* d) {
    char line[200];
    if (d->low > d->high) return EdFail("En az, en çoktan büyük olamaz.");
    MagStatDef next = *d;
    next.start = Clamp(d->start, d->low, d->high);
    EdStatText(&next, line, sizeof(line));
    return EdStatPut(ED_ST_STAT, d->name, line);
}
static bool EdDamageWrite(const char* name, const char* resist) {
    char line[120];
    snprintf(line, sizeof(line), resist && resist[0] ? "damage %s %s" : "damage %s", name, resist ? resist : "");
    return EdStatPut(ED_ST_DAMAGE, name, line);
}
static bool EdAbilityWrite(const MagAbilityDef* a) {
    char line[400];
    EdAbilityText(a, line, sizeof(line));
    return EdStatPut(ED_ST_ABILITY, a->name, line);
}
// Yeni satir: bos bir adla (stat_1 ...); donus sirasi ya da -1.
static int EdStatAdd(int kind, const char* wanted) {
    static const char* bases[3] = {"stat", "tur", "yetenek"};
    static const int limits[3] = {MAG_STAT_LIMIT, MAG_DAMAGE_LIMIT, MAG_ABILITY_LIMIT};
    char name[32], line[120];
    if (EdStatCount(kind) >= limits[kind]) return EdFail(kind == ED_ST_STAT ? "En çok 24 stat." : kind == ED_ST_DAMAGE ? "En çok 8 hasar türü." : "En çok 16 yetenek."), -1;
    if (wanted && wanted[0])
        strcpy_s(name, sizeof(name), wanted);
    else
        for (int k = 1;; ++k) {
            snprintf(name, sizeof(name), "%s_%d", bases[kind], k);
            bool used = false;
            for (int i = 0; i < EdStatCount(kind); ++i) used |= !strcmp(EdStatName(kind, i), name);
            if (!used) break;
        }
    if (!EdStatNameOk(kind, name)) return -1;
    snprintf(line, sizeof(line), kind == ED_ST_STAT ? "stat %s 0" : kind == ED_ST_DAMAGE ? "damage %s" : "ability %s cooldown 1", name);
    if (!EdStatPut(kind, name, line)) return -1;
    return EdStatCount(kind) - 1;
}

// --- Kullanimlar: tek gezici; to NULL ise yalniz sayar, degilse degistirir -------------------------------------------------
enum { ED_ST_TILES = 1000 }; // EdStatFile: karo haritasi dosyasi
typedef struct {
    const char* s;
    int n;
} EdWord;
static bool EdWordIs(EdWord w, const char* text) {
    return (int)strlen(text) == w.n && !memcmp(w.s, text, (size_t)w.n);
}
// Sozcukte adin basladigi yer (-1: bu sozcuk basvuru degil). type: MAG_CONTENT_*, -1 project.mag, -2 olay sayfasi satiri.
static int EdStatHit(int kind, int type, const EdWord* w, int n, int i, const char* name, bool definition) {
    int len = (int)strlen(name);
    const char* word = ed_stat_words[kind];
    if (type == -1) {
        if (i == 1 && definition && EdWordIs(w[0], word) && EdWordIs(w[1], name)) return 0;
        if (kind == ED_ST_AWARD) return -1;
        if (kind == ED_ST_REGION) return i == 1 && definition && EdWordIs(w[0], "region_level") && EdWordIs(w[1], name) ? 0 : -1;
        return kind == ED_ST_STAT && i == 2 && EdWordIs(w[0], "damage") && EdWordIs(w[2], name) ? 0 : -1;
    }
    if (type == MAG_CONTENT_TEMPLATE) {
        if (kind == ED_ST_STAT) return i == 0 && EdWordIs(w[0], name) ? 0 : -1;
        return kind == ED_ST_DAMAGE && i == 1 && EdWordIs(w[0], "damage_type") && EdWordIs(w[1], name) ? 0 : -1;
    }
    if (type == MAG_CONTENT_ROOM) {
        if (kind == ED_ST_REGION) return i == 1 && EdWordIs(w[0], "region") && EdWordIs(w[1], name) ? 0 : -1;
        if (kind == ED_ST_STAT && i == 2 && n == 4 && EdWordIs(w[0], "set") && EdWordIs(w[2], name)) return 0;
        if (i < 5 || !EdWordIs(w[0], "spawn")) return -1;
        if (kind == ED_ST_STAT) return w[i].n > len && !memcmp(w[i].s, name, (size_t)len) && w[i].s[len] == '=' ? 0 : -1;
        return kind == ED_ST_DAMAGE && w[i].n == 12 + len && !memcmp(w[i].s, "damage_type=", 12) && !memcmp(w[i].s + 12, name, (size_t)len) ? 12 : -1;
    }
    if (type == -2) { // "// @rule 3 player perde ability | kosul ad 5 ; ... | eylem ad 5 ; ..."
        if (kind == ED_ST_ABILITY && i == 4 && n > 5 && EdWordIs(w[5], "ability") && EdWordIs(w[4], name)) return 0;
        if (i < 6 || !EdWordIs(w[i], name) || !(EdWordIs(w[i - 2], "|") || EdWordIs(w[i - 2], ";"))) return -1;
        char act[16] = "";
        if (w[i - 1].n > 0 && w[i - 1].n < 12) memcpy(act, w[i - 1].s, (size_t)w[i - 1].n);
        const EdRuleKind* k = EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, act);
        if (!k) k = EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, act);
        return k && k->arg == (kind == ED_ST_STAT ? 10 : kind == ED_ST_ABILITY ? 11 : kind == ED_ST_REGION ? 19 : kind == ED_ST_AWARD ? 20 : kind == ED_ST_COMPANION ? 21 : -1) ? 0 : -1;
    }
    return -1;
}
// Bir dosya: donus basvuru sayisi, -1 hata. line: ilk basvurunun satiri.
static int EdStatFile(int kind, int type, const wchar_t* path, const char* name, const char* to, int* line) {
    char* a = malloc(ED_TEXT_BYTES);
    char* b = malloc(ED_TEXT_BYTES);
    int count = 0;
    *line = 0;
    if (!a || !b || !EdRead(path, a, ED_TEXT_BYTES)) {
        free(a), free(b);
        return 0;
    }
    size_t at = 0;
    int row = 0;
    bool ok = true;
    for (const char* p = a; *p && ok;) {
        const char* end = strchr(p, '\n');
        end = end ? end + 1 : p + strlen(p);
        ++row;
        EdWord w[64];
        int n = 0;
        for (const char* q = p; q < end && n < 64;) {
            while (q < end && (unsigned char)*q <= ' ') ++q;
            const char* s = q;
            while (q < end && (unsigned char)*q > ' ') ++q;
            if (q > s) w[n++] = (EdWord){s, (int)(q - s)};
        }
        bool rule = type == MAG_CONTENT_SCRIPT || type == -2;
        if (rule && !(n > 5 && EdWordIs(w[0], "//") && EdWordIs(w[1], "@rule"))) n = 0;
        const char* from = p;
        for (int i = 0; i < n && ok; ++i) {
            int hit = EdStatHit(kind, rule ? -2 : type, w, n, i, name, to != NULL);
            if (hit < 0) continue;
            if (!count++) *line = row;
            if (!to) continue;
            size_t keep = (size_t)(w[i].s + hit - from);
            ok = at + keep + strlen(to) < ED_TEXT_BYTES;
            if (!ok) break;
            memcpy(b + at, from, keep), at += keep;
            memcpy(b + at, to, strlen(to)), at += strlen(to);
            from = w[i].s + hit + strlen(name);
        }
        size_t rest = (size_t)(end - from);
        if (ok) ok = at + rest < ED_TEXT_BYTES;
        if (ok) memcpy(b + at, from, rest), at += rest;
        p = end;
    }
    b[at] = 0;
    // Baglar (ekran; kosul: oda 'when', kapi, karo katmani, takili parca, ayar) ve sabitler: metnin her yerinde belirtec.
    char from[5][64], into[5][64];
    int swaps = 0;
    const bool binds = type == MAG_CONTENT_UI || type == MAG_CONTENT_ROOM || type == MAG_CONTENT_ANIMATION || type == MAG_CONTENT_SETTINGS || type == ED_ST_TILES ||
                       type == -1; // project.mag: basarimin kosulu
    if (binds && kind != ED_ST_DAMAGE) {
        static const char* const tails[6][5] = {{"", ".grown", ".changed", ".start"}, {NULL}, {"", ".charges", ".time"}, {"", ".value", ".max", ".percent", ".here"}, {""}, {""}};
        static const char* const heads[6] = {"STAT", "", "ABILITY", "REGION", "AWARD", "COMPANION"};
        for (int k = 0; k < 5 && tails[kind][k]; ++k, ++swaps) {
            snprintf(from[swaps], 64, "%s.%s%s", heads[kind], name, tails[kind][k]);
            snprintf(into[swaps], 64, "%s.%s%s", heads[kind], to ? to : name, tails[kind][k]);
        }
    } else if (type == MAG_CONTENT_SCRIPT || type == -2) {
        char c[40];
        MagConstantName(name, c, sizeof(c));
        snprintf(from[0], 64, "%s%s", ed_stat_prefix[kind], c);
        MagConstantName(to ? to : name, c, sizeof(c));
        snprintf(into[0], 64, "%s%s", ed_stat_prefix[kind], c);
        swaps = 1;
        if (kind == ED_ST_AWARD) // koddaki ad metindir: Award("ad"), Awarded("ad")
            for (swaps = 0; swaps < 2; ++swaps) {
                snprintf(from[swaps], 64, "Award%s(\"%s\")", swaps ? "ed" : "", name);
                snprintf(into[swaps], 64, "Award%s(\"%s\")", swaps ? "ed" : "", to ? to : name);
            }
        if (kind == ED_ST_COMPANION)
            for (swaps = 0; swaps < 2; ++swaps) {
                snprintf(from[swaps], 64, swaps ? "SetCompanion(\"%s\"" : "Companion(\"%s\")", name);
                snprintf(into[swaps], 64, swaps ? "SetCompanion(\"%s\"" : "Companion(\"%s\")", to ? to : name);
            }
    }
    for (int k = 0; k < swaps && ok; ++k) {
        bool path_word = binds;
        const char* first = EdFindToken(b, b, from[k], path_word);
        if (!first) continue;
        if (!*line)
            for (const char* p = (*line = 1, b); p < first; ++p) *line += *p == '\n';
        if (to) {
            int c = EdSwapToken(b, from[k], into[k], path_word, a, ED_TEXT_BYTES);
            ok = c >= 0;
            if (ok) count += c, strcpy_s(b, ED_TEXT_BYTES, a);
        } else
            ++count;
    }
    if (!ok) EdFail("Dosya yeniden yazılamayacak kadar büyük.");
    if (ok && to && count && !EdWriteText(path, b)) ok = EdFail("Başvuru güncellenemedi.");
    free(a), free(b);
    return ok ? count : -1;
}
// Projedeki butun basvurular. where: ilk yer ("rooms/ofis.mag:12").
static int EdStatRefs(int kind, const char* name, const char* to, char* where, size_t cap) {
    int total = 0, line = 0;
    if (where) where[0] = 0;
#define ED_ST_FILE(label, type, path)                                             \
    do {                                                                          \
        int k_ = EdStatFile(kind, type, path, name, to, &line);                   \
        if (k_ < 0) return -1;                                                    \
        if (k_ && !total && where) snprintf(where, cap, "%s:%d", label, line);    \
        total += k_;                                                              \
    } while (0)
    ED_ST_FILE("project.mag", -1, ed_manifest_path);
    for (int i = 0; i < ed.project.count; ++i) {
        const MagContent* e = &ed.project.entries[i];
        wchar_t path[1024];
        if (e->type != MAG_CONTENT_TEMPLATE && e->type != MAG_CONTENT_ROOM && e->type != MAG_CONTENT_UI && e->type != MAG_CONTENT_SCRIPT &&
            e->type != MAG_CONTENT_ANIMATION && e->type != MAG_CONTENT_SETTINGS)
            continue;
        if (MagEditorAssetPath(e->file, path, 1024)) ED_ST_FILE(e->file, (int)e->type, path);
    }
    static char tiles[MAG_LAYOUT_LIMIT][256];
    for (int i = 0, n = EdTileFiles(tiles, MAG_LAYOUT_LIMIT); i < n; ++i) { // katman kosullari
        wchar_t path[1024];
        if (MagEditorAssetPath(tiles[i], path, 1024)) ED_ST_FILE(tiles[i], ED_ST_TILES, path);
    }
    for (int i = 0, extra = EdExtraScripts(); i < extra; ++i) {
        wchar_t path[1024];
        if (MagEditorAssetPath(ed_extra_scripts[i], path, 1024)) ED_ST_FILE(ed_extra_scripts[i], (int)MAG_CONTENT_SCRIPT, path);
    }
    wchar_t dir[1100], pattern[1200];
    swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
    swprintf_s(pattern, 1200, L"%ls\\*", dir);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const wchar_t* ext = wcsrchr(f.cFileName, L'.');
            if (!ext || (_wcsicmp(ext, L".c") && _wcsicmp(ext, L".h")) || !_wcsicmp(f.cFileName, L"content.h")) continue;
            wchar_t path[1300];
            swprintf_s(path, 1300, L"%ls\\%ls", dir, f.cFileName);
            char label[80];
            snprintf(label, sizeof(label), "src/game/%.60ls", f.cFileName);
            int k = EdStatFile(kind, -2, path, name, to, &line);
            if (k && !total && where) snprintf(where, cap, "%s:%d", label, line);
            if (k > 0) total += k;
            if (k < 0) {
                FindClose(h);
                return -1;
            }
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
#undef ED_ST_FILE
    return total;
}
static bool EdStatRename(int kind, int i, const char* name) {
    char old[32], keep[256];
    strcpy_s(old, sizeof(old), EdStatName(kind, i));
    if (!old[0]) return EdFail("Satır seç.");
    if (!strcmp(old, name)) return true;
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    if (!EdStatNameOk(kind, name) || !EdLvSave()) return false;
    strcpy_s(keep, sizeof(keep), ed.loaded ? ed.file : "");
    if (EdStatRefs(kind, old, name, NULL, 0) < 0) return false;
    MagDataSession(false);
    if (!EdReopenProject(keep[0] ? keep : NULL)) return false;
    mag_project = ed.project;
    if ((kind == ED_ST_ABILITY || kind == ED_ST_REGION) && EdRulesLoad() && ed_rule_count) return EdRulesSave(); // yetenek kuralinin olay adi da tasinir
    return true;
}
static bool EdStatDelete(int kind, int i) {
    char name[32], where[200], m[300];
    strcpy_s(name, sizeof(name), EdStatName(kind, i));
    if (!name[0]) return EdFail("Satır seç.");
    if (!EdLvSave()) return false;
    int n = EdStatRefs(kind, name, NULL, where, sizeof(where));
    if (n < 0) return false;
    if (n) {
        snprintf(m, sizeof(m), "'%s' kullanılıyor (%s%s): önce oradan kaldır.", name, where, n > 1 ? " ve başka yerler" : "");
        return EdFail(m);
    }
    return EdStatPut(kind, name, "");
}
// Hazir set: korku/aksiyon oyununun olagan statlari ve iki hasar turu. Var olan ad ve gorev atlanir. Donus: eklenen satir.
static int EdStatReadySet(void) {
    static const struct {
        int kind, role;
        const char *name, *line;
    } set[] = {{ED_ST_STAT, MAG_ROLE_HEALTH, "can", "stat can 100 min 1 as health"},
               {ED_ST_STAT, MAG_ROLE_DAMAGE, "guc", "stat guc 25 as damage"},
               {ED_ST_STAT, 0, "zirh", "stat zirh 0 min -1000"},
               {ED_ST_STAT, 0, "direnc", "stat direnc 0 min -1000"},
               {ED_ST_STAT, MAG_ROLE_ATTACK_SPEED, "saldiri_hizi", "stat saldiri_hizi 100 min 10 max 500 as attack_speed"},
               {ED_ST_STAT, MAG_ROLE_SPEED, "hiz", "stat hiz 100 max 500 as speed"},
               {ED_ST_STAT, MAG_ROLE_LIFESTEAL, "can_calma", "stat can_calma 0 max 100 as lifesteal"},
               {ED_ST_STAT, MAG_ROLE_HASTE, "hizlandirma", "stat hizlandirma 0 max 500 as haste"},
               {ED_ST_DAMAGE, 0, "fiziksel", "damage fiziksel zirh"},
               {ED_ST_DAMAGE, 0, "buyu", "damage buyu direnc"}};
    int added = 0;
    for (size_t k = 0; k < sizeof(set) / sizeof(set[0]); ++k) {
        bool used = false;
        for (int i = 0; i < EdStatCount(set[k].kind); ++i) used |= !strcmp(EdStatName(set[k].kind, i), set[k].name);
        for (int i = 0; set[k].role && i < ed.project.stat_count; ++i) used |= ed.project.stats[i].role == set[k].role;
        if (used) continue;
        if (!EdStatPut(set[k].kind, set[k].name, set[k].line)) return -1;
        ++added;
    }
    return added;
}
