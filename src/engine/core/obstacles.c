// Gecis ve engel (Eksikler 4): alcak engel, cukur, atlayan ve kacan dusman, kirilabilir nesne. Yalniz genel parcalar;
// oyunun kurallari (atilma haklari, odul) betikte.
//
// Alcak engel: nesnede 'set ad low 1' (LOW ozelligi), karo setinde 'low 5 6', karo katmaninda ya da 'auto' grubunda low,
//   bolme duvarinda sonda low. Yuruyen oyuncu durur, atilan (Bosluk) ustunden gecer. Atilma engelin icinde bitecekse once
//   biraz uzar (en cok 64 piksel x govde), yine sigmazsa engel duvar gibi durdurur: oyuncu engelin icinde kalmaz.
//   Gorusu, vurusu ve atesi kesmez.
// Cukur: alanda 'pit ad [damage N] [fall Olay]', karo setinde/katmaninda pit. Ayagi cukura giren oyuncu duser (0.55 sn),
//   son guvenli yerine doner ve hasar alir (ayar fall_damage, fall_sound). Atilirken dusulmez. Dusman ve govde giremez.
// Atlayan dusman: 'set ad jump 160' (JUMP: en uzun atlayis, piksel). Yol ararken alcak engeli ve cukuru atlayarak gecer.
// Kacan dusman: 'flee ad yaricap x y [x y ...] [done Olay]' (birden cok satir duraklari ekler). Oyuncu yaricapa girince
//   sonraki duraga kosar; son durakta davranis biter, done olayi calisir, dusman artik kendini savunur.
// Kirilabilir nesne: 'break ad can [effect AD|none] [sound @sound.x] [broken @image.x] [keep]'. Vurus, HitLine ve Damage
//   canini azaltir; on ad hurt/death olaylari calisir. Kirilinca 'break' klibi (nesnenin animasyonunda varsa) ya da broken
//   gorseli kalir, yoksa nesne kaybolur; carpismasi kalkar. keep: odaya donunce de kirik kalir.
// Durum: mag_ground, mag_pits, mag_flees, mag_breaks, mag_kept (narrative_state.h; durum + disk).
static void MagKitFire(const char* name); // play_kit.c
static bool MagRunBreakClip(int object, bool live); // v2.c
#define MAG_FALL_SECONDS 0.55f
static int mag_fall_damage = 10; // ayar fall_damage; durum degil
static char mag_fall_sound[64]; // ayar fall_sound (@sound.x); durum degil

