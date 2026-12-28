// 2.5D yakin dovus. Dusman kimligi bu odadaki Prop kimligidir.
// MAG_ENEMY_LIMIT: capacity.h (project.mag 'capacity enemies N', 22.2b)
typedef struct {
    bool defined, boss, defeated;
    int life, maximum, damage;
    f32 speed, windup, cooldown, flash, stun;
    MagAnimPose pose;
    f32 attack_elapsed, attack_duration;
    // Eksikler 6 (stats.c): stat notr degerden fark; taken alinan hasar yuzdesi - 100; dazed Stun'dan kalan (saniye);
    // range/ready/rest: ATTACK_RANGE, ATTACK_WINDUP, ATTACK_DELAY (0 olagan). Yeni alan yalniz sona.
    f32 stat[MAG_STAT_LIMIT], taken, steal, stun_again, dazed, push_x, push_y, push_left, range, ready, rest;
    int hits, type;
    bool surrender, surrendered;
    // Eksikler 16 (boss.c): template_id sablon sirasi + 1; move calisan saldiri + 1; last_move son baslayan + 1; move_stage 0
    // hazirlik 1 vurus 2 toparlanma; aim sabitlenen hedef; phase_seen gorulen evre; phase_left evreye gecisten kalan (saniye).
    int template_id, move, last_move, move_stage, phase_seen;
    bool move_hit;
    f32 move_time, move_dx, move_dy, aim_x, aim_y, phase_left, move_cool[MAG_MOVE_LIMIT];
} MagEnemy;
static MagEnemy mag_enemies_fixed[MAG_PROP_DEFAULT];
static MagEnemy* mag_enemies = mag_enemies_fixed; // nesne yuvasina paralel (22.2b)
static int mag_enemy_count, mag_health, mag_max_health, mag_attack_power;
static bool mag_combat_enabled, mag_attack_request, mag_dodge_request;
static f32 mag_attack_delay, mag_attack_cooldown, mag_attack_flash, mag_invulnerable;
static f32 mag_dodge_time, mag_dodge_cooldown, mag_dodge_x, mag_dodge_y;
static int mag_attack_direction;
typedef struct {
    int damage;
    f32 reach, half_angle, windup, delay, cost, stagger;
} MagWeaponSpec;
static const MagWeaponSpec mag_weapon_specs[] = {{25, 75, 45, 0, 0.4f, 15, 0},
                                                 {18, 48, 35, 0.06f, 0.28f, 12, 0},
                                                 {30, 90, 55, 0.14f, 0.55f, 22, 0.08f},
                                                 {55, 135, 70, 0.30f, 0.90f, 38, 0.25f},
                                                 {28, 150, 18, 0.18f, 0.65f, 24, 0.08f}};
