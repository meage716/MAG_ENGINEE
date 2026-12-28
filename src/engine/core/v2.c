// API v2: olaylar (EVENT/On/Self), veri odalari (Room/Here/Go/Door), Find/Area/Spawn,
// esya etkileri, gorev/mini oyun/ses/animasyon kisayollari, Expect/Watch ve State.
// game_api.c sonunda birlestirilir; butun paket durumuna erisir.

// ---------------------------------------------------------------------------
// Olay kayit defteri: EVENT(Ad) program baslarken buraya yazar. Surec boyunca kalir,
// RestartGame veya kayit yukleme sifirlamaz; kayit dosyasi fonksiyonu adiyla bulur.
// ---------------------------------------------------------------------------
static char mag_event_error[160];
static bool MagEventFail(const char* text) {
    strcpy_s(mag_event_error, sizeof(mag_event_error), text);
    return false;
}
const char* MagEventError(void) {
    return mag_event_error;
}

int Self(void) {
    return mag_event_self;
}

static void (*MagEventByName(const char* name))(void) {
    if (!name || !name[0]) return NULL;
    for (int i = 0; i < mag_event_def_count; ++i)
        if (!strcmp(mag_event_defs[i].name, name)) return mag_event_defs[i].action;
    return NULL;
}

// ---------------------------------------------------------------------------
// Baglantilar: On(nesne, OLAY, fonksiyon). Oda nesnelerine bagli olanlar oda degisince
// silinir; PLAYER, GAME ve oda tutamaclarina bagli olanlar kalir.
// Her baglanti izledigi degerin onceki halini tutar; olay yalniz degisim aninda calisir.
// ---------------------------------------------------------------------------
static void MagResetBindings(bool keep_global) {
    int kept = 0;
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding b = mag_bindings[i];
        if (keep_global && b.active && b.object < 0) mag_bindings[kept++] = b;
    }
    for (int i = kept; i < MAG_BINDING_LIMIT; ++i) MAG_CLEAR(mag_bindings[i]);
    mag_binding_count = kept;
}
static bool MagRoomHandle(int handle) {
    int ordinal = MAG_ROOM_BASE - handle;
    return handle <= MAG_ROOM_BASE && ordinal < MAG_CONTENT_LIMIT && MagContentFileAt(MAG_CONTENT_ROOM, ordinal) != NULL;
}
static bool MagBindable(int object) {
    return object == PLAYER || object == GAME || MagRoomHandle(object) || MagObjectSlot(object) >= 0;
}
static int MagMiniOf(int object) {
    for (int i = 0; i < mag_binding_count; ++i)
        if (mag_bindings[i].active && mag_bindings[i].builtin == 1 && mag_bindings[i].object == object)
            return mag_bindings[i].arg;
    return -1;
}
static i64 MagEventMetric(const MagBinding* b) {
    int id = b->object >= 0 ? MagObjectIndex(b->object) : -1;
    switch (b->kind) {
    case ON_ENTER:
    case ON_EXIT: return id >= 0 && mag_objects[id].trigger && mag_objects[id].inside ? 1 : 0;
    case ON_ARRIVE: return id >= 0 && mag_objects[id].arrived ? 1 : 0;
    case ON_HURT:
        if (b->object == PLAYER) return mag_health;
        if (id >= 0 && !mag_enemies[id].defined) { // kirilabilir nesne (Eksikler 4)
            int k = MagBreakIndex(b->object);
            return k >= 0 ? mag_breaks[k].life : 0;
        }
        return id >= 0 && MagEnemyValid(id) ? mag_enemies[id].life : 0;
    case ON_DEATH:
        if (b->object == PLAYER) return mag_combat_enabled && mag_health <= 0 ? 1 : 0;
        if (id >= 0 && !mag_enemies[id].defined) {
            int k = MagBreakIndex(b->object);
            return k >= 0 && !mag_breaks[k].life ? 1 : 0;
        }
        return id < 0 || (MagEnemyValid(id) && mag_enemies[id].life <= 0) ? 1 : 0;
    case ON_HIT: return b->object == PLAYER ? mag_hero.hits : id >= 0 && MagEnemyValid(id) ? mag_enemies[id].hits : 0;
    case ON_SURRENDER: return id >= 0 && MagEnemyValid(id) && mag_enemies[id].surrendered ? 1 : 0;
    case ON_PHASE: return MagEnemyPhase(b->object);
    case ON_DONE:
    case ON_FAIL:
    case ON_CANCEL: { // mini oyun sonucu: 1 kazanildi, 2 kaybedildi, 3 vazgecildi
        int mini = MagMiniOf(b->object);
        return mini >= 0 && MagMiniValid(mini) &&
                       mag_minis[mini].result == (b->kind == ON_DONE   ? 1
                                                  : b->kind == ON_FAIL ? 2
                                                                       : 3)
                   ? 1
                   : 0;
    }
    default: return 0;
    }
}
static bool MagFires(const MagBinding* b, i64 now) {
    switch (b->kind) {
    case ON_ENTER:
    case ON_ARRIVE:
    case ON_DEATH:
    case ON_DONE:
    case ON_FAIL:
    case ON_CANCEL:
    case ON_SURRENDER: return !b->last && now;
    case ON_HIT: return now > b->last;
    case ON_PHASE: return now > b->last && b->last > 0; // 0: boss henuz evresini almadi
    case ON_EXIT: return b->last && !now;
    case ON_HURT: return now < b->last;
    default: return false;
    }
}
static bool MagBindingAdd(int object, int kind, int builtin, int arg, int script, void (*action)(void)) {
    if (kind < ON_USE || kind > ON_PHASE) return MagEventFail("ON: UNKNOWN EVENT");
    if (!MagBindable(object)) return MagEventFail("ON: OBJECT DOES NOT EXIST");
    if (builtin == 0 && !action && script < 0) return MagEventFail("ON: NULL EVENT FUNCTION");
    // Ayni nesne+olay+fonksiyon ikinci kez baglanmaz; yeni fonksiyon eskisinin yerini alir.
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding* b = &mag_bindings[i];
        if (b->active && b->object == object && b->kind == kind && b->builtin == builtin) {
            b->arg = arg;
            b->script = script;
            b->action = action;
            b->last = MagEventMetric(b);
            return true;
        }
    }
    int slot = 0;
    while (slot < mag_binding_count && mag_bindings[slot].active) ++slot;
    if (slot == MAG_BINDING_LIMIT) return MagEventFail("ON: BINDING CAPACITY 512");
    if (slot == mag_binding_count) ++mag_binding_count;
    MagBinding* b = &mag_bindings[slot];
    *b = (MagBinding){true, object, kind, builtin, arg, 0, script, 0, action};
    b->last = MagEventMetric(b);
    return true;
}
static void MagBindingsRefresh(int object) { // odaya donen nesne: yokken degisenler olay calistirmaz
    for (int i = 0; i < mag_binding_count; ++i)
        if (mag_bindings[i].active && mag_bindings[i].object == object && mag_bindings[i].kind != ON_USE)
            mag_bindings[i].last = MagEventMetric(&mag_bindings[i]);
}
bool On(int object, int kind, void (*action)(void)) {
    if (!action) return MagEventFail("ON: NULL EVENT FUNCTION");
    return MagBindingAdd(object, kind, 0, 0, -1, action);
}
static bool MagScriptCall(int function);
// Editor ve botlar (Eksikler 13): calisan olay (nesne, ON_...). Oyunda NULL; oyunu degistirmez.
static void (*mag_event_hook)(int object, int kind);
static void MagRunBinding(MagBinding* b) {
    if (mag_event_hook) mag_event_hook(b->object, b->kind);
    int previous = mag_event_self;
    mag_event_self = b->object;
    if (b->action)
        b->action();
    else if (b->script >= 0)
        (void)MagScriptCall(b->script);
    mag_event_self = previous;
}
static bool MagHasUse(int object) {
    for (int i = 0; i < mag_binding_count; ++i)
        if (mag_bindings[i].active && mag_bindings[i].kind == ON_USE && mag_bindings[i].object == object) return true;
    return false;
}
static bool MagTravelDoor(int door, bool check_range);
// Kilitli kapi (oda verisinde lock @item.x): anahtar yoksa MSG_DOOR_LOCKED yazar; kullanim olayi da calismaz.
// Kosullu kapi (when GAME.gece): kosul tutmazken kapalidir (Eksikler 16).
static bool MagDoorShut(int id, bool say) {
    if (id < 0 || id >= mag_prop_count || !mag_doors[id].active) return false;
    if (mag_boss_arena.engaged) { // boss dovusu suruyor
        if (say) (void)Say(MagText(MSG_DOOR_ARENA));
        return true;
    }
    if (!MagDoorOpenNow(mag_doors[id].order)) {
        if (say) (void)Say(MagText(MSG_DOOR_CLOSED));
        return true;
    }
    if (!mag_doors[id].lock || ItemCount(mag_doors[id].lock - 1) > 0) return false;
    char text[MAG_TEXT_CUSTOM_BYTES + 32];
    (void)snprintf(text, sizeof(text), MagText(MSG_DOOR_LOCKED), MagItemText(mag_doors[id].lock - 1, false));
    if (say) (void)Say(text);
    return true;
}
static bool MagDoorLocked(int handle) {
    return MagDoorShut(MagObjectIndex(handle), true);
}
// Game'den hemen once: once kullanim (girdi), sonra durum degisimleri.
static void MagDispatchEvents(void) {
    int count = mag_binding_count;
    for (int i = 0; i < count; ++i) {
        MagBinding* b = &mag_bindings[i];
        if (!b->active) continue;
        if (b->kind == ON_USE) {
            if (b->object < 0 || !Interact(b->object) || MagDoorLocked(b->object)) continue;
            if (mag_event_hook && b->builtin) mag_event_hook(b->object, b->kind);
            if (b->builtin == 3) {
                if (!TalkActive()) (void)Talk(b->arg);
                continue;
            } // talk kaydi: kodsuz konusma
            if (b->builtin == 4) {
                MagKitUseSavePoint(b->arg);
                continue;
            } // kayit noktasi (21.6a)
            if (b->builtin == 5) {
                MagKitUseRead(b->arg);
                continue;
            } // belge (21.6a)
            if (b->builtin == 6) {
                MagKitUseHide(b->object);
                continue;
            } // gizlenme noktasi (21.6b)
            if (b->builtin == 1) {
                if (b->last) continue; // kazanilmis mini oyun yeniden acilmaz
                if (!MiniStart(b->arg)) continue;
                b->last = 0;
            } else
                MagRunBinding(b);
            continue;
        }
        if (b->kind == ON_ENTER && b->object <= MAG_ROOM_BASE) continue; // oda girisi oda kurulurken calisir
        if (b->kind == ON_EXIT && b->object <= MAG_ROOM_BASE) continue;
        if (b->object >= 0 && MagObjectIndex(b->object) < 0 && MagObjectSlot(b->object) >= 0) continue; // odadan cekilmis
        i64 now = MagEventMetric(b);
        bool fire = MagFires(b, now);
        b->last = now;
        if (fire) MagRunBinding(b);
        // Kaldirilan nesnenin olumu bir kez calisir, sonra baglanti biter.
        if (b->active && b->object >= 0 && MagObjectIndex(b->object) < 0 && b->kind != ON_USE) b->active = false;
    }
    // Veri ile baglanmis mini oyunlar: kazanilinca kilitlenir, kayip/iptal sonucu temizlenir.
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding* b = &mag_bindings[i];
        if (!b->active || b->builtin != 1 || !MagMiniValid(b->arg)) continue;
        int result = mag_minis[b->arg].result;
        if (result == 1) {
            b->last = 1;
            mag_minis[b->arg].result = 0;
        } else if (result == 2) {
            mag_minis[b->arg].result = 0;
            bool own = false;
            for (int k = 0; k < mag_binding_count; ++k)
                own = own || (mag_bindings[k].active && mag_bindings[k].kind == ON_FAIL && mag_bindings[k].object == b->object);
            if (!own) (void)Say(MagText(MSG_MINI_FAILED));
        } // fail olayi bagliysa iletiyi o verir (21.6b)
        else if (result == 3)
            mag_minis[b->arg].result = 0;
    }
    // Kullanim olayi baglanmamis kapilar kendiliginden gecer (kilitliyse anahtar gerekir).
    for (int i = 0; i < mag_prop_count; ++i) {
        // Yalniz ROOM_* hedefli kapilar (Door / oda verisi); eski kurucu kapilari kodla yonetilir.
        if (!mag_objects[i].active || !mag_doors[i].active || !mag_doors[i].room) continue;
        int handle = mag_objects[i].handle;
        if (!MagHasUse(handle) && Interact(handle) && !MagDoorLocked(handle)) (void)MagTravelDoor(handle, true);
    }
}
static void MagRoomEvents(int room, int kind) {
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding* b = &mag_bindings[i];
        if (b->active && b->object == room && b->kind == kind) MagRunBinding(b);
    }
}
bool MiniTask(int object, int mini) {
    if (MagObjectIndex(object) < 0 || !MagMiniValid(mini)) return MagEventFail("MINITASK: OBJECT OR MINI GAME INVALID");
    return MagBindingAdd(object, ON_USE, 1, mini, -1, NULL);
}

