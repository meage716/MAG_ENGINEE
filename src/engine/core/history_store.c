// Gecmis deposu: her adimin girdisi ve durum ozeti, denetim noktalari, dallar (MagBranch*), adim disi degisiklik capasi.
// Geri sarma, tekrar oynatma ve film seridi bunun ustune kurulur. Depo oyun durumu degildir; geri sarilan durumun kaydidir.
#include <share.h>
// Append-only disk history. Branches are parent links, never copies of a prefix.
typedef struct {
    uint64_t offset, parent, depth;
    u32 snapshot, unused;
} MagHistoryIndex;
typedef struct {
    u32 magic, bytes, snapshot, reserved;
    uint64_t parent, depth, checksum;
    MagDiskInput input;
} MagHistoryRecord;
enum { MAG_BRANCH_LIMIT = 256 };
typedef struct {
    uint64_t head, fork_step;
    u32 parent, alive, locked, reserved;
    char name[64], reason[128];
} MagBranch;
typedef struct {
    FILE* file;
    wchar_t path[1024];
    MagHistoryIndex* index;
    size_t count, capacity;
    uint64_t cursor, revision;
    int branch, branch_count, branch_limit;
    MagBranch branches[MAG_BRANCH_LIMIT];
    __int64 end; // 23.3c: dosya sonu; appending iken ardisik eklemede fseek (tampon bosaltma) yapilmaz
    bool appending;
} MagHistory;
static MagHistory mag_history;
static uint64_t mag_history_epoch;
static struct {
    uint64_t epoch, cursor, origin, revision;
    int branch, branch_count, branch_limit;
    MagBranch branches[MAG_BRANCH_LIMIT];
    u8* window;
    size_t size;
    bool valid;
} mag_history_checkpoint;
static bool MagHistoryAnchor(const u8* snapshot, size_t size);
static u8* mag_history_window;
static size_t mag_history_window_size;
static uint64_t mag_history_origin;
static void MagHistoryNewWindow(void) {
    free(mag_history_window);
    mag_history_window = NULL;
    mag_history_window_size = 0;
    mag_history_origin = 0;
}
static void MagHistorySetWindow(void) {
    MagHistoryNewWindow();
    mag_history_origin = (uint64_t)ReplayStep();
    mag_history_window = MagMakeSnapshot(&mag_history_window_size);
}
static bool MagRestoreWindowBase(void) {
    if (!mag_history_window || mag_save_replaying) return false;
    MagCandidate c = {0};
    c.size = mag_history_window_size;
    c.bytes = malloc(c.size);
    if (!c.bytes) {
        MagSaveFail("REWIND MEMORY FAILED");
        return true;
    }
    memcpy(c.bytes, mag_history_window, c.size);
    bool ok = MagParseSnapshot(&c) && MagValidateCandidate(&c);
    MagSnapshotHeader* h = (MagSnapshotHeader*)c.bytes;
    while (ok && (c.next_image < (int)h->image_count || c.next_animation < (int)h->anim_count)) ok = MagCandidateResources(&c);
    if (ok) ok = MagCommitCandidate(&c);
    if (!ok) MagSaveFail("REWIND BASE INVALID");
    MagFreeCandidate(&c);
    return true;
}
static void MagHistoryLegacySelect(bool b) {
    if (mag_history.branch_count == 2) mag_history.branch = b ? 1 : 0;
}
static bool MagHistoryLong(void) {
    return mag_history.branch_count > 2 || mag_history_window != NULL || ReplayLength() > 3600;
}
static bool mag_history_replaying;
static bool MagHistorySkip(bool skip) {
    bool old = mag_history_replaying;
    mag_history_replaying = skip;
    return old;
}
static void MagHistoryClose(MagHistory* h) {
    if (h->file) fclose(h->file);
    if (h->path[0]) DeleteFileW(h->path);
    free(h->index);
    *h = (MagHistory){0};
}
static bool MagHistoryOpen(MagHistory* h) {
    wchar_t directory[1024];
    DWORD n = GetTempPathW(1024, directory);
    if (!n || n >= 1024 || !GetTempFileNameW(directory, L"MAG", 0, h->path) ||
        !(h->file = _wfsopen(h->path, L"w+b", _SH_DENYNO))) {
        MagHistoryClose(h);
        return false;
    }
    h->branch_limit = MAG_BRANCH_LIMIT;
    h->branch_count = 1;
    h->branches[0].alive = 1;
    strcpy_s(h->branches[0].name, 64, "Ana akis");
    return true;
}
static bool MagHistoryReserve(MagHistory* h) {
    if (h->count < h->capacity) return true;
    size_t next = h->capacity ? h->capacity * 2 : 1024;
    if (next < h->capacity || next > SIZE_MAX / sizeof(*h->index)) return false;
    void* memory = realloc(h->index, next * sizeof(*h->index));
    if (!memory) return false;
    h->index = memory;
    h->capacity = next;
    return true;
}
static uint64_t MagHistoryChecksum(MagHistoryRecord r, const void* snapshot) {
    r.checksum = 0;
    uint64_t hash = UINT64_C(14695981039346656037);
    MagTraceHash(&hash, &r, sizeof(r));
    if (r.snapshot) MagTraceHash(&hash, snapshot, r.snapshot);
    return hash;
}
static bool MagHistoryAppend(MagHistory* h, const GameInput* input, const u8* snapshot, size_t size) {
    if (!h->file || !MagHistoryReserve(h) || size > MAG_SNAPSHOT_MAX) return false;
    MagHistoryRecord r;
    memset(&r, 0, sizeof(r));
    r.magic = 0x4847414D;
    r.bytes = (u32)(sizeof(r) + size);
    r.snapshot = (u32)size;
    r.parent = h->cursor;
    r.depth = h->cursor ? h->index[h->cursor - 1].depth + 1 : 0;
    if (input) {
        r.input = MagPackInput(input);
        MagTrace trace = MagCaptureTrace();
        r.input.trace = MagTraceDigest(&trace);
    }
    r.checksum = MagHistoryChecksum(r, snapshot);
    __int64 offset = h->end;
    if (!h->appending) { // baska yer okunduysa sona git; ardisik eklemede dosya zaten sonda
        if (_fseeki64(h->file, 0, SEEK_END)) return false;
        offset = _ftelli64(h->file);
    }
    if (offset < 0) return false;
    h->appending = false;
    if (fwrite(&r, 1, sizeof(r), h->file) != sizeof(r) || (size && fwrite(snapshot, 1, size, h->file) != size)) return false;
    h->end = offset + (__int64)sizeof(r) + (__int64)size;
    h->appending = true;
    h->index[h->count++] = (MagHistoryIndex){(uint64_t)offset, r.parent, r.depth, r.snapshot, 0};
    h->cursor = h->count;
    h->branches[h->branch].head = h->cursor;
    return true;
}
static void MagSaveShutdown(void);
static void MagHistoryReset(void) {
    static bool cleanup;
    if (!cleanup) {
        if (atexit(MagSaveShutdown)) {
            MagSaveFail("CANNOT REGISTER HISTORY CLEANUP");
            return;
        }
        cleanup = true;
    }
    if (mag_history_replaying || mag_save_replaying) return;
    ++mag_history_epoch;
    MagHistoryClose(&mag_history);
    MagHistoryNewWindow();
    if (!mag_user_state) return;
    size_t size = 0;
    u8* state = MagMakeSnapshot(&size);
    if (!state) return;
    if (!MagHistoryOpen(&mag_history) || !MagHistoryAppend(&mag_history, NULL, state, size)) {
        MagHistoryClose(&mag_history);
        MagSaveFail("HISTORY DISK ALLOCATION FAILED");
    }
    free(state);
}
static void MagHistoryRecordStep(const GameInput* input) {
    if (mag_history_replaying || mag_save_replaying || !mag_history.file) return;
    if (mag_history.cursor != mag_history.branches[mag_history.branch].head) {
        MagSaveFail("FORK REPLAY BEFORE RECORDING A NEW FUTURE");
        return;
    }
    uint64_t depth = mag_history.index[mag_history.cursor - 1].depth + 1;
    size_t size = 0;
    u8* snapshot = depth % 600 == 0 ? MagMakeSnapshot(&size) : NULL;
    if ((depth % 600 == 0 && !snapshot) || !MagHistoryAppend(&mag_history, input, snapshot, size)) {
        MagSaveFail("HISTORY WRITE FAILED - SNAPSHOT SAVE STILL AVAILABLE");
        MagHistoryClose(&mag_history);
    }
    free(snapshot);
}
static uint64_t MagHistoryFind(const MagHistory* h, uint64_t node, uint64_t depth) {
    while (node && h->index[node - 1].depth > depth) node = h->index[node - 1].parent;
    return node && h->index[node - 1].depth == depth ? node : 0;
}
i64 ReplayStep(void) {
    return mag_history.cursor ? (i64)mag_history.index[mag_history.cursor - 1].depth : 0;
}
i64 ReplayLength(void) {
    uint64_t h = mag_history.branches[mag_history.branch].head;
    return h ? (i64)mag_history.index[h - 1].depth : 0;
}
static void MagResetLegacyWindow(void);
static bool MagBranchEditable(void) {
    return !SaveBusy() && !mag_save_request && !mag_history_replaying && !mag_save_replaying && !mag_input && mag_history.file;
}
static int MagBranchIndex(int id) {
    return id > 0 && id <= mag_history.branch_count && mag_history.branches[id - 1].alive ? id - 1 : -1;
}
static bool MagBranchText(const char* text, size_t capacity, bool empty) {
    if (!text || (!empty && !text[0]) || strlen(text) >= capacity) return false;
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p)
        if (*p < 32 || *p == 127) return false;
    return true;
}
static bool MagBranchName(const char* name, int except) {
    if (!MagBranchText(name, 64, false)) return false;
    for (int i = 0; i < mag_history.branch_count; ++i)
        if (i != except && mag_history.branches[i].alive && !strcmp(name, mag_history.branches[i].name)) return false;
    return true;
}
int ReplayCurrent(void) {
    return mag_history.file ? mag_history.branch + 1 : -1;
}
int ReplayCount(void) {
    int count = 0;
    for (int i = 0; i < mag_history.branch_count; ++i)
        if (mag_history.branches[i].alive) ++count;
    return count;
}
int ReplayBranchAt(int index) {
    if (index < 0) return -1;
    for (int i = 0; i < mag_history.branch_count; ++i)
        if (mag_history.branches[i].alive && index-- == 0) return i + 1;
    return -1;
}
bool ReplayInfo(int id, MagBranchInfo* info) {
    int index = MagBranchIndex(id);
    if (index < 0 || !info) return false;
    MagBranch* b = &mag_history.branches[index];
    *info = (MagBranchInfo){0};
    info->id = id;
    info->parent = (int)b->parent;
    info->fork_step = (i64)b->fork_step;
    info->protected_branch = b->locked != 0;
    strcpy_s(info->name, 64, b->name);
    strcpy_s(info->reason, 128, b->reason);
    return true;
}
bool ReplayRename(const char* name) {
    if (!MagBranchEditable() || !MagBranchName(name, mag_history.branch))
        return MagSaveFail("INVALID / DUPLICATE BRANCH NAME OR BUSY");
    strcpy_s(mag_history.branches[mag_history.branch].name, 64, name);
    ++mag_history.revision;
    return true;
}
bool ReplayReason(const char* reason) {
    if (!MagBranchEditable() || !MagBranchText(reason, 128, true)) return MagSaveFail("INVALID BRANCH REASON OR BUSY");
    strcpy_s(mag_history.branches[mag_history.branch].reason, 128, reason);
    ++mag_history.revision;
    return true;
}
bool ReplayProtect(bool protect) {
    if (!MagBranchEditable()) return MagSaveFail("BRANCH OPERATION BUSY");
    mag_history.branches[mag_history.branch].locked = protect ? 1u : 0u;
    ++mag_history.revision;
    return true;
}
bool ReplayLimit(int count) {
    if (!MagBranchEditable() || count < 2 || count > MAG_BRANCH_LIMIT || count < mag_history.branch_count)
        return MagSaveFail("BRANCH BUDGET MUST BE USED COUNT..256 (MINIMUM 2)");
    mag_history.branch_limit = count;
    ++mag_history.revision;
    return true;
}
bool ReplayDelete(int id) {
    int index = MagBranchIndex(id);
    if (!MagBranchEditable() || index < 0 || index == mag_history.branch || mag_history.branches[index].locked)
        return MagSaveFail("CANNOT DELETE ACTIVE OR PROTECTED BRANCH");
    for (int i = 0; i < mag_history.branch_count; ++i)
        if (mag_history.branches[i].alive && mag_history.branches[i].parent == (u32)id)
            return MagSaveFail("DELETE CHILD BRANCHES FIRST");
    mag_history.branches[index].alive = 0;
    mag_history.branches[index].head = 0;
    ++mag_history.revision;
    return true;
}
static int MagBranchCreate(const char* name, const char* reason, bool window) {
    if (!MagBranchEditable() || !mag_history.cursor || !MagBranchName(name, -1)) {
        MagSaveFail("INVALID BRANCH NAME OR BUSY");
        return -1;
    }
    if (mag_history.branch_count >= mag_history.branch_limit) {
        MagSaveFail("BRANCH ID BUDGET EXHAUSTED - NO BRANCH REMOVED");
        return -1;
    }
    int previous = mag_history.branch, slot = mag_history.branch_count;
    uint64_t cursor = mag_history.cursor;
    MagBranch* b = &mag_history.branches[slot];
    MAG_CLEAR(*b);
    b->alive = 1;
    b->head = cursor;
    b->parent = (u32)previous + 1;
    b->fork_step = (uint64_t)ReplayStep();
    strcpy_s(b->name, 64, name);
    strcpy_s(b->reason, 128, reason);
    mag_history.branch = slot;
    size_t size = 0;
    u8* snapshot = MagMakeSnapshot(&size);
    bool ok = snapshot && MagHistoryAnchor(snapshot, size);
    free(snapshot);
    if (!ok) {
        MAG_CLEAR(*b);
        mag_history.branch = previous;
        mag_history.cursor = cursor;
        return -1;
    }
    ++mag_history.branch_count;
    ++mag_history.revision;
    if (window) {
        MagHistorySetWindow();
        MagResetLegacyWindow();
    }
    mag_time_paused = false;
    mag_save_error[0] = 0;
    return slot + 1;
}
int ReplayBranch(const char* name) {
    return MagBranchCreate(name, "Manual alternative", true);
}
static int MagAutomaticBranch(const char* reason, bool window) {
    char name[64];
    for (int suffix = mag_history.branch_count + 1; suffix < INT_MAX; ++suffix) {
        sprintf_s(name, 64, "Deneme %d", suffix);
        if (MagBranchName(name, -1)) return MagBranchCreate(name, reason, window);
    }
    return -1;
}
bool ReplayFork(void) {
    return MagAutomaticBranch("Timeline fork", MagHistoryLong() || ReplayCount() > 1 || ReplayStep() == ReplayLength()) > 0;
}
static void MagHistoryLegacyBase(void) {
    if (mag_history.file && !mag_history_replaying && !mag_save_replaying)
        mag_history.cursor = MagHistoryFind(&mag_history, mag_history.branches[mag_history.branch].head, mag_history_origin);
}
static void MagHistoryLegacyCursor(int step) {
    if (mag_history.file && !mag_save_replaying)
        mag_history.cursor =
            MagHistoryFind(&mag_history, mag_history.branches[mag_history.branch].head, mag_history_origin + (uint64_t)step);
}
static bool MagHistoryRead(MagHistory* h, uint64_t node, MagHistoryRecord* r, u8** snapshot) {
    *snapshot = NULL;
    h->appending = false;
    if (!node || node > h->count || _fseeki64(h->file, (__int64)h->index[node - 1].offset, SEEK_SET)) return false;
    if (fread(r, 1, sizeof(*r), h->file) != sizeof(*r) || r->magic != 0x4847414D || r->snapshot > MAG_SNAPSHOT_MAX ||
        r->bytes != sizeof(*r) + r->snapshot)
        return false;
    if (r->snapshot) {
        *snapshot = malloc(r->snapshot);
        if (!*snapshot || fread(*snapshot, 1, r->snapshot, h->file) != r->snapshot) {
            free(*snapshot);
            *snapshot = NULL;
            return false;
        }
    }
    if (r->checksum != MagHistoryChecksum(*r, *snapshot)) {
        free(*snapshot);
        *snapshot = NULL;
        return false;
    }
    return true;
}

