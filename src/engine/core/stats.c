// Statlar, hasar turleri, guclenmeler, sersemletme ve yetenekler (Eksikler 6). Tanimlar project.mag'de:
//   stat zirh 0 [min N] [max N] [as health|damage|speed|attack_speed|reach|haste|lifesteal]
//   damage fiziksel [zirh]           hasar turu ve ona karsi direnc stati (ilk satir olagan vuruslarin turudur)
//   ability perde [key q] [cooldown 10] [charges 1] [cost yuk 15] [clip q] [event Perde] [locked]
// Oyuncu ve dusman ayni statlari tasir: Get/Set/Add(nesne, STAT_ZIRH), sablonda "zirh 25". Hasar = miktar x 100 /
// (100 + direnc); bekleme = taban x 100 / (100 + haste). Dusmanin stati notr degerden farki olarak durur (MagEnemy.stat).
static const MagStatDef* MagStatAt(int stat) {
    return stat >= 0 && stat < mag_project.stat_count ? &mag_project.stats[stat] : NULL;
}
static f32 MagStatNeutral(int stat) {
    const MagStatDef* d = MagStatAt(stat);
    return d && (d->role == MAG_ROLE_SPEED || d->role == MAG_ROLE_ATTACK_SPEED || d->role == MAG_ROLE_REACH) ? 100.0f : 0.0f;
}
static int MagStatByName(const char* name) {
    for (int i = 0; i < mag_project.stat_count; ++i)
        if (!_stricmp(mag_project.stats[i].name, name)) return i;
    return -1;
}
static int MagDamageTypeByName(const char* name) { // 1'den baslar; bilinmiyorsa 0
    for (int i = 0; i < mag_project.damage_count; ++i)
        if (!_stricmp(mag_project.damages[i].name, name)) return i + 1;
    return 0;
}
static int MagAbilityByName(const char* name) {
    for (int i = 0; i < mag_project.ability_count; ++i)
        if (!_stricmp(mag_project.abilities[i].name, name)) return i;
    return -1;
}
static int MagStatOfRole(int role) {
    for (int i = 0; i < mag_project.stat_count; ++i)
        if (mag_project.stats[i].role == role) return i;
    return -1;
}
// Karakterin stat dizisi (notr degerden farklar); oyuncu ya da dusman degilse NULL.
static f32* MagStatArray(int object) {
    if (object == PLAYER) return mag_hero.stat;
    int id = MagObjectIndex(object);
    return id >= 0 && MagEnemyValid(id) ? mag_enemies[id].stat : NULL;
}
static f32 MagStatGet(int object, int stat) {
    const MagStatDef* d = MagStatAt(stat);
    const f32* values = MagStatArray(object);
    if (!d || !values) return 0;
    if (d->role == MAG_ROLE_HEALTH) return Get(object, MAX_HEALTH);
    if (d->role == MAG_ROLE_DAMAGE) return Get(object, DAMAGE);
    return MagStatNeutral(stat) + values[stat];
}
static bool MagStatSet(int object, int stat, f32 value) {
    const MagStatDef* d = MagStatAt(stat);
    f32* values = MagStatArray(object);
    if (!d || !values || !isfinite(value)) return false;
    value = Clamp(value, d->low, d->high);
    if (d->role == MAG_ROLE_HEALTH) { // artan can eklenir, can dolmaz (Set(.., MAX_HEALTH) doldurur)
        int n = (int)Clamp(roundf(value), 1, 1000000), *life, *maximum;
        if (object == PLAYER) {
            if (!mag_combat_enabled) return MagPlayerHealth(n);
            life = &mag_health, maximum = &mag_max_health;
        } else {
            MagEnemy* e = &mag_enemies[MagObjectIndex(object)];
            if (e->life <= 0) return false;
            life = &e->life, maximum = &e->maximum;
        }
        if (n > *maximum && *life > 0) *life += n - *maximum;
        *maximum = n;
        if (*life > n) *life = n;
        return true;
    }
    if (d->role == MAG_ROLE_DAMAGE) return Set(object, DAMAGE, fmaxf(1, value));
    values[stat] = value - MagStatNeutral(stat);
    return true;
}

