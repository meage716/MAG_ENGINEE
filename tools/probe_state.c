// Bu surecteki prova icin alan bazli parmak izi; kayit formati/determinizm garantisi degil.
typedef struct {
    const char* name;
    uint64_t hash;
} MagProbeField;
static MagProbeField* mag_probe_capture;
static int mag_probe_field_count;
static void MagProbeBytes(uint64_t* hash, const void* data, size_t size) {
    const unsigned char* bytes = (const unsigned char*)data;
    for (size_t i = 0; i < size; ++i) {
        *hash ^= bytes[i];
        *hash *= UINT64_C(1099511628211);
    }
}
static void MagProbeNamed(uint64_t* hash, const char* name, const void* data, size_t size) {
    MagProbeBytes(hash, data, size);
    if (mag_probe_capture && mag_probe_field_count < 4096) {
        MagProbeField* field = &mag_probe_capture[mag_probe_field_count++];
        field->name = name;
        field->hash = UINT64_C(14695981039346656037);
        MagProbeBytes(&field->hash, data, size);
    }
}
static void MagProbePose(uint64_t* hash, const MagAnimPose* pose) {
#define POSE(field) MagProbeNamed(hash, "pose." #field, &pose->field, sizeof(pose->field))
    POSE(enabled);
    if (pose->enabled) {
        POSE(set);
        POSE(state);
        POSE(frame);
        POSE(direction);
        POSE(time);
        POSE(last_x);
        POSE(last_y);
    }
#undef POSE
}
static uint64_t MagProbeHash(void) {
    uint64_t hash = UINT64_C(14695981039346656037);
    mag_probe_field_count = 0;
#define H(value) MagProbeNamed(&hash, #value, &(value), sizeof(value))
    H(mag_game_ticks);
    H(mag_visual_ticks);
    H(mag_random_state);
    H(mag_job_order);
    for (int i = 0; i < MAG_JOB_LIMIT; ++i) {
        MagJob* job = &mag_jobs[i];
        H(job->active);
        if (job->active) {
            H(job->due);
            H(job->period);
            H(job->order);
            H(job->action);
        }
    }
    H(mag_sim_tick);
    H(mag_game_state.flags);
    H(mag_game_state.values);
    H(mag_player.active);
    H(mag_player.x);
    H(mag_player.y);
    H(mag_player.vy);
    H(mag_player.width);
    H(mag_player.height);
    H(mag_player.walk_speed);
    H(mag_player.run_speed);
    H(mag_player.grounded);
    H(mag_player.walk);
    H(mag_player.run);
    H(mag_platform);
    H(mag_world_w);
    H(mag_world_h);
    H(mag_room_x);
    H(mag_room_y);
    H(mag_wall);
    H(mag_wall_top);
    H(mag_wall_bottom);
    H(mag_room_current);
    H(mag_room_pending);
    H(mag_travel_pending);
    H(mag_camera_x);
    H(mag_camera_y);
    H(mag_camera_impact_x);
    H(mag_camera_impact_y);
    H(mag_fade_phase);
    H(mag_fade_amount);
    MagProbeNamed(&hash, "mag_dialog", mag_dialog, strlen(mag_dialog) + 1);
    H(mag_use_consumed);
    H(mag_modal_frame);
    H(mag_direction);
    H(mag_animation_frame);
    H(mag_animation_clock);
    H(mag_animation_hurt);
    MagProbePose(&hash, &mag_player_pose);
    H(mag_prop_count);
    H(mag_collision_groups);
    H(mag_world_view);
    for (int i = 0; i < mag_prop_count; ++i) {
        // Handles are process-local identities; compare slot contents, not serial numbers.
        MagObjectState* o = &mag_objects[i];
        H(o->active);
        H(o->actor);
        H(o->hidden);
        H(o->trigger);
        H(o->group);
        H(o->direction);
        H(o->moving);
        H(o->arrived);
        H(o->speed);
        H(o->target_x);
        H(o->target_y);
        H(o->lifetime);
        H(o->inside);
        H(o->entered);
        H(o->exited);
        MagProp* p = &mag_props[i];
        H(p->x);
        H(p->y);
        H(p->w);
        H(p->d);
        H(p->height);
        H(p->scale);
        MagEnemy* e = &mag_enemies[i];
        H(e->defined);
        if (e->defined) {
            H(e->boss);
            H(e->life);
            H(e->maximum);
            H(e->damage);
            H(e->speed);
            H(e->defeated);
            H(e->windup);
            H(e->cooldown);
            H(e->flash);
            H(e->stun);
            H(e->attack_elapsed);
            H(e->attack_duration);
            MagProbePose(&hash, &e->pose);
        }
    }
    H(mag_item_amounts);
    H(mag_inventory_visible);
    H(mag_inventory_page);
    H(mag_inventory_selected);
    H(mag_health);
    H(mag_stamina);
    H(mag_stamina_delay);
    H(mag_attack_cooldown);
    H(mag_attack_flash);
    H(mag_invulnerable);
    H(mag_dodge_time);
    H(mag_dodge_cooldown);
    H(mag_dodge_x);
    H(mag_dodge_y);
    H(mag_swing_pending);
    H(mag_swing_running);
    H(mag_swing_wait);
    H(mag_swing_hits);
    H(mag_swing_hit_count);
    H(mag_hit_stop);
    H(mag_hit_pulse);
    H(mag_hit_count);
    H(mag_aim_valid);
    H(mag_weapon);
    H(mag_attack_request);
    H(mag_dodge_request);
    if (mag_swing_running) {
        H(mag_swing_x);
        H(mag_swing_y);
        H(mag_swing_delay);
    }
    H(mag_mini);
    for (int i = 0; i < MAG_MINI_LIMIT; ++i) H(mag_minis[i].result);
    if (MiniActive()) {
        H(mag_mini_remaining);
        H(mag_mini_position);
        H(mag_mini_cursor);
        H(mag_mini_wheels);
        H(mag_mini_marks);
        H(mag_mini_tries);
    }
    H(mag_story.time_ms);
    H(mag_story.stage_id);
    // API v2: oda kimligi ve olay baglantilari (islev adresi degil, tur/sahip/son deger).
    H(mag_room_id);
    H(mag_room_next);
    H(mag_binding_count);
    H(mag_inventory_open);
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding* b = &mag_bindings[i];
        int slot = b->object >= 0 ? b->object % MAG_HANDLE_STRIDE : b->object;
        H(b->active);
        H(slot);
        H(b->kind);
        H(b->builtin);
        H(b->arg);
        H(b->last);
    }
#undef H
    return hash;
}
