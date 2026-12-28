// Reusable gameplay operations; no separate update loop in game code.
bool AddItem(int item, int count) {
    if (!MagValidItem(item) || count < 1 || count > MAG_ITEM_MAX - mag_item_amounts[item]) return false;
    MagNarrativeObserve(MN_ITEM, item, mag_item_amounts[item], mag_item_amounts[item] + count);
    mag_item_amounts[item] += count;
    return true;
}
bool SpendItem(int item, int count) {
    if (!MagValidItem(item) || count < 1 || count > mag_item_amounts[item]) return false;
    MagNarrativeObserve(MN_ITEM, item, mag_item_amounts[item], mag_item_amounts[item] - count);
    mag_item_amounts[item] -= count;
    return true;
}
bool TradeItem(int give, int take, int count) {
    if (give == take || !MagValidItem(give) || !MagValidItem(take) || count < 1 || count > mag_item_amounts[give] ||
        count > MAG_ITEM_MAX - mag_item_amounts[take])
        return false;
    SpendItem(give, count);
    AddItem(take, count);
    return true;
}
bool MagEquipItem(int item, int weapon) {
    return MagHasItem(item) && MagSetWeapon((MagWeapon)weapon);
}
bool MagUseHealingItem(int item, int amount) {
    if (!MagHasItem(item) || !MagHeal(amount)) return false;
    MagUseItem(item);
    return true;
}
int MiniStatus(int id) {
    if (!MagMiniValid(id)) return -1;
    if (mag_mini == id) return MINI_RUNNING;
    return mag_minis[id].result ? mag_minis[id].result + 1 : MINI_NONE;
}
int MiniResult(int id) {
    int result = MiniStatus(id);
    if (result >= MINI_WON) mag_minis[id].result = 0;
    return result;
}
bool MiniCancel(void) {
    if (!MiniActive()) return false;
    MagMiniFinish(3);
    return true;
}
bool MagSetBossStyle(int enemy, int style) {
    int i = MagObjectIndex(enemy);
    if (!MagEnemyValid(i) || style < 0 || style > 2 || mag_enemies[i].life != mag_enemies[i].maximum || mag_enemies[i].windup > 0)
        return false;
    static const int health[] = {400, 220, 280}, damage[] = {30, 12, 18}, threshold[] = {50, 35, 60};
    static const f32 speed[] = {65, 140, 110};
    MagEnemyHealth(enemy, health[style]);
    MagEnemyDamage(enemy, damage[style]);
    MagEnemySpeed(enemy, speed[style]);
    MagBoss(enemy);
    mag_agents[i].phase = threshold[style];
    return true;
}
bool MagBossPhaseAt(int enemy, int percent) {
    int i = MagObjectIndex(enemy);
    if (!MagEnemyValid(i) || !mag_enemies[i].boss || percent < 1 || percent > 99) return false;
    mag_agents[i].phase = percent;
    return true;
}
static bool MagNavPoint(int i, f32 x, f32 y) {
    MagProp* p = &mag_props[i];
    return isfinite(x) && isfinite(y) && x >= mag_wall && y >= mag_wall_top + (mag_enemies[i].defined ? p->height : 0) &&
           x + p->w <= mag_world_w - mag_wall && y + p->d <= mag_world_h - mag_wall_bottom;
}
// block: MAG_BLOCK_ACTOR yuruyus, MAG_BLOCK_AIR atlayis (alcak engel ve cukur gecilir).
static bool MagNavFree(int id, f32 ax, f32 ay, f32 bx, f32 by, int block) {
    if (!MagNavPoint(id, bx, by)) return false;
    MagProp* actor = &mag_props[id];
    if (MagTilesPath(ax, ay, bx, by, actor->w, actor->d, block) || MagPartitionPath(ax, ay, bx, by, actor->w, actor->d, block))
        return false;
    for (int i = 0; (block & MAG_TILE_PIT) && i < mag_pit_count; ++i) {
        int k = MagObjectIndex(mag_pits[i].object);
        if (k < 0) continue;
        MagProp box = mag_props[k];
        box.x -= actor->w - 0.01f, box.y -= actor->d - 0.01f, box.w += actor->w - 0.02f, box.d += actor->d - 0.02f;
        if (MagSegmentBox(ax, ay, bx, by, &box)) return false;
    }
    for (int i = 0; i < mag_prop_count; ++i)
        if (i != id && MagBlocksGroup(i, mag_objects[id].group) && (!mag_objects[i].low || (block & MAG_TILE_LOW))) {
            // Minkowski expansion: test the actor's foot box, not a point-sized agent.
            MagProp box = mag_props[i];
            box.x -= actor->w - 0.01f;
            box.y -= actor->d - 0.01f;
            box.w += actor->w - 0.02f;
            box.d += actor->d - 0.02f;
            if (MagSegmentBox(ax, ay, bx, by, &box)) return false;
        }
    return true;
}
static bool MagNavClear(int id, f32 ax, f32 ay, f32 bx, f32 by) {
    return MagNavFree(id, ax, ay, bx, by, MAG_BLOCK_ACTOR);
}
// Atlayis (Eksikler 4): dusman konumundan next'e havada gider. Suresi mesafeden; varinca yurumeye devam eder.
static f32 MagEnemyLift(int id) {
    const MagBehaviorAgent* a = &mag_agents[id];
    if (a->air <= 0 || a->air_total <= 0) return 0;
    f32 t = 1 - a->air / a->air_total;
    return 4 * t * (1 - t) * 26 * mag_props[id].scale;
}
static void MagJumpLand(int id) { // havadayken davranis degisirse hedefe konur: engelin icinde kalmaz
    MagBehaviorAgent* a = &mag_agents[id];
    if (a->air <= 0) return;
    mag_props[id].x = a->next_x;
    mag_props[id].y = a->next_y;
    a->air = a->air_total = 0;
    a->waypoint = 0;
}
static bool MagJumpStart(int id, f32 speed) {
    MagBehaviorAgent* a = &mag_agents[id];
    MagProp* p = &mag_props[id];
    if (mag_player.active && MagBlocksPlayer(id) &&
        Overlap(a->next_x, a->next_y, p->w, p->d, mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                mag_player.height * 0.2f))
        return false; // oyuncunun ustune inmez
    f32 dx = a->next_x - p->x, dy = a->next_y - p->y, length = sqrtf(dx * dx + dy * dy);
    a->from_x = p->x;
    a->from_y = p->y;
    a->air = a->air_total = Clamp(length / fmaxf(1, speed * 1.8f), 0.2f, 0.6f);
    mag_objects[id].direction = (MagDirection)(fabsf(dy) >= fabsf(dx) ? (dy > 0 ? 0 : 3) : (dx > 0 ? 2 : 1));
    return true;
}
bool Sees(int object, f32 radius) {
    int i = MagObjectIndex(object);
    if (i < 0 || !mag_player.active || mag_kit.hidden || !isfinite(radius) || radius <= 0 || radius > 10000)
        return false; // saklanan gorunmez (21.6b)
    MagProp* p = &mag_props[i];
    f32 ax = p->x + p->w * 0.5f, ay = p->y + p->d, bx = mag_player.x + mag_player.width * 0.5f,
        by = mag_player.y + mag_player.height;
    f32 dx = bx - ax, dy = by - ay;
    radius *= MagBodyScale() * MagSightFactor(mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height * 0.5f);
    return dx * dx + dy * dy <= radius * radius && MagCombatClear(ax, ay, bx, by, i);
}
static int MagBindBehavior(int object) {
    int i = MagObjectIndex(object);
    if (i < 0 || mag_objects[i].trigger || mag_props[i].w <= 0 || mag_props[i].d <= 0 ||
        (mag_enemies[i].defined && mag_enemies[i].life <= 0))
        return -1;
    Stop(object);
    MagJumpLand(i);
    int phase = mag_agents[i].phase;
    f32 jump = mag_agents[i].jump;
    MAG_CLEAR(mag_agents[i]);
    mag_agents[i].phase = phase;
    mag_agents[i].jump = jump;
    mag_agents[i].home_x = mag_props[i].x;
    mag_agents[i].home_y = mag_props[i].y;
    return i;
}
bool Patrol(int object, f32 x, f32 y) {
    int i = MagObjectIndex(object);
    if (i < 0 || !MagNavPoint(i, x, y)) return false;
    i = MagBindBehavior(object);
    if (i < 0) return false;
    mag_agents[i].mode = BEHAVIOR_PATROL;
    mag_agents[i].state = BEHAVIOR_PATROL;
    mag_agents[i].end_x = x;
    mag_agents[i].end_y = y;
    return true;
}
bool Guard(int object, f32 radius) {
    int i = MagObjectIndex(object);
    if (i < 0 || !isfinite(radius) || radius <= 0 || radius > 10000) return false;
    if (!mag_agents[i].mode || (mag_agents[i].mode == BEHAVIOR_MOVE && mag_agents[i].state == BEHAVIOR_IDLE)) {
        i = MagBindBehavior(object);
        if (i < 0) return false;
        mag_agents[i].mode = BEHAVIOR_IDLE;
        mag_agents[i].state = BEHAVIOR_IDLE;
    }
    if (mag_agents[i].mode != BEHAVIOR_IDLE && mag_agents[i].mode != BEHAVIOR_PATROL) return false;
    mag_agents[i].radius = radius;
    return true;
}
bool MagFollowPlayer(int object, f32 distance) {
    if (!isfinite(distance) || distance < 20 || distance > 2000) return false;
    int i = MagBindBehavior(object);
    if (i < 0) return false;
    mag_agents[i].mode = mag_agents[i].state = BEHAVIOR_FOLLOW;
    mag_agents[i].gap = distance;
    return true;
}
bool Navigate(int object, f32 x, f32 y) {
    int i = MagObjectIndex(object);
    if (i < 0 || !MagNavPoint(i, x, y)) return false;
    i = MagBindBehavior(object);
    if (i < 0) return false;
    mag_agents[i].mode = mag_agents[i].state = BEHAVIOR_MOVE;
    mag_agents[i].end_x = x;
    mag_agents[i].end_y = y;
    return true;
}
bool MagStopBehavior(int object) {
    int i = MagObjectIndex(object);
    if (i < 0) return false;
    MagJumpLand(i);
    int phase = mag_agents[i].phase;
    f32 jump = mag_agents[i].jump;
    MAG_CLEAR(mag_agents[i]);
    mag_agents[i].phase = phase;
    mag_agents[i].jump = jump;
    return true;
}
int MagBehaviorState(int object) {
    int i = MagObjectIndex(object);
    return i < 0 ? -1 : mag_agents[i].state;
}
void MagBehaviorView(bool enabled) {
    mag_behavior_view = enabled;
}
// Canonical 4-neighbor BFS, at most 4096 cells and two searches per tick.
static bool MagFindWaypoint(int id, f32 tx, f32 ty, f32* next_x, f32* next_y) {
    MagProp* p = &mag_props[id];
    if (!MagNavPoint(id, p->x, p->y) || !MagNavPoint(id, tx, ty)) return false;
    if (MagNavClear(id, p->x, p->y, tx, ty)) {
        *next_x = tx;
        *next_y = ty;
        return true;
    }
    f32 cell = fmaxf(32, ceilf(fmaxf((f32)mag_world_w, (f32)mag_world_h) / 64));
    int cols = (int)ceilf(mag_world_w / cell), rows = (int)ceilf(mag_world_h / cell), parent[4096], queue[4096];
    u8 open[4096];
    int sx = (int)(p->x / cell), sy = (int)(p->y / cell), start = sy * cols + sx, head = 0, tail = 0, goal = -1;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x) {
            int n = y * cols + x;
            f32 px = (x + 0.5f) * cell - p->w * 0.5f, py = (y + 0.5f) * cell - p->d * 0.5f;
            parent[n] = -1;
            open[n] = (u8)MagNavClear(id, px, py, px, py);
        }
    parent[start] = start;
    queue[tail++] = start;
    const int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
    while (head < tail) {
        int n = queue[head++], x = n % cols, y = n / cols;
        f32 px = n == start ? p->x : (x + 0.5f) * cell - p->w * 0.5f, py = n == start ? p->y : (y + 0.5f) * cell - p->d * 0.5f;
        if (MagNavClear(id, px, py, tx, ty)) {
            goal = n;
            break;
        }
        bool stopped[4] = {0}; // atlayan dusman yalniz yuruyusun kesildigi yonde atlar
        for (int k = 0; k < 4; ++k) {
            int nx = x + dx[k], ny = y + dy[k];
            if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue;
            int m = ny * cols + nx;
            stopped[k] = parent[m] < 0;
            if (parent[m] >= 0 || !open[m]) continue;
            f32 qx = (nx + 0.5f) * cell - p->w * 0.5f, qy = (ny + 0.5f) * cell - p->d * 0.5f;
            if (!MagNavClear(id, px, py, qx, qy)) continue;
            stopped[k] = false;
            parent[m] = n;
            queue[tail++] = m;
        }
        // Atlayan dusman: ayni dort yonde alcak engelin ve cukurun ote yani (JUMP mesafesi icinde).
        for (int k = 0; k < 4 && mag_agents[id].jump > 0; ++k)
            for (int cells = 1; stopped[k] && (f32)(cells - 1) * cell < mag_agents[id].jump; ++cells) {
                int nx = x + dx[k] * cells, ny = y + dy[k] * cells;
                if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) break;
                int m = ny * cols + nx;
                f32 qx = (nx + 0.5f) * cell - p->w * 0.5f, qy = (ny + 0.5f) * cell - p->d * 0.5f, lx = qx - px, ly = qy - py;
                if (lx * lx + ly * ly > mag_agents[id].jump * mag_agents[id].jump) break;
                if (!MagNavFree(id, px, py, qx, qy, MAG_BLOCK_AIR)) break; // duvarin ustunden atlanmaz
                if (parent[m] >= 0 || !open[m]) continue;
                parent[m] = n;
                queue[tail++] = m;
                break;
            }
    }
    if (goal < 0) return false;
    if (goal == start) {
        *next_x = tx;
        *next_y = ty;
        return true;
    }
    while (parent[goal] != start) goal = parent[goal];
    *next_x = ((goal % cols) + 0.5f) * cell - p->w * 0.5f;
    *next_y = ((goal / cols) + 0.5f) * cell - p->d * 0.5f;
    return true;
}
static void MagTickBehavior(f32 dt) {
    if (dt <= 0 || mag_modal_frame || Talking() || MiniActive() || MagTransitioning()) return;
    int searches = 0;
    for (int step = 0; step < MAG_PROP_LIMIT; ++step) {
        int i = (mag_navigation_cursor + step) % MAG_PROP_LIMIT;
        MagBehaviorAgent* a = &mag_agents[i];
        MagProp* p = &mag_props[i];
        if (!a->mode || !mag_objects[i].active || mag_objects[i].hidden || (mag_enemies[i].defined && mag_enemies[i].life <= 0))
            continue;
        if (a->air > 0) { // atlayis: sersemlese de yere iner
            a->air = fmaxf(0, a->air - dt);
            f32 t = 1 - a->air / a->air_total;
            p->x = a->from_x + (a->next_x - a->from_x) * t;
            p->y = a->from_y + (a->next_y - a->from_y) * t;
            if (a->air == 0) MagJumpLand(i), p->x = a->next_x, p->y = a->next_y, a->waypoint = 0;
            continue;
        }
        if (mag_enemies[i].defined && (mag_enemies[i].stun > 0 || mag_enemies[i].windup > 0 || MagMoveHold(i))) continue;
        f32 tx = a->end_x, ty = a->end_y, gap = 1;
        int state = a->mode;
        MagFlee* flee = NULL;
        if (a->mode == BEHAVIOR_FLEE) { // kacan dusman (Eksikler 4): oyuncu yaklasinca siradaki duraga
            flee = MagFleeOf(mag_objects[i].handle);
            if (!flee || a->leg >= flee->count) {
                a->leg = a->run = 0;
                a->mode = a->state = BEHAVIOR_NONE;
                continue;
            }
            f32 fx = mag_player.x + mag_player.width * 0.5f - (p->x + p->w * 0.5f),
                fy = mag_player.y + mag_player.height - (p->y + p->d), reach = flee->radius * MagBodyScale();
            if (!a->run) {
                if (!mag_player.active || mag_kit.hidden || fx * fx + fy * fy > reach * reach) {
                    a->state = BEHAVIOR_IDLE;
                    continue;
                }
                a->run = 1;
                a->waypoint = a->retry = 0;
            }
            tx = flee->x[a->leg];
            ty = flee->y[a->leg];
        }
        bool seen = a->radius > 0 && !MagPartyAt(i) && Sees(mag_objects[i].handle, a->radius);
        a->heard = 0;
        if (a->mode == BEHAVIOR_IDLE || a->mode == BEHAVIOR_PATROL)
            for (int k = 0; k < mag_atmos.noise_count; ++k) {
                const MagNoise* n = &mag_atmos.noises[k];
                f32 hx = n->x - (p->x + p->w * 0.5f), hy = n->y - (p->y + p->d); // ses (22.5a): duyan oraya bakar
                if (hx * hx + hy * hy <= n->radius * n->radius) {
                    a->heard = 1;
                    if (!seen) {
                        a->memory = 120;
                        a->goal_x = n->x - p->w * 0.5f;
                        a->goal_y = n->y - p->d;
                    }
                }
            }
        if (seen) {
            a->memory = 120;
            a->goal_x = mag_player.x;
            a->goal_y = mag_player.y + mag_player.height - p->d;
        } else if (a->memory > 0)
            --a->memory;
        if (a->memory > 0) {
            state = BEHAVIOR_CHASE;
            tx = a->goal_x;
            ty = a->goal_y;
            gap = mag_enemies[i].defined && mag_enemies[i].range > 0 ? MagEnemyReach(i) : 38 + mag_player.width * 0.5f;
            const f32 stand = mag_enemies[i].defined ? MagMoveStand(i) : 0; // saldirilari olan: en yakindan vuranin uzakligi
            if (stand > 0) gap = stand;
        } else if (a->mode == BEHAVIOR_FOLLOW) {
            if (!mag_player.active || mag_kit.hidden) continue;
            tx = mag_player.x;
            ty = mag_player.y + mag_player.height - p->d;
            gap = a->gap * MagBodyScale();
        } else if (a->mode == BEHAVIOR_PATROL) {
            if (a->leg) {
                tx = a->home_x;
                ty = a->home_y;
            }
        } else if (a->mode == BEHAVIOR_IDLE) {
            state = BEHAVIOR_RETURN;
            tx = a->home_x;
            ty = a->home_y;
        }
        if (a->state != state && a->state != BEHAVIOR_BLOCKED) a->waypoint = 0;
        f32 dx = tx - p->x, dy = ty - p->y, distance = sqrtf(dx * dx + dy * dy);
        if (distance <= gap) {
            a->waypoint = 0;
            a->state = state;
            if (flee) {
                a->run = 0;
                a->state = BEHAVIOR_IDLE;
                if (++a->leg >= flee->count) { // son durak: artik kendini savunur; oyun done olayinda karar verir
                    char done[sizeof(flee->done)];
                    strcpy_s(done, sizeof(done), flee->done);
                    a->leg = 0;
                    a->mode = a->state = BEHAVIOR_NONE;
                    MagKitFire(done);
                }
                continue;
            }
            if (state == BEHAVIOR_PATROL)
                a->leg = !a->leg;
            else if (state == BEHAVIOR_MOVE || state == BEHAVIOR_RETURN)
                a->state = BEHAVIOR_IDLE;
            continue;
        }
        if (a->retry > 0) --a->retry;
        if (a->waypoint &&
            (!MagNavClear(i, p->x, p->y, a->next_x, a->next_y) || fabsf(p->x - a->next_x) + fabsf(p->y - a->next_y) < 1))
            a->waypoint = 0;
        if (!a->waypoint && !a->retry && searches < 2) {
            ++searches;
            a->waypoint = MagFindWaypoint(i, tx, ty, &a->next_x, &a->next_y) ? 1 : 0;
            if (!a->waypoint) {
                a->retry = 30;
                a->state = BEHAVIOR_BLOCKED;
            } else if (a->jump > 0 && !MagNavClear(i, p->x, p->y, a->next_x, a->next_y)) {
                a->state = state;
                if (!MagJumpStart(i, mag_enemies[i].defined ? mag_enemies[i].speed : mag_objects[i].speed)) {
                    a->waypoint = 0;
                    a->retry = 10;
                }
                continue;
            }
        }
        if (!a->waypoint) continue;
        a->state = state;
        dx = a->next_x - p->x;
        dy = a->next_y - p->y;
        distance = sqrtf(dx * dx + dy * dy);
        f32 speed = mag_enemies[i].defined ? mag_enemies[i].speed : mag_objects[i].speed;
        if (MagEnemyPhase(mag_objects[i].handle) == 2) speed *= 1.4f;
        if (mag_enemies[i].defined) speed *= MagMovePercent(mag_objects[i].handle);
        speed = MagPartySpeed(i, speed); // yoldas oyuncuya yetisir (Eksikler 19)
        f32 length = fminf(distance, speed * dt);
        if (distance > 0) MagMoveEnemy(i, dx / distance * length, dy / distance * length);
    }
    mag_navigation_cursor = (mag_navigation_cursor + 1) % MAG_PROP_LIMIT;
}
static void MagDrawBehavior(void) {
    if (!mag_behavior_view) return;
    static const char* names[] = {"NONE", "IDLE", "PATROL", "CHASE", "RETURN", "FOLLOW", "MOVE", "BLOCKED", "FLEE"};
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_objects[i].active && mag_agents[i].mode) {
            MagBehaviorAgent* a = &mag_agents[i];
            Text((mag_props[i].x - MagRenderCameraX()) * MagCameraZoom(),
                 (mag_props[i].y - 60 - MagRenderCameraY()) * MagCameraZoom(), a->state == BEHAVIOR_BLOCKED ? 0xF26B7A : 0x71CBA5,
                 names[a->state]);
            if (a->waypoint) MagRoomRect(a->next_x, a->next_y, 6, 6, 0x71CBA5);
        }
}
static bool MagValidateAgents(const MagBehaviorAgent* agents) {
    for (int i = 0; i < MAG_PROP_LIMIT; ++i) {
        const MagBehaviorAgent* a = &agents[i];
        if ((a->mode != BEHAVIOR_NONE && a->mode != BEHAVIOR_IDLE && a->mode != BEHAVIOR_PATROL && a->mode != BEHAVIOR_FOLLOW &&
             a->mode != BEHAVIOR_MOVE && a->mode != BEHAVIOR_FLEE) ||
            a->radius < 0 || a->radius > 10000 || a->heard < 0 || a->heard > 1 || a->gap < 0 || a->gap > 2000 || a->state < 0 ||
            a->state > BEHAVIOR_FLEE || a->leg < 0 || a->leg > (a->mode == BEHAVIOR_FLEE ? MAG_FLEE_POINTS : 1) || a->run < 0 ||
            a->run > 1 || a->memory < 0 || a->memory > 120 || a->retry < 0 || a->retry > 30 || a->waypoint < 0 ||
            a->waypoint > 1 || a->phase < 0 || a->phase > 99)
            return false;
        const f32 values[] = {a->home_x, a->home_y, a->end_x, a->end_y, a->goal_x,    a->goal_y, a->next_x, a->next_y,
                              a->radius, a->gap,    a->jump,  a->air,   a->air_total, a->from_x, a->from_y};
        if (a->jump < 0 || a->jump > 2000 || a->air < 0 || a->air > a->air_total || a->air_total > 1) return false;
        for (int n = 0; n < 15; ++n)
            if (!isfinite(values[n]) || fabsf(values[n]) > 1000000) return false;
    }
    return true;
}
