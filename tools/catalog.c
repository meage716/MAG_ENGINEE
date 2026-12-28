// C17-only catalog compiler; no Python/Node dependency in the build.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
typedef struct {
    const char *scope, *result, *name, *args, *category, *summary, *parameters, *returns, *phase, *effect, *errors, *cost,
        *example, *source, *test;
} Entry;
#define MAG_API(scope, ret, name, args, ...) {#scope, #ret, #name, #args, __VA_ARGS__},
#define MAG_MACRO(name, definition, ...) {"macro", "", #name, definition, __VA_ARGS__},
static const Entry entries[] = {
#include "../api/catalog.inc"
};
#undef MAG_API
#undef MAG_MACRO
#define COUNT (sizeof(entries) / sizeof(entries[0]))
static int failures;

#define MAG_BIND(n) #n,
static const char* binding_names[] = {
#include "../api/script_bindings.inc"
};
#undef MAG_BIND
// Betige acilmayanlar ve gerekcesi (27.2): her katalog kaydi ya bagli, ya olay uyarlayicisi, ya da burada gerekceli.
#define MAG_UNBOUND(n, why) {#n, why},
static const struct {
    const char* name;
    const char* why;
} unbound_names[] = {
#include "../api/script_unbound.inc"
};
#undef MAG_UNBOUND
static const char* adapter_names[] = {"After", "Every", "Cancel", "Scheduled", "On"};
static const char* Unbound(const char* name) {
    for (size_t i = 0; i < sizeof(unbound_names) / sizeof(unbound_names[0]); ++i)
        if (!strcmp(name, unbound_names[i].name)) return unbound_names[i].why;
    return NULL;
}
static bool Adapter(const char* name) {
    for (size_t i = 0; i < sizeof(adapter_names) / sizeof(adapter_names[0]); ++i)
        if (!strcmp(name, adapter_names[i])) return true;
    return false;
}
static bool Bound(const char* name) {
    for (size_t i = 0; i < sizeof(binding_names) / sizeof(binding_names[0]); ++i)
        if (!strcmp(name, binding_names[i])) return true;
    return false;
}
static const char* BindingType(const char* type, const char* parameter, const char* name, bool result) {
    if (result && (!strcmp(name, "Prop") || !strcmp(name, "Area") || !strcmp(name, "Enemy") || !strcmp(name, "Spawn") ||
                   !strcmp(name, "Find") || !strcmp(name, "Door") || !strcmp(name, "Self") || !strcmp(name, "Here") ||
                   !strcmp(name, "NextTarget")))
        return "ML_OBJECT";
    if (!result && (!strcmp(parameter, "object") || !strcmp(parameter, "enemy") || !strcmp(parameter, "trigger") ||
                    !strcmp(parameter, "target") || !strcmp(parameter, "room") || !strcmp(parameter, "area") ||
                    !strcmp(parameter, "door") || !strcmp(parameter, "attacker") ||
                    (!strcmp(parameter, "from") && strcmp(name, "MusicLayer")) || !strcmp(parameter, "to")))
        return "ML_OBJECT";
    if (!strcmp(type, "void")) return "ML_VOID";
    if (!strcmp(type, "bool")) return "ML_BOOL";
    if (!strcmp(type, "f32")) return "ML_NUMBER";
    if (!strcmp(type, "const char*")) return "ML_STRING";
    return "ML_INT";
}
static int BindingArgs(const Entry* e, char types[12][64], char names[12][64]) {
    char buffer[512];
    strcpy_s(buffer, sizeof(buffer), e->args + 1);
    buffer[strlen(buffer) - 1] = 0;
    if (!strcmp(buffer, "void")) return 0;
    int n = 0;
    char* context = NULL;
    for (char* arg = strtok_s(buffer, ",", &context); arg; arg = strtok_s(NULL, ",", &context)) {
        while (*arg == ' ') ++arg;
        char* split = strrchr(arg, ' ');
        if (!split || n == 12) return -1;
        *split = 0;
        if (strcmp(arg, "int") && strcmp(arg, "i64") && strcmp(arg, "u32") && strcmp(arg, "bool") && strcmp(arg, "f32") &&
            strcmp(arg, "const char*") && (strncmp(arg, "Mag", 3) || strchr(arg, '*')))
            return -1;
        strcpy_s(types[n], 64, arg);
        strcpy_s(names[n++], 64, split + 1);
    }
    return n;
}
static void WriteBindings(FILE* f) {
    fputs("// GENERATED: explicit safe adapters from catalog signatures.\n#if defined(ML_BIND_SIGNATURES)\n", f);
    int count = 0;
    for (size_t i = 0; i < COUNT; ++i)
        if (Bound(entries[i].name)) {
            const Entry* e = &entries[i];
            char types[12][64], names[12][64];
            int n = BindingArgs(e, types, names);
            if (n < 0) {
                ++failures;
                return;
            }
            ++count;
            fprintf(f, "{\"%s\",%s,%d,{", e->name, BindingType(e->result, "", e->name, true), n);
            for (int k = 0; k < n; ++k) fprintf(f, "%s%s", k ? "," : "", BindingType(types[k], names[k], e->name, false));
            if (!n) fputc('0', f);
            fputs("}},\n", f);
        }
    if (count != (int)(sizeof(binding_names) / sizeof(binding_names[0]))) {
        ++failures;
        return;
    }
    fputs("#elif defined(ML_BIND_CASES)\n", f);
    int index = 0;
    for (size_t i = 0; i < COUNT; ++i)
        if (Bound(entries[i].name)) {
            const Entry* e = &entries[i];
            char types[12][64], names[12][64];
            int n = BindingArgs(e, types, names);
            fprintf(f, "case %d: { /* %s */\n", index++, e->name);
            for (int k = 0; k < n; ++k) {
                if (!strcmp(types[k], "int") || !strncmp(types[k], "Mag", 3))
                    fprintf(f,
                            "if(args[%d].n<INT_MIN || args[%d].n>INT_MAX) return MlFail(error,0,0,\"%s: int argument range\");\n",
                            k, k, e->name);
                if (!strcmp(types[k], "u32"))
                    fprintf(f, "if(args[%d].n<0 || args[%d].n>UINT32_MAX) return MlFail(error,0,0,\"%s: u32 argument range\");\n",
                            k, k, e->name);
            }
            if (strcmp(e->result, "void")) fprintf(f, "%s value=", e->result);
            fprintf(f, "%s(", e->name);
            for (int k = 0; k < n; ++k) {
                if (k) fputc(',', f);
                if (!strcmp(types[k], "const char*"))
                    fprintf(f, "mag_script_program.strings[args[%d].n]", k);
                else if (!strcmp(types[k], "f32"))
                    fprintf(f, "((f32)args[%d].n / ML_SCALE)", k);
                else
                    fprintf(f, "(%s)args[%d].n", types[k], k);
            }
            fputs(");\n", f);
            if (!strcmp(e->result, "void"))
                fputs("*result=(MlValue){0,ML_VOID};\n", f);
            else if (!strcmp(e->result, "f32"))
                fputs(
                    "if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,\"Host number range\");\n*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};\n",
                    f);
            else if (!strcmp(e->result, "const char*"))
                fputs(
                    "int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,\"Host string: script string capacity\");\n*result=(MlValue){text,ML_STRING};\n",
                    f); // metin: betigin metin tablosuna (21.2)
            else
                fprintf(f, "*result=(MlValue){(int64_t)value,%s};\n", BindingType(e->result, "", e->name, true));
            fputs("return true; }\n", f);
        }
    fputs("#endif\n", f);
}