// --- Alcak engel ve cukur ------------------------------------------------------------------------------------------------
static bool MagLowRect(f32 x, f32 y, f32 w, f32 d) {
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_objects[i].low && MagBlocksGroup(i, GROUP_ACTOR) &&
            Overlap(x, y, w, d, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d))
            return true;
    return MagTilesRect(x, y, w, d, MAG_TILE_LOW) || MagPartitionRect(x, y, w, d, MAG_TILE_LOW);
}
// Bolme duvari a'dan b'ye giden w x d kutusunu (yol arama) ya da cizgiyi (gorus: w = d = 0) kesiyor mu.
static bool MagPartitionPath(f32 ax, f32 ay, f32 bx, f32 by, f32 w, f32 d, int block) {
    const MagWallLook* l = MagWallLookNow();
    f32 t = MagPartitionThick(l, mag_wall > 0), grow = w > 0 ? 0.01f : 1.0f; // duvara yaslanmak kesmez
    for (int i = 0; i < mag_wall_cache.part_count; ++i) {
        if (!MagPartitionStops(&mag_wall_cache.parts[i], block)) continue;
        MagProp box = {0};
        MagPartitionBox(&mag_wall_cache.parts[i], t, &box.x, &box.y, &box.w, &box.d);
        box.x -= w - grow;
        box.y -= d - grow;
        box.w += w - 2 * grow;
        box.d += d - 2 * grow;
        if (MagSegmentBox(ax, ay, bx, by, &box)) return true;
    }
    return false;
}
static int MagPitIndex(int object) {
    for (int i = 0; i < mag_pit_count; ++i)
        if (mag_pits[i].object == object && MagObjectIndex(object) >= 0) return i;
    return -1;
}
// Nokta cukurda mi: 0 hayir, 1..n cukur alani, -1 cukur hucresi.
static int MagPitAt(f32 x, f32 y) {
    for (int i = 0; i < mag_pit_count; ++i) {
        int id = MagObjectIndex(mag_pits[i].object);
        if (id < 0) continue;
        const MagProp* p = &mag_props[id];
        if (x >= p->x && y >= p->y && x < p->x + p->w && y < p->y + p->d) return i + 1;
    }
    return MagTilesRect(x, y, 0.5f, 0.5f, MAG_TILE_PIT) ? -1 : 0;
}
static bool MagPitRect(f32 x, f32 y, f32 w, f32 d) {
    for (int i = 0; i < mag_pit_count; ++i) {
        int id = MagObjectIndex(mag_pits[i].object);
        if (id >= 0 && Overlap(x, y, w, d, mag_props[id].x, mag_props[id].y, mag_props[id].w, mag_props[id].d)) return true;
    }
    return false;
}
// Dusmanin bir eksende ilerlemesi: cukur alaninin kenarinda durur (zaten icindeyse cikabilir).
static f32 MagPitSweep(f32 at, f32 next, f32 size, f32 cross, f32 cross_size, bool horizontal) {
    for (int i = 0; i < mag_pit_count && next != at; ++i) {
        int id = MagObjectIndex(mag_pits[i].object);
        if (id < 0) continue;
        const MagProp* p = &mag_props[id];
        f32 a = horizontal ? p->x : p->y, b = a + (horizontal ? p->w : p->d), c = horizontal ? p->y : p->x,
            e = c + (horizontal ? p->d : p->w);
        if (cross >= e || cross + cross_size <= c) continue;
        if (next > at && a >= at + size - 0.001f && next + size > a) next = a - size;
        if (next < at && b <= at + 0.001f && next < b) next = b;
    }
    return next;
}
// Oyuncu (x, y) konumunda serbest mi: duvar, karo, bolme duvari, cukur ve engelleyen nesneler.
static bool MagPlayerFree(f32 x, f32 y) {
    f32 w = mag_player.width, h = mag_player.height, fy = y + h * 0.8f, fh = h * 0.2f;
    if (x < mag_wall || y < mag_wall_top || x + w > mag_world_w - mag_wall || y + h > mag_world_h - mag_wall_bottom ||
        MagTilesRect(x, fy, w, fh, MAG_BLOCK_ACTOR) || MagPartitionRect(x, fy, w, fh, MAG_BLOCK_ACTOR) ||
        MagPitRect(x, fy, w, fh))
        return false;
    for (int i = 0; i < mag_prop_count; ++i)
        if (MagBlocksGroup(i, GROUP_ACTOR) &&
            Overlap(x, fy, w, fh, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d))
            return false;
    return true;
}
// (x, y)'ye en yakin serbest yer: 8 piksel adimli halkalar, en cok 384 piksel. Kayit ve cukurdan donus kullanir.
static bool MagPlayerNearest(f32* x, f32* y) {
    for (int ring = 0; ring <= 48; ++ring)
        for (int k = 0; k < (ring ? ring * 8 : 1); ++k) {
            int side = ring ? k / (ring * 2) : 0, along = ring ? k % (ring * 2) - ring : 0;
            int dx = side == 0 ? along : side == 1 ? ring : side == 2 ? -along : -ring;
            int dy = side == 0 ? -ring : side == 1 ? along : side == 2 ? ring : -along;
            f32 px = *x + (f32)(dx * 8), py = *y + (f32)(dy * 8);
            if (!MagPlayerFree(px, py)) continue;
            *x = px;
            *y = py;
            return true;
        }
    return false;
}
// Atilma baslarken: engelin ustunden gecilecek mi ve atilma ne kadar uzayacak (mag_dodge_time hazir, hiz piksel/sn).
static void MagDashPlan(f32 speed, f32 dt) {
    mag_ground.air = true;
    if (dt <= 0 || speed <= 0) return;
    f32 x = mag_player.x, y = mag_player.y, w = mag_player.width, foot = mag_player.height * 0.2f,
        rise = mag_player.height * 0.8f;
    for (f32 left = mag_dodge_time; left > 0; left -= dt) {
        f32 move = fminf(dt, left) * speed;
        MagSweepFeet(&x, &y, mag_dodge_x * move, mag_dodge_y * move, true);
    }
    if (!MagLowRect(x, y + rise, w, foot)) return;
    int extra = (int)ceilf(64 * MagBodyScale() / (speed * dt));
    for (int k = 1; k <= extra; ++k) {
        f32 bx = x, by = y;
        MagSweepFeet(&x, &y, mag_dodge_x * speed * dt, mag_dodge_y * speed * dt, true);
        if (x == bx && y == by) break; // duvara dayandi
        if (!MagLowRect(x, y + rise, w, foot)) {
            mag_dodge_time += (f32)k * dt;
            return;
        }
    }
    mag_ground.air = false; // otesi bos degil: alcak engel bu atilmada duvar gibi
}
static void MagDashLand(void) {
    f32 rise = mag_player.height * 0.8f;
    // Hareketli bir engel araya girdiyse: son guvenli yer.
    if (mag_ground.air && mag_ground.safe &&
        MagLowRect(mag_player.x, mag_player.y + rise, mag_player.width, mag_player.height * 0.2f)) {
        mag_player.x = mag_ground.safe_x;
        mag_player.y = mag_ground.safe_y;
    }
    mag_ground.air = false;
}
static void MagFallStart(int pit) {
    const MagPit* p = pit > 0 && pit <= mag_pit_count ? &mag_pits[pit - 1] : NULL;
    mag_ground.fall = MAG_FALL_SECONDS;
    mag_ground.damage = p && p->damage >= 0 ? p->damage : mag_fall_damage;
    if (mag_melee.step) MagMeleeStop();
    mag_attack_request = mag_dodge_request = mag_swing_pending = mag_swing_running = false;
    int sound = mag_fall_sound[0] ? MagContentOrdinal(mag_fall_sound, MAG_CONTENT_SOUND) : -1;
    if (sound >= 0) (void)Sound(sound);
    if (p && p->event[0]) MagKitFire(p->event);
}
static void MagFallEnd(void) {
    mag_ground.fall = 0;
    mag_ground.lock = 0.25f;
    f32 x = mag_ground.safe ? mag_ground.safe_x : mag_player.x, y = mag_ground.safe ? mag_ground.safe_y : mag_player.y;
    if (MagPlayerNearest(&x, &y)) {
        mag_player.x = x;
        mag_player.y = y;
    }
    mag_invulnerable = 0;
    if (mag_ground.damage > 0) (void)MagHurt(mag_ground.damage); // dovus yoksa yalniz geri doner
    mag_invulnerable = fmaxf(mag_invulnerable, 0.8f);
}
// Adim sonunda (exploration.c): dusme ve son guvenli yer.
static void MagTickGround(f32 dt) {
    if (dt <= 0 || !mag_player.active || mag_modal_frame || Talking() || MiniActive() || MagTransitioning()) return;
    mag_ground.lock = fmaxf(0, mag_ground.lock - dt);
    if (mag_ground.fall > 0) {
        mag_ground.fall = fmaxf(0, mag_ground.fall - dt);
        if (mag_ground.fall == 0) MagFallEnd();
        return;
    }
    if (mag_dodge_time > 0 || (mag_combat_enabled && mag_health <= 0)) return;
    f32 h = mag_player.height, fy = mag_player.y + h * 0.8f, fh = h * 0.2f;
    int pit = MagPitAt(mag_player.x + mag_player.width * 0.5f, fy + fh * 0.5f);
    if (pit) {
        MagFallStart(pit);
        return;
    }
    // Guvenli yer cukurun kenarindan 12 piksel uzakta: donen oyuncu basili tusla hemen yeniden dusmesin.
    if (!MagPitRect(mag_player.x - 12, fy - 12, mag_player.width + 24, fh + 24) &&
        !MagTilesRect(mag_player.x - 12, fy - 12, mag_player.width + 24, fh + 24, MAG_TILE_PIT) &&
        !MagLowRect(mag_player.x, fy, mag_player.width, fh)) {
        mag_ground.safe = true;
        mag_ground.safe_x = mag_player.x;
        mag_ground.safe_y = mag_player.y;
    }
}
// Cizim: dusen oyuncu kuculerek kaybolur (1: normal).
static f32 MagFallShrink(void) {
    return mag_ground.fall > 0 ? fmaxf(0.05f, mag_ground.fall / MAG_FALL_SECONDS) : 1;
}
bool Pit(int area, int damage) {
    int id = MagObjectIndex(area), k = MagPitIndex(area);
    if (id < 0 || !mag_objects[id].trigger || damage < -1 || damage > 1000000) return false;
    if (k < 0) {
        for (k = 0; k < mag_pit_count && MagObjectSlot(mag_pits[k].object) >= 0; ++k); // yok olmus alanin yeri
        if (k == MAG_PIT_LIMIT) return false;
        if (k == mag_pit_count) ++mag_pit_count;
        MAG_CLEAR(mag_pits[k]);
    }
    mag_pits[k].object = area;
    mag_pits[k].damage = damage;
    return true;
}

