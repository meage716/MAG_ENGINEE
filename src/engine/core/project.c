// Proje ve icerik kaydi: project.mag ayristirma (MagParseProject, Project), icerik adlari ve yollari (MagFindContent, MagContentPath ...),
// kapasiteler ve ses secenekleri. Icerik tablosu durum degildir; proje yuklenince kurulur.
#include "content.h"
#include "data_file.h"
#include <string.h>
#include <stdio.h>
#define MAG_CONTENT_LIMIT \
    4096 // 27.3 (eskiden 512) // oyun denemesi (19 Ekim): karakter basina uretilen hareketler; tam oyun yuzlerce icerik ister
typedef struct {
    char id[64], file[256];
    MagContentType type;
} MagContent;
// Bayrak ve sayac sayisi (eskiden 64). GAME kimligi: bayrak 0..511, sayac 512..1023; tools/catalog.c ayni sayiyi yazar.
#define MAG_GAME_VALUE_LIMIT 512
// Adim sesi tablosu (Asama 19.3): footstep <zemin> @sound.kimlik. 'default' zemini tanimsiz yerlerde calar.
#define MAG_FOOTSTEP_LIMIT 64
typedef struct {
    char floor[32], sound[72];
} MagFootstepEntry;
// Ses secenekleri (Asama 25.7f): tempo @sound.x BPM [vurus] (muzik olcusu), vary @sound.x PERDE SES (yuzde, her
// calista rastgele sapma), alt @sound.x @sound.y (her calista seslerden biri). Veridir, oyun durumu degildir.
#define MAG_SOUND_OPTION_LIMIT 512
#define MAG_SOUND_ALT_LIMIT 4
#define MAG_CAPTION_BYTES 96
typedef struct {
    char sound[72], alts[MAG_SOUND_ALT_LIMIT][72];
    char caption[MAG_CAPTION_BYTES]; // caption @sound.x Metin: duymayan oyuncu icin (captions.c)
    int bpm, beats, pitch, volume, alt_count, line, alt_lines[MAG_SOUND_ALT_LIMIT];
} MagSoundOption;
// Paletler (28.4): palette @image.cizim @image.palet (images.c MagRecolor).
#define MAG_PALETTE_LIMIT 128
typedef struct {
    char image[72], palette[72];
    int line, percent; // percent: kabartinin siddeti (relief)
} MagPaletteDef;
typedef struct {
    MagContent entries[MAG_CONTENT_LIMIT];
    int count, value_count, flag_count, footstep_count;
    char values[MAG_GAME_VALUE_LIMIT][32], flags[MAG_GAME_VALUE_LIMIT][32];
    u8 value_forever[MAG_GAME_VALUE_LIMIT], flag_forever[MAG_GAME_VALUE_LIMIT]; // 'forever': butun kayitlarda ortak (Eksikler 7)
    MagFootstepEntry footsteps[MAG_FOOTSTEP_LIMIT];
    int footstep_lines[MAG_FOOTSTEP_LIMIT];
    MagCapacity capacity;
    bool capacity_given[5]; // 27.3: 'capacity' satiriyla verilenler; digerleri icerikten hesaplanir
    MagSoundOption sound_options[MAG_SOUND_OPTION_LIMIT];
    int sound_option_count;
    MagStatDef stats[MAG_STAT_LIMIT]; // Eksikler 6 (stats.h)
    MagDamageDef damages[MAG_DAMAGE_LIMIT];
    MagAbilityDef abilities[MAG_ABILITY_LIMIT];
    int stat_count, damage_count, ability_count;
    struct {
        char event[12], name[64];
        int line;
    } player_events[4]; // on player hit|hurt|death|footstep Olay: oyunun her odasinda (Eksikler 6)
    int player_event_count;
    MagPaletteDef palettes[MAG_PALETTE_LIMIT];
    int palette_count;
    MagPaletteDef reliefs[MAG_PALETTE_LIMIT]; // relief @image.cizim @image.kabarti (relief.c); .palette kabarti resmi
    int relief_count;
    MagRegionDef regions[MAG_REGION_LIMIT]; // Eksikler 16 (regions.h)
    int region_count;
    MagAwardDef awards[MAG_AWARD_LIMIT]; // Eksikler 19 (awards.h)
    int award_count;
} MagProject; // capacity: 22.2b
static MagProject mag_project;
static char mag_project_error[256];
static const char* mag_content_types[] = {"room",  "item",     "animation", "image", "settings", "script",   "character",
                                          "quest", "dialogue", "scenario",  "sound", "action",   "template", "mini",
                                          "rig",   "motion",   "lore",      "font",  "ui",       "tileset",  "cinema"};
