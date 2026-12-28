// Yoldaslar (companions.h): oda degisince kim gelir, kim nerede bekler. v2.c icinden, oda kayitlarindan once eklenir.
// Baska odaya gelen yoldas kendi odasinin kaydiyla kurulur (spawn, on, talk, bark, set, layer, read): konusmasi, olaylari ve
// adi (Find) her odada ayni calisir. Oyuncuya engel olmaz, vurulmaz, saldirmaz; geride kalirsa yanina gelir.
static bool mag_party_skip[MAG_PARTY]; // oda kurulurken: bu odanin kaydi atlandi (baska yerde bekliyor, oldu); durum degil
static const char* mag_party_only; // yalniz bu adin kayitlari uygulaniyor (baska odadan gelen yoldas)
static f32 mag_spawn_companion; // MagSpawnWith: sablondaki 'companion'; ad verilince uygulanir
static const MagCompanion* MagPartyAt(int slot) {
    if (!mag_party_count || slot < 0) return NULL;
    for (int k = 0; k < mag_party_count; ++k)
        if (mag_party[k].object && mag_party[k].object == mag_objects[slot].handle &&
            (mag_party[k].mode == MAG_PARTY_FOLLOWS || mag_party[k].mode == MAG_PARTY_WAITS))
            return &mag_party[k];
    return NULL;
}
static int MagPartyNamed(const char* name) {
    for (int k = 0; k < mag_party_count; ++k)
        if (!strcmp(mag_party[k].name, name)) return k;
    return -1;
}
int Companion(const char* name) {
    const int k = name ? MagPartyNamed(name) : -1;
    if (k < 0) return 0;
    return mag_party[k].mode == MAG_PARTY_DEAD || (mag_party[k].object && MagEnemyValid(MagObjectIndex(mag_party[k].object)) &&
                                                   MagEnemyLife(mag_party[k].object) <= 0)
               ? -1
           : mag_party[k].mode <= MAG_PARTY_WAITS ? mag_party[k].mode
                                                  : 0;
}
static f32 MagPartyGap(int k) { // birden cok yoldas ust uste durmaz
    int before = 0;
    for (int i = 0; i < k; ++i) before += mag_party[i].mode == MAG_PARTY_FOLLOWS;
    return 64.0f + 40.0f * (f32)before;
}
static void MagPartyArrive(void);
static void MagPartyBehave(int k) {
    MagCompanion* c = &mag_party[k];
    c->apart = 0;
    if (c->mode == MAG_PARTY_FOLLOWS)
        (void)MagFollowPlayer(c->object, MagPartyGap(k));
    else
        (void)MagStopBehavior(c->object);
}
// COMPANION: 1 oyuncuyla gelir, 2 oldugu yerde bekler, 0 ayrilir (bu odada kalir, sonra kendi odasina doner).
static bool MagPartySet(int object, int mode) {
    const int slot = MagObjectSlot(object);
    if (slot < 0 || !mag_enemies[slot].defined) return MagEventFail("COMPANION: ONLY A CREATURE CAN BE A COMPANION");
    int k = 0;
    while (k < mag_party_count && mag_party[k].object != object) ++k;
    if (k == mag_party_count) {
        if (!mode) return true;
        const char* name = NULL;
        for (int i = 0; i < mag_layout_count; ++i)
            if (mag_layout_handles[i] == object) name = mag_layout_names[i];
        const int old = name ? MagPartyNamed(name) : -1;
        if (!name || mag_room_current != MagDataRoom)
            return MagEventFail("COMPANION: PLACE THE CREATURE IN A ROOM AND GIVE IT A NAME");
        if (old >= 0) return MagEventFail("COMPANION: THERE IS ALREADY A COMPANION WITH THIS NAME");
        if (k == MAG_PARTY) return MagEventFail("COMPANION: AT MOST 16");
        MagCompanion* c = &mag_party[mag_party_count++];
        MAG_CLEAR(*c);
        strcpy_s(c->name, sizeof(c->name), name);
        c->home = MAG_ROOM_BASE - mag_room_id + 1;
        c->tpl = mag_enemies[slot].template_id - 1;
        c->object = object;
    }
    MagCompanion* c = &mag_party[k];
    if (c->mode == MAG_PARTY_DEAD) return false;
    const int want = mode ? mode : MAG_PARTY_HOME;
    if (c->mode == want) return true;
    c->mode = want;
    c->room = MAG_ROOM_BASE - mag_room_id + 1;
    MagPartyBehave(k);
    return true;
}
bool SetCompanion(const char* name, int mode) { // uzaktaki de: cagrilan gelir (1), ayrilan evine doner (0)
    if (!name || mode < 0 || mode > 2) return MagEventFail("SETCOMPANION: name AND mode 0..2");
    int object = -1;
    for (int i = 0; i < mag_layout_count; ++i)
        if (!strcmp(mag_layout_names[i], name) && MagObjectSlot(mag_layout_handles[i]) >= 0) object = mag_layout_handles[i];
    if (object >= 0) return MagPartySet(object, mode);
    const int k = MagPartyNamed(name);
    if (k < 0 || mag_party[k].mode == MAG_PARTY_DEAD || mode == 2) {
        char text[96];
        sprintf_s(text, sizeof(text), "SETCOMPANION: %.32s IS NOT IN THIS ROOM", name);
        return MagEventFail(text);
    }
    mag_party[k].mode = mode ? MAG_PARTY_FOLLOWS : MAG_PARTY_HOME;
    mag_party[k].room = 0;
    if (mode && mag_room_current == MagDataRoom && mag_player.active) MagPartyArrive();
    return true;
}
static int MagPartyMode(int object) {
    const MagCompanion* c = MagPartyAt(MagObjectSlot(object));
    return c ? c->mode : 0;
}
// Oyuncunun cevresinde bos ve ona giden yolu acik yer; yoksa oyuncunun ayaginin dibi (yoldas oyuncuya engel degildir).
static void MagPartySpot(int slot, int turn, f32* out_x, f32* out_y) {
    static const f32 rings[] = {48, 70, 100, 34, 140, 190};
    static const f32 back[4] = {-90, 0, 180, 90}; // oyuncunun arkasi: asagi, sol, sag, yukari bakis
    MagProp* p = &mag_props[slot];
    const f32 cx = mag_player.x + mag_player.width * 0.5f - p->w * 0.5f, cy = mag_player.y + mag_player.height - p->d,
              k = MagBodyScale();
    p->x = cx, p->y = cy;
    *out_x = cx, *out_y = cy;
    for (int r = 0; r < (int)(sizeof(rings) / sizeof(rings[0])); ++r)
        for (int i = 0; i < 12; ++i) {
            const f32 angle =
                (back[mag_direction & 3] + (f32)turn * 50 + (f32)((i + 1) / 2) * (i & 1 ? 30.0f : -30.0f)) * 0.0174532925f;
            const f32 x = cx + cosf(angle) * rings[r] * k, y = cy + sinf(angle) * rings[r] * k;
            bool taken = false;
            for (int m = 0; m < mag_party_count; ++m) { // baska yoldasin ustune degil
                const int other = mag_party[m].object ? MagObjectIndex(mag_party[m].object) : -1;
                taken |=
                    other >= 0 && other != slot &&
                    Overlap(x, y, p->w, p->d, mag_props[other].x, mag_props[other].y, mag_props[other].w, mag_props[other].d);
            }
            if (taken || !MagObjectFits(slot, x, y, p->w, p->d) || !MagNavClear(slot, cx, cy, x, y)) continue;
            *out_x = x, *out_y = y;
            return;
        }
}
static void MagPartyNear(int k) {
    const int slot = MagObjectIndex(mag_party[k].object);
    if (slot < 0 || !mag_player.active) return;
    f32 x, y;
    MagPartySpot(slot, k, &x, &y);
    mag_props[slot].x = x, mag_props[slot].y = y;
    mag_objects[slot].direction = (MagDirection)mag_direction;
    mag_party[k].apart = 0;
}
// Oyuncu odaya yerlesti (kapi, ara sahne): gelenler yanina.
static void MagPartyGather(void) {
    for (int k = 0; k < mag_party_count; ++k)
        if (mag_party[k].mode == MAG_PARTY_FOLLOWS) MagPartyNear(k);
}
// Oda kapanirken: canlari ve yerleri saklanir.
static void MagPartyLeave(void) {
    for (int k = 0; k < mag_party_count; ++k) {
        MagCompanion* c = &mag_party[k];
        const int slot = c->object ? MagObjectSlot(c->object) : -1;
        if (slot >= 0) {
            c->life = mag_enemies[slot].life;
            c->x = mag_props[slot].x, c->y = mag_props[slot].y;
            if (c->life <= 0) c->mode = MAG_PARTY_DEAD;
        } else if (c->object && c->mode != MAG_PARTY_HOME)
            c->mode = MAG_PARTY_HOME; // Remove ile kaldirildi: kendi odasinin kaydi yeniden kurar
        if (c->object && c->mode == MAG_PARTY_FOLLOWS) c->room = 0;
        c->object = 0;
    }
}
// Oda dosyasinin kaydi bir yoldasi mi anlatiyor? -1 hayir; k: bu odada olmali (yerini verir); -2: atlanir, baska yerde.
static int MagPartyRecord(const char* name, int tpl, f32* x, f32* y) {
    const int room = MAG_ROOM_BASE - mag_room_id + 1, k = MagPartyNamed(name);
    if (k < 0 || (mag_party[k].home != room && mag_party[k].tpl != tpl)) return -1;
    MagCompanion* c = &mag_party[k];
    if (c->mode == MAG_PARTY_HOME) return -1;
    if (c->mode == MAG_PARTY_DEAD || (c->mode == MAG_PARTY_WAITS && c->room != room) || c->object) {
        mag_party_skip[k] = true;
        return -2;
    }
    const bool waits = c->mode == MAG_PARTY_WAITS;
    *x = waits ? c->x : mag_player.x;
    *y = waits ? c->y - 32 : mag_player.y;
    return k;
}
// Kaydi okunan nesne: yoldassa canini ve isini alir; degilse sablonun 'companion' degeri uygulanir (ilk karsilasma).
static void MagPartyBorn(int k, int object) {
    if (k < 0) {
        const int mode = (int)mag_spawn_companion;
        int named = 0;
        while (named < mag_party_count && strcmp(mag_party[named].name, mag_layout_names[mag_layout_count - 1])) ++named;
        if (mode && named == mag_party_count) (void)MagPartySet(object, mode); // ayrilmis (HOME) olan yeniden katilmaz
        if (named < mag_party_count && mag_party[named].mode == MAG_PARTY_HOME && !mag_party[named].object &&
            mag_party[named].home == MAG_ROOM_BASE - mag_room_id + 1)
            mag_party[named].object = object; // geri cagrilabilir
        return;
    }
    MagCompanion* c = &mag_party[k];
    const int slot = MagObjectIndex(object);
    c->object = object;
    c->room = MAG_ROOM_BASE - mag_room_id + 1;
    if (c->life > 0 && c->life <= mag_enemies[slot].maximum) mag_enemies[slot].life = c->life;
    if (c->mode == MAG_PARTY_WAITS)
        mag_props[slot].x = c->x, mag_props[slot].y = c->y;
    else
        MagPartyNear(k);
    MagPartyBehave(k);
}
static bool MagPartySkips(const char* word, const char* name) { // odanin bu satiri burada olmayan yoldasin mi?
    if (mag_party_only) {
        static const char* words[] = {"spawn", "on", "talk", "bark", "set", "layer", "read"};
        for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
            if (!strcmp(word, words[i])) return strcmp(name, mag_party_only) != 0;
        return true;
    }
    if (!mag_party_count || !strcmp(word, "spawn") || !strcmp(word, "door") || !strcmp(word, "music") || !strcmp(word, "area"))
        return false;
    const int k = MagPartyNamed(name);
    return k >= 0 && mag_party_skip[k];
}
static bool MagRoomRecords(const char* file, bool before);
// Odanin kendi kayitlarindan sonra: bu odada kaydi olmayan yoldaslar kendi odalarinin kaydiyla gelir.
static void MagPartyArrive(void) {
    const int room = MAG_ROOM_BASE - mag_room_id + 1;
    for (int k = 0; k < mag_party_count; ++k) {
        MagCompanion* c = &mag_party[k];
        if (c->object || !(c->mode == MAG_PARTY_FOLLOWS || (c->mode == MAG_PARTY_WAITS && c->room == room))) continue;
        const char* file = MagContentFileAt(MAG_CONTENT_ROOM, c->home - 1);
        if (!file) continue;
        mag_party_only = c->name;
        (void)MagRoomRecords(file, false);
        mag_party_only = NULL;
        if (!c->object) c->mode = MAG_PARTY_HOME; // kaydi silinmis (oyun guncellendi)
    }
}
// Geride kalan yetisir: uzun sure uzaksa ve ekranda degilse (ya da yolu hic yoksa) yanina konur.
static void MagPartyTick(void) {
    for (int k = 0; k < mag_party_count; ++k) {
        MagCompanion* c = &mag_party[k];
        const int slot = c->mode == MAG_PARTY_FOLLOWS && c->object ? MagObjectIndex(c->object) : -1;
        if (slot < 0 || !mag_player.active || mag_kit.hidden || mag_objects[slot].hidden || mag_enemies[slot].life <= 0) continue;
        const MagProp* p = &mag_props[slot];
        const f32 x = p->x + p->w * 0.5f, y = p->y + p->d, dx = mag_player.x + mag_player.width * 0.5f - x,
                  dy = mag_player.y + mag_player.height - y, limit = MagPartyGap(k) * 3 * MagBodyScale();
        c->apart = dx * dx + dy * dy > limit * limit ? min(c->apart + 1, 100000) : 0;
        const f32 zoom = MagCameraZoom(), sx = (x - MagRenderCameraX()) * zoom, sy = (y - MagRenderCameraY()) * zoom;
        const bool seen = sx > -40 && sy > 0 && sx < (f32)mag_view_w + 40 && sy < (f32)mag_view_h + p->height * zoom + 40;
        if (c->apart > 480 || (c->apart > 90 && !seen)) MagPartyNear(k);
    }
}
static f32 MagPartySpeed(int slot, f32 speed) { // gameplay.c: oyuncuya ayak uydurur, geride kalinca hizlanir
    const MagCompanion* c = MagPartyAt(slot);
    if (!c || c->mode != MAG_PARTY_FOLLOWS) return speed;
    const f32 pace = MagRunning() ? mag_player.run_speed : mag_player.walk_speed;
    return fmaxf(speed, c->apart ? fmaxf(pace, mag_player.run_speed) * 1.1f : pace);
}
static bool MagPartyValidate(const MagCompanion* p, int count) { // yuklenen kayit (snapshot_codec.c)
    if (count < 0 || count > MAG_PARTY) return false;
    for (int k = 0; k < count; ++k)
        if (!p[k].name[0] || !memchr(p[k].name, 0, sizeof(p[k].name)) || p[k].home < 1 || p[k].home > MAG_CONTENT_LIMIT ||
            p[k].room < 0 || p[k].room > MAG_CONTENT_LIMIT || p[k].mode < MAG_PARTY_FOLLOWS || p[k].mode > MAG_PARTY_DEAD ||
            !isfinite(p[k].x) || !isfinite(p[k].y) || p[k].life < 0 || p[k].apart < 0)
            return false;
    return true;
}
