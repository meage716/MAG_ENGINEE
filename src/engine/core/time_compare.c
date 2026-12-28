// Sinirli A/B gozlem izi; snapshot veya tum motor durumunun kaniti degildir.
typedef struct {
    uint64_t flags, objects, jobs, script, narrative, audio, animation, ui;
    i64 values[64], game, visual, story;
    int items[32], health;
    f32 x, y;
    u32 stage, random;
} MagTrace;
static MagTrace mag_time_trace[MAG_TIME_LIMIT], mag_time_other_trace[MAG_TIME_LIMIT];
static MagTrace mag_time_base_trace;
static bool mag_difference_dirty = true;
static int mag_difference_step = -1;
static char mag_difference_text[192];
static void MagTraceHash(uint64_t* hash, const void* data, size_t size) {
    const u8* bytes = (const u8*)data;
    for (size_t i = 0; i < size; ++i) {
        *hash ^= bytes[i];
        *hash *= UINT64_C(1099511628211);
    }
}
// Ayni sonucu hizli veren onbellekli surum (23.3c): buyuk blok onceki kopyasiyla ayni ve giris ozeti ayniysa onceki
// cikis kullanilir (memcmp bayt bayt FNV'den ~10 kat hizli). Sonuc MagTraceHash ile birebir aynidir; replay dosyalarindaki iz
// ozetleri degismez. Her yuva tek bir blok icindir.
enum { MAG_TRACE_SLOTS = 8 };
typedef struct {
    u8* copy;
    size_t size;
    uint64_t in, out;
} MagTraceSlot;
static MagTraceSlot mag_trace_cache[MAG_TRACE_SLOTS];
static void MagTraceHashCached(int slot, uint64_t* hash, const void* data, size_t size) {
    if (size < 4096 || slot < 0 || slot >= MAG_TRACE_SLOTS) {
        MagTraceHash(hash, data, size);
        return;
    }
    MagTraceSlot* c = &mag_trace_cache[slot];
    if (c->copy && c->size == size && c->in == *hash && !memcmp(c->copy, data, size)) {
        *hash = c->out;
        return;
    }
    uint64_t in = *hash;
    MagTraceHash(hash, data, size);
    if (c->size != size) {
        free(c->copy);
        c->copy = malloc(size);
        c->size = c->copy ? size : 0;
    }
    if (c->copy) {
        memcpy(c->copy, data, size);
        c->in = in;
        c->out = *hash;
    }
}
static MagTrace MagCaptureTrace(void) {
    MagTrace trace = {0};
    trace.ui = UINT64_C(14695981039346656037);
    MagTraceHashCached(0, &trace.ui, &mag_widgets, sizeof(mag_widgets));
    MagTraceHashCached(1, &trace.ui, mag_agents, (size_t)MAG_PROP_LIMIT * sizeof(*mag_agents));
    MagTraceHash(&trace.ui, &mag_navigation_cursor, sizeof(mag_navigation_cursor));
    trace.animation = UINT64_C(14695981039346656037);
    MagAnimPose player = mag_player_pose;
    player.set = 0;
    MagTraceHash(&trace.animation, &player, sizeof(player));
    if (mag_player_pose.enabled)
        MagTraceHash(&trace.animation, mag_anim_sets[mag_player_pose.set].file, strlen(mag_anim_sets[mag_player_pose.set].file));
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_enemies[i].defined) {
            MagAnimPose pose = mag_enemies[i].pose;
            pose.set = 0;
            MagTraceHash(&trace.animation, &pose, sizeof(pose));
            if (mag_enemies[i].pose.enabled)
                MagTraceHash(&trace.animation, mag_anim_sets[mag_enemies[i].pose.set].file,
                             strlen(mag_anim_sets[mag_enemies[i].pose.set].file));
        }
    MagTraceHashCached(2, &trace.animation, &mag_actions, sizeof(mag_actions));
    MagTraceHashCached(3, &trace.animation, mag_action_defs, (size_t)MAG_ACTION_LIMIT * sizeof(*mag_action_defs));
    trace.audio = UINT64_C(14695981039346656037);
    MagTraceHashCached(4, &trace.audio, &mag_audio, sizeof(mag_audio));
    MagTraceHashCached(5, &trace.audio, mag_sound_bindings, (size_t)MAG_SOUND_LIMIT * 256);
    trace.narrative = UINT64_C(14695981039346656037);
    MagTraceHashCached(6, &trace.narrative, &mag_narrative, sizeof(mag_narrative));
    trace.script = UINT64_C(14695981039346656037);
    MagTraceHash(&trace.script, &mag_script_state.fingerprint, sizeof(mag_script_state.fingerprint));
    MagTraceHash(&trace.script, &mag_script_state.active, sizeof(mag_script_state.active));
    for (int i = 0; i < mag_script_program.global_count && mag_script_state.active; ++i) {
        MlValue v = mag_script_state.globals[i];
        if (v.type == ML_OBJECT && v.n >= 0) v.n %= 128;
        MagTraceHash(&trace.script, &v.n, sizeof(v.n));
        MagTraceHash(&trace.script, &v.type, sizeof(v.type));
    }
    MagTraceHashCached(7, &trace.script, mag_script_state.jobs, sizeof(mag_script_state.jobs));
    MagTraceHash(&trace.script, &mag_script_state.order, sizeof(mag_script_state.order));
    for (int i = 0; i < 64; ++i) {
        if (MagFlag(i)) trace.flags |= UINT64_C(1) << i;
        trace.values[i] = MagValue(i);
    }
    for (int i = 0; i < 32; ++i) trace.items[i] = ItemCount(i);
    trace.x = MagPlayerX();
    trace.y = MagPlayerY();
    trace.health = MagHealth();
    trace.game = Time();
    trace.visual = VisualTime();
    trace.story = MagStoryTime();
    trace.stage = MagStoryStage();
    trace.random = mag_random_state;
    trace.objects = trace.jobs = UINT64_C(14695981039346656037);
