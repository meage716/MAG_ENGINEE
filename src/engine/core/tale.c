// Hikaye anlatimi (Eksikler 7): akilli metin (DialogueLine), metin isaretleri, oynayis sayaclari, ortak hafiza (profil dosyasi),
// tus istemi, inceleme kutusu, yakindan bakma, defter ve konusanin kendi sesi. Durum mag_tale (tale.h); profil durum degildir:
// dosyayi yalniz oyun penceresi acar (Engine_Profile*), bot, test ve onizleme yazmaz.

// --- Metin isaretleri -------------------------------------------------------------------------------------------------
static const char* MagKeyWord(int key) { // klavye ve fare tusunun adi (dile gore)
    switch (key) {
    case KEY_SPACE: return MagText(MSG_KEY_SPACE);
    case KEY_MOUSE_LEFT: return MagText(MSG_KEY_MOUSE);
    case KEY_MOUSE_RIGHT: return MagText(MSG_KEY_RIGHT_MOUSE);
    case KEY_UP: return MagText(MSG_KEY_UP);
    case KEY_DOWN: return MagText(MSG_KEY_DOWN);
    case KEY_LEFT: return MagText(MSG_KEY_LEFT);
    case KEY_RIGHT: return MagText(MSG_KEY_RIGHT);
    default: return key >= 0 && key < KEY_COUNT ? mag_key_names[key] : "?";
    }
}
static const char* MagPadLabel(int key); // gamepad.c
static bool MagPadUsed(void);
static const char* MagKeyLabel(int key) { // oyuncunun gordugu ad: kol kullaniliyorsa kolun dugmesi
    const char* pad = MagPadLabel(key);
    return pad ? pad : MagKeyWord(key);
}
// use, attack ..., yetenek adi ya da tus adi -> tus (-1: bilinmiyor). move dort tustur (MagExpandTo yazar).
static int MagTokenKey(const char* name) {
    static const char* const actions[] = {"left", "right", "up", "down", "run", "use", "attack", "dodge", "menu"};
    for (int i = 0; i < 9; ++i)
        if (!strcmp(name, actions[i])) return BoundKey(INPUT_LEFT + i);
    for (int i = 0; i < mag_project.ability_count; ++i)
        if (!strcmp(name, mag_project.abilities[i].name)) return BoundKey(INPUT_LEFT + MAG_ABILITY_SLOT + i);
    return MagKeyByName(name);
}
static bool MagTokenText(const char* tag, bool plain, char* out, size_t cap) {
    char name[64];
    const char* space = strchr(tag, ' ');
    if (!space || !space[1] || strlen(space + 1) >= sizeof(name)) return false;
    strcpy_s(name, sizeof(name), space + 1);
    size_t kind = (size_t)(space - tag);
    const char *open = plain ? "[" : "{cap}", *close = plain ? "]" : "{/cap}";
    if (kind == 3 && !strncmp(tag, "key", 3)) {
        if (!strcmp(name, "move") && MagPadUsed()) return sprintf_s(out, cap, "%s%s%s", open, MagText(MSG_PAD_STICK), close) > 0;
        if (!strcmp(name, "move")) {
            static const int order[4] = {INPUT_UP, INPUT_LEFT, INPUT_DOWN, INPUT_RIGHT};
            out[0] = 0;
            for (int i = 0; i < 4; ++i) {
                strcat_s(out, cap, i ? " " : "");
                strcat_s(out, cap, open);
                strcat_s(out, cap, MagKeyLabel(BoundKey(order[i])));
                strcat_s(out, cap, close);
            }
            return true;
        }
        int key = MagTokenKey(name);
        if (key < 0) return false;
        return sprintf_s(out, cap, "%s%s%s", open, MagKeyLabel(key), close) > 0;
    }
    if (kind == 5 && !strncmp(tag, "value", 5)) {
        for (int i = 0; i < mag_project.value_count; ++i)
            if (!strcmp(mag_project.values[i], name)) return sprintf_s(out, cap, "%lld", (long long)MagValue(i)) > 0;
        return false;
    }
    if (kind == 5 && !strncmp(tag, "count", 5)) {
        int id = MagCountByName(name);
        return id >= 0 && sprintf_s(out, cap, "%lld", (long long)MagCountRead(id)) > 0;
    }
    if (kind == 4 && !strncmp(tag, "item", 4)) {
        int id = MagContentOrdinal(name, MAG_CONTENT_ITEM);
        return id >= 0 && id < MAG_ITEM_LIMIT && sprintf_s(out, cap, "%.120s", MagItemText(id, false)) > 0;
    }
    return false;
}
// Isaret yoksa metnin kendisi doner (kopya yok). Bilinmeyen ad oldugu gibi kalir: konusma denetimi hatayi soyler.
static const char* MagExpandTo(const char* text, bool plain) {
    if (!text) return "";
    const char* at = text;
    while (*at && !(at[0] == '\\' && at[1] == 'n') &&
           !(at[0] == '{' &&
             (!strncmp(at, "{key ", 5) || !strncmp(at, "{value ", 7) || !strncmp(at, "{count ", 7) || !strncmp(at, "{item ", 6))))
        ++at;
    if (!*at) return text;
    static char ring[8][4096];
    static int next;
    char* out = ring[next = (next + 1) % 8];
    size_t n = 0, cap = sizeof(ring[0]);
    for (const char* p = text; *p && n + 1 < cap;) {
        if (p[0] == '\\' && p[1] == 'n') {
            out[n++] = '\n';
            p += 2;
            continue;
        }
        const char* close = p[0] == '{' && p[1] != '{' ? strchr(p, '}') : NULL;
        if (close && close - p < 72) {
            char tag[72], value[160];
            memcpy(tag, p + 1, (size_t)(close - p - 1));
            tag[close - p - 1] = 0;
            if (MagTokenText(tag, plain, value, sizeof(value)) && n + strlen(value) + 1 < cap) {
                memcpy(out + n, value, strlen(value));
                n += strlen(value);
                p = close + 1;
                continue;
            }
        }
        if (p[0] == '{' && p[1] == '{') {
            if (n + 2 >= cap) break;
            out[n++] = *p++;
        }
        out[n++] = *p++;
    }
    out[n] = 0;
    return out;
}
static const char* MagExpand(const char* text) {
    return MagExpandTo(text, false);
}
static const char* MagExpandPlain(const char* text) {
    return MagExpandTo(text, true);
}

