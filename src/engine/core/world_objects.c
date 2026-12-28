// exploration.c icinden: fizik dizisine paralel, sabit kapasiteli nesne durumu.
#include <limits.h>
typedef struct {
    int handle;
    bool active, hidden, trigger, actor, moving, arrived, inside, entered, exited;
    MagGroup group;
    MagDirection direction;
    f32 speed, target_x, target_y, lifetime;
    bool low; // alcak engel (LOW, Eksikler 4): atilan oyuncu ustunden gecer, gorusu kesmez
    bool parked; // odadan cekilmis (PRESENT 0, oda "when"): active false, tutamaci ve ayarlari durur (Eksikler 16)
    bool returning; // PRESENT 1 istendi, oyuncu yerinden cekilince gelir
    bool unreflected; // REFLECTION 0: aynada ve suda yansimasi yok (Eksikler 16)
} MagObjectState; // yeni alan yalniz sona
static MagObjectState mag_objects_fixed[MAG_PROP_DEFAULT];
static MagObjectState* mag_objects = mag_objects_fixed; // kapasite (22.2b)
// Tutamac = nesil * MAG_HANDLE_STRIDE + yuva (27.3). Adim kapasiteden bagimsizdir. Nesil yuva basinadir ve surec boyunca
// geri gitmez (durum degil): yeniden baslatma, geri sarma ve oda degisimi eski kimligi diriltemez. Bir yuvada
// 131 070 nesneden sonra o yuva bir daha kullanilmaz (nesne kurulamaz, eski kimlik dirilmez).
enum { MAG_HANDLE_GEN_MAX = INT_MAX / MAG_HANDLE_STRIDE - 1 };
static unsigned int mag_object_gens[MAG_PROP_MAX];
static unsigned int mag_object_serial; // toplam olusturma sayaci (betik/anlati islemi geri alininca geri gider)
static bool mag_collision_groups[8][8], mag_world_view;
static bool MagCanAllocate(int count) {
    return count >= 0 && count <= MAG_PROP_LIMIT;
}
static int MagObjectIndex(int handle) {
    if (handle < 0) return -1;
    int slot = handle % MAG_HANDLE_STRIDE;
    if (slot >= MAG_PROP_LIMIT) return -1;
    return mag_objects[slot].active && mag_objects[slot].handle == handle ? slot : -1;
}
// Odadan cekilmis nesneyi de bulur: varlik denetimi, ozellikler ve temizlik.
static int MagObjectSlot(int handle) {
    if (handle < 0) return -1;
    const int slot = handle % MAG_HANDLE_STRIDE;
    if (slot >= MAG_PROP_LIMIT) return -1;
    return (mag_objects[slot].active || mag_objects[slot].parked) && mag_objects[slot].handle == handle ? slot : -1;
}
static void MagResetObjects(void) {
    memset(mag_objects, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_objects));
    memset(mag_props, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_props));
    for (int a = 0; a < 8; ++a)
        for (int b = 0; b < 8; ++b)
            mag_collision_groups[a][b] = a != GROUP_DECOR && b != GROUP_DECOR && a != GROUP_TRIGGER && b != GROUP_TRIGGER;
}
static int MagAllocateObject(void) {
    if (!MagCanAllocate(1)) return -1;
    int slot = 0;
    while (slot < mag_prop_count && (mag_objects[slot].active || mag_objects[slot].parked)) ++slot;
    if (slot == MAG_PROP_LIMIT) {
        MagCapacityFull("props", MAG_PROP_LIMIT);
        return -1;
    } // acik hata (22.2b)
    if (mag_object_gens[slot] >= (unsigned int)MAG_HANDLE_GEN_MAX) return -1; // eski kimligi diriltmek yerine reddeder
    if (slot == mag_prop_count) ++mag_prop_count;
    MagObjectState* o = &mag_objects[slot];
    MAG_CLEAR(*o);
    o->active = true;
    o->group = GROUP_WORLD;
    o->speed = 120;
    ++mag_object_serial;
    o->handle = (int)(++mag_object_gens[slot] * (unsigned int)MAG_HANDLE_STRIDE) + (int)slot;
    return slot;
}
static bool MagBlocksGroup(int slot, MagGroup group) {
    return mag_objects[slot].active && !mag_objects[slot].trigger && mag_collision_groups[mag_objects[slot].group][group] &&
           !(group == GROUP_ACTOR && MagPartyAt(slot)); // yoldas kimsenin yolunu kesmez (Eksikler 19)
}
static bool MagBlocksPlayer(int slot) { // nesne yururken oyuncuya carpar mi
    return mag_collision_groups[mag_objects[slot].group][GROUP_ACTOR] && !MagPartyAt(slot);
}
bool Exists(int object) {
    return MagObjectSlot(object) >= 0;
}
bool Remove(int object) {
    int id = MagObjectSlot(object);
    if (id < 0) return false;
    MagRemoveEnemy(id);
    MAG_CLEAR(mag_objects[id]);
    MAG_CLEAR(mag_props[id]);
    MAG_CLEAR(mag_doors[id]);
    return true;
}
bool MagHide(int object) {
    int id = MagObjectIndex(object);
    if (id < 0) return false;
    mag_objects[id].hidden = true;
    return true;
}
bool MagShow(int object) {
    int id = MagObjectIndex(object);
    if (id < 0 || mag_objects[id].trigger) return false;
    mag_objects[id].hidden = false;
    return true;
}
bool MagVisible(int object) {
    int id = MagObjectIndex(object);
    return id >= 0 && !mag_objects[id].hidden;
}
f32 MagObjectX(int object) {
    int id = MagObjectSlot(object);
    return id < 0 ? 0 : mag_props[id].x;
}
f32 MagObjectY(int object) {
    int id = MagObjectSlot(object);
    return id < 0 ? 0 : mag_props[id].y;
}
static bool MagObjectFits(int id, f32 x, f32 y, f32 w, f32 d) {
    if (!isfinite(x) || !isfinite(y) || x < mag_wall || y < mag_wall_top + (mag_objects[id].actor ? mag_props[id].height : 0) ||
        x + w > mag_world_w - mag_wall || y + d > mag_world_h - mag_wall_bottom)
        return false;
    if (mag_objects[id].trigger) return true;
    if (mag_objects[id].actor && MagTilesRect(x, y, w, d, MAG_BLOCK_ACTOR)) return false; // tilemap: gecilmez hucre (25.3a)
    if (mag_objects[id].actor && MagPartitionRect(x, y, w, d, MAG_BLOCK_ACTOR)) return false; // bolme duvari (25.4f)
    if (mag_objects[id].actor && MagPitRect(x, y, w, d)) return false; // cukur (Eksikler 4)
    MagGroup group = mag_objects[id].group;
    for (int i = 0; i < mag_prop_count; ++i)
        if (i != id && MagBlocksGroup(i, group) &&
            Overlap(x, y, w, d, mag_props[i].x, mag_props[i].y, mag_props[i].w, mag_props[i].d))
            return false;
    return !mag_player.active || !MagBlocksPlayer(id) ||
           !Overlap(x, y, w, d, mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                    mag_player.height * 0.2f);
}
bool Place(int object, f32 x, f32 y) {
    if (object == PLAYER) return isfinite(x) && isfinite(y) && Player(x, y);
    if (object == CAMERA) return MagCameraAt(x, y);
    int id = MagObjectSlot(object);
    if (id >= 0 && mag_objects[id].parked && isfinite(x) && isfinite(y)) { // odadan cekilmis: yalniz yeri yazilir
        mag_props[id].x = x;
        mag_props[id].y = y;
        return true;
    }
    if (id < 0 || mag_doors[id].active || !MagObjectFits(id, x, y, mag_props[id].w, mag_props[id].d)) return false;
    mag_props[id].x = x;
    mag_props[id].y = y;
    mag_objects[id].moving = mag_objects[id].arrived = false;
    return true;
}
bool MagFace(int object, MagDirection direction) {
    int id = MagObjectIndex(object);
    if (id < 0 || direction < FACE_DOWN || direction > FACE_UP) return false;
    mag_objects[id].direction = direction;
    return true;
}
MagDirection MagGetFacing(int object) {
    int id = MagObjectIndex(object);
    return id < 0 ? FACE_DOWN : mag_objects[id].direction;
}
bool MagMoveSpeed(int object, f32 speed) {
    int id = MagObjectIndex(object);
    if (id < 0 || !isfinite(speed) || speed <= 0 || speed > 10000) return false;
    mag_objects[id].speed = speed;
    return true;
}
bool MoveTo(int object, f32 x, f32 y) {
    int id = MagObjectIndex(object);
    if (id < 0 || mag_doors[id].active || mag_objects[id].trigger || mag_props[id].w <= 0 || !isfinite(x) || !isfinite(y) ||
        x < mag_wall || y < mag_wall_top + (mag_objects[id].actor ? mag_props[id].height : 0) ||
        x + mag_props[id].w > mag_world_w - mag_wall || y + mag_props[id].d > mag_world_h - mag_wall_bottom)
        return false;
    MagStopBehavior(object);
    MagObjectState* o = &mag_objects[id];
    o->target_x = x;
    o->target_y = y;
    o->arrived = mag_props[id].x == x && mag_props[id].y == y;
    o->moving = !o->arrived;
    return true;
}
bool Stop(int object) {
    if (object == CAMERA) {
        mag_camera_follow = false;
        return true;
    }
    int id = MagObjectIndex(object);
    if (id < 0) return false;
    MagStopBehavior(object);
    mag_objects[id].moving = mag_objects[id].arrived = false;
    return true;
}
bool MagMoving(int object) {
    int id = MagObjectIndex(object);
    return id >= 0 && mag_objects[id].moving;
}
bool Arrived(int object) {
    int id = MagObjectIndex(object);
    return id >= 0 && mag_objects[id].arrived;
}
bool MagLifetime(int object, f32 seconds) {
    int id = MagObjectIndex(object);
    if (id < 0 || !isfinite(seconds) || seconds < 0 || seconds > 86400) return false;
    mag_objects[id].lifetime = seconds;
    return true;
}
bool MagCollisionGroup(int object, MagGroup group) {
    int id = MagObjectIndex(object);
    if (id < 0 || group < GROUP_WORLD || group > GROUP_4 || (mag_objects[id].trigger && group != GROUP_TRIGGER)) return false;
    mag_objects[id].group = group;
    return true;
}
bool CollisionBetween(MagGroup a, MagGroup b, bool enabled) {
    if (a < GROUP_WORLD || a > GROUP_4 || b < GROUP_WORLD || b > GROUP_4 || a == GROUP_TRIGGER || b == GROUP_TRIGGER)
        return false;
    mag_collision_groups[a][b] = mag_collision_groups[b][a] = enabled;
    return true;
}
int Area(f32 x, f32 y, f32 width, f32 depth) {
    int handle = Prop(x, y, width, depth), id = MagObjectIndex(handle);
    if (id >= 0) {
        mag_objects[id].trigger = mag_objects[id].hidden = true;
        mag_objects[id].group = GROUP_TRIGGER;
        mag_props[id].height = 0;
    }
    return handle;
}
bool Entered(int trigger) {
    int id = MagObjectIndex(trigger);
    return id >= 0 && mag_objects[id].trigger && mag_objects[id].entered;
}
bool Inside(int trigger) {
    int id = MagObjectIndex(trigger);
    return id >= 0 && mag_objects[id].trigger && mag_objects[id].inside;
}
bool Exited(int trigger) {
    int id = MagObjectIndex(trigger);
    return id >= 0 && mag_objects[id].trigger && mag_objects[id].exited;
}
static bool MagBodyInside(const MagProp* area); // physics.c: govde alanin icinde (27.7)
static void MagTickTriggers(f32 dt) {
    for (int i = 0; i < mag_prop_count; ++i) {
        mag_objects[i].entered = mag_objects[i].exited = false;
    }
    if (dt <= 0 || mag_modal_frame || Talking() || MiniActive() || MagTransitioning() || mag_cinema.asset) return;
    for (int i = 0; i < mag_prop_count; ++i) {
        MagObjectState* o = &mag_objects[i];
        MagProp* p = &mag_props[i];
        if (!o->active || !o->trigger) continue;
        bool inside = (mag_player.active && Overlap(mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                                                    mag_player.height * 0.2f, p->x, p->y, p->w, p->d)) ||
                      MagBodyInside(p); // bir govde de alani doldurur (plaka)
        o->entered = inside && !o->inside;
        o->exited = !inside && o->inside;
        o->inside = inside;
    }
}
void MagWorldView(bool enabled) {
    mag_world_view = enabled;
}
static void MagWorldOutline(f32 x, f32 y, f32 w, f32 h, u32 color) {
    MagRoomRect(x, y, w, 1, color);
    MagRoomRect(x, y + h - 1, w, 1, color);
    MagRoomRect(x, y, 1, h, color);
    MagRoomRect(x + w - 1, y, 1, h, color);
}
static void MagDrawWorldView(void) {
    if (!mag_world_view) return;
    for (int i = 0; i < mag_prop_count; ++i) {
        MagObjectState* o = &mag_objects[i];
        MagProp* p = &mag_props[i];
        if (!o->active) continue;
        u32 color = o->trigger ? (o->inside ? 0x85E6A0 : 0xE6BE70) : o->hidden ? 0x787878 : 0x66CFE6;
        MagWorldOutline(p->x, p->y, p->w, p->d, color);
        if (o->moving) MagWorldOutline(o->target_x, o->target_y, p->w, p->d, 0xB29BF2);
        if (!o->trigger && !o->hidden && mag_player.active) {
            // Yuvarlatilmis dikdortgen: gercek Interact uzaklik siniri, 4 ceyrek yay.
            f32 range = mag_use_range * MagBodyScale();
            MagRoomRect(p->x, p->y - range, p->w, 1, 0x647654);
            MagRoomRect(p->x, p->y + p->d + range, p->w, 1, 0x647654);
            MagRoomRect(p->x - range, p->y, 1, p->d, 0x647654);
            MagRoomRect(p->x + p->w + range, p->y, 1, p->d, 0x647654);
            for (int k = 0; k < 64; ++k) {
                f32 angle = k * 0.09817477f, c = cosf(angle), s = sinf(angle);
                MagRoomRect((c < 0 ? p->x : p->x + p->w) + c * range, (s < 0 ? p->y : p->y + p->d) + s * range, 2, 2, 0x647654);
            }
        }
    }
    if (mag_player.active)
        MagWorldOutline(mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width, mag_player.height * 0.2f,
                        0xFFFFFF);
    Text(40, 206, 0x66CFE6, "DUNYA: MAVI KUTU / SARI BOLGE / MOR HEDEF / YESIL ERISIM");
}