#define OH(field) MagTraceHash(&trace.objects, &(field), sizeof(field))
    for (int i = 0; i < mag_prop_count; ++i) {
        MagObjectState* o = &mag_objects[i];
        OH(o->active);
        if (!o->active) continue;
        MagProp* p = &mag_props[i];
        OH(p->x);
        OH(p->y);
        OH(p->w);
        OH(p->d);
        OH(p->height);
        OH(p->scale);
        OH(o->hidden);
        OH(o->group);
        OH(o->trigger);
        OH(o->actor);
        OH(o->direction);
        OH(o->moving);
        OH(o->arrived);
        OH(o->speed);
        OH(o->target_x);
        OH(o->target_y);
        OH(o->lifetime);
        OH(o->inside);
        OH(o->entered);
        OH(o->exited);
        OH(mag_enemies[i].defined);
        OH(mag_enemies[i].life);
        if (mag_enemies[i].defined && mag_enemies[i].surrendered) OH(mag_enemies[i].surrendered); // Eksikler 6
    }
    OH(mag_collision_groups);
#undef OH
#define JH(field) MagTraceHash(&trace.jobs, &(field), sizeof(field))
    for (int i = 0; i < MAG_JOB_LIMIT; ++i) {
        MagJob* job = &mag_jobs[i];
        JH(job->active);
        if (!job->active) continue;
        JH(job->due);
        JH(job->period);
        JH(job->order);
        uint64_t action = MagStableAction(job->action);
        JH(action);
    }