// --- Sayaclar ---------------------------------------------------------------------------------------------------------
static i64 MagCountRead(int id) {
    if (id < 0 || id >= MAG_COUNTS) return 0;
    return id == COUNT_MINUTES ? mag_tale.steps / 3600 : mag_tale.counts[id];
}
int PlayCount(int id) {
    i64 n = MagCountRead(id);
    return n > INT_MAX ? INT_MAX : (int)n;
}
static void MagTaleDeath(void) {
    ++mag_tale.counts[COUNT_DEATHS];
}

// --- Profil: butun kayitlarda ortak bayrak/sayac ve oynanis basina en buyuk sayaclar ----------------------------------
enum { MAG_PROFILE_RUNS = 64, MAG_PROFILE_NAMES = 320 }; // 256 ortak ad, 64 basarim
typedef struct {
    uint64_t id;
    i64 counts[MAG_COUNTS], steps;
} MagProfileRun;
typedef struct {
    char name[32];
    i64 value;
    bool flag;
} MagProfileValue;
static struct {
    bool on, dirty;
    i64 opens;
    uint64_t written; // GetTickCount64
    wchar_t path[1024];
    MagProfileRun runs[MAG_PROFILE_RUNS];
    int run_count;
    MagProfileValue values[MAG_PROFILE_NAMES];
    int value_count;
    uint64_t read[MN_NODES + MN_CHOICES]; // okunmus konusma satirlari (MnStable): butun kayitlarda ortak (talk_flow.c)
    int read_count;
} mag_profile;
static uint64_t MagLineHash(int node, int alt) {
    const MnNode* n = &mag_narrative_def.nodes[node];
    return MnStable(mag_narrative_def.dialogues[n->dialogue].key, n->key, alt >= 0 ? mag_narrative_def.choices[alt].key : "");
}
static void MagProfileRead(int node, int alt) { // satir ilk kez okundu
    if (!mag_profile.on || mag_profile.read_count >= MN_NODES + MN_CHOICES) return;
    const uint64_t hash = MagLineHash(node, alt);
    for (int i = 0; i < mag_profile.read_count; ++i)
        if (mag_profile.read[i] == hash) return;
    mag_profile.read[mag_profile.read_count++] = hash;
    mag_profile.dirty = true;
}
static int MagHashOrder(const void* a, const void* b) {
    const uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}
