// Metin ve dil (Asama 21.2). Motorun oyuncuya gosterdigi metinler api/messages.inc katalogunda (Turkce, Ingilizce).
// Language("en"): lang/en.tsv okunur; satirlar "kimlik<TAB>metin" (20.1'in kalici kimlikleri: dialogue.x/n1,
// character.x/name, quest.x/title, item.x/name, item.x/description; motor metni engine/KIMLIK; betik Tr("kimlik")).
// Bos ya da eksik ceviri kaynak metne duser. Dil durum bolgesindedir: sayfa duzeni (oyun durumu) dile baglidir.
typedef enum {
#define MAG_MSG(id, tr, en) MSG_##id,
#include "../../../api/messages.inc"
#undef MAG_MSG
    MSG_COUNT
} MagMessage;
static const char* const mag_message_text[MSG_COUNT][2] = {
#define MAG_MSG(id, tr, en) {tr, en},
#include "../../../api/messages.inc"
#undef MAG_MSG
};
static const char* const mag_message_ids[MSG_COUNT] = {
#define MAG_MSG(id, tr, en) #id,
#include "../../../api/messages.inc"
#undef MAG_MSG
};
static char mag_language[16]; // durum bolgesi: etkin dil ("" = kaynak metinler)
// Projenin kendi motor yazilari (ayar dosyasinda 'text KIMLIK metin', UI rolunden yazilir): yerlesik metnin yerine, etkin
// dilde engine/KIMLIK cevirisi varsa o gelir. Durum degil (ayardan; MagInitialize siler).
enum { MAG_TEXT_CUSTOM_BYTES = 160 };
static char mag_text_custom[MSG_COUNT][MAG_TEXT_CUSTOM_BYTES];
static int MagMessageId(const char* id) {
    for (int i = 0; i < MSG_COUNT; ++i)
        if (!strcmp(mag_message_ids[i], id)) return i;
    return -1;
}
// Metin printf bicimi olarak kullanilir: yer tutucular (%s, %d, %lld ...) yerlesikle ayni sirada olmali, %% serbest.
static bool MagTextFormatOk(const char* text, const char* builtin) {
    const char* a = text;
    const char* b = builtin;
    for (;;) {
        while (*a && !(a[0] == '%' && a[1] != '%')) a += a[0] == '%' ? 2 : 1;
        while (*b && !(b[0] == '%' && b[1] != '%')) b += b[0] == '%' ? 2 : 1;
        if (!*a || !*b) return !*a && !*b;
        size_t n = 1;
        while (b[n] && strchr("0123456789.-+ l", b[n])) ++n;
        if (!b[n]) return false;
        ++n; // donusum harfi
        if (strncmp(a, b, n)) return false;
        a += n, b += n;
    }
}
// Ceviri tablosu dosyadan turetilir, oyun durumu degildir: satir sayisi sinirsiz (bellek kadar), arama karma tablosuyla.
enum { MAG_TR_BYTES = 64 << 20 }; // yalniz bozuk dosyaya karsi
typedef struct {
    uint64_t hash;
    int line;
    const char* id;
    const char* text;
} MagTrEntry;
typedef struct {
    MagTrEntry* entries;
    int* slots; // karma tablosu: giris sirasi + 1 (0 bos), boyu ikinin kuvveti
    int count, capacity, slot_count;
    bool keep_empty; // bos ceviriler de girsin (editorun "hangi kimlik dosyada var" sorusu)
} MagTrTable;
static struct {
    char code[16];
    char* data;
    MagTrTable table;
    bool ok;
} mag_tr; // dosyadan turetilen onbellek
static char mag_language_error[256];
static const char* MagLanguageError(void) {
    return mag_language_error;
}
static uint64_t MagTrHash(const char* s, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < n; ++i) {
        h ^= (unsigned char)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h ? h : 1;
}
static void MagTrFree(MagTrTable* t) {
    free(t->entries);
    free(t->slots);
    memset(t, 0, sizeof(*t));
}
static int MagTrFind(const MagTrTable* t, const char* id) { // giris sirasi, yoksa -1
    if (!t->slot_count || !id) return -1;
    const uint64_t h = MagTrHash(id, strlen(id));
    for (int s = (int)(h & (uint64_t)(t->slot_count - 1)); t->slots[s]; s = (s + 1) & (t->slot_count - 1))
        if (t->entries[t->slots[s] - 1].hash == h && !strcmp(t->entries[t->slots[s] - 1].id, id)) return t->slots[s] - 1;
    return -1;
}
static bool MagTrGrow(MagTrTable* t) {
    const int capacity = t->capacity ? t->capacity * 2 : 256, slots = capacity * 2;
    MagTrEntry* entries = realloc(t->entries, (size_t)capacity * sizeof(*entries));
    if (!entries) return false;
    t->entries = entries, t->capacity = capacity;
    int* table = calloc((size_t)slots, sizeof(*table));
    if (!table) return false;
    for (int i = 0; i < t->count; ++i) {
        int s = (int)(entries[i].hash & (uint64_t)(slots - 1));
        while (table[s]) s = (s + 1) & (slots - 1);
        table[s] = i + 1;
    }
    free(t->slots);
    t->slots = table, t->slot_count = slots;
    return true;
}
static bool MagLanguageCode(const char* code) {
    size_t n = code ? strlen(code) : 0;
    if (n < 2 || n > 8) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((code[i] >= 'a' && code[i] <= 'z') || code[i] == '-')) return false;
    return true;
}
static bool MagTrReadFile(const char* file, char** data) {
    wchar_t path[1024], relative[256];
    *data = NULL;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, file, -1, relative, 256)) return false;
    DWORD n = MagExeFile(path, 1024);
    if (!n || n >= 1024) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"data\\") || wcscat_s(path, 1024, relative)) return false;