static MagWeapon mag_weapon;
static MagWeaponSpec mag_swing;
static MagKey mag_attack_button, mag_dodge_button;
static bool mag_aim_mouse, mag_aim_valid, mag_swing_pending;
static f32 mag_aim_x, mag_aim_y, mag_swing_x, mag_swing_y, mag_swing_wait;
static f32 mag_stamina, mag_stamina_delay;
static int mag_max_stamina;
static bool mag_swing_hits_fixed[MAG_PROP_DEFAULT];
static bool* mag_swing_hits = mag_swing_hits_fixed;
static bool mag_swing_running;
static f32 mag_swing_delay;
static int mag_swing_hit_count;
// Karakterin kendi dovusu: oyuncu animasyonunda combo/dash kaydi varsa silah ve eski kacinma yerine bunlar.
// Yalniz genel parcalar: dizi (sol tik) ve atilma (Bosluk). Oyuna ozgu kurallar (hak, guclenme, mizrak) oyunun betiginde:
// Set(PLAYER, COMBO_REACH | COMBO_SPEED | COMBO_ANGLE) yuzde, Set(PLAYER, DASH_READY, 0|1), Get(PLAYER, DASHING), HitLine.
// Durum + disk. step: calisan dizi vurusu + 1 (0 bos); next: pencere icinde basilirsa baslayacak vurus; clip: calisan klip;
// reach_bonus/speed_bonus/angle_bonus: COMBO_REACH/SPEED/ANGLE - 100; dash_locked: DASH_READY 0. Yeni alan yalniz sona.
typedef struct {
    int step, next, clip, reach_bonus, speed_bonus;
    bool queued, dash_locked;
    f32 window, dir_x, dir_y, blink, dash_cool;
    int angle_bonus;
} MagMelee;
static MagMelee mag_melee;
static f32 mag_hurt_guard = 0.5f; // ayar hurt_guard (ms): hasardan sonra dokunulmazlik; durum degil
static bool mag_hurt_blink; // ayar hurt_guard verildiyse dokunulmazlikta yanip soner; durum degil
static bool MagPlayerBlink(void) {
    return mag_hurt_blink && mag_melee.blink > 0 && ((int)(mag_melee.blink * 16) & 1);
}
static bool MagMeleeBusy(void) {
    return mag_melee.step != 0;
}
static bool MagCombatSwinging(void) {
    return mag_swing_pending || mag_attack_flash > 0;
}
static void MagResetCombatRoom(void) {
    MagResetBehavior();
    StopAction();
    MagClearFeedback();
    mag_swing_running = false;
    mag_swing_hit_count = 0;
    memset(mag_swing_hits, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_swing_hits));
    mag_player_pose.state = MAG_ANIM_IDLE;
    mag_player_pose.frame = 0;
    mag_player_pose.time = 0;
    mag_player_pose.direction = 0;
    mag_animation_hurt = 0;
    memset(mag_enemies, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_enemies));
    mag_enemy_count = 0;
    mag_dodge_time = mag_dodge_cooldown = mag_attack_cooldown = mag_attack_flash = mag_invulnerable = 0;
    mag_dodge_x = mag_dodge_y = 0;
    mag_attack_request = mag_dodge_request = false;
    mag_swing_pending = false;
    mag_swing_wait = 0;
    MAG_CLEAR(mag_melee);
    mag_melee.clip = -1;
    MAG_CLEAR(mag_ground); // cukur, kacis ve kirilabilir kayitlari odanindir (Eksikler 4)
    mag_pit_count = mag_flee_count = mag_break_count = 0;
    MagResetSpots(); // efektler odada kalir (Eksikler 5)
    MagResetStatsRoom(); // Eksikler 6
    mag_aim_valid = false;
}
static void MagResetCombat(void) {
    MagResetCombatRoom();
    mag_combat_enabled = false;
    mag_health = mag_max_health = 0;
    mag_attack_power = 25;
    mag_attack_delay = 0.4f;
    mag_weapon = WEAPON_UNARMED;
    mag_attack_button = KEY_MOUSE_LEFT;
    mag_dodge_button = KEY_SPACE;
    mag_aim_mouse = true;
    mag_max_stamina = 0;
    mag_stamina = mag_stamina_delay = 0;
}
static void MagRemoveEnemy(int id) {
    MAG_CLEAR(mag_agents[id]);
    if (mag_enemies[id].defined) --mag_enemy_count;
    MAG_CLEAR(mag_enemies[id]);
    mag_swing_hits[id] = false;
}
static bool MagEnemyValid(int id) {
    return id >= 0 && id < mag_prop_count && mag_objects[id].active && mag_enemies[id].defined;
}
static bool MagCombatCanWalk(void) {
    return !ActionActive() && !mag_kit.hidden && mag_ground.fall <= 0 && mag_ground.lock <= 0 && // dusen yurumez
           !MagHeroStunned() &&
           (!mag_combat_enabled ||
            (mag_health > 0 && mag_dodge_time <= 0 && !mag_dodge_request && !mag_swing_pending && !MagMeleeBusy()));
}
void AimMouse(bool enabled) {
    mag_aim_mouse = enabled;
}
bool MagSetWeapon(MagWeapon weapon) {
    if (weapon < WEAPON_UNARMED || weapon > WEAPON_SPEAR || mag_attack_cooldown > 0 || mag_attack_flash > 0 ||
        mag_dodge_time > 0 || mag_swing_pending)
        return false;
    mag_weapon = weapon;
    mag_attack_power = mag_weapon_specs[weapon].damage;
    mag_attack_delay = mag_weapon_specs[weapon].delay;
    return true;
}
MagWeapon MagEquippedWeapon(void) {
    return mag_weapon;
}
bool MagPlayerStamina(int maximum) {
    if (maximum < 0 || maximum > 1000000) return false;
    mag_max_stamina = maximum;
    mag_stamina = (f32)maximum;
    mag_stamina_delay = 0;
    return true;
}
int MagStamina(void) {
    return (int)mag_stamina;
}
static bool MagSpendStamina(f32 amount) {
    if (!mag_max_stamina) return true;
    if (mag_stamina < amount) return false;
    mag_stamina -= amount;
    mag_stamina_delay = 0.7f;
    return true;
}
bool MagPlayerHealth(int maximum) {
    if (maximum < 1 || maximum > 1000000) return false;
    mag_combat_enabled = true;
    mag_health = mag_max_health = maximum;
    mag_invulnerable = 0;
    return true;
}
int MagHealth(void) {
    return mag_health;
}
bool MagHurt(int damage) {
    if (!mag_combat_enabled || damage < 1 || damage > 1000000 || mag_health <= 0 || mag_invulnerable > 0 || mag_dodge_time > 0 ||
        mag_kit.hidden || mag_ground.fall > 0)
        return false; // saklanan (21.6b) ve dusen vurulmaz
    mag_health = damage >= mag_health ? 0 : mag_health - damage;
    if (!mag_health) MagTaleDeath(); // olum sayaci (tale.c)
    mag_invulnerable = mag_hurt_guard;
    mag_melee.blink = mag_hurt_guard; // yanip soner
    if (mag_melee.step) { // vurus kesilir
        mag_melee.step = 0;
        mag_melee.queued = false;
        mag_melee.clip = -1;
    }
    mag_animation_hurt = 0.2f;
    mag_player_pose.context = damage * 4 >= mag_max_health ? 1 : 0;
    MagRestartPose(&mag_player_pose); // agir darbe: hasar cesidi
    MagHitFeedback();
    mag_swing_pending = false;
    mag_swing_wait = 0;
    mag_attack_flash = 0;
    mag_swing_running = false;
    return true;
}
bool MagHeal(int amount) {
    if (!mag_combat_enabled || amount < 1 || amount > 1000000 || mag_health <= 0 || mag_health == mag_max_health) return false;
    mag_health += amount > mag_max_health - mag_health ? mag_max_health - mag_health : amount;
    return true;
}
bool MagAttackPower(int damage) {
    if (damage < 1 || damage > 1000000) return false;
    mag_attack_power = damage;
    return true;
}
bool MagAttackDelay(f32 seconds) {
    if (!isfinite(seconds) || seconds < 0.1f || seconds > 10) return false;
    mag_attack_delay = seconds;
    return true;
}
void Fight(void) {
    int attack = BoundKey(INPUT_ATTACK), dodge = BoundKey(INPUT_DODGE);
    if (attack >= 0) mag_attack_button = (MagKey)attack;
    if (dodge >= 0) mag_dodge_button = (MagKey)dodge;
    if (!mag_combat_enabled || mag_health <= 0) return;
    f32 mx = 0, my = 0;
    bool pointer = MagCombatMouse(&mx, &my);
    mag_aim_valid = mag_aim_mouse && pointer;
    if (mag_aim_valid) {
        mag_aim_x = mx / MagCameraZoom() + MagRenderCameraX();
        mag_aim_y = my / MagCameraZoom() + MagRenderCameraY();
    }
    mag_attack_request =
        mag_attack_request || (MagKeyPressed(mag_attack_button) && (mag_attack_button != KEY_MOUSE_LEFT || pointer));
    mag_dodge_request = mag_dodge_request || (MagKeyPressed(mag_dodge_button) && (mag_dodge_button != KEY_MOUSE_LEFT || pointer));
}
int Enemy(f32 x, f32 y) {
    if (mag_enemy_count == MAG_ENEMY_LIMIT) {
        MagCapacityFull("enemies", MAG_ENEMY_LIMIT);
        return -1;
    }
    if (!isfinite(x) || !isfinite(y) ||
        (!mag_enemy_unchecked &&
         (x < mag_wall || y < mag_wall_top || x + 30 > mag_world_w - mag_wall || y + 40 > mag_world_h - mag_wall_bottom)))
        return -1;
    for (int i = 0; i < mag_prop_count && !mag_enemy_unchecked; ++i)
        if (MagBlocksGroup(i, GROUP_ACTOR) &&
            Overlap(x, y + 32, 30, 8, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d))
            return -1;
    if (!mag_enemy_unchecked && mag_player.active &&
        Overlap(x, y + 32, 30, 8, mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                mag_player.height * 0.2f))
        return -1;
    int handle = Prop(x, y + 32, 30, 8), id = MagObjectIndex(handle);
    if (id < 0) return -1;
    mag_objects[id].group = GROUP_ACTOR;
    mag_objects[id].actor = true;
    mag_props[id].height = 32;
    mag_props[id].color = 0xA16C61; // MAG_ENEMY_COLOR
    MagEnemy* e = &mag_enemies[id];
    MAG_CLEAR(*e);
    e->defined = true;
    e->life = e->maximum = 60;
    e->damage = 10;
    e->speed = 80;
    ++mag_enemy_count;
    if (!mag_combat_enabled) MagPlayerHealth(100);
    return handle;
}
bool MagEnemyHealth(int id, int maximum) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id) || mag_enemies[id].life <= 0 || maximum < 1 || maximum > 1000000) return false;
    mag_enemies[id].life = mag_enemies[id].maximum = maximum;
    return true;
}
bool EnemyAnimation(int id, const char* file) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id)) return MagAnimFail(0, "invalid enemy id");
    int set = MagLoadAnim(file);
    if (set < 0) return false;
    MAG_CLEAR(mag_enemies[id].pose);
    mag_enemies[id].pose.enabled = true;
    mag_enemies[id].pose.set = set;
    mag_enemies[id].pose.state = -1;
    mag_enemies[id].pose.observed_state = -1;
    mag_enemies[id].pose.queued = -1;
    mag_enemies[id].pose.last_x = mag_props[id].x;
    mag_enemies[id].pose.last_y = mag_props[id].y;
    return true;
}
bool MagEnemySpeed(int id, f32 speed) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id) || !isfinite(speed) || speed < 0 || speed > 1000) return false;
    mag_enemies[id].speed = speed;
    return true;
}
bool MagEnemyDamage(int id, int damage) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id) || damage < 1 || damage > 1000000) return false;
    mag_enemies[id].damage = damage;
    return true;
}
bool MagBoss(int id) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id)) return false;
    mag_enemies[id].boss = true;
    return true;
}
int MagEnemyLife(int id) {
    id = MagObjectIndex(id);
    return MagEnemyValid(id) ? mag_enemies[id].life : 0;
}
int MagEnemyPhase(int id) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id) || mag_enemies[id].life <= 0) return 0;
    const MagMoveSet* moves = MagMoveSetOf(mag_enemies[id].template_id);
    if (moves && moves->cut_count) { // sablonun evreleri (phases 66 33); evre geri donmez
        int phase = 1;
        while (phase <= moves->cut_count &&
               (i64)mag_enemies[id].life * 100 <= (i64)mag_enemies[id].maximum * moves->cut[phase - 1])
            ++phase;
        return phase > mag_enemies[id].phase_seen ? phase : mag_enemies[id].phase_seen;
    }
    return mag_enemies[id].boss && (i64)mag_enemies[id].life * 100 <= (i64)mag_enemies[id].maximum * MagBossThreshold(id) ? 2 : 1;
}
bool EnemyDefeated(int id) {
    id = MagObjectIndex(id);
    if (!MagEnemyValid(id) || !mag_enemies[id].defeated) return false;
    mag_enemies[id].defeated = false;
    return true;
}
// Segment/AABB: vurus aradaki katı nesneden gecemez.
static bool MagSegmentBox(f32 ax, f32 ay, f32 bx, f32 by, const MagProp* p) {
    if (p->w <= 0 || p->d <= 0) return false;
    f32 low = 0, high = 1;
    f32 start[2] = {ax, ay}, delta[2] = {bx - ax, by - ay}, mins[2] = {p->x, p->y}, maxs[2] = {p->x + p->w, p->y + p->d};
    for (int k = 0; k < 2; ++k) {
        if (fabsf(delta[k]) < 0.00001f) {
            if (start[k] < mins[k] || start[k] > maxs[k]) return false;
        } else {
            f32 a = (mins[k] - start[k]) / delta[k], b = (maxs[k] - start[k]) / delta[k];
            if (a > b) {
                f32 swap = a;
                a = b;
                b = swap;
            }
            low = fmaxf(low, a);
            high = fminf(high, b);
            if (low > high) return false;
        }
    }
    return true;
}
static bool MagCombatClear(f32 ax, f32 ay, f32 bx, f32 by, int ignore) {
    for (int i = 0; i < mag_prop_count; ++i)
        if (i != ignore && !mag_objects[i].low && MagBlocksGroup(i, GROUP_ACTOR) && MagSegmentBox(ax, ay, bx, by, &mag_props[i]))
            return false; // alcak engel gorusu ve vurusu kesmez (Eksikler 4)
    // Karo duvari ve bolme duvari da keser (eskiden dusman duvarin arkasini goruyordu).
    return !MagTilesSight(ax, ay - 2, bx, by - 2) && !MagPartitionPath(ax, ay - 2, bx, by - 2, 0, 0, MAG_TILE_SOLID);
}
// Vurusun yolu: dusman olmayan engel, karo duvari ya da bolme duvari kesmiyorsa (cizgi ve daire vuruslari dusmani deler).
static bool MagLineClear(f32 x0, f32 y0, f32 x1, f32 y1, int ignore) {
    if (MagTilesSight(x0, y0 - 2, x1, y1 - 2) || MagPartitionPath(x0, y0 - 2, x1, y1 - 2, 0, 0, MAG_TILE_SOLID)) return false;
    for (int k = 0; k < mag_prop_count; ++k)
        if (k != ignore && !mag_enemies[k].defined && !mag_objects[k].low && MagBlocksGroup(k, GROUP_ACTOR) &&
            MagSegmentBox(x0, y0, x1, y1, &mag_props[k]))
            return false;
    return true;
}
static void MagFacing(int direction, f32* x, f32* y) {
    *x = direction == 1 ? -1.0f : direction == 2 ? 1.0f : 0;
    *y = direction == 3 ? -1.0f : direction == 0 ? 1.0f : 0;
}
// Kenara cok yakin konumu tam kenara oturtur (yarim piksel): kosede yuvarlama artigi yuzunden takilmasin.
static f32 MagEdgeSnap(f32 v) {
    f32 r = floorf(v * 2 + 0.5f) * 0.5f;
    return fabsf(v - r) < 0.02f ? r : v;
}
// Dusman ayak kutusunu X/Y sirasi ile tara. Oyuncu da engeldir.
static void MagMoveEnemy(int id, f32 dx, f32 dy) {
    MagProp* p = &mag_props[id];
    f32 old_x = p->x, old_y = p->y;
    f32 nx = Clamp(p->x + dx, mag_wall, mag_world_w - mag_wall - p->w);
    for (int i = 0; i <= mag_prop_count; ++i) {
        MagProp player = {0};
        const MagProp* q;
        if (i == id) continue;
        if (i == mag_prop_count) {
            if (!mag_player.active || !MagBlocksPlayer(id)) continue;
            player.x = mag_player.x;
            player.y = mag_player.y + mag_player.height * 0.8f;
            player.w = mag_player.width;
            player.d = mag_player.height * 0.2f;
            q = &player;
        } else {
            if (!MagBlocksGroup(i, mag_objects[id].group) || mag_objects[id].trigger) continue;
            q = &mag_props[i];
        }
        if (q->w <= 0 || q->d <= 0 || p->y + p->d <= q->y || p->y >= q->y + q->d) continue;
        if (dx > 0 && p->x + p->w <= q->x && nx + p->w > q->x) nx = q->x - p->w;
        if (dx < 0 && p->x >= q->x + q->w && nx < q->x + q->w) nx = q->x + q->w;
    }
    bool walls = mag_objects[id].actor || mag_agents[id].mode; // MoveTo ile kayan dekor duvarda durmaz
    if (walls) {
        f32 want = nx;
        nx = MagTilesSweepX(p->x, nx, p->w, p->y, p->y + p->d, MAG_BLOCK_ACTOR);
        nx = MagPartitionSweepX(p->x, nx, p->w, p->y, p->y + p->d, MAG_BLOCK_ACTOR);
        nx = MagPitSweep(p->x, nx, p->w, p->y, p->d, true);
        if (nx != want) p->y = MagEdgeSnap(p->y);
    }
    p->x = nx;
    f32 ny = Clamp(p->y + dy, mag_wall_top + (mag_enemies[id].defined ? p->height : 0), mag_world_h - mag_wall_bottom - p->d);
    for (int i = 0; i <= mag_prop_count; ++i) {
        MagProp player = {0};
        const MagProp* q;
        if (i == id) continue;
        if (i == mag_prop_count) {
            if (!mag_player.active || !MagBlocksPlayer(id)) continue;
            player.x = mag_player.x;
            player.y = mag_player.y + mag_player.height * 0.8f;
            player.w = mag_player.width;
            player.d = mag_player.height * 0.2f;
            q = &player;
        } else {
            if (!MagBlocksGroup(i, mag_objects[id].group) || mag_objects[id].trigger) continue;
            q = &mag_props[i];
        }
        if (q->w <= 0 || q->d <= 0 || p->x + p->w <= q->x || p->x >= q->x + q->w) continue;
        if (dy > 0 && p->y + p->d <= q->y && ny + p->d > q->y) ny = q->y - p->d;
        if (dy < 0 && p->y >= q->y + q->d && ny < q->y + q->d) ny = q->y + q->d;
    }
    if (walls) {
        f32 want = ny;
        ny = MagTilesSweepY(p->y, ny, p->d, p->d, p->x, p->x + p->w, MAG_BLOCK_ACTOR);
        ny = MagPartitionSweepY(p->y, ny, p->d, p->d, p->x, p->x + p->w, MAG_BLOCK_ACTOR);
        ny = MagPitSweep(p->y, ny, p->d, p->x, p->w, false);
        if (ny != want) p->x = MagEdgeSnap(p->x);
    }
    p->y = ny;
    dx = p->x - old_x;
    dy = p->y - old_y;
    if (dx || dy) mag_objects[id].direction = (MagDirection)(fabsf(dy) >= fabsf(dx) ? (dy > 0 ? 0 : 3) : (dx > 0 ? 2 : 1));
}
static void MagSurrenderNow(int i); // stats.c
static int MagStrikeSlot(int attacker, int i, int amount, int type, f32 fx, f32 fy, f32 stagger);
static int MagStrikePlayer(int attacker, int amount, int type);
static void MagDealHit(int i, int damage, f32 fx, f32 fy, f32 stagger) {
    MagHitMark(&mag_player_pose, mag_objects[i].handle, fx, fy); // vurus izi: animasyonun 'hit' kaydi
    if (MagBreakHit(i, damage)) return; // kirilabilir nesne (Eksikler 4)
    MagProp* p = &mag_props[i];
    MagEnemy* e = &mag_enemies[i];
    e->life = damage >= e->life ? 0 : e->life - damage;
    e->flash = 0.15f;
    {
        static const f32 face[4][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};
        int d = (int)mag_objects[i].direction & 3; // darbe: agir ve arkadan (cesit secimi)
        e->pose.context = (damage * 4 >= e->maximum ? 1 : 0) | (face[d][0] * fx + face[d][1] * fy > 0.3f ? 2 : 0);
    }
    MagHitFeedback();
    MagRestartPose(&e->pose);
    if (stagger > 0) {
        e->stun = stagger;
        e->windup = 0;
        e->attack_duration = 0;
    }
    if (e->life == 0 && e->surrender && !e->surrendered)
        MagSurrenderNow(i); // olmez, teslim olur (Eksikler 6)
    else if (e->life == 0) {
        e->defeated = true;
        p->w = p->d = 0;
    } else if (mag_hit_feel != HIT_NONE) {
        f32 push = MagHitPush(e->boss);
        MagMoveEnemy(i, fx * push, fy * push);
        e->stun = fmaxf(e->stun, 0.10f);
        e->windup = 0;
        e->attack_duration = 0;
    }
}
// --- Karakterin dovusu -------------------------------------------------------------------------------
static int MagAnimDirection8(f32 x, f32 y, int previous);
static const MagAnimSet* MagMeleeSet(void) {
    if (!mag_player_pose.enabled) return NULL;
    const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
    return set->combo_count || set->dash.defined ? set : NULL;
}
static bool MagMeleeClipRunning(void) {
    return mag_melee.clip >= 0 && mag_player_pose.manual && mag_player_pose.forced == mag_melee.clip;
}
static void MagMeleeStop(void) {
    if (MagMeleeClipRunning()) {
        mag_player_pose.manual = false;
        mag_player_pose.queued = -1;
    }
    mag_melee.step = 0;
    mag_melee.queued = false;
    mag_melee.clip = -1;
}
// Nisan: fare (gecerliyse) ya da yuzun yonu; oyuncu o yone doner (8 yonlu animasyonda capraz da).
static void MagMeleeAim(f32 px, f32 py, f32* x, f32* y) {
    static const f32 face[8][2] = {
        {0, 1}, {-1, 0}, {1, 0}, {0, -1}, {-0.7071f, 0.7071f}, {0.7071f, 0.7071f}, {-0.7071f, -0.7071f}, {0.7071f, -0.7071f}};
    int d = mag_player_pose.direction >= 0 && mag_player_pose.direction < 8 ? mag_player_pose.direction : mag_direction;
    *x = face[d][0], *y = face[d][1];
    if (mag_aim_valid) {
        f32 dx = mag_aim_x - px, dy = mag_aim_y - py, length = sqrtf(dx * dx + dy * dy);
        if (length > 0.001f) *x = dx / length, *y = dy / length;
    }
}
static void MagMeleeStart(const MagAnimSet* set, int clip, f32 x, f32 y) {
    mag_melee.clip = clip;
    mag_melee.queued = false;
    mag_melee.dir_x = x, mag_melee.dir_y = y;
    memset(mag_swing_hits, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_swing_hits));
    mag_swing_hit_count = 0;
    int d8 = MagAnimDirection8(x, y, mag_player_pose.direction);
    mag_direction = fabsf(y) >= fabsf(x) ? (y > 0 ? 0 : 3) : (x > 0 ? 2 : 1);
    mag_player_pose.direction = set->directions == 8 ? d8 : mag_direction;
    if (clip >= 0) (void)MagPlayPose(&mag_player_pose, clip);
}
static int MagMeleeDamage(int percent) {
    int damage = (int)((int64_t)MagAttackPowerOf(PLAYER) * percent / 100);
    return damage < 1 ? 1 : damage;
}
// Dizi vurusu: yay (angle tam aci), menzil ayak noktasindan ve cizilen yone gore (MagComboReach); her dusmana vurus basina bir kez.
static void MagMeleeArc(const MagAnimSet* set, const MagAnimCombo* c, f32 px, f32 py) {
    f32 reach = MagComboReach(set, c, mag_player_pose.direction, MagBodyScale()) * MagReachFactor(PLAYER);
    f32 angle = fminf(360.0f, (f32)c->angle * Stat(PLAYER, COMBO_ANGLE) / 100.0f); // yay: dizi genisligi x COMBO_ANGLE
    f32 limit = angle >= 359.9f ? -2.0f : cosf(angle * 0.5f * 0.0174532925f), fx = mag_melee.dir_x, fy = mag_melee.dir_y;
    bool hits[MAG_PROP_MAX] = {0}, any = false;
    for (int i = 0; i < mag_prop_count; ++i) {
        f32 tx, ty, half;
        if (mag_swing_hits[i] || !MagHitTarget(i, px, py, &tx, &ty, &half)) continue;
        f32 dx = tx - px, dy = ty - py, distance = sqrtf(dx * dx + dy * dy);
        if (distance > reach + half || (distance > half && (dx * fx + dy * fy) / distance < limit) ||
            !MagCombatClear(px, py, tx, ty, i))
            continue;
        hits[i] = true;
        any = true;
    }
    if (any) MagStruckBegin(), ++mag_hero.hits; // ON_HIT ve 'hits' (Eksikler 6)
    for (int i = 0; i < mag_prop_count; ++i)
        if (hits[i]) {
            mag_swing_hits[i] = true;
            ++mag_swing_hit_count;
            (void)MagStrikeSlot(PLAYER, i, MagMeleeDamage(c->damage), 0, fx, fy, 0.1f);
        }
}
// HitLine: (x0,y0)'dan (x1,y1)'e genislikli cizgi; yoldaki her dusmana bir kez (delip gecer), engel (dusman olmayan
// carpisan nesne) keser. Mizrak, isin gibi oyuna ozgu saldirilar betikte bununla yazilir. Donus: vurulan dusman sayisi.
int HitLine(f32 x0, f32 y0, f32 x1, f32 y1, f32 width, int damage) {
    MagStruckBegin();
    if (!isfinite(x0) || !isfinite(y0) || !isfinite(x1) || !isfinite(y1) || !isfinite(width) || width <= 0 || damage < 0)
        return 0; // damage 0: yalniz bulur, hedefler 'hits' koleksiyonunda (Eksikler 6)
    f32 lx = x1 - x0, ly = y1 - y0, length = sqrtf(lx * lx + ly * ly);
    if (length < 0.001f) return 0;
    f32 fx = lx / length, fy = ly / length, half = width * 0.5f;
    bool hits[MAG_PROP_MAX] = {0};
    int count = 0;
    for (int i = 0; i < mag_prop_count; ++i) {
        MagProp* p = &mag_props[i];
        f32 ex, ey, wide;
        // Hedef noktasi cizginin en yakin yerinden aranir (genis sandik: cizginin degdigi yer).
        f32 at = Clamp((p->x + p->w * 0.5f - x0) * fx + (p->y + p->d * 0.5f - y0) * fy, 0, length);
        if (!MagHitTarget(i, x0 + fx * at, y0 + fy * at, &ex, &ey, &wide)) continue;
        f32 dx = ex - x0, dy = ey - y0, along = dx * fx + dy * fy, side = fabsf(dx * fy - dy * fx);
        if (along < -wide || along > length + wide || side > half + wide) continue;
        if (MagLineClear(x0, y0, ex, ey, i)) hits[i] = true, ++count;
    }
    for (int i = 0; i < mag_prop_count; ++i)
        if (hits[i]) {
            MagStruckAdd(mag_objects[i].handle);
            if (damage) (void)MagStrikeSlot(PLAYER, i, damage, 0, fx, fy, 0.15f);
        }
    return count;
}
// Dizi (sol tik): pencere icinde sonraki vurus; vurus surerken basilirsa sirada bekler; atilma keser.
static void MagTickMelee(const MagAnimSet* set, f32 dt, f32 px, f32 py, bool dodging) {
    mag_melee.window = fmaxf(0, mag_melee.window - dt);
    bool attack = mag_attack_request;
    mag_attack_request = false;
    if (dodging) {
        if (mag_melee.step) MagMeleeStop();
        mag_melee.window = 0;
        return;
    }
    if (mag_melee.step) {
        bool running = MagMeleeClipRunning();
        int frame = running && mag_player_pose.state == mag_melee.clip ? mag_player_pose.frame : -1, k = mag_melee.step - 1;
        const MagAnimCombo* c = &set->combo[k < set->combo_count ? k : 0];
        int first, last;
        MagComboFrames(set, c, mag_player_pose.direction, &first, &last);
        if (attack && mag_melee.step < set->combo_count) mag_melee.queued = true;
        if (frame >= first && frame <= last) MagMeleeArc(set, c, px, py);
        if (!running) {
            int done = mag_melee.step;
            bool queued = mag_melee.queued;
            MagMeleeStop();
            if (queued && done < set->combo_count) {
                f32 x, y;
                MagMeleeAim(px, py, &x, &y);
                MagMeleeStart(set, set->combo[done].clip, x, y);
                mag_melee.step = done + 1;
            } else {
                mag_melee.window = (f32)c->window / 1000.0f;
                mag_melee.next = done < set->combo_count ? done : 0;
            }
        }
        return;
    }
    if (attack && set->combo_count) {
        int k = mag_melee.window > 0 ? mag_melee.next : 0;
        f32 x, y;
        MagMeleeAim(px, py, &x, &y);
        MagMeleeStart(set, set->combo[k].clip, x, y);
        mag_melee.step = k + 1;
        mag_melee.window = 0;
    }
}
// Dusmanin vurus menzili (ayaktan ayaga): ATTACK_RANGE ya da govde boyu; davranis kovalarken de buna kadar yaklasir.
static f32 MagEnemyReach(int i) {
    const MagEnemy* e = &mag_enemies[i];
    return (e->range > 0 ? e->range : 38 * mag_props[i].scale) * MagReachFactor(mag_objects[i].handle) + mag_player.width * 0.5f;
}
static void MagTickCombat(f32 dt) {
    if (!mag_combat_enabled || !mag_player.active || mag_modal_frame || Talking() || MiniActive() || MagTransitioning() ||
        dt <= 0)
        return;
    mag_invulnerable = fmaxf(0, mag_invulnerable - dt);
    mag_attack_cooldown = fmaxf(0, mag_attack_cooldown - dt);
    mag_attack_flash = fmaxf(0, mag_attack_flash - dt);
    if (mag_attack_cooldown <= 0 && !mag_swing_pending && mag_attack_flash <= 0) mag_swing_running = false;
    mag_dodge_cooldown = fmaxf(0, mag_dodge_cooldown - dt);
    if (mag_stamina_delay > 0)
        mag_stamina_delay = fmaxf(0, mag_stamina_delay - dt);
    else if (mag_max_stamina)
        mag_stamina = fminf((f32)mag_max_stamina, mag_stamina + 22 * dt);
    if (mag_inventory_visible || UIHasFocus() || ActionActive()) mag_attack_request = mag_dodge_request = false;
    if (!MagCombatMouseAvailable()) {
        if (mag_attack_button == KEY_MOUSE_LEFT) mag_attack_request = false;
        if (mag_dodge_button == KEY_MOUSE_LEFT) mag_dodge_request = false;
    }
    if (mag_ground.fall > 0 || mag_ground.lock > 0 || MagHeroStunned())
        mag_attack_request = mag_dodge_request = false; // dusen ve sersem vuramaz
    if (mag_health <= 0) return;
    const MagAnimSet* melee = MagMeleeSet();
    const MagAnimDash* dash = melee && melee->dash.defined ? &melee->dash : NULL;
    mag_melee.blink = fmaxf(0, mag_melee.blink - dt);
    mag_melee.dash_cool = fmaxf(0, mag_melee.dash_cool - dt);
    bool dodge_ready = mag_dodge_request && (dash ? !mag_melee.dash_locked && mag_melee.dash_cool <= 0 && mag_dodge_time <= 0
                                                  : mag_dodge_cooldown <= 0 && mag_dodge_time <= 0 && MagSpendStamina(25));
    if (dodge_ready) {
        MagRestartPose(&mag_player_pose);
        mag_swing_pending = false;
        mag_swing_wait = 0;
        mag_attack_flash = 0;
        mag_swing_running = false;
        mag_dodge_x = Clamp(Axis(KEY_A, KEY_D) + Axis(KEY_LEFT, KEY_RIGHT), -1, 1);
        mag_dodge_y = Clamp(Axis(KEY_W, KEY_S) + Axis(KEY_UP, KEY_DOWN), -1, 1);
        f32 length = sqrtf(mag_dodge_x * mag_dodge_x + mag_dodge_y * mag_dodge_y);
        if (length > 0) {
            mag_dodge_x /= length;
            mag_dodge_y /= length;
        } else
            MagFacing(mag_direction, &mag_dodge_x, &mag_dodge_y);
        mag_dodge_time = 0.18f;
        mag_dodge_cooldown = 0.7f;
        if (dash) { // atilma: mesafe/sure, dokunulmazlik, bekleme (DASH_READY 0 iken baslamaz)
            mag_dodge_time = (f32)dash->time / 1000.0f;
            mag_dodge_cooldown = 0;
            mag_melee.dash_cool = (f32)(dash->time + dash->cooldown) / 1000.0f;
            mag_invulnerable = fmaxf(mag_invulnerable, (f32)dash->guard / 1000.0f);
            if (mag_melee.step) MagMeleeStop();
            if (dash->clip >= 0) (void)MagPlayPose(&mag_player_pose, dash->clip);
        }
        MagDashPlan((dash ? (f32)dash->distance / fmaxf(0.001f, (f32)dash->time / 1000.0f) : 600) * MagBodyScale(), dt);
    }
    bool dodging = mag_dodge_time > 0;
    if (dodging) {
        f32 speed = dash ? (f32)dash->distance / fmaxf(0.001f, (f32)dash->time / 1000.0f) : 600;
        f32 move = fminf(dt, mag_dodge_time) * speed * MagBodyScale();
        MagMoveFeet(mag_dodge_x * move, mag_dodge_y * move);
        mag_dodge_time = fmaxf(0, mag_dodge_time - dt);
        if (mag_dodge_time == 0) MagDashLand();
        mag_invulnerable = fmaxf(mag_invulnerable, dt); // Son kacinma adimi da korunur.
    }
    f32 px = mag_player.x + mag_player.width * 0.5f, py = mag_player.y + mag_player.height;
    if (melee) { // karakterin kendi saldirilari silahin yerine
        MagTickMelee(melee, dt, px, py, dodging);
        goto enemies;
    }
    if (mag_swing_pending) mag_swing_wait = fmaxf(0, mag_swing_wait - dt);
    if (mag_attack_request && !dodging && !mag_swing_pending && mag_attack_flash <= 0 && mag_attack_cooldown <= 0 &&
        MagSpendStamina(mag_weapon_specs[mag_weapon].cost)) {
        MagRestartPose(&mag_player_pose);
        mag_swing = mag_weapon_specs[mag_weapon];
        mag_swing.damage = MagAttackPowerOf(PLAYER);
        mag_swing.reach *= MagReachFactor(PLAYER);
        f32 haste = MagAttackSpeed(PLAYER);
        mag_swing.windup /= haste;
        memset(mag_swing_hits, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_swing_hits));
        mag_swing_hit_count = 0;
        mag_swing_running = true;
        mag_swing_delay = mag_attack_delay / haste;
        mag_attack_direction = mag_direction;
        mag_attack_cooldown = mag_swing_delay;
        MagFacing(mag_direction, &mag_swing_x, &mag_swing_y);
        if (mag_aim_valid) {
            f32 dx = mag_aim_x - px, dy = mag_aim_y - py, length = sqrtf(dx * dx + dy * dy);
            if (length > 0.001f) {
                mag_swing_x = dx / length;
                mag_swing_y = dy / length;
            }
        }
        mag_direction = fabsf(mag_swing_y) >= fabsf(mag_swing_x) ? (mag_swing_y > 0 ? 0 : 3) : (mag_swing_x > 0 ? 2 : 1);
        mag_swing_pending = true;
        mag_swing_wait = mag_swing.windup;
    }
    if (mag_swing_pending && mag_swing_wait <= 0) {
        mag_swing_pending = false;
        mag_attack_flash = 0.15f;
    }
    if (mag_attack_flash > 0) {
        f32 fx = mag_swing_x, fy = mag_swing_y;
        bool hits[MAG_PROP_MAX] = {0}, any = false;
        for (int i = 0; i < mag_prop_count; ++i)
            if (!mag_swing_hits[i]) {
                f32 tx, ty, half;
                if (!MagHitTarget(i, px, py, &tx, &ty, &half)) continue;
                f32 dx = tx - px, dy = ty - py;
                f32 distance = sqrtf(dx * dx + dy * dy);
                if (distance > mag_swing.reach * MagBodyScale() + half ||
                    (distance > 0 && (dx * fx + dy * fy) / distance < cosf(mag_swing.half_angle * 0.0174532925f)) ||
                    !MagCombatClear(px, py, tx, ty, i))
                    continue;
                hits[i] = true;
                any = true;
            }
        if (any) MagStruckBegin(), ++mag_hero.hits;
        // Once adaylari bul: ilk hedefin olumu/itilmesi ayni adimin diger sonucunu degistirmesin.
        for (int i = 0; i < mag_prop_count; ++i)
            if (hits[i]) {
                mag_swing_hits[i] = true;
                ++mag_swing_hit_count;
                (void)MagStrikeSlot(PLAYER, i, mag_swing.damage, 0, fx, fy, mag_swing.stagger);
            }
    }
