// Seviye tasarimcisi: tam duzenleme modeli (Asama 25.4c). Odanin her kaydi ekrandan degisir: oda olcusu, rengi, baslangic
// noktasi, basligi, duvarlari, dunya yeri, gecis, muzik ve katmanlari, zemin, tilemap; nesnenin adi, yeri, kutusu, rengi,
// gorseli, olcegi, donmesi, aynasi, yuksekligi, katmani, gorunurlugu, olaylari ve davranis kayitlari (konusma, mini oyun,
// belge, saklanma, kayit noktasi, isik); kapinin yani, yeri, hedefi, kullanim olayi ve kilidi; alanin adi, olaylari ve
// zemini; yaratigin adi, sablonu ve kovalamasi. Her islem acik oda belgesinde tek Geri al adimidir.

// --- Satir yardimcilari ---------------------------------------------------------------------------------------------
// Ekstra kaydin satiri (yorum dahil) ve kelimeleri.
static bool EdLvRowText(int row, char* out, size_t cap) {
    int r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (r == row) {
            if (n >= cap) n = cap - 1;
            memcpy(out, p, n);
            out[n] = 0;
            return true;
        }
        if (!end) break;
        p = end + 1;
    }
    return false;
}
// Ilk iki kelimesi uyan satir (w1 NULL: yalniz ilk kelime). Donus: satir ya da -1.
static int EdLvFindRow(const char* w0, const char* w1) {
    int r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (n < sizeof(line)) {
            memcpy(line, p, n);
            line[n] = 0;
            int c = EdWords(line, copy, sizeof(copy), w);
            if (c >= 1 && !strcmp(w[0], w0) && (!w1 || (c >= 2 && !strcmp(w[1], w1)))) return r;
        }
        if (!end) break;
        p = end + 1;
    }
    return -1;
}
// Satiri degistir (row < 0: ekle); line NULL ya da bos: sil.
static bool EdLvPutRow(int row, const char* line) {
    char next[ED_EXTRAS_BYTES];
    bool remove = !line || !line[0];
    if (row < 0 && remove) return true;
    bool ok = row < 0 ? EdRewrite(ed.extras, -1, NULL, NULL, NULL, NULL, line, next, sizeof(next))
                      : EdRewrite(ed.extras, row, remove ? NULL : line, NULL, NULL, NULL, NULL, next, sizeof(next));
    return ok && EdCommitExtras(next);
}
// Anahtarli kayit: (w0, w1) satiri varsa degisir, yoksa eklenir; line bos: silinir.
static bool EdLvSetKeyed(const char* w0, const char* w1, const char* line) {
    return EdLvPutRow(EdLvFindRow(w0, w1), line);
}
// Satirin n. kelimesi (yoksa bos).
static void EdLvWordOf(int row, int index, char* out, size_t cap) {
    char line[512], copy[512], *w[ED_WORDS];
    out[0] = 0;
    if (row >= 0 && EdLvRowText(row, line, sizeof(line)) && EdWords(line, copy, sizeof(copy), w) > index)
        strcpy_s(out, cap, w[index]);
}
// Satirda bir anahtar kelimeden sonraki kelime ("time 5", "done Olay").
static void EdLvAfterWord(int row, const char* key, char* out, size_t cap) {
    char line[512], copy[512], *w[ED_WORDS];
    out[0] = 0;
    if (row < 0 || !EdLvRowText(row, line, sizeof(line))) return;
    int n = EdWords(line, copy, sizeof(copy), w);
    for (int k = 2; k + 1 < n; ++k)
        if (!strcmp(w[k], key)) strncpy_s(out, cap, w[k + 1], _TRUNCATE);
}