static void MagProfileRecall(void) { // onceki oynayislarda okunmus satirlar yeni oyunda ve yuklenen kayitta da okunmus sayilir
    if (!mag_profile.on || !mag_narrative.enabled || !mag_profile.read_count) return;
    const size_t count = (size_t)mag_profile.read_count, size = sizeof(uint64_t);
    qsort(mag_profile.read, count, size, MagHashOrder);
    for (int i = 0; i < mag_narrative_def.nodes_count; ++i) {
        const uint64_t hash = MagLineHash(i, -1);
        if (bsearch(&hash, mag_profile.read, count, size, MagHashOrder)) mag_flow.read[i / 8] |= (u8)(1u << (i % 8));
    }
    for (int i = 0; i < mag_narrative_def.choices_count; ++i) {
        if (!mag_narrative_def.choices[i].alt) continue;
        const uint64_t hash = MagLineHash(mag_narrative_def.choices[i].node, i);
        if (bsearch(&hash, mag_profile.read, count, size, MagHashOrder)) mag_flow.read_reply[i / 8] |= (u8)(1u << (i % 8));
    }
}
static MagProfileValue* MagProfileFind(const char* name, bool flag, bool add) {
    for (int i = 0; i < mag_profile.value_count; ++i)
        if (mag_profile.values[i].flag == flag && !strcmp(mag_profile.values[i].name, name)) return &mag_profile.values[i];
    if (!add || mag_profile.value_count == MAG_PROFILE_NAMES) return NULL;
    MagProfileValue* v = &mag_profile.values[mag_profile.value_count++];
    memset(v, 0, sizeof(*v));
    strcpy_s(v->name, sizeof(v->name), name);
    v->flag = flag;
    return v;
}
static MagProfileRun* MagProfileRunOf(uint64_t id, bool add) {
    for (int i = 0; i < mag_profile.run_count; ++i)
        if (mag_profile.runs[i].id == id) return &mag_profile.runs[i];
    if (!add || !id) return NULL;
    if (mag_profile.run_count == MAG_PROFILE_RUNS) { // en eskisi duser
        memmove(mag_profile.runs, mag_profile.runs + 1, sizeof(mag_profile.runs[0]) * (MAG_PROFILE_RUNS - 1));
        --mag_profile.run_count;
    }
    MagProfileRun* r = &mag_profile.runs[mag_profile.run_count++];
    memset(r, 0, sizeof(*r));
    r->id = id;
    return r;
}
static void MagProfilePush(void) { // profil -> oyun: yeni oyun ve yuklenen kayit ortak hafizayi kaybetmez
    if (!mag_profile.on) return;
    for (int i = 0; i < mag_project.flag_count; ++i)
        if (mag_project.flag_forever[i]) {
            const MagProfileValue* v = MagProfileFind(mag_project.flags[i], true, false);
            mag_game_state.flags[i] = v && v->value != 0;
        }
    for (int i = 0; i < mag_project.value_count; ++i)
        if (mag_project.value_forever[i]) {
            const MagProfileValue* v = MagProfileFind(mag_project.values[i], false, false);
            mag_game_state.values[i] = v ? v->value : 0;
        }
    for (int i = 0; i < mag_project.award_count; ++i) { // basarimlar: bir kez kazanilan hep kazanilmistir (Eksikler 19)
        char name[32];
        snprintf(name, sizeof(name), "a.%s", mag_project.awards[i].name);
        const MagProfileValue* v = MagProfileFind(name, true, false);
        if (v && v->value) mag_awards.earned[i] = 1;
    }
    const MagProfileRun* r = MagProfileRunOf(mag_tale.run, false);
    for (int k = 0; r && k < MAG_COUNTS; ++k)
        if (r->counts[k] > mag_tale.counts[k]) mag_tale.counts[k] = r->counts[k];
    if (r && r->steps > mag_tale.steps) mag_tale.steps = r->steps;
    mag_tale.counts[COUNT_OPENS] = mag_profile.opens;
    MagProfileRecall();
    mag_tale.total_steps = 0;
    for (int i = 0; i < mag_profile.run_count; ++i)
        if (mag_profile.runs[i].id != mag_tale.run) mag_tale.total_steps += mag_profile.runs[i].steps;
}
static void MagProfilePull(void) { // oyun -> profil
    for (int i = 0; i < mag_project.flag_count; ++i)
        if (mag_project.flag_forever[i]) {
            MagProfileValue* v = MagProfileFind(mag_project.flags[i], true, mag_game_state.flags[i]);
            if (v && v->value != (i64)mag_game_state.flags[i]) v->value = mag_game_state.flags[i], mag_profile.dirty = true;
        }
    for (int i = 0; i < mag_project.value_count; ++i)
        if (mag_project.value_forever[i]) {
            MagProfileValue* v = MagProfileFind(mag_project.values[i], false, mag_game_state.values[i] != 0);
            if (v && v->value != mag_game_state.values[i]) v->value = mag_game_state.values[i], mag_profile.dirty = true;
        }
    for (int i = 0; i < mag_project.award_count; ++i) {
        char name[32];
        snprintf(name, sizeof(name), "a.%s", mag_project.awards[i].name);
        MagProfileValue* v = mag_awards.earned[i] ? MagProfileFind(name, true, true) : NULL;
        if (v && !v->value) v->value = 1, mag_profile.dirty = true;
    }
    bool counted = false;
    for (int k = 0; k < MAG_COUNTS; ++k) counted = counted || (k != COUNT_OPENS && mag_tale.counts[k]);
    MagProfileRun* r = MagProfileRunOf(mag_tale.run, counted); // sayaci olmayan oynanis yer tutmaz
    for (int k = 0; r && k < MAG_COUNTS; ++k)
        if (mag_tale.counts[k] > r->counts[k]) r->counts[k] = mag_tale.counts[k], mag_profile.dirty = true;
    if (r && mag_tale.steps > r->steps + 3600) r->steps = mag_tale.steps, mag_profile.dirty = true; // dakikada bir
}
static bool MagProfileWrite(void) {
    wchar_t temporary[1060];
    FILE* f = NULL;
    if (swprintf_s(temporary, 1060, L"%ls.tmp", mag_profile.path) < 0 || _wfopen_s(&f, temporary, L"wb") || !f) return false;
    fprintf(f, "MAG_PROFILE 1\nopens %lld\n", (long long)mag_profile.opens);
    for (int i = 0; i < mag_profile.value_count; ++i)
        fprintf(f, "%s %s %lld\n", mag_profile.values[i].flag ? "flag" : "value", mag_profile.values[i].name,
                (long long)mag_profile.values[i].value);
    for (int i = 0; i < mag_profile.run_count; ++i) {
        const MagProfileRun* r = &mag_profile.runs[i];
        fprintf(f, "run %016llx %lld", (unsigned long long)r->id, (long long)r->steps);
        for (int k = 0; k < MAG_COUNTS; ++k) fprintf(f, " %lld", (long long)r->counts[k]);
        fprintf(f, "\n");
    }
    for (int i = 0; i < mag_profile.read_count; ++i) fprintf(f, "read %016llx\n", (unsigned long long)mag_profile.read[i]);
    bool ok = !ferror(f);
    ok = !fclose(f) && ok;
    ok = ok && MoveFileExW(temporary, mag_profile.path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) DeleteFileW(temporary);
    return ok;
}
// Oyun penceresi acilirken, oyun baslamadan. path NULL: exe'nin yanindaki saves\profil.txt.
static bool mag_preferences_host; // user_settings.c
static void MagPreferencesFrame(void);
void Engine_ProfileBegin(const wchar_t* path) {
    mag_preferences_host = true;
    memset(&mag_profile, 0, sizeof(mag_profile));
    if (path) {
        if (wcscpy_s(mag_profile.path, 1024, path)) return;
    } else {
        wchar_t* dot = MagSavePath(mag_profile.path, "profil") ? wcsrchr(mag_profile.path, L'.') : NULL;
        if (!dot) return;
        *dot = 0;
        if (wcscat_s(mag_profile.path, 1024, L".txt")) return;
    }
    mag_profile.on = mag_profile.dirty = true;
    FILE* f = NULL;
    if (!_wfopen_s(&f, mag_profile.path, L"rb") && f) {
        char line[512];
        bool header = fgets(line, sizeof(line), f) && !strncmp(line, "MAG_PROFILE 1", 13);
        while (header && fgets(line, sizeof(line), f)) {
            char name[32];
            long long v[8] = {0};
            unsigned long long id = 0;
            if (sscanf_s(line, "opens %lld", &v[0]) == 1)
                mag_profile.opens = v[0] > 0 ? v[0] : 0;
            else if (sscanf_s(line, "read %llx", &id) == 1) {
                if (mag_profile.read_count < MN_NODES + MN_CHOICES) mag_profile.read[mag_profile.read_count++] = id;
            } else if (sscanf_s(line, "flag %31s %lld", name, (unsigned)sizeof(name), &v[0]) == 2 ||
                       sscanf_s(line, "value %31s %lld", name, (unsigned)sizeof(name), &v[0]) == 2) {
                MagProfileValue* value = MagProfileFind(name, line[0] == 'f', true);
                if (value) value->value = v[0];
            } else if (sscanf_s(line, "run %llx %lld %lld %lld %lld %lld %lld %lld", &id, &v[0], &v[1], &v[2], &v[3], &v[4],
                                &v[5], &v[6]) == 8 &&
                       id) {
                MagProfileRun* r = MagProfileRunOf(id, true);
                r->steps = v[0] > 0 ? v[0] : 0;
                for (int k = 0; k < MAG_COUNTS; ++k) r->counts[k] = v[k + 1] > 0 ? v[k + 1] : 0;
            }
        }
        fclose(f);
    }
    ++mag_profile.opens;
}
static void MagProfileProject(void) { // Project yuklendi: yeni oynanis
    if (!mag_profile.on) return;
    LARGE_INTEGER now;
    FILETIME clock;
    QueryPerformanceCounter(&now);
    GetSystemTimeAsFileTime(&clock);
    uint64_t id = UINT64_C(14695981039346656037);
    MagTraceHash(&id, &now, sizeof(now));
    MagTraceHash(&id, &clock, sizeof(clock));
    mag_tale.run = id ? id : 1;
    MagProfilePush();
}
void Engine_ProfileFrame(void) {
    if (!mag_profile.on || !mag_started || SaveBusy()) return;
    MagPreferencesFrame();
    MagProfilePull();
    uint64_t now = GetTickCount64();
    if (!mag_profile.dirty || now < mag_profile.written + 1000) return;
    mag_profile.written = now;
    if (MagProfileWrite()) mag_profile.dirty = false;
}
void Engine_ProfileEnd(void) {
    if (!mag_profile.on) return;
    if (mag_started) MagProfilePull();
    if (mag_profile.dirty) (void)MagProfileWrite();
    mag_profile.on = false;
}
// Kayit yuklendi: sayaclar geri gitmez (ayni oynanis), yukleme sayilir, ortak hafiza korunur. before: yuklemeden onceki durum.
static void MagTaleLoaded(const MagTaleState* before) {
    if (before && before->run == mag_tale.run) {
        for (int k = 0; k < MAG_COUNTS; ++k)
            if (before->counts[k] > mag_tale.counts[k]) mag_tale.counts[k] = before->counts[k];
        if (before->steps > mag_tale.steps) mag_tale.steps = before->steps;
    }
    MagProfilePush();
    ++mag_tale.counts[COUNT_LOADS];
    mag_tale_loaded = true;
}

