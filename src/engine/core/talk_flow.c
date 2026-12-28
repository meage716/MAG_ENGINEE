// Konusmanin akisi (Eksikler 18): gecmis penceresi, kendiliginden ilerleme (OPTION.auto), okunmus yaziyi hizli gecme
// (OPTION.skip), sureli secenek (diyalogda time| kaydi) ve satirin sesi (voice| kaydi). Butun hesaplar adim icinde ve
// kayitli girdiden yapilir: geri sarma, film seridi ve kayit ayni sonucu verir. Durum mag_flow (talk_flow.h).

// --- Gecmise yazma ve okunmus satirlar --------------------------------------------------------------------------------
static bool MagFlowBit(const u8* bits, int index) {
    return (bits[index / 8] >> (index % 8) & 1) != 0;
}
static MagTalkLine* MagFlowPush(int kind, int index) {
    MagTalkLine* l = &mag_flow.line[mag_flow.next];
    memset(l, 0, sizeof(*l));
    l->kind = kind;
    l->index = index;
    l->who = -1;
    mag_flow.next = (mag_flow.next + 1) % MAG_HISTORY;
    if (mag_flow.count < MAG_HISTORY) ++mag_flow.count;
    return l;
}
static void MagFlowVoiceStop(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & MAG_VOICE_LINE)) MAG_CLEAR(mag_audio.voices[i]);
}
static bool MagFlowVoicePlaying(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i)
        if (mag_audio.voices[i].file[0] && (mag_audio.voices[i].flags & MAG_VOICE_LINE)) return true;
    return false;
}
// Sesin [from, from+window) araligindaki ortalama genlik.
static int MagSoundWindow(const MagSoundAsset* a, uint64_t from, u32 window) {
    const short* s = (const short*)a->pcm;
    const uint64_t end = from + window < a->frames ? from + window : a->frames;
    uint64_t sum = 0;
    for (uint64_t i = from * a->channels; i < end * a->channels; ++i) sum += (uint64_t)abs(s[i]);
    return end > from ? (int)(sum / ((end - from) * a->channels)) : 0;
}
// Sesin bir yerindeki 50 ms'nin duzeyi, kendi en gur yerine gore 0..100; ornekler bellekte degilse (uzun OGG akar) -1.
static int MagSoundLevel(MagSoundAsset* a, uint64_t position) {
    const u32 window = a->rate / 20;
    if (!a->pcm || a->stream || !a->channels || !window) return -1;
    if (!a->loud) { // bir kez olculur
        a->loud = 1;
        for (uint64_t from = 0; from < a->frames; from += window) {
            const int level = MagSoundWindow(a, from, window);
            if (level > a->loud) a->loud = level;
        }
    }
    return position < a->frames ? MagSoundWindow(a, position / window * window, window) * 100 / a->loud : 0;
}
// Calan satir sesinin duzeyi: agiz buna gore acilir. -1: satir sesi yok ya da ornegi okunamiyor (agiz hece hizinda oynar).
static int MagFlowVoiceLevel(void) {
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* v = &mag_audio.voices[i];
        if (!v->file[0] || !(v->flags & MAG_VOICE_LINE)) continue;
        const int sound = MagFindSound(v->file);
        return sound < 0 ? -1 : MagSoundLevel(&mag_sounds[sound], v->position);
    }
    return -1;
}
// Satirin sesi: dile gore degisir (dil dosyasinda dialogue.x/dugum/voice <TAB> @sound.y).
static const char* MagFlowVoiceOf(int node, int alt) {
    const MnNode* n = &mag_narrative_def.nodes[node];
    const char* own = alt >= 0 ? mag_narrative_def.choices[alt].voice : n->voice;
    if (!own[0] && !mag_language[0]) return ""; // yalniz bir dilde seslendirilmis olabilir
    char id[128];
    sprintf_s(id, sizeof(id), "%s/%s/voice", mag_narrative_def.dialogues[n->dialogue].key,
              alt >= 0 ? mag_narrative_def.choices[alt].key : n->key);
    return MagTr(id, own);
}
static void MagFlowVoiceStart(int node, int alt) {
    MagFlowVoiceStop();
    const char* ref = MagFlowVoiceOf(node, alt);
    const int sound = ref[0] ? MagContentOrdinal(ref, MAG_CONTENT_SOUND) : -1;
    if (sound < 0 || sound >= MAG_SOUND_LIMIT || !mag_sound_bindings[sound][0]) return;
    MagVoice* v =
        MagStartVoice(mag_sound_bindings[sound], AUDIO_UI, false); // konusma oyunun saatini durdurur: arayuz grubu calar
    if (!v) return;
    v->flags = MAG_VOICE_LINE;
    v->gain = mag_options[OPTION_VOICE] * 10;
    v->pitch = 100;
}
static void MagFlowEnter(int node, int alt) {
    u8* bits = alt >= 0 ? mag_flow.read_reply : mag_flow.read;
    const int index = alt >= 0 ? alt : node;
    mag_flow.fresh = !MagFlowBit(bits, index);
    MagProfileRead(node, alt); // okunmus da olsa: kayit baska bilgisayardan gelmis olabilir
    bits[index / 8] |= (u8)(1u << (index % 8));
    mag_flow.wait_us = mag_flow.timer_us = 0;
    mag_flow.hold = 0;
    mag_flow.page = 0;
    MagTalkLine* l = MagFlowPush(MAG_LINE_NODE, node);
    l->alt = alt + 1;
    MagFlowVoiceStart(node, alt);
}
static void MagFlowChosen(int choice) {
    if (mag_narrative_def.choices[choice].text[0]) (void)MagFlowPush(MAG_LINE_CHOICE, choice);
}
static void MagFlowSaid(const char* text, int who) {
    if (!text || !text[0] || !strcmp(text, " ")) return;
    MagTalkLine* l = MagFlowPush(MAG_LINE_SAY, 0);
    l->who = who < 0 ? -1 : who;
    MagTextCut(l->text, sizeof(l->text), text);
}

