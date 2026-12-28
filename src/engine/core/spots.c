// Efekt ve kare sesi (Eksikler 5). Uc is:
//   Efekt: Effect("@anim.kivilcim", x, y, aci) efektin animasyonunu o noktada bir kez oynatir; EffectOn(nesne, ad, ms) nesneyle
//   gider (ms 0: bir kez; sersemleme yildizlari gibi suren efektte sure). Cizim durumsuz: kare, baslangic adimindan.
//   Kare kaydi: karakterin animasyonundaki 'cue <klip> <kare> sound/effect' o kare gorununce (kamci saklamasi, atilma tozu);
//   'hit sound/effect' karakterin vurusu tutunca hedefin ustunde.
//   Uzayan silah: 'stretch <klip> <parca gorseli> [tip gorsel]' klip oynarken el noktasindan nisan yonunde parca parca uzar;
//   Stretch(nesne, x, y, ms) ayni cizimi verilen hedefe yapar. Parcalar piksel boyuyla yan yana dizilir, son parca kirpilir.
#include "spots.h"
static const MagAnimSet* MagSpotSet(const MagSpot* s) {
    const char* file = s->anim > 0 ? MagContentFileAt(MAG_CONTENT_ANIMATION, s->anim - 1) : NULL;
    for (int i = 0; file && i < mag_anim_set_count; ++i) // cizimde de cagrilir: yuklenmis olan durum degistirmez
        if (!strcmp(file, mag_anim_sets[i].file)) return &mag_anim_sets[i];
    int set = file ? MagLoadAnim(file) : -1;
    mag_anim_warning[0] = 0; // efektte yurume klibi beklenmez
    return set >= 0 ? &mag_anim_sets[set] : NULL;
}
// Efektin gecen suresi, saniye; bittiyse eksi.
static f32 MagSpotAge(const MagSpot* s, const MagAnimSet* set) {
    f32 t = (f32)(mag_sim_tick - s->start) / 60.0f, length = MagClipLength(&set->clips[MAG_ANIM_IDLE]);
    if (s->ms > 0) return t * 1000.0f >= (f32)s->ms || length <= 0 ? -1 : fmodf(t, length);
    return t >= length ? -1 : t;
}
static bool MagSpotPut(MagSpot s) {
    if (!s.anim || !MagSpotSet(&s)) return MagLookFail("EFFECT: animation content (@anim.name) not found");
    if (!isfinite(s.x) || !isfinite(s.y) || fabsf(s.x) > 1.0e6f || fabsf(s.y) > 1.0e6f)
        return MagLookFail("EFFECT: finite position");
    if (mag_spot_count == MAG_SPOT_LIMIT) { // en eskisi yerini birakir: vurus hissi eksik kalmasin
        memmove(mag_spots, mag_spots + 1, (MAG_SPOT_LIMIT - 1) * sizeof(*mag_spots));
        --mag_spot_count;
    }
    s.start = mag_sim_tick;
    mag_spots[mag_spot_count++] = s;
    return true;
}
static bool MagSpotAdd(const char* animation, MagSpot s) {
    s.anim = MagContentOrdinal(animation, MAG_CONTENT_ANIMATION) + 1;
    return MagSpotPut(s);
}
static bool MagSpotFire(int animation, f32 x, f32 y, f32 base) {
    return MagSpotPut((MagSpot){.x = x, .y = y, .base = base, .anim = animation + 1});
}
bool Effect(const char* animation, f32 x, f32 y, int angle) {
    return MagSpotAdd(animation, (MagSpot){.x = x, .y = y, .base = y, .angle = (f32)(angle % 360)});
}
// Nesnenin ayak noktasi ve boyu (oyuncu dahil); yoksa false.
static bool MagSpotBody(int object, f32* x, f32* feet, f32* height) {
    if (object == PLAYER) {
        *x = mag_player.x + mag_player.width * 0.5f, *feet = mag_player.y + mag_player.height, *height = mag_player.height;
        return mag_player.active;
    }
    int id = MagObjectIndex(object);
    if (id < 0) return false;
    const MagProp* p = &mag_props[id];
    *x = p->x + p->w * 0.5f, *feet = p->y + p->d, *height = p->d + p->height;
    return mag_objects[id].active && !mag_objects[id].hidden;
}
bool EffectOn(int object, const char* animation, int milliseconds) {
    f32 x, feet, height;
    int id = object == PLAYER ? -1 : MagObjectIndex(object);
    if (milliseconds < 0 || milliseconds > 3600000) return MagLookFail("EFFECT ON: milliseconds 0..3600000");
    if (id >= 0 && mag_objects[id].active && mag_objects[id].hidden && !milliseconds) { // kirilan/gizlenen nesne: yerinde bir kez
        const MagProp* p = &mag_props[id];
        f32 foot = p->y + p->d;
        return MagSpotAdd(animation,
                          (MagSpot){.x = p->x + p->w * 0.5f, .y = foot - (p->d + p->height) * 0.5f, .base = foot + 0.5f});
    }
    if (!MagSpotBody(object, &x, &feet, &height)) return MagLookFail("EFFECT ON: object not found or hidden");
    return MagSpotAdd(animation, (MagSpot){.y = -height * 0.5f, .base = 0.5f, .object = object, .ms = milliseconds});
}
bool Stretch(int object, f32 x, f32 y, int milliseconds) {
    const MagAnimPose* pose = MagPoseOf(object);
    if (!pose || !mag_anim_sets[pose->set].stretch_count || !isfinite(x) || !isfinite(y) || milliseconds < 1 ||
        milliseconds > 60000)
        return MagLookFail("STRETCH: animation with a stretch record, finite target, milliseconds 1..60000");
    int k = 0;
    while (k < mag_reach_count && mag_reaches[k].object != object) ++k; // nesne basina bir tane
    if (k == MAG_REACH_LIMIT) return MagLookFail("STRETCH: 8 in use");
    if (k == mag_reach_count) ++mag_reach_count;
    mag_reaches[k] = (MagReach){mag_sim_tick, object, milliseconds, x, y};
    return true;
}
// Bitenler listeden cikar (kayit ve iz kucuk kalir).
static void MagTickPropCues(void);
static void MagTickSpots(void) {
    MagTickPropCues();
    int n = 0;
    for (int i = 0; i < mag_spot_count; ++i) {
        const MagAnimSet* set = MagSpotSet(&mag_spots[i]);
        f32 x, feet, height;
        if (set && MagSpotAge(&mag_spots[i], set) >= 0 &&
            (!mag_spots[i].object || MagSpotBody(mag_spots[i].object, &x, &feet, &height)))
            mag_spots[n++] = mag_spots[i];
    }
    if (n < mag_spot_count) memset(mag_spots + n, 0, (size_t)(mag_spot_count - n) * sizeof(*mag_spots));
    mag_spot_count = n;
    n = 0;
    for (int i = 0; i < mag_reach_count; ++i)
        if ((mag_sim_tick - mag_reaches[i].start) * 1000 < (uint64_t)mag_reaches[i].ms * 60 && MagPoseOf(mag_reaches[i].object))
            mag_reaches[n++] = mag_reaches[i];
    if (n < mag_reach_count) memset(mag_reaches + n, 0, (size_t)(mag_reach_count - n) * sizeof(*mag_reaches));
    mag_reach_count = n;
}
static void MagResetSpots(void) {
    memset(mag_spots, 0, sizeof(mag_spots));
    memset(mag_reaches, 0, sizeof(mag_reaches));
    mag_spot_count = mag_reach_count = 0;
}