// --- Akilli metin -----------------------------------------------------------------------------------------------------
// Diyalog simdi ne soylerdi? Hicbir sey degismez (kosul okunur, etki uygulanmaz). Donus: metin; *node, *alt nereden geldigi.
static const char* MagTaleLine(int dialogue, int* out_node, int* out_alt) {
    if (out_node) *out_node = -1;
    if (out_alt) *out_alt = -1;
    if (!mag_narrative.enabled || dialogue < 0 || dialogue >= MN_DIALOGUES || !mag_narrative_def.dialogues[dialogue].defined)
        return "";
    int slot = dialogue, node = MnNodeIndex(&mag_narrative_def, slot, mag_narrative_def.dialogues[slot].entry);
    for (int hop = 0; hop < 64 && node >= 0; ++hop) {
        int alt = MnPickAlt(node);
        const MnNode* n = &mag_narrative_def.nodes[node];
        if (alt >= 0 || n->text[0]) {
            if (out_node) *out_node = node;
            if (out_alt) *out_alt = alt;
            return alt >= 0 ? MnChoiceText(alt) : MnNodeOwnText(node);
        }
        int branch = MnPickBranch(node);
        const char* next = branch >= 0 ? mag_narrative_def.choices[branch].next : n->next;
        if (!strcmp(next, "end")) break;
        if (next[0] == '@') {
            slot = MnJumpTarget(&mag_narrative_def, next);
            node = slot >= 0 ? MnNodeIndex(&mag_narrative_def, slot, mag_narrative_def.dialogues[slot].entry) : -1;
        } else
            node = MnNodeIndex(&mag_narrative_def, slot, next);
    }
    return "";
}
static int MagTaleDialogue(const char* ref) {
    return ref && mag_narrative.enabled ? MnJumpTarget(&mag_narrative_def, ref) : -1; // @dialogue.x -> yuva
}
const char* DialogueLine(const char* dialogue) {
    return MagTaleLine(MagTaleDialogue(dialogue), NULL, NULL);
}