// --- Guclenme (Boost) ---------------------------------------------------------------------------------------------------
// Gorevli stat ile motorun ozelligi ayni guclenmeyi paylasir (STAT_SG 'as damage' = DAMAGE). -1: guclenmez.
static int MagBoostProperty(int property) {
    const MagStatDef* d = property >= MAG_STAT_BASE ? MagStatAt(property - MAG_STAT_BASE) : NULL;
    if (property >= MAG_STAT_BASE) {
        if (!d || d->role == MAG_ROLE_HEALTH) return -1;
        return d->role == MAG_ROLE_DAMAGE         ? DAMAGE
               : d->role == MAG_ROLE_SPEED        ? SPEED
               : d->role == MAG_ROLE_ATTACK_SPEED ? COMBO_SPEED
               : d->role == MAG_ROLE_REACH        ? COMBO_REACH
                                                  : property;
    }
    if (property == WALK_SPEED || property == RUN_SPEED) return SPEED;
    return property == SPEED || property == DAMAGE || property == COMBO_SPEED || property == COMBO_REACH ||
                   property == COMBO_ANGLE || property == DAMAGE_TAKEN
               ? property
               : -1;
}
static f32 MagBoostOf(int object, int property) {
    int sum = 0;
    for (int i = 0; i < mag_boost_count; ++i)
        if (mag_boosts[i].object == object && mag_boosts[i].property == property) sum += mag_boosts[i].percent;
    return (f32)sum;
}
static f32 MagBoosted(int object, int property, f32 base) {
    return mag_boost_count ? base * fmaxf(0, 100 + MagBoostOf(object, property)) / 100.0f : base;
}
bool Boost(int object, int property, int percent, int milliseconds, int source) {
    property = MagBoostProperty(property);
    if (property < 0 || !MagStatArray(object) || percent < -100 || percent > 10000 || milliseconds < 0 || milliseconds > 3600000)
        return false;
    int k = 0;
    while (k < mag_boost_count &&
           (mag_boosts[k].object != object || mag_boosts[k].property != property || mag_boosts[k].source != source))
        ++k; // ayni kaynak yenilenir, baska kaynak toplanir
    if (!percent) { // 0: o kaynagin guclenmesini kaldirir
        if (k < mag_boost_count) {
            mag_boosts[k] = mag_boosts[--mag_boost_count];
            MAG_CLEAR(mag_boosts[mag_boost_count]);
        }
        return true;
    }
    if (k == MAG_BOOST_LIMIT) return MagLookFail("BOOST: 128 in use");
    if (k == mag_boost_count) ++mag_boost_count;
    mag_boosts[k] = (MagBoost){object, property, percent, source, milliseconds ? (f32)milliseconds / 1000.0f : -1.0f};
    return true;
}
static f32 MagStatRoleOf(int object, int role) { // gorevli statin tabani; stat yoksa notr
    int stat = MagStatOfRole(role);
    if (stat < 0) return role == MAG_ROLE_HASTE || role == MAG_ROLE_LIFESTEAL ? 0.0f : 100.0f;
    return MagStatGet(object, stat);
}
static f32 MagMovePercent(int object) {
    return fmaxf(0, MagBoosted(object, SPEED, MagStatRoleOf(object, MAG_ROLE_SPEED)) / 100.0f) *
           (object == PLAYER ? 1 : MagRegionFactor(SPEED) * MagPhaseFactor(object, SPEED));
}
static f32 MagAttackSpeed(int object) { // en yavas %10
    f32 base = MagStatRoleOf(object, MAG_ROLE_ATTACK_SPEED);
    if (object == PLAYER) base *= (f32)(100 + mag_melee.speed_bonus) / 100.0f;
    return Clamp(MagBoosted(object, COMBO_SPEED, base) / 100.0f * (object == PLAYER ? 1 : MagPhaseFactor(object, COMBO_SPEED)),
                 0.1f, 20);
}
static f32 MagReachFactor(int object) {
    f32 base = MagStatRoleOf(object, MAG_ROLE_REACH);
    if (object == PLAYER) base *= (f32)(100 + mag_melee.reach_bonus) / 100.0f;
    return fmaxf(0, MagBoosted(object, COMBO_REACH, base) / 100.0f);
}
static int MagAttackPowerOf(int object) {
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    int base = object == PLAYER ? mag_attack_power : id >= 0 ? mag_enemies[id].damage : 0;
    const f32 region =
        object == PLAYER ? 1 : MagRegionFactor(DAMAGE) * MagPhaseFactor(object, DAMAGE); // bolge ve evre (Eksikler 16)
    if (!mag_boost_count && region == 1.0f) return base;
    return (int)Clamp(roundf(MagBoosted(object, DAMAGE, (f32)base) * region), 0, 1000000);
}
// Guclenmelerle birlikte deger (Get taban degeri verir).
static f32 MagStatRound(f32 percent) { // carpan -> yuzde: 1.2 x 100 tam 120 (oyun dilinin uc basamagi)
    return roundf(percent * 1000.0f) / 1000.0f;
}
f32 Stat(int object, int property) {
    int k = MagBoostProperty(property);
    if (!MagStatArray(object)) return 0;
    if (k == DAMAGE) return (f32)MagAttackPowerOf(object);
    if (k == COMBO_SPEED) return MagStatRound(MagAttackSpeed(object) * 100.0f);
    if (k == COMBO_REACH) return MagStatRound(MagReachFactor(object) * 100.0f);
    if (k == SPEED)
        return property >= MAG_STAT_BASE ? MagStatRound(MagMovePercent(object) * 100.0f)
                                         : Get(object, property) * MagMovePercent(object);
    return k < 0 ? Get(object, property) : MagBoosted(object, k, Get(object, property));
}

