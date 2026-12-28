// Yeni icerik: oda, esya, karakter, sablon, iceri alinan gorsel ve kopya dosyasi olusturur ve project.mag'in SONUNA
// ekler (mevcut sabit siralari korunur). Yeni proje: bos klasorde iki kapili odasi olan oynanabilir proje.

static bool EdContentName(const char* name) {
    size_t n = strlen(name);
    if (n < 1 || n > 40) return false;
    for (const char* c = name; *c; ++c)
        if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '_')) return false;
    return name[0] >= 'a' && name[0] <= 'z';
}
// Kimlik oneki, klasor ve project.mag kayit adi (narrative karakterleri story/ altinda).
static bool EdContentKind(MagContentType type, const char** prefix, const wchar_t** folder) {
    switch (type) {
    case MAG_CONTENT_ROOM:
        *prefix = "room";
        *folder = L"rooms";
        return true;
    case MAG_CONTENT_ITEM:
        *prefix = "item";
        *folder = L"items";
        return true;
    case MAG_CONTENT_CHARACTER:
        *prefix = "character";
        *folder = L"story";
        return true;
    case MAG_CONTENT_TEMPLATE:
        *prefix = "template";
        *folder = L"templates";
        return true;
    case MAG_CONTENT_IMAGE:
        *prefix = "image";
        *folder = L"sprites";
        return true;
    default: return false;
    }
}
static void EdUpperName(const char* name, char* out, size_t cap) {
    size_t i = 0;
    for (; name[i] && i + 1 < cap; ++i)
        out[i] = (char)(name[i] == '_' ? ' ' : (name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i]));
    out[i] = 0;
}
// Dosya yolundaki eksik klasorleri olusturur (son parca dosya adidir).
static void EdMakeDirs(const wchar_t* path) {
    wchar_t dir[1100];
    wcscpy_s(dir, 1100, path);
    size_t start = wcslen(mag_editor_root);
    for (size_t i = start + 1; dir[i]; ++i)
        if (dir[i] == L'/' || dir[i] == L'\\') {
            wchar_t c = dir[i];
            dir[i] = 0;
            CreateDirectoryW(dir, NULL);
            dir[i] = c;
        }
}
// Projeyi diskten yeniden okur; keep dosyali oda (bos degilse) ve giris secimi korunur.
static bool EdReopenProject(const char* keep) {
    char current[256];
    strcpy_s(current, sizeof(current), keep ? keep : "");
    wchar_t manifest[1024];
    wcscpy_s(manifest, 1024, ed_manifest_path);
    int entry = ed.entry;
    if (!EdOpenProject(manifest)) return false;
    ed.entry = entry;
    if (current[0]) {
        int room = EdFindAsset(current);
        if (room >= 0) EdOpenRoom(room);
    }
    return true;
}
// project.mag sonuna "tur kimlik dosya" ekler ve dosyayi yazar (body metni ya da copy_from kaynak dosyasi).
// Manifest once bellekte dogrulanir; yazma basarisizsa olusan dosya silinir. Donus: yeni icerigin sirasi.
static int EdRegisterContent(MagContentType type, const char* id, const char* file, const char* body, const wchar_t* copy_from) {
    if (ed.playing || EdDirty()) {
        EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
        return -1;
    }
    if (!ed_manifest_path[0]) {
        EdFail("Önce bir proje aç.");
        return -1;
    }
    if (!MagContentId(id) || !MagContentFile(file, type)) {
        EdFail("Geçersiz içerik kimliği ya da dosya adı.");
        return -1;
    }
    // Sabit adi (item.key -> ITEM_KEY) motor sabitiyle cakismamali: betikte motorunki gecerli olur, C'de derleme hatasi.
    if (type != MAG_CONTENT_SETTINGS && !(type >= MAG_CONTENT_SCRIPT && type <= MAG_CONTENT_SCENARIO)) {
        char constant[72];
        MagConstantName(id, constant, sizeof(constant));
        for (size_t i = 0; i < sizeof(mag_script_constants) / sizeof(mag_script_constants[0]); ++i)
            if (!strcmp(mag_script_constants[i].name, constant)) {
                char text[160];
                sprintf_s(text, sizeof(text), "%.40s motorun kullandığı bir ad (%.40s): başka bir ad seç.", id, constant);
                EdFail(text);
                return -1;
            }
    }
    for (int i = 0; i < ed.project.count; ++i) {
        if (!strcmp(ed.project.entries[i].id, id)) {
            EdFail("Bu ad zaten var.");
            return -1;
        }
        if (!_stricmp(ed.project.entries[i].file, file)) {
            EdFail("Bu dosya projede zaten kayıtlı.");
            return -1;
        }
    }
    char* text = malloc(ED_MANIFEST_BYTES);
    char* next = malloc(ED_MANIFEST_BYTES);
    if (!text || !next) {
        free(text);
        free(next);
        EdFail("Bellek yetmedi.");
        return -1;
    }
    static MagProject check;
    static char copy[ED_MANIFEST_BYTES];
    int result = -1;
    wchar_t path[1024];
    if (!EdRead(ed_manifest_path, text, ED_MANIFEST_BYTES))
        EdFail("project.mag okunamadı.");
    else {
        size_t len = strlen(text);
        bool newline = len && text[len - 1] != '\n';
        if (sprintf_s(next, ED_MANIFEST_BYTES, "%s%s%s %s %s\n", text, newline ? "\n" : "", mag_content_types[type], id, file) < 0)
            EdFail("project.mag çok büyük.");
        else {
            strcpy_s(copy, sizeof(copy), next);
            if (!MagParseProject(copy, &check))
                EdFail("project.mag geçersiz olurdu (kapasite ya da ad).");
            else if (!MagEditorAssetPath(file, path, 1024))
                EdFail("Geçersiz içerik yolu.");
            else {
                EdMakeDirs(path);
                EdJournalTouch(path);
                bool ok;
                if (copy_from)
                    ok = CopyFileW(copy_from, path, TRUE) != 0;
                else {
                    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
                    ok = h != INVALID_HANDLE_VALUE;
                    if (ok) {
                        DWORD wrote = 0, bytes = (DWORD)strlen(body);
                        ok = WriteFile(h, body, bytes, &wrote, NULL) && wrote == bytes;
                        CloseHandle(h);
                        if (!ok) DeleteFileW(path);
                    }
                }
                if (!ok)
                    EdFail("Dosya zaten var ya da oluşturulamadı.");
                else if (!EdWriteText(ed_manifest_path, next)) {
                    DeleteFileW(path);
                    EdFail("project.mag yazılamadı.");
                } else if (EdReopenProject(ed.loaded ? ed.file : NULL))
                    result = EdFindAsset(file);
            }
        }
    }
    free(text);
    free(next);
    return result;
}
static int EdAddContent(MagContentType type, const char* name, const char* body) {
    const char* prefix;
    const wchar_t* folder;
    if (!EdContentKind(type, &prefix, &folder) || type == MAG_CONTENT_IMAGE) {
        EdFail("Yalnız oda, eşya, karakter ve şablon.");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    char id[64], file[96];
    sprintf_s(id, sizeof(id), "%s.%s", prefix, name);
    sprintf_s(file, sizeof(file), "%ls/%s.mag", folder, name);
    return EdRegisterContent(type, id, file, body, NULL);
}
// Yeni icerigin gorunen adi: kullanici "Nermin Teyze" yazdiysa oyunda da oyle gorunur (kimligi nermin_teyze). Bos: kimlikten.
static char ed_new_title[64];
static void EdNewTitle(const char* text) {
    MagTextCut(ed_new_title, sizeof(ed_new_title), text ? text + strspn(text, " ") : "");
    for (char* c = ed_new_title; *c; ++c)
        if ((unsigned char)*c < 32 || *c == '|') *c = ' ';
    for (size_t n = strlen(ed_new_title); n && ed_new_title[n - 1] == ' '; --n) ed_new_title[n - 1] = 0;
}
static int EdNewContent(MagContentType type, const char* name) {
    char upper[64], body[256];
    EdUpperName(name, upper, sizeof(upper));
    if (ed_new_title[0]) strcpy_s(upper, sizeof(upper), ed_new_title);
    if (type == MAG_CONTENT_ROOM)
        sprintf_s(body, sizeof(body), "MAG_LAYOUT 1\ntitle %s\nwalls\nroom 1600 900 222B32 200 420\n", upper);
    else if (type == MAG_CONTENT_ITEM)
        {
            char pretty[64]; // eski_anahtar -> Eski anahtar
            MagPretty(name, pretty, sizeof(pretty));
            if (ed_new_title[0]) strcpy_s(pretty, sizeof(pretty), ed_new_title);
            sprintf_s(body, sizeof(body), "MAG_ITEM 1\nname %s\ngroup general\n", pretty);
        }
    else if (type == MAG_CONTENT_CHARACTER)
        sprintf_s(body, sizeof(body), "MAG_CHARACTER 1\nname|%s\n", upper);
    else {
        EdFail("Yalnız oda, eşya ve karakter.");
        return -1;
    }
    return EdAddContent(type, name, body);
}
// Nesneden sablon: secili nesnenin olcusu, rengi ve gorseli MAG_TEMPLATE olur; Spawn(x, y, TEMPLATE_AD) ayni nesneyi kurar.
static int EdTemplateFromObject(const char* name) {
    if (!ed.loaded || ed.selected < 0 || ed.selected >= ed.doc.count) {
        EdFail("Önce bir nesne seç.");
        return -1;
    }
    const MagLayoutProp* p = &ed.doc.props[ed.selected];
    char body[512], sprite[96] = "";
    if (p->sprite[0]) {
        int image = EdFindAsset(p->sprite);
        if (image < 0 || ed.project.entries[image].type != MAG_CONTENT_IMAGE) {
            EdFail("Görsel projede kayıtlı olmalı (@image.ad).");
            return -1;
        }
        sprintf_s(sprite, sizeof(sprite), "sprite @%s\n", ed.project.entries[image].id);
    }
    sprintf_s(body, sizeof(body), "MAG_TEMPLATE 1\n# %s nesnesinden editörde oluşturuldu.\nkind prop\nsize %d %d\ncolor %06X\n%s",
              p->name, p->w, p->d, p->color, sprite);
    return EdAddContent(MAG_CONTENT_TEMPLATE, name, body);
}
// Cogalt: ayni klasorde, ayni turde yeni dosya; kimligin oneki korunur (room.office -> room.ad, icon.key -> icon.ad).
static int EdDuplicateContent(int asset, const char* name) {
    if (asset < 0 || asset >= ed.project.count) {
        EdFail("Bir içerik seç.");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    const MagContent* c = &ed.project.entries[asset];
    const char* dot = strchr(c->id, '.');
    const char* slash = strrchr(c->file, '/');
    const char* ext = strrchr(c->file, '.');
    char id[64], file[256];
    int prefix = dot ? (int)(dot - c->id) : (int)strlen(mag_content_types[c->type]);
    int dir = slash ? (int)(slash - c->file) + 1 : 0;
    sprintf_s(id, sizeof(id), "%.*s.%s", prefix, dot ? c->id : mag_content_types[c->type], name);
    sprintf_s(file, sizeof(file), "%.*s%s%s", dir, c->file, name, ext ? ext : "");
    wchar_t source[1024];
    if (!MagEditorAssetPath(c->file, source, 1024)) {
        EdFail("Geçersiz içerik yolu.");
        return -1;
    }
    return EdRegisterContent(c->type, id, file, NULL, source);
}
// PNG imzasi ve en fazla 16 MiB.
static bool EdPngFile(const wchar_t* path) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    unsigned char sig[8];
    static const unsigned char png[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    bool ok = fread(sig, 1, 8, f) == 8 && !memcmp(sig, png, 8) && !_fseeki64(f, 0, SEEK_END) && _ftelli64(f) <= 16 * 1024 * 1024;
    fclose(f);
    return ok;
}
// Kaynak dosya adindan kimlik: kucuk harf, rakam, _ (Mutlu Kate.png -> mutlu_kate).
static void EdImageBase(const wchar_t* source, char* out, size_t cap) {
    const wchar_t* base = wcsrchr(source, L'\\');
    base = base ? base + 1 : source;
    const wchar_t* slash = wcsrchr(base, L'/');
    if (slash) base = slash + 1;
    char name[48] = "";
    size_t n = 0;
    for (const wchar_t* c = base; *c && *c != L'.' && n < 36; ++c) {
        if (*c >= 0x0300 && *c <= 0x036F) continue; // birlesik isaret (NFD: u + iki nokta): harf kalir
        static const wchar_t from[] = L"çÇğĞıİöÖşŞüÜâÂîÎûÛ", to[] = L"ccggiioossuuaaiiuu"; // 25.7b: Turkce harfler
        wchar_t w = *c;
        for (int k = 0; from[k]; ++k)
            if (w == from[k]) w = to[k];
        w = w >= L'A' && w <= L'Z' ? w + 32 : w;
        char k = (w >= L'a' && w <= L'z') || (w >= L'0' && w <= L'9') ? (char)w : '_';
        if (k == '_' && (!n || name[n - 1] == '_')) continue;
        name[n++] = k;
        name[n] = 0;
    }
    while (n && name[n - 1] == '_') name[--n] = 0;
    if (!n)
        strcpy_s(name, sizeof(name), "image");
    else if (!(name[0] >= 'a' && name[0] <= 'z')) {
        char tmp[48];
        sprintf_s(tmp, sizeof(tmp), "img_%s", name);
        strcpy_s(name, sizeof(name), tmp);
    }
    strcpy_s(out, cap, name);
}
// Ayni, ama projede bos bir ad: cakisirsa _2, _3 ...
static void EdImageName(const wchar_t* source, char* out, size_t cap) {
    char name[64];
    EdImageBase(source, name, sizeof(name));
    strcpy_s(out, cap, name);
    for (int k = 2; k < 1000; ++k) {
        char ref[72], file[96];
        wchar_t path[1024];
        sprintf_s(ref, sizeof(ref), "@image.%s", out);
        sprintf_s(file, sizeof(file), "sprites/%s.png", out);
        bool used = EdFindAsset(ref) >= 0 ||
                    (MagEditorAssetPath(file, path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
        if (!used) return;
        sprintf_s(out, cap, "%s_%d", name, k);
    }
}
// Gorsel iceri al: kaynak PNG data/sprites/ad.png olarak kopyalanir ve image.ad olarak kaydedilir.
static int EdImportImage(const wchar_t* source, const char* name) {
    if (!EdPngFile(source)) {
        EdFail("Yalnız PNG görseller (en fazla 16 MiB).");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        return -1;
    }
    char id[64], file[96];
    sprintf_s(id, sizeof(id), "image.%s", name);
    sprintf_s(file, sizeof(file), "sprites/%s.png", name);
    return EdRegisterContent(MAG_CONTENT_IMAGE, id, file, NULL, source);
}
// Ana betik (script.main, main.magc): betigi olmayan projeye giris. Ilk odayi acar; oda yoksa bos ekranla baslar.
static int EdNewMainScript(void) {
    char body[512], constant[72] = "";
    for (int i = 0; i < ed.project.count && !constant[0]; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) MagConstantName(ed.project.entries[i].id, constant, sizeof(constant));
    if (constant[0])
        sprintf_s(body, sizeof(body), "// Oyunun kuralları bu dosyada. Odalar, kapılar ve alanlar data/rooms/*.mag içinde (editörde düzenlenir).\nvoid Start() { Room(%s); }\nvoid Game() {\n    PlayerControl();\n}\n", constant);
    else
        strcpy_s(body, sizeof(body), "// Oyunun kuralları bu dosyada. Oda ekleyince Start içinde aç: Room(ROOM_ADI);\nvoid Start() { }\nvoid Game() { }\n");
    return EdRegisterContent(MAG_CONTENT_SCRIPT, "script.main", "main.magc", body, NULL);
}
// Yeni proje: klasor yok ya da bos olmali. data/ altinda project.mag ve birbirine kapiyla bagli iki oda; giris
// main.magc (betik) ya da src/game/main_game.c (C, editorde DLL ile calisir; content.h Oynat'ta uretilir).
static bool EdNewProject(const wchar_t* folder, bool c_entry) {
    if (ed.playing || EdDirty()) return EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
    DWORD attributes = GetFileAttributesW(folder);
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        if (!(attributes & FILE_ATTRIBUTE_DIRECTORY)) return EdFail("Proje klasörü yerinde bir dosya var.");
        wchar_t pattern[1100];
        swprintf_s(pattern, 1100, L"%ls\\*", folder);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW(pattern, &f);
        bool empty = true;
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..")) empty = false;
            } while (empty && FindNextFileW(h, &f));
            FindClose(h);
        }
        if (!empty) return EdFail("Proje klasörü boş olmalı.");
    } else if (!CreateDirectoryW(folder, NULL))
        return EdFail("Proje klasörü oluşturulamadı.");
    static const char* manifest_script =
        "MAG_PROJECT 1\n# Kimlikler kalıcı: dosya taşındığında yalnız sağdaki yol değişir (editör: İçerik > Dosya adını değiştir).\n# Her kayıt bir sabit üretir: room.start -> ROOM_START. Yeni kaydı sona ekle.\nroom room.start rooms/start.mag\nroom room.second rooms/second.mag\nscript script.main main.magc\n";
    static const char* manifest_c =
        "MAG_PROJECT 1\n# Kimlikler kalıcı: dosya taşındığında yalnız sağdaki yol değişir (editör: İçerik > Dosya adını değiştir).\n# Her kayıt bir sabit üretir: room.start -> ROOM_START (src/game/content.h). Yeni kaydı sona ekle.\nroom room.start rooms/start.mag\nroom room.second rooms/second.mag\n";
    static const char* start_room =
        "MAG_LAYOUT 1\ntitle Başlangıç\nposition 0 0\nwalls\nroom 1600 900 222B32 200 420\ndoor right 450 @room.second\n"; // 25.8: konum (kapilar dunyada eslesir; bot buldu)
    static const char* second_room =
        "MAG_LAYOUT 1\ntitle İkinci oda\nposition 1600 0\nwalls\nroom 1600 900 2B2632 200 420\ndoor left 450 @room.start\n";
    static const char* script =
        "// Oyunun kuralları bu dosyada. Odalar, kapılar ve alanlar data/rooms/*.mag içinde (editörde düzenlenir).\nvoid Start() { Room(ROOM_START); }\nvoid Game() {\n    PlayerControl();\n    UIHint(\"WASD YÜRÜ / SHIFT KOŞ / E KULLAN\");\n}\n";
    static const char* code =
        "// Oyunun kuralları bu dosyada. Odalar, kapılar ve alanlar data/rooms/*.mag içinde (editörde düzenlenir).\n// content.h editörde Oynat sırasında project.mag'den üretilir (ROOM_START ...).\n#include \"mag.h\"\n#include \"content.h\"\n\nvoid Start(void) {\n    if (!Project(\"project.mag\")) return;\n    Room(ROOM_START);\n}\n\nvoid Game(void) {\n    PlayerControl();\n    UIHint(\"WASD YÜRÜ / SHIFT KOŞ / E KULLAN\");\n}\n";
    const wchar_t* dirs[] = {L"data", L"data\\rooms", L"src", L"src\\game"};
    struct {
        const wchar_t* path;
        const char* text;
    } files[] = {{L"data\\project.mag", c_entry ? manifest_c : manifest_script},
                 {L"data\\rooms\\start.mag", start_room},
                 {L"data\\rooms\\second.mag", second_room},
                 {c_entry ? L"src\\game\\main_game.c" : L"data\\main.magc", c_entry ? code : script}};
    for (int i = 0; i < (c_entry ? 4 : 2); ++i) {
        wchar_t path[1100];
        swprintf_s(path, 1100, L"%ls\\%ls", folder, dirs[i]);
        if (!CreateDirectoryW(path, NULL)) return EdFail("Proje klasörleri oluşturulamadı.");
    }
    for (int i = 0; i < 4; ++i) {
        wchar_t path[1100];
        swprintf_s(path, 1100, L"%ls\\%ls", folder, files[i].path);
        HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) return EdFail("Proje dosyaları oluşturulamadı.");
        DWORD wrote = 0, bytes = (DWORD)strlen(files[i].text);
        bool ok = WriteFile(h, files[i].text, bytes, &wrote, NULL) && wrote == bytes;
        CloseHandle(h);
        if (!ok) return EdFail("Proje dosyaları yazılamadı.");
    }
    return true;
}
