// File I/O runs on a worker. Engine decode/asset preparation is budgeted on UI thread.
typedef struct {
    u32 magic, version;
    uint64_t snapshot_bytes, journal_bytes, cursor, heads[2];
    u32 branch, reserved;
} MagArchiveV2;
typedef struct {
    u32 magic, version;
    uint64_t snapshot_bytes, journal_bytes, cursor, heads[2];
    u32 branch, reserved;
    u32 branch_count, branch_limit;
    MagBranch branches[MAG_BRANCH_LIMIT];
    uint64_t portable_bytes; // surum 5: gecmisten sonra tasinabilir kayit metni (save_portable.c)
} MagArchiveHeader;
_Static_assert(offsetof(MagArchiveHeader, branch_count) == sizeof(MagArchiveV2), "v2 prefix layout");
#define MAG_PORTABLE_MAX (8u * 1024u * 1024u)
static char* MagPortableWrite(size_t* bytes);
static bool MagPortableLoad(char* text, int width, int height);
static size_t MagArchiveHeaderBytes(u32 version) {
    return version == 2   ? sizeof(MagArchiveV2)
           : version == 4 ? offsetof(MagArchiveHeader, portable_bytes)
                          : sizeof(MagArchiveHeader);
}
typedef struct {
    HANDLE thread;
    volatile LONG progress;
    int mode;
    bool ok;
    char error[192];
    wchar_t path[1024], journal_path[1024];
    u8* snapshot;
    size_t snapshot_size;
    char* portable; // tasinabilir kayit metni; use_portable: icerik degisti, yukleme bunu kullanir
    bool use_portable;
    MagArchiveHeader header;
    MagCandidate candidate;
    MagHistory incoming;
    uint64_t scan_bytes, seek_target, seek_base, *seek_nodes;
    size_t seek_count, seek_position;
    u8* rollback;
    int old_images, old_animations;
    bool validated, committed, swapped;
    int previous_branch;
} MagSaveOperation;
static MagSaveOperation mag_save_op;
static int mag_v2_request;
static char mag_v2_name[49];
static bool mag_service_stepping;
static MagTaleState mag_tale_before; // yukleme istenirkenki sayaclar: eski kayit olum sayisini geri almaz (tale.c)
static void MagSaveShutdown(void) {
    if (mag_save_op.thread) {
        WaitForSingleObject(mag_save_op.thread, INFINITE);
        CloseHandle(mag_save_op.thread);
    }
    if (mag_save_op.mode == 3 && mag_save_op.journal_path[0]) DeleteFileW(mag_save_op.journal_path);
    MagHistoryClose(&mag_save_op.incoming);
    MagHistoryClose(&mag_history);
    MagHistoryNewWindow();
    free(mag_history_checkpoint.window);
    mag_history_checkpoint.window = NULL;
}
bool SaveBusy(void) {
    return mag_v2_request != 0 || mag_save_op.mode != 0;
}
static bool MagSaveBlocksStep(void) {
    return SaveBusy() && !mag_service_stepping;
}
int SaveProgress(void) {
    return (int)InterlockedCompareExchange(&mag_save_op.progress, 0, 0);
}
static bool MagQueueV2(int mode, const char* name) {
    if (mag_save_replaying || mag_history_replaying) return true;
    if (SaveBusy() || mag_save_request || mag_time_seeking || !mag_started || !mag_user_state || !MagSaveName(name))
        return MagSaveFail("SAVE BUSY OR INVALID NAME / REMEMBER REQUIRED");
    mag_save_error[0] = 0;
    strcpy_s(mag_v2_name, 49, name);
    mag_v2_request = mode;
    strcpy_s(mag_save_status, sizeof(mag_save_status), "SAVE REQUEST QUEUED");
    return true;
}
static void MagTaleSaved(void); // tale.c
bool SaveGame(const char* name) {
    if (!MagQueueV2(1, name)) return false;
    MagTaleSaved(); // kayit sayaci ve defter notu kaydin icinde olur
    return true;
}
bool LoadGame(const char* name) {
    return MagQueueV2(2, name);
}
bool BugReport(const char* name) {
    return MagQueueV2(3, name);
}
static bool MagArchivePath(wchar_t* path, const char* name) {
    if (!MagSavePath(path, name)) return false;
    wchar_t* dot = wcsrchr(path, L'.');
    if (!dot) return false;
    *dot = 0;
    return !wcscat_s(path, 1024, L".magsave");
}
static bool MagWorkerError(MagSaveOperation* op, const char* text) {
    strcpy_s(op->error, sizeof(op->error), text);
    return false;
}
// target NULL: yalniz saglamaya katilir (icerigi degisen kayitta gecmis kullanilmaz).
static bool MagCopyFileBytes(FILE* source, FILE* target, uint64_t count, uint64_t* hash, MagSaveOperation* op) {
    u8 bytes[65536];
    uint64_t total = count;
    while (count) {
        size_t n = count > sizeof(bytes) ? sizeof(bytes) : (size_t)count;
        if (fread(bytes, 1, n, source) != n || (target && fwrite(bytes, 1, n, target) != n)) return false;
        MagTraceHash(hash, bytes, n);
        count -= n;
        InterlockedExchange(&op->progress, (LONG)(10 + (total - count) * 70 / (total ? total : 1)));
    }
    return true;
}
static DWORD WINAPI MagSaveWorker(void* arg) {
    MagSaveOperation* op = arg;
    FILE* file = NULL;
    FILE* journal = NULL;
    bool ok = false;
    uint64_t exe, content;
    if (!MagSaveFingerprints(&exe, &content)) {
        MagWorkerError(op, "CONTENT FINGERPRINT READ FAILED");
        return 0;
    }
    (void)exe;
    if (op->mode == 1 || op->mode == 3) {
        MagSnapshotHeader* snap = (MagSnapshotHeader*)op->snapshot;
        if (content != snap->content) {
            MagWorkerError(op, "CONTENT CHANGED - SAVE NOT REPLACED");
            return 0;
        }
        wchar_t temporary[1024];
        wcscpy_s(temporary, 1024, op->path);
        if (wcscat_s(temporary, 1024, L".tmp") || _wfopen_s(&file, temporary, L"wb")) {
            MagWorkerError(op, "CANNOT OPEN TEMPORARY SAVE");
            return 0;
        }
        uint64_t hash = UINT64_C(14695981039346656037);
        MagTraceHash(&hash, &op->header, sizeof(op->header));
        MagTraceHash(&hash, op->snapshot, op->snapshot_size);
        ok = fwrite(&op->header, 1, sizeof(op->header), file) == sizeof(op->header) &&
             fwrite(op->snapshot, 1, op->snapshot_size, file) == op->snapshot_size;
        if (ok && op->header.journal_bytes) {
            journal = _wfsopen(op->journal_path, L"rb", _SH_DENYNO);
            ok = journal != NULL;
            if (ok) ok = MagCopyFileBytes(journal, file, op->header.journal_bytes, &hash, op);
        }
        if (journal) fclose(journal);
        if (ok && op->header.portable_bytes) {
            MagTraceHash(&hash, op->portable, (size_t)op->header.portable_bytes);
            ok = fwrite(op->portable, 1, (size_t)op->header.portable_bytes, file) == op->header.portable_bytes;
        }
        if (ok)
            ok = fwrite(&hash, 1, 8, file) == 8 && fflush(file) == 0 && FlushFileBuffers((HANDLE)_get_osfhandle(_fileno(file)));
        if (fclose(file)) ok = false;
        if (ok) ok = MoveFileExW(temporary, op->path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
        if (!ok) {
            DeleteFileW(temporary);
            MagWorkerError(op, "WRITE FAILED - PREVIOUS SAVE PRESERVED");
        }
    } else {
        if (_wfopen_s(&file, op->path, L"rb")) {
            MagWorkerError(op, "SAVE NOT FOUND");
            return 0;
        }
        ok = fread(&op->header, 1, sizeof(MagArchiveV2), file) == sizeof(MagArchiveV2);
        size_t header_bytes = MagArchiveHeaderBytes(op->header.version);
        if (ok && header_bytes > sizeof(MagArchiveV2))
            ok = fread((u8*)&op->header + sizeof(MagArchiveV2), 1, header_bytes - sizeof(MagArchiveV2), file) ==
                 header_bytes - sizeof(MagArchiveV2);
        MagArchiveHeader* h = &op->header;
        __int64 file_size = -1;
        if (ok && !_fseeki64(file, 0, SEEK_END)) {
            file_size = _ftelli64(file);
            _fseeki64(file, (__int64)header_bytes, SEEK_SET);
        }
        if (!ok || h->magic != 0x4147414D || (h->version != 2 && h->version != 4 && h->version != 5) || h->reserved ||
            h->portable_bytes > MAG_PORTABLE_MAX ||
            (h->version == 2
                 ? h->branch > 1
                 : (h->branch_count > MAG_BRANCH_LIMIT || h->branch_limit < 2 || h->branch_limit > MAG_BRANCH_LIMIT ||
                    h->branch_count > h->branch_limit || (h->branch_count ? h->branch >= h->branch_count : h->branch != 0))) ||
            h->snapshot_bytes < sizeof(MagSnapshotHeader) || h->snapshot_bytes > MAG_SNAPSHOT_MAX || file_size < 0 ||
            (uint64_t)file_size < header_bytes + h->snapshot_bytes + h->portable_bytes + 8 ||
            h->journal_bytes != (uint64_t)file_size - header_bytes - h->snapshot_bytes - h->portable_bytes - 8) {
            fclose(file);
            MagWorkerError(op, "ARCHIVE FORMAT OR LENGTH INVALID");
            return 0;
        }
        op->snapshot_size = (size_t)h->snapshot_bytes;
        op->snapshot = malloc(op->snapshot_size);
        if (!op->snapshot) {
            fclose(file);
            MagWorkerError(op, "SNAPSHOT MEMORY ALLOCATION FAILED");
            return 0;
        }
        ok = fread(op->snapshot, 1, op->snapshot_size, file) == op->snapshot_size;
        uint64_t hash = UINT64_C(14695981039346656037), expected = 0;
        MagTraceHash(&hash, h, header_bytes);
        MagTraceHash(&hash, op->snapshot, op->snapshot_size);
        // Icerik degistiyse (oyun guncellendi) anlik goruntu ve gecmis yeni veriye uymaz: ilerleme metinden yuklenir.
        op->use_portable = ok && h->portable_bytes && ((MagSnapshotHeader*)op->snapshot)->content != content;
        if (ok && h->journal_bytes) {
            if (!op->use_portable) ok = MagHistoryOpen(&op->incoming);
            if (ok) ok = MagCopyFileBytes(file, op->use_portable ? NULL : op->incoming.file, h->journal_bytes, &hash, op);
        }
        if (ok && h->portable_bytes) {
            op->portable = calloc(1, (size_t)h->portable_bytes + 1);
            ok = op->portable && fread(op->portable, 1, (size_t)h->portable_bytes, file) == h->portable_bytes;
            if (ok) MagTraceHash(&hash, op->portable, (size_t)h->portable_bytes);
        }
        if (ok) ok = fread(&expected, 1, 8, file) == 8 && fgetc(file) == EOF && !ferror(file) && hash == expected;
        fclose(file);
        if (ok && !op->use_portable && ((MagSnapshotHeader*)op->snapshot)->content != content) {
            ok = false; // surum 5'ten eski kayit: adlar dosyada yok
            MagWorkerError(op, "SAVE CONTENT VERSION DOES NOT MATCH DATA");
        }
        if (ok && h->version == 2) {
            h->branch_limit = MAG_BRANCH_LIMIT;
            h->branch_count = h->heads[1] ? 2u : h->heads[0] ? 1u : 0u;
            for (u32 i = 0; i < h->branch_count; ++i) {
                h->branches[i].head = h->heads[i];
                h->branches[i].alive = 1;
                strcpy_s(h->branches[i].name, 64, i ? "B (v2)" : "A (v2)");
                strcpy_s(h->branches[i].reason, 128, "Imported v2: fork origin unavailable");
            }
        }
        if (!ok && !op->error[0]) MagWorkerError(op, "ARCHIVE DAMAGED OR INCOMPLETE");
    }
    op->ok = ok;
    InterlockedExchange(&op->progress, 80);
    return 0;
}
static bool MagIndexHistorySlice(MagSaveOperation* op) {
    MagHistory* h = &op->incoming;
    uint64_t limit = op->header.journal_bytes;
    uint64_t begin = op->scan_bytes;
    for (int budget = 0; budget < 512 && op->scan_bytes < limit && op->scan_bytes - begin < 262144; ++budget) {
        h->appending = false;
        if (_fseeki64(h->file, (__int64)op->scan_bytes, SEEK_SET)) return false;
        MagHistoryRecord r;
        if (fread(&r, 1, sizeof(r), h->file) != sizeof(r) || r.magic != 0x4847414D || r.reserved ||
            r.snapshot > MAG_SNAPSHOT_MAX || r.bytes != sizeof(r) + r.snapshot || r.bytes > limit - op->scan_bytes ||
            r.parent > h->count || (!h->count && (r.parent || r.depth || !r.snapshot)) ||
            (!r.parent ? (r.depth != 0 || !r.snapshot) : r.depth != h->index[r.parent - 1].depth + 1))
            return false;
        GameInput input;
        if (!MagUnpackInput(&r.input, &input) || !MagHistoryReserve(h)) return false;
        u8* snapshot = r.snapshot ? malloc(r.snapshot) : NULL;
        if (r.snapshot && (!snapshot || fread(snapshot, 1, r.snapshot, h->file) != r.snapshot)) {
            free(snapshot);
            return false;
        }
        bool valid = r.checksum == MagHistoryChecksum(r, snapshot);
        free(snapshot);
        if (!valid) return false;
        h->index[h->count++] = (MagHistoryIndex){op->scan_bytes, r.parent, r.depth, r.snapshot, 0};
        op->scan_bytes += r.bytes;
    }
    return true;
}
static void MagResetLegacyWindow(void) {
    mag_time_count = mag_time_cursor = mag_time_target = 0;
    mag_time_unrecorded = 0;
    mag_time_other_valid = false;
    mag_time_other_count = mag_time_other_cursor = 0;
    mag_time_is_b = false;
    mag_time_seeking = false;
    mag_time_paused = true;
    mag_time_ready = true;
    mag_time_accumulator = 0;
    mag_time_pending = (GameInput){0};
    mag_difference_dirty = true;
    mag_time_notice = "DISK SNAPSHOT LOADED / F5 RESUME";
    mag_time_base_trace = MagCaptureTrace();
}
static void MagPreferencesLoad(bool loaded); // user_settings.c
static void MagSaveInfoWrite(const char* name); // save_info.c
// Oyuncunun gordugu bildirim (window_save): ileti ve kapanacagi an. Durum degil; play_kit.c MagSaveNoteDraw cizer.
static struct {
    int msg;
    ULONGLONG until;
} mag_save_note;
static void MagSaveNoteSet(int msg) {
    mag_save_note.msg = msg;
    mag_save_note.until = GetTickCount64() + (msg == MSG_SAVED ? 1800 : 4000);
}
static void MagFinishSave(bool success) {
    MagSaveOperation* op = &mag_save_op;
    if (op->mode == 1) MagSaveNoteSet(success ? MSG_SAVED : MSG_SAVE_FAILED);
    if (op->mode == 2 && (!success || op->use_portable)) MagSaveNoteSet(success ? MSG_LOAD_PARTIAL : MSG_LOAD_FAILED);
    if (!success) {
        if (op->swapped) mag_history.branch = op->previous_branch;
        if (op->rollback) {
            MagDiscardNewImages(op->old_images);
            mag_image_count = op->old_images;
            mag_anim_set_count = op->old_animations;
            MagSnapshotCopy(op->rollback, true);
        }
        if (op->error[0])
            MagSaveFail(op->error);
        else if (!mag_save_error[0])
            MagSaveFail("LOAD VALIDATION FAILED - PREVIOUS STATE PRESERVED");
    }
    bool seek = op->mode == 4, updated = op->use_portable;
    int mode = op->mode;
    if (op->candidate.bytes) {
        MagFreeCandidate(&op->candidate);
        op->snapshot = NULL;
    }
    free(op->snapshot);
    free(op->portable);
    free(op->rollback);
    free(op->seek_nodes);
    MagHistoryClose(&op->incoming);
    if (op->mode == 3 && op->journal_path[0]) DeleteFileW(op->journal_path);
    memset(op, 0, sizeof(*op)); /* buyuk yapi: bilesik sabit MSVC ICE veriyordu */
    mag_save_replaying = mag_history_replaying = mag_service_stepping = false;
    if (success && mode == 2) {
        MagTaleLoaded(&mag_tale_before);
        MagPreferencesLoad(true);
        memset(&mag_hud, 0, sizeof(mag_hud)); // can degisimi hasar sayilmaz (comfort.c)
    }
    if (success && mode == 1) MagSaveInfoWrite(mag_v2_name);
    if (success) {
        mag_save_error[0] = 0;
        strcpy_s(mag_save_status, sizeof(mag_save_status),
                 seek        ? "REPLAY POSITION READY / F5 RESUME"
                 : updated   ? "SAVE FROM ANOTHER GAME VERSION: PROGRESS LOADED, ROOM RESTARTED"
                 : mode == 2 ? "SNAPSHOT LOADED / F5 RESUME"
                             : "SAVED / saves FOLDER");
    } else
        strcpy_s(mag_save_status, sizeof(mag_save_status), "SAVE OPERATION FAILED");
}
static bool MagCreateBugTail(MagSaveOperation* op) {
    uint64_t node = mag_history.cursor;
    if (!node) return true;
    uint64_t chain[601];
    size_t count = 0;
    while (node && count < 601) {
        chain[count++] = node;
        if (mag_history.index[node - 1].snapshot) break;
        node = mag_history.index[node - 1].parent;
    }
    if (!count || !mag_history.index[chain[count - 1] - 1].snapshot) return false;
    MagHistory tail = {0};
    if (!MagHistoryOpen(&tail)) return false;
    for (size_t i = count; i > 0; --i) {
        MagHistoryRecord r;
        u8* snapshot = NULL;
        if (!MagHistoryRead(&mag_history, chain[i - 1], &r, &snapshot)) {
            MagHistoryClose(&tail);
            return false;
        }
        r.parent = tail.count;
        r.depth = tail.count;
        r.checksum = MagHistoryChecksum(r, snapshot);
        uint64_t offset = (uint64_t)_ftelli64(tail.file);
        bool ok = MagHistoryReserve(&tail) && fwrite(&r, 1, sizeof(r), tail.file) == sizeof(r) &&
                  (!r.snapshot || fwrite(snapshot, 1, r.snapshot, tail.file) == r.snapshot);
        free(snapshot);
        if (!ok) {
            MagHistoryClose(&tail);
            return false;
        }
        tail.index[tail.count++] = (MagHistoryIndex){offset, r.parent, r.depth, r.snapshot, 0};
    }
    fflush(tail.file);
    _fseeki64(tail.file, 0, SEEK_END);
    op->header.journal_bytes = (uint64_t)_ftelli64(tail.file);
    op->header.cursor = op->header.heads[0] = tail.count;
    op->header.heads[1] = 0;
    op->header.branch = 0;
    memset(op->header.branches, 0, sizeof(op->header.branches));
    op->header.branch_count = 1;
    MagBranch* branch = &op->header.branches[0];
    branch->head = tail.count;
    branch->alive = 1;
    strcpy_s(branch->name, 64, mag_history.branches[mag_history.branch].name);
    strcpy_s(branch->reason, 128, "Bug report: nearby history only");
    wcscpy_s(op->journal_path, 1024, tail.path);
    fclose(tail.file);
    free(tail.index);
    return true;
}
static void MagSaveInfoTake(void); // save_info.c
static void MagBeginSaveRequest(void) {
    MagSaveOperation* op = &mag_save_op;
    op->mode = mag_v2_request;
    mag_v2_request = 0;
    if (op->mode == 2) mag_tale_before = mag_tale, MagPreferencesLoad(false);
    if (op->mode == 1) MagSaveInfoTake();
    if (!MagArchivePath(op->path, mag_v2_name)) {
        MagFinishSave(false);
        return;
    }
    if (op->mode == 1 || op->mode == 3) {
        op->snapshot = MagMakeSnapshot(&op->snapshot_size);
        if (!op->snapshot || (op->mode == 1 && !MagHistoryAnchor(op->snapshot, op->snapshot_size))) {
            MagFinishSave(false);
            return;
        }
        memset(&op->header, 0, sizeof(op->header));
        op->header.magic = 0x4147414D;
        op->header.version = 5;
        size_t portable = 0;
        op->portable = MagPortableWrite(&portable);
        if (!op->portable || portable > MAG_PORTABLE_MAX) {
            MagWorkerError(op, "PORTABLE SAVE TEXT FAILED");
            MagFinishSave(false);
            return;
        }
        op->header.portable_bytes = portable;
        op->header.branch_limit = MAG_BRANCH_LIMIT;
        op->header.snapshot_bytes = op->snapshot_size;
        if (mag_history.file) {
            fflush(mag_history.file);
            mag_history.appending = false;
            _fseeki64(mag_history.file, 0, SEEK_END);
            op->header.journal_bytes = (uint64_t)_ftelli64(mag_history.file);
            op->header.cursor = mag_history.cursor;
            op->header.heads[0] = mag_history.branches[0].head;
            op->header.heads[1] = mag_history.branches[1].head;
            op->header.branch_count = (u32)mag_history.branch_count;
            op->header.branch_limit = (u32)mag_history.branch_limit;
            memcpy(op->header.branches, mag_history.branches, sizeof(op->header.branches));
            op->header.branch = (u32)mag_history.branch;
            wcscpy_s(op->journal_path, 1024, mag_history.path);
            if (op->mode == 3 && !MagCreateBugTail(op)) {
                MagFinishSave(false);
                return;
            }
        }
    }
    op->thread = CreateThread(NULL, 0, MagSaveWorker, op, 0, NULL);
    if (!op->thread) MagFinishSave(false);
}
bool ReplaySeek(i64 step) {
    if (step < 0 || SaveBusy() || !mag_history.file) return false;
    uint64_t node = MagHistoryFind(&mag_history, mag_history.branches[mag_history.branch].head, (uint64_t)step);
    if (!node) return MagSaveFail("REPLAY STEP OUTSIDE BRANCH");
    MagSaveOperation* op = &mag_save_op;
    memset(op, 0, sizeof(*op));
    op->mode = 4;
    op->seek_target = node;
    uint64_t base = node;
    size_t count = 0;
    while (base && !mag_history.index[base - 1].snapshot) {
        ++count;
        base = mag_history.index[base - 1].parent;
    }
    if (!base) {
        MagFinishSave(false);
        return false;
    }
    op->seek_base = base;
    op->seek_count = count;
    op->seek_nodes = calloc(count ? count : 1, sizeof(uint64_t));
    if (!op->seek_nodes) {
        MagFinishSave(false);
        return false;
    }
    for (size_t i = count; i > 0; --i) {
        op->seek_nodes[i - 1] = node;
        node = mag_history.index[node - 1].parent;
    }
    MagHistoryRecord record;
    if (!MagHistoryRead(&mag_history, base, &record, &op->snapshot)) {
        MagFinishSave(false);
        return false;
    }
    op->snapshot_size = record.snapshot;
    op->ok = true;
    mag_save_error[0] = 0;
    return true;
}
bool ReplaySelect(int id) {
    int next = MagBranchIndex(id);
    if (!MagBranchEditable() || next < 0) return MagSaveFail("BRANCH NOT AVAILABLE OR BUSY");
    int previous = mag_history.branch;
    mag_history.branch = next;
    if (!ReplaySeek(ReplayLength())) {
        mag_history.branch = previous;
        return false;
    }
    mag_save_op.swapped = true;
    mag_save_op.previous_branch = previous;
    return true;
}
bool ReplaySwap(void) {
    if (ReplayCount() < 2) return false;
    for (int n = 1; n < mag_history.branch_count; ++n) {
        int next = (mag_history.branch + n) % mag_history.branch_count;
        if (mag_history.branches[next].alive) return ReplaySelect(next + 1);
    }
    return false;
}
static bool MagValidateBranches(MagSaveOperation* op) {
    MagArchiveHeader* a = &op->header;
    MagHistory* h = &op->incoming;
    if (!h->count) return !a->cursor && !a->branch_count && !a->journal_bytes;
    if (!a->branch_count || a->branch >= a->branch_count || !a->cursor || a->cursor > h->count || !a->branches[a->branch].alive)
        return false;
    for (u32 i = 0; i < a->branch_count; ++i) {
        MagBranch* b = &a->branches[i];
        if (b->alive > 1 || b->locked > 1 || b->reserved || !memchr(b->name, 0, 64) || !memchr(b->reason, 0, 128) ||
            b->parent > i)
            return false;
        if (!b->alive) {
            if (b->head) return false;
            continue;
        }
        if (!b->head || b->head > h->count || !MagBranchText(b->name, 64, false) || !MagBranchText(b->reason, 128, true) ||
            b->fork_step > h->index[b->head - 1].depth)
            return false;
        if (b->parent &&
            (!a->branches[b->parent - 1].alive || b->fork_step > h->index[a->branches[b->parent - 1].head - 1].depth))
            return false;
        for (u32 j = 0; j < i; ++j)
            if (a->branches[j].alive && !strcmp(a->branches[j].name, b->name)) return false;
    }
    return MagHistoryFind(h, a->branches[a->branch].head, h->index[a->cursor - 1].depth) == a->cursor;
}
static bool MagKeepRollback(MagSaveOperation* op) {
    op->rollback = malloc(MagSnapshotSize());
    if (!op->rollback) return false;
    MagSnapshotCopy(op->rollback, false);
    op->old_images = mag_image_count;
    op->old_animations = mag_anim_set_count;
    return true;
}
// Guncellenmis oyunda yukleme: ilerleme metinden (save_portable.c), oda yeniden kurulur, gecmis bastan baslar.
static char mag_save_fallback[256]; // son yuklemede anlik goruntu neden kullanilmadi (bos: tam yukleme); testler okur
static void MagLoadPortable(MagSaveOperation* op) {
    int width = mag_view_w, height = mag_view_h;
    if (!op->rollback && !MagKeepRollback(op)) {
        MagFinishSave(false);
        return;
    }
    op->error[0] = 0;
    if (!MagPortableLoad(op->portable, width, height)) {
        MagFinishSave(false);
        return;
    }
    MagHistoryReset();
    MagHistorySetWindow();
    MagResetLegacyWindow();
    MagFinishSave(true);
}
// Kaza kurtarma (recovery.c): ilerleme metninden devam. Metnin sahibi olur; basarisizsa o anki oyun aynen kalir.
static bool MagResumePortable(char* text) {
    MagSaveOperation* op = &mag_save_op;
    if (SaveBusy() || !mag_started) {
        free(text);
        return MagSaveFail("SAVE BUSY OR INVALID NAME / REMEMBER REQUIRED");
    }
    op->mode = 2;
    op->portable = text;
    op->use_portable = true;
    mag_save_error[0] = 0;
    MagLoadPortable(op);
    return !mag_save_error[0];
}
static void MagServiceSave(GameOffscreenBuffer* buffer) {
    (void)buffer;
    MagSaveOperation* op = &mag_save_op;
    if (mag_v2_request && !op->mode) MagBeginSaveRequest();
    if (!op->mode) return;
    if (op->thread) {
        if (WaitForSingleObject(op->thread, 0) != WAIT_OBJECT_0) return;
        CloseHandle(op->thread);
        op->thread = NULL;
        if (!op->ok || op->mode == 1 || op->mode == 3) {
            MagFinishSave(op->ok);
            return;
        }
    }
    if (op->use_portable) {
        MagLoadPortable(op);
        return;
    }
    if (!op->candidate.bytes) {
        op->candidate.bytes = op->snapshot;
        op->candidate.size = op->snapshot_size;
        if (!MagParseSnapshot(&op->candidate) || !MagValidateCandidate(&op->candidate)) {
            // Icerik ayni ama motorun durumu degismis (surum, kapasite, cozunurluk): dosyanin saglamasi tuttu, metin gecerli.
            op->use_portable = op->mode == 2 && op->portable;
            strcpy_s(mag_save_fallback, sizeof(mag_save_fallback), op->use_portable ? mag_save_error : "");
            if (op->use_portable)
                MagLoadPortable(op);
            else
                MagFinishSave(false);
            return;
        }
        if (!MagKeepRollback(op)) {
            MagFinishSave(false);
            return;
        }
    }
    if (op->mode == 2 && op->scan_bytes < op->header.journal_bytes) {
        if (!MagIndexHistorySlice(op)) {
            MagWorkerError(op, "JOURNAL CORRUPT - CURRENT GAME PRESERVED");
            MagFinishSave(false);
        }
        return;
    }
    MagSnapshotHeader* h = (MagSnapshotHeader*)op->candidate.bytes;
    if (op->candidate.next_image < (int)h->image_count || op->candidate.next_animation < (int)h->anim_count) {
        if (!MagCandidateResources(&op->candidate)) {
            MagWorkerError(op, "SAVED RESOURCE CANNOT BE LOADED");
            MagFinishSave(false);
        }
        return;
    }
    if (!op->committed) {
        if (op->mode == 2 && !MagValidateBranches(op)) {
            MagWorkerError(op, "INVALID BRANCH TREE - CURRENT GAME PRESERVED");
            MagFinishSave(false);
            return;
        }
        mag_commit_load = op->mode == 2;
        const bool committed = MagCommitCandidate(&op->candidate);
        mag_commit_load = false;
        if (!committed) {
            MagFinishSave(false);
            return;
        }
        op->committed = true;
    }
    if (op->mode == 4) {
        mag_service_stepping = mag_save_replaying = mag_history_replaying = true;
        for (int budget = 0; budget < 30 && op->seek_position < op->seek_count; ++budget) {
            MagHistoryRecord record;
            u8* snapshot = NULL;
            GameInput input;
            bool ok = MagHistoryRead(&mag_history, op->seek_nodes[op->seek_position], &record, &snapshot);
            free(snapshot);
            if (!ok || !MagUnpackInput(&record.input, &input) || !Engine_Step(&input)) {
                MagFinishSave(false);
                return;
            }
            MagTrace trace = MagCaptureTrace();
            if (MagTraceDigest(&trace) != record.input.trace) {
                MagWorkerError(op, "REPLAY BEHAVIOUR DIFFERED - OLD STATE RESTORED");
                MagFinishSave(false);
                return;
            }
            ++op->seek_position;
        }
        InterlockedExchange(&op->progress, (LONG)(80 + op->seek_position * 20 / (op->seek_count ? op->seek_count : 1)));
        if (op->seek_position < op->seek_count) return;
        mag_history.cursor = op->seek_target;
    } else {
        ++mag_history_epoch;
        MagHistoryClose(&mag_history);
        mag_history = op->incoming;
        op->incoming = (MagHistory){0};
        mag_history.cursor = op->header.cursor;
        mag_history.branch_count = (int)op->header.branch_count;
        mag_history.branch_limit = (int)op->header.branch_limit;
        memcpy(mag_history.branches, op->header.branches, sizeof(mag_history.branches));
        mag_history.branch = (int)op->header.branch;
        if (!mag_history.file) MagHistoryReset();
    }
    MagHistorySetWindow();
    MagResetLegacyWindow();
    MagFinishSave(true);
}
