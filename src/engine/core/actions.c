// MAG_ACTION_LIMIT: capacity.h (project.mag 'capacity actions N', 22.2b)
typedef struct {
    int kind, frame, value;
    char sound[256];
} MagActionCue;
typedef struct {
    bool defined;
    char file[256], animation[256];
    int clip, frames, fps, cues;
    MagActionCue cue[16];
} MagActionDef;
typedef struct {
    int active, ticks, frame, direction;
    bool done;
    uint64_t events;
} MagActionState;
// Eylem tanimlari (kayda girer); kapasiteyle arenadan (22.2b).
static MagActionDef mag_action_defs_fixed[MAG_ACTION_DEFAULT];
static MagActionDef* mag_action_defs = mag_action_defs_fixed;
static MagActionState mag_actions = {.active = -1};
static bool mag_action_view;
static char mag_action_error[192];
static bool MagActionFail(const char* text) {
    strcpy_s(mag_action_error, sizeof(mag_action_error), text);
    return false;
}
const char* MagActionError(void) {
    return mag_action_error;
}
static bool MagParseAction(const char* reference, MagActionDef* def) {
    memset(def, 0, sizeof(*def));
    const char* file = MagContentPath(reference, MAG_CONTENT_ACTION);
    char text[32768];
    if (!file || !MagReadDataText(file, text, sizeof(text))) return MagActionFail("Cannot read action");
    strcpy_s(def->file, sizeof(def->file), file);
    bool header = false, animation = false, clip = false;
    char* cursor = text;
    while (*cursor) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char *words[5], *context = NULL;
        int count = 0;
        for (char* word = strtok_s(row, " \t\r", &context); word; word = strtok_s(NULL, " \t\r", &context)) {
            if (count == 5) return MagActionFail("Too many action fields");
            words[count++] = word;
        }
        if (!count) continue;
        if (!header) {
            if (count != 2 || strcmp(words[0], "MAG_ACTION") || strcmp(words[1], "1"))
                return MagActionFail("Expected MAG_ACTION 1");
            header = true;
            continue;
        }
        if (count == 2 && !strcmp(words[0], "animation") && !animation) {
            const char* path = MagContentPath(words[1], MAG_CONTENT_ANIMATION);
            if (!path || strlen(path) >= 256) return MagActionFail("Invalid action animation");
            strcpy_s(def->animation, 256, path);
            animation = true;
        } else if (count == 2 && !strcmp(words[0], "clip") && !clip) {
            int i = 0;
            for (; i < MAG_ANIM_COUNT; ++i)
                if (!strcmp(words[1], mag_anim_names[i])) break;
            if (i == MAG_ANIM_COUNT) return MagActionFail("Unknown action clip");
            def->clip = i;
            clip = true;
        } else if (count == 3 && (!strcmp(words[0], "sound") || !strcmp(words[0], "hit") || !strcmp(words[0], "event"))) {
            if (def->cues == 16) return MagActionFail("Action cue capacity 16");
            MagActionCue* cue = &def->cue[def->cues++];
            if (!MagAnimNumber(words[1], 63, &cue->frame)) return MagActionFail("Invalid action frame");
            cue->kind = !strcmp(words[0], "sound") ? 0 : !strcmp(words[0], "hit") ? 1 : 2;
            if (!cue->kind) {
                const char* sound = MagContentPath(words[2], MAG_CONTENT_SOUND);
                if (!sound || strlen(sound) >= 256) return MagActionFail("Invalid sound reference");
                strcpy_s(cue->sound, 256, sound);
            } else if (!MagAnimNumber(words[2], cue->kind == 1 ? 1000000 : 63, &cue->value) || (cue->kind == 1 && !cue->value))
                return MagActionFail("Invalid hit/event value");
        } else
            return MagActionFail("Invalid or duplicate action record");
    }
    static char anim[MAG_ANIM_TEXT_BYTES];
    char image[256];
    static MagAnimSet set; // buyuk: yiginda degil
    if (!header || !animation || !clip || !MagReadDataText(def->animation, anim, sizeof(anim)) ||
        !MagParseAnim(anim, &set, image))
        return MagActionFail("Action requires valid animation and clip");
    const MagAnimClip* c = &set.clips[def->clip];
    if (!c->defined || c->loop || c->count > 64)
        return MagActionFail("Action clip must be a sheet clip: defined, once, at most 64 frames");
    def->frames = c->count;
    def->fps = c->fps;
    for (int i = 0; i < def->cues; ++i)
        if (def->cue[i].frame >= def->frames) return MagActionFail("Action cue outside clip");
    def->defined = true;
    return true;
}
static void MagResetActions(void) {
    memset(&mag_actions, 0, sizeof(mag_actions));
    memset(mag_action_defs, 0, (size_t)MAG_ACTION_LIMIT * sizeof(*mag_action_defs));
    mag_actions.active = -1;
    mag_action_error[0] = 0;
    mag_action_view = false;
}
bool ActionData(int id, const char* file) {
    if (id < 0 || id >= MAG_ACTION_LIMIT || ActionActive())
        return MagActionFail(
            "Action ID outside capacity (capacity actions N in project.mag); stop current action before loading");
    MagActionDef def;
    if (!MagParseAction(file, &def) || MagLoadAnim(def.animation) < 0) return false;
    for (int i = 0; i < def.cues; ++i)
        if (def.cue[i].kind == 0 && MagLoadSound(def.cue[i].sound) < 0) return MagActionFail(MagAudioError());
    mag_action_defs[id] = def;
    mag_action_error[0] = 0;
    return true;
}
bool ActionActive(void) {
    return mag_actions.active >= 0;
}
bool ActionDone(void) {
    bool done = mag_actions.done;
    mag_actions.done = false;
    return done;
}
bool ActionEvent(int id) {
    if (id < 0 || id > 63 || !(mag_actions.events & (UINT64_C(1) << id))) return false;
    mag_actions.events &= ~(UINT64_C(1) << id);
    return true;
}
bool StopAction(void) {
    if (!ActionActive()) return false;
    mag_actions.active = -1;
    mag_actions.events = 0;
    StopClip();
    return true;
}
static void MagActionCues(int from, int to) {
    const MagActionDef* d = &mag_action_defs[mag_actions.active];
    for (int frame = from + 1; frame <= to; ++frame)
        for (int i = 0; i < d->cues; ++i) {
            const MagActionCue* cue = &d->cue[i];
            if (cue->frame != frame) continue;
            if (cue->kind == 0) {
                if (!MagPlaySoundFile(cue->sound, AUDIO_EFFECTS, false)) MagActionFail(MagAudioError());
            } else if (cue->kind == 1) {
                if (!MagActionStrike(cue->value)) MagActionFail("Hit cue requires a living Combat player");
            } else
                mag_actions.events |= UINT64_C(1) << cue->value;
        }
}
bool PlayAction(int id) {
    if (id < 0 || id >= MAG_ACTION_LIMIT || !mag_action_defs[id].defined || ActionActive() || Talking() || MiniActive() ||
        MagTransitioning() || !mag_player.active || mag_animation_hurt > 0 || (mag_combat_enabled && mag_health <= 0) ||
        mag_swing_running || mag_dodge_time > 0)
        return false;
    const MagActionDef* d = &mag_action_defs[id];
    for (int i = 0; i < d->cues; ++i)
        if (d->cue[i].kind == 1 && !mag_combat_enabled) return MagActionFail("Hit action requires Set(PLAYER, MAX_HEALTH, n)");
    int set = MagLoadAnim(d->animation);
    if (set < 0) return false;
    MAG_CLEAR(mag_player_pose);
    mag_player_pose.enabled = true;
    mag_player_pose.set = set;
    MagPlayPose(&mag_player_pose, d->clip);
    mag_actions.active = id;
    mag_actions.ticks = mag_actions.frame = 0;
    mag_actions.direction = mag_direction;
    mag_actions.done = false;
    mag_actions.events = 0;
    mag_action_error[0] = 0;
    MagActionCues(-1, 0);
    return true;
}
static void MagTickAction(void) {
    if (!ActionActive()) return;
    if (mag_animation_hurt > 0 || (mag_combat_enabled && mag_health <= 0)) {
        StopAction();
        return;
    }
    const MagActionDef* d = &mag_action_defs[mag_actions.active];
    ++mag_actions.ticks;
    int frame = mag_actions.ticks * d->fps / 60;
    // Degisken kare sureli klip: kare, yuklu animasyondaki surelerden.
    if (mag_player_pose.enabled && mag_player_pose.set >= 0 && mag_player_pose.set < mag_anim_set_count) {
        const MagAnimClip* c = &mag_anim_sets[mag_player_pose.set].clips[d->clip];
        if (c->defined && c->timed && c->count == d->frames) {
            f32 t = (f32)mag_actions.ticks / 60.0f;
            frame = t >= MagClipLength(c) ? d->frames : MagClipFrameAt(c, t);
        }
    }
    if (frame >= d->frames) {
        mag_actions.active = -1;
        mag_actions.done = true;
        StopClip();
        return;
    }
    mag_direction = mag_actions.direction;
    MagActionCues(mag_actions.frame, frame);
    mag_actions.frame = frame;
}
static void MagFootstep(int object, f32 x, f32 y);
static void MagFinishAnimationStep(void) {
    if (ActionActive()) {
        if (mag_animation_hurt > 0 || (mag_combat_enabled && mag_health <= 0)) {
            mag_actions.active = -1;
            mag_actions.events = 0;
            mag_player_pose.manual = false;
            mag_player_pose.queued = -1;
        } else {
            mag_player_pose.state = mag_action_defs[mag_actions.active].clip;
            mag_player_pose.frame = mag_actions.frame;
            mag_player_pose.direction = mag_actions.direction;
            mag_player_pose.time = (f32)mag_actions.ticks / 60.0f;
        }
    }
    // Ayak olayi (0 sol, 1 sag): ayak noktasinda zemin sesi ve ON_FOOTSTEP.
    uint64_t raised = MagObservePose(&mag_player_pose);
    if (mag_cue_hit_count)
        MagCueFire(PLAYER, &mag_player_pose, mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height,
                   mag_player.width, mag_player.height);
    if (raised & 3) {
        f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
        MagPosePoint(&mag_player_pose, MAG_POINT_FOOT, x, y, mag_player.width, mag_player.height, &x, &y);
        MagFootstep(PLAYER, x, y);
    }
    for (int i = 0; i < mag_prop_count; ++i)
        if (mag_enemies[i].defined) {
            raised = MagObservePose(&mag_enemies[i].pose);
            if (!mag_objects[i].active || mag_objects[i].hidden || (!(raised & 3) && !mag_cue_hit_count)) continue;
            const MagProp* p = &mag_props[i];
            mag_pose_native_scale = p->scale; // el noktasi cizilen boyda
            MagCueFire(mag_objects[i].handle, &mag_enemies[i].pose, p->x + p->w * 0.5f, p->y + p->d, p->w, p->height + p->d);
            mag_pose_native_scale = 1;
            if (!(raised & 3)) continue;
            f32 x = p->x + p->w * 0.5f, y = p->y + p->d;
            MagPosePoint(&mag_enemies[i].pose, MAG_POINT_FOOT, x, y, p->w, p->height + p->d, &x, &y);
            MagFootstep(mag_objects[i].handle, x, y);
        }
}
static bool MagValidateActions(const MagActionState* state, const MagActionDef* defs) {
    if (state->active < -1 || state->active >= MAG_ACTION_LIMIT || state->ticks < 0 || state->ticks > 3840 || state->frame < 0 ||
        state->frame > 63 || state->direction < 0 || state->direction > 3)
        return false;
    for (int i = 0; i < MAG_ACTION_LIMIT; ++i)
        if (defs[i].defined) {
            const MagActionDef* def = &defs[i];
            if (!memchr(def->file, 0, 256)) return false;
            MagActionDef expected;
            if (!MagParseAction(def->file, &expected) || memcmp(&expected, def, sizeof(expected))) return false;
            for (int c = 0; c < def->cues; ++c)
                if (!def->cue[c].kind && MagLoadSound(def->cue[c].sound) < 0) return false;
        }
    return state->active < 0 || (defs[state->active].defined && state->frame < defs[state->active].frames);
}

