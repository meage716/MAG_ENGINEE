// Yazilimci rolu modeli (Asama 25.8): oyunun kod dosyalari (main.magc, src/game/*.c|h), denetim (oyun dili derleyicisi;
// C'de arka plan DLL derlemesinin gunlugu), hata satirlari, API arama (katalog), hazir olay sablonlari (projenin
// adlariyla) ve calisan oyunun degerleri (betik genel degiskenleri, Watch, oyun degerleri).
typedef struct {
    char name[64];
    wchar_t path[1024];
    bool magc;
} EdCodeFile;
typedef struct {
    int line, column;
    char text[220];
} EdCodeError;
static int EdCodeFiles(EdCodeFile* out, int cap) {
    int n = 0;
    for (int i = 0; i < ed.project.count && n < cap; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_SCRIPT && MagEditorAssetPath(ed.project.entries[i].file, out[n].path, 1024)) {
            strncpy_s(out[n].name, sizeof(out[n].name), ed.project.entries[i].file, _TRUNCATE);
            out[n++].magc = true;
        }
    for (int i = 0, extra = EdExtraScripts(); i < extra && n < cap; ++i) // include ile gelen, listede olmayan
        if (MagEditorAssetPath(ed_extra_scripts[i], out[n].path, 1024)) {
            strncpy_s(out[n].name, sizeof(out[n].name), ed_extra_scripts[i], _TRUNCATE);
            out[n++].magc = true;
        }
    wchar_t dir[1100], pattern[1200];
    swprintf_s(dir, 1100, L"%ls\\..\\src\\game", mag_editor_root);
    swprintf_s(pattern, 1200, L"%ls\\*", dir);
    WIN32_FIND_DATAW f;
    HANDLE h = mag_editor_root[0] ? FindFirstFileW(pattern, &f) : INVALID_HANDLE_VALUE;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const wchar_t* dot = wcsrchr(f.cFileName, L'.');
            if (n >= cap || (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !dot || (_wcsicmp(dot, L".c") && _wcsicmp(dot, L".h"))) continue;
            wchar_t joined[1300];
            swprintf_s(joined, 1300, L"%ls\\%ls", dir, f.cFileName);
            if (!GetFullPathNameW(joined, 1024, out[n].path, NULL)) continue;
            char base[48];
            WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, base, sizeof(base), NULL, NULL);
            snprintf(out[n].name, sizeof(out[n].name), "src/game/%s", base);
            out[n++].magc = false;
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    // Ilk acilan dosya oyunun kodu olsun: main_game.c betiklerden hemen sonra, uretilen content.h en sonda.
    for (int i = 0; i < n; ++i)
        if (!strcmp(out[i].name, "src/game/main_game.c")) {
            int at = 0;
            while (at < i && out[at].magc) ++at;
            EdCodeFile keep = out[i];
            memmove(&out[at + 1], &out[at], (size_t)(i - at) * sizeof(*out));
            out[at] = keep;
        }
    for (int i = 0; i < n - 1; ++i)
        if (!strcmp(out[i].name, "src/game/content.h")) {
            EdCodeFile keep = out[i];
            memmove(&out[i], &out[i + 1], (size_t)(n - 1 - i) * sizeof(*out));
            out[n - 1] = keep;
            break;
        }
    return n;
}
static bool EdCodeRead(const EdCodeFile* f, char* out, size_t cap) {
    if (!EdRead(f->path, out, cap)) return EdFail("Kod dosyası okunamadı.");
    // Ekranda tek satir sonu: \r atilir (yazarken dosyanin duzeni geri gelir).
    char* w = out;
    for (const char* r = out; *r; ++r)
        if (*r != '\r') *w++ = *r;
    *w = 0;
    return true;
}
// Dosyanin satir sonu korunarak yazar (tek Geri al adimi).
static bool EdCodeWrite(const EdCodeFile* f, const char* text) {
    static char old[262144], out[262144];
    bool crlf = EdRead(f->path, old, sizeof(old)) && strstr(old, "\r\n") != NULL;
    size_t at = 0;
    for (const char* p = text; *p && at + 3 < sizeof(out); ++p) {
        if (*p == '\n' && crlf) out[at++] = '\r';
        out[at++] = *p;
    }
    if (at + 3 >= sizeof(out)) return EdFail("Kod dosyası çok uzun.");
    out[at] = 0;
    return EdWriteText(f->path, out) || EdFail("Kod dosyası yazılamadı.");
}
// Oyun dili denetimi: ilk hata satiriyla (C: denetim yok; DLL derlemesi EdCodeBuildErrors).
static int EdCodeCheck(const EdCodeFile* f, const char* text, EdCodeError* out, int cap) {
    if (!f->magc || cap < 1) return 0;
    MlError error = {0};
    mag_project = ed.project;
    if (ExCompile(text, &error)) return 0;
    // Hata include edilen baska dosyadaysa satira gidilmez; dosya adi ve satir metinde yazar (27.3b).
    out[0].line = error.file[0] ? 0 : error.line, out[0].column = error.column;
    if (error.file[0])
        snprintf(out[0].text, sizeof(out[0].text), "%.60s satır %d: %.140s", error.file, error.line, error.text);
    else
        snprintf(out[0].text, sizeof(out[0].text), "%.210s", error.text);
    return 1;
}
// C derleme gunlugu (build/game/build.log): "...\dosya.c(12): error C2065: ..." satirlari bu dosya icin.
static int EdCodeBuildErrors(const char* file_name, EdCodeError* out, int cap) {
    wchar_t path[1100];
    static char text[65536];
    if (!EdDllPath(L"build\\game\\build.log", path, 1100) || !EdRead(path, text, sizeof(text))) return 0;
    const char* base = strrchr(file_name, '/');
    base = base ? base + 1 : file_name;
    int n = 0;
    for (char* row = text; *row && n < cap;) {
        char* end = strchr(row, '\n');
        if (end) *end = 0;
        char* hit = strstr(row, base);
        if (hit && hit[strlen(base)] == '(' && (strstr(row, "error") || strstr(row, "warning"))) {
            out[n].line = atoi(hit + strlen(base) + 1), out[n].column = 0;
            const char* msg = strstr(hit, "): ");
            snprintf(out[n].text, sizeof(out[n].text), "%.210s", msg ? msg + 3 : hit);
            for (char* c = out[n].text; *c; ++c)
                if (*c == '\r') *c = 0;
            ++n;
        }
        if (!end) break;
        row = end + 1;
    }
    return n;
}
// --- API (katalog) ---------------------------------------------------------------------------------------------------
typedef struct {
    const char *name, *signature, *category, *summary, *parameters, *returns, *example;
} EdApiEntry;
#define MAG_MACRO(...)
#define MAG_API(scope, ret, name, args, category, summary, parameters, returns, phase, effect, errors, cost, example, source, test) \
    {#name, #ret " " #name #args, category, summary, parameters, returns, example},
static const EdApiEntry ed_api[] = {
#include "../../../api/catalog.inc"
};
#undef MAG_API
#undef MAG_MACRO
enum { ED_API_COUNT = (int)(sizeof(ed_api) / sizeof(ed_api[0])) };
// Kucuk harf (ASCII ve Turkce buyuk harfler) ile icerir mi.
static bool EdApiHas(const char* text, const char* query) {
    char a[600], b[80];
    size_t n = 0;
    for (const char* p = text; *p && n + 1 < sizeof(a); ++p) a[n++] = (char)((*p >= 'A' && *p <= 'Z') ? *p + 32 : *p);
    a[n] = 0;
    n = 0;
    for (const char* p = query; *p && n + 1 < sizeof(b); ++p) b[n++] = (char)((*p >= 'A' && *p <= 'Z') ? *p + 32 : *p);
    b[n] = 0;
    return strstr(a, b) != NULL;
}
// Arama: ad once (ad eslesenler basta), sonra kategori ve aciklama. Bos sorgu: hepsi.
static int EdApiSearch(const char* query, int* out, int cap) {
    int n = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ED_API_COUNT && n < cap; ++i) {
            bool name = !query[0] || EdApiHas(ed_api[i].name, query);
            bool other = !name && (EdApiHas(ed_api[i].category, query) || EdApiHas(ed_api[i].summary, query));
            if ((pass == 0 && name) || (pass == 1 && other)) out[n++] = i;
        }
    return n;
}
// --- Hazir olay sablonlari -------------------------------------------------------------------------------------------
typedef struct {
    const char *label, *base, *body; // body: {N} olay adi, {ITEM} esya, {ROOM} oda, {SOUND} ses sabiti
} EdCodeTemplate;
static const EdCodeTemplate ed_code_templates[] = {
    {"Eşya alınınca (yerden al)", "Al",
     "    if (ItemCount({ITEM}) == 0) {\n        AddItem({ITEM}, 1);\n        Remove(Self());\n        Say(\"Aldın.\");\n    }\n"},
    {"Kilitli kapı ya da sandık", "Ac",
     "    if (ItemCount({ITEM}) > 0) {\n        Say(\"Açıldı.\");\n    } else {\n        Say(\"Kilitli. Bir anahtar lazım.\");\n    }\n"},
    {"Düşman ölünce ganimet", "Olunce", "    AddItem({ITEM}, 1);\n    Say(\"Yere bir şey düştü.\");\n"},
    {"Alana girince ses ve söz", "Girince", "    Sound({SOUND});\n    Say(\"Burada bir şey var.\");\n"},
    {"Başka odaya geç", "Gec", "    Room({ROOM});\n"},
    {"Ara sahne (bekleyerek)", "AraSahne",
     "    Cutscene(true);\n    CameraPan(400, 300, 1000);\n    wait 1200;\n    Say(\"...\");\n    wait until !Talking();\n    Cutscene(false);\n"},
};
enum { ED_CODE_TEMPLATES = (int)(sizeof(ed_code_templates) / sizeof(ed_code_templates[0])) };
static void EdCodeFirst(MagContentType type, const char* fallback, char* out, size_t cap) {
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == type) {
            MagConstantName(ed.project.entries[i].id, out, cap);
            return;
        }
    strcpy_s(out, cap, fallback);
}
// Sablon metni: kullanilmayan olay adi ve projenin ilk esya/oda/ses sabitleri. C'de EVENT(ad) ve bekleme yok.
static bool EdCodeTemplateText(int k, bool magc, char* out, size_t cap, char* name, size_t name_cap) {
    if (k < 0 || k >= ED_CODE_TEMPLATES) return EdFail("Şablon seç.");
    const EdCodeTemplate* t = &ed_code_templates[k];
    if (!magc && strstr(t->body, "wait")) return EdFail("Bu şablon oyun dilinde (main.magc) olur: C'de bekleme yok.");
    EdScanEvents();
    for (int n = 1; n < 100; ++n) {
        snprintf(name, name_cap, n == 1 ? "%s" : "%s%d", t->base, n);
        if (EdEventIndex(name) < 0) break;
    }
    char item[72], room[72], sound[72];
    EdCodeFirst(MAG_CONTENT_ITEM, "ITEM_YOK", item, sizeof(item));
    EdCodeFirst(MAG_CONTENT_ROOM, "ROOM_YOK", room, sizeof(room));
    EdCodeFirst(MAG_CONTENT_SOUND, "SOUND_YOK", sound, sizeof(sound));
    size_t at = (size_t)snprintf(out, cap, magc ? "\nevent %s() {\n" : "\nEVENT(%s) {\n", name);
    for (const char* p = t->body; *p && at + 1 < cap;) {
        const char* v = NULL;
        size_t skip = 0;
        if (!strncmp(p, "{ITEM}", 6)) v = item, skip = 6;
        else if (!strncmp(p, "{ROOM}", 6)) v = room, skip = 6;
        else if (!strncmp(p, "{SOUND}", 7)) v = sound, skip = 7;
        if (v) {
            at += (size_t)snprintf(out + at, cap - at, "%s", v);
            p += skip;
        } else
            out[at++] = *p++, out[at] = 0;
    }
    if (at + 3 >= cap) return EdFail("Şablon sığmadı.");
    snprintf(out + at, cap - at, "}\n");
    return true;
}
// --- Calisan oyunun degerleri ----------------------------------------------------------------------------------------
// Betigin genel degiskenleri "ad = deger" (dizi/yapi alanlari ayri satir).
static int EdCodeGlobals(char lines[][96], int cap) {
    int n = 0;
    if (!mag_script_state.active) return 0;
    for (int i = 0; i < mag_script_program.global_count && n < cap; ++i) {
        char v[80];
        if (MagScriptValueText(v, sizeof(v), mag_script_program.globals[i], mag_script_state.globals[i]) > 0)
            snprintf(lines[n++], 96, "%s", v + 1);
    }
    return n;
}
// Oyun degerleri (bayraklar ve degerler) ve Watch satirlari.
static int EdCodeGameValues(char lines[][96], int cap) {
    int n = 0;
    if (!mag_started) return 0;
    for (int i = 0; i < ed.project.flag_count && n < cap; ++i) snprintf(lines[n++], 96, "%s = %d", ed.project.flags[i], (int)Get(GAME, i));
    for (int i = 0; i < ed.project.value_count && n < cap; ++i)
        snprintf(lines[n++], 96, "%s = %d", ed.project.values[i], (int)Get(GAME, MAG_STATE_LIMIT + i));
    for (int i = 0; n < cap; ++i) {
        const char* name;
        f32 value;
        if (!MagWatchAt(i, &name, &value)) break;
        snprintf(lines[n++], 96, "Watch %s = %.2f", name, (double)value);
    }
    return n;
}
// Durma noktasi metninin satiri ("DUR dosya:satir ..."); yoksa 0.
static int EdCodeBreakLine(void) {
    const char* p = strstr(mag_script_break_text, ":");
    return mag_script_break_text[0] && p ? atoi(p + 1) : 0;
}
// --- Oyundaki nesneler ve olaylari (25.8+) ---------------------------------------------------------------------------
// Butun odalarin nesneleri (nesne, yaratik, alan, kapi) ve bagli olaylari: "on ad tur Fonk", alanin enter/exit'i,
// kapinin use'u. Yazilimci ekraninda nesneden koduna gidilir; olayi olmayana tek tikla olay eklenir.
enum { ED_CODE_OBJECT_PROP, ED_CODE_OBJECT_SPAWN, ED_CODE_OBJECT_AREA, ED_CODE_OBJECT_DOOR };
typedef struct {
    char kind[12], function[64];
} EdCodeEvent;
typedef struct {
    int room, type, events;
    char name[48];
    EdCodeEvent event[6];
} EdCodeObject;
enum { ED_CODE_OBJECTS = 4096 }; // projenin butun odalari
static EdCodeObject* EdCodeObjectNamed(EdCodeObject* list, int n, int room, const char* name) {
    for (int i = 0; i < n; ++i)
        if (list[i].room == room && !strcmp(list[i].name, name)) return &list[i];
    return NULL;
}
static void EdCodeObjectEvent(EdCodeObject* o, const char* kind, const char* function) {
    if (!o || o->events >= 6 || !function[0]) return;
    strncpy_s(o->event[o->events].kind, sizeof(o->event[0].kind), kind, _TRUNCATE);
    strncpy_s(o->event[o->events++].function, sizeof(o->event[0].function), function, _TRUNCATE);
}
static int EdCodeObjects(EdCodeObject* out, int cap) {
    int n = 0;
    static char text[ED_TEXT_BYTES];
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_ROOM) continue;
        if (ed.loaded && a == ed.asset) {
            if (!EdSerialize(&ed.doc, text, sizeof(text))) continue; // acik oda: kaydedilmemis hali
        } else if (!EdRoomRead(a, text, sizeof(text)))
            continue;
        for (int pass = 0; pass < 2; ++pass) // once nesneler, sonra baglantilar
            for (char* p = text; *p;) {
                char* end = strchr(p, '\n');
                size_t len = end ? (size_t)(end - p) : strlen(p);
                char line[512], *w[16];
                int c = 0;
                if (len < sizeof(line)) {
                    memcpy(line, p, len);
                    line[len] = 0;
                    char* hash = strchr(line, '#');
                    if (hash) *hash = 0;
                    char* ctx = NULL;
                    for (char* t = strtok_s(line, " \t\r", &ctx); t && c < 16; t = strtok_s(NULL, " \t\r", &ctx)) w[c++] = t;
                }
                if (pass == 0 && c >= 2 && n < cap && (!strcmp(w[0], "prop") || !strcmp(w[0], "spawn") || !strcmp(w[0], "area"))) {
                    EdCodeObject* o = &out[n++];
                    memset(o, 0, sizeof(*o));
                    o->room = a, o->type = w[0][0] == 'p' ? ED_CODE_OBJECT_PROP : w[0][0] == 's' ? ED_CODE_OBJECT_SPAWN : ED_CODE_OBJECT_AREA;
                    strncpy_s(o->name, sizeof(o->name), w[1], _TRUNCATE);
                    if (o->type == ED_CODE_OBJECT_AREA)
                        for (int k = 6; k + 1 < c; k += 2)
                            if (!strcmp(w[k], "enter") || !strcmp(w[k], "exit")) EdCodeObjectEvent(o, w[k], w[k + 1]);
                } else if (pass == 0 && c >= 4 && n < cap && !strcmp(w[0], "door")) {
                    EdCodeObject* o = &out[n++];
                    memset(o, 0, sizeof(*o));
                    o->room = a, o->type = ED_CODE_OBJECT_DOOR;
                    snprintf(o->name, sizeof(o->name), "kapı → %.36s", w[3][0] == '@' && strchr(w[3], '.') ? strchr(w[3], '.') + 1 : w[3]);
                    for (int k = 4; k + 1 < c; k += 2)
                        if (!strcmp(w[k], "use")) EdCodeObjectEvent(o, "use", w[k + 1]);
                } else if (pass == 1 && c == 4 && !strcmp(w[0], "on"))
                    EdCodeObjectEvent(EdCodeObjectNamed(out, n, a, w[1]), w[2], w[3]);
                if (!end) break;
                p = end + 1;
            }
    }
    return n;
}
