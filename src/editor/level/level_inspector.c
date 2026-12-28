// Seviye tasarimcisi ozellikler paneli (Asama 25.4c): secilenin her alani duzenlenir; hicbir sey secili degilken odanin
// kendisi. Panel kaydirilir (fare tekerlegi). Alanlar shell_fields.c denetimleridir; her degisiklik oda dosyasina yazilir
// ve tek Geri al adimidir. Model: editor_inspect.c, editor_structure.c, editor_objects.c, editor_links.c.

static struct {
    f32 scroll, content; // kaydirma ve icerik yuksekligi
    int kind, sel; // secim degisince kaydirma basa doner
} li = {0, 0, -1, -1};
typedef struct {
    ShRect area;
    f32 y, h;
    bool closed; // kapatilmis bolum (LiHeader)
} LiRows;
// Yasayan dunya (Eksikler 16): level_living_panel.c (kosul satirlari shell_cond.c'den sonra gelir).
static bool LiCond(LiRows* L, const char* key, const char* label, char* v, size_t cap);
static void LiWhen(LiRows* L, const char* name);
static void LiArena(LiRows* L, const char* name);
static void LiMirror(LiRows* L, const char* name);
static void LiRegion(LiRows* L);
static void LiOtherSide(LiRows* L);
static ShRect LiNext(LiRows* L) {
    if (L->closed) return (ShRect){L->area.x, -1e6f, L->area.w, L->h};
    ShRect r = {L->area.x, L->y - li.scroll, L->area.w, L->h};
    L->y += L->h + ShDp(3);
    return r;
}
static bool LiShown(const LiRows* L, ShRect r) {
    return r.y >= L->area.y - 0.5f && r.y + r.h <= L->area.y + L->area.h + 0.5f;
}
static void LiSave(bool ok) {
    if (!ok || !EdLvSave()) LvSetStatus(ed.error);
}
static void LiHeader(LiRows* L, const char* title) {
    L->closed = false;
    L->y += ShDp(4);
    ShRect r = LiNext(L);
    L->closed = ShSectionHeader(r, LiShown(L, r), title);
}
// Bilgi satiri: sigmayan metin alt satira kayar (en cok 8 satir), kesilmez.
static void LiInfo(LiRows* L, const char* text) {
    ShRect r = LiNext(L);
    int lines = (int)(ShTextWidth(SH_FONT_BODY, text, 12) * (1.1f + ShDp(30) / fmaxf(1, r.w)) / fmaxf(1, r.w)) + 1; // dar satirda kelime kaymasi daha cok
    lines = lines > 8 ? 8 : lines;
    if (lines > 1) {
        f32 extra = (f32)(lines - 1) * ShDp(16);
        if (!L->closed) L->y += extra;
        r.h += extra;
    }
    if (!LiShown(L, r)) return;
    if (lines == 1)
        ShPvLine(r, 12, shu.theme.dim, text);
    else
        ShTextWrap(SH_FONT_BODY, (ShRect){r.x, r.y + ShDp(2), r.w, r.h}, 12, shu.theme.dim, text, lines);
}
static bool LiNumber(LiRows* L, const char* key, int index, const char* label, int* v, int low, int high, int step) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldNumber(ShId(key, index * 4), r, label, v, low, high, step);
}
static bool LiText(LiRows* L, const char* key, const char* label, char* v, size_t cap) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldText(ShId(key, 0), r, label, v, cap);
}
static bool LiToggle(LiRows* L, const char* key, const char* label, bool* v) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldToggle(ShId(key, 0), r, label, v);
}
static bool LiColor(LiRows* L, const char* key, const char* label, u32* v) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldColor(ShId(key, 0), r, label, v);
}
static bool LiChoice(LiRows* L, const char* key, const char* label, const char* shown, const char* const* items, int count,
                     int* picked) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldChoice(ShId(key, 0), r, label, shown, items, count, picked);
}
static bool LiTextList(LiRows* L, const char* key, const char* label, char* v, size_t cap, const char* const* items, int count) {
    ShRect r = LiNext(L);
    return LiShown(L, r) && ShFieldTextList(ShId(key, 0), r, label, v, cap, items, count);
}
static bool LiButton(LiRows* L, const char* key, const char* label) {
    ShRect r = LiNext(L);
    if (LiShown(L, r)) ShFieldSeen(ShId(key, 0), r); // testler bulur
    return LiShown(L, r) && LoRowButton(ShId(key, 0), r, label, false);
}

// --- Secim listeleri ------------------------------------------------------------------------------------------------
// Bir turun icerikleri ("(yok)" + "@id"). Donus: sayi.
static int LiContent(int type, bool none, const char* items[], char refs[][72], int cap) {
    int n = 0;
    if (none && n < cap) items[n++] = "(yok)";
    for (int i = 0; i < ed.project.count && n < cap; ++i)
        if (ed.project.entries[i].type == type && !(type == MAG_CONTENT_UI && EdUiIsComponent(i))) { // bilesen tek basina acilmaz
            sprintf_s(refs[n], 72, "@%s", ed.project.entries[i].id);
            items[n] = refs[n];
            ++n;
        }
    return n;
}
// Bilinen olay fonksiyonlari (C EVENT ve .magc event).
static int LiEvents(const char* items[], int cap) {
    static unsigned scanned = 0xFFFFFFFFu; // dosya taramasi yalniz belge degisince
    if (scanned != ed_revision) {
        scanned = ed_revision;
        EdScanEvents();
    }
    int n = 0;
    items[n++] = "(yok)";
    for (int i = 0; i < ed_event_count && n < cap; ++i) items[n++] = ed_events[i].name;
    return n;
}
// Adim sesi zeminleri (project.mag "footstep ad @sound.x").
static int LiFloors(const char* items[], char names[][32], int cap) {
    int n = 0;
    items[n++] = "(yok)";
    for (int i = 0; i < ed.project.footstep_count && n < cap; ++i, ++n) {
        strcpy_s(names[n], 32, ed.project.footsteps[i].floor);
        items[n] = names[n];
    }
    return n;
}
// Tilemap dosyalari (data/tilemaps/*.mag).
static int LiTilemaps(const char* items[], char names[][72], int cap) {
    int n = 0;
    items[n++] = "(yok)";
    wchar_t path[1024];
    if (!MagEditorAssetPath("tilemaps/x.mag", path, 1024)) return n;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) slash = wcsrchr(path, L'/');
    if (!slash) return n;
    wcscpy_s(slash + 1, 1024 - (size_t)(slash + 1 - path), L"*.mag");
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(path, &f);
    if (h == INVALID_HANDLE_VALUE) return n;
    do {
        char base[64];
        if (n < cap && WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, base, sizeof(base), NULL, NULL)) {
            sprintf_s(names[n], 72, "tilemaps/%s", base);
            items[n] = names[n];
            ++n;
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return n;
}
static int LiAreas(const char* items[], int cap, bool none) {
    int n = 0;
    if (none) items[n++] = "(yok)";
    for (int i = 0; i < ed_area_count && n < cap; ++i) items[n++] = ed_areas[i].name;
    return n;
}
// Secilen "@id"/ad degerinin listedeki sirasi ile metne cevirisi.
static const char* LiPicked(const char* const* items, int picked) {
    return picked < 0 || !strcmp(items[picked], "(yok)") ? "" : items[picked];
}