#undef JH
    return trace;
}
static void MagRefreshDifference(void) {
    if (!mag_difference_dirty) return;
    mag_difference_dirty = false;
    mag_difference_step = -1;
    if (!mag_time_other_valid) {
        strcpy_s(mag_difference_text, sizeof(mag_difference_text), "A-B / CREATE A BRANCH WITH F8");
        return;
    }
    int common = mag_time_count < mag_time_other_count ? mag_time_count : mag_time_other_count;
    mag_difference_step = 0;
    for (int tick = 0; tick < common; ++tick) {
        const MagTrace* a = mag_time_is_b ? &mag_time_other_trace[tick] : &mag_time_trace[tick];
        const MagTrace* b = mag_time_is_b ? &mag_time_trace[tick] : &mag_time_other_trace[tick];
        const char* name = NULL;
        i64 av = 0, bv = 0;
        int id = -1;
        if (a->flags != b->flags) {
            name = "FLAG";
            for (int i = 0; i < 64; ++i)
                if (((a->flags ^ b->flags) >> i) & 1) {
                    id = i;
                    av = (i64)((a->flags >> i) & 1);
                    bv = (i64)((b->flags >> i) & 1);
                    break;
                }
        }
        for (int i = 0; i < 64 && !name; ++i)
            if (a->values[i] != b->values[i]) {
                name = "VALUE";
                id = i;
                av = a->values[i];
                bv = b->values[i];
            }
        for (int i = 0; i < 32 && !name; ++i)
            if (a->items[i] != b->items[i]) {
                name = "ITEM";
                id = i;
                av = a->items[i];
                bv = b->items[i];
            }
#define DIFFER(field, label) \
    if (!name && a->field != b->field) { \
        name = label; \
        av = (i64)a->field; \
        bv = (i64)b->field; \
    }
        DIFFER(health, "HEALTH");
        DIFFER(game, "GAME MS");
        DIFFER(visual, "VISUAL MS");
        DIFFER(script, "SCRIPT STATE");
        DIFFER(audio, "AUDIO STATE");
        DIFFER(animation, "ANIMATION/ACTION STATE");
        DIFFER(story, "STORY MS");
        DIFFER(stage, "STAGE");
        DIFFER(random, "RANDOM STATE");
#undef DIFFER
        if (name) {
            mag_difference_step = tick + 1;
            if (id >= 0)
                sprintf_s(mag_difference_text, sizeof(mag_difference_text), "DIFF STEP %d / %s %d / A %lld B %lld", tick + 1,
                          name, id, (long long)av, (long long)bv);
            else
                sprintf_s(mag_difference_text, sizeof(mag_difference_text), "DIFF STEP %d / %s / A %lld B %lld", tick + 1, name,
                          (long long)av, (long long)bv);
            return;
        }
        if (a->x != b->x || a->y != b->y) {
            mag_difference_step = tick + 1;
            sprintf_s(mag_difference_text, sizeof(mag_difference_text), "DIFF STEP %d / PLAYER / A %.3f %.3f / B %.3f %.3f",
                      tick + 1, a->x, a->y, b->x, b->y);
            return;
        }
        if (a->narrative != b->narrative) {
            mag_difference_step = tick + 1;
            sprintf_s(mag_difference_text, sizeof(mag_difference_text), "STEP %d / DIALOGUE, CHOICE OR QUEST DIFFERS", tick + 1);
            return;
        }
        if (a->objects != b->objects || a->jobs != b->jobs) {
            mag_difference_step = tick + 1;
            bool object = a->objects != b->objects;
            sprintf_s(mag_difference_text, sizeof(mag_difference_text), "DIFF STEP %d / %s HASH / A %llX B %llX", tick + 1,
                      object ? "OBJECTS" : "JOBS", (unsigned long long)(object ? a->objects : a->jobs),
                      (unsigned long long)(object ? b->objects : b->jobs));
            return;
        }
    }
    sprintf_s(mag_difference_text, sizeof(mag_difference_text), "A-B / %d COMMON STEPS MATCH / LENGTHS %d %d", common,
              mag_time_is_b ? mag_time_other_count : mag_time_count, mag_time_is_b ? mag_time_count : mag_time_other_count);
}
int MagTimeDifference(void) {
    MagRefreshDifference();
    return mag_difference_step;
}
const char* MagTimeDifferenceText(void) {
    MagRefreshDifference();
    return mag_difference_text;
}
