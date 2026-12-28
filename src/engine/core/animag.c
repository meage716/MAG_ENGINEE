// Paylasilan degismez klip tanimi; her karakterin ayri oynatma durumu vardir.
#include "data_file.h"
#include "../renderer/images.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
// Ilk 7 durum motorun kendiliginden sectigi cekirdek durumlardir (eksik uyarisi yalniz bunlar icin); eşya al, kapi ac
// ve konus (Asama 19.5) yalniz PlayClip / Play ile oynar. Dusme Play ile, tirmanma merdivende kendiliginden (25.5b).
enum {
    MAG_ANIM_IDLE,
    MAG_ANIM_WALK,
    MAG_ANIM_RUN,
    MAG_ANIM_ATTACK,
    MAG_ANIM_HURT,
    MAG_ANIM_DEATH,
    MAG_ANIM_DODGE,
    MAG_ANIM_PICKUP,
    MAG_ANIM_OPEN,
    MAG_ANIM_TALK,
    MAG_ANIM_FALL,
    MAG_ANIM_CLIMB,
    MAG_ANIM_COUNT
};
#define MAG_ANIM_CORE 7
#define MAG_ANIM_TEXT_BYTES (1 << 17) // .animag en cok 128 KiB (cok dosyali karakter, ozel klip noktalari)
// ms: karenin ozel suresi (0 = 1/fps); timed: en az bir ozel sure var (yoksa eski esit adim formulu).
// rows: klibin sayfadaki satir sayisi; 0 sayfanin yon sayisi (directions). 1: tek satir, her yonde ayni;
// 4: 8 yonlu sayfada caprazlar yanin satiri. Iceri alma sayfayi sigdirmak icin kullanir (tek yonlu klip 8 satir kaplamaz).
typedef struct {
    bool defined, loop, timed;
    int row, column, count, fps, rows;
    unsigned short ms[64];
} MagAnimClip;
typedef struct {
    bool defined;
    int x, y;
} MagAnimGrip;
// Kare noktalari: pivot (cizimde ayak/merkez), el (tutulan esya), ayak (adim). Kare tanimsizsa klibin ilk karesi.
enum { MAG_POINT_PIVOT, MAG_POINT_HAND, MAG_POINT_FOOT, MAG_POINT_COUNT };
typedef struct {
    bool defined;
    short x, y;
} MagAnimPoint;
// Durum cesidi (25.5b): 'variant durum ad satir sutun sayi fps loop|once'. Hasar: light/heavy darbeye gore; olum: front/back
// darbenin yonune gore (heavy yerine knockback, front yerine knees de olabilir); diger adlar (ve taban klip) belirlenimci
// sirayla. Cesitler kare olayi tasimaz.
typedef struct {
    int state;
    char name[16];
    MagAnimClip clip;
} MagAnimVariant;
// Adli ozel klipler (27.8a): 'clip <ad> satir sutun sayi fps loop|once' durum adi degilse hikayeye ozgu klip olur
// (otur, seans, kaybol ...). Kimligi MAG_ANIM_COUNT + sira; duruslarda durum gibi tasinir (kayit semasi degismez).
// Betikten PlayAnimation(nesne, "ad") oynatir; sayfadaki noktalari bekleme klibininkileri kullanir.
enum { MAG_ANIM_CUSTOM = 48 };
// Dovus: karakterin kendi saldirilari. 'combo <klip> angle= reach= damage= hit= active= window=' (satir
// sirasi dizinin sirasi; hasar saldiri gucunun yuzdesi, hit ilk etkin kare, window vurustan sonra sonrakine sure ms;
// 'right=300 down=210 ...' o yonun kendi menzili; 'auto' yazilmayan menzil, hit ve active'i motor vurus efektinin
// cizimden olcer: MagComboMeasure),
// 'dash <klip|none> distance= time= guard= cooldown=' (atilma; oyuna ozgu kurallar -hak, carpma- oyunun betiginde:
// Set(PLAYER, DASH_READY), Get(PLAYER, DASHING)), 'fx_sheet <gorsel>' + 'fx <klip> <yon> <kare> sx sy w
// h ox oy [behind]' (vurus efekti: efekt sayfasindaki dikdortgen, karakter karesinin hucresinde ox,oy'ye cizilir; behind
// govdenin arkasinda). Kayit durumu degil: animasyonla yuklenir.
enum { MAG_ANIM_FX = 2048, MAG_ANIM_XPOINTS = 4096, MAG_COMBO_MAX = 8 };
typedef struct {
    short clip, sx, sy, w, h, ox, oy;
    unsigned char direction, frame, behind;
} MagAnimFx;
typedef struct {
    int clip, angle, reach, damage, hit, active, window;
    int dir_reach[8]; // o yonun yazilan menzili (0: yok)
    bool fit; // 'auto'
    int given; // 'auto' iken elle yazilanlar: MAG_COMBO_REACH | MAG_COMBO_HIT | MAG_COMBO_ACTIVE
    int measured[8]; // cizimden olculen menzil, karenin pikseli (0: olculemedi)
    int strike[8]; // olculen yonde efektin bakilan yonun ustunden gectigi kare (measured 0 iken anlamsiz)
} MagAnimCombo;
enum { MAG_COMBO_REACH = 1, MAG_COMBO_HIT = 2, MAG_COMBO_ACTIVE = 4 };
typedef struct {
    bool defined;
    int clip, distance, time, guard, cooldown; // clip -1: klipsiz
} MagAnimDash;
// Kare kayitlari (Eksikler 5, uygulama spots.c): 'cue <klip> <kare> [sound @sound.x] [effect @anim.x] [at feet|center|hand]
// [turn]' o kare gorununce ses/efekt (turn: efekt bakilan yone doner); 'hit [sound ..] [effect ..] [turn]' vurus tutunca
// hedefin ustunde; 'stretch <klip> @image.parca [tip @image.uc] [reach N] [from KARE] [to KARE] [out MS] [back MS]' klip
// oynarken elden nisan yonunde parca parca uzayan silah (reach yoksa vurusun menzili).
enum { MAG_CUE_FEET, MAG_CUE_CENTER, MAG_CUE_HAND };
enum { MAG_CUE_MAX = 64, MAG_CUE_HITS = 8, MAG_STRETCH_MAX = 8 };
typedef struct {
    int clip, frame, at;
    bool turn;
    char sound[72], effect[72];
} MagAnimCue;
typedef struct {
    int clip, reach, from, to, out, back; // to -1: son kare
    int image, tip_image; // yuklenince dolar
    char part[72], tip[72];
} MagAnimStretch;
// Takili parca (28.4): 'wear @image.x [at hand|foot|pivot|center] [x N] [y N] [dir YON] [behind] [when KOSUL]' govdenin ustune
// (behind: arkasina) her karede cizilir; resmin ortasi noktaya gelir, x/y karenin pikseli. 'sheet': resim ana sayfayla ayni
// yerlesimde kare sayfasidir (Aseprite'ta "+ad" katmani), her kareye kendi hucresi. when: ekran kosulu (screens.c), cizim
// aninda okunur; oyun durumu degildir.
enum { MAG_WEAR_MAX = 16, MAG_WEAR_CENTER = MAG_POINT_COUNT };
typedef struct {
    char picture[72], when[64];
    int image, x, y, at, dir; // image -1: henuz yuklenmedi (editor adiyla bulur); dir -1: butun yonler
    bool behind, sheet;
} MagAnimWear;
typedef struct {
    char file[256];
    int image, width, height;
    MagAnimClip clips[MAG_ANIM_COUNT];
    MagAnimClip customs[MAG_ANIM_CUSTOM];
    char custom_names[MAG_ANIM_CUSTOM][24];
    int custom_count;
    char warning[160];
    MagAnimVariant variants[16];
    int variant_count;
    bool attack_phases;
    int prepare_frames, active_frames;
    MagAnimGrip grips[4][64];
    MagAnimPoint points[MAG_POINT_COUNT][MAG_ANIM_COUNT][4][64];
    // ozel kliplerin ve capraz yonlerin noktalari (kamci 'el' noktasi): liste, en cok MAG_ANIM_XPOINTS.
    struct {
        unsigned char kind, direction, frame;
        short clip, x, y;
    } xpoints[MAG_ANIM_XPOINTS];
    int xpoint_count;
    struct {
        int clip, frame, id;
    } events[32];
    int event_count;
    int directions, facing; // 27.8b: 'directions 8' klip basina sekiz satir (asagi, sol, sag, yukari, sol-asagi, sag-asagi,
        // sol-yukari, sag-yukari); 25.5g: 'directions 1' tek yon (klip basina bir satir), 'facing left|right' cizilen yan (1/2)
    int scale; // 25.7d: 'scale YUZDE' cizim boyu carpisma kutusuna gore (0: %100); boyali buyuk karakter, kucuk ayak kutusu
    int foot; // 'native': bekleme karesinde ayaklarin kapladigi en, karenin pikseli (golgenin genisligi)
    int tall; // bekleme karesinde (onden) cizilen boy, karenin pikseli (arkasina gecilen nesnenin saydamlasmasi)
    bool
        native; // 'native' karenin kendi piksel boyu (oda gorselleri gibi mag_pixel_scale x scale); kutu yalniz ayak
    char fx_sheet[256]; // dovus kayitlari (yukarida)
    int fx_image, fx_count, combo_count;
    MagAnimFx fx[MAG_ANIM_FX];
    MagAnimCombo combo[MAG_COMBO_MAX];
    MagAnimDash dash;
    MagAnimCue cues[MAG_CUE_MAX], hit;
    MagAnimStretch stretch[MAG_STRETCH_MAX];
    int cue_count, stretch_count;
    MagAnimWear wear[MAG_WEAR_MAX];
    int wear_count;
} MagAnimSet;
// variant: secili cesit+1 (0 taban); context: 1 agir darbe, 2 arkadan; picks: belirlenimci secim sayaci; attach: elde tutulan
// gorsel sirasi+1, grip: tutma noktasi. from_*/blend ve reserved_skin eski iskeletten (27.5e kaldirildi): kayit semasi
// degismesin diye yerinde duran, kullanilmayan alanlar.
typedef struct {
    bool enabled;
    int set, state, frame, direction;
    f32 time, last_x, last_y;
    uint64_t events;
    int observed_state, observed_frame, forced, queued, cycles, observed_cycle;
    bool manual, done;
    int variant, context, picks, from_state, from_variant;
    f32 from_time, blend;
    char reserved_skin[16];
    int attach;
    f32 grip_x, grip_y;
    int side;
} MagAnimPose; // side (25.5g): son yan yon (1 sol, 2 sag; 0 yok); eski dolgu baytinda, kayit semasi degismez
enum { MAG_ANIM_SET_LIMIT = 128 }; // 27.3 (eskiden 8): her karakterin kendi animasyon dosyasi
static MagAnimSet mag_anim_sets[MAG_ANIM_SET_LIMIT];
static int mag_anim_set_count;
// Dunya pikseli / sanat pikseli: oda gorselleri ve 'native' animasyonlar bu olcekte cizilir (ayar art_scale, varsayilan 2).
static int mag_pixel_scale = 2;
static f32 mag_pose_shrink = 1; // cukura dusen oyuncu (exploration.c), yalniz cizim sirasinda
static f32 mag_pose_native_scale = 1; // 'anim' kayitli nesnenin kendi olcegi (set ad scale), yalniz cizim sirasinda
static MagAnimPose mag_player_pose;
static f32 mag_animation_hurt;
static char mag_anim_error[192], mag_anim_warning[160];
static int mag_cue_hits[MAG_CUE_HITS], mag_cue_hit_count; // son MagObservePose'un yakaladigi 'cue' siralari (yalniz o an)
static const char* mag_anim_names[MAG_ANIM_COUNT] = {"idle",  "walk",   "run",  "attack", "hurt", "death",
                                                     "dodge", "pickup", "open", "talk",   "fall", "climb"};