// --- Olay ve davranis satirlari (nesne ve yaratik) ------------------------------------------------------------------
// Onerilen olay adi: nesnenin adi (bas harf buyuk, yalniz harf/rakam) + is (ornek: SandikKullan).
static void LiSuggest(const char* object, const char* what, char* out, size_t cap) {
    size_t n = 0;
    bool up = true;
    for (const char* c = object; *c && n + 1 < cap; ++c) {
        if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9'))) {
            up = true;
            continue;
        }
        out[n++] = up && *c >= 'a' && *c <= 'z' ? (char)(*c - 32) : *c;
        up = false;
    }
    out[n] = 0;
    if (!n || (out[0] >= '0' && out[0] <= '9')) strcpy_s(out, cap, "Olay");
    strcat_s(out, cap, what);
}
// Olay alani ve yaninda "→" (Koda git): ad bossa onerilen ad yazilir; *go: cagiran kaydettikten sonra kodu acar.
static bool LiEvent(LiRows* L, const char* key, const char* label, char* value, size_t cap, const char* suggest, bool* go) {
    static const char* events[260];
    int count = LiEvents(events, 260);
    ShRect r = LiNext(L);
    if (!LiShown(L, r)) return false;
    f32 b = ShDp(26);
    bool changed = ShFieldTextList(ShId(key, 0), (ShRect){r.x, r.y, r.w - b - ShDp(3), r.h}, label, value, cap, events, count);
    ShRect btn = {r.x + r.w - b, r.y + ShDp(1), b, r.h - ShDp(2)};
    ShFieldSeen(ShId(key, 9), btn);
    if (LoSmallButton(ShId(key, 9), btn, "→")) {
        *go = true;
        if (!value[0]) {
            strcpy_s(value, cap, suggest);
            changed = true;
        }
    }
    return changed;
}
// Koda git (kaydettikten sonra): olay yoksa oyun koduna eklenir.
static void LiGo(bool go, const char* name) {
    if (!go || !name[0]) return;
    if (EdGoToEvent(name)) {
        char text[128];
        sprintf_s(text, sizeof(text), "Kod açıldı: %s", name);
        LvSetStatus(text);
    } else
        LvSetStatus(ed.error);
}
static void LiEventRow(LiRows* L, const char* key, const char* name, const char* kind, const char* label, const char* what) {
    char fn[64], suggest[64];
    EdLvEvent(name, kind, fn, sizeof(fn));
    LiSuggest(name, what, suggest, sizeof(suggest));
    bool go = false;
    if (LiEvent(L, key, label, fn, sizeof(fn), suggest, &go)) LiSave(EdSetLink(name, kind, fn));
    LiGo(go, fn);
}
// Gorsel alani: kucuk resim ve izgara secici (satir daha yuksek).
static bool LiImage(LiRows* L, const char* key, const char* label, const char* current, const char* const* items, int count,
                    int* picked) {
    f32 keep = L->h;
    L->h = ShDp(48);
    ShRect r = LiNext(L);
    L->h = keep;
    return LiShown(L, r) && ShFieldImage(ShId(key, 0), r, label, current, items, count, picked);
}
static void LiLight(LiRows* L, const char* name) {
    char rest[96];
    EdLvObjectRecord("light", name, rest, sizeof(rest));
    bool on = rest[0] != 0;
    int radius = 200;
    u32 color = 0xFFD38A;
    if (on) {
        unsigned c = 0xFFD38A;
        if (sscanf_s(rest, "%d %x", &radius, &c) >= 1) color = c;
    }
    if (LiToggle(L, "li.light", "Işık", &on)) {
        char line[64];
        sprintf_s(line, sizeof(line), "%d %06X", radius, color);
        LiSave(EdLvSetObjectRecord("light", name, on ? line : NULL));
        return;
    }
    if (!on) return;
    bool change = LiNumber(L, "li.lrad", 0, "Işık yarıçapı", &radius, 0, 4000, 10);
    change |= LiColor(L, "li.lcol", "Işık rengi", &color);
    if (change) {
        char line[64];
        sprintf_s(line, sizeof(line), "%d %06X", radius, color & 0xFFFFFF);
        LiSave(EdLvSetObjectRecord("light", name, line));
    }
}
// Kullanilinca: konusma, belge, saklanma, kayit noktasi, mini oyun (birbirinin yerine gecebilir; her biri ayri kayit).
static void LiBehaviors(LiRows* L, const char* name) {
    static const char* items[200];
    static char refs[200][72];
    char rest[160];
    // Konusma.
    EdLvObjectRecord("talk", name, rest, sizeof(rest));
    int n = LiContent(MAG_CONTENT_DIALOGUE, true, items, refs, 200), picked = -1;
    if (LiChoice(L, "li.talk", "Konuşma", rest[0] ? rest : "(yok)", items, n, &picked)) {
        const char* v = LiPicked(items, picked);
        LiSave(EdLvSetObjectRecord("talk", name, v[0] ? v : NULL));
    }
    // Ara laf (25.6c): yakindayken kendi kendine konusur (diyalogun satirlari baloncukta).
    EdLvObjectRecord("bark", name, rest, sizeof(rest));
    n = LiContent(MAG_CONTENT_DIALOGUE, true, items, refs, 200), picked = -1;
    if (LiChoice(L, "li.bark", "Ara laf", rest[0] ? rest : "(yok)", items, n, &picked)) {
        const char* v = LiPicked(items, picked);
        LiSave(EdLvSetObjectRecord("bark", name, v[0] ? v : NULL));
    }
    // Belge (okunan esya).
    EdLvObjectRecord("read", name, rest, sizeof(rest));
    n = LiContent(MAG_CONTENT_ITEM, true, items, refs, 200);
    if (LiChoice(L, "li.read", "Belge (eşya)", rest[0] ? rest : "(yok)", items, n, &picked)) {
        const char* v = LiPicked(items, picked);
        LiSave(EdLvSetObjectRecord("read", name, v[0] ? v : NULL));
    }
    // Saklanma yeri.
    EdLvObjectRecord("hide", name, rest, sizeof(rest));
    bool hide = rest[0] != 0;
    if (LiToggle(L, "li.hide", "Saklanma yeri", &hide)) LiSave(EdLvSetObjectRecord("hide", name, hide ? "" : NULL));
    // Kayit noktasi ve bedeli.
    EdLvObjectRecord("savepoint", name, rest, sizeof(rest));
    bool save = rest[0] != 0;
    if (LiToggle(L, "li.save", "Kayıt noktası", &save)) LiSave(EdLvSetObjectRecord("savepoint", name, save ? "" : NULL));
    if (save) {
        const char* cost = !strcmp(rest, "on") ? "" : rest;
        if (LiChoice(L, "li.cost", "Kayıt bedeli", cost[0] ? cost : "(yok)", items, n, &picked))
            LiSave(EdLvSetObjectRecord("savepoint", name, LiPicked(items, picked)));
    }
    // Mini oyun ve olaylari.
    EdLvObjectRecord("mini", name, rest, sizeof(rest));
    char mini[72] = "", done[64] = "", fail[64] = "", cancel[64] = "";
    {
        char copy[160], *w[ED_WORDS];
        int c = EdWords(rest, copy, sizeof(copy), w);
        if (c >= 1) strcpy_s(mini, sizeof(mini), w[0]);
        for (int k = 1; k + 1 < c; ++k) {
            if (!strcmp(w[k], "done")) strcpy_s(done, sizeof(done), w[k + 1]);
            if (!strcmp(w[k], "fail")) strcpy_s(fail, sizeof(fail), w[k + 1]);
            if (!strcmp(w[k], "cancel")) strcpy_s(cancel, sizeof(cancel), w[k + 1]);
        }
    }
    n = LiContent(MAG_CONTENT_MINI, true, items, refs, 200);
    bool change = false;
    if (LiChoice(L, "li.mini", "Mini oyun", mini[0] ? mini : "(yok)", items, n, &picked)) {
        strcpy_s(mini, sizeof(mini), LiPicked(items, picked));
        change = true;
    }
    bool go_done = false, go_fail = false, go_cancel = false;
    if (mini[0]) {
        char s1[64], s2[64], s3[64];
        LiSuggest(name, "Kazan", s1, sizeof(s1));
        LiSuggest(name, "Kaybet", s2, sizeof(s2));
        LiSuggest(name, "Vazgec", s3, sizeof(s3));
        change |= LiEvent(L, "li.mdone", "Mini: kazanınca", done, sizeof(done), s1, &go_done);
        change |= LiEvent(L, "li.mfail", "Mini: kaybedince", fail, sizeof(fail), s2, &go_fail);
        change |= LiEvent(L, "li.mcancel", "Mini: vazgeçince", cancel, sizeof(cancel), s3, &go_cancel);
    }
    if (change) {
        char line[260] = "";
        if (mini[0]) {
            int at = sprintf_s(line, sizeof(line), "%s", mini);
            if (done[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " done %s", done);
            if (fail[0]) at += sprintf_s(line + at, sizeof(line) - (size_t)at, " fail %s", fail);
            if (cancel[0]) sprintf_s(line + at, sizeof(line) - (size_t)at, " cancel %s", cancel);
        }
        LiSave(EdLvSetObjectRecord("mini", name, mini[0] ? line : NULL));
    }
    LiGo(go_done, done);
    LiGo(go_fail, fail);
    LiGo(go_cancel, cancel);
}

// Duvar gorunumu (25.4e): stil, kalinliklar, renkler, doku, 3B hissi; hazir gorunumler tek tikla.
static bool EdLvWriteWalls(const MagWallLook* l) {
    char v[96];
    if (l->style == MAG_WALL_FLAT)
        sprintf_s(v, sizeof(v), "flat %d", (int)l->top);
    else
        sprintf_s(v, sizeof(v), "%s %d %d %d", mag_wall_styles[l->style], (int)l->top, (int)l->side, (int)l->bottom);
    char colors[32];
    sprintf_s(colors, sizeof(colors), "%06X %06X", l->face & 0xFFFFFF, l->cap & 0xFFFFFF);
    char shade[16], fit[112];
    sprintf_s(shade, sizeof(shade), "%d", l->shading);
    int old_top = EdWallsOn() ? EdWallThick(2) : 0; // duvardaki susler duvarla birlikte kayar (25.4f)
    return EdLvSetRoomText("walls", v) && EdLvSetRoomText("wall_color", colors) && EdLvSetRoomText("shading", shade) &&
           EdLvSetRoomText("wall_image", l->image[0] ? (l->image_fit ? (sprintf_s(fit, sizeof(fit), "%s fit", l->image), fit) : l->image) : NULL) &&
           EdLvShiftWallDecor(old_top, EdWallThick(2));
}
// Kenar kaydi (27.5g): "wall_face <kenar> [@doku|none] [fit] [RRGGBB] [height N]"; bossa kayit silinir.
static bool EdLvWriteFace(int side, const MagWallFace* f) {
    char rest[200] = "", part[120];
    if (f->image_mode == 1) sprintf_s(rest, sizeof(rest), "%s%s", f->image, f->fit ? " fit" : "");
    if (f->image_mode == 2) strcpy_s(rest, sizeof(rest), "none");
    if (f->color) sprintf_s(part, sizeof(part), "%s%06X", rest[0] ? " " : "", f->color & 0xFFFFFF), strcat_s(rest, sizeof(rest), part);
    if (f->has_height) sprintf_s(part, sizeof(part), "%sheight %d", rest[0] ? " " : "", (int)f->height), strcat_s(rest, sizeof(rest), part);
    return EdLvSetObjectRecord("wall_face", mag_wall_faces[side], rest[0] ? rest : NULL);
}
// Secili kenarin dokusu, rengi ve uzatmasi; kalinlik (carpisma) da burada.
static void LiWallFace(LiRows* L, MagWallLook* l, int side) {
    static const char* titles[MAG_FACES] = {"Arka duvar (üst)", "Sol duvar", "Sağ duvar", "Ön duvar (alt)", "İç bölme duvarları"};
    MagWallFace f = l->faces[side], was = f;
    LiInfo(L, titles[side]);
    static const char* items[202];
    static char refs[202][72];
    int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 202), picked = -1;
    items[0] = "(genel doku)";
    for (int i = n; i > 1; --i) items[i] = items[i - 1];
    items[1] = "(dokusuz)";
    ++n;
    const char* shown = f.image_mode == 1 ? f.image : f.image_mode == 2 ? "(dokusuz)" : l->image[0] ? l->image : "(genel doku)";
    if (LiImage(L, "li.fimage", "Doku", shown, items, n, &picked) && picked >= 0 && picked < n) {
        f.image_mode = picked == 0 ? 0 : picked == 1 ? 2 : 1;
        strcpy_s(f.image, sizeof(f.image), picked >= 2 ? items[picked] : "");
    }
    if (f.image_mode == 1) LiToggle(L, "li.ffit", "Doku duvar boyunda", &f.fit);
    bool own = f.color != 0;
    if (LiToggle(L, "li.fown", "Kendi rengi", &own)) f.color = own ? (l->face ? l->face : 0x667075) : 0;
    if (f.color) LiColor(L, "li.fcolor", "Renk", &f.color);
    // Uzatma (3B) ve kalinlik.
    f32 cap = fminf(l->top * 0.18f, 18), base = fminf(6, l->top * 0.06f);
    f32 def = side == MAG_FACE_BACK    ? l->top - cap - base
              : side == MAG_FACE_INNER ? (l->style == MAG_WALL_FLAT ? 0 : l->top * 0.8f)
              : side == MAG_FACE_FRONT ? 0
                                       : (l->style == MAG_WALL_DEEP ? fminf(l->side * 0.35f, 14) : 0);
    int h = (int)MagFaceHeight(l, side, def), high = side == MAG_FACE_BACK ? (int)l->top : side == MAG_FACE_LEFT || side == MAG_FACE_RIGHT ? (int)l->side : 400;
    static const char* hl[MAG_FACES] = {"Yüz yüksekliği", "İç yüz genişliği (3B)", "İç yüz genişliği (3B)",
                                        "Yükseklik (3B)", "Yüz yüksekliği"};
    if (!(side == MAG_FACE_BACK && l->style == MAG_WALL_FLAT) && LiNumber(L, "li.fheight", side, hl[side], &h, 0, high, 4))
        f.height = (f32)h, f.has_height = true;
    if (memcmp(&f, &was, sizeof(f))) {
        LiSave(EdLvWriteFace(side, &f));
        return;
    }
    if (side != MAG_FACE_INNER) {
        int thick = (int)(side == MAG_FACE_BACK ? l->top : side == MAG_FACE_FRONT ? l->bottom : l->side);
        const char* label = side == MAG_FACE_BACK ? "Kalınlık (çarpışma)" : side == MAG_FACE_FRONT ? "Kalınlık (çarpışma)" : "Kalınlık (sol ve sağ birlikte)";
        if (l->style != MAG_WALL_FLAT && LiNumber(L, "li.fthick", side, label, &thick, side == MAG_FACE_BACK ? 16 : 8, side == MAG_FACE_BACK ? 400 : 200, 4)) {
            if (side == MAG_FACE_BACK) l->top = (f32)thick;
            else if (side == MAG_FACE_FRONT) l->bottom = (f32)thick;
            else l->side = (f32)thick;
            LiSave(EdLvWriteWalls(l));
            return;
        }
    }
    if (LiButton(L, "li.freset", "Bu kenarı genele döndür")) {
        LiSave(EdLvSetObjectRecord("wall_face", mag_wall_faces[side], NULL));
        return;
    }
    LiInfo(L, side == MAG_FACE_FRONT ? "Ön duvar nesnelerin önünde çizilir; oyuncu arkasına girince alçalır."
              : side == MAG_FACE_BACK ? "Yüz kısa tutulunca üstü karanlık boşluk olur; daha uzun duvar için kalınlığı artır."
              : side == MAG_FACE_INNER ? "Bütün iç bölme duvarları bu görünümü kullanır."
                                       : "İç yüz, duvarın odaya bakan yüzünü 3B gösterir (kalınlıktan geniş olamaz).");
}
static void LiWalls(LiRows* L) {
    static const char* styles[MAG_WALL_STYLES] = {"Üstten ince", "Önden yüksek (Stardew)", "Derin (Lamentum)"};
    MagWallLook l = EdWallLook(), was = l;
    int picked = -1;
    if (li_wall_focus) li.scroll = L->y - L->area.y, li_wall_focus = false; // tuvalde duvara tiklandi
    LiHeader(L, "DUVAR");
    { // kenar secici: Hepsi | Arka | Sol | Sag | On | Ic
        static const char* sides[6] = {"Hepsi", "Arka", "Sol", "Sağ", "Ön", "İç"};
        ShRect r = LiNext(L);
        if (LiShown(L, r))
            for (int k = 0; k < 6; ++k) {
                ShRect b = {r.x + r.w * (f32)k / 6.0f, r.y, r.w / 6.0f - ShDp(3), r.h};
                ShFieldSeen(ShId("li.wside_sel", k), b);
                if (LoRowButton(ShId("li.wside_sel", k), b, sides[k], li_wall_face == k)) li_wall_face = k;
            }
    }
    if (li_wall_face > 0 && li_wall_face <= MAG_FACES) {
        LiWallFace(L, &l, li_wall_face - 1);
        return;
    }
    // Hazir gorunumler.
    ShRect r = LiNext(L);
    if (LiShown(L, r)) {
        static const char* names[3] = {"Sade", "Stardew gibi", "Lamentum gibi"};
        for (int k = 0; k < 3; ++k) {
            ShRect b = {r.x + r.w * (f32)k / 3.0f, r.y, r.w / 3.0f - ShDp(4), r.h};
            ShFieldSeen(ShId("li.wready", k), b);
            if (LoRowButton(ShId("li.wready", k), b, names[k], l.style == k)) {
                char image[96];
                strcpy_s(image, sizeof(image), l.image);
                MagWallDefaults(k, &l);
                strcpy_s(l.image, sizeof(l.image), image);
                LiSave(EdLvWriteWalls(&l));
                return;
            }
        }
    }
    if (LiChoice(L, "li.wstyle", "Stil", styles[l.style], styles, MAG_WALL_STYLES, &picked) && picked != l.style) {
        MagWallLook next;
        MagWallDefaults(picked, &next);
        strcpy_s(next.image, sizeof(next.image), l.image);
        LiSave(EdLvWriteWalls(&next));
        return;
    }
    int top = (int)l.top, side = (int)l.side, bottom = (int)l.bottom, shading = l.shading;
    bool change = LiNumber(L, "li.wtop", 0, l.style == MAG_WALL_FLAT ? "Kalınlık" : "Üst duvar yüksekliği", &top,
                           l.style == MAG_WALL_FLAT ? 8 : 16, l.style == MAG_WALL_FLAT ? 200 : 400, 8);
    if (l.style != MAG_WALL_FLAT) {
        change |= LiNumber(L, "li.wside", 0, "Yan duvar", &side, 8, 200, 4);
        change |= LiNumber(L, "li.wbottom", 0, "Alt duvar", &bottom, 8, 200, 4);
    }
    change |= LiColor(L, "li.wface", "Duvar rengi", &l.face);
    change |= LiColor(L, "li.wcap", "Üst kenar rengi", &l.cap);
    change |= LiNumber(L, "li.wshade", 0, "3B hissi %", &shading, 0, 100, 10);
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 200);
    if (LiImage(L, "li.wimage", "Duvar dokusu", l.image[0] ? l.image : "(yok)", items, n, &picked) && picked >= 0 && picked < n) {
        strcpy_s(l.image, sizeof(l.image), picked == 0 ? "" : items[picked]);
        change = true;
    }
    if (l.image[0]) change |= LiToggle(L, "li.wfit", "Doku duvar boyunda (süpürgelik altta)", &l.image_fit); // 25.7d
    if (change) {
        l.top = (f32)top, l.side = (f32)side, l.bottom = (f32)bottom, l.shading = shading;
        if (l.style == MAG_WALL_FLAT) l.side = l.bottom = l.top;
        if (memcmp(&l, &was, sizeof(l))) LiSave(EdLvWriteWalls(&l));
    }
    LiInfo(L, "Doku bütün duvarlara ve iç bölmelere uygulanır. Kenar kenar doku, renk ve 3B uzatma için Arka / Sol / Sağ / Ön / İç "
              "(ya da tuvalde duvara tıkla).");
    if (l.style != MAG_WALL_FLAT) LiInfo(L, "Süs: Görseller'den bir resmi duvarın yüzüne sürükle.");
}