bool Pickup(int object, int item, int count) {
    if (MagObjectIndex(object) < 0 || !MagValidItem(item) || count < 1 || count > MAG_ITEM_MAX)
        return MagEventFail("PICKUP: OBJECT, ITEM OR COUNT INVALID");
    if (!MagBindingAdd(object, ON_USE, 2, item, -1, NULL)) return false;
    for (int i = 0; i < mag_binding_count; ++i)
        if (mag_bindings[i].active && mag_bindings[i].builtin == 2 && mag_bindings[i].object == object)
            mag_bindings[i].count = count;
    return true;
}
// Esya etkileri veride: heal N, weapon ad, keep true. Etkisi uygulanamazsa esya harcanmaz.
bool UseItem(int item) {
    if (!MagHasItem(item)) return false;
    const MagItem* it = &mag_items[item];
    if (it->heal > 0 && (!mag_combat_enabled || mag_health >= mag_max_health)) return false;
    if (it->heal > 0 && !MagHeal(it->heal)) return false;
    if (it->weapon >= 0 && !MagSetWeapon((MagWeapon)it->weapon)) return false;
    return it->keep || MagUseItem(item);
}
// Envanter MENU eylemiyle (varsayilan P) acilir/kapanir. Acikken PlayerControl saldirmaz.
void Inventory(void) {
    if (MagActionPressed(INPUT_MENU) && !Talking() && !MiniActive() && !mag_cinema.asset)
        mag_inventory_open = !mag_inventory_open;
    if (mag_inventory_open) MagInventory();
}
// Ara sahne (Asama 20.2): Cutscene(true) suresince PlayerControl girdiyi oyuncuya vermez ve kullanim kapali.
bool Cutscene(bool active) {
    mag_cutscene = active;
    return true;
}
void PlayerControl(void) {
    if (mag_cutscene) return;
    Walk();
    Run();
    if (!mag_inventory_open) Fight();
}
// Motor koleksiyonlari (foreach): oda nesneleri, canli dusmanlar, kapilar, alanlar, eldeki esyalar; sira yuva sirasi.
static int MagCollectionScan(int kind, int index) {
    int n = 0;
    if (kind == COLLECTION_INVENTORY) {
        for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
            if (ItemCount(i) > 0) {
                if (n == index) return i;
                ++n;
            }
        return index < 0 ? n : -1;
    }
    if (kind == COLLECTION_HITS) { // son vurusun hedefleri (Eksikler 6)
        for (int i = 0; i < mag_struck_count; ++i)
            if (MagObjectIndex(mag_struck[i]) >= 0) {
                if (n == index) return mag_struck[i];
                ++n;
            }
        return index < 0 ? n : -1;
    }
    for (int i = 0; i < mag_prop_count; ++i) {
        if (!mag_objects[i].active) continue;
        bool door = mag_doors[i].active, enemy = mag_enemies[i].defined && mag_enemies[i].life > 0 && !mag_enemies[i].surrendered,
             area = mag_objects[i].trigger && !door;
        bool take = kind == COLLECTION_OBJECTS   ? !door && !area
                    : kind == COLLECTION_ENEMIES ? enemy
                    : kind == COLLECTION_DOORS   ? door
                    : kind == COLLECTION_AREAS   ? area
                                                 : false;
        if (!take) continue;
        if (n == index) return mag_objects[i].handle;
        ++n;
    }
    return index < 0 ? n : -1;
}
int Collection(int kind) {
    return kind >= COLLECTION_OBJECTS && kind <= COLLECTION_HITS ? MagCollectionScan(kind, -1) : 0;
}
int CollectionAt(int kind, int index) {
    return kind >= COLLECTION_OBJECTS && kind <= COLLECTION_HITS && index >= 0 ? MagCollectionScan(kind, index) : -1;
}
// ---------------------------------------------------------------------------
// Veri odalari. ROOM_* tutamaci project.mag sirasindan gelir. Oda dosyasi ek kayitlarla
// kapi, alan, olay baglantisi, sablon nesnesi ve mini oyun tasir.
// ---------------------------------------------------------------------------
static void MagDataRoom(void);
static bool MagRequestRoom(void (*build)(void), int room) {
    if (!MagRoomFn(build)) return false;
    mag_room_next = room;
    return true;
}
bool Room(int room) {
    if (!MagRoomHandle(room)) return MagEventFail("ROOM: UNKNOWN ROOM - CHECK project.mag");
    return MagRequestRoom(MagDataRoom, room);
}
int Here(void) {
    return mag_room_current == MagDataRoom ? mag_room_id : -1;
}
int Door(MagSide side, f32 offset, int room) {
    if (!MagRoomHandle(room)) {
        MagEventFail("DOOR: UNKNOWN TARGET ROOM");
        return -1;
    }
    int handle = MagDoorFn(side, offset, MagDataRoom), id = MagObjectIndex(handle);
    if (id >= 0) mag_doors[id].room = room;
    return handle;
}
bool Go(int target) {
    if (target <= MAG_ROOM_BASE) return Room(target);
    return MagTravelDoor(target, false);
}

