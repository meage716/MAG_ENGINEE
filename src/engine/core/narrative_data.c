// Shared by the runtime and project checker. Definitions are immutable in a session.
#include <errno.h>
static const char* mn_reading; // tanimlar okunurken: hangi icerik (hata nerede oldugunu soyler)
static bool MnError(int line, const char* text) {
    sprintf_s(mag_narrative_error, sizeof(mag_narrative_error), "NARRATIVE line %d: %.160s%s%.64s%s", line, text,
              mn_reading ? " (" : "", mn_reading ? mn_reading : "", mn_reading ? ")" : "");
    return false;
}
static uint64_t MnHash(const char* text, uint64_t hash) {
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p) {
        hash ^= *p;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}
static bool MnInteger(const char* text, i64* value) {
    if (!text || !text[0]) return false;
    char* end = NULL;
    errno = 0;
    long long n = strtoll(text, &end, 10);
    if (errno || !end || *end) return false;
    *value = (i64)n;
    return true;
}
static bool MnRange(const char* text, int min, int max, int* value) {
    i64 n;
    if (!MnInteger(text, &n) || n < min || n > max) return false;
    *value = (int)n;
    return true;
}
static bool MnCopy(char* dst, size_t size, const char* src) {
    if (!src || strlen(src) >= size) return false;
    strcpy_s(dst, size, src);
    return true;
}
static bool MnKey(const char* key) {
    if (!key[0] || strlen(key) > 47) return false;
    for (const char* p = key; *p; ++p)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-' || *p == '.')) return false;
    return true;
}
static int MnFields(char* row, char** cells) {
    int count = 0;
    char* start = row;
    for (char* p = row;; ++p)
        if (*p == '|' || !*p) {
            bool end = !*p;
            *p = 0;
            if (count == 10) return -1;
            while (*start == ' ' || *start == '\t') ++start;
            char* tail = start + strlen(start);
            while (tail > start && (tail[-1] == ' ' || tail[-1] == '\t' || tail[-1] == '\r')) *--tail = 0;
            cells[count++] = start;
            if (end) break;
            start = p + 1;
        }
    return count;
}
// Kimlik sayi ya da project.mag adi olabilir: flag|door_open, value|trust, give|item.battery.
// kind: 0 bayrak, 1 sayac, 2 esya, 3 gorev (yalniz sayi).
static bool MnNamedId(const char* text, int kind, int max, int* id) {
    if (MnRange(text, 0, max, id)) return true;
    if (kind == MN_COUNT) return (*id = MagCountByName(text)) >= 0; // deaths, loads ... (tale.h)
    if (kind == 2) {
        int n = MagContentOrdinal(text, MAG_CONTENT_ITEM);
        if (n < 0 || n > max) return false;
        *id = n;
        return true;
    }
    if (kind > 1) return false;
    int n = MagGameValueId(text);
    if (kind == 0 && n >= 0 && n < MAG_STATE_LIMIT) {
        *id = n;
        return true;
    }
    if (kind == 1 && n >= MAG_STATE_LIMIT && n < 2 * MAG_STATE_LIMIT) {
        *id = n - MAG_STATE_LIMIT;
        return true;
    }
    return false;
}
// Kural, etki ve kayit gunlugundeki hedefin en buyuk kimligi.
static int MnLastId(int rule_kind) {
    return rule_kind <= MN_VALUE   ? MAG_STATE_LIMIT - 1
           : rule_kind == MN_ITEM  ? MAG_ITEM_MAX_KINDS - 1
           : rule_kind == MN_COUNT ? MAG_COUNTS - 1
                                   : MN_QUESTS - 1;
}
static int MnKind(const char* name) {
    const char* names[] = {"flag", "value", "item", "quest", "step", "count"};
    for (int i = 0; i < 6; ++i)
        if (!strcmp(name, names[i])) return i;
    return -1;
}
static bool MnParseRule(char** cells, MnRule* rule, int line) {
    const char* ops[] = {"eq", "ne", "ge", "le", "gt", "lt"};
    rule->kind = MnKind(cells[0]);
    rule->op = -1;
    rule->line = line;
    for (int i = 0; i < 6; ++i)
        if (!strcmp(cells[2], ops[i])) rule->op = i;
    return rule->kind >= 0 && rule->op >= 0 && MnNamedId(cells[1], rule->kind, MnLastId(rule->kind), &rule->id) &&
           MnInteger(cells[3], &rule->expected);
}
static bool MnParseEffect(char** cells, MnEffect* effect, int line) {
    const char* names[] = {"flag", "set", "add", "give", "take", "start", "advance", "fail", "after"};
    effect->kind = -1;
    effect->line = line;
    for (int i = 0; i < 9; ++i)
        if (!strcmp(cells[0], names[i])) effect->kind = i;
    if (effect->kind < 0 || !MnInteger(cells[2], &effect->amount)) return false;
    if (effect->kind == MN_AFTER)
        return effect->amount >= 1 && effect->amount <= 86400000 && MnCopy(effect->event, sizeof(effect->event), cells[1]);
    int target = effect->kind == MN_SETFLAG    ? MN_FLAG
                 : effect->kind <= MN_ADDVALUE ? MN_VALUE
                 : effect->kind <= MN_TAKE     ? MN_ITEM
                                               : MN_QUEST_STATUS;
    if (!MnNamedId(cells[1], target, MnLastId(target), &effect->id)) return false;
    if (effect->kind == MN_SETFLAG) return effect->amount == 0 || effect->amount == 1;
    if (effect->kind == MN_GIVE || effect->kind == MN_TAKE) return effect->amount >= 1 && effect->amount <= 999;
    if (effect->kind >= MN_START) return effect->amount == 1;
    return true;
}
static bool MnRead(int asset, char* text, size_t size) {
    if (asset < 0 || asset >= mag_project.count || !MagReadDataText(mag_project.entries[asset].file, text, size))
        return MnError(0, "Missing or oversized narrative file");
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0))
        return MnError(0, "Narrative text must be valid UTF-8");
    return true;
}
static int MnReference(const char* ref, MagContentType type) {
    int i = ref[0] == '@' ? MagFindContent(ref + 1) : -1;
    return i >= 0 && mag_project.entries[i].type == type ? i : -1;
}
// Karakter dosyasi: name|Ad ve en fazla 16 portre|duygu|@image.x (Asama 20.3). Gorsel kaydi cagiran denetler.
static int MnMoodIndex(const MnCharacter* who, const char* mood) {
    if (!who) return -1;
    for (int i = 0; i < who->portraits; ++i)
        if (!strcmp(who->portrait[i].mood, mood)) return i;
    return -1;
}
static int MnDefaultMood(const MnCharacter* who) {
    int i = MnMoodIndex(who, "normal");
    return i >= 0 ? i : who && who->portraits ? 0 : -1;
}
static const char* const mn_look_keys[14] = {"box",  "plate", "theme", "voice", "text", "name", "echo",
                                             "edge", "speed", "pause", "shake", "hush", "pale", "pitch"};
