// 23.3: kayit gocu. Eski motorun kaydi bolgeleri adla eslenerek acilir: kayitta olmayan yeni bolge sifirla baslar, motorda
// olmayan eski bolge yok sayilir, yapinin sonuna eklenen alanlar sifirla dolar (tek deger), dizi ogesi buyuyunce oge oge
// tasinir, bolge sirasi serbesttir. Daha yeni motorun kaydi, kuculen oge ve buyuk kapasite acik hatayla reddedilir.
// Eski kayit motorun kendi MagMakeSnapshot ciktisindan bolgeler cikarilip degistirilerek kurulur.
#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#e,MagSaveError()); return 1; } } while(0)
static int anchor;
static int sandik;
static void Oda(void) {
    RoomSize(1600, 900);
    sandik = Prop(400, 300, 40, 30);
}
void Start(void) {
    MagRememberVersion(&anchor, sizeof(anchor), 1);
    SaveIdentity("migration-test");
    MagSaveAction("test.oda", Oda); // oda islevi kayda adla girer
    MagRoomFn(Oda);
}
void Game(void) {}
typedef struct {
    MagRegionHeader h;
    u8* data;
} Block;
static Block blocks[512];
static int block_count;
static MagSnapshotHeader head;
static u8* names;
static size_t names_bytes, user_bytes;
static u8* user;
// Anlik goruntuyu bolgelerine ayirir.
static bool Split(const u8* snap, size_t size) {
    memcpy(&head, snap, sizeof(head));
    size_t at = MagSnapshotHeaderBytes(head.image_count, head.anim_count);
    names_bytes = at - sizeof(head);
    names = malloc(names_bytes + 1);
    memcpy(names, snap + sizeof(head), names_bytes);
    block_count = 0;
    for (u32 k = 0; k < head.regions; ++k) {
        Block* b = &blocks[block_count++];
        memcpy(&b->h, snap + at, sizeof(b->h));
        at += sizeof(b->h);
        b->data = malloc(b->h.bytes + 1);
        memcpy(b->data, snap + at, b->h.bytes);
        at += MagAlign8(b->h.bytes);
    }
    user_bytes = size - at;
    user = malloc(user_bytes + 1);
    memcpy(user, snap + at, user_bytes);
    return true;
}
// Bolgelerden yeniden kayit kurar (saglama yeniden).
static u8* Join(size_t* size, u32 version) {
    size_t total = sizeof(head) + names_bytes;
    for (int k = 0; k < block_count; ++k) total += sizeof(MagRegionHeader) + MagAlign8(blocks[k].h.bytes);
    total += user_bytes;
    u8* out = calloc(1, total);
    MagSnapshotHeader h = head;
    h.bytes = (u32)total;
    h.regions = (u32)block_count;
    h.state_version = version;
    memcpy(out, &h, sizeof(h));
    memcpy(out + sizeof(h), names, names_bytes);
    size_t at = sizeof(h) + names_bytes;
    for (int k = 0; k < block_count; ++k) {
        memcpy(out + at, &blocks[k].h, sizeof(MagRegionHeader));
        at += sizeof(MagRegionHeader);
        memcpy(out + at, blocks[k].data, blocks[k].h.bytes);
        at += MagAlign8(blocks[k].h.bytes);
    }
    memcpy(out + at, user, user_bytes);
    ((MagSnapshotHeader*)out)->checksum = MagSnapshotHash(out, total);
    *size = total;
    return out;
}
static int BlockOf(const char* name) {
    uint64_t h = MagNameHash(name);
    for (int k = 0; k < block_count; ++k)
        if (blocks[k].h.name == h) return k;
    return -1;
}
static void Drop(int k) {
    free(blocks[k].data);
    for (int i = k; i + 1 < block_count; ++i) blocks[i] = blocks[i + 1];
    --block_count;
}
// Uretilen eski kaydi ayristirip dogrular; ok ise adayin bolge isaretcisini verir.
static bool Try(u8* bytes, size_t size, MagCandidate* c) {
    memset(c, 0, sizeof(*c));
    c->bytes = bytes;
    c->size = size;
    return MagParseSnapshot(c) && MagValidateCandidate(c);
}
int main(void) {
    int checks = 0;
    CHECK(Engine_Start(1280, 720));
    CHECK(Engine_Step(NULL) && Engine_Step(NULL));
    int id = MagObjectIndex(sandik);
    CHECK(id >= 0 && mag_props[id].x == 400);
    mag_prop_plays[0] = (MagPropPlay){sandik, 3, 77};
    mag_prop_play_count = 1;
    size_t size = 0;
    u8* snap = MagMakeSnapshot(&size);
    CHECK(snap && Split(snap, size));
    MagCandidate c;
    // 0) Kendi kaydi acilir.
    {
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION);
        CHECK(Try(b, n, &c));
        MagFreeCandidate(&c);
    }
    // 1) Eski motorda olmayan bolge (mag_prop_plays) + motorun bilmedigi eski bolge + ters sira.
    {
        int k = BlockOf("mag_prop_plays");
        CHECK(k >= 0);
        Drop(k);
        Block extra = {{MagNameHash("mag_eski_bolge"), 16, 0}, calloc(1, 16)};
        blocks[block_count++] = extra;
        for (int i = 0, j = block_count - 1; i < j; ++i, --j) {
            Block t = blocks[i];
            blocks[i] = blocks[j];
            blocks[j] = t;
        }
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION);
        CHECK(Try(b, n, &c));
        MagPropPlay* plays = MagCandidateField(&c, "mag_prop_plays");
        MagProp* props = MagCandidateField(&c, "mag_props");
        CHECK(plays[0].object == 0 && plays[0].clip == 0 && props[id].x == 400); // yeni bolge sifir, eski veriler yerinde
        MagFreeCandidate(&c);
        free(snap);
        snap = MagMakeSnapshot(&size);
        for (int i = 0; i < block_count; ++i) free(blocks[i].data);
        free(names);
        free(user);
        CHECK(Split(snap, size));
    }
    // 2) Tek degerli yapi sonuna alan eklendi: eski kayitta 8 bayt eksik -> sifirla dolar.
    {
        int k = BlockOf("mag_atmos");
        CHECK(k >= 0 && blocks[k].h.reserved == 0 && blocks[k].h.bytes > 8);
        blocks[k].h.bytes -= 8;
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION);
        CHECK(Try(b, n, &c));
        u8* field = MagCandidateField(&c, "mag_atmos");
        size_t full = 0;
        for (size_t i = 0; i < MAG_DISK_COUNT; ++i)
            if (!strcmp(mag_disk_regions[i].name, "mag_atmos")) full = mag_disk_regions[i].size;
        bool zero = true;
        for (size_t i = full - 8; i < full; ++i) zero = zero && !field[i];
        CHECK(zero);
        MagFreeCandidate(&c);
        blocks[k].h.bytes += 8;
    }
    // 3) Dizi ogesi buyudu (eski MagProp 4 bayt kisa): oge oge tasinir, alanlarin basi korunur.
    {
        int k = BlockOf("mag_props");
        CHECK(k >= 0 && blocks[k].h.reserved == sizeof(MagProp));
        u32 elem = blocks[k].h.reserved, count = blocks[k].h.bytes / elem, old = elem - 4;
        u8* shrunk = calloc(count, old);
        for (u32 i = 0; i < count; ++i) memcpy(shrunk + (size_t)i * old, blocks[k].data + (size_t)i * elem, old);
        u8* keep = blocks[k].data;
        u32 keep_bytes = blocks[k].h.bytes;
        blocks[k].data = shrunk;
        blocks[k].h.bytes = count * old;
        blocks[k].h.reserved = old;
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION);
        CHECK(Try(b, n, &c));
        MagProp* props = MagCandidateField(&c, "mag_props");
        CHECK(props[id].x == 400 && props[id].y == 300);
        MagFreeCandidate(&c);
        // 4) Oge kuculdu (eski oge daha buyuk): reddedilir.
        blocks[k].h.reserved = elem + 4;
        blocks[k].h.bytes = count * (elem + 4);
        free(blocks[k].data);
        blocks[k].data = calloc(count, elem + 4);
        b = Join(&n, MAG_STATE_VERSION);
        CHECK(!Try(b, n, &c) && strstr(MagSaveError(), "SHRANK"));
        MagFreeCandidate(&c);
        free(blocks[k].data);
        blocks[k].data = keep;
        blocks[k].h.bytes = keep_bytes;
        blocks[k].h.reserved = elem;
    }
    // 5) Daha yeni motorun kaydi ve 27.3 oncesi surum reddedilir.
    {
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION + 1);
        CHECK(!Try(b, n, &c) && strstr(MagSaveError(), "NEWER ENGINE"));
        MagFreeCandidate(&c);
        b = Join(&n, 12);
        CHECK(!Try(b, n, &c) && strstr(MagSaveError(), "TOO OLD"));
        MagFreeCandidate(&c);
    }
    // 6) Tek degerli yapi degisti (buyudu degil kuculdu): reddedilir.
    {
        int k = BlockOf("mag_atmos");
        blocks[k].h.bytes += 8;
        u8* more = calloc(1, blocks[k].h.bytes);
        memcpy(more, blocks[k].data, blocks[k].h.bytes - 8);
        free(blocks[k].data);
        blocks[k].data = more;
        size_t n;
        u8* b = Join(&n, MAG_STATE_VERSION);
        CHECK(!Try(b, n, &c) && strstr(MagSaveError(), "mag_atmos CHANGED"));
        MagFreeCandidate(&c);
    }
    free(snap);
    // 7) Surum 13 kaydi (Eksikler 2'den onceki sinirlar): anlati, bayrak/sayac, harita ve ses yeni boylara tasinir.
    {
        for (int i = 0; i < block_count; ++i) free(blocks[i].data);
        free(names);
        free(user);
        mag_game_state.flags[5] = true;
        mag_game_state.values[7] = 77;
        mag_kit.visited[3] = true;
        mag_kit.save_cost = 0;
        strcpy_s(mag_kit.note, sizeof(mag_kit.note), "not");
        mag_audio.serial = 9;
        mag_audio.gain[2] = 640;
        mag_atmos.lights[15] = (MagLight){120, PLAYER, 0xFFE0B0, true};
        mag_atmos.darkness = 0.4f, mag_atmos.run_noise = 250;
        mag_fx.emitters[15].active = true, mag_fx.emitters[15].seconds = 3, mag_fx.serial = 21, mag_fx.transition = 2;
        snap = MagMakeSnapshot(&size);
        CHECK(snap && Split(snap, size));
        static MnState13 n13;
        static MagGameState13 g13;
        static MagAudioState13 a13;
        MnState* now = &mag_narrative;
        n13.dialogue = now->dialogue, n13.node = now->node, n13.why = now->why, n13.fingerprint = now->fingerprint;
        n13.quests[31] = (MnQuestState){1, 2, 0};
        n13.used[255] = 1;
        n13.log_count = 1;
        n13.log[0].kind = MN_VALUE, n13.log[0].id = 7, n13.log[0].after = 77;
        g13.flags[5] = true, g13.values[7] = 77;
        a13.serial = 9, a13.gain[2] = 640;
        for (int i = 0; i < 4; ++i) a13.target[i] = mag_audio.target[i], a13.fade[i] = mag_audio.fade[i];
        for (int i = 0; i < 4; ++i)
            if (i != 2) a13.gain[i] = mag_audio.gain[i];
        for (int i = 0; i < 16; ++i) a13.voices[i] = mag_audio.voices[i];
        const struct {
            const char* name;
            const void* data;
            size_t bytes;
        } old[] = {{"mag_narrative", &n13, sizeof(n13)}, {"mag_game_state", &g13, sizeof(g13)}, {"mag_audio", &a13, sizeof(a13)}};
        for (int i = 0; i < 3; ++i) {
            int k = BlockOf(old[i].name);
            CHECK(k >= 0);
            free(blocks[k].data);
            blocks[k].h.bytes = (u32)old[i].bytes;
            blocks[k].data = calloc(1, MagAlign8(old[i].bytes));
            memcpy(blocks[k].data, old[i].data, old[i].bytes);
        }
        int kit = BlockOf("mag_kit");
        u8* kit13 = calloc(1, blocks[kit].h.bytes);
        memcpy(kit13, blocks[kit].data, 64);
        memcpy(kit13 + 64, blocks[kit].data + MAG_KIT_ROOMS, blocks[kit].h.bytes - MAG_KIT_ROOMS);
        free(blocks[kit].data);
        blocks[kit].data = kit13;
        blocks[kit].h.bytes -= MAG_KIT_ROOMS - 64;
        const struct { const char* name; size_t head, tail; } first[] = { // 16 isik ve 16 parcacik kaynagi yapilarin basindaydi
            {"mag_atmos", 16 * sizeof(MagLight), offsetof(MagAtmosState, noises)}, {"mag_fx", 16 * sizeof(MagEmitter), offsetof(MagFxState, transition)}};
        for (int i = 0; i < 2; ++i) {
            const int k = BlockOf(first[i].name);
            CHECK(k >= 0);
            u8* small13 = calloc(1, blocks[k].h.bytes);
            memcpy(small13, blocks[k].data, first[i].head);
            memcpy(small13 + first[i].head, (u8*)blocks[k].data + first[i].tail, blocks[k].h.bytes - first[i].tail);
            free(blocks[k].data);
            blocks[k].data = small13;
            blocks[k].h.bytes -= (u32)(first[i].tail - first[i].head);
        }
        // Yalniz dizi olan bolgeler eskiden daha kisaydi: bas tarafi kopyalanir, gerisi sifir.
        int bind = BlockOf("mag_bindings"), play = BlockOf("mag_prop_plays"), mini = BlockOf("mag_minis");
        blocks[bind].h.bytes = 128 * sizeof(MagBinding);
        blocks[play].h.bytes = 32 * sizeof(MagPropPlay);
        blocks[mini].h.bytes = 16 * sizeof(MagMini);
        size_t n;
        u8* b = Join(&n, 13);
        CHECK(Try(b, n, &c));
        MnState* s = MagCandidateField(&c, "mag_narrative");
        MagGameState* g = MagCandidateField(&c, "mag_game_state");
        MagAudioState* a = MagCandidateField(&c, "mag_audio");
        MagKitState* t = MagCandidateField(&c, "mag_kit");
        MagPropPlay* plays = MagCandidateField(&c, "mag_prop_plays");
        CHECK(s->quests[31].step == 2 && s->used[255] == 1 && s->used[256] == 0 && s->log_count == 1 && s->log[0].after == 77);
        CHECK(s->quests[32].status == 0 && g->flags[5] && g->values[7] == 77 && !g->flags[64] && g->values[64] == 0);
        CHECK(a->serial == 9 && a->gain[2] == 640 && !a->voices[16].file[0]);
        CHECK(t->visited[3] && !t->visited[64] && !strcmp(t->note, "not"));
        CHECK(plays[0].object == sandik && plays[0].clip == 3 && plays[32].object == 0);
        const MagAtmosState* at = MagCandidateField(&c, "mag_atmos");
        const MagFxState* fx = MagCandidateField(&c, "mag_fx");
        CHECK(at->lights[15].active && at->lights[15].radius == 120 && !at->lights[16].active && at->darkness == 0.4f && at->run_noise == 250);
        CHECK(fx->emitters[15].active && fx->emitters[15].seconds == 3 && !fx->emitters[16].active && fx->serial == 21 && fx->transition == 2);
        MagFreeCandidate(&c);
    }
    free(snap);
    printf("PASS: %d checks; save migration: version 13 save converted to the larger story, flag, map and sound limits; regions matched by name in any order, new region starts at zero, unknown old region "
           "ignored, fields appended to a struct zero-filled, grown array elements moved one by one, newer engine / too old / "
           "shrunk element / changed struct rejected with the region's name.\n",
           checks);
    return 0;
}
