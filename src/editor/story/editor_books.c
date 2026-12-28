// Senarist kitaplari (Asama 25.6d): karakter adi, gorevin okunmasi, ceviri satiri. Gorev kaydi EdQuestSave, portre
// EdSetPortrait, karakter fontu EdSetCharacterFont, lore EdLoreSet/EdLoreDelete, yeni dil EdNewLanguage (var olanlar).

// Karakterin gorunen adi ('name|...' satiri; digerleri aynen kalir). Motorun ayristiricisi dogrular.
static bool EdCharacterSetName(int asset, const char* name) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_CHARACTER) return EdFail("Karakter seçin.");
    if (!name[0] || strlen(name) >= 96 || strchr(name, '|') || strchr(name, '\n')) return EdFail("Ad: 1..95 bayt, '|' olmadan.");
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text))) return EdFail("Karakter dosyası okunamadı.");
    size_t at = 0;
    bool has_name = !strncmp(text, "name|", 5) || strstr(text, "\nname|") != NULL;
    bool done = false, ok = true;
    for (char* cursor = text; *cursor && ok;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        if (!strncmp(line, "name|", 5)) {
            ok = AseAppend(out, sizeof(out), &at, "name|%s\n", name);
            done = true;
        } else {
            ok = AseAppend(out, sizeof(out), &at, "%s\n", line);
            if (ok && !has_name && !done && !strncmp(line, "MAG_CHARACTER", 13)) ok = AseAppend(out, sizeof(out), &at, "name|%s\n", name), done = true;
        }
    }
    static MnCharacter check;
    static char verify[ED_TEXT_BYTES];
    strcpy_s(verify, sizeof(verify), out);
    if (!ok || !done) return EdFail("Karakter dosyası yazılamadı.");
    if (!MnParseCharacter(verify, &check)) return EdFail(mag_narrative_error);
    if (!EdWriteText(path, out)) return false;
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// Karakter dosyasinda bir satir turunu yeniden yazar (Eksikler 7): key (ve key2) ile baslayan satirlar kalkar, line
// (bos degilse, satir sonuyla) sona eklenir. Motorun ayristiricisi dogrular.
static bool EdDbSet(int asset, const char* key, const char* value); // editor_database.c
static bool EdCharacterRow(int asset, const char* key, const char* key2, const char* line) {
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_CHARACTER) return EdFail("Karakter seçin.");
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES], verify[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text))) return EdFail("Karakter dosyası okunamadı.");
    size_t at = 0;
    bool ok = true;
    out[0] = 0;
    for (char* cursor = text; *cursor && ok;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(row);
        if (n && row[n - 1] == '\r') row[--n] = 0;
        char copy[1024], *c[12];
        strncpy_s(copy, sizeof(copy), row, _TRUNCATE);
        int k = EdDlgFields(copy, c, 12);
        if (k > 1 && !strcmp(c[0], key) && (!key2 || !strcmp(c[1], key2))) continue;
        ok = AseAppend(out, sizeof(out), &at, "%s\n", row);
    }
    if (ok && line[0]) ok = AseAppend(out, sizeof(out), &at, "%s", line);
    static MnCharacter check;
    if (!ok) return EdFail("Karakter dosyası çok büyük.");
    strcpy_s(verify, sizeof(verify), out);
    if (!MnParseCharacter(verify, &check)) return EdFail(mag_narrative_error);
    if (!EdWriteText(path, out)) return false;
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// Konusma gorunusu: look|anahtar|deger; value NULL ya da bos ise oyunun genel gorunusune doner.
static bool EdCharacterLook(int asset, const char* key, const char* value) {
    char line[160] = "";
    if (value && value[0]) snprintf(line, sizeof(line), "look|%s|%s\n", key, value);
    return EdCharacterRow(asset, "look", key, line);
}
// Kosullu adlar (ilk tutan gorunur): butun satirlar birlikte yazilir, sira korunur.
typedef struct {
    char name[96];
    EdDlgRule rule;
} EdAlias;
static int EdCharacterAliases(int asset, const char* word, EdAlias* out) { // word: name_if (ad) ya da overlay (portre katmani, name = @image.x)
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    int n = 0;
    if (asset < 0 || asset >= ed.project.count || !MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text)))
        return 0;
    for (char* cursor = text; *cursor && n < MN_ALIASES;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        if (EdDlgFields(row, c, 12) != 6 || strcmp(c[0], word)) continue;
        EdAlias* a = &out[n++];
        memset(a, 0, sizeof(*a));
        strncpy_s(a->name, sizeof(a->name), c[1], _TRUNCATE);
        strncpy_s(a->rule.kind, sizeof(a->rule.kind), c[2], _TRUNCATE);
        strncpy_s(a->rule.id, sizeof(a->rule.id), c[3], _TRUNCATE);
        strncpy_s(a->rule.op, sizeof(a->rule.op), c[4], _TRUNCATE);
        strncpy_s(a->rule.value, sizeof(a->rule.value), c[5], _TRUNCATE);
    }
    return n;
}
static bool EdCharacterSetAliases(int asset, const char* word, const EdAlias* list, int count) {
    char lines[MN_ALIASES * 240] = "";
    if (count > MN_ALIASES) return EdFail("En fazla 4 kayıt.");
    for (int i = 0; i < count; ++i) {
        char row[240], name[96];
        strcpy_s(name, sizeof(name), list[i].name);
        EdDlgClean(name);
        if (!name[0]) return EdFail("Ad boş olamaz.");
        snprintf(row, sizeof(row), "%s|%s|%s|%s|%s|%s\n", word, name, list[i].rule.kind, list[i].rule.id, list[i].rule.op, list[i].rule.value);
        strcat_s(lines, sizeof(lines), row);
    }
    return EdCharacterRow(asset, word, NULL, lines);
}
// Belge (esyanin sayfalari: page, page_image). Metindeki satir sonu dosyada \\n olarak durur.
typedef struct {
    char text[MAG_ITEM_PAGE], picture[64];
} EdPage;
static bool EdItemRead(int asset, MagItemData* d, char* text, size_t cap) { // text: dosyanin kendisi
    static char copy[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_ITEM ||
        !MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, cap))
        return false;
    strcpy_s(copy, sizeof(copy), text);
    mag_project = ed.project;
    return MagParseItem(copy, ed.project.entries[asset].file, d);
}
static int EdItemPages(int asset, EdPage* out, char* name, size_t name_cap) { // -1: esya okunamadi
    static MagItemData d;
    static char text[ED_TEXT_BYTES];
    if (!EdItemRead(asset, &d, text, sizeof(text))) return -1;
    if (name) strcpy_s(name, name_cap, d.item.name);
    for (int i = 0; i < d.extra.pages; ++i) {
        size_t n = 0;
        for (const char* p = d.extra.page[i]; *p; ++p) {
            const bool line = p[0] == '\\' && p[1] == 'n';
            out[i].text[n++] = line ? '\n' : *p;
            p += line;
        }
        out[i].text[n] = 0;
        strcpy_s(out[i].picture, sizeof(out[i].picture), d.extra.picture[i]);
    }
    return d.extra.pages;
}
static bool EdItemSetName(int asset, const char* name) { // belgenin basligi = esyanin adi (editor_database.c)
    return EdDbSet(asset, "name", name);
}
static bool EdItemSetPages(int asset, const EdPage* page, int count) {
    static MagItemData d;
    static char text[ED_TEXT_BYTES], out[ED_TEXT_BYTES], verify[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (count < 0 || count > MAG_ITEM_PAGES) return EdFail("Bir belgede en çok 12 sayfa olur.");
    if (!EdItemRead(asset, &d, text, sizeof(text)) || !MagEditorAssetPath(ed.project.entries[asset].file, path, 1024))
        return EdFail(MagItemError()[0] ? MagItemError() : "Eşya dosyası okunamadı.");
    size_t at = 0;
    bool ok = true;
    out[0] = 0;
    for (char* cursor = text; *cursor && ok;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(row);
        if (n && row[n - 1] == '\r') row[--n] = 0;
        char key[16] = "";
        (void)sscanf_s(row, "%15s", key, (unsigned)sizeof(key));
        if (strcmp(key, "page") && strcmp(key, "page_image")) ok = AseAppend(out, sizeof(out), &at, "%s\n", row);
    }
    for (int i = 0; i < count && ok; ++i) {
        char body[MAG_ITEM_PAGE * 2];
        size_t n = 0;
        for (const char* p = page[i].text; *p; ++p)
            if (*p == '\n') body[n++] = '\\', body[n++] = 'n';
            else if (*p != '\r') body[n++] = *p == '#' ? ' ' : *p; // # dosyada yorum baslatir
        while (n && body[n - 1] == ' ') --n;
        body[n] = 0;
        if (n >= MAG_ITEM_PAGE) return EdFail("Sayfa çok uzun (en çok 799 bayt): yeni sayfaya böl.");
        ok = AseAppend(out, sizeof(out), &at, n ? "page %s\n" : "page\n", body);
        if (ok && page[i].picture[0]) ok = AseAppend(out, sizeof(out), &at, "page_image %s\n", page[i].picture);
    }
    if (!ok) return EdFail("Eşya dosyası çok büyük.");
    strcpy_s(verify, sizeof(verify), out);
    if (!MagParseItem(verify, ed.project.entries[asset].file, &d)) return EdFail(MagItemError());
    if (!EdWriteText(path, out)) return false;
    ed.links_stale = true;
    EdRefreshLinks();
    return true;
}
// Gorev dosyasindan baslik, adim sayisi ve oduller.
static bool EdQuestRead(int asset, char* title, size_t cap, int* steps, EdQuestReward* rewards, int* count) {
    title[0] = 0, *steps = 1, *count = 0;
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_QUEST) return EdFail("Görev seçin.");
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text))) return EdFail("Görev okunamadı.");
    for (char* cursor = text; *cursor;) {
        char* r = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        int k = EdDlgFields(r, c, 12);
        if (k == 2 && !strcmp(c[0], "title"))
            strncpy_s(title, cap, c[1], _TRUNCATE);
        else if (k == 2 && !strcmp(c[0], "steps"))
            *steps = atoi(c[1]);
        else if (k == 4 && !strcmp(c[0], "reward") && *count < 4) {
            EdQuestReward* w = &rewards[(*count)++];
            strncpy_s(w->op, sizeof(w->op), c[1], _TRUNCATE);
            strncpy_s(w->target, sizeof(w->target), c[2], _TRUNCATE);
            strncpy_s(w->amount, sizeof(w->amount), c[3], _TRUNCATE);
        }
    }
    return true;
}
// Gorevin oyuncuya gorunen yazilari: text[0] ozet, text[1..32] adimin hedefi.
static bool EdQuestTexts(int asset, char text[MN_QUEST_STEPS + 1][MN_QUEST_TEXT]) {
    memset(text, 0, sizeof(text[0]) * (MN_QUEST_STEPS + 1));
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_QUEST) return EdFail("Görev seçin.");
    static char file[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, file, sizeof(file))) return EdFail("Görev okunamadı.");
    for (char* cursor = file; *cursor;) {
        char* r = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[12];
        const int k = EdDlgFields(r, c, 12), step = k == 3 && !strcmp(c[0], "step") ? atoi(c[1]) : 0;
        if (k == 2 && !strcmp(c[0], "about")) MagTextCut(text[0], MN_QUEST_TEXT, c[1]);
        if (step >= 1 && step <= MN_QUEST_STEPS) MagTextCut(text[step], MN_QUEST_TEXT, c[2]);
    }
    return true;
}
static bool EdQuestSetText(int asset, int part, const char* value) { // part 0 ozet, 1.. adim; bos yazi satiri siler
    static char text[MN_QUEST_STEPS + 1][MN_QUEST_TEXT], out[ED_TEXT_BYTES];
    char title[128], clean[MN_QUEST_TEXT];
    int steps, count;
    EdQuestReward rewards[4];
    if (!EdQuestRead(asset, title, sizeof(title), &steps, rewards, &count) || !EdQuestTexts(asset, text)) return false;
    if (part < 0 || part > steps) return EdFail("Görevde bu adım yok.");
    if (strlen(value) >= MN_QUEST_TEXT) return EdFail("Görev yazısı en çok 300 bayt (Türkçe harf iki bayt sayılır).");
    strcpy_s(clean, sizeof(clean), value);
    EdDlgClean(clean);
    if (!strcmp(text[part], clean)) return true;
    strcpy_s(text[part], MN_QUEST_TEXT, clean);
    // Yazilar disindaki satirlar oldugu gibi kalir; yazilar 'steps' satirindan sonra sirayla.
    static char file[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, file, sizeof(file))) return EdFail("Görev okunamadı.");
    size_t at = 0;
    bool ok = true, placed = false;
    for (char* cursor = file; *cursor && ok;) {
        char* r = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        const size_t n = strlen(r);
        if (n && r[n - 1] == '\r') r[n - 1] = 0;
        if (!strncmp(r, "about|", 6) || !strncmp(r, "step|", 5)) continue;
        ok = AseAppend(out, sizeof(out), &at, "%s\n", r);
        if (strncmp(r, "steps|", 6)) continue;
        placed = true;
        if (ok && text[0][0]) ok = AseAppend(out, sizeof(out), &at, "about|%s\n", text[0]);
        for (int s = 1; s <= steps && ok; ++s)
            if (text[s][0]) ok = AseAppend(out, sizeof(out), &at, "step|%d|%s\n", s, text[s]);
    }
    if (!placed) return EdFail("Görevde steps satırı yok.");
    if (!ok || !EdWriteText(path, out)) return EdFail("Görev yazılamadı.");
    return true;
}
// Ceviri satiri: lang/<kod>.tsv icinde 'kimlik<TAB>metin' (varsa degisir, yoksa eklenir). Satir sonu \n olarak yazilir.
static bool EdSetTranslation(const char* code, const char* id, const char* text) {
    if (!MagLanguageCode(code)) return EdFail("Dil kodu geçersiz.");
    if (!id[0] || strchr(id, '\t') || strchr(id, '\n')) return EdFail("Kimlik geçersiz.");
    char file[64];
    sprintf_s(file, sizeof(file), "lang/%s.tsv", code);
    wchar_t path[1024];
    if (!MagEditorAssetPath(file, path, 1024)) return EdFail("Dil dosyası yolu yok.");
    char* old = EdReadAll(path);
    if (!old && GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) old = _strdup(""); // ilk ceviri dosyayi kurar
    const size_t cap = (old ? strlen(old) : 0) + 8192;
    char* out = malloc(cap);
    if (!old || !out) {
        free(old), free(out);
        return EdFail("Çeviri dosyası okunamadı.");
    }
    char value[4096];
    size_t v = 0;
    for (const char* p = text; *p && v + 3 < sizeof(value); ++p) {
        if (*p == '\n') value[v++] = '\\', value[v++] = 'n';
        else if (*p == '\t' || *p == '\r') value[v++] = ' ';
        else value[v++] = *p;
    }
    value[v] = 0;
    size_t at = 0, idn = strlen(id);
    bool replaced = false, ok = true;
    out[0] = 0;
    for (char* cursor = old; *cursor && ok;) {
        char* line = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        if (!replaced && !strncmp(line, id, idn) && line[idn] == '\t') {
            ok = AseAppend(out, cap, &at, "%s\t%s\n", id, value);
            replaced = true;
        } else
            ok = AseAppend(out, cap, &at, "%s\n", line);
    }
    if (ok && !replaced) ok = AseAppend(out, cap, &at, "%s\t%s\n", id, value);
    ok = ok && EdEnsureFolder(path) && EdWriteText(path, out);
    free(old), free(out);
    return ok || EdFail("Çeviri yazılamadı.");
}
