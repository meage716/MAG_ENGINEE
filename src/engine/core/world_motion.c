// Combat tanimlarindan sonra: nesne omru ve tek seferlik hareket talepleri.
static void MagTickObjects(f32 dt) {
    if (dt <= 0 || mag_modal_frame || Talking() || MiniActive() || MagTransitioning()) return;
    for (int i = 0; i < mag_prop_count; ++i) {
        MagObjectState* o = &mag_objects[i];
        MagProp* p = &mag_props[i];
        if (!o->active) continue;
        if (o->lifetime > 0) {
            o->lifetime = fmaxf(0, o->lifetime - dt);
            if (o->lifetime == 0) {
                Remove(o->handle);
                continue;
            }
        }
        if (!o->moving || (mag_enemies[i].defined && mag_enemies[i].dazed > 0)) continue; // sersem dusman durur
        if (mag_enemies[i].defined && mag_enemies[i].life <= 0) {
            o->moving = false;
            continue;
        }
        f32 dx = o->target_x - p->x, dy = o->target_y - p->y, dist = sqrtf(dx * dx + dy * dy);
        f32 step = fminf(dist, o->speed * dt), before_x = p->x, before_y = p->y;
        if (dist > 0) MagMoveEnemy(i, dx / dist * step, dy / dist * step);
        dx = p->x - before_x;
        dy = p->y - before_y;
        if (dx || dy) o->direction = (MagDirection)(fabsf(dy) >= fabsf(dx) ? (dy > 0 ? 0 : 3) : (dx > 0 ? 2 : 1));
        if (fabsf(p->x - o->target_x) < 0.001f && fabsf(p->y - o->target_y) < 0.001f) {
            p->x = o->target_x;
            p->y = o->target_y;
            o->moving = false;
            o->arrived = true;
        }
    }
}
