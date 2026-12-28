// Senarist ekrani (Asama 25.6a): diyalog tuvali.
//
// Ust cubuk: diyalog secimi (‹ ad ›, + Yeni), yeni dugum dugmeleri (tur rengiyle; secili dugum varsa onun arkasina
// eklenir ve baglanir), Duzenle (otomatik yerlesim), Sigdir, olcek, Cerceve, arama. Tuval: dugum kartlari metne gore
// boylanir (tur rengi, konusan ve portresi, duygu, metin, girince etkileri, secenekler ve kosul etiketleri, atlama), giris
// isareti, sorun rozetleri, sahne cerceveleri, kucuk harita. Baglanti portlardan surukle-birak; bos yere birakinca yeni
// dugum menusu. Sagda ozellik paneli (story_inspect.c); alt panelde sorunlar (StProblemsPanel).
// Kisayollar (yazi alani odakta degilken): cift tik bos yer yeni satir, cift tik dugum metni yaz, Enter metni yaz, Tab
// sonraki satir (bagli yeni konusma), Delete, Ctrl+C/V/D, Ctrl+F arama, F sigdir, oklar tasir, Esc secimi birakir; sag
// tus surukle kaydirir, teker olcekler.
enum { ST_DRAG_NONE, ST_DRAG_NODE, ST_DRAG_LINK, ST_DRAG_BAND, ST_DRAG_PAN, ST_DRAG_GROUP, ST_DRAG_SIZE, ST_DRAG_MAP };
enum { ST_PORTS = 512, ST_NODE_W = 240 };
typedef struct {
    ShRect box; // ekranda (surukleme onizlemesiyle)
    f32 in_x, in_y;
} StView;
typedef struct {
    int node, choice; // choice -1: devam
    f32 x, y;
} StPort;
static struct {
    bool ready;
    int asset, fit_asset, want_asset;
    f32 pan_x, pan_y, zoom;
    ShRect area, canvas, inspector, map, bar;
    int node, group;
    char node_key[48];
    bool marked[ED_DLG_NODES], carried[ED_DLG_NODES]; // carried: cerceveyle tasinan dugumler
    int drag, drag_node, drag_choice, drag_group;
    f32 press_x, press_y, pan0_x, pan0_y;
    bool moved;
    bool menu;
    f32 menu_wx, menu_wy;
    int menu_node, menu_choice;
    ShRect menu_box;
    bool focus_text, more; // more: panelde ayrintilar (tur, giris, girince, islemler)
    bool open[ED_DLG_CHOICES]; // secenegin kosul ve etkileri acik
    int vcells;                // Degerler panelinin kutu sayisi ve kaydirmasi
    f32 vscroll;
    int focus_choice;
    uint64_t area_id;
    int area_kind, area_index; // bekleyen yazi: 0 dugum metni, 1 secenek metni
    char query[64];
    int found;
    f32 ins_scroll, ins_content;
    char status[200];
    StView views[ED_DLG_NODES];
    StPort ports[ST_PORTS];
    int port_count;
    GameOffscreenBuffer view;
    uint64_t revision;
    // Senaryo gorunumu (25.6b): ayni diyalog metin olarak; uygulayinca tuvalde.
    bool cover; // tuvalde bot kapsamasi (Eksikler 13): kart ve secenek kac denemede goruldu
    bool script_view, script_held; // held: uygulanamayan metin (kullanicinin yazdigi korunur)
    int panel_tab; // alt panel (25.6c): 0 sorunlar, 1 degerler (canli onizleme)
    int script_asset, script_line;
    uint64_t script_revision;
    char script[65536];
    int cinema, cinema_for; // son aktarilan sinematik ve diyalogu
    char want_play[96];     // dinlenecek ses (shell.c calar)
    bool want_sound;        // ses dosyasi secimi (win32_shell.c)
    int go;                 // baska rolde acilacak icerik + 1 (shell.c), 0 yok
} st;
// Karakterler (konusan adi, portre, duygular): proje degisince yeniden okunur.
static struct {
    uint64_t revision;
    int count, asset[32];
    MnCharacter who[32];
} st_people;