// --- Hasar --------------------------------------------------------------------------------------------------------------
static int MagResistDamage(int attacker, int target, int amount, int type) {
    if (amount < 1) return 0;
    int from = attacker == PLAYER ? -1 : MagObjectIndex(attacker), to = target == PLAYER ? -1 : MagObjectIndex(target);
    if (!type) type = attacker == PLAYER ? mag_hero.type : from >= 0 && MagEnemyValid(from) ? mag_enemies[from].type : 0;
    if (!type) type = 1; // olagan vurus: ilk 'damage' satiri
    f32 value = (f32)amount;
    if (type <= mag_project.damage_count && mag_project.damages[type - 1].resist >= 0) {
        f32 r = Stat(target, MAG_STAT_BASE + mag_project.damages[type - 1].resist);
        value *= r >= 0 ? 100.0f / (100.0f + r) : 2.0f - 100.0f / (100.0f - r); // eksi direnc: en cok iki kat
    }
    f32 taken = target == PLAYER ? mag_hero.taken : to >= 0 && MagEnemyValid(to) ? mag_enemies[to].taken : 0;
    taken = MagBoosted(target, DAMAGE_TAKEN, 100 + taken);
    if (taken <= 0) return 0; // hic hasar almaz
    return (int)Clamp(roundf(value * taken / 100.0f), 1, 1000000);
}
static void MagLifesteal(int attacker, int dealt) {
    if (dealt < 1 || MagStatOfRole(MAG_ROLE_LIFESTEAL) < 0) return;
    int id = attacker == PLAYER ? -1 : MagObjectIndex(attacker);
    if (attacker != PLAYER && (id < 0 || !MagEnemyValid(id) || mag_enemies[id].life <= 0)) return;
    f32 percent = Stat(attacker, MAG_STAT_BASE + MagStatOfRole(MAG_ROLE_LIFESTEAL));
    f32* left = attacker == PLAYER ? &mag_hero.steal : &mag_enemies[id].steal;
    if (percent <= 0) return;
    *left += (f32)dealt * percent / 100.0f;
    int n = (int)floorf(*left + 0.0001f);
    *left = fmaxf(0, *left - (f32)n);
    if (n < 1) return;
    if (attacker == PLAYER)
        (void)MagHeal(n);
    else
        mag_enemies[id].life =
            n > mag_enemies[id].maximum - mag_enemies[id].life ? mag_enemies[id].maximum : mag_enemies[id].life + n;
}
static void MagStruckBegin(void) {
    memset(mag_struck, 0, sizeof(mag_struck));
    mag_struck_count = 0;
}
static bool MagStruckHas(int handle) {
    for (int i = 0; i < mag_struck_count; ++i)
        if (mag_struck[i] == handle) return true;
    return false;
}
static void MagStruckAdd(int handle) {
    if (mag_struck_count < MAG_STRUCK_LIMIT && !MagStruckHas(handle)) mag_struck[mag_struck_count++] = handle;
}
// Yuvadaki hedefe vurus: direnc, vurus sonucu, can calma. Donus: verilen hasar.
static int MagStrikeSlot(int attacker, int i, int amount, int type, f32 fx, f32 fy, f32 stagger) {
    int handle = mag_objects[i].handle;
    if (!MagEnemyValid(i)) { // kirilabilir nesne: direnci yok
        if (!MagBreakAt(i) || amount < 1) return 0;
        MagStruckAdd(handle);
        MagDealHit(i, amount, fx, fy, stagger);
        return amount;
    }
    if (mag_enemies[i].life <= 0 || mag_enemies[i].surrendered || MagPhaseGuard(i)) return 0;
    int damage = MagResistDamage(attacker, handle, amount, type), before = mag_enemies[i].life;
    MagStruckAdd(handle);
    if (damage < 1) return 0;
    MagDealHit(i, damage, fx, fy, stagger);
    int dealt = damage < before ? damage : before;
    MagLifesteal(attacker, dealt);
    return dealt;
}
// Oyuncuya vurus (dusman saldirisi, tuzak): saklanan, dokunulmaz ya da dusen oyuncuya islemez.
static int MagStrikePlayer(int attacker, int amount, int type) {
    int damage = MagResistDamage(attacker, PLAYER, amount, type), before = mag_health;
    if (damage < 1 || !MagHurt(damage)) return 0;
    MagLifesteal(attacker, before - mag_health);
    return before - mag_health;
}
static bool MagBodyFoot(int object, f32* x, f32* y) {
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    if (object != PLAYER && id < 0) return false;
    *x = id < 0 ? mag_player.x + mag_player.width * 0.5f : mag_props[id].x + mag_props[id].w * 0.5f;
    *y = id < 0 ? mag_player.y + mag_player.height : mag_props[id].y + mag_props[id].d;
    return object != PLAYER || mag_player.active;
}
int Strike(int attacker, int target, int amount, int type) {
    if (amount < 1 || amount > 1000000 || type < 0 || type > MAG_DAMAGE_LIMIT || (type && type > mag_project.damage_count))
        return 0;
    if (target == PLAYER) return MagStrikePlayer(attacker, amount, type);
    int i = MagObjectIndex(target);
    if (i < 0) return 0;
    f32 ax, ay, bx, by, fx = 0, fy = 0;
    if (MagBodyFoot(attacker, &ax, &ay) && MagBodyFoot(target, &bx, &by)) {
        f32 dx = bx - ax, dy = by - ay, length = sqrtf(dx * dx + dy * dy);
        if (length > 0.001f) fx = dx / length, fy = dy / length;
    }
    return MagStrikeSlot(attacker, i, amount, type, fx, fy, 0);
}
// Daire: merkezin cevresindeki dusman ve kirilabilir nesneler; damage 0 yalniz bulur (foreach ... in hits).
int HitCircle(f32 x, f32 y, f32 radius, int damage) {
    MagStruckBegin();
    if (!isfinite(x) || !isfinite(y) || !isfinite(radius) || radius <= 0 || damage < 0) return 0;
    bool hits[MAG_PROP_MAX] = {0};
    int count = 0;
    for (int i = 0; i < mag_prop_count; ++i) {
        f32 tx, ty, half;
        if (!MagHitTarget(i, x, y, &tx, &ty, &half)) continue;
        f32 dx = tx - x, dy = ty - y, distance = sqrtf(dx * dx + dy * dy);
        if (distance > radius + half || !MagLineClear(x, y, tx, ty, i)) continue;
        hits[i] = true, ++count;
    }
    for (int i = 0; i < mag_prop_count; ++i)
        if (hits[i]) {
            f32 dx = mag_props[i].x + mag_props[i].w * 0.5f - x, dy = mag_props[i].y + mag_props[i].d - y,
                length = sqrtf(dx * dx + dy * dy);
            MagStruckAdd(mag_objects[i].handle);
            if (damage)
                (void)MagStrikeSlot(PLAYER, i, damage, 0, length > 0.001f ? dx / length : 0, length > 0.001f ? dy / length : 0,
                                    0.15f);
        }
    return count;
}
// Sicrama: nesneye en yakin, bu vurusta henuz vurulmamis canli dusman; aradaki duvar keser. Yoksa -1.
int NextTarget(int object, f32 radius) {
    f32 x, y, best = radius;
    int found = -1;
    if (!isfinite(radius) || radius <= 0 || !MagBodyFoot(object, &x, &y)) return -1;
    for (int i = 0; i < mag_prop_count; ++i) {
        f32 tx, ty, half;
        int handle = mag_objects[i].handle;
        if (!MagEnemyValid(i) || handle == object || mag_objects[i].hidden || MagStruckHas(handle) ||
            !MagHitTarget(i, x, y, &tx, &ty, &half))
            continue;
        f32 dx = tx - x, dy = ty - y, distance = sqrtf(dx * dx + dy * dy);
        if (distance > best || !MagLineClear(x, y, tx, ty, i)) continue;
        best = distance;
        found = handle;
    }
    return found;
}