// --- Oda ------------------------------------------------------------------------------------------------------------
// Olcu, arka plan rengi ve oyuncunun baslangic noktasi (room kaydi). Nesneler odanin icinde kalmali.
static bool EdLvSetRoomShape(int w, int h, u32 color, int spawn_x, int spawn_y) {
    if (w < 64 || h < 64 || w > 100000 || h > 100000) return EdFail("Oda ölçüsü 64..100000.");
    MagLayout next = ed.doc;
    next.width = w;
    next.height = h;
    next.background = color & 0xFFFFFF;
    next.x = spawn_x;
    next.y = spawn_y;
    for (int i = 0; i < next.count; ++i)
        if (next.props[i].x + next.props[i].w > w || next.props[i].y + next.props[i].d > h)
            return EdFail("Oda bu ölçüde nesneleri dışarıda bırakır; önce nesneleri taşı.");
    return EdCommit(&next);
}
static bool EdLvSetTitle(const char* title) {
    char next[ED_EXTRAS_BYTES];
    return EdTitleText(title, next, sizeof(next)) && EdCommitExtras(next);
}
// Tek kayitli oda kelimesinin degerleri ("position 0 0", "fade 1", "music @sound.x", "transition wipe", "floor tas",
// "tiles tilemaps/x.mag", "map 2 1"). Bos deger kaydi siler.
static void EdLvRoomText(const char* word, char* out, size_t cap) {
    char line[512];
    out[0] = 0;
    int row = EdLvFindRow(word, NULL);
    if (row >= 0 && EdLvRowText(row, line, sizeof(line))) {
        char* hash = strchr(line, '#');
        if (hash) *hash = 0;
        const char* v = line + strlen(word);
        while (*v == ' ' || *v == '\t') ++v;
        strncpy_s(out, cap, v, _TRUNCATE);
        size_t n = strlen(out);
        while (n && (out[n - 1] == ' ' || out[n - 1] == '\r' || out[n - 1] == '\t')) out[--n] = 0;
    }
}
static bool EdLvSetRoomText(const char* word, const char* value) {
    char line[300];
    if (value && value[0]) sprintf_s(line, sizeof(line), "%s %s", word, value);
    return EdLvSetKeyed(word, NULL, value && value[0] ? line : NULL);
}
// "look grade @image.x [yuzde]" gibi iki kelimeli anahtarli oda kayitlari.
static void EdLvLookText(const char* key, char* out, size_t cap) {
    char a[64] = "", b[64] = "";
    int row = EdLvFindRow("look", key);
    EdLvWordOf(row, 2, a, sizeof(a));
    EdLvWordOf(row, 3, b, sizeof(b));
    sprintf_s(out, cap, "%s%s%s", a, b[0] ? " " : "", b);
}
// Muzik katmanlari: "music_layer @sound.x esik" (en cok 4).
static int EdLvMusicLayers(int* rows, char refs[][64], int* levels, int cap) {
    int n = 0, r = 0;
    for (const char* p = ed.extras; *p && n < cap; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            if (EdWords(line, copy, sizeof(copy), w) == 3 && !strcmp(w[0], "music_layer")) {
                rows[n] = r;
                strcpy_s(refs[n], 64, w[1]);
                levels[n++] = atoi(w[2]);
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return n;
}

// Odanin haritadaki isaretleri (Eksikler 9): "mark @image.x X% Y% [bayrak|!bayrak]" satirlari.
typedef struct {
    int row, x, y; // x, y: odanin yuzdesi
    char image[64], flag[48];
} EdMapMark;
static int EdLvMarks(EdMapMark* out, int cap) {
    int n = 0, r = 0;
    for (const char* p = ed.extras; *p && n < cap; ++r) {
        const char* end = strchr(p, '\n');
        const size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            const int c = EdWords(line, copy, sizeof(copy), w);
            if ((c == 4 || c == 5) && !strcmp(w[0], "mark")) {
                memset(&out[n], 0, sizeof(out[n]));
                out[n].row = r, out[n].x = atoi(w[2]), out[n].y = atoi(w[3]);
                strncpy_s(out[n].image, sizeof(out[n].image), w[1], _TRUNCATE);
                strncpy_s(out[n].flag, sizeof(out[n].flag), c == 5 ? w[4] : "", _TRUNCATE);
                ++n;
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return n;
}
static bool EdLvSetMark(int row, const char* image, int x, int y, const char* flag) { // row < 0 ekler; image NULL siler
    char line[192];
    if (image) {
        const int a = EdFindAsset(image);
        if (a < 0 || ed.project.entries[a].type != MAG_CONTENT_IMAGE) return EdFail("İşaret için bir görsel seç.");
        if (x < 0 || x > 100 || y < 0 || y > 100) return EdFail("İşaretin yeri 0..100 (odanın yüzdesi).");
        if (flag && flag[0] && MagGameValueId(flag + (flag[0] == '!')) < 0) return EdFail("Bayrak bulunamadı.");
        snprintf(line, sizeof(line), "mark %s %d %d%s%s", image, x, y, flag && flag[0] ? " " : "", flag ? flag : "");
    }
    return EdLvPutRow(row, image ? line : NULL) && EdLvSave();
}

// --- Nesne ----------------------------------------------------------------------------------------------------------
static int EdLvPropIndex(const char* name) {
    for (int i = 0; i < ed.doc.count; ++i)
        if (!strcmp(ed.doc.props[i].name, name)) return i;
    return -1;
}
// "set ad ozellik deger" kaydinin degeri (yoksa fallback).
static f32 EdLvPropValue(const char* name, const char* property, f32 fallback) {
    int r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            if (EdWords(line, copy, sizeof(copy), w) == 4 && !strcmp(w[0], "set") && !strcmp(w[1], name) &&
                !strcmp(w[2], property))
                return !strcmp(property, "color") && strlen(w[3]) == 6 ? (f32)strtoul(w[3], NULL, 16) : (f32)atof(w[3]);
        }
        if (!end) break;
        p = end + 1;
    }
    return fallback;
}
// Ozelligi yaz; varsayilana donunce kayit silinir.
static bool EdLvSetPropValue(const char* name, const char* property, f32 value, f32 fallback) {
    int row = -1, r = 0;
    for (const char* p = ed.extras; *p && row < 0; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            if (EdWords(line, copy, sizeof(copy), w) == 4 && !strcmp(w[0], "set") && !strcmp(w[1], name) &&
                !strcmp(w[2], property))
                row = r;
        }
        if (!end) break;
        p = end + 1;
    }
    char line[128];
    if (!strcmp(property, "color"))
        sprintf_s(line, sizeof(line), "set %s color %06X", name, (u32)value & 0xFFFFFF);
    else
        sprintf_s(line, sizeof(line), "set %s %s %g", name, property, (double)value);
    return EdLvPutRow(row, fabsf(value - fallback) < 0.0001f ? NULL : line);
}
// Kutunun dunyadaki yeri: olcek kutuyu da buyutur (motor: alt orta sabit, MagPropScale).
static void EdLvPropBox(int index, f32* x, f32* y, f32* w, f32* d) {
    const MagLayoutProp* p = &ed.doc.props[index];
    f32 s = EdLvPropScale(p->name);
    *w = (f32)p->w * s;
    *d = (f32)p->d * s;
    *x = (f32)p->x + ((f32)p->w - *w) * 0.5f;
    *y = (f32)p->y + (f32)p->d - *d;
}
// Gorselin dunyadaki dikdortgeni (motor: piksel olcegi x olcek; kutunun alt ortasina oturur). Gorsel yoksa false.
static bool EdLvSpriteRect(int index, f32* x, f32* y, f32* w, f32* h) {
    const MagLayoutProp* p = &ed.doc.props[index];
    const MagImage* im = p->sprite[0] ? MagImageAt(MagLoadImage(p->sprite)) : NULL;
    if (!im) return false;
    f32 s = mag_pixel_scale * EdLvPropScale(p->name), bx, by, bw, bd;
    EdLvPropBox(index, &bx, &by, &bw, &bd);
    *w = (f32)im->width * s;
    *h = (f32)im->height * s;
    *x = bx + bw * 0.5f - *w * 0.5f;
    *y = by + bd - *h;
    return true;
}
// Nesnenin yeri, kutusu, rengi ve gorseli (ad degismez).
static bool EdLvSetProp(int index, int x, int y, int w, int d, u32 color, const char* sprite) {
    if (index < 0 || index >= ed.doc.count) return EdFail("Nesne seçin.");
    if (sprite && sprite[0] && EdFindAsset(sprite) < 0) return EdFail("Görsel projede yok.");
    MagLayout next = ed.doc;
    MagLayoutProp* p = &next.props[index];
    p->x = x;
    p->y = y;
    p->w = w < 2 ? 2 : w;
    p->d = d < 2 ? 2 : d;
    p->color = color & 0xFFFFFF;
    if (sprite) strcpy_s(p->sprite, sizeof(p->sprite), sprite);
    return EdCommit(&next);
}
// Duvar susleri (25.4f): tamamen ust duvar bandinda duran nesneler (tablo, pencere, lamba) duvarin boyu degisince
// duvarin tabanina gore yerini korur (duvarla birlikte kayar).
static bool EdLvShiftWallDecor(int old_top, int new_top) {
    if (old_top == new_top || old_top <= 0) return true;
    MagLayout next = ed.doc;
    bool any = false;
    for (int i = 0; i < next.count; ++i) {
        MagLayoutProp* p = &next.props[i];
        if (p->y < 0 || p->y + p->d > old_top) continue;
        p->y += new_top - old_top;
        if (p->y < 0) p->y = 0;
        any = true;
    }
    return !any || EdCommit(&next);
}
// Davranis kayitlari: "talk ad @dialogue.x", "mini ad @mini.x [done E] [fail E] [cancel E]", "read ad @item.x",
// "hide ad", "savepoint ad [@item.x]", "light ad yaricap renk".
static void EdLvObjectRecord(const char* kind, const char* name, char* out, size_t cap) {
    char line[512];
    out[0] = 0;
    int row = EdLvFindRow(kind, name);
    if (row >= 0 && EdLvRowText(row, line, sizeof(line))) {
        char* hash = strchr(line, '#');
        if (hash) *hash = 0;
        const char* v = line + strlen(kind);
        while (*v == ' ') ++v;
        v += strlen(name);
        while (*v == ' ') ++v;
        strcpy_s(out, cap, v);
        size_t n = strlen(out);
        while (n && (out[n - 1] == ' ' || out[n - 1] == '\r')) out[--n] = 0;
        if (!out[0]) strcpy_s(out, cap, "on"); // "hide ad" gibi bos kayit: var
    }
}
static bool EdLvSetObjectRecord(const char* kind, const char* name, const char* rest) {
    char line[300];
    if (rest) sprintf_s(line, sizeof(line), "%s %s%s%s", kind, name, rest[0] ? " " : "", rest);
    return EdLvSetKeyed(kind, name, rest ? line : NULL);
}
// Ad uygun mu ve bu odada bos mu (nesne, alan, yaratik).
static bool EdLvNameFree(const char* name) {
    if (!MagLayoutName(name)) return EdFail("Ad: harf, rakam, _ ve - (en çok 31).");
    EdStructureRefresh();
    if (EdLvPropIndex(name) >= 0 || EdNameTaken(name, -1)) return EdFail("Bu ad odada kullanılıyor.");
    for (int i = 0; i < ed_area_count; ++i)
        if (!strcmp(ed_areas[i].name, name)) return EdFail("Bu ad odada kullanılıyor.");
    return true;
}
// Yeniden adlandir: tanim ve odadaki bütün basvurular (on, set, layer, talk, mini, read, hide, savepoint, light, chase).
static bool EdCineRenameObject(const char* from, const char* to); // cinema/editor_cinema.c
static bool EdLvRename(const char* from, const char* to) {
    if (!strcmp(from, to)) return true;
    if (!EdLvNameFree(to)) return false;
    MagLayout next = ed.doc;
    for (int i = 0; i < next.count; ++i)
        if (!strcmp(next.props[i].name, from)) strcpy_s(next.props[i].name, 32, to);
    static char extras[ED_EXTRAS_BYTES];
    size_t at = 0;
    extras[0] = 0;
    for (const char* p = ed.extras; *p;) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS], out[600];
        if (len >= sizeof(line)) return EdFail("Oda kaydı çok uzun.");
        memcpy(line, p, len);
        line[len] = 0;
        int n = EdWords(line, copy, sizeof(copy), w);
        bool defines = n >= 2 && (!strcmp(w[0], "area") || !strcmp(w[0], "spawn"));
        bool ref = n >= 2 && EdNameRecord(w[0]);
        const char* put = line;
        if (defines || ref) {
            size_t m = 0;
            out[0] = 0;
            bool changed = false;
            for (int k = 0; k < n; ++k) {
                bool slot = k >= 1 && EdNameSlot(w, k);
                const char* word = slot && !strcmp(w[k], from) ? to : w[k];
                changed |= word != w[k];
                int c = sprintf_s(out + m, sizeof(out) - m, "%s%s", k ? " " : "", word);
                if (c < 0) return EdFail("Oda kaydı çok uzun.");
                m += (size_t)c;
            }
            const char* comment = strchr(line, '#');
            if (changed && comment && sprintf_s(out + m, sizeof(out) - m, " %s", comment) < 0)
                return EdFail("Oda kaydı çok uzun.");
            if (changed) put = out;
        }
        size_t l = strlen(put);
        if (at + l + 2 >= sizeof(extras)) return EdFail("Oda kayıtları 64 KB sınırını aştı.");
        memcpy(extras + at, put, l);
        at += l;
        extras[at++] = '\n';
        extras[at] = 0;
        if (!end) break;
        p = end + 1;
    }
    return EdCommitAll(&next, extras) && EdTwinRename(from, to) && EdCineRenameObject(from, to);
}
// Nesnenin olay baglantisi ("on ad tur Olay"); bos: kaldir.
static void EdLvEvent(const char* name, const char* kind, char* out, size_t cap) {
    out[0] = 0;
    int r = 0;
    for (const char* p = ed.extras; *p; ++r) {
        const char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char line[512], copy[512], *w[ED_WORDS];
        if (len < sizeof(line)) {
            memcpy(line, p, len);
            line[len] = 0;
            if (EdWords(line, copy, sizeof(copy), w) == 4 && !strcmp(w[0], "on") && !strcmp(w[1], name) && !strcmp(w[2], kind))
                strcpy_s(out, cap, w[3]);
        }
        if (!end) break;
        p = end + 1;
    }
}

