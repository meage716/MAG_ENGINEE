// Oyuncu seviye tuvalinde (23 Aralik 2026, kullanici istegi: "oyuncuyu gorup diger nesneler gibi buyutup kucultebileyim").
// Oyunun kullandigi animasyonun bekleme karesi (one bakan) baslangic noktasinda, oyundaki boyuyla cizilir. Boy iki yerden
// birine yazilir: animasyon varsa .animag 'scale YUZDE' (yalniz cizim; kutu, hiz ve kamera ayni kalir), animasyon yoksa ayar
// 'player_scale' (kutu baslangic noktasindan asagi ve saga buyur). Ikisi de butun odalarda gecerlidir; baslangic yeri odanindir.
// Animasyonun bekleme karesi (one bakan): sayfadaki yeri, ayak noktasi ve dolu pikselleri. Oyuncu ve yaratiklar ayni
// yoldan okunur (editor_creature.c).
typedef struct {
    int image, sx, sy, fw, fh, x0, y0, x1, y1;
    f32 px, py;
} EdStand;
static bool EdStandOf(const MagAnimSet* set, const char* sheet, EdStand* s) {
    memset(s, 0, sizeof(*s));
    s->image = MagLoadImage(sheet);
    const MagImage* im = MagImageAt(s->image);
    const MagAnimClip* idle = &set->clips[MAG_ANIM_IDLE];
    if (!im || !idle->defined) return false;
    int look = set->directions == 1 ? (set->facing ? set->facing : 2) : 0; // one bakar
    s->fw = set->width, s->fh = set->height;
    s->sx = idle->column * s->fw;
    s->sy = (set->directions == 1 ? idle->row : MagClipRow(set, idle, 0)) * s->fh;
    if (s->fw < 1 || s->fh < 1 || s->sx + s->fw > im->width || s->sy + s->fh > im->height) return false;
    const MagAnimPoint* pivot = MagAnimPointAt(set, MAG_POINT_PIVOT, MAG_ANIM_IDLE, look, 0);
    s->px = pivot ? (f32)pivot->x : (f32)s->fw * 0.5f;
    s->py = pivot ? (f32)pivot->y : (f32)s->fh;
    s->x0 = s->fw, s->y0 = s->fh;
    for (int y = 0; y < s->fh; ++y)
        for (int x = 0; x < s->fw; ++x)
            if ((im->pixels[(size_t)(s->sy + y) * (size_t)im->width + (size_t)(s->sx + x)] >> 24) >= 40) {
                if (x < s->x0) s->x0 = x;
                if (x >= s->x1) s->x1 = x + 1;
                if (y < s->y0) s->y0 = y;
                if (y >= s->y1) s->y1 = y + 1;
            }
    return s->x1 > s->x0; // bos kare: kutu
}
// Karenin (fx, fy) pikseli dolu mu (kenarda 2 piksel pay)?
static bool EdStandAt(const EdStand* s, int fx, int fy) {
    const MagImage* im = MagImageAt(s->image);
    if (!im) return false;
    for (int v = fy - 2; v <= fy + 2; ++v)
        for (int u = fx - 2; u <= fx + 2; ++u)
            if (u >= 0 && v >= 0 && u < s->fw && v < s->fh &&
                (im->pixels[(size_t)(s->sy + v) * (size_t)im->width + (size_t)(s->sx + u)] >> 24) >= 40)
                return true;
    return false;
}
typedef struct {
    int anim;   // proje icerigi (-1: animasyon yok, oyuncu renkli kutu)
    bool drawn; // bekleme karesi okunabildi
    EdStand stand; // bekleme karesi (x1, y1 haric; px, py ayak noktasi, kare pikseli)
    f32 body; // ayar player_scale
    int walk, run, noise; // ayarlar walk_speed, run_speed, run_noise
    u32 color;
    int palette; // ayar player_palette (28.4)
} EdPlayer;
static MagAnimSet ed_player_set; // buyuk
static EdPlayer ed_player;
static char ed_player_live[80]; // ayar yoksa: calisan onizlemede oyunun kendi verdigi animasyon ("@anim.x")
static bool ed_player_dirty = true;
// Ayar player_animation; yoksa betigin PlayerAnimation(...) cagrisi (calisan onizlemeden ogrenilir ve hatirlanir).
static int EdPlayerAnim(const char* setting) {
    if (setting[0]) return EdFindAsset(setting);
    return ed_player_live[0] ? EdFindAsset(ed_player_live) : -1;
}
static void EdPlayerLearn(void) {
    static wchar_t project[1024];
    if (wcscmp(project, ed_manifest_path)) { // baska proje
        wcscpy_s(project, 1024, ed_manifest_path);
        ed_player_live[0] = 0;
        ed_player_dirty = true;
    }
    if (ed_play_stage || !mag_player_pose.enabled || mag_player_pose.set < 0 || mag_player_pose.set >= mag_anim_set_count) return;
    int a = EdFindAsset(mag_anim_sets[mag_player_pose.set].file);
    if (a < 0 || (ed_player_live[0] && !strcmp(ed_player_live + 1, ed.project.entries[a].id))) return;
    snprintf(ed_player_live, sizeof(ed_player_live), "@%s", ed.project.entries[a].id);
    ed_player_dirty = true;
}
static int EdPlayerNumber(const char* key, int fallback) {
    char v[32];
    return EdSettingValue(key, v, sizeof(v)) && v[0] ? (int)(atof(v) + 0.5) : fallback;
}
static const EdPlayer* EdPlayerView(void) {
    static unsigned revision = 0xFFFFFFFFu;
    EdPlayerLearn();
    if (!ed_player_dirty && revision == ed_revision) return &ed_player;
    ed_player_dirty = false;
    revision = ed_revision;
    EdPlayer* p = &ed_player;
    memset(p, 0, sizeof(*p));
    char v[80];
    p->body = EdSettingValue("player_scale", v, sizeof(v)) && v[0] ? (f32)atof(v) : 1.0f;
    if (!(p->body >= 0.25f && p->body <= 8)) p->body = 1;
    p->walk = EdPlayerNumber("walk_speed", 240);
    p->run = EdPlayerNumber("run_speed", 420);
    p->noise = EdPlayerNumber("run_noise", 0);
    p->color = EdSettingValue("player_color", v, sizeof(v)) && strlen(v) == 6 ? (u32)strtoul(v, NULL, 16) : 0x6AE4DE;
    p->palette = EdPlayerNumber("player_palette", 0);
    if (!EdSettingValue("player_animation", v, sizeof(v))) v[0] = 0;
    p->anim = EdPlayerAnim(v);
    static char text[EX_BYTES];
    char sheet[256];
    if (p->anim < 0 || ed.project.entries[p->anim].type != MAG_CONTENT_ANIMATION) {
        p->anim = -1;
        return p;
    }
    if (!MagReadDataText(ed.project.entries[p->anim].file, text, sizeof(text)) || !MagParseAnim(text, &ed_player_set, sheet)) return p;
    p->drawn = EdStandOf(&ed_player_set, sheet, &p->stand);
    return p;
}
// Kare pikseli basina dunya pikseli (oyunun kendi hesabi).
static void EdPlayerPixel(f32* kx, f32* ky) {
    const EdPlayer* p = EdPlayerView();
    MagPoseScale(&ed_player_set, 30 * p->body, 40 * p->body, kx, ky);
}
// Oyuncunun gorunen dikdortgeni; (x, y) kutusunun sol ustu (odanin baslangic noktasi). Animasyon yoksa kutunun kendisi.
static void EdPlayerRect(f32 x, f32 y, f32* rx, f32* ry, f32* rw, f32* rh) {
    const EdPlayer* p = EdPlayerView();
    *rx = x, *ry = y, *rw = 30 * p->body, *rh = 40 * p->body;
    if (!p->drawn) return;
    f32 kx, ky, cx = x + 15 * p->body, feet = y + 40 * p->body;
    EdPlayerPixel(&kx, &ky);
    const EdStand* s = &p->stand;
    *rx = cx + ((f32)s->x0 - s->px) * kx;
    *ry = feet + ((f32)s->y0 - s->py) * ky;
    *rw = (f32)(s->x1 - s->x0) * kx;
    *rh = (f32)(s->y1 - s->y0) * ky;
}
// Dunya noktasi oyuncunun dolu bir pikselinde mi (kenarda 2 piksel pay)? Animasyon yoksa kutuda mi?
static bool EdPlayerAt(f32 x, f32 y, f32 wx, f32 wy) {
    const EdPlayer* p = EdPlayerView();
    if (wx >= x && wy >= y && wx < x + 30 * p->body && wy < y + 40 * p->body) return true;
    if (!p->drawn) return false;
    f32 kx, ky;
    EdPlayerPixel(&kx, &ky);
    return EdStandAt(&p->stand, (int)floorf((wx - x - 15 * p->body) / kx + p->stand.px),
                     (int)floorf((wy - y - 40 * p->body) / ky + p->stand.py));
}
// Boy yuzdesi: animasyonun 'scale' kaydi ya da ayar player_scale.
static int EdPlayerSize(void) {
    const EdPlayer* p = EdPlayerView();
    if (p->drawn) return ed_player_set.scale ? ed_player_set.scale : 100;
    return (int)(p->body * 100 + 0.5f);
}
static bool EdSetPlayerBody(int percent) {
    char v[16];
    snprintf(v, sizeof(v), "%g", (double)percent / 100.0);
    if (percent < 25 || percent > 800) return EdFail("Boy %25 ile %800 arasında olmalı.");
    return EdSetSettingKey("player_scale", percent == 100 ? NULL : v);
}
// Boy degisince onunla birlikte degisenler: karakter kuculurse ayni hizla kayar gibi yurur, atilmasi ve elle yazilan
// menzilleri buyuk kalir ('auto' menzil zaten cizimle kuculur). Yalniz projede yazili degerler, eski/yeni boy oraninda;
// hepsi boyla ayni geri alma adiminda. Kapatmak: oyuncu panelinde "Hiz ve menzil boyla birlikte" (kabuk ayari player_carry).
static bool ed_player_carry = true;
static char ed_player_carried[200]; // son boy degisiminde neler degisti ("yurume 480 → 312, ...")
static void EdCarried(const char* what, int from, int to) {
    size_t n = strlen(ed_player_carried);
    snprintf(ed_player_carried + n, sizeof(ed_player_carried) - n, "%s%s %d → %d", n ? ", " : "", what, from, to);
}
static bool EdCarrySettings(f32 k) {
    static const char* const keys[3] = {"walk_speed", "run_speed", "run_noise"};
    static const char* const names[3] = {"yürüme", "koşu", "ses"};
    for (int i = 0; i < 3; ++i) {
        int now = EdPlayerNumber(keys[i], 0), next = (int)((f32)now * k + 0.5f);
        char v[16];
        if (now <= 0) continue; // yazilmamis: motorun varsayilani kalir
        next = next < 1 ? 1 : next > (i == 2 ? 4000 : 10000) ? (i == 2 ? 4000 : 10000) : next;
        if (next == now) continue;
        snprintf(v, sizeof(v), "%d", next);
        if (!EdSetSettingKey(keys[i], v)) return false;
        EdCarried(names[i], now, next);
    }
    return true;
}
// .animag: dash distance= ve combo satirlarinda elle yazilan menziller (reach=, down= ...).
static bool EdCarryMelee(int anim, f32 k) {
    static char text[EX_BYTES], out[EX_BYTES], copy[EX_BYTES];
    static MagAnimSet set;
    static const char* const reach[9] = {"reach", "down", "left", "right", "up", "downleft", "downright", "upleft", "upright"};
    if (!EdAnimText(anim, text, sizeof(text))) return false;
    size_t at = 0;
    int changed = 0;
    for (const char* p = text; *p;) {
        const char* end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        int len = (int)(end - p);
        if (len && p[len - 1] == '\r') --len;
        bool dash = !strncmp(p, "dash ", 5), combo = !strncmp(p, "combo ", 6);
        for (int i = 0; i < len;) { // sozcuk sozcuk: bosluklar ve oteki degerler aynen
            int n = i;
            while (n < len && p[n] != ' ' && p[n] != '\t') ++n;
            const char* eq = memchr(p + i, '=', (size_t)(n - i));
            int key = eq ? (int)(eq - p) - i : 0;
            bool mine = dash && key == 8 && !strncmp(p + i, "distance", 8);
            for (int r = 0; r < 9 && combo && !mine; ++r) mine = key == (int)strlen(reach[r]) && !strncmp(p + i, reach[r], (size_t)key);
            if (mine) {
                int now = atoi(eq + 1), next = (int)((f32)now * k + 0.5f), high = dash ? 2048 : 4096;
                next = now <= 0 ? now : next < 1 ? 1 : next > high ? high : next;
                if (next != now) {
                    if (dash) EdCarried("atılma", now, next);
                    ++changed;
                }
                if (!AseAppend(out, sizeof(out), &at, "%.*s=%d", key, p + i, next)) return EdFail("Animasyon metni çok uzun.");
            } else if (n > i && !AseAppend(out, sizeof(out), &at, "%.*s", n - i, p + i))
                return EdFail("Animasyon metni çok uzun.");
            for (i = n; i < len && (p[i] == ' ' || p[i] == '\t'); ++i)
                if (!AseAppend(out, sizeof(out), &at, "%c", p[i])) return EdFail("Animasyon metni çok uzun.");
        }
        if (!AseAppend(out, sizeof(out), &at, "\n")) return EdFail("Animasyon metni çok uzun.");
        p = *end ? end + 1 : end;
    }
    if (!changed) return true;
    char sheet[256];
    wchar_t path[1024];
    strcpy_s(copy, sizeof(copy), out);
    if (!MagParseAnim(copy, &set, sheet)) return EdFail(MagAnimationError());
    if (!MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) || !EdWriteText(path, out)) return EdFail("Animasyon yazılamadı.");
    EdAnimCachesReset();
    return true;
}
static bool EdSetPlayerSize(int percent) {
    const EdPlayer* p = EdPlayerView();
    ed_player_carried[0] = 0;
    if (percent < 25 || percent > 800) return EdFail("Boy %25 ile %800 arasında olmalı.");
    if (p->anim >= 0) {
        if (!p->drawn) return EdFail("Oyuncunun animasyonu okunamadı: Sorunlar listesine bak.");
        char line[32];
        int anim = p->anim, old = EdPlayerSize();
        snprintf(line, sizeof(line), "scale %d", percent);
        if (!EdAnimRecord(anim, "scale", percent == 100 ? NULL : line)) return false;
        f32 k = (f32)percent / (f32)old;
        return !ed_player_carry || percent == old || (EdCarrySettings(k) && EdCarryMelee(anim, k));
    }
    return EdSetPlayerBody(percent); // kutu: sol ustu (baslangic noktasi) yerinde kalir, asagi ve saga buyur
}
// Motor odayi bu baslangicla acar mi (MagRoomLayout ile ayni kural)? NULL: sorun yok.
static const char* EdPlayerStartProblem(void) {
    const EdPlayer* p = EdPlayerView();
    f32 x = (f32)ed.doc.x, y = (f32)ed.doc.y, w = 30 * p->body, h = 40 * p->body;
    MagWallLook l = EdWallLook();
    if (x < l.side || y < l.top || x + w > (f32)ed.doc.width - l.side || y + h > (f32)ed.doc.height - l.bottom)
        return "Oyuncu duvarın içinde başlıyor: oyun bu odayı açmaz. Mavi kutuyu odanın içine taşı.";
    for (int i = 0; i < ed.doc.count; ++i) {
        const MagLayoutProp* q = &ed.doc.props[i];
        if (Overlap(x, y + h * 0.8f, w, h * 0.2f, (f32)q->x, (f32)q->y, (f32)q->w, (f32)q->d))
            return "Oyuncunun ayağı bir nesnenin kutusunda başlıyor: oyun bu odayı açmaz. Oyuncuyu ya da nesneyi taşı.";
    }
    return NULL;
}