// --- Defter -----------------------------------------------------------------------------------------------------------
static const char* MagJournalLine(void) {
    return mag_journal[0] ? DialogueLine(mag_journal) : "";
}
// Defterin simdiki satirini notlara ekler (kaydederken kendiliginden). 'once' satir kullanilmis sayilir: sonraki not baska olur.
bool JournalAdd(void) {
    int node, alt, dialogue = MagTaleDialogue(mag_journal[0] ? mag_journal : NULL);
    const char* text = MagTaleLine(dialogue, &node, &alt);
    if (!text[0]) return false;
    const MnNode* n = &mag_narrative_def.nodes[node];
    uint64_t source =
        MnStable(mag_narrative_def.dialogues[n->dialogue].key, n->key, alt >= 0 ? mag_narrative_def.choices[alt].key : "");
    if (alt >= 0) mag_narrative.used[alt] = 1;
    MagNote note = {0};
    note.source = source;
    MagUTF8Copy(note.text, sizeof(note.text), text);
    if (mag_tale.note_count && !strcmp(mag_tale.notes[mag_tale.note_count - 1].text, note.text))
        return true; // ayni not iki kez olmaz
    if (mag_tale.note_count == MAG_NOTES) {
        memmove(mag_tale.notes, mag_tale.notes + 1, sizeof(mag_tale.notes[0]) * (MAG_NOTES - 1));
        --mag_tale.note_count;
    }
    mag_tale.notes[mag_tale.note_count++] = note;
    return true;
}
int JournalCount(void) {
    return mag_tale.note_count;
}
// Not (0 en yeni). Metninde degisen sayi yoksa etkin dildeki karsiligi gelir.
const char* JournalNote(int index) {
    if (index < 0 || index >= mag_tale.note_count) return "";
    const MagNote* note = &mag_tale.notes[mag_tale.note_count - 1 - index];
    int dialogue = MagTaleDialogue(mag_journal[0] ? mag_journal : NULL);
    if (!mag_language[0] || dialogue < 0 || !note->source) return note->text;
    const MnDialogue* d = &mag_narrative_def.dialogues[dialogue];
    for (int i = d->first_node; i < d->first_node + d->node_count; ++i)
        if (MnStable(d->key, mag_narrative_def.nodes[i].key, "") == note->source && !strchr(mag_narrative_def.nodes[i].text, '{'))
            return MnNodeOwnText(i);
    for (int i = d->first_choice; i < d->first_choice + d->choice_count; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->alt && !strchr(c->text, '{') && MnStable(d->key, mag_narrative_def.nodes[c->node].key, c->key) == note->source)
            return MnChoiceText(i);
    }
    return note->text;
}
static void MagTaleSaved(void) { // SaveGame istendi: sayac ve defter kaydin icinde olur
    ++mag_tale.counts[COUNT_SAVES];
    if (mag_journal[0]) (void)JournalAdd();
}

