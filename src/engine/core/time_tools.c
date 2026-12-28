// Gelistirme oturumu: 60 Hz girdi gunlugu; geri gitmek bastan yeniden yurutur.
// Ilk 60 saniyelik olay/A-B gorunumu; uzun gecmis history_store uzerindedir.
#define MAG_TIME_LIMIT 3600
static void MagPersistenceSession(void);
#define MAG_TIME_STEP MAG_FIXED_STEP
static bool mag_time_enabled, mag_time_ready, mag_time_paused, mag_time_seeking;
// Gelistirici seridi ve kisayollari (F5-F10, R, fareyle zaman cubugu). Kayit (kaydet/yukle, geri sarma) bundan bagimsiz
// surer. Oyun penceresi surum derlemesinde kapatir (win32_main.c; MAG_DEV=1 acar): son kullanici seridi gormez.
static bool mag_time_controls = true;
void MagTimeControls(bool on) {
    mag_time_controls = on;
}
static int mag_time_count, mag_time_cursor, mag_time_target, mag_time_branches;
static double mag_time_unrecorded;
static double mag_time_accumulator;
static GameInput mag_time_inputs[MAG_TIME_LIMIT], mag_time_pending;
enum { MAG_EVENT_ROOM = 1, MAG_EVENT_HIT = 2, MAG_EVENT_ITEM = 4, MAG_EVENT_STATE = 8, MAG_EVENT_EXPECT = 16 };
static u8 mag_time_events[MAG_TIME_LIMIT], mag_time_other_events[MAG_TIME_LIMIT];
static GameInput mag_time_other_inputs[MAG_TIME_LIMIT];
static int mag_time_other_count, mag_time_other_cursor;
static bool mag_time_other_valid, mag_time_is_b;
static const char* mag_time_notice = "";
// Watch degerleri adim adim (ilk 4 ad); A ve B dallari grafikte ust uste cizilir. Expect ihlali MAG_EVENT_EXPECT olayidir.
enum { MAG_TIME_WATCHES = 4 };
static char mag_time_watch_names[MAG_TIME_WATCHES][24];
static f32 mag_time_watch[MAG_TIME_LIMIT][MAG_TIME_WATCHES], mag_time_other_watch[MAG_TIME_LIMIT][MAG_TIME_WATCHES];
static int MagWatchAt(int index, const char** name, f32* value); // v2.c
static int MagScriptTraceCount(void);
static const char* MagScriptTraceText(int index);
static int MagScriptTraceMove(int delta); // script.c: satir satir
static void MagScriptTraceStop(void);
static void MagScriptTraceClear(void);
static void MagTimeRecordWatches(int index) {
    for (int k = 0; k < MAG_TIME_WATCHES; ++k) mag_time_watch[index][k] = NAN;
    const char* name;
    f32 value;
    for (int i = 0; MagWatchAt(i, &name, &value); ++i) {
        int slot = -1;
        for (int k = 0; k < MAG_TIME_WATCHES && slot < 0; ++k)
            if (!strcmp(mag_time_watch_names[k], name)) slot = k;
        for (int k = 0; k < MAG_TIME_WATCHES && slot < 0; ++k)
            if (!mag_time_watch_names[k][0]) {
                strcpy_s(mag_time_watch_names[k], 24, name);
                slot = k;
            }
        if (slot >= 0) mag_time_watch[index][slot] = value;
    }
}
#include "time_compare.c"
void TimeTools(bool enabled) {
    mag_time_enabled = enabled;
    if (!enabled) MagDataSession(false);
}
static void MagTimeBase(GameOffscreenBuffer* buffer) {
    if (!MagRestoreWindowBase()) MagInitialize(buffer->width, buffer->height);
    mag_time_cursor = 0;
    mag_time_base_trace = MagCaptureTrace();
    MagHistoryLegacyBase();
}
static void MagTimeNew(GameOffscreenBuffer* buffer) {
    MagDataSession(true);
    MagHistoryNewWindow();
    mag_difference_dirty = true;
    mag_time_count = mag_time_target = mag_time_branches = 0;
    mag_time_unrecorded = 0;
    mag_time_other_valid = mag_time_is_b = false;
    mag_time_other_count = mag_time_other_cursor = 0;
    mag_time_notice = "";
    memset(mag_time_events, 0, sizeof(mag_time_events));
    memset(mag_time_watch_names, 0, sizeof(mag_time_watch_names));
    MagScriptTraceClear();
    mag_time_seeking = mag_time_paused = false;
    mag_time_accumulator = 0;
    mag_time_pending = (GameInput){0};
    MagTimeBase(buffer);
    mag_time_ready = true;
    MagPersistenceSession();
    MagHistoryReset();
}
static void MagTimeMerge(GameInput* dst, const GameInput* src) {
    GameInput previous = *dst;
    *dst = *src;
    if (previous.e.pressed) {
        dst->story_choice = previous.story_choice;
        dst->story_tagged = previous.story_tagged;
    }
#define MAG_MERGE(key) \
    dst->key.pressed |= previous.key.pressed; \
    dst->key.released |= previous.key.released
    for (int k = 0; k < MAG_KEY_SLOTS; ++k) {
        dst->keys[k].pressed |= previous.keys[k].pressed;
        dst->keys[k].released |= previous.keys[k].released;
    }
    MAG_MERGE(combat_view);
#undef MAG_MERGE
    if (previous.mouse_left.pressed) {
        dst->mouse_press_x = previous.mouse_press_x;
        dst->mouse_press_y = previous.mouse_press_y;
        dst->mouse_press_inside = previous.mouse_press_inside;
    }
    dst->time_pause = dst->time_back = dst->time_next = dst->time_branch = dst->time_reset = (ButtonState){0};
    dst->time_swap = dst->time_previous_event = dst->time_next_event = (ButtonState){0};
}
static void MagTimeSeek(GameOffscreenBuffer* buffer, int target) {
    mag_time_target = target < 0 ? 0 : (target > mag_time_count ? mag_time_count : target);
    mag_time_paused = true;
    mag_time_accumulator = 0;
    mag_time_pending = (GameInput){0};
    if (mag_time_target < mag_time_cursor || mag_time_unrecorded > 0) MagTimeBase(buffer);
    mag_time_unrecorded = 0;
    mag_time_seeking = mag_time_cursor != mag_time_target;
}
static void MagTimeStep(GameOffscreenBuffer* buffer, GameInput input) {
    (void)buffer;
    MagNarrativeEncodeInput(&input);
    MagScriptTraceClear(); // yeni kare: onceki satir izi gecersiz
    if (mag_time_cursor < mag_time_count) {
        bool skipped = MagHistorySkip(true);
        bool advanced = Engine_Step(&mag_time_inputs[mag_time_cursor]);
        MagHistorySkip(skipped);
        if (!advanced) return;
        ++mag_time_cursor;
        MagHistoryLegacyCursor(mag_time_cursor);
    } else if (mag_time_count < MAG_TIME_LIMIT) {
        void (*room_before)(void) = mag_room_current;
        int health_before = MagHealth(), hits_before = mag_hit_count, items_before[MAG_ITEM_MAX_KINDS];
        for (int i = 0; i < MAG_ITEM_LIMIT; ++i) items_before[i] = ItemCount(i);
        MagGameState state_before = mag_game_state;
        int event_index = mag_time_count, expect_before = mag_expect_count;
        if (!Engine_Step(&input)) return;
        mag_time_inputs[mag_time_count++] = input;
        ++mag_time_cursor;
        u8 event = 0;
        if (room_before != mag_room_current) event |= MAG_EVENT_ROOM;
        if (memcmp(&state_before, &mag_game_state, sizeof(state_before))) event |= MAG_EVENT_STATE;
        if (health_before != MagHealth() || hits_before != mag_hit_count) event |= MAG_EVENT_HIT;
        for (int i = 0; i < MAG_ITEM_LIMIT; ++i)
            if (items_before[i] != ItemCount(i)) event |= MAG_EVENT_ITEM;
        if (mag_expect_count > expect_before) event |= MAG_EVENT_EXPECT;
        mag_time_events[event_index] = event;
        MagTimeRecordWatches(event_index);
        mag_time_trace[event_index] = MagCaptureTrace();
        mag_difference_dirty = true;
    } else {
        // Gunluk dolabilir; bu, oyunu durdurmak icin bir neden degildir.
        if (Engine_Step(&input)) mag_time_unrecorded += 1;
    }
}
static void MagTimeArchive(void) {
    if (mag_time_other_valid) return; // Ikinci yuva korunur; yeni catallar etkin yuvayi degistirir.
    memcpy(mag_time_other_trace, mag_time_trace, (size_t)mag_time_count * sizeof(MagTrace));
    mag_difference_dirty = true;
    memcpy(mag_time_other_inputs, mag_time_inputs, (size_t)mag_time_count * sizeof(GameInput));
    memcpy(mag_time_other_events, mag_time_events, (size_t)mag_time_count);
    memcpy(mag_time_other_watch, mag_time_watch, (size_t)mag_time_count * sizeof(mag_time_watch[0]));
    mag_time_other_count = mag_time_count;
    mag_time_other_cursor = mag_time_count; // eski gelecegi son durumuyla karsilastir
    mag_time_other_valid = true;
    mag_time_is_b = true;
}
static void MagTimeSwap(GameOffscreenBuffer* buffer) {
    if (!mag_time_other_valid) {
        mag_time_notice = "F8 İLE YENİ DAL OLUŞTUR";
        return;
    }
    if (mag_time_seeking || mag_time_unrecorded > 0) {
        mag_time_notice = "A-B İÇİN ÖNCE KAYITLI ZAMANA DÖN";
        return;
    }
    int count = mag_time_count > mag_time_other_count ? mag_time_count : mag_time_other_count;
    for (int i = 0; i < count; ++i) {
        MagTrace trace = mag_time_trace[i];
        mag_time_trace[i] = mag_time_other_trace[i];
        mag_time_other_trace[i] = trace;
        GameInput temporary = mag_time_inputs[i];
        mag_time_inputs[i] = mag_time_other_inputs[i];
        mag_time_other_inputs[i] = temporary;
        u8 event = mag_time_events[i];
        mag_time_events[i] = mag_time_other_events[i];
        mag_time_other_events[i] = event;
        for (int k = 0; k < MAG_TIME_WATCHES; ++k) {
            f32 v = mag_time_watch[i][k];
            mag_time_watch[i][k] = mag_time_other_watch[i][k];
            mag_time_other_watch[i][k] = v;
        }
    }
    int target = mag_time_other_cursor;
    mag_time_other_cursor = mag_time_cursor;
    int old_count = mag_time_count;
    mag_time_count = mag_time_other_count;
    mag_time_other_count = old_count;
    mag_time_is_b = !mag_time_is_b;
    mag_difference_dirty = true;
    MagHistoryLegacySelect(mag_time_is_b);
    MagTimeBase(buffer);
    MagTimeSeek(buffer, target);
}
static void MagTimeEventSeek(GameOffscreenBuffer* buffer, bool forward) {
    if (mag_time_seeking) return;
    int target = forward ? mag_time_cursor + 1 : mag_time_cursor - (mag_time_unrecorded > 0 ? 0 : 1);
    for (; target >= 1 && target <= mag_time_count; target += forward ? 1 : -1)
        if (mag_time_events[target - 1]) {
            if (MagHistoryLong())
                ReplaySeek(ReplayStep() - mag_time_cursor + target);
            else
                MagTimeSeek(buffer, target);
            return;
        }
    mag_time_notice = "BU YÖNDE OLAY YOK";
}
static void MagTimeDraw(GameOffscreenBuffer* buffer) {
    (void)Engine_Draw(buffer);
    if (!mag_time_controls) return;
    mag_buffer = buffer;
    if (mag_time_other_valid) Text(16, buffer->height - 82.0f, 0xE6CF98, MagTimeDifferenceText());
    f32 y = (f32)buffer->height - 60;
    Rect(0, y, (f32)buffer->width, 60, 0x111820);
    char label[120];
    u8 event = mag_time_cursor > 0 && mag_time_unrecorded == 0 ? mag_time_events[mag_time_cursor - 1] : 0;
    sprintf_s(label, sizeof(label), "%s / %c  %.2f / %.2f S  %s%s%s%s%s",
              mag_time_seeking          ? "ARANIYOR"
              : mag_time_unrecorded > 0 ? (mag_time_paused ? "DURDU - KAYITSIZ" : "OYNUYOR - KAYITSIZ")
              : mag_time_paused         ? "DURDU"
                                        : "OYNUYOR",
              mag_time_is_b ? 'B' : 'A', ((double)mag_time_cursor + mag_time_unrecorded) / 60.0, (double)mag_time_count / 60.0,
              event & MAG_EVENT_ROOM ? "ODA " : "", event & MAG_EVENT_HIT ? "VURUŞ " : "", event & MAG_EVENT_ITEM ? "EŞYA " : "",
              event & MAG_EVENT_STATE ? "DEĞER " : "", event & MAG_EVENT_EXPECT ? "KURAL" : "");
    if (MagHistoryLong())
        sprintf_s(label, sizeof(label), "GEÇMİŞ / %.2f / %.2f SN / F8 YENİ DAL / F10 DAL", (double)ReplayStep() / 60,
                  (double)ReplayLength() / 60);
    MagBranchInfo branch;
    if (ReplayInfo(ReplayCurrent(), &branch))
        sprintf_s(label, sizeof(label), "DAL %d / %d  %.32s %s  %.2f / %.2f SN", branch.id, ReplayCount(), branch.name,
                  branch.protected_branch ? "[KORUNUYOR]" : "", (double)ReplayStep() / 60, (double)ReplayLength() / 60);
    Text(16, y + 5, 0xD9E2EF, label);
    if (event & MAG_EVENT_EXPECT && !mag_time_notice[0]) mag_time_notice = mag_expect_error;
    Text(16, y + 24, 0xBFA77A,
         mag_time_notice[0]        ? mag_time_notice
         : MagHistoryLong()        ? "F5 DEVAM / F6-7 ADIM / F8 YENİ DAL / SHIFT+F8 KORU / F10 DAL"
         : mag_time_unrecorded > 0 ? "KAYIT SINIRI: GERİ SARINCA KAYITSIZ KISIM GİDER / F5 DURDUR / F9 SIFIRLA"
                                   : "F5 DURDUR / F6-7 ADIM / F8 YENİ DAL / F9 SIFIRLA / F10 DAL / F2-3 OLAY");
    f32 width = fmaxf(1, (f32)buffer->width - 32);
    Rect(16, y + 46, width, 8, 0x33414E);
    if (MagHistoryLong()) {
        if (ReplayLength()) Rect(16, y + 46, width * (f32)((double)ReplayStep() / ReplayLength()), 8, 0xBFA77A);
    } else if (mag_time_count)
        Rect(16, y + 46, width * (f32)mag_time_cursor / (f32)mag_time_count, 8, 0xBFA77A);
    for (int i = 0; !MagHistoryLong() && i < mag_time_count; ++i)
        if (mag_time_events[i]) {
            u8 flags = mag_time_events[i];
            f32 x = 16 + fminf(width - 2, width * (f32)(i + 1) / (f32)mag_time_count);
            if (flags & MAG_EVENT_EXPECT)
                Rect(x - 1, y + 40, 4, 18, 0xF26B7A); // Expect ihlali: kirmizi, uzun
            else
                Rect(x, y + 44, 2, 12,
                     flags & MAG_EVENT_ROOM   ? 0x91B9D5
                     : flags & MAG_EVENT_HIT  ? 0xDE8B83
                     : flags & MAG_EVENT_ITEM ? 0xA4CCA7
                                              : 0xC8A5DE);
        }
    // Watch grafigi: A (parlak) ve varsa B (soluk) dali; olcek ikisinin en kucuk/en buyuk degerinden.
    if (!MagHistoryLong() && mag_time_watch_names[0][0] && mag_time_count > 1) {
        static const u32 colors[MAG_TIME_WATCHES] = {0x71CBA5, 0xF9CC64, 0x91B9D5, 0xDE8B83},
                         dim[MAG_TIME_WATCHES] = {0x3F6E5B, 0x8A7238, 0x506778, 0x7B4D49};
        f32 top = y - 142,
            height =
                66; // A/B farki (-82), kayit durumu (-104) ve ilerleme (-126) satirlarinin ustunde Rect(0,top,(f32)buffer->width,height+4,0x0D1319);
        for (int k = 0; k < MAG_TIME_WATCHES && mag_time_watch_names[k][0]; ++k) {
            f32 low = INFINITY, high = -INFINITY;
            int other = mag_time_other_valid ? mag_time_other_count : 0;
            for (int i = 0; i < mag_time_count; ++i)
                if (!isnan(mag_time_watch[i][k])) {
                    low = fminf(low, mag_time_watch[i][k]);
                    high = fmaxf(high, mag_time_watch[i][k]);
                }
            for (int i = 0; i < other; ++i)
                if (!isnan(mag_time_other_watch[i][k])) {
                    low = fminf(low, mag_time_other_watch[i][k]);
                    high = fmaxf(high, mag_time_other_watch[i][k]);
                }
            if (!(low <= high)) continue;
            f32 range = high - low > 1e-6f ? high - low : 1;
            int length = mag_time_count > other ? mag_time_count : other;
            for (int pass = 0; pass < 2; ++pass) {
                int count = pass ? mag_time_count : other;
                f32(*samples)[MAG_TIME_WATCHES] = pass ? mag_time_watch : mag_time_other_watch;
                for (int px = 0; px < (int)width; px += 2) {
                    int i = (int)((double)px / width * length);
                    if (i >= count) break;
                    f32 v = samples[i][k];
                    if (isnan(v)) continue;
                    Rect(16 + (f32)px, top + 4 + (height - 8) * (1 - (v - low) / range), 2, 2, pass ? colors[k] : dim[k]);
                }
            }
            int at = mag_time_cursor > 0 ? mag_time_cursor - 1 : 0;
            char legend[72];
            sprintf_s(legend, sizeof(legend), "%s %.2f", mag_time_watch_names[k],
                      at < mag_time_count && !isnan(mag_time_watch[at][k]) ? (double)mag_time_watch[at][k] : 0.0);
            Text(16 + 150.0f * k, top + 2, colors[k], legend);
        }
        if (mag_time_other_valid) Text((f32)buffer->width - 240, top + 2, 0x8899AA, "SOLUK: DİĞER DAL");
    }
    // Satir satir: durma noktasindan sonra bu karede calisan satirlar (YUKARI/AŞAĞI).
    if (MagScriptTraceCount() > 0) {
        char row[260];
        sprintf_s(row, sizeof(row), "SATIR %.230s   (YUKARI/AŞAĞI)", MagScriptTraceText(-1));
        Text(16, 34, 0xF9CC64, row);
    }
    mag_buffer = NULL;
}
static void MagResetFrameClock(void) {
    mag_time_other_valid = false;
    mag_difference_dirty = true;
    mag_time_ready = false;
    mag_time_enabled = false;
    mag_time_paused = false;
    mag_time_seeking = false;
    mag_time_accumulator = 0;
    mag_time_pending = (GameInput){0};
}
static void MagFixedFrames(GameOffscreenBuffer* buffer, GameInput* input, f32 dt, bool record) {
    MagTimeMerge(&mag_time_pending, input);
    if (isfinite(dt) && dt > 0) mag_time_accumulator = fmin(mag_time_accumulator + (double)dt, 0.25);
    int steps = 0;
    while (mag_time_accumulator >= MAG_TIME_STEP && steps++ < 8 && !SaveBusy()) {
        if (record)
            MagTimeStep(buffer, mag_time_pending);
        else
            Engine_Step(&mag_time_pending);
        Engine_BeginInputFrame(&mag_time_pending);
        mag_time_accumulator -= MAG_TIME_STEP;
    }
}
static void MagTimeFrameInternal(GameOffscreenBuffer* buffer, GameInput* input, f32 delta_time) {
    if (!buffer || !buffer->memory || buffer->width < 64 || buffer->height < 80 || buffer->width > INT_MAX / 4 ||
        buffer->height > (INT_MAX / 4) / buffer->width || buffer->pitch != buffer->width * 4)
        return;
    GameInput quiet = {0};
    if (!input) input = &quiet;
    if (!mag_time_ready) {
        MagTimeNew(buffer);
        if (!mag_time_enabled) MagDataSession(false);
    }
    if (!mag_time_enabled) {
        MagFixedFrames(buffer, input, delta_time, false);
        (void)Engine_Draw(buffer);
        return;
    }
    if (!mag_time_controls) { // son kullanici: kayit surer, zaman kisayollari yok
        // Yukleme zamani durdurur (gelistirici F5 ile surdurur); oyuncuda o tus yok: oyun hemen surer.
        mag_time_paused = mag_time_seeking = false;
        MagFixedFrames(buffer, input, delta_time, true);
        (void)Engine_Draw(buffer);
        return;
    }
    if (input->keys[KEY_F4].pressed) mag_debug_view = mag_debug_view ? 0 : 15; // cozumleme gorunumu (debug_view.c)
    if (input->time_reset.pressed || input->r.pressed) {
        MagTimeNew(buffer);
        MagTimeDraw(buffer);
        return;
    }
    if (input->time_pause.pressed || input->time_back.pressed || input->time_next.pressed || input->time_branch.pressed ||
        input->time_swap.pressed || input->time_previous_event.pressed || input->time_next_event.pressed)
        mag_time_notice = "";
    if (input->time_branch.pressed && input->shift.is_down && ReplayCurrent() > 0) {
        MagBranchInfo branch;
        if (ReplayInfo(ReplayCurrent(), &branch) && ReplayProtect(!branch.protected_branch))
            mag_time_notice =
                branch.protected_branch ? "DAL KORUMASI KALDIRILDI" : "REFERANS KORUNUYOR / DEVAM EDERSEN YENİ DAL AÇILIR";
        MagTimeDraw(buffer);
        return;
    }
    if (input->time_swap.pressed && ReplayCount() > 1) {
        if (input->shift.is_down) {
            int count = ReplayCount();
            for (int i = 0; i < count; ++i)
                if (ReplayBranchAt(i) == ReplayCurrent()) {
                    ReplaySelect(ReplayBranchAt((i + count - 1) % count));
                    break;
                }
        } else
            ReplaySwap();
        return;
    }
    if (input->time_swap.pressed && (MagHistoryLong() || !mag_time_other_valid) && ReplaySwap()) return;
    if (input->time_swap.pressed) {
        MagTimeSwap(buffer);
        MagTimeDraw(buffer);
        return;
    }
    if (mag_time_paused && MagScriptTraceCount() > 0) {
        if (input->down.pressed) (void)MagScriptTraceMove(1);
        if (input->up.pressed) (void)MagScriptTraceMove(-1);
    }
    if (input->time_previous_event.pressed) MagTimeEventSeek(buffer, false);
    if (input->time_next_event.pressed) MagTimeEventSeek(buffer, true);
    if (input->time_pause.pressed) {
        mag_time_paused = !mag_time_paused;
        mag_time_seeking = false;
        mag_time_accumulator = 0;
        mag_time_pending = (GameInput){0};
    }
    if (input->time_back.pressed && MagHistoryLong()) {
        ReplaySeek(ReplayStep() - 1);
        return;
    }
    if (input->time_next.pressed && MagHistoryLong() && ReplayStep() < ReplayLength()) {
        ReplaySeek(ReplayStep() + 1);
        return;
    }
    if (input->time_back.pressed) MagTimeSeek(buffer, mag_time_cursor - (mag_time_unrecorded > 0 ? 0 : 1));
    if (input->time_branch.pressed && ReplayCurrent() > 0 &&
        (MagHistoryLong() || ReplayCount() > 1 || ReplayStep() == ReplayLength())) {
        ReplayFork();
        return;
    }
    if (input->time_branch.pressed && !mag_time_seeking) {
        if (mag_time_cursor < mag_time_count) {
            MagTimeArchive();
            ReplayFork();
            mag_time_count = mag_time_cursor;
            mag_difference_dirty = true;
            ++mag_time_branches;
        }
        mag_time_paused = false;
        mag_time_accumulator = 0;
        mag_time_pending = (GameInput){0};
    }
    bool bar = input->mouse_left.pressed && input->mouse_press_inside && input->mouse_press_x >= 16 &&
               input->mouse_press_x <= buffer->width - 16 && input->mouse_press_y >= buffer->height - 18 &&
               input->mouse_press_y < buffer->height - 4;
    if (bar && MagHistoryLong()) {
        ReplaySeek((i64)(((double)input->mouse_press_x - 16) / (buffer->width - 32) * ReplayLength() + 0.5));
        return;
    }
    if (bar) MagTimeSeek(buffer, (int)(((double)input->mouse_press_x - 16) / (buffer->width - 32) * mag_time_count + 0.5));
    if (mag_time_seeking) {
        // Uzun kayitlarda pencereyi kilitleme: her sunumda en cok 30 adim.
        for (int i = 0; i < 30 && mag_time_cursor < mag_time_target; ++i) MagTimeStep(buffer, quiet);
        mag_time_seeking = mag_time_cursor < mag_time_target;
    } else if (input->time_next.pressed) {
        mag_time_paused = true;
        GameInput step = {0};
        MagTimeMerge(&step, input);
        MagTimeStep(buffer, step);
    } else if (!mag_time_paused) {
        MagFixedFrames(buffer, input, delta_time, true);
    }
    MagTimeDraw(buffer);
}