static const short mn_look_range[14][2] = {{0, 0}, {0, 0},    {0, 0},    {0, 0},  {0, 0},   {0, 0},   {0, 0},
                                           {0, 0}, {10, 400}, {0, 2000}, {0, 12}, {0, 100}, {0, 100}, {50, 150}};
// look|anahtar|deger: resim/ses @kimlik, renk RRGGBB, digerleri tam sayi.
static bool MnParseLook(MnTalkStyle* s, const char* key, const char* value) {
    int k = 0;
    while (k < 14 && strcmp(mn_look_keys[k], key)) ++k;
    if (k == 14) return false;
    if (k < 4) {
        char* field = k == 0 ? s->box : k == 1 ? s->plate : k == 2 ? s->theme : s->voice;
        return !field[0] && value[0] == '@' && MnCopy(field, 64, value);
    }
    if (k < 8) {
        u32* field = k == 4 ? &s->text : k == 5 ? &s->name : k == 6 ? &s->echo : &s->edge;
        return !*field && MagWindowHex(value, field);
    }
    int* field = k == 8    ? &s->speed
                 : k == 9  ? &s->pause
                 : k == 10 ? &s->shake
                 : k == 11 ? &s->hush
                 : k == 12 ? &s->pale
                           : &s->pitch;
    return !*field && MnRange(value, mn_look_range[k][0], mn_look_range[k][1], field);
}
static bool MnParseCharacter(char* text, MnCharacter* ch) {
    memset(ch, 0, sizeof(*ch));
    bool header = false;
    int line = 0, lives = 0;
    const char* live[MN_PORTRAITS * 2 + 2][3]; // text yasadigi surece gecerli
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[10];
        int n = MnFields(row, c);
        if (n < 0) return MnError(line, "Too many columns");
        if (!c[0][0] || c[0][0] == '#') continue;
        if (!header) {
            if (n != 1 || strcmp(c[0], "MAG_CHARACTER 1")) return MnError(line, "Expected MAG_CHARACTER 1");
            header = true;
            continue;
        }
        if (!strcmp(c[0], "name") && n == 2) {
            if (ch->name[0] || !c[1][0] || !MnCopy(ch->name, sizeof(ch->name), c[1]))
                return MnError(line, "Character name missing/duplicate/too long");
        } else if (!strcmp(c[0], "font") && n == 2) {
            if (ch->font[0] || (strcmp(c[1], "pixel") && c[1][0] != '@') || !MnCopy(ch->font, sizeof(ch->font), c[1]))
                return MnError(line, "Font row: font|@font.x (or pixel), once");
        } else if (!strcmp(c[0], "portrait") && n == 3) {
            MnPortrait* p = &ch->portrait[ch->portraits];
            if (ch->portraits == MN_PORTRAITS || !MnKey(c[1]) || MnMoodIndex(ch, c[1]) >= 0 || c[2][0] != '@' ||
                !MnCopy(p->mood, sizeof(p->mood), c[1]) || !MnCopy(p->image, sizeof(p->image), c[2]))
                return MnError(line, "Portrait row: portrait|mood|@image.x (unique mood a-z0-9_-., max 16)");
            ++ch->portraits;
        } else if (!strcmp(c[0], "look") && n == 3) {
            if (!MnParseLook(&ch->look, c[1], c[2]))
                return MnError(
                    line, "Look row: look|box|plate @image.x, theme|voice @sound.x, text|name|echo|edge RRGGBB, speed 10..400, "
                          "pause 0..2000, shake 0..12, hush|pale 0..100, pitch 50..150 (each once)");
        } else if (!strcmp(c[0], "name_if") && n == 6) {
            MnAlias* a = &ch->alias[ch->aliases];
            if (ch->aliases == MN_ALIASES || !c[1][0] || !MnCopy(a->name, sizeof(a->name), c[1]) ||
                !MnParseRule(c + 2, &a->rule, line))
                return MnError(line, "Alias row: name_if|Name|flag|id|eq|1 (max 4, first match wins)");
            ++ch->aliases;
        } else if ((!strcmp(c[0], "mouth") || !strcmp(c[0], "blink")) && n == 3) { // canli portre (Eksikler 18)
            if (lives == MN_PORTRAITS * 2 + 2 || c[2][0] != '@' || strlen(c[2]) >= 64)
                return MnError(
                    line, "Live portrait row: mouth|mood or *|@image.x (open mouth), blink|mood or *|@image.x (closed eyes)");
            live[lives][0] = c[0], live[lives][1] = c[1], live[lives++][2] = c[2];
        } else if (!strcmp(c[0], "overlay") && n == 6) {
            MnOverlay* o = &ch->overlay[ch->overlays];
            if (ch->overlays == MN_OVERLAYS || c[1][0] != '@' || !MnCopy(o->image, sizeof(o->image), c[1]) ||
                !MnParseRule(c + 2, &o->rule, line))
                return MnError(
                    line, "Overlay row: overlay|@image.x|flag|id|eq|1 (max 4; drawn over the portrait while the rule holds)");
            ++ch->overlays;
        } else
            return MnError(line, "Unexpected character row");
    }
    for (int i = 0; i < lives; ++i) { // duygu satirindan once de gelebilir; silinmis duygununki kullanilmaz
        const int mood = MnMoodIndex(ch, live[i][1]);
        const bool all = !strcmp(live[i][1], "*"), mouth = live[i][0][0] == 'm';
        if (all)
            strcpy_s(mouth ? ch->mouth : ch->blink, 64, live[i][2]);
        else if (mood >= 0)
            strcpy_s(mouth ? ch->portrait[mood].mouth : ch->portrait[mood].blink, 64, live[i][2]);
    }
    return header && ch->name[0] ? true : MnError(line, "Character header/name missing");
}
// Sunum isaretleri (Asama 20.3), gorunmez: {mood ad} {shake}..{/shake} {wave}..{/wave} {color RRGGBB}..{/color} {pause ms};
// '{{' duz '{'. Duzen olculen genislikle sarar (ceviri uzunsa satir/sayfa artar, kesilmez); etiketler kapanmali.
enum {
    MN_FX_SHAKE = 1,
    MN_FX_WAVE = 2,
    MN_FX_CAP = 4,
    MN_FX_CAP_IN = 8,
    MN_GLYPHS = 2100,
    MN_LINES = 512,
    MN_COLORED = 0x1000000
};
typedef struct {
    int byte, time;
    short line, col, mood, x;
    unsigned char len, fx, hidden;
    u32 color;
} MnGlyph; // x: satirda piksel; col: 5x7'de x/12
typedef struct {
    MnGlyph glyph[MN_GLYPHS];
    int count, lines, line_byte[MN_LINES];
    char error[128];
} MnLayout;
static bool MnLayoutFail(MnLayout* out, size_t at, const char* reason) {
    sprintf_s(out->error, sizeof(out->error), "Markup at byte %d: %.96s", (int)at, reason);
    return false;
}
// width<=0 yalniz dogrular; cps<=0 zamansiz (hepsi 0). who NULL: {mood} gecersiz. font: ilerleme ve kerning (0: 5x7, 12 px).
static bool MnLayoutTextPx(const char* text, const MnCharacter* who, int font, int width, int cps, MnLayout* out) {
    out->count = out->lines = 0;
    out->error[0] = 0;
    if (!text) return MnLayoutFail(out, 0, "missing text");
    if (who && who->look.speed && cps > 0) cps = cps * who->look.speed / 100 > 0 ? cps * who->look.speed / 100 : 1;
    int fx = 0, mood = MnDefaultMood(who), pause = 0, visible = 0, line = 0, col = 0, x = 0, last_space = -1, last_cut = -1;
    u32 color = 0, prev = 0;
    bool skip = false;
    size_t n = strlen(text);
    for (size_t p = 0; p < n;) {
        if (text[p] == '{' && text[p + 1] != '{') {
            const char* close = strchr(text + p, '}');
            size_t len = close ? (size_t)(close - (text + p)) - 1 : 0;
            if (!close || len == 0 || len > 40) return MnLayoutFail(out, p, "'{' needs a closing '}' (use {{ for a brace)");
            char tag[41];
            memcpy(tag, text + p + 1, len);
            tag[len] = 0;
            char* arg = strchr(tag, ' ');
            if (arg) *arg++ = 0;
            if (!strcmp(tag, "mood") && arg) {
                int m = MnMoodIndex(who, arg);
                if (m < 0)
                    return MnLayoutFail(
                        out, p, who ? "unknown mood (add a portrait with this mood)" : "{mood} needs a speaking character");
                mood = m;
            } else if ((!strcmp(tag, "shake") || !strcmp(tag, "wave")) && !arg) {
                int bit = tag[0] == 's' ? MN_FX_SHAKE : MN_FX_WAVE;
                if (fx & bit) return MnLayoutFail(out, p, "effect already open");
                fx |= bit;
            } else if ((!strcmp(tag, "/shake") || !strcmp(tag, "/wave")) && !arg) {
                int bit = tag[1] == 's' ? MN_FX_SHAKE : MN_FX_WAVE;
                if (!(fx & bit)) return MnLayoutFail(out, p, "closing an effect that is not open");
                fx &= ~bit;
            } else if (!strcmp(tag, "cap") && !arg && !(fx & MN_FX_CAP)) { // {key use} isareti boyle gelir (tale.c)
                fx |= MN_FX_CAP;
                if (width > 0 && x > 0) x += 5;
            } else if (!strcmp(tag, "/cap") && !arg && (fx & MN_FX_CAP)) {
                fx &= ~(MN_FX_CAP | MN_FX_CAP_IN);
                x += 5;
            } else if (!strcmp(tag, "color") && arg) {
                u32 value = 0;
                if (color || strlen(arg) != 6) return MnLayoutFail(out, p, "{color RRGGBB}, not nested");
                for (int i = 0; i < 6; ++i) {
                    char h = arg[i];
                    int d = h >= '0' && h <= '9'   ? h - '0'
                            : h >= 'a' && h <= 'f' ? h - 'a' + 10
                            : h >= 'A' && h <= 'F' ? h - 'A' + 10
                                                   : -1;
                    if (d < 0) return MnLayoutFail(out, p, "{color RRGGBB}");
                    value = value * 16 + (u32)d;
                }
                color = value | MN_COLORED;
            } else if (!strcmp(tag, "/color") && !arg) {
                if (!color) return MnLayoutFail(out, p, "closing color that is not open");
                color = 0;
            } else if (!strcmp(tag, "pause") && arg) {
                i64 ms;
                if (!MnInteger(arg, &ms) || ms < 0 || ms > 10000) return MnLayoutFail(out, p, "{pause ms} is 0..10000");
                pause += (int)ms;
            } else
                return MnLayoutFail(out, p, "unknown tag or name (mood, shake, wave, color, pause, key, value, count, item)");
            p = (size_t)(close - text) + 1;
            if (!out->count) skip = true; // "{mood mutlu} Merhaba": etiketten sonraki bosluk satir basinda gorunmez
            continue;
        }
        size_t used;
        u32 c = MagUTF8(text + p, n - p, &used);
        if (!used) break;
        if (out->count == MN_GLYPHS) return MnLayoutFail(out, p, "text too long");
        MnGlyph* g = &out->glyph[out->count];
        memset(g, 0, sizeof(*g));
        g->byte = (int)p;
        g->len = (unsigned char)used;
        g->fx = (unsigned char)fx;
        if (fx & MN_FX_CAP) fx |= MN_FX_CAP_IN;
        g->color = color;
        g->mood = (short)mood;
        g->time = cps > 0 ? pause + (int)((i64)visible * 1000 / cps) : 0;
        ++visible;
        if (c == '\n' && who) pause += who->look.pause; // satir sonunda bekleme (Eksikler 7)
        p += c == '{' ? 2 : used;
        if (width > 0) {
            if (c == '\n') {
                g->hidden = 1;
                g->line = (short)line++;
                col = x = 0;
                prev = 0;
                last_space = last_cut = -1;
                skip = true;
            } else if (c == ' ' && skip) {
                g->hidden = 1;
                g->line = (short)line;
            } else {
                int advance = MagFontAdvance(font, prev, c);
                if (MagCanBreak(prev, c)) last_cut = out->count; // bosluksuz dil: satir bu harften baslayabilir
                if (x + advance > width && x > 0) {
                    if (c == ' ') {
                        g->hidden = 1;
                        g->line = (short)line++;
                        col = x = 0;
                        prev = 0;
                        last_space = last_cut = -1;
                        skip = true;
                        ++out->count;
                        continue;
                    }
                    ++line;
                    col = x = 0;
                    prev = 0;
                    const int from = last_cut > last_space ? last_cut : last_space + 1;
                    if (from > 0) {
                        if (last_space >= last_cut) out->glyph[last_space].hidden = 1;
                        for (int k = from; k < out->count; ++k) {
                            if (out->glyph[k].hidden) continue;
                            u32 kc;
                            size_t ku;
                            kc = MagUTF8(text + out->glyph[k].byte, out->glyph[k].len, &ku);
                            out->glyph[k].line = (short)line;
                            out->glyph[k].col = (short)col++;
                            out->glyph[k].x = (short)x;
                            x += MagFontAdvance(font, prev, kc);
                            prev = kc;
                        }
                    }
                    last_space = last_cut = -1;
                    advance = MagFontAdvance(font, prev, c);
                }
                skip = false;
                g->line = (short)line;
                g->col = (short)col++;
                g->x = (short)x;
                x += advance;
                prev = c;
                if (c == ' ') last_space = out->count;
            }
            if (line >= MN_LINES) return MnLayoutFail(out, p, "too many lines");
        }
        ++out->count;
    }
    if (fx || color) return MnLayoutFail(out, n, "effect or color not closed");
    if (width > 0) {
        for (int i = 0; i < out->count; ++i)
            if (out->glyph[i].line + 1 > out->lines) out->lines = out->glyph[i].line + 1;
        for (int l = 0; l < out->lines; ++l) out->line_byte[l] = -1;
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < out->count; ++i) {
                const MnGlyph* g = &out->glyph[i];
                if (out->line_byte[g->line] < 0 && (pass || !g->hidden)) out->line_byte[g->line] = g->byte;
            }
    }
    return true;
}
// 5x7 sutunlu bicim (20.3 cagiranlari): genislik = sutun x 12.
static bool MnLayoutText(const char* text, const MnCharacter* who, int columns, int cps, MnLayout* out) {
    return MnLayoutTextPx(text, who, 0, columns > 0 ? columns * 12 : 0, cps, out);
}
static int MnLineOf(const MnLayout* layout, int byte) {
    for (int i = 0; i < layout->lines; ++i)
        if (layout->line_byte[i] >= byte) return i;
    return layout->lines;
}
static bool MnLoadQuest(int asset, MnQuest* quest, int* slot, int depth) {
    if (depth >= 8) return MnError(0, "Quest template cycle/depth exceeds 8");
    char text[32768];
    if (!MnRead(asset, text, sizeof(text))) return false;
    memset(quest, 0, sizeof(*quest));
    *slot = -1;
    bool header = false, own_reward = false, fields = false;
    int line = 0;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[10];
        int n = MnFields(row, c);
        if (n < 0) return MnError(line, "Too many columns");
        if (!c[0][0] || c[0][0] == '#') continue;
        if (!header) {
            if (n != 1 || strcmp(c[0], "MAG_QUEST 1")) return MnError(line, "Expected MAG_QUEST 1");
            header = true;
            continue;
        }
        if (!strcmp(c[0], "extends") && n == 2 && !fields) {
            int parent = MnReference(c[1], MAG_CONTENT_QUEST), ignored;
            if (parent < 0 || !MnLoadQuest(parent, quest, &ignored, depth + 1)) return MnError(line, "Invalid quest template");
            fields = true;
        } else if (!strcmp(c[0], "id") && n == 2) {
            fields = true;
            if (!MnRange(c[1], -1, MN_QUESTS - 1, slot)) return MnError(line, "Quest id is -1 (template) or 0..127");
        } else if (!strcmp(c[0], "title") && n == 2) {
            fields = true;
            if (!MnCopy(quest->title, sizeof(quest->title), c[1])) return MnError(line, "Quest title too long");
        } else if (!strcmp(c[0], "steps") && n == 2) {
            fields = true;
            if (!MnRange(c[1], 1, MN_QUEST_STEPS, &quest->steps)) return MnError(line, "Quest steps are 1..32");
        } else if (!strcmp(c[0], "about") && n == 2) {
            fields = true;
            if (!MnCopy(quest->about, sizeof(quest->about), c[1])) return MnError(line, "Quest text: at most 300 bytes");
        } else if (!strcmp(c[0], "step") && n == 3) { // o adim yapilirken oyuncunun gordugu hedef
            int step;
            fields = true;
            if (!MnRange(c[1], 1, MN_QUEST_STEPS, &step)) return MnError(line, "Quest step row: step|1..32|text");
            if (!MnCopy(quest->goal[step - 1], sizeof(quest->goal[0]), c[2]))
                return MnError(line, "Quest text: at most 300 bytes");
        } else if (!strcmp(c[0], "reward") && n == 4) {
            fields = true;
            if (!own_reward) {
                quest->rewards = 0;
                own_reward = true;
            }
            if (quest->rewards == 4 || !MnParseEffect(c + 1, &quest->reward[quest->rewards], line) ||
                quest->reward[quest->rewards].kind > MN_GIVE)
                return MnError(line, "Reward must be flag/set/add/give; max 4");
            ++quest->rewards;
        } else
            return MnError(line, "Invalid quest row; extends must be first");
    }
    if (!header || !quest->title[0] || !quest->steps) return MnError(line, "Quest requires title and steps");
    for (int s = quest->steps; s < MN_QUEST_STEPS; ++s)
        if (quest->goal[s][0]) return MnError(line, "Quest has a text for a step it does not have");
    MnCopy(quest->key, sizeof(quest->key), mag_project.entries[asset].id);
    quest->defined = true;
    return true;
}
// Baska diyaloga atlama hedefi (25.6a): next|@dialogue.x o diyalogun girisidir. Donus: yuva ya da -1.
static int MnJumpTarget(const MnDefinitions* defs, const char* ref) {
    if (strncmp(ref, "@dialogue.", 10)) return -1;
    for (int s = 0; s < MN_DIALOGUES; ++s)
        if (defs->dialogues[s].defined && !strcmp(defs->dialogues[s].key, ref + 1)) return s;
    return -1;
}
static int MnNodeIndex(const MnDefinitions* defs, int dialogue, const char* name) {
    if (dialogue < 0 || dialogue >= MN_DIALOGUES) return -1;
    const MnDialogue* d = &defs->dialogues[dialogue];
    for (int i = d->first_node; i < d->first_node + d->node_count; ++i)
        if (!strcmp(defs->nodes[i].key, name)) return i;
    return -1;
}
static int MnChoiceIndex(const MnDefinitions* defs, int dialogue, const char* name) {
    if (dialogue < 0 || dialogue >= MN_DIALOGUES) return -1;
    const MnDialogue* d = &defs->dialogues[dialogue];
    for (int i = d->first_choice; i < d->first_choice + d->choice_count; ++i)
        if (!strcmp(defs->choices[i].key, name)) return i;
    return -1;
}
static void MnFreeDefinitions(MnDefinitions* defs) {
    if (!defs) return;
    free(defs->nodes);
    free(defs->choices);
    defs->nodes = NULL;
    defs->choices = NULL;
    defs->nodes_count = defs->choices_count = defs->nodes_room = defs->choices_room = 0;
}
// Diziye sifirli yeni oge icin yer: iki katina buyur. false: sinir ya da bellek (dizi oldugu gibi kalir).
static bool MnRoomFor(void** list, int count, int* room, int limit, size_t element) {
    if (count >= limit) return false;
    if (count < *room) return true;
    int next = *room ? *room * 2 : 64;
    if (next > limit) next = limit;
    void* grown = realloc(*list, (size_t)next * element);
    if (!grown) return false;
    memset((u8*)grown + (size_t)*room * element, 0, (size_t)(next - *room) * element);
    *list = grown;
    *room = next;
    return true;
}
static uint64_t MnStable(const char* dialogue, const char* node, const char* key) { // kalici kimlik: diyalog/dugum/anahtar
    return MnHash(key, MnHash("/", MnHash(node, MnHash("/", MnHash(dialogue, UINT64_C(14695981039346656037))))));
}
enum { MN_TEXT_BYTES = 256 * 1024 }; // bir diyalog dosyasi (editorun metin tamponu kadar)
static bool MnSeconds(const char* text, int* ms) { // 1..600 saniye, en cok bir ondalik
    int whole = 0, tenth = 0, digits = 0;
    for (; *text >= '0' && *text <= '9' && digits < 4; ++text, ++digits) whole = whole * 10 + (*text - '0');
    if (!digits) return false;
    if (*text == '.') {
        if (text[1] < '0' || text[1] > '9') return false;
        tenth = text[1] - '0';
        text += 2;
    }
    *ms = whole * 1000 + tenth * 100;
    return !*text && *ms >= 1000 && *ms <= 600000;
}
static bool MnLoadDialogue(int asset, MnDefinitions* defs) {
    static char text[MN_TEXT_BYTES];
    if (!MnRead(asset, text, sizeof(text))) return false;
    bool header = false;
    int slot = -1, line = 0;
    MnDialogue* d = NULL;
    char* cursor = text;
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[10];
        int n = MnFields(row, c);
        if (n < 0) return MnError(line, "Too many columns");
        if (!c[0][0] || c[0][0] == '#') continue;
        if (!header) {
            if (n != 1 || strcmp(c[0], "MAG_DIALOGUE 1")) return MnError(line, "Expected MAG_DIALOGUE 1");
            header = true;
            continue;
        }
        if (!strcmp(c[0], "id") && n == 2 && !d) {
            if (!MnRange(c[1], 0, MN_DIALOGUES - 1, &slot) || defs->dialogues[slot].defined)
                return MnError(line, "Duplicate/invalid dialogue slot (id|0..511, unique)");
            d = &defs->dialogues[slot];
            d->defined = true;
            d->character = -1;
            d->first_node = defs->nodes_count;
            d->first_choice = defs->choices_count;
            MnCopy(d->key, sizeof(d->key), mag_project.entries[asset].id);
            continue;
        }
        if (!d) return MnError(line, "Dialogue id must be first");
        if (!strcmp(c[0], "speaker") && n == 2) {
            if (MnReference(c[1], MAG_CONTENT_CHARACTER) < 0 || !MnCopy(d->speaker, sizeof(d->speaker), c[1]))
                return MnError(line, "Invalid character reference");
        } else if (!strcmp(c[0], "script") && n == 2) {
            if (MnReference(c[1], MAG_CONTENT_SCRIPT) < 0 || !MnCopy(d->script, sizeof(d->script), c[1]))
                return MnError(line, "Invalid script reference");
        } else if (!strcmp(c[0], "entry") && n == 2) {
            if (!MnKey(c[1]) || !MnCopy(d->entry, sizeof(d->entry), c[1])) return MnError(line, "Invalid entry key");
        } else if (!strcmp(c[0], "node") && n == 4) {
            if (!MnKey(c[1]) || MnNodeIndex(defs, slot, c[1]) >= 0) return MnError(line, "Invalid or duplicate node key");
            if (!MnRoomFor((void**)&defs->nodes, defs->nodes_count, &defs->nodes_room, MN_NODES, sizeof(MnNode)))
                return MnError(line, "Too many dialogue nodes (8192 in the whole game)");
            MnNode* node = &defs->nodes[defs->nodes_count++];
            ++d->node_count;
            node->dialogue = slot;
            node->line = line;
            node->character = -1; // metinsiz dugum: etkiler ve kosul dali (25.6a)
            if (!MnCopy(node->key, sizeof(node->key), c[1]) || !MnCopy(node->next, sizeof(node->next), c[2]) ||
                !MnCopy(node->text, sizeof(node->text), c[3]))
                return MnError(line, "Node text/key capacity");
        } else if (!strcmp(c[0], "choice") && n == 9) {
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || !MnKey(c[2]) || MnChoiceIndex(defs, slot, c[2]) >= 0)
                return MnError(line, "Unknown node or duplicate choice key");
            if (!MnRoomFor((void**)&defs->choices, defs->choices_count, &defs->choices_room, MN_CHOICES, sizeof(MnChoice)))
                return MnError(line, "Too many dialogue choices (4096 in the whole game)");
            MnChoice* choice = &defs->choices[defs->choices_count++];
            ++d->choice_count;
            choice->node = node;
            choice->line = line;
            if (!MnCopy(choice->key, sizeof(choice->key), c[2]) || !MnCopy(choice->text, MN_CHOICE_TEXT, c[3]) ||
                !MnCopy(choice->next, sizeof(choice->next), c[4]))
                return MnError(line, "Choice text: at most 300 bytes");
            if (!c[3][0] && defs->nodes[node].text[0])
                return MnError(line, "Choice text is required; only a node without text branches silently");
            if (strcmp(c[5], "once") && strcmp(c[5], "repeat")) return MnError(line, "Choice policy: once/repeat");
            if (strcmp(c[6], "hide") && strcmp(c[6], "show")) return MnError(line, "Choice visibility: hide/show");
            if (strcmp(c[7], "all") && strcmp(c[7], "any")) return MnError(line, "Choice condition mode: all/any");
            if (strcmp(c[8], "required")) return MnError(line, "Choice must be explicitly required");
            choice->once = !strcmp(c[5], "once");
            choice->hidden = !strcmp(c[6], "hide");
            choice->any = !strcmp(c[7], "any");
            choice->stable = MnStable(d->key, defs->nodes[node].key, choice->key);
            if (!choice->stable) return MnError(line, "Reserved choice hash");
        } else if (!strcmp(c[0], "alt") && n == 6) { // Eksikler 7: akilli cevap (alt|dugum|anahtar|once/repeat|all/any|metin)
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || !MnKey(c[2]) || MnChoiceIndex(defs, slot, c[2]) >= 0)
                return MnError(line, "Unknown node or duplicate reply key");
            if ((strcmp(c[3], "once") && strcmp(c[3], "repeat")) || (strcmp(c[4], "all") && strcmp(c[4], "any")))
                return MnError(line, "Reply: alt|node|key|once/repeat|all/any|text");
            if (!MnRoomFor((void**)&defs->choices, defs->choices_count, &defs->choices_room, MN_CHOICES, sizeof(MnChoice)))
                return MnError(line, "Too many dialogue choices (4096 in the whole game)");
            MnChoice* reply = &defs->choices[defs->choices_count++];
            ++d->choice_count;
            reply->node = node;
            reply->line = line;
            reply->alt = true;
            reply->once = !strcmp(c[3], "once");
            reply->any = !strcmp(c[4], "any");
            strcpy_s(reply->next, sizeof(reply->next), "end"); // kullanilmaz: dugumun yolu gecerlidir
            if (!c[5][0] || !MnCopy(reply->key, sizeof(reply->key), c[2]) || !MnCopy(reply->text, sizeof(reply->text), c[5]))
                return MnError(line, "Reply text missing or too long");
            reply->stable = MnStable(d->key, defs->nodes[node].key, reply->key);
            if (!reply->stable) return MnError(line, "Reserved choice hash");
        } else if (!strcmp(c[0], "pick") && n == 3) { // metinsiz dugumde dal secimi: first (sirayla) | best (en ozel)
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || (strcmp(c[2], "best") && strcmp(c[2], "first"))) return MnError(line, "pick|node|first or best");
            defs->nodes[node].best = !strcmp(c[2], "best");
        } else if (!strcmp(c[0], "picture") && n == 3) { // yakindan bakilan resim
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || MnReference(c[2], MAG_CONTENT_IMAGE) < 0 ||
                !MnCopy(defs->nodes[node].image, sizeof(defs->nodes[node].image), c[2]))
                return MnError(line, "picture|node|@image.x after its node");
        } else if (!strcmp(c[0], "time") && (n == 3 || n == 4)) { // sureli secenek (Eksikler 18)
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || !MnSeconds(c[2], &defs->nodes[node].time_ms) ||
                !MnCopy(defs->nodes[node].time_to, sizeof(defs->nodes[node].time_to), n == 4 ? c[3] : ""))
                return MnError(line, "time|node|seconds (1..600, e.g. 4.5)|choice key or empty, after its node");
        } else if (!strcmp(c[0], "voice") && (n == 3 || n == 4)) { // satirin sesi
            int node = MnNodeIndex(defs, slot, c[1]), reply = n == 4 ? MnChoiceIndex(defs, slot, c[3]) : -1;
            if (node < 0 || MnReference(c[2], MAG_CONTENT_SOUND) < 0 ||
                (n == 4 && (reply < 0 || !defs->choices[reply].alt || defs->choices[reply].node != node)))
                return MnError(line, "voice|node|@sound.x or voice|node|@sound.x|reply key, after its node and reply");
            if (!MnCopy(reply >= 0 ? defs->choices[reply].voice : defs->nodes[node].voice, 64, c[2]))
                return MnError(line, "voice: sound id is too long");
        } else if ((!strcmp(c[0], "condition") && n == 6) || (!strcmp(c[0], "effect") && n == 5)) {
            int index = MnChoiceIndex(defs, slot, c[1]);
            if (index < 0) return MnError(line, "Declare choice before its rules/effects");
            MnChoice* choice = &defs->choices[index];
            if (n == 6) {
                if (choice->rules == MN_RULES || !MnParseRule(c + 2, &choice->rule[choice->rules], line))
                    return MnError(line, "Invalid condition or capacity 8");
                ++choice->rules;
            } else {
                if (choice->effects == MN_EFFECTS || !MnParseEffect(c + 2, &choice->effect[choice->effects], line))
                    return MnError(line, "Invalid effect or capacity 8");
                ++choice->effects;
            }
        } else if (!strcmp(c[0], "who") && n == 3) { // 25.6a: dugumun konusani
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0 || MnReference(c[2], MAG_CONTENT_CHARACTER) < 0 ||
                !MnCopy(defs->nodes[node].who, sizeof(defs->nodes[node].who), c[2]))
                return MnError(line, "who|node|@character.x after its node");
        } else if (!strcmp(c[0], "do") && n == 5) { // 25.6a: dugume girince etki
            int node = MnNodeIndex(defs, slot, c[1]);
            if (node < 0) return MnError(line, "Declare node before its do rows");
            MnNode* k = &defs->nodes[node];
            if (k->effects == MN_EFFECTS || !MnParseEffect(c + 2, &k->effect[k->effects], line))
                return MnError(line, "Invalid node effect or capacity 8");
            ++k->effects;
        } else
            return MnError(line, "Invalid dialogue row");
    }
    return header && d && d->speaker[0] && d->entry[0] ? true : MnError(line, "Dialogue needs id/speaker/entry");
}
// Diyalogun 'after' etkileri bagli betikte parametresiz void olay ister.
static bool MnCheckAfter(const MlProgram* program, const MnEffect* effect) {
    if (effect->kind != MN_AFTER) return true;
    int fn = MlFind(program, effect->event);
    return (fn >= 0 && program->functions[fn].sig.type == ML_VOID && !program->functions[fn].sig.argc) ||
           MnError(effect->line, "after requires associated void() script event");
}
static bool MnReadDefinitions(MnDefinitions* defs, MlProgram** program, char** source);
// Basarisizsa defs'in dizileri birakilir; basariliysa cagiran MnFreeDefinitions ile birakir.
static bool MnLoadDefinitions(MnDefinitions* defs) {
    MlProgram* program = NULL; // diyaloglarin bagli betigi: ayni betik bir kez derlenir
    char* source = NULL;
    memset(defs, 0, sizeof(*defs));
    bool ok = MnReadDefinitions(defs, &program, &source);
    mn_reading = NULL;
    free(program);
    free(source);
    if (!ok) MnFreeDefinitions(defs);
    return ok;
}
static bool MnReadDefinitions(MnDefinitions* defs, MlProgram** program, char** source) {
    char compiled[64] = "";
    uint64_t source_hash = 0;
    mag_narrative_error[0] = 0;
    defs->fingerprint = UINT64_C(14695981039346656037);
    for (int a = 0; a < mag_project.count; ++a) {
        MagContent* asset = &mag_project.entries[a];
        if (asset->type < MAG_CONTENT_CHARACTER || asset->type > MAG_CONTENT_DIALOGUE) continue;
        static char text[MN_TEXT_BYTES];
        mn_reading = asset->id;
        if (!MnRead(a, text, sizeof(text))) return false;
        defs->fingerprint = MnHash(text, MnHash(asset->id, defs->fingerprint));
        if (asset->type == MAG_CONTENT_QUEST) {
            MnQuest quest;
            int slot;
            if (!MnLoadQuest(a, &quest, &slot, 0)) return false;
            if (slot >= 0) {
                if (defs->quests[slot].defined) return MnError(0, "Duplicate quest slot");
                defs->quests[slot] = quest;
            }
        } else if (asset->type == MAG_CONTENT_CHARACTER) {
            if (defs->characters_count == MN_CHARACTERS) return MnError(0, "Too many characters (64)");
            MnCharacter* ch = &defs->characters[defs->characters_count++];
            if (!MnParseCharacter(text, ch)) return false;
            for (int i = 0; i < ch->portraits; ++i)
                if (MnReference(ch->portrait[i].image, MAG_CONTENT_IMAGE) < 0)
                    return MnError(0, "Portrait image must be a project image (@image.x)");
            if (ch->font[0] && strcmp(ch->font, "pixel") && MnReference(ch->font, MAG_CONTENT_FONT) < 0)
                return MnError(0, "Character font must be a project font (@font.x) or pixel");
            const MnTalkStyle* look = &ch->look;
            if ((look->box[0] && MnReference(look->box, MAG_CONTENT_IMAGE) < 0) ||
                (look->plate[0] && MnReference(look->plate, MAG_CONTENT_IMAGE) < 0) ||
                (look->theme[0] && MnReference(look->theme, MAG_CONTENT_SOUND) < 0) ||
                (look->voice[0] && MnReference(look->voice, MAG_CONTENT_SOUND) < 0))
                return MnError(0, "Character look: box/plate must be project images, theme/voice project sounds");
            MnCopy(ch->key, sizeof(ch->key), asset->id);
        }
    }
    for (int a = 0; a < mag_project.count; ++a) {
        if (mag_project.entries[a].type != MAG_CONTENT_DIALOGUE) continue;
        mn_reading = mag_project.entries[a].id;
        if (!MnLoadDialogue(a, defs)) return false;
    }
    for (int i = 0; i < MN_DIALOGUES; ++i)
        if (defs->dialogues[i].defined) {
            MnDialogue* d = &defs->dialogues[i];
            mn_reading = d->key;
            if (MnNodeIndex(defs, i, d->entry) < 0) return MnError(0, "Dialogue entry does not exist");
            for (int k = 0; k < defs->characters_count; ++k)
                if (!strcmp(d->speaker + 1, defs->characters[k].key)) d->character = k;
            if (d->character < 0) return MnError(0, "Speaker does not exist");
            const int node_end = d->first_node + d->node_count, choice_end = d->first_choice + d->choice_count;
            for (int k = d->first_node; k < node_end; ++k)
                if (defs->nodes[k].who[0]) {
                    MnNode* node = &defs->nodes[k];
                    for (int c = 0; c < defs->characters_count; ++c)
                        if (!strcmp(node->who + 1, defs->characters[c].key)) node->character = c;
                    if (node->character < 0) return MnError(node->line, "Node speaker does not exist");
                }
            static MnLayout check; // isaretler: duygu konusanin portrelerinde olmali; secenek metni oyuncunundur
            for (int k = d->first_node; k < node_end; ++k)
                if (!MnLayoutText(MagExpand(defs->nodes[k].text),
                                  &defs->characters[defs->nodes[k].character >= 0 ? defs->nodes[k].character : d->character], 0,
                                  0, &check))
                    return MnError(defs->nodes[k].line, check.error);
            for (int k = d->first_choice; k < choice_end; ++k) {
                const MnNode* owner = &defs->nodes[defs->choices[k].node];
                const MnCharacter* who = // akilli cevabi dugumun konusani soyler
                    defs->choices[k].alt ? &defs->characters[owner->character >= 0 ? owner->character : d->character] : NULL;
                if (!MnLayoutText(MagExpand(defs->choices[k].text), who, 0, 0, &check))
                    return MnError(defs->choices[k].line, check.error);
            }
            if (d->script[0]) {
                if (strcmp(compiled, d->script)) {
                    if (!*source) *source = malloc(ML_SOURCE_BYTES);
                    if (!*program) *program = malloc(sizeof(**program));
                    if (!*source || !*program) return MnError(0, "Definition allocation failed");
                    if (!MnRead(MnReference(d->script, MAG_CONTENT_SCRIPT), *source, ML_SOURCE_BYTES)) return false;
                    MlError error = {0};
                    MlHost host = MagScriptHostInfo();
                    if (!MlCompile(*program, *source, &host, &error)) {
                        char why[200];
                        sprintf_s(why, sizeof(why), "Dialogue script does not compile: %.60s line %d: %.100s",
                                  error.file[0] ? error.file : d->script, error.line, error.text);
                        return MnError(0, why);
                    }
                    source_hash = MnHash(*source, UINT64_C(14695981039346656037));
                    strcpy_s(compiled, sizeof(compiled), d->script);
                }
                d->script_fingerprint = (*program)->fingerprint; // include acilmis metin: calisan programla ayni hesap
                defs->fingerprint = (defs->fingerprint ^ source_hash) * UINT64_C(1099511628211);
                for (int c = d->first_choice; c < choice_end; ++c)
                    for (int e = 0; e < defs->choices[c].effects; ++e)
                        if (!MnCheckAfter(*program, &defs->choices[c].effect[e])) return false;
                for (int k = d->first_node; k < node_end; ++k)
                    for (int e = 0; e < defs->nodes[k].effects; ++e)
                        if (!MnCheckAfter(*program, &defs->nodes[k].effect[e])) return false;
            }
        }
    for (int i = 0; i < defs->nodes_count; ++i) {
        MnNode* n = &defs->nodes[i];
        mn_reading = defs->dialogues[n->dialogue].key;
        if (strcmp(n->next, "end") && MnNodeIndex(defs, n->dialogue, n->next) < 0 && MnJumpTarget(defs, n->next) < 0)
            return MnError(n->line, "Node next target does not exist");
        if (n->time_to[0]) {
            const int to = MnChoiceIndex(defs, n->dialogue, n->time_to);
            if (to < 0 || defs->choices[to].node != i || defs->choices[to].alt)
                return MnError(n->line, "time: the choice taken when time runs out must be a choice of this node");
        }
        for (int k = 0; k < n->effects; ++k) {
            MnEffect* e = &n->effect[k];
            if (e->kind == MN_AFTER && !defs->dialogues[n->dialogue].script[0])
                return MnError(e->line, "after requires associated script");
            if (e->kind >= MN_START && e->kind <= MN_FAIL && !defs->quests[e->id].defined)
                return MnError(e->line, "Effect references undefined quest");
        }
    }
    for (int i = 0; i < defs->choices_count; ++i) {
        MnChoice* c = &defs->choices[i];
        int dialogue = defs->nodes[c->node].dialogue;
        mn_reading = defs->dialogues[dialogue].key;
        for (int j = 0; j < i; ++j)
            if (defs->choices[j].stable == c->stable) return MnError(c->line, "Choice stable ID collision");
        if (strcmp(c->next, "end") && MnNodeIndex(defs, dialogue, c->next) < 0 && MnJumpTarget(defs, c->next) < 0)
            return MnError(c->line, "Choice target does not exist");
        for (int k = 0; k < c->rules; ++k)
            if ((c->rule[k].kind == MN_QUEST_STATUS || c->rule[k].kind == MN_QUEST_STEP) && !defs->quests[c->rule[k].id].defined)
                return MnError(c->rule[k].line, "Condition references undefined quest");
        for (int k = 0; k < c->effects; ++k) {
            MnEffect* e = &c->effect[k];
            if (e->kind == MN_AFTER && !defs->dialogues[dialogue].script[0])
                return MnError(e->line, "after requires associated script");
            if (e->kind >= MN_START && e->kind <= MN_FAIL && !defs->quests[e->id].defined)
                return MnError(e->line, "Effect references undefined quest");
        }
    }
    return true;
}