// --- Kare kayitlari ----------------------------------------------------------------------------------------------------------
// Bakis yonunun acisi (0 sag, 90 asagi): 8 yon sirasi asagi, sol, sag, yukari, sol-asagi, sag-asagi, sol-yukari, sag-yukari.
static f32 MagViewAngle(int direction) {
    static const short angle[8] = {90, 180, 0, 270, 135, 45, 225, 315};
    return angle[direction & 7];
}
static void MagCuePlay(int object, const MagAnimCue* c, f32 x, f32 y, f32 base, f32 angle) {
    int sound = c->sound[0] ? MagContentOrdinal(c->sound, MAG_CONTENT_SOUND) : -1;
    if (sound >= 0) (void)(object == PLAYER ? Sound(sound) : SoundAt(sound, x, y));
    if (c->effect[0] && MagContentOrdinal(c->effect, MAG_CONTENT_ANIMATION) >= 0)
        (void)MagSpotAdd(c->effect, (MagSpot){.x = x, .y = y, .base = base, .angle = c->turn ? angle : 0});
}
// MagObservePose'un bu gozlemde yakaladigi kareler (mag_cue_hits): ses ve efekt karakterin o noktasinda.
static void MagCueFire(int object, const MagAnimPose* pose, f32 center, f32 feet, f32 width, f32 height) {
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    for (int i = 0; i < mag_cue_hit_count; ++i) {
        const MagAnimCue* c = &set->cues[mag_cue_hits[i]];
        f32 x = center, y = c->at == MAG_CUE_CENTER ? feet - height * 0.5f : feet;
        if (c->at == MAG_CUE_HAND) {
            y = feet - height * 0.5f; // el noktasi yoksa govdenin ortasi
            (void)MagPosePoint(pose, MAG_POINT_HAND, center, feet, width, height, &x, &y);
        }
        MagCuePlay(object, c, x, y, c->at == MAG_CUE_FEET ? feet - 0.5f : feet + 0.5f, MagViewAngle(MagPoseViewDir(set, pose)));
    }
}
// Nesne animasyonu (oda kaydi anim) durumsuz: bu adimin karesi bir onceki adimdan farkliysa o karenin kaydi oynar.
static void MagTickPropCues(void) {
    int speaker = mag_prop_anim_count ? MagPropSpeaker() : -1;
    for (int k = 0; k < mag_prop_anim_count; ++k) {
        const MagPropAnim* a = &mag_prop_anims[k];
        int id = MagObjectIndex(a->object);
        if (id < 0 || !mag_objects[id].active || mag_objects[id].hidden || a->set < 0 || a->set >= mag_anim_set_count) continue;
        const MagAnimSet* set = &mag_anim_sets[a->set];
        if (!set->cue_count) continue;
        MagAnimPose now, last = {0};
        bool fresh = !mag_sim_tick || !MagPropAnimPose(k, id, speaker, mag_sim_tick - 1, &last);
        if (!MagPropAnimPose(k, id, speaker, mag_sim_tick, &now)) continue;
        if (!fresh && last.state == now.state && last.frame == now.frame) continue;
        mag_cue_hit_count = 0;
        for (int i = 0; i < set->cue_count && mag_cue_hit_count < MAG_CUE_HITS; ++i)
            if (set->cues[i].clip == now.state && set->cues[i].frame == now.frame) mag_cue_hits[mag_cue_hit_count++] = i;
        const MagProp* p = &mag_props[id];
        MagCueFire(a->object, &now, p->x + p->w * 0.5f, p->y + p->d, p->w, p->d + p->height);
    }
    mag_cue_hit_count = 0;
}
// Vurus tuttu: vuranin 'hit' kaydi hedefin ustunde (govdenin ortasi, vurus yonune donuk).
static void MagHitMark(const MagAnimPose* pose, int object, f32 fx, f32 fy) {
    f32 x, feet, height;
    if (!pose->enabled || pose->set < 0 || (!fx && !fy)) return;
    const MagAnimCue* c = &mag_anim_sets[pose->set].hit;
    if ((!c->sound[0] && !c->effect[0]) || !MagSpotBody(object, &x, &feet, &height)) return;
    MagCuePlay(object, c, x, feet - height * 0.5f, feet + 0.5f, atan2f(fy, fx) * 57.2957795f);
}

