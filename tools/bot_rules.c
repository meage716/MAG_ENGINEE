// Test kurallari (Eksikler 13, 28.6 Test Intent): "oyunda su her zaman boyle olmali" diye yazilan niyetler. Dosya
// <proje>/tests/rules.mag; oyuna ve pakete girmez, oyunu degistirmez. Botlar ve editorun onizlemesi her adimdan sonra denetler.
//   rule|kimlik|on|error|always|ROOM.room.depo|GAME.jale_teslim|GAME.hile|0|Jale teslim olmadan depodan çıkılmaz
//        kimlik acik onem  tur    ne zaman       beklenen          istisna  sure  baslik       (bos alan: -)
// Turler: always "ne zaman" tutarken beklenen tutmali; enter/leave odaya girince/cikinca (ne zaman: ROOM.room.x) beklenen tutmali;
// never beklenen hic tutmamali; once beklenen en cok bir kez baslamali; keep beklenen bir kez tutunca bozulmamali;
// within "ne zaman" tutunca sure (sn) icinde beklenen tutmali; reach beklenen en az bir oynanista tutmali (deneme sonunda bakilir).
// Kosullar screens.c MagScreenCond dilinde. Istisna tutarken kural sorulmaz.
enum {
    BOT_RULE_ALWAYS,
    BOT_RULE_ENTER,
    BOT_RULE_LEAVE,
    BOT_RULE_NEVER,
    BOT_RULE_ONCE,
    BOT_RULE_KEEP,
    BOT_RULE_WITHIN,
    BOT_RULE_REACH,
    BOT_RULE_KINDS
};
static const char* const bot_rule_words[BOT_RULE_KINDS] = {"always", "enter", "leave",  "never",
                                                           "once",   "keep",  "within", "reach"};
