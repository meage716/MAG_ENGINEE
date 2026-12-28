// Basarimlar editorde (Eksikler 19): project.mag'deki 'award' satirlarinin modeli. Ad kod ve kosullarda gecer (AWARD.ad,
// Award("ad")); yeniden adlandirma ve silme editor_stats.c'nin gezgini ile (ED_ST_AWARD). Ekran: level_awards_screen.c.

static bool EdAwardLine(const MagAwardDef* d, char* out, size_t cap) {
    char title[sizeof(d->title)], about[sizeof(d->about)];
    strcpy_s(title, sizeof(title), d->title);
    strcpy_s(about, sizeof(about), d->about);
    for (char* c = title; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    for (char* c = about; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    if (!MagTrimmed(title)[0]) return EdFail("Başarımın başlığı boş olamaz.");
    if (strpbrk(title, "|#") || strpbrk(about, "|#")) return EdFail("Başlıkta ve açıklamada | ve # kullanılamaz.");
    snprintf(out, cap, "award %s %s%s%s%s | %s | %s", d->name, d->cond[0] ? d->cond : "none", d->image[0] ? " " : "", d->image,
             d->hidden ? " hidden" : "", MagTrimmed(title), MagTrimmed(about));
    return true;
}
static bool EdAwardWrite(const MagAwardDef* d) {
    char line[600];
    return EdAwardLine(d, line, sizeof(line)) && EdStatPut(ED_ST_AWARD, d->name, line);
}
// Basliktan yeni basarim: adi basliktan turer. Donus sirasi ya da -1.
static int EdAwardAdd(const char* title) {
    MagAwardDef d = {0};
    char base[64];
    if (ed.project.award_count >= MAG_AWARD_LIMIT) return EdFail("En çok 64 başarım."), -1;
    if (!EdNameFromText(title, base, sizeof(base))) strcpy_s(base, sizeof(base), "basarim");
    base[18] = 0;
    for (size_t n = strlen(base); n && base[n - 1] == '_';) base[--n] = 0;
    for (int k = 1; k < 100; ++k) {
        snprintf(d.name, sizeof(d.name), k > 1 ? "%.18s_%d" : "%.18s", base, k);
        bool used = false;
        for (int i = 0; i < ed.project.award_count; ++i) used |= !strcmp(ed.project.awards[i].name, d.name);
        if (!used) break;
    }
    if (!EdStatNameOk(ED_ST_AWARD, d.name)) return -1;
    MagTextCut(d.title, sizeof(d.title), title);
    return EdAwardWrite(&d) ? ed.project.award_count - 1 : -1;
}
// Listedeki sira = ekrandaki sira: iki komsu satir project.mag'de yer degistirir.
static bool EdAwardMove(int award, int step) {
    const int to = award + step;
    if (award < 0 || award >= ed.project.award_count || to < 0 || to >= ed.project.award_count) return EdFail("Daha fazla taşınamaz.");
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    const int first = ed.project.awards[award < to ? award : to].line, second = ed.project.awards[award < to ? to : award].line;
    char keep[256], *text = malloc(ED_MANIFEST_BYTES), *out = malloc(ED_MANIFEST_BYTES);
    bool ok = text && out && EdLvSave() && EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES);
    const char *at[2] = {0}, *end[2] = {0};
    if (ok) {
        int line = 1;
        for (const char* p = text; *p; ++line) {
            const char* stop = p + strcspn(p, "\r\n");
            if (line == first) at[0] = p, end[0] = stop;
            if (line == second) at[1] = p, end[1] = stop;
            p = strchr(p, '\n');
            if (!p) break;
            ++p;
        }
        ok = at[0] && at[1];
    }
    if (ok) {
        snprintf(out, ED_MANIFEST_BYTES, "%.*s%.*s%.*s%.*s%s", (int)(at[0] - text), text, (int)(end[1] - at[1]), at[1],
                 (int)(at[1] - end[0]), end[0], (int)(end[0] - at[0]), at[0], end[1]);
        strcpy_s(keep, sizeof(keep), ed.loaded ? ed.file : "");
        ok = EdWriteText(ed_manifest_path, out) && EdReopenProject(keep[0] ? keep : NULL);
        if (ok) mag_project = ed.project;
    }
    free(text), free(out);
    return ok || EdFail("project.mag yazılamadı.");
}