// --- Cizim -------------------------------------------------------------------------------------------------------------------
static int mag_spot_order[MAG_SPOT_LIMIT], mag_spot_next; // yalniz cizim sirasinda
static f32 MagSpotBase(const MagSpot* s) {
    f32 x, feet, height;
    return s->object && MagSpotBody(s->object, &x, &feet, &height) ? feet + s->base : s->base;
}
static void MagSpotsBegin(void) {
    mag_spot_next = 0;
    for (int i = 0; i < mag_spot_count; ++i) {
        int j = i;
        for (; j > 0 && MagSpotBase(&mag_spots[mag_spot_order[j - 1]]) > MagSpotBase(&mag_spots[i]); --j)
            mag_spot_order[j] = mag_spot_order[j - 1];
        mag_spot_order[j] = i;
    }
}
// Efektin bir ani ekran noktasinda; scale: karenin ekran buyutmesi (motor ve animator sahnesi ortak).
static void MagDrawSpotFrame(const MagAnimSet* set, int image, f32 age, f32 angle, f32 x, f32 y, f32 scale, bool area) {
    // Yonlu efekt (4/8 satir) acinin satirini cizer, tek satirli efekt aciyla doner.
    const MagAnimClip* clip = &set->clips[MAG_ANIM_IDLE];
    angle = fmodf(angle + 360.0f, 360.0f);
    static const unsigned char rows8[8] = {2, 5, 0, 4, 1, 6, 3, 7}, rows4[4] = {2, 0, 1, 3};
    int frame = MagClipFrameAt(clip, age), rows = MagClipRows(set, clip);
    int look = rows == 8     ? rows8[(int)floorf(angle / 45.0f + 0.5f) & 7]
               : rows == 4   ? rows4[(int)floorf(angle / 90.0f + 0.5f) & 3]
               : set->facing ? set->facing
                             : 2;
    int row = rows == 1 ? clip->row : MagClipRow(set, clip, look);
    if (rows != 1) angle = 0;
    const MagAnimPoint* pivot =
        MagAnimPointAt(set, MAG_POINT_PIVOT, MAG_ANIM_IDLE, rows == 1 ? (set->facing ? set->facing : 2) : look, frame);
    f32 px = pivot ? (f32)pivot->x : (f32)set->width * 0.5f, py = pivot ? (f32)pivot->y : (f32)set->height * 0.5f;
    if (scale > 64 || scale <= 0) return;
    mag_image_area = area;
    MagDrawImageTransformed(image, (clip->column + frame) * set->width, row * set->height, set->width, set->height, px, py, x, y,
                            angle, scale, scale, false);
    mag_image_area = false;
}
static void MagDrawSpot(const MagSpot* s) {
    const MagAnimSet* set = MagSpotSet(s);
    f32 age = set ? MagSpotAge(s, set) : -1, x = 0, feet = 0, height;
    if (age < 0 || (s->object && !MagSpotBody(s->object, &x, &feet, &height))) return;
    f32 scale = (f32)mag_pixel_scale * (set->scale ? (f32)set->scale / 100.0f : 1.0f), zoom = MagCameraZoom();
    MagDrawSpotFrame(set, set->image, age, s->angle, (x + s->x - MagRenderCameraX()) * zoom,
                     (feet + s->y - MagRenderCameraY()) * zoom, scale * zoom, scale < 0.999f);
}
static void MagSpotsUntil(f32 foot) {
    while (mag_spot_next < mag_spot_count && MagSpotBase(&mag_spots[mag_spot_order[mag_spot_next]]) <= foot)
        MagDrawSpot(&mag_spots[mag_spot_order[mag_spot_next++]]);
}
// Uzama orani: cikis, bekleme, donus (ms). Zaman eksi ya da bitmisse 0.
static f32 MagStretchAmount(f32 time, f32 total, int out, int back) {
    if (time < 0 || time >= total) return 0;
    f32 a = out > 0 ? time * 1000.0f / (f32)out : 1, b = back > 0 ? (total - time) * 1000.0f / (f32)back : 1;
    return Clamp(fminf(a, b), 0, 1);
}
// Ekran noktalari ve ekran buyutmesiyle (motor ve animator sahnesi ortak).
static void MagDrawStretchAt(const MagAnimStretch* st, f32 x, f32 y, f32 tx, f32 ty, f32 amount, f32 scale, bool area) {
    int part = st->image, tip = st->tip_image;
    const MagImage *body = MagImageAt(part), *end = st->tip[0] ? MagImageAt(tip) : NULL;
    f32 dx = tx - x, dy = ty - y, length = sqrtf(dx * dx + dy * dy) * amount;
    if (!body || length < 1 || scale > 64 || scale <= 0) return;
    f32 angle = atan2f(dy, dx), cs = cosf(angle), sn = sinf(angle), degrees = angle * 57.2957795f, at = 0,
        tail = end ? fminf(length, (f32)end->width * scale) : 0, step = (f32)body->width * scale;
    mag_image_area = area;
    for (int k = 0; k < 256 && at < length - tail - 0.01f; ++k, at += step) {
        int w = (int)ceilf(fminf(step, length - tail - at) / scale); // son parca kirpilir
        if (w < 1) break;
        MagDrawImageTransformed(part, 0, 0, w > body->width ? body->width : w, body->height, 0, (f32)body->height * 0.5f,
                                x + cs * at, y + sn * at, degrees, scale, scale, false);
    }
    if (end) // uc hep hedefin ucunda
        MagDrawImageTransformed(tip, 0, 0, end->width, end->height, (f32)end->width, (f32)end->height * 0.5f, x + cs * length,
                                y + sn * length, degrees, scale, scale, false);
    mag_image_area = false;
}
static void MagDrawStretchLine(const MagAnimStretch* st, f32 x, f32 y, f32 tx, f32 ty, f32 amount, f32 scale) {
    f32 zoom = MagCameraZoom(), cx = MagRenderCameraX(), cy = MagRenderCameraY();
    mag_frame_ghost = true; // uzayan silah golge dusurmez
    MagDrawStretchAt(st, (x - cx) * zoom, (y - cy) * zoom, (tx - cx) * zoom, (ty - cy) * zoom, amount, scale * zoom,
                     scale < 0.999f);
    mag_frame_ghost = false;
}
// Klip oynarken uzama orani: 'from'..'to' kareleri arasinda.
static f32 MagStretchClipAmount(const MagAnimClip* clip, const MagAnimStretch* st, f32 time) {
    f32 from = 0, to = 0;
    for (int f = 0; f < clip->count; ++f) {
        f32 ms = MagClipFrameTime(clip, f);
        if (f < st->from) from += ms;
        if (st->to < 0 || f <= st->to) to += ms;
    }
    return MagStretchAmount(time - from, to - from, st->out, st->back);
}
// Klibe bagli uzamanin hedefi: dizi vurusunda nisan ve menzil, degilse bakilan yon.
static void MagStretchAim(int object, const MagAnimSet* set, const MagAnimPose* pose, const MagAnimStretch* st, f32 body, f32* dx,
                          f32* dy) {
    f32 angle = MagViewAngle(MagPoseViewDir(set, pose)) * 0.0174532925f, reach = st->reach > 0 ? (f32)st->reach * body : 0;
    *dx = cosf(angle), *dy = sinf(angle);
    if (object == PLAYER && MagMeleeClipRunning() && (mag_melee.dir_x || mag_melee.dir_y))
        *dx = mag_melee.dir_x, *dy = mag_melee.dir_y;
    for (int i = 0; !reach && i < set->combo_count; ++i)
        if (set->combo[i].clip == st->clip)
            reach = MagComboReach(set, &set->combo[i], pose->direction, body) * (object == PLAYER ? MagReachFactor(PLAYER) : 1);
    if (!reach) reach = 160 * body;
    *dx *= reach, *dy *= reach;
}
// Karakterin cizimiyle birlikte: yukari bakarken govdenin arkasinda.
static void MagDrawStretch(int object, const MagAnimPose* pose, f32 center, f32 feet, f32 width, f32 height, bool behind) {
    if (!pose->enabled || pose->state < 0 || !mag_anim_sets[pose->set].stretch_count) return;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    int view = MagPoseViewDir(set, pose);
    if ((view == 3 || view == 6 || view == 7) != behind) return;
    f32 x = center, y = feet - height * 0.5f, sx, sy;
    (void)MagPosePoint(pose, MAG_POINT_HAND, center, feet, width, height, &x, &y);
    MagPoseScale(set, width, height, &sx, &sy);
    for (int i = 0; i < mag_reach_count; ++i)
        if (mag_reaches[i].object == object) {
            const MagReach* r = &mag_reaches[i];
            const MagAnimStretch* st = &set->stretch[0];
            f32 amount = MagStretchAmount((f32)(mag_sim_tick - r->start) / 60.0f, (f32)r->ms / 1000.0f, st->out, st->back);
            MagDrawStretchLine(st, x, y, r->x, r->y, amount, sx);
            return;
        }
    const MagAnimClip* clip = MagPoseClip(pose);
    for (int i = 0; i < set->stretch_count; ++i) {
        const MagAnimStretch* st = &set->stretch[i];
        if (st->clip != pose->state) continue;
        f32 dx, dy;
        MagStretchAim(object, set, pose, st, object == PLAYER ? MagBodyScale() : 1, &dx, &dy);
        MagDrawStretchLine(st, x, y, x + dx, y + dy, MagStretchClipAmount(clip, st, pose->time), sx);
    }
}