// --- Inceleme kutusu ve yakindan bakma --------------------------------------------------------------------------------
bool Inspect(const char* text) {
    mag_tale.look[0] = 0;
    return MagSayText(text, MAG_SPEAKER_NOTE);
}
bool LookAt(const char* image, const char* text) {
    if (!image || image[0] != '@' || strlen(image) >= sizeof(mag_tale.look) || MagContentOrdinal(image, MAG_CONTENT_IMAGE) < 0 ||
        MagLoadImage(image) < 0)
        return false;
    if (!MagSayText(text && text[0] ? text : " ", MAG_SPEAKER_NOTE)) return false;
    strcpy_s(mag_tale.look, sizeof(mag_tale.look), image);
    return true;
}
// Resim kutunun ustunde kalan alana sigar; piksel sanatinda buyutme tam kat.
static void MagTaleLookDraw(f32 box_top) {
    const char* ref = TalkActive() ? mag_narrative_def.nodes[mag_narrative.node].image : mag_dialog[0] ? mag_tale.look : "";
    if (!ref[0]) return;
    int image = MagLoadImage(ref);
    const MagImage* im = MagImageAt(image);
    if (!im || im->width < 1 || im->height < 1) return;
    f32 vw = (f32)mag_view_w, room = box_top > 120 ? box_top : (f32)mag_view_h;
    if (!MagFrameFade(0.72f)) Rect(0, 0, vw, (f32)mag_view_h, 0x0C0F12);
    f32 s = fminf(vw * 0.86f / (f32)im->width, (room - 24) / (f32)im->height);
    if (!mag_art_smooth && s > 1) s = floorf(s);
    if (s <= 0) return;
    MagDrawImageScaled(image, 0, 0, im->width, im->height, (vw - (f32)im->width * s) * 0.5f, (room - (f32)im->height * s) * 0.5f,
                       s, s);
}

