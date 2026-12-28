// Kare animasyonunun denetimi kare kare (27.8e): projedeki herhangi bir sayfali animasyon (Aseprite, Codex teslimi, 3B manken
// pisirimi) sayfa gorseliyle birlikte okunur ve bulgular klip/yon/kare olarak listelenir; animator listeyi gosterir, tiklayinca
// onizleme o kareye gider ve hatali kare isaretlenir. Kurallar AseCheck ile ayni (27.8c):
// - yari saydam piksel (ayar 'art painted' ise bakilmaz), - palet disi renk (ayar 'anim_palette @image.x'),
// - kopuk parca (ana govdeden ayri 3+ piksel; ozel kliplerde bakilmaz: efekt olabilir),
// - taban kaymasi (bekleme/yurume/kosu, bir yonun karelerinde en alt dolu satir 1 pikselden cok oynuyor).
enum { ED_CHECK_SOFT, ED_CHECK_PALETTE, ED_CHECK_PIECE, ED_CHECK_BASE };
typedef struct {
    int clip; // durum (0..MAG_ANIM_COUNT-1) ya da MAG_ANIM_COUNT + ozel klip sirasi
    int dir, frame; // frame: -1 butun yon (taban kaymasi)
    int kind;
    char text[96];
} EdCheckFinding;
enum { ED_CHECK_MAX = 64 };
static EdCheckFinding ed_check[ED_CHECK_MAX];
static int ed_check_count, ed_check_total, ed_check_anim = -1;
static unsigned ed_check_revision;
static const char* ed_check_dirs[8] = {"aşağı", "sol", "sağ", "yukarı", "sol-aşağı", "sağ-aşağı", "sol-yukarı", "sağ-yukarı"};
// Klibin adi (durum ya da ozel klip).
static const char* EdCheckClipName(const MagAnimSet* set, int clip) {
    return clip < MAG_ANIM_COUNT ? mag_anim_names[clip] : set->custom_names[clip - MAG_ANIM_COUNT];
}
static const MagAnimClip* EdCheckClip(const MagAnimSet* set, int clip) {
    return clip < MAG_ANIM_COUNT ? &set->clips[clip] : &set->customs[clip - MAG_ANIM_COUNT];
}
static void EdCheckAdd(const MagAnimSet* set, int clip, int dir, int frame, int kind, const char* what) {
    ++ed_check_total;
    if (ed_check_count >= ED_CHECK_MAX) return;
    EdCheckFinding* f = &ed_check[ed_check_count++];
    f->clip = clip, f->dir = dir, f->frame = frame, f->kind = kind;
    if (frame >= 0)
        snprintf(f->text, sizeof(f->text), "%s %s %d. kare: %s", EdCheckClipName(set, clip), ed_check_dirs[dir & 7], frame + 1, what);
    else
        snprintf(f->text, sizeof(f->text), "%s %s: %s", EdCheckClipName(set, clip), ed_check_dirs[dir & 7], what);
}
// Hucrenin pikselleri cell'e (w x h).
static void EdCheckCell(const MagImage* im, int x0, int y0, int w, int h, u32* cell) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int sx = x0 + x, sy = y0 + y;
            cell[y * w + x] = sx < im->width && sy < im->height ? im->pixels[(size_t)sy * im->width + sx] : 0;
        }
}
// Animasyonu denetler (onbellek: ayni animasyon ve ed_revision). Donus: bulgu sayisi (-1: okunamadi ya da sayfasiz).
static int EdAnimCheck(int anim) {
    if (anim == ed_check_anim && ed_check_revision == ed_revision) return ed_check_total;
    ed_check_anim = anim;
    ed_check_revision = ed_revision;
    ed_check_count = ed_check_total = 0;
    static MagAnimSet set;
    static char text[EX_BYTES];
    char image_ref[256];
    if (anim < 0 || anim >= ed.project.count || ed.project.entries[anim].type != MAG_CONTENT_ANIMATION ||
        !MagReadDataText(ed.project.entries[anim].file, text, sizeof(text)) || !MagParseAnim(text, &set, image_ref))
        return ed_check_total = -1;
    int image = MagLoadImage(image_ref);
    const MagImage* im = image >= 0 ? MagImageAt(image) : NULL;
    if (!im || set.width <= 0 || set.height <= 0 || set.width * set.height > 1024 * 1024) return ed_check_total = -1;
    char art[16] = "", palette_ref[96] = "";
    bool painted = EdSettingValue("art", art, sizeof(art)) && !strcmp(art, "painted");
    static u32 palette[256];
    int colors = 0;
    if (EdSettingValue("anim_palette", palette_ref, sizeof(palette_ref))) {
        int pi = MagLoadImage(palette_ref);
        const MagImage* p = pi >= 0 ? MagImageAt(pi) : NULL;
        for (int i = 0; p && i < p->width * p->height && colors < 256; ++i) {
            u32 c = p->pixels[i];
            if ((c >> 24) < 128) continue;
            bool seen = false;
            for (int k = 0; k < colors && !seen; ++k) seen = palette[k] == (c & 0xFFFFFF);
            if (!seen) palette[colors++] = c & 0xFFFFFF;
        }
    }
    int dirs = set.directions ? set.directions : 4, w = set.width, h = set.height;
    u32* cell = malloc((size_t)w * h * 4);
    if (!cell) return ed_check_total = -1;
    for (int clip = 0; clip < MAG_ANIM_COUNT + set.custom_count; ++clip) {
        const MagAnimClip* c = EdCheckClip(&set, clip);
        if (!c->defined) continue;
        int rows = dirs == 1 ? 1 : MagClipRows(&set, c); // rows=1/4 klipler
        for (int d = 0; d < rows; ++d) {
            int low_min = 1 << 30, low_max = -1;
            for (int fr = 0; fr < c->count; ++fr) {
                EdCheckCell(im, (c->column + fr) * w, (c->row + d) * h, w, h, cell);
                bool soft = false, foreign = false;
                int low = -1;
                for (int i = 0; i < w * h; ++i) {
                    u32 a = cell[i] >> 24;
                    if (a && a < 255) soft = true;
                    if (colors && a >= 128) {
                        bool in = false;
                        for (int k = 0; k < colors && !in; ++k) in = palette[k] == (cell[i] & 0xFFFFFF);
                        if (!in) foreign = true;
                    }
                    if (a >= 128) low = i / w;
                }
                if (low >= 0) {
                    if (low < low_min) low_min = low;
                    if (low > low_max) low_max = low;
                }
                if (soft && !painted) EdCheckAdd(&set, clip, d, fr, ED_CHECK_SOFT, "yarı saydam piksel");
                if (foreign) EdCheckAdd(&set, clip, d, fr, ED_CHECK_PALETTE, "palet dışı renk");
                int largest = 0;
                if (clip < MAG_ANIM_COUNT && AseComponents(cell, w, h, &largest) > 1) EdCheckAdd(&set, clip, d, fr, ED_CHECK_PIECE, "kopuk parça");
            }
            if ((clip == MAG_ANIM_IDLE || clip == MAG_ANIM_WALK || clip == MAG_ANIM_RUN) && low_max - low_min > 1) {
                char what[48];
                snprintf(what, sizeof(what), "taban %d piksel oynuyor", low_max - low_min);
                EdCheckAdd(&set, clip, d, -1, ED_CHECK_BASE, what);
            }
        }
    }
    free(cell);
    return ed_check_total;
}
// Bu kare icin bulgu var mi (onizlemede isaret).
static bool EdCheckHas(int anim, int clip, int dir, int frame) {
    if (anim != ed_check_anim) return false;
    for (int i = 0; i < ed_check_count; ++i)
        if (ed_check[i].clip == clip && ed_check[i].dir == dir && (ed_check[i].frame == frame || ed_check[i].frame < 0)) return true;
    return false;
}
// --- Klip duzenleme (27.5d) ---------------------------------------------------------------------------------------------------
// Klibin adi (durum adi ya da ozel ad), fps'i ve dongusu degisir ya da klip silinir; adla bagli satirlar (event, time, point,
// variant) birlikte tasinir/silinir. Sonuc motorla dogrulanir (bekleme klibi kalmali), sonra yazilir (ortak geri al).
// new_name NULL: sil. fps <= 0: degismez. loop < 0: degismez.
static void EdFramesRenamed(int anim, const char* old_name, const char* new_name); // editor_anim_frames.c
static void EdPosesRenamed(int anim, const char* old_name, const char* new_name); // editor_poses.c
static bool EdAnimClipEdit(int anim, const char* old_name, const char* new_name, int fps, int loop) {
    static char text[EX_BYTES], out[EX_BYTES], copy[EX_BYTES];
    if (anim < 0 || anim >= ed.project.count || !MagReadDataText(ed.project.entries[anim].file, text, sizeof(text)))
        return EdFail("Animasyon okunamadı.");
    if (new_name && (!new_name[0] || strlen(new_name) >= 24 || strchr(new_name, ' '))) return EdFail("Klip adı: boşluksuz, en çok 23 harf.");
    size_t at = 0;
    bool found = false;
    out[0] = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char row[512];
        if (len >= sizeof(row)) return EdFail("Animasyon satırı çok uzun.");
        memcpy(row, p, len);
        row[len] = 0;
        if (len && row[len - 1] == '\r') row[--len] = 0;
        char words_copy[512], *w[24];
        int n = 0;
        strcpy_s(words_copy, sizeof(words_copy), row);
        char* ctx = NULL;
        for (char* t = strtok_s(words_copy, " \t", &ctx); t && n < 24; t = strtok_s(NULL, " \t", &ctx)) w[n++] = t;
        static const char* const bound[] = {"clip", "event", "time", "variant", "combo", "dash", "fx", "cue", "stretch"};
        int name_at = n >= 3 && !strcmp(w[0], "point") ? 2 : -1;
        for (int k = 0; k < (int)(sizeof(bound) / sizeof(bound[0])) && name_at < 0; ++k)
            if (n >= 2 && !strcmp(w[0], bound[k])) name_at = 1;
        bool hit = name_at >= 0 && !strcmp(w[name_at], old_name);
        bool custom_target = false; // ozel klibin cesidi olmaz: 'variant' satiri duser, digerleri tasinir
        if (new_name) {
            custom_target = true;
            for (int s = 0; s < MAG_ANIM_COUNT; ++s) custom_target = custom_target && strcmp(new_name, mag_anim_names[s]);
        }
        char rebuilt[512];
        if (hit && (!new_name || (custom_target && !strcmp(w[0], "variant")))) { // sil (ya da ozel klibe tasinamayan satir)
            if (!strcmp(w[0], "clip")) found = true;
        } else {
            const char* put = row;
            if (hit) {
                if (!strcmp(w[0], "clip")) found = true;
                size_t r = 0;
                rebuilt[0] = 0;
                for (int k = 0; k < n; ++k) {
                    const char* word = k == name_at ? new_name : w[k];
                    char num[16];
                    if (!strcmp(w[0], "clip") && k == 5 && fps > 0) sprintf_s(num, sizeof(num), "%d", fps), word = num;
                    if (!strcmp(w[0], "clip") && k == 6 && loop >= 0) word = loop ? "loop" : "once";
                    int m = sprintf_s(rebuilt + r, sizeof(rebuilt) - r, "%s%s", k ? " " : "", word);
                    if (m < 0) return EdFail("Animasyon satırı çok uzun.");
                    r += (size_t)m;
                }
                put = rebuilt;
            }
            if (!AseAppend(out, sizeof(out), &at, "%s\n", put)) return EdFail("Animasyon metni çok uzun.");
        }
        p = end ? end + 1 : p + len;
    }
    if (!found) return EdFail("Klip bulunamadı.");
    static MagAnimSet set;
    char sheet[256];
    strcpy_s(copy, sizeof(copy), out);
    if (!MagParseAnim(copy, &set, sheet)) return EdFail(new_name ? MagAnimationError() : "Bekleme klibi silinemez (her karakterde olmalı); önce başka bir klibi 'idle' yap.");
    wchar_t path[1024];
    if (!MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) || !EdWriteText(path, out)) return EdFail("Animasyon yazılamadı.");
    EdAnimCachesReset();
    ++ed_revision;
    EdFramesRenamed(anim, old_name, new_name);
    EdPosesRenamed(anim, old_name, new_name);
    return true;
}