#ifdef MAG_EDITOR
    if (!MagEditorAssetPath(file, path, 1024)) return false;
#endif
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    bool ok = fseek(f, 0, SEEK_END) == 0;
    long length = ok ? ftell(f) : -1;
    if (length < 0 || length > MAG_TR_BYTES) {
        fclose(f);
        return false;
    }
    rewind(f);
    *data = malloc((size_t)length + 1);
    ok = *data && fread(*data, 1, (size_t)length, f) == (size_t)length;
    fclose(f);
    if (!ok) {
        free(*data);
        *data = NULL;
        return false;
    }
    (*data)[length] = 0;
    return true;
}
// lang/<kod>.tsv'yi ayristirir: '#' ve bos satir atlanir; metinde \n yeni satirdir. Bos metin kayit sayilmaz (eksik ceviri).
// Tablo data'nin icini gosterir: data once birakilmaz. Tabloyu cagiran MagTrFree ile birakir (hatada da).
static bool MagTrParse(char* data, MagTrTable* t, char* error, size_t cap) {
    t->count = 0;
    if (t->slots) memset(t->slots, 0, (size_t)t->slot_count * sizeof(*t->slots));
    int line = 0;
    char* cursor = data;
    if ((unsigned char)cursor[0] == 0xEF && (unsigned char)cursor[1] == 0xBB && (unsigned char)cursor[2] == 0xBF) cursor += 3;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, cursor, -1, NULL, 0)) {
        snprintf(error, cap, "translation file must be UTF-8");
        return false;
    }
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        size_t n = strlen(row);
        if (n && row[n - 1] == '\r') row[--n] = 0;
        if (!n || row[0] == '#') continue;
        char* tab = strchr(row, '\t');
        if (!tab) {
            snprintf(error, cap, "line %d: expected id<TAB>text", line);
            return false;
        }
        *tab = 0;
        char* text = tab + 1;
        char* w = text;
        for (char* r = text; *r; ++r) {
            if (r[0] == '\\' && r[1] == 'n') {
                *w++ = '\n';
                ++r;
            } else
                *w++ = *r;
        }
        *w = 0;
        if (!text[0] && !t->keep_empty) continue;
        if (MagTrFind(t, row) >= 0) {
            snprintf(error, cap, "line %d: duplicate id %.80s", line, row);
            return false;
        }
        if (t->count == t->capacity && !MagTrGrow(t)) {
            snprintf(error, cap, "line %d: out of memory", line);
            return false;
        }
        const uint64_t h = MagTrHash(row, strlen(row));
        t->entries[t->count] = (MagTrEntry){h, line, row, text};
        int s = (int)(h & (uint64_t)(t->slot_count - 1));
        while (t->slots[s]) s = (s + 1) & (t->slot_count - 1);
        t->slots[s] = ++t->count;
    }
    return true;
}
static bool MagTrLoad(const char* code) {
    if (mag_tr.code[0] && !strcmp(mag_tr.code, code)) return mag_tr.ok;
    MagTrFree(&mag_tr.table);
    free(mag_tr.data);
    memset(&mag_tr, 0, sizeof(mag_tr));
    strcpy_s(mag_tr.code, sizeof(mag_tr.code), code);
    char file[64];
    sprintf_s(file, sizeof(file), "lang/%s.tsv", code);
    char error[200];
    if (!MagTrReadFile(file, &mag_tr.data)) {
        mag_tr.ok = false;
        return false;
    }
    mag_tr.ok = MagTrParse(mag_tr.data, &mag_tr.table, error, sizeof(error));
    if (!mag_tr.ok) {
        sprintf_s(mag_language_error, sizeof(mag_language_error), "LANGUAGE %s: %s", file, error);
        mag_tr.table.count = 0;
        if (mag_tr.table.slots) memset(mag_tr.table.slots, 0, (size_t)mag_tr.table.slot_count * sizeof(int));
    }
    return mag_tr.ok;
}
static void MagLanguageReset(void) {
    MagTrFree(&mag_tr.table);
    free(mag_tr.data);
    memset(&mag_tr, 0, sizeof(mag_tr));
    mag_language_error[0] = 0;
}
// Kimligin cevirisi (etkin dilde, varsa); yoksa fallback.
static const char* MagTr(const char* id, const char* fallback) {
    if (!mag_language[0] || !id) return fallback;
    if (!MagTrLoad(mag_language)) return fallback;
    const int at = MagTrFind(&mag_tr.table, id);
    return at >= 0 ? mag_tr.table.entries[at].text : fallback;
}
static const char* MagText(MagMessage m) {
    if (m < 0 || m >= MSG_COUNT) return "";
    bool en = !strncmp(mag_language, "en", 2) && (!mag_language[2] || mag_language[2] == '-');
    const char* builtin = mag_text_custom[m][0] ? mag_text_custom[m] : mag_message_text[m][en ? 1 : 0];
    if (!mag_language[0]) return builtin;
    char id[64];
    sprintf_s(id, sizeof(id), "engine/%s", mag_message_ids[m]);
    return MagTr(id, builtin);
}
bool Language(const char* code) {
    mag_language_error[0] = 0;
    if (!code) code = "";
    if (code[0] && !MagLanguageCode(code)) {
        strcpy_s(mag_language_error, sizeof(mag_language_error), "LANGUAGE: code is 2..8 letters a-z or - (en, tr, pt-br)");
        return false;
    }
    if (Talking()) {
        strcpy_s(mag_language_error, sizeof(mag_language_error), "LANGUAGE: cannot change while a dialogue is open");
        return false;
    }
    if (!code[0] || !strcmp(code, "tr")) {
        bool file = code[0] && MagTrLoad(code);
        strcpy_s(mag_language, sizeof(mag_language), file ? code : "");
        return mag_language_error[0] == 0;
    }
    if (!MagTrLoad(code) && strcmp(code, "en")) {
        if (!mag_language_error[0])
            sprintf_s(mag_language_error, sizeof(mag_language_error), "LANGUAGE: lang/%s.tsv not found", code);
        return false;
    }
    strcpy_s(mag_language, sizeof(mag_language), code);
    return mag_language_error[0] == 0;
}
const char* LanguageCurrent(void) {
    return mag_language;
}
const char* Tr(const char* id, const char* fallback) {
    return MagTr(id, fallback ? fallback : "");
}