// --- Kirilabilir nesne -----------------------------------------------------------------------------------------------------
static int MagBreakIndex(int object) {
    for (int i = 0; i < mag_break_count; ++i)
        if (mag_breaks[i].object == object && MagObjectIndex(object) >= 0) return i;
    return -1;
}
static MagBreakable* MagBreakAt(int id) { // saglam kirilabilir nesne
    if (!mag_break_count || id < 0 || !mag_objects[id].active || mag_objects[id].hidden) return NULL;
    int k = MagBreakIndex(mag_objects[id].handle);
    return k >= 0 && mag_breaks[k].life > 0 ? &mag_breaks[k] : NULL;
}
bool Breakable(int object, int health) {
    int id = MagObjectIndex(object), k = MagBreakIndex(object);
    if (id < 0 || mag_objects[id].trigger || mag_doors[id].active || mag_enemies[id].defined || health < 1 || health > 1000000)
        return false;
    if (k < 0) {
        for (k = 0; k < mag_break_count && MagObjectSlot(mag_breaks[k].object) >= 0; ++k);
        if (k == MAG_BREAK_LIMIT) return false;
        if (k == mag_break_count) ++mag_break_count;
        MAG_CLEAR(mag_breaks[k]);
        mag_breaks[k].effect = PARTICLES_DEBRIS + 1;
    }
    mag_breaks[k].object = object;
    mag_breaks[k].life = mag_breaks[k].maximum = health;
    return true;
}
static bool MagBreakKept(u32 key) {
    for (int i = 0; i < mag_kept_count; ++i)
        if (mag_kept[i] == key) return true;
    return false;
}
// Kirik hale gecis. live: oyunda simdi kirildi (ses, parcacik, iz); degilse odaya donuste sessizce kirik kurulur.
static void MagBreakApply(MagBreakable* b, bool live) {
    int id = MagObjectIndex(b->object);
    if (id < 0) return;
    MagProp* p = &mag_props[id];
    b->life = 0;
    mag_objects[id].group = GROUP_DECOR;
    mag_objects[id].low = false;
    if (live) {
        f32 cx = p->x + p->w * 0.5f, cy = p->y + p->d - p->height * 0.5f;
        if (b->effect) (void)Particles(b->effect - 1, cx, cy, 0);
        if (b->anim) (void)MagSpotFire(b->anim - 1, cx, cy, p->y + p->d + 0.5f);
        if (b->sound) (void)SoundAt(b->sound - 1, cx, cy);
        if (b->key && !MagBreakKept(b->key) && mag_kept_count < MAG_KEEP_LIMIT) mag_kept[mag_kept_count++] = b->key;
    }
    if (MagRunBreakClip(b->object, live)) return; // son karesi yerde kalir
    int image = b->broken ? MagLoadImage(MagContentFileAt(MAG_CONTENT_IMAGE, b->broken - 1)) : -1;
    if (image >= 0) {
        p->image = image;
        p->layer = -1; // parcalarin ustunden yurunur
    } else
        mag_objects[id].hidden = true;
}
static bool MagBreakHit(int id, int damage) {
    MagBreakable* b = MagBreakAt(id);
    if (!b || damage < 1) return false;
    b->life = damage >= b->life ? 0 : b->life - damage;
    b->flash = 0.15f;
    MagHitFeedback();
    if (!b->life) MagBreakApply(b, true);
    return true;
}
static void MagTickBreaks(f32 dt) {
    for (int i = 0; i < mag_break_count; ++i) mag_breaks[i].flash = fmaxf(0, mag_breaks[i].flash - dt);
}
// Vurulan nesne titrer.
static f32 MagBreakShake(int id) {
    MagBreakable* b = MagBreakAt(id);
    return b && b->flash > 0 ? (((int)(b->flash * 40) & 1) ? 2.0f : -2.0f) : 0;
}
// Vurusun hedefi (dusman ya da kirilabilir nesne): yaya ve menzile girecek nokta, yari en. Hedef degilse false.
static bool MagHitTarget(int i, f32 px, f32 py, f32* tx, f32* ty, f32* half) {
    const MagProp* p = &mag_props[i];
    if (MagEnemyLife(mag_objects[i].handle) > 0 && MagBehaviorTarget(i) && !mag_enemies[i].surrendered) {
        *tx = p->x + p->w * 0.5f;
        *ty = p->y + p->d;
        *half = p->w * 0.5f;
        return true;
    }
    if (!MagBreakAt(i)) return false;
    *tx = Clamp(px, p->x, p->x + p->w); // genis sandik: en yakin kenari
    *ty = Clamp(py, p->y, p->y + p->d);
    *half = 0;
    return true;
}

