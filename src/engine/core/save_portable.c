// Tasinabilir kayit (Eksikler 2b): oyun guncellenince oyuncunun kaydi acilsin. Kayit dosyasi iki sey tasir: tam anlik
// goruntu (ayni surumde birebir devam, geri sarma) ve bu dosyanin yazdigi metin (ilerleme ADLARIYLA: bayrak, sayac, esya,
// gorev, kullanilmis secenek, gezilen oda, degisen hucre, betik degiskenleri, zamanlayicilar, oyuncunun yeri ve ozellikleri).
// Icerik ya da motor durumu degistiyse yukleme metni kullanir: yeni icerikle Start calisir, ilerleme adla ustune yazilir,
// kayitli odaya yeniden girilir (dusman ve nesneler odanin ilk halindedir; gecmis bastan baslar). Yeni surumde olmayan ad
// atlanir, yeni surumde eklenen ad Start'in verdigi degerde kalir. Game_api.c'de screens.c sonrasi.
enum { MAG_PORT_F32, MAG_PORT_INT, MAG_PORT_BOOL };
// Oyuncu ozellikleri: kayitta deger ve o surumun Start sonrasi tabani durur. Deger tabandan farkliysa oyunda degismistir
// (guclenme, ayar) ve korunur; ayniysa yeni surumun tabani gecerlidir (denge degisikligi eski kayda da ulasir).
static const struct {
    const char* name;
    void* at;
    int kind;
} mag_portable_props[] = {
    {"walk_speed", &mag_player.walk_speed, MAG_PORT_F32},   {"run_speed", &mag_player.run_speed, MAG_PORT_F32},
    {"jump_height", &mag_player.jump_height, MAG_PORT_F32}, {"player_width", &mag_player.width, MAG_PORT_F32},
    {"player_height", &mag_player.height, MAG_PORT_F32},    {"player_color", &mag_player.color, MAG_PORT_INT},
    {"player_palette", &mag_player.palette, MAG_PORT_INT},  {"combat", &mag_combat_enabled, MAG_PORT_BOOL},
    {"max_health", &mag_max_health, MAG_PORT_INT},          {"max_stamina", &mag_max_stamina, MAG_PORT_INT},
    {"attack_power", &mag_attack_power, MAG_PORT_INT},      {"weapon", &mag_weapon, MAG_PORT_INT},
    {"attack_button", &mag_attack_button, MAG_PORT_INT},    {"dodge_button", &mag_dodge_button, MAG_PORT_INT},
    {"aim_mouse", &mag_aim_mouse, MAG_PORT_BOOL},           {"combo_reach", &mag_melee.reach_bonus, MAG_PORT_INT},
    {"combo_speed", &mag_melee.speed_bonus, MAG_PORT_INT},  {"combo_angle", &mag_melee.angle_bonus, MAG_PORT_INT},
    {"dash_locked", &mag_melee.dash_locked, MAG_PORT_BOOL}, {"text_speed", &mag_present.cps, MAG_PORT_INT},
    {"ui_scale", &mag_widgets.scale, MAG_PORT_INT},         {"volume_effects", &mag_audio.target[0], MAG_PORT_INT},
    {"volume_music", &mag_audio.target[1], MAG_PORT_INT},   {"volume_ambience", &mag_audio.target[2], MAG_PORT_INT},
    {"volume_ui", &mag_audio.target[3], MAG_PORT_INT},
};
enum { MAG_PORT_PROPS = sizeof(mag_portable_props) / sizeof(mag_portable_props[0]), MAG_PORT_KEYS = 32 };
_Static_assert(sizeof(mag_weapon) == sizeof(int) && sizeof(mag_attack_button) == sizeof(int), "enum boyu int");
// Start sonrasi taban (durum degil: her Start'ta yeniden yazilir).
static struct {
    double props[MAG_PORT_PROPS];
    int keys[MAG_PORT_KEYS];
    char animation[256], jobs[ML_JOBS][64];
    int job_count;
} mag_portable_base;
static double MagPortableGet(int i) {
    const void* p = mag_portable_props[i].at;
    if (mag_portable_props[i].kind == MAG_PORT_F32) return (double)*(const f32*)p;
    if (mag_portable_props[i].kind == MAG_PORT_BOOL) return *(const bool*)p ? 1.0 : 0.0;
    return (double)*(const int*)p;
}
static void MagPortableSet(int i, double v) {
    void* p = mag_portable_props[i].at;
    if (mag_portable_props[i].kind == MAG_PORT_F32)
        *(f32*)p = (f32)v;
    else if (mag_portable_props[i].kind == MAG_PORT_BOOL)
        *(bool*)p = v != 0;
    else
        *(int*)p = (int)v;
}
static const char* MagPortableAnimation(void) {
    return mag_player_pose.enabled && mag_player_pose.set >= 0 && mag_player_pose.set < mag_anim_set_count
               ? mag_anim_sets[mag_player_pose.set].file
               : "";
}
// MagSimulate, Start biter bitmez cagirir.
static void MagPortableBase(void) {
    for (int i = 0; i < MAG_PORT_PROPS; ++i) mag_portable_base.props[i] = MagPortableGet(i);
    memcpy(mag_portable_base.keys, mag_widgets.bindings, sizeof(mag_portable_base.keys));
    strcpy_s(mag_portable_base.animation, sizeof(mag_portable_base.animation), MagPortableAnimation());
    mag_portable_base.job_count = 0;
    for (int i = 0; mag_script_state.active == 1 && i < ML_JOBS; ++i)
        if (mag_script_state.jobs[i].function >= 0)
            strcpy_s(mag_portable_base.jobs[mag_portable_base.job_count++], 64,
                     mag_script_program.functions[mag_script_state.jobs[i].function].sig.name);
}

