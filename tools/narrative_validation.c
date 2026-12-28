// Offline tools only. Each run restores the live state; no asynchronous service may be active.
enum { MN_SC_COMMANDS = 256, MN_SC_RULES = 32, MN_SC_STEPS = 3600 };
enum { MN_SC_TALK, MN_SC_CHOOSE, MN_SC_CLOSE, MN_SC_STEP, MN_SC_SET, MN_SC_GIVE, MN_SC_EXPECT, MN_SC_ALWAYS, MN_SC_BLOCKED };
typedef struct {
    int op, line, id;
    i64 amount;
    char key[48];
    MnRule rule;
} MnCommand;
typedef struct {
    MnCommand commands[MN_SC_COMMANDS];
    int count;
} MnScenario;
// line: ihlal edilen degismezin (ya da reddedilen komutun) satiri; command: degismezi ilk bozan komutun satiri (0: baslangicta).
typedef struct {
    int status, line, command;
    uint64_t tick;
    char message[512];
} MnResult;
static bool MnParseScenario(char* text, MnScenario* scenario) {
    memset(scenario, 0, sizeof(*scenario));
    bool header = false;
    int line = 0, steps = 0, rules = 0;
    char* cursor = text;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0)) return MnError(0, "Scenario must be UTF-8");
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* c[10];
        int n = MnFields(row, c);
        if (n < 0) return MnError(line, "Too many scenario columns");
        if (!c[0][0] || c[0][0] == '#') continue;
        if (!header) {
            if (n != 1 || strcmp(c[0], "MAG_SCENARIO 1")) return MnError(line, "Expected MAG_SCENARIO 1");
            header = true;
            continue;
        }
        if (scenario->count == MN_SC_COMMANDS) return MnError(line, "Scenario command capacity 256");
        MnCommand* cmd = &scenario->commands[scenario->count++];
        cmd->line = line;
        if (n == 2 && !strcmp(c[0], "talk") && MnRange(c[1], 0, MN_DIALOGUES - 1, &cmd->id))
            cmd->op = MN_SC_TALK;
        else if (n == 2 && (!strcmp(c[0], "choose") || !strcmp(c[0], "blocked")) && MnKey(c[1])) {
            cmd->op = !strcmp(c[0], "choose") ? MN_SC_CHOOSE : MN_SC_BLOCKED;
            MnCopy(cmd->key, sizeof(cmd->key), c[1]);
        } else if (n == 1 && !strcmp(c[0], "close"))
            cmd->op = MN_SC_CLOSE;
        else if (n == 2 && !strcmp(c[0], "step") && MnInteger(c[1], &cmd->amount) && cmd->amount >= 1 &&
                 cmd->amount <= MN_SC_STEPS) {
            cmd->op = MN_SC_STEP;
            steps += (int)cmd->amount;
            if (steps > MN_SC_STEPS) return MnError(line, "Scenario total step budget 3600");
        } else if (n == 3 && (!strcmp(c[0], "set") || !strcmp(c[0], "give")) &&
                   MnRange(c[1], 0, !strcmp(c[0], "set") ? MAG_STATE_LIMIT - 1 : MAG_ITEM_MAX_KINDS - 1, &cmd->id) &&
                   MnInteger(c[2], &cmd->amount)) {
            cmd->op = !strcmp(c[0], "set") ? MN_SC_SET : MN_SC_GIVE;
            if (cmd->op == MN_SC_GIVE && (cmd->amount < 1 || cmd->amount > 999)) return MnError(line, "give amount is 1..999");
        } else if (n == 5 && (!strcmp(c[0], "expect") || !strcmp(c[0], "always")) && MnParseRule(c + 1, &cmd->rule, line)) {
            cmd->op = !strcmp(c[0], "expect") ? MN_SC_EXPECT : MN_SC_ALWAYS;
            if (cmd->op == MN_SC_ALWAYS && ++rules > MN_SC_RULES) return MnError(line, "Scenario invariant capacity 32");
        } else
            return MnError(line, "Invalid scenario command");
    }
    return header && scenario->count ? true : MnError(line, "Empty scenario");
}
static bool MnAssertRule(MnRule rule, MnResult* result) {
    i64 actual = MnReadValue(rule.kind, rule.id);
    if (MnCompare(actual, rule.op, rule.expected)) return true;
    result->status = 1;
    result->line = rule.line;
    result->tick = Engine_Tick();
    sprintf_s(result->message, sizeof(result->message),
              "first assertion failure: kind %d slot %d actual %lld expected %lld (operator %d)", rule.kind, rule.id,
              (long long)actual, (long long)rule.expected, rule.op);
    return false;
}
static bool MnCheckInvariants(const MnRule* rules, int count, MnResult* result) {
    for (int i = 0; i < count; ++i)
        if (!MnAssertRule(rules[i], result)) return false;
    return true;
}
static bool MnUnpage(void) {
    for (int i = 0; i < 256 && TalkActive() && !TalkWaiting(); ++i)
        if (!TalkNext()) return false;
    return TalkWaiting();
}
static MnResult MnRunScenario(const MnScenario* scenario) {
    MnResult result = {0};
    if (SaveBusy() || mag_input || mag_script_running || !mag_narrative.enabled) {
        result.status = 1;
        strcpy_s(result.message, sizeof(result.message), "Scenario requires idle initialized narrative runtime");
        return result;
    }
    u8* backup = malloc(MagSnapshotSize());
    if (!backup) {
        result.status = 1;
        return result;
    }
    MagSnapshotCopy(backup, false);
    unsigned int serial = mag_object_serial;
    int image_count = mag_image_count;
    bool old_skip = MagHistorySkip(true), old_save = mag_save_replaying;
    mag_save_replaying = true;
    MnRule rules[MN_SC_RULES];
    int rule_count = 0;
    // Invariants are declarations: they apply from the initial state onward.
    for (int i = 0; i < scenario->count; ++i)
        if (scenario->commands[i].op == MN_SC_ALWAYS) rules[rule_count++] = scenario->commands[i].rule;
    bool ok = MnCheckInvariants(rules, rule_count, &result);
    for (int i = 0; i < scenario->count && ok; ++i) {
        const MnCommand* c = &scenario->commands[i];
        bool action = true;
        result.line = c->line;
        switch (c->op) {
        case MN_SC_TALK: action = Talk(c->id); break;
        case MN_SC_CHOOSE: action = MnUnpage() && Choose(c->key); break;
        case MN_SC_BLOCKED: action = MnUnpage() && MnCurrentChoice(c->key) >= 0 && !ChoiceAvailable(c->key); break;
        case MN_SC_CLOSE:
            for (int n = 0; n < 256 && TalkActive() && !TalkWaiting(); ++n)
                if (!TalkNext()) break;
            if (TalkActive()) {
                result.status = 2;
                strcpy_s(result.message, sizeof(result.message), "WAIT: required choice missing; no choice invented");
                action = false;
            }
            break;
        case MN_SC_SET: action = MagSetValue(c->id, c->amount); break;
        case MN_SC_GIVE:
            for (i64 n = 0; n < c->amount && action; ++n) action = MagTakeItem(c->id);
            break;
        case MN_SC_STEP:
            for (i64 n = 0; n < c->amount && action; ++n) {
                if (TalkActive()) {
                    result.status = 2;
                    strcpy_s(result.message, sizeof(result.message), "WAIT: dialogue input required");
                    action = false;
                    break;
                }
                action = Engine_Step(NULL);
                if (action && !MnCheckInvariants(rules, rule_count, &result)) {
                    ok = false;
                    result.command = c->line;
                    break;
                }
                if (MagScriptError()[0]) action = false;
            }
            break;
        case MN_SC_EXPECT: ok = MnAssertRule(c->rule, &result); break;
        case MN_SC_ALWAYS: break;
        }
        if (ok && !action) {
            ok = false;
            if (!result.status) {
                result.status = 1;
                sprintf_s(result.message, sizeof(result.message), "command rejected: %.220s %.220s", MagNarrativeError(),
                          MagScriptError());
            }
        }
        if (ok) {
            ok = MnCheckInvariants(rules, rule_count, &result);
            if (!ok) result.command = c->line;
        }
        if (!ok) result.tick = Engine_Tick();
        if (!ok && result.command) {
            size_t at = strlen(result.message);
            sprintf_s(result.message + at, sizeof(result.message) - at, " / first broken by command line %d", result.command);
        }
    }
    if (ok && TalkActive()) {
        result.status = 2;
        result.tick = Engine_Tick();
        strcpy_s(result.message, sizeof(result.message), "WAIT: scenario ends with unfinished dialogue");
    }
    if (ok && !result.status) {
        result.tick = Engine_Tick();
        strcpy_s(result.message, sizeof(result.message), "PASS: recorded scenario only; other paths unverified");
    }
    MagDiscardNewImages(image_count);
    MagSnapshotCopy(backup, true);
    free(backup);
    mag_object_serial = serial;
    mag_narrative_context[0] = 0;
    mag_narrative_source_line = 0;
    mag_save_replaying = old_save;
    MagHistorySkip(old_skip);
    return result;
}
static bool MnRehearse(FILE* output, int max_steps) {
    if (max_steps < 0 || max_steps > 600 || !TalkWaiting() || SaveBusy() || mag_input || mag_script_running) return false;
    size_t bytes = MagSnapshotSize();
    u8* backup = malloc(bytes);
    if (!backup) return false;
    MagSnapshotCopy(backup, false);
    unsigned int serial = mag_object_serial;
    int image_count = mag_image_count;
    static MnState original;
    static MagGameState values;
    original = mag_narrative;
    values = mag_game_state;
    static int items[MAG_ITEM_MAX_KINDS];
    memcpy(items, mag_item_amounts, (size_t)MAG_ITEM_LIMIT * sizeof(int));
    bool old_skip = MagHistorySkip(true), old_save = mag_save_replaying;
    mag_save_replaying = true;
    fprintf(output, "CHOICE REHEARSAL / immediate choices / horizon %d steps / backup %zu bytes\n", max_steps, bytes);
    for (int i = 0; i < mag_narrative_def.choices_count; ++i) {
        const MnChoice* c = &mag_narrative_def.choices[i];
        if (c->node != original.node || c->alt) continue;
        MagSnapshotCopy(backup, true);
        mag_object_serial = serial;
        fprintf(output, "\n%s: ", c->key);
        if (!ChoiceAvailable(c->key)) {
            fprintf(output, "BLOCKED %s\n", ChoiceWhy(c->key));
            continue;
        }
        if (!Choose(c->key)) {
            fprintf(output, "FAILED %s\n", MagNarrativeError());
            continue;
        }
        int ticks = 0, pages = 0;
        while (ticks < max_steps && !TalkWaiting() && pages < 256) {
            if (TalkActive()) {
                ++pages;
                TalkNext();
            } else {
                if (!Engine_Step(NULL) || MagScriptError()[0]) break;
                ++ticks;
            }
        }
        fprintf(output, "%s / %d steps / next node %s\n",
                MagScriptError()[0] ? "SCRIPT ERROR"
                : TalkWaiting()     ? "WAIT FOR NEXT CHOICE"
                : pages == 256      ? "PAGE BUDGET"
                                    : "HORIZON",
                ticks, TalkNode());
        for (int n = 0; n < MAG_STATE_LIMIT; ++n) {
            if (values.values[n] != MagValue(n))
                fprintf(output, "  value[%d] %lld -> %lld\n", n, (long long)values.values[n], (long long)MagValue(n));
            if (values.flags[n] != MagFlag(n)) fprintf(output, "  flag[%d] %d -> %d\n", n, values.flags[n], MagFlag(n));
        }
        for (int n = 0; n < MAG_ITEM_LIMIT; ++n)
            if (items[n] != ItemCount(n)) fprintf(output, "  item[%d] %d -> %d\n", n, items[n], ItemCount(n));
        for (int n = 0; n < MN_QUESTS; ++n) {
            if (memcmp(&original.quests[n], &mag_narrative.quests[n], sizeof(MnQuestState)))
                fprintf(output, "  quest[%d] state %d -> %d, step %d -> %d\n", n, original.quests[n].status,
                        mag_narrative.quests[n].status, original.quests[n].step, mag_narrative.quests[n].step);
        }
        MagDiscardNewImages(image_count);
    }
    MagSnapshotCopy(backup, true);
    free(backup);
    mag_object_serial = serial;
    mag_narrative_context[0] = 0;
    mag_narrative_source_line = 0;
    mag_save_replaying = old_save;
    MagHistorySkip(old_skip);
    fprintf(output, "\nLive state restored. Descendant choices were not explored.\n");
    return true;
}