// --- Gecmis penceresi (motor penceresi 'history') ---------------------------------------------------------------------
typedef struct {
    const char *name, *text;
    int kind;
} MagHistoryRow;
static MagHistoryRow MagHistoryRowOf(const MagTalkLine* l) {
    MagHistoryRow r = {"", "", l->kind};
    if (l->kind == MAG_LINE_NODE && l->index >= 0 && l->index < mag_narrative_def.nodes_count) {
        const MnNode* n = &mag_narrative_def.nodes[l->index];
        const int who = n->character >= 0 ? n->character : mag_narrative_def.dialogues[n->dialogue].character;
        r.text = l->alt > 0 && l->alt <= mag_narrative_def.choices_count ? MnChoiceText(l->alt - 1) : MnNodeOwnText(l->index);
        r.name = who >= 0 ? MnCharacterName(&mag_narrative_def.characters[who]) : "";
    } else if (l->kind == MAG_LINE_CHOICE && l->index >= 0 && l->index < mag_narrative_def.choices_count)
        r.text = MnChoiceText(l->index);
    else if (l->kind == MAG_LINE_SAY) {
        const MnCharacter* who = MagPresentWho(l->who);
        r.text = MagExpand(l->text);
        r.name = who ? MnCharacterName(who) : "";
    }
    return r;
}
static const MagTalkLine* MagHistoryAt(int index) { // 0 en eski
    return &mag_flow.line[(mag_flow.next - mag_flow.count + index + MAG_HISTORY) % MAG_HISTORY];
}
typedef struct {
    f32 x, y, w, h, top; // top: ilk satirin yeri
    int font, line, width, fit; // fit: gorunen satir sayisi
} MagHistoryBox;
static bool MagHistoryPlace(MagHistoryBox* b) {
    const f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    b->w = fminf(860, W - 40), b->h = H - 40, b->x = (W - b->w) * 0.5f, b->y = 20;
    const bool shown = MagWindowRect(MAG_WIN_HISTORY, &b->x, &b->y, &b->w, &b->h);
    b->font = MagWindowFont(MAG_WIN_HISTORY);
    b->line = MagFontLine(b->font) + 4;
    const f32 pad = mag_windows[MAG_WIN_HISTORY].pad > 0 ? (f32)mag_windows[MAG_WIN_HISTORY].pad : 24;
    b->top = b->y + pad + (f32)b->line + 10;
    b->width = (int)(b->w - 2 * pad - 14);
    if (b->width < 96) b->width = 96;
    b->fit = (int)((b->y + b->h - pad - (f32)b->line - 6 - b->top) / (f32)b->line);
    if (b->fit < 1) b->fit = 1;
    return shown;
}
static bool MagHistoryLayout(const MagHistoryRow* r, const MagHistoryBox* b, MnLayout* out) {
    return MnLayoutTextPx(r->text, NULL, b->font, b->width - (r->kind == MAG_LINE_CHOICE ? 18 : 0), 0, out);
}
// Bir kaydin tuttugu satir: ad, yazi ve alttaki bosluk.
static int MagHistoryLines(const MagHistoryRow* r, const MagHistoryBox* b) {
    static MnLayout layout;
    return (r->name[0] ? 1 : 0) + (MagHistoryLayout(r, b, &layout) && layout.lines > 0 ? layout.lines : 1) + 1;
}
static int MagHistoryMost(void) { // en cok kac satir yukari kaydirilir
    MagHistoryBox b;
    (void)MagHistoryPlace(&b);
    int total = 0;
    for (int i = 0; i < mag_flow.count; ++i) {
        const MagHistoryRow r = MagHistoryRowOf(MagHistoryAt(i));
        total += MagHistoryLines(&r, &b);
    }
    return total - 1 > b.fit ? total - 1 - b.fit : 0;
}
// Oyun ve UI rolundeki ornek ayni cizimi kullanir. row en eskiden yeniye; scroll alttan kac satir yukarida.
static void MagDrawHistoryView(const MagHistoryRow* row, int count, int scroll) {
    const int id = MAG_WIN_HISTORY;
    MagHistoryBox b;
    if (!MagHistoryPlace(&b)) return;
    MagUiHitAdd(2, id, -1, -1, b.x, b.y, b.w, b.h);
    if (!MagFrameFade(0.72f)) Rect(0, 0, (f32)mag_view_w, (f32)mag_view_h, MagWindowPart(id, MAG_INK_SHADE, 0x0C0F12));
    MagWindowPlate(id, b.x, b.y, b.w, b.h, 0x161C21);
    const u32 ink = MagWindowInk(id, 0xDDE2E5), accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent),
              dim = MagWindowPart(id, MAG_INK_DIM, 0x8E9AA1), chosen = MagWindowPart(id, MAG_INK_CHOSEN, 0xF2E6C8);
    const f32 pad = b.top - 10 - (f32)b.line - b.y, left = b.x + pad;
    MagWindowText(id, MSG_HISTORY, left, b.y + pad, accent, MagText(MSG_HISTORY));
    char keys[MAG_TEXT_CUSTOM_BYTES + 32];
    (void)snprintf(keys, sizeof(keys), MagText(MSG_HISTORY_KEYS),
                   MagKeyLabel(mag_flow_config.history_key >= 0 ? mag_flow_config.history_key : KEY_ESCAPE));
    MagWindowText(id, MSG_HISTORY_KEYS, left, b.y + b.h - pad - (f32)MagFontLine(MagFontCurrent()), dim, keys);
    if (!count) MagWindowText(id, MSG_HISTORY_EMPTY, left, b.top, dim, MagText(MSG_HISTORY_EMPTY));
    int total = 0;
    for (int i = 0; i < count; ++i) total += MagHistoryLines(&row[i], &b);
    if (total) --total; // en alttaki kaydin boslugu
    const int first = total > b.fit ? total - b.fit - scroll : 0; // ilk gorunen satir
    static MnLayout layout;
    int at = 0;
    for (int i = 0; i < count; ++i) {
        const MagHistoryRow* r = &row[i];
        const int lines = MagHistoryLines(r, &b);
        if (at + lines <= first || at >= first + b.fit) {
            at += lines;
            continue;
        }
        const bool pick = r->kind == MAG_LINE_CHOICE;
        int k = at;
        if (r->name[0]) {
            if (k >= first && k < first + b.fit)
                MagFontText(b.font, left, b.top + (f32)((k - first) * b.line), accent, r->name, 1.0f);
            ++k;
        }
        if (MagHistoryLayout(r, &b, &layout)) {
            for (int n = 0; n < layout.lines; ++n, ++k) {
                if (k < first || k >= first + b.fit) continue;
                const f32 y = b.top + (f32)((k - first) * b.line);
                if (pick && !n) MagFontText(b.font, left, y, accent, ">", 1.0f);
                (void)MagPresentDrawPage(&layout, b.font, b.line, r->text, n, n + 1, -1, 0, left + (pick ? 18.0f : 0), y,
                                         pick ? chosen : ink, 0, -1);
            }
        } else if (k >= first && k < first + b.fit) // kesilen yazida isaret yarim kaldi: duz yazilir
            MagFontText(b.font, left, b.top + (f32)((k - first) * b.line), ink, r->text, 1.0f);
        at += lines;
    }
    if (total > b.fit) { // kaydirma cubugu
        const f32 track = (f32)(b.fit * b.line), size = fmaxf(16, track * (f32)b.fit / (f32)total),
                  k = (f32)first / (f32)(total - b.fit);
        Rect(b.x + b.w - pad, b.top, 4, track, MagWindowPart(id, MAG_INK_SLOT, 0x2A333A));
        Rect(b.x + b.w - pad, b.top + (track - size) * k, 4, size, accent);
    }
}
static void MagFlowDraw(void) {
    if (!mag_flow.open) return;
    static MagHistoryRow rows[MAG_HISTORY];
    static char kept[MAG_HISTORY][2100]; // MagExpand donusu gecicidir
    for (int i = 0; i < mag_flow.count; ++i) {
        rows[i] = MagHistoryRowOf(MagHistoryAt(i));
        MagTextCut(kept[i], sizeof(kept[i]), rows[i].text);
        rows[i].text = kept[i];
    }
    MagDrawHistoryView(rows, mag_flow.count, mag_flow.scroll);
}
bool TalkHistory(void) {
    if (mag_flow.open || !mag_started) return false;
    mag_flow.open = 1;
    mag_flow.scroll = 0;
    return true;
}
// Acikken girdi onundadir. Kapatan tus ayni adimda alttaki ekrana ya da konusmaya gitmez (donus true).
static bool MagFlowKeys(void) {
    if (!mag_input) return mag_flow.open != 0;
    const int key = mag_flow_config.history_key;
    const bool pressed = key >= 0 && MagKeyPressed((MagKey)key);
    if (!mag_flow.open) {
        if (!pressed || !Talking() || MagScreenModal() || mag_narrative.why) return false;
        return TalkHistory();
    }
    if (pressed || MagBackPressed() || MagKeyPressed(KEY_E) || MagKeyPressed(KEY_SPACE) || MagKeyPressed(KEY_ENTER)) {
        mag_flow.open = mag_flow.hold = 0;
        return true;
    }
    MagHistoryBox b;
    (void)MagHistoryPlace(&b);
    int move =
        (MagKeyPressed(KEY_UP) || MagKeyPressed(KEY_W) ? 1 : 0) - (MagKeyPressed(KEY_DOWN) || MagKeyPressed(KEY_S) ? 1 : 0);
    const bool up = MagKeyDown(KEY_UP) || MagKeyDown(KEY_W), down = MagKeyDown(KEY_DOWN) || MagKeyDown(KEY_S);
    mag_flow.hold = up || down ? mag_flow.hold + 1 : 0; // basili tutunca akar
    if (mag_flow.hold > 18 && mag_flow.hold % 3 == 0) move = up ? 1 : -1;
    if (MagKeyPressed(KEY_LEFT)) move = b.fit - 1;
    if (MagKeyPressed(KEY_RIGHT)) move = 1 - b.fit;
    if (MagUIConsumeClick(0, 0, (f32)mag_view_w, (f32)mag_view_h)) { // ust yari yukari, alt yari asagi, disari kapatir
        const f32 x = mag_input->mouse_press_x, y = mag_input->mouse_press_y;
        if (x < b.x || x >= b.x + b.w || y < b.y || y >= b.y + b.h) {
            mag_flow.open = mag_flow.hold = 0;
            return true;
        }
        move = y < b.y + b.h * 0.5f ? b.fit - 1 : 1 - b.fit;
    }
    if (move) {
        const int most = MagHistoryMost();
        mag_flow.scroll += move;
        if (mag_flow.scroll > most) mag_flow.scroll = most;
        if (mag_flow.scroll < 0) mag_flow.scroll = 0;
    }
    return true;
}
static bool MagFlowInput(void) {
    return mag_flow_ate = MagFlowKeys();
}