static bool MagCanLoadProject(void);
static bool MagProjectSetup(void);
static void MagProfileProject(void); // tale.c
const char* MagProjectError(void) {
    return mag_project_error;
}
static bool MagProjectFail(int line, const char* reason) {
    sprintf_s(mag_project_error, sizeof(mag_project_error), "PROJECT line %d: %.210s", line, reason);
    return false;
}
static bool MagContentId(const char* id) {
    size_t n = strlen(id);
    if (!n || n >= 64) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((id[i] >= 'a' && id[i] <= 'z') || (id[i] >= '0' && id[i] <= '9') || id[i] == '.' || id[i] == '_' || id[i] == '-'))
            return false;
    return true;
}
static bool MagContentFile(const char* file, MagContentType type) {
    size_t n = strlen(file);
    if (!n || n >= 256 || file[0] == '/' || strstr(file, "..") || strstr(file, "//") || strstr(file, "/./")) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((file[i] >= 'a' && file[i] <= 'z') || (file[i] >= 'A' && file[i] <= 'Z') || (file[i] >= '0' && file[i] <= '9') ||
              file[i] == '/' || file[i] == '.' || file[i] == '_' || file[i] == '-'))
            return false;
    if (!strncmp(file, "./", 2)) return false;
    const char* extension = strrchr(file, '.');
    return extension && !_stricmp(extension, type == MAG_CONTENT_IMAGE       ? ".png"
                                             : type == MAG_CONTENT_ANIMATION ? ".animag"
                                             : type == MAG_CONTENT_SCRIPT    ? ".magc"
                                             : type == MAG_CONTENT_SOUND     ? (!_stricmp(extension, ".ogg") ? ".ogg" : ".wav")
                                             : type == MAG_CONTENT_FONT      ? (!_stricmp(extension, ".ttf")   ? ".ttf"
                                                                                : !_stricmp(extension, ".otf") ? ".otf"
                                                                                                               : ".mag")
                                                                             : ".mag");
}
static bool MagProjectInt(const char* word, long low, long high, int* out) {
    char* end = NULL;
    long n = strtol(word, &end, 10);
    if (!end || end == word || *end || n < low || n > high) return false;
    *out = (int)n;
    return true;
}
static bool MagSoundRef(const char* word) {
    return word[0] == '@' && !strncmp(word + 1, "sound.", 6) && MagContentId(word + 1) && strlen(word) < 72;
}
static bool MagRegisteredSound(const MagProject* p, const char* ref) {
    for (int i = 0; i < p->count; ++i)
        if (p->entries[i].type == MAG_CONTENT_SOUND && !strcmp(p->entries[i].id, ref + 1)) return true;
    return false;
}
// Ad: a-z 0-9 _ (31 harf); 'value', 'stat', 'ability' satirlari.
static bool MagPlainName(const char* word) {
    size_t n = strlen(word);
    for (size_t i = 0; i < n; ++i)
        if (!((word[i] >= 'a' && word[i] <= 'z') || (word[i] >= '0' && word[i] <= '9') || word[i] == '_')) return false;
    return n && n < 32;
}
static bool MagProjectNumber(const char* word, double low, double high, f32* out) {
    char* end = NULL;
    double v = strtod(word, &end);
    if (end == word || *end || !isfinite(v) || v < low || v > high) return false;
    *out = (f32)v;
    return true;
}
static int MagKeyByName(const char* name); // ui_layout.c
static int MagPropertyByName(const char* name); // v2.c
// stat ad deger [min N] [max N] [as gorev] | damage ad [direnc stati] | ability ad [key TUS] [cooldown SN] [charges N]
// [cost sayac|stamina N] [clip ad] [event Olay] [locked] (Eksikler 6; anlami stats.c)
static bool MagStatLine(MagProject* result, int line, char** w, int n) {
    if (n < 2 || !MagPlainName(w[1])) return MagProjectFail(line, "stat|damage|ability name: a-z 0-9 _");
    if (w[0][0] == 's') {
        if (result->stat_count == MAG_STAT_LIMIT) return MagProjectFail(line, "maximum 24 stats");
        if (strlen(w[1]) > 22) return MagProjectFail(line, "stat name: at most 22 letters");
        MagStatDef d = {.low = 0, .high = 1000000, .line = line};
        strcpy_s(d.name, sizeof(d.name), w[1]);
        for (int i = 0; i < result->stat_count; ++i)
            if (!strcmp(result->stats[i].name, w[1])) return MagProjectFail(line, "duplicate stat name");
        if (MagPropertyByName(w[1]) >= 0)
            return MagProjectFail(line,
                                  "stat name is an engine property (health, damage, speed ...): use another name with 'as'");
        bool ok = n >= 3 && n % 2 == 1 && MagProjectNumber(w[2], -1000000, 1000000, &d.start);
        for (int k = 3; ok && k + 1 < n; k += 2) {
            if (!strcmp(w[k], "min"))
                ok = MagProjectNumber(w[k + 1], -1000000, 1000000, &d.low);
            else if (!strcmp(w[k], "max"))
                ok = MagProjectNumber(w[k + 1], -1000000, 1000000, &d.high);
            else if (!strcmp(w[k], "as")) {
                for (d.role = 1; d.role < MAG_ROLE_COUNT; ++d.role)
                    if (!strcmp(w[k + 1], mag_stat_roles[d.role])) break;
                ok = d.role < MAG_ROLE_COUNT;
            } else
                ok = false;
        }
        if (!ok || d.low > d.high || d.start < d.low || d.start > d.high)
            return MagProjectFail(line,
                                  "stat name start [min N] [max N] [as health|damage|speed|attack_speed|reach|haste|lifesteal]");
        for (int i = 0; d.role && i < result->stat_count; ++i)
            if (result->stats[i].role == d.role) return MagProjectFail(line, "two stats with the same 'as' role");
        result->stats[result->stat_count++] = d;
        return true;
    }
    if (w[0][0] == 'd') {
        if (result->damage_count == MAG_DAMAGE_LIMIT) return MagProjectFail(line, "maximum 8 damage types");
        if (n > 3 || !strcmp(w[1], "type") || !strcmp(w[1], "taken"))
            return MagProjectFail(line, "damage name [resistance stat]");
        for (int i = 0; i < result->damage_count; ++i)
            if (!strcmp(result->damages[i].name, w[1])) return MagProjectFail(line, "duplicate damage type");
        MagDamageDef* d = &result->damages[result->damage_count++];
        strcpy_s(d->name, sizeof(d->name), w[1]);
        d->resist = -1;
        d->line = line;
        if (n == 3) {
            if (!MagPlainName(w[2])) return MagProjectFail(line, "damage name [resistance stat]");
            strcpy_s(d->resist_name, sizeof(d->resist_name), w[2]);
        }
        return true;
    }
    if (result->ability_count == MAG_ABILITY_LIMIT) return MagProjectFail(line, "maximum 16 abilities");
    for (int i = 0; i < result->ability_count; ++i)
        if (!strcmp(result->abilities[i].name, w[1])) return MagProjectFail(line, "duplicate ability name");
    MagAbilityDef d = {.key = -1, .charges = 1, .cost_value = -1, .line = line};
    strcpy_s(d.name, sizeof(d.name), w[1]);
    bool ok = true;
    for (int k = 2; ok && k < n; ++k) {
        const char* v = k + 1 < n ? w[k + 1] : "";
        if (!strcmp(w[k], "locked")) {
            d.locked = true;
            continue;
        }
        if (!strcmp(w[k], "key"))
            ok = (d.key = MagKeyByName(v)) >= 0;
        else if (!strcmp(w[k], "cooldown"))
            ok = MagProjectNumber(v, 0, 3600, &d.cooldown);
        else if (!strcmp(w[k], "charges"))
            ok = MagProjectInt(v, 1, 99, &d.charges);
        else if (!strcmp(w[k], "cost")) {
            ok = k + 2 < n && MagPlainName(v) && MagProjectInt(w[k + 2], 1, 1000000, &d.cost);
            if (ok) strcpy_s(d.cost_name, sizeof(d.cost_name), v);
            ++k;
        } else if (!strcmp(w[k], "clip")) {
            ok = v[0] && strlen(v) < sizeof(d.clip);
            if (ok) strcpy_s(d.clip, sizeof(d.clip), v);
        } else if (!strcmp(w[k], "event")) {
            ok = v[0] && strlen(v) < sizeof(d.event);
            if (ok) strcpy_s(d.event, sizeof(d.event), v);
        } else
            ok = false;
        ++k;
    }
    if (!ok)
        return MagProjectFail(
            line, "ability name [key K] [cooldown S] [charges N] [cost value|stamina N] [clip name] [event Name] [locked]");
    result->abilities[result->ability_count++] = d;
    return true;
}
// region ad [value sayac] rate N [max N] levels a b c [health N] [damage N] [speed N] [event Olay]
// region_level ad K [vignette N] [grain N] [darkness N] [pixel N] [grade @image.x [N]] [ambience @sound.x] [music @sound.x]
//   [particles ad|none]: K. duzeyin gorunusu ve sesi (0: ilk esigin alti); verilmeyen alan onceki duzeyden (Eksikler 16).
static int MagFxPreset(const char* name); // look.c
static bool MagRegionLine(MagProject* result, int line, char** w, int n) {
    if (n < 2 || !MagPlainName(w[1])) return MagProjectFail(line, "region name: a-z 0-9 _");
    int at = 0, v = 0;
    while (at < result->region_count && strcmp(result->regions[at].name, w[1])) ++at;
    if (!strcmp(w[0], "region")) {
        if (at < result->region_count) return MagProjectFail(line, "duplicate region name");
        if (at == MAG_REGION_LIMIT) return MagProjectFail(line, "maximum 16 regions");
        MagRegionDef* d = &result->regions[at];
        *d = (MagRegionDef){.value = -1, .line = line, .maximum = 100};
        strcpy_s(d->name, sizeof(d->name), w[1]);
        strcpy_s(d->value_name, sizeof(d->value_name), w[1]);
        for (int i = 0; i <= MAG_REGION_LEVELS; ++i)
            d->look[i].vignette = d->look[i].grain = d->look[i].darkness = d->look[i].pixel = d->look[i].amount =
                d->look[i].particles = -1;
        bool ok = true;
        for (int k = 2; ok && k < n; k += 2) {
            const char* to = k + 1 < n ? w[k + 1] : "";
            if (!strcmp(w[k], "value")) {
                ok = MagPlainName(to);
                if (ok) strcpy_s(d->value_name, sizeof(d->value_name), to);
            } else if (!strcmp(w[k], "rate"))
                ok = MagProjectNumber(to, -100000, 100000, &d->rate);
            else if (!strcmp(w[k], "max"))
                ok = MagProjectInt(to, 1, 1000000, &d->maximum);
            else if (!strcmp(w[k], "health"))
                ok = MagProjectInt(to, -90, 1000, &d->health);
            else if (!strcmp(w[k], "damage"))
                ok = MagProjectInt(to, -90, 1000, &d->damage);
            else if (!strcmp(w[k], "speed"))
                ok = MagProjectInt(to, -90, 1000, &d->speed);
            else if (!strcmp(w[k], "event")) {
                ok = to[0] && strlen(to) < sizeof(d->event);
                if (ok) strcpy_s(d->event, sizeof(d->event), to);
            } else if (!strcmp(w[k], "levels")) {
                ok = !d->level_count;
                for (; ok && k + 1 < n && MagProjectInt(w[k + 1], 1, 1000000, &v); ++k) {
                    ok = d->level_count < MAG_REGION_LEVELS && (!d->level_count || v > d->levels[d->level_count - 1]);
                    if (ok) d->levels[d->level_count++] = v;
                }
                ok = ok && d->level_count;
                --k;
            } else
                ok = false;
        }
        if (!ok || (d->level_count && d->levels[d->level_count - 1] > d->maximum))
            return MagProjectFail(line, "region name [value V] rate PER_MINUTE [max N] levels A B C (rising, 1..max, at most 8) "
                                        "[health %] [damage %] [speed %] [event Name]");
        ++result->region_count;
        return true;
    }
    if (at == result->region_count) return MagProjectFail(line, "region_level: write the region line above it first");
    MagRegionDef* d = &result->regions[at];
    if (n < 3 || !MagProjectInt(w[2], 0, d->level_count, &v))
        return MagProjectFail(line, "region_level name level (0 is below the first threshold)");
    MagRegionLevel* l = &d->look[v];
    if (l->line) return MagProjectFail(line, "region_level: once per level");
    l->line = line;
    bool ok = true;
    for (int k = 3; ok && k < n; k += 2) {
        const char* to = k + 1 < n ? w[k + 1] : "";
        const bool ref = to[0] == '@' && MagContentId(to + 1) && strlen(to) < 72;
        if (!strcmp(w[k], "vignette"))
            ok = MagProjectInt(to, 0, 100, &l->vignette);
        else if (!strcmp(w[k], "grain"))
            ok = MagProjectInt(to, 0, 100, &l->grain);
        else if (!strcmp(w[k], "darkness"))
            ok = MagProjectInt(to, 0, 100, &l->darkness);
        else if (!strcmp(w[k], "pixel"))
            ok = MagProjectInt(to, 0, 8, &l->pixel);
        else if (!strcmp(w[k], "grade")) {
            ok = !strcmp(to, "none") || (ref && !strncmp(to, "@image.", 7));
            if (ok) strcpy_s(l->grade, sizeof(l->grade), to);
            if (ok && k + 2 < n && MagProjectInt(w[k + 2], 0, 100, &l->amount)) ++k;
        } else if (!strcmp(w[k], "ambience") || !strcmp(w[k], "music")) {
            ok = !strcmp(to, "none") || (ref && MagSoundRef(to));
            if (ok) strcpy_s(w[k][0] == 'a' ? l->ambience : l->music, 72, to);
        } else if (!strcmp(w[k], "particles")) {
            l->particles = !strcmp(to, "none") ? -2 : MagFxPreset(to);
            ok = l->particles != -1;
        } else
            ok = false;
    }
    if (!ok)
        return MagProjectFail(line, "region_level name level [vignette %] [grain %] [darkness %] [pixel N] [grade @image.x [%]] "
                                    "[ambience @sound.x] [music @sound.x] [particles name|none]");
    return true;
}
static bool MagRegionLinks(MagProject* p) {
    for (int i = 0; i < p->region_count; ++i) {
        MagRegionDef* d = &p->regions[i];
        for (int k = 0; k < p->value_count; ++k)
            if (!strcmp(p->values[k], d->value_name)) d->value = k;
        if (d->value < 0) return MagProjectFail(d->line, "region: value not found (add a value line with the region's name)");
        for (int k = 0; k <= d->level_count; ++k) {
            const MagRegionLevel* l = &d->look[k];
            if ((l->ambience[0] == '@' && !MagRegisteredSound(p, l->ambience)) ||
                (l->music[0] == '@' && !MagRegisteredSound(p, l->music)))
                return MagProjectFail(l->line, "region_level: sound must be a registered @sound.id");
            bool found = l->grade[0] != '@';
            for (int e = 0; !found && e < p->count; ++e)
                found = p->entries[e].type == MAG_CONTENT_IMAGE && !strcmp(p->entries[e].id, l->grade + 1);
            if (!found) return MagProjectFail(l->line, "region_level: grade must be a registered @image.id");
        }
    }
    return true;
}
// Satirlarin birbirine baglari (sira onemsiz).
static bool MagStatLinks(MagProject* p) {
    for (int i = 0; i < p->damage_count; ++i) {
        MagDamageDef* d = &p->damages[i];
        for (int k = 0; d->resist_name[0] && k < p->stat_count; ++k)
            if (!strcmp(p->stats[k].name, d->resist_name)) d->resist = k;
        if (d->resist_name[0] && d->resist < 0) return MagProjectFail(d->line, "damage: resistance stat not found");
    }
    for (int i = 0; i < p->ability_count; ++i) {
        MagAbilityDef* a = &p->abilities[i];
        if (!a->cost) continue;
        if (!strcmp(a->cost_name, "stamina")) a->cost_value = -2;
        for (int k = 0; a->cost_value == -1 && k < p->value_count; ++k)
            if (!strcmp(p->values[k], a->cost_name)) a->cost_value = k;
        if (a->cost_value == -1) return MagProjectFail(a->line, "ability cost: value not found (value name line, or stamina)");
    }
    return true;
}
static MagSoundOption* MagSoundOptionFor(MagProject* p, const char* sound, int line) {
    for (int i = 0; i < p->sound_option_count; ++i)
        if (!strcmp(p->sound_options[i].sound, sound)) return &p->sound_options[i];
    if (p->sound_option_count == MAG_SOUND_OPTION_LIMIT) return NULL;
    MagSoundOption* o = &p->sound_options[p->sound_option_count++];
    strcpy_s(o->sound, sizeof(o->sound), sound);
    o->line = line;
    return o;
}
static char* MagTrimmed(char* s) {
    while (*s == ' ' || *s == '\t') ++s;
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = 0;
    return s;
}
// Serbest metinli satirlar (Eksikler 19), kelimelere bolunmeden: caption @sound.x Metin ve
// award ad KOSUL|none [@image.x] [hidden] | Baslik | Aciklama. 0: baska satir, 1: alindi, -1: hatali.
static int MagProjectTextLine(char* row, int line, MagProject* p) {
    char word[16] = "", first[80] = "", cond[80] = "";
    int at = 0;
    row = MagTrimmed(row);
    if (sscanf_s(row, "%15s %79s %n", word, (unsigned)sizeof(word), first, (unsigned)sizeof(first), &at) < 1) return 0;
    if (!strcmp(word, "caption")) {
        const char* text = at ? row + at : "";
        if (!MagSoundRef(first) || !text[0] || strlen(text) >= MAG_CAPTION_BYTES)
            return (void)MagProjectFail(line, "caption @sound.id TEXT (at most 95 bytes)"), -1;
        MagSoundOption* o = MagSoundOptionFor(p, first, line);
        if (!o) return (void)MagProjectFail(line, "maximum 512 sounds with tempo/vary/alt/caption"), -1;
        if (o->caption[0]) return (void)MagProjectFail(line, "one caption per sound"), -1;
        strcpy_s(o->caption, sizeof(o->caption), text);
        return 1;
    }
    if (strcmp(word, "award")) return 0;
    static const char usage[] = "award name CONDITION|none [@image.x] [hidden] | Title | Description";
    char* title = strchr(row, '|');
    if (!title || !at) return (void)MagProjectFail(line, usage), -1;
    *title++ = 0;
    char* about = strchr(title, '|');
    if (about) *about++ = 0;
    title = MagTrimmed(title);
    about = about ? MagTrimmed(about) : "";
    MagAwardDef d = {.line = line};
    bool ok = MagPlainName(first) && strlen(first) < sizeof(d.name) && title[0] && strlen(title) < sizeof(d.title) &&
              strlen(about) < sizeof(d.about) && !strchr(about, '|');
    int used = 0;
    char* rest = (size_t)at <= strlen(row) ? row + at : "";
    ok = ok && sscanf_s(rest, "%79s %n", cond, (unsigned)sizeof(cond), &used) == 1 && strlen(cond) < sizeof(d.cond) &&
         (!strcmp(cond, "none") || MagScreenCond(cond, NULL));
    char* context = NULL;
    for (char* w = ok ? strtok_s(rest + (used ? (size_t)used : strlen(rest)), " \t", &context) : NULL; w && ok;
         w = strtok_s(NULL, " \t", &context)) {
        if (!strcmp(w, "hidden") && !d.hidden)
            d.hidden = true;
        else if (w[0] == '@' && !d.image[0] && strlen(w) < sizeof(d.image))
            strcpy_s(d.image, sizeof(d.image), w);
        else
            ok = false;
    }
    if (!ok) return (void)MagProjectFail(line, usage), -1;
    for (int i = 0; i < p->award_count; ++i)
        if (!strcmp(p->awards[i].name, first)) return (void)MagProjectFail(line, "duplicate award name"), -1;
    if (p->award_count == MAG_AWARD_LIMIT) return (void)MagProjectFail(line, "maximum 64 awards"), -1;
    strcpy_s(d.name, sizeof(d.name), first);
    if (strcmp(cond, "none")) strcpy_s(d.cond, sizeof(d.cond), cond);
    strcpy_s(d.title, sizeof(d.title), title);
    strcpy_s(d.about, sizeof(d.about), about);
    p->awards[p->award_count++] = d;
    return 1;
}
static bool MagParseProject(char* text, MagProject* result) {
    memset(result, 0, sizeof(*result));
    result->capacity = mag_cap_default;
    int line = 0;
    bool header = false;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        if (header) {
            const int raw = MagProjectTextLine(row, line, result);
            if (raw < 0) return false;
            if (raw) continue;
        }
        char* words[24];
        int count = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word; word = strtok_s(NULL, " \t\r", &context)) {
            bool wide = count && (!strcmp(words[0], "stat") || !strcmp(words[0], "ability") || !strcmp(words[0], "region") ||
                                  !strcmp(words[0], "region_level"));
            if (count == (wide ? 24 : 4)) return MagProjectFail(line, "too many fields");
            words[count++] = word;
        }
        if (!count) continue;
        if (!header) {
            if (count != 2 || strcmp(words[0], "MAG_PROJECT") || strcmp(words[1], "1"))
                return MagProjectFail(line, "expected MAG_PROJECT 1");
            header = true;
            continue;
        }
        if (!strcmp(words[0], "value") || !strcmp(words[0], "flag")) {
            // value ad / flag ad [forever]: GAME uzerinden okunan adli oyun durumu. forever: yeni oyun ve kayit yukleme silmez.
            bool flag = words[0][0] == 'f';
            int* n = flag ? &result->flag_count : &result->value_count;
            bool forever = count == 3 && !strcmp(words[2], "forever");
            size_t length = count == 2 || forever ? strlen(words[1]) : 0;
            if (!length || length >= 32)
                return MagProjectFail(line, "expected value name or flag name (then optionally: forever)");
            for (size_t i = 0; i < length; ++i)
                if (!((words[1][i] >= 'a' && words[1][i] <= 'z') || (words[1][i] >= '0' && words[1][i] <= '9') ||
                      words[1][i] == '_'))
                    return MagProjectFail(line, "value/flag name: a-z 0-9 _");
            for (int i = 0; i < result->value_count; ++i)
                if (!strcmp(result->values[i], words[1])) return MagProjectFail(line, "duplicate value/flag name");
            for (int i = 0; i < result->flag_count; ++i)
                if (!strcmp(result->flags[i], words[1])) return MagProjectFail(line, "duplicate value/flag name");
            if (*n == MAG_GAME_VALUE_LIMIT) return MagProjectFail(line, "maximum 512 values and 512 flags");
            strcpy_s(flag ? result->flags[*n] : result->values[*n], 32, words[1]);
            (flag ? result->flag_forever : result->value_forever)[*n] = forever;
            ++*n;
            continue;
        }
        if (!strcmp(words[0], "on")) {
            static const char* events[4] = {"hit", "hurt", "death", "footstep"};
            int k = 0, at = result->player_event_count;
            while (k < 4 && count == 4 && strcmp(words[2], events[k])) ++k;
            if (count != 4 || strcmp(words[1], "player") || k == 4 || strlen(words[3]) >= 64)
                return MagProjectFail(line, "on player hit|hurt|death|footstep Event");
            for (int i = 0; i < at; ++i)
                if (!strcmp(result->player_events[i].event, words[2])) return MagProjectFail(line, "duplicate player event");
            strcpy_s(result->player_events[at].event, 12, words[2]);
            strcpy_s(result->player_events[at].name, 64, words[3]);
            result->player_events[at].line = line;
            ++result->player_event_count;
            continue;
        }
        if (!strcmp(words[0], "stat") || !strcmp(words[0], "damage") || !strcmp(words[0], "ability")) {
            if (!MagStatLine(result, line, words, count)) return false;
            continue;
        }
        if (!strcmp(words[0], "region") || !strcmp(words[0], "region_level")) {
            if (!MagRegionLine(result, line, words, count)) return false;
            continue;
        }
        if (!strcmp(words[0], "capacity")) {
            // capacity props|enemies|items|sounds|actions N (22.2b): kapasite; bellek arenadan.
            static const char* kinds[5] = {"props", "enemies", "items", "sounds", "actions"};
            int k = 0;
            for (; k < 5 && count == 3; ++k)
                if (!strcmp(words[1], kinds[k])) break;
            char* end = NULL;
            long n = count == 3 ? strtol(words[2], &end, 10) : 0;
            int* field = &result->capacity.props;
            if (count != 3 || k == 5 || !end || *end)
                return MagProjectFail(line, "capacity props|enemies|items|sounds|actions N");
            if (n < (&mag_cap_min.props)[k] || n > (&mag_cap_max.props)[k]) {
                char reason[96];
                sprintf_s(reason, sizeof(reason), "capacity %s must be %d..%d", kinds[k], (&mag_cap_min.props)[k],
                          (&mag_cap_max.props)[k]);
                return MagProjectFail(line, reason);
            }
            field[k] = (int)n;
            result->capacity_given[k] = true;
            continue;
        }
        if (!strcmp(words[0], "footstep")) {
            // footstep zemin @sound.kimlik: zemin adi a-z 0-9 _ (oda 'floor' ve alan 'floor' kayitlari kullanir).
            size_t length = count == 3 ? strlen(words[1]) : 0;
            bool ok = length && length < 32 && words[2][0] == '@' && MagContentId(words[2] + 1) && strlen(words[2]) < 72;
            for (size_t i = 0; ok && i < length; ++i)
                ok = (words[1][i] >= 'a' && words[1][i] <= 'z') || (words[1][i] >= '0' && words[1][i] <= '9') ||
                     words[1][i] == '_';
            if (!ok) return MagProjectFail(line, "footstep floor @sound.id (floor: a-z 0-9 _)");
            for (int i = 0; i < result->footstep_count; ++i)
                if (!strcmp(result->footsteps[i].floor, words[1])) return MagProjectFail(line, "duplicate footstep floor");
            if (result->footstep_count == MAG_FOOTSTEP_LIMIT) return MagProjectFail(line, "maximum 64 footstep floors");
            MagFootstepEntry* f = &result->footsteps[result->footstep_count];
            result->footstep_lines[result->footstep_count++] = line;
            strcpy_s(f->floor, sizeof(f->floor), words[1]);
            strcpy_s(f->sound, sizeof(f->sound), words[2]);
            continue;
        }
        if (!strcmp(words[0], "relief")) {
            const int percent = count == 4 ? atoi(words[3]) : 100;
            if (count < 3 || count > 4 || strncmp(words[1], "@image.", 7) || strncmp(words[2], "@image.", 7) ||
                !strcmp(words[1], words[2]) || strlen(words[1]) >= 72 || strlen(words[2]) >= 72 || percent < 10 || percent > 300)
                return MagProjectFail(
                    line, "relief @image.id @image.relief [10..300] (normal map of the same size: red right, green up)");
            for (int i = 0; i < result->relief_count; ++i)
                if (!strcmp(result->reliefs[i].image, words[1])) return MagProjectFail(line, "relief: once per image");
            if (result->relief_count == MAG_PALETTE_LIMIT) return MagProjectFail(line, "maximum 128 images with a relief");
            MagPaletteDef* p = &result->reliefs[result->relief_count++];
            strcpy_s(p->image, sizeof(p->image), words[1]);
            strcpy_s(p->palette, sizeof(p->palette), words[2]);
            p->line = line, p->percent = percent;
            continue;
        }
        if (!strcmp(words[0], "palette")) {
            if (count != 3 || strncmp(words[1], "@image.", 7) || strncmp(words[2], "@image.", 7) || !strcmp(words[1], words[2]) ||
                strlen(words[1]) >= 72 || strlen(words[2]) >= 72)
                return MagProjectFail(
                    line, "palette @image.id @image.palette (first row: colours of the image, each row below: a palette)");
            for (int i = 0; i < result->palette_count; ++i)
                if (!strcmp(result->palettes[i].image, words[1])) return MagProjectFail(line, "palette: once per image");
            if (result->palette_count == MAG_PALETTE_LIMIT) return MagProjectFail(line, "maximum 128 images with a palette");
            MagPaletteDef* p = &result->palettes[result->palette_count++];
            strcpy_s(p->image, sizeof(p->image), words[1]);
            strcpy_s(p->palette, sizeof(p->palette), words[2]);
            p->line = line;
            continue;
        }
        if (!strcmp(words[0], "tempo") || !strcmp(words[0], "vary") || !strcmp(words[0], "alt")) {
            char kind = words[0][0];
            if (count < 3 || !MagSoundRef(words[1])) return MagProjectFail(line, "tempo|vary|alt @sound.id ...");
            MagSoundOption* o = MagSoundOptionFor(result, words[1], line);
            if (!o) return MagProjectFail(line, "maximum 512 sounds with tempo/vary/alt/caption");
            if (kind == 't') {
                int beats = 4;
                if (o->bpm || count > 4 || !MagProjectInt(words[2], 30, 300, &o->bpm) ||
                    (count == 4 && !MagProjectInt(words[3], 1, 16, &beats)))
                    return MagProjectFail(line, "tempo @sound.id BPM 30..300 [beats 1..16], once per sound");
                o->beats = beats;
            } else if (kind == 'v') {
                if (o->pitch || o->volume || count != 4 || !MagProjectInt(words[2], 0, 50, &o->pitch) ||
                    !MagProjectInt(words[3], 0, 90, &o->volume))
                    return MagProjectFail(line, "vary @sound.id PITCH 0..50 VOLUME 0..90 (percent), once per sound");
            } else {
                if (count != 3 || !MagSoundRef(words[2]) || !strcmp(words[1], words[2]))
                    return MagProjectFail(line, "alt @sound.id @sound.other");
                for (int i = 0; i < o->alt_count; ++i)
                    if (!strcmp(o->alts[i], words[2])) return MagProjectFail(line, "duplicate alt");
                if (o->alt_count == MAG_SOUND_ALT_LIMIT) return MagProjectFail(line, "maximum 4 alt sounds per sound");
                o->alt_lines[o->alt_count] = line;
                strcpy_s(o->alts[o->alt_count++], 72, words[2]);
            }
            continue;
        }
        int type = 0;
        for (; type < MAG_CONTENT_TYPES; ++type)
            if (!strcmp(words[0], mag_content_types[type])) break;
        if (count != 3 || type == MAG_CONTENT_TYPES) return MagProjectFail(line, "expected type id file");
        if (!MagContentId(words[1]) || !MagContentFile(words[2], (MagContentType)type))
            return MagProjectFail(line, "invalid id, path or extension");
        for (int i = 0; i < result->count; ++i) {
            if (!strcmp(words[1], result->entries[i].id)) return MagProjectFail(line, "duplicate content id");
            if (!_stricmp(words[2], result->entries[i].file)) return MagProjectFail(line, "file already has an id");
        }
        if (result->count == MAG_CONTENT_LIMIT) return MagProjectFail(line, "maximum 4096 assets");
        MagContent* entry = &result->entries[result->count++];
        entry->type = (MagContentType)type;
        strcpy_s(entry->id, sizeof(entry->id), words[1]);
        strcpy_s(entry->file, sizeof(entry->file), words[2]);
    }
    if (!header || !result->count) return MagProjectFail(line, "empty project");
    if (!MagStatLinks(result) || !MagRegionLinks(result)) return false;
    if (result->capacity.enemies > result->capacity.props)
        return MagProjectFail(line, "capacity enemies cannot exceed capacity props");
    for (int f = 0; f < result->footstep_count; ++f) {
        bool found = false;
        for (int i = 0; i < result->count; ++i)
            if (result->entries[i].type == MAG_CONTENT_SOUND && !strcmp(result->entries[i].id, result->footsteps[f].sound + 1))
                found = true;
        if (!found) return MagProjectFail(result->footstep_lines[f], "footstep sound must be a registered @sound.id");
    }
    for (int k = 0; k < result->palette_count; ++k) {
        int found = 0;
        for (int i = 0; i < result->count; ++i)
            if (result->entries[i].type == MAG_CONTENT_IMAGE)
                found += !strcmp(result->entries[i].id, result->palettes[k].image + 1) +
                         !strcmp(result->entries[i].id, result->palettes[k].palette + 1);
        if (found != 2) return MagProjectFail(result->palettes[k].line, "palette images must be registered @image.id");
    }
    for (int k = 0; k < result->relief_count; ++k) {
        int found = 0;
        for (int i = 0; i < result->count; ++i)
            if (result->entries[i].type == MAG_CONTENT_IMAGE)
                found += !strcmp(result->entries[i].id, result->reliefs[k].image + 1) +
                         !strcmp(result->entries[i].id, result->reliefs[k].palette + 1);
        if (found != 2) return MagProjectFail(result->reliefs[k].line, "relief images must be registered @image.id");
    }
    for (int k = 0; k < result->sound_option_count; ++k) {
        const MagSoundOption* o = &result->sound_options[k];
        if (!MagRegisteredSound(result, o->sound))
            return MagProjectFail(o->line, "tempo/vary/alt/caption sound must be a registered @sound.id");
        for (int i = 0; i < o->alt_count; ++i)
            if (!MagRegisteredSound(result, o->alts[i]))
                return MagProjectFail(o->alt_lines[i], "alt sound must be a registered @sound.id");
    }
    for (int k = 0; k < result->award_count; ++k) {
        const MagAwardDef* d = &result->awards[k];
        bool found = !d->image[0];
        for (int i = 0; i < result->count && !found; ++i)
            found = result->entries[i].type == MAG_CONTENT_IMAGE && !strcmp(result->entries[i].id, d->image + 1);
        if (!found) return MagProjectFail(d->line, "award image must be a registered @image.id");
    }
    return true;
}
static int MagFindContent(const char* id) {
    if (id)
        for (int i = 0; i < mag_project.count; ++i)
            if (!strcmp(id, mag_project.entries[i].id)) return i;
    return -1;
}
// images.c: gorsel dosyasinin (sprites\\x.png) palet ve kabarti dosyasi.
static int MagLinkedFile(const MagPaletteDef* links, int count, const char* image, char* palette, size_t cap) { // sira + 1; 0 yok
    for (int k = 0; k < count; ++k) {
        int at = MagFindContent(links[k].image + 1), other = MagFindContent(links[k].palette + 1);
        if (at < 0 || other < 0) continue;
        const char *a = mag_project.entries[at].file, *b = image;
        while (*a && *b && (tolower((unsigned char)*a) == tolower((unsigned char)*b) || (*a == '/' && *b == '\\'))) ++a, ++b;
        if (*a || *b) continue;
        strcpy_s(palette, cap, mag_project.entries[other].file);
        return k + 1;
    }
    return 0;
}
static bool MagPaletteFile(const char* image, char* palette, size_t cap) {
    return MagLinkedFile(mag_project.palettes, mag_project.palette_count, image, palette, cap) > 0;
}
static bool MagReliefFile(const char* image, char* relief, size_t cap, int* percent) {
    const int at = MagLinkedFile(mag_project.reliefs, mag_project.relief_count, image, relief, cap);
    if (at) *percent = mag_project.reliefs[at - 1].percent;
    return at > 0;
}
static int MagCountContent(MagContentType type) {
    int n = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == type) ++n;
    return n;
}
const char* MagContentFileAt(MagContentType type, int ordinal) {
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == type && ordinal-- == 0) return mag_project.entries[i].file;
    return NULL;
}
static int MagContentAt(MagContentType type, int ordinal) { // turun sirasindan icerik dizisindeki yeri (yoksa -1)
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == type && ordinal-- == 0) return i;
    return -1;
}
int MagContentOrdinal(const char* reference, MagContentType expected) {
    if (!reference) return -1;
    if (reference[0] == '@') ++reference;
    int ordinal = 0;
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == expected) {
            if (!strcmp(mag_project.entries[i].id, reference)) return ordinal;
            ++ordinal;
        }
    return -1;
}
int MagGameValueId(const char* name) {
    if (!name) return -1;
    // GAME duzeni (content.h ile ayni): bayrak 0..511, deger 512..1023.
    for (int i = 0; i < mag_project.flag_count; ++i)
        if (!_stricmp(mag_project.flags[i], name)) return i;
    for (int i = 0; i < mag_project.value_count; ++i)
        if (!_stricmp(mag_project.values[i], name)) return MAG_GAME_VALUE_LIMIT + i;
    return -1;
}
// Kayit adi -> uretilen sabit adi: room.office -> ROOM_OFFICE, value trust -> TRUST.
static void MagConstantName(const char* id, char* out, size_t size) {
    size_t n = 0;
    for (; id[n] && n + 1 < size; ++n) {
        char c = id[n];
        out[n] = (char)(c == '.' || c == '-' ? '_' : (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c);
    }
    out[n] = 0;
}
const char* MagContentPath(const char* reference, MagContentType expected) {
    if (!reference || reference[0] != '@') return reference;
    int index = MagFindContent(reference + 1);
    if (index < 0 || mag_project.entries[index].type != expected) {
        sprintf_s(mag_project_error, sizeof(mag_project_error), "PROJECT %.160s: %s", reference,
                  index < 0 ? "unknown content id" : "wrong content type");
        return NULL;
    }
    return mag_project.entries[index].file;
}
static void MagFontsReset(void); // fonts.c
static void MagLanguageReset(void); // translation.c
static void MagScreensReset(void); // screens.c
static void MagKitMapReset(void); // play_kit.c
static bool MagCapacityApply(const MagCapacity* want); // metrics.c (22.2b)
static bool MagProjectLoad(const char* file);
// Kapasiteyi icerikten hesaplar (27.3): esya, ses ve eylem kayit sayisi; nesneler icin en kalabalik odanin satir sayisi
// (her satir en cok bir nesne kurar) ve kodla kurulanlar icin yarisi kadar pay. 'capacity' ile verilen deger aynen kalir.
// Kucuk projede varsayilanlar degismez; kapasite bir calisma boyunca sabittir.
static void MagCapacityAuto(MagProject* project) {
    int counts[MAG_CONTENT_TYPES] = {0}, lines = 0;
    static char room[MAG_ROOM_TEXT_BYTES];
    for (int i = 0; i < project->count; ++i) {
        const MagContent* e = &project->entries[i];
        ++counts[e->type];
        if (e->type != MAG_CONTENT_ROOM || !MagReadRoomText(e->file, room, sizeof(room))) continue;
        int n = 0;
        for (const char* p = room; *p;) {
            while (*p == ' ' || *p == '\t' || *p == '\r') ++p;
            if (*p && *p != '\n' && *p != '#') ++n;
            while (*p && *p != '\n') ++p;
            if (*p) ++p;
        }
        if (n > lines) lines = n;
    }
    int want[5] = {lines + lines / 2 + 32, lines, counts[MAG_CONTENT_ITEM], counts[MAG_CONTENT_SOUND],
                   counts[MAG_CONTENT_ACTION]};
    int* field = &project->capacity.props;
    for (int k = 0; k < 5; ++k) {
        if (project->capacity_given[k]) continue;
        int value = (&mag_cap_default.props)[k];
        if (want[k] > value) value = want[k];
        if (value > (&mag_cap_max.props)[k]) value = (&mag_cap_max.props)[k];
        field[k] = value;
    }
    if (!project->capacity_given[1] && field[1] > field[0]) field[1] = field[0];
    if (!project->capacity_given[0] && field[0] < field[1]) field[0] = field[1];
}
bool Project(const char* file) {
    double begin = MagNowUs();
    bool ok = MagProjectLoad(file);
    mag_metrics.project_ms = (MagNowUs() - begin) / 1000.0;
    return ok;
} // olcum (22.2a)
static bool MagProjectLoad(const char* file) {
    mag_project_error[0] = 0;
    if (!MagCanLoadProject()) return MagProjectFail(0, "load before Player or Room in Start");
    static char text[1 << 20]; // 27.3: binlerce icerik satiri
    static MagProject candidate; // 512 icerik: yigin yerine statik
    if (!MagReadDataText(file, text, sizeof(text))) return MagProjectFail(0, "cannot read manifest");
    if (!MagParseProject(text, &candidate)) return false;
    MagCapacityAuto(&candidate); // 27.3: icerikten kapasite
    if (!MagCapacityApply(&candidate.capacity)) return MagProjectFail(0, mag_capacity_error);
    mag_project = candidate;
    MagPaletteReset(); // palet baglari yeni projeden
    MagFontsReset();
    MagLanguageReset();
    MagScreensReset();
    MagKitMapReset(); // fontlar ve ceviriler yeni projeden yuklenir
    // Esya, ses, eylem ve mini oyun kayitlari kendiliginden yuklenir (v2.c).
    if (!MagProjectSetup()) return false;
    MagStatsProject(); // oyuncunun baslangic statlari (Eksikler 6)
    MagProfileProject(); // butun kayitlarda ortak bayrak ve sayaclar (Eksikler 7)
    // Kodsuz konusma (Asama 20.1): bir oda 'talk' kaydi kullaniyorsa anlati burada yuklenir (Narrative cagrisi gerekmez).
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_ROOM) {
            static char room[MAG_ROOM_TEXT_BYTES];
            if (!MagReadRoomText(mag_project.entries[i].file, room, sizeof(room))) continue;
            bool talk = !strncmp(room, "talk ", 5) || strstr(room, "\ntalk ") != NULL || !strncmp(room, "bark ", 5) ||
                        strstr(room, "\nbark ") != NULL; // ara laf da anlatiyi ister (25.6c)
            if (talk) {
                if (!Narrative())
                    return MagProjectFail(0, "room uses talk but the narrative failed to load - see the narrative error");
                return true;
            }
        }
    // Diyalogu betik, kural, defter ya da ekran acacak (Eksikler 7): yine yuklenir; hatasi Error()'da gorunur, oyunu durdurmaz.
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_DIALOGUE) {
            (void)Narrative();
            break;
        }
    return true;
}