enemies:
    for (int i = 0; i < mag_prop_count; ++i)
        if (MagEnemyLife(mag_objects[i].handle) > 0) {
            MagEnemy* e = &mag_enemies[i];
            MagProp* p = &mag_props[i];
            if (e->attack_duration > 0) e->attack_elapsed = fminf(e->attack_duration, e->attack_elapsed + dt);
            e->flash = fmaxf(0, e->flash - dt);
            e->cooldown = fmaxf(0, e->cooldown - dt);
            bool idle = !MagBehaviorFights(i) || mag_objects[i].moving || mag_objects[i].arrived || mag_kit.hidden;
            if (idle || e->surrendered) e->windup = 0; // saklanan oyuncu hedef degil, teslim olan vurmaz
            if (e->template_id && MagMovesTick(i, dt, px, py, idle)) continue; // sablonun saldirilari (Eksikler 16)
            if (e->stun > 0) { // dovusmeyen (devriye) dusmanin sersemligi de gecer
                e->stun = fmaxf(0, e->stun - dt);
                continue;
            }
            if (idle || e->surrendered) continue;
            f32 ex = p->x + p->w * 0.5f, ey = p->y + p->d, dx = px - ex, dy = py - ey;
            f32 distance = sqrtf(dx * dx + dy * dy), reach = MagEnemyReach(i);
            const MagMoveSet* moves = MagMoveSetOf(e->template_id); // evreleri tanimliysa hizlanma onun yuzdeleridir
            int handle = mag_objects[i].handle, phase = moves && moves->cut_count ? 1 : MagEnemyPhase(handle);
            f32 rate = MagAttackSpeed(handle); // saldiri hizi
            if (e->windup > 0) {
                e->windup = fmaxf(0, e->windup - dt);
                if (e->windup == 0) {
                    if (distance <= reach && MagCombatClear(ex, ey, px, py, i) && distance > 0 &&
                        MagStrikePlayer(handle, MagAttackPowerOf(handle), 0) > 0) {
                        ++e->hits; // ON_HIT
                        MagHitMark(&e->pose, PLAYER, dx, dy); // dusmanin animasyonundaki 'hit' kaydi
                        f32 push = MagHitPush(false) * 0.5f;
                        MagMoveFeet(dx / distance * push, dy / distance * push);
                    }
                    e->cooldown = (e->rest > 0 ? e->rest : 1.0f) * (phase == 2 ? 0.65f : 1.0f) / rate;
                }
            } else if (distance <= reach) {
                if (e->cooldown <= 0 && MagCombatClear(ex, ey, px, py, i)) {
                    e->windup = (e->ready > 0 ? e->ready : 0.7f) * (phase == 2 ? 0.5f : 1.0f) / rate;
                    e->attack_elapsed = 0;
                    e->attack_duration = e->windup + 0.35f;
                    MagRestartPose(&e->pose);
                }
            } else if (!MagBehaviorOwns(i) && distance <= 600 * MagBodyScale() && distance > 0) {
                f32 step = fminf(distance - reach, e->speed * MagMovePercent(handle) * dt * (phase == 2 ? 1.4f : 1.0f));
                MagMoveEnemy(i, dx / distance * step, dy / distance * step);
            }
        }
}
// Dusmanin rengi: sablonun/nesnenin COLOR degeri; hic verilmemis bossun kendi rengi var.
#define MAG_ENEMY_COLOR 0xA16C61u
static u32 MagEnemyColor(u32 color, bool boss) {
    return boss && color == MAG_ENEMY_COLOR ? 0x995C73u : color;
}
static bool MagDrawEnemyPose(const MagEnemy* e, f32 center, f32 feet, f32 width, f32 height, f32 scale) {
    mag_pose_native_scale = scale; // 'native' animasyon da dusmanin boyuyla buyur
    bool drawn = MagDrawPose(&e->pose, center, feet, width, height);
    mag_pose_native_scale = 1;
    return drawn;
}
static bool MagDrawEnemy(int id) {
    if (!MagEnemyValid(id)) return false;
    MagEnemy* e = &mag_enemies[id];
    MagProp* p = &mag_props[id];
    f32 s = p->scale;
    if (e->life <= 0) { // olunce kutu (w, d) sifirlanir: boy olcekten gelir
        if (e->pose.enabled && !MagDrawEnemyPose(e, p->x + 15 * s, p->y + 8 * s, 30 * s, 40 * s, s))
            MagRoomRect(p->x, p->y, 30 * s, 8 * s, 0x55474C);
        return true;
    }
    f32 lift = MagEnemyLift(id); // ziplarken govde yukselir, golge yerde kalir (Eksikler 4)
    u32 color = e->flash > 0                                      ? 0xEBE9E3
                : e->windup > 0 || (e->move && e->move_stage < 2) ? 0xE2AB62
                                                                  : MagEnemyColor(p->color, e->boss);
    bool soft = MagDrawPoseShadow(&e->pose, p->x + p->w * 0.5f, p->y + p->d, s);
    if (!soft && mag_wall > 0 && MagWallLookNow()->shading > 0)
        MagDrawShadow(p->x + p->w * 0.5f, p->y + p->d, p->w); // yumusak golgeli oda: oyuncuyla ayni golge
    else if (!soft)
        MagRoomRect(p->x - 3, p->y, p->w + 6, p->d, 0x11151C);
    mag_pose_native_scale = s;
    MagDrawStretch(mag_objects[id].handle, &e->pose, p->x + p->w * 0.5f, p->y + p->d - lift, p->w, p->height + p->d, true);
    if (!MagDrawEnemyPose(e, p->x + p->w * 0.5f, p->y + p->d - lift, p->w, p->height + p->d, s)) {
        const MagImage* image = MagImageAt(p->image);
        if (image) { // animasyonsuz dusmanin tek resmi (SPRITE): nesnelerdeki gibi alt ortaya oturur
            f32 k = mag_pixel_scale * s, zoom = MagCameraZoom();
            mag_image_area = k < 0.999f;
            MagDrawImageScaled(p->image, 0, 0, image->width, image->height,
                               (p->x + p->w * 0.5f - (f32)image->width * k * 0.5f - MagRenderCameraX()) * zoom,
                               (p->y + p->d - lift - (f32)image->height * k - MagRenderCameraY()) * zoom, k * zoom, k * zoom);
            mag_image_area = false;
        } else {
            MagRoomRect(p->x, p->y - lift - p->height, p->w, p->height + p->d, color);
            MagRoomRect(p->x + 5 * s, p->y - lift - p->height + 6 * s, p->w - 10 * s, 7 * s, 0x20272F);
        }
    }
    mag_pose_native_scale = s; // MagDrawEnemyPose 1'e ceker
    MagDrawStretch(mag_objects[id].handle, &e->pose, p->x + p->w * 0.5f, p->y + p->d - lift, p->w, p->height + p->d, false);
    mag_pose_native_scale = 1;
    if (e->surrendered) return true; // teslim olanin can cubugu yok
    MagRoomRect(p->x, p->y - lift - p->height - 10, p->w, 4, 0x20272F);
    MagRoomRect(p->x, p->y - lift - p->height - 10, p->w * (f32)e->life / e->maximum, 4, mag_ui_accent);
    if (e->windup > 0) MagRoomRect(p->x - 6, p->y + p->d + 4, p->w + 12, 4, 0xE2AB62);
    return true;
}
static int MagAnimDirection(f32 x, f32 y, int previous) {
    if (!x && !y) return previous;
    return fabsf(y) >= fabsf(x) ? (y > 0 ? 0 : 3) : (x > 0 ? 2 : 1);
}
// Sekiz yon (27.8b): 22.5 derecelik dilimler; capraz kodlar 4 sol-asagi, 5 sag-asagi, 6 sol-yukari, 7 sag-yukari. Dururken
// son yon kalir. Yalniz 'directions 8' animasyonlu oyuncuda kullanilir; oyun yonu (mag_direction) dort yonlu kalir.
static int MagAnimDirection8(f32 x, f32 y, int previous) {
    if (!x && !y) return previous;
    f32 ax = fabsf(x), ay = fabsf(y);
    if (ax > ay * 2.4142f) return x > 0 ? 2 : 1;
    if (ay > ax * 2.4142f) return y > 0 ? 0 : 3;
    return y > 0 ? (x < 0 ? 4 : 5) : (x < 0 ? 6 : 7);
}
static void MagTickCharacterAnimations(f32 dt, f32 dx, f32 dy) {
    const bool scene = mag_cinema.asset != 0; // ara sahne: dunya dursa da oyuncular yurur ve nefes alir
    if (dt <= 0 || (mag_modal_frame && !scene) || Talking() || MiniActive() || MagTransitioning()) return;
    bool run = false;
    if (scene)
        (void)MagCineWalks(PLAYER, &run);
    else
        run = MagRunning();
    int state = (dx || dy) ? (run ? MAG_ANIM_RUN : MAG_ANIM_WALK) : MAG_ANIM_IDLE;
    bool climbing =
        Climbing() && MagPoseHas(&mag_player_pose, MAG_ANIM_CLIMB); // merdivende tirmanma (25.5b); dururken kare donar
    if (climbing) state = MAG_ANIM_CLIMB;
    if (mag_swing_running && !MagCinemaFreezes()) state = MAG_ANIM_ATTACK;
    if (mag_dodge_time > 0 && MagPoseHas(&mag_player_pose, MAG_ANIM_DODGE)) state = MAG_ANIM_DODGE; // klip yoksa yurur
    if (mag_ground.fall > 0 && MagPoseHas(&mag_player_pose, MAG_ANIM_FALL)) state = MAG_ANIM_FALL; // cukur (Eksikler 4)
    if (mag_animation_hurt > 0) state = MAG_ANIM_HURT;
    if (mag_combat_enabled && mag_health <= 0) state = MAG_ANIM_DEATH;
    int pose_direction = mag_direction;
    if (mag_player_pose.enabled && mag_anim_sets[mag_player_pose.set].directions == 8 && !mag_swing_running) {
        int previous =
            mag_player_pose.direction >= 0 && mag_player_pose.direction < 8 ? mag_player_pose.direction : mag_direction;
        pose_direction = MagAnimDirection8(dx, dy, previous);
        // oyun yonu baska yere donduyse (ozellik, eylem) capraz yon ona uyar
        if (!dx && !dy && previous < 4 && previous != mag_direction) pose_direction = mag_direction;
    }
    f32 pace = mag_melee.step ? MagAttackSpeed(PLAYER) : 1.0f; // COMBO_SPEED: dizi klipleri
    const int stick = scene ? 0 : MagStickPush(NULL);
    if ((state == MAG_ANIM_WALK || state == MAG_ANIM_RUN) && stick)
        pace *= 0.4f + 0.006f * (f32)stick; // cubuk az itilince adimlar da yavas
    // Bu adimda isabet oldu (duraklama yalniz isabet adiminda dolu gelir): vurus karesi ekranda kalsin, duraklama bir
    // sonraki kareyi (kamci dusmani gecmisken) dondurmasin.
    if (mag_hit_stop > 0 && mag_player_pose.manual) pace = 0;
    MagStepPose(&mag_player_pose, state, pose_direction, state == MAG_ANIM_CLIMB && !dx && !dy ? 0 : dt * pace);
    if (state == MAG_ANIM_ATTACK) {
        int phase = mag_swing_pending ? 0 : mag_attack_flash > 0 ? 1 : 2;
        f32 recovery = fmaxf(0.001f, mag_swing_delay - mag_swing.windup - 0.15f);
        f32 progress = phase == 0   ? 1 - mag_swing_wait / fmaxf(0.001f, mag_swing.windup)
                       : phase == 1 ? 1 - mag_attack_flash / 0.15f
                                    : 1 - mag_attack_cooldown / recovery;
        MagPhasePose(&mag_player_pose, phase, progress);
    }
    mag_animation_hurt = fmaxf(0, mag_animation_hurt - dt);
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_enemies[i].defined && mag_enemies[i].pose.enabled) {
            MagEnemy* enemy = &mag_enemies[i];
            MagAnimPose* pose = &enemy->pose;
            MagProp* prop = &mag_props[i];
            f32 mx = prop->x - pose->last_x, my = prop->y - pose->last_y;
            int direction = MagAnimDirection(mx, my, (int)mag_objects[i].direction);
            if (mx || my) mag_objects[i].direction = (MagDirection)(fabsf(my) >= fabsf(mx) ? (my > 0 ? 0 : 3) : (mx > 0 ? 2 : 1));
            pose->direction = (int)mag_objects[i].direction;
            state = (mx || my) ? (MagEnemyPhase(mag_objects[i].handle) == 2 && !MagMoveSetOf(enemy->template_id) ? MAG_ANIM_RUN
                                                                                                                 : MAG_ANIM_WALK)
                               : MAG_ANIM_IDLE;
            if (enemy->windup > 0 || (enemy->attack_duration > 0 && enemy->attack_elapsed < enemy->attack_duration)) {
                state = MAG_ANIM_ATTACK;
                direction = MagAnimDirection(mag_player.x + mag_player.width * 0.5f - (prop->x + 15 * prop->scale),
                                             mag_player.y + mag_player.height - (prop->y + 8 * prop->scale), direction);
            }
            const bool moving = MagMovePose(i, &state, &direction); // calisan saldiri ya da evre gecisi (Eksikler 16)
            if (enemy->flash > 0 && !moving) state = MAG_ANIM_HURT;
            if (enemy->life <= 0) state = MAG_ANIM_DEATH;
            int held = enemy->life <= 0     ? -1
                       : enemy->surrendered ? MagSurrenderClip(i)
                       : enemy->dazed > 0   ? MagStunClip(i)
                                            : -1; // 'surrender' ve 'stun' ozel klipleri (Eksikler 6)
            if (held >= 0) state = held;
            MagStepPose(pose, state, direction, dt);
            if (state == MAG_ANIM_ATTACK) {
                f32 prepare = enemy->attack_duration - 0.35f, elapsed = enemy->attack_elapsed;
                int phase = elapsed < prepare ? 0 : elapsed < prepare + 0.15f ? 1 : 2;
                f32 progress = phase == 0   ? elapsed / fmaxf(prepare, 0.001f)
                               : phase == 1 ? (elapsed - prepare) / 0.15f
                                            : (elapsed - prepare - 0.15f) / 0.2f;
                if (!moving) MagPhasePose(pose, phase, progress);
            }
            if (moving && enemy->life > 0 && held < 0) MagMovePoseFrame(i);
            pose->last_x = prop->x;
            pose->last_y = prop->y;
        }
}
static void MagWeaponLine(f32 ax, f32 ay, f32 bx, f32 by, f32 thickness, u32 color) {
    f32 dx = bx - ax, dy = by - ay;
    int steps = (int)ceilf(sqrtf(dx * dx + dy * dy) / 3);
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; ++i) {
        f32 t = (f32)i / steps;
        MagRoomRect(ax + dx * t - thickness * 0.5f, ay + dy * t - thickness * 0.5f, thickness, thickness, color);
    }
}
static const char* MagWeaponName(int weapon) { // oyuncuya yazilan silah adi: motor yazisi (UI rolunden degisir)
    return MagText((MagMessage)(MSG_WEAPON_FIST + weapon));
}
static void MagDrawAttack(void) {
    if (!mag_combat_enabled) return;
    f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height, s = MagBodyScale();
    if (mag_attack_flash > 0 || mag_swing_pending) {
        MagPlayerGrip(&x, &y);
        f32 angle = atan2f(mag_swing_y, mag_swing_x);
        f32 half = mag_swing.half_angle * 0.0174532925f;
        if (mag_weapon != WEAPON_SPEAR) angle += mag_swing_pending ? -half : half * (1 - 2 * mag_attack_flash / 0.15f);
        f32 dx = cosf(angle), dy = sinf(angle), length = mag_swing.reach * s;
        if (mag_weapon == WEAPON_SPEAR && mag_swing_pending) length *= 0.55f;
        u32 color = mag_swing_pending ? 0x8F969C : 0xEBDBAE;
        MagWeaponLine(x + dx * 12 * s, y + dy * 12 * s, x + dx * length, y + dy * length, 3 * s, color);
        MagWeaponLine(x + dx * 18 * s - dy * 7 * s, y + dy * 18 * s + dx * 7 * s, x + dx * 18 * s + dy * 7 * s,
                      y + dy * 18 * s - dx * 7 * s, 3 * s, mag_ui_accent);
    }
    const MagAnimSet* melee = MagMeleeSet();
    if (!melee && (mag_dodge_time > 0 || mag_invulnerable > 0))
        MagRoomRect(mag_player.x - 3 * s, y + 3 * s, mag_player.width + 6 * s, 3 * s, 0xB4D9D2);
}
// Can ve silah paneli (sag ustte). Editorun UI rolu ornek degerlerle ayni fonksiyonu cizer. Hangi satirlarin
// gorunecegi yalniz ayardan (window_combat off=...): HUD ekrani cani gosterse de can satiri kendiliginden kaybolmaz.
// Donus: panelin alt kenari (boss / yenildin yazisi altina gelir); *left sol kenari.
static f32 MagDrawCombatPanel(int health, int max_health, f32 stamina, int stamina_label, int max_stamina, int weapon, bool flash,
                              f32* left) {
    // Pencere window_combat (ui.c): yer, boy, kutu resmi, gizle, kapali satirlar (off=), parca renkleri (healthbar=, stamina=,
    // staminabar=, weapon=, barbg=, border=), size (yazi ve cubuk kati). Verilmeyen deger eski yerlesimdir. Yazilar motor
    // yazisi (MSG_HUD_*, MSG_WEAPON_*): editorde satira tiklayip degistirilir.
    const MagWindowLook* look = &mag_windows[MAG_WIN_COMBAT];
    if (look->off & 2) max_stamina = 0;
    bool show_health = !(look->off & 1), show_weapon = !(look->off & 4);
    f32 k = look->size > 1 ? (f32)look->size : 1, W = (f32)mag_view_w, H = (f32)mag_view_h;
    f32 w = 336 * k, h = (show_health ? 140.0f : (max_stamina ? 54.0f : 0.0f) + (show_weapon ? 40.0f : 14.0f)) * k,
        x = fmaxf(24, W - 24 - w), y = 24;
    *left = x;
    if (!MagWindowRect(MAG_WIN_COMBAT, &x, &y, &w, &h)) return 164;
    x = fmaxf(0, fminf(x, W - w)), y = fmaxf(0, fminf(y, H - h)); // buyutulen panel ekrandan tasmaz
    *left = x;
    MagWindowFrame(MAG_WIN_COMBAT, x, y, w, h, 0x20272F);
    MagUiHitAdd(2, MAG_WIN_COMBAT, -1, -1, x, y, w, h);
    char label[MAG_TEXT_CUSTOM_BYTES + 32];
    const u32 barbg = MagWindowPart(MAG_WIN_COMBAT, MAG_INK_BARBG, 0x171E25);
    f32 in = x + 16 * k, bar = fmaxf(8, w - 32 * k), at = y + 12 * k, line = (f32)MagFontLine(MagFontCurrent()) * k;
    if (show_health) {
        (void)snprintf(label, sizeof(label), MagText(MSG_HUD_HEALTH), health, max_health);
        TextScale(in, at, MagWindowInk(MAG_WIN_COMBAT, 0xEBE9E3), label, k);
        MagUiHitAdd(4, MSG_HUD_HEALTH, MAG_WIN_COMBAT, 0, in, at, bar, fmaxf(line, 40 * k));
        Rect(in, at + 28 * k, bar, 12 * k, barbg);
        Rect(in, at + 28 * k, bar * (f32)health / (f32)(max_health > 0 ? max_health : 1), 12 * k,
             flash ? 0xEBE9E3 : MagWindowPart(MAG_WIN_COMBAT, MAG_INK_HEALTHBAR, mag_ui_accent));
        at += 50 * k;
    }
    if (max_stamina) {
        Rect(in, at, bar, 8 * k, barbg);
        Rect(in, at, bar * stamina / max_stamina, 8 * k, MagWindowPart(MAG_WIN_COMBAT, MAG_INK_STAMINABAR, 0x9CBFB2));
        (void)snprintf(label, sizeof(label), MagText(MSG_HUD_STAMINA), stamina_label);
        TextScale(in, at + 22 * k, MagWindowPart(MAG_WIN_COMBAT, MAG_INK_STAMINA, 0xADB5BC), label, k);
        MagUiHitAdd(4, MSG_HUD_STAMINA, MAG_WIN_COMBAT, 1, in, at, bar, 22 * k + line);
        at += 54 * k;
    }
    if (show_weapon) {
        const char* name = MagWeaponName(weapon);
        f32 wy = show_health ? y + 116 * k : at;
        TextScale(in, wy, MagWindowPart(MAG_WIN_COMBAT, MAG_INK_WEAPON, mag_ui_accent), name, k);
        MagUiHitAdd(4, MSG_WEAPON_FIST + weapon, MAG_WIN_COMBAT, 2, in, wy, fmaxf(40, (f32)TextWidth(name) * k), line);
    }
    return y + h;
}
static f32 MagCombatNoteY(f32 bottom) { // panelin altinda; panel ekranin dibindeyse eski yerinde
    return bottom + 56 > (f32)mag_view_h ? 180 : fmaxf(180, bottom + 16);
}
// Panelin altindaki yazi (window_boss): boss asamasi ya da yenildin. Kutusu yalniz renk, resim ya da cerceve verilince cizilir.
static void MagDrawCombatNote(int msg, const char* text, f32 x, f32 y) {
    const int id = MAG_WIN_BOSS;
    f32 w = fmaxf(336, (f32)TextWidth(text) + 32), h = 32;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return;
    if (mag_windows[id].color || mag_windows[id].image[0] || mag_windows[id].ink[MAG_INK_BORDER])
        MagWindowPlate(id, x, y, w, h, 0x20272F);
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
    MagWindowText(id, msg, x + 16, y + 8 + (h - 32) * 0.5f, MagWindowInk(id, 0xE2AB62), text);
}
static bool mag_combat_hud_off; // 25.7d: ayar combat_hud false (macera oyunu: can/silah gostergesi yok); durum degil
static void MagDrawCombatHUD(void) {
    if (!mag_combat_enabled || mag_combat_hud_off) return;
    if (mag_combat_view) {
        const MagWeaponSpec* spec = mag_swing_running ? &mag_swing : &mag_weapon_specs[mag_weapon];
        f32 cx = mag_player.x + mag_player.width * 0.5f, cy = mag_player.y + mag_player.height;
        f32 fx = mag_swing_x, fy = mag_swing_y;
        if (!mag_swing_running) MagFacing(mag_direction, &fx, &fy);
        f32 angle = atan2f(fy, fx), half = spec->half_angle * 0.0174532925f, radius = spec->reach * MagBodyScale();
        u32 tint = mag_swing_pending ? 0xD9B369 : mag_attack_flash > 0 ? 0x85C6AA : 0x8998A5;
        f32 old_x = cx + cosf(angle - half) * radius, old_y = cy + sinf(angle - half) * radius;
        MagWeaponLine(cx, cy, old_x, old_y, 1 / MagCameraZoom(), tint);
        for (int i = 1; i <= 24; ++i) {
            f32 a = angle - half + 2 * half * (f32)i / 24;
            f32 x = cx + cosf(a) * radius, y = cy + sinf(a) * radius;
            MagWeaponLine(old_x, old_y, x, y, 1 / MagCameraZoom(), tint);
            old_x = x;
            old_y = y;
        }
        MagWeaponLine(cx, cy, old_x, old_y, 1 / MagCameraZoom(), tint);
        for (int i = 0; i < mag_prop_count; ++i)
            if (MagEnemyLife(mag_objects[i].handle) > 0) {
                MagProp* p = &mag_props[i];
                u32 color = mag_swing_hits[i] ? 0x85C6AA : 0xC77878;
                MagRoomRect(p->x, p->y, p->w, 1, color);
                MagRoomRect(p->x, p->y + p->d, p->w, 1, color);
                MagRoomRect(p->x, p->y, 1, p->d, color);
                MagRoomRect(p->x + p->w, p->y, 1, p->d, color);
            }
        char debug[96];
        sprintf_s(debug, sizeof(debug), "F4 / %s / HITS %d / BASE REACH %.0f",
                  mag_swing_pending      ? "PREPARE"
                  : mag_attack_flash > 0 ? "HIT WINDOW"
                  : mag_swing_running    ? "RECOVER"
                                         : "IDLE",
                  mag_swing_hit_count, (double)radius);
        f32 panel_y = fmaxf(0, (f32)mag_view_h - 96);
        Rect(24, panel_y, fminf(1000, (f32)mag_view_w - 48), 28, 0x111820);
        Text(32, panel_y + 7, tint, debug);
    }
    const f32 seen = MagHudOpacity(); // gosterge kendiliginden solar (ayar hud_show, OPTION.hud)
    if (seen <= 0) return;
    const u8 before = mag_frame_fade;
    MagFrameOpacity(seen);
    f32 x, note = MagDrawCombatPanel(mag_health, mag_max_health, mag_stamina, MagStamina(), mag_max_stamina, mag_weapon,
                                     mag_invulnerable > 0, &x);
    note = MagCombatNoteY(note);
    char label[MAG_TEXT_CUSTOM_BYTES + 16];
    if (mag_health == 0 && mag_ui_config.death[0])
        ; // olum ekrani acilacak
    else if (mag_health == 0)
        MagDrawCombatNote(MSG_DEFEATED, MagText(MSG_DEFEATED), x, note - 8);
    else
        for (int i = 0; i < mag_prop_count; ++i)
            if (MagEnemyLife(mag_objects[i].handle) > 0 && mag_enemies[i].boss) {
                (void)snprintf(label, sizeof(label), MagText(MSG_BOSS_PHASE), MagEnemyPhase(mag_objects[i].handle));
                MagDrawCombatNote(MSG_BOSS_PHASE, label, x, note - 8);
                break;
            }
    mag_frame_fade = before;
}

