// Ozellik modeli: Get/Set/Add tek kalipla her tutamaci (PLAYER, CAMERA, nesne) okur/yazar.
// Dogrulama mevcut paket fonksiyonlarinda kalir; bu dosya yalniz yonlendirir.
#define MAG_PALETTE_ROWS 255 // palet resminde olmayan satir: cizim kendi renkleriyle
static bool MagPropertyInt(f32 value, int minimum, int maximum, int* out) {
    if (!isfinite(value)) return false;
    f32 r = roundf(value);
    if (r < (f32)minimum || r > (f32)maximum) return false;
    *out = (int)r;
    return true;
}
static bool MagPropertyColor(f32 value, u32* out) {
    int v;
    if (!MagPropertyInt(value, 0, 0xFFFFFF, &v)) return false;
    *out = (u32)v;
    return true;
}
// Cizimin bir pikselinin oyundaki boyu: animasyonun olcegi ('scale', 'native', art_scale); animasyonsuz govde olcegi.
static f32 MagPoseDrawScale(const MagAnimPose* pose, f32 width, f32 height, f32 own) {
    if (!pose->enabled) return own;
    f32 sx, sy;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    MagPoseScale(set, width, height, &sx, &sy);
    return set->native ? sx * own : sx;
}
static f32 MagGetPlayer(int property) {
    switch (property) {
    case X: return MagPlayerX();
    case Y: return MagPlayerY();
    case WIDTH: return mag_player.width;
    case HEIGHT: return mag_player.height;
    case SCALE: return mag_player.height / 40.0f;
    case COLOR: return (f32)mag_player.color;
    case VISIBLE: return mag_player.active ? 1.0f : 0.0f;
    case FACING: return (f32)mag_direction;
    case WALK_SPEED: return mag_player.walk_speed;
    case RUN_SPEED: return mag_player.run_speed;
    case USE_RANGE: return mag_use_range;
    case HEALTH: return (f32)mag_health;
    case MAX_HEALTH: return (f32)mag_max_health;
    case STAMINA: return (f32)MagStamina();
    case MAX_STAMINA: return (f32)mag_max_stamina;
    case DAMAGE: return (f32)mag_attack_power;
    case ATTACK_DELAY: return mag_attack_delay;
    case WEAPON: return (f32)mag_weapon;
    case DEPTH: return mag_player.height * 0.2f;
    case COMBO_REACH: return (f32)(100 + mag_melee.reach_bonus);
    case COMBO_SPEED: return (f32)(100 + mag_melee.speed_bonus);
    case COMBO_ANGLE: return (f32)(100 + mag_melee.angle_bonus);
    case DASH_READY: return mag_melee.dash_locked ? 0.0f : 1.0f;
    case DASHING: return mag_dodge_time > 0 ? 1.0f : 0.0f;
    case DAMAGE_TYPE: return (f32)mag_hero.type;
    case DAMAGE_TAKEN: return 100 + mag_hero.taken;
    case COMBO_STEP: return (f32)mag_melee.step;
    case FOOT_X: return mag_player.x + mag_player.width * 0.5f;
    case FOOT_Y: return mag_player.y + mag_player.height;
    case PALETTE: return (f32)mag_player.palette;
    case REFLECTION: return mag_player.unreflected ? 0.0f : 1.0f;
    case STUNNED: return MagHeroStunned() ? 1.0f : 0.0f;
    case DRAW_SCALE:
        return mag_player_pose.enabled ? MagPoseDrawScale(&mag_player_pose, mag_player.width, mag_player.height, 1)
                                       : MagBodyScale();
    default: return 0;
    }
}
static bool MagSetPlayer(int property, f32 value) {
    int n;
    u32 c;
    switch (property) {
    case X: return isfinite(value) && Player(value, mag_player.y);
    case Y: return isfinite(value) && Player(mag_player.x, value);
    case WIDTH: return MagPlayerSize(value, mag_player.height);
    case HEIGHT: return MagPlayerSize(mag_player.width, value);
    case SCALE: return MagPlayerScale(value);
    case COLOR:
        if (!MagPropertyColor(value, &c)) return false;
        MagPlayerColor(c);
        return true;
    case PALETTE:
        if (!MagPropertyInt(value, 0, MAG_PALETTE_ROWS, &n)) return false;
        mag_player.palette = n;
        return true;
    case REFLECTION:
        if (!MagPropertyInt(value, 0, 1, &n)) return false;
        mag_player.unreflected = !n;
        return true;
    case FACING:
        if (!MagPropertyInt(value, FACE_DOWN, FACE_UP, &n)) return false;
        mag_direction = n;
        return true;
    case WALK_SPEED: return MagWalkSpeed(value);
    case RUN_SPEED: return MagRunSpeed(value);
    case USE_RANGE: return MagUseRange(value);
    case COMBO_REACH:
    case COMBO_SPEED:
    case COMBO_ANGLE: // dizi: yuzde 10..1000 (betik guclenmesi)
        if (!MagPropertyInt(value, 10, 1000, &n)) return false;
        if (property == COMBO_REACH)
            mag_melee.reach_bonus = n - 100;
        else if (property == COMBO_SPEED)
            mag_melee.speed_bonus = n - 100;
        else
            mag_melee.angle_bonus = n - 100;
        return true;
    case DAMAGE_TYPE:
        if (!MagPropertyInt(value, 0, mag_project.damage_count, &n)) return false;
        mag_hero.type = n;
        return true;
    case DAMAGE_TAKEN:
        if (!isfinite(value) || value < 0 || value > 10000) return false;
        mag_hero.taken = value - 100;
        return true;
    case DASH_READY:
        if (!MagPropertyInt(value, 0, 1, &n)) return false;
        mag_melee.dash_locked = n == 0;
        return true;
    case HEALTH:
        if (!mag_combat_enabled || !MagPropertyInt(value, -1000000, 2000000, &n)) return false;
        if (mag_health > 0 && n <= 0) MagTaleDeath(); // betik oldurdu: olum sayaci (tale.c)
        mag_health = n < 0 ? 0 : (n > mag_max_health ? mag_max_health : n);
        return true;
    case MAX_HEALTH: return MagPropertyInt(value, 1, 1000000, &n) && MagPlayerHealth(n);
    case STAMINA:
        if (!mag_max_stamina || !isfinite(value)) return false;
        mag_stamina = value < 0 ? 0 : (value > (f32)mag_max_stamina ? (f32)mag_max_stamina : value);
        return true;
    case MAX_STAMINA: return MagPropertyInt(value, 0, 1000000, &n) && MagPlayerStamina(n);
    case DAMAGE: return MagPropertyInt(value, 1, 1000000, &n) && MagAttackPower(n);
    case ATTACK_DELAY: return MagAttackDelay(value);
    case WEAPON: return MagPropertyInt(value, WEAPON_UNARMED, WEAPON_SPEAR, &n) && MagSetWeapon((MagWeapon)n);
    case ANIMATION:
        return MagPropertyInt(value, 0, MAG_CONTENT_LIMIT, &n) && MagContentFileAt(MAG_CONTENT_ANIMATION, n) &&
               PlayerAnimation(MagContentFileAt(MAG_CONTENT_ANIMATION, n));
    case SPRITE:
        return MagPropertyInt(value, 0, MAG_CONTENT_LIMIT, &n) && MagContentFileAt(MAG_CONTENT_IMAGE, n) &&
               PlayerSprite(MagContentFileAt(MAG_CONTENT_IMAGE, n));
    default: return false;
    }
}
static f32 MagGetPresent(int object, int property) {
    int id = MagObjectIndex(object);
    if (id < 0) return 0;
    bool enemy = MagEnemyValid(id);
    switch (property) {
    case X: return mag_props[id].x;
    case Y: return mag_props[id].y;
    case WIDTH: return mag_props[id].w;
    case HEIGHT: return mag_props[id].height;
    case SCALE: return mag_props[id].scale;
    case COLOR: return (f32)mag_props[id].color;
    case VISIBLE: return mag_objects[id].hidden ? 0.0f : 1.0f;
    case FACING: return (f32)mag_objects[id].direction;
    case SPEED: return enemy ? mag_enemies[id].speed : mag_objects[id].speed;
    case LIFETIME: return mag_objects[id].lifetime;
    case GROUP: return (f32)mag_objects[id].group;
    case MOVING: return mag_objects[id].moving ? 1.0f : 0.0f;
    case BEHAVIOR: return (f32)mag_agents[id].state;
    case HEALTH:
    case MAX_HEALTH: {
        int k = enemy ? -1 : MagBreakIndex(object); // kirilabilir nesne (Eksikler 4)
        if (k >= 0) return (f32)(property == HEALTH ? mag_breaks[k].life : mag_breaks[k].maximum);
        return enemy ? (f32)(property == HEALTH ? mag_enemies[id].life : mag_enemies[id].maximum) : 0;
    }
    case DAMAGE: return enemy ? (f32)mag_enemies[id].damage : 0;
    case BOSS: return enemy && mag_enemies[id].boss ? 1.0f : 0.0f;
    case PHASE: return (f32)MagEnemyPhase(object);
    case PHASE_AT: return enemy ? (f32)mag_agents[id].phase : 0;
    case DEPTH: return mag_props[id].d;
    case LAYER: return (f32)mag_props[id].layer;
    case ROTATION: return mag_props[id].rotation;
    case FLIP: return (f32)mag_props[id].flip;
    case PALETTE: return (f32)mag_props[id].palette;
    case LOW: return mag_objects[id].low ? 1.0f : 0.0f;
    case REFLECTION: return mag_objects[id].unreflected ? 0.0f : 1.0f;
    case PRESENT: return 1;
    case COMPANION: return (f32)MagPartyMode(object);
    case JUMP: return mag_agents[id].jump;
    case DAMAGE_TYPE: return enemy ? (f32)mag_enemies[id].type : 0;
    case FOOT_X: return mag_props[id].x + mag_props[id].w * 0.5f;
    case FOOT_Y: return mag_props[id].y + mag_props[id].d;
    case DAMAGE_TAKEN: return enemy ? 100 + mag_enemies[id].taken : 0;
    case ATTACK_RANGE: return enemy ? mag_enemies[id].range : 0;
    case ATTACK_WINDUP: return enemy ? mag_enemies[id].ready : 0;
    case ATTACK_DELAY: return enemy ? mag_enemies[id].rest : 0;
    case SURRENDER: return enemy && mag_enemies[id].surrender ? 1.0f : 0.0f;
    case SURRENDERED: return enemy && mag_enemies[id].surrendered ? 1.0f : 0.0f;
    case STUNNED: return enemy && mag_enemies[id].dazed > 0 ? 1.0f : 0.0f;
    case DRAW_SCALE:
        if (enemy && mag_enemies[id].pose.enabled)
            return MagPoseDrawScale(&mag_enemies[id].pose, mag_props[id].w, mag_props[id].height + mag_props[id].d,
                                    mag_props[id].scale);
        return MagImageAt(mag_props[id].image) ? (f32)mag_pixel_scale * mag_props[id].scale : mag_props[id].scale;
    default: return 0;
    }
}
static bool MagSetPresent(int object, int property, f32 value) {
    int id = MagObjectIndex(object);
    if (id < 0) return false;
    bool enemy = MagEnemyValid(id);
    int n;
    u32 c;
    switch (property) {
    case X: return isfinite(value) && Place(object, value, mag_props[id].y);
    case Y: return isfinite(value) && Place(object, mag_props[id].x, value);
    case HEIGHT:
        if (!isfinite(value) || value < 0 || value > 1000) return false;
        mag_props[id].height = value;
        return true;
    case SCALE: return MagPropScale(object, value);
    case COLOR:
        if (!MagPropertyColor(value, &c)) return false;
        mag_props[id].color = c;
        return true;
    case VISIBLE: return value != 0 ? MagShow(object) : MagHide(object);
    case FACING: return MagPropertyInt(value, FACE_DOWN, FACE_UP, &n) && MagFace(object, (MagDirection)n);
    case SPEED: return enemy ? MagEnemySpeed(object, value) : MagMoveSpeed(object, value);
    case LIFETIME: return MagLifetime(object, value);
    case GROUP: return MagPropertyInt(value, GROUP_WORLD, GROUP_4, &n) && MagCollisionGroup(object, (MagGroup)n);
    case LAYER:
        if (!MagPropertyInt(value, -1, 1, &n)) return false;
        mag_props[id].layer = n;
        return true;
    case ROTATION:
        if (!isfinite(value) || value < -3600 || value > 3600 || mag_doors[id].active) return false;
        mag_props[id].rotation = fmodf(value, 360.0f);
        return true;
    case FLIP:
        if (!MagPropertyInt(value, 0, 1, &n) || mag_doors[id].active) return false;
        mag_props[id].flip = n;
        return true;
    case PALETTE:
        if (!MagPropertyInt(value, 0, MAG_PALETTE_ROWS, &n)) return false;
        mag_props[id].palette = n;
        return true;
    case REFLECTION:
        if (!MagPropertyInt(value, 0, 1, &n)) return false;
        mag_objects[id].unreflected = !n;
        return true;
    case LOW:
        if (!MagPropertyInt(value, 0, 1, &n) || mag_doors[id].active || mag_objects[id].trigger || enemy) return false;
        mag_objects[id].low = n != 0;
        return true;
    case JUMP:
        if (!isfinite(value) || value < 0 || value > 2000 || mag_doors[id].active || mag_objects[id].trigger) return false;
        mag_agents[id].jump = value;
        return true;
    case DAMAGE_TYPE:
        if (!enemy || !MagPropertyInt(value, 0, mag_project.damage_count, &n)) return false;
        mag_enemies[id].type = n;
        return true;
    case DAMAGE_TAKEN:
        if (!enemy || !isfinite(value) || value < 0 || value > 10000) return false;
        mag_enemies[id].taken = value - 100;
        return true;
    case ATTACK_RANGE:
    case ATTACK_WINDUP:
    case ATTACK_DELAY: // 0: olagan deger
        if (!enemy || !isfinite(value) || value < 0 || value > (property == ATTACK_RANGE ? 5000.0f : 60.0f)) return false;
        *(property == ATTACK_RANGE    ? &mag_enemies[id].range
          : property == ATTACK_WINDUP ? &mag_enemies[id].ready
                                      : &mag_enemies[id].rest) = value;
        return true;
    case SURRENDER:
        if (!enemy || !MagPropertyInt(value, 0, 1, &n)) return false;
        mag_enemies[id].surrender = n != 0;
        return true;
    case HEALTH:
        if (!enemy && MagBreakAt(id) && MagPropertyInt(value, -1000000, 2000000, &n)) {
            MagBreakable* b = MagBreakAt(id);
            if (n <= 0) return MagBreakHit(id, b->life);
            b->life = n > b->maximum ? b->maximum : n;
            return true;
        }
        if (!enemy || mag_enemies[id].life <= 0 || !MagPropertyInt(value, -1000000, 2000000, &n)) return false;
        if (n <= 0) {
            MagDealHit(id, mag_enemies[id].life, 0, 0, 0);
            return true;
        }
        mag_enemies[id].life = n > mag_enemies[id].maximum ? mag_enemies[id].maximum : n;
        return true;
    case MAX_HEALTH: return MagPropertyInt(value, 1, 1000000, &n) && MagEnemyHealth(object, n);
    case DAMAGE: return MagPropertyInt(value, 1, 1000000, &n) && MagEnemyDamage(object, n);
    case BOSS:
        if (!enemy) return false;
        if (value != 0) return MagBoss(object);
        mag_enemies[id].boss = false;
        return true;
    case BOSS_STYLE: return MagPropertyInt(value, BOSS_BRUTE, BOSS_HUNTER, &n) && MagSetBossStyle(object, n);
    case PHASE_AT: return MagPropertyInt(value, 1, 99, &n) && MagBossPhaseAt(object, n);
    case ANIMATION:
        return enemy && MagPropertyInt(value, 0, MAG_CONTENT_LIMIT, &n) && MagContentFileAt(MAG_CONTENT_ANIMATION, n) &&
               EnemyAnimation(object, MagContentFileAt(MAG_CONTENT_ANIMATION, n));
    case SPRITE:
        return MagPropertyInt(value, 0, MAG_CONTENT_LIMIT, &n) && MagContentFileAt(MAG_CONTENT_IMAGE, n) &&
               PropSprite(object, MagContentFileAt(MAG_CONTENT_IMAGE, n));
    default: return false;
    }
}
// Odadan cekilmis nesnenin (PRESENT 0) ayarlari da okunur ve yazilir: islem boyunca odadaymis gibi davranir.
static f32 MagGetObject(int object, int property) {
    const int slot = MagObjectSlot(object);
    if (slot < 0) return 0;
    if (!mag_objects[slot].parked) return MagGetPresent(object, property);
    if (property == PRESENT) return 0;
    mag_objects[slot].active = true;
    const f32 value = MagGetPresent(object, property);
    mag_objects[slot].active = false;
    return value;
}
static bool MagSetObject(int object, int property, f32 value) {
    const int slot = MagObjectSlot(object);
    if (slot < 0) return false;
    if (property == PRESENT) {
        int n;
        if (!MagPropertyInt(value, 0, 1, &n)) return false;
        mag_objects[slot].returning = false;
        if (!n) return MagPark(slot);
        if (!MagUnpark(slot, false)) mag_objects[slot].returning = true; // oyuncu cekilince gelir
        return true;
    }
    if (property == COMPANION) {
        int n;
        return MagPropertyInt(value, 0, 2, &n) && MagPartySet(object, n);
    }
    if (!mag_objects[slot].parked) return MagSetPresent(object, property, value);
    mag_objects[slot].active = true;
    const bool ok = MagSetPresent(object, property, value);
    if (mag_objects[slot].handle == object && mag_objects[slot].parked) mag_objects[slot].active = false;
    return ok;
}
// GAME: 0..511 bayrak (flag), 512..1023 sayac (value). Adlar project.mag'den uretilir.
static bool MagGameId(int id) {
    return id >= 0 && id < 2 * MAG_STATE_LIMIT;
}
static f32 MagGetGame(int id) {
    if (!MagGameId(id)) return 0;
    return id < MAG_STATE_LIMIT ? (MagFlag(id) ? 1.0f : 0.0f) : (f32)MagValue(id - MAG_STATE_LIMIT);
}
static bool MagSetGame(int id, f32 value) {
    if (!MagGameId(id) || !isfinite(value)) return false;
    if (id < MAG_STATE_LIMIT) return MagSetFlag(id, value != 0);
    double r = round((double)value);
    if (r < -9.0e18 || r > 9.0e18) return false;
    return MagSetValue(id - MAG_STATE_LIMIT, (i64)r);
}
f32 Get(int object, int property) {
    if (property >= MAG_STAT_BASE && object != GAME && object != CAMERA)
        return MagStatGet(object, property - MAG_STAT_BASE); // STAT_AD (Eksikler 6)
    if (object == PLAYER) return MagGetPlayer(property);
    if (object == GAME) return MagGetGame(property);
    if (object == CAMERA) {
        if (property == X) return mag_camera_x;
        if (property == Y) return mag_camera_y;
        if (property == ZOOM) return MagCameraZoom();
        if (property == MOVING) return mag_camera_pan.active ? 1.0f : 0.0f;
        if (property == BACKGROUND) return (f32)mag_background;
        return 0;
    }
    return MagGetObject(object, property);
}
bool Set(int object, int property, f32 value) {
    if (!isfinite(value)) return false;
    if (property >= MAG_STAT_BASE && object != GAME && object != CAMERA)
        return MagStatSet(object, property - MAG_STAT_BASE, value);
    if (object == PLAYER) return MagSetPlayer(property, value);
    if (object == GAME) return MagSetGame(property, value);
    if (object == CAMERA) {
        u32 c;
        if (property == X) return MagCameraAt(value, mag_camera_y);
        if (property == Y) return MagCameraAt(mag_camera_x, value);
        if (property == BACKGROUND) {
            if (!MagPropertyColor(value, &c)) return false;
            mag_background = c;
            return true;
        }
        if (property == ZOOM) {
            if (value < 0.25f || value > 4) return false;
            mag_camera_scale = value;
            return true;
        } // kamera olcegi (25.4d): 1 normal, 2 iki kat yakin
        return false;
    }
    return MagSetObject(object, property, value);
}
bool Add(int object, int property, f32 amount) {
    if (!isfinite(amount)) return false;
    if (object == GAME && property >= MAG_STATE_LIMIT && MagGameId(property)) {
        // Sayaclar i64: float uzerinden gecmeden tam toplanir.
        double r = round((double)amount);
        return r >= -9.0e18 && r <= 9.0e18 && MagAddValue(property - MAG_STATE_LIMIT, (i64)r);
    }
    return Set(object, property, Get(object, property) + amount);
}
bool Damage(int object, int amount) {
    if (amount < 1 || amount > 1000000) return false;
    if (object == PLAYER) return MagHurt(amount);
    int id = MagObjectIndex(object);
    if (id >= 0 && MagBreakHit(id, amount)) return true; // kirilabilir nesne
    if (id < 0 || !MagEnemyValid(id) || mag_enemies[id].life <= 0) return false;
    MagDealHit(id, amount, 0, 0, 0);
    return true;
}
bool Follow(int object, int target, f32 distance) {
    if (target != PLAYER) return false;
    if (object == CAMERA) {
        MagCameraFollow();
        return true;
    }
    return MagFollowPlayer(object, distance);
}