// --- Tus istemi -------------------------------------------------------------------------------------------------------
static bool MagTipShow(const char* text, int ms) {
    static MnLayout layout;
    if (!text || !text[0] || strlen(text) >= sizeof(mag_tale.tip) || ms < 500 || ms > 60000 ||
        !MnLayoutText(MagExpand(text), NULL, 0, 0, &layout))
        return false;
    strcpy_s(mag_tale.tip, sizeof(mag_tale.tip), text);
    mag_tale.tip_us = (i64)ms * 1000;
    // Metinde tek bir {key ...} varsa o is yapilinca kapanir.
    mag_tale.tip_key = 0;
    const char* tag = strstr(text, "{key ");
    if (tag && !strstr(tag + 1, "{key ")) {
        char name[40] = "";
        size_t n = strcspn(tag + 5, "}");
        if (n < sizeof(name)) memcpy(name, tag + 5, n), name[n] = 0;
        int key = strcmp(name, "move") ? MagTokenKey(name) : -2;
        mag_tale.tip_key = key == -2 ? -1 : key + 1;
    }
    return true;
}
bool Tip(const char* text) { // oynanis boyunca bir kez
    if (!text || !text[0]) return false;
    uint64_t hash = MnHash(text, UINT64_C(14695981039346656037));
    for (int i = 0; i < mag_tale.seen_count; ++i)
        if (mag_tale.seen[i] == hash) return false;
    if (!MagTipShow(text, mag_tip_ms)) return false;
    if (mag_tale.seen_count == MAG_TIPS) {
        memmove(mag_tale.seen, mag_tale.seen + 1, sizeof(mag_tale.seen[0]) * (MAG_TIPS - 1));
        --mag_tale.seen_count;
    }
    mag_tale.seen[mag_tale.seen_count++] = hash;
    return true;
}
bool TipAlways(const char* text, int ms) {
    return MagTipShow(text, ms > 0 ? ms : mag_tip_ms);
}
static bool MagTipHeld(void) { // konusma, ekran, belge acikken istem bekler (sure islemez)
    return Talking() || UIHasFocus() || mag_cutscene || MiniActive() || MagTransitioning();
}
static void MagDrawTipView(const char* raw, f32* out_x, f32* out_y) { // oyun ve UI rolundeki ornek; yazinin sol ustu
    const int id = MAG_WIN_TIP, font = MagWindowFont(id);
    const f32 vw = (f32)mag_view_w, line = (f32)MagFontLine(font);
    static MnLayout layout;
    const char* text = MagExpand(raw);
    const MagWindowLook* look = &mag_windows[id];
    const bool fixed = look->has[2];
    f32 limit = fminf(640, vw - 96);
    if (fixed) limit = (look->v[2] <= 0 ? vw + look->v[2] : look->v[2]) - 40;
    if (limit < 60 || !MnLayoutTextPx(text, NULL, font, (int)limit, 0, &layout)) return;
    int right = 0;
    for (int i = 0; i < layout.count; ++i)
        if (!layout.glyph[i].hidden) {
            u32 c;
            size_t used;
            c = MagUTF8(text + layout.glyph[i].byte, layout.glyph[i].len, &used);
            int end = layout.glyph[i].x + MagFontAdvance(font, 0, c);
            if (end > right) right = end;
        }
    f32 w = (f32)right + 40, h = (f32)layout.lines * (line + 4) + 22, x = (vw - w) * 0.5f, y = (f32)mag_view_h - 128 - h * 0.5f;
    if (!MagWindowRect(id, &x, &y, &w, &h)) return;
    if (look->has[0] && !fixed && look->v[0] < 0) x = vw + look->v[0] - w; // eksi x: sagdan, istem kendi genisliginde
    MagUiHitAdd(2, id, -1, -1, x, y, w, h);
    MagWindowPlate(id, x, y, w, h, 0x12181D);
    if (!look->image[0]) Rect(x, y, 3, h, MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent));
    (void)MagPresentDrawPage(&layout, font, (int)line + 4, text, 0, layout.lines, -1, 0, x + 20, y + 12,
                             MagWindowInk(id, 0xE1E7EB), 0, -1);
    if (out_x) *out_x = x + 20, *out_y = y + 12;
}
static void MagTipDraw(void) {
    if (mag_tale.tip[0] && !MagTipHeld() && MagOptionRead(OPTION_TIPS)) MagDrawTipView(mag_tale.tip, NULL, NULL);
}