// Gunes ya da ay (oda kaydi `sun aci boy koyuluk`; cast_shadows.c): nesneler ve karakterler yere golge dusurur.
static void LiSun(LiRows* L) {
    static const char* const ways[8] = {"sağa", "sağ aşağıya", "aşağıya", "sol aşağıya", "sola", "sol yukarıya", "yukarıya", "sağ yukarıya"};
    char v[120], shown[24];
    EdLvRoomText("sun", v, sizeof(v));
    int angle = 135, length = 70, strength = 35, picked = -1;
    bool on = v[0] != 0, change = false;
    if (on) (void)sscanf_s(v, "%d %d %d", &angle, &length, &strength);
    if (LiToggle(L, "li.sun", "Güneş ya da ay gölgesi", &on)) change = true;
    if (on && !change) {
        if (angle % 45)
            snprintf(shown, sizeof(shown), "%d derece", angle);
        else
            strncpy_s(shown, sizeof(shown), ways[(angle / 45) & 7], _TRUNCATE);
        if (LiChoice(L, "li.sunway", "Gölge düşer", shown, ways, 8, &picked)) angle = picked * 45, change = true;
        change |= LiNumber(L, "li.sunlen", 0, "Gölge boyu %", &length, 10, 300, 10);
        change |= LiNumber(L, "li.sundark", 0, "Gölge koyuluğu %", &strength, 1, 100, 5);
    }
    if (!change) return;
    snprintf(v, sizeof(v), "%d %d %d", angle, length, strength);
    LiSave(EdLvSetRoomText("sun", on ? v : NULL));
}
// --- Bolumler -------------------------------------------------------------------------------------------------------
static void LiRoom(LiRows* L) {
    char text[300];
    EdTitle(text, sizeof(text));
    LiHeader(L, "ODA");
    if (LiText(L, "li.title", "Başlık", text, sizeof(text))) LiSave(EdLvSetTitle(text));
    int w = ed.doc.width, h = ed.doc.height, sx = ed.doc.x, sy = ed.doc.y;
    u32 color = ed.doc.background;
    bool change = LiNumber(L, "li.rw", 0, "Genişlik", &w, 64, 100000, 32);
    change |= LiNumber(L, "li.rh", 0, "Yükseklik", &h, 64, 100000, 32);
    change |= LiColor(L, "li.rc", "Zemin rengi", &color);
    change |= LiNumber(L, "li.sx", 0, "Başlangıç X", &sx, 0, w, 8);
    change |= LiNumber(L, "li.sy", 0, "Başlangıç Y", &sy, 0, h, 8);
    if (change) LiSave(EdLvSetRoomShape(w, h, color, sx, sy));
    bool painted = mag_art_smooth != 0; // projenin cizimi (25.7): boyali resimler yumusak olceklenir
    if (LiToggle(L, "li.art", "Boyalı çizim (proje)", &painted)) {
        bool ok = EdSetSettingKey("art", painted ? "painted" : "pixel");
        if (ok) mag_art_smooth = painted;
        LiSave(ok);
    }
    char see_value[16]; // oyuncuyu orten nesne saydamlasir (Eksikler 18): gorunen yuzde, 0 kapali
    int see = EdSettingValue("see_through", see_value, sizeof(see_value)) ? atoi(see_value) : 0;
    const int see_was = see;
    if (LiNumber(L, "li.see", 0, "Oyuncunun önündeki saydamlaşır % (proje)", &see, 0, 90, 5) && see != see_was) {
        if (see && see < 10) see = see > see_was ? 10 : 0; // 1..9 yok: neredeyse gorunmez
        snprintf(see_value, sizeof(see_value), "%d", see);
        LiSave(EdSetSettingKey("see_through", see ? see_value : NULL));
    }
    char wall_value[16];
    bool light_walls = EdSettingValue("light_walls", wall_value, sizeof(wall_value)) && !strcmp(wall_value, "true");
    if (LiToggle(L, "li.lightwall", "Işık duvardan geçmez (proje)", &light_walls)) LiSave(EdSetSettingKey("light_walls", light_walls ? "true" : NULL));
    char cast_value[16]; // isik nesnenin golgesini yere uzatir (Eksikler 19): koyuluk, 0 kapali
    int cast = EdSettingValue("cast_shadows", cast_value, sizeof(cast_value)) ? atoi(cast_value) : 0;
    const int cast_was = cast;
    if (LiNumber(L, "li.cast", 0, "Işık gölge düşürür % (proje)", &cast, 0, 100, 10) && cast != cast_was) {
        if (cast && cast < 10) cast = cast > cast_was ? 10 : 0;
        snprintf(cast_value, sizeof(cast_value), "%d", cast);
        LiSave(EdSetSettingKey("cast_shadows", cast ? cast_value : NULL));
    }
    char hud_value[16]; // can/silah gostergesi (25.7d): macera oyununda kapatilir
    bool hud = !(EdSettingValue("combat_hud", hud_value, sizeof(hud_value)) && !strcmp(hud_value, "false"));
    if (LiToggle(L, "li.hud", "Can ve silah göstergesi (proje)", &hud)) LiSave(EdSetSettingKey("combat_hud", hud ? NULL : "false"));
    bool walls = EdWallsOn();
    if (LiToggle(L, "li.walls", "Duvarlar", &walls)) LiSave(EdSetWalls(walls));
    if (walls) LiWalls(L);
    // Dunyadaki yer (kapidan varis eslesmesi) ve harita hucresi.
    char v[300];
    int px = 0, py = 0, mx = 0, my = 0, mf = 0;
    EdLvRoomText("position", v, sizeof(v));
    sscanf_s(v, "%d %d", &px, &py);
    change = LiNumber(L, "li.px", 0, "Dünya konumu X", &px, -1000000, 1000000, 100);
    change |= LiNumber(L, "li.py", 0, "Dünya konumu Y", &py, -1000000, 1000000, 100);
    if (change) {
        sprintf_s(v, sizeof(v), "%d %d", px, py);
        LiSave(EdLvSetRoomText("position", v));
    }
    EdLvRoomText("map", v, sizeof(v));
    bool placed = v[0] != 0;
    sscanf_s(v, "%d %d %d", &mx, &my, &mf);
    if (LiToggle(L, "li.map", "Haritada sabit yer", &placed)) {
        sprintf_s(v, sizeof(v), "%d %d", mx, my);
        LiSave(EdLvSetRoomText("map", placed ? v : NULL));
    } else if (placed) {
        change = LiNumber(L, "li.mx", 0, "Harita X", &mx, -50, 50, 1);
        change |= LiNumber(L, "li.my", 0, "Harita Y", &my, -50, 50, 1);
        change |= LiNumber(L, "li.mfloor", 0, "Haritada kat (0: en alt)", &mf, 0, 15, 1);
        if (change) {
            sprintf_s(v, sizeof(v), mf ? "%d %d %d" : "%d %d", mx, my, mf);
            LiSave(EdLvSetRoomText("map", v));
        }
    }
    { // haritadaki isaretler: kilitli kapi, kayit noktasi, gorev
        static const char* images[300];
        static char image_refs[300][72];
        static EdMapMark marks[16];
        const int n = LiContent(MAG_CONTENT_IMAGE, false, images, image_refs, 300), count = EdLvMarks(marks, 16);
        int pick = -1;
        for (int k = 0; k < count; ++k) {
            EdMapMark* m = &marks[k];
            static const char* flags[2 * MAG_GAME_VALUE_LIMIT + 1];
            static char words[2 * MAG_GAME_VALUE_LIMIT][72];
            int f = 0, now = 0;
            flags[f++] = "(hep görünür)";
            for (int i = 0; i < 2 * ed.project.flag_count; ++i) { // tek siralar: bayrak kapaliyken
                const char* flag = ed.project.flags[i / 2];
                snprintf(words[i], sizeof(words[i]), i & 1 ? "%s kapalıyken" : "%s açıkken", flag);
                if (!strcmp(m->flag + (m->flag[0] == '!'), flag) && (m->flag[0] == '!') == (i & 1)) now = f;
                flags[f++] = words[i];
            }
            char key[24], label[48];
            snprintf(key, sizeof(key), "li.mark%d", k);
            snprintf(label, sizeof(label), "Haritada işaret %d", k + 1);
            bool set = false;
            if (LiImage(L, key, label, m->image, images, n, &pick) && pick >= 0) strcpy_s(m->image, sizeof(m->image), images[pick]), set = true;
            set |= LiNumber(L, "li.markx", k, "Yeri: soldan %", &m->x, 0, 100, 5);
            set |= LiNumber(L, "li.marky", k, "Yeri: üstten %", &m->y, 0, 100, 5);
            snprintf(key, sizeof(key), "li.markf%d", k);
            if (LiChoice(L, key, "Görünmesi", flags[now], flags, f, &pick) && pick >= 0) {
                m->flag[0] = 0, set = true;
                if (pick) snprintf(m->flag, sizeof(m->flag), "%s%s", (pick - 1) & 1 ? "!" : "", ed.project.flags[(pick - 1) / 2]);
            }
            if (set) LiSave(EdLvSetMark(m->row, m->image, m->x, m->y, m->flag));
            snprintf(key, sizeof(key), "li.markd%d", k);
            if (LiButton(L, key, "İşareti kaldır")) LiSave(EdLvSetMark(m->row, NULL, 0, 0, NULL));
        }
        if (count < 16 && n && LiButton(L, "li.markadd", "+ Haritaya işaret (resim)")) LiSave(EdLvSetMark(-1, images[0], 50, 50, ""));
    }
    int zoom = EdLvRoomValue("camera_zoom", 100);
    if (LiNumber(L, "li.czoom", 0, "Kamera ölçeği %", &zoom, 25, 400, 5)) LiSave(EdLvSetRoomValue("camera_zoom", zoom, 100));
    LiHeader(L, "GEÇİŞ VE SES");
    static const char* transitions[5] = {"(oyun ayarı)", "fade", "wipe", "iris", "pixel"};
    int picked = -1;
    EdLvRoomText("transition", v, sizeof(v));
    if (LiChoice(L, "li.trans", "Geçiş", v[0] ? v : "(oyun ayarı)", transitions, 5, &picked))
        LiSave(EdLvSetRoomText("transition", picked > 0 ? transitions[picked] : NULL));
    static const char* fades[7] = {"(yok)", "0.25", "0.5", "0.75", "1", "1.5", "2"};
    EdLvRoomText("fade", v, sizeof(v));
    if (LiChoice(L, "li.fade", "Kararma (sn)", v[0] ? v : "(yok)", fades, 7, &picked))
        LiSave(EdLvSetRoomText("fade", picked > 0 ? fades[picked] : NULL));
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_SOUND, true, items, refs, 200);
    EdLvRoomText("music", v, sizeof(v));
    if (LiChoice(L, "li.music", "Müzik", v[0] ? v : "(yok)", items, n, &picked))
        LiSave(EdLvSetRoomText("music", LiPicked(items, picked)));
    { // odaya girince oynayan ara sahne (Eksikler 8)
        static const char* scenes[200];
        static char scene_refs[200][72];
        const int count = LiContent(MAG_CONTENT_CINEMA, true, scenes, scene_refs, 200);
        EdLvRoomText("cinema", v, sizeof(v));
        bool once = strstr(v, " once") != NULL;
        v[strcspn(v, " ")] = 0;
        if (count > 1 || v[0]) {
            char record[96];
            bool set = false;
            if (LiChoice(L, "li.cinema", "Girişte ara sahne", v[0] ? v : "(yok)", scenes, count, &picked)) {
                snprintf(v, sizeof(v), "%s", picked > 0 ? scenes[picked] : "");
                once = true; // secince: oynanista bir kez
                set = true;
            }
            if (v[0] && !set && LiToggle(L, "li.cinemaonce", "Yalnız ilk girişte", &once)) set = true;
            snprintf(record, sizeof(record), "%s%s", v, v[0] && once ? " once" : "");
            if (set) LiSave(EdLvSetRoomText("cinema", record));
            const int scene = v[0] ? EdFindAsset(v) : -1;
            if (scene >= 0 && LiButton(L, "li.cinemago", "Sahneyi Sinematik'te aç")) lo_goto_cinema = scene;
        }
        if (!v[0] && LiButton(L, "li.cinemanew", "+ Bu odaya ara sahne")) {
            const int made = EdRoomCinemaAdd();
            LiSave(made >= 0);
            if (made >= 0) lo_goto_cinema = made;
        }
    }
    int rows[4], levels[4];
    char layer_refs[4][64];
    int layers = EdLvMusicLayers(rows, layer_refs, levels, 4);
    for (int k = 0; k < layers; ++k) {
        char label[32];
        sprintf_s(label, sizeof(label), "Katman %d sesi", k + 1);
        bool c = false;
        if (LiChoice(L,
                     k == 0   ? "li.ml0"
                     : k == 1 ? "li.ml1"
                     : k == 2 ? "li.ml2"
                              : "li.ml3",
                     label, layer_refs[k], items + 1, n - 1, &picked)) {
            strcpy_s(layer_refs[k], 64, items[picked + 1]);
            c = true;
        }
        sprintf_s(label, sizeof(label), "Katman %d eşiği", k + 1);
        c |= LiNumber(L, "li.mlv", k, label, &levels[k], 1, 100, 5);
        if (c) {
            char line[128];
            sprintf_s(line, sizeof(line), "music_layer %s %d", layer_refs[k], levels[k]);
            LiSave(EdLvPutRow(rows[k], line));
        }
        if (LiButton(L, k == 0 ? "li.mlx0" : k == 1 ? "li.mlx1" : k == 2 ? "li.mlx2" : "li.mlx3", "× Katmanı kaldır"))
            LiSave(EdLvPutRow(rows[k], NULL));
    }
    if (layers < 4 && n > 1 && LiButton(L, "li.mladd", "+ Müzik katmanı (gerilime göre)")) {
        char line[128];
        sprintf_s(line, sizeof(line), "music_layer %s 50", items[1]);
        LiSave(EdLvPutRow(-1, line));
    }
    static const char* floors[64];
    static char floor_names[64][32];
    int f = LiFloors(floors, floor_names, 64);
    EdLvRoomText("floor", v, sizeof(v));
    char floor[32];
    strcpy_s(floor, sizeof(floor), v);
    if (LiTextList(L, "li.floor", "Adım zemini", floor, sizeof(floor), floors, f)) LiSave(EdLvSetRoomText("floor", floor));
    LiHeader(L, "GÖRÜNÜM");
    static const char* look_names[4] = {"darkness", "look vignette", "look grain", "look pixel"};
    static const char* look_labels[4] = {"Karanlık %", "Vinyet %", "Gren %", "Piksel"};
    static const int fallback[4] = {0, 0, 0, 1}, top[4] = {100, 100, 100, 8}, steps[4] = {5, 5, 5, 1};
    for (int i = 0; i < 4; ++i) {
        int value = EdLvRoomValue(look_names[i], fallback[i]);
        if (LiNumber(L, "li.look", i, look_labels[i], &value, fallback[i], top[i], steps[i]))
            LiSave(EdLvSetRoomValue(look_names[i], value, fallback[i]));
    }
    LiSun(L);
    char grade[160];
    EdLvLookText("grade", grade, sizeof(grade));
    char image[72] = "";
    int amount = 100;
    sscanf_s(grade, "%71s %d", image, (unsigned)sizeof(image), &amount);
    n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 200);
    change = false;
    if (LiImage(L, "li.grade", "Renk tablosu (LUT)", image, items, n, &picked)) {
        strcpy_s(image, sizeof(image), LiPicked(items, picked));
        change = true;
    }
    if (image[0]) change |= LiNumber(L, "li.gradea", 0, "Renk tablosu %", &amount, 0, 100, 5);
    if (change) {
        char line[160];
        sprintf_s(line, sizeof(line), "look grade %s %d", image, amount);
        LiSave(EdLvSetKeyed("look", "grade", image[0] ? line : NULL));
    }
    LiHeader(L, "TILEMAP");
    static const char* maps[64];
    static char map_names[64][72];
    int m = LiTilemaps(maps, map_names, 64);
    EdLvRoomText("tiles", v, sizeof(v));
    if (LiChoice(L, "li.tiles", "Tilemap dosyası", v[0] ? v : "(yok)", maps, m, &picked)) {
        LiSave(EdLvSetRoomText("tiles", LiPicked(maps, picked)));
        lv.room = -1; // tilemap belgesi yeniden acilir
    }
    LiRegion(L);
    LiOtherSide(L);
    LiInfo(L, "Seçilecek bir şey yoksa oda gösterilir. Tuvalde oda köşesi ve başlangıç işareti sürüklenir.");
}
// 25.11b: tek tikla davranis (varsayilan degerlerle; ayarlari asagidaki alanlarda). Sag tik menusuyle ayni liste.
// now: yaratigin su anki hareket davranisi (kutuda gorunur; NULL ise "(seç)").
static void LiAddBehavior(LiRows* L, const char* name, const char* now) {
    static const char* items[16];
    int kinds[16], n = EdBehaviors(name, kinds), picked = -1;
    for (int i = 0; i < n; ++i) items[i] = ed_behavior_labels[kinds[i]];
    if (LiChoice(L, "li.addbeh", "+ Davranış ekle", now && now[0] ? now : "(seç)", items, n, &picked) && picked >= 0 && picked < n) {
        bool ok = EdAddBehavior(name, kinds[picked]);
        if (ok && (kinds[picked] == ED_BEH_RULE || kinds[picked] == ED_BEH_INSPECT)) lv.mode = LV_MODE_RULES, ed_rule_focus = ed_rule_count - 1;
        LvSetStatus(ok ? "Davranış eklendi." : ed.error);
    }
}
// Gecis ve engel (Eksikler 4): alcak engel ve kirilabilir nesne.
static void LiObstacle(LiRows* L, const char* name) {
    LiHeader(L, "ENGEL");
    bool low = EdLvPropValue(name, "low", 0) != 0;
    if (LiToggle(L, "li.low", "Alçak engel (atılınca geçilir)", &low)) LiSave(EdLvSetPropValue(name, "low", low ? 1.0f : 0.0f, 0));
    if (low) LiInfo(L, "Yürüyen durur, atılan (Boşluk) üstünden geçer. Görüşü ve vuruşu kesmez.");
    EdBreak b = EdLvBreak(name);
    bool change = LiToggle(L, "li.break", "Kırılabilir", &b.on);
    if (b.on) {
        static const char* effects[8] = {"debris", "dust", "sparks", "smoke", "embers", "rain", "snow", "none"};
        static const char* effect_labels[8] = {"Moloz", "Toz", "Kıvılcım", "Duman", "Köz", "Yağmur", "Kar", "(yok)"};
        static const char* items[200];
        static char refs[200][72];
        int now = 0, picked = -1;
        for (int i = 0; i < 8; ++i)
            if (!strcmp(b.effect, effects[i])) now = i;
        change |= LiNumber(L, "li.bhealth", 0, "Dayanıklılık (can)", &b.health, 1, 1000000, 5);
        int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 200);
        if (LiImage(L, "li.bimage", "Kırık hâli", b.broken[0] ? b.broken : "(kaybolur)", items, n, &picked)) {
            strcpy_s(b.broken, sizeof(b.broken), LiPicked(items, picked));
            change = true;
        }
        n = LiContent(MAG_CONTENT_SOUND, true, items, refs, 200), picked = -1;
        if (LiChoice(L, "li.bsound", "Kırılma sesi", b.sound[0] ? b.sound : "(yok)", items, n, &picked)) {
            strcpy_s(b.sound, sizeof(b.sound), LiPicked(items, picked));
            change = true;
        }
        // Hazir parcaciklar, sonra projenin efekt animasyonlari (@anim.x bir kez oynar).
        n = LiContent(MAG_CONTENT_ANIMATION, false, items + 8, refs, 192), picked = -1;
        for (int i = 0; i < 8; ++i) items[i] = effect_labels[i];
        if (LiChoice(L, "li.beffect", "Kırılma efekti", b.effect[0] == '@' ? b.effect : effect_labels[now], items, n + 8, &picked) && picked >= 0) {
            strcpy_s(b.effect, sizeof(b.effect), picked < 8 ? effects[picked] : items[picked]);
            change = true;
        }
        change |= LiToggle(L, "li.bkeep", "Odaya dönünce de kırık", &b.keep);
        LiEventRow(L, "li.ebreak", name, "death", "Kırılınca", "Kirildi");
        LiInfo(L, "Oyuncunun her vuruşu ve betikte Damage(nesne, N) canını azaltır; bitince içinden geçilir.");
    }
    if (change) LiSave(EdLvSetBreak(name, &b));
}
// Palet (28.4): cizimin paleti varsa numarasi; pencere paleti olusturur, renkleri degistirir.
static bool ShPaletteOpen(int asset, int row, const char* label, bool (*use)(int)); // shell/shell_palette.c
static char li_palette_name[32];
static bool LiPaletteUse(int row) { return EdLvSetPropValue(li_palette_name, "palette", (f32)row, 0) && EdLvSave(); }
static int LiPropImage(const MagLayoutProp* p) { // nesnenin cizimi: animasyonu, yoksa gorseli (proje icerigi; -1 yok)
    char rest[160], anim[96] = "";
    EdLvObjectRecord("anim", p->name, rest, sizeof(rest));
    sscanf_s(rest, "%95s", anim, (unsigned)sizeof(anim));
    int asset = anim[0] ? EdFindAsset(anim) : -1;
    if (asset >= 0) {
        const EdFigure* f = EdFigureOf(asset);
        return f->drawn ? EdPaletteOwner(f->st.image) : -1;
    }
    return p->sprite[0] ? EdFindAsset(p->sprite) : -1;
}
static void LiPalette(LiRows* L, const char* name, int image) {
    int value = (int)EdLvPropValue(name, "palette", 0), rows = image >= 0 ? EdPaletteRows(image) : 0;
    if ((rows > 0 || value > 0) && LiNumber(L, "li.palette", 0, "Palet (0: kendi renkleri)", &value, 0, rows > 0 ? rows : 255, 1))
        LiSave(EdLvSetPropValue(name, "palette", (f32)value, 0));
    if (image >= 0 && LiButton(L, "li.palettes", rows ? "Paletleri düzenle…" : "Rengini değiştir (palet)…")) {
        strcpy_s(li_palette_name, sizeof(li_palette_name), name);
        (void)ShPaletteOpen(image, value, name, LiPaletteUse);
    }
}
// Kabarti (Eksikler 19): karanlik odada isik cizimin egimine gore vurur. Nesne, yaratik ve oyuncu ayni satirlari kullanir.
static void LiRelief(LiRows* L, int image) {
    if (image < 0) return;
    int picked = -1, power = EdReliefPercent(image);
    if (LiChoice(L, "li.relief", "Kabartı (ışıkta hacim)", EdReliefShown(image), ed_relief_items, EdReliefChoices(image), &picked) && picked >= 0)
        LiSave(EdReliefPick(image, picked));
    if (EdReliefAsset(image) >= 0 && LiNumber(L, "li.reliefpower", 0, "Kabartı gücü %", &power, 10, 300, 10))
        LiSave(EdReliefLink(image, EdReliefAsset(image), power));
}
static void LiProp(LiRows* L, int index) {
    MagLayoutProp p = ed.doc.props[index];
    char name[32];
    strcpy_s(name, sizeof(name), p.name);
    LiHeader(L, "NESNE");
    { // hizli islemler: cogalt, dondur, ayna
        ShRect r = LiNext(L);
        if (LiShown(L, r)) {
            static const char* labels[4] = {"Çoğalt", "⟲ 15°", "⟳ 15°", "Ayna"};
            f32 w = (r.w - ShDp(9)) / 4;
            for (int i = 0; i < 4; ++i) {
                ShRect b = {r.x + (f32)i * (w + ShDp(3)), r.y, w, r.h};
                ShFieldSeen(ShId("li.quick", i), b);
                if (LoRowButton(ShId("li.quick", i), b, labels[i], false)) {
                    if (i == 0) LoDuplicate();
                    if (i == 1) LoTurn(-15);
                    if (i == 2) LoTurn(15);
                    if (i == 3) LoFlip();
                    return;
                }
            }
        }
    }
    if (LiText(L, "li.name", "Ad", name, sizeof(name))) LiSave(EdObjectRename(p.name, name));
    int x = p.x, y = p.y, w = p.w, d = p.d;
    u32 color = p.color;
    bool change = LiNumber(L, "li.x", 0, "X", &x, 0, ed.doc.width, 8);
    change |= LiNumber(L, "li.y", 0, "Y", &y, 0, ed.doc.height, 8);
    change |= LiNumber(L, "li.w", 0, "Kutu genişliği", &w, 2, ed.doc.width, 8);
    change |= LiNumber(L, "li.d", 0, "Kutu derinliği", &d, 2, ed.doc.height, 4);
    change |= LiColor(L, "li.color", "Renk", &color);
    if (change) LiSave(EdLvSetProp(index, x, y, w, d, color, NULL));
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 200), picked = -1;
    if (LiImage(L, "li.sprite", "Görsel", p.sprite, items, n, &picked))
        LiSave(EdLvSetProp(index, p.x, p.y, p.w, p.d, p.color, LiPicked(items, picked)));
    LiHeader(L, "GÖRSEL");
    int scale = (int)(EdLvPropScale(p.name) * 100.0f + 0.5f);
    if (LiNumber(L, "li.scale", 0, "Ölçek % (kutuyla)", &scale, 25, 800, 5))
        LiSave(EdLvSetPropScale(p.name, (f32)scale / 100.0f));
    int angle = (int)EdLvPropValue(p.name, "rotation", 0);
    if (LiNumber(L, "li.rot", 0, "Döndürme °", &angle, -180, 180, 15))
        LiSave(EdLvSetPropValue(p.name, "rotation", (f32)angle, 0));
    bool flip = EdLvPropValue(p.name, "flip", 0) != 0;
    if (LiToggle(L, "li.flip", "Ayna (yatay)", &flip)) LiSave(EdLvSetPropValue(p.name, "flip", flip ? 1.0f : 0.0f, 0));
    LiPalette(L, p.name, LiPropImage(&p));
    LiRelief(L, LiPropImage(&p));
    { // Nesne animasyonu (oda kaydi anim): gorsel yerine motorun animasyonu; bekler, konusurken oyuncuya doner.
        char rest[160], anim[96] = "", word[16] = "";
        EdLvObjectRecord("anim", p.name, rest, sizeof(rest));
        sscanf_s(rest, "%95s %15s", anim, (unsigned)sizeof(anim), word, (unsigned)sizeof(word));
        static const char* anims[200];
        static char anim_refs[200][72];
        int anim_count = LiContent(MAG_CONTENT_ANIMATION, true, anims, anim_refs, 200), anim_pick = -1;
        if (LiChoice(L, "li.anim", "Animasyon", anim[0] ? anim : "(yok)", anims, anim_count, &anim_pick)) {
            const char* v = LiPicked(anims, anim_pick);
            LiSave(EdLvSetObjectRecord("anim", p.name, v[0] ? v : NULL));
        }
        static const char* dir_words[4] = {"down", "left", "right", "up"};
        static const char* dir_labels[4] = {"aşağı", "sol", "sağ", "yukarı"};
        int dir = 0, dir_pick = -1;
        for (int k = 0; k < 4; ++k)
            if (!strcmp(word, dir_words[k])) dir = k;
        if (anim[0] && LiChoice(L, "li.adir", "Bakış yönü", dir_labels[dir], dir_labels, 4, &dir_pick) && dir_pick >= 0) {
            char line[128];
            if (dir_pick)
                sprintf_s(line, sizeof(line), "%s %s", anim, dir_words[dir_pick]);
            else
                strcpy_s(line, sizeof(line), anim);
            LiSave(EdLvSetObjectRecord("anim", p.name, line));
        }
    }
    LiObstacle(L, p.name);
    { // Fizik govdesi (27.7, oda kaydi body): oyuncu iter, Push firlatir; kutle, surtunme, sekme, sabit.
        char rest[160] = "";
        EdLvObjectRecord("body", p.name, rest, sizeof(rest));
        bool on = EdLvFindRow("body", p.name) >= 0;
        f32 mass = 1, friction = 600, bounce = 0;
        bool fixed = strstr(rest, "fixed") != NULL;
        const char* m = strstr(rest, "mass ");
        if (m) mass = (f32)atof(m + 5);
        const char* f = strstr(rest, "friction ");
        if (f) friction = (f32)atof(f + 9);
        const char* b = strstr(rest, "bounce ");
        if (b) bounce = (f32)atof(b + 7);
        LiHeader(L, "FİZİK");
        bool was = on;
        if (LiToggle(L, "li.body", "Fizik gövdesi (itilir)", &on) && on != was)
            LiSave(EdLvSetObjectRecord("body", p.name, on ? "mass 1" : NULL));
        if (on) {
            int mass10 = (int)(mass * 10.0f + 0.5f), fr = (int)(friction + 0.5f), bo = (int)(bounce * 100.0f + 0.5f);
            bool body_change = LiNumber(L, "li.mass", 0, "Kütle (×0,1)", &mass10, 1, 10000, 5);
            body_change |= LiNumber(L, "li.fric", 0, "Sürtünme (px/sn²)", &fr, 0, 100000, 50);
            body_change |= LiNumber(L, "li.bounce", 0, "Sekme %", &bo, 0, 100, 10);
            body_change |= LiToggle(L, "li.fixed", "Sabit (itilmez)", &fixed);
            if (body_change) {
                char line[128];
                sprintf_s(line, sizeof(line), "mass %g friction %d bounce %g%s", (double)mass10 / 10.0, fr, (double)bo / 100.0, fixed ? " fixed" : "");
                LiSave(EdLvSetObjectRecord("body", p.name, line));
            }
        }
    }
    int height = (int)EdLvPropValue(p.name, "height", -1);
    bool own = height >= 0;
    if (LiToggle(L, "li.ownh", "Kendi yüksekliği", &own)) LiSave(EdLvSetPropValue(p.name, "height", own ? 60.0f : -1.0f, -1));
    if (own && LiNumber(L, "li.h", 0, "Yükseklik", &height, 0, 1000, 5))
        LiSave(EdLvSetPropValue(p.name, "height", (f32)height, -1));
    static const char* layers[3] = {"arka", "normal", "ön"};
    int layer = EdLayerOf(ed.extras, p.name);
    if (LiChoice(L, "li.layer", "Katman", layers[layer + 1], layers, 3, &picked)) {
        static const char* words[3] = {"back", NULL, "front"};
        char line[64];
        if (words[picked]) sprintf_s(line, sizeof(line), "layer %s %s", p.name, words[picked]);
        LiSave(EdLvSetKeyed("layer", p.name, words[picked] ? line : NULL));
    }
    bool visible = EdLvPropValue(p.name, "visible", 1) != 0;
    if (LiToggle(L, "li.vis", "Başta görünür", &visible)) LiSave(EdLvSetPropValue(p.name, "visible", visible ? 1.0f : 0.0f, 1));
    bool shown = EdLvPropValue(p.name, "reflection", 1) != 0;
    if (LiToggle(L, "li.reflect", "Aynada ve suda görünür", &shown)) LiSave(EdLvSetPropValue(p.name, "reflection", shown ? 1.0f : 0.0f, 1));
    LiWhen(L, p.name);
    LiHeader(L, "OLAYLAR VE DAVRANIŞ");
    LiAddBehavior(L, p.name, NULL);
    LiEventRow(L, "li.euse", p.name, "use", "Kullanınca", "Kullan");
    LiEventRow(L, "li.earr", p.name, "arrive", "Varınca", "Var");
    LiBehaviors(L, p.name);
    LiLight(L, p.name);
}
static void LiSpawn(LiRows* L, int index); // level_creature_panel.c
static void LiTemplate(LiRows* L, int asset);
static void LiArea(LiRows* L, int index) {
    EdArea a = ed_areas[index];
    char name[32];
    strcpy_s(name, sizeof(name), a.name);
    LiHeader(L, "ALAN");
    if (LiText(L, "li.name", "Ad", name, sizeof(name))) LiSave(EdObjectRename(a.name, name));
    bool change = LiNumber(L, "li.x", 0, "X", &a.x, 0, ed.doc.width, 8);
    change |= LiNumber(L, "li.y", 0, "Y", &a.y, 0, ed.doc.height, 8);
    change |= LiNumber(L, "li.w", 0, "Genişlik", &a.w, 4, ed.doc.width, 8);
    change |= LiNumber(L, "li.d", 0, "Derinlik", &a.d, 4, ed.doc.height, 8);
    char s1[64], s2[64];
    bool go_enter = false, go_exit = false;
    LiSuggest(a.name, "Gir", s1, sizeof(s1));
    LiSuggest(a.name, "Cik", s2, sizeof(s2));
    LiAddBehavior(L, a.name, NULL);
    change |= LiEvent(L, "li.aenter", "Girince", a.enter, sizeof(a.enter), s1, &go_enter);
    change |= LiEvent(L, "li.aexit", "Çıkınca", a.exit, sizeof(a.exit), s2, &go_exit);
    static const char* floors[64];
    static char floor_names[64][32];
    int f = LiFloors(floors, floor_names, 64);
    change |= LiTextList(L, "li.afloor", "Adım zemini", a.floor, sizeof(a.floor), floors, f);
    if (change) LiSave(EdSetArea(index, &a));
    LiGo(go_enter, a.enter);
    LiGo(go_exit, a.exit);
    LiHeader(L, "ÇUKUR");
    EdPit pit = EdLvPit(a.name);
    bool pit_change = LiToggle(L, "li.pit", "Çukur (düşülür)", &pit.on), go_fall = false;
    if (pit.on) {
        char s3[64];
        LiSuggest(a.name, "Dustu", s3, sizeof(s3));
        bool own = pit.damage >= 0;
        if (LiToggle(L, "li.pitown", "Kendi hasarı", &own)) pit.damage = own ? 10 : -1, pit_change = true;
        if (own) pit_change |= LiNumber(L, "li.pitdmg", 0, "Düşme hasarı", &pit.damage, 0, 1000000, 5);
        pit_change |= LiEvent(L, "li.pitfall", "Düşünce", pit.event, sizeof(pit.event), s3, &go_fall);
        LiInfo(L, "Oyuncunun ayağı içine girince düşer, son güvenli yerine döner. Atılarak (Boşluk) üstünden geçilir.");
    }
    if (pit_change) LiSave(EdLvSetPit(a.name, &pit));
    LiGo(go_fall, pit.event);
    LiMirror(L, a.name);
    LiWhen(L, a.name);
    LiLight(L, a.name);
}
static void LiDoor(LiRows* L, int index) {
    EdDoor d = ed_doors[index];
    LiHeader(L, "KAPI");
    static const char* sides[4] = {"sol (left)", "sağ (right)", "üst (top)", "alt (bottom)"};
    int picked = -1;
    bool change = false;
    if (LiChoice(L, "li.side", "Duvar", sides[d.side], sides, 4, &picked)) {
        d.side = picked;
        int min_at, max_at;
        EdDoorRange(d.side, &ed.doc, &min_at, &max_at);
        if (d.offset < min_at || d.offset > max_at) d.offset = (min_at + max_at) / 2;
        change = true;
    }
    int low, high;
    EdDoorRange(d.side, &ed.doc, &low, &high);
    change |= LiNumber(L, "li.off", 0, "Duvardaki yeri", &d.offset, low, high, 8);
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_ROOM, false, items, refs, 200);
    if (LiChoice(L, "li.target", "Hedef oda", d.target, items, n, &picked)) {
        strcpy_s(d.target, sizeof(d.target), items[picked]);
        change = true;
    }
    char s1[64];
    bool go_use = false;
    sprintf_s(s1, sizeof(s1), "Kapi%c%sKullan", ed_sides[d.side][0] - 32, ed_sides[d.side] + 1);
    change |= LiEvent(L, "li.duse", "Kullanınca (Go ile geçer)", d.use, sizeof(d.use), s1, &go_use);
    n = LiContent(MAG_CONTENT_ITEM, true, items, refs, 200);
    if (LiChoice(L, "li.lock", "Kilit (anahtar eşya)", d.lock[0] ? d.lock : "(yok)", items, n, &picked)) {
        strcpy_s(d.lock, sizeof(d.lock), LiPicked(items, picked));
        change = true;
    }
    n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 200); // 25.7b: kapinin gorseli
    if (LiImage(L, "li.dimage", "Görsel", d.image[0] ? d.image : "(yok)", items, n, &picked)) {
        strcpy_s(d.image, sizeof(d.image), LiPicked(items, picked));
        change = true;
    }
    change |= LiCond(L, "li.dwhen", "Şu olunca açılır", d.when, sizeof(d.when));
    if (change) LiSave(EdSetDoor(index, &d));
    LiGo(go_use, d.use);
    if (!change && EdFindAsset(d.target) >= 0 && LiButton(L, "li.dgo", "Götürdüğü odayı aç")) lo_goto_room = EdFindAsset(d.target);
    LiInfo(L, "Hedef odada karşı duvarda geri dönen bir kapı olmalı.");
}
static void LiRecord(LiRows* L, int index) {
    EdLvRecord r = ed_lv_records[index];
    bool change = false;
    if (r.kind == ED_REC_LIGHT) {
        LiHeader(L, "IŞIK");
        char line[96];
        sprintf_s(line, sizeof(line), "Taşıyıcı: %s", r.name);
        LiInfo(L, line);
        change |= LiNumber(L, "li.lrad", 0, "Yarıçap", &r.radius, 0, 4000, 10);
        change |= LiColor(L, "li.lcol", "Renk", &r.color);
    } else if (r.kind == ED_REC_PARTICLES) {
        LiHeader(L, "PARÇACIK");
        static const char* names[MAG_PARTICLE_PRESETS] = {"dust", "rain", "snow", "embers", "smoke", "sparks", "debris", "fog"};
        static const char* shown[MAG_PARTICLE_PRESETS] = {"Toz", "Yağmur", "Kar", "Köz", "Duman", "Kıvılcım", "Moloz", "Sis"};
        int picked = -1, now = 0;
        while (now < MAG_PARTICLE_PRESETS && strcmp(names[now], r.preset)) ++now;
        if (LiChoice(L, "li.ppre", "Tür", now < MAG_PARTICLE_PRESETS ? shown[now] : r.preset, shown, MAG_PARTICLE_PRESETS, &picked)) {
            strcpy_s(r.preset, sizeof(r.preset), names[picked]);
            change = true;
        }
        bool whole = !r.has_pos;
        if (LiToggle(L, "li.pwhole", "Bütün oda", &whole)) {
            r.has_pos = !whole;
            change = true;
        }
        if (r.has_pos) {
            change |= LiNumber(L, "li.x", 0, "X", &r.x, 0, ed.doc.width, 8);
            change |= LiNumber(L, "li.y", 0, "Y", &r.y, 0, ed.doc.height, 8);
        }
        change |= LiNumber(L, "li.ptime", 0, "Süre (sn, 0 sürekli)", &r.time, 0, 3600, 5);
    } else if (r.kind == ED_REC_CAMERA) {
        LiHeader(L, "KAMERA BÖLGESİ");
        change |= LiNumber(L, "li.x", 0, "X", &r.x, 0, ed.doc.width, 16);
        change |= LiNumber(L, "li.y", 0, "Y", &r.y, 0, ed.doc.height, 16);
        change |= LiNumber(L, "li.w", 0, "Genişlik", &r.w, 32, ed.doc.width, 16);
        change |= LiNumber(L, "li.h", 0, "Yükseklik", &r.h, 32, ed.doc.height, 16);
        int zoom = r.zoom ? r.zoom : 100;
        if (LiNumber(L, "li.zzoom", 0, "Kamera ölçeği %", &zoom, 25, 400, 5)) {
            r.zoom = zoom == 100 ? 0 : zoom;
            change = true;
        }
        // Ekran boyu: bolge tam bir ekran olur, oyuncu icindeyken kamera hic kaymaz (sabit cekim).
        f32 z = (f32)(r.zoom ? r.zoom : EdLvRoomValue("camera_zoom", 100)) / 100.0f;
        int sw = (int)(960.0f / z + 0.5f), sh = (int)(540.0f / z + 0.5f);
        bool fixed = r.w <= sw && r.h <= sh;
        if (LiButton(L, "li.zfix", fixed ? "✓ Sabit çekim (ekran boyunda)" : "Sabit çekim yap (ekran boyu)") && !fixed) {
            r.x += (r.w - sw) / 2, r.y += (r.h - sh) / 2, r.w = sw, r.h = sh;
            r.x = r.x < 0 ? 0 : r.x, r.y = r.y < 0 ? 0 : r.y;
            change = true;
        }
        LiInfo(L, "Ne işe yarar: oyuncu bu sarı kesikli dikdörtgenin içindeyken kamera dikdörtgenin dışını göstermez.");
        LiInfo(L, fixed ? "Bölge ekrandan küçük: kamera ortada sabit durur (oda içi sabit çekim)."
                        : "Bölge ekrandan büyük: kamera oyuncuyu izler, bölgenin kenarında durur.");
        LiInfo(L, "Ölçek verilirse içerideyken kamera o yakınlığa yumuşakça geçer. Dışında odanın kamerası.");
    }
    else if (r.kind == ED_REC_PARTITION) { // ic bolme duvari: noktalar
        LiHeader(L, "İÇ BÖLME DUVARI");
        for (int k = 0; k < r.pts_n; ++k) {
            int x = r.pts[k * 2], y = r.pts[k * 2 + 1];
            bool cx = LiNumber(L, "li.wpx", k, k ? "Köşe X" : "Başlangıç X", &x, -4096, 8192, 8);
            bool cy = LiNumber(L, "li.wpy", k, k ? "Köşe Y" : "Başlangıç Y", &y, -4096, 8192, 8);
            if (cx || cy) { // komsu parcalar yatay/dikey kalir (tuvaldeki kose tutamaciyla ayni)
                LiSave(EdPartitionMove(&r, k, x, y) ? EdLvSetRecord(index, &r) : EdFail("Duvarın iki köşesi aynı yere gelemez."));
                return;
            }
        }
        if (LiToggle(L, "li.wlow", "Alçak engel", &r.low)) {
            LiSave(EdLvSetRecord(index, &r));
            return;
        }
        if (r.low) LiInfo(L, "Yürüyen durur, atılan (Boşluk) üstünden geçer. Görüşü ve vuruşu kesmez.");
        LiInfo(L, "Köşeleri tuvalde noktalarından sürükle; uçtaki nokta duvarı uzatır ya da kısaltır.");
        LiInfo(L, "Görünüm odanın duvarından gelir (stil, doku, renk). Taşımak için sürükle, silmek için Delete.");
    }
    if (change) LiSave(EdLvSetRecord(index, &r));
}