void MagActionView(bool enabled) {
    mag_action_view = enabled;
}
static void MagDrawActionView(void) {
    if (!mag_action_view) return;
    int id = ActionActive() ? mag_actions.active : 0;
    const MagActionDef* def = &mag_action_defs[id];
    if (!def->defined) return;
    f32 x = (f32)mag_view_w - 354.0f, y = 180;
    Rect(x, y, 338, 156, 0x15242D);
    char label[80];
    sprintf_s(label, sizeof(label), "ACTION %d / FRAME %d / %d", id, mag_actions.frame + 1, def->frames);
    Text(x + 10, y + 12, 0xE2DFD3, label);
    f32 cell = 310.0f / (f32)def->frames;
    for (int f = 0; f < def->frames; ++f)
        Rect(x + 12 + f * cell, y + 40, cell - 2, 12, f == mag_actions.frame && ActionActive() ? 0x76D9BD : 0x405768);
    for (int i = 0; i < def->cues; ++i) {
        const MagActionCue* cue = &def->cue[i];
        Rect(x + 12 + cue->frame * cell, y + 60 + cue->kind * 12.0f, cell - 2, 8,
             cue->kind == 0   ? 0x79AEE0
             : cue->kind == 1 ? 0xEA9378
                              : 0xD7CC81);
    }
    Text(x + 10, y + 100, 0x79AEE0, "SOUND / HIT / EVENT");
    Text(x + 10, y + 128, 0xB8C4CC, "F5 PAUSE  F7 STEP");
}
