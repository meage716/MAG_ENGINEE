// Sablonlar editorde (Asama 21.5): extends zinciri alan alan cozulur; her alanin kaynagi gorunur (bu sablon, ust sablon ya da
// nesneye ozel fark). Varyant "extends @template.taban" ile yeni dosyadir: kod kopyalanmaz, yalniz farklar yazilir.
// patrol/guard/follow tek alandir (davranis); kind ve extends nesne farki olamaz.
enum { ED_TEMPLATE_BYTES = 16384 }; // motorun siniri (MAG_TEMPLATE_BYTES)
typedef struct {
    char key[24], value[64], from[64];
    int origin;
} EdTplField; // origin 0 bu sablon, 1 ust sablon (from), 2 nesne farki
typedef struct {
    int count;
    EdTplField f[40];
    char base[64], error[160];
} EdTplView;
static const char* EdTplSlot(const char* key) {
    return !strcmp(key, "patrol") || !strcmp(key, "guard") || !strcmp(key, "follow") ? "behavior" : key;
}
static bool EdMoveKey(const char* key); // editor_living.c: move, phase, phases (alan degil, satir satir kayit)
// Satir: ilk kelime alan, kalani deger (tek bosluklu). Bos, yorum ya da baslik satiri false.
static bool EdTplLine(const char* line, char* key, size_t key_cap, char* value, size_t value_cap) {
    char copy[512], *w[ED_WORDS];
    int n = EdWords(line, copy, sizeof(copy), w);
    if (!n || !strcmp(w[0], "MAG_TEMPLATE") || strlen(w[0]) >= key_cap) return false;
    strcpy_s(key, key_cap, w[0]);
    value[0] = 0;
    for (int k = 1; k < n; ++k) {
        if (strlen(value) + strlen(w[k]) + 2 >= value_cap) break;
        if (k > 1) strcat_s(value, value_cap, " ");
        strcat_s(value, value_cap, w[k]);
    }
    return true;
}
static bool EdTemplateDisk(int asset, char* out, size_t cap) {
    wchar_t path[1024];
    return MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, out, cap);
}
// ref sablonunun cozulmus alanlari; own_text verilirse ref'in metni odur (kaydedilmemis duzenleme). Dongu ve derinlik denetlenir.
static bool EdTemplateView(const char* ref, const char* own_text, EdTplView* v) {
    memset(v, 0, sizeof(*v));
    static char texts[5][ED_TEMPLATE_BYTES];
    char ids[5][64];
    int levels = 0;
    char current[64];
    strcpy_s(current, 64, ref);
    for (;;) {
        if (levels == 5) {
            strcpy_s(v->error, 160, "extends chain deeper than 4");
            return EdFail(v->error);
        }
        int a = EdFindAsset(current);
        if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_TEMPLATE || current[0] != '@') {
            sprintf_s(v->error, 160, "unknown template %.60s", current);
            return EdFail(v->error);
        }
        strcpy_s(ids[levels], 64, ed.project.entries[a].id);
        for (int k = 0; k < levels; ++k)
            if (!strcmp(ids[k], ids[levels])) {
                sprintf_s(v->error, 160, "extends loop: %.60s", ids[levels]);
                return EdFail(v->error);
            }
        if (levels == 0 && own_text) {
            if (strlen(own_text) >= ED_TEMPLATE_BYTES) {
                strcpy_s(v->error, 160, "Şablon dosyası 16 KB sınırını aştı.");
                return EdFail(v->error);
            }
            strcpy_s(texts[0], ED_TEMPLATE_BYTES, own_text);
        } else if (!EdTemplateDisk(a, texts[levels], ED_TEMPLATE_BYTES)) {
            sprintf_s(v->error, 160, "cannot read %.60s", ed.project.entries[a].file);
            return EdFail(v->error);
        }
        char next[64] = "";
        for (const char* p = texts[levels]; *p;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            char line[512], key[24], value[64];
            size_t len = (size_t)(end - p);
            if (len < sizeof(line)) {
                memcpy(line, p, len);
                line[len] = 0;
                if (EdTplLine(line, key, 24, value, 64) && !strcmp(key, "extends")) strcpy_s(next, 64, value);
            }
            p = *end ? end + 1 : end;
        }
        ++levels;
        if (levels == 1 && next[0]) strcpy_s(v->base, 64, next);
        if (!next[0]) break;
        strcpy_s(current, 64, next);
    }
    for (int lv = levels - 1; lv >= 0; --lv)
        for (const char* p = texts[lv]; *p;) {
            const char* end = strchr(p, '\n');
            if (!end) end = p + strlen(p);
            char line[512], key[24], value[64];
            size_t len = (size_t)(end - p);
            if (len < sizeof(line)) {
                memcpy(line, p, len);
                line[len] = 0;
                if (EdTplLine(line, key, 24, value, 64) && strcmp(key, "extends") && !EdMoveKey(key)) { // saldirilar: editor_living.c
                    int at = -1;
                    for (int k = 0; k < v->count; ++k)
                        if (!strcmp(EdTplSlot(v->f[k].key), EdTplSlot(key))) at = k;
                    if (at < 0 && v->count < 40) at = v->count++;
                    if (at >= 0) {
                        EdTplField* f = &v->f[at];
                        strcpy_s(f->key, 24, key);
                        strcpy_s(f->value, 64, value);
                        sprintf_s(f->from, 64, "@%s", ids[lv]);
                        f->origin = lv ? 1 : 0;
                    }
                }
            }
            p = *end ? end + 1 : end;
        }
    return true;
}
// Spawn gorunumu: sablonun alanlari + nesne farklari (origin 2).
static bool EdSpawnView(int index, EdTplView* v) {
    EdStructureRefresh();
    if (index < 0 || index >= ed_spawn_count) return EdFail("Bir yaratık seç.");
    const EdSpawn* s = &ed_spawns[index];
    if (!EdTemplateView(s->ref, NULL, v)) return false;
    for (int k = 0; k < v->count; ++k) v->f[k].origin = 1; // nesne icin hepsi sablondan
    for (int k = 0; k < s->over; ++k) {
        int at = -1;
        for (int j = 0; j < v->count; ++j)
            if (!strcmp(EdTplSlot(v->f[j].key), EdTplSlot(s->key[k]))) at = j;
        if (at < 0 && v->count < 40) at = v->count++;
        if (at >= 0) {
            EdTplField* f = &v->f[at];
            strcpy_s(f->key, 24, s->key[k]);
            strcpy_s(f->value, 64, s->value[k]);
            strcpy_s(f->from, 64, s->name);
            f->origin = 2;
        }
    }
    return true;
}
static void EdTplRow(const EdTplField* f, char* out, size_t cap) {
    if (f->origin == 2)
        sprintf_s(out, cap, "%s = %s   · bu nesne (şablonda başka)", f->key, f->value);
    else if (f->origin == 1)
        sprintf_s(out, cap, "%s = %s   ← %s", f->key, f->value, f->from);
    else
        sprintf_s(out, cap, "%s = %s   · bu şablon", f->key, f->value);
}
static int EdSpawnFieldRows(int index, char rows[][160], int cap) {
    static EdTplView v;
    if (!EdSpawnView(index, &v)) {
        if (cap > 0) {
            sprintf_s(rows[0], 160, "⚠ %s", ed.error);
            return 1;
        }
        return 0;
    }
    int n = 0;
    for (int k = 0; k < v.count && n < cap; ++k) EdTplRow(&v.f[k], rows[n++], 160);
    return n;
}
// Sablon metninde alan: ayni alanin (davranis tek alan) satiri degisir, yoksa sona eklenir; bos deger satiri siler (mirasa doner).
static bool EdTplSetText(const char* text, const char* key, const char* value, char* out, size_t cap) {
    size_t at = 0;
    bool done = false;
    out[0] = 0;
    char replacement[128];
    if (sprintf_s(replacement, sizeof(replacement), "%s %s", key, value) < 0) return EdFail("Değer çok uzun.");
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        char line[1024], k[24], v[64];
        size_t len = (size_t)(end - p);
        if (len >= sizeof(line)) return EdFail("Şablon satırı çok uzun.");
        memcpy(line, p, len);
        line[len] = 0;
        const char* put = line;
        if (EdTplLine(line, k, 24, v, 64) && !strcmp(EdTplSlot(k), EdTplSlot(key))) {
            put = !done && value[0] ? replacement : NULL;
            done = true;
        }
        char head[16] = "";
        (void)sscanf_s(line, " %15s", head, (unsigned)sizeof(head));
        bool top = !done && value[0] && !strcmp(key, "extends") && !strcmp(head, "MAG_TEMPLATE") && !strstr(text, "\nextends ");
        for (int k2 = 0; k2 < 1 + top && put; ++k2) { // taban basliktan hemen sonra: altindaki alanlar onun ustune yazar
            const char* row = k2 ? replacement : put;
            size_t l = strlen(row);
            if (at + l + 2 >= cap) return EdFail("Şablon dosyası 16 KB sınırını aştı.");
            memcpy(out + at, row, l);
            at += l;
            out[at++] = '\n';
            out[at] = 0;
        }
        done |= top;
        p = *end ? end + 1 : end;
    }
    if (!done && value[0]) {
        size_t l = strlen(replacement);
        if (at + l + 2 >= cap) return EdFail("Şablon dosyası 16 KB sınırını aştı.");
        memcpy(out + at, replacement, l);
        at += l;
        out[at++] = '\n';
        out[at] = 0;
    }
    return true;
}
// Dogrulama: once zincir (dongu), sonra motorun ayristiricisi (alan adi, deger, baglar).
static bool EdTemplateValidate(int asset, const char* text) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_TEMPLATE)
        return EdFail("Bir şablon seç.");
    char ref[80];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    static EdTplView v;
    if (!EdTemplateView(ref, text, &v)) return false;
    static char copy[ED_TEMPLATE_BYTES];
    strcpy_s(copy, sizeof(copy), text);
    EdEngineData();
    MagTemplate t = {0};
    t.w = 40;
    t.d = 30;
    MagMoveSetDefault(&t.moves);
    if (!MagParseTemplateText(ed.project.entries[asset].file, copy, &t, 0)) return EdFail(MagEventError());
    return true;
}
static bool EdTemplateWrite(int asset, const char* text) {
    wchar_t path[1024];
    if (!EdTemplateValidate(asset, text)) return false;
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdWriteText(path, text))
        return EdFail("Şablon yazılamadı.");
    ed.links_stale = true;
    EdEngineData();
    EdStructureRefresh();
    return true;
}
// Dosyadaki sablonda tek alan (testler ve sahne komutlari; acik calisma alani kendi metnini ExCommit ile degistirir).
static bool EdTemplateSet(int asset, const char* key, const char* value) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_TEMPLATE)
        return EdFail("Bir şablon seç.");
    if (!key[0] || strchr(key, ' ') || !strcmp(key, "MAG_TEMPLATE")) return EdFail("Alan adı tek sözcük olmalı.");
    static char text[ED_TEMPLATE_BYTES], next[ED_TEMPLATE_BYTES];
    if (!EdTemplateDisk(asset, text, sizeof(text))) return EdFail("Şablon okunamadı.");
    return EdTplSetText(text, key, value, next, sizeof(next)) && EdTemplateWrite(asset, next);
}
// Yeni varyant: yalniz "extends"; alanlar tabandan gelir, farklar sonra yazilir.
static int EdNewVariant(int base, const char* name) {
    if (base < 0 || base >= ed.project.count || ed.project.entries[base].type != MAG_CONTENT_TEMPLATE) {
        EdFail("Taban alınacak şablonu seç.");
        return -1;
    }
    char body[256];
    sprintf_s(body, sizeof(body), "MAG_TEMPLATE 1\n# %s şablonunun varyantı: yalnız farkları yazın.\nextends @%s\n",
              ed.project.entries[base].id, ed.project.entries[base].id);
    return EdAddContent(MAG_CONTENT_TEMPLATE, name, body);
}