// Oyuncu (baslangic isareti secili): cizimi, boyu, hizlari (butun odalar) ve bu odadaki baslangic yeri.
static bool LiPlayerPaletteUse(int row) {
    char value[12];
    snprintf(value, sizeof(value), "%d", row);
    return EdSetSettingKey("player_palette", row ? value : NULL);
}
static void LiPlayer(LiRows* L) {
    const EdPlayer* p = EdPlayerView();
    char line[200];
    LiHeader(L, "OYUNCU");
    const char* problem = EdPlayerStartProblem();
    if (problem) {
        snprintf(line, sizeof(line), "⚠ %s", problem);
        LiInfo(L, line);
    }
    static const char* items[200];
    static char refs[200][72];
    int n = LiContent(MAG_CONTENT_ANIMATION, true, items, refs, 200), picked = -1;
    char now[80];
    if (p->anim >= 0)
        snprintf(now, sizeof(now), "@%s", ed.project.entries[p->anim].id);
    else
        strcpy_s(now, sizeof(now), "(yok)");
    if (LiChoice(L, "li.panim", "Animasyon", now, items, n, &picked)) {
        const char* v = LiPicked(items, picked);
        LiSave(EdSetSettingKey("player_animation", v[0] ? v : NULL));
        return;
    }
    int size = EdPlayerSize();
    if (LiNumber(L, "li.psize", 0, "Boyu %", &size, 25, 800, 5)) {
        LoSetPlayerSize(size);
        return;
    }
    f32 x, y, w, h;
    int gw = 960, gh = 540;
    EdPlayerRect(0, 0, &x, &y, &w, &h);
    (void)EdGameResolution(&gw, &gh);
    h = h / p->body * (f32)EdLvRoomValue("camera_zoom", 100) / 100.0f; // ekranda: kamera olcegi, govde olcegine bolunur
    snprintf(line, sizeof(line), "Oyun ekranında %d px; ekran %d px yüksek (%%%d).", (int)(h + 0.5f), gh, (int)(h * 100.0f / (f32)gh + 0.5f));
    LiInfo(L, line);
    if (p->drawn && !mag_art_smooth) { // piksel sanati: tam kat olmayan boyda pikseller esit cikmaz
        f32 kx, ky;
        EdPlayerPixel(&kx, &ky);
        if (ed_player_set.native && ky < 0.999f)
            LiInfo(L, "Çizim dosyada tam boy kalır; oyunda çizgileri kopmadan küçülür.");
        else if (ed_player_set.native && fabsf(ky - floorf(ky + 0.5f)) > 0.01f)
            LiInfo(L, "Piksel çizim büyürken yalnız tam katlarda (%100, %200) düzgün durur; ara boyda bazı pikseller kalın çıkar.");
    }
    if (p->drawn) {
        (void)LiToggle(L, "li.pcarry", "Hız ve menzil boyla birlikte", &ed_player_carry);
        LiInfo(L, ed_player_carry ? "Boy değişince yürüme, koşu, koşu sesi, atılma ve elle yazılan menziller aynı oranda değişir."
                                  : "Boy yalnız çizimi (ve çizimden ölçülen kamçı menzilini) değiştirir; hızlar yazdığın gibi kalır.");
    }
    if (size != 100 && LiButton(L, "li.psize1", "Boyu %100 yap")) {
        LoSetPlayerSize(100);
        return;
    }
    int palettes = p->drawn ? MagPaletteCount(p->stand.image) : 0, palette = p->palette;
    if ((palettes > 0 || palette > 0) && LiNumber(L, "li.ppalette", 0, "Palet (0: kendi renkleri)", &palette, 0, palettes > 0 ? palettes : 255, 1)) {
        snprintf(line, sizeof(line), "%d", palette);
        LiSave(EdSetSettingKey("player_palette", palette ? line : NULL));
        return;
    }
    if (p->drawn && LiButton(L, "li.ppalettes", palettes ? "Paletleri düzenle…" : "Rengini değiştir (palet)…"))
        (void)ShPaletteOpen(p->anim, palette, "Oyuncu", LiPlayerPaletteUse);
    if (p->drawn) LiRelief(L, EdPaletteOwner(p->stand.image));
    if (p->anim >= 0 && LiButton(L, "li.panimgo", "Animatörde aç")) lo_goto_anim = p->anim;
    if (LiButton(L, "li.pstats", "Statlar ve yetenekler…")) lo_goto_stats = true;
    if (!p->drawn) {
        u32 color = p->color;
        if (LiColor(L, "li.pcolor", "Renk", &color)) {
            snprintf(line, sizeof(line), "%06X", color & 0xFFFFFF);
            LiSave(EdSetSettingKey("player_color", line));
            return;
        }
    }
    LiHeader(L, "BU ODADA");
    int sx = ed.doc.x, sy = ed.doc.y;
    bool change = LiNumber(L, "li.sx", 0, "Başlangıç X", &sx, 0, ed.doc.width, 8);
    change |= LiNumber(L, "li.sy", 0, "Başlangıç Y", &sy, 0, ed.doc.height, 8);
    if (change) {
        LiSave(EdLvSetRoomShape(ed.doc.width, ed.doc.height, ed.doc.background, sx, sy));
        return;
    }
    LiHeader(L, "BÜTÜN ODALARDA");
    static const char* keys[3] = {"walk_speed", "run_speed", "run_noise"};
    static const char* ids[3] = {"li.pwalk", "li.prun", "li.pnoise"};
    static const char* labels[3] = {"Yürüme hızı (px/sn)", "Koşu hızı (Shift)", "Koşu sesi (yarıçap)"};
    int values[3] = {p->walk, p->run, p->noise};
    for (int i = 0; i < 3; ++i)
        if (LiNumber(L, ids[i], 0, labels[i], &values[i], 0, i == 2 ? 4000 : 10000, i == 2 ? 20 : 10)) {
            snprintf(line, sizeof(line), "%d", values[i]);
            LiSave(EdSetSettingKey(keys[i], line));
            return;
        }
    char fall[72]; // Eksikler 4: cukura dusme
    int hurt = EdSettingValue("fall_damage", fall, sizeof(fall)) && fall[0] ? atoi(fall) : 10;
    if (LiNumber(L, "li.pfall", 0, "Çukura düşme hasarı", &hurt, 0, 1000000, 5)) {
        snprintf(line, sizeof(line), "%d", hurt);
        LiSave(EdSetSettingKey("fall_damage", hurt == 10 ? NULL : line));
        return;
    }
    if (!EdSettingValue("fall_sound", fall, sizeof(fall))) fall[0] = 0;
    n = LiContent(MAG_CONTENT_SOUND, true, items, refs, 200), picked = -1;
    if (LiChoice(L, "li.pfallsound", "Düşme sesi", fall[0] ? fall : "(yok)", items, n, &picked)) {
        const char* v = LiPicked(items, picked);
        LiSave(EdSetSettingKey("fall_sound", v[0] ? v : NULL));
        return;
    }
    if (p->drawn) { // animasyonsuz oyuncuda Boyu zaten bu
        int body = (int)(p->body * 100 + 0.5f);
        if (LiNumber(L, "li.pbody", 0, "Gövde kutusu %", &body, 25, 800, 5)) {
            LiSave(EdSetPlayerBody(body));
            return;
        }
        LiInfo(L, "Mavi kutu: çarpışma. Büyürse hız ve erişim de büyür, kamera uzaklaşır; yalnız çizim için Boyu % yeter.");
    }
}