static void JsonString(FILE* f, const char* s) {
    fputc('"', f);
    for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
        if (*p == '"' || *p == '\\') {
            fputc('\\', f);
            fputc(*p, f);
        } else if (*p < 32 || *p == '<' || *p == '>' || *p == '&')
            fprintf(f, "\\u%04x", (unsigned)*p);
        else
            fputc(*p, f);
    }
    fputc('"', f);
}
static void Signature(FILE* f, const Entry* e) {
    if (!strcmp(e->scope, "macro"))
        fputs(e->args, f);
    else
        fprintf(f, "%s %s%s;", e->result, e->name, e->args);
}
static bool Contains(const char* text, const char* word) {
    size_t n = strlen(word);
    for (const char* p = text; *p; ++p) {
        size_t i = 0;
        while (i < n && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)word[i])) ++i;
        if (i == n) return true;
    }
    return !n;
}
static bool Validate(void) {
    for (size_t i = 0; i < COUNT; ++i) {
        const Entry* e = &entries[i];
        const char* required[] = {e->scope, e->name,   e->args,   e->category, e->summary, e->parameters, e->returns,
                                  e->phase, e->effect, e->errors, e->cost,     e->example, e->source,     e->test};
        for (size_t k = 0; k < sizeof(required) / sizeof(required[0]); ++k)
            if (!required[k][0]) {
                fprintf(stderr, "Empty field: %s\n", e->name);
                return false;
            }
        if (strcmp(e->scope, "core") && strcmp(e->scope, "advanced") && strcmp(e->scope, "tools") &&
            strcmp(e->scope, "callback") && strcmp(e->scope, "macro"))
            return false;
        if (strcmp(e->effect, "query") && strcmp(e->effect, "consume") && strcmp(e->effect, "request") &&
            strcmp(e->effect, "frame") && strcmp(e->effect, "write") && strcmp(e->effect, "callback"))
            return false;
        for (const char* p = e->name; *p; ++p)
            if (!isalnum((unsigned char)*p) && *p != '_') return false;
        for (size_t j = 0; j < i; ++j)
            if (!strcmp(e->name, entries[j].name)) {
                fprintf(stderr, "Duplicate: %s\n", e->name);
                return false;
            }
        FILE* f = NULL;
        if (fopen_s(&f, e->source, "rb") || !f) {
            fprintf(stderr, "Missing source: %s\n", e->source);
            return false;
        }
        fclose(f);
        if (fopen_s(&f, e->test, "rb") || !f) {
            fprintf(stderr, "Missing test: %s\n", e->test);
            return false;
        }
        fclose(f);
    }
    return true;
}
static void WriteJson(FILE* f) {
    fputs("{\"schema_version\":1,\"binding_status\":\"explicit_vm_subset\",\"functions\":[\n", f);
    const char* keys[] = {"scope",   "return_type",    "name",    "arguments", "category",
                          "summary", "parameter_help", "returns", "phase",     "effect",
                          "errors",  "cost",           "example", "source",    "test"};
    for (size_t i = 0; i < COUNT; ++i) {
        const Entry* e = &entries[i];
        const char* values[] = {e->scope, e->result, e->name,   e->args, e->category, e->summary, e->parameters, e->returns,
                                e->phase, e->effect, e->errors, e->cost, e->example,  e->source,  e->test};
        fputc('{', f);
        for (size_t k = 0; k < 15; ++k) {
            if (k) fputc(',', f);
            JsonString(f, keys[k]);
            fputc(':', f);
            JsonString(f, values[k]);
        }
        fputs(",\"vm_binding\":", f);
        JsonString(f, Bound(e->name) ? "generated"
                      : (!strcmp(e->name, "After") || !strcmp(e->name, "Every") || !strcmp(e->name, "Cancel") ||
                         !strcmp(e->name, "Scheduled") || !strcmp(e->name, "On"))
                          ? "event_adapter"
                          : "c_only");
        fputs(i + 1 == COUNT ? "}\n" : "},\n", f);
    }
    fputs("]}\n", f);
}
static void WriteCore(FILE* f) {
    fputs(
        "// GENERATED from api/catalog.inc. Edit source, then run catalog.bat.\n#ifndef MAG_GENERATED_CORE_H\n#define MAG_GENERATED_CORE_H\n",
        f);
    for (size_t i = 0; i < COUNT; ++i)
        if (strcmp(entries[i].scope, "advanced") && strcmp(entries[i].scope, "tools")) {
            fprintf(f, "// %s\n// %s | %s\n", entries[i].summary, entries[i].phase, entries[i].returns);
            Signature(f, &entries[i]);
            fputc('\n', f);
        }
    fputs("#endif\n", f);
}
static void WriteTools(FILE* f) {
    fputs(
        "// GENERATED from api/catalog.inc. Gelistirme araclari: editor, dal/replay ve hata ayiklama.\n#ifndef MAG_GENERATED_TOOLS_H\n#define MAG_GENERATED_TOOLS_H\n",
        f);
    for (size_t i = 0; i < COUNT; ++i)
        if (!strcmp(entries[i].scope, "tools")) {
            fprintf(f, "// %s\n// %s | %s\n", entries[i].summary, entries[i].phase, entries[i].returns);
            Signature(f, &entries[i]);
            fputc('\n', f);
        }
    fputs("#endif\n", f);
}
// project.mag -> src/game/content.h: icerik ve oyun durumu adlari derlemede denetlenir.
static char content_source[600] = "data/project.mag";
static bool quiet_check;
static void ContentName(const char* id, char* out) {
    size_t n = 0;
    for (; id[n] && n < 63; ++n) {
        char c = id[n];
        out[n] = (char)(c == '.' || c == '-' ? '_' : (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c);
    }
    out[n] = 0;
}
static void WriteContent(FILE* f) {
    static const char* kinds[] = {"room",  "item",     "animation", "image", "settings", "script",   "character",
                                  "quest", "dialogue", "scenario",  "sound", "action",   "template", "mini",
                                  "rig",   "motion",   "lore",      "font",  "ui",       "tileset",  "cinema"};
    FILE* in = NULL;
    if (fopen_s(&in, content_source, "rb") || !in) {
        ++failures;
        return;
    }
    fputs(
        "// GENERATED from data/project.mag by catalog.bat. Adlar project.mag'deki siradan gelir;\n// yeni kaydi sona ekle, kayit dosyalari bu numaralari kullanir.\n#ifndef MAG_GAME_CONTENT_H\n#define MAG_GAME_CONTENT_H\nenum {\n",
        f);
    char line[512];
    enum { KINDS = sizeof(kinds) / sizeof(kinds[0]) };
    int counts[KINDS] = {0}, flags = 0, values = 0, stats = 0, damages = 0, abilities = 0, regions = 0;
    while (fgets(line, sizeof(line), in)) {
        char* hash = strchr(line, '#');
        if (hash) *hash = 0;
        char* words[4] = {0};
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(line, " \t\r\n", &context); word && n < 4; word = strtok_s(NULL, " \t\r\n", &context))
            words[n++] = word;
        if (n && !strcmp(words[0], "region_level")) continue; // bolgenin duzeyi sabit uretmez
        // Eksikler 6: STAT_AD (MAG_STAT_BASE + sira), DAMAGE_AD (1 + sira), ABILITY_AD; Eksikler 16: REGION_AD
        if (n >= 2 && (!strcmp(words[0], "stat") || !strcmp(words[0], "damage") || !strcmp(words[0], "ability") ||
                       !strcmp(words[0], "region"))) {
            char id[128], constant[64];
            snprintf(id, sizeof(id), "%.10s_%.40s", words[0], words[1]);
            ContentName(id, constant);
            fprintf(f, "    %s = %d,\n", constant,
                    words[0][0] == 's'   ? 1000 + stats++
                    : words[0][0] == 'd' ? 1 + damages++
                    : words[0][0] == 'r' ? regions++
                                         : abilities++);
            continue;
        }
        // footstep (zemin tablosu), capacity (kapasite), tempo/vary/alt/caption (ses secenekleri), award (basarim), palette ve relief (gorselin paleti, kabartisi) sabit uretmez
        if (n < 2 || n > 3 || !strcmp(words[0], "MAG_PROJECT") || !strcmp(words[0], "footstep") ||
            !strcmp(words[0], "capacity") || !strcmp(words[0], "palette") || !strcmp(words[0], "relief") ||
            !strcmp(words[0], "tempo") || !strcmp(words[0], "vary") || !strcmp(words[0], "alt") || !strcmp(words[0], "caption") ||
            !strcmp(words[0], "award"))
            continue;
        const char* kind = words[0];
        const char* id = words[1];
        char name[64];
        ContentName(id, name);
        const bool named = n == 2 || (n == 3 && !strcmp(words[2], "forever")); // flag ad [forever] (Eksikler 7)
        if (named && !strcmp(kind, "flag")) {
            fprintf(f, "    %s = %d,\n", name, flags++);
            continue;
        }
        if (named && !strcmp(kind, "value")) {
            fprintf(f, "    %s = %d,\n", name, 512 + values++); // MAG_GAME_VALUE_LIMIT (project.c)
            continue;
        }
        int k = 0;
        for (; k < KINDS; ++k)
            if (!strcmp(kind, kinds[k])) break;
        if (k == KINDS || n != 3) {
            ++failures;
            continue;
        }
        int ordinal = counts[k]++;
        // Ayar, betik, karakter, gorev, diyalog ve senaryo @ad ile ya da kendi kimlikleriyle kullanilir.
        if (k == 4 || (k >= 5 && k <= 9) || k >= 14) continue; // iskelet, hareket, lore, font, ui ve tileset @ad ile kullanilir
        fprintf(f, "    %s = %d,\n", name, k == 0 ? -1000 - ordinal : k == 11 ? 1000 + ordinal : ordinal);
    }
    fclose(in);
    fputs("    MAG_CONTENT_END\n};\n#endif\n", f);
}
static void WriteAdvanced(FILE* f) {
    fputs("// GENERATED from api/catalog.inc.\n#ifndef MAG_GENERATED_ADVANCED_H\n#define MAG_GENERATED_ADVANCED_H\n", f);
    for (size_t i = 0; i < COUNT; ++i)
        if (!strcmp(entries[i].scope, "advanced")) {
            fprintf(f, "// %s\n// %s | %s\n", entries[i].summary, entries[i].phase, entries[i].returns);
            Signature(f, &entries[i]);
            fputc('\n', f);
        }
    fputs("#endif\n", f);
}
// Editorde C oyununu DLL olarak calistirmak icin mag_editor.exe'nin disa aktardigi motor fonksiyonlari.
static void WriteExports(FILE* f) {
    fputs(
        "; GENERATED from api/catalog.inc. Editor oyun DLL'i bu adlari mag_editor.exe'den alir.\nEXPORTS\n    MagRegisterEvent\n",
        f);
    for (size_t i = 0; i < COUNT; ++i)
        if (!strcmp(entries[i].scope, "core") || !strcmp(entries[i].scope, "advanced") || !strcmp(entries[i].scope, "tools"))
            fprintf(f, "    %s\n", entries[i].name);
}
static void WriteBook(FILE* f) {
    fprintf(f, "# MAG fonksiyon başvurusu\n\napi/catalog.inc kaynağından üretilmiştir: %zu kayıt.\n\n", COUNT);
    fputs(
        "Kullanım parçaları tek başına oyun değildir. catalog_* adları testteki örnek nesne/iş kimliklerini, CatalogRoom/Action/Convert örnek callback'lerini temsil eder. Her parça derlenir; anlamlı çalışan tarifler examples/catalog_recipes.h dosyasından test edilir. Bağlı test, ilgili davranışın regresyon testidir; her satır için tam kapsam iddiası yoktur.\n\nKatalog motorun kullanıcı API'sidir; platform Engine_* ve iç Mag* fonksiyonları dahil değildir. VM için açık güvenli bağlama listesi api/script_bindings.inc içindedir. Ham işaretçili C çağrıları ve dış yan etkiler otomatik açılmaz; düğüm bağlayıcısı sonraki aşamadadır.\n\n",
        f);
    for (size_t i = 0; i < COUNT; ++i) {
        const Entry* e = &entries[i];
        fprintf(f, "## %s\n\n```c\n", e->name);
        Signature(f, e);
        fputs("\n```\n\n", f);
        fprintf(
            f,
            "%s\n\n- Paket: %s (%s)\n- Parametreler: %s\n- Dönüş: %s\n- Çağrı yeri: %s\n- Etki: `%s`\n- Koşullar/hatalar: %s\n- Maliyet: %s\n\n```c\n%s\n```\n\n[Kaynak](../../%s) · [İlgili test](../../%s)\n\n",
            e->summary, e->category, e->scope, e->parameters, e->returns, e->phase, e->effect, e->errors, e->cost, e->example,
            e->source, e->test);
    }
}
static void WriteExamples(FILE* f) {
    fputs("// GENERATED: compile each documented usage fragment against real public declarations.\n", f);
    for (size_t i = 0; i < COUNT; ++i)
        fprintf(f, "static void CatalogExample_%s(void) { %s }\n", entries[i].name, entries[i].example);
    fputs("static void (*const catalog_examples[])(void)={\n", f);
    for (size_t i = 0; i < COUNT; ++i) fprintf(f, "CatalogExample_%s,\n", entries[i].name);
    fputs("};\n", f);
}