static const char* mag_property_names[] = {
    "x",           "y",           "width",        "height",       "scale",        "color",         "visible",
    "facing",      "speed",       "walk_speed",   "run_speed",    "use_range",    "health",        "max_health",
    "stamina",     "max_stamina", "damage",       "attack_delay", "weapon",       "lifetime",      "group",
    "moving",      "behavior",    "boss",         "boss_style",   "phase",        "phase_at",      "zoom",
    "background",  "animation",   "sprite",       "depth",        "layer",        "rotation",      "flip",
    "combo_reach", "combo_speed", "combo_angle",  "dash_ready",   "dashing",      "draw_scale",    "low",
    "jump",        "damage_type", "damage_taken", "combo_step",   "attack_range", "attack_windup", "surrender",
    "surrendered", "stunned",     "foot_x",       "foot_y",       "palette",      "reflection",    "present",
    "companion"};
_Static_assert(sizeof(mag_property_names) / sizeof(mag_property_names[0]) == PROPERTY_COUNT, "property name for every property");
static int MagPropertyByName(const char* name) {
    for (int i = 0; i < PROPERTY_COUNT; ++i)
        if (!_stricmp(name, mag_property_names[i])) return i;
    return -1;
}
static int MagEventKindByName(const char* name) {
    static const char* names[] = {"use",      "enter", "exit",   "arrive", "hurt",      "death", "done",
                                  "footstep", "fail",  "cancel", "hit",    "surrender", "phase"};
    _Static_assert(sizeof(names) / sizeof(names[0]) == ON_PHASE + 1, "every event kind has a name");
    for (int i = 0; i <= ON_PHASE; ++i)
        if (!strcmp(name, names[i])) return i;
    return -1;
}
static bool MagWorldFail(int line, const char* reason) {
    sprintf_s(mag_room_error, sizeof(mag_room_error), "ROOM line %d: %.230s", line, reason);
    return false;
}
// Ad: once C olaylari (EVENT), sonra etkin betigin fonksiyonlari.
static bool MagBindByName(int object, int kind, const char* name, int line) {
    void (*action)(void) = MagEventByName(name);
    if (action) return MagBindingAdd(object, kind, 0, 0, -1, action) || MagWorldFail(line, MagEventError());
    int function = mag_script_state.active == 1 ? MlFind(&mag_script_program, name) : -1;
    if (function >= 0 && mag_script_program.functions[function].sig.type == ML_VOID &&
        !mag_script_program.functions[function].sig.argc)
        return MagBindingAdd(object, kind, 0, 0, function, NULL) || MagWorldFail(line, MagEventError());
    // Tanimsiz olay odayi durdurmaz: hata kanalinda gorunur, satir atlanir (oda baska oyunda da acilabilir).
    char text[96];
    sprintf_s(text, sizeof(text), "ROOM line %d: unknown event %.40s - define EVENT(%.20s)", line, name, name);
    MagEventFail(text);
    return true;
}
// project.mag "on player hit Vurdu": Start'tan sonra bir kez; Start ayni olayi On ile bagladiysa o kalir.
static void MagProjectBindings(void) {
    for (int k = 0; k < mag_project.player_event_count; ++k) {
        int kind = MagEventKindByName(mag_project.player_events[k].event);
        const char* name = mag_project.player_events[k].name;
        bool taken = false;
        for (int i = 0; i < mag_binding_count; ++i)
            taken |= mag_bindings[i].active && mag_bindings[i].object == PLAYER && mag_bindings[i].kind == kind &&
                     !mag_bindings[i].builtin;
        void (*action)(void) = MagEventByName(name);
        int function = !action && mag_script_state.active == 1 ? MlFind(&mag_script_program, name) : -1;
        if (!taken && (action || (function >= 0 && mag_script_program.functions[function].sig.type == ML_VOID &&
                                  !mag_script_program.functions[function].sig.argc))) {
            (void)MagBindingAdd(PLAYER, kind, 0, 0, function, action);
            continue;
        }
        char text[160];
        sprintf_s(text, sizeof(text),
                  taken ? "PROJECT line %d: player event already bound in Start (%.40s)" : "PROJECT line %d: unknown event %.40s",
                  mag_project.player_events[k].line, name);
        MagEventFail(text);
    }
}
static bool MagNameObject(const char* name, int handle) {
    if (mag_layout_count == MAG_LAYOUT_LIMIT) return false;
    for (int i = 0; i < mag_layout_count; ++i)
        if (!strcmp(mag_layout_names[i], name)) return false;
    strcpy_s(mag_layout_names[mag_layout_count], 32, name);
    mag_layout_handles[mag_layout_count++] = handle;
    return true;
}
static int MagSideByName(const char* name) {
    static const char* names[] = {"left", "right", "top", "bottom"};
    for (int i = 0; i < 4; ++i)
        if (!strcmp(name, names[i])) return i;
    return -1;
}
#include "companions.c" // yoldaslar (Eksikler 19)
#include "room_records.c" // oda kayitlari ve oda kurulumu
#include "templates.c" // sablonlar ve Spawn
// ---------------------------------------------------------------------------
// Proje kurulumu: Project() sonunda esya, ses, eylem ve mini oyun kayitlari kendiliginden yuklenir.
// ---------------------------------------------------------------------------
static bool MagMiniData(int id, const char* file);
static bool MagProjectSetup(void) {
    int counts[MAG_CONTENT_TYPES] = {0};
    for (int i = 0; i < mag_project.count; ++i) {
        MagContent* e = &mag_project.entries[i];
        int k = counts[e->type]++;
        bool ok = true;
        if (e->type == MAG_CONTENT_ITEM)
            ok = k < MAG_ITEM_LIMIT ? ItemData(k, e->file)
                                    : (MagCapacityFull("items", MAG_ITEM_LIMIT), MagProjectFail(0, mag_capacity_error));
        else if (e->type == MAG_CONTENT_SOUND)
            ok = k < MAG_SOUND_LIMIT ? SoundData(k, e->file)
                                     : (MagCapacityFull("sounds", MAG_SOUND_LIMIT), MagProjectFail(0, mag_capacity_error));
        else if (e->type == MAG_CONTENT_ACTION)
            ok = k < MAG_ACTION_LIMIT ? ActionData(k, e->file)
                                      : (MagCapacityFull("actions", MAG_ACTION_LIMIT), MagProjectFail(0, mag_capacity_error));
        else if (e->type == MAG_CONTENT_MINI)
            ok = k < MAG_MINI_LIMIT ? MagMiniData(k, e->file) : MagProjectFail(0, "maximum 64 mini games");
        else if (e->type == MAG_CONTENT_ROOM && k >= MAG_CONTENT_LIMIT)
            ok = false;
        if (!ok) {
            if (!mag_project_error[0])
                sprintf_s(mag_project_error, sizeof(mag_project_error),
                          "PROJECT %.60s: content failed to load - see the matching error", e->id);
            return false;
        }
    }
    return true;
}
// MAG_MINI 1: type lock|documents|align, difficulty 1..5, time saniye, left/right satirlari.
static bool MagMiniData(int id, const char* file) {
    char text[4096];
    if (!MagReadDataText(file, text, sizeof(text))) return MagEventFail("MINI: CANNOT READ FILE");
    int line = 0, type = -1, difficulty = 1;
    f32 seconds = 0;
    bool header = false;
    char left[160] = "", right[160] = "", event[48] = "";
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        while (*row == ' ' || *row == '\t') ++row;
        char* end = row + strlen(row);
        while (end > row && (end[-1] == '\r' || end[-1] == ' ')) *--end = 0;
        if (!*row) continue;
        char* value = row;
        while (*value && *value != ' ') ++value;
        if (*value) *value++ = 0;
        while (*value == ' ') ++value;
        if (!header) {
            if (strcmp(row, "MAG_MINI") || strcmp(value, "1")) return MagEventFail("MINI: EXPECTED MAG_MINI 1");
            header = true;
            continue;
        }
        f32 v;
        if (!strcmp(row, "type")) {
            static const char* types[] = {"lock", "documents", "align", "custom"};
            for (type = 0; type < 4; ++type)
                if (!strcmp(value, types[type])) break;
            if (type == 4) return MagEventFail("MINI: TYPE LOCK|DOCUMENTS|ALIGN|CUSTOM");
        } else if (!strcmp(row, "event")) {
            if (!value[0] || strlen(value) >= sizeof(event)) return MagEventFail("MINI: EVENT NAME (MAX 47)");
            strcpy_s(event, sizeof(event), value);
        } else if (!strcmp(row, "difficulty")) {
            if (!MagNumber(value, &v) || v < 1 || v > 5) return MagEventFail("MINI: DIFFICULTY 1..5");
            difficulty = (int)v;
        } else if (!strcmp(row, "time")) {
            if (!MagNumber(value, &v) || v < 0 || v > 3600) return MagEventFail("MINI: TIME 0..3600");
            seconds = v;
        } else if (!strcmp(row, "left") || !strcmp(row, "right")) {
            char* target = row[0] == 'l' ? left : right;
            if (strlen(target) + strlen(value) + 2 > sizeof(left)) return MagEventFail("MINI: DOCUMENT TOO LONG");
            if (target[0]) strcat_s(target, sizeof(left), "\n");
            strcat_s(target, sizeof(left), value);
        } else
            return MagEventFail("MINI: UNKNOWN FIELD");
    }
    if (!header || type < 0) return MagEventFail("MINI: HEADER AND TYPE REQUIRED");
    MAG_CLEAR(mag_minis[id]);
    if (!MiniGame(id, (MagMiniType)type) || !MiniDifficulty(id, difficulty) || !MiniTime(id, (int)(seconds * 1000.0f + 0.5f)))
        return MagEventFail("MINI: INVALID SETTINGS");
    if (type == MINI_DOCUMENTS && !MiniDocuments(id, left, right))
        return MagEventFail("MINI: DOCUMENTS NEED MATCHING LEFT/RIGHT LINES");
    if (type == MINI_CUSTOM && !MiniEvent(id, event)) return MagEventFail("MINI: CUSTOM NEEDS event FunctionName");
    if (type != MINI_CUSTOM && event[0]) return MagEventFail("MINI: event IS ONLY FOR type custom");
    return true;
}