typedef struct {
    char* text;
    size_t used, room;
    bool failed;
} MagPortableBuf;
static void MagPortableAdd(MagPortableBuf* b, const char* format, ...) {
    if (b->failed) return;
    for (;;) {
        va_list args;
        va_start(args, format);
        int n = b->text ? vsnprintf(b->text + b->used, b->room - b->used, format, args) : -1;
        va_end(args);
        if (b->text && n < 0) {
            b->failed = true;
            return;
        }
        if (b->text && (size_t)n < b->room - b->used) {
            b->used += (size_t)n;
            return;
        }
        size_t room = b->room ? b->room * 2 : 16384;
        char* next = realloc(b->text, room);
        if (!next) {
            b->failed = true;
            return;
        }
        b->text = next;
        b->room = room;
    }
}
// Icerik kimligi (item.key); siradaki icerik project.mag'de yoksa "#sira".
static const char* MagPortableId(MagContentType type, int ordinal) {
    static char text[80];
    for (int i = 0, k = ordinal; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == type && k-- == 0) return mag_project.entries[i].id;
    sprintf_s(text, sizeof(text), "#%d", ordinal);
    return text;
}
static int MagPortableOrdinal(const char* id, MagContentType type, int limit) {
    int n = id[0] == '#' ? atoi(id + 1) : MagContentOrdinal(id, type);
    // "#5" yalniz yeni surumde de adsiz olan sira icin gecerlidir (adli bir esyanin yerine yazilmaz).
    if (id[0] == '#' && MagContentFileAt(type, n)) return -1;
    return n >= 0 && n < limit ? n : -1;
}
static void MagPortableText(MagPortableBuf* b, const char* text) { // satir sonu ve ters bolu kacislarla
    for (const char* p = text; *p; ++p) {
        if (*p == '\\')
            MagPortableAdd(b, "\\\\");
        else if (*p == '\n')
            MagPortableAdd(b, "\\n");
        else if (*p == '\r')
            MagPortableAdd(b, "\\r");
        else
            MagPortableAdd(b, "%c", *p);
    }
}
static const char* MagPortableAnimId(const char* file) {
    static char text[80];
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ANIMATION && !strcmp(mag_project.entries[i].file, file)) {
            sprintf_s(text, sizeof(text), "@%s", mag_project.entries[i].id);
            return text;
        }
    return file;
}
static void MagPortableTrack(MagPortableBuf* b, const char* word, int bus) {
    const MagVoice* t = MagTrack(bus);
    for (int i = 0; t && i < MAG_SOUND_LIMIT; ++i)
        if (!strcmp(mag_sound_bindings[i], t->file)) {
            MagPortableAdd(b, "%s %s\n", word, MagPortableId(MAG_CONTENT_SOUND, i));
            return;
        }
}
static const char* MagPortableEvent(void (*action)(void)) {
    for (int i = 0; i < mag_event_def_count; ++i)
        if (mag_event_defs[i].action == action) return mag_event_defs[i].name;
    return NULL;
}
static void MagPortableScript(MagPortableBuf* b) {
    const MlProgram* p = &mag_script_program;
    const MlState* s = &mag_script_state;
    for (int i = 0; i < p->global_count; ++i) {
        MlValue v = s->globals[i];
        if (v.type == ML_STRING) {
            if (v.n < 0 || v.n >= p->strings_count) continue;
            MagPortableAdd(b, "global %d %s ", v.type, p->globals[i]);
            MagPortableText(b, p->strings[v.n]);
            MagPortableAdd(b, "\n");
        } else if (v.type == ML_OBJECT && v.n <= MAG_ROOM_BASE)
            MagPortableAdd(b, "global %d %s %s\n", v.type, p->globals[i],
                           MagPortableId(MAG_CONTENT_ROOM, MAG_ROOM_BASE - (int)v.n));
        else if (v.type == ML_OBJECT && v.n >= 0) {
            const char* name = "";
            for (int k = 0; k < mag_layout_count; ++k)
                if (mag_layout_handles[k] == (int)v.n && Exists((int)v.n)) name = mag_layout_names[k];
            MagPortableAdd(b, "global %d %s =%s\n", v.type, p->globals[i], name);
        } else
            MagPortableAdd(b, "global %d %s %lld\n", v.type, p->globals[i], (long long)v.n);
    }
    for (int i = 0; i < ML_JOBS; ++i) {
        const MlJob* j = &s->jobs[i];
        if (j->function < 0) continue;
        int64_t left = j->due - (int64_t)mag_game_ticks;
        MagPortableAdd(b, "job %s %lld %lld\n", p->functions[j->function].sig.name, (long long)(left > 0 ? left : 0),
                       (long long)j->period);
    }
    for (int i = 0; i < mag_portable_base.job_count; ++i) MagPortableAdd(b, "startjob %s\n", mag_portable_base.jobs[i]);
}
static char* MagPortableWrite(size_t* bytes) {
    MagPortableBuf b = {0};
    MagPortableAdd(&b, "MAGSAVE 1\ngame %s\n", mag_save_identity);
    MagPortableAdd(&b, "clock %llu %llu %llu\nrandom %u\nstory %lld %u\n", (unsigned long long)mag_game_ticks,
                   (unsigned long long)mag_visual_ticks, (unsigned long long)mag_sim_tick, mag_random_state,
                   (long long)mag_story.time_ms, mag_story.stage_id);
    for (int i = 0; i < MAG_STATE_LIMIT; ++i) {
        if (i < mag_project.flag_count)
            MagPortableAdd(&b, "flag %s %d\n", mag_project.flags[i], mag_game_state.flags[i] ? 1 : 0);
        else if (mag_game_state.flags[i])
            MagPortableAdd(&b, "flag #%d 1\n", i);
        if (i < mag_project.value_count)
            MagPortableAdd(&b, "value %s %lld\n", mag_project.values[i], (long long)mag_game_state.values[i]);
        else if (mag_game_state.values[i])
            MagPortableAdd(&b, "value #%d %lld\n", i, (long long)mag_game_state.values[i]);
    }
    for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
        if (mag_items[i].defined || mag_item_amounts[i])
            MagPortableAdd(&b, "item %s %d\n", MagPortableId(MAG_CONTENT_ITEM, i), mag_item_amounts[i]);
    for (int i = 0; i < MAG_KIT_ROOMS; ++i)
        if (mag_kit.visited[i]) MagPortableAdd(&b, "visit %s\n", MagPortableId(MAG_CONTENT_ROOM, i));
    for (int i = 0; i < mag_tile_state.count; ++i) {
        const MagTileEdit* e = &mag_tile_state.edits[i];
        MagPortableAdd(&b, "tile %s %d %d %d %d\n", MagPortableId(MAG_CONTENT_ROOM, e->room), e->layer, e->column, e->row,
                       e->tile);
    }
    for (int i = 0; i < mag_kept_count; ++i) MagPortableAdd(&b, "kept %u\n", mag_kept[i]); // kirik kalan nesneler
    for (int i = 0; i < mag_party_count; ++i) { // yoldaslar (Eksikler 19)
        const MagCompanion* c = &mag_party[i];
        const int slot = c->object ? MagObjectSlot(c->object) : -1;
        const char* home = MagPortableId(MAG_CONTENT_ROOM, c->home - 1);
        const char* at = c->room ? MagPortableId(MAG_CONTENT_ROOM, c->room - 1) : "-";
        const char* kind = c->tpl >= 0 ? MagPortableId(MAG_CONTENT_TEMPLATE, c->tpl) : "-";
        if (home && at && kind)
            MagPortableAdd(&b, "companion %s %d %s %s %s %d %g %g\n", c->name, c->mode, home, at, kind,
                           slot >= 0 ? mag_enemies[slot].life : c->life, (double)(slot >= 0 ? mag_props[slot].x : c->x),
                           (double)(slot >= 0 ? mag_props[slot].y : c->y));
    }
    // Hikaye (Eksikler 7): oynanisin kimligi ve sayaclari, gorulen ipuclari, defter notlari.
    MagPortableAdd(&b, "run %016llx %lld", (unsigned long long)mag_tale.run, (long long)mag_tale.steps);
    for (int i = 0; i < MAG_COUNTS; ++i) MagPortableAdd(&b, " %s %lld", mag_count_names[i], (long long)mag_tale.counts[i]);
    MagPortableAdd(&b, "\n");
    for (int i = 0; i < mag_tale.seen_count; ++i) MagPortableAdd(&b, "tip %016llx\n", (unsigned long long)mag_tale.seen[i]);
    if (mag_cinema.asset && !mag_cinema.closing) // yarim kalan sahne: yuklenince kalan isaretleri uygulanir (atlanmis gibi)
        MagPortableAdd(&b, "playing %s %d\n", mag_project.entries[mag_cinema.asset - 1].id,
                       mag_cinema.next - (mag_cinema.wait == MAG_CC_CHOICE || mag_cinema.wait == MAG_CC_TALK));
    for (int i = 0; i < mag_cinema.seen_count; ++i) MagPortableAdd(&b, "scene %016llx\n", (unsigned long long)mag_cinema.seen[i]);
    for (int i = 0; i < mag_tale.note_count; ++i) {
        char row[MAG_NOTE_BYTES * 2];
        int n = 0;
        for (const char* c = mag_tale.notes[i].text; *c; ++c)
            if (*c == '\n')
                row[n++] = '\\', row[n++] = 'n';
            else
                row[n++] = *c;
        row[n] = 0;
        MagPortableAdd(&b, "note %016llx %s\n", (unsigned long long)mag_tale.notes[i].source, row);
    }
    if (mag_narrative.enabled == 1) {
        for (int i = 0; i < MN_QUESTS; ++i)
            if (mag_narrative_def.quests[i].defined)
                MagPortableAdd(&b, "quest %s %d %d\n", mag_narrative_def.quests[i].key, mag_narrative.quests[i].status,
                               mag_narrative.quests[i].step);
        for (int i = 0; i < mag_narrative_def.choices_count; ++i)
            if (mag_narrative.used[i])
                MagPortableAdd(&b, "used %016llx\n", (unsigned long long)mag_narrative_def.choices[i].stable);
    }
    for (int i = 0; i < MAG_PORT_PROPS; ++i)
        MagPortableAdd(&b, "prop %s %.9g %.9g\n", mag_portable_props[i].name, MagPortableGet(i), mag_portable_base.props[i]);
    for (int i = 0; i < MAG_PORT_KEYS; ++i)
        MagPortableAdd(&b, "key %d %d %d\n", i, mag_widgets.bindings[i], mag_portable_base.keys[i]);
    // Statlar ve yetenekler adla (Eksikler 6): degeri degisenler; oyunun yeni surumunde baslangic degisirse degismeyen yenisini alir.
    for (int i = 0; i < mag_project.stat_count; ++i) {
        const MagStatDef* d = &mag_project.stats[i];
        f32 now = MagStatGet(PLAYER, i);
        if (d->role != MAG_ROLE_HEALTH && d->role != MAG_ROLE_DAMAGE && now != d->start)
            MagPortableAdd(&b, "stat %s %.9g\n", d->name, (double)now);
    }
    for (int i = 0; i < mag_project.ability_count; ++i)
        MagPortableAdd(&b, "ability %s %d %d\n", mag_project.abilities[i].name, mag_hero.ability[i].charges,
                       mag_hero.ability[i].off ? 1 : 0);
    for (int i = 0; i < mag_project.region_count; ++i) // Eksikler 16: degisen hiz (deger sayaclarda)
        if (mag_regions[i].percent)
            MagPortableAdd(&b, "region %s %d\n", mag_project.regions[i].name, mag_regions[i].percent + 100);
    if (mag_hero.type) MagPortableAdd(&b, "damage_type %s\n", mag_project.damages[mag_hero.type - 1].name);
    if (mag_hero.taken) MagPortableAdd(&b, "damage_taken %.9g\n", (double)mag_hero.taken + 100);
    if (strcmp(MagPortableAnimation(), mag_portable_base.animation) && MagPortableAnimation()[0])
        MagPortableAdd(&b, "animation %s\n", MagPortableAnimId(MagPortableAnimation()));
    MagPortableAdd(&b, "health %d %d\nstamina %.9g %d\n", mag_health, mag_max_health, (double)mag_stamina, mag_max_stamina);
    MagPortableTrack(&b, "music", AUDIO_MUSIC);
    MagPortableTrack(&b, "ambience", AUDIO_AMBIENCE);
    // Gecis surerken kaydedildiyse hedef oda yazilir; oyuncu o odanin girisinde baslar.
    void (*build)(void) = mag_room_pending ? mag_room_pending : mag_room_current;
    if (build == MagDataRoom)
        MagPortableAdd(&b, "room %s\n",
                       MagPortableId(MAG_CONTENT_ROOM, MAG_ROOM_BASE - (mag_room_pending ? mag_room_next : mag_room_id)));
    else if (build)
        MagPortableAdd(&b, "croom %016llx\n", (unsigned long long)MagStableAction(build));
    if (mag_player.active && !mag_room_pending)
        MagPortableAdd(&b, "player %.9g %.9g %d\n", (double)mag_player.x, (double)mag_player.y, mag_direction);
    if (mag_script_state.active == 1) MagPortableScript(&b);
    for (int i = 0; i < mag_binding_count; ++i) { // oda nesnelerinin olaylari odayla yeniden baglanir
        const MagBinding* on = &mag_bindings[i];
        if (!on->active || on->object >= 0 || on->builtin) continue;
        const char* name = on->action        ? MagPortableEvent(on->action)
                           : on->script >= 0 ? mag_script_program.functions[on->script].sig.name
                                             : NULL;
        if (!name) continue;
        if (on->object <= MAG_ROOM_BASE)
            MagPortableAdd(&b, "on %s", MagPortableId(MAG_CONTENT_ROOM, MAG_ROOM_BASE - on->object));
        else
            MagPortableAdd(&b, "on %d", on->object);
        MagPortableAdd(&b, " %d %d %s\n", on->kind, on->action ? 1 : 0, name);
    }
    if (mag_user_state && mag_user_state != &mag_default_state) { // C oyununun State() bellegi
        MagPortableAdd(&b, "state %d %d\n", mag_user_version, mag_user_bytes);
        for (int i = 0; i < mag_user_bytes; ++i) {
            if (i % 32 == 0) MagPortableAdd(&b, "%sdata ", i ? "\n" : "");
            MagPortableAdd(&b, "%02x", ((const u8*)mag_user_state)[i]);
        }
        MagPortableAdd(&b, "\n");
    }
    MagPortableAdd(&b, "end\n");
    if (b.failed) {
        free(b.text);
        return NULL;
    }
    *bytes = b.used;
    return b.text;
}

