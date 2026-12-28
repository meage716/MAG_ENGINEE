// Sunum (Asama 20.3): konusma ve Say ayni yoldan cizilir. Daktilo (TextSpeed), portre ve duygu ({mood}),
// metin efektleri ({shake}, {wave}, {color}) ve {pause}. Duzen olculen genislikle sarar ve sayfalara boler;
// ceviri uzarsa sayfa artar, metin kesilmez. Durum (mag_present) geri sarma kaydina girer; E once sayfayi tamamlar.
static void MagPresentReset(void) {
    memset(&mag_present, 0, sizeof(mag_present));
    mag_present.say_speaker = -1;
}
typedef struct {
    const char *text, *raw; // raw: isaretleri acilmamis metin (anahtar bundan)
    int start, width, lines, font, line;
    const MnCharacter* who;
} MagPresentSource; // width: piksel; line: satir yuksekligi
static struct {
    int asset;
    char id[64];
    bool ok;
    MnCharacter who;
} mag_present_cache[MN_CHARACTERS];
static int mag_present_cache_next;
// Say konusanin portreleri: anlati yukluyse tanimdan, degilse karakter dosyasindan (onbellek).
static const MnCharacter* MagPresentWho(int asset) {
    if (asset < 0 || asset >= mag_project.count || mag_project.entries[asset].type != MAG_CONTENT_CHARACTER) return NULL;
    const char* id = mag_project.entries[asset].id;
    if (mag_narrative.enabled)
        for (int k = 0; k < mag_narrative_def.characters_count; ++k)
            if (!strcmp(mag_narrative_def.characters[k].key, id)) return &mag_narrative_def.characters[k];
    for (int i = 0; i < MN_CHARACTERS; ++i)
        if (mag_present_cache[i].asset == asset + 1 && !strcmp(mag_present_cache[i].id, id))
            return mag_present_cache[i].ok ? &mag_present_cache[i].who : NULL;
    int slot = mag_present_cache_next;
    mag_present_cache_next = (mag_present_cache_next + 1) % MN_CHARACTERS;
    static char text[32768];
    char keep[256];
    strcpy_s(keep, sizeof(keep), mag_narrative_error);
    mag_present_cache[slot].asset = asset + 1;
    strcpy_s(mag_present_cache[slot].id, sizeof(mag_present_cache[slot].id), id);
    mag_present_cache[slot].ok = MagReadDataText(mag_project.entries[asset].file, text, sizeof(text)) &&
                                 MnParseCharacter(text, &mag_present_cache[slot].who);
    if (mag_present_cache[slot].ok) MnCopy(mag_present_cache[slot].who.key, sizeof(mag_present_cache[slot].who.key), id);
    strcpy_s(mag_narrative_error, sizeof(mag_narrative_error), keep);
    return mag_present_cache[slot].ok ? &mag_present_cache[slot].who : NULL;
}
// Ceviri (Asama 21.2): kalici kimlikle etkin dilin metni; yoksa kaynak.
static int MnPickAlt(int node); // narrative.c
static const char* MnNodeRaw(int node) { // ceviri, isaretler acilmamis
    char id[112];
    const MnNode* n = &mag_narrative_def.nodes[node];
    sprintf_s(id, sizeof(id), "%s/%s", mag_narrative_def.dialogues[n->dialogue].key, n->key);
    return MagTr(id, n->text);
}
static const char* MnNodeOwnText(int node) { // dugumun kendi metni (akilli cevabi degil)
    return MagExpand(MnNodeRaw(node));
}
static const char* MnChoiceRaw(int choice) {
    char id[112];
    const MnChoice* c = &mag_narrative_def.choices[choice];
    sprintf_s(id, sizeof(id), "%s/%s", mag_narrative_def.dialogues[mag_narrative_def.nodes[c->node].dialogue].key, c->key);
    return MagTr(id, c->text);
}
static const char* MnChoiceText(int choice) {
    return MagExpand(MnChoiceRaw(choice));
}
static const char* MnNodeText(int node) { // acik dugumde secilen akilli cevap (Eksikler 7), yoksa dugumun metni
    return mag_narrative.alt > 0 && node == mag_narrative.node ? MnChoiceText(mag_narrative.alt - 1) : MnNodeOwnText(node);
}
static bool MnRuleMet(const MnRule* rule); // narrative.c
static const char* MnCharacterName(const MnCharacter* who) { // kosullu ad (name_if): ilk tutan
    char id[80];
    for (int i = 0; i < who->aliases; ++i)
        if (MnRuleMet(&who->alias[i].rule)) {
            sprintf_s(id, sizeof(id), "%s/name%d", who->key, i + 2);
            return MagTr(id, who->alias[i].name);
        }
    sprintf_s(id, sizeof(id), "%s/name", who->key);
    return MagTr(id, who->name);
}
static const MnCharacter* MnSpeaker(void) { // dugumun konusani (25.6a), yoksa diyalogun
    if (mag_narrative.dialogue < 0) return NULL;
    int node = mag_narrative.node, k = node >= 0 && mag_narrative_def.nodes[node].character >= 0
                                           ? mag_narrative_def.nodes[node].character
                                           : mag_narrative_def.dialogues[mag_narrative.dialogue].character;
    return &mag_narrative_def.characters[k];
}
static bool MagPresentPortrait(const MnCharacter* who) {
    return who && who->portraits > 0 && !mag_talk_look.big;
} // yazinin yaninda kucuk portre
static bool MagPresentBig(const MnCharacter* who) {
    return who && who->portraits > 0 && mag_talk_look.big;
} // 25.7c: kutunun ustunde buyuk portre
// Pencerenin yazi tipi (window_<ad> font=@font.x); verilmediyse oyunun fontu.
static int MagWindowFont(int id) {
    int f = mag_windows[id].font[0] ? MagFontFind(mag_windows[id].font) : -1;
    return f >= 0 ? f : MagFontCurrent();
}
static int MagTalkFont(int id, const MnCharacter* who) { // karakterin kendi fontu once
    int f = who && who->font[0] ? MagFontFind(who->font) : -1;
    return f >= 0 ? f : MagWindowFont(id);
}
static int MagSayWindow(void) { // Say kutusu ya da inceleme kutusu (Inspect, LookAt)
    return mag_present.say_speaker == MAG_SPEAKER_NOTE ? MAG_WIN_NOTE : MAG_WIN_SAY;
}
// Konusma, Say ve inceleme kutusunun yeri: cerceve, yazinin baslangici, genisligi ve bir sayfadaki satir sayisi. Ayar
// verilmediyse eski sabit yerler (5x7'de 12..60 sutun, konusmada 3, Say'de 4 satir); w / h / pad verilince yazi kutuya sigar.
typedef struct {
    f32 left, top, bw, bh, x, y; // x: yazinin solu (kucuk portre varsa onun saginda)
    int width, lines;
    f32 slack; // secenekler sigmiyorsa yazinin altindaki bosluga en cok bu kadar cikar (0: cikmaz)
    bool plate, above; // plate: ad kutunun ustunde; above: secenekler kutunun ustunde
} MagTalkBox;
static void MagFlowMarks(int id, const MagTalkBox* b, bool waiting, u32 accent); // talk_flow.c: sure cubugu, otomatik yazisi
static bool MagTalkPlace(int id, const MnCharacter* who, int font, MagTalkBox* b) {
    const MagWindowLook* l = &mag_windows[id];
    const f32 W = (f32)mag_view_w, H = (f32)mag_view_h;
    const bool talk = id == MAG_WIN_TALK, note = id == MAG_WIN_NOTE, portrait = MagPresentPortrait(who);
    memset(b, 0, sizeof(*b));
    if (talk)
        b->left = 8, b->top = fmaxf(8, H - 242), b->bw = W - 16, b->bh = H - b->top - 8;
    else if (note)
        b->bw = fminf(480, W - 32), b->bh = 74, b->left = (W - b->bw) * 0.5f, b->top = fmaxf(0, H - 100);
    else
        b->left = 20, b->top = fmaxf(0, H - 150), b->bw = W - 40, b->bh = 130;
    const bool shown = MagWindowRect(id, &b->left, &b->top, &b->bw, &b->bh);
    const bool sized = l->has[3] || l->pad > 0, keys = !(l->off & MAG_OFF_KEYS) && !note;
    const f32 side = l->pad > 0 ? (f32)l->pad : talk ? 16.0f : 20.0f, shift = portrait ? 112.0f : 0;
    const int line = MagFontLine(font);
    b->plate = talk ? mag_talk_look.name[0] || MagPresentBig(who) || (who && who->look.plate[0]) : !note && who;
    b->above = talk && (l->choices ? l->choices == 2 : l->has[3] && b->bh < 200);
    b->x = b->left + side + shift;
    if (l->pad > 0)
        b->y = b->top + (f32)l->pad + (talk && !b->plate ? 20.0f : 0);
    else
        b->y = b->top + (talk ? (sized && b->plate ? 16.0f : 34.0f) : note ? 14.0f : 16.0f);
    if (l->has[2] || l->pad > 0 || note)
        b->width = (int)(b->bw - 2 * side - shift);
    else {
        b->width = (mag_view_w - (talk ? 48 : 80) - (int)shift) / 12 * 12;
        if (talk && b->width > 720) b->width = 720;
    }
    if (b->width < (talk ? 144 : 96)) b->width = talk ? 144 : 96;
    f32 room = talk ? 64.0f : 88.0f;
    if (note || b->above || (sized && (!talk || b->bh < 200)))
        room = b->top + b->bh - b->y - (keys ? (talk ? 22.0f : 26.0f) : l->pad > 0 ? (f32)l->pad : 10.0f) + 2.0f;
    b->lines = (int)(room / (f32)line);
    if (b->lines < 1) b->lines = 1;
    return shown;
}
// Karakterin kendi gorunusu (karakter dosyasinda look): kutu, ad etiketi, titreme, kenar.
static u32 MagTalkHash(u32 n) {
    n ^= n >> 13;
    n *= 0x5bd1e995u;
    return n ^ n >> 15;
}
static void MagTalkShake(const MnCharacter* who, MagTalkBox* b) {
    if (!who || !who->look.shake) return;
    const int s = who->look.shake;
    const u32 h = MagTalkHash((u32)(mag_sim_tick / 3) * 2654435761u + 7u);
    const f32 dx = (f32)((int)(h % (u32)(2 * s + 1)) - s), dy = (f32)((int)((h >> 9) % (u32)(2 * s + 1)) - s);
    b->left += dx, b->x += dx, b->top += dy, b->y += dy;
}
static u32 MagTalkNameInk(const MnCharacter* who, u32 accent) {
    return who && who->look.name ? who->look.name : accent;
}
static bool MagPresentCurrent(MagPresentSource* s) {
    memset(s, 0, sizeof(*s));
    if (TalkActive()) {
        s->text = MnNodeText(mag_narrative.node);
        s->raw = mag_narrative.alt > 0 ? MnChoiceRaw(mag_narrative.alt - 1) : MnNodeRaw(mag_narrative.node);
        s->start = mag_narrative.page;
        s->who = MnSpeaker();
        s->font = MagTalkFont(MAG_WIN_TALK, s->who);
        s->line = MagFontLine(s->font);
        MagTalkBox box;
        (void)MagTalkPlace(MAG_WIN_TALK, s->who, s->font, &box);
        s->width = box.width;
        s->lines = box.lines;
        return true;
    }
    if (!mag_dialog[0]) return false;
    s->text = MagExpand(mag_dialog);
    s->raw = mag_dialog;
    s->start = mag_present.say_page;
    s->who = MagPresentWho(mag_present.say_speaker);
    const int id = MagSayWindow();
    s->font = MagTalkFont(id, s->who);
    s->line = MagFontLine(s->font);
    MagTalkBox box;
    (void)MagTalkPlace(id, s->who, s->font, &box);
    s->width = box.width;
    s->lines = box.lines;
    return true;
}
static uint64_t MagPresentKey(const MagPresentSource* s) {
    char head[80];
    sprintf_s(head, sizeof(head), "%d/%d/%d/%d/%d/%d", s->start, s->width, TalkActive() ? mag_narrative.node : -1,
              mag_present.say_speaker, mag_view_w, s->font);
    // Isaretler acilmamis metin: {count minutes} okunurken degisse de yazi bastan baslamaz (Eksikler 7).
    uint64_t key = MnHash(s->raw, MnHash(head, UINT64_C(14695981039346656037)));
    return key ? key : 1;
}
// Sayfanin ilk ve son satiri, ilk ve son glifin zamani.
typedef struct {
    int first, end, t0, t1;
} MagPresentPage;
static MagPresentPage MagPresentPageOf(const MnLayout* layout, const MagPresentSource* s) {
    MagPresentPage page = {0};
    page.first = MnLineOf(layout, s->start);
    page.end = page.first + s->lines;
    if (page.end > layout->lines) page.end = layout->lines;
    bool any = false;
    for (int i = 0; i < layout->count; ++i) {
        const MnGlyph* g = &layout->glyph[i];
        if (g->line < page.first || g->line >= page.end) continue;
        if (!any) page.t0 = g->time;
        page.t1 = g->time;
        any = true;
    }
    page.t1 -= page.t0;
    return page;
}
static i64 MagPresentElapsedMs(uint64_t key) {
    return mag_present.key == key ? mag_present.elapsed_us / 1000 : 0;
}
static bool MagPresentDone(void) {
    MagPresentSource s;
    if (!MagPresentCurrent(&s) || mag_present.cps <= 0) return true;
    uint64_t key = MagPresentKey(&s);
    if (mag_present.key == key && mag_present.skip) return true;
    static MnLayout layout;
    if (!MnLayoutTextPx(s.text, s.who, s.font, s.width, mag_present.cps, &layout)) return true;
    return MagPresentPageOf(&layout, &s).t1 <= MagPresentElapsedMs(key);
}
static void MagPresentSkip(void) {
    MagPresentSource s;
    if (!MagPresentCurrent(&s)) return;
    uint64_t key = MagPresentKey(&s);
    if (mag_present.key != key) {
        mag_present.key = key;
        mag_present.elapsed_us = 0;
    }
    mag_present.skip = 1;
}
static void MagPresentTick(f32 dt) {
    MagPresentSource s;
    if (!MagPresentCurrent(&s)) {
        mag_present.key = 0;
        mag_present.elapsed_us = 0;
        mag_present.skip = 0;
        return;
    }
    uint64_t key = MagPresentKey(&s);
    if (mag_present.key != key) {
        mag_present.key = key;
        mag_present.elapsed_us = 0;
        mag_present.skip = 0;
    }
    if (isfinite(dt) && dt > 0 && mag_present.elapsed_us < INT64_C(1000000000000))
        mag_present.elapsed_us += (i64)(dt * 1000000.0f + 0.5f);
}
// Konusma ve Say'de tiklama E gibidir. Yeni acilan sayfanin ilk aninda sayilmaz: dovusurken tiklayan oyuncu yaziyi atlamasin.
enum { MAG_TALK_CLICK_US = 200000 };
static bool MagScreenModal(void); // screens.c
static bool MagUIConsumeClick(f32 x, f32 y, f32 w, f32 h); // game_api.c
static bool MagTalkClickReady(void) {
    return !MagScreenModal() && mag_present.elapsed_us >= MAG_TALK_CLICK_US;
}
static bool MagTalkClick(void) {
    return !MagScreenModal() && MagUIConsumeClick(0, 0, (f32)mag_view_w, (f32)mag_view_h) && MagTalkClickReady();
}
// E/BOSLUK/tiklama Say'de: once sayfa tamamlanir, sonra sonraki sayfa, en son kapanir.
static void MagPresentSayInput(void) {
    if (!mag_dialog[0]) return;
    if (!MagPresentDone()) {
        ++mag_tale.counts[COUNT_SKIPS];
        MagPresentSkip();
        return;
    }
    MagPresentSource s;
    static MnLayout layout;
    if (MagPresentCurrent(&s) && MnLayoutTextPx(s.text, s.who, s.font, s.width, 0, &layout)) {
        MagPresentPage page = MagPresentPageOf(&layout, &s);
        if (page.end < layout.lines) {
            mag_present.say_page = layout.line_byte[page.end];
            return;
        }
    }
    mag_dialog[0] = 0;
    mag_present.say_page = 0;
    mag_present.say_speaker = -1;
}
static bool MagPresentSayValid(const char* text, int speaker) {
    static MnLayout layout;
    return MnLayoutText(MagExpand(text), MagPresentWho(speaker), 0, 0, &layout);
}
static void MagPresentGlyph(int font, const char* text, const MnGlyph* g, int index, f32 x, f32 y, u32 color, f32 t) {
    if (g->hidden || (g->len == 1 && text[g->byte] == ' ' && !(g->fx & MN_FX_CAP))) return;
    char s[8] = {0};
    memcpy(s, text + g->byte, g->len);
    if (g->fx & MN_FX_WAVE) y += roundf(3.0f * sinf(t * 7.0f + (f32)index * 0.6f));
    if (g->fx & MN_FX_SHAKE) {
        u32 h = (u32)index * 2654435761u ^ (u32)(t * 24.0f) * 40503u;
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        h ^= h >> 15;
        x += (f32)((int)(h % 5) - 2);
        y += (f32)((int)((h >> 8) % 5) - 2);
    }
    if (g->fx & MN_FX_CAP) { // {key use}: tus kapagi
        size_t used;
        const f32 w = (f32)MagFontAdvance(font, 0, MagUTF8(s, g->len, &used)), h = (f32)MagFontLine(font);
        const f32 lead = g->fx & MN_FX_CAP_IN ? 0.0f : 4.0f; // ilk harf sol kenari da cizer; sonraki oncekinin sag kenarini orter
        Rect(x - lead, y - 4, w + lead + 3, h + 2, 0x5D6A73);
        Rect(x - (lead > 0 ? lead - 1 : 0), y - 3, w + (lead > 0 ? lead - 1 : 0) + 2, h - 1, 0x232C33);
        color = 0xF3E9CF;
    }
    MagFontText(font, x, y, g->color ? (g->color & 0xFFFFFF) : color, s, 1.0f);
}
// Sayfayi cizer; gosterilen son glifin duygusunu dondurur (portre icin).
static int MagPresentDrawPage(const MnLayout* layout, int font, int line, const char* text, int first, int end, i64 reveal_ms,
                              int t0, f32 x, f32 y, u32 color, f32 t, int mood) {
    for (int i = 0; i < layout->count; ++i) {
        const MnGlyph* g = &layout->glyph[i];
        if (g->line < first || g->line >= end) continue;
        if (reveal_ms >= 0 && g->time - t0 > reveal_ms) break;
        mood = g->mood;
        MagPresentGlyph(font, text, g, i, x + (f32)g->x, y + (f32)((g->line - first) * line), color, t);
    }
    return mood;
}
// Portrenin ustune binen katmanlar (28.4): resim portrenin dikdortgenine oturur.
static void MagPresentLayer(const char* name, f32 x, f32 y, f32 w, f32 h) {
    int image = MagLoadImage(name);
    const MagImage* im = MagImageAt(image);
    if (im && im->width > 0 && im->height > 0)
        MagDrawImageScaled(image, 0, 0, im->width, im->height, x, y, w / (f32)im->width, h / (f32)im->height);
}
// Canli portre (Eksikler 18, 19): seslendirilmis satirda agiz sesin duzeyine uyar (level 0..100), sessiz satirda (level -1)
// yazi yazilirken hece hizinda acilir kapanir; goz birkac saniyede bir kirpilir. Zamandan hesaplanir, durum degil.
// time: adim sayaci (editor onizlemesi kendi sayacini verir).
static const char* MagPortraitMouth(const MnCharacter* who, int mood, bool talking, int level, uint64_t time) {
    const char* own = mood >= 0 && mood < who->portraits && who->portrait[mood].mouth[0] ? who->portrait[mood].mouth : who->mouth;
    if (level >= 0) return level >= 24 && own[0] ? own : NULL;
    return talking && own[0] && MagTalkHash((u32)(time / 6) * 2654435761u + 11u) % 5 < 3 ? own : NULL;
}
static const char* MagPortraitBlink(const MnCharacter* who, int mood, uint64_t time) {
    const char* own = mood >= 0 && mood < who->portraits && who->portrait[mood].blink[0] ? who->portrait[mood].blink : who->blink;
    const uint64_t turn = time / 210; // 3,5 saniyelik dilimlerin rastgele bir aninda 7 adim
    return own[0] && time % 210 - MagTalkHash((u32)turn * 2654435761u + 5u) % 200 < 7 ? own : NULL;
}
static void MagPresentOverlays(const MnCharacter* who, int mood, bool talking, f32 x, f32 y, f32 w, f32 h) {
    const char* live[2] = {MagPortraitBlink(who, mood, mag_sim_tick),
                           MagPortraitMouth(who, mood, talking, MagFlowVoiceLevel(), mag_sim_tick)};
    for (int i = 0; i < 2; ++i)
        if (live[i]) MagPresentLayer(live[i], x, y, w, h);
    for (int i = 0; i < who->overlays; ++i)
        if (MnRuleMet(&who->overlay[i].rule)) MagPresentLayer(who->overlay[i].image, x, y, w, h);
}
static void MagPresentDrawPortrait(const MnCharacter* who, int mood, bool talking, f32 x, f32 y) {
    if (!MagPresentPortrait(who)) return;
    if (mood < 0 || mood >= who->portraits) mood = MnDefaultMood(who);
    Rect(x, y, 100, 100, mag_ui_accent);
    Rect(x + 2, y + 2, 96, 96, 0x0E171C);
    int image = MagLoadImage(who->portrait[mood].image);
    const MagImage* im = MagImageAt(image);
    if (!im || im->width <= 0 || im->height <= 0) return;
    f32 s = fminf(96.0f / (f32)im->width, 96.0f / (f32)im->height);
    const f32 px = x + 2 + (96 - (f32)im->width * s) * 0.5f, py = y + 2 + (96 - (f32)im->height * s) * 0.5f,
              pw = (f32)im->width * s, ph = (f32)im->height * s;
    MagDrawImageScaled(image, 0, 0, im->width, im->height, px, py, s, s);
    MagPresentOverlays(who, mood, talking, px, py, pw, ph);
}
// Buyuk portre (25.7c): tabani kutunun ustunde, solda; ekranin %62'sinden uzun, %42'sinden genis olmaz.
static void MagPresentDrawBig(const MnCharacter* who, int mood, bool talking, f32 box_top) {
    if (mood < 0 || mood >= who->portraits) mood = MnDefaultMood(who);
    int image = MagLoadImage(who->portrait[mood].image);
    const MagImage* im = MagImageAt(image);
    if (!im || im->width <= 0 || im->height <= 0) return;
    f32 s = fminf(fminf(box_top - 8.0f, (f32)mag_view_h * 0.62f) / (f32)im->height, (f32)mag_view_w * 0.42f / (f32)im->width);
    if (s <= 0) return;
    const f32 pw = (f32)im->width * s, ph = (f32)im->height * s;
    MagDrawImageScaled(image, 0, 0, im->width, im->height, 32, box_top - ph, s, s);
    MagPresentOverlays(who, mood, talking, 32, box_top - ph, pw, ph);
}
// Konusma kutusu gorseli (25.7c, ayar dialogue_box/name_box): dokuz dilim. Kaynakta kose kisa kenarin dortte biri; ekranda
// kose kutunun kisa kenarinin %20'si (10..40 px). Kenarlar ve orta gerilir. Gorsel yoksa false (cagiran paneli cizer).
static bool MagPresentSkin(const char* ref, f32 x, f32 y, f32 w, f32 h) {
    if (!ref[0] || w < 4 || h < 4) return false;
    int image = MagLoadImage(ref);
    const MagImage* im = MagImageAt(image);
    if (!im || im->width < 4 || im->height < 4) return false;
    int iw = im->width, ih = im->height, c = (iw < ih ? iw : ih) / 4;
    f32 d = fminf(fmaxf(fminf(w, h) * 0.2f, 10.0f), 40.0f);
    d = fminf(d, fminf(w, h) * 0.5f);
    int sx[4] = {0, c, iw - c, iw}, sy[4] = {0, c, ih - c, ih};
    f32 dx[4] = {x, x + d, x + w - d, x + w}, dy[4] = {y, y + d, y + h - d, y + h};
    for (int i = 0; i < 4; ++i) dx[i] = floorf(dx[i] + 0.5f), dy[i] = floorf(dy[i] + 0.5f); // dilimler arasinda cizgi kalmasin
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i) {
            int sw = sx[i + 1] - sx[i], sh = sy[j + 1] - sy[j];
            f32 dw = dx[i + 1] - dx[i], dh = dy[j + 1] - dy[j];
            if (sw > 0 && sh > 0 && dw > 0 && dh > 0)
                MagDrawImageScaled(image, sx[i], sy[j], sw, sh, dx[i], dy[j], dw / (f32)sw, dh / (f32)sh);
        }
    return true;
}
// Konusanin adi kutunun ustunde (Say) ya da etiket gorseliyle (plate: karakterin kendi etiketi, bos: oyunun).
static void MagPresentNameOn(const char* name, const char* plate, f32 x, f32 top, u32 accent) {
    f32 w = (f32)TextWidth(name) + 24;
    if (MagPresentSkin(plate[0] ? plate : mag_talk_look.name, x, top - 32, w + 16, 32)) {
        Text(x + 20, top - 21, accent, name);
        return;
    }
    Rect(x, top - 24, w, 24, 0x142127);
    Rect(x, top - 24, 3, 24, accent);
    Text(x + 12, top - 18, accent, name);
}
static void MagPresentName(const char* name, f32 x, f32 top, u32 accent) {
    MagPresentNameOn(name, "", x, top, accent);
}
static void MagPresentPlate(const MnCharacter* who, f32 x, f32 top, u32 ink) {
    MagPresentNameOn(MnCharacterName(who), who->look.plate, x, top, ink);
}
// Kutunun zemini: karakterin kutusu, pencerenin resmi, oyunun konusma kutusu (dialogue_box) ya da duz panel. look edge:
// kenarlari her an baska kalinlikta titreyen renk.
static void MagTalkFrame(int id, const MnCharacter* who, const MagTalkBox* b, u32 bg) {
    const MagWindowLook* l = &mag_windows[id];
    bool skinned = who && MagPresentSkin(who->look.box, b->left, b->top, b->bw, b->bh);
    if (!skinned && !l->image[0]) skinned = MagPresentSkin(mag_talk_look.box, b->left, b->top, b->bw, b->bh);
    if (!skinned && id == MAG_WIN_TALK) skinned = l->image[0] && MagPresentSkin(l->image, b->left, b->top, b->bw, b->bh);
    if (!skinned && id == MAG_WIN_TALK) {
        if (l->ink[MAG_INK_BORDER]) Rect(b->left - 1, b->top - 1, b->bw + 2, b->bh + 2, l->ink[MAG_INK_BORDER]);
        Rect(b->left, b->top, b->bw, b->bh, l->color ? l->color : bg);
    } else if (!skinned && !MagWindowFrame(id, b->left, b->top, b->bw, b->bh, bg))
        Rect(b->left, b->top, 3, b->bh, MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent));
    if (!who || !who->look.edge) return;
    const u32 h = MagTalkHash((u32)(mag_sim_tick / 4) * 2654435761u + 3u), c = who->look.edge;
    const f32 a = (f32)(1 + h % 3), r = (f32)(1 + (h >> 5) % 3), d = (f32)(1 + (h >> 10) % 3), e = (f32)(1 + (h >> 15) % 3);
    Rect(b->left, b->top, b->bw, a, c);
    Rect(b->left, b->top + b->bh - d, b->bw, d, c);
    Rect(b->left, b->top, e, b->bh, c);
    Rect(b->left + b->bw - r, b->top, r, b->bh, c);
}
static void MagTalkMoreMark(const MagTalkBox* b, u32 color) { // tus yazisi kapaliyken (off=keys) "devam" isareti
    for (int k = 0; k < 6; ++k) Rect(b->left + b->bw - 26 + (f32)k, b->top + b->bh - 18 + (f32)k, 12 - 2 * (f32)k, 1, color);
}
static void MagTalkMore(const MagTalkBox* b, u32 color) { // yanip soner
    if (mag_sim_tick / 24 % 2 == 0) MagTalkMoreMark(b, color);
}
// Ara laf baloncugu (25.6c): metin kelimeyle en cok 3 satira sarilir; kuyrugu (cx, bottom) noktasini gosterir.
static void MagPresentBubble(const char* text, f32 cx, f32 bottom) {
    const MagWindowLook* look = &mag_windows[MAG_WIN_BARK]; // window_bark: renkler, resim, en cok genislik (w)
    char lines[3][160];
    int count = 0;
    const char* p = text;
    f32 widest = 0, max_w = look->has[2] && look->v[2] >= 60 ? look->v[2] - 24 : 300;
    while (*p && count < 3) {
        while (*p == ' ') ++p;
        size_t len = 0, cut = 0;
        char row[160] = "";
        while (p[len] && len < 159) { // kelime kelime: sigdigi kadar
            size_t e = len;
            while (p[e] && p[e] != ' ' && e < 159) ++e;
            memcpy(row, p, e);
            row[e] = 0;
            if (TextWidth(row) > max_w && cut) break;
            cut = e;
            len = e;
            if (p[len] == ' ')
                ++len;
            else
                break;
        }
        if (!cut) cut = len ? len : strlen(p);
        if (cut > 159) cut = 159;
        memcpy(lines[count], p, cut);
        lines[count][cut] = 0;
        if (count == 2 && p[len]) {
            size_t l = strlen(lines[count]);
            if (l > 3) strcpy_s(lines[count] + l - 3, 4, "...");
        }
        f32 w = (f32)TextWidth(lines[count]);
        widest = w > widest ? w : widest;
        ++count;
        p += len ? len : cut;
    }
    if (!count) return;
    f32 lh = (f32)MagFontLine(MagFontCurrent()) + 4, bw = widest + 24, bh = (f32)count * lh + 14, x = cx - bw * 0.5f,
        y = bottom - bh - 12;
    if (x < 4) x = 4;
    if (x + bw > (f32)mag_view_w - 4) x = (f32)mag_view_w - 4 - bw;
    if (y < 4) y = 4;
    MagUiHitAdd(2, MAG_WIN_BARK, -1, -1, x, y, bw, bh);
    if (!look->image[0] || !MagPresentSkin(look->image, x, y, bw, bh)) {
        const u32 paper = look->color ? look->color : 0xFFFDF8;
        Rect(x + 3, y + 4, bw, bh, 0x101419);
        Rect(x, y, bw, bh, MagWindowPart(MAG_WIN_BARK, MAG_INK_BORDER, 0xF2EEE6));
        Rect(x + 1, y + 1, bw - 2, bh - 2, paper);
        for (int k = 0; k < 6; ++k) Rect(cx - 6 + (f32)k, y + bh + (f32)k, 12 - 2 * (f32)k, 1, paper); // kuyruk
    }
    for (int i = 0; i < count; ++i) Text(x + 12, y + 8 + (f32)i * lh, MagWindowInk(MAG_WIN_BARK, 0x2A2420), lines[i]);
}
// Ara laflar: oyuncu yakindayken her karakter 6 sn'de bir 3 sn konusur (diyalogun metinli dugumleri sirayla). Konusma,
// ekran, ara sahne sirasinda yok. Durum degil: zaman (adim sayaci) ve konumdan hesaplanir; geri sarma bozulmaz.
static void MagDrawBarks(void) {
    if (!mag_player.active || !mag_narrative.enabled || Talking() || TalkActive() || UIHasFocus() || mag_cutscene) return;
    if (mag_windows[MAG_WIN_BARK].hide) return;
    for (int b = 0; b < mag_bark_count; ++b) {
        int i = MagObjectIndex(mag_barks[b].object);
        if (i < 0) continue;
        const MagProp* p = &mag_props[i];
        f32 cx = p->x + p->w * 0.5f, foot = p->y + p->d, dx = cx - (mag_player.x + mag_player.width * 0.5f),
            dy = foot - (mag_player.y + mag_player.height);
        f32 r = mag_barks[b].radius > 0 ? mag_barks[b].radius : 300 * MagBodyScale();
        if (dx * dx + dy * dy > r * r) continue;
        int lines[64], count = 0,
                       slot = mag_barks[b].slot; // satirlar: giristen '->' zinciri (senaryoda alt alta yazilan satirlar)
        for (int n = MnNodeIndex(&mag_narrative_def, slot, mag_narrative_def.dialogues[slot].entry), guard = 0;
             n >= 0 && count < 64 && guard < 64; ++guard) {
            if (mag_narrative_def.nodes[n].text[0]) lines[count++] = n;
            const char* next = mag_narrative_def.nodes[n].next;
            n = strcmp(next, "end") ? MnNodeIndex(&mag_narrative_def, slot, next) : -1;
            for (int k = 0; k < count && n >= 0; ++k)
                if (lines[k] == n) n = -1; // dongu
        }
        if (!count) continue;
        uint64_t period = 360, t = mag_sim_tick + (uint64_t)b * 97; // 6 sn'de bir, 3 sn gorunur; karakterler ayni anda konusmaz
        if (t % period >= 180) continue;
        const MagImage* im = MagImageAt(p->image);
        f32 top = im ? foot - (f32)im->height * mag_pixel_scale * p->scale : p->y - p->height, zoom = MagCameraZoom();
        const int row = lines[(t / period) % (uint64_t)count], alt = MnPickAlt(row); // akilli cevap ara lafta da
        MagPresentBubble(MagExpandPlain(alt >= 0 ? MnChoiceText(alt) : MnNodeOwnText(row)), (cx - MagRenderCameraX()) * zoom,
                         (top - MagRenderCameraY()) * zoom - 6);
    }
}
// Gecerli sayfayi (konusma ya da Say) daktilo ve efektlerle cizer. box_top: buyuk portrenin durdugu kutu ustu.
static void MagPresentDrawCurrent(f32 x, f32 y, f32 portrait_x, f32 portrait_y, u32 color, f32 box_top) {
    MagPresentSource s;
    if (!MagPresentCurrent(&s)) return;
    static MnLayout layout;
    if (!MnLayoutTextPx(s.text, s.who, s.font, s.width, mag_present.cps, &layout)) {
        Text(x, y, 0xF26B7A, layout.error);
        return;
    }
    uint64_t key = MagPresentKey(&s);
    MagPresentPage page = MagPresentPageOf(&layout, &s);
    bool all = mag_present.cps <= 0 || (mag_present.key == key && mag_present.skip);
    i64 elapsed = MagPresentElapsedMs(key);
    int mood = MnDefaultMood(s.who);
    for (int i = 0; i < layout.count; ++i)
        if (layout.glyph[i].line < page.first)
            mood = layout.glyph[i].mood;
        else
            break;
    bool portrait = MagPresentPortrait(s.who);
    f32 t = (f32)((double)elapsed / 1000.0);
    const f32 tx = portrait ? x + 112 : x;
    if (s.who && s.who->look.echo) { // yanki: ayni yazi bir an geriden, kaymis ve kendi renginde
        static MnLayout echo;
        echo = layout;
        for (int i = 0; i < echo.count; ++i) echo.glyph[i].color = 0;
        const f32 sway = 3 + sinf((f32)(mag_sim_tick % 6283) * 0.05f);
        if (all || elapsed > 160)
            (void)MagPresentDrawPage(&echo, s.font, s.line, s.text, page.first, page.end, all ? -1 : elapsed - 160, page.t0,
                                     tx + sway, y + 2, s.who->look.echo, t, mood);
    }
    if (s.who && s.who->look.text) color = s.who->look.text;
    mood = MagPresentDrawPage(&layout, s.font, s.line, s.text, page.first, page.end, all ? -1 : elapsed, page.t0, tx, y, color, t,
                              mood);
    i64 speaking = (i64)page.t1 - page.t0; // agzin oynadigi sure; daktilo kapaliysa okuma suresi (harf basina 45 ms)
    if (mag_present.cps <= 0) {
        speaking = 0;
        for (int i = 0; i < layout.count && speaking < 3000; ++i)
            if (layout.glyph[i].line >= page.first && layout.glyph[i].line < page.end) speaking += 45;
    }
    const bool talking = (!(mag_present.key == key && mag_present.skip) && elapsed < speaking) || MagFlowVoicePlaying();
    if (portrait)
        MagPresentDrawPortrait(s.who, mood, talking, portrait_x, portrait_y);
    else if (MagPresentBig(s.who))
        MagPresentDrawBig(s.who, mood, talking, box_top);
}
static void MagTaleLookDraw(f32 box_top); // tale.c: yakindan bakilan resim
static void MagPresentDrawSay(void) {
    if (!mag_dialog[0]) return;
    const MnCharacter* who = MagPresentWho(mag_present.say_speaker);
    const int id = MagSayWindow();
    MagTalkBox box;
    if (!MagTalkPlace(id, who, MagTalkFont(id, who), &box)) return; // pencere gorunumu (27.5g)
    MagTaleLookDraw(box.top);
    if (mag_tale.look[0] && !strcmp(mag_dialog, " ")) return; // yalniz resim
    MagTalkShake(who, &box);
    MagUiHitAdd(2, id, -1, -1, box.left, box.top, box.bw, box.bh);
    const u32 accent = MagWindowPart(id, MAG_INK_ACCENT, mag_ui_accent);
    MagTalkFrame(id, who, &box, id == MAG_WIN_NOTE ? 0x171C20 : 0x20272F);
    MagPresentDrawCurrent(box.x - (MagPresentPortrait(who) ? 112.0f : 0), box.y, box.left + 12, box.top + 15,
                          MagWindowInk(id, 0xD9E2EF), box.top);
    if (who) MagPresentPlate(who, box.left, box.top, MagTalkNameInk(who, accent)); // buyuk portrenin tabanini orter
    const bool done = MagPresentDone();
    if (id == MAG_WIN_NOTE || (mag_windows[id].off & MAG_OFF_KEYS)) {
        if (done) MagTalkMore(&box, accent);
        return;
    }
    char hint[MAG_TEXT_CUSTOM_BYTES + 32];
    const MagMessage keys = done ? MSG_SAY_CONTINUE : MSG_SAY_FINISH;
    (void)snprintf(hint, sizeof(hint), MagText(keys), MagInputLabel(INPUT_USE));
    MagWindowText(id, keys, box.x, box.top + box.bh - 24, accent, hint);
}
// Secenek metni: efektli, daktilosuz; sutun portreye gore.
static void MagPresentDrawRich(const char* text, int font, int width, int lines, f32 x, f32 y, u32 color) {
    static MnLayout layout;
    if (!MnLayoutTextPx(text, NULL, font, width, 0, &layout)) {
        Text(x, y, 0xF26B7A, layout.error);
        return;
    }
    MagPresentDrawPage(&layout, font, MagFontLine(font), text, 0, lines, -1, 0, x, y, color,
                       (f32)((double)mag_present.elapsed_us / 1000000.0), -1);
}
bool SayAs(const char* character, const char* text) {
    int asset = character && character[0] == '@' ? MagFindContent(character + 1) : -1;
    if (asset < 0 || mag_project.entries[asset].type != MAG_CONTENT_CHARACTER || !MagPresentWho(asset)) return false;
    return MagSayText(text, asset);
}
bool TextSpeed(int characters_per_second) {
    if (characters_per_second < 0 || characters_per_second > 1000) return false;
    mag_present.cps = characters_per_second;
    return true;
}
bool TextTyping(void) {
    return Talking() && !MagPresentDone();
}