enum { BOT_RULE_LIMIT = 128 };
typedef struct {
    char id[32], when[64], expect[64], except[64], title[120];
    int kind, seconds, line;
    bool on, warning;
} BotRule;
typedef struct { // bir oynanisin izledigi
    bool was[BOT_RULE_LIMIT], armed[BOT_RULE_LIMIT], done[BOT_RULE_LIMIT], ready;
    int count[BOT_RULE_LIMIT], since[BOT_RULE_LIMIT];
    char at[BOT_RULE_LIMIT]; // reach: bu oynanista tuttu
} BotRuleRun;
static BotRule bot_rules[BOT_RULE_LIMIT];
static int bot_rule_count;
static BotRuleRun bot_rule_run;
static bool BotRuleCondOk(const char* s) {
    return !s[0] || MagScreenCond(s, NULL);
}
static bool BotRuleTrue(const char* s, bool empty) {
    bool v = false;
    return !s[0] ? empty : MagScreenCond(s, &v) && v;
}
// Bir satiri okur. Donus: 1 kural, 0 kural satiri degil, -1 bozuk (error yazilir).
static int BotRuleParse(const char* line, BotRule* out, char* error, size_t cap) {
    if (strncmp(line, "rule|", 5)) return 0;
    char part[10][128];
    int n = 0;
    for (const char* p = line + 5; n < 9; ++n) {
        const char* bar = n < 8 ? strchr(p, '|') : NULL;
        size_t len = bar ? (size_t)(bar - p) : strcspn(p, "\r\n");
        if (len > 127) len = 127;
        memcpy(part[n], p, len);
        part[n][len] = 0;
        if (n < 8 && !strcmp(part[n], "-")) part[n][0] = 0;
        if (!bar) {
            ++n;
            break;
        }
        p = bar + 1;
    }
    memset(out, 0, sizeof(*out));
    if (n != 9 || !part[0][0] || strlen(part[0]) > 31) {
        snprintf(error, cap, "kural satiri eksik (rule|kimlik|on|error|tur|ne zaman|beklenen|istisna|sure|baslik)");
        return -1;
    }
    strcpy_s(out->id, sizeof(out->id), part[0]);
    out->on = !strcmp(part[1], "on");
    out->warning = !strcmp(part[2], "warning");
    out->kind = -1;
    for (int k = 0; k < BOT_RULE_KINDS; ++k)
        if (!strcmp(part[3], bot_rule_words[k])) out->kind = k;
    if (out->kind < 0 || strlen(part[4]) > 63 || strlen(part[5]) > 63 || strlen(part[6]) > 63) {
        snprintf(error, cap, "kuralin turu ya da kosulu bozuk: %.40s", part[3]);
        return -1;
    }
    strcpy_s(out->when, sizeof(out->when), part[4]);
    strcpy_s(out->expect, sizeof(out->expect), part[5]);
    strcpy_s(out->except, sizeof(out->except), part[6]);
    out->seconds = atoi(part[7]);
    strncpy_s(out->title, sizeof(out->title), part[8], _TRUNCATE);
    if (!BotRuleCondOk(out->when) || !BotRuleCondOk(out->expect) || !BotRuleCondOk(out->except)) {
        snprintf(error, cap, "kuralin kosulu okunamadi: %.40s", out->title[0] ? out->title : out->id);
        return -1;
    }
    return 1;
}
static void BotRulesRead(const char* text) { // bozuk satir atlanir (editor yazarken denetler)
    bot_rule_count = 0;
    char error[160];
    int line = 1;
    for (const char* p = text; p && *p && bot_rule_count < BOT_RULE_LIMIT; ++line) {
        if (BotRuleParse(p, &bot_rules[bot_rule_count], error, sizeof(error)) == 1) bot_rules[bot_rule_count++].line = line;
        p = strchr(p, '\n');
        if (p) ++p;
    }
}
static void BotRulesStart(void) {
    memset(&bot_rule_run, 0, sizeof(bot_rule_run));
} // yeni oynanis ya da zamanda atlama
// Bir adimdan sonra. Donus: bu adimda bozulan ilk kural (yoksa -1); her kural oynanis basina bir kez bildirilir.
// Tur basina "ready": ilk adimda yalniz bugunku hal alinir (geri sarinca da), degisim sonraki adimdan sayilir.
static int BotRulesStep(void) {
    int broken = -1;
    for (int i = 0; i < bot_rule_count; ++i) {
        const BotRule* r = &bot_rules[i];
        BotRuleRun* s = &bot_rule_run;
        if (!r->on || s->done[i]) continue;
        bool bad = false;
        const bool free = r->except[0] && BotRuleTrue(r->except, false);
        if (r->kind == BOT_RULE_ENTER || r->kind == BOT_RULE_LEAVE) {
            const bool in = BotRuleTrue(r->when, false);
            if (s->ready && in != s->was[i] && in == (r->kind == BOT_RULE_ENTER)) bad = !free && !BotRuleTrue(r->expect, true);
            s->was[i] = in;
        } else if (r->kind == BOT_RULE_ALWAYS) {
            bad = !free && BotRuleTrue(r->when, true) && !BotRuleTrue(r->expect, true);
        } else if (r->kind == BOT_RULE_NEVER) {
            bad = !free && BotRuleTrue(r->expect, false) && BotRuleTrue(r->when, true);
        } else if (r->kind == BOT_RULE_ONCE || r->kind == BOT_RULE_KEEP) {
            const bool now = BotRuleTrue(r->expect, false);
            if (r->kind == BOT_RULE_KEEP)
                bad = s->ready && s->was[i] && !now && !free;
            else if (now && !s->was[i] && !free)
                bad = ++s->count[i] > 1;
            s->was[i] = now;
        } else if (r->kind == BOT_RULE_WITHIN) {
            if (BotRuleTrue(r->expect, false))
                s->armed[i] = false;
            else if (!s->armed[i] && !free && BotRuleTrue(r->when, false) && !s->was[i])
                s->armed[i] = true, s->since[i] = 0;
            s->was[i] = BotRuleTrue(r->when, false);
            if (s->armed[i] && ++s->since[i] > r->seconds * 60) bad = !free;
        } else if (r->kind == BOT_RULE_REACH) {
            if (BotRuleTrue(r->expect, false)) s->at[i] = 1, s->done[i] = true;
        }
        if (bad) {
            s->done[i] = true;
            if (broken < 0) broken = i;
        }
    }
    bot_rule_run.ready = true;
    return broken;
}