// ---------------------------------------------------------------------------
// Kisa yollar
// ---------------------------------------------------------------------------
bool EndQuest(int id, bool success) {
    return success ? MagFinishQuest(id) : MagFailQuest(id);
}
bool Play(int object, int what) {
    if (object == PLAYER) return what >= MAG_ACTION_BASE ? PlayAction(what - MAG_ACTION_BASE) : PlayClip(what);
    return what < MAG_ACTION_BASE && EnemyClip(object, what);
}
// Deri ve takili gorsel (25.5b): oyuncu ya da dusman. Deri iskeletin 'skin' kayitlarindan; bos ad tabana doner.
static MagAnimPose* MagPoseOf(int object) {
    if (object == PLAYER) return mag_player_pose.enabled ? &mag_player_pose : NULL;
    int id = MagObjectIndex(object);
    return id >= 0 && MagEnemyValid(id) && mag_enemies[id].pose.enabled ? &mag_enemies[id].pose : NULL;
}
// PlayAnimation (27.8a): oyuncuda, dusmanda ya da oda kaydi 'anim' olan nesnede adli klibi bastan oynatir. Ad durum adi
// (talk, open ...) ya da animasyonun ozel klibi (otur, seans ...). Bos ad oynayan klibi durdurur (nesne beklemeye doner).
// Oyuncu ve dusmanda once klip bitince hareket doner (ClipDone); nesnede once klip son karesinde kalir.
bool PlayAnimation(int object, const char* name) {
    if (!name || strlen(name) >= 24) return false;
    MagAnimPose* pose = MagPoseOf(object);
    if (pose) {
        if (!name[0]) {
            pose->manual = false;
            pose->queued = -1;
            MagRestartPose(pose);
            return true;
        }
        if (pose == &mag_player_pose && ActionActive()) return false;
        return MagPlayPose(pose, MagAnimClipId(&mag_anim_sets[pose->set], name));
    }
    int set = -1;
    for (int k = 0; k < mag_prop_anim_count; ++k)
        if (mag_prop_anims[k].object == object && MagObjectIndex(object) >= 0) set = mag_prop_anims[k].set;
    if (set < 0 || set >= mag_anim_set_count) return false;
    int at = 0; // yok olmus nesnelerin girislerini at, bu nesneninkini sil
    for (int k = 0; k < mag_prop_play_count; ++k)
        if (MagObjectSlot(mag_prop_plays[k].object) >= 0 && mag_prop_plays[k].object != object)
            mag_prop_plays[at++] = mag_prop_plays[k];
    mag_prop_play_count = at;
    if (!name[0]) return true;
    int clip = MagAnimClipId(&mag_anim_sets[set], name);
    if (clip < 0 || mag_prop_play_count == MAG_PROP_ANIM_LIMIT) return false;
    mag_prop_plays[mag_prop_play_count++] = (MagPropPlay){object, clip, mag_sim_tick};
    return true;
}
// Kirilma klibi (obstacles.c): nesnenin animasyonunda 'break' varsa oynar ve son karesinde kalir.
static bool MagRunBreakClip(int object, bool live) {
    if (!PlayAnimation(object, "break")) return false;
    if (!live) // odaya donus: klip coktan bitmis
        for (int k = 0; k < mag_prop_play_count; ++k)
            if (mag_prop_plays[k].object == object) mag_prop_plays[k].start = mag_sim_tick - 216000;
    return true;
}
bool Attach(int object, int image, int grip_x, int grip_y) {
    MagAnimPose* pose = MagPoseOf(object);
    if (!pose) return false;
    if (image < 0) {
        pose->attach = 0;
        return true;
    }
    if (image >= MAG_CONTENT_LIMIT || !MagContentFileAt(MAG_CONTENT_IMAGE, image) || grip_x < -1024 || grip_x > 2048 ||
        grip_y < -1024 || grip_y > 2048)
        return false;
    pose->attach = image + 1;
    pose->grip_x = (f32)grip_x;
    pose->grip_y = (f32)grip_y;
    return true;
}
bool Playing(int object) {
    if (object == PLAYER) return ActionActive() || (mag_player_pose.enabled && mag_player_pose.manual);
    int id = MagObjectIndex(object);
    return id >= 0 && MagEnemyValid(id) && mag_enemies[id].pose.enabled && mag_enemies[id].pose.manual;
}
void UIText(const char* text) {
    if (mag_widgets.current >= 0)
        MagUIMessage(text);
    else
        MagUIStatus(text);
}
bool State(void* state, int bytes, int version) {
    if (!MagRememberVersion(state, bytes, version)) return false;
    TimeTools(true);
    return true;
}
void DebugView(int views) {
    MagWorldView((views & VIEW_WORLD) != 0);
    MagCombatView((views & VIEW_COMBAT) != 0);
    MagBehaviorView((views & VIEW_BEHAVIOR) != 0);
    MagActionView((views & VIEW_ACTION) != 0);
}

