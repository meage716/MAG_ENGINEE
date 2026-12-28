// packages.c icinden birlestirilir; platformdan bagimsiz oda ve etkilesim paketi.
#include <string.h>
// MAG_PROP_LIMIT: capacity.h (project.mag 'capacity props N', 22.2b)
typedef struct {
    f32 x, y, w, d, height;
    u32 color;
    int image;
    f32 scale;
    int layer;
    f32 rotation;
    int flip;
    int palette; // PALETTE (28.4)
} MagProp; // layer: -1 arka, 0 normal, 1 on; rotation derece ve flip yalniz gorsel
static MagProp mag_props_fixed[MAG_PROP_DEFAULT];
static MagProp* mag_props = mag_props_fixed; // kapasite farkliysa arenadan (22.2b)
static int mag_prop_count;
static f32 mag_prop_height, mag_use_range;
static char mag_dialog[1024];
static bool mag_use_consumed, mag_modal_frame, mag_use_hint;
typedef struct {
    bool active;
    MagSide side;
    f32 offset;
    void (*target)(void);
    int room;
    int lock;
    int order; // oda dosyasindaki sirasi + 1 (kosulu ve kilidi bulunur; Eksikler 16)
} MagDoor; // lock: anahtar esyasi+1, 0 kilitsiz
static MagDoor mag_doors_fixed[MAG_PROP_DEFAULT];
static MagDoor* mag_doors = mag_doors_fixed;
static bool mag_travel_pending;
static MagSide mag_travel_side;
static f32 mag_travel_x, mag_travel_y, mag_travel_offset; // cikilan kapinin dunyadaki yeri ve duvarindaki yeri
static void (*mag_travel_from)(void);

#include "world_objects.c"

