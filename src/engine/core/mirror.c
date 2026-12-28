// Ayna ve su yansimasi (Eksikler 16; mirror.h). Cizim yalniz komut listesine: kirpma komutu (MAG_FRAME_CLIP) yansimayi camin
// icinde tutar, su yansimasi kaydedilen komutlarin ayak cizgisine gore dikey cevrilmesidir (sapka, efekt, golge ayni yoldan).
static f32 mag_mirror_done; // karede cizilen son derinlik (cizim yardimcisi; durum degil)
static const char* MagMirrorRecord(char** w, int n, MagMirrorDef* out) {
    const char* say = "mirror area [water] [player|all] [delay MS] [as @anim.x] [opacity 1..100] [tint RRGGBB PERCENT] [floor N]";
    MagMirrorDef m = {.opacity = -1, .floor_ = -1, .set = -1};
    if (n < 2 || strlen(w[1]) >= sizeof(m.area)) return say;
    strcpy_s(m.area, sizeof(m.area), w[1]);
    for (int k = 2; k < n; ++k) {
        const char* v = k + 1 < n ? w[k + 1] : "";
        if (!strcmp(w[k], "water"))
            m.water = true;
        else if (!strcmp(w[k], "player"))
            m.show = 1;
        else if (!strcmp(w[k], "all"))
            m.show = 2;
        else if (!strcmp(w[k], "delay")) {
            int ms;
            if (!MagProjectInt(v, 0, 2000, &ms)) return say;
            m.delay = (ms * 60 + 500) / 1000;
            ++k;
        } else if (!strcmp(w[k], "as")) {
            if (MagContentOrdinal(v, MAG_CONTENT_ANIMATION) < 0 || strlen(v) >= sizeof(m.as)) return say;
            strcpy_s(m.as, sizeof(m.as), v);
            ++k;
        } else if (!strcmp(w[k], "opacity")) {
            if (!MagProjectInt(v, 1, 100, &m.opacity)) return say;
            ++k;
        } else if (!strcmp(w[k], "floor")) {
            if (!MagProjectInt(v, 0, 2000, &m.floor_)) return say;
            ++k;
        } else if (!strcmp(w[k], "tint")) {
            char* end = NULL;
            m.color = (u32)strtoul(v, &end, 16);
            if (!v[0] || *end || m.color > 0xFFFFFF || k + 2 >= n || !MagProjectInt(w[k + 2], 0, 100, &m.dim)) return say;
            k += 2;
        } else
            return say;
    }
    if (m.opacity < 0) m.opacity = m.water ? 40 : 100;
    *out = m;
    return NULL;
}
static void MagMirrorTick(void) { // oyuncunun son halleri; aynasiz odada hic yazilmaz
    MagWhenLoad();
    if (!mag_when_cache.mirror_count || !mag_player.active) return;
    for (int i = 0; i < mag_when_cache.mirror_count; ++i) {
        MagMirrorDef* m = &mag_when_cache.mirrors[i];
        const char* file = m->as[0] ? MagContentPath(m->as, MAG_CONTENT_ANIMATION) : NULL;
        if (file && (m->set < 0 || m->set >= mag_anim_set_count || strcmp(mag_anim_sets[m->set].file, file)))
            m->set = MagLoadAnim(file);
    }
    MagMirrorTrail* t = &mag_mirror_trail;
    t->head = (t->head + 1) % MAG_MIRROR_STEPS;
    if (t->count < MAG_MIRROR_STEPS) ++t->count;
    const MagAnimPose* p = &mag_player_pose;
    t->step[t->head] = (MagMirrorStep){
        mag_player.x, mag_player.y, p->set, p->state, p->frame, p->variant, p->enabled ? p->direction : mag_direction, p->side};
}
static int MagMirrorTurn(int direction) { // on <-> arka; yanlar ayni
    static const int turned[8] = {3, 1, 2, 0, 6, 7, 4, 5};
    return direction >= 0 && direction < 8 ? turned[direction] : direction;
}
static void MagMirrorPose(MagAnimPose* pose, const MagMirrorDef* m) {
    if (!m->water) pose->direction = MagMirrorTurn(pose->direction);
    if (m->set < 0 || m->set >= mag_anim_set_count) return;
    const MagAnimSet *from = &mag_anim_sets[pose->set], *to = &mag_anim_sets[m->set]; // baskasinin yansimasi: ayni hareket
    int state = pose->state < MAG_ANIM_COUNT ? pose->state : MagAnimClipId(to, from->custom_names[pose->state - MAG_ANIM_COUNT]);
    if (state < 0 || !MagSetHasClip(to, state)) state = MAG_ANIM_IDLE;
    pose->set = m->set;
    pose->state = state;
    pose->variant = 0;
    pose->attach = 0;
    if (to->directions != 8 && pose->direction > 3) pose->direction = pose->direction == 4 || pose->direction == 6 ? 1 : 2;
    const int count = MagSetClip(to, state, 0)->count;
    pose->frame = count > 0 ? pose->frame % count : 0;
}
// Kaydedilen komutlari yatay bir cizgiye gore cevirir (ekran pikseli).
static void MagFrameFlip(int start, f32 line) {
    for (int i = start; i < mag_frame.count; ++i) {
        MagFrameCommand* c = &mag_frame.commands[i];
        if (c->kind == MAG_FRAME_RECT)
            c->y = 2 * line - c->y - c->h;
        else if (c->kind == MAG_FRAME_IMAGE) {
            c->kind = MAG_FRAME_IMAGE_X;
            c->px = c->py = 0;
            c->deg = 180;
            c->flip = 1;
            c->y = 2 * line - c->y;
        } else if (c->kind == MAG_FRAME_IMAGE_X) {
            c->deg = 180 - c->deg;
            c->flip = !c->flip;
            c->y = 2 * line - c->y;
        }
    }
}
static void MagMirrorPlayer(const MagMirrorDef* m, f32 base) {
    const MagMirrorTrail* t = &mag_mirror_trail;
    if (t->count < 1 || mag_kit.hidden || mag_cinema.ghost || mag_player.unreflected) return;
    const int back = m->delay < t->count ? m->delay : t->count - 1;
    const MagMirrorStep* s = &t->step[(t->head - back + MAG_MIRROR_STEPS) % MAG_MIRROR_STEPS];
    const f32 foot = s->y + mag_player.height;
    if (!m->water && foot < base) return; // aynanin arkasinda
    MagPlayer body = mag_player;
    MagAnimPose pose = mag_player_pose;
    const int facing = (int)mag_direction;
    mag_player.x = s->x;
    mag_player.y = m->water ? s->y : 2 * base - foot - mag_player.height;
    if (pose.enabled && s->set >= 0 && s->set < mag_anim_set_count && s->state >= 0) {
        mag_player_pose.set = s->set;
        mag_player_pose.state = s->state;
        mag_player_pose.frame = s->frame;
        mag_player_pose.variant = s->variant;
        mag_player_pose.direction = s->direction;
        mag_player_pose.side = s->side;
        MagMirrorPose(&mag_player_pose, m);
    }
    mag_direction = m->water ? s->direction & 3 : MagMirrorTurn(s->direction & 3);
    const int start = mag_frame.count;
    mag_image_palette = m->set >= 0 ? 0 : mag_player.palette;
    if (!MagDrawActorSprite()) MagRoomRect(mag_player.x, mag_player.y, mag_player.width, mag_player.height, mag_player.color);
    mag_image_palette = 0;
    mag_player = body;
    mag_player_pose = pose;
    mag_direction = facing;
    if (m->water) MagFrameFlip(start, (foot - MagRenderCameraY()) * MagCameraZoom());
}
static void MagMirrorObject(const MagMirrorDef* m, int i, f32 base) {
    const MagProp* p = &mag_props[i];
    const MagEnemy* e = &mag_enemies[i];
    const f32 s = p->scale;
    const bool body = e->defined && e->life <= 0; // olunce kutu sifirlanir
    const f32 cx = body ? p->x + 15 * s : p->x + p->w * 0.5f, foot = body ? p->y + 8 * s : p->y + p->d,
              at = m->water ? foot : 2 * base - foot, zoom = MagCameraZoom();
    if (!m->water && foot < base) return;
    const int start = mag_frame.count;
    mag_image_palette = p->palette;
    bool drawn = false;
    mag_pose_native_scale = s;
    if (e->defined && e->pose.enabled) {
        MagAnimPose pose = e->pose;
        if (!m->water) pose.direction = MagMirrorTurn(pose.direction);
        drawn = body ? MagDrawPose(&pose, cx, at, 30 * s, 40 * s) : MagDrawPose(&pose, cx, at, p->w, p->height + p->d);
    } else
        for (int k = 0; !drawn && k < mag_prop_anim_count; ++k) {
            const MagPropAnim* a = &mag_prop_anims[k];
            MagAnimPose pose;
            if (MagObjectIndex(a->object) != i || a->set < 0 || a->set >= mag_anim_set_count ||
                !MagPropAnimPose(k, i, MagPropSpeaker(), mag_sim_tick, &pose))
                continue;
            const MagAnimSet* set = &mag_anim_sets[a->set];
            const f32 size = mag_pixel_scale * s, k_ = set->scale ? (f32)set->scale / 100.0f : 1.0f;
            if (!m->water) pose.direction = MagMirrorTurn(pose.direction);
            drawn =
                MagDrawPose(&pose, cx, at, size * (f32)set->width * (30.0f / 32.0f) / k_, size * (f32)set->height / 1.2f / k_);
        }
    mag_pose_native_scale = 1;
    const MagImage* image = drawn || body ? NULL : MagImageAt(p->image);
    if (image) {
        const f32 k = mag_pixel_scale * s;
        mag_image_area = k < 0.999f;
        MagDrawImageTransformed(p->image, 0, 0, image->width, image->height, (f32)image->width * 0.5f, (f32)image->height,
                                (cx - MagRenderCameraX()) * zoom, (at - MagRenderCameraY()) * zoom, p->rotation, k * zoom,
                                k * zoom, p->flip != 0);
        mag_image_area = false;
    } else if (!drawn && !body)
        MagRoomRect(p->x, at - p->d - p->height, p->w, p->d + p->height,
                    e->defined ? MagEnemyColor(p->color, e->boss) : p->color);
    mag_image_palette = 0;
    if (m->water) MagFrameFlip(start, (foot - MagRenderCameraY()) * zoom);
}
// Camin yere degdigi cizgi (yansimanin ekseni) ve cizim derinligi: camin ustundeki cerceve gorselinden hemen sonra.
static f32 MagMirrorBase(const MagMirrorDef* m, const MagProp* a, f32* order) {
    const f32 cx = a->x + a->w * 0.5f, cy = a->y + a->d * 0.5f, bottom = a->y + a->d;
    f32 frame = bottom;
    for (int i = 0; i < mag_prop_count; ++i) {
        const MagProp* p = &mag_props[i];
        const MagImage* image = MagImageAt(p->image);
        if (!mag_objects[i].active || mag_objects[i].hidden || mag_objects[i].trigger || mag_enemies[i].defined || p->layer > 0 ||
            !image)
            continue;
        const f32 k = mag_pixel_scale * p->scale, foot = p->y + p->d, half = (f32)image->width * k * 0.5f;
        if (foot >= bottom - 1 && foot - (f32)image->height * k <= cy && fabsf(p->x + p->w * 0.5f - cx) <= half)
            frame = fmaxf(frame, foot);
    }
    *order = frame;
    if (m->floor_ >= 0) return bottom + (f32)m->floor_;
    return bottom <= mag_wall_top ? mag_wall_top : frame; // duvardaki ayna: eksen duvarin dibi
}
static void MagMirrorClip(f32 x, f32 y, f32 w, f32 h) {
    MagFrameCommand* c = MagFramePush(MAG_FRAME_CLIP);
    if (c) c->x = x, c->y = y, c->w = w, c->h = h;
}
static void MagMirrorDraw(const MagMirrorDef* m, const MagProp* a, f32 base) {
    const f32 zoom = MagCameraZoom(), x = floorf((a->x - MagRenderCameraX()) * zoom + 0.5f),
              y = floorf((a->y - MagRenderCameraY()) * zoom + 0.5f), w = floorf(a->w * zoom + 0.5f),
              h = floorf(a->d * zoom + 0.5f);
    if (x >= (f32)mag_view_w || y >= (f32)mag_view_h || x + w <= 0 || y + h <= 0) return;
    int list[48], count = 0;
    f32 foot[48];
    for (int i = -1; i < mag_prop_count && count < 48; ++i) { // -1: oyuncu; uzaktaki (yansimada arkadaki) once
        if (i < 0 && !mag_player.active) continue;
        if (i >= 0) {
            const MagObjectState* o = &mag_objects[i];
            if (m->show == 1 || !o->active || o->hidden || o->trigger || o->unreflected || mag_doors[i].active) continue;
            bool being = mag_enemies[i].defined;
            for (int k = 0; !being && k < mag_prop_anim_count; ++k) being = MagObjectIndex(mag_prop_anims[k].object) == i;
            if (!being && (m->show != 2 || mag_props[i].layer != 0)) continue;
        }
        const f32 f = i < 0 ? mag_player.y + mag_player.height : mag_props[i].y + mag_props[i].d;
        int at = count++;
        for (; at > 0 && (m->water ? foot[at - 1] > f : foot[at - 1] < f); --at) foot[at] = foot[at - 1], list[at] = list[at - 1];
        foot[at] = f;
        list[at] = i;
    }
    if (!count && !m->dim) return;
    MagMirrorClip(x, y, w, h);
    MagFrameOpacity((f32)m->opacity / 100.0f);
    for (int k = 0; k < count; ++k)
        if (list[k] < 0)
            MagMirrorPlayer(m, base);
        else
            MagMirrorObject(m, list[k], base);
    if (m->dim) {
        MagFrameOpacity((f32)m->dim / 100.0f);
        Rect(x, y, w, h, m->color);
    }
    MagFrameOpacity(1);
    MagMirrorClip(0, 0, -1, -1); // kirpma biter
}
static void MagMirrorsStage(f32 from, f32 to, bool water) {
    for (int i = 0; i < mag_when_cache.mirror_count; ++i) {
        const MagMirrorDef* m = &mag_when_cache.mirrors[i];
        const int area = MagObjectIndex(MagLayoutHandle(m->area));
        if (area < 0 || m->water != water) continue; // kosulu tutmayan (cekilmis) alan: ayna yok
        f32 order = 0;
        const f32 base = water ? 0 : MagMirrorBase(m, &mag_props[area], &order);
        if (water || (order >= from && order < to)) MagMirrorDraw(m, &mag_props[area], base);
    }
}
static void MagMirrorsBegin(void) {
    MagWhenLoad();
    mag_mirror_done = -1e30f;
    if (mag_when_cache.mirror_count) MagMirrorsStage(0, 0, true);
}
static void MagMirrorsUntil(f32 foot) {
    if (!mag_when_cache.mirror_count || foot <= mag_mirror_done) return;
    MagMirrorsStage(mag_mirror_done, foot, false);
    mag_mirror_done = foot;
}
