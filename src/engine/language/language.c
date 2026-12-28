// Oyun dili .magc: sozcuk ayirici, derleyici ve sanal makine tek dosyada. Motoru bilmez; motor baglari core/script.c'dedir.
// Ayrinti: docs/motor/30-derleyici-ve-vm.md.
#include "language.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <stdarg.h>

enum { MT_ID = 256, MT_NUM, MT_TEXT, MT_EQ, MT_NE, MT_LE, MT_GE, MT_AND, MT_OR, MT_INC, MT_DEC, MT_ADDSET, MT_SUBSET };
enum {
    MI_CONST,
    MI_LOCAL,
    MI_GLOBAL,
    MI_SETLOCAL,
    MI_SETGLOBAL,
    MI_POP,
    MI_DUP,
    MI_CAST,
    MI_NEG,
    MI_NOT,
    MI_ADD,
    MI_SUB,
    MI_MUL,
    MI_DIV,
    MI_MOD,
    MI_EQ,
    MI_NE,
    MI_LT,
    MI_LE,
    MI_GT,
    MI_GE,
    MI_JUMP,
    MI_JZ,
    MI_CALL,
    MI_HOST,
    MI_RETURN,
    MI_WAIT,
    MI_ELEM,
    MI_GLOBALX,
    MI_SETGLOBALX,
    MI_LOCALX,
    MI_SETLOCALX
};
typedef struct {
    int kind, line, col;
    char text[257];
} MlToken;
typedef struct {
    MlProgram* p;
    const MlHost* host;
    MlError* error;
    MlToken tokens[ML_TOKENS];
    int nt, at, depth;
    char constants[ML_CONSTANTS][64], enums[32][64];
    int64_t values[ML_CONSTANTS];
    int ctypes[ML_CONSTANTS];
    int nc, ne;
    MlFunction* fn;
    int scope, live[ML_LOCALS], scopes[ML_LOCALS], nl;
    int loop_start[32], breaks[32][128], nb[32], loops;
    // struct ve sabit diziler (yalniz global): duz global yuvalara acilir.
    struct {
        char name[64], fields[16][64];
        int types[16], count;
    } structs[ML_STRUCTS];
    int ns;
    struct {
        char name[64];
        int base, type, count;
    } aggs[ML_AGGREGATES];
    int na; // type: ML_* ya da ML_STRUCT+i, count 0 = dizi degil
    // Yerel dizi/struct (Asama 20.2): taban yuvasinda tur ve eleman sayisi; diger yuvalar 'ad#k' adli (aranamaz).
    bool lagg[ML_LOCALS];
    int lagg_type[ML_LOCALS], lagg_count[ML_LOCALS];
} MlCompiler;
enum { ML_STRUCT = 16 };
static bool MlFail(MlError* e, int line, int column, const char* format, ...) {
    if (!e->text[0]) {
        va_list ap;
        va_start(ap, format);
        vsnprintf(e->text, sizeof(e->text), format, ap);
        va_end(ap);
        e->line = line;
        e->column = column;
    }
    return false;
}
static MlToken* MlTokenAt(MlCompiler* c) {
    return &c->tokens[c->at < c->nt ? c->at : c->nt - 1];
}
static bool MlBad(MlCompiler* c, const char* s) {
    MlToken* t = MlTokenAt(c);
    return MlFail(c->error, t->line, t->col, "%s near '%s'", s, t->text);
}
static bool MlIs(MlCompiler* c, const char* s) {
    return MlTokenAt(c)->kind != MT_TEXT && MlTokenAt(c)->kind != MT_NUM && !strcmp(MlTokenAt(c)->text, s);
}
static bool MlTake(MlCompiler* c, const char* s) {
    if (MlIs(c, s)) {
        ++c->at;
        return true;
    }
    return false;
}
static bool MlNeed(MlCompiler* c, const char* s) {
    return MlTake(c, s) || MlBad(c, s);
}
static bool MlIdent(MlCompiler* c, char* name) {
    MlToken* t = MlTokenAt(c);
    if (t->kind != MT_ID || strlen(t->text) >= 64) return MlBad(c, "Expected identifier (max 63 bytes)");
    strcpy_s(name, 64, t->text);
    ++c->at;
    return true;
}
static bool MlLex(MlCompiler* c, const char* s) {
    int line = 1, col = 1, base = 0; // base: dosya sirasi * ML_LINE_FILE (include, 27.3b)
    size_t pos = 0;
    if (strlen(s) >= ML_SOURCE_BYTES) return MlFail(c->error, 1, 1, "Source exceeds 1 MiB");
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) pos = 3;
    while (s[pos]) {
        unsigned char ch = (unsigned char)s[pos];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            if (ch == '\n') {
                ++line;
                col = 0;
            }
            ++pos;
            ++col;
            continue;
        }
        if (ch == '/' && s[pos + 1] == '/') {
            while (s[pos] && s[pos] != '\n') {
                ++pos;
                ++col;
            }
            continue;
        }
        if (ch == '/' && s[pos + 1] == '*') {
            pos += 2;
            col += 2;
            while (s[pos] && !(s[pos] == '*' && s[pos + 1] == '/')) {
                if (s[pos] == '\n') {
                    ++line;
                    col = 0;
                }
                ++pos;
                ++col;
            }
            if (!s[pos]) return MlFail(c->error, base + line, col, "Unterminated comment");
            pos += 2;
            col += 2;
            continue;
        }
        if (ch == '#') { // "#file "ad" N": MlExpand'in yazdigi dosya ve satir isareti (include)
            char name[128];
            int n = 0, number = 0, index = 0;
            if (strncmp(s + pos, "#file \"", 7)) return MlFail(c->error, base + line, col, "Unsupported character");
            pos += 7;
            while (s[pos] && s[pos] != '"' && s[pos] != '\n' && n < 127) name[n++] = s[pos++];
            name[n] = 0;
            if (s[pos] != '"') return MlFail(c->error, base + line, col, "Invalid file marker");
            ++pos;
            while (s[pos] == ' ') ++pos;
            while (s[pos] >= '0' && s[pos] <= '9' && number < ML_LINE_FILE) number = number * 10 + (s[pos++] - '0');
            if (name[0]) {
                for (index = 1; index < c->p->files_count; ++index)
                    if (!strcmp(c->p->files[index], name)) break;
                if (index == c->p->files_count) {
                    if (index == ML_FILES) return MlFail(c->error, base + line, col, "Too many included files");
                    strcpy_s(c->p->files[index], 128, name);
                    ++c->p->files_count;
                }
            }
            base = index * ML_LINE_FILE;
            line = number - 1; // isaret satirinin sonundaki yeni satir N yapar
            col = 1;
            while (s[pos] && s[pos] != '\n') ++pos;
            continue;
        }
        if (c->nt >= ML_TOKENS - 1) return MlFail(c->error, base + line, col, "Token capacity exceeded");
        MlToken* t = &c->tokens[c->nt++];
        t->line = base + line;
        t->col = col;
        int n = 0;
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_') {
            t->kind = MT_ID;
            while ((s[pos] >= 'a' && s[pos] <= 'z') || (s[pos] >= 'A' && s[pos] <= 'Z') || (s[pos] >= '0' && s[pos] <= '9') ||
                   s[pos] == '_') {
                if (n == 63) return MlFail(c->error, base + line, col, "Identifier exceeds 63 bytes");
                t->text[n++] = s[pos++];
                ++col;
            }
        } else if (ch == '0' && (s[pos + 1] == 'x' || s[pos + 1] == 'X')) { // onaltilik (renk): 0xFFD38A
            t->kind = MT_NUM;
            uint64_t hex = 0;
            pos += 2;
            for (;; ++n, ++pos) {
                char d = s[pos];
                int v = d >= '0' && d <= '9'   ? d - '0'
                        : d >= 'a' && d <= 'f' ? d - 'a' + 10
                        : d >= 'A' && d <= 'F' ? d - 'A' + 10
                                               : -1;
                if (v < 0) break;
                if (n == 15) return MlFail(c->error, base + line, col, "Hex number too long");
                hex = hex * 16 + (uint64_t)v;
            }
            if (!n) return MlFail(c->error, base + line, col, "Hex number needs digits after 0x");
            col += n + 2;
            n = snprintf(t->text, sizeof(t->text), "%llu", (unsigned long long)hex);
        } else if (ch >= '0' && ch <= '9') {
            t->kind = MT_NUM;
            while ((s[pos] >= '0' && s[pos] <= '9') || s[pos] == '.') {
                if (n == 63) return MlFail(c->error, base + line, col, "Number too long");
                t->text[n++] = s[pos++];
                ++col;
            }
        } else if (ch == '"') {
            t->kind = MT_TEXT;
            ++pos;
            ++col;
            while (s[pos] && s[pos] != '"') {
                char v = s[pos++];
                ++col;
                if (v == '\n' || v == '\r') return MlFail(c->error, base + line, col, "Newline in string; use \\n");
                if (v == '\\') {
                    v = s[pos++];
                    ++col;
                    if (v == 'n')
                        v = '\n';
                    else if (v == 't')
                        v = '\t';
                    else if (v != '"' && v != '\\')
                        return MlFail(c->error, base + line, col, "Invalid string escape");
                }
                if (n == 256) return MlFail(c->error, base + line, col, "String exceeds 256 bytes");
                t->text[n++] = v;
            }
            if (s[pos] != '"') return MlFail(c->error, base + line, col, "Unterminated string");
            ++pos;
            ++col;
        } else {
            const char* pairs[] = {"==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-="};
            const int kinds[] = {MT_EQ, MT_NE, MT_LE, MT_GE, MT_AND, MT_OR, MT_INC, MT_DEC, MT_ADDSET, MT_SUBSET};
            t->kind = ch;
            t->text[n++] = (char)ch;
            ++pos;
            ++col;
            for (int i = 0; i < 10; ++i)
                if (ch == pairs[i][0] && s[pos] == pairs[i][1]) {
                    t->kind = kinds[i];
                    t->text[n++] = s[pos++];
                    ++col;
                    break;
                }
            if (t->kind < 256 && !strchr("{}();,=+-*/%!<>.[]", ch))
                return MlFail(c->error, base + line, col, "Unsupported character");
        }
        t->text[n] = 0;
    }
    MlToken* end = &c->tokens[c->nt++];
    end->line = base + line;
    end->col = col;
    return true;
}
static int MlType(MlCompiler* c) {
    const char* names[] = {"void", "int", "bool", "number", "string", "object", "event"};
    for (int i = 0; i < 7; ++i)
        if (MlIs(c, names[i])) {
            ++c->at;
            return i;
        }
    for (int i = 0; i < c->ne; ++i)
        if (MlIs(c, c->enums[i])) {
            ++c->at;
            return ML_INT;
        }
    for (int i = 0; i < c->ns; ++i)
        if (MlIs(c, c->structs[i].name)) {
            ++c->at;
            return ML_STRUCT + i;
        }
    return -1;
}
static int MlAggregate(MlCompiler* c, const char* name) {
    for (int i = 0; i < c->na; ++i)
        if (!strcmp(c->aggs[i].name, name)) return i;
    return -1;
}
int MlFind(const MlProgram* p, const char* name) {
    for (int i = 0; i < p->functions_count; ++i)
        if (!strcmp(p->functions[i].sig.name, name)) return i;
    return -1;
}
static int MlGlobal(MlCompiler* c, const char* name) {
    for (int i = 0; i < c->p->global_count; ++i)
        if (!strcmp(c->p->globals[i], name)) return i;
    return -1;
}
static int MlConstantIndex(MlCompiler* c, const char* name) {
    for (int i = 0; i < c->nc; ++i)
        if (!strcmp(c->constants[i], name)) return i;
    return -1;
}
static int MlHostIndex(MlCompiler* c, const char* name) {
    for (int i = 0; i < c->host->count; ++i)
        if (!strcmp(c->host->signatures[i].name, name)) return i;
    return -1;
}
// Yanlis yazilan ad icin en yakin bilinen ad (27.2): harf buyuklugu farki ya da en cok iki harflik fark.
static int MlNameDistance(const char* a, const char* b) {
    int la = (int)strlen(a), lb = (int)strlen(b), row[65];
    if (la > 63 || lb > 63 || la - lb > 2 || lb - la > 2) return 99;
    for (int j = 0; j <= lb; ++j) row[j] = j;
    for (int i = 1; i <= la; ++i) {
        int prev = row[0];
        row[0] = i;
        for (int j = 1; j <= lb; ++j) {
            char x = a[i - 1], y = b[j - 1];
            if (x >= 'A' && x <= 'Z') x = (char)(x + 32);
            if (y >= 'A' && y <= 'Z') y = (char)(y + 32);
            int keep = row[j], best = prev + (x == y ? 0 : 1);
            if (row[j] + 1 < best) best = row[j] + 1;
            if (row[j - 1] + 1 < best) best = row[j - 1] + 1;
            row[j] = best;
            prev = keep;
        }
    }
    return row[lb];
}
static void MlNearest(const char* name, const char* candidate, int* best, const char** found) {
    int d = MlNameDistance(name, candidate);
    if (d < *best) {
        *best = d;
        *found = candidate;
    }
}
// Bilinmeyen ad hatasi: adi ve varsa en yakin bilinen adi yazar. call: fonksiyon cagrisi (betik + motor fonksiyonlari);
// degilse degisken (yerel, global, sabit) ya da olay adi.
static bool MlUnknown(MlCompiler* c, const char* what, const char* name, bool call) {
    int best = (strlen(name) <= 3 ? 1 : 2) + 1;
    const char* found = NULL;
    char text[220];
    for (int i = 0; i < c->p->functions_count; ++i) MlNearest(name, c->p->functions[i].sig.name, &best, &found);
    if (call) {
        for (int i = 0; i < c->host->count; ++i) MlNearest(name, c->host->signatures[i].name, &best, &found);
    } else {
        for (int i = c->nl - 1; i >= 0; --i) MlNearest(name, c->fn->names[c->live[i]], &best, &found);
        for (int i = 0; i < c->p->global_count; ++i) MlNearest(name, c->p->globals[i], &best, &found);
        for (int i = 0; i < c->nc; ++i) MlNearest(name, c->constants[i], &best, &found);
    }
    if (found)
        snprintf(text, sizeof(text), "%s '%s' - did you mean '%s'?", what, name, found);
    else
        snprintf(text, sizeof(text), "%s '%s'", what, name);
    return MlBad(c, text);
}
static bool MlFreeName(MlCompiler* c, const char* name) {
    const char* reserved[] = {"int",   "bool",   "void",  "number", "string", "object",  "event",    "enum",
                              "if",    "else",   "while", "for",    "return", "break",   "continue", "true",
                              "false", "struct", "room",  "wait",   "until",  "foreach", "in"};
    for (size_t i = 0; i < sizeof(reserved) / sizeof(reserved[0]); ++i)
        if (!strcmp(name, reserved[i])) return false;
    for (int i = 0; i < c->ne; ++i)
        if (!strcmp(name, c->enums[i])) return false;
    for (int i = 0; i < c->ns; ++i)
        if (!strcmp(name, c->structs[i].name)) return false;
    if (MlAggregate(c, name) >= 0) return false;
    return MlFind(c->p, name) < 0 && MlGlobal(c, name) < 0 && MlConstantIndex(c, name) < 0 && MlHostIndex(c, name) < 0;
}
static int MlString(MlCompiler* c, const char* text) {
    for (int i = 0; i < c->p->strings_count; ++i)
        if (!strcmp(c->p->strings[i], text)) return i;
    if (c->p->strings_count == ML_STRINGS) {
        MlBad(c, "String capacity exceeded");
        return 0;
    }
    int i = c->p->strings_count++;
    strcpy_s(c->p->strings[i], 257, text);
    return i;
}
static bool MlLiteral(MlCompiler* c, MlValue* value) {
    bool neg = MlTake(c, "-");
    MlToken* t = MlTokenAt(c);
    if (t->kind == MT_NUM) {
        uint64_t n = 0, limit = neg ? (UINT64_C(1) << 63) : INT64_MAX;
        int decimals = -1;
        for (const char* s = t->text; *s; ++s) {
            if (*s == '.') {
                if (decimals >= 0) return MlBad(c, "Invalid decimal");
                decimals = 0;
                continue;
            }
            if (decimals >= 0 && ++decimals > 3) return MlBad(c, "number has at most 3 fractional digits");
            unsigned digit = (unsigned)(*s - '0');
            if (n > (limit - digit) / 10) return MlBad(c, "Literal overflow");
            n = n * 10 + digit;
        }
        if (decimals == 0) return MlBad(c, "Missing fraction");
        value->type = decimals < 0 ? ML_INT : ML_NUMBER;
        while (decimals >= 0 && decimals++ < 3) {
            if (n > limit / 10) return MlBad(c, "Literal overflow");
            n *= 10;
        }
        value->n = neg ? (n == (UINT64_C(1) << 63) ? INT64_MIN : -(int64_t)n) : (int64_t)n;
        ++c->at;
        return true;
    }
    if (neg) return MlBad(c, "Expected numeric literal");
    if (t->kind == MT_TEXT) {
        *value = (MlValue){MlString(c, t->text), ML_STRING};
        ++c->at;
        return !c->error->text[0];
    }
    if (MlIs(c, "true") || MlIs(c, "false")) {
        *value = (MlValue){MlIs(c, "true"), ML_BOOL};
        ++c->at;
        return true;
    }
    int k = MlConstantIndex(c, t->text);
    if (k >= 0) {
        *value = (MlValue){c->values[k], c->ctypes[k] ? c->ctypes[k] : ML_INT};
        ++c->at;
        return true;
    }
    return MlBad(c, "Expected constant initializer");
}
static bool MlConvert(MlValue* v, int type) {
    if (v->type == type) return true;
    if (v->type == ML_INT && type == ML_NUMBER && v->n <= INT64_MAX / ML_SCALE && v->n >= INT64_MIN / ML_SCALE) {
        v->n *= ML_SCALE;
        v->type = type;
        return true;
    }
    return false;
}
static bool MlFunctionHead(MlCompiler* c, const char* name, int type, bool params);
static bool MlDeclarations(MlCompiler* c) {
    while (MlTokenAt(c)->kind && !c->error->text[0]) {
        if (MlTake(c, "enum")) {
            if (!MlIs(c, "{")) {
                char name[64];
                if (!MlIdent(c, name)) return false;
                if (c->ne == 32 || !MlFreeName(c, name)) return MlBad(c, "Duplicate enum or enum capacity");
                strcpy_s(c->enums[c->ne++], 64, name);
            }
            if (!MlNeed(c, "{")) return false;
            int64_t next = 0;
            while (!MlIs(c, "}")) {
                char name[64];
                if (!MlIdent(c, name) || !MlFreeName(c, name) || c->nc == ML_CONSTANTS)
                    return MlBad(c, "Duplicate constant or capacity");
                if (MlTake(c, "=")) {
                    MlValue v = {0};
                    if (!MlLiteral(c, &v) || v.type != ML_INT) return MlBad(c, "Enum requires int constant");
                    next = v.n;
                }
                strcpy_s(c->constants[c->nc], 64, name);
                c->values[c->nc++] = next;
                if (MlTake(c, ",") && !MlIs(c, "}")) {
                    if (next == INT64_MAX) return MlBad(c, "Enum overflow");
                    ++next;
                } else
                    break;
            }
            if (!MlNeed(c, "}") || !MlNeed(c, ";")) return false;
            continue;
        }
        if (MlTake(c, "struct")) {
            char name[64];
            if (!MlIdent(c, name)) return false;
            if (c->ns == ML_STRUCTS || !MlFreeName(c, name))
                return MlBad(c, "struct name is taken (engine function, constant or duplicate) or 64 structs");
            int sid = c->ns;
            strcpy_s(c->structs[sid].name, 64, name);
            c->structs[sid].count = 0;
            if (!MlNeed(c, "{")) return false;
            while (!MlIs(c, "}") && MlTokenAt(c)->kind) {
                int ft = MlType(c), k = c->structs[sid].count;
                char field[64];
                if (ft <= ML_VOID || ft == ML_FUNCTION || ft >= ML_STRUCT || !MlIdent(c, field))
                    return MlBad(c, "struct field: int/bool/number/string/object name;");
                for (int j = 0; j < k; ++j)
                    if (!strcmp(c->structs[sid].fields[j], field)) return MlBad(c, "Duplicate field");
                if (k == 16) return MlBad(c, "At most 16 fields");
                strcpy_s(c->structs[sid].fields[k], 64, field);
                c->structs[sid].types[k] = ft;
                ++c->structs[sid].count;
                if (!MlNeed(c, ";")) return false;
            }
            if (!c->structs[sid].count) return MlBad(c, "Empty struct");
            ++c->ns;
            if (!MlNeed(c, "}") || !MlNeed(c, ";")) return false;
            continue;
        }
        if (MlTake(c, "room")) {
            // room OFFICE { ... }: ROOM_OFFICE odasi kurulunca calisan olay (C'deki ROOM(OFFICE)).
            char id[64], name[64];
            if (!MlIdent(c, id)) return false;
            if (snprintf(name, sizeof(name), "ROOM_%s", id) >= 64) return MlBad(c, "Room name too long");
            int k = MlConstantIndex(c, name);
            if (k < 0 || c->ctypes[k] != ML_OBJECT) return MlBad(c, "Unknown room - project.mag needs room.<name>");
            if (MlFind(c->p, name) >= 0) return MlBad(c, "Duplicate room code");
            if (!MlFunctionHead(c, name, ML_FUNCTION, false)) return false;
            continue;
        }
        int type = MlType(c);
        char name[64];
        if (type < 0 || !MlIdent(c, name)) return MlBad(c, "Expected declaration");
        if (!MlFreeName(c, name)) return MlBad(c, "Duplicate or reserved name");
        if (MlTake(c, "(")) {
            if (type >= ML_STRUCT) return MlBad(c, "Functions cannot return a struct");
            if (!MlFunctionHead(c, name, type, true)) return false;
        } else {
            int k = c->p->global_count;
            if (type == ML_VOID || type == ML_FUNCTION) return MlBad(c, "Invalid global type");
            int count = 0;
            if (MlTake(c, "[")) {
                MlValue n = {0};
                if (!MlLiteral(c, &n) || n.type != ML_INT || n.n < 1 || n.n > ML_GLOBALS)
                    return MlBad(c, "Array size: int constant 1..4096");
                count = (int)n.n;
                if (!MlNeed(c, "]")) return false;
            }
            if (count || type >= ML_STRUCT) {
                // Toplu global: her alan/eleman kendi adli yuvasini alir (kayit ve yeniden yukleme adla eslesir).
                int fields = type >= ML_STRUCT ? c->structs[type - ML_STRUCT].count : 1, items = count ? count : 1;
                if (c->na == ML_AGGREGATES || k + fields * items > ML_GLOBALS)
                    return MlBad(c, "Global capacity 4096 slots / 512 arrays and structs");
                for (int e = 0; e < items; ++e)
                    for (int f = 0; f < fields; ++f) {
                        int slot = k + e * fields + f, t = type >= ML_STRUCT ? c->structs[type - ML_STRUCT].types[f] : type;
                        int n;
                        if (type >= ML_STRUCT)
                            n = count ? snprintf(c->p->globals[slot], 64, "%s[%d].%s", name, e,
                                                 c->structs[type - ML_STRUCT].fields[f])
                                      : snprintf(c->p->globals[slot], 64, "%s.%s", name, c->structs[type - ML_STRUCT].fields[f]);
                        else
                            n = snprintf(c->p->globals[slot], 64, "%s[%d]", name, e);
                        if (n < 0 || n >= 64) return MlBad(c, "Generated slot name exceeds 63 bytes");
                        MlValue v = {0, t};
                        if (t == ML_STRING) v.n = MlString(c, "");
                        if (t == ML_OBJECT) v.n = -1;
                        c->p->global_types[slot] = t;
                        c->p->initial[slot] = v;
                    }
                strcpy_s(c->aggs[c->na].name, 64, name);
                c->aggs[c->na].base = k;
                c->aggs[c->na].type = type;
                c->aggs[c->na].count = count;
                ++c->na;
                c->p->global_count += fields * items;
                if (!MlNeed(c, ";")) return false;
                continue;
            }
            if (k == ML_GLOBALS) return MlBad(c, "Global capacity 4096 slots");
            MlValue v = {0, type};
            if (type == ML_STRING) v.n = MlString(c, "");
            if (type == ML_OBJECT) v.n = -1;
            if (MlTake(c, "=")) {
                if (!MlLiteral(c, &v) || !MlConvert(&v, type)) return MlBad(c, "Initializer type mismatch");
            }
            if (!MlNeed(c, ";")) return false;
            strcpy_s(c->p->globals[k], 64, name);
            c->p->global_types[k] = type;
            c->p->initial[k] = v;
            ++c->p->global_count;
        }
    }
    return !c->error->text[0];
}
static bool MlFunctionHead(MlCompiler* c, const char* name, int type, bool params) {
    {
        if (c->p->functions_count == ML_FUNCTIONS) return MlBad(c, "Function capacity exceeded");
        MlFunction* f = &c->p->functions[c->p->functions_count++];
        strcpy_s(f->sig.name, 64, name);
        f->sig.type = type == ML_FUNCTION ? ML_VOID : type;
        f->event = type == ML_FUNCTION;
        if (params && !MlIs(c, ")")) do {
                int k = f->sig.argc;
                if (k == ML_ARGS) return MlBad(c, "At most 12 arguments");
                int a = MlType(c);
                if (a <= ML_VOID || a == ML_FUNCTION || a >= ML_STRUCT || !MlIdent(c, f->names[k]))
                    return MlBad(c, "Invalid parameter");
                for (int j = 0; j < k; ++j)
                    if (!strcmp(f->names[k], f->names[j])) return MlBad(c, "Duplicate parameter");
                f->sig.args[k] = f->types[k] = a;
                ++f->sig.argc;
            } while (MlTake(c, ","));
        if (type == ML_FUNCTION && f->sig.argc) return MlBad(c, "Events take no arguments");
        if ((!strcmp(name, "Start") || !strcmp(name, "Game")) && (f->sig.type != ML_VOID || f->sig.argc))
            return MlBad(c, "Start/Game must be void and take no arguments");
        if (params && !MlNeed(c, ")")) return false;
        f->body = c->at;
        if (!MlNeed(c, "{")) return false;
        int depth = 1;
        while (depth && MlTokenAt(c)->kind) {
            if (MlTake(c, "{"))
                ++depth;
            else if (MlTake(c, "}"))
                --depth;
            else
                ++c->at;
        }
        if (depth) return MlBad(c, "Missing closing brace");
        f->end = c->at;
        f->locals = f->sig.argc;
    }
    return true;
}
static int MlEmit(MlCompiler* c, int op, int a, int b, int64_t n) {
    if (c->p->count == ML_CODE) {
        MlBad(c, "Bytecode capacity exceeded");
        return 0;
    }
    MlToken* t = &c->tokens[c->at > 0 ? c->at - 1 : 0];
    int pc = c->p->count++;
    c->p->code[pc] = (MlCode){op, a, b, t->line, t->col, n};
    return pc;
}
static int MlExpr(MlCompiler* c, int level);
// Toplu global erisimi: ad[i].alan. Dizi indisi yiginda ofsete doner (*dyn), degilse yuva statiktir.
static int MlAccessAt(MlCompiler* c, int base, int type, int count, int* slot, bool* dyn) {
    int offset = 0;
    *dyn = false;
    *slot = base;
    if (count) {
        if (!MlNeed(c, "[")) return ML_VOID;
        if (MlExpr(c, 1) != ML_INT) {
            MlBad(c, "Array index must be int");
            return ML_VOID;
        }
        if (!MlNeed(c, "]")) return ML_VOID;
        MlEmit(c, MI_ELEM, count, type >= ML_STRUCT ? c->structs[type - ML_STRUCT].count : 1, 0);
        *dyn = true;
    }
    if (type >= ML_STRUCT) {
        char field[64];
        int sid = type - ML_STRUCT, f = -1;
        if (!MlNeed(c, ".") || !MlIdent(c, field)) return ML_VOID;
        for (int i = 0; i < c->structs[sid].count; ++i)
            if (!strcmp(c->structs[sid].fields[i], field)) f = i;
        if (f < 0) {
            MlBad(c, "Unknown struct field");
            return ML_VOID;
        }
        offset = f;
        type = c->structs[sid].types[f];
    } else if (!count) {
        MlBad(c, "Struct variable needs .field");
        return ML_VOID;
    }
    *slot += offset;
    return type;
}
static int MlAccess(MlCompiler* c, int a, int* slot, bool* dyn) {
    return MlAccessAt(c, c->aggs[a].base, c->aggs[a].type, c->aggs[a].count, slot, dyn);
}
static int MlLocal(MlCompiler* c, const char* name) {
    for (int i = c->nl - 1; i >= 0; --i)
        if (!strcmp(c->fn->names[c->live[i]], name)) return c->live[i];
    return -1;
}
static bool MlCoerce(MlCompiler* c, int from, int to) {
    if (from == to) return true;
    if (from == ML_INT && to == ML_NUMBER) {
        MlEmit(c, MI_CAST, to, 0, 0);
        return true;
    }
    return MlBad(c, "Type mismatch");
}
static int MlPrimary(MlCompiler* c) {
    if (++c->depth > 64) {
        MlBad(c, "Expression nesting limit 64");
        --c->depth;
        return ML_VOID;
    }
    int type = ML_VOID;
    MlToken* t = MlTokenAt(c);
    if (MlTake(c, "(")) {
        type = MlExpr(c, 1);
        MlNeed(c, ")");
    } else if (MlIs(c, "-") && c->tokens[c->at + 1].kind == MT_NUM) {
        MlValue v = {0};
        if (MlLiteral(c, &v)) {
            MlEmit(c, MI_CONST, v.type, 0, v.n);
            type = v.type;
        }
    } else if (MlTake(c, "-") || MlTake(c, "!")) {
        bool minus = !strcmp(c->tokens[c->at - 1].text, "-");
        type = MlPrimary(c);
        if ((minus && type != ML_INT && type != ML_NUMBER) || (!minus && type != ML_BOOL)) MlBad(c, "Invalid unary operand");
        MlEmit(c, minus ? MI_NEG : MI_NOT, 0, 0, 0);
    } else if (t->kind == MT_NUM || t->kind == MT_TEXT || MlIs(c, "true") || MlIs(c, "false")) {
        MlValue v = {0};
        if (MlLiteral(c, &v)) {
            MlEmit(c, MI_CONST, v.type, 0, v.n);
            type = v.type;
        }
    } else if (t->kind == MT_ID) {
        char name[64];
        if (!MlIdent(c, name)) {
            --c->depth;
            return ML_VOID;
        }
        if (MlTake(c, "(")) {
            if (!strcmp(name, "int") || !strcmp(name, "number")) {
                int from = MlExpr(c, 1);
                type = !strcmp(name, "int") ? ML_INT : ML_NUMBER;
                if (from != ML_INT && from != ML_NUMBER) MlBad(c, "Numeric conversion expected");
                MlEmit(c, MI_CAST, type, 0, 0);
            } else {
                int f = MlFind(c->p, name), h = MlHostIndex(c, name);
                const MlSignature* sig = f >= 0 ? &c->p->functions[f].sig : h >= 0 ? &c->host->signatures[h] : NULL;
                if (!sig) {
                    MlUnknown(c, "Unknown function or unsupported engine binding", name, true);
                    --c->depth;
                    return ML_VOID;
                }
                int argc = 0;
                if (!MlIs(c, ")")) do {
                        int arg = MlExpr(c, 1);
                        if (argc >= sig->argc || !MlCoerce(c, arg, sig->args[argc])) {
                            MlBad(c, "Argument mismatch");
                            break;
                        }
                        ++argc;
                    } while (MlTake(c, ","));
                if (argc != sig->argc) MlBad(c, "Argument count mismatch");
                type = sig->type;
                MlEmit(c, f >= 0 ? MI_CALL : MI_HOST, f >= 0 ? f : h, argc, 0);
            }
            MlNeed(c, ")");
        } else {
            int l = MlLocal(c, name), g = MlGlobal(c, name), k = MlConstantIndex(c, name), f = MlFind(c->p, name),
                ag = MlAggregate(c, name);
            if (ag >= 0) {
                int slot;
                bool dyn;
                type = MlAccess(c, ag, &slot, &dyn);
                if (!c->error->text[0]) MlEmit(c, dyn ? MI_GLOBALX : MI_GLOBAL, slot, 0, 0);
            } else if (l >= 0 && c->lagg[l]) {
                int slot;
                bool dyn;
                type = MlAccessAt(c, l, c->lagg_type[l], c->lagg_count[l], &slot, &dyn);
                if (!c->error->text[0]) MlEmit(c, dyn ? MI_LOCALX : MI_LOCAL, slot, 0, 0);
            } else if (l >= 0) {
                type = c->fn->types[l];
                MlEmit(c, MI_LOCAL, l, 0, 0);
            } else if (g >= 0) {
                type = c->p->global_types[g];
                MlEmit(c, MI_GLOBAL, g, 0, 0);
            } else if (k >= 0) {
                type = c->ctypes[k] ? c->ctypes[k] : ML_INT;
                MlEmit(c, MI_CONST, type, 0, c->values[k]);
            } else if (f >= 0 && c->p->functions[f].sig.argc == 0 && c->p->functions[f].sig.type == ML_VOID) {
                type = ML_FUNCTION;
                MlEmit(c, MI_CONST, type, 0, f);
            } else
                MlUnknown(c, "Unknown variable or event", name, false);
        }
    } else
        MlBad(c, "Expected expression");
    --c->depth;
    return type;
}
static int MlPrecedence(int k) {
    switch (k) {
    case MT_OR: return 1;
    case MT_AND: return 2;
    case MT_EQ:
    case MT_NE: return 3;
    case '<':
    case '>':
    case MT_LE:
    case MT_GE: return 4;
    case '+':
    case '-': return 5;
    case '*':
    case '/':
    case '%': return 6;
    default: return 0;
    }
}
static int MlExpr(MlCompiler* c, int level) {
    int left = MlPrimary(c);
    while (!c->error->text[0]) {
        int k = MlTokenAt(c)->kind, prec = MlPrecedence(k);
        if (prec < level) break;
        ++c->at;
        if (k == MT_AND || k == MT_OR) {
            if (left != ML_BOOL) MlBad(c, "Logical operator requires bool");
            MlEmit(c, MI_DUP, 0, 0, 0);
            if (k == MT_OR) MlEmit(c, MI_NOT, 0, 0, 0);
            int jump = MlEmit(c, MI_JZ, 0, 0, 0);
            MlEmit(c, MI_POP, 0, 0, 0);
            int right = MlExpr(c, prec + 1);
            if (right != ML_BOOL) MlBad(c, "Logical operator requires bool");
            c->p->code[jump].a = c->p->count;
            left = ML_BOOL;
            continue;
        }
        int right = MlExpr(c, prec + 1), op = 0;
        bool numeric = (left == ML_INT || left == ML_NUMBER) && (right == ML_INT || right == ML_NUMBER);
        switch (k) {
        case '+': op = MI_ADD; break;
        case '-': op = MI_SUB; break;
        case '*': op = MI_MUL; break;
        case '/': op = MI_DIV; break;
        case '%': op = MI_MOD; break;
        case MT_EQ: op = MI_EQ; break;
        case MT_NE: op = MI_NE; break;
        case '<': op = MI_LT; break;
        case '>': op = MI_GT; break;
        case MT_LE: op = MI_LE; break;
        case MT_GE: op = MI_GE; break;
        }
        bool equality = op == MI_EQ || op == MI_NE;
        if (!numeric && !(equality && left == right && left != ML_VOID && left != ML_FUNCTION)) MlBad(c, "Incompatible operands");
        if (op == MI_MOD && (left != ML_INT || right != ML_INT)) MlBad(c, "Remainder requires int");
        MlEmit(c, op, 0, 0, 0);
        left = op >= MI_EQ ? ML_BOOL : left == ML_NUMBER || right == ML_NUMBER ? ML_NUMBER : ML_INT;
    }
    return left;
}
static bool MlStatement(MlCompiler* c);
static bool MlBlock(MlCompiler* c) {
    if (!MlNeed(c, "{")) return false;
    int live = c->nl;
    ++c->scope;
    bool returns = false;
    while (!MlIs(c, "}") && MlTokenAt(c)->kind && !c->error->text[0]) {
        bool r = MlStatement(c);
        returns = returns || r;
    }
    MlNeed(c, "}");
    c->nl = live;
    --c->scope;
    return returns;
}
static void MlSimple(MlCompiler* c, const char* terminator) {
    if (MlTake(c, terminator)) return;
    // C aliskanligi: '++i' ve '--dizi[k]' deyim olarak 'i++' ile ayni; isaret hedefin arkasina alinir.
    if ((MlTokenAt(c)->kind == MT_INC || MlTokenAt(c)->kind == MT_DEC) && c->tokens[c->at + 1].kind == MT_ID) {
        int end = c->at + 1, depth = 0;
        for (; end < c->nt - 1; ++end) {
            const char* s = c->tokens[end].text;
            bool sign = c->tokens[end].kind < MT_ID;
            if (sign && !depth && (*s == ';' || *s == ')')) break;
            depth += sign && (*s == '(' || *s == '[') ? 1 : sign && (*s == ')' || *s == ']') ? -1 : 0;
        }
        MlToken op = c->tokens[c->at];
        memmove(&c->tokens[c->at], &c->tokens[c->at + 1], (size_t)(end - c->at - 1) * sizeof(MlToken));
        c->tokens[end - 1] = op;
    }
    int saved = c->at, type = MlType(c);
    if (type >= 0) {
        char name[64];
        if (type == ML_VOID || type == ML_FUNCTION || !MlIdent(c, name))
            MlBad(c, "Invalid local");
        else {
            for (int i = 0; i < c->nl; ++i)
                if (c->scopes[i] == c->scope && !strcmp(c->fn->names[c->live[i]], name)) MlBad(c, "Duplicate local");
            if (!MlFreeName(c, name)) MlBad(c, "Local shadows global, function or constant");
            int count = 0;
            if (MlTake(c, "[")) {
                MlValue n = {0};
                if (!MlLiteral(c, &n) || n.type != ML_INT || n.n < 1 || n.n > ML_LOCALS)
                    MlBad(c, "Local array size: int constant 1..64");
                else
                    count = (int)n.n;
                MlNeed(c, "]");
            }
            if ((count || type >= ML_STRUCT) && !c->error->text[0]) {
                // Yerel dizi/struct: ardisik yerel yuvalar; varsayilan degerlerle baslar, ilk deger verilemez.
                int fields = type >= ML_STRUCT ? c->structs[type - ML_STRUCT].count : 1, total = fields * (count ? count : 1),
                    base = c->fn->locals;
                if (base + total > ML_LOCALS)
                    MlBad(c, "Local capacity 64 slots (arrays and structs count every element)");
                else {
                    for (int k = 0; k < total; ++k) {
                        int slot = base + k, t = type >= ML_STRUCT ? c->structs[type - ML_STRUCT].types[k % fields] : type;
                        c->fn->types[slot] = t;
                        if (k)
                            snprintf(c->fn->names[slot], 64, "%.40s#%d", name, k);
                        else
                            strcpy_s(c->fn->names[slot], 64, name);
                        MlEmit(c, MI_CONST, t, 0, t == ML_STRING ? MlString(c, "") : t == ML_OBJECT ? -1 : 0);
                        MlEmit(c, MI_SETLOCAL, slot, 0, 0);
                    }
                    c->fn->locals += total;
                    c->lagg[base] = true;
                    c->lagg_type[base] = type;
                    c->lagg_count[base] = count;
                    c->live[c->nl] = base;
                    c->scopes[c->nl++] = c->scope;
                    if (MlIs(c, "=")) MlBad(c, "Local arrays and structs cannot be initialized; assign elements");
                }
                MlNeed(c, terminator);
                return;
            }
            int slot = c->fn->locals;
            if (slot == ML_LOCALS)
                MlBad(c, "Local capacity exceeded");
            else {
                ++c->fn->locals;
                c->fn->types[slot] = type;
                strcpy_s(c->fn->names[slot], 64, name);
                if (MlTake(c, "=")) {
                    int from = MlExpr(c, 1);
                    MlCoerce(c, from, type);
                } else
                    MlEmit(c, MI_CONST, type, 0, type == ML_STRING ? MlString(c, "") : type == ML_OBJECT ? -1 : 0);
                MlEmit(c, MI_SETLOCAL, slot, 0, 0);
                c->live[c->nl] = slot;
                c->scopes[c->nl++] = c->scope;
                MlNeed(c, terminator);
            }
        }
    } else {
        c->at = saved;
        int local = MlTokenAt(c)->kind == MT_ID ? MlLocal(c, MlTokenAt(c)->text) : -1;
        bool lagg = local >= 0 && c->lagg[local];
        if (MlTokenAt(c)->kind == MT_ID && (lagg || MlAggregate(c, MlTokenAt(c)->text) >= 0)) {
            char name[64];
            MlIdent(c, name);
            int slot;
            bool dyn;
            int target = lagg ? MlAccessAt(c, local, c->lagg_type[local], c->lagg_count[local], &slot, &dyn)
                              : MlAccess(c, MlAggregate(c, name), &slot, &dyn),
                op = MlTokenAt(c)->kind;
            int get = lagg ? (dyn ? MI_LOCALX : MI_LOCAL) : (dyn ? MI_GLOBALX : MI_GLOBAL),
                set = lagg ? (dyn ? MI_SETLOCALX : MI_SETLOCAL) : (dyn ? MI_SETGLOBALX : MI_SETGLOBAL);
            if (op == '=' || op == MT_INC || op == MT_DEC || op == MT_ADDSET || op == MT_SUBSET) {
                ++c->at;
                if (op != '=') {
                    if (target != ML_INT && target != ML_NUMBER) MlBad(c, "Increment requires numeric variable");
                    if (dyn) {
                        MlEmit(c, MI_DUP, 0, 0, 0);
                        MlEmit(c, get, slot, 0, 0);
                    } else
                        MlEmit(c, get, slot, 0, 0);
                    if (op == MT_INC || op == MT_DEC)
                        MlEmit(c, MI_CONST, target, 0, target == ML_NUMBER ? ML_SCALE : 1);
                    else {
                        int rhs = MlExpr(c, 1);
                        MlCoerce(c, rhs, target);
                    }
                    MlEmit(c, op == MT_INC || op == MT_ADDSET ? MI_ADD : MI_SUB, 0, 0, 0);
                } else {
                    int from = MlExpr(c, 1);
                    MlCoerce(c, from, target);
                }
                MlEmit(c, set, slot, 0, 0);
            } else {
                c->at = saved;
                int result = MlExpr(c, 1);
                if (result != ML_VOID) MlEmit(c, MI_POP, 0, 0, 0);
            }
            MlNeed(c, terminator);
            return;
        }
        int next = c->tokens[c->at + 1].kind;
        if (MlTokenAt(c)->kind == MT_ID &&
            (next == '=' || next == MT_INC || next == MT_DEC || next == MT_ADDSET || next == MT_SUBSET)) {
            char name[64];
            MlIdent(c, name);
            ++c->at;
            int l = MlLocal(c, name), g = MlGlobal(c, name);
            int target = l >= 0 ? c->fn->types[l] : g >= 0 ? c->p->global_types[g] : ML_VOID;
            int from = target;
            if (next != '=') {
                if (target != ML_INT && target != ML_NUMBER) MlBad(c, "Increment requires numeric variable");
                MlEmit(c, l >= 0 ? MI_LOCAL : MI_GLOBAL, l >= 0 ? l : g >= 0 ? g : 0, 0, 0);
                if (next == MT_INC || next == MT_DEC)
                    MlEmit(c, MI_CONST, target, 0, target == ML_NUMBER ? ML_SCALE : 1);
                else {
                    int rhs = MlExpr(c, 1);
                    MlCoerce(c, rhs, target);
                }
                MlEmit(c, next == MT_INC || next == MT_ADDSET ? MI_ADD : MI_SUB, 0, 0, 0);
            } else
                from = MlExpr(c, 1);
            if (l < 0 && g < 0)
                MlBad(c, "Unknown assignment target");
            else {
                MlCoerce(c, from, l >= 0 ? c->fn->types[l] : c->p->global_types[g]);
                MlEmit(c, l >= 0 ? MI_SETLOCAL : MI_SETGLOBAL, l >= 0 ? l : g, 0, 0);
            }
        } else {
            int result = MlExpr(c, 1);
            if (result != ML_VOID) MlEmit(c, MI_POP, 0, 0, 0);
        }
        MlNeed(c, terminator);
    }
}
static bool MlScoped(MlCompiler* c) {
    int live = c->nl;
    ++c->scope;
    bool result = MlStatement(c);
    c->nl = live;
    --c->scope;
    return result;
}
static bool MlStatement(MlCompiler* c) {
    if (++c->depth > 64) {
        MlBad(c, "Statement nesting limit 64");
        --c->depth;
        return false;
    }
    bool returns = false;
    if (MlIs(c, "{"))
        returns = MlBlock(c);
    else if (MlTake(c, "if")) {
        MlNeed(c, "(");
        if (MlExpr(c, 1) != ML_BOOL) MlBad(c, "if requires bool");
        MlNeed(c, ")");
        int no = MlEmit(c, MI_JZ, 0, 0, 0);
        bool yesret = MlScoped(c);
        int end = MlEmit(c, MI_JUMP, 0, 0, 0);
        c->p->code[no].a = c->p->count;
        if (MlTake(c, "else")) {
            bool noret = MlScoped(c);
            returns = yesret && noret;
        }
        c->p->code[end].a = c->p->count;
    } else if (MlTake(c, "for")) {
        if (c->loops == 32) {
            MlBad(c, "Loop nesting limit");
            --c->depth;
            return false;
        }
        int live = c->nl;
        ++c->scope;
        MlNeed(c, "(");
        MlSimple(c, ";");
        int condition = c->p->count;
        if (!MlIs(c, ";")) {
            if (MlExpr(c, 1) != ML_BOOL) MlBad(c, "for requires bool");
        } else
            MlEmit(c, MI_CONST, ML_BOOL, 0, 1);
        MlNeed(c, ";");
        int end = MlEmit(c, MI_JZ, 0, 0, 0), body_jump = MlEmit(c, MI_JUMP, 0, 0, 0);
        int update = c->p->count, update_token = c->at;
        int update_type = MlType(c);
        c->at = update_token;
        if (update_type >= 0) MlBad(c, "Declaration is not allowed in for update");
        MlSimple(c, ")");
        MlEmit(c, MI_JUMP, condition, 0, 0);
        c->p->code[body_jump].a = c->p->count;
        int loop = c->loops++;
        c->loop_start[loop] = update;
        c->nb[loop] = 0;
        MlScoped(c);
        MlEmit(c, MI_JUMP, update, 0, 0);
        c->p->code[end].a = c->p->count;
        for (int i = 0; i < c->nb[loop]; ++i) c->p->code[c->breaks[loop][i]].a = c->p->count;
        --c->loops;
        c->nl = live;
        --c->scope;
    } else if (MlTake(c, "while")) {
        if (c->loops == 32) {
            MlBad(c, "Loop nesting limit");
            --c->depth;
            return false;
        }
        int loop = c->loops++, start = c->p->count;
        c->loop_start[loop] = start;
        c->nb[loop] = 0;
        MlNeed(c, "(");
        if (MlExpr(c, 1) != ML_BOOL) MlBad(c, "while requires bool");
        MlNeed(c, ")");
        int end = MlEmit(c, MI_JZ, 0, 0, 0);
        MlScoped(c);
        MlEmit(c, MI_JUMP, start, 0, 0);
        c->p->code[end].a = c->p->count;
        for (int i = 0; i < c->nb[loop]; ++i) c->p->code[c->breaks[loop][i]].a = c->p->count;
        --c->loops;
    } else if (MlTake(c, "wait")) {
        // wait 2000;  wait until kosul;  -> olay burada durur, sonraki adimlarda kaldigi yerden surer.
        if (!c->fn->event) MlBad(c, "wait is only allowed in event and room functions");
        if (MlTake(c, "until")) {
            int start = c->p->count;
            if (MlExpr(c, 1) != ML_BOOL) MlBad(c, "wait until requires bool");
            int no = MlEmit(c, MI_JZ, 0, 0, 0), done = MlEmit(c, MI_JUMP, 0, 0, 0);
            c->p->code[no].a = c->p->count;
            MlEmit(c, MI_CONST, ML_INT, 0, 0);
            MlEmit(c, MI_WAIT, 0, 0, 0);
            MlEmit(c, MI_JUMP, start, 0, 0);
            c->p->code[done].a = c->p->count;
        } else if (MlExpr(c, 1) != ML_INT)
            MlBad(c, "wait takes milliseconds (int)");
        else
            MlEmit(c, MI_WAIT, 0, 0, 0);
        MlNeed(c, ";");
    } else if (MlTake(c, "foreach")) {
        // foreach (i in dizi) { dizi[i]... }: i, 0..boyut-1 arasinda bir int yerel.
        if (c->loops == 32) {
            MlBad(c, "Loop nesting limit");
            --c->depth;
            return false;
        }
        char var[64], arr[64];
        int live = c->nl;
        ++c->scope;
        if (MlNeed(c, "(") && MlIdent(c, var) && MlNeed(c, "in") && MlIdent(c, arr) && MlNeed(c, ")")) {
            int a = MlAggregate(c, arr), slot = c->fn->locals, la = MlLocal(c, arr),
                count = a >= 0                   ? c->aggs[a].count
                        : la >= 0 && c->lagg[la] ? c->lagg_count[la]
                                                 : 0;
            static const char* collections[6] = {"objects", "enemies", "doors", "areas", "inventory", "hits"};
            int kind = -1;
            if (a < 0 && la < 0)
                for (int k = 0; k < 6; ++k)
                    if (!strcmp(arr, collections[k])) kind = k;
            if (kind >= 0) {
                // foreach (o in enemies): motor koleksiyonu; sayi her turda yeniden okunur, o = CollectionAt(tur, i).
                int hc = MlHostIndex(c, "Collection"), ha = MlHostIndex(c, "CollectionAt");
                if (hc < 0 || ha < 0)
                    MlBad(c, "foreach over engine collections needs the engine host");
                else if (!MlFreeName(c, var) || MlLocal(c, var) >= 0)
                    MlBad(c, "foreach variable name is taken");
                else if (slot + 2 > ML_LOCALS)
                    MlBad(c, "Local capacity exceeded");
                else {
                    int index = slot, item = slot + 1, type = kind == 4 ? ML_INT : ML_OBJECT;
                    c->fn->locals += 2;
                    c->fn->types[index] = ML_INT;
                    snprintf(c->fn->names[index], 64, "%.40s#i", var);
                    c->fn->types[item] = type;
                    strcpy_s(c->fn->names[item], 64, var);
                    c->live[c->nl] = item;
                    c->scopes[c->nl++] = c->scope;
                    MlEmit(c, MI_CONST, ML_INT, 0, 0);
                    MlEmit(c, MI_SETLOCAL, index, 0, 0);
                    int condition = c->p->count;
                    MlEmit(c, MI_LOCAL, index, 0, 0);
                    MlEmit(c, MI_CONST, ML_INT, 0, kind);
                    MlEmit(c, MI_HOST, hc, 1, 0);
                    MlEmit(c, MI_LT, 0, 0, 0);
                    int end = MlEmit(c, MI_JZ, 0, 0, 0), body = MlEmit(c, MI_JUMP, 0, 0, 0), update = c->p->count;
                    MlEmit(c, MI_LOCAL, index, 0, 0);
                    MlEmit(c, MI_CONST, ML_INT, 0, 1);
                    MlEmit(c, MI_ADD, 0, 0, 0);
                    MlEmit(c, MI_SETLOCAL, index, 0, 0);
                    MlEmit(c, MI_JUMP, condition, 0, 0);
                    c->p->code[body].a = c->p->count;
                    MlEmit(c, MI_CONST, ML_INT, 0, kind);
                    MlEmit(c, MI_LOCAL, index, 0, 0);
                    MlEmit(c, MI_HOST, ha, 2, 0);
                    if (type == ML_OBJECT) MlEmit(c, MI_CAST, ML_OBJECT, 0, 0);
                    MlEmit(c, MI_SETLOCAL, item, 0, 0);
                    int loop = c->loops++;
                    c->loop_start[loop] = update;
                    c->nb[loop] = 0;
                    MlScoped(c);
                    MlEmit(c, MI_JUMP, update, 0, 0);
                    c->p->code[end].a = c->p->count;
                    for (int i = 0; i < c->nb[loop]; ++i) c->p->code[c->breaks[loop][i]].a = c->p->count;
                    --c->loops;
                }
            } else if (!count)
                MlBad(
                    c,
                    "foreach needs an array (global or local) or an engine collection: objects, enemies, doors, areas, inventory");
            else if (!MlFreeName(c, var) || MlLocal(c, var) >= 0)
                MlBad(c, "foreach variable name is taken");
            else if (slot == ML_LOCALS)
                MlBad(c, "Local capacity exceeded");
            else {
                ++c->fn->locals;
                c->fn->types[slot] = ML_INT;
                strcpy_s(c->fn->names[slot], 64, var);
                c->live[c->nl] = slot;
                c->scopes[c->nl++] = c->scope;
                MlEmit(c, MI_CONST, ML_INT, 0, 0);
                MlEmit(c, MI_SETLOCAL, slot, 0, 0);
                int condition = c->p->count;
                MlEmit(c, MI_LOCAL, slot, 0, 0);
                MlEmit(c, MI_CONST, ML_INT, 0, count);
                MlEmit(c, MI_LT, 0, 0, 0);
                int end = MlEmit(c, MI_JZ, 0, 0, 0), body = MlEmit(c, MI_JUMP, 0, 0, 0), update = c->p->count;
                MlEmit(c, MI_LOCAL, slot, 0, 0);
                MlEmit(c, MI_CONST, ML_INT, 0, 1);
                MlEmit(c, MI_ADD, 0, 0, 0);
                MlEmit(c, MI_SETLOCAL, slot, 0, 0);
                MlEmit(c, MI_JUMP, condition, 0, 0);
                c->p->code[body].a = c->p->count;
                int loop = c->loops++;
                c->loop_start[loop] = update;
                c->nb[loop] = 0;
                MlScoped(c);
                MlEmit(c, MI_JUMP, update, 0, 0);
                c->p->code[end].a = c->p->count;
                for (int i = 0; i < c->nb[loop]; ++i) c->p->code[c->breaks[loop][i]].a = c->p->count;
                --c->loops;
            }
        }
        c->nl = live;
        --c->scope;
    } else if (MlTake(c, "break")) {
        if (!c->loops || c->nb[c->loops - 1] == 128)
            MlBad(c, "break outside loop or capacity");
        else {
            int loop = c->loops - 1;
            c->breaks[loop][c->nb[loop]++] = MlEmit(c, MI_JUMP, 0, 0, 0);
        }
        MlNeed(c, ";");
    } else if (MlTake(c, "continue")) {
        if (!c->loops)
            MlBad(c, "continue outside loop");
        else
            MlEmit(c, MI_JUMP, c->loop_start[c->loops - 1], 0, 0);
        MlNeed(c, ";");
    } else if (MlTake(c, "return")) {
        int type = MlIs(c, ";") ? ML_VOID : MlExpr(c, 1);
        MlCoerce(c, type, c->fn->sig.type);
        MlNeed(c, ";");
        MlEmit(c, MI_RETURN, type != ML_VOID, 0, 0);
        returns = true;
    } else {
        MlSimple(c, ";");
    }
    --c->depth;
    return returns;
}
// include (27.3b). Satirin ilk sozcugu include ise ("include \"dosya.magc\";") o dosyanin metni yerine konur. Her dosya bir
// kez eklenir (ikinci include bos satirdir), en cok 8 ic ice ve ML_FILES dosya. Cikti tek metindir; dosya degisimlerini
// "#file \"ad\" SATIR" isaretleri bildirir, sozcuk ayirici satir numaralarini dosya sirasiyla kodlar.
typedef struct {
    const MlHost* host;
    char* out;
    size_t capacity, used;
    char names[ML_FILES][128];
    int count;
    MlError* error;
} MlExpander;
static bool MlExpandPut(MlExpander* x, const char* text, size_t n) {
    if (x->used + n + 1 > x->capacity) return MlFail(x->error, 0, 0, "Source with includes exceeds 1 MiB");
    memcpy(x->out + x->used, text, n);
    x->used += n;
    x->out[x->used] = 0;
    return true;
}
static bool MlExpandFail(MlExpander* x, const char* file, int line, const char* what, const char* name) {
    if (!x->error->text[0]) {
        snprintf(x->error->text, sizeof(x->error->text), "%s '%s'", what, name);
        x->error->line = line;
        x->error->column = 1;
        strcpy_s(x->error->file, sizeof(x->error->file), file);
    }
    return false;
}
static bool MlExpandFile(MlExpander* x, const char* s, const char* file, int depth) {
    int line = 1;
    bool comment = false;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF && depth) s += 3;
    while (*s) {
        const char* end = s;
        while (*end && *end != '\n') ++end;
        const char* p = s;
        while (p < end && (*p == ' ' || *p == '\t')) ++p;
        bool include = !comment && end - p > 8 && !strncmp(p, "include", 7) && (p[7] == ' ' || p[7] == '\t' || p[7] == '"');
        char name[128] = {0};
        if (include) {
            const char* q = p + 7;
            while (q < end && (*q == ' ' || *q == '\t')) ++q;
            int n = 0;
            include = q < end && *q == '"';
            if (include) {
                ++q;
                while (q < end && *q != '"' && n < 127) name[n++] = *q++;
                name[n] = 0;
                include = q < end && *q == '"' && n > 0;
                if (include) {
                    ++q;
                    while (q < end && (*q == ' ' || *q == '\t' || *q == '\r' || *q == ';')) ++q;
                    include = q == end || (q + 1 < end && q[0] == '/' && q[1] == '/');
                }
            }
        }
        if (include) {
            int known = 0;
            while (known < x->count && strcmp(x->names[known], name)) ++known;
            if (known == x->count) {
                if (!x->host || !x->host->read) return MlExpandFail(x, file, line, "include is not available here:", name);
                if (depth == 8) return MlExpandFail(x, file, line, "include nesting deeper than 8:", name);
                if (x->count == ML_FILES - 1) return MlExpandFail(x, file, line, "More than 31 included files:", name);
                strcpy_s(x->names[x->count++], 128, name);
                char* text = malloc(ML_SOURCE_BYTES);
                if (!text) return MlFail(x->error, 0, 0, "Compiler allocation failed");
                bool ok = x->host->read(x->host->context, name, text, ML_SOURCE_BYTES);
                if (!ok) MlExpandFail(x, file, line, "Cannot read include", name);
                char mark[200];
                if (ok) {
                    int m = snprintf(mark, sizeof(mark), "#file \"%s\" 1\n", name);
                    ok = MlExpandPut(x, mark, (size_t)m) && MlExpandFile(x, text, name, depth + 1);
                }
                free(text);
                if (!ok) return false;
                if (x->used && x->out[x->used - 1] != '\n' && !MlExpandPut(x, "\n", 1)) return false;
                int m = snprintf(mark, sizeof(mark), "#file \"%s\" %d\n", file, line + 1);
                if (!MlExpandPut(x, mark, (size_t)m)) return false;
            } else if (!MlExpandPut(x, "\n", 1))
                return false;
        } else {
            for (const char* q = s; q + 1 < end; ++q) {
                if (!comment && q[0] == '/' && q[1] == '/') break;
                if (!comment && q[0] == '/' && q[1] == '*')
                    comment = true, ++q;
                else if (comment && q[0] == '*' && q[1] == '/')
                    comment = false, ++q;
            }
            if (!MlExpandPut(x, s, (size_t)(end - s)) || (*end && !MlExpandPut(x, "\n", 1))) return false;
        }
        s = *end ? end + 1 : end;
        ++line;
    }
    return true;
}
bool MlExpand(const char* source, const MlHost* host, char* out, size_t capacity, MlError* error) {
    MlExpander* x = calloc(1, sizeof(*x));
    if (!x || capacity < 2) {
        free(x);
        return MlFail(error, 0, 0, "Compiler allocation failed");
    }
    x->host = host;
    x->out = out;
    x->capacity = capacity;
    x->error = error;
    out[0] = 0;
    bool ok = MlExpandFile(x, source, "", 0);
    free(x);
    return ok;
}
static uint64_t MlTextHash(const char* text) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (const unsigned char* s = (const unsigned char*)text; *s; ++s) {
        h ^= *s;
        h *= UINT64_C(1099511628211);
    }
    return h;
}
uint64_t MlFingerprint(const char* source, const MlHost* host) {
    if (!strstr(source, "include")) return MlTextHash(source);
    char* expanded = malloc(ML_SOURCE_BYTES);
    MlError error = {0};
    uint64_t h = expanded && MlExpand(source, host, expanded, ML_SOURCE_BYTES, &error) ? MlTextHash(expanded) : 0;
    free(expanded);
    return h;
}
// Kodlanmis satiri (dosya * ML_LINE_FILE + satir) hata kaydinda dosya adi + satira cevirir.
static void MlErrorWhere(const MlProgram* p, MlError* error) {
    if (error->line < ML_LINE_FILE) return;
    int file = error->line / ML_LINE_FILE;
    if (file < p->files_count) strcpy_s(error->file, sizeof(error->file), p->files[file]);
    error->line %= ML_LINE_FILE;
}
bool MlCompile(MlProgram* p, const char* source, const MlHost* host, MlError* error) {
    memset(error, 0, sizeof(*error));
    memset(p, 0, sizeof(*p));
    p->files_count = 1; // [0] ana dosya
    MlCompiler* c = calloc(1, sizeof(*c));
    if (!c) return MlFail(error, 0, 0, "Compiler allocation failed");
    c->p = p;
    c->host = host;
    c->error = error;
    bool ok = true;
    for (int i = 0; i < host->constants_count; ++i) {
        if (c->nc == ML_CONSTANTS) {
            ok = MlFail(error, 1, 1, "Host constant capacity");
            break;
        }
        strcpy_s(c->constants[c->nc], 64, host->constants[i].name);
        c->ctypes[c->nc] = host->constants[i].type;
        c->values[c->nc++] = host->constants[i].value;
    }
    char* expanded = NULL; // include varsa acilmis metin
    if (ok && strstr(source, "include")) {
        expanded = malloc(ML_SOURCE_BYTES);
        ok = expanded ? MlExpand(source, host, expanded, ML_SOURCE_BYTES, error)
                      : MlFail(error, 0, 0, "Compiler allocation failed");
    }
    const char* text = expanded && ok ? expanded : source;
    if (ok) ok = MlLex(c, text) && MlDeclarations(c);
    for (int i = 0; ok && i < p->functions_count; ++i) {
        MlFunction* f = &p->functions[i];
        c->fn = f;
        c->at = f->body;
        c->nl = f->sig.argc;
        c->scope = 0;
        memset(c->lagg, 0, sizeof(c->lagg));
        for (int k = 0; k < c->nl; ++k) {
            c->live[k] = k;
            c->scopes[k] = 1;
        }
        for (int k = 0; k < f->sig.argc; ++k)
            if (!MlFreeName(c, f->names[k])) MlBad(c, "Parameter shadows a global or reserved name");
        f->entry = p->count;
        bool returns = MlBlock(c);
        if (!returns && f->sig.type != ML_VOID) MlBad(c, "Not every path returns a value");
        if (f->sig.type == ML_VOID) MlEmit(c, MI_RETURN, 0, 0, 0);
        ok = !error->text[0];
    }
    if (ok) p->fingerprint = MlTextHash(text);
    if (!ok) MlErrorWhere(p, error);
    free(expanded);
    free(c);
    return ok;
}
void MlReset(const MlProgram* p, MlState* s) {
    memset(s, 0, sizeof(*s));
    s->fingerprint = p->fingerprint;
    memcpy(s->globals, p->initial, sizeof(s->globals));
    for (int i = 0; i < ML_JOBS; ++i) s->jobs[i].function = -1;
    for (int i = 0; i < ML_FIBERS; ++i) s->fibers[i].function = -1;
    s->active = 1;
}