static char* MagPortableWord(char** at) { // sonraki sozcuk; satirin kalani *at'te
    char* p = *at;
    while (*p == ' ') ++p;
    char* word = p;
    while (*p && *p != ' ') ++p;
    if (*p) *p++ = 0;
    *at = p;
    return word;
}
static void MagPortableUnescape(char* text) {
    char* out = text;
    for (const char* p = text; *p; ++p) {
        if (*p == '\\' && p[1]) {
            ++p;
            *out++ = *p == 'n' ? '\n' : *p == 'r' ? '\r' : *p;
        } else
            *out++ = *p;
    }
    *out = 0;
}
static int MagPortableGlobal(const char* name, int type) {
    for (int i = 0; mag_script_state.active == 1 && i < mag_script_program.global_count; ++i)
        if (mag_script_program.global_types[i] == type && !strcmp(mag_script_program.globals[i], name)) return i;
    return -1;
}
static void MagPortableSetGlobal(char* at, bool after_room) {
    int type = atoi(MagPortableWord(&at));
    int i = MagPortableGlobal(MagPortableWord(&at), type);
    if (i < 0) return; // yeni surumde yok ya da turu degisti: baslangic degeri kalir
    MlValue* v = &mag_script_state.globals[i];
    bool handle = type == ML_OBJECT && at[0] == '=';
    if (after_room) { // adli oda nesnesi: oda olayi degiskeni kendisi vermediyse
        if (!handle || !at[1] || v->n >= 0) return;
        for (int k = 0; k < mag_layout_count; ++k)
            if (!strcmp(mag_layout_names[k], at + 1) && Exists(mag_layout_handles[k])) v->n = mag_layout_handles[k];
        return;
    }
    if (handle)
        v->n = -1;
    else if (type == ML_STRING) {
        MagPortableUnescape(at);
        int64_t text = MagScriptIntern(at);
        if (text >= 0) v->n = text;
    } else if (type == ML_OBJECT && strchr(at, '.')) {
        int room = MagContentOrdinal(at, MAG_CONTENT_ROOM);
        v->n = room >= 0 ? MAG_ROOM_BASE - room : -1;
    } else {
        long long n = strtoll(at, NULL, 10);
        if (type != ML_BOOL || n == 0 || n == 1) v->n = n;
    }
}
static int MagPortableFunction(const char* name) {
    int fn = mag_script_state.active == 1 ? MlFind(&mag_script_program, name) : -1;
    return fn >= 0 && !mag_script_program.functions[fn].sig.argc && mag_script_program.functions[fn].sig.type == ML_VOID ? fn
                                                                                                                         : -1;
}
static void MagPortableJob(char* at) {
    int fn = MagPortableFunction(MagPortableWord(&at));
    long long left = strtoll(MagPortableWord(&at), NULL, 10), period = strtoll(MagPortableWord(&at), NULL, 10);
    if (fn < 0 || left < 0 || period < 0 || period > 5184000 || mag_script_state.order >= INT_MAX / ML_JOBS) return;
    for (int slot = 0; slot < ML_JOBS; ++slot)
        if (mag_script_state.jobs[slot].function < 0) {
            int64_t order = ++mag_script_state.order;
            mag_script_state.jobs[slot] =
                (MlJob){fn, (int)(order * ML_JOBS + slot), (int64_t)mag_game_ticks + left, period, order};
            return;
        }
}
static void MagPortableQuest(char* at) {
    const char* key = MagPortableWord(&at);
    int status = atoi(MagPortableWord(&at)), step = atoi(MagPortableWord(&at));
    for (int i = 0; mag_narrative.enabled == 1 && i < MN_QUESTS; ++i) {
        const MnQuest* q = &mag_narrative_def.quests[i];
        if (!q->defined || strcmp(q->key, key) || status < 0 || status > 3 || step < 0) continue;
        MnQuestState* s = &mag_narrative.quests[i];
        s->status = status;
        s->rewards = status == 2 ? 1 : 0;
        s->step = !status ? 0 : status == 2 ? q->steps : step < q->steps ? step : q->steps > 0 ? q->steps - 1 : 0;
        return;
    }
}
static void MagPortableTile(char* at) {
    int room = MagPortableOrdinal(MagPortableWord(&at), MAG_CONTENT_ROOM, MAG_CONTENT_LIMIT), v[4];
    for (int k = 0; k < 4; ++k) v[k] = atoi(MagPortableWord(&at));
    if (room < 0 || v[0] < 0 || v[0] >= 8 || v[1] < 0 || v[1] >= 512 || v[2] < 0 || v[2] >= 512 || v[3] < -1 || v[3] >= 1024 ||
        mag_tile_state.count >= MAG_TILE_EDITS)
        return;
    MagTileEdit edit = {0};
    edit.room = (short)room;
    edit.layer = (short)v[0];
    edit.column = (short)v[1];
    edit.row = (short)v[2];
    edit.tile = (short)v[3];
    mag_tile_state.edits[mag_tile_state.count++] = edit;
}
static void MagPortableOn(char* at) {
    const char* who = MagPortableWord(&at);
    int kind = atoi(MagPortableWord(&at)), native = atoi(MagPortableWord(&at));
    const char* name = MagPortableWord(&at);
    int room = strchr(who, '.') ? MagContentOrdinal(who, MAG_CONTENT_ROOM) : -1;
    int object = strchr(who, '.') ? (room >= 0 ? MAG_ROOM_BASE - room : 0) : atoi(who);
    if (object >= 0) return;
    void (*action)(void) = native ? MagEventByName(name) : NULL;
    int script = native ? -1 : MagPortableFunction(name);
    if (action || script >= 0) (void)MagBindingAdd(object, kind, 0, 0, script, action);
}
static void MagPortableProp(char* at) {
    const char* name = MagPortableWord(&at);
    double value = strtod(MagPortableWord(&at), NULL), base = strtod(MagPortableWord(&at), NULL);
    if (value == base || !isfinite(value) || fabs(value) > 16777215.0) return;
    for (int i = 0; i < MAG_PORT_PROPS; ++i)
        if (!strcmp(mag_portable_props[i].name, name)) MagPortableSet(i, value);
}
static void MagPortableKey(char* at) {
    int i = atoi(MagPortableWord(&at)), value = atoi(MagPortableWord(&at)), base = atoi(MagPortableWord(&at));
    if (value != base && i >= 0 && i < MAG_PORT_KEYS && value >= -1 && value < KEY_COUNT) mag_widgets.bindings[i] = value;
}
static int MagPortableSlot(const char* name, char names[][32], int count) {
    if (name[0] == '#') {
        int n = atoi(name + 1);
        return n >= count && n < MAG_STATE_LIMIT ? n : -1;
    }
    for (int i = 0; i < count; ++i)
        if (!strcmp(names[i], name)) return i;
    return -1;
}
// Bellegin tamami okunamazsa hicbir sey yazilmaz.
static bool MagPortableState(char** lines, int count, int at) {
    char* p = lines[at] + 6;
    int version = atoi(MagPortableWord(&p)), bytes = atoi(MagPortableWord(&p)), used = 0;
    if (!mag_user_state || mag_user_state == &mag_default_state) return true; // yeni surum State kullanmiyor
    u8* data = bytes > 0 && bytes <= 65536 ? calloc(1, 65536) : NULL;
    if (!data) return MagSaveFail("SAVED GAME STATE INVALID");
    for (int i = at + 1; i < count && !strncmp(lines[i], "data ", 5); ++i)
        for (const char* h = lines[i] + 5; h[0] && h[1] && used < bytes; h += 2) {
            char pair[3] = {h[0], h[1], 0};
            data[used++] = (u8)strtoul(pair, NULL, 16);
        }
    bool ok = used == bytes;
    if (ok && version == mag_user_version && bytes == mag_user_bytes)
        memcpy(mag_user_state, data, (size_t)bytes);
    else if (ok) {
        ok = false;
        u8* next = calloc(1, 65536);
        for (int i = 0; next && i < mag_migration_count; ++i)
            if (mag_migrations[i].version == version) {
                ok = mag_migrations[i].convert(data, bytes, next, mag_user_bytes);
                if (ok) memcpy(mag_user_state, next, (size_t)mag_user_bytes);
                break;
            }
        free(next);
    }
    free(data);
    int none = -1; // nesne ve is baglantilari: eski odanin tutamaclari artik yok
    for (int i = 0; ok && i < mag_saved_link_count; ++i)
        memcpy((u8*)mag_user_state + mag_saved_links[i].offset, &none, sizeof(none));
    return ok ? true : MagSaveFail("GAME STATE VERSION NEEDS SaveMigration");
}
static void MagPortablePlace(f32 x, f32 y, int direction) {
    if (!mag_player.active || !isfinite(x) || !isfinite(y)) return;
    // Oda degistiyse kayitli yer bir engelin icinde kalabilir: en yakin serbest yer (obstacles.c), yoksa giris.
    if (!MagPlayerNearest(&x, &y)) return;
    (void)Player(x, y);
    if (direction >= 0 && direction <= 3) mag_direction = direction;
}
static void MagPortableEnter(void (*build)(void), int room) {
    static GameInput quiet;
    f32 fade = mag_fade_seconds;
    mag_room_current = NULL; // onceki odanin cikis olayi ve kararma yok
    mag_room_pending = build;
    mag_room_next = room;
    mag_travel_pending = false;
    mag_fade_seconds = mag_fade_amount = 0;
    mag_fade_phase = 0;
    mag_input = &quiet;
    mag_delta_time = 0;
    (void)MagApplyRoom(0);
    mag_input = NULL;
    if (mag_fade_seconds == 0) mag_fade_seconds = fade;
}
// Kayit metninden yukler. Basarisizsa false (MagSaveError yazilir); cagiran eski durumu geri koyar (save_service.c).
static bool MagPortableLoad(char* text, int width, int height) {
    int count = 0, room_line = -1, player_line = -1, health_line = -1, stamina_line = -1;
    for (char* p = text; *p; ++p) count += *p == '\n';
    char** lines = calloc((size_t)count + 1, sizeof(char*));
    if (!lines) return MagSaveFail("PORTABLE SAVE MEMORY FAILED");
    count = 0;
    for (char* p = text; *p;) {
        char* end = strchr(p, '\n');
        if (!end) break;
        *end = 0;
        lines[count++] = p;
        p = end + 1;
    }
    if (count < 3 || strcmp(lines[0], "MAGSAVE 1") || strncmp(lines[1], "game ", 5) || strcmp(lines[count - 1], "end")) {
        free(lines);
        return MagSaveFail("PORTABLE SAVE INCOMPLETE");
    }
    if (strcmp(lines[1] + 5, mag_save_identity)) {
        free(lines);
        return MagSaveFail("SAVE BELONGS TO ANOTHER GAME");
    }
    char language[sizeof(mag_language)];
    strcpy_s(language, sizeof(language), mag_language); // dil ve secenekler oyuncunun simdiki secimidir
    int options[MAG_OPTIONS];
    memcpy(options, mag_options, sizeof(options));
    mag_start_only = true;
    MagInitialize(width, height);
    mag_start_only = false;
    if (language[0] && strcmp(language, mag_language)) (void)Language(language);
    memcpy(mag_options, options, sizeof(options));
    if (mag_script_error.text[0]) {
        free(lines);
        return MagSaveFail("NEW GAME VERSION FAILS IN Start - SAVE NOT LOADED");
    }
    // Start'in acilis akisi (ekran, konusma, ara sahne, bekleyen olay) kayitli oyunda surmez.
    void (*start_build)(void) = mag_room_pending;
    int start_room = mag_room_next;
    mag_room_pending = NULL;
    mag_screen.count = 0;
    mag_dialog[0] = 0;
    MagTaleState blank = {.run = mag_tale.run};
    mag_tale = blank; // sayaclar, ipuclari ve notlar kayittan gelir
    MagResetCinema(); // bir kez oynanan sahneler de
    mag_mini = -1;
    mag_cutscene = false;
    memset(&mag_camera_pan, 0, sizeof(mag_camera_pan));
    mag_narrative.dialogue = mag_narrative.node = -1;
    mag_inventory_open = mag_inventory_visible = false;
    MlJob fresh[ML_JOBS];
    int fresh_count = 0;
    for (int i = 0; i < ML_FIBERS; ++i) mag_script_state.fibers[i].function = -1;
    for (int i = 0; i < ML_JOBS; ++i) {
        if (mag_script_state.jobs[i].function >= 0) fresh[fresh_count++] = mag_script_state.jobs[i];
        mag_script_state.jobs[i].function = -1;
    }
    (void)StopAudio(AUDIO_MUSIC);
    (void)StopAudio(AUDIO_AMBIENCE);
    for (int i = mag_project.flag_count; i < MAG_STATE_LIMIT; ++i) mag_game_state.flags[i] = false;
    for (int i = mag_project.value_count; i < MAG_STATE_LIMIT; ++i) mag_game_state.values[i] = 0;
    void (*build)(void) = NULL;
    int room = 0, playing = -1, playing_next = 0;
    bool ok = true;
    for (int i = 2; ok && i < count - 1; ++i) {
        char* at = lines[i];
        if (!strncmp(at, "global ", 7)) { // oda sonrasi bir kez daha okunur: kopyada ayristir
            char* copy = _strdup(at + 7);
            if (copy) MagPortableSetGlobal(copy, false);
            free(copy);
            continue;
        }
        if (!strncmp(at, "state ", 6)) {
            ok = MagPortableState(lines, count, i);
            continue;
        }
        const char* word = MagPortableWord(&at);
        if (!strcmp(word, "clock")) {
            mag_game_ticks = strtoull(MagPortableWord(&at), NULL, 10);
            mag_visual_ticks = strtoull(MagPortableWord(&at), NULL, 10);
            mag_sim_tick = strtoull(MagPortableWord(&at), NULL, 10);
            ok = mag_game_ticks <= (uint64_t)(INT64_MAX / 1000) * 60 && mag_visual_ticks <= (uint64_t)(INT64_MAX / 1000) * 60;
            if (!ok) (void)MagSaveFail("PORTABLE SAVE CLOCK INVALID");
        } else if (!strcmp(word, "random"))
            mag_random_state = (u32)strtoul(MagPortableWord(&at), NULL, 10);
        else if (!strcmp(word, "story")) {
            long long ms = strtoll(MagPortableWord(&at), NULL, 10);
            u32 stage = (u32)strtoul(MagPortableWord(&at), NULL, 10);
            if (ms >= 0 && stage) mag_story = (StoryState){ms, stage};
        } else if (!strcmp(word, "flag")) {
            int id = MagPortableSlot(MagPortableWord(&at), mag_project.flags, mag_project.flag_count);
            if (id >= 0) mag_game_state.flags[id] = atoi(MagPortableWord(&at)) != 0;
        } else if (!strcmp(word, "value")) {
            int id = MagPortableSlot(MagPortableWord(&at), mag_project.values, mag_project.value_count);
            if (id >= 0) mag_game_state.values[id] = strtoll(MagPortableWord(&at), NULL, 10);
        } else if (!strcmp(word, "item")) {
            int id = MagPortableOrdinal(MagPortableWord(&at), MAG_CONTENT_ITEM, MAG_ITEM_LIMIT);
            int amount = atoi(MagPortableWord(&at));
            if (id >= 0 && mag_items[id].defined && amount >= 0 && amount <= MAG_ITEM_MAX) mag_item_amounts[id] = amount;
        } else if (!strcmp(word, "visit")) {
            int id = MagPortableOrdinal(MagPortableWord(&at), MAG_CONTENT_ROOM, MAG_KIT_ROOMS);
            if (id >= 0) mag_kit.visited[id] = true;
        } else if (!strcmp(word, "kept")) {
            u32 key = (u32)strtoul(MagPortableWord(&at), NULL, 10);
            if (key && !MagBreakKept(key) && mag_kept_count < MAG_KEEP_LIMIT) mag_kept[mag_kept_count++] = key;
        } else if (!strcmp(word, "companion")) { // Eksikler 19
            MagCompanion c = {0};
            strncpy_s(c.name, sizeof(c.name), MagPortableWord(&at), _TRUNCATE);
            c.mode = atoi(MagPortableWord(&at));
            c.home = MagPortableOrdinal(MagPortableWord(&at), MAG_CONTENT_ROOM, MAG_CONTENT_LIMIT) + 1;
            c.room = MagContentOrdinal(MagPortableWord(&at), MAG_CONTENT_ROOM) + 1;
            c.tpl = MagContentOrdinal(MagPortableWord(&at), MAG_CONTENT_TEMPLATE);
            c.life = atoi(MagPortableWord(&at));
            c.x = strtof(MagPortableWord(&at), NULL), c.y = strtof(MagPortableWord(&at), NULL);
            if (c.mode == MAG_PARTY_WAITS && !c.room) c.mode = MAG_PARTY_HOME; // bekledigi oda artik yok
            if (c.mode == MAG_PARTY_FOLLOWS) c.room = 0;
            if (mag_party_count < MAG_PARTY && MagPartyValidate(&c, 1)) mag_party[mag_party_count++] = c;
        } else if (!strcmp(word, "run")) { // Eksikler 7
            mag_tale.run = strtoull(MagPortableWord(&at), NULL, 16);
            i64 steps = strtoll(MagPortableWord(&at), NULL, 10);
            mag_tale.steps = steps > 0 ? steps : 0;
            for (int k = 0; k < MAG_COUNTS; ++k) {
                int id = MagCountByName(MagPortableWord(&at));
                i64 value = strtoll(MagPortableWord(&at), NULL, 10);
                if (id >= 0 && value >= 0) mag_tale.counts[id] = value;
            }
        } else if (!strcmp(word, "tip")) {
            uint64_t hash = strtoull(MagPortableWord(&at), NULL, 16);
            if (hash && mag_tale.seen_count < MAG_TIPS) mag_tale.seen[mag_tale.seen_count++] = hash;
        } else if (!strcmp(word, "playing")) {
            playing = MagFindContent(MagPortableWord(&at));
            playing_next = atoi(MagPortableWord(&at));
        } else if (!strcmp(word, "scene")) { // Eksikler 8
            uint64_t hash = strtoull(MagPortableWord(&at), NULL, 16);
            if (hash && mag_cinema.seen_count < MAG_CINE_SEEN) mag_cinema.seen[mag_cinema.seen_count++] = hash;
        } else if (!strcmp(word, "note")) {
            uint64_t source = strtoull(MagPortableWord(&at), NULL, 16);
            if (mag_tale.note_count < MAG_NOTES && at[0]) {
                MagNote* note = &mag_tale.notes[mag_tale.note_count++];
                memset(note, 0, sizeof(*note));
                note->source = source;
                size_t n = 0;
                for (const char* p = at; *p && n + 1 < sizeof(note->text); ++p)
                    if (p[0] == '\\' && p[1] == 'n')
                        note->text[n++] = '\n', ++p;
                    else
                        note->text[n++] = *p;
            }
        } else if (!strcmp(word, "tile"))
            MagPortableTile(at);
        else if (!strcmp(word, "quest"))
            MagPortableQuest(at);
        else if (!strcmp(word, "used")) {
            uint64_t stable = strtoull(MagPortableWord(&at), NULL, 16);
            for (int k = 0; mag_narrative.enabled == 1 && k < mag_narrative_def.choices_count; ++k)
                if (mag_narrative_def.choices[k].stable == stable) mag_narrative.used[k] = 1;
        } else if (!strcmp(word, "stat")) {
            int id = MagStatByName(MagPortableWord(&at));
            f32 value = (f32)atof(MagPortableWord(&at));
            if (id >= 0 && isfinite(value))
                (void)MagStatSet(PLAYER, id, fminf(mag_project.stats[id].high, fmaxf(mag_project.stats[id].low, value)));
        } else if (!strcmp(word, "ability")) {
            int id = MagAbilityByName(MagPortableWord(&at)), charges = atoi(MagPortableWord(&at)),
                off = atoi(MagPortableWord(&at));
            if (id >= 0) {
                int most = mag_project.abilities[id].charges;
                charges = charges < 0 ? 0 : charges > most ? most : charges;
                mag_hero.ability[id] =
                    (MagAbilityState){charges, charges < most ? mag_project.abilities[id].cooldown : 0, off != 0};
            }
        } else if (!strcmp(word, "region")) {
            const int id = MagRegionByName(MagPortableWord(&at));
            const int percent = atoi(MagPortableWord(&at));
            if (id >= 0) (void)RegionRate(id, percent);
        } else if (!strcmp(word, "damage_type")) {
            (void)Set(PLAYER, DAMAGE_TYPE, (f32)MagDamageTypeByName(MagPortableWord(&at)));
        } else if (!strcmp(word, "damage_taken")) {
            (void)Set(PLAYER, DAMAGE_TAKEN, (f32)atof(MagPortableWord(&at)));
        } else if (!strcmp(word, "prop"))
            MagPortableProp(at);
        else if (!strcmp(word, "key"))
            MagPortableKey(at);
        else if (!strcmp(word, "animation")) {
            if (PlayerAnimation(at)) mag_anim_error[0] = 0;
        } else if (!strcmp(word, "music") || !strcmp(word, "ambience")) {
            int id = MagPortableOrdinal(MagPortableWord(&at), MAG_CONTENT_SOUND, MAG_SOUND_LIMIT);
            if (id >= 0) (void)(word[0] == 'm' ? Music(id) : Ambience(id));
        } else if (!strcmp(word, "job"))
            MagPortableJob(at);
        else if (!strcmp(word, "startjob")) { // eski Start'in kurdugu is kayitta yoksa oyunda durdurulmustu
            int fn = MagPortableFunction(MagPortableWord(&at));
            for (int k = 0; k < fresh_count; ++k)
                if (fresh[k].function == fn) fresh[k].function = -1;
        } else if (!strcmp(word, "on"))
            MagPortableOn(at);
        else if (!strcmp(word, "room")) {
            room_line = i;
            int id = MagContentOrdinal(MagPortableWord(&at), MAG_CONTENT_ROOM);
            if (id >= 0) build = MagDataRoom, room = MAG_ROOM_BASE - id;
        } else if (!strcmp(word, "croom")) {
            room_line = i;
            uint64_t id = strtoull(MagPortableWord(&at), NULL, 16);
            for (int k = 0; k < mag_saved_action_count; ++k)
                if (mag_saved_actions[k].id == id) build = mag_saved_actions[k].action;
            for (int k = 0; !build && k < mag_event_def_count; ++k)
                if (MagNameHash(mag_event_defs[k].name) == id) build = mag_event_defs[k].action;
        } else if (!strcmp(word, "player"))
            player_line = i;
        else if (!strcmp(word, "health"))
            health_line = i;
        else if (!strcmp(word, "stamina"))
            stamina_line = i;
    }
    for (int k = 0; ok && k < fresh_count; ++k) // yeni surumun Start'inda eklenen isler
        if (fresh[k].function >= 0)
            for (int slot = 0; slot < ML_JOBS; ++slot)
                if (mag_script_state.jobs[slot].function < 0) {
                    MlJob j = fresh[k];
                    j.order = ++mag_script_state.order;
                    j.handle = (int)(j.order * ML_JOBS + slot);
                    j.due += (int64_t)mag_game_ticks;
                    mag_script_state.jobs[slot] = j;
                    break;
                }
    for (int bus = 0; bus < 4; ++bus) mag_audio.gain[bus] = mag_audio.target[bus], mag_audio.fade[bus] = 0;
    if (ok) {
        bool lost = room_line >= 0 && !build; // oda yeni surumde yok: oyunun baslangic odasi
        if (lost) build = start_build, room = start_room;
        if (build) MagPortableEnter(build, room);
        if (mag_cinema.asset) MagCinemaRelease(); // odanin giris sahnesi kayitta oynanmisti
        if (!lost) MagCinemaResume(playing, playing_next);
        if (player_line >= 0 && !lost) {
            char* at = lines[player_line] + strlen("player") + 1;
            f32 x = strtof(MagPortableWord(&at), NULL), y = strtof(MagPortableWord(&at), NULL);
            int direction = atoi(MagPortableWord(&at));
            if (!build && !mag_player.active) (void)Player(x, y); // odasiz oyun
            MagPortablePlace(x, y, direction);
            MagPartyGather(); // yoldaslar oyuncunun yanina
        }
        if (health_line >= 0) {
            char* at = lines[health_line] + strlen("health") + 1;
            int health = atoi(MagPortableWord(&at)), maximum = atoi(MagPortableWord(&at));
            if (health >= 0) mag_health = health >= maximum || health > mag_max_health ? mag_max_health : health;
        }
        if (stamina_line >= 0) {
            char* at = lines[stamina_line] + strlen("stamina") + 1;
            f32 stamina = strtof(MagPortableWord(&at), NULL), maximum = strtof(MagPortableWord(&at), NULL);
            if (stamina >= 0) mag_stamina = stamina >= maximum ? (f32)mag_max_stamina : fminf(stamina, (f32)mag_max_stamina);
        }
        for (int i = 2; i < count - 1; ++i)
            if (!strncmp(lines[i], "global ", 7)) MagPortableSetGlobal(lines[i] + 7, true);
        // Oyuncu bir alanin icinde kaydettiyse giris olayi yeniden calismaz.
        for (int i = 0; i < mag_prop_count; ++i) {
            MagObjectState* o = &mag_objects[i];
            const MagProp* p = &mag_props[i];
            if (!o->active || !o->trigger) continue;
            o->entered = o->exited = false;
            o->inside = mag_player.active && Overlap(mag_player.x, mag_player.y + mag_player.height * 0.8f, mag_player.width,
                                                     mag_player.height * 0.2f, p->x, p->y, p->w, p->d);
        }
        for (int i = 0; i < mag_binding_count; ++i)
            if (mag_bindings[i].active && mag_bindings[i].kind != ON_USE) mag_bindings[i].last = MagEventMetric(&mag_bindings[i]);
        MagUpdateCamera();
        if (mag_script_error.text[0]) ok = MagSaveFail("ROOM EVENT FAILS IN THE NEW GAME VERSION - SAVE NOT LOADED");
    }
    mag_started = true;
    mag_restart = false;
    mag_input = NULL;
    mag_delta_time = 0;
    free(lines);
    return ok;
}