// ---------------------------------------------------------------------------
// Expect / Watch: gelistirme kurallari ve izlenen degerler. Ilk ihlal hata kanalina yazilir.
// ---------------------------------------------------------------------------
const char* MagExpectError(void) {
    return mag_expect_error;
}
bool Expect(bool condition, const char* text) {
    if (condition) return true;
    u32 h = MagErrorHash(text ? text : "");
    for (int i = 0; i < mag_expect_count; ++i)
        if (mag_expect_seen[i] == h) return false;
    if (mag_expect_count < 16) mag_expect_seen[mag_expect_count++] = h;
    sprintf_s(mag_expect_error, sizeof(mag_expect_error), "%.120s (adim %llu)", text && text[0] ? text : "EXPECT",
              (unsigned long long)mag_sim_tick);
    return false;
}
typedef struct {
    char name[24];
    f32 value;
} MagWatch;
static MagWatch mag_watches[12];
static int mag_watch_count;
// Zaman seridi icin (time_tools.c): index'teki izlenen deger.
static int MagWatchAt(int index, const char** name, f32* value) {
    if (index < 0 || index >= mag_watch_count) return 0;
    *name = mag_watches[index].name;
    *value = mag_watches[index].value;
    return 1;
}
void Watch(const char* name, f32 value) {
    if (!name || !name[0]) return;
    for (int i = 0; i < mag_watch_count; ++i)
        if (!strncmp(mag_watches[i].name, name, 23)) {
            mag_watches[i].value = value;
            return;
        }
    if (mag_watch_count == 12) return;
    MagUTF8Copy(mag_watches[mag_watch_count].name, 24, name);
    mag_watches[mag_watch_count++].value = value;
}
static void MagDrawWatches(void) {
    for (int i = 0; i < mag_watch_count; ++i) {
        char line[64];
        sprintf_s(line, sizeof(line), "%s %.2f", mag_watches[i].name, (double)mag_watches[i].value);
        Text((f32)mag_view_w - 300, 16 + 18.0f * i, 0x71CBA5, line);
    }
    if (mag_script_break_text[0]) Text(16, 16, 0xF9CC64, mag_script_break_text); // betik durma noktasi
}
static void MagResetV2(void) {
    MagResetBindings(false);
    mag_room_id = mag_room_next = mag_travel_from_room = 0;
    mag_room_title[0] = 0;
    mag_event_error[0] = mag_expect_error[0] = 0;
    mag_expect_count = 0;
    mag_watch_count = 0;
    mag_event_self = -1;
    mag_inventory_open = false;
    // Veri odasi kurucusu kayit dosyasinda adiyla saklanir.
    (void)MagSaveAction("mag.room", MagDataRoom);
}
