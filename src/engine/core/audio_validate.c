// Ses dogrulama: MagValidateAudio yuklenen ses durumunun (MagAudioState) sinirlarini denetler. Durum tutmaz; game_api.c icinden birlesir.
static bool MagValidateAudio(const MagAudioState* state, char (*bindings)[256]) {
    if (!memchr(state->next_music, 0, sizeof(state->next_music)) || (state->next_music[0] && MagLoadSound(state->next_music) < 0))
        return false;
    for (int i = 0; i < 4; ++i)
        if (state->gain[i] < 0 || state->gain[i] > 1000 || state->target[i] < 0 || state->target[i] > 1000 ||
            state->fade[i] < 0 || state->fade[i] > 3600)
            return false;
    for (int i = 0; i < MAG_SOUND_LIMIT; ++i)
        if (!memchr(bindings[i], 0, 256) || (bindings[i][0] && MagLoadSound(bindings[i]) < 0)) return false;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) {
        const MagVoice* v = &state->voices[i];
        if (!memchr(v->file, 0, 256) || v->bus < 0 || v->bus > 3 || !MagBoolAt(&v->loop) || v->gain < 0 || v->gain > 1000 ||
            v->layer < 0 || v->layer > 4 || v->flags < 0 || v->flags >= MAG_VOICE_LINE * 2 ||
            (v->pitch && (v->pitch < 50 || v->pitch > 150)) || v->delay < 0 || v->delay > 3600 || !isfinite(v->x) ||
            !isfinite(v->y) || !isfinite(v->radius) || v->radius < 0 || v->radius > 100000)
            return false;
        if (v->file[0]) {
            int asset = MagLoadSound(v->file);
            if (asset < 0 || !v->serial || v->serial > state->serial || v->position >= mag_sounds[asset].frames) return false;
        }
    }
    return true;
}
