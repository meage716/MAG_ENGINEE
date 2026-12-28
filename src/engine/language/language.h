#ifndef MAG_LANGUAGE_H
#define MAG_LANGUAGE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
/* No pointers in values/state: source and bytecode are immutable session data. */
enum { ML_VOID, ML_INT, ML_BOOL, ML_NUMBER, ML_STRING, ML_OBJECT, ML_FUNCTION };
enum {
    ML_CODE = 131072, // 27.3: betik kapasiteleri (eskiden 8192 komut / 8192 sozcuk / 256 global / 96 fonksiyon)
    ML_TOKENS = 131072,
    ML_GLOBALS = 4096,
    ML_FUNCTIONS = 1024,
    ML_LOCALS = 64,
    ML_ARGS = 12,
    ML_DEPTH = 32,
    ML_STACK = 256,
    ML_STRINGS = 4096,
    ML_JOBS = 64,
    ML_SCALE = 1000,
    ML_BUDGET = 200000,
    ML_CONSTANTS = 8192,
    ML_SOURCE_BYTES = 1 << 20, // betik dosyasi en cok 1 MiB (eskiden 32 KB)
    ML_FIBERS = 16,
    ML_STRUCTS = 64, // struct turleri (eskiden 16)
    ML_AGGREGATES = 512, // global dizi ve struct degiskenleri (eskiden 64)
    ML_FILES = 32, // include: ana dosya + 31 dosya (27.3b)
    ML_LINE_FILE = 1000000 // satir = dosya sirasi * ML_LINE_FILE + satir; ana dosya 0 (eski satir numaralari aynen)
};
typedef struct {
    int64_t n;
    int type;
} MlValue;
typedef struct {
    char name[64];
    int type, argc, args[ML_ARGS];
} MlSignature;
typedef struct {
    MlSignature sig;
    int entry, body, end, locals, event;
    char names[ML_LOCALS][64];
    int types[ML_LOCALS];
} MlFunction;
typedef struct {
    int op, a, b, line, column;
    int64_t n;
} MlCode;
typedef struct {
    MlCode code[ML_CODE];
    int count;
    MlFunction functions[ML_FUNCTIONS];
    int functions_count;
    char globals[ML_GLOBALS][64];
    int global_types[ML_GLOBALS], global_count;
    MlValue initial[ML_GLOBALS];
    char strings[ML_STRINGS][257];
    int strings_count;
    uint64_t fingerprint;
    char files[ML_FILES][128]; // include edilen dosyalar; [0] ana dosya (bos ad)
    int files_count;
} MlProgram;
typedef struct {
    int function, handle;
    int64_t due, period, order;
} MlJob;
/* wait / wait until: an event suspended at statement level (empty value stack, depth 1). */
typedef struct {
    int function, pc, tag, pad;
    int64_t due, order;
    MlValue locals[ML_LOCALS];
} MlFiber;
typedef struct {
    uint64_t fingerprint;
    MlValue globals[ML_GLOBALS];
    MlJob jobs[ML_JOBS];
    int64_t order;
    int active, pad;
    MlFiber fibers[ML_FIBERS];
} MlState;
typedef struct {
    char text[4096];
    int line, column;
    char file[128]; // hata include edilen dosyadaysa adi; ana dosyada bos (27.3b)
} MlError;
typedef bool (*MlHostCall)(void*, int, const MlValue*, MlValue*, MlError*);
typedef struct {
    const char* name;
    int64_t value;
    int type;
} MlConstant; // type 0 = ML_INT
typedef struct {
    const MlSignature* signatures;
    int count;
    MlHostCall call;
    void* context;
    const MlConstant* constants;
    int constants_count;
    void (*trace)(const char*, int);
    int64_t now;
    int tag;
    void (*line)(int function, int line, const MlValue* locals);
    bool (*read)(void* context, const char* name, char* buffer, size_t capacity); // include "ad": dosyayi okur (NULL: yok)
} MlHost; // now: oyun tiki (wait), tag: bekleyen olaya saklanan sahip (Self)
bool MlCompile(MlProgram*, const char*, const MlHost*, MlError*);
// include satirlarini acar: her dosya bir kez, en cok 8 ic ice; cikti "#file" isaretleriyle tek metin (27.3b).
bool MlExpand(const char* source, const MlHost* host, char* out, size_t capacity, MlError* error);
// Acilmis kaynagin parmak izi (MlProgram.fingerprint ile ayni hesap); okunamayan include'da 0.
uint64_t MlFingerprint(const char* source, const MlHost* host);
bool MlRun(const MlProgram*, MlState*, int, const MlHost*, int*, MlValue*, MlError*);
bool MlResume(const MlProgram*, MlState*, int fiber, const MlHost*, int*, MlError*);
int MlFind(const MlProgram*, const char*);
void MlReset(const MlProgram*, MlState*);
#endif
