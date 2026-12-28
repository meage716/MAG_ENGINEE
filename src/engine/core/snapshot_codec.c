// Pointer-free, tagged native Windows schema; compatible across exe rebuilds.
#define MAG_SNAPSHOT_MAGIC 0x3253474Du
#define MAG_SNAPSHOT_MAX (64u * 1024u * 1024u) // 27.3: buyuk kapasite (eskiden 8 MiB)
typedef struct {
    const char* name;
    void* address;
    size_t size, element; // element: kapasiteli dizinin oge boyu (0: tek deger). Sema ogeye bakar, kapasiteye degil (27.3)
} MagDiskRegion;
#define MAG_DISK(n) {#n, &n, sizeof(n), 0},
#define MAG_DISK_ARRAY(n) {#n, n##_fixed, sizeof(n##_fixed), sizeof(n##_fixed[0])}, // kapasiteli dizi (22.2b): MagRegionsRefresh
static MagDiskRegion mag_disk_regions[] = {
#include "disk_regions.inc"
};
#undef MAG_DISK
#undef MAG_DISK_ARRAY
#define MAG_DISK_COUNT (sizeof(mag_disk_regions) / sizeof(mag_disk_regions[0]))
typedef struct {
    char name[64];
    uint64_t id;
    void (*action)(void);
} MagSavedAction;
static MagSavedAction mag_saved_actions[128];
static int mag_saved_action_count, mag_user_version = 1;
static char mag_save_identity[64] = "game";
static struct {
    int version;
    bool (*convert)(const void*, int, void*, int);
} mag_migrations[16];
static int mag_migration_count;
static struct {
    size_t offset;
    bool job;
} mag_saved_links[256];
static int mag_saved_link_count;
static void MagResetSavedLinks(void) {
    mag_saved_link_count = 0;
}
static bool MagSaveLink(int* link, bool job) {
    uintptr_t base = (uintptr_t)mag_user_state, ptr = (uintptr_t)link;
    if (!link || ptr < base || ptr - base > (size_t)mag_user_bytes || sizeof(int) > (size_t)mag_user_bytes - (ptr - base))
        return MagSaveFail("SAVE LINK MUST BE INSIDE REMEMBER STATE");
    size_t offset = (size_t)(ptr - base);
    for (int i = 0; i < mag_saved_link_count; ++i)
        if (mag_saved_links[i].offset == offset) return mag_saved_links[i].job == job;
    if (mag_saved_link_count == 256) return false;
    mag_saved_links[mag_saved_link_count].offset = offset;
    mag_saved_links[mag_saved_link_count++].job = job;
    return true;
}
bool MagSaveObject(int* link) {
    return MagSaveLink(link, false);
}
bool MagSaveJob(int* link) {
    return MagSaveLink(link, true);
}
static uint64_t MagNameHash(const char* name) {
    uint64_t h = UINT64_C(14695981039346656037);
    MagTraceHash(&h, name, strlen(name) + 1);
    return h;
}
static uint64_t MagStableAction(void (*action)(void)) {
    for (int i = 0; i < mag_saved_action_count; ++i)
        if (mag_saved_actions[i].action == action) return mag_saved_actions[i].id;
    for (int i = 0; i < mag_event_def_count; ++i)
        if (mag_event_defs[i].action == action) return MagNameHash(mag_event_defs[i].name);
    return (uint64_t)((uintptr_t)action - (uintptr_t)GetModuleHandleW(NULL));
}
bool SaveIdentity(const char* identity) {
    if (!identity || !identity[0] || strlen(identity) >= 64) return MagSaveFail("SAVE ID MUST BE 1..63 CHARACTERS");
    strcpy_s(mag_save_identity, sizeof(mag_save_identity), identity);
    return true;
}
bool MagRememberVersion(void* state, int bytes, int version) {
    if (version < 1 || !MagRemember(state, bytes)) return false;
    mag_user_version = version;
    return true;
}
bool MagSaveAction(const char* name, void (*action)(void)) {
    if (!name || !name[0] || strlen(name) >= 64 || !action) return MagSaveFail("INVALID SAVE ACTION");
    uint64_t id = MagNameHash(name);
    for (int i = 0; i < mag_saved_action_count; ++i) {
        if (mag_saved_actions[i].id == id)
            return !strcmp(name, mag_saved_actions[i].name) && mag_saved_actions[i].action == action;
        if (mag_saved_actions[i].action == action) return MagSaveFail("ACTION ALREADY HAS A SAVE NAME");
    }
    if (mag_saved_action_count == 128) return MagSaveFail("SAVE ACTION CAPACITY 128");
    MagSavedAction* a = &mag_saved_actions[mag_saved_action_count++];
    a->id = id;
    a->action = action;
    strcpy_s(a->name, 64, name);
    return true;
}
bool Migration(int from_version, bool (*convert)(const void*, int, void*, int)) {
    if (from_version < 1 || !convert) return false;
    for (int i = 0; i < mag_migration_count; ++i)
        if (mag_migrations[i].version == from_version) {
            mag_migrations[i].convert = convert;
            return true;
        }
    if (mag_migration_count == 16) return false;
    mag_migrations[mag_migration_count].version = from_version;
    mag_migrations[mag_migration_count++].convert = convert;
    return true;
}
static bool MagEncodeAction(void* field) {
    void (*action)(void) = NULL;
    memcpy(&action, field, sizeof(action));
    uint64_t id = 0;
    if (action) {
        for (int i = 0; i < mag_saved_action_count; ++i)
            if (mag_saved_actions[i].action == action) {
                id = mag_saved_actions[i].id;
                break;
            }
        for (int i = 0; !id && i < mag_event_def_count; ++i)
            if (mag_event_defs[i].action == action) id = MagNameHash(mag_event_defs[i].name);
        if (!id) return MagSaveFail("CALLBACK IS NOT AN EVENT - DEFINE IT WITH EVENT(Name)");
    }
    memcpy(field, &id, sizeof(id));
    return true;
}
static bool MagDecodeAction(void* field) {
    uint64_t id = 0;
    memcpy(&id, field, sizeof(id));
    void (*action)(void) = NULL;
    if (id) {
        for (int i = 0; i < mag_saved_action_count; ++i)
            if (mag_saved_actions[i].id == id) {
                action = mag_saved_actions[i].action;
                break;
            }
        for (int i = 0; !action && i < mag_event_def_count; ++i)
            if (MagNameHash(mag_event_defs[i].name) == id) action = mag_event_defs[i].action;
        if (!action) return MagSaveFail("SAVED EVENT NOT AVAILABLE IN THIS GAME VERSION");
    }
    memcpy(field, &action, sizeof(action));
    return true;
}
// Kayit durum surumu (22.1): disk bolgeleri (ad ve boyut) degisince MAG_STATE_VERSION artar ve yeni semanin parmak izi
// listeye eklenir (tests/state_audit_tests.c denetler, eksikse dogru degeri yazar). Eski surumden goc 23.3'te; simdilik
// farkli surum acik hatayla reddedilir.
#define MAG_STATE_VERSION \
    14 // 14: Eksikler 2 (bayrak/sayac 512, gorev 128, secenek 4096, gezilen oda 256, ses 32, olay bagi 512; surum 13 donusturulur) ve Eksikler 4 (dusme, cukur, kacis, kirilabilir nesne, atlayan dusman, alcak engel) ve Eksikler 5 (noktada efekt, uzayan silah, kirilma animasyonu) ve Eksikler 7 (oynayis sayaclari, ipucu, defter, akilli cevap) // 2: 22.2b ses baglari ve eylem tanimlari ayri bolge; 3: 22.4a gorunum (mag_look); 4: 22.4b parcacik ve gecis (mag_fx); 5: 22.5a isik ve ses (mag_atmos, ajan heard); 6: 22.5b gerilim (mag_tension, ses kazanci ve katmani); 7: 25.3b tilemap hucre degisiklikleri (mag_tile_state); 8: 25.4c nesne donmesi ve aynasi (MagProp); 9: 25.5b durus cesidi, gecis, deri ve takili gorsel (MagAnimPose); 10: 25.4d kamera olcegi (mag_camera_scale/zoom_now/zoom_room); 11: 25.4e ust ve alt duvar (mag_wall_top/bottom); 12: 25.7f ses perdesi, gecikme, konum, vurgu, olcude bekleyen parca (MagVoice, mag_audio.next_music); 13: 27.3 tutamac adimi sabit (MAG_HANDLE_STRIDE), sema kapasiteden bagimsiz (dizilerde oge boyu), betik globalleri 4096, gorsel/animasyon adlari degisken tablo (bicim 4)