static bool MagScreenCond(const char* s, bool* value); // screens.c: "GAME.anahtar", "GAME.gun>=2&!GAME.gece"
static const char* mag_point_names[MAG_POINT_COUNT] = {"pivot", "hand", "foot"};
static const char* mag_direction_names[4] = {"down", "left", "right", "up"};
// 27.8b satir sirasi: asagi, sol, sag, yukari, sol-asagi, sag-asagi, sol-yukari, sag-yukari (noktalar 8 yonu de tasir).
static const char* mag_direction8_names[8] = {"down", "left", "right", "up", "downleft", "downright", "upleft", "upright"};
// Klip kimligi: durum (0..11) ya da MAG_ANIM_COUNT + ozel klip sirasi; ad bilinmiyorsa -1.
static int MagAnimClipByName(const MagAnimSet* set, const char* name) {
    for (int s = 0; s < MAG_ANIM_COUNT; ++s)
        if (!strcmp(name, mag_anim_names[s])) return s;
    for (int k = 0; k < set->custom_count; ++k)
        if (!strcmp(name, set->custom_names[k])) return MAG_ANIM_COUNT + k;
    return -1;
}
static MagAnimClip* MagAnimClipAt(MagAnimSet* set, int id) {
    if (id >= 0 && id < MAG_ANIM_COUNT) return &set->clips[id];
    if (id >= MAG_ANIM_COUNT && id < MAG_ANIM_COUNT + set->custom_count) return &set->customs[id - MAG_ANIM_COUNT];
    return NULL;
}
static int MagClipRows(const MagAnimSet* set, const MagAnimClip* clip) {
    if (clip->rows) return clip->rows;
    return set->directions == 1 ? 1 : set->directions == 8 ? 8 : 4;
}
// Cizilen yonun satiri: tek satirli klipte hep ilk satir; 4 satirli klip 8 yonlu sayfada caprazda yanin satiri.
static int MagClipRow(const MagAnimSet* set, const MagAnimClip* clip, int view) {
    int rows = MagClipRows(set, clip);
    if (rows == 1) return clip->row;
    if (rows == 4 && view >= 4) view = view == 4 || view == 6 ? 1 : 2;
    return clip->row + view % rows;
}
static f32 MagClipFrameTime(const MagAnimClip* clip, int frame) {
    return clip->ms[frame] ? clip->ms[frame] / 1000.0f : 1.0f / (f32)clip->fps;
}
static f32 MagClipLength(const MagAnimClip* clip) {
    if (!clip->timed) return (f32)clip->count / (f32)clip->fps;
    f32 total = 0;
    for (int f = 0; f < clip->count; ++f) total += MagClipFrameTime(clip, f);
    return total;
}
static int MagClipFrameAt(const MagAnimClip* clip, f32 time) {
    if (!clip->timed) {
        int frame = (int)(time * clip->fps);
        return frame < clip->count ? frame : clip->count - 1;
    }
    for (int f = 0; f < clip->count; ++f) {
        f32 d = MagClipFrameTime(clip, f);
        if (time < d) return f;
        time -= d;
    }
    return clip->count - 1;
}
static const MagAnimPoint* MagAnimPointAt(const MagAnimSet* set, int kind, int clip, int direction, int frame) {
    // Ozel klip ya da capraz: once kendi noktasi (o kare, yoksa ilk kare); caprazda yoksa ayni klibin yan yonu.
    for (int pass = 0; pass < 2 && set->xpoint_count && (clip >= MAG_ANIM_COUNT || direction >= 4); ++pass) {
        int want = pass == 0 ? direction : direction >= 4 && direction < 8 ? (direction == 4 || direction == 6 ? 1 : 2) : -1;
        if (want < 0) break;
        static MagAnimPoint found;
        int first = -1;
        for (int i = 0; i < set->xpoint_count; ++i) {
            if (set->xpoints[i].kind != kind || set->xpoints[i].clip != clip || set->xpoints[i].direction != want) continue;
            if (set->xpoints[i].frame == frame) {
                found = (MagAnimPoint){true, set->xpoints[i].x, set->xpoints[i].y};
                return &found;
            }
            if (set->xpoints[i].frame == 0) first = i;
        }
        if (first >= 0) {
            found = (MagAnimPoint){true, set->xpoints[first].x, set->xpoints[first].y};
            return &found;
        }
        if (clip < MAG_ANIM_COUNT) break; // durumun capraz noktasi yok: asagida yanin noktasi (dizi)
    }
    if (clip >= MAG_ANIM_COUNT) clip = MAG_ANIM_IDLE; // ozel klip (27.8a): kendi noktasi yoksa bekleme klibinin noktalari
    if (direction >= 4 && direction < 8) direction = direction == 4 || direction == 6 ? 1 : 2; // capraz (27.8b): yanin noktalari
    if (kind < 0 || kind >= MAG_POINT_COUNT || clip < 0 || clip >= MAG_ANIM_COUNT || direction < 0 || direction > 3 ||
        frame < 0 || frame >= 64)
        return NULL;
    const MagAnimPoint* p = &set->points[kind][clip][direction][frame];
    if (!p->defined) p = &set->points[kind][clip][direction][0];
    return p->defined ? p : NULL;
}
const char* MagAnimationError(void) {
    return mag_anim_error;
}
const char* MagAnimationWarning(void) {
    return mag_anim_warning;
}
static bool MagAnimFail(int line, const char* reason) {
    sprintf_s(mag_anim_error, sizeof(mag_anim_error), "ANIMAG line %d: %.145s", line, reason);
    return false;
}
static bool MagAnimNumber(const char* word, int maximum, int* out) {
    char* end = NULL;
    errno = 0;
    long n = strtol(word, &end, 10);
    if (errno || end == word || *end || n < 0 || n > maximum) return false;
    *out = (int)n;
    return true;
}
// Isaretli sayi (efekt kaymasi).
static bool MagAnimSigned(const char* word, int limit, int* out) {
    char* end = NULL;
    errno = 0;
    long n = strtol(word, &end, 10);
    if (errno || end == word || *end || n < -limit || n > limit) return false;
    *out = (int)n;
    return true;
}
// ad=deger alanlari (dovus kayitlari): bilinmeyen ad ya da aralik disi deger hata.
static bool MagAnimKeys(char** words, int from, int count, const char* const* names, const int* maxima, int n, int* values) {
    for (int i = from; i < count; ++i) {
        char* eq = strchr(words[i], '=');
        if (!eq) return false;
        *eq = 0;
        int k = 0;
        for (; k < n; ++k)
            if (!strcmp(words[i], names[k])) break;
        if (k == n || !MagAnimNumber(eq + 1, maxima[k], &values[k])) return false;
    }
    return true;
}
// 'cue' ve 'hit' ortak anahtarlari.
static bool MagAnimCueWords(char** words, int from, int count, MagAnimCue* c) {
    for (int k = from; k < count; ++k) {
        if (!strcmp(words[k], "turn")) {
            c->turn = true;
            continue;
        }
        if (k + 1 >= count) return false;
        const char *key = words[k], *value = words[++k];
        char* into = !strcmp(key, "sound") ? c->sound : !strcmp(key, "effect") ? c->effect : NULL;
        if (into) {
            if (value[0] != '@' || strlen(value) >= sizeof(c->sound) || into[0]) return false;
            strcpy_s(into, sizeof(c->sound), value);
        } else if (from == 3 && !strcmp(key, "at")) {
            c->at = !strcmp(value, "center") ? MAG_CUE_CENTER : !strcmp(value, "hand") ? MAG_CUE_HAND : MAG_CUE_FEET;
            if (c->at == MAG_CUE_FEET && strcmp(value, "feet")) return false;
        } else
            return false;
    }
    return c->sound[0] || c->effect[0];
}
static bool MagParseAnim(char* text, MagAnimSet* set, char* image) {
    bool header = false, sheet = false;
    int line = 0;
    memset(set, 0, sizeof(*set));
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* context = NULL;
        char* words[20];
        int count = 0;
        for (char* word = strtok_s(row, " \t\r", &context); word; word = strtok_s(NULL, " \t\r", &context)) {
            if (count == 20) return MagAnimFail(line, "too many fields");
            words[count++] = word;
        }
        if (!count) continue;
        if (!header) {
            if (count != 2 || strcmp(words[0], "MAG_ANIM") || strcmp(words[1], "1"))
                return MagAnimFail(line, "expected MAG_ANIM 1");
            header = true;
            continue;
        }
        if (!strcmp(words[0], "sheet")) {
            if (sheet || count != 4 || strlen(words[1]) >= 256 || !MagAnimNumber(words[2], 2048, &set->width) || !set->width ||
                !MagAnimNumber(words[3], 2048, &set->height) || !set->height)
                return MagAnimFail(line, "invalid sheet");
            strcpy_s(image, 256, words[1]);
            sheet = true;
        } else if (!strcmp(words[0], "clip")) {
            if (!sheet || (count != 7 && count != 8))
                return MagAnimFail(line, "clip needs state row column count fps loop/once [rows=1|4|8]");
            int state = 0;
            for (; state < MAG_ANIM_COUNT; ++state)
                if (!strcmp(words[1], mag_anim_names[state])) break;
            MagAnimClip* clip = NULL;
            if (state < MAG_ANIM_COUNT) {
                if (set->clips[state].defined) return MagAnimFail(line, "duplicate state");
                clip = &set->clips[state];
            } else { // 27.8a: adli ozel klip
                if (strlen(words[1]) >= 24 || set->custom_count == MAG_ANIM_CUSTOM)
                    return MagAnimFail(line, "custom clip name (23) or count (48)");
                for (int k = 0; k < set->custom_count; ++k)
                    if (!strcmp(set->custom_names[k], words[1])) return MagAnimFail(line, "duplicate clip");
                strcpy_s(set->custom_names[set->custom_count], 24, words[1]);
                clip = &set->customs[set->custom_count++];
            }
            if (!MagAnimNumber(words[2], 2047, &clip->row) || !MagAnimNumber(words[3], 2047, &clip->column) ||
                !MagAnimNumber(words[4], 64, &clip->count) || !clip->count || !MagAnimNumber(words[5], 60, &clip->fps) ||
                !clip->fps || (strcmp(words[6], "loop") && strcmp(words[6], "once")))
                return MagAnimFail(line, "invalid clip values");
            clip->defined = true;
            clip->loop = !strcmp(words[6], "loop");
            if (count == 8) {
                if (strcmp(words[7], "rows=1") && strcmp(words[7], "rows=4") && strcmp(words[7], "rows=8"))
                    return MagAnimFail(line, "clip rows=1|4|8");
                clip->rows = words[7][5] - '0';
            }
        } else if (!strcmp(words[0], "directions")) { // 25.5g: tek yonlu sayfa ya da iskelet (yukari/asagi son yana bakar)
            if (count != 2 || (strcmp(words[1], "1") && strcmp(words[1], "4") && strcmp(words[1], "8")))
                return MagAnimFail(line, "directions 1|4|8");
            set->directions = words[1][0] - '0';
        } else if (!strcmp(words[0], "scale")) {
            if (count != 2 || set->scale || !MagAnimNumber(words[1], 800, &set->scale) || set->scale < 25)
                return MagAnimFail(line, "scale 25..800 (percent)");
        } else if (!strcmp(words[0], "native")) {
            if (count != 1 || set->native) return MagAnimFail(line, "native (once, no value)");
            set->native = true;
        } else if (!strcmp(words[0], "combo")) {
            static const char* const names[] = {"angle", "reach", "damage", "hit",      "active",    "window", "down",
                                                "left",  "right", "up",     "downleft", "downright", "upleft", "upright"};
            static const int maxima[] = {360, 4096, 1000, 63, 64, 10000, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};
            static const int defaults[] = {60, 112, 100, 0, 2, 600};
            if (count < 2 || set->combo_count == MAG_COMBO_MAX)
                return MagAnimFail(
                    line, "combo <clip> [auto] angle= reach= damage= hit= active= window= [direction=reach ...] (max 8)");
            MagAnimCombo* c = &set->combo[set->combo_count];
            c->clip = MagAnimClipByName(set, words[1]);
            int v[14];
            for (int i = 0; i < 14; ++i) v[i] = -1;
            c->fit = count > 2 && !strcmp(words[2], "auto");
            bool read = c->clip >= 0 && MagAnimKeys(words, c->fit ? 3 : 2, count, names, maxima, 14, v);
            c->given = (v[1] >= 0 ? MAG_COMBO_REACH : 0) | (v[3] >= 0 ? MAG_COMBO_HIT : 0) | (v[4] >= 0 ? MAG_COMBO_ACTIVE : 0);
            for (int i = 0; i < 6; ++i)
                if (v[i] < 0) v[i] = defaults[i];
            for (int i = 0; i < 8; ++i) c->dir_reach[i] = v[6 + i] > 0 ? v[6 + i] : 0;
            if (!read || !v[0] || !v[1] || !v[4])
                return MagAnimFail(line, "combo needs a defined clip and angle reach damage hit active window values");
            for (int i = 0; i < set->combo_count; ++i)
                if (set->combo[i].clip == c->clip) return MagAnimFail(line, "duplicate combo clip");
            c->angle = v[0], c->reach = v[1], c->damage = v[2], c->hit = v[3], c->active = v[4], c->window = v[5];
            ++set->combo_count;
        } else if (!strcmp(words[0], "dash")) {
            static const char* const dash_names[] = {"distance", "time", "guard", "cooldown"};
            static const int dash_max[] = {2048, 2000, 5000, 60000};
            int v[4] = {160, 180, 220, 400}, clip = count >= 2 && !strcmp(words[1], "none") ? -1 : -2;
            if (count >= 2 && clip == -2) clip = MagAnimClipByName(set, words[1]);
            if (count < 2 || clip < -1 || set->dash.defined || !MagAnimKeys(words, 2, count, dash_names, dash_max, 4, v) || !v[1])
                return MagAnimFail(line, "dash <clip|none> distance= time= guard= cooldown= (once)");
            set->dash = (MagAnimDash){true, clip, v[0], v[1], v[2], v[3]};
        } else if (!strcmp(words[0], "fx_sheet")) {
            if (count != 2 || set->fx_sheet[0] || strlen(words[1]) >= 256) return MagAnimFail(line, "fx_sheet <image> (once)");
            strcpy_s(set->fx_sheet, sizeof(set->fx_sheet), words[1]);
        } else if (!strcmp(words[0], "fx")) {
            int direction = 0, frame = 0, v[4] = {0}, ox = 0, oy = 0;
            if ((count != 10 && count != 11) || set->fx_count == MAG_ANIM_FX)
                return MagAnimFail(line, "fx <clip> <direction> <frame> sx sy w h ox oy [behind] (max 2048)");
            int clip = MagAnimClipByName(set, words[1]);
            for (; direction < 8; ++direction)
                if (!strcmp(words[2], mag_direction8_names[direction])) break;
            bool ok = clip >= 0 && direction < 8 && MagAnimNumber(words[3], 63, &frame) && MagAnimSigned(words[8], 4096, &ox) &&
                      MagAnimSigned(words[9], 4096, &oy) && (count == 10 || !strcmp(words[10], "behind"));
            for (int k = 0; k < 4 && ok; ++k) ok = MagAnimNumber(words[4 + k], 8192, &v[k]) && (k < 2 || v[k] > 0);
            if (!ok) return MagAnimFail(line, "invalid fx");
            MagAnimFx* f = &set->fx[set->fx_count++];
            *f = (MagAnimFx){(short)clip,
                             (short)v[0],
                             (short)v[1],
                             (short)v[2],
                             (short)v[3],
                             (short)ox,
                             (short)oy,
                             (unsigned char)direction,
                             (unsigned char)frame,
                             (unsigned char)(count == 11)};
        } else if (!strcmp(words[0], "cue")) {
            MagAnimCue* c = &set->cues[set->cue_count];
            if (count < 5 || set->cue_count == MAG_CUE_MAX || (c->clip = MagAnimClipByName(set, words[1])) < 0 ||
                !MagAnimNumber(words[2], 63, &c->frame) || !MagAnimCueWords(words, 3, count, c))
                return MagAnimFail(line,
                                   "cue <clip> <frame> [sound @sound.x] [effect @anim.x] [at feet|center|hand] [turn] (max 64)");
            ++set->cue_count;
        } else if (!strcmp(words[0], "hit")) {
            if (count < 3 || set->hit.sound[0] || set->hit.effect[0] || !MagAnimCueWords(words, 1, count, &set->hit))
                return MagAnimFail(line, "hit [sound @sound.x] [effect @anim.x] [turn] (once)");
        } else if (!strcmp(words[0], "stretch")) {
            MagAnimStretch* s = &set->stretch[set->stretch_count];
            *s = (MagAnimStretch){.to = -1, .out = 120, .back = 120, .image = -1, .tip_image = -1};
            bool ok = count >= 3 && count % 2 == 1 && set->stretch_count < MAG_STRETCH_MAX &&
                      (s->clip = MagAnimClipByName(set, words[1])) >= 0 && words[2][0] == '@' &&
                      strlen(words[2]) < sizeof(s->part);
            if (ok) strcpy_s(s->part, sizeof(s->part), words[2]);
            for (int k = 3; ok && k + 1 < count; k += 2)
                if (!strcmp(words[k], "tip")) {
                    ok = words[k + 1][0] == '@' && strlen(words[k + 1]) < sizeof(s->tip);
                    if (ok) strcpy_s(s->tip, sizeof(s->tip), words[k + 1]);
                } else {
                    static const char* const keys[] = {"reach", "from", "to", "out", "back"};
                    static const int most[] = {4096, 63, 63, 10000, 10000};
                    int* const at[] = {&s->reach, &s->from, &s->to, &s->out, &s->back};
                    int key = 0;
                    while (key < 5 && strcmp(words[k], keys[key])) ++key;
                    ok = key < 5 && MagAnimNumber(words[k + 1], most[key], at[key]);
                }
            for (int i = 0; ok && i < set->stretch_count; ++i) ok = set->stretch[i].clip != s->clip;
            if (!ok)
                return MagAnimFail(
                    line,
                    "stretch <clip> @image.part [tip @image.x] [reach N] [from F] [to F] [out MS] [back MS] (once per clip, max 8)");
            ++set->stretch_count;
        } else if (!strcmp(words[0], "wear")) {
            static const char* const places[] = {"pivot", "hand", "foot", "center"}; // MAG_POINT_* sirasi, sonra hucrenin ortasi
            if (set->wear_count == MAG_WEAR_MAX) return MagAnimFail(line, "at most 16 wear rows");
            MagAnimWear* k = &set->wear[set->wear_count];
            *k = (MagAnimWear){.image = -1, .at = MAG_WEAR_CENTER, .dir = -1};
            bool ok = count >= 2 && words[1][0] == '@' && strlen(words[1]) < sizeof(k->picture);
            if (ok) strcpy_s(k->picture, sizeof(k->picture), words[1]);
            for (int i = 2; ok && i < count; ++i) {
                const char* v = i + 1 < count ? words[i + 1] : "";
                if (!strcmp(words[i], "behind")) {
                    k->behind = true;
                    continue;
                }
                if (!strcmp(words[i], "sheet")) {
                    k->sheet = true;
                    continue;
                }
                ++i;
                if (!strcmp(words[i - 1], "at")) {
                    int at = 0;
                    while (at < 4 && strcmp(v, places[at])) ++at;
                    ok = at < 4, k->at = at;
                } else if (!strcmp(words[i - 1], "dir")) {
                    int d = 0;
                    while (d < 8 && strcmp(v, mag_direction8_names[d])) ++d;
                    ok = d < 8, k->dir = d;
                } else if (!strcmp(words[i - 1], "x") || !strcmp(words[i - 1], "y")) {
                    int n = 0;
                    ok = MagAnimNumber(v + (v[0] == '-'), 4096, &n);
                    *(words[i - 1][0] == 'x' ? &k->x : &k->y) = v[0] == '-' ? -n : n;
                } else if (!strcmp(words[i - 1], "when")) {
                    ok = v[0] && strlen(v) < sizeof(k->when) && MagScreenCond(v, NULL);
                    if (ok) strcpy_s(k->when, sizeof(k->when), v);
                } else
                    ok = false;
            }
            if (!ok)
                return MagAnimFail(
                    line, "wear @image.x [at hand|foot|pivot|center] [x N] [y N] [dir D] [behind] [sheet] [when COND] (max 16)");
            ++set->wear_count;
        } else if (!strcmp(words[0], "facing")) {
            if (count != 2 || (strcmp(words[1], "left") && strcmp(words[1], "right")))
                return MagAnimFail(line, "facing left|right");
            set->facing = words[1][0] == 'l' ? 1 : 2;
        } else if (!strcmp(words[0], "rig") || !strcmp(words[0], "motion") || !strcmp(words[0], "tune")) {
            return MagAnimFail(line, "skeleton removed (27.5e): use a frame animation (sheet) - bake old rigs before updating");
        } else if (!strcmp(words[0], "event")) {
            int state, frame, id;
            if (count != 4 || set->event_count == 32) return MagAnimFail(line, "event needs clip frame id; max 32 events");
            state = MagAnimClipByName(set, words[1]); // durum ya da (once tanimli) ozel klip
            if (state < 0 || !MagAnimNumber(words[2], 63, &frame) || !MagAnimNumber(words[3], 63, &id))
                return MagAnimFail(line, "invalid animation event");
            for (int i = 0; i < set->event_count; ++i)
                if (set->events[i].clip == state && set->events[i].frame == frame && set->events[i].id == id)
                    return MagAnimFail(line, "duplicate animation event");
            int i = set->event_count++;
            set->events[i].clip = state;
            set->events[i].frame = frame;
            set->events[i].id = id;
        } else if (!strcmp(words[0], "time")) {
            // time <klip> <kare> <ms>: o karenin suresi (degisken kare suresi).
            int frame, ms;
            if (count != 4) return MagAnimFail(line, "time needs clip frame milliseconds");
            MagAnimClip* timed = MagAnimClipAt(set, MagAnimClipByName(set, words[1])); // ozel klip once tanimlanmali
            if (!timed || !MagAnimNumber(words[2], 63, &frame) || !MagAnimNumber(words[3], 10000, &ms) || !ms || timed->ms[frame])
                return MagAnimFail(line, "invalid or duplicate frame time (1..10000 ms)");
            timed->ms[frame] = (unsigned short)ms;
            timed->timed = true;
        } else if (!strcmp(words[0], "point")) {
            // point <pivot|hand|foot> <klip> <yon> <kare> <x> <y>: kare icindeki piksel.
            int kind = 0, state, direction = 0, frame, x, y;
            if (count != 7) return MagAnimFail(line, "point needs pivot/hand/foot clip direction frame x y");
            for (; kind < MAG_POINT_COUNT; ++kind)
                if (!strcmp(words[1], mag_point_names[kind])) break;
            state = MagAnimClipByName(set, words[2]); // durum ya da ozel klip
            for (; direction < 8; ++direction)
                if (!strcmp(words[3], mag_direction8_names[direction])) break;
            if (kind == MAG_POINT_COUNT || state < 0 || direction == 8 || !MagAnimNumber(words[4], 63, &frame) ||
                !MagAnimNumber(words[5], 2048, &x) || !MagAnimNumber(words[6], 2048, &y))
                return MagAnimFail(line, "invalid point");
            if (state < MAG_ANIM_COUNT && direction < 4) {
                if (set->points[kind][state][direction][frame].defined) return MagAnimFail(line, "duplicate point");
                set->points[kind][state][direction][frame] = (MagAnimPoint){true, (short)x, (short)y};
            } else {
                for (int i = 0; i < set->xpoint_count; ++i)
                    if (set->xpoints[i].kind == kind && set->xpoints[i].clip == state && set->xpoints[i].direction == direction &&
                        set->xpoints[i].frame == frame)
                        return MagAnimFail(line, "duplicate point");
                if (set->xpoint_count == MAG_ANIM_XPOINTS) return MagAnimFail(line, "too many custom/diagonal points (4096)");
                int i = set->xpoint_count++;
                set->xpoints[i].kind = (unsigned char)kind, set->xpoints[i].direction = (unsigned char)direction;
                set->xpoints[i].frame = (unsigned char)frame, set->xpoints[i].clip = (short)state;
                set->xpoints[i].x = (short)x, set->xpoints[i].y = (short)y;
            }
        } else if (!strcmp(words[0], "attack_frames")) {
            if (count != 3 || set->attack_phases || !MagAnimNumber(words[1], 2048, &set->prepare_frames) ||
                !set->prepare_frames || !MagAnimNumber(words[2], 2048, &set->active_frames) || !set->active_frames)
                return MagAnimFail(line, "attack_frames needs positive prepare and active frame counts");
            set->attack_phases = true;
        } else if (!strcmp(words[0], "grip")) {
            int direction = 0, frame, x, y;
            if (count != 5) return MagAnimFail(line, "grip needs direction frame x y");
            for (; direction < 4; ++direction)
                if (!strcmp(words[1], mag_direction_names[direction])) break;
            if (direction == 4 || !MagAnimNumber(words[2], 63, &frame) || !MagAnimNumber(words[3], 2048, &x) ||
                !MagAnimNumber(words[4], 2048, &y) || set->grips[direction][frame].defined)
                return MagAnimFail(line, "invalid or duplicate grip");
            set->grips[direction][frame] = (MagAnimGrip){true, x, y};
        } else if (!strcmp(words[0], "blend") || !strcmp(words[0], "ik")) {
            return MagAnimFail(line, "skeleton removed (27.5e): use a frame animation (sheet) - bake old rigs before updating");
        } else if (!strcmp(words[0], "variant")) {
            int state = 0;
            if (count < 4 || set->variant_count == 16) return MagAnimFail(line, "variant state name ... (max 16)");
            for (; state < MAG_ANIM_COUNT; ++state)
                if (!strcmp(words[1], mag_anim_names[state])) break;
            if (state == MAG_ANIM_COUNT || strlen(words[2]) >= 16)
                return MagAnimFail(line, "variant needs a state and a name (max 15)");
            for (int i = 0; i < set->variant_count; ++i)
                if (set->variants[i].state == state && !strcmp(set->variants[i].name, words[2]))
                    return MagAnimFail(line, "duplicate variant");
            MagAnimVariant* v = &set->variants[set->variant_count];
            memset(v, 0, sizeof(*v));
            v->state = state;
            strcpy_s(v->name, sizeof(v->name), words[2]);
            MagAnimClip* clip = &v->clip;
            if (words[3][0] == '@') {
                return MagAnimFail(line,
                                   "skeleton removed (27.5e): use a frame animation (sheet) - bake old rigs before updating");
            } else {
                if (count != 8 || !MagAnimNumber(words[3], 2047, &clip->row) || !MagAnimNumber(words[4], 2047, &clip->column) ||
                    !MagAnimNumber(words[5], 64, &clip->count) || !clip->count || !MagAnimNumber(words[6], 60, &clip->fps) ||
                    !clip->fps || (strcmp(words[7], "loop") && strcmp(words[7], "once")))
                    return MagAnimFail(line, "variant state name row column count fps loop/once");
                clip->defined = true;
                clip->loop = !strcmp(words[7], "loop");
            }
            ++set->variant_count;
        } else
            return MagAnimFail(line, "unknown record");
    }
    for (int i = 0; i < set->variant_count; ++i)
        if (!set->clips[set->variants[i].state].defined) return MagAnimFail(0, "variant of a state without its own clip");
    if (!header || !sheet || !set->clips[MAG_ANIM_IDLE].defined) return MagAnimFail(line, "sheet and idle clip required");
    if (set->attack_phases &&
        (!set->clips[MAG_ANIM_ATTACK].defined || set->prepare_frames + set->active_frames >= set->clips[MAG_ANIM_ATTACK].count))
        return MagAnimFail(line, "attack needs prepare active and recovery frames");
    for (int e = 0; e < set->event_count; ++e) {
        const MagAnimClip* c = MagAnimClipAt(set, set->events[e].clip);
        if (!c || !c->defined || set->events[e].frame >= c->count) return MagAnimFail(0, "event outside clip");
    }
    for (int k = 0; k < set->custom_count; ++k)
        for (int f = set->customs[k].count; f < 64; ++f)
            if (set->customs[k].ms[f]) return MagAnimFail(0, "frame time outside clip");
    for (int i = 0; i < set->combo_count; ++i) {
        const MagAnimClip* c = MagAnimClipAt(set, set->combo[i].clip);
        if (!c || set->combo[i].hit >= c->count) return MagAnimFail(0, "combo hit frame outside clip");
    }
    if (set->fx_count && !set->fx_sheet[0]) return MagAnimFail(0, "fx needs fx_sheet");
    for (int i = 0; i < set->cue_count; ++i) {
        const MagAnimClip* c = MagAnimClipAt(set, set->cues[i].clip);
        if (!c || !c->defined || set->cues[i].frame >= c->count) return MagAnimFail(0, "cue frame outside clip");
    }
    for (int i = 0; i < set->stretch_count; ++i) {
        MagAnimStretch* s = &set->stretch[i];
        const MagAnimClip* c = MagAnimClipAt(set, s->clip);
        if (!c || !c->defined || s->from >= c->count || s->to >= c->count || (s->to >= 0 && s->to < s->from))
            return MagAnimFail(0, "stretch frames outside clip");
    }
    for (int i = 0; i < set->fx_count; ++i) {
        const MagAnimClip* c = MagAnimClipAt(set, set->fx[i].clip);
        if (!c || set->fx[i].frame >= c->count) return MagAnimFail(0, "fx frame outside clip");
    }
    for (int i = 0; i < set->xpoint_count; ++i) {
        const MagAnimClip* c = MagAnimClipAt(set, set->xpoints[i].clip);
        if (!c || !c->defined || set->xpoints[i].frame >= c->count || set->xpoints[i].x > set->width ||
            set->xpoints[i].y > set->height)
            return MagAnimFail(0, "point outside clip or frame");
    }
    for (int d = 0; d < 4; ++d)
        for (int f = 0; f < 64; ++f)
            if (set->grips[d][f].defined &&
                (f >= set->clips[MAG_ANIM_ATTACK].count || set->grips[d][f].x >= set->width || set->grips[d][f].y >= set->height))
                return MagAnimFail(line, "grip outside attack frames");
    for (int c = 0; c < MAG_ANIM_COUNT; ++c)
        for (int f = 0; f < 64; ++f)
            if (set->clips[c].ms[f] && (!set->clips[c].defined || f >= set->clips[c].count))
                return MagAnimFail(0, "frame time outside clip");
    for (int k = 0; k < MAG_POINT_COUNT; ++k)
        for (int c = 0; c < MAG_ANIM_COUNT; ++c)
            for (int d = 0; d < 4; ++d)
                for (int f = 0; f < 64; ++f) {
                    const MagAnimPoint* p = &set->points[k][c][d][f];
                    if (p->defined &&
                        (!set->clips[c].defined || f >= set->clips[c].count || p->x > set->width || p->y > set->height))
                        return MagAnimFail(0, "point outside clip or frame");
                }
    return true;
}
// Yuruyen karakterin animasyonu mu: bekleme disinda bir durum klibi var (yoksa nesne ya da efekt; eksik klip uyarilmaz).
static bool MagAnimMoves(const MagAnimSet* set) {
    for (int i = 0; i < MAG_ANIM_CORE; ++i)
        if (i != MAG_ANIM_IDLE && set->clips[i].defined) return true;
    return false;
}
static bool MagCheckAnimImage(MagAnimSet* candidate, const MagImage* picture) {
    if (picture->width % candidate->width || picture->height % candidate->height)
        return MagAnimFail(0, "sheet dimensions not divisible by frame size");
    for (int i = 0; i < MAG_ANIM_COUNT; ++i) {
        MagAnimClip* clip = &candidate->clips[i];
        int rows = MagClipRows(candidate, clip); // tek yonlu sayfada ya da rows=1 klipte bir satir
        if (clip->defined && (clip->row + rows > picture->height / candidate->height ||
                              clip->column + clip->count > picture->width / candidate->width))
            return MagAnimFail(0, "clip outside the sheet (four rows per clip unless 'directions 1')");
    }
    for (int i = 0; i < candidate->custom_count; ++i) {
        const MagAnimClip* clip = &candidate->customs[i];
        int rows = MagClipRows(candidate, clip);
        if (clip->row + rows > picture->height / candidate->height ||
            clip->column + clip->count > picture->width / candidate->width)
            return MagAnimFail(0, "custom clip outside the sheet");
    }
    for (int i = 0; i < candidate->variant_count; ++i) {
        const MagAnimClip* clip = &candidate->variants[i].clip;
        int rows = candidate->directions == 1 ? 1 : candidate->directions == 8 ? 8 : 4;
        if (clip->row + rows > picture->height / candidate->height ||
            clip->column + clip->count > picture->width / candidate->width)
            return MagAnimFail(0, "variant outside the sheet");
    }
    for (int i = 0; i < MAG_ANIM_CORE; ++i)
        if (!candidate->clips[i].defined) {
            if (!candidate->warning[0]) strcpy_s(candidate->warning, sizeof(candidate->warning), "ANIMAG missing:");
            strcat_s(candidate->warning, sizeof(candidate->warning), " ");
            strcat_s(candidate->warning, sizeof(candidate->warning), mag_anim_names[i]);
        }
    return true;
}
// Efekt dikdortgenleri efekt sayfasinin icinde mi (sayfa sonradan kucultulmus ya da kirpilmis olabilir).
static bool MagCheckAnimFx(const MagAnimSet* set, const MagImage* fx) {
    for (int i = 0; i < set->fx_count; ++i) {
        const MagAnimFx* f = &set->fx[i];
        if (f->sx + f->w > fx->width || f->sy + f->h > fx->height)
            return MagAnimFail(0, "fx rectangle outside fx_sheet (the effect image was resized or replaced)");
    }
    return true;
}
// 'auto' vurus: menzil, vurus karesi ve etkin kareler vurus efektinin (kamcinin) ciziminden olculur; cizim degisince olcu
// de degisir. Menzil yone gore: efekt el yuksekligindedir, bu yuzden uc noktasi zemine indirilir (uc - (ayak x, el y)); yayin icindeki en
// uzak piksel sayilir (yana savrulan vurus);
// asagi/yukari vurusta perspektifle kisalan kamci orada kisa vurur. Kareler butun yonlerde ortak: kamcinin kendi en uzak
// halinin %65'ini gectigi kareler. Olculemeyen (efektsiz) klipte yazilan ya da varsayilan degerler kalir.
static f32 MagComboHandY(const MagAnimSet* set, int clip, int direction, int frame) {
    int sum = 0, n = 0;
    for (int pass = 0; pass < 3 && !n; ++pass) // kare, klip, dizinin diger klipleri (el noktasi olmayan klip)
        for (int i = 0; i < set->xpoint_count; ++i) {
            if (set->xpoints[i].kind != MAG_POINT_HAND || set->xpoints[i].direction != direction) continue;
            bool own = set->xpoints[i].clip == clip, chain = false;
            for (int k = 0; k < set->combo_count; ++k) chain = chain || set->combo[k].clip == set->xpoints[i].clip;
            if (pass == 0 ? own && set->xpoints[i].frame == frame : pass == 1 ? own : chain) sum += set->xpoints[i].y, ++n;
        }
    return n ? (f32)sum / (f32)n : (f32)set->height * 0.45f;
}
// Vurus ani (yon basina): efekt yayin bir ucundan otekine savrulur; dusmana, cizim bakilan yonun ustundeyken vurulmali (eskiden
// butun yonlerde ayni kareydi: kamci yukaridayken onundeki dusman vuruluyordu). O yonun en uzun halinin yarisindan uzaktaki
// piksellerin ortalama yonu bakilan yone en yakin kare; 6 dereceden az farkta erken olan (vurus gecikmesin).
// rays[yon][kare][uzunluk/16]: birim yonlerin toplami.
static int MagComboStrikeAt(const f32 rays[64][64][2], const f32* longest, f32 peak, const f32* dir, int count) {
    f32 off[64], best = 1e9f;
    for (int f = 0; f < 64; ++f) {
        off[f] = 1e9f;
        if (f >= count || longest[f] < 0.6f * peak) continue;
        f32 x = 0, y = 0;
        for (int b = (int)(peak * 0.5f / 16); b < 64; ++b) x += rays[f][b][0], y += rays[f][b][1];
        f32 length = sqrtf(x * x + y * y);
        if (length < 0.001f) continue;
        off[f] = acosf(Clamp((x * dir[0] + y * dir[1]) / length, -1, 1)) * 57.29578f;
        best = fminf(best, off[f]);
    }
    for (int f = 0; f < 64; ++f)
        if (off[f] <= best + 6) return f;
    return 0;
}
static void MagComboMeasure(MagAnimSet* set, const MagImage* fx) {
    static f32 rays[8][64][64][2]; // 256 KB: yiginda degil
    static const f32 dirs[8][2] = {
        {0, 1}, {-1, 0}, {1, 0}, {0, -1}, {-0.7071f, 0.7071f}, {0.7071f, 0.7071f}, {-0.7071f, -0.7071f}, {0.7071f, -0.7071f}};
    for (int k = 0; k < set->combo_count; ++k) {
        MagAnimCombo* c = &set->combo[k];
        memset(c->measured, 0, sizeof(c->measured));
        const MagAnimClip* clip = MagAnimClipAt(set, c->clip);
        if (!c->fit || !fx || !clip) continue;
        f32 inside = cosf(fminf((f32)c->angle, 160) * 0.5f * 0.0174532925f); // yalniz yayin icindeki pikseller
        f32 extent[8][64] = {0}, longest[8][64] = {0}, peak[8] = {0}, open[64] = {0};
        memset(rays, 0, sizeof(rays));
        for (int i = 0; i < set->fx_count; ++i) {
            const MagAnimFx* f = &set->fx[i];
            if (f->clip != c->clip || f->sx + f->w > fx->width || f->sy + f->h > fx->height) continue;
            int d = f->direction;
            const MagAnimPoint* pivot = MagAnimPointAt(set, MAG_POINT_PIVOT, c->clip, d, f->frame);
            f32 x0 = pivot ? (f32)pivot->x : (f32)set->width * 0.5f, y0 = MagComboHandY(set, c->clip, d, f->frame), best = 0;
            for (int y = 0; y < f->h; ++y)
                for (int x = 0; x < f->w; ++x)
                    if (fx->pixels[(size_t)(f->sy + y) * (size_t)fx->width + (size_t)(f->sx + x)] >> 25) {
                        f32 gx = (f32)(f->ox + x) + 0.5f - x0, gy = (f32)(f->oy + y) + 0.5f - y0,
                            length = sqrtf(gx * gx + gy * gy);
                        if (length < 1) continue;
                        f32* ray = rays[d][f->frame][length >= 1023 ? 63 : (int)(length / 16)];
                        ray[0] += gx / length, ray[1] += gy / length;
                        longest[d][f->frame] = fmaxf(longest[d][f->frame], length);
                        if (length <= best) continue;
                        if (gx * dirs[d][0] + gy * dirs[d][1] >= inside * length) best = length;
                    }
            extent[d][f->frame] = fmaxf(extent[d][f->frame], best);
            peak[d] = fmaxf(peak[d], best);
        }
        int counted = 0;
        for (int d = 0; d < 8; ++d) {
            if (peak[d] < 8) continue;
            c->measured[d] = (int)(peak[d] * 0.95f + 0.5f); // ucun hemen ici: dusmanin yari eni zaten eklenir
            c->strike[d] = MagComboStrikeAt(rays[d], longest[d], peak[d], dirs[d], clip->count);
            for (int f = 0; f < 64; ++f) open[f] += extent[d][f] / peak[d];
            ++counted;
        }
        if (!counted) continue;
        int first = 0;
        while (first < clip->count - 1 && open[first] < 0.65f * (f32)counted) ++first;
        if (!(c->given & MAG_COMBO_HIT) && open[first] >= 0.65f * (f32)counted) c->hit = first;
        int last = c->hit;
        while (last + 1 < clip->count && open[last + 1] >= 0.65f * (f32)counted) ++last;
        if (!(c->given & MAG_COMBO_ACTIVE) && last > c->hit) c->active = last - c->hit + 1;
    }
}
// 'native' karakterin golgesi icin: bekleme karesinin (onden ve sagdan) en alttaki %6'lik seridinde dolu piksellerin eni.
static int MagAnimFoot(const MagAnimSet* set, const MagImage* picture) {
    const MagAnimClip* clip = &set->clips[MAG_ANIM_IDLE];
    if (!set->native || !clip->defined) return 0;
    int foot = 0;
    for (int look = 0; look <= (set->directions == 1 ? 0 : 2); look += 2) {
        const u32* px = picture->pixels + (size_t)(MagClipRow(set, clip, look) * set->height) * (size_t)picture->width +
                        clip->column * set->width;
        int bottom = -1, left = set->width, right = -1;
        for (int y = set->height - 1; y >= 0 && (bottom < 0 || y > bottom - 1 - set->height * 6 / 100); --y)
            for (int x = 0; x < set->width; ++x)
                if (px[(size_t)y * (size_t)picture->width + (size_t)x] >> 25) {
                    if (bottom < 0) bottom = y;
                    left = x < left ? x : left, right = x > right ? x : right;
                }
        if (right - left + 1 > foot) foot = right - left + 1;
    }
    return foot;
}
static int MagAnimTall(const MagAnimSet* set, const MagImage* picture) {
    const MagAnimClip* clip = &set->clips[MAG_ANIM_IDLE];
    if (!clip->defined) return 0;
    const u32* px =
        picture->pixels + (size_t)(MagClipRow(set, clip, 0) * set->height) * (size_t)picture->width + clip->column * set->width;
    int top = set->height, bottom = -1;
    for (int y = 0; y < set->height; ++y)
        for (int x = 0; x < set->width; ++x)
            if (px[(size_t)y * (size_t)picture->width + (size_t)x] >> 25) {
                if (y < top) top = y;
                bottom = y;
                break;
            }
    return bottom >= top ? bottom - top + 1 : 0;
}
// Uzayan silahin parcalari (Eksikler 5): gorselleri yukler (motor ve animator).
static bool MagAnimStretchImages(MagAnimSet* set) {
    for (int i = 0; i < set->stretch_count; ++i) {
        MagAnimStretch* s = &set->stretch[i];
        s->image = MagLoadImage(s->part);
        s->tip_image = s->tip[0] ? MagLoadImage(s->tip) : -1;
        if (!MagImageAt(s->image) || (s->tip[0] && !MagImageAt(s->tip_image))) return MagAnimFail(0, "stretch image not found");
    }
    return true;
}
// Takili parcalarin gorselleri. Kare sayfasi olan parcanin boyu ana sayfayla ayni olmali; degilse uyarilir ve cizilmez.
static bool MagAnimWearImages(MagAnimSet* set, const MagImage* sheet) {
    for (int i = 0; i < set->wear_count; ++i) {
        MagAnimWear* k = &set->wear[i];
        k->image = MagLoadImage(k->picture);
        const MagImage* im = MagImageAt(k->image);
        if (!im) return MagAnimFail(0, "wear image not found");
        if (k->sheet && (im->width != sheet->width || im->height != sheet->height) && !set->warning[0])
            snprintf(set->warning, sizeof(set->warning), "ANIMAG wear sheet %.60s is not the size of the sheet: not drawn",
                     k->picture);
    }
    return true;
}
static int MagLoadAnim(const char* file) {
    mag_anim_error[0] = mag_anim_warning[0] = 0;
    file = MagContentPath(file, MAG_CONTENT_ANIMATION);
    if (!file || !file[0] || strlen(file) >= 256) {
        MagAnimFail(0, "invalid file name");
        return -1;
    }
    for (int i = 0; i < mag_anim_set_count; ++i)
        if (!strcmp(file, mag_anim_sets[i].file)) {
            strcpy_s(mag_anim_warning, sizeof(mag_anim_warning), mag_anim_sets[i].warning);
            return i;
        }
    if (mag_anim_set_count == MAG_ANIM_SET_LIMIT) {
        MagAnimFail(0, "animation set capacity reached");
        return -1;
    }
    static char text[MAG_ANIM_TEXT_BYTES];
    char image[256];
    static MagAnimSet candidate; // buyuk (dovus efektleri): yiginda degil
    if (!MagReadDataText(file, text, sizeof(text))) {
        MagAnimFail(0, "cannot read animation file");
        return -1;
    }
    if (!MagParseAnim(text, &candidate, image)) return -1;
    candidate.image = MagLoadImage(image);
    const MagImage* picture = MagImageAt(candidate.image);
    if (!picture) {
        MagAnimFail(0, MagSpriteError());
        return -1;
    }
    if (!MagCheckAnimImage(&candidate, picture)) return -1;
    candidate.foot = MagAnimFoot(&candidate, picture);
    candidate.tall = MagAnimTall(&candidate, picture);
    candidate.fx_image = -1;
    if (candidate.fx_sheet[0]) { // vurus efektleri: dikdortgenler efekt sayfasinin icinde
        candidate.fx_image = MagLoadImage(candidate.fx_sheet);
        const MagImage* fx = MagImageAt(candidate.fx_image);
        if (!fx) {
            MagAnimFail(0, "fx_sheet image not found");
            return -1;
        }
        if (!MagCheckAnimFx(&candidate, fx)) return -1;
        MagComboMeasure(&candidate, fx);
    }
    if (!MagAnimStretchImages(&candidate) || !MagAnimWearImages(&candidate, picture)) return -1;
    strcpy_s(candidate.file, sizeof(candidate.file), file);
    strcpy_s(mag_anim_warning, sizeof(mag_anim_warning), candidate.warning);
    mag_anim_sets[mag_anim_set_count] = candidate;
    return mag_anim_set_count++;
}
static const MagAnimClip* MagSetClip(const MagAnimSet* set, int state, int variant);
// Gecis (eski iskelet) kaldirildi: durum degisimi aninda (27.5e).
static void MagBlendFrom(MagAnimPose* pose) {
    pose->blend = 0;
}
static void MagRestartPose(MagAnimPose* pose) {
    MagBlendFrom(pose);
    pose->state = -1;
    pose->frame = 0;
    pose->time = 0;
    pose->observed_state = -1;
    pose->observed_frame = -1;
    pose->cycles = pose->observed_cycle = 0;
    pose->variant = 0;
}
// Durumun klibi: secili cesit (variant+1) ya da taban.
static const MagAnimClip* MagSetClip(const MagAnimSet* set, int state, int variant) {
    if (state >= MAG_ANIM_COUNT) // ozel klip (27.8a)
        return state - MAG_ANIM_COUNT < set->custom_count ? &set->customs[state - MAG_ANIM_COUNT] : &set->clips[MAG_ANIM_IDLE];
    if (variant > 0 && variant <= set->variant_count && set->variants[variant - 1].state == state)
        return &set->variants[variant - 1].clip;
    return &set->clips[state];
}
static const MagAnimClip* MagPoseClip(const MagAnimPose* pose) {
    return MagSetClip(&mag_anim_sets[pose->set], pose->state, pose->variant);
}
// Duruma girerken cesit: hasarda light/heavy (darbe), olumde front/back (yon); yoksa taban ve cesitler arasindan
// belirlenimci sira (picks sayaci kayitta).
static int MagChooseVariant(MagAnimPose* pose, int state) {
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    int list[16], n = 0;
    for (int i = 0; i < set->variant_count; ++i)
        if (set->variants[i].state == state) list[n++] = i;
    if (!n) return 0;
    if (state == MAG_ANIM_HURT || state == MAG_ANIM_DEATH) {
        const char* want =
            state == MAG_ANIM_HURT ? ((pose->context & 1) ? "heavy" : "light") : ((pose->context & 2) ? "back" : "front");
        // agir darbe: heavy ya da knockback; onden olum: front ya da knees (aralarinda belirlenimci sira)
        const char* also = !strcmp(want, "heavy") ? "knockback" : !strcmp(want, "front") ? "knees" : "";
        int fit[16], m = 0;
        bool special = false;
        for (int k = 0; k < n; ++k) {
            const char* name = set->variants[list[k]].name;
            if (!strcmp(name, want) || !strcmp(name, also)) fit[m++] = list[k];
            special = special || !strcmp(name, "light") || !strcmp(name, "heavy") || !strcmp(name, "knockback") ||
                      !strcmp(name, "front") || !strcmp(name, "back") || !strcmp(name, "knees");
        }
        if (m) return fit[(int)((((unsigned)pose->picks++ * 2654435761u) >> 16) % (unsigned)m)] + 1;
        if (special) return 0;
    }
    unsigned h = ((unsigned)pose->picks++ * 2654435761u) ^ ((unsigned)state * 40503u);
    int pick = (int)((h >> 16) % (unsigned)(n + 1));
    return pick == n ? 0 : list[pick] + 1;
}
static void MagStepPose(MagAnimPose* pose, int state, int direction, f32 dt) {
    if (!pose->enabled) return;
    if (pose->manual) {
        if (state == MAG_ANIM_DEATH || state == MAG_ANIM_HURT) {
            pose->manual = false;
            pose->queued = -1;
        } else {
            const MagAnimClip* forced = MagSetClip(&mag_anim_sets[pose->set], pose->forced, 0);
            if (pose->state == pose->forced && !forced->loop && pose->time >= MagClipLength(forced)) {
                pose->done = true;
                if (pose->queued >= 0) {
                    pose->forced = pose->queued;
                    pose->queued = -1;
                    MagRestartPose(pose);
                } else
                    pose->manual = false;
            }
            if (pose->manual) state = pose->forced;
        }
    }
    // Cizilmemis durum: kosu yuruyusle, digerleri beklemeyle oynar (eskiden karakterin yerine renkli kutu cikiyordu).
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    if (state > MAG_ANIM_IDLE && state < MAG_ANIM_COUNT && !set->clips[state].defined)
        state = state == MAG_ANIM_RUN && set->clips[MAG_ANIM_WALK].defined ? MAG_ANIM_WALK : MAG_ANIM_IDLE;
    if (pose->state != state) {
        if (pose->state >= 0) MagBlendFrom(pose); // yeniden baslatmadan (-1) gelince MagRestartPose baslatti
        pose->state = state;
        pose->time = 0;
        pose->frame = 0;
        pose->cycles = 0;
        pose->variant = MagChooseVariant(pose, state);
    } else
        pose->time += dt;
    pose->blend = fmaxf(0, pose->blend - dt);
    if (direction == 1 || direction == 2) pose->side = direction; // tek yonlu karakter yukari/asagi giderken bu yana bakar
    pose->direction = direction;
    const MagAnimClip* clip = MagPoseClip(pose);
    if (!clip->defined) {
        pose->frame = 0;
        pose->time = 0;
        return;
    }
    f32 duration = MagClipLength(clip);
    if (clip->loop) {
        int loops = (int)(pose->time / duration);
        pose->cycles = (pose->cycles + loops) % 1000000;
        pose->time = fmodf(pose->time, duration);
    } else
        pose->time = fminf(pose->time, duration);
    pose->frame = MagClipFrameAt(clip, pose->time);
}
static int MagPoseAttachImage(const MagAnimPose* pose) {
    if (pose->attach <= 0) return -1;
    const char* file = MagContentFileAt(MAG_CONTENT_IMAGE, pose->attach - 1);
    return file ? MagLoadImage(file) : -1;
}
// Cizimde kullanilan yon (25.5g): tek yonlu sayfa yukari/asagi giderken son yana bakar.
static int MagPoseViewDir(const MagAnimSet* set, const MagAnimPose* pose) {
    if (set->directions == 8 && pose->direction >= 0 && pose->direction < 8) return pose->direction; // 27.8b
    int d = pose->direction >= 4 && pose->direction < 8 ? (pose->direction == 4 || pose->direction == 6 ? 1 : 2)
                                                        : pose->direction & 3,
        side = pose->side == 1 || pose->side == 2 ? pose->side
               : set->facing                      ? set->facing
                                                  : 2;
    if (d == 1 || d == 2) return d;
    return set->directions == 1 ? side : d;
}
// Karenin dunyadaki olcegi: kare carpisma kutusuna sigar (eski), 'scale' kutuya gore yuzde ve oran korunur (25.7d),
// 'native' karenin kendi piksel boyu x mag_pixel_scale x scale (oyun; kutu yalniz ayak alani).
static void MagPoseScale(const MagAnimSet* set, f32 width, f32 height, f32* sx, f32* sy) {
    f32 k = set->scale ? (f32)set->scale / 100.0f : 1.0f;
    *sx = k * width * (32.0f / 30.0f) / set->width;
    *sy = k * height * 1.2f / set->height;
    if (set->scale) *sx = *sy;
    if (set->native) *sx = *sy = (f32)mag_pixel_scale * k * mag_pose_native_scale;
    *sx *= mag_pose_shrink, *sy *= mag_pose_shrink;
}
// Vurusun bu yondeki menzili, dunya pikseli (body: govde olcegi). Sira: yonun yazilan degeri, 'auto' olcusu (elle bir
// menzil yazilmadiysa; olculmemis yanda karsi yan), butun yonlerin menzili.
static f32 MagComboReach(const MagAnimSet* set, const MagAnimCombo* c, int direction, f32 body) {
    static const unsigned char other[8] = {0, 2, 1, 3, 5, 4, 7, 6};
    int d = direction & 7;
    if (set->directions == 1) d = set->facing ? set->facing : 2; // tek yonlu sayfa: cizilen yan
    if (c->dir_reach[d]) return (f32)c->dir_reach[d] * body;
    int cells = c->measured[d] ? c->measured[d] : c->measured[other[d]];
    if (c->fit && !(c->given & MAG_COMBO_REACH) && cells) {
        f32 sx, sy;
        MagPoseScale(set, 30 * body, 40 * body, &sx, &sy);
        return (f32)cells * sx;
    }
    return (f32)c->reach * body;
}
// Vurusun bu yondeki etkin kareleri: 'auto' iken ilk kare o yonun vurus ani (strike), elle 'hit' yazildiysa o; son kare ortak.
static void MagComboFrames(const MagAnimSet* set, const MagAnimCombo* c, int direction, int* first, int* last) {
    static const unsigned char other[8] = {0, 2, 1, 3, 5, 4, 7, 6};
    int d = direction & 7;
    if (set->directions == 1) d = set->facing ? set->facing : 2;
    if (!c->measured[d]) d = other[d];
    *first = c->fit && !(c->given & MAG_COMBO_HIT) && c->measured[d] ? c->strike[d] : c->hit;
    *last = c->hit + c->active - 1;
    if (*last < *first) *last = *first;
}
static bool mag_frame_ghost; // draw_commands.c: bu cizim golge dusurmez
static int MagFrameCount(void);
// Vurus efekti: klibin bu yon ve karesindeki efekt dikdortgenleri, govdeyle ayni olcek ve yerlesimde.
static void MagDrawPoseFx(const MagAnimSet* set, const MagAnimPose* pose, int look, f32 left, f32 top, f32 sx, f32 sy,
                          bool mirror, bool behind) {
    if (set->fx_image < 0 || !set->fx_count) return;
    f32 zoom = MagCameraZoom(), cx = MagRenderCameraX(), cy = MagRenderCameraY();
    for (int i = 0; i < set->fx_count; ++i) {
        const MagAnimFx* f = &set->fx[i];
        if (f->clip != pose->state || f->direction != look || f->frame != pose->frame || (f->behind != 0) != behind) continue;
        f32 x = mirror ? left + (f32)(set->width - f->ox - f->w) * sx : left + (f32)f->ox * sx, y = top + (f32)f->oy * sy;
        mag_frame_ghost = true; // efekt golge dusurmez
        if (mirror)
            MagDrawImageTransformed(set->fx_image, f->sx, f->sy, f->w, f->h, 0, 0, (x + (f32)f->w * sx - cx) * zoom,
                                    (y - cy) * zoom, 0, sx * zoom, sy * zoom, true);
        else
            MagDrawImageScaled(set->fx_image, f->sx, f->sy, f->w, f->h, (x - cx) * zoom, (y - cy) * zoom, sx * zoom, sy * zoom);
        mag_frame_ghost = false;
    }
}
// Parcanin karedeki dikdortgeni, kare pikseli (aynali sayfada aynali). false: bu karede yeri yok (el noktasi yok).
static bool MagWearRect(const MagAnimSet* set, const MagAnimWear* k, int clip, int look, int frame, bool mirror, f32* x, f32* y,
                        f32* w, f32* h) {
    const MagImage* im = MagImageAt(k->image >= 0 ? k->image : MagLoadImage(k->picture));
    if (!im) return false;
    *w = (f32)(k->sheet ? set->width : im->width), *h = (f32)(k->sheet ? set->height : im->height);
    if (k->sheet) {
        *x = (f32)(mirror ? -k->x : k->x), *y = (f32)k->y;
        return true;
    }
    f32 px = (f32)set->width * 0.5f, py = k->at == MAG_WEAR_CENTER ? (f32)set->height * 0.5f : (f32)set->height;
    if (k->at != MAG_WEAR_CENTER) {
        const MagAnimPoint* p = MagAnimPointAt(set, k->at, clip, look, frame);
        if (p)
            px = (f32)p->x, py = (f32)p->y;
        else if (k->at == MAG_POINT_HAND)
            return false;
    }
    px += (f32)k->x;
    if (mirror) px = (f32)set->width - px;
    *x = px - *w * 0.5f, *y = py + (f32)k->y - *h * 0.5f;
    return true;
}
// Takili parcalar, ekran pikseli (left/top karenin sol ustu, sx/sy karenin bir pikseli). view: bakilan yon, look: cizilen satirin
// yonu (tek yonlu sayfada aynali), cell_x/cell_y sayfadaki hucre. show NULL: kosullar (oyun); degilse show[parca] (editor).
static void MagDrawWears(const MagAnimSet* set, int clip, int look, int view, int frame, int cell_x, int cell_y, f32 left,
                         f32 top, f32 sx, f32 sy, bool mirror, bool behind, const bool* show) {
    for (int i = 0; i < set->wear_count; ++i) {
        const MagAnimWear* k = &set->wear[i];
        bool yes = true;
        if (k->behind != behind || (k->dir >= 0 && k->dir != view) || (show && !show[i]) ||
            (!show && k->when[0] && (!MagScreenCond(k->when, &yes) || !yes)))
            continue;
        int image = k->image >= 0 ? k->image : MagLoadImage(k->picture);
        const MagImage* im = MagImageAt(image);
        if (!im) continue;
        f32 x, y, w, h;
        const int from_x = k->sheet ? cell_x : 0, from_y = k->sheet ? cell_y : 0;
        if (!MagWearRect(set, k, clip, look, frame, mirror, &x, &y, &w, &h)) continue;
        if (from_x + (int)w > im->width || from_y + (int)h > im->height) continue; // baska yerlesim
        if (mirror)
            MagDrawImageTransformed(image, from_x, from_y, (int)w, (int)h, 0, 0, left + (x + w) * sx, top + y * sy, 0, sx, sy,
                                    true);
        else
            MagDrawImageScaled(image, from_x, from_y, (int)w, (int)h, left + x * sx, top + y * sy, sx, sy);
    }
}
static bool MagDrawPose(const MagAnimPose* pose, f32 center, f32 feet, f32 width, f32 height) {
    if (!pose->enabled || pose->state < 0) return false;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    const MagAnimClip* clip = MagPoseClip(pose);
    if (!clip->defined) return false;
    f32 sx, sy, zoom = MagCameraZoom();
    MagPoseScale(set, width, height, &sx, &sy);
    if (sx * zoom > 64 || sy * zoom > 64) return false; // renderer olcek sinirinda yer tutucu
    // Pivot tanimliysa o piksel (merkez, ayak) noktasina oturur; yoksa karenin alt ortasi. Tek yonlu sayfa: tek satir,
    // istenen yan cizilen yanin tersiyse aynalanir (nokta da aynalanir).
    bool one = set->directions == 1;
    int view = MagPoseViewDir(set, pose), facing = set->facing ? set->facing : 2,
        row = one ? clip->row : MagClipRow(set, clip, view), look = one ? facing : view;
    bool mirror = one && view != facing;
    const MagAnimPoint* pivot = MagAnimPointAt(set, MAG_POINT_PIVOT, pose->state, look, pose->frame);
    f32 px = pivot ? (f32)pivot->x : set->width * 0.5f;
    if (mirror) px = (f32)set->width - px;
    f32 left = center - px * sx, top = pivot ? feet - pivot->y * sy : feet - set->height * sy;
    mag_image_area = set->native; // tam boy cizilmis karakter kuculurken cizgileri kopmasin (images.c)
    MagDrawPoseFx(set, pose, look, left, top, sx, sy, mirror, true);
    int cell_x = (clip->column + pose->frame) * set->width, cell_y = row * set->height;
    f32 screen_x = (left - MagRenderCameraX()) * zoom, screen_y = (top - MagRenderCameraY()) * zoom;
    if (set->wear_count)
        MagDrawWears(set, pose->state, look, view, pose->frame, cell_x, cell_y, screen_x, screen_y, sx * zoom, sy * zoom, mirror,
                     true, NULL);
    if (mirror)
        MagDrawImageTransformed(set->image, (clip->column + pose->frame) * set->width, row * set->height, set->width, set->height,
                                0, 0, (left + set->width * sx - MagRenderCameraX()) * zoom, (top - MagRenderCameraY()) * zoom, 0,
                                sx * zoom, sy * zoom, true);
    else
        MagDrawImageScaled(set->image, (clip->column + pose->frame) * set->width, row * set->height, set->width, set->height,
                           (left - MagRenderCameraX()) * zoom, (top - MagRenderCameraY()) * zoom, sx * zoom, sy * zoom);
    if (set->wear_count)
        MagDrawWears(set, pose->state, look, view, pose->frame, cell_x, cell_y, screen_x, screen_y, sx * zoom, sy * zoom, mirror,
                     false, NULL);
    MagDrawPoseFx(set, pose, look, left, top, sx, sy, mirror, false);
    int held = MagPoseAttachImage(pose);
    const MagImage* im = held >= 0 ? MagImageAt(held) : NULL;
    const MagAnimPoint* hand = MagAnimPointAt(set, MAG_POINT_HAND, pose->state, look, pose->frame);
    if (im && hand)
        MagDrawImageScaled(
            held, 0, 0, im->width, im->height, (left + hand->x * sx - pose->grip_x * sx - MagRenderCameraX()) * zoom,
            (top + hand->y * sy - pose->grip_y * sy - MagRenderCameraY()) * zoom, sx * zoom, sy * zoom); // sayfada el noktasi
    mag_image_area = false;
    return true;
}
static void MagPhasePose(MagAnimPose* pose, int phase, f32 progress) {
    if (!pose->enabled || pose->state != MAG_ANIM_ATTACK) return;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    if (!set->attack_phases) return;
    int first = phase == 0 ? 0 : phase == 1 ? set->prepare_frames : set->prepare_frames + set->active_frames;
    int count = phase == 0 ? set->prepare_frames : phase == 1 ? set->active_frames : set->clips[MAG_ANIM_ATTACK].count - first;
    int offset = (int)(Clamp(progress, 0, 1) * count);
    if (offset >= count) offset = count - 1;
    pose->frame = first + offset;
}
// Oyuncu karesindeki bir noktanin dunya konumu (pivot, cizimle ayni yerlesim).
static bool MagPosePoint(const MagAnimPose* pose, int kind, f32 center, f32 feet, f32 width, f32 height, f32* x, f32* y) {
    if (!pose->enabled || pose->state < 0 || pose->frame < 0 || pose->frame >= 64) return false;
    const MagAnimSet* set = &mag_anim_sets[pose->set];
    int view = MagPoseViewDir(set, pose), facing = set->facing ? set->facing : 2,
        look = set->directions == 1 ? facing : view; // tek yon: aynalanir
    bool mirror = set->directions == 1 && view != facing;
    const MagAnimPoint* p = MagAnimPointAt(set, kind, pose->state, look, pose->frame);
    int px, py;
    if (p) {
        px = p->x;
        py = p->y;
    } else if (kind == MAG_POINT_HAND && pose->state == MAG_ANIM_ATTACK) {
        const MagAnimGrip* grip = &set->grips[look][pose->frame];
        if (!grip->defined) grip = &set->grips[look][0];
        if (!grip->defined) return false;
        px = grip->x;
        py = grip->y;
    } else
        return false;
    f32 sx, sy;
    MagPoseScale(set, width, height, &sx, &sy);
    const MagAnimPoint* pivot = MagAnimPointAt(set, MAG_POINT_PIVOT, pose->state, look, pose->frame);
    f32 pivot_x = pivot ? (f32)pivot->x : set->width * 0.5f;
    if (mirror) pivot_x = (f32)set->width - pivot_x, px = set->width - px;
    f32 left = center - pivot_x * sx, top = pivot ? feet - pivot->y * sy : feet - set->height * sy;
    *x = left + px * sx;
    *y = top + py * sy;
    return true;
}
static bool MagPlayerGrip(f32* x, f32* y) {
    return MagPosePoint(&mag_player_pose, MAG_POINT_HAND, mag_player.x + mag_player.width * 0.5f,
                        mag_player.y + mag_player.height, mag_player.width, mag_player.height, x, y);
}
bool PlayerAnimation(const char* file) {
    int set = MagLoadAnim(file);
    if (set < 0) return false;
    MAG_CLEAR(mag_player_pose);
    mag_player_pose.enabled = true;
    mag_player_pose.set = set;
    mag_player_pose.state = -1;
    mag_player_pose.observed_state = -1;
    mag_player_pose.queued = -1;
    return true;
}

