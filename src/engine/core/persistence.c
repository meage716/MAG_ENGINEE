// Disk: versioned bounded input replay. RAM: full registered rollback snapshot.
#include <windows.h>
#include <stdlib.h>
#include <io.h>
static void MagResetSavedLinks(void);
static bool MagHistoryCheckpoint(bool restore);
static void MagHistoryDisable(void);
static void* mag_user_state;
static int mag_user_bytes;
static bool mag_save_replaying;
static uint64_t mag_session_exe, mag_session_content;
static bool mag_session_fingerprint;
static int mag_save_request;
static int mag_replay_mismatch;
static char mag_save_name[49], mag_save_error[192], mag_save_status[192];
typedef struct {
    void* address;
    size_t bytes;
    const char* name;
} MagStateRegion;
// MAG_REGION_ARRAY: kapasiteli dizi (22.2b); varsayilan statik yedek dizi, kapasite degisince MagRegionsRefresh guncel adresi yazar.
#define MAG_REGION(name) {&(name), sizeof(name), #name},
#define MAG_REGION_ARRAY(name) {name##_fixed, sizeof(name##_fixed), #name},
static MagStateRegion mag_state_regions[] = {
#include "state_regions.inc"
};
#undef MAG_REGION
#undef MAG_REGION_ARRAY
static u8* mag_checkpoint;
static size_t mag_checkpoint_size;
static void* mag_checkpoint_user;
static int mag_checkpoint_user_bytes;
static int mag_checkpoint_images;
static uint64_t mag_checkpoint_content;
static bool MagSaveFail(const char* message) {
    strcpy_s(mag_save_error, sizeof(mag_save_error), message);
    return false;
}
const char* MagSaveError(void) {
    return mag_save_error;
}
const char* SaveStatus(void) {
    return mag_save_status;
}
bool MagRemember(void* state, int bytes) {
    if (!state || bytes < 1 || bytes > 65536) return MagSaveFail("GAME STATE MUST BE 1..65536 BYTES");
    mag_user_state = state;
    mag_user_bytes = bytes;
    MagResetSavedLinks();
    return true;
}
// Bellek ici zaman araci (60 sn pencere) testleri icin: disk gecmisini kapatir.
void MagForgetState(void) {
    mag_user_state = NULL;
    mag_user_bytes = 0;
}
static size_t MagSnapshotSize(void) {
    size_t size = (size_t)mag_user_bytes;
    for (size_t i = 0; i < sizeof(mag_state_regions) / sizeof(mag_state_regions[0]); ++i) size += mag_state_regions[i].bytes;
    return size;
}
static void MagSnapshotCopy(u8* bytes, bool restore) {
    size_t offset = 0;
    for (size_t i = 0; i < sizeof(mag_state_regions) / sizeof(mag_state_regions[0]); ++i) {
        const MagStateRegion* region = &mag_state_regions[i];
        if (restore)
            memcpy(region->address, bytes + offset, region->bytes);
        else
            memcpy(bytes + offset, region->address, region->bytes);
        offset += region->bytes;
    }
    if (restore)
        memcpy(mag_user_state, bytes + offset, (size_t)mag_user_bytes);
    else
        memcpy(bytes + offset, mag_user_state, (size_t)mag_user_bytes);
}
static void MagDiscardNewImages(int old_count) {
    for (int i = old_count; i < mag_image_count; ++i) free(mag_images[i].image.pixels);
}
static bool MagSaveName(const char* name) {
    if (!name || !name[0] || strlen(name) > 48) return false;
    for (const char* p = name; *p; ++p)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-'))
            return false;
    return true;
}
static bool MagQueueSave(int request, const char* name) {
    if (mag_save_replaying) return true; // Recorded save keys have no disk side effects.
    mag_save_error[0] = 0;
    if (SaveBusy() || mag_save_request || !mag_time_ready || !mag_time_enabled || mag_time_seeking || !mag_user_state)
        return MagSaveFail("SAVE NEEDS TIME TOOLS AND REMEMBER - OR BUSY");
    if (request <= 2 && !MagSaveName(name)) return MagSaveFail("SAVE NAME: LETTERS NUMBERS DASH UNDERSCORE");
    if (request == 1 && mag_time_unrecorded > 0) return MagSaveFail("SAVE OUTSIDE 60 SECOND RECORD - NOT SAVED");
    if (name) strcpy_s(mag_save_name, sizeof(mag_save_name), name);
    mag_save_request = request;
    strcpy_s(mag_save_status, sizeof(mag_save_status), "REQUEST QUEUED");
    return true;
}
bool MagExportReplayV1(const char* name) {
    return MagQueueSave(1, name);
}
bool MagImportReplayV1(const char* name) {
    return MagQueueSave(2, name);
}
bool Checkpoint(void) {
    return MagQueueSave(3, NULL);
}
bool RestoreCheckpoint(void) {
    return MagQueueSave(4, NULL);
}
static bool MagExePath(wchar_t* path) {
    DWORD n = MagUserFile(path, 1024);
    return n > 0 && n < 1024;
}
static bool MagSavePath(wchar_t* path, const char* name) {
    if (!MagExePath(path)) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(path, 1024, L"saves")) return false;
    if (!CreateDirectoryW(path, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    wchar_t relative[64];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, relative, 64)) return false;
    return !wcscat_s(path, 1024, L"\\") && !wcscat_s(path, 1024, relative) && !wcscat_s(path, 1024, L".magreplay");
}
static bool MagHashFile(const wchar_t* path, uint64_t* hash) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    u8 bytes[8192];
    size_t n;
    while ((n = fread(bytes, 1, sizeof(bytes), f)) != 0) MagTraceHash(hash, bytes, n);
    bool ok = !ferror(f);
    fclose(f);
    return ok;
}
static int MagPathCompare(const void* a, const void* b) {
    return wcscmp((const wchar_t*)a, (const wchar_t*)b);
}
// Bagli klasor (junction, symlink) izlenmez; bulut klasorundeki (OneDrive) dosyalar baglanti degildir.
static bool MagLinkedEntry(const WIN32_FIND_DATAW* f) {
    return (f->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && IsReparseTagNameSurrogate(f->dwReserved0);
}
static bool MagHashTree(const wchar_t* root, uint64_t* hash, int depth) {
    if (depth > 8) return false;
    wchar_t search[1024];
    if (wcscpy_s(search, 1024, root) || wcscat_s(search, 1024, L"\\*")) return false;
    WIN32_FIND_DATAW found;
    HANDLE scan = FindFirstFileW(search, &found);
    if (scan == INVALID_HANDLE_VALUE) return false;
    int capacity = 256; // 27.3: klasordeki dosya sayisi sinirsiz (eskiden 256'da kayit "FINGERPRINT READ FAILED" veriyordu)
    wchar_t(*names)[260] = malloc((size_t)capacity * sizeof(*names));
    if (!names) {
        FindClose(scan);
        return false;
    }
    int count = 0;
    bool ok = true;
    do {
        if (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L"..")) continue;
        if (MagLinkedEntry(&found)) {
            ok = false;
            break;
        }
        if (count == capacity) {
            void* grown = capacity < (1 << 20) ? realloc(names, (size_t)capacity * 2 * sizeof(*names)) : NULL;
            if (!grown) {
                ok = false;
                break;
            }
            names = grown;
            capacity *= 2;
        }
        wcscpy_s(names[count++], 260, found.cFileName);
    } while (FindNextFileW(scan, &found));
    if (ok && GetLastError() != ERROR_NO_MORE_FILES) ok = false;
    FindClose(scan);
    qsort(names, (size_t)count, sizeof(*names), MagPathCompare);
    for (int i = 0; i < count && ok; ++i) {
        wchar_t path[1024];
        if (wcscpy_s(path, 1024, root) || wcscat_s(path, 1024, L"\\") || wcscat_s(path, 1024, names[i])) {
            ok = false;
            break;
        }
        MagTraceHash(hash, names[i], (wcslen(names[i]) + 1) * sizeof(wchar_t));
        DWORD attr = GetFileAttributesW(path);
        if (attr == INVALID_FILE_ATTRIBUTES) {
            ok = false;
            break;
        }
        bool dir = (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
        MagTraceHash(hash, &dir, sizeof(dir));
        ok = dir ? MagHashTree(path, hash, depth + 1) : MagHashFile(path, hash);
    }
    free(names);
    return ok;
}
// Parmak izi onbellegi (27.3b): her kayit butun data/ klasorunu okuyup ozetliyordu. Artik once ucuz bir imza alinir
// (her dosyanin yolu, boyu ve son yazilma zamani; dosya acilmaz); imza degismediyse onceki ozet kullanilir. Boyu ve zamani
// ayni kalan bir degisiklik gorulmez; oyun sirasinda icerik degistiren arac zaten dosyayi yeniden yazar. Kayit iscisi ve
// ana is parcacigi birlikte cagirabilir: kilitli.
static bool MagStatTree(const wchar_t* root, uint64_t* signature, int depth) {
    if (depth > 8) return false;
    wchar_t search[1024];
    if (wcscpy_s(search, 1024, root) || wcscat_s(search, 1024, L"\\*")) return false;
    WIN32_FIND_DATAW found;
    HANDLE scan = FindFirstFileW(search, &found);
    if (scan == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L"..")) continue;
        wchar_t path[1024];
        if (MagLinkedEntry(&found) || wcscpy_s(path, 1024, root) || wcscat_s(path, 1024, L"\\") ||
            wcscat_s(path, 1024, found.cFileName)) {
            ok = false;
            break;
        }
        uint64_t entry = UINT64_C(14695981039346656037);
        MagTraceHash(&entry, path, wcslen(path) * sizeof(wchar_t));
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ok = MagStatTree(path, signature, depth + 1);
        } else {
            MagTraceHash(&entry, &found.nFileSizeHigh, sizeof(found.nFileSizeHigh));
            MagTraceHash(&entry, &found.nFileSizeLow, sizeof(found.nFileSizeLow));
            MagTraceHash(&entry, &found.ftLastWriteTime, sizeof(found.ftLastWriteTime));
        }
        *signature += entry; // sira bagimsiz
    } while (ok && FindNextFileW(scan, &found));
    if (ok && GetLastError() != ERROR_NO_MORE_FILES) ok = false;
    FindClose(scan);
    return ok;
}
static SRWLOCK mag_fingerprint_lock = SRWLOCK_INIT;
static struct {
    bool valid, exe_valid;
    uint64_t exe_signature, data_signature, exe, content;
    int reads; // tam okuma sayisi (test)
} mag_fingerprint_cache;
// Diskteki motorun ve icerigin ozeti. Icerik oyunun okudugu data/ klasorudur (kayitlarin yazildigi klasor degil: bot iscisi
// ve "ayri pencerede oyna" kayitlari baska yere yazar). Editorde acik projenin data/ klasoru; orada imza yeter (dosyalar
// her duzenlemede okunmaz, onizleme beklemez).
static bool MagFingerprints(uint64_t* exe, uint64_t* content) {
    wchar_t path[1024], data[1024];
    const DWORD n = GetModuleFileNameW(NULL, path, 1024), m = MagExeFile(data, 1024);
    if (!n || n >= 1024 || !m || m >= 1024) return false;
    wchar_t* slash = wcsrchr(data, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcscat_s(data, 1024, L"data")) return false;
    bool project = false;
#ifdef MAG_EDITOR
    if (mag_editor_root[0]) project = !wcscpy_s(data, 1024, mag_editor_root);
#endif
    WIN32_FILE_ATTRIBUTE_DATA info;
    uint64_t exe_signature = 1, data_signature = 1;
    bool stat = GetFileAttributesExW(path, GetFileExInfoStandard, &info) != 0 && MagStatTree(data, &data_signature, 0);
    if (stat) {
        MagTraceHash(&exe_signature, &info.nFileSizeHigh, sizeof(info.nFileSizeHigh));
        MagTraceHash(&exe_signature, &info.nFileSizeLow, sizeof(info.nFileSizeLow));
        MagTraceHash(&exe_signature, &info.ftLastWriteTime, sizeof(info.ftLastWriteTime));
    }
    AcquireSRWLockExclusive(&mag_fingerprint_lock);
    bool ok = true;
    if (!stat || !mag_fingerprint_cache.valid || mag_fingerprint_cache.exe_signature != exe_signature ||
        mag_fingerprint_cache.data_signature != data_signature) {
        uint64_t e = UINT64_C(14695981039346656037), c = e;
        if (stat && mag_fingerprint_cache.exe_valid && mag_fingerprint_cache.exe_signature == exe_signature)
            e = mag_fingerprint_cache.exe;
        else
            ok = MagHashFile(path, &e);
        mag_fingerprint_cache.exe_valid = ok && stat;
        if (project && stat)
            MagTraceHash(&c, &data_signature, sizeof(data_signature));
        else
            ok = ok && MagHashTree(data, &c, 0);
        mag_fingerprint_cache.valid = ok && stat;
        mag_fingerprint_cache.exe_signature = exe_signature;
        mag_fingerprint_cache.data_signature = data_signature;
        mag_fingerprint_cache.exe = e;
        mag_fingerprint_cache.content = c;
        ++mag_fingerprint_cache.reads;
    }
    *exe = mag_fingerprint_cache.exe;
    *content = mag_fingerprint_cache.content;
    ReleaseSRWLockExclusive(&mag_fingerprint_lock);
    return ok;
}
// Kayit ve yukleme isinin karsilastirdigi ozet. Editorde calisan oyunun yukledigi icerik (oturum): onizleme surerken not ya da
// pano yazilmasi kaydi bozmaz; oyun yeni icerikle yeniden kurulunca oturum da degisir.
static bool MagSaveFingerprints(uint64_t* exe, uint64_t* content) {
#ifdef MAG_EDITOR
    if (mag_session_fingerprint) {
        *exe = mag_session_exe;
        *content = mag_session_content;
        return true;
    }
#endif
    return MagFingerprints(exe, content);
}
static void MagPersistenceSession(void) {
    mag_save_error[0] = mag_save_status[0] = 0;
    mag_session_fingerprint = MagFingerprints(&mag_session_exe, &mag_session_content);
}
// Girdi kaydi: butun MagKey tuslari (bit 0..KEY_COUNT-1) ve hata ayiklama tusu (bit 63).
typedef struct {
    uint64_t down, was, pressed, released;
    f32 x, y, px, py;
    u32 flags, story_tagged;
    uint64_t story_choice, trace;
} MagDiskInput;
typedef struct {
    u32 magic, version, width, height, count, cursor, other_count, other_cursor, other_valid, is_b;
    uint64_t exe, content, end_hash, other_hash, checksum;
} MagSaveHeader;
_Static_assert(KEY_COUNT < 63, "input bits");
static void MagPackButton(MagDiskInput* d, const ButtonState* b, int bit) {
    d->down |= (uint64_t)b->is_down << bit;
    d->was |= (uint64_t)b->was_down << bit;
    d->pressed |= (uint64_t)b->pressed << bit;
    d->released |= (uint64_t)b->released << bit;
}
static void MagUnpackButton(const MagDiskInput* d, ButtonState* b, int bit) {
    b->is_down = ((d->down >> bit) & 1) != 0;
    b->was_down = ((d->was >> bit) & 1) != 0;
    b->pressed = ((d->pressed >> bit) & 1) != 0;
    b->released = ((d->released >> bit) & 1) != 0;
}
static MagDiskInput MagPackInput(const GameInput* in) {
    MagDiskInput d;
    memset(&d, 0, sizeof(d));
    for (int k = 0; k < KEY_COUNT; ++k) MagPackButton(&d, &in->keys[k], k);
    MagPackButton(&d, &in->combat_view, 63);
    d.story_tagged = in->story_tagged;
    d.story_choice = in->story_choice;
    d.x = in->mouse_x;
    d.y = in->mouse_y;
    d.px = in->mouse_press_x;
    d.py = in->mouse_press_y;
    d.flags = (u32)in->mouse_inside | ((u32)in->mouse_press_inside << 1) | ((u32)in->focused << 2);
    if (in->move_percent) d.flags |= (in->move_percent & 127) << 8 | (in->move_angle & 511) << 15; // cubukla yurume (Eksikler 19)
    return d;
}
static bool MagUnpackInput(const MagDiskInput* d, GameInput* in) {
    const uint64_t valid = ((UINT64_C(1) << KEY_COUNT) - 1) | (UINT64_C(1) << 63);
    const u32 percent = d->flags >> 8 & 127, angle = d->flags >> 15 & 511;
    if (((d->down | d->was | d->pressed | d->released) & ~valid) || (d->flags & ~(7u | 127u << 8 | 511u << 15)) ||
        percent > 100 || angle > 359 || (angle && !percent) || !isfinite(d->x) || !isfinite(d->y) || !isfinite(d->px) ||
        !isfinite(d->py) || fabsf(d->x) > 1000000 || fabsf(d->y) > 1000000 || fabsf(d->px) > 1000000 || fabsf(d->py) > 1000000)
        return false;
    if (d->story_tagged > 1 || (d->story_choice && !d->story_tagged)) return false;
    *in = (GameInput){0};
    in->story_tagged = d->story_tagged;
    in->story_choice = d->story_choice;
    for (int k = 0; k < KEY_COUNT; ++k) MagUnpackButton(d, &in->keys[k], k);
    MagUnpackButton(d, &in->combat_view, 63);
    in->mouse_x = d->x;
    in->mouse_y = d->y;
    in->mouse_press_x = d->px;
    in->mouse_press_y = d->py;
    in->mouse_inside = (d->flags & 1) != 0;
    in->mouse_press_inside = (d->flags & 2) != 0;
    in->focused = (d->flags & 4) != 0;
    in->move_percent = percent;
    in->move_angle = angle;
    return true;
}
static uint64_t MagTraceDigest(const MagTrace* trace) {
    uint64_t hash = UINT64_C(14695981039346656037);
#define TH(field) MagTraceHash(&hash, &trace->field, sizeof(trace->field))
    TH(flags);
    TH(objects);
    TH(jobs);
    TH(script);
    TH(narrative);
    TH(audio);
    TH(animation);
    TH(ui);
    TH(values);
    TH(game);
    TH(visual);
    TH(story);
    TH(items);
    TH(health);
    TH(x);
    TH(y);
    TH(stage);
    TH(random);
#undef TH
    return hash;
}
static uint64_t MagPayloadHash(MagSaveHeader header, const MagDiskInput* inputs) {
    uint64_t hash = UINT64_C(14695981039346656037);
    header.checksum = 0;
    MagTraceHash(&hash, &header, sizeof(header));
    MagTraceHash(&hash, inputs, (size_t)(header.count + header.other_count) * sizeof(*inputs));
    return hash;
}
static bool MagWriteReplay(void) {
    if (mag_time_unrecorded > 0) return MagSaveFail("RECORD LIMIT - NOT SAVED");
    MagTrace current = MagCaptureTrace();
    if (MagTraceDigest(&current) != MagTraceDigest(mag_time_cursor ? &mag_time_trace[mag_time_cursor - 1] : &mag_time_base_trace))
        return MagSaveFail("STATE CHANGED OUTSIDE RECORDED INPUT - NOT SAVED");
    MagSaveHeader h = {0};
    h.magic = 0x3547414D;
    h.version = 2;
    h.width = (u32)mag_view_w;
    h.height = (u32)mag_view_h;
    h.count = (u32)mag_time_count;
    h.cursor = (u32)mag_time_cursor;
    h.other_valid = mag_time_other_valid;
    h.is_b = mag_time_is_b;
    h.other_count = mag_time_other_valid ? (u32)mag_time_other_count : 0;
    h.other_cursor = mag_time_other_valid ? (u32)mag_time_other_cursor : 0;
    if (!MagSaveFingerprints(&h.exe, &h.content)) return MagSaveFail("CANNOT HASH ENGINE OR DATA");
    if (!mag_session_fingerprint || h.exe != mag_session_exe || h.content != mag_session_content)
        return MagSaveFail("CONTENT CHANGED DURING SESSION - RESTART BEFORE SAVE");
    h.end_hash = h.count ? MagTraceDigest(&mag_time_trace[h.count - 1]) : 0;
    h.other_hash = h.other_count ? MagTraceDigest(&mag_time_other_trace[h.other_count - 1]) : 0;
    size_t count = (size_t)h.count + h.other_count;
    MagDiskInput* inputs = calloc(count ? count : 1, sizeof(*inputs));
    if (!inputs) return MagSaveFail("SAVE MEMORY ALLOCATION FAILED");
    for (u32 i = 0; i < h.count; ++i) {
        inputs[i] = MagPackInput(&mag_time_inputs[i]);
        inputs[i].trace = MagTraceDigest(&mag_time_trace[i]);
    }
    for (u32 i = 0; i < h.other_count; ++i) {
        inputs[h.count + i] = MagPackInput(&mag_time_other_inputs[i]);
        inputs[h.count + i].trace = MagTraceDigest(&mag_time_other_trace[i]);
    }
    h.checksum = MagPayloadHash(h, inputs);
    wchar_t path[1024], temp[1024];
    bool ok = MagSavePath(path, mag_save_name);
    FILE* file = NULL;
    if (ok) ok = !wcscpy_s(temp, 1024, path) && !wcscat_s(temp, 1024, L".tmp") && !_wfopen_s(&file, temp, L"wb") && file;
    if (ok) {
        ok = fwrite(&h, 1, sizeof(h), file) == sizeof(h) && fwrite(inputs, sizeof(*inputs), count, file) == count &&
             fflush(file) == 0;
        if (ok) ok = FlushFileBuffers((HANDLE)_get_osfhandle(_fileno(file))) != 0;
        if (fclose(file)) ok = false;
        if (ok) ok = MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
        if (!ok) DeleteFileW(temp);
    }
    free(inputs);
    return ok || MagSaveFail("SAVE WRITE FAILED - OLD FILE PRESERVED");
}
static bool MagReplayBranch(GameOffscreenBuffer* buffer, const MagDiskInput* disk, u32 count, uint64_t expected) {
    MagTimeBase(buffer);
    mag_time_count = 0;
    mag_time_cursor = 0;
    mag_replay_mismatch = 0;
    for (u32 i = 0; i < count; ++i) {
        GameInput input;
        if (!MagUnpackInput(&disk[i], &input)) return false;
        MagTimeStep(buffer, input);
        if (MagTraceDigest(&mag_time_trace[i]) != disk[i].trace) {
            mag_replay_mismatch = (int)i + 1;
            return false;
        }
    }
    return !count || MagTraceDigest(&mag_time_trace[count - 1]) == expected;
}
static bool MagReadReplay(GameOffscreenBuffer* buffer) {
    wchar_t path[1024];
    FILE* file = NULL;
    MagSaveHeader h;
    if (!MagSavePath(path, mag_save_name) || _wfopen_s(&file, path, L"rb") || !file) return MagSaveFail("SAVE FILE NOT FOUND");
    bool ok = fread(&h, 1, sizeof(h), file) == sizeof(h);
    if (!ok || h.magic != 0x3547414D || h.version != 2 || h.count > MAG_TIME_LIMIT || h.other_count > MAG_TIME_LIMIT ||
        h.cursor > h.count || h.other_cursor > h.other_count || h.other_valid > 1 || h.is_b > 1 ||
        (!h.other_valid && (h.other_count || h.other_cursor || h.is_b)) || h.width != (u32)buffer->width ||
        h.height != (u32)buffer->height) {
        fclose(file);
        return MagSaveFail("SAVE VERSION DIMENSIONS OR COUNTS INVALID");
    }
    size_t count = (size_t)h.count + h.other_count;
    MagDiskInput* disk = calloc(count ? count : 1, sizeof(*disk));
    if (!disk) {
        fclose(file);
        return MagSaveFail("LOAD MEMORY ALLOCATION FAILED");
    }
    ok = fread(disk, sizeof(*disk), count, file) == count && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    GameInput check;
    for (size_t i = 0; i < count && ok; ++i) ok = MagUnpackInput(&disk[i], &check);
    if (!ok || h.checksum != MagPayloadHash(h, disk)) {
        free(disk);
        return MagSaveFail("SAVE DAMAGED - CHECKSUM OR INPUT INVALID");
    }
    uint64_t exe, content;
    if (!MagSaveFingerprints(&exe, &content) || exe != h.exe || content != h.content || !mag_session_fingerprint ||
        content != mag_session_content) {
        free(disk);
        return MagSaveFail("ENGINE OR CONTENT VERSION MISMATCH");
    }
    u8* backup = malloc(MagSnapshotSize());
    if (!backup) {
        free(disk);
        return MagSaveFail("ROLLBACK MEMORY ALLOCATION FAILED");
    }
    MagSnapshotCopy(backup, false);
    void* user = mag_user_state;
    int bytes = mag_user_bytes, images = mag_image_count;
    mag_save_replaying = true;
    if (h.other_valid) {
        ok = MagReplayBranch(buffer, disk + h.count, h.other_count, h.other_hash);
        if (ok) {
            memcpy(mag_time_other_inputs, mag_time_inputs, (size_t)h.other_count * sizeof(GameInput));
            memcpy(mag_time_other_events, mag_time_events, h.other_count);
            memcpy(mag_time_other_trace, mag_time_trace, (size_t)h.other_count * sizeof(MagTrace));
        }
    }
    if (ok) ok = MagReplayBranch(buffer, disk, h.count, h.end_hash);
    if (ok) {
        mag_time_other_valid = h.other_valid != 0;
        mag_time_is_b = h.is_b != 0;
        mag_time_other_count = (int)h.other_count;
        mag_time_other_cursor = (int)h.other_cursor;
        MagTimeSeek(buffer, (int)h.cursor);
        while (mag_time_cursor < mag_time_target) MagTimeStep(buffer, (GameInput){0});
        mag_time_seeking = false;
        mag_time_paused = true;
        mag_time_unrecorded = 0;
        mag_time_accumulator = 0;
        mag_time_pending = (GameInput){0};
        mag_difference_dirty = true;
        ok = mag_user_state == user && mag_user_bytes == bytes;
    }
    mag_save_replaying = false;
    if (!ok) {
        MagDiscardNewImages(images);
        mag_user_state = user;
        mag_user_bytes = bytes;
        MagSnapshotCopy(backup, true);
        sprintf_s(mag_save_error, sizeof(mag_save_error), "REPLAY DIVERGED AT STEP %d - PREVIOUS STATE RESTORED",
                  mag_replay_mismatch);
    }
    free(backup);
    free(disk);
    return ok;
}
static void MagProcessPersistence(GameOffscreenBuffer* buffer) {
    int request = mag_save_request;
    mag_save_request = 0;
    if (!request) return;
    if (!mag_started || !MagBufferValid(buffer)) {
        MagSaveFail("INVALID SAVE FRAME");
        return;
    }
    bool ok = false;
    if (request == 1)
        ok = MagWriteReplay();
    else if (request == 2) {
        ok = MagReadReplay(buffer);
        if (ok) MagHistoryDisable();
    } else if (request == 3) {
        size_t size = MagSnapshotSize();
        u8* snapshot = malloc(size);
        if (snapshot && MagHistoryCheckpoint(false)) {
            MagSnapshotCopy(snapshot, false);
            free(mag_checkpoint);
            mag_checkpoint = snapshot;
            mag_checkpoint_size = size;
            mag_checkpoint_user = mag_user_state;
            mag_checkpoint_user_bytes = mag_user_bytes;
            mag_checkpoint_images = mag_image_count;
            mag_checkpoint_content = mag_session_content;
            ok = true;
        } else {
            free(snapshot);
            MagSaveFail("CHECKPOINT MEMORY ALLOCATION FAILED");
        }
    } else if (request == 4) {
        if (mag_checkpoint && mag_checkpoint_size == MagSnapshotSize() && mag_checkpoint_user == mag_user_state &&
            mag_checkpoint_user_bytes == mag_user_bytes && mag_checkpoint_content == mag_session_content &&
            MagHistoryCheckpoint(true)) {
            MagDiscardNewImages(mag_checkpoint_images);
            MagSnapshotCopy(mag_checkpoint, true);
            mag_time_paused = true;
            mag_time_accumulator = 0;
            ok = true;
        } else
            MagSaveFail("NO COMPATIBLE CHECKPOINT");
    }
    if (ok) {
        strcpy_s(mag_save_status, sizeof(mag_save_status),
                 request == 1   ? "SAVED / saves FOLDER"
                 : request == 2 ? "LOADED / F5 RESUME"
                 : request == 3 ? "CHECKPOINT READY"
                                : "CHECKPOINT RESTORED / F5 RESUME");
    } else
        strcpy_s(mag_save_status, sizeof(mag_save_status), "REQUEST FAILED");
}
