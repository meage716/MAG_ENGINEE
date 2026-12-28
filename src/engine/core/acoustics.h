// Odanin yankisi (Eksikler 18): oda kaydi "echo AD [yuzde] | none". Durum degil: oda verisinden okunur, sesi veren
// win32_audio.c'dir. Bogukluk ve hesap acoustics.c'de.
enum { MAG_ECHOES = 8 };
static const char* const mag_echo_names[MAG_ECHOES] = {"room", "stone", "hall", "corridor", "bath", "cave", "pipe", "forest"};
static struct {
    int room, kind, amount;
} mag_echo_cache = {INT_MIN};
// echo none | AD [1..100]; varsayilan yuzde 60.
static bool MagEchoRecord(char** w, int n, int* kind, int* amount) {
    *kind = *amount = 0;
    if (n == 2 && !strcmp(w[1], "none")) return true;
    if (n < 2 || n > 3) return false;
    int k = 0;
    while (k < MAG_ECHOES && strcmp(w[1], mag_echo_names[k])) ++k;
    if (k == MAG_ECHOES) return false;
    char* end = NULL;
    const long v = n == 3 ? strtol(w[2], &end, 10) : 60;
    if (n == 3 && (!end || *end || v < 1 || v > 100)) return false;
    *kind = k, *amount = (int)v;
    return true;
}
static int MagRoomEcho(int* kind);
static bool MagVoiceMuffled(const MagVoice* v);