// --- Adim sonu --------------------------------------------------------------------------------------------------------
static const MnCharacter* MagTaleSpeaker(void) {
    return TalkActive() ? MnSpeaker() : mag_dialog[0] ? MagPresentWho(mag_present.say_speaker) : NULL;
}
// Konusanin temasi: muzikten ayri kanal (MAG_VOICE_THEME), yarim saniyede acilir ve kapanir.
static void MagTaleTheme(const MnTalkStyle* look, f32 dt) {
    int sound = look && look->theme[0] ? MagContentOrdinal(look->theme, MAG_CONTENT_SOUND) : -1;
    const char* want = sound >= 0 && sound < MAG_SOUND_LIMIT ? mag_sound_bindings[sound] : "";
    int step = (int)(2000.0f * dt + 0.5f);
    bool playing = false;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        MagVoice* v = &mag_audio.voices[i];
        if (!v->file[0] || !(v->flags & MAG_VOICE_THEME)) continue;
        if (want[0] && !strcmp(v->file, want)) {
            playing = true;
            v->gain = v->gain + step > 1000 ? 1000 : v->gain + step;
        } else if ((v->gain -= step) <= 0)
            memset(v, 0, sizeof(*v));
    }
    if (!want[0] || playing) return;
    MagVoice* v = MagStartVoice(want, AUDIO_MUSIC, false);
    if (!v) return;
    strcpy_s(v->file, sizeof(v->file), want);
    v->loop = true;
    v->flags = MAG_VOICE_THEME;
    v->pitch = 100;
    v->gain = 0;
}
static void MagTaleVoice(const MnTalkStyle* look) { // harf tiki: gorunen her uc harfte bir, ayni dizi her zaman ayni perde
    int sound = look && look->voice[0] ? MagContentOrdinal(look->voice, MAG_CONTENT_SOUND) : -1;
    if (sound < 0 || sound >= MAG_SOUND_LIMIT || !mag_sound_bindings[sound][0] || mag_present.cps <= 0 || mag_present.skip ||
        MagFlowVoicePlaying()) // satir seslendirilmisse tik calmaz
        return;
    MagPresentSource s;
    static MnLayout layout;
    if (!MagPresentCurrent(&s) || !MnLayoutTextPx(s.text, s.who, s.font, s.width, mag_present.cps, &layout)) return;
    uint64_t key = MagPresentKey(&s);
    if (mag_tale.voice_key != key) mag_tale.voice_key = key, mag_tale.voice_shown = 0;
    MagPresentPage page = MagPresentPageOf(&layout, &s);
    i64 elapsed = MagPresentElapsedMs(key);
    int shown = 0;
    for (int i = 0; i < layout.count; ++i) {
        const MnGlyph* g = &layout.glyph[i];
        if (g->line < page.first || g->line >= page.end || g->hidden || s.text[g->byte] == ' ') continue;
        if (g->time - page.t0 > elapsed) break;
        ++shown;
    }
    if (!shown || (mag_tale.voice_shown && shown < mag_tale.voice_shown + 3)) return;
    mag_tale.voice_shown = shown;
    MagVoice* v = MagStartVoice(mag_sound_bindings[sound], AUDIO_UI, false);
    if (!v) return;
    int pitch = (look->pitch ? look->pitch : 100) + (int)(MagAudioHash(v->serial) % 13) - 6;
    v->pitch = pitch < 50 ? 50 : pitch > 150 ? 150 : pitch;
}
static f32 MagTaleEase(f32 now, f32 want, f32 step) {
    return now < want ? fminf(want, now + step) : fmaxf(want, now - step);
}
static void MagTaleTick(f32 dt) {
    if (!isfinite(dt) || dt <= 0) return;
    ++mag_tale.steps;
    const MnCharacter* who = MagTaleSpeaker();
    const MnTalkStyle* look = who ? &who->look : NULL;
    mag_tale.hush = MagTaleEase(mag_tale.hush, look ? (f32)look->hush / 100.0f : 0, dt * 2.5f);
    mag_tale.pale = MagTaleEase(mag_tale.pale, look ? (f32)look->pale / 100.0f : 0, dt * 2.5f);
    MagTaleTheme(look, dt);
    MagTaleVoice(look);
    if (!mag_dialog[0]) mag_tale.look[0] = 0;
    if (!mag_tale.tip[0] || MagTipHeld()) return;
    mag_tale.tip_us -= (i64)(dt * 1000000.0f + 0.5f);
    bool done = mag_tale.tip_us <= 0;
    if (mag_tale.tip_key > 0 && mag_tale.tip_key <= KEY_COUNT && MagKeyPressed((MagKey)(mag_tale.tip_key - 1))) done = true;
    if (mag_tale.tip_key < 0 &&
        (MagActionDown(INPUT_LEFT) || MagActionDown(INPUT_RIGHT) || MagActionDown(INPUT_UP) || MagActionDown(INPUT_DOWN)))
        done = true;
    if (done) {
        mag_tale.tip[0] = 0;
        mag_tale.tip_key = 0;
        mag_tale.tip_us = 0;
    }
}
static bool MagTaleValidate(const MagTaleState* t) { // yuklenen kayit (snapshot_codec.c)
    for (int k = 0; k < MAG_COUNTS; ++k)
        if (t->counts[k] < 0) return false;
    if (t->steps < 0 || t->seen_count < 0 || t->seen_count > MAG_TIPS || t->note_count < 0 || t->note_count > MAG_NOTES ||
        !memchr(t->tip, 0, sizeof(t->tip)) || !memchr(t->look, 0, sizeof(t->look)) || t->tip_us < 0 || t->tip_us > 60000000 ||
        t->tip_key < -1 || t->tip_key > KEY_COUNT || !(t->hush >= 0 && t->hush <= 1) || !(t->pale >= 0 && t->pale <= 1) ||
        t->voice_shown < 0)
        return false;
    for (int i = 0; i < t->note_count; ++i)
        if (!memchr(t->notes[i].text, 0, sizeof(t->notes[i].text))) return false;
    return true;
}
