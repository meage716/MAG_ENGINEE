// Paket paylasimi (Asama 25.11d): secilen icerikler (sablon, ekran, esya, karakter, animasyon, gorsel, ses ...) ve
// bagimliliklari (@tur.ad basvurulari, zincirle) tek .magpaket dosyasina yazilir; baska projede ice aktarilir.
// Bicim: "MAGPACK 1\n", her icerik icin "entry <tur> <kimlik> <dosya> <bayt>\n" + dosyanin baytlari + "\n", sonda "end\n".
// Ice aktarma: ayni kimlik ayni icerikle varsa atlanir; farkliysa yeni ad (_2, _3 ...) verilir ve paketteki metin
// dosyalarindaki basvurular yeni ada cevrilir. Dosya yolu cakisirsa dosya adi da degisir.
#define ED_PACK_LIMIT 128
static bool EdPackText(const char* file) {
    const char* ext = strrchr(file, '.');
    return ext && (!_stricmp(ext, ".mag") || !_stricmp(ext, ".animag") || !_stricmp(ext, ".magc") || !_stricmp(ext, ".txt"));
}
static bool EdPackReadFile(const wchar_t* path, u8** data, size_t* bytes) {
    *data = NULL, *bytes = 0;
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    _fseeki64(f, 0, SEEK_END);
    long long n = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    bool ok = n >= 0 && n <= 64ll * 1024 * 1024 && (*data = malloc((size_t)n + 1)) != NULL && fread(*data, 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    if (!ok) {
        free(*data);
        *data = NULL;
        return false;
    }
    (*data)[n] = 0;
    *bytes = (size_t)n;
    return true;
}
static const char* EdFindToken(const char* text, const char* from, const char* token, bool path); // editor_content.c
// Esyanin @ olmadan gecisi: kosullarda ITEM.item.anahtar ve item|item.anahtar|.
static bool EdPackUsesItem(const char* text, const char* id) {
    char cond[80];
    snprintf(cond, sizeof(cond), "ITEM.%s", id);
    return EdFindToken(text, text, cond, true) || EdFindToken(text, text, id, true);
}
// Oyunun olayi ya da sayisi: GAME.ad, konusma kurali ve etkisi |ad|, yazida {value ad}.
static bool EdPackUsesName(const char* text, const char* name) {
    char token[80];
    snprintf(token, sizeof(token), "GAME.%s", name);
    if (EdFindToken(text, text, token, true)) return true;
    snprintf(token, sizeof(token), "|%s|", name);
    if (strstr(text, token)) return true;
    snprintf(token, sizeof(token), "{value %s}", name);
    return strstr(text, token) != NULL;
}
// Statlar, hasar turleri, yetenekler ve bolgeler (Eksikler 16): paketteki metinlerde adi gecen tanimlar project.mag'den tasinir.
static bool EdPackRuleWord(const char* word) {
    return !strcmp(word, "stat") || !strcmp(word, "damage") || !strcmp(word, "ability") || !strcmp(word, "region") || !strcmp(word, "region_level");
}
static bool EdPackUsesRule(const char* text, const char* word, const char* name) {
    char token[80];
    if (!strcmp(word, "stat") || !strcmp(word, "damage")) return EdFindToken(text, text, name, false) != NULL; // sablonda satir basi, saldirida 'type'
    snprintf(token, sizeof(token), "%s.%s", word[0] == 'a' ? "ABILITY" : "REGION", name);
    for (const char* p = text; (p = strstr(p, token)) != NULL; ++p) {
        const char after = p[strlen(token)]; // ".percent", ">=2", "}" olur; ad surmez
        if (!((after >= 'a' && after <= 'z') || (after >= '0' && after <= '9') || after == '_')) return true;
    }
    return false;
}
static int EdPackRegion(const char* name) {
    for (int k = 0; k < ed.project.region_count; ++k)
        if (!strcmp(ed.project.regions[k].name, name)) return k;
    return -1;
}
static void EdPackTake(int* out, int* count, int cap, const char* ref) {
    const int a = ref[0] == '@' ? EdFindAsset(ref) : -1;
    bool have = a < 0;
    for (int k = 0; k < *count; ++k) have |= out[k] == a;
    if (!have && *count < cap) out[(*count)++] = a;
}
// Secim + bagimliliklar (sirasi: secilenler, sonra bulunanlar). Odalar, betik ve ayarlar pakete girmez.
static int EdPackDeps(const int* assets, int n, int* out, int cap) {
    int count = 0;
    for (int i = 0; i < n && count < cap; ++i) {
        bool dup = false;
        for (int k = 0; k < count; ++k) dup |= out[k] == assets[i];
        if (!dup && assets[i] >= 0 && assets[i] < ed.project.count) out[count++] = assets[i];
    }
    for (int i = 0; i < count; ++i) {
        const MagContent* c = &ed.project.entries[out[i]];
        int linked[2 + MAG_SOUND_ALT_LIMIT], links = 0; // project.mag baglari: gorselin paleti ve kabartisi, sesin cesitleri
        if (c->type == MAG_CONTENT_IMAGE) linked[links++] = EdPaletteAsset(out[i]), linked[links++] = EdReliefAsset(out[i]);
        for (int k = 0; c->type == MAG_CONTENT_SOUND && k < ed.project.sound_option_count; ++k) {
            const MagSoundOption* o = &ed.project.sound_options[k];
            if (strcmp(o->sound + 1, c->id)) continue;
            for (int a = 0; a < o->alt_count && links < 1 + MAG_SOUND_ALT_LIMIT; ++a) linked[links++] = EdFindAsset(o->alts[a]);
        }
        for (int l = 0; l < links; ++l) {
            bool have = linked[l] < 0;
            for (int k = 0; k < count; ++k) have |= out[k] == linked[l];
            if (!have && count < cap) out[count++] = linked[l];
        }
        if (!EdPackText(c->file)) continue;
        wchar_t path[1024];
        u8* data;
        size_t bytes;
        if (!MagEditorAssetPath(c->file, path, 1024) || !EdPackReadFile(path, &data, &bytes)) continue;
        for (int a = 0; a < ed.project.count && count < cap; ++a) {
            const MagContentType kind = ed.project.entries[a].type;
            if (a == out[i] || (kind != MAG_CONTENT_ITEM && kind != MAG_CONTENT_QUEST)) continue;
            if (kind == MAG_CONTENT_QUEST) { // kosul: QUEST.quest.x
                char cond[80];
                snprintf(cond, sizeof(cond), "QUEST.%s", ed.project.entries[a].id);
                if (!EdFindToken((const char*)data, (const char*)data, cond, true)) continue;
            } else if (!EdPackUsesItem((const char*)data, ed.project.entries[a].id)) continue;
            bool have = false;
            for (int k = 0; k < count; ++k) have |= out[k] == a;
            if (!have) out[count++] = a;
        }
        for (int k = 0; k < ed.project.region_count; ++k) { // bolgenin renk tablosu ve sesleri
            const MagRegionDef* d = &ed.project.regions[k];
            if (!EdPackUsesRule((const char*)data, "region", d->name)) continue;
            for (int l = 0; l <= d->level_count; ++l)
                EdPackTake(out, &count, cap, d->look[l].grade), EdPackTake(out, &count, cap, d->look[l].ambience), EdPackTake(out, &count, cap, d->look[l].music);
        }
        for (const char* p = (const char*)data; (p = strchr(p, '@')) != NULL; ++p) {
            char ref[80];
            size_t m = 0;
            while (m < 70 && ((p[m + 1] >= 'a' && p[m + 1] <= 'z') || (p[m + 1] >= '0' && p[m + 1] <= '9') || p[m + 1] == '_' ||
                              p[m + 1] == '.' || p[m + 1] == '-'))
                ref[m + 1] = p[m + 1], ++m;
            while (m && ref[m] == '.') --m; // cumle sonu noktasi
            if (!m) continue;
            ref[0] = '@';
            ref[m + 1] = 0;
            int a = EdFindAsset(ref);
            if (a < 0) continue;
            MagContentType t = ed.project.entries[a].type;
            if (t == MAG_CONTENT_ROOM || t == MAG_CONTENT_SCRIPT || t == MAG_CONTENT_SETTINGS) continue;
            bool have = false;
            for (int k = 0; k < count; ++k) have |= out[k] == a;
            if (!have && count < cap) out[count++] = a;
        }
        free(data);
    }
    return count;
}
// project.mag'in icerige bagli satirlari (palette, relief, tempo, vary, alt, caption): ilk basvurusu pakette olanlar "line ..." diye yazilir.
static bool EdPackLineWord(const char* word) {
    return !strcmp(word, "palette") || !strcmp(word, "relief") || !strcmp(word, "tempo") || !strcmp(word, "vary") || !strcmp(word, "alt") || !strcmp(word, "caption");
}
enum { ED_PACK_LINE = 480 }; // paketteki project.mag satiri
static bool EdPackLines(FILE* f, const int* all, int count) {
    char* text = malloc(ED_MANIFEST_BYTES);
    bool ok = text && EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES);
    for (char *context = NULL, *line = ok ? strtok_s(text, "\r\n", &context) : NULL; line && ok; line = strtok_s(NULL, "\r\n", &context)) {
        char word[16] = "", ref[80] = "";
        if (sscanf_s(line, "%15s %79s", word, (unsigned)sizeof(word), ref, (unsigned)sizeof(ref)) != 2 || !EdPackLineWord(word) || strlen(line) > ED_PACK_LINE) continue;
        for (int i = 0; i < count; ++i)
            if (!strcmp(ref + 1, ed.project.entries[all[i]].id)) {
                ok = fprintf(f, "line %s\n", line) > 0;
                break;
            }
    }
    free(text);
    bool* used = calloc((size_t)(ed.project.flag_count + ed.project.value_count) + 1, 1); // kosul ve etkilerin olaylari, sayilari
    for (int i = 0; i < count && ok && used; ++i) {
        const MagContent* c = &ed.project.entries[all[i]];
        wchar_t path[1024];
        u8* data;
        size_t bytes;
        if (!EdPackText(c->file) || !MagEditorAssetPath(c->file, path, 1024) || !EdPackReadFile(path, &data, &bytes)) continue;
        for (int k = 0; k < ed.project.flag_count + ed.project.value_count && ok; ++k) {
            const bool flag = k < ed.project.flag_count;
            const char* name = flag ? ed.project.flags[k] : ed.project.values[k - ed.project.flag_count];
            if (used[k] || !EdPackUsesName((const char*)data, name)) continue;
            used[k] = true;
            ok = fprintf(f, "line %s %s\n", flag ? "flag" : "value", name) > 0;
        }
        free(data);
    }
    text = ok && used ? malloc(ED_MANIFEST_BYTES) : NULL; // stat, hasar, yetenek, bolge: once ayrilmis satirlar, sonra yazilir
    ok = ok && used && text && EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES);
    char* line[MAG_STAT_LIMIT + MAG_DAMAGE_LIMIT + MAG_ABILITY_LIMIT + MAG_REGION_LIMIT * (MAG_REGION_LEVELS + 2)];
    char word[sizeof(line) / sizeof(*line)][16], name[sizeof(line) / sizeof(*line)][80];
    bool take[sizeof(line) / sizeof(*line)] = {0};
    int lines = 0;
    for (char *context = NULL, *p = ok ? strtok_s(text, "\r\n", &context) : NULL; p; p = strtok_s(NULL, "\r\n", &context))
        if (lines < (int)(sizeof(line) / sizeof(*line)) && strlen(p) <= ED_PACK_LINE &&
            sscanf_s(p, "%15s %79s", word[lines], (unsigned)sizeof(word[0]), name[lines], (unsigned)sizeof(name[0])) == 2 && EdPackRuleWord(word[lines]))
            line[lines++] = p;
    for (int i = 0; i < count && ok; ++i) {
        const MagContent* c = &ed.project.entries[all[i]];
        wchar_t path[1024];
        u8* data;
        size_t bytes;
        if (!EdPackText(c->file) || !MagEditorAssetPath(c->file, path, 1024) || !EdPackReadFile(path, &data, &bytes)) continue;
        for (int k = 0; k < lines; ++k) take[k] = take[k] || EdPackUsesRule((const char*)data, word[k], name[k]);
        free(data);
    }
    for (int k = lines - 1; k >= 0; --k) // hasarin direnc stati, yetenegin bedeli
        for (int s = 0; take[k] && s < lines && strcmp(word[k], "stat"); ++s)
            if (!strcmp(word[s], "stat") && EdFindToken(line[k], line[k], name[s], false)) take[s] = true;
    for (int k = 0; k < lines && ok; ++k) {
        if (!take[k]) continue;
        const int region = !strcmp(word[k], "region") ? EdPackRegion(name[k]) : -1;
        const int value = region >= 0 ? ed.project.regions[region].value : -1;
        if (value >= 0 && !used[ed.project.flag_count + value]) { // sayaci once
            used[ed.project.flag_count + value] = true;
            ok = fprintf(f, "line value %s\n", ed.project.values[value]) > 0;
        }
        ok = ok && fprintf(f, "line %s\n", line[k]) > 0;
    }
    free(text);
    free(used);
    return ok;
}
// Disa aktar. Donus: yazilan icerik sayisi (-1 hata).
static int EdPackExport(const int* assets, int n, const wchar_t* target) {
    static int all[ED_PACK_LIMIT];
    int count = EdPackDeps(assets, n, all, ED_PACK_LIMIT);
    if (!count) return EdFail("Pakete girecek içerik seç."), -1;
    FILE* f = NULL;
    if (_wfopen_s(&f, target, L"wb") || !f) return EdFail("Paket dosyası yazılamadı."), -1;
    bool ok = fputs("MAGPACK 1\n", f) >= 0;
    for (int i = 0; i < count && ok; ++i) {
        const MagContent* c = &ed.project.entries[all[i]];
        wchar_t path[1024];
        u8* data = NULL;
        size_t bytes = 0;
        ok = MagEditorAssetPath(c->file, path, 1024) && EdPackReadFile(path, &data, &bytes);
        if (!ok) {
            char m[160];
            snprintf(m, sizeof(m), "Okunamadı: %s", c->file);
            EdFail(m);
            break;
        }
        ok = fprintf(f, "entry %s %s %s %zu\n", mag_content_types[c->type], c->id, c->file, bytes) > 0 &&
             fwrite(data, 1, bytes, f) == bytes && fputc('\n', f) != EOF;
        free(data);
    }
    for (int i = 0; i < count && ok; ++i) { // yazi tipinin TTF/OTF dosyasi ve lisansi: tanimdan sonra, "extra <sahibi> ..."
        char files[2][256];
        const int extras = EdFontFiles(all[i], files);
        for (int k = 0; k < extras && ok; ++k) {
            wchar_t path[1024];
            u8* data = NULL;
            size_t bytes = 0;
            ok = MagEditorAssetPath(files[k], path, 1024) && EdPackReadFile(path, &data, &bytes) &&
                 fprintf(f, "extra %s %s %zu\n", ed.project.entries[all[i]].id, files[k], bytes) > 0 && fwrite(data, 1, bytes, f) == bytes &&
                 fputc('\n', f) != EOF;
            if (!ok) {
                char m[320];
                snprintf(m, sizeof(m), "Yazı tipi dosyası okunamadı: %s", files[k]);
                EdFail(m);
            }
            free(data);
        }
    }
    ok = ok && EdPackLines(f, all, count) && fputs("end\n", f) >= 0;
    ok = fclose(f) == 0 && ok;
    if (!ok) {
        DeleteFileW(target);
        if (!ed.error[0]) EdFail("Paket dosyası yazılamadı.");
        return -1;
    }
    return count;
}
typedef struct {
    int type;
    char id[64], file[256], id_new[64], file_new[256];
    size_t at, bytes;
    bool skip;
} EdPackEntry;
enum { ED_PACK_EXTRAS = 32 }; // en cok 15 yazi tipi, ikiser dosya
typedef struct {
    int owner; // EdPackEntry sirasi
    char file[256], file_new[256];
    size_t at, bytes;
    bool have; // projede ayni dosya zaten var
} EdPackExtra;
static bool EdPackLicense(const char* file) {
    const size_t n = strlen(file);
    return n > 8 && !_stricmp(file + n - 8, ".OFL.txt");
}
static bool EdPackExtraName(const char* file) { // guvenli yol: .ttf, .otf ya da .OFL.txt
    char check[256];
    strcpy_s(check, sizeof(check), file);
    if (EdPackLicense(file)) strcpy_s(check + strlen(check) - 8, 9, ".mag");
    else if (_stricmp(strrchr(file, '.') ? strrchr(file, '.') : "", ".ttf") && _stricmp(strrchr(file, '.') ? strrchr(file, '.') : "", ".otf")) return false;
    return MagContentFile(check, MAG_CONTENT_FONT);
}
static int EdPackSame(const char* file, const u8* bytes, size_t n) { // 0 dosya yok, 1 ayni icerik, 2 farkli
    wchar_t path[1024];
    u8* old;
    size_t old_bytes;
    if (!MagEditorAssetPath(file, path, 1024) || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return 0;
    if (!EdPackReadFile(path, &old, &old_bytes)) return 2;
    const bool same = old_bytes == n && !memcmp(old, bytes, n);
    free(old);
    return same ? 1 : 2;
}
// Yazi tipi tanimindaki 'file' satirini yeni dosya adina cevirir.
static void EdPackFontFile(char* text, size_t cap, const char* file) {
    for (char* p = text; *p;) {
        char* end = p + strcspn(p, "\r\n");
        if (!strncmp(p, "file ", 5)) {
            const size_t rest = strlen(end), len = strlen(file);
            if ((size_t)(p + 5 - text) + len + rest + 1 > cap) return;
            memmove(p + 5 + len, end, rest + 1);
            memcpy(p + 5, file, len);
            return;
        }
        p = end + strspn(end, "\r\n");
    }
}
// Metindeki "@eski" basvurularini "@yeni" yapar (kimlik karakteri devam ediyorsa dokunmaz); esyada ITEM.eski ve |eski| de.
static void EdPackSwap(char* text, size_t cap, const char* lead, const char* from, const char* to) {
    char a[80], b[80];
    snprintf(a, sizeof(a), "%s%s", lead, from);
    snprintf(b, sizeof(b), "%s%s", lead, to);
    size_t la = strlen(a), lb = strlen(b);
    char* p = text;
    while ((p = strstr(p, a)) != NULL) {
        char next = p[la];
        if ((next >= 'a' && next <= 'z') || (next >= '0' && next <= '9') || next == '_' || next == '-') {
            p += la;
            continue;
        }
        if (strlen(text) + lb - la + 1 > cap) return;
        memmove(p + lb, p + la, strlen(p + la) + 1);
        memcpy(p, b, lb);
        p += lb;
    }
}
static void EdPackRename(char* text, size_t cap, const char* from, const char* to) {
    EdPackSwap(text, cap, "@", from, to);
    if (!strncmp(from, "item.", 5)) EdPackSwap(text, cap, "ITEM.", from, to), EdPackSwap(text, cap, "|", from, to);
    if (!strncmp(from, "quest.", 6)) EdPackSwap(text, cap, "QUEST.", from, to);
}
// Ice aktar. Donus: eklenen sayisi (-1 hata); report: kisa ozet.
// Paketteki stat, hasar, yetenek ve bolge satirlari: projede ayni adla yoksa eklenir (varsa projeninki kalir). late: iceriklerden sonra
// (bolgeler; gorunuslerindeki sesler ve renk tablolari eklenmis olur).
static const char* ed_pack_rename[ED_PACK_LIMIT][2];
static int ed_pack_renames;
static void EdPackImportRules(const char* data, size_t at, size_t bytes, char* text, bool late) {
    static char fresh[MAG_REGION_LIMIT][32]; // bu paketten eklenen bolgeler: duzeyleri de gelir
    static int fresh_count;
    if (!late) fresh_count = 0;
    while (at < bytes && !strncmp(data + at, "line ", 5)) {
        const char* end = memchr(data + at, '\n', bytes - at);
        const size_t len = end ? (size_t)(end - data) - at - 5 : 0;
        if (!end || len > ED_PACK_LINE) return;
        memcpy(text, data + at + 5, len);
        text[len] = 0;
        at += len + 6;
        char word[16] = "", name[80] = "", level[16] = "";
        if (sscanf_s(text, "%15s %79s %15s", word, (unsigned)sizeof(word), name, (unsigned)sizeof(name), level, (unsigned)sizeof(level)) < 2) continue;
        const bool region = !strncmp(word, "region", 6);
        if (!EdPackRuleWord(word) && strcmp(word, "value")) continue;
        if (!strcmp(word, "value")) {
            bool have = false;
            for (int k = 0; k < ed.project.value_count; ++k) have |= !strcmp(ed.project.values[k], name);
            for (int k = 0; k < ed.project.flag_count; ++k) have |= !strcmp(ed.project.flags[k], name);
            if (late && !have) (void)EdAddGameName(name, false);
            continue;
        }
        if (region != late) continue;
        for (int r = 0; r < ed_pack_renames; ++r) EdPackRename(text, 4096, ed_pack_rename[r][0], ed_pack_rename[r][1]);
        bool have = false;
        for (int k = 0; !strcmp(word, "stat") && k < ed.project.stat_count; ++k) have |= !strcmp(ed.project.stats[k].name, name);
        for (int k = 0; !strcmp(word, "damage") && k < ed.project.damage_count; ++k) have |= !strcmp(ed.project.damages[k].name, name);
        for (int k = 0; !strcmp(word, "ability") && k < ed.project.ability_count; ++k) have |= !strcmp(ed.project.abilities[k].name, name);
        if (!strcmp(word, "region")) have = EdPackRegion(name) >= 0;
        if (!strcmp(word, "region_level")) {
            have = true;
            for (int k = 0; k < fresh_count; ++k) have &= strcmp(fresh[k], name) != 0;
        }
        if (have) continue;
        if (!EdSetManifestLine(word, name, !strcmp(word, "region_level") ? level : NULL, text)) continue; // Sorunlar soyler
        if (!strcmp(word, "region") && fresh_count < MAG_REGION_LIMIT) strcpy_s(fresh[fresh_count++], sizeof(fresh[0]), name);
    }
}
static int EdPackImport(const wchar_t* source, char* report, size_t rcap) {
    report[0] = 0;
    u8* data;
    size_t bytes;
    if (!EdPackReadFile(source, &data, &bytes)) return EdFail("Paket okunamadı."), -1;
    static EdPackEntry e[ED_PACK_LIMIT];
    static EdPackExtra extra[ED_PACK_EXTRAS];
    int n = 0, extras = 0;
    size_t at = 0, lines = 0;
    bool ok = bytes > 10 && !memcmp(data, "MAGPACK 1\n", 10);
    at = 10;
    while (ok && at < bytes) {
        const char* line = (const char*)data + at;
        const char* end = memchr(line, '\n', bytes - at);
        if (!end) {
            ok = false;
            break;
        }
        if (!strncmp(line, "end\n", 4)) break;
        if (!strncmp(line, "line ", 5)) { // project.mag satiri (icerikler eklendikten sonra yazilir)
            if (!lines) lines = at;
            at = (size_t)(end - (const char*)data) + 1;
            continue;
        }
        if (!strncmp(line, "extra ", 6)) { // yazi tipinin yanindaki dosya
            char owner[64];
            EdPackExtra* q = &extra[extras];
            memset(q, 0, sizeof(*q));
            q->owner = -1;
            ok = extras < ED_PACK_EXTRAS && sscanf_s(line, "extra %63s %255s %zu", owner, (unsigned)sizeof(owner), q->file, (unsigned)sizeof(q->file), &q->bytes) == 3;
            for (int i = 0; ok && i < n; ++i)
                if (e[i].type == MAG_CONTENT_FONT && !strcmp(e[i].id, owner)) q->owner = i;
            q->at = (size_t)(end - (const char*)data) + 1;
            ok = ok && q->owner >= 0 && EdPackExtraName(q->file) && q->bytes < bytes && q->at + q->bytes + 1 <= bytes && data[q->at + q->bytes] == '\n';
            if (!ok) break;
            at = q->at + q->bytes + 1;
            ++extras;
            continue;
        }
        char type[16];
        if (n == ED_PACK_LIMIT) {
            ok = false;
            break;
        }
        EdPackEntry* x = &e[n];
        memset(x, 0, sizeof(*x));
        ok = n < ED_PACK_LIMIT && sscanf_s(line, "entry %15s %63s %255s %zu", type, (unsigned)sizeof(type), x->id, (unsigned)sizeof(x->id), x->file,
                                           (unsigned)sizeof(x->file), &x->bytes) == 4;
        if (!ok) break;
        x->type = -1;
        for (int t = 0; t < MAG_CONTENT_TYPES; ++t)
            if (!strcmp(type, mag_content_types[t])) x->type = t;
        x->at = (size_t)(end - (const char*)data) + 1;
        ok = x->type >= 0 && x->type != MAG_CONTENT_ROOM && x->type != MAG_CONTENT_SCRIPT && x->type != MAG_CONTENT_SETTINGS &&
             MagContentId(x->id) && MagContentFile(x->file, (MagContentType)x->type) && x->at + x->bytes + 1 <= bytes &&
             data[x->at + x->bytes] == '\n';
        at = x->at + x->bytes + 1;
        ++n;
    }
    if (!ok || !n) {
        free(data);
        return EdFail("Paket bozuk ya da desteklenmeyen içerik var."), -1;
    }
    // Cakisma: ayni kimlik ve ayni bayt -> atla; degilse yeni ad.
    for (int i = 0; i < n; ++i) {
        EdPackEntry* x = &e[i];
        strcpy_s(x->id_new, sizeof(x->id_new), x->id);
        strcpy_s(x->file_new, sizeof(x->file_new), x->file);
        char at_id[72];
        snprintf(at_id, sizeof(at_id), "@%s", x->id);
        int have = EdFindAsset(at_id);
        if (have >= 0) {
            wchar_t path[1024];
            u8* old;
            size_t old_bytes;
            if (MagEditorAssetPath(ed.project.entries[have].file, path, 1024) && EdPackReadFile(path, &old, &old_bytes)) {
                x->skip = old_bytes == x->bytes && !memcmp(old, data + x->at, x->bytes);
                free(old);
            }
            for (int k = 0; k < extras; ++k) // tanim ayni ama TTF'si baska ya da eksikse ayni font degildir
                if (extra[k].owner == i && !EdPackLicense(extra[k].file) && EdPackSame(extra[k].file, data + extra[k].at, extra[k].bytes) != 1) x->skip = false;
            if (x->skip) continue;
        }
        for (int k = 2; k < 100; ++k) {
            wchar_t path[1024];
            char at_new[72];
            snprintf(at_new, sizeof(at_new), "@%s", x->id_new);
            bool used_id = EdFindAsset(at_new) >= 0, used_file = false;
            for (int a = 0; a < ed.project.count; ++a) used_file |= !_stricmp(ed.project.entries[a].file, x->file_new);
            used_file |= MagEditorAssetPath(x->file_new, path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
            for (int j = 0; j < i; ++j) used_id |= !e[j].skip && !strcmp(e[j].id_new, x->id_new), used_file |= !e[j].skip && !_stricmp(e[j].file_new, x->file_new);
            if (!used_id && !used_file) break;
            const char* ext = strrchr(x->file, '.');
            snprintf(x->id_new, sizeof(x->id_new), "%.56s_%d", x->id, k);
            snprintf(x->file_new, sizeof(x->file_new), "%.*s_%d%s", (int)(ext ? ext - x->file : (ptrdiff_t)strlen(x->file)), x->file, k, ext ? ext : "");
        }
    }
    for (int k = 0; k < extras; ++k) { // yazi tipi dosyalarinin yeni adlari; lisans tanimin adiyla gider
        EdPackExtra* q = &extra[k];
        const EdPackEntry* owner = &e[q->owner];
        if (owner->skip) continue;
        strcpy_s(q->file_new, sizeof(q->file_new), q->file);
        if (EdPackLicense(q->file)) {
            const char* dot = strrchr(owner->file_new, '.');
            snprintf(q->file_new, sizeof(q->file_new), "%.*s.OFL.txt", (int)(dot ? dot - owner->file_new : (ptrdiff_t)strlen(owner->file_new)), owner->file_new);
            q->have = EdPackSame(q->file_new, data + q->at, q->bytes) != 0;
            continue;
        }
        for (int i = 2, same; i < 100 && (same = EdPackSame(q->file_new, data + q->at, q->bytes)) != 0; ++i) {
            q->have = same == 1;
            if (q->have) break;
            const char* dot = strrchr(q->file, '.');
            snprintf(q->file_new, sizeof(q->file_new), "%.*s_%d%s", (int)(dot - q->file), q->file, i, dot);
        }
    }
    int added = 0, skipped = 0;
    char* text = malloc(1024 * 1024 + 4096);
    if (text && lines) EdPackImportRules((const char*)data, lines, bytes, text, false); // sablonlar statlari tanisin
    for (int i = 0; i < n && text; ++i) {
        EdPackEntry* x = &e[i];
        if (x->skip) {
            ++skipped;
            continue;
        }
        int asset;
        if (EdPackText(x->file) && x->bytes < 1024 * 1024) {
            memcpy(text, data + x->at, x->bytes);
            text[x->bytes] = 0;
            for (int j = 0; j < n; ++j)
                if (!e[j].skip && strcmp(e[j].id, e[j].id_new)) EdPackRename(text, 1024 * 1024 + 4096, e[j].id, e[j].id_new);
            bool wrote = true;
            for (int k = 0; k < extras && wrote; ++k) { // font dosyasi tanimdan once yerinde olsun
                if (extra[k].owner != i) continue;
                if (!EdPackLicense(extra[k].file)) EdPackFontFile(text, 1024 * 1024 + 4096, extra[k].file_new);
                if (extra[k].have) continue;
                wchar_t path[1024];
                FILE* f = NULL;
                wrote = MagEditorAssetPath(extra[k].file_new, path, 1024) && EdEnsureFolder(path) && EdJournalTouch(path) && !_wfopen_s(&f, path, L"wb") && f;
                if (f) wrote = fwrite(data + extra[k].at, 1, extra[k].bytes, f) == extra[k].bytes, wrote = fclose(f) == 0 && wrote;
            }
            if (!wrote) EdFail("Yazı tipi dosyası yazılamadı.");
            asset = !wrote ? -1 : EdRegisterContent((MagContentType)x->type, x->id_new, x->file_new, text, NULL);
        } else {
            wchar_t temp[1024], dir[1024];
            GetTempPathW(1024, dir);
            swprintf_s(temp, 1024, L"%lsmag-pack-%lu-%d.bin", dir, GetCurrentProcessId(), i);
            FILE* f = NULL;
            bool wrote = !_wfopen_s(&f, temp, L"wb") && f && fwrite(data + x->at, 1, x->bytes, f) == x->bytes;
            if (f) fclose(f);
            asset = wrote ? EdRegisterContent((MagContentType)x->type, x->id_new, x->file_new, NULL, temp) : -1;
            DeleteFileW(temp);
        }
        if (asset < 0) {
            char m[300];
            snprintf(m, sizeof(m), "%s eklenemedi: %.200s", x->id_new, ed.error);
            free(text);
            free(data);
            snprintf(report, rcap, "%d eklendi, sonra durdu.", added);
            return EdFail(m), -1;
        }
        ++added;
    }
    for (int j = 0; j < n && text && lines; ++j) // yeni adla eklenen icerik, bolgenin satirlarinda da yeni adiyla
        if (!e[j].skip && strcmp(e[j].id, e[j].id_new)) ed_pack_rename[ed_pack_renames][0] = e[j].id, ed_pack_rename[ed_pack_renames++][1] = e[j].id_new;
    if (text && lines && added) EdPackImportRules((const char*)data, lines, bytes, text, true);
    ed_pack_renames = 0;
    // project.mag satirlari: yeni adlarla; eklenen icerigin satiri yazilir, zaten var olan icerigin satirina dokunulmaz.
    for (at = lines; lines && text && at < bytes && !strncmp((const char*)data + at, "line ", 5);) {
        const char* end = memchr(data + at, '\n', bytes - at);
        size_t len = end ? (size_t)(end - (const char*)data) - at - 5 : 0;
        if (!end || len > ED_PACK_LINE) break;
        memcpy(text, data + at + 5, len);
        text[len] = 0;
        at += len + 6;
        char word[16] = "", ref[80] = "", second[80] = "";
        if (added && sscanf_s(text, "%15s %79s", word, (unsigned)sizeof(word), ref, (unsigned)sizeof(ref)) == 2 && (!strcmp(word, "flag") || !strcmp(word, "value"))) {
            bool have = false; // olay ya da sayi projede yoksa eklenir; eklenemezse Sorunlar soyler
            for (int k = 0; k < ed.project.flag_count; ++k) have |= !strcmp(ed.project.flags[k], ref);
            for (int k = 0; k < ed.project.value_count; ++k) have |= !strcmp(ed.project.values[k], ref);
            if (!have) (void)EdAddGameName(ref, word[0] == 'f');
            continue;
        }
        if (sscanf_s(text, "%15s %79s %79s", word, (unsigned)sizeof(word), ref, (unsigned)sizeof(ref), second, (unsigned)sizeof(second)) < 3 || !EdPackLineWord(word)) continue;
        bool fresh = false;
        for (int i = 0; i < n; ++i) fresh |= !e[i].skip && !strcmp(ref + 1, e[i].id);
        if (!fresh) continue;
        for (int j = 0; j < n; ++j)
            if (!e[j].skip && strcmp(e[j].id, e[j].id_new)) EdPackRename(text, 4096, e[j].id, e[j].id_new);
        if (sscanf_s(text, "%15s %79s %79s", word, (unsigned)sizeof(word), ref, (unsigned)sizeof(ref), second, (unsigned)sizeof(second)) != 3) continue;
        if (!EdSetManifestLine(word, ref, strcmp(word, "alt") ? NULL : second, text)) {
            char m[300];
            snprintf(m, sizeof(m), "İçerikler eklendi ama '%.100s' satırı yazılamadı: %.120s", text, ed.error);
            free(text);
            free(data);
            return EdFail(m), -1;
        }
    }
    free(text);
    free(data);
    int renamed = 0;
    for (int i = 0; i < n; ++i) renamed += !e[i].skip && strcmp(e[i].id, e[i].id_new);
    snprintf(report, rcap, "%d içerik eklendi, %d zaten vardı, %d yeni adla.", added, skipped, renamed);
    return added;
}
