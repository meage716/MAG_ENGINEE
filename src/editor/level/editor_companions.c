// Yoldas (Eksikler 19): projedeki yoldaslarin adlari (kosul ve kural listeleri), nesnenin adini degistirirken kurallari ve
// COMPANION basvurulari. Motor: companions.c. editor_runtime.h icinden, editor_rules.c'den sonra.
enum { ED_COMPANIONS = 64 };
static bool EdCompanionAdd(char names[][32], int* n, const char* name, size_t bytes) {
    char one[32];
    if (!bytes || bytes >= sizeof(one) || *n >= ED_COMPANIONS) return false;
    memcpy(one, name, bytes), one[bytes] = 0;
    for (int i = 0; i < *n; ++i)
        if (!strcmp(names[i], one)) return false;
    strcpy_s(names[(*n)++], 32, one);
    return true;
}
// Yoldas olabilen yaratiklar: 'companion' alani olan sablondan ya da farktan, kuralda ya da kodda SetCompanion("ad") gecen.
static int EdCompanionNames(char names[][32]) {
    static char text[ED_TEXT_BYTES];
    static bool party[MAG_CONTENT_LIMIT];
    wchar_t path[1024];
    int n = 0;
    for (int a = 0; a < ed.project.count; ++a) {
        party[a] = false;
        if (ed.project.entries[a].type != MAG_CONTENT_TEMPLATE) continue;
        static EdTplView tpl;
        char ref[80];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        if (!EdTemplateView(ref, NULL, &tpl)) continue;
        for (int k = 0; k < tpl.count; ++k)
            if (!strcmp(tpl.f[k].key, "companion")) party[a] = strcmp(tpl.f[k].value, "0") != 0;
    }
    for (int a = 0; a < ed.project.count; ++a) {
        const MagContent* e = &ed.project.entries[a];
        if ((e->type != MAG_CONTENT_ROOM && e->type != MAG_CONTENT_SCRIPT) || !MagEditorAssetPath(e->file, path, 1024) || !EdRead(path, text, sizeof(text))) continue;
        for (const char* p = text; e->type == MAG_CONTENT_SCRIPT && (p = strstr(p, "Companion(\"")) != NULL;) {
            p += strlen("Companion(\"");
            EdCompanionAdd(names, &n, p, strcspn(p, "\"\n"));
        }
        for (const char* p = text; e->type == MAG_CONTENT_ROOM && *p;) {
            char line[512], copy[512], *w[ED_WORDS];
            const size_t len = strcspn(p, "\n");
            if (len < sizeof(line) && !strncmp(p, "spawn ", 6)) {
                memcpy(line, p, len), line[len] = 0;
                const int words = EdWords(line, copy, sizeof(copy), w);
                bool yes = words >= 5 && EdFindAsset(w[4]) >= 0 && party[EdFindAsset(w[4])];
                for (int k = 5; k < words; ++k)
                    if (!strncmp(w[k], "companion=", 10)) yes = strcmp(w[k] + 10, "0") != 0;
                if (yes) EdCompanionAdd(names, &n, w[1], strlen(w[1]));
            }
            p += len + (p[len] == '\n');
        }
    }
    return n;
}
// Nesnenin, alanin ya da yaratigin adi: oda kayitlari (EdLvRename), olay sayfasinin kurallari ve yoldas basvurulari. Kaydeder.
static bool EdObjectRename(const char* from, const char* to) {
    if (!strcmp(from, to)) return true;
    const bool creature = EdSpawnIndex(from) >= 0;
    if (!EdLvRename(from, to) || !EdLvSave()) return false;
    char keep[256], room[64];
    strcpy_s(keep, sizeof(keep), ed.file);
    strcpy_s(room, sizeof(room), ed.project.entries[ed.asset].id);
    bool touched = false;
    if (EdRulesLoad()) {
        for (int i = 0; i < ed_rule_count; ++i) {
            EdRule* r = &ed_rules[i];
            const bool here = !strcmp(r->room, room);
            if (here && !strcmp(r->object, from)) strcpy_s(r->object, sizeof(r->object), to), touched = true;
            for (int k = 0; k < r->conds + r->acts; ++k) {
                const bool cond = k < r->conds;
                char* arg = cond ? r->cond[k].arg : r->act[k - r->conds].arg;
                const EdRuleKind* d = cond ? EdRuleKindOf(ed_rule_conds, ED_RULE_COND_KINDS, r->cond[k].kind)
                                           : EdRuleKindOf(ed_rule_acts, ED_RULE_ACT_KINDS, r->act[k - r->conds].kind);
                if (!d || strcmp(arg, from) || !((here && (d->arg == 4 || d->arg == 12 || d->arg == 15)) || (creature && d->arg == 21))) continue;
                strcpy_s(arg, 32, to), touched = true;
            }
        }
        if (touched && !EdRulesSave()) return false;
    }
    char where[200];
    if (!creature || EdStatRefs(ED_ST_COMPANION, from, NULL, where, sizeof(where)) <= 0) return true;
    if (EdStatRefs(ED_ST_COMPANION, from, to, NULL, 0) < 0) return false;
    MagDataSession(false);
    if (!EdReopenProject(keep[0] ? keep : NULL)) return false;
    mag_project = ed.project;
    return true;
}
