// Tamsayi 60 Hz zaman, tanimli unsigned PRNG ve sinirli oda-yerel is kuyrugu.
#include <limits.h>
enum { MAG_JOB_LIMIT = 64 };
typedef struct {
    bool active;
    int handle;
    uint64_t due, period, order;
    void (*action)(void);
} MagJob;
static MagJob mag_jobs[MAG_JOB_LIMIT];
static uint64_t mag_game_ticks, mag_visual_ticks, mag_job_order;
static unsigned int mag_job_serial;
static u32 mag_random_state;
static char mag_timing_error[128];
static bool MagTimingFail(const char* text) {
    strcpy_s(mag_timing_error, sizeof(mag_timing_error), text);
    return false;
}
const char* MagTimingError(void) {
    return mag_timing_error;
}
void MagClearTimingError(void) {
    mag_timing_error[0] = 0;
}
static void MagResetJobs(void) {
    memset(mag_jobs, 0, sizeof(mag_jobs));
    mag_job_order = 0;
}
void RandomSeed(u32 seed) {
    mag_random_state = seed;
}
static void MagResetTiming(void) {
    MagResetJobs();
    mag_game_ticks = mag_visual_ticks = 0;
    RandomSeed(1);
    MagClearTimingError();
}
static i64 MagClockMs(uint64_t tick) {
    return (i64)(tick / 60) * 1000 + (i64)(tick % 60) * 1000 / 60;
}
i64 Time(void) {
    return MagClockMs(mag_game_ticks);
}
i64 VisualTime(void) {
    return MagClockMs(mag_visual_ticks);
}
// LCG32: tum islemler uint32 mod 2^32; 0 dahil butun tohumlar tanimlidir.
static u32 MagRandomNext(void) {
    mag_random_state = mag_random_state * 1664525u + 1013904223u;
    u32 word = ((mag_random_state >> ((mag_random_state >> 28) + 4)) ^ mag_random_state) * 277803737u;
    return (word >> 22) ^ word;
}
int Random(int minimum, int maximum) {
    if (minimum > maximum) {
        MagTimingFail("RANDOM RANGE INVALID");
        return minimum;
    }
    uint64_t range = (uint64_t)((i64)maximum - minimum) + 1;
    uint64_t limit = (UINT64_C(1) << 32) / range * range, value;
    do {
        value = MagRandomNext();
    } while (value >= limit);
    return (int)((i64)minimum + (i64)(value % range));
}
bool CheckedAdd(i64 a, i64 b, i64* result) {
    if (!result || (b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b))
        return MagTimingFail("INTEGER ADD OVERFLOW OR NULL");
    *result = a + b;
    return true;
}
bool CheckedMul(i64 a, i64 b, i64* result) {
    if (!result) return MagTimingFail("INTEGER RESULT IS NULL");
    if ((a > 0 && ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a))) ||
        (a < 0 && ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b))))
        return MagTimingFail("INTEGER MULTIPLY OVERFLOW");
    *result = a * b;
    return true;
}
bool CheckedDiv(i64 a, i64 b, i64* result) {
    if (!result || b == 0 || (a == INT64_MIN && b == -1)) return MagTimingFail("INTEGER DIVIDE INVALID");
    *result = a / b;
    return true;
}
bool ScaleValue(int id, i64 numerator, i64 denominator) {
    i64 product, result;
    // GAME sayaci: 512..1023 (project.mag value adlari).
    id -= MAG_STATE_LIMIT;
    if (!MagStateId(id)) return MagTimingFail("VALUE ID INVALID - USE A GAME VALUE NAME (512..1023)");
    if (!CheckedMul(MagValue(id), numerator, &product) || !CheckedDiv(product, denominator, &result)) return false;
    return MagSetValue(id, result);
}
static int MagJobIndex(int handle) {
    if (handle < 0) return -1;
    int index = handle % MAG_JOB_LIMIT;
    return mag_jobs[index].active && mag_jobs[index].handle == handle ? index : -1;
}
bool Scheduled(int job) {
    return MagJobIndex(job) >= 0;
}
bool Cancel(int job) {
    int i = MagJobIndex(job);
    if (i < 0) return false;
    mag_jobs[i].active = false;
    return true;
}
static int MagSchedule(int ms, void (*action)(void), bool repeat) {
    if (ms < 1 || ms > 86400000 || !action || mag_job_serial >= (unsigned int)(INT_MAX / MAG_JOB_LIMIT)) {
        MagTimingFail("JOB DELAY CALLBACK OR ID INVALID");
        return -1;
    }
    int i = 0;
    while (i < MAG_JOB_LIMIT && mag_jobs[i].active) ++i;
    if (i == MAG_JOB_LIMIT) {
        MagTimingFail("JOB CAPACITY 64");
        return -1;
    }
    uint64_t ticks = ((uint64_t)ms * 60 + 999) / 1000;
    if (mag_game_ticks > UINT64_MAX - ticks || mag_job_order == UINT64_MAX) {
        MagTimingFail("JOB CLOCK OVERFLOW");
        return -1;
    }
    MagJob* job = &mag_jobs[i];
    MAG_CLEAR(*job);
    job->active = true;
    job->handle = (int)(++mag_job_serial * MAG_JOB_LIMIT) + i;
    job->due = mag_game_ticks + ticks;
    job->period = repeat ? ticks : 0;
    job->order = ++mag_job_order;
    job->action = action;
    return job->handle;
}
int After(int milliseconds, void (*action)(void)) {
    return MagSchedule(milliseconds, action, false);
}
int Every(int milliseconds, void (*action)(void)) {
    return MagSchedule(milliseconds, action, true);
}
static bool MagTimingActive(void) {
    return !Talking() && !mag_modal_frame && !MiniActive() && !MagTransitioning() && !mag_restart;
}
static void MagAdvanceClocks(bool active) {
    // Ms donusumu i64 icinde kalir; teorik son noktada acik hata.
    const uint64_t limit = (uint64_t)(INT64_MAX / 1000) * 60;
    if (mag_visual_ticks >= limit || (active && mag_game_ticks >= limit)) {
        MagTimingFail("CLOCK EXHAUSTED");
        return;
    }
    ++mag_visual_ticks;
    if (active) ++mag_game_ticks;
}
static void MagDispatchJobs(void) {
    for (int calls = 0; calls < MAG_JOB_LIMIT && MagTimingActive(); ++calls) {
        int best = -1;
        for (int i = 0; i < MAG_JOB_LIMIT; ++i)
            if (mag_jobs[i].active && mag_jobs[i].due <= mag_game_ticks &&
                (best < 0 || mag_jobs[i].due < mag_jobs[best].due ||
                 (mag_jobs[i].due == mag_jobs[best].due && mag_jobs[i].order < mag_jobs[best].order)))
                best = i;
        if (best < 0) return;
        MagJob* job = &mag_jobs[best];
        void (*action)(void) = job->action;
        if (job->period) {
            if (job->due > UINT64_MAX - job->period) {
                job->active = false;
                MagTimingFail("JOB CLOCK OVERFLOW");
            } else
                job->due += job->period;
        } else
            job->active = false;
        // Once-fired slot may be safely reused; never touch job after callback.
        action();
    }
}
