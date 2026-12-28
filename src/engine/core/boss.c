// Dusmanin saldirilari, evreleri ve boss arenasi (Eksikler 16). Saldiri uc bolumdur: hazirlik (yerde isaret buyur, yon
// sabitlenir), vurus (oyuncuya en cok bir kez deger) ve toparlanma. Siradaki saldiri son kullanilandan sonra gelen, evresi,
// uzakligi ve beklemesi uygun ilk satirdir: sira oyuncunun ogrenebilecegi bir duzendir, rastgelelik yoktur.
static MagMoveSet mag_move_sets[32]; // sablondan okunur; durum degil
static int mag_move_set_next;
static void MagMoveSetsReset(void) {
    memset(mag_move_sets, 0, sizeof(mag_move_sets));
    mag_move_set_next = 0;
}
static void MagMoveSetDefault(MagMoveSet* s) {
    memset(s, 0, sizeof(*s));
    for (int i = 0; i < MAG_PHASE_LIMIT; ++i) s->phase[i].speed = s->phase[i].damage = s->phase[i].rate = 100;
}
static const MagMoveSet* MagMoveSetOf(int template_plus) {
    if (template_plus < 1) return NULL;
    for (int i = 0; i < 32; ++i)
        if (mag_move_sets[i].template_id == template_plus)
            return mag_move_sets[i].count || mag_move_sets[i].cut_count ? &mag_move_sets[i] : NULL;
    MagMoveSet* s = &mag_move_sets[mag_move_set_next];
    mag_move_set_next = (mag_move_set_next + 1) % 32;
    if (!MagTemplateMoves(template_plus - 1, s)) MagMoveSetDefault(s);
    s->template_id = template_plus;
    return s->count || s->cut_count ? s : NULL;
}
static bool MagMoveMs(const char* word, int high, f32* out) {
    int ms;
    if (!MagProjectInt(word, 0, high, &ms)) return false;
    *out = (f32)ms / 1000.0f;
    return true;
}
static bool MagMovePhases(const char* word, int* from, int* to) { // 2 ya da 1-3
    if (word[0] < '1' || word[0] > '0' + MAG_PHASE_LIMIT) return false;
    *from = *to = word[0] - '0';
    if (!word[1]) return true;
    if (word[1] != '-' || word[2] < word[0] || word[2] > '0' + MAG_PHASE_LIMIT || word[3]) return false;
    *to = word[2] - '0';
    return true;
}
// move ad [none] | phases A B C | phase N ... ; NULL: tamam
static const char* MagMoveField(MagMoveSet* s, char** w, int n) {
    if (!strcmp(w[0], "phases")) {
        const char* say = "phases 66 33 (health percent, falling, 1..99, at most 3) | phases none";
        s->cut_count = 0;
        if (n == 2 && !strcmp(w[1], "none")) return NULL;
        if (n < 2 || n > MAG_PHASE_LIMIT) return say;
        for (int k = 1; k < n; ++k) {
            int v;
            if (!MagProjectInt(w[k], 1, 99, &v) || (k > 1 && v >= s->cut[k - 2])) return say;
            s->cut[k - 1] = v;
        }
        s->cut_count = n - 1;
        return NULL;
    }
    if (!strcmp(w[0], "phase")) {
        const char* say = "phase 1..4 [speed %] [damage %] [rate %] [time MS] [clip name] [event Name] [music @sound.x]";
        int at;
        if (n < 2 || !MagProjectInt(w[1], 1, MAG_PHASE_LIMIT, &at)) return say;
        MagPhaseDef* p = &s->phase[at - 1];
        for (int k = 2; k < n; k += 2) {
            const char* v = k + 1 < n ? w[k + 1] : "";
            bool ok = true;
            if (!strcmp(w[k], "speed"))
                ok = MagProjectInt(v, 0, 1000, &p->speed);
            else if (!strcmp(w[k], "damage"))
                ok = MagProjectInt(v, 0, 1000, &p->damage);
            else if (!strcmp(w[k], "rate"))
                ok = MagProjectInt(v, 10, 1000, &p->rate);
            else if (!strcmp(w[k], "time"))
                ok = MagMoveMs(v, 20000, &p->time);
            else if (!strcmp(w[k], "clip"))
                ok = v[0] && strlen(v) < sizeof(p->clip) && !strcpy_s(p->clip, sizeof(p->clip), v);
            else if (!strcmp(w[k], "event"))
                ok = v[0] && strlen(v) < sizeof(p->event) && !strcpy_s(p->event, sizeof(p->event), v);
            else if (!strcmp(w[k], "music"))
                ok = MagSoundRef(v) && !strcpy_s(p->music, sizeof(p->music), v);
            else
                ok = false;
            if (!ok) return say;
        }
        return NULL;
    }
    const char* say = "move name [shape arc|circle|line|charge|none] [phase 1-3] [range MIN MAX] [windup MS] [active MS] "
                      "[recover MS] [cooldown MS] [reach N] [angle N] [radius N] [width N] [at self|player] [track] [damage N] "
                      "[type name] [push N] [stun MS] [crash MS] [clip name] [hit FRAME] [event Name] [summon @template.x N] "
                      "[color RRGGBB]";
    if (n < 2 || !MagPlainName(w[1])) return say;
    int at = 0;
    while (at < s->count && strcmp(s->move[at].name, w[1])) ++at;
    if (n == 3 && !strcmp(w[2], "none")) { // tabandaki saldiri kalkar
        if (at == s->count) return NULL;
        memmove(&s->move[at], &s->move[at + 1], (size_t)(s->count - at - 1) * sizeof(MagMove));
        memset(&s->move[--s->count], 0, sizeof(MagMove));
        return NULL;
    }
    if (at == MAG_MOVE_LIMIT) return "at most 12 moves";
    MagMove m = {.from = 1,
                 .to = MAG_PHASE_LIMIT,
                 .color = 0xE2574C,
                 .windup = 0.6f,
                 .active = -1,
                 .recover = 0.4f,
                 .high = -1,
                 .half_angle = 45,
                 .radius = 60,
                 .width = 40};
    strcpy_s(m.name, sizeof(m.name), w[1]);
    int number = 0;
    for (int k = 2; k < n; ++k) {
        const char* v = k + 1 < n ? w[k + 1] : "";
        bool ok = true;
        if (!strcmp(w[k], "track")) {
            m.track = true;
            continue;
        }
        if (!strcmp(w[k], "shape")) {
            for (m.shape = 0; m.shape < MAG_MOVE_SHAPES && strcmp(v, mag_move_shapes[m.shape]);) ++m.shape;
            ok = m.shape < MAG_MOVE_SHAPES;
        } else if (!strcmp(w[k], "phase"))
            ok = MagMovePhases(v, &m.from, &m.to);
        else if (!strcmp(w[k], "range")) {
            ok = k + 2 < n && MagProjectNumber(v, 0, 5000, &m.low) && MagProjectNumber(w[k + 2], 1, 5000, &m.high) &&
                 m.high > m.low;
            ++k;
        } else if (!strcmp(w[k], "windup"))
            ok = MagMoveMs(v, 20000, &m.windup);
        else if (!strcmp(w[k], "active"))
            ok = MagMoveMs(v, 20000, &m.active);
        else if (!strcmp(w[k], "recover"))
            ok = MagMoveMs(v, 20000, &m.recover);
        else if (!strcmp(w[k], "cooldown"))
            ok = MagMoveMs(v, 600000, &m.cooldown);
        else if (!strcmp(w[k], "stun"))
            ok = MagMoveMs(v, 20000, &m.stun);
        else if (!strcmp(w[k], "crash"))
            ok = MagMoveMs(v, 20000, &m.crash);
        else if (!strcmp(w[k], "reach"))
            ok = MagProjectNumber(v, 1, 5000, &m.reach);
        else if (!strcmp(w[k], "angle"))
            ok = MagProjectNumber(v, 5, 360, &m.half_angle) && (m.half_angle *= 0.5f) > 0;
        else if (!strcmp(w[k], "radius"))
            ok = MagProjectNumber(v, 1, 5000, &m.radius);
        else if (!strcmp(w[k], "width"))
            ok = MagProjectNumber(v, 1, 2000, &m.width);
        else if (!strcmp(w[k], "push"))
            ok = MagProjectNumber(v, -2000, 2000, &m.push);
        else if (!strcmp(w[k], "damage"))
            ok = MagProjectInt(v, 0, 1000000, &m.damage);
        else if (!strcmp(w[k], "type"))
            ok = (m.type = MagDamageTypeByName(v)) > 0;
        else if (!strcmp(w[k], "hit"))
            ok = MagProjectInt(v, 1, 64, &m.hit);
        else if (!strcmp(w[k], "at"))
            ok = !strcmp(v, "self") || (m.at_player = !strcmp(v, "player"));
        else if (!strcmp(w[k], "clip"))
            ok = v[0] && strlen(v) < sizeof(m.clip) && !strcpy_s(m.clip, sizeof(m.clip), v);
        else if (!strcmp(w[k], "event"))
            ok = v[0] && strlen(v) < sizeof(m.event) && !strcpy_s(m.event, sizeof(m.event), v);
        else if (!strcmp(w[k], "color")) {
            char* end = NULL;
            m.color = (u32)strtoul(v, &end, 16);
            ok = v[0] && !*end && m.color <= 0xFFFFFF;
        } else if (!strcmp(w[k], "summon")) {
            ok = k + 2 < n && !strncmp(v, "@template.", 10) && strlen(v) < sizeof(m.summon) &&
                 MagProjectInt(w[k + 2], 1, 16, &number) && !strcpy_s(m.summon, sizeof(m.summon), v);
            m.summon_count = number;
            ++k;
        } else
            ok = false;
        if (!ok) return say;
        ++k;
    }
    if (m.reach <= 0) m.reach = m.shape == MAG_MOVE_ARC ? 70.0f : 220.0f;
    if (m.active < 0) m.active = m.shape == MAG_MOVE_CHARGE ? 0.35f : 0.12f;
    if (m.high < 0) // verilmezse: vurabilecegi yerde baslar
        m.high = m.shape == MAG_MOVE_NONE                    ? 600.0f
                 : m.shape == MAG_MOVE_CIRCLE && m.at_player ? 400.0f
                 : m.shape == MAG_MOVE_CIRCLE                ? m.radius
                                                             : m.reach;
    s->move[at] = m;
    if (at == s->count) ++s->count;
    return NULL;
}
static f32 MagPhaseFactor(int object, int property) {
    const int id = MagObjectIndex(object);
    if (id < 0 || !mag_enemies[id].defined) return 1;
    const MagMoveSet* s = MagMoveSetOf(mag_enemies[id].template_id);
    if (!s || !s->cut_count) return 1;
    const int phase = MagEnemyPhase(object);
    const MagPhaseDef* p = &s->phase[phase < 1 ? 0 : phase > MAG_PHASE_LIMIT ? MAG_PHASE_LIMIT - 1 : phase - 1];
    return (f32)(property == SPEED ? p->speed : property == DAMAGE ? p->damage : p->rate) / 100.0f;
}
static bool MagPhaseGuard(int i) {
    return mag_enemies[i].phase_left > 0;
}
static void MagMoveStop(MagEnemy* e) {
    e->move = 0;
    e->move_time = 0;
    e->move_stage = 0;
    e->move_hit = false;
}
// Vurusun merkezi ve yonu.
static void MagMoveAim(int i, const MagMove* m, f32* cx, f32* cy, f32* dx, f32* dy) {
    const MagEnemy* e = &mag_enemies[i];
    const MagProp* p = &mag_props[i];
    const f32 ex = p->x + p->w * 0.5f, ey = p->y + p->d;
    *dx = e->move_dx;
    *dy = e->move_dy;
    *cx = m->shape == MAG_MOVE_CIRCLE && m->at_player ? e->aim_x : ex;
    *cy = m->shape == MAG_MOVE_CIRCLE && m->at_player ? e->aim_y : ey;
}
static void MagMoveTarget(int i, f32 px, f32 py) { // hedefi ve yonu sabitler
    MagEnemy* e = &mag_enemies[i];
    const MagProp* p = &mag_props[i];
    const f32 dx = px - (p->x + p->w * 0.5f), dy = py - (p->y + p->d), far_ = sqrtf(dx * dx + dy * dy);
    e->aim_x = px;
    e->aim_y = py;
    if (far_ > 0.01f) e->move_dx = dx / far_, e->move_dy = dy / far_;
    if (!e->move_dx && !e->move_dy) e->move_dy = 1;
}
static bool MagMoveHits(int i, const MagMove* m, f32 px, f32 py) {
    const MagProp* p = &mag_props[i];
    const f32 k = MagReachFactor(mag_objects[i].handle), half = mag_player.width * 0.5f;
    f32 cx, cy, fx, fy;
    MagMoveAim(i, m, &cx, &cy, &fx, &fy);
    const f32 dx = px - cx, dy = py - cy, distance = sqrtf(dx * dx + dy * dy), along = dx * fx + dy * fy,
              side = fabsf(dx * fy - dy * fx);
    bool in = false;
    if (m->shape == MAG_MOVE_CIRCLE)
        in = distance <= m->radius * k + half;
    else if (m->shape == MAG_MOVE_ARC)
        in = distance <= m->reach * k + half && (distance <= half || acosf(Clamp(along / distance, -1, 1)) * 57.29578f <=
                                                                         m->half_angle + 57.29578f * atanf(half / distance));
    else if (m->shape == MAG_MOVE_LINE)
        in = along >= -half && along <= m->reach * k + half && side <= m->width * 0.5f + half;
    else if (m->shape == MAG_MOVE_CHARGE)
        in = distance <= fmaxf(m->width, p->w) * 0.5f + half + 4;
    if (!in) return false;
    return (m->shape == MAG_MOVE_CIRCLE && m->at_player) || distance < 1 || MagCombatClear(cx, cy, px, py, i);
}
static void MagMoveSummon(int i, const MagMove* m) {
    const int id = MagContentOrdinal(m->summon, MAG_CONTENT_TEMPLATE);
    if (id < 0) return;
    const f32 ex = mag_props[i].x + mag_props[i].w * 0.5f, ey = mag_props[i].y + mag_props[i].d;
    int alive = 0;
    for (int k = 0; k < mag_prop_count; ++k)
        if (mag_enemies[k].defined && mag_enemies[k].life > 0 && mag_enemies[k].template_id == id + 1) ++alive;
    for (int turn = 0; alive < m->summon_count && turn < 24; ++turn) { // cevresinde bos yer: 8 yon, 3 halka
        const f32 a = (f32)(turn % 8) * 0.7853982f, r = mag_props[i].w * 0.5f + 60 + (f32)(turn / 8) * 50;
        const f32 x = ex + cosf(a) * r - 20, y = ey + sinf(a) * r - 40;
        if (!MagObjectFits(i, x, y + 32, 40, 12) || mag_enemy_count >= MAG_ENEMY_LIMIT) continue;
        if (Spawn(x, y, id) >= 0) ++alive;
    }
}
static void MagMoveBegin(int i, int index, const MagMove* m, f32 px, f32 py) {
    MagEnemy* e = &mag_enemies[i];
    MagMoveStop(e);
    e->move = index + 1;
    e->last_move = index + 1;
    e->move_cool[index] = m->cooldown;
    MagMoveTarget(i, px, py);
    if (e->pose.enabled) MagRestartPose(&e->pose);
}
// Calisan saldiri: bir adim. Suren saldiriyi yumruk kesmez (zirh), Stun keser.
static void MagMoveRun(int i, const MagMove* m, f32 dt, f32 px, f32 py) {
    MagEnemy* e = &mag_enemies[i];
    MagProp* p = &mag_props[i];
    const int handle = mag_objects[i].handle;
    e->move_time += dt;
    if (e->move_time < m->windup) {
        if (m->track) MagMoveTarget(i, px, py);
        return;
    }
    if (e->move_stage == 0) {
        e->move_stage = 1;
        if (m->summon[0]) MagMoveSummon(i, m);
        if (m->event[0]) MagFireAs(handle, m->event);
        if (MagObjectIndex(handle) != i || e->life <= 0) return; // olay dusmani kaldirmis olabilir
    }
    if (e->move_stage == 1) {
        if (m->shape == MAG_MOVE_CHARGE) {
            const f32 step = m->reach / fmaxf(m->active, MAG_FIXED_STEP) * dt, x = p->x, y = p->y;
            if (!e->move_hit && MagMoveHits(i, m, px, py)) goto strike;
            MagMoveEnemy(i, e->move_dx * step, e->move_dy * step);
            const f32 moved = sqrtf((p->x - x) * (p->x - x) + (p->y - y) * (p->y - y));
            if (moved < step * 0.5f && !e->move_hit && !MagMoveHits(i, m, px, py)) { // duvar
                MagMoveStop(e);
                e->cooldown = 0.5f;
                if (m->crash > 0) (void)Stun(handle, (int)(m->crash * 1000));
                return;
            }
        }
        if (!e->move_hit && m->shape != MAG_MOVE_NONE && MagMoveHits(i, m, px, py)) {
        strike:;
            const int base = e->damage > 0 ? e->damage : 1;
            const int power = m->damage
                                  ? (int)Clamp(roundf((f32)m->damage * (f32)MagAttackPowerOf(handle) / (f32)base), 1, 1000000)
                                  : MagAttackPowerOf(handle);
            if (MagStrikePlayer(handle, power, m->type) > 0) {
                e->move_hit = true;
                ++e->hits; // ON_HIT
                MagHitMark(&e->pose, PLAYER, e->move_dx, e->move_dy);
                if (m->push) (void)Knockback(PLAYER, handle, m->push);
                if (m->stun > 0) (void)Stun(PLAYER, (int)(m->stun * 1000));
            }
        }
        if (e->move_time >= m->windup + m->active) e->move_stage = 2;
    }
    if (e->move_stage == 2 && e->move_time >= m->windup + m->active + m->recover) {
        MagMoveStop(e);
        e->cooldown = e->rest > 0 ? e->rest : 0.5f;
    }
}
// Evre degisti mi: gecis baslar (dokunulmaz), calisan saldiri kesilir, beklemeler sifirlanir.
static void MagPhaseStep(int i, const MagMoveSet* s, f32 dt) {
    MagEnemy* e = &mag_enemies[i];
    const int handle = mag_objects[i].handle, phase = MagEnemyPhase(handle);
    e->phase_left = fmaxf(0, e->phase_left - dt);
    if (!s->cut_count) return;
    if (!e->phase_seen) e->phase_seen = phase;
    if (phase <= e->phase_seen) return;
    e->phase_seen = phase;
    const MagPhaseDef* p = &s->phase[phase - 1];
    MagMoveStop(e);
    memset(e->move_cool, 0, sizeof(e->move_cool));
    e->last_move = 0;
    e->cooldown = 0.3f;
    e->phase_left = p->time;
    if (p->time > 0 && e->pose.enabled) MagRestartPose(&e->pose);
    if (p->music[0]) (void)Music(MagContentOrdinal(p->music, MAG_CONTENT_SOUND));
    if (p->event[0]) MagFireAs(handle, p->event);
}
static bool MagMoveHold(int i) {
    return mag_enemies[i].move > 0 || mag_enemies[i].phase_left > 0;
}
static f32 MagMoveStand(int i) { // bu evrenin saldirilarindan en yakindan vuraninkine kadar yurur
    const MagMoveSet* s = MagMoveSetOf(mag_enemies[i].template_id);
    const int phase = MagEnemyPhase(mag_objects[i].handle);
    f32 best = 0;
    for (int k = 0; s && k < s->count; ++k) {
        const MagMove* m = &s->move[k];
        if (phase < m->from || phase > m->to) continue;
        const f32 stand = m->low > 0 ? fminf(m->low + 8, m->high) : m->high * 0.9f;
        if (!best || stand < best) best = stand;
    }
    return best;
}
static bool MagMovesTick(int i, f32 dt, f32 px, f32 py, bool idle) {
    MagEnemy* e = &mag_enemies[i];
    const MagMoveSet* s = MagMoveSetOf(e->template_id);
    if (!s) return false;
    const int handle = mag_objects[i].handle;
    MagPhaseStep(i, s, dt);
    if (MagObjectIndex(handle) != i || e->life <= 0) return true;
    if (!s->count && e->phase_left <= 0) return false; // yalniz evreleri var: olagan saldiri
    const f32 rate = MagAttackSpeed(handle);
    for (int k = 0; k < s->count; ++k) e->move_cool[k] = fmaxf(0, e->move_cool[k] - dt * rate);
    if (e->surrendered || e->dazed > 0 || e->phase_left > 0) {
        MagMoveStop(e);
        e->stun = fmaxf(0, e->stun - dt);
        return true;
    }
    if (e->move > s->count) MagMoveStop(e); // sablon degisti
    if (e->move) {
        e->stun = 0;
        MagMoveRun(i, &s->move[e->move - 1], dt * rate, px, py);
        return true;
    }
    if (e->stun > 0) {
        e->stun = fmaxf(0, e->stun - dt);
        return true;
    }
    if (idle) return true;
    const MagProp* p = &mag_props[i];
    const f32 ex = p->x + p->w * 0.5f, ey = p->y + p->d, dx = px - ex, dy = py - ey, distance = sqrtf(dx * dx + dy * dy);
    const int phase = MagEnemyPhase(handle);
    for (int k = 1; k <= s->count; ++k) {
        const int at = (e->last_move - 1 + k + s->count) % s->count;
        const MagMove* m = &s->move[at];
        if (phase < m->from || phase > m->to) continue;
        if (e->cooldown > 0 || e->move_cool[at] > 0 || distance < m->low || distance > m->high) continue;
        if (m->shape != MAG_MOVE_NONE && !(m->shape == MAG_MOVE_CIRCLE && m->at_player) && !MagCombatClear(ex, ey, px, py, i))
            continue;
        MagMoveBegin(i, at, m, px, py);
        return true;
    }
    const f32 stand = MagMoveStand(i);
    if (stand > 0 && distance > stand && !MagBehaviorOwns(i) && distance <= 900 * MagBodyScale() && distance > 0) {
        const f32 step = fminf(distance - stand, e->speed * MagMovePercent(handle) * dt);
        MagMoveEnemy(i, dx / distance * step, dy / distance * step);
    }
    return true;
}
// --- Animasyon: saldirinin klibi vurus karesi hazirligin sonuna gelecek bicimde yayilir -------------------------------
static bool MagMovePose(int i, int* state, int* direction) {
    const MagEnemy* e = &mag_enemies[i];
    const MagMoveSet* s = e->move || e->phase_left > 0 ? MagMoveSetOf(e->template_id) : NULL;
    if (!s || !e->pose.enabled) return false;
    const MagAnimSet* set = &mag_anim_sets[e->pose.set];
    if (e->phase_left > 0) {
        const int phase = MagEnemyPhase(mag_objects[i].handle);
        const char* clip = phase ? s->phase[phase - 1].clip : "";
        const int id = clip[0] ? MagAnimClipId(set, clip) : -1;
        *state = id >= 0 ? id : MAG_ANIM_IDLE;
        return true;
    }
    if (e->move > s->count) return false;
    const MagMove* m = &s->move[e->move - 1];
    const int id = m->clip[0] ? MagAnimClipId(set, m->clip) : -1;
    *state = id >= 0 ? id : MAG_ANIM_ATTACK;
    *direction = MagAnimDirection(e->move_dx, e->move_dy, *direction);
    return true;
}
static void MagMovePoseFrame(int i) {
    MagEnemy* e = &mag_enemies[i];
    const MagMoveSet* s = e->move ? MagMoveSetOf(e->template_id) : NULL;
    if (!s || e->move > s->count || !e->pose.enabled) return;
    const MagMove* m = &s->move[e->move - 1];
    const f32 t = e->move_time, tail = m->active + m->recover, late = (t - m->windup) / fmaxf(tail, 0.001f);
    if (e->pose.state == MAG_ANIM_ATTACK && !m->hit && mag_anim_sets[e->pose.set].attack_phases) {
        const int part = t < m->windup ? 0 : t < m->windup + m->active ? 1 : 2;
        MagPhasePose(&e->pose, part,
                     part == 0   ? t / fmaxf(m->windup, 0.001f)
                     : part == 1 ? (t - m->windup) / fmaxf(m->active, 0.001f)
                                 : (t - m->windup - m->active) / fmaxf(m->recover, 0.001f));
        return;
    }
    if (e->pose.state < 0) return;
    const int count = MagPoseClip(&e->pose)->count;
    int frame;
    if (m->hit && m->hit <= count) {
        const int first = m->hit - 1;
        frame = t < m->windup ? (int)(t / fmaxf(m->windup, 0.001f) * (f32)first) : first + (int)(late * (f32)(count - first));
    } else
        frame = (int)(t / fmaxf(m->windup + tail, 0.001f) * (f32)count);
    e->pose.frame = frame < 0 ? 0 : frame >= count ? count - 1 : frame;
}
// --- Yerdeki isaret ---------------------------------------------------------------------------------------------------
// Disbukey cokgeni satir satir doldurur (dunya pikseli).
static void MagFloorPoly(const f32 (*pt)[2], int n, u32 color) {
    f32 top = 1e9f, bottom = -1e9f;
    for (int i = 0; i < n; ++i) top = fminf(top, pt[i][1]), bottom = fmaxf(bottom, pt[i][1]);
    const f32 row = fmaxf(1, 2 / MagCameraZoom());
    for (f32 y = floorf(top / row) * row; y < bottom; y += row) {
        const f32 at = y + row * 0.5f;
        f32 left = 1e9f, right = -1e9f;
        for (int i = 0; i < n; ++i) {
            const f32 *a = pt[i], *b = pt[(i + 1) % n];
            if ((a[1] <= at) == (b[1] <= at)) continue;
            const f32 x = a[0] + (at - a[1]) / (b[1] - a[1]) * (b[0] - a[0]);
            left = fminf(left, x), right = fmaxf(right, x);
        }
        if (right > left) MagRoomRect(left, y, right - left, row, color);
    }
}
static void MagFloorSector(f32 cx, f32 cy, f32 r, f32 middle, f32 half, u32 color) { // radyan; yarisi en cok 90 derece: disbukey
    const int parts = half > 1.5f ? 2 : 1;
    for (int k = 0; k < parts; ++k) {
        const f32 from = middle - half + (f32)k * (2 * half / (f32)parts), wide = 2 * half / (f32)parts;
        f32 pt[18][2] = {{cx, cy}};
        for (int i = 0; i <= 16; ++i)
            pt[i + 1][0] = cx + cosf(from + wide * (f32)i / 16) * r, pt[i + 1][1] = cy + sinf(from + wide * (f32)i / 16) * r;
        MagFloorPoly((const f32(*)[2])pt, 18, color);
    }
}
static void MagMoveMark(int i, const MagMove* m, f32 part, u32 color) { // part: 0..1 dolan bolum
    f32 cx, cy, dx, dy;
    MagMoveAim(i, m, &cx, &cy, &dx, &dy);
    const f32 k = MagReachFactor(mag_objects[i].handle);
    if (m->shape == MAG_MOVE_CIRCLE)
        MagFloorSector(cx, cy, m->radius * k * part, 0, 3.1415926f, color);
    else if (m->shape == MAG_MOVE_ARC)
        MagFloorSector(cx, cy, m->reach * k * part, atan2f(dy, dx), m->half_angle * 0.0174532925f, color);
    else {
        const f32 length = m->reach * (m->shape == MAG_MOVE_LINE ? k : 1) * part,
                  half = (m->shape == MAG_MOVE_CHARGE ? fmaxf(m->width, mag_props[i].w) : m->width) * 0.5f;
        const f32 pt[4][2] = {{cx - dy * half, cy + dx * half},
                              {cx + dy * half, cy - dx * half},
                              {cx + dy * half + dx * length, cy - dx * half + dy * length},
                              {cx - dy * half + dx * length, cy + dx * half + dy * length}};
        MagFloorPoly(pt, 4, color);
    }
}
static void MagDrawMoveMarks(void) {
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagEnemy* e = &mag_enemies[i];
        if (!e->move || !mag_objects[i].active || mag_objects[i].hidden || e->life <= 0) continue;
        const MagMoveSet* s = MagMoveSetOf(e->template_id);
        if (!s || e->move > s->count) continue;
        const MagMove* m = &s->move[e->move - 1];
        if (m->shape == MAG_MOVE_NONE || e->move_time >= m->windup + m->active) continue;
        const bool strike = e->move_time >= m->windup;
        if (m->shape == MAG_MOVE_CHARGE && strike) continue; // kosarken isaret kalkar
        MagFrameOpacity(strike ? 0.6f : 0.2f);
        MagMoveMark(i, m, 1, m->color);
        MagFrameOpacity(0.3f);
        if (!strike) MagMoveMark(i, m, e->move_time / fmaxf(m->windup, 0.001f), m->color);
        MagFrameOpacity(1);
    }
}
static void MagFireAs(int object, const char* name) {
    const int previous = mag_event_self;
    mag_event_self = object;
    MagKitFire(name);
    mag_event_self = previous;
}
// --- Arena: dovus suresince kapilar kapali ----------------------------------------------------------------------------
static void MagArenaTick(void) {
    if (mag_room_current != MagDataRoom) return;
    MagWhenLoad();
    if (!mag_when_cache.boss[0]) return;
    const int handle = MagLayoutHandle(mag_when_cache.boss), id = MagObjectIndex(handle), slot = MagObjectSlot(handle);
    const bool alive = id >= 0 && MagEnemyValid(id) && mag_enemies[id].life > 0 && !mag_enemies[id].surrendered;
    if (alive && !mag_boss_arena.engaged && !mag_boss_arena.over && mag_player.active) {
        const f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height;
        const MagProp* p = &mag_props[id];
        bool near_ = MagBehaviorFights(id) && fabsf(p->x + p->w * 0.5f - px) + fabsf(p->y + p->d - py) < 500 * MagBodyScale();
        if (mag_when_cache.arena[0]) {
            const int area = MagObjectIndex(MagLayoutHandle(mag_when_cache.arena));
            near_ = area >= 0 && px >= mag_props[area].x && px < mag_props[area].x + mag_props[area].w &&
                    py >= mag_props[area].y && py < mag_props[area].y + mag_props[area].d;
        }
        if (!near_) return;
        mag_boss_arena.engaged = true;
        if (mag_when_cache.arena_music >= 0) (void)Music(mag_when_cache.arena_music);
        return;
    }
    if (!mag_boss_arena.engaged || alive) return;
    mag_boss_arena.engaged = false;
    if (slot >= 0 && mag_objects[slot].parked) return; // odadan cekildi: bitmedi
    mag_boss_arena.over = true;
    if (mag_when_cache.arena_music >= 0) { // odanin ya da bolgenin muzigine doner
        const int music = MagRegionMusic() >= 0 ? MagRegionMusic() : mag_when_cache.music;
        if (music >= 0)
            (void)Music(music);
        else
            (void)StopAudio(AUDIO_MUSIC);
    }
    MagFireAs(handle, mag_when_cache.arena_done);
}