// --- Sersemletme ve savurma ----------------------------------------------------------------------------------------------
static bool MagHeroStunned(void) {
    return mag_hero.stun > 0;
}
bool Stun(int object, int milliseconds) {
    if (milliseconds < 1 || milliseconds > 60000) return false;
    f32 seconds = (f32)milliseconds / 1000.0f;
    if (object == PLAYER) {
        if (!mag_player.active || (mag_combat_enabled && mag_health <= 0)) return false;
        mag_hero.stun = fmaxf(mag_hero.stun, seconds);
        mag_swing_pending = false;
        if (mag_melee.step) MagMeleeStop();
        return true;
    }
    int id = MagObjectIndex(object);
    if (id < 0 || !MagEnemyValid(id) || mag_enemies[id].life <= 0 || mag_enemies[id].surrendered) return false;
    MagEnemy* e = &mag_enemies[id];
    if (e->boss) seconds *= (f32)mag_boss_stun / 100.0f; // ayar boss_stun
    if (e->stun_again > 0) seconds *= 0.5f; // ayar stun_again: kisa surede ikinci kez yarisi
    if (mag_stun_again) e->stun_again = (f32)mag_stun_again / 1000.0f;
    if (seconds <= 0) return false;
    e->stun = fmaxf(e->stun, seconds);
    e->dazed = fmaxf(e->dazed, seconds);
    e->windup = 0;
    e->attack_duration = 0;
    return true;
}
// Savurma: nesneyi 'from'dan uzaga (eksi: ona dogru) kaydirir; duvarda durur.
bool Knockback(int object, int from, f32 distance) {
    f32 ax, ay, bx, by;
    if (!isfinite(distance) || fabsf(distance) > 2000 || object == from || !MagBodyFoot(object, &bx, &by) ||
        !MagBodyFoot(from, &ax, &ay))
        return false;
    f32 dx = bx - ax, dy = by - ay, length = sqrtf(dx * dx + dy * dy);
    if (length < 0.001f) dx = 0, dy = 1, length = 1;
    if (distance < 0) distance = fmaxf(distance, -length); // cekilen, cekenin otesine gecmez
    f32 px = dx / length * distance, py = dy / length * distance;
    if (object == PLAYER) {
        mag_hero.push_x = px, mag_hero.push_y = py, mag_hero.push_left = 0.15f;
        return true;
    }
    int id = MagObjectIndex(object);
    if (!MagEnemyValid(id) || mag_enemies[id].life <= 0) return false;
    mag_enemies[id].push_x = px, mag_enemies[id].push_y = py, mag_enemies[id].push_left = 0.15f;
    return true;
}
// Bu adimda alinacak yol: kalan yol kalan surede esit biter.
static bool MagPushStep(f32* x, f32* y, f32* left, f32 dt, f32* dx, f32* dy) {
    if (*left <= 0) return false;
    f32 part = fminf(1, dt / *left);
    *dx = *x * part, *dy = *y * part;
    *x -= *dx, *y -= *dy;
    *left = fmaxf(0, *left - dt);
    if (*left <= 0) *x = *y = 0;
    return true;
}
// Teslim: can biter ama olmez; dovusmez, vurulmaz, konusulur (ON_SURRENDER, ON_USE).
static void MagSurrenderNow(int i) {
    MagEnemy* e = &mag_enemies[i];
    e->life = 1;
    e->surrendered = true;
    e->windup = e->attack_duration = e->stun = e->dazed = e->push_left = 0;
    mag_agents[i].mode = mag_agents[i].state = BEHAVIOR_NONE;
    mag_agents[i].waypoint = 0;
    mag_objects[i].moving = false;
}
static int MagEnemyNamedClip(int i, const char* name) {
    const MagAnimPose* pose = &mag_enemies[i].pose;
    return pose->enabled ? MagAnimClipId(&mag_anim_sets[pose->set], name) : -1;
}
static int MagSurrenderClip(int i) {
    return MagEnemyNamedClip(i, "surrender");
}
static int MagStunClip(int i) {
    return MagEnemyNamedClip(i, "stun");
}