// A checkpoint at the SAME step anchors out-of-band tool edits and direct loads.
// Its parent is the preceding step, so seeking never executes a synthetic input.
static bool MagHistoryAnchor(const u8* snapshot, size_t size) {
    MagHistory* h = &mag_history;
    if (!h->file || h->branches[h->branch].locked || h->cursor != h->branches[h->branch].head) return true;
    MagHistoryRecord r;
    u8* old = NULL;
    if (!MagHistoryRead(h, h->cursor, &r, &old)) return false;
    free(old);
    h->appending = false;
    if (!MagHistoryReserve(h) || _fseeki64(h->file, 0, SEEK_END)) return false;
    __int64 offset = _ftelli64(h->file);
    if (offset < 0) return false;
    r.snapshot = (u32)size;
    r.bytes = (u32)(sizeof(r) + size);
    MagTrace trace = MagCaptureTrace();
    r.input.trace = MagTraceDigest(&trace);
    r.checksum = MagHistoryChecksum(r, snapshot);
    if (fwrite(&r, 1, sizeof(r), h->file) != sizeof(r) || fwrite(snapshot, 1, size, h->file) != size) return false;
    h->index[h->count++] = (MagHistoryIndex){(uint64_t)offset, r.parent, r.depth, r.snapshot, 0};
    h->cursor = h->branches[h->branch].head = h->count;
    return true;
}
static bool MagHistoryCheckpoint(bool restore) {
    if (restore) {
        if (!mag_history_checkpoint.valid || mag_history_checkpoint.epoch != mag_history_epoch ||
            mag_history_checkpoint.revision != mag_history.revision)
            return false;
        u8* window = mag_history_checkpoint.size ? malloc(mag_history_checkpoint.size) : NULL;
        if (mag_history_checkpoint.size && !window) return false;
        if (window) memcpy(window, mag_history_checkpoint.window, mag_history_checkpoint.size);
        MagHistoryNewWindow();
        mag_history_window = window;
        mag_history_window_size = mag_history_checkpoint.size;
        mag_history_origin = mag_history_checkpoint.origin;
        mag_history.cursor = mag_history_checkpoint.cursor;
        memcpy(mag_history.branches, mag_history_checkpoint.branches, sizeof(mag_history.branches));
        mag_history.branch = mag_history_checkpoint.branch;
    } else {
        u8* window = mag_history_window_size ? malloc(mag_history_window_size) : NULL;
        if (mag_history_window_size && !window) return false;
        if (window) memcpy(window, mag_history_window, mag_history_window_size);
        free(mag_history_checkpoint.window);
        mag_history_checkpoint.window = window;
        mag_history_checkpoint.size = mag_history_window_size;
        mag_history_checkpoint.origin = mag_history_origin;
        mag_history_checkpoint.epoch = mag_history_epoch;
        mag_history_checkpoint.cursor = mag_history.cursor;
        mag_history_checkpoint.revision = mag_history.revision;
        memcpy(mag_history_checkpoint.branches, mag_history.branches, sizeof(mag_history.branches));
        mag_history_checkpoint.branch = mag_history.branch;
        mag_history_checkpoint.valid = true;
    }
    return true;
}