#include "persistence.c"
#include "snapshot_codec.c"
#include "history_store.c"
#include "save_service.c"
void Engine_TimeFrame(GameOffscreenBuffer* buffer, GameInput* input, f32 delta_time) {
#ifndef NDEBUG
    // Gelistirme kisayollari (Debug): F11 hizli kayit, F12 yukle, Shift+F11 hata paketi.
    if (input && !SaveBusy() && mag_time_enabled) {
        if (input->keys[KEY_F11].pressed) {
            if (input->shift.is_down)
                (void)BugReport("bug");
            else
                (void)SaveGame("quick");
        } else if (input->keys[KEY_F12].pressed)
            (void)LoadGame("quick");
    }
    // Anında yeniden yukleme: .magc kaydedilince yarim saniye icinde oyun kapanmadan yeni kod calisir.
    static int reload_frames;
    if (input && mag_script_file[0] && mag_script_state.active == 1 && !SaveBusy() && ++reload_frames >= 30) {
        reload_frames = 0;
        (void)ScriptReload();
    }
#endif
    bool session = MagBufferValid(buffer) && mag_started;
    if (session) {
        MagFrameBegin();
        mag_frame_session = true;
    } // kare oturumu: oyun + ust katmanlar tek listede (22.3)
    if (SaveBusy()) {
        if (MagBufferValid(buffer)) {
            if (mag_time_enabled)
                MagTimeDraw(buffer);
            else
                (void)Engine_Draw(buffer);
        }
    } else
        MagTimeFrameInternal(buffer, input, delta_time);
    if (mag_script_break_hit) {
        mag_script_break_hit = false;
        MagScriptTraceStop();
        if (mag_time_enabled) {
            mag_time_paused = true;
            mag_time_seeking = false;
            mag_time_accumulator = 0;
            mag_time_pending = (GameInput){0};
        }
    }
    MagServiceSave(buffer);
    MagStoryService(); // film seridi: secim degisince eski gelecek arka planda yurur
    MagProcessPersistence(buffer);
    if (mag_time_controls && MagBufferValid(buffer) &&
        (MagSaveError()[0] || SaveStatus()[0])) { // gelistirici ayrintisi; oyuncuda window_save
        mag_buffer = buffer;
        Text(16, buffer->height - 104.0f, MagSaveError()[0] ? 0xF26B7A : 0x85E6A0,
             MagSaveError()[0] ? MagSaveError() : SaveStatus());
        if (SaveBusy()) {
            char progress[48];
            sprintf_s(progress, sizeof(progress), "KAYIT / YÜKLEME %d%%", SaveProgress());
            Text(16, buffer->height - 126.0f, 0x85E6A0, progress);
        }
        mag_buffer = NULL;
    }
    MagErrorsDraw(buffer);
    if (session) {
        mag_frame_session = false;
        mag_frame.recording = false;
        double begin = MagNowUs();
        if (!mag_frame_gpu) MagFrameRaster(buffer);
        mag_metrics.raster_us = MagNowUs() - begin;
    } // GPU'da isleyen platformdur (win32_d3d11.c)
}