// --- Kacan dusman ----------------------------------------------------------------------------------------------------------
static MagFlee* MagFleeOf(int object) {
    for (int i = 0; i < mag_flee_count; ++i)
        if (mag_flees[i].object == object && MagObjectIndex(object) >= 0) return &mag_flees[i];
    return NULL;
}
bool Flee(int object, f32 x, f32 y, f32 radius) {
    int i = MagObjectIndex(object);
    if (i < 0 || !isfinite(radius) || radius <= 0 || radius > 10000 || !MagNavPoint(i, x, y)) return false;
    MagFlee* f = MagFleeOf(object);
    if (f && mag_agents[i].mode != BEHAVIOR_FLEE) f->count = 0; // onceki yol bitti: yeni yol
    if (!f) {
        int k = 0;
        while (k < mag_flee_count && MagObjectSlot(mag_flees[k].object) >= 0) ++k;
        if (k == MAG_FLEE_LIMIT) return false;
        if (k == mag_flee_count) ++mag_flee_count;
        f = &mag_flees[k];
        MAG_CLEAR(*f);
    }
    if (f->count == MAG_FLEE_POINTS) return false;
    if (mag_agents[i].mode != BEHAVIOR_FLEE) {
        i = MagBindBehavior(object);
        if (i < 0) return false;
        mag_agents[i].mode = BEHAVIOR_FLEE;
        mag_agents[i].state = BEHAVIOR_IDLE;
        f->done[0] = 0;
    }
    f->object = object;
    f->radius = radius;
    f->x[f->count] = x;
    f->y[f->count++] = y;
    return true;
}