// Adim disi degisiklik (22.1): arac, editor ya da test adimlar arasinda kayda giren durumu degistirirse bir sonraki adimin
// basinda fark edilir ve o adima capa (anlik goruntu) alinir. Geri sarma ve ileri oynatma capadan baslar; degisiklik
// kaybolmaz, oynatma sapmaz. Ozet: disk bolgeleri + oyun durumu, 8 baytlik adimlarla. Gecmis (dal, imlec) arada
// degistiyse (yukleme, geri sarma) denetlenmez.
static uint64_t mag_step_digest;
static size_t mag_step_count;
static uint64_t mag_step_cursor;
static int mag_step_branch;
static bool mag_step_valid;
static int mag_outside_anchors;
// Durum ozeti: sekiz bagimsiz serit, 64 baytlik bloklar (23.3c; carpma gecikmeleri ortusur). Her adim "serit = (serit ^
// kelime) * tek sayi": ikisi de birebir, tek kelimelik her degisiklik ozeti degistirir; karistirma sonda. Yalniz ayni
// oturumda karsilastirilir (dosyaya yazilmaz), bu yuzden algoritmasi serbestce degisebilir.
static uint64_t MagStateDigest(void) {
    const uint64_t prime = UINT64_C(0x9E3779B97F4A7C15) | 1;
    uint64_t h[8] = {UINT64_C(0x9E3779B97F4A7C15), UINT64_C(0xC2B2AE3D27D4EB4F), UINT64_C(0x165667B19E3779F9),
                     UINT64_C(0x85EBCA77C2B2AE63), UINT64_C(0x27D4EB2F165667C5), UINT64_C(0x94D049BB133111EB),
                     UINT64_C(0xBF58476D1CE4E5B9), UINT64_C(0xD6E8FEB86659FD93)};
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        const u8* p = mag_disk_regions[i].address;
        size_t n = mag_disk_regions[i].size, k = 0;
        for (; k + 64 <= n; k += 64) {
            uint64_t v[8];
            memcpy(v, p + k, 64);
            for (int j = 0; j < 8; ++j) h[j] = (h[j] ^ v[j]) * prime;
        }
        for (; k + 8 <= n; k += 8) {
            uint64_t v;
            memcpy(&v, p + k, 8);
            h[(k >> 3) & 7] = (h[(k >> 3) & 7] ^ v) * prime;
        }
        for (; k < n; ++k) h[1] = (h[1] ^ p[k]) * prime;
        h[2] = (h[2] ^ (uint64_t)n ^ (uint64_t)i << 40) * prime;
    }
    if (mag_user_state) {
        const u8* p = mag_user_state;
        int k = 0;
        for (; k + 8 <= mag_user_bytes; k += 8) {
            uint64_t v;
            memcpy(&v, p + k, 8);
            h[3] = (h[3] ^ v) * prime;
        }
        for (; k < mag_user_bytes; ++k) h[3] = (h[3] ^ p[k]) * prime;
    }
    for (int j = 0; j < 8; ++j) h[j] ^= h[j] >> 31, h[j] *= prime, h[j] ^= h[j] >> 29;
    for (int j = 4; j < 8; ++j) h[j - 4] = (h[j - 4] ^ h[j]) * prime;
    uint64_t out = h[0];
    for (int j = 1; j < 4; ++j) {
        out = (out ^ h[j]) * prime;
        out ^= out >> 31;
    }
    return out;
}
static bool MagStepTracked(void) {
    return mag_history.file && !mag_history_replaying && !mag_save_replaying && !mag_time_seeking;
}
static void MagStepDigestEnd(void) {
    mag_step_valid = MagStepTracked();
    if (!mag_step_valid) return;
    mag_step_digest = MagStateDigest();
    mag_step_count = mag_history.count;
    mag_step_cursor = mag_history.cursor;
    mag_step_branch = mag_history.branch;
}
static void MagStepAnchorCheck(void) {
    if (!mag_step_valid || !MagStepTracked() || mag_history.count != mag_step_count || mag_history.cursor != mag_step_cursor ||
        mag_history.branch != mag_step_branch) {
        mag_step_valid = false;
        return;
    }
    mag_step_valid = false;
    if (MagStateDigest() == mag_step_digest) return;
    size_t size = 0;
    u8* snapshot = MagMakeSnapshot(&size);
    if (snapshot && MagHistoryAnchor(snapshot, size)) ++mag_outside_anchors;
    free(snapshot);
}
int MagOutsideAnchors(void) {
    return mag_outside_anchors;
}
static bool MagHistoryCanStep(void) {
    if (mag_save_replaying || mag_history_replaying || !mag_history.file) return true;
    if (mag_history.branches[mag_history.branch].locked) {
        if (MagAutomaticBranch("Protected reference continued", false) > 0) return true;
        mag_time_paused = true;
        return false;
    }
    if (mag_history.cursor == mag_history.branches[mag_history.branch].head) return true;
    mag_time_paused = true;
    return MagSaveFail("RECORDED FUTURE: F7 REPLAY / F8 NEW BRANCH");
}

static void MagHistoryDisable(void) {
    ++mag_history_epoch;
    MagHistoryClose(&mag_history);
    MagHistoryNewWindow();
}