static void StSetStatus(const char* text) {
    strncpy_s(st.status, sizeof(st.status), text ? EdExplained(text) : "", _TRUNCATE);
}
static void StDone(bool ok, const char* text) {
    StSetStatus(ok ? text : ed.error);
}
static void StDefaults(void) {
    if (st.ready) return;
    st.ready = true;
    st.asset = st.fit_asset = st.want_asset = -1;
    st.node = st.group = st.drag_node = st.drag_choice = st.drag_group = -1;
    st.zoom = 1;
}
static f32 StZ(void) {
    return st.zoom * shu.scale;
}
static f32 StSX(f32 wx) {
    return st.canvas.x + (wx - st.pan_x) * StZ();
}
static f32 StSY(f32 wy) {
    return st.canvas.y + (wy - st.pan_y) * StZ();
}
static f32 StWX(f32 sx) {
    return st.pan_x + (sx - st.canvas.x) / StZ();
}
static f32 StWY(f32 sy) {
    return st.pan_y + (sy - st.canvas.y) / StZ();
}
// Tuval tamponuna cizim: ekran koordinatindan tampona.
static ShRect StR(ShRect r) {
    r.x -= st.canvas.x, r.y -= st.canvas.y;
    return r;
}
static void StText(int font, f32 x, f32 y, f32 size, u32 color, const char* text) {
    ShTextAt(font, x - st.canvas.x, y - st.canvas.y, size, color, text);
}
static u32 StMix(u32 a, u32 b, f32 t) {
    u32 out = 0;
    for (int s = 0; s < 24; s += 8) {
        f32 v = (f32)((a >> s) & 255) * t + (f32)((b >> s) & 255) * (1 - t);
        out |= (u32)(v + 0.5f) << s;
    }
    return out;
}
static void StSelect(int node) {
    st.node = node;
    if (node >= 0) st.group = -1;
    strcpy_s(st.node_key, sizeof(st.node_key), node >= 0 && node < ed_story.nodes ? ed_story.node[node].key : "");
}
// Secim listesi: isaretliler; yoksa secili dugum.
static int StSelection(int* list) {
    int n = 0;
    for (int i = 0; i < ed_story.nodes; ++i)
        if (st.marked[i]) list[n++] = i;
    if (!n && st.node >= 0 && st.node < ed_story.nodes) list[n++] = st.node;
    return n;
}
static void StClearMarks(void) {
    memset(st.marked, 0, sizeof(st.marked));
}
static const MnCharacter* StPerson(const char* ref) {
    if (st_people.revision != ed_revision) {
        st_people.revision = ed_revision;
        st_people.count = 0;
        for (int a = 0; a < ed.project.count && st_people.count < 32; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER && EdCharacterLoad(a, &st_people.who[st_people.count]))
                st_people.asset[st_people.count++] = a;
    }
    int a = ref && ref[0] ? EdFindAsset(ref) : -1;
    for (int i = 0; i < st_people.count; ++i)
        if (st_people.asset[i] == a) return &st_people.who[i];
    return NULL;
}
// Dugumun konusani (kendi ya da diyalogun).
static const char* StSpeakerRef(int i) {
    return ed_story.node[i].who[0] ? ed_story.node[i].who : ed_story.speaker;
}
static const char* StPersonName(const char* ref) {
    const MnCharacter* who = StPerson(ref);
    if (who && who->name[0]) return who->name;
    const char* dot = ref ? strchr(ref, '.') : NULL;
    return dot ? dot + 1 : "?";
}
// Aramada eslesir mi (buyuk/kucuk harf duyarsiz, ASCII).
static bool StMatches(int i) {
    if (!st.query[0]) return false;
    char hay[2200];
    snprintf(hay, sizeof(hay), "%s %s", ed_story.node[i].key, ed_story.node[i].text);
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].node, ed_story.node[i].key) || !strcmp(ed_story.choice[j].alt, ed_story.node[i].key))
            strncat_s(hay, sizeof(hay), ed_story.choice[j].text, _TRUNCATE);
    for (char* p = hay; *p; ++p) *p = (char)tolower((unsigned char)*p);
    char q[64];
    size_t n = 0;
    for (; st.query[n] && n < 63; ++n) q[n] = (char)tolower((unsigned char)st.query[n]);
    q[n] = 0;
    return strstr(hay, q) != NULL;
}
// --- Dugum karti (olcu ve cizim) -----------------------------------------------------------------------------------------
static bool StDragging(int i) {
    if (st.drag == ST_DRAG_NODE && st.moved) return st.marked[i] || i == st.drag_node;
    if (st.drag == ST_DRAG_GROUP && st.moved) return st.carried[i];
    return false;
}
static f32 StSnap(f32 v) {
    return floorf(v / 10.0f + 0.5f) * 10.0f;
}
static void StDragOffset(f32* dx, f32* dy) {
    *dx = StSnap((shu.in.mx - st.press_x) / StZ());
    *dy = StSnap((shu.in.my - st.press_y) / StZ());
}
// Metnin gorunen kismi: bastaki {mood x} gosterilmez (basta duygu etiketi olarak yazar).
static const char* StBody(const char* text) {
    if (!strncmp(text, "{mood ", 6) && strchr(text, '}')) {
        text = strchr(text, '}') + 1;
        while (*text == ' ') ++text;
    }
    return text;
}
// Bir dugumun kartini olcer; draw ise tuval tamponuna cizer. Olcerken portlar kaydedilir.
static const char* StCoverText(int trials) {
    static char out[24];
    if (!trials) return "hiç görülmedi";
    snprintf(out, sizeof(out), "%d deneme", trials);
    return out;
}
static void StCoverPill(ShRect at, int trials) { // kartin alt kenarinda
    if (trials < 0) return;
    const f32 z = StZ(), size = 10 * st.zoom, w = ShTextWidth(SH_FONT_BODY, StCoverText(trials), size) + 14 * z;
    ShRect pill = {at.x + 8 * z, at.y + 3 * z, w, 16 * z};
    ShFillRound(StR(pill), 8 * z, trials ? 0x3E7F55 : 0xB5524C);
    ShPvLine(StR((ShRect){pill.x + 7 * z, pill.y, pill.w - 7 * z, pill.h}), size, 0xF2F4F5, StCoverText(trials));
}
static void StNode(int i, bool draw) {
    const ShTheme* t = &shu.theme;
    const EdDlgNode* k = &ed_story.node[i];
    int type = EdNodeType(&ed_story, i);
    f32 z = StZ(), size = 13 * st.zoom, wx = (f32)k->x, wy = (f32)k->y; // kart yazisi (sade: biraz buyuk)
    if (StDragging(i)) {
        f32 dx, dy;
        StDragOffset(&dx, &dy);
        wx += dx, wy += dy;
    }
    f32 x = StSX(wx), y = StSY(wy), w = (f32)ST_NODE_W * z, pad = 8 * z, head = 24 * z, lh = ShLineHeight(size);
    bool tiny = st.zoom < 0.45f;
    uint64_t text_id = ShId("st.text", i);
    const char* text = StBody(sha.id == text_id ? sha.text : k->text);
    static int starts[SH_AREA_LINES + 1];
    int lines = text[0] && !tiny ? ShAreaWrap(SH_FONT_BODY, size, w - 2 * pad, text, starts, SH_AREA_LINES) : 0,
        shown = lines > 10 ? 10 : lines;
    if (text[0] && tiny) shown = 1;
    int choice_list[ED_DLG_CHOICES], alt_list[ED_DLG_CHOICES], choices = 0, alts = 0;
    for (int j = 0; j < ed_story.choices; ++j)
        if (!strcmp(ed_story.choice[j].node, k->key))
            choice_list[choices++] = j;
        else if (!strcmp(ed_story.choice[j].alt, k->key))
            alt_list[alts++] = j;
    const bool timed = k->tenths && choices && k->text[0];
    int extra = (tiny ? 0 : k->effects + alts + (k->picture[0] ? 1 : 0) + (k->voice[0] ? 1 : 0) + (timed ? 1 : 0)) + (k->next[0] == '@' ? 1 : 0);
    bool branch = !k->text[0];
    f32 body = (f32)(shown + extra) * lh + ((shown + extra) ? 2 * pad : pad);
    f32 rows = 0;
    for (int c = 0; c < choices; ++c) {
        const EdDlgChoice* ch = &ed_story.choice[choice_list[c]];
        bool label = !tiny && !branch && (ch->rules || ch->effects);
        rows += lh + (label ? lh * 0.9f : 0) + 6 * z;
    }
    bool next_row = !choices || branch;
    f32 h = head + body + rows + (next_row ? lh + 6 * z : 0);
    ShRect box = {x, y, w, h};
    st.views[i].box = box;
    st.views[i].in_x = x, st.views[i].in_y = y + head * 0.5f;
    if (!draw) {
        f32 ry = y + head + body;
        for (int c = 0; c < choices && st.port_count < ST_PORTS; ++c) {
            const EdDlgChoice* ch = &ed_story.choice[choice_list[c]];
            bool label = !tiny && !branch && (ch->rules || ch->effects);
            f32 rh = lh + (label ? lh * 0.9f : 0) + 6 * z;
            st.ports[st.port_count++] = (StPort){i, choice_list[c], x + w, ry + rh * 0.5f};
            ry += rh;
        }
        if (next_row && st.port_count < ST_PORTS) st.ports[st.port_count++] = (StPort){i, -1, x + w, ry + (lh + 6 * z) * 0.5f};
        return;
    }
    if (x > st.canvas.x + st.canvas.w || y > st.canvas.y + st.canvas.h || x + w < st.canvas.x || y + h < st.canvas.y) return;
    u32 color = ed_node_colors[type];
    bool selected = i == st.node || st.marked[i];
    if (selected)
        ShFillRound(StR((ShRect){x - 2, y - 2, w + 4, h + 4}), 8 * st.zoom,
                    i == st.node ? t->accent : StMix(t->accent, t->panel, 0.5f));
    else if (StMatches(i))
        ShFillRound(StR((ShRect){x - 2, y - 2, w + 4, h + 4}), 8 * st.zoom, 0xE5C07B);
    ShFillRound(StR(box), 6 * st.zoom,
                ShHover(box) && st.drag == ST_DRAG_NONE ? StMix(t->panel_alt, t->hover, 0.6f) : t->panel_alt);
    ShFillRound(StR((ShRect){x, y, w, head}), 6 * st.zoom, StMix(color, t->panel_alt, 0.38f));
    ShFill(StR((ShRect){x, y + head - 2, w, 2}), color);
    if (!tiny) { // baslik: tur, konusan, duygu, portre
        char title[160], mood[32];
        EdStoryMood(k->text, mood, sizeof(mood));
        if (type == ED_NODE_SAY || type == ED_NODE_CHOICE)
            snprintf(title, sizeof(title), "%s · %s%s%s%s", ed_node_names[type], StPersonName(StSpeakerRef(i)),
                     mood[0] ? " (" : "", mood, mood[0] ? ")" : "");
        else
            snprintf(title, sizeof(title), "%s", ed_node_names[type]);
        f32 thumb = 0;
        const MnCharacter* who = type == ED_NODE_SAY || type == ED_NODE_CHOICE ? StPerson(StSpeakerRef(i)) : NULL;
        if (who && who->portraits) {
            int m = 0;
            for (int p = 0; p < who->portraits; ++p)
                if (mood[0] ? !strcmp(who->portrait[p].mood, mood) : !strcmp(who->portrait[p].mood, "normal")) m = p;
            thumb = head - 4 * z;
            ShThumb(StR((ShRect){x + w - thumb - 3 * z, y + 2 * z, thumb, thumb}), who->portrait[m].image);
        }
        if (k->note[0]) strcat_s(title, sizeof(title), " ✎"); // 25.6b: notu var
        ShPvLine(StR((ShRect){x + pad, y, w - 2 * pad - thumb, head}), 12 * st.zoom, t->text, title);
    }
    if (k->status > 0 && k->status < 4) ShFill(StR((ShRect){x, y, 4 * z, h}), ed_story_status_colors[k->status]); // durum seridi
    f32 ty = y + head + pad;
    for (int l = 0; l < shown; ++l) { // metin
        char part[1024];
        int s = starts[l], e = l + 1 < lines ? starts[l + 1] : (int)strlen(text);
        if (tiny) e = s + 24 < (int)strlen(text) ? s + 24 : (int)strlen(text);
        int n = e - s < (int)sizeof(part) - 4 ? e - s : (int)sizeof(part) - 4;
        while (n > 0 && ((u8)text[s + n] & 0xC0) == 0x80) --n;
        memcpy(part, text + s, (size_t)n);
        part[n] = 0;
        if (l == shown - 1 && (lines > shown || tiny)) strcat_s(part, sizeof(part), "…");
        if (!tiny) StText(SH_FONT_BODY, x + pad, ty, size, t->text, part);
        ty += lh;
    }
    for (int a = 0; a < alts && !tiny; ++a) { // akilli cevaplar: kosulu ve sozu (Eksikler 7)
        const EdDlgChoice* c = &ed_story.choice[alt_list[a]];
        char rules[240] = "", line[420];
        EdStoryRulesLabel(c, rules, sizeof(rules));
        uint64_t cid = ShId("st.ctext", alt_list[a]);
        snprintf(line, sizeof(line), "◆ [%s] %.150s", rules[0] ? rules : c->once ? "ilk kez" : "her zaman", StBody(sha.id == cid ? sha.text : c->text));
        ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size * 0.92f, StMix(0xE5C07B, t->text, 0.35f), line);
        ty += lh;
    }
    if (!tiny && k->picture[0]) {
        char line[96];
        snprintf(line, sizeof(line), "▣ %s", k->picture + 1);
        ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size, StMix(color, t->text, 0.7f), line);
        ty += lh;
    }
    if (!tiny && k->voice[0]) { // seslendirme (Eksikler 18)
        char line[96];
        snprintf(line, sizeof(line), "♪ %s", ShRefShown(k->voice));
        ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size, StMix(color, t->text, 0.7f), line);
        ty += lh;
    }
    if (!tiny && timed) {
        char line[420], seconds[16];
        const int late = k->late[0] ? EdDlgChoiceAt(&ed_story, k->late) : -1;
        EdSecondsWrite(k->tenths, seconds, sizeof(seconds));
        snprintf(line, sizeof(line), "Süre %s sn → %s", seconds, late >= 0 ? ed_story.choice[late].text : "üstünde durulan");
        ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size, StMix(color, t->text, 0.7f), line);
        ty += lh;
    }
    if (!tiny)
        for (int e = 0; e < k->effects; ++e) { // girince etkiler
            char label[160], line[180];
            EdStoryEffectLabel(&k->effect[e], label, sizeof(label));
            snprintf(line, sizeof(line), "• %s", label);
            ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size, StMix(color, t->text, 0.7f), line);
            ty += lh;
        }
    if (k->next[0] == '@') {
        char line[96];
        snprintf(line, sizeof(line), "→ %s", k->next + 1);
        if (!tiny) ShPvLine(StR((ShRect){x + pad, ty, w - 2 * pad, lh}), size, StMix(color, t->text, 0.7f), line);
        ty += lh;
    }
    f32 ry = y + head + body;
    for (int c = 0; c < choices; ++c) { // secenekler
        const EdDlgChoice* ch = &ed_story.choice[choice_list[c]];
        bool label = !tiny && !branch && (ch->rules || ch->effects);
        f32 rh = lh + (label ? lh * 0.9f : 0) + 6 * z;
        ShFill(StR((ShRect){x + 1, ry, w - 2, 1}), t->border);
        if (!tiny) {
            char line[320], rules[240] = "";
            uint64_t cid = ShId("st.ctext", choice_list[c]);
            if (branch) {
                EdStoryRulesLabel(ch, rules, sizeof(rules));
                snprintf(line, sizeof(line), "%d. %s", c + 1, rules[0] ? rules : "koşulsuz");
            } else
                snprintf(line, sizeof(line), "▸ %s%s", sha.id == cid ? sha.text : ch->text, ch->once ? "  (bir kez)" : "");
            const int seen = st.cover && st.asset >= 0 ? EdCoverTrials(BOT_SEE_CHOICE, ed.project.entries[st.asset].id, k->key, ch->key) : -1;
            const f32 side = seen >= 0 ? 34 * z : 0;
            ShPvLine(StR((ShRect){x + pad, ry + 3 * z, w - 2 * pad - 8 * z - side, lh}), size,
                     branch ? StMix(color, t->text, 0.8f) : t->text, line);
            if (seen >= 0) { // bot kapsamasi: kac denemede secildi
                char count[16];
                if (seen) snprintf(count, sizeof(count), "%d×", seen);
                else strcpy_s(count, sizeof(count), "hiç");
                ShTextIn(SH_FONT_BODY, StR((ShRect){x + w - pad - 8 * z - side, ry + 3 * z, side, lh}), size * 0.85f, seen ? 0x6FBF8A : 0xE0605A, count, SH_ALIGN_RIGHT);
            }
            if (label) {
                char what[320] = "";
                EdStoryRulesLabel(ch, what, sizeof(what));
                for (int e = 0; e < ch->effects; ++e) {
                    char one[160];
                    EdStoryEffectLabel(&ch->effect[e], one, sizeof(one));
                    if (what[0]) strncat_s(what, sizeof(what), "  · ", _TRUNCATE);
                    strncat_s(what, sizeof(what), one, _TRUNCATE);
                }
                ShPvLine(StR((ShRect){x + pad + 10 * z, ry + 3 * z + lh, w - 2 * pad - 18 * z, lh}), size * 0.85f, t->dim, what);
            }
        }
        ShFillRound(StR((ShRect){x + w - 5 * z, ry + rh * 0.5f - 5 * z, 10 * z, 10 * z}), 5 * z,
                    strcmp(ch->next, "end") ? color : t->dim);
        ry += rh;
    }
    if (next_row) {
        if (!tiny)
            ShPvLine(StR((ShRect){x + pad, ry + 3 * z, w - 2 * pad, lh}), size * 0.9f, t->dim,
                     branch && choices ? "değilse →" : "devam →");
        ShFillRound(StR((ShRect){x + w - 5 * z, ry + (lh + 6 * z) * 0.5f - 5 * z, 10 * z, 10 * z}), 5 * z,
                    strcmp(k->next, "end") ? color : t->dim);
    }
    ShFillRound(StR((ShRect){x - 5 * z, y + head * 0.5f - 5 * z, 10 * z, 10 * z}), 5 * z, t->dim); // giris portu
    if (!strcmp(ed_story.entry, k->key)) { // giris isareti
        ShRect pill = {x, y - 18 * z, 54 * z, 16 * z};
        ShFillRound(StR(pill), 8 * z, t->accent);
        if (!tiny) ShPvLine(StR((ShRect){pill.x + 8 * z, pill.y, pill.w, pill.h}), 10 * st.zoom, t->accent_text, "GİRİŞ");
    }
    if (st.cover && !tiny && st.asset >= 0 && st.asset < ed.project.count) StCoverPill((ShRect){x, y + h, w, 0}, EdCoverTrials(BOT_SEE_NODE, ed.project.entries[st.asset].id, k->key, NULL));
    bool error;
    int problems = EdStoryNodeProblems(i, &error);
    if (problems) { // sorun rozeti
        f32 d = 18 * z;
        ShFillRound(StR((ShRect){x + w - d * 0.7f, y - d * 0.3f, d, d}), d * 0.5f, error ? 0xE06C75 : 0xE5C07B);
        char count[8];
        snprintf(count, sizeof(count), "%d", problems);
        if (!tiny)
            ShTextIn(SH_FONT_BOLD, StR((ShRect){x + w - d * 0.7f, y - d * 0.3f, d, d}), 10 * st.zoom, 0x101419, count,
                     SH_ALIGN_CENTER);
    }
}
// --- Baglantilar ----------------------------------------------------------------------------------------------------------
static void StPlot(f32 x, f32 y, f32 thick, u32 color) {
    ShFill((ShRect){floorf(x - st.canvas.x - thick * 0.5f), floorf(y - st.canvas.y - thick * 0.5f), thick, thick}, color);
}
static void StLine(f32 x0, f32 y0, f32 x1, f32 y1, f32 thick, u32 color) {
    f32 dx = x1 - x0, dy = y1 - y0, n = fmaxf(fabsf(dx), fabsf(dy));
    int steps = (int)ceilf(n);
    if (steps > 4000) steps = 4000;
    for (int s = 0; s <= steps; ++s) {
        f32 u = steps ? (f32)s / (f32)steps : 0;
        StPlot(x0 + dx * u, y0 + dy * u, thick, color);
    }
}
static void StBezierPoint(f32 x0, f32 y0, f32 x1, f32 y1, f32 u, f32* x, f32* y) {
    f32 bend = fmaxf(50 * StZ(), fabsf(x1 - x0) * 0.5f);
    if (x1 < x0 + 20 * StZ()) bend = fmaxf(bend, 120 * StZ()); // geri giden baglanti kavisli
    f32 ax = x0 + bend, bx = x1 - bend, v = 1 - u;
    *x = v * v * v * x0 + 3 * v * v * u * ax + 3 * v * u * u * bx + u * u * u * x1;
    *y = v * v * v * y0 + 3 * v * v * u * y0 + 3 * v * u * u * y1 + u * u * u * y1;
}
static void StBezier(f32 x0, f32 y0, f32 x1, f32 y1, u32 color) {
    f32 px = x0, py = y0, thick = fmaxf(1.5f, 2 * st.zoom * shu.scale);
    for (int s = 1; s <= 24; ++s) {
        f32 x, y;
        StBezierPoint(x0, y0, x1, y1, (f32)s / 24.0f, &x, &y);
        StLine(px, py, x, y, thick, color);
        px = x, py = y;
    }
}
static void StPill(f32 x, f32 y, const char* text, u32 fill, u32 color) {
    f32 size = 10 * st.zoom, w = ShTextWidth(SH_FONT_BODY, text, size) + 12 * StZ(), h = ShLineHeight(size) + 2 * StZ();
    ShRect r = {x, y - h * 0.5f, w, h};
    ShFillRound(StR(r), h * 0.5f, fill);
    if (st.zoom >= 0.45f) StText(SH_FONT_BODY, r.x + 6 * StZ(), r.y + StZ(), size, color, text);
}
static void StEdges(void) {
    const ShTheme* t = &shu.theme;
    for (int p = 0; p < st.port_count; ++p) {
        const StPort* port = &st.ports[p];
        const char* target = port->choice >= 0 ? ed_story.choice[port->choice].next : ed_story.node[port->node].next;
        u32 color = ed_node_colors[EdNodeType(&ed_story, port->node)];
        int to = EdDlgNodeAt(&ed_story, target);
        bool related = port->node == st.node || to == st.node;
        if (!related) color = StMix(color, t->bg, 0.55f);
        if (to >= 0) {
            StBezier(port->x, port->y, st.views[to].in_x, st.views[to].in_y, color);
            const EdDlgChoice* ch = port->choice >= 0 ? &ed_story.choice[port->choice] : NULL;
            if (ch && ch->rules && ed_story.node[port->node].text[0]) { // kosul etiketi baglantinin ortasinda
                char label[240];
                EdStoryRulesLabel(ch, label, sizeof(label));
                f32 mx, my;
                StBezierPoint(port->x, port->y, st.views[to].in_x, st.views[to].in_y, 0.5f, &mx, &my);
                StPill(mx - ShTextWidth(SH_FONT_BODY, label, 10 * st.zoom) * 0.5f, my, label, t->panel,
                       StMix(color, t->text, 0.4f));
            }
        } else if (target[0] == '@') {
            StLine(port->x, port->y, port->x + 14 * StZ(), port->y, 2, color);
            StPill(port->x + 14 * StZ(), port->y, target + 1, StMix(color, t->panel, 0.35f), t->text);
        } else if (!strcmp(target, "end") && st.zoom >= 0.45f &&
                   (port->choice >= 0 || ed_story.node[port->node].text[0] || EdStoryChoiceCount(&ed_story, port->node) == 0)) {
            StLine(port->x, port->y, port->x + 10 * StZ(), port->y, 1, t->dim);
            StPill(port->x + 10 * StZ(), port->y, "Son", t->panel, t->dim);
        }
    }
}
// --- Sorgular -----------------------------------------------------------------------------------------------------------
static const StPort* StPortAt(f32 x, f32 y) {
    f32 r = fmaxf(ShDp(8), 9 * StZ());
    for (int p = st.port_count - 1; p >= 0; --p)
        if (fabsf(x - st.ports[p].x) <= r && fabsf(y - st.ports[p].y) <= r) return &st.ports[p];
    return NULL;
}
static int StNodeAt(f32 x, f32 y) {
    if (st.node >= 0 && st.node < ed_story.nodes) { // secili ustte
        ShRect b = st.views[st.node].box;
        if (x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h) return st.node;
    }
    for (int i = ed_story.nodes - 1; i >= 0; --i) {
        ShRect b = st.views[i].box;
        if (x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h) return i;
    }
    return -1;
}
// Cerceve: baslik seridi (tasir) ya da sag alt kose (boyutlandirir).
static int StGroupAt(f32 x, f32 y, bool* corner) {
    for (int g = ed_story.groups - 1; g >= 0; --g) {
        const EdDlgGroup* k = &ed_story.group[g];
        f32 gx = StSX((f32)k->x), gy = StSY((f32)k->y), gw = (f32)k->w * StZ(), gh = (f32)k->h * StZ(), bar = 22 * StZ();
        if (fabsf(x - (gx + gw)) <= ShDp(8) && fabsf(y - (gy + gh)) <= ShDp(8)) return *corner = true, g;
        if (x >= gx && x < gx + gw && y >= gy && y < gy + bar) return *corner = false, g;
    }
    return -1;
}
static void StCenterOn(int i) {
    if (i < 0 || i >= ed_story.nodes) return;
    st.pan_x = (f32)ed_story.node[i].x + (f32)ST_NODE_W * 0.5f - st.canvas.w * 0.5f / StZ();
    st.pan_y = (f32)ed_story.node[i].y + 40 - st.canvas.h * 0.5f / StZ();
}
// Dugum gorunumun disindaysa gorunum ona kayar (yeni, yapistirilan ya da bulunan dugum gorunur kalir).
static void StEnsureVisible(int i) {
    if (i < 0 || i >= ed_story.nodes || st.canvas.w < 10) return;
    f32 x0 = (f32)ed_story.node[i].x, y0 = (f32)ed_story.node[i].y, x1 = x0 + ST_NODE_W, y1 = y0 + (f32)EdStoryNodeHeight(i);
    f32 vx0 = StWX(st.canvas.x), vy0 = StWY(st.canvas.y), vx1 = StWX(st.canvas.x + st.canvas.w),
        vy1 = StWY(st.canvas.y + st.canvas.h);
    if (x0 >= vx0 + 10 && y0 >= vy0 + 10 && x1 <= vx1 - 10 && y1 <= vy1 - 10) return;
    StCenterOn(i);
}
static void StFit(void) {
    if (!ed_story.nodes || st.canvas.w < 10) return;
    f32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < ed_story.nodes; ++i) {
        x0 = fminf(x0, (f32)ed_story.node[i].x), y0 = fminf(y0, (f32)ed_story.node[i].y);
        x1 = fmaxf(x1, (f32)ed_story.node[i].x + ST_NODE_W), y1 = fmaxf(y1, (f32)ed_story.node[i].y + (f32)EdStoryNodeHeight(i));
    }
    for (int g = 0; g < ed_story.groups; ++g) {
        const EdDlgGroup* k = &ed_story.group[g];
        x0 = fminf(x0, (f32)k->x), y0 = fminf(y0, (f32)k->y), x1 = fmaxf(x1, (f32)(k->x + k->w)),
        y1 = fmaxf(y1, (f32)(k->y + k->h));
    }
    f32 w = x1 - x0 + 120, h = y1 - y0 + 120;
    st.zoom = fminf(st.canvas.w / (w * shu.scale), st.canvas.h / (h * shu.scale));
    st.zoom = st.zoom < 0.3f ? 0.3f : st.zoom > 1.25f ? 1.25f : st.zoom;
    st.pan_x = (x0 + x1) * 0.5f - st.canvas.w * 0.5f / StZ();
    st.pan_y = (y0 + y1) * 0.5f - st.canvas.h * 0.5f / StZ();
}
static void StZoomAt(f32 factor, f32 sx, f32 sy) {
    f32 wx = StWX(sx), wy = StWY(sy);
    st.zoom *= factor;
    st.zoom = st.zoom < 0.3f ? 0.3f : st.zoom > 2.0f ? 2.0f : st.zoom;
    st.pan_x = wx - (sx - st.canvas.x) / StZ();
    st.pan_y = wy - (sy - st.canvas.y) / StZ();
}
// --- Islemler (ekran) -------------------------------------------------------------------------------------------------------
// Yeni dugum: konum verilmezse secili dugumun sagina (ve ona baglanir), yoksa gorunumun ortasina.
static int StAddNode(int type, bool at_mouse) {
    int from = st.node >= 0 && st.node < ed_story.nodes ? st.node : -1;
    f32 wx, wy;
    if (at_mouse)
        wx = StSnap(StWX(shu.in.mx) - ST_NODE_W * 0.5f), wy = StSnap(StWY(shu.in.my) - 12);
    else if (from >= 0)
        wx = (f32)ed_story.node[from].x + 300, wy = (f32)ed_story.node[from].y;
    else
        wx = StSnap(StWX(st.canvas.x + st.canvas.w * 0.5f) - ST_NODE_W * 0.5f),
        wy = StSnap(StWY(st.canvas.y + st.canvas.h * 0.4f));
    char from_key[48] = "";
    if (from >= 0 && !at_mouse) strcpy_s(from_key, sizeof(from_key), ed_story.node[from].key);
    int made = EdStoryAddNode(type, (int)wx, (int)wy);
    if (made < 0) {
        StSetStatus(ed.error);
        return -1;
    }
    char key[48];
    strcpy_s(key, sizeof(key), ed_story.node[made].key);
    if (from_key[0]) { // secili dugumun bos cikisina bagla
        int f = EdDlgNodeAt(&ed_story, from_key), link = -2;
        if (f >= 0) {
            for (int j = 0; j < ed_story.choices && link == -2; ++j)
                if (!strcmp(ed_story.choice[j].node, from_key) && !strcmp(ed_story.choice[j].next, "end")) link = j;
            if (link == -2 && !strcmp(ed_story.node[f].next, "end") &&
                (!EdStoryChoiceCount(&ed_story, f) || !ed_story.node[f].text[0]))
                link = -1;
            if (link != -2) EdStoryLink(f, link, key);
        }
    }
    made = EdDlgNodeAt(&ed_story, key);
    StClearMarks();
    StSelect(made);
    StEnsureVisible(made);
    if (type == ED_NODE_SAY || type == ED_NODE_CHOICE) st.focus_text = true, st.focus_choice = -1;
    char done[96];
    snprintf(done, sizeof(done), "%s düğümü eklendi.", ed_node_names[type]);
    StSetStatus(done);
    return made;
}
static void StMenuOpen(f32 sx, f32 sy, int node, int choice) {
    st.menu = true;
    st.menu_wx = StWX(sx), st.menu_wy = StWY(sy);
    st.menu_node = node, st.menu_choice = choice;
    st.menu_box = (ShRect){sx, sy, ShDp(170), ShDp(24) * (f32)(ED_NODE_TYPES + (node >= 0)) + ShDp(8)};
}
static void StMenuPick(int item) {
    st.menu = false;
    int node = st.menu_node, choice = st.menu_choice;
    char from[48] = "";
    if (node >= 0 && node < ed_story.nodes) strcpy_s(from, sizeof(from), ed_story.node[node].key);
    if (item == ED_NODE_TYPES) { // Son
        int f = EdDlgNodeAt(&ed_story, from);
        StDone(f >= 0 && EdStoryLink(f, choice, "end"), "Bağlantı: Son.");
        return;
    }
    int made = EdStoryAddNode(item, (int)StSnap(st.menu_wx), (int)StSnap(st.menu_wy - 12));
    if (made < 0) {
        StSetStatus(ed.error);
        return;
    }
    char key[48];
    strcpy_s(key, sizeof(key), ed_story.node[made].key);
    int f = from[0] ? EdDlgNodeAt(&ed_story, from) : -1;
    if (f >= 0) EdStoryLink(f, choice, key);
    StClearMarks();
    StSelect(EdDlgNodeAt(&ed_story, key));
    StEnsureVisible(st.node);
    if (item == ED_NODE_SAY || item == ED_NODE_CHOICE) st.focus_text = true, st.focus_choice = -1;
    StSetStatus(f >= 0 ? "Düğüm eklendi ve bağlandı." : "Düğüm eklendi.");
}
static void StDeleteSelection(void) {
    if (st.group >= 0) {
        StDone(EdStoryDeleteGroup(st.group), "Çerçeve silindi (düğümler yerinde).");
        st.group = -1;
        return;
    }
    int list[ED_DLG_NODES], n = StSelection(list);
    if (!n) return;
    bool ok = EdStoryDelete(list, n);
    StDone(ok, n > 1 ? "Düğümler silindi." : "Düğüm silindi.");
    if (ok) {
        StClearMarks();
        StSelect(-1);
    }
}
static void StPasteAt(f32 wx, f32 wy) {
    int count = 0, first = EdStoryPaste((int)StSnap(wx), (int)StSnap(wy), &count);
    if (first < 0) {
        StSetStatus(ed.error[0] ? ed.error : "Pano boş.");
        return;
    }
    StClearMarks();
    for (int i = first; i < first + count && i < ED_DLG_NODES; ++i) st.marked[i] = true;
    StSelect(first);
    StEnsureVisible(first);
    StSetStatus("Yapıştırıldı.");
}
// Cerceve: secili dugumleri saran (yoksa gorunumun ortasinda bos) yeni sahne cercevesi.
static void StAddGroup(void) {
    int list[ED_DLG_NODES], n = StSelection(list);
    f32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int k = 0; k < n; ++k) {
        int i = list[k];
        x0 = fminf(x0, (f32)ed_story.node[i].x), y0 = fminf(y0, (f32)ed_story.node[i].y);
        x1 = fmaxf(x1, (f32)ed_story.node[i].x + ST_NODE_W), y1 = fmaxf(y1, (f32)ed_story.node[i].y + (f32)EdStoryNodeHeight(i));
    }
    if (!n)
        x0 = StWX(st.canvas.x + st.canvas.w * 0.3f), y0 = StWY(st.canvas.y + st.canvas.h * 0.3f), x1 = x0 + 400, y1 = y0 + 240;
    char title[32];
    snprintf(title, sizeof(title), "Sahne %d", ed_story.groups + 1);
    int g = EdStoryAddGroup(title, (int)StSnap(x0 - 30), (int)StSnap(y0 - 50), (int)(x1 - x0 + 60), (int)(y1 - y0 + 80));
    StDone(g >= 0, "Çerçeve eklendi: başlığını sağdan değiştir.");
    if (g >= 0) {
        st.group = g;
        StSelect(-1);
        st.group = g;
    }
}
// --- Sag tik menusu (27.5c) ---------------------------------------------------------------------------------------------------
// Sag tusa basip birakmak (surukleme kaydirir) tikin altindakine gore menu acar. Dugum: duzenle, buradan oynat, secenek ekle,
// giris yap, durum, kopyala/yapistir/cogalt/sil, cerceveye al. Cerceve: basligi duzenle, sil. Bos yer: yeni dugum (tur alt
// menusu, tikin yerine), yapistir, cerceve, otomatik yerlestir, sigdir, bastan oynat.
enum {
    SC_EDIT, SC_PLAY, SC_OPTION, SC_ENTRY, SC_STATUS, SC_COPY, SC_PASTE, SC_DUP, SC_DEL, SC_FRAME, SC_GROUP_EDIT, SC_GROUP_DEL,
    SC_NEW, SC_LAYOUT, SC_FIT, SC_PLAYALL, SC_ALT, SC_AFTER, SC_EVENT, SC_CINEMA, SC_COVER, SC_SEP,
    SC_TIME, SC_VOICE, SC_LISTEN
};
static struct {
    int act[24], count, node, group, sub;
    f32 sx, sy, wx, wy;
} stc;
static const char* StcLabel(int act) {
    switch (act) {
    case SC_EDIT: return "Metni yaz\tEnter";
    case SC_PLAY: return "▶ Buradan oynat";
    case SC_OPTION: return "Seçenek ekle";
    case SC_ALT: return "Akıllı cevap ekle";
    case SC_AFTER: return "Olaydan sonra başka söyle ▸";
    case SC_EVENT: return "Olaydan sonra başka konuş ▸";
    case SC_CINEMA: return "Sinematiğe aktar ▸";
    case SC_ENTRY: return "Giriş düğümü yap";
    case SC_TIME: return stc.node >= 0 && EdStoryChoiceCount(&ed_story, stc.node) && ed_story.node[stc.node].text[0] ? "Seçmek için süre ▸" : "!Seçmek için süre (önce seçenek ekle)";
    case SC_VOICE: return stc.node >= 0 && ed_story.node[stc.node].text[0] ? "Ses dosyası bağla…" : "!Ses dosyası (metni olan satıra)";
    case SC_LISTEN: return stc.node >= 0 && ed_story.node[stc.node].voice[0] ? "▶ Sesini dinle" : "!Sesini dinle (ses bağlı değil)";
    case SC_STATUS: return "Durum ▸";
    case SC_COPY: return "Kopyala\tCtrl+C";
    case SC_PASTE: return "Yapıştır\tCtrl+V";
    case SC_DUP: return "Çoğalt\tCtrl+D";
    case SC_DEL: return "Sil\tDelete";
    case SC_FRAME: return "Çerçeveye al";
    case SC_GROUP_EDIT: return "Çerçeve başlığını değiştir";
    case SC_GROUP_DEL: return "Çerçeveyi sil (düğümler kalır)";
    case SC_NEW: return "Yeni düğüm ▸\tTab";
    case SC_LAYOUT: return "Otomatik yerleştir";
    case SC_FIT: return "Hepsini sığdır\tF";
    case SC_COVER: return st.cover ? "Bot kapsamasını gizle" : ed_bots.seen_trials ? "Bot kapsamasını göster" : "!Bot kapsaması (önce Test'te botları çalıştır)";
    case SC_PLAYALL: return "▶ Baştan oynat";
    default: return "-";
    }
}
static void StContextMenu(f32 sx, f32 sy) {
    stc.sx = sx, stc.sy = sy, stc.wx = StWX(sx), stc.wy = StWY(sy), stc.count = 0, stc.sub = 0;
    bool corner = false;
    stc.node = StNodeAt(sx, sy);
    stc.group = stc.node >= 0 ? -1 : StGroupAt(sx, sy, &corner);
    int node_menu[] = {SC_EDIT, SC_PLAY, SC_OPTION, SC_ALT, SC_AFTER, SC_TIME, SC_VOICE, SC_LISTEN, SC_ENTRY, SC_STATUS, SC_SEP, SC_COPY, SC_PASTE, SC_DUP, SC_DEL, SC_SEP, SC_FRAME, SC_CINEMA};
    int group_menu[] = {SC_GROUP_EDIT, SC_GROUP_DEL, SC_SEP, SC_NEW, SC_PASTE};
    int empty_menu[] = {SC_NEW, SC_PASTE, SC_EVENT, SC_SEP, SC_FRAME, SC_LAYOUT, SC_FIT, SC_COVER, SC_SEP, SC_PLAYALL};
    const int* list = stc.node >= 0 ? node_menu : stc.group >= 0 ? group_menu : empty_menu;
    int n = stc.node >= 0 ? (int)(sizeof(node_menu) / sizeof(int)) : stc.group >= 0 ? (int)(sizeof(group_menu) / sizeof(int)) : (int)(sizeof(empty_menu) / sizeof(int));
    for (int i = 0; i < n; ++i) stc.act[stc.count++] = list[i];
    if (stc.node >= 0) {
        if (!st.marked[stc.node]) StClearMarks();
        StSelect(stc.node);
    } else if (stc.group >= 0) {
        StSelect(-1);
        st.group = stc.group;
    }
    static const char* items[24];
    for (int i = 0; i < stc.count; ++i) items[i] = StcLabel(stc.act[i]);
    ShFieldMenuOpen(ShId("st.cmenu", 0), sx, sy, items, stc.count);
}
static void StContextDo(int act) {
    if (act == SC_COVER) st.cover = !st.cover;
    int list[ED_DLG_NODES], n = StSelection(list);
    switch (act) {
    case SC_EDIT: st.focus_text = true, st.focus_choice = -1; break;
    case SC_PLAY:
        if (st.node >= 0) strcpy_s(sh_pv.talk_from, sizeof(sh_pv.talk_from), ed_story.node[st.node].key);
        sh_pv.scene_play = 0; // panodan oynatma biter, sahnenin baslangic hali kalir
        StDone(ShPvRestart(), "Önizleme bu satırdan oynuyor.");
        break;
    case SC_PLAYALL:
        sh_pv.talk_from[0] = 0;
        sh_pv.scene_play = 0;
        StDone(ShPvRestart(), "Önizleme diyaloğu baştan oynuyor.");
        break;
    case SC_OPTION: StDone(st.node >= 0 && EdStoryAddChoice(st.node) >= 0, "Seçenek eklendi: metnini sağ panelde yaz."); break;
    case SC_CINEMA: {
        static const char* items[MAG_CONTENT_LIMIT + 1];
        int count = 0;
        items[count++] = "+ Yeni sinematik";
        for (int a = 0; a < ed.project.count; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_CINEMA) items[count++] = ed.project.entries[a].id;
        ShFieldMenuOpen(ShId("st.ccinema", 0), stc.sx, stc.sy, items, count);
    } break;
    case SC_ALT:
    case SC_EVENT:
    case SC_AFTER: {
        if (st.node < 0 && act != SC_EVENT) break;
        if (act != SC_ALT) { // olay = bayrak: listeden sec ya da yenisini yarat
            static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
            static const char* items[ED_NAME_LIST + 1];
            int count = EdDlgChoices(0, names, labels, ED_NAME_LIST);
            items[0] = "+ Yeni olay (bayrak)";
            for (int i = 0; i < count; ++i) items[i + 1] = labels[i];
            ShFieldMenuOpen(ShId(act == SC_EVENT ? "st.cevent" : "st.cafter", 0), stc.sx, stc.sy, items, count + 1);
            break;
        }
        int made = EdStoryAddAlt(st.node, NULL);
        StDone(made >= 0, "Cevap eklendi: sözünü yaz, koşulunu seç.");
        if (made >= 0) st.focus_text = true, st.focus_choice = made;
    } break;
    case SC_TIME: {
        static const char* const times[] = {"Süresiz", "3 saniye", "5 saniye", "8 saniye", "10 saniye", "15 saniye", "30 saniye"};
        if (st.node >= 0) ShFieldMenuOpen(ShId("st.ctime", 0), stc.sx, stc.sy, times, 7);
    } break;
    case SC_VOICE: st.want_sound = st.node >= 0; break;
    case SC_LISTEN:
        if (st.node >= 0) strcpy_s(st.want_play, sizeof(st.want_play), ed_story.node[st.node].voice);
        break;
    case SC_ENTRY: StDone(st.node >= 0 && EdStorySetEntry(st.node), "Diyalog bu düğümden başlar."); break;
    case SC_STATUS: {
        static const char* states[4] = {"Durum yok", "Taslak", "Gözden geçir", "Tamam"};
        ShFieldMenuOpen(ShId("st.cstatus", 0), stc.sx, stc.sy, states, 4);
    } break;
    case SC_COPY:
        if (n) EdStoryCopy(list, n), StSetStatus("Kopyalandı (sağ tık → Yapıştır ya da Ctrl+V).");
        break;
    case SC_PASTE: StPasteAt(stc.wx, stc.wy); break;
    case SC_DUP:
        if (n) {
            int count = 0, first = EdStoryDuplicate(list, n, &count);
            if (first >= 0) {
                StClearMarks();
                for (int i = first; i < first + count && i < ED_DLG_NODES; ++i) st.marked[i] = true;
                StSelect(first);
                StSetStatus("Çoğaltıldı.");
            } else
                StSetStatus(ed.error);
        }
        break;
    case SC_DEL: StDeleteSelection(); break;
    case SC_FRAME: StAddGroup(); break;
    case SC_GROUP_EDIT: st.group = stc.group, StSetStatus("Başlığı sağdaki panelde yaz."); break;
    case SC_GROUP_DEL: st.group = stc.group, StDeleteSelection(); break;
    case SC_NEW: {
        static const char* names[ED_NODE_TYPES];
        for (int i = 0; i < ED_NODE_TYPES; ++i) names[i] = ed_node_names[i];
        ShFieldMenuOpen(ShId("st.cnew", 0), stc.sx, stc.sy, names, ED_NODE_TYPES);
    } break;
    case SC_LAYOUT: StDone(EdStoryAutoLayout(), "Düğümler yerleştirildi (Ctrl+Z geri alır)."); break;
    case SC_FIT: StFit(); break;
    default: break;
    }
}
// Olay listesinden secim: 0 yeni bayrak yaratir (olay1, olay2 ...), digerleri var olan bayrak. Donus: secildi, ad flag'de.
static bool StEventFlag(int picked, char* flag, size_t cap) {
    static char names[ED_NAME_LIST][64], labels[ED_NAME_LIST][128];
    const int count = EdDlgChoices(0, names, labels, ED_NAME_LIST);
    flag[0] = 0;
    if (picked > 0 && picked <= count) strcpy_s(flag, cap, names[picked - 1]);
    for (int k = 1; !picked && !flag[0] && k < 1000; ++k) {
        char name[64];
        snprintf(name, sizeof(name), "olay%d", k);
        bool used = false;
        for (int i = 0; i < count && !used; ++i) used = !strcmp(names[i], name);
        if (used) continue;
        const int node = st.node;
        if (!EdAddGameName(name, true)) break;
        EdStoryLoad(ed_story_asset);
        st.node = node;
        strcpy_s(flag, cap, name);
    }
    return flag[0] != 0;
}
static void StAfterEvent(int picked) { // "Olaydan sonra başka konuş": giriste kosul dugumu, yeni ilk soz
    char flag[64];
    const int made = StEventFlag(picked, flag, sizeof(flag)) ? EdStoryAfterEvent(flag) : -1;
    StDone(made >= 0, "Bu olay olduktan sonra konuşma buradan başlar: ilk sözü yaz.");
    if (made < 0) return;
    StClearMarks();
    StSelect(made);
    if (st.canvas.w > 40) StCenterOn(made);
    st.focus_text = true, st.focus_choice = -1;
}
static void StToCinema(int picked) { // secili satirlar sinematigin alt yazisi olur
    int list[ED_DLG_NODES], n = StSelection(list), cinema = -1, made = -1;
    for (int a = 0, k = 1; a < ed.project.count && picked > 0 && cinema < 0; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CINEMA && k++ == picked) cinema = a;
    char name[48];
    snprintf(name, sizeof(name), "%.36s_sahne", EdAssetName(ed_story_asset));
    for (int k = 2; cinema < 0 && k < 1000; ++k) {
        char ref[80];
        snprintf(ref, sizeof(ref), "@cinema.%s", name);
        if (EdFindAsset(ref) < 0) break;
        snprintf(name, sizeof(name), "%.32s_sahne_%d", EdAssetName(ed_story_asset), k);
    }
    ed.error[0] = 0;
    const int lines = EdStoryToCinema(list, n, cinema, name, &made);
    char text[160];
    if (lines > 0) snprintf(text, sizeof(text), "%d alt yazı %s sahnesine eklendi. Resimlerini yerleştirmek için sağ paneldeki Sinematikte aç düğmesine bas.", lines, made >= 0 ? EdAssetName(made) : name);
    if (lines > 0 && made >= 0) st.cinema = made, st.cinema_for = ed_story_asset;
    StSetStatus(lines > 0 ? text : ed.error);
}
static void StContextPicked(void) {
    int picked = -1;
    if (ShFieldMenuPicked(ShId("st.cevent", 0), &picked) && picked >= 0) {
        StAfterEvent(picked);
        return;
    }
    if (ShFieldMenuPicked(ShId("st.ccinema", 0), &picked) && picked >= 0) {
        StToCinema(picked);
        return;
    }
    if (ShFieldMenuPicked(ShId("st.cmenu", 0), &picked) && picked >= 0 && picked < stc.count) StContextDo(stc.act[picked]);
    if (ShFieldMenuPicked(ShId("st.ctime", 0), &picked) && picked >= 0 && picked < 7 && st.node >= 0) {
        static const int tenths[7] = {0, 30, 50, 80, 100, 150, 300};
        StDone(EdStorySetTime(st.node, tenths[picked], ed_story.node[st.node].late),
               picked ? "Süreli seçim: süre dolunca üstünde durulan seçilir (sağ panelden değiştir)." : "Seçim süresiz.");
    }
    if (ShFieldMenuPicked(ShId("st.cstatus", 0), &picked) && picked >= 0 && picked < 4 && st.node >= 0)
        StDone(EdStorySetStatus(st.node, picked), "Durum yazıldı.");
    if (ShFieldMenuPicked(ShId("st.cafter", 0), &picked) && picked >= 0 && st.node >= 0) {
        char flag[64];
        int made = StEventFlag(picked, flag, sizeof(flag)) ? EdStoryAddAlt(st.node, flag) : -1;
        StDone(made >= 0, "Bu olay olduktan sonra söyleyeceğini yaz (olayı bir seçenek, kural ya da betik açar).");
        if (made >= 0) st.focus_text = true, st.focus_choice = made;
    }
    if (ShFieldMenuPicked(ShId("st.cnew", 0), &picked) && picked >= 0 && picked < ED_NODE_TYPES) {
        int made = EdStoryAddNode(picked, (int)StSnap(stc.wx - ST_NODE_W * 0.5f), (int)StSnap(stc.wy - 12));
        if (made < 0)
            StSetStatus(ed.error);
        else {
            StClearMarks();
            StSelect(made);
            if (picked == ED_NODE_SAY || picked == ED_NODE_CHOICE) st.focus_text = true, st.focus_choice = -1;
            StSetStatus("Düğüm eklendi: bir düğümün çıkışından sürükleyerek bağla.");
        }
    }
}
// --- Girdi -----------------------------------------------------------------------------------------------------------------
static void StCanvasInput(void) {
    ShInput* in = &shu.in;
    bool over = ShHover(st.canvas), over_map = ShHover(st.map);
    StContextPicked(); // 27.5c sag tik menusunun secimi
    if (st.menu) { // menu once: tiklama ona gider
        if (in->pressed) {
            if (ShHover(st.menu_box)) {
                int item = (int)((in->my - st.menu_box.y - ShDp(4)) / ShDp(24)), count = ED_NODE_TYPES + (st.menu_node >= 0);
                if (item >= 0 && item < count) StMenuPick(item);
            } else
                st.menu = false;
            in->pressed = false;
        }
        if (in->escape) st.menu = false, in->escape = false;
        return;
    }
    if (over && in->wheel && st.drag == ST_DRAG_NONE) {
        StZoomAt(in->wheel > 0 ? 1.15f : 1 / 1.15f, in->mx, in->my);
        in->wheel = 0;
    }
    if (in->rpressed && over) {
        st.drag = ST_DRAG_PAN;
        st.press_x = in->mx, st.press_y = in->my, st.pan0_x = st.pan_x, st.pan0_y = st.pan_y;
    }
    if (st.drag == ST_DRAG_PAN) {
        st.pan_x = st.pan0_x - (in->mx - st.press_x) / StZ();
        st.pan_y = st.pan0_y - (in->my - st.press_y) / StZ();
        if (!in->rdown) {
            st.drag = ST_DRAG_NONE;
            if (fabsf(in->mx - st.press_x) + fabsf(in->my - st.press_y) <= ShDp(4)) { // surukleme degil: menu (27.5c)
                st.pan_x = st.pan0_x, st.pan_y = st.pan0_y;
                StContextMenu(st.press_x, st.press_y);
            }
        }
        return;
    }
    if (in->pressed && over && st.drag == ST_DRAG_NONE) {
        shu.focus = 0; // acik yazi alani yazar
        st.press_x = in->mx, st.press_y = in->my;
        st.moved = false;
        const StPort* port = over_map ? NULL : StPortAt(in->mx, in->my);
        bool corner = false;
        int node = over_map || port ? -1 : StNodeAt(in->mx, in->my),
            group = over_map || port || node >= 0 ? -1 : StGroupAt(in->mx, in->my, &corner);
        if (over_map)
            st.drag = ST_DRAG_MAP;
        else if (port) {
            st.drag = ST_DRAG_LINK;
            st.drag_node = port->node, st.drag_choice = port->choice;
            StSelect(port->node);
        } else if (node >= 0) {
            if (in->double_click) {
                StSelect(node);
                st.focus_text = true, st.focus_choice = -1;
            } else {
                if (in->shift)
                    st.marked[node] = !st.marked[node];
                else if (!st.marked[node])
                    StClearMarks();
                StSelect(node);
                st.drag = ST_DRAG_NODE;
                st.drag_node = node;
            }
        } else if (group >= 0) {
            StSelect(-1);
            st.group = group;
            st.drag_group = group;
            st.drag = corner ? ST_DRAG_SIZE : ST_DRAG_GROUP;
            const EdDlgGroup* g = &ed_story.group[group];
            for (int i = 0; i < ed_story.nodes; ++i)
                st.carried[i] = ed_story.node[i].x >= g->x && ed_story.node[i].y >= g->y && ed_story.node[i].x < g->x + g->w &&
                                ed_story.node[i].y < g->y + g->h;
        } else if (in->double_click) {
            st.node = -1;
            StAddNode(ED_NODE_SAY, true);
        } else {
            st.drag = ST_DRAG_BAND;
            if (!in->shift) StClearMarks();
            StSelect(-1);
            st.group = -1;
        }
    }
    if (st.drag == ST_DRAG_NONE) return;
    if (fabsf(in->mx - st.press_x) + fabsf(in->my - st.press_y) > ShDp(4)) st.moved = true;
    if (st.drag == ST_DRAG_MAP && st.map.w > 0) { // kucuk harita: tikla ve surukle, gorunum oraya gelir
        f32 x0 = st.map.x, y0 = st.map.y;
        (void)x0, (void)y0;
    }
    if (in->down && !in->released) return;
    // Birakma.
    int drag = st.drag;
    st.drag = ST_DRAG_NONE;
    f32 dx, dy;
    StDragOffset(&dx, &dy);
    if (drag == ST_DRAG_NODE && st.moved && (dx || dy)) {
        int list[ED_DLG_NODES], n = 0;
        for (int i = 0; i < ed_story.nodes; ++i)
            if (st.marked[i] || i == st.drag_node) list[n++] = i;
        StDone(EdStoryMoveMany(list, n, (int)dx, (int)dy), n > 1 ? "Düğümler taşındı." : "Düğüm taşındı.");
    } else if (drag == ST_DRAG_LINK && st.moved) {
        int target = StNodeAt(in->mx, in->my);
        if (target >= 0) {
            char key[48];
            strcpy_s(key, sizeof(key), ed_story.node[target].key);
            StDone(EdStoryLink(st.drag_node, st.drag_choice, key), "Bağlandı.");
        } else if (ShHover(st.canvas))
            StMenuOpen(in->mx, in->my, st.drag_node, st.drag_choice);
    } else if (drag == ST_DRAG_BAND && st.moved) {
        f32 x0 = fminf(st.press_x, in->mx), y0 = fminf(st.press_y, in->my), x1 = fmaxf(st.press_x, in->mx),
            y1 = fmaxf(st.press_y, in->my);
        int first = -1;
        for (int i = 0; i < ed_story.nodes; ++i) {
            ShRect b = st.views[i].box;
            if (b.x < x1 && b.x + b.w > x0 && b.y < y1 && b.y + b.h > y0) {
                st.marked[i] = true;
                if (first < 0) first = i;
            }
        }
        StSelect(first);
    } else if (drag == ST_DRAG_GROUP && st.moved && (dx || dy) && st.drag_group < ed_story.groups) {
        const EdDlgGroup g = ed_story.group[st.drag_group];
        int list[ED_DLG_NODES], n = 0;
        for (int i = 0; i < ed_story.nodes; ++i)
            if (st.carried[i]) list[n++] = i;
        bool ok = EdStorySetGroup(st.drag_group, NULL, g.x + (int)dx, g.y + (int)dy, g.w, g.h) &&
                  (!n || EdStoryMoveMany(list, n, (int)dx, (int)dy));
        StDone(ok, "Çerçeve taşındı.");
    } else if (drag == ST_DRAG_SIZE && st.moved && st.drag_group < ed_story.groups) {
        const EdDlgGroup g = ed_story.group[st.drag_group];
        StDone(EdStorySetGroup(st.drag_group, NULL, g.x, g.y, g.w + (int)dx, g.h + (int)dy), "Çerçeve boyutlandı.");
    }
    memset(st.carried, 0, sizeof(st.carried));
}
// Kisayollar (yazi alani odakta degilken ve fare ekrandayken).
static void StKeys(bool inside) {
    ShInput* in = &shu.in;
    if (shu.focus || !inside || st.menu) return;
    int list[ED_DLG_NODES], n = StSelection(list);
    if (in->del) StDeleteSelection();
    if (in->copy && n) {
        EdStoryCopy(list, n);
        StSetStatus(n > 1 ? "Düğümler kopyalandı (Ctrl+V yapıştırır)." : "Düğüm kopyalandı (Ctrl+V yapıştırır).");
    }
    if (in->paste)
        StPasteAt(ShHover(st.canvas) ? StWX(in->mx) : StWX(st.canvas.x + st.canvas.w * 0.5f),
                  ShHover(st.canvas) ? StWY(in->my) : StWY(st.canvas.y + st.canvas.h * 0.5f));
    if (in->duplicate && n) {
        int count = 0, first = EdStoryDuplicate(list, n, &count);
        if (first >= 0) {
            StClearMarks();
            for (int i = first; i < first + count && i < ED_DLG_NODES; ++i) st.marked[i] = true;
            StSelect(first);
            StEnsureVisible(first);
            StSetStatus("Çoğaltıldı.");
        } else
            StSetStatus(ed.error);
    }
    if (in->find) shu.focus = ShId("st.search", 0);
    if (in->enter && st.node >= 0) st.focus_text = true, st.focus_choice = -1;
    if (in->tab) StAddNode(ED_NODE_SAY, false);
    if (in->escape) {
        StClearMarks();
        StSelect(-1);
        st.group = -1;
    }
    for (int c = 0; c < in->char_count; ++c)
        if (in->chars[c] == 'f' || in->chars[c] == 'F') StFit();
    if ((in->left || in->right || in->up || in->down_key) && n) {
        int step = in->shift ? 50 : 10,
            dx = in->left    ? -step
                 : in->right ? step
                             : 0,
            dy = in->up         ? -step
                 : in->down_key ? step
                                : 0;
        StDone(EdStoryMoveMany(list, n, dx, dy), "Taşındı.");
    }
}
// --- Cizim ------------------------------------------------------------------------------------------------------------
static void StGroups(void) {
    const ShTheme* t = &shu.theme;
    for (int g = 0; g < ed_story.groups; ++g) {
        const EdDlgGroup* k = &ed_story.group[g];
        f32 x = (f32)k->x, y = (f32)k->y, w = (f32)k->w, h = (f32)k->h;
        if ((st.drag == ST_DRAG_GROUP || st.drag == ST_DRAG_SIZE) && st.moved && st.drag_group == g) {
            f32 dx, dy;
            StDragOffset(&dx, &dy);
            if (st.drag == ST_DRAG_GROUP)
                x += dx, y += dy;
            else
                w = fmaxf(120, w + dx), h = fmaxf(80, h + dy);
        }
        ShRect r = {StSX(x), StSY(y), w * StZ(), h * StZ()};
        bool on = st.group == g;
        ShFillRound(StR(r), 8 * st.zoom, StMix(t->panel, t->bg, 0.35f));
        ShRect bar = {r.x, r.y, r.w, 22 * StZ()};
        ShFillRound(StR(bar), 8 * st.zoom, on ? t->accent_soft : StMix(t->border, t->bg, 0.6f));
        if (st.zoom >= 0.45f)
            ShPvLine(StR((ShRect){bar.x + 8 * StZ(), bar.y, bar.w - 16 * StZ(), bar.h}), 12 * st.zoom, on ? t->accent : t->dim,
                     k->title);
        ShFill(StR((ShRect){r.x + r.w - 6 * StZ(), r.y + r.h - 6 * StZ(), 6 * StZ(), 6 * StZ()}),
               on ? t->accent : t->border); // kose
    }
}
static void StMinimap(void) {
    const ShTheme* t = &shu.theme;
    if (!ed_story.nodes || st.canvas.w < ShDp(360) || st.canvas.h < ShDp(240)) {
        st.map = (ShRect){0, 0, 0, 0};
        return;
    }
    f32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < ed_story.nodes; ++i) {
        x0 = fminf(x0, (f32)ed_story.node[i].x), y0 = fminf(y0, (f32)ed_story.node[i].y);
        x1 = fmaxf(x1, (f32)ed_story.node[i].x + ST_NODE_W), y1 = fmaxf(y1, (f32)ed_story.node[i].y + st.views[i].box.h / StZ());
    }
    f32 vx0 = StWX(st.canvas.x), vy0 = StWY(st.canvas.y), vx1 = StWX(st.canvas.x + st.canvas.w),
        vy1 = StWY(st.canvas.y + st.canvas.h);
    x0 = fminf(x0, vx0), y0 = fminf(y0, vy0), x1 = fmaxf(x1, vx1), y1 = fmaxf(y1, vy1);
    ShRect m = {st.canvas.x + st.canvas.w - ShDp(188), st.canvas.y + st.canvas.h - ShDp(128), ShDp(180), ShDp(120)};
    st.map = m;
    f32 k = fminf((m.w - ShDp(8)) / (x1 - x0), (m.h - ShDp(8)) / (y1 - y0)), ox = m.x + ShDp(4), oy = m.y + ShDp(4);
    ShFillRound(m, 6, t->panel);
    ShOutline(m, t->border);
    for (int i = 0; i < ed_story.nodes; ++i) {
        f32 nx = ox + ((f32)ed_story.node[i].x - x0) * k, ny = oy + ((f32)ed_story.node[i].y - y0) * k;
        ShFill((ShRect){nx, ny, fmaxf(2, ST_NODE_W * k), fmaxf(2, st.views[i].box.h / StZ() * k)},
               i == st.node ? t->accent : ed_node_colors[EdNodeType(&ed_story, i)]);
    }
    ShOutline((ShRect){ox + (vx0 - x0) * k, oy + (vy0 - y0) * k, (vx1 - vx0) * k, (vy1 - vy0) * k}, t->text);
    if (st.drag == ST_DRAG_MAP && shu.in.down) { // surukle: gorunumun ortasi oraya
        f32 wx = x0 + (shu.in.mx - ox) / k, wy = y0 + (shu.in.my - oy) / k;
        st.pan_x = wx - st.canvas.w * 0.5f / StZ();
        st.pan_y = wy - st.canvas.h * 0.5f / StZ();
    }
}
static void StMenu(void) {
    if (!st.menu) return;
    const ShTheme* t = &shu.theme;
    ShRect m = st.menu_box;
    if (m.x + m.w > st.area.x + st.area.w) m.x = st.area.x + st.area.w - m.w;
    if (m.y + m.h > st.area.y + st.area.h) m.y = st.area.y + st.area.h - m.h;
    st.menu_box = m;
    ShFillRound(m, 6, t->border);
    ShFillRound(ShInset(m, 1), 5, t->panel);
    int count = ED_NODE_TYPES + (st.menu_node >= 0);
    for (int i = 0; i < count; ++i) {
        ShRect row = {m.x + ShDp(4), m.y + ShDp(4) + (f32)i * ShDp(24), m.w - ShDp(8), ShDp(24)};
        if (ShHover(row)) ShFillRound(row, 4, t->hover);
        u32 color = i < ED_NODE_TYPES ? ed_node_colors[i] : t->dim;
        ShFillRound((ShRect){row.x + ShDp(6), row.y + ShDp(8), ShDp(8), ShDp(8)}, 4, color);
        ShPvLine((ShRect){row.x + ShDp(20), row.y, row.w - ShDp(24), row.h}, 12, t->text,
                 i < ED_NODE_TYPES ? ed_node_names[i] : "Son (diyalog biter)");
    }
}
static void StToolbar(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    f32 h = ShDp(26), x = r.x, y = r.y, gap = ShDp(4);
    // Diyalog secimi.
    int list[64], count = 0, at = -1;
    for (int i = 0; i < ed.project.count && count < 64; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_DIALOGUE) {
            if (i == st.asset) at = count;
            list[count++] = i;
        }
    if (LoSmallButton(ShId("st.dprev", 0), (ShRect){x, y, h, h}, "‹") && count)
        st.want_asset = list[at <= 0 ? count - 1 : at - 1];
    x += h + gap;
    f32 name_w = fminf(ShDp(200), r.w * 0.24f);
    ShFillRound((ShRect){x, y, name_w, h}, 5, t->panel_alt);
    ShPvLine((ShRect){x + ShDp(8), y, name_w - ShDp(12), h}, 12, t->text,
             st.asset >= 0 ? ed.project.entries[st.asset].id : "Diyalog yok");
    x += name_w + gap;
    if (LoSmallButton(ShId("st.dnext", 0), (ShRect){x, y, h, h}, "›") && count)
        st.want_asset = list[at < 0 || at + 1 >= count ? 0 : at + 1];
    x += h + gap;
    f32 bw = ShTextWidth(SH_FONT_BODY, "+ Yeni diyalog", 12) + ShDp(20);
    if (LoRowButton(ShId("st.newdlg", 0), (ShRect){x, y, bw, h}, "+ Yeni diyalog", false)) {
        char name[48];
        for (int k = 1; k < 1000; ++k) {
            snprintf(name, sizeof(name), "diyalog%d", k);
            char ref[64];
            snprintf(ref, sizeof(ref), "@dialogue.%s", name);
            if (EdFindAsset(ref) < 0) break;
        }
        int made = EdStoryNewDialogue(name);
        StDone(made >= 0, "Yeni diyalog oluştu.");
        if (made >= 0) st.want_asset = made;
    }
    x += bw + gap * 3;
    { // gorunum: tuval | senaryo (25.6b)
        static const char* views[2] = {"Tuval", "Senaryo"};
        for (int v = 0; v < 2; ++v) {
            f32 w = ShTextWidth(SH_FONT_BODY, views[v], 12) + ShDp(22);
            ShRect b = {x, y, w, h};
            ShFieldSeen(ShId("st.view", v), b);
            if (LoRowButton(ShId("st.view", v), b, views[v], st.script_view == (v == 1))) {
                st.script_view = v == 1;
                st.script_asset = -1; // yeniden uret
                if (shu.focus == ShId("st.script", 0)) shu.focus = 0;
            }
            x += w + gap;
        }
        x += gap * 2;
    }
    // Arama (sagda).
    f32 search_w = fminf(ShDp(220), r.x + r.w - x - ShDp(4));
    if (search_w > ShDp(90)) {
        ShRect sr = {r.x + r.w - search_w, y, search_w, h};
        char before[64];
        strcpy_s(before, sizeof(before), st.query);
        ShTextBox(ShId("st.search", 0), sr, st.query, sizeof(st.query), "Ara… (Ctrl+F)");
        if (strcmp(before, st.query)) st.found = -1;
        if (shu.focus == ShId("st.search", 0) && shu.in.enter) { // sonraki eslesme
            shu.in.enter = false;
            for (int k = 1; k <= ed_story.nodes; ++k) {
                int i = (st.found + k) % (ed_story.nodes ? ed_story.nodes : 1);
                if (i >= 0 && i < ed_story.nodes && StMatches(i)) {
                    st.found = i;
                    StClearMarks();
                    StSelect(i);
                    StCenterOn(i);
                    break;
                }
            }
        }
        if (shu.focus == ShId("st.search", 0) && shu.in.escape) shu.focus = 0, st.query[0] = 0, shu.in.escape = false;
    }
    // Ikinci satir: yeni dugumler, yerlesim, olcek.
    x = r.x, y = r.y + h + ShDp(4);
    if (st.script_view) { // senaryo: yalniz Uygula ve bicim ipucu
        f32 w = ShTextWidth(SH_FONT_BODY, "Uygula (Ctrl+Enter)", 12) + ShDp(22);
        ShRect b = {x, y, w, h};
        ShFieldSeen(ShId("st.scriptapply", 0), b);
        if (LoRowButton(ShId("st.scriptapply", 0), b, "Uygula (Ctrl+Enter)", false) && shu.focus == ShId("st.script", 0)) shu.focus = 0; // odak gidince yazilir
        ShPvLine((ShRect){x + w + ShDp(10), y, r.w - w - ShDp(14), h}, 12, t->dim,
                 "== ad (durum)   AD: metin   * seçenek -> hedef   -> hedef (SON)   // not   # bilgi");
        (void)selected;
        return;
    }
    for (int i = 0; i < 3; ++i) { // sik kullanilanlar: konusma, secim, kosul (25.6 sade)
        char label[32];
        snprintf(label, sizeof(label), "+ %s", ed_node_names[i]);
        f32 w = ShTextWidth(SH_FONT_BODY, label, 12) + ShDp(26);
        if (x + w > r.x + r.w - ShDp(250)) break;
        ShRect b = {x, y, w, h};
        if (LoRowButton(ShId("st.add", i), b, label, false)) StAddNode(i, false);
        ShFieldSeen(ShId("st.add", i), b);
        ShFillRound((ShRect){b.x + w - ShDp(12), b.y + ShDp(10), ShDp(6), ShDp(6)}, 3, ed_node_colors[i]);
        x += w + gap;
    }
    { // digerleri listede
        static const char* others[ED_NODE_TYPES - 3];
        for (int i = 3; i < ED_NODE_TYPES; ++i) others[i - 3] = ed_node_names[i];
        f32 w = ShDp(96);
        int picked = -1;
        if (x + w <= r.x + r.w - ShDp(250) &&
            ShFieldChoice(ShId("st.addmore", 0), (ShRect){x, y, w, h}, NULL, "+ Diğer", others, ED_NODE_TYPES - 3, &picked) &&
            picked >= 0)
            StAddNode(picked + 3, false);
    }
    f32 rx = r.x + r.w;
    struct {
        const char* label;
        int action;
    } tools[7] = {{"Çerçeve", 0}, {"+", 1}, {"", 2}, {"−", 3}, {"Sığdır", 4}, {"Düzenle", 5}, {"Kapsama", 6}};
    (void)EdBotsLoad();
    for (int k = 0; k < 7; ++k) {
        char zoom[16];
        const char* label = tools[k].label;
        if (tools[k].action == 2) snprintf(zoom, sizeof(zoom), "%d%%", (int)(st.zoom * 100 + 0.5f)), label = zoom;
        f32 w = tools[k].action == 1 || tools[k].action == 3 ? h : ShTextWidth(SH_FONT_BODY, label, 12) + ShDp(18);
        if (tools[k].action == 6 && (rx - w < x + gap || (!ed_bots.seen_trials && !st.cover))) break; // olcum yoksa ya da yer yoksa: sag tik menusunde
        rx -= w;
        ShRect b = {rx, y, w, h};
        rx -= gap;
        ShFieldSeen(ShId("st.tool", tools[k].action), b);
        if (tools[k].action == 2) {
            ShPvLine((ShRect){b.x + ShDp(4), b.y, b.w, b.h}, 12, t->dim, label);
            continue;
        }
        bool hit = tools[k].action == 1 || tools[k].action == 3 ? LoSmallButton(ShId("st.tool", tools[k].action), b, label)
                                                                : LoRowButton(ShId("st.tool", tools[k].action), b, label, tools[k].action == 6 && st.cover);
        if (tools[k].action == 6) ShHint(b, "Botlar hangi kartı ve seçeneği kaç denemede gördü (Test · Kapsama)");
        if (!hit) continue;
        if (tools[k].action == 6) st.cover = !st.cover;
        if (tools[k].action == 0) StAddGroup();
        if (tools[k].action == 1) StZoomAt(1.2f, st.canvas.x + st.canvas.w * 0.5f, st.canvas.y + st.canvas.h * 0.5f);
        if (tools[k].action == 3) StZoomAt(1 / 1.2f, st.canvas.x + st.canvas.w * 0.5f, st.canvas.y + st.canvas.h * 0.5f);
        if (tools[k].action == 4) StFit();
        if (tools[k].action == 5) {
            StDone(EdStoryAutoLayout(), "Düzenlendi: girişten sağa doğru.");
            StFit();
        }
    }
    (void)selected;
}
static void StInspector(ShRect r); // story_inspect.c
// Degerler (25.6c): canli onizlemedeki oyunun bayraklari, degerleri ve esyalari; tiklayinca onizlemede degisir (dal denemek
// icin). Motor adim disi degisikligi gecmise capalar.
// Bir deger kutusu: ad ve sayi, sagda - ve +. Donus: -1, 0, +1.
static int StValueCell(ShRect c, const char* minus_key, const char* plus_key, int index, const char* label, u32 fill) {
    const ShTheme* t = &shu.theme;
    ShFillRound(c, 4, fill);
    ShPvLine((ShRect){c.x + ShDp(6), c.y, c.w - c.h * 2 - ShDp(10), c.h}, 12, t->text, label);
    ShRect minus = {c.x + c.w - c.h * 2 - ShDp(2), c.y, c.h, c.h}, plus = {c.x + c.w - c.h, c.y, c.h, c.h};
    ShFieldSeen(ShId(minus_key, index), minus);
    ShFieldSeen(ShId(plus_key, index), plus);
    bool less = LoSmallButton(ShId(minus_key, index), minus, "−"), more = LoSmallButton(ShId(plus_key, index), plus, "+");
    return more ? 1 : less ? -1 : 0;
}
// Bayraga ya da degere sag tik: butun kayitlarda ortak (project.mag 'forever'): yeni oyun ve kayit yuklemek silmez.
static struct {
    char name[32];
    bool flag, forever;
} stv;
static void StValueMenu(ShRect c, const char* name, bool flag, bool forever) {
    if (!ShHover(c) || !shu.in.rpressed) return;
    strcpy_s(stv.name, sizeof(stv.name), name);
    stv.flag = flag, stv.forever = forever;
    static const char* items[1];
    items[0] = forever ? "Yalnız kendi kaydında kalsın" : "Bütün kayıtlarda ortak olsun (yeni oyunda da kalır)";
    ShFieldMenuOpen(ShId("st.vmenu", 0), shu.in.mx, shu.in.my, items, 1);
}
static void StValuesPanel(ShRect r) {
    const ShTheme* t = &shu.theme;
    int picked = -1;
    if (ShFieldMenuPicked(ShId("st.vmenu", 0), &picked) && !picked) {
        char line[96];
        snprintf(line, sizeof(line), "%s %s%s", stv.flag ? "flag" : "value", stv.name, stv.forever ? "" : " forever");
        StDone(EdSetManifestLine(stv.flag ? "flag" : "value", stv.name, NULL, line),
               stv.forever ? "Artık yalnız kendi kaydında." : "Bütün kayıtlarda ortak: yeni oyun ve kayıt yüklemek silmez.");
        return;
    }
    if (!mag_started) {
        ShPvLine((ShRect){r.x, r.y, r.w, ShDp(22)}, 12, t->dim, "Önizleme çalışmıyor: sağda oyun başlayınca değerler burada görünür ve değişir.");
        return;
    }
    f32 cw = ShDp(200), ch = ShDp(24), gap = ShDp(4);
    int cols = (int)((r.w + gap) / (cw + gap));
    if (cols < 1) cols = 1;
    cw = (r.w - gap * (f32)(cols - 1)) / (f32)cols;
    f32 total = (f32)((st.vcells + cols - 1) / cols) * (ch + gap);
    if (ShHover(r) && shu.in.wheel) st.vscroll -= shu.in.wheel * (ch + gap);
    if (st.vscroll > total - r.h) st.vscroll = total - r.h;
    if (st.vscroll < 0) st.vscroll = 0;
    int cell = 0;
#define ST_CELL() ((ShRect){r.x + (f32)(cell % cols) * (cw + gap), r.y + (f32)(cell / cols) * (ch + gap) - st.vscroll, cw, ch})
#define ST_CELL_SHOWN(c) (c.y >= r.y - 1 && c.y + c.h <= r.y + r.h + 1)
    char label[96];
    for (int i = 0; i < ed.project.flag_count; ++i, ++cell) { // bayrak: tikla ac/kapat
        ShRect c = ST_CELL();
        if (!ST_CELL_SHOWN(c)) continue;
        int id = MagGameValueId(ed.project.flags[i]);
        bool on = id >= 0 && Get(GAME, id) != 0, forever = ed.project.flag_forever[i] != 0;
        snprintf(label, sizeof(label), "%s %s%s", on ? "✓" : "○", ed.project.flags[i], forever ? " ∞" : "");
        ShFieldSeen(ShId("st.vflag", i), c);
        StValueMenu(c, ed.project.flags[i], true, forever);
        if (LoRowButton(ShId("st.vflag", i), c, label, on) && id >= 0) {
            (void)Set(GAME, id, on ? 0.0f : 1.0f);
            StSetStatus(on ? "Bayrak kapatıldı (önizlemede)." : "Bayrak açıldı (önizlemede).");
        }
    }
    for (int i = 0; i < ed.project.value_count; ++i, ++cell) { // deger: - +
        ShRect c = ST_CELL();
        if (!ST_CELL_SHOWN(c)) continue;
        int id = MagGameValueId(ed.project.values[i]), v = id >= 0 ? (int)Get(GAME, id) : 0;
        bool forever = ed.project.value_forever[i] != 0;
        snprintf(label, sizeof(label), "%s: %d%s", ed.project.values[i], v, forever ? " ∞" : "");
        StValueMenu(c, ed.project.values[i], false, forever);
        int step = StValueCell(c, "st.vminus", "st.vplus", i, label, t->panel_alt);
        if (step && id >= 0) (void)Set(GAME, id, (f32)(v + step));
    }
    for (int a = 0, k = 0; a < ed.project.count; ++a) { // esya: adet - +
        if (ed.project.entries[a].type != MAG_CONTENT_ITEM) continue;
        int item = k++;
        ShRect c = ST_CELL();
        ++cell;
        if (!ST_CELL_SHOWN(c)) continue;
        const char* dot = strchr(ed.project.entries[a].id, '.');
        int count = ItemCount(item);
        snprintf(label, sizeof(label), "%s ×%d", dot ? dot + 1 : ed.project.entries[a].id, count);
        int step = StValueCell(c, "st.iminus", "st.iplus", item, label, count ? StMix(t->accent, t->panel_alt, 0.75f) : t->panel_alt);
        if (step < 0 && count > 0) (void)SpendItem(item, 1);
        if (step > 0) (void)AddItem(item, 1);
    }
    for (int i = 0; i < MAG_COUNTS; ++i, ++cell) { // oynanis sayaclari (Eksikler 7): akilli cevaplari denemek icin
        ShRect c = ST_CELL();
        if (!ST_CELL_SHOWN(c)) continue;
        snprintf(label, sizeof(label), "%s: %d", ed_count_labels[i], PlayCount(i));
        int step = StValueCell(c, "st.cminus", "st.cplus", i, label, t->panel_alt);
        if (step && PlayCount(i) + step >= 0) {
            if (i == COUNT_MINUTES)
                mag_tale.steps += step * 3600;
            else
                mag_tale.counts[i] += step;
        }
    }
    st.vcells = cell;
#undef ST_CELL
#undef ST_CELL_SHOWN
}
static void StReportPanel(ShRect r); // story_board.c: onizlemenin raporu (28.2)
// Alt panel: senaristin sorunlari (diyalog, gorev, karakter, lore, senaryo); tiklayinca oraya gider. Ustte sekme: Degerler.
static void StProblemsPanel(ShRect r) {
    const ShTheme* t = &shu.theme;
    { // sekmeler (25.6c)
        static const char* tabs[3] = {"Sorunlar", "Değerler (önizleme)", "Rapor"};
        f32 x = r.x, h = ShDp(28);
        ShFill((ShRect){r.x, r.y + h - 1, r.w, 1}, t->border);
        for (int k = 0; k < 3; ++k) {
            f32 w = ShTabWidth(tabs[k]);
            ShRect b = {x, r.y, w, h};
            ShFieldSeen(ShId("st.ptab", k), b);
            if (ShTab(ShId("st.ptab", k), b, tabs[k], st.panel_tab == k)) st.panel_tab = k;
            x += w + ShDp(2);
        }
        r.y += h + ShDp(6), r.h -= h + ShDp(6);
        if (st.panel_tab == 1) {
            StValuesPanel(r);
            return;
        }
        if (st.panel_tab == 2) {
            StReportPanel(r);
            return;
        }
    }
    f32 line = ShDp(22), y = r.y;
    int shown = 0, total = 0;
    for (int i = 0; i < ed_problem_count; ++i) {
        const EdProblem* p = &ed_problems[i];
        int asset = EdProblemAsset(p);
        MagContentType type = asset >= 0 && asset < ed.project.count ? ed.project.entries[asset].type : MAG_CONTENT_TYPES;
        if (type != MAG_CONTENT_DIALOGUE && type != MAG_CONTENT_QUEST && type != MAG_CONTENT_CHARACTER &&
            type != MAG_CONTENT_LORE && type != MAG_CONTENT_SCENARIO)
            continue;
        ++total;
        if (y + line > r.y + r.h) continue;
        ShRect row = {r.x, y, r.w, line};
        ShFieldSeen(ShId("st.problem", shown), row);
        if (ShClick(ShId("st.problem", shown), row) && type == MAG_CONTENT_DIALOGUE) {
            st.want_asset = asset;
            if (EdStoryOpen(asset)) {
                int node = EdStoryProblemNode(p);
                st.asset = asset;
                StClearMarks();
                StSelect(node);
                if (node >= 0) StCenterOn(node);
            }
        }
        if (ShHover(row)) ShFillRound(row, 4, t->hover);
        ShFillRound((ShRect){row.x + ShDp(4), row.y + ShDp(7), ShDp(8), ShDp(8)}, 4, p->error ? 0xE06C75 : 0xE5C07B);
        char text[480];
        snprintf(text, sizeof(text), "%s", p->say);
        ShPvLine((ShRect){row.x + ShDp(18), row.y, row.w - ShDp(22), row.h}, 12, t->text, text);
        y += line;
        ++shown;
    }
    if (!total) ShPvLine((ShRect){r.x, r.y, r.w, line}, 12, t->dim, "Senaryoda sorun yok.");
}
static void StEmpty(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    ShRect box = {r.x + r.w * 0.5f - ShDp(200), r.y + r.h * 0.35f, ShDp(400), ShDp(120)};
    ShFillRound(box, 10, t->panel_alt);
    ShTextIn(SH_FONT_BOLD, (ShRect){box.x, box.y + ShDp(12), box.w, ShDp(26)}, 16, t->text, "Henüz diyalog yok", SH_ALIGN_CENTER);
    ShTextIn(SH_FONT_BODY, (ShRect){box.x, box.y + ShDp(40), box.w, ShDp(20)}, 12, t->dim,
             "İlk diyalog bir dokunuşla: konuşan yoksa oluşur.", SH_ALIGN_CENTER);
    ShRect b = {box.x + box.w * 0.5f - ShDp(90), box.y + ShDp(70), ShDp(180), ShDp(34)};
    ShFieldSeen(ShId("st.first", 0), b);
    if (ShButton(ShId("st.first", 0), b, "+ Yeni diyalog", SH_BUTTON_PRIMARY)) {
        int made = EdStoryNewDialogue("diyalog1");
        StDone(made >= 0, "Yeni diyalog oluştu.");
        if (made >= 0) *selected = st.want_asset = made;
    }
    if (st.status[0])
        ShTextIn(SH_FONT_BODY, (ShRect){box.x, box.y + box.h + ShDp(8), box.w, ShDp(20)}, 12, 0xE5C07B, st.status,
                 SH_ALIGN_CENTER);
}
// --- Ekran -------------------------------------------------------------------------------------------------------------------
static f32 StSectionBar(ShRect r, int* selected); // story_books.c (25.6d)
static void BdPending(uint64_t id, const char* text); // story_board.c: sahne notu
static bool StBooks(ShRect r, int* selected);
static void StScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    StDefaults();
    // Bekleyen yazi (secim degisti, alan cizilmedi): hedefine yazilir.
    {
        uint64_t id;
        static char text[2200];
        const bool pending = ShAreaPending(&id, text, sizeof(text));
        if (pending) BdPending(id, text);
        if (pending && id == st.area_id && st.asset == ed_story_asset) {
            if (st.area_kind == 0 && st.area_index < ed_story.nodes && strcmp(text, ed_story.node[st.area_index].text))
                StDone(EdStorySetText(st.area_index, text), "Metin yazıldı.");
            if (st.area_kind == 1 && st.area_index < ed_story.choices && strcmp(text, ed_story.choice[st.area_index].text))
                StDone(EdStorySetChoiceText(st.area_index, text), "Seçenek yazıldı.");
        }
    }
    { // bolumler (25.6d): Diyaloglar | Gorevler | Karakterler | Lore | Ceviri | Film seridi
        f32 bar = StSectionBar(r, selected);
        r.y += bar, r.h -= bar;
        ShRect body = r;
        body.h -= ShDp(20); // altta durum satiri
        if (StBooks(body, selected)) {
            if (st.status[0]) ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - ShDp(19), r.w - ShDp(8), ShDp(20)}, 12, 0xE5C07B, st.status);
            return;
        }
    }
    st.area = r;
    // Acik diyalog: istenen, kenarda secilen ya da ilk diyalog.
    if (st.want_asset >= 0) { // ayni diyalogda secim kalir (sorunlar panelinden duguma gidis)
        if (st.want_asset != st.asset) {
            StSelect(-1);
            StClearMarks();
            sh_pv.talk_from[0] = 0; // baska diyalog: onizleme girisinden
        }
        st.asset = st.want_asset;
        st.want_asset = -1;
        *selected = st.asset;
    }
    if (*selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_DIALOGUE &&
        *selected != st.asset) {
        st.asset = *selected;
        StSelect(-1);
        StClearMarks();
        sh_pv.talk_from[0] = 0;
    }
    if (st.asset < 0 || st.asset >= ed.project.count || ed.project.entries[st.asset].type != MAG_CONTENT_DIALOGUE) {
        st.asset = -1;
        for (int i = 0; i < ed.project.count && st.asset < 0; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_DIALOGUE) st.asset = i;
    }
    if (st.asset < 0) {
        StEmpty(r, selected);
        return;
    }
    if (*selected != st.asset &&
        !(*selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_DIALOGUE))
        *selected = st.asset; // canli onizleme bu diyalogu oynatir
    if (!EdStoryOpen(st.asset)) {
        ShBroken(r, st.asset, ed.error);
        return;
    }
    if (st.revision != ed_revision) { // geri al / dis degisiklik: secim anahtarla korunur, isaretler biter
        st.revision = ed_revision;
        st.node = EdDlgNodeAt(&ed_story, st.node_key);
        if (st.group >= ed_story.groups) st.group = -1;
        for (int i = ed_story.nodes; i < ED_DLG_NODES; ++i) st.marked[i] = false;
    }
    st.node = st.node_key[0] ? EdDlgNodeAt(&ed_story, st.node_key) : -1;
    // Yerlesim.
    f32 bar_h = ShDp(26) * 2 + ShDp(4), status_h = ShDp(22), gap = ShDp(6);
    f32 side = fminf(fmaxf(r.w * 0.40f, ShDp(220)), ShDp(560)); // tuval oncelikli, panel rahat okunur
    side = ShInnerSplit(4, (ShRect){r.x, r.y + bar_h + gap, r.w, r.h - bar_h - gap - status_h}, side, gap, true);
    st.bar = (ShRect){r.x, r.y, r.w, bar_h};
    st.canvas = (ShRect){r.x, r.y + bar_h + gap, r.w - side - gap, r.h - bar_h - gap - status_h};
    st.inspector = (ShRect){r.x + r.w - side, st.canvas.y, side, st.canvas.h};
    if (st.fit_asset != st.asset && st.canvas.w > 40) { // acilinca sigdir
        st.fit_asset = st.asset;
        StFit();
    }
    if (st.script_view) { // senaryo gorunumu (25.6b)
        StToolbar(st.bar, selected);
        ShRect area = {r.x, st.canvas.y, r.w - side - gap, st.canvas.h};
        uint64_t id = ShId("st.script", 0);
        bool focused = shu.focus == id;
        if (!focused && !st.script_held && (st.script_asset != st.asset || st.script_revision != ed_revision)) {
            if (!EdStoryScriptText(&ed_story, st.script, sizeof(st.script))) st.script[0] = 0;
            st.script_asset = st.asset, st.script_revision = ed_revision;
        }
        ShFillRound(area, 6, t->panel_alt);
        int result = ShTextArea(id, ShInset(area, 4), st.script, sizeof(st.script), 14, SH_AREA_MULTILINE, "== giris\nAD: İlk satır.\n-> SON");
        if (result == SH_AREA_COMMIT) {
            int line = 0;
            bool ok = EdStoryApplyScript(st.script, &line);
            st.script_held = !ok, st.script_line = line;
            if (ok) st.script_asset = -1; // modelden yeniden (anahtarlar, bilgi satirlari)
            StDone(ok, "Senaryo uygulandı: tuvalde görünür (Ctrl+Z geri alır).");
        }
        if (result == SH_AREA_CANCEL) st.script_held = false, st.script_asset = -1;
        StInspector(st.inspector);
        ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - status_h, r.w - ShDp(8), status_h}, 12, st.status[0] ? 0xE5C07B : t->dim,
                 st.status[0] ? st.status : "Yaz, sonra Ctrl+Enter ya da Uygula · Esc vazgeçer · Tuval'e dönünce aynı diyalog");
        return;
    }
    // Olcu (portlar), girdi, yeniden olcu ve cizim.
    st.port_count = 0;
    for (int i = 0; i < ed_story.nodes; ++i) StNode(i, false);
    StToolbar(st.bar, selected);
    StCanvasInput();
    StKeys(ShHover(r));
    st.node = st.node_key[0] ? EdDlgNodeAt(&ed_story, st.node_key) : -1;
    st.port_count = 0;
    for (int i = 0; i < ed_story.nodes; ++i) StNode(i, false);
    if (AnBuffer(&st.view, (int)st.canvas.w, (int)st.canvas.h)) {
        AnTarget(&st.view);
        ShFill((ShRect){0, 0, st.canvas.w, st.canvas.h}, StMix(t->bg, 0x000000, 0.85f));
        f32 grid = 40 * StZ(); // izgara
        if (grid > 8)
            for (f32 gx = fmodf(-st.pan_x * StZ(), grid); gx < st.canvas.w; gx += grid)
                ShFill((ShRect){gx < 0 ? gx + grid : gx, 0, 1, st.canvas.h}, StMix(t->border, t->bg, 0.35f));
        if (grid > 8)
            for (f32 gy = fmodf(-st.pan_y * StZ(), grid); gy < st.canvas.h; gy += grid)
                ShFill((ShRect){0, gy < 0 ? gy + grid : gy, st.canvas.w, 1}, StMix(t->border, t->bg, 0.35f));
        StGroups();
        StEdges();
        for (int i = 0; i < ed_story.nodes; ++i)
            if (i != st.node) StNode(i, true);
        if (st.node >= 0) StNode(st.node, true);
        if (st.drag == ST_DRAG_LINK && st.drag_node >= 0) { // surukelenen baglanti
            const StPort* from = NULL;
            for (int p = 0; p < st.port_count; ++p)
                if (st.ports[p].node == st.drag_node && st.ports[p].choice == st.drag_choice) from = &st.ports[p];
            if (from) StBezier(from->x, from->y, shu.in.mx, shu.in.my, t->accent);
            int target = StNodeAt(shu.in.mx, shu.in.my);
            if (target >= 0) ShOutline(StR(st.views[target].box), t->accent);
        }
        if (st.drag == ST_DRAG_BAND && st.moved) {
            ShRect band = {fminf(st.press_x, shu.in.mx), fminf(st.press_y, shu.in.my), fabsf(shu.in.mx - st.press_x),
                           fabsf(shu.in.my - st.press_y)};
            ShOutline(StR(band), t->accent);
        }
        AnTarget(shu.target);
        AnPresent(&st.view, st.canvas);
    }
    StMinimap();
    StInspector(st.inspector);
    // Durum satiri.
    const char* hint =
        "Çift tık: yeni satır · Tab: sonraki satır · Enter: metni yaz · portu sürükle: bağla (boşluğa bırak: yeni düğüm) · "
        "Delete · Ctrl+C/V/D · Ctrl+F · F: sığdır · sağ tuş: kaydır";
    ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - status_h, r.w - ShDp(8), status_h}, 12, st.status[0] ? 0xE5C07B : t->dim,
             st.status[0] ? st.status : hint);
    StMenu();
}
