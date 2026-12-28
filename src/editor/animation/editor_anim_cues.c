// Kareye bagli ses/efekt, vurus izi ve uzayan silah kayitlari (Eksikler 5; motor: animag.c 'cue', 'hit', 'stretch', spots.c).
// Yazma tek yerden: EdAnimCuesWrite karenin butun kayitlarini, EdAnimHitWrite karakterin vurus izini, EdAnimStretchWrite klibin
// uzayan silahini yazar; hepsi EdAnimRecord ile (motor dogrular, ortak geri al).
#define ED_CUES 4 // panelde bir karenin en cok kaydi
static const char* EdAnimClipWord(const MagAnimSet* set, int clip) {
    return clip < MAG_ANIM_COUNT ? mag_anim_names[clip] : set->custom_names[clip - MAG_ANIM_COUNT];
}
// Karenin kayitlari, dosyadaki sirayla.
static int EdAnimCuesAt(const MagAnimSet* set, int clip, int frame, MagAnimCue* out, int cap) {
    int n = 0;
    for (int i = 0; i < set->cue_count && n < cap; ++i)
        if (set->cues[i].clip == clip && set->cues[i].frame == frame) out[n++] = set->cues[i];
    return n;
}
static bool EdCueWords(const MagAnimCue* c, bool where, char* out, size_t cap, size_t* at) {
    static const char* const places[3] = {"feet", "center", "hand"};
    bool ok = true;
    if (c->sound[0]) ok = AseAppend(out, cap, at, " sound %s", c->sound);
    if (c->effect[0]) {
        ok = ok && AseAppend(out, cap, at, " effect %s", c->effect);
        if (where && c->at != MAG_CUE_FEET) ok = ok && AseAppend(out, cap, at, " at %s", places[c->at]);
        if (c->turn) ok = ok && AseAppend(out, cap, at, " turn");
    }
    return ok;
}
// Karenin kayitlari list olur (sesi de efekti de olmayan dusuluyor; n 0: hepsi silinir).
static bool EdAnimCuesWrite(int anim, const MagAnimSet* set, int clip, int frame, const MagAnimCue* list, int n) {
    char key[48], text[ED_CUES * 220] = "";
    size_t at = 0;
    snprintf(key, sizeof(key), "cue %s %d", EdAnimClipWord(set, clip), frame);
    for (int i = 0; i < n; ++i) {
        if (!list[i].sound[0] && !list[i].effect[0]) continue;
        if (!AseAppend(text, sizeof(text), &at, "%s%s", at ? "\n" : "", key) || !EdCueWords(&list[i], true, text, sizeof(text), &at))
            return EdFail("Kare kaydı çok uzun.");
    }
    return EdAnimRecord(anim, key, text[0] ? text : NULL);
}
static bool EdAnimHitWrite(int anim, const MagAnimCue* hit) {
    char text[200] = "hit";
    size_t at = 3;
    if (!EdCueWords(hit, false, text, sizeof(text), &at)) return EdFail("Kayıt çok uzun.");
    return EdAnimRecord(anim, "hit", at > 3 ? text : NULL);
}
static const MagAnimStretch* EdAnimStretchAt(const MagAnimSet* set, int clip) {
    for (int i = 0; i < set->stretch_count; ++i)
        if (set->stretch[i].clip == clip) return &set->stretch[i];
    return NULL;
}
// s NULL ya da parcasiz: klibin uzayan silahi kalkar. Varsayilan degerler yazilmaz.
static bool EdAnimStretchWrite(int anim, const MagAnimSet* set, int clip, const MagAnimStretch* s) {
    char key[48], text[300] = "";
    size_t at = 0;
    snprintf(key, sizeof(key), "stretch %s", EdAnimClipWord(set, clip));
    if (!s || !s->part[0]) return EdAnimRecord(anim, key, NULL);
    bool ok = AseAppend(text, sizeof(text), &at, "%s %s", key, s->part);
    if (s->tip[0]) ok = ok && AseAppend(text, sizeof(text), &at, " tip %s", s->tip);
    if (s->reach > 0) ok = ok && AseAppend(text, sizeof(text), &at, " reach %d", s->reach);
    if (s->from > 0) ok = ok && AseAppend(text, sizeof(text), &at, " from %d", s->from);
    if (s->to >= 0) ok = ok && AseAppend(text, sizeof(text), &at, " to %d", s->to);
    if (s->out != 120) ok = ok && AseAppend(text, sizeof(text), &at, " out %d", s->out);
    if (s->back != 120) ok = ok && AseAppend(text, sizeof(text), &at, " back %d", s->back);
    return (ok || EdFail("Kayıt çok uzun.")) && EdAnimRecord(anim, key, text);
}
// Takili parcalar (28.4): butun 'wear' satirlari listenin sirasiyla birlikte yazilir; varsayilan degerler yazilmaz.
static const char* const ed_wear_places[4] = {"pivot", "hand", "foot", "center"}; // MagAnimWear.at sirasi
static bool EdAnimWearWrite(int anim, const MagAnimWear* list, int n) {
    static char text[MAG_WEAR_MAX * 260];
    size_t at = 0;
    if (n > MAG_WEAR_MAX) return EdFail("En fazla 16 takılı parça.");
    text[0] = 0;
    for (int i = 0; i < n; ++i) {
        const MagAnimWear* k = &list[i];
        bool ok = AseAppend(text, sizeof(text), &at, "%swear %s", i ? "\n" : "", k->picture);
        if (!k->sheet && k->at != MAG_WEAR_CENTER) ok = ok && AseAppend(text, sizeof(text), &at, " at %s", ed_wear_places[k->at]);
        if (k->x) ok = ok && AseAppend(text, sizeof(text), &at, " x %d", k->x);
        if (k->y) ok = ok && AseAppend(text, sizeof(text), &at, " y %d", k->y);
        if (k->dir >= 0) ok = ok && AseAppend(text, sizeof(text), &at, " dir %s", mag_direction8_names[k->dir]);
        if (k->behind) ok = ok && AseAppend(text, sizeof(text), &at, " behind");
        if (k->sheet) ok = ok && AseAppend(text, sizeof(text), &at, " sheet");
        if (k->when[0]) ok = ok && AseAppend(text, sizeof(text), &at, " when %s", k->when);
        if (!ok) return EdFail("Kayıt çok uzun.");
    }
    return EdAnimRecord(anim, "wear", n ? text : NULL);
}