// --- Isin -----------------------------------------------------------------------------------------------------------------
bool Beam(const char* image, int from, int to, int milliseconds) {
    f32 x, y;
    int ordinal = MagContentOrdinal(image, MAG_CONTENT_IMAGE);
    const char* file = ordinal < 0 ? NULL : MagContentFileAt(MAG_CONTENT_IMAGE, ordinal);
    if (!file || MagLoadImage(file) < 0 || milliseconds < 1 || milliseconds > 60000 || !MagBodyFoot(from, &x, &y) ||
        !MagBodyFoot(to, &x, &y))
        return MagLookFail("BEAM: @image, two objects, milliseconds 1..60000");
    if (mag_beam_count == MAG_BEAM_LIMIT) { // dolu: en eskinin yerine
        memmove(mag_beams, mag_beams + 1, (MAG_BEAM_LIMIT - 1) * sizeof(*mag_beams));
        --mag_beam_count;
    }
    mag_beams[mag_beam_count++] = (MagBeam){mag_sim_tick, ordinal + 1, from, to, milliseconds};
    return true;
}
static void MagTickBeams(void) {
    int n = 0;
    for (int i = 0; i < mag_beam_count; ++i) {
        f32 x, y;
        const MagBeam* b = &mag_beams[i];
        if ((mag_sim_tick - b->start) * 1000 < (uint64_t)b->ms * 60 && MagBodyFoot(b->from, &x, &y) && MagBodyFoot(b->to, &x, &y))
            mag_beams[n++] = *b;
    }
    if (n < mag_beam_count) memset(mag_beams + n, 0, (size_t)(mag_beam_count - n) * sizeof(*mag_beams));
    mag_beam_count = n;
}
static bool MagBodyMiddle(int object, f32* x, f32* y) {
    if (!MagBodyFoot(object, x, y)) return false;
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    *y -= (id < 0 ? mag_player.height : mag_props[id].d + mag_props[id].height) * 0.5f;
    return true;
}
static void MagDrawBeams(void) { // govdenin ortasindan ortasina, gorsel yan yana doseli
    for (int i = 0; i < mag_beam_count; ++i) {
        f32 x, y, tx, ty;
        const char* file = MagContentFileAt(MAG_CONTENT_IMAGE, mag_beams[i].image - 1);
        MagAnimStretch line = {.image = file ? MagLoadImage(file) : -1, .tip_image = -1};
        if (line.image < 0 || !MagBodyMiddle(mag_beams[i].from, &x, &y) || !MagBodyMiddle(mag_beams[i].to, &tx, &ty)) continue;
        MagDrawStretchLine(&line, x, y, tx, ty, 1, (f32)mag_pixel_scale);
    }
}