static void MagResetExploration(void) {
    MagResetObjects();
    MagResetLayout();
    MagResetCombatRoom();
    memset(mag_doors, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_doors));
    mag_prop_count = 0;
    mag_prop_height = 60;
    mag_use_range = 70;
    mag_dialog[0] = 0;
    mag_use_consumed = mag_modal_frame = mag_use_hint = false;
}
bool MagPropHeight(f32 height) {
    if (!isfinite(height) || height < 0 || height > 1000) return false;
    mag_prop_height = height;
    return true;
}
int Prop(f32 x, f32 y, f32 width, f32 depth) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(depth) || x < 0 || y < 0 || width <= 0 || depth <= 0 ||
        x + width > mag_world_w || y + depth > mag_world_h)
        return -1;
    int id = MagAllocateObject();
    if (id < 0) return -1;
    mag_props[id] = (MagProp){x, y, width, depth, mag_prop_height, mag_color, -1, 1};
    return mag_objects[id].handle;
}
bool PropSprite(int object, const char* file) {
    object = MagObjectIndex(object);
    if (object < 0 || object >= mag_prop_count) {
        strcpy_s(mag_image_error, sizeof(mag_image_error), "INVALID PROP ID");
        return false;
    }
    int image = MagLoadImage(file);
    if (image < 0) return false;
    mag_props[object].image = image;
    return true;
}
bool MagUseRange(f32 distance) {
    if (!isfinite(distance) || distance < 0 || distance > 1000) return false;
    mag_use_range = distance;
    return true;
}
bool Talking(void) {
    return mag_dialog[0] != 0 || TalkActive();
}
// speaker: karakter icerik sirasi ya da -1 (SayAs, presentation.c). Isaretler ({mood}, {shake} ...) dogrulanir.
static bool MagSayText(const char* text, int speaker) {
    if (text != NULL && speaker != MAG_SPEAKER_NOTE) mag_tale.look[0] = 0;
    if (text == NULL || !text[0] || Talking()) return false;
    size_t length = 0;
    while (length < sizeof(mag_dialog) && text[length]) ++length;
    if (length == sizeof(mag_dialog) || !MagPresentSayValid(text, speaker)) return false;
    memcpy(mag_dialog, text, length + 1);
    mag_present.say_speaker = speaker;
    mag_present.say_page = 0;
    mag_modal_frame = mag_use_consumed = true;
    MagFlowSaid(text, speaker);
    return true;
}
bool Say(const char* text) {
    return MagSayText(text, -1);
}
static bool MagTalkClick(void); // presentation.c
static void MagBeginExploration(void) {
    mag_use_hint = false;
    if (!mag_options[OPTION_RUN])
        mag_flow.run = 0;
    else if (MagActionPressed(INPUT_RUN) && !Talking() && !UIHasFocus())
        mag_flow.run = !mag_flow.run;
    mag_use_consumed = Talking();
    mag_modal_frame = mag_use_consumed || MagCinemaFreezes(); // ara sahne dunyayi durdurur (Eksikler 8)
    if (mag_dialog[0] && !UIHasFocus() && (MagTalkClick() || MagActionPressed(INPUT_USE) || MagKeyPressed(KEY_SPACE)))
        MagPresentSayInput(); // tamamla, sonraki sayfa ya da kapat
}
bool Interact(int object) {
    object = MagObjectIndex(object);
    if (object < 0 || mag_objects[object].hidden || mag_objects[object].trigger) return false;
    if (UIHasFocus() || !mag_player.active || !MagCombatCanWalk() || mag_modal_frame || mag_cutscene || object < 0 ||
        object >= mag_prop_count)
        return false;
    MagProp* p = &mag_props[object];
    f32 x = mag_player.x + mag_player.width * 0.5f;
    f32 y = mag_player.y + mag_player.height;
    f32 dx = x - Clamp(x, p->x, p->x + p->w), dy = y - Clamp(y, p->y, p->y + p->d);
    f32 range = mag_use_range * MagBodyScale();
    if (dx * dx + dy * dy > range * range) return false;
    mag_use_hint = true;
    if (!MagActionPressed(INPUT_USE) || mag_use_consumed) return false;
    mag_use_consumed = true;
    return true;
}
// Ayak kutusu genisligi karakter kadar, derinligi en fazla 8 piksel.
// Eksen taramasi ince engellerin yuksek hizda atlanmasini onler.
static void MagBodiesPush(f32 x, f32 y, f32 w, f32 d, f32 dx, f32 dy, bool air); // physics.c (27.7)
static f32 mag_dodge_time; // combat.c: atilma suresi
static void MagTickBodies(f32 dt);
// (*px, *py)'den itibaren yer degistirme; oyunu degistirmez. air: atilan oyuncu alcak engellerin ustunden gecer (obstacles.c).
static void MagSweepFeet(f32* px, f32* py, f32 dx, f32 dy, bool air) {
    f32 foot = mag_player.height * 0.2f, x = *px, y = *py;
    int block = air ? MAG_BLOCK_AIR : MAG_BLOCK_WALK;
    f32 next = Clamp(x + dx, mag_wall, (f32)mag_world_w - mag_wall - mag_player.width);
    for (int i = 0; i < mag_prop_count; ++i) {
        MagProp* p = &mag_props[i];
        if (!MagBlocksGroup(i, GROUP_ACTOR) || p->w <= 0 || p->d <= 0 || (air && mag_objects[i].low)) continue;
        if (y + mag_player.height <= p->y || y + mag_player.height - foot >= p->y + p->d) continue;
        if (dx > 0 && x + mag_player.width <= p->x && next + mag_player.width > p->x) next = p->x - mag_player.width;
        if (dx < 0 && x >= p->x + p->w && next < p->x + p->w) next = p->x + p->w;
    }
    next = MagTilesSweepX(x, next, mag_player.width, y + mag_player.height - foot, y + mag_player.height,
                          block); // tilemap (25.3a)
    next = MagPartitionSweepX(x, next, mag_player.width, y + mag_player.height - foot, y + mag_player.height,
                              block); // bolme duvari (25.4f)
    x = next;
    next = Clamp(y + dy, mag_wall_top, (f32)mag_world_h - mag_wall_bottom - mag_player.height);
    for (int i = 0; i < mag_prop_count; ++i) {
        MagProp* p = &mag_props[i];
        if (!MagBlocksGroup(i, GROUP_ACTOR) || p->w <= 0 || p->d <= 0 || (air && mag_objects[i].low)) continue;
        if (x + mag_player.width <= p->x || x >= p->x + p->w) continue;
        if (dy > 0 && y + mag_player.height <= p->y && next + mag_player.height > p->y) next = p->y - mag_player.height;
        if (dy < 0 && y + mag_player.height - foot >= p->y + p->d && next + mag_player.height - foot < p->y + p->d)
            next = p->y + p->d - mag_player.height + foot;
    }
    next = MagTilesSweepY(y, next, mag_player.height, foot, x, x + mag_player.width, block); // tilemap (25.3a)
    next = MagPartitionSweepY(y, next, mag_player.height, foot, x, x + mag_player.width, block); // bolme duvari (25.4f)
    *px = x;
    *py = next;
}
static void MagMoveFeet(f32 dx, f32 dy) {
    f32 foot = mag_player.height * 0.2f;
    f32 x = Clamp(mag_player.x, mag_wall, (f32)mag_world_w - mag_wall - mag_player.width);
    f32 y = Clamp(mag_player.y, mag_wall_top, (f32)mag_world_h - mag_wall_bottom - mag_player.height);
    bool air = mag_ground.air && mag_dodge_time > 0;
    MagBodiesPush(x, y + mag_player.height - foot, mag_player.width, foot, dx, dy, air); // itilebilir govdeler once ilerler
    MagSweepFeet(&x, &y, dx, dy, air);
    mag_player.x = x;
    mag_player.y = y;
}
static void MagDrawActorBody(void);
static int mag_cast_player[2]; // cast_shadows.c
static void MagCastDraw(int at);
static void MagDrawActor(void) {
    if (mag_kit.hidden || mag_cinema.ghost) return; // saklanan oyuncu cizilmez (21.6b); ara sahnede hide player
    mag_image_palette = mag_player.palette;
    mag_cast_player[0] = MagFrameCount();
    MagDrawActorBody();
    mag_cast_player[1] = MagFrameCount();
    mag_image_palette = 0;
}
static void MagDrawActorBody(void) {
    // Yumusak golge: duvar golgesi acik odada herkese, 'native' karakterde her odada; yoksa sert ayak cubugu.
    f32 center = mag_player.x + mag_player.width * 0.5f, feet = mag_player.y + mag_player.height;
    f32 shrink = MagFallShrink(); // cukura duserken kuculur, golgesi yok (Eksikler 4)
    if (shrink < 1) {
        mag_pose_shrink = shrink;
        if (!MagDrawActorSprite())
            MagRoomRect(center - mag_player.width * shrink * 0.5f, feet - mag_player.height * shrink, mag_player.width * shrink,
                        mag_player.height * shrink, mag_player.color);
        mag_pose_shrink = 1;
        return;
    }
    bool soft = MagDrawPoseShadow(&mag_player_pose, center, feet, 1);
    if (!soft && mag_wall > 0 && MagWallLookNow()->shading > 0) {
        MagDrawShadow(center, feet, mag_player.width);
        soft = true;
    }
    if (mag_direction == 3) MagDrawAttack();
    if (!soft) MagRoomRect(mag_player.x - 3, mag_player.y + mag_player.height - 5, mag_player.width + 6, 8, 0x11151C);
    MagDrawStretch(PLAYER, &mag_player_pose, center, feet, mag_player.width, mag_player.height, true); // uzayan silah
    bool blink = MagPlayerBlink(); // hasardan sonra yanip soner
    if (!blink && !MagDrawActorSprite()) {
        MagRoomRect(mag_player.x, mag_player.y, mag_player.width, mag_player.height, mag_player.color);
        MagRoomRect(mag_player.x + 4, mag_player.y + 4, fmaxf(1, mag_player.width - 8), 8, 0xE3C9AA);
    }
    MagDrawStretch(PLAYER, &mag_player_pose, center, feet, mag_player.width, mag_player.height, false);
    if (mag_direction != 3) MagDrawAttack();
}
static void MagEndExploration(f32 dt) {
    f32 before_x = mag_player.x, before_y = mag_player.y;
    if (mag_player.active && !mag_modal_frame && MagCombatCanWalk()) {
        f32 dx = 0, dy = 0;
        if (mag_player.walk) {
            dx = Clamp((f32)(MagActionDown(INPUT_RIGHT) - MagActionDown(INPUT_LEFT)) +
                           (UIHasFocus() ? 0 : Axis(KEY_LEFT, KEY_RIGHT)),
                       -1, 1);
            dy = Clamp((f32)(MagActionDown(INPUT_DOWN) - MagActionDown(INPUT_UP)) + (UIHasFocus() ? 0 : Axis(KEY_UP, KEY_DOWN)),
                       -1, 1);
        }
        int angle = 0;
        const int stick = MagStickPush(&angle);
        if ((dx || dy) && stick) { // kolun cubugu: serbest yon ve hiz (Eksikler 19)
            dx = cosf((f32)angle * 0.01745329f) * (f32)stick / 100.0f;
            dy = sinf((f32)angle * 0.01745329f) * (f32)stick / 100.0f;
        } else if (dx && dy) {
            dx *= 0.70710678f;
            dy *= 0.70710678f;
        }
        f32 speed = MagRunning() ? mag_player.run_speed : mag_player.walk_speed;
        speed *= MagMovePercent(PLAYER); // stat ve guclenme (Eksikler 6)
        if (MagTilesLadder(mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height - 1)) {
            dx = 0;
            speed *= 0.6f;
        } // merdiven: yalniz dikey, yavas (25.3b)
        MagMoveFeet(dx * speed * dt * MagBodyScale(), dy * speed * dt * MagBodyScale());
    }
    if (mag_cinema.asset)
        MagCinemaActors(); // sahnenin yuruttukleri; tetikler sahne bitince (atlayinca da ayni sonuc)
    else
        MagTilesStep(before_x, before_y); // tilemap tetikleri ve gizlenme hucresi (25.3a)
    f32 moved_x = mag_player.x - before_x, moved_y = mag_player.y - before_y;
    if ((moved_x || moved_y) && !mag_cinema.asset)
        mag_direction = fabsf(moved_y) >= fabsf(moved_x) ? (moved_y > 0 ? 0 : 3) : (moved_x > 0 ? 2 : 1);
    // Kosan oyuncu ses cikarir (ayar run_noise; saklanirken degil). 22.5a
    if (mag_atmos.run_noise > 0 && mag_player.active && !mag_kit.hidden && MagRunning() &&
        (mag_player.x != before_x || mag_player.y != before_y) && mag_atmos.noise_count < MAG_NOISES)
        (void)MagNoiseAt(mag_player.x + mag_player.width * 0.5f, mag_player.y + mag_player.height, mag_atmos.run_noise);
    MagTickObjects(dt);
    MagTickBodies(dt); // fizik (27.7)
    MagTickBreaks(dt);
    MagTickBehavior(dt);
    mag_atmos.noise_count = 0; // sesler bir davranis adiminda duyulur
    MagTickStats(dt); // guclenme sureleri, savrulma, yetenekler (Eksikler 6)
    MagTickCombat(dt);
    MagTickGround(dt); // cukur ve son guvenli yer (Eksikler 4)
    MagTickTriggers(dt);
    if (MagCombatSwinging())
        MagAnimate(0, 0, dt);
    else
        MagAnimate(mag_player.x - before_x, mag_player.y - before_y, dt);
    MagTickCharacterAnimations(dt, mag_player.x - before_x, mag_player.y - before_y);
    MagUpdateCamera();
}
// 2.5D cizim sirasi: once katman (arka, normal, on), katman icinde ayak cizgisi; esitlikte eski nesne once.
static void MagPropDrawOrder(int* order) {
    for (int i = 0; i < mag_prop_count; ++i) {
        int j = i;
        while (j > 0 && (mag_props[order[j - 1]].layer > mag_props[i].layer ||
                         (mag_props[order[j - 1]].layer == mag_props[i].layer &&
                          mag_props[order[j - 1]].y + mag_props[order[j - 1]].d > mag_props[i].y + mag_props[i].d))) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = i;
    }
}
// Konusan oyuncuya en yakin animasyonlu nesne; konusma yoksa -1.
static int MagPropSpeaker(void) {
    int speaker = -1;
    f32 best = 260.0f * 260.0f * mag_pixel_scale * mag_pixel_scale;
    if (Talking())
        for (int k = 0; k < mag_prop_anim_count; ++k) {
            int i = MagObjectIndex(mag_prop_anims[k].object);
            if (i < 0) continue;
            f32 dx = mag_props[i].x + mag_props[i].w * 0.5f - (mag_player.x + mag_player.width * 0.5f),
                dy = mag_props[i].y + mag_props[i].d - (mag_player.y + mag_player.height);
            if (dx * dx + dy * dy < best) {
                best = dx * dx + dy * dy;
                speaker = i;
            }
        }
    return speaker;
}
// Nesne animasyonunun (oda kaydi anim, sira k) verilen adimdaki durusu. Durumsuz: bekleme klibi adim sayacindan (nesneler
// ayni anda nefes almasin diye evre kaydirilir). Oyuncu konusurken ona en yakin nesne (speaker) talk klibini oynar ve
// oyuncuya doner. Klip yoksa false.
static bool MagPropAnimPose(int k, int index, int speaker, uint64_t tick, MagAnimPose* pose) {
    const MagPropAnim* a = &mag_prop_anims[k];
    const MagAnimSet* set = &mag_anim_sets[a->set];
    const MagProp* p = &mag_props[index];
    // Yon nesnenindir (oda kaydi ilk yonu verir; ara sahne, FACING ve yurume degistirir). Yuruyen nesne yurume klibini oynar.
    int state = MAG_ANIM_IDLE, dir = (int)mag_objects[index].direction;
    bool run = false;
    if (MagCineWalks(a->object, &run) || mag_objects[index].moving) {
        if (run && set->clips[MAG_ANIM_RUN].defined)
            state = MAG_ANIM_RUN;
        else if (set->clips[MAG_ANIM_WALK].defined)
            state = MAG_ANIM_WALK;
    }
    if (index == speaker) {
        f32 dx = mag_player.x + mag_player.width * 0.5f - (p->x + p->w * 0.5f),
            dy = mag_player.y + mag_player.height - (p->y + p->d);
        dir = fabsf(dx) > fabsf(dy) ? (dx < 0 ? 1 : 2) : (dy < 0 ? 3 : 0);
        if (set->clips[MAG_ANIM_TALK].defined) state = MAG_ANIM_TALK;
    }
    uint64_t start = 0;
    bool playing = false;
    for (int q = 0; q < mag_prop_play_count; ++q) // PlayAnimation (27.8a)
        if (mag_prop_plays[q].object == a->object && mag_prop_plays[q].start <= tick &&
            MagSetHasClip(set, mag_prop_plays[q].clip)) {
            state = mag_prop_plays[q].clip;
            start = mag_prop_plays[q].start;
            playing = true;
        }
    const MagAnimClip* clip = MagSetClip(set, state, 0);
    if (!clip->defined || clip->fps <= 0) return false;
    memset(pose, 0, sizeof(*pose));
    pose->enabled = true;
    pose->set = a->set;
    pose->state = state;
    pose->direction = dir;
    pose->side = dir == 1 || dir == 2 ? dir : 0;
    f32 length = MagClipLength(clip), phase = (f32)((unsigned)index * 2654435761u % 1000u) / 1000.0f;
    if (playing) { // oynayan klip baslangicindan: loop doner, once son karesinde kalir
        f32 t = (f32)(tick - start) / 60.0f;
        pose->time = clip->loop ? (length > 0 ? fmodf(t, length) : 0) : fminf(t, length);
    } else
        pose->time = length > 0 ? fmodf((f32)tick / 60.0f + phase * length, length) : 0;
    pose->frame = MagClipFrameAt(clip, pose->time);
    return true;
}
static bool MagDrawPropAnim(int index) {
    int speaker = MagPropSpeaker();
    for (int k = 0; k < mag_prop_anim_count; ++k) {
        const MagPropAnim* a = &mag_prop_anims[k];
        if (MagObjectIndex(a->object) != index || a->set < 0 || a->set >= mag_anim_set_count) continue;
        const MagProp* p = &mag_props[index];
        const MagAnimSet* set = &mag_anim_sets[a->set];
        f32 cx = p->x + p->w * 0.5f, feet = p->y + p->d;
        MagAnimPose pose;
        if (!MagPropAnimPose(k, index, speaker, mag_sim_tick, &pose)) return false;
        // Boy: nesnenin piksel olcegi (dunya pikseli / sanat pikseli); MagDrawPose'un kutu oranini geri cevirir.
        f32 s = mag_pixel_scale * p->scale, k_ = set->scale ? (f32)set->scale / 100.0f : 1.0f;
        if (p->layer == 0 && p->d > 2 && !MagDrawPoseShadow(&pose, cx, feet, p->scale)) MagDrawShadow(cx, feet, p->w);
        mag_pose_native_scale = p->scale; // 'native' animasyon: nesnenin olcegi
        bool drawn = MagDrawPose(&pose, cx, feet, s * (f32)set->width * (30.0f / 32.0f) / k_, s * (f32)set->height / 1.2f / k_);
        mag_pose_native_scale = 1;
        return drawn;
    }
    return false;
}
// Oyuncuyu orten nesne saydamlasir (ayar see_through N; Eksikler 18). Durum degil: ortme orani oyuncunun gorsel kutusundaki
// noktalarin kaci nesnenin dolu pikselinin arkasinda diye her karede hesaplanir; oyuncu arkasina gectikce yumusakca azalir.
static f32 MagSeeThrough(const MagProp* p, const MagImage* im, f32 scale) {
    if (!mag_ui_config.see_through || !mag_player.active || mag_kit.hidden || !im->pixels || p->rotation != 0) return 1;
    const f32 left = p->x + p->w * 0.5f - (f32)im->width * scale * 0.5f, top = p->y + p->d - (f32)im->height * scale;
    f32 body_w = mag_player.width, body_h = mag_player.height; // cizilen govde: carpisma kutusundan buyuk olabilir
    if (mag_player_pose.enabled && mag_anim_sets[mag_player_pose.set].tall) {
        const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
        f32 sx, sy;
        MagPoseScale(set, body_w, body_h, &sx, &sy);
        body_h = (f32)set->tall * sy;
        if (set->native && set->foot) body_w = (f32)set->foot * sx;
    }
    const f32 body_x = mag_player.x + (mag_player.width - body_w) * 0.5f, body_y = mag_player.y + mag_player.height - body_h;
    enum { COLUMNS = 5, ROWS = 9 };
    int covered = 0;
    for (int j = 0; j < ROWS; ++j)
        for (int i = 0; i < COLUMNS; ++i) {
            const f32 x = body_x + body_w * ((f32)i + 0.5f) / COLUMNS, y = body_y + body_h * ((f32)j + 0.5f) / ROWS;
            int px = (int)floorf((x - left) / scale);
            const int py = (int)floorf((y - top) / scale);
            if (px < 0 || py < 0 || px >= im->width || py >= im->height) continue;
            if (p->flip) px = im->width - 1 - px;
            covered += im->pixels[py * im->width + px] >> 24 >= 128;
        }
    const f32 part = Clamp((f32)covered / (COLUMNS * ROWS) * 2.5f, 0, 1); // %40'i ortulunce tam
    return 1 - part * (1 - (f32)mag_ui_config.see_through / 100.0f);
}
static void MagMarkBegin(int prop); // vision.c: nesnenin cizim komutlarinin araligi (isaretler, Eksikler 19)
static void MagMarkEnd(void);
static int mag_mark_from[MAG_PROP_MAX], mag_mark_to[MAG_PROP_MAX];
static void MagDrawExploration(void) {
    MagDrawTiles(false); // tilemap: nesnelerin altindaki katmanlar (25.3a)
    MagDrawWalls(); // stil, doku, duvar dibi kararmasi (walls.c, 25.4e)
    MagDrawMoveMarks(); // dusmanin hazirlanan saldirisi: yerdeki isaret (Eksikler 16)
    MagMirrorsBegin(); // su yansimalari zeminin ustunde (Eksikler 16)
    MagPartitionsBegin(); // bolme duvarlari nesnelerle ayak cizgisine gore (25.4f)
    MagSpotsBegin(); // bir kez oynayan efektler de (Eksikler 5)
    const int floor_end = MagFrameCount(); // golgeler buraya, nesnelerin altina girer
    memset(mag_mark_from, 0, sizeof(mag_mark_from[0]) * (size_t)mag_prop_count);
    memset(mag_mark_to, 0, sizeof(mag_mark_to[0]) * (size_t)mag_prop_count);
    mag_cast_player[0] = mag_cast_player[1] = 0;
    int order[MAG_PROP_MAX];
    MagPropDrawOrder(order);
    bool drawn = !mag_player.active;
    f32 player_foot = mag_player.y + mag_player.height;
    for (int i = 0; i < mag_prop_count; ++i) {
        mag_image_palette = 0;
        MagMarkEnd();
        if (!mag_objects[order[i]].active || mag_objects[order[i]].hidden) continue;
        MagProp shaken = mag_props[order[i]]; // vurulan kirilabilir nesne titrer (yalniz cizim)
        shaken.x += MagBreakShake(order[i]);
        const MagProp* p = &shaken;
        // Oyuncu normal katmandadir: arka katmanin ustunde, on katmanin altinda; normal katmanda ayak cizgisine gore.
        if (!drawn && (p->layer > 0 || (p->layer == 0 && mag_player.y + mag_player.height < p->y + p->d))) {
            MagPartitionsUntil(player_foot);
            MagSpotsUntil(player_foot);
            MagMirrorsUntil(player_foot);
            MagDrawActor();
            drawn = true;
        }
        if (p->layer >= 0) {
            f32 until = p->layer > 0 ? 1e30f : p->y + p->d;
            MagPartitionsUntil(until);
            MagSpotsUntil(until);
            MagMirrorsUntil(until);
        }
        mag_image_palette = p->palette; // nesnenin renkleri (28.4); sonraki nesnede ve dongu sonunda sifirlanir
        MagMarkBegin(order[i]);
        if (MagDrawEnemy(order[i])) continue;
        if (mag_doors[order[i]].active) {
            const MagImage* door_image = MagImageAt(p->image);
            if (door_image && door_image->width > 0 && door_image->height > 0) { // 25.7b: kapinin kendi gorseli
                f32 ox, oy, s, zoom = MagCameraZoom();
                MagDoorImageRect(mag_doors[order[i]].side == SIDE_LEFT || mag_doors[order[i]].side == SIDE_RIGHT, p->x, p->y,
                                 p->w, p->d, door_image->width, door_image->height, &ox, &oy, &s);
                MagDrawImageScaled(p->image, 0, 0, door_image->width, door_image->height, (ox - MagRenderCameraX()) * zoom,
                                   (oy - MagRenderCameraY()) * zoom, s * zoom, s * zoom);
                continue;
            }
            f32 dy = p->d > 80 ? p->d - 72 : 0; // yuksek on duvarda kapi duvarin dibinde (25.4e)
            MagRoomRect(p->x, p->y + dy, p->w, p->d - dy, 0x182128);
            MagRoomRect(p->x + 4, p->y + dy + 4, p->w - 8, p->d - dy - 8, 0x866C4F);
            MagRoomRect(p->x + p->w * 0.5f, p->y + dy + (p->d - dy) * 0.5f, 4, 4, 0xE2BB77);
            continue;
        }
        if (mag_prop_anim_count && MagDrawPropAnim(order[i])) continue;
        const MagImage* image = MagImageAt(p->image);
        if (image) {
            if (p->layer == 0 && p->d > 2)
                MagDrawShadow(p->x + p->w * 0.5f, p->y + p->d, p->w); // 3B hissi (duvar susu: ince ayak, golgesiz)
            f32 scale = mag_pixel_scale * p->scale, zoom = MagCameraZoom();
            const f32 seen = drawn && p->layer >= 0 && p->d > 2 ? MagSeeThrough(p, image, scale) : 1;
            if (seen < 1) MagFrameOpacity(seen);
            mag_image_area = scale < 0.999f; // kucultulmus nesne: cizgileri kopmasin
            if (p->rotation != 0 || p->flip) { // alt orta noktasi etrafinda doner/aynalanir
                MagDrawImageTransformed(p->image, 0, 0, image->width, image->height, image->width * 0.5f, (f32)image->height,
                                        (p->x + p->w * 0.5f - MagRenderCameraX()) * zoom,
                                        (p->y + p->d - MagRenderCameraY()) * zoom, p->rotation, scale * zoom, scale * zoom,
                                        p->flip != 0);
                mag_image_area = false;
                mag_frame_fade = 0;
                continue;
            }
            MagDrawImageScaled(p->image, 0, 0, image->width, image->height,
                               (p->x + p->w * 0.5f - image->width * scale * 0.5f - MagRenderCameraX()) * zoom,
                               (p->y + p->d - image->height * scale - MagRenderCameraY()) * zoom, scale * zoom, scale * zoom);
            mag_image_area = false;
            mag_frame_fade = 0;
            continue;
        }
        MagRoomRect(p->x, p->y - p->height, p->w, p->d + p->height, p->color);
        MagRoomRect(p->x, p->y - p->height, p->w, fminf(5, p->d + p->height), 0x98A49B);
    }
    mag_image_palette = 0;
    MagMarkEnd();
    if (!drawn) {
        MagPartitionsUntil(player_foot);
        MagSpotsUntil(player_foot);
        MagMirrorsUntil(player_foot);
        MagDrawActor();
    }
    MagCastDraw(floor_end); // isigin yere dusurdugu golgeler (Eksikler 19)
    MagPartitionsUntil(1e30f);
    MagSpotsUntil(1e30f);
    MagMirrorsUntil(1e30f);
    MagDrawBeams(); // iki nesne arasindaki isinlar (Eksikler 6)
    MagDrawTiles(true); // on plan katmanlari
    MagDrawWallsFront(); // on duvar yuksekligi (27.5g)
    if (mag_wall > 0) {
        f32 right = (mag_world_w - MagRenderCameraX()) * MagCameraZoom(),
            bottom = (mag_world_h - MagRenderCameraY()) * MagCameraZoom();
        Rect(right, 0, mag_view_w - right, (f32)mag_view_h, 0);
        Rect(0, bottom, (f32)mag_view_w, mag_view_h - bottom, 0);
    }
    MagDrawWorldView();
    if (MagRoomError()[0]) Text(40, 160, 0xF26B7A, MagRoomError());
    if (MagSpriteError()[0]) Text(40, 138, 0xF26B7A, MagSpriteError());
    if (MagAnimationError()[0]) Text(40, 182, 0xF26B7A, MagAnimationError());
    // Uyari (eksik durum klibi) oyun karesine yazilmaz: hata kanalinda ve editorun Sorunlar panelinde.
    f32 ix = 40, iy = 110, iw = 280, ih = 28;
    if (mag_use_hint && !Talking() && MagWindowRect(MAG_WIN_INSPECT, &ix, &iy, &iw, &ih)) { // pencere gorunumu (27.5g)
        char hint[MAG_TEXT_CUSTOM_BYTES + 32];
        (void)snprintf(hint, sizeof(hint), MagText(MSG_INSPECT), MagInputLabel(INPUT_USE));
        MagUiHitAdd(2, MAG_WIN_INSPECT, -1, -1, ix, iy, iw, ih);
        bool framed = mag_windows[MAG_WIN_INSPECT].color || mag_windows[MAG_WIN_INSPECT].image[0];
        if (framed) MagWindowFrame(MAG_WIN_INSPECT, ix, iy, iw, ih, 0x20272F);
        MagWindowText(MAG_WIN_INSPECT, MSG_INSPECT, framed ? ix + 12 : ix, framed ? iy + 8 : iy,
                      MagWindowInk(MAG_WIN_INSPECT, 0xE6CF98), hint);
    }
    MagPresentDrawSay(); // Say: kelimeyle sarar, sayfalar, daktilo ve portre (presentation.c)
}

