// API v2 kalici durumu: packages.c basinda; kayit/geri sarma tablolari bu adresleri kullanir.
// Olay kayit defteri surec boyunca kalir (EVENT program baslarken yazar), oyun durumu degildir.
typedef struct {
    char name[64];
    void (*action)(void);
} MagEventDef;
enum { MAG_EVENT_DEF_LIMIT = 1024 };
static MagEventDef mag_event_defs[MAG_EVENT_DEF_LIMIT];
static int mag_event_def_count;
void MagRegisterEvent(const char* name, void (*action)(void)) {
    if (!name || !name[0] || !action || strlen(name) >= 64) return;
    for (int i = 0; i < mag_event_def_count; ++i)
        if (!strcmp(mag_event_defs[i].name, name)) return;
    if (mag_event_def_count == MAG_EVENT_DEF_LIMIT) return;
    strcpy_s(mag_event_defs[mag_event_def_count].name, 64, name);
    mag_event_defs[mag_event_def_count++].action = action;
}
#define MAG_BINDING_LIMIT 512
typedef struct {
    bool active;
    int object, kind, builtin, arg, count, script; // builtin: 0 kullanici, 1 mini oyun, 2 toplanan esya
    i64 last;
    void (*action)(void);
} MagBinding;
static MagBinding mag_bindings[MAG_BINDING_LIMIT];
static int mag_event_self = -1; // Self(): olayin sahibi (nesne, alan, kapi ya da oda)
static int mag_binding_count;
static int mag_room_id, mag_room_next, mag_travel_from_room;
static char mag_room_title[49];
static bool mag_inventory_open;
static char mag_expect_error[160];
static u32 mag_expect_seen[16];
static int mag_expect_count;
static void MagResetV2(void);
static void MagResetBindings(bool keep_global);
static bool MagBindingAdd(int object, int kind, int builtin, int arg, int script, void (*action)(void));
static void MagDispatchEvents(void);
static void MagRoomEvents(int room, int kind);