// Tanimin klibi var mi: durum (0..MAG_ANIM_COUNT-1) ya da ozel klip (MAG_ANIM_COUNT + sira).
static bool MagSetHasClip(const MagAnimSet* set, int clip) {
    if (clip >= MAG_ANIM_COUNT) return clip - MAG_ANIM_COUNT < set->custom_count;
    return clip >= 0 && set->clips[clip].defined;
}
// Klip adi -> kimlik: durum adi ya da ozel klip; yoksa -1.
static int MagAnimClipId(const MagAnimSet* set, const char* name) {
    for (int s = 0; s < MAG_ANIM_COUNT; ++s)
        if (!strcmp(name, mag_anim_names[s])) return set->clips[s].defined ? s : -1;
    for (int k = 0; k < set->custom_count; ++k)
        if (!strcmp(name, set->custom_names[k])) return MAG_ANIM_COUNT + k;
    return -1;
}
static bool MagPoseHas(const MagAnimPose* pose, int clip) {
    return pose->enabled && MagSetHasClip(&mag_anim_sets[pose->set], clip);
}
static bool MagPlayPose(MagAnimPose* pose, int clip) {
    if (!pose->enabled || !MagSetHasClip(&mag_anim_sets[pose->set], clip)) return false;
    pose->manual = true;
    pose->forced = clip;
    pose->queued = -1;
    pose->done = false;
    MagRestartPose(pose);
    return true;
}
bool PlayClip(int clip) {
    return !ActionActive() && MagPlayPose(&mag_player_pose, clip);
}
bool QueueClip(int clip) {
    const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
    if (ActionActive() || !mag_player_pose.manual || MagSetClip(set, mag_player_pose.forced, 0)->loop ||
        !MagSetHasClip(set, clip))
        return false;
    mag_player_pose.queued = clip;
    return true;
}
void StopClip(void) {
    mag_player_pose.manual = false;
    mag_player_pose.queued = -1;
    MagRestartPose(&mag_player_pose);
}
bool ClipDone(void) {
    bool done = mag_player_pose.done;
    mag_player_pose.done = false;
    return done;
}
static bool MagPoseEvent(MagAnimPose* pose, int id) {
    if (id < 0 || id > 63 || !(pose->events & (UINT64_C(1) << id))) return false;
    pose->events &= ~(UINT64_C(1) << id);
    return true;
}
bool AnimationEvent(int id) {
    return MagPoseEvent(&mag_player_pose, id);
}
// Donus: bu gozlemde yeni yukselen kare olaylari (0/1 ayak -> adim, Asama 19.3).
static uint64_t MagObservePose(MagAnimPose* pose) {
    mag_cue_hit_count = 0;
    if (!pose->enabled || pose->state < 0) return 0;
    uint64_t raised = 0;
    MagAnimSet* set = &mag_anim_sets[pose->set];
    bool changed = pose->observed_state != pose->state;
    if (pose->variant > 0) {
        pose->observed_state = pose->state;
        pose->observed_frame = pose->frame;
        pose->observed_cycle = pose->cycles;
        return 0;
    } // cesitler kare olayi tasimaz
    int previous = changed ? -1 : pose->observed_frame;
    int cycles = (pose->cycles - pose->observed_cycle + 1000000) % 1000000;
    bool wrapped = !changed && cycles != 0 && MagSetClip(set, pose->state, 0)->loop;
    bool full_loop = wrapped && (cycles > 1 || pose->frame >= previous);
    for (int i = 0; i < set->event_count + set->cue_count; ++i) {
        const MagAnimCue* cue = i < set->event_count ? NULL : &set->cues[i - set->event_count];
        int frame = cue ? cue->frame : set->events[i].frame;
        if ((cue ? cue->clip : set->events[i].clip) != pose->state) continue;
        if (!(full_loop || (frame > previous && frame <= pose->frame) || (wrapped && (frame > previous || frame <= pose->frame))))
            continue;
        if (cue) { // kareye bagli ses ve efekt: cagiran MagCueFire ile oynatir
            if (mag_cue_hit_count < MAG_CUE_HITS) mag_cue_hits[mag_cue_hit_count++] = i - set->event_count;
            continue;
        }
        pose->events |= UINT64_C(1) << set->events[i].id;
        raised |= UINT64_C(1) << set->events[i].id;
    }
    pose->observed_state = pose->state;
    pose->observed_frame = pose->frame;
    pose->observed_cycle = pose->cycles;
    return raised;
}
