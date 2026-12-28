// Bolgeler editorde (Eksikler 16): project.mag'deki 'region' ve 'region_level' satirlarinin modeli. Bolge = birkac odanin
// ortak "bozulmasi": bir sayac zamanla dolar, esikleri gecince goruntu, ses ve dusmanlar degisir. Yeni bolge sayacini da
// ekler ve uc duzeyle hazir gelir; duzey eklemek / silmek esikleri ve gorunusleri birlikte kaydirir. Ad degistirme ve silme
// editor_stats.c'nin gezgini ile (ED_ST_REGION). Ekran: level_regions_screen.c (Veritabani -> Bolgeler).

static void EdRegionText(const MagRegionDef* d, char* out, size_t cap) {
    int n = snprintf(out, cap, "region %s", d->name);
    if (strcmp(d->name, d->value_name)) n += snprintf(out + n, cap - (size_t)n, " value %s", d->value_name);
    n += snprintf(out + n, cap - (size_t)n, " rate %g max %d levels", d->rate, d->maximum);
    for (int i = 0; i < d->level_count; ++i) n += snprintf(out + n, cap - (size_t)n, " %d", d->levels[i]);
    if (d->health) n += snprintf(out + n, cap - (size_t)n, " health %d", d->health);
    if (d->damage) n += snprintf(out + n, cap - (size_t)n, " damage %d", d->damage);
    if (d->speed) n += snprintf(out + n, cap - (size_t)n, " speed %d", d->speed);
    if (d->event[0]) snprintf(out + n, cap - (size_t)n, " event %s", d->event);
}
static bool EdRegionWrite(const MagRegionDef* d) {
    char line[400];
    if (!d->level_count) return EdFail("En az bir düzey gerekir.");
    for (int i = 0; i < d->level_count; ++i)
        if (d->levels[i] < 1 || d->levels[i] > d->maximum || (i && d->levels[i] <= d->levels[i - 1]))
            return EdFail("Eşikler artan sırada olmalı (1 ile en çok değer arasında).");
    EdRegionText(d, line, sizeof(line));
    return EdStatPut(ED_ST_REGION, d->name, line);
}
// Duzeyin satiri: yalniz verilen alanlar; hicbiri yoksa satir silinir (bir onceki duzeyle ayni gorunur).
static bool EdRegionLevelWrite(const char* region, int level, const MagRegionLevel* l) {
    char line[600], key[8];
    snprintf(key, sizeof(key), "%d", level);
    int n = snprintf(line, sizeof(line), "region_level %s %d", region, level);
    const int head = n;
    if (l->vignette >= 0) n += snprintf(line + n, sizeof(line) - (size_t)n, " vignette %d", l->vignette);
    if (l->grain >= 0) n += snprintf(line + n, sizeof(line) - (size_t)n, " grain %d", l->grain);
    if (l->darkness >= 0) n += snprintf(line + n, sizeof(line) - (size_t)n, " darkness %d", l->darkness);
    if (l->pixel >= 0) n += snprintf(line + n, sizeof(line) - (size_t)n, " pixel %d", l->pixel);
    if (l->grade[0]) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " grade %s", l->grade);
        if (l->amount >= 0 && l->grade[0] == '@') n += snprintf(line + n, sizeof(line) - (size_t)n, " %d", l->amount);
    }
    if (l->ambience[0]) n += snprintf(line + n, sizeof(line) - (size_t)n, " ambience %s", l->ambience);
    if (l->music[0]) n += snprintf(line + n, sizeof(line) - (size_t)n, " music %s", l->music);
    if (l->particles != -1) n += snprintf(line + n, sizeof(line) - (size_t)n, " particles %s", l->particles < 0 ? "none" : mag_particle_presets[l->particles].name);
    if (ed.playing) return EdFail("Önce önizlemeyi durdur.");
    return EdLvSave() && EdSetManifestLine("region_level", region, key, n > head ? line : "");
}
static const MagRegionLevel ed_region_same = {-1, -1, -1, -1, -1, -1, 0, "", "", ""}; // butun alanlar onceki duzeyden
// Duzeyde gorunen deger: verilmeyen alan onceki duzeylerden (regions.c MagRegionLook ile ayni kural).
static MagRegionLevel EdRegionShown(const MagRegionDef* d, int level) {
    MagRegionLevel out = {0, 0, 0, 0, 100, -2, 0, "none", "none", "none"};
    for (int i = 0; i <= level && i <= d->level_count; ++i) {
        const MagRegionLevel* l = &d->look[i];
        if (!l->line) continue;
        if (l->vignette >= 0) out.vignette = l->vignette;
        if (l->grain >= 0) out.grain = l->grain;
        if (l->darkness >= 0) out.darkness = l->darkness;
        if (l->pixel >= 0) out.pixel = l->pixel;
        if (l->particles != -1) out.particles = l->particles;
        if (l->grade[0]) strcpy_s(out.grade, sizeof(out.grade), l->grade), out.amount = l->amount >= 0 ? l->amount : 100;
        if (l->ambience[0]) strcpy_s(out.ambience, sizeof(out.ambience), l->ambience);
        if (l->music[0]) strcpy_s(out.music, sizeof(out.music), l->music);
    }
    return out;
}
// Yeni bolge: sayaci (ayni adla), uc esigi ve giderek bozulan goruntusuyle. Donus sirasi ya da -1.
static int EdRegionAdd(const char* wanted) {
    static const int look[3][3] = {{20, 10, 0}, {35, 20, 10}, {50, 35, 25}}; // kose, gren, karanlik
    char name[32];
    if (ed.project.region_count >= MAG_REGION_LIMIT) return EdFail("En çok 16 bölge."), -1;
    if (ed.playing) return EdFail("Önce önizlemeyi durdur."), -1;
    for (int k = 1;; ++k) {
        if (wanted && wanted[0]) strcpy_s(name, sizeof(name), wanted);
        else snprintf(name, sizeof(name), "bolge_%d", k);
        bool used = false;
        for (int i = 0; i < ed.project.region_count; ++i) used |= !strcmp(ed.project.regions[i].name, name);
        for (int i = 0; i < ed.project.flag_count; ++i) used |= !strcmp(ed.project.flags[i], name);
        if (!used) break;
        if (wanted && wanted[0]) return EdFail("Bu ad zaten var."), -1;
    }
    if (!EdStatNameOk(ED_ST_REGION, name) || !EdLvSave()) return -1;
    bool value = false;
    for (int i = 0; i < ed.project.value_count; ++i) value |= !strcmp(ed.project.values[i], name);
    if (!value && !EdAddGameName(name, false)) return -1;
    MagRegionDef d = {.rate = 1, .maximum = 100, .levels = {25, 50, 75}, .level_count = 3};
    strcpy_s(d.name, sizeof(d.name), name);
    strcpy_s(d.value_name, sizeof(d.value_name), name);
    if (!EdRegionWrite(&d)) return -1;
    for (int k = 0; k < 3; ++k) {
        MagRegionLevel l = ed_region_same;
        l.vignette = look[k][0], l.grain = look[k][1];
        if (look[k][2]) l.darkness = look[k][2];
        if (!EdRegionLevelWrite(name, k + 1, &l)) return -1;
    }
    for (int i = 0; i < ed.project.region_count; ++i)
        if (!strcmp(ed.project.regions[i].name, name)) return i;
    return -1;
}
// Sona yeni esik: son esik ile en cok deger arasinin ortasi.
static bool EdRegionAddLevel(int region) {
    if (region < 0 || region >= ed.project.region_count) return EdFail("Bölge seç.");
    MagRegionDef d = ed.project.regions[region];
    if (d.level_count == MAG_REGION_LEVELS) return EdFail("Bir bölgede en çok 8 düzey.");
    const int last = d.level_count ? d.levels[d.level_count - 1] : 0, next = last + (d.maximum - last + 1) / 2;
    if (next <= last || next > d.maximum) return EdFail("Son eşik en çok değerde: önce “En çok” değerini büyüt.");
    d.levels[d.level_count++] = next;
    return EdRegionWrite(&d);
}
// level (1..): duzey silinir, sonrakiler bir asagi kayar.
static bool EdRegionDropLevel(int region, int level) {
    if (region < 0 || region >= ed.project.region_count) return EdFail("Bölge seç.");
    MagRegionDef d = ed.project.regions[region];
    if (level < 1 || level > d.level_count) return EdFail("Düzey seç.");
    if (d.level_count == 1) return EdFail("En az bir düzey gerekir: istersen bölgeyi sil.");
    for (int k = level; k <= d.level_count; ++k)
        if (!EdRegionLevelWrite(d.name, k, k < d.level_count ? &d.look[k + 1] : &ed_region_same)) return false;
    for (int k = level - 1; k + 1 < d.level_count; ++k) d.levels[k] = d.levels[k + 1];
    --d.level_count;
    return EdRegionWrite(&d);
}
static bool EdRegionDelete(int region) {
    char name[32], where[200], m[300];
    if (region < 0 || region >= ed.project.region_count) return EdFail("Bölge seç.");
    strcpy_s(name, sizeof(name), ed.project.regions[region].name);
    if (!EdLvSave()) return false;
    const int n = EdStatRefs(ED_ST_REGION, name, NULL, where, sizeof(where));
    if (n < 0) return false;
    if (n) {
        snprintf(m, sizeof(m), "'%s' kullanılıyor (%s%s): önce oradan kaldır.", name, where, n > 1 ? " ve başka yerler" : "");
        return EdFail(m);
    }
    return EdSetManifestLine("region_level", name, NULL, "") && EdStatPut(ED_ST_REGION, name, ""); // sayac kalir: baska yerde okunabilir
}
static bool EdRegionRename(int region, const char* name) {
    if (region < 0 || region >= ed.project.region_count) return EdFail("Bölge seç.");
    MagRegionDef d = ed.project.regions[region];
    if (!strcmp(d.name, name)) return true;
    if (!EdStatNameOk(ED_ST_REGION, name)) return false;
    // Sayacin adi degismez: satirda acik yazilir, yeni ad onu aramasin.
    char line[400];
    int n = snprintf(line, sizeof(line), "region %s value %s", d.name, d.value_name);
    char whole[400];
    MagRegionDef plain = d;
    strcpy_s(plain.value_name, sizeof(plain.value_name), plain.name);
    EdRegionText(&plain, whole, sizeof(whole));
    snprintf(line + n, sizeof(line) - (size_t)n, "%s", whole + 7 + strlen(d.name));
    if (!EdLvSave() || !EdSetManifestLine("region", d.name, NULL, line)) return false;
    return EdStatRename(ED_ST_REGION, region, name);
}