// mag_scale_unchecked: oda dosyasindaki `set ad scale` (v2.c) komsuyla cakisma denetimi yapmaz; editor nesneleri ust
// uste koymaya izin verir, oda o yuzden yuklenemez olmasin. Calisirken Set(nesne, SCALE) denetler.
static bool mag_scale_unchecked;
bool MagPropScale(int object, f32 scale) {
    object = MagObjectIndex(object);
    if (object < 0 || object >= mag_prop_count || mag_doors[object].active || !isfinite(scale) || scale < 0.25f || scale > 8)
        return false;
    MagProp next = mag_props[object];
    f32 ratio = scale / next.scale, w = next.w * ratio, d = next.d * ratio;
    next.x += (next.w - w) * 0.5f;
    next.y += next.d - d;
    next.w = w;
    next.d = d;
    next.height *= ratio;
    next.scale = scale;
    if (mag_scale_unchecked) { // oda dosyasi: duvarin dibinde buyuyen nesne iceri kayar, oda acilir
        next.x = fmaxf(mag_wall, fminf(next.x, mag_world_w - mag_wall - w));
        next.y = fmaxf(mag_wall_top, fminf(next.y, mag_world_h - mag_wall_bottom - d));
    }
    if (next.x < mag_wall || next.y < mag_wall_top || next.x + w > mag_world_w - mag_wall ||
        next.y + d > mag_world_h - mag_wall_bottom)
        return false;
    if (!mag_scale_unchecked && !MagObjectFits(object, next.x, next.y, w, d)) return false;
    mag_props[object] = next;
    return true;
}
int MagDoorFn(MagSide side, f32 offset, void (*target)(void)) {
    if (!target || side < SIDE_LEFT || side > SIDE_BOTTOM || mag_wall <= 0 || !isfinite(offset)) return -1;
    f32 span = 120, half = span * 0.5f;
    bool vertical = side == SIDE_LEFT || side == SIDE_RIGHT; // yan duvardaki kapi: ust ve alt duvarlarin arasinda
    f32 edge = vertical ? (f32)mag_world_h : (f32)mag_world_w, low = vertical ? mag_wall_top : mag_wall,
        high = vertical ? mag_wall_bottom : mag_wall;
    if (offset - half < low || offset + half > edge - high) return -1;
    f32 x = 0, y = 0, w = mag_wall, d = span;
    if (vertical) {
        x = side == SIDE_LEFT ? 0 : mag_world_w - mag_wall;
        y = offset - half;
    } else {
        x = offset - half;
        y = side == SIDE_TOP ? 0 : mag_world_h - mag_wall_bottom;
        w = span;
        d = side == SIDE_TOP ? mag_wall_top : mag_wall_bottom;
    }
    int handle = Prop(x, y, w, d), id = MagObjectIndex(handle);
    if (id >= 0) {
        mag_doors[id] = (MagDoor){true, side, offset, target, 0};
        mag_props[id].height = 0;
    }
    return handle;
}