static bool MlAdd(int64_t a, int64_t b, int64_t* out) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) return false;
    *out = a + b;
    return true;
}
static bool MlMul(int64_t a, int64_t b, int64_t* out) {
    if ((a > 0 && ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a))) ||
        (a < 0 && ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b))))
        return false;
    *out = a * b;
    return true;
}
static bool MlBinary(const MlProgram* p, int op, MlValue a, MlValue b, MlValue* result) {
    if (a.type == ML_NUMBER || b.type == ML_NUMBER) {
        if (!MlConvert(&a, ML_NUMBER) || !MlConvert(&b, ML_NUMBER)) return false;
    }
    int64_t x = a.n, y = b.n, v = 0;
    if (a.type == ML_STRING) {
        x = strcmp(p->strings[x], p->strings[y]);
        y = 0;
    }
    switch (op) {
    case MI_ADD:
        if (!MlAdd(x, y, &v)) return false;
        break;
    case MI_SUB:
        if ((y > 0 && x < INT64_MIN + y) || (y < 0 && x > INT64_MAX + y)) return false;
        v = x - y;
        break;
    case MI_MUL:
        if (!MlMul(x, y, &v)) return false;
        if (a.type == ML_NUMBER) v /= ML_SCALE;
        break;
    case MI_DIV:
        if (!y) return false;
        if (a.type == ML_NUMBER && !MlMul(x, ML_SCALE, &x)) return false;
        if (x == INT64_MIN && y == -1) return false;
        v = x / y;
        break;
    case MI_MOD:
        if (!y || (x == INT64_MIN && y == -1)) return false;
        v = x % y;
        break;
    case MI_EQ: v = x == y; break;
    case MI_NE: v = x != y; break;
    case MI_LT: v = x < y; break;
    case MI_LE: v = x <= y; break;
    case MI_GT: v = x > y; break;
    case MI_GE: v = x >= y; break;
    default: return false;
    }
    *result = (MlValue){v, op >= MI_EQ ? ML_BOOL : a.type};
    return true;
}
typedef struct {
    int fn, pc, sp;
    MlValue locals[ML_LOCALS], stack[ML_STACK];
} MlFrame;
static bool MlExec(const MlProgram* p, MlState* state, int function, int start, const MlValue* locals, int fiber,
                   const MlHost* host, int* budget, MlValue* result, MlError* error) {
    /* One engine thread; reuse bounded workspace instead of allocating each frame. */
    static MlFrame frames[ML_DEPTH];
    static bool running;
    if (running) return MlFail(error, 0, 0, "Reentrant VM call");
    running = true;
    memset(&frames[0], 0, sizeof(frames[0]));
    int depth = 1;
    frames[0].fn = function;
    frames[0].pc = start;
    bool ok = true, suspended = false;
    MlCode ins = {0};
    if (locals) memcpy(frames[0].locals, locals, sizeof(frames[0].locals));
    int last_line = 0;
    while (depth && ok) {
        MlFrame* f = &frames[depth - 1];
        if (*budget <= 0) {
            ok = MlFail(error, 0, 0, "Instruction budget exceeded");
            break;
        }
        --*budget;
        if (f->pc < 0 || f->pc >= p->count) {
            ok = MlFail(error, 0, 0, "Invalid bytecode address");
            break;
        }
        ins = p->code[f->pc++];
        MlValue v = {0}, a = {0}, b = {0};
        if (host->line && ins.line != last_line) {
            last_line = ins.line;
            host->line(f->fn, ins.line, f->locals);
        } // durma noktalari
#define ML_PUSH(value) \
    do { \
        if (f->sp == ML_STACK) { \
            ok = MlFail(error, 0, 0, "Value stack limit"); \
        } else \
            f->stack[f->sp++] = (value); \
    } while (0)
#define ML_POP(value) \
    do { \
        if (!f->sp) { \
            ok = MlFail(error, 0, 0, "Value stack underflow"); \
        } else \
            (value) = f->stack[--f->sp]; \
    } while (0)
        switch (ins.op) {
        case MI_CONST:
            v = (MlValue){ins.n, ins.a};
            ML_PUSH(v);
            break;
        case MI_LOCAL: ML_PUSH(f->locals[ins.a]); break;
        case MI_GLOBAL: ML_PUSH(state->globals[ins.a]); break;
        case MI_SETLOCAL:
            ML_POP(v);
            f->locals[ins.a] = v;
            break;
        case MI_SETGLOBAL:
            ML_POP(v);
            state->globals[ins.a] = v;
            break;
        case MI_POP: ML_POP(v); break;
        case MI_DUP:
            if (!f->sp)
                ok = false;
            else {
                v = f->stack[f->sp - 1];
                ML_PUSH(v);
            }
            break;
        case MI_CAST:
            ML_POP(v);
            if (ins.a == ML_OBJECT && v.type == ML_INT)
                v.type = ML_OBJECT;
            else if (v.type == ML_NUMBER && ins.a == ML_INT) {
                v.n /= ML_SCALE;
                v.type = ML_INT;
            } else if (!MlConvert(&v, ins.a))
                ok = MlFail(error, 0, 0, "Numeric conversion overflow");
            ML_PUSH(v);
            break;
        case MI_NEG:
            ML_POP(v);
            if (v.n == INT64_MIN)
                ok = MlFail(error, 0, 0, "Integer negation overflow");
            else
                v.n = -v.n;
            ML_PUSH(v);
            break;
        case MI_NOT:
            ML_POP(v);
            v.n = !v.n;
            ML_PUSH(v);
            break;
        case MI_JUMP: f->pc = ins.a; break;
        case MI_JZ:
            ML_POP(v);
            if (!v.n) f->pc = ins.a;
            break;
        case MI_CALL:
            if (depth == ML_DEPTH) {
                ok = MlFail(error, 0, 0, "Call depth limit 32");
                break;
            }
            {
                MlFrame* next = &frames[depth];
                memset(next, 0, sizeof(*next));
                next->fn = ins.a;
                next->pc = p->functions[ins.a].entry;
                for (int i = ins.b - 1; i >= 0; --i) {
                    ML_POP(v);
                    next->locals[i] = v;
                }
                ++depth;
            }
            break;
        case MI_HOST: {
            MlValue args[ML_ARGS] = {0};
            for (int i = ins.b - 1; i >= 0; --i) {
                ML_POP(v);
                args[i] = v;
            }
            if (ok && host->trace) host->trace(p->functions[f->fn].sig.name, ins.line);
            if (ok) ok = host->call(host->context, ins.a, args, &v, error);
            if (ok && v.type != ML_VOID) {
                ML_PUSH(v);
            }
        } break;
        case MI_RETURN:
            if (ins.a) {
                ML_POP(v);
            }
            --depth;
            if (!depth)
                *result = v;
            else if (ins.a) {
                f = &frames[depth - 1];
                ML_PUSH(v);
            }
            break;
        case MI_WAIT:
            ML_POP(v);
            if (!ok) break;
            if (depth != 1 || f->sp) {
                ok = MlFail(error, 0, 0, "wait only runs directly in an event started by the engine (not in a called function)");
                break;
            }
            if (v.n < 0 || v.n > 86400000) {
                ok = MlFail(error, 0, 0, "wait 0..86400000 ms");
                break;
            }
            {
                int k = fiber;
                if (k < 0) {
                    k = 0;
                    while (k < ML_FIBERS && state->fibers[k].function >= 0) ++k;
                }
                if (k == ML_FIBERS) {
                    ok = MlFail(error, 0, 0, "Waiting event capacity 16");
                    break;
                }
                MlFiber* w = &state->fibers[k];
                int64_t ticks = (v.n * 60 + 999) / 1000;
                if (ticks < 1) ticks = 1;
                if (host->now < 0 || host->now > INT64_MAX - ticks) {
                    ok = MlFail(error, 0, 0, "wait clock range");
                    break;
                }
                w->tag = fiber >= 0 ? w->tag : host->tag;
                w->function = f->fn;
                w->pc = f->pc;
                w->pad = 0;
                w->due = host->now + ticks;
                w->order = ++state->order;
                memcpy(w->locals, f->locals, sizeof(w->locals));
                suspended = true;
                depth = 0;
            }
            break;
        case MI_ELEM:
            ML_POP(v);
            if (!ok) break;
            if (v.n < 0 || v.n >= ins.a) {
                ok = MlFail(error, 0, 0, "Array index %lld outside 0..%d", (long long)v.n, ins.a - 1);
                break;
            }
            v.n *= ins.b;
            ML_PUSH(v);
            break;
        case MI_GLOBALX:
            ML_POP(v);
            if (!ok) break;
            if (v.n < 0 || ins.a + v.n >= ML_GLOBALS) {
                ok = MlFail(error, 0, 0, "Invalid global slot");
                break;
            }
            ML_PUSH(state->globals[ins.a + v.n]);
            break;
        case MI_LOCALX:
            ML_POP(v);
            if (!ok) break;
            if (v.n < 0 || ins.a + v.n >= ML_LOCALS) {
                ok = MlFail(error, 0, 0, "Invalid local slot");
                break;
            }
            ML_PUSH(f->locals[ins.a + v.n]);
            break;
        case MI_SETLOCALX:
            ML_POP(b);
            ML_POP(v);
            if (!ok) break;
            if (v.n < 0 || ins.a + v.n >= ML_LOCALS) {
                ok = MlFail(error, 0, 0, "Invalid local slot");
                break;
            }
            f->locals[ins.a + v.n] = b;
            break;
        case MI_SETGLOBALX:
            ML_POP(b);
            ML_POP(v);
            if (!ok) break;
            if (v.n < 0 || ins.a + v.n >= ML_GLOBALS) {
                ok = MlFail(error, 0, 0, "Invalid global slot");
                break;
            }
            state->globals[ins.a + v.n] = b;
            break;
        default:
            ML_POP(b);
            ML_POP(a);
            if (ok && !MlBinary(p, ins.op, a, b, &v)) ok = MlFail(error, 0, 0, "Arithmetic overflow or division by zero");
            ML_PUSH(v);
            break;
        }
#undef ML_PUSH
#undef ML_POP
    }
    if (!ok) {
        if (!error->text[0]) MlFail(error, 0, 0, "VM execution failed");
        error->line = ins.line;
        error->column = ins.column;
        size_t used = strlen(error->text);
        for (int d = depth - 1; d >= 0 && used < sizeof(error->text) - 128; --d) {
            MlFrame* f = &frames[d];
            const MlFunction* fn = &p->functions[f->fn];
            int pc = f->pc > 0 ? f->pc - 1 : 0;
            int n = snprintf(error->text + used, sizeof(error->text) - used, "\n  %s:%d", fn->sig.name, p->code[pc].line);
            if (n > 0) used += (size_t)n;
            for (int j = 0; j < fn->locals && used < sizeof(error->text) - 128; ++j)
                if (f->locals[j].type != ML_VOID) {
                    n = snprintf(error->text + used, sizeof(error->text) - used, " %s=%lld%s", fn->names[j],
                                 (long long)f->locals[j].n, f->locals[j].type == ML_NUMBER ? "/1000" : "");
                    if (n > 0) used += (size_t)n;
                }
        }
    }
    if (!ok) {
        size_t used = strlen(error->text);
        for (int i = 0; i < p->global_count && used < sizeof(error->text) - 128; ++i) {
            int n = snprintf(error->text + used, sizeof(error->text) - used, "\n  global %s=%lld%s", p->globals[i],
                             (long long)state->globals[i].n, state->globals[i].type == ML_NUMBER ? "/1000" : "");
            if (n > 0) used += (size_t)n;
        }
    }
    if (fiber >= 0 && !suspended) state->fibers[fiber].function = -1; // olay bitti ya da hata: bekleme yuvasi bosalir
    if (!ok) MlErrorWhere(p, error);
    running = false;
    return ok;
}
bool MlRun(const MlProgram* p, MlState* state, int function, const MlHost* host, int* budget, MlValue* result, MlError* error) {
    memset(error, 0, sizeof(*error));
    if (function < 0 || function >= p->functions_count || p->functions[function].sig.argc)
        return MlFail(error, 0, 0, "Entry must be a zero-argument function");
    return MlExec(p, state, function, p->functions[function].entry, NULL, -1, host, budget, result, error);
}
bool MlResume(const MlProgram* p, MlState* state, int fiber, const MlHost* host, int* budget, MlError* error) {
    memset(error, 0, sizeof(*error));
    MlValue result = {0};
    if (fiber < 0 || fiber >= ML_FIBERS || state->fibers[fiber].function < 0 ||
        state->fibers[fiber].function >= p->functions_count)
        return MlFail(error, 0, 0, "Invalid waiting event");
    MlFiber w = state->fibers[fiber];
    return MlExec(p, state, w.function, w.pc, w.locals, fiber, host, budget, &result, error);
}
