// Yasayan dunya (Eksikler 16). Kosullu nesneler: odadaki nesne, yaratik, alan ve karo katmani kosulu tuttugu surece vardir;
// kapi kosulu tutmazsa kilitlidir. Bolgeler: degeri zamanla artan (ya da azalan) odalar toplulugu; duzeyi gorunusu, sesi ve
// dusmanlari degistirir. Deger bir oyun sayacidir (GAME.ad): diyalog, kural, kosul, kayit ve dunya paneli onu zaten bilir.
typedef struct {
    char name[32], cond[64];
    bool enter; // yalniz odaya girince bakilir
} MagWhenRow;
static struct {
    int room, count, doors, region, music; // region: bolge sirasi, music: odanin kendi parcasi (ikisi de -1 yok)
    int arena_music; // -1 yok
    int mirror_count;
    MagMirrorDef mirrors[MAG_MIRROR_LIMIT]; // mirror.c
    char boss[32], arena[32], arena_done[64]; // arena kaydi (boss.c)
    MagWhenRow row[MAG_WHEN_LIMIT];
    char door[MAG_WHEN_LIMIT][64]; // kapilar oda dosyasindaki sirayla
} mag_when_cache = {INT_MIN}; // oda verisinden; durum degil
static int MagRegionByName(const char* name) {
    for (int i = 0; name && i < mag_project.region_count; ++i)
        if (!strcmp(mag_project.regions[i].name, name)) return i;
    return -1;
}
static void MagWhenLoad(void) {
    if (mag_when_cache.room == mag_room_id) return;
    memset(&mag_when_cache, 0, sizeof(mag_when_cache));
    mag_when_cache.room = mag_room_id;
    mag_when_cache.region = mag_when_cache.music = mag_when_cache.arena_music = -1;
    static char text[MAG_ROOM_TEXT_BYTES];
    const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
    if (!file || !MagReadRoomText(file, text, sizeof(text))) return;
    for (char* cursor = text; *cursor;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* w[16];
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word && n < 16; word = strtok_s(NULL, " \t\r", &context))
            w[n++] = word;
        if (n >= 3 && !strcmp(w[0], "when") && mag_when_cache.count < MAG_WHEN_LIMIT) {
            MagWhenRow* r = &mag_when_cache.row[mag_when_cache.count++];
            strncpy_s(r->name, sizeof(r->name), w[1], _TRUNCATE);
            strncpy_s(r->cond, sizeof(r->cond), w[2], _TRUNCATE);
            r->enter = n == 4;
        } else if (n && !strcmp(w[0], "door") && mag_when_cache.doors < MAG_WHEN_LIMIT) {
            char* to = mag_when_cache.door[mag_when_cache.doors++];
            for (int k = 4; k + 1 < n; k += 2)
                if (!strcmp(w[k], "when")) strncpy_s(to, 64, w[k + 1], _TRUNCATE);
        } else if (n == 2 && !strcmp(w[0], "region"))
            mag_when_cache.region = MagRegionByName(w[1]);
        else if (n == 2 && !strcmp(w[0], "music") && w[1][0] == '@')
            mag_when_cache.music = MagContentOrdinal(w[1], MAG_CONTENT_SOUND);
        else if (n >= 2 && !strcmp(w[0], "mirror") && mag_when_cache.mirror_count < MAG_MIRROR_LIMIT) {
            if (!MagMirrorRecord(w, n, &mag_when_cache.mirrors[mag_when_cache.mirror_count])) ++mag_when_cache.mirror_count;
        } else if (n >= 2 && !strcmp(w[0], "arena")) {
            strncpy_s(mag_when_cache.boss, sizeof(mag_when_cache.boss), w[1], _TRUNCATE);
            for (int k = 2; k + 1 < n; k += 2)
                if (!strcmp(w[k], "area"))
                    strncpy_s(mag_when_cache.arena, sizeof(mag_when_cache.arena), w[k + 1], _TRUNCATE);
                else if (!strcmp(w[k], "done"))
                    strncpy_s(mag_when_cache.arena_done, sizeof(mag_when_cache.arena_done), w[k + 1], _TRUNCATE);
                else if (!strcmp(w[k], "music"))
                    mag_when_cache.arena_music = MagContentOrdinal(w[k + 1], MAG_CONTENT_SOUND);
        }
    }
}
static int MagLayoutHandle(const char* name) { // odadaki adin tutamaci; Find gibi hata yazmaz, yoksa -1
    for (int k = 0; k < mag_layout_count; ++k)
        if (!strcmp(mag_layout_names[k], name)) return mag_layout_handles[k];
    return -1;
}
static bool MagWhenHolds(const char* cond) {
    bool yes = true;
    return !cond[0] || !MagScreenCond(cond, &yes) || yes; // yazimi bozuk kosul: nesne gorunur, hata Sorunlar'da
}
// Nesneyi odadan ceker: cizilmez, carpismaz, kullanilmaz, dusunmez; tutamaci, olaylari ve ayarlari kalir.
static bool MagPark(int id) {
    if (id < 0 || mag_doors[id].active) return false;
    MagObjectState* o = &mag_objects[id];
    if (o->parked) return true;
    o->active = false;
    o->parked = true;
    o->moving = o->arrived = o->inside = o->entered = o->exited = false;
    if (mag_enemies[id].defined) {
        mag_enemies[id].windup = mag_enemies[id].attack_duration = mag_enemies[id].attack_elapsed = 0;
        mag_agents[id].memory = 0;
    }
    return true;
}
// Geri getirir. Oyuncunun ustune gelmez: oyuncu cekilene kadar bekler (false).
static bool MagUnpark(int id, bool force) {
    if (id < 0) return false;
    MagObjectState* o = &mag_objects[id];
    if (!o->parked) return true;
    const MagProp* p = &mag_props[id];
    if (!force && mag_player.active && !o->trigger && p->w > 0 && p->d > 0 && MagBlocksPlayer(id) &&
        Overlap(mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width, mag_player.height * 0.2f, p->x, p->y,
                p->w, p->d))
        return false;
    o->active = true;
    o->parked = false;
    MagBindingsRefresh(o->handle); // yokken degisenler olay calistirmaz
    return true;
}
static void MagWhenTick(bool entering) {
    for (int i = 0; i < mag_prop_count; ++i) // PRESENT 1 istenmis, oyuncunun cekilmesini bekleyenler
        if (mag_objects[i].returning && MagUnpark(i, false)) mag_objects[i].returning = false;
    MagTilesConditions();
    if (mag_room_current != MagDataRoom) return;
    MagWhenLoad();
    for (int i = 0; i < mag_when_cache.count; ++i) {
        const MagWhenRow* r = &mag_when_cache.row[i];
        if (r->enter && !entering) continue;
        const int id = MagObjectSlot(MagLayoutHandle(r->name));
        if (id < 0) continue; // kaldirilmis nesne
        if (MagWhenHolds(r->cond))
            (void)MagUnpark(id, entering);
        else
            (void)MagPark(id);
    }
}
// Kapi kosulu tutuyor mu; order kapinin oda dosyasindaki sirasi + 1.
static bool MagDoorOpenNow(int order) {
    MagWhenLoad();
    return order < 1 || order > mag_when_cache.doors || MagWhenHolds(mag_when_cache.door[order - 1]);
}
static bool MagEventFail(const char* text); // v2.c
// --- Oteki yuz --------------------------------------------------------------------------------------------------------
// Odanin aynadaki hali 'mirror_of' ile yazilir (room_text.c). Gecis iki yone de calisir.
bool OtherSide(void) {
    if (mag_room_current != MagDataRoom || !mag_player.active || Talking() || MagTransitioning()) return false;
    const int base = MagContentAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id);
    int other = base >= 0 ? MagRoomTwin(base) : -1;
    for (int i = 0; i < mag_twins.count && other < 0; ++i)
        if (mag_twins.twin[i] == base) other = mag_twins.base[i];
    if (other < 0) return MagEventFail("OTHER SIDE: THIS ROOM HAS NO OTHER SIDE (mirror_of)");
    char id[96];
    sprintf_s(id, sizeof(id), "@%.90s", mag_project.entries[other].id);
    if (!Room(MAG_ROOM_BASE - MagContentOrdinal(id, MAG_CONTENT_ROOM))) return false;
    mag_crossing = (MagCrossing){true, mag_player.x, mag_player.y, mag_direction};
    return true;
}
static void MagCrossingPlaced(void) {
    if (!mag_crossing.pending) return;
    mag_crossing.pending = false;
    f32 x = (f32)mag_world_w - mag_crossing.x - mag_player.width, y = mag_crossing.y;
    if (!mag_player.active || !MagPlayerNearest(&x, &y) || !Player(x, y)) return;
    mag_direction = mag_crossing.direction == 1 ? 2 : mag_crossing.direction == 2 ? 1 : mag_crossing.direction;
}
// --- Bolgeler ---------------------------------------------------------------------------------------------------------
int RoomRegion(void) {
    if (mag_room_current != MagDataRoom) return -1;
    MagWhenLoad();
    return mag_when_cache.region;
}
static const MagRegionDef* MagRegionOf(int* region) { // REGION_HERE (-1): bulunulan oda
    if (*region == -1) *region = RoomRegion();
    return *region >= 0 && *region < mag_project.region_count ? &mag_project.regions[*region] : NULL;
}
static int MagRegionLevelOf(int region) {
    const MagRegionDef* d = &mag_project.regions[region];
    const i64 v = MagValue(d->value);
    int level = 0;
    while (level < d->level_count && v >= d->levels[level]) ++level;
    return level;
}
int RegionLevel(int region) {
    return MagRegionOf(&region) ? MagRegionLevelOf(region) : 0;
}
bool RegionRate(int region, int percent) {
    if (percent < 0 || percent > 1000 || !MagRegionOf(&region)) return false;
    mag_regions[region].percent = percent - 100;
    return true;
}
// Duzeyin gorunusu: verilmeyen alanlar onceki duzeylerden.
static MagRegionLevel MagRegionLook(int region, int level) {
    const MagRegionDef* d = &mag_project.regions[region];
    MagRegionLevel out = {0, 0, 0, 0, 100, -1, 0, "", "", ""};
    for (int i = 0; i <= level && i <= d->level_count; ++i) {
        const MagRegionLevel* l = &d->look[i];
        if (!l->line) continue;
        if (l->vignette >= 0) out.vignette = l->vignette;
        if (l->grain >= 0) out.grain = l->grain;
        if (l->darkness >= 0) out.darkness = l->darkness;
        if (l->pixel >= 0) out.pixel = l->pixel;
        if (l->particles != -1) out.particles = l->particles; // -2: none, ses ve tablo icin de "none" onceki duzeyi kapatir
        if (l->grade[0]) strcpy_s(out.grade, sizeof(out.grade), l->grade), out.amount = l->amount >= 0 ? l->amount : 100;
        if (l->ambience[0]) strcpy_s(out.ambience, sizeof(out.ambience), l->ambience);
        if (l->music[0]) strcpy_s(out.music, sizeof(out.music), l->music);
    }
    return out;
}
// Oyuncunun gordugu iki duzey ve aralarindaki gecis (0..1); bolge yoksa false.
static bool MagRegionView(MagRegionLevel* from, MagRegionLevel* to, f32* mix) {
    int region = -1;
    if (!mag_project.region_count || !MagRegionOf(&region)) return false;
    const MagRegionState* s = &mag_regions[region];
    const int level = s->started ? s->level : MagRegionLevelOf(region);
    *to = MagRegionLook(region, level);
    *from = MagRegionLook(region, s->started ? s->before : level);
    *mix = s->started ? Clamp(s->since / 2.0f, 0, 1) : 1;
    return true;
}
static f32 MagDarkness(void) {
    MagRegionLevel a, b;
    f32 k;
    if (!MagRegionView(&a, &b, &k)) return mag_atmos.darkness;
    return fmaxf(mag_atmos.darkness, ((f32)a.darkness + (f32)(b.darkness - a.darkness) * k) / 100.0f);
}
static int MagRegionGrade(const char* ref) {
    return ref[0] == '@' && MagContentOrdinal(ref, MAG_CONTENT_IMAGE) >= 0 ? MagLoadImage(ref) + 1 : 0;
}
// Odanin gorunusunun ustune: buyuk olan kazanir, renk tablosu verildiyse bolgeninki gecer.
static void MagRegionApplyLook(MagLookValues* v) {
    MagRegionLevel a, b;
    f32 k;
    if (!MagRegionView(&a, &b, &k)) return;
    v->vignette = fmaxf(v->vignette, ((f32)a.vignette + (f32)(b.vignette - a.vignette) * k) / 100.0f);
    v->grain = fmaxf(v->grain, ((f32)a.grain + (f32)(b.grain - a.grain) * k) / 100.0f);
    const int pixel = k < 0.5f ? a.pixel : b.pixel;
    if (pixel > v->pixel) v->pixel = pixel;
    const bool same = !strcmp(a.grade, b.grade);
    const MagRegionLevel* g = same || k >= 0.5f ? &b : &a;
    f32 amount = same ? (f32)a.amount + (f32)(b.amount - a.amount) * k : (f32)g->amount * fabsf(k * 2 - 1);
    const int grade = MagRegionGrade(g->grade); // odaya girince yuklenmisti
    if (grade && amount > 0) v->grade = grade, v->amount = amount / 100.0f;
}
static int MagRegionParticles(void) { // PARTICLES_* ya da -1
    MagRegionLevel a, b;
    f32 k;
    return MagRegionView(&a, &b, &k) ? b.particles : -1;
}
static int MagRegionSound(const char* ref) {
    const int id = ref[0] == '@' ? MagContentOrdinal(ref, MAG_CONTENT_SOUND) : -1;
    return id >= 0 && id < MAG_SOUND_LIMIT && mag_sound_bindings[id][0] ? id : -1;
}
// Bolgenin parcasi varsa odanin muzigi yerine o calar (odanin 'music' kaydi v2.c'de atlanir).
static int MagRegionMusic(void) {
    MagRegionLevel a, b;
    f32 k;
    return MagRegionView(&a, &b, &k) ? MagRegionSound(b.music) : -1;
}
// Bolgenin ortam sesi odaninkinin ustunde ayri bir katmandir: 1,5 saniyede acilir ve kapanir.
static void MagRegionAmbience(f32 dt) {
    MagRegionLevel a, b;
    f32 k;
    const int want = MagRegionView(&a, &b, &k) ? MagRegionSound(b.ambience) : -1;
    int step = (int)(dt * 667.0f + 0.5f), slot = -1;
    bool playing = false;
    if (step < 1) step = 1;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* v = &mag_audio.voices[i];
        if (!v->file[0]) {
            if (slot < 0) slot = i;
            continue;
        }
        if (!(v->flags & MAG_VOICE_REGION)) continue;
        if (want >= 0 && !strcmp(v->file, mag_sound_bindings[want])) {
            playing = true;
            v->gain = v->gain + step > 1000 ? 1000 : v->gain + step;
        } else if ((v->gain -= step) <= 0)
            MAG_CLEAR(*v);
    }
    if (want < 0 || playing || slot < 0 || mag_audio.serial == UINT64_MAX) return;
    MagVoice* v = &mag_audio.voices[slot];
    MAG_CLEAR(*v);
    strcpy_s(v->file, sizeof(v->file), mag_sound_bindings[want]);
    v->serial = ++mag_audio.serial;
    v->bus = AUDIO_AMBIENCE;
    v->loop = true;
    v->pitch = 100;
    v->flags = MAG_VOICE_REGION;
}
// Adimda bir: butun bolgelerin degeri ilerler (oyuncu baska yerde de olsa), duzey degisirse olay calisir.
static void MagRegionsTick(f32 dt) {
    if (!mag_project.region_count || dt <= 0) return;
    for (int i = 0; i < mag_project.region_count; ++i) {
        const MagRegionDef* d = &mag_project.regions[i];
        MagRegionState* s = &mag_regions[i];
        s->carry += d->rate / 60.0f * (f32)(100 + s->percent) / 100.0f * dt;
        const int whole = (int)s->carry;
        i64 v = MagValue(d->value);
        if (whole) {
            s->carry -= (f32)whole;
            const i64 to = v + whole < 0 ? 0 : v + whole > d->maximum ? d->maximum : v + whole;
            if (to != v && v >= 0 && v <= d->maximum) (void)MagSetValue(d->value, to);
        }
        if (v < 0 || v > d->maximum) (void)MagSetValue(d->value, v < 0 ? 0 : d->maximum); // betik ya da diyalog tasirdi
        s->since = fminf(3600, s->since + dt);
        const int level = MagRegionLevelOf(i);
        if (s->started && level == s->level) continue;
        const bool changed = s->started;
        s->before = changed ? s->level : level;
        s->level = level;
        s->since = changed ? 0.0f : 3600.0f;
        s->started = true;
        if (!changed) continue;
        if (i == RoomRegion()) { // muzik: yeni duzeyin parcasi, yoksa odaninki
            const int music = MagRegionMusic() >= 0 ? MagRegionMusic() : mag_when_cache.music;
            if (music >= 0) (void)Music(music);
        }
        MagKitFire(d->event);
    }
    MagRegionAmbience(dt);
}
static f32 MagRegionFactor(int property) {
    int region = -1;
    if (!mag_project.region_count || !MagRegionOf(&region)) return 1;
    const MagRegionDef* d = &mag_project.regions[region];
    const int percent = property == HEALTH ? d->health : property == DAMAGE ? d->damage : property == SPEED ? d->speed : 0;
    return percent ? fmaxf(0, 1.0f + (f32)percent / 100.0f * (f32)MagValue(d->value) / (f32)d->maximum) : 1;
}
static void MagRegionsReset(void) {
    memset(mag_regions, 0, sizeof(mag_regions));
    mag_when_cache.room = INT_MIN;
}