static const char* FriendlyType(const char* type) {
    if (!strcmp(type, "ML_BOOL")) return "bool";
    if (!strcmp(type, "ML_NUMBER")) return "number";
    if (!strcmp(type, "ML_STRING")) return "string";
    if (!strcmp(type, "ML_OBJECT")) return "object";
    if (!strcmp(type, "ML_VOID")) return "void";
    return "int";
}
static void WriteLanguageBook(FILE* f) {
    fputs(
        "# Oyun dilinden motor çağrıları\n\nKatalog imzalarından üretilir. `number` binde bir hassasiyettedir. C int/u32 sınırına sığmayan argüman VM hatasıdır. bool dönüşü false olan normal motor işlemi VM hatası sayılmaz; dönüşü kontrol et.\n\nDosya yükleme, kayıt servis istekleri, C callback/işaretçi API'leri bu listede yoksa C başlangıcında kalır.\n\n",
        f);
    for (size_t i = 0; i < COUNT; ++i)
        if (Bound(entries[i].name)) {
            const Entry* e = &entries[i];
            char types[12][64], names[12][64];
            int n = BindingArgs(e, types, names);
            fprintf(f, "## %s\n\n```c\n%s %s(", e->name, FriendlyType(BindingType(e->result, "", e->name, true)), e->name);
            for (int k = 0; k < n; ++k)
                fprintf(f, "%s%s %s", k ? ", " : "", FriendlyType(BindingType(types[k], names[k], e->name, false)), names[k]);
            fprintf(f, ");\n```\n\n%s\n\n", e->summary);
        }
    fputs(
        "## Olay uyarlayıcıları\n\n```c\nint After(int milliseconds, event action);\nint Every(int milliseconds, event action);\nbool Cancel(int job);\nbool Scheduled(int job);\nbool On(object target, int event, event action);\n```\n\nC fonksiyon adresi yerine parametresiz void betik fonksiyonunun adını ver. Betik işleri ayrı 64 yuvalı kuyruktadır; oda geçişinde kendiliğinden silinmez, Cancel ile yönetilir. On ile bağlanan fonksiyon olay anında çalışır; olayın sahibi Self() ile okunur.\n",
        f);
}