bool EnemyClip(int enemy, int clip) {
    int i = MagObjectIndex(enemy);
    return MagEnemyValid(i) && MagPlayPose(&mag_enemies[i].pose, clip);
}
bool EnemyAnimationEvent(int enemy, int id) {
    int i = MagObjectIndex(enemy);
    return MagEnemyValid(i) && MagPoseEvent(&mag_enemies[i].pose, id);
}
static bool MagActionStrike(int damage) {
    if (!mag_combat_enabled || mag_health <= 0 || damage < 1 || damage > 1000000) return false;
    f32 fx, fy;
    MagFacing(mag_direction, &fx, &fy);
    f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
    bool hits[MAG_PROP_MAX] = {0}, any = false;
    const MagWeaponSpec* weapon = &mag_weapon_specs[mag_weapon];
    for (int i = 0; i < mag_prop_count; ++i)
        if (MagEnemyLife(mag_objects[i].handle) > 0 && MagBehaviorTarget(i) && !mag_enemies[i].surrendered) {
            const MagProp* p = &mag_props[i];
            f32 dx = p->x + p->w * 0.5f - x, dy = p->y + p->d - y, distance = sqrtf(dx * dx + dy * dy);
            hits[i] = distance <= weapon->reach * MagReachFactor(PLAYER) * MagBodyScale() + p->w * 0.5f &&
                      (distance <= 0 || (dx * fx + dy * fy) / distance >= cosf(weapon->half_angle * 0.0174532925f)) &&
                      MagCombatClear(x, y, p->x + p->w * 0.5f, p->y + p->d, i);
        }
    MagStruckBegin();
    for (int i = 0; i < mag_prop_count; ++i)
        if (hits[i]) {
            (void)MagStrikeSlot(PLAYER, i, damage, 0, fx, fy, weapon->stagger);
            any = true;
        }
    if (any) ++mag_hero.hits;
    return true;
}
