// Sabit boyutlu oyun durumu (bayrak ve sayaclar). Yeni oyun/replay tabaninda sifirlanir.
#include <string.h>
enum { MAG_STATE_LIMIT = MAG_GAME_VALUE_LIMIT };
typedef struct {
    bool flags[MAG_STATE_LIMIT];
    i64 values[MAG_STATE_LIMIT];
} MagGameState;
static MagGameState mag_game_state;
static void MagResetGameState(void) {
    memset(&mag_game_state, 0, sizeof(mag_game_state));
}
static bool MagStateId(int id) {
    return id >= 0 && id < MAG_STATE_LIMIT;
}
bool MagFlag(int id) {
    return MagStateId(id) && mag_game_state.flags[id];
}
bool MagSetFlag(int id, bool value) {
    if (!MagStateId(id)) return false;
    MagNarrativeObserve(MN_FLAG, id, mag_game_state.flags[id], value);
    mag_game_state.flags[id] = value;
    return true;
}
// GAME kimligi: 0..511 bayrak, 512..1023 sayac (MAG_STATE_LIMIT). Sayacta 0 ise 1 yapar.
bool Once(int id) {
    if (id >= MAG_STATE_LIMIT && id < 2 * MAG_STATE_LIMIT)
        return MagValue(id - MAG_STATE_LIMIT) == 0 && MagSetValue(id - MAG_STATE_LIMIT, 1);
    if (!MagStateId(id) || mag_game_state.flags[id]) return false;
    return MagSetFlag(id, true);
}
i64 MagValue(int id) {
    return MagStateId(id) ? mag_game_state.values[id] : 0;
}
bool MagSetValue(int id, i64 value) {
    if (!MagStateId(id)) return false;
    MagNarrativeObserve(MN_VALUE, id, mag_game_state.values[id], value);
    mag_game_state.values[id] = value;
    return true;
}
bool MagAddValue(int id, i64 amount) {
    if (!MagStateId(id)) return false;
    i64 value = mag_game_state.values[id];
    if ((amount > 0 && value > INT64_MAX - amount) || (amount < 0 && value < INT64_MIN - amount)) return false;
    return MagSetValue(id, value + amount);
}