static const uint64_t mag_state_schemas[MAG_STATE_VERSION] = {
    UINT64_C(0x59BA6867E8B2C2A1), UINT64_C(0xB4D7C42B94B7D5A5), UINT64_C(0x3E923508F609F701), UINT64_C(0x23D17F48118D66AC),
    UINT64_C(0x63A4198ACBBF6307), UINT64_C(0xDF4E779FB942A1B5), UINT64_C(0x4188DE25A74FC3D2), UINT64_C(0x6D17DD9FE53E31C6),
    UINT64_C(0xE6E057FEDB62C072), UINT64_C(0x206B2A6DEA8A1796), UINT64_C(0x294A29B796F0CF5B), UINT64_C(0x223D3F2C7EB12155),
    UINT64_C(0x8AD5DAF3BE7A5A94), UINT64_C(0xE247BDE32D697989)};
typedef struct {
    u32 magic, format, bytes, regions, user_bytes, user_version, image_count, anim_count, width, height, state_version, reserved;
    uint64_t schema, content, checksum, tick;
    char identity[64];
} MagSnapshotHeader;
// Bicim 4 (27.3): basliktan sonra image_count + anim_count adet 256 baytlik ad gelir (eskiden basligin icinde 32 + 8
// sabit yer vardi; 32'den fazla gorsel yuklu oyunda kayit bozuluyordu). Sonra bolgeler.
enum { MAG_SNAPSHOT_FORMAT = 4 };
static char* MagSnapshotImageName(MagSnapshotHeader* h, u32 i) {
    return (char*)(h + 1) + (size_t)i * 256;
}
static char* MagSnapshotAnimName(MagSnapshotHeader* h, u32 i) {
    return (char*)(h + 1) + ((size_t)h->image_count + i) * 256;
}
static size_t MagSnapshotHeaderBytes(u32 images, u32 animations) {
    return (sizeof(MagSnapshotHeader) + ((size_t)images + animations) * 256 + 7) & ~(size_t)7;
}
typedef struct {
    uint64_t name;
    u32 bytes, reserved;
} MagRegionHeader;
typedef struct {
    u8* bytes;
    size_t size;
    void* fields[MAG_DISK_COUNT];
    u8* user;
    int *images, *animations, next_image, next_animation; // kayittaki sira -> yuklenen kimlik (MagParseSnapshot ayirir)
    void* grown[MAG_DISK_COUNT]; // daha kucuk kapasiteyle alinmis dizi: bugunku boya buyutulmus kopya (27.3)
    bool parsed, validated;
} MagCandidate;
static size_t MagAlign8(size_t n) {
    return (n + 7) & ~(size_t)7;
}
static uint64_t MagDiskSchema(void) {
    uint64_t h = 2;
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        uint64_t id = MagNameHash(mag_disk_regions[i].name),
                 size = mag_disk_regions[i].element ? mag_disk_regions[i].element : mag_disk_regions[i].size;
        MagTraceHash(&h, &id, 8);
        MagTraceHash(&h, &size, 8);
    }
    return h;
}
static uint64_t MagSnapshotHash(u8* data, size_t size) {
    MagSnapshotHeader* h = (MagSnapshotHeader*)data;
    uint64_t previous = h->checksum;
    h->checksum = 0;
    uint64_t hash = UINT64_C(14695981039346656037);
    MagTraceHash(&hash, data, size);
    h->checksum = previous;
    return hash;
}
static void* MagCandidateField(const MagCandidate* c, const char* name) {
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i)
        if (!strcmp(mag_disk_regions[i].name, name)) return c->fields[i];
    return NULL;
}
static bool MagActionsInField(const char* name, void* data, bool decode) {
    bool (*convert)(void*) = decode ? MagDecodeAction : MagEncodeAction;
    if (!strcmp(name, "mag_room_current") || !strcmp(name, "mag_room_pending") || !strcmp(name, "mag_travel_from"))
        return convert(data);
    if (!strcmp(name, "mag_jobs")) {
        MagJob* jobs = data;
        for (int i = 0; i < MAG_JOB_LIMIT; ++i) {
            if (!jobs[i].active) {
                MAG_CLEAR(jobs[i]);
                continue;
            }
            if (!convert(&jobs[i].action)) return false;
        }
    }
    if (!strcmp(name, "mag_bindings")) {
        MagBinding* bindings = data;
        for (int i = 0; i < MAG_BINDING_LIMIT; ++i) {
            if (!bindings[i].active) {
                MAG_CLEAR(bindings[i]);
                continue;
            }
            if (!convert(&bindings[i].action)) return false;
        }
    }
    if (!strcmp(name, "mag_doors")) {
        MagDoor* doors = data;
        for (int i = 0; i < MAG_PROP_LIMIT; ++i) {
            if (!doors[i].active) {
                MAG_CLEAR(doors[i]);
                continue;
            }
            if (!convert(&doors[i].target)) return false;
        }
    }
    return true;
}
static u8* MagMakeSnapshot(size_t* out_size) {
    if (!mag_user_state || mag_user_bytes < 1) {
        MagSaveFail("REMEMBER GAME STATE BEFORE SAVING");
        return NULL;
    }
    size_t size = MagSnapshotHeaderBytes((u32)mag_image_count, (u32)mag_anim_set_count);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) size += sizeof(MagRegionHeader) + MagAlign8(mag_disk_regions[i].size);
    size += (size_t)mag_user_bytes;
    if (size > MAG_SNAPSHOT_MAX) return NULL;
    u8* data = calloc(1, size);
    if (!data) return NULL;
    MagSnapshotHeader* h = (MagSnapshotHeader*)data;
    h->magic = MAG_SNAPSHOT_MAGIC;
    h->format = MAG_SNAPSHOT_FORMAT;
    h->state_version = MAG_STATE_VERSION;
    h->bytes = (u32)size;
    h->regions = (u32)MAG_DISK_COUNT;
    h->user_bytes = (u32)mag_user_bytes;
    h->user_version = (u32)mag_user_version;
    h->schema = MagDiskSchema();
    h->content = mag_session_content;
    h->tick = mag_sim_tick;
    h->width = (u32)mag_view_w;
    h->height = (u32)mag_view_h;
    h->image_count = (u32)mag_image_count;
    h->anim_count = (u32)mag_anim_set_count;
    strcpy_s(h->identity, 64, mag_save_identity);
    for (int i = 0; i < mag_image_count; ++i)
        if (mag_images[i].image.pixels && mag_images[i].name[0] != '#') // uretilen gorsel (golge, kayit resmi): dosyasi yok
            strcpy_s(MagSnapshotImageName(h, (u32)i), 256, mag_images[i].name);
    for (int i = 0; i < mag_anim_set_count; ++i) strcpy_s(MagSnapshotAnimName(h, (u32)i), 256, mag_anim_sets[i].file);
    size_t offset = MagSnapshotHeaderBytes(h->image_count, h->anim_count);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        MagRegionHeader* r = (MagRegionHeader*)(data + offset);
        r->name = MagNameHash(mag_disk_regions[i].name);
        r->bytes = (u32)mag_disk_regions[i].size;
        r->reserved = (u32)mag_disk_regions[i].element; // oge boyu (23.3 gocu; tek deger 0)
        offset += sizeof(*r);
        memcpy(data + offset, mag_disk_regions[i].address, r->bytes);
        if (!MagActionsInField(mag_disk_regions[i].name, data + offset, false)) {
            free(data);
            return NULL;
        }
        offset += MagAlign8(r->bytes);
    }
    memcpy(data + offset, mag_user_state, (size_t)mag_user_bytes);
    h->checksum = MagSnapshotHash(data, size);
    *out_size = size;
    return data;
}
// Surum 14'ten onceki bolgeler (Eksikler 2: anlati, bayrak, harita ve ses sinirlari buyudu). Buyuyen dizi yapinin ortasinda
// oldugu icin sondan ekleme kurali yetmez: eski yapi alan alan yenisine tasinir. Bolge boyu esitse calisir.
typedef struct {
    int enabled, dialogue, node, page, focus, why, why_page;
    uint64_t fingerprint;
    MnQuestState quests[32];
    unsigned char used[256];
    MnChange log[MN_LOG];
    int log_count, log_cursor;
    MnDecision decisions[MN_LOG];
    int decision_count, decision_cursor;
} MnState13;
typedef struct {
    bool flags[64];
    i64 values[64];
} MagGameState13;
typedef struct {
    MagVoice voices[16];
    uint64_t serial;
    int gain[4], target[4], fade[4];
    char next_music[256];
} MagAudioState13;
enum { MAG_KIT_ROOMS13 = 64 };
static void MagUpgradeNarrative13(void* to, const void* from) {
    static MnState13 old;
    MnState* s = to;
    memcpy(&old, from, sizeof(old));
    s->enabled = old.enabled, s->dialogue = old.dialogue, s->node = old.node, s->page = old.page, s->focus = old.focus;
    s->why = old.why, s->why_page = old.why_page, s->fingerprint = old.fingerprint;
    memcpy(s->quests, old.quests, sizeof(old.quests));
    memcpy(s->used, old.used, sizeof(old.used));
    memcpy(s->log, old.log, sizeof(old.log));
    memcpy(s->decisions, old.decisions, sizeof(old.decisions));
    s->log_count = old.log_count, s->log_cursor = old.log_cursor;
    s->decision_count = old.decision_count, s->decision_cursor = old.decision_cursor;
}
static void MagUpgradeValues13(void* to, const void* from) {
    MagGameState13 old;
    MagGameState* s = to;
    memcpy(&old, from, sizeof(old));
    memcpy(s->flags, old.flags, sizeof(old.flags));
    memcpy(s->values, old.values, sizeof(old.values));
}
static void MagUpgradeAudio13(void* to, const void* from) {
    static MagAudioState13 old;
    MagAudioState* s = to;
    memcpy(&old, from, sizeof(old));
    memcpy(s->voices, old.voices, sizeof(old.voices));
    s->serial = old.serial;
    memcpy(s->gain, old.gain, sizeof(old.gain));
    memcpy(s->target, old.target, sizeof(old.target));
    memcpy(s->fade, old.fade, sizeof(old.fade));
    memcpy(s->next_music, old.next_music, sizeof(old.next_music));
}
static void MagUpgradeKit13(void* to, const void* from) { // visited ilk alan; kalan alanlar oldugu gibi kayar
    const size_t tail = offsetof(MagKitState, at_save);
    memcpy(to, from, MAG_KIT_ROOMS13);
    memcpy((u8*)to + tail, (const u8*)from + MAG_KIT_ROOMS13, sizeof(MagKitState) - tail);
}
_Static_assert((MAG_KIT_ROOMS - MAG_KIT_ROOMS13) % 8 == 0, "MagKitState hizasi v13 ile ayni kalir");
enum { MAG_EMITTERS13 = 16, MAG_LIGHTS13 = 16 }; // iki dizi de yapinin ilk alani: yeni yerler bos, kalan alanlar oldugu gibi
static void MagUpgradeFx13(void* to, const void* from) {
    const size_t head = sizeof(MagEmitter) * MAG_EMITTERS13, tail = offsetof(MagFxState, transition);
    memcpy(to, from, head);
    memcpy((u8*)to + tail, (const u8*)from + head, sizeof(MagFxState) - tail);
}
static void MagUpgradeAtmos13(void* to, const void* from) {
    const size_t head = sizeof(MagLight) * MAG_LIGHTS13, tail = offsetof(MagAtmosState, noises);
    memcpy(to, from, head);
    memcpy((u8*)to + tail, (const u8*)from + head, sizeof(MagAtmosState) - tail);
}
typedef struct {
    const char* region;
    u32 bytes;
    void (*convert)(void* to, const void* from);
} MagRegionUpgrade;
static const MagRegionUpgrade mag_region_upgrades13[] = {
    {"mag_narrative", sizeof(MnState13), MagUpgradeNarrative13},
    {"mag_game_state", sizeof(MagGameState13), MagUpgradeValues13},
    {"mag_audio", sizeof(MagAudioState13), MagUpgradeAudio13},
    {"mag_kit", sizeof(MagKitState) - (MAG_KIT_ROOMS - MAG_KIT_ROOMS13), MagUpgradeKit13},
    {"mag_fx", sizeof(MagFxState) - (MAG_EMITTERS - MAG_EMITTERS13) * sizeof(MagEmitter), MagUpgradeFx13},
    {"mag_atmos", sizeof(MagAtmosState) - (MAG_LIGHTS - MAG_LIGHTS13) * sizeof(MagLight), MagUpgradeAtmos13},
};
static bool MagParseSnapshot(MagCandidate* c) {
    if (c->size < sizeof(MagSnapshotHeader) || c->size > MAG_SNAPSHOT_MAX) return MagSaveFail("SNAPSHOT SIZE INVALID");
    MagSnapshotHeader* h = (MagSnapshotHeader*)c->bytes;
    if (h->magic != MAG_SNAPSHOT_MAGIC || h->format != MAG_SNAPSHOT_FORMAT)
        return MagSaveFail("SAVE FROM AN ENGINE BEFORE 27.3 (SNAPSHOT FORMAT) - START A NEW GAME");
    if (h->state_version > MAG_STATE_VERSION || h->state_version < 13 || h->reserved) {
        static char text[160];
        sprintf_s(text, sizeof(text), "SAVE STATE VERSION %u, ENGINE %u - %s", h->state_version, (unsigned)MAG_STATE_VERSION,
                  h->state_version > MAG_STATE_VERSION ? "SAVE FROM A NEWER ENGINE" : "TOO OLD, START A NEW GAME");
        return MagSaveFail(text);
    }
    if (h->bytes != c->size || h->user_bytes > 65536 || !h->user_bytes || !h->user_version || h->image_count > MAG_IMAGE_LIMIT ||
        h->anim_count > MAG_ANIM_SET_LIMIT || c->size < MagSnapshotHeaderBytes(h->image_count, h->anim_count) ||
        h->width != (u32)mag_view_w || h->height != (u32)mag_view_h || !memchr(h->identity, 0, 64) ||
        strcmp(h->identity, mag_save_identity))
        return MagSaveFail("SNAPSHOT GAME SCHEMA OR RESOLUTION INCOMPATIBLE");
    if (h->checksum != MagSnapshotHash(c->bytes, c->size)) return MagSaveFail("SNAPSHOT CHECKSUM FAILED");
    if (h->content != mag_session_content) return MagSaveFail("CONTENT INCOMPATIBLE - START MATCHING PROJECT DATA");
    for (u32 i = 0; i < h->image_count; ++i)
        if (!memchr(MagSnapshotImageName(h, i), 0, 256)) return false;
    for (u32 i = 0; i < h->anim_count; ++i)
        if (!memchr(MagSnapshotAnimName(h, i), 0, 256)) return false;
    c->images = calloc(h->image_count + 1, sizeof(int));
    c->animations = calloc(h->anim_count + 1, sizeof(int));
    if (!c->images || !c->animations) return MagSaveFail("SNAPSHOT MEMORY FAILED");
    // Kayit gocu (23.3): kayittaki bolgeler adla eslenir (sira ve sayi serbest). Kayitta olmayan yeni bolge sifirla baslar,
    // motorda olmayan eski bolge yok sayilir, kapasiteli dizi sayisi buyur, yapinin sonuna eklenen alanlar sifirla dolar
    // (dizilerde oge oge; oge boyu bolge basligindadir). Kuculen yapi ve buyuk kapasite acik hatayla reddedilir.
    size_t offset = MagSnapshotHeaderBytes(h->image_count, h->anim_count);
    static const MagRegionHeader* saved[512];
    static size_t saved_at[512];
    if (h->regions > 512) return MagSaveFail("SNAPSHOT REGION INVALID");
    for (u32 k = 0; k < h->regions; ++k) {
        if (offset + sizeof(MagRegionHeader) > c->size) return MagSaveFail("SNAPSHOT REGION INVALID");
        saved[k] = (const MagRegionHeader*)(c->bytes + offset);
        offset += sizeof(MagRegionHeader);
        if (offset + MagAlign8(saved[k]->bytes) > c->size) return MagSaveFail("SNAPSHOT REGION INVALID");
        saved_at[k] = offset;
        offset += MagAlign8(saved[k]->bytes);
    }
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        const MagDiskRegion* region = &mag_disk_regions[i];
        uint64_t name = MagNameHash(region->name);
        int found = -1;
        for (u32 k = 0; k < h->regions && found < 0; ++k)
            if (saved[k]->name == name) found = (int)k;
        if (found < 0) { // yeni durum: varsayilan (sifir)
            c->grown[i] = calloc(1, region->size);
            if (!c->grown[i]) return MagSaveFail("SNAPSHOT MEMORY FAILED");
            c->fields[i] = c->grown[i];
            continue;
        }
        const MagRegionHeader* r = saved[found];
        const u8* data = c->bytes + saved_at[found];
        c->fields[i] = (void*)data;
        if (h->state_version == 13) {
            const MagRegionUpgrade* up = NULL;
            for (size_t k = 0; k < sizeof(mag_region_upgrades13) / sizeof(mag_region_upgrades13[0]); ++k)
                if (!strcmp(mag_region_upgrades13[k].region, region->name) && mag_region_upgrades13[k].bytes == r->bytes)
                    up = &mag_region_upgrades13[k];
            if (up) {
                c->grown[i] = calloc(1, region->size);
                if (!c->grown[i]) return MagSaveFail("SNAPSHOT MEMORY FAILED");
                up->convert(c->grown[i], data);
                c->fields[i] = c->grown[i];
                continue;
            }
        }
        if (r->bytes == region->size && (!r->reserved || !region->element || r->reserved == region->element)) continue;
        size_t old_elem = region->element ? (r->reserved ? r->reserved : region->element) : 0;
        static char text[200];
        if (region->element && old_elem && r->bytes % old_elem == 0) {
            size_t count = r->bytes / old_elem, room = region->size / region->element;
            if (count > room) {
                sprintf_s(text, sizeof(text), "SAVE NEEDS A LARGER CAPACITY (%s: %u, NOW %u) - RAISE 'capacity' IN project.mag",
                          region->name + 4, (unsigned)count, (unsigned)room);
                return MagSaveFail(text);
            }
            if (old_elem > region->element) {
                sprintf_s(text, sizeof(text), "SAVE MIGRATION: %s ELEMENT SHRANK (%u > %u BYTES) - START A NEW GAME",
                          region->name, (unsigned)old_elem, (unsigned)region->element);
                return MagSaveFail(text);
            }
            c->grown[i] = calloc(1, region->size);
            if (!c->grown[i]) return MagSaveFail("SNAPSHOT MEMORY FAILED");
            for (size_t k = 0; k < count; ++k) memcpy((u8*)c->grown[i] + k * region->element, data + k * old_elem, old_elem);
            c->fields[i] = c->grown[i];
        } else if (!region->element && r->bytes < region->size) { // yapinin sonuna alan eklendi
            c->grown[i] = calloc(1, region->size);
            if (!c->grown[i]) return MagSaveFail("SNAPSHOT MEMORY FAILED");
            memcpy(c->grown[i], data, r->bytes);
            c->fields[i] = c->grown[i];
        } else {
            sprintf_s(text, sizeof(text), "SAVE MIGRATION: %s CHANGED (%u -> %u BYTES) - START A NEW GAME", region->name,
                      (unsigned)r->bytes, (unsigned)region->size);
            return MagSaveFail(text);
        }
    }
    if (offset + h->user_bytes != c->size) return false;
    c->user = c->bytes + offset;
    if (h->user_version != (u32)mag_user_version || h->user_bytes != (u32)mag_user_bytes) {
        bool converted = false;
        u8 next[65536] = {0};
        for (int i = 0; i < mag_migration_count; ++i)
            if (mag_migrations[i].version == (int)h->user_version) {
                converted = mag_migrations[i].convert(c->user, (int)h->user_bytes, next, mag_user_bytes);
                break;
            }
        if (!converted) return MagSaveFail("GAME STATE VERSION NEEDS SaveMigration");
        // Separate allocation follows the original payload; field addresses remain stable.
        u8* copy = malloc((size_t)mag_user_bytes);
        if (!copy) return false;
        memcpy(copy, next, (size_t)mag_user_bytes);
        c->user = copy;
    }
    c->parsed = true;
    return true;
}
static void MagFreeCandidate(MagCandidate* c) {
    if (c->user && c->bytes && ((uintptr_t)c->user < (uintptr_t)c->bytes || (uintptr_t)c->user >= (uintptr_t)c->bytes + c->size))
        free(c->user);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) free(c->grown[i]);
    free(c->images);
    free(c->animations);
    free(c->bytes);
    *c = (MagCandidate){0};
}
#define CF(c, n, t) (*(t*)MagCandidateField(c, #n))
static bool MagBoolAt(const void* p) {
    return *(const u8*)p <= 1;
}
static bool MagFinite(f32 f) {
    return isfinite(f) && fabsf(f) <= 1.0e9f;
}
static bool MagValidPose(const MagAnimPose* p, int sets) {
    enum { CLIPS = MAG_ANIM_COUNT + MAG_ANIM_CUSTOM }; // ozel klipler de (Kate'in vuruslari; eskiden yalniz durumlar)
    return MagBoolAt(&p->enabled) && MagBoolAt(&p->manual) && MagBoolAt(&p->done) && p->queued >= -1 && p->queued < CLIPS &&
           p->forced >= 0 && p->forced < CLIPS && p->observed_state >= -1 && p->observed_state < CLIPS &&
           p->observed_frame >= -1 && p->observed_frame < 64 && p->cycles >= 0 && p->cycles < 1000000 && p->observed_cycle >= 0 &&
           p->observed_cycle < 1000000 && p->variant >= 0 && p->variant <= 16 && p->from_variant >= 0 && p->from_variant <= 16 &&
           p->from_state >= -1 && p->from_state < CLIPS && p->attach >= 0 && p->attach <= MAG_CONTENT_LIMIT &&
           memchr(p->reserved_skin, 0, sizeof(p->reserved_skin)) && MagFinite(p->blend) && MagFinite(p->from_time) &&
           MagFinite(p->grip_x) && MagFinite(p->grip_y) &&
           (!p->enabled ||
            (p->set >= 0 && p->set < sets && p->state >= -1 && p->state < CLIPS && p->frame >= 0 && p->frame < 64 &&
             p->direction >= 0 && p->direction < 8 && MagFinite(p->time) && MagFinite(p->last_x) && MagFinite(p->last_y)));
}
// Mesajsiz ret kalmasin: hangi denetimin tutmadigi satir numarasiyla gorunur (alt denetimin kendi metni varsa o kalir).
static bool MagSaveInvalid(int line) {
    char text[64];
    if (mag_save_error[0]) return false;
    sprintf_s(text, sizeof(text), "INVALID SAVED STATE (snapshot_codec.c:%d)", line);
    return MagSaveFail(text);
}
static bool MagValidateCandidate(MagCandidate* c) {
    MagSnapshotHeader* h = (MagSnapshotHeader*)c->bytes;
#define RANGE(n, lo, hi) \
    do { \
        int v = CF(c, n, int); \
        if (v < (lo) || v > (hi)) return MagSaveFail("INVALID " #n); \
    } while (0)
    RANGE(mag_prop_count, 0, MAG_PROP_LIMIT);
    RANGE(mag_layout_count, 0, MAG_LAYOUT_LIMIT);
    RANGE(mag_item_count, 0, MAG_ITEM_LIMIT);
    RANGE(mag_mini, -1, MAG_MINI_LIMIT - 1);
    RANGE(mag_inventory_page, 0, MAG_ITEM_LIMIT / 8);
    RANGE(mag_inventory_selected, -1, MAG_ITEM_LIMIT - 1);
    RANGE(mag_draw_count, 0, 512);
    RANGE(mag_enemy_count, 0, MAG_ENEMY_LIMIT);
    RANGE(mag_navigation_cursor, 0, MAG_PROP_LIMIT - 1);
    RANGE(mag_direction, 0, 3);
    RANGE(mag_attack_direction, 0, 3);
    RANGE(mag_weapon, 0, 4);
    RANGE(mag_hit_feel, 0, 3);
    RANGE(mag_frame_w, 1, 10000);
    RANGE(mag_frame_h, 1, 10000);
    RANGE(mag_pixel_scale, 1, 64);
    RANGE(mag_world_w, 1, 100000);
    RANGE(mag_world_h, 1, 100000);
    RANGE(mag_fade_phase, 0, 2);
    RANGE(mag_attack_button, 0, KEY_COUNT - 1);
    RANGE(mag_dodge_button, 0, KEY_COUNT - 1);
    RANGE(mag_view_w, mag_view_w, mag_view_w);
    RANGE(mag_view_h, mag_view_h, mag_view_h);
    RANGE(mag_health, 0, 1000000);
    RANGE(mag_max_health, 0, 1000000);
    RANGE(mag_max_stamina, 0, 1000000);
    RANGE(mag_attack_power, 0, 1000000);
    RANGE(mag_swing_hit_count, 0, MAG_PROP_LIMIT);
    RANGE(mag_mini_cursor, 0, 3);
    RANGE(mag_mini_tries, 0, 1000000);
#undef RANGE
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) {
        const char* n = mag_disk_regions[i].name;
        size_t size = mag_disk_regions[i].size;
        u8* p = c->fields[i];
        if (size == sizeof(bool) && !MagBoolAt(p)) return MagSaveFail("INVALID BOOLEAN STATE");
        if ((strstr(n, "error") || !strcmp(n, "mag_dialog") || !strncmp(n, "mag_ui_", 7)) && size > 4 && !memchr(p, 0, size))
            return MagSaveFail("UNTERMINATED STATE TEXT");
    }
#define MAG_FLOAT(n) \
    if (!MagFinite(CF(c, n, f32))) return MagSaveFail("NONFINITE " #n);
#include "disk_floats.inc"
#undef MAG_FLOAT
    const char* arrays[] = {"mag_collision_groups", "mag_swing_hits"};
    const size_t counts[] = {64, (size_t)MAG_PROP_LIMIT};
    for (int a = 0; a < 2; ++a) {
        u8* b = MagCandidateField(c, arrays[a]);
        for (size_t i = 0; i < counts[a]; ++i)
            if (b[i] > 1) return MagSaveInvalid(__LINE__);
    }
    char(*layout_names)[32] = MagCandidateField(c, "mag_layout_names");
    for (int i = 0; i < CF(c, mag_layout_count, int); ++i)
        if (!memchr(layout_names[i], 0, 32)) return MagSaveInvalid(__LINE__);
    if (CF(c, mag_game_ticks, uint64_t) > (uint64_t)(INT64_MAX / 1000) * 60 ||
        CF(c, mag_visual_ticks, uint64_t) > (uint64_t)(INT64_MAX / 1000) * 60)
        return MagSaveInvalid(__LINE__);
    StoryState* story = MagCandidateField(c, "mag_story");
    if (story->time_ms < 0 || !story->stage_id) return MagSaveInvalid(__LINE__);
    MagPlayer* player = MagCandidateField(c, "mag_player");
    if (!MagBoolAt(&player->grounded) || !MagBoolAt(&player->walk) || !MagBoolAt(&player->run) || !MagBoolAt(&player->jump) ||
        !MagFinite(player->walk_speed) || !MagFinite(player->run_speed) || !MagFinite(player->jump_height) ||
        !MagFinite(player->ground))
        return MagSaveInvalid(__LINE__);
    if (!MagBoolAt(&player->active) || !MagFinite(player->x) || !MagFinite(player->y) || !MagFinite(player->vy) ||
        player->width <= 0 || player->height <= 0 || !MagFinite(player->width) || !MagFinite(player->height))
        return MagSaveFail("INVALID PLAYER STATE");
    MagGameState* gs = MagCandidateField(c, "mag_game_state");
    for (int i = 0; i < MAG_STATE_LIMIT; ++i)
        if (!MagBoolAt(&gs->flags[i])) return MagSaveInvalid(__LINE__);
    int* amounts = MagCandidateField(c, "mag_item_amounts");
    MagItem* items = MagCandidateField(c, "mag_items");
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i) {
        if (amounts[i] < 0 || amounts[i] > 999 || !MagBoolAt(&items[i].defined)) return MagSaveInvalid(__LINE__);
        if (items[i].defined && (items[i].group < 0 || items[i].group > 3 || !memchr(items[i].name, 0, 25)))
            return MagSaveInvalid(__LINE__);
        if (items[i].heal < 0 || items[i].heal > 1000000 || items[i].weapon < -1 || items[i].weapon > 4 ||
            !MagBoolAt(&items[i].keep))
            return MagSaveInvalid(__LINE__);
        for (int r = 0; r < 4; ++r)
            if (!memchr(items[i].reserved_description[r], 0, 25)) return MagSaveInvalid(__LINE__);
    }
    MagObjectState* objects = MagCandidateField(c, "mag_objects");
    MagProp* props = MagCandidateField(c, "mag_props");
    MagDoor* doors = MagCandidateField(c, "mag_doors");
    for (int i = 0; i < MAG_PROP_LIMIT; ++i) {
        MagObjectState* o = &objects[i];
        MagProp* p = &props[i];
        if (!MagBoolAt(&o->active) || !MagBoolAt(&o->hidden) || !MagBoolAt(&o->trigger) || !MagBoolAt(&o->actor) ||
            !MagBoolAt(&o->moving) || !MagBoolAt(&o->arrived) || !MagBoolAt(&o->inside) || !MagBoolAt(&o->entered) ||
            !MagBoolAt(&o->exited) || !MagBoolAt(&o->parked) || !MagBoolAt(&o->returning) || (o->active && o->parked))
            return MagSaveInvalid(__LINE__);
        if (!o->active && !o->parked) continue;
        if (i >= CF(c, mag_prop_count, int) || o->handle < 0 || o->handle % MAG_HANDLE_STRIDE != i || o->group < 0 ||
            o->group > 7 || o->direction < 0 || o->direction > 3 || !MagFinite(p->x) || !MagFinite(p->y) || !MagFinite(p->w) ||
            !MagFinite(p->d) || !MagFinite(p->height) || !MagFinite(p->scale) || p->w < 0 || p->d < 0 || p->scale < 0.25f ||
            p->scale > 8 || !MagFinite(o->speed) || !MagFinite(o->target_x) || !MagFinite(o->target_y) || !MagFinite(o->lifetime))
            return MagSaveFail("INVALID OBJECT STATE");
        if (!MagBoolAt(&doors[i].active) ||
            (doors[i].active && (doors[i].side < 0 || doors[i].side > 3 || !MagFinite(doors[i].offset))))
            return MagSaveInvalid(__LINE__);
    }
    const MagArenaState* arena = MagCandidateField(c, "mag_boss_arena"); // Eksikler 16
    if (!MagBoolAt(&arena->engaged) || !MagBoolAt(&arena->over)) return MagSaveInvalid(__LINE__);
    const MagCrossing* crossing = MagCandidateField(c, "mag_crossing");
    if (!MagBoolAt(&crossing->pending) || !MagFinite(crossing->x) || !MagFinite(crossing->y) || crossing->direction < 0 ||
        crossing->direction > 3)
        return MagSaveInvalid(__LINE__);
    const MagMirrorTrail* trail = MagCandidateField(c, "mag_mirror_trail");
    if (trail->head < 0 || trail->head >= MAG_MIRROR_STEPS || trail->count < 0 || trail->count > MAG_MIRROR_STEPS)
        return MagSaveInvalid(__LINE__);
    for (int i = 0; i < MAG_MIRROR_STEPS; ++i)
        if (!MagFinite(trail->step[i].x) || !MagFinite(trail->step[i].y) || trail->step[i].frame < 0 ||
            trail->step[i].frame >= 64 || trail->step[i].variant < 0 || trail->step[i].variant > 16 ||
            trail->step[i].direction < 0 || trail->step[i].direction > 7)
            return MagSaveInvalid(__LINE__);
    const MagRegionState* regions = MagCandidateField(c, "mag_regions");
    for (int i = 0; i < MAG_REGION_LIMIT; ++i)
        if (!MagBoolAt(&regions[i].started) || !MagFinite(regions[i].carry) || fabsf(regions[i].carry) > 10000 ||
            !MagFinite(regions[i].since) || regions[i].since < 0 || regions[i].percent < -100 || regions[i].percent > 900 ||
            regions[i].level < 0 || regions[i].level > MAG_REGION_LEVELS || regions[i].before < 0 ||
            regions[i].before > MAG_REGION_LEVELS)
            return MagSaveInvalid(__LINE__);
    MagEnemy* enemies = MagCandidateField(c, "mag_enemies");
    for (int i = 0; i < MAG_PROP_LIMIT; ++i) {
        MagEnemy* e = &enemies[i];
        if (!MagBoolAt(&e->defined) || !MagBoolAt(&e->boss) || !MagBoolAt(&e->defeated) ||
            !MagValidPose(&e->pose, (int)h->anim_count))
            return MagSaveInvalid(__LINE__);
        if (e->defined && ((!objects[i].active && !objects[i].parked) || e->life < 0 || e->maximum < 1 || e->maximum > 1000000 ||
                           e->life > e->maximum || e->damage < 0 || e->damage > 1000000 || !MagFinite(e->speed) ||
                           !MagFinite(e->windup) || !MagFinite(e->cooldown) || !MagFinite(e->flash) || !MagFinite(e->stun) ||
                           !MagFinite(e->attack_elapsed) || !MagFinite(e->attack_duration)))
            return MagSaveInvalid(__LINE__);
        bool ok = MagBoolAt(&e->surrender) && MagBoolAt(&e->surrendered) && e->hits >= 0 && e->type >= 0 && // Eksikler 6
                  e->type <= MAG_DAMAGE_LIMIT && MagFinite(e->taken) && MagFinite(e->steal) && MagFinite(e->stun_again) &&
                  MagFinite(e->dazed) && MagFinite(e->push_x) && MagFinite(e->push_y) && MagFinite(e->push_left) &&
                  MagFinite(e->range) && MagFinite(e->ready) && MagFinite(e->rest);
        for (int k = 0; ok && k < MAG_STAT_LIMIT; ++k) ok = MagFinite(e->stat[k]);
        ok = ok && MagBoolAt(&e->move_hit) && e->template_id >= 0 && e->template_id <= MAG_CONTENT_LIMIT &&
             e->move >= 0 && // Eksikler 16
             e->move <= MAG_MOVE_LIMIT && e->last_move >= 0 && e->last_move <= MAG_MOVE_LIMIT && e->move_stage >= 0 &&
             e->move_stage <= 2 && e->phase_seen >= 0 && e->phase_seen <= MAG_PHASE_LIMIT && MagFinite(e->move_time) &&
             MagFinite(e->move_dx) && MagFinite(e->move_dy) && MagFinite(e->aim_x) && MagFinite(e->aim_y) &&
             MagFinite(e->phase_left);
        for (int k = 0; ok && k < MAG_MOVE_LIMIT; ++k) ok = MagFinite(e->move_cool[k]);
        if (!ok) return MagSaveFail("INVALID ENEMY STATS");
    }
    MagWeaponSpec* swing = MagCandidateField(c, "mag_swing");
    if (swing->damage < 0 || swing->damage > 1000000 || !MagFinite(swing->reach) || !MagFinite(swing->half_angle) ||
        !MagFinite(swing->windup) || !MagFinite(swing->delay) || !MagFinite(swing->cost) || !MagFinite(swing->stagger))
        return MagSaveInvalid(__LINE__);
    if (!MagValidPose(MagCandidateField(c, "mag_player_pose"), (int)h->anim_count)) return MagSaveInvalid(__LINE__);
    MagMini* minis = MagCandidateField(c, "mag_minis");
    for (int i = 0; i < MAG_MINI_LIMIT; ++i) {
        if (!MagBoolAt(&minis[i].defined) ||
            (minis[i].defined && (minis[i].type < 0 || minis[i].type > MINI_CUSTOM || minis[i].rows < 0 || minis[i].rows > 4 ||
                                  minis[i].difficulty < 1 || minis[i].difficulty > 5)))
            return MagSaveInvalid(__LINE__);
        if (!MagFinite(minis[i].seconds) || minis[i].result < 0 || minis[i].result > 3) return MagSaveInvalid(__LINE__);
        for (int r = 0; r < 4; ++r)
            if (!memchr(minis[i].left[r], 0, 33) || !memchr(minis[i].right[r], 0, 33)) return MagSaveInvalid(__LINE__);
        if (!memchr(minis[i].event, 0, sizeof(minis[i].event)) ||
            (minis[i].defined && minis[i].type == MINI_CUSTOM && !minis[i].event[0]))
            return MagSaveInvalid(__LINE__); // ozel mini olayi (21.6b)
    }
    int mini = CF(c, mag_mini, int);
    int* wheels = MagCandidateField(c, "mag_mini_wheels");
    for (int i = 0; i < 3; ++i)
        if (wheels[i] < 0 || wheels[i] > 7) return MagSaveInvalid(__LINE__);
    if (mini >= 0 &&
        (!minis[mini].defined || (minis[mini].type == MINI_ALIGN && CF(c, mag_mini_cursor, int) >= 3) ||
         (minis[mini].type == MINI_DOCUMENTS && (minis[mini].rows < 1 || CF(c, mag_mini_cursor, int) >= minis[mini].rows))))
        return MagSaveInvalid(__LINE__);
    MagDrawCommand* commands = MagCandidateField(c, "mag_draw_commands");
    for (int i = 0; i < CF(c, mag_draw_count, int); ++i)
        if (commands[i].kind < 0 || commands[i].kind > 3 || !memchr(commands[i].text, 0, 257) || !MagFinite(commands[i].x) ||
            !MagFinite(commands[i].y) || !MagFinite(commands[i].w) || !MagFinite(commands[i].h))
            return MagSaveInvalid(__LINE__);
    MagJob* jobs = MagCandidateField(c, "mag_jobs");
    for (int i = 0; i < 64; ++i)
        if (!MagBoolAt(&jobs[i].active) ||
            (jobs[i].active && (jobs[i].handle < 0 || jobs[i].handle % 64 != i || jobs[i].period > 5184000)))
            return MagSaveInvalid(__LINE__);
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i)
        if (!MagActionsInField(mag_disk_regions[i].name, c->fields[i], true)) return MagSaveInvalid(__LINE__);
    for (int i = 0; i < 64; ++i)
        if (jobs[i].active && !jobs[i].action) return MagSaveInvalid(__LINE__);
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (!MagBoolAt(&doors[i].active) || (doors[i].active && (!doors[i].target || !objects[i].active || doors[i].side < 0 ||
                                                                 doors[i].side > 3 || !MagFinite(doors[i].offset))))
            return MagSaveInvalid(__LINE__);
    // 22.1: ara sahne kamerasi, kilit, daktilo, varsayilan font.
    {
        struct {
            bool active;
            f32 x0, y0, x1, y1;
            int tick, ticks;
        }* pan = MagCandidateField(c, "mag_camera_pan");
        MagPresentState* present = MagCandidateField(c, "mag_present");
        char* font = MagCandidateField(c, "mag_font_default");
        if (!MagBoolAt(&pan->active) || !MagBoolAt(MagCandidateField(c, "mag_cutscene")) || !MagFinite(pan->x0) ||
            !MagFinite(pan->y0) || !MagFinite(pan->x1) || !MagFinite(pan->y1) || pan->tick < 0 || pan->ticks < 0 ||
            pan->tick > pan->ticks + 1)
            return MagSaveFail("INVALID CAMERA PAN STATE");
        if (present->cps < 0 || present->cps > 1000 || present->elapsed_us < 0 || !memchr(font, 0, 64) ||
            (font[0] && font[0] != '@'))
            return MagSaveFail("INVALID PRESENTATION STATE");
    }
    // Hazir davranislar (21.6a): gezilen odalar, acik belge, kayit noktasi, birlestirme.
    MagKitState* kit = MagCandidateField(c, "mag_kit");
    if (!MagBoolAt(&kit->at_save) || !MagBoolAt(&kit->points_only) || !MagBoolAt(&kit->hidden) || !MagBoolAt(&kit->chase_armed) ||
        !MagBoolAt(&kit->chase_timed) || !MagBoolAt(&kit->chase_seen) || !MagBoolAt(&kit->chase_has_escape))
        return MagSaveInvalid(__LINE__);
    for (int i = 0; i < MAG_KIT_ROOMS; ++i)
        if (!MagBoolAt(&kit->visited[i])) return MagSaveInvalid(__LINE__);
    if (kit->reading < 0 || kit->reading > MAG_ITEM_LIMIT || kit->page < 0 || kit->page > 8 || kit->combine < 0 ||
        kit->combine > MAG_ITEM_LIMIT || kit->save_cost < 0 || kit->save_cost > MAG_ITEM_LIMIT ||
        !memchr(kit->note, 0, sizeof(kit->note)) || kit->chase_status < 0 || kit->chase_status > 3 ||
        !MagFinite(kit->chase_left) || !MagFinite(kit->chase_seconds) || !MagFinite(kit->chase_hid) ||
        !memchr(kit->chase_done, 0, sizeof(kit->chase_done)) || !memchr(kit->chase_caught, 0, sizeof(kit->chase_caught)))
        return MagSaveFail("INVALID PLAY KIT STATE");
    {
        const MagLookValues* look = MagCandidateField(c, "mag_look");
        for (int k = 0; k < 2; ++k)
            if (look[k].pixel < 0 || look[k].pixel > 8 || look[k].grade < 0 || look[k].grade > 4096 ||
                !MagLookAmount(look[k].vignette) || !MagLookAmount(look[k].grain) || !MagLookAmount(look[k].amount))
                return MagSaveFail("INVALID LOOK STATE");
    }
    {
        const MagFxState* fx = MagCandidateField(c, "mag_fx");
        if (fx->transition < 0 || fx->transition > 3 || fx->transition_base < 0 || fx->transition_base > 3)
            return MagSaveFail("INVALID TRANSITION STATE");
        for (int k = 0; k < MAG_EMITTERS; ++k) {
            const MagEmitter* em = &fx->emitters[k];
            if (!MagBoolAt(&em->active) || em->preset >= MAG_PARTICLE_PRESETS || !MagFinite(em->x) || !MagFinite(em->y) ||
                !(em->seconds >= 0 && em->seconds <= 3600))
                return MagSaveFail("INVALID PARTICLE STATE");
        }
    }
    {
        const MagAtmosState* at = MagCandidateField(c, "mag_atmos");
        if (!(at->darkness >= 0 && at->darkness <= 1) || !(at->run_noise >= 0 && at->run_noise <= 4000) || at->noise_count < 0 ||
            at->noise_count > MAG_NOISES)
            return MagSaveFail("INVALID ATMOSPHERE STATE");
        for (int k = 0; k < MAG_LIGHTS; ++k) {
            const MagLight* l = &at->lights[k];
            if (!MagBoolAt(&l->active) || !(l->radius >= 0 && l->radius <= 4000) || l->color > 0xFFFFFF)
                return MagSaveFail("INVALID LIGHT STATE");
        }
        for (int k = 0; k < MAG_NOISES; ++k) {
            const MagNoise* z = &at->noises[k];
            if (!MagFinite(z->x) || !MagFinite(z->y) || !MagFinite(z->radius)) return MagSaveFail("INVALID NOISE STATE");
        }
    }
    {
        const MagTaleState* tale = MagCandidateField(c, "mag_tale"); // Eksikler 7
        if (!MagTaleValidate(tale)) return MagSaveFail("INVALID STORY COUNTERS, TIP OR NOTES");
        if (!MagFlowValidate(MagCandidateField(c, "mag_flow"))) return MagSaveFail("INVALID CONVERSATION HISTORY");
        if (!MagCaptionsValidate(MagCandidateField(c, "mag_captions")) || !MagAwardsValidate(MagCandidateField(c, "mag_awards")))
            return MagSaveFail("INVALID CAPTIONS OR AWARDS");
        if (!MagPartyValidate(MagCandidateField(c, "mag_party"), CF(c, mag_party_count, int)))
            return MagSaveFail("INVALID COMPANIONS");
        if (!MagCinemaValidate(MagCandidateField(c, "mag_cinema"))) return MagSaveFail("INVALID CUTSCENE STATE");
        const MagTensionState* t = MagCandidateField(c, "mag_tension");
        bool ok = t->tension >= 0 && t->tension <= 100 && t->target >= 0 && t->target <= 100 && t->manual >= 0 &&
                  t->manual <= 100 && t->raw >= 0 && t->raw <= 100 && MagFinite(t->phase_time) && t->director >= 0 &&
                  t->director <= 1 && t->phase >= 0 && t->phase <= 3 && t->layers >= 0 && t->layers <= MAG_TENSION_LAYERS;
        for (int k = 0; ok && k < t->layers; ++k)
            ok = t->sound[k] >= 0 && t->sound[k] < MAG_SOUND_LIMIT && t->from[k] >= 1 && t->from[k] <= 100;
        if (!ok) return MagSaveFail("INVALID TENSION STATE");
    }
    {
        const MagTileState* ts = MagCandidateField(c, "mag_tile_state");
        bool ok = ts->count >= 0 && ts->count <= MAG_TILE_EDITS; // 25.3b
        for (int k = 0; ok && k < ts->count; ++k) {
            const MagTileEdit* e = &ts->edits[k];
            ok = e->room >= 0 && e->room < MAG_CONTENT_LIMIT && e->layer >= 0 && e->layer < 8 && e->column >= 0 &&
                 e->column < 512 && e->row >= 0 && e->row < 512 && e->tile >= -1 && e->tile < 1024;
        }
        if (!ok) return MagSaveFail("INVALID TILE STATE");
    }
    { // Eksikler 4: cukur, kacis yolu, kirilabilir nesne
        const MagGround* g = MagCandidateField(c, "mag_ground");
        const MagPit* pits = MagCandidateField(c, "mag_pits");
        const MagFlee* flees = MagCandidateField(c, "mag_flees");
        const MagBreakable* breaks = MagCandidateField(c, "mag_breaks");
        int pit_count = CF(c, mag_pit_count, int), flee_count = CF(c, mag_flee_count, int),
            break_count = CF(c, mag_break_count, int), kept_count = CF(c, mag_kept_count, int);
        bool ok = MagBoolAt(&g->air) && MagBoolAt(&g->safe) && g->damage >= 0 && MagFinite(g->fall) && MagFinite(g->lock) &&
                  MagFinite(g->safe_x) && MagFinite(g->safe_y) && pit_count >= 0 && pit_count <= MAG_PIT_LIMIT &&
                  flee_count >= 0 && flee_count <= MAG_FLEE_LIMIT && break_count >= 0 && break_count <= MAG_BREAK_LIMIT &&
                  kept_count >= 0 && kept_count <= MAG_KEEP_LIMIT;
        for (int i = 0; ok && i < pit_count; ++i) ok = pits[i].damage >= -1 && memchr(pits[i].event, 0, sizeof(pits[i].event));
        for (int i = 0; ok && i < flee_count; ++i) {
            ok = flees[i].count >= 0 && flees[i].count <= MAG_FLEE_POINTS && MagFinite(flees[i].radius) &&
                 memchr(flees[i].done, 0, sizeof(flees[i].done));
            for (int k = 0; ok && k < flees[i].count; ++k) ok = MagFinite(flees[i].x[k]) && MagFinite(flees[i].y[k]);
        }
        for (int i = 0; ok && i < break_count; ++i)
            ok = breaks[i].life >= 0 && breaks[i].life <= breaks[i].maximum && breaks[i].effect >= 0 &&
                 breaks[i].effect <= MAG_PARTICLE_PRESETS && breaks[i].sound >= 0 && breaks[i].sound <= MAG_SOUND_LIMIT &&
                 breaks[i].broken >= 0 && breaks[i].broken <= MAG_CONTENT_LIMIT && MagFinite(breaks[i].flash) &&
                 breaks[i].anim >= 0 && breaks[i].anim <= MAG_CONTENT_LIMIT;
        if (!ok) return MagSaveFail("INVALID OBSTACLE STATE");
    }
    { // Eksikler 5: noktada efekt ve uzayan silah
        const MagSpot* spots = MagCandidateField(c, "mag_spots");
        const MagReach* reaches = MagCandidateField(c, "mag_reaches");
        int spot_count = CF(c, mag_spot_count, int), reach_count = CF(c, mag_reach_count, int);
        bool ok = spot_count >= 0 && spot_count <= MAG_SPOT_LIMIT && reach_count >= 0 && reach_count <= MAG_REACH_LIMIT;
        for (int i = 0; ok && i < spot_count; ++i)
            ok = spots[i].anim >= 1 && spots[i].anim <= MAG_CONTENT_LIMIT && spots[i].ms >= 0 && MagFinite(spots[i].x) &&
                 MagFinite(spots[i].y) && MagFinite(spots[i].base) && MagFinite(spots[i].angle);
        for (int i = 0; ok && i < reach_count; ++i) ok = reaches[i].ms >= 1 && MagFinite(reaches[i].x) && MagFinite(reaches[i].y);
        if (!ok) return MagSaveFail("INVALID EFFECT STATE");
    }
    { // Eksikler 6: statlar, guclenmeler, yetenekler, isinlar
        const MagHero* h6 = MagCandidateField(c, "mag_hero");
        const MagBoost* boosts = MagCandidateField(c, "mag_boosts");
        const MagBeam* beams = MagCandidateField(c, "mag_beams");
        int boost_count = CF(c, mag_boost_count, int), struck_count = CF(c, mag_struck_count, int),
            beam_count = CF(c, mag_beam_count, int);
        bool ok = boost_count >= 0 && boost_count <= MAG_BOOST_LIMIT && struck_count >= 0 && struck_count <= MAG_STRUCK_LIMIT &&
                  beam_count >= 0 && beam_count <= MAG_BEAM_LIMIT && h6->type >= 0 && h6->type <= MAG_DAMAGE_LIMIT &&
                  h6->hits >= 0 && MagFinite(h6->taken) && MagFinite(h6->stun) && MagFinite(h6->steal) && MagFinite(h6->push_x) &&
                  MagFinite(h6->push_y) && MagFinite(h6->push_left);
        for (int i = 0; ok && i < MAG_STAT_LIMIT; ++i) ok = MagFinite(h6->stat[i]);
        for (int i = 0; ok && i < MAG_ABILITY_LIMIT; ++i)
            ok = h6->ability[i].charges >= 0 && h6->ability[i].charges <= 99 && MagFinite(h6->ability[i].cool) &&
                 MagBoolAt(&h6->ability[i].off);
        for (int i = 0; ok && i < boost_count; ++i)
            ok = boosts[i].percent >= -100 && boosts[i].percent <= 10000 && MagFinite(boosts[i].left) &&
                 boosts[i].property >= 0 && boosts[i].property < MAG_STAT_BASE + MAG_STAT_LIMIT;
        for (int i = 0; ok && i < beam_count; ++i)
            ok = beams[i].image >= 1 && beams[i].image <= MAG_CONTENT_LIMIT && beams[i].ms >= 1;
        if (!ok) return MagSaveFail("INVALID STAT STATE");
    }
    MagBinding* bindings = MagCandidateField(c, "mag_bindings");
    int binding_count = CF(c, mag_binding_count, int);
    if (binding_count < 0 || binding_count > MAG_BINDING_LIMIT) return MagSaveFail("INVALID EVENT BINDINGS");
    for (int i = 0; i < MAG_BINDING_LIMIT; ++i) {
        MagBinding* b = &bindings[i];
        if (!MagBoolAt(&b->active)) return MagSaveInvalid(__LINE__);
        if (!b->active) continue;
        if (i >= binding_count || b->kind < ON_USE || b->kind > ON_PHASE || b->builtin < 0 || b->builtin > 6 || b->arg < 0 ||
            b->arg > MAG_ITEM_LIMIT || b->count < 0 || b->count > MAG_ITEM_MAX || b->script < -1 || b->script >= ML_FUNCTIONS ||
            (!b->builtin && !b->action && b->script < 0) || b->object < MAG_ROOM_BASE - MAG_CONTENT_LIMIT)
            return MagSaveFail("INVALID EVENT BINDING");
    }
    int room_ids[] = {CF(c, mag_room_id, int), CF(c, mag_room_next, int), CF(c, mag_travel_from_room, int)};
    for (int i = 0; i < 3; ++i)
        if (room_ids[i] != 0 && (room_ids[i] > MAG_ROOM_BASE || room_ids[i] <= MAG_ROOM_BASE - MAG_CONTENT_LIMIT))
            return MagSaveFail("INVALID ROOM ID");
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (doors[i].active && doors[i].room != 0 &&
            (doors[i].room > MAG_ROOM_BASE || doors[i].room <= MAG_ROOM_BASE - MAG_CONTENT_LIMIT))
            return MagSaveInvalid(__LINE__);
    if (!memchr(MagCandidateField(c, "mag_room_title"), 0, 49) || !memchr(MagCandidateField(c, "mag_expect_error"), 0, 160) ||
        CF(c, mag_expect_count, int) < 0 || CF(c, mag_expect_count, int) > 16)
        return MagSaveInvalid(__LINE__);
    if (!MagValidateActions(MagCandidateField(c, "mag_actions"), MagCandidateField(c, "mag_action_defs")))
        return MagSaveInvalid(__LINE__);
    if (!MagValidateAgents(MagCandidateField(c, "mag_agents"))) return MagSaveInvalid(__LINE__);
    if (!MagValidateWidgets(MagCandidateField(c, "mag_widgets"))) return MagSaveInvalid(__LINE__);
    if (!MagValidateAudio(MagCandidateField(c, "mag_audio"), MagCandidateField(c, "mag_sound_bindings")))
        return MagSaveInvalid(__LINE__);
    if (!MagNarrativeValidate(MagCandidateField(c, "mag_narrative"))) return MagSaveInvalid(__LINE__);
    if (!MagScriptValidate(MagCandidateField(c, "mag_script_state"), MagCandidateField(c, "mag_script_error")))
        return MagSaveInvalid(__LINE__);
    c->validated = true;
    return true;
}
static bool MagRemapImage(int* image, const MagCandidate* c) {
    MagSnapshotHeader* h = (MagSnapshotHeader*)c->bytes;
    if (*image == -1) return true;
    if (*image < 0 || *image >= (int)h->image_count) return false;
    *image = c->images[*image];
    return true;
}
static bool MagCandidateResources(MagCandidate* c) {
    MagSnapshotHeader* h = (MagSnapshotHeader*)c->bytes;
    if (c->next_image < (int)h->image_count) {
        int i = c->next_image++;
        if (!MagSnapshotImageName(h, (u32)i)[0] ||
            MagSnapshotImageName(h, (u32)i)[0] == '#') { // '#': eski kayitlarda uretilen gorsel
            c->images[i] = -1;
            return true;
        }
        c->images[i] = MagLoadImage(MagSnapshotImageName(h, (u32)i));
        return c->images[i] >= 0;
    }
    if (c->next_animation < (int)h->anim_count) {
        int i = c->next_animation++;
        c->animations[i] = MagLoadAnim(MagSnapshotAnimName(h, (u32)i));
        return c->animations[i] >= 0;
    }
    return true;
}
// Oyuncunun tercihleri ve acik ekranlar (Eksikler 9). load: kayit yukleniyor, secenekler ve dil simdiki gibi kalir, ekranlar
// kapali baslar. Geri sarmada hepsi o adimdaki gibi olur; yalniz pencerenin kendisi (tam ekran, buyutme) degismez. Bu
// bolgeleri tasimayan eski kayit (slot 0) da yukleme gibi davranir.
static bool mag_commit_load;
static void MagKeepPlayerChoices(const int options[MAG_OPTIONS], const char language[16]) {
    bool fresh = mag_commit_load || mag_screen.slot < 1 || mag_screen.count < 0 || mag_screen.count > MAG_SCREEN_STACK ||
                 !memchr(mag_language, 0, sizeof(mag_language));
    for (int i = 0; !fresh && i < mag_screen.count; ++i)
        fresh = mag_screen.asset[i] < 0 || mag_screen.asset[i] >= mag_project.count ||
                mag_project.entries[mag_screen.asset[i]].type != MAG_CONTENT_UI;
    for (int i = 0; !fresh && i < MAG_OPTIONS; ++i) fresh = mag_options[i] < -1 || mag_options[i] > mag_option_most[i];
    if (fresh) {
        memset(&mag_screen, 0, sizeof(mag_screen));
        mag_screen.item = mag_screen.quest = -1;
        mag_screen.slot = 1;
        memset(&mag_hud, 0, sizeof(mag_hud));
        memcpy(mag_options, options, sizeof(mag_options));
        memcpy(mag_language, language, sizeof(mag_language));
    }
    mag_options[OPTION_FULLSCREEN] = options[OPTION_FULLSCREEN];
    mag_options[OPTION_INTEGER] = options[OPTION_INTEGER];
}
static bool MagCommitCandidate(MagCandidate* c) {
    MagLookValues* look = MagCandidateField(c, "mag_look"); // renk tablosu: gorsel sirasi + 1 (oda ve ayar degeri)
    for (int k = 0; k < 2; ++k)
        if (look[k].grade > 0) {
            int image = look[k].grade - 1;
            if (!MagRemapImage(&image, c)) return false;
            look[k].grade = image + 1;
        }
    MagProp* props = MagCandidateField(c, "mag_props");
    MagObjectState* objects = MagCandidateField(c, "mag_objects");
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if ((objects[i].active || objects[i].parked) && !MagRemapImage(&props[i].image, c)) return false;
    MagItem* items = MagCandidateField(c, "mag_items");
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
        if (items[i].defined && !MagRemapImage(&items[i].image, c)) return false;
    if (!MagRemapImage(MagCandidateField(c, "mag_actor_image"), c)) return false;
    MagDrawCommand* commands = MagCandidateField(c, "mag_draw_commands");
    for (int i = 0; i < CF(c, mag_draw_count, int); ++i)
        if (commands[i].kind == MAG_DRAW_IMAGE && !MagRemapImage(&commands[i].image, c)) return false;
    MagAnimPose* pose = MagCandidateField(c, "mag_player_pose");
    if (pose->enabled) pose->set = c->animations[pose->set];
    MagEnemy* enemies = MagCandidateField(c, "mag_enemies");
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (enemies[i].pose.enabled) enemies[i].pose.set = c->animations[enemies[i].pose.set];
    if (!MagCanAllocate(MAG_PROP_LIMIT) || mag_job_serial > (unsigned int)(INT_MAX / 64) - 64)
        return MagSaveFail("HANDLE ID SPACE EXHAUSTED");
    static int old_objects[MAG_PROP_MAX], new_objects[MAG_PROP_MAX];
    int old_jobs[64], new_jobs[64];
    // Kararli tutamac: kayittaki kimlikler aynen geri gelir; oyun degiskenleri duzeltme istemez.
    for (int i = 0; i < MAG_PROP_LIMIT; ++i) {
        old_objects[i] = objects[i].active || objects[i].parked ? objects[i].handle : -1; // odadan cekilmis nesne de yasar
        new_objects[i] = old_objects[i];
    }
    MagJob* jobs = MagCandidateField(c, "mag_jobs");
    for (int i = 0; i < 64; ++i) {
        old_jobs[i] = jobs[i].active ? jobs[i].handle : -1;
        new_jobs[i] = old_jobs[i];
    }
    for (int i = 0; i < mag_saved_link_count; ++i) {
        int old, next = -1;
        memcpy(&old, c->user + mag_saved_links[i].offset, sizeof(old));
        int limit = mag_saved_links[i].job ? 64 : MAG_PROP_LIMIT;
        for (int k = 0; old >= 0 && k < limit; ++k)
            if (old == (mag_saved_links[i].job ? old_jobs[k] : old_objects[k])) {
                next = mag_saved_links[i].job ? new_jobs[k] : new_objects[k];
                break;
            }
        memcpy(c->user + mag_saved_links[i].offset, &next, sizeof(next));
    }
    MagScriptRemap(MagCandidateField(c, "mag_script_state"), old_objects, new_objects);
    int* layouts = MagCandidateField(c, "mag_layout_handles");
    for (int i = 0; i < CF(c, mag_layout_count, int); ++i) {
        int old = layouts[i];
        layouts[i] = -1;
        for (int k = 0; old >= 0 && k < MAG_PROP_LIMIT; ++k)
            if (old == old_objects[k]) {
                layouts[i] = new_objects[k];
                break;
            }
    }
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (objects[i].active || objects[i].parked) objects[i].handle = new_objects[i];
    for (int i = 0; i < 64; ++i)
        if (jobs[i].active) jobs[i].handle = new_jobs[i];
    int options[MAG_OPTIONS];
    char language[sizeof(mag_language)];
    memcpy(options, mag_options, sizeof(options));
    memcpy(language, mag_language, sizeof(language));
    // No operation below can fail; commit only after validation and resource readiness.
    for (size_t i = 0; i < MAG_DISK_COUNT; ++i) memcpy(mag_disk_regions[i].address, c->fields[i], mag_disk_regions[i].size);
    memcpy(mag_user_state, c->user, (size_t)mag_user_bytes);
    MagKeepPlayerChoices(options, language);
    // Nesiller (27.3): yuklenen en buyuk nesil butun yuvalarin tabani olur; kayittaki eski bir tutamac dirilmez.
    unsigned int top = 0;
    for (int i = 0; i < MAG_PROP_LIMIT; ++i)
        if (mag_objects[i].active || mag_objects[i].parked) {
            unsigned int gen = (unsigned int)mag_objects[i].handle / (unsigned int)MAG_HANDLE_STRIDE;
            if (gen > top) top = gen;
        }
    for (int i = 0; i < MAG_PROP_MAX; ++i)
        if (mag_object_gens[i] < top) mag_object_gens[i] = top;
    for (int i = 0; i < 64; ++i)
        if (mag_jobs[i].active) {
            unsigned int serial = (unsigned int)mag_jobs[i].handle / 64;
            if (serial > mag_job_serial) mag_job_serial = serial;
        }
    mag_started = true;
    mag_restart = false;
    mag_room_building = false;
    mag_record_draw = false;
    mag_input = NULL;
    mag_delta_time = 0;
    return true;
}
#undef CF
