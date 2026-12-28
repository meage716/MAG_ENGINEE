// Kod haritasi (27.5g): yazilimci ekraninin varsayilan gorunumu. Kod burada yazilmaz; nesneden koduna gidilir ve kod
// disaridaki editorde (Visual Studio, VS Code, Not Defteri) acilir.
//   Sol: oyundaki her sey (odalara gore nesneler, oyuncu, icerikler, olaylar); ara.
//   Orta: secilenin kod karti: bagli olaylar (tikla: disarida ac, Goster: kodun kendisi), olay ekle, kodda gectigi yerler.
//   Sagdaki canli onizleme: oyunda bir nesneye/oyuncuya tikla, kartta acilir (uzerine gelince adi gorunur).
// Model: editor_code.c (EdCodeObjects, EdCodeFiles), editor_links.c (EdScanEvents, EdGoToEvent, EdOpenLocation).
enum { CMK_NONE, CMK_OBJECT, CMK_PLAYER, CMK_ASSET, CMK_EVENT };
typedef struct {
    int file, line;
    char text[120];
} CmRef;
static struct {
    int kind, room, asset, object_type;
    char name[64]; // nesne adi ya da olay adi
    char query[48];
    f32 list_scroll, list_content, card_scroll, card_content;
    unsigned refs_rev;
    char refs_key[160];
    CmRef refs[48];
    int ref_count;
    char show[64]; // kodu gosterilen olay
    char hover[64];
    char status[200];
} cm = {.room = -1, .asset = -1, .refs_rev = 0xFFFFFFFFu};
static EdCodeObject cm_objects[ED_CODE_OBJECTS];
static int cm_object_count;
static unsigned cm_listed = 0xFFFFFFFFu;
static void CmRefresh(void) {
    if (cm_listed == ed_revision) return;
    cm_listed = ed_revision;
    cm_object_count = EdCodeObjects(cm_objects, ED_CODE_OBJECTS);
    EdScanEvents();
}
static void CmStatus(bool ok, const char* text) { strncpy_s(cm.status, sizeof(cm.status), ok ? text : EdExplained(ed.error), _TRUNCATE); }
static void CmSelect(int kind, int room, int asset, const char* name, int type) {
    cm.kind = kind, cm.room = room, cm.asset = asset, cm.object_type = type;
    strncpy_s(cm.name, sizeof(cm.name), name ? name : "", _TRUNCATE);
    cm.card_scroll = 0, cm.show[0] = 0;
}
// Onizlemedeki odanin proje kaydi (-1: kodla kurulan oda).
static int CmPreviewRoom(void) {
    const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
    for (int i = 0; file && i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && !_stricmp(ed.project.entries[i].file, file)) return i;
    return -1;
}
static const EdCodeObject* CmObject(void) {
    for (int i = 0; i < cm_object_count; ++i)
        if (cm_objects[i].room == cm.room && !strcmp(cm_objects[i].name, cm.name)) return &cm_objects[i];
    return NULL;
}
// Kelime sinirinda gecis (ad, @kimlik, SABIT).
static bool CmWordAt(const char* s, const char* at, size_t n) {
    bool before = at == s || !CdWordChar(at[-1]), after = !CdWordChar(at[n]);
    return before && after;
}
static bool CmLineHas(const char* line, const char* term) {
    size_t n = strlen(term);
    if (!n) return false;
    for (const char* p = strstr(line, term); p; p = strstr(p + 1, term))
        if (term[0] == '@' || CmWordAt(line, p, n)) return true;
    return false;
}
// Secilenin kodda gectigi yerler (butun kod dosyalari; ed_revision ve secimle onbellekli).
static void CmFindRefs(void) {
    char terms[3][96] = {"", "", ""};
    if (cm.kind == CMK_OBJECT && cm.object_type != ED_CODE_OBJECT_DOOR) {
        snprintf(terms[0], 96, "\"%s\"", cm.name);
        strcpy_s(terms[1], 96, cm.name);
    } else if (cm.kind == CMK_PLAYER)
        strcpy_s(terms[0], 96, "PLAYER");
    else if (cm.kind == CMK_ASSET && cm.asset >= 0 && cm.asset < ed.project.count) {
        snprintf(terms[0], 96, "@%s", ed.project.entries[cm.asset].id);
        size_t i = 0;
        for (const char* p = ed.project.entries[cm.asset].id; *p && i + 1 < 96; ++p, ++i)
            terms[1][i] = *p == '.' ? '_' : (*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p);
        terms[1][i] = 0;
    } else if (cm.kind == CMK_EVENT)
        strcpy_s(terms[0], 96, cm.name);
    char key[160];
    snprintf(key, sizeof(key), "%d|%d|%d|%s", cm.kind, cm.room, cm.asset, cm.name);
    if (cm.refs_rev == ed_revision && !strcmp(key, cm.refs_key)) return;
    cm.refs_rev = ed_revision;
    strcpy_s(cm.refs_key, sizeof(cm.refs_key), key);
    cm.ref_count = 0;
    if (!terms[0][0]) return;
    if (cdv.listed != ed_revision) cdv.file_count = EdCodeFiles(cdv.files, 32), cdv.listed = ed_revision;
    static char text[SH_AREA_BYTES];
    for (int f = 0; f < cdv.file_count && cm.ref_count < 48; ++f) {
        if (!EdCodeRead(&cdv.files[f], text, sizeof(text))) continue;
        int line = 1;
        for (char* p = text; *p && cm.ref_count < 48; ++line) {
            char* end = strchr(p, '\n');
            size_t len = end ? (size_t)(end - p) : strlen(p);
            char row[400];
            snprintf(row, sizeof(row), "%.*s", (int)(len < 399 ? len : 399), p);
            bool hit = false;
            for (int k = 0; k < 3 && !hit; ++k) hit = terms[k][0] && CmLineHas(row, terms[k]);
            if (hit) {
                CmRef* r = &cm.refs[cm.ref_count++];
                r->file = f, r->line = line;
                const char* s = row;
                while (*s == ' ' || *s == '\t') ++s;
                strncpy_s(r->text, sizeof(r->text), s, _TRUNCATE);
            }
            if (!end) break;
            p = end + 1;
        }
    }
}
static bool CmOpenEvent(const char* function) {
    EdScanEvents();
    int e = EdEventIndex(function);
    if (e < 0) return EdFail("Olayın tanımı kodda yok.");
    return EdOpenLocation(ed_events[e].path, ed_events[e].line);
}
// Olay ekle: odaya bagla, koda bos olay ekle, disarida ac (yazilimci ekraninin eski Nesneler sekmesiyle ayni yol).
static bool CmAddEvent(const EdCodeObject* o, const char* kind, const char* word) {
    char fn[64];
    LiSuggest(o->name, word, fn, sizeof(fn));
    bool ok = (ed.loaded && ed.asset == o->room) || (!EdDirty() && EdOpenRoom(o->room));
    if (!ok) return EdFail("Açık odada kaydedilmemiş değişiklik var; önce kaydet.");
    EdStructureRefresh();
    if (o->type == ED_CODE_OBJECT_AREA) {
        ok = false;
        for (int a = 0; a < ed_area_count; ++a)
            if (!strcmp(ed_areas[a].name, o->name)) {
                EdArea next = ed_areas[a];
                strcpy_s(!strcmp(kind, "exit") ? next.exit : next.enter, sizeof(next.enter), fn);
                ok = EdSetArea(a, &next);
            }
    } else
        ok = EdSetLink(o->name, kind, fn);
    ok = ok && EdSave() && EdGoToEvent(fn); // EdGoToEvent: tanim yoksa ekler, disarida acar
    cm_listed = 0xFFFFFFFFu, cdv.listed = cdv.loaded = 0xFFFFFFFFu;
    if (ok) strcpy_s(cm.show, sizeof(cm.show), fn);
    return ok;
}
// --- Onizlemede tikla-sec (sh_pv_edit kancasi; yalniz yazilimci rolunde) ------------------------------------------
static bool CmHitObject(f32 wx, f32 wy, char* name, size_t cap, bool* player) {
    *player = false;
    name[0] = 0;
    f32 best = 1e30f;
    for (int i = 0; i < mag_layout_count; ++i) {
        int slot = MagObjectIndex(mag_layout_handles[i]);
        if (slot < 0 || mag_objects[slot].hidden) continue;
        const MagProp* p = &mag_props[slot];
        f32 x = p->x, y = p->y - p->height, w = p->w, h = p->d + p->height;
        const MagImage* im = MagImageAt(p->image);
        if (im && im->width > 0) { // gorunen gorsel
            f32 s = mag_pixel_scale * p->scale;
            x = p->x + p->w * 0.5f - (f32)im->width * s * 0.5f, w = (f32)im->width * s;
            y = p->y + p->d - (f32)im->height * s, h = (f32)im->height * s;
        }
        if (wx >= x && wx < x + w && wy >= y - 4 && wy < y + h && w * h < best) best = w * h, strncpy_s(name, cap, mag_layout_names[i], _TRUNCATE);
    }
    if (mag_player.active && wx >= mag_player.x && wx < mag_player.x + mag_player.width && wy >= mag_player.y - mag_player.height &&
        wy < mag_player.y + mag_player.height && mag_player.width * mag_player.height * 2 < best)
        *player = true, name[0] = 0;
    return *player || name[0];
}
static void CmPreviewPick(void) {
    if (sh_pv_screen.w < 1 || sh_pv.frame.width < 1 || !ShHover(sh_pv_screen)) {
        cm.hover[0] = 0;
        return;
    }
    f32 k = (f32)sh_pv.frame.width / sh_pv_screen.w / MagCameraZoom();
    f32 wx = MagCameraX() + (shu.in.mx - sh_pv_screen.x) * k, wy = MagCameraY() + (shu.in.my - sh_pv_screen.y) * k;
    char name[64];
    bool player;
    if (!CmHitObject(wx, wy, name, sizeof(name), &player)) {
        cm.hover[0] = 0;
        return;
    }
    strcpy_s(cm.hover, sizeof(cm.hover), player ? "Oyuncu" : name);
    f32 tw = ShTextWidth(SH_FONT_BODY, cm.hover, 12) + ShDp(16);
    ShRect tip = {shu.in.mx + ShDp(12), shu.in.my + ShDp(10), tw, ShDp(22)};
    ShFillRound(tip, 4, 0x101214);
    ShOutline(tip, shu.theme.accent);
    ShTextIn(SH_FONT_BODY, tip, 12, shu.theme.text, cm.hover, SH_ALIGN_CENTER);
    if (shu.in.pressed) { // tikla: kartta ac (oyun tiklamayi almaz)
        CmRefresh();
        if (player)
            CmSelect(CMK_PLAYER, -1, -1, "", 0);
        else {
            int room = CmPreviewRoom(), type = ED_CODE_OBJECT_PROP;
            for (int i = 0; i < cm_object_count; ++i)
                if (cm_objects[i].room == room && !strcmp(cm_objects[i].name, name)) type = cm_objects[i].type;
            CmSelect(CMK_OBJECT, room, -1, name, type);
        }
        cdv.view = 0;
        shu.in.pressed = false;
        sh_pv.focus = false;
        CmStatus(true, "Oyunda seçildi: kodu kartta.");
    }
}
// --- Sol liste ----------------------------------------------------------------------------------------------------
static bool CmRow(AnRows* L, const char* key, int index, const char* label, bool on) {
    if (cm.query[0] && !EdApiHas(label, cm.query)) return false;
    return AnBtn(L, key, index, label, on);
}
static void CmList(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect inner = ShInset(r, 8);
    ShFieldText(ShId("cm.q", 0), (ShRect){inner.x, inner.y, inner.w, ShDp(26)}, "Ara", cm.query, sizeof(cm.query));
    ShRect area = {inner.x, inner.y + ShDp(32), inner.w, inner.h - ShDp(32)};
    if (ShHover(area) && shu.in.wheel) cm.list_scroll -= shu.in.wheel * ShDp(60);
    if (cm.list_scroll > cm.list_content - area.h) cm.list_scroll = cm.list_content - area.h;
    if (cm.list_scroll < 0) cm.list_scroll = 0;
    AnRows L = {area, area.y, ShDp(24), cm.list_scroll};
    static const char* types[4] = {"nesne", "yaratık", "alan", "kapı"};
    AnHead(&L, "OYUNCU");
    if (CmRow(&L, "cm.player", 0, "Oyuncu (PLAYER)", cm.kind == CMK_PLAYER)) CmSelect(CMK_PLAYER, -1, -1, "", 0);
    int room = -1;
    for (int i = 0; i < cm_object_count; ++i) {
        const EdCodeObject* o = &cm_objects[i];
        if (o->room != room) room = o->room, AnHead(&L, ed.project.entries[room].id);
        char label[120];
        snprintf(label, sizeof(label), "%s  (%s%s)", o->name, types[o->type], o->events ? ", olaylı" : "");
        if (CmRow(&L, "cm.obj", i, label, cm.kind == CMK_OBJECT && cm.room == o->room && !strcmp(cm.name, o->name)))
            CmSelect(CMK_OBJECT, o->room, -1, o->name, o->type);
    }
    static const int kinds[5] = {MAG_CONTENT_CHARACTER, MAG_CONTENT_ITEM, MAG_CONTENT_DIALOGUE, MAG_CONTENT_SOUND, MAG_CONTENT_UI};
    static const char* heads[5] = {"KARAKTERLER", "EŞYALAR", "DİYALOGLAR", "SESLER", "EKRANLAR"};
    for (int k = 0; k < 5; ++k) {
        bool head = false;
        for (int i = 0; i < ed.project.count; ++i) {
            if (ed.project.entries[i].type != kinds[k]) continue;
            if (cm.query[0] && !EdApiHas(ed.project.entries[i].id, cm.query)) continue;
            if (!head) AnHead(&L, heads[k]), head = true;
            if (AnBtn(&L, "cm.asset", i, ed.project.entries[i].id, cm.kind == CMK_ASSET && cm.asset == i)) CmSelect(CMK_ASSET, -1, i, "", 0);
        }
    }
    AnHead(&L, "OLAYLAR (KOD)");
    for (int i = 0; i < ed_event_count; ++i)
        if (CmRow(&L, "cm.event", i, ed_events[i].name, cm.kind == CMK_EVENT && !strcmp(cm.name, ed_events[i].name)))
            CmSelect(CMK_EVENT, -1, -1, ed_events[i].name, 0);
    cm.list_content = L.y - area.y;
}
// --- Kod karti ------------------------------------------------------------------------------------------------------
// Olayin kodu (tanim satirindan en cok 18 satir, salt okunur).
static void CmSnippet(AnRows* L, const char* function) {
    int e = EdEventIndex(function);
    if (e < 0) return;
    static char text[SH_AREA_BYTES];
    if (!EdRead(ed_events[e].path, text, sizeof(text))) return;
    int line = 1, shown = 0;
    for (char* p = text; *p && shown < 18; ++line) {
        char* end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (line >= ed_events[e].line) {
            char row[200];
            snprintf(row, sizeof(row), "%4d  %.*s", line, (int)(len < 180 ? len : 180), p);
            for (char* c = row; *c; ++c)
                if (*c == '\t' || *c == '\r') *c = ' ';
            ShRect r = AnNext(L);
            if (AnShown(L, r)) {
                ShFill(r, 0x121416);
                ShPvLine((ShRect){r.x + ShDp(6), r.y, r.w - ShDp(12), r.h}, 12, shu.theme.text, row);
            }
            ++shown;
            if (shown > 1 && len >= 1 && p[0] == '}') break; // olayin sonu
        }
        if (!end) break;
        p = end + 1;
    }
}
static void CmEventRow(AnRows* L, int index, const char* label, const char* function) {
    ShRect r = AnNext(L);
    if (!AnShown(L, r)) return;
    f32 bw = ShDp(64);
    ShRect go = {r.x, r.y, r.w - 2 * bw - ShDp(8), r.h}, show = {go.x + go.w + ShDp(4), r.y, bw, r.h},
           here = {show.x + bw + ShDp(4), r.y, bw, r.h};
    ShFieldSeen(ShId("cm.ev", index), go);
    ShFieldSeen(ShId("cm.evshow", index), show);
    ShFieldSeen(ShId("cm.evedit", index), here);
    char text[200];
    snprintf(text, sizeof(text), "%s → %s", label, function);
    if (LoRowButton(ShId("cm.ev", index), go, text, false)) CmStatus(CmOpenEvent(function), "Olay dışarıdaki editörde açıldı.");
    if (LoSmallButton(ShId("cm.evshow", index), show, !strcmp(cm.show, function) ? "Gizle" : "Göster"))
        strcpy_s(cm.show, sizeof(cm.show), !strcmp(cm.show, function) ? "" : function);
    if (LoSmallButton(ShId("cm.evedit", index), here, "Burada")) { // istenirse editorun kendi kod alani
        cdv.view = 1;
        CmStatus(CdGoToFunction(function), "Kod alanında açıldı.");
    }
    if (!strcmp(cm.show, function)) CmSnippet(L, function);
}
static void CmCard(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 10);
    if (cm.kind == CMK_NONE) {
        ShTextFit(SH_FONT_BOLD, (ShRect){area.x, area.y, area.w, ShDp(24)}, 15, t->text, "Bir şey seç", SH_ALIGN_LEFT);
        int lines = (int)((area.h - ShDp(30)) / ShDp(18));
        if (lines > 12) lines = 12;
        const char* help = "Sağdaki oyunda bir nesneye ya da oyuncuya tıkla, ya da soldan seç. Kartta bağlı olaylar ve kodda geçtiği "
                           "yerler görünür; tıklayınca kod dışarıdaki editörde (Visual Studio) o satırda açılır.";
        f32 need = ShTextWidth(SH_FONT_BODY, help, 13) * 1.25f / fmaxf(1, area.w) + 1;
        if (lines >= 1 && need <= (f32)lines) // dar/alcak alanda kisa yazi (kesilmez)
            ShTextWrap(SH_FONT_BODY, (ShRect){area.x, area.y + ShDp(30), area.w, (f32)lines * ShDp(18)}, 13, t->dim, help, lines);
        else if (lines >= 1)
            ShTextFit(SH_FONT_BODY, (ShRect){area.x, area.y + ShDp(30), area.w, ShDp(18)}, 13, t->dim, "Oyunda bir şeye tıkla ya da soldan seç.",
                      SH_ALIGN_LEFT);
        return;
    }
    if (ShHover(area) && shu.in.wheel) cm.card_scroll -= shu.in.wheel * ShDp(60);
    if (cm.card_scroll > cm.card_content - area.h) cm.card_scroll = cm.card_content - area.h;
    if (cm.card_scroll < 0) cm.card_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), cm.card_scroll};
    char title[200];
    const EdCodeObject* o = cm.kind == CMK_OBJECT ? CmObject() : NULL;
    if (cm.kind == CMK_OBJECT)
        snprintf(title, sizeof(title), "%s · %s", cm.name, cm.room >= 0 ? ed.project.entries[cm.room].id : "kodla kurulan oda");
    else if (cm.kind == CMK_PLAYER)
        strcpy_s(title, sizeof(title), "Oyuncu");
    else if (cm.kind == CMK_ASSET && cm.asset >= 0 && cm.asset < ed.project.count)
        snprintf(title, sizeof(title), "@%s", ed.project.entries[cm.asset].id);
    else
        snprintf(title, sizeof(title), "Olay: %s", cm.name);
    {
        ShRect h = AnNext(&L);
        if (AnShown(&L, h)) ShTextFit(SH_FONT_BOLD, h, 15, t->text, title, SH_ALIGN_LEFT);
    }
    if (cm.kind == CMK_OBJECT && cm.room >= 0 && cm.room != CmPreviewRoom() && AnBtn(&L, "cm.pvroom", 0, "Bu odayı önizlemede aç", false))
        CmStatus(ShPvSetRoom(ed.project.entries[cm.room].file), "Önizleme bu odada.");
    if (cm.kind == CMK_OBJECT && cm.room >= 0 && AnBtn(&L, "cm.export", 0, "Yapay zekâ için paketle…", false)) EdExportObject(cm.room, cm.name);
    if (cm.kind == CMK_OBJECT) {
        AnHead(&L, "OLAYLAR");
        for (int k = 0; o && k < o->events; ++k) CmEventRow(&L, k, EdRuleTriggerLabel(o->event[k].kind), o->event[k].function);
        if (!o || !o->events) AnInfo(&L, cm.room >= 0 ? "Bu nesneye bağlı olay yok." : "Kodla kurulmuş nesne: olaylarını kod bağlar (On).");
        if (o && o->type != ED_CODE_OBJECT_DOOR) { // olay ekle (tur secimi)
            static const char* prop_kinds[3] = {"use", "arrive", "hurt"};
            static const char* prop_words[3] = {"Kullan", "Var", "Hasar"};
            static const char* spawn_kinds[3] = {"death", "hurt", "use"};
            static const char* spawn_words[3] = {"Olum", "Hasar", "Kullan"};
            static const char* area_kinds[2] = {"enter", "exit"};
            static const char* area_words[2] = {"Gir", "Cik"};
            const char* const* kinds = o->type == ED_CODE_OBJECT_AREA ? area_kinds : o->type == ED_CODE_OBJECT_SPAWN ? spawn_kinds : prop_kinds;
            const char* const* words = o->type == ED_CODE_OBJECT_AREA ? area_words : o->type == ED_CODE_OBJECT_SPAWN ? spawn_words : prop_words;
            int count = o->type == ED_CODE_OBJECT_AREA ? 2 : 3;
            for (int k = 0; k < count; ++k) {
                bool has = false;
                for (int j = 0; j < o->events; ++j) has |= !strcmp(o->event[j].kind, kinds[k]);
                if (has) continue;
                char label[96];
                snprintf(label, sizeof(label), "+ %s olayı ekle (kodu dışarıda açar)", EdRuleTriggerLabel(kinds[k]));
                if (AnBtn(&L, "cm.add", k, label, false)) {
                    EdCodeObject copy = *o;
                    char m[160];
                    bool ok = CmAddEvent(&copy, kinds[k], words[k]);
                    snprintf(m, sizeof(m), "Olay eklendi, bağlandı ve açıldı.");
                    CmStatus(ok, m);
                    break;
                }
            }
        }
    } else if (cm.kind == CMK_EVENT) {
        AnHead(&L, "KOD");
        CmEventRow(&L, 0, "Tanım", cm.name);
        AnHead(&L, "BAĞLI NESNELER");
        int bound = 0;
        for (int i = 0; i < cm_object_count; ++i)
            for (int k = 0; k < cm_objects[i].events; ++k)
                if (!strcmp(cm_objects[i].event[k].function, cm.name)) {
                    char label[160];
                    snprintf(label, sizeof(label), "%s · %s (%s)", ed.project.entries[cm_objects[i].room].id, cm_objects[i].name,
                             EdRuleTriggerLabel(cm_objects[i].event[k].kind));
                    if (AnBtn(&L, "cm.bound", i * 8 + k, label, false))
                        CmSelect(CMK_OBJECT, cm_objects[i].room, -1, cm_objects[i].name, cm_objects[i].type);
                    ++bound;
                }
        if (!bound) AnInfo(&L, "Odalarda bağlı nesne yok (kod kendisi çağırıyor olabilir).");
    } else if (cm.kind == CMK_PLAYER) {
        char anim[96] = "";
        AnHead(&L, "OYUNCU");
        AnInfo(&L, EdSettingValue("player_animation", anim, sizeof(anim)) ? anim : "Animasyon: (varsayılan)");
        AnInfo(&L, "Oyuncunun davranışı kodda PLAYER ile (Set, Place, On ...).");
    }
    CmFindRefs();
    AnHead(&L, "KODDA GEÇTİĞİ YERLER");
    for (int i = 0; i < cm.ref_count; ++i) {
        const CmRef* ref = &cm.refs[i];
        char label[220];
        snprintf(label, sizeof(label), "%s:%d   %s", cdv.files[ref->file].name, ref->line, ref->text);
        if (AnBtn(&L, "cm.ref", i, label, false))
            CmStatus(EdOpenLocation(cdv.files[ref->file].path, ref->line), "Dışarıdaki editörde o satırda açıldı.");
    }
    if (!cm.ref_count) AnInfo(&L, "Kodda adı geçmiyor.");
    char note_key[128]; // ekip notlari (27.5g)
    if (cm.kind == CMK_OBJECT) snprintf(note_key, sizeof(note_key), "obj:%s:%s", cm.room >= 0 ? ed.project.entries[cm.room].id : "kod", cm.name);
    else if (cm.kind == CMK_PLAYER) strcpy_s(note_key, sizeof(note_key), "player");
    else if (cm.kind == CMK_ASSET) snprintf(note_key, sizeof(note_key), "asset:%s", ed.project.entries[cm.asset].id);
    else snprintf(note_key, sizeof(note_key), "event:%s", cm.name);
    AnNotes(&L, note_key);
    cm.card_content = L.y - area.y;
}
static void CmScreen(ShRect r) {
    CmRefresh();
    f32 lw = fminf(fmaxf(ShDp(220), r.w * 0.34f), r.w * 0.45f); // dar ekranda kart en az yarim
    lw = ShInnerSplit(10, r, lw, ShDp(8), false);
    CmList((ShRect){r.x, r.y, lw, r.h});
    ShRect card = {r.x + lw + ShDp(8), r.y, r.w - lw - ShDp(8), r.h - ShDp(24)};
    CmCard(card);
    ShPvLine((ShRect){card.x, card.y + card.h + ShDp(4), card.w, ShDp(20)}, 12, cm.status[0] ? 0xE5C07B : shu.theme.dim,
             cm.status[0] ? cm.status : "Oyunda (sağda) bir şeye tıkla: kodu burada; kod dışarıdaki editörde açılır.");
}