// --- Kovalama (yaratik) ---------------------------------------------------------------------------------------------
// "chase dusman tetik [escape alan] [time N] [done E] [caught E]"
typedef struct {
    bool on;
    char trigger[32], escape[32], done[64], caught[64];
    int time;
} EdChase;
static EdChase EdLvChase(const char* enemy) {
    EdChase c = {0};
    int row = EdLvFindRow("chase", enemy);
    if (row < 0) return c;
    char t[16];
    c.on = true;
    EdLvWordOf(row, 2, c.trigger, sizeof(c.trigger));
    EdLvAfterWord(row, "escape", c.escape, sizeof(c.escape));
    EdLvAfterWord(row, "time", t, sizeof(t));
    c.time = atoi(t);
    EdLvAfterWord(row, "done", c.done, sizeof(c.done));
    EdLvAfterWord(row, "caught", c.caught, sizeof(c.caught));
    return c;
}
static bool EdLvSetChase(const char* enemy, const EdChase* c) {
    if (!c->on) return EdLvSetKeyed("chase", enemy, NULL);
    if (!c->trigger[0]) return EdFail("Kovalama için tetik alanı seçin.");
    char line[300];
    int at = sprintf_s(line, sizeof(line), "chase %s %s", enemy, c->trigger);
    if (c->escape[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " escape %s", c->escape);
    if (c->time > 0) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " time %d", c->time);
    if (c->done[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " done %s", c->done);
    if (c->caught[0]) sprintf_s(line + at, sizeof(line) - (size_t)at, " caught %s", c->caught);
    return EdLvSetKeyed("chase", enemy, line);
}

// --- Gecis ve engel (Eksikler 4) --------------------------------------------------------------------------------------
// Cukur: "pit alan [damage N] [fall Olay]"; damage -1: projenin hasari (ayar fall_damage).
typedef struct {
    bool on;
    int damage;
    char event[48];
} EdPit;
static EdPit EdLvPit(const char* area) {
    EdPit p = {false, -1, ""};
    int row = EdLvFindRow("pit", area);
    if (row < 0) return p;
    char t[16];
    p.on = true;
    EdLvAfterWord(row, "damage", t, sizeof(t));
    if (t[0]) p.damage = atoi(t);
    EdLvAfterWord(row, "fall", p.event, sizeof(p.event));
    return p;
}
static bool EdLvSetPit(const char* area, const EdPit* p) {
    char line[160];
    int at = sprintf_s(line, sizeof(line), "pit %s", area);
    if (p->damage >= 0) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " damage %d", p->damage);
    if (p->event[0]) sprintf_s(line + at, sizeof(line) - (size_t)at, " fall %s", p->event);
    return EdLvSetKeyed("pit", area, p->on ? line : NULL);
}
// Kirilabilir nesne: "break ad can [effect AD|none] [sound @sound.x] [broken @image.x] [keep]".
typedef struct {
    bool on, keep;
    int health;
    char effect[72], sound[72], broken[72]; // effect "" : moloz (varsayilan), "none": yok, "@anim.x": efekt animasyonu
} EdBreak;
static EdBreak EdLvBreak(const char* name) {
    EdBreak b = {false, false, 20, "", "", ""};
    char line[512], copy[512], *w[ED_WORDS];
    int row = EdLvFindRow("break", name);
    if (row < 0 || !EdLvRowText(row, line, sizeof(line))) return b;
    int n = EdWords(line, copy, sizeof(copy), w);
    b.on = true;
    if (n >= 3) b.health = atoi(w[2]);
    for (int k = 3; k < n; ++k)
        if (!strcmp(w[k], "keep")) b.keep = true;
    EdLvAfterWord(row, "effect", b.effect, sizeof(b.effect));
    EdLvAfterWord(row, "sound", b.sound, sizeof(b.sound));
    EdLvAfterWord(row, "broken", b.broken, sizeof(b.broken));
    return b;
}
static bool EdLvSetBreak(const char* name, const EdBreak* b) {
    char line[400];
    int at = sprintf_s(line, sizeof(line), "break %s %d", name, b->health < 1 ? 1 : b->health);
    if (b->effect[0] && strcmp(b->effect, "debris")) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " effect %s", b->effect);
    if (b->sound[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " sound %s", b->sound);
    if (b->broken[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " broken %s", b->broken);
    if (b->keep) sprintf_s(line + at, sizeof(line) - (size_t)at, " keep");
    return EdLvSetKeyed("break", name, b->on ? line : NULL);
}
// Kacis yolu: "flee dusman yaricap x y [x y ...] [done Olay]" (duraklar ayak kutusunun sol ustu, en cok 16).
typedef struct {
    bool on;
    int radius, count, x[MAG_FLEE_POINTS], y[MAG_FLEE_POINTS];
    char done[48];
} EdFlee;
static EdFlee EdLvFlee(const char* enemy) {
    EdFlee f = {false, 220};
    char line[512], copy[512], *w[ED_WORDS];
    int row = EdLvFindRow("flee", enemy);
    if (row < 0 || !EdLvRowText(row, line, sizeof(line))) return f;
    int n = EdWords(line, copy, sizeof(copy), w);
    f.on = true;
    if (n >= 3) f.radius = atoi(w[2]);
    for (int k = 3; k + 1 < n && strcmp(w[k], "done") && f.count < MAG_FLEE_POINTS; k += 2)
        f.x[f.count] = atoi(w[k]), f.y[f.count++] = atoi(w[k + 1]);
    EdLvAfterWord(row, "done", f.done, sizeof(f.done));
    return f;
}
static bool EdLvSetFlee(const char* enemy, const EdFlee* f) {
    if (!f->on) return EdLvSetKeyed("flee", enemy, NULL);
    if (f->count < 1) return EdFail("Kaçış yolunda en az bir durak olmalı.");
    char line[400];
    int at = sprintf_s(line, sizeof(line), "flee %s %d", enemy, f->radius < 1 ? 1 : f->radius);
    for (int k = 0; k < f->count; ++k) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " %d %d", f->x[k], f->y[k]);
    if (f->done[0]) sprintf_s(line + at, sizeof(line) - (size_t)at, " done %s", f->done);
    return EdLvSetKeyed("flee", enemy, line);
}