// Grup: birlikte sil, cogalt, hizala, dagit.
static void LiMulti(LiRows* L) {
    char line[64];
    sprintf_s(line, sizeof(line), "%d NESNE SEÇİLİ", EdMarkCount());
    LiHeader(L, line);
    LiInfo(L, "Sürükle: hepsi birlikte. Oklar: kaydır. Del: sil.");
    if (LiButton(L, "li.mdup", "Çoğalt (Ctrl+D)")) LoDuplicate();
    static const char* labels[8] = {"Hizala: sol",        "Hizala: sağ",        "Hizala: üst",       "Hizala: alt",
                                    "Hizala: yatay orta", "Hizala: dikey orta", "Yatay eşit aralık", "Dikey eşit aralık"};
    static const char* keys[8] = {"li.al0", "li.al1", "li.al2", "li.al3", "li.al4", "li.al5", "li.al6", "li.al7"};
    for (int i = 0; i < 8; ++i)
        if (LiButton(L, keys[i], labels[i])) LiSave(EdAlign(i));
}
static void LoInspector(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFill((ShRect){r.x, r.y, r.w, 1}, t->border);
    if (lo.place == LO_PLACE_SPAWN && shu.in.pressed && ShHover(r)) lo.place = LO_PLACE_NONE; // panelde duzenleme: elindeki yaratik birakilir
    if (li.kind != lo.sel_kind || li.sel != lo.sel) {
        li.kind = lo.sel_kind;
        li.sel = lo.sel;
        li.scroll = 0;
    }
    f32 del_h = lo.sel_kind != LO_SEL_NONE && lo.sel_kind != LO_SEL_START && lo.sel_kind != LO_SEL_ROOM ? ShDp(30) : 0;
    ShRect area = {r.x, r.y + ShDp(4), r.w, r.h - ShDp(4) - del_h};
    if (ShHover(area) && shu.in.wheel) li.scroll -= shu.in.wheel * ShDp(60);
    if (li.scroll > li.content - area.h) li.scroll = li.content - area.h;
    if (li.scroll < 0) li.scroll = 0;
    LiRows L = {area, area.y, ShDp(26)};
    EdStructureRefresh();
    EdLvRecords();
    if (lo.sel_kind == LO_SEL_PROP && lo.sel < ed.doc.count && EdMarkCount() > 1)
        LiMulti(&L);
    else if (lo.sel_kind == LO_SEL_PROP && lo.sel < ed.doc.count)
        LiProp(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_SPAWN && lo.sel < ed_spawn_count)
        LiSpawn(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_TEMPLATE && lo.sel < ed.project.count)
        LiTemplate(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_AREA && lo.sel < ed_area_count)
        LiArea(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_DOOR && lo.sel < ed_door_count)
        LiDoor(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_RECORD && lo.sel < ed_lv_record_count)
        LiRecord(&L, lo.sel);
    else if (lo.sel_kind == LO_SEL_START)
        LiPlayer(&L);
    else
        LiRoom(&L);
    li.content = L.y - area.y;
    if (li.content > area.h) { // kaydirma cubugu
        f32 k = area.h / li.content;
        ShFill((ShRect){r.x + r.w - ShDp(3), area.y + li.scroll * k, ShDp(3), area.h * k}, t->dim);
    }
    if (del_h > 0 &&
        ShButton(ShId("lo.delete", 0), (ShRect){r.x, r.y + r.h - del_h + ShDp(2), fminf(r.w, ShDp(120)), del_h - ShDp(4)}, "Sil",
                 SH_BUTTON_NORMAL))
        LoDelete();
}
