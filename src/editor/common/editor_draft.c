// Taslak kurtarma: kaydedilmemis oda belgesi duzenli olarak <proje kok>/build/editor-drafts/ altina yazilir.
// Kaydet ya da "kaydetme" secimi taslagi siler; editor kaydetmeden kapanirsa (cokme, elektrik) taslak kalir ve oda
// acilinca kurtarilabilir. Bicim: "MAG_DRAFT 1 <hash>" satiri + oda metni. hash: taslagin ustune yazildigi dosya surumu.
static uint64_t ed_draft_hash; // son yazilan taslagin metin ozeti (ayni icerik tekrar yazilmaz)
static uint64_t EdTextHash(const char* text) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p) {
        h ^= *p;
        h *= UINT64_C(1099511628211);
    }
    return h;
}
static bool EdDraftPath(const char* file, wchar_t* out, size_t cap) {
    if (!mag_editor_root[0] || !file[0]) return false;
    wchar_t name[300];
    if (!MultiByteToWideChar(CP_UTF8, 0, file, -1, name, 300)) return false;
    for (wchar_t* c = name; *c; ++c)
        if (*c == L'/' || *c == L'\\') *c = L'_';
    return swprintf_s(out, cap, L"%ls\\..\\build\\editor-drafts\\%ls.draft", mag_editor_root, name) > 0;
}
static bool EdDraftExists(const char* file) {
    wchar_t path[1300];
    return EdDraftPath(file, path, 1300) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
static void EdDeleteDraft(const char* file) {
    wchar_t path[1300];
    if (EdDraftPath(file, path, 1300)) DeleteFileW(path);
    ed_draft_hash = 0;
}
// Acik oda kaydedilmemisse taslagi yazar (icerik degismediyse dokunmaz). Kaydedilmisse eski taslak silinir.
static bool EdWriteDraft(void) {
    if (!ed.loaded) return false;
    if (!EdDirty()) {
        if (ed_draft_hash) EdDeleteDraft(ed.file);
        return false;
    }
    char* body = malloc(ED_TEXT_BYTES);
    char* text = malloc((ED_TEXT_BYTES + 256));
    bool ok = false;
    if (body && text && EdSerialize(&ed.doc, body, ED_TEXT_BYTES)) {
        uint64_t h = EdTextHash(body);
        if (h == ed_draft_hash)
            ok = true;
        else {
            wchar_t path[1300], dir[1300];
            sprintf_s(text, (ED_TEXT_BYTES + 256), "MAG_DRAFT 1 %016llx\n%s", (unsigned long long)EdTextHash(ed.original), body);
            if (EdDraftPath(ed.file, path, 1300)) {
                swprintf_s(dir, 1300, L"%ls\\..\\build", mag_editor_root);
                CreateDirectoryW(dir, NULL);
                wcscat_s(dir, 1300, L"\\editor-drafts");
                CreateDirectoryW(dir, NULL);
                ok = EdWriteText(path, text);
                if (ok) ed_draft_hash = h;
            }
        }
    }
    free(body);
    free(text);
    return ok;
}
// Acik odanin taslagini belgeye yukler: belge kaydedilmemis olur, Geri al kayitli hale dondurur. stale: dosya taslaktan
// sonra disaridan degismis (kaydetmeden once karsilastir).
static bool EdRecoverDraft(bool* stale) {
    *stale = false;
    if (!ed.loaded || ed.playing) return EdFail("Önce odayı aç.");
    wchar_t path[1300];
    char* text = malloc((ED_TEXT_BYTES + 256));
    char* copy = malloc((ED_TEXT_BYTES + 256));
    bool ok = false;
    if (!text || !copy)
        EdFail("Bellek yetmedi.");
    else if (!EdDraftPath(ed.file, path, 1300) || !EdRead(path, text, (ED_TEXT_BYTES + 256)))
        EdFail("Bu odanın taslağı yok.");
    else {
        unsigned long long base = 0;
        char* body = strchr(text, '\n');
        if (sscanf_s(text, "MAG_DRAFT 1 %llx", &base) != 1 || !body)
            EdFail("Taslak bozuk.");
        else {
            ++body;
            strcpy_s(copy, (ED_TEXT_BYTES + 256), body);
            MagLayout d;
            char extras[ED_EXTRAS_BYTES];
            if (!MagParseLayout(copy, &d))
                EdFail(MagLayoutError());
            else if (!EdExtractExtras(body, extras, sizeof(extras)))
                EdFail("Oda kayıtları 64 KB sınırını aştı.");
            else {
                *stale = base != EdTextHash(ed.original);
                ok = EdCommitAll(&d, extras);
                if (ok) {
                    ed_draft_hash = EdTextHash(body);
                    EdSelect(-1);
                }
            }
        }
    }
    free(text);
    free(copy);
    return ok;
}