// --- Sureli secenek ---------------------------------------------------------------------------------------------------
static i64 MagFlowTimeLimit(void) {
    if (!TalkActive() || mag_options[OPTION_TIMER] >= 2) return 0;
    const i64 us = (i64)mag_narrative_def.nodes[mag_narrative.node].time_ms * 1000;
    return mag_options[OPTION_TIMER] == 1 ? us * 2 : us;
}
static int MagFlowTimeChoice(void) { // time| kaydinin secenegi, yoksa ustunde durulan, o da kapaliysa ilk acik olan
    const char* named = mag_narrative_def.nodes[mag_narrative.node].time_to;
    if (named[0] && ChoiceAvailable(named)) return MnCurrentChoice(named);
    const char* focus = ChoiceAt(mag_narrative.focus);
    if (focus[0] && ChoiceAvailable(focus)) return MnCurrentChoice(focus);
    for (int i = 0; i < ChoiceCount(); ++i)
        if (ChoiceAvailable(ChoiceAt(i))) return MnCurrentChoice(ChoiceAt(i));
    return -1;
}

// --- Kendiliginden ilerleme ve hizli gecme ----------------------------------------------------------------------------
static i64 MagFlowReadTime(void) { // sayfanin okunmasi icin bekleme us
    static const int speed[4] = {0, 160, 100, 60}; // yavas, orta, hizli (yuzde)
    MagPresentSource s;
    static MnLayout layout;
    if (!MagPresentCurrent(&s) || !MnLayoutTextPx(s.text, s.who, s.font, s.width, 0, &layout)) return 1000000;
    const MagPresentPage page = MagPresentPageOf(&layout, &s);
    int letters = 0;
    for (int i = 0; i < layout.count; ++i)
        if (layout.glyph[i].line >= page.first && layout.glyph[i].line < page.end && !layout.glyph[i].hidden) ++letters;
    const bool typed = mag_present.cps > 0 && !mag_present.skip; // harf harf yazilirken zaten okundu
    return (i64)(typed ? 700 + letters * 22 : 900 + letters * 45) * 10 * speed[mag_options[OPTION_AUTO] & 3];
}
static void MagFlowStep(void) {
    const bool talk = TalkActive(), say = mag_dialog[0] != 0;
    if (!talk) MagFlowVoiceStop();
    if (mag_flow.open) return; // hold gecmisin kaydirmasindadir
    if (!talk && !say) {
        mag_flow.wait_us = mag_flow.timer_us = 0;
        mag_flow.hold = 0;
        return;
    }
    if (!mag_input || mag_delta_time <= 0 || mag_narrative.why || UIHasFocus()) return;
    const i64 step = (i64)(mag_delta_time * 1000000.0f + 0.5f);
    const int skip = mag_flow_config.skip_key, automatic = mag_flow_config.auto_key;
    if (automatic >= 0 && MagKeyPressed((MagKey)automatic)) MagOptionWrite(OPTION_AUTO, mag_options[OPTION_AUTO] ? 0 : 2);
    const bool waiting = talk && TalkWaiting();
    if (skip >= 0 && MagKeyDown((MagKey)skip) && !waiting && (mag_options[OPTION_SKIP] || (talk && !mag_flow.fresh))) {
        mag_flow.wait_us = 0;
        if (--mag_flow.hold > 0) return;
        mag_flow.hold = 4;
        if (!MagPresentDone()) MagPresentSkip();
        if (talk)
            (void)TalkNext();
        else
            MagPresentSayInput();
        return;
    }
    mag_flow.hold = 0;
    const bool done = MagPresentDone();
    if (waiting) {
        const i64 limit = MagFlowTimeLimit();
        if (!done || !limit) return;
        if (mag_flow.timer_us >= limit) { // girdi kodlanmadan yurutulen adim (araclar): secim burada
            const int index = MagFlowTimeChoice();
            if (index >= 0) (void)Choose(mag_narrative_def.choices[index].key);
            return;
        }
        mag_flow.timer_us += step;
        return;
    }
    if (!mag_options[OPTION_AUTO] || !done || MagFlowVoicePlaying()) {
        mag_flow.wait_us = 0;
        return;
    }
    if (mag_flow.page != mag_present.key) mag_flow.page = mag_present.key, mag_flow.wait_us = 0;
    mag_flow.wait_us += step;
    if (mag_flow.wait_us < MagFlowReadTime()) return;
    mag_flow.wait_us = 0;
    if (talk)
        (void)TalkNext();
    else
        MagPresentSayInput();
}
// Kutunun sag ustundeki yazi (editorun UI ornegi de cizer).
static void MagFlowMarkText(int id, const MagTalkBox* b, MagMessage msg) {
    const char* text = MagText(msg);
    MagWindowText(id, msg, b->left + b->bw - 16 - (f32)TextWidth(text), b->top + 10, MagWindowPart(id, MAG_INK_DIM, 0x8E9AA1),
                  text);
}
// Konusma kutusunun ustundeki isaretler: kalan secim suresi ve otomatik / hizli yazisi.
static void MagFlowMarks(int id, const MagTalkBox* b, bool waiting, u32 accent) {
    const i64 limit = waiting ? MagFlowTimeLimit() : 0;
    if (limit > 0) {
        const f32 k = Clamp(1 - (f32)mag_flow.timer_us / (f32)limit, 0, 1), full = b->bw - 32, w = full * k;
        Rect(b->left + 16, b->top + 3, full, 3, MagWindowPart(id, MAG_INK_SLOT, 0x2A333A));
        Rect(b->left + 16 + (full - w) * 0.5f, b->top + 3, w, 3, k < 0.25f ? 0xE06A55 : accent);
    }
    const int skip = mag_flow_config.skip_key;
    const bool fast = skip >= 0 && mag_flow.hold > 0 && !waiting;
    if (!fast && !mag_options[OPTION_AUTO]) return;
    MagFlowMarkText(id, b, fast ? MSG_TALK_FAST : MSG_TALK_AUTO);
}
static bool MagRunning(void) {
    return mag_player.run && (mag_options[OPTION_RUN] ? mag_flow.run != 0 : MagActionDown(INPUT_RUN));
}
static bool MagFlowValidate(const MagTalkFlow* f) { // yuklenen kayit (snapshot_codec.c)
    if (f->count < 0 || f->count > MAG_HISTORY || f->next < 0 || f->next >= MAG_HISTORY || f->open < 0 || f->open > 1 ||
        f->scroll < 0 || f->hold < 0 || f->fresh < 0 || f->fresh > 1 || f->run < 0 || f->run > 1 || f->wait_us < 0 ||
        f->timer_us < 0)
        return false;
    for (int i = 0; i < MAG_HISTORY; ++i)
        if (f->line[i].kind < 0 || f->line[i].kind > MAG_LINE_SAY || f->line[i].index < 0 || f->line[i].alt < 0 ||
            f->line[i].who < -1 || !memchr(f->line[i].text, 0, sizeof(f->line[i].text)))
            return false;
    return true;
}