// --- Yetenekler -----------------------------------------------------------------------------------------------------------
static const MagAbilityDef* MagAbilityAt(int ability) {
    return ability >= 0 && ability < mag_project.ability_count ? &mag_project.abilities[ability] : NULL;
}
static f32 MagAbilityCooldown(const MagAbilityDef* d) { // haste ile bekleme (saniye)
    int stat = MagStatOfRole(MAG_ROLE_HASTE);
    f32 haste = stat < 0 ? 0 : Stat(PLAYER, MAG_STAT_BASE + stat);
    return d->cooldown * 100.0f / fmaxf(10, 100 + haste);
}
static bool MagAbilityPaid(const MagAbilityDef* d, bool spend) {
    if (!d->cost || d->cost_value == -1) return true;
    if (d->cost_value == -2) return spend ? MagSpendStamina((f32)d->cost) : !mag_max_stamina || mag_stamina >= (f32)d->cost;
    if (MagValue(d->cost_value) < d->cost) return false;
    return !spend || MagAddValue(d->cost_value, -d->cost);
}
static bool MagAbilityFree(void) { // oyuncu simdi yetenek kullanabilir mi
    return mag_player.active && !mag_modal_frame && !Talking() && !MiniActive() && !MagTransitioning() && !UIHasFocus() &&
           !mag_inventory_visible && !mag_cutscene && (!mag_combat_enabled || mag_health > 0) && !MagHeroStunned() &&
           mag_ground.fall <= 0 && mag_ground.lock <= 0 && !mag_kit.hidden && mag_dodge_time <= 0 && !ActionActive();
}
int AbilityCharges(int ability) {
    const MagAbilityDef* d = MagAbilityAt(ability);
    if (!d || mag_hero.ability[ability].off) return 0;
    return d->cooldown > 0 ? mag_hero.ability[ability].charges : d->charges;
}
int AbilityTime(int ability) {
    const MagAbilityDef* d = MagAbilityAt(ability);
    if (!d || mag_hero.ability[ability].off || mag_hero.ability[ability].charges >= d->charges) return 0;
    return (int)ceilf(mag_hero.ability[ability].cool * 1000.0f - 0.01f);
}
bool SetAbility(int ability, bool enabled) {
    const MagAbilityDef* d = MagAbilityAt(ability);
    if (!d) return false;
    if (enabled && mag_hero.ability[ability].off) mag_hero.ability[ability] = (MagAbilityState){d->charges, 0, false};
    mag_hero.ability[ability].off = !enabled;
    return true;
}
bool AbilityGive(int ability, int charges) {
    const MagAbilityDef* d = MagAbilityAt(ability);
    if (!d || charges < 1 || mag_hero.ability[ability].off) return false;
    MagAbilityState* s = &mag_hero.ability[ability];
    s->charges = charges >= d->charges - s->charges ? d->charges : s->charges + charges;
    if (s->charges == d->charges) s->cool = 0;
    return true;
}
bool UseAbility(int ability) {
    const MagAbilityDef* d = MagAbilityAt(ability);
    if (!d || AbilityCharges(ability) < 1 || !MagAbilityFree() || !MagAbilityPaid(d, false)) return false;
    (void)MagAbilityPaid(d, true);
    MagAbilityState* s = &mag_hero.ability[ability];
    if (d->cooldown > 0) {
        if (s->charges >= d->charges) s->cool = MagAbilityCooldown(d);
        --s->charges;
    }
    int clip = d->clip[0] && mag_player_pose.enabled ? MagAnimClipId(&mag_anim_sets[mag_player_pose.set], d->clip) : -1;
    if (clip >= 0) {
        if (mag_melee.step) MagMeleeStop(); // yetenegin klibi diziyi keser
        mag_swing_pending = false;
        (void)MagPlayPose(&mag_player_pose, clip);
    }
    if (d->event[0]) {
        int previous = mag_event_self;
        mag_event_self = PLAYER;
        MagKitFire(d->event);
        mag_event_self = previous;
    }
    return true;
}
static void MagTickAbilities(void) {
    for (int i = 0; i < mag_project.ability_count; ++i)
        if (MagActionPressed(INPUT_LEFT + MAG_ABILITY_SLOT + i)) (void)UseAbility(i);
}

