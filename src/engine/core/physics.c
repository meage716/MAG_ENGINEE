// Kucuk belirlenimci fizik (27.7). Govde = oda nesnesi + hiz. Oda kaydi 'body ad [mass M] [friction F] [bounce B] [fixed]'
// nesneyi govde yapar (varsayilan: kutle 1, surtunme 600 px/sn^2, sekme 0, itilebilir). Oyuncu yururken itilebilir govdeyi
// iter (agir govde yavas gider, oyuncu onun hizinda), betik Push(nesne, vx, vy) ile firlatir, Body(nesne, kutle) koddan
// govde kurar. Alan kaydi 'force alan fx fy [friction YUZDE]' alanin icindeki govdelere ivme verir (egim, ruzgar) ve
// surtunmeyi carpar (buz: 10). Govde bir alana girince alanin giris olayi da calisir (bulmaca plakasi; world_objects.c).
// Carpisma ayak kutusuyla: duvarlar, tilemap, bolme duvari, engelleyen nesneler, oyuncu. Durum: mag_bodies/mag_forces
// (narrative_state.h, durum + disk); geri sarma ve kayit ayni sonucu verir. Gocdeler kutu; daire yok.
static int MagBodyIndex(int object) {
    if (MagObjectIndex(object) < 0) return -1;
    for (int i = 0; i < mag_body_count; ++i)
        if (mag_bodies[i].object == object) return i;
    return -1;
}
static bool MagBodyFits(int id, f32 x, f32 y) {
    const MagProp* p = &mag_props[id];
    if (!isfinite(x) || !isfinite(y) || x < mag_wall || y < mag_wall_top || x + p->w > mag_world_w - mag_wall ||
        y + p->d > mag_world_h - mag_wall_bottom)
        return false;
    if (MagTilesRect(x, y, p->w, p->d, MAG_BLOCK_ACTOR) || MagPartitionRect(x, y, p->w, p->d, MAG_BLOCK_ACTOR) ||
        MagPitRect(x, y, p->w, p->d))
        return false;
    MagGroup group = mag_objects[id].group;
    for (int i = 0; i < mag_prop_count; ++i)
        if (i != id && MagBlocksGroup(i, group) &&
            Overlap(x, y, p->w, p->d, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d))
            return false;
    return !mag_player.active || !mag_collision_groups[group][GROUP_ACTOR] ||
           !Overlap(x, y, p->w, p->d, mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                    mag_player.height * 0.2f);
}
// Eksen boyunca en cok 'd' kadar ilerler (sigmazsa ikili aramayla en uzak yere); gercek ilerlemeyi dondurur.
static f32 MagBodySlide(int id, f32 d, bool horizontal) {
    MagProp* p = &mag_props[id];
    if (!d || !isfinite(d)) return 0;
    f32 x = p->x, y = p->y;
    f32 lo = 0, hi = 1;
    if (MagBodyFits(id, horizontal ? x + d : x, horizontal ? y : y + d))
        lo = 1;
    else
        for (int k = 0; k < 12; ++k) {
            f32 mid = (lo + hi) * 0.5f;
            if (MagBodyFits(id, horizontal ? x + d * mid : x, horizontal ? y : y + d * mid))
                lo = mid;
            else
                hi = mid;
        }
    f32 moved = d * lo;
    if (horizontal)
        p->x = x + moved;
    else
        p->y = y + moved;
    return moved;
}
// Oyuncunun ayak kutusu (x, y, w, d) bu adimda (dx, dy) ilerlemek isterken degdigi itilebilir govdeleri iter (MagMoveFeet).
static void MagBodiesPush(f32 x, f32 y, f32 w, f32 d, f32 dx, f32 dy, bool air) {
    if (!mag_body_count || (!dx && !dy)) return;
    for (int k = 0; k < mag_body_count; ++k) {
        MagBody* b = &mag_bodies[k];
        int id = MagObjectIndex(b->object);
        if (id < 0 || b->fixed || (air && mag_objects[id].low)) continue; // ustunden atlanan govde itilmez
        const MagProp* p = &mag_props[id];
        if (!Overlap(x + dx, y + dy, w, d, p->x, p->y, p->w, p->d)) continue;
        f32 m = b->mass > 1 ? b->mass : 1;
        if (dx && Overlap(x + dx, y, w, d, p->x, p->y, p->w, p->d)) MagBodySlide(id, dx / m, true);
        if (dy && Overlap(x, y + dy, w, d, p->x, p->y, p->w, p->d)) MagBodySlide(id, dy / m, false);
    }
}
static void MagTickBodies(f32 dt) {
    if (dt <= 0 || mag_modal_frame || Talking() || MiniActive() || MagTransitioning() || !mag_body_count) return;
    int at = 0; // olen nesnelerin govdeleri atilir
    for (int k = 0; k < mag_body_count; ++k)
        if (MagObjectSlot(mag_bodies[k].object) >= 0) mag_bodies[at++] = mag_bodies[k];
    mag_body_count = at;
    for (int k = 0; k < mag_body_count; ++k) {
        MagBody* b = &mag_bodies[k];
        int id = MagObjectIndex(b->object);
        if (b->fixed || id < 0) { // sabit ya da odadan cekilmis
            b->vx = b->vy = 0;
            continue;
        }
        MagProp* p = &mag_props[id];
        f32 friction = b->friction;
        for (int f = 0; f < mag_force_count; ++f) {
            int a = MagObjectIndex(mag_forces[f].object);
            if (a < 0 || !Overlap(p->x, p->y, p->w, p->d, mag_props[a].x, mag_props[a].y, mag_props[a].w, mag_props[a].d))
                continue;
            b->vx += mag_forces[f].fx * dt;
            b->vy += mag_forces[f].fy * dt;
            friction = friction * (f32)mag_forces[f].friction / 100.0f;
        }
        if (b->vx || b->vy) {
            f32 want = b->vx * dt, moved = MagBodySlide(id, want, true);
            if (fabsf(moved) + 0.0001f < fabsf(want)) b->vx = -b->vx * b->bounce;
            want = b->vy * dt;
            moved = MagBodySlide(id, want, false);
            if (fabsf(moved) + 0.0001f < fabsf(want)) b->vy = -b->vy * b->bounce;
        }
        f32 speed = sqrtf(b->vx * b->vx + b->vy * b->vy), slow = friction * dt;
        if (speed <= slow || speed < 0.01f)
            b->vx = b->vy = 0;
        else {
            f32 k_ = (speed - slow) / speed;
            b->vx *= k_;
            b->vy *= k_;
        }
    }
}
// Bir govdenin bir alanin icinde olup olmadigi (tetikler bunu oyuncu gibi sayar).
static bool MagBodyInside(const MagProp* area) {
    for (int k = 0; k < mag_body_count; ++k) {
        int id = MagObjectIndex(mag_bodies[k].object);
        if (id >= 0 &&
            Overlap(mag_props[id].x, mag_props[id].y, mag_props[id].w, mag_props[id].d, area->x, area->y, area->w, area->d))
            return true;
    }
    return false;
}
static bool MagBodyAdd(int object, f32 mass, f32 friction, f32 bounce, bool fixed) {
    int id = MagObjectIndex(object);
    if (id < 0 || mag_objects[id].trigger || mag_doors[id].active || !isfinite(mass) || mass < 0.1f || mass > 1000 ||
        !isfinite(friction) || friction < 0 || friction > 100000 || !isfinite(bounce) || bounce < 0 || bounce > 1)
        return false;
    int k = MagBodyIndex(object);
    if (k < 0) {
        if (mag_body_count == MAG_BODY_LIMIT) return false;
        k = mag_body_count++;
    }
    mag_bodies[k] = (MagBody){object, 0, 0, mass, friction, bounce, fixed};
    return true;
}
bool Body(int object, f32 mass) {
    if (mass == 0) { // kaldir
        int k = MagBodyIndex(object);
        if (k < 0) return false;
        mag_bodies[k] = mag_bodies[--mag_body_count];
        return true;
    }
    return MagBodyAdd(object, mass, 600, 0, false);
}
bool Push(int object, f32 vx, f32 vy) {
    int k = MagBodyIndex(object);
    if (k < 0 || mag_bodies[k].fixed || !isfinite(vx) || !isfinite(vy) || fabsf(vx) > 100000 || fabsf(vy) > 100000) return false;
    f32 m = mag_bodies[k].mass > 1 ? mag_bodies[k].mass : 1;
    mag_bodies[k].vx += vx / m;
    mag_bodies[k].vy += vy / m;
    return true;
}
