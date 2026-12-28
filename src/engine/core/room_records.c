// Veri odasinin kayitlari (data/rooms/*.mag): MagRoomRecords her satiri uygular, MagRoomExtraRecord bilinen sozcukler;
// adim sesi zemini, engeller, isik, kapi yolculugu (Travel). v2.c icinden eklenir. Yeni kayit: sozcuk listesine, buraya,
// ad tasiyorsa editor_structure.c EdNameRecord listesine.
static bool MagNumber(const char* word, f32* out) {
    char* end = NULL;
    double v = strtod(word, &end);
    if (!word[0] || !end || *end || !isfinite(v) || fabs(v) > 1000000) return false;
    *out = (f32)v;
    return true;
}
int Spawn(f32 x, f32 y, int template_id);
static int MagSpawnWith(f32 x, f32 y, int template_id, char** overrides, int count);
// Iki gecis: once oda olcusu (walls/position/fade/title/music), sonra RoomLayout, sonra
// kapi/alan/baglanti/sablon/mini satirlari. Bozuk satir odayi hatayla birakir, oyunu durdurmaz.
// ---------------------------------------------------------------------------
// Adim (Asama 19.3): animasyonun ayak olayi nesnenin ayak noktasindaki zemini bulur, project.mag footstep
// tablosundan sesi calar ve On(nesne, ON_FOOTSTEP, fn) baglantilarini calistirir. Zemin: odanin 'floor' kaydi;
// 'area ... floor ad' alani ustune yazar (sonra tanimlanan kazanir); hicbiri yoksa 'default'. Zeminler oda
// verisinden okunur (kayit dosyasina girmez); onbellek oda kurulunca ve oda degisince yenilenir.
// ---------------------------------------------------------------------------
typedef struct {
    int room, floor, count;
    char names[32][32];
    int floors[32];
} MagFloorCache;
static MagFloorCache mag_floor_cache = {INT_MIN};
static int MagFloorIndex(const char* name) {
    for (int i = 0; i < mag_project.footstep_count; ++i)
        if (!strcmp(mag_project.footsteps[i].floor, name)) return i;
    return -1;
}
static void MagFloorLoad(void) {
    MagFloorCache* c = &mag_floor_cache;
    c->room = mag_room_id;
    c->floor = MagFloorIndex("default");
    c->count = 0;
    static char text[MAG_ROOM_TEXT_BYTES];
    const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
    if (!file || !MagReadRoomText(file, text, sizeof(text))) return;
    for (char* cursor = text; *cursor;) {
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* w[12];
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word && n < 12; word = strtok_s(NULL, " \t\r", &context))
            w[n++] = word;
        if (n == 2 && !strcmp(w[0], "floor")) {
            int f = MagFloorIndex(w[1]);
            if (f >= 0) c->floor = f;
        } else if (n >= 8 && !strcmp(w[0], "area") && strlen(w[1]) < 32)
            for (int k = 6; k + 1 < n; k += 2)
                if (!strcmp(w[k], "floor") && c->count < 32) {
                    strcpy_s(c->names[c->count], 32, w[1]);
                    c->floors[c->count++] = MagFloorIndex(w[k + 1]);
                }
    }
}
static int MagFloorAt(f32 x, f32 y) {
    if (mag_floor_cache.room != mag_room_id) MagFloorLoad();
    int ground = mag_floor_cache.floor;
    const char* tile = MagTileFloorName(x, y);
    if (tile) {
        int f = MagFloorIndex(tile);
        if (f >= 0) ground = f;
    } // tilemap zemini (25.3a): odanin ustunde, alanin altinda
    for (int i = 0; i < mag_floor_cache.count; ++i) {
        int id = MagObjectIndex(Find(mag_floor_cache.names[i]));
        if (id < 0) continue;
        const MagProp* p = &mag_props[id];
        if (x >= p->x && x < p->x + p->w && y >= p->y && y < p->y + p->d) ground = mag_floor_cache.floors[i];
    }
    return ground;
}
static void MagFootstep(int object, f32 x, f32 y) {
    int ground = MagFloorAt(x, y);
    if (ground >= 0) {
        int sound = MagContentOrdinal(mag_project.footsteps[ground].sound, MAG_CONTENT_SOUND);
        if (sound >= 0) (void)(object == PLAYER ? Sound(sound) : SoundAt(sound, x, y));
    } // 25.7f: baskasinin adimi yerinden duyulur
    for (int i = 0; i < mag_binding_count; ++i) {
        MagBinding* b = &mag_bindings[i];
        if (b->active && b->kind == ON_FOOTSTEP && b->object == object) MagRunBinding(b);
    }
}
// Odaya ozel gorunum (22.4a): look pixel N | vignette X | grain X | grade @image.x [oran]. Yalniz gecerli deger.
static bool MagLookRoomRecord(char** w, int n) {
    f32 a = 1;
    MagLookValues* v = &mag_look.now;
    if (n == 3 && !strcmp(w[1], "pixel")) {
        if (!MagNumber(w[2], &a) || a != floorf(a) || a < 1 || a > 8) return false;
        v->pixel = (int)a;
        return true;
    }
    // Oranlar yuzde (23.1): vignette/grain 0..100, grade karisimi 0..100 (verilmezse 100).
    if (n == 3 && (!strcmp(w[1], "vignette") || !strcmp(w[1], "grain"))) {
        if (!MagNumber(w[2], &a) || a < 0 || a > 100) return false;
        if (w[1][0] == 'v')
            v->vignette = a / 100.0f;
        else
            v->grain = a / 100.0f;
        return true;
    }
    if ((n == 3 || n == 4) && !strcmp(w[1], "grade")) {
        int ordinal = MagContentOrdinal(w[2], MAG_CONTENT_IMAGE), image = ordinal >= 0 ? MagLookGradeImage(ordinal) : -1;
        a = 100;
        if (image < 0 || (n == 4 && (!MagNumber(w[3], &a) || a < 0 || a > 100))) return false;
        v->grade = image + 1;
        v->amount = a / 100.0f;
        return true;
    }
    return false;
}
// Oda parcaciklari (22.4b): particles ad [x y] [time N].
static bool MagFxRoomRecord(char** w, int n) {
    f32 x = 0, y = 0, seconds = 0;
    int at = 2;
    if (n >= 4 && strcmp(w[2], "time")) {
        if (!MagNumber(w[2], &x) || !MagNumber(w[3], &y)) return false;
        at = 4;
    }
    if (at < n) {
        if (n != at + 2 || strcmp(w[at], "time") || !MagNumber(w[at + 1], &seconds)) return false;
    }
    if (seconds < 0 || seconds > 3600) return false; // veride saniye
    return n >= 2 && Particles(MagFxPreset(w[1]), x, y, (int)(seconds * 1000.0f + 0.5f)) >= 0;
}
// Odanin konumlu sesleri (25.7f, oda kaydi emitter @sound.x X Y [yaricap]): ortam grubunda dongu. Oda yeniden
// kurulurken ayni ses ayni yerde suruyorsa dokunulmaz (kayittan donus kesilmez); odada artik olmayanlar durur.
static bool mag_emitter_keep[MAG_VOICE_LIMIT];
static bool MagEmitterRecord(char** w, int n) {
    f32 x = 0, y = 0, r = 800;
    int sound = n >= 4 && n <= 5 ? MagContentOrdinal(w[1], MAG_CONTENT_SOUND) : -1;
    if (sound < 0 || sound >= MAG_SOUND_LIMIT || !MagNumber(w[2], &x) || !MagNumber(w[3], &y) ||
        (n == 5 && !MagNumber(w[4], &r)) || r < 50 || r > 100000)
        return false;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* v = &mag_audio.voices[i];
        if (v->file[0] && v->loop && (v->flags & MAG_VOICE_POSITIONED) && !strcmp(v->file, mag_sound_bindings[sound]) &&
            v->x == x && v->y == y && v->radius == r && !mag_emitter_keep[i]) {
            mag_emitter_keep[i] = true;
            return true;
        }
    }
    MagVoice* v = MagStartAt(mag_sound_bindings[sound], AUDIO_AMBIENCE, true, x, y, r);
    if (!v) return false;
    mag_emitter_keep[v - mag_audio.voices] = true;
    return true;
}
// Engel kayitlari (Eksikler 4): pit, flee, break. NULL: tamam; degilse beklenen yazim.
static const char* MagObstacleRecord(char** w, int n) {
    int object = n >= 2 ? Find(w[1]) : -1, id = MagObjectIndex(object);
    f32 a = 0;
    if (!strcmp(w[0], "pit")) { // pit alan [damage N] [fall Olay]
        int damage = -1;
        const char* event = "";
        bool ok = id >= 0 && mag_objects[id].trigger && n % 2 == 0;
        for (int k = 2; ok && k + 1 < n; k += 2) {
            if (!strcmp(w[k], "damage"))
                ok = MagNumber(w[k + 1], &a) && a == floorf(a) && a >= 0 && (damage = (int)a) >= 0;
            else if (!strcmp(w[k], "fall"))
                ok = strlen(event = w[k + 1]) < sizeof(mag_pits[0].event);
            else
                ok = false;
        }
        if (!ok || !Pit(object, damage)) return "pit area [damage N] [fall Event] (area from this room, 32 per room)";
        strcpy_s(mag_pits[MagPitIndex(object)].event, sizeof(mag_pits[0].event), event);
        return NULL;
    }
    if (!strcmp(w[0], "flee")) { // flee dusman yaricap x y [x y ...] [done Olay]
        const char* done = "";
        int end = n;
        if (n >= 7 && !strcmp(w[n - 2], "done")) done = w[n - 1], end -= 2;
        f32 radius = 0, x = 0, y = 0;
        bool ok = id >= 0 && mag_enemies[id].defined && !MagFleeOf(object) && end >= 5 && end % 2 == 1 &&
                  MagNumber(w[2], &radius) && strlen(done) < sizeof(mag_flees[0].done);
        for (int k = 3; ok && k + 1 < end; k += 2)
            ok = MagNumber(w[k], &x) && MagNumber(w[k + 1], &y) && Flee(object, x, y, radius);
        if (!ok) return "flee enemy radius x y [x y ...] [done Event] (one record per enemy, up to 16 points inside the room)";
        if (done[0]) strcpy_s(MagFleeOf(object)->done, sizeof(mag_flees[0].done), done);
        return NULL;
    }
    // break ad can [effect AD|none|@anim.x] [sound @sound.x] [broken @image.x] [keep]
    int effect = PARTICLES_DEBRIS + 1, sound = 0, broken = 0, anim = 0;
    bool keep = false, ok = id >= 0 && n >= 3 && MagNumber(w[2], &a) && a == floorf(a) && a >= 1;
    for (int k = 3; ok && k < n; ++k) {
        if (!strcmp(w[k], "keep"))
            keep = true;
        else if (k + 1 < n && !strcmp(w[k], "effect") && w[k + 1][0] == '@') // efekt animasyonu (parcacik yerine)
            ok = (anim = MagContentOrdinal(w[++k], MAG_CONTENT_ANIMATION) + 1) > 0, effect = 0;
        else if (k + 1 < n && !strcmp(w[k], "effect"))
            ok = (effect = !strcmp(w[++k], "none") ? 0 : MagFxPreset(w[k]) + 1) > 0 || !strcmp(w[k], "none");
        else if (k + 1 < n && !strcmp(w[k], "sound"))
            ok = (sound = MagContentOrdinal(w[++k], MAG_CONTENT_SOUND) + 1) > 0;
        else if (k + 1 < n && !strcmp(w[k], "broken"))
            ok = (broken = MagContentOrdinal(w[++k], MAG_CONTENT_IMAGE) + 1) > 0;
        else
            ok = false;
    }
    if (!ok || !Breakable(object, (int)a))
        return "break name health [effect dust|sparks|debris|none|@anim.id] [sound @sound.id] [broken @image.id] [keep]";
    MagBreakable* b = &mag_breaks[MagBreakIndex(object)];
    b->effect = effect;
    b->sound = sound;
    b->broken = broken;
    b->anim = anim;
    if (keep) { // kimlik: oda + ad (icerik sirasi degisse de ayni)
        const char* room = MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id);
        u32 h = 2166136261u;
        for (const char* p = room ? room : ""; *p; ++p) h = (h ^ (u8)*p) * 16777619u;
        h = (h ^ '#') * 16777619u;
        for (const char* p = w[1]; *p; ++p) h = (h ^ (u8)*p) * 16777619u;
        b->key = h ? h : 1;
        if (MagBreakKept(b->key)) MagBreakApply(b, false);
    }
    for (int i = 0; i < mag_binding_count; ++i) // on satiri once yazildiysa: kirik kurulan nesne olayi calistirmaz
        if (mag_bindings[i].active && mag_bindings[i].object == object) mag_bindings[i].last = MagEventMetric(&mag_bindings[i]);
    return NULL;
}
static bool MagRoomRecords(const char* file, bool before) {
    static char text[MAG_ROOM_TEXT_BYTES];
    if (before) {
        mag_bark_count = 0;
        mag_prop_anim_count = 0;
        mag_body_count = mag_force_count = 0; // govdeler oda kayitlarindan yeniden (27.7)
        memset(mag_emitter_keep, 0, sizeof(mag_emitter_keep));
        mag_screen_hud = mag_screen_hud_base;
    } // HUD: oda kaydi yoksa ayardaki
    if (!MagReadRoomText(file, text, sizeof(text))) return MagWorldFail(0, "cannot read room file");
    int line = 0, doors = 0, mirrors = 0;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        if (before && !strncmp(row, "title ", 6)) {
            char* t = row + 6;
            while (*t == ' ') ++t;
            char* e = t + strlen(t);
            while (e > t && (e[-1] == '\r' || e[-1] == ' ')) *--e = 0;
            MagUTF8Copy(mag_room_title, sizeof(mag_room_title), t);
            continue;
        }
        char* w[40];
        int n = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word && n < (n && !strcmp(w[0], "flee") ? 40 : 16); // kacis: 16 durak
             word = strtok_s(NULL, " \t\r", &context))
            w[n++] = word;
        if (!n) continue;
        if ((mag_party_only || !before) && MagPartySkips(w[0], n > 1 ? w[1] : "")) continue; // yoldas baska yerde
        f32 a = 0, b = 0, c = 0, d = 0;
        if (before) {
            if (!strcmp(w[0], "walls")) {
                MagWallLook look = {0};
                if (!MagWallRecord(w, n, &look))
                    return MagWorldFail(line, "walls [flat N | front top side bottom | deep top side bottom]");
                mag_wall = look.side;
                mag_wall_top = look.top;
                mag_wall_bottom = look.bottom;
            } else if (MagWallOption(w, n, &(MagWallLook){0}) < 0)
                return MagWorldFail(
                    line,
                    "wall_color RRGGBB [RRGGBB] | wall_image @image.x [fit] | shading 0..100 | wall_face back|left|right|front|inner [@image.x|none] [fit] [RRGGBB] [height N]");
            else if (!strcmp(w[0], "position")) {
                if (n != 3 || !MagNumber(w[1], &a) || !MagNumber(w[2], &b) || !RoomPosition(a, b))
                    return MagWorldFail(line, "position x y");
            } else if (!strcmp(w[0], "fade")) {
                if (n != 2 || !MagNumber(w[1], &a) || a < 0 || a > 2 || !RoomFade((int)(a * 1000.0f + 0.5f)))
                    return MagWorldFail(line, "fade 0..2 seconds");
            } else if (!strcmp(w[0], "music_layer")) {
                int sound = n == 3 ? MagContentOrdinal(w[1], MAG_CONTENT_SOUND) : -1;
                if (sound < 0 || !MagNumber(w[2], &a) || a != floorf(a) || !MusicLayer(sound, (int)a))
                    return MagWorldFail(line, "music_layer @sound.id 1..100");
            } else if (!strcmp(w[0], "sun")) { // cast_shadows.c: goruntu oda metninden (walls.c onbellegi)
                if (!MagSunRecord(w, n, &(MagSun){0}))
                    return MagWorldFail(
                        line, "sun angle 0..359 (where shadows fall: 0 right, 90 down) length 10..300 [strength 1..100]");
            } else if (!strcmp(w[0], "darkness")) {
                if (n != 2 || !MagNumber(w[1], &a) || a < 0 || a > 100 || !Darkness((int)(a + 0.5f)))
                    return MagWorldFail(line, "darkness 0..100");
            } else if (!strcmp(w[0], "particles")) {
                if (!MagFxRoomRecord(w, n))
                    return MagWorldFail(line, "particles dust|rain|snow|embers|smoke|sparks|debris [x y] [time N]");
            } else if (!strcmp(w[0], "transition")) {
                int k = n == 2 ? MagFxTransitionByName(w[1]) : -1;
                if (k < 0) return MagWorldFail(line, "transition fade|wipe|iris|pixel");
                mag_fx.transition = k;
            } else if (!strcmp(w[0], "look")) {
                if (!MagLookRoomRecord(w, n))
                    return MagWorldFail(line, "look pixel 1..8 | vignette 0..1 | grain 0..1 | grade @image.x [0..1]");
            } else if (!strcmp(w[0], "partition")) {
                if (!MagPartitionRecord(w, n, NULL, NULL, 0))
                    return MagWorldFail(line, "partition x0 y0 x1 y1 [x y]... [low] (2..7 points, each horizontal or vertical)");
            } else if (!strcmp(w[0], "floor")) {
                if (n != 2 || (mag_project.footstep_count && MagFloorIndex(w[1]) < 0))
                    return MagWorldFail(line, "floor name (from project.mag footstep table)");
            } else if (!strcmp(w[0], "camera")) {
                f32 cw = 0, ch = 0, cz = 100;
                if ((n != 5 && n != 7) || !MagNumber(w[1], &a) || !MagNumber(w[2], &b) || !MagNumber(w[3], &cw) ||
                    !MagNumber(w[4], &ch) || cw <= 0 || ch <= 0 ||
                    (n == 7 && (strcmp(w[5], "zoom") || !MagNumber(w[6], &cz) || cz < 25 || cz > 400)))
                    return MagWorldFail(line, "camera x y width height [zoom 25..400]");
            } // 25.4b kamera bolgesi (25.4d olcek)
            else if (!strcmp(w[0], "camera_zoom")) {
                if (n != 2 || !MagNumber(w[1], &a) || a < 25 || a > 400)
                    return MagWorldFail(line, "camera_zoom 25..400 (percent)");
            } // 25.4d odanin kamera olcegi
            else if (!strcmp(w[0], "tiles")) {
                if (n != 2 && (n != 3 || strcmp(w[2], "mirror"))) return MagWorldFail(line, "tiles tilemaps/name.mag [mirror]");
                MagTilesInvalidate();
                if (!MagTilesReady()) return MagWorldFail(line, mag_tiles.error[0] ? mag_tiles.error : "tiles: no tilemap");
            } // 25.3a
            else if (!strcmp(w[0], "music") ||
                     !strcmp(w[0], "ambience")) { // 25.7e: ortam sesi; none susturur (kayit yoksa onceki surer)
                bool music = w[0][0] == 'm';
                if (n == 2 && !strcmp(w[1], "none")) {
                    if (music)
                        (void)StopAudio(AUDIO_MUSIC);
                    else
                        MagStopTrack(AUDIO_AMBIENCE);
                    continue;
                } // konumlu sesler surer
                int sound = n == 2 ? MagContentOrdinal(w[1], MAG_CONTENT_SOUND) : -1;
                if (music && sound >= 0 && MagRegionMusic() >= 0) continue; // bolgenin parcasi oncelikli (Eksikler 16)
                if (sound < 0 || !(music ? Music(sound) : Ambience(sound)))
                    return MagWorldFail(line, music ? "music @sound.id | none" : "ambience @sound.id | none");
            } else if (!strcmp(w[0], "echo")) {
                int kind, amount;
                if (!MagEchoRecord(w, n, &kind, &amount))
                    return MagWorldFail(line, "echo none | room|stone|hall|corridor|bath|cave|pipe|forest [1..100]");
            } else if (!strcmp(w[0], "emitter")) {
                if (!MagEmitterRecord(w, n)) return MagWorldFail(line, "emitter @sound.id x y [radius 50..100000]");
            } else if (!strcmp(w[0], "region")) {
                const int region = n == 2 ? MagRegionByName(w[1]) : -1;
                if (region < 0) return MagWorldFail(line, "region name (project.mag region line)");
                for (int k = 0; k <= mag_project.regions[region].level_count; ++k)
                    (void)MagRegionGrade(mag_project.regions[region].look[k].grade);
            } else if (!strcmp(w[0], "hud")) { // 25.9: bu odanin HUD'u ya da none
                int ui = n == 2 && w[1][0] == '@' ? MagFindContent(w[1] + 1) : -1;
                if (n == 2 && !strcmp(w[1], "none"))
                    mag_screen_hud = -1;
                else if (ui >= 0 && mag_project.entries[ui].type == MAG_CONTENT_UI)
                    mag_screen_hud = ui;
                else
                    return MagWorldFail(line, "hud @ui.id | none");
            }
            continue;
        }
        if (!strcmp(w[0], "light")) {
            // light ad|player yaricap RRGGBB (22.5a): nesne kurulduktan sonra.
            char* end = NULL;
            unsigned long color = n == 4 && strlen(w[3]) == 6 ? strtoul(w[3], &end, 16) : 0x1000000ul;
            int object = n == 4 ? (!strcmp(w[1], "player") ? PLAYER : Find(w[1])) : -1;
            if (n != 4 || !end || *end || color > 0xFFFFFFul || (object != PLAYER && object < 0) || !MagNumber(w[2], &a) ||
                !Light(object, a, (u32)color))
                return MagWorldFail(line, "light name|player radius RRGGBB");
            continue;
        }
        if (!strcmp(w[0], "door")) {
            // door right 600 @room.hall [lock @item.key] [use Event]: lock'lu kapi anahtar yoksa gecilmez (anahtar harcanmaz).
            int side = n >= 4 ? MagSideByName(w[1]) : -1, room = n >= 4 ? MagContentOrdinal(w[3], MAG_CONTENT_ROOM) : -1,
                lock = -1, image = -1;
            const char* use = NULL;
            const char* when = NULL;
            bool ok = side >= 0 && room >= 0 && n % 2 == 0 && MagNumber(w[2], &a);
            for (int k = 4; ok && k + 1 < n; k += 2) {
                if (!strcmp(w[k], "image") && image < 0)
                    ok = MagContentOrdinal(w[k + 1], MAG_CONTENT_IMAGE) >= 0 &&
                         (image = MagLoadImage(w[k + 1])) >= 0; // 25.7b kapi gorseli
                else if (!strcmp(w[k], "lock") && lock < 0)
                    ok = (lock = MagContentOrdinal(w[k + 1], MAG_CONTENT_ITEM)) >= 0;
                else if (!strcmp(w[k], "use") && !use)
                    use = w[k + 1];
                else if (!strcmp(w[k], "when") && !when)
                    ok = strlen(when = w[k + 1]) < 64 && MagScreenCond(when, NULL);
                else
                    ok = false;
            }
            if (!ok)
                return MagWorldFail(line,
                                    "door side offset @room.id [lock @item.id] [use Event] [image @image.id] [when CONDITION]");
            int door = Door((MagSide)side, a, MAG_ROOM_BASE - room);
            if (door < 0) return MagWorldFail(line, "door does not fit (walls on, offset inside wall)");
            if (image >= 0) mag_props[MagObjectIndex(door)].image = image;
            if (lock >= 0) mag_doors[MagObjectIndex(door)].lock = lock + 1;
            mag_doors[MagObjectIndex(door)].order = ++doors;
            if (use && !MagBindByName(door, ON_USE, use, line)) return false;
        } else if (!strcmp(w[0], "area")) {
            // area name x y w d [enter Event] [exit Event]
            if (n < 6 || !MagNumber(w[2], &a) || !MagNumber(w[3], &b) || !MagNumber(w[4], &c) || !MagNumber(w[5], &d) ||
                (n - 6) % 2)
                return MagWorldFail(line, "area name x y width depth [enter Event] [exit Event] [floor name]");
            int area = Area(a, b, c, d);
            if (area < 0 || !MagNameObject(w[1], area)) return MagWorldFail(line, "area outside room or duplicate name");
            for (int k = 6; k < n; k += 2) {
                if (!strcmp(w[k], "floor")) {
                    if (mag_project.footstep_count && MagFloorIndex(w[k + 1]) < 0)
                        return MagWorldFail(line, "area floor name (from project.mag footstep table)");
                    continue;
                }
                int kind = MagEventKindByName(w[k]);
                if (kind != ON_ENTER && kind != ON_EXIT) return MagWorldFail(line, "area events: enter / exit");
                if (!MagBindByName(area, kind, w[k + 1], line)) return false;
            }
        } else if (!strcmp(w[0], "on")) {
            // on name use|enter|exit|arrive|hurt|death|done Event
            int object = n == 4 ? Find(w[1]) : -1, kind = n == 4 ? MagEventKindByName(w[2]) : -1;
            if (object < 0 || kind < 0) return MagWorldFail(line, "on name event Event (name from this room)");
            if (!MagBindByName(object, kind, w[3], line)) return false;
        } else if (!strcmp(w[0], "spawn")) {
            // spawn name x y @template.id [alan=deger ...]: farklar sablondan sonra uygulanir (Asama 21.5).
            int t = n >= 5 ? MagContentOrdinal(w[4], MAG_CONTENT_TEMPLATE) : -1;
            if (t < 0 || !MagNumber(w[2], &a) || !MagNumber(w[3], &b))
                return MagWorldFail(line, "spawn name x y @template.id [field=value ...]");
            const int member = MagPartyRecord(w[1], t, &a, &b); // yoldas: oyuncunun yani ya da bekledigi yer
            if (member == -2) continue;
            mag_scale_unchecked = true; // oda dosyasi: buyuk dusman komsusuna degse de oda acilir (editorle ayni kural)
            mag_enemy_unchecked = member >= 0;
            int object = MagSpawnWith(a, b, t, w + 5, n - 5);
            mag_scale_unchecked = mag_enemy_unchecked = false;
            if (object < 0) return MagWorldFail(line, mag_event_error[0] ? mag_event_error : "spawn failed");
            if (!MagNameObject(w[1], object)) return MagWorldFail(line, "duplicate name");
            MagPartyBorn(member, object);
        } else if (!strcmp(w[0], "cinema")) {
            // cinema @cinema.x [once]: odaya girince ara sahne; once: oynanista bir kez (Eksikler 8).
            if (n < 2 || n > 3 || (n == 3 && strcmp(w[2], "once"))) return MagWorldFail(line, "cinema @cinema.x [once]");
            if (!MagCinemaEnter(w[1], n == 3)) return MagWorldFail(line, mag_cinema_error);
        } else if (!strcmp(w[0], "when")) {
            // when ad KOSUL [enter] (Eksikler 16): nesne, yaratik ya da alan kosul tuttugu surece odada; enter: yalniz girerken bakilir.
            const int object = n == 3 || (n == 4 && !strcmp(w[3], "enter")) ? Find(w[1]) : -1;
            if (object < 0 || strlen(w[2]) >= 64 || !MagScreenCond(w[2], NULL))
                return MagWorldFail(line, "when name CONDITION [enter] (name from this room; GAME.x, !GAME.x, REGION.x>=2 ...)");
        } else if (!strcmp(w[0], "mirror")) {
            // mirror alan [water] [player|all] [delay MS] [as @anim.x] ... : ayna ya da su yansimasi (mirror.c, Eksikler 16).
            MagMirrorDef mirror;
            const char* say = MagMirrorRecord(w, n, &mirror);
            const int area = say ? -1 : MagObjectSlot(MagLayoutHandle(mirror.area));
            if (say) return MagWorldFail(line, say);
            if (area < 0 || !mag_objects[area].trigger)
                return MagWorldFail(line, "mirror needs an area of this room (its rectangle is the glass)");
            if (++mirrors > MAG_MIRROR_LIMIT) return MagWorldFail(line, "at most 8 mirrors in a room");
        } else if (!strcmp(w[0], "arena")) {
            // arena yaratik [area alan] [music @sound.x] [done Olay]: dovus surerken kapilar kapali (boss.c, Eksikler 16).
            bool ok = n >= 2 && n % 2 == 0;
            for (int k = 2; ok && k < n; k += 2)
                ok = !strcmp(w[k], "area")    ? MagLayoutHandle(w[k + 1]) >= 0
                     : !strcmp(w[k], "music") ? MagContentOrdinal(w[k + 1], MAG_CONTENT_SOUND) >= 0
                     : !strcmp(w[k], "done")  ? strlen(w[k + 1]) < 64
                                              : false;
            const int boss = ok ? MagObjectSlot(MagLayoutHandle(w[1])) : -1;
            if (boss < 0 || !mag_enemies[boss].defined)
                return MagWorldFail(line, "arena creature [area name] [music @sound.x] [done Event] (a creature of this room)");
        } else if (!strcmp(w[0], "savepoint")) {
            // savepoint name [@item.x]: nesne kayit noktasi; esya verilirse her kayit bir adet harcar (21.6a).
            int object = n >= 2 && n <= 3 ? Find(w[1]) : -1, cost = n == 3 ? MagContentOrdinal(w[2], MAG_CONTENT_ITEM) : -1;
            if (object < 0 || (n == 3 && cost < 0) || !SavePoint(object, cost))
                return MagWorldFail(line, "savepoint name [@item.cost] (name from this room)");
        } else if (!strcmp(w[0], "read")) {
            // read name @item.x: kullaninca belge okunur ve envantere girer (21.6a).
            int object = n == 3 ? Find(w[1]) : -1, item = n == 3 ? MagContentOrdinal(w[2], MAG_CONTENT_ITEM) : -1;
            if (object < 0 || item < 0 || !MagBindingAdd(object, ON_USE, 5, item, -1, NULL))
                return MagWorldFail(line, "read name @item.document (name from this room)");
        } else if (!strcmp(w[0], "hide")) {
            // hide name: nesne gizlenme noktasi (21.6b).
            int object = n == 2 ? Find(w[1]) : -1;
            if (object < 0 || !HideSpot(object)) return MagWorldFail(line, "hide name (name from this room)");
        } else if (!strcmp(w[0], "chase")) {
            // chase enemy trigger [escape area] [time N] [done Event] [caught Event] (21.6b)
            int enemy = n >= 3 ? Find(w[1]) : -1, trigger = n >= 3 ? Find(w[2]) : -1, escape = 0;
            f32 seconds = 0;
            const char* done = "";
            const char* caught = "";
            bool ok = enemy >= 0 && trigger >= 0 && (n - 3) % 2 == 0;
            for (int k = 3; ok && k + 1 < n; k += 2) {
                if (!strcmp(w[k], "escape")) {
                    escape = Find(w[k + 1]);
                    ok = escape >= 0;
                } else if (!strcmp(w[k], "time"))
                    ok = MagNumber(w[k + 1], &seconds) && seconds >= 0 && seconds <= 3600;
                else if (!strcmp(w[k], "done"))
                    done = w[k + 1];
                else if (!strcmp(w[k], "caught"))
                    caught = w[k + 1];
                else
                    ok = false;
            }
            if (!ok || !MagKitChaseRecord(enemy, trigger, escape, seconds, done, caught))
                return MagWorldFail(
                    line, "chase enemy trigger_area [escape area] [time N] [done Event] [caught Event] (names from this room)");
        } else if (!strcmp(w[0], "bark")) {
            // bark name @dialogue.id [radius]: oyuncu yakinken karakter kendi kendine konusur (baloncuk).
            int object = n >= 3 && n <= 4 ? Find(w[1]) : -1, slot = -1;
            if (object < 0 || w[2][0] != '@' || (n == 4 && (!MagNumber(w[3], &a) || a < 0 || a > 100000)))
                return MagWorldFail(line, "bark name @dialogue.id [radius] (name from this room)");
            for (int k = 0; k < MN_DIALOGUES; ++k)
                if (mag_narrative.enabled && mag_narrative_def.dialogues[k].defined &&
                    !strcmp(mag_narrative_def.dialogues[k].key, w[2] + 1))
                    slot = k;
            if (slot < 0)
                return MagWorldFail(line, mag_narrative.enabled    ? "bark: unknown dialogue"
                                          : mag_narrative_error[0] ? mag_narrative_error
                                                                   : "bark: narrative not loaded");
            if (mag_bark_count == MAG_BARK_LIMIT) return MagWorldFail(line, "bark: at most 64 per room");
            mag_barks[mag_bark_count++] = (MagBark){object, slot, n == 4 ? a : 0};
        } else if (!strcmp(w[0], "anim")) {
            // anim name @anim.id [down|left|right|up]: nesne gorseli yerine animasyon (bekleme; konusurken talk).
            int object = n >= 3 && n <= 4 ? Find(w[1]) : -1,
                anim = object >= 0 ? MagContentOrdinal(w[2], MAG_CONTENT_ANIMATION) : -1, dir = 0;
            if (n == 4) {
                dir = -1;
                for (int k = 0; k < 4; ++k)
                    if (!strcmp(w[3], mag_direction_names[k])) dir = k;
            }
            if (object < 0 || anim < 0 || dir < 0)
                return MagWorldFail(line, "anim name @anim.id [down|left|right|up] (name from this room)");
            int set = MagLoadAnim(MagContentFileAt(MAG_CONTENT_ANIMATION, anim));
            mag_anim_warning[0] = 0; // duran nesnede yurume klibi beklenmez
            if (set < 0) return MagWorldFail(line, MagAnimationError());
            if (mag_prop_anim_count == MAG_PROP_ANIM_LIMIT) return MagWorldFail(line, "anim: at most 128 per room");
            mag_prop_anims[mag_prop_anim_count++] = (MagPropAnim){object, set, dir};
            (void)MagFace(object, (MagDirection)dir);
        } else if (!strcmp(w[0], "body")) {
            // body ad [mass M] [friction F] [bounce B] [fixed] (27.7): nesne govde olur; oyuncu iter, Push firlatir.
            int object = n >= 2 ? Find(w[1]) : -1;
            f32 mass = 1, friction = 600, bounce = 0;
            bool fixed = false, ok = object >= 0;
            for (int k = 2; ok && k < n; ++k) {
                if (!strcmp(w[k], "fixed"))
                    fixed = true;
                else if (k + 1 < n && !strcmp(w[k], "mass"))
                    ok = MagNumber(w[++k], &mass);
                else if (k + 1 < n && !strcmp(w[k], "friction"))
                    ok = MagNumber(w[++k], &friction);
                else if (k + 1 < n && !strcmp(w[k], "bounce"))
                    ok = MagNumber(w[++k], &bounce);
                else
                    ok = false;
            }
            if (!ok || !MagBodyAdd(object, mass, friction, bounce, fixed))
                return MagWorldFail(line, "body name [mass 0.1..1000] [friction px/s2] [bounce 0..1] [fixed] (64 per room)");
        } else if (!strcmp(w[0], "force")) {
            // force alan fx fy [friction YUZDE] (27.7): alandaki govdelere ivme (px/sn^2) ve surtunme carpani.
            int object = n >= 4 && n <= 6 ? Find(w[1]) : -1, id = object >= 0 ? MagObjectIndex(object) : -1;
            f32 fx = 0, fy = 0, fr = 100;
            bool ok = id >= 0 && mag_objects[id].trigger && MagNumber(w[2], &fx) && MagNumber(w[3], &fy) && fabsf(fx) <= 100000 &&
                      fabsf(fy) <= 100000;
            if (ok && n == 6) ok = !strcmp(w[4], "friction") && MagNumber(w[5], &fr) && fr >= 0 && fr <= 1000;
            if (ok && n == 5) ok = false;
            if (!ok || mag_force_count == MAG_FORCE_LIMIT)
                return MagWorldFail(line, "force area fx fy [friction percent] (area from this room, 16 per room)");
            mag_forces[mag_force_count++] = (MagForce){object, fx, fy, (int)fr};
        } else if (!strcmp(w[0], "pit") || !strcmp(w[0], "flee") || !strcmp(w[0], "break")) {
            const char* expected = MagObstacleRecord(w, n);
            if (expected) return MagWorldFail(line, expected);
        } else if (!strcmp(w[0], "talk")) {
            // talk name @dialogue.id: nesne kullanilinca diyalog acilir (kod gerekmez; anlati Project ile yuklenir).
            int object = n == 3 ? Find(w[1]) : -1, slot = -1;
            if (object < 0 || w[2][0] != '@') return MagWorldFail(line, "talk name @dialogue.id (name from this room)");
            for (int k = 0; k < MN_DIALOGUES; ++k)
                if (mag_narrative.enabled && mag_narrative_def.dialogues[k].defined &&
                    !strcmp(mag_narrative_def.dialogues[k].key, w[2] + 1))
                    slot = k;
            if (slot < 0)
                return MagWorldFail(line, mag_narrative.enabled    ? "talk: unknown dialogue"
                                          : mag_narrative_error[0] ? mag_narrative_error
                                                                   : "talk: narrative not loaded"); // asil neden
            if (!MagBindingAdd(object, ON_USE, 3, slot, -1, NULL)) return false;
        } else if (!strcmp(w[0], "mini")) {
            // mini name @mini.id [done Event] [fail Event] [cancel Event] (21.6b: ortak sozlesmenin olaylari)
            int object = n >= 3 ? Find(w[1]) : -1, mini = n >= 3 ? MagContentOrdinal(w[2], MAG_CONTENT_MINI) : -1;
            bool pairs = n >= 3 && (n - 3) % 2 == 0;
            for (int k = 3; pairs && k + 1 < n; k += 2)
                pairs = !strcmp(w[k], "done") || !strcmp(w[k], "fail") || !strcmp(w[k], "cancel");
            if (object < 0 || mini < 0 || !pairs)
                return MagWorldFail(line, "mini name @mini.id [done Event] [fail Event] [cancel Event]");
            if (!MiniTask(object, mini)) return MagWorldFail(line, "mini game not loaded");
            for (int k = 3; k + 1 < n; k += 2)
                if (!MagBindByName(object, w[k][0] == 'd' ? ON_DONE : w[k][0] == 'f' ? ON_FAIL : ON_CANCEL, w[k + 1], line))
                    return false;
        } else if (!strcmp(w[0], "layer")) {
            // layer name back|normal|front: 2.5D cizim katmani (Set(nesne, LAYER, -1/0/1) ile ayni)
            int object = n == 3 ? Find(w[1]) : -1, layer = n == 3 ? (!strcmp(w[2], "back")     ? -1
                                                                     : !strcmp(w[2], "normal") ? 0
                                                                     : !strcmp(w[2], "front")  ? 1
                                                                                               : 2)
                                                                  : 2;
            if (object < 0 || layer == 2 || !Set(object, LAYER, (f32)layer))
                return MagWorldFail(line, "layer name back|normal|front (name from this room)");
        } else if (!strcmp(w[0], "set")) {
            // set name property value
            int object = n == 4 ? Find(w[1]) : -1, property = n == 4 ? MagPropertyByName(w[2]) : -1;
            if (property < 0 && n == 4 && MagStatByName(w[2]) >= 0) property = MAG_STAT_BASE + MagStatByName(w[2]);
            if (property == COLOR && n == 4 && strlen(w[3]) == 6) {
                char* end = NULL;
                unsigned long hex = strtoul(w[3], &end, 16);
                if (end && !*end)
                    a = (f32)hex;
                else
                    a = -1;
            } // renk: RRGGBB
            else if (!MagNumber(w[3], &a))
                object = -1;
            mag_scale_unchecked = property == SCALE;
            bool done = object >= 0 && property >= 0 && Set(object, property, a);
            mag_scale_unchecked = false;
            if (!done) return MagWorldFail(line, "set name property value (color RRGGBB)");
        }
    }
    if (before)
        for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
            MagVoice* v = &mag_audio.voices[i];
            if (v->file[0] && v->loop && (v->flags & MAG_VOICE_POSITIONED) && !mag_emitter_keep[i]) MAG_CLEAR(*v);
        } // onceki odanin konumlu sesleri
    return true;
}
static bool MagRoomExtraRecord(const char* word) {
    static const char* words[] = {
        "title",       "walls",      "position",   "fade",       "music",     "door",      "area",        "on",      "spawn",
        "mini",        "set",        "layer",      "floor",      "talk",      "savepoint", "read",        "map",     "hide",
        "chase",       "look",       "particles",  "transition", "darkness",  "light",     "music_layer", "tiles",   "camera",
        "camera_zoom", "wall_color", "wall_image", "shading",    "partition", "bark",      "ambience",    "emitter", "hud",
        "anim",        "body",       "force",      "wall_face",  "pit",       "flee",      "break",       "cinema",  "mark",
        "when",        "region",     "arena",      "mirror",     "echo",      "sun"};
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
        if (!strcmp(word, words[i])) return true;
    return false;
}
static void MagDataRoomLoad(void);
static void MagDataRoom(void) {
    double begin = MagNowUs();
    MagDataRoomLoad();
    mag_metrics.room_ms = (MagNowUs() - begin) / 1000.0;
    ++mag_metrics.rooms_loaded;
} // olcum (22.2a)
static void MagDataRoomLoad(void) {
    int room = mag_room_next, ordinal = MAG_ROOM_BASE - room;
    const char* file = MagContentFileAt(MAG_CONTENT_ROOM, ordinal);
    mag_room_id = room;
    mag_room_title[0] = 0;
    mag_floor_cache.room = INT_MIN;
    mag_wall_cache.room = INT_MIN;
    mag_echo_cache.room = INT_MIN;
    mag_when_cache.room = INT_MIN;
    MAG_CLEAR(mag_boss_arena);
    memset(&mag_mirror_trail, 0, sizeof(mag_mirror_trail));
    MagTilesInvalidate();
    MagKitEnterRoom(ordinal);
    if (!file) {
        MagWorldFail(0, "room missing from project");
        return;
    }
    memset(mag_party_skip, 0, sizeof(mag_party_skip));
    if (!MagRoomRecords(file, true)) return;
    if (!MagRoomLayout(file)) return;
    if (!MagRoomRecords(file, false)) return;
    MagPartyArrive(); // baska odadan gelen yoldaslar (Eksikler 19)
    MagWhenTick(true);
    if (MagRegionMusic() >= 0) (void)Music(MagRegionMusic());
    // ROOM(AD) olayi: content id room.office -> ROOM_OFFICE.
    char name[72] = "";
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ROOM && ordinal-- == 0)
            MagConstantName(mag_project.entries[i].id, name, sizeof(name));
    void (*enter)(void) = MagEventByName(name);
    int previous = mag_event_self;
    mag_event_self = room;
    if (enter)
        enter();
    else {
        // Oyun dilinde: room OFFICE { ... } -> ROOM_OFFICE fonksiyonu.
        int function = mag_script_state.active == 1 ? MlFind(&mag_script_program, name) : -1;
        if (function >= 0 && mag_script_program.functions[function].event) (void)MagScriptCall(function);
    }
    mag_event_self = previous;
    MagRoomEvents(room, ON_ENTER);
    MagWhenTick(true); // giris olayi deger yazmis olabilir
}
// Kapi gecisi: Interact'teki menzil denetimi istege bagli (Go(kapi) olay icinden cagrilir).
static bool MagTravelDoor(int door, bool check_range) {
    int id = MagObjectIndex(door);
    if (id < 0 || id >= mag_prop_count || !mag_doors[id].active || !mag_player.active || Talking() || MagTransitioning())
        return false;
    if (check_range) {
        MagProp* p = &mag_props[id];
        f32 x = mag_player.x + mag_player.width * 0.5f, y = mag_player.y + mag_player.height;
        f32 dx = x - Clamp(x, p->x, p->x + p->w), dy = y - Clamp(y, p->y, p->y + p->d), range = mag_use_range * MagBodyScale();
        if (dx * dx + dy * dy > range * range) return false;
    }
    if (!MagRequestRoom(mag_doors[id].target, mag_doors[id].room)) return false;
    mag_travel_pending = true;
    mag_travel_side = mag_doors[id].side;
    mag_travel_from = mag_room_current;
    mag_travel_from_room = mag_room_id;
    mag_travel_offset = mag_doors[id].offset;
    mag_travel_x = mag_room_x;
    mag_travel_y = mag_room_y;
    if (mag_travel_side == SIDE_LEFT || mag_travel_side == SIDE_RIGHT) {
        mag_travel_x += mag_travel_side == SIDE_RIGHT ? mag_world_w : 0;
        mag_travel_y += mag_doors[id].offset;
    } else {
        mag_travel_x += mag_doors[id].offset;
        mag_travel_y += mag_travel_side == SIDE_BOTTOM ? mag_world_h : 0;
    }
    return true;
}
bool Travel(int door) {
    return MagTravelDoor(door, true);
}