static void WriteHtml(FILE* f) {
    FILE* in = NULL;
    if (fopen_s(&in, "tools/catalog_page.html", "rb") || !in) {
        ++failures;
        return;
    }
    char line[4096];
    bool inserted = false;
    while (fgets(line, sizeof(line), in)) {
        if (strstr(line, "@@CATALOG@@")) {
            WriteJson(f);
            inserted = true;
        } else
            fputs(line, f);
    }
    if (ferror(in) || !inserted) ++failures;
    fclose(in);
}
static bool Emit(const char* path, void (*writer)(FILE*), bool check) {
    FILE* generated = tmpfile();
    if (!generated) return false;
    writer(generated);
    bool ok = !ferror(generated);
    rewind(generated);
    FILE* target = NULL;
    if (check) {
        if (fopen_s(&target, path, "rb") || !target) ok = false;
        if (target) {
            int a, b;
            do {
                a = fgetc(generated);
                b = fgetc(target);
                if (a != b) ok = false;
            } while (ok && a != EOF);
            if (ferror(target)) ok = false;
            fclose(target);
        }
        if (!ok && !quiet_check) fprintf(stderr, "STALE: %s -- run catalog.bat\n", path);
    } else {
        if (fopen_s(&target, path, "wb") || !target) ok = false;
        if (target) {
            char bytes[8192];
            size_t n;
            while ((n = fread(bytes, 1, sizeof(bytes), generated)) != 0)
                if (fwrite(bytes, 1, n, target) != n) ok = false;
            if (fclose(target)) ok = false;
        }
    }
    fclose(generated);
    return ok;
}
// 27.2: her fonksiyon betikte ya bagli, ya olay uyarlayicisi, ya da gerekcesiyle acilmamis olmalidir (tam olarak biri).
static bool CheckExposure(void) {
    bool ok = true;
    for (size_t i = 0; i < COUNT; ++i) {
        const Entry* e = &entries[i];
        if (!strcmp(e->scope, "macro")) continue;
        int ways = (Bound(e->name) ? 1 : 0) + (Adapter(e->name) ? 1 : 0) + (Unbound(e->name) ? 1 : 0);
        if (ways != 1) {
            fprintf(stderr,
                    "[HATA] %s: betikte %s. api/script_bindings.inc'e ekle ya da api/script_unbound.inc'e gerekcesini yaz.\n",
                    e->name, ways ? "birden fazla yerde" : "bagli degil ve gerekcesi yok");
            ok = false;
        }
    }
    for (size_t k = 0; k < sizeof(unbound_names) / sizeof(unbound_names[0]); ++k) {
        bool found = false;
        for (size_t i = 0; i < COUNT; ++i)
            if (!strcmp(entries[i].name, unbound_names[k].name)) found = true;
        if (!found || !unbound_names[k].why[0]) {
            fprintf(stderr, "[HATA] api/script_unbound.inc: %s katalogda yok ya da gerekcesi bos.\n", unbound_names[k].name);
            ok = false;
        }
    }
    return ok;
}
static void WriteLanguageBook(FILE* f);
static void WriteLanguageBookAll(FILE* f) {
    WriteLanguageBook(f);
    fputs(
        "## Betiğe açılmayanlar\n\nBu fonksiyonlar oyun dilinden çağrılmaz; gerekçeleri `api/script_unbound.inc` dosyasındadır.\n\n| Fonksiyon | Gerekçe |\n|---|---|\n",
        f);
    for (size_t k = 0; k < sizeof(unbound_names) / sizeof(unbound_names[0]); ++k)
        fprintf(f, "| `%s` | %s |\n", unbound_names[k].name, unbound_names[k].why);
}
int main(int argc, char** argv) {
    if (!Validate()) {
        fputs("Catalog validation failed.\n", stderr);
        return 1;
    }
    if (!CheckExposure()) return 1;
    if (argc == 3 && !strcmp(argv[1], "--find")) {
        int found = 0;
        for (size_t i = 0; i < COUNT; ++i) {
            const Entry* e = &entries[i];
            if (Contains(e->name, argv[2]) || Contains(e->summary, argv[2]) || Contains(e->category, argv[2])) {
                Signature(stdout, e);
                printf("\n  %s\n  %s / %s\n", e->summary, e->phase, e->effect);
                ++found;
            }
        }
        return found ? 0 : 2;
    }
    // --content <kok>: <kok>/data/project.mag -> <kok>/src/game/content.h; icerik degismediyse dosyaya dokunmaz
    // (editordeki C girisi kaynak zamanina bakar). Motor deposu disindaki projeler icin game_dll.bat cagirir.
    if (argc == 3 && !strcmp(argv[1], "--content")) {
        static char path[600];
        sprintf_s(content_source, sizeof(content_source), "%s/data/project.mag", argv[2]);
        sprintf_s(path, sizeof(path), "%s/src/game/content.h", argv[2]);
        quiet_check = true;
        if (Emit(path, WriteContent, true)) return 0;
        failures = 0;
        if (!Emit(path, WriteContent, false) || failures) {
            fprintf(stderr, "[HATA] %s okunamadi veya %s yazilamadi\n", content_source, path);
            return 1;
        }
        printf("content.h yenilendi: %s\n", path);
        return 0;
    }
    if (argc != 2 || (strcmp(argv[1], "--check") && strcmp(argv[1], "--write"))) {
        puts("Usage: mag_catalog --write | --check | --find word");
        return 2;
    }
    bool check = !strcmp(argv[1], "--check");
    if (!Emit("src/engine/generated/script_bindings.inc", WriteBindings, check)) ++failures;
    if (!Emit("src/engine/generated/api_core.h", WriteCore, check)) ++failures;
    if (!Emit("src/engine/generated/api_advanced.h", WriteAdvanced, check)) ++failures;
    if (!Emit("src/engine/generated/api_tools.h", WriteTools, check)) ++failures;
    if (!Emit("src/game/content.h", WriteContent, check)) ++failures;
    if (!Emit("src/engine/generated/mag_exports.def", WriteExports, check)) ++failures;
    if (!Emit("docs/reference/language_bindings.md", WriteLanguageBookAll, check)) ++failures;
    if (!Emit("docs/reference/functions.md", WriteBook, check)) ++failures;
    if (!Emit("docs/reference/functions.json", WriteJson, check)) ++failures;
    if (!Emit("docs/reference/index.html", WriteHtml, check)) ++failures;
    if (!Emit("tests/generated/catalog_examples.inc", WriteExamples, check)) ++failures;
    if (failures) return 1;
    printf("PASS: %zu catalog records; declarations, reference, search and examples %s.\n", COUNT,
           check ? "current" : "generated");
    return 0;
}