// --- Adim, oda ve proje ---------------------------------------------------------------------------------------------------
static void MagTickStats(f32 dt) {
    if (!mag_player.active || mag_modal_frame || Talking() || MiniActive() || MagTransitioning() || dt <= 0) return;
    int n = 0;
    for (int i = 0; i < mag_boost_count; ++i) {
        MagBoost b = mag_boosts[i];
        if (!MagStatArray(b.object)) continue; // kaldirilan nesne
        if (b.left >= 0) {
            b.left -= dt;
            if (b.left <= 0.0001f) continue;
        }
        mag_boosts[n++] = b;
    }
    if (n < mag_boost_count) memset(mag_boosts + n, 0, (size_t)(mag_boost_count - n) * sizeof(*mag_boosts));
    mag_boost_count = n;
    mag_hero.stun = fmaxf(0, mag_hero.stun - dt);
    f32 dx, dy;
    if (MagPushStep(&mag_hero.push_x, &mag_hero.push_y, &mag_hero.push_left, dt, &dx, &dy)) MagMoveFeet(dx, dy);
    for (int i = 0; i < mag_prop_count; ++i) {
        MagEnemy* e = &mag_enemies[i];
        if (!e->defined) continue;
        e->stun_again = fmaxf(0, e->stun_again - dt);
        e->dazed = fmaxf(0, e->dazed - dt);
        if (MagPushStep(&e->push_x, &e->push_y, &e->push_left, dt, &dx, &dy) && e->life > 0) MagMoveEnemy(i, dx, dy);
    }
    for (int i = 0; i < mag_project.ability_count; ++i) {
        const MagAbilityDef* d = &mag_project.abilities[i];
        MagAbilityState* s = &mag_hero.ability[i];
        if (s->charges >= d->charges) continue;
        s->cool -= dt;
        if (s->cool > 0.0001f) continue;
        ++s->charges;
        s->cool = s->charges < d->charges ? MagAbilityCooldown(d) : 0;
    }
    MagTickAbilities();
}
static void MagResetStatsRoom(void) { // oda degisince: nesnelere bagli olanlar gider, oyuncunun guclenmesi kalir
    int n = 0;
    for (int i = 0; i < mag_boost_count; ++i)
        if (mag_boosts[i].object == PLAYER) mag_boosts[n++] = mag_boosts[i];
    memset(mag_boosts + n, 0, (size_t)(MAG_BOOST_LIMIT - n) * sizeof(*mag_boosts));
    mag_boost_count = n;
    memset(mag_beams, 0, sizeof(mag_beams));
    mag_beam_count = 0;
    MagStruckBegin();
    mag_hero.stun = mag_hero.push_x = mag_hero.push_y = mag_hero.push_left = 0;
}
static void MagResetStats(void) {
    MAG_CLEAR(mag_hero);
    mag_boost_count = 0;
    MagResetStatsRoom();
    mag_boss_stun = 100;
    mag_stun_again = 0;
}
static void MagStatsProject(void) {
    for (int i = 0; i < mag_project.stat_count; ++i) {
        const MagStatDef* d = &mag_project.stats[i];
        if (d->role == MAG_ROLE_HEALTH) {
            if (d->start >= 1) (void)MagPlayerHealth((int)d->start);
        } else if (d->role == MAG_ROLE_DAMAGE) {
            if (d->start >= 1) (void)MagAttackPower((int)d->start);
        } else
            mag_hero.stat[i] = d->start - MagStatNeutral(i);
    }
    for (int i = 0; i < mag_project.ability_count; ++i)
        mag_hero.ability[i] = (MagAbilityState){mag_project.abilities[i].charges, 0, mag_project.abilities[i].locked};
}
